// AJUSTES · RODADA 2: O SEGUNDO NIVEL DAS PAGINAS DE SERVICO (pranchas WbsLZ, y7GHP, svODf,
// mLc13 e k3y2p). OK num cartao troca a pagina por esta cena; o estado e as teclas seguem
// em quem ja os tinha (debFolha*, pgVinc, os vinculos e afCt). O assistente de servidores
// (srvsetup_pagina.inc) usa o mesmo lugar por ajustes_pagina.
#include "ajustes_cena.h"
static Folha psF, psEt;
static int psQuadro;
static unsigned psResumo;
static void psEmbDes(GfxRect r, int p, float a) { (void)p; emDesenhar(triSubmenu >= 0 ? emDoItem(triSubmenu) : 0, r, r.h * 0.24f, a); }
static int psMarcaDeb(int op) { return op == AJ_DEBRID_RD ? AC_RD : op == AJ_DEBRID_TB ? AC_TB : op == AJ_DEBRID_PM ? AC_PM : AC_AD; }
static int psMarcaServ(const char *s) { return !strcmp(s, "Trakt") ? AC_TRAKT : !strcmp(s, "Simkl") ? AC_SIMKL : !strcmp(s, "Discord") ? AC_DISCORD : strstr(s, "Plex") ? AC_PLEX : AC_JELLYFIN; }
static int psCenaTipo(void) {
  if (!r2Ativo() || r2Nivel() != 3) return PC_NADA;
  if (frAberta == 6) return PC_FIL;
  if (frAberta || capFolha) return PC_LISTA;
  if (!psNaPagina()) return PC_NADA;
  if (clAberta()) return PC_CEL;
  if (ajVinculoAtivo() && !traktauth_aguardando()) return PC_COD;
  if (afCt.passo) return PC_CTA;
  if (debFolhaOp) return PC_DEB;
  return pgVinc >= 0 ? PC_VINC : PC_NADA;
}
static float psCenaA(void) { return triClamp((psHosp - 0.35f) / 0.65f, 0, 1); }
int ajustes_pagina(GfxRect *pag, GfxRect *col, float *a) {
  GfxRect c[4];
  if (!r2Ativo() || !psNaPagina() || SDL_GetTicks() - psVista > 250) return 0;
  r2Colunas(1, c);
  if (pag) *pag = psPagR();
  if (col) *col = c[1];
  if (a) *a = psCenaA();
  return 1;
}
static const char *psListaTit(void) { return capFolha ? "Capítulos no player" : frAberta == 8 ? "Contas de TV ao vivo" : frAberta == 4 ? "Ordem e limites dos provedores" : frAberta == 5 ? "Ordem e limites dos add-ons" : frAberta == 7 ? "Ordem das notas" : frAberta == 3 ? "Ordem dos add-ons" : frAberta == 2 ? "Plugins permitidos" : "Add-ons permitidos"; }
static const char *psTrilha(void) {
  static char b[200];
  if (srvsetup_na_pagina()) return srvsetup_titulo();
  if (psAjuda) return i18n(psAjuda == PS_AJ_TRAKT ? "Trakt ou Simkl?" : "Ajuda");
  switch (psCenaTipo()) {
    case PC_FIL: return i18n("Filtros das fontes");
    case PC_CEL: return clTitulo();
    case PC_LISTA: return i18n(psListaTit());
    case PC_DEB: return debOpNome(debFolhaOp);
    case PC_VINC: return pgVinc == AJ_TRAKT ? "Trakt" : "Simkl";
    case PC_COD: snprintf(b, sizeof b, i18n("Conectar %s"), afV.serv); return b;
    case PC_CTA: return i18n(afCt.passo == CT_TIPO ? "Adicionar conta" : ajIptvAdicionarNome(iptvForm.tipo));
  }
  return NULL;
}
// --- DEBRID ------------------------------------------------------------------------------
static void psDebAcao(int i, int b) { (void)b; debFolhaFoco = i; }
static void psQuando(time_t q, char *b, size_t n) {
  time_t ja = time(NULL);
  struct tm t, h;
  char s[24];
  b[0] = 0;
  if (q <= 0 || !localtime_r(&q, &t) || !localtime_r(&ja, &h)) return;
  if (t.tm_yday == h.tm_yday && t.tm_year == h.tm_year) { strftime(s, sizeof s, "%H:%M", &t); snprintf(b, n, "%s, %s", i18n("Hoje"), s); }
  else strftime(b, n, "%d/%m %H:%M", &t);
}
static void psDebConectar(TfCena *c, int m, const char *nome) {
  float cw = (c->w - 108) * 0.5f, x2 = AC_PAD + cw + 28, h = c->h - AC_Y - 40, y, q = fminf(320, cw * 0.5f - 40);
  int tem = celb_disponivel(), qr = celb_embutido(CELB_ADDON);
  const char *av = celb_aviso_curto(CELB_ADDON), *u = celular_url ? celular_url() : "";
  char s[300];
  snprintf(s, sizeof s, i18n("Conectar %s"), nome);
  acCabeca(c, m, s, i18n("A chave fica só nesta TV. O Nuvio confere a conta na hora."));
  acCartao(c, (GfxRect){ AC_PAD, AC_Y, cw, h }, m, 1);
  acCartao(c, (GfxRect){ x2, AC_Y, cw, h }, AC_NEUTRO, 0);
  acFimFundo(c);
  tfTexto(c, TXT_G26B, i18n(tem ? "Aponte a câmera do celular" : "Digite a chave aqui na TV"), 70, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
  if (tem) {
    float tx = 70 + q + 26, tw = cw - 86 - q;
    if (qr && !av && u && u[0]) tfQr(c, u, 70, AC_Y + 86, q, 1);
    else { tfLivre(c, acFundoDes, (GfxRect){ 70, AC_Y + 86, q, q }, 80); tfIcone(c, "aj_qr-code", 70 + q * 0.5f, AC_Y + 86 + q * 0.5f, 72, AC_38); }
    tfBloco(c, TXT_AJ_SUB, i18n("A página do Nuvio abre no celular. Cole a chave lá e ela aparece aqui sozinha."), tx, AC_Y + 100, tw, 28, AC_88, 6);
    acEstado(c, 70, AC_Y + 86 + q + 34, av ? NV_C_PRESSURE_CRIT : NV_C_PRESSURE_WARN, i18n(av ? av : "Esperando a chave do celular"), cw - 60);
  } else tfBloco(c, TXT_AJ_TEXTO, i18n("O teclado da TV aceita a chave inteira. Ela aparece mascarada enquanto você digita."), 70, AC_Y + 100, cw - 60, 31, AC_88, 4);
  y = AC_Y + h - 86;
  { float x = 70;
    x += acBotao(c, x, y, 0, "aj_keyboard", i18n("Digitar na TV"), debFolhaFoco == 1, 1, psDebAcao, NULL, 1) + 12;
    if (tem) acBotao(c, x, y, 0, NULL, i18n("Cancelar"), debFolhaFoco == 9, 1, psDebAcao, NULL, 9); }
  tfTexto(c, TXT_G26B, i18n("Onde encontro a chave?"), x2 + 30, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
  y = AC_Y + 90;
  snprintf(s, sizeof s, "%s", i18n(debOpUrlDica(debFolhaOp)));
  y = acPasso(c, x2 + 30, y, cw - 60, 1, i18n("Entre no site com a sua conta"), i18n("Pelo celular ou pelo computador."));
  y = acPasso(c, x2 + 30, y, cw - 60, 2, i18n("Copie a chave"), s);
  acPasso(c, x2 + 30, y, cw - 60, 3, i18n("Envie para a TV"), i18n(tem ? "Pelo QR ao lado ou digitando com o controle." : "Digitando com o controle."));
  acNota(c, x2 + 30, AC_Y + h - 30, cw - 60, "aj_shield-check", i18n("Não mostre a chave a ninguém. Ela dá acesso à sua conta."));
}
static void psDebGerir(TfCena *c, int m, const char *nome) {
  int ac[5], n = pgDebAcoes(ac), i, sv = debServicoDeOp(debFolhaOp), e = sv >= 0 ? atomic_load_explicit(&debTesteSlot[sv].est, memory_order_acquire) : 0, tem = 0, ruim;
  int testando = e == 1 || e == 3;
  float y = AC_Y, wl = 560.0f * (c->w - 80) / 1236.0f, x2 = AC_PAD + wl + 28, w2 = c->w - AC_PAD - x2, h = c->h - AC_Y - AC_PAD, yy;
  DebridStatusConta st;
  char s[200], k[40] = "";
  memset(&st, 0, sizeof st);
  if (sv >= 0) tem = debrid_status_cache(sv, &st);
  ruim = tem && (st.expirado || st.estado == DEBRID_CONTA_RECUSADA || st.estado == DEBRID_CONTA_SEM_PLANO);
  acCabeca(c, m, nome, i18n(ruim ? "A conta precisa de atenção." : tem && st.estado == DEBRID_CONTA_PREMIUM ? "Conectado e pronto para tocar." : "A chave está salva nesta TV."));
  acCartao(c, (GfxRect){ x2, AC_Y, w2, h }, m, 0);
  acFimFundo(c);
  for (i = 0; i < n; i++, y += AC_LP) {
    int a = ac[i], arm = debRemoverArmado == debFolhaOp;
    acLinha(c, (GfxRect){ AC_PAD, y, wl, AC_LN }, a == 2 ? "aj_circle-check-big" : a == 3 ? "aj_trash-2" : "aj_key-round",
            i18n(a == 2 ? testando ? "Testando…" : "Testar a conta agora" : a == 3 ? arm ? "Remover mesmo?" : "Remover desta TV" : "Trocar a chave"),
            i18n(a == 2 ? "Confere a chave e a validade" : a == 3 ? arm ? "OK de novo remove. Qualquer seta cancela." : "A sua assinatura continua igual" : celb_disponivel() ? "Pelo celular ou digitando aqui" : "Digitando aqui"),
            debFolhaFoco == a, psDebAcao, NULL, a);
  }
  acEstado(c, x2 + 30, AC_Y + 43, testando ? NV_C_PRESSURE_WARN : ruim ? NV_C_PRESSURE_CRIT : tem ? NV_C_PRESSURE_OK : NV_C_GLASS_FG_38,
           i18n(testando ? "Testando…" : st.expirado ? "Assinatura vencida" : st.estado == DEBRID_CONTA_RECUSADA ? "Chave recusada" : st.estado == DEBRID_CONTA_SEM_PLANO ? "Conta sem plano premium" : tem ? "Conta premium" : "Ainda não testada"), w2 - 60);
  yy = AC_Y + 77;
  if (tem && st.estado == DEBRID_CONTA_PREMIUM && !st.expirado && st.data[0]) {
    float f = triClamp((float)st.diasRestantes / 180.0f, 0.02f, 1);
    snprintf(s, sizeof s, i18n("%d dias"), st.diasRestantes);
    tfTexto(c, TXT_AJ_NUM64, s, x2 + 30, yy + 32, w2 - 60, AC_FG, TF_ESQ);
    snprintf(s, sizeof s, i18n("Vale até %s"), st.data);
    tfTexto(c, TXT_AJ_TEXTO, s, x2 + 30, yy + 90, w2 - 60, AC_88, TF_ESQ);
    tfRet(c, (GfxRect){ x2 + 30, yy + 117, w2 - 60, 8 }, 4, NV_C_GLASS_CHIP);
    tfRet(c, (GfxRect){ x2 + 30, yy + 117, (w2 - 60) * f, 8 }, 4, st.expirandoEmBreve ? NV_C_PRESSURE_WARN : AC_MARCAS[m].cor);
    yy += 152;
  } else {
    tfTexto(c, TXT_G30B, i18n(ruim ? "As fontes desta conta não tocam" : "Teste para ver a validade"), x2 + 30, yy + 24, w2 - 60, AC_FG, TF_ESQ);
    tfBloco(c, TXT_AJ_SUB, tem && st.msg[0] ? i18n(st.msg) : i18n("O teste pergunta ao serviço se a conta está ativa. Leva alguns segundos."), x2 + 30, yy + 68, w2 - 60, 28, AC_88, 2);
    yy += 138;
  }
  debrid_chave_mascarada(DEB_SERV[debIdx(debFolhaOp)], k, sizeof k);
  yy = acDado(c, x2 + 30, yy, w2 - 60, i18n("Chave"), k);
  psQuando(tem ? st.consultadoEm : 0, s, sizeof s);
  yy = acDado(c, x2 + 30, yy, w2 - 60, i18n("Conferida"), s);
  acDado(c, x2 + 30, yy, w2 - 60, i18n("Vale para"), i18n(textoValor(AJ_PROVEDORES_ESCOPO)));
  if (tem && !ruim) acNota(c, x2 + 30, AC_Y + h - 30, w2 - 60, "aj_bell", i18n("O Nuvio avisa quando faltarem 7 dias."));
}
// --- TRAKT E SIMKL -----------------------------------------------------------------------
static void psVincFoco(int i, int b) { (void)b; pgVincFoco = i; }
static void psVinculado(TfCena *c) {
  static const char *const IC[4] = { "aj_refresh-cw", "aj_bookmark", "aj_users", "aj_log-out" };
  static const char *const SAI[] = { "O que você assistiu e onde parou", "As notas que você dá aos títulos", "O que você põe na lista" };
  static const char *const VEM[] = { "Sua lista e o que ficou pela metade", "O que os seus amigos assistem" };
  int t = pgVinc == AJ_TRAKT, m = t ? AC_TRAKT : AC_SIMKL, i;
  const char *nome = t ? "Trakt" : "Simkl", *rot[4] = { desc_montando() ? "Sincronizando…" : "Sincronizar agora", "Fonte da biblioteca", "Trocar de conta", "Desconectar" };
  float y = AC_Y, wl = 560.0f * (c->w - 80) / 1236.0f, x2 = AC_PAD + wl + 28, w2 = c->w - AC_PAD - x2, h = c->h - AC_Y - AC_PAD;
  char d[4][200], s[120] = "";
  if (desc_ultimo_ok()) { char hq[64]; pgHora(desc_ultimo_ok(), hq, sizeof hq); snprintf(s, sizeof s, "%s", hq); }
  if (s[0]) snprintf(d[0], sizeof d[0], i18n("Última vez: %s"), s); else snprintf(d[0], sizeof d[0], "%s", i18n("Busca o que mudou no serviço"));
  snprintf(d[1], sizeof d[1], i18n("Agora: %s"), i18n(textoValor(AJ_SALVOS_DEST)));
  snprintf(d[2], sizeof d[2], "%s", i18n("Mostra um código novo para o celular"));
  snprintf(d[3], sizeof d[3], i18n("O histórico continua guardado no %s"), nome);
  acCabeca(c, m, nome, i18n("Conectado neste perfil."));
  acCartao(c, (GfxRect){ x2, AC_Y, w2, h }, m, 0);
  acFimFundo(c);
  for (i = 0; i < 4; i++, y += AC_LP) acLinha(c, (GfxRect){ AC_PAD, y, wl, AC_LN }, IC[i], i18n(rot[i]), d[i], pgVincFoco == i, psVincFoco, NULL, i);
  y = AC_Y + 46;
  tfTexto(c, TXT_G23B, i18n("Sai desta TV"), x2 + 30, y, w2 - 60, AC_FG, TF_ESQ);
  for (i = 0, y += 34; i < 3; i++) y = acDica(c, x2 + 30, y, w2 - 60, "aj_check", NV_C_PRESSURE_OK, i18n(SAI[i]));
  snprintf(s, sizeof s, i18n("Chega do %s"), nome);
  tfTexto(c, TXT_G23B, s, x2 + 30, y + 22, w2 - 60, AC_FG, TF_ESQ);
  for (i = 0, y += 56; i < 1 + t; i++) y = acDica(c, x2 + 30, y, w2 - 60, "aj_arrow-down-to-line", NV_C_AJ_PECA_8FB8FF, i18n(VEM[i]));
  snprintf(d[0], sizeof d[0], i18n("A sua senha do %s não passa pela TV."), nome);
  acNota(c, x2 + 30, AC_Y + h - 30, w2 - 60, "aj_shield-check", d[0]);
}
// --- O CODIGO (svODf, mLc13) -------------------------------------------------------------
static void psCodFoco(int i, int b) { (void)b; afVFoco = i; }
static void psCodigo(TfCena *c) {
  int erro = afV.falha[0] != 0, rest = -1, cheio = 0, m = psMarcaServ(afV.serv), venc = erro && afV.cod[0] && !strcmp(afV.falha, "O código expirou.");
  float cw = (c->w - 108) * 0.5f, x2 = AC_PAD + cw + 28, h = 460, y = AC_Y + h - 86, x = 70;
  const char *p = strstr(afV.url, "://");
  char s[300], e[200];
  snprintf(e, sizeof e, "%s", p ? p + 3 : afV.url);
  e[strcspn(e, "?")] = 0;
  if (m == AC_TRAKT) rest = traktauth_restante_s(&cheio); else if (m == AC_SIMKL) rest = simklauth_restante_s();
  acCabeca(c, m, i18n(venc ? "Este código venceu" : erro ? "Não deu para conectar" : "Confirme no celular"),
           i18n(venc ? "Acontece quando a confirmação demora. Peça outro e continue de onde estava." : erro ? afV.falha : "Leva menos de um minuto. A TV percebe sozinha quando você confirmar."));
  acCartao(c, (GfxRect){ AC_PAD, AC_Y, cw, h }, m, 1);
  acCartao(c, (GfxRect){ x2, AC_Y, cw, h }, AC_NEUTRO, 0);
  acFimFundo(c);
  if (erro && !afV.cod[0]) snprintf(s, sizeof s, "%s", i18n("O código não chegou"));
  else if (venc) snprintf(s, sizeof s, "%s", i18n("O código que venceu")); else snprintf(s, sizeof s, i18n("Digite este código em %s"), e);
  tfTexto(c, TXT_G26B, s, 70, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
  if (erro && !afV.cod[0]) { tfLivre(c, acCaixaDes, (GfxRect){ 70, AC_Y + 86, cw - 60, 148 }, m); tfIcone(c, "aj_wifi-off", 40 + cw * 0.5f, AC_Y + 160, 56, AC_66); }
  else acCodigo(c, 70, AC_Y + 86, cw - 60, afV.cod, 8, m, erro);
  if (venc) snprintf(s, sizeof s, "%s", i18n("Vencido. Não use mais este código."));
  else if (erro) snprintf(s, sizeof s, "%s", i18n("Sem resposta do serviço."));
  else if (!afV.cod[0]) snprintf(s, sizeof s, "%s", i18n("Preparando o código…"));
  else if (rest >= 0) snprintf(s, sizeof s, i18n("Esperando você confirmar · expira em %02d:%02d"), rest / 60, rest % 60);
  else snprintf(s, sizeof s, "%s", i18n("Esperando você confirmar"));
  acEstado(c, 70, AC_Y + 268, erro ? NV_C_PRESSURE_CRIT : afV.cod[0] ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN, s, cw - 60);
  if (erro) x += acBotao(c, x, y, 0, "aj_refresh-cw", i18n("Pedir outro código"), afVFoco == 0, 1, psCodFoco, NULL, 0) + 12;
  acBotao(c, x, y, 0, NULL, i18n("Cancelar"), !erro || afVFoco == 1, 1, psCodFoco, NULL, 1);
  tfTexto(c, TXT_G26B, i18n(venc ? "A câmera também espera" : "Ou aponte a câmera"), x2 + 30, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
  if (afV.url[0]) tfQr(c, afV.url, x2 + 30, AC_Y + 86, 216, erro ? 0.25f : 1);
  else { tfLivre(c, acFundoDes, (GfxRect){ x2 + 30, AC_Y + 86, 216, 216 }, 80); tfIcone(c, "aj_qr-code", x2 + 138, AC_Y + 194, 72, AC_38); }
  snprintf(s, sizeof s, i18n(venc || (erro && !afV.url[0]) ? "O QR também muda quando você pede outro código." : "A página do %s abre no celular. Entre na sua conta e confirme o código da TV."), afV.serv);
  tfBloco(c, TXT_AJ_SUB, s, x2 + 272, AC_Y + 100, cw - 302, 28, AC_88, 6);
  acNota(c, x2 + 30, AC_Y + h - 30, cw - 60, "aj_shield-check", i18n("Não mostre este código a ninguém. A sua senha não passa pela TV."));
}
// --- A CONTA NOVA DE TV AO VIVO ------------------------------------------------------------
static void psConta(TfCena *c, GfxRect pag) {   // a cena de afMontarContas a esquerda; a ajuda a direita
  static const char *const PECA[4] = { "xtream", "m3u", "stalker", "contatv" };
  float cw = (pag.w - 108) * 0.5f, x2 = AC_PAD + cw + 28, y = AC_Y, h = pag.h - AC_Y - AC_PAD;
  int tipo = afCt.passo == CT_TIPO, q = tipo ? 3 : iptvForm.tipo == IPTV_XTREAM ? 0 : iptvForm.tipo == IPTV_M3U ? 1 : 2, k, i, ex = 0;
  int m = tipo ? AC_NEUTRO : q == 0 ? AC_XTREAM : q == 1 ? AC_M3U : AC_STALKER;
  const PsPagina *p = NULL;
  c->w = pag.w; c->h = pag.h;
  if (c->ft == TFF_CAMPO || c->ft == TFF_LINHA) c->ft = TFF_PLACA;   // na pagina nada tem contorno
  acAssentar(c, TFA_Y, tipo ? -1 : m, i18n(tipo ? "Escolha pelo que o seu provedor mandou." : afCt.passo == CT_CONEXOES ? "Dá para mudar depois, na página da conta." : "Nada é salvo antes de você confirmar."));
  tfLivre(c, acCartaoDes, (GfxRect){ x2, y, cw, h }, m);
  for (k = 0; k < (int)(sizeof PS_PAGINAS / sizeof *PS_PAGINAS); k++) if (!strcmp(PS_PAGINAS[k].peca, PECA[q])) p = &PS_PAGINAS[k];
  tfIcone(c, "aj_life-buoy", x2 + 43, y + 47, 26, AC_FG);
  tfTexto(c, TXT_G26B, i18n(tipo ? "Qual é a sua?" : "Onde encontro isso?"), x2 + 70, y + 47, cw - 100, AC_FG, TF_ESQ);
  y += 90;
  for (i = 0; p && i < 20 && p->it[i].t; i++) {
    const PsItem *it = &p->it[i];
    if (tipo && it->t == PS_CARTAO) {
      tfIcone(c, it->ic, x2 + 43, y + 15, 26, it->cor);
      tfTexto(c, TXT_G23B, i18n(it->a), x2 + 72, y + 14, cw - 102, AC_FG, TF_ESQ);
      y += 40 + 27.0f * (float)tfBloco(c, TXT_AJ_SUB, i18n(it->b), x2 + 72, y + 46, cw - 102, 27, AC_88, 2) + 20;
    } else if (!tipo && it->t == PS_EX) { if (!ex++) { tfTexto(c, TXT_AJ_18, i18n("Mensagem do provedor"), x2 + 30, y + 12, cw - 60, AC_66, TF_ESQ); y += 34; } y = acDado(c, x2 + 30, y, cw - 60, i18n(it->a), it->b); }
  }
  if (ex) y += 18;
  for (i = 0; !tipo && p && i < 20 && p->it[i].t; i++) if (p->it[i].t == PS_DICA) y = acDica(c, x2 + 30, y, cw - 60, p->it[i].ic, AC_66, i18n(p->it[i].a));
}
// As listas de ordem e de permitidos: a cena da folha a esquerda, a explicacao a direita.
static void psLista(TfCena *c, GfxRect pag) {
  float wl = 700.0f * (pag.w - 80) / 1236.0f, x2 = AC_PAD + wl + 28, w2 = pag.w - AC_PAD - x2, h = pag.h - AC_Y - AC_PAD, y;
  int ordem = frAberta > 2 && !capFolha;
  c->w = pag.w; c->h = pag.h;
  acAssentar(c, TF_CORPO, -1, i18n(ordem ? "O de cima vem primeiro. Vale na hora." : "OK marca ou desmarca. Vale na hora."));
  tfLivre(c, acCartaoDes, (GfxRect){ x2, AC_Y, w2, h }, AC_NEUTRO);
  tfLivre(c, psEmbDes, (GfxRect){ x2 + 30, AC_Y + 30, 112, 70 }, 0);
  tfTexto(c, TXT_G26B, i18n("Como funciona"), x2 + 30, AC_Y + 136, w2 - 60, AC_FG, TF_ESQ);
  y = AC_Y + 178;
  if (afDito[0]) y += 29.0f * (float)tfBloco(c, TXT_AJ_SUB, afDito, x2 + 30, y, w2 - 60, 29, AC_88, 8) + 14;
  if (ordem) { y = acDica(c, x2 + 30, y, w2 - 60, "aj_arrow-up", AC_66, i18n("Direita e esquerda escolhem a seta.")); acDica(c, x2 + 30, y, w2 - 60, "aj_check", AC_66, i18n("OK move o item uma posição.")); }
}
static void psEtapasConta(TfCena *c) {
  static const char *const N[] = { "Escolher o tipo", "Dados da conta", "Conexões", "Pronto" };
  const char *p[4];
  int xt = afCt.passo == CT_TIPO || iptvForm.tipo == IPTV_XTREAM, i, n = 0;
  for (i = 0; i < 4; i++) if (i != 2 || xt) p[n++] = i18n(N[i]);
  acEtapas(c, i18n("Adicionar conta"), p, n, afCt.passo == CT_TIPO ? 0 : afCt.passo == CT_CONEXOES ? 2 : 1);
}
// --- O QUADRO ----------------------------------------------------------------------------
static void psCenaAtualizar(float dt, int red) {
  clPasso();
  float alvo = psCenaTipo() || srvsetup_na_pagina() ? 1.0f : 0.0f;
  int et = psCenaTipo() == PC_CTA || srvsetup_na_pagina() == 2;
  // O teclado fechou sem chave: o QR volta, exceto quando ha celular pareado.
  if (psCenaTipo() == PC_DEB && !teclado_aberto() && !stCampo && celb_disponivel() && !celb_embutido(CELB_ADDON) &&
      !(teclado_celular_conectado() && ajustes_busca_celular() != 2) &&
      debrid_origem(DEB_SERV[debIdx(debFolhaOp)]) <= 0) {
    static Uint32 tentou;
    if (SDL_GetTicks() - tentou > 1500) { tentou = SDL_GetTicks(); celb_abrir_embutido(CELB_ADDON, debQrTitulo(debFolhaOp)); }
  }
  psHosp = red ? alvo : r2Mola(&psHospV, psHosp, alvo, dt, NV_MOTION_AJ_POPUP_W);
  psEtA = red ? (float)et : r2Mola(&psEtV, psEtA, et ? 1.0f : 0.0f, dt, NV_MOTION_AJ_POPUP_W);
  if (psHosp <= 0) { psF.aberta = psF.montou = psEt.aberta = psEt.montou = 0; }
  tfPainelAtualizar(&psF, dt);
  tfPainelAtualizar(&psEt, dt);
}
static void psCenaDesenhar(void) {
  int t = psCenaTipo(), vivo = t && !teclado_aberto() && psHosp > 0.5f;
  GfxRect pag, col[4];
  unsigned r;
  TfCena *c;
  float a = psCenaA();
  if (psHosp <= 0 && !t) return;
  if (srvsetup_na_pagina()) { psF.aberta = psF.montou = 0; return; }
  pag = psPagR(); r2Colunas(1, col);
  r = (unsigned)(CL.foco * 1201 + CL.casa * 1301 + CL.armado * 1303 + (int)CL.par.estado * 1409 + t * 7919 + debFolhaFoco * 131 + debFolhaOp * 17 + debRemoverArmado * 5 + pgVincFoco * 53 + afVFoco * 97 + afCt.passo * 1009 + afCt.foco * 61 + (int)pag.w + ffFoco * 211 + ffValorFoco * 307 + fiDir * 401 + frFoco * 503 + frCol * 601 + faFoco * 701 + faCol * 809 + capFolhaFoco * 907 + frAberta * 1201);
  if (t && (r != psResumo || afSujo || !psF.montou || ++psQuadro % 10 == 0)) {
    int etapa = t == PC_DEB ? debFolhaOp * 4 + (celb_embutido(CELB_ADDON) || !debrid_origem(DEB_SERV[debIdx(debFolhaOp)])) : t == PC_CTA ? afCt.passo : t == PC_FIL ? ffFoco : t == PC_CEL ? CL.cena * 2 + CL.pendente : 0;
    psResumo = r; afSujo = 0;
    if (t == PC_LISTA) {
      afOnde = &psF; psF.desliza = 1; afLarg = 700.0f * (pag.w - 80) / 1236.0f + 64; afDito[0] = 0;
      if (frAberta > 2 && !capFolha) afMontarOrdem(); else afMontarPermitidos();
      afOnde = &ajFolha; afLarg = 0;
      if (psCenaTipo() == PC_LISTA) psLista(tfCena(&psF), pag);
    } else if (t == PC_CTA) {
      afOnde = &psF; psF.desliza = 1; afLarg = (pag.w - 108) * 0.5f + 64;
      afMontarContas();
      afOnde = &ajFolha; afLarg = 0;
      psConta(tfCena(&psF), pag);
      c = tfMontar(&psEt, 1, afCt.passo, col[1].w, "", 0); psEtapasConta(c); tfPainelPronto(&psEt, col[1].h);
    } else {
      c = acMontar(&psF, 100 + t, etapa, pag);
      c->h = pag.h;
      if (t == PC_FIL) fiMontar(c);
      else if (t == PC_CEL) { if (CL.cena == CL_GERIR) clCenaGerir(c); else clCenaConectar(c); }
      else if (t == PC_VINC) psVinculado(c);
      else if (t == PC_COD) psCodigo(c);
      else if (etapa & 1) psDebConectar(c, psMarcaDeb(debFolhaOp), debOpNome(debFolhaOp));
      else psDebGerir(c, psMarcaDeb(debFolhaOp), debOpNome(debFolhaOp));
    }
    tfPainelPronto(&psF, pag.h);
  }
  if (vivo) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, NULL, 0, 0); }
  tfPainelDesenhar(&psF, pag, a, vivo);
  if (psEt.montou && psEtA > 0) tfPainelDesenhar(&psEt, col[1], triClamp((psEtA - 0.35f) / 0.65f, 0, 1), 0);
}
