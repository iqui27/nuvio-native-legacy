// O ASSISTENTE DE SERVIDORES NA PAGINA DOS AJUSTES (pranchas svODf, mLc13, g1Lmjd, BEFeP e
// G6H3R): a cena ocupa a pagina de servico e as etapas ocupam a coluna dos menus. Os
// passos, os fios e as contas sao os de srvsetup.c; fora dos Ajustes segue a folha.
#define SP_CAPAS 6
typedef struct { int ok, nf, ns, n; char capa[SP_CAPAS][NV_ARTE_URL_MAX]; } SpAcervo;
static SpAcervo spAc[3];
static Folha sfE, sfK;      // as etapas; o teclado, que segue em folha

static int spMarca(void) { return provider == 1 ? AC_JELLYFIN : provider == 2 ? AC_EMBY : AC_PLEX; }
static int spComEtapas(void) { return screen != MANAGE && screen != REMOVE && screen != PLAYBACK && screen != ROWS && screen != ERROR_SCREEN; }
int srvsetup_na_pagina(void) { return !opened || !sfPag ? 0 : spComEtapas() ? 2 : 1; }
const char *srvsetup_titulo(void) {
  static char b[160];
  if (screen == CHOOSE) return i18n("Configurar um servidor");
  if (screen == MANAGE) return i18n("Seus servidores");
  if (screen == LIBRARIES) return i18n("Bibliotecas");
  if (screen == PLAYBACK) return i18n("Reprodução");
  if (screen == ROWS) return i18n("Adicionar à Home");
  snprintf(b, sizeof b, i18n(screen == REMOVE ? "Remover %s" : "Conectar o %s"), providers[provider]);
  return b;
}
// Capas e contagem do acervo ja sincronizado deste servidor. Uma leitura por visita.
static void spAcervo(int p) {
  SpAcervo *a = &spAc[p];
  CatItem *it;
  int i, n;
  if (a->ok) return;
  memset(a, 0, sizeof *a); a->ok = 1;
  if (!connected(p) || !(it = calloc(SRV_ITENS_MAX, sizeof *it))) return;
  n = servidores_catalogo_copiar(it, SRV_ITENS_MAX);
  for (i = 0; i < n; i++) {
    if (!servidores_contem_item(&it[i], p)) continue;
    if (!strcmp(it[i].tipo, "series")) a->ns++; else a->nf++;
    if (a->n < SP_CAPAS && it[i].poster[0]) snprintf(a->capa[a->n++], NV_ARTE_URL_MAX, "%s", it[i].poster);
  }
  free(it);
}
static void spCapa(GfxRect r, const char *u, float a) {
  GLuint t = u[0] ? tex_obter_larg(u, r.w) : 0;
  if (t) gfx_rect(r, t, GFX_ARTE, 0, 0, 0, 12.0f / r.h, 1, 1, 1, a); else gfx_cor(r, 12.0f / r.h, 1, 1, 1, 0.07f * a);
}
static void spCapaSrv(GfxRect r, int p, float a) { spCapa(r, spAc[p / 16].capa[p % 16], a); }
static void spCapaLib(GfxRect r, int p, float a) { spCapa(r, spLib[p / 16][p % 16], a); }
static void spRadar(GfxRect r, int p, float a) {   // procurando: ondas que saem da antena
  int i;
  (void)p;
  for (i = 0; i < 3; i++) {
    float t = ajustes_animacoes_reduzidas() ? 0.3f + 0.3f * (float)i : fmodf((float)SDL_GetTicks() / 2400.0f + (float)i / 3.0f, 1.0f), d = r.w * (0.25f + 0.75f * t);
    gfx_anel((GfxRect){ r.x + (r.w - d) * 0.5f, r.y + (r.h - d) * 0.5f, d, d }, 0.5f, 2.0f, 1, 1, 1, 0.45f * (1 - t) * a);
  }
  gfx_icone((GfxRect){ r.x + r.w * 0.5f - 24, r.y + r.h * 0.5f - 24, 48, 48 }, "aj_radar", GFX_TOK_RGB(NV_C_GLASS_FG), a);
}
static float spBt(TfCena *c, float x, float y, const char *ic, const char *rot, int id) {
  return x + acBotao(c, x, y, 0, ic, i18n(rot), selected == id, 1, sfPont, sfAgir, id) + 12;
}
static void spLin(TfCena *c, GfxRect r, const char *ic, const char *rot, const char *det, int id) { acLinha(c, r, ic, rot, det, selected == id, sfPont, sfAgir, id); }
// O cartao da direita com as tres instrucoes de cada servico.
static void spAjuda(TfCena *c, float x, float w, float h, const char *tit) {
  static const char *const P[3][3] = {
    { "Abra o Plex no computador ou NAS", "Em Configurações, veja Acesso remoto", "Digite o número e a porta 32400" },
    { "Abra o Jellyfin no navegador", "Copie o endereço que aparece em cima", "Digite aqui com a porta 8096" },
    { "Abra o Emby no navegador", "Copie o endereço que aparece em cima", "Digite aqui com a porta 8096" } };
  static const char *const D[3] = { "No mesmo aparelho que guarda os filmes.", "Ele começa com 192.168 ou 10.", "O Nuvio confere antes de salvar." };
  float y = AC_Y + 90;
  int i;
  tfTexto(c, TXT_G26B, i18n(tit), x + 30, AC_Y + 47, w - 60, AC_FG, TF_ESQ);
  for (i = 0; i < 3; i++) y = acPasso(c, x + 30, y, w - 60, i + 1, i18n(P[provider][i]), i18n(D[i]));
  acNota(c, x + 30, AC_Y + h - 30, w - 60, "aj_wifi", i18n("O servidor precisa estar ligado e na mesma rede desta TV."));
}
static float spCampo(TfCena *c, float y, float w, const char *ic, const char *rot, const char *val, const char *dica, int id) {
  GfxRect r = { AC_PAD, y, w, 84 };
  int f = selected == id, tem = val && val[0];
  if (!f) tfLivre(c, acLinhaDes, r, 0);
  if (f) tfFoco(c, TFF_PLACA, r, 20);
  tfIcone(c, ic, r.x + 38, y + 42, 28, AC_FG);
  tfTexto(c, TXT_AJ_18, i18n(rot), r.x + 72, y + 27, w - 150, AC_66, TF_ESQ);
  tfTexto(c, TXT_G23B, tem ? val : i18n(dica), r.x + 72, y + 57, w - 150, tem ? AC_FG : NV_C_GLASS_FG_55, TF_ESQ);
  tfIcone(c, f ? "aj_pencil-line" : "aj_chevron-right", r.x + w - 35, y + 42, 22, f ? AC_FG : AC_66);
  tfAlvo(c, r, sfPont, sfAgir, id, 0);
  return y + 96;
}
static void spMsg(TfCena *c, float x, float y, float w, int viva) {
  const char *m = message[0] ? message : viva ? i18n("Carregando…") : "";
  int esp = viva || sfVencido("Conferindo o servidor…") || sfVencido("Carregando…");
  if (m[0]) acEstado(c, x, y, esp ? NV_C_PRESSURE_WARN : NV_C_PRESSURE_CRIT, m, w);
}
static void spCodigo(TfCena *c, Uint32 now, float cw, float x2) {
  int con = screen == CONNECT_CODE, m = spMarca(), venc, falha, espera = !code[0] && !message[0];
  unsigned dur = !provider ? 900 : 300, foi = (now - codeSince) / 1000, resta = foi < dur ? dur - foi : 0;
  const char *onde = con ? "emby.media/pin" : provider ? "Quick Connect" : "plex.tv/link";
  float y = AC_Y + 374, x = 70, meio = (c->w - 100) * 0.5f, x3 = AC_PAD + meio + 20;
  char s[240];
  venc = !resta || sfVencido("o código expirou — OK pede outro");
  falha = !venc && message[0] && !sfVencido("Carregando…");
  if (falha && !code[0]) {   // g1Lmjd: nem chegou a ter codigo
    float h = fminf(420, c->h - AC_Y - 210), yy;
    static const char *const A[] = { "Servidores da casa, pelo endereço na rede", "Todos os ajustes desta TV", "O que já estava salvo na Biblioteca" };
    static const char *const B[] = { "Códigos e QR de conexão", "Teste de chaves e de contas", "Sincronização com a sua conta" };
    int i;
    snprintf(s, sizeof s, i18n("Não deu para falar com o %s"), con ? "Emby Connect" : providers[provider]);
    acCabeca(c, AC_ERRO, s, i18n("O código precisa da internet. O resto dos Ajustes continua aqui."));
    acCartao(c, (GfxRect){ AC_PAD, AC_Y, cw, h }, AC_NEUTRO, 0); acCartao(c, (GfxRect){ x2, AC_Y, cw, h }, AC_NEUTRO, 0);
    acFimFundo(c);
    tfTexto(c, TXT_G26B, i18n("Ainda funciona"), 70, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
    tfTexto(c, TXT_G26B, i18n("Espera a internet voltar"), x2 + 30, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
    for (i = 0, yy = AC_Y + 86; i < 3; i++) yy = acDica(c, 70, yy, cw - 60, "aj_check", NV_C_PRESSURE_OK, i18n(A[i]));
    for (i = 0, yy = AC_Y + 86; i < 3; i++) yy = acDica(c, x2 + 30, yy, cw - 60, "aj_hourglass", AC_66, i18n(B[i]));
    tfIcone(c, "aj_wifi", 51, AC_Y + h + 42, 22, AC_66);
    tfTexto(c, TXT_AJ_SUB, i18n(!provider && plexRetry.espera && selected == 1 ?
            "O Nuvio tenta de novo sozinho." : "Confira o cabo ou o Wi-Fi nas configurações da TV."), 76, AC_Y + h + 42, c->w - 120, AC_88, TF_ESQ);
    y = c->h - 96; x = AC_PAD;
    sfPadrao = 1; if (selected == 0) selected = 1;
    x = spBt(c, x, y, "aj_refresh-cw", "Tentar de novo", 1);
    if (!provider || con) x = spBt(c, x, y, "aj_globe", "Digitar o endereço", SF_ENDERECO);
    if (provider) x = spBt(c, x, y, "aj_user-round", "Usar usuário e senha", 2);
    spBt(c, x, y, NULL, "Cancelar", SF_CANCELAR);
    return;
  }
  venc |= falha;
  acCabeca(c, m, i18n(venc ? "Este código venceu" : "Confirme no celular"),
           i18n(venc ? "Acontece quando a confirmação demora. Peça outro e continue de onde estava." : "Leva menos de um minuto. A TV percebe sozinha quando você confirmar."));
  acCartao(c, (GfxRect){ AC_PAD, AC_Y, cw, 460 }, m, 1);
  acCartao(c, (GfxRect){ x2, AC_Y, cw, 460 }, AC_NEUTRO, 0);
  acFimFundo(c);
  if (venc) snprintf(s, sizeof s, "%s", i18n("O código que venceu")); else snprintf(s, sizeof s, i18n("Digite este código em %s"), onde);
  tfTexto(c, TXT_G26B, s, 70, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
  acCodigo(c, 70, AC_Y + 86, cw - 60, code, provider ? 6 : 4, m, venc);
  if (venc) snprintf(s, sizeof s, "%s", i18n("Vencido. Não use mais este código."));
  else if (message[0]) snprintf(s, sizeof s, "%s", message);
  else if (espera) snprintf(s, sizeof s, "%s", i18n("Preparando o código…"));
  else snprintf(s, sizeof s, i18n("Esperando você confirmar · expira em %02d:%02d"), (int)(resta / 60), (int)(resta % 60));
  acEstado(c, 70, AC_Y + 268, venc ? NV_C_PRESSURE_CRIT : espera ? NV_C_PRESSURE_WARN : NV_C_PRESSURE_OK, s, cw - 60);
  sfPadrao = venc ? 1 : SF_CANCELAR;
  if (selected == 0) selected = sfPadrao;
  x = spBt(c, x, y, "aj_refresh-cw", "Pedir outro código", 1);
  spBt(c, x, y, NULL, "Cancelar", SF_CANCELAR);
  tfTexto(c, TXT_G26B, i18n(venc ? "A câmera também espera" : "Ou aponte a câmera"), x2 + 30, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
  if (qrUrl[0]) tfQr(c, qrUrl, x2 + 30, AC_Y + 86, 216, venc ? 0.25f : 1);
  else { tfLivre(c, acFundoDes, (GfxRect){ x2 + 30, AC_Y + 86, 216, 216 }, 80); tfIcone(c, "aj_qr-code", x2 + 138, AC_Y + 194, 72, AC_38); }
  if (venc) snprintf(s, sizeof s, "%s", i18n("O QR também muda quando você pede outro código."));
  else snprintf(s, sizeof s, i18n("A página do %s abre no celular. Entre na sua conta e digite o código da TV."), con ? "Emby Connect" : providers[provider]);
  tfBloco(c, TXT_AJ_SUB, s, x2 + 272, AC_Y + 100, cw - 302, 28, AC_88, 6);
  acNota(c, x2 + 30, AC_Y + 430, cw - 60, "aj_shield-check", i18n("Não mostre este código a ninguém. A sua senha não passa pela TV."));
  y = AC_Y + 460 + 28;
  tfTexto(c, TXT_G23B, i18n(provider ? "Prefere outro jeito?" : "Sem celular por perto?"), AC_PAD, y + 15, c->w - 80, AC_FG, TF_ESQ);
  y += 43;
  if (provider) spLin(c, (GfxRect){ AC_PAD, y, meio, AC_LN }, "aj_user-round", i18n("Usar usuário e senha"), i18n("Digitando com o controle"), 2);
  else {
    snprintf(s, sizeof s, i18n("Mostra os servidores %s da casa"), providers[provider]);
    spLin(c, (GfxRect){ AC_PAD, y, meio, AC_LN }, "aj_radar", i18n("Procurar na rede"), s, SF_REDE);
  }
  if (!provider || con) spLin(c, (GfxRect){ x3, y, meio, AC_LN }, "aj_globe", i18n("Digitar o endereço"), i18n(provider ? "Exemplo: 192.168.0.24:8096" : "Exemplo: 192.168.0.24:32400"), SF_ENDERECO);
  else spLin(c, (GfxRect){ x3, y, meio, AC_LN }, "aj_radar", i18n("Escolher outro servidor"), i18n("Volta para a busca na rede"), SF_REDE);
}
static void spLista(TfCena *c, float cw, float x2) {   // na rede, no Plex ou no Emby Connect
  int n = listCount(screen), i, m = spMarca();
  float h = c->h - AC_Y - 124, y = AC_Y, jan, x = AC_PAD, yb = c->h - 96;
  static int buscava;
  char s[260], t[96];
  if (screen == DISCOVER) snprintf(t, sizeof t, i18n(worker.alive ? "Procurando o %s" : n ? "Qual destes é o seu?" : "Nenhum servidor %s na rede"), providers[provider]);
  else snprintf(t, sizeof t, "%s", i18n("Qual servidor você quer usar?"));
  acCabeca(c, m, t, i18n(worker.alive ? "Costuma levar alguns segundos." : n ? "Escolha um para continuar." : "Confira se ele está ligado e na mesma rede desta TV."));
  if (worker.alive) {
    acCartao(c, (GfxRect){ AC_PAD, AC_Y, c->w - 80, 460 }, m, 0);
    acFimFundo(c);
    tfLivre(c, spRadar, (GfxRect){ c->w * 0.5f - 130, AC_Y + 60, 260, 260 }, 0);
    tfTexto(c, TXT_AJ_TEXTO, i18n(screen == DISCOVER ? "Buscando na sua rede…" : "Carregando…"), c->w * 0.5f, AC_Y + 380, 0, AC_88, TF_CEN);
    sfPadrao = SF_CANCELAR; buscava = 1;
    if (screen == DISCOVER) x = spBt(c, x, yb, "aj_globe", "Digitar o endereço", 1);
    spBt(c, x, yb, NULL, "Cancelar", SF_CANCELAR);
    return;
  }
  if (buscava) { buscava = 0; if (selected >= SF_CANCELAR) selected = 0; }   // chegou: o primeiro servidor, ou procurar de novo
  acCartao(c, (GfxRect){ x2, AC_Y, cw, h }, AC_NEUTRO, 0);
  acFimFundo(c);
  spAjuda(c, x2, cw, h, "Não achou o seu?");
  if (n) {
    jan = fminf((float)n * 116 - 12, yb - 40 - y);
    tfRolaIni(c, y - 6, y + jan + 6);
    for (i = 0; i < n; i++, y += 116) {
      GfxRect r = { AC_PAD, y, cw, 104 };
      int f = selected == i, vivo = 1;
      const char *nome = screen == DISCOVER ? worker.servers[i].nome : screen == PLEX_SERVERS ? worker.plex[i].nome : worker.connect[i].nome;
      if (screen == PLEX_SERVERS) {
        const PxServidor *p = &worker.plex[i];
        int local = 0, j;
        for (j = 0; j < p->nCon; j++) if (p->con[j].local && !p->con[j].relay) local = 1;
        vivo = p->presente;
        if (vivo) snprintf(s, sizeof s, "%s · %s", i18n(p->dono ? "Seu servidor" : "Compartilhado"), i18n(local ? "Conexão local" : "Conexão remota"));
        else snprintf(s, sizeof s, "%s", i18n("Desligado"));
      } else if (screen == DISCOVER) snprintf(s, sizeof s, "%s", worker.servers[i].url);
      else snprintf(s, sizeof s, "%s", i18n("Compartilhado com você · Emby Connect"));
      tfLivre(c, acCartaoDes, r, m | (f ? 64 : 0));
      if (f) tfFoco(c, TFF_CARTAO, r, AC_R);
      tfLivre(c, acMarcaDes, (GfxRect){ r.x + 22, y + 26, 52, 52 }, m);
      tfTexto(c, TXT_G26B, nome, r.x + 92, y + 38, cw - 160, AC_FG, TF_ESQ);
      tfPonto(c, r.x + 97, y + 72, vivo ? NV_C_PRESSURE_OK : NV_C_GLASS_FG_32);
      tfTexto(c, TXT_AJ_18, s, r.x + 112, y + 72, cw - 180, AC_66, TF_ESQ);
      tfIcone(c, "aj_chevron-right", r.x + cw - 33, y + 52, 22, AC_66);
      tfAlvo(c, r, sfPont, sfAgir, i, 0);
    }
    tfRolaFim(c, (float)n * 116);
  } else {
    tfLivre(c, acFundoDes, (GfxRect){ AC_PAD, y, cw, 220 }, 40);
    tfIcone(c, "aj_radar", AC_PAD + cw * 0.5f, y + 82, 56, AC_38);
    tfTexto(c, TXT_AJ_TEXTO, i18n("Nada respondeu desta vez"), AC_PAD + cw * 0.5f, y + 152, cw - 60, AC_88, TF_CEN);
  }
  spMsg(c, AC_PAD, yb - 28, cw, 0);
  x = spBt(c, x, yb, screen == CONNECT_SERVERS ? "aj_user-round" : "aj_refresh-cw", screen == CONNECT_SERVERS ? "Usuário e senha" : screen == PLEX_SERVERS ? "Procurar na rede" : "Procurar de novo", n);
  if (screen != CONNECT_SERVERS) x = spBt(c, x, yb, "aj_globe", "Digitar o endereço", n + 1);
  spBt(c, x, yb, NULL, "Cancelar", SF_CANCELAR);
}
static void spFoto(GfxRect r, int i, float a) {
  GLuint t = i < SRV_SETUP_MAX && worker.users[i].imagem[0] ? tex_obter_larg(worker.users[i].imagem, r.w) : 0;
  if (t) gfx_rect(r, t, GFX_AVATAR, 0, 0, 0, .5f, 1, 1, 1, a);
  else { gfx_cor(r, 0.5f, 1, 1, 1, 0.12f * a); gfx_icone((GfxRect){ r.x + r.w * 0.28f, r.y + r.h * 0.28f, r.w * 0.44f, r.h * 0.44f }, "aj_user-round", GFX_TOK_RGB(NV_C_GLASS_FG), 0.8f * a); }
}
static void spGerir(TfCena *c) {   // G6H3R
  float wl = 460.0f * (c->w - 80) / 1236.0f, x2 = AC_PAD + wl + 28, w2 = c->w - AC_PAD - x2, h = c->h - AC_Y - 40, y = AC_Y;
  int i, p, con;
  char s[260], stamp[96];
  if (selected >= 0 && selected < 3) spSrv = selected;
  p = spSrv; con = connected(p) || serverName(p)[0];
  spAcervo(p);
  acCabeca(c, -1, i18n("Seus servidores"), i18n("Guardados só nesta TV e neste perfil."));
  acCartao(c, (GfxRect){ x2, AC_Y, w2, h }, p, 0);
  acFimFundo(c);
  for (i = 0; i < 3; i++, y += 118) {
    GfxRect r = { AC_PAD, y, wl, 104 };
    const char *nome = serverName(i)[0] ? serverName(i) : providers[i];
    int vivo = connected(i);
    tfLivre(c, acCartaoDes, r, i | (spSrv == i ? 64 : 0));
    if (selected == i) tfFoco(c, TFF_CARTAO, r, AC_R);
    tfLivre(c, acMarcaDes, (GfxRect){ r.x + 22, y + 26, 52, 52 }, i);
    tfTexto(c, TXT_G26B, nome, r.x + 92, y + 38, wl - 150, AC_FG, TF_ESQ);
    tfPonto(c, r.x + 97, y + 72, vivo ? NV_C_PRESSURE_OK : NV_C_GLASS_FG_32);
    if (vivo && libraryProviderCounts[i]) snprintf(s, sizeof s, i18n("Conectado · %d títulos"), libraryProviderCounts[i]);
    else snprintf(s, sizeof s, "%s", i18n(vivo ? "Conectado" : serverName(i)[0] ? "Sem conexão agora" : "Não conectado"));
    tfTexto(c, TXT_AJ_18, s, r.x + 112, y + 72, wl - 170, vivo ? AC_FG : AC_66, TF_ESQ);
    tfIcone(c, "aj_chevron-right", r.x + wl - 33, y + 52, 22, AC_66);
    tfAlvo(c, r, sfPont, sfAgir, i, 0);
  }
  tfLivre(c, acMarcaDes, (GfxRect){ x2 + 30, AC_Y + 35, 60, 60 }, p);
  tfTexto(c, TXT_G30B, serverName(p)[0] ? serverName(p) : providers[p], x2 + 108, AC_Y + 49, w2 - 138, AC_FG, TF_ESQ);
  if (con) { const char *u = serverUser(p); if (u[0]) { char k[200]; snprintf(k, sizeof k, i18n("acesso como %s"), u); snprintf(s, sizeof s, "%s · %s", providers[p], k); } else snprintf(s, sizeof s, "%s", providers[p]); }
  else snprintf(s, sizeof s, "%s", i18n("Ainda não conectado nesta TV"));
  tfTexto(c, TXT_AJ_SUB, s, x2 + 108, AC_Y + 86, w2 - 138, AC_88, TF_ESQ);
  y = AC_Y + 122;
  if (!con) {
    tfBloco(c, TXT_AJ_TEXTO, i18n(p ? "Entre com a conta do servidor. Os seus arquivos aparecem na Biblioteca e primeiro na lista de fontes." : "Você confirma no celular com um código. Os seus arquivos aparecem na Biblioteca e primeiro na lista de fontes."), x2 + 30, y + 30, w2 - 60, 31, AC_88, 4);
    acBotao(c, x2 + 30, AC_Y + h - 86, 0, "aj_arrow-right", i18n("Conectar"), selected == SF_ABRIR, 1, sfPont, sfAgir, SF_ABRIR);
    return;
  }
  { const SpAcervo *a = &spAc[p];
    float lw = (w2 - 60 - 60) / 6, k = lw * 1.5f;
    int maior = a->nf > a->ns ? a->nf : a->ns, q;
    for (i = 0; i < SP_CAPAS; i++) tfLivre(c, spCapaSrv, (GfxRect){ x2 + 30 + (lw + 12) * (float)i, y, lw, k }, p * 16 + i);
    y += k + 26;
    for (q = 0; q < 2 && maior; q++) {
      int v = q ? a->ns : a->nf;
      char nv[24];
      snprintf(nv, sizeof nv, "%d", v);
      tfTexto(c, TXT_AJ_SUB, i18n(q ? "Séries" : "Filmes"), x2 + 30, y + 14, 110, AC_FG, TF_ESQ);
      tfRet(c, (GfxRect){ x2 + 156, y + 10, w2 - 156 - 100, 8 }, 4, NV_C_GLASS_CHIP);
      if (v) tfRet(c, (GfxRect){ x2 + 156, y + 10, fmaxf(8, (w2 - 256) * (float)v / (float)maior), 8 }, 4, AC_MARCAS[p].cor);
      tfTexto(c, TXT_G21B, nv, x2 + w2 - 30, y + 14, 60, AC_FG, TF_DIR);
      y += 40;
    } }
  y += 10;
  syncLabel(p, stamp, sizeof stamp);
  y = acDado(c, x2 + 30, y, w2 - 60, i18n("Catálogo"), stamp);
  spMsg(c, x2 + 30, AC_Y + h - 112, w2 - 60, worker.alive && worker.kind == JOB_CATALOG);
  { float bw = (w2 - 60 - 24) / 3, x = x2 + 30;
    y = AC_Y + h - 86;
    acBotao(c, x, y, bw, "aj_refresh-cw", i18n("Sincronizar"), selected == SF_SINC, 1, sfPont, sfAgir, SF_SINC); x += bw + 12;
    acBotao(c, x, y, bw, "aj_library", i18n("Bibliotecas"), selected == SF_ABRIR, 1, sfPont, sfAgir, SF_ABRIR); x += bw + 12;
    acBotao(c, x, y, bw, "aj_trash-2", i18n("Remover"), selected == 4 + p, 1, sfPont, sfAgir, 4 + p); }
}
static void spBibliotecas(TfCena *c) {   // BEFeP
  float w = (c->w - 80 - 21) * 0.5f, y0 = AC_Y, yb = c->h - 96, jan = yb - 34 - y0;
  int i, k, q = 0, tot = 0, linhas = (nLibraries + 1) / 2, m = spMarca();
  char s[300], t[60];
  if (serverUser(provider)[0]) { snprintf(t, sizeof t, i18n("acesso como %s"), serverUser(provider)); snprintf(s, sizeof s, "%s · %s", serverName(provider)[0] ? serverName(provider) : providers[provider], t); }
  else snprintf(s, sizeof s, "%s", serverName(provider)[0] ? serverName(provider) : providers[provider]);
  acCabeca(c, m, i18n("O que aparece no Nuvio?"), s);
  for (i = 0; i < nLibraries; i++) if (checked[i]) { q++; tot += libraries[i].n; }
  if (nLibraries) {
    tfRolaIni(c, y0 - 6, y0 + fminf(jan, (float)linhas * 270 - 21) + 6);
    for (i = 0; i < nLibraries; i++) {
      GfxRect r = { AC_PAD + (w + 21) * (float)(i % 2), y0 + 270.0f * (float)(i / 2), w, 249 };
      int f = selected == i, tem = 0;
      tfLivre(c, acCartaoDes, r, AC_NEUTRO | (f ? 64 : 0));
      if (f) tfFoco(c, TFF_CARTAO, r, AC_R);
      for (k = 0; k < 5 && i < SP_LIBS; k++) if (spLib[i][k][0]) { tfLivre(c, spCapaLib, (GfxRect){ r.x + 24 + 96.0f * (float)k, r.y + 24, 84, 126 }, i * 16 + k); tem = 1; }
      if (!tem) { tfLivre(c, acFundoDes, (GfxRect){ r.x + 24, r.y + 24, w - 48, 126 }, 50); tfIcone(c, "aj_film", r.x + w * 0.5f, r.y + 87, 40, AC_66); }
      tfTexto(c, TXT_G26B, libraries[i].titulo, r.x + 24, r.y + 184, w - 130, AC_FG, TF_ESQ);
      snprintf(t, sizeof t, i18n("%d títulos"), libraries[i].n);
      tfTexto(c, TXT_AJ_18, t, r.x + 24, r.y + 216, w - 130, AC_66, TF_ESQ);
      tfLivre(c, acChaveDes, (GfxRect){ r.x + w - 88, r.y + 178, PN_CHAVE_W, PN_CHAVE_H }, checked[i]);
      tfAlvo(c, r, sfPont, sfAgir, i, 0);
    }
    tfRolaFim(c, (float)linhas * 270 - 21 + 12);
  }
  sfPadrao = nLibraries;
  if (message[0] || (worker.alive && !nLibraries)) spMsg(c, AC_PAD, yb + 28, c->w * 0.36f, worker.alive && !nLibraries);
  else { snprintf(t, sizeof t, i18n("%d títulos"), tot); snprintf(s, sizeof s, i18n(q == 1 ? "%d biblioteca, %s" : "%d bibliotecas, %s"), q, t); tfTexto(c, TXT_G21B, s, AC_PAD, yb + 28, c->w * 0.36f, AC_FG, TF_ESQ); }
  { const char *r0 = i18n(libraryRetry ? "Tentar novamente" : "Continuar"), *r1 = i18n("Voltar"), *r2 = i18n("Reprodução");
    float a = acBotaoLarg("aj_arrow-right", r0), b = acBotaoLarg(NULL, r1), d = acBotaoLarg("aj_wrench", r2), x = c->w - AC_PAD - a - b - d - 24;
    acBotao(c, x, yb, d, "aj_wrench", r2, selected == nLibraries + 2, 1, sfPont, sfAgir, nLibraries + 2);
    acBotao(c, x + d + 12, yb, b, NULL, r1, selected == nLibraries + 1, 1, sfPont, sfAgir, nLibraries + 1);
    acBotao(c, x + d + b + 24, yb, a, "aj_arrow-right", r0, selected == nLibraries, 1, sfPont, sfAgir, nLibraries); }
}
static NvMola spSelo = { 0, 0, 0, 18, .55f }, spOnda = { 0, 0, 0, 5, 1 };   // "Confirmar": um selo e uma onda, uma vez
static void spSeloDes(GfxRect r, int p, float a) {
  float d = r.w * (1 + 0.5f * spOnda.x), s = r.w * spSelo.x;
  (void)p;
  if (spOnda.x < 0.99f) gfx_anel((GfxRect){ r.x + (r.w - d) * 0.5f, r.y + (r.h - d) * 0.5f, d, d }, 0.5f, 2, GFX_TOK_RGB(NV_C_PRESSURE_OK), 0.8f * (1 - spOnda.x) * a);
  if (s < 2) return;
  gfx_cor((GfxRect){ r.x + (r.w - s) * 0.5f, r.y + (r.h - s) * 0.5f, s, s }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
  s *= 0.5f;
  gfx_icone((GfxRect){ r.x + (r.w - s) * 0.5f, r.y + (r.h - s) * 0.5f, s, s }, "aj_check", GFX_TOK_RGB(NV_C_AJ_FOCO_TINTA), a);
}
static void spMontar(Uint32 now, GfxRect pag) {
  static const char *const CH[3] = { "Você confirma no celular com um código. Não digita nada na TV.", "Entre pelo Quick Connect ou com usuário e senha.", "Entre pelo Emby Connect ou com usuário e senha." };
  int erro = sfErroServidor(), etapa = screen * 4 + provider + (erro ? 100 : 0), i, n, m = spMarca();
  TfCena *c;
  float cw = (pag.w - 108) * 0.5f, x2 = AC_PAD + cw + 28, h = pag.h - AC_Y - 40, y = AC_Y, x = AC_PAD, yb = pag.h - 96;
  char s[320];
  if (screen == PLAYBACK || screen == ROWS) {   // a mesma cena da folha, assentada na pagina
    sfMontar(now); c = tfCena(&sf); c->w = pag.w; c->h = pag.h;
    acAssentar(c, TF_CORPO, m, i18n(screen == ROWS ? "Escolha a biblioteca e como ela aparece na Home." : "Como esta TV pede os vídeos ao servidor."));
    tfPainelPronto(&sf, pag.h);
    return;
  }
  sfPadrao = 0;
  c = acMontar(&sf, 1, screen == MANAGE ? MANAGE * 4 : etapa, pag);
  c->h = pag.h;
  if (erro) {
    snprintf(s, sizeof s, i18n("%s não respondeu. O servidor pode estar desligado ou em outra rede."), sfHost()[0] ? sfHost() : providers[provider]);
    acCabeca(c, AC_ERRO, i18n("Não deu para falar com o servidor"), s);
    acCartao(c, (GfxRect){ AC_PAD, AC_Y, c->w - 80, 420 }, AC_NEUTRO, 0);
    acFimFundo(c);
    spAjuda(c, AC_PAD, c->w - 80, 420, "Confira o endereço");
    sfPadrao = SF_TENTAR;
    if (selected < SF_CANCELAR) selected = SF_TENTAR;
    x = spBt(c, x, yb, "aj_refresh-cw", "Tentar de novo", SF_TENTAR);
    x = spBt(c, x, yb, "aj_globe", "Mudar o endereço", SF_ENDERECO);
    spBt(c, x, yb, NULL, "Cancelar", SF_CANCELAR);
  } else switch (screen) {
    case CHOOSE: {
      float w = (c->w - 80 - 36) / 3;
      acCabeca(c, -1, i18n("Qual é o seu servidor?"), i18n("O mesmo que já roda no seu computador ou NAS."));
      for (i = 0; i < 3; i++) {
        GfxRect r = { AC_PAD + (w + 18) * (float)i, AC_Y, w, 340 };
        int f = selected == i;
        tfLivre(c, acCartaoDes, r, i | (f ? 64 : 0));
        if (f) tfFoco(c, TFF_CARTAO, r, AC_R);
        tfLivre(c, acMarcaDes, (GfxRect){ r.x + 26, r.y + 26, 64, 64 }, i);
        tfTexto(c, TXT_G30B, providers[i], r.x + 108, r.y + 58, w - 130, AC_FG, TF_ESQ);
        tfBloco(c, TXT_AJ_SUB, i18n(CH[i]), r.x + 26, r.y + 130, w - 52, 28, AC_88, 4);
        tfTexto(c, TXT_G21B, i18n(connected(i) ? "Gerenciar" : "Conectar"), r.x + 26, r.y + 300, w - 90, AC_FG, TF_ESQ);
        tfIcone(c, "aj_arrow-right", r.x + w - 38, r.y + 300, 22, f ? AC_FG : AC_66);
        tfAlvo(c, r, sfPont, sfAgir, i, 0);
      }
      break; }
    case CODE: case CONNECT_CODE: spCodigo(c, now, cw, x2); break;
    case DISCOVER: case PLEX_SERVERS: case CONNECT_SERVERS: spLista(c, cw, x2); break;
    case ADDRESS:
      acCabeca(c, m, i18n("Digite o endereço"), i18n("O número do aparelho na sua rede, com a porta."));
      acCartao(c, (GfxRect){ x2, AC_Y, cw, h }, AC_NEUTRO, 0);
      acFimFundo(c);
      y = spCampo(c, y, cw, "aj_link", "Endereço do servidor", addressText, provider ? "Exemplo: 192.168.0.24:8096" : "Exemplo: 192.168.0.24:32400", 0);
      if (worker.alive) snprintf(message, sizeof message, "%s", i18n("Conferindo o servidor…"));
      if (message[0]) { spMsg(c, AC_PAD, y + 16, cw, 0); y += 40; }
      x = spBt(c, x, y + 8, "aj_check", "Conectar", 1);
      x = spBt(c, x, y + 8, NULL, "Procurar na rede", 2);
      spBt(c, x, y + 8, NULL, "Cancelar", SF_CANCELAR);
      spAjuda(c, x2, cw, h, "Onde encontro o endereço?");
      break;
    case LOGIN: case USERS: {
      int de = screen == LOGIN ? 5 : 0, col = 4;
      float w = (c->w - 80 - 54) / (float)col;
      n = listCount(screen);
      acCabeca(c, m, i18n(!n || worker.alive ? "Conferindo o servidor…" : "Quem está assistindo?"), i18n(!n || worker.alive ? "Costuma levar alguns segundos." : "Escolha a sua conta no servidor."));
      if (!n || worker.alive) {
        acCartao(c, (GfxRect){ AC_PAD, AC_Y, c->w - 80, 460 }, m, 0); acFimFundo(c);
        tfLivre(c, spRadar, (GfxRect){ c->w * 0.5f - 130, AC_Y + 60, 260, 260 }, 0);
        tfTexto(c, TXT_AJ_TEXTO, sfHost(), c->w * 0.5f, AC_Y + 380, 0, AC_88, TF_CEN);
        sfPadrao = SF_CANCELAR;
        spBt(c, x, yb, NULL, "Cancelar", SF_CANCELAR);
        break;
      }
      sfPadrao = de;
      tfRolaIni(c, y - 12, yb - 24);
      for (i = 0; i < n; i++) {
        GfxRect r = { AC_PAD + (w + 18) * (float)(i % col), y + 268.0f * (float)(i / col), w, 250 };
        int f = selected == de + i;
        tfLivre(c, acCartaoDes, r, m | (f ? 64 : 0));
        if (f) tfFoco(c, TFF_CARTAO, r, AC_R);
        tfLivre(c, spFoto, (GfxRect){ r.x + (w - 116) * 0.5f, r.y + 32, 116, 116 }, i);
        tfTexto(c, TXT_G23B, worker.users[i].nome, r.x + w * 0.5f, r.y + 184, w - 32, AC_FG, TF_CEN);
        tfTexto(c, TXT_AJ_18, i18n(worker.users[i].senha ? "Exige senha" : "Entra direto"), r.x + w * 0.5f, r.y + 214, w - 32, AC_66, TF_CEN);
        tfAlvo(c, r, sfPont, sfAgir, de + i, 0);
      }
      tfRolaFim(c, 268.0f * (float)((n + col - 1) / col) + 12);
      x = spBt(c, x, yb, "aj_user-round", "Outro usuário", screen == LOGIN ? 4 : n);
      x = spBt(c, x, yb, "aj_smartphone", provider == 1 ? "Usar Quick Connect" : "Usar Emby Connect", screen == LOGIN ? 1 : n + 1);
      spBt(c, x, yb, NULL, "Cancelar", SF_CANCELAR);
      break; }
    case PASSWORD: case CONNECT_PASSWORD: {
      char bola[80] = "";
      int con = screen == CONNECT_PASSWORD, ver = !con && (provider == 1 ? jellyfin_estado(NULL, 0) : emby_estado(NULL, 0)) == JF_EST_VERIFICANDO;
      size_t nb = strlen(password);
      if (nb > 20) nb = 20;
      for (i = 0; i < (int)nb; i++) strcat(bola, "•");
      acCabeca(c, m, i18n(con ? "Entrar com o Emby Connect" : SF_ENTRAR[provider]), i18n("A senha vai direto para o servidor e não fica escrita na TV."));
      acCartao(c, (GfxRect){ x2, AC_Y, cw, h }, m, 0);
      acFimFundo(c);
      if (!con) y = spCampo(c, y, cw, "aj_server", "Servidor", sfHost(), "Endereço e porta do servidor", SF_SERVIDOR);
      y = spCampo(c, y, cw, "aj_user-round", con ? "Conta Emby Connect" : "Usuário", username, "Digite o usuário", 0);
      y = spCampo(c, y, cw, "aj_key-round", "Senha", sfMostra ? password : bola, "Digite a senha", 1);
      if (message[0] || ver || worker.alive) { spMsg(c, AC_PAD, y + 14, cw, worker.alive || ver); y += 40; }
      x = spBt(c, x, y + 8, "aj_check", "Entrar", 2);
      if (password[0]) x = spBt(c, x, y + 8, sfMostra ? "aj_eye-off" : "aj_eye", sfMostra ? "Ocultar" : "Mostrar", SF_MOSTRAR);
      spBt(c, x, y + 8, NULL, "Cancelar", SF_CANCELAR);
      tfTexto(c, TXT_G26B, i18n("Bom saber"), x2 + 30, AC_Y + 47, cw - 60, AC_FG, TF_ESQ);
      y = AC_Y + 86;
      y = acDica(c, x2 + 30, y, cw - 60, "aj_user-round", AC_66, i18n("Use a mesma conta que você usa no aplicativo do servidor."));
      y = acDica(c, x2 + 30, y, cw - 60, "aj_smartphone", AC_66, i18n("No teclado da TV, Digitar pelo celular abre um QR para escrever mais rápido."));
      acDica(c, x2 + 30, y, cw - 60, "aj_key-round", AC_66, i18n("Conta sem senha? Deixe o campo vazio e escolha Entrar."));
      { const char *r = i18n(con ? "Digitar o endereço" : provider == 1 ? "Usar Quick Connect" : "Usar Emby Connect");
        spLin(c, (GfxRect){ x2 + 24, AC_Y + h - 104, cw - 48, AC_LN }, con ? "aj_globe" : "aj_smartphone", r, i18n(con ? "Sem passar pelo Emby Connect" : "Confirma no celular, sem digitar senha"), con ? SF_ENDERECO : 3); }
      break; }
    case LIBRARIES: spBibliotecas(c); break;
    case MANAGE: spGerir(c); break;
    case READY: {
      int tot = 0, k = 0;
      size_t u = 0;
      char q[60];
      s[0] = 0;
      for (i = 0; i < nLibraries; i++) if (checked[i]) { tot += libraries[i].n; if (u < 120) u += (size_t)snprintf(s + u, sizeof s - u, "%s%s", k ? ", " : "", libraries[i].titulo); k++; }
      acCabeca(c, m, i18n("Tudo pronto"), i18n("Os seus filmes já estão na Biblioteca do Nuvio."));
      acCartao(c, (GfxRect){ AC_PAD, AC_Y, c->w - 80, 420 }, m, 1);
      acFimFundo(c);
      tfLivre(c, spSeloDes, (GfxRect){ 90, AC_Y + 60, 112, 112 }, 0);
      tfTexto(c, TXT_VOD_38B, serverName(provider)[0] ? serverName(provider) : providers[provider], 244, AC_Y + 96, c->w - 320, AC_FG, TF_ESQ);
      snprintf(q, sizeof q, i18n("%d títulos"), tot);
      tfTexto(c, TXT_AJ_TEXTO, q, 244, AC_Y + 140, c->w - 320, AC_88, TF_ESQ);
      y = AC_Y + 226;
      y = acDado(c, 90, y, c->w - 200, i18n("Bibliotecas"), s);
      y = acDado(c, 90, y, c->w - 200, i18n("Progresso"), i18n("Sincroniza nos dois sentidos"));
      acDado(c, 90, y, c->w - 200, i18n("Vale para"), i18n("Só este perfil, nesta TV"));
      x = spBt(c, x, yb, "aj_library", "Abrir a Biblioteca", 0);
      x = spBt(c, x, yb, "aj_house", "Adicionar à Home", 1);
      spBt(c, x, yb, NULL, "Concluir", SF_CONCLUIR);
      break; }
    case REMOVE:
      snprintf(s, sizeof s, i18n("Remover %s deste perfil?"), serverName(provider)[0] ? serverName(provider) : providers[provider]);
      acCabeca(c, m, s, i18n("Os arquivos do servidor e a sua conta são mantidos."));
      acCartao(c, (GfxRect){ AC_PAD, AC_Y, c->w - 80, 250 }, AC_NEUTRO, 0);
      acFimFundo(c);
      y = acDica(c, 70, y + 34, c->w - 140, "aj_library", AC_66, i18n("Os títulos deste servidor saem da Biblioteca e da lista de fontes."));
      y = acDica(c, 70, y, c->w - 140, "aj_house", AC_66, i18n("As fileiras dele na Home deixam de carregar."));
      acDica(c, 70, y, c->w - 140, "aj_refresh-cw", AC_66, i18n("Para voltar, é só conectar de novo."));
      x = spBt(c, x, yb, NULL, "Manter conexão", 0);
      spBt(c, x, yb, "aj_trash-2", "Remover conexão", 1);
      break;
    default: {   // a conexao salva que parou de responder
      char stamp[96], t[200];
      const char *srv = serverName(provider)[0] ? serverName(provider) : providers[provider];
      syncLabel(provider, stamp, sizeof stamp);
      if (recoveryAuth) snprintf(s, sizeof s, i18n("%s não aceita mais o login desta TV."), srv); else snprintf(s, sizeof s, i18n("Última conexão %s. O catálogo salvo continua disponível."), stamp);
      if (recoveryAuth) snprintf(t, sizeof t, "%s", i18n("Sua conexão precisa de aprovação")); else snprintf(t, sizeof t, i18n("%s está offline"), srv);
      acCabeca(c, AC_ERRO, t, s);
      acCartao(c, (GfxRect){ AC_PAD, AC_Y, c->w - 80, 420 }, AC_NEUTRO, 0);
      acFimFundo(c);
      spAjuda(c, AC_PAD, c->w - 80, 420, "Confira o servidor");
      x = spBt(c, x, yb, "aj_refresh-cw", recoveryAuth ? provider == 0 ? "Entrar no Plex" : provider == 1 ? "Usar Quick Connect" : "Entrar com Emby Connect" : "Tentar de novo", 0);
      x = spBt(c, x, yb, NULL, recoveryAuth ? "Usuário e senha" : "Mudar o endereço", 1);
      x = spBt(c, x, yb, "aj_library", "Abrir a Biblioteca", 2);
      if (!recoveryAuth) spBt(c, x, yb, NULL, "Seus servidores", 3);
    }
  }
  tfPainelPronto(&sf, pag.h);
}
static void spEtapas(GfxRect col) {
  static const char *const N[] = { "Escolher o serviço", "Entrar na conta", "Escolher o servidor", "Escolher as bibliotecas", "Pronto" };
  const char *p[5];
  char t[120];
  int conta = !provider || screen == CONNECT_CODE || screen == CONNECT_PASSWORD || screen == CONNECT_SERVERS, i, at;
  int noServidor = screen == DISCOVER || screen == ADDRESS || screen == PLEX_SERVERS || screen == CONNECT_SERVERS || sfErroServidor();
  for (i = 0; i < 5; i++) p[i] = i18n(N[i == 1 ? conta ? 1 : 2 : i == 2 ? conta ? 2 : 1 : i]);
  at = screen == CHOOSE ? 0 : screen == LIBRARIES ? 3 : screen == READY ? 4 : noServidor ? conta ? 2 : 1 : conta ? 1 : 2;
  snprintf(t, sizeof t, i18n("Conectar o %s"), providers[provider]);
  acEtapas(tfMontar(&sfE, 1, 0, col.w, "", 0), screen == CHOOSE ? i18n("Configurar um servidor") : t, p, 5, at);
  tfPainelPronto(&sfE, col.h);
}
static void spDesenhar(Uint32 now) {
  GfxRect pag, col;
  float a = 0, esc = gfx_escala();
  unsigned r = (unsigned)(screen * 7919 + selected * 131 + provider * 17 + worker.alive * 3 + worker.kind * 1009 + nLibraries * 53 + rowChoice * 97 + listCount(screen) * 61 + spSrv * 7);
  const char *p;
  int vivo;
  if (!ajustes_pagina(&pag, &col, &a)) { if (!opened) sfPag = sf.aberta = sf.montou = 0; return; }
  for (p = message; *p; p++) r = r * 31 + (unsigned char)*p;
  for (p = code; *p; p++) r = r * 31 + (unsigned char)*p;
  gfx_escala_sair(ajustes_tamanho_ajustes());
  if (opened && (sfSujo || r != sfResumo || !sf.montou || ++sfQuadro % (ponteiro_ativo() ? 6 : 15) == 0)) {
    sfResumo = r; sfSujo = 0;
    spMontar(now, pag); sfNavegar();
    if (!sfNaTela(selected) && navigationCount) { selected = sfNaTela(sfPadrao) ? sfPadrao : navigationIds[0]; spMontar(now, pag); sfNavegar(); }
    if (spComEtapas()) spEtapas(col);
  }
  vivo = opened && a > 0.5f && !teclado_aberto();
  if (opened) { ponteiro_camada(); ponteiro_alvo(0, 0, 1920.0f / ajustes_tamanho_ajustes(), 1080.0f / ajustes_tamanho_ajustes(), NULL, NULL, 0, 0); }
  tfPainelDesenhar(&sf, pag, a, vivo);
  if (spComEtapas() && sfE.montou) tfPainelDesenhar(&sfE, col, a, 0);
  gfx_escala_sair(esc);
  if (!opened && a <= 0.004f) sfPag = sf.aberta = sf.montou = sfE.aberta = sfE.montou = 0;
  sfK.escala = ajustes_tamanho_ajustes();
  if (teclado_folha()) teclado_folha_montar(&sfK, 2); else tfFechar(&sfK);
  tfDesenhar(&sfK);
}
static void spAtualizar(float dt) {
  int red = ajustes_animacoes_reduzidas(), pronto = opened && screen == READY;
  tfPainelAtualizar(&sf, dt); tfPainelAtualizar(&sfE, dt); tfAtualizar(&sfK, dt);
  if (!pronto) { nv_mola_corta(&spSelo, 0); nv_mola_corta(&spOnda, 0); }
  spSelo.alvo = spOnda.alvo = pronto;
  nv_mola_anda(&spSelo, dt, red); nv_mola_anda(&spOnda, dt, red);
  if (esperaRede && !worker.alive && opened && screen == DISCOVER) { esperaRede = 0; nDiscovered = 0; startWorker(JOB_DISCOVER); }
}
