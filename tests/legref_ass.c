// ASS sem [Events] no CodecPrivate: o cabecalho de reserva entra inteiro e a
// primeira fala nao se perde.
#include "../src/legref.c"
#include <assert.h>

int main(void) {
  static const char cab[] = "[Script Info]\nScriptType: v4.00+\n";
  Faixa f = {0};
  Evento e[2] = {{1.0, 2.0, "0,0,Default,,0,0,0,,Primeira"},
                 {3.0, 4.0, "1,0,Default,,0,0,0,,Segunda"}};
  f.priv = (const unsigned char *)cab;
  f.nPriv = (long)sizeof cab - 1;
  LegendaDocumento *d = montar(&f, e, 2, 1, 1);
  int n = 0;
  assert(d && legenda_documento_dados(d, &n) && n == 2);
  legenda_documento_liberar(d);
  puts("legref_ass: ok");
  return 0;
}
