// FAROLCONSENTUI — tela de consentimento "Vai junto / Nunca vai" do gosto
// (issue 53, PLANO-GOSTO.md §5.3 e §6 #53).
//
#ifndef NV_FAROLCONSENTUI_H
#define NV_FAROLCONSENTUI_H

#include <SDL2/SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
  FCUI_B_SO_TV = 300,
  FCUI_B_PERMITIR,
  // Vai tocar nesta TV (4.2): a mesma tela pergunta o registro anonimo de
  // compatibilidade, numa linha acima dos botoes. So aparece quando o app
  // tem o ajuste (ajustes_vaitocar); nunca no perfil infantil, porque esta
  // tela nao abre nele. Append-only.
  FCUI_B_VAITOCAR,
  FCUI_B_AGORA_NAO,
  FCUI_B_OPCOES
};

int  farolconsentui_presente(void);
void farolconsentui_abrir(void);
void farolconsentui_fechar(void);
int  farolconsentui_aberto(void);
int  farolconsentui_visivel(void);
void farolconsentui_esquecer(void);
void farolconsentui_evento(const SDL_Event *e);
void farolconsentui_atualizar(float dt);
void farolconsentui_desenhar(float ox, float oy, float a);
// Desenho na tela real: encaixa a grade 1920x1080 no celular em retrato.
void farolconsentui_desenhar_tela(float a);

// Inspecao / testes
int  farolconsentui_foco(void);
// Escolha pendente da linha "Compartilhar compatibilidade" (1 = ligar). Só
// vale quando a pessoa decide (Só nesta TV ou Permitir). Voltar descarta.
int  farolconsentui_vaitocar_pendente(void);

#ifdef __cplusplus
}
#endif

#endif // NV_FAROLCONSENTUI_H
