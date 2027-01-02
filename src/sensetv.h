// NUVIO SENSE — matriz de diagnostico local da TV (Onda 3 E).
// Modulo puro: zero SDL, zero TLS por thread, zero logs sensiveis.
#ifndef NV_SENSETV_H
#define NV_SENSETV_H

#include <stdint.h>
#include "ajustes.h"

#define SENSE_TV_LINHAS_MAX 7

typedef enum {
  SENSE_TV_NAO_MEDIDO = 0,
  SENSE_TV_CONFIRMADO = 1,
  SENSE_TV_INDISPONIVEL = 2
} SenseTvEstado;

typedef enum {
  SENSE_TV_EVID_NENHUMA = 0,
  SENSE_TV_EVID_BACKEND = 1,
  SENSE_TV_EVID_REPRODUCAO = 2,
  SENSE_TV_EVID_CONVERSAO = 3,
  SENSE_TV_EVID_REDE = 4
} SenseTvEvidencia;

typedef enum {
  SENSE_TV_CAT_VIDEO = 0,
  SENSE_TV_CAT_HDR_DV = 1,
  SENSE_TV_CAT_AUDIO = 2,
  SENSE_TV_CAT_DTS_ATMOS = 3,
  SENSE_TV_CAT_RAM_GPU = 4,
  SENSE_TV_CAT_REDE = 5,
  SENSE_TV_CAT_ADDONS = 6
} SenseTvCategoria;

typedef struct {
  SenseTvCategoria cat;
  SenseTvEstado    estado;
  SenseTvEvidencia evidencia;
  char             nome[64];
  char             resultado[64];
  char             valor[128];
  char             justificativa[160];
} SenseTvLinha;

typedef struct {
  int           nLinhas;
  SenseTvLinha  linhas[SENSE_TV_LINHAS_MAX];
  int           offline;
  int           addonsMedidos;
  int           addonsLentos;
  AjSensePacote pacote;
} SenseTvMatriz;

int sensetv_avaliar(SenseTvMatriz *out);

#endif
