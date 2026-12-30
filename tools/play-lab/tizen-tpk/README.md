# Tizen 10 · Como medir o tempo entre OK e imagem

**A principal economia apareceu quando a fonte prioritária já estava pronta.** Na simulação com recuperação ativa e um segundo provedor quatro segundos mais lento, a mediana caiu de 5,635 s em A para 2,138 s em X. X chegou antes nos oito pares. Quando a fonte prioritária era a que demorava, o aplicativo manteve a preferência e X chegou depois em três de quatro pares. O perfil padrão já decidia cedo nas duas versões.

As duas primeiras baterias mediram TPK nativo no emulador Windows x86_64 com saída 1920 × 1080 em 29 de dezembro de 2026. A terceira isolou o relógio que libera a camada de vídeo. Os resultados descrevem o laboratório. O tempo de uma TV Samsung física, de um controle remoto ou de uma rede pública continua desconhecido.

## Recalcular sem abrir o emulador

Na raiz do projeto, com Python 3.8 ou posterior e apenas a biblioteca padrão, execute

```sh
python3 -B tools/play-lab/tizen-tpk/conferir.py
```

O [verificador](conferir.py) lê as doze tabelas locais, não grava arquivos e retorna código diferente de zero se encontrar divergência. Ele confere a ordem dos 132 cliques, os intervalos de imagem, os formatos e os tempos por par. Conserva três tentativas sem imagem no prazo em A/B, uma delas piloto. Em A/X, verifica também a prioridade escolhida, o movimento, os avisos, os cinco recortes por cenário e o instante da decisão em relação à segunda oferta. Em P/T, recalcula o relógio sem sinal e mantém os dois cliques sem reprodução no denominador. A tolerância de 0,1 ms cobre o arredondamento das colunas. A incerteza das capturas consta nos intervalos.

| Bateria | Registros usados | Conferência |
|---|---|---|
| A/B, uma fonte | [40 cliques](../../../docs/pesquisa/play-21-aparelhos/tizen-uma-fonte-trials.csv) | [Resumo](../../../docs/pesquisa/play-21-aparelhos/tizen-uma-fonte-summary.csv) e [19 pares](../../../docs/pesquisa/play-21-aparelhos/tizen-uma-fonte-paired.csv) |
| A/X, uma ou duas fontes | [52 cliques](../../../docs/pesquisa/play-21-aparelhos/tizen-trials.csv), [auditoria](../../../docs/pesquisa/play-21-aparelhos/tizen-audit.csv) e [movimento](../../../docs/pesquisa/play-21-aparelhos/tizen-motion.csv) | [Resumo](../../../docs/pesquisa/play-21-aparelhos/tizen-summary.csv), [24 pares](../../../docs/pesquisa/play-21-aparelhos/tizen-paired.csv) e [sensibilidade](../../../docs/pesquisa/play-21-aparelhos/tizen-sensitivity.csv) |
| P/T, relógio do desenho | [40 cliques](../../../docs/pesquisa/play-21-aparelhos/tizen-gatilho.csv) | [18 pares](../../../docs/pesquisa/play-21-aparelhos/tizen-gatilho-pares.csv) e [15 recortes](../../../docs/pesquisa/play-21-aparelhos/tizen-gatilho-recortes.csv) |

Os CSV permitem repetir os cálculos. As imagens, pacotes assinados, ferramentas de acesso e adaptações temporárias do aplicativo ficaram fora do repositório. Para colher outra amostra, reproduza o protocolo abaixo em cópias instrumentadas. A conferência dos CSV existentes não reavalia pixels nem assinaturas. Para A/B, a contagem de movimento está disponível apenas no resumo agregado de cada resolução e versão.

## Preparar as versões

| Série | Controle A | Outra versão | Ambiente da camada de reprodução |
|---|---|---|---|
| A/B | `f3a8bddb5` | B `9ee47b967` | SDK .NET 8.0.134 em A e 10.0.402 em B |
| A/X | `f3a8bddb5` | X `2a9862df6` | SDK .NET 10.0.402 nos dois lados |

A usa a mesma arte da outra versão, incluindo `deploy/app/art/marcas/companion-512.png`, que faltava no controle. Os dois controles A pertencem a experimentos diferentes. As adaptações e o SDK diferem entre as séries. A diferença de SDK em A/B limita a interpretação. Em uma nova rodada de controle, iguale os SDKs e mantenha os dados em um bloco novo.

1. Use uma cópia isolada do emulador Tizen 10.0 x86_64, com 4 CPUs virtuais, 1.024 MiB e saída 1080p. Reserve um identificador de pacote exclusivo por variante e modo de transporte. Use dados sintéticos e a configuração inicial de cada pacote. Não use perfil pessoal.
2. Para cada revisão, use uma árvore descartável. O código nativo da coleta seguiu as opções de [x64.sh](../../tpk/x64.sh) em Linux x86_64 por WSL, com GCC 8.3, glibc 2.28 e `-O2 -fPIC`. A camada Tizen .NET usa o SDK Samsung 10.0.126 e o alvo `net6.0-tizen8.0`. Registre os hashes de `libnuvio.so`, `NuvioTpk.dll` e das mídias antes e depois do empacotamento. Compare o conteúdo de cada pacote com os respectivos arquivos de entrada.
3. Na cópia de [app.c](../../../src/app.c), use a visualização de interface do projeto para abrir uma única ficha de filme, sem login. Aos 1.300 ms da primeira atualização, carregue um item sintético com duração de 20 s e abra a ficha por índice. Preserve a leitura do controle, a escolha automática e o player. Confirme visualmente que o botão Assistir está em foco. O primeiro acesso às telas de boas-vindas fica fora dos pilotos e medições.
4. Registre o instante da ficha, a recepção de OK, o pedido de reprodução e as opções de fonte. Use [addons.c](../../../src/addons.c) para registrar a publicação das ofertas. Marque em [video_tpk.c](../../../src/video_tpk.c) a resolução, a taxa de quadros, os codecs, os estados e o avanço. A/X também marca a decisão, a fonte escolhida e, em [Video.cs](../../../tizen-tpk/Video.cs), as extremidades de `PrepareAsync` e `Start`, além da primeira leitura positiva de posição após `Start`. Use o mesmo código de medição nos dois pacotes. Em A/X eram 274 linhas adicionadas idênticas após normalizar os IDs.
5. A cada tentativa inicie um processo novo, sem refazer a instalação. Aguarde até 24,5 s pela ficha. Após a confirmação, espere 2,9 s, confira o foco e envie uma única tecla OK com duração de 86 ms. Na referência visual de 800 × 450, o recorte do botão vai de (46, 376) até (114, 405), com fim exclusivo. A diferença absoluta média por canal para o recorte de referência deve ser de até 15 em 255. Se a ficha estiver ausente ou outro elemento tiver foco, registre a interrupção anterior ao clique em separado. Deixe pelo menos 1,5 s entre o término do processo e a tentativa seguinte. Evite instalações e outras cargas durante o teste.

## Gerar a mídia de controle

Para cada resolução, use o padrão móvel `testsrc2` do FFmpeg a 24 fps, por 20 s. Sobreponha três retângulos opacos contíguos de largura igual a um terço do quadro. Da esquerda para a direita, use ciano, magenta e amarelo. Comece em 26% da altura e cubra 48% da altura. Deixe movimento visível no topo e na base. Mantenha o áudio de silêncio estéreo a 48 kHz.

Use MP4 com índice no início, AVC por `libx264`, perfil High, formato `yuv420p`, SDR, `veryfast`, CRF 24, GOP 24, três threads de vídeo e duas de filtros. Use AAC-LC com alvo de 128 kbit/s e idioma `eng`. O fluxo de silêncio pode ficar abaixo da taxa de áudio solicitada.

| Vídeo | Nível H.264 | Bytes | SHA-256 do arquivo do ensaio |
|---|---|---:|---|
| 1920 × 1080 | 4.1 | 6.136.288 | `a5a60cd271e000dedf2abb0509e10fb469e8289d32fa0df16eabef1b23e3dff3` |
| 3840 × 2160 | 5.1 | 21.673.414 | `a90c639d44abb28613fa604d995b23ec9d614407131dc1cc573f8d1177573f5a` |

Se outra versão do codificador produzir bytes diferentes, identifique a nova mídia e use exatamente o mesmo arquivo nos dois braços. Não misture os resultados com a referência. No transporte interno, o pacote contém os dois MP4 e um servidor HTTP local de leitura dentro do Tizen. Ele atende apenas à mídia e às ofertas do laboratório. A ponte da bateria A/B usa os mesmos arquivos servidos pelo computador do emulador. Os dois modos aceitam `HEAD`, `GET` e pedidos por intervalo de bytes. Registre o primeiro pedido de mídia iniciado no byte zero com fim acima de 60.000, separando sondagens curtas.

## Estimar a primeira imagem

Use o relógio monotônico do computador para a tecla e as capturas da saída do emulador. O zero é o instante imediatamente anterior ao despacho de OK. A abertura do aplicativo e a preparação da ficha ficam fora desse tempo. Faça uma captura negativa antes da tecla e outra a cada 125 ms a partir do OK. Mantenha o custo da captura dentro da janela.

Para reconhecer o vídeo, use os pixels RGB da captura original de 1920 × 1080. Divida a imagem em três faixas verticais de mesma largura. Em cada faixa, amostre 22%, 50% e 78% da largura local em cinco alturas normalizadas da imagem inteira, 34%, 42%, 50%, 58% e 66%. Descarte as casas decimais de cada coordenada. Para cada ponto, selecione o canal que deve ser fraco, vermelho no ciano, verde no magenta e azul no amarelo. Conte um acerto se o menor dos dois outros canais exceder o canal fraco em mais de 70 e se o maior valor RGB ultrapassar 110, na escala de 0 a 255.

O limiar é **31 acertos em 45**. Se a captura anterior ao clique já atingir esse limiar, não emita a tecla. Uma vez reconhecida a imagem, use o início da última captura negativa e o fim da primeira positiva, relativos ao OK. A estimativa da tentativa é o ponto médio. O intervalo inclui a amostragem, sem estimar a dispersão entre sessões. O primeiro pixel pode ter aparecido antes e a sobreposição da interface ainda pode estar visível.

Após a primeira detecção, confira outras duas capturas em aproximadamente +1,5 e +5,5 s. Reduza ambas para 800 × 450, calcule a diferença absoluta por canal e converta para luminância. Conte pixels com diferença de pelo menos 25 em 255 nas caixas (10, 340) a (790, 439) e (0, 0) a (40, 12), com fim exclusivo. Confirme movimento somente se a faixa móvel e o contador tiverem ao menos um pixel alterado cada. A pontuação de cor sozinha pode permanecer alta em uma imagem parada.

Use o relógio do Tizen para subtrair dois marcos internos. Os eventos enviados ao computador incluem atraso de entrega. Para as chamadas assíncronas, registre os instantes antes e depois da chamada. Ao estimar sua posição na linha temporal do computador, desconte o intervalo entre o instante registrado e o envio do evento. O avanço do relógio e a indicação de reprodução não substituem o reconhecimento visual.

## A/B · Uma fonte

O item da ficha usou `tt1254207` como chave. A mídia foi sempre o padrão sintético. No começo de `buscarPedido`, publique um único candidato local para essa chave, com a altura esperada, inglês, MP4 e disponibilidade em cache. Marque a lista pronta e deixe o fluxo normal escolher o candidato e abrir o player. No modo interno confirme que a seleção manual e a opção de usar o primeiro resultado estão desativadas.

Use os dois pilotos apenas para preparar o método. O piloto A coincidiu com uma instalação, teve amostragem de 75 ms e terminou a janela de 8,06 s sem imagem. O piloto B detectou o padrão por volta de 26,7 s. A ponte aplica janelas de 58 s em 1080p e 92 s em 4K. O modo interno aplica 32 s em 1080p e 48 s em 4K.

Cada identificador contém a versão, a altura de entrada e a repetição. A ordem observada foi a seguinte, da esquerda para a direita.

```text
A1080pilot B1080pilot
A1080r1 B1080r1 B2160r1 A2160r1 B1080r2 A1080r2
A1080r10 B1080r10 B2160r10 A2160r10 B1080r11 A1080r11 A2160r11 B2160r11
B2160r12 A2160r12 A1080r12 B1080r12 A2160r13 B2160r13 B1080r13 A1080r13
A2160r14 B2160r14 B2160r15 A2160r15 B2160r16 A2160r16 A2160r17 B2160r17
B1080r14 A1080r14 A1080r15 B1080r15 A1080r16 B1080r16 B1080r17 A1080r17
```

**Ponte, seis cliques.** Em 4K as duas versões não mostraram o padrão dentro de 92 s, apesar dos eventos do player. Em 1080p as quatro tentativas atingiram o limiar. A primeira de A perdeu a segunda verificação de movimento por conflito no monitor. Na segunda, o contador e o padrão ficaram parados. Em B houve avanço nas duas. Conserve a ausência de imagem como falha, sem atribuir o tempo limite à mediana dos sucessos.

**Interno, 32 cliques.** Separe os índices 10 a 13 dos índices 14 a 17. A tabela A/B de resumo junta esses dois grupos, por isso a divisão usa os identificadores de cada linha de `trials`. Houve imagem e movimento nas 32 tentativas. A largura dos intervalos visuais ficou entre 134,7 e 182,6 ms.

| Bloco | Entrada | Mediana A em ms | Mediana B em ms | A antes / B antes / sobreposição |
|---|---|---:|---:|---:|
| Inicial | 1080p | 3.200,5 | 3.138,6 | 1 / 1 / 2 |
| Inicial | 4K | 2.637,9 | 3.387,7 | 2 / 0 / 2 |
| Confirmação | 1080p | 4.324,7 | 3.761,0 | 1 / 3 / 0 |
| Confirmação | 4K | 3.014,4 | 2.825,1 | 2 / 1 / 1 |

Em 4K a diferença das medianas mudou de sinal. No par 16, B chegou 1.872 ms antes, influenciando a confirmação. O ensaio não sustenta um ganho geral em 4K.

## A/X · Prioridade e tempo de resposta

Use uma chave sintética própria de catálogo, `lab1254207`. Ative um ou dois provedores locais em arquivos de preferências separados por cenário. Mantenha a seleção de melhor fonte, com prazo de 5.000 ms. Preserve a consulta e o processamento de ofertas reais do aplicativo. Cada resposta contém um único arquivo de origem equivalente, nome que identifica resolução e codecs, tamanho exato e identificador próprio da fonte.

Lab1 responde imediatamente e deve publicar sua oferta antes de OK. Lab2 recebe a consulta, espera até quatro segundos após o Play interno, verifica a condição a cada 10 ms e oferece os mesmos bytes por uma rota distinta. Registre os instantes das ofertas, da decisão e do primeiro pedido de mídia. Confira a identidade do provedor efetivamente escolhido e servido. Nas 32 tentativas principais com dois provedores (E, L e D), a segunda oferta ocorreu entre 4.000 e 4.050 ms após Play. Use janelas de 32 s em 1080p e 48 s em 4K.

| Código | Entrada | Provedores em ordem de prioridade | Recuperação | Pares |
|---|---|---|---|---:|
| E | 4K | Lab1, Lab2 | Ativa | 8 |
| L | 4K | Lab2, Lab1 | Ativa | 4 |
| D | 4K | Lab1 e Lab2, sem ordem configurada | Desligada, padrão | 4 |
| S | 4K | Lab1 | Ativa | 4 |
| F | 1080p | Lab1 | Ativa | 4 |

A primeira linha a seguir contém quatro pilotos. As demais são quatro blocos de 12 cliques cada. O identificador combina versão, código do cenário e repetição.

```text
XEr0 AEr0 XLr0 ALr0
AEr1 XEr1 XLr1 ALr1 XSr1 ASr1 ADr1 XDr1 AFr1 XFr1 XEr2 AEr2
ALr2 XLr2 XEr3 AEr3 XDr2 ADr2 XFr2 AFr2 AEr4 XEr4 ASr2 XSr2
ASr3 XSr3 XEr5 AEr5 XFr3 AFr3 XDr3 ADr3 ALr3 XLr3 AEr6 XEr6
ADr4 XDr4 XLr4 ALr4 AEr7 XEr7 XSr4 ASr4 XEr8 AEr8 AFr4 XFr4
```

AFr2 teve uma abertura sem ficha em 24,5 s. ADr4 teve outra abertura interrompida após a primeira oferta. Em ambas faltaram a tecla e o evento de Play. O ensaio retomou a ordem no primeiro ponto sem clique. A pausa antes do quarto bloco durou cerca de 53 minutos. Nenhum clique concluído foi repetido para substituir um resultado.

Os 48 cliques principais tiveram imagem, alteração das duas regiões visuais, formato esperado e uma única inicialização do player. Os intervalos de detecção tiveram largura de 140,6 a 156,7 ms. Os pedidos de rotas desconhecidas permaneceram na coluna `errors`. A auditoria registrou 60 em 18 tentativas, todos antes de OK. Não houve erro de player. Um pedido prévio sem rota pode alterar as condições da preparação. Não se conhece a finalidade desses pedidos.

| Cenário | Mediana A em ms | Mediana X em ms | Mediana de X menos A por par em ms | A antes / X antes / sobreposição |
|---|---:|---:|---:|---:|
| E | 5.635,4 | 2.137,7 | −3.436,2 | 0 / 8 / 0 |
| L | 5.262,9 | 5.765,0 | +438,6 | 3 / 1 / 0 |
| D | 2.327,9 | 1.638,2 | −688,1 | 1 / 2 / 1 |
| S | 2.326,7 | 1.702,5 | −812,3 | 1 / 3 / 0 |
| F | 2.075,7 | 2.077,0 | −61,1 | 1 / 1 / 2 |

## A/X · Onde se perdeu tempo quando a prioridade era tardia

**Em L, X ficou mais lento antes do Play e depois do preparo.** Os dois aplicativos esperaram pelo mesmo provedor. No relógio interno, a segunda oferta demorou em média 8,25 ms a mais em X, mas a decisão após essa oferta foi 22,25 ms mais rápida. De Play até decidir, a diferença média foi de −14 ms. A espera adicional pela fonte não explica os +438,6 ms da mediana pareada de OK até imagem.

A tabela usa X menos A em milissegundos. Um valor positivo indica mais tempo em X. Cada coluna L representa um par, na ordem do ensaio. A última coluna soma os oito pares com a fonte prioritária pronta. Compare **por par** entre cenários, dividindo os totais pelo respectivo número de pares. A soma de cada coluna fecha no tempo de OK até imagem, sem somar medianas.

| Trecho | L1 | L2 | L3 | L4 | Soma L, 4 pares | Soma E, 8 pares |
|---|---:|---:|---:|---:|---:|---:|
| OK até recepção da tecla | +256,8 | +1.160,6 | −366,9 | +362,7 | +1.413,2 | −331,3 |
| Recepção até Play | −64,6 | +0,3 | +81,0 | −49,3 | −32,6 | +6,2 |
| Play até decisão | −49,9 | −17,4 | +31,5 | −21,5 | −57,3 | −31.345,9 |
| Decisão até escolha efetiva | +14,8 | −0,8 | −15,8 | −12,8 | −14,6 | +1.504,9 |
| Escolha até chamar `PrepareAsync` | +7,1 | −12,6 | +6,8 | +74,0 | +75,3 | +1.048,7 |
| Duração de `PrepareAsync` | −155,1 | +138,0 | −212,1 | +96,1 | −133,1 | +2.124,8 |
| Preparo concluído até chamar `Start` | +34,4 | −6,1 | +133,3 | +91,7 | +253,3 | −416,9 |
| Duração de `Start` | −37,9 | +1,0 | +32,1 | +39,9 | +35,1 | +122,9 |
| Fim de `Start` até primeira posição positiva | +130,5 | −234,7 | −194,4 | −165,4 | −464,0 | −9,7 |
| Primeira posição positiva até imagem | +115,3 | +471,8 | +256,1 | +210,4 | +1.053,6 | +416,8 |
| **OK até imagem** | **+251,4** | **+1.500,1** | **−248,4** | **+625,8** | **+2.128,9** | **−26.879,5** |

O verificador subtrai marcos consecutivos da mesma linha temporal, de `ok_down` a `ok_frame`, com o envio da tecla em zero. Em seguida, subtrai A de X no mesmo par. Os trechos internos diferem em até 1 ms por tentativa dos tempos inteiros do Tizen. A atribuição é temporal. Uma leitura positiva mais cedo encurta o trecho anterior e alonga o seguinte sem necessariamente mudar a imagem. Em `ALr2`, a imagem estimada precedeu a primeira leitura positiva em 47,1 ms, dentro da janela visual.

- **Antes do Play em L.** X demorou em média 345,15 ms a mais. Em L2, 1.160,6 dos 1.500,1 ms extras já tinham ocorrido na recepção da tecla. Tirando esse par só para testar a sensibilidade, a diferença média antes de Play cai para +73,2 ms. O tempo inclui o despacho e o agendamento do emulador.
- **Após o retorno de `PrepareAsync` em L.** O acréscimo médio foi de 219,5 ms. Os quatro pares deram +242,3, +232,0, +227,1 e +176,6 ms. Mesmo usando o início da janela de X e o fim da janela de A, os acréscimos mínimos foram +92,9, +79,7, +80,5 e +23,4 ms. Isso inclui as duas ordens e os dois pares sem avisos. O cálculo fixa os marcos internos e varia apenas a amostragem da imagem.
- **Prioridade pronta em E.** X economizou em média 3.918,2 ms entre Play e decisão. Gastou 584,8 ms extras da decisão ao fim de `PrepareAsync`. Depois do preparo, a diferença média foi de +14,1 ms. Em dois pares X chegou depois, em dois antes e em quatro as janelas se sobrepuseram. Não apareceu uma penalidade fixa de 200 ms.

### O que o código permite concluir

O bloco que revela o vídeo em [player.c](../../../src/player.c), identificado por `NV_PLR_TPK_FURO_PRAZO_MS`, é idêntico em A (linhas 12227 a 12268) e X (12419 a 12460). Ambos verificam `video_pos() >= 0.25` ou um prazo de 3.000 ms após o sinal de reprodução. Os 250 ms representam a posição do vídeo. A medição de avanço introduzida em [video_tpk.c](../../../src/video_tpk.c) usa a leitura `posLidoMs`. O caminho de exibição continua lendo `posMs`. [Video.cs](../../../tizen-tpk/Video.cs) muda como publica a posição e sincroniza os eventos de prontidão e reprodução. Essas mudanças não impõem uma nova espera fixa nesse trecho.

Há uma hipótese comum às duas revisões. O código inicializa `tocandoEm` com `SDL_GetTicks() | 1`. Se a primeira leitura for 100 e a segunda ainda for 100, o início guardado será 101. A diferença de 32 bits sem sinal será 4.294.967.295 e poderá satisfazer o prazo de imediato. Isso permitiria exibir o vídeo cedo em parte das tentativas. As tabelas não registram os dois valores do contador nem o ramo percorrido. Em `ALr2`, o evento `ok_gate` está 246,3 ms depois do fim da primeira captura positiva. A ordem desse evento isolado não prova quando a interface revelou o vídeo.

Na instrumentação A/X, `ok_gate` vinha do evento `progress` no trecho de seleção de trilhas em `escolhasPendentes` de `video_tpk.c`. O desenho do vídeo acontece em outra função. Use um evento próprio para a abertura do plano de vídeo em `player_desenhar` e mantenha separada a hora em que a composição chega ao emulador.

O [teste de relógio](../../../tests/tpk_furo.sh) compila o bloco de desenho da revisão em avaliação e o exercita em milissegundos pares, ímpares, zero e na virada do contador. Aplicado à base `5f2f77d53`, o teste passou em 34 de 46 verificações. Em `da3ca5717`, o contador guarda o instante exato e um indicador separado de início. As 46 verificações passaram em NV_TPK e NV_TPK40, inclusive com ASan e UBSan. O defeito de aritmética foi confirmado. A ligação desse defeito com a diferença visual de A/X permanece sem prova.

## Relógio do desenho em P/T

O [ensaio complementar](../../../docs/pesquisa/play-21-aparelhos/tizen-gatilho.md) comparou P (`5f2f77d53`) e T (`da3ca5717`) em duas cópias instrumentadas. No quadro que libera o vídeo, registre o instante inicial bruto e o armazenado, a leitura do relógio usada na condição, o motivo e a posição. Guarde os eventos em memória até o primeiro retorno de `SDL_GL_SwapWindow` desse quadro. Use os tempos na escala de OK para decompor o intervalo até o padrão visível. O envio do quadro e a imagem reconhecida são eventos diferentes.

Dos 32 cliques principais, dois abriram a lista de fontes por demora entre os eventos de tecla. Entre as 30 reproduções, o cálculo anterior liberou a imagem cedo sete vezes em P e o corrigido nenhuma vez em T. As duas ordens de execução deram sinais opostos para o tempo total. Os quatro pilotos e os quatro cliques extras não entram nas medianas principais. Esta comparação não substitui A/X.

## Pareamento e sensibilidade

Forme pares com a mesma resolução, transporte, cenário e índice. Só conte chegada anterior se o fim da janela de uma versão anteceder o início da outra. Janelas que se tocam ou cruzam são sobreposição. A diferença por par usa o ponto médio da candidata menos o do controle. Seus extremos vêm do mínimo da candidata menos o máximo do controle e vice-versa. Calcule a mediana das diferenças e as medianas dos dois extremos separadamente. Esses limites descrevem a amostragem visual, sem representar um intervalo de confiança estatístico. A diferença entre as medianas de duas versões pode divergir da mediana dos pares.

- **Todas as tentativas.** Em E, o tempo mediano de Play interno até a decisão foi 4.028 ms em A e 7 ms em X. Os dois braços serviram Lab1. Em L, ambos aguardaram e usaram Lab2. A diferença pareada na etapa de decisão foi −19 ms em L, embora a imagem tenha chegado mais tarde em X.
- **Sem rotas recusadas.** Retire o par inteiro se algum lado tiver o aviso. Em E sobraram dois pares, com mediana pareada de −2.436,0 ms. O recorte serve de contraste e não substitui os oito pares.
- **Três primeiros blocos.** Em E a mediana pareada foi −3.313,2 ms. Em D foi −2,2 ms, contra −688,1 ms com os quatro blocos. O último par influenciou o perfil padrão, que já decidia parcialmente em A e X.
- **Ordem AX e ordem XA.** Separe os pares pelos dois sentidos de execução. Em E, as medianas pareadas foram −3.125,7 e −3.436,2 ms. Em F, o sinal mudou conforme a ordem.

A mídia silenciosa em SDR não comprova qualidade audível, escolha de diálogo, HDR ou saída física em 4K. Fontes com os mesmos bytes testam preferência e espera, sem avaliar a disputa entre variantes de qualidade diferente. Duas verificações de movimento também não demonstram estabilidade durante um filme. O escalonamento do emulador, a preparação anterior ao clique e a captura afetam o tempo. Não faça uma média entre as baterias nem extrapole os resultados para o uso em produção.
