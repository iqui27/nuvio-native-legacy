// Incluído em ajustes.c. O marcador e as cópias devem sobreviver juntos,
// inclusive se a energia cair depois de publicar o primeiro arquivo.
int ajustes_escopo_migrado(void) {
  DadosLerEstado estado;
  size_t len;
  char *m = dados_ler_bytes("ajustes-escopo.txt", &len, &estado);
  if (!m) return estado == DADOS_LER_AUSENTE ? 0 : -1;
  char *fim;
  errno = 0;
  long versao = strtol(m, &fim, 10);
  int valido = errno != ERANGE && fim != m && fim + strspn(fim, " \r\n\t") == m + len;
  free(m);
  return valido && versao >= 2;
}

typedef struct { const int *ids; int n; } AjMigracao21;

static int migrarEscopo21(void *contexto) {
  const AjMigracao21 *m = contexto;
  DadosGravacao lote[CONTA_PERFIL_MAX + 2];
  char nomes[CONTA_PERFIL_MAX][32];
  char *textos[CONTA_PERFIL_MAX] = { 0 }, *backup = NULL;
  DadosLerEstado estado;
  int ok = 0, n = 0, copias = 0;
  if (ajustesCargaPendente) return 0;
  if (contornoPendente) contornoPendente = !migrarContorno21();
  if (contornoPendente || ajustes_escopo_migrado() != 0) return 0;
  free(dados_ler_estado("ajustes.txt.pre21", &estado));
  if (estado == DADOS_LER_ERRO) return 0;
  if (estado == DADOS_LER_AUSENTE) {
    size_t len;
    backup = dados_ler_bytes("ajustes.txt", &len, &estado);
    if (estado == DADOS_LER_ERRO || (backup && strlen(backup) != len)) goto fim;
    if (backup) lote[n++] = (DadosGravacao){ "ajustes.txt.pre21", backup };
  }
  for (int k = 0; k < m->n; k++) {
    int perfil = m->ids[k], v[AJ_N];
    char tem[AJ_N];
    if (perfil <= 0) continue;
    memcpy(v, valor, sizeof v);
    char *original = NULL;
    perfilLerVetorEstado(perfil, v, tem, &estado, &original);
    if (estado == DADOS_LER_ERRO) goto fim;
    size_t len = original ? strlen(original) : 0;
    if (len > SIZE_MAX - AJ_PERFIL_BYTES) { free(original); goto fim; }
    size_t tam = len + AJ_PERFIL_BYTES;
    textos[k] = malloc(tam);
    int pronto = textos[k] && perfilTextoVetor(perfil, v, textos[k], tam, original ? original : "");
    free(original);
    if (!pronto) goto fim;
    nomePerfil(nomes[k], sizeof nomes[k], perfil);
    lote[n++] = (DadosGravacao){ nomes[k], textos[k] };
    copias++;
  }
  lote[n++] = (DadosGravacao){ "ajustes-escopo.txt", "2\n" };
  if (copias && dados_gravar_lote(lote, n)) {
    printf("[ajustes] migracao 2.1: %d perfil(is) partem dos ajustes desta TV\n", copias);
    fflush(stdout);
    ok = 1;
  }
fim:
  for (int k = 0; k < m->n; k++) free(textos[k]);
  free(backup);
  return ok;
}

int ajustes_migrar_escopo_para(const int *perfis, int n, int ativo) {
  (void)ativo;
  if (!perfis || n <= 0 || n > CONTA_PERFIL_MAX || edPerfil) return 0;
  AjMigracao21 migracao = { perfis, n };
  return dados_lote_tentar(migrarEscopo21, &migracao);
}
