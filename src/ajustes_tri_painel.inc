// AS ACOES NO INSPETOR (pranchas I-18 a I-25, S-02 a S-05 e Trakt e Simkl).
// O OK numa linha com servico por tras (Debrid, servidores, Trakt, chave do
// Sense) troca o inspetor: titulo, explicacao, o QR quando ha, os botoes e os
// fatos. Nada abre por cima da tela. O estado continua em quem ja o tinha
// (debFolha*, byokEditor*, triSheet*); aqui so a vista, montada por mudanca.
enum { PC_NADA = 0, PC_DEB, PC_VINC, PC_COD, PC_CTA, PC_FIL, PC_LISTA, PC_CEL };   // as cenas da pagina de servico
enum { PN_NADA = 0, PN_DEB, PN_BYOK, PN_SRV, PN_VINC, PN_HIST };
typedef struct {
  int tipo, op, nDesc, pilha, nb, foco, nf, qr, cena, sense;
  float H;                       // altura da previa (0 = sem ela)
  char tit[160], desc[4][300], campo[80], rotulo[80], aviso[200];
  char q1[120], q2[120], q3[120];
  const char *ic[5], *rot[5];
  unsigned char off[5];
  char f1[4][48], f2[4][160];
} PgPainel;
static PgPainel pgPn;            // o que esta na tela (fica ate a saida acabar)
static int pgPnOn;               // aberto agora
static int pgVinc = -1, pgVincFoco;   // Trakt/Simkl conectado, com as acoes abertas

static int psCenaTipo(void);   // ajustes_r2_conta.inc
static void byokPontBotao(int btn, int b);
static void byokPontAtivar(int btn, int b);
static void pgHistPainel(PgPainel *q);
static void pgSenseIc(float cx, float cy, float lado, float a);
static int pgVincConectado(int op) {
  if (op == AJ_TRAKT) return traktauth_estado() == TRA_LIGADO || (traktauth_estado() == TRA_PARADO && trakt_ativo());
  return op == AJ_SIMKL && simklauth_token()[0];
}
static int pgPnTipo(void) {
  if (!triBladeLayout()) return PN_NADA;
  if (debFolhaOp) return PN_DEB;
  if (byokEditorAberto) return PN_BYOK;
  if ((triSheetModo == 1 || triSheetModo == 2) && triSheetOp >= 0) return PN_SRV;
  if (pgVinc >= 0) return PN_VINC;
  if (triUtil == TRI_U_DIAG && (triLinha == 0 || triLinha >= 3)) return PN_HIST;   // Objetivo e o historico
  return PN_NADA;
}
static int pgPnTipoNada(void) { return pgPnTipo() == PN_NADA; }
// A linha da lista fica em negrito, sem placa, quando o foco esta nas acoes.
static int pgPnFocado(void) { int t = pgPnTipo(); return t && (t != PN_HIST || pgHistFoco >= 0); }
// uxEvento troca ← e → no arabe, mas os botoes do painel nao mudam de lado: aqui a
// seta volta a valer como esta na tela (as acoes de Debrid e servidores ja vem assim).
static SDL_Keycode pgPnSeta(SDL_Keycode k) {
  if (!triRTL()) return k;
  return k == SDLK_LEFT ? SDLK_RIGHT : k == SDLK_RIGHT ? SDLK_LEFT : k;
}
static int pgAcoesNoInsp(void) { int t = pgPnTipo(); return (t == PN_DEB || t == PN_BYOK || t == PN_SRV) && !teclado_aberto() && !ajVinculoAtivo(); }
static void pgHora(unsigned tick, char *b, size_t n) {   // "Hoje, 19:52" a partir do relogio do SDL
  time_t q = time(NULL) - (time_t)((SDL_GetTicks() - tick) / 1000);
  struct tm t;
  char h[16] = "";
  if (localtime_r(&q, &t)) strftime(h, sizeof h, "%H:%M", &t);
  snprintf(b, n, "%s, %s", i18n("Hoje"), h);
}
static void pgPnBotao(PgPainel *q, const char *ic, const char *rot, int off) {
  if (q->nb >= 5) return;
  q->ic[q->nb] = ic; q->rot[q->nb] = rot; q->off[q->nb++] = (unsigned char)off;
}
static void pgPnFato(PgPainel *q, const char *r, const char *v) {
  if (q->nf >= 4 || !v || !v[0]) return;
  snprintf(q->f1[q->nf], sizeof q->f1[0], "%s", r);
  snprintf(q->f2[q->nf++], sizeof q->f2[0], "%s", v);
}
// Os botoes do Debrid: com chave local, a pilha da prancha I-20; sem ela, a
// linha da I-18. `dbAcao` traduz a posicao na tela para a acao de debFolhaExecutar.
static int pgDebAcoes(int *ac) {
  int n = 0, qr = celb_embutido(CELB_ADDON);
  if (psCenaTipo()) {   // na pagina: testar, trocar a chave, remover; ou digitar e cancelar
    if (qr || debrid_origem(DEB_SERV[debIdx(debFolhaOp)]) <= 0) { ac[n++] = 1; if (qr || celb_disponivel()) ac[n++] = 9; return n; }
    ac[n++] = 2; ac[n++] = celb_disponivel() ? 0 : 1; if (debTemLocal(debFolhaOp)) ac[n++] = 3;
    return n;
  }
  ac[n++] = 1;
  if (!qr && debrid_origem(DEB_SERV[debIdx(debFolhaOp)]) > 0) { ac[n++] = 2; if (debTemLocal(debFolhaOp)) ac[n++] = 3; }
  ac[n++] = qr ? 9 : 0;   // 9 = Cancelar o QR
  return n;
}
static void pgPnDebrid(PgPainel *q) {
  int ac[5], n = pgDebAcoes(ac), i, s = debServicoDeOp(debFolhaOp), e = 0;
  const char *nome = debOpNome(debFolhaOp), *kv, *tv, *d;
  char b[512], f[300];
  q->qr = celb_embutido(CELB_ADDON);
  if (s >= 0) e = atomic_load_explicit(&debTesteSlot[s].est, memory_order_acquire);
  snprintf(q->tit, sizeof q->tit, "%s", nome);
  d = q->qr || !debrid_origem(DEB_SERV[debIdx(debFolhaOp)])
    ? pgTexto("A chave fica só nesta TV. Quando o celular enviar, as fontes com %s entram na busca.", NULL)
    : debRemoverArmado == debFolhaOp ? pgTexto("Remover apaga a chave só desta TV. As fontes com %s saem da busca até uma chave nova.", NULL)
    : pgTexto("Chave salva só nesta TV. As fontes com %s entram na busca; o teste confere a conta sem gravar a chave de novo.", NULL);
  if (pgPt()) { snprintf(b, sizeof b, d, nome); d = b; } else d = i18n(uxResumo(debFolhaOp));
  q->nDesc = pgQuebrar(TXT_VOD_21R, d, 780.0f, q->desc, 3);
  q->pilha = !q->qr && n > 2;
  for (i = 0; i < n; i++) {
    if (ac[i] == debFolhaFoco) q->foco = q->nb;
    switch (ac[i]) {
      case 1: pgPnBotao(q, "aj_keyboard", "Digitar na TV", 0); break;
      case 2: pgPnBotao(q, e == 1 || e == 3 ? "aj_refresh-cw" : "aj_zap", e == 1 || e == 3 ? "Testando…" : "Testar agora", e == 1 || e == 3); break;
      case 3: pgPnBotao(q, "aj_x", debRemoverArmado == debFolhaOp ? "Remover?" : "Remover chave local", 0); break;
      case 0: pgPnBotao(q, "aj_qr-code", "Usar QR", 0); break;
      default: pgPnBotao(q, NULL, "Cancelar", 0);
    }
  }
  kv = debValor(debFolhaOp);
  if (q->qr) {
    snprintf(q->q1, sizeof q->q1, "%s", pgTexto("Página do Nuvio no celular", "Digitar pelo celular"));
    snprintf(q->q2, sizeof q->q2, "%s", i18n(debQrTitulo(debFolhaOp)));
    snprintf(q->q3, sizeof q->q3, "%s", celb_aviso_curto(CELB_ADDON) ? i18n(celb_aviso_curto(CELB_ADDON)) : pgTexto("Aguardando a chave do celular", "Aguardando o celular"));
    pgPnFato(q, i18n("Agora"), i18n("Aguardando o celular"));
  } else if (debrid_origem(DEB_SERV[debIdx(debFolhaOp)]) > 0) {
    tv = e ? adTesteTexto(s) : kv;
    snprintf(f, sizeof f, "%s%s%s", i18n("Configurada"), tv && tv[0] ? " · " : "", tv ? tv : "");
    pgPnFato(q, i18n("Agora"), f);
  } else pgPnFato(q, i18n("Agora"), i18n("Não configurado"));
  pgPnFato(q, i18n("Padrão"), i18n("Não configurado"));
  pgPnFato(q, i18n("Vale para"), pgEscopo("Todos os perfis desta TV"));
}
static void pgPnServico(PgPainel *q) {
  int op = triSheetOp;
  snprintf(q->tit, sizeof q->tit, "%s", i18n(rotuloOpcao(op)));
  q->nDesc = pgQuebrar(TXT_VOD_21R, i18n(uxResumo(op)), 780.0f, q->desc, 3);
  q->pilha = 1; q->foco = triSheetFoco;
  if (triSheetModo == 1) {
    pgPnBotao(q, "aj_keyboard", "Editar chave", 0); pgPnBotao(q, "aj_zap", "Testar chave", 0);
    if (debTemLocal(op)) pgPnBotao(q, "aj_x", debRemoverArmado == op ? "Remover?" : "Remover chave local", 0);
  } else { pgPnBotao(q, "aj_server", "Gerenciar", 0); pgPnBotao(q, "aj_zap", "Testar conexão", 0); pgPnBotao(q, "aj_log-out", "Desconectar", 0); }
  pgPnFato(q, i18n("Agora"), textoLeitura(op));
  pgPnFato(q, i18n("Vale para"), pgEscopo(uxEscopo(op)));
}
static void pgPnByok(PgPainel *q) {
  int qrOk = celular_segredo_disponivel && celular_segredo_disponivel(), tem = sensebyok_tem_chave && sensebyok_tem_chave(byokEditorProv);
  char f[160];
  q->H = 300.0f; q->cena = PV_A_SENSE;
  snprintf(q->tit, sizeof q->tit, "%s", i18n(FT_SENSE_BYOK_CHAVE));
  q->nDesc = pgQuebrar(TXT_VOD_21R, pgPt() ? qrOk ? i18n("Fica só nesta TV. Nunca sobe para a conta. A chave aparece sempre mascarada; substituir abre o teclado ou o QR.")
                                                  : i18n("Fica só nesta TV. Nunca sobe para a conta. A chave aparece sempre mascarada; substituir abre o teclado.")
                                        : i18n(FT_SENSE_BYOK_SO_NESTA_TV), 780.0f, q->desc, 2);
  snprintf(q->campo, sizeof q->campo, "%s", tem && sensebyok_mascara ? sensebyok_mascara(byokEditorProv) : i18n("Não configurado"));
  if (tem) snprintf(q->rotulo, sizeof q->rotulo, "%s", i18n(FT_SENSE_BYOK_SUBSTITUIR));
  q->foco = byokEditorFoco;
  q->qr = byokEditorQrAtivo && celular_url && celular_url()[0];
  if (q->qr) {
    snprintf(q->q1, sizeof q->q1, "%s", pgTexto("Página do Nuvio no celular", "Digitar pelo celular"));
    snprintf(q->q2, sizeof q->q2, "%s", pgTexto("Aguardando a chave do celular", "Aguardando o celular"));
  } else if (byokEditorMsg[0]) snprintf(q->aviso, sizeof q->aviso, "%s", byokEditorMsg);
  pgPnBotao(q, "aj_keyboard", "Digitar na TV", 0);
  pgPnBotao(q, "aj_smartphone", "Digitar pelo celular", !qrOk);
  pgPnBotao(q, "aj_key-round", "Obter uma chave", 0);
  snprintf(f, sizeof f, "%s · %s", i18n(tem ? FT_SENSE_BYOK_CONFIGURADA : "Não configurado"), byokProvNome(byokEditorProv));
  pgPnFato(q, i18n("Agora"), f);
  snprintf(f, sizeof f, "%s · %s", pgTexto("Sem chave", "Não configurado"), i18n(FT_SENSE_BYOK_SERVIDOR));
  pgPnFato(q, i18n("Padrão"), f);
  pgPnFato(q, i18n("Vale para"), pgEscopo("Todos os perfis desta TV"));
}
static void pgPnVinculo(PgPainel *q) {
  int t = pgVinc == AJ_TRAKT;
  char h[64];
  q->H = PV_HN1; q->cena = 0;
  snprintf(q->tit, sizeof q->tit, "%s", t ? "Trakt" : "Simkl");
  q->nDesc = pgQuebrar(TXT_VOD_21R, pgPt() ? t ? i18n("Sincroniza assistidos, avaliações e watchlist. Sair desconecta só este perfil, nesta TV; a conta Trakt continua vinculada nos outros aparelhos.")
                                              : i18n("Sincroniza assistidos, avaliações e listas. Sair desconecta só este perfil, nesta TV; a conta Simkl continua vinculada nos outros aparelhos.")
                                        : i18n(uxResumo(pgVinc)), 780.0f, q->desc, 2);
  q->foco = pgVincFoco;
  pgPnBotao(q, "aj_refresh-cw", desc_montando() ? "Sincronizando…" : "Sincronizar agora", 0);
  pgPnBotao(q, "aj_log-out", t ? pgPt() ? "Sair do Trakt" : "Sair" : pgPt() ? "Sair do Simkl" : "Sair", 0);
  pgPnFato(q, i18n("Agora"), i18n("Conectado"));
  pgPnFato(q, i18n("Padrão"), i18n("Não conectado"));
  if (desc_ultimo_ok()) { pgHora(desc_ultimo_ok(), h, sizeof h); pgPnFato(q, i18n("Sincronizado"), h); }
  pgPnFato(q, i18n("Vale para"), pgEscopo("Só este perfil, nesta TV"));
}
static void pgPnMontar(void) {
  int t = pgPnTipo();
  pgPnOn = t != PN_NADA;
  if (!t) return;
  memset(&pgPn, 0, sizeof pgPn);
  pgPn.tipo = t; pgPn.op = t == PN_DEB ? debFolhaOp : t == PN_BYOK ? AJ_SENSE_BYOK_CHAVE : t == PN_SRV ? triSheetOp : t == PN_VINC ? pgVinc : -1;
  if (t == PN_DEB) pgPnDebrid(&pgPn);
  else if (t == PN_BYOK) pgPnByok(&pgPn);
  else if (t == PN_SRV) pgPnServico(&pgPn);
  else if (t == PN_VINC) pgPnVinculo(&pgPn);
  else pgHistPainel(&pgPn);
}
// --- teclas e ponteiro ---
static void pgDebAbrir(int op) {
  debFolhaAbrir(op);
  debFolhaFoco = r2Ativo() && debrid_origem(DEB_SERV[debIdx(op)]) > 0 ? 2 : 1;
  if (!debrid_origem(DEB_SERV[debIdx(op)]) && celb_disponivel() &&
      !(teclado_celular_conectado() && ajustes_busca_celular() != 2))
    debFolhaExecutar(0);   // I-18: sem chave e sem celular pareado, o QR ja aberto
  pgSujo = 1;
}
static void pgDebEvento(SDL_Keycode k) {
  int ac[5], n, i, p = 0;
  if (!nv_perfil_sessao_atual(debFolhaSessao)) { debFolhaFechar(); return; }
  pgSujo = 1;
  n = pgDebAcoes(ac);
  for (i = 0; i < n; i++) if (ac[i] == debFolhaFoco) p = i;
  if (uxVoltar(k) || (k == SDLK_LEFT && (p == 0 || n > 2))) {
    // O QR pedido por quem ja tem chave volta para as acoes; o outro fecha.
    if (celb_embutido(CELB_ADDON) && debrid_origem(DEB_SERV[debIdx(debFolhaOp)]) > 0) { celb_fechar_dono(CELB_ADDON); debFolhaFoco = 0; return; }
    debFolhaFechar(); return;
  }
  if (k == SDLK_UP || k == SDLK_LEFT) { if (p > 0) { debRemoverArmado = 0; debFolhaFoco = ac[p - 1]; } return; }
  if (k == SDLK_DOWN || k == SDLK_RIGHT) { if (p + 1 < n) { debRemoverArmado = 0; debFolhaFoco = ac[p + 1]; } return; }
  if (!uxOk(k) && k != SDLK_SPACE) return;
  if (ac[p] == 9) { if (debrid_origem(DEB_SERV[debIdx(debFolhaOp)]) > 0) { celb_fechar_dono(CELB_ADDON); debFolhaFoco = 0; } else debFolhaFechar(); return; }
  if (ac[p] == 2) { int e = atomic_load_explicit(&debTesteSlot[debServicoDeOp(debFolhaOp)].est, memory_order_acquire); if (e == 1 || e == 3) return; }
  debFolhaExecutar(ac[p]);
  if (ac[p] == 0 || (ac[p] == 3 && debFolhaOp && !debTemLocal(debFolhaOp))) debFolhaFoco = 1;
}
static void pgPnFocar(int i, int b) {
  (void)b;
  pgSujo = 1;
  if (pgPn.tipo == PN_DEB && debFolhaOp) { int ac[5], n = pgDebAcoes(ac); if (i >= 0 && i < n) debFolhaFoco = ac[i]; }
  else if (pgPn.tipo == PN_SRV) triPontSheetRow(i, 0);
  else if (pgPn.tipo == PN_VINC && pgVinc >= 0) pgVincFoco = i;
  else if (pgPn.tipo == PN_HIST) pgHistFoco = i;
}
static int pgVincEvento(SDL_Keycode k) {
  int op = pgVinc;
  if (op < 0) return 0;
  pgSujo = 1;
  k = pgPnSeta(k);
  if (!pgVincConectado(op) || uxVoltar(k) || (k == SDLK_LEFT && !pgVincFoco)) { pgVinc = -1; return 1; }
  if (psCenaTipo() == PC_VINC) {   // a pagina: quatro linhas (y7GHP)
    if (k == SDLK_LEFT) { pgVinc = -1; return 1; }
    if (k == SDLK_UP) { if (pgVincFoco > 0) pgVincFoco--; return 1; }
    if (k == SDLK_DOWN) { if (pgVincFoco < 3) pgVincFoco++; return 1; }
    if (!uxOk(k)) return 1;
    if (pgVincFoco == 1) { pgVinc = -1; focarOpcao(AJ_SALVOS_DEST); return 1; }
    if (!pgVincFoco) { if (!desc_montando()) desc_repetir(); return 1; }
    { int troca = pgVincFoco == 2;
      pgVinc = -1;
      // Trocar nao desconecta: o vinculo atual vale ate a conta nova autorizar, e
      // cancelar o codigo volta para ele. O passo de cada um descarta a conta antiga.
      if (troca) { if (op == AJ_TRAKT) traktauth_comecar(); else simklauth_comecar(); return 1; }
      if (op == AJ_TRAKT) traktauth_desconectar(); else { simklauth_desconectar(); simkl_esquecer(); }
      desc_repetir(); }
    return 1;
  }
  if (k == SDLK_LEFT || k == SDLK_UP) pgVincFoco = 0;
  else if (k == SDLK_RIGHT || k == SDLK_DOWN) pgVincFoco = 1;
  else if (uxOk(k)) {
    if (!pgVincFoco) { if (!desc_montando()) desc_repetir(); return 1; }
    pgVinc = -1;
    if (op == AJ_TRAKT) traktauth_desconectar(); else { simklauth_desconectar(); simkl_esquecer(); }
    desc_repetir();
  }
  return 1;
}
// --- desenho ---
static float pgPnLarg(const char *ic, const char *rot) { return (ic ? 76.0f : 52.0f) + (float)txt_largura_familia(TXT_VOD_22B, i18n(rot), txt_fonte_interface()); }
static float pgPnPilula(float x, float y, const char *ic, const char *rot, int foco, int off, int i, int viva) {
  const char *s = i18n(rot);
  float tx = ic ? 55.0f : 26.0f, w = tx + (float)txt_largura_familia(TXT_VOD_22B, s, txt_fonte_interface()) + (ic ? 21.0f : 26.0f), yc = y + triU(28);
  GfxRect r = { x, y, w, triU(56) };
  if (viva && !off) {
    if (pgPn.tipo == PN_BYOK) ponteiro_alvo(r.x, r.y, r.w, r.h, byokPontBotao, byokPontAtivar, i, 0);
    else ponteiro_alvo(r.x, r.y, r.w, r.h, pgPnFocar, NULL, i, 0);
  }
  { float f = foco_vivo(pgDono + PGD_PN, pgPn.tipo * 64 + pgPn.op * 512 + i, foco && !off), tt = pgTinta(f), a = off ? 0.38f : 1.0f;
    PgCor c = pgMist(PG_COR(PG_FG), PG_COR(ajTinta(), ajTinta(), ajTinta()), tt);
    if (f > 0.004f) ajPilulaAcento(r, r.h * 0.5f, f);
    pgIcCor(ic, x + 32, yc, 24, PG_RGB(c), a);
    pgTx(f > 0.5f ? TXT_VOD_22B : TXT_VOD_22M, s, x + tx, yc, PG_RGB(c), 0, a); }
  return w;
}
static void pgPnDesenhar(GfxRect m, float g0, float a) {
  const PgPainel *q = &pgPn;
  float x = m.x + triU(36), w = m.w - triU(72), y = m.y, bx, fy;
  int i, viva = pgPnOn && a > 0.5f;
  if (a <= 0.01f || !q->tipo) return;
  gfx_opacidade_grupo = g0 * a;
  // No Diagnostico o painel segue a linha em foco: a lista ao lado continua clicavel.
  if (viva && q->tipo != PN_HIST) pgCamada();
  if (q->H > 0) y = m.y + triU(q->H * pgPvEsc() + 23.0f);   // o quadro da previa e de pgPreviaDes
  if (q->sense) pgSenseIc(x + 15, y + triU(44), 30, 1);
  pgTx(TXT_VOD_28B, q->tit, x + (q->sense ? 41 : 0), y + triU(45), PG_FG, w, 1);
  for (i = 0; i < q->nDesc; i++) pgTx(TXT_VOD_21R, q->desc[i], x, y + triU((q->sense ? 100 : 87) + 29.4f * i), PG_FG, 0, 0.88f);
  if (q->H > 0) y += triU(87 + 29.4f * (q->nDesc > 1 ? 1 : 0) + 37);
  else y += triU(q->sense ? 167 : 150);
  if (q->campo[0]) {
    GfxRect c = { x, y, w, triU(56) };
    ajNeutro(c, triU(16), 0.08f, AJ_CHIP_SOL, 1);
    pgIcCor("aj_lock", x + 32, y + c.h * 0.5f, 22, PG_MUDO, 1);
    pgTx(TXT_VOD_22M, q->campo, x + 54, y + c.h * 0.5f, PG_FG, w - 80, 1);
    y += triU(80);
  }
  bx = x;
  if (q->qr) {
    const char *u = celular_url ? celular_url() : "";
    if (q->campo[0]) {   // S-05: o QR de 136 a esquerda
      celb_qr_desenhar_placa(u, x, y, 136, 14, a);
      pgTx(TXT_VOD_16M, q->q1, x + 158, y + 12, PG_FG, w - 158, 0.66f);
      gfx_cor((GfxRect){ x + 158, y + 34, 10, 10 }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), 1);
      pgTx(TXT_VOD_22M, q->q2, x + 176, y + 39, PG_FG, w - 176, 1);
      bx = x + 158; y += 88;
    } else {             // I-18: o de 200 a direita
      GfxRect p = { x + w - 200, y, 200, 200 };
      if (!celb_aviso_curto(CELB_ADDON)) celb_qr_desenhar_placa(u, p.x, p.y, 200, 20, a);
      else { ajNeutro(p, 20, 0.08f, AJ_CHIP_SOL, 1); pgIcCor("aj_qr-code", p.x + 100, p.y + 100, 72, PG_FG, 0.4f); }
      pgTx(TXT_VOD_21R, q->q1, x, y + 61, PG_FG, w - 240, 0.88f);
      pgTx(TXT_VOD_28B, q->q2, x, y + 103, PG_FG, w - 240, 1);
      gfx_cor((GfxRect){ x, y + 136, 10, 10 }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), 1);
      pgTx(TXT_VOD_16M, q->q3, x + 20, y + 141, PG_FG, w - 260, 0.88f);
      y += 225;
    }
  } else if (q->aviso[0]) { pgIcCor("aj_link", x + 11, y - triU(4), 22, PG_AVISO, 1); pgTx(TXT_VOD_18M, q->aviso, x + 34, y - triU(4), PG_AVISO, w - 34, 1); y += triU(24); }
  if (q->rotulo[0] && !q->qr) bx += 24 + pgTx(TXT_VOD_22B, q->rotulo, x + 24, y + triU(28), PG_FG, w * 0.4f, 1) + 16;
  for (i = 0; i < q->nb; i++) {
    if (!q->pilha && i && bx + pgPnLarg(q->ic[i], q->rot[i]) > x + w) { bx = x; y += triU(64); }
    float l = pgPnPilula(q->pilha ? x : bx, y, q->ic[i], q->rot[i], i == q->foco, q->off[i], i, viva);
    if (q->pilha) y += triU(64); else bx += l + 16;
  }
  fy = y + (q->pilha ? triU(30) : triU(94));
  for (i = 0; i < q->nf; i++) {
    pgTx(TXT_VOD_16M, q->f1[i], x, fy, PG_FG, triU(140), 0.66f);
    pgTx(TXT_VOD_22M, q->f2[i], x + triU(148), fy, PG_FG, w - triU(148), 1);
    fy += triU(39);
  }
}

// --- DIAGNOSTICO E OTIMIZACAO COMO PAGINA (IbMHr, HIzfW, TrkDr) ------------------------------
// Objetivo, iniciar, velocidade e o que o Sense mudou nesta TV: quarentenas de
// add-on (addonstats) e o pacote "Avaliar TV" (ajSenseMarca), com Desfazer.
#if !defined(_WIN32)
extern __attribute__((weak)) int diagnostico_objetivo(void);
extern __attribute__((weak)) void diagnostico_definir_objetivo(int modo);
#ifndef farolacao_addon_desfazer   // o teste das pranchas troca por um sintetico
extern __attribute__((weak)) int farolacao_addon_desfazer(const char *chave);
#endif
#else
int diagnostico_objetivo(void);
void diagnostico_definir_objetivo(int modo);
int farolacao_addon_desfazer(const char *chave);
#endif
enum { PG_D_OBJ = 0, PG_D_INI, PG_D_VEL, PG_D_HIST, PG_HIST_MAX = 5 };
typedef struct { int tipo, resta, n; char chave[32], nome[96]; time_t quando, desfez; } PgHist;   // 1 quarentena, 2 pacote, 3 desfeita
static PgHist pgHist[PG_HIST_MAX], pgDesf[2];
static int pgNHist, pgNDesf;
static void pgHm(time_t q, char *b, size_t n) { struct tm t; b[0] = 0; if (localtime_r(&q, &t)) strftime(b, n, "%H:%M", &t); }
static void pgHistColher(void) {
  int i, n = 0, k = 0;
  time_t q = 0;
  pgNHist = 0;
  for (i = 0; i < addons_n() && n < PG_HIST_MAX - 2; i++) {
    int r = addons_isolado_s(i);
    if (r <= 0) continue;
    memset(&pgHist[n], 0, sizeof pgHist[n]);
    if (!addons_chave_estatistica(i, pgHist[n].chave)) continue;
    pgHist[n].tipo = 1; pgHist[n].resta = r;
    snprintf(pgHist[n++].nome, sizeof pgHist[0].nome, "%s", addons_nome(i));
  }
  for (i = 0; i < pgNDesf && n < PG_HIST_MAX - 1; i++) pgHist[n++] = pgDesf[i];
  for (i = 0; i < AJ_N; i++) if (ajSenseMarcaValor(i) == 1) { k++; if (ajSenseMarca[i].quando > q) q = ajSenseMarca[i].quando; }
  if (k) { memset(&pgHist[n], 0, sizeof pgHist[n]); pgHist[n].tipo = 2; pgHist[n].n = k; pgHist[n++].quando = q; }
  pgNHist = n;
}
static const PgHist *pgHistAtual(void) { int i = triLinha - PG_D_HIST; return i >= 0 && i < pgNHist ? &pgHist[i] : NULL; }
static void pgDiagMontar(PgVista *v) {
  int i;
  char h[16], h2[16];
  pgHistColher();
  snprintf(v->tit, sizeof v->tit, "%s", i18n("Diagnóstico e otimização"));
  for (i = 0; i < PG_D_HIST + pgNHist; i++) {
    PgLin *l = &v->l[v->n++];
    memset(l, 0, sizeof *l);
    l->item = -1; l->op = (short)(-60 - i); l->liga = -1; l->chev = 1;
    if (i == PG_D_OBJ) {
      l->ic = "aj_target"; snprintf(l->rot, sizeof l->rot, "%s", i18n("Objetivo"));
      snprintf(l->val, sizeof l->val, "%s", i18n(diagnostico_objetivo && diagnostico_objetivo() ? "Desempenho" : "Qualidade"));
    } else if (i == PG_D_INI) {
      l->ic = "aj_activity"; snprintf(l->rot, sizeof l->rot, "%s", i18n("Iniciar diagnóstico"));
      snprintf(l->sub, sizeof l->sub, "%s", pgTexto("5 etapas · até 8 minutos", ""));
    } else if (i == PG_D_VEL) { l->ic = "aj_gauge"; snprintf(l->rot, sizeof l->rot, "%s", i18n("Teste de velocidade")); }
    else {
      const PgHist *p = &pgHist[i - PG_D_HIST];
      l->ic = p->tipo == 3 ? "aj_undo-2" : "aj_history";
      if (i == PG_D_HIST) snprintf(l->cab, sizeof l->cab, "%s", i18n("O que o Sense mudou"));
      if (p->tipo == 1) {
        snprintf(l->rot, sizeof l->rot, pgTexto("%s em quarentena", "%s"), p->nome);
        pgHm(time(NULL) + p->resta, h, sizeof h);
        snprintf(l->sub, sizeof l->sub, pgTexto("Até %s", "%s"), h);
      } else if (p->tipo == 3) {
        snprintf(l->rot, sizeof l->rot, pgTexto("Quarentena de %s desfeita", "%s"), p->nome);
        pgHm(p->desfez, h2, sizeof h2);
        snprintf(l->sub, sizeof l->sub, pgTexto("Você desfez às %s", "%s"), h2);
      } else {
        snprintf(l->rot, sizeof l->rot, "%s", pgTexto("Pacote «Avaliar TV»", "O que o Sense mudou"));
        pgHm(p->quando, h, sizeof h);
        snprintf(l->sub, sizeof l->sub, "%s, %s · ", i18n("Hoje"), h);
        { size_t u = strlen(l->sub); snprintf(l->sub + u, sizeof l->sub - u, pgTexto(p->n == 1 ? "%d ajuste" : "%d ajustes", "%d"), p->n); }
      }
    }
  }
  if (triLinha >= v->n) triLinha = v->n - 1;
}
static void pgHistPainel(PgPainel *q) {
  const PgHist *p = pgHistAtual();
  char b[300], h[16];
  int i;
  q->foco = pgHistFoco;
  if (triLinha == PG_D_OBJ) {
    int d = diagnostico_objetivo ? diagnostico_objetivo() : 0;
    q->H = PV_HN1; q->cena = PV_A_DIAGNOSTICO;
    snprintf(q->tit, sizeof q->tit, "%s", i18n("Objetivo"));
    q->nDesc = pgQuebrar(TXT_VOD_21R, pgTexto("Qualidade mantém as artes mais nítidas que esta TV aguenta. Desempenho troca nitidez por fluidez.", ""), 780.0f, q->desc, 2);
    pgPnBotao(q, d ? NULL : "aj_check", "Qualidade", 0);
    pgPnBotao(q, d ? "aj_check" : NULL, "Desempenho", 0);
    pgPnFato(q, i18n("Agora"), i18n(d ? "Desempenho" : "Qualidade"));
    pgPnFato(q, i18n("Padrão"), i18n("Qualidade"));
    pgPnFato(q, i18n("Vale para"), pgEscopo("Todos os perfis desta TV"));
    return;
  }
  if (!p) return;
  q->sense = 1;
  snprintf(q->tit, sizeof q->tit, "%s", i18n("O que o Sense mudou"));
  if (p->tipo == 2) {
    char nomes[200] = "";
    for (i = 0; i < AJ_N; i++) if (ajSenseMarcaValor(i) == 1) pgJuntar(nomes, sizeof nomes, i18n(rotuloOpcao(i)));
    pgHm(p->quando, h, sizeof h);
    snprintf(b, sizeof b, pgTexto("Às %s o pacote «Avaliar TV» mudou: %s. Desfazer devolve os valores de antes.", "%s · %s"), h, nomes);
    q->nDesc = pgQuebrar(TXT_VOD_21R, b, 780.0f, q->desc, 3);
    pgPnBotao(q, "aj_undo-2", "Desfazer", 0);
    snprintf(b, sizeof b, "%s, %s", i18n("Hoje"), h);
    pgPnFato(q, i18n("Histórico"), b);
    pgPnFato(q, i18n("Vale para"), pgEscopo("Só este perfil, nesta TV"));
  } else {
    if (p->tipo == 1) {
      pgHm(time(NULL) + p->resta, h, sizeof h);
      snprintf(b, sizeof b, pgTexto("O Sense pôs %s em quarentena até %s. Desfazer tira a quarentena agora.", "%s · %s"), p->nome, h);
    } else { pgHm(p->desfez, h, sizeof h); snprintf(b, sizeof b, pgTexto("Você tirou %s da quarentena às %s. O add-on voltou à busca de fontes.", "%s · %s"), p->nome, h); }
    q->nDesc = pgQuebrar(TXT_VOD_21R, b, 780.0f, q->desc, 3);
    if (p->tipo == 1) pgPnBotao(q, "aj_undo-2", "Desfazer", 0);
    pgPnBotao(q, "aj_puzzle", pgPt() ? "Ver add-ons" : "Addons", 0);
    if (p->tipo == 1) { snprintf(b, sizeof b, pgTexto("%s pulado na busca de fontes", "%s"), p->nome); pgPnFato(q, pgTexto("Efeito", "Agora"), b); }
    pgPnFato(q, i18n("Vale para"), pgEscopo("Todos os perfis desta TV"));
  }
}
static int ajSenseOpParaAj(AjSenseOp op, int *maxIdxOut);
static int pgSenseDesfazer(void) {
  static const AjSenseOp OPS[2] = { AJ_SENSE_OP_FONTE_HDR, AJ_SENSE_OP_FONTE_PRIORIDADE };
  AjSensePacote p;
  int i;
  memset(&p, 0, sizeof p);
  for (i = 0; i < 2; i++) {
    int a = ajSenseOpParaAj(OPS[i], NULL);
    if (a < 0 || ajSenseMarcaValor(a) != 1) continue;
    p.itens[p.n].op = OPS[i]; p.itens[p.n].antes = ajSenseMarca[a].antes; p.itens[p.n++].depois = ajSenseMarca[a].depois;
  }
  p.geracao = ajSenseGen;
  return p.n && ajustes_sense_desfazer(&p) == 1;
}
static void pgDiagAbrir(void) { triUtil = TRI_U_DIAG; triLinha = PG_D_INI; triAcao = 0; pgHistFoco = -1; triIlha = TRI_LISTA; focoIndice = 0; pgSujo = 1; }
static void pgDiagFechar(void) { triUtil = TRI_U_NADA; triLinha = triAcao = 0; pgHistFoco = -1; triIlha = TRI_LISTA; focoIndice = 0; pgSujo = 1; focarOpcao(AJ_DIAGNOSTICO); }
static int pgDiagEvento(SDL_Keycode k) {
  const PgHist *p = pgHistAtual();
  int nb = triLinha == PG_D_OBJ || (p && p->tipo == 1) ? 2 : 1;
  pgSujo = 1;
  if (pgHistFoco >= 0) {
    k = pgPnSeta(k);
    if (uxVoltar(k) || (k == SDLK_LEFT && !pgHistFoco)) { pgHistFoco = -1; return 1; }
    if (k == SDLK_LEFT) pgHistFoco--;
    else if (k == SDLK_RIGHT) { if (pgHistFoco + 1 < nb) pgHistFoco++; }
    else if (uxOk(k)) {
      int f = pgHistFoco;
      if (triLinha == PG_D_OBJ) { if (diagnostico_definir_objetivo) diagnostico_definir_objetivo(f); pgHistFoco = -1; return 1; }
      if (!p) { pgHistFoco = -1; return 1; }
      if (p->tipo == 2) { if (pgSenseDesfazer()) uxNotificar("Desfeito."); else uxNotificar("Não foi possível salvar. O valor anterior foi mantido."); pgHistFoco = -1; return 1; }
      if (p->tipo == 1 && f == 0) {
        char b[160];
        PgHist d = *p;
        if (!farolacao_addon_desfazer || !farolacao_addon_desfazer(p->chave)) { pgHistFoco = -1; return 1; }
        d.tipo = 3; d.desfez = time(NULL);
        pgDesf[1] = pgDesf[0]; pgDesf[0] = d; if (pgNDesf < 2) pgNDesf++;
        snprintf(b, sizeof b, pgTexto("%s de volta", "%s"), d.nome);
        uxNotificar(b);
        pgHistFoco = -1; triLinha = PG_D_INI; return 1;   // TrkDr
      }
      pgHistFoco = -1; pediuAddons = 1;
    }
    return 1;
  }
  if (uxVoltar(k) || k == SDLK_LEFT) { pgDiagFechar(); return 1; }
  if (k == SDLK_UP) { if (triLinha > 0) triLinha--; return 1; }
  if (k == SDLK_DOWN) { if (triLinha + 1 < PG_D_HIST + pgNHist) triLinha++; return 1; }
  if (!uxOk(k) && k != SDLK_RIGHT) return 1;
  if (triLinha == PG_D_OBJ) pgHistFoco = diagnostico_objetivo && diagnostico_objetivo() ? 1 : 0;
  else if (triLinha == PG_D_INI) pediuDiagnostico = 1;
  else if (triLinha == PG_D_VEL) pediuVelocidade = 1;
  else if (p) pgHistFoco = 0;
  return 1;
}
