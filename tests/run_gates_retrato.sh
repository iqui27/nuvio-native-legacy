#!/bin/bash
# Testes dedicados para:
# 1. Conserto do verde falso em tools/run-gates.py (barreiras com script ausente
#    falham com rc != 0; checagens normais ausentes seguem SKIP visivel no SUMMARY);
# 2. Placar read-only tools/tokens/retrato.py (fixture sintetica + arvore real).
set -euo pipefail
cd "$(dirname "$0")/.."

python3 -I - <<'PY'
import hashlib
import importlib.util
import json
import os
import pathlib
import subprocess
import sys
import tempfile
import unittest

RAIZ = pathlib.Path.cwd()
RUN_GATES = RAIZ / "tools/run-gates.py"
RETRATO = RAIZ / "tools/tokens/retrato.py"


def carregar(caminho, nome):
    spec = importlib.util.spec_from_file_location(nome, caminho)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def git(repo, *args):
    subprocess.run(
        ["git", "-C", str(repo), *args],
        check=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )


def criar_fixture_gates(base_dir, incluir_gen_tokens=True, incluir_comecar=True):
    repo = pathlib.Path(base_dir) / "repo"
    (repo / "src").mkdir(parents=True)
    (repo / "tools/tokens").mkdir(parents=True)
    (repo / "tests").mkdir(parents=True)

    (repo / "src/idioma_tab.h").write_text("/* tab */\n", encoding="utf-8")
    (repo / "src/demo.c").write_text("int demo(void) { return 0; }\n", encoding="utf-8")

    if incluir_gen_tokens:
        (repo / "tools/tokens/gen-nv-tokens.py").write_text(
            "import sys\nprint('nv_tokens.h em dia')\nsys.exit(0)\n",
            encoding="utf-8",
        )
    (repo / "tools/idiomas.py").write_text(
        "import sys\nprint('idiomas ok')\nsys.exit(0)\n",
        encoding="utf-8",
    )
    (repo / "tools/varredura-i18n.py").write_text(
        "import json, sys\nprint(json.dumps({'sec1': {}, 'sec2': {}, 'sec3': {}}))\nsys.exit(0)\n",
        encoding="utf-8",
    )

    # Simule a lista portátil da versão em teste. Só o teste sob análise pode faltar.
    gates = carregar(RUN_GATES, "run_gates_fixture")
    for nome, relativo, *_ in gates.PORTABLE_C_TESTS:
        if nome == "test-comecar" and not incluir_comecar:
            continue
        p = repo / relativo
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text("#!/bin/bash\necho ok\n", encoding="utf-8")
        p.chmod(0o755)

    git(repo, "init", "-q")
    git(repo, "config", "user.email", "test@nuvio.local")
    git(repo, "config", "user.name", "Nuvio Test")
    git(repo, "add", ".")
    git(repo, "commit", "-q", "-m", "fixture")
    return repo


class TestRunGatesFalseGreen(unittest.TestCase):
    def test_barreira_tokens_ausente_falha_rc_nao_zero(self):
        with tempfile.TemporaryDirectory(prefix="gates-tokens-missing-") as tmp:
            repo = criar_fixture_gates(tmp, incluir_gen_tokens=False, incluir_comecar=True)
            json_out = pathlib.Path(tmp) / "report.json"
            proc = subprocess.run(
                [
                    sys.executable, "-I", str(RUN_GATES),
                    "--repo", str(repo),
                    "--layer", "portable",
                    "--base", "HEAD",
                    "--json-out", str(json_out),
                ],
                text=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
            )
            self.assertEqual(proc.returncode, 1, proc.stdout)
            self.assertIn("[FAIL] tokens-check", proc.stdout)
            self.assertIn("missing barrier script tools/tokens/gen-nv-tokens.py", proc.stdout)
            data = json.loads(json_out.read_text(encoding="utf-8"))
            tok_res = next(r for r in data["results"] if r["name"] == "tokens-check")
            self.assertEqual(tok_res["status"], "FAIL")
            self.assertTrue(tok_res["barrier"])
            self.assertIn("tokens-check", data["summary"]["barrier_failures"])
            self.assertEqual(data["summary"]["skip"], 0)

    def test_barreira_galeria_ausente_falha_e_presente_passa(self):
        with tempfile.TemporaryDirectory(prefix="gates-galeria-") as tmp:
            repo = criar_fixture_gates(tmp, incluir_gen_tokens=True, incluir_comecar=True)
            json_fail = pathlib.Path(tmp) / "fail.json"
            proc_fail = subprocess.run(
                [
                    sys.executable, "-I", str(RUN_GATES),
                    "--repo", str(repo),
                    "--layer", "portable",
                    "--base", "HEAD",
                    "--galeria-script", "tools/galeria/check.py",
                    "--json-out", str(json_fail),
                ],
                text=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
            )
            self.assertEqual(proc_fail.returncode, 1, proc_fail.stdout)
            self.assertIn("[FAIL] galeria-check", proc_fail.stdout)
            self.assertIn("missing barrier script tools/galeria/check.py", proc_fail.stdout)
            data_fail = json.loads(json_fail.read_text(encoding="utf-8"))
            self.assertIn("galeria-check", data_fail["summary"]["barrier_failures"])

            gal = repo / "tools/galeria/check.py"
            gal.parent.mkdir(parents=True, exist_ok=True)
            gal.write_text("import sys\nprint('galeria ok')\nsys.exit(0)\n", encoding="utf-8")
            json_ok = pathlib.Path(tmp) / "ok.json"
            proc_ok = subprocess.run(
                [
                    sys.executable, "-I", str(RUN_GATES),
                    "--repo", str(repo),
                    "--layer", "portable",
                    "--base", "HEAD",
                    "--galeria-script", "tools/galeria/check.py",
                    "--json-out", str(json_ok),
                ],
                text=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
            )
            self.assertEqual(proc_ok.returncode, 0, proc_ok.stdout)
            self.assertIn("[PASS] galeria-check", proc_ok.stdout)
            data_ok = json.loads(json_ok.read_text(encoding="utf-8"))
            self.assertEqual(data_ok["summary"]["fail"], 0)
            self.assertEqual(data_ok["summary"]["barrier_failures"], [])

    def test_checagem_nao_barreira_ausente_faz_skip_no_summary(self):
        with tempfile.TemporaryDirectory(prefix="gates-skip-nonbarrier-") as tmp:
            repo = criar_fixture_gates(tmp, incluir_gen_tokens=True, incluir_comecar=False)
            json_out = pathlib.Path(tmp) / "skip.json"
            proc = subprocess.run(
                [
                    sys.executable, "-I", str(RUN_GATES),
                    "--repo", str(repo),
                    "--layer", "portable",
                    "--base", "HEAD",
                    "--json-out", str(json_out),
                ],
                text=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
            )
            self.assertEqual(proc.returncode, 0, proc.stdout)
            self.assertIn("[SKIP] test-comecar", proc.stdout)
            self.assertIn("[missing tests/comecar.sh]", proc.stdout)
            data = json.loads(json_out.read_text(encoding="utf-8"))
            # O volume pode estar abaixo de 10 GiB livres. Nenhum outro aviso é esperado.
            avisos = [r["name"] for r in data["results"] if r["status"] == "WARN"]
            self.assertIn(avisos, ([], ["disk-space"]))
            passes = len(data["results"]) - len(avisos) - 1
            self.assertIn(
                f"SUMMARY: PASS={passes} WARN={len(avisos)} SKIP=1 FAIL=0 (skipped: test-comecar)",
                proc.stdout,
            )
            self.assertEqual(data["summary"]["skip"], 1)
            self.assertEqual(data["summary"]["skipped"], ["test-comecar"])
            self.assertEqual(data["summary"]["fail"], 0)

    def test_summarize_invariante_barreira_nunca_passa_com_skip(self):
        gates = carregar(RUN_GATES, "run_gates_mod")
        summary = gates.summarize_results([
            {"name": "tokens-check", "status": "SKIP", "duration_s": 0.0, "detail": "missing", "barrier": True},
        ])
        self.assertEqual(summary["returncode"], 1)
        self.assertEqual(summary["barrier_failures"], ["tokens-check"])


class TestRetratoTokens(unittest.TestCase):
    def test_fixture_sintetica_completa_e_readonly(self):
        with tempfile.TemporaryDirectory(prefix="retrato-fixture-") as tmp:
            repo = pathlib.Path(tmp)
            (repo / "src").mkdir()
            (repo / "tools/tokens").mkdir(parents=True)

            nv_h = repo / "src/nv_tokens.h"
            nv_h_content = (
                "#ifndef NV_TOKENS_H\n"
                "#define NV_TOKENS_H\n"
                "#define NV_C_BG 0x101216FFu  // $bg\n"
                "#define NV_C_GLASS_DEAD 0xFFFFFF10u  // $glass-dead\n"
                "#define NV_C_AC_UNUSED 0xFFA726FFu  // $ac-unused\n"
                "#endif\n"
            )
            nv_h.write_text(nv_h_content, encoding="utf-8")

            (repo / "tools/tokens/pencil-vars.json").write_text(
                json.dumps({
                    "_meta": {"lib_md5": "616722bdb3b9b4b4e8d5b13513d9118a"},
                    "bg": {"type": "color", "value": "#101216"},
                    "glass-dead": {"type": "color", "value": "#FFFFFF10"},
                    "ac-unused": {"type": "color", "value": "#FFA726"},
                }),
                encoding="utf-8",
            )
            (repo / "tools/tokens/mestres.json").write_text(
                json.dumps([
                    {"id": "UNmlY", "nome": "Action Button", "funcaoC": "ui_action_btn", "arquivo": "src/tela.c"},
                    {"id": "KMFGx", "nome": "Glass Chip", "funcaoC": "ui_glass_chip", "arquivo": "src/tela.c"},
                ]),
                encoding="utf-8",
            )
            (repo / "DESIGN.md").write_text(
                "Cores: `$bg`, `$glass-dead`, `#101216`, `#ABCDEF`.\n",
                encoding="utf-8",
            )
            (repo / "src/tela.c").write_text(
                '#include "nv_tokens.h"\n'
                "// [mestre:UNmlY]\n"
                "void ui_action_btn(GfxRect r) {\n"
                "  gfx_cor(r, 0.5f, NV_R(NV_C_BG), NV_G(NV_C_BG), NV_B(NV_C_BG), 1.0f);\n"
                "  gfx_anel(r, 0.5f, 2.0f, 0.10f, 0.11f, 0.13f, 1.0f);\n"
                "  float c = 0x1A / 255.0f;\n"
                "  unsigned raw_color = 0x1A1C21;\n"
                "  unsigned mask = raw_color & 0x00FFFFFFu;\n"
                "}\n",
                encoding="utf-8",
            )
            (repo / "src/celbotao.c").write_text(
                "void cel(GfxRect r) { gfx_cor(r, 0, 1, 1, 1, 1); }\n",
                encoding="utf-8",
            )

            proc = subprocess.run(
                [sys.executable, "-I", str(RETRATO), "--repo", str(repo), "--json"],
                text=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
            )
            self.assertEqual(proc.returncode, 0, proc.stderr)
            rep = json.loads(proc.stdout)

            # Read-only: nv_tokens.h intacto (tokens mortos nao apagados)
            self.assertEqual(nv_h.read_text(encoding="utf-8"), nv_h_content)
            self.assertEqual(rep["tokens"]["total"], 3)
            self.assertEqual(rep["tokens"]["usados"], 1)
            self.assertEqual(rep["tokens"]["mortos"], ["NV_C_AC_UNUSED", "NV_C_GLASS_DEAD"])
            self.assertEqual(rep["tokens"]["mortos_glass"], ["NV_C_GLASS_DEAD"])

            self.assertEqual(rep["includes"]["c_total"], 2)
            self.assertEqual(rep["includes"]["c_incluem_nv_tokens"], 1)

            self.assertEqual(rep["cores"]["chamadas_com_nv"], 1)
            self.assertEqual(rep["cores"]["chamadas_3_numeros_soltos"], 2)
            self.assertEqual(rep["cores"]["linhas_div_255"], 1)
            self.assertEqual(rep["cores"]["linhas_div_255_hex"], 1)
            self.assertEqual(rep["cores"]["linhas_hex_sem_nv_cor"], 1)
            self.assertEqual(rep["cores"]["linhas_hex_sem_nv_nao_cor"], 1)

            self.assertEqual(rep["mestres"]["registrados_total"], 2)
            self.assertEqual(rep["mestres"]["citados_em_src"], 1)
            self.assertEqual(rep["mestres"]["citados_ids"], ["UNmlY"])
            self.assertEqual([m["id"] for m in rep["mestres"]["sem_marca"]], ["KMFGx"])
            self.assertEqual(rep["mestres"]["marcacoes_em_src"][0]["funcao"], "ui_action_btn")

            self.assertTrue(rep["design_md"]["existe"])
            self.assertEqual(rep["design_md"]["vars_citadas"], 2)
            self.assertEqual(rep["design_md"]["vars_no_json"], 2)
            self.assertEqual(rep["design_md"]["hex_citados"], 2)
            self.assertEqual(rep["design_md"]["hex_no_header"], 1)
            self.assertEqual(rep["design_md"]["hex_faltando"], ["#ABCDEF"])

            self.assertTrue(rep["pencil_vars"]["registra_md5"])
            self.assertEqual(rep["pencil_vars"]["lib_md5"], "616722bdb3b9b4b4e8d5b13513d9118a")
            self.assertEqual([f["arquivo"] for f in rep["arquivos_tv"]], ["src/tela.c"])

    def test_retrato_arvore_real_do_repo(self):
        tokens_h = RAIZ / "src/nv_tokens.h"
        before_sha = hashlib.sha256(tokens_h.read_bytes()).hexdigest()

        proc_txt = subprocess.run(
            [sys.executable, "-I", str(RETRATO), "--repo", str(RAIZ)],
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        self.assertEqual(proc_txt.returncode, 0, proc_txt.stderr)
        self.assertIn("Retrato de Tokens & Materiais (TV)", proc_txt.stdout)
        self.assertIn("Tokens mortos", proc_txt.stdout)
        self.assertIn("NV_C_GLASS* mortos", proc_txt.stdout)
        self.assertIn("Por arquivo de TV", proc_txt.stdout)

        proc_json = subprocess.run(
            [sys.executable, "-I", str(RETRATO), "--repo", str(RAIZ), "--json"],
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        self.assertEqual(proc_json.returncode, 0, proc_json.stderr)
        rep = json.loads(proc_json.stdout)

        self.assertEqual(hashlib.sha256(tokens_h.read_bytes()).hexdigest(), before_sha)
        self.assertGreaterEqual(rep["tokens"]["total"], 300)
        self.assertGreater(rep["tokens"]["usados"], 0)
        self.assertGreater(rep["tokens"]["mortos_total"], 0)
        self.assertEqual(
            rep["tokens"]["usados"] + rep["tokens"]["mortos_total"],
            rep["tokens"]["total"],
        )
        self.assertEqual(rep["tokens"]["mortos_glass_total"], 7)
        self.assertGreaterEqual(rep["includes"]["c_total"], 500)
        self.assertGreater(rep["includes"]["c_incluem_nv_tokens"], 0)
        self.assertGreater(rep["cores"]["chamadas_com_nv"], 0)
        self.assertGreater(rep["cores"]["chamadas_3_numeros_soltos"], 0)
        self.assertGreater(rep["cores"]["linhas_div_255"], 0)
        self.assertGreater(rep["cores"]["linhas_hex_sem_nv_cor"], 0)
        self.assertGreater(rep["cores"]["linhas_hex_sem_nv_nao_cor"], 0)
        self.assertTrue(rep["pencil_vars"]["existe"])
        self.assertFalse(rep["pencil_vars"]["registra_md5"])
        self.assertGreater(rep["arquivos_tv_total"], 100)


suite = unittest.defaultTestLoader.loadTestsFromTestCase(TestRunGatesFalseGreen)
suite.addTests(unittest.defaultTestLoader.loadTestsFromTestCase(TestRetratoTokens))
res = unittest.TextTestRunner(verbosity=2).run(suite)
sys.exit(0 if res.wasSuccessful() else 1)
PY
