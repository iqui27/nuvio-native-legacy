#!/usr/bin/env python3
"""A regra unica dos avisos da ilha, no app e no player.

Le o codigo, sem compilar (cerca de 2 s). Regra em docs/ui-direto/ILHA-FOLHA-640.md:
  1. todo aviso do player leva icone e PLR_TOM_*; o tom nunca sai de um numero solto;
  2. INFO e LIMITE no app levam o icone do assunto, nunca NULL;
  3. ILHA_ACENTO so em novidade ou convite (NOVIDADES abaixo);
  4. o Sense tem uma marca so na ilha: aj_sparkles;
  5. a frase cabe inteira, em portugues e em ingles, na largura do aviso;
  6. o icone existe em deploy/app/art/icones;
  7. a mesma frase tem o mesmo icone e a mesma cor no app e no player.
"""
import pathlib
import re
import struct
import sys

RAIZ = pathlib.Path(__file__).resolve().parent.parent
SRC = RAIZ / "src"
ICONES = RAIZ / "deploy/app/art/icones"
# Quem pode usar o acento: algo novo que chegou, ou um convite que espera resposta.
NOVIDADES = {
    "avisos.c", "caca.c", "diarionuvem.c", "dormiuilha.c", "enquete.c", "extplayer.c",
    "guialembrete.c", "ilhasalvar.c", "ilhasinais.c", "juntosui.c", "travarede.c", "travaui.c",
}
TOM_DO_TIPO = {
    "ILHA_INFO": "PLR_TOM_INFO", "ILHA_LIMITE": "PLR_TOM_LIMITE", "ILHA_ACENTO": "PLR_TOM_NOVO",
    "ILHA_ERRO": "PLR_TOM_FALHA", "ILHA_OK": "PLR_TOM_FEITO",
}
erros = []


def erro(onde, msg):
    erros.append(f"{onde}: {msg}")


def argumentos(s, i):
    """Os argumentos da chamada cujo '(' termina em i; devolve (lista, fim)."""
    args, prof, texto, ini = [], 1, False, i
    while prof:
        c = s[i]
        if texto:
            if c == "\\":
                i += 1
            elif c == '"':
                texto = False
        elif c == '"':
            texto = True
        elif c in "([{":
            prof += 1
        elif c in ")]}":
            prof -= 1
            if not prof:
                args.append(s[ini:i])
        elif c == "," and prof == 1:
            args.append(s[ini:i])
            ini = i + 1
        i += 1
    return [re.sub(r"\s+", " ", a).strip() for a in args], i


def larguras(caminho):
    b = caminho.read_bytes()
    n = struct.unpack(">H", b[4:6])[0]
    t = {b[12 + 16 * k:16 + 16 * k]: struct.unpack(">II", b[20 + 16 * k:28 + 16 * k]) for k in range(n)}
    em = struct.unpack(">H", b[t[b"head"][0] + 18:t[b"head"][0] + 20])[0]
    nh = struct.unpack(">H", b[t[b"hhea"][0] + 34:t[b"hhea"][0] + 36])[0]
    hm = [struct.unpack(">H", b[t[b"hmtx"][0] + 4 * k:t[b"hmtx"][0] + 4 * k + 2])[0] for k in range(nh)]
    c0, mapa = t[b"cmap"][0], {}
    for k in range(struct.unpack(">H", b[c0 + 2:c0 + 4])[0]):
        o = c0 + struct.unpack(">I", b[c0 + 8 + 8 * k:c0 + 12 + 8 * k])[0]
        if struct.unpack(">H", b[o:o + 2])[0] != 12:
            continue
        for g in range(struct.unpack(">I", b[o + 12:o + 16])[0]):
            a, z, gl = struct.unpack(">III", b[o + 16 + 12 * g:o + 28 + 12 * g])
            for u in range(a, z + 1):
                mapa[u] = gl + u - a
    assert mapa, f"{caminho.name}: sem cmap formato 12"
    return lambda s, corpo: sum(hm[min(mapa.get(ord(ch), 0), nh - 1)] for ch in s) * corpo / em


def desescapar(s):
    s = re.sub(r"((?:\\x[0-9a-f]{2})+)", lambda m: bytes.fromhex(m.group(1).replace("\\x", "")).decode(), s)
    return s.replace('\\"', '"').replace("%%", "%")


EXEMPLO = {"%s": "Ruptura", "%d": "210", "%c": "+", "%u": "1"}


def preencher(s):
    return re.sub(r"%\.?\d*[sdcu]", lambda m: EXEMPLO.get("%" + m.group(0)[-1], "0"), s)


def numero(arq, nome):
    return float(re.search(rf"#define {nome}\s+([\d.]+)", (SRC / arq).read_text()).group(1))


def main():
    teto, corpo = numero("layout.h", "NV_ILHA_TEXTO_MAX"), numero("nv_tokens.h", "NV_TXT_BODY_L_SIZE")
    mede = larguras(RAIZ / "deploy/app/fonts/InterDisplay-Medium.ttf")
    par = r'"((?:[^"\\]|\\.)*)"'
    ing = dict(re.findall(rf"^  \{{ {par}, {par} \}},$", (SRC / "idioma_tab.h").read_text(), re.M))
    pt = dict(re.findall(rf"^  \{{ {par}, {par} \}},$", (SRC / "audioext_pt.inc").read_text(), re.M))
    faixas = dict(re.findall(rf"#define (FT_\w+)\s+{par}", (SRC / "faroltexto.h").read_text()))
    vistos, icones, n = {}, set(), 0

    def frase(onde, arg, ant):
        """Mede as frases literais do aviso; `ant` = o trecho antes, para o snprintf."""
        chaves = re.findall(rf"i18n\({par}\)", arg) + [faixas[k] for k in re.findall(r"i18n\((FT_\w+)\)", arg)]
        for m in re.finditer(r"i18n\(([^()]*\?[^()]*)\)", arg):
            chaves += re.findall(par, m.group(1).split("?", 1)[1])
        if not chaves and re.fullmatch(r"\w+", arg):
            uso = [m for m in re.finditer(rf"snprintf\({arg}, sizeof {arg}, (?=.*i18n)", ant)]
            if uso:
                a, _ = argumentos(ant + ")", uso[-1].start() + len("snprintf("))
                chaves += re.findall(par, a[2]) if "i18n" in a[2] else re.findall(rf"i18n\({par}\)", " ".join(a[3:4]))
        for k in chaves:
            for lingua, v in (("pt", pt.get(k, k)), ("en", ing.get(k) or k)):
                w = mede(preencher(desescapar(v)), corpo)
                if w > teto:
                    erro(onde, f"frase de {w:.0f} px ({lingua}), teto {teto:.0f}: {v}")
        return chaves

    for arq in sorted(p for p in SRC.rglob("*") if p.suffix in (".c", ".inc", ".m")):
        s = arq.read_text(errors="replace")
        for m in re.finditer(r"\b(player_toast_ex|player_toast|ilha_avisar)\(", s):
            args, _ = argumentos(s, m.end())
            onde = f"{arq.relative_to(RAIZ)}:{s.count(chr(10), 0, m.start()) + 1}"
            if args[0].startswith(("const char", "char")) or "NULL, 0" in ", ".join(args[-2:]) and arq.name == "player.c":
                continue
            n += 1
            ant = s[max(0, m.start() - 2500):m.start()]
            if m.group(1) == "player_toast":
                erro(onde, "aviso do player sem icone nem tom: use player_toast_ex")
                continue
            if m.group(1) == "player_toast_ex":
                chaves, icone, tom = frase(onde, args[0], ant), args[2], args[3]
                if "PLR_TOM_" not in tom:
                    erro(onde, f"tom sem PLR_TOM_*: {tom}")
                if icone == "NULL":
                    erro(onde, "aviso sem icone")
            else:
                chaves, icone, tom = frase(onde, args[3], ant), args[2], TOM_DO_TIPO.get(args[1], args[1])
                if icone == "NULL" and args[1] in ("ILHA_INFO", "ILHA_LIMITE", "ILHA_ACENTO"):
                    erro(onde, f"{args[1]} sem o icone do assunto")
            if "aj_farol" in icone or "aj_gauge" in icone:
                erro(onde, "o Sense usa aj_sparkles na ilha")
            icones |= {(onde, i) for i in re.findall(r'"([\w-]+)"', icone)}
            if len(chaves) == 1 and re.fullmatch(r'"[\w-]+"', icone) and re.fullmatch(r"PLR_TOM_\w+", tom):
                ja = vistos.setdefault(chaves[0], (icone, tom, onde))
                if ja[:2] != (icone, tom):
                    erro(onde, f"«{chaves[0]}» sai {icone} {tom}, e em {ja[2]} sai {ja[0]} {ja[1]}")
        for m in re.finditer(r"ILHA_ACENTO", s):
            if arq.name not in NOVIDADES and arq.name != "ilha.c":
                erro(f"{arq.relative_to(RAIZ)}:{s.count(chr(10), 0, m.start()) + 1}", "ILHA_ACENTO e so para novidade ou convite")
    for onde, i in sorted(icones):
        if not (ICONES / f"{i}.png").exists() and i != "check":
            erro(onde, f"icone sem arquivo: {i}")
    assert n > 150, f"so {n} avisos lidos: o leitor quebrou"
    if erros:
        print("\n".join(erros))
        print(f"FAIL: ilha_avisos_regra ({len(erros)} de {n} avisos)")
        return 1
    print(f"PASS: ilha_avisos_regra ({n} avisos)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
