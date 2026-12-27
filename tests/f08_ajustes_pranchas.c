// Fluxo 08 · Ajustes contra as pranchas de 22/12: chega a cada tela pelas
// teclas (o caminho de quem usa), grava o PNG e mede o custo do quadro.
// So dados sinteticos, numa pasta temporaria.
//   f08_ajustes_pranchas <roteiro> <pasta-saida>
// Roteiro, uma ordem por linha:
//   novo                 volta ao indice, tudo parado
//   k UP DOWN OK VOLTAR  teclas
//   f 30                 30 quadros de 1/60 s
//   op chave             anda pelas teclas ate a opcao (chave do disco)
//   topico Nome          anda pelas teclas ate o topico
//   secao Nome           anda no indice ate a secao
//   val chave n          grava um valor direto (estado sintetico)
//   png nome             captura
//   perf nome n          n quadros medidos: retangulos, preenchimento, CPU
//   material 0|1         vidro ou solido
// Estados que so existem com servico de verdade: aqui, valores sinteticos.
#ifdef NV_ANDROID   // so para desenhar as linhas do Android no harness: o host nao existe aqui
#include <stdint.h>
void android_limpar_cache(void) {}
void android_baixar_registro(const char *a, const char *b, const char *c) { (void)a; (void)b; (void)c; }
int nv_android_cache_estimate(uint64_t *bytes, int refresh) { (void)refresh; *bytes = 48ull * 1024 * 1024; return 1; }
void extplayer_atualizar_apps(void) {}
int extplayer_n_apps(void) { return 0; }
const char *extplayer_app_pkg(int i) { (void)i; return ""; }
const char *extplayer_app_nome(int i) { (void)i; return ""; }
#endif
#include "../src/homekitapp.h"
#include "../src/openseek.h"
#include "../src/jellyfin.h"
#include "../src/plex.h"
#include "../src/debrid.h"
#include "../src/addons.h"
#include "../src/traktauth.h"
#include "../src/descoberta.h"
#include "../src/farolacao_addon.h"
static int fzPro, fzKit, fzOs, fzJf, fzTrakt, fzQuar;
static int fzDesisolar(const char *c) { (void)c; if (!fzQuar) return 0; fzQuar = 0; return 1; }
static int fzVinc;   // folha de vinculo: 1 Trakt, 2 Trakt vencido, 3 Simkl, 4 Simkl vencido, 5 Trakt pedindo
#include "../src/simklauth.h"
#include "../src/addonguia.h"
#include "../src/addonsui.h"
#include "../src/perfisessao.h"
#include "../src/pluginsui.h"
#include "../src/aiostreamsui.h"
#include "../src/importarfluxo.h"
#include "../src/farolacao_addon.h"
#include "../src/addonstats.h"
#include "../src/celbotao.h"
#include "../src/sync.h"
static int fzSincronizado;
#define sync_estado() (fzSincronizado ? SYNC_PRONTO : sync_estado())
#define sync_resumo_completo() (fzSincronizado || sync_resumo_completo())
void addonguia_shot_passo(float dt);
#define traktauth_estado() (fzVinc == 1 ? TRA_AGUARDANDO : fzVinc == 2 ? TRA_ERRO : fzVinc == 5 ? TRA_PEDINDO : fzTrakt ? TRA_LIGADO : traktauth_estado())
#define traktauth_codigo() (fzVinc == 1 ? "7F3C2A9B" : fzVinc ? "" : traktauth_codigo())
#define traktauth_url() (fzVinc ? "https://trakt.tv/activate" : traktauth_url())
#define traktauth_erro() (fzVinc == 2 ? "o código expirou" : traktauth_erro())
#define traktauth_restante_s(t) (fzVinc == 1 ? (*(t) = 600, 540) : traktauth_restante_s(t))
#define traktauth_cancelar() (fzVinc ? (void)(fzVinc = 0) : traktauth_cancelar())
#define traktauth_comecar() (fzVinc ? (void)(fzVinc = 1) : traktauth_comecar())
#define simklauth_estado() (fzVinc == 3 ? SMK_AGUARDANDO : fzVinc == 4 ? SMK_ERRO : simklauth_estado())
#define simklauth_codigo() (fzVinc == 3 ? "K4M2Q" : fzVinc ? "" : simklauth_codigo())
#define simklauth_url() (fzVinc ? "https://simkl.com/pin" : simklauth_url())
#define simklauth_erro() (fzVinc == 4 ? "o código expirou" : simklauth_erro())
#define simklauth_restante_s() (fzVinc == 3 ? 840 : simklauth_restante_s())
#define simklauth_cancelar() (fzVinc ? (void)(fzVinc = 0) : simklauth_cancelar())
#define simklauth_comecar() (fzVinc ? (void)(fzVinc = 3) : simklauth_comecar())
#define desc_ultimo_ok() (fzTrakt ? 1u : desc_ultimo_ok())
#define addons_n() (fzQuar ? 3 : addons_n())
#define addons_nome(i) (fzQuar ? ((const char *[]){ "Cinemeta", "Torrentio", "OpenSubtitles" })[(i) % 3] : addons_nome(i))
#define addons_isolado_s(i) (fzQuar && (i) == 1 ? 1800 : fzQuar ? 0 : addons_isolado_s(i))
#define addons_chave_estatistica(i, k) (fzQuar ? (snprintf(k, 32, "t%d", (i)), 1) : addons_chave_estatistica(i, k))
#define farolacao_addon_desfazer fzDesisolar
#define debrid_tb_plano() (fzPro ? 2 : debrid_tb_plano())
#define debrid_tb_disponivel() (fzPro ? 1 : debrid_tb_disponivel())
#define homekit_tem() (fzKit ? 1 : homekit_tem())
#define openseek_papel() (fzOs ? OS_PAPEL_CONVIDADO : openseek_papel())
#define openseek_pareado() (fzOs ? 1 : openseek_pareado())
#define jellyfin_conectado() (fzJf ? 1 : jellyfin_conectado())
#define emby_conectado() (fzJf ? 1 : emby_conectado())
#define plex_conectado() (fzJf ? 1 : plex_conectado())
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <time.h>
#include <SDL2/SDL_image.h>
void ponteiro_teste_relogio(Uint32 (*fn)(void));
extern int gfx_n_rect, gfx_n_text, gfx_n_outros;
extern double gfx_fill, gfx_fill_vis;
static SDL_Window *win;
static Uint32 relogio = 1000;
static const char *saida = ".";
static int erros;
static Uint32 agoraTeste(void) { return relogio; }
// Gerenciar add-ons e Plugins sao telas do app: abrem pelo pedido dos Ajustes e voltam a eles.
static int outraTela;
static void irTelas(void) {
  if (!outraTela && ajustes_pediu_addons()) { addonsui_abrir(); outraTela = 1; }
  if (!outraTela && ajustes_pediu_plugins()) { pluginsui_abrir(); outraTela = 2; }
  if (outraTela == 1 && addonsui_quer_sair()) { outraTela = 0; ajustes_voltar_de_lista(0); }
  if (outraTela == 2 && pluginsui_quer_sair()) { outraTela = 0; ajustes_voltar_de_lista(1); }
}
#undef addons_n
#undef addons_nome
#undef addons_isolado_s
#undef addons_chave_estatistica
#undef farolacao_addon_desfazer
// Quatro add-ons sinteticos, com o manifesto recebido e a memoria de resposta desta TV.
static void addonsCena(const char *q) {
  static const char *const N[4] = { "AIOStreams", "Cinemeta", "OpenSubtitles", "Torrentio" }, *const R[4] = { "stream", "catalog\",\"meta", "subtitles", "stream" };
  static AddonRemoto L[40];
  char j[400], k[32];
  int i, t, n = !strcmp(q, "vazio") ? 0 : !strcmp(q, "muitos") ? 40 : 4;
  memset(L, 0, sizeof L);
  addons_esquecer();
  for (i = 0; i < n; i++) { if (i < 4) snprintf(L[i].nome, 64, "%s", N[i]); else snprintf(L[i].nome, 64, "Add-on de exemplo %d", i + 1); snprintf(L[i].url, sizeof L[i].url, i ? "https://a%d.exemplo.app/manifest.json" : "https://aio.exemplo.app/manifest.json", i); L[i].ativo = 1; }
  if (n) addons_definir_lista(L, n);
  for (i = 0; i < n; i++) {
    snprintf(j, sizeof j, "{\"id\":\"org.exemplo.%d\",\"name\":\"%s\",\"version\":\"1.0.0\",\"resources\":[\"%s\"],\"types\":[\"movie\",\"series\"],\"catalogs\":[%s]}", i, L[i].nome, R[i % 4], i % 4 == 1 ? "{\"type\":\"movie\",\"id\":\"top\",\"name\":\"Populares\"}" : "");
    addons_manifesto_recebido(addons_base(i), addons_versao(), nv_perfil_sessao_ler(), j);
  }
  if (strcmp(q, "quar")) return;
  for (t = 0; t < 6; t++) { if (addons_chave_estatistica(0, k)) addonstats_registrar(k, 9400, 1); if (addons_chave_estatistica(1, k)) addonstats_registrar(k, 120, 1); }
  if (addons_chave_estatistica(3, k)) printf("DBG isolar %d\n", farolacao_addon_isolar(k));
}
// O .wgt nao tem "Digitar pelo celular": com -Wl,--wrap=celb_digitar_disponivel, `modos` finge isso tambem fora do teclado.
static int fzCel = -1;
#ifdef __APPLE__
#define __real_celb_digitar_disponivel celb_digitar_disponivel
#else
int __real_celb_digitar_disponivel(void) __attribute__((weak));
#endif
int __wrap_celb_digitar_disponivel(void) { return fzCel >= 0 ? fzCel : __real_celb_digitar_disponivel ? __real_celb_digitar_disponivel() : 0; }
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.key.keysym.sym = k; e.type = SDL_KEYDOWN;
  if (srvsetup_aberto()) { srvsetup_evento(&e); return; }
  if (addonguia_aberto()) { if (!(celb_evento(&e))) addonguia_evento(&e); return; }
  if (outraTela) { if (celb_evento(&e)) return; if (outraTela == 1) addonsui_evento(&e); else pluginsui_evento(&e); irTelas(); return; }
  if (!registro_evento(&e)) ajustes_evento(&e);
  irTelas(); if (outraTela) return;
  e.type = SDL_KEYUP; if (!registro_evento(&e)) ajustes_evento(&e);
}
// `inteiro` desenha todo quadro (medidas e transicoes); fora dele, para a
// captura andar no rasterizador de software, so um em cada oito e os finais.
static int inteiro;
static void quadros(int n) {
  while (n-- > 0) {
    SDL_PumpEvents(); txt_novo_quadro(); gfx_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    if (outraTela == 1) addonsui_atualizar(1.0f / 60, relogio); else if (outraTela == 2) pluginsui_atualizar(1.0f / 60, relogio); else ajustes_atualizar(1.0f / 60, relogio);
    irTelas(); celb_atualizar(1.0f / 60); srvsetup_atualizar(relogio); addonguia_atualizar(0); addonguia_shot_passo(1.0f / 60);
    if (inteiro || n < 5 || n % 8 == 0) {
      glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
      ponteiro_quadro(relogio);
      if (outraTela == 1) addonsui_desenhar(relogio); else if (outraTela == 2) pluginsui_desenhar(relogio); else ajustes_desenhar(relogio);
      if (srvsetup_aberto()) { ponteiro_camada(); srvsetup_desenhar(relogio); }
      if (addonguia_aberto()) { ponteiro_camada(); addonguia_desenhar(); }
      registro_desenhar();
      ponteiro_desenhar();
    }
    relogio += 16;
  }
}
static double cpuMs(clockid_t c) { struct timespec t; clock_gettime(c, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void perf(const char *nome, int n) {
  double r = 0, tx = 0, ou = 0, fi = 0, fv = 0, fp = 0, c0, m0, w0; int i;
  inteiro = 1;
  glFinish();
  c0 = cpuMs(CLOCK_PROCESS_CPUTIME_ID); m0 = cpuMs(CLOCK_THREAD_CPUTIME_ID); w0 = cpuMs(CLOCK_MONOTONIC);
  for (i = 0; i < n; i++) {
    quadros(1); glFinish();
    r += gfx_n_rect; tx += gfx_n_text; ou += gfx_n_outros; fi += gfx_fill; fv += gfx_fill_vis;
    if (gfx_fill > fp) fp = gfx_fill;
  }
  printf("PERF %-26s ret %6.1f txt %5.1f outros %5.1f fill %5.2f (pico %5.2f) vis %5.2f cpu_total %7.1f ms cpu_app %6.2f ms parede %7.1f ms\n",
         nome, r / n, tx / n, ou / n, fi / n, fp, fv / n, (cpuMs(CLOCK_PROCESS_CPUTIME_ID) - c0) / n,
         (cpuMs(CLOCK_THREAD_CPUTIME_ID) - m0) / n, (cpuMs(CLOCK_MONOTONIC) - w0) / n);
  inteiro = 0;
}
static void png(const char *nome) {
  unsigned char *px = malloc(1920 * 1080 * 4); char p[1024]; int y;
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, px + (size_t)(1079 - y) * 1920 * 4, 1920 * 4);
  for (y = 0; y < 1920 * 1080; y++) ((unsigned char *)s->pixels)[y * 4 + 3] = 255;
  snprintf(p, sizeof p, "%s/%s.png", saida, nome); IMG_SavePNG(s, p); SDL_FreeSurface(s); free(px);
}
static int opChave(const char *c) {
  int i, op = ajustes_teste_op_por_chave(c);
  if (op >= 0) return op;
  for (i = 0; i < AJ_N; i++) if (CHAVE[i] && (!strcmp(CHAVE[i], c) || (CHAVE[i][0] == '-' && !strcmp(CHAVE[i] + 1, c)))) return i;
  if (c[0] == '#') return atoi(c + 1);
  return -1;
}
void srvsetup_teste(const char *estado, int quem);
static void f08Novo(void) {
  outraTela = 0; sair = 0; screenReveal = 1; afBTxt[0] = 0;
  filAberta = filPegou = filNaBarra = filAba = filCampo = filFoco = frAberta = capFolha = hcAberta = 0; if (teclado_aberto()) { teclado_fechar_imediato(); quadros(2); } if (afCt.passo) { afCtPasso(0, 1); ajIptvLimparForm(); } guiaAberto = tourAberto = 0; pfFechar(); if (srvsetup_aberto()) { srvsetup_fechar(); quadros(40); } if (addonguia_aberto()) { addonguia_fechar(); quadros(4); }
  uxCancelar(); stCampo = 0; triIniciar(); focarSecao(0); triIniciar(); triIlha = TRI_SECOES; focoIndice = 1; triSecFoco = 0; quadros(30);
}
// Um valor pelo texto dele, como a prancha o escreve.
static void V(int op, const char *t) {
  int i, n = nValores(op); char b[200];
  for (i = 0; i < n; i++) { uxValorTexto(op, i, b, sizeof b); if (!strcmp(b, t)) { valor[op] = i; return; } }
  printf("DBG sem valor %s em %s (%d)\n", t, OPCOES[op].rotulo, n);
}
#define L1(op) (valor[op] = 0)
#define L0(op) (valor[op] = 1)
// O estado que a prancha 2.1 NNN mostra.
static void prepara(int n) {
  L1(AJ_DEBRID_LIGADO); L1(AJ_AVANCADAS);
  switch (n) {
    case 4: V(AJ_FONTE_TEXTO, "Do addon"); break;
    case 5: L1(AJ_FONTE_PRECARREGAR); break;
    case 10: case 11: L1(AJ_PROXIMO_AUTO); break;
    case 13: case 14: case 16: L1(AJ_SEEKR_LIGADO); valor[AJ_PREVIA_PROVEDOR] = 0; snprintf(seekrChave, sizeof seekrChave, "chave-de-teste"); fzOs = 0; break;
    case 15: L1(AJ_SEEKR_LIGADO); valor[AJ_PREVIA_PROVEDOR] = 1; fzOs = 1; break;
    case 17: L1(AJ_ANDROID_ESTEREO); break;
    case 18: L1(AJ_EXT_AUDIO); L1(AJ_EXT_AUDIO_COPIAS); break;
    case 19: L1(AJ_EXT_AUDIO); L1(AJ_EXT_AUDIO_COPIAS); L0(AJ_EXT_AUDIO_ORDEM); break;
    case 20: L1(AJ_EXT_AUDIO); L0(AJ_EXT_AUDIO_COPIAS); L1(AJ_EXT_AUDIO_ORDEM); break;
    case 21: L1(AJ_DV7); break;
    case 23: L1(AJ_RAM_OVERLAY); break;
    case 24: L1(AJ_P2P_LIGADO); break;
    case 27: L0(AJ_LEG_QUEIMAR); fzPro = 0; break;
    case 28: L1(AJ_LEG_QUEIMAR); fzPro = 1; break;
    case 29: L1(AJ_LEG_SYNC_AUDIO); L0(AJ_LEG_SYNC_AUDIO_MOVEL); break;
    case 30: L1(AJ_LEG_SYNC_AUDIO); L1(AJ_LEG_SYNC_AUDIO_MOVEL); break;
    case 33: case 34: V(AJ_LEG_LINGUA2, "Inglês"); break;
    case 38: case 39: L1(AJ_JF_LIGADO); fzJf = 1; break;
    case 40: case 41: case 42: case 43: case 44: {
      static int feito;
      int t = n == 43 ? IPTV_STALKER : n == 44 ? IPTV_M3U : IPTV_XTREAM, i; IptvConta c[8];
      if (!feito) { feito = 1; iptv_conta_adicionar(IPTV_XTREAM); iptv_conta_renomear("Casa"); iptv_conta_adicionar(IPTV_STALKER); iptv_conta_renomear("Portal 1"); iptv_conta_adicionar(IPTV_M3U); iptv_conta_renomear("Lista 1"); }
      for (i = 0; i < iptv_contas(c, 8); i++) if (c[i].tipo == t) iptv_conta_selecionar(i);
      break; }
    case 47: L1(AJ_GUIA_PREVIA_SOM); break;
    case 48: L1(AJ_ESPORTES_SEM_SPOILER); break;
    case 50: L1(AJ_DVR_SMB_ATIVO); break;
    case 57: fzKit = 1; break;
    case 58: L1(AJ_CW_BLUR_PROX); break;
    case 65: valor[AJ_VIDRO] = 0; V(AJ_TEMA, "Branco"); V(AJ_FUNDO, "Frost"); break;
    case 71: V(AJ_PAGINA_ESTILO, "Órbita"); L1(AJ_DET_BLUR_NAO_VISTOS); break;
    case 74: V(AJ_PAGINA_ESTILO, "Vitrine"); L1(AJ_DET_BLUR_NAO_VISTOS); break;
    case 75: case 77: V(AJ_PAGINA_ESTILO, "Órbita"); V(AJ_DET_PROG_TRILHA, "Barras"); L1(AJ_DET_BLUR_NAO_VISTOS); break;
    case 76: V(AJ_DET_PROG_TRILHA, "Trilha"); break;
    case 86: L1(AJ_HERO_ARTE_DIF); break;
    case 87: valor[AJ_POSTER_PROV] = PP_SPATIAL; break;
    case 88: L1(AJ_HERO_TRAILER); break;
    case 89: L1(AJ_HERO_TRAILER); L1(AJ_HERO_TRAILER_SOM); break;
    case 90: L1(AJ_REMEMBER_PROFILE); break;
    case 97: L1(AJ_TV_HOME); break;
    case 100: L1(AJ_FAROL_RECOMENDAR); break;
    case 103: L1(AJ_VAITOCAR); break;
    default: break;
  }
  telaMontada = 0; montarTela();
}
static int irSecao(int s) {
  int g = 40;
  while (triIlha != TRI_SECOES && g--) { tecla(SDLK_ESCAPE); quadros(30); if (sair) { sair = 0; break; } }
  g = 40;
  while (triSecFoco != s && g--) { tecla(triSecFoco < s ? SDLK_DOWN : SDLK_UP); quadros(1); }
  return triSecFoco == s;
}
static int linhaDe(int item) { int i; pgMontar(); for (i = 0; i < pgV.n; i++) if (pgV.l[i].item == item) return i; return -1; }
static int irLinha(int alvo) {   // anda para baixo ou para cima ate o item, na ordem da tela
  int g = 300, a, b;
  while (focoItem != alvo && g--) {
    int f = focoItem;
    a = linhaDe(f); b = linhaDe(alvo);
    if (b < 0) return 0;
    tecla(a < b ? SDLK_DOWN : SDLK_UP); quadros(1);
    if (focoItem == f && triIlha == TRI_LISTA) break;
  }
  return focoItem == alvo;
}
static int irItem(int i) {
  int dono = triDono(i), s = secDoItem[i];
  if (triIlha == TRI_LISTA && !triUtil && focoItem == i) return 1;
  if (!(triIlha == TRI_LISTA && !triUtil && secAtual == s && triSubmenu == dono)) {
    if (!irSecao(s)) return 0;
    quadros(20); tecla(SDLK_RETURN); quadros(40);
    if (dono >= 0) {
      if (!irLinha(dono)) return 0;
      tecla(SDLK_RETURN); quadros(40);
      if (triSubmenu != dono) return 0;
    }
  }
  return irLinha(i);
}
static void ordem(char *l) {
  char *cmd = strtok(l, " \t"), *a; int i;
  if (!cmd || cmd[0] == '#') return;
  if (!strcmp(cmd, "novo")) f08Novo();
  else if (!strcmp(cmd, "k")) while ((a = strtok(NULL, " "))) {
    SDL_Keycode k = !strcmp(a, "UP") ? SDLK_UP : !strcmp(a, "DOWN") ? SDLK_DOWN : !strcmp(a, "LEFT") ? SDLK_LEFT :
                    !strcmp(a, "RIGHT") ? SDLK_RIGHT : !strcmp(a, "OK") ? SDLK_RETURN : SDLK_ESCAPE;
    tecla(k); quadros(1);
  }
  else if (!strcmp(cmd, "estado")) printf("DBG ilha=%d sec=%d item=%d op=%d sub=%d vis=%d ed=%d util=%d\n", triIlha, secAtual, focoItem, focoOp, triSubmenu, focoItem >= 0 ? visivel(focoItem) : -1, uxEditor, triUtil);
  else if (!strcmp(cmd, "f")) quadros(atoi(strtok(NULL, " ")));
  else if (!strcmp(cmd, "secao")) {
    a = strtok(NULL, "");
    for (i = 0; i < nSecoes; i++) if (!strcmp(TELA[secIni[i]].titulo, a)) break;
    if (!irSecao(i)) { printf("ERRO secao %s\n", a); erros++; }
  } else if (!strcmp(cmd, "topico")) {
    a = strtok(NULL, "");
    for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_ROT && !strcmp(TELA[i].titulo, a)) break;
    if (i == AJ_N_TELA || !irItem(i)) { printf("ERRO topico %s\n", a); erros++; }
  } else if (!strcmp(cmd, "op")) {
    a = strtok(NULL, " "); { int op = opChave(a);
    for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) break;
    if (op < 0 || i == AJ_N_TELA || !irItem(i)) { printf("ERRO op %s (%d)\n", a, op); erros++; } }
  } else if (!strcmp(cmd, "val")) {
    a = strtok(NULL, " "); { int op = opChave(a); a = strtok(NULL, " "); if (op < 0) { printf("ERRO val\n"); erros++; } else { valor[op] = atoi(a); telaMontada = 0; montarTela(); } }
  } else if (!strcmp(cmd, "material")) { valor[AJ_VIDRO] = atoi(strtok(NULL, " ")) ? 1 : 0; ajustes_teste_vidro_env(); }
  else if (!strcmp(cmd, "avancado")) { valor[AJ_AVANCADAS] = atoi(strtok(NULL, " ")) ? 0 : 1; telaMontada = 0; montarTela(); }
  else if (!strcmp(cmd, "idioma")) { idiomaEfetivo = atoi(strtok(NULL, " ")); telaMontada = 0; montarTela(); }
  else if (!strcmp(cmd, "mouse")) {   // Magic Remote: o ponteiro anda ate x y
    SDL_Event e = {0}; int x = atoi(strtok(NULL, " ")), y = atoi(strtok(NULL, " ")), k;
    void (*fn)(const SDL_Event *) = outraTela == 1 ? addonsui_evento : outraTela == 2 ? pluginsui_evento : ajustes_evento;
    e.type = SDL_MOUSEMOTION; e.motion.y = y; e.motion.xrel = 4; e.motion.yrel = 4;
    for (quadros(26), k = 3; k >= 0; k--) { e.motion.x = x - 40 * k; ponteiro_evento(&e, fn); quadros(3); }
  }
  else if (!strcmp(cmd, "prepara")) prepara(atoi(strtok(NULL, " ")));
  else if (!strcmp(cmd, "ir")) {   // ir Rotulo: anda ate a opcao com esse rotulo (o da tela)
    a = strtok(NULL, "");
    for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && visivel(i) && (!strcmp(pgRotulo(TELA[i].op), a) || !strcmp(rotuloOpcao(TELA[i].op), a))) break;
    if (i == AJ_N_TELA || !irItem(i)) { printf("ERRO ir %s (%d)\n", a, i); erros++; }
  }
  else if (!strcmp(cmd, "sincronizado")) fzSincronizado = atoi(strtok(NULL, " "));
  else if (!strcmp(cmd, "trakt")) fzTrakt = atoi(strtok(NULL, " "));
  else if (!strcmp(cmd, "quarentena")) fzQuar = atoi(strtok(NULL, " "));
  else if (!strcmp(cmd, "debrid")) {   // debrid chave|ok|falha|roda|limpa, no Real-Debrid
    DebTesteSlot *sl = &debTesteSlot[DEBRID_RD]; a = strtok(NULL, " ");
    if (!strcmp(a, "chave")) debDefinir(AJ_DEBRID_RD, "TESTE0000000000000000000000000000000000000000009F3Q");
    else if (!strcmp(a, "limpa")) debDefinir(AJ_DEBRID_RD, "");
    else {
      sl->servico = DEBRID_RD; debrid_contexto_capturar(&sl->ctx); sl->sessao = sl->ctx.sessao;
      sl->escopo = valor[AJ_PROVEDORES_ESCOPO]; sl->chaveMarca = debChaveMarca(sl->ctx.chave[DEBRID_RD]);
      sl->ok = !strcmp(a, "ok"); snprintf(sl->data, sizeof sl->data, "%s", sl->ok ? "12/03/2027" : ""); snprintf(sl->msg, sizeof sl->msg, "%s", sl->ok ? "" : "sem resposta do servidor");
      atomic_store(&sl->est, !strcmp(a, "roda") ? 1 : 2);
    }
    pgSujo = 1;
  }
  else if (!strcmp(cmd, "sense")) {   // sense chave valor marca: 1 posto pelo Sense, 2 mudado depois
    int op = opChave(strtok(NULL, " ")), v = atoi(strtok(NULL, " ")), m = atoi(strtok(NULL, " "));
    ajSenseMarca[op].ativo = m > 0; ajSenseMarca[op].antes = valor[op]; valor[op] = v; ajSenseMarca[op].depois = m == 1 ? v : v + 1; ajSenseMarca[op].quando = time(NULL);
    telaMontada = 0; montarTela(); pgSujo = 1;
  }
  else if (!strcmp(cmd, "smb")) {   // smb ok|falha: servidor sintetico e o resultado do teste
    a = strtok(NULL, " ");
    ajDvrSmbDefinirCampo(0, "192.168.1.20"); ajDvrSmbDefinirCampo(1, "gravacoes"); ajDvrSmbDefinirCampo(2, "nuvio");
    valor[AJ_DVR_SMB_ATIVO] = 0;
    dvrSmbTesteOk = a && !strcmp(a, "ok");
    snprintf(dvrSmbTesteMsg, sizeof dvrSmbTesteMsg, "%s", dvrSmbTesteOk ? "Servidor SMB acessível em 192.168.1.20/gravacoes" : i18n("Falha ao testar conexão SMB"));
    telaMontada = 0; montarTela();
  }
  else if (!strcmp(cmd, "byok")) {
    sensebyok_definir_provedor(SENSE_BYOK_GEMINI); valor[AJ_SENSE_BYOK_PROVEDOR] = SENSE_BYOK_GEMINI;
    if (atoi(strtok(NULL, " "))) sensebyok_definir_chave(SENSE_BYOK_GEMINI, "AIzaTESTE0000000000000000000000000003fQ");
    telaMontada = 0; montarTela();
  }
  else if (!strcmp(cmd, "perfis")) {   // perfis sinteticos da prancha: Marina, Rui, José, Ana
    static const char *const N[] = { "Marina", "Rui", "José", "Ana" }; static const int P[] = { 0, 0, 0, 0 };
    void perfis_teste_definir(const char *const *, const int *, int, int);
    perfis_teste_definir(N, P, 4, 1);
  }
  else if (!strcmp(cmd, "fileiras")) {   // as da prancha P-13: 16 na Home, 24 fora
    static const char *const T[] = { "Continuar assistindo", "Spotlight no topo", "Em alta", "Minha lista", "Lançamentos", "Kit Cinemateca · Clássicos", "Trakt · Recomendados", "Séries populares", "Documentários", "Animação", "Ficção científica", "Cinema brasileiro", "Suspense", "Comédias", "Entre amigos", "Premiados" };
    static const int Y[] = { 0, FIL_TIPO_DESTAQUE, FIL_TIPO_CARTAZ, FIL_TIPO_CARTAZ, FIL_TIPO_LARGA, FIL_TIPO_CARTAZ, FIL_TIPO_CARTAZ };
    static const int M[] = { 1, 2, 1, 1, 1, 0, 1 };
    char c[64], t[64];
    a = strtok(NULL, " ");
    fil_definir_limite(a ? atoi(a) : 16);
    for (i = 0; i < 40; i++) {
      snprintf(c, sizeof c, i ? "teste.%s_movie_c%02d" : "continue_watching", i < 20 ? "cinemeta" : "aio", i);
      if (i < 16) snprintf(t, sizeof t, "%s", T[i]);
      if (i >= 16) snprintf(t, sizeof t, "%c Catálogo %d", 'A' + i % 20, i);
      fil_registrar(c, t, i ? i < 20 ? "Cinemeta" : "AIOMetadata" : "", i ? "Filmes" : "", 20);
      { int k; for (k = 0; k < fil_n(); k++) if (!strcmp(fil_chave(k), c)) { if (i < 7) { int g = 9; fil_definir_tipo(c, Y[i]); while (fil_linha_tam(k) != M[i] && g--) fil_ciclar_tam(k); } if (i >= 16) fil_remover(k); break; } }
    }
  }
  else if (!strcmp(cmd, "agdeb")) { extern void addonguia_folha_chegou(void), celular_teste_validade_s(int); a = strtok(NULL, " ");
    if (!strcmp(a, "abre")) { a = strtok(NULL, " "); ajAbrirPedido(opChave(a), 1); }
    else if (!strcmp(a, "chegou")) addonguia_folha_chegou();
    else if (!strcmp(a, "validade")) celular_teste_validade_s(atoi(strtok(NULL, " ")));
    else if (!strcmp(a, "dorme")) SDL_Delay(2500); }
  else if (!strcmp(cmd, "addons")) addonsCena(strtok(NULL, " "));
  else if (!strcmp(cmd, "importa")) { a = strtok(NULL, " "); i = atoi(strtok(NULL, " "));   // fonte (stremio|aiom) e estado de importarfluxo.h
    importarfluxo_teste(!strcmp(a, "stremio") ? IMPF_STREMIO : IMPF_AIOM, i, !strcmp(a, "stremio") ? "K7QX2M" : "", "https://link.stremio.com", 5, 18); }
  else if (!strcmp(cmd, "srv")) { a = strtok(NULL, " "); srvsetup_teste(a, atoi(strtok(NULL, " "))); }
  else if (!strcmp(cmd, "modos")) { int m[3]; void teclado_teste_modos(int, int, int);   // modos ime voz cel (-1 = o do aparelho)
    for (i = 0; i < 3; i++) { a = strtok(NULL, " "); m[i] = a ? atoi(a) : -1; }
    teclado_teste_modos(m[0], m[1], m[2]); fzCel = m[2]; }
  else if (!strcmp(cmd, "recebe")) { char c[512]; const char *celular_url(void);   // recebe texto: o celular envia pela pagina do QR
    a = strtok(NULL, "");
    snprintf(c, sizeof c, "curl -s -m 5 -o /dev/null -w 'DBG envio %%{http_code}\\n' --data-urlencode 't=%s' '%s'", a ? a : "", celular_url());
    fflush(stdout); if (system(c)) printf("ERRO recebe\n"); }
  else if (!strcmp(cmd, "adminok")) pfAdminOk = perfis_ativo();
  else if (!strcmp(cmd, "infantil")) { i = atoi(strtok(NULL, " ")); perfil_infantil_definir(i, 1); a = strtok(NULL, " "); if (a) perfil_ajustes_travar(i, atoi(a)); }
  else if (!strcmp(cmd, "vinculo")) fzVinc = atoi(strtok(NULL, " "));
  else if (!strcmp(cmd, "digita")) { SDL_Event e = {0}; a = strtok(NULL, ""); teclado_teste_texto(a ? a : ""); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; e.key.keysym.scancode = SDL_SCANCODE_RETURN; { void teclado_teste_concluir(void); teclado_teste_concluir(); } }
  else if (!strcmp(cmd, "escreve")) { a = strtok(NULL, ""); teclado_teste_texto(a ? a : ""); }   // texto no campo, sem concluir
  else if (!strcmp(cmd, "tecf06")) teclado_abrir_f06(atoi(strtok(NULL, " ")) ? "Descrição da lista" : "Buscar listas públicas", "Trakt e MDBList", 500, NULL, "Filmes curtos para sábado");
  else if (!strcmp(cmd, "preset")) { ajPenSavedLoad(); ajPenSavedSave(strtok(NULL, "")); }
  else if (!strcmp(cmd, "legal")) { a = strtok(NULL, ""); if (a) registro_aviso_legal_conta(a); else registro_legal_abrir(); }
  else if (!strcmp(cmd, "inteiro")) inteiro = atoi(strtok(NULL, " "));
  else if (!strcmp(cmd, "png")) png(strtok(NULL, " "));
  else if (!strcmp(cmd, "perf")) { a = strtok(NULL, " "); { char *n = strtok(NULL, " "); perf(a, n ? atoi(n) : 10); } }
  else if (!strcmp(cmd, "lista")) {   // inventario: item, opcao, chave, rotulo
    for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC) printf("OP %d %d %s | %s | vis %d%s\n", i, TELA[i].op, CHAVE[TELA[i].op] ? CHAVE[TELA[i].op] : "-", rotuloOpcao(TELA[i].op), visivel(i), !strncmp(ajudaOpcao(TELA[i].op), "Use as setas", 12) ? " GEN" : "");
      else printf("IT %d t%d %s vis %d\n", i, TELA[i].tipo, TELA[i].titulo ? TELA[i].titulo : "", visivel(i));
  }
  else if (!strcmp(cmd, "prancha")) {   // prancha 2.1 NNN: vai ate a opcao em foco nela
    int n = atoi(strtok(NULL, " ")), op = n > 0 && n < PG_N_PAGINAS ? PG_PAGINA[n].op : -1;
    char nome[16];
    if (triIlha != TRI_SECOES) { int g = 9; while (triIlha != TRI_SECOES && g--) { tecla(SDLK_ESCAPE); quadros(12); } }
    prepara(n);
    for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) break;
    if (op < 0 || i == AJ_N_TELA || !irItem(i)) { printf("ERRO prancha %d (op %d) %s vis %d disp %d av %d ina %d\n", n, op, op >= 0 && CHAVE[op] ? CHAVE[op] : "-", i < AJ_N_TELA && visivel(i), op >= 0 && ajOpcaoDisponivel(op), op >= 0 && uxAvancada(op), op >= 0 && inativa(op)); erros++; }
    else { quadros(45); snprintf(nome, sizeof nome, "%03d", n); png(nome); }
  }
#ifdef F08_EXTRA
  else if (f08Extra(cmd)) ;
#endif
  else { printf("ERRO ordem %s\n", cmd); erros++; }
}
int main(int argc, char **argv) {
  char dir[1024], l[512]; FILE *f;
  setvbuf(stdout, NULL, _IONBF, 0);
  assert(argc > 2); saida = argv[2];
  snprintf(dir, sizeof dir, "%s/nuvio-f08-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  win = SDL_CreateWindow("F08", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win)); SDL_GL_SetSwapInterval(0);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art"); ajustes_recursos("deploy/app/art"); badges_carregar("deploy/app/art"); aioui_arte("deploy/app/art");
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); player_dir(dir); fontefalha_dir(dir);
  ajustes_iniciar(); idiomaEfetivo = IDIOMA_PT; assert(gravar());
  layout_modo_definir(0); layout_tela_definir(1920, 1080);
  ponteiro_iniciar(); ponteiro_teste_relogio(agoraTeste);
  f08Novo();
  f = fopen(argv[1], "r"); assert(f);
  while (fgets(l, sizeof l, f)) { char *a = l, *b; l[strcspn(l, "\r\n")] = 0; for (; a; a = b) { b = strchr(a, ';'); if (b) *b++ = 0; ordem(a); } }
  fclose(f);
  printf("FIM erros=%d\n", erros);
  return erros ? 1 : 0;
}
