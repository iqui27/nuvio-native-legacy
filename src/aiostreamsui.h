#ifndef NV_AIOSTREAMSUI_H
#define NV_AIOSTREAMSUI_H
#include <SDL2/SDL.h>
#include "aiostreams.h"
#include "gfx.h"
void aioui_arte(const char *dir);
void aioui_abrir(int addon);
void aioui_inspecionar(const char *id, const char *tipo);
int aioui_aberto(void);
// PELO COMPANION: abre o painel com UUID e senha ou link de instalacao.
// Origem vazia usa a instancia do UUID ou a publica. 1 = tentando,
// 0 = dados que nao servem. _estado: 0 sem tentativa ou falha tecnica,
// 1 conferindo, 2 configuracao validada, 3 acesso recusado (401/403),
// 4 autenticada mas sem manifesto de instalacao.
int aioui_celular_conectar(const char *origem, const char *uuid, const char *senha);
int aioui_celular_estado(void);
int aioui_celular_resumo(char *dst, size_t n, int listar);
int aioui_celular_abrir(int addon, unsigned revisao, int perfilAtual);
int aioui_opaco(void);
void aioui_evento(const SDL_Event *e);
void aioui_atualizar(float dt, Uint32 agora);
void aioui_desenhar(Uint32 agora);
int aioui_detectar(int addon);
// Multi-instance selection & safe redacted labels (for Fontes & Hub).
int aioui_instancias(int *indices, int max);
void aioui_marca(GfxRect r, float a);   // o quadro com a marca, nas linhas dos Ajustes
int aioui_instancia_ativa(void);
int aioui_selecionar_instancia(int addon);
int aioui_instancia_rotulo(int addon, char *dst, size_t n);
void aioui_inspecionar_em(int addon, const char *id, const char *tipo);
#ifdef NV_SHOT_HOOKS
void aioui_shot(int pagina, const AioSnapshot *s);
void aioui_shot_connect(int state);
void aioui_shot_submenu(int k);   // depois de aioui_shot_hub1: troca para o submenu SUB_* de numero k

typedef enum {
  AIO_HUB1_SHOT_HV01 = 1,
  AIO_HUB1_SHOT_HV02,
  AIO_HUB1_SHOT_HV03,
  AIO_HUB1_SHOT_HV04,
  AIO_HUB1_SHOT_HX01,
  AIO_HUB1_SHOT_HX02,
  AIO_HUB1_SHOT_HX03,
  AIO_HUB1_SHOT_HX04,
  AIO_HUB1_SHOT_HX05,
  AIO_HUB1_SHOT_HX06,
  AIO_HUB1_SHOT_HX07,
  AIO_HUB1_SHOT_HX08,
  AIO_HUB1_SHOT_HI01,
  AIO_HUB1_SHOT_HI02,
  AIO_HUB1_SHOT_HI03,
  AIO_HUB1_SHOT_HW01,
  AIO_HUB1_SHOT_HW02,
  AIO_HUB1_SHOT_HW03,
  AIO_HUB1_SHOT_HW04,
  AIO_HUB1_SHOT_HW05,
  AIO_HUB1_SHOT_W1WJJ_REST,
  AIO_HUB1_SHOT_W1WJJ_GHOST_FOCUS,
  AIO_HUB1_SHOT_MV01_MID,
  AIO_HUB1_SHOT_MV02_OUT,
  AIO_HUB1_SHOT_MV02_IN,
  AIO_HUB1_SHOT_MV08_MID,
  AIO_HUB1_SHOT_MV08_IN
} AioHub1ShotId;

typedef struct {
  const AioSnapshot *snap;
  const char *toast;
  const char *clockText;
  const char *avatarInitial;
  const char *hostOverride;
  const char *titleLabel;
  int lateral;
  int foco;
  int modalFoco;
  int connectOpen;
  int wizardPage;
  int skeleton;
  int readOnlyWgt;
  int qrOpen;
  int reducedMotion;
  float animOverride;
  const char *userDataJson;
} AioHub1ShotCfg;

void aioui_shot_hub1(int specId, const AioHub1ShotCfg *cfg);

typedef enum {
  AIO_HUB_SHOT_HV01 = 100,
  AIO_HUB_SHOT_HW01,
  AIO_HUB_SHOT_HM01,
  AIO_HUB_SHOT_HM03,
  AIO_HUB_SHOT_HM07,
  AIO_HUB_SHOT_HR01,
  AIO_HUB_SHOT_HR02,
  AIO_HUB_SHOT_HS01,
  AIO_HUB_SHOT_HS02,
  AIO_HUB_SHOT_HS05,
  AIO_HUB_SHOT_HF01,
  AIO_HUB_SHOT_HF02,
  AIO_HUB_SHOT_HF03,
  AIO_HUB_SHOT_HF06,
  AIO_HUB_SHOT_HT01,
  AIO_HUB_SHOT_HT02,
  AIO_HUB_SHOT_HT04,
  AIO_HUB_SHOT_HT06,
  AIO_HUB_SHOT_HP02,
  AIO_HUB_SHOT_HP06,
  AIO_HUB_SHOT_MV_REDUZIDO,
  AIO_HUB_SHOT_LEVE_LINHA,
  AIO_HUB_SHOT_LEVE_PERGUNTA,
  AIO_HUB_SHOT_SEM_LOGIN,
  AIO_HUB_SHOT_ENVIO_FALHOU
} AioHubShotId;

void aioui_shot_hub(int specId, const AioHub1ShotCfg *cfg);
#endif
#endif
