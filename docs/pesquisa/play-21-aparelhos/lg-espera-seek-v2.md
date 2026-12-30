# webOS | tempo de espera após uma busca

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Ensaio de 30/12/2026 sobre a revisão `567e14c56fb97df2dd386e874c72812a51af1d90`. A prova usa o relógio e eventos simulados do serviço de vídeo, o backend webOS em C e os consumidores do aplicativo.

**Conclusão.** Em uma configuração experimental de HLS, ler a espera no mesmo milissegundo par em que a busca terminava podia produzir 4.294.967.295 ms. O vigia de VOD sem a política de recuperação ativa chegava a pedir outra fonte por esse motivo. Com a política ativa, esta regra não pediu outra fonte. Na janela de início, o player podia marcar uma interrupção inexistente caso a retomada já estivesse aplicada e o primeiro quadro já tivesse sido registrado.

A execução depende de `NV_WEBOS_HLS_TEST` no build e do HLS experimental ativo. O ensaio acionou essa rota explicitamente. Não há evidência aqui de que a configuração tenha sido usada em uma LG C9. Os resultados não medem o tempo até o painel exibir a imagem, a qualidade decodificada ou a frequência do defeito em aparelhos.

## Resultados

Cada execução avaliou 225 condições de tempo e 12 condições de troca de sessão. São verificações determinísticas, não contagens de reproduções independentes.

| Versão | Falhas de tempo | Falhas após troca | Total de falhas | Com ASan e UBSan |
| --- | ---: | ---: | ---: | ---: |
| Referência | 57/225 | 6/12 | 63/237 | 63/237 |
| Correção do tempo com a janela anterior ainda válida | 0/225 | 6/12 | 6/237 | 6/237 |
| Correção final | 0/225 | 0/12 | 0/237 | 0/237 |

Os controles negativos retornaram 1 pelas verificações esperadas, sem diagnóstico dos sanitizadores. A variante final retornou 0 nas duas execuções.

### Tempo e reação do aplicativo

O carimbo usava `SDL_GetTicks() | 1u` para evitar o zero reservado a inatividade. Em um tick par, isso avançava o início gravado em 1 ms. A subtração sem sinal no mesmo tick voltava ao maior valor de 32 bits. O erro também podia encerrar antes da hora a janela de 8 s após uma busca e a espera de 1.500 ms após o fim do carregamento.

Foram usados os instantes 0, 1.200, 1.201, 2.147.483.646 a 2.147.483.649, 4.294.967.294 e 4.294.967.295. Em todos os cinco instantes pares, a referência pediu outra rota no teste sem política e registrou uma parada no teste com retomada já aplicada. Nos quatro ímpares, a leitura imediata foi 1 ms. Na versão final, foi 1 ms nos nove casos, sem pedido ou parada indevidos. A retomada pendente e a reconexão ativa continuaram protegidas.

A correção guarda separadamente o instante e a presença do evento. Os 32 bits continuam disponíveis para contar o intervalo. O retorno 0 permanece reservado a inatividade ou às proteções já existentes. O teste cobre as fronteiras de 249/250 ms, 1.499/1.500 ms, 7.999/8.000 ms e 30.000/30.001 ms, a virada do contador e uma espera sintética de 2.147.483.664 ms. O teste original de carregamento também confere que um segundo aviso em 4.476 ms preserva o primeiro carimbo de 4.201 ms e a espera acumulada de 275 ms.

### Troca de sessão

O teste abriu outro HLS por `tocarInternoRota` 500 ms após uma busca, em três instantes e com duas formas de entrada, direta ou após Parar. O novo vídeo ainda não tinha solicitado busca. As seis aberturas herdaram a janela anterior na referência e na primeira correção. Na versão final, `pararSessaoRota` invalida a janela anterior mesmo quando preserva o conversor. Nenhuma das seis aberturas a herdou. As seis aceitaram a janela de uma busca posterior do próprio vídeo.

Os [dados dos relógios](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/lg-espera-seek-v2.csv) e [dados das trocas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/lg-espera-troca-v2.csv) incluem as três versões em execução normal e com sanitizadores. Nos indicadores, 1 representa verdadeiro e 0 representa falso. Os campos de pedido informam se o vigia solicitou outra rota. Uma solicitação não demonstra que outro vídeo chegou a ser aberto.

## Como repetir

Usar a raiz de uma cópia privada em Linux, com saída de rede isolada, Bash, Python 3, GCC, ASan, UBSan, pkg-config e SDL2 de desenvolvimento. O roteiro [tests/webos_espera_seek.sh](../../../tests/webos_espera_seek.sh) inclui o backend de `src/video.c`, extrai a função `tentarProximaFonteVOD` de `src/app.c`, o trecho de detecção de parada de `src/player.c` e a condição de fim de espera de `video_bombear`. O teste em [tests/webos_espera_seek.c](../../../tests/webos_espera_seek.c) controla o relógio, os segmentos, a interface com a TV, a existência de outra fonte e as causas alheias à espera. Ele interrompe a troca no pedido, sem abrir endereços externos.

```bash
set -euo pipefail
umask 077
prova=$(mktemp -d)
trap 'rm -rf "$prova"' EXIT
export NUVIO_DADOS="$prova/dados"
mkdir -p "$NUVIO_DADOS"
bash tests/webos_espera_seek.sh | tee "$prova/normal"
SANITIZE=1 bash tests/webos_espera_seek.sh | tee "$prova/sanitizado"
grep -Fx 'ESPERA controles=237 falhas=0' "$prova/normal"
grep -Fx 'ESPERA controles=237 falhas=0' "$prova/sanitizado"
bash tests/video_buffering_state.sh
bash tests/video_acb_lg.sh
bash tests/webos_fundo.sh
```

Para a prova negativa, acrescentar somente os dois novos arquivos `tests/webos_espera_seek.*` a uma cópia da referência. A versão intermediária usa os mesmos relógios da correção final, sem invalidar a janela em `pararSessaoRota`. O teste de estado do buffer, o de eventos ACB e o de saída e retorno passaram na variante final. O de estado do buffer também passou com sanitizadores.

Ambiente de execução em Linux ARM64, GCC 15.2.0 e SDL2 2.32.10. O processo utilizou um núcleo, prioridade baixa, diretórios privados e `bwrap --unshare-all --clearenv`. As duas áreas temporárias da VM IBM foram removidas e a ausência foi verificada.

## Identificação por SHA-256

```text
9a77c0e9431a564fbdf9d248b7dea586772cd9905503cd5323c071a83348c8ec  src/video.c (referência)
85ecf285f36248b5da1b76850d4283ef5abe06b43e3d6b6b35b0faa624b33ffb  src/video.c (intermediária)
cce615abec981517dc5c1703bb9f2839af233139f0e87f87bb19965b938a8b8a  src/video.c
a9a4000b49b47c05b08b62edaecc08dc6754dadcbbeb5b2f785a6a4a926c1312  tests/webos_espera_seek.c
01eb66eee6772095a7b9a7135746c1cc9fab5cc463b225a65882501e516ffb06  tests/webos_espera_seek.sh
25a26745dc1cf0e2eefa6177282601b31f6de0e8594128d776486465c32a8082  tests/video_buffering_state.c
024df52f3102255b9dd26876ad9d4cc41a656566ad08d6b0a38e50d8d5392ff7  lg-espera-seek-v2.csv
dbf6153cb24dfca483e2172714df6ae58e25af781f0c0efbf8ce13c64259983b  lg-espera-troca-v2.csv
```
