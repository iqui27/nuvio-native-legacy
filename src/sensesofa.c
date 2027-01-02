// NUVIO SENSE — SESSAO MULTI-PERFIL NO SOFA E NOITE EM FAMILIA (Onda 3 Lote C).
// Ver sensesofa.h. Sem SDL, sem rede, sem TLS por thread e sem logs.
#include "sensesofa.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "faroltexto.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

_Static_assert(SENSE_SOFA_MAX == CONTA_PERFIL_MAX, "teto de perfis do sofa diverge");

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern int         farolsinal_modelo(FarolGosto *dst) __attribute__((weak_import));
extern uint16_t    farolsinal_dia_atual(void) __attribute__((weak_import));
extern void        farol_gosto_atualizado(void) __attribute__((weak_import));
extern void        farol_gosto_atualizado_fundo(void) __attribute__((weak_import));
extern const char *dados_dir(void) __attribute__((weak_import));
extern const char *sessao_usuario(void) __attribute__((weak_import));
extern const char *i18n(const char *s) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak farolsinal_modelo
#pragma weak farolsinal_dia_atual
#pragma weak farol_gosto_atualizado
#pragma weak farol_gosto_atualizado_fundo
#pragma weak dados_dir
#pragma weak sessao_usuario
#pragma weak i18n
extern int         farolsinal_modelo(FarolGosto *dst);
extern uint16_t    farolsinal_dia_atual(void);
extern void        farol_gosto_atualizado(void);
extern void        farol_gosto_atualizado_fundo(void);
extern const char *dados_dir(void);
extern const char *sessao_usuario(void);
extern const char *i18n(const char *s);
#endif

static const char *sofaTr(const char *s) {
  return (i18n && s) ? i18n(s) : s;
}

// Ordem: trava da sessão de perfil -> sofaMx. O logout invalida nessa ordem.
static pthread_mutex_t sofaMx = PTHREAD_MUTEX_INITIALIZER;
static pthread_t       sofaTh;
static int             sofaThAtivo;
static int             sofaSincrono;
static void (*sofaAoAbrir)(int indice, const char *caminho);

static struct {
  int                 ativo;
  uint64_t            sessao;
  unsigned            participantes;
  int                 familia;
  int                 infantil;
  int                 combinacao;
  int                 carregando;
  uint64_t            gen;
  char                dono[64];
  char                usuario[80];
  int                 nProj;
  SensePerfilProj     proj[SENSE_SOFA_MAX];
  SenseSofaPartEstado estado[SENSE_SOFA_MAX];
} S;

typedef struct {
  uint64_t            gen;
  uint64_t            sessao;
  unsigned            participantes;
  int                 ativoPerfil;
  uint16_t            dia;
  char                dono[64];
  char                usuario[80];
  char                dir[512];
  int                 temAtivoProj;
  SensePerfilProj     ativoProj;
  SenseSofaPartEstado initEstado[SENSE_SOFA_MAX];
  int                 sincrono;
} SofaJob;

static void joinWorkerLocked(void) {
  while (sofaThAtivo) {
    pthread_t th = sofaTh;
    sofaThAtivo = 0;
    pthread_mutex_unlock(&sofaMx);
    pthread_join(th, NULL);
    pthread_mutex_lock(&sofaMx);
  }
}

static void projDeAfin(const FarolGosto *g, int dim, const FarolAfin *arr,
                       int cap, uint16_t dia, SenseAfinProj *dst, int *nOut) {
  int i, n = 0;
  for (i = 0; i < cap; i++) {
    int32_t w;
    if (!arr[i].id) continue;
    w = farolgosto_peso(g, dim, arr[i].id, dia);
    if (!w) continue;
    if (w > 32767) w = 32767;
    if (w < -32768) w = -32768;
    dst[n].id = arr[i].id;
    dst[n].peso = (int16_t)w;
    n++;
  }
  *nOut = n;
}

static void projetarGosto(const FarolGosto *g, int indice, uint16_t dia,
                          SensePerfilProj *out) {
  memset(out, 0, sizeof *out);
  out->indice = indice;
  projDeAfin(g, FG_DIM_GENERO,  g->genero,  FG_GENERO_N,  dia, out->gen,  &out->nGen);
  projDeAfin(g, FG_DIM_TEMA,    g->tema,    FG_TEMA_N,    dia, out->tema, &out->nTema);
  projDeAfin(g, FG_DIM_DECADA,  g->decada,  FG_DECADA_N,  dia, out->dec,  &out->nDec);
  projDeAfin(g, FG_DIM_IDIOMA,  g->idioma,  FG_IDIOMA_N,  dia, out->idi,  &out->nIdi);
  projDeAfin(g, FG_DIM_DURACAO, g->duracao, FG_DURACAO_N, dia, out->dur,  &out->nDur);
}

static SenseSofaPartEstado estadoIneligivel(int idx) {
  int i, pos = -1, n;
  if (perfil_infantil(idx)) return SOFA_PART_INFANTIL;
  if (!perfis_trava_confirmada(idx))
    return SOFA_PART_PROTEGIDO;
  n = perfis_n();
  for (i = 0; i < n; i++) {
    const ContaPerfil *cp = perfis_item(i);
    if (cp && cp->indice == idx) { pos = i; break; }
  }
  if (pos >= 0 && perfis_acao(pos) == PERFIL_ACAO_PIN)
    return SOFA_PART_PROTEGIDO;
  return SOFA_PART_INDISPONIVEL;
}

static int identidadeIgual(const char *donoEsp, const char *usrEsp) {
  const char *dNow = perfis_dono();
  const char *uNow = sessao_usuario ? sessao_usuario() : "";
  if (strcmp(donoEsp, dNow ? dNow : "")) return 0;
  if (strcmp(usrEsp, uNow ? uNow : "")) return 0;
  return 1;
}

static int lerProjArquivo(int idx, const char *dir, uint16_t dia,
                          uint64_t sessao, uint64_t gen,
                          SensePerfilProj *out, SenseSofaPartEstado *estOut) {
  char arq[64], cam[640];
  char *buf;
  struct stat st;
  FILE *f;
  size_t nr;
  FarolGosto gTmp;
  void (*aoAbrir)(int, const char *);
  int rc, ok = 0;

  *estOut = SOFA_PART_SEM_GOSTO;
  if (!dir || !dir[0]) return 0;
  if (!perfis_sessao_atual(sessao) || !perfis_sofa_elegivel(idx)) {
    *estOut = estadoIneligivel(idx);
    return 0;
  }
  pthread_mutex_lock(&sofaMx);
  ok = (S.gen == gen && S.ativo);
  aoAbrir = sofaAoAbrir;
  pthread_mutex_unlock(&sofaMx);
  if (!ok) return 0;

  if (farolgosto_nome((uint16_t)idx, arq, sizeof arq) != 0) return 0;
  if (snprintf(cam, sizeof cam, "%s/%s", dir, arq) >= (int)sizeof cam) return 0;

  // Ultima barreira antes da abertura fisica: bloqueado/infantil jamais passa.
  if (!perfis_sofa_elegivel(idx) || perfil_infantil(idx)) {
    *estOut = estadoIneligivel(idx);
    return 0;
  }
  if (aoAbrir) aoAbrir(idx, cam);
  if (stat(cam, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
      st.st_size > (off_t)(FAROL_GOSTO_TXT_MAX + 64))
    return 0;

  buf = malloc((size_t)st.st_size + 1);
  if (!buf) return 0;
  f = fopen(cam, "rb");
  if (!f) { free(buf); return 0; }
  nr = fread(buf, 1, (size_t)st.st_size, f);
  fclose(f);
  buf[nr] = 0;

  memset(&gTmp, 0, sizeof gTmp);
  rc = farolgosto_ler(&gTmp, buf, nr);
  memset(buf, 0, nr + 1);
  free(buf);

  // Confere pertencimento do arquivo ao perfil selecionado e volume minimo.
  if (rc == 0 && gTmp.perfil == (uint16_t)idx && gTmp.titulos > 0) {
    projetarGosto(&gTmp, idx, dia, out);
    *estOut = SOFA_PART_OK;
    ok = 1;
  } else {
    *estOut = SOFA_PART_SEM_GOSTO;
    ok = 0;
  }
  memset(&gTmp, 0, sizeof gTmp);
  return ok;
}

static void rodarJob(SofaJob *j) {
  SensePerfilProj proj[SENSE_SOFA_MAX];
  SenseSofaPartEstado est[SENSE_SOFA_MAX];
  int nProj = 0, idx, publicado = 0, i;

  memcpy(est, j->initEstado, sizeof est);
  if (j->temAtivoProj) {
    proj[nProj++] = j->ativoProj;
    est[j->ativoPerfil - 1] = SOFA_PART_OK;
  }

  for (idx = 1; idx <= SENSE_SOFA_MAX; idx++) {
    SenseSofaPartEstado pe = SOFA_PART_LIVRE;
    SensePerfilProj pr;
    if (!(j->participantes & (1u << (idx - 1)))) continue;
    if (idx == j->ativoPerfil) continue;
    if (est[idx - 1] != SOFA_PART_LIVRE && est[idx - 1] != SOFA_PART_OK) continue;
    if (lerProjArquivo(idx, j->dir, j->dia, j->sessao, j->gen, &pr, &pe)) {
      if (nProj < SENSE_SOFA_MAX) proj[nProj++] = pr;
      memset(&pr, 0, sizeof pr);
    }
    est[idx - 1] = pe;
  }

  if (!perfis_sessao_travar(j->sessao)) {
    memset(proj, 0, sizeof proj);
    return;
  }
  pthread_mutex_lock(&sofaMx);
  if (S.gen == j->gen && S.ativo && S.sessao == j->sessao &&
      identidadeIgual(j->dono, j->usuario) &&
      !perfil_infantil_ativo()) {
    int nOut = 0;
    for (i = 0; i < nProj; i++) {
      int pIdx = proj[i].indice;
      if (!(S.participantes & (1u << (pIdx - 1)))) continue;
      if (!perfis_sofa_elegivel(pIdx)) {
        S.estado[pIdx - 1] = estadoIneligivel(pIdx);
        S.participantes &= ~(1u << (pIdx - 1));
        continue;
      }
      S.proj[nOut++] = proj[i];
    }
    for (idx = 1; idx <= SENSE_SOFA_MAX; idx++) {
      if (S.participantes & (1u << (idx - 1)))
        S.estado[idx - 1] = est[idx - 1];
    }
    S.nProj = nOut;
    S.combinacao = (nOut >= 2);
    S.carregando = 0;
    publicado = 1;
  } else if (S.gen == j->gen && S.sessao == j->sessao) {
    S.carregando = 0;
  }
  pthread_mutex_unlock(&sofaMx);
  perfis_sessao_destravar();

  memset(proj, 0, sizeof proj);
  if (publicado && !j->sincrono && farol_gosto_atualizado_fundo)
    farol_gosto_atualizado_fundo();
}

static void *fioSofa(void *arg) {
  SofaJob *j = (SofaJob *)arg;
  rodarJob(j);
  memset(j, 0, sizeof *j);
  free(j);
  return NULL;
}

int sensesofa_definir(uint64_t sessao, unsigned participantes, int familia) {
  int i, idx, temCrianca = 0, temOutros = 0, activeOk = 0;
  int ativo = perfis_ativo();
  const char *d = perfis_dono(), *u = sessao_usuario ? sessao_usuario() : "";
  const char *dir = dados_dir ? dados_dir() : "";
  uint16_t dia = (uint16_t)(farolsinal_dia_atual ? farolsinal_dia_atual() : 0);
  SenseSofaPartEstado initEst[SENSE_SOFA_MAX];
  SensePerfilProj activeProj;
  uint64_t jobGen;
  SofaJob *job = NULL;
  int sinc, lancouFio = 0;

  if (!sessao || !perfis_sessao_atual(sessao)) return 0;

  participantes &= ((1u << SENSE_SOFA_MAX) - 1u);
  unsigned partEfetivos = participantes;
  if (!participantes && !familia) {
    int estava;
    pthread_mutex_lock(&sofaMx);
    estava = S.ativo;
    S.gen++;
    joinWorkerLocked();
    memset(&S, 0, sizeof S);
    S.gen++;
    pthread_mutex_unlock(&sofaMx);
    if (estava && farol_gosto_atualizado) farol_gosto_atualizado();
    return 1;
  }

  if (perfil_infantil_ativo()) temCrianca = 1;
  memset(initEst, 0, sizeof initEst);
  memset(&activeProj, 0, sizeof activeProj);

  for (idx = 1; idx <= SENSE_SOFA_MAX; idx++) {
    if (!(participantes & (1u << (idx - 1)))) continue;
    if (perfil_infantil(idx)) {
      temCrianca = 1;
      partEfetivos &= ~(1u << (idx - 1));
      initEst[idx - 1] = SOFA_PART_INFANTIL;
      continue;
    }
    if (!perfis_sofa_elegivel(idx)) {
      partEfetivos &= ~(1u << (idx - 1));
      initEst[idx - 1] = estadoIneligivel(idx);
      continue;
    }
    if (idx != ativo) temOutros = 1;
  }

  if (!temCrianca && ativo >= 1 && ativo <= SENSE_SOFA_MAX &&
      (partEfetivos & (1u << (ativo - 1))) &&
      initEst[ativo - 1] == SOFA_PART_LIVRE) {
    FarolGosto gTmp;
    if (farolsinal_modelo && farolsinal_modelo(&gTmp) &&
        gTmp.perfil == (uint16_t)ativo && gTmp.titulos > 0) {
      projetarGosto(&gTmp, ativo, dia, &activeProj);
      initEst[ativo - 1] = SOFA_PART_OK;
      activeOk = 1;
    } else {
      initEst[ativo - 1] = SOFA_PART_SEM_GOSTO;
    }
    memset(&gTmp, 0, sizeof gTmp);
  }

  pthread_mutex_lock(&sofaMx);
  if (!perfis_sessao_atual(sessao)) goto sessaoObsoleta;
  S.gen++;
  joinWorkerLocked();
  if (!perfis_sessao_atual(sessao)) goto sessaoObsoleta;
  S.ativo = 1;
  S.sessao = sessao;
  S.participantes = partEfetivos;
  S.familia = familia ? 1 : 0;
  S.infantil = temCrianca;
  S.combinacao = 0;
  S.carregando = (!temCrianca && temOutros);
  S.nProj = 0;
  if (!temCrianca && activeOk) S.proj[S.nProj++] = activeProj;
  memcpy(S.estado, initEst, sizeof S.estado);
  snprintf(S.dono, sizeof S.dono, "%s", d ? d : "");
  snprintf(S.usuario, sizeof S.usuario, "%s", u ? u : "");
  S.gen++;
  jobGen = S.gen;
  sinc = sofaSincrono;

  if (!temCrianca && temOutros) {
    job = calloc(1, sizeof *job);
    if (job) {
      job->gen = jobGen;
      job->sessao = sessao;
      job->participantes = partEfetivos;
      job->ativoPerfil = ativo;
      job->dia = dia;
      snprintf(job->dono, sizeof job->dono, "%s", S.dono);
      snprintf(job->usuario, sizeof job->usuario, "%s", S.usuario);
      snprintf(job->dir, sizeof job->dir, "%s", dir ? dir : "");
      job->temAtivoProj = activeOk;
      job->ativoProj = activeProj;
      memcpy(job->initEstado, initEst, sizeof job->initEstado);
      job->sincrono = sinc;
    } else {
      S.carregando = 0;
    }
  }
  if (job && !sinc) {
    if (pthread_create(&sofaTh, NULL, fioSofa, job) == 0) {
      sofaThAtivo = 1;
      lancouFio = 1;
      job = NULL; // ownership transferred to worker
    } else {
      S.carregando = 0;
      free(job);
      job = NULL;
    }
  }
  pthread_mutex_unlock(&sofaMx);
  memset(&activeProj, 0, sizeof activeProj);

  if (job && sinc) {
    rodarJob(job);
    memset(job, 0, sizeof *job);
    free(job);
  }
  if (!lancouFio && farol_gosto_atualizado) farol_gosto_atualizado();
  (void)i;
  return 1;

sessaoObsoleta:
  pthread_mutex_unlock(&sofaMx);
  memset(&activeProj, 0, sizeof activeProj);
  return 0;
}

int sensesofa_ativo(void) {
  int r;
  pthread_mutex_lock(&sofaMx);
  r = S.ativo && perfis_sessao_atual(S.sessao);
  pthread_mutex_unlock(&sofaMx);
  return r;
}

int sensesofa_familia_ativa(void) {
  int r;
  pthread_mutex_lock(&sofaMx);
  r = S.ativo && S.familia && perfis_sessao_atual(S.sessao);
  pthread_mutex_unlock(&sofaMx);
  return r;
}

int sensesofa_tem_combinacao(void) {
  int r;
  pthread_mutex_lock(&sofaMx);
  r = S.ativo && S.combinacao && !S.infantil && S.nProj >= 2 &&
      perfis_sessao_atual(S.sessao);
  pthread_mutex_unlock(&sofaMx);
  return r;
}

int sensesofa_obter(SenseSofa *out) {
  int ok;
  if (!out) return 0;
  memset(out, 0, sizeof *out);
  pthread_mutex_lock(&sofaMx);
  ok = S.ativo && perfis_sessao_atual(S.sessao);
  if (ok) {
    out->sessao = S.sessao;
    out->participantes = S.participantes;
    out->familia = S.familia;
  }
  pthread_mutex_unlock(&sofaMx);
  return ok;
}

int sensesofa_carregando(void) {
  int r;
  pthread_mutex_lock(&sofaMx);
  r = S.ativo && S.carregando;
  pthread_mutex_unlock(&sofaMx);
  return r;
}

SenseSofaPartEstado sensesofa_participante_estado(int indice) {
  SenseSofaPartEstado r = SOFA_PART_LIVRE;
  if (indice < 1 || indice > SENSE_SOFA_MAX) return SOFA_PART_INDISPONIVEL;
  pthread_mutex_lock(&sofaMx);
  r = S.estado[indice - 1];
  pthread_mutex_unlock(&sofaMx);
  return r;
}

int sensesofa_explicacao(char *dst, size_t cap) {
  char nomes[SENSE_SOFA_MAX][64];
  int nNomes = 0, i, j, nP, fam, inf, atv, comb;
  int idxs[SENSE_SOFA_MAX];

  if (!dst || !cap) return 0;
  dst[0] = 0;

  pthread_mutex_lock(&sofaMx);
  atv = S.ativo && perfis_sessao_atual(S.sessao);
  comb = S.combinacao;
  fam = S.familia;
  inf = S.infantil;
  nP = comb && !inf ? S.nProj : 0;
  for (i = 0; i < nP && i < SENSE_SOFA_MAX; i++) idxs[i] = S.proj[i].indice;
  pthread_mutex_unlock(&sofaMx);

  if (!atv) return 0;
  if (!inf && comb && nP >= 2) {
    int total = perfis_n();
    for (i = 0; i < nP; i++) {
      const char *nm = NULL;
      for (j = 0; j < total; j++) {
        const ContaPerfil *cp = perfis_item(j);
        if (cp && cp->indice == idxs[i]) { nm = cp->nome; break; }
      }
      if (nm && nm[0]) snprintf(nomes[nNomes++], sizeof nomes[0], "%s", nm);
    }
    if (nNomes == 2) {
      snprintf(dst, cap, sofaTr(FT_SENSE_SOFA_COMBINA_DOIS), nomes[0], nomes[1]);
      return 1;
    }
    if (nNomes >= 3) {
      snprintf(dst, cap, sofaTr(FT_SENSE_SOFA_COMBINA_MAIS), nomes[0], nNomes - 1);
      return 1;
    }
  }
  if (fam) {
    snprintf(dst, cap, "%s", sofaTr(FT_SENSE_FAMILIA_ATIVA));
    return 1;
  }
  return 0;
}

void sensesofa_politica_copiar(SensePoliticaSnap *snap) {
  int i;
  if (!snap) return;
  memset(snap, 0, sizeof *snap);
  snap->pol.perfis = snap->buf;
  pthread_mutex_lock(&sofaMx);
  if (S.ativo && perfis_sessao_atual(S.sessao)) {
    snap->pol.familia = S.familia;
    snap->pol.infantil = S.infantil || perfil_infantil_ativo();
    if (!snap->pol.infantil && S.combinacao && S.nProj >= 2) {
      snap->pol.nPerfis = S.nProj > SENSE_SOFA_MAX ? SENSE_SOFA_MAX : S.nProj;
      for (i = 0; i < snap->pol.nPerfis; i++) snap->buf[i] = S.proj[i];
    }
  } else if (perfil_infantil_ativo()) {
    snap->pol.infantil = 1;
  }
  pthread_mutex_unlock(&sofaMx);
}

void sensesofa_reavaliar(void) {
  int mud = 0, i, idx;
  while (!perfis_sessao_travar(perfis_sessao_geracao())) {}
  pthread_mutex_lock(&sofaMx);
  if (!S.ativo) goto fim;
  if (!perfis_sessao_atual(S.sessao) || !identidadeIgual(S.dono, S.usuario)) {
    uint64_t gen = S.gen + 1;
    memset(&S, 0, sizeof S);
    S.gen = gen;
    mud = 1;
    goto fim;
  }
  if (perfil_infantil_ativo()) {
    if (!S.infantil || S.nProj > 0 || S.carregando) {
      S.infantil = 1;
      S.carregando = 0;
      S.nProj = 0;
      S.combinacao = 0;
      S.gen++;
      mud = 1;
    }
  } else {
    int nOut = 0;
    for (idx = 1; idx <= SENSE_SOFA_MAX; idx++) {
      if (!(S.participantes & (1u << (idx - 1)))) continue;
      if (!perfis_sofa_elegivel(idx)) {
        S.estado[idx - 1] = estadoIneligivel(idx);
        S.participantes &= ~(1u << (idx - 1));
        mud = 1;
      }
    }
    for (i = 0; i < S.nProj; i++) {
      int pIdx = S.proj[i].indice;
      if (!(S.participantes & (1u << (pIdx - 1)))) { mud = 1; continue; }
      S.proj[nOut++] = S.proj[i];
    }
    S.nProj = nOut;
    S.combinacao = (!S.infantil && nOut >= 2);
    if (mud && !S.carregando) S.gen++;
  }
fim:
  pthread_mutex_unlock(&sofaMx);
  perfis_sessao_destravar();
  if (mud && farol_gosto_atualizado_fundo) farol_gosto_atualizado_fundo();
}

void sensesofa_encerrar(void) {
  pthread_mutex_lock(&sofaMx);
  S.gen++;
  joinWorkerLocked();
  memset(&S, 0, sizeof S);
  pthread_mutex_unlock(&sofaMx);
}

void sensesofa_teste_sincrono(int on) {
  pthread_mutex_lock(&sofaMx);
  sofaSincrono = on ? 1 : 0;
  pthread_mutex_unlock(&sofaMx);
}

void sensesofa_teste_ao_abrir(void (*fn)(int indice, const char *caminho)) {
  pthread_mutex_lock(&sofaMx);
  sofaAoAbrir = fn;
  pthread_mutex_unlock(&sofaMx);
}
