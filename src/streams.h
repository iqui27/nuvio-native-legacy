// Escolha da fonte de reproducao.
//
// Duas coisas moram aqui: a REGRA de qual stream tocar quando ninguem escolhe,
// e a FOLHA que lista as fontes quando o usuario quer escolher na mao.
//
// A regra vem do dono, e a ordem importa: MP4 em 4K com Dolby Vision primeiro;
// nao havendo, o primeiro da lista. "Automatico" nunca deve travar por falta do
// preferido — um app que abre a lista de fontes toda vez que o melhor formato
// falta transfere ao usuario um trabalho que e da maquina.
//
// Lista real dos addons. Resposta vazia permanece vazia, sem fontes de exemplo.
#ifndef NV_STREAMS_H
#define NV_STREAMS_H
#include <SDL2/SDL.h>
#include <stdint.h>
#include <strings.h>
#include "streamfit.h"
#include "redemarca.h"
#include "mediaurl.h"
#include "fontefalha.h"
#include "fontefiltro.h"
#include "farolacao_fonte.h"

// A lista cresce conforme a resposta dos addons; a UI virtualiza as linhas.

enum {
  STREAM_USENET_NENHUMA,
  STREAM_USENET_GENERICA,
  STREAM_USENET_TORBOX,
  STREAM_USENET_NZBDAV,
  STREAM_USENET_ALTMOUNT,
  STREAM_USENET_STREMTHRU
};

typedef struct Stream {
  char rotulo[192];     // Nome curto da fonte
  char canalVariante[80]; // Provider channel ID, for successful live variant recall.
  char provedor[96];
  // Origem real da instancia do addon, sem URL/token nem inferencia pelo nome.
  char addonChave[FONTEFALHA_CHAVE];
  int addonOrdem;
  // 0 = URL do addon; servico nativo + 1 quando resolvida pelo failover.
  int debridServico;
  int urlP2P; // provenance da resolucao manual; nao e servico de debrid
  uint64_t addonIdentidade; /* Installation identity; survives cache and list reorder. */
  int appResolvido; /* URL obtained by the app; never confused with an addon HTTP link. */
  // 1024 e nao 512. MEDIDO: os links de reproducao do AIOStreams tem 525 a 547
  // caracteres (dois segmentos assinados), e com 512 TODOS eram cortados em
  // silencio. O servidor entao respondia com um MP4 de aviso de 120s que TOCA
  // NORMALMENTE — o app parecia funcionar e mostrava o cartao de erro. Nao ha
  // erro para detectar nesse caminho, so o tamanho do campo.
  // Complete signed URL; storage follows the lifetime of each list/value copy.
  char url[NV_MEDIA_URL_MAX];
  int  altura;          // 2160, 1080, 720...
  int  dolbyVision;
  int  dolbyAtmos;
  // AV1: so consultado pela tabela de pontuacao da VIDAA (streams.c, pontos())
  // — a Hisense nao decodifica AV1 (nem hardware nem software no navegador
  // dela). Detectado direto no texto do stream em stream_parse.c, do MESMO
  // jeito que dolbyVision/mp4 logo abaixo (nao a partir de badges_detectar).
  int  av1;
  uint64_t badges;     // classificados uma vez, nunca regex no desenho
  int  mp4;             // 1 = MP4 progressivo; 0 = HLS ou outro
  long tamanhoMB;       // 0 quando desconhecido
  // Per-file bytes declared by behaviorHints.videoSize, without rounding or
  // text/season-pack heuristics. 0 = no trustworthy exact-size provenance.
  // https://github.com/Stremio/stremio-addon-sdk/blob/master/docs/api/responses/stream.md
  uint64_t tamanhoBytes;
  // Idiomas declarados pelo addon para ESTA fonte. CSV limitado, sem inferir
  // faixas pelo nome do arquivo nem sondar o video; vazio = nao informado.
  // Legendas anexadas pelo addon tambem contam, sem afirmar que sao embutidas.
  char audioIdiomas[512];
  char legendaIdiomas[512];
  // Audio language codes named only by the release text (title/description/
  // filename), never by provider, headers or URL. Matching only: playback
  // tracks keep audioIdiomas. Empty when any audio field was declared.
  char audioTexto[64];
  // Label hints, used when declared audio is absent: audio evidence for the
  // chip/filter and the same inferred row. Not verified tracks: never feed
  // playback selection or the declared metadata rows.
  char audioRotulos[512];
  // Metadados canonicos para as exclusoes compartilhadas. Independentes dos
  // badges importados e do tamanho exato exigido pelo StreamFit.
  FonteFiltroDados filtro;
  int filtroLido;       // 1 = classificado pelo parser; 0 = origem sintetica
  char descricao[2048];
  char arquivo[1024];
  // 1 = `arquivo` veio de um campo filename (behaviorHints/clientResolve/raw),
  // 0 = do torrentName ou vazio. So o primeiro escolhe o arquivo do pacote no
  // debrid (debrid_dica_fonte, 2.0.9): o nome do torrent nao e o de arquivo nenhum.
  int arquivoReal;
  char container[24]; // declared original container, never reused for transformed output
  // O QUE O ADDON DECLARA COMO "a mesma fonte" entre episodios:
  // behaviorHints.bingeGroup, a convencao do Stremio. Quem manda o campo
  // resolve o casamento entre episodios SEM heuristica nenhuma — e o proprio
  // addon dizendo "este stream e o mesmo daquele". Vazio e o normal: muitos
  // addons nao mandam, e fontepref.c cai na assinatura de audio quando falta.
  //
  // 128 e folga sobre o que a convencao produz ("torrentio|1080p",
  // "mediafusion|<servico>|<qualidade>"): sao rotulos de agrupamento, nao
  // texto livre. Cortado dos dois lados igual continua casando, pelo mesmo
  // motivo de FONTEPREF_TRILHA.
  char bingeGroup[128];
  // behaviorHints.videoHash (hash do OpenSubtitles) quando o addon de fonte
  // manda; vai para a busca de legendas como extra do Stremio (#201).
  char videoHash[24];
  // Stream SEM url, so com o hash do torrent (Torrentio/Comet sem debrid na
  // URL). So entra na lista quando debrid_ativo(); a url e preenchida na
  // verificacao, por debrid_resolver.
  char infoHash[48];
  int  fileIdx;         // -1 quando o addon nao disse
  // Quantos semeiam o torrent, lido do texto do addon ("👤 12" no Torrentio).
  // So vale com temSemeadores: zero lido e zero desconhecido sao coisas
  // diferentes, e "0 seeds" e justamente o aviso que importa.
  int  semeadores, temSemeadores;
  // "sources" do stream (Stremio): trackers e nos DHT do torrent, UMA entrada
  // por linha ("tracker:udp://...", "dht:<hash>"). So serve ao P2P
  // experimental (p2p.c), que os repassa ao servidor de streaming. 640 cobre
  // uma dezena de trackers; o excedente e cortado numa entrada inteira.
  char fontes[640];
  // CABECALHOS QUE O ADDON EXIGE, de behaviorHints.proxyHeaders.request, uma
  // linha "Nome: valor" por cabecalho (o mesmo formato que rede.h aceita).
  //
  // Nao e enfeite: medido em 17/09 contra o addon do relato #, o CDN responde
  // 403 sem Referer/Origin/User-Agent e 200 com eles. Ate aqui o parser entrava
  // em behaviorHints so para pegar o bingeGroup e jogava o resto fora, entao
  // TODO addon que depende de Referer estava quebrado nos dois alvos.
  //
  // 512 cobre os tres cabecalhos da convencao com folga; addon que peca mais
  // que isso perde o excedente em vez de estourar.
  char cabecalhos[512];
  // O ADDON DIZ QUE A FONTE NAO ESTA EM CACHE NO DEBRID (o "P2P" do TorBox):
  // "⏳" do AIOStreams, "[TB download]"/"[RD download]" do Torrentio, "⬇" ou
  // "uncached" no nome/descricao. Abrir o link manda o servico BAIXAR, e o que
  // toca antes de terminar e um clipe de aviso de ~8 s (registros 1136, 2191,
  // 2501). Tambem recebe a negativa da consulta de debrid ja feita. A folha
  // poe estas no fim e o automatico as exclui; a escolha manual avisa que esta
  // baixando. Nao exclui nada: escolhida a dedo, toca como na 1.3.5.
  int  foraCache;
  // Pronta no debrid: declaracao positiva do addon ou resolucao nativa que
  // ja confirmou a disponibilidade. Zero tambem pode ser DESCONHECIDO; nao
  // inferir cache de URL direta, nome do provedor ou ausencia de foraCache.
  // So serve ao indicador/filtro da folha, nao a politica de reproducao.
  int  emCache;
  int conferencia;     // FA_*: actual probe result for this list, never inferred from a URL.
  // isCached:false tambem pode vir com URL direta ainda tocavel. A negativa
  // e visual: nao muda a elegibilidade operacional de foraCache. Uma consulta
  // nativa que confirme a disponibilidade limpa esta declaracao anterior.
  int  cacheNegado;
  // Uma resposta nativa pronta e mais recente que a negativa antiga do addon.
  // So atualiza a exibicao; nao limpa foraCache nem muda as tentativas.
  int  cacheNativo;
  // THE DEBRID ITSELF SAID NO (TorBox list check, the cache-only resolve, or
  // "downloading"). Only this keeps a link-less torrent out of auto-play: the
  // addon's word alone (foraCache) sends it to the cache-only resolve, as
  // NuvioTVSmart does (LG log 27/11/2026, AIO marked all 198 not cached).
  int  foraDebrid;
  // The TorBox list check already asked about this hash (never asks twice).
  int  cacheConsultado;
  // A SONDA VIU A URL RESPONDER PAGINA (HTML/JSON/texto) e nao video (2.0.2,
  // naovideo.h): linha de aviso do addon. A folha a mostra apagada ("Nao e
  // video") e o automatico a pula. Marcada na verificacao, nunca no parser.
  int  naoVideo;
  int  tsContinuo;     // Confirmed by the bounded live-source probe.
  int  notWebReady;     // behaviorHints: sem URL direta, so oferecer com P2P ativo
  // PACOTE DE SELOS ATIVO (selospacote.h): os filtros que casaram com esta
  // fonte, calculados UMA vez (quando a lista chega, ou quando o pacote muda;
  // `selosPacoteVer` != selospacote_versao() manda recalcular), nunca no
  // desenho. 16 = SELOS_MAX_CASADOS.
  unsigned short selosPacote[16];
  unsigned char  nSelosPacote;
  unsigned       selosPacoteVer;
  // O HASH DO TORRENT de uma fonte que JA VEM COM url (AIOStreams/MediaFusion
  // com debrid): `infoHash` acima fica vazio nelas de proposito (ele e o que
  // manda resolver no debrid local). So a lista de arquivos da fonte
  // (partes.h) le este: e um dos tres jeitos de achar o item no TorBox.
  char hashTorrent[48];
  char nzbUrl[2048]; // Metadado do addon. A URL de reproducao da ponte fica em url.
  int usenet;
  int usenetPonte;
} Stream;

static inline int stream_url_eh_nzb(const char *url) {
  const char *host, *caminho, *fim;
  if (!url) return 0;
  if (!strncasecmp(url, "https://", 8)) host = url + 8;
  else if (!strncasecmp(url, "http://", 7)) host = url + 7;
  else return 0;
  caminho = host + strcspn(host, "/?#");
  if (caminho == host || *caminho != '/') return 0;
  fim = caminho + strcspn(caminho, "?#");
  return fim - caminho >= 5 && !strncasecmp(fim - 4, ".nzb", 4);
}

static inline int stream_nzb_pendente(const Stream *s) {
  return (s->nzbUrl[0] && !s->url[0]) || stream_url_eh_nzb(s->url);
}

static inline int stream_usenet_sonda_s(const Stream *s) {
  return s && s->usenet ? 25 : 10;
}

// Parser sem rede: o chamador libera *saida. Retorna -1 se a alocacao falhar.
int stream_extrair(const char *json, const char *provedor, Stream **saida);
// 1 quando a URL e uma pagina canonica de video do YouTube (watch, youtu.be,
// shorts/embed/live), inclusive subdominios e youtube-nocookie.
int stream_youtube_url(const char *url);
// Reescreve qualquer forma aceita como watch canonico (sem parametros extras),
// para o handoff externo nunca levar query/fragmento fornecidos pelo addon.
int stream_youtube_canon(const char *url, char *dst, unsigned tam);
// Idiomas declarados para exibicao, sem rotulo. 0 = nenhum informado.
int stream_faixas_texto(const Stream *fonte, int legendas, char *saida, unsigned tam);
void stream_filtro_dados(const Stream *fonte, FonteFiltroDados *saida);
// Capture the requested resource type before publishing its sources. Filters
// apply only to movie/series; this scope survives resolution and failover.
void stream_filtro_tipo(const char *tipo);
void stream_filtro_atualizar(void);
int stream_filtro_permite(const Stream *fonte);
int stream_filtro_bloqueou(void);
void stream_definir_atual(int indice);
// Troca automática do mesmo VOD mantém os dados conhecidos da fonte anterior.
void stream_definir_atual_automatico(int indice);
// Fio da UI. A escolha atual confirma a faixa, a lembrada depende da fonte.
void stream_continuidade_audio(const char *idioma, int escolhidaAgora);
int stream_atual(void);
// Android saved-link resume has no selection in the source sheet. Keep its
// real Stream outside that list; only its exact playback URL may use it.
void stream_contexto_guardado(const Stream *fonte); // copies; NULL clears
const Stream *stream_fonte_reproducao(const char *url, const char *cabecalhos);
int stream_kbps(const Stream *s);
int stream_kbps_atual(void);   // declared kbps of stream_atual() (0 = unknown)
void stream_folha_contexto(const char *texto);
// Frase inteira na linha do contexto, sem o nome na frente; some na abertura
// seguinte e com qualquer stream_folha_contexto.
void stream_folha_aviso(const char *texto);
// O nome do conteudo da lista (titulo do filme ou da serie), para o titulo de
// cada linha no modo "Do Nuvio" ("Silo  Temporada 2 Episodio 5"). Chamar antes
// de stream_folha_abrir; vazio cai no nome do addon.
void stream_folha_nome(const char *nome);
// Indice no catalogo do conteudo da folha (-1: canal ou nenhum), para a logo
// do titulo no lugar do nome (Ajustes > Texto das fontes > Logo do titulo).
void stream_folha_item(int indice);
// A GERACAO DA FOLHA que quem abre fixou com a identidade dela (app.c: id,
// tipo, T/E). A escolha em "Arquivos desta fonte" a leva de volta
// (stream_partes_escolheu_marca) para ser conferida antes da entrega.
void stream_folha_marca(unsigned marca);
// Folha de um CANAL ao vivo: a resolucao e o codec saem do nome (UHD/FHD/HD/SD,
// H.265...) e entram no agrupamento e nos selos. Define tambem o contexto da
// busca ANTES da selecao: canais ignoram filtros e regras de filme/episodio.
// Toda busca nova deve repor o valor, inclusive ao voltar para VOD.
void stream_folha_canal(int sim);
// F05 V-19: a folha aberta pelo VOD da guia (geometria BUAiF 760 px sem sala,
// curvas VM13). Ligar ANTES de stream_folha_abrir; desliga sozinho quando a
// folha termina de fechar. A guia desenha o veu e o contexto por baixo.
// `complemento` (ja traduzido, ex. «termina às 21:58») vai depois do ponto.
void stream_folha_vod(int sim, const char *complemento);
int stream_folha_vod_ativa(void);
void stream_canal_enriquecer(Stream *s);
int stream_folha_recarregar(void);
// Abertura animada da folha (0..1): o player apaga o OSD por baixo dela.
float stream_folha_anim(void);
// Watch Together: a strip with each TV's ready state under the tabs. Set by
// juntosui; height 0 hides it.
extern float (*stream_folha_sala_h)(void);
extern void (*stream_folha_sala_desenhar)(float x, float y, float w, float a);

// Substitui a lista do titulo corrente. Chamar quando os addons responderem.
void stream_definir_lista(const Stream *lista, int n);
// Lista reaproveitada: conserva a idade da resposta original dos addons.
// O cache de metadados nao pode dar validade nova a um link assinado antigo.
void stream_definir_lista_idade(const Stream *lista, int n, Uint32 idade);
// ACRESCENTA as fontes de UM addon a lista corrente, sem substitui-la (#221):
// a busca publica cada addon que responde. Os indices de quem ja estava NAO
// mudam (a verificacao em curso, a fonte tocando, a preferida e as excluidas
// continuam valendo); a ORDEM DE EXIBICAO e por `ordemAddon` (o indice do
// addon na lista instalada) e, dentro dele, a ordem que o addon mandou — a
// mesma da lista inteira de antes. Com a folha aberta, o foco fica no mesmo
// cartao e a rolagem compensa as linhas que entraram acima dele.
void stream_lista_acrescentar(const Stream *lista, int n, int ordemAddon);
// No trabalhador, antes de publicar: pode carregar o motor P2P do pacote.
void stream_preparar_dica_p2p(const Stream *lista, int n);
// O addon (ordemAddon) de cada fonte, como entrou; 0 na lista inteira.
int  stream_ordem_addon(int i);
// A escolha automatica ja pode sair com a lista parcial? Ver
// fonteauto_pode_decidir. `preferida` e o indice da lembrada nesta lista (-1).
// `instantaneo` (#202): "Espera pelos add-ons" = Instantaneo.
int  stream_auto_pode_decidir(int preferida, int prefPendente, int prazoPassou, int instantaneo);
// 1 = o add-on `nome` esta dentro de "Fontes do auto-play" (fonteregra).
int  stream_addon_no_escopo(const char *nome);
// REGRAS DE AUTO-PLAY (#202, fonteregra.h): o grupo da fonte i (-1 = fora,
// 0..3 = ordem) e se a ultima escolha so falhou por causa delas.
int  stream_grupo_regra(int i);
int  stream_regra_bloqueou(void);
// Candidatas que o automatico ainda pode tentar nesta lista (nao excluidas).
int  stream_n_candidatas(void);

// DE QUEM E A LISTA QUE ESTA EM MEMORIA — issue #101.
//
// Ate a 1.3.12 a lista aqui era global E ANONIMA: um vetor de fontes sem
// nenhum registro do episodio para o qual foi pedida. Quem a usava (a escolha
// automatica em app.c e a folha de fontes) so podia confiar que quem trocou de
// episodio tambem mandou refazer a busca. Bastava UM caminho nao mandar para o
// E6 reproduzir a fonte do E5 — sem erro nenhum no log, porque nao ha erro: a
// lista estava la, valida, do episodio errado.
//
// O alvo e o mesmo id que vai aos addons ("tt1234567:temporada:episodio", ou o
// id do canal). stream_definir_alvo carimba o PROXIMO pedido; a lista que
// chegar herda o carimbo, porque quem publica (addons.c) nao conhece o alvo em
// que o app esta — ele conhece o dele, que pode ja estar obsoleto.
//
// stream_lista_do_alvo devolve 0 tambem quando a lista esta vazia ou sem
// carimbo: em duvida a resposta e "nao e sua", e o custo de errar para este
// lado e uma busca a mais.
void stream_definir_alvo(const char *id);
int  stream_lista_do_alvo(const char *id);
// Descarta a lista porque ela e de outro alvo. `porque` so entra no log.
void stream_invalidar(const char *porque);
struct AddonsConsulta;
// Availability means an offered video source, excluding known warning URLs.
int stream_fonte_disponivel(const Stream *fonte);
int stream_filme_consultar(const struct AddonsConsulta *consulta, const char *id,
                           int (*cancelado)(void *), void *ctx);
// -1 = no completed list owned by this movie, otherwise playable count (including zero).
int stream_filme_fontes(const char *id);
int  stream_n(void);
const Stream *stream_item(int i);
// Leituras de texto da fonte para a faixa "Vai tocar" (vaitocar.c): o idioma
// como a folha o mostra ("Dublado", "Dual áudio", "Legendado", NULL = nao
// sei) e a pergunta "o addon cita esta palavra?" (nome, descricao, arquivo).
const char *stream_idioma(const Stream *s);
int  stream_texto_tem(const Stream *s, const char *palavra);
// Fileira de selos do pacote ativo (ver selospacote.h) para fora da folha, como
// o cartao "Abrindo fonte" do player: padrao em cinza `tom`, colorido em pecas.
// `stream_selos_ha` diz se ha o que desenhar (a resolucao entra); 0 de largura
// = nada, e quem chama usa a mascara de badges.h.
int   stream_selos_ha(const Stream *s);
float stream_selos_fileira(const Stream *s, float x, float y, float maxW, float h, float tom, float a);
// A mesma fileira para o que esta TOCANDO (OSD do player): o pacote ativo casado
// com `texto`, os formatos medidos pelo pipeline ("4K Dolby Vision Dolby Atmos").
// `medir` = so a largura. 0 = o pacote nao casou nada.
float stream_selos_medidos(const char *texto, float x, float y, float maxW, float h, float tom,
                           float a, int medir);

// Indice do stream que o modo automatico escolhe, ou -1 se a lista esta vazia.
int  stream_automatico(void);
// Primeira candidata da MESMA fila usada pelo Play, sem conferir URLs.
int  stream_play_candidata(void);
// A próxima alternativa preserva corte, altura, Dolby Vision e HDR conhecidos.
// Dados ausentes não justificam encurtar o prazo de abertura (#202).
int  stream_proxima_sem_perda(int atual);
int  stream_proxima_mesma(int atual);
// Rede fraca: ha na fila uma fonte mais leve que a atual, da mesma versao, com
// taxa conhecida ate `tetoKbps` e, se `surround`, com 5.1 ou mais declarado? O
// teto vale tambem para o pedido seguinte (origemCurta -3, curta 3): a maior que
// cabe vem primeiro, e so depois dela a ordem da rede lenta.
int  stream_tem_leve(const FonteFalhaSessao *sessao, unsigned lista, int atual, int tetoKbps, int surround);
// A rota conferida ainda e leve (mesma regra e teto de stream_tem_leve)?
int stream_troca_leve(unsigned lista, int origem, int destino);
// Revalidar a rota após a sonda e antes de a UI consumir o índice.
int stream_troca_sem_perda(unsigned lista, int origem, int destino);
// Primeira VOD nao tentada na ordem do addon, inclusive antes da atual.
// Pula a atual e as ja falhadas; leitura protegida contra troca de lista.
int  stream_proxima_vod(int atual);
// `tocando` veio do link guardado e nao tem indice. Diz se a lista tem outro
// arquivo que o automatico pode abrir; *gemea = a linha do mesmo arquivo, ou -1.
// As copias que nao se distinguem dela saem do automatico nesta lista.
int  stream_outra_vod(const Stream *tocando, int *gemea);
int  stream_incompativel(int indice);
// Confere a proxima da ordem do addon fora do fio de desenho; -1 se acabou.
// Devolve tambem quantas candidatas consumiram o orcamento (se nao NULL).
int  stream_verificar_proxima_vod(int atual, int tentativas, int *conferidas);
// Politica por reproducao; so o worker altera a sua copia da sessao. Nunca
// grava URL/exclusoes na lista antes de o consumidor validar as geracoes.
// Um arquivo adiado por parecer outra obra nao conta: o filme ainda toca.
int stream_falha_tem_proxima(const FonteFalhaSessao *sessao, unsigned lista);
// Com a fonte atual ja perdida, o arquivo adiado tambem serve.
int stream_falha_tem_saida(const FonteFalhaSessao *sessao, unsigned lista);
// A fonte `atual` falhou e a fila so tem outro corte? Nao gasta cota. `sessao`
// NULL = troca comum; o teto de tentativas dela fica com quem chama.
int stream_resta_outro_corte(const FonteFalhaSessao *sessao, unsigned lista, int atual);
// O mesmo na troca comum, com add-ons ainda por responder: cabe esperar por eles.
int stream_outro_corte_por_ora(unsigned lista, int atual);
// `destino` e de outro corte que `origem` (o guardado, quando ela e a atual)?
int stream_troca_de_corte(int origem, int destino);
// Mesmo critério do prazo de abertura, sobre a rota efetiva da política.
int stream_falha_proxima_sem_perda(const FonteFalhaSessao *sessao, unsigned lista);
int stream_falha_proxima_mesma(const FonteFalhaSessao *sessao, unsigned lista);
// Prévia da primeira rota na lista incompleta, sem I/O nem reserva de link.
// A sessão recém-criada é descartável: a política pode avançar a fase dela.
// A posição é o índice físico da fonte. A qualidade só é liberada quando
// o teto e as condições de estabilidade permitem. As respostas e a ordem
// configurada ainda precisam ser avaliadas pelo roteador antes da abertura.
int stream_falha_previa_parcial(FonteFalhaSessao *sessao, unsigned geracao,
                                int *indice, int *servico, int *qualidade);
int stream_falha_verificar(FonteFalhaSessao *sessao, unsigned lista, int escolhida,
                           int (*cancelado)(void *), void *ctx,
                           int *indice, int *servico, char *url, unsigned tam);
// origemCurta = índice na lista do pedido, ou -1 para o fluxo normal.
// FONTE_LEVE_SO: o filme segue tocando, entao so as leves entram na fila.
#define FONTE_LEVE_SO (-4)
int stream_falha_verificar_pedido(FonteFalhaSessao *sessao, unsigned lista, int escolhida,
                                  int (*cancelado)(void *), void *ctx,
                                  int *indice, int *servico, char *url, unsigned tam, int origemCurta);
int stream_falha_aplicar(int indice, unsigned lista, int servico, const char *url);
int stream_falha_aplicar_sessao(int indice, unsigned lista, int servico, const char *url, uint64_t sessao);
// Semeia a sessao com a fonte manual ja resolvida (folha); evita que o
// failover repita a mesma URL e conta a tentativa no orcamento da politica.
int stream_falha_semear_manual(FonteFalhaSessao *sessao, int indice,
                              unsigned lista, const char *url);
// Renova somente a rota ja escolhida, sem reservar outra tentativa na
// politica. O consumidor aceita e publica a URL depois de validar o alvo.
// Fresh, independent addon query for the same VOD file; never replaces the list.
struct AddonsConsulta;
int stream_vod_renovar(const struct AddonsConsulta *consulta, const char *id, const char *tipo,
                       int indice, unsigned lista, int (*cancelado)(void *), void *ctx,
                       Stream *saida);
int stream_vod_renovada_aplicar(int indice, unsigned lista, const Stream *fonte, uint64_t sessao);
int stream_falha_renovar(int indice, unsigned lista, int servico,
                         int (*cancelado)(void *), void *ctx, char *url, unsigned tam);
// Tira do automatico a fonte e as linhas com o mesmo arquivo (outro add-on).
// sim = 0 devolve as duas ao automatico.
int stream_automatico_recusar_arquivo(int indice, int sim);
void stream_falha_identidade(const Stream *fonte, char *dst, unsigned tam);
// Lista de outro episodio: construir na UI, onde as preferencias estao
// estaveis. O snapshot possui sua lista/fila/credenciais/politica e nunca
// instala a lista nem altera exclusoes da reproducao atual.
typedef struct StreamPreparo StreamPreparo;
StreamPreparo *stream_preparo_criar(const Stream *fontes, int n, int preferida);
// Usa somente o runtime comprovado deste alvo para StreamFit; nunca herda
// a duracao da reproducao em andamento. Sem alvo, a duracao e desconhecida.
StreamPreparo *stream_preparo_criar_alvo(const Stream *fontes, int n, int preferida, const char *alvo);
void stream_preparo_definir_episodio(StreamPreparo *preparo, int temporada, int episodio);
// A permissao para preparar pode continuar ligada ao trocar de Wi-Fi.
// No NDK, o contexto acompanha tambem a geracao opaca da rede padrao.
static inline uint64_t stream_preparo_rede(void) {
#if defined(__ANDROID__) || defined(NV_PREPARO_REDE_TESTE)
  return redemarca_atual();
#else
  return 0;
#endif
}
// Marca interna de preferencias, credenciais e rede. Nunca publicar.
uint64_t stream_preparo_config_atual(void);
int stream_preparo_contexto_atual(const StreamPreparo *preparo);
// BLOQUEIA no worker. 1 = fonte pronta, 0 = esgotou, -1 = cancelado.
// `politica` recebe ownership da sessao (NULL sem failover); seus indices
// pertencem a stream_preparo_lista. Fonte/indice so saem quando serve.
int stream_preparo_resolver(StreamPreparo *preparo, int (*cancelado)(void *), void *ctx,
                            Stream *fonte, int *indice, FonteFalhaSessao **politica);
int stream_preparo_renovar(StreamPreparo *preparo, int indice, int (*cancelado)(void *),
                           void *ctx, Stream *fonte);
// Devolve ao snapshot a mesma politica ja gasta depois de uma falha nativa.
// O resolver seguinte continua pares/URLs/limites sem recomecar a escolha.
int stream_preparo_continuar(StreamPreparo *preparo, FonteFalhaSessao **politica);
FonteFalhaSessao *stream_preparo_tomar_politica(StreamPreparo *preparo);
const Stream *stream_preparo_lista(const StreamPreparo *preparo, int *n);
Stream *stream_preparo_tomar_lista(StreamPreparo *preparo, int *n);
void stream_preparo_liberar(StreamPreparo *preparo);
// A fonte `i` pode ser seguida pela memoria do AUTOMATICO (fontepref): nao
// excluida, nao aviso do addon, nao barrada pelas regras do dono e, na LG,
// nunca um nao-MP4 no lugar do MP4 da mesma resolucao. Resolucao nao conta
// (dono, 16/10: a fonte que ja tocou manda; uma "4K" de IA nao a tira); na
// mesma resolucao, uma release com evidencia claramente maior ainda vence
// (Code Geass). A manual nao passa por aqui.
// Zerar uma vez por chamada síncrona de seleção, com a lista estável. A
// referência só evita recalcular a vencedora. Cada fonte mantém seus vetos.
typedef struct { int calculada, indice; unsigned geracao, revisao; } StreamGrupoReferencia;
int  stream_grupo_sem_perda(int i, int forte, StreamGrupoReferencia *ref);
// Após casar a fonte que tocou, preservar 4K comprovado no Próximo automático.
int  stream_proximo_automatico(int grupo, StreamGrupoReferencia *ref);
// O mesmo sem as regras de auto-play (#202): canal ao vivo.
int  stream_automatico_canal(void);
// Exclui uma candidata que ja foi entregue ao player e travou no pipeline.
// A exclusao vale so para a lista atual; uma resposta nova limpa a memoria.
// 1 = a fonte `indice` existe e ainda nao foi descartada pelo automatico nesta lista.
int  stream_automatico_disponivel(int indice);
// O player nao conseguiu abrir a fonte; so VOD, nao canais nem simples sonda.
void stream_vod_falhou(int indice);
void stream_vod_tocou(int indice);
// Prova recente de reproducao (streams.c): so no Android, onde foi medida.
#ifndef NV_PROVA_RECENTE
#ifdef NV_ANDROID
#define NV_PROVA_RECENTE 1
#else
#define NV_PROVA_RECENTE 0
#endif
#endif
#if NV_PROVA_RECENTE
void stream_prova_renovar(int indice);   // a fonte segue tocando agora
void stream_prova_esquecer(void);        // ela falhou ou foi largada
#endif
long stream_vod_falhou_ha(int indice);
int  stream_automatico_excluir(int indice);
int  stream_automatico_excluida(int indice); // Current-list retry exclusion.
void stream_automatico_readmitir(int indice);
// A warning clip ends this provider's attempts for the current list.
int  stream_automatico_excluir_aviso(int indice);
// Exclui tambem as IRMAS da candidata (mesmo addon e mesmo rotulo), mas so
// quando sobra outra candidata: quando o player nao conectou numa, as outras
// costumam falhar igual.
int  stream_automatico_excluir_irmas(int indice);

// A FONTE LEMBRADA DESTE TITULO, quando ela existe nesta lista. Quem decide
// qual e (provedor + trilha de audio) e fontepref.c; aqui ela e um indice que
// stream_primeira_boa poe NA FRENTE da fila de verificacao, e que a folha
// marca na tela. -1 desliga.
//
// Nao substitui stream_automatico(): a preferida e uma CANDIDATA, verificada
// como as outras. Sumiu da lista, ou o link nao resolve, e a pontuacao assume
// sem que ninguem precise escolher nada.
//
// A lista nova zera isto (stream_definir_lista): indice da lista de ontem
// aponta para outra fonte hoje.
void stream_preferir(int indice);
int  stream_preferida(void);

// Ha quantos ms a lista chegou. Os links de reproducao dos servicos de debrid
// sao ASSINADOS E EXPIRAM: usar um link de minutos atras faz o servidor
// redirecionar para um video de aviso ("This playback link couldn't be
// verified", 120s, 720p) que TOCA NORMALMENTE — ou seja, falha parecendo
// sucesso. Renovar antes de reproduzir e o que evita isso.
Uint32 stream_idade_ms(void);

// Percorre as fontes na ordem da regra e devolve a primeira cujo link resolve
// para conteudo DE VERDADE, testando ate `tentativas`. -1 se nenhuma serve.
// BLOQUEIA — chamar de fio proprio.
//
// EM SERIE, UMA URL POR VEZ, e para na primeira que serve (issue #130): cada
// candidata conferida de debrid vira um arquivo na conta da pessoa. Com
// "Fonte automatica" em "Primeira da lista" `tentativas` vira 1 — so a fonte
// que vai tocar e conferida. As que falham saem da fila desta lista
// (stream_automatico_excluir) e nao sao conferidas de novo.
int  stream_primeira_boa(int tentativas);
int stream_primeira_boa_sessao(int tentativas, uint64_t sessao);
// Verifica exclusivamente uma unica candidata `indice` (modo manual seguindo
// Next / Play apos fim): nunca testa nem devolve outra release, e recusa
// "Do addon" (prioridade 3). Devolve `indice` se servir, ou -1.
int stream_verificar_indice_sessao(int indice, uint64_t sessao);
// TOCAR ENQUANTO CONFERE (fonteantecipa.h): o indice da candidata que o player
// ja pode abrir enquanto a conferencia dela roda, e o estado (FA_*). -1 = nada.
int  stream_antecipada(int *estado);
// Shared presentation state: checking overrides cache, a failed probe stays failed.
int stream_fonte_estado(int indice);
// Ate `max` URLs (256 bytes cada; so o host importa) das primeiras fontes que o
// automatico tentaria, para aquecer.c abrir a conexao antes. Nunca resolve nada.
int  stream_urls_para_aquecer(char dst[][256], int max);
// Conferencia de uma URL avulsa, sem lista (bloqueia; chamar de fio proprio).
int  stream_url_serve(const char *url, const char *cabecalhos);
int  stream_url_serve_prazo(const char *url, const char *cabecalhos, int prazoS);
// Ganchos do endereco final (cdnlink.h): quando a verificacao (ou
// stream_url_serve) resolve uma URL que serve, chama isto com a original e o
// endereco final, para o .tpk entregar o link do CDN ao player sem pedir de
// novo. NULL fora do .tpk (o tpk.c liga) e nos testes.
extern void (*stream_cdn_lembrar)(const char *orig, const char *final, const char *cabecalhos, uint64_t sessao);
extern int (*stream_cdn_resolvido)(const char *orig, char *host, unsigned hostTam);
// A source focused 1 s in the source list (2.0.9, owner 18/11): once per focused row.
// app.c sets it (the early TorBox lookup, tbabrir.h); NULL in the tests.
extern void (*stream_foco_demorado)(const Stream *s);

// 1 quando o texto da fonte diz "fora de cache" (ver Stream.foraCache).
// Publica para o parser e o teste; a lista ja vem com o campo preenchido.
int  stream_texto_fora_de_cache(const char *texto);

// A PONTUACAO DA FONTE AUTOMATICA (modo "Melhor fonte") e o teto de
// "Qualidade maxima", para quem precisa ordenar uma lista que NAO e a do
// titulo aberto: o teste de velocidade do diagnostico mede primeiro a fonte
// que o automatico escolheria, com a mesma regra, sem copia-la.
long stream_pontos(const Stream *s);
// A fonte e MP4: s->mp4 (o addon disse), ".mp4" na URL ou ".mp4" no rotulo.
// UMA resposta para o cartao (MP4/MKV) e para o anuncio ao video
// (video_definir_mp4), que decide se a tela/sonda do Dolby Vision em MKV entra.
int  stream_e_mp4(const Stream *s);
// TV (Fluxo 11): as marcas de formato numa fileira (devolve a largura) e "4K HDR10".
float stream_marcas_fileira(const Stream *s, float x, float yc, float cap, float max, int res, float f, float a);
void  stream_qualidade_texto(const Stream *s, char *b, size_t n);
// R9b: o que a tela mostra (1/0; -1 = desconhecido, o padrao, nao penaliza).
void stream_definir_tela(int hdr, int dv);
/* Observed hardware capability, -1 when the backend has not reported it. */
void stream_capacidades(int *hdr,int *dv,int *hevc,int *av1);
void stream_decoder4k(int out[4]);   // hevc,avc,vp9,av1 — 1 sim, 0 nao, -1 desconhecido
// Android: -1 desconhecido, 0 sem decoder 3840x2160, 1 suportado. Nao filtra a folha manual.
void stream_definir_decoder4k(int hevc, int avc, int vp9, int av1);
// Effective playback support: decode, conversion or passthrough. -1 unknown.
void stream_definir_audio_capacidades(int truehd, int dts, int dtshd, int eac3, int ac3);
void stream_audio_capacidades(int *truehd, int *dts, int *dtshd, int *eac3, int *ac3);
int stream_incompat_padrao(int regra);
// Erro Media3 no automatico: nao repetir tamanho/codec nesta lista. `renderer`
// diz de onde veio o erro: 0 video, 1 audio, 2 desconhecido. Erros de audio
// (EAC3/AC4 sem suporte) nao bloqueiam codecs de video.
void stream_automatico_erro_decoder(int indice, int codigo, int renderer);
int  stream_cabe_no_teto(const Stream *s);

// TORRENT SEM URL ESCOLHIDO A DEDO NA FOLHA. A escolha manual chamava
// player_definir_fonte(s->url) com a url VAZIA — e player_definir_fonte volta
// calado com url vazia: o player ficava em "carregando" para sempre. So o
// automatico passava por debrid_resolver (registros 1739, 2325: "fonte
// escolhida: Torrentio 1080p" e nenhuma linha "[video] URL" depois).
//
// BLOQUEIA (rede do debrid) — chamar de fio proprio. Resolve com
// debrid_resolver_escolhido, que PODE mandar o servico baixar um torrent fora
// de cache, porque quem escolheu foi a pessoa. `geracao` e a de
// stream_lista_geracao() no momento da escolha: lista trocada no meio devolve
// -1 sem gravar nada.
//   1  -> `url` pronta (e gravada na linha, para a proxima vez)
//   2  -> DEBRID_BAIXANDO: `servico` e `pct` dizem quem baixa e quanto falta
//   0  -> nao deu; -1 -> lista trocada
//   3  -> STREAM_P2P_FALHOU: o debrid nao resolveu (ou nao ha) e o servidor
//         P2P experimental (p2p.h) tambem nao; o motivo esta em p2p_ultimo_erro()
#define STREAM_P2P_FALHOU 3
unsigned stream_lista_geracao(void);
unsigned stream_lista_revisao(void);
// Quantos torrents SEM url (so infoHash) ha na lista: os que so o P2P ou o
// debrid tocam. Serve ao cartao "nenhuma fonte serve" dizer que ha P2P.
int  stream_qtd_torrents(void);
// Torrents descartados (sem debrid nem P2P) que o P2P deste pacote tocaria se
// ligado; 0 com debrid, P2P ligado ou sem P2P no pacote (#486).
int  stream_torrents_para_p2p(void);
int  stream_resolver_escolhida(int i, unsigned geracao, char *url, unsigned nu,
                               char *servico, unsigned ns, int *pct);

// CANAL AO VIVO: a primeira fonte da lista cuja PLAYLIST tem segmento, com as
// candidatas conferidas em paralelo. Existe porque a verificacao de filme
// (stream_primeira_boa) custa um rede_url_final de 10 s por candidata, e porque
// entregar a primeira sem conferir custava 12 s de watchdog POR FONTE MORTA —
// medido em quase dois minutos num canal com seis mortas. Ver a nota longa na
// definicao. Devolve -1 quando nenhuma respondeu com segmento.
int  stream_canal_primeira_viva(int tentativas);

// Classe da fonte que stream_canal_primeira_viva acabou de escolher:
// 1 = VIVA (playlist com segmento), 3 = MUDA (nao respondeu a tempo), 0 = nenhuma.
// Serve para o chamador dar prazo menor a quem ja provou estar ruim.
int  stream_canal_classe_escolhida(void);

// A proxima fonte a tentar depois de `atual`, na fila que a sonda montou
// (viva, incerta, muda, morta; teto antes de acima dele). -1 = acabou. Sem
// fila valida para a lista atual, a ordem do addon (atual + 1).
int  stream_canal_proxima(int atual);
// 1 quando a fonte `idx` merece o prazo cheio de abertura: viva, incerta, ou
// sonda que nao achou nenhuma viva (nao informou nada). 0 = muda/morta numa
// lista em que outras responderam, prazo curto.
int  stream_canal_prazo_longo(int idx);

// AUDIO FROM ANOTHER VERSION (audioextlista.h): this source as a candidate
// (declared languages, audio codec, channels, cache, size; `atual` stays 0),
// and its release label ("WEB-DL 1080p", "" unknown).
struct AudioExtEntradaS;
void stream_audioext_entrada(const Stream *s, struct AudioExtEntradaS *e);
void stream_audioext_versao(const Stream *s, char *out, unsigned tam);
// Etiquetas curtas do cartao de abertura (F11-19): "4K", "HDR10", "Atmos 5.1",
// "WEB-DL", "MKV". So o que a fonte declara. Devolve quantas escreveu em `out`.
#define STREAM_ETIQUETA 24
int stream_etiquetas(const Stream *s, char out[][STREAM_ETIQUETA], int max);
// The cut named in a version ("Extended", "Director's Cut", "IMAX"...), or NULL.
const char *stream_edicao(const Stream *s);
// 1 when two versions are likely different cuts (no name = theatrical).
int stream_outro_corte(const Stream *a, const Stream *b);
// 1 when the add-on declares this audio language for the version.
int stream_audio_tem(const Stream *s, const char *idioma);
// 1 when the list on hand belongs to the title/episode last asked for.
int stream_lista_do_alvo_atual(void);
// --- folha de fontes (a lista que sobe por cima do player/detalhe) ---
void stream_folha_abrir(void);
void stream_folha_servidor(int provider); // -1 all, 0 Plex, 1 Jellyfin, 2 Emby
/* Open the same Sources sheet for guide-channel choices without replacing
 * the playback source list. Publish rows through fontescanais.h. */
void stream_folha_canais_abrir(const char *titulo);
int stream_folha_canais_aberta(void);
void stream_folha_canais_fechar(void);
// Root feeds an actual movie/episode metadata runtime or measured media
// duration for this exact target. Never supply PLR_DUR_PADRAO, a season's
// total runtime or a guessed "45 minutes". 0/unknown clears provenance.
// Thread-safe; a sheet already open keeps its frozen duration/speed data.
// SF_DUR_METADATA and SF_DUR_MEDIA are stored apart; 0 clears only the one
// named, SF_DUR_DESCONHECIDA clears both. Media beats metadata of the target.
void stream_fit_duracao(const char *alvo, double segundos, StreamfitDuracao origem);
// Catalog runtime lookup used when the sheet opens and no pushed value
// exists for the target. Called on the UI thread with the exact target id;
// must answer 0 unless it can prove the runtime belongs to that id.
void stream_fit_fonte_metadados(double (*fonte)(const char *alvo));
// Frozen classification of an existing source while the sheet is open.
// Returns unknown without evidence. For UI, demand is an estimate, not a
// guarantee; the caller can display age, budget and diagnostic origin.
StreamfitClasse stream_fit_folha_estado(int indice, StreamfitResultado *saida);
// Medida de rede REAL do host de `s`, agora (cartao de "Abrindo fonte" expandido).
// 0 = sem medida: l1/l2 vazias.
int stream_fit_abrindo(const Stream *s, char *l1, size_t n1, char *l2, size_t n2);
int  stream_folha_aberta(void);
// DETALHES DA FONTE (#355): modal sobre a folha com o texto inteiro do addon.
// Abre com Info / AMARELA / I na linha em foco; enquanto aberta ela come o
// teclado (Voltar/OK fecham so ela).
int  stream_detalhe_aberto(void);
const char *stream_detalhe_texto(void);          // a descricao ja limpa (para testes)
int  stream_detalhe_tecla_abre(const SDL_Event *e);
// QUANTAS LINHAS A FOLHA MOSTRA AGORA — issue #132 ("so 1 fonte listada"). A
// folha lista a lista INTEIRA de stream_definir_lista; so os filtros que a
// pessoa liga NA PROPRIA FOLHA (provedor, "MP4") tiram linha. A verificacao do
// automatico, "Fonte automatica" (Melhor/Primeira da lista), as candidatas que
// falharam (stream_automatico_excluir) e a fonte fora de cache NAO escondem
// nada. tests/fontes_lista.sh prende isso; abrir a folha escreve a contagem no
// log ("[fonte] folha: N de M na lista"), para o proximo relato dizer onde caiu.
int  stream_folha_n(void);
// Current sheet positions: 0 hidden, positive visible. No playback.
void stream_inspecao_ordem(int *ranks,int capacidade);
#ifdef NV_SHOT_HOOKS
void stream_shot_folha(float *cartao, int *linhas, int *dobradas);   // capturas
void stream_shot_foco(int *indice, int *dobrada);   // capturas
#endif
void stream_folha_evento(const SDL_Event *e);
void stream_folha_atualizar(float dt, Uint32 agora);
void stream_folha_desenhar(Uint32 agora);
// Devolve 1 uma vez quando o usuario escolheu, com o indice em *escolhido.
int  stream_folha_escolheu(int *escolhido);
// Same explicit choice as OK in the source sheet; never resolves or plays here.
int  stream_escolher_indice(int indice);

// Captured at dispatch, so a delayed worker cannot adopt another profile's list.
int stream_canal_primeira_viva_sessao(int tentativas, uint64_t sessao);
// Capture a geracao da lista junto com a sessao, antes de enfileirar a sonda.
int stream_verificar_proxima_vod_sessao(int atualIdx, int tentativas, int *conferidas,
                                       uint64_t sessao, unsigned geracao);
// A geração vem do despacho do pedido. No prazo curto só sondar alternativas
// comprovadamente compatíveis, inclusive depois de uma sonda sem resposta.
// Voltar pode cancelar o pedido mesmo mantendo a lista e o perfil.
int stream_verificar_proxima_vod_pedido(int atualIdx, int tentativas, int *conferidas,
                                        uint64_t sessao, unsigned geracao, int curta,
                                        int (*cancelado)(void *), void *ctx);
// Retrato resumido para o diagnostico do Farol (src/farol.c, sem SDL).
// Qualquer ponteiro NULL e ignorado; campos desconhecidos ficam em -1.
void stream_farol_fatos(int *fonteDv, int *fonteHdr, int *fonteGBx10,
                        int *fonteMbps, int *fonteDebrid, int *temOutraFonte,
                        int *temFonteMenor, int *temFonteSemDv,
                        int *temFonteSemDts, int *tvHdr, int *tvDv,
                        int *vazaoMbps);
// Snapshot das fontes em ORDEM DE PREFERENCIA para as acoes de fonte do Farol
// (farolacao_fonte.h). A fonte atual entra sempre; as demais ate `max`-1.
// Devolve quantas linhas escreveu (0 = sem lista) e a geracao da lista.
int stream_farol_fontes(FarolFonteLinha *dst, int max, unsigned *geracao);
// O botão explícito "Próxima fonte" tem destino na lista manual do Farol?
int stream_farol_tem_proxima(void);
// O conserto automático só recebe alternativas que preservam a reprodução.
int stream_farol_fontes_auto(FarolFonteLinha *dst, int max, unsigned *geracao, int nivel);
// Pede a troca para `indice` SEM guardar preferencia (o Farol conserta, nao
// reescreve a escolha da pessoa): vale so se a lista ainda e a `geracao`.
// app.c consome com stream_farol_troca_escolheu no quadro seguinte.
int stream_farol_trocar(int indice, unsigned geracao);
int stream_farol_troca_escolheu(int *indice);
int stream_farol_troca_pendente(void);   // pedida e ainda nao consumida
// Series memory of the audio from another version: an add-on the person turned
// off for it (audioextaddons.h) is never picked.
void stream_audioext_filtro_addon(int (*fn)(const char *chave));
// A link the debrid service did not have ready (audio of another source):
// marked not cached in the list. 1 when the list had it.
int stream_marcar_fora_cache_url(const char *url);
// 1 when a source of the current list came from this add-on (Stream.addonChave).
int stream_lista_tem_addon(const char *chave);
// Bumps on any change of a source's state (cache, order): the audio pages
// rebuild on it.
unsigned stream_revisao(void);
#endif
