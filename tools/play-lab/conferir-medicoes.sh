#!/bin/bash
# Confere as medições salvas. Não compila, não conecta a aparelhos e não recria o painel.
set -euo pipefail
cd "$(dirname "$0")/../.."
docs=docs/pesquisa/play-21-aparelhos
lab=tools/play-lab
mkv="$lab/promocao-android/matroska"

conferir() {
    printf 'Conferindo %s\n' "$*"
    if [ "${DETALHAR:-0}" = 1 ]; then
        python3 -B -E "$@"
    else
        python3 -B -E "$@" >/dev/null
    fi
}

conferir "$docs/test_painel.py"
conferir "$lab/tizen-tpk/conferir.py"
conferir "$docs/tizen-gestos/conferir.py"
conferir "$docs/tizen-controle/conferir.py"
conferir "$docs/tizen-integracao/conferir.py"
conferir "$docs/tizen-padrao/conferir.py"
conferir "$docs/tizen-estabilidade-rj/conferir.py"
conferir "$docs/tizen-estabilidade-uk/conferir.py"
conferir "$docs/tizen-estabilidade-rj/folga.py" "$docs/tizen-estabilidade-rj/tizen-estabilidade-rj-marcos.csv"
conferir "$lab/test_pares.py"
conferir "$lab/transporte/conferir.py"
conferir "$lab/transporte/test_transporte.py"
conferir "$lab/segmentos/conferir.py"
conferir "$lab/segmentos/conferir_av.py"
conferir "$lab/segmentos/test_segmentos.py"
conferir "$lab/faixas/conferir.py"
conferir "$lab/proximo-episodio/conferir.py"
conferir "$lab/proximo-episodio/resolucao/conferir.py"
conferir "$lab/grupo/conferir.py"
conferir "$lab/reserva100/auditar.py" "$lab/reserva100/dados"
conferir "$lab/retomada-qualidade/temporaria/verificar.py"
conferir "$lab/retomada-qualidade/temporaria/espera150/resumir.py" \
    "$lab/retomada-qualidade/temporaria/espera150/resultados.csv"
conferir "$lab/reserva-4k/test_reserva.py"
conferir "$lab/webos-preparo/conferir.py"
conferir tools/play-qoe/test_piloto.py
conferir tools/play-qoe/piloto.py --contagens tools/play-qoe/piloto-sintetico.json
conferir tools/play-qoe/test_android_tv.py
conferir tools/play-qoe/test_winscope.py
conferir "$lab/mkv-4k/tv/test_coletar.py"
conferir "$lab/mkv-4k/tv/test_tabela_local.py"
conferir "$lab/promocao-android/init-adaptativo/fim/conferir.py"
conferir "$mkv/resumir.py" "$mkv/resultados.csv"
conferir "$mkv/pedido-real/conferir.py" "$mkv/pedido-real/pedido.csv"
conferir "$mkv/prefixo/analise.py" "$mkv/prefixo/prefixo.csv"
conferir "$mkv/prefixo/analise.py" "$mkv/integrado/abertura.csv" --somente-abertura
conferir "$mkv/prefixo/analise.py" "$mkv/integrado/cauda.csv" --integrado
conferir "$mkv/prefixo/analise.py" "$mkv/integrado/ficha.csv" --ficha
conferir "$mkv/remux/analise.py" "$mkv/remux/remux.csv"
conferir "$mkv/remux/integrado/comparar.py" "$mkv/remux/remux.csv" "$mkv/remux/integrado/combinado.csv"
conferir "$mkv/salto/analise.py" "$mkv/salto/salto.csv"
conferir "$mkv/salto/disponivel/analise_criterio.py" "$mkv/salto/disponivel/disponivel.csv"
conferir "$mkv/salto/drenagem/analise_drenagem.py" "$mkv/salto/drenagem/drenagem.csv"
conferir "$mkv/salto/drenagem/cancelar.py" "$mkv/salto/drenagem/cancelamento.csv"
pasta=$(mktemp -d)
limpar_medicoes_play() {
    rm -f "$pasta/bloco.csv" "$pasta/pares.csv" "$pasta/prioridade.csv" "$pasta/resumo.csv"
    local grupo
    for grupo in partes primeiro; do
        if [[ -d "$pasta/$grupo" ]]; then
            rm -f "$pasta/$grupo/"{sessoes,pares,resumo,efeitos}.csv
            rmdir "$pasta/$grupo"
        fi
    done
    rmdir "$pasta"
}
trap limpar_medicoes_play EXIT
conferir "$mkv/salto/drenagem/pares.py" "$mkv/salto/drenagem/drenagem.csv" "$pasta/pares.csv"
cmp "$mkv/salto/drenagem/pares.csv" "$pasta/pares.csv"
conferir "$mkv/bloco/analise.py" "$mkv/bloco/bloco.csv" "$pasta/bloco.csv"
cmp "$mkv/bloco/pares.csv" "$pasta/bloco.csv"
conferir "$mkv/bloco/cancelar.py" "$mkv/bloco/cancelamento.csv"
prioridade="$mkv/bloco/prioridade"
conferir "$prioridade/analise.py" "$prioridade/prioridade.csv" "$pasta/prioridade.csv"
cmp "$prioridade/pares.csv" "$pasta/prioridade.csv"
conferir "$prioridade/analise.py" "$prioridade/unica.csv"
conferir "$prioridade/cruzar.py" "$prioridade/prioridade.csv" "$prioridade/unica.csv" "$pasta/resumo.csv"
cmp "$prioridade/resumo.csv" "$pasta/resumo.csv"
conferir "$mkv/bloco/tamanhos/conferir_series.py" "$mkv/bloco/tamanhos" "$prioridade"
conferir "$mkv/bloco/janelas/conferir_series.py" "$mkv/bloco/janelas" "$mkv/bloco/tamanhos"
conferir "$mkv/bloco/partes/resumo.py" --referencia "$mkv/bloco/tamanhos" --saida "$pasta/partes"
for tabela in sessoes pares resumo efeitos; do
    cmp "$mkv/bloco/partes/tabelas/$tabela.csv" "$pasta/partes/$tabela.csv"
done
conferir "$mkv/bloco/primeiro/resumo_l.py" --referencia "$mkv/bloco/partes" --saida "$pasta/primeiro"
for tabela in sessoes pares resumo efeitos; do
    cmp "$mkv/bloco/primeiro/tabelas/$tabela.csv" "$pasta/primeiro/$tabela.csv"
done
printf 'Conferência dos dados do Play concluída.\n'
