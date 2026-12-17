// Studio de avatares v1 (OPa2d · 1920x1080): editor de 6 indices sobre copia
// de NvLook com previa ao vivo cacheada por geracao e integracao a perfisedit.
#ifndef NV_AVATAR_STUDIO_H
#define NV_AVATAR_STUDIO_H

#include <SDL2/SDL.h>
#include <stdint.h>

// Abre o Studio para o perfil (1..CONTA_PERFIL_MAX), carregando a receita v1
// existente ou o preset oficial padrao. Trabalha sobre uma copia de NvLook.
void avatar_studio_abrir(int perfilIndice, const char *nomePerfil, Uint32 agora);

int  avatar_studio_aberto(void);

// Fecha o Studio, liberando a textura de previa e o cache de camadas.
void avatar_studio_fechar(void);

// Processa entrada (D-pad, teclado, ponteiro/toque via ponteiro_alvo).
// Retorna: 0 = continua aberto, 1 = salvou com sucesso e fechou,
//         -1 = cancelou e fechou (descarta copia sem gravar).
int  avatar_studio_evento(const SDL_Event *e);

// Atualiza molas dt-invariantes e recompoe a textura de previa somente quando
// geracao != geracaoPronta (0 decodificacao em quadros parados).
void avatar_studio_atualizar(float dt, Uint32 agora);

// Desenha o Studio em 1920x1080 usando exclusivamente tokens NV_C_* e i18n().
void avatar_studio_desenhar(Uint32 agora);

// Escolhe a cor de maior contraste WCAG 2.x (sRGB linearizado) para o checkmark
// de um swatch entre NV_C_AV_STUDIO_SAVE_INK e NV_C_TEXT_PRIMARY.
uint32_t avatar_studio_cor_check(uint32_t fundoTok);

#endif
