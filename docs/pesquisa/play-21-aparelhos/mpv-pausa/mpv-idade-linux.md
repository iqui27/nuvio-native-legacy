# mpv · intervalo da textura retida e teste visual unificado

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

A segunda candidata parte da primeira correção de retomada e muda somente a validade da textura retida. A data passa a ser o valor real de `SDL_GetTicks()`. Um campo separado indica se existe imagem. O campo é zerado ao realocar a textura e ao encerrar o renderizador. Parar para trocar de título continua permitindo reter a imagem anterior.

A primeira alteração está em `fcc3c800b` e a segunda em `35f6e4260`. Confira o [salto inicial](mpv-linux.md), os [16 casos de retenção](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/mpv-pausa/evidencias/idade.txt), a [cor antes de unificar os testes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/mpv-pausa/evidencias/visual-anterior.txt), o [controle negativo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/mpv-pausa/evidencias/visual-unificado-base.txt) e a [bateria unificada](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/mpv-pausa/evidencias/visual-unificado.txt). Em `c071d14f4`, o roteiro `mpv_visual.sh` também passou a validar a contagem de repetições, alinhar a inclusão do SDL no Mac e instalar a limpeza antes da consulta a dependências. Esses ajustes do roteiro são posteriores a este lote.

## Validação do intervalo

Na VM Linux ARM64 com libmpv 0.41.0, SDL e OpenGL por software, o teste `mpv_idade.sh` substituiu apenas as duas leituras de `SDL_GetTicks()` usadas pelo controle da textura. O vídeo local, a pausa, a parada, a leitura de pixel e a troca de mídia continuaram reais. As duas versões receberam os mesmos 16 casos.

| Critério | Primeira candidata | Segunda candidata |
| --- | --- | --- |
| Casos aprovados | 6/16 | 16/16 |
| Consulta no mesmo milissegundo zero ou par | Perde a textura | Preserva o pixel vermelho |
| Idades de 1.499 e 1.500 ms | Pode reter 1 ms a mais | Preserva até 1.499 e expira em 1.500 |
| Virada de 32 bits | Falhas antes e depois da virada | Todos os casos passaram |
| Parar, destruir o renderizador e abrir outro título | Passou | Passou |

Cada caso também verifica a janela renovada por uma composição congelada bem-sucedida. A verificação de 1.499 e 1.500 ms usa apenas consultas, sem renovar a janela no meio. Após parar, nenhum pixel da textura anterior gerou sinal positivo. O novo título só obteve sinal com o pixel verde. A prova cobre uma virada durante a janela curta de validade. Não mede a frequência de ocorrência em canais reais.

## Ensaio do salto e retomada

A versão unificada incorpora seis blocos sob `NV_MPV_VISUAL` no teste original e move os auxiliares para `mpv_visual.inc`. Com a opção desligada, o conteúdo avaliado pelo teste comum é idêntico aos 10.853 bytes originais. O script visual usa o mesmo arquivo. O observador lê a cor da cena e as informações de quadro sem criar sinal a partir do relógio. O novo modo de falha devolve erro após a escrita do mpv em uma tentativa de recomposição sem quadro novo.

- O teste comum passou. O unificado passou duas sequências de 80, 300 e 500 ms. A cena branca do salto de 500 ms apareceu em 517 e 519 ms, com sinal zero em pausa na ausência de `PRESENT`. O sinal só apareceu após retomar com novo quadro válido.
- O modo de falha unificado passou duas vezes. O pixel vermelho anterior ficou visível na falha. Após retomar, o pixel estava branco e o sinal correspondia a um novo quadro. A recusa de salto e a recuperação seguinte passaram.
- No controle negativo, o mesmo teste unificado na base `567e14c56` reprovou em 300 ms e 500 ms. Em 300 ms o pixel já estava branco aos 308 ms antes de consumir a fila e o sinal se perdeu. Em 500 ms o relógio chegou a 4,833 s sem um desenho novo e o pixel continuou vermelho.
- Antes da unificação, a mesma candidata de produto passou cinco sequências com o teste visual separado e três com falha injetada. Na bateria de diagnóstico antiga, o teste de 500 ms executado sozinho exigiu sinal positivo mesmo sem novo quadro e reprovou, embora o pixel branco tenha surgido em 527 ms. Os controles de `SEEK` ausente, `REDRAW`, `REPEAT`, parada e troca de título passaram. Os arquivos de medição separam essas execuções das do teste unificado.

O ensaio observa pixels de uma composição OpenGL oculta. Os tempos incluem atrasos artificiais e amostragem do teste. Não são tempos de clique até o painel. Este lote executou a segunda candidata apenas no Linux.

## Reprodução isolada

Usar cópia privada do código com as dependências já instaladas e os arquivos listados abaixo. Os comandos reproduzem o ambiente de execução na VM.

```sh
export LP_NUM_THREADS=1 OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy
taskset -c 6 nice -n 19 xvfb-run -a -s '-screen 0 640x480x24 -nolisten tcp' bash tests/mpv_idade.sh --local
taskset -c 6 nice -n 19 xvfb-run -a -s '-screen 0 640x480x24 -nolisten tcp' bash tests/video_desktop_mpv.sh --local
taskset -c 6 nice -n 19 xvfb-run -a -s '-screen 0 640x480x24 -nolisten tcp' bash tests/mpv_visual.sh --local 2
NV_FAIL_REPAINT=1 taskset -c 6 nice -n 19 xvfb-run -a -s '-screen 0 640x480x24 -nolisten tcp' bash tests/mpv_visual.sh --local 2
```

```
SHA-256                                                           arquivo
060d58d09df32990a2eda09174afb58d5da538c606d254dab158d1c1b0a1ca9e  src/video_mpv.c primeira candidata
e288bb3e87516173c14f1d96e21704066aeab84ddea079dd20fc4df2a4eead84  src/video_mpv.c segunda candidata
098f34afea7010da6691cb4f4ccf4b161c6e38fd45c4fcf96ba5d73b7efba806  tests/video_desktop_mpv.c
2e50a1d3e2474caec1ceb24d56cdbf72e867b90508c425158636b2bf1a0a8005  tests/mpv_visual.inc
3c41f019873e245732717e1a6e7468404322c7db9a809e86336eb80f205cda0b  tests/mpv_visual.sh
e2160d9d0227d9265ece0ac907625842a5615aac61470cf8be705b506e27f29b  tests/mpv_oracle.c
7c7ce4db44fb343cf4faa1f5e9cbc278efe575240974c4e846819bccce97d1a0  tests/mpv_idade.c
ff1bc3665be23fb418c486c31f57fa421ab03eb75dc85191bf7c14eb31f01a31  tests/mpv_idade.sh
73ebf8def357ae152bb6e01f7f354247dfb94fc78918a0527465023cefa2016f  tests/mpv_tick_clock.c
```
