// Synopsis-only typography and the full-text reader (#477).
#ifndef NV_SINOPSE_H
#define NV_SINOPSE_H
#include "text.h"
#include <SDL2/SDL.h>

TxtEstilo sinopse_estilo(TxtEstilo original);
float sinopse_entrelinha(TxtEstilo original, float leading);
// Compact previews use fewer lines at larger sizes, retaining at least one.
// Containers reserve the chosen leading; the full reader has no line cap.
int sinopse_linhas(TxtEstilo original, float leading, int maxLinhas);
float sinopse_bloco(TxtEstilo original, const char *texto, int r, int g, int b,
                    float x, float y, float larg, float leading, float alpha, int maxLinhas);
float sinopse_bloco_corta(TxtEstilo original, const char *texto, int r, int g, int b,
                          float x, float y, float larg, float leading, float alpha, int maxLinhas);
void sinopse_abrir(const char *titulo, const char *texto);
// FICHA DO TITULO (Fluxo 02, NjJ50): "Read synopsis" no hero [spec]. Painel
// ancorado na coluna do hero (x 120, y 170, 880 de largura): kicker (About the
// series / movie), titulo, meta, o texto inteiro rolavel (Cima/Baixo), divisor
// e ate duas linhas de creditos. Sem alvo focavel: OK e Voltar fecham. Tudo
// chega ja traduzido; o texto do provedor nao passa por i18n.
void sinopse_abrir_ficha(const char *kicker, const char *titulo, const char *meta,
                         const char *texto, const char *credito1, const char *credito2);
int sinopse_ficha_aberta(void);
void sinopse_comentario(const char *autor, const char *texto, const char *data,
                        int nota, int curtidas, int respostas, int spoiler,
                        int posicao, int total);
int sinopse_comentario_aberto(void);
// LEITOR DE FRASE (Fluxo 02, Lote 4 · x22br): a frase em destaque sobre a arte
// do titulo a esquerda, com o personagem embaixo e a paginacao "n / total" na
// base. `arte` e o caminho da imagem de fundo da lateral; `credito` e a linha
// do retrato (ator · personagem). Tudo ja chega traduzido/resolvido por detail.
void sinopse_frase(const char *quem, const char *texto, const char *arte,
                   const char *credito, int posicao, int total);
// Opcional: o caminho do wordmark do titulo, desenhado sobre a base da arte
// da lateral (x22br). Chamar logo depois de sinopse_frase.
void sinopse_frase_logo(const char *logo);
int sinopse_frase_aberta(void);
#ifdef NV_SHOT_HOOKS
int sinopse_shot_comentario(int *oculto);
int sinopse_shot_frase(void);
int sinopse_shot_util(void);
#endif
void sinopse_fechar(void);
int sinopse_aberta(void);
void sinopse_evento(const SDL_Event *e);
// Draw last: owns its pointer layer, clipped text area and fixed Close button.
void sinopse_desenhar(void);
#endif
