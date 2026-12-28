// Reaproveita a rede local dos testes de Continuar assistindo. O pedido
// de playback pode falhar ou chegar depois da abertura de outro perfil.
#define main retomada_main
static int falhar, trocar;
#define rede_baixar_st_retry resposta
#ifdef TESTAR_TRAKT
#include "trakt_cw_dup.c"
#define ler trakt_continuar
#define pendente trakt_continuar_falhou
#define trocar_perfil trakt_abrir_sessao
#else
#include "simkl_cw.c"
#define ler simkl_continuar
#define pendente simkl_continuar_falhou
#define trocar_perfil simkl_abrir_sessao
#endif
#undef main
#undef rede_baixar_st_retry

char *rede_baixar_st_retry(const char *url, int s, const char *const *cab, int *st, int *retry) {
  if (falhar && strstr(url, "/sync/playback")) {
    if (trocar) trocar_perfil();
    *st = 400;
    *retry = 0;
    return NULL;
  }
  return resposta(url, s, cab, st, retry);
}

int main(void) {
  static CatItem itens[12];
#ifdef TESTAR_TRAKT
  trakt_definir("teste", "cliente");
#else
  tokenAtual = TOKEN;
#endif
  falhar = 1;
  assert(ler(itens, 12) == 0 && pendente());
  falhar = 0;
  assert(ler(itens, 12) > 0 && !pendente());
  trocar_perfil();
  falhar = 1;
  assert(ler(itens, 12) == 0 && pendente());
  trocar_perfil();
  assert(!pendente());
  trocar = 1;
  assert(ler(itens, 12) == 0 && !pendente());
  puts("estreia21_biblioteca_retomada: ok");
  return 0;
}
