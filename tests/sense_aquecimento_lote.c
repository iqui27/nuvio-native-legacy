#include "../src/simkl.c"

int sense_teste_ler_lote_simkl(const char *json, FarolNotaSync **notas,
                              char *cursor, size_t cap, int *completo) {
  return lerLoteNotas(json, notas, cursor, cap, completo);
}
