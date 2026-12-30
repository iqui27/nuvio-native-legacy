# Android TV · por que um quadro entregue ainda pode deixar a tela parada

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Revisão de 30 de dezembro de 2026 após a rodada de aparelhos. Consulte os [dados por tentativa](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-laboratorio-4k.csv) e o [ensaio reproduzível](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/mkv-4k/tv/README.md). A busca complementar usou Firecrawl para localizar discussões, ler o Android Open Source Project, as notas do Media3 e o código por versão. O Context7 devolveu a documentação corrente, sem garantia de corresponder ao pacote consultado. Para confirmar nomes e valores, prevaleceu o código das versões indicadas abaixo.

## Duas esperas diferentes

Na sessão 12 a tecla chegou ao player de teste. Ele sinalizou o primeiro quadro em 619 ms. A camada registrou a primeira apresentação em 970 ms. A mudança para o estado pronto veio aos 4.250 ms e a segunda apresentação aos 4.566 ms. Um cronômetro encerrado no aviso do player ignoraria quase quatro segundos de tela parada. A medição parte do relógio da tecla na TV. Uma câmera externa ainda seria necessária para incluir o transporte do controle e a resposta do painel.

A mídia estava em AVC 3840 × 2160, SDR BT.709, 24 fps na origem, AAC estéreo silencioso a 48 kHz. O campo de FPS lido no primeiro evento do app veio como `-1`. O nome do decoder registrado no processo foi `c2.mtk.avc.decoder`. O player de laboratório usa os dois leitores HTTP da aplicação com controle de carga padrão do ExoPlayer. A aplicação completa usa outro controle de carga.

| Sessão | Arquivo | Consultou a camada | Posição ao encerrar | Entregues | Descartados | Descartados / soma |
|---|---|---|---:|---:|---:|---:|
| 12 | Virtual | Sim | 29,171 s | 143 | 537 | 79,0% |
| 24 | Virtual | Sim, com uma captura | 29,531 s | 142 | 558 | 79,7% |
| 36 | Virtual | Não | 30,543 s | 137 | 485 | 78,0% |
| 48 | Original | Sim | 29,857 s | 158 | 550 | 77,7% |

As quatro janelas terminaram 33 s após o aviso de quadro. Não houve transição de volta para espera após o estado pronto. O percentual é uma razão entre contadores do Media3 e não a fração de pixels perdidos no painel. Sem consultar o compositor ou sem o preenchimento virtual, o problema continuou. Permaneceram o transporte pelo ADB, a carga das máquinas, o aparelho, o mesmo fluxo AVC e a implementação de renderização. Ainda há várias causas possíveis. Só o leitor corrigido teve a janela longa. Os dados não permitem atribuir a perda ao reparo nem extrapolá-la ao Nuvio completo.

## O que mudou quando retiramos a ponte ADB

A segunda rodada manteve a TCL, o aplicativo isolado, a saída SurfaceView e o Media3 1.8.0. Em cada sessão longa o contador termina 33 s depois do aviso do player. Os tempos abaixo são medianas desde o OK registrado pela TV. As apresentações vêm de amostras do compositor. Os contadores de saída e descarte são somas dos registros finais do player, sem somar as janelas intermediárias.

| Caminho do arquivo em 4K | Sessões válidas | Aviso | Primeira apresentação | Segunda apresentação | Entregues | Descartados |
|---|---:|---:|---:|---:|---:|---:|
| Local na TV, quatro combinações | 16/16 | 236 ms | 232 ms | 372 ms | 12.635 | 0 |
| Local na TV, só o MKV AVC original, subconjunto acima | 4/4 | 238 ms | 234 ms | 359 ms | 3.158 | 0 |
| HTTP dentro da TV, leitor padrão | 2/2 | 466 ms | 464 ms | 631 ms | 1.578 | 0 |
| HTTP dentro da TV, leitor anterior | 2/2 | 401 ms | 407 ms | 557 ms | 1.579 | 0 |
| HTTP dentro da TV, leitor corrigido | 2/2 | 367 ms | 373 ms | 565 ms | 1.578 | 0 |

Em oito sessões locais, metade de cada grupo, não consultamos o compositor durante a reprodução. Por isso as medianas de apresentação têm metade da amostra local. Os números de entrega e a mediana do aviso incluem todas. Em todos os controles locais e nas seis sessões HTTP finais os contadores de perda de entrada, salto até quadro-chave, espera após o início e pausa ficaram em zero. O deslocamento médio do processamento de vídeo, ponderado pela contagem, foi +44,82 ms no arquivo e +44,87 ms no HTTP. Não há evidência para aumentar a antecedência de renderização no aplicativo inteiro com base na primeira rodada.

A mídia AVC em MKV e MP4 compartilha os 1.152 pacotes de vídeo e os 2.251 de áudio. Os grupos HEVC e AVC sem quadros B usam outro vídeo e servem apenas ao diagnóstico. O MKV AVC completo tem 68.302.716 bytes. Os APKs das rodadas local e HTTP usam o mesmo arquivo, SHA-256 `886b2a794a470c8a9393b6ebb86857d7a7f6765c8d3d0006df6e85271c67352a`. Na sessão 48 da primeira rodada conferimos tamanho, formato e amostras. Falta um hash integral daquela mídia para afirmar identidade byte a byte entre rodadas.

- [Pacotes e arquivos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-midia-local.csv) e [16 sessões locais](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-4k-local.csv). Cada sessão completa tem seis linhas de acompanhamento e uma linha `fim`.
- [Controle HTTP inicial](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-4k-loopback-v3.csv). As quatro partidas dos leitores Nuvio entregaram 3.157 quadros sem descarte. As duas partidas do leitor padrão falharam antes da primeira solicitação. O bloqueio era do seletor de proxy do laboratório. Os erros permanecem na série.
- [Controle HTTP corrigido](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-4k-loopback.csv) e [receita com os testes do seletor](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/mkv-4k/tv/loopback/README.md). A consulta do Android usou três vezes a origem local em cada partida do leitor padrão. Nenhum destino foi recusado. A leitura continua limitada ao caminho exato da mídia. A ordem foi padrão, anterior, corrigido, corrigido, anterior, padrão. A primeira abertura fria pode afetar a comparação.

### Quanto cada leitor pediu

Todos entregaram ao extrator 68.303.668 bytes por sessão. Uma busca interna pode reler dados. Cada leitor Nuvio recebeu 20 respostas parciais e o servidor contabilizou 69.351.484 bytes escritos. O padrão recebeu três respostas parciais e o servidor registrou 85.997.628 e 87.242.812 bytes escritos, com um envio interrompido em cada sessão. Nenhuma sessão final teve erro de servidor, resposta 200 ou recusa. A contagem de escrita inclui dados que podem ter ficado nas filas de transporte. Não equivale a bytes consumidos pelo decoder.

Esse ensaio elimina a necessidade de uma rede externa para o fluxo de mídia. A carga, a rota da rede, o servidor, as respostas e o instante do teste mudaram em relação à ponte. A perda de 78% observada com a ponte não se repetiu. A evidência disponível não identifica uma causa única. Ainda falta o controle por HTTP direto na rede local sem ADB como intermediário de mídia, com variação de latência, limites por conexão, 4K de alta vazão, áudio audível e o controle de carga do aplicativo.

## Da primeira apresentação ao movimento na aplicação

As [aberturas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-aberturas.csv) da aplicação completa usaram outro conteúdo, AVC 1080p e AC-3 de seis canais. Em G, na volta rápida, a mediana do intervalo entre as duas primeiras apresentações foi 742 ms. Em A final foi 304 ms. Após espera longa os dois grupos ficaram perto de 33 ms, embora o aviso do player precedesse a primeira apresentação em cerca de 800 ms. O ponto da espera muda entre cenários.

Em três [gravações](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-visual.csv) de G pela ficha foi possível cruzar os dois relógios no mesmo gesto. Na tabela, os tempos partem do OK. O último campo vem de amostras discretas da imagem composta. A presença da gravação também pesa no aparelho.

| Ensaio | Aviso monotônico | Camada | Segunda apresentação | Primeira cena nas capturas | Cena nítida |
|---|---:|---:|---:|---:|---:|
| PGV01 | 3.040 ms | 3.069 ms | 3.954 ms | 3.998 ms | 4.072 ms |
| PGV03 | 3.540 ms | 3.574 ms | 4.515 ms | 4.615 ms | 4.732 ms |
| PGV05 | 3.429 ms | 3.445 ms | 3.862 ms | 3.950 ms | 4.217 ms |

Nas três, a primeira cena positiva caiu de 45 a 100 ms após a segunda apresentação. Em duas faltou a sequência de quatro apresentações no trecho curto da sonda. Na saída do controlador, `eventTime` é o instante da tecla, e o Winscope usa o instante do atendimento da tecla registrado no log. Uma diferença pequena ou negativa entre esses instrumentos é possível. O cruzamento não prova que a interface cobriu um quadro pronto ou que houve um atraso fixo no decoder.

O [controle de saída do Media3 1.8.0](https://github.com/androidx/media/blob/1.8.0/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/video/VideoFrameReleaseControl.java#L335-L381) pode liberar o primeiro quadro antes de o relógio avançar. A investigação pelo Firecrawl apontou o histórico de problemas no início do áudio. O Context7 retornou a documentação 1.8.1 para a consulta sobre a 1.8.0. Conferimos a assinatura no [AnalyticsListener 1.8.0](https://github.com/androidx/media/blob/1.8.0/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/analytics/AnalyticsListener.java#L951-L964). `onAudioPositionAdvancing` distingue o instante estimado de início do áudio da hora da notificação. O Nuvio já registra ambos no Android. Os arquivos filtrados desta bateria não preservaram esse evento. Não há evidência suficiente para atribuir a espera ao áudio.

Para a próxima medida, correlacionar a seleção de trilhas, a prontidão, o relógio estimado de áudio e a segunda apresentação na mesma sessão. Manter a saída de áudio, HDR, a tela de abertura e a política de sincronização. Só mudar uma delas depois de localizar o atraso.

## O que instrumentar e em que ordem

1. **Dividir a partida.** Registrar a tecla, a origem confirmada, a adoção com reserva real, o primeiro byte, a primeira amostra, o aviso do decoder, a apresentação da camada, a primeira cena reconhecível, a segunda imagem e o começo da cadência. Usar o mesmo identificador efêmero por pedido. Uma troca de superfície pode disparar outro aviso.
2. **Separar entrada e saída do decoder.** A cada cinco segundos capturar diferenças de `queuedInputBufferCount`, `droppedInputBufferCount`, `droppedToKeyframeCount`, `renderedOutputBufferCount` e `droppedBufferCount`. O último já inclui os descartes de entrada. Somá-los novamente inflaria a perda. Conferir a [implementação de DecoderCounters na 1.8.0](https://github.com/androidx/media/blob/1.8.0/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/DecoderCounters.java).
3. **Comparar prontidão com a hora prevista.** Em [onVideoFrameProcessingOffset](https://developer.android.com/reference/androidx/media3/exoplayer/analytics/AnalyticsListener#onVideoFrameProcessingOffset(androidx.media3.exoplayer.analytics.AnalyticsListener.EventTime,long,int)), acumular tempos e contagens antes de dividir. Valor negativo significa que os quadros ficaram disponíveis tarde. Associar ao tempo de mídia realmente em reserva, às pausas e à fila de leitura. Não guardar mensagens livres, títulos, URLs ou chaves.
4. **Controlar a rede.** O teste sem rede passou. Repetir os mesmos pacotes por HTTP direto na rede local. Alternar a ordem, incluir controle longo de ambos os leitores, observar pressão de memória, energia, calor, pausas e diferença entre áudio e vídeo. Trocar o codec serve para diagnóstico separado. Não contar a recodificação como melhoria de qualidade equivalente.

## Candidatos para a bancada

| Mudança | Evidência e decisão |
|---|---|
| Programar a saída um pouco antes | O [controle da 1.8.0](https://github.com/androidx/media/blob/1.8.0/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/video/VideoFrameReleaseControl.java) usa 50.000 µs. O [código da fábrica na 1.11.2](https://github.com/androidx/media/blob/1.11.2/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/DefaultRenderersFactory.java) expõe `setVideoRendererEarlySchedulingThresholdUs` como experimental. O [renderer da 1.11.2](https://github.com/androidx/media/blob/1.11.2/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/video/MediaCodecVideoRenderer.java) mantém 50 ms por padrão. A [nota de versão](https://developer.android.com/jetpack/androidx/releases/media3#1.11.0) menciona um nome diferente. Usar o artefato exato. Após resolver a [migração isolada](../../tools/play-media3/README.md), comparar o padrão com uma janela maior mantendo sincronismo e taxa de descarte como limites. |
| Antecipar só a fonte com chance real de adoção | O [PreloadManager](https://developer.android.com/media/media3/exoplayer/preloading-media/preloadmanager) oferece controle de prioridade. A aplicação já prepara mídia. Antes de trocar a implementação, medir o tempo entre a confirmação da origem e a reserva positiva. Uma preparação adotada ainda pode estar vazia. Não aumentar conexões em rede limitada. |
| Testar o caminho direto do decoder ao hardware de exibição | O [AOSP](https://source.android.com/docs/devices/tv/multimedia-tunneling) descreve o relógio de áudio, o primeiro quadro e o compositor no modo de túnel. Exige suporte das faixas, áudio e vídeo sincronizados, validação de legendas, sobreposições e HDR. Mudar o caminho também muda o que é possível medir pela camada. Manter em aparelho de teste até confirmar por imagem externa. |

O [relato de TV sobre agendamento](https://github.com/androidx/media/issues/2990) motivou a investigação. [Outro relato em MediaTek](https://github.com/androidx/media/issues/3347) trata de HEVC, com discussão de timestamps do contêiner. A TCL aqui recebeu AVC em Matroska. Não há diagnóstico comum confirmado. Aumentar a tolerância de descarte pode melhorar o contador e deixar o vídeo atrasado. A primeira exigência continua sendo movimento real e som sincronizado.

## O custo de reabrir no byte quatro

O [ensaio da JVM com Media3 1.8.0](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/README.md) reproduz o trabalho entre o clique e a primeira amostra comprimida. O [reconhecedor de Matroska](https://github.com/androidx/media/blob/1.8.0/libraries/extractor/src/main/java/androidx/media3/extractor/mkv/Sniffer.java#L39-L56) pede quatro bytes. O [extrator](https://github.com/androidx/media/blob/1.8.0/libraries/extractor/src/main/java/androidx/media3/extractor/mkv/MatroskaExtractor.java#L720-L737) só solicita a ida ao índice depois de interpretar os elementos necessários. Em seguida, [volta ao primeiro bloco](https://github.com/androidx/media/blob/1.8.0/libraries/extractor/src/main/java/androidx/media3/extractor/mkv/MatroskaExtractor.java#L1859-L1876). A ordem explica por que um salto imediato após oito bytes projetou um ganho que não chegou ao vídeo.

Nesta mídia, o primeiro salto veio após 238 leituras positivas, com 760 bytes ao todo. A troca para o leitor paralelo aconteceu logo após os quatro primeiros bytes. O novo GET ao byte quatro devolveu a espera que a adoção tinha evitado. No servidor com 650 ms por GET, a mediana até a primeira amostra caiu apenas 3,39 ms. Os dois caminhos exigiram quatro GETs. A abertura direta precisou de três. As [120 observações](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/resultados.csv) entregaram a mesma amostra AVC 3840 × 2160, verificada por tamanho e SHA-256. O ensaio não decodifica nem exibe essa amostra.

O [contrato de leitura](https://github.com/androidx/media/blob/1.8.0/libraries/common/src/main/java/androidx/media3/common/DataReader.java#L21-L39) admite retornos menores que o limite pedido. O [HTTP padrão](https://github.com/androidx/media/blob/1.8.0/libraries/datasource/src/main/java/androidx/media3/datasource/DefaultHttpDataSource.java#L716-L741) deixa o fluxo de entrada definir quantos bytes chegaram. A [entrada do extrator](https://github.com/androidx/media/blob/1.8.0/libraries/extractor/src/main/java/androidx/media3/extractor/DefaultExtractorInput.java#L134-L162) pode pedir mais dados para completar a inspeção. Assim, uma tentativa de ler até 4 KiB pode devolver só quatro bytes. Esperar pelo preenchimento total acrescentaria bloqueio em uma resposta fragmentada. A hipótese mais limitada é conservar o excedente de uma única leitura, sem esperar por um segundo pacote. A quantidade até o salto varia com a mídia.

O Context7 indicou o acervo do AndroidX. A busca pelo contrato de leitura não trouxe o trecho da versão embarcada. A consulta pelo Firecrawl e a conferência direta dos arquivos acima usaram a etiqueta `1.8.0`.

## O pedido do Android e o corpo lento

O [carregador progressivo da versão 1.8.0](https://github.com/androidx/media/blob/1.8.0/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/source/ProgressiveMediaPeriod.java#L1124-L1135) inclui duas flags de cache, a posição e a chave do item. Também envia um [campo ICY](https://github.com/androidx/media/blob/1.8.0/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/source/ProgressiveMediaPeriod.java#L1186-L1191), mesmo no VOD. As constantes de [IcyHeaders](https://github.com/androidx/media/blob/1.8.0/libraries/extractor/src/main/java/androidx/media3/extractor/metadata/icy/IcyHeaders.java#L26-L40) resultam em `Icy-MetaData: 1`. A consulta no Context7 ajudou a localizar a API mais geral. O Firecrawl, os fontes da etiqueta e o bytecode usado pela bancada permitiram conferir a versão exata.

O primeiro adaptador construía o pedido sem esses dados. Nos [48 controles com o pedido corrigido](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/pedido-real/README.md), todos os braços reabriram no byte zero ao adotar a ficha durante a abertura. Mantivemos o pedido do Media3. O [leitor da ficha](../../android/app/src/main/java/space/nuvio/nativelegacy/HttpPreparo.kt) verifica a representação antes de reaproveitar o tamanho ou compartilhar o trecho. Uma resposta com metadados de rádio intercalados ou que varie conforme ICY não serve.

A [série da integração](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/integrado/README.md) testou três revisões com o pedido real. A primeira aproveitou o cabeçalho. A segunda também limitou o fim da faixa na adoção do índice. No entanto, iniciar a leitura de corpo depois do clique podia acrescentar 644 ms se a resposta inicial parasse logo após os cabeçalhos. A terceira passou a usar os bytes de uma leitura que a ficha já havia iniciado. Se o clique chegar antes, o leitor segue para a reprodução paralela. Uma chamada anterior já bloqueada ainda pode demorar.

Na última série, com o atraso de corpo, a mediana foi 210 ms contra 211 ms. Na janela forçada após os primeiros quatro bytes, com 650 ms por GET, foram 1.325 contra 1.977 ms. Com o clique antes da leitura, foram 2.316 contra 2.306 ms. A duração natural entre os primeiros quatro bytes e o salto teve mediana de 0,220 ms na JVM do novo leitor. Nenhuma dessas medições mostra quantos cliques reais caem nesse intervalo.

O [ajuste de pré-carregar vídeo](../../src/ajustes.c) começa desligado. Ele pode consumir franquia e iniciar uma inclusão no serviço de debrid antes da reprodução. A [ficha](../../src/player.c) respeita a configuração, o estado do player e a rede permitida. Abrir a lista de fontes e preparar vídeo são ações distintas. A prioridade para a configuração padrão continua sendo encurtar o trabalho feito **depois** do OK.

## Quando o clique chega sem preparo

O índice de um MKV pode ficar no fim. Na versão 1.8.0, o [extrator Matroska](https://github.com/androidx/media/blob/1.8.0/libraries/extractor/src/main/java/androidx/media3/extractor/mkv/MatroskaExtractor.java#L1861-L1875) guarda o ponto de leitura, pede o índice e depois volta ao ponto guardado. O [carregador progressivo](https://github.com/androidx/media/blob/1.8.0/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/source/ProgressiveMediaPeriod.java#L1054-L1105) fecha a fonte ao sair do ciclo e abre a posição pedida na iteração seguinte. O Context7 consultado para 1.8.0 retornou referências da 1.8.1. A verificação deste comportamento usou os dois fontes da versão embarcada pelo Firecrawl e a leitura direta dos trechos correspondentes.

O [experimento de salto](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/salto/README.md) usou o mesmo arquivo físico e o mesmo extrator. A adaptação experimental controlava as fontes e os fechamentos. A variante normal N reabriu a fonte no retorno. S manteve a conexão inicial, abriu outra para ler o índice e retomou a primeira no ponto exato. Nenhuma variante iniciou tráfego antes do clique.

| Índice e rede | Mediana da primeira amostra N | Primeira em S | Efeito mais adiante |
|---|---:|---:|---|
| Índice final, 650 ms por resposta | 1.974 ms | 1.314 ms | Na 24ª, 2.879 ms em N e 2.221 ms em S. Abertura com três pedidos em N e dois em S. |
| Índice frontal, 650 ms por resposta | 662 ms | 666 ms | Um pedido nos dois. O salto já não existe. |
| Pausa após 96 KiB, 50 ms por resposta | 176 ms | 113 ms | A 8ª amostra chegou em 201 ms em N e 790 ms em S. |
| Desconexão após 4 KiB | 4/4 aberturas | 0/4 aberturas | O controle se recuperou ao reabrir. A variante continuou presa à primeira resposta. |

O [arquivo com 120 sessões](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/salto/salto.csv) inclui 144 buscas explícitas. Nesses saltos foram verificados o ponto de acesso, o tempo de apresentação e o conteúdo. Em outra bateria de 20 sessões, a [variante V](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/salto/disponivel/README.md) só usaria a primeira conexão se houvesse evidência de que todo o intervalo restante estava disponível. A [consulta de disponibilidade](https://developer.android.com/reference/java/io/InputStream#available()) é uma estimativa e pode retornar zero. V reabriu em todas as dez oportunidades. Com 650 ms por resposta, o servidor já havia escrito 492.472 bytes até a primeira amostra, contra 115.640 em N. O número de pedidos e o tempo de chegada continuaram praticamente iguais.

**Decisão.** S e V ficam no laboratório. O primeiro teste poupou uma viagem de rede em condições estáveis e criou novas falhas em condições adversas. O segundo evitou as falhas, mas gastou mais tráfego sem poupar a viagem. Em arquivos sob controle do serviço, o [índice na frente](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/remux/README.md) continua sendo a alternativa mais forte no material testado.

### Copiar em paralelo enquanto o índice chega

A [terceira variante, D](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/salto/drenagem/README.md), copia o restante da primeira resposta enquanto consulta o índice. A operação usa até 1 MiB, sem esperar mais nada quando chega a hora de decidir. Se a cópia estiver completa e validada, D retoma dali. Caso contrário, volta a abrir a fonte. Os [64 pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/salto/drenagem/pares.csv) somaram 128 sessões e 472 marcos. Os ganhos de tempo são as medianas das diferenças por par. A última coluna conta bytes escritos pelo servidor até o encerramento da fase.

| Condição | Uso da cópia | Ganho até 1ª amostra | Ganho até 24ª | Bytes a mais |
|---|---:|---:|---:|---:|
| Resposta normal a 50 ms | 0/4 | −5,90 ms | −8,53 ms | 655.360 |
| Resposta normal a 200 ms | 4/4 | 212,36 ms | 212,09 ms | 974.848 |
| Resposta normal a 650 ms | 4/4 | 667,13 ms | 666,48 ms | 778.240 |
| Primeira resposta cortada após 4 KiB | 0/4 | 0,06 ms | 2,86 ms | −16.384 |

Nos oito pares em que houve adoção, a mediana foi de um pedido a menos e 933.888 bytes a mais na primeira amostra. Ao chegar à 24ª ainda eram 933.888 bytes a mais na mediana. Esse marco tem PTS de 917 ms. Os blocos paralelos do leitor já avançam vários segundos além do extrator. O excesso escrito até ali não prova que esses bytes seriam descartados numa reprodução longa. Em 44 reaberturas concluídas sem adoção, houve 114.688 bytes a mais no encerramento.

Os [32 controles de interrupção](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/salto/drenagem/cancelamento.csv) devolveram as quatro vagas e encerraram os auxiliares. A primeira resposta truncada não impediu a abertura. Um teste retrospectivo que ignorasse o primeiro byte em menos de 100 ms evitaria 20 das 44 cópias descartadas nessas reaberturas. Esse limiar foi escolhido depois da medição e não prevê interrupção de rede.

**Decisão.** Preservar D como experimento. Além do custo de dados, o aplicativo precisaria coordenar o salto do extrator com o fechamento feito pelo Media3. Isso afeta cancelamento, cache, contagem de rede e erros. Uma bancada com fonte auxiliar não comprova o mesmo ganho no player Android. O caminho de menor risco para arquivos próprios continua sendo o índice frontal.

## Quando a primeira amostra chega e o áudio ainda precisa de dados

O [ensaio do primeiro bloco](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/README.md) usou um MKV físico sintético de 48 s. A origem dividiu uma única capacidade entre todos os pedidos. O leitor normal N recebeu o primeiro bloco paralelo inteiro de 4 MiB. A variante B pediu os primeiros 512 KiB e os 3,5 MiB restantes em separado. Os dois mantiveram o pedido inicial de 1 MiB e o disparo do primeiro bloco após a leitura de 128 KiB. O leitor e o adaptador de origem usados na série são os mesmos da integração `248038363`.

A primeira amostra de vídeo veio aos 96.178 bytes, antes do primeiro bloco paralelo, ainda sem áudio. A ordem de chegada dos quadros também não prova continuidade. Por isso o ensaio confere os pacotes de áudio e vídeo, os tempos de apresentação e a extensão sem lacunas a partir do início. Os 216 marcos de 56 sessões incluem 16 sessões interrompidas ou rejeitadas de propósito. Mais oito interrupções conferiram a devolução das quatro vagas enquanto o primeiro resultado estava pendente.

| Limite total e atraso por requisição | Economia para 1 s contínuo | Para 1,5 s | Para 2,5 s | Para 5 s |
|---|---:|---:|---:|---:|
| 2 MiB/s e 25 ms | 6.519 ms | 1.197 ms | 1.197 ms | 237 ms |
| 2 MiB/s e 350 ms | 6.962 ms | 1.184 ms | 1.187 ms | 320 ms |
| 8 MiB/s e 25 ms | 1.657 ms | 280 ms | 280 ms | 45 ms |
| 8 MiB/s e 350 ms | 1.757 ms | 370 ms | 370 ms | 184 ms |

Resultados em [medianas pareadas de N menos B](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/pares.csv). Cada linha principal reúne quatro pares. Em 2 MiB/s e 25 ms, o leitor aguardou mais 5.340 ms pelo complemento na mediana da variante B. Começar a tocar ao atingir um segundo de cobertura deixaria o espectador exposto a essa espera. A bancada mede dados disponíveis ao extrator, sem decodificar, apresentar imagem ou simular o relógio de reprodução do aparelho.

**Decisão.** Manter o bloco dividido em laboratório. Para separar a influência do agendamento, o teste seguinte preservou o tamanho do bloco e limitou a concorrência inicial.

## Quando antecipar o primeiro bloco só muda a hora da espera

Na [bancada de prioridade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/prioridade/README.md), N é o leitor de referência, com o mesmo código de `ParaleloDataSource.kt` em `8bd42225d` e `248038363`. P reservou a janela de pedidos ao primeiro bloco de 4 MiB até sua entrega e só então autorizou os demais. U leu com uma conexão de cada vez, em sessões independentes. As três políticas receberam os mesmos bytes do MKV de 48 s a cerca de 11,38 Mb/s. O ensaio é de abertura fria, sem preparo da ficha.

O leitor precisa sustentar a reprodução após mostrar a primeira cena. Para cada amostra, subtraímos do tempo de chegada a duração contínua de áudio e vídeo já disponível **antes** de recebê-la. O maior valor ao longo dos primeiros 8 s indica quanto um consumidor ideal teria de esperar para iniciar a 1× sem esgotar os dados. Essa conta usa o futuro observado na gravação. Não é um temporizador implementável no instante do clique. O teste não mede o tempo do decoder nem a imagem na TV.

| Link total | Limite por conexão | P com 1,5 s de reserva antes de N | P com 8 s de reserva antes de N | P com início teórico mais cedo | Diferença pareada no início teórico, P menos N |
|---|---|---:|---:|---:|---:|
| 2 MiB/s | Sem teto individual | 8/8 | 0/8 | 0/8 | +316 ms |
| 2 MiB/s | 0,5 MiB/s | 8/8 | 0/8 | 0/8 | +7.029 ms |
| 8 MiB/s | Sem teto individual | 8/8 | 0/8 | 8/8 | −1.167 ms |
| 8 MiB/s | 2 MiB/s | 8/8 | 0/8 | 4/8 | +6 ms |

Cada linha combina quatro pares com 25 ms e quatro com 350 ms de atraso por GET. Os [pares de origem](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/prioridade/pares.csv) expressam o ganho de N menos P. A tabela inverte esse sinal para mostrar o custo de P. Os corpos HTTP entregues pelo servidor custaram de 4.571.136 a 5.128.192 bytes adicionais com P. Houve dois GETs a mais em 21 pares, um em nove e empate em dois. O extrator consumiu os mesmos 11.660.950 bytes. O excedente entrou nos pedidos adiantados. Oito respostas truncadas foram rejeitadas, oito cancelamentos foram conferidos e oito sondas curtas chegaram aos 8 s.

O [controle U](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/prioridade/unica.csv) gastou três GETs por abertura. No teto de 0,5 MiB/s por conexão, iniciar ao reunir 1,5 s de áudio e vídeo teria deixado um déficit próximo de 13,5 s até os 8 s. A taxa inicial entre 32 e 128 KiB se sobrepôs em dois perfis de rede que exigem estratégias distintas. Um corte fixo baseado nessa janela não os separaria. Em conjunto, os [104 ensaios](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/prioridade/resumo.csv) não justificam distribuir a prioridade nem impor uma conexão única.

## Blocos de leitura em dois perfis de 4K

Quando a imagem demora porque faltam dados para começar a tocar, o tamanho do bloco muda o tempo até formar a reserva. Fizemos [144 sessões de leitura](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/tamanhos/README.md) com os mesmos arquivos 4K nos três tamanhos em cada perfil. Os tempos abaixo são diferenças medianas dentro de cada trio. O sinal negativo indica que o bloco de 2 MiB formou a reserva antes do bloco de 4 MiB.

| Perfil do arquivo e da rede | Trios | Tempo até 2,5 s de áudio e vídeo | Cobertura até 16 s |
|---|---:|---:|---|
| 11,38 Mb/s, seis redes | 36 | −1.327 ms | Mais cedo em 36 de 36, mediana de 1.128 ms de ganho. |
| 49,19 Mb/s, 8 MiB/s, 350 ms por GET | 6 | +234 ms | Mais tarde nos seis casos. |
| 49,19 Mb/s, mesma rede com 2 MiB/s por conexão | 6 | −185 ms | Mais tarde nos seis casos. Déficit mediano a 1× de 621 ms com 4 MiB e 1.563 ms com 2 MiB. |

**A primeira amostra de vídeo praticamente não mudou no perfil regular.** A diferença mediana foi inferior a 1 ms. Até 16 s o extrator consumiu as mesmas 386 amostras de vídeo e 751 de áudio em cada braço, com confirmação dos hashes. No perfil regular foram cinco GETs a mais com 2 MiB e 7,89 MiB escritos a menos até o encerramento. A opção de 1 MiB pediu mais 15 GETs que a atual e atrasou o marco de 16 s em oito trios.

Em alta taxa, tanto 1 quanto 2 MiB anteciparam os primeiros 1,5 s em todos os 24 pares com 4 MiB. Ambos atrasaram 5, 8 e 16 s em todos os pares. Na rede limitada por conexão, começar ao atingir a reserva de 2,5 s pode causar uma segunda espera maior. O cálculo usa os instantes de chegada das amostras e um consumidor ideal. Não medimos interrupções de um decodificador.

**Decisão.** Manter 4 MiB no app. Para reavaliar 2 MiB, medir a taxa de conteúdo de forma confiável, a adoção real desse leitor e o custo de pedidos adicionais. Exigir a primeira cena mais cedo sem piorar os 30 s seguintes no mesmo arquivo. A resolução 4K sozinha não identifica qual perfil é seguro.

## Quando é melhor concluir o pedido original

Pagar a espera de um GET adicional parece desperdício. A [prova de janelas pequenas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/janelas/README.md) comparou 336 leituras em 168 pares, com o mesmo conteúdo, mais 120 controles. As duas mudanças dependiam de o consumidor pedir um intervalo com comprimento explícito.

- **No fim do arquivo**, manter a conexão em vez de dividir o pedido trouxe os primeiros bytes antes em 64 de 64 pares elegíveis. O último byte chegou depois em 37. Na janela de 612.132 bytes, o teto de 2 MiB/s por conexão fez o custo depender da latência. A conclusão atrasou 242 ms com 25 ms por GET e adiantou 74 ms com 350 ms por GET.
- **No meio do arquivo**, requisitar todo o intervalo de mais de 1 MiB até 2 MiB já no primeiro GET economizou uma requisição e 16.384 bytes escritos em cada um de 48 pares. As medianas do ganho na conclusão variaram de 34 a 357 ms por condição.
- **Na abertura pelo Media3**, nenhuma das duas regras entrou. Nas [seis sessões com o extrator](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/janelas/mkv.csv), todos os 18 pedidos informavam comprimento desconhecido. Os índices de 952 e 961 bytes já cabiam em um GET. A chave de cache também desativa essas duas propostas.

Manter o leitor atual. Só retomar o ensaio do intervalo interno se houver registros de uso real dessa chamada, com a mesma possibilidade de reutilizar os bytes antes do consumo. O tamanho lógico do índice, isolado do pedido do player, não justifica modificar a leitura.

## Blocos de 4 MiB entregues em partes

O [ensaio com o extrator Media3](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/partes/README.md) mantém o tamanho dos pedidos e o limite de quatro vagas. A versão em teste deixa o extrator usar a parte já escrita de cada bloco de 4 MiB enquanto a rede preenche o restante. O vetor é o mesmo. Os dados posteriores exigem mesma URL, ETag forte, posição e total. A participação da variante foi deliberadamente restrita. O código só está na bancada.

Comparamos 64 sessões em oito combinações de rede e arquivo. Em cada par, a primeira amostra de vídeo e os marcos posteriores chegaram com os mesmos bytes, sequência e tempos de apresentação. De 1 a 16 s, o marco exige cobertura de áudio e vídeo. Cada número abaixo é a mediana do tempo economizado dentro do par. Os cenários tiveram pesos iguais dentro de cada perfil.

| Perfil | Pares | Primeira amostra de vídeo | Cobertura de 1,5 s | 2,5 s | 5 s | 16 s |
|---|---:|---:|---:|---:|---:|---:|
| 11,38 Mb/s | 24 | 3 ms | 1.855 ms | 974 ms | 9 ms | 37 ms |
| 49,19 Mb/s | 8 | 2 ms | 3 ms | 313 ms | 16 ms | 390 ms |

Nos 32 pares o marco de 2,5 s veio antes. O maior contraste apareceu quando esse marco ficou no meio do primeiro bloco do arquivo de 11,38 Mb/s. Com 2 MiB/s compartilhados e atraso de 25 ms, o controle chegou à reserva em 8,182 s e a variante em 5,187 s. Aos 5 s de mídia, os tempos de espera já eram 8,209 e 8,212 s. Chegar antes à reserva não aumentou a capacidade do link.

O risco aparece ao avançar o relógio com o que de fato chegou. Na taxa maior e com teto individual, começar junto com os 2,5 s deixaria a variante sem 243 a 428 ms para atravessar os primeiros 16 s sem uma pausa. Em quatro pares houve um GET especulativo adicional. Os [60 controles de falha e cancelamento](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/partes/defesas.csv) e os [12 controles do extrator](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/partes/controles.csv) não substituem medir a imagem, o custo de CPU e a retomada depois de um prefixo truncado no dispositivo.

O contrato [DataReader do Media3](https://developer.android.com/reference/androidx/media3/common/DataReader) permite leituras curtas. O requisito de identidade usa como referência a [combinação de respostas parciais do HTTP](https://www.rfc-editor.org/rfc/rfc9110.html#section-15.3.7.3). Monitorar também a frequência de origens aptas antes de investir nessa via. Não reduzir o limiar para 1,5 s com base nesse teste.

## Entregar o primeiro bloco por etapas sem perder a recuperação

O [segundo protótipo de leitura parcial](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/primeiro/README.md) separa o primeiro bloco de 4 MiB dos demais. A variante L publica 256 KiB por vez e reserva o último trecho até validar a resposta completa. Se a origem encerrar o corpo antes da hora, o leitor repete a mesma faixa e compara todos os bytes já publicados antes de liberar o restante. Um byte divergente encerra a recuperação. O arquivo precisa ter identidade forte e estável para que o mecanismo possa agir.

O comparativo mede N, que aguarda o corpo completo, e L, que também verifica a identidade nas respostas. Foram seis perfis regulares e dois de alta taxa, com quatro pares por condição. O leitor de laboratório usa o código de K e o extrator Matroska do Media3 1.8.0 na JVM do MacBook. As [versões recortadas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/primeiro/versoes.csv) distinguem esse ensaio da correção posterior de inicialização adaptativa e do APK usado na TCL.

| Arquivo sintético 4K | Pares | Ganho mediano até 2,5 s de reserva | Pares mais rápidos | Limite observado |
|---|---:|---:|---:|---|
| 11,38 Mb/s | 24 | 986 ms | 24/24 | Na condição a 2 MiB/s, começar com 1,5 s deixaria um déficit projetado de 2,022 a 2,081 s. |
| 49,19 Mb/s | 8 | 0,063 ms | 4/8 | Com teto individual, mesmo aos 2,5 s faltariam 453 a 544 ms em L. O quarto bloco já é necessário. |

Os [640 marcos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/primeiro/tabelas/sessoes.csv) das 64 sessões preservaram bytes, ordem, tempos de apresentação e contagem de amostras. A primeira amostra atrasou 0,135 ms na mediana pareada. As [86 verificações do leitor](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/primeiro/defesas.csv) e os [12 controles do extrator](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/primeiro/controles.csv) passaram. Esses testes não envolveram tela, decoder ou Internet. Um déficit projetado indica que os bytes dos primeiros 16 s não chegaram a tempo para essa hipótese de início. Não equivale a observar uma parada em TV.

**Custo.** A CPU subiu em 26 dos [32 pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/bloco/primeiro/tabelas/pares.csv). Nas condições regulares a 2 MiB/s, as medianas de aumento foram de 8,69% e 16,43%. Em alta taxa a 8 MiB/s, 350 ms e sem teto individual, a mediana subiu 11,93%, com grande variação entre pares. O limite de 36 MiB vale só para os vetores das respostas. No caso regular foram alocados mais 84 KiB na mediana fora desses vetores. O orçamento não representa toda a memória do player.

**Decisão.** Manter o protótipo na bancada. Preservar os 2,5 s da regra comum e os 5 s de recuperação. A [regra de pouca memória](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt) inclui a TCL com 2,4 GB e impede o caminho rápido de 1,5 s. O [controle de partida](../../android/app/src/main/java/space/nuvio/nativelegacy/PartidaPlayer.kt) também exige evidência da abertura atual. A tabela do laboratório conhece a cobertura de áudio e vídeo por uma referência externa. O leitor HTTP de produção não recebe esse dado no instante de cada leitura. Usá-lo para disparar uma liberação extra criaria uma vantagem irreal na bancada.

## Quando o Play chega no último byte da inicialização

O [teste do objeto de inicialização](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/init-adaptativo/README.md) usou as mesmas trilhas de vídeo AVC e áudio AAC em Media3 1.8.0. Durante o preparo, o leitor HTTP da ficha podia ter entregue o último byte da inicialização. O Play trocava a fábrica para o acesso paralelo. A solicitação posterior de oito bytes feita pelo extrator passava a ser uma requisição além do fim, com resposta HTTP 416.

Na [comparação com a correção](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/init-adaptativo/fim/README.md), a revisão `838465071` manteve o leitor aberto para confirmar o fim em GET adaptativo de `.mp4` quando o tamanho total, a origem e a rede ainda conferiam. A promoção continua nos controles em que faltava conteúdo.

| Controle | K | Com correção |
|---|---:|---:|
| Extrações com fim normal | 38/40 | 40/40 |
| GETs da primeira tentativa nas 40 extrações | 50 | 48 |
| GETs nos 84 controles de transporte | 99 | 96 |
| Respostas 416 observadas nesses controles | 4 | 1 |
| Testes JUnit | 111/112 | 112/112 |

A abertura fria que recebeu 416 continuou visível. Em duas respostas parciais que acabaram na posição 413, a próxima leitura começou em 414. O extrator conferiu bytes, formato e posição. Os controles de cancelamento e de concorrência continuaram válidos. Confirmei a presença do reparo no [APK de teste](play-21-aparelhos/android-567e.txt). Não há cronometragem nova na TCL para esta mudança.
