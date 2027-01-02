/* ============================================================================
 * Hub AIOStreams — "Preparar para rede fraca" (Regras e filtros, última linha)
 *
 * Um OK faz duas coisas, as duas ditas antes na pergunta:
 *   1) No AIOStreams: uma regra marca as 3 melhores fontes leves, em cache e com
 *      5.1, para que os limites da lista não as cortem.
 *   2) Nesta TV: copia da própria configuração a chave do Real-Debrid/TorBox que
 *      o app ainda não tem. Sem chave no app não há versão menor do arquivo.
 *
 * POR QUE A REGRA MORA NAS "EXCLUÍDAS" SEM EXCLUIR NADA: é a única lista avaliada
 * depois dos filtros, dos duplicados e da ordenação, e antes dos limites. Ali o
 * slice(…,0,3) pega as 3 melhores pela ordem da pessoa, com título e episódio já
 * conferidos. Nas "incluídas" a fonte pula os filtros, inclusive o de título, e
 * pode trazer o filme errado. O slice(…,0,0) de fora devolve lista vazia: nada
 * sai. Conferido no avaliador e no limitador do AIOStreams 2.39.5.
 *
 * O limite TOTAL (resultLimits.global) corta antes de olhar a marca: quem usa um
 * é avisado na pergunta.
 * ============================================================================ */

#define LEVE_EXPR "/* " LEVE_MARCA " */ slice(passthrough(slice(audioChannels(bitrate(cached(streams), " \
  "'1Mbps', '6Mbps'), '5.1', '6.1', '7.1'), 0, 3), 'limit'), 0, 0)"

enum { LEVE_ACT_PREPARAR = 1, LEVE_ACT_REMOVER = 2 };
static const char *const kLeveServ[2] = {"realdebrid", "torbox"};
static const char *const kLeveNome[2] = {"Real-Debrid", "TorBox"};

/* Bits dos serviços cuja chave está na configuração e falta no app. */
static int leveChavesFaltando(void) {
  int m = 0;
  for (int s = 0; s < 2; s++)
    if ((editState.cachedLeveChaves & (1 << s)) && debrid_origem(kLeveServ[s]) == 0) m |= 1 << s;
  return m;
}
static const char *leveNomes(int m) {
  return m == 3 ? "Real-Debrid · TorBox" : m == 1 ? kLeveNome[0] : m == 2 ? kLeveNome[1] : "";
}

/* A chave nunca vai para mensagem, log ou tela. */
static int leveCopiarChaves(int m) {
  EditServiceInfo sv[AIO_STATUS_SERVICES_MAX];
  int n = readServiceList(sv, AIO_STATUS_SERVICES_MAX), ok = 0;
  for (int i = 0; i < n; i++) for (int s = 0; s < 2; s++) {
    if (!(m & ~ok & (1 << s)) || !sv[i].enabled || strcasecmp(sv[i].id, kLeveServ[s])) continue;
    char path[64], k[200];
    snprintf(path, sizeof path, "services.%d.credentials.apiKey", i);
    if (editReadStr(path, k, sizeof k, "") && leveChaveValida(k) && ajustes_debrid_celular(kLeveServ[s], k)) ok |= 1 << s;
    wipeBuf(k, sizeof k);
  }
  return ok;
}

static void levePerguntaCb(int acao, void *ctx) {
  (void)ctx;
  int antes = editPendingCount(), idx = editState.cachedLeveIdx, mudou = 0;
  char p[64];
  if (acao == LEVE_ACT_REMOVER) {
    if (idx < 0) return;
    mudou = editArrRemoveIdx("excludedStreamExpressions", idx);
  } else if (acao == LEVE_ACT_PREPARAR) {
    int falta = leveChavesFaltando(), ok = leveCopiarChaves(falta);
    if (editState.cachedLeveLigada && !falta) return;   /* "Manter" */
    if (editState.cachedLeveLigada) {
      hub4ToastMostrar(i18n(ok == falta ? "Chave copiada para esta TV." : "Não foi possível agora. Tente novamente."),
                       0, SDL_GetTicks());
      return;
    }
    if (ok != falta) hub4ToastMostrar(i18n("A chave não foi copiada para esta TV."), 0, SDL_GetTicks());
    if (idx >= 0) {
      snprintf(p, sizeof p, "excludedStreamExpressions.%d.enabled", idx);
      mudou = editSetRawPath(p, "true");
    } else {
      mudou = editArrInsertRaw("excludedStreamExpressions", editArrCount("excludedStreamExpressions"),
                               "{\"expression\":\"" LEVE_EXPR "\",\"enabled\":true}");
    }
  } else return;
  if (!mudou) { hub4ToastMostrar(i18n("Não foi possível agora. Tente novamente."), 0, SDL_GetTicks()); return; }
  editRefreshCache();
  mudar(REVISAR);
  /* Rascunho anterior da pessoa não vai junto sem ela rever. */
  if (antes > 0) hub4ToastMostrar(i18n("Adicionado ao rascunho"), 0, SDL_GetTicks());
  else if (editPendingCount() > 0) hub4RevisarDispararEnvioUnico(AIO_OP_APPLY_DRAFT, 0);
}

static void leveAbrir(void) {
  if (hubReadOnlyWgt()) {
    hub4ToastMostrar(i18n("Edição autenticada indisponível neste transporte (.wgt)."), 0, SDL_GetTicks());
    return;
  }
  if (!editState.r0Json) { hubAbrirPareamento(1); return; }
  int falta = leveChavesFaltando();
  char sub[320], l[160];
  if (editState.cachedLeveLigada && !falta) {
    hub4PerguntaAbrirSimples(i18n("Tudo pronto para rede fraca"),
      i18n("Até 3 fontes leves com som 5.1 ficam na lista. Remover tira só a regra do AIOStreams."),
      i18n("Manter"), i18n("Remover regra"), NULL, 1, levePerguntaCb, NULL);
    return;
  }
  sub[0] = 0;
  if (!editState.cachedLeveLigada) {
    snprintf(sub, sizeof sub, "%s", i18n("No AIOStreams: guarda até 3 fontes leves com som 5.1, sem furar seus filtros."));
    if (editState.cachedLimiteGlobal > 0) {
      snprintf(l, sizeof l, i18n("Limite de %d fontes na lista: as leves podem ficar de fora."), editState.cachedLimiteGlobal);
      size_t n = strlen(sub); snprintf(sub + n, sizeof sub - n, " %s", l);
    }
  }
  if (falta) {
    snprintf(l, sizeof l, i18n("Nesta TV: copia a chave do %s."), leveNomes(falta));
    size_t n = strlen(sub); snprintf(sub + n, sizeof sub - n, "%s%s", n ? " " : "", l);
  }
  hub4PerguntaAbrirSimples(i18n("Preparar para rede fraca?"), sub, i18n("Preparar"), NULL, i18n("Cancelar"),
                           0, levePerguntaCb, NULL);
}

static const char *leveEstado(void) {
  if (!editState.r0Json) return i18n("Conectar");
  if (!editState.cachedLeveLigada) return i18n("Preparar");
  for (int i = 0; i < editState.cachedDiffN; i++)
    if (!strncmp(editState.cachedDiffs[i].path, "excludedStreamExpressions", 25)) return i18n("Rascunho");
  return leveChavesFaltando() ? i18n("Falta a chave") : i18n("Pronto");
}
