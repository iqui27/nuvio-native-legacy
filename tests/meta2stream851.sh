#!/bin/sh
# Prova /meta -> /stream do caso misto (#851) com assercoes duras, em duas
# revisoes: a arvore de trabalho (com o patch) e a base explicita
# 5e1a886ff (integracao/2.1 anterior ao patch), fixada no script.
#
# Estagio 1: JSON /meta sintetico -> parsearEpisodios (producao) -> catalogo
#            (producao) -> cat_id_stream -> vid do episodio sem id.
# Estagio 2: o vid alimenta o worker de producao (fioFontes em addons.c); o
#            pedido e capturado no dobro de transporte local — nenhuma URL e
#            montada pelo teste.
#
# O teste FALHA na base limpa e PASSA no head: as assercoes abaixo so valem
# para o comportamento corrigido.
set -e
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

flags="-std=gnu11 -O1 -g -pthread -Isrc -ffunction-sections -fdata-sections -DNV_TPK -I/usr/include/SDL2 -include src/tpk.h -Wl,--gc-sections"

# estagio 2 nao depende do catalogo: compila uma vez so
cc $flags tests/meta2stream851_worker.c src/idcanal.c src/js.c src/jsw.c src/watchstate.c src/addonstats.c src/fontefalha.c src/addonmodo.c tests/farol_ev_stub.c -o "$work/worker" -lpthread

rodar() {  # $1 = catalogo.c a usar, $2 = rotulo; imprime "caso<TAB>pedido-emitido"
  cc $flags "$1" src/cwordem.c tests/meta2stream851.c src/cotacat.c src/js.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c src/metaep.c src/idcanal.c tests/discovery_boundary_stub.c -o "$work/cadeia" -lpthread 2>/dev/null
  "$work/cadeia" 2>/dev/null | grep "	" | while IFS="$(printf '\t')" read -r caso vid; do
    if [ "$vid" = "(vazio)" ]; then
      printf '%s\t%s\n' "$caso" "(sem pedido)"
    else
      pedido=$("$work/worker" "$vid" series 2>/dev/null | grep '^https://')
      printf '%s\t%s\n' "$caso" "$pedido"
    fi
  done
}

conferir() {  # $1 = saida de rodar, $2.. = pares caso=url-esperada via stdin aqui nao; uso: conferir "$out" "$esperado_file"
  :
}

# --- head (arvore de trabalho) ---
out_head=$(rodar src/catalogo.c head)
printf '%s\n' "$out_head" | sed 's/^/head: /'

# --- base limpa: revisao explicita ANTERIOR ao patch, fixada no teste ---
# Nao se usa HEAD^: depois do merge ou de commits empilhados o pai pode ja
# conter a correcao e a comparacao ficaria cega. A base e o SHA da
# integracao/2.1 em que o patch foi escrito.
BASE_SHA=5e1a886ffac8c27c37b543a8d6dea5b05dd27583
git show "$BASE_SHA":src/catalogo.c > "$work/catalogo_base.c"
out_base=$(rodar "$work/catalogo_base.c" base)
printf '%s\n' "$out_base" | sed 's/^/base: /'

# --- assercoes duras no head ---
falha=0
espera() {  # $1 caso, $2 sufixo de URL esperado
  linha=$(printf '%s\n' "$out_head" | grep "^$1	")
  case "$linha" in
    *"$2") : ;;
    *) printf 'FALHA head: %s — esperava ...%s, veio: %s\n' "$1" "$2" "$linha"; falha=1 ;;
  esac
}
espera "cartoon irmaos t:e" "/stream/series/kartoons:abc123:1:5.json"
espera "irmao absoluto"     "/stream/series/cnc:toon99:5.json"
espera "irmao incoerente"   "/stream/series/kartoons:abc123:5.json"
espera "irmaos opacos"      "/stream/series/kartoons:abc123:5.json"
espera "anime"              "/stream/series/kitsu:41370:5.json"
# ID explicito real do CNCVerse/Toonix (64 bytes): nunca sai cortado nem como apelido interno
espera "cnc explicito 64"   "/stream/series/cnc:VG9vbml4OjpodHRwczovL3Rvb25peC5ib25kL3Nob3cvZG9yYWVtb24vMC8x.json"
# duplicata contraditoria (as duas ordens) -> formato antigo; identica -> sinal vale
espera "dup t:e primeiro"     "/stream/series/kartoons:abc123:5.json"
espera "dup abs primeiro"     "/stream/series/kartoons:abc123:5.json"
espera "dup identica"         "/stream/series/kartoons:abc123:1:5.json"
# completo de 63 bytes vira evidencia (t:e); clipado com a mesma cara, nao
espera "completo 63 bytes"      ":1:5.json"
espera "clipado mesma cara"     "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:5.json"
# cruzamento: contradicao derruba a inferencia nas duas ordens e nas duas bases;
# longo identico preserva o sinal do irmao valido
espera "cruz canonico 1o"       "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:5.json"
espera "cruz sufixo 1o"         "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:5.json"
espera "cruz longo identico"    "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:1:5.json"
espera "outra base 2o"          "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:5.json"
espera "outra base 1o"          "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:5.json"
# divergencia depois do byte 255: contradicao nas duas ordens; identico longo nao
espera "byte255 diverge 1o"      "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:5.json"
espera "byte255 diverge 2o"      "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:5.json"
espera "byte255 identico"        "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:1:5.json"
# vazio primeiro: contradicao X x Y conta nas duas ordens; identico nao
espera "vazio1o canon depois suf" "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:5.json"
espera "vazio1o suf depois canon" "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:5.json"
espera "vazio1o identico"        "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx:1:5.json"

# assercao negativa: o clipado jamais pode sair no formato t:e
linha_clip=$(printf '%s
' "$out_head" | grep "^clipado mesma cara	")
case "$linha_clip" in
  *":1:5.json") printf 'FALHA head: clipado virou evidencia: %s
' "$linha_clip"; falha=1 ;;
  *) : ;;
esac

# --- a base limpa NAO pode satisfazer a assercao central: sensibilidade ---
linha_base=$(printf '%s\n' "$out_base" | grep "^cartoon irmaos t:e	")
case "$linha_base" in
  *"/stream/series/kartoons:abc123:1:5.json")
    printf 'FALHA sensibilidade: base limpa emitiu o formato corrigido\n'; falha=1 ;;
  *"/stream/series/kartoons:abc123:5.json")
    printf 'sensibilidade ok: base emite o formato antigo, head o corrigido\n' ;;
  *)
    printf 'FALHA base inesperada: %s\n' "$linha_base"; falha=1 ;;
esac
# controle: a duplicata identica tambem separa as revisoes (base: antigo)
linha_dup=$(printf '%s\n' "$out_base" | grep "^dup identica	")
case "$linha_dup" in
  *"/stream/series/kartoons:abc123:5.json") : ;;
  *) printf 'FALHA controle dup identica na base: %s\n' "$linha_dup"; falha=1 ;;
esac

[ "$falha" = 0 ] && printf 'PASS meta2stream851\n' || { printf 'FAIL meta2stream851\n'; exit 1; }
