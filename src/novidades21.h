// Fluxo 00 • apresentação da versão 2.1, inteiramente local.
// O chamador conserva a tela e o foco de origem enquanto a apresentação está
// aberta. Fechar não troca o perfil, não grava preferências e não muda a Home.
#ifndef NV_NOVIDADES21_H
#define NV_NOVIDADES21_H
#include <SDL2/SDL.h>

void novidades21_dir(const char *dirArte);
void novidades21_abrir(Uint32 agora);
void novidades21_abrir_nova(Uint32 agora); // B01.6, primeira instalação
void novidades21_abrir_antes(Uint32 agora); // antes da escolha de perfil, sem dado de perfil
int  novidades21_aberto(void);
void novidades21_evento(const SDL_Event *e);
void novidades21_atualizar(float dt, Uint32 agora);
void novidades21_desenhar(Uint32 agora);
void novidades21_fechar(void);
void novidades21_liberar(void); // encerra a saída local antes de SDL_Quit
#if defined(NV_SHOT_HOOKS) || defined(NV_N21_SO_CONTROLE)
void novidades21_teste_compacto(int sim);
#if defined(NV_SHOT_HOOKS)
void novidades21_teste_sem_comandos(int sim);
#endif
#endif

#endif
