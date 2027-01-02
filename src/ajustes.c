// Ajustes por intencao: categorias, blocos e avancados da sessao.
// Todas as preferencias abrem um seletor com rascunho; OK confirma e Voltar
// cancela. A lista mostra valor e chevron, a ficha explica alcance e padrao.
// IDs, chaves persistidas e indices de valores continuam os legados.
#include "ajustes.h"
#include "relogiocap.h"
#include "psestilos.h"
#include "nv_tokens.h"
#include "assperf.h"   // ass_novo_registrar: a chave do motor ASS mora aqui
#include "assrender.h" // assrender_aplicar_invalidacao na troca do motor
#include "modonoite.h"
#include "padrao_nuvio.h"
#include "pecatv.h"
#ifdef NV_IOS
#include "ios.h"
#endif
#include "segfontes.h"
#include "introcontrib.h"
#include "credfio.h"
#include "perdi.h"
#include "legfontes.h"
#include "logrede.h"
#include "jsw.h"
#include <limits.h>
#include "player.h"
#include "legenda.h"
#include "legenda2.h"
#include "audsync.h"
#include "legsync.h"
#include "vertudo.h"
#include "ajlog.h"
#include "farolajustes.h"   // FAROL (#26): lista branca da diferenca de ajustes
#include "horafmt.h"
#include "ajustes_ux.h"
#include "resolver.h"
#include "trailerfonte.h"   // NV_TRAILER_CONTINUA_DETALHE, nas ajudas do trailer
#include "dados.h"
#include "ialegtrad_arquivos.h"
#include "androidcache.h"
#include "extplayer.h"
#include "barraspretas.h"
#include "resolucao.h"
#include "gpunivel.h"
#include "painel.h"
#include "enquete.h"
#include "stalker.h"
#include "xtream.h"
#include "m3u.h"
#include "iptvfontes.h"
#include "perfisessao.h"
#include "guia.h"
#include "folhatv.h"
#include "epg.h"
#include "xtepg.h"
#include "teclado.h"
#include "modal21.h"
#include "modal21_topo.h"
#include "memlog.h"
#include "descoberta.h"
#include "extras.h"
#include "notasfontes.h"
#include "ilha.h"
#include "segurar.h"
#include "fileiras.h"
#include "herocat_regras.h"
#include "listas.h"
#include "idioma.h"
#include "idiomacod.h"
#include "idiomaauto.h"
#include "linguas.h"
#include "addons.h"
#include "celbotao.h"
#include "plugins.h"
#include "gfx.h"
#include "escala.h"
#include "text.h"
#include "tex_cache.h"
#include "badges.h"
#include "anim.h"
#include "movimento.h"
#include "layout.h"
#include "sessao.h"
#include "contalib.h"
#include "sync.h"
#include "perfis.h"
#include "ltv.h"
#include "guia.h"
#include "perfilinfantil.h"
#include "traktauth.h"
#include "trakt.h"
#include "simklauth.h"
#include "discord.h"
#include "farolsinal.h"
#include "farol.h"       // farol_remover_fileiras antes de sessao_sair (45)
#include "faroltexto.h"
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern void farolilha_definir_ativo(int ligado) __attribute__((weak_import));
extern void farolgostoui_abrir_aprendeu(void) __attribute__((weak_import));
extern void farolgostoui_abrir_zerar(void) __attribute__((weak_import));
extern int  farolgostoui_llm_ativo(void) __attribute__((weak_import));
extern int  farolgostoui_llm_definir(int ligado) __attribute__((weak_import));
extern void dormiu_definir_ativo(int ligado) __attribute__((weak_import));
extern void intro_votos_revogar(void) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
extern void farolilha_definir_ativo(int ligado) __attribute__((weak));
extern void farolgostoui_abrir_aprendeu(void) __attribute__((weak));
extern void farolgostoui_abrir_zerar(void) __attribute__((weak));
extern int  farolgostoui_llm_ativo(void) __attribute__((weak));
extern int  farolgostoui_llm_definir(int ligado) __attribute__((weak));
extern void dormiu_definir_ativo(int ligado) __attribute__((weak));
extern void intro_votos_revogar(void) __attribute__((weak));
#else
void farolilha_definir_ativo(int ligado);
void farolgostoui_abrir_aprendeu(void);
void farolgostoui_abrir_zerar(void);
int  farolgostoui_llm_ativo(void);
int  farolgostoui_llm_definir(int ligado);
void dormiu_definir_ativo(int ligado);
void intro_votos_revogar(void);
#endif
#include "sensebyok.h"
#include "celular.h"
#if defined(__APPLE__) || defined(__GNUC__) || defined(__clang__)
#pragma weak sensebyok_disponivel
#pragma weak sensebyok_carregar
#pragma weak sensebyok_provedor
#pragma weak sensebyok_definir_provedor
#pragma weak sensebyok_tem_chave
#pragma weak sensebyok_mascara
#pragma weak sensebyok_chave_valida
#pragma weak sensebyok_definir_chave
#pragma weak sensebyok_apagar_chave
#pragma weak sensebyok_esquecer_tudo
#pragma weak sensebyok_ipc_abrir
#pragma weak sensebyok_ipc_fechar
#pragma weak sensebyok_ipc_consumir
#pragma weak celular_segredo_disponivel
#pragma weak celular_abrir_segredo
#pragma weak celular_fechar
#pragma weak celular_estado
#pragma weak celular_url
#pragma weak celular_pegar
#endif
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern int dvr_smb_info(char *host, size_t nhost, char *share, size_t nshare,
                        char *user, size_t nuser, int *temPass) __attribute__((weak_import));
extern int dvr_smb_definir_campo(int campo, const char *val) __attribute__((weak_import));
extern int dvr_smb_testar(char *msg, size_t n) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
extern int dvr_smb_info(char *host, size_t nhost, char *share, size_t nshare,
                        char *user, size_t nuser, int *temPass) __attribute__((weak));
extern int dvr_smb_definir_campo(int campo, const char *val) __attribute__((weak));
extern int dvr_smb_testar(char *msg, size_t n) __attribute__((weak));
#else
int dvr_smb_info(char *host, size_t nhost, char *share, size_t nshare,
                 char *user, size_t nuser, int *temPass);
int dvr_smb_definir_campo(int campo, const char *val);
int dvr_smb_testar(char *msg, size_t n);
#endif
#include "diarionuvem.h"
#include "simkl.h"
#include "trakt.h"
#include "qr.h"
#include "addonguia.h"
#include "atualizacao.h"
#include "avisos.h"
#include "uisizing.h"
#include "registro.h"
#include "seguro.h"
#include "botoes.h"
#include "plrui.h"
#include "ponteiro.h"
#include "focus.h"
#include "teclavoltar.h"
static void navigationTarget(float,float,float,float,PonteiroFn,PonteiroFn,int,int);
static int navigationMove(SDL_Keycode);
static void navigationLayer(void);
static void navigationRange(float,float,float,float,float,float,PonteiroFn,PonteiroFn,int,int);
#define ponteiro_camada navigationLayer
#define ponteiro_alvo_faixa navigationRange
#define ponteiro_alvo navigationTarget
#include "addonsui.h"
#include "aiostreamsui.h"
#include "pluginsui.h"
#include <math.h>
#include <time.h>
#include "js.h"
#include "artehero.h"
#include "jellyfin.h"
#include "plex.h"
#include "servidores.h"
#include "srvsetup.h"
#include "motion_nuvio.h"
#include "vertudo.h"
#include "artereserva.h"
#include "corviva.h"
#include "compcofre.h"
#include "fundo.h"
#include "p2p.h"
#include "curadoria.h"
#include "homekitapp.h"
#include "nvbackend.h"
#include "p2pmotor.h"
#include "lugares.h"
#include "dvr.h"
#include "nasrede.h"
#include "acertafotos.h"
#include "tailnet.h"
#include "pessoas.h"
#include "recenviar.h"
#include "recomenda.h"
#include "posterprov.h"
#include "rede.h"
#include "debrid.h"
#include "seekr.h"
#include "miniatura_android.h"
#include "openseek.h"
#include "selospacote.h"
#include "fonteregra.h"
#include <dirent.h>
#include "fontefalha.h"
#include "fontefiltro.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include "iconeapp.h"
#include "logoapp.h"
#include "abertura.h"
#include "apoio.h"
#include "telefoneui.h"
#ifdef NV_DESKTOP_UI
#include "desktop_native.h"
#endif
#include "dts/dts_hls_tpk.h"
#ifdef NV_ANDROID
#include "android.h"
#endif

// Settings has its own canvas and scale, independent of the global UI zoom.
// Layout, text measurement, drawing and pointer targets share this factor.
#undef NV_VTELA_W
#undef NV_VTELA_H
#define NV_VTELA_W (NV_LAYOUT_REAL_W / ajustes_tamanho_ajustes())
#define NV_VTELA_H (NV_LAYOUT_REAL_H / ajustes_tamanho_ajustes())
static int ajRetrato(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile() && NV_LAYOUT_REAL_H > NV_LAYOUT_REAL_W;
#else
  return 0;
#endif
}
#define AJ_ESCALA_INI() float ajEscalaAnt_ = gfx_escala(); gfx_escala_sair(ajustes_tamanho_ajustes())
static int ajRolagemLivre(void) { return layout_rolagem_livre(); }
static int ajTelaCheia(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
// Mobile "Lista": o cabecalho desce abaixo do selo e do relogio, como nas outras telas.
static float ajPaginaTopo(void) { return ajTelaCheia() && !ajustes_layout_lista() ? 0.0f : 112.0f / ajustes_tamanho_ajustes(); }
static float ajPaginaMargem(void) { return ajTelaCheia() ? 0.0f : (ajRetrato() ? 48.0f : 40.0f) / ajustes_tamanho_ajustes(); }
static GfxRect ajTelaR(void) { return (GfxRect){0, 0, NV_VTELA_W, NV_VTELA_H}; }
#define AJ_ESCALA_FIM() gfx_escala_sair(ajEscalaAnt_)

// Versao do app: vem do build (-DNV_VERSAO, que tools/env.sh le do
// appinfo.json). Era um literal aqui e ficou parado em 1.0.44 por nove
// releases — a tela de Ajustes mentia a versao. "dev" so aparece numa
// compilacao a mao, sem o env.sh.
#ifndef NV_VERSAO
#define NV_VERSAO "dev"
#endif
#define AJ_VERSAO       NV_VERSAO

// TEXTO SOBRE A COR DE REALCE: BRANCO, a nao ser que o realce seja branco (ou
// quase). Regra do dono (21/09/2026): "se nao for branco o accent, a cor de
// texto tem que ser branca". Antes era 20 cravado, do tempo em que o realce
// era sempre branco; com o rosa o texto escuro ficava sujo. A medida mora em
// ajustes_acento_tinta, que todos os modulos usam.
#define AJ_TEXTO_ESCURO  (tintaFoco())
#define AJ_TEXTO_ESCURO2 (tintaFoco() > 128 ? 232 : 50)   // valor, um degrau abaixo
// Ajustes usa superficies opacas: contraste vem do acento, inclusive com Vidro.
static int tintaFoco(void) { return ajustes_acento_tinta(NULL, NULL, NULL) > 0.5f ? 255 : 20; }
static int focoEscuro(void) { return tintaFoco() < 128; }   // superficie do foco e clara?
// PILULA SOLIDA NO ACENTO (coluna de categorias, abas e botoes da folha de
// fileiras): ela e opaca COM e SEM vidro, entao o atalho do vidro acima nao
// vale — com acento branco/Dinamica (que nasce branco) e vidro ligado, o texto
// saia branco sobre branco (#202). Aqui manda so a tinta por contraste.
#define AJ_TEXTO_SOLIDO  (ajustes_tinta_foco())
#define AJ_LINHA_H       80.0f
#define AJ_LINHA_GAP      8.0f
// Cabecalho da categoria no topo da lista: titulo + subtitulo, o
// `settings-content-header` do web. 38 do headline + 12 + 22 do caption, e o
// respiro ate a primeira linha.
#define AJ_SEC_CABEC    112.0f
// Rotulo de BLOCO no meio da categoria (ROT em TELA), sem foco.
#define AJ_SUB_CABEC     46.0f
// GRUPO RECOLHIVEL: linha de duas alturas, titulo e descricao — a mesma
// composicao das linhas de addon do guia (TXT_BODY em cima, TXT_CAPTION a 36
// px), porque a descricao e o que diz o que ha dentro antes de abrir.
#define AJ_GRUPO_H      104.0f
// As opcoes de um grupo aberto entram RECUADAS: sem o recuo, a primeira linha
// do grupo e a primeira do grupo seguinte leem como a mesma lista.
#define AJ_RECUO         40.0f
// Nao e constante: acompanha a rail, como todo o resto do conteudo. Com a
// barra recolhida a lista tambem comeca em 104 — deixar 248 cravado aqui fazia
// a tela de Ajustes ser a unica desalinhada das outras.
// COLUNA DE CATEGORIAS a esquerda da lista. Ela existe por um motivo de
// controle, nao de estetica: o unico atalho entre secoes era PgUp/PgDn, e NAO
// EXISTE PgUp nem PgDn num controle de TV. Aqui as categorias recebem foco de
// verdade, alcancadas pela tecla que todo controle tem — Voltar, ou a seta
// para a esquerda.
//
// 280 de largura e 76 de altura: sao NOVE categorias (as do web), e o nome da
// categoria tem de caber INTEIRO — ate a 1.4.4 a coluna mostrava um apelido
// ("Retomar", "Cartazes") e o cabecalho outro nome ("Continuar assistindo",
// "Pôsteres e cards"), duas palavras para o mesmo lugar. Agora o nome da
// coluna e o titulo da lista sao a mesma string. A lista perde 40 px e o
// painel de ajuda fica exatamente onde estava (1320).
#define AJ_IDX_X        (ajustes_conteudo_x() / gfx_escala_txt())   // real px under text scale (#205)
#define AJ_IDX_W        310.0f
#define AJ_IDX_GAP       48.0f
#define AJ_IDX_H         52.0f
#define AJ_IDX_ICONE     32.0f    // lado do icone dentro da linha da categoria
#define AJ_LISTA_X      (AJ_IDX_X + AJ_IDX_W + AJ_IDX_GAP)
#define AJ_LISTA_W      866.0f
#define AJ_PAD           24.0f    // borda da linha ao texto
// A janela da LISTA dentro da folha (Glass UI): abaixo do cabecalho da folha
// (kicker, titulo e sub) ate 18 px da base da ilha.
// A3 (04/10): o cabecalho compacto da lista (titulo da categoria + chip
// Avancados, 96) e o rodape proprio (dicas e o aviso "Ajuste salvo", 72) que o
// aviso nao cubra mais a ultima linha.
static float ajTopoLista(void);
#define AJ_TOPO        ajTopoLista()
// 2.0.2: o cabecalho da pagina da categoria (o cartao da grade crescido), acima
// da arte e da lista; o titulo saiu de dentro da ilha da lista.
#define AJ_CAB_PAGINA  (ajRetrato() ? 224.0f : 136.0f)
static float triListaBase(void);   // ajustes_tri_desenho.inc
#define AJ_BASE        triListaBase()
#define AJ_A3_CAB        8.0f   // 2.1: a lista comeca logo abaixo do cabecalho da ilha
#define AJ_A3_RODAPE    72.0f
// Raio da linha em fracao do menor lado (o SDF do shader e normalizado):
// 12px sobre 88 de altura.
#define AJ_RAIO           0.14f

// Ordem do enum = ordem no arquivo de chaves e nas tabelas. Acrescentar no MEIO
// e seguro: o arquivo e por chave, nao posicional (ver ajustes_dir). NAO e a
// ordem da TELA: onde cada opcao aparece e decidido em TELA[], e os
// comentarios de grupo abaixo sao os da versao em que o enum era a tela.
typedef enum {
  // Reproducao
  AJ_QUALIDADE, AJ_DV, AJ_ATMOS, AJ_LEG_LINGUA, AJ_AUD_LINGUA,
  AJ_PAUSA_OVERLAY, AJ_FONTE_MANUAL, AJ_FONTE_AUTO, AJ_FONTE_REPOR, AJ_FONTE_TEXTO,
  // Layout da Home
  AJ_LANDSCAPE, AJ_HERO_CHEIO, AJ_HERO_FUNDO, AJ_HERO_ARTE_DIF, AJ_HERO_TRAILER,
  // Fileiras da Home
  AJ_FIL_LIMITE, AJ_FIL_ORDEM,
  // Conteudo da Home
  AJ_RAIL, AJ_RAIL_MODERNA, AJ_RAIL_BLUR, AJ_HERO, AJ_HERO_CATALOGOS,
  AJ_PS_FUNDO,
  AJ_DESCOBRIR, AJ_ROTULOS, AJ_NOME_ADDON, AJ_SUFIXO_TIPO,
  AJ_OCULTAR_NLANC, AJ_NOTAS_HOME, AJ_GRAD_CLASSICO,
  // Continuar assistindo
  AJ_CW_LIGADO, AJ_CW_OK, AJ_CW_FONTE, AJ_CW_ESTILO, AJ_CW_THUMB, AJ_CW_BLUR_PROX,
  AJ_CW_FURTHEST, AJ_CW_NAO_EXIBIDOS, AJ_CW_ORDEM,
  // Pagina de detalhe
  AJ_DET_BLUR_NAO_VISTOS, AJ_DET_TRAILER, AJ_DET_META_EXT, AJ_DET_DATA_CHEIA,
  AJ_DET_VEU, AJ_DET_TRAILER_AUTO, AJ_TRAILER_QUAL, AJ_TRAILER_ASPECTO,
  AJ_TRAILER_FONTE,
  // Foco no poster
  AJ_EXPANDIR, AJ_EXPANDIR_ATRASO, AJ_NAV_RAPIDA, AJ_BORDA_FOCO,
  // Profundidade
  AJ_PROF, AJ_PROF_BORDA, AJ_PROF_BRILHO, AJ_PROF_COBERTURA,
  AJ_PROF_POSTERS, AJ_PROF_CW, AJ_PROF_EPS, AJ_PROF_ELENCO, AJ_PROF_TRAILERS,
  // Tamanho do item
  AJ_LARGURA_DP, AJ_RAIO_DP, AJ_QUALIDADE_IMG,
  // Interface
  AJ_IDIOMA, AJ_ANIM, AJ_RESOLUCAO, AJ_TEMA, AJ_COR_LOGO,
  // Conta
  AJ_PERFIL_ATIVO, AJ_SYNC, AJ_ADDONS,
  AJ_STALKER_PORTAL, AJ_STALKER_MAC, AJ_STALKER_LIMPAR,
  AJ_XTREAM_SERVIDOR, AJ_XTREAM_USUARIO, AJ_XTREAM_SENHA, AJ_XTREAM_LIMPAR,
  AJ_XTREAM_CONTA, AJ_EPG_PAIS,
  AJ_SALVOS_DEST, AJ_TRAKT, AJ_SIMKL, AJ_SAIR,
  // Sobre
  AJ_VERSAO_I, AJ_ATUALIZAR, AJ_ENVIAR_LOG, AJ_ENVIO_AUTO, AJ_ESPACO, AJ_TEX_MB,
  // Integracoes — TMDB (tmdb_settings do blob da conta, ver
  // profileSettingsSyncService.js do web)
  AJ_TMDB_LIGADO, AJ_TMDB_IDIOMA, AJ_TMDB_ARTE, AJ_TMDB_BASICO, AJ_TMDB_FICHA,
  AJ_TMDB_DATAS,
  AJ_TMDB_ELENCO, AJ_TMDB_PROD, AJ_TMDB_REDES, AJ_TMDB_EPS, AJ_TMDB_TRAILERS,
  AJ_TMDB_MAIS, AJ_TMDB_COL, AJ_TMDB_CW,
  // Integracoes — MDBList (mdblist_settings do blob)
  AJ_MDB_LIGADO, AJ_MDB_CHAVE, AJ_MDB_TRAKT, AJ_MDB_IMDB, AJ_MDB_TMDB,
  AJ_MDB_LETTER, AJ_MDB_TOMATES, AJ_MDB_AUDIENCIA, AJ_MDB_META, AJ_MDB_MAL,
  // Integracoes — fanart.tv (fonte do destaque, so com chave pessoal)
  AJ_FANART_CHAVE,
  AJ_DIAGNOSTICO,
  // ATALHO DO TESTE DE VELOCIDADE, logo abaixo do diagnostico (dono,
  // 25/09/2026): a mesma tela de diagnostico, aberta ja no teste — o botao
  // "Teste de velocidade" de dentro dela exigia passar pela escolha do
  // objetivo so para chegar la.
  AJ_VELOCIDADE,
  // ITENS DA BARRA LATERAL QUE SE ESCONDEM (#162: "nao uso Trakt nem TV ao
  // vivo, nao quero Perfil e Stats nem o Guia"). NO FIM do enum de proposito:
  // valor[] e CHAVE sao posicionais, e inserir no meio deslocaria o padrao de
  // tudo o que vem depois (o defeito do #149).
  AJ_MENU_EXPLORAR, AJ_MENU_GUIA, AJ_MENU_AGENDA, AJ_MENU_PERFIL,
  // Trailer do cartaz em foco no destaque (#124). No fim pelo mesmo motivo.
  AJ_FOCO_TRAILER,
  // Itens por fileira da Home (#163). No fim pelo mesmo motivo.
  AJ_ITENS_FILEIRA,
  // A fonte da interface é independente da família das legendas.
  AJ_FONTE_UI,
  // Effects (#180): automatic/full/light/minimal, independent of resolution. At the end
  // pelo mesmo motivo; so aparece na tela do .tpk.
  AJ_GPU_EFEITOS,
  // Interface de vidro: visual translucido, so desta TV. No fim pelo mesmo
  // motivo dos outros: valor[] e CHAVE[] sao posicionais.
  AJ_VIDRO,
  // P2P experimental (p2p.h). No fim pelo mesmo motivo: valor[] e CHAVE[] sao
  // posicionais.
  AJ_P2P_LIGADO, AJ_P2P_URL, AJ_P2P_TESTAR,
  // Posteres personalizados (posterprov.h). No fim pelo mesmo motivo.
  AJ_POSTER_PROV, AJ_POSTER_INST, AJ_POSTER_TOKEN, AJ_POSTER_EXTRA,
  AJ_POSTER_CHAVE, AJ_POSTER_MODELO, AJ_POSTER_TESTAR,
  // Layout da home (Moderna / Padrao / Dinamica). No fim pelo mesmo motivo.
  AJ_HOME_LAYOUT,
  // Chaves de debrid digitadas nesta TV (debrid.h). No fim pelo mesmo motivo.
  // AllDebrid primeiro: e o unico que a conta nao traz.
  AJ_DEBRID_AD, AJ_DEBRID_AD_TESTAR, AJ_DEBRID_RD, AJ_DEBRID_TB, AJ_DEBRID_PM,
  AJ_DEBRID_RD_TESTAR, AJ_DEBRID_TB_TESTAR, AJ_DEBRID_PM_TESTAR,
  // Ficha do titulo: catalogo primeiro (descoberta.c, metaCatalogo). Ligado =
  // "Usar sempre o Cinemeta" (o comportamento de antes). No fim pelo mesmo
  // motivo: valor[] e CHAVE[] sao posicionais.
  AJ_DET_SO_CINEMETA,
  // Quais notas aparecem na LINHA DO TITULO (hero da pagina de detalhe). Na
  // ordem em que a linha as desenha (notasfontes.c: nf_posicao). LOCAIS: o app
  // oficial nao tem esta linha, entao nao ha campo dela na conta. No fim pelo
  // mesmo motivo dos outros: valor[] e CHAVE[] sao posicionais.
  AJ_NT_IMDB, AJ_NT_TOMATES, AJ_NT_AUDIENCIA, AJ_NT_META, AJ_NT_METAUSER,
  AJ_NT_TRAKT, AJ_NT_TMDB, AJ_NT_LETTER, AJ_NT_MAL, AJ_NT_EBERT, AJ_NT_SCORE,
  // Entre amigos alem do Trakt (pessoas.h): "Perfil pesquisavel" e o editor do
  // perfil publico. No fim pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_PERFIL_PESQ, AJ_PERFIL_EDITAR,
  // Fio dos cartoes e linhas em repouso no vidro (gfx_vidro_aro). No fim pelo
  // mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_VIDRO_CONTORNO,
  // Som e espera do trailer no destaque da home (home_trailer_passo). No fim
  // pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_HERO_TRAILER_SOM, AJ_HERO_TRAILER_ESPERA,
  // A partir de quantos por cento o episodio conta como ASSISTIDO e o
  // Continuar assistindo passa ao proximo. No fim pelo mesmo motivo: valor[] e
  // CHAVE[] sao posicionais.
  AJ_CW_CONCLUIDO,
  // Perfil que nao e o principal le os addons do principal (perfis_ativo_addons).
  // No fim pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_ADDONS_PRINCIPAL,
  // Como o destaque troca de titulo: deslizando de lado ou esmaecendo
  // (home.c, heroDesliza). No fim pelo mesmo motivo: valor[] e CHAVE[] sao
  // posicionais.
  AJ_HERO_TRANSICAO,
  // ARTE DO ADDON (grupo "Arte do addon" no Layout): usar a imagem que o
  // proprio addon manda no meta (poster, background, logo) e a arte das pastas
  // da conta, antes das substituicoes do app. Todas desligadas de fabrica = o
  // visual de sempre. No fim pelo mesmo motivo: valor[] e CHAVE[] sao
  // posicionais.
  AJ_ADDON_POSTER, AJ_ADDON_FUNDO, AJ_ADDON_LOGO, AJ_COL_ARTE_CONTA,
  // Selos coloridos na folha de fontes (#198, badges_desenhar_selos). No fim
  // pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_SELOS_CORES,
  // Som do trailer automatico da pagina do titulo (detail.c). No fim pelo mesmo
  // motivo: valor[] e CHAVE[] sao posicionais.
  AJ_DET_TRAILER_SOM,
  // LIVE TV (grupo "Live TV" em Conteudo): resolucao preferida das fontes de
  // canal, formato do Xtream, espera para abrir e o diagnostico da Live TV
  // (livetvdiag.c). No fim pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_LIVETV_RES, AJ_LIVETV_FORMATO, AJ_LIVETV_ESPERA, AJ_LIVETV_DIAG,
  // Modo do load do player nos canais (video_definir_modo_live, #158). No fim
  // pelo mesmo motivo.
  AJ_LIVETV_MODO,
  // Proxy de TS da Live TV (proxyts.c, #158). No fim pelo mesmo motivo.
  AJ_LIVETV_PROXY,
  // Ilha do relogio (ilha.h): mostrar a pilula do relogio em repouso e em que
  // canto. LOCAIS. No fim pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_RELOGIO, AJ_RELOGIO_POS,
  // Selo de visto no canto do cartaz (home.c, cat_visto, #212). LOCAL. No fim
  // pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_SELO_VISTO,
  // SEEKR (seekr.h): miniatura da barra de tempo. Ligado e LOCAL; a chave mora
  // em seekr.txt (dados), por aparelho, como a do fanart.tv; o teste e acao.
  // No fim pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_SEEKR_LIGADO, AJ_SEEKR_CHAVE, AJ_SEEKR_TESTAR,
  // Fita (anterior/atual/seguinte) e sincronia da miniatura do Seekr. LOCAIS.
  // No fim pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_SEEKR_FITA, AJ_SEEKR_AJUSTE,
  // Ao sair do player no meio: a home com o titulo minimizado na ilha (o
  // "quadro do video" encolhe ate a mini capa da pilula) ou a pagina do titulo.
  // So vale com o relogio ligado. LOCAL. No fim pelo mesmo motivo.
  AJ_SAIDA_PLAYER,
  // "O que achou?" nos creditos (reacao.h). LOCAL. No fim pelo mesmo motivo:
  // valor[] e CHAVE[] sao posicionais.
  AJ_REACAO_CREDITOS,
  // Quanto a escolha automatica de fonte espera os addons lentos (#221). LOCAL.
  // No fim pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_FONTE_PRAZO,
  // REGISTRO DO APP NO GLASS UI (03/10): "Ver o registro na tela" (Sobre e
  // ajuda; abre o painel do botao vermelho, que nem todo controle LG tem) e o
  // "Medidor de desempenho" (Desempenho desta TV; desempenho.h). LOCAIS. No
  // fim pelo mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_VER_REGISTRO, AJ_MEDIDOR,
  // GUIA DE USO (Ajustes › Sobre e ajuda, a primeira linha): abre a tela do
  // guia (ajustes_ux_guia.inc). Acao. No fim pelo mesmo motivo: valor[] e
  // CHAVE[] sao posicionais.
  AJ_GUIA,
  // PACOTE DE SELOS (selospacote.h): qual pacote desenha os selos da folha de
  // Fontes (0 = "Do Nuvio", o embutido; 1.. = os pacotes da conta e desta TV),
  // adicionar um por URL e remover o escolhido. A escolha mora por perfil em
  // selos-p<N>.txt (nao em ajustes.txt: o valor so espelha). No fim pelo mesmo
  // motivo: valor[] e CHAVE[] sao posicionais.
  AJ_SELOS_PACOTE, AJ_SELOS_PACOTE_ADD, AJ_SELOS_PACOTE_REM,
  // TAMANHO DA INTERFACE (gfx.h: gfx_escala_ui): player, folhas, ilhas e
  // modais ampliados por 1,2 / 1,3 / 1,5; a home e a pagina do titulo
  // ficam como estao. LOCAL (o tamanho e da tela, nao da conta). No fim pelo
  // mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_TAMANHO_UI,
  // FUNDO (Aparencia, Ajustes v2): o que fica atras dos paineis — a arte do
  // titulo (o de sempre), a mesma arte desfocada (fundo.c, gfx_desfocado) ou o
  // Frost (superficie fria tingida pelo acento). LOCAL: o desfoque custa GPU e
  // o Frost depende do acento desta TV. No fim pelo mesmo motivo: valor[] e
  // CHAVE[] sao posicionais.
  AJ_FUNDO,
  // TESTE DO VIDRO (03/10): quanto de opacidade tem o miolo dos paineis de vidro e
  // se ele leva a arte borrada atras ("fosco"). LOCAIS, avancados. No fim pelo
  // mesmo motivo: valor[] e CHAVE[] sao posicionais.
  AJ_VIDRO_OPAC, AJ_VIDRO_FOSCO,
  AJ_ICONE_APP, // append-only: keeps Glass option indices
  AJ_DISCORD,
  AJ_TAMANHO_AJUSTES, // local, append-only; 80/90/100%, default 100%
  AJ_LOGO_TRAILER,    // local, append-only; hide the corner title logo while a trailer plays (OLED)
  // Idioma da legenda SECUNDARIA (F04, 1.8): a mesma lista e a mesma regra da
  // principal ("Da conta" segue subtitle_secondary_language do perfil). No fim
  // pelo mesmo motivo dos outros: valor[] e CHAVE[] sao posicionais.
  AJ_LEG_LINGUA2,
  // SINCRONIA POR AUDIO (F06, 1.8): oferece "Por audio" na linha de
  // sincronizacao automatica do seletor de legendas, onde o backend entrega o
  // PCM decodificado (hoje so Android). LOCAL (o PCM e o passthrough sao desta
  // TV), padrao DESLIGADO. No fim pelo mesmo motivo: valor[] e CHAVE[] sao
  // posicionais.
  AJ_LEG_SYNC_AUDIO,
  // F07 (1.8): seek cache on disk for the Android player (cacheboost.h). LOCAL
  // (disk and backend are this TV's), append-only like every option above.
  AJ_CACHE_SEEK,
  // #241 (1.8): experimental zoom of the trailer video plane, native .tpk only.
  // LOCAL (each Samsung model reacts differently), default Desligado.
  AJ_TRAILER_ZOOM_TPK,
  // Plugins Nuvio (F09): abre a tela; o liga/desliga mora em plugins.c.
  AJ_PLUGINS,
  // Servidores pessoais (F11, jellyfin.h). Append-only: valor[] e CHAVE[]
  // sao posicionais. O ligado e LOCAL; endereco/token moram em
  // jellyfin-p<N>.txt (por perfil, 0600), nunca em ajustes.txt nem na conta.
  AJ_JF_LIGADO, AJ_JF_SERVIDOR, AJ_JF_ENTRAR, AJ_JF_SAIR,
  // R6 (04/10): interruptor GLOBAL das opcoes avancadas (substitui o "Avancados"
  // por categoria). LOCAL, V_LIGA: 1 = Desligado. No fim: valor[]/CHAVE[] posicionais.
  AJ_AVANCADAS,
  // R4: SEGUNDA LEGENDA, posicao e estilo proprios. Todos LOCAIS (o estilo da
  // principal tambem e desta TV: player.txt). "Igual a principal" = como era.
  AJ_LEG2_POS, AJ_LEG2_TAMANHO, AJ_LEG2_COR, AJ_LEG2_FUNDO, AJ_LEG2_BORDA,
  // Emby e Plex, ao lado do Jellyfin (mesmo interruptor AJ_JF_LIGADO). Estado em
  // emby-p<N>.txt / plex-p<N>.txt (por perfil, 0600): nunca em ajustes.txt.
  AJ_EM_SERVIDOR, AJ_EM_ENTRAR, AJ_EM_SAIR,
  AJ_PX_ENTRAR, AJ_PX_SERVIDOR, AJ_PX_SAIR,
  // R9b: o que a escolha automatica de fonte prioriza (Equilibrio / Qualidade
  // maxima / Começar rápido) e o que fazer com HDR e Dolby Vision (Preferir /
  // Indiferente / Evitar). LOCAIS. No fim: valor[]/CHAVE[] posicionais.
  AJ_FONTE_PRIORIDADE, AJ_FONTE_HDR,
  // 2.0 (N1): logo do app (Novo | Classico) and opening style (Padrao | So esmaece |
  // Direto). LOCAL, for everyone (no supporter gate). Append-only.
  AJ_LOGO_APP, AJ_ABERTURA,
  // N3: "Receber enquetes" (ligado por padrao). LOCAL, espelho do opt-out que
  // mora na conta (enquete.c). No fim: valor[]/CHAVE[] posicionais.
  AJ_ENQUETES,
  // #231: "Buscar no Cinemeta" (Ligado = como sempre). LOCAL. No fim: valor[]/CHAVE[] posicionais.
  AJ_BUSCA_CINEMETA,
  // Protecao de OLED (esmaecer.h): esmaecer a tela parada (Desligado/2/5/10 min,
  // padrao 5) e brilho da interface do player (100/80/65/50%, padrao 80%). LOCAIS.
  // No fim: valor[]/CHAVE[] posicionais.
  AJ_ESMAECER, AJ_BRILHO_PLAYER,
  // 2.0: "Novidades 2.0" (Sobre e ajuda) reabre o guia da 2.0 (novidades20.h).
  // Acao. No fim: valor[]/CHAVE[] posicionais.
  AJ_NOVIDADES20,
  // RETOMADA (05/10): manter a sessao do player pausada por ate 2 min ao sair
  // para a ilha (player.c, PLR_RETIDO_MS). Avancada, LOCAL, padrao DESLIGADO:
  // segura o decoder e o pipeline unico (sem trailer na home nesse tempo). Sem
  // ela o Retomar abre pela fonte guardada (fontevolta.h). No fim: valor[]/CHAVE[]
  // posicionais.
  AJ_MANTER_VIDEO,
  // Tela de descanso (2.0, descanso.h): o que aparece depois do escurecer
  // (Vitrine/Relogio/So escurecer) e de onde a vitrine tira os titulos. LOCAIS.
  // No fim: valor[]/CHAVE[] posicionais.
  AJ_DESCANSO_ESTILO, AJ_DESCANSO_FONTE,
  // Formato do relogio (2.0, pedido de usuario Samsung): 24 h ou 12 h com
  // AM/PM, em toda hora DE TELA (relogio.h). LOCAL. No fim: posicional.
  AJ_RELOGIO_12H,
  // Faixa de tamanho da escolha automatica (pedido de quem tem franquia de
  // dados limitada): tamanho maximo e minimo do arquivo, em GB. LOCAIS (o web
  // nao tem estas chaves). No fim: valor[]/CHAVE[] posicionais.
  AJ_TAM_MAX, AJ_TAM_MIN,
  // APOIAR O PROJETO (Sobre e ajuda, apoio.h): a previa mostra os QRs do
  // Patreon e do Ko-fi. Acao, sem valor. No fim: valor[]/CHAVE[] posicionais.
  AJ_APOIAR,
  // #287: com o audio no idioma da legenda, ligar so a legenda FORCADA desse
  // idioma (ou nenhuma). LOCAL, padrao Ligado. No fim: valor[]/CHAVE[] posicionais.
  AJ_LEG_FORCADA,
  // Classificacao indicativa no player (pedido do dono, 06/10): Ligado (padrao)
  // = a guia parental sobe da ilha com a faixa etaria ("Guia parental · 12");
  // Desligado = nada dela aparece. LOCAL. No fim: valor[]/CHAVE[] posicionais.
  AJ_PLR_CLASSIF,
  // AUTO-PLAY COMO NO NUVIO OFICIAL (#202, fonteregra.h): escopo, add-ons e
  // plugins permitidos, "usar os outros se nao houver" e a regex (modo, padrao
  // e modelos). As listas e o padrao moram em fonteregra.c (valor[] nao guarda
  // texto); o escopo e o modo sao numeros daqui. No fim: posicionais.
  AJ_FONTE_ESCOPO, AJ_FONTE_ADDONS_PERM, AJ_FONTE_PLUGINS_PERM, AJ_FONTE_OUTROS,
  AJ_FONTE_REGEX, AJ_FONTE_REGEX_PADRAO, AJ_FONTE_REGEX_MODELO,
  // Espaco entre fileiras e entre titulos da Home (home.c, fileiraGap/gapDe), em
  // por cento do valor medido (100 = o de sempre). LOCAIS: o web nao tem. No fim:
  // valor[]/CHAVE[] posicionais.
  AJ_ESPACO_FILEIRAS, AJ_ESPACO_TITULOS,
  // #202: "Proporção padrão" do player (Último usado | os 8 modos de player.h).
  // LOCAL, desta TV. No fim: valor[]/CHAVE[] posicionais.
  AJ_PROPORCAO_PADRAO,
  // 2.0.2: "Tambem em Continuar assistindo". Desligado (padrao) = um titulo, um
  // lugar (cwretido.h): na ilha / em Retomar agora ele some da fileira. Ligado =
  // aparece nos dois. LOCAL, desta TV. No fim: valor[]/CHAVE[] posicionais.
  AJ_CW_RETIDO_TAMBEM,
  // #303: "Continuar na escolha de perfil". Ligado (padrao) = o cartao grande
  // "Continuar assistindo" de cada perfil aparece na tela de escolha de perfil;
  // Desligado = nao e desenhado. LOCAL, desta TV. No fim: valor[]/CHAVE[] posicionais.
  AJ_PS_CONTINUAR,
  // DTS: na LG, 0 = Original, 1 = Estereo (AAC), 2 = 5.1 (AC3).
  // No TPK, 0 = Desligado, 1 = 5.1, 2 = Estereo. LOCAL, desta TV.
  // No fim: valor[]/CHAVE[] posicionais.
  AJ_DTS_AC3,
  // 2.0.2: "Dolby Vision em MKV (experimental)". Ligado = MKV whose dvcC says
  // profile 5/8 single layer plays through our demux with Dolby Vision (webOS
  // only, video.c). LOCAL, desta TV; padrao Desligado. No fim: valor[]/CHAVE[].
  AJ_DV_MKV,
  // 2.0.2 (pedido de quem tem 2 perfis): por PERFIL desta TV, nao da conta.
  // AJ_HIST_CONTA: Ligado (padrao) = o que se assiste neste perfil sobe para a
  // conta Nuvio (progresso e vistos); Desligado = so vai para Trakt/Simkl.
  // AJ_SOCIAL: Ligado (padrao) = amigos, atividade e recomendacoes; Desligado
  // tira tudo isso do app e para as chamadas de rede do social. No fim:
  // valor[]/CHAVE[] posicionais.
  AJ_HIST_CONTA, AJ_SOCIAL,
  // 2.0.2: ORDEM DOS ADD-ONS no automatico (fonteregra.h): a folha para subir e
  // descer add-ons e plugins, e "Usar a ordem" (Nao | Para desempatar | Ordem
  // estrita). POR PERFIL, so desta TV (o oficial nao tem chave equivalente). A
  // ordem mora em fonteregra.c; aqui so o modo. No fim: valor[]/CHAVE[] posicionais.
  AJ_FONTE_ORDEM, AJ_FONTE_ORDEM_USO,
  AJ_FONTE_TOCAR_CONFERINDO,
  AJ_FONTE_AQUECER,
  AJ_FONTE_CONFERIR_VARIAS,
  AJ_FONTE_PREPARAR,
  // 2.0.2 (#203): "Proximo episodio no Continuar". Ligado (padrao) = os 'a seguir' das
  // series entram na fileira; Desligado = so o que esta em andamento. Por perfil, local
  // (como AJ_CW_FONTE). No fim: valor[]/CHAVE[] posicionais.
  AJ_CW_PROXIMO,
  // #311: onde ficam os resultados do catalogo do Nuvio na busca (Primeiro | Por
  // ultimo | Desligado) e se cada grupo diz "de <fonte>". LOCAIS. No fim:
  // valor[]/CHAVE[] posicionais.
  AJ_BUSCA_NUVIO, AJ_BUSCA_ORIGEM,
  // #339: o arranjo dos Ajustes nesta TV. 0 = Painel (a grade de categorias e,
  // dentro delas, a arte ao lado da lista; o de sempre), 1 = Lista (categorias e
  // opcoes uma embaixo da outra, a explicacao logo abaixo da linha em foco).
  // LOCAL. No fim: valor[]/CHAVE[] posicionais.
  AJ_LAYOUT_AJUSTES,
  // #334: "Limite de espaço do P2P" do motor embutido (p2pmotor_teto_duro):
  // Automatico (o de sempre) ou 2/4/8/16 GB, sempre deixando 512 MB livres.
  // LOCAL (o disco e desta TV). No fim: valor[]/CHAVE[] posicionais.
  AJ_P2P_LIMITE,
  // #205: cache do motor embutido em pendrive USB (cai para interno). LOCAL.
  AJ_P2P_DESTINO,
  // #775: espera por metadados P2P. LOCAL.
  AJ_P2P_PRAZO_META,
  // #782: folha classica. LOCAL.
  AJ_FOLHA_CLASSICA,
  // #774: brilho fontes carregando. LOCAL.
  AJ_FONTE_CARGA_BRILHO,
  // #457: resumo fonte na ficha. LOCAL.
  AJ_DET_FONTE_ANTECIP,
  // #764: cache USB para direct/debrid. LOCAL.
  AJ_DIRECT_CACHE_USB,
  // #400: LOCAL, deste aparelho. No fim: valor[]/CHAVE[] posicionais.
  AJ_FONTE_ORDEM_ADDON,
  AJ_LEG_SYNC_AUTO, // local, ligada de fábrica; append-only
  AJ_LEG_MOSTRAR, // #425: local, append-only; 0 = so meus idiomas
  AJ_AVISO_LEGAL, // acao local, append-only
  AJ_HDR_UI, // #205: Brilho da interface em HDR (0 Automatico, 1 Desligado); local, append-only
  // #205: tela ao abrir o video. 0 = Cinema (a arte e o logo do titulo ate o
  // primeiro quadro), 1 = Detalhada (o cartao com fonte e passos). LOCAL, append-only.
  AJ_TELA_ABERTURA,
  // 2.0.2 (#326): "Minimo para entrar no Continuar". Antes era o 1% fixo (descoberta.c,
  // progresso.c, home.c). Padrao 1 = o comportamento de sempre. No fim: valor[]/CHAVE[]
  // sao posicionais.
  AJ_CW_MINIMO,
  // #338: tamanho do buffer do player (Android: LoadControl do ExoPlayer; webOS:
  // leitura a frente da conversao DTS/Dolby Vision). LOCAL. No fim: posicionais.
  AJ_BUFFER,
  // #329/#331: pular abertura/resumo e tocar o proximo sozinho (desligados por padrao).
  AJ_PULAR_ABERTURA,
  AJ_PULAR_RESUMO,
  AJ_PROXIMO_AUTO,
  // #329-ideia (PR #351): pular os creditos sozinho, so com inicio e fim reais do marcador. Desligado.
  AJ_PULAR_CREDITOS,
  AJ_PROXIMO_CONTAGEM, // #256: segundos locais; append-only
  AJ_INTERFACE_MODO, // local, append-only; TV=0, Mobile=1, Auto=2
  // Botao de microfone das buscas no .tpk (Voz.cs): Automatico (a TV que diz
  // nao ter microfone fica sem ele) / Ligado / Desligado. LOCAL, so na tela do
  // .tpk. No fim: valor[]/CHAVE[] posicionais.
  AJ_MIC_BUSCA,
  // #461: menu na lateral (0, o de sempre) ou numa barra no topo (1). Por
  // perfil, so desta TV. No fim: valor[]/CHAVE[] posicionais.
  AJ_MENU_TOPO,
  // 2.1 Conquistas (conquistasregra.h): chave geral, aviso depois dos creditos e
  // dica das secretas. LOCAIS, padrao Ligado. Append-only.
  AJ_CONQ_LIGADO, AJ_CONQ_AVISO, AJ_CONQ_DICAS,
  // #205: estilo das abas do cabecalho da colecao de streaming: Chips (0, o de
  // sempre), Menu suspenso, Barra central, Paginas. Por perfil, so desta TV.
  // No fim: valor[]/CHAVE[] posicionais.
  AJ_ABAS_ESTILO,
  // Android: teclado do app (grade) ou do sistema (IME). LOCAL, 0 = automatico
  // (o de sempre). No fim: valor[]/CHAVE[] posicionais.
  AJ_TECLADO_ANDROID,
  // #475: cor do contorno/sombra da legenda que o app desenha. Local, so desta
  // TV. No fim: valor[]/CHAVE[] posicionais.
  AJ_LEG_CONTORNO_COR,
  // Backend views: all failover preferences live in fontefalha, locally.
  AJ_FALHA_PROVEDORES, AJ_FALHA_PROVEDOR_ORDEM,
  AJ_FALHA_RD_LIMITE, AJ_FALHA_TB_LIMITE, AJ_FALHA_PM_LIMITE, AJ_FALHA_AD_LIMITE,
  AJ_FALHA_ADDONS, AJ_FALHA_ADDON_ORDEM, AJ_FALHA_ADDON_LIMITE,
  AJ_RETOMADA_MORNA, AJ_MANTER_PRAZO, // #492: append-only, local and independent
  // #338: tamanho do painel Estatisticas ao vivo ao abrir (0 = o ultimo usado,
  // 1 Completo, 2 Compacto, 3 Minimo). LOCAL, append-only.
  AJ_ESTAT_TAMANHO,
  // #366: discovery rows only, per profile on this device. Append-only.
  AJ_OCULTAR_FILMES_VISTOS,
  // Estatisticas ao vivo: o lado em que o painel fica (0 Direita, 1 Esquerda). LOCAL, append-only.
  AJ_ESTAT_LADO,
  AJ_DICASCONTROLE, // append-only action; preserves all stored option indices
  // Destaque: genero sob o logo (local). No fim: valor[]/CHAVE[] posicionais.
  AJ_HERO_GENERO,
  // #205: nome do add-on na tela Cinema da abertura. 1 = Desligado de fabrica. LOCAL, append-only.
  AJ_ABERTURA_ADDON,
  // Destaque: sinopse, nota do IMDb, ano e duracao, cada um no seu ajuste
  // (home.c, desenhaCopiaHero). LOCAIS, ligados de fabrica = o visual de
  // sempre. No fim: valor[]/CHAVE[] posicionais.
  AJ_HERO_SINOPSE, AJ_HERO_NOTAS, AJ_HERO_ANO, AJ_HERO_DURACAO,
  // A curadoria da fileira Herói (#205, curadoria.h). ACAO: um endereço.
  // Append-only, pelo mesmo motivo dos outros.
  AJ_CURADORIA_URL,
  // #508: o fundo da tela Cinema da abertura. 0 = Desligado, 1 = Arte (nitida
  // com veu), 2 = Arte borrada (o de sempre). LOCAL, append-only.
  AJ_ABERTURA_FUNDO,
  // Tamanho da sinopse do destaque (0 Normal, 1 Grande). LOCAL, append-only.
  AJ_HERO_SINOPSE_TAM,
  // #205: tamanho dos cards de episodio da pagina do titulo (Moderna). 0 Pequeno, 1 Medio (de fabrica), 2 Grande. LOCAL, append-only.
  AJ_EP_TAMANHO,
  AJ_FONTE_PRECARREGAR, // local, append-only; video e proximo episodio, desligado
  AJ_PROVEDORES_ESCOPO, // local, append-only; 0 = shared, 1 = separate for this profile
  AJ_MURAL_TITULOS, // #521: local, append-only; Mural tile titles, on by default
  AJ_AMIGOS_ESTILO, // local, append-only; Feed is the default
  AJ_FONTE_IDIOMA_AUDIO, // V_LIGA: 0 preferir o idioma do audio na escolha automatica; local, append-only
  // SEGUNDO IDIOMA DE AUDIO (dono, 15/10/2026): secondary_preferred_audio_language
  // do app oficial; a mesma lista e a regra da legenda secundaria (audioescolha.h:
  // a ordem do audio automatico). No fim: posicionais.
  AJ_AUD_LINGUA2,
#ifdef NV_ANDROID
  AJ_BAIXAR_REGISTRO, // acao local; no fim para preservar os IDs existentes
#endif
  // Shared source filters live in fontefalha.txt; appended device-local views.
  AJ_FILTROS_FONTES, AJ_FILTRO_TAM_MAX, AJ_FILTRO_GRUPOS,
  // Player-backed primary style views: no second copy in ajustes.txt.
  AJ_LEG1_TAMANHO, AJ_LEG1_FONTE, AJ_LEG1_COR, AJ_LEG1_OPACIDADE,
  AJ_LEG1_FUNDO, AJ_LEG1_POSICAO, AJ_LEG1_BORDA, AJ_LEG1_ATRASO,
  AJ_LEG1_NEGRITO, AJ_LEG1_COR_BORDA, AJ_LEG1_RESTAURAR,
  // Secondary additions inherit the main appearance unless explicitly chosen.
  AJ_LEG2_FONTE, AJ_LEG2_OPACIDADE, AJ_LEG2_POSICAO, AJ_LEG2_ATRASO,
  AJ_LEG2_NEGRITO, AJ_LEG2_COR_BORDA, AJ_LEG2_RESTAURAR,
  AJ_COLECAO_EXIBICAO, // #362: padrao das colecoes, por perfil neste aparelho
  AJ_PLAYER_EXTERNO,   // #501: Interno / Externo / Perguntar (so Android)
  AJ_TRAILER_AUDIO,    // idioma do audio do trailer (local, append-only)
  AJ_PLAYER_ANIME,     // #205: Player so para anime (0 = Igual ao Player; local)
  AJ_ABERTURA_ESTILO,  // #205: tela de abertura, 0 = Centro (A3), 1 = Canto (B3); local, append-only
  AJ_MENU_CARTAZ,      // Device-local, append-only: 0 On (default, enriched card), 1 Off (side list only).
  AJ_TITULO_FIL,       // #205: titulo das fileiras da Home, 0 Classico, 1 Ilha, 2 Editorial, 3 Acento; local, append-only
  AJ_VIDRO_QUALIDADE,  // glass quality: 0 Automatica (frost + governor), 1 Desempenho (smoked, no blur), 2 Alta (frost); local, append-only
  AJ_FUNDO_DIN,        // #205: fundo da Dinamica, 0 = Cinza, 1 = Cor, 2 = Imersivo, 3 = Cinza escuro, 4 = Brilho; local, append-only
  AJ_FUNDO_DIN_COR,    // #205: a cor do fundo "Cor" (indice de FUNDO_DIN_TEMA); local, append-only
  AJ_ESCALA_TEXTO,     // text and component scale (gfx.h): 85/90/100/110/120/130%, default 100%; local, append-only
  // MEMORIA DA FONTE (dono, 15-16/10/2026). Prefer Binge Group (a escolha a
  // mao valendo para o titulo inteiro E a memoria do automatico, fontepref.h)
  // e Reuse Binge Group (o mesmo entre sessoes): Ligado, Ligado, o
  // comportamento de antes. Reuse Last Link (fontevolta.h): Ligado, 24 h
  // (dono: ligado de fabrica). LOCAIS. No fim: posicionais.
  AJ_FONTE_GRUPO, AJ_FONTE_GRUPO_SESSOES,
  AJ_LINK_REUSAR, AJ_LINK_PRAZO,
  AJ_DET_ESPACO,       // title page row spacing (detail.h): 0 Compacto, 1 Normal (default), 2 Confortavel; local, append-only
  AJ_FOCO_ESTILO,      // focus style: 0 Claro (default), 1 Discreto; local, append-only
  AJ_NT_ORDEM,         // local rating-source reorder sheet; append-only
  AJ_ARTE_TOM,         // Device-local, append-only: 0 Vivid (unchanged), 1 Light.
  AJ_PALCO_FUNDO,      // Device-local, append-only: PALCO_* (ajustes.h).
  // FONTES POR URL (Guia de TV, M9, ltv.h): listas M3U e guias XMLTV deste
  // perfil. AJ_URL_LISTA escolhe uma das ja cadastradas (so o nome e o host na
  // tela, nunca a URL: ela pode levar usuario e senha), os dois ADD abrem o
  // teclado (TV ou celular) e REM remove a escolhida. Estado em
  // ltv-urls-p<N>.txt, nunca em ajustes.txt. No fim: valor[]/CHAVE[] posicionais.
  AJ_URL_LISTA, AJ_URL_M3U_ADD, AJ_URL_XMLTV_ADD, AJ_URL_REM,
  AJ_NT_EP,            // episode card rating: 0 Follow title line, 1 IMDb, 2 TMDB, 3 Both, 4 Off; local, append-only
  AJ_LIVETV_SUGERIR,   // Live TV: Jev suggests sections for channels with none (livecat.h); default on; local, append-only
  AJ_AUDIO_OFFSET,     // #578: device-local converted audio offset, append-only
  AJ_XTREAM_CONEXOES,  // Stored with this IPTV account, not global settings.
  AJ_AMPLIAR_UI,      // Device-local output scaler, append-only; Automatic by default.
  AJ_GUIA_FONTE, AJ_GUIA_RECARREGAR, AJ_M3U_URL, AJ_M3U_EPG, AJ_M3U_LIMPAR,
  AJ_IPTV_CONTA, AJ_IPTV_ADD_XTREAM, AJ_IPTV_ADD_M3U, AJ_IPTV_ADD_STALKER,
  AJ_IPTV_NOME, AJ_IPTV_ATIVA, AJ_IPTV_REMOVER,
  AJ_IPTV_LISTA_XTREAM, AJ_IPTV_LISTA_M3U, AJ_IPTV_LISTA_STALKER,
  AJ_IPTV_ACOES, AJ_IPTV_EXCLUIR, AJ_IPTV_SALVAR, AJ_IPTV_CANCELAR,
  AJ_GUIA_ORDEM, AJ_IPTV_ORDEM, AJ_EPG_MEMORIA, AJ_GUIA_CATEGORIAS,
  AJ_BIB_HOME,        // #507: Library row on Home; default off; per profile on this device, append-only
  AJ_AMPLIACAO_ALGO,  // Device-local upscaling algorithm, append-only; automatic by default.
  AJ_AMPLIACAO_NITIDEZ, // Device-local RCAS sharpness for SGSR sharp / FSR 1, append-only.
  AJ_HDR_INTERFACE,    // Experimental Android HDR output; device-local
  AJ_LIMPAR_CACHE,
  AJ_TUNNELING,        // Android-only, device-local; off by default, append-only.
  AJ_DV7, // independent P7 conversion, append-only
  AJ_HDR10P_STRIP, // #605: strip HDR10+ dynamic metadata (play as HDR10), device-local, off by default
  // REGISTRO NA REDE LOCAL (logrede.h, dono 16/10 e 20/10): Desligado. LOCAL, append-only.
  AJ_LOG_REDE,
  // Fileira de formato do player (4K, HDR, Atmos, idioma do audio; player.c,
  // fileiraFormato): o estilo. LOCAL (o web nao tem). No fim:
  // valor[]/CHAVE[] posicionais.
  AJ_PLR_FORMATO,
  // PERFIL INFANTIL (perfilinfantil.h): marca do perfil ativo, local a esta TV.
  // O estado NAO mora em valor[]: e perfil_infantil_ativo(), reescrito a cada
  // quadro (como Perfil pesquisavel). No fim: valor[]/CHAVE[] posicionais.
  AJ_PERFIL_INFANTIL,
  // DIARIO NA CONTA (diarionuvem.h): espelho do modulo do diario, nada guardado
  // aqui (chave com "-"). No fim: valor[]/CHAVE[] posicionais.
  AJ_DIARIO_NUVEM,
  // Comentarios do Trakt no painel de pausa (pausacom.h). LOCAL (o web nao tem),
  // ligado de fabrica. No fim: valor[]/CHAVE[] posicionais.
  AJ_PAUSA_COMENTARIOS,
  // Notas (IMDb, Rotten Tomatoes...) no painel de pausa. LOCAL, ligado de fabrica.
  AJ_PAUSA_NOTAS,
  // Elenco (fotos, nomes e papeis) no painel de pausa. LOCAL, DESLIGADO de fabrica.
  AJ_PAUSA_ELENCO,
  // Onde a fileira de formato fica: embaixo do titulo ou no canto ("Original").
  AJ_PLR_FORMATO_POS,
  // Mostrar o codec do audio (E-AC-3, DTS-HD MA...) na fileira de formato. LOCAL, ligado de fabrica.
  AJ_PLR_CODEC,
  AJ_SUAVIZAR_DEGRADES, // Device-local, append-only: Automatic / Strong / Off.
  // #641: casamento da taxa de quadros (AFR) no Android, via
  // preferredDisplayModeId da janela. LOCAL, append-only: V_AFR, 0 = Desligado.
  AJ_AFR,
  // Hero logo and information size (0 Normal, 1 Grande, 2 Muito grande). LOCAL, append-only.
  AJ_HERO_TAMANHO,
  AJ_DET_TOPO, // append-only; profile-local title hero mode
  AJ_DET_ELENCO_VISTO,
  // PREVIA GRANDE NO GUIA TV (pedido do dono sobre o mock v5: "deixar o
  // preview que nem da hoje"). Desligado = o layout do mock (cartao 560x315 a
  // direita do heroi); ligado = o preview grande 800x450 do guia atual. So o
  // tamanho/posicao do preview muda; a ficha reflui a esquerda. Por perfil,
  // como as outras opcoes do guia. No fim: valor[]/CHAVE[] posicionais.
  AJ_GUIA_PREVIA_GRANDE,
  AJ_AUD_ORIGINAL, // Independent preference; language selection remains intact.
  AJ_AUDIO_NORMALIZAR, // PCM normalization; passthrough remains untouched.
  AJ_DEBRID_LIGADO, AJ_ADDONS_LIGADO, AJ_LEG_ESTILO_LIGADO,
  AJ_HERO_PASTA_DETALHES, // Append-only: folder hero details, local and enabled by default.
  AJ_GUIA_PREVIA_DESTACAR, AJ_GUIA_PREVIA_SOM, AJ_GUIA_DIAS,
  AJ_FONTE_OCULTAR_DV, AJ_FONTE_OCULTAR_AUDIO, AJ_FONTE_OCULTAR_VIDEO, // Device-local, append-only.
  AJ_TV_HOME, // Device-local, append-only; enabled by default.
  AJ_NUVIO_BACKEND_URL, // Servidor Nuvio personalizado; nuvio-backend.txt; append-only.
  AJ_PS_TAMANHO, // Device-local profile avatar size; append-only.
  AJ_LIVETV_AGRUPAR, // Profile-local, append-only; enabled by default.
  AJ_MENU_ESPORTES, // Device-local menu visibility; append-only, enabled by default.
  // feat/mkv-chapter-segments: capitulos do arquivo no player (marcas na barra,
  // nome do capitulo e a fileira do CIMA). LOCAL, DESLIGADO de fabrica, append-only.
  AJ_CAPITULOS,
  // Client ID PESSOAL do Anime-Skip (segfontes.h). O valor mora em
  // animeskip.txt (dados), por aparelho; vazio usa o da conta Nuvio. Append-only.
  AJ_ANIMESKIP_ID,
  // MINIATURAS: QUEM as fornece (seekr.h / openseek.h). 0 = Seekr.tv (o de
  // sempre: instalacoes antigas nao mudam), 1 = OpenSeek, servidor proprio da
  // pessoa. Ligar/desligar continua sendo AJ_SEEKR_LIGADO. LOCAL, append-only.
  AJ_PREVIA_PROVEDOR,
  // OpenSeek: endereco, pareamento (OSP1) e a linha de estado. Acoes; o que
  // guardam mora em openseek.txt (dados), so desta TV, como o seekr.txt.
  AJ_OPENSEEK_SERVIDOR, AJ_OPENSEEK_PAREAR, AJ_OPENSEEK_ESTADO,
  // Aparelho CONVIDADO de uma biblioteca compartilhada: a fonte em uso e os ajustes so deste aparelho.
  AJ_OPENSEEK_COMPART, AJ_OPENSEEK_AJ_M30, AJ_OPENSEEK_AJ_M5, AJ_OPENSEEK_AJ_M1, AJ_OPENSEEK_AJ_P1, AJ_OPENSEEK_AJ_P5, AJ_OPENSEEK_AJ_P30, AJ_OPENSEEK_DESFAZER, AJ_OPENSEEK_REJEITAR,
  AJ_MINIATURA_RES,
  // Matis94 (Nuvio_webOS_2.0.8.6): avisos de atualizacao desta TV. Append-only.
  AJ_UPDATE_NOTIFICATIONS,
  // Matis94: abrir no ultimo perfil disponivel. Append-only.
  AJ_REMEMBER_PROFILE,
  // Matis94: botoes de pular por trecho, por perfil desta TV.
  AJ_SHOW_SKIP_INTRO, AJ_SHOW_SKIP_RECAP, AJ_SHOW_SKIP_CREDITS,
  // DIAGNOSTICO: cartao de download do registro (botao azul no painel do
  // registro), opt-in e so desta TV. Desligado, so o cartao some: o registro
  // comum e a pagina local continuam exatamente iguais.
  AJ_DIAGNOSTICS_QR,
  // Posicao da fileira de selos no cartao "Do add-on": 0 Topo / 1 Embaixo.
  // LOCAL, append-only (port do upstream 684461355).
  AJ_SOURCE_BADGE_POSITION,
  // Experimental P7 mapping preservation (dolby_vision To81MappingPreserved).
  // LOCAL, append-only, DESLIGADO de fabrica.
  AJ_DV7_MAPPING,
  // Audio on the webOS Dolby Vision path: Original (default) / AAC / Dolby
  // Digital. Matis94 89433220e + 115f3a0c0. LOCAL, append-only.
  AJ_DV_AUDIO,
  AJ_MP4_BD_TEST, // webOS experimental recovery, local, Off by default
  AJ_EXT_AUDIO, AJ_EXT_AUDIO_CACHE, AJ_EXT_AUDIO_PASSO, AJ_EXT_AUDIO_GRANDE, AJ_EXT_AUDIO_MODO, AJ_EXT_AUDIO_SERIE, AJ_EXT_AUDIO_SEGUIR, AJ_EXT_AUDIO_AVISO, AJ_EXT_AUDIO_AUTO,
  // HTTP connections of this TV (Matis94 a2e37e8f5), append-only, local.
  AJ_BUFFER_NATIVE_CONNECTIONS, AJ_BUFFER_CONVERSION_CONNECTIONS,
  // Player buffer telemetry + remote toggles (Matis94 C3), append-only, local.
  AJ_BUFFER_DADOS, AJ_RAM_OVERLAY, AJ_RAM_VERDE, AJ_BUFFER_RAM_REDUZ,
  // #797: quantos titulos o carrossel do destaque percorre (HOME_HERO_LISTA
  // era fixo em 10). LOCAL, append-only.
  AJ_HERO_LISTA,
  // Botao flutuante "Pular cena" em trechos pos-creditos. LOCAL, append-only (#342).
  AJ_SHOW_SKIP_CENA,
  AJ_AJUSTES_DO_PRINCIPAL,  /* #679 append-only */
  // #743: "Evitar legendas SDH". Ligado = a escolha automatica nunca pega uma
  // faixa de SDH/CC ([efeitos sonoros], nome do falante): preferida uma faixa
  // comum/completa do mesmo idioma; se so houver SDH, cai na de addon em vez
  // dela. A escolha a mao continua livre. LOCAL, desligado, append-only.
  AJ_LEG_EVITAR_SDH,
  // Android-only: black letterbox bars on Surface margins (#768), local, off.
  AJ_BARRAS_PRETAS,
  // .tpk (PR 734 etapa D): motor novo de legenda ASS (libass NEON) ligado de
  // fabrica; Desligado volta ao motor de antes de 23/10. LOCAL, append-only.
  AJ_ASS_MOTOR,
  // FAROL (#27): "Avisos do Farol" em Ajustes › Sobre e ajuda.
  // 1 (padrao) = Ligado; 0 = So quando eu abrir. LOCAL, append-only.
  AJ_FAROL_AVISOS,
  // FAROL (#23): entrada manual "Farol" em Ajustes › Sobre e ajuda.
  // Acao, append-only.
  AJ_FAROL,
  // FAROL (#51): configuracoes do gosto em Ajustes › Sobre e ajuda. Append-only.
  AJ_FAROL_RECOMENDAR,
  AJ_FAROL_APRENDEU,
  AJ_FAROL_ZERAR,
  AJ_FAROL_LLM_SO_ESTA_TV,
  AJ_AMIGOS_PERFIS, // Account-profile friends action; append-only.
  // Tela ambiente ao pausar (ambiente.h, NuvioTV#4142): a arte do titulo por
  // baixo do painel de pausa. LOCAL, ligado de fabrica, append-only.
  AJ_PAUSA_AMBIENTE,
  // Legenda temporaria (legtemp.h): sem legenda ligada, ela aparece sozinha ao
  // mutar e ao voltar alguns segundos. LOCAL, ligado, append-only.
  AJ_LEG_TEMPORARIA,
  // "O que eu perdi?" (pesquisa 4.3): botao no player que resume o titulo ate
  // o minuto atual a partir da legenda, com o Gemini e a chave DO USUARIO.
  // AJ_PERDI liga/desliga (LOCAL, V_LIGA, padrao Ligado; sem chave o botao
  // nao aparece). AJ_PERDI_CHAVE e acao: o valor mora em gemini.txt (dados),
  // por aparelho, nunca no ajustes.txt nem na conta. Append-only.
  AJ_PERDI,
  AJ_PERDI_CHAVE,
  // Kit de Home importavel por URL (homekit.h). ACAO: um endereco; vazio
  // remove o kit. Por perfil, nesta TV (kit-home-p<N>.json). Append-only.
  AJ_KIT_HOME,
  // Legenda ASS com estilo em TV fraca, FORA do .tpk (asspeso.h; no .tpk o
  // assperf ja responde por resolucao e libass, entao fica escondido).
  // Automatico = o libass perde resolucao enquanto a cena pesa; Sempre
  // completo = como era antes; Texto simples = sem libass para o ASS do
  // autor. LOCAL, append-only.
  AJ_LEG_ASS_PESO,
  // "Abrir tocando" (Ligou, tocou — minhanoite.h): ligado, o app abre na Minha
  // noite em vez da Home. Decisao do dono: opcional. LOCAL, desligado, append-only.
  AJ_ABRIR_TOCANDO,
  AJ_LOGIN_CODIGO, // 2.1: 6-digit helper code on the sign-in screen. LOCAL, append-only; on by default.
  // Vai tocar nesta TV (4.2): registro anonimo de compatibilidade. LOCAL,
  // desligado ate a pessoa aceitar na tela de consentimento do Farol
  // (farolconsentui.c, linha "Compartilhar compatibilidade"). Append-only.
  AJ_VAITOCAR,
  // Timeshift local da TV ao vivo (timeshift_regras.h): o canal que passa pelo
  // proxy de TS tambem e gravado no pendrive, para pausar e voltar. LOCAL,
  // desligado (grava no disco da pessoa), append-only.
  AJ_TIMESHIFT_LOCAL,
  // "Peca como fala" (pesquisa 4.5): o celular pareado pede em texto livre e a
  // TV mostra tres titulos (pecatv.h). AJ_PECA liga/desliga (LOCAL, V_LIGA,
  // padrao Ligado: nada acontece ate parear). AJ_PECA_PAREAR e acao: abre o
  // cartao do QR. Append-only.
  AJ_PECA,
  AJ_PECA_PAREAR,
  // 2.1: night mode / dialogue clarity (modonoite.h). LOCAL (the audio path is
  // this TV's), append-only, default Desligado.
  AJ_MODO_NOITE,
  // Marcar cena (pesquisa 4.7): tecla no player guarda o instante. LOCAL, ligado.
  AJ_MARCAR_CENA,
  // Sessao: a sala decide pelo celular (salaui.h). Acao, append-only.
  AJ_SESSAO_SALA,
  // Nuvio Casa (casa.h), LOCAIS, append-only. USAR: a TV sem motor procura um
  // ajudante na rede (ligado de fabrica; so age com o P2P ligado e sem endereco).
  // AJUDAR: este aparelho abre uma porta na rede local (DESLIGADO de fabrica).
  AJ_CASA_USAR, AJ_CASA_AJUDAR,
  // Onda 2 / TV Pro (bloco-07), append-only (sem /* */ no enum para o ajustes_secoes.py).
  AJ_GUIA_NOMES_LIMPOS,
  AJ_GUIA_TRANSPARENTE,
  AJ_TELA_INICIAL,
  AJ_PERFIL_LIVETV,
  AJ_ESPORTES_SEM_SPOILER,
  AJ_ESPORTES_AUTOSINTONIA,
  AJ_AUDIO_PASSTHROUGH,
  AJ_BITSTREAM_TRUEHD,
  AJ_BITSTREAM_DTSHD,
  AJ_BITSTREAM_EAC3,
  AJ_COR_PLAYER_VERMELHA,
  AJ_COR_PLAYER_VERDE,
  AJ_COR_PLAYER_AMARELA,
  AJ_COR_PLAYER_AZUL,
  AJ_COR_GUIA_VERMELHA,
  AJ_COR_GUIA_VERDE,
  AJ_COR_GUIA_AMARELA,
  AJ_COR_GUIA_AZUL,
  AJ_DVR_SMB_ATIVO,
  AJ_DVR_SMB_HOST,
  AJ_DVR_SMB_SHARE,
  AJ_DVR_SMB_USER,
  AJ_DVR_SMB_PASS,
  AJ_DVR_SMB_TESTAR,
  AJ_LEG1_FUNDO_OPAC, AJ_LEG1_ESPACO,
  AJ_SENSE_SEGURAR_ILHA,
  AJ_SENSE_BYOK_PROVEDOR,
  AJ_SENSE_BYOK_CHAVE,
  AJ_SENSE_BYOK_APAGAR,
  AJ_SRV_GUIADO,
  AJ_DORMIU,         // "Pegou no sono" (dormiu.h): local, ligado de fabrica.
  AJ_KIT_HOME_REMOVER,
  // Android PCM surround downmix. Device-local and disabled by default; append-only.
  AJ_ANDROID_ESTEREO,
  AJ_DET_PROG_TRILHA,
  // Fluxo 02 · P-01 (Kfdu2): o estilo da pagina de detalhe do titulo na TV.
  // 0 Orbit (padrao) · 1 Tabs · 2 Stage · 3 Showcase. Por aparelho/perfil.
  AJ_PAGINA_ESTILO,
  AJ_LEG_QUEIMAR,
  // "From another source" (2.0.9, #866): copies of one file shown once, and
  // sort like the addons. LOCAL, append-only.
  AJ_EXT_AUDIO_COPIAS, AJ_EXT_AUDIO_ORDEM,
  // Sincronia por audio (Android): ler os trechos do filme a frente tambem em
  // rede movel (Reshaped: "sampling on mobile data"). LOCAL, append-only, Desligado (2.0.9).
  AJ_LEG_SYNC_AUDIO_MOVEL,
  // #494: envio voluntario de marcadores. O toggle e LOCAL, desligado de
  // fabrica; as duas linhas seguintes sao acoes/credenciais em dados, nunca
  // valores posicionais na conta. Append-only.
  AJ_INTRO_ENVIO,
  AJ_INTRODB_CHAVE,
  AJ_ANISKIP_CONTRIB_ID,
  // Acabamento dos cartoes da Home (dono, 24/12/2026): Padrao, Cristal ou
  // Projecao. Tomou o lugar do "Brilho dos cartoes" (o halo saiu de vez), com
  // chave nova no disco. LOCAL, Padrao de fabrica.
  AJ_CARTAO_ACAB,
  // Calibrar a interface (calibra.h; dono, 25/12/2026): a acao e os dois niveis que ela
  // acerta. LOCAIS: sao deste painel. Normal de fabrica nos dois.
  AJ_CALIBRAR,
  AJ_LUZ_FUNDO,
  AJ_TEXTO_BRILHO,
  // Personalizacao dos Ajustes (dono, 25/12/2026): o fundo na cor de destaque
  // (Desligado de fabrica). LOCAL, append-only.
  AJ_FUNDO_ACENTO,
  // Celulares do companion em Conta e servicos (dono, 25/12/2026). Acao; append-only.
  AJ_CEL_CONECTAR,
  // Armazenamento em Esta TV (dono, 25/12/2026): quanto espaco ha e o que o ocupa. Acao; append-only.
  AJ_ARMAZENAMENTO,
  // O que vai para onde (dono, 25/12/2026). LOCAL, append-only.
  AJ_GRAV_LUGAR, AJ_CACHE_AUTO, AJ_COPIA_AJUSTES, AJ_COPIA_TRAZER,
  // Tailscale dentro do app, em Servidores (dono, 26/12/2026). Acao; append-only.
  AJ_TAILNET,
  // Celular pareado na Busca e no Spotlight (dono, 25/12/2026): Perguntar | Sempre |
  // Nunca chamar o celular no lugar do teclado. LOCAL, append-only.
  AJ_BUSCA_CELULAR,
  // Peso da hora na capsula do relogio (dono, 27/12/2026): Normal (24/500) ou
  // Negrito (24/700), na mesma capsula. LOCAL, append-only.
  AJ_RELOGIO_PESO,
  // Forma dos cartoes (dono, 26/12/2026): o que "Automatico" quer dizer nas fileiras de
  // catalogo, do servidor e do Sense. A fileira que a pessoa mudou uma a uma nao muda.
  AJ_CARTAO_FORMA,
  // Equipamentos e capacidades (Fluxo 08 · EQ A1..L6). Acao; append-only.
  AJ_EQUIPAMENTOS,
  // Fluxo 11: controles e informacoes do player de filmes e series, por perfil nesta TV.
  AJ_PLR_BOTOES_LADO, AJ_PLR_INFO_POS,
  // Turbo da TV ao vivo nas TVs (liveturbo.h): baixa os segmentos HLS em paralelo.
  // LOCAL (a rede e desta casa), Ligado, append-only.
  AJ_LIVETV_TURBO,
  // #1307: espelho da preferencia cwRetomarAutoLocal; o estado real nao mora
  // em valor[]. Append-only, como os demais.
  AJ_CW_RETOMAR_AUTO,
  AJ_TMDB_POSTER,
  // #1538: quanto da legenda a traducao IA cobre. 0 = da posicao atual em
  // diante (padrao, menos cota); 1 = episodio inteiro, frente e o trecho
  // que ficou para tras no mesmo ritmo. LOCAL, append-only.
  AJ_TRAD_FLUXO,
  AJ_HOME_RTL,   // #260: local, append-only
  AJ_BIB_FUNDO,  // PR 13b: Fundo da Biblioteca (0=Preto, 1=Cor de destaque). LOCAL, append-only.
  // Quando a fonte falha e so resta outro corte: Perguntar | Automatico |
  // Manual. LOCAL desta TV, append-only.
  AJ_OUTRO_CORTE,
  AJ_N
} OpcaoId;
#define AJ_OPENSEEK_ULT AJ_OPENSEEK_REJEITAR
_Static_assert(DEBRID_RD == 0 && DEBRID_TB == 1 && DEBRID_PM == 2 && DEBRID_AD == 3,
               "Native provider Settings caps retain their persisted service IDs");

// "Pacote de selos": so o TAMANHO importa aqui (3 pacotes + "Do Nuvio"); o texto
// de cada valor vem de selospacote_nome (textoValor / uxValorTexto).
static const char *V_GRAV_LUGAR[] = { "Pendrive, se houver", "Esta TV" };
static const char *V_COPIA_AJ[] = { "No pendrive", "Não copiar" };
static const char *V_PROVEDORES_ESCOPO[] = { "Compartilhada neste aparelho", "Separada para este perfil" };
static const char *V_HDR_UI[] = { "Automático", "Desligado" };
static const char *V_LEG_MOSTRAR[] = { "Só meus idiomas", "Todas" };
static const char *V_SELOS_PACOTE[] = { "Do Nuvio", "Pacote 1", "Pacote 2", "Pacote 3" };

// Selo de assistido: a ordem e a do disco (0 = Ligado do V_LIGA antigo vira Icone,
// 1 = Desligado continua), entao o que ja foi gravado nao precisa migrar.
static const char *V_EP_TAMANHO[] = { "Pequeno", "Médio", "Grande" };
static const char *V_FOCO_ESTILO[] = { "Claro", "Discreto" };
static const char *V_SELO_VISTO[] = { "Ícone", "Desligado", "Escrito" };
// "Listas e guias por URL": so o TAMANHO importa (nenhuma + LTV_URLS_MAX); o texto
// de cada valor vem de urlTextoValor.
static const char *V_URL_LISTA[] = { "Nenhuma", "1", "2", "3", "4", "5", "6", "7", "8" };

static const char *V_ICONE_APP[ICONEAPP_N] = {
  "Original", "Fênix", "N verde-água", "TV laranja", "N pixel",
  "Play tricolor", "Arco", "TV viva", "Clube retrô", "Arcade N",
};
static const char *V_FONTE_ORDEM_ADDON[] = { "Por qualidade", "Do add-on" };
static const char *V_TELA_ABERTURA[] = { "Cinema", "Detalhada" };
static const char *V_PS_TAMANHO[] = { "Pequeno", "Médio", "Grande" };
static const char *V_ABERTURA_FUNDO[] = { "Desligado", "Arte", "Arte borrada" };
static const char *V_ABERTURA_ESTILO[] = { "Centro", "Canto" };
static const char *V_ARTE_TOM[] = { "Vívido", "Claro" };
static const char *V_NT_EP[]    = { "Como na linha do título", "IMDb", "TMDB", "IMDb + TMDB", "Desligado" };
static const char *V_PALCO_FUNDO[] = { "Cortina", "Como está", "Só arte", "Preto", "Aura", "Tríptico", "Monumento" };
static const char *V_TITULO_FIL[] = { "Clássico", "Ilha", "Editorial", "Acento" };
static const char *V_DEGRADES[] = { "Automático", "Forte", "Desligado" };
static const char *V_AFR[] = { "Desligado", "Automático" };
static const char *V_VIDRO_QUALIDADE[] = { "Automática", "Desempenho", "Alta" };
static const char *V_CARTAO_ACAB[] = { "Padrão", "Cristal", "Projeção" };
// Indices de ajustes_fil_forma(); a traducao para FIL_TIPO_* e de home.c (formaGeral).
static const char *V_FIL_FORMA[] = { "Automática", "Pôsteres", "Rico", "Pôster grande", "Paisagem média", "Faixa com título", "Destaque 4:3", "Palco" };
static const char *V_LUZ_FUNDO[] = { "Mínimo", "Mais suave", "Normal", "Forte" };
static const char *V_TEXTO_BRILHO[] = { "Mais suave", "Normal", "Mais claro", "Máximo" };
static const char *V_FUNDO_DIN[] = { "Cinza", "Cor", "Imersivo", "Cinza escuro", "Brilho" };
// A cor do fundo "Cor" sai da paleta do acento (TEMA_ACENTO), em ordem de
// matiz. Sem o Branco (o fundo e escuro) e sem os dinamicos. Os nomes sao os
// de V_TEMA, ja traduzidos; o indice gravado e o desta lista (append-only).
static const char *V_FUNDO_DIN_COR[] = {
  "Carmesim", "Vinho", "Rosa", "Âmbar", "Dourado", "Champagne", "Ouro rosé",
  "Esmeralda", "Sálvia", "Jade", "Petróleo", "Azul ártico", "Oceano", "Índigo",
  "Lavanda", "Violeta", "Grafite"
};
static const unsigned char FUNDO_DIN_TEMA[] = { 1, 19, 6, 5, 7, 16, 9, 4, 17, 8, 20, 10, 2, 21, 18, 3, 11 };
#define FUNDO_DIN_N_COR ((int)(sizeof FUNDO_DIN_TEMA / sizeof *FUNDO_DIN_TEMA))
#define FUNDO_DIN_COR_PADRAO 12   // Oceano
_Static_assert(sizeof V_FUNDO_DIN_COR / sizeof *V_FUNDO_DIN_COR == sizeof FUNDO_DIN_TEMA,
               "V_FUNDO_DIN_COR: um nome por linha de FUNDO_DIN_TEMA");
static const char *V_QUALIDADE[] = { "Automática", "4K", "1080p", "720p" };
static const char *V_EXT_CACHE[] = { "Mostrar apagadas", "Ocultar" };
static const char *V_EXT_PASSO[] = { "10 ms", "50 ms", "100 ms" };
static const char *V_EXT_MODO[] = { "Arquivo inteiro", "Só áudio" };
static const char *V_LIGA[]      = { "Ligado", "Desligado" };
/* "Legenda ASS com estilo" so existe onde o libass desenha E o assperf nao
 * responde: webOS e .wgt. Sem libass (Android, builds de mesa) nao ha o que
 * pesar; no .tpk/.tpk40 (e nos testes NV_ASS_NOVO) o Estilo da faixa ASS ja
 * tem resolucao e libass. O enum e as tabelas ficam iguais em toda build. */
#if defined(NV_ASS_LIBASS) && !defined(NV_TPK) && !defined(NV_TPK40) && !defined(NV_ASS_NOVO)
#define AJ_ASS_PESO_AQUI 1
#else
#define AJ_ASS_PESO_AQUI 0
#endif
static const char *V_ASS_PESO[]  = { "Automático", "Sempre completo", "Texto simples" };   // = ASSPESO_*
static const char *V_FAROL_AVISOS[] = { "Só quando eu abrir", "Ligado" };
static const char *V_SEGURAR_ILHA[] = { FT_AJ_SENSE_SEGURAR_SENSE, FT_AJ_SENSE_SEGURAR_CENTRAL };
static const char *V_BYOK_PROV[] = { FT_SENSE_BYOK_SERVIDOR, FT_SENSE_BYOK_GEMINI, FT_SENSE_BYOK_OPENAI, FT_SENSE_BYOK_CLAUDE, FT_SENSE_BYOK_GROQ };
static const char *V_SOURCE_BADGE_POSITION[] = { "No topo", "Embaixo" };
static const char *V_GUIA_INICIO[] = { "Ao destacar", "Ao selecionar" };
static const char *V_GUIA_DIAS[] = { "Um dia", "Três dias", "7 dias" };
// Chapters in the player, per kind of title: the value IS the set (bit 1
// movies, 2 shows, 4 anime; 0 off). The row shows the translated names
// (textoValor) and OK opens a check sheet (capFolha), owner 25/11.
static const char *V_CAP_TIPOS[]  = { "Desligado", "Filmes", "Séries", "Filmes e séries", "Anime",
                                      "Filmes e anime", "Séries e anime", "Todos" };
static const char *V_LIGA_AUTO[] = { "Ligado", "Desligado", "Automático" };
// Estilo da fileira de formato do player; o indice e o PLR_FMT_* de ajustes.h
// e o gravado em "plrFormatoLocal".
static const char *V_PLR_FORMATO[] = { "Texto", "Pílula", "Marcas", "Selos", "Desligado" };
// Posicao da fileira; o indice e o PLR_POS_* de ajustes.h e o gravado em "plrFormatoPosLocal".
static const char *V_PLR_FORMATO_POS[] = { "Embaixo do título", "Original" };
// TRAILER DO CARTAZ EM FOCO EM TRES MODOS (dono, 07/10/2026). O indice e o
// AJ_TRAILER_CARTAZ_* de ajustes.h e o gravado em "trailerCartazModo"; a chave
// antiga (V_LIGA, a mesma do web) migra no carregar (focoTrailerMigrar) e a
// conta continua vendo um booleano (chaveConta, textoDoValor).
static const char *V_FOCO_TRAILER[] = { "Desligado", "Tela cheia", "No card" };
// Medidor de desempenho NA ILHA DO RELOGIO (desempenho.h, 03/10). O indice e o
// gravado em "medidorFormaLocal"; a chave antiga (V_LIGA) migra no carregar.
static const char *V_MEDIDOR[]   = { "Desligado", "Mínimo", "Menor", "Grande" };
static const char *V_LIVETV_RES[] = { "Automática", "4K", "1080p", "720p", "SD" };
static const char *V_LIVETV_FMT[] = { "Automático", "HLS (.m3u8)", "TS (.ts)" };
static const char *V_LIVETV_ESPERA[] = { "Automática", "25 s", "45 s" };
// Canto do relogio. 0 = Automatica (o de sempre: esquerda, e direita no layout
// Dinamica, onde a pilula da barra lateral ocupa o canto esquerdo). 1 e 2 sao
// escolha explicita; Esquerda no layout Dinamica fica AO LADO da pilula.
static const char *V_RELOGIO_POS[] = { "Automática", "Esquerda", "Direita" };
// Indice gravado em fontePrazoLocal; ver ajustes_fonte_prazo_ms.
// Indices gravados em fontePrioridadeLocal / fonteHdrLocal (ajustes_fonte_prioridade/_hdr).
static const char *V_FONTE_PRIORIDADE[] = { "Equilíbrio", "Qualidade máxima", "Começar rápido", "Do add-on" };
static const char *V_FONTE_HDR[] = { "Preferir", "Indiferente", "Evitar" };
// 2.0: "ate 30 s" (dono, 05/10). Indices = esmaecer.h (ESM_ESCOLHAS); o
// ajuste nunca saiu numa versao publicada, entao os indices antigos nao migram.
static const char *V_ESMAECER[] = { "Desligado", "30 s", "1 min", "2 min", "5 min", "10 min" };
static const char *V_DESCANSO_ESTILO[] = { "Vitrine", "Relógio", "Só escurecer" };
// Faixa de tamanho: o INDICE e o gravado; ajustes_tamanho_*_gb() devolve os GB.
static const char *V_TAMANHO_GB[] = { "Sem limite", "1 GB", "2 GB", "4 GB", "8 GB", "15 GB", "30 GB" };
static const int   TAMANHO_GB[]   = { 0, 1, 2, 4, 8, 15, 30 };
static const char *V_RELOGIO_PESO[] = { "Normal", "Negrito" };
static const char *V_RELOGIO_12H[] = { "24 horas", "12 horas (AM/PM)" };
static const char *V_LAYOUT_AJUSTES[] = { "Painel", "Lista" };   // #339
static const char *V_DESCANSO_FONTE[]  = { "Catálogo", "Minha lista e Continuar", "Escolhas do Sense" };
static const char *V_BRILHO_PLAYER[] = { "100%", "80%", "65%", "50%" };
// #202: 0 = o ultimo modo usado (comportamento de sempre); 1..8 = PlrAspecto + 1.
// LG: como o DTS convertido sai. .tpk: a mesma linha liga a conversao de
// DTS/TrueHD e escolhe a saida (gravada em dtsTpkLocal; 1 = 5.1 nos dois, que
// e o que ajustes_dts_ac3 le). O dtsSaidaLocal e o dtsTpkModoLocal de antes
// migram na leitura (ver dtsTpkMigrar).
static const char *V_DV_AUDIO[] = { "Original", "Estéreo (AAC)", "5.1 (Dolby Digital)" };
#ifdef NV_TPK
static const char *V_DTS_SAIDA[] = { "Desligado", "5.1 (Dolby Digital)", "Estéreo (AAC)" };
#define N_DTS_SAIDA 3
#else
// 3 = Desligado (Matis94 cba4365a0), appended so stored 0..2 keep meaning.
static const char *V_DTS_SAIDA[] = { "Original", "Estéreo (AAC)", "5.1 (Dolby Digital)", "Desligado" };
#define N_DTS_SAIDA 4
#endif
static const char *V_PROPORCAO[] = { "Último usado", "Original", "Recortar", "Esticar", "Zoom leve", "Zoom cinema", "Zoom ultra", "Ajustar altura", "Ajustar largura" };
static const char *V_LOGO_APP[] = { "Novo", "Clássico" };
static const char *V_BUSCA_CELULAR[] = { "Perguntar", "Sempre", "Nunca" };
static const char *V_BUSCA_NUVIO[] = { "Primeiro", "Por último", "Desligado" };
static const char *V_ABERTURA[] = { "Padrão", "Só esmaece", "Direto" };
// #202: "Instantâneo" e 15/30 s, como o "Stream Selection Timeout" do
// oficial (0 = instantaneo; Unlimited = todos). O indice e o gravado em
// fonteEsperaLocal; o fontePrazoLocal de antes (3 s, 5 s, 8 s, Todos) migra na
// leitura (ver prazoAntigo em ajustes_dir).
static const char *V_FONTE_PRAZO[] = { "Instantâneo", "3 s", "5 s", "8 s", "15 s", "30 s", "Todos os add-ons" };
static const int   FONTE_PRAZO_MS[] = { 0, 3000, 5000, 8000, 15000, 30000, -1 };
// O que o automatico considera (stream_auto_play_source do oficial). Os
// literais sao os do enum do oficial (W_FONTE_ESCOPO), que a conta guarda.
static const char *V_FONTE_ESCOPO[] = { "Todas as fontes", "Só add-ons instalados", "Só plugins ligados" };
static const char *W_FONTE_ESCOPO[] = { "ALL_SOURCES", "INSTALLED_ADDONS_ONLY", "ENABLED_PLUGINS_ONLY", NULL };
// Regex: desligada, exigir (o REGEX_MATCH do oficial: so casa) ou preferir.
static const char *V_FONTE_REGEX[] = { "Desligada", "Exigir", "Preferir" };
// Modelos de regex (fonteregra_modelo). 0 = o padrao digitado.
static const char *V_FONTE_MODELO[] = { "Personalizado", "Espanhol", "Português", "Inglês",
                                        "Multi-áudio (MULTI)", "Áudio duplo (DUAL)", "4K e Remux" };
// "Usar a ordem" dos add-ons (fonteregra.h FR_ORDEM_*): o indice e o gravado.
static const char *V_FONTE_ORDEM_USO[] = { "Não", "Para desempatar", "Ordem estrita" };
// Mesmos IDs de VtLayout, usados tambem pelo arquivo de cada colecao.
static const char *V_COLECAO_EXIBICAO[] = {
  "Automático", "Grade", "Linha do tempo", "Ranking", "Saga", "Décadas", "Mural", "Vitrine", "Fluxo de capas"
};
_Static_assert(sizeof V_COLECAO_EXIBICAO / sizeof *V_COLECAO_EXIBICAO == VT_LAY_N,
               "collection settings and persisted view IDs must match");
// Indice gravado em tamanhoUiLocal; o fator sai de ajustes_tamanho_ui.
static const char *V_TAMANHO_UI[] = { "100%", "120%", "130%", "150%", "80%", "85%", "90%", "115%", "Automático" };
static const char *V_TAMANHO_AJUSTES[] = { "80%", "90%", "100%" };
static const char *V_ESCALA_TEXTO[] = { "85%", "90%", "100%", "110%", "120%", "130%" };   // stored in escalaTextoLocal
#define ESCALA_TEXTO_PADRAO 2
#define ESCALA_TEXTO_VERSAO 2
// What was effective before the first ajustes_perfil_padrao(); the next restore
// compares against it so a profile that lands exactly on the defaults still
// reaches gravar() and the renderer.
static int perfilAntesPadrao[AJ_N], perfilAntesPadraoFonte, perfilAntesPadraoOk;
static const char *V_DET_ESPACO[] = { "Compacto", "Normal", "Confortável" };   // stored in detEspacoLocal
static const char *V_INTERFACE_MODO[] = { "TV", "Mobile", "Automático" };
static const char *V_MENU_POS[] = { "Na lateral", "No topo" };   // #461
static const char *V_ABAS_ESTILO[] = { "Chips", "Menu suspenso", "Barra central", "Páginas", "Menu no topo" };   // #205
// F07: the order is cacheboost_cache_mb's (0, 256, 512, 1024 MB).
// #338: indice -> MiB em cacheboost_buffer_mb (0 = o de sempre).
// Os apps instalados vem depois destes tres (ppNome).
static const char *V_PLAYER_EXTERNO[] = { "Interno", "Externo", "Perguntar sempre" };
static const char *V_BUFFER[] = { "Automático", "64 MB", "128 MB", "256 MB" };
static const char *V_HTTP_CONEXOES[] = { "1", "2", "3", "4" };
// #338: o indice menos 1 e o tamanho de estatvivoui.h (0 = lembrar o ultimo).
static const char *V_ESTAT_TAMANHO[] = { "Lembrar o último", "Completo", "Compacto", "Mínimo" };
// 0 = Direita (como as outras laterais do player), 1 = Esquerda.
static const char *V_LADO[] = { "Direita", "Esquerda" };
static const char *V_PLR_INFO_POS[] = { "Ao lado", "Acima" };
static const char *V_MODO_NOITE[] = { "Desligado", "Leve", "Forte" };   // modonoite.h: MN_DESLIGADO, MN_SUAVE, MN_FORTE
static const char *V_CACHE_SEEK[] = { "Desligado", "256 MB", "512 MB", "1 GB" };
// #334: indice gravado em p2pLimiteLocal; ajustes_p2p_limite_mb devolve os MB.
static const char *V_P2P_LIMITE[] = { "Automático", "2 GB", "4 GB", "8 GB", "16 GB" };
static const unsigned P2P_LIMITE_MB[] = { 0, 2048, 4096, 8192, 16384 };
static const char *V_P2P_DESTINO[] = { "Interno", "Pendrive USB" };
static const char *V_P2P_PRAZO_META[] = { "30 s (padrao)", "60 s", "2 min", "Sem limite" };
static const char *V_FOLHA_FONTE[] = { "Nova (ilha)", "Classica Nuvio" };
static const char *V_FONTE_CARGA[] = { "Padrão", "Mais claro" };
// Only the Android player has an app-controlled disk cache (cacheboost.h);
// LG/Samsung show the row with "Não disponível nesta TV". Compile-time, so the
// many tests that compile ajustes.c alone need no extra source.
// DTS -> AC3/AAC conversion: the webOS player (src/dts) and, on the Samsung
// .tpk, the loopback converter (dts/dts_hls_tpk.c) when FFmpeg is in the .so.
static int dtsConversaoExiste(void) {
#if defined(NV_TPK)
  return dts_tpk_disponivel();
#elif defined(__APPLE__) || defined(NV_LINUX_DESKTOP) || defined(NV_ANDROID) || defined(__EMSCRIPTEN__)
  return 0;
#else
  return 1;
#endif
}
static int cacheSeekExiste(void) {
#ifdef NV_ANDROID
  return 1;
#else
  return 0;
#endif
}
// Indice gravado em fundoLocal (ajustes_fundo).
static const char *V_FUNDO[] = { "Arte", "Arte borrada", "Frost" };
static const char *const V_FUNDO_TV[] = { "Arte", "Arte borrada", "Luz ambiente" };
static const char *V_VIDRO_OPAC[] = { "60%", "70%", "78%", "86%", "92%" };
static const char *V_VIDRO_FOSCO[] = { "Desligado", "Ligado", "Automático" };
// R4: segunda legenda. 0 = No topo (como sempre); 1 = empilhada logo acima da
// principal, no pe da tela.
static const char *V_LEG_CONTORNO_COR[] = { "Preto", "Branco", "Cinza", "Amarelo", "Verde", "Azul", "Vermelho" };
static const char *V_LEG2_POS[] = { "No topo", "Junto da principal" };
static const char *V_LEG2_TAMANHO[] = { "Automático", "50%", "60%", "70%", "80%", "90%", "100%", "110%", "120%", "130%", "140%", "150%", "160%", "170%", "180%", "190%", "200%", "210%", "220%", "230%", "240%", "250%", "260%", "270%", "280%", "290%", "300%" };
static const char *V_LEG2_COR[] = { "Igual à principal", "Branco", "Amarelo", "Verde", "Azul", "Vermelho", "Preto" };
static const char *V_LEG2_FUNDO[] = { "Igual à principal", "Nenhum", "Escuro 25%", "Escuro 50%", "Escuro 75%", "Escuro 100%" };
static const char *V_LEG2_BORDA[] = { "Igual à principal", "Nenhuma", "Contorno", "Sombra" };
static const char *V_SAIDA_PLAYER[] = { "Voltar para a home (minimizar na ilha)",
                                        "Voltar para a página do título" };
static const char *V_LIVETV_MODO[] = { "A (padrão)", "B (sem seleção de faixa)", "C (payload de live)" };
static const char *V_TELA_INICIAL[] = { "Home", "Guia ao vivo" };
static const char *V_COR_PLAYER[] = {
  "Desligada", "Estatísticas ao vivo", "Proporção de tela",
  "Mini guia de canais", "Faixas de áudio e legenda", "Central de controle"
};
static const char *V_COR_GUIA[] = {
  "Desligada", "Favoritar canal", "Aba Esportes",
  "Multiview", "Recarregar guia", "Diagnóstico da Live TV"
};
// Troca do destaque: 0 = a arte nova entra colada na velha, de lado; 1 = o
// esvanecimento de antes.
static const char *V_HERO_TRANSICAO[] = { "Deslizar", "Esmaecer" };
// Provedor dos posteres personalizados. O INDICE e o gravado ("posterProvLocal")
// e o PP_* de posterprov.h: so acrescentar no fim.
static const char *V_POSTER_PROV[] = { "Desligado", "SpatialPosters", "RPDB", "Posters+", "Modelo próprio" };
// LAYOUT DA HOME. O INDICE e o gravado (homeLayoutLocal) e o HOME_LAYOUT_* de
// ajustes.h: 0 = Moderna (a de sempre, e o padrao), 1 = Padrao, 2 = Dinamica.
//
// O app oficial tem `homeLayout` (layoutPreferences.js) com "modern", "grid" e
// "classic", que a conta guarda como selected_layout = MODERN | GRID | CLASSIC.
// Moderna = modern e Padrao = classic (destaque contido, fileiras num fundo
// liso), mas a escolha e LOCAL: a Dinamica nao tem par na conta, e gravar
// "DINAMICA" num enum que o app web valida faria os outros aparelhos cairem no
// padrao. Ver somenteDesteAparelho.
//
// A terceira e so "Dinâmica" (dono, 13/10: "pode tirar o apple tv"). A chave
// era a do antigo tema de cor, que desde 03/10 se chama "Da arte"; a traducao
// dela agora e a do layout. O valor gravado continua HOME_LAYOUT_DINAMICA.
static const char *V_DET_TOPO[] = { "Versão pronta", "Pessoal", "As duas" };
static const char *V_HOME_LAYOUT[] = { "Moderna", "Padrão", "Dinâmica" };
// "Fonte automatica" (issue #130). O INDICE e o gravado (fonteAutoLocal) e o
// FONTEAUTO_* de fonteauto.h: 0 = a regra de pontuacao, 1 = a primeira da
// lista do addon, e so ela — o "Auto-play first source" do Nuvio.
static const char *V_FONTE_AUTO[] = { "Melhor fonte", "Primeira da lista" };
// Quantas OUTRAS fontes o automatico tenta quando a escolhida nao abre. O
// indice e o numero (fonteReporLocal); ate a 1.4.3 eram 7, fixos, e cada
// tentativa e mais um arquivo na conta de debrid da pessoa.
static const char *V_FONTE_REPOR[] = { "Desligado", "1 fonte", "2 fontes", "3 fontes" };
// O que cada linha da folha de Fontes mostra (dono, 02/10). 0 = o texto do
// Nuvio (nome do conteudo em cima, logos de qualidade embaixo, tamanho); 1 =
// o nome e a descricao como o addon formatou — quem monta o proprio formato no
// AIOStreams quer ver o dele.
static const char *V_FONTE_TEXTO[] = { "Do Nuvio", "Do add-on", "Logo do título", "Do add-on completo" };
// #90: o fundo de arte da tela de escolha de perfil (psfundo.c). "Automático"
// e o comportamento atual (perfil primeiro, catalogo como reserva, com
// rotacao); "Desligado" volta a tela ao que era antes da issue — psfundo nao
// desenha nada e so `profile_background_url` do proprio perfil (se houver)
// aparece. NAO tem as fontes de fil_hero_fonte() (topo do catalogo / fileira
// escolhida): aquela preferencia e por PERFIL, e aqui, antes de alguem
// escolher um perfil, nao ha perfil para ler a preferencia dele (ver a nota em
// perfilsel.c).
// Indices GRAVADOS em ajustes.txt: 0 = mural de capas (era "Automático"),
// 1 = listras do login (era "Desligado"), 2 = arte do perfil em foco (2.0).
// Valor novo SEMPRE no fim: quem ja tinha 0 ou 1 continua com o mesmo fundo.
// 2.0: o "Mural" virou "Filmes" (a parede de cada perfil) e entram "Luz" e
// "Projetor" no fim — os indices 0..2 continuam os mesmos.
static const char *V_PS_FUNDO[]  = { "Filmes", "Listras", "Arte do perfil", "Luz", "Projetor" };
// Teto de memoria para imagens. O indice vira MB em ajustes_tex_mb; 0 e a
// regra automatica pela RAM (tex_cache.c). Escolha por APARELHO: fica no
// ajustes.txt e nunca vai para a conta — a TV da sala e a do quarto nao tem
// a mesma RAM. Relato #71: a linha "Memoria usada por imagens" parecia um
// ajuste e nao era; este e.
// 400 e 512 so passam da trava em TV com 3 GB ou mais (C1/C2/C3); a C9 de 2,2
// GB para em 300, que e o unico valor acima do automatico medido em aparelho.
static const char *V_TEX_MB[]    = { "Automático", "96 MB", "160 MB", "240 MB", "300 MB", "400 MB", "512 MB" };
static const int   TEX_MB_DE[]   = { 0, 96, 160, 240, 300, 400, 512 };
// Automatico continua disponivel, mesmo quando nenhum valor manual cabe.
static int texAcima(int i) { return i > 0 && i < 7 && TEX_MB_DE[i] > tex_teto_ram_mb(); }
// "512 MB" ou, acima do teto, "512 MB → 160 MB nesta TV": o que vale de verdade.
static const char *texValorTexto(int i, char *buf, size_t tam) {
  if (!texAcima(i)) return i18n(V_TEX_MB[i]);
  snprintf(buf, tam, i18n("%s → %d MB nesta TV"), i18n(V_TEX_MB[i]), tex_teto_ram_mb());
  return buf;
}
// TRES PADROES DE IMAGEM. O nome diz o que a pessoa ganha, nao o que o cache
// faz: "Alta" e mais pixel de arte e mais memoria; "Baixa" e arte que chega
// antes e cabe em TV com pouca RAM.
static const char *V_QUALIMG[]   = { "Baixa", "Padrão", "Alta" };
static const char *V_QUALTRAIL[] = { "Máxima", "1080p", "720p", "480p" };
static const char *V_ASPTRAIL[]  = { "Zoom cinema", "Zoom leve", "Zoom ultra", "Original" };
// Preserve the local order. Slot 3 is platform-specific.
static const char *V_TRAILFONTE[] = { "Automático", "Apple TV", "IMDb",
#ifdef NV_TRAILERIO
  "Trailerio",
#else
  "YouTube",
#endif
};
// Nomes NATIVOS, sem i18n: quem trocou para um idioma que nao le precisa achar o seu.
// A ordem e a de IDIOMA_* (idiomacod.h) e a do valor gravado: so acrescentar no fim.
// EXCECAO: o primeiro rotulo, "Automático", e o unico que passa por i18n (os
// demais sao nativos de proposito). Ele nao e um idioma: valor[AJ_IDIOMA] e o
// INDICE DESTA LISTA (0 = automatico, 1 + IDIOMA_* = escolha manual), e o que
// vai para o disco e outra coisa (ver "IDIOMA AUTOMATICO" mais abaixo).
static const char *V_IDIOMA[]    = { "Automático", "Português", "English", "Română", "Українська", "Русский",
                                     "Français", "Deutsch", "Español",
                                     // Os 22 de 2026-09, na ordem de IDIOMA_IT... IDIOMA_ZHTW. Os tres
                                     // ultimos (日本語, 简体中文, 繁體中文) so desenham porque text.c manda
                                     // a linha para a fonte de reserva CJK (ver fonteDe).
                                     "Italiano", "Nederlands", "Polski", "Türkçe", "Português (Portugal)",
                                     "Svenska", "Dansk", "Norsk", "Čeština", "Slovenčina", "Slovenščina",
                                     "Magyar", "Lietuvių", "Bosanski", "Srpski", "Български", "Ελληνικά",
                                     "Bahasa Indonesia", "Tiếng Việt", "日本語", "简体中文", "繁體中文",
                                     // IDIOMA_AR: text.c junta as letras (bidi.c) na fonte arabe.
                                     "العربية", "Català" };
static const char *V_ANIM[]      = { "Completas", "Reduzidas", "Automático" };
static const char *V_FONTE_UI[]  = { "Inter", "LG Display", "Droid Sans",
                                     "Montserrat", "Roboto",
                                     "Atkinson Hyperlegible Next",
                                     "JetBrains Sans" };
// A ORDEM IMPORTA: o indice 0 e o padrao (ver a lista de padroes, que e
// posicional), e o padrao tem de ser 1080p. Numa TV que NAO concede a
// superficie 4K a escolha nao faz nada, e numa que concede ela quadruplica o
// preenchimento — nao e coisa para ligar sozinha em aparelho nenhum.
// 720p entra no FIM (valor 2) para nao mexer no que ja esta gravado: 0 = 1080p e
// 1 = 4K continuam como eram. 720p = alvo de desenho interno 1280x720 ampliado
// to the window, independently of effects, on every platform.
// Order = RES_* (resolucao.h). The old order lives only in res_migrar.
static const char *V_RESOLUCAO[] = { "Automática", "1080p", "4K (experimental)", "720p (leve)" };
static const char *V_AMPLIAR_UI[] = { "Pela TV", "Pelo app (4K)", "Automático" };
static const char *V_AMPLIACAO_ALGO[] = { "Automático", "SGSR", "SGSR nítido", "FSR 1 (EASU+RCAS)", "Lanczos", "Bilinear" };

static const char *V_LEG_COR[] = { "Branco", "Amarelo", "Verde", "Azul", "Vermelho", "Preto" };
static const char *V_LEG_COR_BORDA[] = { "Preto", "Branco", "Amarelo", "Verde", "Azul", "Vermelho" };
static const char *V_LEG_FUNDO[] = { "Nenhum", "Preto" };
static const char *V_LEG_BORDA[] = { "Nenhuma", "Contorno", "Sombra" };
static const char *V_LEG_OPAC[] = { LEG_OPAC_ROTULOS };
static const char *V_LEG_POS[] = { "1", "2", "3", "4", "5", "6", "7", "8" };
static const char *V_LEG2_FONTE[] = { "Igual à principal", "Inter", "LG Display", "Droid Sans", "Montserrat", "Roboto", "Atkinson Hyperlegible Next", "JetBrains Sans" };
static const char *V_LEG2_OPAC[] = { "Igual à principal", LEG_OPAC_ROTULOS };
_Static_assert(sizeof V_LEG_OPAC / sizeof *V_LEG_OPAC == LEG_OPAC_N,
               "Primary opacity labels match the fine-grained scale");
_Static_assert(sizeof V_LEG2_OPAC / sizeof *V_LEG2_OPAC == LEG_OPAC_N + 1,
               "Secondary opacity retains the inheritance choice");
static const char *V_LEG2_COR_BORDA[] = { "Igual à principal", "Preto", "Branco", "Amarelo", "Verde", "Azul", "Vermelho" };
static const char *V_LEG2_NEGRITO[] = { "Igual à principal", "Ligado", "Desligado" };
static const char *V_LEG2_POSICAO[] = { "Automático", "1", "2", "3", "4", "5", "6", "7", "8" };
_Static_assert(sizeof V_FONTE_UI / sizeof *V_FONTE_UI == TXT_FAMILIA_N,
               "Subtitle and interface font views share stable family IDs");

// `collapseSidebar`: recolhida = a rail some e o conteudo comeca em 104.
static const char *V_RAIL[]      = { "Recolhida", "Fixa" };
// `continueWatchingCardStyle`, validado em layoutPreferences.js contra
// exatamente estes tres valores.
static const char *V_CW[]        = { "Card", "Largo", "P\xc3\xb4ster" };
// FONTE do "Continuar assistindo". As duas ja existem e ja sao fundidas em
// montarContinuar (descoberta.c); isto so escolhe quais entram.
//   Todas  = conta primeiro, Trakt e Simkl preenchendo o que falta
//   Conta  = so o progresso da conta Nuvio (syncprog.c)
//   Trakt  = so o /sync/playback do Trakt
//   Simkl  = so o /sync/playback e o "watching" do Simkl (simkl.c, #110)
// O INDICE E O QUE ESTA GRAVADO em ajustes.txt ("cwFonteLocal N"), entao a
// ordem e contrato: "Simkl" entrou NO FIM para quem ja tinha 1 ou 2 continuar
// lendo Conta e Trakt. Os numeros tem nome em ajustes.h (AJ_CWF_*), e
// tests/simkl_cw.sh confere rotulo por indice. O rotulo era "Ambas"
// (ambas o que? #312); agora "Todas as fontes": o Simkl so entra com vinculo
// feito, e a ajuda da linha diz a regra inteira. O valor gravado nao mudou.
static const char *V_CW_FONTE[]  = { "Todas as fontes", "Conta Nuvio", "Trakt", "Simkl" };
// `continueWatchingSortMode`, normalizado em normalizeContinueWatchingSortMode.
static const char *V_CW_ORDEM[]  = { "Padrão", "Estilo streaming", "Separar futuros" };
// Itens por fileira da Home (#163). O INDICE e o que fica gravado; o numero de
// cada um esta em ajustes_itens_fileira. 24 e o teto de DESC_ITENS_POR_FILEIRA.
static const char *V_ITENS_FIL[] = { "12", "18", "24" };
static const char *V_GPU_EF[]    = { "Automático", "Completos", "Leves", "Mínimos" };
static const char *V_MIC_BUSCA[] = { "Automático", "Ligado", "Desligado" };
#ifdef NV_ANDROID
static const char *V_TECLADO_AND[] = { "Automático", "Do app", "Do Android" };
#else
static const char *V_TECLADO_AND[] = { "Automático", "Do app", "Do sistema" };   // LG / Samsung
#endif
// "Validade do ultimo link": as opcoes do oficial (1 h a 7 dias). O indice e o
// gravado em linkPrazoLocal; ajustes_link_prazo_s() devolve os segundos.
static const char *V_LINK_PRAZO[] = { "1 h", "2 h", "3 h", "6 h", "12 h", "24 h", "48 h", "72 h", "7 dias" };
static const int   LINK_PRAZO_H[] = { 1, 2, 3, 6, 12, 24, 48, 72, 168 };
// O que o toque curto de OK faz num card da retomada (issue #93): abre o
// episodio direto no player, ou abre a pagina do titulo como sempre fez.
// Local, como cwFonteLocal — o app oficial nao tem esta escolha.
static const char *V_CW_OK[]     = { "Retomar", "Abrir página" };
// `discoverLocation`, validado contra estes tres.
static const char *V_DESCOBRIR[] = { "Mostrar na Busca", "Na barra lateral", "Desligado" };
// `homeImdbRatingsVisibility` — normalizeHomeImdbRatingsVisibility so aceita
// SHOW_ALL e HIDE_ALL.
static const char *V_NOTAS[]     = { "Mostrar", "Ocultar" };
// Fonte da arte do hero. O valor 0 mantém o comportamento atual, incluindo
// still de episódio quando a fileira é Continuar assistindo. Os outros valores
// pedem a arte daquela fonte PARA O TITULO — a que veio no item ou, para TMDB
// e Trakt, a buscada pelo id do IMDb (url virtual, artereserva.h); nunca um
// fundo generico. Vale para destaque, detalhe e card deitado (artehero.h).
// O INDICE e o gravado ("heroFundoLocal N"): ordem e contrato (ARTEHERO_*).
// 23/09/2026: Apple TV, fanart.tv e Anime entraram NO FIM (5, 6, 7), pelo
// mesmo contrato — quem ja tinha 1..4 gravado continua lendo a mesma fonte.
static const char *V_HERO_SINOPSE[] = { "Normal", "Grande" };
static const char *V_HERO_TAMANHO[] = { "Normal", "Grande", "Muito grande" };
// #797: quantos titulos o carrossel do destaque percorre (HOME_HERO_LISTA era
// fixo em 10). O indice e o gravado ("heroListaLocal N"): novos tamanhos
// entram NO FIM.
static const char *V_HERO_LISTA[]  = { "10", "5", "20" };
static const char *V_HERO_FONTE[] = {
  "Automático", "Catálogo / Cinemeta", "IMDb / Metahub", "TMDB", "Trakt",
  "Apple TV", "fanart.tv", "Anime (Kitsu / AniList)"
};
// ONDE O "+" ESCREVE ALEM DA LISTA LOCAL.
//
// A lista local (salvos.c) e escrita SEMPRE, nos dois valores, e isso nao e
// esquecimento: antes dela o "+" nao guardava nada em disco, entao quem nao
// tinha Trakt vinculado perdia tudo no primeiro ciclo de descoberta. Ver a nota
// de abertura de salvos.h. O que esta escolha decide e se o "+" TAMBEM publica
// na watchlist do Trakt.
//
// Padrao "Watchlist do Trakt" = o comportamento que o app ja tinha. Trocar o
// padrao para a lista local faria o "+" de quem usa Trakt parar de publicar la
// depois de uma atualizacao, sem ninguem ter pedido.
//
// "Plan to Watch do Simkl" (#110) entrou NO FIM pelo mesmo motivo de
// V_CW_FONTE: o indice e o gravado ("salvosDestino N"), e 1 tem de continuar
// sendo o Trakt. Com ele o "+" publica no Plan to Watch, e o Plan to Watch
// passa a entrar nos Salvos (descoberta.c). Nomes em ajustes.h (AJ_SALVOS_*).
static const char *V_SALVOS[]    = { "Lista do Nuvio", "Watchlist do Trakt",
                                     "Plan to Watch do Simkl" };
// PAIS DA GRADE DO GUIA (#158). O indice e o gravado ("epgPaisLocal N"):
// novos entram NO FIM. O nome de cada pais vai na propria lingua dele, que e
// como quem mora la o procura numa lista, e dispensa traducao. O codigo na
// frente e o que epg_paises_definir recebe (ver EPG_PAIS_COD).
static const char *V_EPG_PAIS[]  = {
  "Automático", "RO · România", "BR · Brasil", "PT · Portugal", "ES · España",
  "MX · México", "AR · Argentina", "IT · Italia", "FR · France",
  "DE · Deutschland", "UK · United Kingdom", "TR · Türkiye", "GR · Ελλάδα",
  "HU · Magyarország", "BG · България", "RS · Srbija", "HR · Hrvatska",
  "NL · Nederland", "AL · Shqipëri", "CZ · Česko", "SE · Sverige",
  "CL · Chile", "CO · Colombia", "PE · Perú"
};
#define AJ_N_EPG_PAIS ((int)(sizeof V_EPG_PAIS / sizeof *V_EPG_PAIS))
// `tmdb_language` no blob da conta guarda so o idioma BASE ("pt", "en") —
// normalizeTmdbLanguageForAndroid corta a regiao. A lista aqui e curta de
// proposito: a do web e gerada de AVAILABLE_LANGUAGES inteiro, e atravessar
// 40 idiomas numa seta de controle e pior que cobrir os que fazem sentido
// nesta TV. "Da interface" preserva o comportamento anterior: pt-BR quando a
// interface esta em portugues, en-US em ingles.
static const char *V_TMDB_LING[] = {
  "Da interface", "Português (Brasil)", "English", "Español", "Français",
  "Deutsch", "Italiano", "Português (Portugal)", "日本語", "한국어", "中文",
  "Română", "Українська", "Русский",
  // Acrescentados com os 22 idiomas da interface (o indice gravado dos 14
  // primeiros nao muda). "中文" acima e o simplificado; o tradicional vem no fim.
  "Nederlands", "Polski", "Türkçe", "Svenska", "Dansk", "Norsk", "Čeština",
  "Slovenčina", "Slovenščina", "Magyar", "Lietuvių", "Bosanski", "Srpski",
  "Български", "Ελληνικά", "Bahasa Indonesia", "Tiếng Việt", "繁體中文",
  // Arabe (relato do .tpk 4/5): sem ele o TMDB nunca era pedido em arabe e a
  // arte localizada (logo/fundo "ar") nunca chegava. A interface nao tem arabe;
  // e so o idioma dos metadados.
  "العربية",
  // Official NuvioTV 9f17e8bf: TmdbMetadataService.normalizeTmdbLanguage
  // maps the account's es-419 to es-MX before sending TMDB requests.
  "Espanhol (América Latina)",
  // Entra no fim para nao mover os indices gravados dos idiomas anteriores.
  "Català"
};
_Static_assert(sizeof V_TMDB_LING / sizeof *V_TMDB_LING == 35,
               "V_TMDB_LING casa com ESC(..., 35), W_TMDB_LING e L[] de ajustes_tmdb_idioma");
_Static_assert(sizeof V_IDIOMA / sizeof *V_IDIOMA == IDIOMA_N + 1,
               "V_IDIOMA: \"Automático\" e um rotulo por IDIOMA_* de idiomacod.h");
// Preenchido em rotulosDeIdioma(), no arranque: os nomes saem de linguas.c em
// vez de serem uma segunda lista escrita a mao aqui. LING_MAX_OPC e folga: se
// linguas.c crescer, o excedente simplesmente nao aparece — melhor que ler
// fora do vetor.
// As variantes regionais ate es-es ja ocupam 37 entradas (#1334).
#define LING_MAX_OPC 48
// TEMA: a cor de DESTAQUE, e so ela.
//
// O app web tem doze temas e cada um troca onze variaveis de CSS, o fundo
// incluido. Aqui entra UMA: `--focus-color`, o anel que marca onde o foco
// esta. E a escolha honesta para este app, e a razao esta medida: os tons de
// cinza desta interface foram calibrados um a um contra o fundo #0D0D0D (ver
// NV_COR_FUNDO em layout.h, e o defeito de contraste 1,0:1 que ele descreve).
// Trocar o fundo por tema invalidaria essa calibragem inteira, sem ninguem
// para refaze-la. O anel, ao contrario, e sempre branco hoje: tingi-lo nao
// depende de recalibrar nada e e o elemento que o olho segue no sofa.
//
// OS ACENTOS DE 03/10/2026 (acentos-mockup.html, aprovado pelo dono). Os doze
// de antes eram os `--focus-color` de themeColors.js do app web, copiados — e
// medidos aqui, dez de doze deixavam o rotulo da pilula abaixo de 4,5:1 (texto
// branco a 1,4:1 no Dourado). Agora sao DUAS familias, cada cor saida de uma
// especificacao em OKLCH com duas travas medidas (tests/acentos.sh):
//   CLAROS    (tinta escura #121316): a pilula a 8-16:1;
//   PROFUNDOS (tinta branca): o maior L em que o branco ainda le a 4,6:1.
// Cada uma traz as outras tres cores que o acento pinta: a MARCA sobre o
// escuro (nos profundos, a versao clara do matiz, L 0,84), o "HDR" de grupo e
// a LUZ do Frost/Imersiva (L 0,42, croma <= 0,11). O chip ligado e o
// preenchimento a 22% sobre a ilha, desenhado com alfa.
//
// SO NA TV (decisao do dono): o web segue com os hex antigos, e o INDICE e o
// mesmo — a conta continua guardando "OCEAN", e a TV desenha o Oceano dela.
// Os seis novos entram DEPOIS dos dinamicos (16-21), para o ajustes.txt de
// quem ja escolheu continuar lendo igual; sao locais como os dinamicos.
// Esmeralda e Carmesim ficam onde estao, perto das cores de aviso OK/erro
// (ilha.c): o icone do aviso diferencia (decisao do dono).
typedef struct { unsigned fill, marca, hdr, luz; char fam; } AcentoFixo;   // fam: 'c' claro, 'p' profundo, 0 dinamico
static const AcentoFixo TEMA_ACENTO[] = {
  { 0xf4f2ee, 0xf4f2ee, 0xcccac5, 0x4e4d49, 'c' },   //  0 Branco       (WHITE)
  { 0xd53b45, 0xfeb5b1, 0xd0aba7, 0x7e2f31, 'p' },   //  1 Carmesim     (CRIMSON)
  { 0x1276ce, 0xa5cffe, 0xa4b8cd, 0x154e87, 'p' },   //  2 Oceano       (OCEAN)
  { 0x9b54c8, 0xe0b8fe, 0xc1accd, 0x5f3979, 'p' },   //  3 Violeta      (VIOLET)
  { 0x218649, 0x92e0a7, 0x9ac0a1, 0x015d2d, 'p' },   //  4 Esmeralda    (EMERALD)
  { 0xb85a09, 0xffb88e, 0xd1ad95, 0x783904, 'p' },   //  5 Âmbar        (AMBER)
  { 0xc93c87, 0xfeafd1, 0xd1a8b7, 0x782f53, 'p' },   //  6 Rosa         (ROSE)
  { 0xf2cd64, 0xf2cd64, 0xcbb780, 0x5f4a06, 'c' },   //  7 Dourado      (GOLD)
  { 0x83e5bc, 0x83e5bc, 0x93c3ac, 0x065b41, 'c' },   //  8 Jade         (JADE)
  { 0xf1bdab, 0xf1bdab, 0xcaafa4, 0x6b4031, 'c' },   //  9 Ouro rosé    (ROSE_GOLD)
  { 0x88e0f6, 0x88e0f6, 0x96c1c9, 0x025766, 'c' },   // 10 Azul ártico  (ARCTIC_BLUE)
  { 0xa6abb2, 0xa6abb2, 0xa4a6a7, 0x494d54, 'c' },   // 11 Grafite      (GRAPHITE)
  { 0, 0, 0, 0, 0 },                                 // 12 Da arte
  { 0, 0, 0, 0, 0 },                                 // 13 (Estilizada: vira Da arte + Frost)
  { 0, 0, 0, 0, 0 },                                 // 14 Gradiente
  { 0, 0, 0, 0, 0 },                                 // 15 Imersiva
  { 0xe6d3b5, 0xe6d3b5, 0xc4baa9, 0x5a4a30, 'c' },   // 16 Champagne
  { 0xb2d5b8, 0xb2d5b8, 0xaabbaa, 0x37563d, 'c' },   // 17 Sálvia
  { 0xc7bbf0, 0xc7bbf0, 0xb5aec6, 0x504472, 'c' },   // 18 Lavanda
  { 0xaa5e68, 0xfdb4bc, 0xd0abac, 0x7a323e, 'p' },   // 19 Vinho
  { 0x038191, 0x89d9e8, 0x96bdc2, 0x045762, 'p' },   // 20 Petróleo
  { 0x6468d9, 0xbec6fe, 0xb0b4cd, 0x404488, 'p' },   // 21 Índigo
  { 0, 0, 0, 0, 0 },                                 // 22 Textura
  { 0, 0, 0, 0, 0 },                                 // 23 Textura sutil
};
#define AJ_N_TEMAS 12   // os da conta (W_TEMA)
// OS DINAMICOS (cor viva, corviva.h) vem DEPOIS dos doze da conta, e a posicao
// nao e acaso: os indices 0..11 continuam sendo os de W_TEMA, e o ajustes.txt
// de quem ja escolheu um tema le igual. 12 = "Da arte" (era "Dinâmica"; o
// destaque segue a arte do titulo em cena). 13 era "Dinâmica estilizada": saiu
// (03/10) e quem a tinha gravada abre em Da arte + Fundo Frost
// (na leitura do ajustes.txt). 14/15 depois do relato do dono de 25/09 ("quero algo
// mais imersivo ainda"); 22/23 = Textura (o material do titulo na pilula).
#define AJ_TEMA_DINAMICA    AJ_N_TEMAS
#define AJ_TEMA_ESTILIZADA  (AJ_N_TEMAS + 1)
#define AJ_TEMA_GRADIENTE   (AJ_N_TEMAS + 2)
#define AJ_TEMA_IMERSIVA    (AJ_N_TEMAS + 3)
#define AJ_TEMA_TEXTURA     22
#define AJ_TEMA_TEXTURA_SUTIL 23
#define AJ_N_TEMAS_OPC      24
#define AJ_TEMA_SEGURO      AJ_N_TEMAS_OPC
// RESERVA (dono, 22/11/2026: "dinamico, rosa padrao"): onde o tema dinamico
// nao roda (perfil seguro, indice de outra versao), o realce cai no Rosa, nao
// no Branco. O padrao de fabrica continua Da arte.
#define AJ_TEMA_RESERVA      6
_Static_assert(sizeof TEMA_ACENTO / sizeof *TEMA_ACENTO == AJ_N_TEMAS_OPC,
               "TEMA_ACENTO: uma linha por indice de V_TEMA");
static const char *V_TEMA[] = {
  "Branco", "Carmesim", "Oceano", "Violeta", "Esmeralda", "Âmbar",
  "Rosa", "Dourado", "Jade", "Ouro rosé", "Azul ártico", "Grafite",
  "Da arte", "Dinâmica estilizada", "Gradiente", "Imersiva",
  "Champagne", "Sálvia", "Lavanda", "Vinho", "Petróleo", "Índigo",
  "Textura", "Textura sutil", "Modo seguro ligado"
};
_Static_assert(sizeof V_TEMA / sizeof *V_TEMA == AJ_N_TEMAS_OPC + 1,
               "V_TEMA: um nome por acento e um para o perfil seguro");
// A REGUA (Ajustes › Aparência › Cor de destaque): nove claros e nove
// profundos em ordem de matiz, e as dinamicas. E a ordem da TELA; o indice
// gravado continua o de V_TEMA.
static const int REGUA_CLAROS[9]    = { 0, 16, 7, 9, 17, 8, 10, 18, 11 };
static const int REGUA_PROFUNDOS[9] = { 1, 19, 6, 5, 4, 20, 2, 21, 3 };
static const int REGUA_DIN[5]       = { AJ_TEMA_DINAMICA, AJ_TEMA_GRADIENTE, AJ_TEMA_IMERSIVA,
                                        AJ_TEMA_TEXTURA, AJ_TEMA_TEXTURA_SUTIL };
static void corDeHex(unsigned h, float *r, float *g, float *b) {
  if (r) *r = ((h >> 16) & 255) / 255.0f;
  if (g) *g = ((h >> 8) & 255) / 255.0f;
  if (b) *b = (h & 255) / 255.0f;
}
// MESMA ORDEM de TEMA_ACENTO e de V_TEMA: e o indice que liga os tres.
//
// SEM LITERAL PARA OS DINAMICOS, de proposito: o app web nao tem esse tema, e
// e esta lista que decide o que a conta aceita e o que sobe. Um "DYNAMIC" aqui
// deixaria um blob futuro ligar o dinamico sem a pessoa pedir nesta TV, e na
// subida gravaria na conta um valor que o web nao sabe desenhar. A regra das
// duas direcoes esta em ajustes_aplicar_blob e ajustes_mesclar_blob
// (temaDinamico).
static const char *W_TEMA[] = {
  "WHITE", "CRIMSON", "OCEAN", "VIOLET", "EMERALD", "AMBER",
  "ROSE", "GOLD", "JADE", "ROSE_GOLD", "ARCTIC_BLUE", "GRAPHITE", NULL
};

static const char *V_LINGUA[LING_MAX_OPC];
static int         nLingua;
// Audio do trailer: Automatico, Original e os idiomas da lista (sem "Todas" e
// sem "~", que ja e o Original). Lista propria porque o indice nao e o de linguas.c.
static const char *V_TRAUD[LING_MAX_OPC + 2], *TRAUD_COD[LING_MAX_OPC + 2];
static int         nTrAud;
static void rotulosDeIdioma(void) {
  int i, n = ling_opcao_n();
  if (n > LING_MAX_OPC) n = LING_MAX_OPC;
  for (i = 0; i < n; i++) {
    const char *c = ling_opcao_codigo(i);
    // "" = seguir a conta; "*" = mostrar tudo. Os dois primeiros sao acoes, nao
    // idiomas, e por isso tem rotulo proprio.
    // SEM i18n() AQUI DE PROPOSITO: rotulosDeIdioma() roda uma vez por abertura
    // da tela (ajustes_iniciar/ajustes_dir), nao a cada quadro. Se traduzisse
    // aqui, trocar "Idioma da interface" para Ingles DENTRO da mesma sessao de
    // Ajustes deixaria a lista de idiomas presa no idioma antigo ate a tela
    // reabrir. Guardando o nome cru, quem traduz e desenhaLinha->txt_linha_corta
    // a cada quadro (text.c aplica i18n() no que for desenhado, sempre com o
    // idioma CORRENTE) — o mesmo motivo por que os demais rotulos desta tabela
    // (V_QUALIDADE etc.) tambem ficam em portugues aqui.
    V_LINGUA[i] = !c[0] ? "Da conta"
                : !strcmp(c, "*") ? "Todas"
                : !strcmp(c, "~") ? "Original do título"
                : ling_nome(c);
  }
  nLingua = n;
  nTrAud = 0;
  V_TRAUD[nTrAud] = "Automático"; TRAUD_COD[nTrAud++] = "";
  V_TRAUD[nTrAud] = "Original";   TRAUD_COD[nTrAud++] = "~";
  for (i = 2; i < n; i++) {
    const char *c = ling_opcao_codigo(i);
    if (!strcmp(c, "~")) continue;
    V_TRAUD[nTrAud] = V_LINGUA[i]; TRAUD_COD[nTrAud++] = c;
  }
}
static const char *rotuloTrailerAudio(int v) {
  return (v >= 0 && v < nTrAud) ? V_TRAUD[v] : "Automático";
}

// Natureza da linha.
// OP_ACAO responde ao OK, nao a esquerda/direita. Ela NAO e leitura: uma linha
// que faz alguma coisa tem de ter o mesmo destaque de quem muda valor, senao o
// usuario aperta OK esperando que nada aconteca.
typedef enum { OP_ESCOLHA, OP_NUMERO, OP_LEITURA, OP_ACAO } OpcaoTipo;

typedef struct {
  const char  *rotulo;
  OpcaoTipo    tipo;
  const char **valores;   // OP_ESCOLHA
  int          n;         // OP_ESCOLHA: quantos valores
  int          min, max, passo;   // OP_NUMERO
  const char  *sufixo;            // OP_NUMERO: "%", "s", "dp"
} Opcao;

#define ESC(rot, vals, qtd) { rot, OP_ESCOLHA, vals, qtd, 0, 0, 0, NULL }
#define NUM(rot, lo, hi, st, suf) { rot, OP_NUMERO, NULL, 0, lo, hi, st, suf }
#define LER(rot)            { rot, OP_LEITURA, NULL, 0, 0, 0, 0, NULL }
#define ACAO(rot)           { rot, OP_ACAO,    NULL, 0, 0, 0, 0, NULL }

// Qual campo do portal esta sendo digitado: 0 = nenhum, AJ_STALKER_PORTAL ou
// AJ_STALKER_MAC. A modal e uma so; o destino do que sair dela e isto.
static int stCampo;
// New credentials stay in memory until the explicit Save action.
static struct {
  int tipo, nova, ativa, entradaInicial;
  NvPerfilSessao sessao;
  char nome[96], servidor[256], usuario[96], senha[96], mac[32];
  char url[1100], epg[1100];
} iptvForm;
// O assistente da conta nova na folha da TV (ajustes_folha_contas.inc). `passo` 0 =
// fechado; a pagina de tras nao muda enquanto ele esta aberto.
static struct { int passo, foco, campo, mostra, modo, erro, errCampo; } afCt;
static int afFora;   // a folha aberta por outra tela (ajustes_contatv_*), sem a pagina atras
static IptvConta iptvAlvo;
static NvPerfilSessao iptvAlvoSessao;
static int iptvTipoPagina;
static const char *V_IPTV_ACOES[] = { "Editar", "Remover" };
static const char *V_IPTV_EXCLUIR[] = { "Cancelar", "Remover" };
static const char *V_EPG_MEMORIA[] = { "Automático", "Pouca memória", "Grade completa" };
static const char *V_GUIA_ORDEM[] = { "Categoria", "Conta" };
static const char *V_OUTRO_CORTE[] = { "Perguntar", "Automático", "Manual" };
static const char *V_TRAD_FLUXO[] = { "A partir da posição atual", "Episódio inteiro" };
static NvPerfilSessao iptvListaSessao;

// Na TV todo teclado dos Ajustes nasce na folha (teclado_folha.inc), nao na modal central.
static int triBladeLayout(void);
static const char *afXtTitulo(int op), *afXtDica(int op);   // ajustes_folha_contas.inc
static void ajTecladoFolha(void) { if (triBladeLayout()) teclado_apresentacao(TECLADO_FOLHA_TV); }
#define teclado_abrir_com(...) (ajTecladoFolha(), teclado_abrir_com(__VA_ARGS__))
static void ajPinDono(int indice);   // de quem e o PIN (ajustes_folha.inc)

// Alfabetos da modal. Sao diferentes porque os campos sao diferentes: endereco
// precisa de ponto, dois pontos e hifen; MAC so de hexadecimal e dois pontos, e
// oferecer o resto so daria chance de digitar um MAC invalido.
static const char *ST_ALFA_PORTAL =
  "abcdefghijklmnopqrstuvwxyz0123456789.:-/_";
static const char *ST_ALFA_MAC = "0123456789abcdef:";
// Endereço da curadoria (curadoria.h): uma URL do dono da TV — não uma que
// o sistema gera, então tem maiúsculas (hosts são sensíveis a caixa no caminho)
// e os sinais que faltavam ao alfabeto do portal.
static const char *CUR_ALFA_URL =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-/?=&%~_";
// Usuario e senha de Xtream sao o que o provedor gerou: letras dos dois casos,
// digitos e uns poucos sinais. Sem espaco — nenhum painel Xtream o aceita.
static const char *XT_ALFA_CONTA =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-@!#$%&*+=";
// Endereco do Jellyfin: esquema e prefixo de proxy reverso (https://x/jellyfin).
static const char *JF_ALFA_URL =
  "abcdefghijklmnopqrstuvwxyz0123456789.:-/_";
// Senha do Jellyfin: o servidor aceita espaco.
static const char *JF_ALFA_SENHA =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-@!#$%&*+=?/ ";

static const char *V_PREVIA_PROV[] = { "Seekr.tv", "OpenSeek (servidor próprio)", "No aparelho (teste)" };
// "No aparelho" existe onde ha motor local: Android (miniatura_android.c) e
// .tpk 6+ / webOS (miniatura.c). Num aparelho que nao passa no portao — pouca
// memoria pela regra do guia ou pacote sem as ferramentas FFmpeg — nValores
// esconde o valor e a linha gira so Seekr/OpenSeek.
#if defined(NV_ANDROID) || defined(NV_TPK) || defined(NV_WEBOS)
#define NV_PREVIA_N 3
#else
#define NV_PREVIA_N 2
#endif
static const char *V_MANTER_PRAZO[] = { "2 min", "5 min", "10 min", "30 min", "Sem limite" };
static const char *V_AMIGOS_ESTILO[] = { "Em alta entre amigos", "Diário por dia", "Diário por amigo" };
static const char *V_CONEXOES[] = { "Automático", "Ligado", "Desligado" };
static const char *V_GUIA_FONTE[] = { "Todas as fontes", "Xtream", "M3U", "Stalker", "Add-ons" };
static const char *V_AUTO_LIGA[] = { "Ligado", "Desligado", "Automático" };
static const char *V_DET_PROG[] = { "Barras", "Trilha" };
// So Vitrine e Orbita (dono, 17/12/2026: Abas e Palco saem; Vitrine de
// fabrica). O valor gravado e o indice DESTA lista (chave nova
// paginaEstilo2Local); ajustes_pagina_estilo devolve o PAGINA_ESTILO_* de
// ajustes.h, e a chave antiga paginaEstiloLocal (0..3) vira Vitrine ao ler.
static const char *V_PAGINA_ESTILO[] = { "Vitrine", "Fluxo" };
static const char *V_BIB_FUNDO[] = { "Preto", "Cor de destaque" };
static const Opcao OPCOES[AJ_N] = {
  ESC("Qualidade máxima",           V_QUALIDADE, 4),
  ESC("Dolby Vision",               V_LIGA, 2),
  ESC("Dolby Atmos",                V_LIGA, 2),
  // O `n` real e escrito por rotulosDeIdioma(); 2 aqui so mantem a tabela
  // valida antes do arranque.
  ESC("Idioma da legenda",          V_LINGUA, 2),
  ESC("Idioma do áudio",            V_LINGUA, 2),
  // `playback_pause_overlay` (settingsScreen.js:6320). Liga o painel que
  // sobe quatro segundos depois de pausar; ver pausao.h.
  ESC("Painel ao pausar",           V_LIGA, 2),   // pauseOverlayEnabled
  ESC("Escolher a fonte ao reproduzir", V_LIGA, 2), // local: ver ajustes_fonte_manual
  ESC("Fonte automática",           V_FONTE_AUTO, 2),  // local: ver fonteauto.h
  ESC("Outra fonte se falhar",      V_FONTE_REPOR, 4), // local: ver ajustes_fonte_repor
  ESC("Texto das fontes",           V_FONTE_TEXTO, 4), // local: ver ajustes_fonte_texto_addon

  ESC("Pôsteres horizontais",       V_LIGA, 2),   // modernLandscapePostersEnabled
  ESC("Fundo em tela cheia",        V_LIGA, 2),   // modernHeroFullScreenBackdropEnabled
  ESC("Background do hero",         V_HERO_FONTE, 8), // local: fonte real da arte
  // Card e destaque com fotos diferentes (dono, 22/09: "tem que ter um toggle
  // de ter uma versao diferente do que mostra no card do que ta na hero").
  // DESLIGADO por padrao: a mesma foto nos dois e o pedido de 19/09 (ver
  // artehero_url em artehero.c). A regra inteira esta em artehero.h.
  ESC("Destaque com outra arte",    V_LIGA, 2),   // local: heroDifferentFromCard
  // Trailer mudo no destaque do topo, alguns segundos depois de o foco parar
  // nele (dono, 20/09/2026: "coloca para tocar no hero tb", "nos ajustes o de
  // tocar no hero separadamente"). Separado do da pagina de titulo.
  ESC("Trailer no destaque",        V_LIGA, 2),

  // O limite NAO tem valor proprio em valor[]: ele mora em fileiras.c, que e
  // quem grava fileirasui.txt e quem a descoberta e a home consultam. A linha
  // aqui e um ESPELHO, sincronizado em ajustes_dir/ajustes_iniciar — duas
  // copias do mesmo numero divergem no primeiro caminho que esquecer uma.
  NUM("Limite de fileiras",         FIL_LIMITE_MIN, FIL_LIMITE_MAX, 1, NULL),
  ACAO("Ordenar e ativar fileiras"),
  // LOCAL (#95): a home grava coluna/rolagem em home-pos.txt. Ligado = ao
  // reabrir, cada fileira comeca no primeiro tile (o pedido da issue).

  ESC("Barra lateral",              V_RAIL, 2),   // collapseSidebar
  ESC("Barra lateral moderna",      V_LIGA, 2),   // modernSidebar
  ESC("Desfoque da barra moderna",  V_LIGA, 2),   // modernSidebarBlur
  ESC("Mostrar destaque",           V_LIGA, 2),   // heroSectionEnabled
  // #160: era LER com a CONTAGEM de heroCatalogKeys, e ninguem preenchia a
  // contagem nem o destaque lia essas chaves: a linha dizia "Todos" para
  // sempre e nao fazia nada. Agora mostra e troca a fonte real do destaque
  // (fil_hero_fonte), a mesma da folha de fileiras. A chave continua "-":
  // quem grava a escolha e fileiras.c.
  ACAO("Catálogos do destaque"),                  // fil_hero_fonte
  ESC("Fundo da escolha de perfil", V_PS_FUNDO, 5), // local: ver psfundo.c
  ESC("Local do Descobrir",         V_DESCOBRIR, 3), // discoverLocation
  ESC("Rótulos nos pôsteres",       V_LIGA, 2),   // posterLabelsEnabled
  ESC("Nome do add-on no catálogo",  V_LIGA, 2),   // catalogAddonNameEnabled
  ESC("Tipo de conteúdo",           V_LIGA, 2),   // catalogTypeSuffixEnabled
  ESC("Ocultar não lançados",       V_LIGA, 2),   // hideUnreleasedContent
  ESC("Avaliações gerais",          V_NOTAS, 2),  // homeImdbRatingsVisibility
  ESC("Gradiente de foco clássico", V_LIGA, 2),   // classicFocusGradientEnabled

  ESC("Mostrar \"Continuar assistindo\"", V_LIGA, 2), // continueWatchingEnabled
  ESC("OK no card",                     V_CW_OK, 2),  // local, ver V_CW_OK
  ESC("Fonte do \"Continuar assistindo\"", V_CW_FONTE, 4),   // local, ver V_CW_FONTE
  ESC("Estilo do \"Continuar assistindo\"", V_CW, 3), // continueWatchingCardStyle
  ESC("Miniatura do episódio",      V_LIGA, 2),   // useEpisodeThumbnailsInCw
  ESC("Desfocar próximo episódio",  V_LIGA, 2),   // blurContinueWatchingNextUp
  ESC("Próximo do episódio mais alto", V_LIGA, 2),// nextUpFromFurthestEpisode
  ESC("Mostrar episódios não exibidos", V_LIGA, 2),// showUnairedNextUp
  ESC("Ordenação",                  V_CW_ORDEM, 3), // continueWatchingSortMode

  ESC("Sem spoilers",               V_LIGA, 2),   // blurUnwatchedEpisodes
  ESC("Botão de trailer",           V_LIGA, 2),   // detailPageTrailerButtonEnabled
  ESC("Priorizar metadados externos", V_LIGA, 2), // preferExternalMetaAddonDetail
  ESC("Data de lançamento completa", V_LIGA, 2),  // showFullReleaseDate
  // Forca da vinheta escura sobre o fundo do titulo (dono, 20/09/2026: "mexer
  // na opacidade desse layer escuro, ate tirar"). 100 = a vinheta medida no
  // web; 0 = arte limpa. Local, sem chave no blob da conta.
  NUM("Escurecimento do fundo",     0, 100, 10, "%"),
  // Trailer mudo no lugar da arte, depois de a pagina assentar (dono,
  // 20/09/2026). Samsung: embed do YouTube; LG: MP4 do IMDb (trailer.h).
  ESC("Trailer automático",         V_LIGA, 2),
  // Definicao do MP4 do IMDb (trailerimdb.h): "Máxima" pega a maior que o
  // IMDb tem (1080p hoje); as outras sao tetos.
  ESC("Qualidade do trailer",       V_QUALTRAIL, 4),
  // Mesmos zooms do player (player.h): o trailer do IMDb vem 16:9 com a
  // tarja do 2.39:1 embutida, e "Zoom cinema" (1,34) e o que a tira.
  ESC("Proporção do trailer",       V_ASPTRAIL, 4),
  // De onde vem o trailer (dono, 22/09/2026: "deixa o toggle no settings de
  // qual o source do trailer"). Vale para a pagina de titulo e o destaque;
  // a regra inteira, com o que cada TV toca, esta em trailerfonte.h.
  ESC("Fonte do trailer",           V_TRAILFONTE, 4),

  ESC("Expandir pôster ao focar",   V_LIGA, 2),   // focusedPosterBackdropExpandEnabled
  NUM("Atraso da expansão",         0, 10, 1, " s"), // ...ExpandDelaySeconds
  ESC("Navegação horizontal rápida", V_LIGA, 2),  // fastHorizontalNavigationEnabled
  ESC("Borda no cartaz em foco",    V_LIGA, 2),   // local: ver bordaFocoCartaz

  ESC("Efeito de profundidade",     V_LIGA, 2),   // cardDepthEnabled
  NUM("Brilho da borda",            0, 100, 2, "%"), // cardDepthEdgeStrength
  NUM("Reflexo",                    0, 100, 2, "%"), // cardDepthSheenStrength
  NUM("Cobertura da borda",         0, 100, 2, "%"), // cardDepthEdgeCoverage
  ESC("Profundidade nos pôsteres",  V_LIGA, 2),
  ESC("Profundidade no \"Continuar\"", V_LIGA, 2),
  ESC("Profundidade nos episódios", V_LIGA, 2),
  ESC("Profundidade no elenco",     V_LIGA, 2),
  ESC("Profundidade nos trailers",  V_LIGA, 2),

  NUM("Largura do item",            72, 200, 2, " dp"), // posterCardWidthDp
  NUM("Arredondamento",             0, 40, 1, " dp"),   // posterCardCornerRadiusDp
  ESC("Qualidade da imagem",        V_QUALIMG, 3),

  ESC("Idioma do app",              V_IDIOMA, IDIOMA_N + 1),
  ESC("Animações",                  V_ANIM, 3),
  ESC("Resolução da interface",     V_RESOLUCAO, 4),
  ESC("Cor de destaque",            V_TEMA, AJ_N_TEMAS_OPC),  // selected_theme (+4 locais)
  // So vale com um tema dinamico: o destaque sai do LOGO do titulo em vez da
  // arte de fundo (dono, 25/09/2026: "matching color da logo tambem como
  // toggle"). LIGADO de fabrica: o logo e a cor que o estudio escolheu para o
  // titulo, e foi a falta dele que deu o botao laranja-pele no "Prenda-me".
  ESC("Cor da logo",                V_LIGA, 2),   // local: corDaLogoLocal

  LER("Perfil"),
  LER("Sincronização (LegaSync)"),
  ACAO("Add-ons"),
  ACAO("Portal Stalker (MAC)"),
  ACAO("MAC do portal"),
  ACAO("Remover o portal Stalker"),
  ACAO("Servidor Xtream"),
  ACAO("Usuário Xtream"),
  ACAO("Senha Xtream"),
  ACAO("Remover o Xtream"),
  LER("Conta Xtream"),
  ESC("Grade de programação",      V_EPG_PAIS, AJ_N_EPG_PAIS),
  ESC("Fonte da biblioteca",        V_SALVOS, 3),
  ACAO("Trakt"),
  ACAO("Simkl"),
  ACAO("Sair da conta"),
  LER("Versão"),
  // A porta de saida para quem dispensou o cartao. Ele aparece UMA VEZ por
  // versao (a marca em atualizacao-vista.txt), e sem esta linha "Depois"
  // significava "nunca mais nesta versao".
  ACAO("Atualizar o aplicativo"),
  // Manda o log DESTA sessao ao servico de recomendacoes (dono, 20/09/2026):
  // ate aqui so o cartao do crash mandava, e so o da sessao anterior.
  ACAO("Enviar registro"),
  // ENVIO AUTOMATICO (dono, 20/09/2026: "temos que pegar todos os logs para
  // resolver a Samsung"). Desligado de fabrica; o cartao de primeira vez no
  // Tizen pergunta (telemetria.c) e grava aqui. Ligado, avisos.c manda o
  // registro da sessao anterior no arranque e o desta a cada minuto.
  ESC("Enviar registros sozinho",   V_LIGA, 2),
  LER("Memória usada por imagens"),
  ESC("Memória para imagens",       V_TEX_MB, 7),

  // Integracoes — TMDB. Os rotulos seguem a pagina integration:tmdb do web
  // (settingsScreen.js): um master + um toggle por recurso que o enriquecimento
  // toca. LIGADO por padrao em tudo: diferente do web, onde o TMDB e opt-in, o
  // nativo sempre enriqueceu por ele — nascer desligado apagaria elenco com
  // foto, ficha e trailers de quem ja usa o app sem nunca ter visto o ajuste.
  ESC("TMDB",                       V_LIGA, 2),   // tmdb_enabled
  ESC("Idioma dos metadados",       V_TMDB_LING, 35), // tmdb_language
  ESC("Arte localizada",            V_LIGA, 2),   // tmdb_use_artwork
  ESC("Título e sinopse",           V_LIGA, 2),   // tmdb_use_basic_info
  ESC("Ficha técnica",              V_LIGA, 2),   // tmdb_use_details
  ESC("Datas de lançamento",        V_LIGA, 2),   // tmdb_use_release_dates
  ESC("Elenco e equipe",            V_LIGA, 2),   // tmdb_use_credits
  ESC("Produtoras",                 V_LIGA, 2),   // tmdb_use_productions
  ESC("Redes e estúdios",           V_LIGA, 2),   // tmdb_use_networks
  ESC("Episódios",                  V_LIGA, 2),   // tmdb_use_episodes
  ESC("Trailers",                   V_LIGA, 2),   // tmdb_use_trailers
  ESC("\"Mais como este\"",         V_LIGA, 2),   // tmdb_use_more_like_this
  ESC("Coleções e sagas",           V_LIGA, 2),   // tmdb_use_collections
  ESC("Enriquecer \"Continuar assistindo\"", V_LIGA, 2), // tmdb_enrich_continue_watching

  // Integracoes — MDBList. O master liga/desliga a consulta; os demais
  // escolhem quais fontes de nota viram cartao na pagina de titulo.
  ESC("MDBList",                    V_LIGA, 2),   // mdblist_enabled
  LER("Chave do MDBList"),                        // mdblist_api_key (status)
  ESC("Notas do Trakt",             V_LIGA, 2),   // mdblist_show_trakt
  ESC("Notas do IMDb",              V_LIGA, 2),   // mdblist_show_imdb
  ESC("Notas do TMDB",              V_LIGA, 2),   // mdblist_show_tmdb
  ESC("Notas do Letterboxd",        V_LIGA, 2),   // mdblist_show_letterboxd
  ESC("Notas do Rotten Tomatoes",   V_LIGA, 2),   // mdblist_show_tomatoes
  ESC("Nota da audiência",          V_LIGA, 2),   // mdblist_show_audience
  ESC("Notas do Metacritic",        V_LIGA, 2),   // mdblist_show_metacritic
  ESC("Notas do MyAnimeList",       V_LIGA, 2),   // mdblist_show_mal
  // Chave PESSOAL do fanart.tv (fonte "fanart.tv" do destaque). Nunca vem no
  // pacote: a chave de projeto do fanart.tv e por aplicativo e nao pode ser
  // publicada; a pessoal cada um tira em fanart.tv/get-an-api-key.
  ACAO("Chave do fanart.tv"),
  ACAO("Diagnóstico e otimização"),
  ACAO("Teste de velocidade"),
  ESC("Explorar na barra lateral",       V_LIGA, 2),   // local: menuExplorarLocal
  ESC("Guia TV na barra lateral",        V_LIGA, 2),   // local: menuGuiaLocal
  ESC("Agenda na barra lateral",         V_LIGA, 2),   // local: menuAgendaLocal
  ESC("Perfil e Stats na barra lateral", V_LIGA, 2),   // local: menuPerfilLocal
  ESC("Trailer do cartaz em foco",       V_FOCO_TRAILER, 3),   // trailerCartazModo (conta: focusedPosterBackdropTrailerEnabled)
  ESC("Itens por fileira",               V_ITENS_FIL, 3), // local: itensFileiraLocal
  ESC("Fonte da interface", V_FONTE_UI, 7),
  ESC("Efeitos visuais", V_GPU_EF, 4),   // local: gpuEfeitosLocal; append values for compatibility
  ESC("Interface de vidro",              V_LIGA_AUTO, 3),   // local: vidroLocal
  // EXPERIMENTAL (p2p.h). Tocar torrent sem debrid, por um servidor de
  // streaming do Stremio na rede local. LOCAL: o web nao tem esta escolha.
  ESC("Servidor P2P (experimental)",     V_LIGA, 2),   // local: p2pLocal
  ACAO("Endereço do servidor P2P"),
  ACAO("Testar servidor P2P"),
  // POSTERES PERSONALIZADOS (posterprov.h). Desligado de fabrica. LOCAL: o web
  // nao tem esta escolha e o servico e por aparelho/rede.
  ESC("Pôsteres personalizados",         V_POSTER_PROV, 5),   // local: posterProvLocal
  ACAO("Endereço do SpatialPosters"),
  ACAO("Token do SpatialPosters"),
  ACAO("Parâmetros do SpatialPosters"),
  ACAO("Chave do RPDB"),
  ACAO("Modelo de URL dos pôsteres"),
  ACAO("Testar pôsteres"),
  ESC("Layout da home",             V_HOME_LAYOUT, 3), // local: ver V_HOME_LAYOUT
  ACAO("Chave do AllDebrid"),
  ACAO("Testar chave do AllDebrid"),
  ACAO("Chave do Real-Debrid"),
  ACAO("Chave do TorBox"),
  ACAO("Chave do Premiumize"),
  ACAO("Testar chave do Real-Debrid"),
  ACAO("Testar chave do TorBox"),
  ACAO("Testar chave do Premiumize"),
  ESC("Usar sempre o catálogo do Nuvio",          V_LIGA, 2),   // local: soCinemetaLocal
  // Notas na linha do titulo (ver o enum). Ligado/Desligado como as demais.
  ESC("IMDb",                       V_LIGA, 2),   // local: notaTituloImdb
  ESC("Rotten Tomatoes (crítica)",  V_LIGA, 2),   // local: notaTituloTomates
  ESC("Popcornmeter (público)",     V_LIGA, 2),   // local: notaTituloAudiencia
  ESC("Metacritic (crítica)",       V_LIGA, 2),   // local: notaTituloMeta
  ESC("Metacritic (usuários)",      V_LIGA, 2),   // local: notaTituloMetaUser
  ESC("Trakt",                      V_LIGA, 2),   // local: notaTituloTrakt
  ESC("TMDB",                       V_LIGA, 2),   // local: notaTituloTmdb
  ESC("Letterboxd",                 V_LIGA, 2),   // local: notaTituloLetter
  ESC("MyAnimeList",                V_LIGA, 2),   // local: notaTituloMal
  ESC("Roger Ebert (crítica)",      V_LIGA, 2),   // local: notaTituloEbert
  ESC("Nota do MDBList",            V_LIGA, 2),   // local: notaTituloScore
  // O ESTADO DESTE INTERRUPTOR NAO MORA EM valor[]: ele e o que recomenda.c diz
  // (recomenda_pesquisavel), reescrito a cada quadro em ajustes_atualizar.
  // Duas fontes da verdade para "estou aparecendo para os outros?" divergiriam
  // no primeiro sair/entrar de conta — e o erro seria a pessoa achar que esta
  // escondida estando visivel.
  ESC("Perfil pesquisável",              V_LIGA, 2),
  ACAO("Meu perfil público"),
  ESC("Contorno do vidro",               V_LIGA, 2),   // local: vidroContornoLocal
  ESC("Som do trailer",              V_LIGA, 2),   // local: trailerDestaqueSomLocal; #509: vale para todo trailer
  // Em DECIMOS de segundo (0,2 s a 10 s): textoValor escreve "2,2 s".
  NUM("Espera do trailer no destaque",   2, 100, 2, " s"), // local: trailerDestaqueEsperaLocal
  // Era o 90 fixo de montarContinuar/home_registrar_retorno/proximo.h. Local:
  // o web nao tem a escolha.
  NUM("Percentual assistido",            70, 98, 1, "%"),  // local: cwConcluidoLocal
  ESC("Usar os add-ons do perfil principal", V_LIGA, 2), // local: addonsPrincipalLocal
  ESC("Transição do destaque",   V_HERO_TRANSICAO, 2), // local: heroTransicaoLocal
  ESC("Pôsteres do add-on",               V_LIGA, 2),   // local: posterAddonLocal
  ESC("Fundo do destaque do add-on",      V_LIGA, 2),   // local: fundoAddonLocal
  ESC("Logo do add-on",                   V_LIGA, 2),   // local: logoAddonLocal
  ESC("Arte das pastas da conta",        V_LIGA, 2),   // local: colArteContaLocal
  ESC("Selos coloridos",                 V_LIGA, 2),   // local: selosColoridosLocal
  ESC("Som do trailer na página do título", V_LIGA, 2), // local: trailerDetalheSomLocal
  ESC("Resolução principal",             V_LIVETV_RES, 5),    // local: liveTvResolucaoLocal
  ESC("Formato do Xtream",               V_LIVETV_FMT, 3),    // local: xtreamFormatoLocal
  ESC("Espera para abrir o canal",       V_LIVETV_ESPERA, 3), // local: liveTvEsperaLocal
  ACAO("Diagnóstico da Live TV"),
  ESC("Modo do player da Live TV",       V_LIVETV_MODO, 3),   // local: liveTvModoLocal
  ESC("Proxy de TS da Live TV",          V_LIGA, 2),          // local: liveTvProxyLocal
  ESC("Relógio na tela",                 V_LIGA, 2),          // local: relogioTelaLocal
  ESC("Posição do relógio",              V_RELOGIO_POS, 3),   // local: relogioPosLocal
  ESC("Selo de assistido nos pôsteres",  V_SELO_VISTO, 3),    // local: seloVistoLocal
  ESC("Miniaturas na barra de tempo",    V_LIGA, 2),          // local: seekrLocal
  ACAO("Chave do Seekr"),
  ACAO("Testar chave do Seekr"),
  ESC("Fita de miniaturas",              V_LIGA, 2),          // local: seekrFitaLocal
  NUM("Sincronia da miniatura",          -60, 60, 1, " s"),   // local: seekrAjusteLocal
  ESC("Ao sair do player",               V_SAIDA_PLAYER, 2),  // local: saidaPlayerLocal
  ESC("Perguntar o que achou nos créditos", V_LIGA, 2),     // local: reacaoCreditosLocal
  ESC("Espera pelos add-ons",            V_FONTE_PRAZO, 7),   // local: fonteEsperaLocal
  ACAO("Ver o registro na tela"),
  ESC("Medidor de desempenho",           V_MEDIDOR, 4),       // local: medidorFormaLocal
  ACAO("Guia de uso"),
  ESC("Pacote de selos",                 V_SELOS_PACOTE, 4),   // por perfil: selospacote.c
  ACAO("Adicionar pacote de selos"),
  ACAO("Remover pacote"),
  ESC("Tamanho da interface",            V_TAMANHO_UI, 9),    // local: tamanhoUiLocal
  ESC("Fundo",                           V_FUNDO, 3),         // local: fundoLocal
  ESC("Opacidade do vidro",              V_VIDRO_OPAC, 5),    // local: vidroOpacLocal
  ESC("Vidro fosco",                     V_VIDRO_FOSCO, 3),   // local: vidroFoscoLocal
  ESC("Ícone do app", V_ICONE_APP, ICONEAPP_N),
  ACAO("Discord"),
  ESC("Tamanho dos ajustes", V_TAMANHO_AJUSTES, 3),
  ESC("Esconder logo durante o trailer", V_LIGA, 2),
  ESC("Idioma da legenda secundária",    V_LINGUA, 2),
  ESC("Sincronia por áudio",             V_LIGA, 2),
  ESC("Cache de seek em disco",          V_CACHE_SEEK, 4),
  ESC("Zoom no trailer e no player (experimental)", V_LIGA, 2),   // local: trailerZoomTpkLocal (.tpk)
  ACAO("Plugins"),
  ESC("Servidores pessoais (experimental)", V_LIGA, 2),   // local: jellyfinLocal
  ACAO("Endereço do Jellyfin"),
  ACAO("Entrar no Jellyfin"),
  ACAO("Sair do Jellyfin"),
  ESC("Mostrar opções avançadas",       V_LIGA, 2),   // local: avancadasLocal
  ESC("Posição da segunda legenda",      V_LEG2_POS, 2),      // local: legenda2PosLocal
  ESC("Tamanho", V_LEG2_TAMANHO, 27),  // local: legenda2TamanhoLocal
  ESC("Cor",          V_LEG2_COR, 7),      // local: legenda2CorLocal
  ESC("Fundo",        V_LEG2_FUNDO, 6),    // local: legenda2FundoLocal
  ESC("Borda",        V_LEG2_BORDA, 4),    // local: legenda2BordaLocal
  ACAO("Endereço do Emby"),
  ACAO("Entrar no Emby"),
  ACAO("Sair do Emby"),
  ACAO("Entrar no Plex"),
  ACAO("Servidor do Plex"),
  ACAO("Sair do Plex"),
  ESC("A escolha automática prioriza",   V_FONTE_PRIORIDADE, 4), // local: fontePrioridadeLocal
  ESC("HDR e Dolby Vision",              V_FONTE_HDR, 3),        // local: fonteHdrLocal
  ESC("Logo do app",                     V_LOGO_APP, 2),         // local: logoAppLocal
  ESC("Abertura do app",                 V_ABERTURA, 3),         // local: aberturaAppLocal
  ESC("Receber enquetes",                V_LIGA, 2),             // local: enquetesLocal (espelho do opt-out da conta)
  ESC("Buscar no Cinemeta",              V_LIGA, 2),             // local: buscaCinemetaLocal
  ESC("Tela de descanso",                V_ESMAECER, 6),         // local: esmaecerLocal
  ESC("Brilho da interface no player",   V_BRILHO_PLAYER, 4),    // local: brilhoPlayerLocal
  ACAO("Novidades 2.0"),
  ESC("Manter o vídeo pronto ao sair",   V_LIGA, 2),             // local: manterVideoLocal
  ESC("Estilo do descanso",              V_DESCANSO_ESTILO, 3),  // local: descansoEstiloLocal
  ESC("Títulos da vitrine",              V_DESCANSO_FONTE, 3),   // local: descansoFonteLocal
  ESC("Formato do relógio",              V_RELOGIO_12H, 2),      // local: relogio12hLocal
  ESC("Tamanho máximo",                  V_TAMANHO_GB, 7),       // local: tamanhoMaxLocal
  ESC("Tamanho mínimo",                  V_TAMANHO_GB, 7),       // local: tamanhoMinLocal
  ACAO("Apoiar o projeto"),
  ESC("Legenda forçada automática quando o áudio for no seu idioma", V_LIGA, 2), // local: legendaForcadaLocal
  ESC("Classificação no player",         V_LIGA, 2),             // local: classifPlayerLocal
  ESC("Fontes do automático",            V_FONTE_ESCOPO, 3),  // por perfil: stream_auto_play_source
  ACAO("Add-ons permitidos"),                                  // fonteregra.c (conta)
  ACAO("Plugins permitidos"),                                  // fonteregra.c (conta)
  ESC("Usar os outros se não houver",    V_LIGA, 2),          // por perfil: fonteOutrosLocal
  ESC("Coincidência por regex",          V_FONTE_REGEX, 3),   // por perfil: fonteRegexLocal
  ACAO("Padrão da regex"),                                     // fonteregra.c (conta)
  ESC("Modelo de regex",                 V_FONTE_MODELO, 7),  // espelho de fonteregra_modelo_atual
  NUM("Espaço entre fileiras",           50, 300, 25, "%"),     // local: espacoFileirasLocal
  NUM("Espaço entre títulos",            50, 300, 25, "%"),     // local: espacoTitulosLocal
  ESC("Proporção padrão",                V_PROPORCAO, 9),        // local: proporcaoPadraoLocal
  ESC("Também em Continuar assistindo",  V_LIGA, 2),             // local: cwRetidoTambemLocal
  ESC("Continuar na escolha de perfil",  V_LIGA, 2),             // local: psContinuarLocal
  ESC("DTS convertido em",               V_DTS_SAIDA, N_DTS_SAIDA), // local: dtsSaidaLocal (.tpk: dtsTpkLocal)
  ESC("Dolby Vision em MKV (experimental)", V_LIGA, 2),          // local: dvMkvLocal
  ESC("Enviar histórico para a conta Nuvio", V_LIGA, 2),          // por perfil: histContaLocal
  ESC("Recursos sociais",                V_LIGA, 2),             // por perfil: socialLocal
  ACAO("Ordem dos add-ons"),                                   // fonteregra.c (local)
  ESC("Usar a ordem",                    V_FONTE_ORDEM_USO, 3), // por perfil: fonteOrdemUsoLocal
  ESC("Tocar enquanto confere a fonte", V_LIGA, 2),   // local: fonteTocarConferindoLocal
  ESC("Aquecer conexões ao abrir o título", V_LIGA, 2),   // local: fonteAquecerLocal
  ESC("Conferir várias fontes ao mesmo tempo", V_LIGA, 2),   // local: fonteConferirVariasLocal
  ESC("Preparar a fonte ao abrir o título", V_LIGA, 2),   // local: fontePrepararLocal
  ESC("Próximo episódio no Continuar",   V_LIGA, 2),   // por perfil: cwProximoLocal
  ESC("Resultados do catálogo do Nuvio na busca", V_BUSCA_NUVIO, 3), // local: buscaNuvioLocal
  ESC("Mostrar a fonte nos resultados da busca", V_LIGA, 2),   // local: buscaOrigemLocal
  ESC("Layout dos Ajustes",              V_LAYOUT_AJUSTES, 2),   // local: ajustesLayoutLocal (#339)
  ESC("Limite de espaço do P2P",         V_P2P_LIMITE, 5),   // local: p2pLimiteLocal (#334)
  ESC("Cache do P2P",                    V_P2P_DESTINO, 2),   // local: p2pDestinoLocal (#205)
  ESC("Espera por metadados P2P",        V_P2P_PRAZO_META, 4),   // local: p2pPrazoMetaLocal (#775)
  ESC("Folha de fontes",                 V_FOLHA_FONTE, 2),   // local: folhaFonteLocal (#782)
  ESC("Fontes carregando",               V_FONTE_CARGA, 2),   // local: fonteCargaBrilhoLocal (#774)
  ESC("Fonte na ficha do título",        V_LIGA, 2),   // local: detFonteAntecipLocal (#457)
  ESC("Cache USB para links diretos",    V_LIGA, 2),   // local: directCacheUsbLocal (#764)
  ESC("Ordem das fontes", V_FONTE_ORDEM_ADDON, 2), // local (#400)
  ESC("Sincronia automática da legenda", V_LIGA, 2),
  ESC("Mostrar no player", V_LEG_MOSTRAR, 2),
  ACAO("Aviso legal"),
  ESC("Brilho da interface em HDR", V_HDR_UI, 2),   // local: hdrUiLocal (#205)
  ESC("Tela de abertura do vídeo", V_TELA_ABERTURA, 2),   // local: telaAberturaLocal (#205)
  NUM("Mínimo para entrar no Continuar", 1, 20, 1, "%"),   // local: cwMinimoLocal
  ESC("Tamanho do buffer", V_BUFFER, 4),                 // local: bufferPlayerLocal
  ESC("Pular a abertura automaticamente", V_LIGA, 2),   // local: pularAberturaLocal
  ESC("Pular o resumo automaticamente", V_LIGA, 2),   // local: pularResumoLocal
  ESC("Tocar o próximo episódio automaticamente", V_LIGA, 2),   // local: proximoAutoLocal
  ESC("Pular o encerramento automaticamente", V_LIGA, 2),   // local: pularCreditosLocal
  NUM("Contagem do próximo episódio", 1, 60, 1, "s"),
  ESC("Modo da interface", V_INTERFACE_MODO, 3),
  ESC("Botão de microfone na busca", V_MIC_BUSCA, 3),   // local: micBuscaLocal (.tpk)
  ESC("Posição do menu", V_MENU_POS, 2),   // por perfil: menuTopoLocal (#461)
  ESC("Conquistas", V_LIGA, 2),                          // local: conquistasLocal
  ESC("Avisar depois dos créditos", V_LIGA, 2),          // local: conquistasAvisoLocal
  ESC("Dicas das conquistas secretas", V_LIGA, 2),       // local: conquistasDicasLocal
  ESC("Estilo das abas", V_ABAS_ESTILO, 5),   // por perfil: abasEstiloLocal (#205)
  ESC("Teclado", V_TECLADO_AND, 3),   // local: tecladoAndroidLocal (Android, LG, Samsung)
  ESC("Cor do contorno da legenda", V_LEG_CONTORNO_COR, 7),   // local: legendaContornoCorLocal (#475)
  ESC("Trocar provedor se falhar", V_LIGA, 2),
  ACAO("Ordem e limites dos provedores"),
  NUM("Links no Real-Debrid", 1, FONTEFALHA_MAX_LINKS, 1, ""),
  NUM("Links no TorBox", 1, FONTEFALHA_MAX_LINKS, 1, ""),
  NUM("Links no Premiumize", 1, FONTEFALHA_MAX_LINKS, 1, ""),
  NUM("Links no AllDebrid", 1, FONTEFALHA_MAX_LINKS, 1, ""),
  ESC("Trocar add-on se falhar", V_LIGA, 2),
  ACAO("Ordem e limites dos add-ons"),
  NUM("Links neste add-on", 1, FONTEFALHA_MAX_LINKS, 1, ""),
  ESC("Retomada rápida ao voltar", V_LIGA, 2),
  ESC("Tempo com o vídeo pronto", V_MANTER_PRAZO, 5),
  ESC("Tamanho das estatísticas ao vivo", V_ESTAT_TAMANHO, 4),   // local: estatTamanhoLocal (#338)
  ESC("Ocultar filmes assistidos", V_LIGA, 2), // por perfil, local: hideWatchedMoviesLocal
  ESC("Lado das estatísticas", V_LADO, 2),   // local: estatLadoLocal
  ACAO("Dicas do controle"),
  ESC("Mostrar gênero no destaque", V_LIGA, 2),   // local: heroGeneroLocal
  ESC("Mostrar add-on na abertura", V_LIGA, 2),   // local: aberturaAddonLocal (#205)
  ESC("Mostrar sinopse no destaque", V_LIGA, 2),   // local: heroSinopseLocal
  ESC("Mostrar notas no destaque",  V_LIGA, 2),   // local: heroNotasLocal
  ESC("Mostrar ano no destaque",     V_LIGA, 2),   // local: heroAnoLocal
  ESC("Mostrar duração no destaque", V_LIGA, 2),   // local: heroDuracaoLocal
  // A curadoria da fileira Herói (#205, curadoria.h): a URL de um JSON com
  // uma recomendação de filme. ACAO porque é um endereço, não uma escolha.
  ACAO("Endereço da curadoria"),
  ESC("Fundo da tela de abertura", V_ABERTURA_FUNDO, 3),   // local: aberturaFundoLocal (#508)
  ESC("Tamanho da sinopse", V_HERO_SINOPSE, 2),
  ESC("Tamanho dos cards de episódio", V_EP_TAMANHO, 3), // local: epTamanhoLocal (#205)
  ESC("Pré-carregar vídeo", V_LIGA, 2),

  ESC("Configuração dos provedores", V_PROVEDORES_ESCOPO, 2),
  ESC("Títulos no Mural", V_LIGA, 2),  // local: muralTitulosLocal (#521)
  ESC("Estilo da fileira de amigos", V_AMIGOS_ESTILO, 3),
  ESC("Preferir o idioma do áudio",    V_LIGA, 2),   // local: fonteIdiomaAudioLocal (fontenota.h)
  ESC("Segundo idioma do áudio",         V_LINGUA, 2),
#ifdef NV_ANDROID
  ACAO("Baixar registro"),
#endif

  ACAO("Filtros das fontes"),
  NUM("Tamanho máximo da fonte", 0, 1000, 1, " GB"),
  ACAO("Grupos de lançamento excluídos"),
  NUM("Tamanho", TXT_LEG_PCT_MIN, TXT_LEG_PCT_MAX, 10, "%"),
  ESC("Fonte da legenda", V_FONTE_UI, TXT_FAMILIA_N),
  ESC("Cor", V_LEG_COR, VIDEO_LEG_NCORES),
  ESC("Opacidade", V_LEG_OPAC, LEG_OPAC_N),
  ESC("Fundo", V_LEG_FUNDO, 2),
  ESC("Posição", V_LEG_POS, 8),
  ESC("Borda", V_LEG_BORDA, 3),
  NUM("Atraso", -LEG_ATRASO_MANUAL_MAX, LEG_ATRASO_MANUAL_MAX, 100, " ms"),
  ESC("Negrito", V_LIGA, 2),
  ESC("Cor da borda", V_LEG_COR_BORDA, VIDEO_LEG_NCORES),
  ACAO("Restaurar padrão"),
  ESC("Fonte da legenda", V_LEG2_FONTE, TXT_FAMILIA_N + 1),
  ESC("Opacidade", V_LEG2_OPAC, LEG_OPAC_N + 1),
  ESC("Posição", V_LEG2_POSICAO, 9),
  NUM("Atraso", -LEG_ATRASO_MANUAL_MAX, LEG_ATRASO_MANUAL_MAX, 100, " ms"),
  ESC("Negrito", V_LEG2_NEGRITO, 3),
  ESC("Cor da borda", V_LEG2_COR_BORDA, VIDEO_LEG_NCORES + 1),
  ACAO("Restaurar padrão"),
  ESC("Exibição padrão das coleções", V_COLECAO_EXIBICAO, VT_LAY_N),
  ESC("Player", V_PLAYER_EXTERNO, 3),                    // local: playerExternoLocal
  ESC("Áudio do trailer", V_TRAUD, 2),   // n real em nValores
  ESC("Player para anime", V_PLAYER_EXTERNO, 3),        // n real em nValores; local: playerExternoAnimeLocal
  ESC("Estilo da tela de abertura", V_ABERTURA_ESTILO, 2),   // local: aberturaEstiloLocal
  ESC("Menu de contexto enriquecido", V_LIGA, 2),              // local: menuCartazLocal
  ESC("Título das fileiras", V_TITULO_FIL, 4),   // local: rowTitleStyleLocal
  ESC("Qualidade do vidro", V_VIDRO_QUALIDADE, 3),   // local: vidroQualidadeLocal
  ESC("Fundo da Dinâmica", V_FUNDO_DIN, 5),                  // local: fundoDinamicaLocal
  ESC("Cor do fundo", V_FUNDO_DIN_COR, 17),                  // local: fundoDinamicaCorLocal
  ESC("Escala de texto e componentes", V_ESCALA_TEXTO, 6),   // local: escalaTextoLocal
  ESC("Preferir o mesmo grupo de fonte", V_LIGA, 2),          // local: fonteGrupoLocal
  ESC("Reusar o grupo entre sessões", V_LIGA, 2),             // local: fonteGrupoSessoesLocal
  ESC("Reusar o último link", V_LIGA, 2),                     // local: linkReusarLocal
  ESC("Validade do último link", V_LINK_PRAZO, 9),            // local: linkPrazoLocal
  ESC("Espaçamento das fileiras", V_DET_ESPACO, 3),          // local: detEspacoLocal
  ESC("Estilo do foco", V_FOCO_ESTILO, 2),   // local: focoEstiloLocal
  ACAO("Ordem das notas na linha do título"),   // local: notaTituloOrdem
  ESC("Tom da arte", V_ARTE_TOM, 2),                       // local: artToneLocal
  ESC("Fundo do Palco", V_PALCO_FUNDO, 7),
  ESC("Listas e guias por URL",          V_URL_LISTA, 9),     // por perfil: ltv-urls-p<N>.txt (tamanho dinamico)
  ACAO("Adicionar lista M3U"),
  ACAO("Adicionar guia XMLTV"),
  ACAO("Remover a escolhida"),
  ESC("Nota nos episódios", V_NT_EP, 5),   // local: notaEpisodio
  ESC("Sugerir categorias dos canais", V_LIGA, 2),   // local: liveTvSugerirLocal
  NUM("Ajuste do áudio (ms)", -AUDSYNC_OFFSET_MAX_MS, AUDSYNC_OFFSET_MAX_MS, AUDSYNC_OFFSET_STEP_MS, " ms"),
  ESC("Conta com limite de conexões", V_CONEXOES, 3),
  ESC("Ampliar interface", V_AMPLIAR_UI, 3),
  ESC("Fontes do Guia de TV", V_GUIA_FONTE, 5),
  ACAO("Atualizar canais e programação"),
  ACAO("URL da lista M3U"),
  ACAO("URL da programação XMLTV"),
  ACAO("Remover lista M3U"),
  ESC("Conta de TV ao vivo", NULL, 1),
  ACAO("Adicionar conta Xtream"),
  ACAO("Adicionar lista M3U"),
  ACAO("Adicionar portal Stalker"),
  ACAO("Nome da conta"),
  ESC("Conta ativada", V_LIGA, 2),
  ACAO("Remover conta de TV ao vivo"),
  ESC("Xtream", NULL, 1),
  ESC("M3U", NULL, 1),
  ESC("Stalker", NULL, 1),
  ESC("Conta de TV ao vivo", V_IPTV_ACOES, 2),
  ESC("Remover conta de TV ao vivo", V_IPTV_EXCLUIR, 2),
  ACAO("Salvar"),
  ACAO("Cancelar"),
  ESC("Ordenação", V_GUIA_ORDEM, 2),
  ACAO("Ordem"),
  ESC("Memória da programação", V_EPG_MEMORIA, 3),
  ESC("Ocultar categorias", NULL, 1),
  ESC("Fileira da Biblioteca", V_LIGA, 2),   // local: libraryRowLocal
  ESC("Algoritmo de ampliação", V_AMPLIACAO_ALGO, 6),
  NUM("Nitidez", 0, 4, 1, NULL),
  ESC("Interface em HDR (teste)", V_VIDRO_FOSCO, 2),
  ACAO("Limpar cache"),
  ESC("Reprodução em túnel", V_VIDRO_FOSCO, 2),
  ESC("Dolby Vision P7 para P8.1 (experimental)", V_LIGA, 2),
  ESC("Tirar HDR10+ do vídeo", V_LIGA, 2),                   // local: hdr10pStripLocal
  ESC("Registro na rede local", V_LIGA, 2),                   // local: logRedeLocal
  ESC("Formato no player", V_PLR_FORMATO, 5),          // local: plrFormatoLocal
  ESC("Perfil infantil",                 V_LIGA, 2),             // local: perfilinfantil.c (por perfil)
  ESC("Guardar diário na conta",         V_LIGA, 2),          // espelho de diarionuvem.c
  ESC("Comentários do Trakt ao pausar", V_LIGA, 2),   // local: pausaComentariosLocal
  ESC("Notas ao pausar", V_LIGA, 2),                  // local: pausaNotasLocal
  ESC("Elenco ao pausar", V_LIGA, 2),                 // local: pausaElencoLocal
  ESC("Posição do formato no player", V_PLR_FORMATO_POS, 2),   // local: plrFormatoPosLocal
  ESC("Mostrar o codec do áudio", V_LIGA, 2),          // local: plrCodecLocal
  ESC("Suavizar degradês", V_DEGRADES, 3),
  ESC("Taxa de atualização da tela", V_AFR, 2),
  ESC("Tamanho do destaque", V_HERO_TAMANHO, 3),       // local: heroSizeLocal
  ESC("Topo da página", V_DET_TOPO, 3),
  ESC("Onde você já viu o elenco", V_LIGA, 2),
  ESC("Prévia grande no Guia TV",       V_LIGA, 2),          // local: guiaPreviaGrandeLocal
  ESC("Preferir faixa original", V_LIGA, 2),
  ESC("Normalizar volume", V_LIGA, 2),
  ESC("Debrid", V_LIGA, 2),
  ESC("Add-ons", V_LIGA, 2),
  ESC("Legendas com estilo", V_LIGA, 2),
  ESC("Mostrar detalhes da pasta no destaque", V_LIGA, 2),
  ESC("Quando iniciar a prévia", V_GUIA_INICIO, 2),
  ESC("Prévia sem som", V_LIGA, 2),
  ESC("Alcance do guia", V_GUIA_DIAS, 3),
  ESC("Ocultar Dolby Vision incompatível", V_AUTO_LIGA, 3),
  ESC("Ocultar áudio incompatível", V_AUTO_LIGA, 3),
  ESC("Ocultar vídeo incompatível", V_AUTO_LIGA, 3),
  ESC("Mostrar na tela inicial do Android TV", V_LIGA, 2),
  ACAO("URL do servidor Nuvio"),
  ESC("Tamanho dos perfis", V_PS_TAMANHO, 3),
  ESC("Agrupar variantes dos canais", V_LIGA, 2),
  ESC("Esportes", V_LIGA, 2),
  ESC("Capítulos no player", V_CAP_TIPOS, 8),         // local: chaptersKindsLocal (2.0.9)
  ACAO("ID do Anime-Skip"),
  ESC("Provedor das miniaturas", V_PREVIA_PROV, NV_PREVIA_N),          // local: previaProvedorLocal
  ACAO("Servidor OpenSeek"),
  ACAO("Parear com o OpenSeek"),
  ACAO("Estado do OpenSeek"),
  ACAO("Biblioteca compartilhada"),
  ACAO("Miniaturas 30 s mais cedo"), ACAO("Miniaturas 5 s mais cedo"), ACAO("Miniaturas 1 s mais cedo"),
  ACAO("Miniaturas 1 s mais tarde"), ACAO("Miniaturas 5 s mais tarde"), ACAO("Miniaturas 30 s mais tarde"),
  ACAO("Desfazer o ajuste"), ACAO("Vídeo errado: rejeitar"),
  NUM("Resolução das miniaturas", 0, 3, 1, NULL),
  ESC("Avisos de atualização",            V_LIGA, 2),
  ESC("Lembrar o último perfil",          V_LIGA, 2),
  ESC("Botão de pular a abertura",        V_LIGA, 2),
  ESC("Botão de pular o resumo",          V_LIGA, 2),
  ESC("Botão de pular os créditos",       V_LIGA, 2),
  // DIAGNOSTICO (Matis94): cartao de download do registro, so desta TV.
  ESC("QR de diagnóstico", V_LIGA, 2),                         // local: diagnosticsQrLocal
  ESC("Posição dos selos (Do add-on)", V_SOURCE_BADGE_POSITION, 2),   // local: sourceBadgePositionLocal
  ESC("Dolby Vision P7: manter mapeamento (experimental)", V_LIGA, 2),   // local: dv7PreserveMappingLocal
  ESC("Áudio com Dolby Vision", V_DV_AUDIO, 3),   // local: dvAudioFixoLocal
  ESC("Dolby Vision MP4 (experimental)", V_LIGA, 2),
  ESC("Áudio de outra versão", V_LIGA, 2),
  ESC("Versões fora do cache", V_EXT_CACHE, 2),
  ESC("Passo da sincronização", V_EXT_PASSO, 3),
  ESC("Avisar sobre arquivos grandes", V_LIGA, 2),
  ESC("Download do arquivo de áudio", V_EXT_MODO, 2),
  ESC("Lembrar para os próximos episódios", V_LIGA, 2),
  ESC("Seguir durante todo o filme", V_LIGA, 2),
  ESC("Aviso de sincronização ajustada", V_LIGA, 2),
  ESC("Sincronizar automaticamente ao iniciar", V_LIGA, 2),
  ESC("Conexões do player da TV", V_HTTP_CONEXOES, 4),
  ESC("Conexões da conversão de DTS e Dolby Vision", V_HTTP_CONEXOES, 4),
  ESC("Dados do buffer", V_LIGA, 2),                        // local: bufferDataLocal
  ESC("Memória RAM na tela", V_LIGA, 2),                    // local: ramOverlayLocal
  ESC("Botão verde mostra a RAM na tela", V_LIGA, 2),        // local: ramGreenLocal
  ESC("Reduzir o buffer com pouca memória", V_LIGA, 2),      // local: bufferRamReduzLocal
  ESC("Títulos no carrossel do destaque", V_HERO_LISTA, 3), // local: heroListaLocal (#797)
  ESC("Botão flutuante para pular cenas", V_LIGA, 2),        // local: showSkipCenaLocal (#342)
  ESC("Personalização igual ao perfil principal", V_LIGA, 2),  // local: personalizacaoDoPerfilPrincipalLocal (#679)
  ESC("Evitar legendas SDH", V_LIGA, 2),                    // local: legendaEvitarSdhLocal (#743)
  ESC("Tarjas pretas no player", V_LIGA, 2),                 // local: barrasPretasLocal (#768)
  ESC("Motor de legendas ASS", V_LIGA, 2),                   // local: assMotorNovoLocal (.tpk, PR 734)
  ESC(FT_AVISOS_FAROL, V_FAROL_AVISOS, 2),                 // local: farolAvisosLocal (#27)
  ACAO(FT_NOME),                                             // acao: abre o Farol (#23)
  ESC(FT_GOSTO_RECOMENDAR, V_LIGA, 2),                       // local/farolsinal: Recomendar nesta TV (#51)
  ACAO(FT_GOSTO_APRENDEU),                                   // acao: O que o Farol aprendeu (#51)
  ACAO(FT_GOSTO_ZERAR),                                      // acao: Zerar o gosto (#51)
  ESC(FT_GOSTO_LLM_SO_ESTA_TV, V_LIGA, 2),                   // local/farolconsent: So nesta TV (#51)
  ACAO("Perfis desta conta"),
  ESC("Tela ambiente ao pausar", V_LIGA, 2),                 // local: pausaAmbienteLocal
  ESC("Legenda ao silenciar ou voltar", V_LIGA, 2),          // local: legendaTemporariaLocal
  ESC("O que eu perdi?", V_LIGA, 2),                         // local: oQuePerdiLocal
  ACAO("Chave do Gemini"),                                   // valor em gemini.txt
  ACAO("Kit de Home"),   // homekitapp.c: o kit mora em kit-home-p<N>.json
  ESC("Legenda ASS com estilo", V_ASS_PESO, 3),              // local: legendaAssPesoLocal (fora do .tpk)
  ESC("Abrir tocando", V_LIGA, 2),                           // local: abrirTocandoLocal
  ESC("Código de ajuda no login", V_LIGA, 2),             // local: loginHelpCodeLocal
  ESC("Compartilhar compatibilidade", V_LIGA, 2),            // local: vaiTocarLocal (4.2)
  ESC("Pausar e voltar a TV ao vivo", V_LIGA, 2),            // local: timeshiftLocal
  ESC("Peça como fala", V_LIGA, 2),                          // local: pecaComoFalaLocal
  ACAO("Parear celular"),                                    // pecatv_parear
  ESC("Modo noite", V_MODO_NOITE, 3),                  // local: nightModeLocal
  ESC("Marcar cena no player", V_LIGA, 2),                   // local: marcarCenaLocal
  ACAO("Sessão pelo celular"),
  ESC("Usar um ajudante Nuvio da rede", V_LIGA, 2),    // local: casaUsarLocal
  ESC("Ajudar outras TVs da rede", V_LIGA, 2),         // local: casaAjudarLocal
  ESC("Limpar prefixos dos canais", V_LIGA, 2),       // local: guiaNomesLimposLocal
  ESC("Guia transparente sobre o vídeo", V_LIGA, 2),  // local: guiaTransparenteLocal
  ESC("Tela inicial ao abrir", V_TELA_INICIAL, 2),    // local: telaInicialLocal
  ESC("TV ao vivo neste perfil", V_LIGA, 2),          // local: perfilLiveTvLocal
  ESC("Modo sem spoilers nos esportes", V_LIGA, 2),   // local: esportesSemSpoilerLocal
  ESC("Sintonia automática no jogo", V_LIGA, 2),      // local: esportesAutosintoniaLocal
  ESC("Passthrough HDMI de áudio", V_LIGA, 2),        // local: audioPassthroughLocal
  ESC("Bitstream Dolby TrueHD", V_LIGA, 2),           // local: bitstreamTruehdLocal
  ESC("Bitstream DTS-HD", V_LIGA, 2),                 // local: bitstreamDtshdLocal
  ESC("Bitstream E-AC-3 (DD+)", V_LIGA, 2),           // local: bitstreamEac3Local
  ESC("Tecla Vermelha no player", V_COR_PLAYER, 6),   // local: corPlayerVermelhaLocal
  ESC("Tecla Verde no player", V_COR_PLAYER, 6),      // local: corPlayerVerdeLocal
  ESC("Tecla Amarela no player", V_COR_PLAYER, 6),    // local: corPlayerAmarelaLocal
  ESC("Tecla Azul no player", V_COR_PLAYER, 6),       // local: corPlayerAzulLocal
  ESC("Tecla Vermelha no guia", V_COR_GUIA, 6),       // local: corGuiaVermelhaLocal
  ESC("Tecla Verde no guia", V_COR_GUIA, 6),          // local: corGuiaVerdeLocal
  ESC("Tecla Amarela no guia", V_COR_GUIA, 6),        // local: corGuiaAmarelaLocal
  ESC("Tecla Azul no guia", V_COR_GUIA, 6),           // local: corGuiaAzulLocal
  ESC("Copiar para a rede", V_LIGA, 2),   // local: dvrSmbAtivoLocal
  ACAO("Servidor na rede"),                     // local: dvrSmbHostLocal
  ACAO("Pasta na rede"),                       // local: dvrSmbShareLocal
  ACAO("Usuário na rede"),                                // local: dvrSmbUserLocal
  ACAO("Senha na rede"),                                  // local: dvrSmbCredLocal
  ACAO("Testar a pasta na rede"),                         // local: dvrSmbTestarLocal
  NUM("Opacidade do fundo", 0, 100, 5, "%"),           // player.txt: leg_fundo_opac
  NUM("Espaçamento", VIDEO_LEG_ESPACO_MIN, VIDEO_LEG_ESPACO_MAX, 1, " px"), // player.txt: leg_espaco
  ESC(FT_AJ_SENSE_SEGURAR, V_SEGURAR_ILHA, 2),         // local: senseSegurarIlhaLocal
  ESC(FT_SENSE_BYOK_PROVEDOR, V_BYOK_PROV, 5),         // local: sense-byok.txt (nunca vai para ajustes.txt)
  ACAO(FT_SENSE_BYOK_CHAVE),
  ACAO(FT_SENSE_BYOK_APAGAR),
  ACAO("Configurar um servidor"),
  ESC("Pegou no sono", V_LIGA, 2),                     // local: dormiuLocal
  ACAO("Remover kit de Home"),
  ESC("Downmix estéreo Android", V_LIGA, 2),
  ESC("Progresso da temporada", V_DET_PROG, 2),
  ESC("Estilo de página", V_PAGINA_ESTILO, 2),
  ESC("Queimar ASS pelo TorBox", V_LIGA, 2),             // local: legendaQueimarLocal (2.0.9)
  ESC("Esconder repetidos", V_LIGA, 2),                        // local: externalAudioHideCopiesLocal (2.0.9)
  ESC("Ordenar como os add-ons", V_LIGA, 2),                   // local: externalAudioSortAddonsLocal (2.0.9)
  ESC("Sincronia por áudio em rede móvel", V_LIGA, 2),   // local: legendaSyncAudioMovelLocal (Android, 2.0.9)
  ESC("Enviar marcadores de pulo", V_LIGA, 2),          // local: introEnvioLocal (#494)
  ACAO("Chave do TheIntroDB"),
  ACAO("ID de contribuinte do AniSkip"),
  ESC("Acabamento dos cartões", V_CARTAO_ACAB, 3),      // local: acabamentoCartaoLocal (24/12/2026)
  ACAO("Calibrar a interface"),
  ESC("Luz do fundo", V_LUZ_FUNDO, 4),                  // local: luzFundoLocal (25/12/2026)
  ESC("Brilho do texto", V_TEXTO_BRILHO, 4),            // local: textoBrilhoLocal (25/12/2026)
  ESC("Fundo na cor de destaque", V_LIGA, 2),           // local: fundoAcentoLocal
  ACAO("Conectar celular"),
  ACAO("Espaço nesta TV"),
  ESC("Guardar gravações", V_GRAV_LUGAR, 2),            // local: gravLugarLocal
  ESC("Apagar cache sozinho", V_LIGA, 2),               // local: cacheAutoLocal
  ESC("Copiar os ajustes", V_COPIA_AJ, 2),              // local: copiaAjustesLocal
  ACAO("Trazer a cópia"),
  ACAO("Tailscale"),
  ESC("Digitar pelo celular na busca",   V_BUSCA_CELULAR, 3),   // local: buscaCelularLocal
  ESC("Números do relógio",              V_RELOGIO_PESO, 2),    // local: relogioPesoLocal
  ESC("Forma dos cartões", V_FIL_FORMA, 8),             // local: formaCartoesLocal (26/12/2026)
  ACAO("Equipamentos e capacidades"),
  ESC("Lado dos botões", V_LADO, 2),
  ESC("Informações do botão", V_PLR_INFO_POS, 2),
  ESC("Baixar canais em paralelo", V_LIGA, 2),          // local: liveTvTurboLocal
  ESC("Retomar de onde parou", V_LIGA, 2),               // espelho de cwRetomarAutoLocal (#1307)
  ESC("Pôsteres localizados do TMDB", V_LIGA, 2),
  ESC("Quanto traduzir", V_TRAD_FLUXO, 2),               // local: traducaoFluxoLocal (#1538)
  ESC("Home da direita para a esquerda", V_LIGA, 2),
  ESC("Fundo da Biblioteca", V_BIB_FUNDO, 2),           // local: bibFundoLocal (PR 13b)
  ESC("Quando só restar outro corte", V_OUTRO_CORTE, 3),   // local: outroCorteLocal
};

// Nome de cada opcao no arquivo. O formato era POSICIONAL — uma linha por
// opcao, na ordem do enum — e por isso acrescentar uma opcao no meio fazia o
// arquivo de quem ja tinha o app aplicar os valores errados, em silencio. Com
// chave por linha, opcao nova nasce no padrao e as antigas continuam onde
// estavam. Os nomes seguem os do app web onde existe correspondente.
static const char *CHAVE[] = {
  "qualidade", "dolbyVision", "dolbyAtmos",
  "legendaIdioma", "audioIdioma", "pauseOverlayEnabled",
  // Sem "-": grava no ajustes.txt como qualquer outra. Nao tem equivalente na
  // conta (o app web nao expoe esta escolha), entao o blob simplesmente nao
  // traz a chave e o valor local fica de pe.
  "escolherFonteManual",
  // LOCAIS (#130), mesma razao: o app web nao tem estas escolhas.
  "fonteAutoLocal", "fonteReporLocal", "fonteTextoLocal",
  "modernLandscapePostersEnabled", "modernHeroFullScreenBackdropEnabled", "heroFundoLocal",
  // LOCAL, e em ingles como pedido: o app web nao tem esta escolha (grep em
  // NuvioWeb 0.3.38 por hero/backdrop: so buildHeroBackdropSources, sem
  // preferencia), entao nao ha chave dele para reusar.
  "heroDifferentFromCard", "trailerHero",
  // "-": local, nao vem da conta e nao vai para ajustes.txt. Os dois vivem em
  // fileirasui.txt (fileiras.c) e a conta nao tem chave equivalente — o teto do
  // web para este runtime e uma CONSTANTE (HOME_MAX_ROWS_LEGACY_TV), nao uma
  // preferencia, e a ordem da conta nunca pode ser ESCRITA pela TV.
  "-limiteFileiras", "-ordenarFileiras",
  // LOCAL (#95): nao ha chave no blob da conta — o app web nao expoe isto.
  "collapseSidebar", "modernSidebar", "modernSidebarBlur",
  "heroSectionEnabled", "-heroCatalogKeys",
  // LOCAL, e nao do web: o app oficial nao tem tela de escolha de perfil com
  // fundo de arte, entao nao ha campo equivalente no blob da conta.
  "perfilFundoLocal",
  "discoverLocation", "posterLabelsEnabled", "catalogAddonNameEnabled",
  "catalogTypeSuffixEnabled", "hideUnreleasedContent",
  "homeImdbRatingsVisibility", "classicFocusGradientEnabled",
  "continueWatchingEnabled",
  // LOCAL, e nao do web: o app oficial nao tem esta escolha, entao nao ha
  // campo dela no blob da conta. Chave propria para nao colidir com um nome
  // que o servidor possa criar depois.
  "cwOkLocal",
  // LOCAL, e nao do web: o app oficial nao tem esta escolha, entao nao ha
  // campo dela no blob da conta. Chave propria para nao colidir com um nome
  // que o servidor possa criar depois.
  "cwFonteLocal",
  "continueWatchingCardStyle",
  "useEpisodeThumbnailsInCw", "blurContinueWatchingNextUp",
  "nextUpFromFurthestEpisode", "showUnairedNextUp", "continueWatchingSortMode",
  "blurUnwatchedEpisodes", "detailPageTrailerButtonEnabled",
  "preferExternalMetaAddonDetail", "showFullReleaseDate", "detalheVeu", "trailerAuto", "trailerQualidade", "trailerAspecto",
  // LOCAL: o app web nao tem esta escolha (NuvioWeb 0.3.38: trailerSource e
  // estado interno da tela de detalhe, nenhuma chave em settings/), entao o
  // nome e proprio e somenteDesteAparelho o segura aqui.
  "trailerFonteLocal",
  "focusedPosterBackdropExpandEnabled", "focusedPosterBackdropExpandDelaySeconds",
  "fastHorizontalNavigationEnabled",
  "bordaFocoCartaz",
  "cardDepthEnabled", "cardDepthEdgeStrength", "cardDepthSheenStrength",
  "cardDepthEdgeCoverage", "cardDepthPostersEnabled",
  "cardDepthContinueWatchingEnabled", "cardDepthEpisodeCardsEnabled",
  "cardDepthCastEnabled", "cardDepthTrailersEnabled",
  "posterCardWidthDp", "posterCardCornerRadiusDp", "qualidadeImagem",
  "idioma", "animacoes", "resolucaoUi",
  // A conta JA MANDAVA esta chave e o app a jogava fora: ela vem dentro de
  // theme_settings no blob de ajustes (profileSettingsSyncService.js), e o
  // laco de ajustes_aplicar_blob so procura as chaves que estao nesta lista.
  // Quem escolher JADE no app web ganha o anel jade na TV sem configurar de
  // novo — e o contrario tambem vale.
  "selected_theme",
  // LOCAL, sem o "-" para sobreviver ao fechamento: o web nao tem esta escolha.
  "corDaLogoLocal",
  // Conta: sao linhas locais, nao vem nem vao para o perfil na nuvem.
  // "salvosDestino" e LOCAL como cwFonteLocal, e por isso SEM o "-": o app
  // oficial nao tem esta escolha, entao nao ha campo dela no blob da conta —
  // mas ela precisa sobreviver ao fechamento, e gravar() pula toda chave
  // iniciada por "-".
  "-perfil", "-sync", "-addons",
  // Portal IPTV: os VALORES moram em stalker-p<N>.txt, por perfil, porque um
  // deles e credencial (ver stalker.h). Aqui sao so linhas de tela, e por isso
  // levam "-": nada delas entra no ajustes.txt nem no blob da conta.
  "-stalkerPortal", "-stalkerMac", "-stalkerLimpar",
  "-xtreamServidor", "-xtreamUsuario", "-xtreamSenha", "-xtreamLimpar",
  // A grade e LOCAL e sem "-": o app oficial nao tem a escolha (#158).
  "-xtreamConta", "epgPaisLocal",
  "salvosDestino", "-trakt", "-simkl", "-sair",
  "-versao", "-atualizar", "-registro", "envioAuto", "-espaco", "texturasMB",
  // Integracoes: os nomes sao exatamente os que profileSettingsSyncService.js
  // exporta dentro de tmdb_settings / mdblist_settings — a conta aplica e a
  // TV respeita a escolha feita no app web, e vice-versa.
  "tmdb_enabled", "tmdb_language", "tmdb_use_artwork", "tmdb_use_basic_info",
  "tmdb_use_details",
  "tmdb_use_release_dates", "tmdb_use_credits", "tmdb_use_productions",
  "tmdb_use_networks", "tmdb_use_episodes", "tmdb_use_trailers",
  "tmdb_use_more_like_this", "tmdb_use_collections",
  "tmdb_enrich_continue_watching",
  // A chave do mdblist chega pelas CREDENCIAIS da conta (sync.c), nao pelo
  // blob de ajustes; a linha aqui so mostra o estado, por isso o "-".
  "mdblist_enabled", "-mdblistChave",
  "mdblist_show_trakt", "mdblist_show_imdb", "mdblist_show_tmdb",
  "mdblist_show_letterboxd", "mdblist_show_tomatoes", "mdblist_show_audience",
  "mdblist_show_metacritic", "mdblist_show_mal",
  // "-": o VALOR mora em fanart.txt (dados), por aparelho; e credencial, nao
  // entra no ajustes.txt nem no blob da conta.
  "-fanartChave",
  "-diagnostico",
  "-velocidade",
  // Locais e SEM o "-": sobrevivem ao fechamento, e o web nao tem a escolha.
  "menuExplorarLocal", "menuGuiaLocal", "menuAgendaLocal", "menuPerfilLocal",
  // Tres modos (V_FOCO_TRAILER). Na CONTA continua o booleano do web
  // (layoutPreferences), focusedPosterBackdropTrailerEnabled: ver chaveConta.
  // O nome no arquivo mudou porque o indice mudou de sentido (V_LIGA: 0 =
  // Ligado; aqui 0 = Desligado) e a chave velha migra (focoTrailerMigrar).
  "trailerCartazModo",
  "itensFileiraLocal",
  "fonteInterface",
  "gpuEfeitosLocal",
  // LOCAL e SEM o "-": o web nao tem esta escolha e ela precisa sobreviver.
  "vidroLocal",
  // Ligado: LOCAL e SEM o "-" (sobrevive ao fechamento). O endereco mora em
  // p2p.txt (dados), por aparelho; o teste e so uma acao.
  "p2pLocal", "-p2pEndereco", "-p2pTestar",
  // Escolha LOCAL e sem "-". Os campos moram em posteres.txt (dados), por
  // aparelho, e o teste e so uma acao.
  "posterProvLocal", "-posterInst", "-posterToken", "-posterExtra",
  "-posterChave", "-posterModelo", "-posterTestar",
  // LOCAL e SEM o "-": a Dinamica nao existe na conta (ver V_HOME_LAYOUT).
  "homeLayoutLocal",
  // Credenciais: moram em debrid.txt (dados), por aparelho, nunca aqui.
  "-debridAD", "-debridADTestar", "-debridRD", "-debridTB", "-debridPM",
  "-debridRDTestar", "-debridTBTestar", "-debridPMTestar",
  // LOCAL e SEM o "-": o web nao tem esta escolha e ela precisa sobreviver.
  "soCinemetaLocal",
  // LOCAIS e SEM o "-": sobrevivem ao fechamento; o web nao tem a linha.
  "notaTituloImdb", "notaTituloTomates", "notaTituloAudiencia", "notaTituloMeta",
  "notaTituloMetaUser", "notaTituloTrakt", "notaTituloTmdb", "notaTituloLetter",
  "notaTituloMal", "notaTituloEbert", "notaTituloScore",
  // Sem gravar: o estado vive em recomendacoes-perfil.txt (recomenda.c), por conta.
  "-perfilPesquisavel", "-perfilEditar",
  // LOCAL e SEM o "-": visual desta TV, como a propria Interface de vidro.
  "vidroContornoLocal",
  // Locais: o app oficial nao tem estas duas escolhas.
  "trailerDestaqueSomLocal", "trailerDestaqueEsperaLocal",
  // LOCAL e SEM o "-": o web nao tem esta escolha e ela precisa sobreviver.
  "cwConcluidoLocal",
  // LOCAL e SEM o "-": escolha desta TV, somada a marca uses_primary_addons da
  // conta (ver perfis_ativo_addons).
  "addonsPrincipalLocal",
  // LOCAL e SEM o "-": o web nao tem esta escolha.
  "heroTransicaoLocal",
  // LOCAIS e SEM o "-": o web nao tem estas escolhas e elas precisam sobreviver.
  "posterAddonLocal", "fundoAddonLocal", "logoAddonLocal", "colArteContaLocal",
  // LOCAL e SEM o "-": o web nao tem esta escolha (la a cor vem do pacote).
  "selosColoridosLocal",
  // LOCAL e SEM o "-": o web nao tem esta escolha.
  "trailerDetalheSomLocal",
  // LOCAIS e SEM o "-": a rede, o provedor e a TV sao desta casa.
  "liveTvResolucaoLocal", "xtreamFormatoLocal", "liveTvEsperaLocal",
  "-liveTvDiag",
  "liveTvModoLocal",
  "liveTvProxyLocal",
  "relogioTelaLocal",
  "relogioPosLocal",
  "seloVistoLocal",
  // LOCAL e SEM o "-"; a chave e credencial e mora em seekr.txt (dados).
  "seekrLocal", "-seekrChave", "-seekrTestar",
  "seekrFitaLocal", "seekrAjusteLocal",
  "saidaPlayerLocal",
  // LOCAL e SEM o "-": o web nao tem a pergunta.
  "reacaoCreditosLocal",
  "fonteEsperaLocal",
  // "-": acao, nao grava. O medidor e LOCAL e SEM o "-": e desta TV.
  "-verRegistro", "medidorFormaLocal",   // era "medidorDesempenhoLocal" (V_LIGA): ver ajustes_dir
  "-guiaUso",
  // "-": a escolha mora em selos-p<N>.txt (por perfil), nao em ajustes.txt.
  "-selosPacote", "-selosPacoteAdd", "-selosPacoteRem",
  "tamanhoUiLocal",
  "fundoLocal",
  "vidroOpacLocal", "vidroFoscoLocal",
  "iconeAppLocal",
  "-discord",
  "tamanhoAjustesLocal",
  "logoTrailerLocal",
  "legendaSecundariaIdioma",
  "legendaSyncAudioLocal",
  "cacheSeekLocal",
  "trailerZoomTpkLocal",
  "-plugins",
  // LOCAL e SEM o "-" (sobrevive ao fechamento); o resto e acao/estado.
  "jellyfinLocal", "-jellyfinServidor", "-jellyfinEntrar", "-jellyfinSair",
  "avancadasLocal",
  "legenda2PosLocal", "legenda2EscalaLocal", "legenda2CorLocal", "legenda2FundoLocal", "legenda2BordaLocal",
  "-embyServidor", "-embyEntrar", "-embySair", "-plexEntrar", "-plexServidor", "-plexSair",
  "fontePrioridadeLocal", "fonteHdrLocal",
  "logoAppLocal", "aberturaAppLocal",
  "enquetesLocal",
  "buscaCinemetaLocal",
  "esmaecerLocal", "brilhoPlayerLocal",
  "-novidades20",
  "manterVideoLocal",
  "descansoEstiloLocal", "descansoFonteLocal",
  "relogio12hLocal",
  "tamanhoMaxLocal", "tamanhoMinLocal",
  "-apoiar",
  "legendaForcadaLocal",
  "classifPlayerLocal",
  // #202. O escopo usa o NOME do oficial (stream_auto_play_source no blob)
  // para ir e voltar da conta; as listas e o padrao sao de fonteregra.c. O
  // "usar os outros" e o modo da regex o oficial nao tem: nascem POR PERFIL
  // (nao estao em somenteDesteAparelho) e o blob simplesmente nao os traz.
  "streamAutoPlaySource", "-fonteAddonsPermitidos", "-fontePluginsPermitidos",
  "fonteOutrosLocal", "fonteRegexLocal", "-fonteRegexPadrao", "-fonteRegexModelo",
  "espacoFileirasLocal", "espacoTitulosLocal",
  "proporcaoPadraoLocal",
  "cwRetidoTambemLocal",
  "psContinuarLocal",
#ifdef NV_TPK
  "dtsTpkLocal",   // Desligado / 5.1 / Estereo: outro significado que o dtsSaidaLocal da LG
#else
  "dtsLgLocal",   // Original / Estereo / 5.1; o dtsSaidaLocal de antes migra na leitura
#endif
  "dvMkvLocal",
  "histContaLocal",
  "socialLocal",
  "-fonteOrdem", "fonteOrdemUsoLocal",
  "fonteTocarConferindoLocal",
  "fonteAquecerLocal",
  "fonteConferirVariasLocal",
  "fontePrepararLocal",
  "cwProximoLocal",
  "buscaNuvioLocal", "buscaOrigemLocal",
  "ajustesLayoutLocal",
  "p2pLimiteLocal",
  "p2pDestinoLocal",
  "p2pPrazoMetaLocal",
  "folhaFonteLocal",
  "fonteCargaBrilhoLocal",
  "detFonteAntecipLocal",
  "directCacheUsbLocal",
  "fonteOrdemLocal",
  "legendaSyncAutoLocal",
  "legendaMostrarLocal",
  "-avisoLegal",
  "hdrUiLocal",
  "telaAberturaLocal",
  "cwMinimoLocal",
  "bufferPlayerLocal",
  "pularAberturaLocal",
  "pularResumoLocal",
  "proximoAutoLocal",
  "pularCreditosLocal",
  "proximoContagemLocal",
  "interfaceModoLocal",
  "micBuscaLocal",
  "menuTopoLocal",
  "conquistasLocal", "conquistasAvisoLocal", "conquistasDicasLocal",
  "abasEstiloLocal",
  "tecladoAndroidLocal",
  "legendaContornoCorLocal",
  "-falhaProvedores", "-falhaProvedorOrdem",
  "-falhaRDLinks", "-falhaTBLinks", "-falhaPMLinks", "-falhaADLinks",
  "-falhaAddons", "-falhaAddonOrdem", "-falhaAddonLinks",
  "retomadaMornaLocal", "manterVideoPrazoLocal",
  "estatTamanhoLocal",
  "hideWatchedMoviesLocal",
  "estatLadoLocal",
  "-dicasControle",
  "heroGeneroLocal",
  "aberturaAddonLocal",
  "heroSinopseLocal", "heroNotasLocal", "heroAnoLocal", "heroDuracaoLocal",
  // O endereço mora em curadoria.txt (dados), por aparelho — como o do
  // servidor P2P. O "-" é porque nunca vai para a conta.
  "-curadoria",
  "aberturaFundoLocal",
  "heroSynopsisSizeLocal",
  "epTamanhoLocal",
  "fontePrecarregarLocal",

  "-provedoresEscopo",
  "muralTitulosLocal",
  "friendsRowStyleLocal",
  "fonteIdiomaAudioLocal",
  "audioSecundarioIdioma",
#ifdef NV_ANDROID
  "-baixarRegistro",
#endif

  "-filtrosFontes", "-filtroTamanhoMax", "-filtroGrupos",
  "-legenda1Tamanho", "-legenda1Fonte", "-legenda1Cor", "-legenda1Opacidade",
  "-legenda1Fundo", "-legenda1Posicao", "-legenda1Borda", "-legenda1Atraso",
  "-legenda1Negrito", "-legenda1CorBorda", "-legenda1Restaurar",
  "legenda2FonteLocal", "legenda2OpacidadeFinaLocal", "legenda2PosicaoLocal", "legenda2AtrasoLocal",
  "legenda2NegritoLocal", "legenda2CorBordaLocal", "-legenda2Restaurar",
  "colecaoExibicaoPadraoLocal",
  "playerExternoLocal",
  "trailerAudioLocal",
  "playerExternoAnimeLocal",
  "aberturaEstiloLocal",
  "menuCartazLocal",
  "rowTitleStyleLocal",
  "vidroQualidadeLocal",
  "fundoDinamicaLocal",
  "fundoDinamicaCorLocal",
  "escalaTextoLocal",
  "fonteGrupoLocal", "fonteGrupoSessoesLocal",
  "linkReusarLocal", "linkPrazoLocal",
  "detEspacoLocal",
  "focoEstiloLocal",   // chave nova: o antigo focoAcentoLocal (tingido) e ignorado
  "notaTituloOrdem",
  "artToneLocal",
  "palcoFundoLocal",
  "-urlLista", "-urlM3uAdd", "-urlXmltvAdd", "-urlRem",
  "notaEpisodio",
  "liveTvSugerirLocal",
  "audioOffsetMsLocal",
  "-xtreamConexoes",
  "ampliarUiLocal",
  "guiaFonteLocal", "-guiaRecarregar", "-m3uUrl", "-m3uEpg", "-m3uLimpar",
  "-iptvConta", "-iptvAddXtream", "-iptvAddM3u", "-iptvAddStalker",
  "-iptvNome", "-iptvAtiva", "-iptvRemover",
  "-iptvListaXtream", "-iptvListaM3u", "-iptvListaStalker",
  "-iptvAcoes", "-iptvExcluir", "-iptvSalvar", "-iptvCancelar",
  "guiaOrdemLocal", "-iptvOrdem", "epgMemoriaLocal", "-guiaCategorias",
  "libraryRowLocal",
  "ampliarAlgoLocal",
  "ampliarNitidezLocal",
  "hdrInterfaceLocal",
  "-limparCache",
  "tunneledPlaybackLocal",
  "dv7ConversionLocal",
  "hdr10pStripLocal",
  "logRedeLocal",
  "plrFormatoLocal",
  "-perfilInfantil",   // estado em perfilinfantil.c, nunca no ajustes.txt
  "-diarioNuvem",
  "pausaComentariosLocal",
  "pausaNotasLocal",
  "pausaElencoLocal",
  "plrFormatoPosLocal",
  "plrCodecLocal",
  "suavizarDegradesLocal",
  "afrLocal",
  "heroSizeLocal",
  "detalheTopoLocal",
  "detalheElencoVistoLocal",
  "guiaPreviaGrandeLocal",
  "audioOriginalLocal",
  "audioNormalizarLocal",
  "debridLigadoLocal", "addonsLigadosLocal", "legEstiloLigadoLocal",
  "heroFolderDetailsLocal",
  "guiaPreviaDestacarLocal", "guiaPreviaSomV2Local", "guiaDiasLocal",
  "fonteOcultarDvLocal", "fonteOcultarAudioLocal", "fonteOcultarVideoLocal",
  "androidTvHomeLocal",
  "-nuvioBackendUrl",
  "psTamanhoLocal",
  "liveTvGroupVariantsLocal",
  "menuEsportesLocal",
  "chaptersKindsLocal",   // was chaptersLocal (on/off); 0 there meant On (2.0.9)
  // "-": o VALOR mora em animeskip.txt (dados); credencial, fora do ajustes.txt.
  "-animeSkipId",
  // LOCAL (sem "-"): o web nao tem. O resto e acao; endereco, pino e token
  // moram em openseek.txt (dados), nunca no ajustes.txt nem na conta.
  "previaProvedorLocal",
  "-openseekServidor", "-openseekParear", "-openseekEstado",
  "-openseekCompart", "-openseekAjM30", "-openseekAjM5", "-openseekAjM1", "-openseekAjP1", "-openseekAjP5", "-openseekAjP30",
  "-openseekDesfazer", "-openseekRejeitar",
  "miniaturaResolutionLocal",
  "updateNotificationsLocal",
  "rememberLastProfileLocal",
  "showSkipIntroButtonLocal", "showSkipRecapButtonLocal", "showSkipCreditsButtonLocal",
  "diagnosticsQrLocal",
  "sourceBadgePositionLocal",
  "dv7PreserveMappingLocal",
  "dvAudioFixoLocal",
  "dvMp4BdTestLocal",
  "externalAudioLocal",
  "externalAudioUncachedLocal",
  "externalAudioSyncStepLocal",
  "externalAudioLargeWarningLocal",
  "externalAudioDownloadLocal",
  "externalAudioSeriesLocal",
  "externalAudioFollowLocal",
  "externalAudioShiftNoticeLocal",
  "externalAudioAutoMatchLocal",
  "nativeBufferConnectionsLocal", "conversionBufferConnectionsLocal", // fork keys
  "bufferDataLocal", "ramOverlayLocal", "ramGreenLocal", "bufferRamReduzLocal",
  "heroListaLocal",
  "showSkipCenaLocal",
  "personalizacaoDoPerfilPrincipalLocal",
  "legendaEvitarSdhLocal",
  "barrasPretasLocal",
  "assMotorNovoLocal",
  "farolAvisosLocal",
  "-farol",
  "-farolRecomendar",
  "-farolAprendeu",
  "-farolZerar",
  "-farolLlmSoEstaTv",
  "-amigosPerfis",
  "pausaAmbienteLocal",
  "legendaTemporariaLocal",
  "oQuePerdiLocal",
  // "-": o VALOR mora em gemini.txt (dados); credencial, fora do ajustes.txt.
  "-geminiChave",
  "-kitHome",   // nunca vai para a conta: o kit e deste perfil nesta TV
  "legendaAssPesoLocal",
  "abrirTocandoLocal",
  "loginHelpCodeLocal",
  "vaiTocarLocal",
  "timeshiftLocal",
  "pecaComoFalaLocal",
  "-pecaParear",
  "nightModeLocal",
  "marcarCenaLocal",
  "-",
  "casaUsarLocal",
  "casaAjudarLocal",
  "guiaNomesLimposLocal",
  "guiaTransparenteLocal",
  "telaInicialLocal",
  "perfilLiveTvLocal",
  "esportesSemSpoilerLocal",
  "esportesAutosintoniaLocal",
  "audioPassthroughLocal",
  "bitstreamTruehdLocal",
  "bitstreamDtshdLocal",
  "bitstreamEac3Local",
  "corPlayerVermelhaLocal",
  "corPlayerVerdeLocal",
  "corPlayerAmarelaLocal",
  "corPlayerAzulLocal",
  "corGuiaVermelhaLocal",
  "corGuiaVerdeLocal",
  "corGuiaAmarelaLocal",
  "corGuiaAzulLocal",
  "dvrSmbAtivoLocal",
  "dvrSmbHostLocal",
  "dvrSmbShareLocal",
  "dvrSmbUserLocal",
  "dvrSmbCredLocal",
  "dvrSmbTestarLocal",
  "-legenda1FundoOpacidade",
  "-legenda1Espaco",
  "senseSegurarIlhaLocal",
  "-senseByokProvedor",
  "-senseByokChave",
  "-senseByokApagar",
  "-srvGuiado",
  "dormiuLocal",
  "-kitHomeRemover",
  "androidStereoDownmixLocal",
  "detalheProgressoTrilhaLocal",
  "paginaEstilo2Local",
  "legendaQueimarLocal",
  "externalAudioHideCopiesLocal",
  "externalAudioSortAddonsLocal",   // new key in 2.0.9: the old one held an index of another list
  "legendaSyncAudioMovelLocal",
  "introEnvioLocal",
  "-introdbChave",
  "-aniskipContribId",
  "acabamentoCartaoLocal",
  "calibrarInterfaceLocal",
  "luzFundoLocal",
  "textoBrilhoLocal",
  "fundoAcentoLocal",
  "-celulares",
  "-armazenamento",
  "gravLugarLocal",
  "cacheAutoLocal",
  "copiaAjustesLocal",
  "-copiaTrazer",
  "-tailnet",
  "buscaCelularLocal",
  "relogioPesoLocal",
  "formaCartoesLocal",
  "-equipamentos",
  "plrBotoesLadoLocal", "plrInfoPosLocal",
  "liveTvTurboLocal",
  // "-": o contrato persistido e cwRetomarAutoLocal, lido/gravado no bloco
  // proprio abaixo; esta linha e so o espelho da UI.
  "-cwRetomarAuto",
  "tmdbPosterLocal",
  "traducaoFluxoLocal",
  "homeRtlLocal",
  "bibFundoLocal",
  "outroCorteLocal",
};
// QUATRO VETORES PARALELOS indexados pelo mesmo enum AJ_*: OPCOES, CHAVE,
// valor e as secoes. OPCOES ja e declarado [AJ_N], e `valor` aceita inicializacao
// parcial em silencio — CHAVE nao tem nenhuma protecao. Inserir uma opcao no
// meio do enum e esquecer UMA das listas desloca todas as seguintes: a chave de
// um ajuste passa a gravar o valor de outro, e o arquivo de quem ja usava o app
// volta trocado. Barato de conferir, caro de descobrir.
_Static_assert(sizeof CHAVE / sizeof *CHAVE == AJ_N,
               "CHAVE fora de sincronia com o enum AJ_*");


// O compilador CONFERE que ha uma chave por opcao. Sem isto, acrescentar uma
// opcao no enum e esquecer a chave deixa as ultimas entradas em NULL e
// DESALINHA todas as chaves depois do ponto de insercao — e o defeito nao
// aparece na hora: so quando o ajustes.txt passa a existir, o strcmp(NULL,...)
// derruba o app no arranque seguinte. Foi exatamente o que aconteceu, e o
// unico sintoma na TV foi o app abrir e fechar.
typedef char conferi_uma_chave_por_opcao[
  (sizeof CHAVE / sizeof *CHAVE == AJ_N) ? 1 : -1];

// A TELA, EM ORDEM DE LEITURA — separada do enum de proposito.
//
// Ate a 1.4.4 a tela era o proprio enum fatiado em faixas contiguas (SECOES):
// uma opcao so podia aparecer onde tinha sido declarada. Foi isso que deixou
// "Interface e conta" com 24 linhas misturando idioma, portal IPTV, Trakt,
// versao e memoria de imagens — mover uma linha de categoria exigia mexer no
// enum, e o enum e o INDICE do vetor posicional de padroes (`valor[]`) e de
// CHAVE[]. Relato do dono (25/09/2026): "a interface de settings ta confusa —
// pega como ta no web oficial e transpoe".
//
// Agora o enum continua como estava (nenhuma chave, nenhum padrao, nenhum
// indice gravado muda) e esta tabela diz so ONDE cada opcao aparece. A
// arquitetura e a do app web (SECTION_META de settingsScreen.js, na mesma
// ordem, sem as secoes que este app nao tem): Conta, Aparencia, Layout,
// Conteudo, Integracoes, Reproducao, Trakt e Simkl, Avancado, Sobre. Dentro de
// Layout e Integracoes os blocos sao GRUPOS RECOLHIVEIS, como os
// `settings-group` do web (createDefaultExpandedState: todos fechados) — a
// secao Layout tem 51 linhas, e mostrada inteira ela volta a ser "muita lista".
//
// Quatro tipos de item:
//   SEC  cabecalho de categoria: nome na coluna da esquerda, titulo + subtitulo
//        no topo da lista (o `settings-content-header` do web);
//   GRP  grupo recolhivel: linha com foco, titulo + descricao, OK abre/fecha;
//   ROT  rotulo fixo de bloco, sem foco — para categorias curtas, onde fechar
//        as linhas atras de um OK a mais so esconderia o que se usa;
//   OPC  uma opcao do enum.
// Toda opcao do enum aparece aqui UMA vez: conferirTela() grita no log no
// arranque e tests/ajustes_secoes.sh falha na suite.
// IT_MAIS (2.0.3): a linha "Mais opcoes · N" no fim da categoria. Tudo o que
// vem depois dela, na mesma categoria, e avancado (uxAvancada). OPCA() e a
// avancada dentro de um bloco basico de mesmo nome (sem repetir o bloco).
// IT_SUB (fluxo 08, rodada 2): submenu que so tem grupos dentro. Cada grupo, e
// cada submenu sem grupos, e um IT_ROT seguido das suas opcoes.
typedef enum { IT_SEC, IT_GRP, IT_ROT, IT_OPC, IT_MAIS, IT_SUB } ItemTipo;
typedef struct {
  ItemTipo    tipo;
  int         op;               // IT_OPC
  const char *titulo, *sub;     // SEC/GRP/ROT; `sub` e o subtitulo (SEC, GRP)
  const char *icone;            // SEC, GRP: basename em art/icones (aj_* do Lucide)
  int         avancada;         // OPCA
  const char *peca;             // ROT: o desenho do inspetor (spec/pecas.json)
  int         grupo;            // GRU: pertence ao IT_SUB anterior
} Item;
#define SEC(t, s, ic) { IT_SEC, -1, t, s, ic }
#define GRP(t, s, ic) { IT_GRP, -1, t, s, ic }
#define ROT(t)        { IT_ROT, -1, t, NULL, NULL }
// Rotulo com a nota a direita no lugar da contagem ("para quem faz o app").
#define ROTS(t, s)    { IT_ROT, -1, t, s, NULL }
#define OPC(o, ...)   { IT_OPC, o, NULL, NULL, NULL, __VA_ARGS__ }
#define OPCA(o)       { IT_OPC, o, NULL, NULL, NULL, 1 }
#define SUB(t, s, ic, p) { sizeof(p) > 1 ? IT_ROT : IT_SUB, -1, t, s, ic, 0, p }
#define GRU(t, s, ic, p) { IT_ROT, -1, t, s, ic, 0, p, 1 }
#define MAIS()        { IT_MAIS, -1, "Mais opções", NULL, "aj_sliders-horizontal" }

#include "ajustes_ux_tela.inc"

// Derivados de TELA uma vez, no arranque (montarTela). Sao so indices: nada
// aqui e estado de usuario.
static int nSecoes;
static int secIni[AJ_MAX_SECOES];      // indice em TELA do SEC de cada categoria
static int secDoItem[AJ_N_TELA];       // categoria de cada item
static int grupoDoItem[AJ_N_TELA];     // GRP que contem o item (-1 = nenhum)
static int telaMontada;
// Grupo aberto em cada categoria (indice em TELA, -1 = todos fechados). UM por
// categoria, em sanfona: o web deixa abrir varios, mas no sofa dois grupos
// abertos ja sao uma lista de trinta linhas — o problema que os grupos existem
// para resolver. Dura a sessao do app, para voltar a uma categoria e achar o
// bloco onde estava.
static int grupoAberto[AJ_MAX_SECOES];
// "Mais opcoes" aberto em cada categoria (OK na linha IT_MAIS, ou um atalho que
// leva a uma avancada). Dura a sessao; nao vai para o disco.
static int maisAberto[AJ_MAX_SECOES];
static int maisItem[AJ_MAX_SECOES];   // indice em TELA do IT_MAIS da categoria (-1 = nao tem)
#define AJ_TRI_POLISH 1
static int triSubmenu = -1;         // o menu final aberto (IT_ROT); so apresentacao
static int triPai = -1;             // o submenu de grupos aberto (IT_SUB); so no Palco
static int paiDoItem[AJ_N_TELA];    // IT_SUB que contem o item (-1 = nenhum)
static int triBladeLayout(void);   // ajustes_tri_desenho.inc
static int r2Ativo(void);          // idem: a TV deitada em colunas (nao na "Lista")
static int triRodapeAviso(void);   // ajustes_tri_desenho.inc: o aviso do Palco esta no rodape
static int triTopico(int i) {
  if (i < 0 || i >= AJ_N_TELA) return 0;
  if (TELA[i].tipo == IT_SUB) return r2Ativo();
  if (TELA[i].tipo != IT_ROT) return 0;
  int end = i + 1;
  while (end < AJ_N_TELA && TELA[end].tipo == IT_OPC) end++;
  // Palco (mockup claude-c): todo bloco vira uma linha que abre um blade, com
  // o icone e a contagem; fora dele so os blocos grandes (8+) viram topico.
  return end - i - 1 >= (triBladeLayout() ? 1 : 8);
}
static int triDono(int i) {
  if (i < 0 || i >= AJ_N_TELA || TELA[i].tipo != IT_OPC) return -1;
  while (--i >= 0 && TELA[i].tipo == IT_OPC) {}
  return triTopico(i) ? i : -1;
}
static int triMostrar(int i) {
  // "Mais opcoes" fecha qualquer menu: visivel() diz se ha o que mostrar nele.
  if (TELA[i].tipo == IT_MAIS) return 1;
  if (triSubmenu >= 0)
    return i > triSubmenu && TELA[i].tipo == IT_OPC && triDono(i) == triSubmenu;
  if (!r2Ativo()) return TELA[i].tipo != IT_SUB && (TELA[i].tipo != IT_OPC || triDono(i) < 0);
  if (triPai >= 0) return TELA[i].tipo == IT_ROT && paiDoItem[i] == triPai;
  return TELA[i].tipo == IT_SUB || (TELA[i].tipo == IT_ROT && paiDoItem[i] < 0);
}
// O nome do menu fora do Palco, onde o grupo aparece solto: "Legenda principal · Letra".
static const char *triMenuNome(int i, char *b, size_t n) {
  if (r2Ativo() || paiDoItem[i] < 0) return i18n(TELA[i].titulo);
  snprintf(b, n, "%s · %s", i18n(TELA[paiDoItem[i]].titulo), i18n(TELA[i].titulo));
  return b;
}

static void montarTela(void) {
  int i, s = -1, g = -1, depois = 0, pai = -1;
  if (telaMontada) return;
  memset(uxAvancadaTab, 0, sizeof uxAvancadaTab);
  for (i = 0; i < AJ_MAX_SECOES; i++) maisItem[i] = -1;
  for (i = 0; i < AJ_N_TELA; i++) {
    const Item *it = &TELA[i];
    if (it->tipo == IT_SEC) {
      if (s + 1 < AJ_MAX_SECOES) secIni[++s] = i;
      g = pai = -1; depois = 0;
    } else if (it->tipo == IT_GRP) g = i;
    else if (it->tipo == IT_ROT) {   // rotulo fecha o grupo anterior
      g = -1;
      if (it->peca && !it->grupo) pai = -1;
    } else if (it->tipo == IT_SUB) { g = -1; pai = i; }
    else if (it->tipo == IT_MAIS) { depois = 1; if (s >= 0) maisItem[s] = i; }
    else if (it->tipo == IT_OPC && (depois || it->avancada) && it->op >= 0 && it->op < AJ_N) uxAvancadaTab[it->op] = 1;
    secDoItem[i] = s < 0 ? 0 : s;
    grupoDoItem[i] = it->tipo == IT_OPC ? g : -1;
    paiDoItem[i] = it->tipo == IT_ROT || it->tipo == IT_OPC ? pai : -1;
  }
  nSecoes = s + 1;
  for (i = 0; i < AJ_MAX_SECOES; i++) grupoAberto[i] = -1;
  telaMontada = 1;
}
static int secFim(int s) { return s + 1 < nSecoes ? secIni[s + 1] : AJ_N_TELA; }

// Valor de cada opcao. Para OP_ESCOLHA e o indice; para OP_NUMERO e o proprio
// numero. Os padroes sao os DEFAULTS de layoutPreferences.js, com UMA excecao
// anotada linha a linha: as quatro que o perfil do dono diverge de fabrica
// nascem como ele as deixou, porque e o que ele ve hoje. Todas sao trocaveis
// aqui, que era o ponto.
// Definidas mais abaixo, junto do desenho das linhas; declaradas aqui porque a
// leitura do arquivo e o tratamento de tecla vem antes no arquivo.
static int  nValores(int op);
// Definida junto da leitura do arquivo, bem abaixo; declarada aqui porque o
// setter de "onde o + salva" grava na hora e vem antes dela.
static int inativa(int op);
static void pstAplicar(void);
static void pstCarregar(void);
static void pstSalvar(void);
static void posterProvMigrar(void);
static int pstProvArq = -1;
static void pstDefinir(int op, const char *texto);
static void pstAtivar(int op);
static void pstTesteRecolher(void);
static const char *pstTexto(int op);
static char dvrSmbTesteMsg[160];
static int dvrSmbTesteOk;   // o ultimo teste passou
static int ajDvrSmbInfo(char *host, size_t nhost, char *share, size_t nshare,
                        char *user, size_t nuser, int *temPass) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  int (*fn)(char *, size_t, char *, size_t, char *, size_t, int *) = dvr_smb_info;
  return fn ? fn(host, nhost, share, nshare, user, nuser, temPass) : 0;
#else
  return dvr_smb_info(host, nhost, share, nshare, user, nuser, temPass);
#endif
}
static int ajDvrSmbDefinirCampo(int campo, const char *val) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  int (*fn)(int, const char *) = dvr_smb_definir_campo;
  return fn ? fn(campo, val) : 0;
#else
  return dvr_smb_definir_campo(campo, val);
#endif
}
static int ajDvrSmbTestar(char *msg, size_t n) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  int (*fn)(char *, size_t) = dvr_smb_testar;
  return fn ? fn(msg, n) : 0;
#else
  return dvr_smb_testar(msg, n);
#endif
}
static int dvrSmbSuportado(void);
static void uxNotificar(const char *s);
static int clAberta(void);                 // ajustes_r2_celular.inc
static void clConectar(void), clFechar(void), clEvento(SDL_Keycode k);
static const char *clResumo(void);
static int eqModalAberta(void);            // ajustes_r2_equip.inc
static void eqModalFechar(void), eqModalEvento(SDL_Keycode k), eqModalDesenhar(void), eqAtualizar(float dt), eqGarantir(int forcarSonda);
static const char *eqResumo(void);
static void lgTrazer(void);
static const char *lgCopiaData(void);
static const char *lgResumo(void);         // ajustes_r2_lugares.inc
static const char *dvrSmbTexto(int op) {
  static char buf[160];
  char host[160] = "", share[128] = "", user[96] = "";
  int temPass = 0;
  if (!dvrSmbSuportado())
    return i18n(op == AJ_DVR_SMB_TESTAR ? "Indisponível" : "Não configurado");
  ajDvrSmbInfo(host, sizeof host, share, sizeof share, user, sizeof user, &temPass);
  if (op == AJ_DVR_SMB_HOST) {
    snprintf(buf, sizeof buf, "%s", host[0] ? host : i18n("Não configurado"));
    return buf;
  }
  if (op == AJ_DVR_SMB_SHARE) {
    snprintf(buf, sizeof buf, "%s", share[0] ? share : i18n("Não configurado"));
    return buf;
  }
  if (op == AJ_DVR_SMB_USER) {
    snprintf(buf, sizeof buf, "%s", user[0] ? user : i18n("Convidado"));
    return buf;
  }
  if (op == AJ_DVR_SMB_PASS)
    return temPass ? "••••" : i18n("Não configurado");
  return dvrSmbTesteMsg[0] ? dvrSmbTesteMsg : i18n("Testar");
}
static atomic_int dvrTesteFio;   // 1 testando, 2 terminou e falta avisar
static char dvrTesteRes[160];
static int dvrTesteDeu;
static void *dvrTesteRodar(void *u) {
  (void)u;
  dvrTesteRes[0] = 0;
  dvrTesteDeu = ajDvrSmbTestar(dvrTesteRes, sizeof dvrTesteRes) > 0;
  atomic_store(&dvrTesteFio, 2);
  return NULL;
}
static void dvrTesteRecolher(void) {
  if (atomic_load(&dvrTesteFio) != 2) return;
  dvrSmbTesteOk = dvrTesteDeu;
  snprintf(dvrSmbTesteMsg, sizeof dvrSmbTesteMsg, "%s", dvrTesteRes[0] ? dvrTesteRes : i18n("Falha ao testar conexão SMB"));
  atomic_store(&dvrTesteFio, 0);
  uxNotificar(dvrSmbTesteMsg);
}
static void dvrSmbAtivar(int op) {
  static const char *DVR_ALFA_SMB =
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-/_ ";
  char host[160] = "", share[128] = "", user[96] = "";
  int temPass = 0;
  if (inativa(op)) return;
  ajDvrSmbInfo(host, sizeof host, share, sizeof share, user, sizeof user, &temPass);
  if (op == AJ_DVR_SMB_HOST) {
    stCampo = op;
    teclado_contexto("Gravações na rede");
    teclado_abrir_com("Servidor na rede", "Ex.: https://192.168.1.10:5006", 120,
                      DVR_ALFA_SMB, host[0] ? host : NULL);
  } else if (op == AJ_DVR_SMB_SHARE) {
    stCampo = op;
    teclado_contexto("Gravações na rede");
    teclado_abrir_com("Pasta na rede", "Ex.: Gravacoes/Nuvio", 120,
                      DVR_ALFA_SMB, share[0] ? share : NULL);
  } else if (op == AJ_DVR_SMB_USER) {
    stCampo = op;
    teclado_contexto("Gravações na rede");
    teclado_abrir_com("Usuário na rede", "Vazio usa acesso convidado.", 95,
                      JF_ALFA_SENHA, user[0] ? user : NULL);
  } else if (op == AJ_DVR_SMB_PASS) {
    stCampo = op;
    teclado_contexto("Gravações na rede");
    teclado_abrir_com("Senha na rede", "Vazio remove a senha salva.", 120,
                      JF_ALFA_SENHA, NULL);
    teclado_tipo(TECLADO_TIPO_SENHA);
    teclado_mascarar(1);
  } else if (op == AJ_DVR_SMB_TESTAR) {
    pthread_t t;   // o teste grava e le pela rede: nunca no fio que desenha
    if (atomic_load(&dvrTesteFio)) return;
    snprintf(dvrSmbTesteMsg, sizeof dvrSmbTesteMsg, "%s", i18n("Testando…"));
    atomic_store(&dvrTesteFio, 1);
    if (pthread_create(&t, NULL, dvrTesteRodar, NULL)) atomic_store(&dvrTesteFio, 0); else pthread_detach(t);
  }
}
static void uxNotificar(const char *s);
static int gravar(void);
static int dePerfil(int i);
static int perfilGravarVetor(int perfil, const int *v);
static int perfilLerVetor(int perfil, int *v, char *tem);
static void perfilMigrarContorno21(int perfil);
static int limita(int op, int v);
// 2.1: sessao de edicao dos ajustes de OUTRO perfil (ver ajustes_edicao_iniciar).
static int edPerfil;
static int edSalvo[AJ_N];   // os valores do perfil ativo enquanto valor[] e do outro
static uint64_t ajSenseGen = 1;
#ifdef AJUSTES_TESTE
static int ajSenseFalhaEtapa = 0;
void ajustes_teste_sense_falha_etapa(int etapa);
void ajustes_teste_sense_seguro(int ligado);
void ajustes_teste_sense_edperfil(int ativo);
#endif
// Heranca do principal em valor[]: o arquivo do perfil continua com os valores
// proprios em herdadoBase; so uma troca explicita daquela chave retira a mascara.
static int herdPerfil = -1;
static char herdado[AJ_N];
static int herdadoBase[AJ_N];
// Durante a edicao, mudar ajuste nao e mudanca do perfil ativo: nada vai para a
// pendencia dele (gravar() marca a do perfil editado).
static void protegerLocais(void) { if (!edPerfil) sync_proteger_ajustes_locais(); }
// ajustes_ux_perfil.inc: a folha do perfil, o administrador e o bloqueio.
static void pfAbrir(void);
static void pfEntrada(void);
static void pfSaida(void);
static void pfVigiar(void);
static int  pfTravado(void);
static int  pfBloqueado(void);
static void pfPinCancelado(void);
static int  pfDigitado(const char *pin);
static int  pfTela;
static void pfDesenhar(void);
static int lkAtiva(void);   // ajustes_r2_pin.inc: a pagina dos Ajustes travados
static void lkEvento(SDL_Keycode k), lkDesenhar(void);
#ifdef AJUSTES_TESTE
void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo);
static void pfAbrirPin(const char *titulo, const char *dica);
#endif
static void pfFaixaEdicao(void);
static void pfRotuloChip(char *dst, size_t n);
static int pfMudarInfantil(int ligado);
static void reaplicarEfeitosPerfil(void);
static void aplicarIdioma(int op);
static int somenteDesteAparelho(int op);
// Segundos restantes antes de refazer a busca de legendas. Declarada aqui, e
// nao junto de aplicarIdioma, porque ajustes_atualizar a le e vem ANTES dela no
// arquivo. Ver o comentario em aplicarIdioma.
static float legendaEspera;

// SEM TAMANHO DECLARADO, de proposito, e conferido logo depois da lista: com
// `valor[AJ_N]` a inicializacao parcial passava em silencio e as ultimas
// opcoes ficavam no zero. Foi o que aconteceu com as sete linhas do Stalker e
// do Xtream (#149, ver a nota delas abaixo).
// Legacy salvosDestino controlled writes only; retain account precedence until
// the user explicitly chooses a Library source. Persist separately from value.
static int bibliotecaFonteEscolhida;
static int valor[] = {
#include "ajustes_ux_padrao.inc"
  0,
  0, /* Hide duplicates: On */
  1, /* Sort like the addons: Off */
  1, /* Sincronia por audio em rede movel: Off */
  1, /* introEnvioLocal: Desligado — envio de marcadores e opt-in (#494) */
  0, /* chave do TheIntroDB: acao (introdb.txt) */
  0, /* ID de contribuinte do AniSkip: acao (aniskip-contrib.txt) */
  0, /* acabamentoCartaoLocal: Padrao (24/12/2026) */
  0, /* calibrarInterfaceLocal: acao */
  2, /* luzFundoLocal: Normal (25/12/2026) */
  1, /* textoBrilhoLocal: Normal (25/12/2026) */
  1, /* fundoAcentoLocal: Desligado */
  0, /* celulares: acao */
  0, /* armazenamento: acao */
  0, /* gravLugarLocal: Pendrive, se houver */
  0, /* cacheAutoLocal: Ligado */
  1, /* copiaAjustesLocal: Nao copiar */
  0, /* trazer a copia: acao */
  0, /* tailscale: acao */
  0, /* buscaCelularLocal: Perguntar */
  0, /* relogioPesoLocal: Normal */
  0, /* formaCartoesLocal: Automatica (26/12/2026) */
  0, /* equipamentos: acao */
  0, 0, /* player: botoes a direita, informacoes ao lado */
  0, /* liveTvTurboLocal: Ligado; o app testa o limite do provedor antes (liveturbo.h) */
  1, /* cwRetomarAuto: Desligado/perguntar; espelho reescrito pela preferencia real */
  1, /* tmdbPosterLocal: Desligado */
  0, /* traducaoFluxoLocal: A partir da posição atual (#1538) */
  1, /* homeRtlLocal: Desligado */
  0, /* bibFundoLocal: Preto (de fabrica) */
  0, /* outroCorteLocal: Perguntar */
};
// S-19/S-21 (fluxo08 D0oiIl): o ajuste que o pacote "Avaliar TV" do Sense
// mudou leva a marca do Sense na linha e a frase de origem na ajuda, enquanto
// o valor for o aplicado. Mudado a mao depois, a ajuda diz que o Desfazer
// tudo nao o reverte (a transacao ja recusa por conflito). Vale na sessao.
static struct { int ativo, antes, depois; time_t quando; } ajSenseMarca[AJ_N];
static int ajSensePediu[AJ_N];   // valor + 1 posto por uma frase (ajustes_sense_motor.inc); fora do historico de "Avaliar TV"
static int ajSenseMarcaValor(int op) {
  return op >= 0 && op < AJ_N && ajSenseMarca[op].ativo ? (valor[op] == ajSenseMarca[op].depois ? 1 : 2) : 0;
}

static const int valorPadrao[] = {
#include "ajustes_ux_padrao.inc"
  0,
  0, /* Hide duplicates: On */
  1, /* Sort like the addons: Off */
  1, /* Sincronia por audio em rede movel: Off */
  1, /* introEnvioLocal: Desligado — envio de marcadores e opt-in (#494) */
  0, /* chave do TheIntroDB: acao (introdb.txt) */
  0, /* ID de contribuinte do AniSkip: acao (aniskip-contrib.txt) */
  0, /* acabamentoCartaoLocal: Padrao (24/12/2026) */
  0, /* calibrarInterfaceLocal: acao */
  2, /* luzFundoLocal: Normal (25/12/2026) */
  1, /* textoBrilhoLocal: Normal (25/12/2026) */
  1, /* fundoAcentoLocal: Desligado */
  0, /* celulares: acao */
  0, /* armazenamento: acao */
  0, /* gravLugarLocal: Pendrive, se houver */
  0, /* cacheAutoLocal: Ligado */
  1, /* copiaAjustesLocal: Nao copiar */
  0, /* trazer a copia: acao */
  0, /* tailscale: acao */
  0, /* buscaCelularLocal: Perguntar */
  0, /* relogioPesoLocal: Normal */
  0, /* formaCartoesLocal: Automatica (26/12/2026) */
  0, /* equipamentos: acao */
  0, 0, /* player: botoes a direita, informacoes ao lado */
  0, /* liveTvTurboLocal: Ligado; o app testa o limite do provedor antes (liveturbo.h) */
  1, /* cwRetomarAuto: Desligado/perguntar; espelho reescrito pela preferencia real */
  1, /* tmdbPosterLocal: Desligado */
  0, /* traducaoFluxoLocal: A partir da posição atual (#1538) */
  1, /* homeRtlLocal: Desligado */
  0, /* bibFundoLocal: Preto (de fabrica) */
  0, /* outroCorteLocal: Perguntar */
};
_Static_assert(sizeof valor / sizeof *valor == AJ_N,
               "valor[] fora de sincronia com o enum AJ_*");
_Static_assert(sizeof valorPadrao / sizeof *valorPadrao == AJ_N,
               "valorPadrao[] fora de sincronia com o enum AJ_*");
static int performanceAutoVersao, vidroOpacVersao, tamanhoUiVersao;
static const int performanceAuto[] = {
  AJ_AMPLIACAO_ALGO, AJ_AMPLIAR_UI, AJ_RESOLUCAO, AJ_GPU_EFEITOS,
  AJ_ANIM, AJ_VIDRO, AJ_VIDRO_FOSCO, AJ_VIDRO_QUALIDADE
};
static void performanceAutoMigrar(void) {
  if (vidroOpacVersao < 1) {
    valor[AJ_VIDRO_OPAC] = 0;
    vidroOpacVersao = 1;
    gravar();
  }
  if (performanceAutoVersao >= 1) return;
  for (unsigned i = 0; i < sizeof performanceAuto / sizeof *performanceAuto; i++)
    valor[performanceAuto[i]] = valorPadrao[performanceAuto[i]];
  performanceAutoVersao = 1;
  gravar(); // Values and migration version share the atomic settings write.
}
// Account metadata/credentials live in the native registry, never the sync blob.
static void ajIptvEspelhar(void) {
  IptvConta c;
  int existe=iptv_conta_selecionada(&c);
  valor[AJ_IPTV_CONTA]=iptv_conta_indice();
  valor[AJ_IPTV_ATIVA]=(iptvForm.tipo && iptvForm.nova && !afCt.passo ? iptvForm.ativa : existe && c.ativa) ? 0 : 1;
  if(existe) {
    if(c.tipo==IPTV_XTREAM)xtream_fonte_selecionar(c.id);
    else if(c.tipo==IPTV_M3U)m3u_fonte_selecionar(c.id);
    else stalker_fonte_selecionar(c.id);
  }
}
static const char *ajIptvNome(int indice) {
  static IptvConta cs[IPTV_MAX_CONTAS];
  int n=iptv_contas(cs,IPTV_MAX_CONTAS);
  return indice>=0 && indice<n ? cs[indice].nome : i18n("Nenhuma");
}
static int ajIptvAdicionar(int op) {
  return op>=AJ_IPTV_ADD_XTREAM && op<=AJ_IPTV_ADD_STALKER;
}
static int ajIptvGerenciador(int op) { return op>=AJ_IPTV_LISTA_XTREAM && op<=AJ_IPTV_LISTA_STALKER; }
static int ajIptvTipo(int op) { return op-(ajIptvGerenciador(op)?AJ_IPTV_LISTA_XTREAM:AJ_IPTV_ADD_XTREAM)+IPTV_XTREAM; }
static int ajIptvDoTipo(int tipo,int pos) {
  IptvConta cs[IPTV_MAX_CONTAS];int n=iptv_contas(cs,IPTV_MAX_CONTAS);
  for(int i=0;i<n;i++)if(cs[i].tipo==tipo && pos--==0)return i;
  return -1;
}
static int ajIptvQuantos(int tipo) {
  IptvConta cs[IPTV_MAX_CONTAS];int n=iptv_contas(cs,IPTV_MAX_CONTAS),quantos=0;
  for(int i=0;i<n;i++)quantos+=cs[i].tipo==tipo;
  return quantos;
}
static int ajIptvAtualTipo(int tipo) {
  IptvConta cs[IPTV_MAX_CONTAS];int n=iptv_contas(cs,IPTV_MAX_CONTAS),atual=iptv_conta_indice(),pos=0;
  for(int i=0;i<n;i++)if(cs[i].tipo==tipo) { if(i==atual)return pos;pos++; }
  return 0;
}
static int ajIptvPrimeiroCampo(int tipo) {
  return tipo==IPTV_XTREAM?AJ_XTREAM_SERVIDOR:tipo==IPTV_M3U?AJ_M3U_URL:AJ_STALKER_PORTAL;
}
static const char *ajIptvAdicionarNome(int tipo) {
  return tipo==IPTV_XTREAM?"Adicionar conta Xtream":tipo==IPTV_M3U?"Adicionar lista M3U":"Adicionar portal Stalker";
}
static void ajIptvNovaAbrir(int op);
static int ajIptvAlvoAtual(void);
static int ajIptvLinhaPropria(void);
static void ajIptvSalvar(void);
static void ajIptvVoltar(void);
static void ajIptvLimparForm(void) { memset(&iptvForm,0,sizeof iptvForm);memset(&afCt,0,sizeof afCt); }
// O formulario que ocupa a PAGINA (o da folha da TV nao ocupa).
static int ajIptvFormPagina(void) { return afCt.passo?0:iptvForm.tipo; }
static int ajIptvMenu(int op) { return ajIptvGerenciador(op) || op==AJ_IPTV_ACOES || op==AJ_IPTV_EXCLUIR; }
static int ajIptvCampoTipo(int op) {
  if(op==AJ_XTREAM_SERVIDOR || op==AJ_XTREAM_USUARIO || op==AJ_XTREAM_SENHA || op==AJ_XTREAM_CONTA)return IPTV_XTREAM;
  if(op==AJ_M3U_URL || op==AJ_M3U_EPG)return IPTV_M3U;
  if(op==AJ_STALKER_PORTAL || op==AJ_STALKER_MAC)return IPTV_STALKER;
  return 0;
}
static char *ajIptvRascunho(int op,size_t *n) {
  if(!iptvForm.tipo || !iptvForm.nova)return NULL;
#define IPTVCAMPO(o,c) if(op==o) { *n=sizeof iptvForm.c;return iptvForm.c; }
  IPTVCAMPO(AJ_IPTV_NOME,nome)
  IPTVCAMPO(AJ_XTREAM_SERVIDOR,servidor)
  IPTVCAMPO(AJ_XTREAM_USUARIO,usuario)
  IPTVCAMPO(AJ_XTREAM_SENHA,senha)
  IPTVCAMPO(AJ_STALKER_PORTAL,servidor)
  IPTVCAMPO(AJ_STALKER_MAC,mac)
  IPTVCAMPO(AJ_M3U_URL,url)
  IPTVCAMPO(AJ_M3U_EPG,epg)
#undef IPTVCAMPO
  return NULL;
}
static int ajIptvLinhaVisivel(int op) {
  if(ajIptvGerenciador(op))return !ajIptvFormPagina();
  // A TV deitada mostra a pagina inteira das pranchas: a conta escolhida, o
  // nome, o liga e desliga, os "Adicionar" e a remocao, alem dos gerenciadores.
  if(triBladeLayout() && !ajIptvFormPagina()) {
    if(op==AJ_IPTV_ACOES && !iptvAlvo.nome[0])return 0;   // sem conta escolhida a linha nao tem nome
    if(op==AJ_IPTV_CONTA || op==AJ_IPTV_NOME || op==AJ_IPTV_ATIVA || op==AJ_IPTV_REMOVER || op==AJ_IPTV_ACOES)return iptv_contas(NULL,0)>0;
    if(ajIptvAdicionar(op))return 1;
  }
  if(op==AJ_IPTV_ACOES || op==AJ_IPTV_EXCLUIR || ajIptvAdicionar(op) || op==AJ_IPTV_CONTA || op==AJ_IPTV_REMOVER)return 0;
  if(op==AJ_IPTV_SALVAR)return ajIptvFormPagina() && iptvForm.nova;
  if(op==AJ_IPTV_CANCELAR || op==AJ_IPTV_NOME || op==AJ_IPTV_ATIVA)return ajIptvFormPagina()!=0;
  int tipo=ajIptvCampoTipo(op);
  if(tipo)return ajIptvFormPagina()==tipo && (!iptvForm.nova || op!=AJ_XTREAM_CONTA);
  /* A dock do Guia v5 fixa a prévia em tela cheia; a preferência antiga fica
   * só como valor append-only de migração e não aparece mais como atalho. */
  if(op==AJ_GUIA_PREVIA_GRANDE)return 0;
  if(op==AJ_LIVETV_AGRUPAR || op==AJ_GUIA_CATEGORIAS || op==AJ_EPG_MEMORIA || op==AJ_GUIA_ORDEM || op==AJ_IPTV_ORDEM || op==AJ_GUIA_FONTE || op==AJ_GUIA_RECARREGAR || op==AJ_EPG_PAIS ||
     op==AJ_ABRIR_TOCANDO || op==AJ_GUIA_PREVIA_DESTACAR || op==AJ_GUIA_PREVIA_SOM || op==AJ_GUIA_DIAS ||
     op==AJ_GUIA_NOMES_LIMPOS || op==AJ_GUIA_TRANSPARENTE || op==AJ_TELA_INICIAL ||
     op==AJ_ESPORTES_SEM_SPOILER || op==AJ_ESPORTES_AUTOSINTONIA ||
     (op>=AJ_DVR_SMB_ATIVO && op<=AJ_DVR_SMB_TESTAR) ||
     op==AJ_COR_GUIA_VERMELHA || op==AJ_COR_GUIA_VERDE || op==AJ_COR_GUIA_AMARELA || op==AJ_COR_GUIA_AZUL ||
     op==AJ_LIVETV_DIAG || op==AJ_LIVETV_RES || op==AJ_LIVETV_ESPERA ||
     op==AJ_LIVETV_FORMATO || op==AJ_LIVETV_MODO || op==AJ_LIVETV_PROXY || op==AJ_TIMESHIFT_LOCAL || op==AJ_LIVETV_TURBO)
    return !ajIptvFormPagina();
  return 1;
}
static void previaAplicar(void);
static void ajEpgMemoriaAplicar(void) {
  long ram = 0;
  tex_orcamento_info(NULL, &ram, NULL, NULL);
  if (ram <= 0) ram = SDL_GetSystemRAM();
  epg_memoria_definir(valor[AJ_EPG_MEMORIA], ram);
  // "No aparelho" depends on this same rule (previaLocalCapaz): Baixa desliga
  // o provedor local na hora — nao espera o heartbeat do worker expirar.
  previaAplicar();
}
static char faAddonEditar[FONTEFALHA_CHAVE];
static char faAddonTitulo[FR_NOME_MAX + 48];
static int faRetornarFolha;
static int ajFalhaBackend(int op) {
  return op == AJ_FALHA_PROVEDORES || op == AJ_FALHA_ADDONS ||
         (op >= AJ_FALHA_RD_LIMITE && op <= AJ_FALHA_AD_LIMITE) || op == AJ_FALHA_ADDON_LIMITE ||
         op == AJ_FILTRO_TAM_MAX;
}
static int ajFalhaValor(int op) {
  if (op == AJ_FILTRO_TAM_MAX) { FonteFiltroConfig cfg; fontefalha_filtro(&cfg); return (int)cfg.maxGB; }
  if (op == AJ_FALHA_PROVEDORES) return fontefalha_provedores() ? 0 : 1;
  if (op == AJ_FALHA_ADDONS) return fontefalha_addons() ? 0 : 1;
  if (op >= AJ_FALHA_RD_LIMITE && op <= AJ_FALHA_AD_LIMITE)
    return fontefalha_provedor_limite(op - AJ_FALHA_RD_LIMITE);
  return fontefalha_addon_limite(faAddonEditar);
}
static void ajFalhaEspelhar(void) {
  for (int op = AJ_FALHA_PROVEDORES; op < AJ_N; op++)
    if (ajFalhaBackend(op)) valor[op] = ajFalhaValor(op);
}
static int ajFalhaDefinir(int op, int novo) {
  int ok;
  if (op == AJ_FILTRO_TAM_MAX) {
    FonteFiltroConfig cfg; fontefalha_filtro(&cfg); cfg.maxGB = (unsigned)novo;
    ok = fontefalha_filtro_definir(&cfg);
  }
  else if (op == AJ_FALHA_PROVEDORES) ok = fontefalha_definir_provedores(novo == 0);
  else if (op == AJ_FALHA_ADDONS) ok = fontefalha_definir_addons(novo == 0);
  else if (op >= AJ_FALHA_RD_LIMITE && op <= AJ_FALHA_AD_LIMITE)
    ok = fontefalha_provedor_definir_limite(op - AJ_FALHA_RD_LIMITE, novo);
  else ok = faAddonEditar[0] && fontefalha_addon_definir_limite(faAddonEditar, novo);
  if (ok) { ajFalhaEspelhar(); sync_proteger_ajustes_locais(); }
  return ok;
}
// These rows are views of player.txt, not independent Settings values.
static int ajLegendaPrincipal(int op) {
  return (op >= AJ_LEG1_TAMANHO && op <= AJ_LEG1_COR_BORDA) ||
         op == AJ_LEG1_FUNDO_OPAC || op == AJ_LEG1_ESPACO;
}
static int ajLegendaSecundaria(int op) {
  return (op >= AJ_LEG2_POS && op <= AJ_LEG2_BORDA) || (op >= AJ_LEG2_FONTE && op <= AJ_LEG2_RESTAURAR);
}
#ifndef NV_ANDROID
static int ajFonteUrlOp;
static NvPerfilSessao ajFonteUrlSessao;
#endif
static int ajFonte(int op) { return op == AJ_LEG1_FONTE || op == AJ_LEG2_FONTE || op == AJ_FONTE_UI; }
static int ajFonteSlot(int op) { return op == AJ_FONTE_UI ? LEGFONTE_INTERFACE : op == AJ_LEG2_FONTE; }
static void ajFonteInterfaceAplicar(void) {
  txt_definir_fonte_interface(legfontes_selecionada(LEGFONTE_INTERFACE) >= 0
    ? TXT_FAMILIA_IMPORTADA_UI : (TxtFamilia)valor[AJ_FONTE_UI]);
}
static int ajFonteBase(int op) { return TXT_FAMILIA_N + (op == AJ_LEG2_FONTE); }
static int ajFonteAtual(int op) {
  int i = legfontes_selecionada(ajFonteSlot(op));
  return i >= 0 ? ajFonteBase(op) + i : op == AJ_LEG1_FONTE ? player_leg_estilo()->familia : valor[op];
}
static const char *ajFonteNome(int op, int v) {
  int base = ajFonteBase(op), n = legfontes_n();
  if (v >= 0 && v < base) return i18n(OPCOES[op].valores[v]);
  if (v >= base && v < base + n) return legfontes_nome(v - base);
  if (v == base + n) return i18n("Importar fonte TTF/OTF");
  v--;
  return v == base + n ? i18n("Excluir fonte importada") : "";
}
static int ajLegendaValor(int op) {
  player_leg_estilo_carregar();
  const VideoLegendaEstilo *e = player_leg_estilo();
  switch (op) {
    case AJ_LEG1_TAMANHO: return e->tamanho;
    case AJ_LEG1_FONTE: return ajFonteAtual(op);
    case AJ_LEG1_COR: return video_leg_cor_indice(e->cor, 0);
    case AJ_LEG1_OPACIDADE: return leg_opacidade_indice(e->opacidade);
    case AJ_LEG1_FUNDO: return e->fundo ? 1 : 0;
    case AJ_LEG1_FUNDO_OPAC: return video_leg_fundo_opacidade(e);
    case AJ_LEG1_POSICAO: return e->posicao;
    case AJ_LEG1_ESPACO: return video_leg_espaco(e);
    case AJ_LEG1_BORDA: return e->borda;
    case AJ_LEG1_ATRASO: return e->atrasoMs;
    case AJ_LEG1_NEGRITO: return !e->negrito;
    default: return e->corBorda < 0 ? 0 : video_leg_cor_indice(e->corBorda, 1);
  }
}
static void ajLegendaEspelhar(void) {
  for (int op = AJ_LEG1_TAMANHO; op <= AJ_LEG1_COR_BORDA; op++) valor[op] = ajLegendaValor(op);
  valor[AJ_LEG1_FUNDO_OPAC] = ajLegendaValor(AJ_LEG1_FUNDO_OPAC);
  valor[AJ_LEG1_ESPACO] = ajLegendaValor(AJ_LEG1_ESPACO);
}
static int ajLegendaDefinir(int op, int v) {
  player_leg_estilo_carregar();
  VideoLegendaEstilo e = *player_leg_estilo();
  int tocou = -1;
  switch (op) {
    case AJ_LEG1_TAMANHO: e.tamanho = v; break;
    case AJ_LEG1_FONTE: e.familia = v; break;
    // Cor livre: gravar de novo o indice vizinho (espelho, sincronia) nao a apaga.
    case AJ_LEG1_COR: if (video_leg_cor_indice(e.cor, 0) != v) { tocou = PLR_LEG_COR; e.cor = v; } break;
    case AJ_LEG1_OPACIDADE: e.opacidade = leg_opacidade_do_indice(v); break;
    case AJ_LEG1_FUNDO: e.fundo = v ? 1 : 0; tocou = PLR_LEG_FUNDO; break;
    case AJ_LEG1_FUNDO_OPAC: e.fundoOpacidade = v; tocou = PLR_LEG_FUNDO; break;
    case AJ_LEG1_POSICAO: e.posicao = v; break;
    case AJ_LEG1_ESPACO: e.espacamento = v; break;
    case AJ_LEG1_BORDA: e.borda = v; break;
    case AJ_LEG1_ATRASO: e.atrasoMs = v; break;
    case AJ_LEG1_NEGRITO: e.negrito = !v; break;
    case AJ_LEG1_COR_BORDA: if (e.corBorda < VIDEO_LEG_COR_LIVRE || video_leg_cor_indice(e.corBorda, 1) != v) e.corBorda = v; break;
    default: return 0;
  }
  int ok = player_leg_estilo_definir(&e, tocou);
  if (ok) { ajLegendaEspelhar(); sync_proteger_ajustes_locais(); }
  return ok;
}
static void formatarAtrasoSeg(int ms, char *buf, size_t tam) {
  if (!buf || !tam) return;
  if (!ms) { snprintf(buf, tam, "0 s"); return; }
  snprintf(buf, tam, "%+.2f s", ms / 1000.0f);
  if (ajustes_idioma() == IDIOMA_PT || ajustes_idioma() == IDIOMA_PTPT)
    for (char *p = buf; *p; p++) if (*p == '.') *p = ',';
}

_Static_assert(sizeof valor / sizeof *valor == AJ_N,
               "valor[]: um padrao por opcao do enum AJ_*, na ordem dele");
// LOG DE MUDANCA (ajlog.h): gravar() e o unico lugar por onde todo valor muda de
// verdade, entao ele compara `valor[]` com o que gravou da ultima vez. A origem
// so existe quando o caminho que chamou diz quem mexeu (ajustes, central,
// primeira); sem ela (carga, migracao, conta, espelhos) so a sombra se atualiza.
static int ajSombra[AJ_N];
static int ajSombraOk;
static int ajOrigem;   // AjlogOrigem; 0 = silencioso
static void ajSombraSync(void) { memcpy(ajSombra, valor, sizeof ajSombra); ajSombraOk = 1; }
static void ajLogDiff(void) {
  int i;
  Uint32 agora = SDL_GetTicks();
  if (!ajSombraOk) { ajSombraSync(); return; }
  for (i = 0; i < AJ_N; i++) {
    if (ajSombra[i] == valor[i]) continue;
    // Espelhos recalculados por quadro: nao sao escolha de ninguem.
    if (i != AJ_PERFIL_PESQ && i != AJ_FONTE_REGEX_MODELO && ajOrigem && CHAVE[i] && CHAVE[i][0] != '-' &&
        OPCOES[i].tipo != OP_LEITURA && OPCOES[i].tipo != OP_ACAO)
      ajlog_mudou(CHAVE[i], ajSombra[i], valor[i], (AjlogOrigem)ajOrigem, agora);
  }
  ajSombraSync();
}
void ajustes_log_vazar(void) { ajlog_vazar(SDL_GetTicks()); }
void ajustes_log_vazar_tudo(void) { ajlog_vazar_tudo(); }
// Roda `chamada` com a origem marcada e a devolve ao silencio.
#define AJ_COM_ORIGEM(o, chamada) do { ajOrigem = (o); chamada; ajOrigem = 0; } while (0)



// Pedido de abrir a lista de addons, lido e zerado pelo app.c. A tela nao e
// aberta daqui porque quem troca de tela e o app.c — ajustes.c nao conhece as
// outras telas, e ganhar essa dependencia agora era o comeco de um no.
static int pediuAddons;
int ajustes_pediu_addons(void) { int v = pediuAddons; pediuAddons = 0; return v; }
static int pediuPlugins;
int ajustes_pediu_plugins(void) { int v = pediuPlugins; pediuPlugins = 0; return v; }
static int pediuDicasControle;
int ajustes_pediu_dicascontrole(void) { int v = pediuDicasControle; pediuDicasControle = 0; return v; }
static int pediuSessaoSala;
int ajustes_pediu_sessao_sala(void) { int v = pediuSessaoSala; pediuSessaoSala = 0; return v; }
static int pediuNovidades20;
int ajustes_pediu_novidades20(void) { int v = pediuNovidades20; pediuNovidades20 = 0; return v; }
static int pediuDiagnostico;
int ajustes_pediu_diagnostico(void) { int v = pediuDiagnostico; pediuDiagnostico = 0; return v; }
static int pediuVelocidade;
int ajustes_pediu_velocidade(void) { int v = pediuVelocidade; pediuVelocidade = 0; return v; }
static int pediuLivetvDiag;
int ajustes_pediu_livetv_diag(void) { int v = pediuLivetvDiag; pediuLivetvDiag = 0; return v; }

// O FOCO E UM ITEM DE TELA[], nao uma opcao: um grupo recolhivel tambem
// recebe foco. `focoOp` e o derivado que o resto do arquivo le (ajuda, efeito,
// previa, acoes): a opcao em foco, ou -1 com o foco num grupo. So focar() os
// escreve, e por isso os dois nunca discordam.
static int focoItem = 0;
static int focoOp = -1;
static void triFocar(int op);
static void triIniciar(void);
// Pedido do cartao de novidades ("Experimentar a cor viva"): a proxima
// abertura pousa na linha da cor, dentro de Aparencia (ver ajustes_iniciar).
static int abrirNaCor, abrirNaFonte, abrirNoLayout, abrirNoVidro, abrirNoTrakt, abrirNaEspera, abrirFileiras, abrirNoGosto, abrirNaPermissao;
void ajustes_abrir_na_cor(void) { abrirNaCor = 1; }
void ajustes_abrir_na_fonte(void) { abrirNaFonte = 1; }
void ajustes_abrir_fileiras(void) { abrirFileiras = 1; }
void ajustes_abrir_no_layout(void) { abrirNoLayout = 1; }
void ajustes_abrir_no_vidro(void) { abrirNoVidro = 1; }
void ajustes_abrir_no_trakt(void) { abrirNoTrakt = 1; }
void ajustes_abrir_no_gosto(void) { abrirNoGosto = 1; ajustes_abrir_opcao(AJ_FAROL_RECOMENDAR); }
/* D8-02: "Rever permissao" cai no item "So nesta TV" do mesmo painel. */
void ajustes_abrir_na_permissao_sense(void) { abrirNaPermissao = 1; ajustes_abrir_opcao(AJ_FAROL_LLM_SO_ESTA_TV); }
void ajustes_abrir_no_estilo_pagina(void) { ajustes_abrir_opcao(AJ_PAGINA_ESTILO); }
void ajustes_abrir_na_espera_fonte(void) { abrirNaEspera = 1; }
static int abrirNoGuia, guiaDaNovidades, pediuNovidades;
static int abrirNoByok;
void ajustes_abrir_byok_editor(void) { abrirNoByok = 1; }
static int byokEditorAberto;
static int byokEditorFoco;
static int byokEditorQrAtivo;
static SenseByokProvedor byokEditorProv;
static uint64_t byokEditorSessao;
static char byokEditorMsg[160];
static void byokZerarMem(void *p, size_t n) {
  volatile unsigned char *vp = (volatile unsigned char *)p;
  if (!vp || !n) return;
  while (n--) *vp++ = 0;
}
static const char *byokProvNome(SenseByokProvedor p) {
  if (p >= 0 && p < SENSE_BYOK_N) return i18n(V_BYOK_PROV[p]);
  return i18n(FT_SENSE_BYOK_SERVIDOR);
}
static void byokEditorFechar(void);
static void byokEditorAbrir(void);
static void byokQrLimpar(void);
static void byokExecutarAtalho(void);
static void byokEditorEvento(const SDL_Event *e);
static void byokEditorDesenhar(void);
void ajustes_abrir_no_guia(int daNovidades) { abrirNoGuia = 1; guiaDaNovidades = daNovidades ? 1 : 0; }
int  ajustes_pediu_novidades(void) { int v = pediuNovidades; pediuNovidades = 0; return v; }
// A tela do Guia de uso (ajustes_ux_guia.inc), aberta por cima das ilhas.
static void guiaAbrir(int daNov);
static void guiaFechar(void);
static void guiaEvento(const SDL_Event *e);
static void guiaDesenhar(void);
static void guiaAtualizar(float dt);
static int guiaAberto;
// O tour "O que o Nuvio faz?" (ajustes_ux_tour.inc), tambem por cima das ilhas.
static int tourAberto, tourPend;
static void tourAbrir(void);
static void tourEvento(const SDL_Event *e);
static void seReset(int naBarra);
static void tourDescartar(void);
static int tourSeta(SDL_Keycode k);
static void tourDesenhar(void);
static void tourAtualizar(float dt);
static int apoioAberto;   // painel com os QRs de "Apoiar o projeto" (ajustes_ux_apoio.inc)
static void apoioAbrir(void);
static void apoioEvento(const SDL_Event *e);
static void apoioDesenhar(void);
int  ajustes_opcao_em_foco(void) { return focoOp; }
// Categoria mostrada na lista. Com o foco no indice ela e a categoria em foco
// la; com o foco na lista, a do item.
static int secAtual = 0;
// "Contas, esportes e mais opcoes" do Guia: a secao TV ao vivo ja aberta.
#define SEC_TV 3   // a ordem de ajustes_ux_tela.inc
static int abrirNaTv;
static void triFocarSecao(int i);
static void triEntrar(int s);
void ajustes_abrir_na_tv(void) { abrirNaTv = 1; }
void ajustes_abrir_na_secao(int s) { if (s >= 0 && s < nSecoes) secAtual = s; }
// 1 = o foco esta na COLUNA DE CATEGORIAS. E ONDE A TELA ABRE (como o web, que
// abre na navegacao lateral): a primeira coisa que a pessoa ve e o mapa das
// nove categorias, e nao a quinta linha de uma delas.
static int focoIndice = 1;
int ajustes_foco_no_indice(void) { return focoIndice; }
// Na TV, sair da conta abre uma confirmação com "Continuar conectado" selecionado.
// Nas demais ações destrutivas, o primeiro OK arma a linha em sairArmado
// e o segundo confirma. Zero indica que não há confirmação pendente.
static int sairArmado, sairConfirmar;
static int perguntaSair(void) { return sairArmado == AJ_SAIR && r2Ativo(); }

static int pedeConfirmacao(int op) {
  return op == AJ_SAIR || op == AJ_IPTV_REMOVER || op == AJ_STALKER_LIMPAR || op == AJ_XTREAM_LIMPAR || op == AJ_M3U_LIMPAR || op == AJ_JF_SAIR ||
         op == AJ_EM_SAIR || op == AJ_PX_SAIR ||
         op == AJ_KIT_HOME_REMOVER || op == AJ_SENSE_BYOK_APAGAR;
}

// --- folha "Ordenar e ativar fileiras" --------------------------------------
// Modal dentro desta tela, e nao uma tela nova: quem troca de tela e o app.c e
// ajustes.c nao conhece as outras telas (a mesma razao registrada em
// ajustes_pediu_addons). Uma folha aqui nao pede nada ao app.c.
#define AJ_FIL_CAMPOS 4          // nome/mover, estado, card, tamanho
static int filAberta;
static int filFoco;
static int filCampo;
// 0 = nada na mao, 1 = fileira na mao, 2 = BLOCO do addon na mao.
// O bloco e o conjunto de fileiras contiguas do mesmo addon — mover o bloco
// inteiro e o "mover de uma vez" que a pessoa pede quando ha 60 fileiras de 5
// addons e ela quer subir "o Xperience" sem subir cada catalogo dele.
static int filPegou;
static int filPegouDe;           // indice original, estavel durante a previa
// MODO EDICAO da lista principal. Antes esquerda/direita trocava o valor da
// linha em foco DIRETO — cada toque de navegacao que errasse a linha mudava
// um ajuste sem a pessoa pedir ("fica estranho, nao intuitivo"). Agora OK
// trava a linha para edicao e so entao as setas ajustam; OK ou Voltar soltam.
static int emEdicao;
static int filTopo;              // primeira linha desenhada (rolagem)
// Uma lista de UMA coluna nao precisa do focus.h: a memoria de coluna que ele
// existe para resolver nao tem o que lembrar aqui, e o indice cru deixa o
// "pula o cabecalho da secao" ser uma soma em vez de um mapa de fileiras.
static float animItem[AJ_N_TELA];
static float scrollY = 0.0f;
// Velocidade da mola de 2a ordem da rolagem (anim_mola2): partida macia e
// cauda exponencial, a MESMA curva que a home mede. A de 1a ordem que estava
// aqui partia na velocidade maxima e o primeiro quadro ja saltava 12%.
static float velY = 0.0f;
#ifdef NV_TOUCH_UI
enum { AJT_MENU, AJT_INDICE, AJT_LISTA, AJT_EDITOR, AJT_DIFS, AJT_SUB, AJT_FONTES, AJT_FILEIRAS, AJT_FAIXA, AJT_UTIL, AJT_SECOES, AJT_N };
typedef struct { GfxRect r; float *offset, maximo, escala; int id, eixoX; } AjToqueRegiao;
static AjToqueRegiao ajToqueRegioes[AJT_N];
static int ajToqueN, ajToqueAtivo = -1, ajToqueLivre[AJT_N], ajToqueChave[AJT_N];
static float ajToqueOffset[AJT_N];
static int ajPontInline;
static int ajSubToqueChave;
static void ajToqueLimpar(void) {
  memset(ajToqueLivre, 0, sizeof ajToqueLivre); ajToqueAtivo = -1;
}
static void ajToqueCamada(void) { ajToqueN = 0; }
static int ajToqueRolar(const PonteiroRolagem *e) {
  if (!layout_rolagem_livre()) return 0;
  if (e->fase == PONT_ROL_INICIO) {
    for (int i = ajToqueN - 1; i >= 0; i--) {
      AjToqueRegiao *r = &ajToqueRegioes[i];
      if (r->eixoX == e->eixoY) continue;   // a regiao rola num eixo so (a faixa de secoes e horizontal)
      if (e->x >= r->r.x && e->x < r->r.x + r->r.w && e->y >= r->r.y && e->y < r->r.y + r->r.h) {
        ajToqueAtivo = r->id; ajToqueLivre[r->id] = 1; return 1;
      }
    }
    return 0;
  }
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    for (int i = ajToqueN - 1; i >= 0; i--) if (ajToqueRegioes[i].id == ajToqueAtivo) {
      AjToqueRegiao *r = &ajToqueRegioes[i];
      float antes = *r->offset;
      *r->offset = layout_scroll_delta(antes,e->delta/r->escala,0,r->maximo);
#ifdef NV_DESKTOP_UI
      ponteiro_scroll_offset(ajToqueAtivo,-1,*r->offset);
#endif
      return fabsf(*r->offset - antes) > 0.001f;
    }
    return 0;
  }
  if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) ajToqueAtivo = -1;
  return 1;
}
// Guarda a escala durante o desenho: no fio de eventos a escala ja voltou a 1.
static float ajToqueRegistrarEixo(int id, GfxRect r, float *offset, float maximo, float alvo, int chave, int eixoX) {
  if (!ajTelaCheia() && !layout_desktop_ativo()) return alvo;
  float s = gfx_escala();
  if (ajToqueChave[id] != chave) {
    ajToqueLivre[id] = 0; ajToqueChave[id] = chave;
    if (ajToqueAtivo == id) ajToqueAtivo = -1;
  }
  if (!ajToqueLivre[id]) *offset = alvo;
  maximo = fmaxf(0.0f, maximo);
#ifdef NV_DESKTOP_UI
  if(ajToqueLivre[id]) *offset=layout_scroll_assentar(*offset,0,maximo,1.0f/60);
  else
#endif
  *offset = anim_clamp(*offset, 0.0f, maximo);
  if (ajToqueN < AJT_N && s > 0.0f && r.w > 0.0f && r.h > 0.0f) {
    ajToqueRegioes[ajToqueN++] = (AjToqueRegiao){ {r.x * s, r.y * s, r.w * s, r.h * s}, offset, maximo, s, id, eixoX };
    ponteiro_rolagem(ajToqueRolar);
  }
  return *offset;
}
static float ajToqueRegistrar(int id, GfxRect r, float *offset, float maximo, float alvo, int chave) {
  return ajToqueRegistrarEixo(id, r, offset, maximo, alvo, chave, 0);
}
#endif
static float screenReveal, screenRoute=-1;
static int navigationBackFocus;
static float paginaA = 1.0f;   // entrada da pagina da categoria (0..1)
static int sair = 0;
static int pediuRelogio;

// Rascunho e navegação separados dos valores persistentes.
static int uxIndice = 2;
static int uxChipAv;   // (menu antigo) foco no chip "Avancadas"; a grade da 2.0.3 usa uxTopo
// 2.0.3: o alvo em foco no ALTO da grade (AJ2_T_*: Buscar, Avancadas, Perfil,
// O que o Nuvio faz?, Resolver um problema), -1 = uma categoria (uxIndice).
static int uxTopo = -1;
// #339: o foco no segmentado "Painel | Lista" do cabecalho da categoria (a
// linha focoItem segue a mesma, so descansa).
static int uxCabLayout;
static int guiaDoIndice;   // o guia foi aberto por um cartao da grade: Voltar volta para ele
// A fileira de cada pilula do alto (0 Buscar, 1 Diferentes, 2 Avancadas): quem
// mede e o desenho (aj2ChipsMedir, pelo texto traduzido); a navegacao so le.
static int uxChipLinha[3];
static int uxUltimoItem[AJ_MAX_SECOES];
static int uxAbrirOp = -1, uxAbrirSubacao, uxPediuBusca, uxVeioBusca, uxRetornarOp = -1;
// De que folha dos Ajustes a linha foi aberta (1 = Buscar, 2 = Diferentes): Voltar devolve a ela.
static int uxBuscaLocal;
static void uxVoltarBusca(void);
static Folha ajFolha;   // a folha da TV (ajustes_folha.inc)
static int afSujo = 1;
static void sairFoco(int sim, int b) { (void)b; sairConfirmar = sim; afSujo = 1; }
static int ajFolhaAbrindo(void), afVinculoEvento(SDL_Keycode k, int erro), afBuscaTeclado(int r);
static int triBladeLayout(void);
static void afFilEvento(SDL_Keycode k), afAtualizar(float dt);
static void afCtAbrir(int tipo), afCtEvento(SDL_Keycode k), afCtDigitado(void);
static int afDepFoco;   // a dependencia: 0 = ver o ajuste, 1 = fechar
enum { TRI_BUSCA_SUB_NADA, TRI_BUSCA_SUB_TESTE, TRI_BUSCA_SUB_SERVIDOR, TRI_BUSCA_SUB_EDITOR };
static int triBuscaAuthOp = -1, triBuscaAuthSub = 0, triBuscaAuthFoco = 0;
static int triSheetModo = 0, triSheetOp = -1, triSheetFoco = 0;
static int triSegOp = -1, triSegPerfil = -1, triSegRota = -1, triSegDisparou = 0, triSegConsumirUp = 0;
static Uint32 triSegDesde = 0;
static int triSrvTesteOp = -1, triSrvTestePerfil = -1, triSrvTesteRes = 0;
static unsigned triSrvTesteVersao = 0;
static Uint32 triSrvTesteDesde = 0;
static int ajSeekrAtivarDepois = 0;
// Perfil do pareamento OpenSeek em voo (parearFio e assincrono); -1 sem espera.
static int ajSeekrAtivarPerfil = -1;
// 2.0.3: ao voltar das listas de addons/plugins, Ajustes reabre na categoria
// de onde elas sairam, com o foco na linha (e nao no indice).
static int uxVoltarOp = -1;
void ajustes_voltar_de_lista(int plugins) { uxVoltarOp = plugins ? AJ_PLUGINS : AJ_ADDONS; }
static int uxDifs[AJ_N], uxNDifs, uxDifFoco;
static int uxEditor, uxOp, uxPendente, uxOriginal, uxRodape;
static GuiaCategoria *uxCategorias;
static unsigned char *uxCategoriasAbertura;
static int uxNCategorias;
static int uxRestaurar, uxConfirmar, uxAvisoRisco;
int  ajustes_teste_editor(int *pendente, int *rodape, int *restaurar, int *confirmar) {
  if (pendente) *pendente = uxPendente;
  if (rodape) *rodape = uxRodape;
  if (restaurar) *restaurar = uxRestaurar;
  if (confirmar) *confirmar = uxConfirmar;
  return uxEditor;
}
static char uxAviso[160];
static Uint32 uxAvisoAte;
static const char *textoValor(int op);
static int tnHa(void);   // ajustes_r2_tailnet.inc
static void tnOk(void);
static const char *tnResumo(void);
static int ajOpcaoDisponivel(int op);
static int foraDestaPlataforma(int op);
static int triEvento(SDL_Keycode k);
static void ajPenSavedForget(void);
static int triRTL(void);
static int uxTemPadrao(int op);
static int uxDiferente(int op);
static int uxDepOculta(int op);
static int visivelSemMaisDep(int i, int depAlternavel);
static int uxRequisito(int op);
static void uxCancelar(void);
static void triSegCancelar(void);
static void triAbrirBuscaAutorizacao(int op, int subacao);
static int previaAbrirFluxoCredencial(void);

int ajustes_pediu_busca(void) { int p = uxPediuBusca; uxPediuBusca = 0; return p; }
void ajustes_abrir_opcao_acao(int op, int subacao) {
  if (op >= 10000) { subacao = op / 10000; op %= 10000; }
  if (op == AJ_DEBRID_RD_TESTAR) { op = AJ_DEBRID_RD; subacao = 1; }
  else if (op == AJ_DEBRID_TB_TESTAR) { op = AJ_DEBRID_TB; subacao = 1; }
  else if (op == AJ_DEBRID_PM_TESTAR) { op = AJ_DEBRID_PM; subacao = 1; }
  else if (op == AJ_DEBRID_AD_TESTAR) { op = AJ_DEBRID_AD; subacao = 1; }
  else if (op == AJ_JF_SAIR || op == AJ_JF_SERVIDOR) { if (op == AJ_JF_SAIR) subacao = 2; op = AJ_JF_ENTRAR; }
  else if (op == AJ_EM_SAIR || op == AJ_EM_SERVIDOR) { if (op == AJ_EM_SAIR) subacao = 2; op = AJ_EM_ENTRAR; }
  else if (op == AJ_PX_SAIR || op == AJ_PX_SERVIDOR) { if (op == AJ_PX_SAIR) subacao = 2; op = AJ_PX_ENTRAR; }
  if (op < 0 || op >= AJ_N || !ajOpcaoDisponivel(op) || foraDestaPlataforma(op)) return;
  uxAbrirOp = op; uxAbrirSubacao = subacao; uxVeioBusca = 1; uxBuscaLocal = 0;
}
void ajustes_abrir_opcao(int op) { ajustes_abrir_opcao_acao(op, 0); }
void ajustes_abrir_no_servico(int servico) {
  ajustes_abrir_opcao(servico == 1 ? AJ_TMDB_LIGADO : servico == 2 ? AJ_MDB_CHAVE : AJ_TRAKT);
}
void ajustes_abrir_no_simkl(void) { ajustes_abrir_opcao(AJ_SIMKL); }


// Rotulo da fonte do destaque (fil_hero_fonte). Definida junto da folha de
// fileiras, mais abaixo.
static const char *heroFonteRotulo(void);
static void heroFonteCiclar(int dir);
static void hcAbrir(void);
static void desenhaFolhaHeroCat(void);

static char seekrChave[96];
// O provedor das miniaturas e o OpenSeek? (No web nao ha OpenSeek: rede_pedir
// nao tem TLS fixado ali.)
static int previaOpenSeek(void) {
#ifdef __EMSCRIPTEN__
  return 0;
#else
  return valor[AJ_PREVIA_PROVEDOR] == 1;
#endif
}
// As miniaturas PODEM ser feitas neste aparelho? No Android sempre; no .tpk
// 6+ / webOS (miniatura.c) so com as ferramentas FFmpeg no pacote E memoria
// suficiente pela MESMA regra do guia (memoria.h: modo AJ_EPG_MEMORIA sobre a
// RAM do tex_orcamento_info, fallback SDL_GetSystemRAM — como ajEpgMemoria-
// Aplicar). Fora disso, "No aparelho" nem aparece na lista.
static int previaLocalCapaz(void) {
#ifdef NV_ANDROID
  return 1;
#elif defined(NV_TPK) || defined(NV_WEBOS)
  long ram = 0;
  tex_orcamento_info(NULL, &ram, NULL, NULL);
  if (ram <= 0) ram = SDL_GetSystemRAM();
  return miniatura_tv_capaz(valor[AJ_EPG_MEMORIA], ram);
#else
  return 0;
#endif
}
// As miniaturas sao feitas neste aparelho (miniatura_android.c / miniatura.c)?
static int previaLocal(void) {
#if defined(NV_ANDROID) || defined(NV_TPK) || defined(NV_WEBOS)
  return valor[AJ_PREVIA_PROVEDOR] == 2 && previaLocalCapaz();
#else
  return 0;
#endif
}
// "Tem credencial" do provedor ativo: a chave do Seekr, o pareamento, ou nada a pedir (no aparelho).
static int previaCredencial(void) {
  return previaLocal() ? 1 : previaOpenSeek() ? openseek_pareado() : seekrChave[0] != 0;
}
// Sem a credencial do provedor escolhido (ligado ou desligado), a linha que
// pede essa credencial continua visivel, para ninguem ficar preso entre
// "Ligado exige chave" e "a chave so aparece ligado". Teste, fita, ajuste e o
// estado do pareamento seguem ocultos enquanto as miniaturas estao desligadas.
static int previaCredencialPendente(int op) {
  if (previaLocal() || previaCredencial()) return 0;
  if (previaOpenSeek()) return op == AJ_OPENSEEK_SERVIDOR || (op == AJ_OPENSEEK_PAREAR && openseek_endereco()[0]);
  return op == AJ_SEEKR_CHAVE;
}
static int lig(int op) {
  if (op == AJ_FALHA_PROVEDORES || op == AJ_FALHA_ADDONS) return ajFalhaValor(op) == 0;
  return valor[op] == 0 && (op != AJ_SEEKR_LIGADO || previaCredencial());
}
// Registra (ou tira) o OpenSeek no seekr.c. So chama quando MUDA: com o Seekr
// (o padrao, NULL no seekr.c) nada de novo e tocado.
static void previaAplicar(void) {
  static int aplicado;
  int quer = previaLocal() ? 2 : previaOpenSeek();
  if (quer == aplicado) return;
  aplicado = quer;
  // Outro provedor: o "liga quando a credencial chegar" era do anterior.
  ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1;
  seekr_usar_provedor(quer == 2 ? miniatura_provedor() : quer ? openseek_provedor() : NULL);
}
// #311: "Buscar no Cinemeta" so governa a BUSCA (o add-on Cinemeta e a reserva
// do catalogo do Nuvio). Sem o add-on instalado e com o ajuste no padrao ele nao
// tem o que mostrar, e a pessoa o lia como "esconder o Cinemeta da Home": some da
// folha. Desligado continua visivel, para poder ser religado.
static int cinemetaInstalado(void) {
  int i, n = addons_n();
  for (i = 0; i < n; i++) {
    const char *b = addons_base(i);
    if (b && strstr(b, "cinemeta")) return 1;
  }
  return 0;
}

int ajustes_animacoes_reduzidas_usuario(void) { return valor[AJ_ANIM] == 1; }
int ajustes_animacoes_reduzidas(void) {
  return ajustes_animacoes_reduzidas_usuario();
}
int ajustes_interface_mobile(void) {
#ifdef NV_TOUCH_UI
  int automaticoMobile = 0;
#ifdef NV_ANDROID
  automaticoMobile = android_interface_mobile_auto();
#elif defined(NV_IOS)
  automaticoMobile = ios_interface_mobile_auto();
#endif
#ifdef NV_DESKTOP_UI
  return layout_modo_resolver(2, automaticoMobile);   // the window decides; the row is hidden
#endif
  return layout_modo_resolver(valor[AJ_INTERFACE_MODO], automaticoMobile);
#else
  return 0;
#endif
}
static void interfaceAplicar(void) {
#ifdef NV_TOUCH_UI
  layout_modo_definir(ajustes_interface_mobile());
#ifdef NV_ANDROID
  android_interface_modo(layout_modo_mobile());
#endif
#endif
}
// Lido UMA vez, na criacao da janela, antes de qualquer desenho: trocar isto
// com o app aberto nao redimensiona a superficie. Ver main.c.
// PERFIL SEGURO (seguro.h): quando ligado, os acessores dos ajustes que pesam
// devolvem o valor seguro SEM tocar em valor[] nem no arquivo. Ler o valor por
// cima em vez de sobrescreve-lo e o que garante que gravar() (que escreve valor[]
// inteiro) e o blob da conta nunca levam o valor de emergencia para o disco.
// Uma variavel daqui (e nao seguro_perfil_ativo()) para os acessores nao puxarem
// seguro.c: varios testes compilam ajustes.c com uma lista curta de fontes.
static int perfilSeguro;
#ifdef NV_TIZEN3_LITE
#define SEGURO 1  // Experimental lite always uses existing low-cost rendering limits.
#else
#define SEGURO perfilSeguro
#endif
static int saidaLimitada, saidaH;
void ajustes_ui_saida(int w, int h) { saidaLimitada = w > 0 && h > 0 && (w < 3840 || h < 2160); saidaH = h; }
int ajustes_ampliar_app(void) {
#ifdef NV_ANDROID
  // On a 1080p graphics plane Auto need not allocate a 4K surface just to
  // upscale 1080p (TCL G08: ~50 ms per presented frame). Explicit App wins.
  if (valor[AJ_AMPLIAR_UI] == 2 && ajustes_1080p() && !layout_modo_mobile()) {
    static int plano1080 = -1;
    if (plano1080 < 0) {
      const char *s = getenv("NUVIO_ANDROID_UI_1080");
      plano1080 = s && !strcmp(s, "1");
      printf("[gpu-nivel] android auto 1080p: plano1080=%d\n", plano1080);
    }
    if (plano1080) return 0;
  }
#endif
  return painel4k() && (valor[AJ_AMPLIAR_UI] == 1 || valor[AJ_AMPLIAR_UI] == 2) && !SEGURO;
}
// #205: a escolha so tem efeito com a resolucao em 1080p/720p (main.c
// uiMenor4k). Na Automatica e na 4K quem amplia e a TV. O valor gravado NAO
// muda: voltar a 1080p restaura a escolha da pessoa.
static int ampliarUiVale(void) { return ajustes_720p() || ajustes_1080p(); }
int ajustes_ampliacao_algo(void)    { return valor[AJ_AMPLIACAO_ALGO]; }
int ajustes_ampliacao_nitidez(void) { return valor[AJ_AMPLIACAO_NITIDEZ]; }
int ajustes_1080p(void)               { return valor[AJ_RESOLUCAO] == RES_1080 && !SEGURO; }
int ajustes_4k(void)                  { return valor[AJ_RESOLUCAO] == RES_4K && !SEGURO; }
int ajustes_res_auto(void)            { return valor[AJ_RESOLUCAO] == RES_AUTO && !SEGURO; }
int ajustes_720p(void)                { return valor[AJ_RESOLUCAO] == RES_720 && !SEGURO; }
// FAROL (#34): overrides SO DESTA REPRODUCAO, em memoria — nunca gravam. O
// Farol liga ao pedir "Buffer maior" / "Desligar o HDR" e desliga ao encerrar a
// reproducao. As telas de Ajustes leem valor[] direto, entao seguem mostrando o
// que a pessoa escolheu.
static int farolBufferMaior, farolHdrOff;
static void riscoNotar(int op, int antes);
void ajustes_farol_buffer_maior(int on) { __atomic_store_n(&farolBufferMaior, on ? 1 : 0, __ATOMIC_RELEASE); }
int  ajustes_farol_buffer_maior_ativo(void) { return __atomic_load_n(&farolBufferMaior, __ATOMIC_ACQUIRE); }
void ajustes_farol_hdr_off(int on) { __atomic_store_n(&farolHdrOff, on ? 1 : 0, __ATOMIC_RELEASE); }
int  ajustes_farol_hdr_off_ativo(void) { return __atomic_load_n(&farolHdrOff, __ATOMIC_ACQUIRE); }
// O ajuste GRAVADO, sem o override (e o que o Desfazer devolve).
int  ajustes_dolby_vision_gravado(void) { return lig(AJ_DV); }
// "Desligar o HDR sempre nesta TV": grava a preferencia (com Desfazer na ilha).
// Retorna -1 quando o disco nao confirmou: o chamador do Farol avisa em vez de
// prometer um "sempre" que o proximo arranque esqueceria (FAROL34B, P2).
int ajustes_dolby_vision_definir(int ligado) {
  int a = valor[AJ_DV], ok = 0;
  valor[AJ_DV] = ligado ? 0 : 1;
  if (valor[AJ_DV] == a) return 0;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, ok = gravar());
  // Disco nao confirmou: em memoria o ajuste volta ao valor gravado de
  // verdade — o leitor nao pode ver um "ligado/desligado" que nao existe.
  if (!ok) valor[AJ_DV] = a;
  riscoNotar(AJ_DV, a);
  return ok ? 0 : -1;
}
int ajustes_dolby_vision(void)        { return lig(AJ_DV) && !ajustes_farol_hdr_off_ativo(); }
int ajustes_dolby_atmos(void)         { return lig(AJ_ATMOS); }
int ajustes_pausa_overlay(void)       { return lig(AJ_PAUSA_OVERLAY); }
int ajustes_pausa_comentarios(void)   { return lig(AJ_PAUSA_COMENTARIOS); }
int ajustes_pausa_notas(void)         { return lig(AJ_PAUSA_NOTAS); }
int ajustes_pausa_elenco(void)        { return lig(AJ_PAUSA_ELENCO); }
int ajustes_pausa_ambiente(void)      { return lig(AJ_PAUSA_AMBIENTE); }
int ajustes_player_botoes_esquerda(void) { return valor[AJ_PLR_BOTOES_LADO] == 1; }
int ajustes_player_info_acima(void)      { return valor[AJ_PLR_INFO_POS] == 1; }
int ajustes_reacao_creditos(void)     { return lig(AJ_REACAO_CREDITOS); }
int ajustes_dormiu(void)              { return lig(AJ_DORMIU); }
int ajustes_plr_codec(void)           { return lig(AJ_PLR_CODEC); }
int ajustes_plr_formato_pos(void)     { int v = valor[AJ_PLR_FORMATO_POS]; return v >= 0 && v < PLR_POS_N ? v : PLR_POS_CANTO; }
int ajustes_plr_formato(void)         { int v = valor[AJ_PLR_FORMATO]; return v >= 0 && v < PLR_FMT_N ? v : PLR_FMT_MARCAS; }
int ajustes_pular_abertura(void)      { return lig(AJ_PULAR_ABERTURA); }
int ajustes_pular_resumo(void)        { return lig(AJ_PULAR_RESUMO); }
int ajustes_proximo_auto(void)        { return lig(AJ_PROXIMO_AUTO); }
int ajustes_proximo_contagem(void)    { int n = valor[AJ_PROXIMO_CONTAGEM]; return n < 1 ? 1 : n > 60 ? 60 : n; }
int ajustes_pular_creditos(void)      { return lig(AJ_PULAR_CREDITOS); }
int ajustes_show_skip_intro(void)     { return lig(AJ_SHOW_SKIP_INTRO); }
int ajustes_show_skip_recap(void)     { return lig(AJ_SHOW_SKIP_RECAP); }
int ajustes_show_skip_credits(void)   { return lig(AJ_SHOW_SKIP_CREDITS); }
int ajustes_show_skip_cena(void)      { return lig(AJ_SHOW_SKIP_CENA); }
int ajustes_marcar_cena(void)         { return lig(AJ_MARCAR_CENA); }
// A fila de votos consulta o consentimento fora do fio dos Ajustes.
// Publicar somente o valor confirmado, depois da gravacao ou leitura.
static int introEnvioEspelho;
static void introEnvioPublicar(void) {
  if (edPerfil) return;
  __atomic_store_n(&introEnvioEspelho, lig(AJ_INTRO_ENVIO), __ATOMIC_RELEASE);
}
int ajustes_intro_envio(void) {
  return __atomic_load_n(&introEnvioEspelho, __ATOMIC_ACQUIRE);
}
int ajustes_update_notifications(void) { return lig(AJ_UPDATE_NOTIFICATIONS); }
int ajustes_lembrar_perfil(void)      { return lig(AJ_REMEMBER_PROFILE); }
int ajustes_capitulos(void)           { return valor[AJ_CAPITULOS] & 7; }
int ajustes_medidor_desempenho(void)  { return valor[AJ_MEDIDOR]; }
int ajustes_fonte_manual(void)        { return lig(AJ_FONTE_MANUAL); }
int ajustes_fonte_primeira(void)      { return ajustes_fonte_prioridade() == 3 || valor[AJ_FONTE_AUTO] == 1; }
int ajustes_fonte_prioridade(void) { int v = valor[AJ_FONTE_PRIORIDADE]; return v < 0 || v > 3 ? 0 : v; }
int ajustes_enquetes(void)         { return lig(AJ_ENQUETES); }
int ajustes_conquistas(void)       { return lig(AJ_CONQ_LIGADO); }
void ajustes_definir_conquistas(int ligado) { valor[AJ_CONQ_LIGADO] = ligado ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
int ajustes_conquistas_aviso(void) { return lig(AJ_CONQ_LIGADO) && lig(AJ_CONQ_AVISO); }
int ajustes_conquistas_dicas(void) { return lig(AJ_CONQ_DICAS); }
int ajustes_busca_cinemeta(void)   { return lig(AJ_BUSCA_CINEMETA); }
int ajustes_esmaecer(void) {
#ifdef NV_DESKTOP_UI
  return 0;   // the computer has its own screen saver; the row is hidden
#endif
  int v = valor[AJ_ESMAECER]; return v < 0 || v > 5 ? 3 : v;
}
int ajustes_descanso_estilo(void)  { int v = valor[AJ_DESCANSO_ESTILO]; return v < 0 || v > 2 ? 0 : v; }
int ajustes_descanso_fonte(void)   { int v = valor[AJ_DESCANSO_FONTE]; return v < 0 || v > 2 ? 0 : v; }
// #202: -1 = ultimo modo usado; 0..7 = PlrAspecto a aplicar ao abrir o video.
int ajustes_proporcao_padrao(void) { int v = valor[AJ_PROPORCAO_PADRAO]; return v < 1 || v > 8 ? -1 : v - 1; }
// Experimental HDR menus left the menu: off everywhere, even if saved as on.
int ajustes_hdr_interface(void) { return 0; }
int ajustes_android_estereo(void) {
#ifdef NV_ANDROID
  return lig(AJ_ANDROID_ESTEREO);
#else
  return 0;
#endif
}
int ajustes_tunneling(void) {
#ifdef NV_ANDROID
  return valor[AJ_TUNNELING] == 1;
#else
  return 0;
#endif
}
int ajustes_barras_pretas(void) {
#ifdef NV_ANDROID
  return valor[AJ_BARRAS_PRETAS] == 0; /* V_LIGA: 0=Ligado, 1=Desligado */
#else
  return 0;
#endif
}
// #641: 1 = trocar o modo da tela para o fps do video (preferredDisplayModeId).
int ajustes_afr(void) {
#ifdef NV_ANDROID
  return valor[AJ_AFR] == 1;
#else
  return 0;
#endif
}
int ajustes_hdr_ui(void)            { return valor[AJ_HDR_UI] != 1; }   // 1 = Desligado
int ajustes_brilho_player(void)    { int v = valor[AJ_BRILHO_PLAYER]; return v < 0 || v > 3 ? 1 : v; }
void ajustes_espelhar_enquetes(int ligado) { int n = ligado ? 0 : 1; if (valor[AJ_ENQUETES] != n) { valor[AJ_ENQUETES] = n; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); } }
int ajustes_fonte_hdr(void)        { int v = valor[AJ_FONTE_HDR]; return v < 0 || v > 2 ? 0 : v; }
int ajustes_fonte_ordem_addon(void)   { return valor[AJ_FONTE_ORDEM_ADDON] == 1; }
int ajustes_tv_home(void) { return valor[AJ_TV_HOME] == 0; }

int ajustes_fonte_ocultar(int regra) {
  if (regra < 0 || regra > 2) return 0;
  int v = valor[AJ_FONTE_OCULTAR_DV + regra];
  return v == 2 ? stream_incompat_padrao(regra) : v == 0;
}
int ajustes_fonte_texto_addon(void)   { return valor[AJ_FONTE_TEXTO] == 1 || valor[AJ_FONTE_TEXTO] == 3; }
// 3: o texto do addon aberto em toda linha, como quem monta o proprio modelo no AIOStreams espera.
int ajustes_fonte_texto_completo(void) { return valor[AJ_FONTE_TEXTO] == 3; }
// "Logo do titulo" (dono, 03/10, em teste): o layout do Nuvio com a logo do
// conteudo no lugar do nome escrito em cada linha. Indice 2: o 0 e o 1 ja
// estavam gravados em fonteTextoLocal.
int ajustes_fonte_texto_logo(void)    { return valor[AJ_FONTE_TEXTO] == 2; }
// PRAZO DA ESCOLHA AUTOMATICA COM A LISTA AINDA ENCHENDO (#221), em ms; 0 =
// esperar todos os addons (o comportamento ate a 1.7.0). 5 s de fabrica:
// medido no D1 da 1.7.0 (.tpk), a primeira fonte chega em 0,85 s no p90 e o
// ultimo addon em 12 s — o prazo cobre a cauda dos rapidos sem pagar a dos
// mudos.
//
// #202: 0 = INSTANTANEO (a primeira fonte aceitavel do melhor grupo sai na
// hora); -1 = esperar todos os addons.
int ajustes_fonte_prazo_ms(void) {
  int v = valor[AJ_FONTE_PRAZO];
  return v < 0 || v >= (int)(sizeof FONTE_PRAZO_MS / sizeof *FONTE_PRAZO_MS) ? 5000 : FONTE_PRAZO_MS[v];
}
// #202 (fonteregra.h).
int ajustes_fonte_tocar_conferindo(void) { return lig(AJ_FONTE_TOCAR_CONFERINDO); }
int ajustes_fonte_aquecer(void) { return lig(AJ_FONTE_AQUECER); }
int ajustes_fonte_conferir_varias(void) { return lig(AJ_FONTE_CONFERIR_VARIAS); }
int ajustes_fonte_preparar(void) { return lig(AJ_FONTE_PREPARAR); }
int ajustes_fonte_grupo(void) { return ajustes_fonte_prioridade() != 3 && lig(AJ_FONTE_GRUPO); }
int ajustes_fonte_grupo_sessoes(void) { return lig(AJ_FONTE_GRUPO_SESSOES); }
int ajustes_link_reusar(void) { return lig(AJ_LINK_REUSAR); }
int ajustes_log_rede(void) { return lig(AJ_LOG_REDE); }
int ajustes_diagnostics_qr(void) { return lig(AJ_DIAGNOSTICS_QR); }
unsigned ajustes_link_prazo_s(void) {
  int v = valor[AJ_LINK_PRAZO], n = (int)(sizeof LINK_PRAZO_H / sizeof *LINK_PRAZO_H);
  if (v < 0 || v >= n) v = 5;
  return (unsigned)LINK_PRAZO_H[v] * 3600u;
}
int ajustes_fonte_precarregar(void) {
#ifdef NV_ANDROID
  // Veta apenas o vídeo especulativo. O ajuste separado de resolver a fonte
  // sem vídeo e a escolha de apertar Play continuam disponíveis.
  return lig(AJ_FONTE_PRECARREGAR) && video_android_preparo_permitido();
#else
  return 0;
#endif
}
// Simkl, a descoberta e a fila de votos consultam estes ajustes fora da UI.
// Publique somente as escolhas do perfil ativo, inclusive ao editar outro perfil.
static int cwProximoEspelho = 1, tmdbPosterEspelho;
static void publicarPreferenciasPerfil(void) {
  if (edPerfil) return;
  __atomic_store_n(&cwProximoEspelho, lig(AJ_CW_PROXIMO), __ATOMIC_RELEASE);
  __atomic_store_n(&tmdbPosterEspelho, lig(AJ_TMDB_POSTER), __ATOMIC_RELEASE);
  introEnvioPublicar();
}
int ajustes_cw_proximo(void) { return __atomic_load_n(&cwProximoEspelho, __ATOMIC_ACQUIRE); }
int ajustes_busca_nuvio(void) { int v = valor[AJ_BUSCA_NUVIO]; return v < 0 || v > 2 ? 0 : v; }
int ajustes_busca_celular(void) { int v = valor[AJ_BUSCA_CELULAR]; return v < 0 || v > 2 ? 0 : v; }
void ajustes_definir_busca_celular(int v) {
  if (v < 0 || v > 2 || valor[AJ_BUSCA_CELULAR] == v) return;
  valor[AJ_BUSCA_CELULAR] = v;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
int ajustes_outro_corte(void) { int v = valor[AJ_OUTRO_CORTE]; return v < 0 || v > 2 ? OUTRO_CORTE_PERGUNTAR : v; }
void ajustes_definir_outro_corte(int v) {
  if (v < 0 || v > 2 || valor[AJ_OUTRO_CORTE] == v) return;
  valor[AJ_OUTRO_CORTE] = v;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
int ajustes_busca_origem(void) { return lig(AJ_BUSCA_ORIGEM); }
int ajustes_fonte_escopo(void)      { int v = valor[AJ_FONTE_ESCOPO]; return v < 0 || v > 2 ? 0 : v; }
int ajustes_fonte_regex_modo(void)  { int v = valor[AJ_FONTE_REGEX]; return v < 0 || v > 2 ? 0 : v; }
int ajustes_fonte_usar_outros(void) { return lig(AJ_FONTE_OUTROS); }
int ajustes_fonte_ordem_uso(void)   { int v = valor[AJ_FONTE_ORDEM_USO]; return v < 0 || v > 2 || !fonteregra_ordem_n() ? 0 : v; }
int ajustes_fonte_repor(void) {
  int v = valor[AJ_FONTE_REPOR];
  return v < 0 ? 0 : v > 3 ? 3 : v;     // arquivo editado a mao: dentro da tabela
}
// IDIOMA AUTOMATICO DA INTERFACE.
//
// ESTADO. valor[AJ_IDIOMA] e o INDICE DA LISTA da tela: 0 = "Automático", e
// 1 + IDIOMA_* = a escolha manual. Assim a lista mostra "Automático" primeiro
// sem que nenhum outro codigo do app mude de numero. Quem quer o idioma usa
// ajustes_idioma(), que devolve sempre um IDIOMA_*: o RESOLVIDO no automatico,
// o escolhido no manual.
//
// DISCO (ajustes.txt). O numero do idioma continua sendo o que sempre foi:
//   idioma N           IDIOMA_* em vigor (no automatico, o ultimo resolvido:
//                      e o que a TV mostra no arranque, antes da conta chegar)
//   idiomaAutoLocal 1  automatico ligado. Ausente = escolha manual.
//   idiomaFonteLocal N IDA_* de onde o automatico tirou o idioma. Serve so para
//                      o arranque: um idioma que veio da CONTA nao e refeito com
//                      o locale da TV (a conta ainda nao chegou e o idioma
//                      piscaria em cada abertura); o que veio da TV ou do
//                      padrao e refeito na hora.
// QUEM JA TINHA O APP. Um ajustes.txt com "idioma" e sem "idiomaAutoLocal" veio
// de antes desta chave (ou de alguem que escolheu): nao ha como distinguir, e
// mudar a lingua de quem ja estava lendo em uma seria a pior surpresa possivel,
// entao conta como MANUAL. So nasce automatico quem nunca gravou um "idioma".
static int idiomaEfetivo = IDIOMA_EN;   // o resolvido; so vale com valor[AJ_IDIOMA] == 0
static int idiomaPosArranque;           // 1 depois de ajustes_idioma_auto_iniciar
static int idiomaUltimaFonte = -1;      // a ultima decisao logada (nao repetir a linha)
static int idiomaFonteGravada = IDA_PADRAO;  // idiomaFonteLocal: de onde veio o gravado
static void (*idiomaGancho)(const char *codigo, int fonte, int notificar);
static int sistemaPendente;             // 1 = a TV ainda nao respondeu o locale (webOS)
static char contaTmdbLing[24];      // tmdb_language cru do blob da conta
static char contaLegLing[24];       // subtitle_preferred_language cru
static char sistemaLoc[32];         // locale da TV ("pt-BR"), "" = desconhecido

int ajustes_idioma(void) {
  if (valor[AJ_IDIOMA] == 0) return idiomaEfetivo;
  { int v = valor[AJ_IDIOMA] - 1;
    return v >= 0 && v < IDIOMA_N ? v : IDIOMA_PT; }
}
int ajustes_idioma_ingles(void)       { return ajustes_idioma() == IDIOMA_EN; }

// 1 = o tema escolhido e um dos dinamicos (cor viva), que so existem nesta TV.
static int temaEhDinamico(int v) {
  return v >= AJ_N_TEMAS && v < AJ_N_TEMAS_OPC && !TEMA_ACENTO[v].fam;
}
static int temaDinamico(void) { return temaEhDinamico(valor[AJ_TEMA]); }
static int temaEmReserva(void) {
  return valor[AJ_TEMA] == AJ_TEMA_SEGURO || (SEGURO && temaDinamico());
}
// LOCAL = nao existe no app web: os dinamicos e os seis fixos de 03/10. Nao
// sobe para a conta e a conta nao o desfaz (ajustes_aplicar_blob,
// ajustes_mesclar_blob).
static int temaLocal(void) { return valor[AJ_TEMA] >= AJ_N_TEMAS && valor[AJ_TEMA] <= AJ_TEMA_SEGURO; }
int ajustes_cor_viva(void) {
  if (SEGURO) return CORVIVA_DESLIGADA;   // qualquer tema dinamico: a cor viva anima a arte inteira
  return valor[AJ_TEMA] == AJ_TEMA_DINAMICA   ? (valor[AJ_ARTE_TOM] == 1 ? CORVIVA_SIMPLES_CLARO : CORVIVA_SIMPLES)
       : valor[AJ_TEMA] == AJ_TEMA_ESTILIZADA ? CORVIVA_SIMPLES   // so ate o arranque migrar
       : valor[AJ_TEMA] == AJ_TEMA_GRADIENTE  ? CORVIVA_GRADIENTE
       : valor[AJ_TEMA] == AJ_TEMA_IMERSIVA   ? CORVIVA_IMERSIVA
       : valor[AJ_TEMA] == AJ_TEMA_TEXTURA    ? CORVIVA_TEXTURA
       : valor[AJ_TEMA] == AJ_TEMA_TEXTURA_SUTIL ? CORVIVA_TEXTURA_SUTIL
       : CORVIVA_DESLIGADA;
}
// A cor vem da logo ou da arte e o botao a passa pela receita unica
// (acetinado.h). Os acentos fixos e o Tom claro ficam como sao.
int ajustes_cor_receita(void) {
  int m = ajustes_cor_viva();
  return m != CORVIVA_DESLIGADA && m != CORVIVA_SIMPLES_CLARO;
}
int ajustes_cor_logo(void) { return lig(AJ_COR_LOGO); }
// Lida por todo desenho de painel/pilula/foco (uma comparacao): so o visual
// muda, nenhum layout, e desligada nada do desenho antigo e tocado.
static int glassEnvOpac, glassEnvFosco, glassEnvQual;
#ifdef NV_VIDRO_TESTE
// So nas capturas (tests/vidro_shots.sh): liga o vidro sem passar pelo arquivo.
int ajustes_vidro(void) { return 1; }
#else
int ajustes_vidro(void) {
  if (layout_tv_ativo())
    return valor[AJ_VIDRO] != 1 &&
           (glassEnvOpac || glassEnvFosco || glassEnvQual || !gpun_vidro_vetado()) && !SEGURO;
  return (lig(AJ_VIDRO) || (valor[AJ_VIDRO] == 2 && !gpun_vidro_vetado())) && !SEGURO;
}
int ajustes_fundo(void) {
#ifdef NV_TIZEN3_LITE
  return 0;  // No frost background in the experimental 2017 build.
#else
  int v = valor[AJ_FUNDO]; return v >= 0 && v < 3 ? v : 0;
#endif
}
int ajustes_vidro_contorno(void) {
  return lig(AJ_VIDRO_CONTORNO);
}
int ajustes_addons_do_principal(void) { return lig(AJ_ADDONS_PRINCIPAL); }
#endif
// #679: perfis secundarios recebem chaves locais dePerfil que ainda nao tinham gravado.
int ajustes_personalizacao_do_principal(void) { return lig(AJ_AJUSTES_DO_PRINCIPAL); }

// `v`/`tem` sao o que o arquivo do perfil DESTINO acabou de ler. Os valores
// do PRINCIPAL — inclusive a flag, que e PERFIL_LOCAL gravada no arquivo dele —
// sao lidos do disco (ou do valor[] quando o principal e o ativo e a memoria
// e a verdade). Ler o valor[] global aqui sem esse cuidado devolvia o padrao
// recem-posto por ajustes_perfil_padrao e a heranca nunca acontecia.
static int ajHerdaChaveLocal(int i) {
  // O consentimento para trocar o cartaz do addon e do proprio perfil.
  return i != AJ_AJUSTES_DO_PRINCIPAL && i != AJ_TMDB_POSTER && dePerfil(i) && somenteDesteAparelho(i);
}
static void ajustes_complementar_do_principal_marcar(int perfil, int *v, char *tem,
                                                     char *herdado, int *base) {
  int pri[AJ_N], i;
  char ptem[AJ_N];
  if (perfil <= 0 || perfil == perfis_principal()) return;
  memcpy(pri, valorPadrao, sizeof pri);
  memset(ptem, 0, sizeof ptem);
  if (perfis_principal() == perfis_ativo()) {
    memcpy(pri, valor, sizeof pri);
    memset(ptem, 1, sizeof ptem);
  } else if (!perfilLerVetor(perfis_principal(), pri, ptem)) return;
  { int priLig = ptem[AJ_AJUSTES_DO_PRINCIPAL] && pri[AJ_AJUSTES_DO_PRINCIPAL] == 0;
    int secLig = tem[AJ_AJUSTES_DO_PRINCIPAL] && v[AJ_AJUSTES_DO_PRINCIPAL] == 0;
    if (!priLig && !secLig) return; }
  for (i = 0; i < AJ_N; i++) {
    if (!ajHerdaChaveLocal(i)) continue;
    if (herdado && !herdado[i]) { herdado[i] = 1; if (base) base[i] = v[i]; }
    v[i] = pri[i]; tem[i] = 1;
  }
}
static void ajustes_complementar_do_principal(int perfil, int *v, char *tem) {
  ajustes_complementar_do_principal_marcar(perfil, v, tem, NULL, NULL);
}
static void ajustes_heranca_aplicar_ativo(void) {
  int hv[AJ_N], hb[AJ_N], i;
  char htem[AJ_N], hm[AJ_N];
  int perfil = perfis_ativo();
  if (perfil <= 0 || perfil == perfis_principal() || valor[AJ_AJUSTES_DO_PRINCIPAL] != 0) return;
  memcpy(hv, valor, sizeof hv);
  memset(htem, 1, sizeof htem);
  memset(hm, 0, sizeof hm);
  memset(hb, 0, sizeof hb);
  ajustes_complementar_do_principal_marcar(perfil, hv, htem, hm, hb);
  herdPerfil = perfil;
  for (i = 0; i < AJ_N; i++) {
    if (!hm[i]) continue;
    if (!herdado[i]) herdadoBase[i] = valor[i];
    herdado[i] = 1;
    valor[i] = hv[i];
  }
}
static void ajustes_heranca_restaurar_base(void) {
  int i;
  for (i = 0; i < AJ_N; i++)
    if (herdado[i]) valor[i] = herdadoBase[i];
  memset(herdado, 0, sizeof herdado);
  memset(herdadoBase, 0, sizeof herdadoBase);
}
int ajustes_foco_acento(void) { return 0; }
int ajustes_fundo_acento(void) { return lig(AJ_FUNDO_ACENTO); }
int ajustes_bib_fundo(void) { return valor[AJ_BIB_FUNDO] == 1 ? 1 : 0; }
void ajustes_foco_estilo_trocar(void) { ajustes_op_definir(AJ_FOCO_ESTILO, !ajustes_foco_estilo()); }
int ajustes_foco_estilo(void) { return valor[AJ_FOCO_ESTILO] == AJ_FOCO_DISCRETO ? AJ_FOCO_DISCRETO : AJ_FOCO_CLARO; }
int ajustes_foco_branco(void) { return ajustes_foco_estilo() == AJ_FOCO_CLARO; }
// CALIBRACAO (calibra.h). A prova vale na hora sem tocar no disco; so gravar escreve.
static int calLuz = -1, calTexto = -1;
static int nivel4(int v, int fabrica) { return v >= 0 && v <= 3 ? v : fabrica; }
int ajustes_luz_fundo(void) { return nivel4(calLuz >= 0 ? calLuz : valor[AJ_LUZ_FUNDO], 2); }
int ajustes_texto_brilho(void) { return nivel4(calTexto >= 0 ? calTexto : valor[AJ_TEXTO_BRILHO], 1); }
float ajustes_luz_fundo_k(int n) { static const float K[4] = { 0.25f, 0.52f, 0.86f, 1.0f }; return K[nivel4(n, 2)]; }
float ajustes_texto_brilho_k(int n) { static const float K[4] = { 0.94f, 1.0f, 1.11f, 1.22f }; return K[nivel4(n, 1)]; }
void ajustes_calibra_provar(int luz, int texto) { calLuz = luz; calTexto = texto; }
static int pediuCalibrar;
int ajustes_pediu_calibrar(void) { int v = pediuCalibrar; pediuCalibrar = 0; return v; }
int ajustes_fil_forma(void) { int v = valor[AJ_CARTAO_FORMA]; return v >= 0 && v <= 7 ? v : 0; }
int ajustes_cartao_acab(void) { int v = valor[AJ_CARTAO_ACAB]; return v >= 0 && v <= 2 ? v : 0; }
float ajustes_vidro_opacidade(void) {
  static const float F[] = { 0.60f, 0.70f, 0.78f, 0.86f, 0.92f };
  int v = valor[AJ_VIDRO_OPAC];
  if (layout_tv_ativo() && !glassEnvOpac) return 0.78f;
  return v >= 0 && v < 5 ? F[v] : 0.60f;
}
int ajustes_vidro_fosco(void) {
  if (layout_tv_ativo() && !glassEnvFosco) return !gpun_fosco_vetado();
  return valor[AJ_VIDRO_FOSCO] == 1 || (valor[AJ_VIDRO_FOSCO] == 2 && !gpun_fosco_vetado());
}
int ajustes_efeitos_automaticos(void) {
  if (layout_tv_ativo()) {
    int vauto = valor[AJ_VIDRO] != 1;
    int qauto = glassEnvQual ? (valor[AJ_VIDRO_QUALIDADE] == 0 && vauto) : vauto;
    int fauto = glassEnvFosco ? (valor[AJ_VIDRO_FOSCO] == 2) : vauto;
    return (qauto ? 1 : 0) | (fauto ? 2 : 0) |
           (valor[AJ_ANIM] == 2 ? 4 : 0) | (vauto ? 8 : 0);
  }
  return ((valor[AJ_VIDRO_QUALIDADE] == 0 && valor[AJ_VIDRO] != 1) ? 1 : 0) |
         (valor[AJ_VIDRO_FOSCO] == 2 ? 2 : 0) |
         (valor[AJ_ANIM] == 2 ? 4 : 0) | (valor[AJ_VIDRO] == 2 ? 8 : 0);
}
float ajustes_suavizar_degrades(void) { return valor[AJ_SUAVIZAR_DEGRADES] == 2 ? 0.0f : valor[AJ_SUAVIZAR_DEGRADES] == 1 ? 2.0f : 1.0f; }
int ajustes_vidro_qualidade(void) {
  if (layout_tv_ativo() && !glassEnvQual) return gpun_efeito_ativo(1) ? 3 : 0;
  return valor[AJ_VIDRO_QUALIDADE] == 1 ? 1 : valor[AJ_VIDRO_QUALIDADE] == 2 ? 2 : gpun_efeito_ativo(1) ? 3 : 0;
}   // 0 Automatica, 1 Desempenho, 2 Alta, 3 Automatica in the ladder's one-pass blur
// Capturas do teste do vidro: NUVIO_SHOT_VIDRO_OPAC=60|70|78|86|92 e
// NUVIO_SHOT_VIDRO_FOSCO=1 e NUVIO_SHOT_VIDRO_QUAL=0|1|2 (sem gravar nada). INTENCIONAL no release: so os
// tests/*_shot.c e ajustes_teste_ux_captura a chamam; nenhum caminho de src/ chega aqui na TV.
void ajustes_teste_vidro_env(void) {
  const char *o = getenv("NUVIO_SHOT_VIDRO_OPAC"), *f = getenv("NUVIO_SHOT_VIDRO_FOSCO"), *q = getenv("NUVIO_SHOT_VIDRO_QUAL");
  if (o && *o) { int n = atoi(o); glassEnvOpac = 1; valor[AJ_VIDRO_OPAC] = n <= 60 ? 0 : n <= 70 ? 1 : n <= 78 ? 2 : n <= 86 ? 3 : 4; }
  if (f && *f) { glassEnvFosco = 1; valor[AJ_VIDRO_FOSCO] = atoi(f) ? 1 : 0; }
  if (q && *q) { glassEnvQual = 1; valor[AJ_VIDRO_QUALIDADE] = atoi(q) == 1 ? 1 : atoi(q) == 2 ? 2 : 0; }   // 0 Auto, 1 Desempenho, 2 Alta
  if ((o && *o) || (f && *f) || (q && *q)) valor[AJ_VIDRO] = layout_tv_ativo() ? 2 : 0;   // o teste e do vidro: liga
}
int ajustes_relogio_ligado(void) { return lig(AJ_RELOGIO); }
int ajustes_relogio_pos(void) { return valor[AJ_RELOGIO_POS]; }
int ajustes_classif_player(void) { return lig(AJ_PLR_CLASSIF); }
int ajustes_relogio_negrito(void) { return valor[AJ_RELOGIO_PESO] == 1; }
int ajustes_relogio_12h(void) { return valor[AJ_RELOGIO_12H] == 1; }
// GB da faixa de tamanho da escolha automatica; 0 = "Sem limite".
int ajustes_tamanho_max_gb(void) { int v = valor[AJ_TAM_MAX]; return v < 0 || v >= (int)(sizeof TAMANHO_GB / sizeof *TAMANHO_GB) ? 0 : TAMANHO_GB[v]; }
int ajustes_tamanho_min_gb(void) { int v = valor[AJ_TAM_MIN]; return v < 0 || v >= (int)(sizeof TAMANHO_GB / sizeof *TAMANHO_GB) ? 0 : TAMANHO_GB[v]; }
static float tamanhoUiAutomatico(void) {
  static float factor;
  if (!factor) {
    const char *env = getenv("NUVIO_PANEL_INCHES");
    float inches = env ? (float)atof(env) : 0;
    if (!inches) inches = ui_size_model(getenv("NUVIO_TV_MODEL"));
#ifdef NV_WEBOS
    if (!inches) {
      char line[256], model[64];
      avisos_tv_linha(line, sizeof line, model, sizeof model);
      inches = ui_size_model(model);
    }
#endif
    if (!isfinite(inches) || inches < 20 || inches > 120) inches = 0;
    factor = ui_size_inches(inches);
    printf("[ui] tamanho automatico: %.0f\" -> %.0f%%\n", inches, factor * 100);
  }
  return factor;
}
int ajustes_sinopse_tamanho(void) { return valor[AJ_HERO_SINOPSE_TAM] == 1; }
int ajustes_colecao_exibicao(void) {
  int v = valor[AJ_COLECAO_EXIBICAO];
  return v >= VT_LAY_AUTO && v < VT_LAY_N ? v : VT_LAY_AUTO;
}
static int notaFontes[EX_NFONTES] = { -1 };
int ajustes_nota_fonte(int pos) {
  if (pos < 0 || pos >= EX_NFONTES) return -1;
  return notaFontes[0] < 0 ? nf_na_posicao_ord(pos, valor[AJ_NT_ORDEM] == 1) : notaFontes[pos];
}
int ajustes_det_espaco(void) { int v = valor[AJ_DET_ESPACO]; return v >= 0 && v <= 2 ? v : 1; }
// SEM ESCALA DA TELA INTEIRA (dono, 14/12/2026): fator fracionario redimensionava
// tudo e deixava bordas e imagens serrilhadas. O TAMANHO DA INTERFACE voltou em
// 30/12/2026 por outro caminho: nada e ampliado; a letra pequena troca de corpo,
// sempre inteiro (ui_size_degrau), e cartoes, botoes e fios ficam no pixel de 100%.
//   Automatico  115% ate 43", pelo tamanho que a TV informa; sem ele, 100%
//   100%        o tamanho da prancha
//   90%         tudo menor, cartaz incluido, para quem ve de perto: as telas refluem
//               numa area de 2133x1200, a letra sai em corpo inteiro e a borda parada
//               cai no pixel (gfx.c, encaixarParado). Nada e reduzido depois de pronto.
//   115%        a letra maior em qualquer TV. No TPK amplia tambem os Ajustes, os
//               menus e o player (#1340), que ja refluem na tela virtual.
// A Escala do texto antiga segue fora: ajustes_escala_texto so leva o 90%.
#define TAMANHO_UI_VERSAO 2
#define TAMANHO_UI_90 6
// O indice que vale. Antes da versao 2 so o 115% do TPK (versao 1) foi escolha
// feita com a opcao na tela; o resto era sobra dos fatores antigos.
static int tamanhoUiModoDe(int versao, int v) {
  if (versao < TAMANHO_UI_VERSAO) {
#ifdef NV_TPK
    if (versao == 1 && v == 7) return 7;
#endif
    return UI_SIZE_AUTO;
  }
  return v == 0 || v == TAMANHO_UI_90 || v == 7 ? v : UI_SIZE_AUTO;
}
static int tamanhoUiModo(void) { return tamanhoUiModoDe(tamanhoUiVersao, valor[AJ_TAMANHO_UI]); }
float ajustes_escala_texto(void) {
  return layout_tv_ativo() && tamanhoUiModo() == TAMANHO_UI_90 ? 0.9f : 1.0f;
}
float ajustes_tamanho_ui(void) {
#ifdef NV_TPK
  return tamanhoUiModo() == 7 ? 1.15f : 1.0f;
#else
  return 1.0f;
#endif
}
float ajustes_degrau_texto(void) {
  if (!layout_tv_ativo()) return 1.0f;   // celular e computador tem a densidade deles
  return ui_size_choice(tamanhoUiModo(), tamanhoUiAutomatico());
}
static void tamanhoUiAplicar(void) {
  gfx_escala_ui_definir(ajustes_tamanho_ui());
  gfx_escala_txt_definir(ajustes_escala_texto());
  txt_degrau_definir(ajustes_degrau_texto());
}
static void tamanhoUiMigrar(void) {
  valor[AJ_TAMANHO_UI] = tamanhoUiModo();
  tamanhoUiVersao = TAMANHO_UI_VERSAO;
}
#ifdef AJUSTES_TESTE
static int ajEscalaTestePct;
void ajustes_teste_escala(int percentual) {
  ajEscalaTestePct = percentual == 80 || percentual == 90 || percentual == 100 ? percentual : 0;
}
#endif
#ifdef AJUSTES_TESTE
// #339: as capturas e os testes escolhem o arranjo sem gravar arquivo.
void ajustes_teste_layout(int lista) { valor[AJ_LAYOUT_AJUSTES] = lista ? 1 : 0; }
#endif
static float ajEscalaBase(void) {
  static const float F[] = { 0.8f, 0.9f, 1.0f };
  int v = valor[AJ_TAMANHO_AJUSTES];
#ifdef AJUSTES_TESTE
  if (ajEscalaTestePct) return ajEscalaTestePct / 100.0f;
#endif
  // Sem escala de usuario (dono, 14/12/2026): o painel de Ajustes fica a 100%.
  (void)F; (void)v;
  return 1.0f;
}
float ajustes_tamanho_ajustes(void) {
  float s = ajEscalaBase() * gfx_escala_txt();
#ifdef NV_TPK
  s *= gfx_escala_ui_base();   // #1340: a legibilidade do TPK cobre os Ajustes
#endif
  if (layout_desktop_ativo()) s *= NV_DESKTOP_AJUSTES_DENSIDADE;   // pointer density: Mac-sized rows, not 10-foot
  return ajRetrato() ? s * 1.25f : s;
}
// The phone always uses List. Keep the stored TV preference unchanged.
static int ajLayoutSelecionavel(void) { return !telefoneui_ativo(); }
#ifdef NV_DESKTOP_UI
#include "ajustes_desktop.inc"
#endif
static int ajVidroTvModo(void) { return layout_tv_ativo(); }
static int nValores(int op);
static int nOpcoesLista(int op) {
  if (op == AJ_TAMANHO_UI) return 4;   // Automatico, 90%, 100%, 115%
  return (op == AJ_VIDRO && ajVidroTvModo()) ? 2 : nValores(op);
}
static int ajOpcoesListaVal(int op, int idx) {
  if (op == AJ_TAMANHO_UI) return idx == 1 ? TAMANHO_UI_90 : idx == 2 ? 0 : idx == 3 ? 7 : UI_SIZE_AUTO;
  return (op == AJ_VIDRO && ajVidroTvModo()) ? (idx == 1 ? 1 : 2) : idx;
}
static int ajOpcoesListaIdx(int op, int v) {
  if (op == AJ_TAMANHO_UI) return v == TAMANHO_UI_90 ? 1 : v == 0 ? 2 : v == 7 ? 3 : 0;
  return (op == AJ_VIDRO && ajVidroTvModo()) ? (v == 1 ? 1 : 0) : v;
}
static int ajOpcaoDisponivel(int op) {
  if (op == AJ_HOME_RTL || op == AJ_PLR_BOTOES_LADO || op == AJ_PLR_INFO_POS) return layout_tv_ativo();
  if (op == AJ_MENU_ESPORTES && foraDestaPlataforma(op)) return 0;
#ifdef NV_DESKTOP_UI
  if (ajDesktopOculta(op)) return 0;
#endif
  if (layout_tv_ativo() &&
      (op == AJ_VIDRO_OPAC || op == AJ_VIDRO_FOSCO ||
       op == AJ_VIDRO_QUALIDADE || op == AJ_BORDA_FOCO))
    return 0;
  // These controls use active-profile stores rather than the edited value array.
  if (edPerfil && (ajFalhaBackend(op) || op == AJ_PROVEDORES_ESCOPO || op == AJ_FILTROS_FONTES ||
                   op == AJ_FALHA_PROVEDOR_ORDEM || op == AJ_FALHA_ADDON_ORDEM ||
                   ajLegendaPrincipal(op) || op == AJ_LEG1_RESTAURAR ||
                   op == AJ_FONTE_ORDEM || op == AJ_FONTE_ADDONS_PERM ||
                   op == AJ_FONTE_PLUGINS_PERM || op == AJ_FONTE_REGEX_PADRAO ||
                   op == AJ_FONTE_REGEX_MODELO || op == AJ_ENQUETES ||
                   op == AJ_PERFIL_PESQ || op == AJ_PERFIL_EDITAR || op == AJ_PERFIL_INFANTIL ||
                   op == AJ_TRAKT || op == AJ_SIMKL || op == AJ_DISCORD || op == AJ_SAIR)) return 0;
  if (op == AJ_AMPLIAR_UI)
    return painel4k() && !telefoneui_ativo();
  // Sessao: needs the LAN phone server (none on the .wgt, as in celular.c),
  // and is one room, not a per-profile value.
#if defined(__EMSCRIPTEN__) || defined(_WIN32)
  if (op == AJ_SESSAO_SALA || op == AJ_CASA_USAR || op == AJ_CASA_AJUDAR) return 0;
#endif
#if defined(__EMSCRIPTEN__) || defined(_WIN32)
  if (op == AJ_TIMESHIFT_LOCAL) return 0;
#endif
#if defined(__EMSCRIPTEN__) || defined(NV_DESKTOP_MPV)
  if (op == AJ_LIVETV_TURBO) return 0;   // no PC o turbo ja vem ligado
#endif
  if (op == AJ_SESSAO_SALA || op == AJ_CEL_CONECTAR) return !edPerfil;
  if (op == AJ_TAILNET) return !edPerfil && tnHa();
  if (op == AJ_EQUIPAMENTOS) return !edPerfil;
#ifdef __EMSCRIPTEN__
  if (op == AJ_ARMAZENAMENTO || (op >= AJ_GRAV_LUGAR && op <= AJ_COPIA_TRAZER)) return 0;   // no .wgt nao ha disco do app para medir
#else
  if (op == AJ_ARMAZENAMENTO || op == AJ_CACHE_AUTO || op == AJ_COPIA_AJUSTES || op == AJ_COPIA_TRAZER) return !edPerfil;
  if (op == AJ_GRAV_LUGAR) return !edPerfil && dvrSmbSuportado();
#endif
  if (op == AJ_MENU_ESPORTES && !layout_modo_mobile() && !layout_desktop_ativo()) return 0;
  if ((op == AJ_PECA || op == AJ_PECA_PAREAR) && !pecatv_disponivel()) return 0;
  if (op == AJ_PECA_PAREAR && valor[AJ_PECA] != 0) return 0;
  if (op == AJ_ARTE_TOM) return valor[AJ_TEMA] == AJ_TEMA_DINAMICA;
  // Only the selected account's fields are editable. Adding another account
  // never overwrites the credentials of the first one.
  int tipo=0; IptvConta c;
  if(op==AJ_XTREAM_SERVIDOR || op==AJ_XTREAM_USUARIO || op==AJ_XTREAM_SENHA || op==AJ_XTREAM_CONTA)tipo=IPTV_XTREAM;
  if(op==AJ_M3U_URL || op==AJ_M3U_EPG)tipo=IPTV_M3U;
  if(op==AJ_STALKER_PORTAL || op==AJ_STALKER_MAC)tipo=IPTV_STALKER;
  if(tipo)return ajIptvFormPagina() && iptvForm.nova ? iptvForm.tipo==tipo : iptv_conta_selecionada(&c) && c.tipo==tipo;
  if(op==AJ_XTREAM_LIMPAR || op==AJ_M3U_LIMPAR || op==AJ_STALKER_LIMPAR)return 0;
  if(op==AJ_IPTV_CONTA || op==AJ_IPTV_NOME || op==AJ_IPTV_ATIVA || op==AJ_IPTV_REMOVER)return (ajIptvFormPagina() && iptvForm.nova) || iptv_contas(NULL,0)>0;
  if(ajIptvAdicionar(op))return iptv_contas(NULL,0)<IPTV_MAX_CONTAS;
  if(ajIptvGerenciador(op))return 1;
  if(op==AJ_IPTV_ORDEM)return iptv_contas(NULL,0)>0;
  if (op == AJ_FALHA_ADDON_LIMITE) return faAddonEditar[0] != 0;
  if (op == AJ_KIT_HOME_REMOVER) return !edPerfil && homekit_tem();
  if (op == AJ_HDR_INTERFACE) return 0;
  if ((op == AJ_AMPLIACAO_ALGO || op == AJ_AMPLIACAO_NITIDEZ) && !ajOpcaoDisponivel(AJ_AMPLIAR_UI)) return 0;
  if (op == AJ_LEG_ASS_PESO && !AJ_ASS_PESO_AQUI) return 0;   // .tpk/.tpk40, sem libass: ver AJ_ASS_PESO_AQUI
#if !defined(NV_ANDROID) && !defined(NV_TPK) && !defined(NV_WEBOS)
  if (op == AJ_MINIATURA_RES) return 0;
#endif
#ifndef NV_ANDROID
#ifndef AJUSTES_TESTE
  if (op == AJ_FONTE_PRECARREGAR || op == AJ_TUNNELING || op == AJ_AFR || op == AJ_BARRAS_PRETAS) return 0;
#endif
#endif
#if defined(NV_ANDROID) && !defined(AJUSTES_TESTE)
  if (op == AJ_AFR && telefoneui_ativo()) return 0;
#endif
#ifndef NV_TOUCH_UI
  if (op == AJ_INTERFACE_MODO) return 0;
#endif
  if (op == AJ_SENSE_BYOK_PROVEDOR || op == AJ_SENSE_BYOK_CHAVE || op == AJ_SENSE_BYOK_APAGAR)
    return (sensebyok_disponivel && sensebyok_disponivel()) ? 1 : 0;
  return op != AJ_LAYOUT_AJUSTES || ajLayoutSelecionavel();
}
int ajustes_layout_lista(void) { return !ajLayoutSelecionavel() || valor[AJ_LAYOUT_AJUSTES] == 1; }
int ajustes_esconder_logo_trailer(void) { return lig(AJ_LOGO_TRAILER); }
int ajustes_audio_original(void) { return lig(AJ_AUD_ORIGINAL); }
int ajustes_audio_normalizar(void) { return lig(AJ_AUDIO_NORMALIZAR); }
int ajustes_legenda_estilo_ligado(void) { return lig(AJ_LEG_ESTILO_LIGADO); }
static void ajPenFeaturesApply(void) {
  debrid_habilitar(lig(AJ_DEBRID_LIGADO));addons_habilitar(lig(AJ_ADDONS_LIGADO));
}
int ajustes_audio_offset_ms(void) { return audsync_offset_ms(valor[AJ_AUDIO_OFFSET]); }
#ifdef NV_TPK
void ajustes_audio_offset_definir(int ms) {
  int n = audsync_offset_ms(ms);
  if (valor[AJ_AUDIO_OFFSET] != n) {
    valor[AJ_AUDIO_OFFSET] = n;
    AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
  }
}
#endif
int ajustes_legenda_sync_auto(void) { return lig(AJ_LEG_SYNC_AUTO); }
int ajustes_tb_pro(void) { return debrid_tb_plano() == 2; }
int ajustes_leg_queimar(void) {
#ifdef NV_TPK
  return lig(AJ_LEG_QUEIMAR) && ajustes_tb_pro();
#else
  return 0;
#endif
}
// Generic read/step of a setting by op (the Style column's Second rows):
// the same effect as Left/Right in Settings, saved and applied live.
static const char *rotuloOpcao(int op);
static int passoAdiante(int op, int dir);
static int definirValorDireto(int op, int novo);
const char *ajustes_op_rotulo(int op) { return op >= 0 && op < AJ_N ? rotuloOpcao(op) : ""; }
const char *ajustes_op_texto(int op) { return op >= 0 && op < AJ_N ? textoValor(op) : ""; }
int ajustes_op_indice(int op) { return op >= 0 && op < AJ_N ? valor[op] : 0; }
int ajustes_op_definir(int op, int v) { return op >= 0 && op < AJ_N ? definirValorDireto(op, v) : 0; }
int ajustes_op_n(int op) { return op >= 0 && op < AJ_N ? nValores(op) : 0; }
int ajustes_op_passo(int op, int dir) { return op >= 0 && op < AJ_N ? definirValorDireto(op, passoAdiante(op, dir < 0 ? -1 : 1)) : 0; }
int ajustes_leg2_op(int campo) {
  static const int OP[AJ2_N] = {
    [AJ2_TAMANHO] = AJ_LEG2_TAMANHO, [AJ2_FONTE] = AJ_LEG2_FONTE, [AJ2_COR] = AJ_LEG2_COR,
    [AJ2_OPACIDADE] = AJ_LEG2_OPACIDADE, [AJ2_FUNDO] = AJ_LEG2_FUNDO, [AJ2_POSICAO] = AJ_LEG2_POSICAO,
    [AJ2_LUGAR] = AJ_LEG2_POS, [AJ2_BORDA] = AJ_LEG2_BORDA, [AJ2_COR_BORDA] = AJ_LEG2_COR_BORDA,
    [AJ2_NEGRITO] = AJ_LEG2_NEGRITO };
  return campo >= 0 && campo < AJ2_N ? OP[campo] : -1;
}
void ajustes_leg2_restaurar(void) {
  int i;
  for (i = 0; i < AJ2_N; i++) { int op = ajustes_leg2_op(i); if (op >= 0) valor[op] = valorPadrao[op]; }
  gravar();
}
int ajustes_teclado_android(void) { int v = valor[AJ_TECLADO_ANDROID]; return v < 0 || v > 2 ? 0 : v; }   // 0 auto, 1 do app, 2 do Android
int ajustes_peca(void) { return valor[AJ_PECA] == 0; }
int ajustes_mic_busca(void) { return valor[AJ_MIC_BUSCA]; }   // 0 auto, 1 ligado, 2 desligado
int ajustes_trailer_zoom_tpk(void) { return lig(AJ_TRAILER_ZOOM_TPK); }   // 1 = Ligado
#ifdef NV_ANDROID
int ajustes_legenda_sync_audio(void) { return lig(AJ_LEG_SYNC_AUDIO); }
int ajustes_legenda_sync_audio_movel(void) { return lig(AJ_LEG_SYNC_AUDIO_MOVEL); }
#else
int ajustes_legenda_sync_audio(void) { return 0; }   // escondida fora do Android
int ajustes_legenda_sync_audio_movel(void) { return 0; }
#endif
int ajustes_legenda_forcada_auto(void) { return lig(AJ_LEG_FORCADA); }   // #287, padrao Ligado
int ajustes_abrir_tocando(void) { return lig(AJ_ABRIR_TOCANDO); }   // padrao Desligado
int ajustes_legenda_evitar_sdh(void) { return lig(AJ_LEG_EVITAR_SDH); }   // #743, padrao Desligado
int ajustes_legenda_temporaria(void) { return lig(AJ_LEG_TEMPORARIA); }   // legtemp.h, padrao Ligado
int ajustes_legenda_ass_peso(void) {   // ASSPESO_*; onde o ajuste nao existe, sempre Automatico
  int v = valor[AJ_LEG_ASS_PESO];
  return !AJ_ASS_PESO_AQUI || v < 0 || v > 2 ? 0 : v;
}
// Motor novo de legendas ASS do .tpk (assperf.h): 1 = ligado (padrao), 0 = o
// motor de antes de 23/10. Lido pelo ass_novo_ligado via ass_novo_registrar.
// A thread de render NAO le valor[]: ela recebe este ESPELHO, publicado com
// store/load atomicos pela thread principal em cada escrita da chave (a troca
// em definirValorDireto e a releitura do arquivo em ajustes_dir). Ler valor[op]
// direto aqui concorria com a gravacao da confirmacao (TSan).
static int assMotorEspelho = 1;
static void assMotorPublicar(void) {
  __atomic_store_n(&assMotorEspelho, lig(AJ_ASS_MOTOR), __ATOMIC_RELEASE);
}
int ajustes_ass_motor(void) { return __atomic_load_n(&assMotorEspelho, __ATOMIC_ACQUIRE); }
static void farolAvisosPublicar(void) {
  if (farolilha_definir_ativo) farolilha_definir_ativo(ajustes_farol_avisos());
}
static void dormiuPublicar(void) {
  if (dormiu_definir_ativo) dormiu_definir_ativo(ajustes_dormiu());
}
static void farolGostoEspelhar(void) {
  valor[AJ_FAROL_RECOMENDAR] = farolsinal_recomendar() ? 0 : 1;
  valor[AJ_FAROL_LLM_SO_ESTA_TV] = (farolgostoui_llm_ativo && farolgostoui_llm_ativo()) ? 1 : 0;
}
static void byokEspelhar(void) {
  valor[AJ_SENSE_BYOK_PROVEDOR] = sensebyok_provedor ? (int)sensebyok_provedor() : 0;
}
int ajustes_farol_avisos(void) { return valor[AJ_FAROL_AVISOS] != 0; }
int ajustes_segurar_ilha(void) { return valor[AJ_SENSE_SEGURAR_ILHA] != 0 ? 1 : 0; }
void ajustes_farol_avisos_definir(int ligado) {
  int v = ligado ? 1 : 0;
  if (valor[AJ_FAROL_AVISOS] != v) {
    valor[AJ_FAROL_AVISOS] = v;
    AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
  }
  farolAvisosPublicar();
}
int ajustes_farol_recomendar(void) {
  return farolsinal_recomendar();
}
void ajustes_farol_recomendar_definir(int ligado) {
  if (perfil_ajustes_travados(perfis_ativo())) { farolGostoEspelhar(); return; }
  farol_recomendar_definir(ligado ? 1 : 0, NULL);
  farolGostoEspelhar();
}
int ajustes_farol_llm_ativo(void) {
  return farolgostoui_llm_ativo ? farolgostoui_llm_ativo() : 0;
}
// #338: -1 = lembrar o ultimo tamanho; 0..2 = Completo, Compacto, Minimo.
int ajustes_estat_tamanho(void) {
  int v = valor[AJ_ESTAT_TAMANHO];
  return v >= 1 && v <= 3 ? v - 1 : -1;
}
// 0 = Direita (padrao), 1 = Esquerda.
int ajustes_estat_lado(void) { return valor[AJ_ESTAT_LADO] == 1; }
void ajustes_definir_estat_lado(int esquerda) {
  int v = esquerda ? 1 : 0;
  if (valor[AJ_ESTAT_LADO] == v) return;
  valor[AJ_ESTAT_LADO] = v;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
// #205: PLAYER EXTERNO ESCOLHIDO. "Player" (filmes e series) e "Player para
// anime" valem: 0 Interno, 1 Externo (seletor do sistema), 2 Perguntar sempre,
// 3+i o app i da lista dos instalados. No anime o 0 e "Igual ao Player" e o resto
// vem deslocado em 1. O indice de uma lista de apps nao e estavel (instala-se e
// desinstala-se), entao o que vale e o PACOTE, em player-externo.txt (linha 1 filmes,
// linha 2 anime); o numero em ajustes.txt e so o espelho dele (ppReconciliar).
static char ppPkg[2][96];
static int ppN(void) {
#ifdef NV_ANDROID
  return extplayer_n_apps();
#else
  return 0;
#endif
}
static int ppBase(int op) { return op == AJ_PLAYER_ANIME ? 1 : 0; }
static const char *ppNome(int op, int v) {
  int b = v - ppBase(op);
  if (op == AJ_PLAYER_ANIME && v == 0) return "Igual ao Player";
  if (b >= 0 && b < 3) return V_PLAYER_EXTERNO[b];
#ifdef NV_ANDROID
  if (b >= 3 && b - 3 < ppN()) return extplayer_app_nome(b - 3);
#endif
  return "";
}
static void ppGravar(void) {
  char t[2 * 96 + 4];
  snprintf(t, sizeof t, "%s\n%s\n", ppPkg[0], ppPkg[1]);
  dados_gravar("player-externo.txt", t);
}
static void ppCarregar(void) {
  char *t = dados_ler("player-externo.txt"), *q;
  int i;
  ppPkg[0][0] = ppPkg[1][0] = 0;
#ifdef NV_ANDROID
  extplayer_atualizar_apps();
#endif
  for (i = 0, q = t; q && i < 2; i++) {
    size_t n = strcspn(q, "\r\n");
    if (n < sizeof ppPkg[i]) { memcpy(ppPkg[i], q, n); ppPkg[i][n] = 0; }
    q += n; q += strspn(q, "\r\n");
  }
  free(t);
}
// Alinha o valor mostrado com o pacote guardado. Pacote que sumiu da lista
// (app desinstalado) cai em "Perguntar sempre", com log.
static void ppReconciliar(void) {
  int k, i, mudou = 0;
  for (k = 0; k < 2; k++) {
    int op = k ? AJ_PLAYER_ANIME : AJ_PLAYER_EXTERNO, b = ppBase(op), achou = -1;
    for (i = 0; ppPkg[k][0] && i < ppN(); i++)
#ifdef NV_ANDROID
      if (!strcmp(extplayer_app_pkg(i), ppPkg[k])) achou = i;
#else
      ;
#endif
    if (achou >= 0) valor[op] = b + 3 + achou;
    else {
      if (ppPkg[k][0]) {
        printf("[ajustes] player externo %s nao esta instalado; perguntando\n", ppPkg[k]);
        ppPkg[k][0] = 0; mudou = 1;
        valor[op] = b + 2;
      } else if (valor[op] >= b + 3) valor[op] = b + 2;
    }
  }
  if (mudou) ppGravar();
}
int ajustes_player_externo(int anime) {
#ifdef NV_ANDROID
  int op = anime ? AJ_PLAYER_ANIME : AJ_PLAYER_EXTERNO, v = valor[op];
  if (anime) { if (v <= 0) return -1; v--; }
  return v >= 0 ? (v > 3 ? 3 : v) : 0;
#else
  return anime ? -1 : 0;
#endif
}
const char *ajustes_player_pacote(int anime) { return ppPkg[anime ? 1 : 0]; }
int ajustes_buffer_preset(void) {
  int v = valor[AJ_BUFFER];
  v = v >= 0 && v < 4 ? v : 0;
  // Farol (#34): "Buffer maior" so desta reproducao = o degrau de 256 MiB, que
  // cacheboost_buffer_mb ainda reduz pela RAM livre. O gravado nao muda.
  return ajustes_farol_buffer_maior_ativo() ? 3 : v;
}
static int bufferConexoes(int op, int padrao) { return valor[op] >= 0 && valor[op] < 4 ? valor[op] + 1 : padrao; }
int ajustes_buffer_native_connections(void) { return bufferConexoes(AJ_BUFFER_NATIVE_CONNECTIONS, 1); }
int ajustes_buffer_conversion_connections(void) { return bufferConexoes(AJ_BUFFER_CONVERSION_CONNECTIONS, 1); }
int ajustes_buffer_dados(void) { return lig(AJ_BUFFER_DADOS); }
int ajustes_ram_overlay(void)  { return lig(AJ_RAM_OVERLAY); }
int ajustes_ram_verde(void)    { return lig(AJ_RAM_VERDE); }
int ajustes_buffer_ram_reduz(void) { return lig(AJ_BUFFER_RAM_REDUZ); }
int ajustes_ram_overlay_alternar(void) {
  int antes = valor[AJ_RAM_OVERLAY]; valor[AJ_RAM_OVERLAY] = !antes;
  if (gravar()) return 1;
  valor[AJ_RAM_OVERLAY] = antes; return 0;
}
int ajustes_fonte_idioma_audio(void) { return valor[AJ_FONTE_IDIOMA_AUDIO] == 0; }
int ajustes_modo_noite(void) { int v = valor[AJ_MODO_NOITE]; return v > 0 && v < 3 ? v : 0; }
void ajustes_modo_noite_definir(int nivel) {
  int n = nivel <= 0 ? 0 : modonoite_capacidade() == MN_CAP_ESTEREO ? 1 : nivel > 2 ? 2 : nivel;
  if (valor[AJ_MODO_NOITE] != n) {
    valor[AJ_MODO_NOITE] = n;
    AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
  }
  modonoite_armar(valor[AJ_MODO_NOITE]);
}
int ajustes_cache_seek_mb(void) {
  static const int MB[] = { 0, 256, 512, 1024 };
  int v = valor[AJ_CACHE_SEEK];
  return cacheSeekExiste() && v >= 0 && v < 4 ? MB[v] : 0;
}
int ajustes_icone_app(void) { return valor[AJ_ICONE_APP]; }
int ajustes_logo_app(void) { int v = valor[AJ_LOGO_APP]; return v < 0 || v > 1 ? 0 : v; }
int ajustes_abertura(void) { int v = valor[AJ_ABERTURA]; return v < 0 || v > 2 ? 0 : v; }
// R4: estilo proprio da segunda legenda. -1 / 0 = segue a principal.
int ajustes_legendas_todas(void) { return valor[AJ_LEG_MOSTRAR] == 1; }
int ajustes_abertura_detalhada(void) { return valor[AJ_TELA_ABERTURA] == 1; }
int ajustes_abertura_addon(void) { return lig(AJ_ABERTURA_ADDON); }
int ajustes_abertura_fundo(void) {   // #508: 0 = off, 1 = sharp, 2 = blurred
  int v = valor[AJ_ABERTURA_FUNDO]; return v >= 0 && v <= 2 ? v : 1; }
int ajustes_palco_fundo(void) { return valor[AJ_PALCO_FUNDO]; }
const char *ajustes_palco_fundo_rotulo(int modo) {
  return V_PALCO_FUNDO[modo >= 0 && modo < PALCO_N ? modo : 0];
}
int ajustes_titulo_fil(void) { int v = valor[AJ_TITULO_FIL]; return v >= 0 && v <= 3 ? v : 0; }
int ajustes_abertura_estilo(void) { return valor[AJ_ABERTURA_ESTILO] == 1; }   // 0 Centro (A3), 1 Canto (B3)
int ajustes_menu_cartaz_simples(void) { return valor[AJ_MENU_CARTAZ] == 1; }
int ajustes_fundo_din(void) { int v = valor[AJ_FUNDO_DIN]; return v >= 0 && v <= 4 ? v : 4; }
void ajustes_fundo_din_cor(float rgb[3]) {
  int v = valor[AJ_FUNDO_DIN_COR];
  if (v < 0 || v >= FUNDO_DIN_N_COR) v = FUNDO_DIN_COR_PADRAO;   // arquivo de outra versao
  corDeHex(TEMA_ACENTO[FUNDO_DIN_TEMA[v]].fill, &rgb[0], &rgb[1], &rgb[2]);
}
int ajustes_mural_titulos(void) { return lig(AJ_MURAL_TITULOS); }
int ajustes_ep_tamanho(void) { int v = valor[AJ_EP_TAMANHO]; return v >= 0 && v <= 2 ? v : 1; }
int ajustes_leg2_junto(void) { return valor[AJ_LEG2_POSICAO] == 0 && valor[AJ_LEG2_POS] == 1; }
int ajustes_leg2_tamanho(void) {
  int v = valor[AJ_LEG2_TAMANHO];
  return v >= 1 && v <= 26 ? TXT_LEG_PCT_MIN + (v - 1) * 10 : 0;
}
int ajustes_leg2_cor(void) { int v = valor[AJ_LEG2_COR]; return v >= 1 && v <= 6 ? v - 1 : -1; }
int ajustes_leg2_fundo(void) { int v = valor[AJ_LEG2_FUNDO]; return v >= 1 && v <= 5 ? v - 1 : -1; }
int ajustes_leg2_borda(void) { int v = valor[AJ_LEG2_BORDA]; return v >= 1 && v <= 3 ? v - 1 : -1; }
// #475: cor do contorno e da sombra da legenda; 0 = preto, como sempre foi.
void ajustes_leg_contorno_rgb(int *r, int *g, int *b) {
  static const unsigned char c[][3] = { {0,0,0}, {255,255,255}, {128,128,128}, {255,222,48},
                                        {64,224,112}, {78,156,255}, {255,80,80} };
  int v = valor[AJ_LEG_CONTORNO_COR];
  if (v < 0 || v >= (int)(sizeof c / sizeof *c)) v = 0;
  *r = c[v][0]; *g = c[v][1]; *b = c[v][2];
}
// Only an unset player border inherits the legacy outline colour.
// Explicit Black (0), including secondary overrides, stays Black.
unsigned ajustes_leg_borda_rgb(int corBorda) {
  int r, g, b;
  if (corBorda >= 0) return video_legenda_borda_rgb(corBorda);
  ajustes_leg_contorno_rgb(&r, &g, &b);
  return (unsigned)(r << 16 | g << 8 | b);
}
int ajustes_leg2_posicao(void) { int v = valor[AJ_LEG2_POSICAO]; return v >= 1 && v <= 8 ? v - 1 : -1; }
int ajustes_leg2_atraso(void) { return valor[AJ_LEG2_ATRASO]; }
int ajustes_leg2_definir_atraso(int ms) {
  int antes = valor[AJ_LEG2_ATRASO];
  ms = ms < -LEG_ATRASO_MANUAL_MAX ? -LEG_ATRASO_MANUAL_MAX : ms > LEG_ATRASO_MANUAL_MAX ? LEG_ATRASO_MANUAL_MAX : ms;
  if (antes == ms) return 1;
  valor[AJ_LEG2_ATRASO] = ms;
  if (!gravar()) { valor[AJ_LEG2_ATRASO] = antes; return 0; }
  return 1;
}
int ajustes_leg2_fonte_principal(void) { return valor[AJ_LEG2_FONTE] == 0; }
void ajustes_leg2_estilo(const VideoLegendaEstilo *principal, VideoLegendaEstilo *out) {
  if (!principal || !out) return;
  *out = *principal;
  int pct = ajustes_leg2_tamanho(), c = ajustes_leg2_cor(), f = ajustes_leg2_fundo(), b = ajustes_leg2_borda();
  out->tamanho = pct > 0 ? pct : principal->tamanho * 9 / 10;
  if (out->tamanho < TXT_LEG_PCT_MIN) out->tamanho = TXT_LEG_PCT_MIN;
  if (out->tamanho > TXT_LEG_PCT_MAX) out->tamanho = TXT_LEG_PCT_MAX;
  out->tamanho = out->tamanho / 10 * 10;
  if (c >= 0) out->cor = c;
  if (f >= 0) out->fundo = f;
  if (b >= 0) out->borda = b;
  if (valor[AJ_LEG2_FONTE] > 0) out->familia = valor[AJ_LEG2_FONTE] - 1;
  if (valor[AJ_LEG2_OPACIDADE] > 0)
    out->opacidade = leg_opacidade_do_indice(valor[AJ_LEG2_OPACIDADE] - 1);
  if (valor[AJ_LEG2_NEGRITO] > 0) out->negrito = valor[AJ_LEG2_NEGRITO] == 1;
  if (valor[AJ_LEG2_COR_BORDA] > 0) out->corBorda = valor[AJ_LEG2_COR_BORDA] - 1;
  if (ajustes_leg2_posicao() >= 0) out->posicao = ajustes_leg2_posicao();
  out->atrasoMs = ajustes_leg2_atraso();
}

int ajustes_saida_player_home(void) { return lig(AJ_RELOGIO) && valor[AJ_SAIDA_PLAYER] == 0; }
int ajustes_manter_video(void) { return ajustes_saida_player_home() && lig(AJ_MANTER_VIDEO) && !SEGURO; }
int ajustes_retomada_morna(void) { return lig(AJ_RETOMADA_MORNA); }
unsigned ajustes_manter_video_ms(void) {
  static const unsigned ms[] = { 120000u, 300000u, 600000u, 1800000u, 0u };
  int v = valor[AJ_MANTER_PRAZO];
  return ms[v >= 0 && v < 5 ? v : 0];
}
int ajustes_selo_visto(void) { return valor[AJ_SELO_VISTO] != 1; }
int ajustes_selo_visto_modo(void) { return valor[AJ_SELO_VISTO] == 1 ? 0 : valor[AJ_SELO_VISTO] == 2 ? 2 : 1; }
int ajustes_ocultar_filmes_vistos(void) { return lig(AJ_OCULTAR_FILMES_VISTOS); }
int ajustes_bib_home(void) { return lig(AJ_BIB_HOME); }
void ajustes_definir_ocultar_filmes_vistos(int ligado) {
  valor[AJ_OCULTAR_FILMES_VISTOS] = ligado ? 0 : 1;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
static void riscoNotar(int op, int antes);
void ajustes_definir_vidro(int ligado) {
  int a = valor[AJ_VIDRO];
  valor[AJ_VIDRO] = ligado ? (layout_tv_ativo() ? 2 : 0) : 1;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
  riscoNotar(AJ_VIDRO, a);
}
#ifdef __EMSCRIPTEN__
// .wgt: o navegador nao abre socket TCP/UDP (motor impossivel) e o P2P fica
// escondido la (ajustes_ux_tela.inc), inclusive o do servidor Stremio
// (decisao do dono, a8e7685d). Nem um "p2p" ligado de ajustes.txt antigo vale.
int ajustes_p2p_ligado(void) { return 0; }
int ajustes_casa_usar(void) { return 0; }
int ajustes_casa_ajudar(void) { return 0; }
unsigned ajustes_p2p_limite_mb(void) { return 0; }
int ajustes_p2p_usb(void) { return 0; }
int ajustes_p2p_prazo_metadados_s(void) { return 30; }
int ajustes_folha_classica(void) { return 0; }
int ajustes_fonte_carga_brilho_alto(void) { return 0; }
int ajustes_det_fonte_antecipada(void) { return 0; }
int ajustes_direct_cache_usb(void) { return 0; }
#else
int ajustes_p2p_ligado(void) { return lig(AJ_P2P_LIGADO) && !SEGURO; }
int ajustes_casa_usar(void) { return lig(AJ_CASA_USAR) && !SEGURO; }
int ajustes_casa_ajudar(void) { return lig(AJ_CASA_AJUDAR) && !SEGURO; }
unsigned ajustes_p2p_limite_mb(void) {
  int v = valor[AJ_P2P_LIMITE];
  return v >= 0 && v < (int)(sizeof P2P_LIMITE_MB / sizeof *P2P_LIMITE_MB) ? P2P_LIMITE_MB[v] : 0;
}
int ajustes_p2p_prazo_metadados_s(void) {
  static const unsigned prazos[] = {30, 60, 120, 0};
  int v = valor[AJ_P2P_PRAZO_META];
  return (v >= 0 && v < 4) ? (int)prazos[v] : 30;
}
int ajustes_folha_classica(void) { return valor[AJ_FOLHA_CLASSICA] != 0; }
int ajustes_fonte_carga_brilho_alto(void) { return valor[AJ_FONTE_CARGA_BRILHO] != 0; }
int ajustes_det_fonte_antecipada(void) { return !valor[AJ_DET_FONTE_ANTECIP]; }
int ajustes_direct_cache_usb(void) { return !valor[AJ_DIRECT_CACHE_USB] && ajustes_p2p_usb(); }
int ajustes_p2p_usb(void) { return valor[AJ_P2P_DESTINO] == 1; }
#endif
// Servidores pessoais: ligado E com HTTP estrito neste backend (o WGT nao tem:
// jellyfin_disponivel() e 0 la). Fica FORA do #ifdef acima: dentro do #else ela
// sumia do WASM e o link do .wgt falhava (app.c e descoberta.c a chamam).
int ajustes_jellyfin_ligado(void) { return lig(AJ_JF_LIGADO) && jellyfin_disponivel(); }
void ajustes_definir_servidores(int ligado) { valor[AJ_JF_LIGADO] = ligado ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
void ajustes_definir_p2p_ligado(int ligado) { int a = valor[AJ_P2P_LIGADO]; valor[AJ_P2P_LIGADO] = ligado ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); riscoNotar(AJ_P2P_LIGADO, a); }

// ENTRADA SEM PERFIL (Fluxo 00 [spec]): enquanto a entrada desenha, o
// destaque que a pessoa NAO escolheu (o dinamico de fabrica, que ali nao tem
// arte para seguir, ou a reserva) e o $accent do Pencil (NV_C_ACCENT). Um tema
// fixo escolhido continua valendo.
static int acentoEntrada;
int ajustes_acento_entrada(int modo) {
  int anterior = acentoEntrada;
  acentoEntrada = modo;
  return anterior;
}
static int acentoEntradaPadrao(void) {
  int i = valor[AJ_TEMA];
  if (!acentoEntrada) return 0;
  return temaEmReserva() || i < 0 || i >= AJ_N_TEMAS_OPC || !TEMA_ACENTO[i].fam;
}

// Cor do ANEL DE FOCO. Ver TEMA_ACENTO: um tema aqui e so isto.
//
// Com o tema dinamico, a cor e a que corviva_quadro ja calculou para ESTE
// quadro (o laco principal anima uma vez; aqui so se copia). ~43 arquivos
// chamam esta funcao, varias vezes por quadro: nenhuma conta mora aqui.
void ajustes_acento(float *r, float *g, float *b) {
  int i = valor[AJ_TEMA];
  if (acentoEntradaPadrao()) { corDeHex(NV_C_ACCENT >> 8, r, g, b); return; }
  if (temaEmReserva()) i = AJ_TEMA_RESERVA;
  else if (temaDinamico()) { corviva_acento(r, g, b); return; }
  if (i < 0 || i >= AJ_N_TEMAS_OPC || !TEMA_ACENTO[i].fam) i = AJ_TEMA_RESERVA;   // arquivo de outra versao
  corDeHex(TEMA_ACENTO[i].fill, r, g, b);
}
// As cores derivadas de um acento DINAMICO (marca, HDR, luz, tinta) sairiam
// de contas em OKLCH a cada chamada; o destaque so muda numa transicao, entao
// a ultima conta fica guardada pela cor.
static const CorvivaTokens *tokensVivos(void) {
  static float ult[3] = { -1, -1, -1 };
  static CorvivaTokens t;
  float c[3];
  corviva_acento(&c[0], &c[1], &c[2]);
  if (memcmp(c, ult, sizeof c)) { memcpy(ult, c, sizeof c); corviva_tokens(c, &t); }
  return &t;
}
static int temaFixoAtual(void) {
  int i = valor[AJ_TEMA];
  if (temaEmReserva()) return AJ_TEMA_RESERVA;
  if (temaDinamico()) return -1;
  return (i < 0 || i >= AJ_N_TEMAS_OPC || !TEMA_ACENTO[i].fam) ? AJ_TEMA_RESERVA : i;
}
static int texturaLigada;
static int texturaAtiva(void) {
  return !SEGURO && (valor[AJ_TEMA] == AJ_TEMA_TEXTURA || valor[AJ_TEMA] == AJ_TEMA_TEXTURA_SUTIL) &&
         nv_textura_viva.ok;
}

// OS MATERIAIS CC0 (deploy/app/art/texturas/, gerados por
// tools/build-texturas.py a partir do Paper002 do ambientCG, CC0 1.0): o que
// substitui o recorte da arte quando ele e FRACO (chapado, sem material —
// dono, 14/10: "acho melhor a gente procurar um repositorio com assets para o
// botao"). Treze arquivos de 512, SEM REDE em runtime: um NEUTRO para acento
// sem cor e um por FAIXA DE 30 GRAUS de matiz, tingidos no Y 0,42. Os
// percentis medidos do ARQUIVO FINAL (p10/p90 de luminancia relativa) dao
// a tinta e o veu do rotulo pela mesma conta do recorte da arte — mas CADA
// ARQUIVO tem o seu par (tools/build-texturas.py imprime os 13): o par do
// material-000 so vale para o material-000, e um veu medido pelo par errado
// undershoota o rotulo (o neutro chega a p90 0,79 contra 0,69 do 000).
// Indice 0..11 = faixa de matiz; 12 = neutro.
static const float NV_TX_ASSET_Y[13][2] = {
  { 0.1861f, 0.6935f }, { 0.1889f, 0.6868f }, { 0.1893f, 0.7153f },
  { 0.1889f, 0.7747f }, { 0.1907f, 0.7788f }, { 0.1935f, 0.7566f },
  { 0.2012f, 0.7473f }, { 0.2004f, 0.7448f }, { 0.1947f, 0.7439f },
  { 0.1888f, 0.7434f }, { 0.1840f, 0.7589f }, { 0.1837f, 0.7383f },
  { 0.1845f, 0.7913f }
};
static char dirTexturas[600];
void ajustes_texturas_dir(const char *dirArte) {
  if (dirArte && dirArte[0]) snprintf(dirTexturas, sizeof dirTexturas, "%s/texturas", dirArte);
}

#define AJ_TINTA_ESCURA (18.0f / 255.0f)   // #121316
static unsigned escolherTintaAcento(const float fundo[3], int permitirExcecaoPencil) {
  const unsigned escura = NV_C_GLASS_BG >> 8, clara = NV_C_TEXT_PRIMARY >> 8;
  const float preto[3] = { 0, 0, 0 };
  float tinta[3];
  // A exceção de contraste é só para o rosa exato do Pencil.
  corDeHex(NV_C_ACCENT >> 8, &tinta[0], &tinta[1], &tinta[2]);
  if (permitirExcecaoPencil && !memcmp(fundo, tinta, sizeof tinta)) return NV_C_ACCENT_INK >> 8;
  corDeHex(escura, &tinta[0], &tinta[1], &tinta[2]);
  if (corviva_contraste(fundo, tinta) >= 4.5f) return escura;
  corDeHex(clara, &tinta[0], &tinta[1], &tinta[2]);
  if (corviva_contraste(fundo, tinta) >= 4.5f) return clara;
  const float branco[3] = { 1, 1, 1 };
  return corviva_contraste(fundo, preto) >= corviva_contraste(fundo, branco) ? 0 : GFX_CINZA_RGB(255);
}

static unsigned tintaAcentoFixo(int tema) {
  static struct { unsigned rgb; int pronta; } cache[AJ_N_TEMAS_OPC];
  if (!cache[tema].pronta) {
    float fundo[3];
    corDeHex(TEMA_ACENTO[tema].fill, &fundo[0], &fundo[1], &fundo[2]);
    cache[tema].rgb = escolherTintaAcento(fundo, 1);
    cache[tema].pronta = 1;
  }
  return cache[tema].rgb;
}

int ajustes_player_foco;
unsigned ajustes_tinta_sobre_acento(void) {
  if (ajustes_player_foco) return ajustes_player_foco == 2 ? 0xFFFFFFu : 0x0B0C0Eu;
  static float ultimo[3] = { -1, -1, -1 };
  static unsigned tinta;
  static int excecaoAnterior = -1;
  int excecao = acentoEntrada != AJ_ACENTO_ENTRADA_CONTRASTE;
  if (excecao) {
    if (acentoEntradaPadrao()) return NV_C_ACCENT_INK >> 8;
    int tema = temaFixoAtual();
    if (tema >= 0) return tintaAcentoFixo(tema);
  }
  float fundo[3];
  ajustes_acento(&fundo[0], &fundo[1], &fundo[2]);
  if (excecaoAnterior != excecao || memcmp(ultimo, fundo, sizeof fundo)) {
    tinta = escolherTintaAcento(fundo, excecao);
    excecaoAnterior = excecao;
    memcpy(ultimo, fundo, sizeof fundo);
  }
  return tinta;
}

unsigned ajustes_tinta_preenchimento(int escuraLegada, int claraLegada) {
  if ((texturaAtiva() && texturaLigada) || (temaFixoAtual() < 0 && nv_grad_ativo)) {
    int tom = ajustes_acento_tinta(NULL, NULL, NULL) > 0.5f ? claraLegada : escuraLegada;
    return GFX_CINZA_RGB(tom);
  }
  return ajustes_tinta_sobre_acento();
}

float ajustes_acento_tinta(float *r, float *g, float *b) {
  int i = temaFixoAtual();
  ajustes_acento(r, g, b);
  if (acentoEntradaPadrao())
    return ajustes_tinta_sobre_acento() == (NV_C_ACCENT_INK >> 8) ? 1.0f : AJ_TINTA_ESCURA;
  // TINTA ESCURA NOS CLAROS (dono, 03/10/2026), no lugar da regra de 21/09 ("se
  // nao for branco o accent, a cor de texto tem que ser branca"), que punha
  // branco a 1,4:1 no Dourado. A familia de cada fixo esta na tabela; a de um
  // dinamico e a tinta que contrasta mais (corviva_tokens) — a mesma conta.
  if (texturaAtiva()) return nv_textura_viva.tintaBranca ? 1.0f : AJ_TINTA_ESCURA;
  if (i >= 0) return TEMA_ACENTO[i].fam == 'c' ? AJ_TINTA_ESCURA : 1.0f;
  return tokensVivos()->tintaBranca ? 1.0f : AJ_TINTA_ESCURA;
}
int ajustes_tinta_foco(void)  { if (ajustes_player_foco) return ajustes_player_foco == 2 ? 255 : 11; return ajustes_acento_tinta(NULL, NULL, NULL) > 0.5f ? 255 : 18; }
// Secundario sobre realce colorido: 238, nao 225 — a 3 m, sobre rosa, 225
// ja lia como cinza (dono, 21/09/2026).
int ajustes_tinta_foco2(void) { if (ajustes_player_foco) return ajustes_player_foco == 2 ? 222 : 60; return ajustes_acento_tinta(NULL, NULL, NULL) > 0.5f ? 238 : 60; }
void ajustes_acento_marca(float *r, float *g, float *b) {
  int i = temaFixoAtual();
  if (i >= 0) { corDeHex(TEMA_ACENTO[i].marca, r, g, b); return; }
  { const CorvivaTokens *t = tokensVivos();
    if (r) *r = t->marca[0];
    if (g) *g = t->marca[1];
    if (b) *b = t->marca[2]; }
}
void ajustes_acento_hdr(float *r, float *g, float *b) {
  int i = temaFixoAtual();
  if (i >= 0) { corDeHex(TEMA_ACENTO[i].hdr, r, g, b); return; }
  { const CorvivaTokens *t = tokensVivos();
    if (r) *r = t->hdr[0];
    if (g) *g = t->hdr[1];
    if (b) *b = t->hdr[2]; }
}
void ajustes_acento_luz(float *r, float *g, float *b) {
  int i = temaFixoAtual();
  // Tema dinamico caido na RESERVA (perfil seguro, sem titulo, arte cinza): a
  // luz do fundo fica neutra, a do Branco. O rosa de reserva pinta controles,
  // nao a pagina; so quem ESCOLHEU o Rosa leva a nevoa rosa.
  if (temaEmReserva()) i = 0;
  if (i >= 0) { corDeHex(TEMA_ACENTO[i].luz, r, g, b); return; }
  { const CorvivaTokens *t = tokensVivos();
    float k = nv_acento_reserva < 0.0f ? 0.0f : nv_acento_reserva > 1.0f ? 1.0f : nv_acento_reserva, n[3];
    corDeHex(TEMA_ACENTO[0].luz, &n[0], &n[1], &n[2]);
    if (r) *r = t->luz[0] + (n[0] - t->luz[0]) * k;
    if (g) *g = t->luz[1] + (n[1] - t->luz[1]) * k;
    if (b) *b = t->luz[2] + (n[2] - t->luz[2]) * k; }
}
// TEXTURA: a textura do titulo em cena vai ao gfx, que a usa em todo
// GFX_COR cheio pintado exatamente com o destaque (gfx_rect). Sem titulo, sem
// textura decodificada ou fora da Textura: desliga, e a pilula fica no Da arte.
void ajustes_textura_quadro(void) {
  CorvivaTextura *T = &nv_textura_viva;
  const char *url = T->url;
  float jan[4], forca = T->forca, veu = T->veu;
  int logo = T->logo, escuro = !T->tintaBranca;
  GLuint tex = 0;
  float asp = 0.0f;
  memcpy(jan, T->janela, sizeof jan);
  if (texturaAtiva() && url[0]) {
    char arq[700];
    // O RECORTE FRACO sai e entra o MATERIAL CC0 na cor do destaque: o matiz
    // do acento escolhe a faixa (30 graus, +-15), sem cor nenhuma e o neutro.
    if (T->fraca && dirTexturas[0]) {
      float r, g, b, lab[3], c;
      int branca, m;
      ajustes_acento(&r, &g, &b);
      corviva_srgb_para_oklab((float[3]){ r, g, b }, lab);
      c = sqrtf(lab[1] * lab[1] + lab[2] * lab[2]);
      m = 12;
      if (c < 0.04f) snprintf(arq, sizeof arq, "%s/material-neutro.jpg", dirTexturas);
      else { m = ((int)(atan2f(lab[2], lab[1]) * 57.29578f + 375.0f)) % 360 / 30;
             // A FAIXA e um INDICE 0..11; o ARQUIVO e em GRAUS (000..330). O
             // %03d recebia m e pedia material-001.jpg, que nao existe — com o
             // material ausente o botao ficava sem textura e o rotulo na tinta
             // escura medida para o material: escuro sobre vermelho escuro
             // (revisao, 14/10).
             snprintf(arq, sizeof arq, "%s/material-%03d.jpg", dirTexturas, m * 30); }
      url = arq;
      jan[0] = 0.0f; jan[1] = 0.0f; jan[2] = 1.0f; jan[3] = 1.0f;
      logo = 1;   // carrega pelo caminho do logo (local, sem teto de heroi)
      // A TINTA/VEU do MATERIAL so valem DEPOIS de carregar: a falha de
      // carregamento ficava com o material fora e o rotulo na tinta escura
      // dele — escuro no botao escuro da arte que ficou (revisao, 14/10).
      tex = tex_obter_larg_qualquer(url, 640.0f);
      asp = tex_aspecto(url);
      if (tex && asp > 0.0f) {
        corviva_textura_tinta(NV_TX_ASSET_Y[m][0], NV_TX_ASSET_Y[m][1], T->base,
                              forca, &branca, &veu, NULL);
        escuro = !branca;
        // A TINTA DO ROTULO vem de nv_textura_viva.tintaBranca
        // (ajustes_acento_tinta, que todos os modulos usam), e o VEU de
        // nv_textura_viva.veu — os dois medidos do MATERIAL que entrou, nao do
        // recorte da arte que saiu: o recorte chapado escuro dizia "branco" e o
        // rotulo vinha branco no branco do material (~2,2:1). O corviva_quadro
        // refaz o struct a cada quadro e reescreve aqui embaixo (revisao, 14/10).
        T->tintaBranca = branca;
        T->veu = veu;
      } else { tex = 0; asp = 0.0f; }
    } else { tex = logo ? tex_obter_larg_qualquer(url, 640.0f) : tex_obter_hero(url);
             asp = tex_aspecto(url); }
  }
  if (!tex || asp <= 0.0f) { texturaLigada = 0; gfx_textura_definir(0, NULL, 0, 0, 0, 0); return; }
  texturaLigada = 1;
  gfx_textura_definir(tex, jan, asp, forca, veu, escuro);
}

// `collapseSidebar: modernSidebar ? false : Boolean(collapseSidebar)` — a barra
// moderna DESLIGA o recolhimento, e nao o contrario. Copiado de
// normalizeLayoutPreferences para nao inventar precedencia.
int ajustes_rail_moderna(void)        { return lig(AJ_RAIL_MODERNA); }
// #461: a barra no topo nao existe no Dinamica (a pilula dela ja e o topo) nem
// no telefone em retrato (nao cabe).
int ajustes_menu_topo(void) {
  return !layout_desktop_ativo() && valor[AJ_MENU_TOPO] == 1 && ajustes_home_layout() != HOME_LAYOUT_DINAMICA && !ajRetrato();
}
int ajustes_abas_estilo(void) { return valor[AJ_ABAS_ESTILO]; }
void ajustes_definir_abas_estilo(int estilo) {
  if (estilo < 0 || estilo >= OPCOES[AJ_ABAS_ESTILO].n) return;
  valor[AJ_ABAS_ESTILO] = estilo;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
int ajustes_rail_recolhida(void) {
  // No telefone em retrato, o menu sobrepoe a pagina. A preferencia salva
  // continua valendo quando a tela volta para paisagem.
  if (ajRetrato()) return 1;
  return ajustes_rail_moderna() ? 0 : lig(AJ_RAIL);
}
int ajustes_rail_moderna_blur(void)   { return lig(AJ_RAIL_BLUR); }
int ajustes_hero_ligado(void)         { return lig(AJ_HERO); }
int ajustes_hero_genero(void) { return lig(AJ_HERO_GENERO); }
int ajustes_hero_sinopse(void) { return lig(AJ_HERO_SINOPSE); }
int ajustes_hero_notas(void)   { return lig(AJ_HERO_NOTAS); }
int ajustes_hero_ano(void)     { return lig(AJ_HERO_ANO); }
int ajustes_hero_duracao(void) { return lig(AJ_HERO_DURACAO); }
int ajustes_hero_pasta_detalhes(void) { return lig(AJ_HERO_PASTA_DETALHES); }
int ajustes_login_codigo(void) { return lig(AJ_LOGIN_CODIGO); }
int ajustes_hero_cheio(void)          { return lig(AJ_HERO_CHEIO); }
int ajustes_hero_sinopse_grande(void) { return valor[AJ_HERO_SINOPSE_TAM] == 1 || ajustes_hero_tamanho() > 0; }
float ajustes_hero_escala_logo(void) { static const float e[3] = { 1.0f, 1.25f, 1.5f }; return e[ajustes_hero_tamanho()]; }
float ajustes_hero_escala_info(void) { static const float e[3] = { 1.0f, 1.15f, 1.3f }; return e[ajustes_hero_tamanho()]; }
int ajustes_hero_tamanho(void) { int v = valor[AJ_HERO_TAMANHO]; return v >= 0 && v <= 2 ? v : 0; }
int ajustes_home_rtl(void) { return lig(AJ_HOME_RTL); }

int ajustes_home_layout(void) {
  if (layout_desktop_ativo()) return HOME_LAYOUT_DINAMICA;
  int v = valor[AJ_HOME_LAYOUT];
  return v >= 0 && v < HOME_LAYOUT_N ? v : HOME_LAYOUT_MODERNA;
}
int ajustes_hero_arte_diferente(void) { return lig(AJ_HERO_ARTE_DIF); }
int ajustes_hero_fonte(void) {
  int v = valor[AJ_HERO_FUNDO];
  return v >= 0 && v < (int)(sizeof V_HERO_FONTE / sizeof *V_HERO_FONTE) ? v : 0;
}
// #90: "Automático" (indice 0, padrao de fabrica) = psfundo.c continua
// escolhendo arte do catalogo como reserva; "Desligado" (indice 1) = a tela de
// perfil volta a nao desenhar nada alem do que o proprio perfil traz.
int ajustes_ps_fundo_automatico(void) { return lig(AJ_PS_FUNDO); }
int ajustes_ps_fundo(void) { int v = valor[AJ_PS_FUNDO]; return v >= 0 && v <= 4 ? v : 0; }
int ajustes_tex_mb(void) {
  int i = valor[AJ_TEX_MB];
  if (SEGURO && i >= 5) i = 0;            // 400/512 MB: volta ao automatico da RAM
  return (i >= 0 && i < 7) ? TEX_MB_DE[i] : 0;
}
int ajustes_posteres_deitados(void)   { return lig(AJ_LANDSCAPE); }
int ajustes_gradiente_foco_classico(void) { return lig(AJ_GRAD_CLASSICO); }


int ajustes_rotulos_poster(void)      { return lig(AJ_ROTULOS); }
int ajustes_nome_addon(void)          { return lig(AJ_NOME_ADDON); }
int ajustes_sufixo_tipo(void)         { return lig(AJ_SUFIXO_TIPO); }
int ajustes_ocultar_nao_lancados(void){ return lig(AJ_OCULTAR_NLANC); }
// O blob da ordem de catalogos (plataforma home_catalog_shared) traz esta mesma
// opcao, separada do blob de ajustes do perfil. Setter proprio porque so vale
// quando a chave EXISTE la: ausente nao e `false`, e "mantem o que esta na TV".
void ajustes_definir_ocultar_nao_lancados(int ligado) {
  valor[AJ_OCULTAR_NLANC] = ligado ? 0 : 1;
}
// 1 = o "+" tambem publica na watchlist do Trakt. A lista LOCAL e escrita nos
// dois casos; ver a nota de V_SALVOS e a de abertura de salvos.h.
int ajustes_salvos_no_trakt(void)     { return ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT; }
int ajustes_salvos_no_simkl(void)     { return ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL; }
// Setter para o explicador de primeira vez (salvosintro.c), que faz esta
// pergunta antes de a pessoa chegar em Ajustes. Grava na hora: quem respondeu e
// desligou a TV nao deve ser perguntado de novo.
void ajustes_definir_salvos_no_trakt(int noTrakt) {
  bibliotecaFonteEscolhida = 1;
  valor[AJ_SALVOS_DEST] = noTrakt ? 1 : 0;
  AJ_COM_ORIGEM(AJLOG_PRIMEIRA, gravar());
}
int ajustes_fonte_biblioteca(void) {
  if (!bibliotecaFonteEscolhida && contalib_tem_conta()) return AJ_SALVOS_LOCAL;
  return ajustes_fonte_resolver(valor[AJ_SALVOS_DEST], trakt_ativo(), simkl_ativo());
}
void ajustes_definir_salvos_destino(int destino) {
  if (destino < AJ_SALVOS_LOCAL || destino > AJ_SALVOS_SIMKL) return;
  bibliotecaFonteEscolhida = 1;
  valor[AJ_SALVOS_DEST] = destino;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
  desc_repetir();   // o mesmo que a linha de Ajustes faz ao mudar
}
int ajustes_data_completa(void)       { return lig(AJ_DET_DATA_CHEIA); }
int ajustes_detalhe_elenco_visto(void) { return lig(AJ_DET_ELENCO_VISTO); }
int ajustes_detalhe_topo(void) { return valor[AJ_DET_TOPO] >= 0 && valor[AJ_DET_TOPO] < 3 ? valor[AJ_DET_TOPO] : 0; }
int ajustes_detalhe_progresso_trilha(void) { return valor[AJ_DET_PROG_TRILHA] == 1; }
// PAGINA_ESTILO_ORBITA/TABS/PALCO/VITRINE de ajustes.h.
// A PAGINA CORRIDA (29/12) entrou no lugar da Orbita: o mesmo motor da Vitrine
// (cinemab.inc), com telas que juntam duas secoes. O valor gravado 1 e o mesmo.
int ajustes_pagina_estilo(void) { return PAGINA_ESTILO_VITRINE; }
int ajustes_pagina_corrida(void) { return valor[AJ_PAGINA_ESTILO] == 1; }
// Nome (chave i18n) do estilo atual: "Vitrine" no Cinema B (menu "...").
const char *ajustes_pagina_estilo_nome(void) {
  int v = valor[AJ_PAGINA_ESTILO];
  return V_PAGINA_ESTILO[v == 1];
}
float ajustes_detalhe_veu(void)       { int v = valor[AJ_DET_VEU]; return (v < 0 ? 0 : v > 100 ? 100 : v) / 100.0f; }
int   ajustes_trailer_auto(void)      {
#ifdef NV_TIZEN3_LITE
  return 0;
#else
  return lig(AJ_DET_TRAILER_AUTO);
#endif
}
// TRAILER AUTOMATICO DA HOME VETADO PELA GPU. Utgard (Mali-400/450/470) roda
// a home a 8-24 fps ja no nivel 2 de efeitos (gpunivel.c); o video tocando
// por baixo do furo do destaque so tira mais quadro. Vale para a sessao e nao
// grava nada: o ajuste da pessoa fica como esta, e o trailer da pagina de
// titulo (botao) continua.
static int trailerHeroVetado;
void ajustes_trailer_hero_vetar(const char *gpu) {
  if (trailerHeroVetado) return;
  trailerHeroVetado = 1;
  printf("[trailer] desligado no hero: %s (Mali-4xx)\n", gpu ? gpu : "?");
}
int   ajustes_trailer_hero(void)      { return lig(AJ_HERO_TRAILER) && !SEGURO && !trailerHeroVetado; }
// POR QUE os trailers da home (destaque e cartaz) estao fora MESMO com a
// linha Ligada (ajuda da linha aqui; log do portao em home.c). 0 = nada no
// caminho: ou os ajustes estao desligados, ou valem.
int   ajustes_trailer_hero_vetado(void) {
  int quer = lig(AJ_HERO_TRAILER) || valor[AJ_FOCO_TRAILER] != AJ_TRAILER_CARTAZ_DESLIGADO;
  if (!quer) return 0;
  return trailerHeroVetado ? 2 : SEGURO ? 1 : 0;
}
// #509: UM ajuste de som para TODO trailer que toca sozinho — destaque, cartaz
// em foco (Tela cheia e No card) e fundo da pagina do titulo. O trailer em
// tela cheia (botao/OK) tambem segue. Na Samsung (.wgt) trailer_abrir forca
// mudo de qualquer jeito (trailerfonte_com_som).
int   ajustes_trailer_som(void)       { return lig(AJ_HERO_TRAILER_SOM); }
int   ajustes_hero_deslizar(void)     { return valor[AJ_HERO_TRANSICAO] == 0; }
// #797: 0 = 10 (padrao, o HOME_HERO_LISTA de sempre), 1 = 5, 2 = 20. Mais
// titulos no carrossel = mais arte de 1920 pedida pela rede e mais RAM de
// textura, entao a escolha e desta TV.
int   ajustes_hero_lista(void) {
  static const int n[] = { 10, 5, 20 };
  int v = valor[AJ_HERO_LISTA];
  return (v >= 0 && v < 3) ? n[v] : 10;
}
int   ajustes_poster_addon(void)      { return lig(AJ_ADDON_POSTER); }
int   ajustes_fundo_addon(void)       { return lig(AJ_ADDON_FUNDO); }
int   ajustes_logo_addon(void)        { return lig(AJ_ADDON_LOGO); }
int   ajustes_col_arte_conta(void)    { return lig(AJ_COL_ARTE_CONTA); }
int   ajustes_selos_coloridos(void)   { return lig(AJ_SELOS_CORES); }
int   ajustes_selos_embaixo(void)     { return valor[AJ_SOURCE_BADGE_POSITION] == 1; }
int   ajustes_livetv_resolucao(void)  { return valor[AJ_LIVETV_RES]; }
int   ajustes_livetv_formato(void)    { return valor[AJ_LIVETV_FORMATO]; }
int   ajustes_livetv_modo(void)       { return valor[AJ_LIVETV_MODO]; }
int   ajustes_livetv_proxy(void)      { return lig(AJ_LIVETV_PROXY); }
int   ajustes_livetv_sugerir(void)    { return lig(AJ_LIVETV_SUGERIR); }
int   ajustes_livetv_turbo(void)      { return lig(AJ_LIVETV_TURBO); }
int   ajustes_timeshift_local(void)   { return lig(AJ_TIMESHIFT_LOCAL); }
int   ajustes_guia_previa_grande(void) { return valor[AJ_GUIA_PREVIA_GRANDE] == 0; }
void  ajustes_definir_guia_previa_grande(int l) { valor[AJ_GUIA_PREVIA_GRANDE] = l ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
int ajustes_guia_previa_destacar(void) { return valor[AJ_GUIA_PREVIA_DESTACAR] == 0; }
void ajustes_definir_guia_previa_destacar(int l) { valor[AJ_GUIA_PREVIA_DESTACAR] = l ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
int ajustes_guia_previa_sem_som(void) { return valor[AJ_GUIA_PREVIA_SOM] == 0; }
void ajustes_definir_guia_previa_sem_som(int l) { valor[AJ_GUIA_PREVIA_SOM] = l ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }

static int dvrSmbSuportado(void) {
#if defined(NV_WEBOS) || defined(NV_TPK) || defined(__EMSCRIPTEN__)
  return 0;
#else
  return 1;
#endif
}
static int bitCodecOp(int codec) {
  static const int OPS[3] = { AJ_BITSTREAM_TRUEHD, AJ_BITSTREAM_DTSHD, AJ_BITSTREAM_EAC3 };
  return (codec >= 0 && codec < 3) ? OPS[codec] : -1;
}
static int corTeclaOp(int contexto, int cor) {
  static const int OPS[2][4] = {
    { AJ_COR_PLAYER_VERMELHA, AJ_COR_PLAYER_VERDE, AJ_COR_PLAYER_AMARELA, AJ_COR_PLAYER_AZUL },
    { AJ_COR_GUIA_VERMELHA,   AJ_COR_GUIA_VERDE,   AJ_COR_GUIA_AMARELA,   AJ_COR_GUIA_AZUL   }
  };
  return (contexto >= 0 && contexto <= 1 && cor >= 0 && cor <= 3) ? OPS[contexto][cor] : -1;
}
int ajustes_guia_nomes_limpos(void) { return lig(AJ_GUIA_NOMES_LIMPOS); }
void ajustes_definir_guia_nomes_limpos(int v) { valor[AJ_GUIA_NOMES_LIMPOS] = v ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
int ajustes_guia_transparente(void) { return lig(AJ_GUIA_TRANSPARENTE); }
void ajustes_definir_guia_transparente(int v) { valor[AJ_GUIA_TRANSPARENTE] = v ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
int ajustes_tela_inicial(void) { return valor[AJ_TELA_INICIAL] == 1 ? 1 : 0; }
void ajustes_definir_tela_inicial(int v) { valor[AJ_TELA_INICIAL] = (v == 1) ? 1 : 0; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
int ajustes_perfil_livetv(int perfil) {
  int v[AJ_N];
  char tem[AJ_N];
  if (perfil <= 0 || perfil_infantil(perfil)) return 0;
  if (perfil == perfis_ativo() && !edPerfil) return lig(AJ_PERFIL_LIVETV);
  memcpy(v, valorPadrao, sizeof v);
  memset(tem, 0, sizeof tem);
  perfilLerVetor(perfil, v, tem);
  return v[AJ_PERFIL_LIVETV] == 0;
}
void ajustes_definir_perfil_livetv(int perfil, int ativo) {
  int v[AJ_N];
  char tem[AJ_N];
  if (perfil <= 0 || perfil_infantil(perfil)) return;
  if (perfil == perfis_ativo() && !edPerfil) {
    valor[AJ_PERFIL_LIVETV] = ativo ? 0 : 1;
    AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
    return;
  }
  memcpy(v, valorPadrao, sizeof v);
  memset(tem, 0, sizeof tem);
  perfilLerVetor(perfil, v, tem);
  v[AJ_PERFIL_LIVETV] = ativo ? 0 : 1;
  perfilGravarVetor(perfil, v);
}
int ajustes_esportes_sem_spoiler(void) { return lig(AJ_ESPORTES_SEM_SPOILER); }
void ajustes_definir_esportes_sem_spoiler(int v) { valor[AJ_ESPORTES_SEM_SPOILER] = v ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
int ajustes_esportes_autosintonia(void) { return lig(AJ_ESPORTES_AUTOSINTONIA); }
void ajustes_definir_esportes_autosintonia(int v) { valor[AJ_ESPORTES_AUTOSINTONIA] = v ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
int ajustes_audio_passthrough(void) { return lig(AJ_AUDIO_PASSTHROUGH); }
void ajustes_definir_audio_passthrough(int v) { valor[AJ_AUDIO_PASSTHROUGH] = v ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
int ajustes_bitstream_codec(int codec) {
  int op = bitCodecOp(codec);
  if (op < 0 || !lig(AJ_AUDIO_PASSTHROUGH)) return 0;
  return lig(op);
}
void ajustes_definir_bitstream_codec(int codec, int v) {
  int op = bitCodecOp(codec);
  if (op < 0) return;
  valor[op] = v ? 0 : 1;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
int ajustes_tecla_cor(int contexto, int cor) {
  int op = corTeclaOp(contexto, cor);
  if (op < 0) return 0;
  int v = valor[op], n = nValores(op);
  return (v >= 0 && v < n) ? v : 0;
}
void ajustes_definir_tecla_cor(int contexto, int cor, int acao) {
  int op = corTeclaOp(contexto, cor);
  if (op < 0) return;
  int n = nValores(op);
  if (acao < 0 || acao >= n) acao = 0;
  valor[op] = acao;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
int ajustes_dvr_smb_ativo(void) { return dvrSmbSuportado() && lig(AJ_DVR_SMB_ATIVO); }
void ajustes_definir_dvr_smb_ativo(int v) {
  if (v && !dvrSmbSuportado()) return;
  valor[AJ_DVR_SMB_ATIVO] = v ? 0 : 1;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
int ajustes_livetv_agrupar(void) { return lig(AJ_LIVETV_AGRUPAR); }
int ajustes_guia_dias(void) {
  if (valor[AJ_GUIA_DIAS] >= 2) return 7;
  return valor[AJ_GUIA_DIAS] ? 3 : 1;
}
void ajustes_definir_guia_dias(int dias) {
  valor[AJ_GUIA_DIAS] = dias >= 7 ? 2 : dias == 3 ? 1 : 0;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
void  ajustes_livetv_aplicar_proxy(int l) { valor[AJ_LIVETV_PROXY] = l ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
void  ajustes_livetv_aplicar_modo(int m) { if (m >= 0 && m < 3) { valor[AJ_LIVETV_MODO] = m; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); } }
unsigned ajustes_livetv_espera_ms(void) {
  return valor[AJ_LIVETV_ESPERA] == 1 ? 25000u : valor[AJ_LIVETV_ESPERA] == 2 ? 45000u : 0u;
}
void  ajustes_livetv_aplicar(int resolucao, int formato, int espera) {
  if (resolucao >= 0 && resolucao < 5) valor[AJ_LIVETV_RES] = resolucao;
  if (formato >= 0 && formato < 3) valor[AJ_LIVETV_FORMATO] = formato;
  if (espera >= 0 && espera < 3) valor[AJ_LIVETV_ESPERA] = espera;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
// valor[] guarda decimos de segundo, preso ao intervalo de OPCOES (o disco
// pode trazer qualquer numero).
Uint32 ajustes_trailer_hero_espera_ms(void) {
  const Opcao *o = &OPCOES[AJ_HERO_TRAILER_ESPERA];
  int v = valor[AJ_HERO_TRAILER_ESPERA];
  if (v < o->min) v = o->min;
  if (v > o->max) v = o->max;
  return (Uint32)v * 100u;
}
float ajustes_trailer_zoom(void)      { static const float z[] = { 1.34f, 1.15f, 1.55f, 1.0f }; int v = valor[AJ_TRAILER_ASPECTO]; return (v >= 0 && v < 4) ? z[v] : 1.34f; }
// Teto de definicao do trailer: 0 = a maior que houver.
// Android de pouca RAM nunca passa de 720p: o decodificador do box Onn engasga.
int   ajustes_trailer_qualidade(void) {
  static const int t[] = { 0, 1080, 720, 480 };
  int v = valor[AJ_TRAILER_QUAL], q = (v >= 0 && v < 4) ? t[v] : 0;
  if (memlog_android_fraco() && (q == 0 || q > 720)) q = 720;
  return q;
}
// Fonte do trailer: o TRF_* de trailerfonte.h. Fora da lista le Automatico.
const char *ajustes_trailer_audio(void) {
  int v = valor[AJ_TRAILER_AUDIO];
  return (v > 0 && v < nTrAud) ? TRAUD_COD[v] : "";
}
int ajustes_trailer_fonte(void) {
  int v = valor[AJ_TRAILER_FONTE];
#ifdef NV_TRAILERIO
  if (v == 3) return TRF_TRAILERIO;
#endif
  return (v >= 0 && v < nValores(AJ_TRAILER_FONTE)) ? v : TRF_AUTO;
}
int  ajustes_envio_auto(void)         { return lig(AJ_ENVIO_AUTO); }
int  ajustes_vaitocar(void)           { return lig(AJ_VAITOCAR); }
int  ajustes_menu_explorar(void)      { return lig(AJ_MENU_EXPLORAR); }
int  ajustes_menu_guia(void)          { return lig(AJ_MENU_GUIA); }
int  ajustes_menu_agenda(void)        { return lig(AJ_MENU_AGENDA); }
int  ajustes_menu_perfil(void)        { return lig(AJ_MENU_PERFIL); }
int  ajustes_menu_esportes(void)      { return lig(AJ_MENU_ESPORTES); }
int  ajustes_gpu_efeitos(void) { return valor[AJ_GPU_EFEITOS]; }
int  ajustes_itens_fileira(void) {
  static const int N[] = { 12, 18, 24 };
  int i = valor[AJ_ITENS_FILEIRA];
  if (i < 0 || i >= (int)(sizeof N / sizeof *N) || SEGURO) i = 0;
  return N[i];
}
int  ajustes_trailer_cartaz(void) {
  // Sem dependencia aqui: cada modo decide na home se o cartaz em foco serve
  // (home.c, cartaoTrailerServe). O "so com expandir ou cartaz deitado" do web
  // virou a regra do modo No card para cartaz EM PE.
  int v = valor[AJ_FOCO_TRAILER];
  if (SEGURO || trailerHeroVetado || v < AJ_TRAILER_CARTAZ_DESLIGADO || v > AJ_TRAILER_CARTAZ_CARD) return AJ_TRAILER_CARTAZ_DESLIGADO;
  return v;
}
// A CHAVE VELHA "focusedPosterBackdropTrailerEnabled" (V_LIGA: 0 = Ligado) vira
// o modo de hoje. Ligado tocava o trailer no retangulo da arte do destaque —
// o lugar do Tela cheia (que agora tambem esconde as fileiras, como o trailer
// do destaque). Ligado com a dependencia de entao desligada (cartaz em pe sem
// Expandir) nao tocava nada: continua sem tocar. Chamar com o arquivo inteiro
// lido (expandir e cartaz deitado podem vir depois da chave velha).
#ifdef NV_TPK
// A conversao de DTS/TrueHD do .tpk virou UMA linha (Desligado / 5.1 /
// Estereo, dtsTpkLocal). Antes eram duas: "DTS convertido em" (dtsSaidaLocal:
// 0 = Estereo, 1 = 5.1) e o teste de entrega (dtsTpkModoLocal: 5 = Desligado,
// os outros = algum modo ligado). Desligado continua desligado; senao a saida
// de antes; sem nada, o padrao (5.1).
static int dtsTpkMigrar(int modoAntigo, int saidaAntiga) {
  if (modoAntigo == 5) return 0;
  if (saidaAntiga == 0) return 2;
  return 1;
}
#endif

static int focoTrailerMigrar(int antigo) {
  if (antigo != 0) return AJ_TRAILER_CARTAZ_DESLIGADO;
  return (lig(AJ_EXPANDIR) || valor[AJ_LANDSCAPE] == 0) ? AJ_TRAILER_CARTAZ_CHEIA
                                                       : AJ_TRAILER_CARTAZ_DESLIGADO;
}
void ajustes_definir_vaitocar(int ligado) { valor[AJ_VAITOCAR] = ligado ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
void ajustes_definir_envio_auto(int ligado) { valor[AJ_ENVIO_AUTO] = ligado ? 0 : 1; AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar()); }
// ARTE DO DESTAQUE ESCOLHIDA PELO DIAGNOSTICO, e so depois de a pessoa ver a
// proposta na tela e apertar OK no botao (diagnostico.c): nunca sozinho. Os
// dois ajustes sao locais (ver somenteDesteAparelho), entao nao ha blob de conta para
// avisar. `fonte` e o indice ARTEHERO_* de V_HERO_FONTE; fora da faixa fica.
void ajustes_definir_destaque(int fonte, int diferente) {
  if (fonte >= 0 && fonte < (int)(sizeof V_HERO_FONTE / sizeof *V_HERO_FONTE))
    valor[AJ_HERO_FUNDO] = fonte;
  valor[AJ_HERO_ARTE_DIF] = diferente ? 0 : 1;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
int ajustes_notas_home(void)          { return valor[AJ_NOTAS_HOME] == 0; }
int ajustes_local_descobrir(void)     { return valor[AJ_DESCOBRIR]; }
int ajustes_descobrir_na_busca(void)  { return valor[AJ_DESCOBRIR] == 0; }

int ajustes_cw_ligado(void)           { return lig(AJ_CW_LIGADO); }
int ajustes_cw_ok_toca(void)          { return valor[AJ_CW_OK] == 0; }
// #1307: preferencia desta TV, independente da acao de OK; valor[] so espelha a linha da UI.
static int cwRetomarAuto;
int ajustes_cw_retomar_auto(void) { return cwRetomarAuto; }
int ajustes_cw_retomar_auto_definir(int ligado) {
  int anterior = cwRetomarAuto, espelhoAnterior = valor[AJ_CW_RETOMAR_AUTO];
  if (ligado != 0 && ligado != 1) return 0;
  if (anterior == ligado) {
    valor[AJ_CW_RETOMAR_AUTO] = ligado ? 0 : 1;
    return 1;
  }
  valor[AJ_CW_RETOMAR_AUTO] = ligado ? 0 : 1;
  cwRetomarAuto = ligado;
  if (gravar()) return 1;
  cwRetomarAuto = anterior;
  valor[AJ_CW_RETOMAR_AUTO] = espelhoAnterior;
  return 0;
}
int ajustes_cw_estilo(void)           { return valor[AJ_CW_ESTILO]; }
int ajustes_cw_fonte(void)            { return valor[AJ_CW_FONTE]; }
int ajustes_cw_thumb_episodio(void)   { return lig(AJ_CW_THUMB); }
int ajustes_cw_desfocar_proximo(void) { return lig(AJ_CW_BLUR_PROX); }
int ajustes_cw_do_episodio_mais_alto(void) { return lig(AJ_CW_FURTHEST); }
int ajustes_cw_mostrar_nao_exibidos(void)  { return lig(AJ_CW_NAO_EXIBIDOS); }
int ajustes_cw_ordem(void)            { return valor[AJ_CW_ORDEM]; }
int ajustes_cw_retido_tambem(void)    { return lig(AJ_CW_RETIDO_TAMBEM); }
int ajustes_ps_continuar(void)        { return lig(AJ_PS_CONTINUAR); }
int ajustes_ps_tamanho(void)          { int v = valor[AJ_PS_TAMANHO]; return v >= 0 && v <= 2 ? v : 1; }
#ifdef NV_TPK
int ajustes_dts_ac3(void)             { return valor[AJ_DTS_AC3] == 1; }
int ajustes_dts_original(void)        { return 0; }
int ajustes_dts_desligado(void)       { return valor[AJ_DTS_AC3] == 0; }
#else
int ajustes_dts_ac3(void)             { return valor[AJ_DTS_AC3] == 2; }
int ajustes_dts_original(void)        { return valor[AJ_DTS_AC3] == 0; }
int ajustes_dts_desligado(void)       { return valor[AJ_DTS_AC3] == 3; }
#endif
// .tpk: HLS (o TS continuo e so a troca automatica de video_tpk.c) ou desligado.
int ajustes_dts_tpk_modo(void) {
#ifdef NV_TPK
  return valor[AJ_DTS_AC3] == 0 ? DTSTPK_DESLIGADO : DTSTPK_HLS;
#else
  return DTSTPK_DESLIGADO;
#endif
}
// Farol #16 (CONVERTER_AUDIO): o valor CRU de AJ_DTS_AC3 para o par fazer/desfazer
// devolver exatamente o que estava. .tpk: 0 desligado, 1 5.1, 2 Estereo AAC
// (os dois sao HLS); LG: 0 original, 1 AAC, 2 AC3, 3 desligado. Fora do
// intervalo da build, nao grava.
int ajustes_dts_valor(void) { return valor[AJ_DTS_AC3]; }
void ajustes_dts_definir(int v) {
  const int maximo = N_DTS_SAIDA - 1;   // .tpk: 2; LG: 3
  if (v < 0 || v > maximo || valor[AJ_DTS_AC3] == v) return;
  valor[AJ_DTS_AC3] = v;
  AJ_COM_ORIGEM(AJLOG_CENTRAL, gravar());
}
int ajustes_dv_mkv(void)              { return lig(AJ_DV_MKV) && !ajustes_farol_hdr_off_ativo(); }
int ajustes_dv7(void) { return lig(AJ_DV7) && !ajustes_farol_hdr_off_ativo(); }
int ajustes_dv7_mapping(void) { return lig(AJ_DV7_MAPPING); }
int ajustes_mp4_bd_test(void) {
#if defined(NV_WEBOS) && defined(NV_DV7_CONVERSION) && defined(NV_MP4_BD_TEST) && !defined(NV_TPK) && !defined(NV_ANDROID)
  return lig(AJ_MP4_BD_TEST);
#else
  return 0;
#endif
}
int ajustes_dv_audio(void) { int v = valor[AJ_DV_AUDIO]; return v >= 0 && v <= 2 ? v : 0; }
int ajustes_audio_externo(void) { return lig(AJ_EXT_AUDIO); }
int ajustes_audio_externo_ocultar_fora_cache(void) { return valor[AJ_EXT_AUDIO_CACHE] == 1; }
int ajustes_audio_externo_passo(void) { return valor[AJ_EXT_AUDIO_PASSO] == 0 ? 10 : valor[AJ_EXT_AUDIO_PASSO] == 2 ? 100 : 50; }
int ajustes_audio_externo_avisar_grande(void) { return lig(AJ_EXT_AUDIO_GRANDE); }
int ajustes_audio_externo_so_audio(void) { return valor[AJ_EXT_AUDIO_MODO] == 1; }
int ajustes_audio_externo_serie(void) { return lig(AJ_EXT_AUDIO_SERIE); }
int ajustes_audio_externo_seguir(void) { return lig(AJ_EXT_AUDIO_SEGUIR); }
int ajustes_audio_externo_aviso(void) { return lig(AJ_EXT_AUDIO_AVISO); }
int ajustes_audio_externo_auto(void) { return lig(AJ_EXT_AUDIO_AUTO); }
int ajustes_audio_externo_ocultar_copias(void) { return lig(AJ_EXT_AUDIO_COPIAS); }
int ajustes_audio_externo_ordem_addon(void) { return lig(AJ_EXT_AUDIO_ORDEM); }
int ajustes_hdr10p_strip(void) { return lig(AJ_HDR10P_STRIP); }
int ajustes_hist_conta(void)          { return lig(AJ_HIST_CONTA); }
int ajustes_social(void)              { return lig(AJ_SOCIAL); }
// socialLocal de OUTRO perfil desta TV (#643): sem mexer em valor[] do ativo.
// Sem copia em disco = padrao do ajuste (ligado).
int ajustes_social_perfil(int perfil) {
  int v[AJ_N];
  char tem[AJ_N];
  if (perfil <= 0) return 0;
  if (perfil == perfis_ativo() && !edPerfil) return lig(AJ_SOCIAL);
  memcpy(v, valorPadrao, sizeof v);
  perfilLerVetor(perfil, v, tem);
  return v[AJ_SOCIAL] == 0;
}
static int amigosEstiloPrevia = -1;
static unsigned amigosEstiloRev = 1;
static int amigosEstiloMigrar(int v) {
  switch (v) {
    case 1: case 2: return 1;
    case 3: case 5: return 2;
    default: return 0;
  }
}
int ajustes_amigos_estilo(void) {
  return amigosEstiloPrevia >= 0 ? amigosEstiloPrevia : valor[AJ_AMIGOS_ESTILO];
}
void ajustes_previa_amigos_estilo(int estilo, int salvar);
unsigned ajustes_amigos_estilo_rev(void);
void ajustes_previa_amigos_estilo(int estilo, int salvar) {
  if (estilo < 0 || estilo >= 3) {
    if (amigosEstiloPrevia >= 0) { amigosEstiloPrevia = -1; amigosEstiloRev++; }
    return;
  }
  if (salvar) {
    amigosEstiloPrevia = -1;
    if (valor[AJ_AMIGOS_ESTILO] != estilo) {
      valor[AJ_AMIGOS_ESTILO] = estilo;
      if (!edPerfil && perfis_ativo() == herdPerfil) herdado[AJ_AMIGOS_ESTILO] = 0;
      protegerLocais();
      gravar();
      if (!edPerfil && perfis_ativo() > 0) perfilGravarVetor(perfis_ativo(), valor);
    }
    amigosEstiloRev++;
    return;
  }
  if (amigosEstiloPrevia != estilo) {
    amigosEstiloPrevia = estilo;
    amigosEstiloRev++;
  }
}
unsigned ajustes_amigos_estilo_rev(void) {
  return amigosEstiloRev ^ ((unsigned)(ajustes_amigos_estilo() + 1) * 2654435761u);
}
// Espaco da Home em fracao do valor medido. Fora da faixa do NUM (arquivo torto)
// volta para dentro dela; 0 (arquivo sem a chave) nao chega aqui: o padrao e 100.
float ajustes_espaco_fator(int pct) {
  return (pct < 50 ? 50 : pct > 300 ? 300 : pct) / 100.0f;
}
float ajustes_espaco_fileiras(void) { return ajustes_espaco_fator(valor[AJ_ESPACO_FILEIRAS]); }
float ajustes_espaco_titulos(void)  { return ajustes_espaco_fator(valor[AJ_ESPACO_TITULOS]); }
// O piso do Continuar assistindo, em %. Fora da faixa do NUM (arquivo torto) volta para
// dentro dela; nunca passa do Percentual assistido, que fecharia a faixa.
int ajustes_cw_minimo(void) {
  int v = valor[AJ_CW_MINIMO], c = ajustes_cw_concluido();
  v = v < 1 ? 1 : v > 20 ? 20 : v;
  return v >= c ? c - 1 : v;
}
int ajustes_cw_concluido(void) {
  int v = valor[AJ_CW_CONCLUIDO];
  return v < 70 ? 70 : v > 98 ? 98 : v;   // a faixa do NUM, se o arquivo vier torto
}

int ajustes_desfocar_nao_assistidos(void) { return lig(AJ_DET_BLUR_NAO_VISTOS); }
void ajustes_detalhe_alternar_spoilers(void) { valor[AJ_DET_BLUR_NAO_VISTOS]=!valor[AJ_DET_BLUR_NAO_VISTOS]; gravar(); }
int ajustes_botao_trailer(void)       { return lig(AJ_DET_TRAILER); }
int ajustes_meta_externo(void)        { return lig(AJ_DET_META_EXT); }
int ajustes_meta_so_cinemeta(void)    { return lig(AJ_DET_SO_CINEMETA); }

int   ajustes_expandir_poster(void)   { return lig(AJ_EXPANDIR); }
float ajustes_expandir_poster_atraso(void) { return (float)valor[AJ_EXPANDIR_ATRASO]; }
int   ajustes_navegacao_horizontal_rapida(void) { return lig(AJ_NAV_RAPIDA); }
int   ajustes_borda_foco(void) { return 0; }

int   ajustes_profundidade(void)      { return lig(AJ_PROF); }
float ajustes_profundidade_borda(void)     { return valor[AJ_PROF_BORDA] / 100.0f; }
float ajustes_profundidade_brilho(void)    { return valor[AJ_PROF_BRILHO] / 100.0f; }
float ajustes_profundidade_cobertura(void) { return valor[AJ_PROF_COBERTURA] / 100.0f; }

int   ajustes_largura_poster_dp(void) { return valor[AJ_LARGURA_DP]; }
int   ajustes_raio_poster_dp(void)    { return valor[AJ_RAIO_DP]; }
// 0 baixa, 1 padrao, 2 alta. Quem consome sao tex_cache (teto de decodificacao)
// e artehero (qual url pedir para a arte de tela cheia).
int   ajustes_qualidade_imagem(void)  { return SEGURO && valor[AJ_QUALIDADE_IMG] == 2 ? 1 : valor[AJ_QUALIDADE_IMG]; }
// dpToPx = 2 em buildModernHomeSizingStyle. 12dp -> 24px, que e o raio medido.
float ajustes_raio_poster_px(void)    { return (float)valor[AJ_RAIO_DP] * 2.0f; }

// A regra do web, e nao dois layouts: o conteudo tem sempre 104 de recuo e a
// rail acrescenta os 144 dela quando esta fixa.
float ajustes_conteudo_x(void) {
  if (layout_desktop_ativo()) return NV_DESKTOP_RAIL_W + fmaxf(96.0f, NV_TELA_W * .05f);
  return ajustes_rail_largura_fixa() + NV_CONTENT_PAD;
}
// A RAIL FIXA segue a pilula de icones que o menu desenha (menu.c, layouts
// Moderna e Padrao do Glass UI): o conteudo comeca NV_MENU_RAIL_VAO depois da
// borda direita dela — sem sobrepor e sem o vao largo da rail antiga de 144.
// O menu desenha numa escala FIXA (90 %, menu.c), que nao segue o Tamanho da
// interface: a borda ja esta em px da tela REAL.
float ajustes_rail_largura_fixa(void) {
  if (layout_desktop_ativo()) return NV_DESKTOP_RAIL_W;
  float borda;
  // Layout Dinamica: a barra e a pilula da Apple TV (menu.c), sem rail fixa.
  if (ajustes_home_layout() == HOME_LAYOUT_DINAMICA) return 0.0f;
  if (ajustes_rail_recolhida() || ajustes_menu_topo()) return 0.0f;
  borda = ajustes_home_layout() == HOME_LAYOUT_PADRAO ? NV_MENU_RAIL_BORDA_PADRAO
                                                      : NV_MENU_RAIL_BORDA_MODERNA;
  // The menu grows with the text scale (menuEscala, menu.c): real-space callers
  // (diagnostico, social) get that real width; a layer that already carries
  // the text scale (every layer when it is on) keeps the constants in its own
  // units.
  return borda * (gfx_escala() != 1.0f ? 1.0f : gfx_escala_txt()) + NV_MENU_RAIL_VAO - NV_CONTENT_PAD;
}
void ajustes_area_conteudo(float padEsq, float padDir, float *x, float *w) {
  // Margins are real pixels; return coordinates in the active text layer.
  float s = gfx_escala_tela_txt();
  float x0 = (ajustes_rail_largura_fixa() + padEsq) / s;
  if (x) *x = x0;
  if (w) *w = (NV_LAYOUT_REAL_W - padDir) / s - x0;
}
const char *ajustes_qualidade(void)   { return V_QUALIDADE[valor[AJ_QUALIDADE]]; }

// --- Integracoes ------------------------------------------------------------
//
// TMDB: cada sub-toggle vale sozinho, mas o CONSUMIDOR so deve ler
// `ajustes_tmdb_*` DEPOIS do portao — `desc_chave_tmdb()` devolve "" quando
// ajustes_tmdb_ligado() e 0, e sem chave nenhum pedido ao TMDB sai. Ainda
// assim os acessores ja retornam 0 com o master desligado, para quem os usar
// nao precisar lembrar da segunda pergunta.
int ajustes_tmdb_ligado(void)         { return lig(AJ_TMDB_LIGADO); }
// Codigo no formato da API do TMDB ("pt-BR", "en-US"). "Da interface" (0)
// segue o idioma do app, que e o comportamento que desc_tmdb_idioma() sempre
// teve.
// "" = automatico; senao o codigo de 2 letras do pais (ver V_EPG_PAIS).
int ajustes_guia_ordem(void) { return valor[AJ_GUIA_ORDEM]==1; }
int ajustes_guia_fonte(void) { return valor[AJ_GUIA_FONTE]; }
const char *ajustes_epg_pais(void) {
  static char c[3];
  int v = valor[AJ_EPG_PAIS];
  if (v <= 0 || v >= AJ_N_EPG_PAIS) return "";
  c[0] = V_EPG_PAIS[v][0]; c[1] = V_EPG_PAIS[v][1]; c[2] = 0;
  return c;
}

const char *ajustes_tmdb_idioma(void) {
  static const char *L[] = {
    NULL, "pt-BR", "en-US", "es-ES", "fr-FR", "de-DE", "it-IT", "pt-PT",
    "ja-JP", "ko-KR", "zh-CN", "ro-RO", "uk-UA", "ru-RU",
    "nl-NL", "pl-PL", "tr-TR", "sv-SE", "da-DK", "nb-NO", "cs-CZ", "sk-SK",
    "sl-SI", "hu-HU", "lt-LT", "bs-BA", "sr-RS", "bg-BG", "el-GR", "id-ID",
    "vi-VN", "zh-TW", "ar-SA", "es-MX", "ca-ES"
  };
  int v = valor[AJ_TMDB_IDIOMA];
  if (v < 0 || v >= (int)(sizeof L / sizeof *L)) v = 0;
  // "Da interface" resolve AQUI, na hora de perguntar, e nao na gravacao:
  // trocar o idioma do app tem de refletir sem tocar neste ajuste.
  if (!L[v]) {
    switch (ajustes_idioma()) {
      case IDIOMA_EN: return "en-US";
      case IDIOMA_RO: return "ro-RO";
      case IDIOMA_UK: return "uk-UA";
      case IDIOMA_RU: return "ru-RU";
      case IDIOMA_FR: return "fr-FR";
      case IDIOMA_DE: return "de-DE";
      case IDIOMA_ES: return "es-ES";
      case IDIOMA_IT: return "it-IT";
      case IDIOMA_NL: return "nl-NL";
      case IDIOMA_PL: return "pl-PL";
      case IDIOMA_TR: return "tr-TR";
      case IDIOMA_PTPT: return "pt-PT";
      case IDIOMA_SV: return "sv-SE";
      case IDIOMA_DA: return "da-DK";
      case IDIOMA_NO: return "nb-NO";    // o TMDB chama o bokmal de "nb"
      case IDIOMA_CS: return "cs-CZ";
      case IDIOMA_SK: return "sk-SK";
      case IDIOMA_SL: return "sl-SI";
      case IDIOMA_HU: return "hu-HU";
      case IDIOMA_LT: return "lt-LT";
      case IDIOMA_BS: return "bs-BA";
      case IDIOMA_SR: return "sr-RS";
      case IDIOMA_BG: return "bg-BG";
      case IDIOMA_EL: return "el-GR";
      case IDIOMA_ID: return "id-ID";
      case IDIOMA_VI: return "vi-VN";
      case IDIOMA_JA: return "ja-JP";
      case IDIOMA_ZHCN: return "zh-CN";
      case IDIOMA_ZHTW: return "zh-TW";
      case IDIOMA_AR: return "ar-SA";
      case IDIOMA_CA: return "ca-ES";
      default:        return "pt-BR";
    }
  }
  return L[v];
}
#define TMDB_USA(op) (lig(AJ_TMDB_LIGADO) && lig(op))
int ajustes_tmdb_arte(void)           { return TMDB_USA(AJ_TMDB_ARTE); }
int ajustes_tmdb_poster(void) {
  return __atomic_load_n(&tmdbPosterEspelho, __ATOMIC_ACQUIRE) && ajustes_tmdb_arte();
}
int ajustes_tmdb_basico(void)         { return TMDB_USA(AJ_TMDB_BASICO); }
int ajustes_tmdb_ficha(void)          { return TMDB_USA(AJ_TMDB_FICHA); }
int ajustes_tmdb_datas(void)          { return TMDB_USA(AJ_TMDB_DATAS); }
int ajustes_tmdb_elenco(void)         { return TMDB_USA(AJ_TMDB_ELENCO); }
int ajustes_tmdb_prod(void)           { return TMDB_USA(AJ_TMDB_PROD); }
int ajustes_tmdb_redes(void)          { return TMDB_USA(AJ_TMDB_REDES); }
int ajustes_tmdb_eps(void)            { return TMDB_USA(AJ_TMDB_EPS); }
int ajustes_tmdb_trailers(void)       { return TMDB_USA(AJ_TMDB_TRAILERS); }
int ajustes_tmdb_mais(void)           { return TMDB_USA(AJ_TMDB_MAIS); }
int ajustes_tmdb_col(void)            { return TMDB_USA(AJ_TMDB_COL); }
int ajustes_tmdb_cw(void)             { return TMDB_USA(AJ_TMDB_CW); }

int ajustes_mdblist_ligado(void)      { return lig(AJ_MDB_LIGADO); }
// `fonte` e um ExFonte de extras.h (a ordem dele, nao a das linhas aqui).
// NAO combina com o master de proposito: o master corta a CONSULTA ao mdbList,
// e as notas Trakt/IMDb que o app tem por conta propria (sem chave nenhuma)
// nao sao dados do mdbList — esconde-las junto seria punir o usuario pelo que
// outro servico faz. Cada show_* continua valendo sobre a sua fonte.
int ajustes_mdblist_fonte(int fonte) {
  static const int OP[] = {
    AJ_MDB_TRAKT, AJ_MDB_IMDB, AJ_MDB_TMDB, AJ_MDB_TOMATES,
    AJ_MDB_AUDIENCIA, AJ_MDB_META, AJ_MDB_LETTER,
    // As quatro seguintes: usuarios do Metacritic segue o interruptor do
    // Metacritic; MyAnimeList tem o dele (mdblist_show_mal). Roger Ebert e a
    // nota agregada NAO existem na conta — sao sempre "disponiveis" e quem
    // manda e a escolha da linha do titulo.
    AJ_MDB_META, AJ_MDB_MAL, -1, -1
  };
  if (fonte < 0 || fonte >= (int)(sizeof OP / sizeof *OP)) return 0;
  if (OP[fonte] < 0) return 1;
  return lig(OP[fonte]);
}

// A fonte entra na LINHA DO TITULO? Duas condicoes: a pessoa a ligou (aqui) E a
// fonte esta disponivel (mdblist_show_* da conta, via ajustes_mdblist_fonte —
// o mesmo interruptor que ja escondia o cartao da aba). Trakt e IMDb nao
// dependem do master do MDBList, como no resto do arquivo.
int ajustes_nota_titulo(int fonte) {
  static const int OP[EX_NFONTES] = {
    /* EX_TRAKT */ AJ_NT_TRAKT, /* EX_IMDB */ AJ_NT_IMDB, /* EX_TMDB */ AJ_NT_TMDB,
    /* EX_TOMATOES */ AJ_NT_TOMATES, /* EX_AUDIENCE */ AJ_NT_AUDIENCIA,
    /* EX_METACRITIC */ AJ_NT_META, /* EX_LETTERBOXD */ AJ_NT_LETTER,
    /* EX_METAUSER */ AJ_NT_METAUSER, /* EX_MAL */ AJ_NT_MAL,
    /* EX_EBERT */ AJ_NT_EBERT, /* EX_MDBSCORE */ AJ_NT_SCORE
  };
  if (fonte < 0 || fonte >= EX_NFONTES) return 0;
  return lig(OP[fonte]) && ajustes_mdblist_fonte(fonte);
}

// Which rating(s) the EPISODE cards show. 0 follows the title-line toggles
// (Trakt included); 1-4 pick IMDb / TMDB / both / none, the only per-episode sources.
int ajustes_nota_episodio(int fonte) {
  int m = valor[AJ_NT_EP];
  if (m <= 0 || m > 4) return ajustes_nota_titulo(fonte);
  return (fonte == EX_IMDB && (m == 1 || m == 3)) || (fonte == EX_TMDB && (m == 2 || m == 3));
}
int ajustes_teste_op_nota_ep(void) { return AJ_NT_EP; }

// Onde os ajustes ficam. Ate a versao anterior nada era gravado: mexer numa
// opcao valia so enquanto o app estivesse aberto, e voltar depois mostrava tudo
// no padrao — o que faz a tela inteira parecer decorativa.
static char dirAjustes[512];
static int memoriaEscolhida;   // so a confirmacao da opcao marca uma escolha explicita


// Valores LITERAIS que o app web grava nas opcoes que nao sao booleanas. A
// ordem casa, uma a uma, com a do vetor de rotulos correspondente — e essa
// correspondencia e o contrato: mexer num vetor sem mexer no outro troca o
// ajuste da pessoa em silencio. Todos conferidos no codigo do app web.
static const char *W_DESCOBRIR[] = { "in_search", "in_sidebar", "off", NULL };
static const char *W_NOTAS[]     = { "SHOW_ALL", "HIDE_ALL", NULL };
static const char *W_CW[]        = { "card", "wide", "poster", NULL };
static const char *W_CW_ORDEM[]  = { "default", "streaming_style", "split_upcoming", NULL };
// `tmdb_language` chega da conta ja cortado na BASE ("pt", "en" — ver
// normalizeTmdbLanguageForAndroid no web). Posicional com V_TMDB_LING: "pt"
// vira Portugues (Brasil), e pt-PT e inalcancavel pelo blob — fica como
// escolha local apenas. O indice 0 e um sentinela: a conta sempre manda um
// idioma de verdade, e um idioma que a lista nao tem (digamos "nl") mantem o
// valor atual em vez de inventar um.
static const char *W_TMDB_LING[] = {
  "interface", "pt", "en", "es", "fr", "de", "it", "pt-pt", "ja", "ko", "zh",
  "ro", "uk", "ru",
  "nl", "pl", "tr", "sv", "da", "no", "cs", "sk", "sl", "hu", "lt", "bs", "sr",
  "bg", "el", "id", "vi", "zh-tw", "ar", "es-419", "ca", NULL
};

// Indice de W_TMDB_LING para o texto da conta: exato, senao pela base antes do
// '-' ("pt-BR" -> "pt"). -1 se a lista nao tem.
static int igualSemCaixa(const char *a, const char *b);
static int indiceTmdbLing(const char *texto) {
  const char *const *lit = W_TMDB_LING;
  char base[16]; int k; const char *h = strchr(texto, '-');
  for (k = 0; lit[k]; k++) if (!igualSemCaixa(lit[k], texto)) return k;
  if (h && h > texto && (size_t)(h - texto) < sizeof base) {
    memcpy(base, texto, (size_t)(h - texto)); base[h - texto] = 0;
    for (k = 1; lit[k]; k++) if (!igualSemCaixa(lit[k], base)) return k;
  }
  return -1;
}

// `heroSectionEnabled` -> `hero_section_enabled`. Uma sequencia de maiusculas
// conta como uma palavra so (`homeImdbRatingsVisibility` ->
// `home_imdb_ratings_visibility`, e nao `home_i_m_d_b_...`).
static void camelParaSnake(const char *src, char *dst, size_t tam) {
  size_t w = 0;
  int i;
  for (i = 0; src[i] && w + 2 < tam; i++) {
    int alto = src[i] >= 'A' && src[i] <= 'Z';
    if (alto && w > 0) {
      int anteriorBaixo = src[i - 1] >= 'a' && src[i - 1] <= 'z';
      int anteriorDigito = src[i - 1] >= '0' && src[i - 1] <= '9';
      int proximoBaixo = src[i + 1] >= 'a' && src[i + 1] <= 'z';
      if (anteriorBaixo || anteriorDigito || proximoBaixo) dst[w++] = '_';
    }
    dst[w++] = alto ? (char)(src[i] - 'A' + 'a') : src[i];
  }
  dst[w] = 0;
}

static int igualSemCaixa(const char *a, const char *b) {
  for (; *a && *b; a++, b++) {
    char x = (*a >= 'A' && *a <= 'Z') ? (char)(*a - 'A' + 'a') : *a;
    char y = (*b >= 'A' && *b <= 'Z') ? (char)(*b - 'A' + 'a') : *b;
    if (x != y) return 1;
  }
  return *a || *b;   // 0 quando iguais, como strcmp
}

static const char *const *literaisDe(int op) {
  switch (op) {
    case AJ_DESCOBRIR:  return W_DESCOBRIR;
    case AJ_NOTAS_HOME: return W_NOTAS;
    // AJ_CW_FONTE NAO TEM LITERAIS DO WEB, e devolvia W_CW ("card", "wide",
    // "poster") — copia da linha de baixo. Nao mordia porque a chave e local
    // (cwFonteLocal nunca esta no blob) e somenteDesteAparelho a barra na
    // subida; mas com o "Simkl" no indice 3 um blob com "cw_fonte_local":
    // "poster" viraria Simkl. Sem literais, texto desconhecido e "mantido".
    case AJ_CW_ESTILO:  return W_CW;
    case AJ_CW_ORDEM:   return W_CW_ORDEM;
    case AJ_TMDB_IDIOMA: return W_TMDB_LING;
    case AJ_TEMA:       return W_TEMA;
    case AJ_FONTE_ESCOPO: return W_FONTE_ESCOPO;
    default:            return NULL;
  }
}

static int limita(int op, int v) {
  const Opcao *o = &OPCOES[op];
  if (o->tipo == OP_ESCOLHA) return (v >= 0 && v < nValores(op)) ? v : valor[op];
  if (o->tipo == OP_NUMERO)  return v < o->min ? o->min : (v > o->max ? o->max : v);
  return valor[op];
}

// CHAVE PESSOAL DO FANART.TV. Mora em fanart.txt na pasta de dados (por
// aparelho, como o portal IPTV), nunca no ajustes.txt nem na conta, e so
// aparece mascarada. Quem usa e artereserva.c (fonte "fanart.tv" do destaque).
static char fanartChave[64];
static void fanartAplicar(void) {
  arte_fonte_chave_fanart(fanartChave);
  artehero_fanart_disponivel(fanartChave[0] != 0);
}
static void fanartCarregar(void) {
  char *t = dados_ler("fanart.txt");
  size_t i, k = 0;
  fanartChave[0] = 0;
  // So hexadecimal: e o formato da chave pessoal, e assim uma linha torta no
  // arquivo nao vira cabecalho nem pedaco de url.
  for (i = 0; t && t[i] && k + 1 < sizeof fanartChave; i++)
    if ((t[i] >= '0' && t[i] <= '9') || (t[i] >= 'a' && t[i] <= 'f')) fanartChave[k++] = t[i];
  fanartChave[k] = 0;
  free(t);
  fanartAplicar();
}
static void fanartDefinir(const char *txt) {
  size_t i, k = 0;
  char nova[64];
  for (i = 0; txt && txt[i] && k + 1 < sizeof nova; i++)
    if ((txt[i] >= '0' && txt[i] <= '9') || (txt[i] >= 'a' && txt[i] <= 'f')) nova[k++] = txt[i];
  nova[k] = 0;
  snprintf(fanartChave, sizeof fanartChave, "%s", nova);
  // Campo vazio = esquecer a chave.
  if (fanartChave[0]) dados_gravar("fanart.txt", fanartChave);
  else dados_apagar("fanart.txt");
  fanartAplicar();
}
static const char *fanartMascarada(void) {
  static char m[24];
  size_t n = strlen(fanartChave);
  if (!n) return i18n("Não configurado");
  snprintf(m, sizeof m, "····%s", n > 4 ? fanartChave + n - 4 : "");
  return m;
}

// CLIENT ID DO ANIME-SKIP (feat/mkv-chapter-segments): o da PESSOA, em
// animeskip.txt (dados), como a chave do fanart.tv — nunca no ajustes.txt.
// Vazio volta ao da conta Nuvio (sync.c -> segfontes_animeskip_id_conta).
static char animeskipId[96];
static void animeskipLimpar(char *dst, size_t n, const char *t) {
  size_t i, k = 0;
  for (i = 0; t && t[i] && k + 1 < n; i++)
    if ((t[i] >= '0' && t[i] <= '9') || (t[i] >= 'a' && t[i] <= 'z') ||
        (t[i] >= 'A' && t[i] <= 'Z') || t[i] == '-' || t[i] == '_') dst[k++] = t[i];
  dst[k] = 0;
}
static void animeskipCarregar(void) {
  char *t = dados_ler("animeskip.txt");
  animeskipLimpar(animeskipId, sizeof animeskipId, t);
  free(t);
  segfontes_animeskip_id_local(animeskipId);
}
static void animeskipDefinir(const char *txt) {
  animeskipLimpar(animeskipId, sizeof animeskipId, txt);
  if (animeskipId[0]) dados_gravar("animeskip.txt", animeskipId);
  else dados_apagar("animeskip.txt");
  segfontes_animeskip_id_local(animeskipId);
}
static const char *animeskipMascarado(void) {
  static char m[24];
  char conta[96];
  size_t n = strlen(animeskipId);
  if (!n) return segfontes_animeskip_id(conta, sizeof conta)[0] ? i18n("Da conta Nuvio") : i18n("Não configurado");
  snprintf(m, sizeof m, "····%s", n > 4 ? animeskipId + n - 4 : "");
  return m;
}

// Chave PESSOAL do Gemini ("O que eu perdi?"): gemini.txt (dados), por
// aparelho, como a do fanart.tv. Nunca no ajustes.txt, na conta nem em log;
// so sai daqui no cabecalho do pedido ao Google (perdifio.c).
static char geminiChave[96];
static void geminiCarregar(void) {
  char *t = dados_ler("gemini.txt");
  perdi_chave_limpar(t, geminiChave, sizeof geminiChave);
  if (perdi_chave_consertar(geminiChave, sizeof geminiChave)) dados_gravar("gemini.txt", geminiChave);
  free(t);
}
static void geminiDefinir(const char *txt) {
  perdi_chave_limpar(txt, geminiChave, sizeof geminiChave);
  if (geminiChave[0]) dados_gravar("gemini.txt", geminiChave);
  else dados_apagar("gemini.txt");
  pecatv_recarregar_chave();
}
static const char *geminiMascarada(void) {
  static char m[24];
  size_t n = strlen(geminiChave);
  if (!n) return i18n("Não configurado");
  snprintf(m, sizeof m, "····%s", n > 4 ? geminiChave + n - 4 : "");
  return m;
}
int ajustes_perdi(void) { return valor[AJ_PERDI] == 0 && geminiChave[0] != 0; }
const char *ajustes_perdi_chave(void) { return geminiChave; }
// Outra tela gravou gemini.txt (a pagina do "Peca como fala" no celular):
// relê para o "O que eu perdi?" usar a mesma chave sem reabrir o app.
void ajustes_gemini_recarregar(void) { geminiCarregar(); }
// #1538: 0 = da posicao atual em diante; 1 = episodio inteiro.
int ajustes_traducao_fluxo(void) { return valor[AJ_TRAD_FLUXO] == 1; }

// Somente a chave propria em seekr.txt, local e mascarada. Remover a chave
// desliga o uso efetivo; os limites sao os do plano da pessoa no Seekr.
static const char *seekrPedirChave(void) {
  return i18n("Use sua própria chave do Seekr, gratuita em seekr.tv.");
}
// OPENSEEK (openseek.h): o que falta para ligar as miniaturas por ele.
static const char *previaPedirCredencial(void) {
  if (previaLocal()) return "";
  if (!previaOpenSeek()) return seekrPedirChave();
  return openseek_endereco()[0] ? i18n("Pareie com o OpenSeek para ligar as miniaturas.")
                                : i18n("Informe o endereço do servidor OpenSeek.");
}
// Alfabeto do codigo OSP1 (CONTRACT-v1): sem 0/1/I/L/O; o hifen e opcional.
static const char *OS_ALFA_CODIGO = "23456789ABCDEFGHJKMNPQRSTUVWXYZ-";
static const char *openseekTexto(int op) {
  static char buf[192];
  char host[128];
  int st;
  if (!previaOpenSeek()) return "";   // escondidas com o Seekr
  if (op >= AJ_OPENSEEK_COMPART && op <= AJ_OPENSEEK_ULT) {
    OpenSeekCompartInfo ci;
    if (!openseek_compart_info(&ci)) return i18n("Nenhuma fonte compartilhada em uso");
    if (op == AJ_OPENSEEK_COMPART) {
      snprintf(buf, sizeof buf, "%s · %s%ld s", i18n(ci.rotulo), ci.offsetMs <= 0 ? "+" : "−",
               labs(ci.offsetMs) / 1000L);
      return buf;
    }
    return i18n("OK");
  }
  if (op == AJ_OPENSEEK_SERVIDOR) return openseek_endereco()[0] ? openseek_endereco() + 8 : i18n("Não configurado");
  st = openseek_status(host, sizeof host);
  if (op == AJ_OPENSEEK_PAREAR) {
    if (st == OSU_PAREANDO) return i18n(openseek_status_rotulo(OSU_PAREANDO));
    return openseek_pareado() ? i18n("OK pareia de novo") : i18n("OK pareia");
  }
  if (st == OSU_PAREADO) { snprintf(buf, sizeof buf, i18n("Pareado com %s"), host); return buf; }
  return i18n(openseek_status_rotulo(st));
}
static int seekrSalvarFalhou;
static const char *SEEKR_ALFA =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
static void seekrLimpar(char *dst, size_t n, const char *t) {
  size_t i, k = 0;
  for (i = 0; t && t[i] && k + 1 < n; i++)
    if (strchr(SEEKR_ALFA, t[i])) dst[k++] = t[i];
  dst[k] = 0;
}
static void seekrCarregar(void) {
  char *t;
  t = dados_ler("seekr.txt");
  seekrLimpar(seekrChave, sizeof seekrChave, t);
  free(t);
  seekr_chave_propria(seekrChave[0] != 0);
  seekr_definir_chave(seekrChave);
}
static void seekrDefinir(const char *txt) {
  char nova[sizeof seekrChave];
  seekrLimpar(nova, sizeof nova, txt);
  seekrSalvarFalhou = 0;
  if (!strcmp(nova, seekrChave)) return;
  if (nova[0] ? !dados_gravar("seekr.txt", nova) : !dados_apagar("seekr.txt")) {
    seekrSalvarFalhou = 1;
    return; // Keep the effective and durable old key consistent on failure.
  }
  snprintf(seekrChave, sizeof seekrChave, "%s", nova);
  seekr_chave_propria(seekrChave[0] != 0);
  seekr_definir_chave(seekrChave);
}
static const char *seekrMascarada(void) {
  static char m[24];
  size_t n = strlen(seekrChave);
  if (!n) return seekrPedirChave();
  snprintf(m, sizeof m, "····%s", n > 4 ? seekrChave + n - 4 : "");
  return m;
}
int ajustes_seekr_habilitado(void) { return valor[AJ_SEEKR_LIGADO] == 0; }
int ajustes_seekr_ligado(void) { return lig(AJ_SEEKR_LIGADO); }
int ajustes_miniatura_largura(void) { static const int w[] = {0,320,480,640}; int i=valor[AJ_MINIATURA_RES]; return w[i >= 0 && i <= 3 ? i : 0]; }
int ajustes_seekr_fita(void)   { return lig(AJ_SEEKR_FITA); }
int ajustes_seekr_ajuste_s(void) { return previaOpenSeek() || previaLocal() ? 0 : valor[AJ_SEEKR_AJUSTE]; }

// ENDERECO DO SERVIDOR P2P (p2p.h). Mora em p2p.txt na pasta de dados, por
// aparelho: e o IP de um PC/NAS da casa desta TV, sem sentido em outra.
static char p2pEndereco[200];
static void p2pCarregar(void) {
  char *t = dados_ler("p2p.txt");
  p2pEndereco[0] = 0;
  // Reaplica a normalizacao: arquivo editado a mao ou de outra versao nao pode
  // virar URL torta.
  if (t && !p2p_normalizar_url(t, p2pEndereco, sizeof p2pEndereco)) p2pEndereco[0] = 0;
  free(t);
}
const char *ajustes_p2p_url(void) { return p2pEndereco; }
int ajustes_definir_p2p_url(const char *texto) {
  char nova[200] = "";
  size_t i = 0;
  while (texto && (texto[i] == ' ' || texto[i] == '\t')) i++;
  if (texto && texto[i] && !p2p_normalizar_url(texto, nova, sizeof nova)) return 0;
  snprintf(p2pEndereco, sizeof p2pEndereco, "%s", nova);
  if (nova[0]) dados_gravar("p2p.txt", nova);
  else dados_apagar("p2p.txt");
  return 1;
}

// "TESTAR SERVIDOR P2P": p2p_testar espera ate P2P_PRAZO_TESTE s pela rede, e a
// TV nao pode parar de desenhar. Um fio por vez; ajustes_atualizar recolhe.
static pthread_t p2pFio;
static int p2pFioVivo;
static _Atomic int p2pTeste;            // 0 nunca/livre, 1 testando, 2 pronto
static int p2pTesteErro;
static char p2pTesteVersao[32];
static void *p2pTesteFio(void *u) {
  char v[32];
  int e = p2p_testar(v, sizeof v);
  (void)u;
  p2pTesteErro = e;
  snprintf(p2pTesteVersao, sizeof p2pTesteVersao, "%s", v);
  atomic_store_explicit(&p2pTeste, 3, memory_order_release);
  return NULL;
}
static void p2pTesteIniciar(void) {
  if (p2pFioVivo) return;
  atomic_store_explicit(&p2pTeste, 1, memory_order_release);
  if (pthread_create(&p2pFio, NULL, p2pTesteFio, NULL) != 0) {
    p2pTesteErro = P2P_ERR_SERVIDOR;
    atomic_store_explicit(&p2pTeste, 2, memory_order_release);
    return;
  }
  p2pFioVivo = 1;
}
static void p2pTesteRecolher(void) {
  if (p2pFioVivo && atomic_load_explicit(&p2pTeste, memory_order_acquire) == 3) {
    pthread_join(p2pFio, NULL);
    p2pFioVivo = 0;
    atomic_store_explicit(&p2pTeste, 2, memory_order_release);
  }
}
static const char *p2pTesteTexto(void) {
  static char buf[192];
  int e = atomic_load_explicit(&p2pTeste, memory_order_acquire);
  if (e == 0) return i18n("OK testa");
  if (e == 1 || e == 3) return i18n("testando…");
  switch (p2pTesteErro) {
    case P2P_OK:
      // Sem endereco o teste fala do motor embutido (p2p_testar ->
      // p2pmotor_resumo): versao e o teto DURO de disco que ele teria agora.
      if (!p2pEndereco[0] && p2pmotor_disponivel()) {
        char v[64], d[96];
        snprintf(v, sizeof v, "%s", p2pTesteVersao);
        { char *b = strstr(v, " /"); if (b) *b = 0; }   // "0.1.3 / libtorrent ..." -> "0.1.3"
        snprintf(d, sizeof d, "%s · %u MB", v, p2pmotor_teto_mb());
        snprintf(buf, sizeof buf, i18n("motor desta TV · versão %s"), d);
      } else
        snprintf(buf, sizeof buf, i18n("conectado · versão %s"), p2pTesteVersao);
      return buf;
    case P2P_ERR_SEM_ESPACO:  return i18n("Falta espaço livre na TV para o P2P");
    case P2P_ERR_DISCO:       return i18n("Não foi possível medir o espaço livre da TV");
    case P2P_ERR_DESLIGADO:
      // Sem endereco e sem motor neste pacote: dizer as duas coisas.
      return p2pmotor_disponivel() ? i18n("informe o endereço primeiro")
                                   : i18n("sem motor neste pacote · informe o endereço");
    case P2P_ERR_NAO_STREMIO: return i18n("respondeu, mas não é um servidor Stremio");
    default:                  return i18n("sem resposta do servidor");
  }
}

// As contas antigas permanecem em debrid.txt (compartilhadas). Optar por
// separadas guarda uma copia propria da conta+perfil; voltar a compartilhar
// nunca apaga essa copia nem altera o arquivo compartilhado.
static const char *DEB_SERV[5] = { "alldebrid", "alldebrid", "realdebrid", "torbox", "premiumize" };
static char debLocal[5][200];
static int debIdx(int op) {
  switch (op) {
    case AJ_DEBRID_AD: return 0;
    case AJ_DEBRID_RD: return 2;
    case AJ_DEBRID_TB: return 3;
    case AJ_DEBRID_PM: return 4;
    default: return -1;
  }
}
static const char *DEB_ALFA =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.";
static void debLimpar(char *dst, size_t n, const char *t) {
  size_t i, k = 0;
  for (i = 0; t && t[i] && k + 1 < n; i++)
    if (strchr(DEB_ALFA, t[i]) && t[i]) dst[k++] = t[i];
  dst[k] = 0;
}
static int debNomePerfil(char *dst, unsigned n, const char *base) {
  const char *u = sessao_usuario();
  size_t i, l = u ? strlen(u) : 0;
  int k;
  if (!dst || !n || !base || !*base || !l || l > 80) return 0;
  for (i = 0; i < l; i++)
    if (!strchr("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-", u[i])) return 0;
  k = snprintf(dst, n, "%s-%s-p%d.txt", base, u, perfis_ativo());
  return k >= 0 && (unsigned)k < n;
}
int ajustes_provedores_compartilhados(void) { return valor[AJ_PROVEDORES_ESCOPO] == 0; }
int ajustes_provedores_arquivo(char *dst, unsigned n, const char *base) {
  int k;
  if (!dst || !n || !base || !*base) return 0;
  if (!ajustes_provedores_compartilhados()) return debNomePerfil(dst, n, base);
  k = snprintf(dst, n, "%s.txt", base);
  return k >= 0 && (unsigned)k < n;
}
// Mesmo contrato de dados_gravar, com 0600 desde a criacao: as credenciais
// nunca passam por um arquivo temporario legivel por outros usuarios.
static int debGravarArquivo(const char *nome, const char *texto) {
  char caminho[640], tmp[660];
  int fd, ok = 0;
  size_t n = strlen(texto);
  if (!dados_caminho(caminho, sizeof caminho, nome)) return 0;
  snprintf(tmp, sizeof tmp, "%s.tmp.XXXXXX", caminho);
  dados_fs_travar();
  fd = mkstemp(tmp);
  if (fd >= 0) {
    ok = fchmod(fd, 0600) == 0 && write(fd, texto, n) == (ssize_t)n;
    if (close(fd) != 0) ok = 0;
    if (ok && rename(tmp, caminho) != 0) ok = 0;
    if (!ok) unlink(tmp);
  }
  dados_fs_liberar();
  if (ok) dados_marcar_sujo(0);
  return ok;
}
static int debGravarEm(const char *nome, const DebridConta *conta) {
  char out[4 * 256];
  size_t u = 0;
  int i, ok;
  out[0] = 0;
  for (i = 0; i < 4; i++) {
    static const char *const serv[] = { "realdebrid", "torbox", "premiumize", "alldebrid" };
    int k;
    if (!conta->chave[i][0]) continue;
    k = snprintf(out + u, sizeof out - u, "%s=%s\n", serv[i], conta->chave[i]);
    if (k < 0 || (size_t)k >= sizeof out - u) { memset(out, 0, sizeof out); return 0; }
    u += (size_t)k;
  }
  // Um arquivo vazio e uma escolha valida: este perfil nao quer chaves
  // locais. Nao remover, pois isso repetiria a copia do compartilhado.
  ok = debGravarArquivo(nome, out);
  memset(out, 0, sizeof out);
  return ok;
}
static void debCarregar(void) {
  DebridConta conta;
  char nome[128], *t = NULL, *l, *fim;
  int i;
  debrid_conta_iniciar(&conta);
  memset(debLocal, 0, sizeof debLocal);
  if (ajustes_provedores_arquivo(nome, sizeof nome, "debrid")) t = dados_ler(nome);
  for (l = t; l && *l; l = fim ? fim + 1 : NULL) {
    char *eq;
    fim = strchr(l, '\n');
    if (fim) *fim = 0;
    eq = strchr(l, '=');
    if (eq) {
      *eq = 0;
      for (i = 0; i < 5; i++)
        if (i != 1 && !strcmp(l, DEB_SERV[i])) debLimpar(debLocal[i], sizeof debLocal[i], eq + 1);
    }
    if (!fim) break;
  }
  free(t);
  for (i = 0; i < 5; i++) if (i != 1) debrid_conta_definir(&conta, DEB_SERV[i], debLocal[i]);
  debrid_aplicar_chaves_locais(&conta);
  memset(&conta, 0, sizeof conta);
}
void ajustes_provedores_abrir_sessao(void) {
  char nome[128], *t;
  valor[AJ_PROVEDORES_ESCOPO] = 0; // legado: compartilha, nenhuma conta se perde
  if (debNomePerfil(nome, sizeof nome, "provider-scope")) {
    t = dados_ler(nome);
    if (t) { if (!strcmp(t, "1\n")) valor[AJ_PROVEDORES_ESCOPO] = 1; free(t); }
  }
  debCarregar();
  if (ajustes_provedores_arquivo(nome, sizeof nome, "fontefalha")) fontefalha_arquivo(nome);
  ajFalhaEspelhar();
  ajSombra[AJ_PROVEDORES_ESCOPO] = valor[AJ_PROVEDORES_ESCOPO];
}
static void debTesteResetar(int servico);
static int debTesteServico(int op) {
  return op == AJ_DEBRID_RD_TESTAR ? DEBRID_RD : op == AJ_DEBRID_TB_TESTAR ? DEBRID_TB
       : op == AJ_DEBRID_PM_TESTAR ? DEBRID_PM : op == AJ_DEBRID_AD_TESTAR ? DEBRID_AD : -1;
}
static int debServicoDeOp(int op) {
  return op == AJ_DEBRID_RD ? DEBRID_RD : op == AJ_DEBRID_TB ? DEBRID_TB
       : op == AJ_DEBRID_PM ? DEBRID_PM : op == AJ_DEBRID_AD ? DEBRID_AD : -1;
}
int ajustes_definir_provedores_compartilhados(int compartilhados) {
  char escopo[128], privado[128], *t;
  DebridContexto contexto;
  DebridConta conta;
  int novo = compartilhados ? 0 : 1;
  if (novo == valor[AJ_PROVEDORES_ESCOPO]) return 1;
  if (!debNomePerfil(escopo, sizeof escopo, "provider-scope")) return 0;
  if (novo == 1) {
    if (!debNomePerfil(privado, sizeof privado, "debrid")) return 0;
    t = dados_ler(privado);
    if (t) free(t);
    else {
      // Copia so na primeira escolha. Inclui a chave efetiva da conta,
      // evitando pedir o login outra vez quando ela veio do sync.
      debrid_contexto_capturar(&contexto);
      memcpy(conta.chave, contexto.chave, sizeof conta.chave);
      int ok = debGravarEm(privado, &conta);
      memset(&conta, 0, sizeof conta); memset(&contexto, 0, sizeof contexto);
      if (!ok) return 0;
    }
    if (!debNomePerfil(privado, sizeof privado, "fontefalha") ||
        !fontefalha_preparar_privado(privado)) return 0;
  }
  if (!dados_gravar(escopo, novo ? "1\n" : "0\n")) return 0;
  valor[AJ_PROVEDORES_ESCOPO] = novo;
  for (int s = 0; s < DEBRID_N; s++) debTesteResetar(s);
  debCarregar();
  if (ajustes_provedores_arquivo(privado, sizeof privado, "fontefalha")) fontefalha_arquivo(privado);
  ajFalhaEspelhar();
  ajSombra[AJ_PROVEDORES_ESCOPO] = novo;
  return 1;
}
typedef struct {
  pthread_t fio;
  int fioVivo;
  _Atomic int est; // 0 nunca/livre, 1 testando, 2 pronto, 3 fio terminou
  int ok, servico;
  char msg[64], data[16];
  DebridContexto ctx;
  uint64_t sessao;
  int escopo;
  uint32_t chaveMarca;
} DebTesteSlot;
static DebTesteSlot debTesteSlot[DEBRID_N];
static uint32_t debChaveMarca(const char *s) {
  uint32_t h = 2166136261u;
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  while (*p) { h ^= *p++; h *= 16777619u; }
  return h;
}
static int adTestePertence(DebTesteSlot *sl) {
  DebridContexto atual;
  uint32_t marca;
  int pertence;
  if (!sl || sl->servico < 0 || sl->servico >= DEBRID_N) return 0;
  debrid_contexto_capturar(&atual);
  marca = debChaveMarca(atual.chave[sl->servico]);
  pertence = atual.sessao == sl->sessao && sl->escopo == valor[AJ_PROVEDORES_ESCOPO] &&
             marca == sl->chaveMarca;
  memset(&atual, 0, sizeof atual);
  return pertence;
}
static void debTesteResetar(int servico) {
  if (servico < 0 || servico >= DEBRID_N) return;
  DebTesteSlot *sl = &debTesteSlot[servico];
  if (sl->fioVivo) return;
  sl->ok = 0; sl->msg[0] = 0; sl->data[0] = 0;
  atomic_store_explicit(&sl->est, 0, memory_order_release);
}
static void debDefinir(int op, const char *txt) {
  DebridConta conta;
  char nome[128], nova[200];
  int i = debIdx(op), k;
  if (i < 0 || !ajustes_provedores_arquivo(nome, sizeof nome, "debrid")) return;
  debLimpar(nova, sizeof nova, txt);
  debrid_conta_iniciar(&conta);
  for (k = 0; k < 5; k++) if (k != 1) debrid_conta_definir(&conta, DEB_SERV[k], k == i ? nova : debLocal[k]);
  if (debGravarEm(nome, &conta)) {
    snprintf(debLocal[i], sizeof debLocal[i], "%s", nova);
    debrid_aplicar_chaves_locais(&conta);
    debTesteResetar(debServicoDeOp(op));
    uxNotificar(nova[0] ? i18n("Chave local salva nesta TV.") : i18n("Chave local removida desta TV."));
  } else uxNotificar(i18n("Não foi possível agora. Tente novamente."));
  memset(&conta, 0, sizeof conta); memset(nova, 0, sizeof nova);
}
static void adTesteIniciar(int servico);
int ajustes_debrid_celular(const char *servico, const char *chave) {
  DebridConta conta;
  char nome[128], nova[200];
  int i, k;
  if (!servico || !chave || !*chave || strlen(chave) >= sizeof nova) return 0;
  if (pfTravado()) return 0;
  for (i = 0; i < 5; i++) if (i != 1 && !strcmp(servico, DEB_SERV[i])) break;
  if (i == 5 || !ajustes_provedores_arquivo(nome, sizeof nome, "debrid")) return 0;
  debLimpar(nova, sizeof nova, chave);
  if (!nova[0]) return 0;
  debrid_conta_iniciar(&conta);
  for (k = 0; k < 5; k++) if (k != 1) debrid_conta_definir(&conta, DEB_SERV[k], k == i ? nova : debLocal[k]);
  if (!debGravarEm(nome, &conta)) { memset(&conta, 0, sizeof conta); memset(nova, 0, sizeof nova); return 0; }
  snprintf(debLocal[i], sizeof debLocal[i], "%s", nova);
  debrid_aplicar_chaves_locais(&conta);
  { int sv = debrid_servico_por_nome(DEB_SERV[i]); debTesteResetar(sv); adTesteIniciar(sv); }
  memset(&conta, 0, sizeof conta); memset(nova, 0, sizeof nova);
  return 1;
}
int ajustes_debrid_celular_lista(char *out, size_t n) {
  static const int ORD[4] = { 2, 3, 4, 0 };   // realdebrid, torbox, premiumize, alldebrid
  size_t w = 0;
  if (!out || n < 4) return 0;
  out[0] = 0;
  for (int idx = 0; idx < 4; idx++) {
    const char *serv = DEB_SERV[ORD[idx]];
    char m[24] = "";
    int orig = debrid_origem(serv);
    if (orig > 0) debrid_chave_mascarada(serv, m, sizeof m);
    int k = snprintf(out + w, n - w, "%s{\"id\":\"%s\",\"orig\":%d,\"m\":\"%s\"}",
                     idx ? "," : "", serv, orig, m);
    if (k < 0 || (size_t)k >= n - w) return 0;
    w += (size_t)k;
  }
  return 1;
}
static const char *debValor(int op) {
  static char buf[96], m[24];
  int i = debIdx(op), dserv = debServicoDeOp(op);
  const char *serv;
  if (i < 0) return "";
  serv = DEB_SERV[i];
  if (dserv >= 0 && debrid_origem(serv) > 0) {
    DebTesteSlot *sl = &debTesteSlot[dserv];
    int e = atomic_load_explicit(&sl->est, memory_order_acquire);
    if (e == 1 || e == 3) return i18n("Testando…");
    if (e == 2) {
      int pertence = adTestePertence(sl);
      if (pertence) {
        if (sl->ok && sl->data[0]) { snprintf(buf, sizeof buf, i18n("premium até %s"), sl->data); return buf; }
        return i18n(sl->msg);
      }
    }
  }
  debrid_chave_mascarada(serv, m, sizeof m);
  switch (debrid_origem(serv)) {
    case 2: snprintf(buf, sizeof buf, "%s", m[0] ? m : "····"); return buf;
    case 1: snprintf(buf, sizeof buf, i18n("da conta · %s"), m[0] ? m : "····"); return buf;
    default: return i18n("Não configurado");
  }
}

// Teste de conta Debrid isolado por provedor em fio proprio.
static void *adTesteFio(void *u) {
  DebTesteSlot *sl = (DebTesteSlot *)u;
  char m[64], d[16];
  debrid_contexto_entrar(&sl->ctx);
  sl->ok = debrid_testar_conta(sl->servico, m, sizeof m, d, sizeof d);
  debrid_contexto_sair();
  snprintf(sl->data, sizeof sl->data, "%s", d);
  snprintf(sl->msg, sizeof sl->msg, "%s", m);
  atomic_store_explicit(&sl->est, 3, memory_order_release);
  return NULL;
}
static void adTesteIniciar(int servico) {
  if (servico < 0 || servico >= DEBRID_N) return;
  DebTesteSlot *sl = &debTesteSlot[servico];
  if (sl->fioVivo) return;
  sl->servico = servico;
  debrid_contexto_capturar(&sl->ctx);
  sl->sessao = sl->ctx.sessao;
  sl->escopo = valor[AJ_PROVEDORES_ESCOPO];
  sl->chaveMarca = debChaveMarca(sl->ctx.chave[servico]);
  sl->ok = 0; sl->msg[0] = sl->data[0] = 0;
  atomic_store_explicit(&sl->est, 1, memory_order_release);
  if (pthread_create(&sl->fio, NULL, adTesteFio, sl) != 0) {
    snprintf(sl->msg, sizeof sl->msg, "sem resposta do servidor");
    sl->ok = 0;
    atomic_store_explicit(&sl->est, 2, memory_order_release);
    return;
  }
  sl->fioVivo = 1;
}
static void adTesteRecolher(void) {
  for (int s = 0; s < DEBRID_N; s++) {
    DebTesteSlot *sl = &debTesteSlot[s];
    if (sl->fioVivo && atomic_load_explicit(&sl->est, memory_order_acquire) == 3) {
      int pertence;
      pthread_join(sl->fio, NULL);
      sl->fioVivo = 0;
      pertence = adTestePertence(sl);
      memset(&sl->ctx, 0, sizeof sl->ctx);
      if (!pertence) { sl->ok = 0; sl->msg[0] = sl->data[0] = 0; }
      atomic_store_explicit(&sl->est, pertence ? 2 : 0, memory_order_release);
    }
  }
}
static const char *adTesteTexto(int servico) {
  static char buf[128];
  if (servico < 0 || servico >= DEBRID_N) return "";
  DebTesteSlot *sl = &debTesteSlot[servico];
  int e = atomic_load_explicit(&sl->est, memory_order_acquire);
  if (e == 2) {
    int pertence = adTestePertence(sl);
    if (!pertence) {
      sl->ok = 0; sl->msg[0] = sl->data[0] = 0;
      atomic_store_explicit(&sl->est, 0, memory_order_release);
      e = 0;
    }
  }
  if (e == 0) {
    if (!lig(AJ_DEBRID_LIGADO)) return i18n("Debrid desligado nesta TV");
    return debrid_origem(debrid_servico_id(servico)) ? i18n("OK testa") : i18n("informe a chave primeiro");
  }
  if (e == 1 || e == 3) return i18n("Testando…");
  {
    // TorBox: the test also names the plan read from user/me (owner 26/11/2026).
    static const char *const PLANOS[] = { "Free", "Essential", "Pro", "Standard" };
    int p = servico == DEBRID_TB ? debrid_tb_plano() : -1;
    const char *nome = p >= 0 && p < 4 ? PLANOS[p] : NULL;
    char base[96];   // the longest translated result is 62 bytes (el)
    if (sl->ok && sl->data[0]) snprintf(base, sizeof base, i18n("premium até %s"), sl->data);
    else snprintf(base, sizeof base, "%s", i18n(sl->msg));
    if (nome) snprintf(buf, sizeof buf, "%s · %s", nome, base);
    else snprintf(buf, sizeof buf, "%s", base);
    return buf;
  }
}

// Folha do provedor Debrid: Conectar por QR (pre-selecionado), Digitar na TV,
// Testar agora (slot isolado) e Remover chave local (2-OK).
static int debFolhaOp;
static int debFolhaFoco;
static int debRemoverArmado;
static int debFolhaQRSomente;
static NvPerfilSessao debFolhaSessao;
static const char *debOpNome(int op) {
  switch (op) {
    case AJ_DEBRID_RD: return "Real-Debrid";
    case AJ_DEBRID_TB: return "TorBox";
    case AJ_DEBRID_PM: return "Premiumize";
    case AJ_DEBRID_AD: return "AllDebrid";
    default: return "Debrid";
  }
}
static const char *debQrTitulo(int op) {
  switch (op) {
    case AJ_DEBRID_RD: return "Chave do Real-Debrid";
    case AJ_DEBRID_TB: return "Chave do TorBox";
    case AJ_DEBRID_PM: return "Chave do Premiumize";
    case AJ_DEBRID_AD: return "Chave do AllDebrid";
    default: return "Chave";
  }
}
static const char *debOpUrlDica(int op) {
  switch (op) {
    case AJ_DEBRID_RD: return "Sua chave em real-debrid.com/apitoken.";
    case AJ_DEBRID_TB: return "Sua chave em torbox.app/settings.";
    case AJ_DEBRID_PM: return "Sua chave em premiumize.me/account.";
    case AJ_DEBRID_AD: return "Sua chave de API em alldebrid.com/apikeys.";
    default: return "";
  }
}
static int debTemLocal(int op) {
  int i = debIdx(op);
  return i >= 0 && debLocal[i][0] != 0;
}
static int debFolhaItensN(void) { return debTemLocal(debFolhaOp) ? 4 : 3; }
static void debFolhaAbrir(int op) {
  if (debIdx(op) < 0) return;
  debFolhaOp = op; debFolhaFoco = 0; debRemoverArmado = 0;
  debFolhaSessao = nv_perfil_sessao_ler();
  celb_fechar_dono(CELB_ADDON);
}
static void debFolhaFechar(void) {
  celb_fechar_dono(CELB_ADDON);
  debFolhaOp = 0; debFolhaFoco = 0; debRemoverArmado = 0;
}
static void debPontFocar(int a, int b) { (void)b; if (a >= 0 && a < debFolhaItensN()) debFolhaFoco = a; }
static void debPontFechar(int a, int b) { (void)a; (void)b; debFolhaFechar(); }
static void debFolhaExecutar(int item) {
  if (!debFolhaOp || !nv_perfil_sessao_atual(debFolhaSessao)) { debFolhaFechar(); return; }
  if (item != 3) debRemoverArmado = 0;
  if (item == 0) {
    if (teclado_celular_conectado() && ajustes_busca_celular() != 2) {
      debFolhaExecutar(1);
      return;
    }
    if (celb_embutido(CELB_ADDON)) { celb_fechar_dono(CELB_ADDON); return; }
    if (!celb_abrir_embutido(CELB_ADDON, debQrTitulo(debFolhaOp)))
      uxNotificar("QR indisponível nesta plataforma; use Digitar na TV.");
    return;
  }
  if (item == 1) {
    celb_fechar_dono(CELB_ADDON);
    stCampo = debFolhaOp;
    teclado_contexto(debOpNome(debFolhaOp));
    if (triBladeLayout()) {   // I-43: mascarada, e a do Real-Debrid so tem maiusculas
      char d[300];
      snprintf(d, sizeof d, "%s %s", i18n("A chave fica só nesta TV."), i18n(debOpUrlDica(debFolhaOp)));
      teclado_abrir_com(debQrTitulo(debFolhaOp), d, 199, DEB_ALFA, NULL);
      teclado_tipo(TECLADO_TIPO_SENHA);
      if (debFolhaOp == AJ_DEBRID_RD) teclado_comecar_maiusculas();
    } else
    teclado_abrir_com(debQrTitulo(debFolhaOp), debOpUrlDica(debFolhaOp), 199, DEB_ALFA, NULL);
    return;
  }
  if (item == 2) {
    celb_fechar_dono(CELB_ADDON);
    adTesteIniciar(debServicoDeOp(debFolhaOp));
    return;
  }
  if (item == 3) {
    if (!debTemLocal(debFolhaOp)) return;
    celb_fechar_dono(CELB_ADDON);
    if (debRemoverArmado != debFolhaOp) { debRemoverArmado = debFolhaOp; return; }
    debRemoverArmado = 0;
    debDefinir(debFolhaOp, "");
    if (debFolhaFoco >= debFolhaItensN()) debFolhaFoco = debFolhaItensN() - 1;
  }
}
static void debFolhaEvento(SDL_Keycode k) {
  if (!nv_perfil_sessao_atual(debFolhaSessao)) { debFolhaFechar(); return; }
  if (debFolhaQRSomente && celb_embutido(CELB_ADDON) &&
      (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) return;
  if (k == SDLK_UP) { debRemoverArmado = 0; if (debFolhaFoco > 0) debFolhaFoco--; return; }
  if (k == SDLK_DOWN) { debRemoverArmado = 0; if (debFolhaFoco + 1 < debFolhaItensN()) debFolhaFoco++; return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) { debFolhaExecutar(debFolhaFoco); return; }
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_LEFT) {
    if (celb_embutido(CELB_ADDON)) { celb_fechar_dono(CELB_ADDON); return; }
    debFolhaFechar();
  }
}

// "TESTAR CHAVE DO SEEKR": GET /v1/keys/validate, em fio proprio como o do
// AllDebrid. 0 nunca, 1 testando, 2 pronto, 3 fio terminou.
static pthread_t skFio;
static int skFioVivo;
static _Atomic int skTeste;
static int skTesteRes;
static char skTesteChave[96];
static void *skTesteFioF(void *u) {
  (void)u;
  skTesteRes = seekr_validar(skTesteChave);
  atomic_store_explicit(&skTeste, 3, memory_order_release);
  return NULL;
}
static void skTesteIniciar(void) {
  if (skFioVivo || !seekrChave[0]) return;
  snprintf(skTesteChave, sizeof skTesteChave, "%s", seekrChave);
  atomic_store_explicit(&skTeste, 1, memory_order_release);
  if (pthread_create(&skFio, NULL, skTesteFioF, NULL) != 0) {
    skTesteRes = -1;
    atomic_store_explicit(&skTeste, 2, memory_order_release);
    return;
  }
  skFioVivo = 1;
}
static void skTesteRecolher(void) {
  if (skFioVivo && atomic_load_explicit(&skTeste, memory_order_acquire) == 3) {
    pthread_join(skFio, NULL);
    skFioVivo = 0;
    atomic_store_explicit(&skTeste, 2, memory_order_release);
  }
}
static const char *skTesteTexto(void) {
  int e = atomic_load_explicit(&skTeste, memory_order_acquire);
  if (!seekrChave[0]) return seekrPedirChave();
  if (e == 0) return i18n("OK testa");
  if (strcmp(skTesteChave, seekrChave)) return i18n("OK testa");
  if (e == 1 || e == 3) return i18n("testando…");
  if (skTesteRes > 0) return i18n("chave válida");
  if (skTesteRes == 0) return i18n("chave recusada");
  return i18n("sem resposta do servidor");
}

static const char *seekrAjuda(int op) {
  static char texto[900];
  char libera[100] = "", hora[48];
  if (seekrSalvarFalhou)
    return i18n("Não foi possível salvar a chave. A chave anterior foi mantida.");
  if (!seekrChave[0]) return seekrPedirChave();
  if (op == AJ_SEEKR_CHAVE)
    return i18n("Sua chave pessoal do Seekr, gratuita na prévia em seekr.tv. Fica só nesta TV e aparece mascarada.");
  SeekrUso u; seekr_uso(&u);
  const char *situacao = i18n(seekr_estado_rotulo(seekr_estado()));
  if (seekr_estado() == SEEKR_LIMITE_PROVEDOR && seekr_horario_local(u.retryUtc, hora, sizeof hora))
    snprintf(libera, sizeof libera, i18n("Tente após %s (hora local)"), hora);
  const char *sobre = op == AJ_SEEKR_TESTAR ?
    "Testar a chave não gasta consultas. Os limites são os do plano da sua chave no Seekr." :
    "Com a sua chave, valem os limites do seu plano no Seekr; esta TV não impõe um limite próprio. Cache não gasta consultas.";
  snprintf(texto, sizeof texto, "%s%s%s\n%s", libera,
           libera[0] ? "\n" : "", situacao, i18n(sobre));
  return texto;
}

// "ADICIONAR PACOTE DE SELOS": baixa o JSON do pacote por URL (fio proprio, como
// o teste do Seekr: rede_baixar bloqueia), e na thread principal valida e
// guarda (selospacote_adicionar). 0 livre, 1 baixando, 3 fio terminou, 2 pronto.
static pthread_t spFio;
static int spFioVivo;
static _Atomic int spEstado;
static char spUrl[512];
static char *spCorpo;
static int spResultado = -1;      // -1 nada; SelosResultado; 100 sem resposta; 101 endereco invalido
static void *spBaixarFio(void *u) {
  (void)u;
  spCorpo = rede_baixar(spUrl, 20);
  atomic_store_explicit(&spEstado, 3, memory_order_release);
  return NULL;
}
static void spAdicionar(const char *url) {
  char t[512];
  size_t n;
  snprintf(t, sizeof t, "%s", url ? url : "");
  n = strlen(t);
  while (n && (t[n - 1] == ' ' || t[n - 1] == '\n')) t[--n] = 0;
  if (!n || spFioVivo) return;
  if (strncmp(t, "http://", 7) && strncmp(t, "https://", 8)) { spResultado = 101; return; }
  snprintf(spUrl, sizeof spUrl, "%s", t);
  spResultado = -1;
  atomic_store_explicit(&spEstado, 1, memory_order_release);
  if (pthread_create(&spFio, NULL, spBaixarFio, NULL) != 0) {
    spResultado = 100;
    atomic_store_explicit(&spEstado, 2, memory_order_release);
    return;
  }
  spFioVivo = 1;
}
// Espelho da escolha: o valor da linha e selospacote_ativo() + 1.
static void spEspelhar(void) { valor[AJ_SELOS_PACOTE] = selospacote_ativo() + 1; }
static void spRecolher(void) {
  if (spFioVivo && atomic_load_explicit(&spEstado, memory_order_acquire) == 3) {
    pthread_join(spFio, NULL);
    spFioVivo = 0;
    if (!spCorpo || strlen(spCorpo) > 4u * 1024u * 1024u) spResultado = spCorpo ? SELOS_ERR_JSON : 100;
    else spResultado = selospacote_adicionar(spCorpo, spUrl);
    free(spCorpo); spCorpo = NULL;
    atomic_store_explicit(&spEstado, 2, memory_order_release);
    if (spResultado == SELOS_OK) printf("[selos] pacote adicionado: %s\n", rede_url_publica(spUrl, (char[160]){0}, 160));
    fflush(stdout);
  }
  spEspelhar();
}
static const char *spAddTexto(void) {
  if (atomic_load_explicit(&spEstado, memory_order_acquire) == 1 ||
      atomic_load_explicit(&spEstado, memory_order_acquire) == 3) return i18n("baixando…");
  switch (spResultado) {
    case SELOS_OK:            return i18n("adicionado");
    case SELOS_ERR_JSON:      return i18n("isso não é um JSON de selos");
    case SELOS_ERR_VAZIO:     return i18n("nenhum selo válido nele");
    case SELOS_ERR_LIMITE:    return i18n("limite de 3 pacotes");
    case SELOS_ERR_DUPLICADO: return i18n("já está na conta");
    case 100:                 return i18n("sem resposta do servidor");
    case 101:                 return i18n("o endereço precisa começar com http");
    default:                  return i18n("OK adiciona");
  }
}
static const char *SP_ALFA_URL =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:/.-_?=&%#+~@!,;";

#ifdef NV_TEX_MB_FIXO
// A ultima highcache (2.0.5) leva a 300 MB quem nunca escolheu memoria.
// gravar() salvava zero ao mudar qualquer ajuste: so a marca comprova
// Automatico explicito. Valores antigos nao zero tambem sao escolhas.
// A marca e por aparelho e impede repetir a migracao depois de uma troca.
static void memoriaMigrar(void) {
  char *m = dados_ler("memoriaimagens-205.txt");
  if (m) { free(m); return; }
  if (!memoriaEscolhida && valor[AJ_TEX_MB] == 0) {
    valor[AJ_TEX_MB] = 4;   // TEX_MB_DE[4] = 300
    printf("[ajustes] memoria para imagens -> 300 MB (migracao unica da 2.0.5)\n");
  }
  if (gravar()) dados_gravar("memoriaimagens-205.txt", "1\n");
}
#endif

// Preserve legacy 720p performance once; later effects choices stay independent.
static void efeitos720Migrar(int legado) {
  char *m = dados_ler("efeitos720-205.txt");
  if (m) { free(m); return; }
  if (legado && performanceAutoVersao < 1 && valor[AJ_RESOLUCAO] == RES_720 && valor[AJ_GPU_EFEITOS] == 0) {
    valor[AJ_GPU_EFEITOS] = 3;
    printf("[ajustes] efeitos em 720p -> Minimos (migracao unica da 2.0.5)\n");
  }
  if (!legado || gravar()) dados_gravar("efeitos720-205.txt", "1\n");
}

// --- LISTAS E GUIAS POR URL (M9) --------------------------------------------------
// M3U e XMLTV deste perfil (ltv.h). A tela mostra "M3U · host", nunca a URL.
// Cache local da lista (o desenho chama textoValor varias vezes por quadro) e a
// escolha da linha; adicionar/remover manda o Guia recarregar.
static LtvUrl urlV[LTV_URLS_MAX];
static int urlN, urlPerfil = -1, urlResultado = -1;   // -1 nada; 1 adicionada; 2 invalida; 3 lista cheia; 4 repetida
static void urlEspelhar(void) {
  if (urlPerfil != perfis_ativo()) { urlPerfil = perfis_ativo(); ltv_urls_carregar(urlPerfil); }
  urlN = ltv_urls_copiar(urlV, LTV_URLS_MAX);
  if (valor[AJ_URL_LISTA] > urlN) valor[AJ_URL_LISTA] = urlN;
  if (valor[AJ_URL_LISTA] < 0) valor[AJ_URL_LISTA] = 0;
}
static void urlAdicionar(int tipo, const char *url) {
  char t[1024], host[96];
  size_t n;
  int i;
  snprintf(t, sizeof t, "%s", url ? url : "");
  n = strlen(t);
  while (n && (t[n - 1] == ' ' || t[n - 1] == '\n')) t[--n] = 0;
  if (!n) return;
  if (strncmp(t, "http://", 7) && strncmp(t, "https://", 8)) { urlResultado = 2; return; }
  urlEspelhar();
  if (urlN >= LTV_URLS_MAX) { urlResultado = 3; return; }
  for (i = 0; i < urlN; i++) if (urlV[i].tipo == tipo && !strcmp(urlV[i].url, t)) { urlResultado = 4; return; }
  ltv_url_host(t, host, sizeof host);
  if (ltv_urls_adicionar(tipo, host, t) < 0) { urlResultado = 2; return; }
  urlResultado = 1;
  urlEspelhar();
  valor[AJ_URL_LISTA] = urlN;
  guia_fontes_mudaram();
  printf("[ltv] url adicionada: %s %s\n", tipo == LTV_URL_M3U ? "m3u" : "xmltv", host); fflush(stdout);
}
static void urlRemover(void) {
  int v = valor[AJ_URL_LISTA];
  char ch[LTV_CHAVE];
  if (v < 1 || v > urlN) return;
  // O cache da lista sai junto: senao a URL removida continuava na tela ate
  // a proxima carga (o relato do "lista limpa").
  if (urlV[v - 1].tipo == LTV_URL_M3U) {
    ltv_chave_fonte(LTV_M3U, urlV[v - 1].url, ch, sizeof ch);
    guia_fonte_esquecer(ch);
  }
  ltv_urls_remover(v - 1);
  urlResultado = -1;
  urlEspelhar();
  guia_fontes_mudaram();
}
static const char *urlNomeValor(int v) {
  static char b[160];
  char host[96];
  if (v < 1 || v > urlN) return "Nenhuma";
  ltv_url_host(urlV[v - 1].url, host, sizeof host);
  snprintf(b, sizeof b, "%s \xc2\xb7 %s", urlV[v - 1].tipo == LTV_URL_M3U ? "M3U" : "XMLTV", host[0] ? host : urlV[v - 1].nome);
  return b;
}
static const char *urlAddTexto(void) {
  switch (urlResultado) {
    case 1: return i18n("adicionada");
    case 2: return i18n("o endereço precisa começar com http");
    case 3: return i18n("limite de 8 listas e guias");
    case 4: return i18n("já está na lista");
    default: return i18n("OK adiciona");
  }
}
static const char *URL_ALFA =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:/.-_?=&%#+~@!,;|";

void ajustes_dir(const char *dir) {
  FILE *f;
  char caminho[600], linha[96];
  int viuLingua[3] = { 0, 0, 0 };
  int escalaVersao = 0;
  perfilAntesPadraoOk = 0;
  performanceAutoVersao = vidroOpacVersao = tamanhoUiVersao = 0;
  for (unsigned i = 0; i < sizeof performanceAuto / sizeof *performanceAuto; i++)
    valor[performanceAuto[i]] = valorPadrao[performanceAuto[i]];
  /* viuLingua: [AJ_LEG_LINGUA, AJ_LEG_LINGUA2, AJ_AUD_LINGUA] vistos no
     ajustes.txt — a migracao idiomas-206 so pode tocar o que o arquivo
     trouxe, nunca o padrao de valor[] */
  if (!dir || !*dir) return;
  snprintf(dirAjustes, sizeof dirAjustes, "%s", dir);
  cwRetomarAuto = 0;
  valor[AJ_TMDB_POSTER] = valorPadrao[AJ_TMDB_POSTER];
  memoriaEscolhida = 0;
  bibliotecaFonteEscolhida = 0;
  valor[AJ_ESCALA_TEXTO] = valorPadrao[AJ_ESCALA_TEXTO];
  // V2 discards the old persisted mute default; later explicit choices survive.
  valor[AJ_GUIA_PREVIA_SOM] = valorPadrao[AJ_GUIA_PREVIA_SOM];
  valor[AJ_TAMANHO_UI] = valorPadrao[AJ_TAMANHO_UI];
  fonteregra_carregar();
  fanartCarregar();
#if defined(NV_TPK) || defined(NV_ASS_NOVO)
  ass_novo_registrar(ajustes_ass_motor);   // o motor de ASS le a chave daqui (assperf.h)
#endif
  animeskipCarregar();
  introcontrib_carregar();
  geminiCarregar();
  if (sensebyok_carregar) sensebyok_carregar();
  byokEspelhar();
  seekrCarregar();
  p2pCarregar();
  ppCarregar();
  pstCarregar();
  fontefalha_dir(dirAjustes);
  ajustes_provedores_abrir_sessao();
  // ANTES DO LACO, e nao so no fim (#129): limita() confere as duas linhas de
  // idioma contra nValores() -> nLingua, e quem preenche nLingua e esta
  // chamada. No arranque ela ainda nao tinha rodado: a lista tinha "1 valor",
  // "legendaIdioma 3" era recusado como fora da faixa e a legenda voltava a
  // "Da conta". Quem salvava era a SEGUNDA leitura de main.c — e a migracao do
  // Tizen logo abaixo grava no meio da primeira, levando o padrao ao disco.
  rotulosDeIdioma();
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dirAjustes);
  notaFontes[0] = -1;
  valor[AJ_NT_ORDEM] = 0;
  int migrarAmigosEstilo = 0;
  f = fopen(caminho, "r");
  if (!f) {
    efeitos720Migrar(0);
    // Nunca gravou nada: o idioma nasce automatico (o padrao de valor[]).
    valor[AJ_IDIOMA] = 0;
    tamanhoUiMigrar();
    performanceAutoMigrar();
#ifdef NV_TEX_MB_FIXO
    memoriaMigrar();
    if (valor[AJ_TEX_MB] > 0) tex_definir_orcamento_mb(ajustes_tex_mb());
#endif
    // Fresh install already starts with Contorno Off (1); mark it so subsequent
    // explicit enables survive restarts.
    { char *mc = dados_ler("contorno-21.txt");
      if (mc) free(mc);
      else dados_gravar("contorno-21.txt", "1\n"); }
    tamanhoUiAplicar();
    gfx_escala_txt_definir(ajustes_escala_texto());
    interfaceAplicar();
    ajEpgMemoriaAplicar();
    legenda2_atualizar_offset_manual(ajustes_leg2_atraso());
    ajSombraSync();
    publicarPreferenciasPerfil();
    assMotorPublicar();
    farolAvisosPublicar();
    dormiuPublicar();
    farolGostoEspelhar();
    ajSenseGen++;
    return;
  }
  { int viuIdioma = 0, viuAuto = 0, idiomaGravado = IDIOMA_EN, autoGravado = 0;
    int medidorAntigo = -1, viuMedidor = 0, resAntiga = -1, viuRes = 0, prazoAntigo = -1, viuEspera = 0;
    int focoAntigo = -1, viuFoco = 0;
    int sinopseAntiga = -1, sinopseQuatro = -1, viuSinopse = 0;
    int dtsSaidaAntiga = -1, viuDtsTpk = 0;
#ifdef NV_TPK
    int dtsModoAntigo = -1;
#endif
    int leg2TamanhoAntigo = -1, viuLeg2Escala = 0;
    int leg2OpacidadeAntiga = -1, viuLeg2Opacidade = 0;
    int paginaEstiloAntigo = -1, viuPaginaEstilo = 0;
    int capAntigo = -1, viuCapTipos = 0;
    int amigosEstiloVersao = 0, amigosEstiloCru = -1, descansoFonteVersao = 0;
    amigosEstiloPrevia = -1;
  while (fgets(linha, sizeof linha, f)) {
    char chave[64]; int v, i, inicio = 0;
    if (sscanf(linha, "%63s%n", chave, &inicio) != 1) continue;
    if (!strcmp(chave, "cwRetomarAutoLocal")) {
      // So o valor explicito 1 dispensa a pergunta.
      char opcao, sobra;
      cwRetomarAuto = sscanf(linha + inicio, " %c %c", &opcao, &sobra) == 1 && opcao == '1';
      continue;
    }
    if (!strcmp(chave, "notaTituloFontes")) {
      int ordem[EX_NFONTES], seen[EX_NFONTES] = {0}, pos;
      char *p = linha + inicio, *fim;
      for (pos = 0; pos < EX_NFONTES; pos++) {
        long fonte = strtol(p, &fim, 10);
        if (fim == p || fonte < 0 || fonte >= EX_NFONTES || seen[fonte]) break;
        seen[fonte] = 1; ordem[pos] = (int)fonte; p = fim;
      }
      if (pos == EX_NFONTES) memcpy(notaFontes, ordem, sizeof ordem);
      continue;
    }
    if (!strcmp(chave, "interfaceModoLocal")) {
      // The host reads the same logical record: at most 94 UTF-8 bytes,
      // excluding LF/CRLF. Drain an oversized record before the next key.
      size_t bytes = strlen(linha);
      int ultimo = bytes ? (unsigned char)linha[bytes - 1] : 0;
      if (ultimo == '\n') {
        bytes--;
        ultimo = bytes ? (unsigned char)linha[bytes - 1] : 0;
      } else if (bytes == sizeof linha - 1) {
        int c;
        while ((c = fgetc(f)) != EOF && c != '\n') { bytes++; ultimo = c; }
      }
      if (ultimo == '\r') bytes--;
      if (bytes > 94) continue;
      // Keep the last valid local choice, including old TV=0/Mobile=1.
      // strtol rejects oversized values without sscanf's int overflow.
      char *fim;
      long modo = strtol(linha + inicio, &fim, 10);
      if (fim != linha + inicio && modo >= 0 && modo <= 2)
        valor[AJ_INTERFACE_MODO] = (int)modo;
      continue;
    }
    if (sscanf(linha, "%63s %d", chave, &v) != 2) continue;
    if (!strcmp(chave, "notaTituloOrdem")) { valor[AJ_NT_ORDEM] = v == 1; continue; }
    // Estilo de pagina de antes de 17/12/2026 (0 Orbita, 1 Abas, 2 Palco,
    // 3 Vitrine): qualquer valor vira Vitrine (Cinema B), o padrao novo; Orbita
    // era so o padrao antigo (dono, 17/12/2026). A chave nova vence.
    if (!strcmp(chave, "paginaEstiloLocal")) { paginaEstiloAntigo = v; continue; }
    // O idioma nao passa pelo laco: o numero do disco e um IDIOMA_*, e o
    // indice da lista da tela e outro (ver "IDIOMA AUTOMATICO").
    if (!strcmp(chave, "idioma")) {
      if (v >= 0 && v < IDIOMA_N) { idiomaGravado = v; viuIdioma = 1; }
      continue;
    }
    if (!strcmp(chave, "idiomaAutoLocal")) { autoGravado = v == 1; viuAuto = 1; continue; }
    if (!strcmp(chave, "bibliotecaFonteEscolhidaLocal")) { bibliotecaFonteEscolhida = v == 1; continue; }
    if (!strcmp(chave, "texturasEscolhaLocal")) { memoriaEscolhida = v == 1; continue; }
    if (!strcmp(chave, "escalaTextoVersaoLocal")) { escalaVersao = v; continue; }
    if (!strcmp(chave, "tamanhoUiVersaoLocal")) { tamanhoUiVersao = v; continue; }
    if (!strcmp(chave, "friendsRowStyleVersaoLocal")) { amigosEstiloVersao = v; continue; }
    if (!strcmp(chave, "descansoFonteVersaoLocal")) { descansoFonteVersao = v; continue; }
    if (!strcmp(chave, "vidroOpacVersaoLocal")) { vidroOpacVersao = v; continue; }
    if (!strcmp(chave, "performanceAutoVersaoLocal")) { performanceAutoVersao = v; continue; }
    // "resolucao_ui" (ate a 2.0.1) virou "resolucaoUi" com Automatica na
    // frente: ver res_migrar. A chave nova, quando existe, vence.
    if (!strcmp(chave, "resolucao_ui")) { resAntiga = v; continue; }
    // O MEDIDOR ERA LIGA/DESLIGA ("medidorDesempenhoLocal", V_LIGA: 0 = ligado)
    // e virou a forma na ilha (V_MEDIDOR). Ligado continua visivel: Grande, o
    // painel inteiro de antes; desligado continua desligado.
    if (!strcmp(chave, "medidorDesempenhoLocal")) { medidorAntigo = v; continue; }
    // "Espera pelos add-ons" ganhou Instantaneo/15 s/30 s (#202): o indice de
    // antes (3 s, 5 s, 8 s, Todos) vira o da lista nova.
    if (!strcmp(chave, "fontePrazoLocal")) { prazoAntigo = v; continue; }
    // Trailer do cartaz em foco: era V_LIGA (ver focoTrailerMigrar).
    if (!strcmp(chave, "focusedPosterBackdropTrailerEnabled")) { focoAntigo = v; continue; }
    // As linhas de DTS de antes (ver dtsTpkMigrar; na LG, 0 = Estereo, 1 = 5.1).
    if (!strcmp(chave, "dtsSaidaLocal")) { dtsSaidaAntiga = v; continue; }
#ifdef NV_TPK
    if (!strcmp(chave, "dtsTpkModoLocal")) { dtsModoAntigo = v; continue; }
#endif
    if (!strcmp(chave, "idiomaFonteLocal")) {
      if (v >= IDA_TMDB && v <= IDA_PADRAO) idiomaFonteGravada = v;
      continue;
    }
    // Consolidate preview scales into integration's Normal/Grande setting.
    // Its saved preference wins regardless of file order.
    if (!strcmp(chave, "sinopsePercentualLocal") || !strcmp(chave, "sinopseTamanhoLocal")) {
      if (v >= 0 && v < 3) sinopseAntiga = v;
      continue;
    }
    if (!strcmp(chave, "sinopseEscalaLocal")) {
      if (v >= 0 && v < 4) sinopseQuatro = v;
      continue;
    }
    if (!strcmp(chave, "legenda2TamanhoLocal")) {
      if (v >= 0 && v <= 20) leg2TamanhoAntigo = v;
      continue;
    }
    // The on/off chapters toggle before the kinds sheet (0 = On, 1 = Off).
    if (!strcmp(chave, "chaptersLocal")) { capAntigo = v; continue; }
    if (!strcmp(chave, "chaptersKindsLocal")) viuCapTipos = 1;
    // Outline is aesthetic and defaults Off in 2.1: map removed Automatic (2) to Off (1).
    if (!strcmp(chave, "vidroContornoLocal") && v == 2) v = 1;
    if (!strcmp(chave, "legenda2OpacidadeLocal")) {
      if (v >= 0 && v <= 4) leg2OpacidadeAntiga = v;
      continue;
    }
    for (i = 0; i < AJ_N; i++) {
      if (!CHAVE[i] || strcmp(CHAVE[i], chave)) continue;
      if (OPCOES[i].tipo == OP_LEITURA || OPCOES[i].tipo == OP_ACAO) continue;
      // Valor fora da faixa (arquivo de outra versao, ou editado a mao) cai no
      // padrao em vez de indexar fora do vetor.
      valor[i] = i == AJ_TEMA && v == AJ_TEMA_SEGURO ? v : limita(i, v);
      if (i == AJ_MEDIDOR) viuMedidor = 1;
      if (i == AJ_RESOLUCAO) viuRes = 1;
      if (i == AJ_FONTE_PRAZO) viuEspera = 1;
      if (i == AJ_FOCO_TRAILER) viuFoco = 1;
      if (i == AJ_PAGINA_ESTILO) viuPaginaEstilo = 1;
      if (i == AJ_LEG_LINGUA) viuLingua[0] = 1;
      if (i == AJ_LEG_LINGUA2) viuLingua[1] = 1;
      if (i == AJ_AUD_LINGUA) viuLingua[2] = 1;
      if (i == AJ_HERO_SINOPSE_TAM) viuSinopse = 1;
      if (i == AJ_DTS_AC3) viuDtsTpk = 1;
      if (i == AJ_LEG2_TAMANHO && v >= 0 && v < 27) viuLeg2Escala = 1;
      if (i == AJ_AMIGOS_ESTILO) amigosEstiloCru = v;
      if (i == AJ_LEG2_OPACIDADE && v >= 0 && v <= LEG_OPAC_N) viuLeg2Opacidade = 1;
      break;
    }
  }
  // Restore the 100% factory default once for unversioned or v1 (85%-default)
  // profiles: never downgrade 100% to 85%, and bring factory/v1 85% saves back
  // to 100%. Explicit v2+ choices (including 85%) and other non-default scales
  // (90/110/120/130%) are preserved.
  if (escalaVersao < ESCALA_TEXTO_VERSAO && valor[AJ_ESCALA_TEXTO] == 0)
    valor[AJ_ESCALA_TEXTO] = valorPadrao[AJ_ESCALA_TEXTO];
  // Indice dos fatores antigos (80-150%) vira Automatico uma vez; no TPK, o 115%
  // escolhido na versao 1 (#1340) continua.
  tamanhoUiMigrar();
  // Tela de descanso: "Escolhas do Sense" virou o padrao (26/12, dono). Uma vez, quem estava no
  // padrao antigo (Catalogo) passa para ele; "Minha lista e Continuar" foi escolha e fica. Quem
  // voltar ao Catalogo depois disto grava a versao 1 e nao e mexido.
  if (descansoFonteVersao < 1 && valor[AJ_DESCANSO_FONTE] == 0) valor[AJ_DESCANSO_FONTE] = valorPadrao[AJ_DESCANSO_FONTE];
  if (amigosEstiloVersao < 1 && amigosEstiloCru >= 0)
    valor[AJ_AMIGOS_ESTILO] = amigosEstiloMigrar(amigosEstiloCru);
  if (!viuSinopse) {
    if (sinopseQuatro >= 0) valor[AJ_HERO_SINOPSE_TAM] = sinopseQuatro > 0;
    else if (sinopseAntiga >= 0) valor[AJ_HERO_SINOPSE_TAM] = sinopseAntiga > 0;
  }
  // Chapters were off by default: On there was a choice, and it meant every
  // kind. Off cannot be told from the old default and takes the new one.
  if (!viuCapTipos && capAntigo == 0) valor[AJ_CAPITULOS] = 7;
  if (!viuLeg2Opacidade && leg2OpacidadeAntiga >= 0)
    valor[AJ_LEG2_OPACIDADE] = leg_opacidade_secundaria_migrar(leg2OpacidadeAntiga);
  if (!viuLeg2Escala && leg2TamanhoAntigo >= 0) {
    static const int pct[] = {0,60,80,100,120,140,160,170,180,190,200,210,220,230,240,250,260,270,280,290,300};
    int p = pct[leg2TamanhoAntigo];
    valor[AJ_LEG2_TAMANHO] = p ? 1 + (p - TXT_LEG_PCT_MIN) / 10 : 0;
  }
  if (!viuMedidor && medidorAntigo >= 0) valor[AJ_MEDIDOR] = medidorAntigo == 0 ? 3 : 0;
  if (!viuPaginaEstilo && paginaEstiloAntigo >= 0) valor[AJ_PAGINA_ESTILO] = 0;   // Vitrine
  if (!viuRes && resAntiga >= 0) {
    valor[AJ_RESOLUCAO] = res_migrar(resAntiga);
    printf("[ajustes] resolucao da interface: resolucao_ui %d -> resolucaoUi %d\n", resAntiga, valor[AJ_RESOLUCAO]);
  }
  if (!viuEspera && prazoAntigo >= 0) {
    static const int DE_PARA[4] = { 1, 2, 3, 6 };   // 3 s, 5 s, 8 s, Todos
    valor[AJ_FONTE_PRAZO] = prazoAntigo < 4 ? DE_PARA[prazoAntigo] : valorPadrao[AJ_FONTE_PRAZO];
  }
#ifdef NV_TPK
  if (!viuDtsTpk && (dtsSaidaAntiga >= 0 || dtsModoAntigo >= 0)) {
    valor[AJ_DTS_AC3] = dtsTpkMigrar(dtsModoAntigo, dtsSaidaAntiga);
    printf("[ajustes] DTS/TrueHD: dtsSaidaLocal %d + dtsTpkModoLocal %d -> dtsTpkLocal %d\n", dtsSaidaAntiga, dtsModoAntigo,
           valor[AJ_DTS_AC3]);
  }
#else
  if (!viuDtsTpk && dtsSaidaAntiga >= 0) valor[AJ_DTS_AC3] = dtsSaidaAntiga == 1 ? 2 : 1;
#endif
  if (!viuFoco && focoAntigo >= 0) {
    valor[AJ_FOCO_TRAILER] = focoTrailerMigrar(focoAntigo);
    printf("[ajustes] trailer do cartaz em foco: focusedPosterBackdropTrailerEnabled %d -> trailerCartazModo %d\n",
           focoAntigo, valor[AJ_FOCO_TRAILER]);
  }
  // Escolha manual: "idioma" gravado e SEM a marca de automatico (arquivo de
  // antes da marca, ou de quem escolheu). Sem "idioma" nenhum, nunca houve
  // escolha e o automatico vale.
  if (viuIdioma && !(viuAuto && autoGravado)) valor[AJ_IDIOMA] = 1 + idiomaGravado;
  else valor[AJ_IDIOMA] = 0;
  // No automatico, o gravado e o ultimo resolvido: a TV abre nele e a conta,
  // quando chegar, corrige.
  if (valor[AJ_IDIOMA] == 0 && viuIdioma) idiomaEfetivo = idiomaGravado;
  // #509: "Som do trailer na pagina do titulo" virou o UNICO "Som do trailer".
  // Quem tinha som na pagina mantem o som: o ajuste unico herda a escolha (uma
  // vez; a chave velha fica Desligada no arquivo e nao força mais nada).
  // gravar() e DEPOIS do idioma restaurado: gravar antes levava ao disco o
  // idioma do arranque com a marca de automatico, e a escolha manual desta TV
  // se perdia no arranque seguinte.
  // A migracao do provedor de poster ANTES de qualquer gravar() do arranque:
  // prov= so pode ser persistido com o provedor efetivo ja resolvido — a
  // gravacao abaixo (som do trailer) ia ao disco com o indice cru da versao
  // antiga (3 = Modelo proprio) marcado como novo (3 = Posters+) (#739).
  posterProvMigrar();
  if (lig(AJ_DET_TRAILER_SOM)) {
    valor[AJ_DET_TRAILER_SOM] = 1;
    if (!lig(AJ_HERO_TRAILER_SOM)) {
      valor[AJ_HERO_TRAILER_SOM] = 0;
      printf("[ajustes] som do trailer: trailerDetalheSomLocal ligado -> Som do trailer ligado\n");
    }
    gravar();
  }
    if (amigosEstiloVersao < 1 && amigosEstiloCru >= 0) migrarAmigosEstilo = 1;
  }
  fclose(f);
  efeitos720Migrar(1);
  if (escalaVersao < ESCALA_TEXTO_VERSAO || migrarAmigosEstilo) gravar();
  // "DINAMICA ESTILIZADA" SAIU (03/10/2026): a base tingida virou o Fundo
  // Frost, que vale para qualquer acento. Quem a tinha abre em Da arte + Frost
  // — a mesma cor viva, o mesmo fundo de um matiz so — e o arquivo e regravado.
  if (valor[AJ_TEMA] == AJ_TEMA_ESTILIZADA) {
    valor[AJ_TEMA] = AJ_TEMA_DINAMICA;
    valor[AJ_FUNDO] = FUNDO_FROST;
    printf("[ajustes] tema estilizado -> Da arte + Fundo Frost\n");
    gravar();
  }
  // MIGRACAO UNICA (2.0.2, owner): everyone goes to Automatic once, 4K stored
  // or not (resolucao.h: Automatic now probes 4K by itself). The flag is per
  // TV (data folder); any change made AFTER it is respected.
  { char *m = dados_ler(RES_ARQ_MIGRADA);
    if (m) free(m);
    else {
      if (performanceAutoVersao < 1) {
        valor[AJ_RESOLUCAO] = RES_AUTO;
        dados_apagar(RES_ARQ_RECUO); dados_apagar(RES_ARQ_AUTO);
      }
      dados_gravar(RES_ARQ_MIGRADA, "1\n");
      gravar();
    } }
  // MIGRACAO UNICA (1.5.1, #149): religa o envio automatico. Ate a 1.5.0 a
  // abertura da tela de Ajustes desligava o envio e a gravacao seguinte
  // levava o "desligado" ao disco — quem o tem no arquivo, na maioria, nao
  // escolheu isso. O dono decidiu religar uma vez. A unica recusa que se sabe
  // distinguir e o "nao" do cartao de consentimento do Tizen
  // (telemetria-perguntado.txt = 0): essa fica. A marca mora ao lado do
  // ajustes.txt, e o gravar() abaixo e quem avisa o IDBFS no Tizen.
  { char marca[640];
    FILE *m;
    snprintf(marca, sizeof marca, "%s/envio-151.txt", dirAjustes);
    m = fopen(marca, "r");
    if (m) fclose(m);
    else {
      char *resp = dados_ler("telemetria-perguntado.txt");
      int disseNao = resp && resp[0] == '0';
      free(resp);
      if (!disseNao && valor[AJ_ENVIO_AUTO] != 0) {
        valor[AJ_ENVIO_AUTO] = 0;
        printf("[ajustes] envio automatico religado (migracao unica do #149)\n");
        fflush(stdout);
      }
      m = fopen(marca, "w");
      if (m) { fputs("1\n", m); fclose(m); }
      gravar();
    } }
#if (defined(__EMSCRIPTEN__) || defined(NV_TPK)) && !defined(NV_TRAILER_AUTO_TIZEN)
  // MIGRACAO UNICA (1.3.10): o .wgt da 1.3.9 saiu de uma build com
  // NV_TRAILER_AUTO_TIZEN (a das fotos das notas), entao na Samsung o
  // autoplay do trailer nasceu LIGADO — e qualquer gravacao de ajustes
  // naquela versao escreveu "trailerAuto 0" no arquivo, o que o padrao novo
  // acima nao alcanca. Uma vez, marcada em disco, os dois voltam a
  // desligado; quem quiser liga de novo e a escolha fica.
  { char *m = dados_ler("trailer-1310.txt");
    if (m) free(m);
    else {
      // V_LIGA e { Ligado, Desligado }: 1 e DESLIGADO (ver lig()).
      valor[AJ_DET_TRAILER_AUTO] = 1;
      valor[AJ_HERO_TRAILER] = 1;
      dados_gravar("trailer-1310.txt", "1\n");
      gravar();
    } }
#endif
  // MIGRACAO UNICA (2.0.3, dono): o tamanho dos Ajustes volta ao padrao de 80%
  // para quem ainda esta no padrao antigo (90%, ate e87ecb3c). O arquivo grava
  // o indice, entao 90% guardado e quase sempre o padrao que ninguem escolheu.
  // Quem tem 100% escolheu, e quem trocar depois desta marca, fica.
  { char *m = dados_ler("ajustesescala-203.txt");
    if (m) free(m);
    else {
      if (valor[AJ_TAMANHO_AJUSTES] == 1) {
        valor[AJ_TAMANHO_AJUSTES] = 0;
        printf("[ajustes] tamanho dos ajustes 90%% -> 80%% (migracao unica da 2.0.3)\n");
      }
      dados_gravar("ajustesescala-203.txt", "1\n");
      gravar();
    } }
  // 2.0.5: move the old factory 80% to 100% once. The 2.0.3 marker above
  // preserves later 90% choices; this marker preserves every later choice.
  // Old files cannot distinguish an explicit 80% from the factory default.
  { char *m = dados_ler("ajustesescala-205.txt");
    if (m) free(m);
    else {
      if (valor[AJ_TAMANHO_AJUSTES] == 0) {
        valor[AJ_TAMANHO_AJUSTES] = 2;
        printf("[ajustes] tamanho dos ajustes 80%% -> 100%% (migracao unica da 2.0.5)\n");
      }
      dados_gravar("ajustesescala-205.txt", "1\n");
      gravar();
    } }
  // MIGRACAO UNICA (2.0): o fundo da escolha de perfil volta a Filmes (0, a
  // parede de cartazes de cada perfil, PS_FUNDO_FILMES em psestilos.h) para
  // todo mundo, uma vez. O dono decidiu: quem tinha Listras ou Arte do perfil
  // de antes nunca veria a tela nova. Quem trocar depois, fica. Em GPU fraca
  // perfilsel.c ainda desenha Luz no lugar.
  // 2.1: aposentada a migracao acima. Conservar a escolha explicita inclusive
  // na primeira leitura do arquivo depois de instalar ou restaurar o app.
  // MIGRACAO UNICA (2.0): a aparencia de quem ja tinha o app vira a de fabrica
  // da 2.0 — Da arte (era Imersiva ate o dono trocar, 05/10), Cor da logo ligada, fundo Frost e interface de vidro
  // desligada. Decisao do dono (05/10/2026): "para novos e antigos usuarios".
  // Uma vez so; quem trocar depois, fica. Em modo seguro (SEGURO) a cor
  // dinamica continua desligada na leitura, como sempre.
  { char *m = dados_ler("aparencia-20.txt");
    if (m) free(m);
    else {
      printf("[ajustes] aparencia -> Da arte + Cor da logo + Frost, sem vidro (migracao unica da 2.0)\n");
      valor[AJ_TEMA] = AJ_TEMA_DINAMICA;
      valor[AJ_COR_LOGO] = 0;        // V_LIGA: 0 = Ligado
      valor[AJ_FUNDO] = FUNDO_FROST;
      if (performanceAutoVersao < 1) valor[AJ_VIDRO] = 1;
      dados_gravar("aparencia-20.txt", "1\n");
      gravar();
    } }
  // MIGRACAO UNICA (2.0.5): a profundidade virou o reflexo do foco do GFX_CARD,
  // com um controle so (intensidade = AJ_PROF_BRILHO). Os valores antigos eram
  // de outro efeito (realce de topo, borda e cobertura por tipo de cartao), entao
  // todo mundo cai no padrao novo: ligado, 100%. Decisao do dono (12/10/2026).
  { char *m = dados_ler("profundidade-205.txt");
    if (m) free(m);
    else {
      printf("[ajustes] profundidade -> reflexo do foco ligado, 100%% (migracao unica da 2.0.5)\n");
      valor[AJ_PROF] = 0;            // V_LIGA: 0 = Ligado
      valor[AJ_PROF_BRILHO] = 100;
      dados_gravar("profundidade-205.txt", "1\n");
      gravar();
    } }
  // MIGRACAO UNICA (2.0.6, dono 19/10/2026): "Ampliar interface" de fabrica
  // virou App (4K) em vez de TV. Quem nunca tocou nesta opcao recebe o novo
  // padrao uma so vez; quem ja tinha gravado sua escolha (explicitamente TV)
  // mantem. Como o arquivo nao distingue "default" de "never touched",
  // usamos um marcador.
  { char *m = dados_ler("ampliarUi-206.txt");
    if (m) free(m);
    else {
      if (performanceAutoVersao < 1 && valor[AJ_AMPLIAR_UI] == 0) {
        valor[AJ_AMPLIAR_UI] = 1;
        printf("[ajustes] ampliar interface -> App (4K) by default (migracao unica da 2.0.6)\n");
      }
      dados_gravar("ampliarUi-206.txt", "1\n");
      gravar();
    } }
  // MIGRACAO UNICA (2.1, P0-1): legacy 2.0 saves wrote vidroContornoLocal 0 or 2.
  // Switch Contorno do vidro once to Desligado (1) across main & profile files,
  // preserving AJ_VIDRO so upgrading users never lose glass.
  { char *m = dados_ler("contorno-21.txt");
    if (m) free(m);
    else {
      int mudou = valor[AJ_VIDRO_CONTORNO] != 1;
      if (mudou) {
        valor[AJ_VIDRO_CONTORNO] = 1;
        printf("[ajustes] contorno do vidro -> Desligado (migracao unica da 2.1)\n");
      }
      for (int p = 1; p <= CONTA_PERFIL_MAX; p++)
        perfilMigrarContorno21(p);
      dados_gravar("contorno-21.txt", "1\n");
      if (mudou) gravar();
    } }
#ifdef NV_TEX_MB_FIXO
  memoriaMigrar();
#endif
  // MIGRACAO UNICA (2.0.6, #429): "hr", "sr" e "bs" entraram no FIM de
  // OPCOES_COD (depois do "~"), nunca no meio — a regra de linguas.c. Este
  // arquivo grava o INDICE da opcao, entao todo indice ate 30 continua
  // apontando para o mesmo idioma de sempre, sem tocar em nada. O conserto
  // possivel e para a janela de desenvolvimento em que os tres estavam NO
  // MEIO (indices 16-18): la o maximo era 33, entao um arquivo com 31, 32
  // ou 33 so podia vir daquela build — e recua 3 ("~" volta a ser "~").
  // Indices 17 a 30 nao da para distinguir: o mesmo numero existia antes
  // com outro idioma, e mexer neles trocaria a lingua de quem nunca viu a
  // janela — esses ficam como estao. "idiomas-206.txt" marca quem ja passou.
  { char *m = dados_ler("idiomas-206.txt");
    if (m) free(m);
    else {
      // So desloca o que veio do ARQUIVO (viuLingua): o padrao de audio
      // (LING_OPC_ORIGINAL) nao pode entrar aqui — sem ajustes.txt nao ha
      // o que reinterpretar.
      static const int L[3] = { AJ_LEG_LINGUA, AJ_LEG_LINGUA2, AJ_AUD_LINGUA };
      int k, mexeu = 0;
      for (k = 0; k < 3; k++)
        if (viuLingua[k] && valor[L[k]] > LING_OPC_ORIGINAL) { valor[L[k]] -= 3; mexeu = 1; }
      if (mexeu)
        printf("[ajustes] idiomas 31+ -> -3 (migracao unica da 2.0.6, #429)\n");
      dados_gravar("idiomas-206.txt", "1\n");
      if (mexeu) gravar();
    } }
  // Owner: reset even saved manual performance choices once per device.
  // Run after legacy migrations so they cannot replace Automatic.
  performanceAutoMigrar();
  // O limite mora em fileiras.c; esta linha e so o espelho dele. Ler daqui em
  // vez de gravar evita a divergencia: o arquivo de ajustes nao guarda o
  // numero, entao nao ha como os dois discordarem.
  valor[AJ_FIL_LIMITE] = fil_limite_gravado();
  // A escolha lida do disco so existe de verdade quando chega em linguas.c.
  rotulosDeIdioma();
  aplicarIdioma(AJ_LEG_LINGUA);
  aplicarIdioma(AJ_LEG_LINGUA2);
  aplicarIdioma(AJ_AUD_LINGUA);
  aplicarIdioma(AJ_AUD_LINGUA2);
  ajFonteInterfaceAplicar();
  tamanhoUiAplicar();
  gfx_escala_txt_definir(ajustes_escala_texto());
  interfaceAplicar();
  // O teto de imagens escolhido vale desde o arranque, nao so quando a tela
  // de Ajustes e aberta. tex_iniciar ja rodou (main.c); isto so o corrige.
  if (valor[AJ_TEX_MB] > 0) tex_definir_orcamento_mb(ajustes_tex_mb());
  pstAplicar();
  ajPenFeaturesApply();
  ajEpgMemoriaAplicar();
  legenda2_atualizar_offset_manual(ajustes_leg2_atraso());
  ppReconciliar();
  previaAplicar();
  valor[AJ_CW_RETOMAR_AUTO] = cwRetomarAuto ? 0 : 1;
  ajSombraSync();   // o que veio do disco nao e mudanca de ninguem
  publicarPreferenciasPerfil();
  assMotorPublicar();   // o espelho do motor ASS reflete o arquivo inteiro lido
  farolAvisosPublicar();
  dormiuPublicar();
  farolGostoEspelhar();
  ajSenseGen++;
}

static int prepararArquivoVetor(const int *vv, const char *nome, char *tmp, size_t cap) {
  FILE *f;
  int i;
  if (!dirAjustes[0] || !vv) return 0;
  int n = snprintf(tmp, cap, "%s/%s", dirAjustes, nome);
  if (n < 0 || (size_t)n >= cap) return 0;
  f = fopen(tmp, "w");
  if (!f) return 0;
  for (i = 0; i < AJ_N; i++) {
    // "-" marca linha local (versao, espaco, conta): nao tem valor para
    // guardar. Acao tambem nao. E chave ausente NUNCA vai para o arquivo — foi
    // um "(null) 0" gravado assim que derrubou o app na leitura seguinte.
    if (!CHAVE[i] || CHAVE[i][0] == '-') continue;
    if (OPCOES[i].tipo == OP_LEITURA || OPCOES[i].tipo == OP_ACAO) continue;
    if (i == AJ_IDIOMA) {
      // O numero do disco e o IDIOMA_* em vigor; a marca diz se e automatico.
      fprintf(f, "%s %d\n", CHAVE[i], ajustes_idioma());
      fprintf(f, "idiomaAutoLocal %d\n", vv[i] == 0);
      fprintf(f, "idiomaFonteLocal %d\n", idiomaFonteGravada);
      continue;
    }
    fprintf(f, "%s %d\n", CHAVE[i], vv[i]);
  }
  fprintf(f, "cwRetomarAutoLocal %d\n", cwRetomarAuto);
  fprintf(f, "notaTituloFontes");
  for (i = 0; i < EX_NFONTES; i++) fprintf(f, " %d", ajustes_nota_fonte(i));
  fprintf(f, "\n");
  fprintf(f, "escalaTextoVersaoLocal %d\n", ESCALA_TEXTO_VERSAO);
  fprintf(f, "tamanhoUiVersaoLocal %d\n", TAMANHO_UI_VERSAO);
  fprintf(f, "friendsRowStyleVersaoLocal 1\n");
  fprintf(f, "descansoFonteVersaoLocal 1\n");
  fprintf(f, "vidroOpacVersaoLocal %d\n", vidroOpacVersao);
  fprintf(f, "performanceAutoVersaoLocal %d\n", performanceAutoVersao);
  if (memoriaEscolhida) fprintf(f, "texturasEscolhaLocal 1\n");
  if (bibliotecaFonteEscolhida) fprintf(f, "bibliotecaFonteEscolhidaLocal 1\n");
  {
    int erro = ferror(f);
    if (fflush(f)) erro = 1;
#ifdef AJUSTES_TESTE
    if (ajSenseFalhaEtapa == 1) erro = 1;
#endif
    if (fclose(f)) erro = 1;
#ifdef AJUSTES_TESTE
    if (ajSenseFalhaEtapa == 2) erro = 1;
#endif
    if (erro) { remove(tmp); return 0; }
#ifdef AJUSTES_TESTE
    if (ajSenseFalhaEtapa == 3) { remove(tmp); return 0; }
#endif
  }
  return 1;
}

static int gravarArquivoVetor(const int *vv) {
  char caminho[600], tmp[600];
  if (!prepararArquivoVetor(vv, "ajustes.tmp", tmp, sizeof tmp)) return 0;
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dirAjustes);
  if (rename(tmp, caminho)) { remove(tmp); return 0; }
  return 1;
}

static void vetorParaTV(int *vv) {
  int i;
  // 2.1: com a edicao de outro perfil em curso, o arquivo da TV leva os valores
  // do perfil ATIVO (edSalvo) nas chaves do perfil: se o app cair no meio, o
  // proximo arranque nao herda o visual do perfil que estava sendo editado.
  memcpy(vv, valor, AJ_N * sizeof *vv);
  if (edPerfil) for (i = 0; i < AJ_N; i++) if (dePerfil(i)) vv[i] = edSalvo[i];
}

static void publicarGravacao(void) {
  int provAntes;
  publicarPreferenciasPerfil();
  ajSenseGen++;
  // SAMSUNG (#85, 21/09/2026): o arquivo fica no IDBFS, e o IDBFS so vai ao
  // IndexedDB quando alguem marca o sistema de arquivos como sujo. Este
  // gravador escreve por fora de dados_gravar e nunca marcava: qualquer
  // ajuste local (borda do cartaz, tamanho do poster, profundidade, cor de
  // destaque, fonte ao reproduzir) sobrevivia so ate a proxima descarga que
  // OUTRO modulo pedisse — e num app que so navegou, ate o proximo arranque,
  // onde voltava ao padrao. Na LG o disco e real e nada disto acontecia.
    if (edPerfil) {   // o perfil editado leva os valores atuais; a parte da conta fica pendente dele
    int antes[AJ_N], k, mudouConta = 0;
    char tem[AJ_N];
    memcpy(antes, valorPadrao, sizeof antes);
    perfilLerVetor(edPerfil, antes, tem);
    for (k = 0; k < AJ_N; k++) if (dePerfil(k) && ajustes_escopo(k) == 2 && antes[k] != valor[k]) mudouConta = 1;
    perfilGravarVetor(edPerfil, valor);
    if (mudouConta) sync_marcar_ajustes_pendentes_perfil(edPerfil);
  }
  dados_marcar_sujo(0);
  ajLogDiff();
  if (ajOrigem) protegerLocais();
  legenda2_atualizar_offset_manual(ajustes_leg2_atraso());
  // Provedor de poster ou idioma da interface mudaram? So reconfigura se a
  // configuracao final for outra (reconfigurar zera a memoria de falhas).
  pstAplicar();
  // prov= tem de chegar a posteres.txt TAMBEM pela troca de provedor nos
  // Ajustes (valor[] + gravar(), sem campo de texto): sem esta linha, escolher
  // Posters+ (3) deixava o arquivo sem prov= e a migracao do boot seguinte
  // lia o 3 como o antigo "Modelo proprio" (#739).
  provAntes = pstProvArq;
  // O valor persistido e o EFETIVO: no arranque, posterProvMigrar() ja rodou
  // antes de qualquer gravar() (foi movida para antes da migracao do som do
  // trailer), entao aqui valor[] ja e o provedor resolvido (#739).
  if (provAntes != valor[AJ_POSTER_PROV]) {
    pstProvArq = valor[AJ_POSTER_PROV];
    pstSalvar();
  }
}

static int gravar(void) {
  int vv[AJ_N];
  if (!dirAjustes[0]) return 0;
  vetorParaTV(vv);
  if (!gravarArquivoVetor(vv)) return 0;
  publicarGravacao();
  return 1;
}

// Sob a trava do lote: o temporario tem nome fixo, e outra instancia do app na
// mesma pasta poderia troca-lo entre o preparo e a leitura.
static int calibraGravarTrancado(void *contexto) {
  const int *vv = contexto;
  char tmp[600], marca[48];
  // Reusar o formato completo, inclusive escopo, idioma e marcadores de
  // migracao. O lote e o editor comum usam seus proprios temporarios.
  const char *nome = "calibracao-ajustes.tmp";
  if (!prepararArquivoVetor(vv, nome, tmp, sizeof tmp)) return 0;
  char *conteudo = dados_ler(nome);
  remove(tmp);
  if (!conteudo || !*conteudo) { free(conteudo); return 0; }
  snprintf(marca, sizeof marca, "v=1 gravou=1 luz=%d texto=%d\n", vv[AJ_LUZ_FUNDO], vv[AJ_TEXTO_BRILHO]);
  DadosGravacao lote[] = { { "ajustes.txt", conteudo }, { DADOS_CALIBRACAO, marca } };
  int ok = dados_gravar_lote(lote, 2);
  free(conteudo);
  return ok;
}

int ajustes_calibra_gravar(int luz, int texto) {
  int vv[AJ_N];
  calLuz = calTexto = -1;
  // Sem pasta gravavel, ajustes_dir aponta para a pasta do aplicativo e
  // dados_dir fica vazio: nao ha lote, e a escolha vale so nesta sessao.
  int soSessao = !dados_persistente();
  int pasta = dirAjustes[0] && !strcmp(dirAjustes, dados_dir());
  if (!pasta && !soSessao) return 0;
  vetorParaTV(vv);
  vv[AJ_LUZ_FUNDO] = nivel4(luz, 2);
  vv[AJ_TEXTO_BRILHO] = nivel4(texto, 1);
  int gravou = pasta && dados_lote_executar(calibraGravarTrancado, vv);
  // Tizen Web sem IDBFS: nada sobrevive ao fechar, e tentar de novo nao muda
  // isso. A escolha vale nesta sessao, como nas outras linhas de Ajustes.
  if (!gravou && !soSessao) return 0;
  if (soSessao) printf("[calibra] sem armazenamento persistente, a escolha vale so nesta sessao\n");
  valor[AJ_LUZ_FUNDO] = vv[AJ_LUZ_FUNDO];
  valor[AJ_TEXTO_BRILHO] = vv[AJ_TEXTO_BRILHO];
  AJ_COM_ORIGEM(AJLOG_CENTRAL, publicarGravacao());
  // So pede a descarga ao IndexedDB. Quem confirma e dados_sincronizar.
  dados_sincronizar_logo();
  return 1;
}


// POSTERES PERSONALIZADOS (posterprov.h). Os campos moram em posteres.txt
// (chave=valor por linha) na pasta de dados: por aparelho, como fanart.txt e
// p2p.txt. O provedor escolhido mora em ajustes.txt (posterProvLocal).
//
// NADA DISTO VAI PARA O LOG NEM PARA A TELA POR INTEIRO: o token e a chave
// aparecem mascarados ("····abcd"), como a chave do fanart.tv.
static char pstInst[PP_INSTANCIA_MAX], pstToken[PP_TOKEN_MAX + 1], pstExtra[PP_EXTRA_MAX + 1];
static char pstChave[PP_CHAVE_MAX], pstModelo[PP_MODELO_MAX];
// Provedor gravado em posteres.txt pela versao NOVA (-1 = arquivo de versao
// antiga ou ausente). Sem este marcador o indice 3 de posterProvLocal e
// ambiguo: antes de Posters+ existir, 3 era "Modelo proprio"; agora e
// Posters+. A versao nova sempre grava prov=, e so ela. Definida adiante;
// declarada no bloco de estaticas do topo porque gravar() tambem a usa.
// Ultima recusa de um campo digitado (0 = nenhuma); aviso imediato e linha "Testar".
enum { PST_OK = 0, PST_TOKEN_RUIM, PST_INST_RUIM, PST_EXTRA_RUIM, PST_CHAVE_RUIM, PST_MODELO_RUIM,
       PST_MODELO_LONGO };
static int pstAviso;

static const char *pstCodigoLingua(void) {
  // idioma_iso cobre TODOS os idiomas da interface. A tabela local de oito
  // que havia aqui caia no "pt" do fim para os 24 idiomas de 2026-09 —
  // italiano, holandes, japones... — e o provedor de poster recebia lang=pt
  // com o app em outra lingua: posters em portugues na interface alheia
  // (#634).
  return idioma_iso(ajustes_idioma());
}
// Copia sem estourar `n` (e sem o aviso de truncamento do snprintf).
static void pstCopia(char *dst, size_t n, const char *src) {
  size_t k = src ? strlen(src) : 0;
  if (k >= n) k = n - 1;
  if (k) memcpy(dst, src, k);
  dst[k] = 0;
}
static void pstAplicar(void) {
  PosterProvCfg c;
  memset(&c, 0, sizeof c);
  c.prov = valor[AJ_POSTER_PROV];
  pstCopia(c.instancia, sizeof c.instancia, pstInst);
  pstCopia(c.token, sizeof c.token, pstToken);
  pstCopia(c.extra, sizeof c.extra, pstExtra);
  pstCopia(c.chave, sizeof c.chave, pstChave);
  pstCopia(c.modelo, sizeof c.modelo, pstModelo);
  pstCopia(c.lang, sizeof c.lang, pstCodigoLingua());
  if (memcmp(&c, posterprov_cfg(), sizeof c)) posterprov_configurar(&c);
}
static void pstSalvar(void) {
  char b[PP_INSTANCIA_MAX + PP_TOKEN_MAX + PP_EXTRA_MAX + PP_CHAVE_MAX + PP_MODELO_MAX + 64];
  // prov= vai SEMPRE: sem ele, um posterProvLocal=3 antigo (Modelo proprio,
  // antes de Posters+ entrar no enum) e um 3 novo (Posters+) se confundem
  // quando os campos de instancia e o modelo dividem o arquivo (#739).
  snprintf(b, sizeof b, "prov=%d\ninst=%s\ntoken=%s\nextra=%s\nchave=%s\nmodelo=%s\n",
           valor[AJ_POSTER_PROV], pstInst, pstToken, pstExtra, pstChave, pstModelo);
  dados_gravar("posteres.txt", b);
}
static void posterProvMigrar(void) {
  // Arquivo SEM prov= veio de versao antiga, em que o indice 3 so podia ser
  // "Modelo proprio" — Posters+ nao existia. Arquivo COM prov= ja e da versao
  // nova: o indice de ajustes.txt nao e ambiguo e fica como esta.
  if (pstProvArq < 0 && valor[AJ_POSTER_PROV] == PP_POSTERSPLUS)
    valor[AJ_POSTER_PROV] = PP_MODELO;
}

static void pstCarregar(void) {
  char *t = dados_ler("posteres.txt"), *p, *fim;
  char v[PP_MODELO_MAX + 8];
  pstInst[0] = pstToken[0] = pstExtra[0] = pstChave[0] = pstModelo[0] = 0;
  pstProvArq = -1;
  for (p = t; p && *p; p = fim ? fim + 1 : NULL) {
    char *eq;
    size_t n;
    fim = strchr(p, '\n');
    n = fim ? (size_t)(fim - p) : strlen(p);
    eq = memchr(p, '=', n);
    if (!eq) continue;
    { size_t nv = n - (size_t)(eq + 1 - p);
      if (nv >= sizeof v) continue;
      memcpy(v, eq + 1, nv); v[nv] = 0;
      if (nv && v[nv - 1] == '\r') v[nv - 1] = 0; }
    // Reaplica as MESMAS validacoes de quando se digita: arquivo editado a mao
    // ou de outra versao nao pode virar URL torta.
    if (!strncmp(p, "prov=", 5)) { int pv = atoi(v); pstProvArq = pv >= PP_DESLIGADO && pv <= PP_MODELO ? pv : -1; }
    else if (!strncmp(p, "inst=", 5)) { if (!posterprov_normalizar_instancia(v, pstInst, sizeof pstInst)) pstInst[0] = 0; }
    else if (!strncmp(p, "token=", 6)) { if (!posterprov_extrair_token(v, pstToken, sizeof pstToken, NULL, 0)) pstToken[0] = 0; }
    else if (!strncmp(p, "extra=", 6)) { if (!posterprov_extra_normalizar(v, pstExtra, sizeof pstExtra)) pstExtra[0] = 0; }
    else if (!strncmp(p, "chave=", 6)) { pstCopia(pstChave, sizeof pstChave, v); }
    else if (!strncmp(p, "modelo=", 7)) { if (posterprov_modelo_valido(v)) pstCopia(pstModelo, sizeof pstModelo, v); }
  }
  free(t);
}
// O que a pessoa digitou/colou num campo. Vazio apaga.
static void pstDefinir(int op, const char *texto) {
  char b[PP_MODELO_MAX + 8], inst[PP_INSTANCIA_MAX];
  size_t i = 0, k, nTexto = texto ? strlen(texto) : 0;
  pstAviso = PST_OK;
  while (texto && (texto[i] == ' ' || texto[i] == '\t')) i++;
  pstCopia(b, sizeof b, texto ? texto + i : "");
  k = strlen(b);
  while (k && (b[k - 1] == ' ' || b[k - 1] == '\t')) b[--k] = 0;
  switch (op) {
    case AJ_POSTER_INST:
      if (!b[0]) pstInst[0] = 0;
      else if (!posterprov_normalizar_instancia(b, pstInst, sizeof pstInst)) { pstAviso = PST_INST_RUIM; goto recusado; }
      break;
    case AJ_POSTER_TOKEN:
      // Aceita o manifest colado inteiro: o host vira a instancia.
      if (!posterprov_extrair_token(b, pstToken, sizeof pstToken, inst, sizeof inst)) { pstAviso = PST_TOKEN_RUIM; goto recusado; }
      if (inst[0]) pstCopia(pstInst, sizeof pstInst, inst);
      break;
    case AJ_POSTER_EXTRA:
      if (!posterprov_extra_normalizar(b, pstExtra, sizeof pstExtra)) { pstAviso = PST_EXTRA_RUIM; goto recusado; }
      break;
    case AJ_POSTER_CHAVE: {
      PosterProvCfg c;
      char u[PP_URL_MAX];
      memset(&c, 0, sizeof c);
      c.prov = PP_RPDB;
      pstCopia(c.chave, sizeof c.chave, b);
      if (b[0] && !posterprov_montar_url(&c, "tt0111161", 0, "movie", u, sizeof u)) { pstAviso = PST_CHAVE_RUIM; goto recusado; }
      pstCopia(pstChave, sizeof pstChave, b);
      break; }
    case AJ_POSTER_MODELO:
      // Sintaxe certa mas endereco pronto acima de PP_URL_MAX: aviso de tamanho,
      // nao o de sintaxe (que mandaria corrigir o que esta certo).
      if (b[0] && !posterprov_modelo_cabe(b)) {
        pstAviso = posterprov_modelo_valido(b) ? PST_MODELO_LONGO : PST_MODELO_RUIM;
        goto recusado;
      }
      pstCopia(pstModelo, sizeof pstModelo, b);
      break;
  }
  pstSalvar();
  pstAplicar();
  printf("[poster] modelo salvo (n=%zu)\n", nTexto);
  fflush(stdout);
  return;
recusado:
  { static const char *motivos[] = { "", "token invalido", "instancia invalida", "parametros invalidos",
                                   "chave invalida", "sintaxe invalida", "endereco pronto longo demais" };
    char url[96];
    // Sem esquema pode ser a chave nua: rede_url_publica a devolveria inteira.
    const char *publica = (!strncmp(b, "http://", 7) || !strncmp(b, "https://", 8)) ? b : "";
    printf("[poster] modelo recusado: %s (n=%zu) %s\n", motivos[pstAviso], nTexto,
           posterprov_redigir(publica, url, sizeof url));
    fflush(stdout); }
  uxNotificar(pstTexto(AJ_POSTER_TESTAR));
}

// "TESTAR POSTERES": baixa o cartaz de um filme conhecido. Um cartaz frio e
// montado no servidor (medido ~3 s na instancia publica), entao o prazo e de
// 20 s e a TV nao pode parar de desenhar: um fio por vez, recolhido em
// ajustes_atualizar (mesmo desenho do teste do servidor P2P).
static pthread_t pstFio;
static int pstFioVivo;
static _Atomic int pstTeste;            // 0 nunca, 1 testando, 2 pronto, 3 fio acabou
enum { PST_T_OK = 0, PST_T_CONFIG, PST_T_SEM_RESPOSTA, PST_T_NAO_IMAGEM };
static int pstTesteRes;
static long pstTesteKB, pstTesteMs;
static void *pstTesteFio(void *u) {
  PosterProvCfg c = *posterprov_cfg();
  char url[PP_URL_MAX];
  long n = 0;
  (void)u;
  if (!posterprov_montar_url(&c, "tt0111161", 278, "movie", url, sizeof url)) {
    pstTesteRes = PST_T_CONFIG;
  } else {
    Uint32 t0 = SDL_GetTicks();
    char *r = rede_baixar_bin(url, 20, &n);
    pstTesteMs = (long)(SDL_GetTicks() - t0);
    pstTesteKB = (n + 512) / 1024;
    if (!r || n <= 512) pstTesteRes = PST_T_SEM_RESPOSTA;
    else {
      const unsigned char *b0 = (const unsigned char *)r;
      int img = (b0[0] == 0xFF && b0[1] == 0xD8) || (b0[0] == 0x89 && b0[1] == 'P') ||
                (b0[0] == 'R' && b0[1] == 'I' && b0[2] == 'F' && b0[3] == 'F');
      pstTesteRes = img ? PST_T_OK : PST_T_NAO_IMAGEM;
    }
    free(r);
  }
  atomic_store_explicit(&pstTeste, 3, memory_order_release);
  return NULL;
}
static void pstTesteIniciar(void) {
  if (pstFioVivo) return;
  pstAviso = PST_OK;
  pstAplicar();
  atomic_store_explicit(&pstTeste, 1, memory_order_release);
  if (pthread_create(&pstFio, NULL, pstTesteFio, NULL) != 0) {
    pstTesteRes = PST_T_SEM_RESPOSTA;
    atomic_store_explicit(&pstTeste, 2, memory_order_release);
    return;
  }
  pstFioVivo = 1;
}
static void pstTesteRecolher(void) {
  if (pstFioVivo && atomic_load_explicit(&pstTeste, memory_order_acquire) == 3) {
    pthread_join(pstFio, NULL);
    pstFioVivo = 0;
    atomic_store_explicit(&pstTeste, 2, memory_order_release);
  }
}
static const char *pstMascara(const char *seg) {
  static char m[24];
  size_t n = strlen(seg);
  if (!n) return i18n("Não configurado");
  snprintf(m, sizeof m, "····%s", n > 4 ? seg + n - 4 : "");
  return m;
}
static const char *pstTexto(int op) {
  static char buf[96];
  switch (op) {
    case AJ_POSTER_INST:
      return pstInst[0] ? pstInst : i18n("Instância pública");
    case AJ_POSTER_TOKEN:  return pstMascara(pstToken);
    case AJ_POSTER_EXTRA:  return pstExtra[0] ? pstExtra : i18n("Nenhum");
    case AJ_POSTER_CHAVE:  return pstMascara(pstChave);
    case AJ_POSTER_MODELO:
      if (!pstModelo[0]) return i18n("Não configurado");
      return posterprov_redigir(pstModelo, buf, sizeof buf);   // so o host
    default: break;
  }
  // AJ_POSTER_TESTAR
  switch (pstAviso) {
    case PST_TOKEN_RUIM:  return i18n("token inválido (até 400 letras, números e _ . ~ = -)");
    case PST_INST_RUIM:   return i18n("endereço inválido");
    case PST_EXTRA_RUIM:  return i18n("parâmetros inválidos (fmt, format, config e c não valem)");
    case PST_CHAVE_RUIM:  return i18n("chave inválida");
    case PST_MODELO_RUIM: return i18n("modelo inválido: use http(s):// e {imdb}, {imdb_id}, {tmdb}, {tmdb_id}, {id}, {type} ou {tipo_tmdb}");
    case PST_MODELO_LONGO: return i18n("modelo longo demais: o endereço pronto passa de 2048 caracteres");
    default: break;
  }
  { int e = atomic_load_explicit(&pstTeste, memory_order_acquire);
    if (e == 0) return i18n("OK testa");
    if (e == 1 || e == 3) return i18n("testando…");
    switch (pstTesteRes) {
      case PST_T_OK:
        snprintf(buf, sizeof buf, i18n("funcionou · %ld KB em %ld ms"), pstTesteKB, pstTesteMs);
        return buf;
      case PST_T_CONFIG:       return i18n("configuração incompleta ou grande demais");
      case PST_T_NAO_IMAGEM:   return i18n("respondeu, mas não é uma imagem");
      default:                 return i18n("sem resposta do serviço");
    } }
}
// Teclado de cada campo. O TOKEN e o MODELO sao longos: usam o teclado LONGO.
static const char *PST_ALFA_INST   = "abcdefghijklmnopqrstuvwxyz0123456789.:-/_";
static const char *PST_ALFA_TOKEN  =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.~=-:/";
static const char *PST_ALFA_EXTRA  = "abcdefghijklmnopqrstuvwxyz0123456789=&_.,-%";
static const char *PST_ALFA_CHAVE  =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
// Chave do Google: as novas do AI Studio comecam por "AQ." (com o ponto).
static const char *PST_ALFA_GEMINI =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.";
static const char *PST_ALFA_APIKEY =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-./+=";
// O modelo leva a chave do servico no caminho: caixa mista e os sinais que
// uma URL aceita. So minusculas baixava a caixa da chave (#390).
static const char *PST_ALFA_MODELO =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:/.-_?=&{}%~+,;!*@$()";
static void pstAtivar(int op) {
  if (inativa(op)) return;
  switch (op) {
    case AJ_POSTER_INST:
      stCampo = op;
      teclado_abrir_com("Endereço do SpatialPosters", "Ex.: posters.meudominio.com ou 192.168.1.5:3000. Vazio usa a pública.",
                        PP_INSTANCIA_MAX - 1, PST_ALFA_INST, pstInst[0] ? pstInst : NULL);
      break;
    case AJ_POSTER_TOKEN:
      // O token NAO volta para o campo (a modal fica na tela e a tela vira foto).
      stCampo = op;
      teclado_abrir_com("Token do SpatialPosters", "Token ou endereço do manifest (…/c/TOKEN/manifest.json). Vazio apaga.",
                        PP_TOKEN_MAX, PST_ALFA_TOKEN, NULL);
      teclado_ocultar_contador(1);
      teclado_permitir_vazio(1);
      break;
    case AJ_POSTER_EXTRA:
      stCampo = op;
      teclado_abrir_com("Parâmetros do SpatialPosters", "Ex.: bs=vetro&side=right. Vazio apaga.",
                        PP_EXTRA_MAX, PST_ALFA_EXTRA, pstExtra[0] ? pstExtra : NULL);
      break;
    case AJ_POSTER_CHAVE:
      stCampo = op;
      teclado_abrir_com("Chave do RPDB", "Sua chave em ratingposterdb.com. Vazio apaga.",
                        PP_CHAVE_MAX - 1, PST_ALFA_CHAVE, NULL);
      teclado_ocultar_contador(1);
      teclado_permitir_vazio(1);
      break;
    case AJ_POSTER_MODELO:
      stCampo = op;
      teclado_abrir_com("Modelo de URL dos pôsteres", "Ex.: https://meu.servidor/{type}/{imdb}.jpg. Vazio apaga.",
                        PP_MODELO_MAX - 1, PST_ALFA_MODELO, pstModelo[0] ? pstModelo : NULL);
      break;
    case AJ_POSTER_TESTAR:
      pstTesteIniciar();
      break;
  }
}
#ifdef AJUSTES_TESTE
// #390: "Modelo de URL dos posteres" pelo caminho de verdade — a modal do
// campo, o texto que chega do celular, pstDefinir, posteres.txt e a leitura de
// volta. Devolve o aviso (PST_OK = 0) e o modelo relido em `lido`.
void teclado_teste_sistema(const char *t);
void teclado_teste_foco(int f, int c);
const char *ajustes_teste_poster_aviso(void) { return uxAviso; }
void ajustes_teste_poster_definir(int campo, const char *texto) {
  pstDefinir(AJ_POSTER_INST + campo, texto);
}
int ajustes_teste_poster_modelo(const char *colado, char *lido, size_t n) {
  valor[AJ_POSTER_PROV] = PP_MODELO;
  pstAtivar(AJ_POSTER_MODELO);
  if (!teclado_aberto()) return -1;
  uxAviso[0] = 0;
  teclado_teste_sistema(colado);
  teclado_teste_foco(0, 0);
  { SDL_Event e = {0}; int i;
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = SDLK_DOWN;
    for (i = 0; i < 20; i++) teclado_evento(&e);
    e.key.keysym.sym = SDLK_RIGHT; teclado_evento(&e); teclado_evento(&e);
    e.key.keysym.sym = SDLK_RETURN; teclado_evento(&e); }
  if (teclado_aberto()) return -1;
  ajustes_atualizar(0.016f, SDL_GetTicks());
  teclado_esquecer();
  pstModelo[0] = 0;
  pstCarregar();
  snprintf(lido, n, "%s", pstModelo);
  return pstAviso;
}
// So a leitura de posteres.txt (o que outra versao gravou), sem digitar nada.
void ajustes_teste_poster_recarregar(char *lido, size_t n) {
  pstModelo[0] = 0;
  pstCarregar();
  snprintf(lido, n, "%s", pstModelo);
}
// #739: prov= em posteres.txt decide se posterProvLocal=3 e Posters+ (novo)
// ou o antigo "Modelo proprio". O teste grava o arquivo como cada versao e
// le o indice final depois de pstCarregar + posterProvMigrar.
int ajustes_teste_poster_migrar(int provGravado, const char *inst, const char *modelo) {
  char b[PP_INSTANCIA_MAX + PP_MODELO_MAX + 64];
  if (provGravado >= 0)
    snprintf(b, sizeof b, "prov=%d\ninst=%s\ntoken=\nextra=\nchave=\nmodelo=%s\n",
             provGravado, inst ? inst : "", modelo ? modelo : "");
  else  // arquivo de versao antiga, sem prov=
    snprintf(b, sizeof b, "inst=%s\ntoken=\nextra=\nchave=\nmodelo=%s\n",
             inst ? inst : "", modelo ? modelo : "");
  dados_gravar("posteres.txt", b);
  pstCarregar();
  posterProvMigrar();
  return valor[AJ_POSTER_PROV];
}
void ajustes_teste_poster_definir_prov(int prov) { valor[AJ_POSTER_PROV] = prov; }
// #739: o fluxo REAL — prov= tem de chegar a posteres.txt via gravar() da
// troca de provedor, sem editar campo de texto. O teste muda valor[],
// chama o mesmo gravar() que os Ajustes chamam, e le o arquivo de volta.
int ajustes_teste_poster_prov_persiste(int prov) {
  int out = -1;
  valor[AJ_POSTER_PROV] = prov;
  if (!dirAjustes[0]) return -2;
  if (!gravar()) return -3;
  { char *t = dados_ler("posteres.txt");
    if (t && strstr(t, "prov=")) out = atoi(strstr(t, "prov=") + 5);
    free(t); }
  return out;
}
#endif


// IDIOMA AUTOMATICO — o resto (estado e regra: ver ajustes_idioma e idiomaauto.h).
//
// Aplica a regra sobre o que se sabe AGORA (conta, TV) e, se o idioma mudou,
// grava, remonta as fileiras e avisa. `notificar` e 0 no arranque (a TV ainda
// nem desenhou nada) e 1 depois; sem ajustes_idioma_auto_iniciar (os testes) a
// remontagem e o aviso ficam de fora, porque descoberta e avisos nao existem.
static void idiomaResolver(int notificar) {
  int fonte, novo, mudou;
  if (valor[AJ_IDIOMA] != 0) return;          // escolha manual: o automatico nao mexe
  novo = idiomaauto_resolver(contaTmdbLing, contaLegLing, sistemaLoc, &fonte);
  mudou = novo != idiomaEfetivo;
  // Sem conta nem locale ainda (a TV responde depois): cair no ingles agora
  // trocaria o idioma gravado por um que ja vai ser corrigido em instantes.
  if (fonte == IDA_PADRAO && sistemaPendente) return;
  if (!mudou && fonte == idiomaUltimaFonte) return;   // nada novo: sem linha repetida
  idiomaUltimaFonte = fonte;
  idiomaFonteGravada = fonte;
  printf("[idioma] automatico: %s (fonte: %s)\n", idiomaauto_codigo(novo),
         idiomaauto_fonte_nome(fonte));
  fflush(stdout);
  if (!mudou) { gravar(); return; }           // so a fonte mudou: fica gravada
  idiomaEfetivo = novo;
  gravar();
  // Remontar as fileiras e avisar e do main.c (o gancho): estes dois modulos
  // nao existem nos testes que incluem ajustes.c, e nem no arranque.
  if (idiomaPosArranque && idiomaGancho)
    idiomaGancho(idiomaauto_codigo(novo), fonte, notificar);
}

// A pessoa mexeu na linha de idioma (valor[AJ_IDIOMA] ja e o novo indice).
// Voltar a "Automático" resolve de novo agora; qualquer outro valor e escolha
// manual e o automatico nao toca mais no idioma.
static void idiomaEscolhido(void) {
  if (valor[AJ_IDIOMA] != 0) return;
  idiomaUltimaFonte = -1;
  // "O que estava na tela" era o idioma manual de que a pessoa acabou de sair;
  // o resolvido pode coincidir com o guardado de antes e ainda assim precisa
  // ser calculado de novo.
  idiomaEfetivo = -1;
  idiomaResolver(0);
  if (idiomaEfetivo < 0) idiomaEfetivo = IDIOMA_EN;   // a TV ainda nao respondeu (webOS)
}

// O LOCALE DA TV.
//   Tizen  navigator.language (segue a lingua da TV), lido na hora.
//   Mac    NUVIO_LOCALE, LC_ALL / LC_MESSAGES / LANG; so para a previa.
//   webOS  luna://com.webos.settingsservice/getSystemSettings localeInfo
//          (locales.UI, "pt-BR"). Vai por luna-send como extras.c faz para o
//          navegador, e num fio: o processo leva algumas centenas de ms na TV
//          e o arranque nao espera por ele. O laco principal recolhe o
//          resultado em ajustes_idioma_auto_tick.
// NUNCA chamado por ajustes_dir: os testes que incluem ajustes.c nao dependem
// do locale de quem os roda.
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
static void sistemaConsultar(void) {
  EM_ASM({
    try {
      var b = new TextEncoder().encode(navigator.language || '');
      var n = Math.min(b.length, $1 - 1);
      HEAPU8.set(b.subarray(0, n), $0);
      HEAPU8[$0 + n] = 0;
    } catch (e) { HEAPU8[$0] = 0; }
  }, sistemaLoc, (int)sizeof sistemaLoc);
}
static void sistemaRecolher(void) {}
#elif defined(NV_WEBOS) || defined(NV_TPK)
// WEBOS AND NATIVE TIZEN: the TV builds. The webOS compiler defines __linux__
// like any other Linux target and the toolchain has no webOS macro of its
// own, so the target identity is spelled by the build: -DNV_WEBOS in
// tools/arm.sh, the same way every other target carries its macro (NV_TPK
// from tools/tpk.sh, NV_ANDROID from android/app/src/main/cpp/CMakeLists.txt).
// The native Tizen tpk has always landed in this same branch (it used to be
// the #else fallthrough): luna-send does not exist on Tizen, the popen() comes
// back empty, and the automatic language stays on the saved/default choice -
// upstream behaviour, kept on purpose, because reading env vars on a TV could
// pick up a LANG and switch the language out of nowhere.
//
// The lookup itself: luna://com.webos.settingsservice/getSystemSettings
// (locales.UI, "pt-BR"), read on a thread - the process takes a few hundred
// ms on the TV and startup must not wait for it. The main loop collects the
// result in ajustes_idioma_auto_tick.
#include <pthread.h>
static char sistemaBruto[32];
static volatile int sistemaPronto;             // 1 = o fio deixou o resultado
static int sistemaIniciado;
static void *sistemaFio(void *u) {
  char buf[1024];
  size_t n = 0;
  FILE *p = popen("luna-send -n 1 -f luna://com.webos.settingsservice/getSystemSettings "
                  "'{\"keys\":[\"localeInfo\"]}' 2>/dev/null", "r");
  (void)u;
  if (p) { n = fread(buf, 1, sizeof buf - 1, p); pclose(p); }
  buf[n] = 0;
  sistemaBruto[0] = 0;
  js_texto(buf, buf + n, "UI", sistemaBruto, sizeof sistemaBruto);
  sistemaPronto = 1;
  return NULL;
}
static void sistemaConsultar(void) {
  pthread_t t;
  if (sistemaIniciado) return;
  sistemaIniciado = 1;
  sistemaPendente = 1;
  if (pthread_create(&t, NULL, sistemaFio, NULL) == 0) pthread_detach(t);
  else sistemaPronto = 1;
}
static void sistemaRecolher(void) {
  if (!sistemaPronto) return;
  sistemaPronto = 0;
  snprintf(sistemaLoc, sizeof sistemaLoc, "%s", sistemaBruto);
  sistemaPendente = 0;
  printf("[idioma] locale da TV: \"%s\"\n", sistemaLoc);
  fflush(stdout);
  idiomaResolver(1);
}
#else
// MAC, DESKTOP LINUX AND ANDROID, all without luna-send: read the environment.
//
// Linux is here because it is the test bench (galaxy), not a TV target: the
// TV builds carry their target macros (NV_WEBOS, NV_TPK) and this build has
// none, so it reaches this branch instead of the webOS lookup above, which
// popen()s luna-send - a binary that does not exist off webOS. Without that,
// every automatic-language test failed on the bench for a platform reason,
// not a code one.
//
// Android reads the same variables (the upstream addition); the body is
// identical, so the two share one branch. NUVIO_LOCALE=ro-RO simulates a TV in
// another language on the preview and in the tests.
static void sistemaConsultar(void) {
  // NUVIO_LOCALE=ro-RO simula a TV em outra lingua na previa (e nos testes).
  const char *v = getenv("NUVIO_LOCALE");
  if (!v || !*v) v = getenv("LC_ALL");
  if (!v || !*v) v = getenv("LC_MESSAGES");
  if (!v || !*v) v = getenv("LANG");
  snprintf(sistemaLoc, sizeof sistemaLoc, "%s", v ? v : "");
}
static void sistemaRecolher(void) {}
#endif

void ajustes_idioma_auto_iniciar(void (*aoMudar)(const char *codigo, int fonte, int notificar)) {
  idiomaGancho = aoMudar;
  if (valor[AJ_IDIOMA] == 0) {
    sistemaConsultar();
    if (sistemaLoc[0]) {
      printf("[idioma] locale da TV: \"%s\"\n", sistemaLoc);
      fflush(stdout);
    }
    if (idiomaFonteGravada == IDA_TMDB || idiomaFonteGravada == IDA_LEGENDA) {
      // Veio da conta na ultima vez: fica assim ate o blob chegar.
      idiomaUltimaFonte = idiomaFonteGravada;
      printf("[idioma] automatico: %s (fonte: %s)\n", idiomaauto_codigo(idiomaEfetivo),
             idiomaauto_fonte_nome(idiomaFonteGravada));
      fflush(stdout);
    } else idiomaResolver(0);
  }
  idiomaPosArranque = 1;
}
void ajustes_idioma_auto_tick(void) { sistemaRecolher(); }

// tmdb_language / subtitle_preferred_language CRUS do blob (a conta manda
// "pt-BR", "ro"...). O laco das opcoes guarda so o INDICE de V_TMDB_LING, que
// perde a regiao e o que a lista nao tem; aqui interessa o codigo inteiro.
// O texto cru de `chave` no blob, desembrulhado de {"type":...,"value":X} e
// sem aspas; "" para null. 0 se a chave nao existe (dst intocado).
static int textoCruDoBlob(const char *json, const char *fim, const char *chave,
                          char *dst, size_t tam) {
  char bruto[80], texto[80];
  size_t n;
  if (!js_bruto(json, fim, chave, bruto, sizeof bruto)) return 0;
  if (bruto[0] == '{' &&
      !js_bruto(bruto, bruto + strlen(bruto), "value", texto, sizeof texto))
    return 0;
  if (bruto[0] != '{') snprintf(texto, sizeof texto, "%s", bruto);
  n = strlen(texto);
  if (n >= 2 && texto[0] == '"') { memmove(texto, texto + 1, n - 2); texto[n - 2] = 0; }
  else if (!strcmp(texto, "null")) texto[0] = 0;
  snprintf(dst, tam, "%s", texto);
  return 1;
}

static void idiomaContaDoBlob(const char *json, const char *fim) {
  textoCruDoBlob(json, fim, "tmdb_language", contaTmdbLing, sizeof contaTmdbLing);
  textoCruDoBlob(json, fim, "subtitle_preferred_language", contaLegLing, sizeof contaLegLing);
}

// #187: o registro dizia so "tmdb language=ko-KR" no Guia, e nada dizia DE
// ONDE. Com os ajustes protegidos (ajustes-locais.txt) a conta nao reaplica e
// a escolha desta TV vale sozinha — esta linha poe as duas lado a lado a cada
// blob que chega, aplicado ou nao. So leitura e printf.
void ajustes_tmdb_idioma_relatar(const char *blob) {
  char conta[24] = "?";
  int v = valor[AJ_TMDB_IDIOMA];
  if (!blob) return;
  textoCruDoBlob(blob, blob + strlen(blob), "tmdb_language", conta, sizeof conta);
  printf("[tmdb] idioma dos metadados: %s (ajuste desta TV: %s); conta: tmdb_language=\"%s\"\n",
         ajustes_tmdb_idioma(),
         v <= 0 || v >= (int)(sizeof W_TMDB_LING / sizeof *W_TMDB_LING) - 1
           ? "da interface" : W_TMDB_LING[v],
         conta);
  fflush(stdout);
}

// Idiomas de audio e legenda do blob. NAO passam pelo laco das opcoes abaixo
// porque o valor deles nao e um indice de enum, e um codigo ISO ("en", "pt") —
// e porque as sentinelas do web ("DEVICE", "none", "off") precisam virar
// "sem filtro" em vez de virar um idioma inventado. Ver linguas.h.
//
// MEDIDO no app web (profileSettingsSyncService.js:1066): as quatro chaves
// vivem sob `player_settings`, ja em snake_case, como o resto do blob.
static void idiomasDoBlob(const char *json, const char *fim) {
  static const struct { const char *chave; void (*aplica)(const char *); } M[] = {
    { "subtitle_preferred_language",         ling_conta_legenda  },
    { "subtitle_secondary_language",         ling_conta_legenda2 },
    { "preferred_audio_language",            ling_conta_audio    },
    { "secondary_preferred_audio_language",  ling_conta_audio2   },
  };
  size_t k;
  // #378 (revisao): o blob e o retrato INTEIRO da conta. Chave ausente = a
  // conta nao tem idioma; sem limpar, o do perfil anterior ficava valendo.
  // So a parte da conta: a escolha desta TV (ling_local_*) nao e tocada.
  for (k = 0; k < sizeof M / sizeof *M; k++) M[k].aplica("");
  for (k = 0; k < sizeof M / sizeof *M; k++) {
    char bruto[80], texto[80];
    size_t n;
    if (!js_bruto(json, fim, M[k].chave, bruto, sizeof bruto)) continue;
    if (bruto[0] == '{' &&
        !js_bruto(bruto, bruto + strlen(bruto), "value", texto, sizeof texto))
      continue;
    if (bruto[0] != '{') snprintf(texto, sizeof texto, "%s", bruto);
    n = strlen(texto);
    if (n >= 2 && texto[0] == '"') { memmove(texto, texto + 1, n - 2); texto[n - 2] = 0; }
    else if (!strcmp(texto, "null")) texto[0] = 0;
    M[k].aplica(texto);
  }
  // A CONTA e o que VALE separados (#378): antes so saia o em vigor, que com
  // escolha local nesta TV nao dizia nada sobre a conta.
  printf("[ajustes] idiomas da conta: legenda=\"%s\" legenda2=\"%s\" audio=\"%s\" audio2=\"%s\"; "
         "em vigor: legenda=\"%s\" audio=\"%s\" audio2=\"%s\"\n",
         ling_conta_legenda_valor(), ling_conta_legenda2_valor(), ling_conta_audio_valor(),
         ling_conta_audio2_valor(), ling_legenda(), ling_audio(), ling_audio2());
  fflush(stdout);
}

// #378: so os idiomas da conta, para o blob que chega com os ajustes locais
// protegidos (sync.c nao o aplica). Ver a nota em sync.c.
void ajustes_idiomas_da_conta(const char *json) {
  if (json && *json) { idiomasDoBlob(json, json + strlen(json)); return; }
  // NULL: troca de perfil/conta (sync_reaplicar_ajustes) — esquece os da conta.
  ling_conta_legenda(""); ling_conta_legenda2(""); ling_conta_audio(""); ling_conta_audio2("");
}

// O NOME NA CONTA. Quase sempre o mesmo do arquivo; o trailer do cartaz em foco
// mudou de nome aqui (o indice ganhou tres modos) e na conta continua o booleano
// do web, que o celular e o navegador leem.
static const char *chaveConta(int i) {
  return i == AJ_FOCO_TRAILER ? "focusedPosterBackdropTrailerEnabled" : CHAVE[i];
}

static int ajustesExtrasAplicar(const char *json, const char *web);

static char *ajustesWebBlob(const char *json);
int ajustes_aplicar_blob(const char *json) {
  const char *fim;
  int i, mudou = 0, reconhecidas = 0;
  if (!json || !*json || edPerfil) return 0;
  const char *original = json;
  char *web = ajustesWebBlob(json);
  if (!web) return 0;
  json = web;
  // Os pacotes de selos da conta (features.stream_badge_settings) vivem em
  // selospacote.c, que guarda por perfil; nao sao uma opcao desta tabela.
  selospacote_conta_do_blob(json);
  // Add-ons/plugins permitidos e o padrao da regex do auto-play (#202), com as
  // chaves do oficial: texto e listas, que valor[] nao guarda.
  fonteregra_do_blob(json);
  fim = json + strlen(json);
  idiomasDoBlob(json, fim);
  idiomaContaDoBlob(json, fim);
  idiomaResolver(1);

  for (i = 0; i < AJ_N; i++) {
    char snake[80], embrulho[400], bruto[160];
    int novo;
    // Linha de leitura/acao nao tem valor; chave com "-" e marcador local
    // (heroCatalogKeys, versao, espaco) e nao vem do blob.
    if (OPCOES[i].tipo == OP_LEITURA || OPCOES[i].tipo == OP_ACAO) continue;
    if (!CHAVE[i] || CHAVE[i][0] == '-') continue;
    if (somenteDesteAparelho(i)) continue;
    // MEDIDO na TV, com uma conta de verdade: o blob NAO e um mapa plano de
    // camelCase. Ele e
    //   {"version":1,"features":{"layout_settings":{
    //      "hero_section_enabled":{"type":"boolean","value":true}, ...}}}
    // — chave em snake_case, aninhada por "feature", e o valor EMBRULHADO num
    // objeto com tipo. Procurando por `heroSectionEnabled` o app achava zero
    // chaves em 12 KB de ajustes e nao aplicava nada, sem erro nenhum.
    //
    // A busca por nome ignora o aninhamento de proposito: js_bruto varre o
    // texto inteiro, e os nomes destas chaves sao unicos no documento.
    camelParaSnake(chaveConta(i), snake, sizeof snake);
    if (!js_bruto(json, fim, snake, embrulho, sizeof embrulho) &&
        !js_bruto(json, fim, chaveConta(i), embrulho, sizeof embrulho)) continue;
    if (embrulho[0] == '{') {
      // Desembrulha {"type":...,"value":X}. O `type` vem antes do `value` no
      // codificador do web, entao a primeira chave "value" e a certa.
      if (!js_bruto(embrulho, embrulho + strlen(embrulho), "value",
                    bruto, sizeof bruto)) continue;
    } else {
      snprintf(bruto, sizeof bruto, "%s", embrulho);
    }

    if (!strcmp(bruto, "true") || !strcmp(bruto, "false")) {
      // O primeiro rotulo de V_LIGA e "Ligado" e o de V_RAIL e "Recolhida" —
      // nos dois, o indice 0 e o `true` do web. Coincidencia util, mas
      // coincidencia: se um vetor novo comecar pelo estado desligado, ele
      // precisa de literais proprios em literaisDe().
      novo = !strcmp(bruto, "true") ? 0 : 1;
      // Trailer do cartaz em foco: true na conta = "algum modo". O modo que
      // esta TV ja tinha fica (No card nao vira Tela cheia a cada costura);
      // desligado aqui e ligado la vira Tela cheia, o lugar de antes.
      if (i == AJ_FOCO_TRAILER)
        novo = novo ? AJ_TRAILER_CARTAZ_DESLIGADO
                    : (valor[i] != AJ_TRAILER_CARTAZ_DESLIGADO ? valor[i] : AJ_TRAILER_CARTAZ_CHEIA);
    } else if (bruto[0] == '"') {
      const char *const *lit = literaisDe(i);
      char texto[128];
      size_t n = strlen(bruto);
      if (n < 2) continue;
      if (n - 2 >= sizeof texto) continue;
      memcpy(texto, bruto + 1, n - 2);
      texto[n - 2] = 0;
      novo = -1;
      // Comparacao SEM CAIXA. MEDIDO na TV: o servidor guarda estes enums em
      // MAIUSCULA ("IN_SEARCH", "CARD", "DEFAULT") enquanto o codigo JS do app
      // web os escreve em minuscula. Ler so o codigo do web levava a rejeitar
      // o valor de verdade — e a rejeicao era CORRETA (melhor manter que
      // inventar), mas o efeito era o ajuste nunca chegar.
      if (lit && i == AJ_TMDB_IDIOMA) novo = indiceTmdbLing(texto);
      else if (lit) { int k; for (k = 0; lit[k]; k++) if (!igualSemCaixa(lit[k], texto)) { novo = k; break; } }
      if (novo < 0) {
        // Valor que este app nao conhece (versao nova do web, opcao nova).
        // Manter o que esta e a resposta certa: escolher um padrao aqui
        // inventaria uma preferencia que a pessoa nunca marcou.
        printf("[ajustes] %s=\"%s\" nao reconhecido; mantido\n", CHAVE[i], texto);
        continue;
      }
    } else if ((bruto[0] >= '0' && bruto[0] <= '9') || bruto[0] == '-' || bruto[0] == '.') {
      novo = (int)(atof(bruto) + 0.5);
    } else {
      continue;   // null, objeto, array: nao ha o que aplicar
    }

    reconhecidas++;
    // TEMA DINAMICO E DESTA TV, e a conta nao o desfaz. O blob so conhece os
    // doze temas do web (W_TEMA), entao o que vier dele e sempre um desses — e
    // aplica-lo sobre "Dinâmica" trocaria, a cada sincronizacao, a escolha que
    // a pessoa fez aqui pela que ela fez no celular. Com um tema FIXO aqui, a
    // conta continua mandando como sempre mandou.
    if (i == AJ_TEMA && temaLocal()) {
      printf("[ajustes] selected_theme da conta mantido na conta: tema desta TV e local\n");
      continue;
    }
    novo = limita(i, novo);
    if (novo != valor[i]) { valor[i] = novo; mudou++; }
  }

  if (mudou) gravar();   // o que veio da conta tem de sobreviver ao arranque
  // Registra SEMPRE, inclusive zero. "Nenhuma linha no log" tem duas leituras
  // opostas — o blob nao foi aplicado, ou foi aplicado e ja estava tudo igual —
  // e sem o numero nao da para saber qual. Foi exatamente a duvida que sobrou
  // na primeira verificacao na TV.
  printf("[ajustes] blob da conta: %d chave(s) reconhecida(s), %d mudou(aram)\n",
         reconhecidas, mudou);
  mudou += ajustesExtrasAplicar(original, web);
  free(web);
  return mudou;
}

// ---------------------------------------------------------------- subir (#85)
//
// O CAMINHO DE VOLTA do blob: o que a pessoa mudou NESTA TV entra no objeto
// `settings_json` da conta e sync.c o empurra. Antes disto a TV so LIA o blob,
// e a unica defesa contra o proximo arranque desfazer a mudanca local era
// parar de aplicar a conta (ajustes-locais.txt) — isto e, divergir em silencio.
//
// A COSTURA E TEXTUAL, e nao um objeto remontado campo a campo. Duas razoes, as
// duas medidas neste projeto:
//   - o blob real tem MUITO mais chaves do que este app conhece (foi o que
//     estourou o vetor de 4096 bytes da primeira versao do leitor). Remontar o
//     objeto aqui mandaria de volta um blob com so as ~40 chaves daqui, e o
//     servidor guarda o que vier: a TV APAGARIA as preferencias que so o app
//     web tem. E o mesmo defeito da "lista vazia apaga tudo" da secao 1.6.
//   - a chave e aninhada por feature ("layout_settings", "player_settings",
//     "theme_settings"...) e este app nao sabe em qual feature cada chave vive.
//     Reescrevendo no lugar, nao precisa saber.
//
// Por isso a regra e estrita: SO CHAVE QUE JA EXISTE NO BLOB e reescrita, e
// somente o valor dela. Chave que a conta nao tem nao e inventada — inventa-la
// exigiria adivinhar a feature e o `type`, e um blob com forma errada e pior
// que uma chave a menos.
static int somenteDesteAparelho(int op) {
  if (op == AJ_DET_PROG_TRILHA) return 1;
  if (op == AJ_PAGINA_ESTILO) return 1;
  if (op == AJ_LEG_QUEIMAR) return 1;
  if (ajLegendaPrincipal(op) || ajLegendaSecundaria(op)) return 1;
  if (op >= AJ_FALHA_PROVEDORES && op < AJ_N) return 1;
  if (op == AJ_ICONE_APP || op == AJ_LOGO_APP || op == AJ_ABERTURA) return 1;
  switch (op) {
    // LAYOUT/APARELHO: nao sobem nem que o blob tenha a chave.
    // A regra que separa: se o valor descreve ESTA TV (RAM, painel, rede,
    // consentimento de registro) ou uma escolha que so este port tem, ele fica.
    // A TV da sala e a do quarto nao tem a mesma memoria nem a mesma tela, e a
    // conta e uma so.
    case AJ_AMPLIAR_UI:    /* output workload belongs to this device */
    case AJ_AMPLIACAO_ALGO: /* upscaling algorithm: depends on GPU capabilities */
    case AJ_AMPLIACAO_NITIDEZ:
    case AJ_RESOLUCAO:      /* pedir superficie 4K: depende do painel */
    case AJ_TEX_MB:         /* teto de memoria de imagem: depende da RAM */
    case AJ_QUALIDADE_IMG:  /* resolucao da arte decodificada: idem */
    case AJ_ENVIO_AUTO:     /* consentimento de envio de registro deste aparelho */
    case AJ_VAITOCAR:       /* consentimento do registro de compatibilidade deste aparelho */
    case AJ_LOG_REDE:       /* pagina de registro na rede desta casa */
    case AJ_DIAGNOSTICS_QR: /* cartao de download do registro, so desta TV */
    case AJ_ANIM:           /* animacoes reduzidas: acessibilidade nesta TV */
    case AJ_IDIOMA:         /* idioma da interface deste aparelho */
    case AJ_FIL_LIMITE:     /* fileiras da home: por aparelho (fileirasui-p<N>.txt) */
    case AJ_FIL_ORDEM:
    case AJ_CW_FONTE:
    case AJ_CW_PROXIMO:
    case AJ_BORDA_FOCO:
    case AJ_FONTE_UI:
    case AJ_FONTE_MANUAL:
    case AJ_FONTE_AUTO:
    case AJ_FONTE_PRIORIDADE: case AJ_FONTE_HDR:   /* o que esta TV mostra e o que a rede dela aguenta */
    case AJ_FONTE_REPOR:
    case AJ_FONTE_TOCAR_CONFERINDO:
    case AJ_FONTE_AQUECER:
    case AJ_FONTE_CONFERIR_VARIAS:
    case AJ_FONTE_PREPARAR:
    case AJ_FONTE_PRECARREGAR:
    case AJ_FONTE_GRUPO: case AJ_FONTE_GRUPO_SESSOES:
    case AJ_LINK_REUSAR: case AJ_LINK_PRAZO:
    case AJ_FONTE_TEXTO: case AJ_FONTE_ORDEM_ADDON:
    case AJ_SALVOS_DEST:
    case AJ_EPG_PAIS:       /* pais da grade: por aparelho, o web nao tem */
    // Arte do destaque: o web nao tem as chaves (heroFundoLocal,
    // heroDifferentFromCard); ficam neste aparelho mesmo que um blob futuro
    // traga algo com o mesmo nome.
    case AJ_HERO_FUNDO:
    case AJ_HERO_SINOPSE_TAM:
    case AJ_HERO_TAMANHO: case AJ_HERO_PASTA_DETALHES:
    case AJ_LOGIN_CODIGO:
    case AJ_HERO_ARTE_DIF:
    case AJ_HERO_GENERO:
    case AJ_HERO_SINOPSE: case AJ_HERO_NOTAS: case AJ_HERO_ANO: case AJ_HERO_DURACAO: /* o web nao tem */
    // Fonte do trailer: o que toca depende da TV (YouTube so na Samsung; o
    // IMDb da Samsung depende do servico de recomendacoes), entao a escolha e
    // deste aparelho.
    case AJ_TRAILER_FONTE:
    case AJ_HERO_TRAILER_SOM: case AJ_HERO_TRAILER_ESPERA: /* o web nao tem */
    case AJ_COR_LOGO:       /* so existe com os temas dinamicos, que sao locais */
    case AJ_RAIL_BLUR:      /* blur cost belongs to this GPU */
    case AJ_VIDRO:          /* visual desta TV: a GPU de cada uma aguenta diferente */
    case AJ_VIDRO_CONTORNO:
    case AJ_CW_CONCLUIDO:   /* o web nao tem esta escolha */
    case AJ_CW_MINIMO:      /* idem */
    case AJ_AJUSTES_DO_PRINCIPAL:
    case AJ_ADDONS_PRINCIPAL: /* escolha desta TV; a conta tem uses_primary_addons */
    case AJ_HERO_TRANSICAO: /* o web nao tem esta escolha */
    case AJ_HERO_LISTA:     /* #797: idem — e RAM de textura desta TV */
    case AJ_TMDB_POSTER:
    case AJ_ADDON_POSTER: case AJ_ADDON_FUNDO: case AJ_ADDON_LOGO:
    case AJ_DET_TRAILER_SOM: /* o web nao tem */
    case AJ_COL_ARTE_CONTA: /* arte do addon: o web nao tem estas escolhas */
    case AJ_SELOS_CORES:    /* no web a cor vem do pacote de selos importado */
    case AJ_SELOS_PACOTE: case AJ_SELOS_PACOTE_ADD: case AJ_SELOS_PACOTE_REM: /* a escolha e por perfil, em selospacote.c */
    case AJ_URL_LISTA: case AJ_URL_M3U_ADD: case AJ_URL_XMLTV_ADD: case AJ_URL_REM: /* por perfil, em ltv-urls-p<N>.txt */
    case AJ_LIVETV_RES: case AJ_LIVETV_FORMATO: case AJ_LIVETV_ESPERA:
    case AJ_LIVETV_DIAG: case AJ_LIVETV_MODO: case AJ_LIVETV_PROXY: /* rede e provedor desta casa: o web nao tem */
    case AJ_LIVETV_SUGERIR: case AJ_LIVETV_AGRUPAR: case AJ_TIMESHIFT_LOCAL: case AJ_LIVETV_TURBO:
    case AJ_GUIA_PREVIA_DESTACAR: case AJ_GUIA_PREVIA_SOM: case AJ_GUIA_DIAS:
    case AJ_GUIA_NOMES_LIMPOS: case AJ_GUIA_TRANSPARENTE: case AJ_TELA_INICIAL: case AJ_PERFIL_LIVETV:
    case AJ_ESPORTES_SEM_SPOILER: case AJ_ESPORTES_AUTOSINTONIA:
    case AJ_AUDIO_PASSTHROUGH: case AJ_BITSTREAM_TRUEHD: case AJ_BITSTREAM_DTSHD: case AJ_BITSTREAM_EAC3:
    case AJ_COR_PLAYER_VERMELHA: case AJ_COR_PLAYER_VERDE: case AJ_COR_PLAYER_AMARELA: case AJ_COR_PLAYER_AZUL:
    case AJ_COR_GUIA_VERMELHA: case AJ_COR_GUIA_VERDE: case AJ_COR_GUIA_AMARELA: case AJ_COR_GUIA_AZUL:
    case AJ_DVR_SMB_ATIVO:
    case AJ_DVR_SMB_HOST: case AJ_DVR_SMB_SHARE: case AJ_DVR_SMB_USER:
    case AJ_DVR_SMB_PASS: case AJ_DVR_SMB_TESTAR:
    case AJ_GUIA_PREVIA_GRANDE: /* tamanho do preview do guia: so este port tem */
    case AJ_HOME_LAYOUT:    /* a Dinamica nao tem par na conta (selected_layout) */
    case AJ_HOME_RTL:       /* direcao das fileiras nesta TV */
    case AJ_PERFIL_PESQ:    /* estado em recomenda.c, por conta: nunca no blob */
    case AJ_PERFIL_EDITAR:
    case AJ_PERFIL_INFANTIL: /* marca por perfil em perfilinfantil.c; a conta nao tem a coluna */
    case AJ_AMIGOS_PERFIS:
    case AJ_P2P_LIGADO:     /* o servidor P2P e um aparelho da rede desta casa */
    case AJ_CASA_USAR: case AJ_CASA_AJUDAR: /* quem ajuda quem e desta rede e deste aparelho */
    case AJ_SENSE_SEGURAR_ILHA: /* atalho ao segurar CH+ desta TV */
    case AJ_SENSE_BYOK_PROVEDOR:
    case AJ_SENSE_BYOK_CHAVE:
    case AJ_SENSE_BYOK_APAGAR:
    case AJ_GRAV_LUGAR: case AJ_CACHE_AUTO: case AJ_COPIA_AJUSTES:
    case AJ_P2P_LIMITE:     /* #334: o disco e desta TV */
    case AJ_P2P_DESTINO:    /* #205: pendrive USB desta TV */
    case AJ_JF_LIGADO:
    case AJ_AVANCADAS:      /* so a vista desta TV */
    case AJ_POSTER_PROV:    /* servico e rede desta casa: nao segue a conta */
    case AJ_DET_SO_CINEMETA: /* o web nao tem esta escolha */
    case AJ_ITENS_FILEIRA:  /* memoria desta TV: 1 GB aguenta menos */
    case AJ_GPU_EFEITOS:    /* a GPU e desta TV */
    case AJ_BUSCA_CINEMETA: /* o web nao tem esta escolha */
    case AJ_BUSCA_NUVIO: case AJ_BUSCA_ORIGEM: /* idem (#311) */
    case AJ_ESMAECER: case AJ_BRILHO_PLAYER: /* o painel OLED e desta TV */
    case AJ_PROPORCAO_PADRAO: /* o aspecto e a tela desta TV */
    case AJ_RETOMADA_MORNA: case AJ_MANTER_PRAZO:
    case AJ_MANTER_VIDEO:   /* a memoria e o decoder sao desta TV */
    case AJ_DESCANSO_ESTILO: case AJ_DESCANSO_FONTE: /* tela de descanso: desta TV */
    case AJ_ENQUETES:       /* o web nao tem a ilha; a conta guarda o opt-out por outro caminho (enquete.c) */
    case AJ_RELOGIO: case AJ_RELOGIO_POS: case AJ_SAIDA_PLAYER: /* o web nao tem a ilha */
    case AJ_RELOGIO_12H: case AJ_RELOGIO_PESO:   /* formato e peso da hora: desta TV */
    case AJ_PLR_CLASSIF:    /* o web nao tem esta escolha */
    case AJ_CONQ_LIGADO: case AJ_CONQ_AVISO: case AJ_CONQ_DICAS: /* conquistas: por perfil desta TV */
    case AJ_CW_RETIDO_TAMBEM: /* o web nao tem a ilha */
    case AJ_CW_RETOMAR_AUTO: /* preferencia desta TV; contrato proprio (#1307) */
    case AJ_PS_CONTINUAR: case AJ_PS_TAMANHO: /* Profile picker preferences belong to this TV. */
    case AJ_AUD_ORIGINAL: case AJ_AUDIO_NORMALIZAR:
    case AJ_DEBRID_LIGADO: case AJ_ADDONS_LIGADO: case AJ_LEG_ESTILO_LIGADO:
    case AJ_AUDIO_OFFSET:   /* audio presentation calibration belongs to this TV */
    case AJ_DTS_AC3:        /* o conversor de DTS e desta TV */
    case AJ_ANDROID_ESTEREO: /* PCM downmix is a device-wide player choice */
    case AJ_DV_MKV:         /* o demux e o decoder sao desta TV */
    case AJ_DV7:
    case AJ_DV7_MAPPING: case AJ_DV_AUDIO: case AJ_MP4_BD_TEST:
    case AJ_EXT_AUDIO: case AJ_EXT_AUDIO_CACHE: case AJ_EXT_AUDIO_PASSO: case AJ_EXT_AUDIO_GRANDE: case AJ_EXT_AUDIO_MODO: case AJ_EXT_AUDIO_SERIE: case AJ_EXT_AUDIO_SEGUIR: case AJ_EXT_AUDIO_AVISO: case AJ_EXT_AUDIO_AUTO: case AJ_EXT_AUDIO_COPIAS: case AJ_EXT_AUDIO_ORDEM:
    case AJ_HDR10P_STRIP:   /* renderer ou conversao local desta TV */
    case AJ_HIST_CONTA: case AJ_SOCIAL: /* por perfil desta TV (perfilLocal); o web nao tem */
    case AJ_TAM_MAX: case AJ_TAM_MIN: /* o web nao tem a faixa de tamanho */
    case AJ_ESPACO_FILEIRAS: case AJ_ESPACO_TITULOS: /* o web nao tem espacamento */
    case AJ_FONTE_PRAZO:    /* o web nao tem: a rede e os addons sao desta casa */
    case AJ_MEDIDOR:        /* o medidor e da GPU desta TV; o web nao tem */
    case AJ_COLECAO_EXIBICAO: /* por perfil neste aparelho, sem par na conta */
    case AJ_TRAILER_AUDIO:  /* o web nao tem */
    case AJ_TAMANHO_UI:     /* o tamanho e desta tela, e o web nao tem */
    case AJ_TAMANHO_AJUSTES:
    case AJ_ESCALA_TEXTO:   /* text/component scale is this screen's, the web has none */
    case AJ_DET_ESPACO:     /* title page spacing is this screen's too */
    case AJ_NT_ORDEM:       /* the web has no title rating line */
    case AJ_NT_EP:          /* nor episode cards with rating sources */
    case AJ_ARTE_TOM:       /* Art tone belongs to this device. */
    case AJ_FOCO_ESTILO:    /* local appearance */
    case AJ_FUNDO_ACENTO:   /* idem */
    case AJ_BIB_FUNDO:      /* fundo da Biblioteca: local */
    case AJ_BUSCA_CELULAR: case AJ_CARTAO_ACAB:  /* idem */
    case AJ_CARTAO_FORMA:
    case AJ_CALIBRAR: case AJ_LUZ_FUNDO: case AJ_TEXTO_BRILHO:   /* deste painel */
    case AJ_LAYOUT_AJUSTES: /* #339: o arranjo dos Ajustes e desta TV */
    case AJ_INTERFACE_MODO: /* TV/Mobile follows this device, never the account */
    case AJ_MENU_TOPO:      /* #461: o web nao tem; por perfil (perfilLocal) */
    case AJ_ABAS_ESTILO:    /* #205: idem */
    case AJ_LOGO_TRAILER:   /* so a protecao de OLED desta TV */
    case AJ_LEG_MOSTRAR:
    case AJ_TUNNELING:     /* Hardware playback capabilities belong to this device. */
    case AJ_BARRAS_PRETAS: /* Letterbox fill on this Android TV. */
    case AJ_ASS_MOTOR:     /* o motor de legenda e desta TV */
    case AJ_AFR:          /* Display modes belong to this panel. */
    case AJ_HDR_INTERFACE: /* HDR output belongs to this panel. */
    case AJ_HDR_UI:         /* o painel e desta TV */
    case AJ_LEG_SYNC_AUTO: /* escolha local desta TV */
    case AJ_TELA_ABERTURA: /* #205: o web nao tem; escolha desta TV */
    case AJ_ABERTURA_ADDON: /* idem */
    case AJ_ABERTURA_FUNDO: /* #508: idem */
    case AJ_ABERTURA_ESTILO: /* idem */
    case AJ_MENU_CARTAZ:    /* title menu presentation belongs to this TV */
    case AJ_FUNDO_DIN:     /* #205: o fundo da Dinamica e escolha desta TV */
    case AJ_FUNDO_DIN_COR: /* idem */
    case AJ_EP_TAMANHO:    /* idem */
    case AJ_AMIGOS_ESTILO: /* local friends row presentation */
    case AJ_PALCO_FUNDO:   /* Stage background belongs to this device */
    case AJ_TITULO_FIL:    /* local row title presentation */
    case AJ_MURAL_TITULOS: /* #521: idem */
    case AJ_MIC_BUSCA:     /* o microfone e o controle sao desta TV */
    case AJ_PECA:          /* a porta na rede local e desta TV */
    case AJ_TECLADO_ANDROID: /* o web nao tem; o teclado e deste aparelho */
    case AJ_LEG_SYNC_AUDIO: case AJ_LEG_SYNC_AUDIO_MOVEL: /* PCM e passthrough sao desta TV; o web nao tem */
    case AJ_LEG_QUEIMAR:    /* TorBox burn-in: o web nao tem */
    case AJ_LEG_FORCADA:    /* #287: o web nao tem esta escolha */
    case AJ_LEG_EVITAR_SDH: /* #743: idem */
    case AJ_LEG_TEMPORARIA: /* idem */
    case AJ_TRAD_FLUXO:     /* #1538: a cota e o ritmo sao desta TV */
    case AJ_OUTRO_CORTE:    /* quem assiste nesta TV decide */
    case AJ_LEG_ASS_PESO:   /* o peso do libass e desta TV */
    case AJ_ABRIR_TOCANDO:  /* como esta TV abre e escolha desta TV */
    case AJ_MARCAR_CENA:    /* marcar cena: tecla deste aparelho */
    case AJ_INTRO_ENVIO:   /* consentimento e rede sao desta TV */
    case AJ_LEG2_POS: case AJ_LEG2_TAMANHO: case AJ_LEG2_COR: case AJ_LEG2_FUNDO: case AJ_LEG2_BORDA: /* estilo da legenda e desta TV */
    case AJ_LEG_CONTORNO_COR: /* #475: idem */
    case AJ_CACHE_SEEK:     /* F07: o disco e o player sao desta TV */
    case AJ_MODO_NOITE:     /* 2.1: o caminho do audio e desta TV */
    case AJ_BUFFER:         /* #338: o buffer e do player desta TV */
    case AJ_BUFFER_NATIVE_CONNECTIONS: case AJ_BUFFER_CONVERSION_CONNECTIONS: /* idem: rede desta TV */
    case AJ_BUFFER_DADOS: case AJ_RAM_OVERLAY: case AJ_RAM_VERDE: case AJ_BUFFER_RAM_REDUZ: /* telemetria e controle sao desta TV */
    case AJ_PLAYER_EXTERNO: case AJ_PLAYER_ANIME: /* #501: o app externo e deste aparelho */
    case AJ_ESTAT_TAMANHO:  /* #338: o painel de estatisticas e desta TV */
    case AJ_ESTAT_LADO:     /* idem: o lado do painel */
    case AJ_FONTE_IDIOMA_AUDIO: /* como a prioridade da fonte: escolha desta TV */
    case AJ_TRAILER_ZOOM_TPK: /* #241: o firmware de cada Samsung reage de um jeito */
    case AJ_FUNDO:          /* o desfoque custa GPU desta TV; o web nao tem */
    case AJ_VIDRO_OPAC: case AJ_VIDRO_FOSCO: /* teste do vidro: visual desta TV */
    case AJ_SUAVIZAR_DEGRADES: /* panel banding and grain preference, only this TV */
    case AJ_DET_ELENCO_VISTO:
    case AJ_DET_TOPO:
    case AJ_VIDRO_QUALIDADE: /* o custo do desfoque e da GPU desta TV */
    case AJ_SELO_VISTO:     /* o web nao tem a escolha */
    case AJ_OCULTAR_FILMES_VISTOS: /* por perfil desta TV; fora do blob da conta */
    case AJ_BIB_HOME:       /* #507: idem */
    case AJ_REACAO_CREDITOS: /* o web nao tem a pergunta */
    case AJ_DORMIU:          /* deteccao de sono desta TV */
    case AJ_PAUSA_COMENTARIOS: /* o web nao tem os comentarios do Trakt no painel de pausa */
    case AJ_PAUSA_NOTAS: /* nem as notas */
    case AJ_PAUSA_ELENCO: /* nem o elenco */
    case AJ_PAUSA_AMBIENTE: /* nem a tela ambiente */
    case AJ_PULAR_ABERTURA: case AJ_PULAR_RESUMO: case AJ_PROXIMO_AUTO: case AJ_PULAR_CREDITOS: case AJ_PROXIMO_CONTAGEM: /* idem: local desta TV */
    case AJ_CAPITULOS: /* idem */
    case AJ_PLR_FORMATO: case AJ_PLR_FORMATO_POS: case AJ_PLR_CODEC: /* o web nao tem a fileira de formato */
    case AJ_SEEKR_LIGADO: case AJ_SEEKR_FITA: case AJ_SEEKR_AJUSTE: /* o web nao tem o Seekr */
    case AJ_MINIATURA_RES:
    case AJ_PREVIA_PROVEDOR:
    case AJ_MENU_EXPLORAR: case AJ_MENU_GUIA: case AJ_MENU_AGENDA: case AJ_MENU_PERFIL: case AJ_MENU_ESPORTES:
    // Linha do titulo: o web nao tem, e nenhuma conta pode desliga-las aqui.
    case AJ_NT_IMDB: case AJ_NT_TOMATES: case AJ_NT_AUDIENCIA: case AJ_NT_META:
    case AJ_NT_METAUSER: case AJ_NT_TRAKT: case AJ_NT_TMDB: case AJ_NT_LETTER:
    case AJ_NT_MAL: case AJ_NT_EBERT: case AJ_NT_SCORE:
      return 1;
    default:
      return 0;
  }
}

// O que descreve ESTA TV (hardware, rede, memoria, idioma da interface) ou ja
// tem armazenamento proprio por perfil: igual para todos os perfis. Decisao do
// dono (06/10/2026): vidro, fundo, tamanho da UI, relogio, destaque/trailer,
// linhas do titulo e legenda 2 saem daqui e passam a ser por perfil; 4K,
// memoria, rede e idioma da interface ficam. Segredos nunca estao em valor[].
static int soNaTv(int op) {
  switch (op) {
    case AJ_TV_HOME:
    case AJ_UPDATE_NOTIFICATIONS: case AJ_REMEMBER_PROFILE:
    case AJ_FONTE_OCULTAR_DV: case AJ_FONTE_OCULTAR_AUDIO: case AJ_FONTE_OCULTAR_VIDEO:
    case AJ_ICONE_APP: case AJ_LOGO_APP: case AJ_ABERTURA:
    case AJ_IDIOMA: case AJ_FONTE_UI: case AJ_ANIM:
    case AJ_RESOLUCAO: case AJ_TEX_MB: case AJ_QUALIDADE_IMG: case AJ_GPU_EFEITOS:
    case AJ_MEDIDOR: case AJ_ENVIO_AUTO: case AJ_VAITOCAR: case AJ_AVANCADAS: case AJ_ITENS_FILEIRA:
    case AJ_FIL_LIMITE: case AJ_FIL_ORDEM:
    case AJ_ESMAECER: case AJ_BRILHO_PLAYER: case AJ_PROPORCAO_PADRAO: case AJ_MANTER_VIDEO:
    case AJ_DESCANSO_ESTILO: case AJ_DESCANSO_FONTE:
    case AJ_CACHE_SEEK: case AJ_TRAILER_ZOOM_TPK: case AJ_LEG_SYNC_AUDIO: case AJ_LEG_SYNC_AUDIO_MOVEL: case AJ_LEG_QUEIMAR: case AJ_MODO_NOITE:
    case AJ_LIVETV_RES: case AJ_LIVETV_FORMATO: case AJ_LIVETV_ESPERA:
    case AJ_LIVETV_DIAG: case AJ_LIVETV_MODO: case AJ_LIVETV_PROXY: case AJ_TIMESHIFT_LOCAL: case AJ_LIVETV_TURBO:
    case AJ_AUDIO_PASSTHROUGH: case AJ_BITSTREAM_TRUEHD: case AJ_BITSTREAM_DTSHD: case AJ_BITSTREAM_EAC3:
    case AJ_DVR_SMB_ATIVO:
    case AJ_DVR_SMB_HOST: case AJ_DVR_SMB_SHARE: case AJ_DVR_SMB_USER:
    case AJ_DVR_SMB_PASS: case AJ_DVR_SMB_TESTAR:
    case AJ_P2P_LIGADO: case AJ_JF_LIGADO: case AJ_POSTER_PROV: case AJ_EPG_PAIS:
    case AJ_GRAV_LUGAR: case AJ_CACHE_AUTO: case AJ_COPIA_AJUSTES: case AJ_COPIA_TRAZER:
    case AJ_P2P_LIMITE: case AJ_P2P_DESTINO: case AJ_RELOGIO_12H: case AJ_RELOGIO_PESO:
    case AJ_AUDIO_OFFSET: case AJ_DTS_AC3: case AJ_ANDROID_ESTEREO: case AJ_DV_MKV: case AJ_DV7: case AJ_DV7_MAPPING: case AJ_DV_AUDIO: case AJ_MP4_BD_TEST: case AJ_HDR10P_STRIP:
    case AJ_EXT_AUDIO: case AJ_EXT_AUDIO_CACHE: case AJ_EXT_AUDIO_PASSO: case AJ_EXT_AUDIO_GRANDE: case AJ_EXT_AUDIO_MODO: case AJ_EXT_AUDIO_SERIE: case AJ_EXT_AUDIO_SEGUIR: case AJ_EXT_AUDIO_AVISO: case AJ_EXT_AUDIO_AUTO: case AJ_EXT_AUDIO_COPIAS: case AJ_EXT_AUDIO_ORDEM:
    case AJ_RETOMADA_MORNA: case AJ_MANTER_PRAZO: case AJ_BUFFER:
    case AJ_BUFFER_NATIVE_CONNECTIONS: case AJ_BUFFER_CONVERSION_CONNECTIONS:
    case AJ_BUFFER_DADOS: case AJ_RAM_OVERLAY: case AJ_RAM_VERDE: case AJ_BUFFER_RAM_REDUZ:
    case AJ_INTERFACE_MODO: case AJ_MIC_BUSCA: case AJ_TECLADO_ANDROID: case AJ_PECA:
    case AJ_TUNNELING: case AJ_BARRAS_PRETAS: case AJ_ASS_MOTOR: case AJ_HDR_INTERFACE: case AJ_HDR_UI: case AJ_LEG_SYNC_AUTO: case AJ_AFR:
    case AJ_PLAYER_EXTERNO: case AJ_PLAYER_ANIME: case AJ_VIDRO_QUALIDADE:
    case AJ_DET_SO_CINEMETA: case AJ_BUSCA_CINEMETA:
    case AJ_FONTE_MANUAL: case AJ_FONTE_AUTO: case AJ_FONTE_REPOR: case AJ_FONTE_TEXTO: case AJ_FONTE_PRAZO: case AJ_OUTRO_CORTE:
    case AJ_ADDONS_PRINCIPAL:
    case AJ_SELOS_PACOTE: case AJ_SELOS_PACOTE_ADD: case AJ_SELOS_PACOTE_REM:
    case AJ_PERFIL_PESQ: case AJ_PERFIL_EDITAR: case AJ_PERFIL_INFANTIL:
    case AJ_LOG_REDE: case AJ_DIAGNOSTICS_QR:
    case AJ_FAROL_AVISOS:
    case AJ_SENSE_SEGURAR_ILHA:
    case AJ_SENSE_BYOK_PROVEDOR:
    case AJ_SENSE_BYOK_CHAVE:
    case AJ_SENSE_BYOK_APAGAR:
    // A calibracao e do painel, nao da pessoa: vale para todos os perfis desta TV.
    case AJ_LUZ_FUNDO: case AJ_TEXTO_BRILHO:
      return 1;
    default:
      return 0;
  }
}

// AJUSTES POR PERFIL NESTA TV. ajustes.txt e um so por aparelho; a conta guarda
// um blob por perfil, mas um perfil que nunca salvou ajustes na conta nao tem
// blob — e ai a troca de perfil nao trazia nada, ficava o que o perfil anterior
// deixou, e o que a pessoa mudava na TV para esse perfil era sobrescrito pelo
// blob do outro na troca seguinte e nunca mais voltava.
//
// A copia por perfil guarda SO o que e do perfil: o que a conta tambem guarda
// (o mesmo conjunto que ajustes_mesclar_blob considera). O que descreve esta
// TV (somenteDesteAparelho, idioma, fonte da interface) nao muda com o perfil.
static int perfilLocal(int op) { return dePerfil(op) && somenteDesteAparelho(op); }
// 2.1: TRES ESCOPOS (plano ajustes-por-perfil). somenteDesteAparelho continua
// decidindo so o que NUNCA entra no blob da conta; quem decide o que muda com o
// perfil e escopoDe. Perfil-local = gosto da pessoa: fica em ajustes-p<N>.txt
// desta TV e nunca sobe para a conta.
typedef enum { ESC_NENHUM = 0, ESC_TV, ESC_PERFIL_CONTA, ESC_PERFIL_LOCAL } EscopoAj;
static EscopoAj escopoDe(int op) {
  if (op < 0 || op >= AJ_N) return ESC_NENHUM;
  if (OPCOES[op].tipo == OP_LEITURA || OPCOES[op].tipo == OP_ACAO) return ESC_NENHUM;
  if (!CHAVE[op] || CHAVE[op][0] == '-') return ESC_NENHUM;
  if (soNaTv(op)) return ESC_TV;
  return somenteDesteAparelho(op) ? ESC_PERFIL_LOCAL : ESC_PERFIL_CONTA;
}
int ajustes_escopo(int op) { return (int)escopoDe(op); }
static int dePerfil(int i) {
  EscopoAj e = escopoDe(i);
  return e == ESC_PERFIL_CONTA || e == ESC_PERFIL_LOCAL;
}

void ajustes_perfil_padrao(void) {
  int i;
  if (!perfilAntesPadraoOk) {
    memcpy(perfilAntesPadrao, valor, sizeof perfilAntesPadrao);
    perfilAntesPadraoFonte = bibliotecaFonteEscolhida;
    perfilAntesPadraoOk = 1;
  }
  for (i = 0; i < AJ_N; i++) if (dePerfil(i)) valor[i] = valorPadrao[i];
  publicarPreferenciasPerfil();
  if (perfis_ativo() == herdPerfil)
    for (i = 0; i < AJ_N; i++) if (herdado[i]) herdadoBase[i] = valorPadrao[i];
  bibliotecaFonteEscolhida = 0;
  aplicarIdioma(AJ_LEG_LINGUA); aplicarIdioma(AJ_LEG_LINGUA2);
  aplicarIdioma(AJ_AUD_LINGUA); aplicarIdioma(AJ_AUD_LINGUA2);
  ajSombraSync();
}

static void nomePerfil(char *dst, size_t tam, int perfil) {
  snprintf(dst, tam, "ajustes-p%d.txt", perfil);
}

// Grava o vetor `v` (um valor por opcao) como copia do perfil: so chaves
// dePerfil, nunca um arquivo pela metade. 1 se gravou.
static int perfilGravarVetor(int perfil, const int *v) {
  char nome[32], buf[AJ_N * 56];
  size_t p = 0;
  int i;
  if (perfil <= 0) return 0;
  nomePerfil(nome, sizeof nome, perfil);
  char *anterior = dados_ler(nome);
  int fonteEscolhida = perfil == perfis_ativo() && !edPerfil ? bibliotecaFonteEscolhida :
                       anterior && strstr(anterior, "bibliotecaFonteEscolhidaLocal 1\n");
  free(anterior);
  p = (size_t)snprintf(buf, sizeof buf, "bibliotecaFonteEscolhidaLocal %d\nfriendsRowStyleVersaoLocal 1\nescalaTextoVersaoLocal %d\n", fonteEscolhida, ESCALA_TEXTO_VERSAO);
  p += (size_t)snprintf(buf + p, sizeof buf - p, "tamanhoUiVersaoLocal %d\n", TAMANHO_UI_VERSAO);
  for (i = 0; i < AJ_N; i++) {
    int k, val;
    if (!dePerfil(i)) continue;
    val = perfil == herdPerfil && herdado[i] ? herdadoBase[i] : v[i];
    k = snprintf(buf + p, sizeof buf - p, "%s %d\n", CHAVE[i], val);
    if (k < 0 || (size_t)k >= sizeof buf - p) return 0;
    p += (size_t)k;
  }
  nomePerfil(nome, sizeof nome, perfil);
  return dados_gravar(nome, buf);
}

// Rewrite only an existing vidroContornoLocal != 1 line in old profile files;
// leave absent keys unpopulated so TV choices keep taking precedence.
static void perfilMigrarContorno21(int perfil) {
  char nome[32], *t;
  if (perfil <= 0) return;
  nomePerfil(nome, sizeof nome, perfil);
  t = dados_ler(nome);
  if (!t) return;
  size_t len = strlen(t), cap = len + 64, p = 0;
  char *out = malloc(cap);
  if (!out) { free(t); return; }
  int alterou = 0;
  for (const char *l = t; l && *l; ) {
    const char *fim = strchr(l, '\n');
    size_t nlin = fim ? (size_t)(fim - l) + 1 : strlen(l);
    char linha[128], chave[64];
    int x = -1;
    size_t cp = nlin < sizeof linha - 1 ? nlin : sizeof linha - 1;
    memcpy(linha, l, cp);
    linha[cp] = 0;
    if (sscanf(linha, "%63s %d", chave, &x) == 2 &&
        !strcmp(chave, CHAVE[AJ_VIDRO_CONTORNO]) && x != 1) {
      const char *sub = fim ? "vidroContornoLocal 1\n" : "vidroContornoLocal 1";
      size_t slen = strlen(sub);
      if (p + slen + 1 > cap) {
        size_t ncap = p + slen + 64;
        char *grown = realloc(out, ncap);
        if (!grown) { free(out); free(t); return; }
        out = grown; cap = ncap;
      }
      memcpy(out + p, sub, slen);
      p += slen;
      alterou = 1;
    } else {
      if (p + nlin + 1 > cap) {
        size_t ncap = p + nlin + 64;
        char *grown = realloc(out, ncap);
        if (!grown) { free(out); free(t); return; }
        out = grown; cap = ncap;
      }
      memcpy(out + p, l, nlin);
      p += nlin;
    }
    l = fim ? fim + 1 : NULL;
  }
  out[p] = 0;
  if (alterou) dados_gravar(nome, out);
  free(out);
  free(t);
}

// Le a copia do perfil: tem[i] = 1 para cada chave dePerfil presente e v[i] o
// valor (limitado). Devolve 0 quando nao ha arquivo.
static int perfilLerVetor(int perfil, int *v, char *tem) {
  char nome[32], *t, *l;
  memset(tem, 0, AJ_N);
  // Perfil novo ou anterior ao opt-in, inclusive na edicao de outro perfil.
  v[AJ_TMDB_POSTER] = valorPadrao[AJ_TMDB_POSTER];
  tem[AJ_TMDB_POSTER] = 1;
  if (perfil <= 0) return 0;
  nomePerfil(nome, sizeof nome, perfil);
  t = dados_ler(nome);
  if (!t) return 0;
  int focoAntigo = -1, leg2OpacidadeAntiga = -1, paginaEstiloAntigo = -1;
  int amigosVersao = 0, amigosCru = -1, escalaVersao = 0;
  int tamanhoUiVersaoPerfil = 0;
  // Missing V2 means this profile still carries the old mute default.
  v[AJ_GUIA_PREVIA_SOM] = valorPadrao[AJ_GUIA_PREVIA_SOM];
  tem[AJ_GUIA_PREVIA_SOM] = 1;
  for (l = t; l && *l; ) {
    char chave[64], *fim = strchr(l, '\n');
    int x, i;
    if (fim) *fim = 0;
    if (sscanf(l, "%63s %d", chave, &x) == 2 && !strcmp(chave, "focusedPosterBackdropTrailerEnabled"))
      focoAntigo = x;
    else if (sscanf(l, "%63s %d", chave, &x) == 2 && !strcmp(chave, "friendsRowStyleVersaoLocal"))
      amigosVersao = x;
    else if (sscanf(l, "%63s %d", chave, &x) == 2 && !strcmp(chave, "escalaTextoVersaoLocal"))
      escalaVersao = x;
    else if (sscanf(l, "%63s %d", chave, &x) == 2 && !strcmp(chave, "tamanhoUiVersaoLocal"))
      tamanhoUiVersaoPerfil = x;
    else if (sscanf(l, "%63s %d", chave, &x) == 2 && !strcmp(chave, "legenda2OpacidadeLocal")) {
      if (x >= 0 && x <= 4) leg2OpacidadeAntiga = x;
    } else if (sscanf(l, "%63s %d", chave, &x) == 2 && !strcmp(chave, "paginaEstiloLocal"))
      paginaEstiloAntigo = x;
    else if (sscanf(l, "%63s %d", chave, &x) == 2)
      for (i = 0; i < AJ_N; i++) {
        if (!dePerfil(i) || strcmp(CHAVE[i], chave)) continue;
        if (i == AJ_VIDRO_CONTORNO && x == 2) x = 1;
        if (i == AJ_COLECAO_EXIBICAO && (x < VT_LAY_AUTO || x >= VT_LAY_N)) x = VT_LAY_AUTO;
        if (i == AJ_AMIGOS_ESTILO) amigosCru = x;
        v[i] = i == AJ_TEMA && x == AJ_TEMA_SEGURO ? x : limita(i, x);
        tem[i] = 1;
        break;
      }
    l = fim ? fim + 1 : NULL;
  }
  if (!tem[AJ_FOCO_TRAILER] && focoAntigo >= 0) {
    v[AJ_FOCO_TRAILER] = focoTrailerMigrar(focoAntigo);
    tem[AJ_FOCO_TRAILER] = 1;
  }
  if (!tem[AJ_LEG2_OPACIDADE] && leg2OpacidadeAntiga >= 0) {
    v[AJ_LEG2_OPACIDADE] = leg_opacidade_secundaria_migrar(leg2OpacidadeAntiga);
    tem[AJ_LEG2_OPACIDADE] = 1;
  }
  if (!tem[AJ_PAGINA_ESTILO] && paginaEstiloAntigo >= 0) {
    v[AJ_PAGINA_ESTILO] = 0;   // Vitrine: o antigo vira o padrao novo
    tem[AJ_PAGINA_ESTILO] = 1;
  }
  if (tem[AJ_AMIGOS_ESTILO] && amigosVersao < 1 && amigosCru >= 0)
    v[AJ_AMIGOS_ESTILO] = amigosEstiloMigrar(amigosCru);
  if (tem[AJ_ESCALA_TEXTO] && escalaVersao < ESCALA_TEXTO_VERSAO && v[AJ_ESCALA_TEXTO] == 0)
    v[AJ_ESCALA_TEXTO] = valorPadrao[AJ_ESCALA_TEXTO];
  // A versao de ajustes.txt nao valida o indice legado de outro arquivo.
  if (tem[AJ_TAMANHO_UI]) v[AJ_TAMANHO_UI] = tamanhoUiModoDe(tamanhoUiVersaoPerfil, v[AJ_TAMANHO_UI]);
  free(t);
  return 1;
}

void ajustes_perfil_guardar(int perfil) {
  if (perfil <= 0 || edPerfil) return;   // com a edicao de outro perfil em curso valor[] nao e do ativo
  perfilGravarVetor(perfil, valor);
  fonteregra_perfil_guardar(perfil);
}

int ajustes_perfil_restaurar(int perfil) {
  int v[AJ_N], i, mudou = 0;
  char tem[AJ_N], hm[AJ_N];
  int hb[AJ_N];
  if (perfil <= 0) { perfilAntesPadraoOk = 0; return 0; }
  // As listas e a regex do auto-play (#202) seguem o perfil do mesmo jeito.
  fonteregra_perfil_restaurar(perfil);
  memcpy(v, valor, sizeof v);
  int existe = perfilLerVetor(perfil, v, tem);
  memset(hm, 0, sizeof hm);
  memset(hb, 0, sizeof hb);
  ajustes_complementar_do_principal_marcar(perfil, v, tem, hm, hb);
  herdPerfil = perfil;
  memcpy(herdado, hm, sizeof herdado);
  memcpy(herdadoBase, hb, sizeof herdadoBase);
  if (!tem[AJ_MENU_TOPO]) { v[AJ_MENU_TOPO] = 0; tem[AJ_MENU_TOPO] = 1; }
  if (!tem[AJ_DET_TOPO]) { v[AJ_DET_TOPO] = 0; tem[AJ_DET_TOPO] = 1; }
  if (!tem[AJ_ABAS_ESTILO]) { v[AJ_ABAS_ESTILO] = 0; tem[AJ_ABAS_ESTILO] = 1; }
  if (perfil != perfis_ativo()) tem[AJ_COLECAO_EXIBICAO] = 0;
  else if (!tem[AJ_COLECAO_EXIBICAO]) { v[AJ_COLECAO_EXIBICAO] = 0; tem[AJ_COLECAO_EXIBICAO] = 1; }
  char nome[32], *texto;
  nomePerfil(nome, sizeof nome, perfil);
  texto = dados_ler(nome);
  int fonteEscolhida = texto && strstr(texto, "bibliotecaFonteEscolhidaLocal 1\n");
  free(texto);
  int antesOk = perfilAntesPadraoOk;
  perfilAntesPadraoOk = 0;
  if (bibliotecaFonteEscolhida != fonteEscolhida) { bibliotecaFonteEscolhida = fonteEscolhida; mudou++; }
  else if (antesOk && fonteEscolhida != perfilAntesPadraoFonte) mudou++;
  for (i = 0; i < AJ_N; i++)
    if (tem[i] && v[i] != valor[i]) { valor[i] = v[i]; mudou++; }
    else if (antesOk && valor[i] != perfilAntesPadrao[i]) mudou++;
  if (mudou) {
    publicarPreferenciasPerfil();
    gravar();
    aplicarIdioma(AJ_LEG_LINGUA);
    aplicarIdioma(AJ_LEG_LINGUA2);
    aplicarIdioma(AJ_AUD_LINGUA);
    aplicarIdioma(AJ_AUD_LINGUA2);
    tamanhoUiAplicar();
    gfx_escala_txt_definir(ajustes_escala_texto());
  }
  printf("[ajustes] ajustes do perfil %d restaurados desta TV (%d mudaram)\n",
         perfil, mudou);
  fflush(stdout);
  return existe;
}

// Arquivos privados por conta e perfil dos provedores (debrid, escopo, falhas e
// fontes mortas): "<base>-<conta>-p<N>.txt". Quando o logout chega aqui a
// sessao ja saiu, entao a conta nao da para montar o nome — varre a pasta pelo
// prefixo e pelo sufixo "-pN.txt". Os compartilhados ("debrid.txt") nao tem o
// hifen e ficam.
static void arquivosPrivadosEsquecer(void) {
  // sync_esquecer_usuario tambem passa por aqui, ja sem a conta anterior.
  ialegtrad_cache_esquecer();
  static const char *const base[] = { "debrid-", "provider-scope-", "fontefalha-", "fontesmortas-" };
  const char *pasta = dados_dir();
  struct dirent *e;
  DIR *d;
  if (!pasta || !*pasta || !(d = opendir(pasta))) return;
  while ((e = readdir(d)) != NULL) {
    const char *n = e->d_name, *p;
    size_t b, len = strlen(n);
    // As falas usam o índice do perfil, inclusive perfis já removidos.
    if (!strncmp(n, "falas_", 6)) {
      p = n + 6;
      while (*p >= '0' && *p <= '9') p++;
      if (p > n + 6 && (!strcmp(p, ".txt") || !strcmp(p, ".txt.tmp")))
        dados_apagar(n);
      continue;
    }
    for (b = 0; b < sizeof base / sizeof *base; b++)
      if (!strncmp(n, base[b], strlen(base[b]))) break;
    if (b == sizeof base / sizeof *base) continue;
    if (len > 4 && !strcmp(n + len - 4, ".tmp")) len -= 4;
    if (len < 4 || strncmp(n + len - 4, ".txt", 4)) continue;
    // "-p" + digitos imediatamente antes de ".txt".
    p = n + len - 4;
    while (p > n && p[-1] >= '0' && p[-1] <= '9') p--;
    if (p == n + len - 4 || p - n < 2 || p[-1] != 'p' || p[-2] != '-') continue;
    dados_apagar(n);
  }
  closedir(d);
}

void ajustes_perfil_esquecer(void) {
  char nome[32];
  int i;
  // Os indices de perfil da conta sao pequenos (CONTA_PERFIL_MAX perfis); 32
  // cobre com folga. Apagar arquivo que nao existe nao custa nada.
  for (i = 1; i <= 32; i++) {
    nomePerfil(nome, sizeof nome, i); dados_apagar(nome);
    snprintf(nome,sizeof nome,"settings-presets-%d.txt",i);dados_apagar(nome);
  }
  ajPenSavedForget();
  perfilAntesPadraoOk = 0;
  fonteregra_perfil_esquecer();
  arquivosPrivadosEsquecer();
  if (valor[AJ_COLECAO_EXIBICAO] != 0) { valor[AJ_COLECAO_EXIBICAO] = 0; gravar(); }
  dados_apagar("ajustes-escopo.txt");
  dados_apagar("ajustes.txt.pre21");
  dados_apagar("admin-pin.txt");
}

// MIGRACAO 2.1 (uma vez). Ate a 2.0.x so ~60 chaves eram por perfil; as outras
// (vidro, fundo, relogio, destaque...) viviam so no ajustes.txt da TV. Para
// ninguem ver mudanca visual no upgrade: cada perfil conhecido parte do que a
// TV usa hoje. Perfil sem copia ganha uma copia completa do valor[] atual;
// perfil com copia antiga mantem o que tem e completa SO as chaves que faltam
// (as que passaram a ser por perfil) com o valor atual, inclusive no ativo.
// Backup unico do ajustes.txt
// antes de qualquer coisa. Idempotente: o marcador so e gravado com perfis na
// mao (sem perfis nao ha para quem copiar; roda de novo quando a lista chegar).
int ajustes_migrar_escopo_para(const int *perfis, int n, int ativo) {
  char *m, *bk;
  int k, gravados = 0;
  (void)ativo;
  if (n <= 0 || !perfis) return 0;
  m = dados_ler("ajustes-escopo.txt");
  if (m && atoi(m) >= 2) { free(m); return 0; }
  free(m);
  bk = dados_ler("ajustes.txt.pre21");
  if (!bk) {
    char *t = dados_ler("ajustes.txt");
    if (t) {
      int ok = dados_gravar("ajustes.txt.pre21", t);
      free(t);
      if (!ok) return 0;
    }
  } else free(bk);
  for (k = 0; k < n; k++) {
    int v[AJ_N];
    char tem[AJ_N];
    if (perfis[k] <= 0) continue;
    memcpy(v, valor, sizeof v);
    perfilLerVetor(perfis[k], v, tem);
    if (!perfilGravarVetor(perfis[k], v)) return 0;
    gravados++;
  }
  if (!gravados || !dados_gravar("ajustes-escopo.txt", "2\n")) return 0;
  printf("[ajustes] migracao 2.1: %d perfil(is) partem dos ajustes desta TV\n", n);
  fflush(stdout);
  return 1;
}

int ajustes_migrar_escopo(void) {
  int ids[CONTA_PERFIL_MAX + 1], n = 0, i;
  for (i = 0; i < perfis_n() && n < CONTA_PERFIL_MAX; i++) {
    const ContaPerfil *p = perfis_item(i);
    if (p && p->indice > 0) ids[n++] = p->indice;
  }
  return ajustes_migrar_escopo_para(ids, n, perfis_ativo());
}

// Efeitos que o valor[] do perfil dispara fora desta tabela (idiomas de
// legenda/audio e o tamanho da UI). Chamado depois de trocar o valor[] inteiro.
static void reaplicarEfeitosPerfil(void) {
  ajPenFeaturesApply();
  previaAplicar();
  aplicarIdioma(AJ_LEG_LINGUA);
  aplicarIdioma(AJ_LEG_LINGUA2);
  aplicarIdioma(AJ_AUD_LINGUA);
  aplicarIdioma(AJ_AUD_LINGUA2);
  tamanhoUiAplicar();
  gfx_escala_txt_definir(ajustes_escala_texto());
  dormiuPublicar();
}

// Poe em valor[] (perfil ATIVO) as chaves do perfil de `v` e grava.
static void aplicarVetorAtivo(const int *v, const char *tem) {
  int i;
  for (i = 0; i < AJ_N; i++) if (dePerfil(i) && (!tem || tem[i])) valor[i] = v[i];
  gravar();
  reaplicarEfeitosPerfil();
}

// Leva as chaves DO PERFIL de src[] (so as marcadas em tem[], ou todas) para o
// perfil `destino`. Devolve quantas mudaram, -1 em falha. Ver ajustes.h.
static int levarParaPerfil(const int *src, const char *tem, int destino) {
  int dst[AJ_N], i, mudou = 0, mudouConta = 0;
  char tdst[AJ_N];
  const int ativo = destino == perfis_ativo();
  if (edPerfil || destino <= 0) return -1;
  memcpy(dst, valorPadrao, sizeof dst);
  if (ativo) memcpy(dst, valor, sizeof dst);
  else perfilLerVetor(destino, dst, tdst);
  for (i = 0; i < AJ_N; i++) {
    if (!dePerfil(i) || (tem && !tem[i]) || dst[i] == src[i]) continue;
    dst[i] = src[i];
    mudou++;
    if (escopoDe(i) == ESC_PERFIL_CONTA) mudouConta++;
  }
  if (ativo) aplicarVetorAtivo(dst, NULL);
  else if (!perfilGravarVetor(destino, dst)) return -1;
  if (mudouConta) sync_marcar_ajustes_pendentes_perfil(destino);
  printf("[ajustes] ajustes levados ao perfil %d: %d mudaram (%d da conta, pendentes)\n", destino, mudou, mudouConta);
  fflush(stdout);
  return mudou;
}

int ajustes_copiar_perfil(int origem, int destino) {
  int src[AJ_N];
  char tem[AJ_N];
  if (origem <= 0 || destino <= 0 || origem == destino || edPerfil) return -1;
  memcpy(src, valorPadrao, sizeof src);
  if (origem == perfis_ativo()) { memcpy(src, valor, sizeof src); memset(tem, 1, sizeof tem); }
  else if (!perfilLerVetor(origem, src, tem)) return -1;
  return levarParaPerfil(src, tem, destino);
}

int ajustes_restaurar_padrao_perfil(int perfil) {
  int i;
  if (perfil <= 0 || edPerfil) return -1;
  if (perfil == perfis_ativo() && perfil == herdPerfil)
    for (i = 0; i < AJ_N; i++) if (herdado[i]) herdadoBase[i] = valorPadrao[i];
  return levarParaPerfil(valorPadrao, NULL, perfil);
}

int ajustes_edicao_perfil(void) { return edPerfil; }

int ajustes_edicao_iniciar(int perfil) {
  int v[AJ_N], i;
  char tem[AJ_N];
  if (edPerfil || perfil <= 0 || perfil == perfis_ativo()) return 0;
  perfilGravarVetor(perfis_ativo(), valor);   // a verdade do ativo fica em disco antes de valor[] mudar
  memcpy(edSalvo, valor, sizeof edSalvo);
  memcpy(v, valor, sizeof v);                 // o que o perfil nao tem partiu do que a TV usa
  perfilLerVetor(perfil, v, tem);
  edPerfil = perfil;
  for (i = 0; i < AJ_N; i++) if (dePerfil(i)) valor[i] = v[i];
  reaplicarEfeitosPerfil();
  printf("[ajustes] editando os ajustes do perfil %d (ativo: %d)\n", perfil, perfis_ativo());
  fflush(stdout);
  return 1;
}

void ajustes_edicao_encerrar(void) {
  int i, alvo = edPerfil;
  if (!alvo) return;
  perfilGravarVetor(alvo, valor);
  edPerfil = 0;
  for (i = 0; i < AJ_N; i++) if (dePerfil(i)) valor[i] = edSalvo[i];
  gravar();
  reaplicarEfeitosPerfil();
  printf("[ajustes] edicao do perfil %d encerrada\n", alvo);
  fflush(stdout);
}

// Padroes seguros de perfil infantil: sem enquetes nem Seekr, sem as notas de
// terceiros no titulo, classificacao indicativa no player. V_LIGA: 0 = Ligado.
void ajustes_padroes_infantis(int perfil) {
  static const struct { int op, v; } P[] = {
    { AJ_ENQUETES, 1 }, { AJ_SEEKR_LIGADO, 1 }, { AJ_PLR_CLASSIF, 0 }, { AJ_PERFIL_LIVETV, 1 },
    { AJ_NT_IMDB, 1 }, { AJ_NT_TOMATES, 1 }, { AJ_NT_AUDIENCIA, 1 }, { AJ_NT_META, 1 }, { AJ_NT_METAUSER, 1 },
  };
  int v[AJ_N], i;
  char tem[AJ_N];
  if (perfil <= 0 || edPerfil) return;
  if (perfil == perfis_ativo()) {
    for (i = 0; i < (int)(sizeof P / sizeof *P); i++) valor[P[i].op] = P[i].v;
    gravar();
    return;
  }
  memcpy(v, valorPadrao, sizeof v);
  perfilLerVetor(perfil, v, tem);
  for (i = 0; i < AJ_N; i++) if (!tem[i]) v[i] = valor[i];
  for (i = 0; i < (int)(sizeof P / sizeof *P); i++) v[P[i].op] = P[i].v;
  perfilGravarVetor(perfil, v);
}

// Onde esta o valor de `chave` dentro de [ini,fim): *vi aponta o primeiro
// caractere do valor e *vf o seguinte ao ultimo. 1 quando achou.
//
// Procura a chave ENTRE ASPAS e exige os dois-pontos: sem isso, "value" casaria
// com o pedaco de "values" e com qualquer texto que contivesse a palavra.
static int acharValor(const char *ini, const char *fim, const char *chave,
                      const char **vi, const char **vf) {
  char alvo[96];
  const char *p;
  size_t n;
  n = (size_t)snprintf(alvo, sizeof alvo, "\"%s\"", chave);
  if (n >= sizeof alvo) return 0;
  for (p = ini; p < fim && (p = memchr(p, '"', (size_t)(fim - p))) != NULL; p++) {
    if ((size_t)(fim - p) < n || memcmp(p, alvo, n)) continue;
    const char *v = p + n;
    while (v < fim && (unsigned char)*v <= ' ') v++;
    if (v >= fim || *v != ':') continue;
    v++;
    while (v < fim && (unsigned char)*v <= ' ') v++;
    if (v >= fim) return 0;
    if (*v == '{' || *v == '[') { *vf = js_fim(v); }
    else if (*v == '"') {
      const char *q = v + 1;
      while (q < fim && *q != '"') q += (*q == '\\' && q + 1 < fim) ? 2 : 1;
      *vf = (q < fim) ? q + 1 : fim;
    } else {
      const char *q = v;
      while (q < fim && *q != ',' && *q != '}' && *q != ']' &&
             (unsigned char)*q > ' ') q++;
      *vf = q;
    }
    if (!*vf || *vf > fim) return 0;
    *vi = v;
    return 1;
  }
  return 0;
}

// O valor local de `op` no MESMO formato do que ja esta no blob. 0 quando nao
// da para escrever com fidelidade — e ai a chave nao e tocada, que e sempre a
// resposta certa: mandar um tipo diferente do que o servidor guarda faria o app
// web ler a preferencia errada, ou nenhuma.
static int textoDoValor(int op, const char *vi, const char *vf,
                        char *dst, size_t tam) {
  size_t n = (size_t)(vf - vi);
  // Tres modos aqui, um booleano na conta (chaveConta): 0 = Desligado.
  if (op == AJ_FOCO_TRAILER && ((n >= 4 && !strncmp(vi, "true", 4)) || (n >= 5 && !strncmp(vi, "false", 5)))) {
    snprintf(dst, tam, "%s", valor[op] != AJ_TRAILER_CARTAZ_DESLIGADO ? "true" : "false");
    return 1;
  }
  if (n >= 4 && !strncmp(vi, "true", 4))  { snprintf(dst, tam, "%s", valor[op] == 0 ? "true" : "false"); return 1; }
  if (n >= 5 && !strncmp(vi, "false", 5)) { snprintf(dst, tam, "%s", valor[op] == 0 ? "true" : "false"); return 1; }
  if (*vi == '"') {
    const char *const *lit = literaisDe(op);
    int k, maiuscula = 0, temBaixa = 0;
    size_t i;
    if (!lit) return 0;
    // "DA INTERFACE" NAO SOBE (#187). O indice 0 de W_TMDB_LING e um
    // sentinela desta TV ("interface"), nao um idioma: o web nao o conhece. A
    // 1.5.3 nao sabia ler "ru" e ficava no 0 — e a costura seguinte escrevia
    // "interface" por cima do "ru" da conta (medido no registro da issue: "ru
    // nao reconhecido; mantido" e, no mesmo arranque, "1 ajuste(s) desta TV
    // entram no blob"). A conta perdia o idioma que a pessoa escolheu e nunca
    // mais o devolvia. Sem forma fiel, a chave nao e tocada.
    if (op == AJ_TMDB_IDIOMA && valor[op] == 0) return 0;
    for (k = 0; k <= valor[op]; k++) if (!lit[k]) return 0;   // fora da lista
    // A CAIXA DO SERVIDOR, e nao a do codigo JS. MEDIDO na TV: a conta guarda
    // estes enums em MAIUSCULA ("IN_SEARCH", "CARD") enquanto o web os escreve
    // em minuscula, e a leitura daqui e sem caixa justamente por isso. Na
    // escrita nao ha essa folga — devolver a caixa que o servidor ja usava e o
    // unico jeito de nao trocar o valor de forma para todo mundo.
    for (i = 1; i + 1 < n; i++) {
      if (vi[i] >= 'a' && vi[i] <= 'z') temBaixa = 1;
      if (vi[i] >= 'A' && vi[i] <= 'Z') maiuscula = 1;
    }
    maiuscula = maiuscula && !temBaixa;
    snprintf(dst, tam, "\"%s\"", lit[valor[op]]);
    if (maiuscula) for (i = 0; dst[i]; i++)
      if (dst[i] >= 'a' && dst[i] <= 'z') dst[i] = (char)(dst[i] - 'a' + 'A');
    return 1;
  }
  if ((*vi >= '0' && *vi <= '9') || *vi == '-' || *vi == '.') {
    snprintf(dst, tam, "%d", valor[op]);
    return 1;
  }
  return 0;   // null, objeto, array: nao ha o que escrever
}

typedef struct { const char *vi, *vf; char texto[160]; } Troca;

static int ajustesMesclarWeb(const char *base, char **saida) {
  Troca troca[AJ_N];
  int n = 0, i, j;
  const char *fim, *p;
  char *out;
  size_t cap, w = 0;

  if (saida) *saida = NULL;
  if (!base || !*base || !saida) return 0;
  fim = base + strlen(base);

  for (i = 0; i < AJ_N; i++) {
    char snake[80];
    const char *vi, *vf, *ei, *ef;
    if (OPCOES[i].tipo == OP_LEITURA || OPCOES[i].tipo == OP_ACAO) continue;
    if (!CHAVE[i] || CHAVE[i][0] == '-') continue;
    if (somenteDesteAparelho(i)) continue;
    // TEMA DINAMICO NAO SOBE. O web nao tem esse tema: gravar "DYNAMIC" na
    // conta deixaria o web sem tema que ele saiba desenhar, e gravar o padrao
    // ("WHITE") no lugar APAGARIA o tema que a pessoa escolheu la — o JADE do
    // celular viraria branco porque ela ligou o dinamico na TV. O valor da
    // conta fica exatamente como esta (a costura nao toca a chave), que e o
    // "padrao" certo: o ultimo tema fixo que a conta conhece.
    if (i == AJ_TEMA && temaLocal()) continue;
    camelParaSnake(chaveConta(i), snake, sizeof snake);
    if (!acharValor(base, fim, snake, &vi, &vf) &&
        !acharValor(base, fim, chaveConta(i), &vi, &vf)) continue;
    // Valor embrulhado em {"type":...,"value":X}: o que se reescreve e o X.
    if (*vi == '{' && acharValor(vi, vf, "value", &ei, &ef)) { vi = ei; vf = ef; }
    if (i == AJ_TMDB_IDIOMA) {
      char conta[128];
      // An equivalent local index must never shorten the account's region.
      if ((textoCruDoBlob(base, fim, snake, conta, sizeof conta) ||
           textoCruDoBlob(base, fim, chaveConta(i), conta, sizeof conta)) &&
          indiceTmdbLing(conta) == valor[i]) continue;
    }
    if (!textoDoValor(i, vi, vf, troca[n].texto, sizeof troca[n].texto)) {
      printf("[ajustes] %s nao tem forma para subir; mantido como esta na conta\n",
             CHAVE[i]);
      continue;
    }
    // Ja igual: nao entra na costura. Serve tambem de freio — um ciclo em que
    // nada mudou de verdade nao gera push.
    if ((size_t)(vf - vi) == strlen(troca[n].texto) &&
        !strncmp(vi, troca[n].texto, strlen(troca[n].texto))) continue;
    troca[n].vi = vi; troca[n].vf = vf;
    n++;
  }
  if (!n) return fonteregra_mesclar(base, saida);

  // Por posicao, para a costura ser uma passada so. n e pequeno (dezenas) e a
  // insercao simples e mais curta de conferir que a alternativa.
  for (i = 1; i < n; i++) {
    for (j = i; j > 0 && troca[j - 1].vi > troca[j].vi; j--) {
      Troca t = troca[j - 1];
      troca[j - 1] = troca[j]; troca[j] = t;
    }
  }

  cap = strlen(base) + 1;
  for (i = 0; i < n; i++) cap += strlen(troca[i].texto);
  out = (char *)malloc(cap);
  if (!out) return 0;
  p = base;
  for (i = 0; i < n; i++) {
    size_t pre = (size_t)(troca[i].vi - p), t = strlen(troca[i].texto);
    memcpy(out + w, p, pre); w += pre;
    memcpy(out + w, troca[i].texto, t); w += t;
    p = troca[i].vf;
  }
  memcpy(out + w, p, (size_t)(fim - p)); w += (size_t)(fim - p);
  out[w] = 0;
  *saida = out;
  // As chaves de texto/lista do auto-play (#202) por cima do que ja foi
  // costurado: a mesma regra, so chave que existe e no mesmo tipo.
  { char *mais = NULL;
    int m = fonteregra_mesclar(out, &mais);
    if (m > 0 && mais) { free(out); *saida = mais; n += m; } }
  printf("[ajustes] %d ajuste(s) desta TV entram no blob da conta\n", n);
  return n;
}

#include "ajustes_sync.inc"

// TODA OPCAO APARECE NA TELA, E UMA VEZ SO. Nao da para exigir isso do
// compilador (TELA e uma lista de itens, nao um vetor indexado pelo enum),
// entao a conferencia e no arranque e GRITA no log; tests/ajustes_secoes.sh
// faz a mesma conta lendo o codigo, na suite.
//
// O que o erro custaria sem ela: uma opcao fora de TELA nao e desenhada nem
// alcancada — o ajuste some da TV sem aviso, que foi o defeito de
// "Arredondamento do cartaz" quando as faixas de SECOES descasaram do enum.
static void focarSecao(int s);
static void focarOpcao(int op);
// Opcoes que ajustes_ux_tela.inc DEIXA DE FORA desta plataforma de proposito.
// Mantida em par com os #if de la: a lista antiga cobria so tres opcoes e a
// conferencia gritava "aparece 0 vez(es)" para o resto em quase toda TV (2.0.1,
// D1: "Posicao do relogio" 238 pessoas, "Sincronia por audio" 157, "Zoom do
// trailer" 86, P2P no .wgt 6), escondendo o aviso que importa.
static int foraDestaPlataforma(int op) {
  // Os limites dos provedores sao editados dentro da folha de ordem.
  if (op >= AJ_FALHA_RD_LIMITE && op <= AJ_FALHA_AD_LIMITE) return 1;
  // Only the shared parent appears in the category; these editors are its children.
  if (op == AJ_FILTRO_TAM_MAX || op == AJ_FILTRO_GRUPOS) return 1;
  // Provider test actions run inside each provider's Debrid sheet.
  if (op == AJ_DEBRID_RD_TESTAR || op == AJ_DEBRID_TB_TESTAR ||
      op == AJ_DEBRID_PM_TESTAR || op == AJ_DEBRID_AD_TESTAR) return 1;
#ifndef NV_TOUCH_UI
  if (op == AJ_INTERFACE_MODO || op == AJ_MENU_ESPORTES) return 1;
#else
  if (op == AJ_MENU_ESPORTES && !layout_modo_mobile()) return 1;
#endif
#ifndef NV_ANDROID
  if (op == AJ_TV_HOME || op == AJ_PLAYER_EXTERNO || op == AJ_PLAYER_ANIME) return 1;   // #501: so ha outro player no Android
#endif
#if !defined(NV_ANDROID) && !defined(AJUSTES_TESTE)
  if (op == AJ_ANDROID_ESTEREO) return 1;
#endif
  if (op == AJ_RELOGIO_POS) return 1;   // saiu da tela em 7d69643a: a ilha e sempre no canto direito
  // 2.0.3: o Descobrir do web nao existe na TV (nada le AJ_DESCOBRIR).
  if (op == AJ_DESCOBRIR) return 1;
  // #509: um so interruptor de som; AJ_DET_TRAILER_SOM fica so para a migracao.
  if (op == AJ_DET_TRAILER_SOM) return 1;
  // 2.1: focus border retired in favor of scale + elevation (#852).
  if (op == AJ_BORDA_FOCO) return 1;
#ifndef NV_TPK
  if (op == AJ_LEG_QUEIMAR) return 1;   // TorBox burn-in: only the .tpk has it
#endif
// Esconder so onde o YouTube nao chega de jeito nenhum: VIDAA mt (iframe
// bloqueado pelo COEP), Android e o preview de mesa — sem lancador.
#if (defined(NV_VIDAA) && defined(NV_UM_FIO)) || defined(NV_ANDROID) || \
    (!defined(__EMSCRIPTEN__) && !defined(NV_TPK) && \
     (defined(__APPLE__) || defined(NV_LINUX_DESKTOP) || defined(_WIN32)))
  if (op == AJ_TRAILER_AUDIO) return 1;
#endif
#ifndef NV_TPK
  if (op == AJ_TRAILER_ZOOM_TPK || op == AJ_AUDIO_OFFSET) return 1;
#endif
  // Botao de microfone das buscas: so onde ha o teclado da Samsung por tras
  // (.tpk de release e .wgt; o NuvioTpk40 do Tizen 4/5 nao tem o host dele).
#if !(defined(NV_TPK) || defined(__EMSCRIPTEN__)) || defined(NV_TPK40)
  if (op == AJ_MIC_BUSCA) return 1;
#endif
  if ((op == AJ_PECA || op == AJ_PECA_PAREAR) && !pecatv_disponivel()) return 1;
  if (op == AJ_PECA_PAREAR && valor[AJ_PECA] != 0) return 1;
#ifndef NV_TECLADO_SIS
  if (op == AJ_TECLADO_ANDROID) return 1;
#endif
#if defined(NV_TPK) || defined(NV_ANDROID) || defined(__EMSCRIPTEN__)
  if (op == AJ_DV_MKV) return 1;
  if (op == AJ_DV_AUDIO) return 1;
#endif
#if !defined(NV_TPK) && !defined(NV_ASS_NOVO) && !defined(AJUSTES_TESTE)
  if (op == AJ_ASS_MOTOR) return 1;   // so o .tpk tem o motor novo de ASS
#endif
  if (op == AJ_LEG_ASS_PESO && !AJ_ASS_PESO_AQUI) return 1;   // ver AJ_ASS_PESO_AQUI (e fora da TELA tambem)
#if defined(NV_TPK) || defined(NV_ANDROID) || !defined(NV_DV7_CONVERSION)
  if (op == AJ_DV7) return 1;
  if (op == AJ_DV7_MAPPING) return 1;
#endif
#ifndef NV_WEBOS
  if (op >= AJ_BUFFER_NATIVE_CONNECTIONS && op <= AJ_BUFFER_RAM_REDUZ) return 1;
#endif
#if !defined(NV_WEBOS) || !defined(NV_DV7_CONVERSION) || !defined(NV_MP4_BD_TEST) || defined(NV_TPK) || defined(NV_ANDROID)
  if (op == AJ_MP4_BD_TEST) return 1;
#endif
  // Audio from another version: neither player reads the audio alone from a
  // file, and only the LG/Samsung servers follow another cut while it plays.
#if defined(NV_TPK) || defined(NV_ANDROID)
  if (op == AJ_EXT_AUDIO_MODO) return 1;
#endif
#ifdef NV_ANDROID
  if (op == AJ_EXT_AUDIO_SEGUIR || op == AJ_EXT_AUDIO_AVISO) return 1;
#endif
#ifdef __EMSCRIPTEN__
  if ((op >= AJ_EXT_AUDIO && op <= AJ_EXT_AUDIO_AUTO) || op == AJ_EXT_AUDIO_COPIAS || op == AJ_EXT_AUDIO_ORDEM) return 1;
#endif
  // Legacy depth keys remain positional, but only switch/intensity are shown.
  if (op == AJ_PROF_BORDA || (op >= AJ_PROF_COBERTURA && op <= AJ_PROF_TRAILERS)) return 1;
#if !defined(NV_TPK) && !defined(NV_WEBOS) && !defined(NV_ANDROID)
  if (op == AJ_HDR10P_STRIP) return 1;
#endif
#if !defined(NV_ANDROID) && !defined(NV_TPK) && !defined(NV_WEBOS)
  if (op == AJ_MINIATURA_RES) return 1;
#endif
#ifndef NV_ANDROID
  if (op == AJ_FONTE_PRECARREGAR || op == AJ_LEG_SYNC_AUDIO || op == AJ_LEG_SYNC_AUDIO_MOVEL || op == AJ_LIMPAR_CACHE) return 1;
#ifndef AJUSTES_TESTE
  if (op == AJ_TUNNELING || op == AJ_AFR || op == AJ_BARRAS_PRETAS) return 1;
#endif
#endif
#if defined(NV_ANDROID) && !defined(NV_P2P_MOTOR)
  if (op == AJ_P2P_LIMITE || op == AJ_P2P_DESTINO) return 1;
#endif
#ifdef __EMSCRIPTEN__
  if (op == AJ_P2P_LIGADO || op == AJ_P2P_URL || op == AJ_P2P_TESTAR || op == AJ_P2P_LIMITE || op == AJ_P2P_DESTINO) return 1;
  // Sem rede_pedir com pino no WASM: nada de OpenSeek (SR-3/SR-4).
  if (op == AJ_PREVIA_PROVEDOR || (op >= AJ_OPENSEEK_SERVIDOR && op <= AJ_OPENSEEK_ULT)) return 1;
#endif
#if defined(__EMSCRIPTEN__) || defined(_WIN32)
  if (op == AJ_CASA_USAR || op == AJ_CASA_AJUDAR) return 1;
#endif
#if defined(__EMSCRIPTEN__) || defined(_WIN32)
  if (op == AJ_TIMESHIFT_LOCAL) return 1;
#endif
#if defined(__EMSCRIPTEN__) || defined(NV_DESKTOP_MPV)
  if (op == AJ_LIVETV_TURBO) return 1;   // no PC o turbo ja vem ligado
#endif
  return 0;
}
int ajustes_teclado_na_tela(void) {
  int i, n = 0;
  for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == AJ_TECLADO_ANDROID) n++;
  return n;
}
static int triForaDeTela(int op) {
  switch (op) {
    case AJ_AVANCADAS: case AJ_HDR_INTERFACE:
    case AJ_DEBRID_AD_TESTAR: case AJ_DEBRID_RD_TESTAR:
    case AJ_DEBRID_TB_TESTAR: case AJ_DEBRID_PM_TESTAR:
    case AJ_JF_SERVIDOR: case AJ_JF_SAIR:
    case AJ_EM_SERVIDOR: case AJ_EM_SAIR:
    case AJ_PX_SERVIDOR: case AJ_PX_SAIR:
      return 1;
    default: return 0;
  }
}
static void conferirTela(void) {
  int i, vezes[AJ_N] = { 0 };
  for (i = 0; i < AJ_N_TELA; i++)
    if (TELA[i].tipo == IT_OPC && TELA[i].op >= 0 && TELA[i].op < AJ_N)
      vezes[TELA[i].op]++;
  for (i = 0; i < AJ_N; i++)
    if (vezes[i] != 1 && !(vezes[i] == 0 && (foraDestaPlataforma(i) || triForaDeTela(i))))
      printf("[ajustes] opcao %d (\"%s\") aparece %d vez(es) em TELA\n",
             i, OPCOES[i].rotulo, vezes[i]);
  if (TELA[0].tipo != IT_SEC)
    printf("[ajustes] TELA nao comeca por uma categoria\n");
  if (nSecoes != (int)(sizeof SECAO_AJUDA / sizeof *SECAO_AJUDA))
    printf("[ajustes] %d categorias e %d frases de ajuda\n", nSecoes,
           (int)(sizeof SECAO_AJUDA / sizeof *SECAO_AJUDA));
  fflush(stdout);
}

// TODO PADRAO CABE NA LISTA DELE. `valor[]` e posicional e escrito a mao, e
// uma opcao inserida no meio do enum sem o inicializador correspondente desloca
// todos os padroes seguintes — foi assim que o 7 do limite de fileiras foi
// parar numa lista de dois itens e a tela quebrou ao desenhar o valor.
//
// Conferir custa 91 comparacoes uma vez por arranque, e o que ela encontra e
// CORRIGIDO na hora: um padrao fora da lista vira o primeiro item. A linha no
// log diz qual opcao, para o conserto de verdade (o inicializador que falta)
// acontecer no lugar certo.
static int nValores(int op);
// O LIMITE E O DE nValores, e nao o `n` da tabela (#129). As duas linhas de
// idioma tem n=2 na tabela const e a lista real (nLingua) — conferir contra 2
// zerava todo idioma escolhido alem de "Da conta" a cada abertura desta tela,
// e a gravacao seguinte levava o zero ao disco: "o ingles nao fica salvo".
// Visto nos logs de campo da 1.4.1 a 1.4.3: "padrao fora da lista em 4
// (\"Idioma do áudio\"): 30 de 2 valores".
static void conferirPadroes(void) {
  int i;
  for (i = 0; i < AJ_N; i++) {
    const Opcao *o = &OPCOES[i];
    int n = nValores(i);
    if (o->tipo == OP_ESCOLHA && n > 0 && (valor[i] < 0 || valor[i] >= n)) {
      printf("[ajustes] padrao fora da lista em %d (\"%s\"): %d de %d valores"
             " — vetor `valor[]` desalinhado; usando o primeiro\n",
             i, o->rotulo, valor[i], n);
      valor[i] = 0;
    }
  }
  fflush(stdout);
}

static void ajMovReiniciar(void);
// Leva a linha `op` a vista (busca, atalhos, folhas): autorizacao, foco e a subacao pedida.
static void ajAbrirPedido(int op, int sub) {
  if (pfBloqueado()) { focarOpcao(op); return; }
  if ((uxAvancada(op) && !lig(AJ_AVANCADAS)) || uxDepOculta(op)) { triAbrirBuscaAutorizacao(op, sub); return; }
  focarOpcao(op);
  if (sub == 1 && debIdx(op) >= 0) {
    if (debrid_origem(DEB_SERV[debIdx(op)]) > 0) adTesteIniciar(debServicoDeOp(op));
    else addonguia_abrir(AG_CONECTAR, 0, NULL);
  } else if (sub == 2 && (op == AJ_JF_ENTRAR || op == AJ_EM_ENTRAR || op == AJ_PX_ENTRAR)) {
    int con = op == AJ_JF_ENTRAR ? jellyfin_conectado() : op == AJ_EM_ENTRAR ? emby_conectado() : plex_conectado();
    if (con) { triSheetModo = 3; triSheetOp = op; triSheetFoco = 0; }
  }
}
int ajustes_iniciar(void) {
  ajEpgMemoriaAplicar();
  pediuRelogio = 0;
#ifdef NV_ANDROID
  extplayer_atualizar_apps();   // app instalado com o Nuvio aberto
#endif
  ppReconciliar();
  pfEntrada();
  tourDescartar();   // o Sense completo reabre os Ajustes por baixo: a pagina antiga cobriria o destino
  ajMovReiniciar();screenReveal=0;screenRoute=-1;navigationBackFocus=0;
  faRetornarFolha = 0; faAddonEditar[0] = 0; ajFalhaEspelhar(); ajLegendaEspelhar(); ajIptvEspelhar();
  farolGostoEspelhar();
  uxVeioBusca = uxAbrirOp >= 0;
  montarTela();
  conferirTela();
  // ANTES de conferir: e rotulosDeIdioma quem preenche nLingua.
  rotulosDeIdioma();
  conferirPadroes();
  ajFonteInterfaceAplicar();
  // #149: aqui havia `valor[AJ_ENVIO_AUTO] = 1` (desligado), o padrao do envio
  // automatico escrito fora do vetor porque o vetor estava sete casas curto. Mesmo
  // defeito do bloco abaixo: esta funcao roda a cada abertura da tela, depois
  // do arquivo lido, e o "arquivo, lido depois, sobrescreve" do comentario nao
  // acontecia — ligar o envio durava ate a proxima visita aos Ajustes. O
  // padrao mora no vetor agora, conferido pelo _Static_assert dele.
  //
  // BUG (#82/#86, 1.3.9 e 1.3.10): havia aqui um bloco Samsung escrevendo
  // AJ_DET_TRAILER_AUTO = AJ_HERO_TRAILER = 1 (desligado) como "padrao de
  // fabrica". So que ajustes_iniciar() roda TODA VEZ que a tela de Ajustes
  // abre (app.c, TELA_AJUSTES), depois de ajustes_dir() ja ter lido o
  // arquivo — e nada o relê. Quem ligava o trailer, saia e voltava
  // encontrava os dois desligados de novo, e a proxima gravacao levava o
  // desligado ao disco: e o "the settings aren't retained" do rawldon. O
  // padrao de fabrica e o valor[] posicional (1 = desligado nas duas
  // linhas), e quem veio da 1.3.9 com o autoplay nascido ligado recebe o
  // reset unico em ajustes_dir() (marca trailer-1310.txt).
  ajIptvLimparForm(); iptvTipoPagina=0; memset(&iptvAlvo,0,sizeof iptvAlvo);
  if (teclado_aberto()) { SDL_Event esc = { .type = SDL_KEYDOWN }; esc.key.keysym.sym = SDLK_ESCAPE; teclado_evento(&esc); }
  teclado_esquecer(); teclado_resultado(); stCampo = -1;
  scrollY = 0.0f; velY = 0.0f; sair = 0; sairArmado = 0;
#ifdef NV_TOUCH_UI
  ajToqueLimpar(); ajToqueCamada(); memset(ajToqueOffset, 0, sizeof ajToqueOffset);
#endif
  // Reabre na categoria em que estava, com o foco no indice (ver focoIndice).
  if (secAtual < 0 || secAtual >= nSecoes) secAtual = 0;
  focoIndice = 1; uxChipAv = 0; uxTopo = -1;
  triIniciar();
  focarSecao(secAtual);
  uxTopo = -1; uxCabLayout = 0;
  // "Experimentar a cor viva" (cartao de novidades): abre em Aparencia com o
  // foco JA na linha da cor, e nao no indice — quem apertou o botao quer
  // trocar a cor, nao achar onde ela mora.
  if (abrirNaCor) { abrirNaCor = 0; focarOpcao(AJ_TEMA); }
  if (abrirNaFonte) { abrirNaFonte = 0; focarOpcao(AJ_FONTE_UI); }
  if (abrirNaTv) { abrirNaTv = 0; if (SEC_TV < nSecoes) { triFocarSecao(SEC_TV); triEntrar(SEC_TV); } }
  if (abrirFileiras) {
    abrirFileiras = 0; focarOpcao(AJ_FIL_ORDEM);
    fil_normalizar(); filAberta = 1; filFoco = filCampo = filPegou = filTopo = 0;
  }
  // Os dois atalhos do cartao da 1.6.0: o layout da home (dentro do grupo
  // "Layout da Home", que focarOpcao abre) e a Interface de vidro.
  if (abrirNoLayout) { abrirNoLayout = 0; focarOpcao(AJ_HOME_LAYOUT); }
  if (abrirNoVidro) { abrirNoVidro = 0; focarOpcao(AJ_VIDRO); }
  if (abrirNoTrakt) { abrirNoTrakt = 0; focarOpcao(AJ_TRAKT); }
  if (abrirNoGosto) { abrirNoGosto = 0; focarOpcao(AJ_FAROL_RECOMENDAR); }
  if (abrirNaPermissao) { abrirNaPermissao = 0; focarOpcao(AJ_FAROL_LLM_SO_ESTA_TV); }
  // #202: o OK da explicacao de espera na ilha do player cai na linha que manda
  // nela, dentro de Fontes e addons > Escolha da fonte.
  if (abrirNaEspera) { abrirNaEspera = 0; focarOpcao(AJ_FONTE_PRAZO); }
  // "Abrir o guia" do cartao da 1.8.0: a linha do guia em Sobre e ajuda e o
  // guia aberto por cima dela (Voltar devolve ao cartao).
  guiaFechar();
  // Perfil infantil travado: so o foco na linha, o guia nao abre sobre PF_BLOQUEIO.
  if (abrirNoGuia) {
    int daNov = guiaDaNovidades;
    abrirNoGuia = 0; guiaDaNovidades = 0;
    focarOpcao(AJ_GUIA);
    if (!pfBloqueado()) guiaAbrir(daNov);
  }
  { int openOp = uxAbrirOp, openSub = uxAbrirSubacao;
    uxAbrirOp = -1; uxAbrirSubacao = 0;
    uxCancelar(); uxAviso[0] = 0; uxRetornarOp = -1;
    if (openOp >= 0) ajAbrirPedido(openOp, openSub);
  }
  if (uxVoltarOp >= 0) { int op = uxVoltarOp; uxAbrirSubacao = 0; uxVoltarOp = -1; focarOpcao(op); }
  filAberta = 0; filFoco = 0; filCampo = 0; filPegou = 0; filTopo = 0;
  emEdicao = 0;
  fil_confirmar_limite();   // rajada de uma visita anterior que nao fechou
  valor[AJ_FIL_LIMITE] = fil_limite_gravado();
  // Tambem aqui, e nao so em ajustes_dir: sem arquivo de ajustes aquele caminho
  // volta cedo e os rotulos ficariam vazios na primeira abertura da tela.
  rotulosDeIdioma();
  byokEditorFechar();
  byokEspelhar();
  if (abrirNoByok) { abrirNoByok = 0; byokExecutarAtalho(); }
  return 1;
}
static int fileirasBusca;  // network cycle owed; run once when Settings closes
static void pgLiberar(void);
void ajustes_encerrar(void) {
  debFolhaFechar();
  if (clAberta()) clFechar();
  if (eqModalAberta()) eqModalFechar();
#ifndef NV_ANDROID
  // A later Settings editor must not inherit a cancelled font-URL prompt.
  ajFonteUrlOp = 0;
#endif
  // Save file-backed and scalar preferences when leaving Settings as well as
  // during periodic sync; no editor-specific cloud hook is required.
  if (sessao_logada()) sync_iniciar();
  ajIptvLimparForm(); byokEditorFechar(); teclado_esquecer();
  // One network cycle for all row changes made in this visit (low-end TVs).
  if (fileirasBusca) { fileirasBusca = 0; desc_repetir(); }
  ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1;
  pediuRelogio = 0; faRetornarFolha = 0; pfSaida(); uxCancelar(); uxRetornarOp = -1; guiaFechar(); ajlog_vazar_tudo();
  pgLiberar();
}
void ajustes_suspender(void){
  if(sessao_logada())sync_iniciar();
  ajIptvLimparForm();byokEditorFechar();teclado_esquecer();pfSaida();
}
void ajustes_retomar(void){sair=0;sairArmado=0;screenReveal=0;screenRoute=-1;pediuRelogio=0;}
int ajustes_quer_sair(void) {
  return sair;
}
int ajustes_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }

// Valor das linhas so de leitura. O espaco em disco NAO e um numero inventado:
// vem do cache de texturas, que e exatamente o que "imagens" consome no
// aparelho — um numero fixo aqui seria mentira e nunca mudaria.
// O ROTULO DA LINHA. Quase todos sao fixos (OPCOES[]); AJ_ATUALIZAR muda com
// o que se sabe: com versao nova e "Atualizar o aplicativo" (abre o cartao),
// sem ela e "Procurar atualização" (consulta agora).
// 2.0.3 (M2, estudo ajustes-ux): ROTULO EM LINGUAGEM COMUM. Onde o nome da
// linha era jargao ou marca ("Coincidencia por regex", "Background do hero"), a
// linha passa a dizer o que faz. O nome antigo continua em OPCOES[] e aparece
// no inspetor como "Nome tecnico", entra no indice da busca e nas trilhas do
// guia; nada no disco ou na conta depende do rotulo.
static const char *rotuloNovo(int op) {
  switch (op) {
    case AJ_HERO_PASTA_DETALHES: return "Detalhes da pasta no destaque";
    case AJ_FAROL: return FT_RESOLVER_NOME;
    case AJ_PULAR_CREDITOS: return "Pular os créditos sozinho";
    case AJ_PROXIMO_AUTO: return "Tocar o próximo episódio sozinho";
    case AJ_REACAO_CREDITOS: return "Perguntar o que achou no fim";
    case AJ_AJUSTES_DO_PRINCIPAL: return "Personalização igual ao perfil principal";
    case AJ_ADDONS_LIGADO: return "Ativar add-ons";
    case AJ_ADDONS: return "Gerenciar add-ons";
    case AJ_ADDONS_PRINCIPAL: return "Add-ons do perfil principal";
    case AJ_SRV_GUIADO: return "Configurar um servidor";
    case AJ_JF_ENTRAR: return "Jellyfin";
    case AJ_EM_ENTRAR: return "Emby";
    case AJ_PX_ENTRAR: return "Plex";
    case AJ_DEBRID_LIGADO: return "Usar Debrid";
    case AJ_DEBRID_RD: return "Real-Debrid";
    case AJ_DEBRID_TB: return "TorBox";
    case AJ_DEBRID_PM: return "Premiumize";
    case AJ_DEBRID_AD: return "AllDebrid";
    case AJ_BUSCA_NUVIO: return "Catálogo do Nuvio na busca";
    case AJ_BUSCA_ORIGEM: return "Fonte nos resultados da busca";
    case AJ_JF_LIGADO: return "Servidores pessoais (beta)";
    case AJ_NT_ORDEM: return "Ordem das notas no título";
    case AJ_HIST_CONTA: return "Histórico na conta Nuvio";
    case AJ_FONTE_HDR: return "Dolby Vision e HDR";
    case AJ_ATMOS: return "Preferir som Dolby Atmos";
    case AJ_FONTE_MANUAL: return "Escolher a fonte você mesmo";
    case AJ_FONTE_PRIORIDADE: return "O que o Nuvio prioriza";
    case AJ_FONTE_PRAZO: return "Quanto espera pelos add-ons";
    case AJ_TAM_MAX: return "Tamanho máximo do arquivo";
    case AJ_TAM_MIN: return "Tamanho mínimo do arquivo";
    case AJ_PLR_CLASSIF: return "Classificação no player";
    case AJ_SAIDA_PLAYER: return "Ao sair no meio do filme";
    case AJ_FONTE_REGEX: return "Filtrar fontes pelo nome";
    case AJ_FONTE_REGEX_PADRAO: return "Padrão do filtro";
    case AJ_FONTE_REGEX_MODELO: return "Modelo pronto do filtro";
    case AJ_DTS_AC3: return "Converter DTS para a TV ouvir";
    case AJ_ANDROID_ESTEREO: return "Downmix estéreo Android";
    case AJ_CACHE_SEEK: return "Guardar o trecho baixado no disco";
    case AJ_LEG_FORCADA: return "Legenda forçada automática";
    case AJ_LEG_EVITAR_SDH: return "Evitar legendas SDH";
    case AJ_LEG_TEMPORARIA: return "Legenda ao silenciar ou voltar";
    case AJ_TRAD_FLUXO: return "Quanto traduzir";
    case AJ_LEG_ASS_PESO: return "Legenda ASS com estilo";
    case AJ_ABRIR_TOCANDO: return "Abrir tocando";
    case AJ_TMDB_IDIOMA: return "Idioma dos dados do título";
    case AJ_HERO_FUNDO: return "Imagem de fundo do destaque";
    case AJ_VIDRO: return layout_tv_ativo() ? "Material da interface" : NULL;
    case AJ_GRAD_CLASSICO: return "Realce antigo no cartaz em foco";
    case AJ_LARGURA_DP: return "Largura do cartaz";
    case AJ_RAIO_DP: return "Cantos do cartaz";
    case AJ_TMDB_LIGADO: return "Dados do TMDB";
    case AJ_MDB_LIGADO: return "Notas do MDBList";
    case AJ_STALKER_PORTAL: return "Portal com MAC (Stalker)";
    case AJ_LIVETV_PROXY: return "Repassar o canal pelo app (proxy)";
    case AJ_TIMESHIFT_LOCAL: return "Pausar e voltar a TV ao vivo";
    case AJ_LIVETV_MODO: return "Modo do player dos canais";
    case AJ_ESPACO: return "Imagens guardadas na memória";
    case AJ_NOTAS_HOME: return "Nota do IMDb nos cartazes";
    case AJ_SUFIXO_TIPO: return "Filme ou série no nome da fileira";
    case AJ_NOME_ADDON: return "Nome do add-on na fileira";
    default: return NULL;
  }
}
static const char *rotuloOpcao(int op) {
  if(op==AJ_IPTV_ACOES)return iptvAlvo.nome;
  if(op==AJ_IPTV_CANCELAR && !iptvForm.nova)return "Voltar";
  if (op == AJ_FALHA_ADDON_LIMITE && faAddonEditar[0]) return faAddonTitulo;
  if (op == AJ_ATUALIZAR && !atualizacao_nova()[0]) return "Procurar atualização";
  if (rotuloNovo(op)) return rotuloNovo(op);
  return OPCOES[op].rotulo;
}
// O nome de antes (OPCOES[]), so quando a linha ganhou um rotulo novo.
static const char *rotuloTecnico(int op) {
  return op >= 0 && op < AJ_N && rotuloNovo(op) ? OPCOES[op].rotulo : NULL;
}
// A trilha do guia ainda diz o nome antigo de algumas linhas: troca pelo novo.
static const char *rotuloAtualDoAntigo(const char *s) {
  int k;
  for (k = 0; k < AJ_N; k++) if (rotuloNovo(k) && !strcmp(OPCOES[k].rotulo, s)) return rotuloNovo(k);
  return s;
}

// SERVIDORES PESSOAIS (jellyfin.h). Texto das linhas: so dado de exibicao
// (host sem esquema, nome do usuario, codigo do Quick Connect); token e senha
// nunca chegam aqui. A falha vem como codigo e e traduzida aqui.
static char jfUsuario[128];   // entre o teclado do usuario e o da senha
static const char *jfTexto(int op) {
  static char buf[192];
  char det[160];
  JfEstado e;
  if (!jellyfin_disponivel()) return i18n("Indisponível nesta plataforma");
  e = jellyfin_estado(det, sizeof det);
  if (op == AJ_JF_SERVIDOR) {
    const char *s = jellyfin_servidor_curto();
    if (e == JF_EST_VERIFICANDO) return i18n("Conferindo o servidor…");
    if (e == JF_EST_ERRO && jellyfin_ultimo_erro() == JF_ERR_FORMATO) return i18n("Não é um servidor Jellyfin");
    if (e == JF_EST_ERRO && jellyfin_ultimo_erro() == JF_ERR_ENTRADA) return i18n("Falhou");
    if (e == JF_EST_ERRO && jellyfin_ultimo_erro() == JF_ERR_REDE && !s[0])
      return i18n("O servidor não respondeu dentro do prazo.");
    return s[0] ? s : i18n("Não configurado");
  }
  if (op == AJ_JF_ENTRAR) {
    if (triSrvTesteOp == AJ_JF_ENTRAR && triSrvTestePerfil == perfis_ativo()) {
      if (triSrvTesteRes == 1) return i18n("Testando…");
      if (triSrvTesteRes == 2) return i18n("Conexão OK");
      if (triSrvTesteRes == 3) return i18n("Falhou");
    }
    switch (e) {
      case JF_EST_CONECTADO:
        snprintf(buf, sizeof buf, i18n("Conectado: %s"), jellyfin_usuario());
        return buf;
      case JF_EST_QC_CODIGO:
        snprintf(buf, sizeof buf, i18n("Código %s · aprove no Quick Connect"), det);
        return buf;
      case JF_EST_ENTRANDO: return i18n("Entrando…");
      case JF_EST_EXPIROU: return i18n("expirou — reconectar");
      case JF_EST_ERRO:
        switch (jellyfin_ultimo_erro()) {
          case JF_ERR_AUTH: return i18n("Usuário ou senha incorretos");
          case JF_ERR_EXPIRADO: return i18n("o código expirou — OK pede outro");
          case JF_ERR_REDE: return i18n("O servidor não respondeu dentro do prazo.");
          default: return i18n("Falhou");
        }
      case JF_EST_SERVIDOR_OK: return det[0] ? (snprintf(buf, sizeof buf, "%s", det), buf) : "";
      default: return i18n("Não configurado");
    }
  }
  if (op == AJ_JF_SAIR)
    return sairArmado == op ? i18n("OK de novo para sair") : e == JF_EST_CONECTADO ? i18n("Conectado") : "";
  return "";
}
static void jfAtivar(int op) {
  JfEstado e;
  if (!ajustes_jellyfin_ligado()) return;
  e = jellyfin_estado(NULL, 0);
  if (op == AJ_JF_SERVIDOR) {
    stCampo = op;
    teclado_contexto("Jellyfin");
    teclado_abrir_com("Endereço do Jellyfin",
                      "IP e porta do servidor, como 192.168.1.5:8096, ou o endereço com https://",
                      120, JF_ALFA_URL, jellyfin_servidor_curto()[0] ? jellyfin_servidor_curto() : NULL);
    return;
  }
  if (op == AJ_JF_SAIR) { servidores_sair(1); desc_repetir_silencioso(); return; }
  if (op != AJ_JF_ENTRAR) return;
  if (e == JF_EST_QC_CODIGO || e == JF_EST_ENTRANDO) { jellyfin_cancelar_entrada(); return; }
  if (e == JF_EST_CONECTADO) { jellyfin_recarregar_bibliotecas(); vertudo_servidores(NULL); return; }
  if (e == JF_EST_SEM_SERVIDOR || e == JF_EST_VERIFICANDO) return;
  // Quick Connect when the server allows it: nothing is typed on the TV.
  if (jellyfin_qc_permitido() == 1 && jellyfin_entrar_quick_connect()) return;
  stCampo = AJ_JF_ENTRAR;
  jfUsuario[0] = 0;
  teclado_contexto("Jellyfin");
  teclado_abrir_com("Usuário do Jellyfin", "", 64, XT_ALFA_CONTA, NULL);
}

// EMBY: o mesmo desenho do Jellyfin, sem Quick Connect (so usuario e senha).
static const char *emTexto(int op) {
  static char buf[192];
  char det[160];
  JfEstado e;
  if (!jellyfin_disponivel()) return i18n("Indisponível nesta plataforma");
  e = emby_estado(det, sizeof det);
  if (op == AJ_EM_SERVIDOR) {
    const char *s = emby_servidor_curto();
    if (e == JF_EST_VERIFICANDO) return i18n("Conferindo o servidor…");
    if (e == JF_EST_ERRO && emby_ultimo_erro() == JF_ERR_FORMATO) return i18n("Não é um servidor Emby");
    if (e == JF_EST_ERRO && emby_ultimo_erro() == JF_ERR_ENTRADA) return i18n("Falhou");
    if (e == JF_EST_ERRO && emby_ultimo_erro() == JF_ERR_REDE && !s[0])
      return i18n("O servidor não respondeu dentro do prazo.");
    return s[0] ? s : i18n("Não configurado");
  }
  if (op == AJ_EM_ENTRAR) {
    if (triSrvTesteOp == AJ_EM_ENTRAR && triSrvTestePerfil == perfis_ativo()) {
      if (triSrvTesteRes == 1) return i18n("Testando…");
      if (triSrvTesteRes == 2) return i18n("Conexão OK");
      if (triSrvTesteRes == 3) return i18n("Falhou");
    }
    switch (e) {
      case JF_EST_CONECTADO:
        snprintf(buf, sizeof buf, i18n("Conectado: %s"), emby_usuario());
        return buf;
      case JF_EST_ENTRANDO: return i18n("Entrando…");
      case JF_EST_EXPIROU: return i18n("expirou — reconectar");
      case JF_EST_ERRO:
        switch (emby_ultimo_erro()) {
          case JF_ERR_AUTH: return i18n("Usuário ou senha incorretos");
          case JF_ERR_REDE: return i18n("O servidor não respondeu dentro do prazo.");
          default: return i18n("Falhou");
        }
      case JF_EST_SERVIDOR_OK: return det[0] ? (snprintf(buf, sizeof buf, "%s", det), buf) : "";
      default: return i18n("Não configurado");
    }
  }
  if (op == AJ_EM_SAIR)
    return sairArmado == op ? i18n("OK de novo para sair") : e == JF_EST_CONECTADO ? i18n("Conectado") : "";
  return "";
}
static void emAtivar(int op) {
  JfEstado e;
  if (!ajustes_jellyfin_ligado()) return;
  e = emby_estado(NULL, 0);
  if (op == AJ_EM_SERVIDOR) {
    stCampo = op;
    teclado_contexto("Emby");
    teclado_abrir_com("Endereço do Emby",
                      "IP e porta do servidor, como 192.168.1.5:8096, ou o endereço com https://",
                      120, JF_ALFA_URL, emby_servidor_curto()[0] ? emby_servidor_curto() : NULL);
    return;
  }
  if (op == AJ_EM_SAIR) { servidores_sair(2); desc_repetir_silencioso(); return; }
  if (op != AJ_EM_ENTRAR) return;
  if (e == JF_EST_ENTRANDO) { emby_cancelar_entrada(); return; }
  if (e == JF_EST_CONECTADO) { emby_recarregar_bibliotecas(); vertudo_servidores(NULL); return; }
  if (e == JF_EST_SEM_SERVIDOR || e == JF_EST_VERIFICANDO) return;
  stCampo = AJ_EM_ENTRAR;
  jfUsuario[0] = 0;
  teclado_contexto("Emby");
  teclado_abrir_com("Usuário do Emby", "", 64, XT_ALFA_CONTA, NULL);
}

int ajustes_celular_servidor(int tipo, const char *url, const char *pasta, const char *usuario, const char *senha) {
  if (pfTravado() || !url || !*url) return 0;
  if (tipo == 1 || tipo == 2) {
    char s[256];
    int ok;
    if (!ajustes_jellyfin_ligado()) return 0;
    ok = tipo == 2 ? emby_definir_servidor(url) : jellyfin_definir_servidor(url);
    if (!ok) return 0;
    if (usuario && *usuario && senha && *senha) {
      snprintf(s, sizeof s, "%s", senha);
      ok = tipo == 2 ? emby_entrar_senha(usuario, s) : jellyfin_entrar_senha(usuario, s);
      compcofre_apagar(s, sizeof s);
    }
    return ok ? 1 : 0;
  }
  if (tipo == 3) {
    char atual[160] = "";
    int mesma;
    ajDvrSmbInfo(atual, sizeof atual, NULL, 0, NULL, 0, NULL);
    mesma = !strcmp(atual, url);
    // URL nova: usuario e senha antigos saem ANTES de o endereco mudar, para
    // nunca seguirem para o servidor novo.
    if (!mesma && (!ajDvrSmbDefinirCampo(2, "") || !ajDvrSmbDefinirCampo(3, ""))) return 0;
    if (!ajDvrSmbDefinirCampo(0, url)) return 0;
    // Campo vazio nao apaga o gravado da mesma URL; em URL nova vale o que veio.
    if (pasta && (*pasta || !mesma)) ajDvrSmbDefinirCampo(1, pasta);
    if (usuario && *usuario) ajDvrSmbDefinirCampo(2, usuario);
    if (senha && *senha) ajDvrSmbDefinirCampo(3, senha);
    return 1;
  }
  return 0;
}

// Vazio ou so espacos: pelo celular nao salva. Limpar e so na TV.
static int celVazio(const char *s) {
  while (*s && (unsigned char)*s <= ' ') s++;
  return !*s;
}

int ajustes_celular_chave_api(const char *id, const char *valor) {
  const char *v = valor ? valor : "";
  if (pfTravado() || !id || !*id || celVazio(v)) return 0;
  if (!strcmp(id, "gemini")) { geminiDefinir(v); return 1; }
  if (!strcmp(id, "rpdb")) { pstDefinir(AJ_POSTER_CHAVE, v); return 1; }
  if (!strcmp(id, "sp_url")) { pstDefinir(AJ_POSTER_INST, v); return 1; }
  if (!strcmp(id, "sp_token")) { pstDefinir(AJ_POSTER_TOKEN, v); return 1; }
  if (!strcmp(id, "sp_params")) { pstDefinir(AJ_POSTER_EXTRA, v); return 1; }
  if (!strcmp(id, "fanart")) { fanartDefinir(v); return 1; }
  if (!strcmp(id, "animeskip")) { animeskipDefinir(v); return 1; }
  if (!strcmp(id, "introdb")) {
    introcontrib_definir_introdb_local(v);
    introcontrib_introdb_testar();
    return 1;
  }
  if (!strcmp(id, "seekr")) {
    seekrDefinir(v);
    atomic_store_explicit(&skTeste, 0, memory_order_release);
    return 1;
  }
  if (!strcmp(id, "openseek_url")) return openseek_definir_endereco(v) ? 1 : 0;
  if (!strcmp(id, "openseek_codigo")) return openseek_parear(v) ? 1 : 0;
  return 0;
}

int ajustes_celular_link(const char *id, const char *url) {
  const char *u = url ? url : "";
  // O "Servidor Nuvio" (nuvio_url) nao entra aqui de proposito: o app manda o
  // token da conta para esse endereco, entao ele so muda na TV.
  if (pfTravado() || !id || !*id || celVazio(u)) return 0;
  if (!strcmp(id, "fonte_ttf")) {
#ifndef NV_ANDROID
    return u[0] && legfontes_pedir_url(0, u) ? 1 : 0;
#else
    return 0;
#endif
  }
  if (!strcmp(id, "kit_home")) { homekit_importar(u); return 1; }
  if (!strcmp(id, "selos")) { if (!u[0]) return 0; spAdicionar(u); return 1; }
  if (!strcmp(id, "curadoria")) return curadoria_definir_url(u) ? 1 : 0;
  if (!strcmp(id, "plugin_repo")) return u[0] && plugins_adicionar_repo(u) > 0 ? 1 : 0;
  if (!strcmp(id, "p2p")) return ajustes_definir_p2p_url(u) ? 1 : 0;
  return 0;
}

static void ffGruposDefinir(const char *texto);
int ajustes_celular_filtro(const char *id, const char *valor) {
  const char *v = valor ? valor : "";
  if (pfTravado() || !id || !*id || celVazio(v)) return 0;
  if (!strcmp(id, "regex")) {
    int ok = fonteregra_definir_regex(v);
    protegerLocais();
    return ok >= 0 ? 1 : 0;
  }
  if (!strcmp(id, "grupos")) { ffGruposDefinir(v); return 1; }
  return 0;
}

// QR DO LOGIN DOS SERVIDORES (F1): o mesmo cartao do Trakt. Quick Connect do
// Jellyfin: o codigo de 6 digitos e o QR da pagina do proprio servidor onde
// um app ja logado aprova. Plex: o PIN de 4 letras e o QR de plex.tv/link.
// URL longa demais para o qr.c (134 bytes) fica so com o codigo.
static void desenhaVinculo(const char *servico, const char *codigo,
                           const char *endereco, const char *falha, int esperando);
static int srvVinculoAtivo(void) {
  return jellyfin_disponivel() && (jellyfin_estado(NULL, 0) == JF_EST_QC_CODIGO || plex_estado(NULL, 0) == PX_EST_CODIGO);
}
static int srvVinculoDesenhar(void) {
  char det[160], url[600];
  if (!jellyfin_disponivel() || srvsetup_na_pagina()) return 0;   // o codigo ja esta na pagina
  if (jellyfin_estado(det, sizeof det) == JF_EST_QC_CODIGO && det[0]) {
    if (!jellyfin_qc_url(url, sizeof url) || strlen(url) > 134) url[0] = 0;
    desenhaVinculo("o Jellyfin", det, url, NULL, 1);
    return 1;
  }
  if (plex_estado(det, sizeof det) == PX_EST_CODIGO && det[0]) {
    desenhaVinculo("o Plex", det, "https://plex.tv/link", NULL, 1);
    return 1;
  }
  return 0;
}

// PLEX: sem teclado. A TV mostra o codigo de 4 letras e a pessoa o digita em
// plex.tv/link no celular; o token chega por polling.
static const char *pxTexto(int op) {
  static char buf[192];
  char det[160];
  PxEstado e;
  if (!plex_disponivel()) return i18n("Indisponível nesta plataforma");
  e = plex_estado(det, sizeof det);
  if (op == AJ_PX_SERVIDOR) {
    const char *s = plex_servidor_nome();
    if (e == PX_EST_ENTRANDO) return i18n("Entrando…");
    return s[0] && e == PX_EST_CONECTADO ? s : i18n("Não configurado");
  }
  if (op == AJ_PX_ENTRAR) {
    if (triSrvTesteOp == AJ_PX_ENTRAR && triSrvTestePerfil == perfis_ativo()) {
      if (triSrvTesteRes == 1) return i18n("Testando…");
      if (triSrvTesteRes == 2) return i18n("Conexão OK");
      if (triSrvTesteRes == 3) return i18n("Falhou");
    }
    switch (e) {
      case PX_EST_CONECTADO:
        snprintf(buf, sizeof buf, i18n("Conectado: %s"), plex_usuario()[0] ? plex_usuario() : plex_servidor_nome());
        return buf;
      case PX_EST_CODIGO:
        if (!det[0]) return i18n("Entrando…");
        snprintf(buf, sizeof buf, i18n("Código %s · digite em plex.tv/link"), det);
        return buf;
      case PX_EST_ENTRANDO: return i18n("Entrando…");
      case PX_EST_EXPIROU: return i18n("expirou — reconectar");
      case PX_EST_ERRO:
        switch (plex_ultimo_erro()) {
          case PX_ERR_EXPIRADO: return i18n("o código expirou — OK pede outro");
          case PX_ERR_SEM_SERVIDOR: return i18n("Nenhum servidor Plex nesta conta");
          case PX_ERR_REDE: return i18n("O servidor não respondeu dentro do prazo.");
          default: return i18n("Falhou");
        }
      default: return i18n("Não configurado");
    }
  }
  if (op == AJ_PX_SAIR)
    return sairArmado == op ? i18n("OK de novo para sair") : e == PX_EST_CONECTADO ? i18n("Conectado") : "";
  return "";
}
// Rotas de Sair / Trocar servidor Plex (fachadas unificadas de servidores.h / srvsetup.h).
static void ajServidoresSair(int srv) {
  servidores_sair(srv);
  desc_repetir_silencioso();
  if (srv == 1) uxNotificar("Sessão do Jellyfin encerrada.");
  else if (srv == 2) uxNotificar("Sessão do Emby encerrada.");
  else if (srv == 0) uxNotificar("Sessão do Plex encerrada.");
}
// Conectado, na pagina de servico: a tela dos servidores com este em foco (G6H3R).
static void ajServidorAbrir(int p) {
  int con = p == 0 ? plex_conectado() : p == 1 ? jellyfin_conectado() : emby_conectado();
  if (con && ajustes_pagina(NULL, NULL, NULL)) srvsetup_gerir(p); else srvsetup_abrir(p);
}
static void ajPlexServidorSelecionar(void) {
  srvsetup_abrir_servidor(0);
}
static void pxAtivar(int op) {
  PxEstado e;
  if (!ajustes_jellyfin_ligado()) return;
  e = plex_estado(NULL, 0);
  if (op == AJ_PX_SERVIDOR) { srvsetup_abrir_servidor(0); return; }
  if (op == AJ_PX_SAIR) { servidores_sair(0); desc_repetir_silencioso(); return; }
  if (op != AJ_PX_ENTRAR) return;
  if (e == PX_EST_CODIGO || e == PX_EST_ENTRANDO) { plex_cancelar_entrada(); return; }
  if (e == PX_EST_CONECTADO) { plex_recarregar_bibliotecas(); vertudo_servidores(NULL); return; }
  plex_entrar();
}

static const char *frResumo(int plugin);
static const char *frOrdemResumo(void);
static const char *faResumo(int provedores);
static const char *ffResumo(void);
static const char *frRegexTexto(void);
static const char *textoLeitura(int op) {
  size_t n;char *r=ajIptvRascunho(op,&n);
  if(r) {
    if(!r[0])return i18n("Não configurado");
    if(op==AJ_XTREAM_SENHA || op==AJ_STALKER_MAC)return "••••••";
    if(op==AJ_M3U_URL || op==AJ_M3U_EPG)return i18n("Salvo");
    return r;
  }
  if(op==AJ_IPTV_NOME)return ajIptvNome(iptv_conta_indice());
  static char buf[64];
  // MASCARADO, sempre. Esta tela e fotografada e colada em issue — foi assim
  // que chegou o relato do painel de Tracking. O portal sai sem esquema e o MAC
  // so com os dois ultimos octetos: o bastante para a pessoa reconhecer QUAL
  // cadastro esta ali, insuficiente para alguem usar o acesso dela.
  if (op == AJ_STALKER_PORTAL)
    return stalker_configurado() ? stalker_portal_curto() : i18n("Não configurado");
  if (op == AJ_STALKER_MAC)
    return stalker_configurado() ? stalker_mac_mascarado() : i18n("Não configurado");
  if (op == AJ_M3U_URL) return m3u_configurado() ? i18n("Salvo") : i18n("Não configurado");
  if (op == AJ_M3U_EPG) return m3u_epg()[0] ? i18n("Salvo") : i18n("Automática");
  if (op == AJ_XTREAM_SERVIDOR)
    return strcmp(xtream_servidor_curto(), "-") ? xtream_servidor_curto() : i18n("Não configurado");
  if (op == AJ_XTREAM_USUARIO)
    return strcmp(xtream_usuario(), "-") ? xtream_usuario() : i18n("Não configurado");
  if (op == AJ_XTREAM_SENHA)
    return strcmp(xtream_senha_mascarada(), "-") ? xtream_senha_mascarada() : i18n("Não configurado");
  if (op == AJ_XTREAM_CONTA) {
    // So o que a conta diz de si (status, vencimento, telas). Sem usuario:
    // a linha acima ja o mostra, e esta tela vai para foto de issue.
    static char bufConta[160];
    XtreamConta c;
    long long agora = (long long)time(NULL);
    if (!xtream_configurado()) return i18n("Não configurado");
    if (!xtream_conta(&c)) return i18n("abra o Guia para conferir");
    if (!c.auth) return i18n("recusada pelo servidor");
    { int a = xtream_conta_aviso(&c, agora);
      if (a == XA_EXPIRADA) return i18n("vencida");
      if (a == XA_DESATIVADA) return i18n("desativada pelo provedor");
      if (c.expira > 0) {
        time_t t = (time_t)c.expira;
        struct tm tmv; struct tm *m = localtime_r(&t, &tmv);
        char d[16];
        if (m) strftime(d, sizeof d, "%d/%m/%Y", m); else d[0]=0;
        if (c.maxConexoes > 0)
          snprintf(bufConta, sizeof bufConta, i18n("ativa até %s · %d de %d telas"), d, c.conexoes, c.maxConexoes);
        else snprintf(bufConta, sizeof bufConta, i18n("ativa até %s"), d);
      } else if (c.maxConexoes > 0)
        snprintf(bufConta, sizeof bufConta, i18n("ativa · %d de %d telas"), c.conexoes, c.maxConexoes);
      else snprintf(bufConta, sizeof bufConta, "%s", i18n("ativa"));
      return bufConta; }
  }
  if (op == AJ_FANART_CHAVE) return fanartMascarada();
  if (op == AJ_ANIMESKIP_ID) return animeskipMascarado();
  if (op == AJ_INTRODB_CHAVE) {
    static char m[64];
    const char *base = introcontrib_introdb_mascarada();
    int st = introcontrib_introdb_verificacao();
    if (!base) return i18n("Não configurado");
    snprintf(m, sizeof m, st == ICV_NAO_TESTADA ? "%s%s" : "%s · %s", base,
             st == ICV_TESTANDO ? i18n("carregando") :
             st == ICV_VALIDA ? i18n("chave válida") :
             st == ICV_INVALIDA ? i18n("chave recusada") :
             st == ICV_SEM_RESPOSTA ? i18n("sem resposta") : "");
    return m;
  }
  if (op == AJ_ANISKIP_CONTRIB_ID) {
    const char *m = introcontrib_aniskip_mascarado();
    return m ? m : i18n("Não configurado");
  }
  if (op == AJ_PERDI_CHAVE) return geminiMascarada();
  if (op == AJ_SENSE_BYOK_CHAVE) {
    SenseByokProvedor p = (SenseByokProvedor)valor[AJ_SENSE_BYOK_PROVEDOR];
    if (p <= SENSE_BYOK_SERVIDOR || p >= SENSE_BYOK_N) return i18n(FT_SENSE_BYOK_SERVIDOR);
    if (sensebyok_tem_chave && sensebyok_tem_chave(p))
      return sensebyok_mascara ? sensebyok_mascara(p) : "••••••••••••";
    return i18n("Não configurado");
  }
  if (op == AJ_SENSE_BYOK_APAGAR) {
    SenseByokProvedor p = (SenseByokProvedor)valor[AJ_SENSE_BYOK_PROVEDOR];
    if (sairArmado == AJ_SENSE_BYOK_APAGAR) return i18n("OK de novo para remover");
    if (p > SENSE_BYOK_SERVIDOR && p < SENSE_BYOK_N &&
        sensebyok_tem_chave && sensebyok_tem_chave(p))
      return "";
    return i18n("Não configurado");
  }
  if (op == AJ_SEEKR_CHAVE) return seekrMascarada();
  if (op == AJ_SEEKR_TESTAR) return skTesteTexto();
  if (op >= AJ_OPENSEEK_SERVIDOR && op <= AJ_OPENSEEK_ULT) return openseekTexto(op);
  if (op == AJ_SELOS_PACOTE_ADD) return spAddTexto();
  if (op == AJ_URL_M3U_ADD || op == AJ_URL_XMLTV_ADD) return urlAddTexto();
  if (op == AJ_URL_REM) return valor[AJ_URL_LISTA] > 0 ? i18n("OK remove") : i18n("nenhuma lista escolhida");
  if (op == AJ_SELOS_PACOTE_REM) {
    int a = selospacote_ativo();
    if (a < 0) return i18n("nenhum pacote escolhido");
    return selospacote_da_tv(a) ? i18n("OK remove") : i18n("só na conta, no Nuvio web");
  }
  if (op == AJ_PERFIL_EDITAR) {
    // static: o texto devolvido e lido DEPOIS do return (era endereco de
    // variavel local, -Wreturn-stack-address).
    static RecPerfil pf;
    recomenda_perfil(&pf);
    return pf.apelido[0] ? pf.apelido : i18n("Não configurado");
  }
  if (op == AJ_FALHA_PROVEDOR_ORDEM || op == AJ_FALHA_ADDON_ORDEM) return faResumo(op == AJ_FALHA_PROVEDOR_ORDEM);
  if (op == AJ_FILTROS_FONTES) return ffResumo();
  if (op == AJ_FONTE_ORDEM) return frOrdemResumo();
  if (op == AJ_FONTE_ADDONS_PERM) return frResumo(0);
  if (op == AJ_FONTE_PLUGINS_PERM) return frResumo(1);
  if (op == AJ_FONTE_REGEX_PADRAO) return frRegexTexto();
  if (op == AJ_P2P_URL) return p2pEndereco[0] ? p2pEndereco
                             : p2pmotor_disponivel() ? i18n("Nesta TV") : i18n("Não configurado");
  if (op >= AJ_JF_SERVIDOR && op <= AJ_JF_SAIR) return jfTexto(op);
  if (op >= AJ_EM_SERVIDOR && op <= AJ_EM_SAIR) return emTexto(op);
  if (op >= AJ_PX_ENTRAR && op <= AJ_PX_SAIR) return pxTexto(op);
  if (op == AJ_CURADORIA_URL) return curadoria_url()[0] ? curadoria_url() : i18n("Não configurado");
  if (op == AJ_KIT_HOME) {
    const char *e = homekit_estado_texto();
    if (e) return i18n(e);
    return homekit_tem() ? homekit_nome() : i18n("Não configurado");
  }
  if (op == AJ_NUVIO_BACKEND_URL) {
    static char recUrl[400];
    return nvbackend_url_personalizada(recUrl, sizeof recUrl) ? recUrl : i18n("Padrão do aplicativo");
  }
  if (op == AJ_P2P_TESTAR) return p2pTesteTexto();
  if (op >= AJ_POSTER_INST && op <= AJ_POSTER_TESTAR) return pstTexto(op);
  if (op >= AJ_DVR_SMB_HOST && op <= AJ_DVR_SMB_TESTAR) return dvrSmbTexto(op);
  if (debIdx(op) >= 0) return debValor(op);
  if (debTesteServico(op) >= 0) return adTesteTexto(debTesteServico(op));
  if (op == AJ_ENVIAR_LOG) {
    static char b[48];
    AvisosEnvio env;
    switch (avisos_envio_info(&env)) {
      case 1:  return i18n("enviando…");
      case 2:
        // O codigo fica na linha ate a sessao acabar (mockup quadro 9).
        if (env.codigo[0]) { snprintf(b, sizeof b, i18n("enviado · %s"), env.codigo); return b; }
        return i18n("enviado. Obrigado.");
      case 3:  return i18n("não foi possível enviar");
      default: return i18n("OK envia");
    }
  }
  if (op == AJ_VER_REGISTRO)
#ifdef NV_ANDROID
    return i18n("ou botão Info");
#else
    return i18n("ou botão vermelho");
#endif
  if (op == AJ_ATUALIZAR && !atualizacao_nova()[0]) {
    // "Procurar atualização": a resposta da ultima consulta (a automatica
    // tambem conta — ela e tao verdadeira quanto a pedida).
    // CURTA aqui (a frase inteira nao cabe ao lado do rotulo); a frase
    // completa vai na ajuda, em efeitoOpcao.
    switch (atualizacao_busca()) {
      case ATUALIZACAO_BUSCA_PROCURANDO: return i18n("Procurando…");
      case ATUALIZACAO_BUSCA_EM_DIA:
        snprintf(buf, sizeof buf, i18n("Em dia (%s)"), AJ_VERSAO);
        return buf;
      case ATUALIZACAO_BUSCA_ERRO: return i18n("Sem resposta");
      default: return i18n("OK procura");
    }
  }
  if (op == AJ_VERSAO_I) {
    // Com release mais nova no GitHub, a linha diz as duas.
    if (atualizacao_nova()[0]) {
      snprintf(buf, sizeof buf, i18n("%s · nova: %s"), AJ_VERSAO, atualizacao_nova());
      return buf;
    }
    return AJ_VERSAO;
  }
  if (op == AJ_PERFIL_ATIVO) {
    static char bufp[80];
    int i;
    for (i = 0; i < perfis_n(); i++)
      if (perfis_item(i)->indice == perfis_ativo()) return perfis_item(i)->nome;
    // Sem lista de perfis, dizer "Perfil 1" e mais honesto que deixar vazio: e
    // literalmente o que o app esta usando em p_profile_id.
    snprintf(bufp, sizeof bufp, i18n("Perfil %d"), perfis_ativo());
    return bufp;
  }
  // TODO VALOR DAQUI VAI PARA A TELA, ENTAO TODO VALOR PASSA POR i18n().
  //
  // Estes voltavam CRUS e a varredura nao os via: ela olha o literal entregue a
  // uma funcao de DESENHO, e aqui o literal e devolvido por um `return` — quem
  // desenha recebe um `const char *` e nao tem como saber de onde veio. Doze
  // literais atravessaram assim, e o relator do #23 os leu na TV em ingles:
  // "conectado" e "conectar" nas linhas do Trakt e do Simkl.
  //
  // Regra para quem editar esta funcao: se o texto aparece na lista de Ajustes,
  // ele e interface. Nao ha valor "tecnico demais para traduzir" aqui.
  if (op == AJ_SYNC) {
    switch (sync_estado()) {
      case SYNC_RODANDO: return i18n("sincronizando…");
      case SYNC_FALHOU:  return i18n("falhou");
      case SYNC_PRONTO:  return sync_resumo();
      default:           return sessao_logada() ? i18n("aguardando") : i18n("sem conta");
    }
  }
  if (op == AJ_TRAKT) {
    if (traktauth_aguardando()) return traktauth_erro();
    if (trakt_aguardando()) return i18n("Não foi possível agora. Tente novamente.");
    if (trakt_ativo()) return i18n("Sair da conta");
    switch (traktauth_estado()) {
      case TRA_LIGADO:     return i18n("Sair da conta");
      case TRA_PEDINDO:    return i18n("preparando…");
      case TRA_AGUARDANDO: return i18n("aguardando");
      case TRA_ERRO:       return i18n("falhou");
      case TRA_INVALIDO:   return i18n("expirou — reconectar");
      default:             return i18n("conectar");
    }
  }
  if (op == AJ_DISCORD) {
    if (!discord_disponivel()) return i18n("indisponível nesta versão");
    switch (discord_estado()) {
      case DIS_LIGADO:     return i18n("conectado — OK desconecta");
      case DIS_PEDINDO:    return i18n("preparando…");
      case DIS_AGUARDANDO: return i18n("aguardando");
      case DIS_ERRO:       return i18n("falhou");
      case DIS_INVALIDO:   return i18n("expirou — reconectar");
      default:             return i18n("conectar");
    }
  }
  if (op == AJ_SIMKL) {
    if (simkl_aguardando()) return i18n("Não foi possível agora. Tente novamente.");
    if (simkl_ativo()) return i18n("Sair da conta");
    switch (simklauth_estado()) {
      case SMK_LIGADO:     return i18n("Sair da conta");
      case SMK_PEDINDO:    return i18n("preparando…");
      case SMK_AGUARDANDO: return i18n("aguardando");
      case SMK_ERRO:       return i18n("falhou");
      default:             return i18n("conectar");
    }
  }
  if (op == AJ_PLUGINS) {
    if (!plugins_disponivel()) return i18n("Indisponível nesta plataforma");
    if (!plugins_ligado()) return i18n("Desligado");
    snprintf(buf, sizeof buf, i18n("%d repositórios"), plugins_n_repos());
    return buf;
  }
  if (op == AJ_ADDONS) {
    int i, lig = 0, n = addons_n();
    for (i = 0; i < n; i++) if (addons_ativo(i)) lig++;
    if (n) snprintf(buf, sizeof buf, i18n("%d de %d"), lig, n);
    else snprintf(buf, sizeof buf, "%s", i18n("Nenhum add-on nesta conta."));
    return buf;
  }
  // Armada pelo primeiro OK, a linha diz o que o segundo faz. Em repouso nao
  // diz nada: o chevron ja e o "OK faz alguma coisa aqui".
  // Com o servidor da conta fora do ar, sair agora e ficar sem conta ate ele
  // voltar: o login fala com o mesmo servidor (#215 — a pessoa saiu para
  // "consertar" os addons sumidos e nao conseguiu entrar de novo). A linha
  // armada diz isso antes do segundo OK.
  if (op == AJ_SAIR)
    return sairArmado != op ? ""
         : sync_servidor_fora() ? i18n("Servidor da conta fora do ar: OK de novo sai mesmo assim")
         : i18n("OK de novo para sair");
  if (op == AJ_IPTV_REMOVER || op == AJ_STALKER_LIMPAR || op == AJ_XTREAM_LIMPAR || op == AJ_M3U_LIMPAR || op == AJ_KIT_HOME_REMOVER)
    return sairArmado == op ? i18n("OK de novo para remover") : "";
  if (op == AJ_MDB_CHAVE) {
    // A chave chega pela CONTA (sync.c -> extras_definir_chave) ou pelo
    // arquivo art/mdblist.txt. Mostra so o estado, nunca os caracteres — a
    // linha e de leitura justamente porque nao ha teclado nesta tela.
    return extras_mdblist_tem_chave() ? i18n("definida") : i18n("ausente");
  }
  if (op == AJ_HERO_CATALOGOS) return heroFonteRotulo();
  if (op == AJ_LIMPAR_CACHE) {
    static Uint32 measuredAt;
    static uint64_t measuredBytes;
    Uint32 now = SDL_GetTicks();
    int refresh = !measuredAt || now - measuredAt >= 1000;
    if (refresh) measuredAt = now;
#ifdef NV_ANDROID
    if (!nv_android_cache_estimate(&measuredBytes, refresh)) return "…";
#else
    if (refresh) measuredBytes = nv_android_cache_size_all();
#endif
    snprintf(buf, sizeof buf, "%.1f MB", measuredBytes / 1048576.0);
    idioma_decimal_texto(buf, ajustes_idioma());
    return buf;
  }
  if (op == AJ_ESPACO) {
    // CURTO O BASTANTE PARA CABER NA COLUNA: "201.0 MB em 209 imagens" era
    // cortado em "209..." na TV, e o numero que sobrava era o menos util. O
    // detalhe (orcamento, grafico, o que esta na tela) vai no painel da
    // direita, que tem espaco — ver desenhaPainelImagens.
    int itens = 0; long bytes = 0;
    tex_estatisticas(&itens, NULL, &bytes, NULL, NULL);
    snprintf(buf, sizeof buf, i18n("%.1f MB · %d imagens"), bytes / 1048576.0, itens);
    idioma_decimal_texto(buf, ajustes_idioma());
    return buf;
  }
  // ACAO SEM VALOR PROPRIO. Este `return` era o da memoria de imagens, e toda
  // acao que nao tinha ramo acima caia nele: "Ordenar e ativar fileiras"
  // mostrava "100.1 MB em 119..." na coluna do valor (foto do dono, 16/09).
  // Nem "Abrir": o chevron "›" da linha ja diz que o OK leva a algum lugar, e
  // a palavra repetida em toda acao so empurrava o rotulo para o corte.
  if (OPCOES[op].tipo == OP_ACAO) return "";
  return "";
}

// Uma opcao pode ficar INATIVA por causa de outra — o web esconde a linha
// (`model.layout.modernSidebar ? "" : renderToggleRow(...)`), mas esconder num
// D-pad muda a contagem de linhas embaixo do dedo do usuario a cada toque. Aqui
// ela continua no lugar, apagada e sem setas: a dependencia fica visivel em vez
// de a linha sumir.
static int inativa(int op) {
  if ((op > AJ_EXT_AUDIO && op <= AJ_EXT_AUDIO_AUTO) || op == AJ_EXT_AUDIO_COPIAS || op == AJ_EXT_AUDIO_ORDEM) return !ajustes_audio_externo();
  if (ajustes_fonte_prioridade() == 3 &&
      (op == AJ_FONTE_AUTO || op == AJ_FONTE_GRUPO || op == AJ_FONTE_GRUPO_SESSOES || op == AJ_LINK_REUSAR || op == AJ_LINK_PRAZO)) return 1;
  if (!lig(AJ_LEG_ESTILO_LIGADO) &&
      (ajLegendaPrincipal(op) || op == AJ_LEG1_RESTAURAR)) return 1;
  switch (op) {
    case AJ_AMPLIAR_UI: return !gpun_upscale_suportado() || !ampliarUiVale();
    case AJ_AMPLIACAO_ALGO: case AJ_AMPLIACAO_NITIDEZ:
      return !ampliarUiVale() || !ajustes_ampliar_app() || !gpun_ampliacao_ativa();
    case AJ_VIDRO_CONTORNO: return valor[AJ_VIDRO] == 1;
    case AJ_VIDRO_OPAC: case AJ_VIDRO_FOSCO: case AJ_VIDRO_QUALIDADE: return !lig(AJ_VIDRO);
    case AJ_RAIL:         return ajustes_rail_moderna();
    case AJ_MENU_TOPO:    return ajustes_home_layout() == HOME_LAYOUT_DINAMICA;
    case AJ_RAIL_BLUR:    return !ajustes_rail_moderna();
    case AJ_HERO_CATALOGOS: return !ajustes_hero_ligado();
    // O fundo em tela cheia e da Moderna: no Padrao o destaque e um banner e na
    // Dinamica ele e sempre de ponta a ponta e rola junto com as fileiras.
    case AJ_HERO_CHEIO:   return ajustes_home_layout() != HOME_LAYOUT_MODERNA;
    case AJ_EP_TAMANHO:   return ajustes_home_layout() != HOME_LAYOUT_MODERNA;
    // #162: o Descobrir do app web (navegar catalogos por tipo e genero) ainda
    // nao existe nesta TV — o "Explorar" daqui e outra tela. A escolha vem e
    // vai para a conta, mas aqui nao muda nada, e a linha tem de dizer isso.
    case AJ_DESCOBRIR:    return 1;
    // Comentarios do Trakt no painel de pausa: a linha fica apagada sem o painel.
    case AJ_PAUSA_COMENTARIOS: return !lig(AJ_PAUSA_OVERLAY);
    // TorBox burn-in: only with plan Pro and a TorBox key on this TV.
    case AJ_LEG_QUEIMAR: return !ajustes_tb_pro() || debrid_tb_disponivel() == 0;
    case AJ_PAUSA_NOTAS: return !lig(AJ_PAUSA_OVERLAY);
    case AJ_PAUSA_ELENCO: return !lig(AJ_PAUSA_OVERLAY);
    case AJ_PAUSA_AMBIENTE: return !lig(AJ_PAUSA_OVERLAY);
    // A posicao da fileira de formato so vale com a fileira ligada.
    case AJ_PLR_FORMATO_POS: case AJ_PLR_CODEC: return valor[AJ_PLR_FORMATO] == PLR_FMT_OFF;
    // Tela de descanso: o estilo depende de haver descanso; os titulos, de ele
    // ser a vitrine.
    case AJ_DESCANSO_ESTILO: return valor[AJ_ESMAECER] == 0;
    case AJ_DESCANSO_FONTE:  return valor[AJ_ESMAECER] == 0 || ajustes_descanso_estilo() != 0;
    case AJ_CW_OK: case AJ_CW_FONTE: case AJ_CW_PROXIMO:
    case AJ_CW_ESTILO: case AJ_CW_THUMB: case AJ_CW_FURTHEST:
    case AJ_CW_NAO_EXIBIDOS: case AJ_CW_ORDEM: case AJ_CW_CONCLUIDO: case AJ_CW_MINIMO: case AJ_CW_RETIDO_TAMBEM:
    case AJ_CW_RETOMAR_AUTO:
      return !ajustes_cw_ligado();
    case AJ_CW_BLUR_PROX: return !ajustes_cw_ligado() || !ajustes_cw_thumb_episodio();
    case AJ_EXPANDIR_ATRASO: return !ajustes_expandir_poster();
    case AJ_SEEKR_FITA: case AJ_SEEKR_AJUSTE: return !lig(AJ_SEEKR_LIGADO);
    case AJ_FONTE_GRUPO_SESSOES: return !lig(AJ_FONTE_GRUPO);
    case AJ_LINK_PRAZO: return !lig(AJ_LINK_REUSAR);
    case AJ_OPENSEEK_PAREAR: case AJ_OPENSEEK_ESTADO: return !previaOpenSeek() || !openseek_endereco()[0];
    case AJ_OPENSEEK_AJ_M30: case AJ_OPENSEEK_AJ_M5: case AJ_OPENSEEK_AJ_M1: case AJ_OPENSEEK_AJ_P1: case AJ_OPENSEEK_AJ_P5: case AJ_OPENSEEK_AJ_P30: case AJ_OPENSEEK_DESFAZER: case AJ_OPENSEEK_REJEITAR: {
      OpenSeekCompartInfo ci;
      return !previaOpenSeek() || !openseek_compart_info(&ci);
    }
    // Remover so vale para o pacote escolhido que foi posto nesta TV.
    case AJ_SOURCE_BADGE_POSITION: return !ajustes_fonte_texto_addon();
    case AJ_SELOS_PACOTE_REM: return selospacote_ativo() < 0 || !selospacote_da_tv(selospacote_ativo());
    case AJ_URL_REM: return valor[AJ_URL_LISTA] < 1;
    case AJ_TIMESHIFT_LOCAL: return !ajustes_livetv_proxy();
    case AJ_TELA_INICIAL:    return !ajustes_perfil_livetv(perfis_ativo());
    case AJ_PERFIL_LIVETV:   return perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo());
    case AJ_BITSTREAM_TRUEHD:
    case AJ_BITSTREAM_DTSHD:
    case AJ_BITSTREAM_EAC3:  return !lig(AJ_AUDIO_PASSTHROUGH);
    case AJ_DVR_SMB_ATIVO:   return !dvrSmbSuportado();
    case AJ_DVR_SMB_HOST: case AJ_DVR_SMB_SHARE: case AJ_DVR_SMB_USER:
    case AJ_DVR_SMB_PASS: case AJ_DVR_SMB_TESTAR:   return !dvrSmbSuportado() || !lig(AJ_DVR_SMB_ATIVO);
    case AJ_PECA_PAREAR: return !ajustes_peca();
    // Sem o relogio nao ha ilha para onde minimizar: sai para a pagina, como antes.
    case AJ_SAIDA_PLAYER: return !lig(AJ_RELOGIO);
    // So existe sessao para manter quando a saida vai para a ilha.
    case AJ_MANTER_VIDEO: return !ajustes_saida_player_home();
    case AJ_MANTER_PRAZO: return !ajustes_manter_video();
    // AJ_FONTE_PRAZO NAO DEPENDE DE NADA (#238). Era desligada com "Escolher a
    // fonte ao reproduzir", mas app.c (autoParcialPronto) ainda usa o prazo
    // quando ha fonte lembrada para o titulo, mesmo escolhendo a mao.
    case AJ_CACHE_SEEK:  return !cacheSeekExiste();
    // #334: so o motor embutido usa o limite; com servidor na rede quem guarda e ele.
    case AJ_P2P_LIMITE:  return !p2pmotor_disponivel() || p2pEndereco[0];
    // Nuvio Casa: procurar so faz sentido sem motor e sem endereco; ajudar, com motor.
    case AJ_CASA_USAR:   return !lig(AJ_P2P_LIGADO) || p2pmotor_disponivel() || p2pEndereco[0];
    case AJ_CASA_AJUDAR: return !lig(AJ_P2P_LIGADO) || !p2pmotor_disponivel();
    // #205: sem pendrive gravavel a linha fica cinza (a sonda e cacheada ~2 s
    // e nao cria nem apaga pasta no volume).
    case AJ_P2P_DESTINO: return !p2pmotor_disponivel() || p2pEndereco[0] || !p2pmotor_usb_presente();
    case AJ_DTS_AC3:     return !dtsConversaoExiste();
    case AJ_HDR10P_STRIP:
#ifdef NV_ANDROID
      return 0;   // o renderer Media3 desta TV filtra o HEVC diretamente
#else
      return !dtsConversaoExiste();
#endif
    case AJ_SENSE_BYOK_PROVEDOR:
      return perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo());
    case AJ_SENSE_BYOK_CHAVE:
      return perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo()) ||
             valor[AJ_SENSE_BYOK_PROVEDOR] == SENSE_BYOK_SERVIDOR;
    case AJ_SENSE_BYOK_APAGAR:
      return perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo()) ||
             valor[AJ_SENSE_BYOK_PROVEDOR] == SENSE_BYOK_SERVIDOR ||
             !(sensebyok_tem_chave &&
               sensebyok_tem_chave((SenseByokProvedor)valor[AJ_SENSE_BYOK_PROVEDOR]));
    // Som: na Samsung (.wgt) o trailer e sempre mudo (trailerfonte_com_som).
    // #509: UM ajuste para todo trailer; ativo sempre que algum trailer
    // automatico pode tocar (destaque, cartaz em foco ou pagina do titulo).
    case AJ_HERO_TRAILER_SOM:
      return !(lig(AJ_HERO_TRAILER) ||
               valor[AJ_FOCO_TRAILER] != AJ_TRAILER_CARTAZ_DESLIGADO ||
               lig(AJ_DET_TRAILER_AUTO)) ||
             !trailerfonte_com_som(trailerfonte_tizen());
    case AJ_HERO_TRAILER_ESPERA: return !lig(AJ_HERO_TRAILER);
    // AJ_FOCO_TRAILER nao depende mais de nada (tres modos, 08/10/2026): a
    // regra do cartaz em pe sem Expandir mora no modo No card (home.c).
    // AJ_ATUALIZAR NAO APAGA MAIS (01/10/2026): sem versao nova conhecida
    // ela vira "Procurar atualização" e consulta o GitHub na hora.
    case AJ_PROF_BORDA: case AJ_PROF_BRILHO: case AJ_PROF_COBERTURA:
    case AJ_PROF_POSTERS: case AJ_PROF_CW: case AJ_PROF_EPS:
    case AJ_PROF_ELENCO: case AJ_PROF_TRAILERS:
      return !ajustes_profundidade();
    // Integracoes: cada recurso depende do master da sua integracao, como o
    // `disabled: !enabled` das linhas do web.
    case AJ_TMDB_IDIOMA: case AJ_TMDB_ARTE: case AJ_TMDB_FICHA:
    case AJ_TMDB_DATAS: case AJ_TMDB_ELENCO: case AJ_TMDB_PROD:
    case AJ_TMDB_REDES: case AJ_TMDB_EPS: case AJ_TMDB_TRAILERS:
    case AJ_TMDB_MAIS: case AJ_TMDB_COL: case AJ_TMDB_CW:
      return !ajustes_tmdb_ligado();
    // A chave e so leitura (vem da conta): nunca apagada; o MDBList desligado
    // esta em Mais opcoes e as notas o religam (notaLigarPar).
    case AJ_MDB_CHAVE: return 0;
    case AJ_MDB_TRAKT: case AJ_MDB_IMDB: case AJ_MDB_TMDB:
    case AJ_MDB_LETTER: case AJ_MDB_TOMATES: case AJ_MDB_AUDIENCIA:
    case AJ_MDB_META: case AJ_MDB_MAL:
      return !ajustes_mdblist_ligado();
    // Linha do titulo: a nota que so o MDBList traz fica APAGADA sem a chave (ou
    // com o master desligado) — ligar nao faria aparecer nada, e a linha diz
    // por que (motivo abaixo). IMDb e Trakt funcionam sem chave.
    case AJ_NT_TOMATES: case AJ_NT_AUDIENCIA: case AJ_NT_META:
    case AJ_NT_METAUSER: case AJ_NT_TMDB: case AJ_NT_LETTER: case AJ_NT_MAL:
    case AJ_NT_EBERT: case AJ_NT_SCORE:
      return !extras_mdblist_tem_chave();
    // Cada campo so vale para o provedor dele; o teste, para qualquer um ligado.
    case AJ_POSTER_INST: case AJ_POSTER_TOKEN: case AJ_POSTER_EXTRA:
      return valor[AJ_POSTER_PROV] != PP_SPATIAL && valor[AJ_POSTER_PROV] != PP_POSTERSPLUS;
    case AJ_POSTER_CHAVE:  return valor[AJ_POSTER_PROV] != PP_RPDB;
    case AJ_POSTER_MODELO: return valor[AJ_POSTER_PROV] != PP_MODELO;
    case AJ_POSTER_TESTAR: return valor[AJ_POSTER_PROV] == PP_DESLIGADO;
    // Sem servico de posteres o cartaz ja e o do addon: nao ha o que escolher.
    case AJ_ADDON_POSTER:  return valor[AJ_POSTER_PROV] == PP_DESLIGADO;
    case AJ_TMDB_POSTER: case AJ_ADDON_LOGO: return !ajustes_tmdb_arte();
    case AJ_FAROL_RECOMENDAR: case AJ_FAROL_ZERAR:
      return perfil_ajustes_travados(perfis_ativo());
    case AJ_FAROL_LLM_SO_ESTA_TV:
      return perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo());
    case AJ_JF_SERVIDOR: case AJ_JF_ENTRAR: case AJ_JF_SAIR:
    case AJ_EM_SERVIDOR: case AJ_EM_ENTRAR: case AJ_EM_SAIR:
    case AJ_PX_ENTRAR: case AJ_PX_SERVIDOR: case AJ_PX_SAIR:
      return !lig(AJ_JF_LIGADO);
    default: return 0;
  }
}

// Acao NAO e leitura (tem o destaque de linha ativa), mas tambem NAO e mutavel
// (esquerda/direita nao fazem nada nela). As duas respostas sao diferentes de
// proposito, e e por isso que sao duas funcoes.
static int soLeitura(int op) { return OPCOES[op].tipo == OP_LEITURA; }
static int mutavel(int op)   { return OPCOES[op].tipo != OP_LEITURA &&
                                      OPCOES[op].tipo != OP_ACAO && !inativa(op); }

// "MAIS OPCOES" DA CATEGORIA (2.0.3): quantas avancadas ela tem neste build e,
// se `resumo`, os primeiros rotulos ("DTS, Dolby Vision em MKV, ..."), ja
// traduzidos, para a linha fechada dizer o que ha dentro.
static int visivelSemMais(int i);
// Um menu so com avancadas (as basicas dele nao existem nesta TV, ou nao ha).
static int maisMenuSo(int rot) {
  int j;
  for (j = rot + 1; j < AJ_N_TELA && TELA[j].tipo == IT_OPC; j++)
    if (!uxAvancadaTab[TELA[j].op] && visivelSemMais(j)) return 0;
  return 1;
}
// A linha "Mais opcoes" conta o que esta escondido NO MENU ABERTO: as avancadas
// dele, os grupos so de avancadas do submenu, ou os submenus so de avancadas da
// secao. Fora do Palco, na lista da secao, conta a secao inteira.
static int maisNoEscopo(int i) {
  int rot = i, j;
  while (rot > 0 && TELA[rot].tipo == IT_OPC) rot--;
  if (triSubmenu >= 0) return rot == triSubmenu;
  if (!r2Ativo()) return 1;
  if (triPai >= 0) return paiDoItem[i] == triPai && maisMenuSo(rot);
  if (paiDoItem[i] < 0) return maisMenuSo(rot);
  for (j = paiDoItem[i] + 1; j < AJ_N_TELA && (TELA[j].tipo == IT_ROT || TELA[j].tipo == IT_OPC) && paiDoItem[j] == paiDoItem[i]; j++)
    if (TELA[j].tipo == IT_ROT && !maisMenuSo(j)) return 0;
  return 1;
}
static int maisContar(int sec, char *resumo, size_t n) {
  int i, k = 0;
  size_t u = 0;
  if (resumo && n) resumo[0] = 0;
  if (sec < 0 || sec >= nSecoes || maisItem[sec] < 0) return 0;
  for (i = secIni[sec] + 1; i < secFim(sec); i++) {
    int op = TELA[i].op;
    if (TELA[i].tipo != IT_OPC || !uxAvancadaTab[op]) continue;
    if (!maisNoEscopo(i) || !visivelSemMais(i)) continue;
    if (resumo && u + 4 < n && k < 6) {
      const char *r = i18n(rotuloOpcao(op));
      u += (size_t)snprintf(resumo + u, n - u, "%s%s", k ? ", " : "", r);
      if (u >= n) u = n - 1;
    }
    k++;
  }
  return k;
}

// --- NAVEGACAO SOBRE TELA[] ---------------------------------------------------
// Item desenhado agora? Opcao de grupo fechado nao e — nem desenhada, nem
// alcancada pelo cima/baixo.
/* Escondida por ausencia de provedor/recurso, e nao por um interruptor do
 * caminho: nao ha o que ligar antes, entao nem a busca indexa. O resto de
 * uxDepOculta (pais desligados) entra na busca marcada com o requisito. */
static int uxDepOcultaDura(int op) {
  if (op < 0 || op >= AJ_N) return 0;
  if (op == AJ_MINIATURA_RES && !previaLocal()) return 1;
  if ((op == AJ_SEEKR_CHAVE || op == AJ_SEEKR_TESTAR || op == AJ_SEEKR_AJUSTE) &&
      (previaOpenSeek() || previaLocal()))
    return 1;
  if (op >= AJ_OPENSEEK_SERVIDOR && op <= AJ_OPENSEEK_ULT && !previaOpenSeek()) return 1;
  if (op >= AJ_OPENSEEK_COMPART && op <= AJ_OPENSEEK_ULT && openseek_papel() != OS_PAPEL_CONVIDADO) return 1;
  return 0;
}
static int uxDepOculta(int op) {
  if (op < 0 || op >= AJ_N) return 0;
  if (!lig(AJ_JF_LIGADO) &&
      (op == AJ_SRV_GUIADO || op == AJ_JF_ENTRAR || op == AJ_EM_ENTRAR || op == AJ_PX_ENTRAR ||
       op == AJ_JF_SERVIDOR || op == AJ_JF_SAIR || op == AJ_EM_SERVIDOR || op == AJ_EM_SAIR ||
       op == AJ_PX_SERVIDOR || op == AJ_PX_SAIR))
    return 1;
  if ((op == AJ_JF_SERVIDOR || op == AJ_JF_SAIR) && !jellyfin_conectado()) return 1;
  if ((op == AJ_EM_SERVIDOR || op == AJ_EM_SAIR) && !emby_conectado()) return 1;
  if ((op == AJ_PX_SERVIDOR || op == AJ_PX_SAIR) && !plex_conectado()) return 1;
  if (!lig(AJ_DEBRID_LIGADO) &&
      (op == AJ_PROVEDORES_ESCOPO || op == AJ_DEBRID_RD || op == AJ_DEBRID_TB ||
       op == AJ_DEBRID_PM || op == AJ_DEBRID_AD))
    return 1;
  if (!lig(AJ_ADDONS_LIGADO) &&
      (op == AJ_ADDONS || op == AJ_PLUGINS || op == AJ_ADDONS_PRINCIPAL))
    return 1;
  if (!lig(AJ_PAUSA_OVERLAY) &&
      (op == AJ_PAUSA_COMENTARIOS || op == AJ_PAUSA_NOTAS || op == AJ_PAUSA_ELENCO || op == AJ_PAUSA_AMBIENTE))
    return 1;
  if (!ajustes_cw_ligado() &&
      (op == AJ_CW_OK || op == AJ_CW_ESTILO || op == AJ_CW_THUMB || op == AJ_CW_BLUR_PROX ||
       op == AJ_CW_ORDEM || op == AJ_CW_NAO_EXIBIDOS || op == AJ_CW_RETIDO_TAMBEM ||
       op == AJ_CW_FONTE || op == AJ_CW_PROXIMO || op == AJ_CW_CONCLUIDO ||
       op == AJ_CW_MINIMO || op == AJ_CW_FURTHEST || op == AJ_CW_RETOMAR_AUTO))
    return 1;
  if (!lig(AJ_SEEKR_LIGADO) && !previaCredencialPendente(op) &&
      (op == AJ_SEEKR_CHAVE || op == AJ_SEEKR_TESTAR ||
       op == AJ_SEEKR_FITA || op == AJ_SEEKR_AJUSTE || op == AJ_MINIATURA_RES ||
       (op >= AJ_OPENSEEK_SERVIDOR && op <= AJ_OPENSEEK_ULT)))
    return 1;
  if (op == AJ_MINIATURA_RES && !previaLocal()) return 1;
  if ((op == AJ_SEEKR_CHAVE || op == AJ_SEEKR_TESTAR || op == AJ_SEEKR_AJUSTE) &&
      (previaOpenSeek() || previaLocal()))
    return 1;
  if (op >= AJ_OPENSEEK_SERVIDOR && op <= AJ_OPENSEEK_ULT && !previaOpenSeek()) return 1;
  if (op >= AJ_OPENSEEK_COMPART && op <= AJ_OPENSEEK_ULT && openseek_papel() != OS_PAPEL_CONVIDADO) return 1;
  if (valor[AJ_POSTER_PROV] == PP_DESLIGADO &&
      ((op >= AJ_POSTER_INST && op <= AJ_POSTER_TESTAR) || op == AJ_ADDON_POSTER))
    return 1;
  if ((op == AJ_POSTER_INST || op == AJ_POSTER_TOKEN || op == AJ_POSTER_EXTRA) &&
      valor[AJ_POSTER_PROV] != PP_SPATIAL && valor[AJ_POSTER_PROV] != PP_POSTERSPLUS)
    return 1;
  if (op == AJ_POSTER_CHAVE && valor[AJ_POSTER_PROV] != PP_RPDB) return 1;
  if (op == AJ_POSTER_MODELO && valor[AJ_POSTER_PROV] != PP_MODELO) return 1;
  if (!lig(AJ_VIDRO) &&
      (op == AJ_VIDRO_CONTORNO || op == AJ_VIDRO_OPAC || op == AJ_VIDRO_FOSCO || op == AJ_VIDRO_QUALIDADE))
    return 1;
  if (!ajustes_tmdb_ligado() &&
      (op == AJ_TMDB_IDIOMA || (op >= AJ_TMDB_ARTE && op <= AJ_TMDB_EPS) ||
       op == AJ_TMDB_MAIS || op == AJ_TMDB_COL || op == AJ_TMDB_CW))
    return 1;
  if ((op == AJ_ADDON_LOGO || op == AJ_TMDB_POSTER) && !ajustes_tmdb_arte()) return 1;
  if (!ajustes_mdblist_ligado() &&
      (op == AJ_MDB_TRAKT || op == AJ_MDB_IMDB || op == AJ_MDB_TMDB || op == AJ_MDB_LETTER ||
       op == AJ_MDB_TOMATES || op == AJ_MDB_AUDIENCIA || op == AJ_MDB_META || op == AJ_MDB_MAL))
    return 1;
  if (!lig(AJ_P2P_LIGADO) &&
      (op == AJ_P2P_URL || op == AJ_P2P_TESTAR || op == AJ_P2P_LIMITE || op == AJ_P2P_DESTINO ||
       op == AJ_P2P_PRAZO_META || op == AJ_DIRECT_CACHE_USB || op == AJ_CASA_USAR || op == AJ_CASA_AJUDAR))
    return 1;
  if ((op == AJ_P2P_LIMITE || op == AJ_P2P_DESTINO || op == AJ_P2P_PRAZO_META || op == AJ_DIRECT_CACHE_USB) &&
      (!p2pmotor_disponivel() || p2pEndereco[0]))
    return 1;
  if ((op == AJ_P2P_DESTINO || op == AJ_DIRECT_CACHE_USB) && !p2pmotor_usb_presente())
    return 1;
  if (!lig(AJ_LEG_ESTILO_LIGADO) &&
      (ajLegendaPrincipal(op) || op == AJ_LEG1_RESTAURAR))
    return 1;
  return 0;
}
/* depAlternavel: a busca ainda ve o que so falta um interruptor do caminho
 * ligar (sai marcada com o requisito); continua sem ver o que depende de
 * provedor/recurso ausente. */
static int visivelSemMaisDep(int i, int depAlternavel) {
  if (i >= 0 && i < AJ_N_TELA && TELA[i].tipo == IT_OPC && TELA[i].op == AJ_FALHA_ADDON_LIMITE) return 0;
  if (i >= 0 && i < AJ_N_TELA && TELA[i].tipo == IT_OPC &&
      TELA[i].op == AJ_ICONE_APP && !apoiador_ativo()) return 0;
  if (i < 0 || i >= AJ_N_TELA) return 0;
  if (TELA[i].tipo == IT_SUB) {
    int j;
    for (j = i + 1; j < AJ_N_TELA && paiDoItem[j] == i; j++)
      if (TELA[j].tipo == IT_OPC && visivelSemMaisDep(j, depAlternavel)) return 1;
    return 0;
  }
  if (TELA[i].tipo == IT_ROT) {
    int j;
    for (j = i + 1; j < AJ_N_TELA && TELA[j].tipo == IT_OPC; j++)
      if (visivelSemMaisDep(j, depAlternavel)) return 1;
    return 0;
  }
  if (TELA[i].tipo == IT_OPC) {
    int op = TELA[i].op;
    if (!ajOpcaoDisponivel(op) || !ajIptvLinhaVisivel(op)) return 0;
    if (op == AJ_MENU_ESPORTES && !layout_modo_mobile()) return 0;
    if (op == AJ_ESCALA_TEXTO || op == AJ_TAMANHO_AJUSTES) return 0;   /* sem escala (14/12/2026) */
    if (op == AJ_TAMANHO_UI && !layout_tv_ativo()) return 0;
    // #205: o fundo so existe no layout Dinamica; a cor, so com o fundo "Cor".
    if ((op == AJ_FUNDO_DIN || op == AJ_FUNDO_DIN_COR) && ajustes_home_layout() != HOME_LAYOUT_DINAMICA) return 0;
    if (op == AJ_FUNDO_DIN_COR && ajustes_fundo_din() != 1) return 0;
    if ((op == AJ_PERFIL_PESQ || op == AJ_PERFIL_EDITAR || op == AJ_AMIGOS_PERFIS) && !recomenda_ativo()) return 0;
    if (op == AJ_BUSCA_CINEMETA && valor[op] == 0 && !cinemetaInstalado()) return 0;
    if (op == AJ_DIARIO_NUVEM && !diarionuvem_disponivel()) return 0;
    if (op == AJ_AMPLIACAO_NITIDEZ && valor[AJ_AMPLIACAO_ALGO] != 2 && valor[AJ_AMPLIACAO_ALGO] != 3) return 0;
    if (uxDepOculta(op) && !(op == AJ_VIDRO_CONTORNO && triBladeLayout()) &&   // na TV fica, indisponivel (lRxKt)
        (!depAlternavel || uxDepOcultaDura(op))) return 0;
  }
  // A linha "Mais opcoes" some com a pilula Avancadas ligada (ja esta tudo a
  // vista): sem ela e a porta das avancadas da categoria (maisAberto).
  // No Palco ela some depois de aberta: o que revelou ja esta nos menus.
  if (TELA[i].tipo == IT_MAIS) {
    int s = secDoItem[i];
    return !lig(AJ_AVANCADAS) && !(r2Ativo() && maisAberto[s]) && maisContar(s, NULL, 0) > 0;
  }
  return 1;
}
static int visivelSemMais(int i) {
  return visivelSemMaisDep(i, 0);
}
static int visivel(int i) {
  if (!visivelSemMais(i)) return 0;
  if (TELA[i].tipo == IT_SUB) {
    int j;
    for (j = i + 1; j < AJ_N_TELA && paiDoItem[j] == i; j++)
      if (TELA[j].tipo == IT_OPC && visivel(j)) return 1;
    return 0;
  }
  if (TELA[i].tipo == IT_ROT) {
    int j;
    for (j = i + 1; j < AJ_N_TELA && TELA[j].tipo == IT_OPC; j++)
      if (visivel(j)) return 1;
    return 0;
  }
  if (TELA[i].tipo == IT_OPC && uxAvancada(TELA[i].op) && !lig(AJ_AVANCADAS) && !maisAberto[secDoItem[i]])
    return 0;
  return 1;
}
static int focavel(int i) {
  return (TELA[i].tipo == IT_GRP || TELA[i].tipo == IT_OPC || TELA[i].tipo == IT_MAIS || triTopico(i)) && triMostrar(i) && visivel(i);
}
static void focar(int i) {
  if (i < 0 || i >= AJ_N_TELA) return;
  focoItem = i;
  focoOp = TELA[i].tipo == IT_OPC ? TELA[i].op : -1;
  secAtual = secDoItem[i];
  uxIndice = secAtual + 2; uxChipAv = 0; uxTopo = -1; uxCabLayout = 0;
  uxUltimoItem[secAtual] = i;
  emEdicao = 0;
  sairArmado = 0;
}
// Primeiro item com foco da categoria. Categoria sem nenhum nao existe (a
// conferencia do arranque pegaria), mas cair no proprio SEC e melhor que -1.
static int primeiroDaSecao(int s) {
  int i;
  for (i = secIni[s] + 1; i < secFim(s); i++) if (focavel(i)) return i;
  return secIni[s];
}
static void focarSecao(int s) {
  if (s < 0 || s >= nSecoes) return;
  triSubmenu = triPai = -1;
  { int i = uxUltimoItem[s];
    focar(i > secIni[s] && i < secFim(s) && focavel(i) ? i : primeiroDaSecao(s)); }
}
// Abre (ou, na Lista, fecha) as avancadas da secao. No Palco a linha some, e o
// foco vai para a primeira linha que ela revelou neste menu.
static void maisAlternar(void) {
  static unsigned char antes[AJ_N_TELA];
  int s = secAtual, i;
  if (!r2Ativo()) { maisAberto[s] = !maisAberto[s]; return; }
  for (i = secIni[s]; i < secFim(s); i++) antes[i] = (unsigned char)focavel(i);
  maisAberto[s] = 1;
  for (i = secIni[s] + 1; i < secFim(s); i++) if (focavel(i) && !antes[i]) { focar(i); return; }
  if (!focavel(focoItem)) focar(primeiroDaSecao(s));
}
static void abrirGrupo(int g) {
  int s = secDoItem[g];
  grupoAberto[s] = (grupoAberto[s] == g) ? -1 : g;
}
// Foco direto numa opcao, de fora da navegacao (ajustes_abrir_na_cor): abre o
// grupo que a contem (se houver) e poe o foco na LISTA, na linha dela.
static void focarOpcao(int op) {
  int i;
  if (!ajOpcaoDisponivel(op)) return;
  for (i = 0; i < AJ_N_TELA; i++) {
    if (TELA[i].tipo != IT_OPC || TELA[i].op != op) continue;
    focar(i);
    triFocar(op);
    return;
  }
}

// UMA FRASE POR OPCAO, sem excecao.
//
// O relato foi "tem pouca informacao". Ele nao era impressao: das 58 linhas,
// quinze tinham frase propria e as OUTRAS QUARENTA E TRES caiam num texto
// generico ("Use as setas laterais para escolher") que nao diz o que a opcao
// faz — ou seja, a area de ajuda ocupava um terco da tela para nao informar
// nada em tres de cada quatro linhas. O `default` continua existindo como rede
// de seguranca para opcao nova, mas nenhuma opcao de hoje cai nele.
//
// A frase responde "o que isto E". O que MUDA na pratica vai em efeitoOpcao,
// separado de proposito: as duas perguntas sao diferentes e juntas viram um
// paragrafo que ninguem le do sofa.
static const char *ajudaOpcaoTv(int op);
// Desktop layout: the sentences naming a TV platform or the remote are hidden.
static const char *ajudaOpcaoBase(int op) {
  const char *s = ajudaOpcaoTv(op);
#ifdef NV_DESKTOP_UI
  s = ajDesktopSemTv(s);
#endif
  return s;
}
static const char *ajudaR2(int op) {   // Fluxo 08 rodada 2: linhas que so tinham a frase generica
  switch (op) {
    case AJ_LEG1_TAMANHO: return "Tamanho do texto da legenda.";
    case AJ_LEG1_FONTE: return "Tipo de letra da legenda.";
    case AJ_LEG1_COR: return "Cor do texto da legenda.";
    case AJ_LEG1_OPACIDADE: return "Transparência do texto da legenda.";
    case AJ_LEG1_NEGRITO: return "Letras mais grossas, mais fáceis de ler de longe.";
    case AJ_LEG1_FUNDO: return "Fundo atrás do texto, para ler em cenas claras.";
    case AJ_LEG1_FUNDO_OPAC: return "Transparência do fundo da legenda.";
    case AJ_LEG1_BORDA: return "Contorno ou sombra em volta das letras.";
    case AJ_LEG1_COR_BORDA: return "Cor do contorno das letras.";
    case AJ_LEG1_POSICAO: return "Altura da legenda na tela.";
    case AJ_LEG1_ESPACO: return "Distância entre as linhas da legenda.";
    case AJ_LEG1_ATRASO: return "Adianta ou atrasa a legenda em relação à fala.";
    case AJ_LEG1_RESTAURAR: return "Volta a legenda principal ao estilo de fábrica.";
    case AJ_LEG2_ATRASO: return "Adianta ou atrasa só a segunda legenda.";
    case AJ_LEG2_RESTAURAR: return "Volta a segunda legenda ao estilo de fábrica.";
    case AJ_IPTV_ORDEM: return "Escolhe a ordem das contas no guia.";
    case AJ_IPTV_ACOES: return "O que fazer com a conta escolhida.";
    case AJ_IPTV_EXCLUIR: return "Tira a conta desta TV. Pede confirmação.";
    case AJ_IPTV_SALVAR: return "Grava a conta. Até aqui os dados ficam só na memória.";
    case AJ_IPTV_CANCELAR: return "Descarta o que foi digitado.";
    case AJ_IPTV_LISTA_XTREAM: return "Suas contas Xtream nesta TV.";
    case AJ_IPTV_LISTA_STALKER: return "Suas contas de portal Stalker nesta TV.";
    case AJ_IPTV_LISTA_M3U: return "Suas listas M3U nesta TV.";
    case AJ_GUIA_PREVIA_GRANDE: return "O canal em destaque toca numa prévia grande no topo do guia.";
    case AJ_GUIA_ORDEM: return "Ordem dos canais dentro de cada categoria.";
    case AJ_AMIGOS_ESTILO: return "Como a fileira de amigos mostra quem está assistindo.";
    case AJ_SUAVIZAR_DEGRADES: return "Reduz as faixas visíveis em fundos escuros.";
    case AJ_DET_PROG_TRILHA: return "Como a página da série mostra o quanto falta.";
    case AJ_REMEMBER_PROFILE: return "Abre direto no último perfil usado, sem passar pela escolha.";
    case AJ_EXT_AUDIO_COPIAS: return "Mostra uma vez só as versões de áudio iguais.";
    case AJ_EXT_AUDIO_ORDEM: return "Mantém a lista de áudio na ordem em que os add-ons responderam.";
    default: return NULL;
  }
}
static const char *ajudaOpcaoTv(int op) {
  if (ajudaR2(op) && !inativa(op)) return ajudaR2(op);   // travada: a frase que diz o que ligar
  if (ajLegendaPrincipal(op) || op == AJ_LEG1_RESTAURAR)
    return "Tamanho, fonte, cores, fundo, espaçamento e posição das legendas.";
  if (op >= AJ_LEG2_FONTE && op <= AJ_LEG2_RESTAURAR)
    return "Aparência só da segunda legenda. \"Igual à principal\" segue o estilo da principal, definido no player.";
  if (op == AJ_ICONE_APP) return "Escolha uma marca alternativa para o Nuvio nesta TV. Um agradecimento a quem apoia o projeto.";
  if (inativa(op)) {
    if (ajustes_fonte_prioridade() == 3 &&
        (op == AJ_FONTE_AUTO || op == AJ_FONTE_GRUPO || op == AJ_FONTE_GRUPO_SESSOES || op == AJ_LINK_REUSAR || op == AJ_LINK_PRAZO))
      return "Só vale quando O que o Nuvio prioriza não está em Do add-on.";
    if (op == AJ_AMPLIACAO_ALGO || op == AJ_AMPLIACAO_NITIDEZ) {
      if (!gpun_upscale_suportado()) return "Não disponível nesta TV";
      if (!ampliarUiVale()) return "Na resolução Automática ou 4K quem amplia a interface é a TV. A escolha fica guardada e volta a valer em 1080p ou 720p.";
      if (!ajustes_ampliar_app()) return "Só vale com a resolução em 1080p ou 720p: o app amplia a interface para a tela (usa mais GPU). Na Automática e na 4K quem amplia é a TV. Reinicie o app depois de mudar.";
      return "Sem ampliação ativa nesta sessão. Escolha 720p ou 1080p abaixo da saída da TV e reinicie o app. O vídeo não muda.";
    }
    if (op == AJ_VIDRO_CONTORNO)
      return layout_tv_ativo()
        ? "Escolha Automática em Material da interface para ajustar o contorno."
        : "Ative a interface de vidro para ajustar o contorno.";
    if (op == AJ_VIDRO_OPAC || op == AJ_VIDRO_FOSCO || op == AJ_VIDRO_QUALIDADE) return "Ative a interface de vidro para ajustar o vidro.";
    if (op == AJ_RAIL) return "Desative a barra lateral moderna para escolher entre recolhida e fixa.";
    if (op == AJ_MENU_TOPO) return "No layout Dinâmica o menu já fica no alto da tela.";
    if (op == AJ_RAIL_BLUR) return "Ative a barra lateral moderna para usar o desfoque.";
    if (op == AJ_HERO_CATALOGOS) return "Ative Mostrar destaque para exibir os catálogos no topo da Home.";
    if (op == AJ_HERO_CHEIO) return "Só vale no layout Moderna. No Padrão o destaque é um banner, e na Dinâmica ele ocupa a largura toda e sobe junto com a rolagem.";
    if (op == AJ_CASA_USAR) return "Vale só com o P2P ligado, numa TV sem motor P2P e sem endereço de servidor.";
    if (op == AJ_CASA_AJUDAR) return "Vale só com o P2P ligado e com o motor P2P desta TV.";
    // #205: uma frase por causa, na mesma ordem de inativa().
    if (op == AJ_P2P_LIMITE || op == AJ_P2P_DESTINO) {
      if (!p2pmotor_disponivel()) return "O motor P2P embutido não está disponível nesta TV.";
      if (p2pEndereco[0])
        return op == AJ_P2P_LIMITE
          ? "O limite vale só para o motor desta TV. Com um servidor P2P configurado, quem guarda o cache é o servidor."
          : "O cache fica no servidor P2P configurado em Endereço do servidor P2P. Escolha Nesta TV para usar o motor desta TV.";
      if (!ajustes_p2p_ligado()) return "Ative P2P para escolher onde guardar o cache.";
      return "Conecte um pendrive USB com espaço livre na TV para guardar o cache nele. Sem pendrive o cache fica no armazenamento interno.";
    }
    if (op == AJ_DTS_AC3) return "Não disponível nesta TV. A conversão de DTS dentro do app não é suportada neste aparelho.";
    if (op == AJ_HDR10P_STRIP) return "Disponível só quando a TV usa a conversão de vídeo ou DTS feita pelo app.";
    if ((op > AJ_EXT_AUDIO && op <= AJ_EXT_AUDIO_AUTO) || op == AJ_EXT_AUDIO_COPIAS || op == AJ_EXT_AUDIO_ORDEM) return "Ative Áudio de outra versão para ajustar estas opções.";
    if (op == AJ_SOURCE_BADGE_POSITION) return "Ative Detalhes adicionais nas fontes para escolher onde os selos aparecem.";
    if (op == AJ_TIMESHIFT_LOCAL) return "Ative Proxy da TV ao vivo e conecte um pendrive para pausar e voltar canais.";
    if (op == AJ_PECA_PAREAR) return "Ative Peça como fala para parear o celular.";
    if (op >= AJ_DVR_SMB_ATIVO && op <= AJ_DVR_SMB_TESTAR) {
      if (!dvrSmbSuportado()) {
#if defined(NV_WEBOS)
        return "Indisponível no LG webOS: o sistema bloqueia acesso SMB e gravação em segundo plano.";
#elif defined(NV_TPK) || defined(__EMSCRIPTEN__)
        return "Indisponível no Samsung Tizen: o sistema bloqueia acesso SMB e gravação em segundo plano.";
#else
        return "Espelhamento de DVR em rede indisponível nesta TV.";
#endif
      }
      return "Ligue primeiro a cópia para a rede.";
    }
    if (op == AJ_PERFIL_LIVETV)
      return perfil_infantil_ativo()
        ? "Bloqueado no perfil infantil: perfis infantis não têm acesso à TV ao vivo."
        : "Ajustes travados neste perfil: desbloqueie com o PIN de administrador.";
    if (op == AJ_TELA_INICIAL)
      return perfil_infantil_ativo()
        ? "A TV ao vivo fica bloqueada em perfis infantis; a abertura permanece na Home."
        : "Ative \"TV ao vivo neste perfil\" para abrir direto no Guia ao vivo.";
    if (op == AJ_BITSTREAM_TRUEHD || op == AJ_BITSTREAM_DTSHD || op == AJ_BITSTREAM_EAC3)
      return "Ative \"Passthrough HDMI de áudio\" para configurar o bitstream por codec.";
    if (op == AJ_CACHE_SEEK) return "Não disponível nesta TV. O player da LG e da Samsung não deixa o app guardar o vídeo em disco.";
    if (op == AJ_DESCOBRIR) return "A tela Descobrir do app web ainda não existe nesta TV. A escolha fica guardada na conta.";
    if ((op >= AJ_CW_OK && op <= AJ_CW_ORDEM) || op == AJ_CW_PROXIMO || op == AJ_CW_CONCLUIDO || op == AJ_CW_MINIMO || op == AJ_CW_RETIDO_TAMBEM || op == AJ_CW_RETOMAR_AUTO)
      return op == AJ_CW_BLUR_PROX && ajustes_cw_ligado()
        ? "Ative Miniatura do episódio para desfocar a imagem do próximo episódio."
        : "Ative Continuar assistindo para ajustar os cards de retomada.";
    if (op == AJ_EXPANDIR_ATRASO) return "Ative Expandir pôster ao focar para ajustar o tempo de espera.";
    if (op == AJ_HERO_TRAILER_SOM && !trailerfonte_com_som(trailerfonte_tizen()) &&
        (lig(AJ_HERO_TRAILER) || valor[AJ_FOCO_TRAILER] != AJ_TRAILER_CARTAZ_DESLIGADO ||
         lig(AJ_DET_TRAILER_AUTO)))
      return "Nesta TV o trailer toca sempre sem som.";
    if (op == AJ_HERO_TRAILER_SOM)
      return "Ative um trailer automático — destaque, cartaz em foco ou página do título — para ajustar o som.";
    if (op == AJ_HERO_TRAILER_ESPERA)
      return "Ative Trailer no destaque para ajustar o trailer do topo da Home.";
    if (op > AJ_TMDB_LIGADO && op <= AJ_TMDB_CW)
      return "Ative TMDB para ajustar o que ele enriquece.";
    if (op > AJ_MDB_LIGADO && op <= AJ_MDB_MAL)
      return "Ative MDBList para escolher as fontes de nota.";
    if (op >= AJ_NT_IMDB && op <= AJ_NT_SCORE)
      return extras_mdblist_tem_chave()
        ? "Ative MDBList para mostrar esta nota."
        : "Esta nota vem do MDBList e precisa da chave dele na sua conta Nuvio.";
    if ((op >= AJ_JF_SERVIDOR && op <= AJ_JF_SAIR) ||
        (op >= AJ_EM_SERVIDOR && op <= AJ_EM_SAIR) ||
        (op >= AJ_PX_ENTRAR && op <= AJ_PX_SAIR))
      return "Ative Servidores pessoais para configurar ou sair do servidor nesta TV.";
    if (op == AJ_ADDON_POSTER)
      return "Sem Pôsteres personalizados ligado o pôster já é o que o add-on manda. Escolha um serviço para decidir quem vence.";
    if (op == AJ_ADDON_LOGO)
      return "O logo do add-on só é trocado pela Arte localizada do TMDB. Ative TMDB e Arte localizada para escolher.";
    // #238: estas cinco caiam na frase da profundidade, que nao tem nada a ver
    // com elas ("Espera pelos add-ons" mandava ligar o Efeito de profundidade).
    if (op == AJ_SEEKR_FITA || op == AJ_SEEKR_AJUSTE)
      return "Ative Miniaturas na barra de tempo para ajustar as miniaturas.";
    if (op == AJ_AMPLIAR_UI && !ampliarUiVale())
      return "Na resolução Automática ou 4K quem amplia a interface é a TV. A escolha fica guardada e volta a valer em 1080p ou 720p.";
    if (op == AJ_SELOS_PACOTE_REM)
      return "Só dá para remover um pacote que foi adicionado nesta TV.";
    if (op == AJ_URL_REM)
      return "Escolha antes uma lista ou guia.";
    if (op == AJ_SAIDA_PLAYER)
      return "Ative Relógio na tela: sem ele o player não tem para onde minimizar.";
    if (op == AJ_MANTER_VIDEO)
      return "Só vale com Ao sair do player em Voltar para a home e o Relógio na tela ligado.";
    if (op == AJ_POSTER_INST || op == AJ_POSTER_TOKEN || op == AJ_POSTER_EXTRA ||
        op == AJ_POSTER_CHAVE || op == AJ_POSTER_MODELO || op == AJ_POSTER_TESTAR)
      return "Este campo vale para outro serviço. Escolha o serviço em Pôsteres personalizados.";
    if (op == AJ_PROF_BORDA || op == AJ_PROF_BRILHO || op == AJ_PROF_COBERTURA ||
        op == AJ_PROF_POSTERS || op == AJ_PROF_CW || op == AJ_PROF_EPS ||
        op == AJ_PROF_ELENCO || op == AJ_PROF_TRAILERS)
      return "Ative Efeito de profundidade para personalizar este detalhe.";
    if (op == AJ_FONTE_GRUPO_SESSOES) return "Ative Preferir o mesmo grupo de fonte para usar isto.";
    if (op == AJ_LINK_PRAZO) return "Ative Reusar o último link para escolher o prazo.";
    if (op == AJ_EP_TAMANHO) return "Só vale no layout Moderna.";
    if (op == AJ_MANTER_PRAZO) return "Ative Manter o vídeo pronto ao sair para escolher por quanto tempo.";
    if (op == AJ_DESCANSO_ESTILO || (op == AJ_DESCANSO_FONTE && valor[AJ_ESMAECER] == 0))
      return "Ative a Tela de descanso para escolher como ela fica.";
    if (op == AJ_DESCANSO_FONTE) return "Só vale no estilo Vitrine.";
    if (op == AJ_PAUSA_COMENTARIOS || op == AJ_PAUSA_NOTAS || op == AJ_PAUSA_ELENCO || op == AJ_PAUSA_AMBIENTE)
      return "Ative Painel ao pausar para ajustar os comentários, notas e elenco.";
    if (op == AJ_PLR_FORMATO_POS || op == AJ_PLR_CODEC)
      return "Ative Formato no player para ajustar a posição e o codec.";
    if ((op >= AJ_EXT_AUDIO_CACHE && op <= AJ_EXT_AUDIO_AUTO) || op == AJ_EXT_AUDIO_COPIAS || op == AJ_EXT_AUDIO_ORDEM)
      return "Ative Áudio externo nas faixas para usar esta opção.";
    if (op == AJ_TIMESHIFT_LOCAL)
      return "Ative Proxy do app na TV ao vivo para pausar e voltar a programação.";
    if (op == AJ_OPENSEEK_PAREAR || op == AJ_OPENSEEK_ESTADO)
      return "Escolha OpenSeek e informe o endereço do servidor para usar esta opção.";
    if (op >= AJ_OPENSEEK_AJ_M30 && op <= AJ_OPENSEEK_REJEITAR)
      return "Só vale com OpenSeek e uma fonte compartilhada em uso.";
    if (op == AJ_SOURCE_BADGE_POSITION)
      return "Só vale quando o texto da fonte usa Do add-on.";
    if (op == AJ_LEG_QUEIMAR)
      return "Precisa do TorBox Pro e da chave do TorBox.";
    return "Indisponível com os ajustes atuais.";
  }
  switch (op) {
    // --- Reproducao
    case AJ_QUALIDADE: return "Define a preferência de resolução. A disponibilidade depende das fontes do add-on.";
    case AJ_DV: case AJ_ATMOS: return "Preferência para fontes compatíveis. O formato disponível também depende do arquivo e da TV.";
    case AJ_LEG_SYNC_AUTO: return "Ajusta a legenda automaticamente. Desligue para manter a escolhida. Vale só nesta TV.";
    case AJ_LEG_SYNC_AUDIO: return "Compara as falas do áudio com a legenda externa para acertar o atraso. Só onde o player entrega o áudio decodificado e sem passthrough; vale só nesta TV.";
    case AJ_LEG_QUEIMAR: return "Legendas ASS do arquivo, em fontes do TorBox, tocam como um vídeo do TorBox com a legenda dentro da imagem. Imagem com menos qualidade; tamanho, opacidade e atraso não valem nela. Vale só nesta TV.";
    case AJ_LEG_SYNC_AUDIO_MOVEL: return "Para a sincronia por áudio: lê alguns trechos do filme à frente também em rede móvel (até 150 MB). Desligado, só no Wi-Fi ou cabo. Vale só nesta TV.";
    case AJ_LEG_FORCADA: return "Quando o áudio já está no idioma da legenda, liga só a legenda forçada desse idioma (falas em outra língua e placas), ou nenhuma se o arquivo não tiver. Desligado, liga a legenda completa como antes.";
    case AJ_LEG_ASS_PESO: return "Legendas ASS trazem posição, cores, fontes e efeitos do autor, comuns em anime. Automático mantém o estilo e baixa só a nitidez enquanto uma cena pesa demais para a TV. Sempre completo nunca baixa a nitidez. Texto simples mostra só o texto, com o estilo que você escolheu nos Ajustes.";
    case AJ_ABRIR_TOCANDO: return "Ligado, o app abre já tocando a Minha noite: um canal montado nesta TV com o que você está assistindo e a sua lista. Voltar leva à tela inicial. Nada é marcado como assistido até você apertar OK e escolher. Vale só nesta TV.";
    case AJ_LEG_EVITAR_SDH: return "A escolha automática passa a ignorar legendas para surdos (SDH/CC), que trazem descrições como [porta batendo] e o nome de quem fala. A escolha manual continua mostrando todas; vale só nesta TV.";
    case AJ_LEG_TEMPORARIA: return "Sem legenda ligada, ela aparece sozinha quando você volta alguns segundos ou silencia o som, e some quando a cena passa do ponto em que você estava ou o som volta. Não muda a legenda que você escolheu. O silenciar só vale onde o aparelho informa; vale só nesta TV.";
    case AJ_LEG_MOSTRAR: return valor[op] ? "Todas as legendas, com detalhes" : "Recomendadas";
    case AJ_LEG_LINGUA2: return "Segunda legenda, mostrada no alto da tela junto com a principal. Só arquivos SRT/VTT dos add-ons. \"Da conta\" segue o que está no seu perfil.";
    case AJ_LEG2_POS: return "No topo, a segunda legenda fica no alto da tela. Junto da principal, ela fica logo acima da principal, no pé da tela.";
    case AJ_LEG_CONTORNO_COR: return "Cor do contorno e da sombra da legenda desenhada pelo app. Preto é o padrão; vale só nesta TV.";
    case AJ_LEG2_TAMANHO: case AJ_LEG2_COR: case AJ_LEG2_FUNDO: case AJ_LEG2_BORDA:
      return "Aparência só da segunda legenda. \"Igual à principal\" segue o estilo da principal, definido no player.";
    case AJ_LEG_LINGUA: return "Idioma ligado sozinho quando o vídeo começa. Legendas dos add-ons aparecem em inglês e no idioma escolhido aqui. \"Da conta\" segue o que está no seu perfil.";
    case AJ_AUD_LINGUA: return "Faixa de áudio escolhida quando o arquivo tem mais de uma. Sem esse idioma no arquivo, vale o segundo idioma, depois o idioma original do título.";
    case AJ_AUD_LINGUA2: return "Usado quando o arquivo não tem o idioma de áudio principal. \"Da conta\" segue o que está no seu perfil.";
    case AJ_PAUSA_OVERLAY:
      if (!lig(AJ_PAUSA_OVERLAY)) return "Ligando, libera comentários do Trakt, notas, elenco e tela ambiente ao pausar.";
      return "Ao pausar, sobe uma ficha com a sinopse e os dados do que você está vendo.";
    case AJ_PULAR_ABERTURA: return "Pula a abertura sozinho quando o episódio tem o trecho marcado, e avisa na tela. Sem marcador, nada é pulado. O botão Pular abertura continua valendo.";
    case AJ_PULAR_RESUMO: return "Pula o resumo do episódio anterior sozinho quando o episódio tem o trecho marcado, e avisa na tela. Sem marcador, nada é pulado.";
    case AJ_PULAR_CREDITOS: return "Pula o encerramento sozinho, de série ou de filme, e avisa na tela, só quando o marcador diz onde ele começa e onde acaba. Com uma cena pós-créditos depois, para no começo da cena. Sem marcador completo, nada é pulado.";
    case AJ_CAPITULOS: return "Mostra os capítulos do arquivo no player: uma marca na barra em cada capítulo, o nome do capítulo atual e, com Para cima na barra, a fileira de capítulos para pular com Esquerda/Direita. Abertura, resumo, encerramento e pós-créditos aparecem na barra mesmo desligado.";
    case AJ_PERDI: return "Botão no player que resume o que aconteceu até o minuto atual. Envia ao Google Gemini, com a sua chave, só o texto da legenda até esse ponto. Precisa da Chave do Gemini e de uma legenda de texto.";
    case AJ_PERDI_CHAVE: return "Sua chave pessoal do Google Gemini: aistudio.google.com/apikey. O uso conta na sua cota. Fica só nesta TV, aparece mascarada e só é enviada ao Google. A tradução de legendas usa a mesma chave.";
    case AJ_TRAD_FLUXO: return "A partir da posição atual traduz só o que ainda vai passar e gasta menos cota. Episódio inteiro também traduz o que ficou para trás, para a volta no tempo já encontrar a tradução. Vale só nesta TV.";
    case AJ_ANIMESKIP_ID: return "Seu Client ID do Anime-Skip, mais uma fonte de abertura e encerramento de anime. Vazio usa o da sua conta Nuvio. Fica só nesta TV e aparece mascarado.";
    case AJ_INTRO_ENVIO: return "Depois de você pular uma abertura, resumo ou créditos manualmente, pergunta se aquele trecho pode ser enviado ao TheIntroDB e, em anime, ao AniSkip. Nada é enviado sem a sua confirmação.";
    case AJ_INTRODB_CHAVE: return "Sua chave pessoal do TheIntroDB, gerada em theintrodb.org. Ela é validada por um pedido vazio, fica mascarada nesta TV e também pode ser guardada na sua conta Nuvio para os outros aparelhos.";
    case AJ_ANISKIP_CONTRIB_ID: return "Identificador anônimo usado no campo submitterId do AniSkip. Ele é um UUID gerado nesta TV; OK gera outro. Não é senha nem precisa de conta.";
    case AJ_PROXIMO_AUTO: case AJ_PROXIMO_CONTAGEM: {
      static char b[512];
      snprintf(b, sizeof b, i18n("Nos créditos, uma contagem de %d s toca o próximo episódio enquanto eles ainda rolam. Voltar cancela e deixa os créditos terminarem. Desligado, o cartão espera você apertar OK."), ajustes_proximo_contagem());
      return b;
    }
    case AJ_PLR_FORMATO: return "A fileira com o formato do vídeo e do áudio. Texto: em negrito, sem fundo. Pílula: em pílulas, como a da hora. Marcas: todas as marcas com o logo, como sempre foi. Selos: os selos do seu pacote, como na lista de fontes. Desligado: sem a fileira.";
    case AJ_PLR_BOTOES_LADO: return "Escolha de que lado ficam os controles de filmes e séries.";
    case AJ_PLR_INFO_POS: return "Mostre os detalhes do botão em foco ao lado dos controles ou acima da barra.";
    case AJ_PLR_FORMATO_POS: return "Onde a fileira de formato aparece: embaixo do título ou no canto da tela, do lado oposto ao da hora, como era antes (Original).";
    case AJ_PLR_CODEC: return "Acrescenta o codec da faixa (E-AC-3, DTS-HD MA, TrueHD...) ao idioma e aos canais na fileira de formato. Desligado, fica só o idioma e os canais.";
    case AJ_REACAO_CREDITOS: return "Nos créditos de um filme, ou no fim de uma temporada, um cartão pequeno pergunta o que você achou. Some sozinho em 8 s. Com o Trakt ligado, a resposta vira nota lá.";
    case AJ_DORMIU: return "Quando o vídeo para de madrugada ou sem interação por muito tempo, pergunta ao abrir o título se você pegou no sono e oferece retomar do ponto provável.";
    case AJ_PAUSA_COMENTARIOS: return "Com o painel ao pausar ligado, comentários públicos do Trakt sobre o que você está vendo passam em rodízio. Não precisa de conta; sem comentários ou sem rede, nada aparece.";
    case AJ_PAUSA_NOTAS: return "Com o painel ao pausar ligado, mostra as notas do título (IMDb, Rotten Tomatoes, Metacritic, TMDB e outras) embaixo do ano e da duração. Num episódio, só as notas do próprio episódio. Fonte sem nota não aparece.";
    case AJ_PAUSA_AMBIENTE: return "Com o painel ao pausar ligado, depois de alguns segundos a arte do título toma a tela inteira no lugar do quadro parado do filme, por baixo da ficha. Desligado, o quadro pausado continua à vista.";
    case AJ_PAUSA_ELENCO: return "Com o painel ao pausar ligado, mostra o elenco (foto, nome e papel) embaixo da sinopse. Desligado, o painel fica só com a ficha, as notas e o comentário.";
    case AJ_STALKER_PORTAL: return "Os canais do portal entram no Guia de TV, junto com os dos add-ons. Endereço sem http:// e sem barra no fim: meu-portal.exemplo.tv:8080";
    case AJ_STALKER_MAC: return "O MAC que o provedor cadastrou para você. É credencial: vale como senha, e só aparece nesta tela mascarado.";
    case AJ_STALKER_LIMPAR: return "Apaga o portal e o MAC deste perfil, e os canais dele somem do Guia. Sair da conta também apaga.";
    case AJ_IPTV_LISTA_XTREAM: case AJ_IPTV_LISTA_M3U: case AJ_IPTV_LISTA_STALKER: case AJ_IPTV_ORDEM: case AJ_IPTV_ACOES:
    case AJ_IPTV_CONTA: case AJ_IPTV_ADD_XTREAM: case AJ_IPTV_ADD_M3U: case AJ_IPTV_ADD_STALKER: case AJ_IPTV_ATIVA:
      return "O Guia de TV reúne todas as contas ativadas deste perfil.";
    case AJ_IPTV_NOME: return "Nome da conta";
    case AJ_IPTV_EXCLUIR:
    case AJ_IPTV_REMOVER: return "Apaga apenas a conta selecionada e seus canais.";
    case AJ_GUIA_FONTE: return "Fontes exibidas no Guia de TV.";
    case AJ_GUIA_RECARREGAR: return "Mantém os canais disponíveis durante a atualização.";
    case AJ_M3U_URL: return "Lista de canais M3U por URL, salva neste perfil.";
    case AJ_M3U_EPG: return "Vazio usa a programação indicada pela lista M3U.";
    case AJ_M3U_LIMPAR: return "Apaga a lista M3U deste perfil.";
    case AJ_XTREAM_SERVIDOR: return "Endereço e porta que o provedor mandou, sem http:// e sem barra no fim: meu-servidor.tv:8080. Os canais entram no Guia de TV com usuário e senha preenchidos.";
    case AJ_XTREAM_USUARIO: {
      // #88: a linha da lista corta em ~360 px; o valor completo mora aqui no
      // painel de ajuda, onde ha largura de sobra para ler/conferir.
      static char buf[220];
      const char *u = xtream_usuario();
      if (strcmp(u, "-")) {
        snprintf(buf, sizeof buf, i18n("O usuário da sua assinatura Xtream.\n\nAgora: %s"), u);
        return buf;
      }
      return "O usuário da sua assinatura Xtream.";
    }
    case AJ_XTREAM_SENHA: return "A senha da assinatura. É credencial: vai dentro de cada URL de canal e nunca aparece nesta tela em claro.";
    case AJ_XTREAM_LIMPAR: return "Apaga servidor, usuário e senha deste perfil, e os canais somem do Guia. Sair da conta também apaga.";
    case AJ_XTREAM_CONEXOES: return "Conta com limite de conexões";
    case AJ_XTREAM_CONTA: return "O que o servidor Xtream disse da assinatura na última carga do Guia: se está ativa, quando vence e quantas telas estão em uso.";
    case AJ_GUIA_CATEGORIAS: return "Oculto no guia";
    case AJ_EPG_MEMORIA: return "Pouca memória: programa atual e próximas 24 horas. Grade completa: programação disponível. Automático adapta ao aparelho. Não altera canais nem cache no disco.";
    case AJ_EPG_PAIS: return "De que país vem a programação dos canais no Guia. Automático escolhe pelo idioma e pelos nomes dos canais (RO:, |RO|…). A grade do próprio provedor Xtream entra sempre que existir.";
    case AJ_FONTE_MANUAL: return "Ao mandar reproduzir, abre a lista de fontes em vez de escolher sozinho. Canal ao vivo não pergunta.";
    case AJ_FONTE_AUTO: return "Melhor fonte: prefere 4K, Dolby Vision e MP4 e confere uma fonte por vez. Primeira da lista: toca a primeira que o add-on mandou e não confere nenhuma outra — para quem já filtra e ordena no AIOStreams.";
    case AJ_FONTE_PRIORIDADE:
      if (ajustes_fonte_prioridade() == 3) return "Do add-on: toca a primeira fonte permitida, sem priorizar qualidade nem reutilizar escolhas anteriores.";
      return "Equilíbrio: HDR e Dolby Vision ganham de SDR na mesma resolução ou numa abaixo, e uma fonte que a sua conexão claramente não sustenta desce. Qualidade máxima: a maior resolução permitida, depois Dolby Vision, HDR10+, HDR10 e SDR, sem rebaixar por velocidade. Começar rápido: prefere fontes em cache e arquivos menores, que abrem mais depressa. Sempre rebaixa uma fonte que a conexão medida não sustenta.";
    case AJ_LOGO_APP: return "O símbolo que o Nuvio mostra na abertura e nas telas de entrada. Novo é o play em degradê; Clássico é a TV retrô de sempre. Vale só nesta TV.";
    case AJ_ABERTURA: return "Como o logo some quando o app abre. Padrão para um instante, aproxima e esmaece; Só esmaece não aproxima; Direto abre a Home sem parar. Vale só nesta TV.";
    case AJ_FONTE_HDR: return "Preferir: fontes com HDR ou Dolby Vision vêm na frente. Indiferente: o formato não conta. Evitar: prefere SDR na mesma resolução. O Dolby Vision só entra se estiver ligado em Imagem e som; perfil 5 sem HDR10 fica atrás do HDR10, porque sai com cores erradas fora de TV Dolby Vision. Só vale para a escolha automática.";
    case AJ_FONTE_CARGA_BRILHO: return "Define o brilho da apresentação enquanto as fontes carregam. Mais claro destaca melhor o título enquanto aguarda a resposta dos add-ons.";
    case AJ_FONTE_ORDEM_ADDON: return "Por qualidade: as fontes vêm agrupadas por resolução, da maior para a menor, e do maior arquivo para o menor. Do add-on: cada add-on na ordem em que você o instalou, e as fontes de cada um na ordem em que ele mandou — para quem já ordena no AIOStreams. A escolha automática não muda.";
    case AJ_FONTE_OCULTAR_DV: return "Esconde Dolby Vision sem camada de fallback quando esta TV não o decodifica. Perfis com base HDR10 continuam visíveis. Vale só nesta TV.";
    case AJ_FONTE_OCULTAR_AUDIO: return "Esconde fontes só com áudio que esta TV não decodifica, converte ou envia ao receptor. Formatos desconhecidos continuam visíveis. Vale só nesta TV.";
    case AJ_FONTE_OCULTAR_VIDEO: return "Esconde codecs acima da resolução que o decoder desta TV aceita. Sem informação segura, a fonte continua visível. Vale só nesta TV.";
    case AJ_FONTE_TEXTO: return "Do Nuvio: o nome do título em cima e os logos de qualidade embaixo. Do add-on: o nome e a descrição exatamente como o add-on manda — para quem já formata o texto no AIOStreams. Logo do título: a logo do título no lugar do nome escrito.";
    case AJ_FONTE_PRAZO: return "As fontes aparecem na lista assim que cada add-on responde. A escolha automática não espera o mais lento: sai quando já há uma fonte boa ou depois deste tempo. Com uma fonte escolhida antes neste título, o add-on dela é sempre esperado.";
    case AJ_FONTE_TOCAR_CONFERINDO: return "Abre o player com a primeira fonte do automático na hora em que a conferência dela começa, em vez de esperar o resultado. Se a conferência reprovar a fonte, volta a esperar e segue para a próxima, sem baixar a qualidade. Torrent e fonte que precisa ser resolvida antes seguem o caminho de sempre.";
    case AJ_FONTE_AQUECER: return "Ao abrir a página de um título e quando as fontes chegam, abre antes a conexão com o debrid e com os hosts das primeiras fontes, para o Play não gastar esse tempo. Não resolve nenhum link e não cria arquivo no debrid.";
    case AJ_FONTE_CONFERIR_VARIAS: return "Confere até 3 fontes já prontas no debrid ao mesmo tempo, em vez de uma por vez, e toca a melhor que servir. Fontes que ainda não estão prontas seguem uma por vez, sem baixar nada a mais. Só vale com a Fonte automática em Melhor fonte.";
    case AJ_FONTE_PREPARAR: return "Escolhe e verifica a fonte automática ao abrir o título. Não carrega vídeo. Pode adicionar o arquivo ao painel do debrid mesmo sem assistir.";
    case AJ_FONTE_GRUPO: return "Em qualquer episódio, tenta primeiro a mesma fonte: a que você escolheu à mão neste título ou a que tocou (mesmo lançamento ou binge group do add-on). Sem nada parecido, o Nuvio escolhe sozinho.";
    case AJ_FONTE_GRUPO_SESSOES: return "Lembra a fonte escolhida e o grupo mesmo depois de fechar o app. Desligado, só vale enquanto o app está aberto.";
    case AJ_LINK_REUSAR: return "Ao abrir de novo o mesmo filme ou episódio, toca direto o link que funcionou, sem buscar nos add-ons. Se ele não abrir, a busca normal assume. Os links ficam guardados nesta TV.";
    case AJ_LINK_PRAZO: return "Por quanto tempo o link guardado vale. Links de debrid podem expirar antes; nesse caso a busca normal assume.";
    case AJ_FONTE_PRECARREGAR: return "Carrega alguns segundos de vídeo ao abrir um título e prepara o próximo episódio perto dos créditos. O Play reaproveita o buffer. Usa mais dados e pode adicionar arquivos ao debrid mesmo sem assistir. Não marca episódios como vistos.";
    case AJ_FONTE_REPOR: return "Quantas outras fontes o automático tenta quando a escolhida não abre. Cada tentativa pode adicionar um arquivo na sua conta de debrid.";
    case AJ_FALHA_PROVEDORES: return "Se o vídeo não iniciar a tempo ou der erro, tenta os provedores Debrid configurados na ordem escolhida. O limite de cada provedor conta links distintos de todos os add-ons, incluindo o primeiro. Parar ou Voltar cancela as tentativas.";
    case AJ_FILTROS_FONTES: return "Selecione os valores que deseja filtrar. As alterações são salvas na hora e valem antes dos limites de links.";
    case AJ_FILTRO_TAM_MAX: return "Acima deste tamanho, a fonte é removida antes de contar as tentativas. Zero significa sem limite.";
    case AJ_FILTRO_GRUPOS: return "Digite grupos separados por vírgulas. Vazio remove o filtro.";
    case AJ_FALHA_PROVEDOR_ORDEM: return "Suba ou desça os provedores Debrid e ajuste o total de links de cada um. O primeiro provedor tenta seus links antes do próximo. Provedores sem chave são ignorados.";
    case AJ_FALHA_RD_LIMITE: case AJ_FALHA_TB_LIMITE: case AJ_FALHA_PM_LIMITE: case AJ_FALHA_AD_LIMITE:
      return "Total de links distintos deste provedor, incluindo o primeiro, somando todos os add-ons. De 1 a 10. Se a troca de add-on estiver ligada, o limite de cada add-on também vale; não repete o mesmo link.";
    case AJ_FALHA_ADDONS: return "Se o vídeo não iniciar a tempo ou der erro, tenta outros add-ons instalados na ordem escolhida. Cada instância tem seu próprio limite de links. A troca de provedor e a troca de add-on podem ser ligadas separadamente.";
    case AJ_FALHA_ADDON_ORDEM: return "Suba ou desça os add-ons instalados e ajuste o total de links de cada instância. Add-ons com o mesmo nome continuam separados. Os limites recomeçam a cada provedor Debrid.";
    case AJ_FALHA_ADDON_LIMITE: return "Total de links distintos desta instância do add-on, incluindo o primeiro. De 1 a 10. O limite recomeça a cada provedor Debrid, respeitando o total daquele provedor.";

    // --- Home
    case AJ_LANDSCAPE: return "Usa a arte deitada (16:9) no lugar do cartaz em pé nas fileiras que têm as duas.";
    case AJ_HERO_GENERO: return "Mostra ou esconde o gênero sob o logo do destaque e dos pôsteres grandes.";
    case AJ_HERO_SINOPSE: return "Mostra ou esconde a sinopse do destaque.";
    case AJ_HERO_NOTAS: return "Mostra ou esconde a nota do IMDb no destaque.";
    case AJ_HERO_ANO: return "Mostra ou esconde o ano no destaque.";
    case AJ_HERO_DURACAO: return "Mostra ou esconde a duração no destaque.";
    case AJ_HERO_CHEIO: return "O destaque do topo ocupa a tela inteira atrás das fileiras, em vez de ficar num bloco.";
    case AJ_HERO_FUNDO: return "De onde vem a arte de fundo do destaque, da página do título e dos cards deitados: catálogo/Cinemeta, IMDb/Metahub, TMDB, Trakt, Apple TV, fanart.tv (com chave) ou Anime (Kitsu/AniList). Automático usa a do catálogo. MDBList fornece notas, não imagens.";
    case AJ_HERO_ARTE_DIF: return "Desligado: card, destaque e página do título mostram a mesma imagem. Ligado: o card fica com a arte do catálogo e o destaque usa outra foto — TMDB vira outro fundo do TMDB; em Automático, ou se a escolhida repetir o card, usa Apple TV, outro fundo do TMDB, fanart.tv, anime ou Trakt.";
    case AJ_HERO_TRAILER: return "Com o foco parado no destaque do topo, o trailer do título toca no lugar da arte, sem som a menos que Som do trailer esteja ligado. Mover o foco volta para a arte.";
    case AJ_HERO_TRAILER_SOM: return "Ligado: os trailers que tocam sozinhos — destaque, cartaz em foco e página do título — saem com som. Desligado: tocam sem som.";
    case AJ_DET_TRAILER_SOM: return "Ligado: o trailer que toca sozinho na página do título sai com som. Desligado: toca sem som; OK abre em tela cheia com som.";
    case AJ_HERO_TRAILER_ESPERA: return "Quanto tempo o destaque fica parado num título antes de trocar a arte pelo trailer.";
    case AJ_ADDON_POSTER: return "Com um serviço de pôsteres ligado, o título que veio de um catálogo de add-on fica com o pôster que o próprio add-on manda, e o serviço só entra nos outros (Continuar assistindo, listas do Trakt, pôster genérico do Cinemeta). Sem o serviço, o pôster já é o do add-on.";
    case AJ_ADDON_FUNDO: return "O card deitado, o destaque e a página do título usam o fundo que o add-on manda no catálogo, mesmo com outro Background do hero ou com Destaque com outra arte. O add-on que não manda fundo cai na fonte escolhida. A arte escolhida à mão em Trocar arte continua valendo mais.";
    case AJ_ADDON_LOGO: return "O logo do título que o add-on manda não é trocado pelo logo traduzido do TMDB (Arte localizada) ao abrir o título. O add-on que não manda logo continua recebendo o do TMDB.";
    case AJ_LIVETV_RES: return "Quando o canal tem várias fontes (FHD, HD, SD ou as versões do mesmo canal no Xtream), a desta resolução entra primeiro. Se ela não abrir, entra a próxima.";
    case AJ_LIVETV_FORMATO: return "Automático usa o formato que a conta Xtream declara e lembra o que tocou. HLS ou TS pede esse formato primeiro, mesmo quando a conta só declara o outro.";
    case AJ_LIVETV_ESPERA: return "Quanto tempo o canal tem para mostrar a imagem antes de o app passar para a próxima fonte ou mostrar o erro. Automática espera 15 s no Xtream e 25 s nos add-ons.";
    case AJ_LIVETV_PROXY: return "Nos canais Xtream que chegam como HLS, o app junta os segmentos num fluxo TS contínuo e entrega à TV, que toca TS contínuo e não toca o HLS desses canais. Canal que já é TS contínuo vai direto. Desligado, a TV recebe o HLS do provedor.";
    case AJ_LIVETV_TURBO: return "Baixa de 2 a 3 pedaços do canal ao mesmo tempo, para quando o provedor limita a velocidade de cada conexão e a imagem trava com internet sobrando. Antes de usar, o app testa se a sua conta aceita mais de uma conexão. Se não aceitar, o canal abre do jeito normal. Vale nos canais HLS (m3u8).";
    case AJ_TIMESHIFT_LOCAL: return "Experimental. Com um pendrive ligado, o canal que passa pelo proxy do app também é gravado nele enquanto você assiste: dá para pausar, voltar 30 segundos e retornar ao vivo. Usa até 4 GB do pendrive e apaga tudo ao trocar de canal.";
    case AJ_GUIA_NOMES_LIMPOS: return "Remove prefixos de operadora e siglas técnicas (como BR |, FHD, 4K e H265) apenas na exibição do Guia de TV. A busca e o EPG continuam usando o nome original.";
    case AJ_GUIA_TRANSPARENTE: return "Sobre um canal ao vivo, abre o Guia de TV translúcido mantendo o vídeo tocando por trás. Desligado, o guia usa fundo opaco.";
    case AJ_TELA_INICIAL: return "Escolhe a tela exibida ao entrar no perfil: a Home tradicional ou direto o Guia ao vivo (quando a TV ao vivo estiver liberada para o perfil).";
    case AJ_PERFIL_LIVETV: return "Permite que este perfil acesse o Guia de TV, canais ao vivo e Esportes nesta TV. Em perfis infantis a TV ao vivo fica sempre bloqueada.";
    case AJ_ESPORTES_SEM_SPOILER: return "Oculta placares ao vivo e resultados na central de Esportes até você selecionar a partida.";
    case AJ_ESPORTES_AUTOSINTONIA: return "Sintonia automática no canal do jogo quando o início da partida ou o lembrete chegar, com contagem curta cancelável.";
    case AJ_AUDIO_PASSTHROUGH: return "Chave global para enviar áudio codificado sem decodificar (bitstream) pela saída HDMI para barra de som ou receiver. Desligado, força áudio PCM e desativa os toggles por codec.";
    case AJ_BITSTREAM_TRUEHD: return "Permite enviar faixas Dolby TrueHD e Atmos em bitstream bruto quando o passthrough global estiver ligado.";
    case AJ_BITSTREAM_DTSHD: return "Permite enviar faixas DTS-HD Master Audio e DTS:X em bitstream bruto quando o passthrough global estiver ligado.";
    case AJ_BITSTREAM_EAC3: return "Permite enviar faixas Dolby Digital Plus (E-AC-3) em bitstream bruto quando o passthrough global estiver ligado.";
    case AJ_COR_PLAYER_VERMELHA: case AJ_COR_PLAYER_VERDE: case AJ_COR_PLAYER_AMARELA: case AJ_COR_PLAYER_AZUL:
      return "Atalho da tecla colorida correspondente (ou F1–F4 no teclado) enquanto um vídeo ou canal ao vivo estiver tocando.";
    case AJ_COR_GUIA_VERMELHA: case AJ_COR_GUIA_VERDE: case AJ_COR_GUIA_AMARELA: case AJ_COR_GUIA_AZUL:
      return "Atalho da tecla colorida correspondente (ou F1–F4 no teclado) dentro do Guia de TV e do mini guia.";
    case AJ_DVR_SMB_ATIVO: return "Espelha gravações agendadas do DVR para uma pasta SMB na rede local. Disponível no Android TV e no Desktop; indisponível no LG webOS e no Samsung Tizen.";
    case AJ_DVR_SMB_HOST: return "O NAS ou computador que recebe as cópias, pelo endereço WebDAV, com https://. Com Fora de casa conectado, vale também o endereço que começa com 100.";
    case AJ_DVR_SMB_SHARE: return "Nome da pasta compartilhada no servidor SMB onde os arquivos gravados serão salvos.";
    case AJ_DVR_SMB_USER: return "Usuário de acesso à pasta SMB. Deixe vazio para usar acesso convidado.";
    case AJ_DVR_SMB_PASS: return "Senha da conta SMB, guardada ofuscada nesta TV. Vazio remove a senha salva.";
    case AJ_DVR_SMB_TESTAR: return "Abre uma conexão com o servidor SMB configurado para conferir se a TV enxerga o compartilhamento.";
    case AJ_LIVETV_SUGERIR: return "Os canais que a lista não separa em categorias são agrupados por sugestão do Jev, que recebe só o nome do canal. As categorias que a lista já traz não mudam.";
    case AJ_LIVETV_MODO: return "Teste para TVs em que o canal chega mas não aparece. A é o modo de sempre; B não escolhe a faixa de vídeo antes de o canal abrir; C também manda o pedido no formato de transmissão ao vivo. O diagnóstico da Live TV testa os três.";
    case AJ_LIVETV_DIAG: return "Mede a rede até o provedor, lê a conta Xtream e testa vários canais: se tocam, em que formato, com que resolução e em quanto tempo. No fim sugere ajustes da Live TV e pode aplicá-los.";
    case AJ_SELOS_CORES: return "Na lista de fontes, cada selo (4K, HDR, Dolby, codec, serviço) ganha a cor do seu tipo, como no pacote de selos do Nuvio. Desligado, os selos ficam brancos.";
    case AJ_SOURCE_BADGE_POSITION: return "Na lista de fontes \"Do add-on\", os selos ficam acima do nome da fonte ou abaixo da descrição formatada. No topo é o padrão.";
    case AJ_SELOS_PACOTE: return "Qual pacote de selos desenha a lista de fontes. Do Nuvio é o pacote que vem no app; os outros são os pacotes da sua conta (importados no Nuvio web) e os que você adiciona aqui. Vale para este perfil. Se nenhum selo do pacote combinar com a fonte, ela usa os selos do app.";
    case AJ_SELOS_PACOTE_ADD: return "Adiciona um pacote de selos pelo link do JSON dele (no máximo 3 no total, contando os da conta). O pacote entra já escolhido.";
    case AJ_URL_LISTA: return "Listas M3U e guias XMLTV deste perfil. Cada lista M3U vira uma fonte do Guia; cada guia XMLTV serve a programação de todas. Aqui aparece só o servidor; a URL inteira fica só nesta TV.";
    case AJ_URL_M3U_ADD: return "Adiciona uma lista de canais M3U pela URL. Digite no teclado da TV ou pelo celular.";
    case AJ_URL_XMLTV_ADD: return "Adiciona um guia de programação XMLTV pela URL (pode ser .gz).";
    case AJ_URL_REM: return "Tira do Guia a lista ou o guia escolhido.";
    case AJ_SELOS_PACOTE_REM: return "Tira desta TV o pacote escolhido. Pacote que veio da conta só se remove na conta, no Nuvio web.";
    case AJ_COL_ARTE_CONTA: return "As pastas de coleção que o app já traz com arte própria passam a usar a capa, o fundo e o logo que estão na sua conta (editor de coleções do site). O que a conta não tiver continua com a arte do app.";
    case AJ_HERO_TRANSICAO: return "Deslizar: quando o destaque troca de título, a arte e o texto saem para o lado e o próximo entra colado, como num carrossel. Esmaecer: a arte apaga e a nova aparece no lugar. Com Animações reduzidas a troca é sempre sem movimento.";
    case AJ_HERO_LISTA: return "Quantos títulos o destaque percorre com a seta e na troca automática: 5, 10 ou 20. Mais títulos pedem mais arte pela rede e usam mais memória de imagem — em TV com 1 GB, 20 pode pesar.";
#ifdef NV_ANDROID
    // FILEIRAS ILIMITADAS (dono, 2.0.4). Sem a folha de memoria: no Android ela
    // virou esta dica. O diario do modo seguro continua vigiando igual.
    case AJ_FIL_LIMITE: return "Quantas fileiras a Home monta: de 3 a 40, ou Ilimitado. Cada fileira é um pedido pela rede, então com muitas a Home leva mais tempo para ficar completa.";
#else
    case AJ_FIL_LIMITE: return "Quantas fileiras a Home monta, de 3 a 40. Menos fileiras também significam menos catálogos pedidos pela rede, e não fileiras invisíveis. Mais fileiras usam mais memória e rede: em TV com 1 GB de memória a Home pode ficar lenta ou fechar. Se o app fechar depois de você aumentar, ele volta sozinho ao valor anterior.";
#endif
    case AJ_ITENS_FILEIRA: return "Quantos títulos cada fileira da Home mostra antes do Ver tudo. Mais itens usam mais memória: em TV com 1 GB de memória a Home pode ficar mais lenta ou fechar. Se o app fechar depois de você aumentar, ele volta sozinho ao valor anterior. Aumentar vale na próxima vez que o app abrir.";
    case AJ_FIL_ORDEM: return "Abre a lista de fileiras para reordenar, ligar, desligar e escolher o card de cada uma. É lá que dá para ver de onde cada fileira vem.";
    case AJ_RAIL: return "A barra de navegação da esquerda fica sempre aberta, ou recolhida até você ir até ela.";
    case AJ_DET_ELENCO_VISTO: return "Onde você já viu o elenco";
    case AJ_DET_TOPO: return "Versão pronta · Pessoal · As duas";
    case AJ_ABAS_ESTILO: return "Chips: uma fileira de botões, como sempre. Menu suspenso: escolha Filmes ou Séries e depois o catálogo numa lista. Barra central: uma pílula de vidro no centro do alto da tela. Páginas: um catálogo por página; Esquerda e Direita trocam de página. Vale para este perfil.";
    case AJ_MENU_TOPO: return "Na lateral: o menu fica na esquerda, como sempre. No topo: o menu vira uma barra no alto da tela e o conteúdo usa a largura toda. Para cima no primeiro item da tela chega à barra e Para baixo volta. Vale para este perfil.";
    case AJ_RAIL_MODERNA: return "Troca a barra lateral pela versão nova, com ícones maiores. Ela ignora a escolha entre recolhida e fixa.";
    case AJ_RAIL_BLUR: return "Desfoca a arte atrás da barra lateral moderna em vez de usar um fundo sólido.";
#ifndef NV_ANDROID
    case AJ_TECLADO_ANDROID: return "Automático: a grade do Nuvio; o teclado da TV abre pelo botão Teclado da TV ou com OK no campo. Do app: só a grade do Nuvio, o teclado da TV nunca abre sozinho. Do sistema: o teclado da TV abre direto em todo campo; Voltar mostra a grade. Vale só nesta TV.";
#else
    case AJ_TECLADO_ANDROID: return "Automático: o teclado do Android abre sozinho em e-mail, senha e busca. Do app: a grade do Nuvio; o teclado do Android só pelo botão Teclado da TV. Do Android: abre direto em todo campo; Voltar mostra a grade. Vale só neste aparelho.";
#endif
    case AJ_PECA: return "Peça pelo celular algo para assistir e veja três títulos na TV. O pedido e os nomes do que você já viu e salvou vão ao Google Gemini com a sua chave. A TV só atende na rede local depois de parear.";
    case AJ_PECA_PAREAR: return "Aponte a câmera do celular e diga o que quer assistir. Mesma rede Wi-Fi. O endereço não muda: salve a página.";
    case AJ_MIC_BUSCA: return "Mostra nas buscas um microfone ao lado de Digitar pelo celular: ele abre o teclado da Samsung para você falar pelo microfone do controle. Automático esconde o botão se a TV disser que não tem microfone; Ligado mostra sempre; Desligado esconde.";
    case AJ_HERO: return "O bloco grande no topo da Home, com a arte e o nome de um título em destaque.";
    case AJ_HERO_CATALOGOS: return "De onde vêm os títulos do destaque: os primeiros do catálogo, um sorteio, ou uma fileira da Home. OK troca.";
    case AJ_PS_FUNDO: return "Fundo da tela de escolha de perfil. Filmes: os cartazes do que cada perfil assistiu, numa parede inclinada. Luz: preto com uma luz na cor do perfil. Projetor: sala de cinema antes da sessão. Arte do perfil: o fundo escolhido ao editar o perfil no app Nuvio; sem ele, o avatar desfocado. Ou as listras do login.";
    case AJ_DESCOBRIR: return "Onde fica a tela Descobrir: junto da Busca, como item próprio na barra lateral, ou em lugar nenhum.";
    case AJ_BIB_HOME: return "Mostra na Tela inicial uma fileira com os títulos salvos na Biblioteca, logo abaixo de Continuar assistindo.";
    case AJ_SELO_VISTO: return "Marca no pôster dos títulos que você já assistiu: um ícone de check ou a palavra Assistido.";
    case AJ_OCULTAR_FILMES_VISTOS: return "Oculta filmes já assistidos nas fileiras de descoberta. Busca e Biblioteca continuam mostrando todos. Vale para este perfil neste aparelho.";
    case AJ_ROTULOS: return "Escreve o nome do título abaixo do cartaz. A maior parte da arte já traz o nome impresso.";
    case AJ_NOME_ADDON: return "Acrescenta o nome do add-on ao título da fileira, para separar dois catálogos com o mesmo nome.";
    case AJ_SUFIXO_TIPO: return "Acrescenta \"Filme\" ou \"Série\" ao título da fileira, para separar as duas versões do mesmo catálogo.";
    case AJ_OCULTAR_NLANC: return "Esconde das fileiras o que ainda não estreou. Título sem fonte nenhuma ocupa lugar e não abre.";
    case AJ_NOTAS_HOME: return "Mostra a nota do IMDb no canto dos cartazes da Home.";
    case AJ_GRAD_CLASSICO: return "Volta ao degradê antigo sob o cartaz em foco, no lugar do realce atual.";

    // --- Continuar assistindo
    case AJ_CW_LIGADO:
      if (!ajustes_cw_ligado()) return "Ligando, libera estilo dos cards, miniatura, ordem e critérios do Continuar assistindo.";
      return "A fileira de retomada, com o que você deixou pela metade e o próximo episódio das séries que acompanha.";
    case AJ_CW_OK: return "O que o OK faz no card da retomada: toca de onde parou, ou abre a página do título. Segurar OK abre o menu nos dois casos.";
    case AJ_CW_FONTE: return "De onde vem a fileira de retomada. \"Todas as fontes\" usa a conta Nuvio e completa com o Trakt e, se estiver vinculado, com o Simkl.";
    case AJ_CW_ESTILO: return "A forma do card da retomada: quadrado com a arte, deitado largo, ou o cartaz em pé.";
    case AJ_CW_THUMB: return "Usa a imagem do próprio episódio no card, em vez da arte da série.";
    case AJ_CW_BLUR_PROX: case AJ_DET_BLUR_NAO_VISTOS: return "Oculta detalhes da miniatura para evitar spoilers de episódios ainda não assistidos.";
    case AJ_CW_FURTHEST: return "Escolhe o próximo episódio a partir do mais avançado marcado como assistido.";
    case AJ_CW_PROXIMO: return "Ligado, a fileira mostra também o próximo episódio das séries que você acompanha. Desligado, mostra só o que você deixou pela metade.";
    case AJ_CW_NAO_EXIBIDOS: return "A retomada mostra o próximo episódio antes de ir ao ar.";
    case AJ_CW_ORDEM: return "Como a retomada se ordena: pelo mais recente, no estilo dos streamings, ou com os episódios futuros num bloco separado.";
    case AJ_CW_CONCLUIDO: return "A partir de quanto do episódio ele conta como assistido e a retomada passa ao próximo.";
    case AJ_CW_MINIMO: return "Quanto você precisa assistir para o título aparecer em Continuar assistindo. Abaixo disso ele não entra na fileira.";

    // --- Pagina de detalhe
    case AJ_DET_TRAILER:
#ifdef NV_VIDAA
      // VIDAA: plain <video> permite som
      return "Mostra o botão de trailer na tela do título, quando existe um trailer conhecido.";
#elif defined(__EMSCRIPTEN__)
      // Samsung: a tela cheia e muda (trailerfonte_com_som) — a ajuda diz, em
      // vez de o botao prometer um som que nao vem.
      return "Mostra o botão de trailer na tela do título, quando existe um trailer conhecido. Nesta TV o trailer toca sem som.";
#else
      return "Mostra o botão de trailer na tela do título, quando existe um trailer conhecido.";
#endif
    case AJ_DET_SO_CINEMETA: return "Desligado (padrão): a ficha do título vem primeiro do add-on em cujo catálogo ele apareceu, com episódios e ids próprios (Kitsu, Xperience, AIOMetadata…), e o catálogo do Nuvio completa o que faltar (o Cinemeta só entra se o catálogo do Nuvio falhar). Ligado: só o catálogo do Nuvio, sem os add-ons.";
    case AJ_DET_META_EXT: return "Usa o add-on de metadados como fonte da ficha e dos episódios quando ele responde para o título. Sem add-on que responda — ou com \"usar sempre o Cinemeta\" ligado — nada muda.";
    case AJ_DET_DATA_CHEIA: return "Escreve a data de estreia por extenso em vez de só o ano.";
    case AJ_DET_VEU: return "Quanto a vinheta escura cobre a arte na tela do título. Cem por cento é o padrão; zero mostra a arte limpa — o texto pode ficar difícil de ler sobre cenas claras.";
    // Kfdu2 (Fluxo 02, Lote 5): a descrição medida na prancha, já traduzida
    // para os 29 idiomas na tabela de i18n.
    case AJ_PAGINA_ESTILO: return "Na Vitrine, cada seção ocupa a tela. No Fluxo, você percorre as seções em uma página contínua.";
    case AJ_DET_TRAILER_AUTO:
#if defined(NV_TPK) && NV_TRAILER_CONTINUA_DETALHE
      // O trailer do cartaz continua na pagina (detail_abrir), com o som do
      // mesmo ajuste.
      return "Alguns segundos depois de abrir um título, o trailer toca no lugar da arte de fundo; o som segue Som do trailer. Se o trailer do cartaz já estava tocando, ele continua na página. Rolar a página ou sair dela volta para a arte.";
#else
      return "Alguns segundos depois de abrir um título, o trailer toca no lugar da arte de fundo; o som segue Som do trailer. Rolar a página ou sair dela volta para a arte.";
#endif
    case AJ_TRAILER_QUAL: return "Definição do vídeo do trailer. Máxima usa a maior que existir para o título; as outras são um teto, para conexões mais lentas.";
    case AJ_TRAILER_AUDIO: return "Idioma do áudio do trailer. Automático segue o idioma da interface; Original usa o idioma do título; ou escolha um idioma. Sem trailer nele, cai no inglês.";
    case AJ_TRAILER_ASPECTO: return "Quanto o trailer é ampliado para encher a tela. Zoom cinema tira a tarja preta de um trailer de cinema; Original mostra o quadro inteiro, com tarja.";
    case AJ_TRAILER_FONTE:
      // O que cada TV toca (trailerfonte.c, existe): a ajuda nomeia a fonte que
      // falta AQUI, senao escolher IMDb na Samsung e ficar sem trailer parece
      // defeito.
#ifdef NV_VIDAA
      return "De onde vem o trailer da tela do título e do destaque. Automático tenta a Apple TV e, sem ela, o YouTube (só no modo de compatibilidade); uma fonte escolhida é a única tentada. O IMDb não toca nesta TV.";
#elif defined(__EMSCRIPTEN__)
      return "De onde vem o trailer da tela do título e do destaque. Automático tenta a Apple TV, depois o IMDb e, sem os dois, o YouTube (só na tela do título); uma fonte escolhida é a única tentada. Nesta TV o trailer toca sempre sem som.";
#elif defined(NV_TPK)
      // .tpk: a Apple toca sem audio (trailerapple.c, varianteMidia), entao o
      // botao Trailer em Automatico prefere o IMDb (trailerfonte_ordem_cheia).
#if NV_TRAILER_CONTINUA_DETALHE
      return "Where the trailer on the title page and in the hero comes from. Automatic tries Apple TV, then IMDb; in the hero and on the Trailer button IMDb comes first, because Apple TV trailers play without sound on this TV, and the Trailer button tries Trailerio last. A chosen source is the only one tried.";
#else
      return "Where the trailer on the title page and in the hero comes from. Automatic tries Apple TV, then IMDb; the Trailer button, which plays with sound, tries IMDb first, because Apple TV trailers play without sound on this TV, and Trailerio last. A chosen source is the only one tried.";
#endif
#else
#ifdef NV_TRAILERIO
      return "Where the trailer on the title page and in the hero comes from. Automatic tries Apple TV, then IMDb, then Trailerio; a chosen source is the only one tried.";
#else
      return "De onde vem o trailer da tela do título e do destaque. Automático tenta a Apple TV e, sem ela, o IMDb; uma fonte escolhida é a única tentada. O YouTube não toca nesta TV.";
#endif
#endif

    // --- Posteres e cards
    case AJ_FUNDO_ACENTO: return "O fundo dos Ajustes sai da sua cor de destaque, com as mesmas luzes. Os detalhes rosa dos desenhos seguem a cor também.";
    case AJ_BIB_FUNDO: return "O fundo dos Ajustes sai da sua cor de destaque, com as mesmas luzes. Os detalhes rosa dos desenhos seguem a cor também.";
    case AJ_OUTRO_CORTE: return "Vale quando a fonte falha e nenhuma do mesmo corte abre. Outro corte pode ter cenas e duração diferentes. Vale só nesta TV.";
    case AJ_BUSCA_CELULAR: return "Com um celular pareado, a Busca e o Spotlight chamam o celular em vez de mostrar o teclado. Perguntar (padrão): a TV pergunta na primeira vez. Vale só nesta TV.";
    case AJ_CALIBRAR: return "Duas perguntas rápidas para acertar a luz do fundo e o brilho do texto nesta TV.";
    case AJ_LUZ_FUNDO: return "Quanto da cor da arte aparece no fundo da Home Dinâmica.";
    case AJ_TEXTO_BRILHO: return "Deixa os textos do app mais suaves ou mais claros nesta TV.";
    case AJ_CARTAO_FORMA: return "A forma dos cartões nas fileiras de filmes e séries. As fileiras que você já mudou uma a uma, segurando OK num cartão, ficam como estão.";
    case AJ_CARTAO_ACAB: return "Padrão: arte com sombra no foco. Cristal: vidro com luz na borda e texto sobre a arte desfocada. Projeção: o Cristal com a luz do cartão em foco caindo embaixo dele.";
    case AJ_EXPANDIR: return "O cartaz em foco cresce e abre a arte deitada atrás dele depois de um instante parado.";
    case AJ_EXPANDIR_ATRASO: return "Quanto tempo o foco precisa ficar parado antes de o cartaz expandir.";
    case AJ_FOCO_TRAILER: return "Com o foco parado num cartaz, o trailer toca no destaque depois da espera da expansão. Tela cheia: no lugar da arte do destaque, com a Home no lugar. No card: dentro do cartaz; pôster em pé só com Expandir pôster ao focar.";
    case AJ_NAV_RAPIDA: return "Andar de lado numa fileira não espera a animação terminar. Serve para controle que repete rápido.";
    case AJ_BORDA_FOCO: return "O anel colorido que marca o cartaz em foco na Home. Desligado, o foco fica só pelo tamanho do cartaz.";
    case AJ_PROF: return "Dá relevo aos cartazes: borda iluminada e um reflexo que acompanha o foco.";
    case AJ_PROF_BORDA: return "Quanto a borda do cartaz em foco acende.";
    case AJ_PROF_BRILHO: return "Quanto o reflexo passa por cima da arte do cartaz em foco.";
    case AJ_PROF_COBERTURA: return "Que parte da volta do cartaz a borda iluminada percorre.";
    case AJ_PROF_POSTERS: case AJ_PROF_CW: case AJ_PROF_EPS:
    case AJ_PROF_ELENCO: case AJ_PROF_TRAILERS:
      return "Onde o relevo é aplicado. Desligar em alguns lugares alivia o desenho sem perder o efeito onde ele importa.";
    case AJ_LARGURA_DP: return "Ajusta a largura dos pôsteres nas fileiras que usam o tamanho personalizável.";
    case AJ_RAIO_DP: return "Controla o arredondamento dos cantos dos pôsteres.";
    case AJ_QUALIDADE_IMG: return "Quanto de pixel a arte carrega. Alta pede a versão grande de cada imagem e gasta mais memória; Baixa pede a menor, carrega antes e cabe em TV com pouca RAM.";

    // --- Interface e conta
    case AJ_IDIOMA: return "Idioma de toda a interface. Automático segue a sua conta e, sem ela, o idioma da TV. Não muda o idioma das legendas nem do áudio.";
    case AJ_GPU_EFEITOS: return "Efeitos funcionam em qualquer resolução. Automático adapta; Completos mantém tudo; Leves reduz brilho e desfoque; Mínimos reduz mais.";
    case AJ_FONTE_UI: return "Altera a tipografia dos menus. A fonte das legendas é escolhida separadamente no player.";
    case AJ_HERO_TAMANHO: return "Aumenta a logo e as informações do destaque da Home: tipo, gênero, ano, duração, nota do IMDb e sinopse. Vale só nesta TV.";
    case AJ_HERO_SINOPSE_TAM: return "Aumenta apenas as sinopses. Na página do título, abra Mais opções › Ler sinopse para ler o texto completo.";
    case AJ_TAMANHO_UI: return "90% deixa tudo menor e mostra mais na tela. 115% aumenta os textos pequenos. Automático usa 115% em TVs de até 43 polegadas. Vale só nesta TV.";
    case AJ_INTERFACE_MODO: return "Automático usa TV em aparelhos Android TV e Mobile nos demais aparelhos. TV mantém a interface do controle remoto; Mobile usa toque em retrato ou paisagem. A escolha fica salva só neste aparelho.";
    case AJ_TAMANHO_AJUSTES: return i18n("Muda só o tamanho dos Ajustes nesta TV. O padrão é 100%.");
    case AJ_NT_ORDEM: return "Esquerda e direita escolhem subir ou descer; OK move.";
    case AJ_DET_ESPACO: return i18n("Margem lateral e vãos entre as fileiras e os cartões da página do título. Normal é o de sempre; Confortável dá folga em TVs com overscan. Vale só nesta TV.");
    case AJ_FOCO_ESTILO: return "Como o item em foco aparece nos Ajustes, nas folhas e no teclado. Claro: branco, visível em qualquer sala. Discreto: não muda de cor, só cresce.";
    case AJ_ESCALA_TEXTO: return i18n("Muda o tamanho dos textos, botões e componentes da home, do título e da biblioteca. Os pôsteres mantêm o tamanho escolhido nas fileiras. O padrão é 85%.");
    case AJ_LAYOUT_AJUSTES: return "Painel mostra uma prévia ao lado das opções. Lista põe as categorias e as opções uma embaixo da outra, com a explicação logo abaixo da linha em foco.";
    case AJ_TEMA: return "Cor do botão em foco e das marcas de estado. Os claros levam texto escuro, os profundos texto branco — sempre a 4,5:1 ou mais.";
    case AJ_VIDRO_OPAC: return "Teste: quanto os painéis de vidro deixam a arte aparecer. O valor do meio é o de hoje; menos é mais transparente, mais é mais escuro e fácil de ler.";
    case AJ_VIDRO_QUALIDADE: return "Quanto o vidro custa na GPU desta TV. Automática (padrão): vidro fosco com desfoque; se a TV engasgar, passa sozinha ao vidro esfumaçado até reiniciar o app. Desempenho: vidro esfumaçado em todo lugar, sem desfoque. Alta: sempre o desfoque. Vale só nesta TV.";
    case AJ_VIDRO_FOSCO: return "Teste: põe a arte borrada atrás de cada painel de vidro, como um vidro jateado. Onde não há arte borrada, o vidro fica como sempre.";
    case AJ_FUNDO:
      return layout_tv_ativo()
        ? "O que aparece atrás dos painéis. Arte: a imagem do título, nítida. Arte borrada: a imagem do título desfocada. Luz ambiente: superfície suave tingida pela cor de destaque. Em Sólido os painéis são opacos."
        : "O que fica atrás dos painéis. Arte: a imagem do título, nítida. Arte borrada: a imagem do título desfocada. Frost: superfície fosca tingida pela cor de destaque. Com a interface de vidro desligada os painéis são opacos e o efeito é pequeno.";
    case AJ_P2P_LIGADO:
      if (!lig(AJ_P2P_LIGADO)) return "Ligando, libera conexão P2P, testes de servidor e armazenamento em disco suportado.";
      // Com o motor neste pacote o aviso diz o que a TV passa a fazer (baixar
      // e COMPARTILHAR), o teto de disco e o risco legal.
      if (p2pmotor_disponivel())
        return "Experimental. Deixa escolher, na lista de fontes, torrents que o add-on manda sem link (P2P). Sem endereço de servidor, a própria TV baixa o torrent e compartilha pedaços com outras pessoas enquanto toca, guardando o que baixa no armazenamento (nunca mais que metade do espaço livre) e apagando tudo ao fechar o player. O automático nunca escolhe P2P. Baixar ou compartilhar conteúdo sem autorização pode ser ilegal no seu país: a responsabilidade é sua.";
      // Com a ajuda da casa valendo, "sem servidor, deixe desligado" manda o
      // usuario desligar justamente o que faz a TV procurar um ajudante.
      if (ajustes_casa_usar())
        return "Experimental. Deixa escolher, na lista de fontes, torrents que o add-on manda sem link (P2P). Esta TV não baixa nada: toca por um servidor de streaming do Stremio na sua rede (PC, NAS ou Docker) ou, sem endereço de servidor, por outro aparelho com Nuvio que esteja ajudando. O automático nunca escolhe P2P. Sem nenhum dos dois na rede, deixe desligado.";
      return "Experimental. Deixa escolher, na lista de fontes, torrents que o add-on manda sem link (P2P), tocando-os por um servidor de streaming do Stremio que você roda na sua rede (PC, NAS ou Docker). A TV não baixa nada. O automático nunca escolhe P2P. Sem servidor na rede, deixe desligado.";
    case AJ_P2P_URL:
      if (p2pmotor_disponivel())
        return "Opcional. Vazio, a TV baixa sozinha. Com o IP e a porta de um servidor de streaming do Stremio na sua rede (por exemplo 192.168.1.5:11470), quem baixa é ele e a TV só toca.";
      return "IP e porta do servidor de streaming do Stremio na sua rede, por exemplo 192.168.1.5:11470. Em Docker: docker run -p 11470:11470 stremio/server.";
    case AJ_CASA_USAR: return "Experimental. Uma TV que não baixa torrents sozinha procura na rede local outro aparelho com Nuvio que esteja ajudando e toca o torrent por ele. Vale com o P2P ligado e sem endereço de servidor.";
    case AJ_CASA_AJUDAR: return "Experimental. Este aparelho baixa torrents a pedido de outras TVs com Nuvio na mesma rede e entrega o vídeo a elas. Abre uma porta na rede local: qualquer aparelho da sua rede pode pedir. Um pedido por vez, só com o app aberto.";
    case AJ_JF_LIGADO:
      if (!lig(AJ_JF_LIGADO)) return "Ligando, libera o assistente guiado e a entrada em Jellyfin, Emby e Plex nesta TV e neste perfil.";
      return "Experimental. Mostra na Home e nas buscas os filmes e séries do seu Jellyfin, Emby ou Plex e toca por eles. Os tokens ficam só nesta TV e neste perfil.";
    case AJ_SRV_GUIADO: return "Um assistente guiado conecta Jellyfin, Emby ou Plex passo a passo: escolha o serviço, conecte, entre e selecione as bibliotecas. O token fica só nesta TV e neste perfil.";
    case AJ_DEBRID_LIGADO:
      if (!lig(AJ_DEBRID_LIGADO)) return "Ligando, libera o escopo compartilhado/por perfil e os provedores Real-Debrid, TorBox, Premiumize e AllDebrid.";
      return "Ativa o uso de contas e chaves Debrid nas fontes. Desligado, as chaves continuam salvas mas não são usadas.";
    case AJ_ADDONS_LIGADO:
      if (!lig(AJ_ADDONS_LIGADO)) return "Ligando, libera o gerenciamento de add-ons, plugins e preferências do perfil principal.";
      return "Ativa os add-ons instalados. Desligado, a configuração permanece salva mas eles não participam da busca.";
    case AJ_LEG_ESTILO_LIGADO:
      if (!lig(AJ_LEG_ESTILO_LIGADO)) return "Ligando, libera o estilo da legenda principal: tamanho, fonte, cor, fundo, posição e atraso.";
      return "Aplica o estilo personalizado na legenda principal. Desligado, o estilo continua salvo e o player usa o padrão.";
    case AJ_EM_SERVIDOR: return "Abre a configuração guiada do Emby para informar o endereço do servidor.";
    case AJ_EM_ENTRAR: return "Abre o login guiado do Emby com usuário e senha. A senha só vai ao servidor e nunca é guardada; fica só um token nesta TV e neste perfil.";
    case AJ_EM_SAIR: return "Pede o OK duas vezes na linha. Encerra a sessão no Emby e apaga o token desta TV.";
    case AJ_PX_ENTRAR: return "Abre o vínculo guiado do Plex com código de 4 letras em plex.tv/link. Nada é digitado nesta TV; só um token fica aqui.";
    case AJ_PX_SERVIDOR: return "Alterna entre os servidores da sua conta Plex ou abre a escolha guiada de servidor.";
    case AJ_PX_SAIR: return "Pede o OK duas vezes na linha. Apaga os tokens do Plex desta TV; o aparelho continua listado em plex.tv/devices até você remover.";
    case AJ_JF_SERVIDOR: return "Abre a configuração guiada do Jellyfin para informar endereço e entrar com Quick Connect ou usuário e senha.";
    case AJ_JF_ENTRAR: return "Abre a entrada guiada do Jellyfin (Quick Connect quando permitido, ou usuário e senha). A senha nunca é guardada; fica só o token nesta TV.";
    case AJ_JF_SAIR: return "Pede o OK duas vezes na linha. Encerra a sessão no Jellyfin e apaga o token desta TV.";
    case AJ_DEBRID_AD: case AJ_DEBRID_RD: case AJ_DEBRID_TB: case AJ_DEBRID_PM:
      return "Abre a folha do provedor para conectar por QR (já pré-selecionado), digitar a chave na TV, testar a conta agora ou remover a chave local.";
    case AJ_DEBRID_RD_TESTAR: case AJ_DEBRID_TB_TESTAR: case AJ_DEBRID_PM_TESTAR: case AJ_DEBRID_AD_TESTAR:
      return "Consulta dentro da folha do provedor se a chave vale e se a conta é premium. O resultado fica isolado por provedor.";
    case AJ_PERFIL_INFANTIL: return "Marca o perfil em uso como infantil. No Assistir Juntos, o servidor só aceita salas com quem a conta já conhece e o chat livre do celular fica desligado. A marca é só deste perfil, nesta TV. Se o perfil tem PIN, pede o PIN para mudar.";
    case AJ_AMIGOS_PERFIS: return "Escolha um perfil para adicionar aos seus amigos.";
    case AJ_PERFIL_PESQ: return "Desligado por padrão. Ligado, outras pessoas do Nuvio podem te achar pelo apelido e ver o que você escolher mostrar: bio, gêneros favoritos, foto e o que assistiu recentemente. Nunca aparecem e-mail, conta, add-ons nem aparelho. Desligar apaga o perfil do servidor na hora.";
    case AJ_PERFIL_EDITAR: return "Apelido, bio, gêneros e o que mostrar no perfil; a atividade compartilhada só com amigos (desligada por padrão); pedidos de amizade recebidos e a lista de bloqueados.";
    case AJ_P2P_LIMITE: return "Quanto do armazenamento da TV o P2P pode usar enquanto toca; Automático usa até metade do espaço livre. Se o vídeo for maior, ele continua tocando e a TV guarda só o trecho perto de onde você está (em pendrive FAT ou exFAT, ele para no limite).";
    case AJ_P2P_DESTINO: return "Onde o motor P2P guarda o cache temporário enquanto toca. Interno usa o armazenamento da TV; Pendrive USB tenta um pendrive conectado e, se não houver ou falhar, volta para o interno. Não é download offline.";
    case AJ_P2P_TESTAR: return "Pergunta ao servidor se ele responde e qual a versão. Funciona mesmo com o P2P desligado, para conferir o endereço antes de ligar.";
    case AJ_CURADORIA_URL: return "A fileira Herói mostra um único cartão do tamanho da fileira. Com este endereço, o título vem da curadoria do Nuvio Legacy (um JSON com imdb e texto); sem resposta, o primeiro título da fileira. Vazio desliga.";
    case AJ_NUVIO_BACKEND_URL: return "Endereço https do servidor Nuvio usado por recomendações e serviços desta build. Só aceita https, ou http em IP de rede local. Vazio volta ao padrão da build.";
    case AJ_POSTER_PROV: return "Troca os cartazes retrato por um pronto de um serviço externo, com notas, selos 4K/HDR e faixa Top 10 no próprio cartaz. SpatialPosters (instância pública ou a sua), RPDB (com chave) ou um modelo de URL seu. Só cartazes de card: o destaque e os fundos não mudam. Se o serviço não responde, volta ao cartaz normal.";
    case AJ_POSTER_INST: return "Endereço da instância do SpatialPosters. Vazio usa a pública (spatial-posters.vercel.app), que é gratuita e compartilhada; para muitos cartazes, rode a sua com Docker.";
    case AJ_POSTER_TOKEN: return "Opcional. Token de configuração do SpatialPosters, ou o endereço do manifest colado inteiro. Um token completo costuma ter mais de 500 letras e não cabe aqui; prefira os parâmetros curtos ao lado ou os padrões da sua instância.";
    case AJ_POSTER_EXTRA: return "Opcional. Ajustes curtos do cartaz, no formato do SpatialPosters, por exemplo bs=vetro&side=right (selo de vidro, faixa à direita). O idioma da interface já vai sozinho.";
    case AJ_POSTER_CHAVE: return "Sua chave do RPDB (ratingposterdb.com). Fica só nesta TV e nunca aparece nos registros.";
    case AJ_POSTER_MODELO: return "Endereço com {imdb}, {tmdb}, {type} (movie ou series) e {tipo_tmdb} (movie ou tv), por exemplo https://meu.servidor/{type}/{imdb}.jpg. Quem não tiver o dado que o modelo pede fica com o cartaz normal.";
    case AJ_POSTER_TESTAR: return "Baixa o cartaz de um filme conhecido com a configuração atual e mostra se deu certo. O primeiro cartaz de cada título é montado no servidor e pode levar alguns segundos.";
    case AJ_COLECAO_EXIBICAO: return "Vale para coleções sem escolha própria neste perfil. Automático mantém a exibição original. Em Exibição, escolha Padrão para seguir este ajuste novamente.";
    case AJ_MURAL_TITULOS: return "Ligado (padrão): cada ladrilho do Mural mostra o nome do título. Desligado: o nome fica só no painel da direita. Vale só nesta TV.";
    case AJ_HOME_RTL: return "Os títulos começam à direita. Use a seta para a esquerda para avançar.";
    case AJ_HOME_LAYOUT: return "Moderna: destaque atrás das fileiras. Padrão: destaque num banner no topo. Dinâmica: estilo Apple TV, com destaques grandes e Top 10.";
    case AJ_VIDRO:
      if (layout_tv_ativo())
        return "Automática adapta os painéis entre vidro fosco, vidro translúcido ou sólido para manter a fluidez da TV. Sólido usa painéis opacos em toda a interface.";
      if (!lig(AJ_VIDRO)) return "Ligando, libera opções de contorno, opacidade, vidro fosco e qualidade de render.";
      return "Painéis, botões e menus viram ilhas translúcidas que deixam a arte aparecer. Desligado, as mesmas ilhas ficam opacas. Só muda o visual; nada muda de lugar.";
    case AJ_PROVEDORES_ESCOPO: return "Define onde valem as chaves Debrid locais desta TV, os filtros de fontes e os limites/ordem de failover (não altera chaves da conta Nuvio). Compartilhada divide neste aparelho; Separada guarda uma cópia deste perfil.";
    case AJ_AJUSTES_DO_PRINCIPAL: return "Ligado, este perfil secundário usa a mesma personalização local do perfil principal e herda ajustes ainda não salvos. Desligado, mantém apenas os ajustes próprios deste perfil.";
    case AJ_ADDONS_PRINCIPAL: return "Os outros perfis desta conta usam os add-ons do perfil principal. Desligado, cada perfil usa os seus — a não ser que a conta já diga para usar os do principal.";
    case AJ_VIDRO_CONTORNO: return "Traço sutil opcional na borda dos painéis, controles e linhas em foco (desligado por padrão). Cartazes nunca recebem contorno.";
    case AJ_NT_EP: return "Qual nota aparece nos cartões de episódio. Como na linha do título segue os interruptores de Notas (IMDb, Trakt, TMDB). Só nesta TV.";
    case AJ_ARTE_TOM: return "Vívido mantém as cores da arte. Claro usa tons pastel da mesma cor, com texto contrastante. Só nesta TV.";
    case AJ_COR_LOGO: return "Com um tema dinâmico, a cor sai do logo do título em vez da arte de fundo. Logo branco ou preto usa a arte.";
    case AJ_MANTER_VIDEO: return "Mantém o player pausado pelo tempo escolhido. Usa memória e decoder; o trailer espera. Desligado por padrão.";
    case AJ_RETOMADA_MORNA: return "Ligado por padrão: mesma fonte e posição, sem prender o player. Prepara a conexão ao focar Retomar. Disco e último quadro no Android.";
    case AJ_MANTER_PRAZO: return "Sem limite não vence pelo relógio. Outro vídeo, perfil, pouca memória, suspensão ou saída do app liberam o player.";
    case AJ_ESMAECER: return "Quanto tempo sem apertar nada até a tela escurecer e entrar o descanso. Qualquer tecla acorda (a primeira só acorda, não faz nada). Nunca com o filme tocando; com ele pausado, a tela só escurece.";
    case AJ_DESCANSO_ESTILO: return "Vitrine mostra títulos do catálogo em tela cheia, um de cada vez; OK abre o que está na tela. Relógio mostra a hora grande e a próxima estreia da Agenda. Só escurecer apaga a tela quase toda, com um relógio pequeno. Nos três nada fica parado no mesmo lugar.";
    case AJ_DESCANSO_FONTE: return "De onde a vitrine tira os títulos: o catálogo inteiro, só o que está na sua lista e em Continuar assistindo, ou as escolhas do Sense, cada uma com o motivo desenhado. Nas do Sense, Esquerda e Direita passam sem acordar a TV e OK toca.";
    case AJ_PROPORCAO_PADRAO: return "Como a imagem do filme ocupa a tela quando o vídeo começa. Último usado mantém o que você escolheu por último no player. Os outros modos valem em todo vídeo, e você ainda pode trocar durante a reprodução com a tecla 0 ou o botão Proporção. Em TVs que não recortam a imagem, os modos de zoom caem para Original.";
    case AJ_HDR_UI: return "Com HDR ou Dolby Vision, a interface fica esbranquiçada. Automático reduz o branco em um quinto e adensa os vidros, só com HDR ativo. Onde o player não informa o HDR, não muda nada.";
    case AJ_BRILHO_PLAYER: return "Escurece os controles, o título e a barra do player (as legendas não mudam). Com o filme tocando e a barra parada, ela ainda baixa um degrau até você apertar uma tecla.";
    case AJ_BUSCA_CINEMETA: return "Só a busca. Ligado (padrão): consulta o catálogo do Nuvio e, se ele falhar, o Cinemeta; um add-on Cinemeta instalado também responde. Desligado: o Cinemeta fica de fora da busca. Não mexe nas fileiras da Home (use Fileiras da Home) nem na ficha do título.";
    case AJ_BUSCA_NUVIO: return "Onde ficam os resultados do catálogo do Nuvio (os grupos Filmes e Séries da busca). Primeiro (padrão): antes dos seus add-ons. Por último: depois deles, para os seus resultados virem na frente. Desligado: a busca não consulta o catálogo do Nuvio. O Continuar assistindo não muda.";
    case AJ_BUSCA_ORIGEM: return "Ligado (padrão): cada grupo de resultados diz de qual fonte veio, como de AIOMetadata. Desligado: só o nome do grupo. Com uma única fonte de busca ativa, a fonte nunca aparece.";
    case AJ_CONQ_LIGADO: return "Ligado (padrão): o Nuvio guarda suas conquistas neste perfil e mostra a tela Perfil › Conquistas. Desligado: nada novo é contado nem avisado, e as trilhas e listas funcionam do mesmo jeito. O que já foi ganho fica guardado.";
    case AJ_CONQ_AVISO: return "Ligado (padrão): quando uma conquista é ganha, um aviso pequeno aparece depois dos créditos, sem tirar o foco do que você está fazendo. Desligado: ela só aparece na tela de conquistas.";
    case AJ_CONQ_DICAS: return "Ligado (padrão): conquistas secretas mostram uma dica curta. Desligado: elas só aparecem com nome e dica depois de ganhas.";
    case AJ_ENQUETES: return "Ligado, o Nuvio pode convidar você a votar numa enquete curta na ilha do relógio. Desligado, nenhuma aparece. A escolha fica na sua conta.";
    case AJ_RELOGIO: return "Desligado, a pílula do relógio não fica na tela em repouso. Os avisos continuam saindo dela: ela aparece só para o aviso e some depois.";
    case AJ_SAIDA_PLAYER: return "Ao sair de um filme ou episódio no meio. Home: o vídeo encolhe até a pílula do relógio, que fica com o título para você retomar (CH+). Página do título: volta para onde você estava. Só vale com o relógio na tela; terminar o título segue para o próximo episódio como sempre.";
    case AJ_TAM_MAX: return "Na escolha automática, fontes maiores que este tamanho ficam para o fim da fila. Serve para quem tem franquia de internet limitada. Só vale para arquivos com tamanho conhecido; se só houver fontes fora da faixa, a melhor delas ainda toca.";
    case AJ_FONTE_ESCOPO: return "De onde o automático pode tocar: todas as fontes, só os add-ons instalados ou só os plugins ligados. Fica no seu perfil.";
    case AJ_FONTE_ADDONS_PERM: return "Os add-ons que o automático usa primeiro, como os do seu idioma. Nenhum marcado = todos. A lista de fontes continua mostrando tudo.";
    case AJ_FONTE_PLUGINS_PERM: return "Os plugins que o automático usa primeiro. Nenhum marcado = todos os plugins ligados.";
    case AJ_FONTE_OUTROS: return "Ligado: sem fonte nos permitidos dentro da espera, o automático usa os outros. Desligado: só os permitidos; sem fonte neles, a lista de fontes abre.";
    case AJ_FONTE_REGEX: return "Compara uma regex com o nome, a descrição e o add-on de cada fonte, sem diferenciar maiúsculas. Exigir: só toca o que casa. Preferir: o que casa vem primeiro.";
    case AJ_FONTE_REGEX_PADRAO: return "O padrão da regex, como no Nuvio oficial. Ex.: ESP|Latino|Castellano. Dá para digitar pelo celular. Um padrão inválido é ignorado.";
    case AJ_FONTE_ORDEM: return "A ordem dos add-ons e plugins no automático: suba e desça cada um. Quem fica fora da ordem vem depois de todos. Só vale com a opção Usar a ordem ligada.";
    case AJ_FONTE_ORDEM_USO: return "Não: a escolha de sempre. Para desempatar: na mesma faixa de qualidade e no mesmo grupo, vence o add-on mais cedo na ordem, sem fazer esperar. Ordem estrita: toma a melhor fonte válida do primeiro add-on da ordem que tiver uma, respeitando teto, tamanho e regex, mesmo que um add-on mais abaixo tenha qualidade maior; decide assim que ele responde. Fontes acima do teto ficam por último.";
    case AJ_FONTE_REGEX_MODELO: return "Padrões prontos: idiomas como os add-ons escrevem, áudio MULTI ou DUAL, 4K e Remux. Escolher um troca o padrão da regex.";
    case AJ_ESPACO_FILEIRAS: return "O espaço vertical entre uma fileira da Home e a seguinte. Com menos cabem mais fileiras na tela, com mais a Home fica mais arejada.";
    case AJ_ESPACO_TITULOS: return "O espaço horizontal entre os cartazes de uma fileira da Home.";
    case AJ_TUNNELING: return "Sincronização de áudio e vídeo por hardware. Pode melhorar a reprodução em alguns aparelhos Android TV. Vale a partir do próximo vídeo.";
    case AJ_KIT_HOME: return "Um kit é um conjunto pronto de fileiras de coleções, feito por alguém e publicado num link. Ele só acrescenta fileiras à Home deste perfil nesta TV: não instala add-on nem muda ajuste. Fonte de add-on que você não tem fica de fora. Endereço vazio remove o kit.";
    case AJ_KIT_HOME_REMOVER: return "Pede o OK duas vezes. Remove o Kit de Home deste perfil nesta TV.";
    case AJ_BARRAS_PRETAS: return "Pinta de preto a área fora do vídeo (tarjas). Útil em HDR/Dolby Vision quando o fundo vaza cor. Vale no player Android TV.";
    case AJ_ASS_MOTOR: return "Motor de legendas ASS desta TV. Ligado usa o motor novo (libass NEON); Desligado volta ao motor anterior. Vale para arquivos com legenda ASS/SSA.";
    case AJ_TV_HOME: return "Mostra Continuar assistindo e o canal Nuvio no Android TV. Perfis infantis ficam ocultos. Desligar remove os itens publicados. Vale só nesta TV.";
    case AJ_AFR: return "Troca a taxa de atualização da TV para a do vídeo (24 Hz, 50 Hz...), reduzindo trepidação. Automático aplica a melhor correspondência ao abrir o vídeo e restaura ao sair; se a TV não oferecer um modo compatível, nada muda. Só Android TV.";
    case AJ_HDR_INTERFACE: return "HDR experimental para os menus. Branco limitado a 203 nits. Reinicie o app após mudar. Sem suporte, usa SDR.";
    case AJ_AMPLIAR_UI: return "Só vale com a resolução em 1080p ou 720p: o app amplia a interface para a tela (usa mais GPU). Na Automática e na 4K quem amplia é a TV. Reinicie o app depois de mudar.";
    case AJ_AUDIO_NORMALIZAR: return "Normaliza áudio convertido de DTS para PCM e áudio do player Android. Não se aplica ao áudio nativo AAC/AC3 no webOS ou Tizen.";
    case AJ_ANDROID_ESTEREO: return "Desligado mantém o som atual. Ligado mistura PCM multicanal em estéreo, desativa passthrough e tunneling e vale no próximo vídeo.";
    case AJ_AUDIO_OFFSET: return "Positivo atrasa; negativo adianta. Só áudio convertido, a partir do próximo vídeo.";
    case AJ_AMPLIACAO_ALGO: return "Como o app amplia a interface para a tela. Automático escolhe sozinho; SGSR nítido e FSR 1 usam mais GPU. Vale na hora.";
    case AJ_AMPLIACAO_NITIDEZ: return "Reforço de contorno do SGSR nítido e do FSR 1. 0 desliga.";
    case AJ_TAM_MIN: return "Na escolha automática, fontes menores que este tamanho ficam para o fim da fila. Se for maior que o tamanho máximo, o mínimo é ignorado. Só vale para arquivos com tamanho conhecido; se só houver fontes fora da faixa, a melhor delas ainda toca.";
#ifdef NV_TPK
    case AJ_DTS_AC3: return "Esta TV não toca DTS nem TrueHD: o app converte o som na hora. 5.1 (Dolby Digital) mantém o surround para barra de som e receiver; 7.1, Atmos e DTS:X viram 5.1, sem os objetos. Estéreo (AAC) serve qualquer TV. Desligado: esses vídeos tocam sem som, como antes. Vale a partir do próximo vídeo.";
#else
    case AJ_DTS_AC3: return "Como o áudio DTS é entregue à TV quando o app o converte (só na LG). Estéreo (AAC) é o modo provado e serve qualquer TV. 5.1 (Dolby Digital) mantém o som surround para barra de som e receiver por ARC/eARC; vale a partir do próximo vídeo.";
#endif
    case AJ_PS_TAMANHO: return "Tamanho dos avatares na escolha de perfil: Pequeno, Médio (o de sempre) ou Grande.";
    case AJ_PS_CONTINUAR: return "Ligado, cada perfil mostra na escolha de perfil o cartão com o que ele estava assistindo. Desligado, a tela mostra só os perfis.";
    case AJ_HIST_CONTA: return "Ligado (padrão): o que você assiste neste perfil sobe para a conta Nuvio, com o progresso e os vistos. Desligado: nada disso é enviado à conta; o Trakt e o Simkl vinculados a este perfil continuam recebendo. Vale só para este perfil.";
    case AJ_SOCIAL: return "Ligado (padrão): amigos, atividade deles e recomendações. Desligado: tudo isso some, com a fileira de amigos da Home, e o app para de falar com o serviço social. Salvos e Avisos continuam. Vale só para este perfil.";
    case AJ_DV_MKV: return "Arquivos MKV em Dolby Vision perfil 5 ou 8 tocam com o Dolby Vision ligado, em vez de HDR10. O áudio Dolby Digital e Dolby Digital Plus vai direto para a TV. Se a conexão não acompanhar, o vídeo continua em HDR10. Só em TVs LG com webOS 4 ou mais novo.";
    case AJ_MP4_BD_TEST: return "Experimental: recupera a reprodução de arquivos MP4 Dolby Vision compatíveis. Desligado por padrão. Reabra o vídeo após alterar este ajuste.";
    case AJ_DV7: return "Converte MKV Dolby Vision perfil 7 para 8.1. Mantém o vídeo base e os metadados dinâmicos; descarta a camada de melhoria, incluindo FEL. Vale para o próximo vídeo.";
    case AJ_DV_AUDIO: return "Experimental: converte o áudio do Dolby Vision. Pode perder surround e Atmos. Vale no próximo vídeo.";
    case AJ_DV7_MAPPING: return "Experimental: na conversão de Dolby Vision perfil 7, preserva as curvas de mapeamento originais do RPU em vez de reescrevê-las para 8.1 padrão. A camada de melhoria continua descartada. Vale a partir do próximo vídeo.";
    case AJ_HDR10P_STRIP: return "Remove os metadados dinâmicos de HDR10+ dos vídeos HEVC: no Android TV o app limpa a entrada do decodificador; na LG e na Samsung vale nos vídeos convertidos pelo app. No caminho Dolby Vision da LG a remoção é automática. Sem HDR10+ a TV não entra nesse modo; o HDR10 estático (cores e brilho) continua. Vale a partir do próximo vídeo.";
    case AJ_CW_RETIDO_TAMBEM: return "Quando o título está na ilha ou em Retomar agora, mostra também na fileira Continuar assistindo.";
    case AJ_EP_TAMANHO: return "Pequeno, Médio (padrão) ou Grande. Só vale no layout Moderno, na página de séries. Vale só nesta TV.";
    case AJ_ABERTURA_ADDON: return "Desligado (padrão): a tela Cinema mostra só a arte, o logo e a barra. Ligado: o nome do add-on aparece sob a barra. Vale só nesta TV.";
    case AJ_TELA_ABERTURA: return "Cinema (padrão): a arte e o logo do título ficam na tela até o vídeo entrar. Detalhada: a fonte, o add-on e cada passo da abertura. Na Cinema, Para cima ou Para baixo mostra os detalhes. Vale só nesta TV.";
    case AJ_TITULO_FIL: return "Como o título de cada fileira da Home aparece. Clássico (padrão): só o texto. Ilha: numa pílula de vidro. Editorial: com uma linha de categoria acima. Acento: com um ponto de destaque. Vale só nesta TV.";
    case AJ_FUNDO_DIN: return "O fundo do layout Dinâmica. Cinza: o cinza escuro da Apple TV, sempre o mesmo. Cor: uma cor sua, fixa. Imersivo: acompanha a arte do título, em tons suaves e com troca lenta. Vale só nesta TV. Cinza escuro: degradê grafite quase preto, fixo. Brilho: quase preto com um brilho da cor da arte atrás das fileiras.";
    case AJ_PALCO_FUNDO: return "Palco na Moderna e na Dinâmica (Apple TV), com artes de fundo, nunca o cartaz. Cortina (padrão): arte à direita com o logo; Aura: arte desfocada; Tríptico: três artes; Monumento: arte no tom do app; Preto: só cartazes e ficha; Como está: destaque completo; Só arte: sem texto no topo. Sem arte de fundo, usa Preto. Só neste aparelho.";
    case AJ_FUNDO_DIN_COR: return "A cor do fundo da Dinâmica, escurecida para o texto continuar legível. Vale só nesta TV.";
    case AJ_ABERTURA_ESTILO: return "Como a tela de abertura se organiza. Centro (padrão): o logo no meio e o anel de progresso embaixo dele. Canto: o logo no canto inferior esquerdo, com o anel pequeno embaixo dele. Vale só nesta TV.";
    case AJ_MENU_CARTAZ: return "Ligado (padrão): o menu de contexto traz o cartaz ampliado com logo, notas e sinopse, e a Home continua atrás. Desligado: só a lista de ações ao lado do cartaz, sem ampliar. Vale só nesta TV.";
    case AJ_ABERTURA_FUNDO: return "O fundo da tela Cinema da abertura. Desligado: preto. Arte (padrão): o backdrop do título, nítido, com véu escuro. Arte borrada: o mesmo backdrop, desfocado e escurecido, como sempre. Vale só nesta TV.";
    case AJ_PLR_CLASSIF: return "Ligado (padrão): no começo do filme, a ilha mostra a classificação indicativa e os avisos do guia parental (violência, nudez, palavrões). Desligado: o player não mostra nada disso.";
    case AJ_RELOGIO_PESO: return "Negrito deixa a hora do canto mais grossa. O tamanho da pílula não muda. Vale só nesta TV.";
    case AJ_RELOGIO_12H: return "Como a hora aparece no relógio, na tela de descanso, no fim do filme e no guia de TV: 18:30 ou 6:30 PM.";
    case AJ_RELOGIO_POS: return "Em que canto de cima fica a pílula do relógio e dos avisos. Automática fica à direita, em qualquer layout. Esquerda no layout Dinâmica fica ao lado da pílula do menu.";
    case AJ_AVANCADAS: return "Mostra, em todas as categorias, as opções técnicas marcadas como Avançado. Vale só para esta TV.";
    case AJ_LOGO_TRAILER: return "Para TVs OLED: não deixa a logo parada na tela enquanto o trailer toca.";
    case AJ_TRAILER_ZOOM_TPK: return "Amplia a imagem do trailer e libera os modos de recorte e zoom da proporção no player; em algumas TVs Samsung pode deixar a tela preta ou mostrar a tela inicial da TV.";
    case AJ_ESTAT_TAMANHO: return "Tamanho com que as Estatísticas ao vivo abrem pela Central de controle. Completo mostra todas as medidas; Compacto, as principais; Mínimo, uma linha fina. Lembrar o último reabre como você deixou. Com o painel aberto, OK troca o tamanho, Esquerda/Direita trocam o lado e Baixo fixa o painel no tamanho escolhido. Vale só nesta TV.";
    case AJ_ESTAT_LADO: return "O lado do player onde as Estatísticas ao vivo ficam, com a mesma margem das listas de Áudio e Legendas. Direita é o padrão. Com o painel aberto, Esquerda/Direita trocam o lado. Vale só nesta TV.";
    case AJ_PLAYER_EXTERNO: return "Escolha onde o vídeo toca: neste app, em um player instalado (VLC, MX Player...) ou perguntando a cada vez. O player externo não sincroniza o progresso.";
    case AJ_PLAYER_ANIME: return "Player só para anime (kitsu, MAL, AniList, ou animação japonesa). Igual ao Player usa a escolha acima. O player externo não sincroniza o progresso.";
    case AJ_BUFFER: return "Quanto vídeo o app guarda à frente. Automático é o de sempre; 64, 128 ou 256 MB ajudam arquivos 4K pesados e caem sozinhos se faltar memória na TV. No webOS vale para a conversão de DTS e Dolby Vision. Vale a partir do próximo vídeo.";
    case AJ_BUFFER_NATIVE_CONNECTIONS: return "Downloads HTTP do player da TV quando o app guarda o buffer. 1 (padrão) usa uma conexão contínua; 2, 3 ou 4 baixam trechos em paralelo, com pelo menos 64 MB de buffer e o mesmo limite de memória. Vale a partir do próximo vídeo.";
    case AJ_BUFFER_CONVERSION_CONNECTIONS: return "Downloads HTTP da conversão de DTS e Dolby Vision. 1 (padrão) usa uma conexão contínua, sem um novo pedido a cada trecho; 2, 3 ou 4 baixam trechos em paralelo. O limite de memória do buffer não muda. Vale a partir do próximo vídeo.";
    case AJ_BUFFER_DADOS: return "Mostra no player quanto do buffer está cheio, o total reservado, o trecho do arquivo já baixado, quantos segundos há à frente e o limite de conexões HTTP da sessão. Só aparece com o painel aberto.";
    case AJ_RAM_OVERLAY: return "Mostra no player a memória do app (uso e pico) e a memória livre da TV, atualizada uma vez por segundo.";
    case AJ_RAM_VERDE: return "O botão verde do controle liga e desliga a memória na tela do player. Desligado, o botão não faz nada no player.";
    case AJ_BUFFER_RAM_REDUZ: return "Quando a TV fica com pouca memória, o tamanho do buffer escolhido é reduzido automaticamente (256 vira 128, depois 64) para o app não ser fechado. Desligado, o app tenta o tamanho escolhido e a proteção mínima da TV continua valendo.";
    case AJ_FONTE_IDIOMA_AUDIO: return "Na escolha automática, fontes com o seu Idioma do áudio ou áudio duplo passam na frente na mesma resolução. Não é filtro: sem elas, a melhor das outras toca.";
    case AJ_MODO_NOITE:
      return modonoite_capacidade() == MN_CAP_PROCESSA
        ? "Sobe as vozes e segura os sons altos (Leve ou Forte). Não age com som em passthrough."
        : "Prefere a faixa estéreo do mesmo idioma quando disponível, deixando diálogos mais nítidos sem alterar o som da TV.";
    case AJ_CACHE_SEEK: return "Com retomada rápida, guarda só o último título por até 3 horas. Trocar de perfil ou pouco espaço apagam o trecho.";
    case AJ_ANIM: return "Use Reduzidas para movimentos mais discretos ao navegar pela interface.";
    case AJ_RESOLUCAO: return "Resolução controla a nitidez; efeitos controlam a velocidade. Automática nunca baixa para 720p. Reinicie após mudar a resolução; o vídeo não muda.";
    case AJ_PERFIL_ATIVO: return "Perfil em uso nesta TV. Trocar de perfil é feito na tela de perfis, ao abrir o app.";
    case AJ_SYNC: return "Estado da última troca de dados com a sua conta: add-ons, progresso, coleções e preferências.";
    case AJ_ADDONS: return "Abre a lista unificada de add-ons da sua conta para ativar/desativar nesta TV, escolher rota de reprodução, isentar filtros VOD, configurar ou sincronizar.";
    case AJ_PLUGINS: return "Scrapers em JavaScript dos repositórios de plugins do Nuvio, como mais uma fonte na lista, ao lado dos add-ons. Os repositórios vêm da sua conta. Desligado por padrão.";
    case AJ_TRAKT: return "Conecta a sua conta do Trakt para marcar o que assistiu e usar a sua lista.";
    case AJ_SIMKL: return "Conecta a sua conta do Simkl, uma alternativa ao Trakt para acompanhar séries.";
    case AJ_DIARIO_NUVEM: return "Guarda o seu Diário na sua conta do Nuvio Legacy, para não perder ao trocar de TV. Só você vê. Desligar apaga a cópia da conta.";
    case AJ_DISCORD: return "Mostra no seu perfil do Discord o que você está assistindo, com o cartaz e o tempo. Só sai alguma coisa enquanto um vídeo toca neste perfil.";
    case AJ_SAIR: return "Sai da conta nesta TV e apaga daqui a sessão, os add-ons e o progresso guardados.";
    case AJ_LIMPAR_CACHE: return "Remove arquivos temporários. Mantém perfis, contas, progresso e add-ons.";
    case AJ_ESPACO: return "Uso atual de memória pelo cache de imagens, não espaço ocupado no armazenamento da TV.";
    case AJ_TEX_MB: return "Quanta memória o cache de imagens pode usar. Automático escolhe pela RAM da TV. Um valor acima do que esta TV suporta é reduzido ao máximo dela — o painel ao lado mostra o teto em vigor.";
    case AJ_VERSAO_I: return "Versão do aplicativo. Esta informação não pode ser alterada.";
    case AJ_UPDATE_NOTIFICATIONS: return "Mostra os avisos e o painel de atualização quando uma versão nova existe. Desligado esconde os dois; você ainda pode procurar atualizações à mão aqui.";
    case AJ_ATUALIZAR:
      return atualizacao_nova()[0]
        ? "Abre o cartão da versão nova, com o que mudou e o botão de instalar."
        : "Procura agora uma versão nova do Nuvio. Se houver, abre o cartão com o que mudou e o botão de instalar. O app também confere sozinho a cada 6 horas.";
    case AJ_VER_REGISTRO: return "Abre o registro do app por cima desta tela, ao vivo: o mesmo painel do botão vermelho do controle, para quem não tem esse botão.";
#ifdef NV_ANDROID
    case AJ_BAIXAR_REGISTRO: return "Salva o registro desta sessão em um arquivo de texto, sem senhas nem chaves.";
#endif
    case AJ_MEDIDOR: return "Mostra quadros por segundo, o pior quadro e a memória dentro da ilha do relógio, atualizados a cada 3 s. Mínimo fica na linha da hora, Menor ganha uma segunda linha e Grande abre o painel completo. Quando a ilha mostra um aviso, o medidor se recolhe e volta depois.";
    case AJ_AVISO_LEGAL: return "Aviso legal";
    case AJ_GUIA: return "O que o Nuvio faz, em 12 capítulos. Cada recurso diz onde fica e tem um atalho para ele.";
    case AJ_FAROL: return "O que fazer quando algo não funciona, com o ajuste que resolve.";
    case AJ_FAROL_AVISOS: return FT_AVISOS_FAROL_DESC;
    case AJ_FAROL_RECOMENDAR: return FT_AJ_FAROL_RECOMENDAR_DESC;
    case AJ_FAROL_APRENDEU: return FT_AJ_FAROL_APRENDEU_DESC;
    case AJ_FAROL_ZERAR: return FT_AJ_FAROL_ZERAR_DESC;
    case AJ_FAROL_LLM_SO_ESTA_TV: return FT_AJ_FAROL_LLM_DESC;
    case AJ_SENSE_SEGURAR_ILHA: return FT_AJ_SENSE_SEGURAR_DESC;
    case AJ_SENSE_BYOK_PROVEDOR:
    case AJ_SENSE_BYOK_CHAVE:
    case AJ_SENSE_BYOK_APAGAR:
      return FT_SENSE_BYOK_SO_NESTA_TV;
    case AJ_DICASCONTROLE: return "Dicas do controle";
    case AJ_GRAV_LUGAR: return "Onde ficam as próximas gravações da TV ao vivo. O que já foi gravado fica onde está. Se o pendrive sair ou encher, a gravação continua nesta TV.";
    case AJ_CACHE_AUTO: return "Quando restar menos de 10% livre, apaga o cache de filmes. Gravações e arquivos seus nunca saem.";
    case AJ_COPIA_AJUSTES: return "Guarda no pendrive uma cópia por semana dos ajustes desta TV, com as quatro últimas. Senhas, chaves e contas não entram.";
    case AJ_TAILNET: return "Abre o NAS e o Jellyfin da sua casa de qualquer lugar, pela sua conta do Tailscale. Só o Nuvio entra nessa rede.";
    case AJ_COPIA_TRAZER: return "Aplica nesta TV a cópia mais nova do pendrive. Serve para quem trocou de TV.";
    case AJ_ARMAZENAMENTO: return "Mostra quanto espaço livre há nesta TV e no pendrive, e o que o Nuvio guarda em cada um. OK mede de novo.";
    case AJ_EQUIPAMENTOS: return "Mostra a saída de áudio em uso, os formatos informados pela TV, a tela, os acessórios conectados e permite testar os canais de som.";
    case AJ_CEL_CONECTAR: return "Conecte o celular para digitar, buscar e controlar esta TV. A página do Nuvio abre no navegador, sem instalar nada, e você permite com o controle.";
    case AJ_SESSAO_SALA: return "A TV mostra um código. Cada pessoa entra pelo celular, sem instalar nada, e diz sim ou não aos mesmos títulos. A TV abre o primeiro em que todos disseram sim.";
    case AJ_NOVIDADES20: return "O tour do que mudou na 2.0, capítulo por capítulo, com o que vale neste aparelho. Abre do começo.";
    case AJ_APOIAR: return "Se o Nuvio te ajuda e você quiser apoiar quem faz o app, aponte a câmera do celular para um dos códigos. É opcional: nada muda no app.";
    case AJ_LOG_REDE: return "Mostra o registro desta TV numa página da sua rede: abra o endereço abaixo no celular ou no computador, na mesma rede. Sem senhas nem chaves; endereços vão cortados no host. Desligue quando terminar.";
    case AJ_DIAGNOSTICS_QR: return "Ativa o cartão de baixar o registro no painel do registro (Azul/F10). Desligado por padrão. O registro normal continua ativo. A cópia temporária só é criada ao abrir.";
    case AJ_ENVIAR_LOG: return "Manda os últimos 200 KB do registro desta sessão (sem senhas nem chaves) para quem faz o app. Use quando algo estiver errado agora.";
    case AJ_LOGIN_CODIGO: return "Na tela de entrar, mostra 6 números ao lado do QR. Quem vai configurar esta TV de longe digita os números no endereço indicado e entra com a conta que vai ficar nesta TV. Desligado, a tela mostra só o QR.";
    case AJ_VAITOCAR: return "Ligado, o app conta para o servidor do Nuvio se o vídeo tocou ou falhou neste aparelho: modelo, sistema, formato do arquivo, codecs, HDR e resultado. Nunca o título, o endereço ou a fonte. Serve para um dia avisar o que toca em cada TV. Desligado, nada é enviado.";
    case AJ_ENVIO_AUTO: return "Ligado, o app manda o registro sozinho: o da sessão anterior ao abrir e o desta a cada minuto. Sem senhas nem chaves; serve para achar o que trava a Samsung. Desligue quando quiser.";
    case AJ_DIAGNOSTICO: return "Testa manifestos, fontes e artes dos add-ons, mede os tempos e aplica um perfil seguro de Qualidade ou Desempenho. O teste não marca títulos como assistidos.";
    case AJ_MENU_EXPLORAR: case AJ_MENU_GUIA: case AJ_MENU_AGENDA: case AJ_MENU_PERFIL: case AJ_MENU_ESPORTES:
      return "Desligado, o item some da barra lateral. Nada é apagado: ligue de novo para ele voltar.";
    case AJ_VELOCIDADE: return "Mede a velocidade dos seus add-ons e das fontes nesta TV e diz até quantos GB por filme e por episódio tocam sem travar. Não muda nenhum ajuste.";

    // --- Integracoes
    case AJ_TMDB_LIGADO:
      if (!ajustes_tmdb_ligado()) return "Ligando, libera idioma dos metadados, arte localizada, ficha técnica, elenco e recomendações.";
      return "O TMDB enriquece títulos com sinopse, elenco com foto, ficha técnica e trailers. Desligar corta tudo isso de uma vez.";
    case AJ_TMDB_IDIOMA: return "Idioma dos textos que o TMDB traz (sinopse, títulos). \"Da interface\" segue o idioma do app.";
    case AJ_TMDB_POSTER: return "Carregue a arte no idioma escolhido para os dados dos títulos, quando disponível.";
    case AJ_TMDB_ARTE: return "Prefere pôster e fundo traduzidos pelo TMDB quando o título tem arte no seu idioma.";
    case AJ_TMDB_BASICO: return "Usa título e sinopse do TMDB no lugar dos que vieram no catálogo do add-on.";
    case AJ_TMDB_FICHA: return "Preenche a ficha técnica da página do título (status, duração, países).";
    case AJ_TMDB_DATAS: return "Datas de estreia e classificação etária do seu país, pelo TMDB.";
    case AJ_TMDB_ELENCO: return "Fotos do elenco e nomes dos papéis, vindos do TMDB.";
    case AJ_TMDB_PROD: return "Lista as produtoras na página do título; tocar num logo abre os títulos dela.";
    case AJ_TMDB_REDES: return "Lista as redes (HBO, Netflix…) na página da série; tocar num logo abre os títulos dela.";
    case AJ_TMDB_EPS: return "Busca dados de episódios no TMDB para complementar os que vêm do add-on.";
    case AJ_TMDB_TRAILERS: return "A fileira de trailers da página do título. Desligue para esconder os cards.";
    case AJ_TMDB_MAIS: return "A aba \"Mais como este\" passa a usar as recomendações do TMDB.";
    case AJ_TMDB_COL: return "A aba de coleção/saga (as outras partes da franquia) na página do filme.";
    case AJ_TMDB_CW: return "Usa o TMDB para preencher os cartazes da fileira de retomada.";
    case AJ_MDB_LIGADO:
      if (!ajustes_mdblist_ligado()) return "Ligando, libera a escolha individual das notas do MDBList na página do título.";
      return "O MDBList junta notas de várias fontes na página do título. Desligar esconde a fileira inteira.";
    case AJ_MDB_CHAVE: return "A chave vem da sua conta Nuvio ou do arquivo do pacote. Não dá para digitar nesta TV.";
    case AJ_SEEKR_LIGADO:
      if (!lig(AJ_SEEKR_LIGADO)) return "Ligando, libera provedor de miniaturas, credencial e visualização na barra de tempo.";
      return seekrAjuda(op);
    case AJ_SEEKR_CHAVE: return seekrAjuda(op);
    case AJ_MINIATURA_RES: return "Tamanho das miniaturas feitas neste aparelho. Automático mantém o perfil recomendado. Vale no próximo vídeo; resoluções maiores usam mais recursos.";
    case AJ_SEEKR_FITA: return "Mostra o quadro anterior e o seguinte ao lado da miniatura, com o tempo de cada um. Deixa claro que há um quadro a cada 10 segundos.";
    case AJ_SEEKR_AJUSTE: return "Use quando a miniatura mostra sempre a cena de alguns segundos antes ou depois. Acontece quando a sua versão do título é diferente da usada pelo Seekr (outro corte, abertura mais longa). Vale para todos os títulos; volte a 0 ao trocar de filme.";
    case AJ_SEEKR_TESTAR: return seekrAjuda(op);
    case AJ_PREVIA_PROVEDOR: return "Quem faz as miniaturas. Seekr.tv: um serviço na internet, por título. OpenSeek: um servidor seu na rede de casa, que tira os quadros do próprio vídeo que está tocando. O endereço do vídeo vai só para ele, por conexão segura fixada no pareamento.";
    case AJ_OPENSEEK_SERVIDOR: return "Endereço do computador ou NAS com o OpenSeek na sua rede, por exemplo 192.168.1.5:8787. Fica só nesta TV. Trocar o endereço desfaz o pareamento.";
    case AJ_OPENSEEK_PAREAR: return "Abra o pareamento no OpenSeek (openseek pair, ou a página de administração no próprio computador) e digite o código de 8 letras que aparece. O cálculo do pareamento leva alguns segundos.";
    case AJ_OPENSEEK_COMPART: return "Este aparelho usa as miniaturas de OUTRA versão do mesmo título, guardadas no servidor de quem convidou. Elas são aproximadas: a abertura ou o corte podem ser diferentes. Ajuste abaixo se estiverem adiantadas ou atrasadas; vale só para este aparelho e fica guardado para esta versão do vídeo. O vídeo em si nunca é alterado.";
    case AJ_OPENSEEK_AJ_M30: case AJ_OPENSEEK_AJ_M5: case AJ_OPENSEEK_AJ_M1: return "Use quando a miniatura mostra uma cena que só aparece DEPOIS do ponto da barra. OK desloca as miniaturas para mais cedo.";
    case AJ_OPENSEEK_AJ_P1: case AJ_OPENSEEK_AJ_P5: case AJ_OPENSEEK_AJ_P30: return "Use quando a miniatura mostra uma cena que já passou. OK desloca as miniaturas para mais tarde.";
    case AJ_OPENSEEK_DESFAZER: return "Volta ao alinhamento original desta fonte (sem ajuste manual).";
    case AJ_OPENSEEK_REJEITAR: return "Use quando as miniaturas são de outro filme ou de um corte muito diferente. Este aparelho não receberá mais esta fonte para este vídeo. Nada muda no servidor nem nos outros aparelhos.";
    case AJ_OPENSEEK_ESTADO: return "OK confere a conexão com o servidor agora. Se aparecer que o certificado mudou, o servidor foi reinstalado ou há algo no meio da rede: pareie de novo só se você reinstalou o OpenSeek.";
    case AJ_FANART_CHAVE: return "Sua chave pessoal do fanart.tv, gratuita em fanart.tv/get-an-api-key. Com ela a fonte fanart.tv entra no Background do hero. Fica só nesta TV e aparece mascarada.";
    case AJ_MDB_TRAKT: case AJ_MDB_IMDB: case AJ_MDB_TMDB:
    case AJ_MDB_LETTER: case AJ_MDB_TOMATES: case AJ_MDB_AUDIENCIA:
    case AJ_MDB_META: case AJ_MDB_MAL:
      return "Mostra ou esconde esta fonte na fileira de notas da página do título.";
    case AJ_NT_IMDB: case AJ_NT_TOMATES: case AJ_NT_AUDIENCIA: case AJ_NT_META:
    case AJ_NT_METAUSER: case AJ_NT_TRAKT: case AJ_NT_TMDB: case AJ_NT_LETTER:
    case AJ_NT_MAL: case AJ_NT_EBERT: case AJ_NT_SCORE:
      return "Mostra esta nota na linha do título, com a marca e a escala do próprio site. Se a linha não couber, saem primeiro as menos importantes. A aba de notas continua mostrando todas.";
    case AJ_GUIA_PREVIA_DESTACAR: return "Quando a prévia do canal começa no Guia de TV: ao destacar ou só ao selecionar. Ao destacar é mais rápido; ao selecionar poupa rede e evita a prévia enquanto você só passa pela lista.";
    case AJ_GUIA_PREVIA_SOM: return "A prévia do canal no Guia de TV toca sem som. Desligado, o áudio do canal entra junto com a prévia.";
    case AJ_LIVETV_AGRUPAR: return "Mostra um canal por linha e reúne as qualidades e codecs na lista de fontes. Desligue para mostrar cada variante separadamente.";
    case AJ_GUIA_DIAS: return "Quantos dias de programação o Guia de TV carrega e guarda. Um dia é mais leve e abre mais rápido; três ou sete dias deixam ver o que vem nos próximos dias. Em TVs com pouca memória, o Guia pode limitar a grade a 24 horas para não faltar espaço.";
    case AJ_SHOW_SKIP_INTRO: return "Mostra o botão Pular abertura quando há um trecho marcado. Desligado esconde só o botão, inclusive com os controles abertos; o pulo automático é outra opção.";
    case AJ_SHOW_SKIP_RECAP: return "Mostra o botão Pular resumo quando há um trecho marcado. Desligado esconde só este botão; o pulo automático do resumo é outra opção.";
    case AJ_MARCAR_CENA: return "No filme ou episódio, a tecla amarela do controle (ou M no teclado) guarda o instante. Apertar de novo envia a cena a um amigo, que abre o título naquele ponto.";
    case AJ_SHOW_SKIP_CENA: return "Mostra o botão Pular cena em trechos pós-créditos marcados no arquivo ou nas fontes de capítulos — conteúdo explícito ou cenas longas. Desligado, só abertura, resumo e créditos.";
    case AJ_SHOW_SKIP_CREDITS: return "Mostra o botão Pular créditos quando há um trecho marcado. Desligado esconde só o botão; o pulo automático e o episódio seguinte são outras opções.";
    case AJ_EXT_AUDIO: return "Permite pegar o áudio em outro idioma de um segundo arquivo dos add-ons e sincronizar com o vídeo atual no player do Android.";
    case AJ_EXT_AUDIO_CACHE: return "Quando uma versão já está no cache do provedor Debrid, esconde ou mantém no fim da lista as que ainda não estão prontas.";
    case AJ_EXT_AUDIO_PASSO: return "Quanto cada clique nos botões + ou - ajusta a sincronia do áudio externo: 10 ms, 50 ms (padrão) ou 100 ms.";
    case AJ_EXT_AUDIO_GRANDE: return "Pede confirmação antes de baixar arquivos de áudio externo muito grandes.";
    case AJ_EXT_AUDIO_MODO: return "Escolhe se o app baixa o arquivo inteiro ou só a faixa de áudio quando o servidor permitir.";
    case AJ_EXT_AUDIO_SERIE: return "Em séries, lembra a fonte de áudio externo escolhida e aplica nos próximos episódios.";
    case AJ_EXT_AUDIO_SEGUIR: return "Continua acompanhando e baixando o áudio externo até o fim do vídeo.";
    case AJ_EXT_AUDIO_AVISO: return "Mostra um aviso discreto na tela quando o áudio externo é sincronizado automaticamente.";
    case AJ_EXT_AUDIO_AUTO: return "Na busca automática, já inicia a sincronização ao abrir um vídeo com áudio externo.";
    case AJ_AUD_ORIGINAL: return "Prefere a faixa no idioma original do título em vez da dublagem no idioma da interface.";
    case AJ_FOLHA_CLASSICA: return "Escolhe entre a folha moderna integrada à ilha do relógio ou a lista clássica de fontes em tela cheia.";
    case AJ_DET_FONTE_ANTECIP: return "Mostra um resumo da melhor fonte disponível já na ficha do título antes de apertar Assistir.";
    case AJ_P2P_PRAZO_META: return "Quanto tempo o motor P2P espera pelos metadados do arquivo antes de desistir e abrir outra fonte.";
    case AJ_DIRECT_CACHE_USB: return "Usa o pendrive USB conectado para guardar o cache de links diretos e Debrid quando o cache do P2P já está no USB.";
    default: return "Use as setas laterais para escolher. A preferência é aplicada ao alterar o valor.";
  }
}

// #410B: aviso primeiro para ficar visivel tambem nas ajudas compactas.
// Traduz cada frase antes de juntar: i18n nao encontra uma chave composta.
static const char *ajudaOpcao(int op) {
  const char *base = ajudaOpcaoBase(op);
  static char b[2048];
  { int m = ajSenseMarcaValor(op);
    if (m == 1) {
      char hm[16] = "";
      struct tm tmv;
      time_t q = ajSenseMarca[op].quando;
      if (localtime_r(&q, &tmv)) strftime(hm, sizeof hm, "%H:%M", &tmv);
      snprintf(b, sizeof b, "%s\n", i18n(base));
      snprintf(b + strlen(b), sizeof b - strlen(b), i18n("O Sense mudou este valor em «Avaliar TV», hoje às %s."), hm);
      return b;
    }
    if (m == 2) {
      snprintf(b, sizeof b, "%s\n%s", i18n(base),
               i18n("Você mudou este valor depois do Sense. «Desfazer tudo» não volta este ajuste."));
      return b;
    } }
  // O endereco da pagina vai junto da ajuda, ao vivo (muda com o IP da TV).
  if (op == AJ_LOG_REDE && logrede_url()[0]) {
    snprintf(b, sizeof b, "%s\n%s", i18n(base), logrede_url());
    return b;
  }
  // Automatic does not say what it chose: show what this session really draws.
  if (op == AJ_RESOLUCAO && ajustes_res_auto() && saidaH > 0 && !ajTelaCheia()) {
    char res[16], atual[64];
    if (!saidaLimitada && !gpun_alvo_1080_ativo()) snprintf(res, sizeof res, "4K");
    else snprintf(res, sizeof res, "%dp", saidaH < 1080 ? saidaH : 1080);
    snprintf(atual, sizeof atual, i18n("Atual: %s"), res);
    snprintf(b, sizeof b, "%s\n%s", i18n(base), atual);
    return b;
  }
  // Previews made on this device. Android copy-first (miniatura_android.c): a
  // 4K title's previews come from a smaller copy in the source list, so the
  // person's add-on filters decide how fast they are. .tpk 6+ / webOS
  // (miniatura.c): the TV makes them from the playing file itself.
  if ((op == AJ_PREVIA_PROVEDOR || op == AJ_MINIATURA_RES) && previaLocal()) {
    snprintf(b, sizeof b, "%s\n%s", i18n(base),
#ifdef NV_ANDROID
      i18n("Dica: as miniaturas de filmes em 4K saem bem mais rápido quando os seus add-ons também listam fontes 720p ou 1080p WEB-DL. O Nuvio faz as miniaturas a partir de uma cópia menor do mesmo filme.")
#else
      i18n("A TV faz as miniaturas enquanto o vídeo toca: primeiro onde você procura, depois perto da posição atual e então o filme todo. Pausa sozinha se faltar memória.")
#endif
    );
    return b;
  }
  // "No aparelho" appears in the list (this device can): what the choice does.
  if (op == AJ_PREVIA_PROVEDOR && previaLocalCapaz()) {
    snprintf(b, sizeof b, "%s\n%s", i18n(base),
      i18n("No aparelho: a própria TV tira os quadros do vídeo que está tocando, sem chave nem envio."));
    return b;
  }
  if (op == AJ_AMPLIAR_UI && saidaLimitada && ampliarUiVale()) {
    snprintf(b, sizeof b, "%s\n%s",
      i18n("A saída da interface nesta TV está limitada a 1080p. O app amplia até esse limite; a TV completa até 4K."), i18n(base));
    return b;
  }
  // A linha Ligada que NAO vale: diz por que em vez de parecer obedecida.
  if ((op == AJ_HERO_TRAILER || op == AJ_FOCO_TRAILER) && ajustes_trailer_hero_vetado()) {
    const char *aviso = ajustes_trailer_hero_vetado() == 2
      ? "Não disponível nesta TV: a GPU dela não aguenta decodificar vídeo por baixo da Home (fica a arte). O trailer da página do título continua pelo botão."
      : "Não disponível nesta sessão: o modo seguro desligou os trailers da Home depois de uma queda. Saia do modo seguro em Ajustes › Esta TV.";
    snprintf(b, sizeof b, "%s\n%s", i18n(aviso), i18n(base));
    return b;
  }
  if (layout_tv_ativo() && op == AJ_VIDRO && valor[AJ_VIDRO] != 1 &&
      (gpun_fosco_vetado() || gpun_vidro_vetado())) {
    snprintf(b, sizeof b, "%s\n%s",
             i18n("Nesta TV o material está usando um modo mais leve automaticamente para manter a fluidez."),
             i18n(base));
    return b;
  }
  if (gpun_efeitos_automaticos() &&
      (op == AJ_VIDRO || op == AJ_VIDRO_CONTORNO || op == AJ_FOCO_ESTILO || op == AJ_VIDRO_OPAC ||
       op == AJ_VIDRO_FOSCO || op == AJ_VIDRO_QUALIDADE || (op >= AJ_PROF && op <= AJ_PROF_TRAILERS))) {
    const char *aviso = gpun_nivel() >= 2
      ? "Efeitos visuais está em mínimos nesta TV; a opção tem pouco efeito. Ajuste em Esta TV › Efeitos visuais."
      : "Efeitos visuais está em leves nesta TV; a opção tem pouco efeito. Ajuste em Esta TV › Efeitos visuais.";
    snprintf(b, sizeof b, "%s\n%s", i18n(aviso), i18n(base));
    return b;
  }
  return base;
}

// Practical consequences when known; otherwise reuse the option's detail.
// Blocked options explain the condition that prevents their effect.
static const char *efeitoOpcao(int op) {
  if (inativa(op)) return NULL;
  // A RESPOSTA DE "Procurar atualização", por extenso (a linha so tem espaco
  // para a versao curta).
  if (op == AJ_ATUALIZAR && !atualizacao_nova()[0]) {
    static char bufAt[192];   // traduzida (ru, uk, el) passa de 64 bytes
    switch (atualizacao_busca()) {
      case ATUALIZACAO_BUSCA_PROCURANDO: return i18n("Procurando…");
      case ATUALIZACAO_BUSCA_EM_DIA:
        snprintf(bufAt, sizeof bufAt, i18n("Você está na versão mais recente (%s)"), AJ_VERSAO);
        return bufAt;
      case ATUALIZACAO_BUSCA_ERRO: return i18n("Não deu para consultar agora");
      default: return NULL;
    }
  }
  if (op == AJ_ICONE_APP)
#ifdef NV_ANDROID
    return "Também troca o ícone e o banner na tela inicial da TV quando você sai do app. O launcher pode levar alguns segundos para atualizar e pode mudar o app de lugar na lista.";
#else
    return "O ícone na lista de apps da TV é o do pacote instalado e não muda: a troca vale dentro do app.";
#endif
  switch (op) {
    case AJ_FIL_LIMITE:
      return "Vale só nesta TV. Cada fileira a mais é um pedido a mais pela rede quando a Home monta.";
    case AJ_FIL_ORDEM:
      return "Vale só nesta TV: não altera a Home dos seus outros aparelhos.";
    case AJ_CW_OK:
      return "Vale só nesta TV: não altera a Home dos seus outros aparelhos.";
    case AJ_CW_PROXIMO:
      return "Vale para este perfil. Ao mudar, a fileira é remontada na hora.";
    case AJ_CW_FONTE:
      // SEM VINCULO, "Simkl" e uma fileira vazia. Dizer isso aqui, na linha
      // onde a escolha e feita, e o que impede a Home de so perder a fileira
      // sem explicacao. Mesma frase de simkl.h, que as outras telas usam.
      if (valor[op] == AJ_CWF_SIMKL && !simklauth_token()[0])
        return "Vincule o Simkl em Ajustes: sem o vínculo, a fileira fica vazia.";
      return "Vale para este perfil. Ao mudar, a fileira é remontada na hora.";
    case AJ_IDIOMA:
      return "Ao mudar, as fileiras são remontadas para os títulos saírem no idioma novo.";
    case AJ_TRAILER_ZOOM_TPK:
      return "Vale a partir do próximo vídeo. Se a tela ficar preta ou aparecer a tela inicial da TV, desligue.";
    case AJ_CACHE_SEEK:
      return "Vale a partir do próximo vídeo. Sem espaço livre, o cache fica menor ou desligado.";
    case AJ_LEG_LINGUA: case AJ_LEG_LINGUA2:
      return "Se um título já estiver aberto, a busca de legendas é refeita um instante depois.";
    case AJ_PROF:
      return "É o ajuste mais caro desta tela para a TV desenhar. Desligue se a rolagem engasgar.";
    case AJ_STALKER_LIMPAR: case AJ_XTREAM_LIMPAR:
      return "Pede o OK duas vezes. Para voltar a usar é preciso digitar tudo de novo.";
    case AJ_SAIR:
      return "Pede o OK duas vezes. Para voltar é preciso entrar de novo pelo QR.";
    case AJ_SALVOS_DEST:
      return "Escolhe de onde vem a Biblioteca e para onde o + também publica. A lista desta TV recebe o título em todos os casos.";
    case AJ_TRAKT: case AJ_SIMKL:
      return (op == AJ_TRAKT ? traktauth_estado() == TRA_LIGADO : simklauth_estado() == SMK_LIGADO)
        ? "conectado — OK desconecta"
        : "OK abre o vínculo, com QR e código. As setas laterais não fazem nada nesta linha.";
    case AJ_ADDONS: case AJ_DISCORD: case AJ_PLUGINS:
      return "OK abre. As setas laterais não fazem nada nesta linha.";
    // 2.0.3 (M2): o "O que muda" das linhas do mockup v3 e das que dependem
    // de outra (a pessoa liga e nao ve nada: #232, #177, #229).
    case AJ_QUALIDADE:
      return "A escolha automática fica com fontes até esta resolução. Automática não põe limite.";
    case AJ_LEG_FORCADA:
      return "Ao abrir um vídeo com áudio no seu idioma, a legenda forçada é escolhida; sem ela, nenhuma.";
    case AJ_FONTE_REGEX:
      return "Preferir sobe para o topo as fontes que casam com o padrão; Exigir esconde as outras.";
    case AJ_FONTE_MANUAL:
      return "Ligado, a lista de fontes abre a cada play. Desligado, o Nuvio escolhe sozinho com as regras logo abaixo.";
    case AJ_CW_THUMB:
      return "Desfocar o próximo episódio só funciona com esta opção ligada.";
    case AJ_NT_TOMATES: case AJ_NT_AUDIENCIA: case AJ_NT_META: case AJ_NT_METAUSER:
    case AJ_NT_TMDB: case AJ_NT_LETTER: case AJ_NT_MAL: case AJ_NT_EBERT: case AJ_NT_SCORE:
      return "Esta nota vem do MDBList: ligar aqui liga também a consulta ao MDBList.";
    case AJ_HERO_TRAILER:
      return "O som do trailer no destaque é uma opção à parte, em Som e imagem.";
#ifndef __EMSCRIPTEN__
    case AJ_MIC_BUSCA:
      return "Para digitar, continua o teclado do Nuvio: o da Samsung só abre por este botão.";
#endif
    default: return ajudaOpcaoBase(op);
  }
}

// A FRASE DE BENEFICIO (2.0.3, M2): uma linha sob o rotulo da linha em foco,
// "o que isto faz por voce" (mockup v3, tela 02). Onde a primeira frase da
// ajuda ja diz isso, ela e usada (ja traduzida); onde a ajuda abre listando
// valores ("Equilibrio: ...") ou e longa demais, a frase e propria.
static const char *beneficioProprio(int op) {
  switch (op) {
    case AJ_PAUSA_COMENTARIOS: return "Comentários públicos do Trakt no painel ao pausar.";
    case AJ_PAUSA_NOTAS: return "Notas do título no painel ao pausar.";
    case AJ_PAUSA_AMBIENTE: return "A arte do título em tela cheia quando a pausa é longa.";
    case AJ_PLR_FORMATO_POS: return "Posição da fileira de formato no player.";
    case AJ_PLR_CODEC: return "Codec do áudio ao lado do idioma e dos canais.";
    case AJ_HERO_TAMANHO: return "Tamanho da logo e das informações do destaque.";
    case AJ_HERO_PASTA_DETALHES: return "Grupo, informações e dica de explorar a pasta no destaque.";
    case AJ_AUDIO_NORMALIZAR: return "DTS convertido para PCM e player Android; não vale para AAC/AC3 nativo.";
    case AJ_FONTE_IDIOMA_AUDIO: return "Fontes com o seu idioma de áudio, ou áudio duplo, passam na frente.";
    case AJ_FONTE_GRUPO: return "No próximo episódio, tenta primeiro a mesma fonte do anterior.";
    case AJ_LINK_REUSAR: return "Ao abrir de novo o mesmo título, toca direto o link que funcionou.";
    case AJ_PULAR_RESUMO: return "Pula o resumo do episódio anterior quando ele está marcado.";
    case AJ_SHOW_SKIP_INTRO: return "Mostra ou esconde o botão Pular abertura quando há trecho marcado.";
    case AJ_SHOW_SKIP_RECAP: return "Mostra ou esconde o botão Pular resumo quando há trecho marcado.";
    case AJ_MARCAR_CENA: return "Marca um instante com a tecla amarela ou M e envia a cena a um amigo.";
    case AJ_SHOW_SKIP_CENA: return "Mostra o botão Pular cena em trechos extras ou sensíveis marcados.";
    case AJ_SHOW_SKIP_CREDITS: return "Mostra ou esconde o botão Pular créditos no fim do vídeo.";
    case AJ_EXT_AUDIO: return "Usa a faixa de áudio de outra fonte junto com o vídeo atual.";
    case AJ_EXT_AUDIO_CACHE: return "Controla versões de áudio externo que ainda não estão em cache.";
    case AJ_EXT_AUDIO_PASSO: return "Define o passo em milissegundos ao ajustar a sincronia do áudio externo.";
    case AJ_EXT_AUDIO_GRANDE: return "Avisa antes de baixar um arquivo grande só pelo áudio.";
    case AJ_EXT_AUDIO_MODO: return "Baixa o arquivo completo ou só o áudio para a segunda faixa.";
    case AJ_EXT_AUDIO_SERIE: return "Lembra a fonte de áudio externo para os próximos episódios da série.";
    case AJ_EXT_AUDIO_SEGUIR: return "Mantém o acompanhamento do áudio externo por toda a reprodução.";
    case AJ_EXT_AUDIO_AVISO: return "Exibe um aviso na tela ao ajustar a sincronia automática.";
    case AJ_EXT_AUDIO_AUTO: return "Aplica a sincronização automática de áudio externo já ao iniciar.";
    case AJ_REMEMBER_PROFILE: return "Abre direto no último perfil usado ao ligar o app, se ele ainda existir e não tiver PIN. Desligado, a escolha de perfil aparece a cada sessão. Vale só nesta TV; perfis protegidos continuam pedindo PIN.";
    case AJ_CAPITULOS: return "Mostra os capítulos do arquivo na barra de tempo para pular trechos.";
    case AJ_OPENSEEK_COMPART: return "Usa as miniaturas de outra versão guardadas no servidor do convite.";
    case AJ_AJUSTES_DO_PRINCIPAL: return "Perfis secundários herdam Hero, fileiras e visual do perfil principal.";
    case AJ_JF_LIGADO: return "Libera o assistente guiado e o acesso a Jellyfin, Emby e Plex.";
    case AJ_SRV_GUIADO: return "Conecta Jellyfin, Emby ou Plex passo a passo neste perfil.";
    case AJ_KIT_HOME: return "Importa ou gera um conjunto pronto de fileiras de coleções.";
    case AJ_PULAR_CREDITOS: return "Pula os créditos quando o marcador diz onde começam e acabam.";
    case AJ_REACAO_CREDITOS: return "Nos créditos, um cartão pequeno pergunta o que você achou.";
    case AJ_DORMIU: return "Pergunta se você pegou no sono e sugere onde retomar.";
    case AJ_PLUGINS: return "Plugins do Nuvio entram como mais uma fonte, ao lado dos add-ons.";
    case AJ_FALHA_PROVEDORES: return "Se o vídeo não abrir, tenta os outros provedores Debrid, na ordem.";
    case AJ_FALHA_ADDONS: return "Se o vídeo não abrir, tenta os outros add-ons, na ordem escolhida.";
    case AJ_XTREAM_SERVIDOR: return "O endereço e a porta que o provedor mandou.";
    case AJ_LIVETV_TURBO: return "Ajuda quando o canal trava com internet sobrando.";
    case AJ_TIMESHIFT_LOCAL: return "O canal é gravado no pendrive para pausar e voltar.";
    case AJ_GUIA_NOMES_LIMPOS: return "Limpa prefixos e tags técnicas só na exibição do guia.";
    case AJ_GUIA_TRANSPARENTE: return "Abre o guia translúcido por cima do canal ao vivo.";
    case AJ_TELA_INICIAL: return "Define se o perfil abre na Home ou no Guia ao vivo.";
    case AJ_PERFIL_LIVETV: return "Libera ou bloqueia o acesso à TV ao vivo neste perfil.";
    case AJ_ESPORTES_SEM_SPOILER: return "Oculta placares ao vivo até abrir a partida.";
    case AJ_ESPORTES_AUTOSINTONIA: return "Sintonia automática cancelável quando o jogo começa.";
    case AJ_AUDIO_PASSTHROUGH: return "Chave global do passthrough HDMI para os codecs de bitstream.";
    case AJ_BITSTREAM_TRUEHD: return "Permite passthrough bitstream para Dolby TrueHD.";
    case AJ_BITSTREAM_DTSHD: return "Permite passthrough bitstream para DTS-HD.";
    case AJ_BITSTREAM_EAC3: return "Permite passthrough bitstream para Dolby Digital Plus (E-AC-3).";
    case AJ_COR_PLAYER_VERMELHA: case AJ_COR_PLAYER_VERDE: case AJ_COR_PLAYER_AMARELA: case AJ_COR_PLAYER_AZUL:
      return "Ação da tecla colorida (ou F1–F4) durante a reprodução.";
    case AJ_COR_GUIA_VERMELHA: case AJ_COR_GUIA_VERDE: case AJ_COR_GUIA_AMARELA: case AJ_COR_GUIA_AZUL:
      return "Ação da tecla colorida (ou F1–F4) dentro do Guia de TV.";
    case AJ_DVR_SMB_ATIVO: return "Espelha gravações do DVR para pasta SMB em rede.";
    case AJ_DVR_SMB_HOST: return "Endereço IP ou host do compartilhamento SMB na rede.";
    case AJ_DVR_SMB_SHARE: return "Pasta compartilhada no servidor SMB para gravar os arquivos.";
    case AJ_DVR_SMB_USER: return "Usuário SMB (vazio usa acesso convidado).";
    case AJ_DVR_SMB_PASS: return "Senha de acesso ao compartilhamento SMB.";
    case AJ_DVR_SMB_TESTAR: return "Testa a conectividade da TV com o servidor SMB.";
    case AJ_LIVETV_SUGERIR: return "Canais sem categoria ganham uma sugestão de grupo pelo nome.";
    case AJ_LIVETV_ESPERA: return "Quanto tempo o canal tem para mostrar imagem antes de tentar outra fonte.";
    case AJ_HERO_CATALOGOS: return "De onde vêm os títulos do destaque no alto da Home.";
    case AJ_CW_LIGADO: return "A fileira com o que você parou no meio e o próximo episódio.";
    case AJ_CW_RETIDO_TAMBEM: return "O título na ilha também aparece em Continuar assistindo.";
    case AJ_RELOGIO_12H: return "A hora em 24 horas (18:30) ou em 12 horas (6:30 PM).";
    case AJ_DESCANSO_ESTILO: return "O que a tela de descanso mostra: títulos, um relógio ou quase nada.";
    case AJ_DESCANSO_FONTE: return "De onde a vitrine tira os títulos: o catálogo, a sua lista ou o Sense.";
    case AJ_MENU_CARTAZ: return "O menu do cartaz mostra a arte grande, as notas e a sinopse.";
    case AJ_POSTER_PROV: return "Cartazes prontos de um serviço externo, com notas e selos.";
    case AJ_DET_TRAILER_AUTO: return "Na página do título, o trailer toca no lugar da arte de fundo.";
    case AJ_HERO_TRAILER_SOM: return "Os trailers que tocam sozinhos saem com som.";
    case AJ_SYNC: return "Como foi a última troca de dados com a sua conta.";
    case AJ_MEDIDOR: return "Quadros por segundo e memória na ilha do relógio.";
    case AJ_DIAGNOSTICO: return "Testa add-ons, fontes e artes e sugere um perfil seguro.";
    case AJ_VELOCIDADE: return "Mede a sua internet e diz quantos GB tocam sem travar.";
    case AJ_APOIAR: return "Códigos para apoiar quem faz o Nuvio, pelo celular.";
    case AJ_VER_REGISTRO: return "Abre o registro do app ao vivo, por cima desta tela.";
    case AJ_ENVIAR_LOG: return "Manda o registro desta sessão, sem senhas, para quem faz o app.";
    case AJ_ENVIO_AUTO: return "O app manda o registro sozinho, sem você pedir.";
    case AJ_VAITOCAR: return "Conta, sem título nem endereço, se o vídeo tocou neste aparelho.";
    case AJ_LOG_REDE: return "Mostra o registro numa página da sua rede, no celular ou no PC.";
    case AJ_QUALIDADE: return "O teto de resolução das fontes que o Nuvio escolhe.";
    case AJ_FONTE_HDR: return "Se fontes com HDR ou Dolby Vision passam na frente das outras.";
    case AJ_DV: return "Deixa tocar fontes em Dolby Vision quando a TV aceita.";
    case AJ_ATMOS: return "Fontes com som Dolby Atmos passam na frente.";
    case AJ_FONTE_PRIORIDADE: return "O critério da escolha automática: equilíbrio, qualidade ou começar rápido.";
    case AJ_FONTE_PRAZO: return "Quanto tempo o Nuvio espera os add-ons antes de escolher.";
    case AJ_PLR_CLASSIF: return "No começo do filme, a ilha mostra a classificação e os avisos.";
    case AJ_CONQ_LIGADO: return "Guarda e mostra suas conquistas neste perfil.";
    case AJ_CONQ_AVISO: return "Um aviso calmo depois dos créditos.";
    case AJ_CONQ_DICAS: return "Mostra uma dica nas conquistas secretas.";
    case AJ_TELA_ABERTURA: return "O que aparece enquanto o vídeo abre: a arte do título ou os detalhes da fonte.";
    case AJ_ESTAT_TAMANHO: return "Completo, Compacto ou Mínimo: o tamanho das estatísticas ao vivo no player.";
    case AJ_ESTAT_LADO: return "Direita ou Esquerda: o lado do player onde as estatísticas ao vivo ficam.";
    case AJ_SAIDA_PLAYER: return "O filme pode ficar na ilha do relógio para você voltar depois.";
    case AJ_LEG_FORCADA: return "Placas e falas em outra língua aparecem; o resto, não.";
    case AJ_ABRIR_TOCANDO: return "O app abre tocando a Minha noite; Voltar leva à tela inicial.";
    case AJ_LEG_EVITAR_SDH: return "Legendas sem descrições de som são preferidas nas escolhas automáticas.";
    case AJ_LEG_TEMPORARIA: return "A legenda aparece sozinha quando você volta alguns segundos ou silencia o som.";
    case AJ_TRAD_FLUXO: return "Escolhe se a tradução cobre só da posição atual ou o episódio inteiro.";
    case AJ_LEG_ASS_PESO: return "Como as legendas ASS de anime são desenhadas quando a cena pesa para a TV.";
    case AJ_BUSCA_CINEMETA: return "A busca também consulta o Cinemeta se o catálogo do Nuvio falhar.";
    case AJ_HOME_LAYOUT: return "Como a Home se organiza: Moderna, Padrão ou Dinâmica.";
    case AJ_MENU_TOPO: return "Onde fica o menu: na esquerda ou no alto da tela.";
    case AJ_ABAS_ESTILO: return "Como as abas de uma coleção aparecem: chips, menu, barra ou páginas.";
    case AJ_HERO_FUNDO: return "De onde vem a arte grande do destaque e da página do título.";
    case AJ_HERO_GENERO: return "Mostra ou esconde o gênero sob o logo do destaque e dos pôsteres grandes.";
    case AJ_HERO_SINOPSE: return "Mostra ou esconde a sinopse do destaque.";
    case AJ_HERO_NOTAS: return "Mostra ou esconde a nota do IMDb no destaque.";
    case AJ_HERO_ANO: return "Mostra ou esconde o ano no destaque.";
    case AJ_HERO_DURACAO: return "Mostra ou esconde a duração no destaque.";
    case AJ_HERO_ARTE_DIF: return "O destaque pode usar outra arte que não a do cartaz.";
    case AJ_HERO_TRAILER: return "Com o foco parado no destaque, o trailer toca no lugar da arte.";
    case AJ_FOCO_TRAILER: return "Com o foco parado num cartaz, o trailer toca no destaque.";
    case AJ_PERFIL_PESQ: return "Deixa amigos acharem você pela busca.";
    case AJ_HIST_CONTA: return "O que você assiste neste perfil vai para a conta Nuvio.";
    case AJ_SOCIAL: return "Amigos, a atividade deles e recomendações.";
    case AJ_LIVETV_DIAG: return "Testa a rede, a conta e vários canais de uma vez.";
    case AJ_LIVETV_RES: return "Qual versão do canal entra primeiro: FHD, HD ou SD.";
    case AJ_XTREAM_CONTA: return "Se a assinatura está ativa, quando vence e quantas telas usa.";
    case AJ_PERFIL_EDITAR: return "Apelido, bio e o que os amigos veem no seu perfil.";
    case AJ_BIB_HOME: return "Os títulos salvos numa fileira da Tela inicial.";
    case AJ_SELO_VISTO: return "Um check no cartaz do que você já assistiu.";
    case AJ_CW_ORDEM: return "Em que ordem a retomada mostra os títulos.";
    case AJ_FONTE_REGEX: return "Sobe ou exige fontes cujo nome casa com um padrão.";
    case AJ_DTS_AC3: return "Para TVs que não tocam DTS: o som é convertido na hora.";
    case AJ_CACHE_SEEK: return "Guarda o que já baixou para voltar no filme sem esperar.";
    case AJ_MODO_NOITE:
      return modonoite_capacidade() == MN_CAP_PROCESSA
        ? "Diálogo mais claro e explosões mais baixas."
        : "Prefere a faixa estéreo do mesmo idioma.";
    case AJ_MIC_BUSCA: return "Busque falando, pelo microfone do controle.";
    case AJ_ADDONS: return "Lista unificada de add-ons para ativar, configurar ou sincronizar.";
    case AJ_ADDONS_LIGADO: return "Liga ou desliga os add-ons como fonte nesta TV sem mexer na conta.";
    case AJ_DEBRID_LIGADO: return "Liga ou desliga o Debrid nesta TV, mantendo suas chaves salvas.";
    case AJ_PROVEDORES_ESCOPO: return "Onde valem chaves Debrid locais, filtros e limites de failover.";
    case AJ_DEBRID_RD: case AJ_DEBRID_TB: case AJ_DEBRID_PM: case AJ_DEBRID_AD:
      return "Pareie por QR, digite a chave na TV, teste ou remova a chave local.";
#ifdef NV_ANDROID
    case AJ_TECLADO_ANDROID: return "Escolha entre o teclado do app e o do Android.";
#else
    case AJ_TECLADO_ANDROID: return "Escolha entre o teclado do app e o do sistema.";
#endif
    default: return NULL;
  }
}
// A primeira frase de `s` (ja traduzida): ate ". ", "! ", "? " ou "。".
static const char *primeiraFrase(const char *s, char *b, size_t n) {
  size_t i, fim = 0;
  if (!s) { b[0] = 0; return b; }
  for (i = 0; s[i] && i + 1 < n; i++) {
    unsigned char c = (unsigned char)s[i];
    if ((c == '.' || c == '!' || c == '?') && (s[i + 1] == ' ' || !s[i + 1])) { fim = i + 1; break; }
    if (c == 0xE3 && (unsigned char)s[i + 1] == 0x80 && (unsigned char)s[i + 2] == 0x82) { fim = i + 3; break; }
  }
  if (!fim) fim = i;
  if (fim >= n) fim = n - 1;
  memcpy(b, s, fim); b[fim] = 0;
  return b;
}
static const char *ajudaOpcao(int op);
static const char *uxBeneficio(int op) {
  static char b[400];
  const char *p = beneficioProprio(op);
#ifdef NV_DESKTOP_UI
  if (ajDesktopTextoTv(p)) p = NULL;
#endif
  if (p) return i18n(p);
  return primeiraFrase(i18n(ajudaOpcao(op)), b, sizeof b);
}


// Deslocamento vertical do topo da lista ate a linha `op`, contando os
// cabecalhos das secoes E das subsecoes que vieram antes. Tem de casar
// exatamente com o laco de desenho em ajustes_desenhar: duas contas do mesmo
// layout sao duas chances de discordar, e quando discordam a rolagem para na
// linha errada.
// UMA CATEGORIA POR PAGINA (dono, 20/09/2026: "separar por categorias em vez
// de mostrar tudo de uma vez"). A lista desenha so a categoria da opcao em
// foco, entao o y de uma opcao e medido do topo da PROPRIA categoria — e
// trocar de categoria zera a rolagem (ajustes_atualizar).
// ALTURA DE CADA ITEM NA LISTA, e a posicao de cada um medida do topo da
// categoria. Tem de casar exatamente com o laco de desenho em
// ajustes_desenhar: duas contas do mesmo layout sao duas chances de discordar,
// e quando discordam a rolagem para na linha errada. UMA CATEGORIA POR PAGINA
// (dono, 20/09/2026), entao trocar de categoria zera a rolagem.
static float ajAlturaItem(int i);
static float ajLinhaH(int i);
static float alturaItem(int i) { return ajAlturaItem(i); }
static float yDoItem(int item) {
  int s = secDoItem[item], i;
  float y = 0.0f;
  for (i = secIni[s]; i < item && i < secFim(s); i++) y += alturaItem(i);
  return y;
}
static float alturaFoco(int i) { return triTopico(i) ? alturaItem(i) : TELA[i].tipo == IT_GRP ? AJ_GRUPO_H : TELA[i].tipo == IT_MAIS ? alturaItem(i) : ajLinhaH(i); }

// Tecla dentro da folha de fileiras.
//
// O GESTO. "OK para pegar, cima/baixo para mover, OK para soltar" e o padrao de
// reordenar em TV e e o que a folha usa — mas so na PRIMEIRA coluna, a do nome.
// Se OK pegasse em qualquer coluna, nao sobraria tecla nenhuma para ligar,
// desligar e trocar o card: as coloridas do controle nao chegam aos dois alvos
// (no webOS so a azul tem scancode conhecido, e no Tizen a vermelha ja e o
// painel de diagnostico do shell), e esquerda/direita sao a navegacao entre
// colunas. Entao: esquerda/direita escolhem A COLUNA, OK age NA COLUNA, e a
// coluna do nome e a alca de mover. A folha escreve isso na tela.
// REAGIR A UMA MUDANCA NA FOLHA. Mexer na ordem/liga-desliga so gravava a
// preferencia — a home seguia com o arranjo velho e o rotulo "Fora do limite"
// ficava preso, porque naHome so e re-marcado quando a home remonta. Duas
// reacoes, na ordem do barato para o caro:
//
// 1. desc_remontar_fileiras(): sem rede, reaplica ordem/limite sobre o que ja
//    foi baixado. Resolve na hora tudo que ja tem dado no aparelho.
// 2. desc_repetir(): a fileira promovida para dentro do limite que nunca foi
//    buscada (vista na declaracao, nunca naHome) nao tem item nenhum salvo —
//    nao ha o que a remontagem desenhar. So um ciclo de rede a traz.
//    Scan every row: fixed rows shift raw indices beyond the catalog quota.
//    Only chosen catalog positions below the limit need a network cycle.
static void fileirasReagir(void) {
  sync_proteger_ajustes_locais();
  int i, teto = fil_limite(), n = fil_n();
  desc_remontar_fileiras();
  for (i = 0; i < n; i++)
    // fil_escolhida, e nao !fil_linha_oculta: a linha que a pessoa ACABOU de
    // adicionar por esta folha mantem prioridade mesmo excluida da cota
    // (semDecl, #545) — sem ela aqui o "Adicionada à Home" nunca buscava os
    // dados e a fileira ficava fora ate outro ciclo de rede. O < teto barra
    // quem esta so na fila (fil_escolhida devolve a posicao mesmo alem dele).
    { int esc = fil_escolhida(fil_chave(i));
      if (esc >= 0 && esc < teto && fil_linha_vista(i) && !fil_linha_na_home(i)) {
      printf("[ajustes] %d dentro do limite sem dados: ciclo de rede ao sair\n", i);
      fflush(stdout);
      fileirasBusca = 1;
      return;
    } }
}

// DUAS ABAS: "Na Home" e "Fora da Home". Desenho do dono.
//
// A lista unica anterior misturava tudo — 192 linhas com ligadas no meio,
// desligadas, addon que sumiu, catalogos de busca — e a pessoa nao achava as
// 16 que importam (relato do @rawldon: "the active ones should be grouped at
// the top"). Agora:
//
//   NA HOME      as ligadas, na ordem em que a home monta. Ate `limite` delas
//                estao na home; as que passam do limite estao NA FILA, abaixo
//                de um separador, e entram sozinhas quando alguem sai. Aqui se
//                reordena, remove e escolhe card e tamanho.
//
//   FORA DA HOME tudo o que esta desligado, agrupado por addon e em ordem
//                alfabetica, com salto por letra ao segurar cima/baixo. OK
//                adiciona: entra na home se cabe, senao entra na fila — e a
//                tela DIZ "Home cheia".
//
// A fila nao e estrutura nova: e a ordem de sempre lida de outro jeito (ver
// fil_estado em fileiras.h). Tudo continua no mesmo arquivo, agora por perfil.
static int filAba;                    // 0 = Na Home, 1 = Fora da Home
static int filNaBarra;                // foco na barra do topo (abas + chips)
// Dentro da barra: 0 = aba Na Home, 1 = aba Fora, 2 = Ordenar (so na Fora),
// 3 = Atualizar tudo. Os chips moravam DEPOIS da ultima linha (filFoco == n);
// com 200 linhas o controle da C9 nao chegava neles de lado ("so no final da
// lista embaixo"). O foco da barra NAO e a aba aberta: ← → andam, OK abre.
static int filBarra;
// Na linha da aba Fora (filCampo): 0 = a linha, 1 = botao Adicionar, 2 = regua A-Z.
#define FIL_CAMPO_REGUA 2
// FIL_MAX + 1: a aba "Na Home" escreve o DESTAQUE antes das fileiras, e com a
// tabela cheia (320) a lista teria 321 entradas. Um a mais aqui custa 4 bytes e
// tira do caminho um estouro que so apareceria na TV de quem tem addon demais.
static int filLista[FIL_MAX + 1];     // indices fil_* da aba corrente, na ordem da tela
static int filListaN;
static int filSep;                    // posicao na lista onde comeca a fila (-1 = nao ha)
static char   filAviso[120];          // "Home cheia..." por alguns segundos
static Uint32 filAvisoAte;
// Salto por letra: cima/baixo SEGURADO. O firmware repete o KEYDOWN; tres
// repeticoes seguidas dentro de FIL_RAJADA_MS viram salto para a proxima letra.
static Uint32 filUltTecla; static int filRajada; static SDL_Keycode filRajadaTecla;
#define FIL_RAJADA_MS   260
#define FIL_RAJADA_MIN    3

static void filAvisar(const char *txt) {
  snprintf(filAviso, sizeof filAviso, "%s", txt);
  filAvisoAte = SDL_GetTicks() + 2600;
}

// Ordem da aba "Fora": origem (app, colecao, catalogo), depois addon, depois
// titulo — os tres sem caixa. Estavel: empate fica na ordem da lista.
static int filForaAgrupada = 1;   // aba "Fora": por addon (1) ou alfabetica unica (0)
static int filCmpFora(const void *pa, const void *pb) {
  int a = *(const int *)pa, b = *(const int *)pb, c;
  if (filForaAgrupada) {
    // Addon primeiro; grupo de colecao entra no addon dele quando tem um
    // (col_grupo_addon), senao fica no bloco "Colecao" com os sem addon.
    c = strcasecmp(fil_linha_addon(a), fil_linha_addon(b));
    if (c) return c;
    c = fil_linha_origem(a) - fil_linha_origem(b);
    if (c) return c;
  }
  c = strcasecmp(fil_titulo(a), fil_titulo(b));
  if (c) return c;
  return a - b;
}

// O DESTAQUE E UMA LINHA DA LISTA, com indice proprio.
//
// Ele nao e uma fileira (nao tem catalogo, nao entra na fila, nao se move), mas
// a pessoa o procura onde procura as fileiras — foi o pedido: "no reorder tem
// que ter o hero para poder substituir e colocar o que quiser lá". Entrar como
// SENTINELA dentro de filLista, em vez de deslocar as posicoes de todo mundo,
// mantem a navegacao, a rolagem, o salto por letra e o arrastar exatamente
// como estavam: tudo isso ja passa por filIdx, e todo caminho que age sobre uma
// fileira ja tinha o `if (idx < 0) return` que o botao do rodape exigia.
#define AJ_FIL_DESTAQUE (-2)

static void filMontarLista(void) {
  int i, n = fil_n();
  filListaN = 0; filSep = -1;
  if (filPegou && !filAba) {
    int qtd = fil_previa_lista(filLista + 1, &filSep);
    if (qtd >= 0) {
      filLista[0] = AJ_FIL_DESTAQUE;
      filListaN = qtd + 1;
      if (filSep >= 0) filSep++;
      for (i = 1; i < filListaN; i++) if (filLista[i] == filPegouDe) filFoco = i;
      return;
    }
    filPegou = 0;
  }
  if (filAba == 0) {
    filLista[filListaN++] = AJ_FIL_DESTAQUE;
    for (i = 0; i < n; i++) {
      int e = fil_estado(i);
      if (e == FIL_FORA) continue;
      if (e == FIL_NA_FILA && filSep < 0) filSep = filListaN;
      filLista[filListaN++] = i;
    }
  } else {
    for (i = 0; i < n; i++) if (fil_estado(i) == FIL_FORA) filLista[filListaN++] = i;
    qsort(filLista, (size_t)filListaN, sizeof *filLista, filCmpFora);
  }
  if (filFoco >= filListaN) filFoco = filListaN - 1;
  if (filFoco < 0) filFoco = 0;
}

// Linha da tela -> indice em fil_*. -1 no botao (aba 0, posicao filListaN).
static int filIdx(int pos) {
  return (pos >= 0 && pos < filListaN) ? filLista[pos] : -1;
}

// Primeira letra "de ordem" do titulo, em caixa alta; digito e simbolo viram '#'.
static char filLetra(int i) {
  const char *t = fil_titulo(i);
  unsigned char c = (unsigned char)(t && t[0] ? t[0] : '#');
  if (c >= 'a' && c <= 'z') c -= 32;
  if (c >= 'A' && c <= 'Z') return (char)c;
  return '#';
}

// Rotulo da fonte do destaque, para a coluna de valor.
static const char *heroFonteRotulo(void) {
  const char *f = fil_hero_fonte();
  int i, n;
  if (!f[0]) return i18n("Automático");
  if (f[0] == '*' && !f[1]) return i18n("Aleatório do catálogo");
  n = fil_n();
  for (i = 0; i < n; i++)
    if (!strcmp(fil_chave(i), f)) return fil_titulo(i);
  // A fileira saiu (addon removido). A escolha NAO e apagada aqui — ver
  // fileiras.h —, entao o rotulo tem de dizer o que esta acontecendo em vez de
  // mostrar "Automático" e fingir que ninguem escolheu nada.
  return i18n("Fileira indisponível");
}

// Percorre as fontes possiveis: automatico, sorteio, e cada fileira que esta na
// home, na ordem em que ela aparece. As fileiras FORA da home nao entram: o
// destaque mostraria titulos de uma fileira que a pessoa desligou.
static void heroFonteCiclar(int dir) {
  char ops[FIL_MAX + 2][FIL_CHAVE];
  int n = 0, i, atual = 0, total = fil_n();
  snprintf(ops[n++], FIL_CHAVE, "%s", "");
  snprintf(ops[n++], FIL_CHAVE, "%s", "*");
  for (i = 0; i < total && n < (int)(sizeof ops / sizeof *ops); i++) {
    // #327: pasta de colecao nao tem titulos para o destaque (escolhe-la o
    // deixava vazio), e um catalogo que mora dentro de uma pasta ou fora da
    // Home e uma fonte valida: a descoberta o baixa so para o destaque.
    int o = fil_origem_de(fil_chave(i));
    if (o == FIL_ORIGEM_COLECAO) continue;
    if (fil_estado(i) == FIL_NA_HOME || (o == FIL_ORIGEM_CATALOGO && !fil_linha_sem_addon(i)))
      snprintf(ops[n++], FIL_CHAVE, "%s", fil_chave(i));
  }
  { const char *f = fil_hero_fonte();
    for (i = 0; i < n; i++) if (!strcmp(ops[i], f)) { atual = i; break; } }
  atual += dir;
  if (atual < 0) atual = n - 1;
  if (atual >= n) atual = 0;
  fil_definir_hero_fonte(ops[atual]);
  sync_proteger_ajustes_locais();
}

// Pula para a primeira linha da letra vizinha (a regua A-Z da aba Fora).
static int filSaltoLetra(int n, int dir) {
  int p = filFoco, l = filLetra(filIdx(p));
  while (p + dir >= 0 && p + dir < n && filLetra(filIdx(p + dir)) == l) p += dir;
  if (p + dir < 0 || p + dir >= n) return filFoco;
  p += dir;
  l = filLetra(filIdx(p));
  while (dir < 0 && p > 0 && filLetra(filIdx(p - 1)) == l) p--;
  return p;
}

static void filTrocarAba(int aba) {
  filAba = aba; filFoco = 0; filTopo = 0; filCampo = 0; filPegou = 0;
  filMontarLista();
}

static void filSoltar(int confirmar) {
  int novo = fil_previa_terminar(confirmar);
  int alvo = novo >= 0 ? novo : filPegouDe;
  filPegou = filCampo = filNaBarra = 0;
  filMontarLista();
  for (int p = 0; p < filListaN; p++) if (filLista[p] == alvo) filFoco = p;
  if (novo >= 0) fileirasReagir();
}

static void eventoFileiras(SDL_Keycode k) {
  int n, pegou = filPegou;
  filMontarLista();
  if (pegou && !filPegou) return; // A lista mudou. A tecla era da previa anterior.
  n = filListaN;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE) {
    if (filPegou) {
      filSoltar(0);
    } else {
      filAberta = 0;
    }
    return;
  }

  // BARRA DO TOPO: ← → andam por Na Home, Fora, Ordenar (so na Fora) e
  // Atualizar tudo; ↓ volta para a lista; OK age no item focado. Trocar de
  // aba e OK (ou ↓): passar por cima dela nao esconde a lista nem os chips.
  if (filNaBarra) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int dir = k == SDLK_RIGHT ? 1 : -1, b = filBarra + dir;
      if (b == 2 && filAba == 0) b += dir;
      if (b >= 0 && b <= 3) filBarra = b;
    } else if (k == SDLK_DOWN || k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (filBarra <= 1) {
        // Aba: OK numa aba diferente troca (e fica na barra, para seguir aos
        // chips dela); na aba atual, ou com ↓, entra na lista.
        int trocou = filBarra != filAba;
        if (trocou) filTrocarAba(filBarra);
        if ((k == SDLK_DOWN || !trocou) && filListaN > 0) filNaBarra = 0;
      } else if (k == SDLK_DOWN) {
        if (n > 0) filNaBarra = 0;
      } else if (filBarra == 2) {
        // ORDENAR: agrupado por addon (padrao) ou uma lista alfabetica unica.
        // Na aba "Na Home" nao existe — la a ordem e a da home.
        filForaAgrupada = !filForaAgrupada;
        filFoco = 0; filTopo = 0;
        filMontarLista();
      } else {
        // ATUALIZAR TUDO: um sync da conta (addons, colecoes, ajustes) e uma
        // volta completa da descoberta, para "instalei/removi um addon no
        // celular e quero ver aqui agora". A poda de fantasmas roda na volta.
        sync_iniciar();
        desc_repetir();
        filAvisar(i18n("Atualizando: add-ons, coleções e fileiras — a Home se refaz uma vez, no fim"));
      }
    }
    return;
  }

  if (k == SDLK_DOWN || k == SDLK_UP) {
    int dir = (k == SDLK_DOWN) ? 1 : -1;
    Uint32 agora = SDL_GetTicks();
    // Rajada: a mesma tecla repetida sem folga.
    if (k == filRajadaTecla && agora - filUltTecla < FIL_RAJADA_MS) filRajada++;
    else filRajada = 0;
    filRajadaTecla = k; filUltTecla = agora;

    if (filPegou) {
      fil_previa_mover(dir, filPegou == 2);
      filMontarLista();
      return;
    }
    // Na regua A-Z cima/baixo andam de letra em letra; sem letra antes, ↑ sobe a barra.
    if (filAba == 1 && filCampo == FIL_CAMPO_REGUA && n > 0) {
      int p = filSaltoLetra(n, dir);
      if (p != filFoco) { filFoco = p; return; }
      if (dir < 0) { filNaBarra = 1; filBarra = filAba; filCampo = 0; }
      return;
    }
    if (k == SDLK_UP && filFoco == 0) { filNaBarra = 1; filBarra = filAba; filCampo = 0; return; }
    // SALTO POR LETRA na aba "Fora": segurando, pula para a proxima letra em
    // vez de andar linha a linha — com 200 linhas e o unico jeito de chegar
    // ao fim sem soltar o dedo por um minuto.
    if (filAba == 1 && filRajada >= FIL_RAJADA_MIN && n > 0 && filFoco < n) {
      int p = filFoco, letra = filLetra(filIdx(filFoco));
      while (p + dir >= 0 && p + dir < n && filLetra(filIdx(p + dir)) == letra) p += dir;
      if (p + dir >= 0 && p + dir < n) p += dir;
      // Sem proxima letra o salto nao anda — e ai o passo normal vale, senao a
      // tecla segurada nunca chegava ao botao "Atualizar tudo" no fim da lista.
      if (p != filFoco) { filFoco = p; return; }
    }
    if (filFoco + dir >= 0 && filFoco + dir < n) filFoco += dir;
    return;
  }
  filRajada = 0;

  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    if (filPegou) {
      // Com o item na mao, esquerda/direita alterna entre mover a FILEIRA e
      // mover o BLOCO do addon inteiro. O texto da folha diz qual e o modo.
      filPegou = (filPegou == 1) ? 2 : 1;
      return;
    }
    if (filIdx(filFoco) == AJ_FIL_DESTAQUE) {
      // A linha do destaque nao tem colunas: ela tem um valor, e as setas o
      // trocam — a mesma gramatica das linhas de escolha da lista principal.
      heroFonteCiclar(k == SDLK_RIGHT ? 1 : -1);
      return;
    }
    if (filAba == 1) {   // linha -> botao Adicionar -> regua A-Z
      if (n > 0) {
        filCampo += k == SDLK_RIGHT ? 1 : -1;
        if (filCampo < 0) filCampo = 0;
        if (filCampo > FIL_CAMPO_REGUA) filCampo = FIL_CAMPO_REGUA;
      }
      return;
    }
    if (filFoco >= n) return;
    filCampo += (k == SDLK_RIGHT) ? 1 : -1;
    if (filCampo < 0) filCampo = 0;
    if (filCampo > AJ_FIL_CAMPOS - 1) filCampo = AJ_FIL_CAMPOS - 1;
    return;
  }

  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    int idx = filIdx(filFoco);
    if (filIdx(filFoco) == AJ_FIL_DESTAQUE) { hcAbrir(); return; }
    if (n < 1) return;
    if (filAba == 1 && filCampo == FIL_CAMPO_REGUA) { filCampo = 0; return; }   // OK na regua A-Z volta para a linha
    if (filAba == 1) {
      // ADICIONAR. Cabe: entra na home. Nao cabe: entra na fila, e a tela diz.
      int est = -1;
      if (idx < 0) return;
      fil_adicionar(idx, &est);
      if (est == FIL_NA_FILA) {
        char b[120];
        snprintf(b, sizeof b, i18n("Home cheia (%d de %d) · entrou na fila e sobe quando abrir vaga"),
                 fil_limite(), fil_limite());
        filAvisar(b);
      } else filAvisar(i18n("Adicionada à Home"));
      fileirasReagir();
      filMontarLista();
      if (filFoco < 0) filFoco = 0;
      if (filListaN < 1) { filNaBarra = 1; filBarra = 1; filCampo = 0; }   // adicionou a ultima: o foco sobe para a barra
      return;
    }
    if (idx < 0) return;
    switch (filCampo) {
      case 0:
        if (filPegou) filSoltar(1);
        else if (fil_previa_iniciar(idx)) { filPegou = 1; filPegouDe = idx; }
        break;
      case 1: // REMOVER: vai para "Fora da Home"; quem estava na fila sobe.
              fil_remover(idx);
              filAvisar(i18n("Removida da Home"));
              fileirasReagir(); filMontarLista();
              if (filFoco >= filListaN) filFoco = filListaN > 0 ? filListaN - 1 : 0;
              break;
      case 2: if (fil_aceita_tipo(idx)) { fil_ciclar_tipo(idx); fileirasReagir(); } break;
      default: fil_ciclar_tam(idx); sync_proteger_ajustes_locais(); break;
    }
  }
}

// --- MODO SEGURO: quais ajustes vigiar e como desfaze-los ---------------------
// A regra geral e o cabecalho de seguro.h. Aqui mora o que so este arquivo sabe:
// QUAIS ajustes pesam, o que e "mais arriscado" para cada um e como se restaura.
//
// SO ENTRA O QUE EXISTE E PESA (memoria de imagem, GPU, preenchimento, rede):
//   fileirasLimite   Fileiras da home acima de 12 (era o teto de 16; agora 40)
//   itensFileira     Itens por fileira acima de 12 (18, 24)
//   resolucao4k      Resolucao da interface em 4K (experimental)
//   vidro            Interface de vidro (paineis translucidos = mais preenchimento)
//   temaImersivo     Cor de destaque "Dinamica imersiva" (arte vazando como luz)
//   trailerDestaque  Trailer no destaque do topo (decodifica video na home)
//   trailerCartaz    Trailer do cartaz em foco (idem, a cada foco parado)
//   p2p              Servidor P2P (experimental)
//   qualidadeImagem  Qualidade da imagem "Alta" (a versao grande de cada arte)
//   memoriaImagens   Memoria para imagens de 400 ou 512 MB (alto-cache)
// FORA, POR NAO EXISTIREM neste tree: capas GIF/WebP animadas (nao ha ajuste; o
// GIF do foco e da build, NV_LEVE), posteres personalizados e layout "Dinamica".
// O "alto cache" que o dono usa na C9 e uma FLAG DE BUILD (arm.sh --alto-cache),
// nao um ajuste: o que ha no app e "Memoria para imagens", ja incluida.
typedef struct {
  int         op;
  const char *chave;              // id estavel no diario; nunca traduzir
  int       (*nivel)(int v);      // 0 = seguro; maior = mais arriscado
} Risco;
static int nvFileiras(int v) { return v > FIL_LIMITE_VIGIADO ? v : 0; }
static int nvItens(int v)    { return v > 0 ? v : 0; }
static int nvLigado(int v)   { return v == 0; }        // V_LIGA: 0 = Ligado
static int nvVidro(int v)    { return v != 1; }        // 0 = Ligado, 2 = Automatica (1 = Solido)
static int nvModo(int v)     { return v != 0; }        // V_FOCO_TRAILER: 0 = Desligado
static int nv4k(int v)       { return v == RES_4K; }
static int nvImersiva(int v) { return v == AJ_TEMA_IMERSIVA; }
static int nvQualAlta(int v) { return v == 2; }
static int nvTexAlto(int v)  { return v >= 5 ? v : 0; }   // 400 e 512 MB
static const Risco RISCOS[] = {
  { AJ_FIL_LIMITE,     "fileirasLimite",  nvFileiras },
  { AJ_ITENS_FILEIRA,  "itensFileira",    nvItens },
  { AJ_RESOLUCAO,      "resolucao4k",     nv4k },
  { AJ_VIDRO,          "vidro",           nvVidro },
  { AJ_TEMA,           "temaImersivo",    nvImersiva },
  { AJ_HERO_TRAILER,   "trailerDestaque", nvLigado },
  { AJ_FOCO_TRAILER,   "trailerCartaz",   nvModo },
  { AJ_P2P_LIGADO,     "p2p",             nvLigado },
  { AJ_QUALIDADE_IMG,  "qualidadeImagem", nvQualAlta },
  { AJ_TEX_MB,         "memoriaImagens",  nvTexAlto },
};
#define N_RISCOS ((int)(sizeof RISCOS / sizeof *RISCOS))
// O valor DE VERDADE: as fileiras moram em fileiras.c e valor[] guarda so o
// espelho; o resto e valor[]. Nunca o efetivo do perfil seguro.
static int riscoAtual(int op) { return op == AJ_FIL_LIMITE ? fil_limite_gravado() : valor[op]; }
static const Risco *riscoDe(int op) {
  int i;
  for (i = 0; i < N_RISCOS; i++) if (RISCOS[i].op == op) return &RISCOS[i];
  return NULL;
}
// Chamar DEPOIS de mudar o ajuste `op`, com o valor que ele tinha ANTES.
// "ANTES" DE UMA RAJADA. Subir as fileiras de 7 para 30 sao 23 toques (a seta
// repete), e o valor "anterior" que a pessoa entende e o 7, nao o 12 em que o
// contador cruzou o limiar do diario. Toques a menos de 2,5 s um do outro contam
// como UMA edicao, e a origem dela e o valor do primeiro toque.
#define RISCO_RAJADA_MS 2500
static Uint32 riscoT[AJ_N];
static int    riscoOrigem[AJ_N];
static char   riscoTem[AJ_N];   // riscoT valido (SDL_GetTicks() pode ser 0 no comeco)
static void riscoNotar(int op, int antes) {
  const Risco *r = riscoDe(op);
  int depois;
  if (!r) return;
  depois = riscoAtual(op);
  if (r->nivel(depois) > r->nivel(antes) && depois != antes)
    seguro_mudou(r->chave, antes, depois, (long)time(NULL), SDL_GetTicks() / 1000);
  else
    seguro_ajustou(r->chave, depois, r->nivel(depois) > 0);
}
// O gancho de seguro_iniciar: devolve o ajuste ao valor de antes, SO se ele ainda
// vale o que a mudanca deixou. Quem chama depois e ajustes_dir (segunda leitura,
// de main.c) le o arquivo que gravar() acabou de escrever, entao os dois concordam.
static int riscoAplicar(const char *chave, int novo, int ant) {
  int i;
  for (i = 0; i < N_RISCOS; i++) {
    const Risco *r = &RISCOS[i];
    if (strcmp(r->chave, chave)) continue;
    if (riscoAtual(r->op) != novo) return 0;
    if (r->op == AJ_FIL_LIMITE) {
      fil_definir_limite(ant);
      valor[AJ_FIL_LIMITE] = fil_limite_gravado();
    } else valor[r->op] = ant;
    gravar();
    return 1;
  }
  return 0;   // chave de outra versao: nada a desfazer aqui
}
// Texto de um valor para os avisos: o mesmo rotulo que a linha mostra.
static void riscoRotulo(int op, int v, char *dst, size_t tam) {
  const Opcao *o = &OPCOES[op];
  if (op == AJ_FIL_LIMITE && fil_limite_ilimitado(v)) snprintf(dst, tam, "%s", i18n("Ilimitado"));
  else if (op == AJ_FIL_LIMITE) snprintf(dst, tam, "%d", v);
  else if (op == AJ_VIDRO && layout_tv_ativo()) snprintf(dst, tam, "%s", i18n(v == 1 ? "Sólido" : "Automática"));
  else if (op == AJ_FUNDO && layout_tv_ativo() && v >= 0 && v < 3) snprintf(dst, tam, "%s", i18n(V_FUNDO_TV[v]));
  else if (o->tipo == OP_ESCOLHA && v >= 0 && v < o->n) snprintf(dst, tam, "%s", i18n(o->valores[v]));
  else snprintf(dst, tam, "%d", v);
}
// Perfil seguro GRAVADO: a segunda queda rapida, ja no perfil seguro. Escreve no
// arquivo os valores que o perfil seguro so simulava, para o proximo arranque nao
// cair no mesmo laco. Fileiras e itens vao ao padrao de fabrica (7 e 12), abaixo
// do teto de 12 do perfil de sessao — se 12 ja derrubou, 12 nao serve.
static void riscoGravarSeguro(void) {
  int i;
  for (i = 0; i < N_RISCOS; i++) {
    const Risco *r = &RISCOS[i];
    int v = riscoAtual(r->op);
    if (r->op == AJ_TEMA) { if (temaDinamico()) valor[AJ_TEMA] = AJ_TEMA_SEGURO; continue; }
    if (r->nivel(v) <= 0) continue;
    if (r->op == AJ_FIL_LIMITE) { fil_definir_limite(FIL_LIMITE_PADRAO); valor[AJ_FIL_LIMITE] = fil_limite_gravado(); }
    else if (r->op == AJ_ITENS_FILEIRA || r->op == AJ_RESOLUCAO || r->op == AJ_TEX_MB) valor[r->op] = 0;
    else if (r->op == AJ_QUALIDADE_IMG) valor[r->op] = 1;
    else valor[r->op] = 1;   // interruptores V_LIGA: 1 = Desligado
  }
  gravar();
}

void ajustes_seguro_iniciar(int caiu) {
  const SegDecisao *d = seguro_iniciar(caiu, (long)time(NULL), riscoAplicar);
  char id[72], tit[80], txt[420];
  int i;
  perfilSeguro = d->modo == SEG_PERFIL_SEGURO;
  for (i = 0; i < d->nRevertidas; i++) {
    const SegMud *m = &d->revertidas[i];
    int k;
    for (k = 0; k < N_RISCOS; k++) if (!strcmp(RISCOS[k].chave, m->chave)) break;
    if (k < N_RISCOS) {
      char nome[80], novo[48], ant[48];
      snprintf(nome, sizeof nome, "%s", i18n(rotuloOpcao(RISCOS[k].op)));
      riscoRotulo(RISCOS[k].op, m->novo, novo, sizeof novo);
      riscoRotulo(RISCOS[k].op, m->ant, ant, sizeof ant);
      snprintf(id, sizeof id, "seguro:%d:%s", d->sessao, m->chave);
      snprintf(tit, sizeof tit, "%s", i18n("Ajuste desfeito"));
      snprintf(txt, sizeof txt, i18n("O app fechou depois de mudar \"%s\" para %s. Voltei para %s para ele abrir de novo. Você pode tentar outra vez em Ajustes."),
               nome, novo, ant);
      avisos_modo_seguro(id, tit, txt);
    }
  }
  if (d->modo == SEG_PERFIL_SEGURO) {
    // Fileiras: teto de sessao em fileiras.c (nao mexe no arquivo); o resto sao
    // os acessores acima, que leem seguro_perfil_ativo().
    fil_definir_teto_sessao(FIL_LIMITE_VIGIADO);
    snprintf(id, sizeof id, "seguro:%d:%s", d->sessao, "perfil");
    snprintf(tit, sizeof tit, "%s", i18n("Modo seguro ligado"));
    snprintf(txt, sizeof txt, "%s", i18n("O app fechou duas vezes seguidas logo depois de abrir. Nesta sessão ele roda sem vidro, 4K, tema imersivo e trailers, e com menos fileiras e itens. Seus ajustes salvos não mudaram."));
    avisos_modo_seguro(id, tit, txt);
  } else if (d->modo == SEG_PERSISTIR_SEGURO) {
    riscoGravarSeguro();
    snprintf(id, sizeof id, "seguro:%d:%s", d->sessao, "gravado");
    snprintf(tit, sizeof tit, "%s", i18n("Ajustes seguros gravados"));
    snprintf(txt, sizeof txt, "%s", i18n("O app continuou fechando mesmo no modo seguro. Gravei os ajustes seguros: sem vidro, 4K, tema imersivo e trailers, e com as fileiras e os itens de fábrica. Você pode mudar tudo de novo em Ajustes."));
    avisos_modo_seguro(id, tit, txt);
  }
}

// --- FOLHA DE CONFIRMACAO: mais fileiras / mais itens -------------------------
// Primeira vez que a pessoa passa do que sempre coube, uma folha explica o preco.
// Modal dentro desta tela (mesma razao da folha de fileiras: ajustes.c nao pede
// nada a app.c). Depois de aceita uma vez, vale por aparelho (seguro.txt) e as
// proximas mudancas nao perguntam — mas continuam vigiadas pelo diario.
static int  riscoFolha;          // 0 fechada; senao SEG_AVISO_*
static int  riscoFolhaOp, riscoFolhaDir;
static int  riscoFolhaFoco;      // 0 = Continuar, 1 = Cancelar
static void mudarValor(int op, int dir);
// O valor a que `dir` levaria `op`, sem aplicar. Espelha mudarValor.
static int passoAdiante(int op, int dir) {
  const Opcao *o = &OPCOES[op];
  if (op == AJ_VIDRO && ajVidroTvModo()) return valor[op] == 1 ? 2 : 1;
  if (op == AJ_TAMANHO_UI) return ajOpcoesListaVal(op, (ajOpcoesListaIdx(op, tamanhoUiModo()) + (dir > 0 ? 1 : 3)) % 4);
  if (op == AJ_XTREAM_CONEXOES) return (xtream_conexoes_modo() + (dir > 0 ? 1 : 2)) % 3;
  if (op == AJ_FIL_LIMITE) return fil_limite_passo(valor[op], dir);   // Android: 40 -> Ilimitado
  // Valores antigos (passos de 10) ficam intactos ate a primeira seta.
  if (op == AJ_ESPACO_FILEIRAS || op == AJ_ESPACO_TITULOS) {
    int v = valor[op] - o->min;
    return limita(op, o->min + (dir > 0 ? v / o->passo + 1 : (v + o->passo - 1) / o->passo - 1) * o->passo);
  }
  if (o->tipo == OP_NUMERO) return limita(op, valor[op] + dir * o->passo);
  { int n = nValores(op), v = op == AJ_SALVOS_DEST ? ajustes_fonte_biblioteca() : valor[op], k;
    // Ao girar, pula o que esta TV nao suporta (o 512 numa TV de 160 so enganaria).
    for (k = 0; k < n; k++) {
      v = (v + (dir > 0 ? 1 : n - 1)) % n;
      if (op == AJ_SALVOS_DEST && !ajustes_fonte_oferecida(v, trakt_ativo(), simkl_ativo())) continue;
      if (op != AJ_TEX_MB || !texAcima(v)) return v;
    }
    return 0; }
}
// 1 quando a mudanca precisa da folha (e a abriu).
static int riscoPedirConfirmacao(int op, int dir) {
  int bit, de, para;
  if (op == AJ_FIL_LIMITE) {
    bit = SEG_AVISO_FILEIRAS;
    de = riscoAtual(op); para = passoAdiante(op, dir);
    if (!fil_limite_pede_aviso(de, para)) return 0;   // Android: nunca (vira dica)
  } else if (op == AJ_ITENS_FILEIRA) {
    bit = SEG_AVISO_ITENS;
    de = valor[op]; para = passoAdiante(op, dir);
    if (!(para > 0 && para > de)) return 0;
  } else return 0;
  if (seguro_aviso_visto(bit)) return 0;
  riscoFolha = bit; riscoFolhaOp = op; riscoFolhaDir = dir; riscoFolhaFoco = 1;   // Cancelar de partida
  return 1;
}
static const char *riscoFolhaTitulo(void) {
  return riscoFolha == SEG_AVISO_FILEIRAS ? "Mais fileiras na Home" : "Mais itens por fileira";
}
static const char *riscoFolhaTexto(void) {
  return riscoFolha == SEG_AVISO_FILEIRAS
    ? "Mais fileiras usam mais memória e rede; em TVs com 1 GB a Home pode ficar lenta ou fechar. Se o app fechar, ele volta sozinho ao valor anterior."
    : "Mais itens por fileira usam mais memória; em TVs com 1 GB a Home pode ficar lenta ou fechar. Se o app fechar, ele volta sozinho ao valor anterior.";
}
static void riscoFolhaEvento(SDL_Keycode k) {
  if (k == SDLK_LEFT || k == SDLK_RIGHT) { riscoFolhaFoco = k == SDLK_LEFT ? 0 : 1; return; }
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) { riscoFolha = 0; return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    int bit = riscoFolha, op = riscoFolhaOp, dir = riscoFolhaDir, ok = riscoFolhaFoco == 0;
    riscoFolha = 0;
    if (!ok) return;
    seguro_aviso_marcar(bit);
    mudarValor(op, dir);   // agora vista: aplica de verdade
  }
}
static void desenhaRiscoFolha(void);
static void desenhaFolhaFalha(void);
static void desenhaFolhaFiltros(void);
static void desenhaFolhaDebrid(void);

// --- folha "Add-ons permitidos" / "Plugins permitidos" (#202) ----------------
// Modal dentro desta tela, como a de fileiras: a lista dos instalados (e dos
// marcados que ja nao estao instalados, para poder tira-los), com "Todos" no
// topo. OK marca/desmarca e grava na hora (fonteregra.c); Voltar fecha.
#define FR_FOLHA_MAX 128
static int frAberta;            // 0 closed; 1/2 allowed; 3 legacy order; 4/5 failover order; 6 shared exclusions; 7 rating order; 8 Live TV account order
// Failover order uses native IDs / opaque instance keys, never display names.
typedef struct {
  int servico, instalado;
  char chave[FONTEFALHA_CHAVE], nome[FR_NOME_MAX], apoio[80];
} FaItem;
static FaItem faItem[FONTEFALHA_MAX_ADDONS];
static int faN, faFoco, faCol;
static NvPerfilSessao faIptvSessao;
static void uxAbrirEditor(int op);
static void faMontar(void) {
  faN = 0;
  if(frAberta==8) {
    IptvConta cs[IPTV_MAX_CONTAS];int n=iptv_contas(cs,IPTV_MAX_CONTAS);
    for(int i=0;i<n && faN<FONTEFALHA_MAX_ADDONS;i++) {
      FaItem *it=&faItem[faN++];memset(it,0,sizeof *it);it->instalado=i;
      snprintf(it->chave,sizeof it->chave,"%d:%u",cs[i].tipo,cs[i].id);
      snprintf(it->nome,sizeof it->nome,"%s",cs[i].nome);
      snprintf(it->apoio,sizeof it->apoio,"%s",cs[i].tipo==IPTV_XTREAM?"Xtream":cs[i].tipo==IPTV_M3U?"M3U":"Stalker");
    }
  } else if (frAberta == 4) {
    static const char *const nome[4] = { "Real-Debrid", "TorBox", "Premiumize", "AllDebrid" };
    static const char *const serv[4] = { "realdebrid", "torbox", "premiumize", "alldebrid" };
    for (int pos = 0; pos < 4; pos++) for (int id = 0; id < 4; id++)
      if (fontefalha_provedor_posicao(id) == pos) {
        FaItem *it = &faItem[faN++]; memset(it, 0, sizeof *it); it->servico = id;
        snprintf(it->nome, sizeof it->nome, "%s", nome[id]);
        snprintf(it->apoio, sizeof it->apoio, "%s", debrid_origem(serv[id]) ? "" : i18n("Não configurado"));
      }
  } else {
    char chave[FONTEFALHA_MAX_ADDONS][FONTEFALHA_CHAVE];
    const char *ptr[FONTEFALHA_MAX_ADDONS]; int n = 0;
    // Hash the complete base before copying any display text: config tokens
    // and suffixes distinguish instances, but never enter the policy file/UI.
    for (int i = 0; i < addons_n() && n < FONTEFALHA_MAX_ADDONS; i++) {
      const char *base = addons_base(i);
      if (!base || !base[0]) continue;
      fontefalha_addon_chave(base, chave[n], sizeof chave[n]); ptr[n] = chave[n]; n++;
    }
    fontefalha_addons_registrar(ptr, n);
    for (int i = 0; i < addons_n() && faN < FONTEFALHA_MAX_ADDONS; i++) {
      const char *base = addons_base(i);
      if (!base || !base[0] || (addons_sondado(i) && !addons_fornece(i, ADD_STREAM))) continue;
      FaItem *it = &faItem[faN++]; memset(it, 0, sizeof *it); it->servico = -1; it->instalado = i;
      fontefalha_addon_chave(base, it->chave, sizeof it->chave);
      snprintf(it->nome, sizeof it->nome, "%s", addons_nome(i));
      snprintf(it->apoio, sizeof it->apoio, i18n("Instância %d"), i + 1);
      if (!addons_ativo(i)) {
        size_t u = strlen(it->apoio);
        snprintf(it->apoio + u, sizeof it->apoio - u, " · %s", i18n("Desligado"));
      }
    }
    for (int i = 1; i < faN; i++) {
      FaItem item = faItem[i]; int j = i;
      while (j > 0 && fontefalha_addon_posicao(faItem[j - 1].chave) > fontefalha_addon_posicao(item.chave)) {
        faItem[j] = faItem[j - 1]; j--;
      }
      faItem[j] = item;
    }
  }
  if (faFoco >= faN) faFoco = faN ? faN - 1 : 0;
}
static int faLimite(int i) {
  return faItem[i].servico >= 0 ? fontefalha_provedor_limite(faItem[i].servico)
                              : fontefalha_addon_limite(faItem[i].chave);
}
static void faAbrir(int provedores) {
  if (!ajOpcaoDisponivel(provedores ? AJ_FALHA_PROVEDOR_ORDEM : AJ_FALHA_ADDON_ORDEM)) return;
  faRetornarFolha = 0; frAberta = provedores ? 4 : 5; faFoco = faCol = 0; faMontar();
}
static void faAbrirLimite(int i) {
  if (i < 0 || i >= faN) return;
  int folha = frAberta, op = AJ_FALHA_ADDON_LIMITE;
  if (faItem[i].servico >= 0) op = AJ_FALHA_RD_LIMITE + faItem[i].servico;
  else {
    snprintf(faAddonEditar, sizeof faAddonEditar, "%s", faItem[i].chave);
    snprintf(faAddonTitulo, sizeof faAddonTitulo, i18n("Links de %s · instância %d"), faItem[i].nome, faItem[i].instalado + 1);
  }
  frAberta = 0; ajFalhaEspelhar(); uxAbrirEditor(op); faRetornarFolha = folha;
}
static void faMover(int i, int delta) {
  if (i < 0 || i >= faN || i + delta < 0 || i + delta >= faN) return;
  FaItem item = faItem[i];
  if(frAberta==8) {
    if(!nv_perfil_sessao_atual(faIptvSessao)) { frAberta=0;return; }
    if(!iptv_conta_mover(item.instalado,delta)) { uxNotificar("Não foi possível salvar. O valor anterior foi mantido.");return; }
    guia_reordenar();ajIptvEspelhar();faMontar();faFoco=i+delta;return;
  }
  int distancia = delta;
  if (item.servico < 0) distancia = fontefalha_addon_posicao(faItem[i + delta].chave) - fontefalha_addon_posicao(item.chave);
  int ok = item.servico >= 0 ? fontefalha_provedor_mover(item.servico, delta)
                           : fontefalha_addon_mover(item.chave, distancia);
  if (!ok) { uxNotificar("Não foi possível salvar. O valor anterior foi mantido."); return; }
  sync_proteger_ajustes_locais();
  faMontar();
  for (int k = 0; k < faN; k++) if ((item.servico >= 0 && faItem[k].servico == item.servico) ||
                                  (item.servico < 0 && !strcmp(faItem[k].chave, item.chave))) faFoco = k;
}
static void faEvento(SDL_Keycode k) {
  if(frAberta==8 && !nv_perfil_sessao_atual(faIptvSessao)) { frAberta=0;return; }
  faMontar();
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) { frAberta = 0; return; }
  if (k == SDLK_UP && faFoco > 0) faFoco--;
  if (k == SDLK_DOWN && faFoco + 1 < faN) faFoco++;
  if (k == SDLK_LEFT && faCol > 0) faCol--;
  if (k == SDLK_RIGHT && faCol < (frAberta==8?1:2)) faCol++;
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && faN) {
    if (faCol == 2) faAbrirLimite(faFoco);
    else faMover(faFoco, faCol ? 1 : -1);
  }
}
static const char *faResumo(int provedores) {
  static char buf[160];
  if (!provedores) {
    snprintf(buf, sizeof buf, i18n("%d add-ons instalados"), addons_n()); return buf;
  }
  static const char *const nome[4] = { "Real-Debrid", "TorBox", "Premiumize", "AllDebrid" };
  buf[0] = 0;
  for (int pos = 0; pos < 4; pos++) for (int id = 0; id < 4; id++)
    if (fontefalha_provedor_posicao(id) == pos) {
      size_t u = strlen(buf); snprintf(buf + u, sizeof buf - u, "%s%s", pos ? " › " : "", nome[id]);
    }
  return buf;
}

// Shared source filters. Category checkboxes exclude values; cache is a single
// All/Cached/Uncached choice. Both save atomically on OK/tap; size uses the
// existing explicit-confirmation editor. Every edit reads the saved config
// first, so another field is never lost.
static int fiDir;            // na pagina: o foco esta nos valores (ajustes_r2_filtros.inc)
static void fiEvento(SDL_Keycode k);
static int psCenaTipo(void);
static int ffCategoria = -1, ffFoco, ffValorFoco;
// Centered modal lifecycle (clock/player sheets): the shape springs in and out
// with the last body retained while closing, a category list eases in, row
// focus and scroll follow the shared springs.
static float ffForma, ffFormaV, ffCatA = 1.0f, ffFocoA[64], ffRol, ffRolV, ffRolAlvo;
static int ffFechando, ffCatVista = -1, ffRolPronto;
#define FF_CACHE FONTEFILTRO_N
#define FF_LINHAS 10
static const int FF_CATEGORIA[FF_LINHAS] = {
  FF_CACHE, FONTEFILTRO_RESOLUCAO, FONTEFILTRO_QUALIDADE, -1,
  FONTEFILTRO_VISUAL, FONTEFILTRO_AUDIO, FONTEFILTRO_CANAIS,
  FONTEFILTRO_ENCODE, FONTEFILTRO_LINGUAS, -1
};
static const char *ffCacheNome(void) {
  static char texto[96];
  snprintf(texto, sizeof texto, "%s / %s", i18n("Em cache"), i18n("Fora do cache"));
  return texto;
}
static const char *ffCacheAjuda(void) {
  static char texto[160];
  snprintf(texto, sizeof texto, "%s · %s · %s", i18n("Todos"), i18n("Em cache"), i18n("Fora do cache"));
  return texto;
}
static const char *ffCacheOpcao(int i) {
  static const char *const opcoes[FONTEFILTRO_CACHE_N] = {"Todos", "Em cache", "Fora do cache"};
  return i >= 0 && i < FONTEFILTRO_CACHE_N ? opcoes[i] : "Todos";
}
static int ffOpcoesN(void) {
  return ffCategoria == FF_CACHE ? FONTEFILTRO_CACHE_N : fontefiltro_opcoes_n(ffCategoria);
}
static const char *ffCategoriaNome(void) {
  return ffCategoria == FF_CACHE ? ffCacheNome() : fontefiltro_rotulo(ffCategoria);
}
static const char *ffOpcao(int i) {
  return ffCategoria == FF_CACHE ? ffCacheOpcao(i) : fontefiltro_opcao(ffCategoria, i);
}
static const char *ffNome(int linha) {
  if (linha < 0 || linha >= FF_LINHAS) return "";
  if (linha == 0) return ffCacheNome();
  if (linha == 3) return "Tamanho máximo da fonte";
  if (linha == 9) return "Grupos de lançamento excluídos";
  return fontefiltro_rotulo(FF_CATEGORIA[linha]);
}
static int ffBits(uint64_t bits) {
  int n = 0;
  while (bits) { bits &= bits - 1; n++; }
  return n;
}
static const char *ffValor(int linha) {
  static char texto[160]; FonteFiltroConfig cfg;
  fontefalha_filtro(&cfg);
  if (linha == 0) return i18n(ffCacheOpcao((int)cfg.cache));
  if (linha == 3) {
    if (!cfg.maxGB) return i18n("Sem limite de tamanho");
    snprintf(texto, sizeof texto, "%u GB", cfg.maxGB);
  } else if (linha == 9) {
    if (!cfg.grupos[0]) return i18n("Nenhuma exclusão");
    snprintf(texto, sizeof texto, "%s", cfg.grupos);
  } else {
    int n = linha >= 0 && linha < FF_LINHAS ? ffBits(cfg.excluir[FF_CATEGORIA[linha]]) : 0;
    if (!n) return i18n("Nenhuma exclusão");
    snprintf(texto, sizeof texto, i18n("%d valores filtrados"), n);
  }
  return texto;
}
static const char *ffResumo(void) {
  static char texto[80]; FonteFiltroConfig cfg; int n = 0;
  fontefalha_filtro(&cfg);
  for (int c = 0; c < FONTEFILTRO_N; c++) n += ffBits(cfg.excluir[c]);
  n += cfg.cache != FONTEFILTRO_CACHE_TODAS;
  n += cfg.maxGB > 0;
  if (cfg.grupos[0]) { n++; for (const char *p = cfg.grupos; *p; p++) n += *p == ','; }
  if (!n) return i18n("Nenhum filtro");
  snprintf(texto, sizeof texto, i18n("%d filtros ativos"), n);
  return texto;
}
static void ffAbrir(void) {
  if (!ajOpcaoDisponivel(AJ_FILTROS_FONTES)) return;
  uxCancelar(); faRetornarFolha = 0; frAberta = 6;
  fiDir = 0;
  ffCategoria = ffCatVista = -1; ffFoco = ffValorFoco = 0;
  ffForma = ffFormaV = 0.0f; ffFechando = ffRolPronto = 0; ffCatA = 1.0f;
  memset(ffFocoA, 0, sizeof ffFocoA); ffFocoA[0] = 1.0f;
}
static void ffAtualizar(float dt) {
  int red = ajustes_animacoes_reduzidas(), aberta = frAberta == 6;
  int foco = ffCategoria >= 0 ? ffValorFoco : ffFoco;
  if (!aberta && (frAberta || !ffFechando)) { ffForma = ffFormaV = 0.0f; ffFechando = 0; return; }
  ffForma = mov_mola_assenta(&ffFormaV, ffForma, aberta ? 1.0f : 0.0f, dt, MOV_MODAL_W, MOV_MODAL_Z);
  if (!aberta) { if (ffForma <= 0.0f) ffFechando = 0; return; }
  if (ffCategoria != ffCatVista) {
    ffCatVista = ffCategoria; ffCatA = 0.0f; ffRolPronto = 0;
    memset(ffFocoA, 0, sizeof ffFocoA);
    if (foco >= 0 && foco < 64) ffFocoA[foco] = 1.0f;
  }
  ffCatA = red ? 1.0f : anim_rampa(ffCatA, 1.0f, dt, 220.0f);
  for (int i = 0; i < 64; i++) {
    float alvo = i == foco ? 1.0f : 0.0f;
    ffFocoA[i] = red ? alvo : anim_mola(ffFocoA[i], alvo, dt, alvo > ffFocoA[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
  ffRol = anim_mola2_reduzida(&ffRolV, ffRol, ffRolAlvo, dt, NV_MOLA2_SCROLL, red);
}
static void ffGruposDefinir(const char *texto) {
  FonteFiltroConfig cfg; fontefalha_filtro(&cfg);
  if (!fontefiltro_grupos_normalizar(texto, cfg.grupos, sizeof cfg.grupos)) {
    uxNotificar("Grupos inválidos: use nomes separados por vírgulas."); return;
  }
  if (!fontefalha_filtro_definir(&cfg)) {
    uxNotificar("Não foi possível salvar. O valor anterior foi mantido."); return;
  }
  sync_proteger_ajustes_locais();
  uxNotificar("Ajuste salvo nesta TV.");
}
static void ffEscolher(void) {
  if (frAberta != 6 || teclado_aberto()) return;
  if (ffCategoria == FF_CACHE) {
    FonteFiltroConfig cfg; fontefalha_filtro(&cfg);
    if (ffValorFoco < 0 || ffValorFoco >= FONTEFILTRO_CACHE_N) return;
    cfg.cache = (unsigned)ffValorFoco;
    if (!fontefalha_filtro_definir(&cfg))
      uxNotificar("Não foi possível salvar. O valor anterior foi mantido.");
    else uxNotificar("Ajuste salvo nesta TV.");
    return;
  }
  if (ffCategoria >= 0) {
    uint64_t bit = fontefiltro_bit(ffCategoria, ffValorFoco);
    FonteFiltroConfig cfg; fontefalha_filtro(&cfg);
    if (!bit) return;
    cfg.excluir[ffCategoria] ^= bit;
    if (!fontefalha_filtro_definir(&cfg))
      uxNotificar("Não foi possível salvar. O valor anterior foi mantido.");
    else { sync_proteger_ajustes_locais(); uxNotificar("Ajuste salvo nesta TV."); }
    return;
  }
  if (ffFoco == 3) {
    frAberta = 0; ajFalhaEspelhar(); uxAbrirEditor(AJ_FILTRO_TAM_MAX);
    faRetornarFolha = 6;
  } else if (ffFoco == 9) {
    static const char *const alfabeto =
      "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789, ._-+";
    FonteFiltroConfig cfg; char contexto[160]; fontefalha_filtro(&cfg);
    snprintf(contexto, sizeof contexto, "%s · %s", i18n("Fontes e add-ons"), i18n("Filtros das fontes"));
    teclado_contexto(contexto); stCampo = AJ_FILTRO_GRUPOS;
    teclado_abrir_com("Grupos de lançamento excluídos", "Ex.: YTS, EZTV, RARBG. Vazio remove o filtro.",
                      TECLADO_LONGO, alfabeto, cfg.grupos);
    teclado_permitir_vazio(1);
  } else {
    ffCategoria = FF_CATEGORIA[ffFoco];
    if (ffCategoria == FF_CACHE) {
      FonteFiltroConfig cfg; fontefalha_filtro(&cfg); ffValorFoco = (int)cfg.cache;
    } else ffValorFoco = 0;
  }
}
static void ffVoltar(void) {
  if (frAberta != 6 || teclado_aberto()) return;
  if (ffCategoria >= 0) ffCategoria = -1;
  else { frAberta = 0; ffFechando = 1; }
}
static void ffEvento(SDL_Keycode k) {
  int *foco = ffCategoria >= 0 ? &ffValorFoco : &ffFoco;
  int n = ffCategoria >= 0 ? ffOpcoesN() : FF_LINHAS;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE || k == SDLK_LEFT) {
    ffVoltar(); return;
  }
  if (k == SDLK_UP && *foco > 0) (*foco)--;
  if (k == SDLK_DOWN && *foco + 1 < n) (*foco)++;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ffEscolher();
}

// --- folha "Capitulos no player" (owner 25/11) ------------------------------
// Desligado no topo, depois Filmes, Series e Anime, cada um com a sua chave.
// OK liga/desliga e grava na hora; Voltar fecha.
static int capFolha, capFolhaFoco;
static const char *const CAP_TIPO_NOME[3] = { "Filmes", "Séries", "Anime" };
static const char *capTiposTexto(int v) {
  static char buf[96];
  int i, n = 0;
  v &= 7;
  if (!v) return i18n("Desligado");
  buf[0] = 0;
  for (i = 0; i < 3; i++)
    if (v & (1 << i)) {
      size_t l = strlen(buf);
      snprintf(buf + l, sizeof buf - l, "%s%s", n++ ? ", " : "", i18n(CAP_TIPO_NOME[i]));
    }
  return buf;
}
static void capFolhaAbrir(void) { uxCancelar(); capFolha = 1; capFolhaFoco = 0; }
static void capFolhaEvento(SDL_Keycode k) {
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE || k == SDLK_LEFT) {
    capFolha = 0; return;
  }
  if (k == SDLK_UP && capFolhaFoco > 0) capFolhaFoco--;
  if (k == SDLK_DOWN && capFolhaFoco < 3) capFolhaFoco++;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (capFolhaFoco == 0) valor[AJ_CAPITULOS] = 0;
    else valor[AJ_CAPITULOS] = (valor[AJ_CAPITULOS] ^ (1 << (capFolhaFoco - 1))) & 7;
    gravar();
    protegerLocais();
    uxNotificar("Ajuste salvo nesta TV.");
  }
}

static int frFoco;
static int frCol;               // folha da ordem: 0 = subir, 1 = descer
static int frN;
static char frNome[FR_FOLHA_MAX][FR_NOME_MAX];
static char frApoio[FR_FOLHA_MAX][64];
static void frPor(const char *nome, const char *apoio) {
  int k;
  if (!nome || !nome[0] || frN >= FR_FOLHA_MAX) return;
  for (k = 0; k < frN; k++) if (!strcasecmp(frNome[k], nome)) return;
  snprintf(frNome[frN], FR_NOME_MAX, "%s", nome);
  snprintf(frApoio[frN], sizeof frApoio[frN], "%s", apoio ? apoio : "");
  frN++;
}
static int frAchar(const char *nome) {
  int k;
  for (k = 0; k < frN; k++) if (!strcasecmp(frNome[k], nome)) return k;
  return -1;
}
// A folha da ORDEM: primeiro os nomes da ordem, na ordem dela, depois os
// instalados que ainda nao estao nela (add-ons, depois plugins).
static void frMontarOrdem(void) {
  int i, j, k;
  char nm[FR_NOME_MAX];
  frN = 0;
  for (k = 0; k < fonteregra_ordem_n() && k < FR_ORDEM_MAX; k++)
    if (fonteregra_ordem_nome(k, nm, sizeof nm)) frPor(nm, "Não instalado");
  for (i = 0; i < addons_n(); i++)
    if (!addons_sondado(i) || addons_fornece(i, ADD_STREAM)) {
      const char *nome = addons_nome(i), *ap = addons_ativo(i) ? "" : "Desligado";
      int at = frAchar(nome);
      if (at >= 0) snprintf(frApoio[at], sizeof frApoio[at], "%s", ap);
      else if (frN < FR_ORDEM_MAX) frPor(nome, ap[0] ? ap : "Fora da ordem");
    }
  for (i = 0; i < plugins_n_repos(); i++) {
    int tot = plugins_repo_scrapers(i, NULL);
    for (j = 0; j < tot; j++) {
      PlugScraper sc;
      if (plugins_scraper(i, j, &sc)) {
        int at = frAchar(sc.nome);
        const char *ap = sc.ativo ? "Plugin" : "Desligado";
        if (at >= 0) snprintf(frApoio[at], sizeof frApoio[at], "%s", ap);
        else if (frN < FR_ORDEM_MAX) frPor(sc.nome, ap);
      }
    }
  }
  if (frFoco > frN) frFoco = frN;
  if (frFoco < 0) frFoco = 0;
}
static void frMontar(void) {
  int plugin = frAberta == 2, i, j, k;
  char nm[FR_NOME_MAX];
  if (frAberta == 7) {
    frN = EX_NFONTES;
    for (i = 0; i < frN; i++) {
      int f = ajustes_nota_fonte(i);
      snprintf(frNome[i], FR_NOME_MAX, "%s", nf_nome(f));
      snprintf(frApoio[i], sizeof frApoio[i], "%s", f == EX_METAUSER ? "Metacritic (usuários)" : "");
    }
    return;
  }
  if (frAberta == 3) { frMontarOrdem(); return; }
  frN = 0;
  if (!plugin) {
    for (i = 0; i < addons_n(); i++)
      if (!addons_sondado(i) || addons_fornece(i, ADD_STREAM))
        frPor(addons_nome(i), addons_ativo(i) ? "" : "Desligado");
  } else {
    for (i = 0; i < plugins_n_repos(); i++) {
      int tot = plugins_repo_scrapers(i, NULL);
      for (j = 0; j < tot; j++) {
        PlugScraper sc;
        if (plugins_scraper(i, j, &sc)) frPor(sc.nome, sc.ativo ? "" : "Desligado");
      }
    }
  }
  for (k = 0; k < fonteregra_n(plugin); k++)
    if (fonteregra_nome(plugin, k, nm, sizeof nm)) frPor(nm, "Não instalado");
  if (frFoco > frN) frFoco = frN;
  if (frFoco < 0) frFoco = 0;
}
static void frAbrir(int qual) { frAberta = qual == 3 ? 3 : qual ? 2 : 1; frFoco = 0; frCol = 0; frMontar(); }
// Sobe ou desce o item `k` (0..frN-1) da folha da ordem. A lista que a folha
// mostra vira a ordem (quem estava fora entra), com a troca feita.
static void frOrdemMover(int k, int dir) {
  const char *ptr[FR_FOLHA_MAX];
  char tmp[FR_NOME_MAX], ap[64];
  int j = k + dir, i;
  if (k < 0 || k >= frN || j < 0 || j >= frN) return;
  if (frAberta == 7) {
    int ordem[EX_NFONTES], t;
    for (i = 0; i < EX_NFONTES; i++) ordem[i] = ajustes_nota_fonte(i);
    t = ordem[k]; ordem[k] = ordem[j]; ordem[j] = t;
    memcpy(notaFontes, ordem, sizeof ordem);
    gravar(); frFoco = j + 1; return;
  }
  snprintf(tmp, sizeof tmp, "%s", frNome[k]); snprintf(frNome[k], FR_NOME_MAX, "%s", frNome[j]); snprintf(frNome[j], FR_NOME_MAX, "%s", tmp);
  snprintf(ap, sizeof ap, "%s", frApoio[k]); snprintf(frApoio[k], sizeof frApoio[k], "%s", frApoio[j]); snprintf(frApoio[j], sizeof frApoio[j], "%s", ap);
  for (i = 0; i < frN; i++) ptr[i] = frNome[i];
  fonteregra_ordem_definir(ptr, frN);
  frFoco = j + 1;
  sync_proteger_ajustes_locais();
}
static void frEventoOrdem(SDL_Keycode k) {
  frMontar();
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) { frAberta = 0; return; }
  if (k == SDLK_UP && frFoco > 0) frFoco--;
  if (k == SDLK_DOWN && frFoco < frN) frFoco++;
  if (k == SDLK_LEFT) frCol = 0;
  if (k == SDLK_RIGHT) frCol = 1;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (frFoco == 0 && frAberta == 7) { notaFontes[0] = -1; valor[AJ_NT_ORDEM] = 0; gravar(); }
    else if (frFoco == 0) { fonteregra_ordem_definir(NULL, 0); sync_proteger_ajustes_locais(); uxNotificar("Ordem removida."); }
    else frOrdemMover(frFoco - 1, frCol ? 1 : -1);
  }
}
static void frEvento(SDL_Keycode k) {
  int plugin = frAberta == 2;
  if (frAberta == 7) { frEventoOrdem(k); return; }
  if (frAberta == 6) { if (psCenaTipo()) fiEvento(k); else ffEvento(k); return; }
  if (frAberta >= 4) { faEvento(k); return; }
  if (frAberta == 3) { frEventoOrdem(k); return; }
  frMontar();
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE || k == SDLK_LEFT) {
    frAberta = 0; return;
  }
  if (k == SDLK_UP && frFoco > 0) frFoco--;
  if (k == SDLK_DOWN && frFoco < frN) frFoco++;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (frFoco == 0) fonteregra_limpar(plugin);
    else fonteregra_alternar(plugin, frNome[frFoco - 1]);
    // Sobe para a conta como os outros ajustes do perfil (#85).
    protegerLocais();
    uxNotificar("Ajuste salvo nesta TV.");
  }
}
// --- folha "Catálogos do destaque": busca, sugeridos e catálogos por addon ----
// Linha 0 e a busca; depois as fontes fixas, "Sugeridos" (herocat_regras.h) e
// os catálogos agrupados por addon. OK escolhe e fecha; a busca filtra por
// nome do catálogo e do addon (ao confirmar o teclado).
enum { HC_BUSCA, HC_FIXA, HC_CAB, HC_CAT, HC_VAZIO };
#define HC_LINHAS (FIL_MAX + 64)
static int hcAberta, hcFoco, hcTeclado, hcN;
static char hcBusca[48];
static struct { char tipo; int idx; char txt[96]; } hcL[HC_LINHAS];
static void hcPor(int tipo, int idx, const char *txt) {
  if (hcN >= HC_LINHAS) return;
  hcL[hcN].tipo = (char)tipo; hcL[hcN].idx = idx;
  snprintf(hcL[hcN].txt, sizeof hcL[hcN].txt, "%s", txt ? txt : "");
  hcN++;
}
static int hcFocavel(int i) { return i >= 0 && i < hcN && hcL[i].tipo != HC_CAB && hcL[i].tipo != HC_VAZIO; }
static void hcMontar(void) {
  static int el[FIL_MAX], sug[HC_SUG_MAX];
  static const char *ch[FIL_MAX], *ti[FIL_MAX];
  int total = fil_n(), n = 0, i, j, ns;
  const char *atual = fil_hero_fonte();
  hcN = 0;
  hcPor(HC_BUSCA, -1, "");
  if (!hcBusca[0]) { hcPor(HC_FIXA, 0, "Automático"); hcPor(HC_FIXA, 1, "Aleatório do catálogo"); }
  for (i = 0; i < total && n < FIL_MAX; i++) {
    int o = fil_origem_de(fil_chave(i));
    if (o == FIL_ORIGEM_COLECAO) continue;
    if (!(fil_estado(i) == FIL_NA_HOME || (o == FIL_ORIGEM_CATALOGO && !fil_linha_sem_addon(i)))) continue;
    if (!hc_filtro(hcBusca, fil_titulo(i), fil_linha_addon(i))) continue;
    el[n] = i; ch[n] = fil_chave(i); ti[n] = fil_titulo(i); n++;
  }
  ns = hcBusca[0] ? 0 : hc_sugeridos(n, ch, ti, atual, sug, HC_SUG_MAX);
  if (ns) { hcPor(HC_CAB, 0, "Sugeridos"); for (i = 0; i < ns; i++) hcPor(HC_CAT, el[sug[i]], ""); }
  for (i = 0; i < n; i++) {   // um grupo por addon, na ordem em que aparece
    const char *ad = fil_linha_addon(el[i]);
    int visto = 0;
    for (j = 0; j < i; j++) if (!strcmp(fil_linha_addon(el[j]), ad)) { visto = 1; break; }
    if (visto) continue;
    hcPor(HC_CAB, ad[0] ? 1 : 0, ad[0] ? ad : "Outros");
    for (j = i; j < n; j++) if (!strcmp(fil_linha_addon(el[j]), ad)) hcPor(HC_CAT, el[j], "");
  }
  if (!n) hcPor(HC_VAZIO, 0, "Nenhum catálogo encontrado");
  if (hcFoco >= hcN) hcFoco = hcN - 1;
  if (!hcFocavel(hcFoco)) hcFoco = 0;
}
static void hcAbrir(void) {
  const char *f = fil_hero_fonte();
  int i;
  hcAberta = 1; hcBusca[0] = 0; hcFoco = 0; hcMontar();
  for (i = 0; i < hcN; i++)
    if (hcL[i].tipo == HC_CAT && !strcmp(fil_chave(hcL[i].idx), f)) { hcFoco = i; break; }
}
static void hcEscolher(int i) {
  if (!hcFocavel(i)) return;
  if (hcL[i].tipo == HC_BUSCA) {
    hcTeclado = 1;
    teclado_abrir_com("Buscar catálogo", "Nome do catálogo ou do add-on. Vazio mostra todos.", (int)sizeof hcBusca - 1,
                      NULL, hcBusca[0] ? hcBusca : NULL);
    return;
  }
  if (hcL[i].tipo == HC_FIXA) fil_definir_hero_fonte(hcL[i].idx ? "*" : "");
  else fil_definir_hero_fonte(fil_chave(hcL[i].idx));
  sync_proteger_ajustes_locais();
  hcAberta = 0;
}
static void hcEvento(SDL_Keycode k) {
  int p;
  hcMontar();
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE || k == SDLK_LEFT) {
    hcAberta = 0; return;
  }
  if (k == SDLK_UP || k == SDLK_DOWN) {
    for (p = hcFoco + (k == SDLK_DOWN ? 1 : -1); p >= 0 && p < hcN; p += (k == SDLK_DOWN ? 1 : -1))
      if (hcFocavel(p)) { hcFoco = p; break; }
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) hcEscolher(hcFoco);
}
// Teclado da busca pronto: o texto vira o filtro (cancelar nao muda nada).
static void hcTecladoLer(void) {
  int r;
  if (!hcTeclado) return;
  r = teclado_resultado();
  if (r == TECLADO_PRONTO) { snprintf(hcBusca, sizeof hcBusca, "%s", teclado_texto()); hcFoco = 0; }
  if (r != TECLADO_NADA) hcTeclado = 0;
}
// Resumo na linha: "Todos" ou os nomes marcados.
static const char *frResumo(int plugin) {
  static char b[2][160];
  char nm[FR_NOME_MAX];
  int n = fonteregra_n(plugin), k;
  char *d = b[plugin ? 1 : 0];
  if (!n) return i18n(plugin ? "Todos os plugins ligados" : "Todos os add-ons");
  d[0] = 0;
  for (k = 0; k < n && k < 3; k++) {
    if (!fonteregra_nome(plugin, k, nm, sizeof nm)) continue;
    if (d[0]) strncat(d, ", ", 160 - strlen(d) - 1);
    strncat(d, nm, 160 - strlen(d) - 1);
  }
  if (n > 3) { char m[24]; snprintf(m, sizeof m, " +%d", n - 3); strncat(d, m, 160 - strlen(d) - 1); }
  return d;
}
// "A > B > C" na linha da ordem, ou "Nenhuma".
static const char *frOrdemResumo(void) {
  static char b[160];
  if (!fonteregra_ordem_n()) return i18n("Nenhuma");
  fonteregra_ordem_texto(b, sizeof b);
  return b;
}
// O padrao na linha, ou o aviso de que esta vazio/invalido.
static const char *frRegexTexto(void) {
  static char b[96];
  char p[FR_REGEX_MAX + 1];
  int e = fonteregra_regex_estado();
  fonteregra_regex(p, sizeof p);
  if (e < 0) return i18n("Regex inválida: ignorada");
  if (!p[0]) return i18n("Nenhum");
  // 60 bytes, recuando para nao cortar um caractere UTF-8 (ñ, emoji) no meio.
  { size_t k = strlen(p);
    if (k > 60) { k = 60; while (k > 0 && ((unsigned char)p[k] & 0xC0) == 0x80) k--; }
    snprintf(b, sizeof b, "%.*s%s", (int)k, p, strlen(p) > k ? "…" : ""); }
  return b;
}
// Sinais de regex que o teclado da TV oferece (o celular digita o que quiser,
// dentro do mesmo alfabeto). "=" e "<" ">" sao dos lookaheads/lookbehinds
// (?= ?! ?<= ?<!): sem o "=" o "(?=" chegava como "(?" e a regex era recusada.
static const char *FR_ALFA_REGEX =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789|()[]{}.*+?^$\\-_ :!/,=<>'\"&;%#@~";

// O campo "Padrão do filtro". O padrao volta para o campo: corrigir um sinal nao
// pode obrigar a redigitar tudo. Vazio apaga. Ate FR_REGEX_MAX (o teto do
// oficial e do que fica guardado), e o texto do celular entra com ñ, acento e
// emoji inteiros (ver teclado_aceitar_utf8).
static void frRegexAbrir(void) {
  char atual[FR_REGEX_MAX + 1];
  fonteregra_regex(atual, sizeof atual);
  stCampo = AJ_FONTE_REGEX_PADRAO;
  teclado_abrir_com("Padrão da regex", "Ex.: ESP|Latino|Castellano. Vazio apaga.",
                    FR_REGEX_MAX, FR_ALFA_REGEX, atual[0] ? atual : NULL);
  teclado_aceitar_utf8(1);
}
#ifdef AJUSTES_TESTE
// O caminho de verdade do campo: abre com o padrao guardado, recebe `colado`
// como texto do celular (NULL = so abrir e dar OK; `apagar` toques em "apagar"
// antes), confirma em "pronto", grava, e devolve o que ficou em fonteregra.txt
// (relido do disco) e o estado da regex.
int ajustes_teste_regex_campo(const char *colado, int apagar, char *lido, size_t n) {
  SDL_Event e;
  int i;
  frRegexAbrir();
  if (!teclado_aberto()) return -9;
  if (colado) teclado_teste_sistema(colado);
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  teclado_teste_foco(0, 0);
  e.key.keysym.sym = SDLK_DOWN;
  for (i = 0; i < 20; i++) teclado_evento(&e);          // a fileira apagar/limpar/pronto
  e.key.keysym.sym = SDLK_RETURN;
  for (i = 0; i < apagar; i++) teclado_evento(&e);      // coluna 0 = apagar
  e.key.keysym.sym = SDLK_RIGHT; teclado_evento(&e); teclado_evento(&e);
  e.key.keysym.sym = SDLK_RETURN; teclado_evento(&e);
  if (teclado_aberto()) return -8;
  ajustes_atualizar(0.016f, SDL_GetTicks());
  teclado_esquecer();
  fonteregra_carregar();
  fonteregra_regex(lido, n);
  return fonteregra_regex_estado();
}
#endif

// UM PASSO NO VALOR DA OPCAO `op` (dir = +1 ou -1), com tudo o que a mudanca
// tem de disparar, e a gravacao. Um lugar so para as setas do modo edicao e
// para o OK do interruptor: dois caminhos para o mesmo valor eram duas listas
// de efeitos colaterais para manter iguais.
// Uma escolha final: persiste uma vez antes dos efeitos externos. Navegar no
// seletor nunca passa por aqui, inclusive para idiomas e limite de fileiras.
// PERFIL INFANTIL: mudar a marca de um perfil COM PIN pede o PIN (verificado no
// servidor, perfis_verificar_pin, que BLOQUEIA: roda num fio). Sem PIN, aplica
// na hora. O PIN digitado vai para o fio, e e apagado la; nao ha log dele.
static void uxNotificar(const char *s);
static pthread_t kidFio;
static atomic_int kidEstado;           // 0 livre, 1 verificando, 2 aceito, 3 recusado, 4 sem rede
static int kidIdx, kidAlvo;
static char kidPin[24];
static int kidFioVivo;
static void *kidTrabalho(void *u) {
  int v = perfis_verificar_pin(kidIdx, kidPin);
  (void)u;
  memset(kidPin, 0, sizeof kidPin);
  atomic_store(&kidEstado, v > 0 ? 2 : (v == 0 ? 3 : 4));
  return NULL;
}
static void kidPedirPin(void) {
  teclado_abrir_com("PIN do perfil", "Digite o PIN para mudar a marca de perfil infantil.", 8, "0123456789", NULL);
  teclado_tipo(TECLADO_TIPO_SENHA);
  teclado_mascarar(1);
  ajPinDono(kidIdx);
  stCampo = AJ_PERFIL_INFANTIL;
}
static int kidMudar(int ligado) {
  const ContaPerfil *p = perfis_item_ativo();
  if (ligado == perfil_infantil_ativo()) return 1;
  if (atomic_load(&kidEstado) == 1) return 1;   // ja verificando
  if (p && perfis_acesso_protegido(p)) { kidIdx = p->indice; kidAlvo = ligado; kidPedirPin(); return 1; }
  if (!perfil_infantil_definir(perfis_ativo(), ligado)) return 0;
  uxNotificar(ligado ? "Perfil infantil ligado neste perfil." : "Perfil infantil desligado neste perfil.");
  return 1;
}
static void kidDigitado(const char *pin) {
  snprintf(kidPin, sizeof kidPin, "%s", pin);
  if (kidFioVivo) { pthread_join(kidFio, NULL); kidFioVivo = 0; }
  atomic_store(&kidEstado, 1);
  if (pthread_create(&kidFio, NULL, kidTrabalho, NULL) != 0) {
    memset(kidPin, 0, sizeof kidPin);
    atomic_store(&kidEstado, 4);
  } else kidFioVivo = 1;
}
static void kidRecolher(void) {
  int e = atomic_load(&kidEstado);
  if (e < 2) return;
  if (kidFioVivo) { pthread_join(kidFio, NULL); kidFioVivo = 0; }
  atomic_store(&kidEstado, 0);
  if (e == 2) {
    if (perfil_infantil_definir(kidIdx, kidAlvo))
      uxNotificar(kidAlvo ? "Perfil infantil ligado neste perfil." : "Perfil infantil desligado neste perfil.");
  } else if (e == 3) uxNotificar("PIN incorreto");
  else uxNotificar("Sem conexão para conferir o PIN.");
}

// NOTAS NO TITULO (decisao do dono, 07/10): os oito "qual nota o MDBList baixa"
// (AJ_MDB_*) sairam da tela. Ligar uma nota liga o par dela na conta e, se a
// nota vem do MDBList, o MDBList tambem — senao a linha ligada nao mostraria
// nada. Desligar nao mexe no par (outro aparelho pode usar).
static void notaLigarPar(int op) {
  int par = -1, mdb = 1;
  switch (op) {
    case AJ_NT_IMDB: par = AJ_MDB_IMDB; mdb = 0; break;
    case AJ_NT_TRAKT: par = AJ_MDB_TRAKT; mdb = 0; break;
    case AJ_NT_TMDB: par = AJ_MDB_TMDB; break;
    case AJ_NT_TOMATES: par = AJ_MDB_TOMATES; break;
    case AJ_NT_AUDIENCIA: par = AJ_MDB_AUDIENCIA; break;
    case AJ_NT_META: case AJ_NT_METAUSER: par = AJ_MDB_META; break;
    case AJ_NT_LETTER: par = AJ_MDB_LETTER; break;
    case AJ_NT_MAL: par = AJ_MDB_MAL; break;
    case AJ_NT_EBERT: case AJ_NT_SCORE: break;
    default: return;
  }
  if (par >= 0) valor[par] = 0;      // 0 = Ligado
  if (mdb) valor[AJ_MDB_LIGADO] = 0;
}
static int ajOrigemDireto = AJLOG_AJUSTES;   // quem chamou: a tela, ou a Central via ajustes_rapido_passo
static int ajFonteConfirmar(void *u) { (void)u; return gravar(); }
static int ajFonteAplicar(int op, int novo) {
  int slot = ajFonteSlot(op), base = ajFonteBase(op), n = legfontes_n();
  int anterior = legfontes_selecionada(slot);
  if (novo >= base && novo < base + n) {
    int ok = legfontes_escolher(slot, novo - base);
    if (ok && !slot) player_leg_estilo_tocou(PLR_LEG_FONTE);
    if (ok && op == AJ_FONTE_UI) ajFonteInterfaceAplicar();
    return ok;
  }
  if (novo == base + n) {
#ifdef NV_ANDROID
    return legfontes_pedir_importacao(slot);
#else
    if (pfBloqueado()) { ajFonteUrlOp = 0; return 0; }
    ajFonteUrlOp = op; ajFonteUrlSessao = nv_perfil_sessao_ler();
    teclado_abrir_com("Importar fonte TTF/OTF", "URL direta de uma fonte TTF ou OTF (https://…). Até 32 MB.",
      TECLADO_LONGO, CUR_ALFA_URL, NULL);
    return 1;
#endif
  }
  int excluir = base + n + 1;
  if (novo == excluir && anterior >= 0) {
    int ok = legfontes_remover(anterior);
    if (ok) ajFonteInterfaceAplicar();
    return ok;
  }
  if (novo < 0 || novo >= base) return 0;
  if (!slot) {
    if (!player_leg_fonte_definir(novo)) return 0;
    ajLegendaEspelhar();
  } else {
    int antes = valor[op]; valor[op] = novo;
    if (!legfontes_escolher_transacao(slot, -1, ajFonteConfirmar, NULL)) { valor[op] = antes; return 0; }
    if (op == AJ_FONTE_UI) ajFonteInterfaceAplicar();
  }
  return 1;
}
static int definirValorDireto(int op, int novo) {
  int antes, memoriaAntes = memoriaEscolhida, bibliotecaAntes = bibliotecaFonteEscolhida;
  if (op < 0 || op >= AJ_N || !ajOpcaoDisponivel(op) ||
      (OPCOES[op].tipo != OP_ESCOLHA && OPCOES[op].tipo != OP_NUMERO)) return 0;
  // O Desfazer pode repor a reserva persistida, que nao e uma cor selecionavel.
  if (op != AJ_TEMA || novo != AJ_TEMA_SEGURO) novo = limita(op, novo);
  if (ajFonte(op)) return ajFonteAplicar(op, novo);
  if (op == AJ_SALVOS_DEST && !ajustes_fonte_oferecida(novo, trakt_ativo(), simkl_ativo())) return 0;
  if(op==AJ_GUIA_ORDEM) {
    antes=valor[op];valor[op]=novo;
    if(!gravar()) { valor[op]=antes;return 0; }
    guia_reordenar();return 1;
  }
  if (ajLegendaPrincipal(op)) return ajLegendaDefinir(op, novo);
  if (ajFalhaBackend(op)) return ajFalhaDefinir(op, novo);
  if(op==AJ_IPTV_ATIVA && iptvForm.tipo && iptvForm.nova) { iptvForm.ativa=novo==0;valor[op]=novo;return 1; }
  if(op==AJ_IPTV_CONTA || op==AJ_IPTV_ATIVA) {
    int ok=op==AJ_IPTV_CONTA?iptv_conta_selecionar(novo):iptv_conta_ativar(novo==0);
    ajIptvEspelhar();
    if(ok && op==AJ_IPTV_ATIVA)guia_recarregar(1);
    return ok;
  }
  if (op == AJ_SEEKR_LIGADO && novo == 0 && !previaCredencial()) {
    uxNotificar(previaPedirCredencial());
    return 0;
  }
  if (op == AJ_XTREAM_CONEXOES) {
    xtream_definir_conexoes_modo(novo);
    valor[op] = xtream_conexoes_modo();
    return valor[op] == novo;
  }
  if (op == AJ_PROVEDORES_ESCOPO) {
    int ok = ajustes_definir_provedores_compartilhados(novo == 0);
    if (!ok) uxNotificar("Não foi possível agora. Tente novamente.");
    return ok;
  }
  if (op == AJ_PERFIL_PESQ) {
    pessoas_definir_pesquisavel(novo == 0);
    return 1;
  }
  int posicaoAntes = valor[AJ_LEG2_POSICAO];
  if (op == AJ_LEG2_POS) valor[AJ_LEG2_POSICAO] = 0;
  if (op == AJ_VIDRO_FOSCO && novo == 2) gpun_fosco_reiniciar();
  if (op == AJ_VIDRO && novo != 1 && (valor[op] == 1 || gpun_fosco_vetado() || gpun_vidro_vetado())) gpun_fosco_reiniciar();
  if (op == AJ_PERFIL_INFANTIL) return pfMudarInfantil(novo == 0);
  if (op == AJ_CW_RETOMAR_AUTO) {
    // V_LIGA: 0 = Ligado. ajustes_cw_retomar_auto_definir ja faz a
    // transacao/rollback do contrato persistido; valor[] e so o espelho.
    int ok;
    ajOrigem = ajOrigemDireto;
    ok = ajustes_cw_retomar_auto_definir(novo == 0);
    ajOrigem = 0;
    valor[op] = ajustes_cw_retomar_auto() ? 0 : 1;
    return ok;
  }
  if (op == AJ_PERFIL_LIVETV && (perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo()))) return 0;
  if (op == AJ_TELA_INICIAL && novo == AJ_TELA_GUIA_AO_VIVO && !ajustes_perfil_livetv(perfis_ativo())) return 0;
  if (op == AJ_DVR_SMB_ATIVO && !dvrSmbSuportado()) return 0;
  if (op == AJ_DIARIO_NUVEM) {
    if (novo != 0 && diarionuvem_ligado()) {
      diarionuvem_pedir_desligar();
      valor[op] = diarionuvem_ligado() ? 0 : 1;
      return 0;
    }
    diarionuvem_definir(novo == 0);
    valor[op] = diarionuvem_ligado() ? 0 : 1;
    return 1;
  }
  if (op == AJ_FAROL_RECOMENDAR) {
    if (perfil_ajustes_travados(perfis_ativo())) { farolGostoEspelhar(); return 0; }
    farol_recomendar_definir(novo == 0, NULL);
    farolGostoEspelhar();
    return 1;
  }
  if (op == AJ_FAROL_LLM_SO_ESTA_TV) {
    if (perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo())) {
      farolGostoEspelhar();
      return 0;
    }
    if (farolgostoui_llm_definir) farolgostoui_llm_definir(novo == 1);
    farolGostoEspelhar();
    return 1;
  }
  if (op == AJ_SENSE_BYOK_PROVEDOR) {
    if (perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo()) ||
        novo < 0 || novo >= SENSE_BYOK_N) {
      byokEspelhar();
      return 0;
    }
    if (!sensebyok_definir_provedor ||
        !sensebyok_definir_provedor((SenseByokProvedor)novo)) {
      byokEspelhar();
      return 0;
    }
    byokEspelhar();
    return 1;
  }
  antes = valor[op];
  if (novo == antes && !(op == AJ_LEG2_POS && posicaoAntes != 0) &&
      (op != AJ_TEX_MB || memoriaEscolhida) && (op != AJ_SALVOS_DEST || bibliotecaFonteEscolhida)) return 1;
  if (op == AJ_TEX_MB && texAcima(novo)) return 0;
  if (op == AJ_TEX_MB) memoriaEscolhida = 1;
  if (op == AJ_SALVOS_DEST) bibliotecaFonteEscolhida = 1;
  // Heranca roda na leitura (ajustes_complementar_do_principal): ligar ou
  // desligar nao sobrescreve os ajustes salvos deste perfil. Mexer numa chave
  // herdada a tira da heranca; as demais continuam seguindo o principal.
  { int herdadoAntes = op >= 0 && op < AJ_N ? herdado[op] : 0;
    if (!edPerfil && op != AJ_AJUSTES_DO_PRINCIPAL && perfis_ativo() == herdPerfil && op >= 0 && op < AJ_N)
      herdado[op] = 0;
    valor[op] = novo;
  if (op == AJ_ASS_MOTOR) assMotorPublicar();
  if (op == AJ_FAROL_AVISOS) farolAvisosPublicar();
  if (op == AJ_DORMIU) dormiuPublicar();
  if (novo == 0) notaLigarPar(op);
  { int ok; ajOrigem = ajOrigemDireto; ok = gravar(); ajOrigem = 0;
    if (!ok) {
      valor[op] = antes; valor[AJ_LEG2_POSICAO] = posicaoAntes; memoriaEscolhida = memoriaAntes; bibliotecaFonteEscolhida = bibliotecaAntes;
      if (op >= 0 && op < AJ_N) herdado[op] = herdadoAntes;
      if (op == AJ_ASS_MOTOR) assMotorPublicar();
      if (op == AJ_FAROL_AVISOS) farolAvisosPublicar();
      if (op == AJ_DORMIU) dormiuPublicar();
      return 0; } } }
  if (op == AJ_INTRO_ENVIO && !ajustes_intro_envio() && intro_votos_revogar)
    intro_votos_revogar();
  if (!edPerfil && op == AJ_AJUSTES_DO_PRINCIPAL) {
    if (novo == 0) ajustes_heranca_aplicar_ativo();
    else ajustes_heranca_restaurar_base();
    publicarPreferenciasPerfil();
    aplicarIdioma(AJ_LEG_LINGUA);
    aplicarIdioma(AJ_LEG_LINGUA2);
    aplicarIdioma(AJ_AUD_LINGUA);
    aplicarIdioma(AJ_AUD_LINGUA2);
    tamanhoUiAplicar();
    gfx_escala_txt_definir(ajustes_escala_texto());
  }
  if ((op == AJ_DV_MKV || op == AJ_DV7 || op == AJ_DV7_MAPPING) && antes != 0 && novo == 0) video_dv_guard_reiniciar();
  if (op == AJ_LIVETV_SUGERIR) guia_sugestoes_mudaram();
  if (op == AJ_LIVETV_AGRUPAR) guia_reordenar();
  if (op == AJ_FIL_LIMITE) {
    fil_ajustar_limite(novo);
    valor[op] = fil_limite_gravado();
    fil_confirmar_limite();
  }
  if(op==AJ_DEBRID_LIGADO || op==AJ_ADDONS_LIGADO)ajPenFeaturesApply();
  if(op==AJ_LEG_ESTILO_LIGADO)player_leg_estilo_mudou();
  if(op==AJ_AUD_ORIGINAL)aplicarIdioma(AJ_AUD_LINGUA);
  if (op == AJ_LEG_LINGUA || op == AJ_LEG_LINGUA2 || op == AJ_AUD_LINGUA || op == AJ_AUD_LINGUA2) aplicarIdioma(op);
  if (op == AJ_IDIOMA) { idiomaEscolhido(); desc_repetir(); }
  if (op == AJ_PREVIA_PROVEDOR) {
    if (antes != novo) { ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1; }
    previaAplicar();
  }
  if (op == AJ_BARRAS_PRETAS) barraspretas_invalidar();
  if (op == AJ_ASS_MOTOR) assrender_motor_invalidar();   /* epoca sobe, mesmo pts pede de novo, motor que saiu solta tudo */
  if (op == AJ_TAMANHO_UI) tamanhoUiAplicar();
  if (op == AJ_ESCALA_TEXTO) gfx_escala_txt_definir(ajustes_escala_texto());
  if (op == AJ_INTERFACE_MODO) {
    interfaceAplicar();
    scrollY = velY = 0.0f;
    uxTopo = -1; uxCabLayout = 0;
#ifdef NV_TOUCH_UI
    ajToqueLimpar(); ajToqueCamada();
    memset(ajToqueOffset, 0, sizeof ajToqueOffset);
    ponteiro_cancelar_toque();
#endif
  }
  if (op == AJ_ICONE_APP) iconeapp_aplicar_plataforma();
  if (op == AJ_CW_FONTE || op == AJ_SALVOS_DEST || op == AJ_SOCIAL) desc_repetir();
  // A fonte decide so esta fileira: refaz-la, alem do ciclo completo (#244).
  if (op == AJ_CW_FONTE || op == AJ_CW_PROXIMO) desc_refazer_continuar();
  if (op == AJ_CW_ORDEM || op == AJ_CW_NAO_EXIBIDOS || op == AJ_CW_CONCLUIDO || op == AJ_CW_MINIMO || op == AJ_CW_RETIDO_TAMBEM)
    desc_refazer_continuar();
  if (op == AJ_TEX_MB) tex_definir_orcamento_mb(ajustes_tex_mb());
  if (op == AJ_EPG_MEMORIA) ajEpgMemoriaAplicar();
  // Picking 4K again = try again: forget that this TV did not hold it.
  if (op == AJ_RESOLUCAO && novo == RES_4K) {
    char *m = dados_ler(RES_ARQ_RECUO);
    if (m) { free(m); dados_apagar(RES_ARQ_RECUO); printf("[4k] 4K escolhido de novo: tenta outra vez no proximo arranque\n"); }
  }
  // Back to Automatic = measure again at the next launch.
  if (op == AJ_RESOLUCAO && novo == RES_AUTO) dados_apagar(RES_ARQ_AUTO);
  if (op == AJ_ENQUETES) enquete_definir_optout(novo != 0);
  if (op == AJ_ADDONS_PRINCIPAL) sync_iniciar();
  if (op == AJ_SELOS_PACOTE) { selospacote_escolher(novo - 1); spEspelhar(); }
  if (op == AJ_PLAYER_EXTERNO || op == AJ_PLAYER_ANIME) {
    int b = novo - ppBase(op) - 3, k = op == AJ_PLAYER_ANIME;
    ppPkg[k][0] = 0;
#ifdef NV_ANDROID
    if (b >= 0 && b < ppN()) snprintf(ppPkg[k], sizeof ppPkg[k], "%s", extplayer_app_pkg(b));
#endif
    ppGravar();
  }
  // Modelo de regex (#202): escolher um troca o padrao; "Personalizado" so
  // deixa o padrao como esta.
  if (op == AJ_FONTE_REGEX_MODELO && novo > 0) fonteregra_definir_regex(fonteregra_modelo(novo));
  protegerLocais();
  return 1;
}
static void mudarValorDireto(int op, int dir) {
  if (op == AJ_XTREAM_CONEXOES) valor[op] = xtream_conexoes_modo();
  definirValorDireto(op, passoAdiante(op, dir));
}

// A porta de entrada: pede a folha de aviso quando a mudanca passa do que sempre
// coube e, feita a mudanca, avisa o diario do modo seguro.
static void mudarValor(int op, int dir) {
  int antes = riscoDe(op) ? riscoAtual(op) : 0;
  Uint32 agora = SDL_GetTicks();
  if (riscoPedirConfirmacao(op, dir)) return;
  if (!riscoTem[op] || agora - riscoT[op] > RISCO_RAJADA_MS) riscoOrigem[op] = antes;
  riscoT[op] = agora; riscoTem[op] = 1;
  mudarValorDireto(op, dir);
  riscoNotar(op, riscoOrigem[op]);
}

// Interruptor = escolha entre Ligado e Desligado. E o `renderToggleRow` do web:
// OK troca, e o desenho e a pilula do guia, nao um valor em texto.
static int ehInterruptor(int op) {
  return op >= 0 && OPCOES[op].tipo == OP_ESCOLHA && OPCOES[op].valores == V_LIGA;
}

#include "ajustes_ux_dados.inc"
#include "ajustes_ux_interacao.inc"
#include "ajustes_ux_perfil.inc"
#include "ajustes_tri.inc"

static int previaAbrirFluxoCredencial(void) {
  if (pfBloqueado()) { ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1; return 0; }
  ajSeekrAtivarDepois = 1; ajSeekrAtivarPerfil = -1;
  if (previaOpenSeek()) {
    if (!openseek_endereco()[0]) {
      stCampo = AJ_OPENSEEK_SERVIDOR;
      teclado_abrir_com("Endereço do servidor OpenSeek", "IP e porta na sua rede: 192.168.1.5:8787. Vazio apaga.", 64, ST_ALFA_PORTAL, NULL);
    } else {
      stCampo = AJ_OPENSEEK_PAREAR;
      teclado_abrir_com("Código de pareamento ou convite", "8 letras (XXXX-XXXX) ou o convite de 16 letras que o dono enviou.", 200, ST_ALFA_PORTAL, NULL);
    }
  } else {
    stCampo = AJ_SEEKR_CHAVE;
    teclado_abrir_com("Chave do Seekr", "Chave pessoal: seekr.tv. Vazio apaga.", 90, SEEKR_ALFA, NULL);
  }
  return 1;
}
// A espera "liga as miniaturas quando a credencial chegar" ainda vale? Morre com a
// trava infantil e com o provedor que nao e o dela, MESMO com o teclado ainda
// aberto (perfil -1): o pareamento em voo e do OpenSeek; a linha aberta diz o resto.
static int ajSeekrEsperaValida(void) {
  if (pfBloqueado()) return 0;
  if (ajSeekrAtivarPerfil >= 0) return previaOpenSeek();
  if (stCampo == AJ_SEEKR_CHAVE) return !previaOpenSeek() && !previaLocal();
  if (stCampo == AJ_OPENSEEK_SERVIDOR || stCampo == AJ_OPENSEEK_PAREAR) return previaOpenSeek();
  return 0;
}
// A linha de credencial que o teclado devolveu ainda e do provedor escolhido?
static int ajCredencialDoProvedor(int campo) {
  if (campo == AJ_SEEKR_CHAVE) return !previaOpenSeek() && !previaLocal();
  if (campo == AJ_OPENSEEK_SERVIDOR || campo == AJ_OPENSEEK_PAREAR) return previaOpenSeek();
  return 1;
}
static void triSegCancelar(void) {
  triSegOp = triSegPerfil = triSegRota = -1;
  triSegDesde = 0;
  triSegDisparou = 0;
}
static int triSegElegivel(int op) {
  int di = debIdx(op);
  if (di >= 0) return debrid_origem(DEB_SERV[di]) > 0;
  if (op == AJ_JF_ENTRAR) return jellyfin_conectado();
  if (op == AJ_EM_ENTRAR) return emby_conectado();
  if (op == AJ_PX_ENTRAR) return plex_conectado();
  return 0;
}
static void triSrvTestarConexao(int op) {
  triSrvTesteOp = op;
  triSrvTestePerfil = perfis_ativo();
  triSrvTesteDesde = SDL_GetTicks() ? SDL_GetTicks() : 1;
  // Each click owns one tagged refresh: an older one (background or a previous
  // click) still in flight never answers for this one. 0: nothing was queued.
  triSrvTesteVersao = op == AJ_JF_ENTRAR ? jellyfin_testar_bibliotecas()
                    : op == AJ_EM_ENTRAR ? emby_testar_bibliotecas() : plex_testar_bibliotecas();
  triSrvTesteRes = triSrvTesteVersao ? 1 : 3;
}
static void triAbrirAcaoCurta(int op) {
  int di = debIdx(op);
  if (di >= 0) {
    if (triBladeLayout()) { pgDebAbrir(op); return; }   // TV: chave, teste e QR no inspetor
    if (debrid_origem(DEB_SERV[di]) == 0) addonguia_abrir(AG_CONECTAR, 0, NULL);
    else { triSheetModo = 1; triSheetOp = op; triSheetFoco = 0; }
    return;
  }
  if (op == AJ_JF_ENTRAR || op == AJ_EM_ENTRAR || op == AJ_PX_ENTRAR) {
    int con = op == AJ_JF_ENTRAR ? jellyfin_conectado() : op == AJ_EM_ENTRAR ? emby_conectado() : plex_conectado();
    int prov = op == AJ_JF_ENTRAR ? 1 : op == AJ_EM_ENTRAR ? 2 : 0;
    if (!con || ajustes_pagina(NULL, NULL, NULL)) {
      if (triSrvTesteOp == op) { triSrvTesteOp = -1; triSrvTesteRes = 0; }
      ajServidorAbrir(prov);
    } else { triSheetModo = 2; triSheetOp = op; triSheetFoco = 0; }
  }
}
static void triAbrirBuscaAutorizacao(int op, int subacao) {
  // Uma linha que esta plataforma nao tem (OpenSeek no .wgt) nem pede autorizacao.
  if (op < 0 || op >= AJ_N || foraDestaPlataforma(op) || !ajOpcaoDisponivel(op)) return;
  triBuscaAuthOp = op;
  triBuscaAuthSub = subacao;
  triBuscaAuthFoco = 0;
}
static void triBuscaAutorizarExecutar(void) {
  int op = triBuscaAuthOp, sub = triBuscaAuthSub;
  int reqs[4], nr = 0, k, r;
  if (pfBloqueado()) {
    triBuscaAuthOp = -1; triBuscaAuthSub = 0; triBuscaAuthFoco = 0;
    return;
  }
  triBuscaAuthOp = -1; triBuscaAuthSub = 0; triBuscaAuthFoco = 0;
  if (op < 0 || op >= AJ_N) return;
  // Antes de tocar em Avancadas, provedor ou requisitos: a linha tem de existir
  // nesta plataforma (foraDestaPlataforma) e agora (ajOpcaoDisponivel).
  if (foraDestaPlataforma(op) || !ajOpcaoDisponivel(op)) return;
  if (uxAvancada(op) && !lig(AJ_AVANCADAS)) definirValorDireto(AJ_AVANCADAS, 0);
  // A linha pedida e de um provedor de miniaturas: escolhe esse provedor antes
  // de ligar (e de pedir a credencial dele), senao a busca cai na do outro.
  // Onde a linha OpenSeek ou o seletor de provedor nao existem, nada muda.
  if (op >= AJ_OPENSEEK_SERVIDOR && op <= AJ_OPENSEEK_ULT) {
    if (!foraDestaPlataforma(op) && !foraDestaPlataforma(AJ_PREVIA_PROVEDOR) && ajOpcaoDisponivel(op))
      definirValorDireto(AJ_PREVIA_PROVEDOR, 1);
  }
  else if (op == AJ_SEEKR_CHAVE || op == AJ_SEEKR_TESTAR || op == AJ_SEEKR_AJUSTE) definirValorDireto(AJ_PREVIA_PROVEDOR, 0);
  else if (op == AJ_MINIATURA_RES && previaLocalCapaz()) definirValorDireto(AJ_PREVIA_PROVEDOR, 2);
  r = op;
  for (k = 0; k < 4; k++) {
    int p = uxRequisito(r);
    if (p < 0 || p == r) break;
    reqs[nr++] = p;
    r = p;
  }
  for (k = nr - 1; k >= 0; k--) {
    int p = reqs[k];
    if (p == AJ_SEEKR_LIGADO && !previaCredencial()) {
      focarOpcao(p);
      previaAbrirFluxoCredencial();
      return;
    }
    if ((ehInterruptor(p) || OPCOES[p].valores == V_LIGA_AUTO) && !lig(p)) definirValorDireto(p, 0);
  }
  focarOpcao(op);
  if (sub == TRI_BUSCA_SUB_TESTE && debIdx(op) >= 0) {
    if (debrid_origem(DEB_SERV[debIdx(op)]) > 0) adTesteIniciar(debServicoDeOp(op));
    else addonguia_abrir(AG_CONECTAR, 0, NULL);
  } else if (sub == TRI_BUSCA_SUB_SERVIDOR &&
             (op == AJ_JF_ENTRAR || op == AJ_EM_ENTRAR || op == AJ_PX_ENTRAR)) {
    int con = op == AJ_JF_ENTRAR ? jellyfin_conectado() : op == AJ_EM_ENTRAR ? emby_conectado() : plex_conectado();
    if (con) { triSheetModo = 3; triSheetOp = op; triSheetFoco = 0; }
  } else if (sub == TRI_BUSCA_SUB_EDITOR) {
    if (op == AJ_PERFIL_ATIVO) pfAbrir();
    else uxAbrirEditor(op);
  }
}
static int triBuscaAuthEvento(SDL_Keycode k) {
  if (triBuscaAuthOp < 0) return 0;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) {
    triBuscaAuthOp = -1; triBuscaAuthSub = 0; triBuscaAuthFoco = 0;
    uxVoltarBusca();
    return 1;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    triBuscaAuthFoco = (k == SDLK_RIGHT) ? 1 : 0;
    return 1;
  }
  if (k == SDLK_UP || k == SDLK_DOWN) return 1;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (triBuscaAuthFoco == 0) triBuscaAutorizarExecutar();
    else { triBuscaAuthOp = -1; triBuscaAuthSub = 0; triBuscaAuthFoco = 0; uxVoltarBusca(); }
    return 1;
  }
  return 1;
}
static int triSheetEvento(SDL_Keycode k) {
  int maxF;
  if (!triSheetModo) return 0;
  maxF = triSheetModo == 1 ? (debTemLocal(triSheetOp) ? 2 : 1) : triSheetModo == 2 ? 2 : 1;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_LEFT) {
    if (triSheetModo == 3 && k == SDLK_LEFT) { triSheetFoco = 0; return 1; }
    triSheetModo = 0; triSheetOp = -1; triSheetFoco = 0; debRemoverArmado = 0;
    return 1;
  }
  if (triSheetModo == 3 && k == SDLK_RIGHT) { triSheetFoco = 1; return 1; }
  if (k == SDLK_UP) { debRemoverArmado = 0; if (triSheetFoco > 0) triSheetFoco--; return 1; }
  if (k == SDLK_DOWN) { debRemoverArmado = 0; if (triSheetFoco < maxF) triSheetFoco++; return 1; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    int op = triSheetOp, modo = triSheetModo, foco = triSheetFoco;
    triSheetModo = 0; triSheetOp = -1; triSheetFoco = 0;
    if (modo == 1) {
      if (foco == 0) { debRemoverArmado = 0; addonguia_abrir(AG_CONECTAR, 0, NULL); }
      else if (foco == 1) { debRemoverArmado = 0; if (debServicoDeOp(op) >= 0) adTesteIniciar(debServicoDeOp(op)); }
      else if (debTemLocal(op)) {
        // Remover a chave desta TV pede 2 OK, como na folha da chave.
        if (debRemoverArmado != op) {
          debRemoverArmado = op;
          triSheetModo = 1; triSheetOp = op; triSheetFoco = 2;
        } else {
          debRemoverArmado = 0;
          debDefinir(op, "");
        }
      }
    } else if (modo == 2) {
      int prov = op == AJ_JF_ENTRAR ? 1 : op == AJ_EM_ENTRAR ? 2 : 0;
      if (foco == 0) { if (triSrvTesteOp == op) { triSrvTesteOp = -1; triSrvTesteRes = 0; } srvsetup_abrir(prov); }
      else if (foco == 1) triSrvTestarConexao(op);
      else { triSheetModo = 3; triSheetOp = op; triSheetFoco = 0; }
    } else if (modo == 3 && foco == 1) {
      if (op == AJ_JF_ENTRAR) { jellyfin_esquecer(); desc_repetir_silencioso(); }
      else if (op == AJ_EM_ENTRAR) { emby_esquecer(); desc_repetir_silencioso(); }
      else if (op == AJ_PX_ENTRAR) { plex_esquecer(); desc_repetir_silencioso(); }
      if (triSrvTesteOp == op) { triSrvTesteOp = -1; triSrvTesteRes = 0; }
      uxNotificar(i18n("Servidor desconectado."));
    }
    return 1;
  }
  return 1;
}

static const char *uxCaminho(int op);
static const char *uxBloco(int op);
static void eventoTela(const SDL_Event *e);
static int ajModalAberto(void);
// AFUNDAR NO TOQUE: nas colunas o OK afunda o item e a acao roda 130 ms depois. Outra
// tecla nao espera: solta a acao guardada e segue.
static SDL_Event okGuardado[2];
static int okN;
static Uint32 okEm;
static void ajustes_evento_ja(const SDL_Event *e);
static int ajFolhaVisivel(void);
static void okSoltar(void) { SDL_Event q[2]; int n = okN, i; memcpy(q, okGuardado, sizeof q); okN = 0; for (i = 0; i < n; i++) ajustes_evento_ja(&q[i]); }
static void okPasso(void) { if (okN && (Sint32)(SDL_GetTicks() - okEm) >= NV_MV_TOQUE_MS) okSoltar(); }
void ajustes_evento(const SDL_Event *e) {
  int tecla = e->type == SDL_KEYDOWN || e->type == SDL_KEYUP, ok = tecla && uxOk(e->key.keysym.sym);
  if (e->type == SDL_KEYDOWN) { SDL_Keycode k = e->key.keysym.sym; r2FDx = (k == SDLK_RIGHT) - (k == SDLK_LEFT); r2FDy = (k == SDLK_DOWN) - (k == SDLK_UP); }
  if (okN && e->type == SDL_KEYUP && ok) { if (okN < 2) okGuardado[okN++] = *e; return; }
  if (okN && tecla) okSoltar();
#ifndef AJUSTES_TESTE
  if (ok && e->type == SDL_KEYDOWN && !e->key.repeat && SDL_WasInit(SDL_INIT_VIDEO) && r2Ativo() && !teclado_aberto() && !ajFolhaVisivel() && !guiaAberto && !tourAberto && !ajustes_animacoes_reduzidas()) {
    r2Tocar(); okGuardado[0] = *e; okN = 1; okEm = SDL_GetTicks(); return;
  }
#endif
  ajustes_evento_ja(e);
}
static void ajustes_evento_ja(const SDL_Event *e) {
  pediuRelogio = 0;
  // A trava pode chegar entre dois quadros: a pagina do Sense nao fica com esta tecla.
  if (tourAberto && pfTravado()) { pfVigiar(); return; }
  if (e->type == SDL_KEYDOWN) {
    afSujo = 1;
    if (ajFolhaAbrindo() && uxOk(e->key.keysym.sym)) return;   // a folha ainda sai do relogio
  }
  if (pgTeclaReter(e)) return;   // a tela ainda entra: a tecla espera a lista
  if (e->type == SDL_KEYUP && (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER)) {
    if (triSegConsumirUp) { triSegConsumirUp = 0; return; }
    if (triSegDesde) {
      int opUp = triSegOp, disp = triSegDisparou;
      int perf = triSegPerfil, rota = triSegRota;
      triSegCancelar();
      if (!disp && opUp >= 0 && opUp == focoOp && perf == perfis_ativo() && rota == triRota() &&
          !ajModalAberto() && !triSheetModo && triBuscaAuthOp < 0) {
        AJ_ESCALA_INI();
        triAbrirAcaoCurta(opUp);
        AJ_ESCALA_FIM();
      }
      return;
    }
  }
  if (e->type == SDL_KEYDOWN) {
    SDL_Keycode sym = e->key.keysym.sym;
    int isOk = sym == SDLK_RETURN || sym == SDLK_KP_ENTER;
    if (triSegDesde && !isOk) triSegCancelar();
    if (isOk && e->key.repeat && triSegDesde) return;
    if (isOk && !e->key.repeat && !guiaAberto && !tourAberto && !apoioAberto && !teclado_aberto() &&
        !pfTela && !afCt.passo && !riscoFolha && !hcAberta && !frAberta && !filAberta && !uxEditor &&
        !debFolhaOp && !clAberta() && !eqModalAberta() &&
        !triSheetModo && triBuscaAuthOp < 0 && !triUtil && !focoIndice && triIlha == TRI_LISTA &&
        focoOp >= 0 && triSegElegivel(focoOp)) {
      Uint32 ts = e->key.timestamp ? e->key.timestamp : SDL_GetTicks();
      triSegOp = focoOp;
      triSegDesde = ts ? ts : 1;
      triSegPerfil = perfis_ativo();
      triSegRota = triRota();
      triSegDisparou = 0;
      triSegConsumirUp = 0;
      return;
    }
  }
#ifdef NV_TOUCH_UI
  if (e->type == SDL_KEYDOWN) ajToqueLimpar();
#endif
  AJ_ESCALA_INI();
  if(navigationBackFocus&&nv_tecla_voltar(e))navigationBackFocus=0;
  if(navigationBackFocus&&e->type==SDL_KEYDOWN&&(e->key.keysym.sym==SDLK_RETURN||e->key.keysym.sym==SDLK_KP_ENTER)){
    navigationBackFocus=0;SDL_Event back=*e;back.key.keysym.sym=SDLK_ESCAPE;eventoTela(&back);AJ_ESCALA_FIM();return;
  }
  if (guiaAberto) { guiaEvento(e); AJ_ESCALA_FIM(); return; }
  // The tour owns horizontal card/button traversal and scrolling between rows.
  if (tourAberto && e->type==SDL_KEYDOWN && tourSeta(e->key.keysym.sym)) {
    tourEvento(e); AJ_ESCALA_FIM(); return;
  }
  if (e->type==SDL_KEYDOWN && !triSetaSemantica(e->key.keysym.sym) && navigationMove(e->key.keysym.sym)) { AJ_ESCALA_FIM(); return; }
  if (tourAberto) { tourEvento(e); AJ_ESCALA_FIM(); return; }
  // Resolve the tour destination before another key can reach the old page.
  if (tourPend) tourAtualizar(0);
  if (apoioAberto) { apoioEvento(e); AJ_ESCALA_FIM(); return; }
  if (byokEditorAberto) {
    if (teclado_aberto()) teclado_evento(e);
    else byokEditorEvento(e);
    AJ_ESCALA_FIM();
    return;
  }
  eventoTela(e);
  // FIM DA EDICAO DO LIMITE (issue #197): qualquer tecla que solte a linha
  // (OK, Voltar, cima/baixo, sair da tela) confirma a rajada. Sem rajada em
  // curso e um no-op.
  if (!(emEdicao && focoOp == AJ_FIL_LIMITE) || sair) fil_confirmar_limite();
  AJ_ESCALA_FIM();
}

static void sairDaConta(void) {
  // Fileiras do Farol: saem do snapshot do perfil ANTES de a sessao mudar
  // a identidade (CONTRATO-HOME-POKE, item 5) — depois do sessao_sair a
  // regravacao do cache cairia na pasta/nome do perfil novo.
  farol_remover_fileiras(NULL);
  sessao_sair();
  traktauth_esquecer();
  simklauth_esquecer();
  simkl_esquecer();
  // A ordem e o liga/desliga das fileiras sao da home de QUEM SAIU, como a
  // ordem que vem da conta (ver catordem_esquecer). Sem isto, a proxima
  // pessoa herda a home montada pela anterior.
  fil_esquecer();
  // As listas FIXADAS tambem sao da conta que saiu: uma lista do Trakt
  // presa na Biblioteca continuaria ali, com o nome de quem foi embora, e
  // a fileira dela na home tentaria buscar itens com o token novo.
  lst_esquecer_conta();
  // A sessao sozinha nao basta: addons, Trakt, perfil e progresso ficariam
  // para a proxima pessoa. Ver o cabecalho de sync_esquecer_usuario.
  sync_esquecer_usuario();
  byokEditorFechar();
  byokEspelhar();
  sair = 1;   // volta para a home, que cai no login no proximo quadro
}

static void eventoTela(const SDL_Event *e) {
  // A MODAL DE DIGITACAO VEM ANTES DE TUDO, como em biblioteca.c e recenviar.c:
  // enquanto ela esta em pe, nenhuma tecla pertence a lista de opcoes atras.
  // Sem esta linha, o D-pad moveria o foco da lista por baixo da modal.
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  if (e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) return;
  montarTela();   // barato depois da primeira vez; ver ajustes_iniciar

  // Vinculo em andamento e uma pergunta: enquanto ele esta em pe, nada mais na
  // tela responde ao controle.
  { TraEstado ta = traktauth_estado();
    SmkEstado sa = simklauth_estado();
    int traAtivo = !traktauth_aguardando() && (ta == TRA_PEDINDO || ta == TRA_AGUARDANDO || ta == TRA_ERRO);
    int smkAtivo = (sa == SMK_PEDINDO || sa == SMK_AGUARDANDO || sa == SMK_ERRO);
    DisEstado da = discord_estado();
    int disAtivo = (da == DIS_PEDINDO || da == DIS_AGUARDANDO || da == DIS_ERRO);
    if (triBladeLayout() && (traAtivo || smkAtivo || disAtivo || srvVinculoAtivo())) {
      int erro = traAtivo ? ta == TRA_ERRO : smkAtivo ? sa == SMK_ERRO : disAtivo && da == DIS_ERRO, r = afVinculoEvento(k, erro);
      if (r < 0) { if (traAtivo) traktauth_cancelar(); else if (smkAtivo) simklauth_cancelar(); else if (disAtivo) discord_cancelar(); else { jellyfin_cancelar_entrada(); plex_cancelar_entrada(); } }
      else if (r > 0) { if (traAtivo) traktauth_comecar(); else if (smkAtivo) simklauth_comecar(); else discord_comecar(); }
      return;
    }
    if (!traAtivo && !smkAtivo && !disAtivo && srvVinculoAtivo()) {
      // Voltar cancela o login do servidor; o resto da tela espera.
      if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) {
        jellyfin_cancelar_entrada();
        plex_cancelar_entrada();
      }
      return;
    }
    if (traAtivo || smkAtivo || disAtivo) {
      if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) {
        if (traAtivo) traktauth_cancelar();
        else if (smkAtivo) simklauth_cancelar();
        else discord_cancelar();
      } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        if (disAtivo && da == DIS_ERRO) discord_comecar();
        // OK so refaz o pedido quando deu erro; com o codigo na tela ele nao
        // faz nada de proposito, para nao trocar o codigo que a pessoa acabou
        // de digitar no celular.
        if (traAtivo && ta == TRA_ERRO) traktauth_comecar();
        else if (smkAtivo && sa == SMK_ERRO) simklauth_comecar();
      }
      return;
    } }
  // A folha de aviso de memoria (mais fileiras/itens) e modal e vem antes de tudo.
  if (lkAtiva()) { lkEvento(k); return; }
  if (perguntaSair()) {
    if (uxVoltar(k) || focoOp != AJ_SAIR || pfTela) sairArmado = 0;
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) sairFoco(k == SDLK_LEFT, 0);
    else if (uxOk(k)) {
      sairArmado = 0;
      if (sairConfirmar && ajOpcaoDisponivel(AJ_SAIR)) sairDaConta();
    }
    return;
  }
  if (pfTela) { pfEvento(k); return; }
  if (afCt.passo) { afCtEvento(k); return; }
  if (riscoFolha) { riscoFolhaEvento(k); return; }
  if (hcAberta) { hcEvento(k); return; }
  if (capFolha) { capFolhaEvento(k); return; }
  if (frAberta) { frEvento(k); return; }
  if (debFolhaOp) { if (triBladeLayout()) pgDebEvento(k); else debFolhaEvento(k); return; }
  if (clAberta()) { clEvento(k); return; }
  if (eqModalAberta()) { eqModalEvento(k); return; }
  // A folha de fileiras e modal, como a do vinculo acima.
  if (filAberta) { if (triBladeLayout()) afFilEvento(k); else eventoFileiras(k); return; }
  if (triBuscaAuthEvento(k)) return;
  if (triSheetEvento(k)) return;
  if (uxEvento(k)) return;

  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    // OK NUM GRUPO abre ou fecha (sanfona: abrir um fecha o outro). O foco
    // fica no cabecalho; baixo entra nas opcoes.
    if (focoOp < 0) {
      if (TELA[focoItem].tipo == IT_GRP) abrirGrupo(focoItem);
      // "Mais opcoes": abre (ou fecha) no lugar; o foco fica na linha e o
      // Baixo entra nas avancadas.
      if (TELA[focoItem].tipo == IT_MAIS) maisAlternar();
      return;
    }
    if (OPCOES[focoOp].tipo != OP_ACAO) { uxAbrirEditor(focoOp); return; }
    // O contexto da modal de digitacao, se esta acao abrir uma: "Secao · Bloco".
    { char kc[200]; const char *b = uxBloco(focoOp);
      if (b[0]) snprintf(kc, sizeof kc, "%s · %s", i18n(uxCaminho(focoOp)), i18n(b));
      else snprintf(kc, sizeof kc, "%s", i18n(uxCaminho(focoOp)));
      teclado_contexto(kc); }
    if (focoOp == AJ_NT_ORDEM) { frAberta = 7; frFoco = frCol = 0; frMontar(); return; }
    if(focoOp==AJ_IPTV_ORDEM) {
      frAberta=8;faRetornarFolha=0;faIptvSessao=nv_perfil_sessao_ler();faFoco=faCol=0;faMontar();return;
    }
    if(focoOp==AJ_IPTV_SALVAR) { ajIptvSalvar();return; }
    if(focoOp==AJ_IPTV_CANCELAR) { ajIptvVoltar();return; }
    if(ajIptvAdicionar(focoOp)) { ajIptvNovaAbrir(focoOp);return; }
    if(focoOp==AJ_IPTV_NOME) {
      stCampo=AJ_IPTV_NOME;
      teclado_abrir_com("Nome da conta","",95,CUR_ALFA_URL,iptvForm.nova?iptvForm.nome:ajIptvNome(iptv_conta_indice()));
      teclado_permitir_vazio(iptvForm.nova);
      teclado_aceitar_utf8(1);return;
    }
    if (focoOp == AJ_FIL_ORDEM) {
      filAberta = 1; filFoco = 0; filCampo = 0; filPegou = 0; filTopo = 0;
      filAba = 0; filNaBarra = 0; filAviso[0] = 0;
      // O que passou do limite sem ter sido pedido vai para "Fora da Home"
      // antes de a lista aparecer — ver fil_normalizar.
      fil_normalizar();
      emEdicao = 0;
      return;
    }
    if (focoOp == AJ_ATUALIZAR) {
      if (atualizacao_nova()[0]) atualizacao_abrir();
      else if (atualizacao_busca() != ATUALIZACAO_BUSCA_PROCURANDO) atualizacao_procurar_agora();
      return;
    }
    // O painel de envio (registro.h) dispara o envio e mostra o codigo ou o
    // motivo da falha; antes so o texto da linha mudava.
    if (focoOp == AJ_LIMPAR_CACHE) {
#ifdef NV_ANDROID
      p2pmotor_parar();
      android_limpar_cache();
#endif
      return;
    }
    if (focoOp == AJ_ENVIAR_LOG) { registro_envio_abrir(); return; }
    if (focoOp == AJ_AVISO_LEGAL) { registro_legal_abrir(); return; }
    if (focoOp == AJ_VER_REGISTRO) { registro_abrir(); return; }
#ifdef NV_ANDROID
    if (focoOp == AJ_BAIXAR_REGISTRO) {
      android_baixar_registro(registro_arquivo(), i18n("Registro salvo."),
                             i18n("Não foi possível salvar o registro. Tente outro local."));
      return;
    }
#endif
    if (focoOp == AJ_GUIA) { guiaAbrir(0); return; }
    if (focoOp == AJ_FAROL) { resolver_abrir_diagnostico(); return; }
    if (focoOp == AJ_FAROL_APRENDEU) {
      if (farolgostoui_abrir_aprendeu) farolgostoui_abrir_aprendeu();
      return;
    }
    if (focoOp == AJ_FAROL_ZERAR) {
      if (!inativa(focoOp) && !perfil_ajustes_travados(perfis_ativo()) &&
          farolgostoui_abrir_zerar)
        farolgostoui_abrir_zerar();
      return;
    }
    if (focoOp == AJ_DICASCONTROLE) { pediuDicasControle = 1; return; }
    if (focoOp == AJ_SESSAO_SALA) { pediuSessaoSala = 1; return; }
    if (focoOp == AJ_CEL_CONECTAR) { clConectar(); return; }
    if (focoOp == AJ_ARMAZENAMENTO) { lugares_medir(1); return; }
    if (focoOp == AJ_COPIA_TRAZER) { lgTrazer(); return; }
    if (focoOp == AJ_TAILNET) { tnOk(); return; }
    if (focoOp == AJ_EQUIPAMENTOS) { eqGarantir(1); return; }
    if (focoOp == AJ_NOVIDADES20) { pediuNovidades20 = 1; return; }
    if (focoOp == AJ_APOIAR) { apoioAbrir(); return; }
    if (focoOp == AJ_ADDONS) { pediuAddons = 1; return; }
    if (focoOp == AJ_PLUGINS) { pediuPlugins = 1; return; }
    if (focoOp == AJ_FILTROS_FONTES) { ffAbrir(); return; }
    if (focoOp == AJ_FALHA_PROVEDOR_ORDEM || focoOp == AJ_FALHA_ADDON_ORDEM) { faAbrir(focoOp == AJ_FALHA_PROVEDOR_ORDEM); return; }
    if (focoOp == AJ_FONTE_ORDEM) { frAbrir(3); return; }
    if (focoOp == AJ_FONTE_ADDONS_PERM || focoOp == AJ_FONTE_PLUGINS_PERM) {
      frAbrir(focoOp == AJ_FONTE_PLUGINS_PERM); return;
    }
    if (focoOp == AJ_FONTE_REGEX_PADRAO) { frRegexAbrir(); return; }
    if (focoOp == AJ_DIAGNOSTICO) { if (triBladeLayout()) pgDiagAbrir(); else pediuDiagnostico = 1; return; }
    if (focoOp == AJ_LEG1_RESTAURAR || focoOp == AJ_LEG2_RESTAURAR) {
      int ok;
      if (focoOp == AJ_LEG1_RESTAURAR) {
        ok = player_leg_estilo_restaurar();
        if (ok) { ajLegendaEspelhar(); sync_proteger_ajustes_locais(); }
      } else {
        int salvo[AJ_N]; memcpy(salvo, valor, sizeof salvo);
        for (int op = 0; op < AJ_N; op++) if (ajLegendaSecundaria(op)) valor[op] = valorPadrao[op];
        ok = legfontes_escolher_transacao(1, -1, ajFonteConfirmar, NULL);
        if (!ok) memcpy(valor, salvo, sizeof salvo);
        else sync_proteger_ajustes_locais();
      }
      uxNotificar(ok ? "Ajuste salvo nesta TV." : "Não foi possível salvar. O valor anterior foi mantido.");
      return;
    }
    if (focoOp == AJ_HERO_CATALOGOS) { if (!inativa(focoOp)) hcAbrir(); return; }
    if (focoOp == AJ_VELOCIDADE) { pediuVelocidade = 1; return; }
    if (focoOp == AJ_CALIBRAR) { pediuCalibrar = 1; return; }
    if (focoOp == AJ_LIVETV_DIAG) { pediuLivetvDiag = 1; return; }
    if (focoOp == AJ_STALKER_PORTAL || focoOp == AJ_STALKER_MAC) {
      int mac = focoOp == AJ_STALKER_MAC;
      stCampo = focoOp;
      // O valor atual volta para o campo: trocar a porta de um portal nao pode
      // obrigar a redigitar o endereco inteiro no D-pad. O MAC e a excecao —
      // ele nunca e devolvido em claro, nem para o proprio dono, porque a
      // modal fica na tela e a tela vira foto.
      teclado_abrir_com(mac ? "MAC do portal" : "Portal Stalker (MAC)",
                        mac ? "Formato 00:1a:79:xx:xx:xx"
                            : "Endereço e porta, sem http://",
                        mac ? 17 : 64,
                        mac ? ST_ALFA_MAC : ST_ALFA_PORTAL,
                        iptvForm.nova ? (!mac?iptvForm.servidor:NULL) : (!mac && stalker_configurado()) ? stalker_portal_curto() : NULL);
      return;
    }
    // Na TV deitada a remocao confirma no editor do inspetor ("Remover a conta X?").
    if(focoOp==AJ_IPTV_REMOVER && triBladeLayout()) { if(ajIptvAlvoAtual())uxAbrirEditor(AJ_IPTV_EXCLUIR);return; }
    // O primeiro OK so arma (ver pedeConfirmacao); o segundo age.
    if (pedeConfirmacao(focoOp) && sairArmado != focoOp) { sairArmado = focoOp; sairConfirmar = 0; return; }
    sairArmado = 0;
    if (focoOp == AJ_KIT_HOME_REMOVER) {
      if (homekit_remover()) uxNotificar("Kit de Home removido.");
      else uxNotificar("Não foi possível agora. Tente novamente.");
      return;
    }
    if(focoOp==AJ_IPTV_REMOVER) {
      IptvConta c;
      if(iptv_conta_remover(&c)) {
        if(c.tipo==IPTV_XTREAM)xtream_fonte_esquecer(c.id);
        else if(c.tipo==IPTV_M3U)m3u_fonte_esquecer(c.id);
        else stalker_fonte_esquecer(c.id);
        ajIptvEspelhar();guia_recarregar(1);focarOpcao(AJ_IPTV_ADD_XTREAM);
      } else uxNotificar("Não foi possível agora. Tente novamente.");
      return;
    }
    if (focoOp == AJ_GUIA_RECARREGAR) {
      m3u_recarregar(); guia_recarregar(0); uxNotificar("Atualizando a lista de canais…"); return;
    }
    if (focoOp == AJ_M3U_URL || focoOp == AJ_M3U_EPG) {
      stCampo = focoOp;
      teclado_abrir_com(focoOp == AJ_M3U_URL ? "URL da lista M3U" : "URL da programação XMLTV",
        focoOp == AJ_M3U_URL ? "Endereço HTTP ou HTTPS" : "Vazio usa a programação indicada pela lista M3U.",
        1099, CUR_ALFA_URL, iptvForm.nova ? (focoOp==AJ_M3U_URL?iptvForm.url:iptvForm.epg) : focoOp == AJ_M3U_URL ? m3u_lista() : m3u_epg());
      teclado_permitir_vazio(1); return;
    }
    if (focoOp == AJ_M3U_LIMPAR) { m3u_esquecer(); guia_recarregar(1); return; }
    if (focoOp == AJ_STALKER_LIMPAR) { stalker_esquecer(); guia_fonte_esquecer("st"); return; }
    if (focoOp == AJ_XTREAM_SERVIDOR || focoOp == AJ_XTREAM_USUARIO || focoOp == AJ_XTREAM_SENHA) {
      int srv = focoOp == AJ_XTREAM_SERVIDOR, sen = focoOp == AJ_XTREAM_SENHA;
      stCampo = focoOp;
      // Servidor e usuario voltam para o campo (corrigir uma letra nao pode
      // obrigar a redigitar tudo no D-pad); a senha nao — a modal fica na
      // tela e a tela vira foto.
      teclado_abrir_com(afXtTitulo(focoOp), afXtDica(focoOp),
                        srv ? 64 : 48,
                        srv ? ST_ALFA_PORTAL : XT_ALFA_CONTA,
                        iptvForm.nova ? (srv?iptvForm.servidor:!sen?iptvForm.usuario:NULL) : srv ? (strcmp(xtream_servidor_curto(), "-") ? xtream_servidor_curto() : NULL)
                            : (!sen && strcmp(xtream_usuario(), "-")) ? xtream_usuario() : NULL);
      if(sen) { teclado_tipo(TECLADO_TIPO_SENHA);teclado_mascarar(1); }
      return;
    }
    // A grade curta guardada era da conta que saiu (#158).
    if (focoOp == AJ_XTREAM_LIMPAR) { xtream_esquecer(); xtepg_limpar(); guia_fonte_esquecer("xt"); return; }
    if (focoOp == AJ_SEEKR_CHAVE) {
      // Como o fanart: a chave NUNCA volta para o campo; vazio apaga.
      stCampo = focoOp;
      teclado_abrir_com("Chave do Seekr", "Chave pessoal: seekr.tv. Vazio apaga.",
                        90, SEEKR_ALFA, NULL);
      teclado_ocultar_contador(1);
      teclado_permitir_vazio(1);
      return;
    }
    if (focoOp == AJ_SEEKR_TESTAR) { skTesteIniciar(); return; }
    if (focoOp == AJ_OPENSEEK_SERVIDOR) {
      // O endereco volta para o campo (corrigir um digito nao obriga a redigitar).
      stCampo = focoOp;
      teclado_abrir_com("Endereço do servidor OpenSeek", "IP e porta na sua rede: 192.168.1.5:8787. Vazio apaga.",
                        64, ST_ALFA_PORTAL, openseek_endereco()[0] ? openseek_endereco() + 8 : NULL);
      return;
    }
    if (focoOp == AJ_PECA_PAREAR) { pecatv_parear(); return; }
    if (focoOp == AJ_OPENSEEK_PAREAR) {
      if (!openseek_endereco()[0]) { uxNotificar(previaPedirCredencial()); return; }
      if (openseek_status(NULL, 0) == OSU_PAREANDO) return;
      // O codigo NUNCA volta para o campo nem vai para log.
      stCampo = focoOp;
      teclado_abrir_com("Código de pareamento ou convite", "8 letras (XXXX-XXXX) ou o convite de 16 letras que o dono enviou.",
                        200, ST_ALFA_PORTAL, NULL);
      teclado_ocultar_contador(1);
      return;
    }
    if (focoOp == AJ_OPENSEEK_ESTADO) { openseek_verificar(); return; }
    if (focoOp >= AJ_OPENSEEK_AJ_M30 && focoOp <= AJ_OPENSEEK_REJEITAR) {
      static const long PASSO[] = { -30000L, -5000L, -1000L, 1000L, 5000L, 30000L };
      int ok;
      if (focoOp == AJ_OPENSEEK_DESFAZER) ok = openseek_compart_zerar();
      else if (focoOp == AJ_OPENSEEK_REJEITAR) ok = openseek_compart_rejeitar();
      else ok = openseek_compart_ajustar(-PASSO[focoOp - AJ_OPENSEEK_AJ_M30]);   // "mais cedo" (-) = deslocamento negativo
      if (!ok) uxNotificar("Não há fonte compartilhada para ajustar agora");
      return;
    }
    if (focoOp == AJ_SELOS_PACOTE_ADD) {
      if (spFioVivo) return;
      stCampo = focoOp;
      teclado_abrir_com("Endereço do pacote de selos", "O link do JSON do pacote (https://…). Vazio cancela.",
                        200, SP_ALFA_URL, NULL);
      return;
    }
    if (focoOp == AJ_URL_M3U_ADD || focoOp == AJ_URL_XMLTV_ADD) {
      stCampo = focoOp;
      teclado_abrir_com(focoOp == AJ_URL_M3U_ADD ? "Endereço da lista M3U" : "Endereço do guia XMLTV",
                        "O link completo, com http:// ou https://.",
                        400, URL_ALFA, NULL);
      return;
    }
    if (focoOp == AJ_URL_REM) { urlRemover(); return; }
    if (focoOp == AJ_SELOS_PACOTE_REM) {
      int a = selospacote_ativo();
      if (a >= 0 && selospacote_da_tv(a)) { selospacote_remover(a); spResultado = -1; spEspelhar(); }
      return;
    }
    if (focoOp == AJ_PERDI_CHAVE) {
      // Como a chave do fanart: nunca volta para o campo; vazio apaga.
      stCampo = focoOp;
      teclado_abrir_com("Chave do Gemini", "Chave pessoal: aistudio.google.com/apikey. Vazio apaga.",
                        80, PST_ALFA_GEMINI, NULL);
      // So os pontos: teclado_segredo tiraria "Digitar pelo celular", e a chave
      // tem ~40 caracteres para digitar no controle.
      teclado_mascarar(1);
      teclado_ocultar_contador(1);
      teclado_permitir_vazio(1);
      return;
    }
    if (focoOp == AJ_SENSE_BYOK_APAGAR) {
      if (!inativa(AJ_SENSE_BYOK_APAGAR) && sensebyok_apagar_chave) {
        sensebyok_apagar_chave((SenseByokProvedor)valor[AJ_SENSE_BYOK_PROVEDOR]);
        uxNotificar(i18n(FT_SENSE_BYOK_APAGAR));
        byokEspelhar();
      }
      return;
    }
    if (focoOp == AJ_SENSE_BYOK_CHAVE) {
      if (!inativa(AJ_SENSE_BYOK_CHAVE)) byokEditorAbrir();
      return;
    }
    if (focoOp == AJ_ANIMESKIP_ID) {
      // Como a chave do fanart: o ID nao volta para o campo; vazio usa o da conta.
      stCampo = focoOp;
      teclado_abrir_com("ID do Anime-Skip", "Seu Client ID em anime-skip.com. Vazio usa o da conta Nuvio.",
                        64, PST_ALFA_CHAVE, NULL);
      teclado_ocultar_contador(1);
      teclado_permitir_vazio(1);
      return;
    }
    if (focoOp == AJ_INTRODB_CHAVE) {
      // Credencial: nunca preenche o campo com a chave atual; vazio apaga a
      // local e volta a usar a da conta. A validacao sai em fio proprio.
      stCampo = focoOp;
      teclado_abrir_com("Chave do TheIntroDB", "Chave pessoal de theintrodb.org. Vazio apaga a desta TV.",
                        127, PST_ALFA_APIKEY, NULL);
      teclado_ocultar_contador(1);
      teclado_permitir_vazio(1);
      return;
    }
    if (focoOp == AJ_ANISKIP_CONTRIB_ID) {
      introcontrib_aniskip_regenerar();
      uxNotificar(i18n("Novo ID do AniSkip gerado"));
      return;
    }
    if (focoOp == AJ_FANART_CHAVE) {
      // A chave NUNCA volta para o campo (a modal fica na tela e a tela vira
      // foto); confirmar vazio esquece a que estava.
      stCampo = focoOp;
      teclado_abrir_com("Chave do fanart.tv", "Chave pessoal: fanart.tv/get-an-api-key. Vazio apaga.",
                        40, "0123456789abcdef", NULL);
      teclado_ocultar_contador(1);
      teclado_permitir_vazio(1);
      return;
    }
    if (focoOp == AJ_P2P_URL) {
      stCampo = focoOp;
      // O endereco volta para o campo: corrigir um digito do IP nao pode obrigar
      // a redigitar tudo no D-pad. Vazio esquece.
      teclado_abrir_com("Endereço do servidor P2P", "IP e porta do servidor Stremio: 192.168.1.5:11470. Vazio apaga.",
                        64, ST_ALFA_PORTAL, p2pEndereco[0] ? p2pEndereco : NULL);
      return;
    }
    if (focoOp == AJ_KIT_HOME) {
      if (homekit_baixando()) return;
      stCampo = focoOp;
      homekit_limpar_erro();
      teclado_abrir_com("Kit de Home", "O link do JSON do kit (https://…). Vazio remove o kit.",
                        NV_HK_URL_MAX - 1, SP_ALFA_URL, homekit_url()[0] ? homekit_url() : NULL);
      if (homekit_tem()) teclado_permitir_vazio(1);
      return;
    }
    if (focoOp == AJ_CURADORIA_URL) {
      stCampo = focoOp;
      teclado_abrir_com("Endereço da curadoria", "Endereço de um JSON com uma recomendação de filme. Vazio apaga.",
                        299, CUR_ALFA_URL, curadoria_url()[0] ? curadoria_url() : NULL);
      return;
    }
    if (focoOp == AJ_NUVIO_BACKEND_URL) {
      stCampo = focoOp;
      { char rec[400]; nvbackend_url_personalizada(rec, sizeof rec);
        teclado_abrir_com("URL do servidor Nuvio", "https://seu-servidor — vazio usa o padrão da build.",
                          299, CUR_ALFA_URL, rec[0] ? rec : NULL);
        teclado_permitir_vazio(1);
        teclado_so_na_tv(); }   // nem digitado pelo celular
      return;
    }
    if (focoOp == AJ_SRV_GUIADO) { srvsetup_abrir(-1); return; }
    if (focoOp == AJ_JF_SAIR) { ajServidoresSair(1); return; }
    if (focoOp == AJ_EM_SAIR) { ajServidoresSair(2); return; }
    if (focoOp == AJ_PX_SAIR) { ajServidoresSair(0); return; }
    if (focoOp == AJ_PX_SERVIDOR) { ajPlexServidorSelecionar(); return; }
    if (focoOp == AJ_JF_SERVIDOR) { srvsetup_abrir_servidor(1); return; }
    if (focoOp == AJ_JF_ENTRAR) { ajServidorAbrir(1); return; }
    if (focoOp == AJ_EM_SERVIDOR) { srvsetup_abrir_servidor(2); return; }
    if (focoOp == AJ_EM_ENTRAR) { ajServidorAbrir(2); return; }
    if (focoOp == AJ_PX_ENTRAR) { ajServidorAbrir(0); return; }
    if (focoOp == AJ_PERFIL_EDITAR) { pessoas_abrir_perfil(); return; }
    if (focoOp == AJ_AMIGOS_PERFIS) { recenviar_abrir_perfis(); return; }
    if (focoOp == AJ_P2P_TESTAR) { p2pTesteIniciar(); return; }
    if (focoOp >= AJ_POSTER_INST && focoOp <= AJ_POSTER_TESTAR) { pstAtivar(focoOp); return; }
    if (focoOp >= AJ_DVR_SMB_HOST && focoOp <= AJ_DVR_SMB_TESTAR) { dvrSmbAtivar(focoOp); return; }
    if (debIdx(focoOp) >= 0) {
      if (triBladeLayout()) pgDebAbrir(focoOp); else debFolhaAbrir(focoOp);
      return;
    }
    if (debTesteServico(focoOp) >= 0) { adTesteIniciar(debTesteServico(focoOp)); return; }
    if (triBladeLayout() && (focoOp == AJ_TRAKT || focoOp == AJ_SIMKL) && pgVincConectado(focoOp)) { pgVinc = focoOp; pgVincFoco = 0; return; }
    if (focoOp == AJ_TRAKT) {
      if (traktauth_estado() == TRA_LIGADO || (traktauth_estado() == TRA_PARADO && trakt_ativo())) { traktauth_desconectar(); desc_repetir(); }
      else traktauth_comecar();
      return;
    }
    if (focoOp == AJ_SIMKL) {
      if (simklauth_token()[0]) { simklauth_desconectar(); simkl_esquecer(); desc_repetir(); }
      else simklauth_comecar();
      return;
    }
    if (focoOp == AJ_DISCORD) {
      if (discord_estado() == DIS_LIGADO) discord_esquecer(); else discord_comecar();
      return;
    }
    if (focoOp == AJ_SAIR) sairDaConta();
  }
  else if (k == SDLK_PAGEUP || k == SDLK_PAGEDOWN) {
    int s = secAtual + (k == SDLK_PAGEDOWN ? 1 : -1);
    if (s >= 0 && s < nSecoes) focarSecao(s);
  }

}

void ajustes_fontes_atualizar(void) {
  const char *fonteStatus = legfontes_atualizar();
  ajFonteInterfaceAplicar();
  if (fonteStatus) uxNotificar(fonteStatus);
}
void ajustes_atualizar(float dt, Uint32 agora) {
  okPasso();
  eqAtualizar(dt);
#ifndef NV_ANDROID
  // A trava infantil fecha a importacao de fonte como a troca de perfil.
  if (ajFonteUrlOp && (!nv_perfil_sessao_atual(ajFonteUrlSessao) || pfBloqueado())) {
    ajFonteUrlOp = 0;
    if (teclado_aberto()) { SDL_Event e = {.type=SDL_KEYDOWN}; e.key.keysym.sym=SDLK_ESCAPE; teclado_evento(&e); }
    teclado_esquecer();
  }
#endif
  if(iptvForm.tipo && !nv_perfil_sessao_atual(iptvForm.sessao)) { ajIptvLimparForm();uxCancelar();stCampo=0;teclado_esquecer(); }
  if (abrirNoByok) { abrirNoByok = 0; byokExecutarAtalho(); }
  if (byokEditorAberto) {
    if (!nv_perfil_sessao_atual(byokEditorSessao) ||
        perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo()) ||
        (sensebyok_provedor && sensebyok_provedor() != byokEditorProv)) {
      byokEditorFechar();
      byokEspelhar();
    } else {
      int leu = 0;
      if (sensebyok_ipc_consumir) {
        int rc = sensebyok_ipc_consumir(byokEditorProv, &leu);
        if (leu) {
          if (rc > 0) {
            uxNotificar(i18n(FT_SENSE_BYOK_CONFIGURADA));
            byokEditorFechar();
            byokEspelhar();
          } else {
            snprintf(byokEditorMsg, sizeof byokEditorMsg, "%s", i18n(FT_SENSE_BYOK_INVALIDA));
            if (sensebyok_ipc_abrir) sensebyok_ipc_abrir();
          }
        }
      }
      if (byokEditorAberto && byokEditorQrAtivo && celular_estado) {
        int st = celular_estado();
        if (st == CEL_RECEBIDO) {
          char tmp[CEL_CORPO_MAX + 1];
          int ok = 0;
          memset(tmp, 0, sizeof tmp);
          if (celular_pegar && celular_pegar(tmp, sizeof tmp) &&
              sensebyok_definir_chave && sensebyok_definir_chave(byokEditorProv, tmp))
            ok = 1;
          byokZerarMem(tmp, sizeof tmp);
          if (celular_fechar) celular_fechar();
          byokEditorQrAtivo = 0;
          byokQrLimpar();
          if (ok) {
            uxNotificar(i18n(FT_SENSE_BYOK_CONFIGURADA));
            byokEditorFechar();
            byokEspelhar();
          } else {
            snprintf(byokEditorMsg, sizeof byokEditorMsg, "%s", i18n(FT_SENSE_BYOK_INVALIDA));
          }
        } else if (st == CEL_EXPIROU || st == CEL_FALHOU) {
          if (celular_fechar) celular_fechar();
          byokEditorQrAtivo = 0;
          byokQrLimpar();
          snprintf(byokEditorMsg, sizeof byokEditorMsg, "%s", i18n(FT_SENSE_BYOK_EXPIRADO));
        }
      }
    }
  }
  if (debFolhaOp && !nv_perfil_sessao_atual(debFolhaSessao)) debFolhaFechar();
  ajLegendaEspelhar(); ajIptvEspelhar();
  AJ_ESCALA_INI();
  // 2.1: ilhas, editor e rotas animam por conta propria; na TV, tambem o tour e as folhas (zerar aqui apagava a tela inteira num quadro).
  int route=triBladeLayout()?0:tourAberto+frAberta*8+(ffCategoria+2)*128;
  if(screenRoute!=route){screenRoute=route;screenReveal=0;}
  screenReveal=ajustes_animacoes_reduzidas()?!sair:anim_mola(screenReveal,!sair,dt,NV_MOLA_TELA);
  if(!sair&&screenReveal>.999f)screenReveal=1;   // a mola so se aproxima: sem chegar a 1 nada opaco pode ser copiado
  guiaAtualizar(dt);
  tourAtualizar(dt);
  ffAtualizar(dt);
  // P-19 (sGVST): na TV o PIN criado e dito pela pilula do relogio, sem o ponto final.
  if (uxAviso[0] && layout_tv_ativo() && !telefoneui_ativo() && !strcmp(uxAviso, "PIN do perfil criado.")) {
    char dito[160];
    snprintf(dito, sizeof dito, "%s", i18n(uxAviso));
    size_t n = strlen(dito);
    if (n && dito[n - 1] == '.') dito[n - 1] = 0;
    ilha_avisar_ex(&(IlhaAvisoEx){ .chave = "ajustes-pin", .tipo = ILHA_OK, .icone = "aj_check",
                                   .texto = dito, .ms = 4500u, .comHora = 1 });
    uxAviso[0] = 0;
  }
  { // A folha nasce da Ilha e ocupa o canto dela: com a folha na tela o aviso fica no rodape,
    // que para antes dela (triAvisoFim). O que o rodape ja disse a Ilha nao repete.
    static Uint32 noRodape;
    int folha = r2Ativo() && ajFolhaVisivel();
    if (folha && ilha_tem("ajustes-salvo")) { ilha_retirar("ajustes-salvo"); if (!uxAviso[0]) uxNotificar("Ajuste salvo nesta TV."); }
    if (uxAviso[0] && r2Ativo() && !strcmp(uxAviso, "Ajuste salvo nesta TV.")) {   // a Ilha abre, diz e fecha; mudar de novo so renova o tempo
      if (folha) noRodape = uxAvisoAte;
      else if (uxAvisoAte != noRodape) {
        ilha_avisar_ex(&(IlhaAvisoEx){ .chave = "ajustes-salvo", .tipo = ILHA_OK, .icone = "aj_check", .texto = i18n("Ajuste salvo"), .ms = 1800u, .comHora = 1 });
        uxAviso[0] = 0;
      }
    } }
  if (uxAviso[0] && SDL_TICKS_PASSED(agora, uxAvisoAte)) uxAviso[0] = 0;
  montarTela();
  valor[AJ_CW_RETOMAR_AUTO] = ajustes_cw_retomar_auto() ? 0 : 1;
  valor[AJ_PERFIL_PESQ] = recomenda_pesquisavel() ? 0 : 1;   // V_LIGA: 0 = Ligado
  valor[AJ_PERFIL_INFANTIL] = perfil_infantil_ativo() ? 0 : 1;
  kidRecolher();
  valor[AJ_FONTE_REGEX_MODELO] = fonteregra_modelo_atual();   // espelho do padrao (#202)
  valor[AJ_DIARIO_NUVEM] = diarionuvem_ligado() ? 0 : 1;
  valor[AJ_PERFIL_INFANTIL] = perfil_infantil_ativo() ? 0 : 1;
  pfVigiar();
  p2pTesteRecolher();
  { int desc = nvbackend_descobrir_estado();
    if (desc == 2) { uxNotificar("Servidor Nuvio descoberto e salvo."); nvbackend_descobrir_limpar(); }
    else if (desc == -1) { uxNotificar("Descoberta falhou; mantido o endereço digitado."); nvbackend_descobrir_limpar(); } }
  pstTesteRecolher();
  adTesteRecolher();
  { char ck[200];
    if (debFolhaOp && celb_embutido(CELB_ADDON) && celb_pegar(CELB_ADDON, ck, sizeof ck)) {
      debDefinir(debFolhaOp, ck);
      memset(ck, 0, sizeof ck);
      celb_fechar_dono(CELB_ADDON);
    } }
  skTesteRecolher();
  spRecolher();
  urlEspelhar();
  if (triSegDesde) {
    if (focoOp != triSegOp || perfis_ativo() != triSegPerfil || triRota() != triSegRota ||
        ajModalAberto() || triSheetModo || triBuscaAuthOp >= 0) {
      triSegCancelar();
    } else if (segurar_venceu(agora, triSegDesde, "ajustes")) {
      int opHold = triSegOp;
      triSegDisparou = 1; triSegConsumirUp = 1; triSegDesde = 0;
      if (debIdx(opHold) >= 0 && debServicoDeOp(opHold) >= 0) adTesteIniciar(debServicoDeOp(opHold));
      else if (opHold == AJ_JF_ENTRAR || opHold == AJ_EM_ENTRAR || opHold == AJ_PX_ENTRAR) {
        triSheetModo = 3; triSheetOp = opHold; triSheetFoco = 0;
      }
    }
  }
  if (triSrvTesteOp >= 0) {
    if (perfis_ativo() != triSrvTestePerfil) { triSrvTesteOp = -1; triSrvTesteRes = 0; }
    else if (triSrvTesteRes == 1) {
      int con = triSrvTesteOp == AJ_JF_ENTRAR ? jellyfin_conectado()
              : triSrvTesteOp == AJ_EM_ENTRAR ? emby_conectado() : plex_conectado();
      int probeOk = 0;
      int fim = triSrvTesteOp == AJ_JF_ENTRAR ? jellyfin_teste_bibliotecas_estado(triSrvTesteVersao, &probeOk)
              : triSrvTesteOp == AJ_EM_ENTRAR ? emby_teste_bibliotecas_estado(triSrvTesteVersao, &probeOk)
              : plex_teste_bibliotecas_estado(triSrvTesteVersao, &probeOk);
      int err = triSrvTesteOp == AJ_JF_ENTRAR ? jellyfin_estado(NULL, 0) == JF_EST_ERRO
              : triSrvTesteOp == AJ_EM_ENTRAR ? emby_estado(NULL, 0) == JF_EST_ERRO
              : plex_estado(NULL, 0) == PX_EST_ERRO;
      // Only a finished refresh says "OK": a slow or silent server times out as
      // a failure, never as a success.
      if (!con || err) triSrvTesteRes = 3;
      else if (fim) triSrvTesteRes = probeOk ? 2 : 3;
      else if (SDL_TICKS_PASSED(agora, triSrvTesteDesde + 15000)) triSrvTesteRes = 3;
    }
  }
  if (!uxEditor && !triUtil && !triSheetModo && triBuscaAuthOp < 0 && triIlha == TRI_LISTA &&
      focoItem >= 0 && focoItem < AJ_N_TELA && TELA[focoItem].tipo == IT_OPC &&
      !triTopico(focoItem) && !visivel(focoItem)) {
    int p = uxRequisito(TELA[focoItem].op), k;
    for (k = 0; k < 3 && p >= 0 && uxDepOculta(p); k++) p = uxRequisito(p);
    if (p >= 0 && !uxDepOculta(p)) focarOpcao(p);
    else focar(primeiroDaSecao(secAtual));
  }
  // O pareamento OpenSeek termina num fio: so liga as miniaturas quando o token
  // foi gravado, no mesmo perfil que pediu.
  if (ajSeekrAtivarDepois && !ajSeekrEsperaValida()) { ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1; }
  if (ajSeekrAtivarDepois && ajSeekrAtivarPerfil >= 0) {
    int st = openseek_status(NULL, 0);
    // Outro perfil, outro provedor ou a trava infantil: a espera morre aqui.
    if (perfis_ativo() != ajSeekrAtivarPerfil || !previaOpenSeek() || pfBloqueado()) {
      ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1;
    }
    else if (st != OSU_PAREANDO && openseek_pareado()) {
      ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1;
      if (previaOpenSeek() && !pfBloqueado() && previaCredencial() && definirValorDireto(AJ_SEEKR_LIGADO, 0))
        uxNotificar("Ajuste salvo nesta TV.");
    } else if (st != OSU_PAREANDO && st != OSU_NAO_CONFIGURADO && st != OSU_VERIFICANDO && !teclado_aberto()) {
      ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1;
    }
  }
  // "Procurar atualização" achou versao nova: abre o cartao por cima dos
  // Ajustes, como o OK em "Atualizar o aplicativo" ja fazia.
  if (atualizacao_busca_achou() && !atualizacao_aberta()) atualizacao_abrir();
  if (teclado_aberto() && !pessoas_aberto()) teclado_atualizar(dt, agora);
  // O resultado e CONSUMIDO NA LEITURA (ver teclado.h): ler duas vezes daria
  // TECLADO_NADA na segunda, e por isso a gravacao acontece aqui, uma vez.
  // COM A MODAL DE PESSOAS ABERTA O TECLADO E DELA: ler aqui consumiria o
  // resultado antes de ela ver (e o apelido digitado se perderia em silencio).
  if (!pessoas_aberto()) hcTecladoLer();
  { int r = pessoas_aberto() ? TECLADO_NADA : teclado_resultado();
#ifndef NV_ANDROID
    if (ajFonteUrlOp && r != TECLADO_NADA) {
      int op = ajFonteUrlOp; ajFonteUrlOp = 0;
      if (r == TECLADO_PRONTO && !pfBloqueado() && nv_perfil_sessao_atual(ajFonteUrlSessao) && teclado_texto()[0]) {
        int ok = legfontes_pedir_url(ajFonteSlot(op), teclado_texto());
        uxNotificar(ok ? "Baixando" : "Não foi possível importar a fonte. Use um arquivo TTF ou OTF de até 32 MB.");
      }
      teclado_esquecer(); r = TECLADO_NADA;
    }
#endif
    if(ajPenPinAsk && r!=TECLADO_NADA) {
      if(r==TECLADO_PRONTO) { if(ajPenPinDigitado(teclado_texto()))r=TECLADO_NADA;else teclado_esquecer(); }
      else { ajPenPinAsk=ajPenPinRepeat=0;teclado_esquecer(); }
      r=TECLADO_NADA;
    }
    if(ajPenPinAsk && r==TECLADO_CANCELOU)ajPenPinAsk=ajPenPinRepeat=0;
    if (afBuscaTeclado(r)) r = TECLADO_NADA;
    if(ajPenSaveKeyboard && r!=TECLADO_NADA) {
      if(r==TECLADO_PRONTO && !pfBloqueado() && ajPenSaveProfile==perfis_ativo())uxNotificar(ajPenSavedSave(teclado_texto())?"Preset salvo.":"Não foi possível salvar. O valor anterior foi mantido.");
      ajPenSaveKeyboard=0;teclado_esquecer();r=TECLADO_NADA;
    }
    // Trava infantil: so o PIN (PF_CAMPO) passa. Qualquer outro campo e descartado
    // sem gravar nada; e a credencial de miniaturas so vale para o provedor dela.
    if (r == TECLADO_PRONTO && stCampo && stCampo != PF_CAMPO &&
        (pfBloqueado() || !ajCredencialDoProvedor(stCampo))) {
      if (stCampo == AJ_JF_ENTRAR || stCampo == AJ_EM_ENTRAR) memset(jfUsuario, 0, sizeof jfUsuario);
      if (pfBloqueado()) ajIptvLimparForm();
      ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1;
      teclado_esquecer(); stCampo = 0; r = TECLADO_NADA;
    }
    if (r == TECLADO_PRONTO && stCampo) {
      size_t cap;char *rascunho=ajIptvRascunho(stCampo,&cap);
      if(rascunho) {
        if(nv_perfil_sessao_atual(iptvForm.sessao))snprintf(rascunho,cap,"%s",teclado_texto());
        iptvForm.entradaInicial=0;
        teclado_esquecer();afCtDigitado();
      }
      else if(stCampo==AJ_IPTV_NOME) {
        int ok=iptv_conta_renomear(teclado_texto());ajIptvEspelhar();if(ok)guia_reordenar();
        uxNotificar(ok?"Ajuste salvo nesta TV.":"Não foi possível agora. Tente novamente.");
      }
      else if (stCampo == AJ_STALKER_MAC) stalker_definir_mac(teclado_texto());
      else if (stCampo == AJ_M3U_URL || stCampo == AJ_M3U_EPG) {
        int ok = stCampo == AJ_M3U_URL ? m3u_definir_lista(teclado_texto()) : m3u_definir_epg(teclado_texto());
        if (ok) { guia_recarregar(1); if (teclado_texto()[0]) registro_aviso_legal_conta(NULL); }
        uxNotificar(ok ? "Ajuste salvo nesta TV." : "endereço inválido");
      }
      else if (stCampo == AJ_XTREAM_SERVIDOR) { xtream_definir_servidor(teclado_texto()); if (teclado_texto()[0]) registro_aviso_legal_conta(NULL); }
      else if (stCampo == AJ_XTREAM_USUARIO)  xtream_definir_usuario(teclado_texto());
      else if (stCampo == AJ_XTREAM_SENHA)    xtream_definir_senha(teclado_texto());
      else if (stCampo == AJ_PERFIL_INFANTIL) { kidDigitado(teclado_texto()); teclado_esquecer(); }
      else if (stCampo == PF_CAMPO) { if (pfDigitado(teclado_texto())) r = TECLADO_NADA; }
      else if (stCampo == AJ_FANART_CHAVE)    fanartDefinir(teclado_texto());
      else if (stCampo == AJ_ANIMESKIP_ID)    animeskipDefinir(teclado_texto());
      else if (stCampo == AJ_INTRODB_CHAVE) {
        introcontrib_definir_introdb_local(teclado_texto());
        teclado_esquecer();
        introcontrib_introdb_testar();
        // A conta Nuvio ja sincroniza este provedor no app oficial; quando a
        // pessoa esta logada, a mesma chave passa a existir nos outros
        // aparelhos do perfil. O push sai no fio de credenciais, nunca aqui.
        // Campo vazio apaga SO a chave local: nao pode derrubar a credencial
        // que os outros aparelhos usam.
        char credJson[180];
        char chaveTmp[128] = "";
        if (introcontrib_introdb_chave(chaveTmp, sizeof chaveTmp)) {
          int resAntigo;
          credfio_resultado("introdb", &resAntigo);   // libera o slot da chave anterior
          snprintf(credJson, sizeof credJson, "{\"api_key\":\"%s\"}", chaveTmp);
          credfio_iniciar("introdb", credJson);
        }
        memset(chaveTmp, 0, sizeof chaveTmp);
        memset(credJson, 0, sizeof credJson);
      }
      else if (stCampo == AJ_PERDI_CHAVE) {
        geminiDefinir(teclado_texto());
        teclado_esquecer();
      }
      else if (stCampo == AJ_SENSE_BYOK_CHAVE) {
        char chaveTmp[SENSE_BYOK_CHAVE_MAX + 4];
        snprintf(chaveTmp, sizeof chaveTmp, "%s", teclado_texto());
        teclado_esquecer();
        if (sensebyok_definir_chave && sensebyok_definir_chave(byokEditorProv, chaveTmp)) {
          uxNotificar(i18n(FT_SENSE_BYOK_CONFIGURADA));
          byokEditorFechar();
          byokEspelhar();
        } else {
          snprintf(byokEditorMsg, sizeof byokEditorMsg, "%s", i18n(FT_SENSE_BYOK_INVALIDA));
        }
        byokZerarMem(chaveTmp, sizeof chaveTmp);
        stCampo = 0;
        r = TECLADO_NADA;
      }
      else if (stCampo == AJ_SEEKR_CHAVE) {
        seekrDefinir(teclado_texto());
        atomic_store_explicit(&skTeste, 0, memory_order_release);
        if (ajSeekrAtivarDepois) {
          ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1;
          if (!previaOpenSeek() && !previaLocal() && !pfBloqueado() && previaCredencial() &&
              definirValorDireto(AJ_SEEKR_LIGADO, 0))
            uxNotificar("Ajuste salvo nesta TV.");
        }
      }
      else if (stCampo == AJ_SELOS_PACOTE_ADD) spAdicionar(teclado_texto());
      else if (stCampo == AJ_URL_M3U_ADD || stCampo == AJ_URL_XMLTV_ADD)
        urlAdicionar(stCampo == AJ_URL_M3U_ADD ? LTV_URL_M3U : LTV_URL_XMLTV, teclado_texto());
      else if (stCampo == AJ_P2P_URL)         ajustes_definir_p2p_url(teclado_texto());
      else if (stCampo == AJ_OPENSEEK_SERVIDOR) {
        if (!openseek_definir_endereco(teclado_texto())) { ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1; uxNotificar("endereço inválido"); }
        else if (ajSeekrAtivarDepois && (pfBloqueado() || !previaOpenSeek())) { ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1; }
        else if (ajSeekrAtivarDepois && openseek_endereco()[0] && !openseek_pareado()) {
          stCampo = AJ_OPENSEEK_PAREAR;
          teclado_esquecer();
          teclado_abrir_com("Código de pareamento ou convite", "8 letras (XXXX-XXXX) ou o convite de 16 letras que o dono enviou.",
                            200, ST_ALFA_PORTAL, NULL);
          teclado_ocultar_contador(1);
          r = TECLADO_NADA;
        }
      } else if (stCampo == AJ_OPENSEEK_PAREAR) {
        if (!openseek_parear(teclado_texto())) { ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1; uxNotificar("código ou convite inválido"); }
        else if (ajSeekrAtivarDepois && (pfBloqueado() || !previaOpenSeek())) { ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1; }
        else if (ajSeekrAtivarDepois) ajSeekrAtivarPerfil = perfis_ativo();
      }
      else if (stCampo == AJ_KIT_HOME) {
        int tinha = homekit_tem();
        homekit_importar(teclado_texto());
        if (tinha && !homekit_tem()) uxNotificar("Kit de Home removido.");
      }
      else if (stCampo == AJ_CURADORIA_URL) {
        int e = curadoria_definir_url(teclado_texto());
        uxNotificar(e ? "Ajuste salvo nesta TV." : "endereço inválido");
      }
      else if (stCampo == AJ_NUVIO_BACKEND_URL) {
        int e = nvbackend_definir_url(teclado_texto());
        // A descoberta roda num fio proprio (nvbackend_descobrir_iniciar):
        // o teclado nunca espera rede. Com campo vazio nao ha origem.
        if (e && teclado_texto()[0]) nvbackend_descobrir_iniciar(teclado_texto());
        uxNotificar(e ? "Ajuste salvo nesta TV." : "endereço inválido");
      }
      else if (stCampo == AJ_FILTRO_GRUPOS) ffGruposDefinir(teclado_texto());
      else if (stCampo == AJ_FONTE_REGEX_PADRAO) {
        int e = fonteregra_definir_regex(teclado_texto());
        protegerLocais();
        uxNotificar(e < 0 ? "Regex inválida: ignorada" : "Ajuste salvo nesta TV.");
      }
      else if (stCampo == AJ_JF_SERVIDOR)     jellyfin_definir_servidor(teclado_texto());
      else if (stCampo == AJ_EM_SERVIDOR)     emby_definir_servidor(teclado_texto());
      else if ((stCampo == AJ_JF_ENTRAR || stCampo == AJ_EM_ENTRAR) && !jfUsuario[0] && teclado_texto()[0]) {
        // Username typed: the password modal opens next, masked. The keyboard
        // buffer is wiped as soon as each value is handed over.
        snprintf(jfUsuario, sizeof jfUsuario, "%s", teclado_texto());
        teclado_esquecer();
        teclado_abrir_com(stCampo == AJ_EM_ENTRAR ? "Senha do Emby" : "Senha do Jellyfin", "", 128,
                          JF_ALFA_SENHA, NULL);
        teclado_tipo(TECLADO_TIPO_SENHA);
        teclado_mascarar(1);
        r = TECLADO_NADA;   // stay on this field: next result is the password
      } else if ((stCampo == AJ_JF_ENTRAR || stCampo == AJ_EM_ENTRAR) && jfUsuario[0]) {
        char senha[160];
        snprintf(senha, sizeof senha, "%s", teclado_texto());
        teclado_esquecer();
        if (stCampo == AJ_EM_ENTRAR) emby_entrar_senha(jfUsuario, senha);   // wipes senha
        else jellyfin_entrar_senha(jfUsuario, senha);                       // wipes senha
        memset(jfUsuario, 0, sizeof jfUsuario);
      }
      else if (stCampo >= AJ_POSTER_INST && stCampo <= AJ_POSTER_MODELO) pstDefinir(stCampo, teclado_texto());
      else if (stCampo >= AJ_DVR_SMB_HOST && stCampo <= AJ_DVR_SMB_PASS) {
        int ok = ajDvrSmbDefinirCampo(stCampo - AJ_DVR_SMB_HOST, teclado_texto());
        dvrSmbTesteMsg[0] = 0;
        uxNotificar(ok ? "Ajuste salvo nesta TV." : "Não foi possível agora. Tente novamente.");
      }
      else if (debIdx(stCampo) >= 0)          debDefinir(stCampo, teclado_texto());
      else if (stCampo != AJ_JF_ENTRAR && stCampo != AJ_EM_ENTRAR) { stalker_definir_portal(teclado_texto()); if (teclado_texto()[0]) registro_aviso_legal_conta(NULL); }
      if(!rascunho && (stCampo==AJ_STALKER_PORTAL || stCampo==AJ_STALKER_MAC ||
         stCampo==AJ_XTREAM_SERVIDOR || stCampo==AJ_XTREAM_USUARIO || stCampo==AJ_XTREAM_SENHA))
        guia_recarregar(1);
      if (r == TECLADO_PRONTO) stCampo = 0;
    } else if (r == TECLADO_CANCELOU) {
      int tipo=iptvForm.nova && iptvForm.entradaInicial ? iptvForm.tipo : 0;
      ajSeekrAtivarDepois = 0; ajSeekrAtivarPerfil = -1;
      if (stCampo == PF_CAMPO) pfPinCancelado();
      if (stCampo == AJ_JF_ENTRAR || stCampo == AJ_EM_ENTRAR) { teclado_esquecer(); memset(jfUsuario, 0, sizeof jfUsuario); }
      if (stCampo == AJ_SENSE_BYOK_CHAVE) { teclado_esquecer(); }
      if (stCampo == AJ_PERDI_CHAVE) { teclado_esquecer(); }
      stCampo = 0;
      if(tipo) { teclado_esquecer();ajIptvListaAbrir(tipo); }
    } }
  // Repouso da escolha de idioma de legenda: ver aplicarIdioma.
  if (legendaEspera > 0.0f) {
    legendaEspera -= dt;
    if (legendaEspera <= 0.0f) { legendaEspera = 0.0f; addons_legendas_reiniciar(); }
  }
  for (int i = 0; i < AJ_N_TELA; i++) {
    // Com o foco na coluna de categorias a linha DESCANSA: o preenchimento
    // de realce e o do foco, e o foco esta na categoria — duas superficies
    // claras ao mesmo tempo diriam "voce esta em dois lugares".
    float alvo = (i == focoItem && !focoIndice && !uxCabLayout && uxIndice >= 2) ? 1.0f : 0.0f;
    animItem[i] = ajustes_animacoes_reduzidas() ? alvo : anim_mola(animItem[i], alvo, dt,
                            alvo > animItem[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }
  // Rola o minimo para o item focado caber, e leva junto o que o rotula: o
  // cabecalho da categoria quando ele e o primeiro com foco dela (sem isso,
  // entrar numa categoria mostra a linha sem dizer onde se esta) e o rotulo de
  // bloco logo acima dele — um bloco que comeca fora da tela vira uma lista
  // sem titulo.
  float topo = yDoItem(focoItem);
  if (focoItem == primeiroDaSecao(secAtual)) topo = 0.0f;
  else if (focoItem > 0 && TELA[focoItem - 1].tipo == IT_ROT) topo -= alturaItem(focoItem - 1);
  float base = yDoItem(focoItem) + alturaFoco(focoItem);
  // UM GRUPO ABERTO QUER SER VISTO INTEIRO, ou quanto couber: com o foco no
  // cabecalho, a rolagem estica a base ate a ultima opcao dele. Sem isto o OK
  // abria o grupo abaixo da borda e parecia nao ter feito nada.
  // "Mais opcoes" aberto: o mesmo, ate o fim da categoria (o que coube).
  if (TELA[focoItem].tipo == IT_MAIS && maisAberto[secAtual]) {
    float fim = yDoItem(secFim(secAtual) - 1) + alturaItem(secFim(secAtual) - 1);
    if (fim - topo > AJ_BASE - AJ_TOPO) fim = topo + (AJ_BASE - AJ_TOPO);
    if (fim > base) base = fim;
  }
  if (TELA[focoItem].tipo == IT_GRP && grupoAberto[secAtual] == focoItem) {
    int i = focoItem + 1;
    while (i < secFim(secAtual) && grupoDoItem[i] == focoItem) i++;
    { float fim = yDoItem(i - 1) + AJ_LINHA_H;
      if (fim - topo > AJ_BASE - AJ_TOPO) fim = topo + (AJ_BASE - AJ_TOPO);
      if (fim > base) base = fim; }
  }
  float alvo = scrollY;
  // PAGINA NOVA: a lista passa a ser outra categoria. A rolagem nao anima de
  // uma lista para a outra — recomeca do topo, e a pagina entra por
  // `paginaA` (um deslize curto na lista, nao no indice).
  { static int secVista = -1;
    int secAgora = secAtual;
    if (secAgora != secVista) {
      if (secVista >= 0) paginaA = 0.0f;
      secVista = secAgora; scrollY = 0.0f; velY = 0.0f; alvo = 0.0f;
#ifdef NV_TOUCH_UI
      ajToqueLivre[AJT_LISTA] = 0;
#endif
    } }
  paginaA = ajustes_animacoes_reduzidas() ? 1.0f : anim_rampa(paginaA, 1.0f, dt, 220.0f);
  // GLASS UI: a linha em foco fica no MEIO da janela (a lista some nos 80 px
  // de baixo e, rolada, nos 60 de cima — no meio ela nunca encosta no
  // esvanecer), presa entre o topo e o fim da categoria.
  { float janela = AJ_BASE - AJ_TOPO, fim = 0.0f;
    int k;
    for (k = secIni[secAtual]; k < secFim(secAtual); k++) fim += alturaItem(k);
    alvo = (topo + base) * 0.5f - janela * 0.5f;
    if (alvo > fim - janela) alvo = fim - janela;
    if (topo - alvo < 0.0f) alvo = topo; }
  if (alvo < 0.0f) alvo = 0.0f;
  // (O "cabecalho inteiro ou nenhum" saiu: o cabecalho agora e fixo na folha.)
#ifdef NV_TOUCH_UI
  if (ajRolagemLivre() && ajToqueLivre[AJT_LISTA]) velY = 0.0f;
  else
#endif
    scrollY = anim_mola2_reduzida(&velY, scrollY, alvo, dt, NV_MOLA2_SCROLL,
                                  ajustes_animacoes_reduzidas());
  triAtualizar(dt);
  AJ_ESCALA_FIM();
  pgEntregar();
}

// Leva a escolha da linha para linguas.c. "Da conta" (indice 0) manda string
// vazia, que e como linguas.c representa "sem escolha local, siga a conta".
static void aplicarIdioma(int op) {
  ling_preferir_original(ajustes_audio_original());
  const char *c = ling_opcao_codigo(valor[op]);
  if (op == AJ_LEG_LINGUA || op == AJ_LEG_LINGUA2) {
    if (op == AJ_LEG_LINGUA) ling_local_legenda(c); else ling_local_legenda2(c);
    // A lista de legendas do titulo carregado foi montada com o idioma ANTERIOR
    // e nao se refaz sozinha (ver addons_legendas_reiniciar). Mas NAO refazer
    // aqui, e sim depois de a pessoa PARAR de mexer: esta funcao roda a cada
    // toque de esquerda/direita, a lista tem trinta idiomas, e no controle da
    // TV a seta repete sozinha — atravessar a lista dispararia dezenas de
    // buscas, cada uma consultando todos os addons de legenda.
    legendaEspera = 0.7f;
  } else {
    // O audio nao precisa de nada equivalente: as faixas de audio vem do
    // arquivo que esta tocando e a preferencia so escolhe entre as que ja
    // existem (audioescolha.c), sem consultar a rede.
    if (op == AJ_AUD_LINGUA2) ling_local_audio2(c); else ling_local_audio(c);
  }
}

// Quantos valores uma linha de escolha tem. As duas linhas de idioma sao as
// unicas dinamicas: a lista vem de linguas.c e nao da tabela OPCOES, que e
// const e foi escrita antes de linguas.c existir.
static int nValores(int op) {
  if (ajFonte(op)) {
    int n = ajFonteBase(op) + legfontes_n();
    n++;
    return n + (legfontes_selecionada(ajFonteSlot(op)) >= 0);
  }
  if(op==AJ_GUIA_CATEGORIAS)return uxNCategorias>0?uxNCategorias:1;
  if(ajIptvGerenciador(op)) { int n=ajIptvQuantos(ajIptvTipo(op));return (n?n:1)+1; }
  if(op==AJ_IPTV_CONTA){int n=iptv_contas(NULL,0);return n>0?n:1;}
  if (op == AJ_LEG_LINGUA || op == AJ_LEG_LINGUA2 || op == AJ_AUD_LINGUA || op == AJ_AUD_LINGUA2) return nLingua > 0 ? nLingua : 1;
  if (op == AJ_TRAILER_AUDIO) return nTrAud > 0 ? nTrAud : 1;
  if (op == AJ_SELOS_PACOTE) return 1 + selospacote_n();
  if (op == AJ_PLAYER_EXTERNO) return 3 + ppN();
  if (op == AJ_PLAYER_ANIME) return 4 + ppN();
  if (op == AJ_URL_LISTA) return 1 + urlN;
#if !defined(__EMSCRIPTEN__) && !defined(NV_TRAILERIO)
  // "YouTube" (o 4o valor) so toca no .wgt da Samsung (trailerfonte.c, existe).
  // Aqui ele era escolhivel e deixava a TV sem trailer nenhum: sem trailer no
  // destaque e sem botao Trailer na pagina (#204, log da 1.6.5: "detalhe: sem
  // trailer (ajuste 3, apple tem, imdb tem, youtube n/a)"). Fora da lista, o 3
  // ja gravado le como fora da faixa e fica o padrao, Automatico (limita).
  if (op == AJ_TRAILER_FONTE) return 3;
#endif
  // "No aparelho" (o 3o valor) so entra na lista quando ESTE aparelho pode:
  // ferramentas FFmpeg no pacote e memoria suficiente pela regra do guia
  // (previaLocalCapaz). Um 2 gravado numa TV que nao passa volta ao padrao
  // pelo conferirPadroes — e o Seekr segue.
  if (op == AJ_PREVIA_PROVEDOR && NV_PREVIA_N > 2 && !previaLocalCapaz()) return 2;
  if (op == AJ_MODO_NOITE && modonoite_capacidade() != MN_CAP_PROCESSA) return 2;
  return OPCOES[op].n;
}

// Texto do valor de uma linha. Buffer estatico porque so uma linha e desenhada
// por vez dentro de desenhaLinha.
static const char *textoValor(int op) {
  if (op == AJ_TAMANHO_UI) return i18n(V_TAMANHO_UI[tamanhoUiModo()]);
  if (op == AJ_TEMA && valor[AJ_TEMA] == AJ_TEMA_SEGURO) return i18n(V_TEMA[AJ_TEMA_SEGURO]);
  if (op >= AJ_FONTE_OCULTAR_DV && op <= AJ_FONTE_OCULTAR_VIDEO)
    return i18n(V_LIGA[!ajustes_fonte_ocultar(op - AJ_FONTE_OCULTAR_DV)]);
  if (op == AJ_PERFIL_LIVETV && !ajustes_perfil_livetv(perfis_ativo()))
    return i18n(V_LIGA[1]);
  if (op == AJ_DVR_SMB_ATIVO && !dvrSmbSuportado())
    return i18n(V_LIGA[1]);
  if ((op == AJ_BITSTREAM_TRUEHD || op == AJ_BITSTREAM_DTSHD || op == AJ_BITSTREAM_EAC3) && !lig(AJ_AUDIO_PASSTHROUGH))
    return i18n(V_LIGA[1]);
  if (op == AJ_MINIATURA_RES) { static const char *labels[] = {"Automático", "180p (320 x 180)", "270p (480 x 270)", "360p (640 x 360)"}; return i18n(labels[valor[op] >= 0 && valor[op] <= 3 ? valor[op] : 0]); }
  if (ajFonte(op)) return ajFonteNome(op, ajFonteAtual(op));
  if (op == AJ_FONTE_AUTO && ajustes_fonte_prioridade() == 3) return i18n("Primeira da lista");
  if(op==AJ_GUIA_CATEGORIAS)return i18n("Abrir");
  if (op == AJ_CAPITULOS) return capTiposTexto(valor[op]);
  // Fora de 1080p/720p a linha mostra o valor EFETIVO, nao o gravado.
  if (op == AJ_AMPLIAR_UI && valor[op] != 2 && !ampliarUiVale()) return "Pela TV";
  if(ajIptvGerenciador(op))return i18n("Abrir");
  if(op==AJ_IPTV_CONTA)return ajIptvNome(iptv_conta_indice());
  static char buf[48];
  if (op == AJ_XTREAM_CONEXOES) return i18n(V_CONEXOES[xtream_conexoes_modo()]);
  if (ajFalhaBackend(op)) {
    int v = ajFalhaValor(op);
    if (op == AJ_FALHA_PROVEDORES || op == AJ_FALHA_ADDONS) return i18n(V_LIGA[v]);
    if (op == AJ_FILTRO_TAM_MAX) {
      if (!v) return i18n("Sem limite de tamanho");
      snprintf(buf, sizeof buf, "%d GB", v); return buf;
    }
    snprintf(buf, sizeof buf, "%d", v); return buf;
  }
  const Opcao *o = &OPCOES[op];
  if (o->tipo == OP_LEITURA || o->tipo == OP_ACAO) return textoLeitura(op);
  if (op == AJ_SEEKR_LIGADO && !previaCredencial()) return i18n("Desligado");
  if (op == AJ_HERO_TRAILER_ESPERA) {
    // Decimos de segundo: 22 le "2,2 s".
    int v = valor[op];
    snprintf(buf, sizeof buf, i18n("%d,%d s"), v / 10, v % 10);
    return buf;
  }
  if (op == AJ_FIL_LIMITE && fil_limite_ilimitado(valor[op])) return i18n("Ilimitado");
  if (op == AJ_AUDIO_OFFSET) {
    legsync_audio_offset_texto(ajustes_audio_offset_ms(), buf, sizeof buf);
    return buf;
  }
  if (op == AJ_MODO_NOITE && modonoite_capacidade() != MN_CAP_PROCESSA)
    return valor[op] ? "Ligado" : "Desligado";
  if (op == AJ_LEG1_ATRASO) {
    formatarAtrasoSeg(valor[op], buf, sizeof buf);
    return buf;
  }
  if (o->tipo == OP_NUMERO) {
    snprintf(buf, sizeof buf, "%d%s", valor[op], o->sufixo ? o->sufixo : "");
    return buf;
  }
  if (op == AJ_LEG_LINGUA || op == AJ_LEG_LINGUA2 || op == AJ_AUD_LINGUA || op == AJ_AUD_LINGUA2) {
    int v = valor[op];
    return (v >= 0 && v < nLingua && V_LINGUA[v]) ? V_LINGUA[v] : "Da conta";
  }
  if (op == AJ_TRAILER_AUDIO) return rotuloTrailerAudio(valor[op]);
  if (op == AJ_TEX_MB && valor[op] > 0 && valor[op] < 7 && texAcima(valor[op])) {
    static char tex[96];
    texValorTexto(valor[op], tex, sizeof tex);
    return tex;
  }
  if (op == AJ_CACHE_SEEK && !cacheSeekExiste()) return "Não disponível nesta TV";
  if (op == AJ_DTS_AC3 && !dtsConversaoExiste()) return "Não disponível nesta TV";
  if (op == AJ_PLAYER_EXTERNO || op == AJ_PLAYER_ANIME) return ppNome(op, valor[op]);
  if (op == AJ_SELOS_PACOTE) {
    int v = valor[op];
    return v > 0 && v <= selospacote_n() ? selospacote_nome(v - 1) : "Do Nuvio";
  }
  if (op == AJ_URL_LISTA) {
    // Sem escolha feita, "Nenhuma" parecia lista apagada: mostra quantas ha.
    if (valor[op] < 1 && urlN > 0) { snprintf(buf, sizeof buf, "%d", urlN); return buf; }
    return urlNomeValor(valor[op]);
  }
  if (op == AJ_VIDRO && ajVidroTvModo()) return valor[op] == 1 ? "Sólido" : "Automática";
  if (op == AJ_FUNDO && layout_tv_ativo()) {
    int v = valor[op];
    return V_FUNDO_TV[(v >= 0 && v < 3) ? v : 0];
  }
  // FORA DO INTERVALO NAO LE FORA DO VETOR.
  //
  // Esta linha era `return o->valores[valor[op]]`, sem conferir nada, e foi o
  // segfault que o harness de Ajustes pegou: `valor[]` e um vetor POSICIONAL
  // inicializado a mao, e uma opcao nova inserida no meio do enum desloca todos
  // os padroes seguintes — o 7 do limite de fileiras foi parar numa lista de
  // dois itens, e `valores[7]` e lixo que vira ponteiro de string.
  //
  // O deslocamento e um defeito a parte e esta consertado logo abaixo; ESTA
  // guarda fica de qualquer jeito, porque `valor[]` tambem vem do DISCO: um
  // ajustes.txt de outra versao, ou editado a mao, derruba o app na primeira
  // vez que a linha aparece na tela. Valor invalido tem de ler como "o
  // primeiro", nunca como um endereco qualquer da memoria.
  if (!o->valores || o->n <= 0) return "";
  { int v = op == AJ_SALVOS_DEST ? ajustes_fonte_biblioteca() : valor[op];
    if (v < 0 || v >= o->n) v = 0;
    return o->valores[v] ? o->valores[v] : ""; }
}

// SEM ICONE POR LINHA. Havia um (dono, 20/09/2026), escolhido pela FAMILIA da
// opcao — e por isso repetido: as nove linhas do Continuar assistindo levavam
// o mesmo simbolo, e as quatorze do TMDB tambem. Um icone igual em toda linha
// nao ajuda a achar nenhuma, e comia 60 px de rotulo. A familia agora e dita
// pelo GRUPO (a linha com titulo e descricao acima do bloco), como no web,
// onde as linhas de ajuste nao tem icone. O icone continua onde distingue: na
// coluna de categorias, no cabecalho dos grupos e no painel da direita — os
// aj_* do Lucide de TELA[]. O mapa por opcao (iconeOpcao, 99 casos, merge da
// 1.5) saiu junto: sem linha que o desenhe ele so segurava PNG no pacote.

// Superficies calmas como no prototipo: o foco tem borda precisa, sem halo.
// Opacas para manter o contraste dos textos mesmo com Vidro ligado na Home.
static void desenhaSuperficie(GfxRect r, float raio, float f, float a) {
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  if (ar > 0.97f && ag > 0.97f && ab > 0.97f) { ar = 0.933f; ag = 0.949f; ab = 0.98f; }
  gfx_cor(r, raio, GFX_TOK_RGB(NV_C_HOME21_C_171B23), a);
  if (f > 0.01f) {
    gfx_cor(r, raio, ar, ag, ab, f * a);
    gfx_anel_fora(r, raio, 4, 2, 0.82f, 0.87f, 0.98f, f * a);
  }
}

// LIGADO/DESLIGADO: a pilula das linhas de addon do guia (guia.c), e nao um
// interruptor de celular — la ja esta escrito por que: a 3 m o trilho com a
// bolinha nao se le, e a palavra se le. Ligado = pilula preenchida; Desligado
// = so o anel. No foco a pilula usa a TINTA do acento (ajustes_tinta_foco),
// para continuar contrastando sobre qualquer cor de destaque.
#define AJ_PILULA_W 136.0f
#define AJ_PILULA_H  40.0f
static void desenhaInterruptor(float xDir, float y, float h, int ligado,
                               int emFoco, float a) {
  GfxRect pill = { xDir - AJ_PILULA_W, y + (h - AJ_PILULA_H) * 0.5f,
                   AJ_PILULA_W, AJ_PILULA_H };
  int tf = ajustes_tinta_foco();
  TxtLinha t;
  if (ligado) {
    int ct;
    if (emFoco) { float c = tf / 255.0f; gfx_cor(pill, 0.5f, c, c, c, a); ct = tf > 128 ? 20 : 240; }
    else        { gfx_cor(pill, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_DBDDE0), a); ct = 20; }
    t = txt_linha(TXT_CAPTION, i18n("Ligado"), ct, ct, ct, 255);
  } else {
    float c = emFoco ? tf / 255.0f : 0.72f;
    int ct = emFoco ? tf : 190;
    gfx_rect(pill, 0, GFX_ANEL, 0, 0.05f, 0, 0.5f, c, c, c, 0.9f * a);
    t = txt_linha(TXT_CAPTION, i18n("Desligado"), ct, ct, ct, 255);
  }
  txt_desenhar_alpha(t, pill.x + (pill.w - t.w) * 0.5f, pill.y + (pill.h - t.h) * 0.5f, a);
}

// MARCAS DE FORMATO NAS LINHAS (29/09/2026). O titulo de "Dolby Vision" e
// "Dolby Atmos" ganha o logo ao lado; o valor "4K/1080p/720p" da qualidade
// maxima vira a marca. Os valores continuam sendo as mesmas strings (o que
// ajustes_qualidade() devolve e streams.c compara): so o DESENHO muda.
#define AJ_MARCA_ROTULO_H 44.0f
#define AJ_MARCA_VALOR_H  40.0f
static int marcaDaOpcao(int op) {
  return op == AJ_DV ? FMT_DV : op == AJ_ATMOS ? FMT_ATMOS : -1;
}
static int marcaDoValor(int op, const char *v) {
  if (op != AJ_QUALIDADE || !v) return -1;
  if (!strcmp(v, "4K"))    return FMT_4K;
  if (!strcmp(v, "1080p")) return FMT_1080;
  if (!strcmp(v, "720p"))  return FMT_720;
  return -1;
}
static void desenhaValorLinha(TxtLinha val, int fv, float x, float yLinha, float vy,
                              int cv, float a) {
  if (fv < 0) { txt_desenhar_alpha(val, x, vy, a); return; }
  { float k = cv / 255.0f;
    marca_formato((FormatoMarca)fv, x, yLinha + (AJ_LINHA_H - AJ_MARCA_VALOR_H) * 0.5f,
                  AJ_MARCA_VALOR_H, k, k, k, a); }
}

// TRES NATUREZAS DE LINHA, TRES CAUDAS (a regra do topo do arquivo, agora no
// vocabulario do web): interruptor = pilula Ligado/Desligado; lista de valores,
// numero e acao = valor + chevron "›" (o `renderActionRow` do web: "tem mais
// atras deste OK"); leitura = so o valor, apagado, sem chevron.
static void desenhaLinha(int item, float y, float f, float dx, float aPag) {
  int op = TELA[item].op;
  if (y + AJ_LINHA_H < AJ_TOPO - 40.0f || y > AJ_BASE + 40.0f) return;
  // Some antes de cruzar o titulo da tela, como as secoes da pagina de detalhe:
  // texto passando por baixo de texto se le como borrao.
  float a = anim_clamp((y - (AJ_TOPO - 70.0f)) / 60.0f, 0.0f, 1.0f) * aPag;
  if (a <= 0.005f) return;

  int desligada = inativa(op);
  int podeMudar = mutavel(op);
  int acao = OPCOES[op].tipo == OP_ACAO;
  float recuo = grupoDoItem[item] >= 0 ? AJ_RECUO : 0.0f;
  GfxRect linha = { AJ_LISTA_X + dx + recuo, y, AJ_LISTA_W - recuo, AJ_LINHA_H };
  desenhaSuperficie(linha, AJ_RAIO, f, a);
  // Texto ja rasterizado nao muda de cor, e pedir uma rasterizacao por passo
  // da mola encheria o cache de linhas: a cor troca no meio do caminho.
  int emFoco = (f > 0.5f);

  // Uma linha inativa fica visivelmente mais apagada QUE a de leitura: leitura e
  // informacao, inativa e "isto existe mas depende de outra coisa".
  float aTexto = a * (desligada ? 0.65f : 1.0f);
  int cr = emFoco ? AJ_TEXTO_ESCURO : ((podeMudar || acao) ? 240 : 192);
  float xDir = linha.x + linha.w - AJ_PAD;
  float cauda;   // largura ocupada pela cauda, para o rotulo cortar antes dela

  {
    const char *v = textoValor(op);
    int cv = emFoco ? AJ_TEXTO_ESCURO2 : (podeMudar ? 184 : 168);
    // O "›" so onde o OK leva a algum lugar: escolha, numero e acao. Numa linha
    // inativa ele sai, porque ali o OK nao faz nada.
    int chevron = !desligada && (podeMudar || acao);
    TxtLinha chv = txt_linha(TXT_HEADLINE, "\xe2\x80\xba", cv, cv, cv, 255);
    float valorDir = chevron ? xDir - chv.w - 16.0f : xDir;
    TxtLinha val = txt_linha_corta(TXT_CAPTION, v, cv, cv, cv, 255, 340.0f);
    float vy = y + (AJ_LINHA_H - val.h) * 0.5f;
    // "4K", "1080p" e "720p" da qualidade maxima saem como MARCA. A largura da
    // marca substitui a do texto para o resto da conta (cauda, pilula de edicao).
    int fv = marcaDoValor(op, v);
    if (fv >= 0) val.w = (int)(marca_formato_largura((FormatoMarca)fv, AJ_MARCA_VALOR_H) + 0.5f);
    cauda = xDir - (valorDir - val.w);

    // MODO EDICAO: as setas trocam de lugar com o chevron. "◀ valor ▶" e o
    // sinal de que agora esquerda e direita mudam o valor, e so existe
    // depois do OK.
    if (podeMudar && emEdicao && f > 0.02f) {
      TxtLinha dir = txt_linha(TXT_CAPTION2, "\xe2\x96\xb6", cv, cv, cv, 255);
      TxtLinha esq = txt_linha(TXT_CAPTION2, "\xe2\x97\x80", cv, cv, cv, 255);
      float vd = xDir - dir.w - 16.0f;
      GfxRect pill = { vd - val.w - esq.w - 30.0f, y + (AJ_LINHA_H - 40.0f) * 0.5f,
                       val.w + esq.w + dir.w + 60.0f, 40.0f };
      gfx_cor(pill, 0.5f, 0.0f, 0.0f, 0.0f, 0.14f * a);
      txt_desenhar_alpha(dir, xDir - dir.w, y + (AJ_LINHA_H - dir.h) * 0.5f, aTexto * f);
      txt_desenhar_alpha(esq, vd - val.w - 14.0f - esq.w,
                         y + (AJ_LINHA_H - esq.h) * 0.5f, aTexto * f);
      desenhaValorLinha(val, fv, vd - val.w, y, vy, cv, aTexto);
    } else {
      if (chevron)
        txt_desenhar_alpha(chv, xDir - chv.w,
                           vy + (val.h - chv.h) * 0.5f - 2.0f, aTexto);
      desenhaValorLinha(val, fv, valorDir - val.w, y, vy, cv, aTexto);
      // S-19: a marca do Sense antes do valor que o pacote aplicou.
      if (ajSenseMarcaValor(op) == 1) {
        GfxRect mk = { valorDir - val.w - 26.0f, y + (AJ_LINHA_H - 16.0f) * 0.5f, 16.0f, 16.0f };
        if (!gfx_sense_fluxo(mk, 8.0f, 2.0f, 1, aTexto))
          gfx_cor(mk, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), aTexto);
      }
    }
  }

  TxtLinha rot = txt_linha_corta(TXT_BODY, rotuloOpcao(op), cr, cr, cr, 255,
                                 linha.w - AJ_PAD * 2.0f - cauda - 28.0f);
  txt_desenhar_alpha(rot, linha.x + AJ_PAD, y + (AJ_LINHA_H - rot.h) * 0.5f, aTexto);
  if (uxDiferente(op) && rot.w + cauda + AJ_PAD * 2 + 48 < linha.w) {
    gfx_cor((GfxRect){linha.x + AJ_PAD + rot.w + 12, y + AJ_LINHA_H * 0.5f - 3, 6, 6},
            0.5f, GFX_TOK_RGB(NV_C_HOME21_C_8FA6CC), aTexto);
  }
  // A MARCA AO LADO DO TITULO: "Dolby Vision" e "Dolby Atmos" mostram o logo
  // que a opcao liga. Fica depois do texto, centrada na linha, e so entra se
  // couber antes da cauda (a marca some antes de cortar o rotulo).
  { int fm = marcaDaOpcao(op);
    if (fm >= 0) {
      float mw = marca_formato_largura((FormatoMarca)fm, AJ_MARCA_ROTULO_H);
      float mx = linha.x + AJ_PAD + (float)rot.w + 22.0f;
      if (mx + mw < linha.x + linha.w - AJ_PAD - cauda - 20.0f) {
        float k = cr / 255.0f;
        marca_formato((FormatoMarca)fm, mx, y + (AJ_LINHA_H - AJ_MARCA_ROTULO_H) * 0.5f,
                      AJ_MARCA_ROTULO_H, k, k, k, aTexto);
      }
    } }
}

// GRUPO RECOLHIVEL: titulo e descricao a esquerda (a composicao das linhas de
// addon do guia), e a direita quantas opcoes ha dentro e o sinal de abrir.
// "+"/"−" e nao seta: a fonte embarcada nao tem o chevron para baixo do web,
// e o par mais/menos le a 3 m sem ambiguidade.
static void desenhaGrupo(int item, float y, float f, float dx, float aPag) {
  if (y + AJ_GRUPO_H < AJ_TOPO - 40.0f || y > AJ_BASE + 40.0f) return;
  float a = anim_clamp((y - (AJ_TOPO - 70.0f)) / 60.0f, 0.0f, 1.0f) * aPag;
  if (a <= 0.005f) return;
  GfxRect linha = { AJ_LISTA_X + dx, y, AJ_LISTA_W, AJ_GRUPO_H };
  int aberto = grupoAberto[secDoItem[item]] == item;
  int emFoco = (f > 0.5f), n = 0, i;
  char qtd[48];
  desenhaSuperficie(linha, 12.0f / AJ_GRUPO_H, f, a);
  for (i = item + 1; i < AJ_N_TELA && grupoDoItem[i] == item; i++) n++;
  { int c1 = emFoco ? AJ_TEXTO_ESCURO : 240;
    int c2 = emFoco ? AJ_TEXTO_ESCURO2 : 168;
    TxtLinha sinal = txt_linha(TXT_HEADLINE, aberto ? "\xe2\x88\x92" : "+", c1, c1, c1, 255);
    float xDir = linha.x + linha.w - AJ_PAD;
    TxtLinha tq;
    float larg;
    snprintf(qtd, sizeof qtd, n == 1 ? i18n("%d opção") : i18n("%d opções"), n);
    tq = txt_linha(TXT_CAPTION, qtd, c2, c2, c2, 255);
    txt_desenhar_alpha(sinal, xDir - sinal.w, y + (AJ_GRUPO_H - sinal.h) * 0.5f - 2.0f, a);
    txt_desenhar_alpha(tq, xDir - sinal.w - 22.0f - tq.w, y + (AJ_GRUPO_H - tq.h) * 0.5f, a);
    // O ICONE DO BLOCO (Lucide, TELA[]): e ele, e nao a linha, que diz a
    // familia das opcoes de dentro. Mesmo lado do da coluna de categorias (32)
    // e a mesma tinta do titulo, para ler junto dele sobre o foco claro.
    float tx = linha.x + AJ_PAD;
    if (TELA[item].icone) {
      float ci = emFoco ? (focoEscuro() ? 0.10f : 1.0f) : 0.86f;
      gfx_icone((GfxRect){ tx, y + (AJ_GRUPO_H - AJ_IDX_ICONE) * 0.5f,
                           AJ_IDX_ICONE, AJ_IDX_ICONE },
                TELA[item].icone, ci, ci, ci, a);
      tx += AJ_IDX_ICONE + 20.0f;
    }
    larg = linha.x + linha.w - AJ_PAD - sinal.w - tq.w - 60.0f - tx;
    { TxtLinha t = txt_linha_corta(TXT_CALLOUT, TELA[item].titulo, c1, c1, c1, 255, larg);
      txt_desenhar_alpha(t, tx, y + 16.0f, a); }
    { TxtLinha t = txt_linha_corta(TXT_CAPTION, TELA[item].sub, c2, c2, c2, 255, larg);
      txt_desenhar_alpha(t, tx, y + 58.0f, a); } }
}

// Sobreposicao do vinculo (Trakt ou Simkl). O codigo destes dois e CURTO — 8
// caracteres no Trakt — e o endereco e fixo, entao da para ler da TV e digitar
// no celular. Nao precisa de QR, ao contrario dos 32 digitos hexadecimais do
// login da conta.
// O QR DO VINCULO. A folha so mostrava o codigo curto e o endereco — a pessoa
// tinha de abrir o navegador do celular, digitar trakt.tv/activate e DEPOIS o
// codigo. Com o simbolo a camera abre a pagina direto. Mesmo cuidado da tela
// de login (login.c): NEAREST, fundo claro com zona de silencio.
static GLuint texQrVin;
static char   qrVinDe[256];

static void qrVinTex(const char *texto) {
  Qr q; int lado, x, y; unsigned char *px;
  if (!texto || !texto[0]) return;
  if (!strcmp(qrVinDe, texto) && texQrVin) return;
  if (!qr_gerar(&q, texto)) return;
  lado = q.lado + 8;                    // 4 modulos de silencio por lado
  px = (unsigned char *)malloc((size_t)lado * lado * 3);
  if (!px) return;
  memset(px, 255, (size_t)lado * lado * 3);
  for (y = 0; y < q.lado; y++)
    for (x = 0; x < q.lado; x++)
      if (qr_modulo(&q, x, y)) {
        size_t i = ((size_t)(y + 4) * lado + (x + 4)) * 3;
        px[i] = px[i + 1] = px[i + 2] = 0;
      }
  if (!texQrVin) glGenTextures(1, &texQrVin);
  glBindTexture(GL_TEXTURE_2D, texQrVin);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lado, lado, 0, GL_RGB,
               GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  free(px);
  snprintf(qrVinDe, sizeof qrVinDe, "%s", texto);
}

static void desenhaVinculo(const char *servico, const char *codigo,
                           const char *endereco, const char *falha, int esperando);

// --- COLUNA DE SECOES -------------------------------------------------------
// Ela nao e enfeite: e o unico caminho entre categorias que o controle da TV
// alcanca (ver a nota em ajustes_evento). Por isso ela esta SEMPRE visivel, e
// nao so quando tem foco — um atalho que a pessoa nao ve nao existe, foi o que
// aconteceu com PgUp/PgDn.
static void desenhaIndice(void) {
  float y = AJ_TOPO;
  int j;
  for (j = 0; j < nSecoes + 2; j++) {
    if (j == 2) {
      gfx_cor((GfxRect){AJ_IDX_X + 14, y + 6, AJ_IDX_W - 28, 1}, 0, GFX_TOK_RGB(NV_C_HOME21_C_292E38), 1);
      y += 24;
    }
    int selecionado = j == uxIndice, foco = selecionado && focoIndice;
    const char *titulo = j == 0 ? "Buscar ajuste" : j == 1 ? "Diferentes do padrão" : TELA[secIni[j - 2]].titulo;
    const char *icone = j == 0 ? "menu_search" : j == 1 ? "aj_rotate-ccw-clock" : TELA[secIni[j - 2]].icone;
    GfxRect r = { AJ_IDX_X, y, AJ_IDX_W, AJ_IDX_H };
    float c = foco ? (focoEscuro() ? 0.10f : 1.0f) : selecionado ? 0.94f : 0.67f;
    if (foco) desenhaSuperficie(r, 0.20f, 1, 1);
    else if (selecionado) gfx_cor(r, 0.20f, GFX_TOK_RGB(NV_C_HOME21_C_1D2534), 1);
    gfx_icone((GfxRect){r.x + 14, y + 13, 28, 28}, icone, c, c, c, 1);
    TxtLinha t = txt_linha_corta(TXT_CAPTION, titulo, (int)(c * 255), (int)(c * 255), (int)(c * 255), 255, r.w - 66);
    txt_desenhar(t, r.x + 54, y + (r.h - t.h) * 0.5f);
    y += AJ_IDX_H + 4;
  }
}

// --- FOLHA "ORDENAR E ATIVAR FILEIRAS" --------------------------------------
#define AJ_FIL_W      1480.0f
#define AJ_FIL_H       920.0f
#define AJ_FIL_Y        80.0f
#define AJ_FIL_LINHA    76.0f
#define AJ_FIL_LGAP      6.0f
// SEIS, e nao sete. A linha cresceu para 76 para caber o nome do addon sob o
// titulo — sete linhas de 76 terminariam em y+578 e a ficha comeca em y+684.
#define AJ_FIL_VIS       6      // linhas desenhadas por vez

// As quatro colunas, em x relativo ao cartao. A primeira e a ALCA DE MOVER: e
// nela que OK pega e solta a fileira.
static const struct { float x, w; const char *cabec; } AJ_FIL_COL[AJ_FIL_CAMPOS] = {
  {   40.0f, 600.0f, "Fileira"  },
  {  670.0f, 190.0f, "Estado"   },
  {  880.0f, 250.0f, "Card"     },
  { 1150.0f, 250.0f, "Tamanho"  },
};

// POR QUE ESTA FILEIRA NAO ESCOLHE A FORMA DO CARD. Dizer "Fixo" e deixar a
// pessoa apertando OK sem efeito e o mesmo defeito das linhas inativas da lista
// principal: a dependencia tem de ficar visivel.
static const char *motivoFormaFixa(const char *chave) {
  if (!strcmp(chave, "continue_watching"))
    return "A forma desta fileira vem de Estilo do \"Continuar assistindo\".";
  if (!strcmp(chave, "social_activity"))
    return "O feed dos amigos usa o card com o nome de quem assistiu.";
  return "A forma desta fileira não é escolhida aqui.";
}

// PREVIA DAS FORMAS DE CARD, desenhada com as MEDIDAS DE VERDADE.
//
// A coluna "Card" oferece sete nomes e a de "Tamanho" tres nomes, e nada dizia
// o que cada um faz com a fileira — "Coleção" e "Serviço" sao os dois arte
// deitada, e a diferenca entre eles e so tamanho. Pedido do dono: "coloque mais
// informacoes, imagens e svg sobre cada tipo de card na fileira que nao tem
// info sobre, e do tamanho tambem".
//
// Os numeros abaixo sao os MESMOS de home.c (larguraDe/alturaDe), reduzidos por
// um fator unico — e por isso a previa mostra a proporcao E a diferenca de
// tamanho entre as formas, que e justamente o que o nome nao diz. Se home.c
// mudar uma medida, esta previa passa a mentir; a tabela cita a fonte para que
// quem mexer la saiba que ha um segundo lugar.
static const struct { float w, h; } AJ_FIL_FORMA[FIL_TIPO_N] = {
  { 212.0f, 322.0f },   // AUTO     — desenhado como fantasma, ver abaixo
  { 212.0f, 322.0f },   // CARTAZ   — NV_CARD_W x NV_CARD_H
  { NV_DESTAQUE_EDITORIAL_W, NV_DESTAQUE_EDITORIAL_H }, // DESTAQUE — 16:9
  { 480.0f, 270.0f },   // COLECAO
  { 360.0f, 203.0f },   // SERVICO
  { 212.0f, 320.0f },   // TOP10
  { NV_DESTAQUE_QUADRADO_W, NV_DESTAQUE_QUADRADO_H }, // DESTAQUE 4:3
  { 212.0f, 322.0f },   // RANKING  — cartaz NV_CARD_W x NV_CARD_H, numeral no vao
  { NV_DIN_LARGA_W, NV_DIN_LARGA_H }, // LARGA — faixa 16:9 com o nome dentro
  // Os dois 4:3 maiores: o fator de fil_tipo_fator (fileiras.c) sobre o 4:3.
  { NV_DESTAQUE_QUADRADO_W * 1.25f, NV_DESTAQUE_QUADRADO_H * 1.25f }, // 4:3 MEDIO
  { NV_DESTAQUE_QUADRADO_W * 1.5f,  NV_DESTAQUE_QUADRADO_H * 1.5f },  // 4:3 GRANDE
  { 212.0f, 322.0f + NV_TEMPO_FAIXA_H }, // LINHA DO TEMPO — cartaz + a faixa dos anos
  { NV_CARD_H * 2.0f / 3.0f + NV_FICHA_INFO_W, NV_CARD_H }, // Expanded Ficha
  { 212.0f * NV_PALCO_ESC, 322.0f * NV_PALCO_ESC }, // PALCO — o cartaz do centro
  { NV_REDONDA_D, NV_REDONDA_D },        // REDONDA — o disco da pessoa
  { 1440.0f, 1440.0f * NV_HEROI_ASPECT }, // HEROI — o cartao unico da fileira
  { NV_POSTER_G_W, NV_POSTER_G_H },      // PÔSTER GRANDE — 3:4 com a ficha na base
  { 864.0f, 486.0f },                    // HERÓI DIVIDIDO — o painel deitado do foco
  { NV_POSTER_G_W * 0.8f,  NV_POSTER_G_H * 0.8f },  // PÔSTER GRANDE menor (fil_tipo_fator)
  { NV_POSTER_G_W * 1.25f, NV_POSTER_G_H * 1.25f }, // PÔSTER GRANDE maior
  { 278.0f, 372.0f },                    // RICO — x4az4V (Fluxo 01 · M6)
};

// Uma frase por forma. Diz o que a forma E e para que serve, nao como se chama.
static const char *aj_fil_forma_ajuda(int t) {
  switch (t) {
    case FIL_TIPO_CARTAZ:   return i18n("Cartaz em pé 2:3, o mesmo das fileiras de catálogo.");
    case FIL_TIPO_DESTAQUE: return i18n("Arte deitada panorâmica 16:9, como a faixa Destaques.");
    case FIL_TIPO_COLECAO:  return i18n("Arte deitada média: cabe mais que a grande e ainda mostra o cenário.");
    case FIL_TIPO_SERVICO:  return i18n("Arte deitada compacta: a que cabe mais títulos por fileira.");
    case FIL_TIPO_TOP10:    return i18n("Os cartazes empilhados num card só; OK abre a fileira com o número do ranking sobre cada cartaz.");
    case FIL_TIPO_RANKING:  return i18n("Número grande ao lado de cada cartaz, como o Top 10 da Dinâmica. Mostra todos os itens da fileira.");
    case FIL_TIPO_DESTAQUE_QUADRADO:
      return i18n("Arte maior em 4:3: recorta a capa para preencher todo o card.");
    case FIL_TIPO_DESTAQUE_QUADRADO_M:
      return i18n("Arte em 4:3 ainda maior: cabem dois cards e meio por tela.");
    case FIL_TIPO_DESTAQUE_QUADRADO_G:
      return i18n("A maior arte em 4:3: dois cards e um pedaço do próximo por tela.");
    case FIL_TIPO_LARGA:    return i18n("Arte deitada 16:9 com o nome do título dentro do card.");
    case FIL_TIPO_LINHA_TEMPO: return i18n("Cartazes em ordem de lançamento sobre uma linha com os anos, que se desenha conforme você anda.");
    case FIL_TIPO_FICHA:    return i18n("Cartaz com a ficha ao lado: ano, gênero, nota e o começo da sinopse.");
    case FIL_TIPO_PALCO:    return i18n("O título em foco fica grande no centro e os vizinhos diminuem dos dois lados.");
    case FIL_TIPO_POSTER_GRANDE_P: return i18n("Pôster 3:4 menor, com logo, gênero e uma linha de sinopse: cabem mais cartazes por tela.");
    case FIL_TIPO_POSTER_GRANDE_G: return i18n("Pôster 3:4 maior, com logo, gênero e três linhas de sinopse sobre o véu na cor da arte.");
    case FIL_TIPO_REDONDA:  return i18n("Foto circular com o nome embaixo, para fileiras de pessoas.");
    case FIL_TIPO_HEROI:    return i18n("Um cartão único do tamanho da fileira, com fundo, selo, título e duas linhas — o banner entre fileiras do Apple TV.");
    case FIL_TIPO_HEROI_DIVIDIDO: return i18n("O título em foco aparece grande à esquerda, com arte, nota, sinopse e elenco; os cartazes da fileira correm à direita.");
    case FIL_TIPO_RICO:     return i18n("Arte no topo e, embaixo, gênero e uma linha de sinopse.");
    case FIL_TIPO_POSTER_GRANDE: return i18n("Cartaz 3:4 grande com logo, gênero, classificação e duas linhas de sinopse na base, sobre um véu na cor predominante da arte.");
    default:                return i18n("O app escolhe pela fileira: retomada e coleções já têm forma própria.");
  }
}


// COR DE PRESSAO do cache: verde com folga, amarelo perto do teto, vermelho
// encostado. Pedido do dono (16/09): o grafico e a barra passam a dizer com
// cor o que o numero diz com digitos. As faixas vem do comportamento medido
// em tex_cache.c: acima de ~90% o cache despeja a cada arte nova (encostado),
// entre 70 e 90 ele ainda absorve uma tela de fileiras sem despejar.
// Tons ABAFADOS (Glass UI, 03/10): e cor de estado, nao de acento, e o verde
// vivo de antes gritava mais que o resto do painel.
static void corPressao(float t, float *r, float *g, float *b) {
  if (t < 0.70f)      { *r = 0.298f; *g = 0.765f; *b = 0.541f; }   // #4cc38a
  else if (t < 0.90f) { *r = 0.910f; *g = 0.722f; *b = 0.290f; }   // #e8b84a
  else                { *r = 0.898f; *g = 0.325f; *b = 0.294f; }   // #e5534b
}


// Previews em foco por opção. Cada família desenha a mesma superfície do app
// e realça a peça que a opção altera; os controles binários usam `valor[]`.
// Não mostram valores de conta/chaves e não encenam conclusão de ações remotas.
typedef enum {
  AJPV_REPRO, AJPV_HOME, AJPV_CONTINUAR, AJPV_DETALHE, AJPV_FOCO,
  AJPV_PROFUNDIDADE, AJPV_CARTAZ, AJPV_INTERFACE, AJPV_CONTA,
  AJPV_RASTREIO, AJPV_ABOUT, AJPV_TMDB, AJPV_MDB, AJPV_TV, AJPV_ACAO
} AjPreview;

static AjPreview familiaPreviaOpcao(int op) {
  if (ajLegendaPrincipal(op) || op == AJ_LEG1_RESTAURAR || ajLegendaSecundaria(op) ||
      op == AJ_LEG_ESTILO_LIGADO) return AJPV_REPRO;
  switch (op) {
    case AJ_LEG_CONTORNO_COR:
    case AJ_LEG2_POS: case AJ_LEG2_TAMANHO: case AJ_LEG2_COR: case AJ_LEG2_FUNDO: case AJ_LEG2_BORDA:
    case AJ_QUALIDADE: case AJ_DV: case AJ_ATMOS: case AJ_LEG_LINGUA: case AJ_LEG_LINGUA2: case AJ_CACHE_SEEK: case AJ_MODO_NOITE: case AJ_BUFFER: case AJ_PLAYER_EXTERNO: case AJ_PLAYER_ANIME: case AJ_ESTAT_TAMANHO: case AJ_ESTAT_LADO:
    case AJ_DV_MKV:
    case AJ_LEG_FORCADA:
    case AJ_LEG_EVITAR_SDH:
    case AJ_LEG_TEMPORARIA:
    case AJ_TRAD_FLUXO:
    case AJ_PAUSA_COMENTARIOS: case AJ_PAUSA_NOTAS: case AJ_PAUSA_ELENCO: case AJ_PAUSA_AMBIENTE:
    case AJ_LEG_ASS_PESO:
    case AJ_AUD_LINGUA: case AJ_AUD_LINGUA2: case AJ_PAUSA_OVERLAY: case AJ_PLR_CLASSIF: case AJ_TELA_ABERTURA: case AJ_ABERTURA_ADDON: case AJ_ABERTURA_FUNDO: case AJ_ABERTURA_ESTILO: case AJ_FONTE_MANUAL:
    case AJ_PLR_FORMATO: case AJ_PLR_FORMATO_POS: case AJ_PLR_CODEC:
    case AJ_PLR_BOTOES_LADO: case AJ_PLR_INFO_POS:
    case AJ_FONTE_AUTO: case AJ_FONTE_REPOR: case AJ_OUTRO_CORTE: case AJ_FONTE_TEXTO: case AJ_FONTE_ORDEM_ADDON: case AJ_SELOS_CORES: case AJ_SOURCE_BADGE_POSITION: case AJ_FONTE_TOCAR_CONFERINDO: case AJ_FONTE_AQUECER: case AJ_FONTE_CONFERIR_VARIAS: case AJ_FONTE_PREPARAR: case AJ_FONTE_PRECARREGAR:
    case AJ_FONTE_GRUPO: case AJ_FONTE_GRUPO_SESSOES:
    case AJ_LINK_REUSAR: case AJ_LINK_PRAZO:
    case AJ_FONTE_PRIORIDADE: case AJ_FONTE_HDR: case AJ_FONTE_IDIOMA_AUDIO:
    case AJ_SELOS_PACOTE:
    case AJ_REACAO_CREDITOS: case AJ_DORMIU: case AJ_PULAR_ABERTURA: case AJ_PULAR_RESUMO: case AJ_PROXIMO_AUTO: case AJ_PULAR_CREDITOS: case AJ_SHOW_SKIP_INTRO: case AJ_SHOW_SKIP_RECAP: case AJ_SHOW_SKIP_CREDITS: case AJ_PROXIMO_CONTAGEM:
    case AJ_CAPITULOS: case AJ_ANIMESKIP_ID: case AJ_INTRO_ENVIO: case AJ_INTRODB_CHAVE: case AJ_ANISKIP_CONTRIB_ID: case AJ_PERDI: case AJ_PERDI_CHAVE:
    case AJ_FONTE_PRAZO: case AJ_TAM_MAX: case AJ_TAM_MIN: case AJ_PROPORCAO_PADRAO: case AJ_DTS_AC3:
    case AJ_FONTE_ESCOPO: case AJ_FONTE_ADDONS_PERM: case AJ_FONTE_PLUGINS_PERM: case AJ_FONTE_OUTROS:
    case AJ_FONTE_REGEX: case AJ_FONTE_REGEX_PADRAO: case AJ_FONTE_REGEX_MODELO:
    case AJ_FONTE_ORDEM: case AJ_FONTE_ORDEM_USO:
      return AJPV_REPRO;
    case AJ_HOME_LAYOUT: case AJ_HOME_RTL:
    case AJ_PALCO_FUNDO:
    case AJ_HERO_SINOPSE_TAM: case AJ_HERO_TAMANHO: case AJ_HERO_PASTA_DETALHES:
    case AJ_LANDSCAPE: case AJ_HERO_CHEIO: case AJ_FUNDO_DIN: case AJ_FUNDO_DIN_COR: case AJ_HERO_FUNDO:
    case AJ_HERO_ARTE_DIF: case AJ_HERO_TRAILER: case AJ_FIL_LIMITE:
    case AJ_ESPACO_FILEIRAS: case AJ_ESPACO_TITULOS:
    case AJ_HERO_TRAILER_SOM: case AJ_HERO_TRAILER_ESPERA: case AJ_HERO_TRANSICAO: case AJ_LOGO_TRAILER:
    case AJ_HERO_LISTA:
    case AJ_ADDON_FUNDO: case AJ_ADDON_LOGO:
    case AJ_FIL_ORDEM: case AJ_RAIL: case AJ_RAIL_MODERNA: case AJ_MENU_TOPO: case AJ_ABAS_ESTILO:
    case AJ_RAIL_BLUR: case AJ_MIC_BUSCA: case AJ_PECA: case AJ_PECA_PAREAR: case AJ_HERO: case AJ_HERO_CATALOGOS: case AJ_HERO_GENERO:
    case AJ_HERO_SINOPSE: case AJ_HERO_NOTAS: case AJ_HERO_ANO: case AJ_HERO_DURACAO:
    case AJ_PS_FUNDO: case AJ_PS_CONTINUAR: case AJ_PS_TAMANHO: case AJ_DESCOBRIR: case AJ_ROTULOS:
    case AJ_NOME_ADDON: case AJ_SUFIXO_TIPO: case AJ_OCULTAR_NLANC: case AJ_MURAL_TITULOS:
    case AJ_NOTAS_HOME: case AJ_GRAD_CLASSICO: case AJ_SELO_VISTO: case AJ_OCULTAR_FILMES_VISTOS: case AJ_BIB_HOME: case AJ_TITULO_FIL:
      return AJPV_HOME;
    case AJ_CW_LIGADO: case AJ_CW_OK: case AJ_CW_FONTE:
    case AJ_CW_ESTILO: case AJ_CW_THUMB: case AJ_CW_BLUR_PROX:
    case AJ_CW_FURTHEST: case AJ_CW_NAO_EXIBIDOS: case AJ_CW_ORDEM: case AJ_CW_RETIDO_TAMBEM:
      return AJPV_CONTINUAR;
    case AJ_EP_TAMANHO:
    case AJ_DET_TOPO: case AJ_DET_ELENCO_VISTO:
    case AJ_DET_BLUR_NAO_VISTOS: case AJ_DET_TRAILER: case AJ_DET_META_EXT:
    case AJ_DET_SO_CINEMETA: case AJ_BUSCA_CINEMETA: case AJ_BUSCA_NUVIO: case AJ_BUSCA_ORIGEM: case AJ_BUSCA_CELULAR:
    case AJ_DET_DATA_CHEIA: case AJ_DET_VEU: case AJ_DET_TRAILER_AUTO:
    case AJ_DET_TRAILER_SOM:
    case AJ_TRAILER_QUAL: case AJ_TRAILER_ASPECTO: case AJ_TRAILER_FONTE: case AJ_TRAILER_ZOOM_TPK:
    case AJ_TRAILER_AUDIO:
      return AJPV_DETALHE;
    case AJ_EXPANDIR: case AJ_EXPANDIR_ATRASO: case AJ_NAV_RAPIDA:
    case AJ_BORDA_FOCO: case AJ_CARTAO_ACAB: case AJ_CARTAO_FORMA: case AJ_LUZ_FUNDO: case AJ_TEXTO_BRILHO:
      return AJPV_FOCO;
    case AJ_PROF: case AJ_PROF_BORDA: case AJ_PROF_BRILHO:
    case AJ_PROF_COBERTURA: case AJ_PROF_POSTERS: case AJ_PROF_CW:
    case AJ_PROF_EPS: case AJ_PROF_ELENCO: case AJ_PROF_TRAILERS:
      return AJPV_PROFUNDIDADE;
    case AJ_LARGURA_DP: case AJ_RAIO_DP:
      return AJPV_CARTAZ;
    case AJ_IDIOMA: case AJ_ANIM: case AJ_TEMA: case AJ_ARTE_TOM:
    case AJ_COR_LOGO: case AJ_FONTE_UI: case AJ_VIDRO: case AJ_VIDRO_CONTORNO: case AJ_FOCO_ESTILO: case AJ_FUNDO_ACENTO: case AJ_BIB_FUNDO:
    case AJ_RELOGIO: case AJ_RELOGIO_POS: case AJ_SAIDA_PLAYER: case AJ_RELOGIO_12H: case AJ_RELOGIO_PESO:
    case AJ_TAMANHO_UI: case AJ_ESCALA_TEXTO: case AJ_DET_ESPACO: case AJ_TAMANHO_AJUSTES: case AJ_LAYOUT_AJUSTES: case AJ_INTERFACE_MODO: case AJ_TECLADO_ANDROID: case AJ_FUNDO: case AJ_VIDRO_OPAC: case AJ_VIDRO_FOSCO: case AJ_VIDRO_QUALIDADE:
    case AJ_AVANCADAS: case AJ_LOGO_APP: case AJ_ABERTURA:
    case AJ_ESMAECER: case AJ_BRILHO_PLAYER: case AJ_HDR_UI: case AJ_MANTER_VIDEO:
    case AJ_DESCANSO_ESTILO: case AJ_DESCANSO_FONTE:
      return AJPV_INTERFACE;
    case AJ_PERFIL_ATIVO: case AJ_REMEMBER_PROFILE: case AJ_AJUSTES_DO_PRINCIPAL: case AJ_SYNC: case AJ_SAIR: case AJ_LOGIN_CODIGO:
    case AJ_PERFIL_PESQ: case AJ_PERFIL_EDITAR: case AJ_PERFIL_INFANTIL: case AJ_ADDONS_LIGADO: case AJ_DEBRID_LIGADO: case AJ_ADDONS_PRINCIPAL: case AJ_PROVEDORES_ESCOPO: case AJ_ENQUETES:
    case AJ_AMIGOS_PERFIS:
    case AJ_CONQ_LIGADO: case AJ_CONQ_AVISO: case AJ_CONQ_DICAS: case AJ_SESSAO_SALA: case AJ_CEL_CONECTAR: case AJ_ARMAZENAMENTO: case AJ_GRAV_LUGAR: case AJ_CACHE_AUTO: case AJ_COPIA_AJUSTES: case AJ_COPIA_TRAZER: case AJ_TAILNET: case AJ_EQUIPAMENTOS:
      return AJPV_CONTA;
    case AJ_SALVOS_DEST: case AJ_TRAKT: case AJ_SIMKL: case AJ_DISCORD: case AJ_HIST_CONTA: case AJ_SOCIAL: case AJ_DIARIO_NUVEM:
      return AJPV_RASTREIO;
    case AJ_VERSAO_I: case AJ_ATUALIZAR: case AJ_UPDATE_NOTIFICATIONS: case AJ_ENVIAR_LOG: case AJ_GUIA: case AJ_FAROL: case AJ_FAROL_AVISOS:
    case AJ_FAROL_RECOMENDAR: case AJ_FAROL_APRENDEU: case AJ_FAROL_ZERAR: case AJ_FAROL_LLM_SO_ESTA_TV:
    case AJ_SENSE_SEGURAR_ILHA:
    case AJ_SENSE_BYOK_PROVEDOR: case AJ_SENSE_BYOK_CHAVE: case AJ_SENSE_BYOK_APAGAR:
    case AJ_NOVIDADES20: case AJ_DICASCONTROLE: case AJ_APOIAR:
    case AJ_ENVIO_AUTO: case AJ_VAITOCAR: case AJ_VER_REGISTRO: case AJ_LOG_REDE: case AJ_DIAGNOSTICS_QR:
#ifdef NV_ANDROID
    case AJ_BAIXAR_REGISTRO:
#endif
      return AJPV_ABOUT;
    case AJ_TMDB_LIGADO: case AJ_TMDB_IDIOMA: case AJ_TMDB_ARTE: case AJ_TMDB_POSTER:
    case AJ_TMDB_BASICO: case AJ_TMDB_FICHA: case AJ_TMDB_DATAS:
    case AJ_TMDB_ELENCO: case AJ_TMDB_PROD: case AJ_TMDB_REDES:
    case AJ_TMDB_EPS: case AJ_TMDB_TRAILERS: case AJ_TMDB_MAIS:
    case AJ_TMDB_COL: case AJ_TMDB_CW:
      return AJPV_TMDB;
    case AJ_MDB_LIGADO: case AJ_MDB_CHAVE: case AJ_MDB_TRAKT:
    case AJ_MDB_IMDB: case AJ_MDB_TMDB: case AJ_MDB_LETTER:
    case AJ_MDB_TOMATES: case AJ_MDB_AUDIENCIA: case AJ_MDB_META:
    case AJ_MDB_MAL:
    case AJ_NT_IMDB: case AJ_NT_TOMATES: case AJ_NT_AUDIENCIA: case AJ_NT_META:
    case AJ_NT_METAUSER: case AJ_NT_TRAKT: case AJ_NT_TMDB: case AJ_NT_LETTER:
    case AJ_NT_MAL: case AJ_NT_EBERT: case AJ_NT_SCORE: case AJ_NT_ORDEM: case AJ_NT_EP:
      return AJPV_MDB;
    case AJ_AMPLIAR_UI: case AJ_AMPLIACAO_ALGO: case AJ_AMPLIACAO_NITIDEZ: case AJ_RESOLUCAO: case AJ_GPU_EFEITOS:
    case AJ_QUALIDADE_IMG: case AJ_TEX_MB:
    case AJ_ESPACO:
      return AJPV_TV;
    case AJ_ADDONS: case AJ_PLUGINS: case AJ_STALKER_PORTAL: case AJ_STALKER_MAC:
    case AJ_STALKER_LIMPAR: case AJ_XTREAM_SERVIDOR: case AJ_XTREAM_USUARIO:
    case AJ_XTREAM_SENHA: case AJ_XTREAM_LIMPAR: case AJ_FANART_CHAVE:
    case AJ_SEEKR_CHAVE: case AJ_SEEKR_TESTAR:
    case AJ_OPENSEEK_SERVIDOR: case AJ_OPENSEEK_PAREAR: case AJ_OPENSEEK_ESTADO:
    case AJ_OPENSEEK_COMPART: case AJ_OPENSEEK_AJ_M30: case AJ_OPENSEEK_AJ_M5: case AJ_OPENSEEK_AJ_M1: case AJ_OPENSEEK_AJ_P1: case AJ_OPENSEEK_AJ_P5: case AJ_OPENSEEK_AJ_P30: case AJ_OPENSEEK_DESFAZER: case AJ_OPENSEEK_REJEITAR:
    case AJ_SELOS_PACOTE_ADD: case AJ_SELOS_PACOTE_REM:
    case AJ_URL_LISTA: case AJ_URL_M3U_ADD: case AJ_URL_XMLTV_ADD: case AJ_URL_REM:
    case AJ_XTREAM_CONEXOES: case AJ_XTREAM_CONTA: case AJ_GUIA_RECARREGAR: case AJ_M3U_URL: case AJ_M3U_EPG: case AJ_M3U_LIMPAR:
    case AJ_DIAGNOSTICO: case AJ_VELOCIDADE: case AJ_LIVETV_DIAG: case AJ_CALIBRAR:
    case AJ_P2P_URL: case AJ_P2P_TESTAR:
    case AJ_JF_SERVIDOR: case AJ_JF_ENTRAR: case AJ_JF_SAIR:
    case AJ_EM_SERVIDOR: case AJ_EM_ENTRAR: case AJ_EM_SAIR:
    case AJ_PX_ENTRAR: case AJ_PX_SERVIDOR: case AJ_PX_SAIR:
    case AJ_POSTER_INST: case AJ_POSTER_TOKEN: case AJ_POSTER_EXTRA:
    case AJ_POSTER_CHAVE: case AJ_POSTER_MODELO: case AJ_POSTER_TESTAR:
    case AJ_DEBRID_AD: case AJ_DEBRID_AD_TESTAR: case AJ_DEBRID_RD:
    case AJ_DEBRID_TB: case AJ_DEBRID_PM:
    case AJ_DEBRID_RD_TESTAR: case AJ_DEBRID_TB_TESTAR: case AJ_DEBRID_PM_TESTAR:
      return AJPV_ACAO;
    default:
      return (AjPreview)-1;
  }
}

// A folha da TV: declarada antes de quem desenha as modais (ajustes_folha.inc).
static void ajFolhaPergunta(int alerta, const char *pergunta, const char *texto, const char *de, const char *para,
                            const char *sim, const char *nao, int focoSim, PonteiroFn focar);
static void ajFolhaVinculo(const char *serv, const char *cod, const char *url, const char *falha, int espera);
static int ajFolhaVisivel(void);
static void ajFolhaAviso(const char *t);
#include "ajustes_ux_desenho.inc"
#include "ajustes_ux_perfil_desenho.inc"
#include "ajustes_r2_pin.inc"
#include "ajustes_tri_desenho.inc"
#include "ajustes_folha.inc"

static void byokQrLimpar(void) {
  qrVinDe[0] = 0;
}

static void byokEditorFechar(void) {
  if (stCampo == AJ_SENSE_BYOK_CHAVE) {
    stCampo = 0;
    teclado_esquecer();
  }
  byokEditorAberto = 0;
  byokEditorQrAtivo = 0;
  byokEditorFoco = 0;
  byokEditorMsg[0] = 0;
  qrVinDe[0] = 0;
  if (celular_fechar) celular_fechar();
  if (sensebyok_ipc_fechar) sensebyok_ipc_fechar();
}

static void byokEditorAbrir(void) {
  SenseByokProvedor p = sensebyok_provedor ? sensebyok_provedor() : (SenseByokProvedor)valor[AJ_SENSE_BYOK_PROVEDOR];
  if (p <= SENSE_BYOK_SERVIDOR || p >= SENSE_BYOK_N) return;
  if (perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo())) return;
  if (celular_fechar) celular_fechar();
  qrVinDe[0] = 0;
  byokEditorProv = p;
  byokEditorFoco = 0;
  byokEditorQrAtivo = 0;
  byokEditorMsg[0] = 0;
  byokEditorSessao = nv_perfil_sessao_ler();
  byokEditorAberto = 1;
  if (sensebyok_ipc_abrir) sensebyok_ipc_abrir();
}

static void byokExecutarAtalho(void) {
  byokEspelhar();
  if (!ajOpcaoDisponivel(AJ_SENSE_BYOK_PROVEDOR)) return;
  if (valor[AJ_SENSE_BYOK_PROVEDOR] == SENSE_BYOK_SERVIDOR) {
    focarOpcao(AJ_SENSE_BYOK_PROVEDOR);
  } else {
    focarOpcao(AJ_SENSE_BYOK_CHAVE);
    if (!inativa(AJ_SENSE_BYOK_CHAVE)) byokEditorAbrir();
  }
}

static const char *byokProvUrl(SenseByokProvedor p) {
  switch (p) {
    case SENSE_BYOK_GEMINI: return "https://aistudio.google.com/apikey";
    case SENSE_BYOK_OPENAI: return "https://platform.openai.com/api-keys";
    case SENSE_BYOK_CLAUDE: return "https://console.anthropic.com";
    case SENSE_BYOK_GROQ:   return "https://console.groq.com/keys";
    default:                return "https://aistudio.google.com/apikey";
  }
}

static void byokAcionarOpcao(int opc) {
  int qrOk = (celular_segredo_disponivel && celular_segredo_disponivel()) ? 1 : 0;
  if (!byokEditorAberto) return;
  if (opc == 0) {
    byokEditorMsg[0] = 0;
    stCampo = AJ_SENSE_BYOK_CHAVE;
    teclado_abrir_com(i18n(FT_SENSE_BYOK_CHAVE), i18n(FT_SENSE_BYOK_SO_NESTA_TV),
                      SENSE_BYOK_CHAVE_MAX, PST_ALFA_GEMINI, NULL);
    teclado_segredo(1);
    teclado_ocultar_contador(1);
    return;
  }
  if (opc == 1) {
    if (qrOk && celular_abrir_segredo && celular_abrir_segredo(i18n(FT_SENSE_BYOK_CHAVE))) {
      byokEditorQrAtivo = 1;
      byokEditorMsg[0] = 0;
      if (celular_url) qrVinTex(celular_url());
    } else {
      byokEditorQrAtivo = 0;
      snprintf(byokEditorMsg, sizeof byokEditorMsg, "%s", i18n(FT_SENSE_BYOK_QR_INDISPONIVEL));
    }
    return;
  }
  if (opc == 2) {
    const char *u = byokProvUrl(byokEditorProv);
    if (!strncmp(u, "https://", 8)) u += 8;
    snprintf(byokEditorMsg, sizeof byokEditorMsg, "%s", u);
  }
}

static void byokPontBotao(int btn, int b) {
  int qrOk = (celular_segredo_disponivel && celular_segredo_disponivel()) ? 1 : 0;
  (void)b;
  if (!byokEditorAberto) return;
  if (btn == 1 && !qrOk) return;
  if (btn >= 0 && btn <= 2) byokEditorFoco = btn;
}

static void byokPontAtivar(int btn, int b) {
  int qrOk = (celular_segredo_disponivel && celular_segredo_disponivel()) ? 1 : 0;
  (void)b;
  if (!byokEditorAberto) return;
  if (btn == 1 && !qrOk) return;
  if (btn >= 0 && btn <= 2) {
    byokEditorFoco = btn;
    byokAcionarOpcao(byokEditorFoco);
  }
}

static void byokPontFechar(int a, int b) {
  (void)a;
  (void)b;
  if (byokEditorAberto) byokEditorFechar();
}

static void byokEditorEvento(const SDL_Event *e) {
  SDL_Keycode k;
  int qrOk = (celular_segredo_disponivel && celular_segredo_disponivel()) ? 1 : 0;
  if (!e || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (guiaVoltar(k, e)) { byokEditorFechar(); return; }
  if (e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) return;
  if (byokEditorFoco == 1 && !qrOk) byokEditorFoco = 0;
  if (k == SDLK_LEFT || k == SDLK_UP) {
    if (byokEditorFoco == 2) byokEditorFoco = qrOk ? 1 : 0;
    else if (byokEditorFoco == 1) byokEditorFoco = 0;
    return;
  }
  if (k == SDLK_RIGHT || k == SDLK_DOWN) {
    if (byokEditorFoco == 0) byokEditorFoco = qrOk ? 1 : 2;
    else if (byokEditorFoco == 1) byokEditorFoco = 2;
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (byokEditorFoco == 1 && !qrOk) byokEditorFoco = 0;
    byokAcionarOpcao(byokEditorFoco);
  }
}

static void byokEditorDesenhar(void) {
  int qrOk = (celular_segredo_disponivel && celular_segredo_disponivel()) ? 1 : 0;
  // I09 (JbHzy): Pergunta de 840, margem de 48, acoes 40 abaixo do texto.
  int retrato = ajRetrato(), tv = layout_tv_ativo() && !retrato;
  float pad = tv ? MODAL21_PERGUNTA_PAD : 32.0f;
  float w = retrato ? (NV_VTELA_W - 80.0f) : MODAL21_PERGUNTA_W;
  const char *r0 = i18n(FT_SENSE_BYOK_TECLADO);
  const char *r1 = tv ? i18n("Enviar do celular") : i18n("Enviar pelo celular");
  const char *r2 = tv ? i18n("Obter chave") : i18n("Obter uma chave");
  float natW[3] = {
    modal21_botao_largura(r0, NULL),
    modal21_botao_largura(r1, NULL),
    modal21_botao_largura(r2, NULL)
  };
  float areaW = w - 2.0f * pad;
  float sum1Row = natW[0] + natW[1] + natW[2] + 2.0f * MODAL21_BOTAO_GAP;
  int modoBotoes = retrato ? 3 : (sum1Row > areaW ? 2 : 1);
  float extraBtnH = modoBotoes == 3 ? 2.0f * (MODAL21_BOTAO_H + MODAL21_BOTAO_GAP)
                  : modoBotoes == 2 ? (MODAL21_BOTAO_H + MODAL21_BOTAO_GAP) : 0.0f;
  float h = byokEditorQrAtivo ? 488.0f : (byokEditorMsg[0] ? 284.0f : 244.0f);
  if (retrato && byokEditorQrAtivo) h = 580.0f;
  if (tv) h = 285.0f + (byokEditorQrAtivo ? 242.0f : 0.0f) + (byokEditorMsg[0] ? 41.0f : 0.0f);
  h += extraBtnH;
  if (byokEditorFoco == 1 && !qrOk) byokEditorFoco = 0;
  GfxRect m = { (NV_VTELA_W - w) * 0.5f, (NV_VTELA_H - h) * 0.5f, w, h };
  ajCentraModal(&m);
  ponteiro_camada();
#ifdef NV_TOUCH_UI
  ajToqueCamada();
#endif
  modal21_desenhar_fundo((GfxRect){ 0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H }, m, (float)NV_R_ISLAND, 1.0f);
  ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, byokPontFechar, 0, 0);
  ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);

  float x = m.x + pad;
  char cab[160];
  snprintf(cab, sizeof cab, tv ? i18n("Chave da API %s") : i18n("Chave da API — %s"), byokProvNome(byokEditorProv));
  float y = modal21_cabecalho_relogio(m, pad, m.y + pad, cab, 1.0f);

  TxtLinha sub = txt_linha_corta(TXT_PAPEL_BODY_L, tv ? i18n("A chave fica só nesta TV e nunca vai para a sua conta.") : i18n(FT_SENSE_BYOK_SO_NESTA_TV),
                                 GFX_TOK_BYTES(NV_C_GLASS_FG), 255, areaW);
  txt_desenhar_alpha(sub, x, tv ? y + (MODAL21_LINHA - (float)sub.h) * 0.5f : y, GFX_TOK_A(NV_C_GLASS_FG_66));
  y += tv ? MODAL21_LINHA + 24.0f : (float)sub.h + 22.0f;

  if (byokEditorQrAtivo && celular_url && celular_url()[0]) {
    float qLado = retrato ? 180.0f : 200.0f;
    GfxRect tile = { x, y, qLado, qLado };
    float tx = retrato ? x : x + qLado + 24.0f;
    float ty = retrato ? y + qLado + 14.0f : y + 12.0f;
    qrVinTex(celular_url());
    gfx_cor(tile, (float)NV_R_CARD / qLado, GFX_TOK_RGB(NV_C_QR_PAPER), 1.0f);
    if (texQrVin) {
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ tile.x + 10.0f, tile.y + 10.0f, qLado - 20.0f, qLado - 20.0f },
               texQrVin, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, 1);
    }
    TxtLinha qrInfo = txt_linha_corta(TXT_PAPEL_BODY,
                                      i18n("Escaneie no celular para enviar sua chave."),
                                      GFX_TOK_BYTES(NV_C_GLASS_FG), 255, m.x + m.w - pad - tx);
    txt_desenhar_alpha(qrInfo, tx, ty, GFX_TOK_A(NV_C_GLASS_FG_88));
    y += qLado + 18.0f;
  }

  if (byokEditorMsg[0]) {
    TxtLinha ml = txt_linha_corta(TXT_PAPEL_BODY, byokEditorMsg,
                                  GFX_TOK_BYTES(NV_C_GLASS_FG), 255, areaW);
    txt_desenhar_alpha(ml, x, y, GFX_TOK_A(NV_C_GLASS_FG_88));
  }

  {
    GfxRect br[3];
    if (modoBotoes == 3) {
      float by0 = m.y + m.h - pad - 3.0f * MODAL21_BOTAO_H - 2.0f * MODAL21_BOTAO_GAP;
      for (int i = 0; i < 3; i++)
        br[i] = (GfxRect){ x, by0 + (float)i * (MODAL21_BOTAO_H + MODAL21_BOTAO_GAP), areaW, MODAL21_BOTAO_H };
    } else if (modoBotoes == 2) {
      float by0 = m.y + m.h - pad - 2.0f * MODAL21_BOTAO_H - MODAL21_BOTAO_GAP;
      float row0W[2] = { natW[0], natW[1] };
      modal21_botoes_dividir(areaW, 2, natW, row0W);
      br[0] = (GfxRect){ x, by0, row0W[0], MODAL21_BOTAO_H };
      br[1] = (GfxRect){ x + row0W[0] + MODAL21_BOTAO_GAP, by0, row0W[1], MODAL21_BOTAO_H };
      float w2 = fminf(areaW, fmaxf(natW[2], (areaW - MODAL21_BOTAO_GAP) * 0.5f));
      br[2] = (GfxRect){ x, by0 + MODAL21_BOTAO_H + MODAL21_BOTAO_GAP, w2, MODAL21_BOTAO_H };
    } else {
      float by = m.y + m.h - pad - MODAL21_BOTAO_H;
      float outW[3] = { natW[0], natW[1], natW[2] };
      modal21_botoes_dividir(areaW, 3, natW, outW);
      br[0] = (GfxRect){ x, by, outW[0], MODAL21_BOTAO_H };
      br[1] = (GfxRect){ x + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H };
      br[2] = (GfxRect){ br[1].x + outW[1] + MODAL21_BOTAO_GAP, by, outW[2], MODAL21_BOTAO_H };
    }
    const char *rots[3] = { r0, r1, r2 };
    for (int i = 0; i < 3; i++) {
      int hab = (i != 1) || qrOk;
      int foc = hab && (byokEditorFoco == i);
      int est = hab ? MODAL21_BTN_NORMAL : MODAL21_BTN_DESABILITADO;
      modal21_botao(br[i], rots[i], NULL, foc, est, 1.0f);
      if (hab) ponteiro_alvo(br[i].x, br[i].y, br[i].w, br[i].h, byokPontBotao, byokPontAtivar, i, 0);
    }
  }
}

#ifdef AJUSTES_TESTE
void teclado_teste_texto(const char *t);
void teclado_teste_foco(int f, int c);
static int ajQuadroAddons;   // captura: a tela de addons no lugar de Ajustes
static int ajQuadroPlugins;  // captura: a de plugins (foco + 1)
#endif
static void ajDesenharTudo(Uint32 agora);
// Own Settings scale: the virtual canvas and the active drawing factor agree.
static int navigationCount;
void ajustes_desenhar(Uint32 agora) {
  navigationCount=0;
#ifdef NV_TOUCH_UI
  ajToqueCamada();
#endif
  AJ_ESCALA_INI();
  float opacity=gfx_opacidade_grupo;gfx_opacidade_grupo*=screenReveal;
  ajDesenharTudo(agora);gfx_opacidade_grupo=opacity;
  AJ_ESCALA_FIM();
}
static void ajDesenharTudo(Uint32 agora) {
  // A TELA E DONA DO PROPRIO FUNDO (Glass UI): a arte do titulo com o veu, e
  // as tres ilhas por cima. Ver ajustes_ux_desenho.inc.
#ifdef AJUSTES_TESTE
  if (ajQuadroAddons) { ajustes_desenhar_addons(ajQuadroAddons - 1); return; }
  if (ajQuadroPlugins) { AjPluginsVista v = { 0, ajQuadroPlugins - 1, 0, 0, "" }; ajustes_desenhar_plugins(&v); return; }
#endif
  montarTela();
  if (lkAtiva()) { ponteiro_camada(); tfSumir(&ajFolha); lkDesenhar(); return; }   // nada dos Ajustes por tras
  if (triBladeLayout() && guiaAberto && guiaVis > .99f) { ponteiro_camada(); guiaTvDesenhar(1); ajFolhaDesenhar(); return; }
  if (guiaAberto && !triBladeLayout()) { ponteiro_camada(); guiaDesenhar(); return; }
  int piso = triBladeLayout() && ajPisoPronto();   // com a folha aberta, a pagina de tras vem da copia
  if (piso) gfx_piso_desenhar();
  if (tourAberto && tourVis > .99f) { if (!piso) { ponteiro_camada(); tourDesenhar(); } if (triBladeLayout()) ajFolhaDesenhar(); return; }
  if (!piso) triDesenhar();
  // Tour enter/exit: the page fades and rises over v4 instead of cutting.
  if (tourVis > .01f && !piso) { if (tourAberto) ponteiro_camada(); tourDesenhar(); }
  if (guiaVis > .01f) { if (guiaAberto) ponteiro_camada(); guiaTvDesenhar(guiaVis); }

  // A folha de fileiras cobre a lista; o vinculo cobre as duas, porque ele e a
  // unica coisa aqui com prazo (o codigo do dispositivo expira).
  // A folha de fileiras fica em 1080p em qualquer "Tamanho da interface": e
  // uma tabela de quatro colunas com o painel de previa ao lado, desenhada
  // para a largura inteira; na tela virtual de 150% (1280) as colunas se
  // atropelam. Ela ja ocupa a tela toda em 100%.
  // Ponteiro (#99): a folha de fileiras tem o teclado; sem alvo proprio, o
  // clique e o OK (ponteiro.h, CAMADAS) — a rail de tras nao pode engoli-lo.
  if (filAberta && triBladeLayout()) ajFolhaPedir(AF_FILEIRAS, 0);
  else if (filAberta) { ponteiro_camada();
#ifdef NV_TOUCH_UI
    ajToqueCamada();
#endif
    ESCALA_REAL_INI(); desenhaFileiras(); ESCALA_REAL_FIM(); }
  if (perguntaSair()) {
    ajFolhaPergunta(0, "Sair da conta nesta TV?", "Apaga daqui a sessão, os add-ons e o progresso guardado.",
                    "Conectado", "Desconectado", "Sair da conta", "Continuar conectado", sairConfirmar, sairFoco);
    if (sync_servidor_fora()) ajFolhaAviso("O servidor da conta está fora do ar. Talvez você não consiga entrar de novo agora.");
  }
  if (riscoFolha) desenhaRiscoFolha();
  if (pfTela && triBladeLayout()) afPerfilPedir();
  else if (pfTela) pfDesenhar();
  else pfFaixaEdicao();
  if (triBladeLayout()) {
    ffFechando = 0;
    if (frAberta) ajFolhaPedir(frAberta == 6 ? AF_FILTROS : frAberta <= 2 ? AF_PERMITIDOS : AF_ORDEM, 0);
    if (capFolha) ajFolhaPedir(AF_PERMITIDOS, 0);
    if (hcAberta) ajFolhaPedir(AF_HEROCAT, 0);
    if (afCt.passo) ajFolhaPedir(AF_CONTAS, afCt.passo);
  } else if (frAberta == 7) desenhaFolhaOrdem();
  else if (frAberta == 6 || (!frAberta && ffFechando)) desenhaFolhaFiltros();
  else if (frAberta >= 4) desenhaFolhaFalha();
  else if (frAberta == 3) desenhaFolhaOrdem();
  else if (frAberta) desenhaFolhaPermitidos();
  if (capFolha && !triBladeLayout()) desenhaFolhaCapitulos();
  if (debFolhaOp && !triBladeLayout()) desenhaFolhaDebrid();
  if (hcAberta && !triBladeLayout()) desenhaFolhaHeroCat();

  // Por cima de tudo: enquanto um vinculo esta em andamento, ele e a pergunta
  // da tela.
  { TraEstado ta = traktauth_estado();
    SmkEstado sa = simklauth_estado();
#ifdef AJUSTES_TESTE
    if (ajVinculoTeste) desenhaVinculo("Trakt", "8F3K2QPA", "https://trakt.tv/activate", NULL, 1); else
#endif
    if (!traktauth_aguardando() && (ta == TRA_PEDINDO || ta == TRA_AGUARDANDO || ta == TRA_ERRO))
      desenhaVinculo("Trakt", traktauth_codigo(), traktauth_url(),
                     traktauth_erro(), ta == TRA_AGUARDANDO);
    else if (sa == SMK_PEDINDO || sa == SMK_AGUARDANDO || sa == SMK_ERRO)
      desenhaVinculo("Simkl", simklauth_codigo(), simklauth_url(),
                     simklauth_erro(), sa == SMK_AGUARDANDO);
    else { DisEstado da = discord_estado();
      if (da == DIS_PEDINDO || da == DIS_AGUARDANDO || da == DIS_ERRO)
        desenhaVinculo("Discord", discord_codigo(), discord_url(),
                       discord_erro(), da == DIS_AGUARDANDO);
      else if (srvVinculoDesenhar()) {} } }

  // A modal de digitacao e a ultima: ela e sempre a pergunta mais recente da
  // tela, e tem de ficar por cima ate do cartao de vinculo.
  if (apoioAberto) { if (triBladeLayout()) ajFolhaPedir(AF_APOIO, 0); else apoioDesenhar(); }
  if (byokEditorAberto && !triBladeLayout()) byokEditorDesenhar();
  if (triBladeLayout()) ajFolhaDesenhar(); else tfSumir(&ajFolha);
  if (eqModalAberta()) { ponteiro_camada(); eqModalDesenhar(); }
  if (teclado_aberto() && !teclado_folha()) teclado_desenhar(agora);
}

// A FOLHA DA CONTA NOVA DE TV FORA DOS AJUSTES (o Começar): a mesma folha, o
// mesmo rascunho, a mesma gravacao e os mesmos teclados, sem a pagina atras.
int ajustes_contatv_abrir(void) {
  if (perfil_infantil_ativo() || iptv_contas(NULL, 0) >= IPTV_MAX_CONTAS) return 0;
  ajIptvLimparForm();
  stCampo = 0;
  afFora = 1;
  afCtPasso(CT_TIPO, 0);
  return 1;
}
#ifdef AJUSTES_TESTE
// A folha como esta na tela, em unidades da tela logica (tests/comecar_regras.c).
GfxRect ajustes_teste_folha(void) {
  GfxRect r = ajFolha.p5.curRect;
  float e = tfEscala(&ajFolha, tfCena(&ajFolha));
  if (!tfVisivel(&ajFolha)) return (GfxRect){ 0, 0, 0, 0 };
  return (GfxRect){ r.x * e, r.y * e, r.w * e, r.h * e };
}
#endif
int ajustes_contatv_aberta(void) { return afFora && (afCt.passo || tfVisivel(&ajFolha)); }
void ajustes_contatv_evento(const SDL_Event *e) {
  if (!afFora || !afCt.passo) return;
  afSujo = 1;
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = nv_tecla_voltar(e) ? SDLK_ESCAPE : e->key.keysym.sym;
  if (uxOk(k) && (e->key.repeat || ajFolhaAbrindo())) return;
  AJ_ESCALA_INI();
  afCtEvento(k);
  AJ_ESCALA_FIM();
}
void ajustes_contatv_atualizar(float dt, Uint32 agora) {
  if (!afFora) return;
  if (iptvForm.tipo && !nv_perfil_sessao_atual(iptvForm.sessao)) { ajIptvLimparForm(); stCampo = 0; teclado_esquecer(); }
  if (teclado_aberto()) teclado_atualizar(dt, agora);
  int r = afCt.passo ? teclado_resultado() : TECLADO_NADA;
  if (r != TECLADO_NADA) {
    size_t cap;
    char *rascunho = r == TECLADO_PRONTO && stCampo ? ajIptvRascunho(stCampo, &cap) : NULL;
    if (rascunho && !pfBloqueado()) snprintf(rascunho, cap, "%s", teclado_texto());
    teclado_esquecer();
    stCampo = 0;
    if (rascunho) afCtDigitado();
    afSujo = 1;
  }
  AJ_ESCALA_INI();
  tfAtualizar(&ajFolha, dt);
  afAtualizar(dt);
  AJ_ESCALA_FIM();
  if (!afCt.passo && !tfVisivel(&ajFolha)) afFora = 0;
}
void ajustes_contatv_desenhar(Uint32 agora) {
  if (!ajustes_contatv_aberta()) return;
  AJ_ESCALA_INI();
  if (afCt.passo) ajFolhaPedir(AF_CONTAS, afCt.passo);
  ajFolhaDesenhar();
  if (teclado_aberto() && !teclado_folha()) teclado_desenhar(agora);
  AJ_ESCALA_FIM();
}

float ajustes_ilha_x(void) { return aj2X0() * ajustes_tamanho_ajustes(); }
int ajustes_tv(void) { return triBladeLayout(); }
int ajustes_edicao_ativa(void) { return uxEditor != 0; }
int ajustes_relogio_cabe(void) {
  TraEstado ta = traktauth_estado();
  SmkEstado sa = simklauth_estado();
  if (ajFolhaVisivel() || registro_legal_aberto() || (triBladeLayout() && ((srvsetup_aberto() && !srvsetup_na_pagina()) || addonguia_aberto()))) return 0;
  if (psCenaTipo() && !teclado_aberto()) return 1;   // a cena mora na pagina: a capsula continua
  if (teclado_aberto() || (ajModalAberto() && !filAberta && !pgAcoesNoInsp())) return 0;
  if (!traktauth_aguardando() && (ta == TRA_PEDINDO || ta == TRA_AGUARDANDO || ta == TRA_ERRO)) return 0;
  if (sa == SMK_PEDINDO || sa == SMK_AGUARDANDO || sa == SMK_ERRO) return 0;
  if (srvVinculoAtivo()) return 0;
  return 1;
}

int ajustes_relogio_navegavel(void) {
  DisEstado da = discord_estado();
  return ajustes_relogio_cabe() && !filAberta && !frAberta && !capFolha && !debFolhaOp && !uxEditor &&
         !guiaAberto && !tourAberto && !apoioAberto && !byokEditorAberto && !riscoFolha && !addonsui_folha_aberta() &&
         da != DIS_PEDINDO && da != DIS_AGUARDANDO && da != DIS_ERRO;
}

#ifdef AJUSTES_TESTE
int ajustes_teste_conexoes(void) {
  montarTela();
  xtream_definir_conexoes_modo(1);
  focarOpcao(AJ_XTREAM_CONEXOES); scrollY = velY = 0;
  return 1;
}
int ajustes_teste_focar_opcao(int op) {
  int i;
  montarTela();
  if (op < 0 || op >= AJ_N) return 0;
  for (i = 0; i < AJ_N_TELA; i++) {
    if (TELA[i].tipo != IT_OPC || TELA[i].op != op) continue;
    focarOpcao(op); scrollY = velY = 0.0f;
    return 1;
  }
  return 0;
}

// O id interno da opcao "Estilo de página" (P-01), para a captura do Fluxo 02
// nao copiar o enum privado.
int ajustes_teste_op_pagina_estilo(void) { return AJ_PAGINA_ESTILO; }
const char *ajustes_teste_rotulo_pt(int op) { return op >= 0 && op < AJ_N && OPCOES[op].rotulo ? OPCOES[op].rotulo : ""; }

// Inventario das previas: a i-esima opcao visivel da TELA (op, categoria,
// chave do disco e rotulo) e a cena dela desenhada sozinha num instante fixo.
int ajustes_teste_cena_item(int i, int *op, int *sec, const char **chave, const char **rot) {
  int k, n = 0;
  montarTela();
  for (k = 0; k < AJ_N_TELA; k++) {
    if (TELA[k].tipo != IT_OPC || TELA[k].op < 0 || TELA[k].op >= AJ_N) continue;
    if (n++ != i) continue;
    *op = TELA[k].op; *sec = secDoItem[k];
    *chave = CHAVE[*op] ? (CHAVE[*op][0] == '-' ? CHAVE[*op] + 1 : CHAVE[*op]) : "";
    *rot = rotuloOpcao(*op);
    return 1;
  }
  return 0;
}
void ajustes_teste_cena_desenhar(int op, float t, float x, float y, float w) {
  ajcTesteT = t;
  ajCenaGerada(uxSecaoDe(op), op, x, y, w);
  ajcTesteT = -1.0f;
}
// Every CENAS entry with its first, middle and last value (tests, contact sheets).
// Returns -1 past the end, 0 when the step repeats a value.
static PvEst testeCena2;
int ajustes_teste_cenas2(int i, int passo, char *nome, int nn) {
  int op, k, n, v;
  if (i < 0 || i >= (int)(sizeof CENAS / sizeof *CENAS)) return -1;
  op = CENAS[i].op;
  snprintf(nome, (size_t)nn, "%s", PECAS[CENAS[i].peca - 1].nome + 2);
  n = OPCOES[op].tipo == OP_ESCOLHA ? OPCOES[op].n : 0;
  v = n ? (passo == 0 ? 0 : passo == 1 ? n / 2 : n - 1) : OPCOES[op].min + (OPCOES[op].max - OPCOES[op].min) * passo / 2;
  if (n && ((passo == 1 && n < 3) || (passo == 2 && n < 2))) return 0;
  valor[op] = v;
  memset(&testeCena2, 0, sizeof testeCena2);
  for (k = 0; k < AJ_N_TELA; k++) if (TELA[k].tipo == IT_OPC && TELA[k].op == op) testeCena2.menu = (short)k;
  testeCena2.peca = CENAS[i].peca; testeCena2.op = op; testeCena2.opFoco = (short)op; testeCena2.H = PV_HP;
  return 1;
}
// O tour (frase NULL ou "") ou a resposta do Sense a uma frase, ja abertos.
void ajustes_teste_sense(const char *frase) {
  tourAbrir(); tourVis = 1; seReset(!frase || !frase[0] ? 0 : 1);
  if (frase && frase[0]) sePerguntar(frase);
}
// Folha de revisao: os desenhos de todos os valores, `n` por pagina, com opcao e valor embaixo.
int ajustes_teste_emblemas(int pag) {
  enum { COL = 8, LIN = 5 };
  int i, m = VALORES_EM[0].em - 1, t = m + (int)(sizeof VALORES_EM / sizeof *VALORES_EM), de = pag * COL * LIN;
  if (de >= t) return 0;
  emPreparar();
  for (i = 0; i < COL * LIN && de + i < t; i++) {
    float x = 20.0f + (float)(i % COL) * 237.0f, y = 14.0f + (float)(i / COL) * 212.0f;
    int k = de + i - m;   // antes dos valores, os emblemas dos menus
    TxtLinha a = txt_linha_corta_bruta(TXT_VOD_16M, k < 0 ? EMBLEMAS[de + i].nome : VALORES_EM[k].valor, 255, 255, 255, 255, 225.0f), b = txt_linha_corta_bruta(TXT_VOD_13M, k < 0 ? "menu" : VALORES_EM[k].op < 0 ? "*" : rotuloOpcao(VALORES_EM[k].op), 160, 160, 170, 255, 225.0f);
    emDesenhar(k < 0 ? de + i + 1 : VALORES_EM[k].em, (GfxRect){ x, y, 224.0f, 140.0f }, 24.0f, 1);
    txt_desenhar_alpha(a, x, y + 146.0f, 1); txt_desenhar_alpha(b, x, y + 170.0f, 1);
  }
  return 1;
}
void ajustes_teste_cena2_pintar(void) { pcPintar(&testeCena2); }
// Every inline choice for the contact sheet: opens item `i` with the focus `passo` steps down.
// -1 = past the end, 0 = not one; `y`, `h` = the open block on screen.
int ajustes_teste_escolha(int i, int passo, char *nome, int nn, float *y, float *h) {
  int op, k;
  SDL_Event e = { .type = SDL_KEYDOWN };
  montarTela(); valor[AJ_AVANCADAS] = 1;
  if (i >= AJ_N_TELA) return -1;
  if (TELA[i].tipo != IT_OPC || !visivel(i)) return 0;
  op = TELA[i].op;
  if (!ajOpcaoDisponivel(op) || inativa(op) || soLeitura(op)) return 0;
  if (uxEditor) uxCancelar();
  for (k = 0; k < 60; k++) ajustes_atualizar(1.0f / 60, 0);
  focarOpcao(op);
  if (focoOp != op || !r2PopupServe(op)) return 0;
  for (k = 0; k < 90; k++) ajustes_atualizar(1.0f / 60, 0);
  uxAbrirEditor(op);
  if (!r2PopupAberto()) return 0;
  e.key.keysym.sym = SDLK_DOWN;
  for (k = 0; k < 90; k++) ajustes_atualizar(1.0f / 60, 0);
  for (k = 0; k < passo; k++) ajustes_evento(&e);
  for (k = 0; k < 90; k++) ajustes_atualizar(1.0f / 60, 0);
  { GfxRect c[4]; r2Colunas(3, c); *y = c[2].y + R2_LN_INI + yDoItem(focoItem) - scrollY - r2EscolhaSobe(c[2].h - R2_LN_INI - 12.0f); *h = R2_LN_H + r2EscolhaAltura(); }
  snprintf(nome, (size_t)nn, "%s", rotuloOpcao(op));
  return 1;
}
// A cena no relogio de quem testa (t >= 0) em vez do SDL_GetTicks; -1 volta.
void ajustes_teste_cena_t(float t) { ajcTesteT = t; }
void ajustes_teste_tema(int tema, int vidro);
void ajustes_teste_ux_captura(int cenario) {
  memcpy(valor, valorPadrao, sizeof valor);
  ajustes_teste_vidro_env();   // o memcpy acima apagaria NUVIO_SHOT_VIDRO_*
  if (getenv("NUVIO_SHOT_TEMA") || getenv("NUVIO_SHOT_VIDRO"))   // idem NUVIO_SHOT_TEMA / _VIDRO
    ajustes_teste_tema(getenv("NUVIO_SHOT_TEMA") ? atoi(getenv("NUVIO_SHOT_TEMA")) : -1,
                       getenv("NUVIO_SHOT_VIDRO") && atoi(getenv("NUVIO_SHOT_VIDRO")));
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  uxCancelar(); uxAviso[0] = 0; uxRetornarOp = -1; tourAberto = 0;
  scrollY = velY = 0; paginaA = 1;
  focarSecao(0); focoIndice = 1;
  if (cenario == 1 || cenario == 2) focarOpcao(AJ_HOME_LAYOUT);
  if (cenario == 2) { uxAbrirEditor(AJ_HOME_LAYOUT); uxEvento(SDLK_DOWN); }
  if (cenario == 3) { focarOpcao(AJ_HERO_TRAILER_ESPERA); uxAbrirEditor(AJ_HERO_TRAILER_ESPERA); }
  if (cenario == 4 || cenario == 5) {
    valor[AJ_TEMA] = 1; valor[AJ_RELOGIO] = 1;
    uxListarDiferencas(); uxIndice = 1; focoIndice = 0; uxDifFoco = 0;
    if (cenario == 5) { uxAbrirEditor(AJ_TEMA); uxRodape = uxRestaurar = 1; }
  }
  if (cenario == 6) {   // NUVIO_SHOT_TEX_MB=<indice 0-6 de V_TEX_MB>
    if (getenv("NUVIO_SHOT_TEX_MB")) {
      valor[AJ_TEX_MB] = atoi(getenv("NUVIO_SHOT_TEX_MB"));
      tex_definir_orcamento_mb(ajustes_tex_mb());
    }
    focarOpcao(AJ_TEX_MB);
    if (getenv("NUVIO_SHOT_TEX_EDITOR")) uxAbrirEditor(AJ_TEX_MB);
  }
  if (cenario == 7) { focarOpcao(AJ_LARGURA_DP); uxAbrirEditor(AJ_LARGURA_DP); uxEvento(SDLK_DOWN); }
  if (cenario == 8) { focarSecao(0); uxIndice = 1; focoIndice = 1; uxChipAv = 1; }
  if (cenario == 9) { valor[AJ_IDIOMA] = IDIOMA_EN + 1; focarOpcao(AJ_HOME_LAYOUT); uxAbrirEditor(AJ_HOME_LAYOUT); }
  if (cenario >= 30 && cenario <= 36) {   // 2.1: ajustes por perfil
    static const char *const NOMES[3] = { "Henrique", "Ana", "Davi" };
    perfis_teste_definir(NOMES, NULL, 3, cenario == 35 ? 3 : 1);
    edPerfil = 0;
    pfEntrada();
    if (cenario == 35) { perfil_infantil_definir(3, 1); perfil_ajustes_travar(3, 1); pfEntrada(); pfVigiar(); }
    if (cenario == 30) { focoIndice = 1; uxIndice = 1; uxChipAv = 0; uxTopo = AJ2_T_PERFIL; }
    if (cenario == 31) { focarOpcao(AJ_VIDRO); focoIndice = 0; }
    if (cenario == 32) { focoIndice = 1; uxIndice = 1; uxTopo = AJ2_T_PERFIL; pfAbrir(); }
    if (cenario == 33) { focoIndice = 1; uxIndice = 1; uxTopo = AJ2_T_PERFIL; pfAbrir(); pfTela = PF_COPIAR; pfMarca[0] = 1; pfFoco = 2; }
    if (cenario == 34) { focoIndice = 1; uxIndice = 1; uxTopo = AJ2_T_PERFIL; pfAbrir(); pfTela = PF_EDITAR; pfPend = PA_EDITAR; pfFase = 3; pfAbrirPin("Crie o PIN de administrador", "De 4 a 8 números. Vale só nesta TV e protege os ajustes dos outros perfis."); }
    if (cenario == 36) { ajustes_edicao_iniciar(2); focarOpcao(AJ_VIDRO); focoIndice = 0; }
  }
  if (cenario == 40) {
    snprintf(debLocal[debIdx(AJ_DEBRID_RD)], sizeof debLocal[debIdx(AJ_DEBRID_RD)], "%s", "0123456789abcdef");
    debFolhaFechar();
    debFolhaAbrir(AJ_DEBRID_RD);
    debFolhaExecutar(0);
  }
  if (cenario == 41) {
    debFolhaFechar();
    valor[AJ_IDIOMA] = IDIOMA_ES + 1;
    debDefinir(AJ_DEBRID_RD, "0123456789abcdef");
    debDefinir(AJ_DEBRID_RD, "");
  }
  if (cenario == 21) focarOpcao(getenv("NUVIO_SHOT_TRAILER_AUDIO") ? AJ_TRAILER_AUDIO : AJ_FOCO_TRAILER);
  if (cenario == 22) { focarOpcao(AJ_FOCO_TRAILER); uxAbrirEditor(AJ_FOCO_TRAILER); }
  // Upscaling algorithm row (needs NUVIO_PANEL_SIZE=3840x2160): FSR 1 shows Sharpness.
  if (cenario == 23 || cenario == 24) { valor[AJ_AMPLIACAO_ALGO] = 3; focarOpcao(AJ_AMPLIACAO_ALGO); }
  // O tour "O que o Nuvio faz?": 25 abre, 26 com o foco em "Ver onde fica", 27 na segunda fileira.
  if (cenario >= 25 && cenario <= 27) { tourAbrir(); if (cenario == 26) { tourFoco = 1; tourBtn = 1; } if (cenario == 27) tourFoco = 6; }
  if (cenario == 24) uxAbrirEditor(AJ_AMPLIACAO_ALGO);
  // NUVIO_SHOT_TRAILER_VETO=1: captura da linha Ligada que nao vale (veto de
  // GPU): a ajuda tem de dizer por que, em vez de a linha parecer obedecida.
  if (cenario == 21 && getenv("NUVIO_SHOT_TRAILER_VETO")) {
    valor[AJ_HERO_TRAILER] = 0;
    ajustes_trailer_hero_vetar("Mali-450");
    focarOpcao(AJ_HERO_TRAILER);
  }
  if (cenario >= 10 && cenario < 21) { focarSecao(cenario - 10); focoIndice = 1; }
}

// O numero da opcao pela chave do disco/da conta ("idioma", "tmdb_language"): as
// capturas nao conhecem o enum, que mora aqui. -1 se nao existe.
int ajustes_teste_op_por_chave(const char *chave) {
  int i;
  for (i = 0; i < AJ_N; i++) if (CHAVE[i] && !strcmp(CHAVE[i], chave)) return i;
  return -1;
}
int ajustes_teste_op_atualizar(void) { return AJ_ATUALIZAR; }
int ajustes_teste_op_icone(int escolha) { valor[AJ_ICONE_APP] = escolha; return AJ_ICONE_APP; }
// O primeiro dos onze interruptores de "Notas no titulo" (consecutivos no enum).
int ajustes_teste_primeira_nota_titulo(void) { return AJ_NT_IMDB; }
int ajustes_teste_ordem_notas(void) { return AJ_NT_ORDEM; }

int ajustes_teste_familia_previa(int op) {
  return (int)familiaPreviaOpcao(op);
}

// As capturas do #202 escolhem tema e vidro sem arquivo de ajustes.
void ajustes_teste_tema(int tema, int vidro) {
  if (tema >= 0 && tema < AJ_N_TEMAS_OPC) valor[AJ_TEMA] = tema;
  valor[AJ_VIDRO] = vidro ? (layout_tv_ativo() ? 2 : 0) : 1;
}

// OS QUADROS DO MOCKUP (ajustes-mockup.html), um por id, para a captura lado
// a lado (tests/ajustes_shot.sh com NUVIO_AJ_QUADROS). Tema e vidro ficam os
// que a captura escolheu.
// Os quadros do mockup do Guia de uso (guia-mockup.html).
static int ajustesTesteGuia(const char *id) {
  static const struct { const char *id; int arte, idx, col; const char *ent; int daNov; } Q[] = {
    { "guia-capitulos", 13, GI_CAP0 + 1, GC_INDICE, NULL, 0 },
    { "guia-fontes", 15, GI_CAP0 + 3, GC_LISTA, "f-folha", 0 },
    { "guia-ilha", 0, GI_CAP0 + 5, GC_LISTA, "i-avisos", 0 },
    { "guia-fileiras", 2, GI_CAP0 + 1, GC_BOTOES, "h-fileiras", 0 },
    { "guia-legendas", 21, GI_CAP0 + 4, GC_LISTA, "l-ass", 0 },
    { "guia-novo", 7, GI_NOVO, GC_LISTA, "a-vidro", 0 },
    { "guia-vindo-do-whatsnew", 7, GI_CAP0, GC_LISTA, "c-guia", 1 },
    { "guia-busca", 21, GI_BUSCA, GC_INDICE, NULL, 0 },
  };
  int i, k;
  guiaFechar();
  if (!strcmp(id, "guia")) { ajArteFundoN = 12; focarOpcao(AJ_GUIA); return 1; }
  for (i = 0; i < (int)(sizeof Q / sizeof *Q); i++) {
    if (strcmp(id, Q[i].id)) continue;
    ajArteFundoN = Q[i].arte;
    focarOpcao(AJ_GUIA);
    guiaAbrir(Q[i].daNov);
    if (!guiaAberto) return 1;   // trava infantil: so o foco na linha (guiaAbrir recusou)
    gv.idx = Q[i].idx; gv.col = Q[i].col; gv.ent = -1; gv.botao = 0;
    if (Q[i].ent) for (k = 0; k < GUIA_NENT; k++) if (!strcmp(GUIA_ENT[k].id, Q[i].ent)) gv.ent = k;
    guiaRolar(); guiaRol = guiaRolAlvo;
    return 1;
  }
  return 0;
}
int ajustes_teste_quadro(const char *id) {
  int tema = valor[AJ_TEMA], vidro = valor[AJ_VIDRO];
  memcpy(valor, valorPadrao, sizeof valor);
  valor[AJ_TEMA] = tema; valor[AJ_VIDRO] = vidro;
  *player_leg_estilo()=*player_leg_estilo_padrao();ajLegendaEspelhar();
  ling_local_legenda2("");
  ajustes_teste_vidro_env();   // the defaults above would drop NUVIO_SHOT_VIDRO_FOSCO / _OPAC
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  // NUVIO_SHOT_IDIOMA=N (IDIOMA_*: 1 en, 4 ru, 6 de...): o quadro sai nesse idioma.
  if (getenv("NUVIO_SHOT_IDIOMA") && *getenv("NUVIO_SHOT_IDIOMA")) valor[AJ_IDIOMA] = atoi(getenv("NUVIO_SHOT_IDIOMA")) + 1;
  // NUVIO_SHOT_LAYOUT=2 (HOME_LAYOUT_*): the owner's Dinamica layout, whose menu
  // pill sits in the Settings corner (with NUVIO_SHOT_MENU in the capture).
  if (getenv("NUVIO_SHOT_LAYOUT") && *getenv("NUVIO_SHOT_LAYOUT")) valor[AJ_HOME_LAYOUT] = atoi(getenv("NUVIO_SHOT_LAYOUT"));
  // NUVIO_SHOT_AVANCADAS=1: opcoes avancadas a mostra (a pilula ligada no indice).
  if (getenv("NUVIO_SHOT_AVANCADAS")) valor[AJ_AVANCADAS] = 0;
  uxCancelar(); uxAviso[0] = 0; uxRetornarOp = -1; tourAberto = 0;
  memset(maisAberto, 0, sizeof maisAberto);
  scrollY = velY = 0; paginaA = 1;
  filAberta = 0; riscoFolha = 0; apoioAberto = 0; byokEditorFechar();
  focarSecao(0); focoIndice = 1;
  ajArteFundoN = 12; ajMemFixa = 0; ajQuadroAddons = 0; ajQuadroPlugins = 0; ajVinculoTeste = 0;
  if (teclado_aberto()) { SDL_Event e = { 0 }; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE; teclado_evento(&e); }
  aj2PoseFixa = 0;
  if (!strncmp(id, "tour", 4)) {
    triIniciar(); pfTela = 0; uxVeioBusca = 0;
    tourAbrir(); tourInicio = (long)time(NULL);
    if (!strcmp(id, "tour-more")) { tourFoco = 8; tourTopo = 2; tourRol = tourRolAlvo = 808; }
    if (!strcmp(id, "tour-last")) { tourFoco = TOUR_N - 1; tourMirar(); tourRol = tourRolAlvo; }
    if (!strcmp(id, "tour-where")) { tourVis = 1; tourOnde(2); tourAtualizar(0); }   // exit from a settled page
    if (!strcmp(id, "tour-edit")) { tourVis = 1; tourLigar(2); tourAtualizar(0); }
    return 1;
  }
  if (!strncmp(id, "tri-", 4)) {   // 2.1: as tres ilhas (docs/reviews/ajustes-fable)
    static const char *const nomes[] = { "Marina" };
    perfis_teste_definir(nomes, NULL, 1, 1);
    triIniciar(); pfTela = 0; uxVeioBusca = 0; valor[AJ_AVANCADAS] = 1;
    valor[AJ_TEMA] = getenv("NUVIO_SHOT_TEMA") && *getenv("NUVIO_SHOT_TEMA") ? atoi(getenv("NUVIO_SHOT_TEMA")) : 6;   // a captura escolhe o tema; o quadro do mockup e Rosa
    valor[AJ_IDIOMA] = 0; idiomaEfetivo = IDIOMA_PT; valor[AJ_HOME_LAYOUT] = 1;
    valor[AJ_QUALIDADE] = 1;   // uma linha "diferente do padrao"
    if (!strcmp(id, "tri-indice")) { }
    else if (!strcmp(id, "tri-chips")) { triIlha = TRI_CHIPS; triChip = TRI_C_DIF; }
    else if (!strcmp(id, "tri-secao")) { triEntrar(0); }
    else if (!strcmp(id, "tri-opcao")) { focarOpcao(AJ_FONTE_PRIORIDADE); }
    else if (!strcmp(id, "tri-usb")) { focarOpcao(AJ_ARMAZENAMENTO); }
    else if (!strcmp(id, "tri-mais")) { maisAberto[0] = 1; focarOpcao(AJ_DTS_AC3); }
    else if (!strcmp(id, "tri-editor")) { focarOpcao(AJ_AUD_LINGUA); uxAbrirEditor(AJ_AUD_LINGUA); }
    else if (!strcmp(id, "tri-video-row")) { focarOpcao(AJ_TELA_ABERTURA); }
    else if (!strcmp(id, "tri-video-editor")) { focarOpcao(AJ_TELA_ABERTURA); uxAbrirEditor(AJ_TELA_ABERTURA); }
    else if (!strcmp(id, "tri-numero")) { focarOpcao(AJ_LEG1_TAMANHO); uxAbrirEditor(AJ_LEG1_TAMANHO); }
    else if (!strcmp(id, "tri-cor")) { focarOpcao(AJ_TEMA); uxAbrirEditor(AJ_TEMA); uxPendente = 3; }
    else if (!strcmp(id, "tri-presets")) { triUtilAbrir(TRI_U_PRESETS); }
    else if (!strcmp(id, "tri-revisao")) { triPresetPreparar(2); triUtilAbrir(TRI_U_REVISAO); triUtilVolta = TRI_U_PRESETS; }
    else if (!strcmp(id, "tri-diferentes")) { triUtilAbrir(TRI_U_DIF); }
    else if (!strcmp(id, "tri-parental")) { perfil_regras_amostra(); triSecFoco = nSecoes; triEntrar(nSecoes); triLinha = TRI_P_TEMPO; }
    else if (!strcmp(id, "tri-solido")) { valor[AJ_VIDRO] = 1; triEntrar(0); }
    else if (!strcmp(id, "tri-lista")) { valor[AJ_LAYOUT_AJUSTES] = 1; triEntrar(5); }
    else return 0;
    return 1;
  }
  if (!strncmp(id, "r2-", 3)) {   // Fluxo 08 rodada 2: "r2-<teclas>" a partir das secoes, no vidro
    const char *t;
    if (!ajustes_teste_quadro("bl-frost-indice")) return 0;
    if (getenv("NUVIO_SHOT_IDIOMA")) valor[AJ_IDIOMA] = atoi(getenv("NUVIO_SHOT_IDIOMA"));   // o indice de "Idioma do app"
    for (t = id + 3; *t; t++) {
      SDL_Event e = { 0 };
      e.type = SDL_KEYDOWN;
      e.key.keysym.sym = *t == 'u' ? SDLK_UP : *t == 'd' ? SDLK_DOWN : *t == 'l' ? SDLK_LEFT : *t == 'r' ? SDLK_RIGHT
                       : *t == 'o' ? SDLK_RETURN : *t == 'b' ? SDLK_ESCAPE : 0;
      if (e.key.keysym.sym) ajustes_evento(&e);
    }
    return 1;
  }
  if (!strncmp(id, "bl-", 3)) {   // 2.1 PALCO (mockup claude-c, aprovado 30/10)
    static const char *const nomes[] = { "Marina" };
    int rotCores = -1, rotDurante = -1, i;
    perfis_teste_definir(nomes, NULL, 1, 1);
    for (i = 0; i < AJ_N_TELA; i++)
      if (TELA[i].tipo == IT_ROT) {
        if (rotCores < 0 && !strcmp(TELA[i].titulo, "Cores e vidro")) rotCores = i;   // o 1.º (o de apresentacao)
        else if (!strcmp(TELA[i].titulo, "Painel e informações")) rotDurante = i;
      }
    triIniciar(); pfTela = 0; uxVeioBusca = 0; valor[AJ_AVANCADAS] = 1;
    valor[AJ_TEMA] = getenv("NUVIO_SHOT_TEMA") && *getenv("NUVIO_SHOT_TEMA") ? atoi(getenv("NUVIO_SHOT_TEMA")) : 6;   // a captura escolhe o tema; o quadro do mockup e Rosa
    if (!getenv("NUVIO_SHOT_IDIOMA")) { valor[AJ_IDIOMA] = 0; idiomaEfetivo = IDIOMA_PT; }   // long-title proof: de, ru...
    valor[AJ_HOME_LAYOUT] = 1;
    valor[AJ_QUALIDADE] = 1; uxCancelar();
    // Ligado (0), nao Automatico: o automatico da captura (sem GPU medida) fica sem vidro.
    // Fundo "Arte" como o mockup: o vidro precisa de algo por tras para aparecer.
    if (strstr(id, "frost")) { valor[AJ_VIDRO] = 0; valor[AJ_VIDRO_FOSCO] = 1; valor[AJ_FUNDO] = 0; }
    else if (strstr(id, "vidro")) { valor[AJ_VIDRO] = 0; valor[AJ_VIDRO_FOSCO] = 0; valor[AJ_FUNDO] = 0; }
    else if (strstr(id, "solido")) { valor[AJ_VIDRO] = 1; }
    if (!strcmp(id, "bl-indice") || strstr(id, "-indice")) { }   // bl-frost-indice etc.: o indice no vidro
    else if (!strcmp(id, "bl-secao")) { triEntrar(5); }
    else if (!strcmp(id, "bl-topico") || strstr(id, "solido") || strstr(id, "frost") || strstr(id, "vidro")) {
      triEntrar(5); if (rotCores >= 0) triSubEntrar(rotCores);
    }
    else if (!strcmp(id, "bl-paleta")) { triEntrar(5); if (rotCores >= 0) triSubEntrar(rotCores); focarOpcao(AJ_TEMA); uxAbrirEditor(AJ_TEMA); uxPendente = valor[AJ_TEMA]; }
    else if (!strcmp(id, "bl-chave")) { triEntrar(0); if (rotDurante >= 0) triSubEntrar(rotDurante); focarOpcao(AJ_PAUSA_COMENTARIOS); }
    else if (!strcmp(id, "bl-secao-longo")) {   // the focused topic row with the longest label
      triEntrar(0);
      for (i = secIni[0]; i < secFim(0); i++) if (TELA[i].tipo == IT_ROT && !strcmp(TELA[i].titulo, "Miniatura ao avançar")) focar(i);
    }
    else if (!strcmp(id, "bl-longo")) { triEntrar(0); if (rotDurante >= 0) triSubEntrar(rotDurante); focarOpcao(AJ_ESTAT_TAMANHO); }
    else return 0;
    return 1;
  }
  if (!strncmp(id, "v2-", 3)) {   // Ajustes v2 (ajustes-v2.html): os quadros do mockup
    valor[AJ_TEMA] = getenv("NUVIO_SHOT_TEMA") ? tema : 2;   // Oceano, como o mockup
    valor[AJ_LANDSCAPE] = 1;   // o mockup: "Pôsteres horizontais" desligado
    ajArteFundoN = 12;
    if (!strcmp(id, "v2-menu")) { focarSecao(0); uxIndice = 2; focoIndice = 1; }
    else if (!strncmp(id, "v2-menu-", 8) && id[8] >= '0' && id[8] <= '9') {   // index on category N
      int sN = atoi(id + 8);
      if (sN >= nSecoes) return 0;
      focarSecao(sN); uxIndice = 2 + sN; focoIndice = 1;
    }
    else if (!strncmp(id, "v2-sec-", 7) && id[7] >= '0' && id[7] <= '9') {   // category N opened, first row focused
      int sN = atoi(id + 7);
      if (sN >= nSecoes) return 0;
      focar(primeiroDaSecao(sN)); focoIndice = 0;
    }
    // 2.0.3: "v2-mais-N" = a linha "Mais opcoes" da categoria N em foco;
    // "v2-mais-aberto-N" = a mesma, aberta (as avancadas logo abaixo).
    else if (!strncmp(id, "v2-mais-", 8)) {
      int ab = !strncmp(id + 8, "aberto-", 7), sN = atoi(id + 8 + (ab ? 7 : 0));
      if (sN < 0 || sN >= nSecoes || maisItem[sN] < 0) return 0;
      maisAberto[sN] = ab;
      focar(maisItem[sN]); focoIndice = 0;
    }
    // "v2-topo-T" = o alvo T do alto da grade (0 Buscar ... 3 Painel/Lista, 4 Tour, 5 Resolver).
    else if (!strncmp(id, "v2-topo-", 8)) { focarSecao(0); focoIndice = 1; uxTopo = atoi(id + 8); }
    else if (!strcmp(id, "v2-menu-passando")) { ajArteFundoN = 13; focarSecao(1); uxIndice = 3; focoIndice = 1; }
    else if (!strcmp(id, "v2-aberto") || !strcmp(id, "v2-130")) focarOpcao(AJ_HOME_LAYOUT);
    else if (!strcmp(id, "v2-transicao")) {
      focarOpcao(AJ_HOME_LAYOUT);
      aj2PoseFixa = 1;
      aj2PoseTeste = (Aj2Pose){ 0.975f, -5.0f, 0.70f, 0.45f,  0.92f, 380.0f, AJ2_TOPO + 0.30f * (NV_VTELA_H - AJ2_TOPO - AJ2_MARGEM), 0.62f, 1.0f,
                                184.0f, 0.28f,  0.0f,  1.0f, 0.0f, 0.0f };
    }
    else if (!strcmp(id, "v2-editor")) { int k; focarOpcao(AJ_FIL_LIMITE); uxAbrirEditor(AJ_FIL_LIMITE); for (k = 0; k < 5; k++) uxEvento(SDLK_RIGHT); }
    else if (!strcmp(id, "v2-fundo-opcao")) { ajArteFundoN = 7; focarOpcao(AJ_FUNDO); uxAbrirEditor(AJ_FUNDO); uxPendente = 2; }
    else if (!strncmp(id, "v2-fundo-", 9)) {
      ajArteFundoN = 7;
      valor[AJ_FUNDO] = !strcmp(id, "v2-fundo-borrada") ? 1 : !strncmp(id, "v2-fundo-frost", 14) ? 2 : 0;
      if (!strcmp(id, "v2-fundo-frost-ambar")) valor[AJ_TEMA] = 5;
      focarOpcao(AJ_TEMA); uxAbrirEditor(AJ_TEMA);
    }
    else return 0;
    scrollY = velY = 0;
    return 1;
  }
  if (!strncmp(id, "op:", 3)) {   // qualquer opcao, pela chave do disco
    // "op:chave=N" grava o valor N antes de focar; "op:chave=N,outra=M" grava
    // tambem outras opcoes (a previa de uma depende das vizinhas).
    int op, k, primeira = -1;
    char lista[256], *par, *ctx = NULL;
    snprintf(lista, sizeof lista, "%s", id + 3);
    for (par = strtok_r(lista, ",", &ctx); par; par = strtok_r(NULL, ",", &ctx)) {
      char *ig = strchr(par, '=');
      if (ig) *ig = 0;
      for (op = -1, k = 0; k < AJ_N; k++) {
        const char *c = CHAVE[k];
        if (c && c[0] == '-') c++;
        if (c && !strcmp(c, par)) op = k;
      }
      if (op < 0 || !ajOpcaoDisponivel(op)) return 0;
      if (ig) valor[op] = atoi(ig + 1);
      if (primeira < 0) primeira = op;
    }
    if (primeira < 0) return 0;
    focarOpcao(primeira);
  }
  else if (!strcmp(id, "apoio-painel")) { ajArteFundoN = 12; focarOpcao(AJ_APOIAR); apoioAbrir(); }
  else if (!strncmp(id, "guia", 4)) { if (!ajustesTesteGuia(id)) return 0; }
  else if (!strcmp(id, "principal")) { focarOpcao(AJ_HOME_LAYOUT); }
  // 2.0 N1: logo e abertura. NUVIO_N1_LOGO / NUVIO_N1_ABERT escolhem o valor salvo.
  else if (!strncmp(id, "n1-", 3)) {
    if (getenv("NUVIO_N1_LOGO")) valor[AJ_LOGO_APP] = atoi(getenv("NUVIO_N1_LOGO"));
    if (getenv("NUVIO_N1_ABERT")) valor[AJ_ABERTURA] = atoi(getenv("NUVIO_N1_ABERT"));
    ajArteFundoN = 3;
    if (!strcmp(id, "n1-logo")) focarOpcao(AJ_LOGO_APP);
    else if (!strcmp(id, "n1-abertura")) focarOpcao(AJ_ABERTURA);
    else if (!strcmp(id, "n1-logo-seletor")) { focarOpcao(AJ_LOGO_APP); uxAbrirEditor(AJ_LOGO_APP); }
    else if (!strcmp(id, "n1-abertura-seletor")) { focarOpcao(AJ_ABERTURA); uxAbrirEditor(AJ_ABERTURA); }
    else return 0;
  }
  // O aviso "Ajuste salvo nesta TV." logo depois de mudar uma opcao (foto do
  // dono, 04/10: o aviso cobria a ultima linha).
  else if (!strcmp(id, "aviso")) { focarOpcao(AJ_TAMANHO_AJUSTES); uxNotificar("Ajuste salvo nesta TV."); }
  else if (!strcmp(id, "cartazes")) { ajArteFundoN = 13; valor[AJ_LARGURA_DP] = 128; focarOpcao(AJ_LARGURA_DP); }
  else if (!strcmp(id, "memoria")) { ajArteFundoN = 21; ajMemFixa = 1; focarOpcao(AJ_ESPACO); }
  else if (!strcmp(id, "cor")) { ajArteFundoN = 9; focarOpcao(AJ_TEMA); uxAbrirEditor(AJ_TEMA); }
  else if (!strcmp(id, "relogio")) { ajArteFundoN = 0; focarOpcao(AJ_RELOGIO); }
  else if (!strcmp(id, "reproducao")) { ajArteFundoN = 15; valor[AJ_QUALIDADE] = 1; focarOpcao(AJ_DV); }
  else if (!strcmp(id, "contas")) { ajArteFundoN = 13; focarOpcao(AJ_TRAKT); }
  else if (!strcmp(id, "teclado")) {
    SDL_Event e = { 0 };
    ajArteFundoN = 13; focarOpcao(AJ_FANART_CHAVE);
    e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
    eventoTela(&e);
    teclado_teste_texto("3f9a2c"); teclado_teste_foco(0, 2);
  }
  else if (!strcmp(id, "trakt")) { ajArteFundoN = 13; focarOpcao(AJ_TRAKT); ajVinculoTeste = 1; }
  else if (!strcmp(id, "editor-escolha")) { ajArteFundoN = 15; valor[AJ_QUALIDADE] = 1; focarOpcao(AJ_QUALIDADE); uxAbrirEditor(AJ_QUALIDADE); uxEvento(SDLK_DOWN); }
  else if (!strcmp(id, "editor-numero")) { focarOpcao(AJ_FIL_LIMITE); uxAbrirEditor(AJ_FIL_LIMITE); { int i; for (i = 0; i < 5; i++) uxEvento(SDLK_RIGHT); } }
  else if (!strcmp(id, "confirmacao")) { focarOpcao(AJ_FIL_LIMITE); uxAbrirEditor(AJ_FIL_LIMITE); uxPendente = 17; uxAvisoRisco = SEG_AVISO_FILEIRAS; uxConfirmar = 1; }
  else if (!strcmp(id, "fileiras") || !strcmp(id, "fileiras-fora")) {
    ajArteFundoN = 2;
    focarOpcao(AJ_FIL_ORDEM);
    fil_definir_tipo("com.linvo.cinemeta_movie_top", FIL_TIPO_DESTAQUE); filAberta = 1; filFoco = 3; filCampo = 2; filPegou = 0; filTopo = 0; filNaBarra = 0;
    filAba = !strcmp(id, "fileiras-fora"); filForaAgrupada = 1;
    if (getenv("NUVIO_SHOT_DADOS")) fil_normalizar();   // como o OK na linha faz, com o arquivo de verdade
    if (filAba) {   // o grupo do mockup: Akashi, AIOStreams e Xperience fora da Home
      int k;
      static const int FORA[4] = { 11, 13, 14, 15 };
      for (k = 0; k < 4; k++) if (k < fil_n() && fil_estado(FORA[k]) != FIL_FORA) fil_remover(FORA[k]);
      filMontarLista(); filFoco = 0;
      for (k = 0; k < filListaN; k++) if (filLista[k] == 7) filFoco = k;
    }
  }
  else if (!strcmp(id, "diferencas")) {
    ajArteFundoN = 3;
    valor[AJ_HOME_LAYOUT] = HOME_LAYOUT_DINAMICA; valor[AJ_ANIM] = 1; valor[AJ_LARGURA_DP] = 128;
    valor[AJ_QUALIDADE] = 1; valor[AJ_HERO_TRAILER] = 0;
    uxListarDiferencas(); uxIndice = 1; focoIndice = 0; uxDifFoco = 0;
  }
  // "addons-sync": a mesma tela com o foco no botao "Sincronizar addons" (#360).
  else if (!strcmp(id, "addons") || !strcmp(id, "addons-sync")) {
    static const char *const NOME[8] = { "Cinemeta", "AIOStreams", "Xperience", "TMDB", "Akashi", "MDBList", "OpenSubtitles v3", "Torrentio" };
    static const char *const REC[8] = { "\"catalog\",\"meta\"", "\"catalog\",\"stream\"", "\"catalog\"", "\"catalog\",\"meta\"",
                                        "\"catalog\"", "\"catalog\"", "\"subtitles\"", "\"stream\"" };
    int k;
    ajArteFundoN = 3;
    if (addons_n() == 0)
      for (k = 0; k < 8; k++) {
        char url[200], man[400];
        snprintf(url, sizeof url, "https://%s.exemplo.org/manifest.json", NOME[k][0] == 'O' ? "opensubtitles" : NOME[k]);
        addons_adicionar(NOME[k], url);
        snprintf(man, sizeof man, "{\"id\":\"x.%d\",\"name\":\"%s\",\"resources\":[%s],\"types\":[\"movie\",\"series\"]}", k, NOME[k], REC[k]);
        addons_manifesto_lido(k, man);
        if ((k == 4 || k == 7) && addons_ativo(k)) addons_alternar(k);
      }
    ajQuadroAddons = strcmp(id, "addons-sync") ? 2 : addons_n() + 1;
  }
  else if (!strcmp(id, "plugins")) { ajArteFundoN = 3; ajQuadroPlugins = 1; }
  else return 0;
  scrollY = velY = 0;
  return 1;
}

// A arte atras da tela nas capturas (o indice da amostra de deploy/app/art).
void ajustes_teste_arte(int n) { ajArteFundoN = n; }

void ajustes_teste_fonte_interface(int familia) {
  if (familia < TXT_FAMILIA_INTER || familia > TXT_FAMILIA_JETBRAINS) return;
  valor[AJ_FONTE_UI] = familia;
  txt_definir_fonte_interface((TxtFamilia)familia);
}
// #202: abre a folha de permitidos (1 add-ons, 2 plugins) com o foco na
// linha `foco` (0 = "Todos").
void ajustes_teste_permitidos(int qual, int foco) { frAberta = qual; frFoco = foco; }
// Chapters sheet: focus the row, optionally open the sheet and press OK there.
int ajustes_teste_capitulos(void) { return AJ_CAPITULOS; }
void ajustes_teste_capitulos_tecla(SDL_Keycode k) { if (k) { if (!capFolha) capFolhaAbrir(); capFolhaEvento(k); } }
int ajustes_teste_capitulos_valor(void) { return valor[AJ_CAPITULOS]; }
const char *ajustes_teste_capitulos_texto(void) { return textoValor(AJ_CAPITULOS); }
void ajustes_teste_herocat(const char *busca, int foco) {
  hcAbrir(); snprintf(hcBusca, sizeof hcBusca, "%s", busca ? busca : ""); hcMontar(); hcFoco = foco;
}
#endif

#ifdef NV_SHOT_HOOKS
// Capturas: muda uma opcao pela chave do ajustes.txt ("relogioPosLocal") sem
// gravar. 0 = nao achou.
int ajustes_shot_valor(const char *chave, int v) {
  int i;
  if (!strcmp(chave, "seekrChave")) { snprintf(seekrChave, sizeof seekrChave, "%s", v ? "captura" : ""); return 1; }
  for (i = 0; i < AJ_N; i++) {
    const char *c = CHAVE[i];
    if (c && c[0] == '-') c++;
    if (c && !strcmp(c, chave)) {
      valor[i] = v;
      if (i == AJ_CW_PROXIMO || i == AJ_TMDB_POSTER) publicarPreferenciasPerfil();
      if (i == AJ_INTRO_ENVIO) introEnvioPublicar();
      return 1;
    }
  }
  return 0;
}
#endif

static struct { GfxRect rect; PonteiroFn focus; int a,b,id; } navigation[512];
static int navigationFocus(void) {
  if(tourAberto)return 100000+tourFoco*2+tourBtn;
  if(frAberta==6)return 200000+(ffCategoria>=0?ffValorFoco:ffFoco);
  if(navigationBackFocus)return 50000;
  if(uxEditor)return 40000+uxPendente;
  if(triUtil)return 60000+triUtil*1000+(triUtil==TRI_U_DIF?uxDifFoco:triLinha)*10+triAcao;
  if(triIlha==TRI_CHIPS)return triChip;
  if(triIlha==TRI_SECOES)return 1000+triSecFoco;
  return 10000+focoItem;
}
#undef ponteiro_alvo
static void navigationTarget(float x,float y,float w,float h,PonteiroFn fn,PonteiroFn activate,int a,int b) {
  int id=-1;
  if(fn==triPontChip)id=a;
  else if(fn==triPontSecao)id=1000+a;
  else if(fn==ajPonteiroItem)id=10000+a;
  else if(fn==triPontUtilLinha)id=60000+triUtil*1000+a*10;
  else if(fn==ajPontDif)id=61000+a*10;
  else if(fn==triPontUtilAcao)id=60000+triUtil*1000+(triUtil==TRI_U_PRESETS?TRI_PRESET_N+ajPenSavedCount:triUtil==TRI_U_DIF?uxDifFoco:triLinha)*10+(triUtil==TRI_U_PRESETS?0:a);
  else if(fn==tourPontFoco)id=100000+a*2+b;
  else if(fn==ffPont)id=200000+a;
  if(id>=0&&navigationCount<512&&w>0&&h>0){
    // The two mode labels share one remote focus target.
    int duplicate=-1;for(int i=0;i<navigationCount;i++)if(navigation[i].id==id)duplicate=i;
    if(duplicate>=0){GfxRect *r=&navigation[duplicate].rect;r->w=fmaxf(r->x+r->w,x+w)-r->x;}
    else {navigation[navigationCount].rect=(GfxRect){x,y,w,h};navigation[navigationCount].focus=fn;navigation[navigationCount].a=a;navigation[navigationCount].b=b;navigation[navigationCount++].id=id;}
  }
  ponteiro_alvo(x,y,w,h,fn,activate,a,b);
}
#undef ponteiro_camada
static void navigationLayer(void){navigationCount=0;ponteiro_camada();}
#undef ponteiro_alvo_faixa
static void navigationRange(float x,float y,float w,float h,float top,float bottom,PonteiroFn fn,PonteiroFn activate,int a,int b){
  float low=fmaxf(y,top),high=fminf(y+h,bottom);
  if(high>low)navigationTarget(x,low,w,high-low,fn,activate,a,b);
}
static int navigationMove(SDL_Keycode key) {
  if(key!=SDLK_UP&&key!=SDLK_DOWN&&key!=SDLK_LEFT&&key!=SDLK_RIGHT)return 0;
  if(teclado_aberto()||guiaAberto||apoioAberto||byokEditorAberto||pfTela||uxEditor)return 0;
  // Na TV a pagina continua desenhada atras de "Ordenar e ativar fileiras": as setas sao da folha.
  if(filAberta&&triBladeLayout())return 0;
  GfxRect rects[512];int current=-1;
  for(int i=0;i<navigationCount;i++){rects[i]=navigation[i].rect;if(navigation[i].id==navigationFocus())current=i;}
  int next=focus_rect_nearest(rects,navigationCount,current,(key==SDLK_RIGHT)-(key==SDLK_LEFT),(key==SDLK_DOWN)-(key==SDLK_UP));
  if(next<0)return 0;
  if(next==current)return 0;
  navigation[next].focus(navigation[next].a,navigation[next].b);if(tourAberto)tourMirar();return 1;
}

// --- CENTRAL DE CONTROLE (central.h) -----------------------------------------
// A porta da central para trocar uma opcao sem abrir esta tela. A opcao e
// achada pela CHAVE do ajustes.txt (estavel entre versoes; o enum nao e). So
// escolhas curtas (2 a 6 valores) que existem na tela DESTE build; as que
// pedem a folha de risco (fileiras) ficam fora. A troca passa por
// definirValorDireto: a mesma gravacao e os mesmos efeitos do OK da tela.
int ajustes_rapido_op(const char *chave) {
  int i, op = -1, n;
  if (!chave || !chave[0]) return -1;
  if (!strcmp(chave, "corDestaque")) return AJ_RAPIDO_COR;
  for (i = 0; i < AJ_N; i++)
    if (CHAVE[i] && CHAVE[i][0] != '-' && !strcmp(CHAVE[i], chave)) { op = i; break; }
  if (op < 0 || !ajOpcaoDisponivel(op) || OPCOES[op].tipo != OP_ESCOLHA) return -1;
  if (op == AJ_FIL_LIMITE || op == AJ_ITENS_FILEIRA) return -1;
  n = nValores(op);
  if (n < 2 || n > 6) return -1;
  // A central respeita a mesma dependencia da tela: a "Tela ambiente ao
  // pausar" nao se troca com o painel de pausa desligado — na tela a linha
  // fica apagada, aqui o atalho some ate o overlay estar ligado.
  if (inativa(op)) return -1;
  for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) return op;
  return -1;
}
static int corTema(int i);
const char *ajustes_rapido_cor_atual_nome(void);
const char *ajustes_rapido_rotulo(int op) {
  if (op == AJ_RAPIDO_COR) return rotuloOpcao(AJ_TEMA);
  return op >= 0 && op < AJ_N ? rotuloOpcao(op) : "";
}
const char *ajustes_rapido_valor(int op) {
  if (op == AJ_RAPIDO_COR) return ajustes_rapido_cor_atual_nome();
  return op >= 0 && op < AJ_N ? textoValor(op) : "";
}
int ajustes_rapido_ligado(int op) {
  if (op == AJ_MODO_NOITE)
    return modonoite_capacidade() == MN_CAP_PROCESSA ? -1 : (valor[op] > 0 ? 1 : 0);
  return op >= 0 && op < AJ_N && ehInterruptor(op) ? lig(op) : -1;
}
int ajustes_rapido_passo(int op, int dir) {
  if (op == AJ_RAPIDO_COR) {   // sem seletor: o proximo dos dezoito
    int a = ajustes_rapido_cor_atual();
    return ajustes_rapido_cor_definir(((a < 0 ? 0 : a) + (dir < 0 ? 17 : 1)) % 18);
  }
  if (op < 0 || op >= AJ_N) return 0;
  { int r; ajOrigemDireto = AJLOG_CENTRAL; r = definirValorDireto(op, passoAdiante(op, dir < 0 ? -1 : 1)); ajOrigemDireto = AJLOG_AJUSTES; return r; }
}

// Interface language row outside Settings (onboarding): same write path as the OK there.
const char *ajustes_idioma_nome(void) { return textoValor(AJ_IDIOMA); }
int ajustes_idioma_passo(int dir) { return definirValorDireto(AJ_IDIOMA, passoAdiante(AJ_IDIOMA, dir < 0 ? -1 : 1)); }

// A COR DE DESTAQUE NA CENTRAL. O seletor da central mostra so os dezoito
// acentos fixos (a regua de Ajustes: nove claros, nove profundos); os
// dinamicos (Da arte, Textura...) pedem a tela de Ajustes. A troca passa por
// definirValorDireto, o mesmo caminho do OK da tela.
int ajustes_rapido_cor_n(void) { return 18; }
static int corTema(int i) { return i < 0 || i >= 18 ? 0 : i < 9 ? REGUA_CLAROS[i] : REGUA_PROFUNDOS[i - 9]; }
const char *ajustes_rapido_cor_nome(int i) { return V_TEMA[corTema(i)]; }
unsigned ajustes_rapido_cor(int i, float *r, float *g, float *b) {
  int t = corTema(i);
  corDeHex(TEMA_ACENTO[t].fill, r, g, b);
  return tintaAcentoFixo(t);
}
int ajustes_rapido_cor_atual(void) {
  int i, v = valor[AJ_TEMA];
  if (temaEmReserva()) return -1;
  for (i = 0; i < 18; i++) if (corTema(i) == v) return i;
  return -1;   // um dinamico: nenhum dos dezoito
}
int ajustes_rapido_cor_retrato(void) { return valor[AJ_TEMA]; }
const char *ajustes_rapido_cor_atual_nome(void) {
  int i = ajustes_rapido_cor_atual();
  if (temaEmReserva()) return V_TEMA[AJ_TEMA_SEGURO];
  return i >= 0 ? V_TEMA[corTema(i)] : V_TEMA[valor[AJ_TEMA] >= 0 && valor[AJ_TEMA] < AJ_N_TEMAS_OPC ? valor[AJ_TEMA] : 0];
}
static int definirTemaRapido(int tema) {
  int r; ajOrigemDireto = AJLOG_CENTRAL;
  r = definirValorDireto(AJ_TEMA, tema);
  ajOrigemDireto = AJLOG_AJUSTES;
  return r;
}
int ajustes_rapido_cor_definir(int i) {
  if (i < 0 || i >= 18) return 0;
  return definirTemaRapido(corTema(i));
}
int ajustes_rapido_cor_restaurar(int tema) {
  if (tema < 0 || tema > AJ_TEMA_SEGURO) return 0;
  return definirTemaRapido(tema);
}

// FAROL (#26): diferenca de ajustes por lista branca (farolajustes.h). A
// resolucao `chave` -> op e por strcmp na CHAVE[]: a tabela nao depende das
// posicoes do enum, que variam por #ifdef e por append-only. Entrada sem
// CHAVE nesta build (opcao de plataforma) e so pulada.
int ajustes_farol_diff(void (*cb)(const char *chave, int numero, const char *token, void *ctx), void *ctx) {
  int i, pares = 0;
  if (!cb) return 0;
  for (i = 0; i < (int)(sizeof FAROL_AJ_LISTA / sizeof *FAROL_AJ_LISTA); i++) {
    const FarolAjItem *it = &FAROL_AJ_LISTA[i];
    int op, v;
    for (op = 0; op < AJ_N; op++) if (CHAVE[op] && !strcmp(CHAVE[op], it->chave)) break;
    if (op == AJ_N) continue;
    v = valor[op];
    if (v == valorPadrao[op]) continue;
    if (it->tipo == FAROL_AJ_ENUM) {
      const char *tok = it->rot && v >= 0 && v < it->n ? it->rot[v] : "outro";
      cb(it->nome, v, tok, ctx);
    } else if (it->tipo == FAROL_AJ_NUM) {
      cb(it->nome, it->num && v >= 0 && v < it->n ? it->num[v] : v, NULL, ctx);
    } else {
      cb(it->nome, v == it->ligado ? 1 : 0, NULL, ctx);
    }
    pares++;
  }
  return pares;
}

static int ajSenseOpParaAj(AjSenseOp op, int *maxIdxOut) {
  if (op == AJ_SENSE_OP_FONTE_HDR) {
    if (maxIdxOut) *maxIdxOut = 2;
    return AJ_FONTE_HDR;
  }
  if (op == AJ_SENSE_OP_FONTE_PRIORIDADE) {
    if (maxIdxOut) *maxIdxOut = 3;
    return AJ_FONTE_PRIORIDADE;
  }
  return -1;
}

static int ajSenseGuardsOk(void) {
  if (!dirAjustes[0] || edPerfil || SEGURO) return 0;
  if (perfil_infantil_ativo() || perfil_ajustes_travados(perfis_ativo())) return 0;
  return 1;
}

uint64_t ajustes_sense_geracao(void) {
  return ajSenseGen;
}

const char *ajustes_sense_op_rotulo(AjSenseOp op) {
  int ajIdx = ajSenseOpParaAj(op, NULL);
  if (ajIdx < 0 || ajIdx >= AJ_N || !OPCOES[ajIdx].rotulo) return "";
  return OPCOES[ajIdx].rotulo;
}

const char *ajustes_sense_op_valor_nome(AjSenseOp op, int idx) {
  if (op == AJ_SENSE_OP_FONTE_HDR)
    return (idx >= 0 && idx < 3) ? V_FONTE_HDR[idx] : "";
  if (op == AJ_SENSE_OP_FONTE_PRIORIDADE)
    return (idx >= 0 && idx < 4) ? V_FONTE_PRIORIDADE[idx] : "";
  return "";
}

static int ajSenseTransacao(const AjSensePacote *p, int desfazer) {
  int cand[AJ_N];
  int i, j;
  if (!p || p->n <= 0 || p->n > AJ_SENSE_PACOTE_MAX || p->geracao == 0) return 0;
  if (!ajSenseGuardsOk()) return 0;

  for (i = 0; i < p->n; i++) {
    int maxIdx = -1;
    int ajIdx = ajSenseOpParaAj(p->itens[i].op, &maxIdx);
    if (ajIdx < 0 || !somenteDesteAparelho(ajIdx) || !ajOpcaoDisponivel(ajIdx)) return 0;
    if (p->itens[i].antes < 0 || p->itens[i].antes > maxIdx) return 0;
    if (p->itens[i].depois < 0 || p->itens[i].depois > maxIdx) return 0;
    if (p->itens[i].antes == p->itens[i].depois) return 0;
    for (j = 0; j < i; j++) {
      if (p->itens[j].op == p->itens[i].op) return 0;
    }
  }

  if (!desfazer && p->geracao != ajSenseGen) return -1;
  for (i = 0; i < p->n; i++) {
    int ajIdx = ajSenseOpParaAj(p->itens[i].op, NULL);
    int esperado = desfazer ? p->itens[i].depois : p->itens[i].antes;
    if (valor[ajIdx] != esperado) return -1;
  }

  memcpy(cand, valor, sizeof cand);
  for (i = 0; i < p->n; i++) {
    int ajIdx = ajSenseOpParaAj(p->itens[i].op, NULL);
    cand[ajIdx] = desfazer ? p->itens[i].antes : p->itens[i].depois;
  }
  if (!gravarArquivoVetor(cand)) return 0;

  memcpy(valor, cand, sizeof valor);
  for (i = 0; i < p->n; i++) {
    int ajIdx = ajSenseOpParaAj(p->itens[i].op, NULL);
    ajSenseMarca[ajIdx].ativo = !desfazer;
    ajSenseMarca[ajIdx].antes = p->itens[i].antes;
    ajSenseMarca[ajIdx].depois = p->itens[i].depois;
    ajSenseMarca[ajIdx].quando = time(NULL);
  }
  ajSenseGen++;
  dados_marcar_sujo(0);
  ajOrigem = AJLOG_AJUSTES;
  ajLogDiff();
  ajOrigem = 0;
  protegerLocais();
  return 1;
}

int ajustes_sense_aplicar(const AjSensePacote *p) {
  return ajSenseTransacao(p, 0);
}

int ajustes_sense_desfazer(const AjSensePacote *p) {
  return ajSenseTransacao(p, 1);
}

#ifdef AJUSTES_TESTE
void ajustes_teste_sense_falha_etapa(int etapa) { ajSenseFalhaEtapa = etapa; }
void ajustes_teste_sense_seguro(int ligado) { perfilSeguro = ligado ? 1 : 0; }
void ajustes_teste_sense_edperfil(int ativo) { edPerfil = ativo ? 1 : 0; }
#endif
