// CAMADA DE ENTRADA E REVISAO DE FRASE DO FAROL (ADENDO-2.1.md #31 e #32).
//
// Voz nativa, teclado da TV ou entrada pelo celular. Quando elegível, o
// receptor do C4 opera o Companion primeiro e oferece o QR local como alternativa.
//
// Em todos os modos, a frase aparece em FV_REVISAO ANTES de qualquer POST HTTP:
//   - OK confirma (ignorando e->key.repeat != 0) -> farolbusca_pedir
//   - Voltar descarta com 0 pedidos HTTP, sem sujar a busca confirmada da Tela 7.
//   - Em FV_BUSCANDO, Voltar cancela via farolbusca_cancelar().
//   - Ao concluir, confere info.geracao (R8) e abre a Tela 7 ("Achados").
#ifndef NV_FAROLVOZUI_H
#define NV_FAROLVOZUI_H

#include <SDL2/SDL.h>

typedef enum {
  FV_INATIVO = 0,
  FV_OUVINDO,
  FV_DIGITANDO,
  FV_QR,
  FV_REVISAO,
  FV_BUSCANDO,
  FV_AVISO,
  FV_QR_LOCAL  // Folha local que não é interceptada pelo receptor C4 (inclusive E04).
} FarolVozEstado;

typedef enum {
  FV_MODO_NENHUM = 0,
  FV_MODO_VOZ,
  FV_MODO_IME,
  FV_MODO_QR,
  FV_MODO_COMPANION
} FarolVozModo;

enum {
  FV_FOCO_CONFIRMAR = 300,
  FV_FOCO_FALAR,
  FV_FOCO_ALT,
  FV_FOCO_VOLTAR
};

int            farolvozui_disponivel(void);
const char    *farolvozui_rotulo_botao(void);
const char    *farolvozui_icone_botao(void);
FarolVozModo   farolvozui_modo_atual(void);
int            farolvozui_ativo(void);
FarolVozEstado farolvozui_estado(void);
int            farolvozui_foco(void);
int            farolvozui_volta_fase(void);
const char    *farolvozui_frase(void);
const char    *farolvozui_parcial(void);
const char    *farolvozui_aviso(void);

// Gancho deterministico para testes (-1 = deteccao real da plataforma; 0/1 = override).
void farolvozui_teste_modos(int voz, int ime, int cel);

void farolvozui_reset(void);
int  farolvozui_abrir(int voltaFase);
int  farolvozui_abrir_texto(const char *texto, int voltaFase);
void farolvozui_fechar(void);

void farolvozui_evento(const SDL_Event *e, int *pediuVoltar, int *abriuAchados);
void farolvozui_atualizar(float dt, Uint32 agora, int *abriuAchados, int *pediuVoltar);
void farolvozui_desenhar(float ox, float oy, float alpha, Uint32 agora);

#endif
