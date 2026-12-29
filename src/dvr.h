#ifndef NV_DVR_H
#define NV_DVR_H

#include <stddef.h>
#include <time.h>

typedef enum {
  DVR_AG_PENDENTE = 0,
  DVR_AG_GRAVANDO = 1,
  DVR_AG_CONCLUIDO = 2,
  DVR_AG_CANCELADO = 3,
  DVR_AG_ERRO = 4
} DvrAgEstado;

typedef enum {
  DVR_SMB_NAO_CONFIGURADO = 0,
  DVR_SMB_PENDENTE = 1,
  DVR_SMB_ENVIADO = 2,
  DVR_SMB_ERRO = 3,
  DVR_SMB_REMOVIDO = 4
} DvrSmbEstado;

typedef struct {
  char canalId[96];
  char canalNome[128];
  char titulo[160];
  time_t ini;
  time_t fim;
  int manterN;
  int estado;       // DvrAgEstado
  int slotId;       // slot ativo em proxyts_dvr_* (>0 quando gravando)
  char arquivo[512];
  char erroMsg[160];
  int nPartes;      // partes com dados em `arquivo`, para as achar sem o pendrive
  int doArquivo;    // 1 = baixa do arquivo do canal, depois que o programa terminar
  unsigned long long bytes; int durS, feitoS;   // so na consulta: o que ja chegou (feitoS 0 = nao se sabe)
} DvrAgendamento;

typedef struct {
  char id[96];
  char canalId[96];
  char canalNome[128];
  char titulo[160];
  char arquivoLocal[512];
  char caminhoSmb[512];
  time_t ini;
  time_t fim;
  unsigned long long bytes;
  int manterN;
  int smbEstado;    // DvrSmbEstado
  int smbTentativas;
  char erroSmb[160];
} DvrGravacao;

typedef struct {
  int (*testar)(const char *host, const char *share, const char *user,
                const char *pass, char *msg, size_t n);
  int (*enviar)(const char *localPath, const char *remoteName, const char *host,
                const char *share, const char *user, const char *pass,
                char *remoteOut, size_t nout, char *err, size_t nerr);
  int (*apagar)(const char *remoteName, const char *host, const char *share,
                const char *user, const char *pass, char *err, size_t nerr);
} DvrSmbOps;

// API congelada
int dvr_suportado(char *motivo, size_t n);
int dvr_agendar(const char *canalId, const char *canalNome, const char *titulo,
                time_t ini, time_t fim, int manterN);
int dvr_cancelar(const char *canalId, time_t ini);
// GUARDAR O QUE JA PASSOU (D-20, D-21): do arquivo do canal. Para um programa que ainda
// vai passar (D-19), espera ele terminar.
int dvr_guardar_arquivo(const char *canalId, const char *canalNome, const char *titulo, time_t ini, time_t fim);
// O endereco do trecho no arquivo do canal, posto por app.c (guia_canal_arquivo_url).
void dvr_definir_arquivo(int (*fn)(const char *canalId, time_t ini, time_t fim, int ts, char *url, size_t nu, char *cabs, size_t nc));
// 1 = a conta esta em uso agora: nao comeca a baixar do arquivo (uma conexao so).
void dvr_definir_ocupado(int (*fn)(const char *canalId));
int dvr_agendado(const char *canalId, time_t ini);
int dvr_smb_configurar(const char *host, const char *share, const char *user, const char *pass);
int dvr_smb_definir_campo(int campo, const char *val);
int dvr_smb_testar(char *msg, size_t n);
void dvr_passo(void);

// Consulta, retencao, espelhamento e ganchos
int dvr_listar_agendados(DvrAgendamento *out, int max);
int dvr_listar_gravacoes(DvrGravacao *out, int max);
int dvr_apagar_gravacao(const char *id);
int dvr_smb_info(char *host, size_t nhost, char *share, size_t nshare,
                 char *user, size_t nuser, int *temPass);
int dvr_smb_limpar(void);

// 1 = as proximas gravacoes ficam nesta TV mesmo com um pendrive conectado.
void dvr_definir_so_tv(int so);
void dvr_definir_pasta(const char *pasta);
const char *dvr_pasta(void);
void dvr_definir_resolvedor(int (*resolver)(const char *canalId, char *url, size_t nurl));
void dvr_definir_agora(time_t (*agoraFn)(void));
void dvr_smb_definir_ops(const DvrSmbOps *ops);
// As pastas que o servidor WebDAV configurado mostra na raiz. BLOQUEIA: fio proprio.
typedef struct { char nome[96]; } DvrPasta;
int dvr_rede_pastas(DvrPasta *out, int max, char *err, size_t nerr);
void dvr_reiniciar_estado(void);

#endif
