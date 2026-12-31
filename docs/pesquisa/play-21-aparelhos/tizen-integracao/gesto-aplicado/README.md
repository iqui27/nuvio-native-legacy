# Tizen 10 · ação real do botão Assistir na integração

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

O aplicativo abriu a tela esperada em **11 de 12** gestos. A comparação com a duração guardada antes do recálculo na mesma tentativa indica **3 correções e 1 regressão**. Os 12 eventos do injetor virtual permaneceram na classe programada.

| OK | Pausa | Esperado | Pela duração anterior | Ação efetiva | Durações aplicadas em I, ms |
|---|---|---|---:|---:|---|
| 86 ms | 0 ms | Play | 3 de 3 | 3 de 3 | 1, 1, 1 |
| 86 ms | 950 ms | Play | 0 de 3 | 3 de 3 | 1, 93, 2 |
| 1100 ms | 0 ms | Fontes | 3 de 3 | 3 de 3 | 894, 1020, 1060 |
| 1100 ms | 950 ms | Fontes | 3 de 3 | 2 de 3 | 995, 899, 453 |

O tempo anterior foi registrado imediatamente antes de a revisão `109b50a74` recalcular a duração de OK. A ação de I foi registrada depois do recálculo, confirmada pelo pedido e confrontada com o conteúdo visível. Mantém-se o limite de 700 ms. A leitura anterior descreve o que a duração bruta produziria no mesmo evento. Ela não é uma segunda execução do aplicativo antigo.

- A nova duração corrigiu V03EC, V05EC e V11EC. Nesses três cliques curtos com pausa, o contador anterior indicava 951, 1.000 e 970 ms. As durações aplicadas de 1, 93 e 2 ms abriram o vídeo.
- V10EH era um gesto longo. O contador anterior teria aberto Fontes com 1.025 ms por causa da pausa artificial. A nova duração de 453 ms abriu Play, confirmado na captura. É uma regressão nesse evento.
- Em V02EH e V08EH, o título de Fontes coincidiu com a referência e o cartão foi conferido visualmente. Em duas [preparações](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/gesto-aplicado/preparacao.csv), a sonda não recebeu o modo solicitado a tempo. A ficha não abriu, nenhum OK foi enviado e cada posição foi retomada uma única vez, sem excluir gestos.

A pausa artificial de 950 ms ocorre somente na thread do aplicativo depois de armar o botão. Estes dados servem para avaliar o mecanismo de classificação. Não medem a frequência de problemas reais nem entram no cálculo de clique até imagem.

Consulte o [plano](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/gesto-aplicado/plano-gesto.json), os [gestos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/gesto-aplicado/tizen-gesto-ok.csv), as [marcas no aplicativo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/gesto-aplicado/tizen-gesto-eventos.csv), o [injetor](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/gesto-aplicado/tizen-gesto-injetor.csv) e o [método](../MEDICAO.md).

## V10EH em detalhe

O QEMU registrou 1.102,771 ms entre pressionar e soltar. O monitor acusou o recebimento do comando 1,697 ms depois do envio. O aplicativo observou um único par de eventos. Não houve repetição. A primeira medida disponível no sistema convidado foi a diferença de 535 ms entre as duas marcas NUI `Key.Time`. A entrada dos callbacks C# ficou separada por 452,865 ms e os eventos SDL por 453 ms.

Em relação ao envio pelo monitor do PC, o callback de pressionar chegou entre 648,866 e 664,514 ms. O de soltar chegou entre 1.086,170 e 1.105,641 ms. A ficha consumiu a soltura entre 1.666,104 e 1.697,501 ms. Veja os [instantes estimados](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/gesto-aplicado/v10-recepcao.csv) e as [trocas de sincronização](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/gesto-aplicado/v10-sync.csv), calculadas com a regra do [protocolo](../PROTOCOLO.md).

O intervalo entre o envio e o primeiro callback é grande. A duração já estava encurtada antes de a fila SDL decidir a ação. Os eventos QEMU registram a diferença entre os dois extremos, sem um ponto zero comum com o relógio do monitor. É possível medir o tempo da escrita do comando até cada callback. Não é possível atribuir o atraso exclusivamente ao emulador, ao sistema de entrada ou ao escalonamento da aplicação. Essa observação não justifica reduzir o limite de gesto longo.
