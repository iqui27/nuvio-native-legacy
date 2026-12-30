# Do clique à imagem nas TVs

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

30 de dezembro de 2026 · Nuvio Native Legacy 2.1 · branch local `feat/play-instantaneo-21-integrado`

[Abra o painel com as tentativas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/painel.html) ou consulte o [plano por plataforma](play-instantaneo-21.md), o [estudo de concorrentes](do-clique-a-cena.md) e o [aprofundamento técnico](quando-dar-play.md).

## Decisão de produto

**Manter os reparos em validação e segurar a distribuição ampla.** O maior ganho apareceu quando a fonte preferida já estava pronta e as demais não podiam melhorar a escolha. No emulador Tizen com recuperação ativa, a imagem chegou 3,825 s antes na mediana dos oito pares. No padrão houve atraso de 169 ms, com a mesma proporção de aberturas rápidas e estáveis. Na TCL a primeira cena da ficha ainda levou cerca de quatro segundos. Na LG a imagem chegou antes, mas houve nova espera em quatro de seis aberturas de cada versão. A rede pública ainda pode provocar queda de 4K para 1080p.

O dado mais útil para priorizar o próximo passo é **quando** o app chegou a dois segundos na TCL. Isso só ocorreu após a permanência mais longa na ficha, nos dois grupos finais. Aproveitar o tempo natural de leitura da sinopse ajuda quem lê. A pessoa que já sabe o que quer assistir ainda espera quase quatro segundos. A meta continua sendo atender aos dois gestos.

A principal meta é o percentual de cliques com a cena certa em até dois segundos, 30 segundos de reprodução estável na mesma carga e nenhuma decisão técnica imposta ao usuário. Manter episódio, posição, edição, resolução, faixa dinâmica, idioma, canais de áudio e legendas. Uma tela de capa ou o aviso inicial do decoder não comprova a experiência. Quando falta uma medida, deixamos a conclusão em aberto.

| Cenário | Referência | Candidata | Leitura |
|---|---:|---:|---|
| TCL, ficha, primeira cena visível | 3,831 s | 3,998 s | G chegou 167 ms depois nas medianas de três gravações por versão. |
| TCL, ficha, título nítido | 3,997 s | 4,217 s | Diferença de 220 ms. As condições de preparo variaram. |
| TCL, após espera na ficha | 0,981 e 4,320 s | 1,044 s | A teve dois resultados muito diferentes. G aproveitou os três preparos. |
| LG C9, Continuar, crédito legível em 4K | 16,23–17,47 s | 10,66–12,10 s | Seis tentativas por grupo, B antes de A, mesma apresentação declarada. |
| Tizen 10, configuração padrão, U e K | 1,246 s | 1,415 s | Doze pares. Imagem até 2 s e 30 s de movimento em 11/12 de cada versão. |
| Tizen 10, preferência pronta, recuperação ativa, U e K | 5,199 s | 1,413 s | Oito pares. Imagem até 2 s e 30 s de movimento em 0/8 de U e 7/8 de K. |
| Tizen 10, preferência pronta, recuperação ativa, R e J | 5,966 s | 1,840 s | Sete pares completos. Um OK de R abriu Fontes. Estabilidade confirmada em 7/8 de R e 8/8 de J. |
| Tizen 10, configuração padrão, R e J | 1,842 s | 2,055 s | Oito pares. Estabilidade confirmada em 7/8 de R e 6/8 de J. |
| Tizen 10, preferência tardia, ensaio anterior R e I | 5,336 s | 5,463 s | Nenhum clique em até 2 s. A diferença pareada de +100 ms ficou dentro da incerteza de captura. |
| Tizen 10, uma fonte, ensaio anterior R e I | 2,709 s | 2,913 s | Oito pares. O sinal mudou com a ordem e com a retirada do primeiro bloco. |

A [comparação U e K](#o-que-mudou-em-relação-à-integração-21) usa o código da 2.1 em `1c6b044bc` e a revisão integrada `4dfdf63fb`. As medições nas duas TVs e as rodadas anteriores do emulador usaram os pacotes identificados em cada seção. O código reunido em `8f88ff8ea` acrescenta correções posteriores a essas medições.

As referências não designam o mesmo binário em todos os aparelhos. Os títulos, relógios e marcos de imagem também são distintos. Uma média única esconderia as diferenças. O maior ganho é específico de um cenário controlado. Não houve comparação simultânea com aplicativos concorrentes nem medição óptica com câmera externa.

## TCL com Android TV

A TCL G08, Android 14, executou o aplicativo e o laboratório em rodadas distintas. A base A era o APK instalado no começo do ensaio. Para Big Buck Bunny, a amostra comparável tinha H.264 1920 × 1080, 30 fps, SDR, AC-3 de seis canais a 48 kHz e duração de 634.533 ms. Conferimos seleção e formato declarados. O áudio era identificado como `und`. Esse campo não identifica a língua falada nem comprova saída física multicanal.

### O OK visto pela TV

O [coletor](../../tools/play-qoe/README.md#android-tv-físico) distingue o sinal do Media3, a primeira apresentação da camada de vídeo, a segunda apresentação e a primeira sequência de quatro apresentações. Para esta última, cada intervalo pode ter até dois períodos do vídeo mais 1 ms. A medição começa no evento da tecla no Android. O tempo de transporte do controle fica de fora.

**E** reabre a ficha por link de catálogo. O processo já está ativo. **Q** retorna à ficha e dá Play logo depois. **W** acrescenta cinco segundos. Os dois gestos de volta alternam a ordem em cada lote. Os binários foram medidos em blocos, sem randomização. Isso deixa variações de rede, carga e cache misturadas ao efeito da versão.

| Gesto | Versão | Válidas | Espera antes do OK | Aviso | Primeira camada | Segunda | Começo da sequência | Intervalo entre as duas primeiras |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Ficha | A final | 6 | 1,348 s | 3,758 s | 3,785 s | 4,333 s | 4,400 s | 508 ms |
| Ficha | G | 6 | 1,332 s | 2,903 s | 3,098 s | 3,624 s | 3,598 s | 321 ms |
| Volta rápida | A final | 10 | 2,528 s | 3,508 s | 3,535 s | 4,020 s | 4,020 s | 304 ms |
| Volta rápida | G | 12 | 2,526 s | 2,984 s | 3,002 s | 3,745 s | 3,745 s | 742 ms |
| Após espera | A final | 9 | 7,636 s | 0,187 s | 1,031 s | 1,064 s | 1,031 s | 33 ms |
| Após espera | G | 12 | 7,715 s | 0,180 s | 1,027 s | 1,060 s | 1,027 s | 33 ms |

Cada coluna é a mediana calculada por tentativa. A sequência pode começar na primeira apresentação. O intervalo entre imagens é calculado dentro da tentativa, antes de tomar a mediana. Os tempos de primeira camada diminuíram em 687, 533 e 4 ms. Ao parear apenas o mesmo lote e ordem, G ganhou em 5/6, 8/10 e 4/9 tentativas. As economias medianas por par foram 830, 236 e −21 ms. Na volta rápida, a vantagem cai para 208 ms por par ao exigir quatro apresentações.

Em G, 10/12 voltas rápidas adotaram preparos com `buffer_ms=0`. Nessas dez, a camada apareceu em 3,116 s e a sequência começou em 3,825 s. A duração de mídia pronta era zero. Já podia haver dados em trânsito. Após a espera, a mediana de prontidão de G ficou em 52 ms e a primeira apresentação em 1,027 s. Dez preparos tinham 5.760 ms de reserva ao dar Play, com camada em 1,005 s. **A meta é transformar o tempo que a pessoa já passa na ficha em mídia útil.** Esperar mais antes de aceitar o OK só deslocaria a demora.

Agrupando as 30 aberturas de G pela **mídia disponível no OK**, a diferença é mais clara. A duração fica em branco quando a adoção não foi registrada. A coluna final conta apenas a chegada da primeira camada. As linhas são observacionais. Cada grupo teve tempos e gestos anteriores diferentes.

| Preparo | Espera antes do OK | Até a primeira camada | Intervalo até a segunda | Primeira camada até 2 s |
|---|---:|---:|---:|---:|
| Sem sinal de adoção | 1,349 s | 3,042 s | 300 ms | 0/9 |
| Adotado, reserva de zero segundo | 2,531 s | 3,099 s | 750 ms | 0/11 |
| Adotado, 5,760 s de reserva | 7,668 s | 1,005 s | 33 ms | 10/10 |

Todas as reservas positivas ocorreram na permanência longa. As onze adoções sem reserva incluem dez voltas rápidas e uma permanência longa. O resultado não demonstra que adotar trabalho em curso prejudica a abertura. Ele mostra que contar adoções como partidas rápidas superestima o benefício.

### O custo de esperar antes de apertar Play

O painel compara **duas voltas consecutivas à mesma ficha**. Q confirma logo após voltar. W acrescenta cinco segundos. Cada par usa a mesma versão, o mesmo lote e o mesmo número de repetição. Para G, seis pares começaram em Q e seis em W. Para A, foram cinco em Q e quatro em W entre os pares válidos. A ordem vem das [linhas observadas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-aberturas.csv), inclusive nas rodadas que retomaram a numeração anterior.

| Versão | Pares completos e válidos / iniciados | Tempo adicional até o OK | Mudança do OK à sequência | Mudança estimada de Voltar à sequência | Sequência mais tarde | De Voltar a pronto, no log |
|---|---:|---:|---:|---:|---:|---:|
| A final | 9/11 | +5.124 ms | −3.067 ms | +2.091 ms | 9/9 | +1.572 ms |
| G | 12/12 | +5.231 ms | −2.498 ms | +2.612 ms | 11/12 | +2.272 ms |

O número positivo indica mais espera em W. Para cada tentativa, somamos o tempo de Voltar até o registro do OK ao tempo do evento de OK até quatro apresentações seguidas. A última medida marca o início da sequência. Em seguida subtraímos Q de W no mesmo par e calculamos a mediana. Por isso as medianas das etapas não precisam somar o total. O [relógio do registro de OK](../../tools/play-qoe/README.md#android-tv-físico) e o do evento podem divergir. O único par G na direção oposta diferiu apenas 31 ms. Na última coluna, Voltar e o estado pronto do Media3 vêm do mesmo relógio. A direção da mediana se conserva. Prontidão, sequência e cena reconhecível são medidas diferentes.

PAW26 teve tecla ambígua e PAW31 não chegou à imagem. Os dois permanecem na contagem de pares iniciados em A. Não emparelhamos uma tentativa de outro lote para preencher a lacuna. O ensaio é exploratório. Na versão G, a estimativa de aumento ficou em 2.612 ms quando Q veio antes e 2.602 ms quando W veio antes. A recomendação é deixar **Assistir** disponível de imediato e antecipar o trabalho que for seguro durante a leitura natural da ficha. Uma espera artificial deslocaria o custo para antes do clique.

### O que entrou e o que ficou fora

- [182 tentativas principais](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-aberturas.csv). Cinco blocos completos de 30, 27 registros da volta ao original e cinco medições extras. Há 180 tempos válidos. As 30 aberturas G tiveram uma carga e nenhum dos dois diálogos monitorados na janela curta. Em A a falta de sinal dos diálogos significa cobertura desconhecida.
- Em A final, PAW26 teve tecla ambígua e PAW31 ficou sem quadro no limite de 20 s. A TV saiu da rede. Três tentativas previstas ficaram sem registro. As cinco extras foram preservadas como outro bloco. Não preenchemos dados ausentes com elas.
- A camada chegou em até 2 s em 8/25 válidas de A final e 10/30 de G. Em todas as registradas são 8/27 e 10/30 confirmações. Pela ficha e na volta rápida, houve zero confirmações nesse prazo em ambas as versões. Nas gravações finais pela ficha, as seis cenas ultrapassaram dois segundos. Com a permanência longa, as cenas apareceram nesse prazo em uma de duas tentativas A e três de três G. Os filmes foram interrompidos cedo nesse teste. Não há dados para assegurar 30 s estáveis.
- [28 pilotos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-pilotos.csv). Há 22 válidos, duas janelas sem quadro em 20 s, três janelas inválidas e uma tentativa sem confirmação antes da saída.
- [31 gravações](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-visual.csv). Cada positiva guarda também a última negativa, quando disponível. Em 22 houve duas apresentações reconhecidas na camada, 20 delas com sequência. Sete janelas cheias foram descartadas da leitura da camada. Uma tentativa não tinha a camada e outra perdeu o foco depois da cena. A gravação visual continua independente.

A ordem dos blocos principais foi A instalado, B inicial, C recompilado de controle, E intermediário, G com o reparo do índice e nova medição de A. No primeiro comparativo a cena nítida pela ficha foi de 4,292 s em A para 3,503 s em B, em três gravações por versão. A repetição com G não confirmou esse ganho. O APK original era universal. A versão final testada na TCL usava ARMv7. A recompilação de controle ajuda a enxergar essa diferença, sem eliminar o efeito de variações de rede.

### A imagem que a pessoa reconhece

A gravação da composição da tela usa o instante de atendimento da tecla e os metadados [Winscope](../../tools/play-qoe/winscope.py). A imagem reduzida a 960 × 540 é da captura. O arquivo em reprodução continuou 1080p. Na inspeção da abertura do filme usamos a primeira cena identificável e o momento em que a abertura se torna nítida. Conferimos a transição nas imagens vizinhas com auxílio da luminância, cor e diferença entre quadros nas 37 linhas centrais da amostra de 96 × 54. Esse critério é específico do filme. A gravação pode afetar o desempenho.

As 31 gravações passaram pela conferência de índice e de tempo dos dois quadros de transição e de seus vizinhos anteriores. O atendimento da tecla registrado no log e a geração do evento no Android são instantes diferentes. A precisão de cada medição visual depende do tempo entre capturas.

Na comparação final pela ficha, a espera **anterior** ao clique foi de 3,012 s em A e 5,790 s em G. Houve adoção de preparo em duas das três gravações A e nenhuma das três G. A primeira cena de G apareceu entre 45 e 100 ms depois da segunda apresentação nas três medições cruzadas. O [diagnóstico Android](play-android-imagem-21.md) detalha essa diferença e os controles de fluidez. Os 45 ms arredondam uma diferença de 44,5 ms no primeiro ensaio. O intervalo contém a abertura do filme, a apresentação e a composição da interface. A causa exata continua em investigação.

Após espera longa, G mostrou o título em 1,046, 1,034 e 1,044 s. As duas tentativas de A deram 4,320 s sem adoção e 0,981 s com adoção. Um comando Home de outro controle chegou após a cena nítida de PAV35. A última repetição prevista não ocorreu. A candidata não demonstrou superioridade nesse recorte.

### 4K pela internet e recuperação de qualidade

Os [13 registros de Sintel](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-sintel.csv) incluem seis com formato 4K, seis com queda para 1080p e um sem confirmação do filme. Os avisos de troca de superfície não contam como novos cliques. Algumas janelas 4K terminaram sem cena reconhecida.

Em PSBL00, a fonte tinha 4096 × 1744, AVC 24 fps, SDR e duração de 888 s. A seleção passou de AC-3 em russo para DTS em inglês, seis canais a 48 kHz. O player reportou o quadro em 287 ms. Aos 4,65 s de mídia houve uma espera de 6,60 s, com 739 ms de reserva. A vazão observada de aproximadamente 23 a 36 Mb/s ficou abaixo da taxa declarada, cerca de 52 Mb/s. Um início tão rápido, sozinho, não satisfaz o objetivo.

Em PSBV01, a primeira tentativa usou o link guardado a 49.430 kb/s. O pedido do índice partiu de 5.490.452.775 e tentou alcançar 5.491.501.350. Restavam 2.497 bytes. A reprodução recuou para a busca após 11,397 s. Em seguida apareceu uma origem anunciada a 40.628 kb/s. Aos 19,99 s do clique, a verificação registrou HTTP 404. A terceira rota usou 5.492 kb/s, 1920 × 1080 e AAC estéreo a 44,1 kHz. O primeiro aviso chegou em 23,496 s e a reprodução voltou a esperar. PSBX01 é um registro complementar do mesmo clique.

As aberturas seguintes em B, C, E e G mantiveram o arquivo de resolução inferior. Um aviso de 99 ms em G nessa condição fica fora de qualquer comparação 4K. Não sabemos se outra cópia 4K apta estava disponível. No [roteador](../../src/app.c), uma falha do link guardado encerra o uso daquela fonte e reinicia a seleção. Na revisão então testada, a busca normal de um filme não recebia a edição anterior como referência de desempate. Em empate técnico, outra edição 4K podia aparecer primeiro. A correção posterior trata o empate entre alternativas já confirmadas. A classificação de fontes pode preferir 4K e ainda assim ser pulada na retomada. A lista pode admitir opções diferentes por idioma, teto, compatibilidade e prioridade. O [cache da lista](../../src/fontecache.h), o [atalho de retomada](../../src/fontevolta.c) e a [memória de falhas](../../src/fontesmortas.c) têm critérios e prazos diferentes. Um 404 isolado não comprova que um deles causou a persistência em 1080p.

### Quando a recuperação em 1080p fica salva

A [prova de retomada na IBM](../../tools/play-lab/retomada-qualidade/README.md) reproduziu um caminho possível em cinco rodadas idênticas. Foram nove situações em Equilíbrio e nove em Qualidade máxima por rodada. A lista do filme tinha duas fontes do mesmo provedor e da mesma edição, ambas HEVC com indicação de português e DDP 5.1. O servidor local atendeu as sondas. O player simulado registrou as URLs. Os 90 pedidos não medem decodificação, velocidade ou imagem na TCL.

1. Sem link salvo, o seletor entregou 2160p. Com 1080p salvo, Continuar entregou 1080p sem consultar o verificador. As duas fontes estavam aptas e o classificador ainda sugeria 2160p.
2. Se o player também falhou na 4K e só o token da URL mudou, a [identidade da fonte](../../src/fontesmortas.c) coincidiu. A nova 4K ficou excluída. O seletor escolheu 1080p e a sessão gravou esse link. Com apenas o 404 da sonda ou outra 4K em caminho diferente, o seletor voltou a 2160p.
3. No processo seguinte, havia outra 4K apta em um novo caminho. A retomada ainda entregou o link de 1080p sem preferência manual. A [saída do player](../../src/player.c#L5197) não grava nesse link a diferença entre recuperação automática e escolha deliberada. A [preferência explícita](../../src/app.c#L9130) usa outro registro.

O [padrão de reutilização](../../src/ajustes_ux_padrao.inc#L325) é de 24 h. Uma escolha manual de 1080p precisa continuar valendo mesmo sem o último link. Em séries, o [grupo lembrado](../../tests/fontepref_auto.c#L192) também tem precedência intencional. O teste não justifica apagar ou reclassificar todos os links antigos. A intervenção deve reconhecer uma recuperação automática comprovada, conservar a fonte de reserva e medir a retomada com e sem uma 4K equivalente disponível.

### Dá para recuperar a 4K sem atrasar a retomada?

A [variante sem espera](../../tools/play-lab/retomada-qualidade/temporaria/README.md) associou a origem da escolha ao pedido, perfil e lista em uma cópia de laboratório. Preservou links antigos e escolhas manuais. Uma recuperação automática de 1080p só cedeu quando já existia prova válida de outra 4K equivalente. A ficha com preparo concluído conseguiu promover a fonte. O cartão Continuar de filme não pôde aproveitar esse efeito na abertura normal. O atalho de [reuso do último link](../../src/app.c#L10751) pula o preparo e, forçando os dois no mesmo ciclo, a prova ainda não tinha chegado.

O [segundo ensaio](../../tools/play-lab/retomada-qualidade/temporaria/espera150/README.md) reservou até 150 ms para a verificação da 4K. Para não aumentar a conta de GETs, transferiu a única sonda de 1080p para a 4K. Os [380 pedidos](../../tools/play-lab/retomada-qualidade/temporaria/espera150/resultados.csv) formaram 190 pares, incluindo erros, mudanças de estado, abandonos e dois ritmos do laço da aplicação. A tabela mostra os pares com resposta normal e laço de 16.667 µs. Cada atraso teve cinco pares por prioridade.

| Atraso programado | 4K com retomada imediata | 4K com espera | Tempo adicional mediano até entregar a URL |
|---|---:|---:|---:|
| 0 ms | 0/10 | 10/10 | +13,4 ms |
| 80 ms | 0/10 | 10/10 | +99,6 ms |
| 140 ms | 0/10 | 4/10 | +150,3 ms |
| 180 ms | 0/10 | 0/10 | +160,7 ms |
| 400 ms | 0/10 | 0/10 | +146,7 ms |

O limite da sonda não é o limite do tempo até a entrega. O laço precisa observar o resultado. Voltar impediu entregas tardias, embora o pedido pudesse terminar depois da saída. Cada tentativa usou um GET, além de aquecimentos HEAD na raiz. Nenhuma sonda curta comprova que a conexão sustentaria a taxa da 4K.

**Rejeitar a espera na forma testada.** Nos [quatro controles com a reserva vencida](../../tools/play-lab/retomada-qualidade/temporaria/espera150/reserva.csv), as duas URLs devolviam 404. Quando o player não sinalizava erro, a sonda original permitia abandonar a 1080p vencida até a primeira verificação aos 150 ms. A variante ainda esperava aos 30.000 ms e só recuava aos 30.001 ms do relógio injetado. O prazo vem da [regra de retomada](../../src/fontevolta.c#L523). Não foi uma espera de 30 s cronometrada em uma TV. Manter a verificação da reserva. Aproveitar apenas trabalho já autorizado e concluído quando ele existir, sem impor uma pausa ao toque.

### Quando a cópia HD já venceu

O [controle com até 100 ms para decidir](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/reserva100/README.md) comparou duas fontes do mesmo filme com edição, HDR, áudio e legendas declarados equivalentes. São 3.822 ativações em três séries. Os números abaixo vêm das 1.320 da última, separadas em quatro estratégias. O relógio termina na entrega da URL ao player simulado.

| Situação na última rodada | Corrida até a primeira resposta | Tratamento específico do HTTP 404 |
|---|---|---|
| HD vencida imediata e 4K válida em 55 ms | Escolheu 4K em 0/16, decisão em 19,3 ms | Escolheu 4K em 16/16, decisão em 71,8 ms |
| 4K vencida imediata e HD válida em 70 ms | Entregou HD em 18,7 ms | Entregou HD em 87,5 ms |
| Ambas vencidas e HD respondendo em 180 ms | Entregou HD em 19,0 ms | Entregou HD em 100,7 ms. O vigia recuou aos 200,7 ms nas 16 tentativas |

A estratégia sequencial escolheu 4K em 112 de 330 casos e fez 508 GETs. As duas paralelas chegaram a 62 e 79 escolhas em 4K com 628 GETs cada. O tratamento do 404 evitou repassar a mídia quando as duas recusas chegaram a tempo. Na revisão, 48 controles de mudança de contexto evitaram reaproveitar recusas de outro pedido. A série inicial havia solicitado nova verificação de 20 URLs já recusadas.

**Manter no laboratório.** A 4K nem sempre chega no prazo e o HTTP 500 ainda pode descartá-la. A corrida pode gastar duas consultas, atrasar a HD válida e escolher uma reserva que já venceu. Uma resposta de 128 bytes ainda não informa se o link sustenta o vídeo. A amostra foi construída para estudar os limites. Suas proporções não representam o catálogo.

### Quanta reserva é necessária para evitar uma pausa?

No [ensaio de reserva da IBM](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/reserva-4k/README.md), o orçamento foi de 2 s até a imagem e 30 s seguidos sem parar. Uma entrega útil constante de 36 Mb/s com vídeo uniforme de 52 Mb/s precisaria de pelo menos **51 MB antes do clique**. A 23 Mb/s seriam 103 MB. Isso exclui conexões, cabeçalhos e trabalho do aparelho. As taxas observadas em PSBL00 abrangem um trecho curto. Não sabemos se persistiriam por 32 s.

A simulação seguinte usa as posições, tamanhos e prazos de cada pacote de dois AVC 4K sintéticos. No de taxa variável, os bytes do primeiro quadro chegariam em 83 ms a 36 Mb/s. Para mostrar os primeiros 5 s sem parar seriam necessários 2,387 s de espera. Para sustentar os 30 s seriam 13,819 s sem preparo e 12,887 s com 4 MiB já disponíveis. Os [24 cenários](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/reserva-4k/limites.csv) incluem uma conexão que começa a 80 Mb/s e cai a 23 Mb/s aos 5 s. Nesse caso o primeiro quadro pede só 38 ms de transferência e os 30 s pedem 26,125 s de espera.

**Decisão para a seleção automática.** Entre entregas da mesma versão, priorizar a rota com capacidade sustentada para a faixa escolhida. A chegada rápida do cabeçalho não basta. Se faltar evidência, manter o modo normal. O ensaio não justifica antecipar dezenas de MB por título em foco, reduzir o buffer numa rede instável ou trocar 4K por 1080p.

### Isolamento da leitura do índice

O [laboratório MKV](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/mkv-4k/README.md) reproduz o fim de um arquivo lógico de 5.490.455.272 bytes. Ele compara o leitor anterior `2a9862df6` e o corrigido `e6163cf8a`. Em ambas as revisões, a aplicação precisa rejeitar um intervalo inválido. A correção usa o tamanho já confirmado para pedir somente os bytes que existem. O leitor continua validando a resposta.

| Controle na TCL | Anterior | Corrigido |
|---|---:|---:|
| Arquivo lógico, servidor corta a resposta no fim correto | 6/6 | 6/6 |
| Arquivo lógico, servidor ecoa o fim pedido, abertura normal | 0/6, erro de intervalo | 6/6 |
| Mesmo problema, destino direto | 0/6, prazo esgotado | 6/6 |
| Arquivo físico sem a extensão virtual, todas as rotas | 6/6 | 6/6 |

Nas [48 tentativas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tcl-laboratorio-4k.csv) o critério é alcançar a amostra de vídeo dentro do prazo. A primeira apresentação isolada não prova fluidez. As quatro sessões longas com ponte ADB registraram de 77,7% a 79,7% de descarte pela razão dos contadores. Repetimos com o conteúdo local e também com um servidor na própria TCL. Nas 16 sessões locais foram 12.635 quadros entregues e zero descartes. No HTTP final, seis sessões de 33 s entregaram 4.735 quadros e zero descartes, abrangendo os três leitores. A [análise dos controles](play-android-imagem-21.md) mantém os erros do primeiro piloto HTTP e separa os três transportes. A capacidade de reproduzir esse arquivo na TV está demonstrada. Permanece em aberto a estabilidade do streaming público em 4K com a mesma fonte.

## LG C9 com webOS

A LG OLED65C9PSA tinha firmware 05.50.00, SDK 4.10.0 e webOS 4.10.2. A referência era o Nuvio 2.1.0 instalado. B usou `9ee47b967`. Quatro pilotos do original, 14 tentativas curtas e oito registros adicionais totalizaram 26 comandos de Play. O último grupo inclui tentativas que não avançaram até o filme.

**Método.** Um único OK na ficha, relógio monotônico do aparelho e 20 amostras DISPLAY por abertura curta, a partir de sete segundos. A captura foi reduzida a 640 × 360. O tempo visual vai do início da última captura negativa ao fim da primeira com o crédito da Blender Foundation legível sobre as montanhas. Conferimos os quadros seguintes. Uma análise de brilho da faixa central apoiou a leitura das 280 capturas. O intervalo inclui o começo escuro do filme. O relógio interno mudou de critério entre versões e não substitui a imagem.

**Formato.** Em todas as [14 sessões curtas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/lg-curtas.csv), Sintel veio em 4096 × 1744, H.264, 24 fps, SDR, 49.463.560 bps declarados, 888 s, 13 faixas de áudio e quatro de legenda. O uMS confirmou AC-3 inglês estéreo, índice 5. As duas entradas Assistir de A foram separadas de Continuar. A posição iniciada era próxima de zero, sem prova de retomada no meio do filme.

| Continuar, mediana | A | B |
|---|---:|---:|
| Duração interna da carga do backend | 3,737 s | 3,869 s |
| Abertura até pronto | 3,769 s | 3,894 s |
| Pronto até tocar | 2,509 s | 1,805 s |
| Tocar até o marcador do player | 0,591 s | 0,554 s |
| Abertura até o marcador do player | 6,824 s | 6,246 s |
| Primeiro contorno observável | 15,87–17,05 s | 8,70–10,00 s |
| Primeiro crédito legível | 16,23–17,47 s | 10,66–12,10 s |
| Nova espera após o início | 4/6 | 4/6 |

A duração de carga termina quando o backend relata o carregamento. O [relógio da carga](../../src/video.c#L4601) começa antes da sonda e do envio da URL e é lido no [evento de conclusão](../../src/video.c#L2083). Pronto, tocando e marcador do player usam o [relógio da abertura](../../src/player.c#L9378). O tempo visual começa no envio do OK. A tabela calcula os intervalos internos por tentativa, antes da mediana. Não se devem somar as medianas ou subtrair relógios com inícios distintos. A diferença maior nas etapas do player apareceu entre pronto e tocar. O tempo da carga interna aumentou.

Em B, o [relógio do pedido](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/lg-inicio.csv) permite distinguir dois eventos de nome parecido. O evento `carga` apareceu aos 5, 4, 3, 7, 2 e 2 ms do pedido interno, mediana de 3,5 ms. O `loadCompleted` encerra o trecho medido dentro do backend, mediana de 3.868,5 ms. A primeira imagem estimada pela instrumentação do pedido veio aos 6,436 s na mediana. O marcador de avanço do player tem outro critério. Os dados mostram que a escolha já tinha terminado cedo nesses seis casos de fonte pronta ou salva. A comparação com A usa os indicadores comuns.

Em A-R8 o crédito ainda não era legível após 20,73 s. Mantivemos esse limite aberto. Ele não altera as duas posições centrais. B usou três fichas preparadas e três fontes guardadas. A usou quatro e duas. Mantendo três fichas preparadas e duas fontes guardadas por grupo, o intervalo da mediana fica em 15,15–16,40 s para A e 12,60–13,99 s para B. A diferença diminui. A ordem fixa, o tamanho da amostra e os links possivelmente diferentes impedem atribuir a melhora inteira ao código.

Das [oito tentativas adicionais](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/lg-longas.csv), três pararam no aviso de duração de Big Buck Bunny e uma falhou no registro do serviço do player. Quatro passaram de um minuto. Apenas A-L1 manteve 4K. Avançou pelos 30 s após o crédito e parou por 4,72 s aos 53,928 s de mídia. As outras três tocaram em 1080p após falhas observadas nas sondas, duas em B e uma em A. Faltou um par longo A/B com 4K preservado.

### Onde a imagem parou na C9

Nas doze aberturas curtas por Continuar, houve oito novas esperas. Em sete, o relógio do vídeo indicava de 2,6 a 2,9 s, com 0,1 a 0,4 s de reserva. Posição mais reserva resulta em 3,0 s nas sete. A oitava parou com 9 s de posição e 1 s de reserva. A partir do aviso de quadro estimado na instrumentação de B, as quatro novas esperas ocorreram após 2,997 s, 3,044 s, 2,993 s e 8,941 s. Essas durações usam o mesmo relógio por pedido. Os campos de [início de espera](../../src/video.c#L2127) vêm da posição e do último fim de intervalo que o serviço de mídia informou. O segundo campo já desconta a posição do primeiro. Ambos são arredondados a décimos de segundo. Isso localiza uma região de interesse e não comprova um limite fixo de três segundos no firmware.

Nas sessões longas, o [serviço de mídia do webOS](../../src/video.c#L2473) respondeu ao pedido entre 530 e 550 ms após o OK em A-L1. A carga interna levou 3,760 s, o marcador do player chegou aos 5,414 s da abertura e o crédito ficou legível entre 8,66 e 9,90 s do clique. As três sessões longas em 1080p tiveram resposta até 650 ms, mas diferiam em vídeo e áudio. Todas as quatro avançaram pelos 30 s depois do crédito. Só uma cumpriu esse trecho em 4K. A questão para a próxima medição é o que o proxy já tinha recebido e o que o player já tinha lido quando o fim do intervalo ainda indicava 3 s. Registrar também a idade da última informação do buffer, a posição contínua em bytes e qualquer troca de faixa. Evitar aumentar a espera de toda abertura sem distinguir atraso da origem, do proxy e do próprio serviço de mídia.

O [diagnóstico opcional da reserva](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/webos-reserva/README.md) permite testar essa hipótese. No primeiro aviso de cada pausa, informa a idade da posição, do último intervalo e da leitura do cache. Registra quantos bytes estão disponíveis a partir do ponto de leitura e se houve troca de faixa. O fio do player é o único que consulta o cache nativo. Uma leitura com mais de 250 ms fica marcada como antiga e perde os campos de bytes. Uma leitura indisponível nunca vira zero bytes por conveniência.

A IBM conferiu os 13 campos em 21 eventos sintéticos. Foram três repetições normais e três com ASan e UBSan. Com o [patch](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/webos-reserva/reserva.patch) desligado, o objeto de vídeo ARMv7 ficou idêntico ao original. Com a opção `NV_HTTP_BUFFER_DIAG` ligada, a compilação incluiu o novo registro. Os objetos de seleção de `b4f5a3d97` também compilaram e passaram na ligação parcial com o SDK de webOS. O ensaio não inclui a ligação final, o pacote de instalação ou uma nova sessão na C9. O diagnóstico não faz parte do aplicativo desta branch.

### Por que manter o prazo da sonda por enquanto

Na C9 os registros da sonda nativa indicaram zero bytes e total desconhecido nas 14 aberturas curtas de Sintel e nas quatro longas que chegaram ao filme. No [extrato](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/lg-inicio.csv), cada rodada aparece uma vez. A conferência relaciona a sequência dos registros de sonda à versão e à duração exata de `loadCompleted`, sem somar linhas repetidas da mesma tentativa. Os intervalos medidos nas quatro longas ficaram entre 480 e 560 ms. A [instrumentação do buffer](../../src/moviebuffer.c) agora separa espera, cancelamento, encerramento e descarte. Ela foi validada na [VM](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/lg-sonda-ibm.csv) e no [comparativo de arquiteturas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/lg-sonda-arquiteturas-ibm.csv). O daemon ARMv7 passou em 25 casos e o controle AArch64 em outros 25. Com três conexões, zero bytes apareceu tanto em recusas de poucos milissegundos como em tempos esgotados perto de 507 ms. Dez respostas válidas demoraram cerca de 326 ms. Baixar o limite para 300 ms teria descartado todas as dez.

Uma [experiência isolada de HTTP 206](play-webos-sonda-206.md) antecipou a recusa de uma resposta que já declarava um intervalo incompatível. Em [192 execuções](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/moviebuffer_206.csv), o ganho mediano foi 503 ms no caso de faixa deslocada com corpo atrasado em um segundo. As respostas válidas, incluindo as que chegaram após 430 ms, foram aceitas. A implementação experimental ficou restrita ao teste. A C9 ficou indisponível antes de receber o novo diagnóstico. A causa original permanece desconhecida. Para a repetição, manter a mesma mídia, servidor e trilhas, alternar a ordem dos binários e acompanhar pelo menos 60 s. Os perfis de vídeo publicados pela LG para [webOS 4.0](https://webostv.developer.lge.com/develop/specifications/video-audio-40) e [webOS 4.5](https://webostv.developer.lge.com/develop/specifications/video-audio-45) são referências por família. A reprodução observada na C9 não garante o mesmo resultado em outros modelos.

### A ficha pode evitar a segunda sonda na LG?

A [verificação da ficha](../../src/streams.c#L2419) pode pedir apenas 64 bytes e descartar o corpo. Já a [abertura do buffer nativo](../../src/dts/dts_engine.c#L2057) precisa de uma faixa de 256 bytes e do tamanho do arquivo. Uma playlist que começa após o byte 88 mostra por que os primeiros 64 não bastam. Um endereço igual também pode apontar para uma representação nova.

Na [prova isolada da IBM](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/webos-preparo/README.md), B substituiu um pedido de preparação já autorizado por uma leitura de 256 bytes, preservada para uso único. Cada lado fez 24 pedidos antes do Play. A exigiu outras 24 sondas no clique e B nenhuma. Nas [seis repetições com 90 ms de atraso](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/webos-preparo/medicoes.csv), a duração mediana do retorno do cache passou de 91,73 para 0,47 ms. Com atraso de 620 ms, o preparo custou 625,31 ms em A e 626,76 ms em B. A excedeu o prazo no clique e recorreu à leitura direta simulada. As 45 leituras de 64 KiB conferiram byte a byte. As 12 tentativas com playlist não usaram o cache de filme.

O arquivo de teste tinha conteúdo imutável conhecido e o clique veio após o preparo. A versão atual não conserva os dados nem comprova as mesmas condições. A prova acrescentou 192 bytes ao pedido anterior, sem iniciar nova busca. Não há resultado de tempo até a imagem na LG. Restringir o experimento a conteúdo com identidade garantida, manter a sonda em caso de dúvida e medir o custo quando o clique vier antes do preparo.

## Samsung Tizen com TPK nativo

Usamos o emulador Tizen 10 x86_64 no Windows, com saída em 1920 × 1080. Não havia TV Samsung física. O aplicativo usou o TPK nativo e o procedimento seguiu o [laboratório Tizen](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/tizen-tpk/README.md). O sinal de vídeo foi um padrão sintético conhecido, reconhecido pela cor em 31 de 45 pontos e confirmado com movimento posterior. O cronômetro começa antes do envio do OK. Portanto, inclui entrega de comando ao emulador. A resolução de entrada pode ser 4K mesmo com a saída em 1080p.

### O que mudou em relação à integração 2.1

A [rodada de 40 cliques](play-21-aparelhos/tizen-estabilidade-uk/README.md) compara a referência U (`1c6b044bc`, após a integração de #1614) com a candidata K (`4dfdf63fb`). O [protocolo](play-21-aparelhos/tizen-estabilidade-uk/PROTOCOLO.md) e a [ordem dos 20 pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/plano-estabilidade-uk.json) foram fixados antes da medição. Metade de cada cenário começou com U. Na ficha, a espera programada antes de enviar OK foi de 2,9 s. O segundo provedor só respondeu após 4 s do pedido. Nos 40 cliques, a primeira oferta foi escolhida e servida. Houve uma única pressão curta, imagem e movimento em todos eles.

O arquivo sintético de 140 s continha AVC 3840 × 2160 a 24 fps em SDR com AAC estéreo silencioso a 48 kHz. O emulador exibiu 1080p. Os tempos medem a chegada de uma imagem reconhecida pelo PC em pacotes instrumentados. A comparação cobre o conjunto das mudanças entre versões. Ela não isola um único patch, nem prova a mesma nitidez ou som na Samsung física.

| Configuração | Pares | Mediana U | Mediana K | K menos U por par | Limites da captura | Até 2 s e 30 s seguidos em U | Até 2 s e 30 s seguidos em K |
|---|---:|---:|---:|---:|---:|---:|---:|
| D, padrão com recuperação desligada | 12 | 1,246 s | 1,415 s | +169 ms | +63 a +275 ms | 11/12 | 11/12 |
| E, prioridade pronta e recuperação ativa | 8 | 5,199 s | 1,413 s | −3.825 ms | −3.937 a −3.713 ms | 0/8 | 7/8 |

A [contagem por prazo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-prazos.csv) conserva cada envio. Em D, ambas as versões chegaram em até 2 s em 12/12. Em E, U chegou depois dos 5 s em 8/8 e K chegou em até 2 s em 8/8. O movimento por 30 s foi confirmado em 37 dos 40 envios. As [lacunas de observação](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-lacunas.csv) em `KDY03`, `KEY05` e `UDY12` excederam 1 s nas capturas e nas leituras da posição. O sinal não permite classificar esses trechos como estáveis ou como uma pausa do player.

| Mediana das diferenças em cada par | D, padrão | E, prioridade pronta |
|---|---:|---:|
| Do pedido à escolha da fonte | 0 ms | −4.041 ms |
| Duração de `PrepareAsync` | +2 ms | +11 ms |
| Do retorno de `Start` à liberação da camada | +201 ms | +234 ms |
| Do OK à imagem, só pares com continuidade dos dois lados | +166 ms em 10 pares | −3.826 ms em 7 pares |
| Do OK à imagem, U primeiro | +213 ms | −3.867 ms |
| Do OK à imagem, K primeiro | +87 ms | −3.744 ms |

Cada mediana usa as diferenças dentro dos [pares](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-pares.csv). Não se somam as medianas das etapas. Os limites da captura tratam a resolução de amostragem. A [retirada de um par por vez](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-sensibilidade.csv) deixou a mediana entre +167 e +172 ms em D e entre −3.826 e −3.824 ms em E. Nenhuma dessas faixas é um intervalo de confiança para a população.

**Quando antecipar.** Em E a decisão do provedor explicou a maior parte do avanço. O pedido passou de 4,066 s para 20 ms até a escolha. A chegada da imagem adiantou nos oito pares, inclusive quando se inverteu a ordem das versões. Em D esse tempo de escolha já era de aproximadamente 16 ms em ambos os lados. Para medir quanto esse ganho pesa no uso diário, ainda falta a fração de aberturas em que a oferta preferida chega cedo e as outras não podem melhorar edição, faixa ou qualidade.

**Por que não retirar a proteção.** Em seis de 12 testes D de U, a subtração sem sinal contou 4.294.967.295 ms onde tinham passado zero. O prazo de 3 s abriu a camada sem exigir 250 ms de posição. K aguardou a posição em todos os casos. Nesses seis pares de D, K demorou 253 ms a mais até a imagem. Nos demais seis a diferença foi de 121 ms. U veio primeiro em quatro do primeiro grupo e em dois do segundo. Essa [divisão posterior por disparo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-uk/tizen-estabilidade-uk-contador.csv) mistura o gatilho com a ordem de execução. Não se pode atribuir os 169 ms inteiros a ele.

A [documentação do Player TizenFX](https://samsung.github.io/TizenFX/latest/api/Tizen.Multimedia.Player.html) exige estado `Idle` e ausência de `Display` para ativar `EnableExportingVideoFrame()`. O evento de decodificação é assíncrono e entrega um pacote de mídia. O [host TPK atual](../../tizen-tpk/Video.cs) configura `p.Display` antes de `PrepareAsync()`. Essa exportação exigiria mudar a rota de exibição e continuaria sem demonstrar quando os pixels apareceram. Mantivemos o limiar e a confirmação por captura.

### Imagem e continuidade no mesmo clique

A [repetição com movimento](play-21-aparelhos/tizen-estabilidade-rj/README.md) comparou R (`9d62925c3`) com J (`248038363`). Fixamos [o protocolo](play-21-aparelhos/tizen-estabilidade-rj/PROTOCOLO.md) e [a ordem dos 32 cliques](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/plano-estabilidade-rj.json) antes das compilações. Cada cenário teve quatro pares RJ e quatro JR. O segundo provedor demorava 4 s. O MP4 com 140 s repete sete vezes os mesmos 20 s de AVC 4K SDR a 24 fps com AAC estéreo silencioso. As 31 aberturas com vídeo usaram a fonte prioritária e o mesmo formato. A saída do emulador continuou em 1080p.

| Configuração | Pares com imagem | Mediana R | Mediana J | J menos R por par | Até 2 s e 30 s estáveis, R | Até 2 s e 30 s estáveis, J |
|---|---:|---:|---:|---:|---:|---:|
| E, recuperação ativa e prioridade pronta | 7 | 5,966 s | 1,840 s | −3.914 ms | 0/8 | 6/8 |
| D, padrão com recuperação desligada | 8 | 1,842 s | 2,055 s | +255 ms | 4/8 | 3–4/8 |

As medianas de tempo usam as duas versões dos mesmos pares. A coluna de diferenças calcula primeiro J menos R em cada par. As contagens conservam todos os OK. As capturas colocam a diferença entre −4.027 e −3.801 ms em E e entre +141 e +367 ms em D. Esses limites descrevem a incerteza dos carimbos. Não estimam a variação de outros aparelhos.

**Onde J ganhou tempo.** Em E, a escolha ficou pronta 3.994 ms antes na mediana por par. A imagem chegou antes nos sete pares. Em REJ02 o OK durou 89 ms no injetor e 92 ms nos eventos SDL. A aplicação tratou a pressão após 24 ms e a soltura após 839 ms. R contou 908 ms, passou de 700 ms e abriu Fontes. A [checagem do gesto](play-21-aparelhos/tizen-estabilidade-rj/AJUSTES.md) confirma o erro. A leitura de 92 ms pela regra de J nessa tentativa é uma projeção.

**Onde investigar.** Em D, J foi mais lento em cinco pares, mais rápido em dois e as capturas se sobrepuseram em um. A escolha demorou 54 ms a mais. O preparo interno economizou 65 ms e o primeiro avanço do relógio, medido desde o pedido, chegou 98 ms antes. Nenhum par sincronizou suficientemente os dois relógios em torno do fim do preparo. Não dá para atribuir o atraso visual a uma etapa. Nos cinco pares estáveis dos dois lados, J demorou 341 ms a mais. Em quatro pares R abriu a camada cedo por erro de contagem e J foi mais lento nos quatro. É uma associação observada depois da coleta.

**Continuidade.** Para cada vídeo, conferimos as 61 capturas, avanço de pelo menos 29 s em 30 s, passagem pela emenda aos 20 s e eventos do player. Em E, R passou em 7/8 e J em 8/8. Em D, R passou em 7/8 e J em 6/8. Em JDJ04 faltaram leituras por 1.065 ms. Em JDJ07 faltaram capturas por 1.466 ms e o relógio avançou só 102 ms num intervalo de 1.363 ms. Em RDJ08 a imagem ficou igual por 1.000,093 ms. A continuidade ficou sem comprovação nesses três casos. O player não notificou pausa nem erro. Os 356 avisos de reserva inferior a 100% vieram de 15 partidas e todas as sequências chegaram a 100% até 278 ms após `Start`.

O [registro de preparação](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-preparacao.csv) separa sete interrupções anteriores ao Play. Quatro ocorreram sem ficha, duas por foco incerto e uma mostrou Continuar. A manutenção do progresso ocorreu apenas nas identidades sintéticas do laboratório. Todos os cliques cronometrados foram preservados.

**Manter a proteção de 250 ms.** A [análise do relógio](play-21-aparelhos/tizen-estabilidade-rj/relogio.md) achou duas leituras positivas em avanço, encerradas antes da decisão e ainda abaixo do limiar, em seis de 16 aberturas de J. A margem mediana nesses seis casos foi de 125,5 a 128 ms. Considerando zero nos outros dez, a mediana geral é zero. A sonda omite leituras próximas e não confirma a imagem. Baixar o limiar ainda não tem benefício visual demonstrado.

### Integração contra a referência dos ensaios

Esta é a rodada anterior com I, sem a janela de 30 s de J.

Na [comparação alternada](play-21-aparelhos/tizen-integracao/README.md), R é a referência `9d62925c3` e I é a integração `109b50a74`. As [duas versões](play-21-aparelhos/tizen-integracao/VERSOES.md) receberam a mesma instrumentação de laboratório. Os seis arquivos de áudio e legenda que mudaram até `248038363` ficaram fora deste ensaio visual. O [protocolo](play-21-aparelhos/tizen-integracao/PROTOCOLO.md) fixa a ordem antes dos testes. Para cada cenário houve quatro pares começando em R e quatro começando em I. Cada tentativa abriu um processo novo e esperou a ficha mais 2,9 s antes do OK.

Os [32 cliques](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/tizen-pares.csv) abriram a fonte certa e exibiram o vídeo esperado. O arquivo era o mesmo nas duas origens, AVC 3840 × 2160 a 24 fps, SDR e AAC estéreo silencioso. As capturas confirmaram movimento 1,5 e 5,5 s após detectar a imagem. A prova não abrange som audível, HDR, estabilidade por 30 s ou saída física em 4K. O atraso de cerca de quatro segundos da segunda origem foi programado. Nesta série a recuperação automática estava ligada.

| Prioridade | Mediana R | Mediana I | Até 2 s em R | Até 2 s em I | Mediana de I menos R no par | Antes, depois, sobreposição |
|---|---:|---:|---:|---:|---:|---:|
| E, primeira oferta | 5.371 ms | 1.927 ms | 0/8 | 5/8 | −3.362 ms | 8, 0, 0 |
| L, segunda oferta | 5.336 ms | 5.463 ms | 0/8 | 0/8 | +100 ms | 2, 4, 2 |

Cada [par](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/tizen-pares-contrastes.csv) compara o ponto médio das janelas visuais. Para contar como êxito em 2 s, **o fim** da janela cabe em 2 s. Nenhuma janela cruzou o limite neste lote. O [resumo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/tizen-pares-resumo.csv) permite variar os extremos. A mediana em E ficou entre −3.569 e −3.213 ms. Em L ficou entre −30 e +231 ms. São limites dos relógios e capturas, sem estimativa estatística da população. A diferença entre medianas das versões e a mediana dos pares respondem a perguntas diferentes.

**O que ficou mais rápido.** Em E, I decidiu com uma única oferta nas oito tentativas. R esperou as duas. A mediana do pedido até decidir caiu de 4.022 para 6 ms. A escolha efetiva passou de 4.059 para cerca de 45 ms. Mantivemos IE05, que levou 1.849 ms para decidir. A imagem antecipou tanto quando R abriu primeiro quanto na ordem inversa. Em L, o segundo provedor tinha prioridade e os dois lados precisaram esperar. A mediana da decisão ficou em 4.017 ms em R e 4.033 ms em I. Antecipar a fonte errada quebraria a preferência.

**Onde ainda se perde tempo.** As [etapas em relógios alinhados](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/tizen-pares-etapas.csv) colocam o ganho antes da chamada de `PrepareAsync`. Em E, a mediana pareada da chamada até a imagem piorou 246 ms. Em L, do retorno do preparo à imagem, piorou 224 ms. A decomposição abaixo usa médias sobre os mesmos oito pares por linha para permitir a soma. As medianas não devem ser somadas. Uma troca de sincronização de 2.078 ms em RL02 invalidou um marco inicial. O detalhamento que exige esse marco usa sete pares. A imagem e as etapas abaixo preservam os oito.

| Cenário | Do OK à chamada do preparo | Tempo dentro do preparo | Do retorno à imagem | Total médio I menos R |
|---|---:|---:|---:|---:|
| E | −3.584 ms | +107 ms | +185 ms | −3.292 ms |
| L | +52 ms | −86 ms | +176 ms | +141 ms |

### Configuração padrão e uma única fonte

As mesmas revisões R e I receberam [mais 32 cliques](play-21-aparelhos/tizen-padrao/README.md). O emulador exibiu movimento em 31 e recebeu o mesmo vídeo AVC 3840 × 2160 a 24 fps, com AAC estéreo silencioso. A saída do emulador era 1920 × 1080. A mediana de tempo inclui somente pares completos. A contagem até 2 s inclui todas as tentativas de cada lado e exige que a captura termine dentro do prazo.

| Situação | Imagem em R e I | Até 2 s em R e I | Diferença pareada de I menos R | I antes, depois ou sobreposta |
|---|---|---|---|---|
| D · dois provedores, recuperação desligada de fábrica | 8/8 e 7/8 | 5/8 e 0/8 | +679 ms, faixa de captura de +570 a +789 ms | 2, 5 e 0 |
| S · um provedor, recuperação ativa | 8/8 e 8/8 | 0/8 e 2/8 | −341 ms, faixa de captura de −450 a −231 ms | 4, 3 e 1 |

Em D, todos os 15 pedidos de Play usaram a primeira origem. A segunda foi publicada de 2,934 a 4,058 s após a escolha. A mediana pareada do pedido até a escolha subiu 61 ms e a do preparo subiu 276 ms. O resultado por ordem variou de −437 ms com R primeiro a +1.388 ms com I primeiro. Sem o primeiro bloco, a diferença geral seria +1.007 ms. A diferença merece investigação mesmo com a recuperação desligada, mas estes dados não isolam uma causa fixa.

Em `ID04`, um OK de 85,539 ms no injetor abriu Fontes. As 563 capturas em cerca de 48 s não mostraram vídeo. Não houve registro de pedido de Play. Essa falha conta no denominador e não recebe duração fictícia. Faltam marcas na entrada do aplicativo para determinar se o erro foi no gesto.

Em S, o preparo caiu 445 ms na comparação pareada, mas subiu 12 ms se retirado o primeiro bloco. O tempo de clique até a imagem também mudou de sinal, com −976 ms ao iniciar por R, +136 ms ao iniciar por I e +84 ms no conjunto sem o primeiro bloco. A mediana das diferenças pode ter sinal diferente da subtração das medianas. O recorte principal mantém todos os blocos. Os relógios do PC e do aplicativo não foram alinhados nesta série. As durações internas não permitem estimar o trecho entre o fim do preparo e a imagem.

### Botão Assistir com a correção aplicada

Em [outros 12 gestos](play-21-aparelhos/tizen-integracao/gesto-aplicado/README.md), a versão I decidiu o que abrir. Foram 11 acertos, com três toques curtos corrigidos e um toque longo que virou Play. A comparação da duração anterior no mesmo evento é uma simulação, sem executar R outra vez. Nas duas [preparações incompletas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/gesto-aplicado/preparacao.csv) o ensaio parou antes de enviar o comando. As duas posições foram retomadas. Esses controles não entram no tempo até a imagem.

Em V10EH, o injetor manteve OK por 1.102,771 ms. A primeira medida do Tizen já indicava 535 ms. Os dois [eventos de entrada](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integracao/gesto-aplicado/v10-recepcao.csv) chegaram ao C# separados por 452,865 ms. A fila do app guardou 453 ms. O primeiro evento demorou de 649 a 665 ms a chegar ao aplicativo. A pausa artificial depois de pressionar teria feito a regra anterior marcar 1.025 ms e abrir Fontes. A origem exata do atraso antes da fila continua em aberto. A medida sustenta manter o limite de 700 ms e testar o controle da TV física antes de distribuir.

### Rodadas históricas de imagem

A [primeira bateria](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-uma-fonte-trials.csv) teve 40 cliques, incluindo dois pilotos, seis tentativas pela ponte com o PC e 32 com servidor dentro do emulador. A usou `f3a8bddb5` e B usou `9ee47b967`. Todas as 32 internas mostraram vídeo e movimento. Houve três falhas de imagem no conjunto de 40, uma em piloto e duas na ponte 4K. Os pares internos com uma fonte não sustentaram redução consistente nas duas resoluções.

A [segunda bateria](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-trials.csv) usou A `f3a8bddb5` e X `2a9862df6`, com 48 cliques principais e quatro pilotos. Nos 48 principais, houve uma tecla, uma inicialização, a fonte esperada, imagem e movimento. A largura mediana da janela visual foi 151 ms. Os números de tempo usam o centro dessa janela.

| Cenário | Pares | A | X | X menos A por par | A antes / X antes / sobreposição |
|---|---:|---:|---:|---:|---:|
| Prioridade pronta, recuperação ativa, 4K | 8 | 5,635 s | 2,138 s | −3,436 s | 0 / 8 / 0 |
| Prioridade tardia, recuperação ativa, 4K | 4 | 5,263 s | 5,765 s | +0,439 s | 3 / 1 / 0 |
| Perfil padrão, recuperação desligada, 4K | 4 | 2,328 s | 1,638 s | −0,688 s | 1 / 2 / 1 |
| Uma fonte 4K | 4 | 2,327 s | 1,703 s | −0,812 s | 1 / 3 / 0 |
| Uma fonte 1080p | 4 | 2,076 s | 2,077 s | −0,061 s | 1 / 1 / 2 |

No primeiro cenário, o tempo mediano da chamada interna de Play até a decisão caiu de 4.028 para 7 ms. Em A, nenhuma das oito janelas de imagem terminou até 2 s. Em X, três das oito terminaram nesse prazo. O ganho visual de 62,1% depende do atraso artificial de quatro segundos na oferta secundária. Com prioridade tardia, o app aguardou a alternativa pedida nos quatro pares. No padrão, as duas versões podiam escolher cedo. A mediana da diferença pareada era de apenas −2 ms nos três primeiros pares. O resultado final depende muito do quarto.

A [decomposição dos intervalos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/tizen-tpk/README.md) localizou o atraso da preferência tardia. Do Play interno à decisão, X economizou 14 ms em média. Antes desse Play, perdeu 345 ms, com forte influência de uma demora na própria entrega da tecla no emulador. Do retorno de `PrepareAsync` até a imagem, perdeu outros 220 ms em média. A diferença neste último trecho aparece nos quatro pares mesmo com a incerteza da captura. Quando a preferência já estava pronta, a diferença média no mesmo trecho era 14 ms. Não há evidência de que escolher uma fonte inferior antecipadamente resolva o atraso.

O servidor local recusou 60 pedidos de rotas desconhecidas em 18 partidas, todos antes da tecla. Foram preservados na [auditoria](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-audit.csv). Nenhum desses pedidos ocorreu após o clique. Em dois pares de prioridade pronta sem os avisos, X chegou antes nos dois. Dois arranques sem OK ficaram fora da contagem. Os [recortes de sensibilidade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-sensitivity.csv) e a [comparação pareada](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-paired.csv) permitem conferir essa leitura. A [documentação da Samsung](https://developer.samsung.com/smarttv/develop/tizen-net-tv/guides/multimedia.html) orienta o uso das APIs nativas. A saída real, o áudio e o HDR de uma TV continuam sem aferição.

### O relógio do TPK em uma segunda comparação

O [controle P/T](play-21-aparelhos/tizen-gatilho.md) isolou a revisão `da3ca5717` contra sua base `5f2f77d53`. Dos 32 cliques principais, 30 exibiram o padrão móvel com a fonte e o formato esperados. Dos 15 inícios de P, sete abriram a camada no mesmo milissegundo em que o prazo foi armado. A conta de 32 bits indicou 4.294.967.295 ms transcorridos. Em T, não houve disparo prematuro em 15 inícios, inclusive nos oito com relógio par.

Nas seis duplas completas com prioridade pronta, a diferença pareada de OK até a imagem foi +167,4 ms em T. Com a prioridade tardia foram oito duplas e −148,8 ms. Neste segundo grupo, a mediana mudou de −542,7 ms com P primeiro para +343,35 ms com T primeiro. Três dos quatro disparos prematuros ocorreram com P primeiro. O efeito confirmado é cumprir a regra de exibição. A amostra não sustenta uma promessa de ganho visual.

**Duas aberturas manuais inesperadas contam como falhas.** O laboratório programou dois comandos de 86 ms. Em `app_evento`, pressionar e soltar ficaram separados por 2.505 e 1.656 ms. A ficha aplica o limite de 700 ms em outro ponto do processamento. Um caso ocorreu em cada revisão. Os [40 registros](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gatilho.csv) separam os quatro pilotos, 32 cliques principais e quatro cliques extras. As duas medições não permitem determinar onde os eventos se separaram.

### Quando um toque curto abre Fontes

A [bateria com 56 gestos](play-21-aparelhos/tizen-gestos/README.md) acompanhou o comando do emulador, o [evento do Tizen](https://samsung.github.io/TizenFX/API8/api/Tizen.NUI.Key.html), a ponte, a fila e a decisão na ficha. Confirmamos o resultado na tela. Foram 47 acertos em 48 toques curtos e sete acertos em oito comandos longos. A revisão instrumentada foi `5e842f17b`. A correlação usa durações dentro de cada relógio.

- **G49LC.** O emulador segurou a tecla por 86,052 ms. Os eventos entraram na fila com 13 ms de diferença. A espera até a retirada foi de 5 ms para pressionar e 1.025 ms para soltar. A ficha considerou 1.033 ms e abriu Fontes. O [SDL ao inserir o evento](https://github.com/libsdl-org/SDL/blob/release-2.30.9/src/events/SDL_events.c#L1079-L1082) registra o relógio antes dessa espera. O atraso depois da inserção basta para explicar esta falha. A causa do quadro demorado continua em aberto.
- **G48EH.** O emulador segurou a tecla por 1.100,103 ms. A diferença já era de 652 ms no NUI e de 695 ms no SDL. A ficha contou 656 ms e deu Play. Trocar a marca na ficha não corrige esse erro anterior à fila.
- **G28EC.** A separação foi de 712 ms em `app_evento`, porém a ficha mediu 0 ms e deu Play corretamente. A leitura no primeiro ponto, sozinha, pode diagnosticar o gesto errado.

Ao recalcular o mesmo conjunto pelos horários da fila, os acertos passariam de 54 para 55 em 56, sem erro novo. Esta é uma simulação retrospectiva. Ela não reclassifica as duas falhas anteriores. A conferência lê os [1.008 eventos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/tizen-gestos-eventos.csv) e as [112 marcas do emulador](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/tizen-gestos-injetor.csv).

O [pacote para TV](../../tools/tpk.sh) e a [receita do emulador](../../tools/tpk/x64.sh) usam SDL 2.30.9. O [cabeçalho da versão](https://github.com/libsdl-org/SDL/blob/release-2.30.9/include/SDL_events.h#L205-L218) especifica milissegundos em 32 bits. [SDL_GetTicks](https://wiki.libsdl.org/SDL2/SDL_GetTicks) volta ao zero em cerca de 49 dias. A duração usa subtração sem sinal. O Context7 retornou a documentação atual, com exemplos do SDL 3. A conferência da unidade e do instante de registro usou a versão efetiva do SDL 2, incluindo o código obtido pelo Firecrawl.

### Controle da fila e reparo do botão Assistir

O [controle com 12 gestos](play-21-aparelhos/tizen-controle/README.md) acrescentou uma pausa de 950 ms depois de armar o botão em metade das tentativas. A ação na tela ainda seguiu a regra anterior. As decisões pela marca da fila foram calculadas em paralelo antes de observar o conjunto completo.

| Comando | Pausa | Acertos da ficha | Pela entrada na fila |
|---|---:|---:|---:|
| Curto, Play | Sem pausa | 3/3 | 3/3 |
| Curto, Play | 950 ms | 0/3 | 3/3 |
| Longo, Fontes | Sem pausa | 1/3 | 2/3 |
| Longo, Fontes | 950 ms | 3/3 | 3/3 |

A [lista de tentativas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-controle/tizen-controle.csv) trouxe quatro correções possíveis sem erro novo. D04EH chegou à fila com apenas 502 ms para um comando de 1.100,547 ms, embora o relógio do NUI indicasse 954 ms. Esse caso continuaria errado. Nos testes espontâneos, o NUI também havia encurtado um comando longo. É preciso aferir a ponte em cada versão de TV.

**Reparo em `109b50a74`.** Só o botão primário da [ficha](../../src/detail.c) no TPK usa a duração registrada na fila. O [cálculo](../../src/tpkteclas.h) aceita os três códigos físicos de OK mapeados pela ponte. Exige a mesma tecla, marcas válidas e idade total de até 5 s. Eventos repetidos, simulados pelo ponteiro, fora de ordem ou sem marca usam o cálculo anterior. O limite para abrir Fontes continua em 700 ms. A limpeza do gesto descarta os dois registros. O reparo não diminui o tempo de um quadro demorado. Ele desconta a espera dentro da fila. O teste com a correção ativa acima mostra o limite quando o gesto já chega encurtado.

## O que mudou depois das medições iniciais

A integração local partiu da revisão `3c531dbc8` da linha 2.1 e recebeu as mudanças dessa linha até `1c6b044bc` em `4dfdf63fb`. O [reparo do prazo do Android](../../src/video_android.c#L2232) já estava idêntico na candidata antes de a correção entrar na linha 2.1. A sincronização em `a902bfbee` mudou o registro de validação da equipe e a descoberta de Java no teste de retomada. Em `a902bfbee`, `src`, `android` e `tizen-tpk` eram idênticos à versão de produto `248038363`. Depois disso, a seleção de episódios mudou em [streams.c](../../src/streams.c#L5265), [streams.h](../../src/streams.h#L434) e [fontepref.c](../../src/fontepref.c#L1325). A integração inclui a decisão antecipada, a continuidade de episódio e o preparo descritos no [plano](play-instantaneo-21.md). Os aparelhos receberam revisões específicas para permitir a comparação. Nenhum resultado anterior pode ser atribuído retrospectivamente ao conjunto da integração.

| Alteração | Evidência | Limite |
|---|---|---|
| Respeitar o tamanho real do arquivo no Android, `e6163cf8a` | Na TCL, as 12 tentativas sintéticas com fim de intervalo ecoado passaram onde o leitor anterior falhou. | Não torna todo servidor 4K apto. O leitor continua recusando uma resposta inconsistente. |
| Reaproveitar o primeiro GET, `4f737ec9a` | O [leitor da ficha](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/README.md) aproveita a resposta já validada quando o usuário confirma a reprodução e a leitura ainda não começou. Com a base, 96 de 110 testes passaram. A correção passou nos 110 em três execuções. | O preparo é descartado se muda a rede, a origem ou a elegibilidade. Reserva de zero milissegundos, sozinha, não prova que o HTTP esteja nessa condição. |
| Proteger o pedido progressivo do Media3, `86a002a87` e `8bd42225d` | O [controle da ficha](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/integrado/README.md) passou em 136/136 testes e nas 90 tentativas do novo leitor. A promoção com o índice em curso passou a respeitar o último byte. | O ganho de tempo depende do instante do clique. O preparo de vídeo é uma opção local desligada por padrão. A rodada da TCL foi anterior a estes dois reparos. |
| Respeitar o capítulo pedido, `04bee0c47` | O [teste do player](../../tests/player_android_p8.c) cobre pontos explícitos em 0, 42, 120 e 432,25 segundos. | O limite de retomada automática continua valendo para o progresso comum. |
| Manter a edição, `b399f9629` | No [caso controlado](../../tests/fonteia_qualidade.c) a versão estendida recebeu 404. As duas reservas 2160p já tinham respondido. O desempate mudou da edição de cinema para a estendida. | Exige 404 ou 410, duas confirmações de vídeo já disponíveis, mesmo episódio, qualidade, áudio, origem e regras. Não abre outra conexão, não aguarda nova resposta e não troca o filme após o início. |
| Separar links longos, `a1893b379` | [A memória de falhas](../../src/fontesmortas.c) distingue caminhos e seletores diferentes após 4.095 bytes. As 8.201 identidades anteriores comparadas coincidiram. | A política de exclusão e o prazo não mudaram. Não foram coletadas URLs do teste para confirmar essa causa no aparelho. |
| Recusar a fonte indisponível antes de aplicar a preferência da série, `c3670202b` | No [teste de fila](../../tests/fontepref_fila.c), a primeira 4K falhou e a lista foi reconstruída. Com a correção, a outra 4K do grupo abriu já na primeira tentativa. Antes, a memória apontava para a fonte com falha e a fila abria a 1080p. | O teste cobre URLs diretas. Mantém a seleção manual, a preferência legítima por 1080p e a possibilidade de outro serviço para o mesmo hash. O filme da TCL não demonstra esse cenário de série. |
| Revelar o vídeo no momento esperado, `da3ca5717` | No Tizen, guardar 101 quando o relógio marcava 100 fazia a diferença sem sinal parecer maior que três segundos. O [teste do desenho](../../tests/tpk_furo.c) passou de 34/46 para 46/46. | A regra continua sendo 0,25 s de posição ou três segundos após o início. O teste de relógio não comprova redução do tempo visual. |
| Manter a tela coberta durante a retomada no TPK, `40d8d2380` | Em cada variante, `NV_TPK` e `NV_TPK40`, o [desenho](../../tests/tpk_furo.c) passou de 50/54 para 54/54 e a [retomada](../../tests/tpk-fundo.c) de 83/92 para 92/92. O ponto salvo já podia aparecer na barra antes de o player iniciar. | A espera só vale para a abertura com ponto explícito. O primeiro evento de reprodução preserva a pausa imediata e libera o critério normal de posição. O evento antigo não transporta a geração. O host ainda precisa filtrar avisos atrasados. O ensaio não comprova pixels no painel. |
| Aguardar o quadro no Android, `ec635514e` | O [teste JNI](../../tests/video_android_retomada.c) passou de 22/30 para 30/30 com o relógio controlado no MacBook. Confirmou também os caminhos de pausa, nova abertura e segundo carregamento. | O quadro real continua liberando a imagem assim que o player está pronto. O limite de três segundos para fontes sem imagem não foi encurtado. |
| Preservar a legenda na retomada do Tizen, `dec19da27` | A mesma aritmética podia liberar a legenda antes de o host informar o ponto em que caiu. O [teste da posição](../../tests/tpk-preso.c) passou de 18/30 para 30/30 com o relógio controlado. | A leitura válida continua liberando a legenda imediatamente. Uma consulta iniciada antes da busca não serve. O limite de 1,5 s não mudou. |

### O cartão de Continuar e o botão Retomar

A integração `4dfdf63fb` incorpora o [ajuste local do cartão](https://github.com/iqui27/nuvio-native-legacy/issues/1307) de `1c6b044bc`. A preferência de retomar sem perguntar fica desligada na configuração de origem. O cartão de Continuar captura essa decisão quando a pessoa aperta OK. O vínculo com o episódio, perfil e ciclo da ficha impede que outra abertura receba a autorização. Se a pessoa já escolheu explicitamente Retomar, repetir a pergunta atrapalha. Do início, abertura passiva e um Play comum continuam com as próprias regras.

O [roteador](../../src/app.c) também usa a origem para permitir o reuso do último link. Ter um link salvo não decide de onde começar. O teste do [cartão na Home](../../tests/farol_dica_app.c) mantém o link nos dois modos e verifica separadamente o instante do OK. O [teste do Sense](../../tests/sense_tocar.c) distingue o pedido genérico da escolha explícita. A [matriz P8](../../tests/player_android_p8.c) mantém o começo do zero e a retomada no ponto salvo, com e sem confirmação da busca pelo player.

### Correções posteriores à versão K

A revisão `567e14c56` reúne as alterações abaixo. As TVs físicas e o lote de 40 cliques de U e K usaram versões anteriores. Os testes de cada correção respondem se uma falha foi eliminada. Para atribuir ganho de tempo ao conjunto, falta repetir a medição do clique à cena com o mesmo binário em cada aparelho.

| Onde | Problema e correção | Verificação |
|---|---|---|
| Ficha, `9f3cd9e20` | Um tipo de obra ainda incerto podia transformar o primeiro Play em Retomar. A ficha aguarda identificação suficiente antes de armar a retomada explícita. | Os seis controles anteriores paravam na asserção para `anime`. A [nova bateria](play-21-aparelhos/retomar-cartao.md) incluiu tipo vazio e `show`, com e sem sanitizadores. |
| Continuar, `567e14c56` | Uma resposta de cartão podia tomar o lugar de Reassistir, Comparar ou do episódio escolhido no mesmo quadro da interface. Abrir a confirmação impede que a lista antiga dispare o vídeo por trás dela. | Ao confirmar T1E3 com um pedido antigo de T1E5, a aplicação pediu T1E3 uma vez. Voltar não iniciou mídia. Os [26 processos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/retomar-cartao.csv) da ficha e do cartão incluem dez falhas esperadas nas versões anteriores, 16 retornos zero e nenhum alerta de ASan ou UBSan. |
| Android, `838465071` | No último byte da inicialização de áudio ou vídeo, uma nova leitura podia pedir uma posição além do fim. Quando rede, recurso e extensão estão confirmados, o leitor original confirma o fim da resposta. | [Extrator real de MP4 fragmentado](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/init-adaptativo/fim/README.md) de 38/40 para 40/40. Os dois casos de resposta parcial até o byte 413 continuaram no byte 414. |
| LG, `705a9db6e` | A TV podia receber uma segunda busca para um capítulo que já havia alcançado. Um relógio que voltou a avançar depois da recusa também podia confirmar a cena errada. As duas decisões agora são distintas. | [Dez buscas e cinco confirmações](play-21-aparelhos/lg-retomada-v2.md) passaram na simulação de uMS. Para pontos acima de 1 s até 10 s, a tolerância de confirmação é de 0,5 s. |
| Apple, `d23c3f6ab` | Uma recusa de busca podia deixar a camada no começo do filme, com o marcador de retomada ativo. O marcador exige confirmação no destino. | [Recusa simulada e reprodução real](play-21-aparelhos/apple-retomada.md) com AVPlayer fora da tela. A recusa foi induzida apenas no teste simulado. |
| Hisense VIDAA, `0e228460d` | Se o navegador recusasse a busca, poderia faltar o evento que reativa a observação de quadros. Agora o observador volta a acompanhar a cena atual quando a busca já acabou ou falhou. | A [bateria do navegador simulado](../../tests/vidaa-video-contract.cjs) passou de 40/42 a 42/42 na IBM. Firmware, painel e áudio da TV ficam fora desse controle. |

### Conservar a cena e a espera da reprodução atual

A revisão `8f88ff8ea` fecha os arquivos de produto analisados aqui. Só mudaram quatro arquivos de produto depois de `567e14c56`, os das linhas abaixo. Os ensaios separam a confirmação de imagem da informação de posição. Nenhum deles recalcula o tempo medido nas TVs com binários anteriores.

| Onde | O que mudou | Evidência e limite |
|---|---|---|
| Capítulos, `880697ec8` | O nome da cena agora pertence a quem o recebe. Devolver o endereço de um vetor local tornava o título inválido. O corte em 60 bytes podia quebrar uma letra acentuada. | [Quatro verificações](play-21-aparelhos/webos-capitulo.md) com GCC e Clang, com e sem sanitizadores, falharam na base e passaram após o reparo. |
| Desktop, `fcc3c800b` e `35f6e4260` | Durante uma busca pausada, o relógio do mpv podia indicar a nova posição enquanto os pixels continuavam na cena anterior. O player pode recompor a cena uma vez após concluir a busca. Só dá crédito à retomada com quadro realmente apresentado pelo mpv. | Na [composição com libmpv](play-21-aparelhos/mpv-pausa/mpv-linux.md), a cena mudou de vermelho para branco nas cinco sequências. As três falhas induzidas preservaram os pixels anteriores até o novo quadro. As [16 verificações da idade da textura](play-21-aparelhos/mpv-pausa/mpv-idade-linux.md) passaram, contra seis antes. |
| Samsung TPK, `88662c315` | A busca era esquecida ao reabrir o MKV para tratar legendas quando os dois eventos caíam no mesmo milissegundo par. A validade agora é independente do instante. O destino de 7min39s foi preservado. | [De 19 falhas em 54 casos para zero](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/tizen-tpk/mkvfix/README.md). A prova refeita com as legendas disponíveis antes da busca usa três perfis de host simulados. O MP4 de U e K não passa por essa reabertura. |
| LG, `8f88ff8ea` | Uma busca no HLS experimental podia simular uma espera enorme e provocar troca de fonte. A janela de espera também podia ser herdada pela próxima reprodução. Abertura, encerramento e validade têm estados separados. | [De 63 falhas em 237 verificações para zero](play-21-aparelhos/lg-espera-seek-v2.md), também com sanitizadores. Em seis trocas de título a nova sessão herdou a janela em todos os casos da base e em nenhum da candidata. O ensaio não demonstra que a C9 usou essa configuração. |

O ensaio visual do mpv inclui atrasos deliberados de 80, 300 e 500 ms. Um diagnóstico antigo que exigia o sinal `PRESENT` em toda pausa falhou mesmo vendo a cor correta. Mantivemos a leitura de pixels separada do marcador. Na repetição unificada, o branco apareceu aos 517 e 519 ms no caso de 500 ms sem crédito antecipado. A recomposição eventual usa uma textura temporária de aproximadamente 7,9 MiB em 1080p ou 31,6 MiB em 4K, além da sobrecarga do driver. Falta medir essa pressão em gráficos integrados.

No [MacBook ARM64](play-21-aparelhos/mpv-macos/mpv-macos.md), a revisão final passou pelos testes comum, de cor, de falha induzida e de retenção. Com 500 ms de atraso programado, a imagem correta apareceu aos 530 ms. A retomada foi confirmada depois da pausa. Os [32 arquivos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/mpv-macos/SHA256SUMS) correspondem aos do código validado. A prova usa janela oculta e áudio desativado.

Na [compilação ARMv7 do webOS](play-21-aparelhos/webos-8f88/RELATORIO.md), o aviso do nome de capítulo desapareceu. Os modos com e sem HLS experimental resolveram as 31 chamadas ou desvios para o relógio de espera. Nenhum símbolo atômico novo ficou sem resolução. A ligação de quatro módulos é parcial e não comprova desempenho no painel.

### Reproduzir o episódio certo em um toque

O servidor pode oferecer a temporada inteira com um único identificador de grupo. A série de [276 casos de Próximo e Continuar](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/proximo-episodio/README.md) mudou a ordem dos arquivos, retirou episódios e variou as preferências de fonte. São 240 testes de Próximo e 36 de retomada, troca de perfil ou fim da série. A mesma mídia declarada como HEVC 2160p aparece nos três episódios. O serviço de teste aceitaria até o arquivo incorreto. O teste identifica o arquivo entregue ao player antes da decodificação.

| Código | Episódio 2 | Episódio 1 ou 3 | Lista | Sem ação |
|---|---:|---:|---:|---:|
| Base `aa40147a8` | 64 | 132 | 76 | 4 |
| Integração `248038363` | 120 | 0 | 144 | 12 |
| Correção `909d5dbda` | 144 | 0 | 120 | 12 |
| Seleção com menos trabalho `f919974d9` | 144 | 0 | 120 | 12 |

Na base, 72 pedidos do segundo episódio entregaram o primeiro. Outros 60 entregaram o terceiro. Oito ações continuaram depois de trocar de perfil ou invalidar a sessão. A integração já impedia as 132 entregas incorretas e as oito ações antigas. Ainda sugeria o grupo do episódio vizinho em 80 casos. A correção em `909d5dbda` aplicou a verificação de episódio antes de desempatar o grupo. Quando havia uma escolha manual e o grupo já estava definido, **24 pedidos de Próximo deixaram de abrir a lista e chegaram ao episódio 2 em uma tentativa**. Os outros 252 desfechos de vídeo ou lista não mudaram.

A lista continua disponível quando a pessoa quer escolher, quando a prioridade segue a ordem do add-on ou quando falta o episódio. O veto só vale diante de contradição explícita no nome real do arquivo. O [controle de identidade](../../tests/fontepref_auto.c#L59) preservou os episódios duplos, títulos de pacotes, nomes incertos e filmes. Esse resultado não permite deduzir qual episódio está em um arquivo sem identificação.

O [teste de custo](../../tests/play_grupo_custo.c) usou arquivos em um grupo de 4 a 128 opções. Em `53c159803`, o app deixou de pontuar toda a lista para cada correspondência exata se a comparação não pudesse vetá-la. Com a prioridade de MP4 da LG, ainda era preciso comparar cada MKV. Em `f919974d9`, uma mesma busca passou a calcular a referência uma única vez. A busca seguinte começa sem resultado anterior.

As [288 leituras do teste](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/grupo/consultas.csv) preservaram o índice nos 96 trios de versões. Com 128 opções no mesmo grupo e sem o veto da LG, as consultas à versão das regras caíram de 16.512 para 128. Na lista mista da LG, o último MP4 venceu nas três versões, com 16.512, 16.384 e 256 consultas. Contamos consultas internas, inclusive acertos no cache de regras. Uma única pontuação da lista ainda pode comparar vários MP4 entre si. Isso não mede tempo de imagem nem demonstra custo total linear.

Na [série independente de CPU](../../tools/play-lab/grupo/README.md), 576 escolhas sem o contador conservaram os índices nos 192 trios. Com a regra de MP4 e a lista mista de 128 opções, a mediana do tempo de CPU de uma chamada passou de 21,815 para 3,307 ms. Se só o último MKV era de E2, ficou em 3,194 e 3,192 ms. Os tempos representam processamento em Linux ARM64 com otimização `-O2`.

Na [ordenação de MP4 da LG](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/grupo/ordem-lg/README.md), uma segunda técnica manteve a pontuação e a contagem de alterações em 2.249 comparações. Com 511 MP4 e um MKV, o tempo da função caiu de 93,556 para 0,351 ms. Com 64 arquivos variados caiu de 0,049 para 0,028 ms. A técnica requer pelo menos quatro vezes a memória temporária por item nessa arquitetura. Fica em bancada até conhecermos a frequência das listas concentradas.

O ajuste em `b4f5a3d97` também invalida a referência quando a disponibilidade das opções muda sem trocar de lista. Antes, o MP4 excluído ainda podia vetar o MKV na mesma seleção. O [teste de preferência](../../tests/fontepref_auto.c) reproduziu a falha anterior nos dois alvos da VM. Com o ajuste, passaram as 51 verificações em cada um, inclusive o controle que troca a posição de E2 entre listas. As 32 escolhas em grupos estáveis permaneceram iguais.

Os [dados da matriz](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/proximo-episodio/casos.csv) e o [resumo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/proximo-episodio/resumo.csv) mantêm as diferenças entre a sugestão de grupo, a verificação e a abertura. Em `f919974d9` os 276 resultados conferiram com e sem a regra de MP4 da LG no host Linux. Essa comparação mantém os três arquivos em MKV. A regra para uma lista mista tem seu próprio controle. Os casos são deliberadamente adversos e não estimam a incidência no catálogo.

### Quando o grupo da série baixa de 4K para 1080p

**O identificador de grupo pode sobreviver à troca de resolução.** O episódio 1 tocou em 2160p no grupo G. Para o episódio 2, o mesmo complemento ofereceu uma versão de 1080p nesse grupo e outra de 2160p no grupo H. As duas versões de E2 tinham áudio PT-BR, EAC-3 5.1, vídeo HEVC SDR, origem WEB-DL e o mesmo contêiner. A [matriz de resolução](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/proximo-episodio/resolucao/README.md) registra o arquivo entregue ao player. Cada combinação muda a ordem das respostas, a memória ou a recuperação.

| Arquivos na lista, com a mesma instalação confirmada | Base `aa40147a8` | `248038363` | `b4f5a3d97` | `f5375ecad` |
|---|---|---|---|---|
| E1 e as duas opções de E2, automático, 24 casos | E1 | E2 em 4K | E2 em 1080p | E2 em 4K |
| Só as duas opções de E2, automático, 8 casos | E2 em 1080p | E2 em 1080p | E2 em 1080p | E2 em 4K |

Em `248038363`, a verificação rejeitava o vizinho E1. A fila completa então escolhia o 4K nos primeiros 24 casos. Com E1 descartado mais cedo, o grupo incluía só a opção de 1080p. A preferência pela opção de G podia ocultar a alternativa equivalente. O primeiro reparo em `faf9b5f72` aceitou duas identidades vazias como se fossem iguais. Exigir a [identidade da instalação](../../src/addons.c#L3414) e a [chave da origem](../../src/addons.c#L313) impediu essas 32 trocas sem comprovação.

Em `875ebc599` a [memória do que tocou](../../src/fontepref.c) guarda na RAM as características da origem 4K. O [seletor](../../src/streams.c) só considera a líder já elegível, no contexto do episódio certo. Compara a identidade, o tipo de acesso, a obra, o corte, o formato, as marcas de áudio e as legendas declaradas. **Nos 32 casos equivalentes, o app abriu E2 em 4K com uma única consulta por entrega.** Com origem em 1080p, modo manual ou dados de instalação ausentes, preservou G quando disponível. Não altera a prioridade pela ordem do complemento. Não amplia o critério para Dolby Vision, P2P ou origens sem dados suficientes. Por isso, nesses casos o app ainda pode manter o 1080p.

A [tabela de 12 séries](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/proximo-episodio/resolucao/resumo.csv) resume 3.904 observações de diferentes revisões. Os 1.232 resultados de `875ebc599` foram repetidos em `f5375ecad` com saídas idênticas. São 240 rotas com identificação, 240 sem identificação e 752 controles. Os 448 casos com divergência de corte, idioma, HDR, provedor ou instalação preservaram G. Os 276 casos da matriz anterior continuaram iguais. No [teste de preferência](../../tests/fontepref_auto.c) ampliado em `8cfdecc69`, passaram 65 de 65 verificações com a regra de MP4 da LG e 65 de 65 sem ela na VM, com ASan e UBSan.

**O preparo do próximo episódio também afetava a tela em uso.** Ao confirmar o cache de uma cópia privada, o código invalidava a varredura da lista instalada. O controle de `875ebc599` mostrou a revisão mudar de 3 para 4 com a geração parada em 1. Em `f5375ecad`, resolver ou renovar a cópia atualiza só os dados dela. A mesma operação aplicada à lista em uso continua notificando a interface.

A [prova do preparo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/proximo-episodio/preparo-4k/README.md) passou nos 648 casos e na repetição com sanitizadores. Houve 614 entregas com uma consulta inicial cada, 16 cancelamentos durante a consulta, 16 bloqueios por troca de perfil e dois casos sem E2. Dezesseis renovações explícitas preservaram a geração e a revisão da lista ativa. O SDK webOS gerou os três objetos ARMv7 e aprovou a ligação parcial. Esses testes exercitam a escolha em memória. A confirmação de qualidade no painel da TV continua pendente.

### Quando a troca depende da pessoa

A [comparação do cartão de erro](play-21-aparelhos/ibm-cartao/laudo.txt) começou com um vídeo 2160p e duas alternativas em 1080p. A [série de diagnóstico](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-cartao/cartao-diagnostico.csv) separa a regra de recuperação do botão Próxima fonte. Em `aa40147a8`, a regra automática aceitava a 1080p. Em `8cfdecc69`, o veto à queda de resolução também escondeu o quarto botão. Em `22b150cc8`, a [ação explícita](../../src/streams.c#L11991) consulta a mesma lista de alternativas do Farol, descarta as já tentadas e não inicia novas sondas. O botão reapareceu. A troca automática continuou recusando a queda.

O [teste do cartão](../../tests/farol_cartao.c) agora confere o texto da regra e o texto efetivamente exibido no player. No Android simulado, verifica também qual rótulo chegou ao desenho depois da medição dos dois pesos de fonte. O [roteiro](../../tests/farol_cartao.sh) usa substitutos para serviços fora do escopo. GCC e Clang com ASan e UBSan passaram nos dois alvos em `22b150cc8` e `4dfdf63fb`. A [bateria](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-cartao/bateria.csv) repetiu em K os [276 casos do Próximo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-cartao/proximo-4df.csv) mais o controle. Cada entrega coincidiu com a revisão que já havia corrigido a identificação do episódio. Essa verificação não mede a resposta ao controle na TV.

### Manter o som e a legenda quando a lista muda

Um título pode trazer duas trilhas em português, AC-3 e estéreo. Uma tem o diálogo e outra tem os comentários do diretor. Ao inverter as trilhas, preservar cegamente o número levava ao som errado mesmo dentro do mesmo grupo de episódios. O mesmo problema apareceu em filmes com legenda completa e uma segunda legenda limitada às falas em outro idioma.

- **Áudio selecionado pela pessoa.** Em `6783237cc`, a [regra do número da faixa](../../src/audioescolha.c) passou a reconhecer uma inversão quando o número recebeu outro rótulo. O destino tem de ser único, reproduzível, com o nome completo, a mesma etiqueta de idioma, codec equivalente e igual número de canais. Sem esses sinais, vale a regra anterior. A prova inclui a escolha deliberada do comentário.
- **Áudio escolhido pelo app.** Em `ed92eb1ae`, a primeira faixa com comentário identificado no nome perde o empate para uma alternativa sem essa marca. O desempate ocorre depois de aplicar o idioma, a variante regional e a preferência do aparelho por formatos reproduzíveis sem conversão. A regra não altera a prioridade de uma escolha manual, a audiodescrição ou a ordem entre faixas principais. Um título sem idiomas configurados nem idioma original informado continua a cargo do player.
- **Perfil após reiniciar.** A [formatação do Android](../../src/video_android.c) incluiu idioma, codec, canais e título em um rótulo de 49 bytes. Os 47 gravados antes de `122195f46` deixavam o comentário no número antigo. A [memória do perfil](../../src/audiomemoria.c) mantém as mesmas colunas e agora comporta os 111 bytes úteis já exibidos pelo player. Um rótulo de 47 ou 111 bytes ainda pode ser um prefixo. Sozinho, ele não desloca um número válido. O [teste de persistência](../../tests/audiomemoria.c) cobre a releitura antiga, os 49 bytes e as 150 entradas no tamanho máximo.
- **Legenda escolhida pela pessoa.** Em `248038363`, o [seletor](../../src/faixas.c) confere se o número ainda representa a legenda inteira ou a parcial que a pessoa escolheu. Completa e SDH, que também descreve sons, compartilham a marca de legenda inteira. Para distingui-las, exige-se um nome inequívoco na memória e um único melhor destino respeitando a variante regional. Se o tipo chega depois no webOS ou no TPK, a decisão permanece aberta durante a leitura do cabeçalho. O limite existente de dez segundos vale para os metadados de legenda. O vídeo pode começar nesse intervalo. Uma nova intervenção manual encerra a escolha automática.

O [controle de áudio na IBM](play-21-aparelhos/ibm-audio/validacao-audio.md) separou as três correções. Com o mesmo teste nas duas versões, a seleção manual passou de 41 para 43 acertos em 43. A seleção automática passou de 56 para 62 em 62. A persistência do perfil passou de 19 para 21 em 21. Os [seis retornos de falha](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-audio/execucoes-audio.csv) são as três reproduções anteriores à correção, com e sem verificação de memória. Nenhum desses números mede o instante da primeira fala na TV.

Na [matriz de legendas](play-21-aparelhos/legenda-relatorio.md), o [teste de reordenação](../../tests/legmem_ordem.c) preservou os [resultados individuais](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/legenda-ordem.csv). A base `56682f71b` acertou 10/35 casos e a integração `248038363` acertou 35/35, incluindo prazo, seleção manual e desligamento durante a leitura. As compilações com os ramos de TPK e webOS acrescentaram dois casos por alvo para legendas ASS desenhadas no próprio vídeo. Cada uma passou de 10/37 para 37/37. Os resultados coincidiram no modo comum e com ASan e UBSan. O [teste de pré-carregamento](../../tests/legpre.sh) voltou a executar na VM com a função real de abertura. Foram ajustados a simulação do reinício e os componentes substituídos no ensaio. O teste verifica reaproveitamento do download em curso, troca de título e troca de fonte.

O [laboratório de faixas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/faixas/README.md) comparou 17 arquivos com ordem e metadados controlados. O FFmpeg identificou as trilhas por pacotes, conteúdo da legenda e tom decodificado em cada canal. Foram testados seis pontos do código, incluindo o [rótulo do MKV](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/faixas/escolhas.csv) e o [formatador em C do Android](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/faixas/escolhas_android.csv). Duas leituras dos mesmos casos não duplicam a amostra. O teste não executa toda a ponte Kotlin nem mede a saída de som da TV. Uma segunda execução reproduziu os três CSVs byte a byte. O modo estrito `--exigir` ainda reprova `auto_comentario` por diferença de canais. Os nomes de legenda cabiam no campo de 48 bytes. Nomes maiores ainda podem ser truncados.

| Controles de retomada e troca de ordem | Referência `9d62925c3` | Integração `248038363` |
|---|---:|---:|
| Áudio inicial preservado | 25/34 | 30/34 |
| Legenda inicial preservada | 24/34 | 32/34 |
| Ambos preservados | 15/34 | 28/34 |
| Ambos preservados, só casos com sinal distinguível | 15/29 | 28/29 |

As seis divergências restantes pertencem à amostra. Em três, duas faixas principais trocam de ordem sem escolha manual anterior. Em duas delas o som passa de 5.1 para estéreo, e na outra de estéreo para 5.1 depois de evitar o comentário. As outras três têm identificação incompleta. Dois áudios com a mesma descrição, idioma, codec e canais podem trocar de lugar sem aviso. Em dois MKVs, uma faixa sem marcação pode passar de completa a forçada. O resultado mede a conservação dos sinais na matriz criada para expor erros. A frequência desses casos no catálogo continua desconhecida.

**Por que o número da legenda não basta.** Repetimos a matriz de 34 casos em `4dfdf63fb` com os dois adaptadores. O resultado permaneceu em 28/34. Uma [regra em laboratório](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/faixas/oposicao/README.md) reconheceu a seleção anterior de uma legenda sem nome ao lado de uma forçada. Em `flags_memoria`, a legenda completa tinha saído do índice 0 para o 2. A regra corrigiu esse caso. A [contraprova](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/faixas/oposicao/provas/contraprovas.csv) manteve os pacotes no lugar e trocou só os marcadores. Nos dois adaptadores, a lista pareceu idêntica à anterior. A regra passou a uma legenda forçada na dupla ou SDH no trio. Não adotamos o protótipo. A bancada cobriu também [185 controles](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/faixas/oposicao/provas/matriz.csv) e repetiu os 109 testes existentes de ordem. Identificar o conteúdo exige um sinal adicional confiável.

### Manter a fonte que ainda pode abrir

A revisão `b266012ce` aproveita as proteções de despacho e os testes de `2d72d9cee` da [proposta 1572](https://github.com/iqui27/nuvio-native-legacy/pull/1572). A adaptação local muda a decisão que chega ao player. A integração foi feita numa branch separada. Ela não altera a proposta de origem.

1. **Aos 15 segundos sem resposta**, o app procura uma reserva comprovadamente compatível. O relógio considera sinais de vida do vídeo, o prazo da ponte, a seleção manual e a carga de 4K ou Dolby Vision. A prévia de troca examina até 64 fontes. A prévia inicial da ficha tem outro limite. Em uma conta Xtream de uma conexão, a sonda aguarda a parada da fonte atual.
2. **Durante a verificação**, a fonte inicial continua abrindo. Se a imagem ou os primeiros dados chegarem, o app cancela as próximas consultas. Uma operação síncrona já enviada pode terminar. A rotina de recuperação do mesmo arquivo é um caso separado, pois já interrompe o player.
3. **Se a reserva falhar**, a fila pode pular uma fonte incerta e tentar outra comprovadamente compatível dentro da mesma cota. Sem uma reserva válida, a abertura preservada mantém o relógio original. O app não declara a primeira URL morta por causa da demora nem abre o seletor por causa dessa recusa.
4. **Antes da troca**, o app confere novamente o pedido, a lista, o perfil e a compatibilidade. Após erro real ou vencimento do prazo normal, a política continua podendo usar dados incompletos nos campos permitidos. Se a origem já declara HDR ou Dolby Vision, outra cópia sem informação de faixa dinâmica fica fora da troca automática. A ausência de selo não classifica a cópia como SDR. Uma escolha explícita continua disponível.

A [comparação do seletor](play-21-aparelhos/vod-matriz.md) separa a disponibilidade da qualidade. Nas 48 entradas da [matriz original](play-21-aparelhos/vod-1571.md), a base escolheu uma alternativa em todos os casos. Em 18 houve redução de resolução ou desaparecimento da indicação de Dolby Vision. A candidata escolheu 26 alternativas sem essas perdas e não aprovou nenhuma nos outros 22 casos. **A candidata não usou o prazo curto em nenhuma das 48 entradas originais.** As indicações de qualidade estavam incompletas.

Com faixa e áudio declarados, 32 das 48 entradas adicionais receberam o prazo curto. Nesses 32 casos, houve 18 destinos e 14 recusas. Em dois dos 14 casos, uma alternativa sem informação de corte continuou elegível após erro real. Uma terceira série de 32 filas de quatro fontes separou 16 pedidos de prazo curto e 16 após erro. Nos 16 curtos, a segunda reserva tinha dados insuficientes ou incompatíveis. A terceira alternativa apta foi selecionada em todos.

O [teste de integração das duas filas](play-21-aparelhos/vod-app.md) executou 12 cenários com o relógio, a rede e o vídeo simulados. A mesma lista dos casos 85 e 87 chegou ao consumidor real do aplicativo. A origem continuou abrindo após a falha da primeira reserva. Nos dois casos, a alternativa sem indicação de corte só entrou aos 30.001 ms. Em outro par de controles, informar que a imagem apareceu durante a sonda evitou a segunda consulta. Sem o sinal de imagem, o app fez a segunda consulta e entregou a reserva equivalente. Os 12 casos e três controles de orçamento passaram em modo normal e com sanitizadores.

A [extensão HLS](play-21-aparelhos/hls-relatorio.md) reproduziu uma consulta a mais. Com política de add-ons, a imagem original chegou durante a resolução do endereço da reserva, mas o worker ainda consultou a playlist. A revisão `8607a675d` revalida o cancelamento antes dessa leitura. Nos [quatro casos novos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/hls-casos.csv), a playlist só foi lida se a reserva ainda era necessária. Foram 16 de 16 casos de integração e três de três de orçamento em cada modo, normal e ASan/UBSan. O prazo evitado era de até oito segundos. Não equivale a uma economia observada de oito segundos. A correção não interrompe uma transferência que já começou.

A falha sintética atingia a primeira sonda executada. Se o app muda a ordem, pode mudar qual fonte recebe a falha. Os resultados medem a política de escolha. Não estimam quantos cliques reais falhariam e não demonstram igualdade de bitrate, canais de áudio ou qualidade percebida.

### Abertura e reutilização de conexão

O [ensaio de transporte](play-transporte-21.md) validou 2.160 GETs com identificação de conexão, faixa exata e bytes conferidos na VM. Em HTTP/1.1, 2 e 3, reutilizar a conexão antecipou o primeiro byte em 720 dos 720 pares principais e a entrega completa em 703. Por condição, as medianas de economia até o primeiro byte foram de 4,22 a 5,01 ms. Os testes de 1 MiB nessa máquina favoreceram HTTP/2 sobre HTTP/3 nos 240 blocos comparáveis. A carga elevada da VM, o cliente e o servidor na mesma máquina e a ausência de perda imposta impedem transferir a ordem para a internet. A aplicação manteve os transportes atuais.

### Experimentos de transporte Android

No [ensaio de transporte Android](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/latencia/README.md), A e B são leitores, e não os APKs A e B da TCL. Foram 288 observações na primeira série, 136 no [ensaio J](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/latencia/janela/README.md) e 160 no [ensaio K](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/latencia/alinhamento/README.md). Todas as variantes rodaram em JVM. Os atrasos e limites de vazão foram impostos no servidor local. As 584 observações incluem controles de erro intencionais.

- **Aproveitar a resposta em curso.** Com atraso de 650 ms por resposta, os primeiros oito bytes chegaram em 983 ms na base e 327 ms com o reparo. No salto imediato para o índice, o tempo caiu de 1.642 para 991 ms. No fluxo contínuo, os 3,75 MB chegaram em 1.901 e 1.905 ms. A espera migrou para a leitura seguinte.
- **J, prolongar a leitura inicial.** Com vazões iguais, o bloco de 3,75 MB chegou até 663 ms antes. Quando a primeira conexão entregava 0,5 MiB/s e as demais 16 MiB/s, o atraso extra variou de 1.291 a 1.306 ms. J ficou fora do aplicativo.
- **K, alinhar o primeiro pedido paralelo.** Com 2 MiB/s por conexão, houve ganho próximo de 500 ms aos 3,75 MB. Aos 12,5 MiB houve perda de cerca de 435 ms. Com pausa de 750 ms na primeira resposta parcial, a perda chegou a 451 ms e o servidor registrou 29,28 MB escritos contra 13,65 MB. K ficou fora do aplicativo.
- **Extrator Matroska do Media3.** Em [120 medições](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/README.md) com o mesmo primeiro quadro-chave comprimido, o salto só aconteceu após 238 leituras e 760 bytes. Com 650 ms por GET e o clique durante a abertura, B reduziu a primeira espera de 985 para 327 ms. A primeira amostra veio em 2.305 e 2.301 ms. Ambos exigiram quatro GETs. Começando do zero, sem a abertura antecipada, bastaram três GETs e cerca de 1.982 ms. O extrator confirmou a diferença entre o [primeiro pedido e a amostra útil](play-android-imagem-21.md#o-custo-de-reabrir-no-byte-quatro).

O primeiro experimento com [prefixo de até 4 KiB](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/prefixo/README.md) agrupou a leitura inicial. Com 650 ms por resposta, os tempos foram 2.305 e 1.646 ms. O adaptador dessa rodada não configurava o pedido como o Android. Nos [48 controles do pedido real](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/pedido-real/README.md), a presença de `Icy-MetaData` e dos dois sinalizadores do Media3 fez A, B e M reabrirem a posição zero. A comparação original só demonstra o custo de uma reabertura. As seis tentativas de adoção durante o carregamento do índice com fim de faixa inválido falharam, duas por versão.

Na [primeira integração](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/integrado/README.md), reconhecer o pedido real reduziu o tempo de 2.302 para 1.660 ms no clique durante o GET, com 650 ms por resposta. A revisão seguinte também resolveu a adoção durante a busca do índice. Uma contraprova com corpo lento mostrou o risco de adotar a conexão nesse instante. Se os cabeçalhos chegassem imediatamente antes de uma pausa de 700 ms, esperar pelo primeiro byte original depois do clique aumentava o tempo de 204 para 848 ms.

O [leitor final da ficha](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/integrado/ficha.csv) traz de volta o controle de corpo lento para 210 ms contra 211 ms. Com atraso de 650 ms por pedido e o clique ainda na abertura, B e a nova revisão ficaram em 2.306 e 2.316 ms. Ao forçar o clique logo depois de ler quatro bytes, o tempo caiu de 1.977 para 1.325 ms. A janela entre essa leitura e o salto durou apenas 0,220 ms na mediana de 16 observações naturais do novo leitor. Não se conhece a frequência do gesto em uma TV. A [análise do Android](play-android-imagem-21.md#o-pedido-do-android-e-o-corpo-lento) distingue o benefício localizado do caso sem preparo.

[Sem preparo anterior ao clique](play-android-imagem-21.md#quando-o-clique-chega-sem-preparo), manter a primeira conexão durante a consulta ao índice poupou 660 ms em rede estável. Em uma resposta com pausa, a 8ª amostra atrasou 589 ms. Ao cortar a resposta, a variante falhou quatro vezes em quatro. Uma consulta à disponibilidade dos bytes também não evitou novas viagens. Essas estratégias ficaram no laboratório.

[Copiar o restante da resposta durante a busca do índice](play-android-imagem-21.md#copiar-em-paralelo-enquanto-o-índice-chega) resolveu o corte de conexão no laboratório. Em oito pares favoráveis, os ganhos foram de 212 e 667 ms nas duas redes simuladas. Na 24ª amostra, a diferença mediana ainda era de 933.888 bytes a mais escritos pela origem. A integração exigiria mudar a coordenação entre o extrator e o Media3. A variante não entrou no aplicativo.

Uma [divisão menor do primeiro bloco](play-android-imagem-21.md#quando-a-primeira-amostra-chega-e-o-áudio-ainda-precisa-de-dados) antecipou a entrega de 1 s de áudio e vídeo em todos os 16 pares com banda compartilhada. Em 2 MiB/s e 25 ms, a economia caiu de 6.519 ms no primeiro segundo para 237 ms no quinto. O leitor esperou 5.340 ms pelo complemento. A primeira amostra já tinha chegado antes do bloco. Os dados não justificam diminuir a reserva inicial.

Na [comparação de agendamento](play-android-imagem-21.md#quando-antecipar-o-primeiro-bloco-só-muda-a-hora-da-espera), a prioridade antecipou a reserva de 1,5 s nos 32 pares e atrasou a de 8 s em todos. O início teórico sem falta de áudio e vídeo ao longo desses 8 s só melhorou em 12 pares. No perfil de 2 MiB/s com 0,5 MiB/s por conexão, a espera teórica mediana subiu 7.029 ms no pareamento. Uma conexão única também falhou nesse perfil. As variantes ficaram restritas ao laboratório.

Com [blocos de 2 MiB em vez de 4 MiB](play-android-imagem-21.md#blocos-de-leitura-em-dois-perfis-de-4k), o 4K de 11,38 Mb/s formou 2,5 s de reserva 1,327 s antes na mediana de 36 trios. A primeira amostra praticamente não mudou. No 4K de 49,19 Mb/s, os blocos menores de 1 e 2 MiB atrasaram a cobertura de 5, 8 e 16 s em 24 de 24 pares. O padrão foi preservado. As 144 sessões são do leitor e do extrator na JVM.

A [leitura de janelas pequenas](play-android-imagem-21.md#quando-é-melhor-concluir-o-pedido-original) evitou um GET em 48 de 48 pares artificiais no interior do arquivo. Ao abrir os MKVs pelo Media3, os 18 pedidos tinham comprimento desconhecido. Nenhuma das propostas entrou nas seis aberturas do extrator. A modalidade de fim de arquivo também atrasou a conclusão em 37 de 64 pares elegíveis.

O [protótipo de entrega em partes](play-android-imagem-21.md#blocos-de-4-mib-entregues-em-partes) manteve blocos de 4 MiB e as mesmas quatro vagas. Entregar o prefixo já recebido adiantou a cobertura de 2,5 s em todos os 32 pares. A mediana do ganho foi de 974 ms no perfil regular e de 313 ms no de alta taxa. A primeira amostra de vídeo teve diferença mediana de apenas 3 ms no conjunto. A taxa alta ainda apresentou risco de interrupção com teto individual. A mudança ficou na JVM do laboratório.

Ao [liberar só o primeiro bloco em trechos de 256 KiB](play-android-imagem-21.md#entregar-o-primeiro-bloco-por-etapas-sem-perder-a-recuperação), repetimos os 32 pares e conferimos 640 marcos de áudio e vídeo. O arquivo de 11,38 Mb/s adiantou a reserva de 2,5 s em 986 ms. No de 49,19 Mb/s, esse ganho caiu para 0,063 ms. A CPU do leitor e de seus trabalhadores subiu em 26/32 pares. Os 86 controles diretos e os 12 controles do extrator confirmaram as respostas esperadas, inclusive em cancelamentos e recuperações. O experimento permanece fora do aplicativo.

O consumo até a amostra realmente usada e o custo mais adiante são critérios da mesma decisão. Um contador melhor aos oito bytes não autoriza liberar mais conexões ou reduzir a proteção contra interrupções.

### Distribuição de arquivos sob controle da equipe

A [comparação de arquivos MKV](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/remux/README.md) testou a posição do índice em dois arquivos físicos com o mesmo conteúdo. Com 650 ms por GET e sem abertura antecipada, colocar o índice antes do primeiro bloco de mídia reduziu as requisições de três para uma. A amostra chegou em 665 ms, contra 1.979 ms. Com o clique durante a abertura, quatro requisições se tornaram duas e o tempo caiu de 2.304 para 991 ms. Os 48 inícios e 144 saltos entregaram as mesmas amostras nos mesmos tempos de mídia.

A [comparação combinada](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/promocao-android/matroska/remux/integrado/README.md) repetiu as 48 aberturas e os 144 saltos com `2df47e742`, antes da defesa contra o corpo lento. Com 650 ms por GET, a primeira amostra com índice no fim e clique durante a abertura passou de 2.304 para 1.643 ms. Com índice frontal ficou em 991 e 996 ms, com os mesmos dois pedidos. As duas técnicas atuavam em parte sobre a mesma reabertura. Somar os ganhos superestimaria o resultado.

Para catálogos próprios, [o muxer Matroska do FFmpeg](https://ffmpeg.org/ffmpeg-formats.html#matroska) oferece `cues_to_front` em saída que permite reposicionamento. A opção `reserve_index_space` pode evitar a movimentação de dados. O [modo de cópia](https://ffmpeg.org/ffmpeg.html#Streamcopy) dispensa nova codificação. A bancada comparou todos os 1.152 pacotes AVC e 2.251 AAC, tempos e configurações. A operação acontece antes da distribuição. É preciso repetir a conferência com capítulos, legendas, anexos, HDR e múltiplos áudios antes de transformar títulos reais. O aplicativo não baixa um arquivo externo inteiro para reorganizá-lo durante o clique.

### Como antecipar o vídeo de uma apresentação própria

Na [bancada de MP4, HLS e DASH](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/segmentos/README.md) na IBM, o primeiro quadro 4K de cada posição coincidiu em 432 de 432 tentativas. O FFmpeg 8.0.1 entregou o YUV completo ao leitor. A tela da TV não participa desse relógio. As versões compartilharam os mesmos pacotes. A origem local limitou as conexões juntas a 8 MiB/s.

Com 300 ms por resposta, no HLS de 2 s, preparar os índices antes do clique antecipou o quadro do início de 3,063 para 1,564 s em seis pares. Foram cinco pedidos e 6.692 bytes prévios em 908 ms. Mesmo somando o preparo, a mediana ficou em 2,472 s. A abertura direta de DASH de 2 s passou de 1,744 para 0,845 s após o preparo, com 1,449 s na soma. O Android já dispensa a busca em zero no início comum.

Segmentos de 2 s em vez de 6 s só melhoraram o ponto distante da fronteira. Em 10,5 s foi possível buscar desde 10 s, em vez de 6 s. A economia mediana variou de 964 a 1.121 ms. No início e em 12,5 s as diferenças ficaram abaixo de 12 ms sem arredondamento. Não existe neste ensaio uma razão para encurtar todos os segmentos.

Os [24 controles de som e imagem](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/segmentos/av.csv) impediram uma recomendação prematura. Com o empacotamento padrão, os 720 quadros de cada janela coincidiram com a referência. Em DASH surgiram 4 a 15 lacunas no áudio decodificado. Retirar as listas de edição mudou o primeiro bloco PCM e a duração do primeiro quadro. Verificar essa combinação no player da plataforma antes de adaptar qualquer conteúdo. A prioridade é usar o índice certo da edição que a pessoa escolheu, com o som certo e sem esperar o preparo se o clique chegar cedo.

## Verificação da integração

No cenário dos quatro provedores do [plano inicial](play-instantaneo-21.md), a imagem decodificada tem 3.840 × 2.160, 24 fps, YUV420p e 12.441.600 bytes. Cada revisão abaixo foi medida separadamente na VM Linux ARM64 com três pares. Todos os quadros conferiram byte a byte com a referência de sua própria rodada. O começo da busca é o zero do relógio. O teste inclui a leitura HTTP e o processo FFmpeg, sem tela nem som.

| Revisão | Antecipado | Coleta completa | Economia pareada | Pares mais rápidos |
|---|---:|---:|---:|---:|
| `354509832` | 1.651 ms | 3.147 ms | 1.502 ms | 3/3 |
| `d5506299a` | 1.662 ms | 3.166 ms | 1.504 ms | 3/3 |
| `32eefdf91` | 1.659 ms | 3.179 ms | 1.539 ms | 3/3 |
| `677ddee3c` | 1.652 ms | 3.169 ms | 1.501 ms | 3/3 |
| `b266012ce` | 1.651 ms | 3.177 ms | 1.505 ms | 3/3 |

[Dados de integração](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-integracao.csv). As colunas são medianas. A diferença pareada usa o mesmo par antes da agregação. No executável `b266012ce`, a redução entre medianas foi de 48,0%. Um provedor simula HTTP 500. Outro oferece 1080p aos 400 ms. A opção 4K chega após 1,5 s. A opção tardia, 720p, demora três segundos por construção. O controle espera todas as respostas no mesmo executável. O tempo de criação do processo já integra o tempo de FFmpeg. O ensaio confirma o potencial da decisão antecipada para uma rota segura e não prevê a frequência dessa oportunidade no catálogo.

Na [matriz de prioridade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/prioridade/README.md), o código de `ab9c35b66` liberou 4.064 das 24.192 combinações. A escolha direta e a reaproveitada da ficha coincidiram com a lista completa nas 4.064 liberações, incluindo 3.512 fontes com hash e 552 URLs diretas. As demais 20.128 aguardaram. Os controles de falha ainda limitaram as tentativas por serviço e complemento. O [teste](../../tests/play_prioridade_matriz.c) usa as rotinas reais de seleção e recuperação, com respostas, classificação de regras, perfil e rede controlados. As saídas normal e com ASan e UBSan coincidiram. Cada configuração conta uma vez. O resultado valida as escolhas exercitadas, sem estimar a probabilidade de antecipação em uso real.

As execuções em `32eefdf91` e `677ddee3c` concluíram respectivamente 40 e 41 verificações com quadro, mais dez controles de integração em cada uma. Foram exercitados detalhe, navegação, links de entrada, legendas, orientação de erro, identidade, concorrência e retomada. As [44 suítes adicionais da IBM](play-21-aparelhos/ibm-contratos.md) passaram duas vezes em `d27c0d818`, incluindo libmpv real por software, retomada, áudio e legendas. Das 11 falhas iniciais de compilação ou vínculo, dez já ocorriam na base. Uma simulação precisou acompanhar a nova medição de pausa de VOD. Na mesma revisão, [outros sete roteiros](play-21-aparelhos/ibm-posplay.md) verificaram a legenda do cartão, o pedido de próximo episódio, a pausa no webOS, os alertas de duração, a retenção e o fim do episódio.

Após `dec19da27`, passaram sete verificações do TPK em C na VM, incluindo fundo, retomada, escolha de trilha, versões de firmware, legenda e vídeo após reconexão. `tpk_furo` e `tpk-preso` passaram novamente com ASan e UBSan. O [teste de revelação do vídeo](../../tests/tpk_furo.sh) usa o próprio trecho de desenho no relógio simulado. A comparação antes e depois do reparo isolado do relógio usou o mesmo teste em ambas as revisões. O [ensaio do cartão](../../tests/tpk-roi.sh) precisava simular a contagem de cena e as preferências de idioma. Após o ajuste `dbe18a7`, passou com e sem sanitizadores, com e sem zoom. Confirmou que a etapa de medição não apagou pixels e que a de desenho respeitou os quatro limites do vídeo. As duas variantes de retomada também passaram com ASan e UBSan após `40d8d2380`. O [teste de legendas gravadas](../../tests/tpk-tbqueima.c) voltou a usar a simulação de idiomas em `4490352ee`, com 31 de 31 verificações nas duas configurações de sanitização.

O [controle independente na IBM](play-21-aparelhos/ibm-validacao/validacao-ibm-tpk.md) confirmou a série `b266012ce` e as 31 suítes de escolha e recuperação de `8607a675d`, em modo normal e com ASan e UBSan. Três suítes adicionais de concorrência passaram com TSan. No [ensaio do OK na ficha](../../tests/okprimario_tpk.sh), a base acertou 16 dos 22 comandos de TPK e TPK40. A revisão `109b50a74` acertou os 22 nos dois modos. Doze verificações de gesto, foco e preparo também passaram. Essa reprodução usa eventos controlados em Linux. A confirmação no emulador é uma série distinta.

A [verificação final da IBM](play-21-aparelhos/ibm-integracao/validacao-integracao.md) usou o código de produto de `248038363`. Foram [62 execuções em cada modo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-integracao/execucoes-integracao.csv), normal e com ASan e UBSan, mais três com TSan. Todas passaram. O total inclui variações dos mesmos roteiros e serviços de plataforma simulados. Em `7c56df9cd`, corrigimos apenas a montagem dos testes da LG. As [duas falhas de vínculo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-integracao/webos-controles.csv) desapareceram ao compartilhar os oito dublês webOS e incluir os três módulos do Farol no teste do indicador de buffer. Os seis testes de vídeo da LG passaram nos dois modos, incluindo 22 controles de DTS em cada um.

A contagem não inclui a suíte antiga [detail21](../../tests/detail21.c#L159). Ela ainda exige três botões onde a ficha de TV já exibe quatro, com Avaliar antes de Mais. A expectativa falha também no fluxo anterior à correção de Próximo. O teste original foi preservado. Os controles independentes de navegação `cinemab_lista` e `cinemab_episodio` passaram. A fileira abriu T3E7, avançou para T3E8 e manteve T3E8 na volta. O [roteiro isolado de Próximo](../../tests/play_proximo_isolado.sh) também executou os nove controles originais de `app_next_manual` sem consultar avisos externos.

No MacBook, as [20 verificações do Android](play-21-aparelhos/android-armv7.txt) passaram na revisão `677ddee3c`. A bateria incluiu os dois testes de recarregamento e o da preferência de série. A montagem do pacote ARMv7 usou o SDK 35 e concluiu 47 tarefas de Gradle, cinco executadas e 42 já atualizadas. Dos 2.268 itens, só `libmain.so` mudou em relação ao pacote `7d0070f26`. Foram conferidos dois DEX, sete bibliotecas ARM e 2.133 recursos. O pacote de 111.681.274 bytes foi gerado sem configuração privada de produção, assinatura ou instalação. O registro contém os hashes para reprodução da conferência.

A [segunda compilação do Android](play-21-aparelhos/android-ficha.txt), na revisão `a03065d3d`, incorporou o aproveitamento do cabeçalho MKV. Passaram os 20 testes e 47 tarefas do Gradle. O pacote ARMv7 sem assinatura ficou com 111.683.482 bytes, 2.208 a mais que o anterior. A presença do leitor no pacote foi verificada. O ensaio não mediu tempo em uma TV.

A [compilação integrada do Android](play-21-aparelhos/android-integracao.txt) em `b266012ce` gerou o APK ARMv7 sem assinatura de 111.690.222 bytes. A diferença foi de 6.740 bytes. A causa da mudança de hash da biblioteca SDL, com o mesmo tamanho, não foi isolada. O MacBook completou as 47 tarefas do Gradle em 4 min 11 s. Dois testes de fila usavam implementações incompletas dos add-ons no Darwin. Corrigidos apenas esses dublês em `4c0bbf89c`, passaram os 24 comandos. A ponte de teclado confere no DEX e no ELF. Os seis casos de acessibilidade do campo de texto passaram nas APIs 24 e 34 com Robolectric. Este pacote não foi instalado na TCL.

A [rodada do Android com o controle HLS](play-21-aparelhos/android-gestos.txt) em `109b50a74` gerou 111.690.206 bytes em 4 min 9 s. Os dois DEX ficaram iguais aos de `b266012ce`. A SDL manteve o conteúdo das seções de código e constantes e mudou o identificador de compilação. Dos 27 roteiros, 26 passaram diretamente. A sonda do Farol também passou quando ligada ao módulo `farolacao_fonte.c`, incluído no roteiro em `56682f71b`. Os seis casos da ponte de teclado passaram.

O [Android com as correções de áudio e legenda](play-21-aparelhos/android-faixas.txt) em `248038363` gerou 111.692.530 bytes em 1 min 55 s no MacBook. Entre as 2.268 entradas, só `libmain.so` mudou em comparação com `109b50a74`. Os 11 consumidores dos cabeçalhos recompilaram. Os 31 testes previstos e o de memória passaram de primeira. O teste adicional das faixas omitidas do MKV falhou no vínculo do Darwin. Em `f41fe275b`, o [teste](../../tests/video_audio_mkv.c) recebeu o retorno padrão para a consulta opcional de bitstream. O mesmo roteiro passou depois dessa única mudança e também com ASan e UBSan. Assim, os 33 roteiros têm confirmação, além das duas variantes de legenda e dos seis casos da ponte de teclado. O APK permaneceu sem assinatura e sem instalação.

A [compilação Tizen x86-64](play-21-aparelhos/tizen-compilacao.md) confirmou os [4.120 arquivos de entrada](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-arquivos.json) da revisão `5e842f17b`. Os 632 fontes C compilaram. O host .NET encontrou os 35 símbolos nativos e os [2.137 arquivos da árvore de pacote](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-integridade.json) passaram em CRC e SHA-256. O empacotamento parou antes da assinatura. O ZIP serviu para conferir os arquivos e foi removido. Restam avisos, entre eles o fim de suporte do alvo `net6.0-tizen8.0`. Não houve instalação desta revisão, validação ARM do TPK ou medição visual do conjunto final.

Na [compilação limpa do TPK com áudio e legendas](play-21-aparelhos/tizen-faixas/README.md), o MacBook verificou [4.109 arquivos de entrada](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-faixas/source-check.json) de `248038363`. O GCC recompilou as 632 unidades C. Os [arquivos de dependências](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-faixas/headers.json) confirmaram 11 consumidores distintos de três cabeçalhos alterados. O [registro de integridade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-faixas/integrity.json) traz os 35 símbolos, 2.137 entradas e o hash do ZIP de 80.955.499 bytes. O alvo era x86-64 para emulador. Não houve assinatura ou instalação desse ZIP. Os avisos do C e do .NET constam no relatório.

A [compilação limpa ARMv7](play-21-aparelhos/android-resolucao.txt) de `f5375ecad` executou 47 tarefas no MacBook. A [incremental do cartão](play-21-aparelhos/android-cartao.txt) em `22b150cc8` recompilou os 88 objetos que dependiam da alteração. Só a biblioteca principal mudou entre as 2.268 entradas do pacote. Os 648 casos com preparo de episódio passaram no MacBook e na IBM. A [ligação parcial do SDK webOS](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/proximo-episodio/preparo-4k/README.md) ainda confirmou as seis referências ARM do cartão de erro e registrou um aviso anterior no nome de capítulo. O SDK não mede comportamento em tela.

Na revisão K (`4dfdf63fb`), o [pacote Android TV ARMv7](play-21-aparelhos/android-continuar.txt) reuniu 631 módulos nativos e 111.699.878 bytes. As 70 unidades afetadas foram recompiladas. Só `libmain.so` mudou no pacote em relação a `22b150cc8`. Onze de 12 roteiros passaram. A variante TV de `fileiras_android.sh` falhou na linha 84 em K, em `22b150cc8` e em U (`1c6b044bc`). O teste considera os dados gravados e os descarta. A simulação com persistência em memória passou nos dois alvos. O Android isolado passou com o teste original. Mantivemos o teste existente e registramos a falha.

Também em K, o [build limpo para o emulador Tizen](play-21-aparelhos/tizen-continuar/README.md) verificou 4.111 arquivos, 633 unidades C e as 35 importações usadas pelo host .NET. A [validação do ZIP de trabalho](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-continuar/integrity.json) conferiu as 2.137 entradas. As versões de produto foram construídas no MacBook, sem distribuição ou instalação nas TVs. As sondas do emulador são pacotes de laboratório separados.

Na [repetição após integrar o cartão](play-21-aparelhos/ibm-continuar/RELATORIO.md), a IBM obteve 41 confirmações no teste P8, 17 no Sense e 11 por variante TPK e TPK40 no botão principal. As cinco séries de 18 retomadas reproduziram o CSV da bancada. O SDK da LG ligou parcialmente cinco módulos ARMv7 e resolveu as chamadas do cartão, da retomada e da troca manual. Android e webOS usaram vídeo simulado nos testes de comportamento.

Duas receitas pedem atenção. `home_relogio` não compilou ao extrair uma função sem suas dependências. `farol_retomada` só fechou a ligação com descarte de seções não usadas. Nessa configuração, conferiu 79 requisições com ASan e UBSan. Os dois roteiros já eram os mesmos antes da integração do cartão.

A [repetição integral da matriz](play-21-aparelhos/ibm-integrada-68a9/validacao-68a9eaf00.md) passou nas 127 execuções, com as mesmas contagens das 127 anteriores. Foram 62 normais, 62 com ASan e UBSan e três com TSan. Dessas, 126 rodaram em `68a9eaf00`, com o mesmo produto de K. A ficha normal compartilhou a execução da própria K. As contagens não incluem as correções posteriores de gesto e observação de quadro.

Em `567e14c56`, o [APK Android ARMv7](play-21-aparelhos/android-567e.txt) foi produzido novamente no MacBook em compilação limpa. As 47 tarefas terminaram, as 631 unidades C foram ligadas e o segundo DEX contém o controle do final de inicialização. O pacote de validação sem assinatura cresceu 2.220 bytes em relação a K. Os seis roteiros adicionais passaram. O APK não foi distribuído.

Na [ligação parcial do SDK webOS](play-21-aparelhos/webos-567e/RELATORIO.md), as quatro unidades `app`, `detail`, `player` e `video` da mesma revisão resolveram dez referências entre si. Os controles de retomada e de pedido de Play também passaram com serviços simulados. A prova deixa outros 3.305 símbolos externos ao recorte e não produz o IPK. O compilador apontou a possível devolução de um nome local no menu de capítulos.

### Como repetir os cálculos

Na raiz da integração, o [roteiro de conferência](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/conferir-medicoes.sh) roda com Bash e Python 3.10 ou mais recente. Lê as séries salvas, recalcula os pares e verifica o painel local. Não precisa de SDK, rede, compilador ou aparelhos. Para ver também as tabelas intermediárias, prefixe o comando com `DETALHAR=1`.

```sh
bash tools/play-lab/conferir-medicoes.sh
```

Para atualizar o painel a partir dos CSV, execute `python3 -B docs/pesquisa/play-21-aparelhos/gerar_painel.py` e repita a conferência. Os testes fixam as contagens desta edição do relatório. Novas séries precisam manter a identificação de origem. As capturas brutas de contas e aparelhos, o histórico e as URLs de mídia não fazem parte do conjunto.

Em uma máquina de compilação com as dependências do [guia de regressão](../../tools/play-qoe/README.md), use um diretório temporário privado. A opção com quadro precisa de FFmpeg e FFprobe. A bandeira de sanitização depende do compilador e do ambiente. Os testes da JVM Android exigem o SDK e os artefatos já provisionados.

```sh
REPETICOES=3 NJOBS=3 bash tools/play-qoe/validar.sh --quadro
REPETICOES=3 bash tests/fontes_parcial.sh --quadro
bash tests/fonteia_qualidade.sh --exigir-mesmo-corte
DETALHAR=1 bash tests/troca_fonte.sh
SANITIZE=1 bash tests/troca_fonte_app.sh
SANITIZE=1 bash tests/fontefalha_playback.sh
SANITIZE=1 bash tests/farol_acao_fonte.sh
SANITIZE=1 bash tests/tpk_furo.sh
SANITIZE=1 bash tests/tpk-preso.sh
SANITIZE=1 bash tests/okprimario_tpk.sh
bash tests/audioescolha.sh
bash tests/audiomemoria.sh
SANITIZE=1 bash tests/legpre.sh
SANITIZE=1 bash tests/legmem_ordem.sh
LEGMEM_ALVO=tpk SANITIZE=1 bash tests/legmem_ordem.sh
LEGMEM_ALVO=webos SANITIZE=1 bash tests/legmem_ordem.sh
```

## Encerramento dos testes nos aparelhos

Na TCL, o APK original foi reposto e conferido byte a byte após a candidata. Mais tarde, outra versão apareceu no aparelho fora da sequência de testes. As últimas medições usaram só o laboratório isolado, que foi removido junto com o redirecionamento temporário. A versão encontrada nessa etapa foi preservada. Na LG, o pacote original foi restaurado e conferido. O emulador Tizen rodou em cópias descartáveis. Após os 32 cliques de R e J, as sete somas dos arquivos do emulador original conferiram e a porta de teste ficou livre. Na série de 40 cliques de U e K, o Windows conferiu também 252 capturas, inclusive pilotos. Os sete arquivos do emulador de origem conservaram data, tamanho e soma. O coletor foi encerrado e o clone foi removido. Nenhuma TV precisa ficar ligada por causa dessas medições.

O uso normal do Play pode ter atualizado histórico, progresso e última fonte nos títulos de teste. Uma volta na tentativa PBX01 pode ter gravado a aceitação de duração divergente para Big Buck Bunny. Não foi feita limpeza do perfil. As capturas de tela privadas ficaram fora das evidências compartilhadas.

## Decisão para a próxima liberação

1. **Proteger a apresentação.** Fixar a mesma mídia, versão, rede, ponto, HDR, áudio e legenda em cada par. Preservar falhas e quedas de qualidade no denominador. O gesto automático não pode exigir uma pergunta técnica. Uma escolha manual anterior e as permissões do perfil continuam valendo.
2. **Medir a prontidão no momento certo.** Na TCL, alternar as versões e medir separadamente preparo útil, preparo sem reserva e ausência de preparo. No 4K, usar servidor local direto, sem ponte de mídia, seguido da mesma fonte de alta taxa pela internet. Medir imagem reconhecida, segunda apresentação, som e 30 s contínuos. Verificar também a posição do primeiro áudio e da primeira legenda após retomar.
3. **Evitar o segundo carregamento.** Na LG, usar a sonda e o diagnóstico de reserva por 60 s, preservando a fonte 4K. No Tizen, medir em aparelho o intervalo entre a primeira posição do player, a camada de vídeo e a imagem. Conservar o envio do controle e o recebimento do pedido como marcos distintos. Repetir o cenário em hardware antes de declarar ganho na Samsung.
4. **Só ampliar por família após obter evidência.** Usar a [regra de lançamento por fase](play-instantaneo-21.md#5-como-decidir-se-vale-publicar). Recuar em erro de episódio, perfil, posição, legenda, perda de qualidade ou aumento de interrupções. Não aceitar uma média mais baixa obtida excluindo as partidas que falharam.
