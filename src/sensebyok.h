// NUVIO SENSE — provedores BYOK opcionais, armazenamento privado 0600 e adaptadores (Onda 3 F1).
// Sem armazenamento local por fio; zero logs de chave, frase, URL ou segredo.
#ifndef NV_SENSEBYOK_H
#define NV_SENSEBYOK_H

#include <stddef.h>
#include <stdint.h>

#define SENSE_BYOK_CHAVE_MAX   512
#define SENSE_BYOK_CAND_MAX     12
#define SENSE_BYOK_BLOCOS_MAX    4
#define SENSE_BYOK_TITULOS_MAX   5
#define SENSE_BYOK_SUGESTOES_MAX 4

typedef enum {
  SENSE_BYOK_SERVIDOR = 0,
  SENSE_BYOK_GEMINI = 1,
  SENSE_BYOK_OPENAI = 2,
  SENSE_BYOK_CLAUDE = 3,
  SENSE_BYOK_GROQ = 4,
  SENSE_BYOK_N = 5
} SenseByokProvedor;

typedef struct {
  char url[192];
  char cabBuf[4][640];
  const char *cabPtrs[5];
  char corpo[6144];
  size_t nCorpo;
} SenseByokReq;

typedef struct {
  char ref[8];
  char imdb[64];
  char tipo[8];
  char titulo[160];
  char ano[12];
  char nota[16];
  int  catIndice;
} SenseByokCandidato;

typedef struct {
  char tipo[16];
  char titulo[96];
  char corpo[640];
  int  nRefs;
  int  refs[SENSE_BYOK_TITULOS_MAX];
} SenseByokBlocoOut;

typedef struct {
  char              intencao[32];
  char              fala[280];
  int               nBlocos;
  SenseByokBlocoOut blocos[SENSE_BYOK_BLOCOS_MAX];
  int               nSugestoes;
  char              sugestoes[SENSE_BYOK_SUGESTOES_MAX][80];
} SenseByokRespostaOut;

int               sensebyok_disponivel(void);
int               sensebyok_carregar(void);
SenseByokProvedor sensebyok_provedor(void);
int               sensebyok_definir_provedor(SenseByokProvedor prov);
int               sensebyok_tem_chave(SenseByokProvedor prov);
const char       *sensebyok_mascara(SenseByokProvedor prov);
int               sensebyok_chave_valida(const char *chave);
int               sensebyok_definir_chave(SenseByokProvedor prov, const char *chave);
int               sensebyok_apagar_chave(SenseByokProvedor prov);
void              sensebyok_esquecer_tudo(void);
uint64_t          sensebyok_revisao(void);

int               sensebyok_copiar_chave_interna(SenseByokProvedor prov, char *dst,
                                                 size_t cap, uint64_t *revOut);

int               sensebyok_ipc_abrir(void);
void              sensebyok_ipc_fechar(void);
int               sensebyok_ipc_ativo(void);
int               sensebyok_ipc_caminho(char *dst, size_t cap);
int               sensebyok_ipc_consumir(SenseByokProvedor prov, int *leuOut);

int               sensebyok_montar_envelope(SenseByokProvedor prov,
                                            const char *chave,
                                            const char *frase,
                                            const char *idioma,
                                            const char *restricoesJson,
                                            const SenseByokCandidato *cands,
                                            int nCands,
                                            SenseByokReq *outReq);
void              sensebyok_limpar_req(SenseByokReq *req);

int               sensebyok_extrair_texto_provedor(SenseByokProvedor prov,
                                                   const char *json, size_t len,
                                                   char *outTxt, size_t cap);
int               sensebyok_validar_resposta(const char *txtJson,
                                             const SenseByokCandidato *cands,
                                             int nCands,
                                             SenseByokRespostaOut *out);

void              sensebyok_teste_uid_forcado(long uid);

#endif
