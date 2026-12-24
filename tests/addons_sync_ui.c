#include "addonsui.h"
#include "ilha.h"
#include "addonguia.h"
#include "addonmodo.h"
#include "addons.h"
#include "farolacao_addon.h"
#include "ajustes.h"
#include "celbotao.h"
#include "importarfluxo.h"
#include "fontefalha.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>

static int total, logada, ocupado, pedidos, avisos, trocas, guia, configurou, repetiu, aio, detectado;
static int flags[128], saveFail, reapplied, isolado[128], desfezQuarentena;
static int catalogo;

// The TV sheets (addonsui_tv.inc) have their own captures; this contract drives
// the page used outside the TV.
int ajustes_tv(void) { return 0; }
int celb_embutido(int dono) { (void)dono; return 0; }
int celb_sem_qr(int dono) { (void)dono; return 0; }
int celb_regerar(int dono) { (void)dono; return 0; }
void importarfluxo_comecar(int origem) { (void)origem; }
void importarfluxo_cancelar(void) {}
ImpfEstado importarfluxo_estado(void) { return IMPF_PARADO; }
int addonguia_config_url(int addon, char *out, size_t n) { (void)addon; if (n) out[0] = 0; return 0; }
void aioui_abrir(int i) { (void)i; aio++; }
int aioui_detectar(int i) { return detectado && i == 0; }
const char *addons_base(int i) { static char b[64]; snprintf(b, sizeof b, "addon-%d", i); return b; }
uint64_t addonmodo_id(const char *s) { (void)s; return 1; }
AddonModo addonmodo_get(uint64_t id) { (void)id; return AM_AUTO; }
static int sondado = 1;
int addons_sondado(int i) { (void)i; return sondado; }
int addons_fornece(int i, int recurso) { (void)i; return recurso == ADD_STREAM && !catalogo; }
int addons_ativo(int i) { (void)i; return 1; }
int addons_isolado_s(int i) { return (i >= 0 && i < 128) ? isolado[i] : 0; }
const char *addons_estado_texto(int i) { return addons_isolado_s(i) > 0 ? "De lado até amanhã" : ""; }
int addons_chave_estatistica(int i, char chave[32]) { snprintf(chave, 32, "k-%d", i); return 1; }
int farolacao_addon_desfazer(const char *chave) {
  int i;
  if (sscanf(chave, "k-%d", &i) == 1 && i >= 0 && i < 128) isolado[i] = 0;
  desfezQuarentena++;
  return 1;
}
void addonguia_abrir(int tela, int i, const char *tit) { (void)i; (void)tit; guia = tela; }
void addonguia_configurar(int i) { (void)i; configurou++; }
void addons_tentar_de_novo(void) { repetiu++; }
void fontefalha_addon_chave(const char *b, char *k, unsigned n) { snprintf(k, n, "%s", b); }
int fontefalha_addon_ao_vivo(const char *k) { int i; assert(sscanf(k, "addon-%d", &i) == 1); return flags[i]; }
int fontefalha_addon_definir_ao_vivo(const char *k, int on) {
  int i; assert(sscanf(k, "addon-%d", &i) == 1);
  if (saveFail) return 0;
  flags[i] = on;
  return 1;
}
void stream_filtro_atualizar(void) { reapplied++; }

int addons_n(void) { return total; }
void addons_sondar_manifestos(void) {}
int addons_alternar(int i) { assert(i >= 0 && i < total); trocas++; return 1; }
void sync_sujar_addons(const char *u) { (void)u; }
void desc_tirar_fileiras_de_addons_ausentes(void) {}
void desc_repetir(void) {}
int sessao_logada(void) { return logada; }
int sync_manual_addons_rodando(void) { return ocupado; }
int sync_manual_addons(void) { pedidos++; ocupado = 1; return 1; }
const char *i18n(const char *s) { return s; }
void ilha_avisar(const char *k, int t, const char *i, const char *s, unsigned ms, int tecla) {
  (void)k; (void)t; (void)i; (void)s; (void)ms; (void)tecla; avisos++;
}
void ajustes_desenhar_addons(int f) { (void)f; }

static void tecla(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; addonsui_evento(&e);
}

static int acharAcao(int id) {
  AddonSheetAcao ac[8];
  int na = addonsui_folha_acoes(ac, 8);
  for (int i = 0; i < na; i++) if (ac[i].id == id) return i;
  return -1;
}

static void focarAcao(int id) {
  int idx = acharAcao(id);
  assert(idx >= 0);
  while (addonsui_folha_foco() < idx) tecla(SDLK_DOWN);
  while (addonsui_folha_foco() > idx) tecla(SDLK_UP);
  assert(addonsui_folha_foco() == idx);
}

int main(void) {
  // 0 add-ons: NAO sequestra para AIOStreams; exibe rodape Sincronizar / Configurar AIOStreams.
  addonsui_abrir();
  assert(aio == 0 && !addonsui_ao_vivo() && !addonsui_folha_aberta());
  tecla(SDLK_RETURN); assert(avisos == 1 && !pedidos);
  logada = 1; tecla(SDLK_RETURN); tecla(SDLK_RETURN); assert(pedidos == 1);
  tecla(SDLK_RIGHT); assert(addonsui_rodape_col() == 1);
  tecla(SDLK_RETURN); assert(aio == 1);
  tecla(SDLK_LEFT); assert(addonsui_rodape_col() == 0 && !addonsui_quer_sair());
  tecla(SDLK_LEFT); assert(addonsui_quer_sair());

  for (int n = 2; n <= 128; n += 126) {
    total = n; ocupado = 0; detectado = 1;
    addonsui_abrir();
    // P0: SDLK_RIGHT com AIOStreams instalado nao bloqueia nem altera add-on sem destino horizontal.
    int trocasAntes = trocas;
    tecla(SDLK_RIGHT);
    assert(addonsui_foco() == 0 && trocas == trocasAntes && !addonsui_folha_aberta());
    // Space alterna rapidamente sem abrir folha.
    tecla(SDLK_SPACE);
    assert(trocas == trocasAntes + 1 && !addonsui_folha_aberta());

    // OK abre Folha de Acoes do add-on 0 (com Hub AIOStreams visivel porque detectado == 1).
    tecla(SDLK_RETURN);
    assert(addonsui_folha_aberta() && addonsui_folha_addon() == 0);
    assert(acharAcao(ADDON_AC_AIO) >= 0);
    focarAcao(ADDON_AC_ATIVAR);
    tecla(SDLK_RIGHT);   // sem destino horizontal na folha
    assert(addonsui_folha_aberta());
    tecla(SDLK_RETURN);
    assert(trocas == trocasAntes + 2 && addonsui_folha_aberta());

    // Isentar dos filtros VOD na folha (com rollback se falhar ao gravar).
    focarAcao(ADDON_AC_ISENTAR);
    tecla(SDLK_RETURN);
    assert(flags[0] == 1 && reapplied > 0);
    saveFail = 1; tecla(SDLK_RETURN); assert(flags[0] == 1); saveFail = 0;
    tecla(SDLK_RETURN); assert(flags[0] == 0);

    // Saude / Quarentena Farol -> tirar da quarentena e tentar agora.
    isolado[0] = 3600;
    focarAcao(ADDON_AC_SAUDE);
    tecla(SDLK_RETURN);
    assert(isolado[0] == 0 && desfezQuarentena > 0 && repetiu > 0);

    // Esquerda / Voltar fecha a folha e restaura foco exato no add-on.
    tecla(SDLK_LEFT);
    assert(!addonsui_folha_aberta() && addonsui_foco() == 0);

    // Rota de reproducao (AG_MODO), QR e Hub AIOStreams via folha.
    tecla(SDLK_RETURN);
    focarAcao(ADDON_AC_MODO);
    tecla(SDLK_RETURN);
    assert(!addonsui_folha_aberta() && guia == AG_MODO);

    tecla(SDLK_RETURN);
    focarAcao(ADDON_AC_QR);
    tecla(SDLK_RETURN);
    assert(!addonsui_folha_aberta() && configurou > 0);

    tecla(SDLK_RETURN);
    int oldAio = aio;
    focarAcao(ADDON_AC_AIO);
    tecla(SDLK_RETURN);
    assert(!addonsui_folha_aberta() && aio == oldAio + 1);

    // Sem Hub AIOStreams para add-on comum (indice n - 1).
    addonsui_ponteiro(n - 1, 0);
    assert(addonsui_foco() == n - 1);
    tecla(SDLK_RETURN);
    assert(addonsui_folha_aberta() && addonsui_folha_addon() == n - 1 && acharAcao(ADDON_AC_AIO) < 0);
    tecla(SDLK_ESCAPE);
    assert(!addonsui_folha_aberta() && addonsui_foco() == n - 1);

    // Rodape: Baixo entra em Sincronizar add-ons; Direita vai para Configurar AIOStreams.
    tecla(SDLK_DOWN);
    assert(addonsui_foco() == n && addonsui_rodape_col() == 0);
    int pedAntes = pedidos;
    tecla(SDLK_RETURN);
    assert(pedidos == pedAntes + 1);
    tecla(SDLK_RIGHT);
    assert(addonsui_rodape_col() == 1);
    oldAio = aio;
    tecla(SDLK_RETURN);
    assert(aio == oldAio + 1);

    // Sem sondagem concluida, estado do manifesto usa inicial maiuscula.
    sondado = 0;
    addonsui_ponteiro(0, 0);
    tecla(SDLK_RETURN);
    {
      AddonSheetAcao ac[8];
      int na = addonsui_folha_acoes(ac, 8), achou = 0;
      for (int k = 0; k < na; k++) {
        if (ac[k].id == ADDON_AC_SAUDE) {
          assert(!strcmp(ac[k].apoio, "Conferindo o manifesto…"));
          achou = 1;
        }
      }
      assert(achou);
    }
    tecla(SDLK_ESCAPE);
    sondado = 1;
  }
  puts("addons_sync_ui: ok (unified list, sheet actions, quarantine, footer, no hijack)");
  return 0;
}
