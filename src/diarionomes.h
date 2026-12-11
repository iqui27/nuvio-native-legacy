#ifndef NV_DIARIONOMES_H
#define NV_DIARIONOMES_H
#include "diario.h"

// Variantes tipadas (DIARIO_FILME / DIARIO_SERIE, ou 0 quando incerto).
// Evitam que um filme e uma serie/anime que colidem no mesmo id (ex.: #524)
// sobrescrevam o titulo e a capa um do outro no cache de nomes.
void diario_nome_definir_tipo(const char *id, char tipo, const char *titulo, int ano, const char *poster);
int  diario_nome_tipo(const char *id, char tipo, char *titulo, size_t tamTitulo, int *ano,
                      char *poster, size_t tamPoster);
#endif
