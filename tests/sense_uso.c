// O uso da Home (usofil.c) e o elo do fio (farolfio_ligar): as regras puras.
#include "farolfio.h"
#include "usofil.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static FarolFioVisto V(int32_t pessoa, int32_t gen, int nota) { FarolFioVisto v; memset(&v, 0, sizeof v); v.ficha.pessoa[0] = pessoa; v.ficha.nPessoa = pessoa != 0; v.ficha.genero[0] = gen; v.ficha.nGenero = 1; v.nota10 = nota; v.terminou = 1; return v; }
int main(void) {
  static UsoHome u, w; static char b[40000]; int ev[2], n; int32_t id;
  // Ida e volta no arquivo, com chave de addon comprida e com espacos.
  u.noites = 20; u.primeiroDia = 20000; u.ultimoDia = 20019; u.meiaVida = 20000; u.segCena = 90; u.nCena = 12; u.n = 2;
  snprintf(u.f[0].chave, USO_CHAVE, "https://addon.exemplo/manifest.json|movie|Filmes de Acao"); u.f[0].abertas = 6; u.f[0].tocadas = 2; u.f[0].dia[4] = 3; u.f[0].ultimoDia = 20019;
  snprintf(u.f[1].chave, USO_CHAVE, "continue_watching"); u.f[1].abertas = 9;
  usofil_texto(&u, b, sizeof b); assert(usofil_de_texto(&w, b)); assert(w.n == 2 && w.noites == 20 && w.nCena == 12);
  assert(!strcmp(w.f[0].chave, u.f[0].chave) && w.f[0].abertas == 6 && w.f[0].tocadas == 2 && w.f[0].dia[4] == 3 && w.f[0].ultimoDia == 20019);
  assert(!usofil_de_texto(&w, "lixo") && w.n == 0 && !usofil_de_texto(&w, NULL));
  // Dois meses depois, um quarto do peso.
  usofil_envelhecer(&u, 20061); assert(u.f[0].abertas == 1.5f && u.meiaVida == 20060);
  usofil_envelhecer(&u, 20061); assert(u.f[0].abertas == 1.5f);
  // O elo: pessoa vence genero; um genero so vale com dois; nota baixa nao prova nada.
  FarolFicha a; memset(&a, 0, sizeof a); a.pessoa[0] = 7; a.nPessoa = 1; a.genero[0] = 18; a.nGenero = 1;
  { FarolFioVisto v[3] = { V(1, 18, 9), V(7, 35, 8), V(2, 18, 10) }; assert(farolfio_ligar(&a, v, 3, ev, &n, &id) == FFIO_PESSOA && id == 7 && n == 1 && ev[0] == 1); }
  { FarolFioVisto v[3] = { V(1, 18, 9), V(3, 35, 8), V(2, 18, 10) }; assert(farolfio_ligar(&a, v, 3, ev, &n, &id) == FFIO_GENERO && n == 2 && ev[1] == 2 && ev[0] == 0); }
  { FarolFioVisto v[2] = { V(1, 18, 9), V(3, 35, 8) }; assert(farolfio_ligar(&a, v, 2, ev, &n, &id) == FFIO_NADA); }
  { FarolFioVisto v[1] = { V(7, 18, 4) }; assert(farolfio_ligar(&a, v, 1, ev, &n, &id) == FFIO_NADA); }
  { FarolFioVisto v[1] = { V(7, 18, 0) }; v[0].terminou = 0; assert(farolfio_ligar(&a, v, 1, ev, &n, &id) == FFIO_NADA); }
  puts("sense_uso: ok"); return 0;
}
