#ifndef NV_EDREMOTO_H
#define NV_EDREMOTO_H

#include <stddef.h>
#include <time.h>

typedef struct {
  char id[96];
  char nome[128];
  char logo[512];
  int ordem;
  int oculto;
  int modificado;
} EdremotoCanalEdicao;

// API congelada
int  edremoto_gerar_codigo(char *codigo, size_t n, time_t *expiraEm);
int  edremoto_ativo(void);
int  edremoto_aplicar_lote(const char *json, int autoCommit);
void edremoto_encerrar(void);

// Resgate de codigo unico, modo Commit / Auto-commit e consulta de edicoes
int  edremoto_resgatar_codigo(const char *codigo);
int  edremoto_codigo_atual(char *codigo, size_t n, time_t *expiraEm, int *usado);
int  edremoto_commit(void);
int  edremoto_descartar(void);
int  edremoto_pendentes(void);

int  edremoto_obter_edicao(const char *canalId, EdremotoCanalEdicao *out);
int  edremoto_obter_pendencia(const char *canalId, EdremotoCanalEdicao *out);
int  edremoto_listar_edicoes(EdremotoCanalEdicao *out, int max);
int  edremoto_ordem(char ids[][96], int max);
int  edremoto_embelezar_nome(const char *orig, char *dst, size_t n);

void edremoto_definir_agora(time_t (*agoraFn)(void));
void edremoto_reiniciar_estado(void);

#endif
