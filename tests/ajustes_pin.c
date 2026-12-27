// Ajustes travados: o PIN certo abre, o errado diz e limpa, e Voltar sai sem abrir nada.
#define NV_TESTE_TECLADOCEL 1
#include "../src/ajustes.c"
#include <assert.h>
#include <unistd.h>
static void tecla(SDL_Keycode k) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = k; ajustes_evento(&e); }
static void quadros(int n) { static Uint32 t = 1000; while (n--) { ajustes_atualizar(1.0f / 60.0f, t += 16); SDL_Delay(5); } }
static void digita(const char *s) { for (; *s; s++) tecla(SDLK_0 + (*s - '0')); }
static void setas(const char *s) { for (; *s; s++) tecla(*s == 'd' ? SDLK_DOWN : *s == 'u' ? SDLK_UP : *s == 'l' ? SDLK_LEFT : *s == 'r' ? SDLK_RIGHT : SDLK_RETURN); }
int main(void) {
  static const char *const nomes[] = { "Ana", "Bia", "Teo" };
  char dir[] = "/tmp/nuvio-aj-pin.XXXXXX";
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir); player_dir(dir); ajustes_dir(dir); layout_modo_definir(0);
  perfis_teste_definir(nomes, NULL, 3, 3);
  assert(admin_perfil_pin_definir(3, "2580") && perfil_infantil_definir(3, 1) && perfil_ajustes_travar(3, 1));
  ajustes_iniciar(); quadros(4);
  assert(lkAtiva() && pfTravado() && lkQuatro());
  digita("258"); assert(AJP.n == 3 && lkAtiva()); tecla(SDLK_BACKSPACE); assert(AJP.n == 2 && !sair);
  digita("99"); quadros(40);                         // errado: diz, limpa e continua travado
  assert(lkAtiva() && AJP.erro && !AJP.n && !AJP.espera && !AJP.pin[0]);
  assert(!teclado_aberto());                         // nenhum teclado escondido para engolir as teclas
  AJP.foco = 0; setas("rodo"); assert(AJP.n == 2 && !strcmp(AJP.pin, "25"));   // pelas setas: 2, 5
  setas("dodo"); quadros(40);                        // 8, 0
  assert(!lkAtiva() && !pfTravado());                // aberto ate sair
  quadros(20); assert(!AJP.pin[0] && !AJP.n && !teclado_aberto());
  ajustes_iniciar(); quadros(4); assert(lkAtiva());  // entrou de novo: pede de novo
  sair = 0; digita("25"); tecla(SDLK_ESCAPE); assert(sair && !AJP.n && pfTravado());
  // Sem o PIN desta TV vale o de administrador, de 4 a 8 numeros, com Concluir.
  sair = 0; admin_perfil_pin_remover(3); assert(admin_pin_definir("123456"));
  ajustes_iniciar(); quadros(4); assert(lkAtiva() && !lkQuatro());
  digita("1234"); quadros(4); assert(AJP.n == 4 && lkAtiva()); digita("56"); AJP.foco = LK_ZERO; setas("do"); quadros(40);
  assert(!lkAtiva() && !pfTravado());
  puts("ajustes_pin: PASS");
  return 0;
}
