#!/usr/bin/env python3
"""Compila e executa as capturas C do Fluxo 07 em um perfil isolado."""
import argparse
from collections import Counter
import concurrent.futures
import csv
import fcntl
import functools
import hashlib
import json
import os
from pathlib import Path
import platform
import shlex
import shutil
import subprocess
import tempfile

# Objetos que cada teste já incorpora para semear o estado de produção.
JORNADAS = {"conquistas", "caca", "spotpessoa"}
SUITES = {
    "travas": {"travaui", "amigoperfil", "caca", "spotpessoa"},
    "pessoas": {"pessoas", "recomenda"},
    "amigoperfil": {"amigoperfil"},
    "celulares": {"companionui"},
    "grupo": {"grupoui", "salaui"},
    "amigos": {"recomenda"},
    "celebracao": JORNADAS | {"filmodados"},
    "busca": JORNADAS,
    "hubdiario": set(),
    "gestao": set(),
}


def matriz():
    """Fonte independente dos estados, com o specId vigente de cada material."""
    provas = {suite: {} for suite in SUITES}
    with Path(__file__).with_suffix(".tsv").open(encoding="utf-8", newline="") as arquivo:
        for item in csv.DictReader(arquivo, delimiter="\t"):
            chave = (item["material"], item["png"])
            conjunto = provas[item["suite"]]
            if chave in conjunto or chave[0] not in ("vidro", "solido") or not item["pencil"]:
                raise ValueError(f"Entrada inválida ou repetida na matriz: {chave}")
            conjunto[chave] = item
    itens = [item for suite in provas.values() for item in suite.values()]
    n = Counter(item["cena"][0] for item in itens)
    if n != {"S": 76, "T": 109, "A": 24} or len({p["pencil"] for p in itens}) != 200:
        raise ValueError(f"Matriz incompleta dos lotes 3, 5 e 6: {n}")
    return provas


def conferir(out, suite):
    """Os PNGs de prova de fronteira são adicionais. Nunca substituem uma pose."""
    esperado = matriz()[suite]
    observado = {}
    with (out / "capturas.log").open(encoding="utf-8") as log:
        for linha in log:
            if not linha.startswith("F07\t"):
                continue
            _, nome, material, idioma, foco, ms, reduzido, efeitos = linha.rstrip("\n").split("\t")
            if not nome.startswith(("after-", "motion-")):
                continue
            chave = (material, nome)
            if chave in observado or chave not in esperado:
                raise ValueError(f"Captura repetida ou inesperada em {suite}: {chave}")
            item = esperado[chave]
            if ((idioma, foco, reduzido) != (item["idioma"], item["foco"], item["reduzido"])
                    or item["ms"] not in ("-", ms) or efeitos != "normais"):
                raise ValueError(f"{suite} diverge de {item}: {linha.strip()}")
            observado[chave] = item
    arquivos = {(p.parent.name, p.name) for p in out.glob("*/*.png")
                if p.name.startswith(("after-", "motion-"))}
    if esperado.keys() != observado.keys() or arquivos != esperado.keys():
        faltam = esperado.keys() - (observado.keys() & arquivos)
        raise ValueError(f"{suite} sem prova 1:1: faltam {faltam}, sobram {arquivos - esperado.keys()}")
    return len(observado)


# Cada sequência deve ter seu par MP4 + TSV. Um segundo clipe de outro
# roteiro não substitui a captura ausente, mesmo que o total coincida.
def clipes_esperados(suite):
    cenarios = {
        "travas": ("t04-diario", "t04-j05"),
        "busca": (*(f"r7-{i}" for i in range(1, 7)), "t1-nova-trilha",
                  "t2-jornadas", "t3-cartao", "t3-heroi"),
        "celulares": tuple(f"t8-r8-{n}" for n in ("1", "2", "3", "4", "5", "6",
                                                   "7a", "7b", "8", "9a", "9b")),
        "celebracao": ("t5",),
        "gestao": ("t6", "t11"),
        "grupo": ("t1-grupo",),
        "hubdiario": ("t01", "t4-d12", "t9", "t10"),
    }
    for nome in cenarios.get(suite, ()):
        for material in ("vidro", "solido"):
            for modo in ("normal", "reduzido"):
                sufixo = f"{modo}-{material}" if suite == "busca" else f"{material}-{modo}"
                yield f"{nome}-{sufixo}"
    if suite == "celebracao":
        # R08/R09 inspecionam a fila antes do primeiro quadro de animação.
        for n in range(1, 14):
            if n not in (8, 9):
                for modo in ("normal", "reduzido", "minimos"):
                    yield f"a13-r{n:02d}-{modo}"


def amostras_esperadas(nome):
    """Inclui o primeiro quadro e o repouso final de cada roteiro a 60 Hz."""
    if nome.startswith("a13-r"):
        # R08/R09 só inspecionam a fila. Os demais duram até o marco final.
        fim_ms = {1: 9500, 2: 1500, 3: 2000, 4: 2500, 5: 1500, 6: 9500, 7: 20000,
                  10: 9500, 11: 6000, 12: 10000, 13: 10000}
        return 1 + fim_ms[int(nome.split("-")[1][1:])] * 60 // 1000
    # Normal e reduzido. O percurso pode incluir mais de uma ação seguida.
    n = {
        "t04-diario": (157, 113), "t04-j05": (157, 113),
        "r7-1": (21, 9), "r7-2": (21, 9), "r7-3": (9, 5), "r7-4": (33, 12),
        "r7-5": (21, 9), "r7-6": (21, 9), "t1-nova-trilha": (48, 19),
        "t2-jornadas": (57, 19), "t3-cartao": (67, 19), "t3-heroi": (67, 19),
        "t8-r8-1": (21, 9), "t8-r8-2": (9, 5), "t8-r8-3": (11, 9),
        "t8-r8-4": (11, 9), "t8-r8-5": (11, 9), "t8-r8-6": (11, 9),
        "t8-r8-7a": (11, 9), "t8-r8-7b": (18, 12), "t8-r8-8": (11, 9),
        "t8-r8-9a": (12, 9), "t8-r8-9b": (31, 9), "t1-grupo": (61, 61),
        "t01": (120, 120), "t4-d12": (235, 235), "t9": (277, 277), "t10": (109, 109),
        "t5": (481, 481), "t6": (37, 37), "t11": (193, 193),
    }
    return n[nome.rsplit("-", 2)[0]][int("reduzido" in nome)]


def conferir_videos(out, suite, inspecionar=False):
    """Rejeita sequência ausente, quadro pulado e vídeo fora da régua da cena."""
    clips = sorted(out.glob("*.mp4"))
    esperados = set(clipes_esperados(suite))
    observados = {clip.stem for clip in clips}
    if observados != esperados:
        raise ValueError(f"{suite}: faltam {sorted(esperados - observados)}, "
                         f"sobram {sorted(observados - esperados)}")
    total = 0
    for clip in clips:
        with clip.with_suffix(".tsv").open(encoding="utf-8", newline="") as src:
            reader = csv.DictReader(src, delimiter="\t")
            if reader.fieldnames != ["cena_ms", "coleta_us", "entrada", "foco"]:
                raise ValueError(f"Cabeçalho inválido em {clip}")
            frames = list(reader)
        esperado = amostras_esperadas(clip.stem)
        if len(frames) != esperado or not clip.stat().st_size:
            raise ValueError(f"Roteiro incompleto em {clip}: {len(frames)} de {esperado} quadros")
        anterior = -1
        for i, r in enumerate(frames):
            if (abs(int(r["cena_ms"]) - i * 1000 / 60) > 1 or
                    int(r["coleta_us"]) <= anterior or not r["foco"]):
                raise ValueError(f"{clip} diverge no quadro {i} com {r}")
            anterior = int(r["coleta_us"])
        if inspecionar:
            dados = subprocess.check_output([
                "ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
                "stream=codec_name,width,height,r_frame_rate,nb_frames:packet=pts_time",
                "-of", "json", str(clip)])
            meta = json.loads(dados)
            stream, = meta["streams"]
            # O codificador pode gravar quadros B fora da ordem de apresentação.
            tempos = sorted(float(p["pts_time"]) for p in meta["packets"])
            if len(tempos) != esperado or any(abs(t - i / 60) > 1e-6 for i, t in enumerate(tempos)):
                raise ValueError(f"Tempo de apresentação divergente em {clip}")
            if (stream["codec_name"], stream["width"], stream["height"],
                    stream["r_frame_rate"], int(stream["nb_frames"])) != (
                    "h264", 1920, 1080, "60/1", len(frames)):
                raise ValueError(f"Vídeo divergente em {clip} com {stream}")
        total += len(frames)
    return len(clips), total


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as arquivo:
        for parte in iter(lambda: arquivo.read(1 << 20), b""):
            h.update(parte)
    return h.hexdigest()


def assinaturas(out):
    for path in sorted(out.rglob("*")):
        if (path.is_file() and (path.suffix in {".png", ".mp4", ".tsv"} or
                               path.name in {"capturas.log", "executavel"})):
            yield f"{digest(path)}  {path.relative_to(out)}\n"


def verificar(args):
    for suite in args.suite:
        out = args.out / suite
        pos = conferir(out, suite)
        if (out / "SHA256SUMS").read_text(encoding="utf-8") != "".join(assinaturas(out)):
            raise ValueError(f"Falha de integridade em {out}")
        if (out / "executavel").is_file():
            marca = (out / "capturas.log").read_text(encoding="utf-8").splitlines()[0]
            if marca != "binario_sha256 " + digest(out / "executavel"):
                raise ValueError(f"O executável diverge do registro de {suite}")
        clips, frames = conferir_videos(out, suite, True) if args.video else (0, 0)
        print(suite, pos, "poses,", clips, "vídeos,", frames, "quadros", flush=True)


def flags():
    c = ["-O1", "-g", "-Isrc", "-Itests", "-Wno-deprecated-declarations",
         "-DAJUSTES_TESTE", "-DAVISOS_TESTE_ENVIO", "-DRESOLVER_TESTE", "-DNV_SHOT_HOOKS",
         "-DNV_PERFIL_TEST", "-DNV_DIARIOUI_TEST", "-DNV_TESTE", "-DNV_SOCIALVIS_DEMO"]
    if platform.system() == "Darwin":
        prefix = os.getenv("HOMEBREW_PREFIX", "/opt/homebrew")
        c += [f"-I{prefix}/include", f"-I{prefix}/include/SDL2", "-Wno-macro-redefined"]
        libs = [f"-L{prefix}/lib", "-lSDL2", "-lSDL2_image", "-lSDL2_ttf", "-lz", "-framework", "OpenGL"]
    else:
        pkgs = ["sdl2", "SDL2_image", "SDL2_ttf", "glesv2"]

        def pkg(opt):
            return shlex.split(subprocess.check_output(["pkg-config", opt, *pkgs], text=True))

        c += ["-DNV_LINUX_DESKTOP", *pkg("--cflags")]
        libs = [*pkg("--libs"), "-lz", "-pthread", "-lm", "-ldl"]
    return c, libs


def build(args, cache):
    cc = shlex.split(os.getenv("CC", "cc"))
    cflags, libs = flags()
    version = subprocess.check_output(cc + ["--version"])
    tag = hashlib.sha256(version + str((cc, cflags, libs, Path.cwd())).encode()).hexdigest()[:16]
    work = cache / tag
    work.mkdir(exist_ok=True, parents=True)

    @functools.lru_cache(maxsize=None)
    def modified(name):
        try:
            return os.stat(name).st_mtime_ns
        except FileNotFoundError:
            return None

    def compile_c(path, *extra):
        obj = work / (path.as_posix().replace("/", "_") + "".join(extra) + ".o")
        dep = obj.with_suffix(".d")
        if obj.exists() and dep.exists():
            when = obj.stat().st_mtime_ns
            deps = shlex.split(dep.read_text().partition(":")[2].replace("\\\n", " "))
            if deps and all(modified(d) is not None and modified(d) < when for d in deps):
                return obj
        cmd = [*cc, *cflags, *extra, "-MMD", "-MF", str(dep) + ".tmp",
               "-c", str(path), "-o", str(obj) + ".tmp"]
        subprocess.run(cmd, check=True)
        os.replace(str(dep) + ".tmp", dep)
        os.replace(str(obj) + ".tmp", obj)
        return obj

    # O cache pertence a uma única compilação por vez. Os binários ligados
    # ficam em diretórios privados e podem executar em paralelo.
    files = sorted(p for glob in ("src/*.c", "src/dts/*.c") for p in Path(".").glob(glob)
                   if p != Path("src/main.c"))
    files.append(Path("tests/fluxo07_visual.c"))
    with (work / "build.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        print("Compilando", len(files), "unidades em", work, flush=True)
        with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
            objs = dict(zip(files, pool.map(compile_c, files)))
        if args.build_only:
            return
        with tempfile.TemporaryDirectory(prefix="f07-bin-", dir=cache) as tmp:
            for suite in args.suite:
                extra = [compile_c(Path(f"tests/fluxo07_{suite}_shot.c"))]
                if suite in ("busca", "celebracao", "travas"):
                    extra.append(compile_c(Path("tests/fluxo07_lote2_shot.c"), "-DF07_CACA"))
                if suite == "celebracao":
                    extra.append(compile_c(Path("tests/fluxo07_celebracao_shot.c"), "-DF07_FILMODADOS"))
                if suite == "travas":
                    extra.append(compile_c(Path("tests/fluxo07_amigoperfil_shot.c"), "-Dmain=f07v_amigo_main"))
                link = [] if platform.system() == "Darwin" or suite not in ("hubdiario", "travas") else [
                    "-Wl,--wrap=SDL_GetTicks"]
                common = [o for src, o in objs.items() if src.stem not in SUITES[suite]]
                exe = Path(tmp) / suite
                subprocess.run([*cc, *extra, *common, *link, "-o", exe, *libs], check=True)
            fcntl.flock(lock, fcntl.LOCK_UN)
            for suite in args.suite:
                run_one(args, suite, Path(tmp) / suite)


def run_one(args, suite, exe):
    out = args.out / suite
    out.mkdir(parents=True, exist_ok=False)
    for mode in ("vidro", "solido"):
        (out / mode).mkdir()
    with tempfile.TemporaryDirectory(prefix="f07-perfil-") as private:
        dados = Path(private).resolve() / "dados"
        dados.mkdir()
        env = dict(os.environ, NUVIO_DADOS=str(dados), NV_F07_TEST_DIR=str(dados),
                   NV_CAPTURA="1", TZ="UTC", HOME=str(dados.parent), SDL_AUDIODRIVER="dummy")
        if platform.system() == "Darwin":
            prefix = os.getenv("HOMEBREW_PREFIX", "/opt/homebrew")
            env.setdefault("DYLD_FALLBACK_LIBRARY_PATH", f"{prefix}/lib:/usr/local/lib:/usr/lib")
        env.pop("SDL_VIDEODRIVER", None)
        if args.video:
            env["NV_F07_VIDEO"] = "1"
            env["NV_F07_MARCOS"] = "1"
        else:
            env.pop("NV_F07_VIDEO", None)
        if args.keep_binaries:
            exe = Path(shutil.copy2(exe, out / "executavel"))
        command = [exe, out]
        if platform.system() != "Darwin" and not env.get("DISPLAY"):
            command = ["xvfb-run", "-a", "-s", "-screen 0 1920x1080x24", *command]
        binary = digest(exe)
        print(suite, binary, out, flush=True)
        with (out / "capturas.log").open("x") as log:
            print("binario_sha256", binary, file=log, flush=True)
            subprocess.run(command, env=env, check=True, stdout=log)
        images = sorted(out.glob("*/*.png"))
        if not images:
            raise RuntimeError(f"{suite} não gerou PNGs")
        for image in images:
            with image.open("rb") as src:
                header = src.read(24)
            if header[:8] != b"\x89PNG\r\n\x1a\n" or header[16:24].hex() != "0000078000000438":
                raise ValueError(f"PNG inválido ou fora de 1920×1080: {image}")
        poses = conferir(out, suite)
        if args.video:
            n, frames = conferir_videos(out, suite)
            print(suite, n, "vídeos,", frames, "quadros", flush=True)
        with (out / "SHA256SUMS").open("x", encoding="utf-8") as sums:
            sums.writelines(assinaturas(out))
        print(suite, poses, "poses do Pencil,", len(images), "PNGs no total", flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--suite", nargs="+", choices=SUITES, default=list(SUITES))
    p.add_argument("--out", type=Path)
    p.add_argument("--cache", type=Path)
    p.add_argument("--jobs", type=int, default=2)
    p.add_argument("--build-only", action="store_true")
    p.add_argument("--video", action="store_true", help="gravar sequências opcionais em MP4")
    p.add_argument("--keep-binaries", action="store_true", help="guardar o executável das capturas")
    p.add_argument("--verify", action="store_true", help="conferir uma saída já existente (vídeos usam ffprobe)")
    args = p.parse_args()
    if args.jobs < 1:
        p.error("--jobs deve ser positivo")
    if args.verify:
        if not args.out or args.build_only:
            p.error("--verify requer --out e não aceita --build-only")
        if args.video and not shutil.which("ffprobe"):
            p.error("--verify --video requer ffprobe")
        verificar(args)
        return
    if args.video and not shutil.which("ffmpeg"):
        p.error("--video requer ffmpeg com libx264")
    if not args.build_only and not args.out:
        p.error("informe --out com uma pasta nova para os resultados")
    if args.out:
        args.out = args.out.resolve()
    if not args.build_only and any((args.out / suite).exists() for suite in args.suite):
        p.error("a pasta de uma das suítes já existe, use uma nova saída")
    if args.cache:
        args.cache = args.cache.resolve()
    if "NV_F07_ARTE" in os.environ:
        os.environ["NV_F07_ARTE"] = str(Path(os.environ["NV_F07_ARTE"]).resolve())
    os.chdir(Path(__file__).resolve().parents[1])
    if args.cache:
        build(args, args.cache)
    else:
        with tempfile.TemporaryDirectory(prefix="f07-visual-") as tmp:
            build(args, Path(tmp))


if __name__ == "__main__":
    main()
