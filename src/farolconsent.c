// FAROLCONSENT — consentimento explicito por perfil para o compositor LLM
// (issue 53). Sem SDL, sem rede, sem armazenamento por thread, sem log de titulo/perfil.
#include "farolconsent.h"
#include <ctype.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define FC_PERFIL_MAX 8

// Ganchos fracos dos modulos do app: na build completa as definicoes fortes
// vencem; em testes isolados os padroes seguros permitem linkar sem SDL.
__attribute__((weak)) int  perfis_ativo(void) { return 1; }
__attribute__((weak)) uint64_t perfis_sessao_geracao(void) { return 0; }
__attribute__((weak)) const char *sessao_usuario(void) { return ""; }
__attribute__((weak)) unsigned long long trakt_credencial_geracao(void) { return 0; }
__attribute__((weak)) int trakt_sessao_e_morta(void) { return 0; }
__attribute__((weak)) int trakt_nota_vinculo(int perfil, char *v) { (void)perfil; (void)v; return 0; }
__attribute__((weak)) int trakt_conta_assinatura(char out[65]) { (void)out; return 0; }
__attribute__((weak)) int  perfil_infantil_ativo(void) { return 0; }
__attribute__((weak)) int  perfil_infantil(int idx) { (void)idx; return 0; }
__attribute__((weak)) int  perfil_ajustes_travados(int idx) { (void)idx; return 0; }
__attribute__((weak)) int  farolsinal_recomendar(void) { return 1; }
__attribute__((weak)) void farolcompor_definir_consentimento(int consentiu) { (void)consentiu; }
// O player e opcional nos alvos de bancada. Revogar IA geral tambem
// encerra o envio de falas. Nunca chamar segurando a trava de consentimento.
__attribute__((weak)) void ialegtrad_revogar_ia(void) {}

__attribute__((weak)) const char *dados_dir(void) { return ""; }
__attribute__((weak)) char *dados_ler(const char *nome) { (void)nome; return NULL; }
__attribute__((weak)) int   dados_gravar(const char *nome, const char *conteudo) {
  (void)nome; (void)conteudo; return 0;
}
__attribute__((weak)) int   dados_apagar(const char *nome) { (void)nome; return 0; }
__attribute__((weak)) void  dados_fs_travar(void) {}
__attribute__((weak)) void  dados_fs_liberar(void) {}
__attribute__((weak)) void  dados_marcar_sujo(int leve) { (void)leve; }

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
// Serializa a leitura/publicacao com exclusoes feitas pelo fio de perfis.
// Ordem fixa: loja, depois trava. Sem travar perfis ou chamar a UI sob loja.
static pthread_mutex_t loja = PTHREAD_MUTEX_INITIALIZER;
static unsigned long long contaAtiva;
static int  perfilAtivo;
static int  estadoAtivo = FAROL_CONSENT_NAO_PERGUNTADO;
static char pastaOverride[512];

static pthread_once_t inicio = PTHREAD_ONCE_INIT;
static unsigned long long local;
static void inicioLocal(void) {
  struct timespec ts = {0};
  clock_gettime(CLOCK_REALTIME, &ts);
  local = ((unsigned long long)ts.tv_sec << 32) ^ (unsigned long long)ts.tv_nsec ^ (unsigned)getpid();
}

static unsigned long long incorporar(unsigned long long h, const char *s) {
  for (; s && *s; ++s) h = (h ^ (unsigned char)*s) * 1099511628211ULL;
  return h;
}

static unsigned long long contaLocal(void) {
  const char *id = sessao_usuario();
  if (id && *id) return incorporar(14695981039346656037ULL, id);
  pthread_once(&inicio, inicioLocal);
  return local ^ perfis_sessao_geracao();
}

// O Farol privilegia o Trakt. A prova local do pareamento e preservada
// por refresh comprovado em traktauth.c. Para vinculos antigos sem prova
// so a assinatura exata da credencial garante que o titular nao mudou.
unsigned long long farolconsent_identidade(int *viaTrakt, unsigned long long *geracao) {
  unsigned long long g = trakt_credencial_geracao();
  int morta = trakt_sessao_e_morta();
  char prova[65] = {0};
  int estavel = !morta && trakt_nota_vinculo(perfis_ativo(), prova);
  int trakt = estavel || (!morta && trakt_conta_assinatura(prova));
  if (viaTrakt) *viaTrakt = trakt;
  if (geracao) *geracao = g;
  if (g != trakt_credencial_geracao() || morta != trakt_sessao_e_morta() ||
      (trakt && strnlen(prova, sizeof prova) != 64)) return 0;
  unsigned long long h = contaLocal();
  if (trakt) h = incorporar(incorporar(h, estavel ? "|trakt|" : "|legado|"), prova);
  return h;
}

static unsigned long long contaAtual(void) {
  return farolconsent_identidade(NULL, NULL);
}

static int perfilValido(int p) {
  return (p >= 1 && p <= FC_PERFIL_MAX) ? p : 1;
}

static void nomeArquivo(int perfil, char *dst, size_t cap) {
  snprintf(dst, cap, "farol-consent-p%d.txt", perfilValido(perfil));
}

static int pastaEfetiva(char *dst, size_t cap, int *usaDados) {
  const char *d;
  if (usaDados) *usaDados = 0;
  pthread_mutex_lock(&trava);
  if (pastaOverride[0]) {
    snprintf(dst, cap, "%s", pastaOverride);
    pthread_mutex_unlock(&trava);
    return 1;
  }
  pthread_mutex_unlock(&trava);
  d = dados_dir();
  if (d && d[0]) {
    snprintf(dst, cap, "%s", d);
    if (usaDados) *usaDados = 1;
    return 1;
  }
  dst[0] = '\0';
  return 0;
}

static char *lojaLer(const char *nome) {
  char dir[512];
  int usaDados = 0;
  if (pastaEfetiva(dir, sizeof dir, &usaDados)) {
    char p[640];
    FILE *f;
    long n;
    char *b;
    snprintf(p, sizeof p, "%s/%s", dir, nome);
    f = fopen(p, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    n = ftell(f);
    if (n < 0 || n > 4096L) { fclose(f); return NULL; }
    rewind(f);
    b = (char *)malloc((size_t)n + 1);
    if (!b || (n > 0 && fread(b, 1, (size_t)n, f) != (size_t)n)) {
      free(b);
      fclose(f);
      return NULL;
    }
    b[n] = '\0';
    fclose(f);
    return b;
  }
  return dados_ler(nome);
}

static int lojaGravar(const char *nome, const char *txt) {
  char dir[512];
  int usaDados = 0;
  if (pastaEfetiva(dir, sizeof dir, &usaDados)) {
    char p[640], pt[660];
    FILE *f;
    size_t n = strlen(txt);
    int ok;
    snprintf(p, sizeof p, "%s/%s", dir, nome);
    snprintf(pt, sizeof pt, "%s/%s.tmp", dir, nome);
    if (usaDados) dados_fs_travar();
    f = fopen(pt, "wb");
    if (!f) {
      if (usaDados) dados_fs_liberar();
      return 0;
    }
    ok = (n == 0) || (fwrite(txt, 1, n, f) == n);
    if (fclose(f) != 0 || !ok) {
      unlink(pt);
      if (usaDados) dados_fs_liberar();
      return 0;
    }
    if (rename(pt, p) != 0) {
      unlink(pt);
      if (usaDados) dados_fs_liberar();
      return 0;
    }
    if (usaDados) {
      dados_marcar_sujo(0);
      dados_fs_liberar();
    }
    return 1;
  }
  return dados_gravar(nome, txt);
}

static void lojaApagar(const char *nome) {
  char dir[512];
  int usaDados = 0;
  if (pastaEfetiva(dir, sizeof dir, &usaDados)) {
    char p[640];
    snprintf(p, sizeof p, "%s/%s", dir, nome);
    if (usaDados) dados_fs_travar();
    if (unlink(p) == 0 && usaDados) dados_marcar_sujo(0);
    if (usaDados) dados_fs_liberar();
    return;
  }
  (void)dados_apagar(nome);
}

static int parseEstado(const char *txt, unsigned long long dono, unsigned long long conta) {
  int val = -1, pos = -1;
  unsigned long long origem = 0, gravada = 0;
  if (!txt || !txt[0]) return FAROL_CONSENT_NAO_PERGUNTADO;
  // A versao 1 nao distingue contas. Nunca herdar uma permissao sem dono.
  if (sscanf(txt, "FC_CONSENT 2\nconta=%16llx\nprovedor=%16llx\nestado=%1d%n",
             &origem, &gravada, &val, &pos) != 3 || pos <= 0 || origem != dono)
    return FAROL_CONSENT_NAO_PERGUNTADO;
  while (txt[pos] == '\r' || txt[pos] == '\n' || txt[pos] == ' ' || txt[pos] == '\t')
    pos++;
  if (txt[pos] != '\0') return FAROL_CONSENT_NAO_PERGUNTADO;
  if (val != FAROL_CONSENT_NAO_PERGUNTADO &&
      val != FAROL_CONSENT_SO_TV &&
      val != FAROL_CONSENT_SIM)
    return FAROL_CONSENT_NAO_PERGUNTADO;
  // O sofa so precisa saber se a pessoa escolheu o uso local. O Trakt
  // ativo nao comprova o vinculo de um perfil inativo (conta == 0).
  if (val == FAROL_CONSENT_SIM && !conta) return FAROL_CONSENT_SO_TV;
  if (val == FAROL_CONSENT_SIM && conta != gravada) return FAROL_CONSENT_NAO_PERGUNTADO;
  return val;
}

static int lerDiscoPerfil(int perfil, unsigned long long dono, unsigned long long conta) {
  char nome[64];
  char *txt;
  int st;
  if (!dono) return FAROL_CONSENT_NAO_PERGUNTADO;
  nomeArquivo(perfil, nome, sizeof nome);
  txt = lojaLer(nome);
  if (!txt) return FAROL_CONSENT_NAO_PERGUNTADO;
  st = parseEstado(txt, dono, conta);
  free(txt);
  return st;
}

static int infantilEfetivo(int p) {
  int hook = perfilValido(perfis_ativo());
  if (p == hook && perfil_infantil_ativo()) return 1;
  if (perfil_infantil(p)) return 1;
  return 0;
}

static int travadoEfetivo(int p) {
  return perfil_ajustes_travados(p) != 0;
}

static int garantirCarregado(int *outPerfil) {
  int p = perfis_ativo();
  if (outPerfil) *outPerfil = p;
  if (p < 1 || p > FC_PERFIL_MAX) return FAROL_CONSENT_NAO_PERGUNTADO;
  unsigned long long conta = contaAtual();
  if (!conta) return FAROL_CONSENT_NAO_PERGUNTADO;
  pthread_mutex_lock(&trava);
  int precisa = perfilAtivo != p || contaAtiva != conta;
  int st = estadoAtivo;
  pthread_mutex_unlock(&trava);
  if (precisa) {
    farolconsent_trocar_perfil(p);
    pthread_mutex_lock(&trava);
    st = perfilAtivo == p && contaAtiva == conta ? estadoAtivo : FAROL_CONSENT_NAO_PERGUNTADO;
    pthread_mutex_unlock(&trava);
    if (conta != contaAtual()) return FAROL_CONSENT_NAO_PERGUNTADO;
  }
  return p == perfis_ativo() ? st : FAROL_CONSENT_NAO_PERGUNTADO;
}

int farolconsent_presente(void) { return 1; }

void farolconsent_trocar_perfil(int perfil) {
  int p = perfil;
  if (p < 1 || p > FC_PERFIL_MAX || p != perfis_ativo()) return;
  unsigned long long dono = contaLocal();
  unsigned long long conta = contaAtual();
  if (!conta || dono != contaLocal()) return;
  int habilitado = !infantilEfetivo(p) && !travadoEfetivo(p);
  pthread_mutex_lock(&loja);
  int st = lerDiscoPerfil(p, dono, conta);
  // O fio de perfis pode ter publicado outra selecao durante a leitura.
  // perfis_ativo() e apenas uma carga atomica, sem trava de sessao.
  if (p != perfis_ativo()) { pthread_mutex_unlock(&loja); return; }
  pthread_mutex_lock(&trava);
  int mudou = perfilAtivo && (perfilAtivo != p || contaAtiva != conta);
  perfilAtivo = p;
  contaAtiva = conta;
  estadoAtivo = st;
  pthread_mutex_unlock(&trava);
  farolcompor_definir_consentimento(st == FAROL_CONSENT_SIM && habilitado);
  pthread_mutex_unlock(&loja);
  if (mudou) ialegtrad_revogar_ia();
}

void farolconsent_sincronizar_ativo(void) {
  (void)garantirCarregado(NULL);
}

void farolconsent_invalidar(void) {
  pthread_mutex_lock(&trava);
  perfilAtivo = 0;
  estadoAtivo = FAROL_CONSENT_NAO_PERGUNTADO;
  pthread_mutex_unlock(&trava);
  ialegtrad_revogar_ia();
}

int farolconsent_estado(void) {
  return garantirCarregado(NULL);
}

int farolconsent_estado_perfil(int perfil) {
  int p = perfil;
  if (p < 1 || p > FC_PERFIL_MAX) return FAROL_CONSENT_NAO_PERGUNTADO;
  if (p == perfis_ativo()) return garantirCarregado(NULL);
  unsigned long long dono = contaLocal();
  pthread_mutex_lock(&loja);
  int st = lerDiscoPerfil(p, dono, 0);
  pthread_mutex_unlock(&loja);
  return dono == contaLocal() ? st : FAROL_CONSENT_NAO_PERGUNTADO;
}

int farolconsent_llm_ativo(void) {
  int p = 1;
  int st = garantirCarregado(&p);
  if (st != FAROL_CONSENT_SIM) return 0;
  if (infantilEfetivo(p) || travadoEfetivo(p)) return 0;
  if (!farolsinal_recomendar()) return 0;
  return 1;
}

int farolconsent_deve_perguntar(void) {
  int p = 1;
  int st = garantirCarregado(&p);
  if (st != FAROL_CONSENT_NAO_PERGUNTADO) return 0;
  if (infantilEfetivo(p) || travadoEfetivo(p)) return 0;
  if (!farolsinal_recomendar()) return 0;
  return 1;
}

int farolconsent_definir_perfil(int perfil, int estado) {
  int p = perfil;
  if (p < 1 || p > FC_PERFIL_MAX) return 0;
  int hook = perfis_ativo();
  char nome[64], buf[96];
  unsigned long long dono = contaLocal();
  unsigned long long conta = contaAtual();
  int cur;

  if (!conta || dono != contaLocal()) return 0;
  if (estado != FAROL_CONSENT_NAO_PERGUNTADO &&
      estado != FAROL_CONSENT_SO_TV &&
      estado != FAROL_CONSENT_SIM)
    return 0;
  if (infantilEfetivo(p) || travadoEfetivo(p)) return 0;

  nomeArquivo(p, nome, sizeof nome);
  snprintf(buf, sizeof buf, "FC_CONSENT 2\nconta=%016llx\nprovedor=%016llx\nestado=%d\n",
           dono, conta, estado);
  pthread_mutex_lock(&loja);
  if (hook != perfis_ativo() || !lojaGravar(nome, buf)) { pthread_mutex_unlock(&loja); return 0; }

  pthread_mutex_lock(&trava);
  int mudou = perfilAtivo && (contaAtiva != conta || perfilAtivo != hook);
  if (perfilAtivo == 0 || mudou) {
    perfilAtivo = p == hook ? p : 0;
    contaAtiva = conta;
  }
  cur = perfilAtivo;
  if (p == cur) estadoAtivo = estado;
  pthread_mutex_unlock(&trava);

  if (p == cur) farolcompor_definir_consentimento(estado == FAROL_CONSENT_SIM);
  pthread_mutex_unlock(&loja);
  if (mudou || (p == cur && estado != FAROL_CONSENT_SIM)) ialegtrad_revogar_ia();
  return 1;
}

int farolconsent_definir(int estado) {
  int p = 1;
  (void)garantirCarregado(&p);
  return p == perfis_ativo() && farolconsent_definir_perfil(p, estado);
}

void farolconsent_esquecer_perfil(int perfil) {
  if (perfil < 1 || perfil > FC_PERFIL_MAX) return;
  char nome[64];
  nomeArquivo(perfil, nome, sizeof nome);
  pthread_mutex_lock(&loja);
  lojaApagar(nome);
  pthread_mutex_lock(&trava);
  int ativo = perfilAtivo == perfil;
  if (ativo) estadoAtivo = FAROL_CONSENT_NAO_PERGUNTADO;
  pthread_mutex_unlock(&trava);
  if (ativo) farolcompor_definir_consentimento(0);
  pthread_mutex_unlock(&loja);
  if (ativo) ialegtrad_revogar_ia();
}

void farolconsent_esquecer(void) {
  int p;
  ialegtrad_revogar_ia();
  pthread_mutex_lock(&loja);
  for (p = 1; p <= FC_PERFIL_MAX; p++) {
    char nome[64];
    nomeArquivo(p, nome, sizeof nome);
    lojaApagar(nome);
  }
  pthread_mutex_lock(&trava);
  perfilAtivo = 0;
  estadoAtivo = FAROL_CONSENT_NAO_PERGUNTADO;
  pthread_mutex_unlock(&trava);
  farolcompor_definir_consentimento(0);
  pthread_mutex_unlock(&loja);
}

// --- Fonte unica da verdade ("Vai junto / Nunca vai" == farolcompor.c) ---

static const char *const VAI_JUNTO[FAROLCONSENT_VAI_N] = {
  FT_GOSTO_VAI_IDIOMA,
  FT_GOSTO_VAI_HORA,
  FT_GOSTO_VAI_GOSTO,
  FT_GOSTO_VAI_CANDIDATOS,
  FT_GOSTO_VAI_ANCORAS,
  FT_GOSTO_VAI_FRASE
};

static const char *const NUNCA_VAI[FAROLCONSENT_NUNCA_N] = {
  FT_GOSTO_NUNCA_DIARIO,
  FT_GOSTO_NUNCA_NOTAS,
  FT_GOSTO_NUNCA_PERFIS,
  FT_GOSTO_NUNCA_AMIGOS,
  FT_GOSTO_NUNCA_ADDONS,
  FT_GOSTO_NUNCA_VETOR,
  FT_GOSTO_NUNCA_INFANTIL
};

// Cada campo/prefixo real emitido por farolcompor_montar_corpo_mapa() em
// src/farolcompor.c mapeia para uma linha visivel de VAI_JUNTO[].
static const FarolConsentGrupo ESPELHO_GRUPOS[] = {
  { "v",                           FT_GOSTO_VAI_IDIOMA     },
  { "modo",                        FT_GOSTO_VAI_IDIOMA     },
  { "idioma",                      FT_GOSTO_VAI_IDIOMA     },
  { "infantil",                    FT_GOSTO_VAI_IDIOMA     },
  { "consentiu",                   FT_GOSTO_VAI_IDIOMA     },
  { "hora",                        FT_GOSTO_VAI_HORA       },
  { "gosto.fim_semana",            FT_GOSTO_VAI_HORA       },
  { "gosto.nivel",                 FT_GOSTO_VAI_GOSTO      },
  { "gosto.generos",               FT_GOSTO_VAI_GOSTO      },
  { "gosto.temas",                 FT_GOSTO_VAI_GOSTO      },
  { "gosto.pessoas",               FT_GOSTO_VAI_GOSTO      },
  { "gosto.ancoras",               FT_GOSTO_VAI_ANCORAS    },
  { "ancoras",                     FT_GOSTO_VAI_ANCORAS    },
  { "candidatos[].c",              FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].id",             FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].tipo",           FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].titulo",         FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].ano",            FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].generos",        FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].minutos",        FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].nota",           FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].pontos",         FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].motivos",        FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos[].eixos",          FT_GOSTO_VAI_CANDIDATOS },
  { "candidatos",                  FT_GOSTO_VAI_CANDIDATOS },
  { "fatos[].alvo",                FT_GOSTO_VAI_FRASE      },
  { "fatos[].frase",               FT_GOSTO_VAI_FRASE      },
  { "fatos[].perguntas",           FT_GOSTO_VAI_FRASE      },
  { "fatos",                       FT_GOSTO_VAI_FRASE      },
  { "frase",                       FT_GOSTO_VAI_FRASE      },
  { "perguntas",                   FT_GOSTO_VAI_FRASE      }
};

// Subcaminhos exatos de folhas permitidos dentro dos grupos estruturados.
static const char *const CAMINHOS_EXATOS[] = {
  "v", "modo", "idioma", "hora", "infantil", "consentiu",
  "gosto", "gosto.nivel", "gosto.fim_semana",
  "gosto.generos", "gosto.generos[]", "gosto.generos[].id", "gosto.generos[].nome", "gosto.generos[].peso",
  "gosto.temas",   "gosto.temas[]",   "gosto.temas[].id",   "gosto.temas[].nome",   "gosto.temas[].peso",
  "gosto.pessoas", "gosto.pessoas[]", "gosto.pessoas[].id", "gosto.pessoas[].nome", "gosto.pessoas[].peso",
  "gosto.ancoras", "gosto.ancoras[]", "gosto.ancoras[].id", "gosto.ancoras[].titulo",
  "ancoras", "ancoras[]", "ancoras[].id", "ancoras[].titulo",
  "candidatos", "candidatos[]",
  "candidatos[].c", "candidatos[].id", "candidatos[].tipo", "candidatos[].titulo",
  "candidatos[].ano", "candidatos[].generos", "candidatos[].generos[]",
  "candidatos[].minutos", "candidatos[].nota", "candidatos[].pontos",
  "candidatos[].motivos", "candidatos[].motivos[]",
  "candidatos[].motivos[].tipo", "candidatos[].motivos[].id",
  "candidatos[].motivos[].a", "candidatos[].motivos[].b",
  "candidatos[].eixos", "candidatos[].eixos.faltam",
  "candidatos[].eixos.min_noite", "candidatos[].eixos.cabe_hoje",
  "fatos", "fatos[]", "fatos[].alvo", "fatos[].frase", "fatos[].perguntas",
  "frase", "perguntas"
};

static int segmentoProibido(const char *seg, size_t len) {
  static const char *const PROIB[] = {
    "diario", "notas", "nota_data", "datas", "data",
    "perfil", "profile", "usuario", "amigos", "amigo",
    "addons", "addon", "fontes", "fonte", "vetor",
    "token", "senha", "email", "ip", "historico"
  };
  size_t i;
  for (i = 0; i < sizeof PROIB / sizeof *PROIB; i++) {
    if (strlen(PROIB[i]) == len && memcmp(seg, PROIB[i], len) == 0)
      return 1;
  }
  return 0;
}

static int normalizarCaminho(const char *caminho, char *out, size_t cap) {
  size_t i = 0, o = 0;
  if (!caminho || !caminho[0] || !out || cap < 4) return 0;
  while (caminho[i]) {
    if (caminho[i] == '[') {
      if (o + 2 >= cap) return 0;
      out[o++] = '[';
      i++;
      while (isdigit((unsigned char)caminho[i])) i++;
      if (caminho[i] != ']') return 0;
      out[o++] = ']';
      i++;
    } else {
      if (o + 1 >= cap) return 0;
      out[o++] = caminho[i++];
    }
  }
  out[o] = '\0';
  // Recusar qualquer segmento proibido ("diario", "perfil", "amigos", ...).
  {
    const char *p = out;
    while (*p) {
      size_t slen = strcspn(p, ".[]");
      if (slen > 0 && segmentoProibido(p, slen)) return 0;
      p += slen;
      while (*p == '.' || *p == '[' || *p == ']') p++;
    }
  }
  return 1;
}

static int fatoChaveSegura(const char *k) {
  size_t i;
  if (!k || !k[0] || strlen(k) > 32) return 0;
  for (i = 0; k[i]; i++) {
    unsigned char c = (unsigned char)k[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
          (c >= '0' && c <= '9') || c == '_'))
      return 0;
  }
  if (segmentoProibido(k, strlen(k))) return 0;
  return 1;
}

static int caminhoPermitidoNorm(const char *norm) {
  size_t i;
  for (i = 0; i < sizeof CAMINHOS_EXATOS / sizeof *CAMINHOS_EXATOS; i++) {
    if (strcmp(norm, CAMINHOS_EXATOS[i]) == 0) return 1;
  }
  if (strncmp(norm, "fatos[].", 8) == 0 && fatoChaveSegura(norm + 8)) return 1;
  return 0;
}

const FarolConsentGrupo *farolconsent_espelho_grupos(size_t *n) {
  if (n) *n = sizeof ESPELHO_GRUPOS / sizeof *ESPELHO_GRUPOS;
  return ESPELHO_GRUPOS;
}

const char *const *farolconsent_vai_junto(size_t *n) {
  if (n) *n = FAROLCONSENT_VAI_N;
  return VAI_JUNTO;
}

const char *const *farolconsent_nunca_vai(size_t *n) {
  if (n) *n = FAROLCONSENT_NUNCA_N;
  return NUNCA_VAI;
}

const char *farolconsent_espelho_para(const char *caminho) {
  char norm[256];
  size_t i;
  if (!normalizarCaminho(caminho, norm, sizeof norm)) return NULL;
  if (!caminhoPermitidoNorm(norm)) return NULL;
  if (strcmp(norm, "gosto") == 0) return FT_GOSTO_VAI_GOSTO;
  for (i = 0; i < sizeof ESPELHO_GRUPOS / sizeof *ESPELHO_GRUPOS; i++) {
    const char *pref = ESPELHO_GRUPOS[i].prefixo;
    size_t plen = strlen(pref);
    if (strncmp(norm, pref, plen) == 0) {
      char prox = norm[plen];
      if (prox == '\0' || prox == '.' || prox == '[')
        return ESPELHO_GRUPOS[i].frase;
    }
  }
  return NULL;
}

int farolconsent_campo_autorizado(const char *caminho) {
  return farolconsent_espelho_para(caminho) != NULL;
}

void farolconsent_pasta(const char *dir) {
  pthread_mutex_lock(&trava);
  if (dir && dir[0]) snprintf(pastaOverride, sizeof pastaOverride, "%s", dir);
  else pastaOverride[0] = '\0';
  pthread_mutex_unlock(&trava);
}

void farolconsent_teste_zera(void) {
  pthread_mutex_lock(&trava);
  perfilAtivo = 0;
  estadoAtivo = FAROL_CONSENT_NAO_PERGUNTADO;
  pastaOverride[0] = '\0';
  pthread_mutex_unlock(&trava);
}
