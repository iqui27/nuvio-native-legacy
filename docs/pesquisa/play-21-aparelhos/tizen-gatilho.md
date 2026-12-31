# Tizen 10 · Abertura do vídeo por posição ou prazo

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

**A revisão anterior liberou a camada de vídeo cedo em 7 de 15 reproduções. A correção teve 0 disparos antecipados em 15 reproduções.** O único arquivo de produção alterado foi `src/player.c`. Mesma VM descartável Tizen x86_64, SDK e mídia nos dois lados. P é `5f2f77d53` e T é `da3ca5717`.

Em P, 7 contagens começaram em milissegundo par. A versão guardava o instante par acrescido de 1. No mesmo milissegundo, a subtração sem sinal indicava 4.294.967.295 ms e vencia o prazo de 3 s. Em T, 8 contagens começaram em milissegundo par. A versão preservou o instante inicial e liberou o vídeo com posição mínima de 251 ms.

## Do envio de OK ao primeiro padrão visível

São 32 cliques principais em pares de mesma configuração, com a ordem PT e TP equilibrada por cenário. E prioriza a fonte pronta. L prioriza a que responde 4 s após Play. As medianas usam os pares completos. Nas diferenças T menos P em ms, valores positivos indicam maior espera em T.

| Prioridade | Pares completos | P | T | Diferença pareada | P antes / T antes / sobreposição / incompleto |
|---|---:|---:|---:|---:|---:|
| L | 8 | 5.842,0 | 5.687,85 | −148,8 | 3 / 4 / 1 / 0 |
| E | 6 | 2.095,45 | 2.055,8 | +167,4 | 4 / 2 / 0 / 2 |

## O que mudou com a fonte prioritária tardia

Do Play até decidir a fonte, a diferença foi +9,5 ms. Do fim de `PrepareAsync` à imagem foi +201,3 ms. As medianas das etapas não se somam.

| Gatilho de P em L | Pares | OK a Play | Preparo até liberação | Liberação até imagem | Preparo até imagem | OK até imagem |
|---|---:|---:|---:|---:|---:|---:|
| Todos | 8 | −113,5 | +188,0 | −26,6 | +201,3 | −148,8 |
| Prazo antecipado | 4 | −806,5 | +357,5 | −39,5 | +266,3 | −542,7 |
| Posição | 4 | +270,1 | +4,0 | −5,4 | −26,5 | +158,9 |

Nos pares L em que P disparou cedo, T demorou mais do preparo à imagem em 4/4. A diferença continuou positiva em 4/4 ao considerar os limites de captura. A ordem também pesa. Em L, três dos quatro disparos prematuros ocorreram com P primeiro. O total foi −542,7 ms com P primeiro e +343,35 ms com T primeiro. Os recortes por ordem e por defeito são distintos, apesar da coincidência das medianas de −542,7 ms. O par 2 tem ordem PT sem o defeito e o par 5 tem ordem TP com o defeito. Essa amostra não estabelece aceleração geral.

## Falhas, qualidade e limites

- **TEr3 e PEr8** receberam um OK de 86 ms. No aplicativo, pressionar e soltar ficaram separados por 2.505 e 1.656 ms. A partir de 700 ms, a ficha abre a lista de fontes. As capturas confirmaram essa lista em ambos, sem Play ou vídeo em 48 s. Medimos envio e confirmação no QEMU e o consumo em `app_evento` pelo relógio monotônico. A ponte transmite nome e estado sem o instante original do NUI. Sem o carimbo de entrada na fila SDL, não separamos atraso de entrega do atraso no processamento. Os dois pares continuam incompletos.
- Em TLr8, o laboratório perdeu o prazo de 450 ms para configurar uma abertura. Sem ficha nem tecla, o caso ficou registrado à parte e a sequência recomeçou nessa mesma posição.
- O suplemento E, índices 9 e 10, foi decidido após a primeira falha. Os 4 cliques deram 4 imagens, 2 pares completos e diferença mediana de −719,5 ms. O suplemento e os 4 pilotos ficaram fora do resultado principal.
- Dos 32 cliques principais, 30 deram imagem. Em 30 deles houve movimento, formato e fonte previstos. A mídia sintética era a mesma em 3840 × 2160 AVC, 24 fps, SDR e AAC estéreo silencioso. A saída era 1920 × 1080. O teste não valida uma Samsung física, HDR, áudio audível ou estabilidade longa.
- Para 26 cliques houve pedidos sem rota antes de OK, com 0 depois de OK. Não houve erro do player nos cliques. A captura procurou o padrão a cada 85 ms. A largura mediana da janela foi de 110,5 ms e a maior foi de 538,2 ms. A sobreposição usa as janelas completas.

## Medição posterior do comando

Os [56 gestos instrumentados](tizen-gestos/README.md) reproduziram uma abertura indevida de Fontes. A soltura de G49LC esperou 1.025 ms na fila. Outro caso, G28EC, mostrou que a duração em `app_evento` pode divergir da duração aplicada na ficha. Os números de TEr3 e PEr8 continuam identificando o intervalo em `app_evento`. Não se conhece o ponto exato do atraso nessas duas tentativas.

## Como conferir

Do envio de OK até 31 acertos em 45 pontos de cor, use o ponto médio entre o início da última captura negativa e o fim da primeira positiva. Movimento verificado em +1,5 s e +5,5 s. Os registros de abertura foram transmitidos após o primeiro retorno de `SDL_GL_SwapWindow` com a camada liberada.

[Tentativas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gatilho.csv) · [Pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gatilho-pares.csv) · [Recortes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gatilho-recortes.csv). `prepared_gate` usa o relógio interno. Para somar até a imagem no relógio do PC, use as diferenças de `ok_play`, `play_prepared`, `after_prepared_gate` e `gate_frame`. Valores ausentes ficam em branco.
