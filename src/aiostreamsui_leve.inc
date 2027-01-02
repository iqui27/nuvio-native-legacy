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
 * O QUE A REGRA NÃO ALCANÇA:
 *   - O limite TOTAL (resultLimits.global) corta antes de olhar a marca: quem usa
 *     um é avisado na pergunta.
 *   - As "exigidas" rodam depois: podem tirar uma das 3, e outra não entra no lugar.
 *   - Uma fonte que outra regra já livrou de TODAS as etapas passa a ficar livre só
 *     dos limites (o passthrough do AIOStreams não soma com o "todas").
 *   - Configuração filha que herda os filtros ignora as próprias regras: não se
 *     oferece. Antes do AIOStreams 2.24 a regra não tem "enabled": idem.
 *
 * "Ligada" se lê em dois lugares: no rascunho (cachedLeveLigada) e no servidor
 * (cachedLeveServidor). Só o servidor diz "Pronto". As chaves vêm do servidor.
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

static int leveVersaoAntiga(void) {
  const char *v = snap.versaoInstancia[0] ? snap.versaoInstancia : snap.versao;
  int a = 0, b = 0;
  if (*v == 'v' || *v == 'V') v++;
  return sscanf(v, "%d.%d", &a, &b) == 2 && (a < 2 || (a == 2 && b < 24));
}
static int levePendente(void) { return editState.cachedLeveLigada != editState.cachedLeveServidor; }

/* Lê do servidor, não do rascunho: chave que a pessoa ainda não revisou não fica
 * na TV. A chave nunca vai para mensagem, log ou tela. */
static int leveCopiarChaves(int m) {
  AioJsonArena a; AioJsonDoc d;
  int ok = 0;
  if (!m || !editState.r0Json || !aiojson_arena_init(&a, AIOJSON_DEFAULT_ARENA_CAP)) return 0;
  const AioJsonNode *l = aiojson_parse(&a, editState.r0Json, editState.r0Len, &d) == AIOJSON_OK && d.root
                         ? aiojson_path(d.root, "services") : NULL;
  if (l && l->type == AIOJSON_ARRAY) for (const AioJsonElem *e = l->u.arr.first; e; e = e->next) for (int s = 0; s < 2; s++) {
    char id[32] = "", k[200] = "";
    int b = 0;
    if (!(m & ~ok & (1 << s)) || !e->val || e->val->type != AIOJSON_OBJECT) continue;
    aiojson_node_str(aiojson_obj_get(e->val, "id"), id, sizeof id);
    aiojson_node_bool(aiojson_obj_get(e->val, "enabled"), &b);
    if (!b || strcasecmp(id, kLeveServ[s])) continue;
    if (aiojson_node_str(aiojson_path(e->val, "credentials.apiKey"), k, sizeof k) && leveChaveValida(k) &&
        ajustes_debrid_celular(kLeveServ[s], k)) ok |= 1 << s;
    wipeBuf(k, sizeof k);
  }
  if (a.buf && a.used) wipeBuf(a.buf, a.used);
  aiojson_arena_free(&a);
  return ok;
}

/* A cópia da chave falhou e a regra foi: o aviso sai junto do "salvo", senão o
 * toast da gravação o apaga. */
static int leveFaltouChave;
static void leveAposAplicar(Uint32 agora) {
  if (leveFaltouChave && editState.cachedLeveServidor && leveChavesFaltando())
    hub4ToastMostrar(i18n("Regra salva. A chave não foi copiada para esta TV."), 1, agora);
  leveFaltouChave = 0;
}

static void levePerguntaCb(int acao, void *ctx) {
  (void)ctx;
  int antes = editPendingCount(), idx = editState.cachedLeveIdx, mudou = 0;
  char p[64];
  leveFaltouChave = 0;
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
    leveFaltouChave = ok != falta;
    if (idx >= 0) {
      snprintf(p, sizeof p, "excludedStreamExpressions.%d.enabled", idx);
      mudou = editSetRawPath(p, "true");
      /* O caminho com número acertaria outra regra se a lista mudasse na web. Pela
       * lista inteira, a mudança de lá vira conflito, e a pessoa decide. */
      if (mudou) editCompactTouched("excludedStreamExpressions");
    } else {
      mudou = editArrInsertRaw("excludedStreamExpressions", editArrCount("excludedStreamExpressions"),
                               "{\"expression\":\"" LEVE_EXPR "\",\"enabled\":true}");
    }
  } else return;
  if (!mudou) { hub4ToastMostrar(i18n("Não foi possível agora. Tente novamente."), 0, SDL_GetTicks()); return; }
  editRefreshCache();
  /* Envia ANTES de abrir a revisão: com o pedido em voo ela não pergunta de novo.
   * Se o envio não sair, a revisão abre a pergunta normal, e Cancelar vale. */
  if (antes <= 0 && editPendingCount() > 0) hub4RevisarDispararEnvioUnico(AIO_OP_APPLY_DRAFT, 0);
  mudar(REVISAR);
  /* Rascunho anterior da pessoa não vai junto sem ela rever. */
  if (antes > 0) hub4ToastMostrar(i18n("Adicionado ao rascunho"), 0, SDL_GetTicks());
}

static void leveAbrir(void) {
  if (hubReadOnlyWgt()) {
    hub4ToastMostrar(i18n("Edição autenticada indisponível neste transporte (.wgt)."), 0, SDL_GetTicks());
    return;
  }
  if (!editState.r0Json) { hubAbrirPareamento(1); return; }
  /* Regra só no rascunho (envio que falhou, por exemplo): falta revisar e aplicar. */
  if (levePendente()) { mudar(REVISAR); return; }
  if (editState.cachedLeveHerda) {
    hub4ToastMostrar(i18n("Esta configuração herda os filtros de outra. Prepare na principal."), 0, SDL_GetTicks());
    return;
  }
  if (leveVersaoAntiga()) {
    hub4ToastMostrar(i18n("Precisa do AIOStreams 2.24 ou mais novo."), 0, SDL_GetTicks());
    return;
  }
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
  if (levePendente()) return i18n("Rascunho");
  if (editState.cachedLeveHerda) return i18n("Herdada");
  if (leveVersaoAntiga()) return i18n("Indisponível");
  if (!editState.cachedLeveServidor) return i18n("Preparar");
  return leveChavesFaltando() ? i18n("Falta a chave") : i18n("Pronto");
}
