# Cinema B (Fluxo 02) — andamento no código

Pacote: `/Volumes/Cache - 2/Nuvio/docs/fluxos/fluxo02/cinema-b/` (cinema-b.md, LOTES.md).
O estilo de página **Vitrine** passa a ser o Cinema B: uma seção por tela, menu de
seções no topo, ações em vidro. Código: `src/cinemab.inc` (incluído por `detail.c`),
`src/cbartes.c` (fundos por seção), coluna do hero em `src/dethero.c` (`d.vitrine`).

## Lotes

| Lote | Estado | Prova (roteiro, Ruptura tt11280740, pt) |
|---|---|---|
| CB-1 Estrutura e menu | feito | hero CB-01, ↓ abre Episódios, menu janela de 5 com setas, recolhe após 2 s, dica «⌄ próxima» no pé (some em Detalhes), ↑ na primeira e Voltar → hero, arte própria por seção |
| CB-2 Episódios e Progresso | feito | tira com o cartão 640 em foco e vizinhos 300 (a ver em P&B por shader), ←→ com mola e troca de temporada nas pontas, texto sai e entra em cascata, sinopse depois de `$motion-dwell-ms` (CB-03 → CB-02), OK pelo caminho da página; Progresso com arte em cor até a divisa e P&B no resto, % por tempo, o que falta, onde parou e a régua por episódio (Ruptura toda vista; Mentalist T1E2 começado) |
| CB-3 Avaliações/Sobre/Elenco | feito | Avaliações: reações em pílula de vidro (a em foco abre com `anim_expande`, OK no soltar grava; sino = lembrete da agenda), média das fontes, marcas com nota no formato de cada fonte (IMDb 8,6 · RT 95% · MC 85 · TMDB 8,3) e barras crítica × público; Sobre: gêneros, sinopse, selo do provedor (ícone opaco sai como arte), classificação e ficha com ícones; Elenco: retrato 420×630, «N de M», papel, Filmografia (OK abre a pessoa) e fila de 3 |
| CB-4 Trailers | feito | fundo = miniatura grande do vídeo em foco (YouTube maxres, reserva hq); tipo, ano (`published_at` do TMDB, `extras_trailer_ano`), «N de M», nome e «Assistir com som»; fila «A seguir» com mola; ←→ apaga o aviso na hora; com o foco parado `$motion-preview-wait-ms` a prévia toca muda atrás da página (furo) com «Prévia sem som» e andamento; OK leva o mesmo vídeo à tela cheia com som sem reiniciar (`trailer_abrir` com a mesma fonte); CB-10 com saída em cascata, linha que vira barra, controles por `$motion-osd-ms`; Voltar devolve a prévia muda. Provado no Mac com `trfalso 1` no roteiro |
| CB-5 Música | feito | capa em foco sobre a capa desfocada (campo de cor em textura baixa, `musicaui_campo`), faixa N de M, compositor, nome, álbum; Anterior/Pausar/Próxima/Ver faixas/Ouça no Apple Music; «A seguir»; onda ilustrativa com o andamento da prévia de 30 s. A prévia começa com o foco parado `$motion-dwell-ms` e segue pelo álbum; Pausar segura a faixa. Modal CB-12 (variante Cinema B do `musicaui`): nasce da capa (M-07), página de 7 faixas, foco que desliza, equalizador na que toca; Salvar no Apple Music troca a capa pelo QR (CB-13); Voltar tira o QR e depois fecha, com o foco em Ver faixas. Ouça no Apple Music abre o modal já no QR |
| CB-6 Resenhas/Citações/Detalhes | feito (3 ações esperam o dono) | Resenhas: autora, data por extenso, idioma quando difere, «N de M», trecho em 40 (3 linhas), nota «9/10» da autora à direita; Ler resenha · Útil · N · Escrever resenha; ←→ nas ações e, na ponta, outra resenha (M-08: trecho sai para o lado, o novo chega do outro com mola, autora/nota/úteis sobem); OK em Ler resenha abre o leitor da prancha 05 (spoiler escondido no trecho e no leitor). Citações: «Citação N de M», fala em 80 (fala longa passa a 40, até 6 linhas, crescendo para cima), quem fala com retrato e intérprete do elenco, Ver a cena · Salvar fala, M-09 em cascata. Detalhes: «Ficha da série/do filme», linhas com valor (Estreia, Episódio mais recente, Situação, Episódios, Duração média, Classificação, País, Idioma original, Canal pela marca), Produção pelas marcas brancas (nome sem logo), Origem dos dados ↔ Ocultar origem com a fonte no fim da linha (M-10: entrada em cascata, cápsula afunda, fontes uma a uma) |
| CB-7 Ações do Hero e menu «…» | feito | Hero (CB-19/20): as ações e a etiqueta já vinham do CB-1; entra o crescimento de `$focus-scale` no botão em foco (M-11), pelo centro, sem empurrar a linha (reduzido: só cor). Menu «…» (CB-21/22, M-12) em `detmais.c` com `detmais_estilo_cb`: caixa de 520 presa embaixo à esquerda no «…», sobe até o cabeçalho (y 67, dez linhas; o resto rola), linhas de 28/600 com ícone 28, «›» em Fontes e Estilo da página (com o estilo atual), divisores entre os grupos, foco `$accent-title` que desliza (`$motion-focus-k`), linhas em cascata (`$motion-stagger-ms`) depois de a caixa assentar; Voltar tira as linhas e a caixa volta ao «…». Linhas e condições continuam as do `detmais.c` |
| CB-8 Carrossel da Dinâmica | feito | Aberto de uma fileira da Home Dinâmica no estilo Vitrine, o cartão do carrossel já é o Hero do Cinema B (CB-23): a coluna senta 82 à direita e 64 acima, dentro da janela, e segue a tira de títulos e a mola do texto (`heroDx`, `carTxt`, `CAR_MOLA_PAG`). ← → nas seis ações; passando da ponta, o título vizinho da fileira. ↓ estica o cartão até o Hero (CB-24, M-13) e só o ↓ seguinte abre Episódios; a dica «⌄ Episódios» entra de 60 % da janela em diante. Voltar: Hero → cartão → fileira, pelo mesmo caminho |
| CB-9 Movimento | feito | Conferidas as réguas M-01 a M-13 contra o código. Faltavam duas, agora feitas: M-03 Avaliações (fontes em cascata `$motion-stagger-lg-ms`, a média conta de 0 até o valor entre 0,7 s e 1,6 s, as barras Crítica/Público crescem com `anim_mola2` depois de 1,5 s; reduzido = só opacidade) e M-04 Elenco (o retrato da fila viaja e cresce até o foco pela posição animada `cbElPos` com `$motion-glide-w`, o que sai desliza à esquerda e apaga, a fila apaga 1 · 0,85 · 0,6; texto antigo sai em `$motion-exit-ms`, o novo entra a partir de 0,4 s subindo `$motion-enter-dy`). Corrigido: a sacudida de borda (← → no fim) andava na vertical; agora é horizontal. Provado na Severance: média 83 → 87 com barras; retrato de Britt Lower a meio caminho com o texto entrando. As demais (M-01, M-02, M-05 a M-13) já tinham entrado nos lotes CB-2 a CB-8. |
| CB-10 Filme · seções | feito | Blade Runner 2049 (tt1856101), andamento de 56 % posto pelo roteiro `progresso 5520 9840` (só memória, `cat_aplicar_progresso`). Hero (CF-01): meta com «2 h 44 min», «Parou em 1 h 32 min» e «1 h 12 min restantes». Progresso (CF-02): trilho único com a cor até o ponto, «Você parou em», «de 2 h 44 min · termina às», 56 % / 1h12, «assistidos» e «Duração total». Avaliações (CF-03): «Você ainda não avaliou» abrindo a linha. Sobre (CF-04): frase do TMDB (`tagline`, também na série), coluna larga, Direção, Roteiro e Música dos créditos, Estreia com duração e classificação no selo; sem selo de rede. Elenco (CF-05): «Elenco · 1 de N», papel sem aspas. Coleção (CF-12, seção nova entre Elenco e Trailers, só com saga de 2+ partes): fundo da coleção, «Coleção · N filmes · anos», nome, partes com ano, título e duração (uma `/movie/<id>` por parte, até 8), «Você está aqui», Ver coleção (OK abre a lista da saga), leque de cartazes com o deste título na frente e o andamento, trilho Mais como este espiando no pé (sem dica de próxima). Citações (CF-18): retrato acha o papel sem aspas. Detalhes (CF-19): data curta, sem Situação, duração corrida, Países, Orçamento, Bilheteria, Coleção. |
| CB-11 Ficha da pessoa | feito | `src/filmocb.inc`, ligado só com a página no Cinema B (`detail_cinema_b`); dados da ficha 2.1 (`fd_ficha`, `fm_*`), folhas (opções do título, quiz, biografia paginada) as mesmas, na ilha. Barra de cima: retrato, nome e as quatro abas em pílula com a marca que desliza. História (CF-06, CS-01): arte do título em foco no fundo, cartaz 400×600 com andamento, meta com ano, papel e nota TMDB, «como …», «Parou em … · … restantes» (série: «Parou em T E · faltam N episódios»), Continuar/Assistir/Ver de novo e «Ver todos · N»; fila dos seguintes; «Você viu» com os cinco papéis, o capítulo à direita e a régua da carreira (trechos por capítulo, traço por título, bolinha no foco). ← → andam nas ações e, na ponta, de título; ↓ no Papel, que filtra régua e sequência (decisão 24). Filmografia (CF-07..09, CS-02..04): os cinco filtros com ícone, resumo e contagem, grade 6 × 256×384 com «Em breve», visto, andamento, nome no lugar da arte; OK abre as opções do título. Sobre (CF-10, CS-05): retrato, biografia (9 linhas), Ler biografia completa, nascimento/lugar/outros nomes, parcerias, prêmios e família (bloco sem dado some). Conquistas (CF-11, CS-06): trilha com níveis na régua, próximo a ver com Continuar, outras conquistas com a descrição, Como conta. M-14 (texto sai/entra, cartaz cresce, fila anda um passo, fundo cruza, bolinha desliza) e M-15 (marca da aba, aba antiga sai, cascata, valor do filtro, régua das conquistas enche) com os tokens `NV_MOTION_*`. Ícones novos: cake, map-pin, id-card, drama. Voltar sai direto para o Elenco. |
| CB-12 Lista da saga e Mais como este | a fazer | |
| CB-13 Estúdios, canal e grade | a fazer | |
| CB-14 Movimento · filme e ficha | a fazer | |

Decisões do dono (17/12/2026): 21 o estudo de filme vale como aprovado (CF-01 a CF-21);
22 «Mais como este» da série fica pendurado no Elenco (CS-07), sem seção nova; 23 CS-08
substitui CB-16 (canal e produtoras focáveis, foco de entrada no canal); 24 o filtro
Papel também filtra a régua da História; 27 o cartaz voa do leque até a linha da lista
da saga (L2jolW).

## Fundos das seções

Regra do dono (16/12): fundos seguintes da lista do Trocar arte, na ordem, sem
repetir, sem texto; faltando, repete o do hero. «Sem repetir» é pela **imagem**:
o TMDB guarda a mesma foto em uploads diferentes (Ruptura: 46 fundos sem texto,
dois pares de cópias com outro recorte/zoom, e a arte do hero entre eles com
outro nome). `cbartes.c` baixa a miniatura w92 de cada candidata e compara por
correlação com busca de escala 0,5–1 e deslocamento (cópias 0,89–0,96; fotos
diferentes ≤ 0,69; limite 0,85). A vizinha de cima e de baixo é pré-carregada;
a troca só começa com a textura nova pronta.

## Divergências conhecidas

- Ficha da pessoa · Parcerias frequentes: os colegas de elenco (`FmCredito.com`) só chegam quando um título é enriquecido; sem eles o bloco some (regra «bloco sem dado some») em vez de mostrar a lista da prancha.
- Ficha da pessoa · «Outras conquistas com ele» sai «Outras conquistas»: o app não sabe o gênero da pessoa.
- Sobre, Ficha e Citações mais baixos que as pranchas (pedido do dono, 17/12/2026): o pé do bloco de texto fica em y 904, logo acima da dica de baixo. Sobre e Ficha medem a altura do bloco e descem o que falta; Citações tem as âncoras 64 px abaixo (botões terminam em 900).
- Selo IMDb amarelo na meta do hero; a prancha mostra selo TMDB neutro.
- Peso 200 (sinopse 40/200) não tem arquivo de fonte: sai Regular.
- Selo TMDB do episódio: o app não tem o arquivo da marca; sai uma pílula de vidro com «TMDB».
- Progresso com 0 %: a divisa cai na margem e cruza o bloco «onde parou» (a prancha só tem 65 %).
- Prévia do trailer segue o ajuste «Trailer automático» da página: desligado (como está na conta do dono), não há prévia; fica a miniatura e OK abre a tela cheia.
- LG, Android e .tpk: a fonte tocável é a do título (Apple, IMDb, Trailerio), não a de cada cartão; só o 1º vídeo tem prévia e tela cheia no app. Nos outros fica a arte, sem aviso, e OK segue o caminho de sempre da página (navegador na LG). No .wgt cada cartão toca o próprio YouTube.
- A miniatura do YouTube traz texto da arte (logo, selo do canal); é a regra «Trailers: a miniatura do vídeo em foco».
- Música: o serviço de trilhas responde `vazio` para temporadas de série (Ruptura, Game of Thrones) e tem filmes (Batman: 14 faixas); a seção só aparece com álbum. Provado com o filme. Sem crédito «℗» (o serviço não manda).
- Música no Mac: prévia não toca (sem backend de áudio no Mac); fica o estado parado e o modal só com Salvar. Tocar, Pausar e Aleatório pedem conferência na TV.
- Ícones novos do Lucide 1.48.0: skip-back, list-music, copy-plus (tools/icones-lucide.sh). Selo «Ouça no Apple Music» em deploy/app/art/marcas/apple-music-ouca.png (pacote do estudo).
- Resenhas · Útil e Escrever resenha: as duas escrevem na conta do Trakt (curtir comentário, publicar resenha); o app não tem esse caminho. Ficam visíveis e focáveis, OK sacode. Esperam o dono.
- Citações · Ver a cena: a fala do Wikiquote não diz o episódio; OK abre a fala no leitor (x22br) até haver a cena. Salvar fala não tem onde guardar nem onde ver; OK sacode. Esperam o dono.
- Citações · fala em Inter 80/500 (a prancha usa Newsreader; o app não troca família de fonte). Fala longa cai para 40 em até 6 linhas.
- Resenhas · data por extenso («26 de abril de 2022») e Detalhes idem («17 de fevereiro de 2022»; a prancha abrevia o mês). Situação usa a chave do app («Em exibição»; a prancha diz «Em andamento»).
- Detalhes · série: País e Classificação passaram a ser lidos do `/tv` (production_countries e content_ratings, BR > US > outro) em buffer próprio; a classificação do filme e o filtro do perfil infantil seguem como estavam. Duração média vem dos episódios do Cinemeta (fonte «Cinemeta»). CB-16 fica com o bloco Produção até o dono decidir CS-08.
- Ícone novo do Lucide 1.48.0: circle-user (autora da resenha).
- Menu «…»: as linhas são as do app (detmais.c), não as dez da prancha: «Reassistir do início» no lugar de «Assistir do começo»/«Rever do começo», e mais Mais assim, Não é para mim, Assistir Juntos, Travar série e Escrever no celular, que rolam abaixo da décima. O estilo atual sai com o nome do ajuste («Vitrine»; a prancha diz «Cinema»).
- Carrossel (CB-23/24): o relógio continua escondido no cartão e volta quando ele estica (decisão do dono de 04/10/2026, `detail_relogio_oculto`); a prancha o mostra dentro da janela («assumido», pendência do pacote). O véu do cartão é o do carrossel (canto de baixo à esquerda), não os dois véus do Hero.
- Música do Sobre no filme na ordem dos créditos do TMDB (Benjamin Wallfisch, Hans Zimmer); a prancha põe Zimmer primeiro.
- Fonte de público de pipoca (5ª fonte de CF-03) depende do dado: Blade Runner traz 4 fontes.
- Elenco sem «N episódios»: o app não tem episódios por ator.
- Logo com folga no arquivo (ex.: The Mentalist, aspecto 2,5) sai pequeno no cabeçalho, como já sai no hero.
- Logo do cabeçalho: mesma caixa (altura 36, contain em 356); a prancha usou um
  arquivo de logo com folga interna, por isso lá parece menor (188×30 × 217×36).
- Tokens `$motion-dwell-ms`, `-preview-wait-ms`, `-menu-rest-ms`, `-osd-ms` e
  `$accent-title` ainda sem o cabeçalho gerado: `#ifndef` com os mesmos valores
  em `cinemab.inc` até a curadoria levar à lib.
