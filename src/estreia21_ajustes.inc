// Incluído em ajustes.c para usar os mesmos índices, chaves e efeitos da tela
// completa sem simular eventos ou publicar um valor a cada seta.
static struct {
  int perfil, logada, restaurando, antes[E21_AJUSTES_N], depois[E21_AJUSTES_N];
  unsigned confirmados;
  uint64_t identidade;
  char pasta[sizeof dirAjustes];
} e21Edicao;

int e21_ajustes_prontos(void) {
  return e21Edicao.pasta[0] && !edPerfil && e21Edicao.perfil == perfis_ativo() &&
         perfis_identidade_atual(e21Edicao.identidade) &&
         !strcmp(e21Edicao.pasta, dirAjustes) &&
         !strcmp(e21Edicao.pasta, dados_dir());
}

int e21_ajustes_aguardando_conta(void) {
  if (!e21Edicao.logada) return 0;
  int implicito = !perfis_n() && perfis_ativo() == 1 && perfis_pin_snapshot_confirmado() &&
                  sync_perfil_pronto() && sync_estado() == SYNC_PRONTO;
  return (!perfis_item_ativo() && !implicito) ||
         (sync_ajustes_restaurando() && sync_estado() == SYNC_RODANDO);
}

static int e21Alterado(int i) {
  return e21Edicao.antes[i] != e21Edicao.depois[i];
}

// A primeira restauração pode chegar entre duas setas. Só substituir a base
// do rascunho nessa transição, preservando a escolha explícita da pessoa.
static void e21ContaRecebida(void) {
  if (!e21Edicao.restaurando || sync_ajustes_restaurando()) return;
  for (int i = 0; i < E21_AJUSTES_N; i++) {
    if (!e21Alterado(i)) e21Edicao.depois[i] = valor[e21Op[i]];
    e21Edicao.antes[i] = valor[e21Op[i]];
  }
  e21Edicao.restaurando = 0;
}

int e21_ajustes_valor(int i) {
  if (i < 0 || i >= E21_AJUSTES_N) return -1;
  if (e21_ajustes_prontos() && e21Alterado(i)) return e21Edicao.depois[i];
  return edPerfil && dePerfil(e21Op[i]) ? edSalvo[e21Op[i]] : valor[e21Op[i]];
}

int e21_ajustes_confirmado(int i) {
  if (i < 0 || i >= E21_AJUSTES_N || !e21_ajustes_prontos()) return 0;
  e21ContaRecebida();
  int op = e21Op[i];
  return (e21Edicao.confirmados & (1u << i)) && valor[op] >= 0 &&
         valor[op] < nValores(op) && (!e21Alterado(i) || e21Edicao.antes[i] == valor[op]);
}

int e21_ajustes_confirmados(void) {
  for (int i = 0; i < E21_AJUSTES_N; i++) if (!e21_ajustes_confirmado(i)) return 0;
  return 1;
}

static unsigned e21Conferir(unsigned alterados, char **tv, char **perfil);

static int e21LerLote(void *contexto) {
  (void)contexto;
  e21Edicao.perfil = perfis_ativo();
  e21Edicao.restaurando = e21Edicao.logada && sync_ajustes_restaurando();
  e21Edicao.identidade = perfis_identidade_geracao();
  snprintf(e21Edicao.pasta, sizeof e21Edicao.pasta, "%s", dirAjustes);
  for (int i = 0; i < E21_AJUSTES_N; i++)
    e21Edicao.antes[i] = e21Edicao.depois[i] = valor[e21Op[i]];
  e21Edicao.confirmados = e21Conferir(0, NULL, NULL);
  return 1;
}

int e21_ajustes_ler(void) {
  memset(&e21Edicao, 0, sizeof e21Edicao);
  if (edPerfil || ajustesCargaPendente) return 0;
  uint64_t sessao = nv_perfil_sessao_ler();
  e21Edicao.logada = sessao_logada();
  if (nv_perfil_sessao_tentar(sessao) != 1) return 0;
  int ok = dados_lote_tentar(e21LerLote, NULL);
  nv_perfil_sessao_destravar();
  return ok && e21_ajustes_confirmados();
}

void e21_ajustes_cancelar(void) {
  e21_ajustes_ler();
}

// Ordem de navegação da abertura. Os índices persistidos não mudam.
static int e21ProximoIdioma(int i, int atual, int dir) {
  int ordem[LING_MAX_OPC], n = 0, pos = 0;
  ordem[n++] = 0; // Da conta
  if (i == E21_AUDIO) ordem[n++] = LING_OPC_ORIGINAL;
  ordem[n++] = 2; // pt
  ordem[n++] = 3; // en
  ordem[n++] = 1; // Todas
  for (int j = 4; j < nLingua; j++)
    if (i != E21_AUDIO || j != LING_OPC_ORIGINAL) ordem[n++] = j;
  for (int j = 0; j < n; j++) if (ordem[j] == atual) pos = j;
  return ordem[(pos + (dir > 0 ? 1 : n - 1)) % n];
}

void e21_ajustes_passo(int i, int dir) {
  if (i < 0 || i >= E21_AJUSTES_N || !dir || !e21_ajustes_prontos() ||
      perfil_ajustes_travados(e21Edicao.perfil)) return;
  e21ContaRecebida();
  if (!e21Alterado(i)) e21Edicao.antes[i] = e21Edicao.depois[i] = valor[e21Op[i]];
  int v = e21Edicao.depois[i];
  switch (i) {
    case E21_AUDIO: case E21_LEGENDA:
      v = e21ProximoIdioma(i, v, dir);
      break;
    case E21_VIDRO:
      // O modo da TV usa vidro adaptativo (2). Uma ida e volta preserva o
      // índice explícito (0) de arquivos antigos.
      v = v == 1 ? (e21Edicao.antes[i] == 0 ? 0 : 2) : 1;
      break;
    case E21_FOCO: v = !v; break;
    case E21_MOVIMENTO: v = (v + (dir > 0 ? 2 : 1)) % 3; break;
  }
  e21Edicao.depois[i] = v;
}

// A carga normal usa o padrão se o índice for inválido. Na revisão a linha
// fica pendente até a pessoa escolher outro valor e salvar. Preservar tudo
// que não foi editado (inclusive a base herdada e chaves de outras versões).
static unsigned e21Arquivo(const char *nome, unsigned campos, unsigned editar, char **texto, unsigned pendentes) {
  DadosLerEstado estado;
  size_t len = 0;
  char *original = dados_ler_bytes(nome, &len, &estado);
  if (estado == DADOS_LER_ERRO || (original && strlen(original) != len) ||
      len > SIZE_MAX - 2 - (E21_AJUSTES_N + 1) * 96) {
    free(original);
    return 0;
  }
  unsigned validos = campos;
  size_t tam = len + 2 + (E21_AJUSTES_N + 1) * 96;
  char *saida = editar || pendentes ? malloc(tam) : NULL;
  if ((editar || pendentes) && !saida) { free(original); return 0; }
  if (pendentes) {
    pendentes |= e21Mascara(original, e21Edicao.perfil);
    e21LimparMarca(original);
  }
  size_t p = 0;
  for (const char *l = original; l && *l;) {
    const char *fim = strchr(l, '\n');
    size_t n = fim ? (size_t)(fim + 1 - l) : strlen(l);
    const char *inicio = l + strspn(l, " \t");
    size_t chave = strcspn(inicio, " \r\n\t");
    int trocar = 0;
    for (int i = 0; i < E21_AJUSTES_N; i++) {
      const char *k = CHAVE[e21Op[i]];
      if (!(campos & (1u << i)) || strlen(k) != chave || memcmp(inicio, k, chave)) continue;
      trocar = (editar & (1u << i)) != 0;
      if (!trocar) {
        const char *s = inicio + chave;
        s += strspn(s, " \t");
        char *resto;
        long v = strtol(s, &resto, 10);
        const char *fimValor = resto + strspn(resto, " \t\r");
        if (s == resto || (*fimValor && *fimValor != '\n') || fimValor > l + n ||
            v < 0 || v >= nValores(e21Op[i])) validos &= ~(1u << i);
      }
      break;
    }
    if (saida && !trocar) { memcpy(saida + p, l, n); p += n; }
    l += n;
  }
  free(original);
  if (!saida) return validos;
  if (p && saida[p - 1] != '\n') saida[p++] = '\n';
  if (pendentes && !e21Anotar(saida, tam, &p, e21Edicao.perfil, pendentes)) { free(saida); return 0; }
  for (int i = 0; i < E21_AJUSTES_N; i++) if (editar & (1u << i)) {
    int n = snprintf(saida + p, tam - p, "%s %d\n", CHAVE[e21Op[i]], e21Edicao.depois[i]);
    if (n < 0 || (size_t)n >= tam - p) { free(saida); return 0; }
    p += (size_t)n;
  }
  *texto = saida;
  return validos;
}

// A TV guarda o espelho ativo. Perfis novos podem não ter cópia ainda.
static unsigned e21Conferir(unsigned alterados, char **tv, char **perfil) {
  // O movimento acompanha a TV entre perfis. Uma conta sem perfis criados
  // usa o espelho da TV para todas as linhas, com a vaga 1 implícita.
  unsigned pendentes = e21Edicao.logada ? alterados : 0;
  unsigned naTV = perfis_n() ? pendentes & (1u << E21_MOVIMENTO) : pendentes;
  unsigned ok = e21Arquivo("ajustes.txt", (1u << E21_AJUSTES_N) - 1, alterados, tv, naTV);
  if (!perfis_n()) return ok;
  unsigned locais = 0;
  for (int i = 0; i < E21_AJUSTES_N; i++) if (dePerfil(e21Op[i])) locais |= 1u << i;
  if (!perfis_item_ativo() || contornoPendente || ajustes_escopo_migrado() != 1) return ok & ~locais;
  char nome[32];
  nomePerfil(nome, sizeof nome, e21Edicao.perfil);
  // A máscara acompanha a gravação também com a conta já restaurada. Assim
  // uma queda entre a confirmação local e a fila do sync não perde a edição.
  unsigned validos = e21Arquivo(nome, locais, alterados & locais, perfil, pendentes & locais);
  return ok & (~locais | validos);
}

static int e21Gravar(void *contexto) {
  unsigned alterados = *(const unsigned *)contexto;
  if (perfis_n() && !perfis_item_ativo()) return 0;
  if (perfis_n() && (contornoPendente || ajustes_escopo_migrado() == 0)) ajustes_migrar_escopo();
  char nome[32];
  nomePerfil(nome, sizeof nome, e21Edicao.perfil);
  char *tv = NULL, *copia = NULL;
  e21Edicao.confirmados = e21Conferir(alterados, &tv, &copia);
  DadosGravacao lote[] = { { "ajustes.txt", tv }, { nome, copia } };
  int ok = e21_ajustes_confirmados() &&
           (!alterados || (tv && dados_gravar_lote(lote, copia ? 2 : 1)));
  free(tv);
  free(copia);
  if (!ok) e21Edicao.confirmados = e21Conferir(0, NULL, NULL);
  return ok;
}

int e21_ajustes_salvar(void) {
  uint64_t sessao = nv_perfil_sessao_ler();
  if (!e21_ajustes_prontos() || sessao_logada() != e21Edicao.logada ||
      nv_perfil_sessao_tentar(sessao) != 1) return 0;
  int ok = 0;
  unsigned alterados = 0;
  if (!e21_ajustes_prontos() || perfil_ajustes_travados(e21Edicao.perfil)) goto fim;
  e21ContaRecebida();
  for (int i = 0; i < E21_AJUSTES_N; i++) if (e21Alterado(i)) {
    int op = e21Op[i];
    if (valor[op] != e21Edicao.antes[i] || e21Edicao.depois[i] < 0 ||
        e21Edicao.depois[i] >= nValores(op)) goto fim;
    alterados |= 1u << i;
  }
  if (alterados && e21_ajustes_aguardando_conta()) goto fim;
  ok = dados_lote_tentar(e21Gravar, &alterados);
  if (!ok || !alterados) goto fim;
  // O player, o sync e o diário do modo seguro só veem alterações confirmadas.
  for (int i = 0; i < E21_AJUSTES_N; i++) if (e21Alterado(i)) {
    int op = e21Op[i];
    valor[op] = e21Edicao.depois[i];
    if (herdPerfil == e21Edicao.perfil) herdado[op] = 0;
    if (op == AJ_AUD_LINGUA || op == AJ_LEG_LINGUA) aplicarIdioma(op);
    if (op == AJ_VIDRO) {
      if (valor[op] != 1) gpun_fosco_reiniciar();
      riscoNotar(op, e21Edicao.antes[i]);
    }
    e21Edicao.antes[i] = valor[op];
  }
  ajSenseGen++;
  AJ_COM_ORIGEM(AJLOG_AJUSTES, ajLogDiff());
  // A mesma conta também restaura o backup de aparência, foco e movimento.
  if (e21Edicao.logada) sync_proteger_ajustes_confirmados();
fim:
  nv_perfil_sessao_destravar();
  return ok;
}
