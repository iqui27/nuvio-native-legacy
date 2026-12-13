#ifndef NV_COMPANIONUI_H
#define NV_COMPANIONUI_H

#include <SDL2/SDL.h>
#include "companion.h"

void companionui_abrir_gerenciar(void);
void companionui_abrir_parear(void);
void companionui_abrir_confirmacao(const CompConfirmacao *c);
void companionui_fechar(void);

int  companionui_aberta(void);
int  companionui_evento(const SDL_Event *e);
void companionui_atualizar(float dt, Uint32 agora);
void companionui_desenhar(Uint32 agora);

/* A folha de frase pertence ao Explorar/Resolver. Só E03a recebe a digitação
 * contínua do Companion. E03 usa a mesma sessão de QR aberta pelo Farol. */
int         companionui_busca_folha(void);
int         companionui_busca_ativa(void);
const char *companionui_busca_consulta(void);
int         companionui_busca_comando(const char *texto);
void        companionui_busca_reset(void);
int         companionui_busca_evento(const SDL_Event *e);
int         companionui_busca_atualizar(float dt, Uint32 agora, int *abriu, int *voltar);
void        companionui_busca_desenhar(Uint32 agora, float alpha);

/* Quadro aberto, sem convite ou servidor. Nome vazio = QR, foco 1 = usar QR.
 * corBadge em RGBA como NV_C_PROFILE_1, agora em ms para o pulso A6. */
void companionui_busca_previa(const char *nome, const char *url, const char *hora,
                              const char *inicial, unsigned corBadge, int foco, Uint32 agora);

#endif /* NV_COMPANIONUI_H */
