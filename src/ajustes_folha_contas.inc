// A CONTA NOVA DE TV AO VIVO NA FOLHA DA TV (pranchas I-67 a I-72 e os erros do
// Fluxo 08): escolher o tipo, os dados, as conexoes (so o Xtream) e o erro. O
// rascunho (iptvForm), a gravacao (ajIptvSalvar) e os teclados sao os de sempre;
// editar uma conta que ja existe continua na pagina, linha a linha.
enum { CT_TIPO = 1, CT_DADOS, CT_CONEXOES, CT_ERRO };
enum { CT_SEGUIR = 30, CT_CELULAR, CT_CANCELAR, CT_MOSTRAR = 40 };
enum { CTE_LISTA = 1, CTE_EPG, CTE_MAC, CTE_GRAVAR };
static const int CT_TIPOS[3] = { IPTV_XTREAM, IPTV_M3U, IPTV_STALKER };
static int afCtCampos(int *op) {
  int n = 0;
  op[n++] = AJ_IPTV_NOME;
  if (iptvForm.tipo == IPTV_XTREAM) { op[n++] = AJ_XTREAM_SERVIDOR; op[n++] = AJ_XTREAM_USUARIO; op[n++] = AJ_XTREAM_SENHA; }
  else if (iptvForm.tipo == IPTV_M3U) { op[n++] = AJ_M3U_URL; op[n++] = AJ_M3U_EPG; }
  else { op[n++] = AJ_STALKER_PORTAL; op[n++] = AJ_STALKER_MAC; }
  return n;
}
static int afCtSenha(int i) { return iptvForm.tipo == IPTV_XTREAM && i == 3; }
static void afCtPasso(int p, int foco) { afCt.passo = p; afCt.foco = foco; if (foco < CT_SEGUIR) afCt.campo = foco; afSujo = 1; }
static void afCtTipo(int tipo) {
  if (iptvForm.tipo == tipo && iptvForm.nova) return;   // voltou ao mesmo tipo: o que foi digitado fica
  { int modo = afCt.modo; ajIptvLimparForm(); afCt.modo = modo; }
  iptvForm.tipo = tipo; iptvForm.nova = iptvForm.ativa = 1;
  iptvForm.sessao = nv_perfil_sessao_ler();
}
// "Adicionar conta Xtream" ja diz o tipo: abre nos dados; Voltar mostra a escolha.
static void afCtAbrir(int tipo) { afCtTipo(tipo); afCtPasso(CT_DADOS, 1); }
static void afCtFechar(void) { ajIptvLimparForm(); teclado_esquecer(); afSujo = 1; }
// O titulo e a dica do teclado de cada campo da conta (I-32, I-41, I-78).
static const char *afXtTitulo(int op) {
  const char *v = op == AJ_XTREAM_SERVIDOR ? "Servidor Xtream" : op == AJ_XTREAM_SENHA ? "Senha Xtream" : "Usuário Xtream";
  return !triBladeLayout() ? v : pgTexto(op == AJ_XTREAM_SERVIDOR ? "Servidor da conta Xtream" : op == AJ_XTREAM_SENHA ? "Senha da conta Xtream" : "Usuário da conta Xtream", v);
}
static const char *afXtDica(int op) {
  const char *v = op == AJ_XTREAM_SERVIDOR ? "Endereço e porta, sem http://" : "Como o provedor mandou";
  return !triBladeLayout() ? v : pgTexto(op == AJ_XTREAM_SERVIDOR ? "Endereço e porta, sem http:// e sem barra no fim." : op == AJ_XTREAM_SENHA ? "A senha fica oculta." : "Como o provedor mandou.", v);
}
static void afCtDigitar(int i, int celular) {
  int op[4], n = afCtCampos(op), o;
  if (i < 0 || i >= n) return;
  o = op[i]; stCampo = o; afCt.foco = afCt.campo = i; afSujo = 1;
  teclado_contexto(i18n(ajIptvAdicionarNome(iptvForm.tipo)));
  switch (o) {
    case AJ_IPTV_NOME: teclado_abrir_com("Nome da conta", "", 95, CUR_ALFA_URL, iptvForm.nome); teclado_permitir_vazio(1); teclado_aceitar_utf8(1); break;
    case AJ_XTREAM_SERVIDOR: teclado_abrir_com(afXtTitulo(o), afXtDica(o), 64, ST_ALFA_PORTAL, iptvForm.servidor); break;
    case AJ_XTREAM_USUARIO: teclado_abrir_com(afXtTitulo(o), afXtDica(o), 48, XT_ALFA_CONTA, iptvForm.usuario); break;
    case AJ_XTREAM_SENHA: teclado_abrir_com(afXtTitulo(o), afXtDica(o), 48, XT_ALFA_CONTA, NULL); teclado_tipo(TECLADO_TIPO_SENHA); teclado_mascarar(1); break;
    case AJ_M3U_URL: teclado_abrir_com("URL da lista M3U", "Endereço HTTP ou HTTPS", 1099, CUR_ALFA_URL, iptvForm.url); teclado_permitir_vazio(1); break;
    case AJ_M3U_EPG: teclado_abrir_com("URL da programação XMLTV", "Vazio usa a programação indicada pela lista M3U.", 1099, CUR_ALFA_URL, iptvForm.epg); teclado_permitir_vazio(1); break;
    case AJ_STALKER_PORTAL: teclado_abrir_com("Portal Stalker (MAC)", "Endereço e porta, sem http://", 64, ST_ALFA_PORTAL, iptvForm.servidor); break;
    default: teclado_abrir_com("MAC do portal", "Formato 00:1a:79:xx:xx:xx", 17, ST_ALFA_MAC, NULL); break;
  }
  if (celular) teclado_celular_abrir();
}
static void afCtDigitado(void) {   // o campo entrou no rascunho: o foco segue para o proximo, ou para o botao
  int op[4], n;
  if (afCt.passo != CT_DADOS) return;
  n = afCtCampos(op);
  afCt.foco = afCt.campo + 1 < n ? afCt.campo + 1 : CT_SEGUIR;
  afSujo = 1;
}
static const char *afCtValor(int op) { size_t n; char *s = ajIptvRascunho(op, &n); return s ? s : ""; }
static void afCtErro(int e, int campo) { afCt.erro = e; afCt.errCampo = campo; afCtPasso(CT_ERRO, CT_SEGUIR); }
static int afCtConferir(void) {   // 1 = pode seguir; senao leva ao campo que falta ou ao erro
  int op[4], n = afCtCampos(op), i;
  for (i = 1; i < n; i++) if (op[i] != AJ_M3U_EPG && !afCtValor(op[i])[0]) { afCtPasso(CT_DADOS, i); return 0; }
  if (iptvForm.tipo == IPTV_M3U) {
    if (!m3u_url_valida(iptvForm.url)) { afCtErro(CTE_LISTA, 1); return 0; }
    if (iptvForm.epg[0] && !m3u_url_valida(iptvForm.epg)) { afCtErro(CTE_EPG, 2); return 0; }
  }
  if (iptvForm.tipo == IPTV_STALKER && strlen(iptvForm.mac) != 17) { afCtErro(CTE_MAC, 2); return 0; }
  return 1;
}
static void afCtSalvar(void) {
  int modo = afCt.modo, xt = iptvForm.tipo == IPTV_XTREAM, antes = iptv_contas(NULL, 0);
  ajIptvSalvar();   // da certo: limpa o rascunho e fecha a folha
  if (iptv_contas(NULL, 0) <= antes) { afCtErro(CTE_GRAVAR, 0); return; }
  if (xt && modo) { xtream_definir_conexoes_modo(modo); valor[AJ_XTREAM_CONEXOES] = modo; }
}
static int afCtTemCelular(void) { return celb_digitar_disponivel(); }
static void afCtOk(void) {
  int f = afCt.foco;
  afSujo = 1;
  if (f == CT_CANCELAR) { afCtFechar(); return; }
  switch (afCt.passo) {
    case CT_TIPO: afCtTipo(CT_TIPOS[f]); afCtPasso(CT_DADOS, 0); return;
    case CT_DADOS:
      if (f == CT_MOSTRAR) afCt.mostra = !afCt.mostra;
      else if (f == CT_CELULAR) afCtDigitar(afCtSenha(afCt.campo) ? 1 : afCt.campo, 1);
      else if (f == CT_SEGUIR) { if (afCtConferir()) { if (iptvForm.tipo == IPTV_XTREAM) afCtPasso(CT_CONEXOES, afCt.modo); else afCtSalvar(); } }
      else afCtDigitar(f, 0);
      return;
    case CT_CONEXOES: if (f == CT_SEGUIR) afCtSalvar(); else afCt.modo = f; return;
    case CT_ERRO: if (f == CT_CELULAR || afCt.erro == CTE_GRAVAR) afCtSalvar(); else afCtPasso(CT_DADOS, afCt.errCampo); return;
  }
}
static void afCtEvento(SDL_Keycode k) {
  int op[4], n = afCt.passo == CT_DADOS ? afCtCampos(op) : afCt.passo == CT_ERRO ? 0 : 3, f = afCt.foco;
  int botao = f >= CT_SEGUIR && f <= CT_CANCELAR, meio = afCt.passo == CT_DADOS && afCtTemCelular();
  if (uxVoltar(k)) {
    if (afCt.passo == CT_TIPO) afCtFechar();
    else if (afCt.passo == CT_DADOS) { int t = iptvForm.tipo; afCtPasso(CT_TIPO, t == IPTV_XTREAM ? 0 : t == IPTV_M3U ? 1 : 2); }
    else afCtPasso(CT_DADOS, afCt.passo == CT_ERRO ? afCt.errCampo : n);
    if (afCt.passo == CT_DADOS && afCt.foco == 3 && !afCtSenha(3)) afCt.foco = CT_SEGUIR;
    return;
  }
  if (uxOk(k)) { afCtOk(); return; }
  afSujo = 1;
  if (f == CT_MOSTRAR) {
    if (k == SDLK_LEFT) f = 3; else if (k == SDLK_DOWN) f = CT_SEGUIR; else if (k == SDLK_UP) f = 2;
  } else if (botao) {
    if (k == SDLK_UP && n) f = afCt.passo == CT_CONEXOES ? 2 : n - 1;
    else if (k == SDLK_LEFT && f > CT_SEGUIR) f = f == CT_CANCELAR && !meio ? CT_SEGUIR : f - 1;
    else if (k == SDLK_RIGHT && f < CT_CANCELAR) f = f == CT_SEGUIR && !meio ? CT_CANCELAR : f + 1;
  } else if (k == SDLK_UP) { if (f > 0) f--; }
  else if (k == SDLK_DOWN) { if (f + 1 < n) f++; else if (afCt.passo != CT_TIPO) f = CT_SEGUIR; }
  else if (k == SDLK_RIGHT && afCt.passo == CT_DADOS && afCtSenha(f) && iptvForm.senha[0]) f = CT_MOSTRAR;
  afCt.foco = f;
  if (afCt.passo == CT_DADOS && f < n) afCt.campo = f;
}

// --- a cena -----------------------------------------------------------------------------
// Um endereco comprido vira "servidor/…/arquivo": a chave que mora no meio nao aparece.
static void afCtCurto(const char *u, char *s, size_t cap) {
  const char *h = strstr(u, "://"), *b, *q, *f;
  h = h ? h + 3 : u;
  if (strchr(h, '@')) h = strchr(h, '@') + 1;
  b = strchr(h, '/'); q = strchr(h, '?');
  if (!b || (q && q < b)) { snprintf(s, cap, "%.*s%s", q ? (int)(q - h) : 90, h, q ? "?…" : ""); return; }
  f = b;
  for (const char *p = b; *p && (!q || p < q); p++) if (*p == '/') f = p;
  snprintf(s, cap, "%.*s%s%.*s%s", (int)(b - h), h, f > b ? "/…" : "", q ? (int)(q - f) : 40, f, q ? "?…" : "");
}
// O MAC vale como senha: so o prefixo do fabricante aparece.
static void afCtMac(char *s, size_t cap) {
  int i, n = (int)strlen(iptvForm.mac);
  snprintf(s, cap, "%.*s", n < 9 ? n : 9, iptvForm.mac);
  for (i = 9; i < n && strlen(s) + 4 < cap; i++) strcat(s, i % 3 == 2 ? ":" : "•");
}
static void afMontarContas(void) {
  static const char *const PASSO[] = { "Escolher tipo", "Dados da conta", "Conexões", "Pronto" };
  static const char *const T_ROT[3] = { "Xtream", "M3U", "Stalker" }, *const T_IC[3] = { "aj_server", "aj_list-video", "aj_router" };
  static const char *const T_SUB[3] = { "Servidor, usuário e senha", "Endereço da lista e da programação XMLTV", "Portal com MAC" };
  static const char *const C_SUB[3] = { "Decide na entrada, pelo que o provedor informa", "Trata a conta como de uma conexão só", "Não limita; o provedor decide" };
  int xt = afCt.passo == CT_TIPO || iptvForm.tipo == IPTV_XTREAM, i, n = 0;
  const char *p[4];
  TfCena *c = tfMontar(afOnde, AF_CONTAS, afCt.passo * 8 + (afCt.passo == CT_TIPO ? 0 : iptvForm.tipo), afLarg > 0 ? afLarg : TF_LISTA,
                       i18n(afCt.passo == CT_TIPO ? "Adicionar fonte de TV ao vivo" : ajIptvAdicionarNome(iptvForm.tipo)), 0);
  float y = TFA_Y, x = 32;
  char s[420], u[200];
  for (i = 0; i < 4; i++) if (i != 2 || xt) p[n++] = i18n(PASSO[i]);
  if (afLarg <= 0) tfPassos(c, p, n, afCt.passo == CT_TIPO ? 0 : afCt.passo == CT_CONEXOES ? 2 : 1);
  if (afCt.passo == CT_TIPO) {
    for (i = 0; i < 3; i++, y += TFA_LINHA_P) tfAssLinha(c, y, afCt.foco == i, NULL, 0, T_IC[i], T_ROT[i], i18n(T_SUB[i]), NULL, 1, afPontFocar, NULL, i);
    afPronta( y + 28);
    return;
  }
  if (afCt.passo == CT_CONEXOES) {
    tfTexto(c, TXT_VOD_22M, i18n("Conta com limite de conexões"), 52, 150, c->w - 104, AF_FG, TF_ESQ);
    tfTexto(c, TXT_VOD_21R, i18n("O provedor informa o limite depois que a conta entra."), 52, 184, c->w - 104, AF_88, TF_ESQ);
    for (i = 0, y = 218; i < 3; i++, y += 93) {
      GfxRect r = { 32, y, c->w - 64, 88 };
      if (afCt.foco == i) tfFoco(c, TFF_LINHA, r, TF_R_LINHA);
      tfAlvo(c, r, afPontFocar, NULL, i, 0);
      tfTexto(c, afCt.foco == i ? TXT_VOD_22B : TXT_VOD_22M, i18n(V_CONEXOES[i]), 52, y + 29, c->w - 160, AF_FG, TF_ESQ);
      tfTexto(c, TXT_VOD_21R, i18n(C_SUB[i]), 52, y + 59, c->w - 160, AF_88, TF_ESQ);
      if (afCt.modo == i) tfIcone(c, "aj_check", c->w - 65, y + 44, 24, AF_FG);
    }
    y += 14;
    x = tfAssBotao(c, 40, y, i18n("Salvar"), 0, afCt.foco == CT_SEGUIR, 1, afPontFocar, NULL, CT_SEGUIR);
    tfAssBotao(c, x, y, i18n("Cancelar"), 0, afCt.foco == CT_CANCELAR, 1, afPontFocar, NULL, CT_CANCELAR);
    afPronta( y + TF_BOTAO_H + 28);
    return;
  }
  if (afCt.passo == CT_ERRO) {
    const char *t = afCt.erro == CTE_LISTA ? "A lista não abriu" : afCt.erro == CTE_EPG ? "A programação não abriu" : afCt.erro == CTE_MAC ? "O MAC está incompleto" : "Não foi possível salvar";
    const char *b = afCt.erro == CTE_MAC ? "Corrigir o MAC" : afCt.erro == CTE_GRAVAR ? "Tentar de novo" : "Corrigir a URL";
    if (afCt.erro == CTE_MAC) snprintf(s, sizeof s, i18n("O MAC %s tem menos de 12 dígitos. Nada foi salvo."), (afCtMac(u, sizeof u), u));
    else if (afCt.erro == CTE_GRAVAR) snprintf(s, sizeof s, "%s", i18n("Não foi possível salvar. O valor anterior foi mantido."));
    else { afCtCurto(afCt.erro == CTE_LISTA ? iptvForm.url : iptvForm.epg, u, sizeof u); snprintf(s, sizeof s, i18n("O endereço %s não é válido. Nada foi salvo."), u); }
    y = tfAssErro(c, y, i18n(t), s);
    x += tfBotao(c, x, y, 0, TF_BOTAO_H, i18n(b), afCt.erro == CTE_GRAVAR ? "aj_refresh-cw" : NULL, TFF_BRANCO, afCt.foco == CT_SEGUIR, 1, afPontFocar, NULL, CT_SEGUIR, 0) + 12;
    tfBotao(c, x, y, 0, TF_BOTAO_H, i18n("Cancelar"), NULL, TFF_BRANCO, afCt.foco == CT_CANCELAR, 1, afPontFocar, NULL, CT_CANCELAR, 0);
    afPronta( y + TF_BOTAO_H + 28);
    return;
  }
  { int op[4], sen, so = iptvForm.tipo == IPTV_STALKER;
    n = afCtCampos(op);
    for (i = 0; i < n; i++) {
      const char *v = afCtValor(op[i]), *rot = op[i] == AJ_IPTV_NOME ? "Nome da conta" : op[i] == AJ_XTREAM_SERVIDOR ? "Servidor" : op[i] == AJ_XTREAM_USUARIO ? "Usuário" :
        op[i] == AJ_XTREAM_SENHA ? "Senha" : op[i] == AJ_M3U_URL ? "URL da lista M3U" : op[i] == AJ_M3U_EPG ? "URL da programação XMLTV" : op[i] == AJ_STALKER_PORTAL ? "Endereço do portal" : "MAC do portal";
      const char *dica = op[i] == AJ_M3U_URL ? "Endereço HTTP ou HTTPS" : op[i] == AJ_M3U_EPG ? "Vazio usa a programação indicada pela lista M3U." : op[i] == AJ_STALKER_MAC ? "00:1A:79:••:••:••" :
        op[i] == AJ_XTREAM_USUARIO || op[i] == AJ_XTREAM_SENHA ? "Como o provedor mandou" : op[i] ==  AJ_IPTV_NOME ? "" : "Endereço e porta, sem http://";
      sen = afCtSenha(i);
      s[0] = 0;
      if (op[i] == AJ_M3U_URL || op[i] == AJ_M3U_EPG) { if (v[0]) afCtCurto(v, s, sizeof s); }
      else if (sen && !afCt.mostra) { int k, m = (int)strlen(v); if (m > 24) m = 24; for (k = 0; k < m; k++) memcpy(s + k * 3, "•", 4); }
      else if (op[i] == AJ_STALKER_MAC) afCtMac(s, sizeof s);
      else snprintf(s, sizeof s, "%s", v);
      if (op[i] == AJ_IPTV_NOME) snprintf(u, sizeof u, "%s %d", so ? "Stalker" : xt ? "Xtream" : "M3U", ajIptvQuantos(iptvForm.tipo) + 1);
      else snprintf(u, sizeof u, "%s", i18n(dica));
      y = tfAssCampo(c, y, i18n(rot), s, u, afCt.foco == i, sen && v[0] ? i18n(afCt.mostra ? "Ocultar" : "Mostrar") : NULL, afCt.foco == CT_MOSTRAR && sen, afPontFocar, NULL, i, CT_MOSTRAR);
    }
    x = tfAssBotao(c, x, y - 3, i18n(xt ? "Continuar" : "Salvar"), 1, afCt.foco == CT_SEGUIR, 1, afPontFocar, NULL, CT_SEGUIR);
    if (afCtTemCelular()) x = tfAssBotaoIc(c, x, y - 3, "aj_smartphone", i18n("Digitar pelo celular"), 0, afCt.foco == CT_CELULAR, 1, afPontFocar, NULL, CT_CELULAR);
    tfAssBotao(c, x, y - 3, i18n("Cancelar"), 0, afCt.foco == CT_CANCELAR, 1, afPontFocar, NULL, CT_CANCELAR);
    afPronta( y + 82);
  }
}
