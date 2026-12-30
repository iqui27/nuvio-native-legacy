# Tizen 10 · o que ocorre quando a ficha fica ocupada

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Os **três cliques curtos com pausa** abriram Fontes. A regra paralela baseada no horário de cada evento SDL teria preservado Play nos três, sem trocar a ação de nenhum dos três longos pausados. O ensaio injetou a espera só no aplicativo de laboratório. O injetor permaneceu dentro da classe de duração esperada nas 12 tentativas.

| OK enviado | Pausa após armar | Ação esperada | Acertos observados | Acertos da regra paralela |
|---|---|---|---:|---:|
| 86 ms | Sem pausa | Play | 3 de 3 | 3 de 3 |
| 86 ms | 950 ms | Play | 0 de 3 | 3 de 3 |
| 1.100 ms | Sem pausa | Fontes | 1 de 3 | 2 de 3 |
| 1.100 ms | 950 ms | Fontes | 3 de 3 | 3 de 3 |

## Onde mudou a classificação

- **D03EC, D05EC e D11EC** tiveram 86,434, 86,051 e 86,786 ms no injetor. Nos três casos, soltar já estava na fila antes da pausa. A diferença entre os eventos SDL foi 1 ms. A ficha aplicou 950, 950 e 952 ms ao consumir a soltura. A regra paralela teria corrigido as três aberturas de Fontes.
- **D12EH**, longo sem pausa, teve 1.101,350 ms no injetor e 728 ms no SDL. O pressionar aguardou 100 ms e o soltar aguardou 2 ms na fila. A ficha aplicou 630 ms. A regra paralela teria mantido Fontes.
- **D04EH**, também longo sem pausa, teve 1.100,547 ms no injetor e 954 ms no relógio NUI. Os callbacks C# ficaram a 501,428 ms de distância. As marcas SDL registraram 502 ms. A regra paralela não recuperaria esse longo. Saber em qual ponto anterior os eventos se aproximaram exigiria instrumentar a entrega entre o sistema convidado e o callback.
- **D11EC** também ilustra por que a duração nos callbacks não basta. Eles ficaram separados por 890,817 ms, mas os dois eventos chegaram à entrada de `SDL_PushEvent` com diferença de apenas 0,973 ms. A amostra não identifica o trabalho ou a disputa por CPU nesse intervalo.

A regra paralela concordou com o injetor em **11 de 12**, ante 7 de 12 da ficha. Teria corrigido quatro ações sem introduzir erro. Nenhum caso usou o retorno à duração da ficha por falta de carimbos válidos. Os cinco vídeos foram confirmados pelo padrão de cor. Dos sete painéis de Fontes, cinco coincidiram nos dois recortes de referência e dois foram confirmados visualmente em separado. A classificação dos gestos usa a ação efetivamente pedida.

## Limites

A regra foi calculada em paralelo, sem decidir a ação nessas 12 tentativas. `Key.Time` sozinho classificaria as doze corretamente aqui. No ensaio espontâneo anterior houve um longo de 1.100,103 ms que chegou ao NUI com 652 ms, abaixo dos 700 ms da regra. A amostra pequena, emulada e sujeita a pausas artificiais não estima frequência de erros em usuários. Evite somá-la aos 56 gestos espontâneos ou usar a captura de controle como medida de velocidade do vídeo.

Veja o [método e os arquivos](METODO.md) e reproduza os cálculos com `python3 -B conferir.py`.
