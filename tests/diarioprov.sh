#!/bin/bash
# Provas das intencoes de envio no mesmo registro duravel da edicao do Diario.
# Uso: diarioprov.sh [dir-fontes-alternativo]
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
SRC="${1:-src}"
out="${TMPDIR:-/tmp}/nuvio-diarioprov-tests"
cc ${flags[@]+"${flags[@]}"} "$SRC/diario.c" src/diarionomes.c tests/stub_fichameta.c src/js.c src/jsw.c \
  tests/diarioprov.c tests/dados_ler_estado_stub.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -lpthread 2>/dev/null

# A) edicao dispara na hora; crash em voo; arranque refaz e conclusao limpa
RUN="${TMPDIR:-/tmp}/dprov-a"; rm -rf "$RUN"; mkdir -p "$RUN"
PROV_DIR="$RUN" "$out" A1 2>/dev/null
CAP="$RUN/dados/captura.txt"
test -f "$CAP" || { echo "FALHOU-A: edicao aceita nao disparou na hora"; exit 1; }
grep -q 'ENVIO d0 .*nota=8' "$CAP" || { echo "FALHOU-A: sem envio trakt da nota 8 na hora"; exit 1; }
rm -f "$CAP"
PROV_DIR="$RUN" "$out" A2 >/dev/null 2>/dev/null
test -f "$CAP" || { echo "FALHOU-A: arranque nao refez o envio — perda permanente"; exit 1; }
grep -q 'nota=8' "$CAP" || { echo "FALHOU-A: replay sem a nota 8"; exit 1; }
echo "cenario A (dispara na hora + restart refaz): OK"

# B) 8 -> 6 -> 8: conclusao antiga nao apaga edicao mais nova nem de mesmo valor
RUN="${TMPDIR:-/tmp}/dprov-b"; rm -rf "$RUN"; mkdir -p "$RUN"
PROV_DIR="$RUN" "$out" B >/dev/null 2>/dev/null || { echo "FALHOU-B"; exit 1; }
echo "cenario B (8-6-8: rev distintas, confirmacao antiga nao apaga nova): OK"

# C) flush do principal nao encerra pendencia de provedor; restart recupera
RUN="${TMPDIR:-/tmp}/dprov-c"; rm -rf "$RUN"; mkdir -p "$RUN"
PROV_DIR="$RUN" "$out" C1 2>/dev/null || { echo "FALHOU-C1"; exit 1; }
rm -f "$RUN/dados/captura.txt"
PROV_DIR="$RUN" "$out" C2 >/dev/null 2>/dev/null
grep -q 'nota=7' "$RUN/dados/captura.txt" 2>/dev/null || { echo "FALHOU-C: restart pos-flush nao recuperou a intencao"; exit 1; }
echo "cenario C (flush nao encerra; restart recupera): OK"

# D) restart imediato apos o unico registro duravel
RUN="${TMPDIR:-/tmp}/dprov-d"; rm -rf "$RUN"; mkdir -p "$RUN"
PROV_DIR="$RUN" "$out" D1 2>/dev/null || { echo "FALHOU-D1"; exit 1; }
rm -f "$RUN/dados/captura.txt"
PROV_DIR="$RUN" "$out" D2 >/dev/null 2>/dev/null
grep -q 'nota=9' "$RUN/dados/captura.txt" 2>/dev/null || { echo "FALHOU-D: restart imediato nao recuperou"; exit 1; }
echo "cenario D (crash imediato apos write-ahead: recupera): OK"

# E) revogado: arranque nao reenvia
RUN="${TMPDIR:-/tmp}/dprov-e"; rm -rf "$RUN"; mkdir -p "$RUN"
PROV_DIR="$RUN" "$out" E1 2>/dev/null || { echo "FALHOU-E1"; exit 1; }
rm -f "$RUN/dados/captura.txt"
PROV_DIR="$RUN" "$out" E2 >/dev/null 2>/dev/null
if test -f "$RUN/dados/captura.txt" && grep -q 'ENVIO d0' "$RUN/dados/captura.txt"; then
  echo "FALHOU-E: envio apos revogacao"; exit 1
fi
echo "cenario E (revogado: nada sai): OK"

# F) vinculo ao dono original: conclusao tardia apos troca de conta limpa o
# bit no journal do dono que despachou — nunca no da conta nova
RUN="${TMPDIR:-/tmp}/dprov-f"; rm -rf "$RUN"; mkdir -p "$RUN"
PROV_DIR="$RUN" "$out" F >/dev/null 2>&1 || { echo "FALHOU-F"; exit 1; }
echo "cenario F (conclusao vinculada ao dono original): OK"

# G) journal ilegivel = desconhecido: revogar falha honesto, arquivo intocado,
# reenvio incerto suspenso no restart
RUN="${TMPDIR:-/tmp}/dprov-g"; rm -rf "$RUN"; mkdir -p "$RUN"
PROV_DIR="$RUN" "$out" G1 >/dev/null 2>&1 || { echo "FALHOU-G1"; exit 1; }
rm -f "$RUN/dados/captura.txt"
PROV_DIR="$RUN" "$out" G2 >/dev/null 2>&1 || { echo "FALHOU-G2"; exit 1; }
echo "cenario G (ilegivel: sem sucesso falso, reenvio suspenso, arquivo intocado): OK"


# H) contador de revisao vinculado ao dono: troca de conta em processo vivo
# nao mistura as sequencias
RUN="${TMPDIR:-/tmp}/dprov-h"; rm -rf "$RUN"; mkdir -p "$RUN"
PROV_DIR="$RUN" "$out" H >/dev/null 2>&1 || { echo "FALHOU-H"; exit 1; }
echo "cenario H (contador de revisao por dono): OK"

RUN="${TMPDIR:-/tmp}/dprov-i"; rm -rf "$RUN"; mkdir -p "$RUN"
PROV_DIR="$RUN" "$out" I1
PROV_DIR="$RUN" "$out" I2
for dest in 0 1; do
  for caso in 'p1 8' 'p2 8' 'p1 7'; do
    read -r perfil nota <<< "$caso"
    test "$(grep -c "ENVIO d$dest $perfil .*nota=$nota rev=1 " "$RUN/dados/captura.txt")" = 1
  done
done
echo "cenario I (rev=1 em dois donos e dois perfis, apenas um envio por destino; recusa inicial retentada): OK"

RUN="$(mktemp -d "${TMPDIR:-/tmp}/dprov-v2.XXXXXX")"
trap 'rm -rf "$RUN"' EXIT
for caso in J K L; do
  mkdir "$RUN/$caso"
  for fase in 1 2; do PROV_DIR="$RUN/$caso" "$out" "$caso$fase"; done
done
CAP="$RUN/J/dados/captura.txt"
test "$(wc -l < "$CAP")" -eq 2
for dest in 0 1; do
  test "$(grep -c "ENVIO d$dest p1 tt6601:0:0 nota=8 rev=1 " "$CAP")" = 1
done
echo 'cenario J (tags + movida com tombstone falhando + reinicio: outra sessao fica e cada destino recebe uma vez): OK'
echo 'cenario K (tombstone local vence nota pendente com cancelamento falhando): OK'
echo 'cenario L (espelho local e limpeza da nota substituem a intencao antiga): OK'

RUN_M="$(mktemp -d "${TMPDIR:-/tmp}/dprov-m.XXXXXX")"
PROV_DIR="$RUN_M" "$out" M
rm -rf "$RUN_M"
echo 'cenario M (recibo concluido nao rele journal periodicamente, mantem idempotencia e limpeza): OK'

falhou=0
for fase1 in N1 N1-explicita; do
  mkdir "$RUN/$fase1"
  PROV_DIR="$RUN/$fase1" "$out" "$fase1"
  PROV_DIR="$RUN/$fase1" "$out" N2
  CAP="$RUN/$fase1/dados/captura.txt"
  nota=$(awk '/ENVIO d0 .*tt6601:0:0 nota=/{sub("nota=", "", $5); ultima=$5} END{print ultima}' "$CAP")
  echo "$fase1: nota final no destino 0 apos reinicio: $nota (esperada: 8)"
  if test "$nota" != 8 || grep -q 'ENVIO d0 .*tt6601:0:0 nota=5' "$CAP"; then
    echo "FALHOU-$fase1: reenvio antigo sobrescreveu a nota nova"
    falhou=1
  fi
  grep -q 'ENVIO d1 .*tt6601:0:0 nota=5' "$CAP"
  test "$(grep -c 'ENVIO d1 ' "$CAP")" -eq 1
done
test "$falhou" = 0
echo 'cenario N (nota nova sincronizada vence reenvio antigo; preserva o outro destino): OK'

echo "tests/diarioprov: OK"
