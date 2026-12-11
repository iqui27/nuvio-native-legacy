#!/bin/bash
# Regressoes P1/P2 da revisao da PR #1036 (estatico + farolilha/senseacao C + ASan/UBSan).
set -euo pipefail
cd "$(dirname "$0")/.."

python3 - <<'PY'
import pathlib, re, sys

for rel in ("src/senseui.c", "src/explorar.c"):
    src = pathlib.Path(rel).read_text(encoding="utf-8")
    for m in re.finditer(r"\b(txt_linha(?:_corta)?(?:_bruta)?(?:_familia)?)\s*\(", src):
        fn = m.group(1)
        i = m.end()
        depth = 1
        in_str = False
        esc = False
        while i < len(src) and depth > 0:
            ch = src[i]
            if in_str:
                if esc:
                    esc = False
                elif ch == "\\":
                    esc = True
                elif ch == '"':
                    in_str = False
            else:
                if ch == '"':
                    in_str = True
                elif ch == "(":
                    depth += 1
                elif ch == ")":
                    depth -= 1
            i += 1
        args = src[m.end():i - 1]
        if not re.search(r",\s*255(?:\s*,|\s*$)", args):
            sys.exit(f"ERRO {rel}: chamada {fn} com a != 255: {args!r}")

senseui = pathlib.Path("src/senseui.c").read_text(encoding="utf-8")
if '"Why"' in senseui:
    sys.exit('ERRO src/senseui.c ainda contem literal "Why" hardcoded')
appc = pathlib.Path("src/app.c").read_text(encoding="utf-8")
if "senseui_encerrar()" not in appc:
    sys.exit("ERRO src/app.c nao chama senseui_encerrar()")
tab = pathlib.Path("src/idioma_tab.h").read_text(encoding="utf-8")
if '{ "Por quê", "Why" }' not in tab:
    sys.exit("ERRO src/idioma_tab.h sem chave Por quê -> Why")
if "A reserva de reprodução é medida" not in tab:
    sys.exit("ERRO src/idioma_tab.h sem correcao 'é medida'")
PY

flags=(-std=gnu11 -O1 -g -Isrc -pthread -Wall -Wextra -Werror -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

work="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sense-rev-p1.XXXXXX")"
trap 'rm -rf "$work"' EXIT

cat > "$work/rev_p1_test.c" <<'EOF'
#include "farolilha.h"
#include "senseacao.h"
#include "idioma.h"
#include "idiomacod.h"
#include "rede.h"
#include "lembrete.h"
#include <assert.h>
#include <math.h>
#include <string.h>

int ajustes_idioma(void) { return IDIOMA_EN; }
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  (void)p;
  if (r) memset(r, 0, sizeof *r);
  return 0;
}
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
RedePararEstado rede_parar_trocar(int (*parar)(void *), void *usuario) {
  (void)parar; (void)usuario;
  return (RedePararEstado){0};
}
int lembrete_achar(const char *canal, time_t ini, const char *titulo) {
  (void)canal; (void)ini; (void)titulo;
  return -1;
}
int lembrete_alternar(const char *canal, const char *nome, const char *titulo,
                      const char *base, time_t ini, time_t fim) {
  (void)canal; (void)nome; (void)titulo; (void)base; (void)ini; (void)fim;
  return 0;
}

int main(void) {
  SenseResposta r1 = {0}, r2 = {0};

  // P2-06: smooth novaCapaAlpha from tSpreadIni (no initial step jump)
  int tSpread = FAROL_FM1_COLLAPSE_MS + FAROL_FM1_ROLL_MS + 470;
  FarolFm1Pose p0 = {0}, p1 = {0}, pMid = {0}, pEnd = {0};
  farolilha_fm1_amostrar(tSpread - 1, 0, 0, &p0);
  farolilha_fm1_amostrar(tSpread, 0, 0, &p1);
  farolilha_fm1_amostrar(tSpread + 45, 0, 0, &pMid);
  farolilha_fm1_amostrar(tSpread + 120, 0, 0, &pEnd);
  assert(fabsf(p0.novaCapaAlpha) < 0.001f);
  assert(fabsf(p1.novaCapaAlpha) < 0.001f);
  assert(pMid.novaCapaAlpha > 0.4f && pMid.novaCapaAlpha < 0.6f);
  assert(fabsf(pEnd.novaCapaAlpha - 1.0f) < 0.001f);

  // P2-06: typo fix e medida -> é medida + P1-06 i18n Why
  assert(strcmp(i18n("Por quê"), "Why") == 0);
  assert(strstr(i18n("A reserva de reprodução é medida de novo a cada fonte: fontes mais lentas enchem menos e travam antes. Prefira as primeiras da lista, com melhor taxa."),
                "measured again") != NULL);

  // P2-06: resolver_local + pedir_local mix path cleanly initializes mix response
  senseacao_iniciar();
  senseacao_resolver_local("mix de comédia", &r1);
  assert(r1.nBlocos >= 1 && r1.blocos[0].tipo == SENSE_B_MIX);
  senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_MIX, .arg = 0 });
  assert(senseacao_estado(&r2) == SENSE_EST_PRONTO);
  assert(r2.nBlocos >= 1 && r2.blocos[0].tipo == SENSE_B_MIX);
  senseacao_encerrar();
  return 0;
}
EOF

ccbin="${CC:-cc}"
link=()
sistema="$(uname -s)"
if [ "$sistema" = Darwin ] && [ -f /opt/homebrew/include/SDL2/SDL.h ]; then
  flags+=(-I/opt/homebrew/include)
fi
"$ccbin" "${flags[@]}" -c src/senseacao.c -o "$work/senseacao.o"
if [ "$sistema" = Darwin ]; then
  weak="$(nm -um "$work/senseacao.o" | awk '$2 == "weak" && $3 == "external" {print $4}')"
  while IFS= read -r sim; do
    if [ -n "$sim" ]; then link+=("-Wl,-U,$sim"); fi
  done <<< "$weak"
fi
"$ccbin" "${flags[@]}" "$work/rev_p1_test.c" "$work/senseacao.o" src/farolilha.c src/js.c src/idioma.c "${link[@]}" -lm -o "$work/teste"
"$work/teste"
echo "sense_revisao_p1: tudo ok (SANITIZE=${SANITIZE:-0})"
