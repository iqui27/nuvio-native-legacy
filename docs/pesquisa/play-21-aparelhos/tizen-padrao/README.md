# Tizen 10 · controles de fonte única e padrão

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Com uma fonte, a direção do resultado muda conforme a ordem e o primeiro bloco. Na configuração padrão, I chegou depois em cinco dos sete pares com imagem e teve uma falha de abertura. Estes controles não isolam um atraso fixo provocado pela recuperação de fontes.

R usa `9d62925c3` e I usa `109b50a74`. As 32 tentativas seguiram a [ordem declarada](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/plano-controles.json), com um OK por abertura e nenhuma reposição. As durações observadas no injetor foram de 85,325 a 90,580 ms. Cada uma das 31 reproduções serviu a primeira origem e confirmou o mesmo formato H.264 3840 × 2160 a 24 fps com AAC estéreo, imagem e movimento na saída 1920 × 1080 do emulador. A recontagem independente dos pixels confirmou mudança na faixa e no contador nas 31. Não houve avaliação de painel físico ou som audível.

## OK até a imagem

Tempos em ms no PC, mediana dos pares completos. A diferença é a mediana de I menos R dentro de cada par. Ela não precisa coincidir com a subtração das duas medianas individuais. A faixa reflete somente as janelas de captura.

| Cenário | R com imagem | I com imagem | Pares | R | I | Diferença pareada | Faixa de captura | I antes / depois / sobreposição |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| S · uma fonte | 8/8 | 8/8 | 8 | 2.709 | 2.913 | −341 | −450 a −231 | 4 / 3 / 1 |
| D · padrão | 8/8 | 7/8 | 7 | 1.928 | 2.519 | +679 | +570 a +789 | 2 / 5 / 0 |

- Em S houve quatro diferenças negativas e quatro positivas pelos pontos médios. Ao iniciar com R, a mediana foi −976 ms. Ao iniciar com I, foi +136 ms. Retirar o primeiro bloco, depois da retomada do emulador, muda a diferença conjunta para +84 ms. A comparação principal conserva o primeiro bloco.
- Em D, os três pares válidos iniciados por R deram mediana de −437 ms. Os quatro iniciados por I deram +1.388 ms. Sem o primeiro bloco, a mediana conjunta foi +1.007 ms. Há variação relevante com a ordem e poucas observações.
- Em `ID04`, um OK virtual de 85,539 ms abriu Fontes. Houve 563 capturas em cerca de 48 s, sem imagem de vídeo e sem pedido de Play registrado. A captura final coincidiu exatamente com o painel de Fontes já conhecido, SHA-256 `686f6ed41675dadc166c2530b9219d475eed4c769b701966bbeee02f8a630559`. A falha continua no denominador de I em D. Não se atribui a causa à fila, ao aparelho virtual ou à regra de gesto sem os carimbos de entrada do aplicativo.

## Eventos do aplicativo

Em S, os 16 pedidos usaram uma fonte com recuperação ativa e decisão após a busca completa. Em D, as 16 fichas tinham a recuperação entre complementos desativada. Todos os 15 pedidos de Play confirmaram recuperação desativada, dois provedores consultados e decisão com a lista parcial. A primeira origem foi escolhida de 2.934 a 4.058 ms antes da publicação da segunda. Em `ID04`, a política no instante do Play não foi observada.

| Intervalo interno | I − R em S | I − R em D |
|---|---:|---:|
| Pedido até escolha | +48 ms | +61 ms |
| Escolha até iniciar o preparo | +11 ms | +64 ms |
| Duração de `PrepareAsync` | −445 ms | +276 ms |
| Retorno do preparo até posição positiva | −29 ms | +12 ms |
| Pedido até posição positiva | −349 ms | +764 ms |

Os intervalos internos têm medianas próprias e não são aditivos. Sem o primeiro bloco, o contraste do preparo muda para +12 ms em S e +150 ms em D. O resultado de D mostra variação no preparo mesmo com a recuperação desligada. A sonda desses modos não sincroniza o aplicativo com o PC. Por isso não há medida de retorno do preparo até a imagem nem de espera pelo gesto dentro do aplicativo.

O [protocolo](PROTOCOLO.md), o [guia de medição](MEDICAO.md), as [tentativas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles.csv), os [pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-pares.csv) e o [resumo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-resumo.csv) permitem conferir o recorte. Execute `python3 -B conferir.py` nesta pasta para recalcular os resultados.
