// NUVIO SENSE — REGRAS PERMANENTES POR PERFIL E FRASE EDITAVEL (Onda 3 Lote D).
//
// Persistencia atomica local em `sense-regras-p<N>.txt` (formato SR 1) apenas
// com mascara binaria e enumeracoes fechadas — nunca grava frases cruas,
// nomes pessoais, URLs ou historico em disco. Zero TLS por thread, zero logs.
#ifndef NV_SENSEREGRAS_H
#define NV_SENSEREGRAS_H

#include <stddef.h>
#include <stdint.h>

enum {
  SR_F_SEM_TERROR        = (1u << 0),
  SR_F_FILME_ATE_105     = (1u << 1),
  SR_F_SEM_ANIME         = (1u << 2),
  SR_F_SEM_SERIES_LONGAS = (1u << 3),
  SR_F_PREFIRO_DUBLADO   = (1u << 4),
  SR_F_TODAS             = 0x1Fu
};

typedef enum {
  SR_GEN_NENHUM = 0,
  SR_GEN_ACAO,
  SR_GEN_AVENTURA,
  SR_GEN_ANIMACAO,
  SR_GEN_ANIME,
  SR_GEN_COMEDIA,
  SR_GEN_CRIME,
  SR_GEN_DOCUMENTARIO,
  SR_GEN_DRAMA,
  SR_GEN_FAMILIA,
  SR_GEN_FANTASIA,
  SR_GEN_FICCAO,
  SR_GEN_ROMANCE,
  SR_GEN_SUSPENSE,
  SR_GEN_TERROR,
  SR_GEN_MAX
} SenseGeneroCanon;

typedef enum {
  SR_POL_NENHUMA = 0,
  SR_POL_PREFERIR = 1,
  SR_POL_EXCLUIR = 2
} SenseRegraPolaridade;

typedef enum {
  SR_TIPO_QUALQUER = 0,
  SR_TIPO_FILME = 1,
  SR_TIPO_SERIE = 2
} SenseRegraTipo;

typedef enum {
  SR_AUDIO_QUALQUER = 0,
  SR_AUDIO_DUBLADO = 1,
  SR_AUDIO_ORIGINAL = 2
} SenseRegraAudio;

typedef struct {
  uint8_t  ativa;
  uint8_t  genero;        // SenseGeneroCanon
  uint8_t  polaridade;    // SenseRegraPolaridade
  uint8_t  tipo;          // SenseRegraTipo
  uint16_t maxMinutos;    // 0 = sem limite; senao 15..300
  uint8_t  maxTemporadas; // 0 = sem limite; senao 1..20
  uint8_t  audio;         // SenseRegraAudio
} SenseRegraLivre;

typedef struct {
  uint32_t        flags;
  SenseRegraLivre livre;
} SenseRegras;

int         senseregras_ler(int perfil, SenseRegras *out);
int         senseregras_ativas(SenseRegras *out);
uint64_t    senseregras_revisao(void);
int         senseregras_compilar(const char *frase, SenseRegraLivre *out);
int         senseregras_compilar_ex(const char *frase, SenseRegraLivre *out,
                                    int *parcialOut);
int         senseregras_reconstruir(const SenseRegraLivre *r, char *dst, size_t cap);
int         senseregras_gravar(int perfil, uint64_t sessao, const SenseRegras *nova);
void        senseregras_apagar_perfil(int perfil);
void        senseregras_esquecer(void);
const char *senseregras_genero_chave(int genero);

#endif
