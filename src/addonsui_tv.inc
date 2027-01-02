// GERENCIAR ADD-ONS NA TV DEITADA (pranchas p9lnIk, W6JoRh, YMF5X, glMwP, ddz5c e
// cia. do Fluxo 08): a lista na ilha da esquerda e, no inspetor, o resumo, as acoes,
// o QR de configurar e o conectar/importar. O estado da lista e o de addonsui.c.
#include "ajustes_subpag.h"
#include "addonstats.h"
#include "celbotao.h"
#include "celular.h"
#include "importarfluxo.h"
#include "sensesaude.h"
#include "teclavoltar.h"

enum { AT_LISTA = 0, AT_BOTOES, AT_QR, AT_TRAZER, AT_AIOM, AT_STREMIO };
enum { ATB_PAINEL = 0, ATB_RETOMAR, ATB_LIGA };
static Folha atL, atI;
static int atM, atF, atSujo = 1, atQuadro;
static unsigned atVi;
static char atUrl[700];
static void atPontBotao(int i, int b);

static int atTv(void) { return ajustes_tv(); }
static void atParar(void) { if (atM == AT_AIOM || atM == AT_STREMIO) importarfluxo_cancelar(); }
// So na abertura: zerar na saida apagava o foco no quadro que a troca de tela copia.
static void atZerar(void) {
  atParar();
  atM = AT_LISTA; atF = 0; atSujo = 1; atQuadro = 0; atVi = 0;
  tfSumir(&atL); tfSumir(&atI);
}
static void atMarca(GfxRect r, int p, float a) { (void)p; aioui_marca(r, a); }

// --- O QUE SE SABE DE CADA UM ---------------------------------------------------------
static void atTipo(int a, char *b, size_t n) {
  static const struct { int o; const char *t; } P[] = { { ADD_CATALOGO, "Catálogo" }, { ADD_STREAM, "Fontes" }, { ADD_LEGENDA, "Legendas" } };
  int i;
  b[0] = 0;
  if (!addons_sondado(a)) { snprintf(b, n, "%s", i18n("Conferindo o manifesto…")); return; }
  for (i = 0; i < 3; i++) if (addons_fornece(a, P[i].o)) snprintf(b + strlen(b), n - strlen(b), "%s%s", b[0] ? " · " : "", i18n(P[i].t));
  if (!b[0]) snprintf(b, n, "%s", i18n("não fornece nada que este app use"));
}
static void atQuarentena(int a, char *b, size_t n) {
  int s = addons_isolado_s(a);
  time_t agora = time(NULL), fim = agora + s;
  struct tm t0, t1;
  char h[48], hm[16];
  b[0] = 0;
  if (s <= 0) return;
  localtime_r(&agora, &t0); localtime_r(&fim, &t1);
  hora_tela_t(hm, sizeof hm, fim);
  if (t0.tm_yday != t1.tm_yday) snprintf(h, sizeof h, "%s, %s", i18n("amanhã"), hm); else snprintf(h, sizeof h, "%s", hm);
  snprintf(b, n, i18n("Fora · em quarentena até %s"), h);
}
// 1 = lento, 0 = respondeu no prazo, -1 = nada medido nesta TV.
static int atRitmo(int a, char *b, size_t n) {
  AddonStatsResumo r;
  char ch[32];
  memset(&r, 0, sizeof r);
  b[0] = 0;
  if (!addons_ativo(a) || !addons_chave_estatistica(a, ch) || !addonstats_resumo(ch, sensesaude_prazo_ref_ms(), &r) || !r.medianaMs) return -1;
  snprintf(b, n, "%s · %u ms", i18n(r.lento ? "Lento" : "OK"), r.medianaMs);
  return r.lento ? 1 : 0;
}
static void atEndereco(int a, char *b, size_t n) {
  const char *u = addons_base(a), *p = u ? strstr(u, "://") : NULL;
  p = p ? p + 3 : u ? u : "";
  snprintf(b, n, "%.*s", (int)strcspn(p, "/"), p);
}
static int atBotoes(int a, int *id) {
  int n = 0;
  if (addons_isolado_s(a) > 0) id[n++] = ATB_RETOMAR;
  else if (aioui_detectar(a)) id[n++] = ATB_PAINEL;
  id[n++] = ATB_LIGA;
  return n;
}
static void atTentar(int a) {
  char ck[32];
  int iso = addons_isolado_s(a) > 0;
  if (iso && addons_chave_estatistica(a, ck)) farolacao_addon_desfazer(ck);
  addons_tentar_de_novo();
  ilha_avisar("addon-saude", ILHA_INFO, "aj_rotate-cw", i18n(iso ? "Saiu da quarentena; tentando novamente." : "Testando conexão com o add-on…"), 3500u, 0);
}

// --- AS TECLAS -------------------------------------------------------------------------
static void atIr(int m, int f) { atM = m; atF = f; atSujo = 1; }
static void atFonteLargar(int voltarPara) {
  int era = atM;
  importarfluxo_cancelar();
  if (voltarPara == AT_TRAZER) atIr(AT_TRAZER, era == AT_STREMIO ? 2 : 1);
  else atIr(voltarPara, 0);
}
static void atFonteComecar(int m) { atIr(m, 0); importarfluxo_comecar(m == AT_STREMIO ? IMPF_STREMIO : IMPF_AIOM); }
static int atAiomVencido(void) { return atM == AT_AIOM && importarfluxo_estado() == IMPF_ESPERA && celb_embutido(CELB_IMPORTAR) && celb_sem_qr(CELB_IMPORTAR); }
static int atFonteBotoes(void) { return importarfluxo_estado() == IMPF_ERRO || atAiomVencido() ? 2 : 1; }
static void atOk(void) {
  int a = foco, id[3], n;
  ImpfEstado e = importarfluxo_estado();
  switch (atM) {
    case AT_BOTOES:
      n = atBotoes(a, id);
      if (atF >= n) atF = n - 1;
      if (id[atF] == ATB_PAINEL) aioui_abrir(a);
      else if (id[atF] == ATB_RETOMAR) { atTentar(a); atIr(AT_LISTA, 0); }
      else if (addons_alternar(a)) mexeu = 1;
      break;
    case AT_QR: atIr(AT_LISTA, 0); break;   // volta as acoes (folhaAberta)
    case AT_TRAZER:
      if (atF == 0) aioui_abrir(-1); else atFonteComecar(atF == 2 ? AT_STREMIO : AT_AIOM);
      break;
    case AT_AIOM: case AT_STREMIO:
      if (e == IMPF_OK) { atFonteLargar(AT_LISTA); mexeu = 1; foco = 0; rodapeCol = 0; }
      else if (atF == 0 && atAiomVencido()) celb_regerar(CELB_IMPORTAR);
      else if (atF == 0 && e == IMPF_ERRO) atFonteComecar(atM);
      else atFonteLargar(AT_TRAZER);
      break;
    default: break;
  }
  atSujo = 1;
}
static int atQrAbrir(int a) { if (!addonguia_config_url(a, atUrl, sizeof atUrl)) return 0; atIr(AT_QR, 0); return 1; }
// 1 = a tecla era do inspetor (ou do rodape novo); 0 = segue o caminho da lista.
static int atEvento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int volta = nv_tecla_voltar(e), ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER), n = clampAddons(), id[3], nb;
  atSujo = 1;
  if (atM == AT_LISTA) {
    if (folhaAberta) return 0;
    if (k == SDLK_RIGHT && foco < n) { atIr(AT_BOTOES, 0); return 1; }
    if (foco == n && ok && rodapeCol == 1) { if (!e->key.repeat) atIr(AT_TRAZER, 0); return 1; }
    if (n == 0 && k == SDLK_RIGHT) { rodapeCol = 0; return 1; }      // vazio: o acento vem primeiro
    if (n == 0 && k == SDLK_LEFT && rodapeCol == 0) { rodapeCol = 1; return 1; }
    if (n == 0 && k == SDLK_LEFT) { sair = 1; return 1; }
    return 0;
  }
  if (ok) { if (!e->key.repeat) atOk(); return 1; }
  if (atM == AT_TRAZER) {
    if (volta || k == SDLK_LEFT) atIr(AT_LISTA, 0);
    else if (k == SDLK_UP && atF > 0) atF--;
    else if (k == SDLK_DOWN && atF < 2) atF++;
    return 1;
  }
  nb = atM == AT_BOTOES ? atBotoes(foco, id) : atM == AT_QR ? 1 : atFonteBotoes();
  if (volta || (k == SDLK_LEFT && atF == 0)) {
    if (atM == AT_AIOM || atM == AT_STREMIO) atFonteLargar(importarfluxo_estado() == IMPF_OK ? AT_LISTA : AT_TRAZER);
    else atIr(AT_LISTA, 0);
  } else if (k == SDLK_LEFT) atF--;
  else if (k == SDLK_RIGHT && atF + 1 < nb) atF++;
  else if (atM == AT_BOTOES && (k == SDLK_UP || k == SDLK_DOWN)) {   // a lista continua valendo
    int novo = foco + (k == SDLK_DOWN ? 1 : -1);
    if (novo >= 0 && novo < n) { foco = novo; atF = 0; }
  }
  return 1;
}
static void atPontBotao(int i, int m) { if (atM != m && m == AT_BOTOES) atM = m; if (atM == m && atF != i) atF = i; atSujo = 1; }
static void atPontLinha(int i, int b) {   // com o inspetor em uso, a lista so responde quando ele fecha
  if (atM > AT_BOTOES || folhaAberta) return;
  atM = AT_LISTA; addonsui_ponteiro(i, b); atSujo = 1;
}
static void atPontAcao(int i, int b) { (void)b; addonsui_ponteiro(i, 2); atSujo = 1; }

// --- A LISTA ---------------------------------------------------------------------------
static void atMontarLista(void) {
  int n = clampAddons(), i, i0 = foco - 12, i1 = foco + 13, dono = folhaAberta || atM == AT_BOTOES || atM == AT_QR, base = foco < n ? foco : n;
  char sub[160], t[96];
  TfCena *c = tfMontar(&atL, 1, n == 0, atL.cx.w, "", 0);
  float y;
  spTitulo(c, i18n("Gerenciar add-ons"));
  if (n == 0) {
    int f0 = atM == AT_LISTA, m;
    float x = SP_X;
    tfRet(c, (GfxRect){ SP_X, 118, 72, 72 }, 36, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP);
    tfIcone(c, "aj_puzzle", SP_X + 36, 154, 32, NV_C_GLASS_FG_88);
    tfTexto(c, TXT_VOD_28B, i18n("Nenhum add-on nesta conta"), SP_X, 223, c->w - 72, NV_C_GLASS_FG, TF_ESQ);
    m = tfBloco(c, TXT_VOD_21R, i18n("Add-ons trazem catálogos, fontes e legendas. Traga os da conta Nuvio ou importe de outra conta pelo celular."), SP_X, 270, c->w - 88, 29.4f, NV_C_GLASS_FG_66, 4);
    y = 272 + 29.4f * (float)m;
    x += spBotao(c, x, y, i18n("Conectar ou importar"), "aj_link", f0 && rodapeCol == 1, 1, atPontLinha, 0, 1) + 12;
    spBotao(c, x, y, i18n(sync_manual_addons_rodando() ? "Sincronizando…" : "Sincronizar add-ons"), "aj_refresh-cw", f0 && rodapeCol == 0, 1, atPontLinha, 0, 0);
    tfPainelPronto(&atL, y + 80);
    return;
  }
  if (i0 < 0) i0 = 0;
  if (i1 > n) i1 = n;
  tfRolaIni(c, 84, atL.cx.h - 16);
  for (i = i0; i < i1; i++) {
    int aio = aioui_detectar(i), quar = addons_isolado_s(i) > 0, tom = 0, lento;
    if (quar) { atQuarentena(i, sub, sizeof sub); tom = 2; }
    else if (!addons_ativo(i)) snprintf(sub, sizeof sub, "%s", i18n("Desligado"));
    else if ((lento = atRitmo(i, sub, sizeof sub)) == 1) tom = 1;
    else if (lento < 0) atTipo(i, sub, sizeof sub);
    if (!quar && addonsui_addon_ao_vivo(i)) { snprintf(t, sizeof t, " · %s", i18n("Isento VOD")); snprintf(sub + strlen(sub), sizeof sub - strlen(sub), "%s", t); }
    spLinha(c, SP_LIN_Y + SP_LIN_P * (float)i, addons_nome(i), sub, NULL, "aj_puzzle", aio ? atMarca : NULL,
            i != base ? 0 : dono ? 2 : 1, !addons_ativo(i), tom, 1, atPontLinha, i);
  }
  y = SP_LIN_Y + SP_LIN_P * (float)n + 16;
  if (i1 == n) {
    float x = 19;
    int f = foco == n && atM == AT_LISTA && !folhaAberta;
    x += spBotao(c, x, y, i18n(sync_manual_addons_rodando() ? "Sincronizando…" : "Sincronizar add-ons"), "aj_refresh-cw", f && rodapeCol == 0, 1, atPontLinha, n, 0) + 8;
    spBotao(c, x, y, i18n("Conectar ou importar"), "aj_link", (f && rodapeCol == 1), 1, atPontLinha, n, 1);
  }
  tfRolaFim(c, y + 72 - 84);
  tfPainelPronto(&atL, atL.cx.h);
}

// --- O INSPETOR --------------------------------------------------------------------------
static void atResumo(TfCena *c, int a) {
  char d[320], s[200], q[120], r[64];
  int aio = aioui_detectar(a), quar = addons_isolado_s(a) > 0, id[3], n = atBotoes(a, id), i, vivo = addonsui_addon_ao_vivo(a);
  float y, x = SP_X;
  atQuarentena(a, q, sizeof q);
  if (quar) snprintf(d, sizeof d, "%s", i18n("O Sense pôs este add-on em quarentena porque ele não respondeu. Enquanto isso, a busca de fontes pula este add-on."));
  else snprintf(d, sizeof d, "%s", i18n(aio ? "Fontes de vídeo de vários provedores num add-on só. Abrir o painel dele muda a configuração na conta."
                                          : "Pressione OK para abrir as ações deste add-on: ativar, rota, filtros VOD, QR e saúde."));
  y = spCabeca(c, addons_nome(a), d) + 38;
  for (i = 0; i < n; i++) {
    int lig = addons_ativo(a), f = atM == AT_BOTOES && atF == i;
    const char *rot = id[i] == ATB_PAINEL ? "Abrir o painel" : id[i] == ATB_RETOMAR ? "Retomar" : lig ? "Desativar" : "Ativar";
    const char *ic = id[i] == ATB_PAINEL ? "aj_external-link" : id[i] == ATB_RETOMAR ? "aj_play" : lig ? "aj_circle-slash" : "aj_circle-check";
    x += spBotao(c, x, y, i18n(rot), ic, f, 1, atPontBotao, i, AT_BOTOES) + 12;
  }
  y += 94;
  if (quar) { y = spFato(c, y, i18n("Agora"), q); y = spFato(c, y, i18n("Origem"), i18n("Nuvio Sense, Saúde da TV")); }
  else if (atRitmo(a, r, sizeof r) >= 0) y = spFato(c, y, i18n("Agora"), r);
  snprintf(s, sizeof s, i18n("%d de %d"), a + 1, clampAddons()); y = spFato(c, y, i18n("Ordem"), s);
  atTipo(a, s, sizeof s); y = spFato(c, y, i18n("Tipo"), s);
  y = spFato(c, y, i18n("Nesta TV"), i18n(addons_ativo(a) ? "Ligado" : "Desligado"));
  if (addons_fornece(a, ADD_STREAM) || vivo) y = spFato(c, y, i18n("Filtros VOD"), i18n(vivo ? "Isento" : "Aplicados"));
  atEndereco(a, s, sizeof s); y = spFato(c, y, i18n("Endereço"), s);
  spFato(c, y, i18n("Vale para"), i18n(quar ? "Esta TV, todos os perfis" : "Esta conta"));
}
static void atAcoes(TfCena *c, int a) {
  static const char *const IC[] = { [ADDON_AC_ATIVAR] = NULL, [ADDON_AC_AIO] = "aj_layers", [ADDON_AC_MODO] = "aj_sliders-horizontal",
                                    [ADDON_AC_ISENTAR] = "aj_filter-x", [ADDON_AC_QR] = "aj_qr-code", [ADDON_AC_SAUDE] = "aj_heart-pulse" };
  AddonSheetAcao ac[8];
  int na = addonsui_folha_acoes(ac, 8), i;
  float y = spCabeca(c, addons_nome(a), aioui_detectar(a) ? i18n("Fontes de vídeo de vários provedores num add-on só.") : NULL) + 38;
  if (!aioui_detectar(a)) { char t[96]; atTipo(a, t, sizeof t); tfTexto(c, TXT_VOD_21R, t, SP_X, 87, c->w - 72, NV_C_GLASS_FG_88, TF_ESQ); y = 125; }
  for (i = 0; i < na; i++) {
    int aio = ac[i].id == ADDON_AC_AIO;
    spAcao(c, y + SP_ACAO_P * (float)i, ac[i].titulo, ac[i].apoio, ac[i].id == ADDON_AC_ISENTAR && ac[i].pilula == 1 ? i18n("Ligado") : NULL,
           IC[ac[i].id] ? IC[ac[i].id] : ac[i].icone, aio ? atMarca : NULL, i == folhaFoco, ac[i].chevron, atPontAcao, i, 0);
  }
}
// O bloco do QR: a placa e a coluna ao lado. `l` = legenda, estado, apoio, endereco.
static float atQrBloco(TfCena *c, float y, const char *url, int vencido, unsigned ponto, const char *l1, const char *l2, const char *l3, const char *l4) {
  float x = 234, yc = y + (l4 ? 44 : l3 && l3[0] ? 58 : 73);
  if (vencido) {
    tfRet(c, (GfxRect){ SP_X, y, 176, 176 }, 16, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP);
    tfIcone(c, "aj_timer-off", SP_X + 88, y + 88, 64, NV_C_GLASS_FG_66);
  } else tfQr(c, url, SP_X, y, 176, 1);
  tfTexto(c, TXT_VOD_16M, l1, x, yc, c->w - x - SP_X, NV_C_GLASS_FG_66, TF_ESQ);
  tfPonto(c, x + 5, yc + 30, ponto);
  tfTexto(c, TXT_VOD_22M, l2, x + 18, yc + 30, c->w - x - 18 - SP_X, NV_C_GLASS_FG, TF_ESQ);
  if (l3) tfTexto(c, TXT_VOD_16M, l3, x, yc + 62, c->w - x - SP_X, NV_C_GLASS_FG_66, TF_ESQ);
  if (l4) tfTexto(c, TXT_VOD_16M, l4, x, yc + 89, c->w - x - SP_X, NV_C_GLASS_FG_88, TF_ESQ);
  return y + 200;
}
static void atConfigurar(TfCena *c) {
  char d[320], e[160], h[128];
  float y;
  snprintf(d, sizeof d, "%s %s", i18n("Abre a página de configuração deste add-on no celular."), i18n("A configuração fica na conta do add-on."));
  y = spCabeca(c, i18n("Configurar via QR"), d) + 38;
  atEndereco(folhaAddon, h, sizeof h);
  snprintf(h + strlen(h), sizeof h - strlen(h), "/configure");
  snprintf(e, sizeof e, i18n("Ou abra no navegador: %s"), h);
  y = atQrBloco(c, y, atUrl, 0, NV_C_GLASS_FG_66, i18n("Configurador público do add-on · fora do Nuvio"), i18n("QR do configurador aberto"), i18n("Endereço público · não expira"), e);
  spBotao(c, SP_X, y, i18n("Fechar QR"), "aj_x", 1, 1, atPontBotao, 0, AT_QR);
  y = spFato(c, y + 94, i18n("Agora"), i18n("QR do configurador"));
  spFato(c, y, i18n("Vale para"), i18n("Esta conta"));
}
static void atTrazer(TfCena *c) {
  static const struct { const char *t, *s, *ic; } L[3] = {
    { "Abrir Hub AIOStreams", "Configuração, instâncias, diagnóstico e histórico deste add-on.", NULL },
    { "AIOManager", "Sua configuração de AIOStreams e AIOMetadata, já pronta", "aj_layers" },
    { "Conta Stremio", "Add-ons na mesma ordem, biblioteca e Continuar assistindo", "aj_user" },
  };
  float y = spCabeca(c, i18n("Conectar ou importar sua configuração"), i18n("Traga add-ons de outra conta ou configure o AIOStreams pelo Hub.")) + 38;
  int i;
  for (i = 0; i < 3; i++) spAcao(c, y + SP_ACAO_P * (float)i, i18n(L[i].t), i18n(L[i].s), NULL, L[i].ic, i ? NULL : atMarca, atF == i, 1, atPontBotao, i, AT_TRAZER);
}
static void atFonte(TfCena *c) {
  int st = atM == AT_STREMIO, venceu = atAiomVencido(), resta = celular_restante_s(), semRede = !st && !celb_disponivel();
  ImpfEstado e = importarfluxo_estado();
  char d[360], t[200], v[120], cap[160], q[48];
  const char *agora, *entra = i18n(st ? "Add-ons, biblioteca e Continuar assistindo" : "Só os add-ons"), *cod = importarfluxo_codigo(), *b1 = NULL, *ic1 = NULL;
  float y, x = SP_X;
  if (st) snprintf(d, sizeof d, "%s", i18n("Entre com a sua conta Stremio pelo celular. Os add-ons e a biblioteca vêm para cá."));
  else snprintf(d, sizeof d, "%s %s.", i18n("Cole no celular o link de exportação do AIOManager."), i18n("Sua configuração de AIOStreams e AIOMetadata, já pronta"));
  y = spCabeca(c, i18n(st ? "Conta Stremio" : "Link do AIOManager"), d) + 38;
  if (e == IMPF_ESPERA && !st) {
    snprintf(cap, sizeof cap, venceu ? "%s" : "%s · %s", i18n("Página do Nuvio no celular"), i18n("recebe a exportação do AIOManager"));
    if (resta > 60) snprintf(v, sizeof v, i18n("Vale por mais %d min"), (resta + 59) / 60); else snprintf(v, sizeof v, i18n("Vale por mais %d s"), resta > 0 ? resta : 0);
    agora = i18n(venceu ? "Expirado" : "Aguardando o link do AIOManager");
    if (celular_url()[0] && !venceu) snprintf(atUrl, sizeof atUrl, "%s", celular_url());
    y = atQrBloco(c, y, atUrl, venceu, venceu ? NV_C_PRESSURE_CRIT : NV_C_PRESSURE_WARN, cap, venceu ? i18n("O endereço expirou.") : agora, venceu ? NULL : v, NULL);
    b1 = venceu ? "Gerar outro" : "Fechar QR"; ic1 = venceu ? "aj_refresh-cw" : "aj_x";
  } else if (e == IMPF_ESPERA && cod[0]) {
    if (strlen(cod) == 6) snprintf(q, sizeof q, "%.3s %.3s", cod, cod + 3); else snprintf(q, sizeof q, "%s", cod);
    snprintf(cap, sizeof cap, "%s: %s", i18n("ou digite no endereço"), importarfluxo_link());
    agora = i18n("Aguardando aprovação");
    tfQr(c, importarfluxo_link(), SP_X, y, 176, 1);
    tfTexto(c, TXT_VOD_16M, i18n("Aponte a câmera do celular e entre na sua conta lá."), 234, y + 34, c->w - 270, NV_C_GLASS_FG_66, TF_ESQ);
    tfTexto(c, TXT_VOD_40B, q, 234, y + 78, c->w - 270, NV_C_GLASS_FG, TF_ESQ);
    tfPonto(c, 239, y + 122, NV_C_PRESSURE_WARN);
    tfTexto(c, TXT_VOD_16M, i18n("Esperando o celular · código vale 10 min"), 252, y + 122, c->w - 288, NV_C_GLASS_FG_88, TF_ESQ);
    tfTexto(c, TXT_VOD_16M, cap, 234, y + 149, c->w - 270, NV_C_GLASS_FG_66, TF_ESQ);
    y += 200;
    b1 = "Cancelar";
  } else {
    const char *kick = i18n(st ? "Conta Stremio" : "Página do Nuvio no celular"), *tit;
    unsigned ponto = e == IMPF_ERRO ? NV_C_PRESSURE_CRIT : e == IMPF_OK ? NV_C_PRESSURE_OK : NV_C_PRESSURE_WARN;
    if (e == IMPF_OK) {
      int ad = importarfluxo_addons(), sv = importarfluxo_titulos();
      if (st) snprintf(t, sizeof t, i18n(ad == 1 ? (sv == 1 ? "Entrou %d add-on e %d salvo." : "Entrou %d add-on e %d salvos.") : (sv == 1 ? "Entraram %d add-ons e %d salvo." : "Entraram %d add-ons e %d salvos.")), ad, sv);
      else snprintf(t, sizeof t, i18n(ad == 1 ? "Entrou %d add-on." : "Entraram %d add-ons."), ad);
      tit = t; agora = i18n("Pronto"); snprintf(v, sizeof v, "%s", i18n("Concluir volta a Gerenciar add-ons")); b1 = "Concluir"; ic1 = "aj_check";
    } else if (e == IMPF_ERRO) {
      tit = i18n("Não deu certo com esta."); agora = i18n("Não importado");
      snprintf(v, sizeof v, "%s", i18n(semRede ? "Sem rede local. Conecte a TV ao Wi-Fi e aperte OK." : "Nada mudou nos seus add-ons")); b1 = "Tentar de novo"; ic1 = "aj_refresh-cw";
    } else if (st && !cod[0]) { tit = i18n("Pedindo o código…"); agora = tit; snprintf(v, sizeof v, "stremio.com"); b1 = "Cancelar"; }
    else {
      tit = i18n(st ? "Importando os add-ons e a biblioteca" : "Importando os add-ons do AIOManager"); agora = i18n("Importando…"); ponto = NV_C_PRESSURE_OK;
      snprintf(v, sizeof v, "%s", i18n(st ? "Conta aprovada · ao concluir, volta a Gerenciar add-ons" : "Link recebido · ao concluir, volta a Gerenciar add-ons")); b1 = "Cancelar";
    }
    tfTexto(c, TXT_VOD_16M, kick, SP_X, y + 10, c->w - 72, NV_C_GLASS_FG_66, TF_ESQ);
    tfTexto(c, TXT_VOD_28B, tit, SP_X, y + 46, c->w - 72, NV_C_GLASS_FG, TF_ESQ);
    tfPonto(c, SP_X + 5, y + 83, ponto);
    tfTexto(c, TXT_VOD_16M, v, SP_X + 20, y + 83, c->w - 92, NV_C_GLASS_FG_88, TF_ESQ);
    y += 116;
  }
  x += spBotao(c, x, y, i18n(b1), ic1, atF == 0, 1, atPontBotao, 0, atM) + 12;
  if (atFonteBotoes() == 2) spBotao(c, x, y, i18n("Cancelar"), NULL, atF == 1, 1, atPontBotao, 1, atM);
  y = spFato(c, y + 94, i18n("Agora"), agora);
  spFato(c, y, i18n("O que entra"), entra);
}
static void atMontarInsp(void) {
  int n = clampAddons(), col = rodapeCol;
  int et = atM > AT_BOTOES ? 1000 + atM * 10 + (atM >= AT_AIOM ? (int)importarfluxo_estado() + (atAiomVencido() ? 5 : 0) : 0) : folhaAberta ? 500 + folhaAddon : foco < n ? foco : 900 + col;
  TfCena *c = tfMontar(&atI, 2, et, atI.cx.w, "", 0);
  if (atM == AT_QR) atConfigurar(c);
  else if (atM == AT_TRAZER) atTrazer(c);
  else if (atM == AT_AIOM || atM == AT_STREMIO) atFonte(c);
  else if (folhaAberta) atAcoes(c, folhaAddon);
  else if (foco < n) atResumo(c, foco);
  else {
    char s[64];
    float y;
    if (col == 0) y = spCabeca(c, i18n("Sincronizar add-ons"), i18n(!sessao_logada() ? "Entre na conta Nuvio para sincronizar os addons." : sync_manual_addons_rodando() ? "Sincronizando…"
                                                                  : "Busca agora os addons da sua conta, sem esperar a volta automática."));
    else y = spCabeca(c, i18n("Conectar ou importar"), i18n("Traga add-ons de outra conta ou configure o AIOStreams pelo Hub."));
    if (n) snprintf(s, sizeof s, "%s: %d", i18n("Add-ons"), n); else snprintf(s, sizeof s, "%s", i18n("Nenhum add-on"));
    y = spFato(c, y + 52, i18n("Agora"), s);
    spFato(c, y, i18n("Vale para"), i18n("Esta conta"));
  }
  tfPainelPronto(&atI, atI.cx.h);
}

// --- O QUADRO -----------------------------------------------------------------------------
static void atAtualizar(float dt) {
  if (atM == AT_AIOM || atM == AT_STREMIO) {
    importarfluxo_passo();
    if (importarfluxo_estado() == IMPF_PARADO) atIr(AT_TRAZER, atM == AT_STREMIO ? 2 : 1);   // o Voltar do QR hospedado e do celbotao
    else if (atF >= atFonteBotoes()) atF = 0;
  }
  if (atM == AT_BOTOES && foco >= clampAddons()) atIr(AT_LISTA, 0);
  tfPainelAtualizar(&atL, dt); tfPainelAtualizar(&atI, dt);
}
static void atDesenhar(void) {
  const char *cam[4];
  float ant = gfx_escala();
  GfxRect l, i;
  unsigned v = (unsigned)(foco + rodapeCol * 131 + atM * 1009 + atF * 7919 + folhaAberta * 20011 + folhaFoco * 30011 + clampAddons() * 40009) + (unsigned)importarfluxo_estado() * 50021u + (unsigned)atAiomVencido() * 60013u;
  gfx_escala_sair(ajustes_tamanho_ajustes());
  cam[0] = i18n("Ajustes"); cam[1] = NULL; cam[2] = i18n("Add-ons"); cam[3] = i18n("Gerenciar add-ons");
  ajustes_subpag_moldura(0, cam, 4, &l, &i);
  if (atL.cx.w != l.w || atL.cx.h != l.h || atI.cx.w != i.w) { atL.cx = l; atI.cx = i; atSujo = 1; }
  if (atSujo || v != atVi || ++atQuadro % (ponteiro_ativo() ? 6 : 30) == 0) { atSujo = 0; atVi = v; atMontarLista(); atMontarInsp(); }
  tfPainelDesenhar(&atL, l, 1, 1);
  tfPainelDesenhar(&atI, i, 1, 1);
  gfx_escala_sair(ant);
}
