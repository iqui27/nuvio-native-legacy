// Incluído em ajustes.c. A fila de envio continua sendo a do sync. Até a
// primeira restauração, o perfil indica quais opções foram salvas offline.
// Os valores residem nas próprias chaves dos ajustes, sem cópia do blob.
#include "estreia21_ajustes.h"

static const int e21Op[E21_AJUSTES_N] = {
  AJ_AUD_LINGUA, AJ_LEG_LINGUA, AJ_VIDRO, AJ_FOCO_ESTILO, AJ_ANIM
};
static const char e21ChaveFila[] = "estreia21Pendentes";

static int e21Preservar(int op) {
  if (!e21Reservadas) return 0;
  for (int i = 0; i < E21_AJUSTES_N; i++)
    if (op == e21Op[i]) return (e21Reservadas & (1u << i)) != 0;
  return 0;
}

// Mesmo identificador opaco local do registro da estreia. Nenhum token,
// nome ou identificador de conta em claro termina na cópia do perfil.
static uint64_t e21Dono(void) {
  const char *conta = sessao_usuario();
  if (!conta || !*conta) return 0;
  uint64_t h = UINT64_C(14695981039346656037);
  for (const unsigned char *s = (const unsigned char *)conta; *s; s++)
    h = (h ^ *s) * UINT64_C(1099511628211);
  return h ? h : 1;
}

static unsigned e21MascaraDaConta(const char *texto, int *perfil) {
  const char *s = perfilCampo(texto, e21ChaveFila);
  unsigned long long dono;
  unsigned mascara;
  int vaga, n;
  if (!s || sscanf(s, "v1 %16llx %9d %2u%n", &dono, &vaga, &mascara, &n) != 3 ||
      n <= 0 || (size_t)n != strcspn(s, "\r\n") ||
      !dono || vaga <= 0 || vaga > CONTA_PERFIL_MAX ||
      mascara >= (1u << E21_AJUSTES_N) || dono != e21Dono()) return 0;
  *perfil = vaga;
  return mascara;
}

static unsigned e21Mascara(const char *texto, int perfil) {
  int vaga = 0;
  unsigned m = e21MascaraDaConta(texto, &vaga);
  return vaga == perfil ? m : 0;
}

static int e21Anotar(char *buf, size_t tam, size_t *p, int perfil, unsigned mascara) {
  uint64_t dono = e21Dono();
  if (!dono || perfil <= 0 || *p >= tam) return 0;
  int n = snprintf(buf + *p, tam - *p, "%s v1 %016llx %d %u\n", e21ChaveFila,
                   (unsigned long long)dono, perfil, mascara);
  if (n < 0 || (size_t)n >= tam - *p) return 0;
  *p += (size_t)n;
  return 1;
}

static void e21LimparMarca(char *texto) {
  for (char *l = texto; l && *l;) {
    char *fim = strchr(l, '\n');
    char *inicio = l + strspn(l, " \t");
    size_t tam = sizeof e21ChaveFila - 1;
    if (!strncmp(inicio, e21ChaveFila, tam) &&
        (!inicio[tam] || strchr(" \t\r\n", inicio[tam]))) {
      if (!fim) { *l = 0; break; }
      memmove(l, fim + 1, strlen(fim + 1) + 1);
    } else l = fim ? fim + 1 : NULL;
  }
}

// A gravação legada escreve outro ajustes.txt completo. A marca só sai depois
// que a decisão da TV tiver sido confirmada pelo servidor.
static int e21EspelharFilaTV(FILE *f) {
  if (strcmp(dirAjustes, dados_dir())) return 1;
  DadosLerEstado estado;
  size_t tam;
  char *texto = dados_ler_bytes("ajustes.txt", &tam, &estado);
  int ok = estado != DADOS_LER_ERRO && (!texto || strlen(texto) == tam);
  int vaga;
  if (ok && e21MascaraDaConta(texto, &vaga)) {
    const char *s = perfilCampo(texto, e21ChaveFila);
    ok = fprintf(f, "%s %.*s\n", e21ChaveFila, (int)strcspn(s, "\r\n"), s) > 0;
  }
  free(texto);
  return ok;
}

typedef struct { unsigned minhas, proteger; int baixar; } E21Pendentes;

// O perfil 2 respeita a escolha da TV feita pelo 1, mas não a envia por
// conta dele e tampouco remove sua marca. A baixa usa o mesmo lote do Salvar.
static int e21ConsultarFila(void *contexto) {
  E21Pendentes *fila = contexto;
  int perfil = perfis_ativo();
  char nomes[2][32] = {"ajustes.txt"};
  nomePerfil(nomes[1], sizeof nomes[1], perfil);
  char *texto[2] = {0};
  DadosGravacao lote[2];
  int ok = 0, n = 0;
  for (int i = 0; i < 1 + (perfis_item_ativo() != NULL); i++) {
    DadosLerEstado estado;
    size_t tam;
    texto[i] = dados_ler_bytes(nomes[i], &tam, &estado);
    if (estado == DADOS_LER_ERRO || (texto[i] && strlen(texto[i]) != tam)) goto fim;
    int vaga = 0;
    unsigned mascara = e21MascaraDaConta(texto[i], &vaga);
    if (!mascara) continue;
    if (vaga != perfil) {
      if (!i) fila->proteger |= mascara & (1u << E21_MOVIMENTO);
      continue;
    }
    fila->minhas |= mascara;
    fila->proteger |= mascara;
    if (fila->baixar) {
      e21LimparMarca(texto[i]);
      lote[n++] = (DadosGravacao){nomes[i], texto[i]};
    }
  }
  ok = !n || dados_gravar_lote(lote, n);
fim:
  free(texto[0]);
  free(texto[1]);
  return ok;
}

// A identidade publicada é estável sob a trava de perfil. sessao_usuario()
// lê essa identidade sem tomar a trava do token, ao contrário de sessao_logada.
static int e21Pendentes(unsigned *mantidas) {
  E21Pendentes fila = {0};
  if (nv_perfil_sessao_tentar(nv_perfil_sessao_ler()) != 1) return -1;
  int ok = !e21Dono() || dados_lote_tentar(e21ConsultarFila, &fila);
  nv_perfil_sessao_destravar();
  if (mantidas) *mantidas = ok ? fila.minhas : 0;
  return ok ? (int)fila.proteger : -1;
}

int ajustes_estreia_pendentes(void) {
  unsigned minhas;
  return e21Pendentes(&minhas) < 0 ? -1 : (int)minhas;
}

int ajustes_estreia_enviada(void) {
  E21Pendentes fila = {.baixar = 1};
  // Chamado pelo sync com a trava do perfil e a sessão do pedido conferida.
  return dados_lote_tentar(e21ConsultarFila, &fila);
}
