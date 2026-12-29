#include "estreia21_regra.h"
#include "dados.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define MARCA "estreia-21.txt"
#define FILME "estreia-21-filme.txt"
enum { FILME_TENTATIVAS = 2, FILME_VISTO = 9 };
typedef struct {
  int modo;
  unsigned vagas;
  uint64_t conta;
} Registro;

static Registro r;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int iniciado, persistido;

static unsigned vaga(int indice) {
  return indice > 0 && indice <= 8 ? 1u << (indice - 1) : 0;
}

// Mesmo identificador local de 64 bits do avatar. O vínculo é com o usuário
// da sessão, disponível antes de chegar o dono remoto da biblioteca.
static uint64_t id(const char *conta) {
  if (!conta || !*conta) return 0;
  uint64_t h = UINT64_C(14695981039346656037);
  for (const unsigned char *s = (const unsigned char *)conta; *s; s++)
    h = (h ^ *s) * UINT64_C(1099511628211);
  return h ? h : 1;
}

static int publicar(Registro novo, const DadosGravacao *receita) {
  char s[64];
  snprintf(s, sizeof s, "v1 %d %02x %016" PRIx64 "\n", novo.modo, novo.vagas, novo.conta);
  if (receita) {
    const DadosGravacao lote[] = {*receita, {MARCA, s}};
    if (!dados_gravar_lote(lote, 2)) return 0;
  } else if (!dados_gravar(MARCA, s)) return 0;
  r = novo;
  persistido = 1;
  return 1;
}

static int gravar(Registro novo) { return publicar(novo, NULL); }

static int ler(const char *s, Registro *out) {
  Registro t;
  char extra;
  if (!s || sscanf(s, "v1 %1d %2x %16" SCNx64 " %c", &t.modo, &t.vagas, &t.conta, &extra) != 3 ||
      t.modo < E21_NENHUMA || t.modo > E21_ATUALIZACAO || t.vagas > 255 ||
      (t.modo != E21_ATUALIZACAO && (t.vagas || t.conta))) return 0;
  *out = t;
  return 1;
}

void e21_registro_iniciar(int possuiDados, unsigned ocupados, const char *conta) {
  pthread_mutex_lock(&trava);
  DadosLerEstado estado;
  char *s = dados_ler_estado(MARCA, &estado);
  iniciado = 1;
  persistido = ler(s, &r);
  free(s);
  if (!persistido) {
    // Um erro de E/S não autoriza substituir um registro que não pudemos ler.
    if (estado == DADOS_LER_ERRO) r = (Registro){0};
    else {
      r = (possuiDados || ocupados || id(conta)) ?
          (Registro){E21_ATUALIZACAO, ocupados & 255u, id(conta)} :
          (Registro){E21_INSTALACAO, 0, 0};
      gravar(r);
    }
  }
  pthread_mutex_unlock(&trava);
}

int e21_registro_login(void) {
  pthread_mutex_lock(&trava);
  int mostrar = iniciado && r.modo == E21_INSTALACAO;
  if (mostrar && !persistido) gravar(r);
  pthread_mutex_unlock(&trava);
  return mostrar;
}

int e21_registro_perfil(const char *conta, int indice, unsigned ocupados) {
  uint64_t usuario = id(conta);
  unsigned bit = vaga(indice);
  if (!usuario || !bit) return E21_NENHUMA;
  pthread_mutex_lock(&trava);
  int modo = iniciado ? r.modo : E21_NENHUMA;
  if (modo == E21_ATUALIZACAO) {
    if (!r.conta || !r.vagas) {
      // Instalação legada sem cache de perfis. Só completar o retrato
      // quando o usuário que já estava na TV tiver uma sessão autorizada.
      if (!r.conta || r.conta == usuario) {
        r.conta = usuario;
        if (!r.vagas) r.vagas = (ocupados & 255u) | bit;
        persistido = 0;
      }
    }
    if (usuario != r.conta || !(r.vagas & bit)) modo = E21_NENHUMA;
  }
  if (modo && !persistido) gravar(r);
  pthread_mutex_unlock(&trava);
  return modo;
}

// 0 = nunca abriu, 1 ou 2 = aberturas sem fim, 9 = visto. Sem conseguir ler,
// conta como visto.
static int filmeLer(void) {
  DadosLerEstado estado;
  char *s = dados_ler_estado(FILME, &estado);
  int n = estado == DADOS_LER_ERRO ? FILME_VISTO : 0;
  if (s && (sscanf(s, "v1 %1d", &n) != 1 || n < 0)) n = FILME_VISTO;
  free(s);
  return n;
}

static void filmeGravar(int n) {
  char s[16];
  snprintf(s, sizeof s, "v1 %d\n", n);
  dados_gravar(FILME, s);
}

int e21_filme_pendente(void) {
  pthread_mutex_lock(&trava);
  // Na instalação nova, a página depois do login já oferece o filme.
  int sim = iniciado && r.modo != E21_INSTALACAO;
  pthread_mutex_unlock(&trava);
  return sim && filmeLer() < FILME_TENTATIVAS;
}
void e21_filme_abriu(void) {
  int n = filmeLer();
  if (n < FILME_TENTATIVAS) filmeGravar(n + 1);
}
void e21_filme_visto(void) { filmeGravar(FILME_VISTO); }

static Registro semVaga(unsigned bit) {
  Registro t = r;
  t.vagas &= ~bit;
  return t.vagas ? t : (Registro){0};
}

int e21_registro_concluir(const char *conta, int indice, const DadosGravacao *receita) {
  uint64_t usuario = id(conta);
  unsigned bit = vaga(indice);
  pthread_mutex_lock(&trava);
  int ok = iniciado && usuario && bit && (r.modo == E21_INSTALACAO ||
      (r.modo == E21_ATUALIZACAO && usuario == r.conta && (r.vagas & bit))) &&
      publicar(semVaga(bit), receita);
  pthread_mutex_unlock(&trava);
  return ok;
}

void estreia21_esquecer_vaga(int indice, const char *conta) {
  unsigned bit = vaga(indice);
  pthread_mutex_lock(&trava);
  if (iniciado && r.modo == E21_ATUALIZACAO && r.conta == id(conta) && (r.vagas & bit)) {
    Registro novo = semVaga(bit);
    if (!gravar(novo)) { r = novo; persistido = 0; }
  }
  pthread_mutex_unlock(&trava);
}
