// Fluxo 07 · PASSAR NA FRENTE? (pranchas NYXd4 e pD7ob). Incluido por
// src/travaui.c. A pergunta cresce da Ilha, no canto do relogio, com o rosto
// de quem esta esperando. O relogio nao se mexe.
static float espAltura(void) {
  static int n = 3;
  if (tela == TU_ESPERA) n = nAcoes();
  return 236.f + 74.f * (float)n;
}

static float botaoPergunta(GfxRect r, const char *rot, const char *ico, float f, float a) {
  float k = 1.f + .02f * f, red, green, blue;
  int cresce = f > .002f && !gfx_transformado();
  if (cresce) gfx_transformar(r.x + r.w * .5f, r.y + r.h * .5f, k, 0, 0);
  if (f < 1.f) tuCorTok(r, 22 / r.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1.f - f));
  if (f > .005f) { acentoRGB(&red, &green, &blue); gfx_cor(r, 22 / r.h, red, green, blue, fmaxf(a, f) * f); }
  unsigned tinta = tuMisturaTok(NV_C_GLASS_FG, plrui_tinta() > 127 ? NV_C_GLASS_FG : NV_C_GLASS_TINTA, plrui_tinta_f(f));
  a = fmaxf(a, f);
  if (ico) gfx_icone((GfxRect){ r.x + 26, r.y + 20, 24, 24 }, ico, GFX_TOK_RGB(tinta), a);
  linhaTrava(f > .5f ? TU_TXT_T22B : TU_TXT_BODY_L, rot, r.x + 66, r.y + r.h * .5f, r.w - 92, tinta, a);
  if (cresce) gfx_sem_transformar();
  return r.w;
}

static void espFrases(char *cab, size_t tc, char *sub, size_t ts) {
  const Trava *tv = trava_por_id(idTrava);
  int eu = tv ? trava_membro_do_perfil(tv, trava_perfil_ativo()) : -1;
  char nomes[192], ep[32];
  int lic = espTemAmigo ? licencaStatusEsp() : espPedeLicenca ? estadoVisualLicenca(tv, eu) : 0;
  nomesListaPerfis(espQuem, espN, nomes, sizeof nomes);
  trava_ep_texto(espT, espE, ep, sizeof ep);
  if (!nomes[0]) snprintf(cab, tc, "%s", titulo);
  else snprintf(cab, tc, i18n(espN > 1 ? "%s esperam pelo %s" : "%s espera pelo %s"), nomes, ep);
  if (lic == 1) snprintf(sub, ts, "%s", espComPin ? i18n("Licença concedida · confirme o PIN para assistir.") : i18n("Licença concedida · você pode assistir agora."));
  else if (lic == -1 || licPedidaEsp) snprintf(sub, ts, "%s", i18n("Pedido de licença enviado · aguarde a resposta na ilha (ou 10 min)."));
  else if (espFeedback[0]) snprintf(sub, ts, "%s", espFeedback);
  else if (espComPin && !espPedeLicenca && !espTemAmigo) {
    int com[TRAVA_MEMBROS], nc = membrosComPin(com, TRAVA_MEMBROS);
    char pin[256];
    rotuloPin(com, nc, pin, sizeof pin);
    snprintf(sub, ts, "%s · %s", i18n("Vocês combinaram de ver juntos."), pin);
  } else snprintf(sub, ts, "%s", i18n("Vocês combinaram de ver juntos."));
}

static void desenhaEspera(const EspVis *v) {
  GfxRect s = espRect(v->p);
  float c = v->cont, x = TU_ESP_X + 36, w = TU_ESP_W - 72, y = TU_ESP_Y;
  int interativo = tela == TU_ESPERA && !esp.fechando && esp.mFeito && !folhaSaindo;
  int temFoco = travaui_foco_espera(), n = nAcoes();
  if (interativo) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptrFechar, 0, 0);
    ponteiro_alvo(s.x, s.y, s.w, s.h, NULL, NULL, 0, 0);
  }
  material(s, espRaio(v->p), v->sup, v->mat);
  relogioEspera(v);
  if (c <= .002f && !temFoco) return;
  gfx_recorte(s.x, s.y, s.w, s.h);
  if (c > .002f) {
    char cab[384], sub[512];
    espFrases(cab, sizeof cab, sub, sizeof sub);
    float dx = 0;
    for (int i = 0; i < espN && i < 3; i++, dx += 46) rostoPerfil((GfxRect){ x + dx, y + 84, 64, 64 }, espQuem[i], c);
    dx = espN ? dx + 42 : 0;
    linhaTrava(TU_TXT_TITLE, cab, x + dx, y + 100, w - dx, NV_C_GLASS_FG, c);
    txt_bloco_corta(TU_TXT_BODY, sub, GFX_TOK_BYTES(NV_C_GLASS_FG), x + dx, y + 122, w - dx, 26, .8f * c, 2);
  }
  // No marco o foco ja nasce aceso; depois acende e apaga no lugar.
  static char dono;
  static int tinhaFoco;
  float mola = tinhaFoco ? (float)NV_MOTION_FOCUS_K : 0.f;
  tinhaFoco = temFoco;
  for (int i = 0; i < n; i++) {
    GfxRect r = { x, y + 200 + 74.f * (float)i, w, TU_ESP_BTN_H };
    botaoPergunta(r, rotuloAcao(i), iconeAcao(i), foco_vivo_k(&dono, i, temFoco && linha == R_ACOES && coluna == i, mola), c);
    if (interativo) ponteiro_alvo(r.x, r.y, r.w, r.h, ptrModalAlvo, NULL, R_ACOES, i);
  }
  gfx_sem_recorte();
}

static void ptrPinSemRede(int i, int b) { (void)b; if (pinEstado == PIN_SEM_REDE) pinTecla = i; }
static void ptrPinSemRedeOk(int i, int b) { ptrPinSemRede(i, b); if (pinEstado == PIN_SEM_REDE) eventoPin(SDLK_RETURN); }

// O PIN de outra pessoa so se confere pela internet. A tela diz isso e oferece
// o que da para fazer.
static void pinSemRede(float a) {
  static const char *const ROT[] = { "Tentar de novo", "Ver outra coisa" }, *const ICO[] = { "aj_rotate-cw", "aj_shuffle" };
  static const char dono;
  int com[TRAVA_MEMBROS], nc = membrosComPin(com, TRAVA_MEMBROS);
  char cab[256];
  GfxRect r = { 460, 200, 1000, 520 };
  if (a > .5f && !folhaSaindo) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptrFechar, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }
  if (!folhaMorfa) { gfx_sombra_caixa_sob(r, 36, 0, 24, 60, NV_C_FLOW00_SHADOW, a); tuCorTok(r, 36 / r.h, NV_C_GLASS_SOLID, a); }
  if (nc) rostoPerfil((GfxRect){ 885, 248, 150, 150 }, com[0], a);
  if (nc) snprintf(cab, sizeof cab, i18n("Não deu para conferir o PIN de %s"), nomeDoPerfil(com[0]));
  else snprintf(cab, sizeof cab, "%s", i18n("Sem conexão para conferir o PIN."));
  TxtLinha l = txt_linha_corta(TU_TXT_DISPLAY, cab, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, r.w - 80);
  txt_desenhar_alpha(l, 960 - l.w * .5f, 428, a);
  txt_bloco_centro_bruto(TXT_VOD_23M, i18n("O PIN fica guardado na conta e esta TV está sem internet. Nada se perdeu."), GFX_TOK_BYTES(NV_C_GLASS_FG), 580, 492, 760, 34, .8f * a, 3);
  float w[2], x;
  for (int i = 0; i < 2; i++) { TxtLinha n = txt_linha(TU_TXT_T22B, i18n(ROT[i]), 255, 255, 255, 255); w[i] = n.w + 110; }
  x = 960 - (w[0] + w[1] + 14) * .5f;
  for (int i = 0; i < 2; i++) {
    float bw = acaoTrava(x, 612, 500, i18n(ROT[i]), ICO[i], 0, foco_vivo(&dono, i, (pinTecla == 1) == i), a);
    if (a > .5f && !folhaSaindo) ponteiro_alvo(x, 612, bw, TU_BOTAO_H, ptrPinSemRede, ptrPinSemRedeOk, i, 0);
    x += bw + 14;
  }
}
