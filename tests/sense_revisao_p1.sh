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

# R2-P1-01: sessao do sofa define targetsBlocoAtual = 0 nas pilulas de bl0 e restaura -1
m_sofa = re.search(
    r"pilulas da sessao do sofa, depois da grade.*?if \(nCriadas > 0\)",
    senseui,
    re.S,
)
if not m_sofa:
    sys.exit("ERRO src/senseui.c sem bloco das pilulas da sessao do sofa")
bloco_sofa = m_sofa.group(0)
p_set0 = bloco_sofa.find("targetsBlocoAtual = 0;")
p_loop = bloco_sofa.find("for (int k = 0; k < bl0->nFatos; k++)")
p_rest = bloco_sofa.find("targetsBlocoAtual = -1;", p_loop)
if p_set0 < 0 or p_loop < 0 or p_rest < 0 or not (p_set0 < p_loop < p_rest):
    sys.exit("ERRO R2-P1-01: targetsBlocoAtual = 0/-1 ausente ou fora de ordem na sessao do sofa")

for trel in ("tests/fluxo04_dock_contract.c", "tests/fluxo04_overlay_shot.c"):
    tsrc = pathlib.Path(trel).read_text(encoding="utf-8")
    for sym in ("senseui_shot_sofa_pills_visiveis", "senseui_shot_targ_bloco"):
        if sym not in tsrc:
            sys.exit(f"ERRO {trel} sem assercao {sym} (R2-P1-01)")

# R2-P2-04: o historico do buffer nao pode usar divisor de vidro no Solido. A
# prancha padeP (22/12) nao tem linhas de grade; se alguma voltar, o fio de 1 px
# tem de sair de tokBorda().
m_buf = re.search(r"static void desenharGraficoBuffer\(.*?\n\}", senseui, re.S)
if not m_buf:
    sys.exit("ERRO src/senseui.c sem desenharGraficoBuffer")
corpo_buf = m_buf.group(0)
if "NV_C_GLASS_DIVIDER" in corpo_buf:
    sys.exit("ERRO R2-P2-04: desenharGraficoBuffer nao pode usar NV_C_GLASS_DIVIDER")
for fio in re.findall(r"\w+\(\(GfxRect\)\{[^}]*,\s*1\.0f\s*\}[^;]*;", corpo_buf):
    if "tokBorda()" not in fio:
        sys.exit(f"ERRO R2-P2-04: fio de 1 px do historico sem tokBorda(): {fio!r}")

# R2-P2-01: nenhuma das 36 chaves novas da PR #1036 permanece em stub T(k, k) nos 28 idiomas nao-PT
chaves_r2 = (
    " · sorteado de novo",
    "30 s atrás",
    "A reserva de reprodução é medida de novo a cada fonte: fontes mais lentas enchem menos e travam antes. Prefira as primeiras da lista, com melhor taxa.",
    "A resposta não chegou",
    "Anos 90",
    "Ao voltar a tocar, escolha outra fonte na lista — o diagnóstico acompanha se a nova também falhar.",
    "Barra = leitura EV_BUFFER na chegada · vazio = sem leitura",
    "Combinar · marque %d",
    "Combinar · marque mais %d",
    "Concluir escolha",
    "Concluir · %d de 5",
    "Escolha mais %d para concluir",
    "Fontes alternativas",
    "Histórico aplicado · %d mudança (não é o ajuste atual)",
    "Histórico aplicado · %d mudanças (não é o ajuste atual)",
    "Marque quem está assistindo. O Sense procura o que todos vão gostar.",
    "Mudar quem está no sofá",
    "O pedido demorou demais ou a rede falhou no meio. Tente de novo.",
    "Pacote aplicado · %d mudança",
    "Pacote aplicado · %d mudanças",
    "Pacote proposto · %d mudança, aplicadas juntas",
    "Pacote proposto · %d mudanças, aplicadas juntas",
    "Pacote verificado agora · %d mudança, aplicadas juntas",
    "Pacote verificado agora · %d mudanças, aplicadas juntas",
    "Passo %d de %d",
    "Pular",
    "Reserva alta",
    "Reserva baixa",
    "Sem acesso no momento",
    "Sem gráfico nesta sessão",
    "Suas marcas ficam quando você troca de página",
    "Ver saúde da TV",
    "Você pulou “Quanto tempo você tem?”.",
    "Vou conferir as fontes alternativas deste título.",
    "mostrar outras fontes",
    "pausa para encher a reserva",
)
for hp in sorted(pathlib.Path("src").glob("idioma_*.h")):
    if hp.name in ("idioma_tab.h", "idioma_ptpt.h"):
        continue
    htxt = hp.read_text(encoding="utf-8")
    for k in chaves_r2:
        if f'T("{k}", "{k}")' in htxt:
            sys.exit(f"ERRO R2-P2-01: {hp.name} ainda contem stub T(k, k) para {k!r}")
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
