// GUIA DE TV — a lista de canais organizada como guia, nao como grade de
// cartazes.
//
// O QUE E: linhas por categoria (a ordem em que o addon as declara), cada uma
// com os canais daquela categoria; em cada card, o programa QUE ESTA NO AR e o
// proximo, vindos da grade EPG (epg.c); um painel a direita com a descricao do
// canal e os tres programas seguintes. A primeira linha e "Favoritos", montada
// dos canais marcados — e a parte "personalizada" do pedido.
//
// DOIS MODOS, um modulo so:
//   - TELA: guia_abrir(), fundo opaco, voltar sai para a home.
//   - OVERLAY (o "mini guia", desde 25/09/2026): guia_overlay_abrir(), uma
//     FAIXA no rodape por cima do video em tela cheia — o canal no ar e dois
//     de cada lado, agora/a seguir. OK em outro canal troca; Azul abre o guia
//     completo com o canal encolhendo para o preview; some sozinha em 6 s.
//
// PAINEL DE CATEGORIAS: segurar CIMA ou BAIXO (~1,1 s) ou o chip
// "Categorias" do cabecalho abre uma gaveta com as secoes; nos 768 canais do
// FrostView, descer linha a linha ate "Canais Sportv" seria minutos de D-pad.
#ifndef NV_GUIA_H
#define NV_GUIA_H
#include <SDL2/SDL.h>
#include "catalogo.h"
#include "guiav5.h"
#include "epg.h"
#include "iptvfontes.h"
#include <stdint.h>
#include "gfx.h"   /* GfxRect de guia_logo_desenhar */

void guia_abrir(void);           // tela cheia
void guia_overlay_abrir(void);   // por cima do player (video continua atras)
int  guia_aberta(void);          // tela cheia em pe
int  guia_overlay_aberta(void);  // overlay em pe
int  guia_overlay_saindo(void);  // a faixa ja fechou e ainda apaga: siga desenhando
int  guia_overlay_texto_saindo(void);  // saindo e o texto da faixa ainda visivel
int  guia_visivel(void);         // qualquer um dos dois

// Foca o canal deste id se ele existir na lista. Usado pela home ("ver tudo"
// da fileira de canais ja abre no canal focado) e pelo player (o overlay abre
// no canal que esta tocando).
void guia_focar_id(const char *id);
void guia_reordenar(void); // presentation only; retain cached channels and focus
int guia_canal_esporte(const char *nome, const char *grupo);

// Snapshot of all loaded categories, including hidden ones. Identity excludes
// account names/order; stale profile sessions cannot change visibility.
typedef struct { uint64_t chave, sessao; char nome[64], conta[96]; int oculta; } GuiaCategoria;
int guia_categorias(GuiaCategoria *out, int max);
int guia_categoria_definir(const GuiaCategoria *categoria, int ocultar);
// Save a multi-selection atomically; failed or stale editors change nothing.
int guia_categorias_definir(const GuiaCategoria *categorias, int n);

// Dispara a carga de canais sem abrir nada — o CH+/- do controle funciona
// mesmo com o guia nunca aberto, e precisa da lista para saber quem vem depois.
void guia_carregar(void);
// Invalidate a published/in-flight guide after the suggestions setting changes.
void guia_sugestoes_mudaram(void);
void guia_recarregar(int limparLista);
unsigned guia_catalog_refresh_revision(void);
// Nova abertura de perfil: fecha a tela e invalida a carga anterior sem
// esperar rede. O cache persistido do perfil novo continua disponivel.
void guia_abrir_sessao(void);

// ZAP: o canal `dir` posicoes depois (1) ou antes (-1) de `idAtual` na ordem do
// guia, ja como CatItem pronto para tocar. 0 = lista ainda nao carregada —
// chame guia_carregar e tente de novo na proxima tecla.
int  guia_zap(const char *idAtual, int dir, CatItem *saida);
// Igual, mas so ESPIA o alvo (banner do zapping): nao mexe na origem do pedido.
int  guia_zap_ver(const char *idAtual, int dir, CatItem *saida);
// Minha noite (minhanoite.h): o canal pessoal entra entre as pontas da ordem.
int  guia_zap_da_volta(const char *idAtual, int dir);  // 1 = este CH+/- passa da ponta
int  guia_zap_ponta(int dir, CatItem *saida);          // primeiro (dir>0) ou ultimo canal
int  guia_pediu_minha_noite(void);                     // OK no chip "Minha noite" (consome)
// Digitar numero na Live TV (M7): o canal que o numero leva; `aplicar` 0 so espia.
// `fonte` recebe o nome da fonte quando o numero existe em mais de uma.
// Canal de lista M3U por URL (M9): o app toca a URL guardada com o User-Agent e o
// Referer do canal. guia_m3u_canal 1 = achou; nada disso vai para o log.
int  guia_e_m3u(const char *id);
int  guia_m3u_canal(const char *id, char *url, size_t nu, char *ua, size_t nua, char *ref, size_t nr);
int  guia_numero_canal(int numero, CatItem *saida, char *fonte, size_t nf, int aplicar);
// Algum canal (da fonte filtrada, ou qualquer uma) comeca com estes digitos?
// O selo do player usa para nao acusar numero errado no meio da digitacao.
int  guia_numero_prefixo(const char *digitos);

// Para o OSD do canal ao vivo (aovivo.h): posicao na ordem do guia, categoria,
// favorito e o programa no ar de QUALQUER canal da lista (banner do zapping).
int  guia_info_canal(const char *id, int *numero, int *total, char *cat, size_t n);
int  guia_e_favorito(const char *id);
void guia_alternar_favorito(const char *id);
int  guia_programa_faixa(const char *id, time_t de, time_t ate, EpgProg *out, int cap);
int  guia_programa_proximo(const char *id, time_t t, int k, EpgProg *p);
int  guia_programa_agora(const char *id, time_t t, EpgProg *p);
// Faixa de programas de um canal (agora + futuros), para as telas v5.
int  guia_programas(const char *id, time_t t, EpgProg *out, int max);
/* Hooks of the v5 main-guide screens (guiav5ui.c): ask the app to play,
 * preview or leave, reusing the pedido pipeline the app already polls. */
// Indices da grade filtrada, na ordem prevista do movimento. -1 = sem canal.
// So antecipa metadados. Ao sair da grade passe tres -1.
void guia_antecipar_vizinhos(int foco, int primeiro, int segundo);
int  guia_acionar_linha(int i, unsigned revisao, const char *id, const char *base, int automatica);
void guia_marcar_origem_no_ar(const char *id, const char *base);
const char *guia_canal_origem_no_ar(const char *id);
int  guia_pedir_canal_id(const char *id);
int  guia_pedir_preview_id(const char *id);
void guia_fechar(void);
// TRUE while the live preview session is running with a frame.
int  guia_preview_no_ar(void);
int  guia_preview_ligado(void);
void guia_definir_preview(int ligado);
void guia_definir_res_preferida(int opcao);
// The id of the channel playing in the guide preview, or "".
const char *guia_preview_id(void);
const char *guia_preview_origem(void);

void guia_evento(const SDL_Event *e);
// 1 enquanto a recarga pedida pelo painel de addons de canais ainda corre com
// o painel ja fechado (a ilha mostra "Atualizando a lista de canais…").
int  guia_atualizando_lista(void);
// Ajustes mudou as listas M3U / guias XMLTV por URL: recarrega a lista.
void guia_fontes_mudaram(void);
// UMA fonte saiu da configuracao (Xtream/Stalker/M3U removido, addon
// removido): apaga o cache dela em disco e some os canais dela da tela.
void guia_fonte_esquecer(const char *chave);
// "Limpar lista de canais": apaga as listas em cache deste perfil e recarrega.
void guia_limpar_lista(void);
void guia_atualizar(float dt, Uint32 agora);
void guia_desenhar(Uint32 agora);

// 1 uma unica vez quando o usuario pediu para sair da tela cheia.
int  guia_quer_sair(void);
int  guia_foco_topo(void);   // testes do ponteiro: chip em foco ou -1

// 1 uma unica vez quando o OK escolheu um canal: `saida` recebe o CatItem
// pronto para cat_acrescentar/player_abrir (id completo, tipo "channel").
int  guia_pediu_canal(CatItem *saida);
// Base do addon que publicou o canal recem-pedido ("" para portal Stalker).
// app.c passa a addons_definir_origem antes de buscar a fonte.
const char *guia_canal_origem(void);
// O tipo de catalogo declarado do canal do ultimo pedido ("tv", "channel",
// "live"...), para /stream/<tipo>/ — ver guia_canal_tipo em guia.c.
const char *guia_canal_tipo(void);

// O id do canal em foco, ou "" — o player usa para saber se o overlay esta
// apontando para o canal que esta no ar.
const char *guia_id_focado(void);

// --- o preview e o canal no ar (25/09/2026) --------------------------------
// O preview do guia e uma sessao "mini no guia" do player (player.h). O guia
// so PEDE; o app executa, porque abrir sessao e buscar fonte e dele:
//   guia_pediu_preview        tocar este canal no preview (player_mini_no_guia
//                             + player_manter_mini + o tocarCanal de sempre);
//   guia_pediu_parar_preview  fechar a sessao do preview (saiu do guia,
//                             desligou o preview);
//   guia_pediu_restaurar      OK no canal que ja toca: tela cheia, mesmo fluxo;
//   guia_pediu_guia_cheio     Azul na faixa: guia completo com o canal no ar.
// guia_adotar_canal: o canal no ar veio para o preview (encolhido pelo app);
// o guia foca a linha dele e deixa de seguir o foco ate o proximo OK.
int  guia_pediu_preview(CatItem *it);
int  guia_pediu_parar_preview(void);
int  guia_pediu_restaurar(void);
int  guia_pediu_guia_cheio(void);
int  guia_pediu_lista(char *id, size_t n);   // ESQUERDA na coluna Agora do guia rapido
void guia_adotar_canal(const char *id);
void guia_preview_rect(float *x, float *y, float *w, float *h);
// O CatItem do canal de um lembrete (e a origem para a busca de fonte): o do
// guia quando a lista esta carregada, senao so id + nome guardados. 0 sem id.
typedef struct { char id[80]; char nome[140]; int altura; } GuiaVariante;
// TROCAR A FONTE (J-25): as versoes do mesmo canal em todas as fontes ligadas.
typedef struct { char id[80], nome[140], fonte[80]; int altura, f, uso; } GuiaOutra;
int guia_canal_outras(const char *id, GuiaOutra *o, int max);   // [0] = a que esta em uso
const char *guia_canal_fonte_em_uso(const char *id);
int guia_canal_trocar(const char *id, const char *para);        // 0 = nao gravou
// ARQUIVO DO CANAL (catch-up): quantos dias o provedor guarda (0 = nao guarda), se este
// instante ainda esta la, e o endereco do trecho. `ts` 1 = um TS so, para guardar.
// `cabs`: "Nome: valor" separados por \n. O endereco leva credencial: nunca no log.
int guia_canal_arquivo_dias(const char *id);
int guia_canal_arquivo_tem(const char *id, time_t ini);
int guia_canal_arquivo_url(const char *id, time_t ini, time_t fim, int ts, char *url, size_t nu, char *cabs, size_t nc);
// Group variants preserve provider IDs and labels; preferred successful source first.
int  guia_variantes(const char *id, GuiaVariante *out, int max);
const char *guia_canal_grupo_id(const char *id);
void guia_variante_tocou(const char *id);
int guia_tem_variantes(const char *id);
int guia_lembrete_achar(const char *id,time_t ini,const char *titulo);
int guia_lembrete_alternar(const char *id,const char *nome,const char *titulo,const char *base,time_t ini,time_t fim);
// Canais da fileira em foco para o diagnostico da Live TV; `bases` (opcional)
// recebe o addon de cada um, `grupo` o nome da fileira.
int  guia_canais_para_teste(GuiaVariante *out, char bases[][600], int max, char *grupo, size_t ng);
int  guia_pediu_livetv_diag(void);
// A fonte (chave ltv.h) do canal; 0 = fora da lista.
int  guia_fonte_do_canal(const char *id, char *chave, size_t n);
// O diagnostico grava formato/modo/proxy na fonte do canal testado (M8), e o
// player le o modo da fonte ao abrir o canal (padrao = o dos Ajustes).
void guia_fonte_gravar_diag(const char *id, int formato, int modo, int proxy);
int  guia_proxy_do_canal(const char *id, int padrao);
int  guia_modo_do_canal(const char *id, int padrao);   // VERDE no guia completo
int  guia_item_do_canal(const char *id, const char *nome, const char *base, CatItem *it);
// A base guardada nao existe mais: 1 = a lista ainda esta chegando, tentar de
// novo depois; -1 = ela falhou ou nao traz o canal, abrir seria pedir ao
// endereco morto. 0 = pode abrir. `comecar` pede a carga do guia.
int  guia_canal_espera_lista(const char *id, const char *nome, const char *base, int comecar);

// --- A CARA DO CANAL FORA DO GUIA (29/09/2026) -------------------------------
// O player ao vivo (aovivoui.c) desenha a marca, o selo AO VIVO e a etiqueta
// de categoria com as MESMAS funcoes do heroi do guia: a regra do dono para o
// logo (sem azulejo; recortado de um tom so vira branco, `tom` 0.965; com fundo
// proprio, cantos arredondados; sem arquivo, iniciais num azulejo escuro) vive
// num lugar so. `cx` e a caixa onde o logo fica centrado, cabendo em maxW x maxH.
// PLACA DE LOGO (dono, 25/12/2026): a marca ocupa a peca `r` inteira, com o fundo
// dela ate os cantos, sem moldura nem margem do arquivo. `enche` e a fracao da peca
// que a marca toma (0 = o padrao, 0,84). `foco` 0..1: sobre o cartao branco a placa
// clara vira escura, com a marca clara e as cores dela. Sem imagem, as iniciais.
void  guia_logo_placa(const char *logo, const char *nome, GfxRect r, float raioPx,
                      float enche, float foco, float a);
// 1 quando a logo e recortada (sem fundo proprio) e pode ficar solta sobre a cena.
int   guia_logo_solta(const char *logo, GfxRect r, float a);
// O fundo da placa de uma marca clara (0 = o padrao). Sobre pagina quase preta ele
// sobe um tom, para o disco nao sumir; quem muda devolve a zero.
extern unsigned guia_logo_base;
// A cor que a placa desta logo tera em repouso, para a peca em volta continuar nela.
// 0 enquanto a imagem nao chegou.
int   guia_logo_cor(const char *logo, float rgb[3]);
void  guia_logo_desenhar(const char *logo, const char *nome, GfxRect cx,
                         float maxW, float maxH, float tom, float a);
// Pilula vermelha "AO VIVO" de 32 px; devolve a largura.
float guia_selo_ao_vivo(float x, float y, float a);
// Etiqueta translucida de 34 px (categoria); devolve a largura (0 sem texto).
float guia_etiqueta(const char *s, float x, float y, float maxW, float a);
// Descricao do canal SEM o molde do addon ("Categoria: X Qualidades: FHD, HD
// N fonte(s)"): devolve o texto que sobra fora dele, ou a descricao inteira
// quando ela nao e o molde. Pode devolver "" (so havia o molde).
const char *guia_desc_livre(const char *desc, char *buf, size_t n);

// BUSCA DE CANAIS PARA O SPOTLIGHT (spotlight.c): os canais publicados cujo
// nome normalizado (buscanorm.h) contem `alvoNorm`, na ordem do guia, ate
// `max`. 0 com a lista ainda nao carregada. Os ponteiros de guia_canal_campos
// valem ate a proxima republicacao da lista (so o fio de desenho chama).
int  guia_buscar_canais(const char *alvoNorm, int *indices, int max);
// Le a lista do cache do guia (a ultima publicada) se a sessao ainda nao tem
// lista. Nao vai a rede. O Spotlight chama ao abrir.
void guia_preparar_busca(void);
int  guia_canal_numero(int i);   /* provider number of channel i, 0 outside */
/* Source i for the guide's health sheets: name, LTV_SAUDE_* state, channels,
 * channels with EPG, cached list and list time. 0 past the last source. */
typedef struct { const char *nome; int saude, canais, comGuia, deCache; long long atualizada; const char *chave;
  int semResposta;   /* the last fetch failed; a fresh cached list (deCache) is not a failure */
} GuiaFonteSaude;
const char *guia_canal_fonte(int i);
int  guia_fonte_saude(int i, GuiaFonteSaude *o);
int guia_fonte_ligada(int i);
int guia_fonte_playback_permitida(const char *base);
int guia_fonte_alternar(int i);
int guia_fonte_remover(int i);
// Vai a rede so por esta fonte; as outras ficam com a lista que tem.
int guia_fonte_recarregar(int i);
// A conta IPTV por tras da fonte; 0 quando ela e addon ou lista por URL.
int guia_fonte_conta_ler(int i, IptvConta *o);
int guia_fonte_url_ler(int i, char *url, size_t n);
int guia_fonte_url_trocar(int i, const char *url, char *nova, size_t n);
int guia_vod_item(int i,G5Item *out);
const char *guia_vod_origem(const char *source);
/* 1 antes e 0 depois de passar por TODOS os canais no mesmo quadro: guarda, so nesse
 * intervalo, quais fontes estao ligadas e quais categorias estao ocultas. */
void guia_lote(int ligar);
int  guia_canal_campos(int i, const char **id, const char **nome, const char **logo,
                       const char **cat, const char **base);
/* Unfiltered metadata for the authenticated parental rule editor only. */
int guia_canal_logo_url(const char *id, char *dst, size_t n);
/* Unfiltered metadata for the parental rule editor only. */
int guia_canal_regra_campos(int i,const char **id,const char **nome,const char **logo,const char **cat,const char **base);

// Bounded programme search for the Sports catalog, on the UI thread.
unsigned guia_favoritos_revisao(void);    // sobe a cada favorito marcado ou tirado
unsigned guia_busca_revisao(void);
int guia_busca_elegivel(int indice);
int guia_busca_carregando(void);
const char *guia_busca_conta(int indice);
int guia_busca_programas(int indice, time_t de, time_t ate, int pular, EpgProg *out, int cap);

/* Guide Wave A (Onda 2): clean display names, play telemetry / smart pin / recent channels,
 * 3-tier Hybrid EPG + manual override, progressive state & translucent full-guide overlay. */
const char *guia_nome_limpo(const char *raw, char *out, size_t cap);
const char *guia_nome_tela(const char *raw, char *out, size_t cap);
void guia_registrar_reproducao(const char *id);
int  guia_canal_reproducoes(const char *id);
int  guia_sugerir_fixar(const char *id);
void guia_sugestao_fixar_dispensar(const char *id);
int  guia_canais_recentes(int *indices, int max);
// --- LISTA DE CANAIS DO PLAYER (canallista.c) ---------------------------------
#define GUIA_LISTA_TODOS     (-1)
#define GUIA_LISTA_FAVORITOS (-2)
#define GUIA_REC_FIXOS 3
// Ponteiros validos ate a lista mudar (guia_lista_revisao).
typedef struct { const char *id, *nome, *base, *logo; int numero, favorito, bloqueado; } GuiaListaCanal;
unsigned guia_lista_revisao(void);        // 0 = lista ainda nao carregada
int  guia_lista_total(void);
int  guia_lista_canais(int cat, int *out, int max);
int  guia_lista_categorias(int *out, int max);
const char *guia_lista_categoria_nome(int cat);
int  guia_lista_canal(int i, GuiaListaCanal *o);
int  guia_lista_item(int i, CatItem *it);
int  guia_recente_fixo(const char *id);
int  guia_recente_fixar(const char *id, int fixar);
void guia_recente_tirar(const char *id);
time_t guia_recente_quando(const char *id);
void guia_registrar_visto(const char *id);  // 10 s no ar
// O canal que esta em tela cheia com imagem, venha de onde vier (guia, CH+/-,
// numero). Pode ser chamada por quadro: so grava na troca.
void guia_notar_no_ar(const char *id);
// O canal visto antes de `atual`, pelo que o perfil guardou. 0 = nenhum.
int  guia_canal_anterior(const char *atual, CatItem *it);
int  guia_fixar_id(const char *id, int fixar);
int  guia_canal_epg_estado(const char *id);
int  guia_epg_carregando(void);
int  guia_canal_epg_tier(const char *id, char *fonte_nome, size_t n);
void guia_epg_manual_definir(const char *id, const char *gf, const char *gid);
void guia_overlay_completo_abrir(int transparente);
int  guia_overlay_transparente(void);

#endif
