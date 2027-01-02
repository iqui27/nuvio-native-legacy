// PEDIDOS CIFRADOS DO CELULAR (compcofre.h), incluido por app.c. Cada um e um JSON
// {"s":numero crescente,"op":"...",...} e recebe {"op":"...","r":s,"ok":0|1,...}.
// A TV so responde fatos e codigos; as frases sao do celular, no idioma dele.
// Nada daqui vai para o registro: o texto pode ser uma senha.
static void compCofreExecutar(const CompCofre *de, const char *j) {
  static char r[COMPCOFRE_TEXTO_MAX + 1], meio[COMPCOFRE_TEXTO_MAX - 160];
  static char a[2048], b[2048], c[1024];
  const char *fim = js_fim(j);
  char op[24] = "", nome[96] = "";
  double s = js_num(j, fim, "s", 0);
  int ok = 0;
  meio[0] = 0;
  js_texto_raiz_em(j, fim, "op", op, sizeof op);
  if (!strcmp(op, "campo")) {
    a[0] = 0;
    js_texto_raiz_em(j, fim, "texto", a, sizeof a);
    tecladocel_remetente(de->celNome);
    ok = teclado_campo_receber(js_int(j, fim, "id", 0), a, js_int(j, fim, "pronto", 0));
  } else if (!strcmp(op, "canais")) {
    int k, n, de0 = js_int(j, fim, "de", 0);
    static char lista[COMPCOFRE_TEXTO_MAX - 400];
    n = g5ui_celular_lista(de0 > 0 ? de0 : 0, lista, sizeof lista);
    k = snprintf(meio, sizeof meio, ",\"n\":%d,\"de\":%d,\"c\":[%s]", n, de0, lista);
    ok = k > 0 && k < (int)sizeof meio;
  } else if (!strcmp(op, "canais_mudar")) {
    ok = g5ui_celular_aplicar(j);
  } else if (!strcmp(op, "fonte")) {
    unsigned id;
    int t = js_int(j, fim, "tipo", 0);
    a[0] = b[0] = c[0] = 0;
    js_texto_raiz_em(j, fim, "nome", nome, sizeof nome);
    js_texto_raiz_em(j, fim, "a", a, sizeof a);
    js_texto_raiz_em(j, fim, "b", b, sizeof b);
    js_texto_raiz_em(j, fim, "senha", c, sizeof c);
    id = ajustes_celular_fonte(t == 3 ? IPTV_STALKER : t == 2 ? IPTV_M3U : IPTV_XTREAM, nome, a, b, c);
    ok = id != 0;
    snprintf(meio, sizeof meio, ",\"id\":%u", id);
  } else if (!strcmp(op, "fonte_estado")) {
    unsigned id = (unsigned)js_num(j, fim, "id", 0);
    int t = js_int(j, fim, "tipo", 0);
    int http = 0, m3u = t == 2, stk = t == 3;
    int falha = (m3u || stk) ? 0 : xtream_fonte_estado(id, &http);
    ok = id != 0;
    snprintf(meio, sizeof meio, ",\"total\":%d,\"falha\":%d,\"http\":%d",
             stk ? (stalker_fonte_configurado(id) ? 1 : 0) : m3u ? m3u_fonte_total(id) : xtream_fonte_total(id), falha, http);
  } else if (!strcmp(op, "debrid_lista")) {
    static char lista[1024];
    ok = ajustes_debrid_celular_lista(lista, sizeof lista);
    if (ok) snprintf(meio, sizeof meio, ",\"l\":[%s]", lista);
  } else if (!strcmp(op, "debrid_salvar")) {
    a[0] = b[0] = 0;
    js_texto_raiz_em(j, fim, "servico", a, sizeof a);
    js_texto_raiz_em(j, fim, "chave", b, sizeof b);
    ok = ajustes_debrid_celular(a, b);
  } else if (!strcmp(op, "servidor_salvar")) {
    int t = js_int(j, fim, "tipo", 0);
    a[0] = b[0] = c[0] = 0;
    js_texto_raiz_em(j, fim, "url", a, sizeof a);
    js_texto_raiz_em(j, fim, "pasta", nome, sizeof nome);
    js_texto_raiz_em(j, fim, "usuario", b, sizeof b);
    js_texto_raiz_em(j, fim, "senha", c, sizeof c);
    ok = ajustes_celular_servidor(t, a, nome, b, c);
  } else if (!strcmp(op, "chave_api")) {
    a[0] = b[0] = 0;
    js_texto_raiz_em(j, fim, "id", a, sizeof a);
    js_texto_raiz_em(j, fim, "valor", b, sizeof b);
    ok = ajustes_celular_chave_api(a, b);
  } else if (!strcmp(op, "link_salvar")) {
    a[0] = b[0] = 0;
    js_texto_raiz_em(j, fim, "id", a, sizeof a);
    js_texto_raiz_em(j, fim, "url", b, sizeof b);
    ok = ajustes_celular_link(a, b);
  } else if (!strcmp(op, "filtro_salvar")) {
    a[0] = b[0] = 0;
    js_texto_raiz_em(j, fim, "id", a, sizeof a);
    js_texto_raiz_em(j, fim, "valor", b, sizeof b);
    ok = !strcmp(a, "sense_regra") ? farolgostoui_celular_regra(b) : ajustes_celular_filtro(a, b);
  } else if (!strcmp(op, "aio") || !strcmp(op, "aio_abrir")) {
    if (player_aberto()) snprintf(meio, sizeof meio, ",\"player\":1");
    else {
      if (!strcmp(op, "aio_abrir")) {
        ok = aioui_celular_abrir(js_int(j, fim, "i", -1), (unsigned)js_int(j, fim, "v", -1),
                                js_int(j, fim, "perfil", -1));
      } else {
        a[0] = b[0] = c[0] = 0;
        js_texto_raiz_em(j, fim, "origem", a, sizeof a);
        js_texto_raiz_em(j, fim, "uuid", b, sizeof b);
        js_texto_raiz_em(j, fim, "senha", c, sizeof c);
        if (strlen(a) < 1024 && strlen(b) < sizeof b - 1 && strlen(c) < 768)
          ok = aioui_celular_conectar(a, b, c);
        if (ok) aioui_celular_resumo(meio, sizeof meio, 0);
      }
      if (ok && companionui_aberta()) companionui_fechar();
      if (ok && central_aberta()) central_fechar();
    }
  } else if (!strcmp(op, "aio_estado") || !strcmp(op, "aio_lista")) {
    ok = aioui_celular_resumo(meio, sizeof meio, !strcmp(op, "aio_lista"));
  } else if (!strcmp(op, "registro")) {
    static char lista[COMPCOFRE_TEXTO_MAX - 400];
    int n = registro_celular(js_int(j, fim, "sev", 0), lista, sizeof lista);
    ok = n >= 0;
    snprintf(meio, sizeof meio, ",\"l\":[%s]", lista);
  } else if (!strcmp(op, "recibo") || !strcmp(op, "recibo_estado")) {
    AvisosEnvio e;
    if (op[6] == 0) avisos_enviar_registro_atual();
    avisos_envio_info(&e);
    ok = 1;
    snprintf(meio, sizeof meio, ",\"e\":%d,\"motivo\":%d,\"codigo\":\"%s\"", e.estado, e.motivo, e.codigo);
  } else op[0] = 0;   // pedido de um celular mais novo que esta TV
  snprintf(r, sizeof r, "{\"op\":\"%s\",\"r\":%.0f,\"ok\":%d%s}", op, s, ok, meio);
  companion_responder_cofre(de, r);
  compcofre_apagar(a, sizeof a); compcofre_apagar(b, sizeof b); compcofre_apagar(c, sizeof c);
}

static void compCofrePasso(void) {
  static CompCofre de;
  static char j[COMPCOFRE_TEXTO_MAX + 1];
  if (!companion_pegar_cofre(&de, j, sizeof j)) return;   // um por quadro
  compCofreExecutar(&de, j);
  compcofre_apagar(j, sizeof j);
}

static void compCofreCampo(CompEstadoTela *st) {
  st->campoId = teclado_campo_id();
  if (st->campoId)
    teclado_campo_info(st->campoTitulo, sizeof st->campoTitulo, st->campoDica, sizeof st->campoDica,
                       &st->campoSenha, &st->campoMax);
}
