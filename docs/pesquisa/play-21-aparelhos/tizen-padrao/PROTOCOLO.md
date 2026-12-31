# Controles complementares S e D · Tizen 10

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Fixados antes da coleta adicional. Reusar o mesmo clone isolado, as mesmas duas instalações de teste e a mesma mídia sintética de 3840 × 2160 AVC a 24 fps com AAC estéreo. A saída do emulador é 1920 × 1080. Se o processo do emulador ou seu controlador expirar entre as baterias, retomar somente o clone persistido e reconferir as duas identidades. Não reinstalar as aplicações para esta comparação.

- R é `9d62925c33b8b8335dfb533dbd4762cd8f972c5f`. I é `109b50a74123491bd91ed7ccf4dde1e9703acdff`. Os [registros dos pacotes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-pacotes.csv) têm SHA-256 `c5a779195597ca25bb40a0b49e9847a3eb5c450e364a57a9225f38ee316e3b98`.
- O [plano da coleta](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/plano-controles.json) tem SHA-256 `c22967df1ca1d6085fa9397f6c62f3b9606aea60913da6aa9d1242a6d4e82233`. Oito blocos, cada um com um par S e um par D. Em cada cenário, quatro pares RI e quatro IR. Um OK de 86 ms por abertura, sem repetição intencional. Qualquer despacho enviado é preservado. Se a preparação falhar antes do envio, registrar separadamente e tentar a mesma posição. Não retirar casos lentos.
- S usa o modo 21, somente o primeiro provedor. A recuperação por complemento está ativa, embora não haja fonte alternativa. D usa o modo 24, dois provedores, o segundo com resposta atrasada em aproximadamente quatro segundos e configuração padrão sem habilitar a recuperação. Conferir `profile` e `policy` a cada tentativa. Divergência em D é resultado relevante e fica fora do recorte em que se confirma a ausência de recuperação. Em D a fonte não é predefinida pelo usuário. Exigir concordância de seleção e serviço e relatar qual respondeu. Não há combinação de provedor único com recuperação desativada nesses pacotes.

## Dois relógios, sem converter um no outro

Os modos 21 e 24 não ativam a sonda SDL ou as trocas de sincronização. Medir no PC o intervalo entre o envio do OK ao monitor e a primeira imagem. Registrar a duração real pelo evento virtual do QEMU. Não estimar PrepareAsync até a imagem nem ação da ficha com base na hora de entrega de um pacote de dados.

Na aplicação, usar apenas diferenças no relógio monotônico do convidado. Comparar pedido de Play a escolha, escolha a chamada de `PrepareAsync`, chamada a retorno, retorno ao início de `Start`, a duração de `Start` e o tempo até a primeira posição positiva. O pedido de Play é marcado após liberar o temporizador da segunda origem. Os marcos de preparo e início são registrados antes e depois das chamadas, com a fração de milissegundo observada pela sonda.

## Imagem e qualidade

Aguardar a mesma ficha com Assistir, mais 2,9 s, verificando recorte do botão e ausência do padrão de vídeo. Registrar capturas aproximadamente a cada 85 ms, por até 48 s. A primeira captura com 31 acertos entre 45 pontos de cor identifica a presença da imagem. Tomar o início da última negativa e o fim da primeira positiva como limites em torno da leitura do PC. A estimativa central é o ponto médio.

Confirmar cores e movimento em mais duas capturas a 1,5 s e 5,5 s da primeira positiva. Nas imagens reduzidas a 800 × 450, exigir mudança de ao menos um pixel com diferença de luminância ≥25 na faixa de x 10–789, y 340–438 e no contador de x 0–39, y 0–11. Conferir condições, origem selecionada e servida, saída, resolução do vídeo, codecs e cadência. Cada tentativa deve ter um único pressionar e soltar curto (<700 ms no QEMU), sem troca de formato.

Comparar somente dentro do mesmo cenário por par de execuções. Reportar mediana de I menos R nos pares com qualidade e configuração confirmadas nos dois braços e, separadamente, os pares com imagem. Os limites são os extremos possíveis de cada diferença pelas capturas. Contar direções não sobrepostas e apresentar medianas pela ordem dos braços. Não comparar as baterias como se tivessem a mesma instrumentação.
