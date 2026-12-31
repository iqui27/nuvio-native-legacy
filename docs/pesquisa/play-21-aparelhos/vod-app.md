# Troca de fonte VOD com o player original ativo

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Os [resultados por cenário](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/vod-app-casos.csv) cobrem a [matriz de escolha](vod-matriz.md) nos casos 85 e 87. A revisão `ca4efe806` inclui os arquivos de teste usados aqui.

Em 30/12/2026, a bancada executou a revisão `b266012ce` com os cinco arquivos de teste indicados ao final. Foram 12 cenários de integração, mais três de orçamento já existentes. Cada um rodou com a compilação normal e com ASan/UBSan. Os cenários simularam o relógio, a entrada do vídeo e a rede. Nenhum tempo representa o intervalo entre um clique e a imagem em um aparelho real.

| Script em tests/ | Modo | Passaram | Compilação e execução |
| --- | --- | --- | --- |
| troca_fonte_app.sh | normal | 12/12 | 14,980 s |
| troca_fonte_app.sh | asan_ubsan | 12/12 | 33,757 s |
| fontesmortas_orcamento.sh | normal | 3/3 | 12,557 s |
| fontesmortas_orcamento.sh | asan_ubsan | 3/3 | 28,424 s |

## Comportamento observado

As rotas VOD e add-ons usaram a mesma lista dos casos 85 e 87 da matriz. A origem 0 tinha resolução 1080p, faixa SDR, áudio PT e edição Theatrical. Todos os destinos declaravam 1080p, SDR e áudio PT. O índice 1 não declarava a edição. Os índices 2 e 3, quando presentes, declaravam a mesma edição da origem. A bancada começa na entrega da URL inicial ao player e conta somente as sondas posteriores.

* **esgotada** — a reserva 2 falhou. Não houve sonda no índice 1 aos 15.001 ms, abertura do seletor ou pausa da origem até 30.000 ms. Aos 30.001 ms, a aplicação retomou a busca comum e entregou o índice 1. O relógio e o orçamento de três tentativas permaneceram os mesmos.
* **resposta** — a reserva 2 confirmou a equivalência. Houve uma única volta à espera, na aplicação da reserva.
* **imagem** — o player informou que a origem tocou durante a sonda. A resposta bem-sucedida da reserva não mudou a reprodução.
* **confirmacao** — a imagem chegou depois de a UI recolher o resultado e antes de aplicá-lo. O player permaneceu na origem.
* **cancelar** e **segunda** — as duas listas contêm a reserva 3 e a primeira sonda falha em ambas. Alterando somente o aviso de imagem, o mesmo código fez uma sonda e manteve a origem no primeiro caso, ou fez duas sondas e entregou o índice 3 no segundo. O player continuou informando carregamento para isolar o efeito de `video_fonte_tocou`.

O CSV traz uma linha por execução da matriz de integração. Os contadores registram chamadas de `player_definir_fonte`, `player_voltar_a_esperar` e `player_inicio_falha`. O último contador mede o aviso interno ao player. Todos os cenários abortam se houver tela de erro, parada direta do vídeo ou abertura da lista de fontes. Os testes anteriores de orçamento preservam a folha manual ao final de uma fila esgotada.

## Reprodução

Linux ARM64, GCC 15.2.0, SDL2 2.32.10, pkg-config, Bash, Python 3, pthreads, libm e runtime de ASan e UBSan. Na raiz do checkout, use um ambiente com diretório temporário gravável e sem opções de compilação que desativem as asserções.

```bash
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
export UBSAN_OPTIONS=halt_on_error=1
bash tests/troca_fonte_app.sh
SANITIZE=1 bash tests/troca_fonte_app.sh
bash tests/fontesmortas_orcamento.sh
SANITIZE=1 bash tests/fontesmortas_orcamento.sh
```

Bancada isolada em Linux, com rede desativada, dois núcleos disponíveis e um compilador por vez. O script executa um processo por cenário, com limite de 15 segundos contra travamento. A barreira de sincronização na chamada HTTP permite controlar a chegada da imagem sem depender da duração da CPU.

O teste usa o worker, os prazos, a política e a validação de troca de `app.c`, `streams.c`, `inicio.c`, `fonteauto.c` e `fontefalha.c`. Ele extrai o bloco de consumo de `app_atualizar` e confere a ordem de observação, coleta e confirmação no arquivo original. Os demais caminhos gráficos, as consultas externas, o carregamento do catálogo, o decoder e as APIs específicas de TV ficam fora da bancada.

## SHA-256 dos arquivos relevantes

```text
b346a7f59fb758b36d775d26772bf1049ef3775761258778584578a302c126aa  tests/troca_fonte_app.c
17ca1836c2ac9008481a840eceb0e3fe03d3c3fefbedc767490688bb26a125b1  tests/troca_fonte_app.sh
c73d01afa551be26cefb4e57b4af7e8b046ec9de323f184680f3ba6c323122bd  tests/fontesmortas_orcamento.c
0078f2f826a60cc8e74b353e51c308d7ad00df0c21188756fda7b6b667652feb  tests/fontesmortas_orcamento.sh
f7c43d35a32947b6a7d7670bf4537d69b4a64ba02b95c8037ecfbd208be81d44  tests/fontesmortas.c
21b2cf99beb14531d3e3ac595ca8d9790acb217b348523ead50dfb610048e5fd  src/app.c
ccf3f4f52923615c93e681caa7d74622a80362d2ee2ca32c36a9fff02fa41d00  src/streams.c
c662a2cd3d9d8a847044445b9d23348c8c5e39d876b3c440363615992d2704db  src/streams.h
```
