#include "addonsui.h"
#include "addonguia.h"
#include "addonmodo.h"
#include "aiostreamsui.h"
#include "idioma.h"
#include "descoberta.h"
#include "addons.h"
#include "farolacao_addon.h"
#include "gfx.h"
#include "text.h"
#include "layout.h"
#include "anim.h"
#include "sync.h"
#include "ajustes.h"
#include "ilha.h"
#include "sessao.h"
#include "fontefalha.h"
#include "streams.h"
#include <stdio.h>
#include <string.h>

#define LINHA_H   96.0f
#define LINHA_GAP  8.0f
#define LISTA_X   ajustes_conteudo_x()
#define LISTA_W  1120.0f
#define TOPO     (NV_MARGEM_Y + 118.0f)
#define BASE     (NV_TELA_H - NV_MARGEM_Y - 48.0f)
#define RAIO       0.13f

static int   foco, sair, pediuRelogio, rodapeCol;
static int   folhaAberta, folhaAddon, folhaFoco;
// 1 quando alguem ligou ou desligou algum addon nesta visita. Ver a nota em
// addonsui_quer_sair.
static int   mexeu;
static float scrollY;
static float animFoco[128];

static int clampAddons(void) {
  int n = addons_n();
  if (n < 0) n = 0;
  if (n > 128) n = 128;
  return n;
}

static void atZerar(void), atParar(void);
static int atTv(void), atQrAbrir(int a), atEvento(const SDL_Event *e);

void addonsui_abrir(void) {
  atZerar();
  foco = 0; rodapeCol = atTv() && clampAddons() == 0;   // vazio na TV: o foco nasce em Conectar ou importar
  folhaAberta = 0; folhaAddon = 0; folhaFoco = 0;
  sair = 0; pediuRelogio = 0; mexeu = 0; scrollY = 0.0f;
  memset(animFoco, 0, sizeof animFoco);
  addons_sondar_manifestos();
}

// NA SAIDA DA TELA, e nao a cada alteracao: refaz o ciclo uma unica vez.
int addonsui_quer_sair(void) {
  if (sair) atParar();
  if (sair && mexeu) { mexeu = 0; desc_tirar_fileiras_de_addons_ausentes(); desc_repetir(); }
  return sair;
}

int addonsui_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }

static void sincronizar(void) {
  if (!sessao_logada()) {
    ilha_avisar("sync-addons", ILHA_INFO, "aj_rotate-cw",
                i18n("Entre na conta Nuvio para sincronizar os addons."), 4000u, 0);
    return;
  }
  if (sync_manual_addons_rodando()) return;
  sync_manual_addons();
}

int addonsui_ao_vivo(void) { return 0; }
int addonsui_addon_ao_vivo(int i) {
  char chave[FONTEFALHA_CHAVE];
  if (i < 0 || i >= clampAddons()) return 0;
  fontefalha_addon_chave(addons_base(i), chave, sizeof chave);
  return fontefalha_addon_ao_vivo(chave);
}
static void alternarAoVivo(int i) {
  char chave[FONTEFALHA_CHAVE];
  if (i < 0 || i >= clampAddons()) return;
  fontefalha_addon_chave(addons_base(i), chave, sizeof chave);
  if (!fontefalha_addon_definir_ao_vivo(chave, !fontefalha_addon_ao_vivo(chave))) {
    ilha_avisar("addon-live", ILHA_INFO, "aj_puzzle",
                i18n("Não foi possível agora. Tente novamente."), 4000u, 0);
    return;
  }
  stream_filtro_atualizar();
}

static const char *rotaNome(AddonModo m) {
  switch (m) {
    case AM_P2P:    return "P2P";
    case AM_DEBRID: return "Debrid";
    case AM_DIRETO: return "Links diretos";
    default:        return "Automático";
  }
}

int addonsui_folha_acoes(AddonSheetAcao *out, int max) {
  static char modoApoio[96], saudeApoio[128];
  int k = 0, a = folhaAddon, n = clampAddons();
  if (!folhaAberta || !out || max <= 0 || a < 0 || a >= n) return 0;
  int ativo = addons_ativo(a);
  if (k < max) out[k++] = (AddonSheetAcao){
    ADDON_AC_ATIVAR,
    i18n(ativo ? "Desativar neste aparelho" : "Ativar neste aparelho"),
    i18n(ativo ? "Ativo nesta TV até a próxima sincronização." : "Desativado nesta TV; catálogos e fontes ficam ocultos."),
    ativo ? "aj_circle-check" : "aj_circle-dot",
    ativo ? 1 : 0, 0
  };
  if (k < max && aioui_detectar(a)) out[k++] = (AddonSheetAcao){
    ADDON_AC_AIO,
    i18n("Abrir Hub AIOStreams"),
    i18n("Configuração, instâncias, diagnóstico e histórico deste add-on."),
    "aj_layers", -1, 1
  };
  if (k < max && (addons_fornece(a, ADD_STREAM) || !addons_sondado(a))) {
    AddonModo m = addonmodo_get(addonmodo_id(addons_base(a)));
    snprintf(modoApoio, sizeof modoApoio, "%s: %s", i18n("Atual"), i18n(rotaNome(m)));
    out[k++] = (AddonSheetAcao){
      ADDON_AC_MODO,
      i18n("Rota de reprodução"),
      modoApoio,
      "aj_sliders-horizontal", -1, 1
    };
  }
  if (k < max && (addons_fornece(a, ADD_STREAM) || !addons_sondado(a) || addonsui_addon_ao_vivo(a))) {
    out[k++] = (AddonSheetAcao){
      ADDON_AC_ISENTAR,
      i18n("Isentar dos filtros VOD"),
      i18n("Para TV ao vivo e canais: ignora filtros de qualidade, tamanho e regex."),
      "aj_tv-minimal-play", addonsui_addon_ao_vivo(a) ? 1 : 0, 0
    };
  }
  if (k < max) out[k++] = (AddonSheetAcao){
    ADDON_AC_QR,
    i18n("Configurar via QR"),
    i18n("Abre a página de configuração deste add-on no celular."),
    "aj_smartphone", -1, 1
  };
  if (k < max) {
    int iso = addons_isolado_s(a);
    if (iso > 0) {
      const char *st = addons_estado_texto(a);
      snprintf(saudeApoio, sizeof saudeApoio, "%s · %d min",
               (st && st[0]) ? st : i18n("Em quarentena (Farol)"), (iso + 59) / 60);
      out[k++] = (AddonSheetAcao){
        ADDON_AC_SAUDE,
        i18n("Tirar da quarentena e tentar agora"),
        saudeApoio,
        "aj_rotate-cw", -1, 0
      };
    } else {
      out[k++] = (AddonSheetAcao){
        ADDON_AC_SAUDE,
        i18n("Saúde do add-on · Tentar agora"),
        addons_sondado(a) ? i18n("Saudável · manifesto respondendo normalmente.") : i18n("Conferindo o manifesto…"),
        "aj_activity", -1, 0
      };
    }
  }
  return k;
}

static void folhaFechar(void) {
  folhaAberta = 0;
  foco = folhaAddon;
  folhaFoco = 0;
}

void addonsui_folha_fechar(int a, int b) {
  (void)a; (void)b;
  if (folhaAberta) folhaFechar();
}

static void folhaAtivar(void) {
  AddonSheetAcao acoes[8];
  int na = addonsui_folha_acoes(acoes, 8), a = folhaAddon;
  if (na <= 0 || folhaFoco < 0 || folhaFoco >= na) { folhaFechar(); return; }
  switch (acoes[folhaFoco].id) {
    case ADDON_AC_ATIVAR:
      if (addons_alternar(a)) mexeu = 1;
      break;
    case ADDON_AC_AIO:
      folhaFechar();
      aioui_abrir(a);
      break;
    case ADDON_AC_MODO:
      folhaFechar();
      addonguia_abrir(AG_MODO, a, NULL);
      break;
    case ADDON_AC_ISENTAR:
      alternarAoVivo(a);
      break;
    case ADDON_AC_QR:
      if (atTv() && atQrAbrir(a)) break;
      folhaFechar();
      addonguia_configurar(a);
      break;
    case ADDON_AC_SAUDE: {
      char ck[32];
      int estavaIso = addons_isolado_s(a) > 0;
      if (estavaIso && addons_chave_estatistica(a, ck)) farolacao_addon_desfazer(ck);
      addons_tentar_de_novo();
      ilha_avisar("addon-saude", ILHA_INFO, "aj_rotate-cw",
                  i18n(estavaIso ? "Saiu da quarentena; tentando novamente." : "Testando conexão com o add-on…"),
                  3500u, 0);
      break;
    }
    default: break;
  }
}

static void folhaEvento(SDL_Keycode key, int repeat) {
  AddonSheetAcao acoes[8];
  int na = addonsui_folha_acoes(acoes, 8);
  if (na <= 0) { folhaFechar(); return; }
  if (folhaFoco >= na) folhaFoco = na - 1;
  switch (key) {
    case SDLK_UP:   if (folhaFoco > 0) folhaFoco--; break;
    case SDLK_DOWN: if (folhaFoco + 1 < na) folhaFoco++; break;
    case SDLK_RIGHT: break;
    case SDLK_LEFT:
    case SDLK_ESCAPE:
    case SDLK_AC_BACK:
    case SDLK_BACKSPACE:
      folhaFechar();
      break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
      if (!repeat) folhaAtivar();
      break;
    default: break;
  }
}

static int addonsuiMoverH(int dx) {
  int n = clampAddons();
  if (foco == n) {
    if (dx > 0 && rodapeCol == 0) { rodapeCol = 1; return 1; }
    if (dx < 0 && rodapeCol > 0) { rodapeCol = 0; return 1; }
  }
  return 0;
}

static void addonsuiAtivar(void) {
  int n = clampAddons();
  if (foco >= 0 && foco < n) {
    folhaAddon = foco;
    folhaFoco = 0;
    folhaAberta = 1;
  } else if (foco == n) {
    if (rodapeCol == 1) aioui_abrir(-1);
    else sincronizar();
  }
}

#include "addonsui_tv.inc"

void addonsui_evento(const SDL_Event *e) {
  int n = addons_n();
  if (n > 128) n = 128;
  if (foco > n) foco = n;
  pediuRelogio = 0;
  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode key = e->key.keysym.sym;
  if (atTv() && atEvento(e)) return;
  if (folhaAberta) { folhaEvento(key, e->key.repeat); return; }
  switch (key) {
    case SDLK_UP:
      if (foco > 0) foco--;
      else pediuRelogio = 1;
      break;
    case SDLK_DOWN:
      if (foco < n) { foco++; if (foco == n) rodapeCol = 0; }
      break;
    case SDLK_RIGHT:
      addonsuiMoverH(1);
      break;
    case SDLK_LEFT:
      if (addonsuiMoverH(-1)) break;
      sair = 1;
      break;
    case SDLK_SPACE:
      if (!e->key.repeat && foco >= 0 && foco < n) { if (addons_alternar(foco)) mexeu = 1; }
      break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
      if (!e->key.repeat) addonsuiAtivar();
      break;
    case SDLK_ESCAPE:
    case SDLK_AC_BACK:
    case SDLK_BACKSPACE:
      sair = 1;
      break;
    default: break;
  }
}

void addonsui_ponteiro(int i, int b) {
  if (sair) return;
  if (b == 2) {
    AddonSheetAcao acoes[8];
    int na = addonsui_folha_acoes(acoes, 8);
    if (folhaAberta && i >= 0 && i < na) folhaFoco = i;
    return;
  }
  if (folhaAberta) return;
  int n = clampAddons();
  if (i < 0 || i > n) return;
  foco = i;
  if (i == n) rodapeCol = b == 1 ? 1 : 0;
}

int addonsui_foco(void) { return foco; }
int addonsui_rodape_col(void) { return rodapeCol; }
int addonsui_folha_aberta(void) { return folhaAberta; }
int addonsui_folha_addon(void) { return folhaAddon; }
int addonsui_folha_foco(void) { return folhaFoco; }

void addonsui_atualizar(float dt, Uint32 agora) {
  int i, n = clampAddons();
  float alvo;
  (void)agora;
  if (foco > n) foco = n;
  if (folhaAberta && (folhaAddon < 0 || folhaAddon >= n)) folhaFechar();
  for (i = 0; i < n && i < 128; i++)
    animFoco[i] = anim_mola(animFoco[i], i == foco ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  if (atTv()) { atAtualizar(dt); return; }
  alvo = (float)foco * (LINHA_H + LINHA_GAP);
  if (alvo - scrollY > BASE - TOPO - LINHA_H) scrollY = alvo - (BASE - TOPO - LINHA_H);
  if (alvo - scrollY < 0.0f) scrollY = alvo;
}

void addonsui_desenhar(Uint32 agora) {
  (void)agora;
  if (atTv()) { atDesenhar(); return; }
  ajustes_desenhar_addons(foco);
}

#ifdef AJUSTES_TESTE
void addonsui_teste_foco(int f) { foco = f; }
#endif
