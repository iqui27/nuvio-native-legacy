# mpv · imagem após um salto em pausa

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Na VM Linux ARM64 com libmpv 0.41.0, a base `567e14c56fb97df2dd386e874c72812a51af1d90` mostrou dois problemas diferentes quando a interface demorou para processar os eventos de um salto. Em 300 ms, desenhou a cena certa e perdeu o sinal. Em 500 ms, manteve a cena anterior mesmo com a posição atualizada. A candidata corrigiu a imagem nas cinco repetições de cada atraso. A confirmação da retomada continuou exigindo um quadro válido do mpv.

A [primeira medição](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/mpv-pausa/valores.txt) aplicou a correção de `fcc3c800b`. A [repetição com a correção do relógio](mpv-idade-linux.md) inclui o teste visual unificado que está no repositório.

## Evidência

O ensaio usa um vídeo local sintético de 320 × 180, SDL, Xvfb e OpenGL por software. Com a janela oculta e o áudio descartado, lê o pixel (80,145) após compor a cena. O ponto é vermelho em 3,25 s e branco após 4,5 s. Na pausa, o teste pede 4,8 s, espera sem processar eventos e solicita um desenho antes de consumir a fila. Repete os três atrasos no mesmo processo, voltando ao vermelho antes de cada salto. A leitura de cor independe da posição e dos eventos do mpv.

| Atraso pedido | Base em uma sequência | Candidata em cinco sequências |
| --- | --- | --- |
| 80 ms | Branco em 99 ms, sinal em 110 ms | Branco em 98–101 ms, sinal em 111–113 ms |
| 300 ms | Branco em 308 ms antes de consumir os eventos, sem sinal | Branco e sinal em 318–320 ms, após os eventos |
| 500 ms | Vermelho, zero desenhos do mpv e posição de 4,833 s | Branco em 519–525 ms, um desenho e sinal zero enquanto pausado |

Os tempos partem do salto, incluem o atraso artificial e a amostragem do teste. O ensaio inicial com janela de três segundos já reproduziu o vermelho persistente em 500 ms. Na versão final do teste, a janela de observação de 500 ms dura mais 650 ms antes de sair da pausa. Em todos os cinco ensaios, um desenho trouxe a cena correta sem sinal `PRESENT`. Ao sair da pausa, o player avançou até 4,917 s, com sinal somente após quadro confirmado. Os três ensaios de falha injetada mantiveram a imagem anterior durante a falha e retomaram com imagem branca e confirmação válida. A recusa de um salto e a recuperação seguinte também passaram. O teste geral de `video_desktop_mpv.sh --local` passou na base e na candidata.

## Mecanismo e limites

- O desenho anterior a `video_bombear()` reutiliza a textura. Após 250 ms sem `SEEK`, a próxima passagem pela fila libera o desenho sem confirmar o destino. Um `SEEK` posterior continua válido.
- Um salto reconhecido, em pausa, que concluiu com `PLAYBACK_RESTART` sem quadro enviado nem atualização pendente pode solicitar uma única recomposição. Falha da recomposição opcional preserva a textura anterior. O teste injeta erro **depois** que o mpv escreve, reproduzindo o risco de sobrescrever a única imagem disponível. Sem a textura temporária, esse controle falhou.
- O custo adicional dessa recuperação é uma textura RGBA8 temporária de tamanho igual ao destino. O espaço de pixels é de 7,9 MiB a 1920 × 1080 ou 31,6 MiB a 3840 × 2160, fora a sobrecarga do driver. A imagem comum e os saltos com atualização pendente usam o caminho normal. Não há nova busca nem novo salto.
- O teste observa os flags diretamente antes da renderização bem-sucedida. Para confirmação, exige `PRESENT` sem `REDRAW` e sem `REPEAT`, além da imagem branca. Na supressão de `SEEK` e nas injeções independentes de `REDRAW` ou `REPEAT`, o marcador ficou zerado. A parada e troca de título também passaram.
- O controle acumulado inicial que exige sinal positivo em toda pausa de 500 ms reprovou nesta VM. O mpv pode disponibilizar a imagem retida sem emitir `PRESENT`. Os resultados desses controles históricos aparecem no fim do registro da primeira medição. O controle de 500 ms executado sozinho passou nesta bateria final, com pixel e sinal aos 521 ms. Outra execução isolada em versão intermediária mostrou pixel aos 520 ms sem sinal. Não há garantia de aviso em todas as pausas. Apenas a VM Linux executou esta versão final.
- A medição verifica a textura composta. Não mede o clique até o painel físico, não estima ganho de velocidade de abertura e não valida memória ou desempenho de hardware 4K.

## Reprodução

Os hashes no fim desta página identificam o primeiro teste, que ainda usava um arquivo C separado. A versão disponível no repositório é a unificada de `35f6e4260`. Para conferir a base, usar os mesmos arquivos de teste da unificação com `src/video_mpv.c` de `567e14c56`. A VM usou exclusivamente a CPU 6, prioridade 19 e uma linha de execução para o renderizador de software.

```sh
export LP_NUM_THREADS=1 OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1 LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy
taskset -c 6 nice -n 19 xvfb-run -a -s '-screen 0 640x480x24 -nolisten tcp' bash tests/mpv_visual.sh --local 5
NV_FAIL_REPAINT=1 taskset -c 6 nice -n 19 xvfb-run -a -s '-screen 0 640x480x24 -nolisten tcp' bash tests/mpv_visual.sh --local 3
taskset -c 6 nice -n 19 xvfb-run -a -s '-screen 0 640x480x24 -nolisten tcp' bash tests/video_desktop_mpv.sh --local
```

```
SHA-256                                                           arquivo
27b38b07adf750add2807fd9e5f0b1b18cae968419eb699ff12f4ab7f0ce21cc  src/video_mpv.c base
060d58d09df32990a2eda09174afb58d5da538c606d254dab158d1c1b0a1ca9e  src/video_mpv.c candidata
e2160d9d0227d9265ece0ac907625842a5615aac61470cf8be705b506e27f29b  tests/mpv_oracle.c
f3445e500f6241c5a1226bfd0712186b445dc9087e3832deda31f3cb6dbf5222  tests/mpv_visual.c
8eb0b25774e529d33b0c9aee5b20b2ce655d76202ea219755d3b2edafc1cb224  tests/mpv_visual.sh
```
