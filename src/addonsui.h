// Lista unificada de add-ons da conta (Glass UI 2.1): o que cada um fornece,
// folha de acoes por add-on (ativar/desativar, Hub AIOStreams, rota, isencao
// de filtros VOD, QR e saude/quarentena) e rodape de sincronizacao/AIOStreams.
#ifndef NV_ADDONSUI_H
#define NV_ADDONSUI_H
#include <SDL2/SDL.h>

typedef enum {
  ADDON_AC_ATIVAR = 0,
  ADDON_AC_AIO,
  ADDON_AC_MODO,
  ADDON_AC_ISENTAR,
  ADDON_AC_QR,
  ADDON_AC_SAUDE
} AddonSheetAcaoId;

typedef struct {
  int id;
  const char *titulo;
  const char *apoio;
  const char *icone;
  int pilula;   // -1 = sem pilula, 0 = desligado, 1 = ligado
  int chevron;  // 0/1
} AddonSheetAcao;

void addonsui_abrir(void);
void addonsui_evento(const SDL_Event *e);
void addonsui_atualizar(float dt, Uint32 agora);
void addonsui_desenhar(Uint32 agora);
int  addonsui_quer_sair(void);
int  addonsui_pediu_relogio(void);
// Ponteiro (#99): foca linha/rodape/acao (b=0 lista/rodape0, b=1 rodape1, b=2 folha).
void addonsui_ponteiro(int i, int b);
void addonsui_folha_fechar(int a, int b);
int  addonsui_foco(void);
int  addonsui_ao_vivo(void);
int  addonsui_addon_ao_vivo(int i);
int  addonsui_rodape_col(void);
int  addonsui_folha_aberta(void);
int  addonsui_folha_addon(void);
int  addonsui_folha_foco(void);
int  addonsui_folha_acoes(AddonSheetAcao *out, int max);

#endif
