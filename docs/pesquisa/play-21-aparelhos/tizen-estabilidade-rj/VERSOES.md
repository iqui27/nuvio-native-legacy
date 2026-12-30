# Integridade de R e J

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Os pacotes instrumentados foram preparados em duas pastas privadas separadas antes de medir. O registro dos [recortes de prazo e sensibilidade](RECORTES.md) tem SHA-256 `72e148632f63b83632162994d204ca550f21921f8f658c4bb37cac0855de8ece`. O identificador de teste é diferente em cada braço. O processo de distribuição não foi instalado ou assinado para esta medição. No emulador descartável, o empacotamento de desenvolvimento foi conferido novamente contra as bibliotecas e as mídias do pacote de laboratório de cada revisão.

| Braço | Origem integral | Entradas de construção verificadas |
|---|---|---:|
| R | `9d62925c33b8b8335dfb533dbd4762cd8f972c5f` | 4.104 |
| J | `2480383638907a524b4bc88e212a4e1c0ae16f39` | 4.109 |

A compilação nativa de cada versão usou GCC 8.3.0 em ambiente Linux x86-64 com a receita `tools/tpk/x64.sh`. O host gerenciado usa .NET 10.0.402, SDK Samsung 10.0.126 e alvo `net6.0-tizen8.0`. Os binários de laboratório conservam as diferenças de produto entre R e J e as mesmas observações passivas de entrada e reprodução. A sonda da fila não injeta pausa artificial.

- O [registro dos pacotes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-pacotes.csv) contém os hashes das mídias e dos binários das duas construções. SHA-256 do CSV `ef31398e3e239055ae3d3a7fbf82328bf83f713ad98ca4f44c22899fb8d9fa21`.
- A [tabela das emendas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-emendas.csv) registra o último PTS anterior e o primeiro a partir de cada limite de 20 s. SHA-256 do CSV `dbc3a669d2dcebeef0b69cdf94d6fc0ba3c02053d8758d966ec31a92a9b9534a`.
- O [protocolo](PROTOCOLO.md) foi registrado antes da coleta. As identidades e as assinaturas dos binários de laboratório foram verificadas nas duas instalações antes do envio do primeiro OK cronometrado.

A verificação independente com ffprobe 9.0.2 conferiu o SHA-256 de cada um dos 3.360 pacotes de vídeo e dos 6.564 de áudio contra a sequência de pacotes original indicada pela tabela de repetição. A ordenação de apresentação do vídeo avança 512 unidades de uma base de 12.288 por segundo, ou 1/24 s, e cada ciclo recomeça por um quadro-chave. A trilha AAC avança 1.024 unidades de uma base de 48.000 por segundo entre pacotes. Os DTS são crescentes. A duração de apresentação das duas trilhas é de 140 s.

A duração AAC de 20 s não contém um número inteiro de pacotes. A fronteira de 20 s pode cair no meio de um pacote de áudio. O intervalo regular entre os PTS em torno da emenda é o teste de continuidade. A presença de trilha silenciosa não permite aferir estalo, volume ou sincronismo labial.
