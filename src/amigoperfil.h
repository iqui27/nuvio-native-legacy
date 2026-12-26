// Perfil de amigo em tela cheia (Fluxo 07, S-13 e S-14).
// A barra troca de amigo. O cabeçalho mostra identidade e afinidade. Perfil
// reúne as ações e as fileiras de títulos. Resenhas inclui recomendações e
// exige confirmação para revelar spoilers. O feed de socialvis só alimenta
// fileiras de atividade autorizada. Um título em comum também exige que o
// perfil ativo tenha concluído o mesmo título.
#ifndef NV_AMIGOPERFIL_H
#define NV_AMIGOPERFIL_H
#include <SDL2/SDL.h>
#include <stddef.h>

void amigoperfil_abrir(const char *pessoaId);
// Antes das camadas em app_evento. Só retém outro KEYDOWN de um OK
// iniciado aqui. KEYUP e perda de foco também seguem para o destino.
int  amigoperfil_gesto(const SDL_Event *e);
void amigoperfil_evento(const SDL_Event *e);
void amigoperfil_atualizar(float dt, Uint32 agora);
void amigoperfil_desenhar(Uint32 agora);
// 1 uma vez quando a pessoa pediu para sair (Voltar).
int  amigoperfil_quer_sair(void);
int  amigoperfil_pediu_relogio(void);
// 1 uma vez com o IMDb do cartaz em que a pessoa deu OK.
int  amigoperfil_pediu_titulo(char *imdb, size_t tam);
// 1 uma vez ao clicar em "Assistir Juntos" / "Travar serie" (ou "Vamos ver juntos!").
int  amigoperfil_pediu_juntos(char *pessoaId, size_t tam);
int  amigoperfil_pediu_trava(char *pessoaId, size_t tam);
// TESTE (#99): a fileira em foco (-1 = nenhuma) e, em *coluna, o cartaz.
int  amigoperfil_teste_foco(int *coluna);
#endif
