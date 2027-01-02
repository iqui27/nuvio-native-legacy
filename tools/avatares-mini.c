// Chamado pela importação offline. As miniaturas usam a composição do app.
#include "avatar_kit.h"
#include <stdio.h>

int main(int argc, char **argv) {
  if (argc != 2) return 1;
  avatar_kit_dir("deploy/app/art");
  for (int id = 0; id < AVATAR_3D_ROSTOS; id++) {
    char caminho[1024];
    int n = snprintf(caminho, sizeof caminho, "%s/%d.png", argv[1], id);
    if (n < 0 || n >= (int)sizeof caminho) return 1;
    SDL_Surface *s = avatar_kit_compor_3d(NULL, avatar_kit_exemplo_3d(id), 0);
    if (!s || avatar_kit_salvar_png(s, caminho)) {
      fprintf(stderr, "Falha no rosto %d: %s\n", id, SDL_GetError());
      return 1;
    }
    SDL_FreeSurface(s);
  }
  avatar_kit_liberar_cache();
  return 0;
}
