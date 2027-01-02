// AJUSTES · FORA DE CASA: o Tailscale dentro do app (src/tailnet.h). A pessoa entra na conta dela
// pelo celular; daqui para a frente so o Nuvio usa essa rede. OK conecta; conectado, dois OK saem.
static TailnetInfo TN;
static int tnHa(void) { TailnetInfo i; tnInfo(&i); return i.estado != TAILNET_FORA; }
static const char *tnResumo(void) {
  TailnetInfo i;
  if (LG.armado == LG_TN) return i18n("OK de novo desconecta. Qualquer seta cancela.");
  tnInfo(&i);
  if (i.estado == TAILNET_CONECTADO && i.conta[0]) { static char b[128]; snprintf(b, sizeof b, i18n("Conectado, %s"), i.conta); return b; }
  return i18n(i.estado == TAILNET_CONECTADO ? "Conectado" : i.estado == TAILNET_AGUARDANDO ? "Esperando você entrar" : i.estado == TAILNET_LIGANDO ? "Conectando…" : i.estado == TAILNET_ERRO ? "Não conectou" : "Desconectado");
}
static void tnOk(void) {
  tnInfo(&TN);
  if (TN.estado == TAILNET_DESLIGADO || TN.estado == TAILNET_ERRO) {
    if (perfil_infantil_ativo() || pfTravado()) uxNotificar("Indisponível em perfil infantil.");
    else if (!tnLigar()) uxNotificar("Não foi possível agora. Tente novamente.");
  } else if (TN.estado != TAILNET_CONECTADO) { tnDesistir(); LG.armado = 0; }
  else if (LG.armado != LG_TN) { LG.armado = LG_TN; if (!lgPeca(psQuer(), "tailnet")) uxNotificar("OK de novo desconecta. Qualquer seta cancela."); }
  else { LG.armado = 0; tnDeixar(); }
}
// Um aparelho da rede vira o servidor do Jellyfin: so o endereco; a porta e a de fabrica dele.
static void tnUsar(int i) {
  char u[80];
  if (i < 0 || i >= TN.nPares) return;
  if (!TN.par[i].online) { uxNotificar("Este aparelho está desligado ou fora da rede."); return; }
  snprintf(u, sizeof u, i18n("No Nuvio, use o endereço %s"), TN.par[i].ip);
  uxNotificar(u);
}
static const PsPagina *tnPagina(void) {
  static PsPagina p;
  static char d[TAILNET_PARES][140];
  int n = 0, i;
  tnInfo(&TN);
  memset(&p, 0, sizeof p);
  p.peca = "tailnet"; p.tit = "Fora de casa"; p.chave = -1;
  p.res = "O NAS e o Jellyfin da sua casa, de qualquer lugar.";
  if (TN.estado == TAILNET_CONECTADO) {
    LG_IT(PS_SUB, -1, -1, "Aparelhos da sua rede");
    if (!TN.nPares) LG_IT(PS_NOTA, -1, -1, "Instale o Tailscale no NAS ou no computador, com a mesma conta.", NULL, "aj_server");
    for (i = 0; i < TN.nPares && i < 6; i++) {
      snprintf(d[i], sizeof d[i], "%s · %s", TN.par[i].ip, i18n(!TN.par[i].online ? "Desligado" : TN.par[i].caminho == 2 ? "Ligado, por um caminho mais longo" : "Ligado"));
      LG_IT(PS_LINHA, (short)(LG_TN_PAR - i), -1, TN.par[i].nome, d[i], "aj_server");
    }
    LG_IT(PS_NOTA, -1, -1, "No servidor, use o endereço que começa com 100.", NULL, "aj_keyboard");
    LG_IT(PS_LINHA, AJ_TAILNET, -1, "Desconectar esta TV", NULL, "aj_log-out");
    LG_IT(PS_VIT, -1, -1);
    return &p;
  }
  LG_IT(PS_PASSO, -1, -1, "Tenha uma conta no Tailscale", "É de graça para uso pessoal. O Nuvio não recebe nada por isso.");
  LG_IT(PS_PASSO, -1, -1, "Instale no NAS ou computador", "Com a mesma conta. Ele precisa ficar ligado.");
  LG_IT(PS_PASSO, -1, -1, "Entre por aqui", "Aponte a câmera para o código e confirme no celular.");
  LG_IT(PS_LINHA, AJ_TAILNET, -1, TN.estado == TAILNET_LIGANDO || TN.estado == TAILNET_AGUARDANDO ? "Cancelar" : "Conectar",
        TN.estado == TAILNET_LIGANDO ? "Pedindo o código…" : TN.estado == TAILNET_AGUARDANDO ? "Esperando você entrar pelo celular" : TN.estado == TAILNET_ERRO ? "Não conectou. Confira a internet e tente de novo." : "Só o Nuvio entra na sua rede", "aj_globe");
  LG_IT(PS_VIT, -1, -1);
  return &p;
}
static void tnLegenda(GfxRect r, const char *tit, const char *txt) {   // no pe da vitrine; txt ja traduzido
  float x = r.x + 30.0f, w = r.w - 60.0f, h = txt_bloco(TXT_AJ_SUB, txt, 0, 0, 0, 0, -4000, w, 28, 0, 3);
  TxtLinha l = ajTxtC(TXT_G30B, tit, w);
  txt_desenhar_alpha(l, x, r.y + r.h - 30.0f - h - 46.0f, 1);
  psTexto(TXT_AJ_SUB, txt, x, r.y + r.h - 30.0f - h, w, 28.0f, 0.78f, 3);
}
static void tnPonte(GfxRect r, const char *ic, int ligado, const char *tit, const char *txt) {   // a TV e o outro lado, com o fio aceso quando ha caminho
  float cx = r.x + r.w * 0.5f, y = r.y + (r.h - 150.0f) * 0.5f;
  acCartaoDes(r, AC_NEUTRO, 1);
  gfx_cor((GfxRect){ cx - 60.0f, y - 2.0f, 120.0f, 4.0f }, 0.5f, 1, 1, 1, ligado ? 1.0f : 0.18f);
  gfx_cor((GfxRect){ cx - 180.0f, y - 60.0f, 120.0f, 120.0f }, 0.26f, 1, 1, 1, 0.10f);
  gfx_cor((GfxRect){ cx + 60.0f, y - 60.0f, 120.0f, 120.0f }, 0.26f, 1, 1, 1, 0.10f);
  gfx_icone((GfxRect){ cx - 144.0f, y - 24.0f, 48.0f, 48.0f }, "aj_tv", GFX_TOK_RGB(NV_C_GLASS_FG), 1);
  gfx_icone((GfxRect){ cx + 96.0f, y - 24.0f, 48.0f, 48.0f }, ic, GFX_TOK_RGB(NV_C_GLASS_FG), ligado ? 1.0f : 0.45f);
  tnLegenda(r, tit, i18n(txt));
}
static void tnVitrine(GfxRect r) {   // o codigo enquanto espera; antes e depois, o caminho entre a TV e a casa
  float lado = fminf(320.0f, r.h - 230.0f);
  int i, on = 0;
  if (TN.estado == TAILNET_AGUARDANDO) {
    acCartaoDes(r, AC_NEUTRO, 1);
    celb_qr_desenhar_placa(TN.url, r.x + (r.w - lado) * 0.5f, r.y + 60.0f, lado, 24.0f, 1);
    tnLegenda(r, "Aponte a câmera", TN.url);
    return;
  }
  for (i = 0; i < TN.nPares; i++) on += TN.par[i].online;
  if (TN.estado == TAILNET_CONECTADO && on) tnPonte(r, "aj_house", 1, "Sua casa está ao alcance", "O vídeo vai direto do seu aparelho para esta TV sempre que a rede deixa.");
  else tnPonte(r, "aj_house", 0, "Sua casa, de qualquer lugar", "Assista na casa de praia ou no hotel ao que está no seu NAS.");
}
