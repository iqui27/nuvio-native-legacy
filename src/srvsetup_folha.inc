// O ASSISTENTE DE SERVIDORES NA FOLHA DA TV (pranchas I-46 a I-54, I-57, I-58 e
// I-63 a I-66). Os passos, os fios, o historico e as contas sao os de srvsetup.c;
// aqui a cena de cada passo, os alvos que as setas percorrem e os botoes que so a
// folha tem. O celular, o desktop e a TV em pe seguem na tela cheia.
#include "folhatv_assist.h"

enum { SF_CANCELAR = 200, SF_SERVIDOR, SF_MOSTRAR, SF_TENTAR, SF_ENDERECO, SF_CONCLUIR, SF_REDE, SF_SINC, SF_ABRIR };
static int spSrv;
static int sfSujo, sfQuadro, sfPadrao;
static unsigned sfResumo;
static const char *const SF_ENTRAR[] = { "Entrar no Plex", "Entrar no Jellyfin", "Entrar no Emby" };

static void sfPronta(float h) { if (sfPag) tfPainelPronto(&sf, h); else tfPronta(&sf, h); }
static int sfTv(void) { return ajustes_tv(); }
static int sfVencido(const char *m) { return !strcmp(message, i18n(m)); }
#define SF_SEM_RESPOSTA "O servidor não respondeu dentro do prazo."
static int sfErroServidor(void) {
  return !worker.alive && (screen == ADDRESS || screen == LOGIN || screen == PLEX_SERVERS || screen == CONNECT_SERVERS) &&
         (sfVencido(SF_SEM_RESPOSTA) || sfVencido("Verifique o servidor"));
}
static int sfPasso(void) {
  return screen == CHOOSE ? 0 : screen == HOW || screen == DISCOVER || screen == ADDRESS || (screen == LOGIN && sfErroServidor()) ? 1 :
         screen == LIBRARIES ? 3 : screen == READY ? 4 : 2;
}
static void sfPont(int i, int b) { (void)b; if (selected != i) { selected = i; sfSujo = 1; } }
static void sfAgir(int i, int b) { (void)b; selected = i; sfSujo = 1; activate(); }
static void sfTentar(void) {
  message[0] = 0;
  if (screen == ADDRESS) { selected = 1; activate(); }
  else if (screen == PLEX_SERVERS) startWorker(JOB_PLEX_SERVERS);
  else if (screen == CONNECT_SERVERS) startWorker(JOB_CONNECT_SERVERS);
  else if (screen == LOGIN) {
    const char *u = addressText[0] ? addressText : serverName(provider);
    worker.kind = 0; nUsers = 0;
    if (!(provider == 1 ? jellyfin_definir_servidor(u) : emby_definir_servidor(u))) stepError("Verifique o servidor", SF_ENDERECO);
  }
}
// Os botoes que so existem na folha. Devolve 1 se consumiu o OK.
static int sfAtivar(void) {
  switch (selected) {
    case SF_CANCELAR: srvsetup_fechar(); return 1;
    case SF_CONCLUIR: srvsetup_fechar(); return 1;
    case SF_REDE: stopWorker(); code[0] = 0; discover(); return 1;
    case SF_SINC: provider = spSrv; message[0] = 0; startWorker(JOB_CATALOG); return 1;
    case SF_ABRIR: provider = spSrv; freshSetup = 0; if (connected(provider)) { change(LIBRARIES); librariesLoad(); } else sfComecar(); return 1;
    case SF_SERVIDOR: case SF_ENDERECO: if (sfPag) { cancelLogin(); stopWorker(); } change(ADDRESS); selected = 0; return 1;
    case SF_MOSTRAR: sfMostra = !sfMostra; return 1;
    case SF_TENTAR: sfTentar(); return 1;
  }
  if (screen == HOW) {
    int o = selected + (provider == 1 ? 1 : 0);   // o Jellyfin nao tem entrada sem servidor
    if (o == 0) { if (provider) connectCode(); else enterCode(); }
    else if (o == 1) discover();
    else change(ADDRESS);
    return 1;
  }
  if (screen == ADDRESS && selected == 1 && !addressText[0]) { selected = 0; keyboard(1); return 1; }
  return 0;
}
// As pilulas dentro de uma linha nao entram na geometria das setas.
static int sfSeta(SDL_Keycode k) {
  if (sfPag) return 0;
  if (screen == PASSWORD || screen == CONNECT_PASSWORD) {
    if (selected == 1 && k == SDLK_RIGHT && password[0]) { selected = SF_MOSTRAR; return 1; }
    if (selected == SF_MOSTRAR) { selected = 1; if (k == SDLK_LEFT || k == SDLK_RIGHT) return 1; }
  }
  if (screen == MANAGE) {
    if (selected < 3 && k == SDLK_RIGHT) { if (connected(selected) || serverName(selected)[0]) selected += 4; return 1; }
    if (selected >= 4 && selected < 7) { selected -= 4; if (k == SDLK_LEFT || k == SDLK_RIGHT) return 1; }
  }
  return 0;
}
static void sfMarca(GfxRect r, int p, float a) {
  GLuint t = tex_obter_larg(marks[p], 32);
  float asp = t ? tex_aspecto(marks[p]) : 1, ant = gfx_opacidade_grupo;
  if (asp <= 0) asp = 1;
  tfCorR(r, 12, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  if (!t) return;
  gfx_opacidade_grupo = ant * a;
  gfx_rect((GfxRect){ r.x + (r.w - 30) * 0.5f, r.y + (r.h - 30 / asp) * 0.5f, 30, 30 / asp }, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 1);
  gfx_opacidade_grupo = ant;
}
static void sfFoto(GfxRect r, int i, float a) {
  GLuint t = i < SRV_SETUP_MAX && worker.users[i].imagem[0] ? tex_obter_larg(worker.users[i].imagem, 48) : 0;
  if (t) gfx_rect(r, t, GFX_AVATAR, 0, 0, 0, .5f, 1, 1, 1, a);
  else { tfCorR(r, 24, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a); gfx_icone((GfxRect){ r.x + 13, r.y + 13, 22, 22 }, "aj_user-round", GFX_TOK_RGB(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_66) * a); }
}
static const char *sfHost(void) {
  const char *u = addressText[0] ? addressText : serverName(provider);
  if (!strncmp(u, "http://", 7)) u += 7; else if (!strncmp(u, "https://", 8)) u += 8;
  return u;
}
static float sfBotao(TfCena *c, float *x, float y, const char *rot, int forte, int id) {
  float w = tfLargura(forte || selected == id ? TXT_VOD_22B : TXT_VOD_22M, i18n(rot)) + 48;
  if (*x > 32 && *x + w > c->w - 16) { *x = 32; y += TF_BOTAO_H + 8; }
  *x = tfAssBotao(c, *x, y, i18n(rot), forte, selected == id, 1, sfPont, sfAgir, id);
  return y;
}
static void sfMensagem(TfCena *c, float *y, int viva) {   // a frase curta de erro ou de espera, antes dos botoes
  const char *m = message[0] ? message : viva ? i18n("Carregando…") : "";
  if (!m[0]) return;
  tfAssEstado(c, 32, *y + 8, viva || sfVencido("Conferindo o servidor…") || sfVencido("Carregando…") ? NV_C_PRESSURE_WARN : NV_C_PRESSURE_CRIT, m);
  *y += 34;
}
// O corpo da lista que rola: a janela deixa o pe da folha sempre a vista.
static float sfJanela(TfCena *c, float y, float total, float pe) {
  float jan = fminf(total, fmaxf(200, tfMaxH(&sf) - y - pe));
  tfRolaIni(c, y, y + jan);
  return jan;
}
static void sfCodigo(TfCena *c, Uint32 now) {
  int plexo = screen == CONNECT_CODE || !provider, venceu, espera = !code[0] && !message[0];
  unsigned dur = !provider ? 900 : 300, foi = (now - codeSince) / 1000, resta = foi < dur ? dur - foi : 0;
  float x = plexo ? 292 : 32, dy = plexo ? 38 : 0, y, bx = 32;
  char cod[40], est[160];
  venceu = !resta || sfVencido("o código expirou — OK pede outro");
  if (plexo) {
    if (venceu || !qrUrl[0]) { tfRet(c, (GfxRect){ 32, 144, 220, 220 }, 16, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP); tfIcone(c, "aj_timer-off", 142, 254, 56, NV_C_GLASS_FG_66); }
    else tfQr(c, qrUrl, 32, 144, 220, 1);
  }
  tfTexto(c, TXT_VOD_22M, screen == CONNECT_CODE ? "emby.media/pin" : provider ? "Quick Connect" : "plex.tv/link", x, 157 + dy - (plexo ? 3 : 0), c->w - x - 32, venceu && plexo ? NV_C_GLASS_FG_38 : NV_C_GLASS_FG_88, TF_ESQ);
  if (strlen(code) == 6) snprintf(cod, sizeof cod, "%.3s %.3s", code, code + 3); else snprintf(cod, sizeof cod, "%s", espera ? "· · ·" : code);
  tfTexto(c, TXT_VOD_52B, venceu ? i18n("Expirado") : cod, x, 212 + dy, c->w - x - 32, venceu ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG, TF_ESQ);
  tfAssPrazo(c, x, 254 + dy + (plexo ? 3 : 0), c->w - 32 - x, venceu || espera ? 0 : (float)resta / (float)dur);
  if (venceu) snprintf(est, sizeof est, "%s", i18n("Este código não vale mais"));
  else if (message[0]) snprintf(est, sizeof est, "%s", message);
  else if (espera) snprintf(est, sizeof est, "%s", i18n("Carregando…"));
  else if (resta >= 60) snprintf(est, sizeof est, i18n("Aguardando aprovação · vale por mais %d min"), (int)(resta / 60));
  else snprintf(est, sizeof est, i18n("Aguardando aprovação · vale por mais %d s"), (int)resta);
  tfAssEstado(c, x, 276 + dy + (plexo ? 4 : 0), venceu || (message[0] && !sfVencido("Carregando…")) ? NV_C_PRESSURE_CRIT : NV_C_PRESSURE_WARN, est);
  y = plexo ? 392 : 313;
  sfPadrao = venceu || message[0] ? 1 : SF_CANCELAR;
  if (selected == 0) selected = sfPadrao;
  // Pilula com respiro de 32 e vao de 12, como na prancha do codigo.
  if (!(venceu && !provider && screen == CODE)) bx += tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Cancelar"), NULL, TFF_BRANCO, selected == SF_CANCELAR, 1, sfPont, sfAgir, SF_CANCELAR, 0) + 12;
  if (provider || venceu || message[0]) bx += tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Novo código"), NULL, TFF_BRANCO, selected == 1, 1, sfPont, sfAgir, 1, 0) + 12;
  if (provider) tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Usar usuário e senha"), NULL, TFF_BRANCO, selected == 2, 1, sfPont, sfAgir, 2, 0);
  tfAssPessoal(c, y + 90);
  sfPronta( y + (plexo ? 123 : 130));
}
static void sfMontar(Uint32 now) {
  static const char *const PASSO[] = { "Escolher serviço", "Conectar", "Entrar", "Bibliotecas", "Pronto" };
  const char *passos[5], *srv = serverName(provider)[0] ? serverName(provider) : providers[provider];
  char tit[192], s[320];
  TfCena *c;
  float y = TFA_Y, bx = 32, jan;
  int i, n, erro = sfErroServidor(), etapa = screen * 4 + provider + (erro ? 100 : 0);
  for (i = 0; i < 5; i++) passos[i] = i18n(PASSO[i]);
  if (screen == CHOOSE) snprintf(tit, sizeof tit, "%s", i18n("Configurar um servidor"));
  else if (screen == MANAGE) snprintf(tit, sizeof tit, "%s", i18n("Gerenciar servidores"));
  else if (screen == HOW || screen == DISCOVER || screen == ADDRESS || erro) snprintf(tit, sizeof tit, i18n("Conectar %s"), providers[provider]);
  else if (screen == CONNECT_CODE || screen == CONNECT_PASSWORD || screen == CONNECT_SERVERS) snprintf(tit, sizeof tit, "%s", i18n("Entrar com o Emby Connect"));
  else if (screen == LIBRARIES) snprintf(tit, sizeof tit, i18n("Bibliotecas do %s"), providers[provider]);
  else if (screen == READY) snprintf(tit, sizeof tit, i18n("%s conectado"), providers[provider]);
  else if (screen == PLAYBACK) snprintf(tit, sizeof tit, "%s", i18n("Reprodução"));
  else if (screen == ROWS) snprintf(tit, sizeof tit, "%s", i18n("Adicionar à Home"));
  else if (screen == REMOVE) snprintf(tit, sizeof tit, i18n("Remover %s deste perfil?"), srv);
  else if (screen == ERROR_SCREEN) snprintf(tit, sizeof tit, "%s", providers[provider]);
  else snprintf(tit, sizeof tit, "%s", i18n(SF_ENTRAR[provider]));
  c = tfMontar(&sf, 1, etapa, screen == REMOVE ? TF_PERGUNTA : sfPag ? 900.0f : TF_LISTA, tit, screen == REMOVE);
  sfPadrao = 0;
  if (screen == REMOVE) {
    y = 126 + 29.0f * (float)(tfBloco(c, TXT_VOD_21R, i18n("A conexão e o catálogo salvos deste servidor saem deste perfil. As fileiras da Home deixam de carregar."), 48, 126, c->w - 96, 29, NV_C_GLASS_FG, 5));
    y += 29.0f * (float)tfBloco(c, TXT_VOD_21R, i18n("Os arquivos do servidor e a sua conta são mantidos."), 48, y + 10, c->w - 96, 29, NV_C_GLASS_FG_66, 3) + 24;
    { float w = (c->w - 96 - 12) * 0.5f;
      tfBotao(c, 48, y, w, TF_BOTAO_H, i18n("Manter conexão"), NULL, TFF_BRANCO, selected == 0, 1, sfPont, sfAgir, 0, 0);
      tfBotao(c, 60 + w, y, w, TF_BOTAO_H, i18n("Remover conexão"), NULL, TFF_BRANCO, selected == 1, 1, sfPont, sfAgir, 1, 0); }
    sfPronta( y + TF_BOTAO_H + 36);
    return;
  }
  if (screen == MANAGE || screen == PLAYBACK || screen == ROWS || (screen == ERROR_SCREEN)) y = TF_CORPO;
  else if (!sfPag) tfPassos(c, passos, 5, sfPasso());

  if (screen == CODE || screen == CONNECT_CODE) { sfCodigo(c, now); return; }
  if (erro) {
    snprintf(s, sizeof s, i18n("%s não respondeu. O servidor pode estar desligado ou em outra rede."), sfHost()[0] ? sfHost() : srv);
    y = tfAssErro(c, y, i18n("Não deu para falar com o servidor"), s);
    sfPadrao = SF_TENTAR;
    if (selected < SF_CANCELAR) selected = SF_TENTAR;
    bx += tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Tentar de novo"), "aj_refresh-cw", TFF_BRANCO, selected == SF_TENTAR, 1, sfPont, sfAgir, SF_TENTAR, 0) + 12;
    bx += tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Mudar o endereço"), NULL, TFF_BRANCO, selected == SF_ENDERECO, 1, sfPont, sfAgir, SF_ENDERECO, 0) + 12;
    tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Cancelar"), NULL, TFF_BRANCO, selected == SF_CANCELAR, 1, sfPont, sfAgir, SF_CANCELAR, 0);
    sfPronta( y + 92);
    return;
  }
  switch (screen) {
    case CHOOSE:
      for (i = 0; i < 3; i++) tfAssLinha(c, y + i * TFA_LINHA_P, selected == i, sfMarca, i, NULL, providers[i],
        i18n(i ? "Endereço do servidor, usuário e senha" : "Código no celular ou no computador"), NULL, 1, sfPont, sfAgir, i);
      sfPronta( y + 3 * TFA_LINHA_P + 28);
      return;
    case HOW: {
      int de = provider == 1 ? 1 : 0;
      for (i = de; i < 3; i++) {
        const char *t = i == 0 ? provider ? "Emby Connect" : i18n("Entrar com a conta Plex") : i18n(i == 1 ? "Buscar na minha rede" : "Informar endereço do servidor");
        if (i == 0) snprintf(s, sizeof s, "%s", i18n(provider ? "Entrar com a conta Emby, sem endereço" : "Código no celular ou no computador"));
        else if (i == 1) snprintf(s, sizeof s, provider ? i18n("Servidores %s nesta rede") : i18n("Servidores Plex nesta rede, sem entrar na conta"), providers[provider]);
        else snprintf(s, sizeof s, "%s", i18n(provider ? "Endereço, porta, usuário e senha" : "Endereço e porta do servidor"));
        tfAssLinha(c, y, selected == i - de, NULL, 0, i == 0 ? "aj_log-in" : i == 1 ? "aj_radar" : "aj_link", t, s, NULL, 1, sfPont, sfAgir, i - de);
        y += TFA_LINHA_P;
      }
      sfPronta( y + 20);
      return;
    }
    case MANAGE:
      for (i = 0; i < 3; i++) {
        const char *nome = serverName(i);
        char stamp[96];
        int tem = connected(i) || nome[0];
        float fim = c->w - 53;
        if (nome[0] && strcmp(nome, providers[i])) snprintf(tit, sizeof tit, "%s · %s", providers[i], nome); else snprintf(tit, sizeof tit, "%s", providers[i]);
        syncLabel(i, stamp, sizeof stamp);
        if (!connected(i)) snprintf(s, sizeof s, "%s", i18n("Não configurado"));
        else if (libraryProviderCounts[i]) snprintf(s, sizeof s, i18n("%d títulos · %s"), libraryProviderCounts[i], stamp);
        else snprintf(s, sizeof s, "%s · %s", i18n("Catálogo salvo"), stamp);
        if (tem) {
          float lp = tfLargura(TXT_VOD_22B, i18n("Remover")) + 40;
          int f = selected == 4 + i;
          GfxRect q = { fim + 12 - lp, y + 20, lp, 48 };
          if (f) { tfRet(c, (GfxRect){ 32, y, c->w - 64, TFA_LINHA_H }, TF_R_LINHA, ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS); tfFoco(c, TFF_BRANCO, q, 24); }
          tfTexto(c, f ? TXT_VOD_22B : TXT_VOD_22M, i18n("Remover"), q.x + lp * 0.5f, y + 44, 0, f ? NV_C_OSK_FOCUS_INK : NV_C_GLASS_FG_66, TF_CEN);
        }
        tfAssLinha(c, y, selected == i, sfMarca, i, NULL, "", "", NULL, !tem, sfPont, sfAgir, i);
        if (tem) { float lp = tfLargura(TXT_VOD_22B, i18n("Remover")) + 40; tfAlvo(c, (GfxRect){ fim + 12 - lp, y + 20, lp, 48 }, sfPont, sfAgir, 4 + i, 0); fim -= lp; }
        tfTexto(c, TXT_VOD_22M, tit, 120, y + 32, fim - 130, NV_C_GLASS_FG, TF_ESQ);
        tfTexto(c, TXT_VOD_16M, s, 120, y + 60, fim - 130, NV_C_GLASS_FG_66, TF_ESQ);
        y += TFA_LINHA_P;
      }
      y += 16;
      sfMensagem(c, &y, 0);
      sfBotao(c, &bx, y, "Conectar um servidor", 1, 3);
      tfTexto(c, TXT_VOD_16M, i18n("Remover a conexão não apaga arquivos do servidor."), 32, y + 88, c->w - 64, NV_C_GLASS_FG_66, TF_ESQ);
      sfPronta( y + 128);
      return;
    case DISCOVER: case PLEX_SERVERS: case CONNECT_SERVERS:
      n = listCount(screen);
      if (worker.alive) {
        tfAssEstado(c, 32, y + 21, NV_C_PRESSURE_WARN, i18n(screen == DISCOVER ? "Buscando na sua rede…" : "Carregando…"));
        y += 58;
        sfPadrao = SF_CANCELAR;
        if (screen == DISCOVER) y = sfBotao(c, &bx, y, "Informar endereço", 0, 1);
        sfBotao(c, &bx, y, "Cancelar", 0, SF_CANCELAR);
        sfPronta( y + 91);
        return;
      }
      if (!n) {
        snprintf(s, sizeof s, i18n("Nenhum servidor %s na rede"), providers[provider]);
        tfTexto(c, TXT_VOD_22M, s, 52, y + 24, c->w - 104, NV_C_GLASS_FG, TF_ESQ);
        y += 58 + 29.0f * (float)tfBloco(c, TXT_VOD_21R, i18n("Confira se o servidor está ligado e na mesma rede desta TV."), 52, y + 62, c->w - 104, 29, NV_C_GLASS_FG_66, 3) + 8;
      } else {
        float base = y;
        jan = sfJanela(c, y, n * TFA_LINHA_P - 4, 150);
        for (i = 0; i < n; i++) {
          const char *nome = screen == DISCOVER ? worker.servers[i].nome : screen == PLEX_SERVERS ? worker.plex[i].nome : worker.connect[i].nome;
          if (screen == PLEX_SERVERS) {
            const PxServidor *p = &worker.plex[i];
            int local = 0, j;
            for (j = 0; j < p->nCon; j++) if (p->con[j].local && !p->con[j].relay) local = 1;
            if (p->presente) snprintf(s, sizeof s, "%s · %s", i18n(p->dono ? "Seu servidor" : "Compartilhado"), i18n(local ? "Conexão local" : "Conexão remota"));
            else if (p->visto) {
              time_t st = (time_t)p->visto; struct tm tm; char data[40];
              localtime_r(&st, &tm); strftime(data, sizeof data, "%d/%m %H:%M", &tm);
              snprintf(s, sizeof s, i18n("Visto por último %s"), time(NULL) / 86400 - p->visto / 86400 == 1 ? i18n("ontem") : data);
            } else snprintf(s, sizeof s, "%s", i18n("Offline"));
          } else if (screen == DISCOVER) snprintf(s, sizeof s, "%s", worker.servers[i].url);
          else snprintf(s, sizeof s, "%s", i18n("Compartilhado com você · Emby Connect"));
          tfAssLinha(c, y, selected == i, sfMarca, provider, NULL, nome, s, NULL, 1, sfPont, sfAgir, i);
          y += TFA_LINHA_P;
        }
        tfRolaFim(c, n * TFA_LINHA_P - 4);
        y = base + jan + 21;
      }
      sfMensagem(c, &y, 0);
      y = sfBotao(c, &bx, y, screen == CONNECT_SERVERS ? "Usuário e senha" : screen == PLEX_SERVERS ? "Buscar na rede local" : "Buscar novamente", 0, n);
      if (screen != CONNECT_SERVERS) y = sfBotao(c, &bx, y, "Informar endereço", 0, n + 1);
      y = sfBotao(c, &bx, y, "Cancelar", 0, SF_CANCELAR);
      sfPronta( y + 91);
      return;
    case ADDRESS:
      snprintf(s, sizeof s, i18n("Por exemplo: https://media.example.test/%s"), provider == 1 ? "jellyfin" : provider == 2 ? "emby" : "");
      y = tfAssCampo(c, y, i18n("Endereço do servidor"), addressText, i18n("Endereço e porta do servidor"), selected == 0, NULL, 0, sfPont, sfAgir, 0, 0) - 24 + 21;
      tfTexto(c, TXT_VOD_16M, s, 32, y - 2, c->w - 64, NV_C_GLASS_FG_66, TF_ESQ);
      y += 24;
      if (worker.alive) snprintf(message, sizeof message, "%s", i18n("Conferindo o servidor…"));
      sfMensagem(c, &y, 0);
      y = sfBotao(c, &bx, y, "Conectar", 1, 1);
      y = sfBotao(c, &bx, y, "Buscar na rede", 0, 2);
      y = sfBotao(c, &bx, y, "Cancelar", 0, SF_CANCELAR);
      sfPronta( y + 91);
      return;
    case LOGIN: case USERS:
      n = listCount(screen);
      if (!n || worker.alive) {   // o servidor ainda responde: a frase, e a saida
        if (!message[0]) snprintf(s, sizeof s, "%s", i18n("Conferindo o servidor…")); else snprintf(s, sizeof s, "%s", message);
        tfAssEstado(c, 32, y + 21, NV_C_PRESSURE_WARN, s);
        sfPadrao = SF_CANCELAR;
        sfBotao(c, &bx, y + 58, "Cancelar", 0, SF_CANCELAR);
        sfPronta( y + 149);
        return;
      }
      tfTexto(c, TXT_VOD_21R, i18n("Quem está assistindo?"), 32, y + 13, c->w - 64, NV_C_GLASS_FG_88, TF_ESQ);
      y += 45;
      { int de = screen == LOGIN ? 5 : 0;
        float base = y;
        if (screen == LOGIN && n > 3) n = 3;
        sfPadrao = de;
        jan = sfJanela(c, y, n * TFA_LINHA_P - 4, 180);
        for (i = 0; i < n; i++, y += TFA_LINHA_P)
          tfAssLinha(c, y, selected == de + i, sfFoto, i, NULL, worker.users[i].nome, worker.users[i].senha ? i18n("Exige senha") : NULL, NULL, 1, sfPont, sfAgir, de + i);
        tfRolaFim(c, n * TFA_LINHA_P - 4);
        y = base + jan + 21;
        y = sfBotao(c, &bx, y, "Outro usuário", 0, screen == LOGIN ? 4 : listCount(USERS));
        y = sfBotao(c, &bx, y, provider == 1 ? "Usar Quick Connect" : "Usar Emby Connect", 0, screen == LOGIN ? 1 : listCount(USERS) + 1);
        y = sfBotao(c, &bx, y, "Cancelar", 0, SF_CANCELAR); }
      sfPronta( y + 91);
      return;
    case PASSWORD: case CONNECT_PASSWORD: {
      char bola[80] = "";
      int con = screen == CONNECT_PASSWORD, verifica = !con && (provider == 1 ? jellyfin_estado(NULL, 0) : emby_estado(NULL, 0)) == JF_EST_VERIFICANDO;
      size_t nb = strlen(password);
      if (nb > 20) nb = 20;
      for (i = 0; i < (int)nb; i++) strcat(bola, "•");
      if (!con) y = tfAssCampo(c, y, i18n("Servidor"), sfHost(), i18n("Endereço e porta do servidor"), selected == SF_SERVIDOR, NULL, 0, sfPont, sfAgir, SF_SERVIDOR, 0);
      y = tfAssCampo(c, y, i18n(con ? "Conta Emby Connect" : "Usuário"), username, "", selected == 0, NULL, 0, sfPont, sfAgir, 0, 0);
      y = tfAssCampo(c, y, i18n("Senha"), sfMostra ? password : bola, "", selected == 1, password[0] ? i18n(sfMostra ? "Ocultar" : "Mostrar") : NULL, selected == SF_MOSTRAR, sfPont, sfAgir, 1, SF_MOSTRAR) - 3;
      if (verifica && !message[0]) { tfAssEstado(c, 32, y + 8, NV_C_PRESSURE_WARN, i18n("Carregando…")); y += 34; }
      else sfMensagem(c, &y, worker.alive);
      y = sfBotao(c, &bx, y, "Entrar", 1, 2);
      if (con) y = sfBotao(c, &bx, y, "Informar endereço do servidor", 0, SF_ENDERECO);
      else y = sfBotao(c, &bx, y, provider == 1 ? "Usar Quick Connect" : "Usar Emby Connect", 0, 3);
      y = sfBotao(c, &bx, y, "Cancelar", 0, SF_CANCELAR);
      sfPronta( y + 91);
      return;
    }
    case LIBRARIES: {
      float base;
      tfTexto(c, TXT_VOD_21R, i18n("O que aparece na Biblioteca do Nuvio."), 32, y + 13, c->w - 64, NV_C_GLASS_FG_88, TF_ESQ);
      base = y += 45;
      if (nLibraries) {
        jan = sfJanela(c, y, nLibraries * 82 - 2, 150);
        for (i = 0; i < nLibraries; i++, y += 82) {
          GfxRect r = { 32, y, c->w - 64, 80 };
          if (selected == i) tfFoco(c, TFF_LINHA, r, TF_R_LINHA);
          tfAlvo(c, r, sfPont, sfAgir, i, 0);
          tfTexto(c, TXT_VOD_22M, libraries[i].titulo, 52, y + 29, 520, NV_C_GLASS_FG, TF_ESQ);
          snprintf(s, sizeof s, i18n("%d títulos"), libraries[i].n);
          tfTexto(c, TXT_VOD_16M, s, 52, y + 56, 520, NV_C_GLASS_FG_66, TF_ESQ);
          tfChave(&sf, c, c->w - 52, y + 40, i, checked[i]);
        }
        tfRolaFim(c, nLibraries * 82 - 2);
        y = base + jan + 21;
      }
      sfPadrao = nLibraries;
      sfMensagem(c, &y, worker.alive && !nLibraries);
      y = sfBotao(c, &bx, y, libraryRetry ? "Tentar novamente" : "Continuar", 1, nLibraries);
      y = sfBotao(c, &bx, y, "Voltar", 0, nLibraries + 1);
      y = sfBotao(c, &bx, y, "Reprodução", 0, nLibraries + 2);
      sfPronta( y + 91);
      return;
    }
    case READY: {
      int tot = 0, k = 0;
      size_t u = 0;
      const char *rot[3] = { "Servidor", "Bibliotecas", "Progresso" };
      char v[3][240];
      snprintf(v[0], sizeof v[0], "%s", srv);
      s[0] = 0;
      for (i = 0; i < nLibraries; i++) if (checked[i]) { tot += libraries[i].n; if (u < 120) u += (size_t)snprintf(s + u, sizeof s - u, "%s%s", k ? ", " : "", libraries[i].titulo); k++; }
      { char q[60]; snprintf(q, sizeof q, i18n("%d títulos"), tot); snprintf(v[1], sizeof v[1], "%.150s%s%s", s, s[0] ? " · " : "", q); }
      snprintf(v[2], sizeof v[2], "%s", i18n("Sincroniza nos dois sentidos"));
      tfTexto(c, TXT_VOD_28B, i18n("Sua biblioteca está pronta"), 52, y + 21, c->w - 104, NV_C_GLASS_FG, TF_ESQ);
      for (i = 0; i < 3; i++) {
        tfTexto(c, TXT_VOD_16M, i18n(rot[i]), 52, y + 65 + i * 39, 140, NV_C_GLASS_FG_66, TF_ESQ);
        tfTexto(c, TXT_VOD_22M, v[i], 200, y + 64 + i * 39, c->w - 252, NV_C_GLASS_FG, TF_ESQ);
      }
      y += 179;
      if (soConectar) { if (selected == 0) selected = SF_CONCLUIR; }   // o foco nasce em Concluir
      else bx += tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Abrir a Biblioteca"), NULL, TFF_BRANCO, selected == 0, 1, sfPont, sfAgir, 0, 0) + 12;
      bx += tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Concluir"), NULL, TFF_BRANCO, selected == SF_CONCLUIR, 1, sfPont, sfAgir, SF_CONCLUIR, 0) + 12;
      tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Adicionar à Home"), NULL, TFF_BRANCO, selected == 1, 1, sfPont, sfAgir, 1, 0);
      sfPronta( y + 92);
      return;
    }
    case PLAYBACK: {
      const char *cont, *vid, *aud;
      GfxRect r = { 32, y, c->w - 64, 72 };
      if (selected == 0) tfFoco(c, TFF_LINHA, r, TF_R_LINHA);
      tfAlvo(c, r, sfPont, sfAgir, 0, 0);
      tfTexto(c, TXT_VOD_22M, i18n("Somente Direct Play"), 52, y + 36, 500, NV_C_GLASS_FG, TF_ESQ);
      tfChave(&sf, c, c->w - 52, y + 36, 0, playbackDraft.direto);
      r.y = y += 74;
      if (playbackHls) {
        if (selected == 1) tfFoco(c, TFF_LINHA, r, TF_R_LINHA);
        tfAlvo(c, r, sfPont, sfAgir, 1, 0);
        snprintf(s, sizeof s, "%d Mbps%s%s", srv_playback_bitrate(playbackDraft, provider ? SRV_JF_BITRATE_MAX : SRV_PX_BITRATE_MAX) / 1000000,
                 playbackDraft.bitrate ? "" : " · ", playbackDraft.bitrate ? "" : i18n("Padrão"));
      } else snprintf(s, sizeof s, "%s", i18n("Indisponível"));
      tfTexto(c, TXT_VOD_22M, "HLS", 52, y + 36, 300, playbackHls ? NV_C_GLASS_FG : NV_C_GLASS_FG_38, TF_ESQ);
      tfTexto(c, TXT_VOD_22M, s, c->w - 53, y + 36, 380, NV_C_GLASS_FG_66, TF_DIR);
      y += 98;
      if (jf_capacidades(jellyfin_backend(), &cont, &vid, &aud)) {
        const char *t[3] = { cont, vid, aud };
        for (i = 0; i < 3; i++, y += 24) tfTexto(c, TXT_VOD_16M, t[i], 52, y, c->w - 104, NV_C_GLASS_FG_66, TF_ESQ);
      }
      y += 8 + 24.0f * (float)tfBloco(c, TXT_VOD_16M, i18n("HLS depende do servidor. Jellyfin compatível com AIOStreams usa somente Direct Play."), 52, y + 4, c->w - 104, 24, NV_C_GLASS_FG_66, 3);
      y += 24.0f * (float)tfBloco(c, TXT_VOD_16M, i18n("Direct Play mantém o bitrate original. O buffer do player é separado."), 52, y + 4, c->w - 104, 24, NV_C_GLASS_FG_66, 3) + 8;
      sfMensagem(c, &y, 0);
      y = sfBotao(c, &bx, y, "Salvar", 1, playbackHls ? 2 : 1);
      y = sfBotao(c, &bx, y, "Voltar", 0, playbackHls ? 3 : 2);
      sfPronta( y + 91);
      return;
    }
    case ROWS: {
      float base = y, total = nLibraries * 74 + (nLibraries ? 3 * 74 + 20 : 0) - 2;
      const char *key = nLibraries && rowChoice < nLibraries ? libraries[rowChoice].chave : NULL;
      if (!nLibraries) { sfMensagem(c, &y, worker.alive); }
      else {
        jan = sfJanela(c, y, total, 150);
        for (i = 0; i < nLibraries + 3; i++) {
          GfxRect r = { 32, y, c->w - 64, 72 };
          if (selected == i) tfFoco(c, TFF_LINHA, r, TF_R_LINHA);
          tfAlvo(c, r, sfPont, sfAgir, i, 0);
          if (i < nLibraries) {
            tfTexto(c, TXT_VOD_22M, libraries[i].titulo, 52, y + 25, 560, NV_C_GLASS_FG, TF_ESQ);
            tfTexto(c, TXT_VOD_16M, i18n(!strcmp(libraries[i].tipo, "group") ? "Coleções" : !strcmp(libraries[i].tipo, "list") ? "Listas" : "Biblioteca"), 52, y + 51, 560, NV_C_GLASS_FG_66, TF_ESQ);
            if (i == rowChoice) tfIcone(c, "aj_check", c->w - 65, y + 36, 24, NV_C_GLASS_FG);
          } else if (key) {
            int q = i - nLibraries;
            tfTexto(c, TXT_VOD_22M, i18n(q == 0 ? "Estilo" : q == 1 ? "Ordem" : "Ocultar vistos"), 52, y + 36, 380, NV_C_GLASS_FG, TF_ESQ);
            if (q == 2) tfChave(&sf, c, c->w - 53, y + 36, 0, fil_servidor_ocultar_vistos(key));
            else tfTexto(c, TXT_VOD_22M, i18n(q ? fil_servidor_ordem(key) ? "Título" : "Padrão" : fil_estilo_rotulo(key, fil_tipo(key))), c->w - 53, y + 36, 300, NV_C_GLASS_FG_66, TF_DIR);
          }
          y += 74 + (i == nLibraries - 1 ? 20 : 0);
        }
        tfRolaFim(c, total);
        y = base + jan + 21;
        sfMensagem(c, &y, 0);
      }
      y = sfBotao(c, &bx, y, "Adicionar à Home", 1, nLibraries + 3);
      y = sfBotao(c, &bx, y, "Cancelar", 0, nLibraries + 4);
      sfPronta( y + 91);
      return;
    }
    default: {   // a conexao salva que parou de responder
      char stamp[96];
      syncLabel(provider, stamp, sizeof stamp);
      if (recoveryAuth) snprintf(s, sizeof s, i18n("%s não aceita mais o login desta TV."), srv);
      else snprintf(s, sizeof s, i18n("Última conexão %s. O catálogo salvo continua disponível."), stamp);
      if (recoveryAuth) snprintf(tit, sizeof tit, "%s", i18n("Sua conexão precisa de aprovação")); else snprintf(tit, sizeof tit, i18n("%s está offline"), srv);
      y = tfAssErro(c, y, tit, s);
      bx += tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n(recoveryAuth ? provider == 0 ? "Entrar no Plex" : provider == 1 ? "Usar Quick Connect" : "Entrar com Emby Connect" : "Tentar de novo"), recoveryAuth ? NULL : "aj_refresh-cw", TFF_BRANCO, selected == 0, 1, sfPont, sfAgir, 0, 0) + 12;
      tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n(recoveryAuth ? "Usuário e senha" : "Mudar o endereço"), NULL, TFF_BRANCO, selected == 1, 1, sfPont, sfAgir, 1, 0);
      if (soConectar && recoveryAuth) { sfPronta( y + 92); return; }   // sem Biblioteca, a segunda fileira fica vazia
      y += TF_BOTAO_H + 12; bx = 32;
      if (!soConectar) bx += tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Abrir a Biblioteca"), NULL, TFF_BRANCO, selected == 2, 1, sfPont, sfAgir, 2, 0) + 12;
      if (!recoveryAuth) tfBotao(c, bx, y, 0, TF_BOTAO_H, i18n("Seus servidores"), NULL, TFF_BRANCO, selected == 3, 1, sfPont, sfAgir, 3, 0);
      sfPronta( y + 92);
      return;
    }
  }
}
// As setas andam pelos alvos da cena (srvsetup_evento usa a mesma geometria).
static void sfNavegar(void) {
  const TfCena *c = tfCena(&sf);
  int i;
  navigationCount = 0;
  for (i = 0; i < c->n && navigationCount < SRV_VISAO_MAX + 8; i++) {
    const TfCmd *m = &c->c[i];
    if (m->t != TFC_ALVO || (!sfPag && m->p == SF_MOSTRAR) || (!sfPag && screen == MANAGE && m->p >= 4 && m->p < 7)) continue;
    navigationIds[navigationCount] = m->p; navigationRects[navigationCount++] = m->r;
  }
}
static int sfNaTela(int id) { int i; for (i = 0; i < navigationCount; i++) if (navigationIds[i] == id) return 1; return id == SF_MOSTRAR ? password[0] != 0 : screen == MANAGE && id >= 4 && id < 7; }
static void sfDesenhar(Uint32 now) {
  // So remonta quando algo que a cena mostra mudou, e de tempo em tempo pelo prazo.
  unsigned r = (unsigned)(screen * 7919 + selected * 131 + provider * 17 + worker.alive * 3 + worker.kind * 1009 + nLibraries * 53 + rowChoice * 97 + listCount(screen) * 61);
  const char *p;
  for (p = message; *p; p++) r = r * 31 + (unsigned char)*p;
  for (p = code; *p; p++) r = r * 31 + (unsigned char)*p;
  sf.escala = ajustes_tamanho_ajustes();
  if (!opened) { tfFechar(&sf); tfDesenhar(&sf); return; }
  if (teclado_folha()) teclado_folha_montar(&sf, 2);
  else if (sfSujo || r != sfResumo || !sf.montou || sf.id != 1 || ++sfQuadro % (ponteiro_ativo() ? 6 : 15) == 0) {
    sfResumo = r; sfSujo = 0;
    sfMontar(now); sfNavegar();
    if (!sfNaTela(selected) && navigationCount) { selected = sfNaTela(sfPadrao) ? sfPadrao : navigationIds[0]; sfMontar(now); sfNavegar(); }
  }
  tfDesenhar(&sf);
}
static void sfAtualizar(float dt) {
  if (!sfPag) tfAtualizar(&sf, dt);
  tfChavesAtualizar(dt);
  // Servidor que nao lista usuarios: direto ao formulario com os campos, tanto ao
  // conectar quanto no "Usar usuário e senha" do codigo e da conexao recusada.
  if (opened && (screen == LOGIN || screen == USERS) && !worker.alive && worker.kind == JOB_USERS && !nUsers && !authReturned && !message[0]) { username[0] = 0; replaceScreen(PASSWORD); selected = 0; sfSujo = 1; }
}
