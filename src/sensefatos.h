// OS DOIS FATOS QUE PEDEM A LISTA DE EPISODIOS (cards do Sense, 25/12/2026):
// "Temporada nova" e "Quase no fim". Um fio so, uma vez por dia e por perfil, le a
// grade das series que a pessoa viu por ultimo (o mesmo corpo da Agenda) e guarda a
// conclusao em disco. A Home nunca espera: faroldica_preparar pergunta se ja ha
// resposta e, quando ela chega, a geracao da dica sobe e a pergunta se repete.
#ifndef NV_SENSEFATOS_H
#define NV_SENSEFATOS_H
#include "agenda.h"
#define SF_MAX 8
enum { SF_NADA = 0, SF_TEMPORADA = 1, SF_FALTA = 2 };
typedef struct {
  int  tipo;              // SF_*
  char imdb[24];
  int  temporada, episodio;   // o episodio que o card oferece
  int  faltam, total;         // FALTA: quantos faltam e quantos a temporada tem
} SenseFato;
// A REGRA, pura. `v` = a grade; `visto` 1 nos ja vistos; (ultT, ultE) o ultimo visto,
// ha `dias` dias. Devolve SF_* e preenche `out` (menos o imdb).
int sensefatos_julgar(const AgEp *v, int n, const char *hoje, int ultT, int ultE, int dias, SenseFato *out);
// 1 = ha resposta de hoje para este perfil (mesmo que vazia). 0 = buscando.
int sensefatos_pronto(int perfil, int dia);
int sensefatos_ler(int perfil, SenseFato *out, int max);
int sensefatos_de(int perfil, const char *imdb, SenseFato *out);
void sensefatos_esquecer(void);
#endif
