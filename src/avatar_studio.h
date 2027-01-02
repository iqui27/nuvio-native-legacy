// Studio de avatares v1 (OPa2d · 1920x1080): editor de 6 indices sobre copia
// de NvLook com previa ao vivo cacheada por geracao e integracao a perfisedit.
#ifndef NV_AVATAR_STUDIO_H
#define NV_AVATAR_STUDIO_H

#include <SDL2/SDL.h>
#include <stdint.h>
#include "avatar_kit.h"

// Abre o Studio para o perfil (1..CONTA_PERFIL_MAX). Preserva o editor
// clássico das receitas v1/v2 e usa a coleção 3D para novos avatares.
void avatar_studio_abrir(int perfilIndice, const char *nomePerfil, Uint32 agora);

// A edição direta só grava o perfil em "Usar avatar". O rascunho nunca grava.
// Após avatar_studio_evento retornar 1, copie a escolha com resultado_3d.
void avatar_studio_abrir_3d(int indice, const char *nome, NvLook3D look, Uint32 agora);
void avatar_studio_abrir_rascunho(const char *nome, NvLook3D look, Uint32 agora);
int  avatar_studio_resultado_3d(NvLook3D *out);

// Textura GL emprestada no fio da UI. Não destruir nem guardar entre quadros.
// A página que pede prévias fora do editor deve liberá-las ao sair.
unsigned avatar_studio_previa_3d(NvLook3D look, int expressao);
// No seletor, depois de avatar_store_textura(), apenas para o perfil em
// foco. focoMs é o tempo desde a entrada do foco. Zero mantém o PNG salvo.
unsigned avatar_studio_reacao_perfil(int indice, Uint32 focoMs);
void avatar_studio_liberar_previas(void);

int  avatar_studio_aberto(void);
int  avatar_studio_cobre_tela(void);

// Fecha o Studio, liberando a textura de previa e o cache de camadas.
void avatar_studio_fechar(void);

// Processa entrada (D-pad, teclado, ponteiro/toque via ponteiro_alvo).
// Retorna: 0 = continua aberto, 1 = salvou ou concluiu o rascunho e fechou,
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
