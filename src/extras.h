// O que as ABAS da tela de titulo mostram alem do elenco: nota do Trakt,
// comentarios do Trakt e titulos relacionados.
//
// Tudo isto ja existe no app web (renderExternalRatingsRow, a secao de
// comentarios e a aba "Mais como este"), e nenhum dos tres tinha fonte no port
// — por isso as abas caiam em "Sem informacao". Todos os pedidos falam com a
// api.trakt.tv por IMDb id, sem traducao de identificador no meio: o Trakt
// resolve "tt1234567" direto, e o TMDB nao.
#ifndef NV_EXTRAS_H
#define NV_EXTRAS_H
#include <stddef.h>
// Clear published detail/trailer data and invalidate its in-flight requests.
void extras_abrir_sessao(void);

#define EX_COMENT_MAX 8
#define EX_REL_MAX   12

// Pede tudo de um titulo. Nao bloqueia: dispara um fio. Repetir com o mesmo
// `imdb` nao refaz o pedido. `serie` decide entre /shows e /movies.
// `tmdbId` e o id do titulo no TMDB (0 quando nao se sabe). Serve so a COLECAO,
// que o TMDB expoe apenas por id proprio — nao ha caminho por IMDb.
void extras_pedir(const char *imdb, int serie, long tmdbId);

// Nota do Trakt em 0..100 (0 = ainda nao chegou ou nao existe) e quantos
// votaram. O web mostra a mesma nota que o mdbList devolve para "trakt".
int  extras_nota_trakt(void);
int  extras_votos_trakt(void);

// FONTES DE NOTA, na ordem em que o web as lista (renderExternalRatingsRow,
// metaDetailsScreen.js:3410). Todas menos IMDb e Trakt vem do mdbList, que
// precisa da chave do dono em art/mdblist.txt; sem o arquivo elas ficam em 0 e
// a fileira mostra so as duas que temos por conta propria.
//
// As quatro ultimas (usuarios do Metacritic, MyAnimeList, Roger Ebert e a nota
// agregada do MDBList) so sao pedidas quando a pessoa as liga na linha do
// titulo (ajustes_nota_titulo): cada fonte e um POST a mais, e ninguem paga
// quatro viagens por algo que nao vai ver. No FIM do enum de proposito — o
// indice e o do vetor de notas e o das marcas.
typedef enum {
  EX_TRAKT, EX_IMDB, EX_TMDB, EX_TOMATOES, EX_AUDIENCE, EX_METACRITIC,
  EX_LETTERBOXD, EX_METAUSER, EX_MAL, EX_EBERT, EX_MDBSCORE, EX_NFONTES
} ExFonte;

// Le art/mdblist.txt. Sem ele o modulo funciona com Trakt e IMDb apenas.
void extras_carregar(const char *dirArte);

// 1 quando existe chave do mdbList (conta ou art/mdblist.txt). A tela de
// Ajustes mostra so o estado — os caracteres nunca saem deste modulo.
int  extras_mdblist_tem_chave(void);

// Chave do mdblist vinda da CONTA. Mesmo motivo do TMDB: enquanto sair de
// art/mdblist.txt (que esta ate com modo 0600), o pacote distribui a chave de
// quem o montou. Uma string vazia restaura a chave do pacote.
void extras_definir_chave(const char *chave);

// Copia a chave EM VIGOR (conta ou pacote) para `dst`. Devolve 0 sem chave.
// As listas do MDBList (#762) sao um recurso de conta, como as notas: sem a
// chave nao ha o que pedir, entao quem monta o pedido precisa do valor.
int  extras_mdblist_chave(char *dst, unsigned n);

// Nota da fonte, CRUA multiplicada por 10 (o imdb vem com uma casa decimal e
// precisa caber em inteiro). 0 = nao ha. Divida por 10 e use
// extras_fonte_percentual() para saber se o resultado e "6.2" ou "66%".
int  extras_nota(int fonte);
int  extras_fonte_percentual(int fonte);
const char *extras_fonte_marca(int fonte);
// Caminho ABSOLUTO do arquivo de marca. Ver a nota em extras.c: relativo nao
// funciona porque o diretorio de trabalho do app nao e a pasta da arte.
const char *extras_caminho_marca(int fonte);
// Marca por NOME de arquivo, para as que nao sao fonte de nota (o wordmark do
// Trakt, "trakt_wordmark").
const char *extras_caminho_marca_nome(const char *nome);

// Comentarios: os mais curtidos primeiro, que e a ordem de `comments/likes`.
int  extras_n_comentarios(void);
const char *extras_comentario_usuario(int i);
const char *extras_comentario_texto(int i);
int  extras_comentario_curtidas(int i);
// Id do comentario no Trakt (0 quando nao veio): Util da leitura curte por ele.
long long extras_comentario_id(int i);
// Nota de QUEM COMENTOU (user_rating do Trakt), 0..10; 0 quando nao avaliou.
// A referencia mostra "10/10  17 curtidas" no rodape do cartao.
int  extras_comentario_nota(int i);
// ep selects the episode list; otherwise the title's comments.
const char *extras_comentario_data(int ep, int i);
int extras_comentario_spoiler(int ep, int i);
int extras_comentario_respostas(int ep, int i);
// Idioma do comentario ("en") quando difere do da interface; "" caso contrario.
const char *extras_comentario_lingua(int i);
const char *extras_comentario_ep_lingua(int i);

// COMENTARIOS DO EPISODIO, para o seletor "Série | Episódio" que a referencia
// mostra acima dos cartoes.
//
// Sao uma consulta SEPARADA no Trakt
// (/shows/<id>/seasons/<t>/episodes/<e>/comments/likes), nao um recorte da
// lista da serie — os dois conjuntos nao se cruzam. Feita SOB DEMANDA: uma
// viagem por episodio, e so quando o dono escolhe a aba "Episódio".
//
// `imdbSerie` aceita tanto "tt1234567" quanto o "tt1234567:2:4" que a lista de
// episodios usa; a parte depois do primeiro ':' e ignorada.
// temporada=episodio=0 opens the same paged feed for the whole title.
void extras_pedir_comentarios_ep(const char *imdbSerie, int temporada, int episodio);
int  extras_n_comentarios_ep(void);
// Paged episode feed. Appends in the worker; repeated near-end requests coalesce.
void extras_comentarios_ep_mais(void);
void extras_comentarios_ep_cancelar(void);
int extras_comentarios_ep_tem_mais(void);
int extras_comentarios_ep_tmdb(void);
// 1 enquanto a consulta esta em voo. Quem desenha usa isto para mostrar
// "carregando" em vez de "nao ha comentarios" — os dois estados sao a lista
// vazia, e confundi-los faz o episodio parecer sem comentario nenhum.
int  extras_comentarios_ep_carregando(void);

// 1 enquanto a busca de extras esta no ar. Quem desenha usa para mostrar
// esqueleto em vez de secao vazia.
int  extras_carregando(void);
const char *extras_comentario_ep_usuario(int i);
const char *extras_comentario_ep_texto(int i);
int  extras_comentario_ep_curtidas(int i);
int  extras_comentario_ep_nota(int i);
const char *extras_comentario_ep_data(int i);
int extras_comentario_ep_respostas(int i);
int extras_comentario_ep_spoiler(int i);
// Lazy episode cache, shared by the comments tab and the context panel.
int extras_comentarios_ep_do(const char *imdb, int temporada, int episodio);
typedef struct { int nota, votos, distribuicao[11]; } ExEpNotas;
void extras_notas_ep(ExEpNotas *saida);

// NOTAS POR EPISODIO, para o painel que o web mostra em SERIE no lugar dos
// cartoes (renderSeriesRatingsPanel, metaDetailsScreen.js:3843): uma fileira de
// temporadas e uma grade de pastilhas "E<n> / nota", coloridas por faixa.
//
// Vem de UMA chamada: /shows/<id>/seasons?extended=episodes,full devolve todas
// as temporadas com a nota de cada episodio junto. Pedir episodio a episodio
// seriam dezenas de chamadas para desenhar uma aba.
// 64 e nao 12: em par com CAT_TEMP_MAX (#79) — a aba de notas cortava South
// Park na T12 tambem.
#define EX_TEMP_MAX 64
#define EX_EP_MAX   30
int  extras_n_temporadas(void);
int  extras_temporada_numero(int t);
int  extras_n_eps(int t);
int  extras_ep_numero(int t, int i);
// Nota do episodio em DECIMOS (72 = 7.2); 0 = sem nota.
int  extras_ep_nota(int t, int i);
int  extras_ep_nota_trakt(int t, int i);
int  extras_ep_nota_tmdb(int t, int i);

// COLECAO (franquia) do filme, para a aba que o web chama pelo nome dela.
// Vem de /movie/<id> -> belongs_to_collection -> /collection/<id>. As partes
// trazem so o id do TMDB, entao abrir uma delas passa pelo mesmo caminho do
// credito de um ator (desc_pedir_titulo_tmdb).
#define EX_COL_MAX 12
// Cinema B: frase (tagline), roteiro, musica, orcamento e bilheteria (US$,
// 0 = o TMDB nao informa). Roteiro/musica/valores so do filme.
const char *extras_ficha_frase(void);
const char *extras_ficha_roteiro(void);
const char *extras_ficha_musica(void);
const char *extras_ficha_direcao(void);         // so serie: diretores dos creditos do TMDB
double      extras_ficha_orcamento(void);
double      extras_ficha_bilheteria(void);
const char *extras_colecao_nome(void);
// Book author (TMDB crew Novel/Book/Author), "" when unknown; and whether the
// collection row lists that author's adaptations (colecao_nome = the author).
const char *extras_livro_autor(void);
int  extras_colecao_do_autor(void);
int  extras_n_colecao(void);
const char *extras_colecao_titulo(int i);
const char *extras_colecao_ano(int i);
long extras_colecao_tmdb(int i);
// Arte e texto da colecao, para o mini card da pagina e a lista da saga. As
// partes ja vem na ORDEM DA SAGA (data de lancamento; sem data no fim). URLs
// absolutas do image.tmdb.org (poster w342, fundo w780), "" quando nao ha.
// Nota da parte em DECIMOS (71 = 7.1), 0 = sem nota.
const char *extras_colecao_capa(void);
const char *extras_colecao_fundo(void);
const char *extras_colecao_sinopse(void);
const char *extras_colecao_poster(int i);
const char *extras_colecao_sinopse_parte(int i);
const char *extras_colecao_frase_parte(int i);   // a frase do cartaz (tagline)
int  extras_colecao_nota(int i);
int  extras_colecao_min(int i);   // duracao em minutos; 0 = nao se sabe

// PRODUTORAS E REDES, para a fileira de logos da pagina de detalhe — no web e
// o renderCompanySections ("Production"/"Network"). Vem do corpo principal
// do /movie|tv/<id>: nenhuma viagem a mais. `rede` distingue NETWORK (so
// serie) de COMPANY, que e o tipo da fonte TMDB que o OK abre no vertudo.
// logo e URL absoluta (image.tmdb.org w185) e fica "" quando o logo e .svg —
// o pacote nao decoda svg; quem desenha cai no nome.
int         extras_n_estudios(void);
// IDIOMA ORIGINAL do titulo ("it", "ja", "en"...), ou "" quando nao se sabe.
// Sai do `original_language` do TMDB, no mesmo corpo que a ficha ja baixa.
// Serve ao ajuste "Áudio: Original" — ver linguas.h.
const char *extras_idioma_original(void);
const char *extras_titulo_original(void);

const char *extras_estudio_nome(int i);
const char *extras_estudio_logo(int i);
long        extras_estudio_tmdb(int i);
int         extras_estudio_rede(int i);

// EPISODIOS JA ASSISTIDOS, do Trakt (/shows/<id>/progress/watched). O card do
// episodio ganha uma mascara e um check quando o dono ja viu. Sem isto, quem
// acompanha uma serie nao tinha como saber onde parou olhando a lista.
int  extras_ep_visto(int temporada, int episodio);
// Resume % from a personal server for this episode (issue #617). 0 = none.
int  extras_ep_progresso(int temporada, int episodio);
// 1 apenas depois de receber o historico desta obra. Sem resposta nao inferir
// que todos os episodios estao por assistir.
int extras_progresso_pronto(void);
void extras_teste_progresso(const char *id, int vistos, int exibidos, int pt, int pe);
int extras_proximo_episodio(int *temporada, int *episodio);
// QUANTO DA SERIE JA FOI VISTO. Os dois contadores vem do TOPO da mesma
// resposta de /progress/watched que ja e baixada — zero pedido a mais. Devolve
// 0, sem escrever nada, enquanto o historico nao chegou ou quando a serie nao
// tem episodio exibido.
int extras_progresso_serie(int *vistosEp, int *exibidos);

// FICHA TECNICA do filme, para a secao "Detalhes do Filme".
//
// Tudo isto sai da MESMA chamada /movie/<id> que a colecao ja fazia — o corpo
// trazia status, runtime, release_date e os paises desde sempre, e o parse lia
// so belongs_to_collection e jogava o resto fora. Com
// `append_to_response=release_dates,videos` a mesma viagem passa a trazer
// tambem a classificacao etaria e os trailers. Nenhum pedido de rede novo.
//
// Vazio ("" ou 0) quando ainda nao chegou ou o TMDB nao tem o campo. Quem
// desenha deve OMITIR a linha nesse caso, nunca escrever um valor de reserva:
// ver a nota sobre a classificacao cravada em descoberta.c.
int extras_status_titulo(const char *imdb, char *dst, unsigned cap);
// 1 quando o estado carregado por extras_pedir pertence ao titulo informado.
int extras_do_titulo(const char *imdb, long tmdbId);
const char *extras_ficha_status(void);          // "Released", "Post Production"
int         extras_ficha_duracao(void);         // minutos; 0 = nao ha
const char *extras_ficha_paises(void);          // "United States of America, Canada"
const char *extras_ficha_classificacao(void);   // "R", "PG-13", "14"
const char *extras_ficha_classificacao_pais(void); // "BR", "US" ou "" (outro pais)
const char *extras_ficha_classificacao_serie(void); // content_ratings da serie ("16", "TV-MA")
const char *extras_ficha_digital(void);         // earliest announced digital release, ISO or empty
const char *extras_ficha_lancamento(void);      // "2026-01-15"
void extras_ficha_creditos(const char *id, char *criador, size_t nc, char *periodo, size_t np);

// TRAILERS. O id do YouTube, nome e miniatura saem do /movie/<id> ou /tv/<id>
// do TMDB (append_to_response=videos, include_video_language=<ui>,en,null);
// serie sem video na obra recua para a temporada mais recente. O card e focavel e OK abre o video no app
// nativo da plataforma: navegador do webOS (luna-send), aba do Tizen
// (window.open) ou browser do desktop (open).
#define EX_TRAILER_MAX 6
int         extras_n_trailers(void);
const char *extras_trailer_yt(int i);        // id do video ("dQw4w9WgXcQ")
void extras_trailer_audio_iso(char *dst);  // ISO de 2 letras do audio pedido ao trailer; "" no Original (so o TMDB sabe)
void extras_trailer_audio_idioma(char *dst, unsigned cap); // resolved preference, or "~" for this title's original
int extras_trailer_idioma_preferido(int i);  // 1 in the chosen non-English audio, -1 TMDB pending
const char *extras_trailer_nome(int i);      // "Official Trailer"
enum { EX_VIDEO_SEM_TIPO, EX_VIDEO_TRAILER, EX_VIDEO_TEASER };
int extras_trailer_metadados(int i, int *oficial, int *temporada);
// Ano de publicacao do video no TMDB (published_at); 0 quando nao veio.
int extras_trailer_ano(int i);
const char *extras_trailer_data(int i);   // "2022-01-18", ou "" sem data
// URL da miniatura. Previsivel a partir do id, sem chamada de API — e o mesmo
// caminho que o web usa (metaDetailsScreen.js:5728). Passe direto a tex_obter:
// o cache de texturas baixa e guarda qualquer URL sozinho.
const char *extras_trailer_miniatura(int i);
// Abre o trailer no app nativo (browser/YouTube). Sem retorno.
void        extras_trailer_abrir(int i);
#ifdef NV_TPK
int         extras_tpk_youtube_disponivel(void);
int         extras_tpk_youtube_resultado_disponivel(void);
int         extras_tpk_youtube_abrir_trailer(int i, int requestId);
int         extras_tpk_youtube_resultado(int requestId, int *accepted);
void        nv_tpk_youtube_registrar(void (*abrir)(const char *url));
void        nv_tpk_youtube_registrar_v2(void (*abrir)(const char *url, int requestId));
void        nv_tpk_youtube_result(int requestId, int accepted);
#endif
// Abre uma URL canonica do YouTube no app/navegador da plataforma. Devolve 1
// quando o pedido foi entregue fora; 0 quando esta plataforma nao tem saida.
int         extras_youtube_abrir_url(const char *url);

// Busca somente `videos` do TMDB para o trailer do hero. Esta fila e separada
// dos extras da pagina de detalhe: trocar o destaque nao limpa creditos,
// ficha ou trailers que outra tela ainda esta desenhando. O pedido e
// single-flight por IMDb e tem geracao, portanto uma resposta de um destaque
// antigo nunca e publicada no titulo novo.
void        extras_hero_trailer_pedir(const char *imdb, int serie, long tmdbId);
// Copia um id valido para `dst` somente quando a resposta completa pertence
// ao IMDb pedido. O snapshot sob trava evita que home combine n e ponteiro de
// duas geracoes durante uma troca A -> B -> A.
int         extras_hero_trailer_obter(const char *imdb, char *dst, unsigned cap);
// O mesmo pedido, para quem mostra a ficha: quantos trailers ha e quem dirigiu
// (os creditos vem no mesmo corpo). -1 enquanto a resposta nao chegou.
int         extras_hero_trailer_ficha(const char *imdb, char *direcao, unsigned cap);
int         extras_hero_trailer_idioma_preferido(const char *imdb);  // same, for the hero
#ifdef NUVIO_TRAILER_TEST
int         extras_hero_trailer_parse(const char *json, char *dst, unsigned cap);
void        extras_teste_certificacao_tmdb(const char *corpo, int serie, char *dst, size_t cap);
void        extras_teste_url_ficha(char *dst, unsigned cap, int serie, long id,
                                   const char *idioma, int trailers);
#endif

// AGENDA DA SERIE — quando sai o proximo episodio, e a situacao da serie.
//
// Sai do MESMO corpo /tv/<id> que ja trazia redes, "mais como este" e a lista
// de temporadas: `status`, `next_episode_to_air` e `last_episode_to_air`
// sempre estiveram la e eram descartados. NENHUM PEDIDO DE REDE NOVO na
// pagina de titulo — a mesma conta da ficha tecnica do filme, acima.
//
// Vazio quando nao chegou ou quando o TMDB nao tem o campo, e ai quem desenha
// OMITE a linha. Serie encerrada devolve `status` com data vazia: e o caso em
// que a interface diz "Série encerrada" em vez de uma data inventada.
//
// Estes campos tambem sao entregues a agenda.c, que os guarda por perfil — os
// acessores aqui existem para o teste e para quem quiser o dado cru da visita
// em curso.
const char *extras_agenda_status(void);       // "Returning Series", "Ended"
const char *extras_agenda_data(void);         // "2026-09-18"; "" = nao ha
const char *extras_agenda_data_ultimo(void);  // ultimo episodio que foi ao ar
const char *extras_agenda_nome_ep(void);
int         extras_agenda_temporada(void);
int         extras_agenda_episodio(void);

// Quantos episodios cada pessoa do elenco fez (Cinema B CB-07). O pedido e
// proprio (aggregate_credits), uma vez por serie; chamar por quadro nao custa.
// `_tem` = 1 quando a resposta chegou; a contagem e 0 para quem nao esta nela.
void extras_elenco_eps_pedir(const char *imdb, long tmdbId);
int  extras_elenco_eps_tem(void);
int  extras_elenco_eps(long pessoa, const char *nome);

// Titulos relacionados, para a aba "Mais como este".
int  extras_n_relacionados(void);
const char *extras_relacionado_titulo(int i);
const char *extras_relacionado_ano(int i);
const char *extras_relacionado_imdb(int i);
// Nota em decimos (TMDB ou Trakt); sinopse, fundo w1280 e ate 4 ids de genero so do TMDB.
int  extras_relacionado_nota(int i);
const char *extras_relacionado_sinopse(int i);
const char *extras_relacionado_fundo(int i);
int  extras_relacionado_genero(int i, int k);
// Poster do relacionado (URL). Vem de `extended=images` do Trakt, que devolve o
// caminho sem esquema — o https e acrescentado aqui.
const char *extras_trailer_data(int i);   // "2022-01-18", ou "" sem data
int  extras_relacionado_nota(int i);
const char *extras_relacionado_sinopse(int i);
const char *extras_relacionado_fundo(int i);
int  extras_relacionado_genero(int i, int k);
const char *extras_relacionado_poster(int i);
#ifdef NV_SHOT_HOOKS
// Publica, sem rede, o que o fio publicaria para `id`: temporadas, trailers e a
// contagem de episodios (vistos/exibidos), sem marcar episodio nenhum visto.
void extras_shot_titulo(const char *id, const int *numTemps, int nTemp, const char *const *trailers,
                        int nTr, int nVistos, int exibidos);
void extras_shot_notas_temporada(int temporada, const int *notas, int n);
void extras_shot_notas_temporada_tmdb(int temporada, const int *notas, int n);
void extras_shot_ficha(const char *id, const char *ficha);
// O corpo de /tv/<id>/aggregate_credits, como o fio de CB-07 o leria.
void extras_shot_elenco_eps(const char *id, const char *corpo);
void extras_shot_conteudo(const char *id, const char *comentarios, const char *const *miniaturas);
// Publica, sem rede, os comentarios do episodio T/E (o mesmo feed do fio).
void extras_shot_comentarios_ep(const char *imdb, int t, int e, const char *comentarios);
void extras_shot_relacionados(const char *const *titulo, const char *const *ano,
                              const char *const *poster, int n);
void extras_shot_relacionados_ids(const char *const *titulo, const char *const *ano,
                                  const char *const *poster, const char *const *imdb,
                                  int n);
// Ficha de FILME sem rede (Cinema B CF-04/12/19): o que o corpo /movie/<id>
// publicaria. Coleção, estúdios e créditos chegam pelos vetores; n = 0 limpa.
typedef struct {
  const char *paises, *cert, *certPais, *lanc, *idiomaOrig, *frase, *roteiro, *musica;
  double orcamento, bilheteria; int dur;
  const char *colNome, *colCapa, *colFundo, *colSinopse;
  int nCol; const char *const *colTitulo, *const *colAno, *const *colPoster, *const *colSinopseParte;
  const char *const *colFraseParte;
  const int *colNota, *colMin; const long *colTmdb;
  int nEst; const char *const *estNome, *const *estLogo; const long *estTmdb; const int *estRede;
  int nNotas; const int *notaFonte, *notaValor;   // valor como o fio guarda (EX_*)
} ExShotFilme;
void extras_shot_filme(const char *id, const ExShotFilme *f);
#endif


// RESUMO DE UM TITULO QUALQUER, para a extensao de informacoes do menu do
// cartaz (ctxinfo.c). NAO toca no estado da pagina de titulo (o menu abre
// tambem por cima dela): fio e cache proprios, por IMDb, o ultimo pedido
// vence. Ver a nota em extras.c. `semSinopse` = o titulo nao trouxe sinopse e
// vale a viagem ao TMDB pela do idioma da interface.
typedef struct {
  int  cru[EX_NFONTES];   // como extras_nota (cru x 10); 0 = nao ha
  int  duracao;           // minutos (filme) / do episodio (serie); 0 = nao ha
  char cert[12];          // classificacao do Trakt ("PG-13", "TV-MA")
  char status[32];        // situacao da serie no Trakt ("returning series")
  char sinopse[700];      // TMDB, no idioma da interface
  char sinopseEn[700];    // Trakt, em ingles (so quando a interface e ingles)
  int  pronto, carregando;
} ExResumo;
void extras_resumo_pedir(const char *imdb, int serie, int semSinopse);
// 1 quando ha alguma coisa (parcial ou completa) no cache para o titulo.
int  extras_resumo_obter(const char *imdb, ExResumo *saida);
// Escreve no cache sem rede (testes e capturas).
void extras_resumo_definir(const char *imdb, const ExResumo *r);

#endif
