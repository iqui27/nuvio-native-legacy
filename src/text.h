// Texto: SDL_ttf rasteriza para textura, com cache por (fonte,tamanho,string).
// Sem cache, cada quadro rasterizaria os mesmos titulos de fileira de novo —
// rasterizacao de texto e cara e o conteudo aqui muda pouco.
#ifndef NV_TEXT_H
#define NV_TEXT_H
#include <stdlib.h>
#include <stddef.h>
#include "gfx.h"
#include "nv_tokens.h"

// Escala do tvOS. Cada estilo carrega tamanho E peso: no aparelho a diferenca
// entre um titulo e um subtitulo vem tanto do peso quanto do corpo, e usar um
// peso so achata a hierarquia inteira — foi o que deixava a tela com cara de
// "tudo do mesmo tamanho, uns maiores".
typedef enum {
  TXT_TITULO1, TXT_TITULO2, TXT_TITULO3, TXT_HEADLINE,
  TXT_BODY, TXT_CALLOUT, TXT_CAPTION, TXT_CAPTION2, TXT_MINI,
  // Os dois do player vem do app web, nao da escala do tvOS. Ficam no FIM do
  // enum de proposito: a tabela ESTILOS em text.c e indexada por esta ordem, e
  // inserir no meio desloca todos os estilos seguintes em silencio.
  TXT_PLR_TITULO, TXT_PLR_CORPO, TXT_ROW_TITULO, TXT_HERO_SEC,
  // Tela de DETALHE, medidos no app web. Nao reaproveitam nenhum estilo do
  // tvOS porque nenhum bate: a sinopse la e 26/400 e o TXT_CAPTION daqui e
  // 22/400 — quatro pixels que mudam quantas linhas cabem no bloco.
  TXT_DET_BOTAO,   // .series-primary-btn      25 / 600
  TXT_DET_META,    // .series-detail-support   25 / 400
  TXT_DET_SIN,     // .series-detail-description 26 / 400
  TXT_DET_META2,   // .detail-meta-row.secondary 23 / 400
  // Linha de meta do HERO: 21 / 500, rgb(179,179,179). Nao e o TXT_CAPTION
  // (22/400) nem o TXT_CALLOUT (28/500) — um erra o peso, o outro o corpo, e a
  // linha ficava ou apagada demais ou grossa demais contra a arte.
  TXT_HERO_META,
  // Sinopse do hero: .home-hero-description, 22/400 branco cheio. O TXT_CAPTION
  // tem o mesmo corpo mas e cinza — a cor vem de quem desenha, o estilo nao.
  TXT_HERO_SIN,
  // Canto superior do PLAYER, do bloco #playerUiRoot do web:
  //   .player-clock          26 / 600
  //   .player-ends-at        20 / 400
  //   .player-parental-label 22 / 600
  //   .player-parental-severity e .player-parental-separator 22 / 400
  TXT_PG_RELOGIO, TXT_PG_FIM, TXT_PG_ROTULO, TXT_PG_GRAV,
  TXT_PAINEL_TITULO, TXT_PAINEL_ITEM,
  TXT_CW_TITULO, TXT_CW_META, TXT_CW_BADGE,
  TXT_RANK,
  // Legenda externa: 50%..300% (#439), em passos de 10. O firmware da C9 oferece
  // apenas cinco degraus; estas fontes pertencem ao overlay do proprio app.
  TXT_LEG_50, TXT_LEG_60, TXT_LEG_70, TXT_LEG_80,
  TXT_LEG_90, TXT_LEG_100, TXT_LEG_110, TXT_LEG_120,
  TXT_LEG_130, TXT_LEG_140, TXT_LEG_150, TXT_LEG_160,
  TXT_LEG_170, TXT_LEG_180, TXT_LEG_190, TXT_LEG_200,
  TXT_LEG_210, TXT_LEG_220, TXT_LEG_230, TXT_LEG_240, TXT_LEG_250,
  TXT_LEG_260, TXT_LEG_270, TXT_LEG_280, TXT_LEG_290, TXT_LEG_300,
  // Numeral do Top 10 da home Dinamica (NV_TOP10_NUM_CORPO). No FIM, depois das
  // legendas: TXT_LEG_* e contado por aritmetica a partir de TXT_LEG_50.
  TXT_RANK_GRANDE,
  // ESCALA DAS ILHAS (Glass UI, mockup "ilha" tela 3 — o painel Social): os
  // corpos do CSS aprovado, em px de 1080p, que nenhum estilo acima tinha. O
  // painel misturava CALLOUT 28, CAPTION 22 e MINI 15 e saia "parecido" com o
  // mockup, nunca igual: o dono comparou lado a lado e viu (02/10, "o mockup
  // ta bem mais polido que a build"). No FIM, pela mesma razao do RANK_GRANDE.
  TXT_ILHA_TITULO,   // .ttl            40 / 700  ("Social")
  TXT_ILHA_SECAO,    // .sec b          22 / 800  ("Hoje", "Esta semana")
  TXT_ILHA_NOME,     // nome na linha / cabecalho do menu do cartaz 24 / 600-700
  TXT_ILHA_CORPO,    // verbo na linha  24 / 400  ("te mandou")
  TXT_ILHA_SEG,      // .sg             19 / 600  (abas segmentadas)
  TXT_ILHA_SUB,      // titulo da linha 19 / 400
  TXT_ILHA_NUM,      // .sg .n          16 / 400  (contagem da aba)
  TXT_ILHA_HORA,     // quando          15 / 400  ("há 15 min")
  TXT_ILHA_INICIAL,  // .av             20 / 700  (inicial no disco de 52)
  // Spotlight e menu do cartaz (mockup telas 6 e 7): o nome numa linha de
  // resultado (22/600, em Bold: a Inter embarcada nao tem 600), a meta do
  // melhor resultado (19/400), o genero (17/400) e o apoio das linhas (16/400).
  TXT_ILHA_ITEM, TXT_ILHA_META, TXT_ILHA_GENERO, TXT_ILHA_APOIO,
  // A CONFIRMACAO da ilha (mockup tela 7): a pergunta em 36/700 e o texto
  // corrido em 20/400. PERGUNTA e nao TITULO: o 40/700 do Social ja tem o nome.
  TXT_ILHA_PERGUNTA, TXT_ILHA_TEXTO,
  // O TRECHO EM DESTAQUE da frase da ilha do relogio ("Ana recomendou
  // Fallout", ilha.c): o corpo do TXT_BODY (25) em Bold, porque o 600 do
  // mockup em texto claro sobre o miolo escuro e Bold pela regra optica de
  // text.c. No FIM, pela mesma razao do TXT_RANK_GRANDE.
  TXT_ILHA_FORTE,
  // AJUSTES NO GLASS UI (mockup ajustes-mockup.html, 03/10): os corpos que a
  // escala das ilhas nao tinha. Indice 21/500, rotulo da linha 23/500, valor
  // 20/500, chip Ligado 17/600, titulo do inspetor 32/700, tecla 14/700,
  // estado 18/400, caixa alta 13/700, e os corpos minusculos da home em
  // miniatura (9) e os numeros grandes dos paineis. ABAIXO DE ~24 px O CORPO E
  // O DO MOCKUP + ~8%: a InterDisplay embarcada e mais estreita que a Inter do
  // navegador (DESIGN.md §4: meca largura) — "Estilo, fileiras..." em 19 px
  // media 399 px contra 442 no mockup.
  TXT_AJ_ITEM, TXT_AJ_ROTULO, TXT_AJ_VALOR, TXT_AJ_CHIP, TXT_AJ_INSP,
  TXT_AJ_KBD, TXT_AJ_ESTADO, TXT_AJ_CAPS13, TXT_AJ_MINI9, TXT_AJ_MINI9B,
  TXT_AJ_VALOR18, TXT_AJ_NUM58, TXT_AJ_NUM64, TXT_AJ_NUM110, TXT_AJ_TIT28,
  TXT_AJ_MINI12, TXT_AJ_MINI13, TXT_AJ_MINI14, TXT_AJ_16B,
  TXT_AJ_SUB, TXT_AJ_SEG, TXT_AJ_18, TXT_AJ_SECAO, TXT_AJ_TEXTO, TXT_AJ_NOME,
  // ESCALA DO PLAYER NO GLASS UI (mockup aprovado em 03/10, player-mockup.html):
  // corpo e peso do CSS, com 600/800 em Bold pela regra optica de text.c.
  // TXT_G<corpo><R|M|B> = Regular, Medium, Bold. No FIM do enum, como manda o
  // comentario do TXT_RANK_GRANDE.
  TXT_G14B,   // kbd das dicas                    14 / 700
  TXT_G16B,   // rosto do idioma, rotulo da grade 16 / 600-800
  TXT_G18R,   // apoio a direita ("AIOStreams")   18 / 400
  TXT_G18M,   // o que falta no Seekr             18 / 500
  TXT_G19M,   // "termina as" da pilula           19 / 500
  TXT_G20B,   // tempo dos vizinhos no Seekr      20 / 600
  TXT_G20M,   // valor a direita na linha         20 / 500
  TXT_G21B,   // rotulo de botao (.pb, .btn)      21 / 600
  TXT_G22M,   // linha do guia parental           22 / 500
  TXT_G23B,   // linha do menu de visto           23 / 600
  TXT_G26B,   // tempo do Seekr, "Abrindo fonte"  26 / 600-700
  TXT_G28B,   // titulo do lembrete               28 / 700
  TXT_G30B,   // "T1 E3" do OSD                   30 / 600
  TXT_G30M,   // "· The Head" do OSD              30 / 500
  TXT_G52B,   // programa no OSD do canal         52 / 700
  TXT_G21BB,  // titulo do poster em foco (D2-02) 21 / 700
  TXT_G21S,   // titulo do poster em repouso       21 / 600
  // REGISTRO DO APP NO GLASS UI (logs-mockup.html, 03/10). TXT_MONO* sao a
  // JetBrains Mono embarcada (fonts/JetBrainsMonoNL-*.ttf, a variante SEM ligaduras: o "->" do log tem de sair como dois caracteres): SO as linhas do log
  // e o que a pessoa digita/le como codigo usam. Sem o arquivo, caem na fonte
  // da interface. Os corpos sao os do CSS: a mono e a mesma fonte do mockup,
  // entao nao leva o +8% da InterDisplay. TXT_LOG* sao os corpos Inter que a
  // escala acima nao tinha. No FIM do enum, como manda o TXT_RANK_GRANDE.
  TXT_MONO18,   // linha do log (.lgl)              18 / 400
  TXT_MONO18B,  // numero da linha "quadros"        18 / 600
  TXT_MONO16,   // area do log (.ar 15,5/500), host 16 / 400
  TXT_MONO15,   // tempo da etapa, linha [tv]       15 / 400
  TXT_MONO14,   // log no pacote (.pacote .lgl)     14 / 400
  TXT_MONO13,   // area no pacote, etiquetas [tex]  13 / 400
  TXT_MONO19,   // comando no painel vazio          19 / 400
  TXT_LOG_N44,  // fps no inspetor                  44 / 800
  TXT_LOG_T34,  // titulo do vazio e das dicas      34 / 700
  TXT_LOG_COD,  // codigo do registro (ladrilhos)   88 / 800
  TXT_LOG_19B,  // chip "Enviar agora", contagem    18 / 600
  TXT_LOG_18B,  // numero forte no medidor          17 / 600
  TXT_MONO14B,  // numero da linha "quadros" no pacote 14 / 600
  TXT_LOG_T31,  // "Registro do app" ao lado do relogio 30 / 700
  // NOVIDADES DA 1.8.0 E GUIA DE USO (mockups aprovados em 03/10). No FIM,
  // como manda o comentario do TXT_RANK_GRANDE.
  TXT_NOV_TITULO,   // .c-tit do cartao de novidades  50 / 700
  TXT_G28R,   // "Você está na" do cartao da atualizacao (mockup 26/400; a
              // InterDisplay e ~9% mais estreita que a Inter do navegador)
  // AJUSTES V2 (ajustes-v2.html, aprovado em 03/10): o menu grande, a lista
  // de 96 px e o inspetor de 40/26. Corpos medidos contra o mockup (a
  // InterDisplay e mais estreita que a Inter do navegador). No FIM do enum.
  TXT_V2_MENU,     // rotulo do menu de categorias (36/500)
  TXT_V2_MENU_B,   // rotulo da categoria aberta/em foco (36/600)
  TXT_V2_26,       // descricao, sub, meta, dicas grandes (24/400)
  TXT_V2_TIT,      // titulo da lista e do editor (52/700)
  TXT_V2_KICK,     // kicker da lista e do inspetor (18/700)
  TXT_V2_CHIP,     // chip Ligado/Avancados (22/600)
  TXT_V2_GRUPO,    // cabecalho de grupo (26/800)
  TXT_V2_24,       // contagem do grupo, dicas do inspetor (22/400)
  TXT_V2_ROT,      // rotulo da linha (32/500)
  TXT_V2_28,       // valor da linha, ajuda do inspetor (28 e 26/400)
  TXT_V2_SEG,      // segmentado e chips de grupo (24/600)
  TXT_V2_INSP,     // titulo do inspetor (40/700)
  TXT_V2_KBD20,    // tecla das dicas do resumo (20/700)
  TXT_V2_KBD18,    // tecla das dicas do inspetor (18/700)
  TXT_V2_NUM,      // contagem do resumo (52/800)
  TXT_V2_NUM150,   // numero do editor (150/800)
  TXT_V2_36B,      // unidade do editor (34/600)
  TXT_V2_18,       // posicao na ordem da Home (17/400)
  // Ajustes A3 (04/10): a lista compacta e o titulo da coluna da arte.
  TXT_V2_LN,       // rotulo da linha compacta (24/500)
  TXT_V2_LN_B,     // rotulo da linha em foco (24/600)
  TXT_V2_A3TIT,    // titulo da opcao sob a arte (46/700)
  // LISTA COM CAPA dos Salvos (painel lateral), ~17 % acima da escala da ilha.
  TXT_ILHA_NOME_L, TXT_ILHA_SUB_L, TXT_ILHA_HORA_L,
  // GUIA DA 2.0 (novidades20.c): "Nuvio 2.0" do hero (mockup 120/800) e o
  // negrito das frases dos capitulos (24/600, par do TXT_V2_24).
  TXT_W20_HERO, TXT_W20_24B,
  TXT_DESC_HORA,   // relogio da tela de descanso (230, Montserrat ExtraLight; so digitos e ':')
  // AJUSTES 2.0.3 (mockup v3, aprovado em 07/10): os corpos do mockup a 1920 com
  // os Ajustes no padrao de 80% (corpo = px do mockup / 0,8). No FIM do enum.
  TXT_V3_NOME,     // nome do cartao de categoria (33 / 700 no mockup)
  TXT_V3_VALOR,    // valor do cartao (26 / 400)
  TXT_V3_CHIP,     // pilulas do alto (23 / 600)
  TXT_V3_CHIP_R,   // a parte de estado da pilula (23 / 400)
  TXT_V3_DESC,     // titulo do cartao de descoberta (29 / 700)
  TXT_V3_SUB,      // frase do cartao de descoberta, grupo do indice (23 / 400)
  TXT_V3_LN,       // rotulo da linha (26 / 500)
  TXT_V3_LN_B,     // rotulo da linha em foco (26 / 700)
  TXT_V3_GRP,      // cabecalho de bloco da lista (26 / 700)
  TXT_V3_VAL,      // valor da linha (26 / 400)
  TXT_V3_BEN,      // frase de beneficio da linha em foco (20 / 400)
  TXT_V3_PILL,     // "Ligado"/"Desligado" escritos (21 / 600)
  TXT_V3_SELO,     // ESTA TV, ESTE PERFIL, AVANCADO, SO LG (14 / 700, caixa alta)
  TXT_V3_INSP,     // texto do inspetor (22 / 400)
  TXT_V3_INSP_B,   // "O que muda:" (22 / 700)
  // Linha de meta do detalhe no peso do Nuvio Desktop (dono, 12/10/2026): ano e
  // duracao em Bold branco, generos no peso do meio (SemiBold na JetBrains Sans,
  // Medium nas outras). Mesmo corpo da sinopse (NV_FT_DET_SIN).
  TXT_DET_META_FORTE,   // ano, duracao       26 / 700
  TXT_DET_META_GEN,     // generos            26 / 600
  // BARRA DA APPLE TV (menu.c; dono, 14/10: "a font da sidebar tem que ser
  // mais pesada e o titulo streaming pode ser mais marcante"). Rotulo de
  // item um peso acima do TXT_DET_META (Regular); cabecalho de secao maior
  // e em Bold, desenhado em caixa alta com tracking.
  TXT_TV_ROTULO,        // item da barra       25 / 500
  TXT_TV_SECAO,         // "STREAMING"         24 / 700
  TXT_HERO_SIN_GRANDE, // optional hero synopsis, 24/400
  // #477: corpos exclusivos das sinopses; 100% usa o original.
  TXT_SINOPSE_19, TXT_SINOPSE_21, TXT_SINOPSE_22, TXT_SINOPSE_23,
  TXT_SINOPSE_24, TXT_SINOPSE_25, TXT_SINOPSE_26, TXT_SINOPSE_27,
  TXT_SINOPSE_28, TXT_SINOPSE_29, TXT_SINOPSE_30, TXT_SINOPSE_31,
  TXT_SINOPSE_33, TXT_SINOPSE_34, TXT_SINOPSE_35, TXT_SINOPSE_39,
  TXT_SINOPSE_20, // 125% de 16px; append-only, preserva os estilos anteriores
  TXT_MUS_TIT, TXT_MUS_ART, TXT_MUS_TRACK, TXT_MUS_KICK, TXT_MUS_17, TXT_MUS_16,
  TXT_HERO_META_G,  // hero info Grande, 24/500
  TXT_HERO_META_GG, // hero info Muito grande, 27/500
  TXT_FILMO_ANO, // History chapter display, 84/700
  TXT_PEN_ROW, // Pencil small-text optical compensation, 22/700.
  TXT_PEN_VALUE, // Pencil values, 19/400.
  // PAPEIS DO PENCIL (Fluxo 00, Lote 1, opcao A de 29/11/2026): corpo e peso
  // lidos de NV_TXT_<PAPEL>_* (nv_tokens.h). Quem desenha nao nomeia estes:
  // pede txt_papel(NV_TXT_<PAPEL>_SIZE, NV_TXT_<PAPEL>_WEIGHT). Os TXT_*
  // acima nao mudam de valor.
  TXT_PAPEL_STAT, TXT_PAPEL_DISPLAY, TXT_PAPEL_TITLE, TXT_PAPEL_SECTION,
  TXT_PAPEL_LABEL, TXT_PAPEL_BODY_L, TXT_PAPEL_BODY_L_STRONG, TXT_PAPEL_BODY,
  TXT_PAPEL_LABEL_S, TXT_PAPEL_CAPTION, TXT_PAPEL_CAPTION_STRONG, TXT_PAPEL_HERO,
  TXT_PAPEL_OSK_GLYPH, TXT_PAPEL_OSK_GLYPH_FOCUS, TXT_PAPEL_MIN,
  // FLUXO 01 · M6 (fileiras de hero fixo): os papeis das pranchas, direto dos
  // tokens $txt-* (nv_tokens.h). No FIM do enum: os IDs anteriores ficam.
  TXT_M6_TITULO,    // cabecalho de fileira, numero do Top 10   $txt-title (28/700)
  TXT_M6_LABEL,     // titulo no cartao, "See all", botao       $txt-label (22/600)
  TXT_M6_META,      // meta do hero e do Rico                    $txt-body-l (22/500)
  TXT_M6_CORPO,     // sinopse do hero e do cartao               $txt-body (21/400)
  TXT_M6_CAP_FORTE, // contador, selos, nome, kicker             $txt-caption-strong (16/600)
  TXT_M6_CAP,       // linha de meta curta, contagem do See all  $txt-caption (16/500)
  TXT_M6_NUM,       // relogio da pilula                         $txt-num (26/600)
  TXT_PAPEL_FLOW00_INITIAL,   // inicial do avatar do Comecar, 88/700
  TXT_PAPEL_ROW, TXT_PAPEL_ROW_FOCUS,
  // FLUXO 02 LOTES 3-6 (E/C/P dos PNGs): os pares corpo/peso que os leitores
  // e as orbitas pedem por numero e que nenhum papel acima cobre — sem eles
  // txt_papel caia em silencio no TXT_PAPEL_BODY (21/400) e a hierarquia das
  // pranchas saia achatada. No FIM do enum, pela mesma regra dos demais.
  TXT_PAPEL_T34B,   // leitor de spoiler: "This comment contains spoilers" 34/700
  TXT_PAPEL_T34,    // corpo do leitor de comentario                       34/400
  TXT_PAPEL_T44,    // corpo do leitor de frase                            44/400
  TXT_PAPEL_T28M,   // titulo de cartao rico da vitrine                    28/500
  TXT_PAPEL_T22B,   // titulo forte de cartao rico                         22/700
  TXT_PAPEL_T16B,   // selo/meta forte minusculo                           16/700
  TXT_SENSE_DIAL,   // hora do mostrador de tempo do Sense (O7-01)       80/500
  TXT_SENSE_TIT,    // manchete das respostas do Sense (O1..O7)          34/500
  TXT_SENSE_HEROI,  // titulo de obra/diagnostico do Sense (O3, O7-04)   46/500
  TXT_SENSE_GUIA,   // pergunta da escolha guiada (O7-01/02)             50/500
  TXT_EX_TIT,       // titulo dos resultados do Explorar (F-04/05)        44/600
  TXT_EX_SUB,       // complemento do titulo do Explorar                  23/400
  TXT_EX_META,      // metadado sob o cartaz do Explorar                  18/400
  // EXPLORAR DA TV (explorar-c.md, Explorar-viagem.css)
  TXT_PA_MARCA,     // "Explorar" no topo                                       36/600
  TXT_PA_KICK,      // motivo da conexao, trilha de origem                      22/500
  TXT_PA_KICK2,     // obras ligadas, na ficha                                  22/400
  TXT_PA_SIN,       // frase da coluna, metadados e sinopse do destaque         25/400
  TXT_PA_BOT,       // rotulo de acao                                           22/500
  TXT_PA_BOTF,      // rotulo de acao em foco                                   22/700
  TXT_PA_H2,        // titulo de grupo e de fileira                             26/600
  TXT_PA_CONT,      // tipo do Mix                                              21/500
  TXT_PA_DICA,      // ano das obras ligadas                                    20/400
  TXT_PA_KBD,       // capsula da ilha                                          18/600
  TXT_PA_TIT,       // titulo da pagina ou da obra sem logo                     64/600
  TXT_PA_FSIN,      // sinopse da ficha                                         28/400
  TXT_PA_RAZF,      // nome da aba, tipo do Mix em foco                         21/600
  TXT_PA_TRILHA,    // metadados da ficha                                       24/400
  TXT_PA_PAR,       // nome sob a capa                                          20/600
  TXT_PA_FIO,       // o que duas obras tem em comum                            34/600
  TXT_PA_ESC,       // direcao e grupo, na ficha                                24/600
  TXT_PA_CAP,       // obras da conexao; pedido na ilha                         22/600
  TXT_PA_RUN,       // duracao sob a capa                                       18/400
  TXT_PA_NOVO,      // selo "Novo" do Mix                                       17/600
  TXT_PA_GEN,       // nome do clima                                            27/600
  TXT_PA_LIM,       // contagem do clima                                        19/400
  TXT_LUZ_BTN,      // "Ver título" da Dinamica (luz ambiente F01)       25/700
  // Escala para TV grande (20/12/2026): cada par desceu um degrau em relacao
  // a escala de origem (26>22, 28>24, 34>28, 40>32, 60>48, 68>52, 80>64,
  // 144>112). O nome do estilo diz o corpo real.
  // CINEMA B (Fluxo 02, cinema-b.md): os pares das pranchas CB/CF/CS. O 600
  // sai no SemiBold e o 200/300 no Light da Inter (desde 17/12/2026).
  TXT_CB_22R,       // sinopse do hero, valores                           22/400
  TXT_CB_22M,       // meta, tempo restante, legendas                     22/500
  TXT_CB_22B,       // menu de secoes, rotulos, acoes                     22/600
  TXT_CB_22X,       // primario do hero ("Continuar T2:E4")               22/700
  TXT_CB_24M,       // linhas de contexto ("10 episodios")                24/500
  TXT_CB_24B,       // rotulos, acoes, abas, capsulas ($txt-label-weight) 24/600
  TXT_CB_24R,       // corpo L (album, duracoes da Musica)                24/400
  TXT_CB_28R,       // sinopse inteira em Sobre (300 -> Regular)           28/400
  TXT_CB_32L,       // sinopse do episodio, trechos (200 -> Regular)      32/400
  TXT_CB_32B,       // nota de cada fonte em Avaliacoes                   32/700
  TXT_CB_48B,       // frase do filme em Sobre (CF-04)                    48/700
  TXT_CB_52B,       // titulo do episodio em foco                         52/700
  TXT_CB_52M,       // fala do filme em Citacoes, sem serifa (CF-18)      52/500
  TXT_CB_52S,       // fala do filme em serifa (Newsreader 500, CF-18)    52/500
  TXT_CB_64B,       // unidade dos numeros grandes ("%", "h")             64/700
  TXT_CB_64M,       // fala em destaque em Citacoes (CB-15)               64/500
  TXT_CB_64S,       // a mesma fala em serifa (Newsreader 500, CB-15)       64/500
  TXT_CB_112B,      // numero grande do Progresso ("5h51")                112/700
  TXT_CB_112F,      // percentual do Progresso ("65"), numeral fino       112/100
  TXT_CB_24S,       // Seguir e Cacar no cabecalho da pessoa              24/600
  TXT_CB_24X,       // linha do episodio, faixa atual ($txt-title-weight) 24/700
  TXT_CB_32S,       // "/10" da nota na leitura da resenha (CB-14b)         32/600
  TXT_CB_18S,       // selo "Concluído" do episódio visto (CB-02)           18/600
  TXT_CB_14B,       // "VISTO" e "TÍTULOS" nas Conquistas (CF-11, CS-06)    14/700
  TXT_CB_24L,       // sinopse do filme em Sobre (CF-04)                    24/300
  TXT_CB_28B,       // linhas do menu "..." (CB-22)                         28/600
  TXT_CB_40S,       // fala longa em serifa (Newsreader 500, CB-15/CF-18)   40/500
  TXT_CB_40M,       // o trecho da resenha (CB-14)                          40/500
  TXT_CB_28M,       // o trecho na lista de resenhas (CB-28)                28/500
  TXT_CB_200B,      // Numero do episodio e aspas nas listas da Vitrine
  TXT_CB_26R,       // sinopse ao lado do cartao do episodio (CB-02)        26/400
  TXT_CB_19M,       // apoio das linhas das listas (CB-27, CB-28)           19/500
  TXT_CB_40B,       // titulo da ficha, nome na lista (CB-16, CB-30)        40/700
  TXT_CB_60B,       // a frase do titulo em Sobre (CB-06)                   60/700
  TXT_CB_26B,       // valores da ficha (CB-16)                             26/600
  TXT_CB_28T,       // sinopse inteira em Sobre (CB-06)                     28/400
  TXT_CB_96B,       // personagem na Historia (CS-01)                          96/700
  TXT_CB_84B,       // nome da pessoa em Sobre (CS-05)                         84/700
  TXT_CB_44B,       // titulo em foco nas Conquistas (CS-06)                   44/700
  TXT_CB_38B,       // nivel do cristal (CS-06)                                38/700
  TXT_CB_30T,       // biografia com as parcerias (CS-11)                      30/400
  TXT_CB_26M,       // titulo e ano na Historia (CS-01)                        26/500
  TXT_CB_21B,       // nome sob o cartaz da grade (CS-02)                      21/600
  TXT_CB_20B,       // nome sob o cartaz da Historia (CS-01)                   20/600
  TXT_CB_20M,       // contagem dos filtros (CS-01)                            20/500
  // FLUXO 05 LOTE 6 (VOD palco aberto, V-01..V-21). As pranchas do VOD
  // desenham em Inter de TEXTO ($font-ui = "Inter"), nao na Inter Display
  // do resto do app: a Display e 3-9% mais estreita no mesmo corpo e a
  // sinopse quebrava em outro lugar. Estes papeis, so por txt_papel_vod,
  // abrem fonts/Inter-*.ttf (com o SemiBold real do 600); o resto do app
  // segue na Display. A capsula do relogio D21 (lib inTkf), que o VOD
  // divide com a Grade, tambem desenha neles. No FIM do enum, pela mesma regra.
  TXT_VOD_60B,
  TXT_VOD_58B,
  TXT_VOD_28B,
  TXT_VOD_26B,
  TXT_VOD_22B,
  TXT_VOD_22S,
  TXT_VOD_22M,
  TXT_VOD_21R,
  TXT_VOD_20R,
  TXT_VOD_19S,
  TXT_VOD_19M,
  TXT_VOD_18B,
  TXT_VOD_18S,
  TXT_VOD_18M,
  TXT_VOD_17M,
  TXT_VOD_16B,
  TXT_VOD_16S,
  TXT_VOD_16M,
  TXT_VOD_16R,
  TXT_VOD_15S,
  TXT_VOD_15M,
  TXT_VOD_14B,
  TXT_VOD_14S,
  TXT_VOD_14M,
  TXT_VOD_13B,
  TXT_VOD_13M,
  TXT_VOD_12B,
  TXT_VOD_24B,
  TXT_VOD_32B,
  TXT_VOD_20S,
  TXT_VOD_20M,
  TXT_VOD_21M,
  TXT_VOD_15B,
  TXT_VOD_18R,
  TXT_VOD_21S,
  TXT_VOD_21B,
  TXT_VOD_22R,
  TXT_VOD_40B,  // Inter 700 de texto, solicitado diretamente pelas páginas sociais
  TXT_VOD_52B,
  // Ajustes em ilhas (Fluxo 08, pranchas 2.1 · 001 a 103): titulos das previas
  // e do inspetor, no mesmo corte de texto da Inter.
  TXT_VOD_68B,
  TXT_VOD_57B,
  TXT_VOD_50B,
  TXT_VOD_46B,
  TXT_VOD_44B,
  TXT_VOD_42B,
  TXT_VOD_31B,
  TXT_VOD_23S,
  // FLUXO 00 (pranchas de 22/12): login, Comecar, seletor, PIN e gerenciar
  // perfis tambem desenham na Inter de TEXTO. So os pares que faltavam na
  // lista do VOD; quem desenha pede por fluxo00_txt (fluxo00_ui.h).
  TXT_VOD_66S,  // "Quem está assistindo?" no seletor
  TXT_VOD_32S,  // tecla do teclado em foco
  TXT_VOD_32M,  // tecla do teclado em repouso
  TXT_VOD_30S,  // nome do perfil em foco na fila
  TXT_VOD_30M,  // nome do perfil em repouso na fila
  TXT_VOD_26S,  // digitos do PIN e nome em foco com 8 perfis
  TXT_VOD_26M,  // nome em repouso com 8 perfis
  TXT_VOD_25S,  // titulo de linha em foco no Comecar
  TXT_VOD_25M,  // linhas de Gerenciar perfis e do Comecar
  TXT_VOD_23M,  // subtitulo do seletor
  TXT_VOD_17B,  // linha pequena acima do titulo do seletor
  TXT_VOD_88B,  // tempo registrado no hub do Perfil
  TXT_VOD_28M,
  TXT_VOD_24S,
  // AGENDA (Fluxo 02, AG-01..AG-11): Inter de texto, como o VOD. So os pares que
  // faltavam; 52, 40, 32, 28 e 26 em 700 sao os TXT_VOD_*B.
  TXT_VOD_28S,   // numero do dia, acoes, episodios
  TXT_VOD_56B, TXT_VOD_48B, TXT_VOD_36B, TXT_VOD_34B, TXT_VOD_30B,
  TXT_VOD_28R, TXT_VOD_26R,
  // Pranchas V-01..V-18 e D-01..D-07 (22/12): pares que caiam em Body 21/400.
  TXT_VOD_19B,
  TXT_VOD_20B,
  TXT_VOD_34S,
  TXT_VOD_66B,
  TXT_VOD_17S,
  // Sense · Fluxo 04 (corpos que as pranchas O4..O7 pedem e nao existiam)
  TXT_SENSE_40,     // manchete de Sofa, TV e Mix (O4..O6)                 40/600
  TXT_SENSE_42,     // "Como posso ajudar?" (O7-07)                        42/600
  TXT_SENSE_48,     // titulo de obra na acao (O3) e manchete da Saude     48/600
  TXT_SENSE_56,     // pergunta da escolha guiada (O7-01/02/08)            56/600
  TXT_SENSE_28,     // titulo do cartao no comparar e da Escolha 5         28/600
  TXT_SENSE_26,     // titulo dos cartoes de pergunta e de repouso (O7)     26/600
  TXT_SENSE_26M,    // duracao da janela sob o relogio (O6-05)             26/500
  TXT_SENSE_17M,    // meta dos cartazes e legenda da pagina (O2, O3)      17/500
  TXT_SENSE_24,     // valores do comparar (os TXT_CB_* sao Inter de texto) 24/600
  // DOCK (Fluxo 04, pranchas D1-D8 de 22/12): os títulos e rótulos da Dock são
  // Inter de texto 600 nestes corpos; 38/700 é o título de "Editar abas".
  TXT_VOD_51S,
  TXT_VOD_46S,
  TXT_VOD_42S,
  TXT_VOD_40S,
  TXT_VOD_38S,
  TXT_VOD_27S,
  TXT_VOD_38B,
  // Resposta do Sense na Dock (O1-02 a O1-07)
  TXT_VOD_36S,
  TXT_VOD_19R,
  TXT_VOD_27B,  // titulo da celula em foco da grade (Fluxo 05, G-01)
  TXT_VOD_25B,  // nome do canal nos cartoes (Fluxo 05, G-13)
  TXT_VOD_24R, TXT_VOD_24M,   // nome e programa do canal que abre (O-19)
  TXT_VOD_200B, // numero do canal ao percorrer a lista (Fluxo 05, O-16)
  TXT_VOD_29B,  // jogo na troca automatica de canal (Fluxo 05, E-04)
  TXT_VOD_112S, // numero da contagem do Assistir Juntos (Fluxo 10, C-01 a C-03)
  TXT_VOD_104B, // o numero da resposta do Sense (Fluxo 13, 18)
  TXT_VOD_44S,  // o nome sobre a cena da resposta (Fluxo 13, 18)
  TXT_VOD_29S,  // o titulo da previa da fileira (Fluxo 13, 18)
  TXT_NFONTES
} TxtEstilo;

// D11 (dono, 30/12/2026): ano e capitulo sob o cartaz em 20 px, nao em 15.
#define TXT_ANO_CARTAZ TXT_ILHA_TEXTO

// Faixa do tamanho de legenda em % (a mesma que TXT_LEG_50..TXT_LEG_300
// codifica de 10 em 10). Unica fonte dos limites: quem grava, quem cicla,
// quem desenha e a segunda legenda clampeiam por aqui.
#define TXT_LEG_PCT_MIN 50
#define TXT_LEG_PCT_MAX 300

// w/h em unidades de layout. pw/ph = tamanho da linha rasterizada em pixels.
// tex indica uma linha valida; o atlas pode devolver um identificador interno.
// Linha pedida e ainda sem textura (orcamento do quadro): tex 0 com w/h ja certos.
// corR..corB: a cor pedida, aplicada ao desenhar quando `tinta` (a textura e branca).
typedef struct {
  GLuint tex; int w, h; int pw, ph;
  unsigned char tinta, corR, corG, corB;
} TxtLinha;

// A selecao de interface e legenda usa IDs compartilhados, mas preferencias
// independentes. Preserve os IDs legados: ficam gravados em dados existentes.
typedef enum {
  TXT_FAMILIA_INTER = 0,
  TXT_FAMILIA_LG,
  TXT_FAMILIA_DROID,
  TXT_FAMILIA_MONTSERRAT,
  TXT_FAMILIA_ROBOTO,
  TXT_FAMILIA_ATKINSON,
  TXT_FAMILIA_JETBRAINS,
  TXT_FAMILIA_N,
  // Imported identities; never persisted as bundled family IDs.
  TXT_FAMILIA_IMPORTADA1 = 100, TXT_FAMILIA_IMPORTADA2, TXT_FAMILIA_IMPORTADA_UI
} TxtFamilia;

extern const char *const TXT_FAMILIAS_PT[TXT_FAMILIA_N];

// A interface e a legenda mantem preferencias independentes. A familia da
// interface afeta somente txt_linha()/os blocos e invalida as texturas de
// texto quando muda; chamadas txt_linha_familia continuam usando a familia
// que o chamador escolheu para a legenda.
void txt_definir_fonte_interface(TxtFamilia familia);
TxtFamilia txt_fonte_interface(void);
// Aviso de memoria: esvazia a grade de linhas rasterizadas (texturas de texto),
// que voltam a existir sob demanda. So o fio de desenho chama.
void txt_aliviar(void);
// CORPO E PESO de um estilo, para teste e diagnostico (o desenho nao usa).
// DEGRAU DE TEXTO (ui_size_degrau, uisizing.h): 1 = tamanho da prancha; 1,15 e 1,3
// engordam so a letra pequena, em corpo inteiro. O desenho em volta nao e ampliado.
void txt_degrau_definir(float k);
float txt_degrau(void);
// Quanto subir uma linha posta em altura fixa para o texto maior continuar no
// centro do lugar da prancha (metade do que a caixa da linha cresceu). 0 a 100%.
float txt_degrau_sobe(TxtEstilo estilo);
void txt_estilo_medidas(TxtEstilo estilo, int *corpo, int *peso);
// O estilo de um papel do Pencil pelo corpo e peso do token (NV_TXT_*_SIZE,
// NV_TXT_*_WEIGHT). Par que nao e papel: TXT_PAPEL_BODY.
TxtEstilo txt_papel(int corpo, int peso);
// O papel do VOD palco aberto (Fluxo 05 Lote 6) no corte de texto da Inter.
// Par que o VOD nao usa: o txt_papel do resto do app.
TxtEstilo txt_papel_vod(int corpo, int peso);
// Que fonte desenharia a linha `s` no estilo dado, em texto ("principal",
// "inter", "reserva:CJK:/caminho"). Para teste e diagnostico; NULL = nenhuma.
// Linha de legenda ja quebrada -> ordem visual, arabe moldado so se a fonte tem
// as formas de apresentacao (bidi.c). Devolve como bidi_visual_utf8.
int txt_bidi_legenda(TxtFamilia familia, TxtEstilo estilo, const char *in, char *out, size_t tam);
const char *txt_fonte_da_linha(TxtFamilia familia, TxtEstilo estilo, const char *s);
// O texto VISUAL que a linha desenharia (arabe/hebraico moldado e em ordem da
// direita para a esquerda; latim igual a `s`), em quantas corridas de fonte
// (a reserva arabe nao tem latim: o resto sai da fonte da interface) e, no
// retorno, quantos caracteres ficam sem glifo (o quadradinho). -1 sem fonte.
// Para o teste e o diagnostico.
int txt_visual_da_linha(TxtFamilia familia, TxtEstilo estilo, const char *s,
                        char *out, size_t tam, int *nCorridas);

// Instrumentacao: quantas linhas foram RASTERIZADAS (nao vieram do cache) no
// quadro e quanto tempo isso custou. Rasterizar texto e a operacao mais cara
// que acontece dentro de um quadro, e sem contador nao da para saber se um
// jank veio dai ou do upload de textura.
extern int    txt_rasterizadas;
// Despejos do cache de linhas. Diferente de zero com a tela parada = a tabela
// nao cabe no que a tela desenha, e o texto pisca.
extern int    txt_despejos;
extern double txt_ms;
// Linhas recusadas por falta de orcamento de rasterizacao (voltaram vazias).
// Leia a diferenca antes/depois de desenhar um bloco: zero = o bloco esta
// inteiro na tela; diferente de zero = ainda faltam linhas (proximo quadro).
extern int    txt_pendentes;
// Largura em unidades de layout que txt_linha() daria, SEM rasterizar nem
// gastar orcamento. Para medir/quebrar texto; nao desenha nada.
int  txt_largura(TxtEstilo estilo, const char *s);
int  txt_largura_familia(TxtEstilo estilo, const char *s, TxtFamilia familia);
// Medida de uma string ja em ordem visual (nao reaplica bidi), para cursor RTL.
int  txt_largura_visual_bruta(TxtEstilo estilo, const char *s);

// `dirRecursos` e a pasta que contem fonts/. No aparelho e a pasta do app; no
// Mac, a pasta do pacote — sem esse parametro a fonte so era procurada ao lado
// do executavel, e rodar local caia direto no fallback.
// `escala` e a razao entre o buffer e o canvas de layout (2 numa TV 4K, 1 em
// 1080p). As fontes sao abertas nesse tamanho e a linha devolvida continua
// medindo em unidades de layout — ver text.c.
int  txt_iniciar(const char *dirRecursos, float escala);
void txt_encerrar(void);

// Devolve linha cacheada. Cor em 0..255. Nunca devolve NULL; em falha, w/h = 0.
// Zera o orcamento de rasterizacao do quadro. Chamar uma vez por quadro, antes
// de desenhar; sem isso o orcamento se esgota e o texto some.
void txt_novo_quadro(void);
// Diz se a tela esta andando neste quadro: o texto novo gasta menos por quadro.
void txt_movimento(int andando);
// Adianta trabalho com a tela parada, por ate `ms`: poe no atlas as letras comuns
// dos estilos em uso, para a proxima fileira nao rasterizar durante a rolagem.
void txt_aquecer(double ms);
// Os estilos que ja apareceram na tela, em texto: quem grava (main.c) devolve na
// proxima abertura, e txt_aquecer os abre com a tela parada em vez de no meio de
// uma animacao. O retorno muda quando a lista muda.
int txt_estilos_usados(char *out, size_t cap);
void txt_estilos_prever(const char *lista);

TxtLinha txt_linha(TxtEstilo estilo, const char *s, int r, int g, int b, int a);
// Verbatim add-on block with color emoji, unlimited wrapping and measured height.
// Height of the first maxLines measured lines; zero means the full block.
float txt_addon_altura(TxtEstilo style, const char *s, float width, int maxLines);
float txt_addon_bloco(TxtEstilo style, const char *s, float x, float y, float width,
                       int gray, float alpha, int *lines,
                       float clipTop, float clipBottom);
// Three-line preview with bounded UTF-8 input before layout and rasterization.
float txt_addon_previa(TxtEstilo style, const char *s, float x, float y, float width,
                        int gray, float alpha, float clipTop, float clipBottom);
int txt_addon_emoji(const char *s, int *bytes);
#ifdef NV_ADDON_LAYOUT_TEST
int txt_addon_test_surface(TxtEstilo style, const char *s, int *width, int *height);
#endif
// Render provider content verbatim; callers translate UI keys explicitly.
TxtLinha txt_linha_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a);

// Igual a txt_linha, mas escolhe uma familia explicita. Usado pela legenda
// para manter sua preferencia independente da interface. Familia indisponivel
// cai no fallback ativo e registra o problema uma vez no log.
TxtLinha txt_linha_familia(TxtEstilo estilo, const char *s, int r, int g,
                           int b, int a, TxtFamilia familia);

// Linha que NUNCA passa de `maxW`: corta por palavra (ou por caractere, se uma
// palavra so ja estourar) e fecha com "…". Conteudo que vem de fora (nome de
// addon, genero do TMDB) nao tem comprimento garantido, e sem corte ele invade
// a coluna vizinha — foi o que apareceu no Top 10 e na folha de faixas.
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                         int a, float maxW);
TxtLinha txt_linha_corta_familia(TxtEstilo estilo, const char *s, int r, int g,
                                 int b, int a, float maxW, TxtFamilia familia);

// ENFASE, so para a legenda ASS. Negrito e italico aqui sao SINTETICOS (o
// pacote nao embarca face italica); ver a nota longa em linhaFamilia, em
// text.c. Para o resto do app o peso continua vindo do estilo, que e um
// arquivo de fonte de verdade — nao use isto para dar negrito a um titulo.
#define TXT_ENF_NEGRITO 1
#define TXT_ENF_ITALICO 2
TxtLinha txt_linha_corta_enfase(TxtEstilo estilo, const char *s, int r, int g,
                                int b, int a, float maxW, TxtFamilia familia,
                                int enfase);
#ifdef NV_TXT_ITALICO_TEST
// Forces the app-sheared italic used with SDL_ttf < 2.0.18 (LG firmware), so
// tests/text_largura.c can check it against any SDL_ttf.
void txt_teste_italico_proprio(int ligado);
#endif
// Clip provider content verbatim, without treating it as a translation key.
// Desenha `s` inteira, encolhida ate caber em maxW (no minimo kMin do corpo;
// abaixo, corta com reticencias). Devolve a largura desenhada.
float txt_cabe_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, float x, float y,
                     float maxW, float kMin, float alpha);
TxtLinha txt_linha_corta_bruta(TxtEstilo estilo, const char *s, int r, int g,
                               int b, int a, float maxW);

// Desenha no canto superior esquerdo (x,y).
void txt_desenhar(TxtLinha l, float x, float y);
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha);
// Onde a linha desenhada em `y` termina DE FATO: o r.y + r.h do retangulo que
// txt_desenhar_alpha/tom manda ao gfx_rect, com o canto encaixado na grade do
// drawable (em 720p a grade e de 1,5 unidade e o encaixe desce ate 0,75) e a
// altura da textura na camada ampliada. Para guardas de margem segura.
float txt_base_desenhada(TxtLinha l, float y);
void txt_desenhar_peso(TxtLinha l, float x, float y, float alpha, float peso);
// Borda da legenda (b = textura na cor da borda): 1 = contorno opaco nas 8
// direcoes, 2 = sombra deslocada. Desenhar ANTES do texto.
void txt_desenhar_borda(TxtLinha b, float x, float y, int borda, float alpha);
// Multiplica so o RGB da textura (0..1); preserva o alpha e o encaixe no pixel.
void txt_desenhar_tom(TxtLinha l, float x, float y, float cr, float cg, float cb, float alpha);
// Escala a linha para o retangulo de destino, sem arredondar a origem.
void txt_desenhar_rect(TxtLinha l, GfxRect r, float cr, float cg, float cb, float alpha);

// Desenha com ESPACAMENTO entre letras (tracking) e devolve a largura total.
// SDL_ttf nao tem tracking, e o titulo da pagina do tvOS depende dele: sem o
// espacamento largo o mesmo texto em maiusculas fica com cara de grito, nao de
// cabecalho. Passe x = -1 para so medir, sem desenhar.
float txt_tracking(TxtEstilo estilo, const char *s, int r, int g, int b,
                   float x, float y, float alpha, float tracking);

// TEXTO VIVO: desenha `s` glifo a glifo, cada caractere uma linha de UMA letra
// rasterizada em BRANCO e tintada na hora (o GFX_TEXTO pega a cor no uniforme,
// nao no RGB da textura). Para o texto que muda com o relogio da cena — tempo
// do seek, percentuais, o IP sendo digitado: um valor novo reusa glifos que ja
// estao no cache em vez de rasterizar + subir uma textura nova (~2,4 ms na C9,
// medido) no meio da rolagem. Perde o kerning ENTRE caracteres, o que nao
// aparece em digitos e selos curtos; frase com palavra vai em txt_linha.
void txt_glifos(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float alpha);
// A largura do que txt_glifos desenharia, SEM desenhar: quem centra o texto
// vivo tem de medir do mesmo jeito que desenha.
float txt_glifos_largura(TxtEstilo estilo, const char *s);

// Desenha texto QUEBRADO em linhas que cabem em `larg`, devolvendo a altura
// usada. Sem isso, qualquer texto de tamanho variavel (sinopse de episodio,
// nome de titulo) vaza para a coluna vizinha — nao existe "escrever curto o
// suficiente" quando o conteudo vem de fora.
// Tamanho em bytes do proximo TOKEN de uma quebra de linha que comeca em `s` (0 se
// `s` acaba, ou comeca em espaco ou \n): a palavra ate o espaco, ou UM caractere
// CJK com a pontuacao que nao pode abrir linha. Quem quebra texto por conta
// propria (agendaui.c) usa isto em vez de procurar o espaco, senao japones e
// chines viram uma "palavra" so e estouram a coluna. Ao juntar tokens, so poe
// espaco entre dois que vinham separados por espaco no texto.
size_t txt_token_tam(const char *s);

// Com alpha = 0, os blocos so medem: mesma quebra, sem rasterizacao nem GL.
// Brilho do texto desta TV (calibra.h): multiplica a tinta CLARA; a escura, sobre placa,
// nao muda. 1 = como o app sempre foi.
void txt_brilho(float k);
float txt_bloco(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float larg, float leading, float alpha, int maxLinhas);
// Wrap provider content without translating the text or individual lines.
float txt_bloco_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas);

// Igual a txt_bloco, mas indica com reticencias quando `maxLinhas` omite texto.
// Uma palavra maior que a linha tambem e cortada com reticencias sem estourar
// a largura. maxLinhas <= 0 mantem o comportamento sem limite de linhas.
float txt_bloco_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading,
                      float alpha, int maxLinhas);
// Bloco bruto com linhas centralizadas e reticências no limite de linhas.
float txt_bloco_centro_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                             float x, float y, float larg, float leading,
                             float alpha, int maxLinhas);
// txt_bloco_corta sem traducao: para texto ja localizado (montado com i18n).
float txt_bloco_corta_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                            float x, float y, float larg, float leading,
                            float alpha, int maxLinhas);

// Mesmo bloco, mas ALINHADO A DIREITA: cada linha termina em `xDir`. Os
// creditos do canto inferior direito precisam disso — alinhados a esquerda,
// eles ficam com a borda picotada contra a margem do cartao.
float txt_bloco_dir(TxtEstilo estilo, const char *s, int r, int g, int b,
                    float xDir, float y, float larg, float leading,
                    float alpha, int maxLinhas);

int txt_c3_ativo(void);
extern int txt_c3_atlas_linhas;
extern int txt_c3_fallback_linhas;
extern int txt_c3_glifo_uploads;   // glifos novos no atlas
extern int txt_c3_atlas_envios;    // glTexSubImage2D que os levaram
extern int txt_c3_tex_criadas;
extern int txt_c3_atlas_resets;

#endif
