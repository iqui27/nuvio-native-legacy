// AJUSTES · RODADA 2: OS AJUSTES TRAVADOS (mW9XL, e7JuJf). Perfil infantil com PIN: a pagina
// inteira e a pergunta, e nada dos Ajustes aparece atras. Quem confere e ajustes_ux_perfil.inc,
// o mesmo da folha; aqui so ha o teclado de numeros.
static void afAvatar(GfxRect r, int i, float a);   // ajustes_folha.inc
static float psTexto(TxtEstilo e, const char *s, float x, float y, float w, float lh, float a, int linhas);
static struct { char pin[ADMIN_PIN_MAX + 1]; int n, foco, erro, espera; float mola[13], v[13]; } AJP;
static int lkAtiva(void) { return pfTela == PF_BLOQUEIO && r2Ativo(); }
// O PIN do perfil nesta TV tem sempre 4 numeros: entra sozinho. O da conta e o de
// administrador vao de 4 a 8: ai ha o botao Concluir.
static int lkQuatro(void) { return admin_perfil_pin_definido(perfis_ativo()); }
enum { LK_VOLTAR = 9, LK_ZERO, LK_APAGAR, LK_CONCLUIR };
static void lkLimpar(void) { memset(AJP.pin, 0, sizeof AJP.pin); AJP.n = 0; }
static void lkEnviar(void) {
  char p[ADMIN_PIN_MAX + 1];
  if (AJP.n < ADMIN_PIN_MIN || AJP.espera) return;
  memcpy(p, AJP.pin, sizeof p); lkLimpar();
  AJP.erro = 0;
  pfSemTeclado = 1;
  pfExigirAdmin(PA_DESBLOQ, perfis_ativo());   // escolhe qual PIN vale; sem nenhum, avisa
  pfSemTeclado = 0;
  if (pfPend == PA_DESBLOQ) { AJP.espera = 1; pfDigitado(p); }
  memset(p, 0, sizeof p);
}
static void lkTecla(int i) {
  if (AJP.espera) return;
  if (i == LK_VOLTAR) { lkLimpar(); sair = 1; return; }
  if (i == LK_APAGAR) { if (AJP.n) AJP.pin[--AJP.n] = 0; AJP.erro = 0; return; }
  if (i == LK_CONCLUIR) { lkEnviar(); return; }
  if (AJP.n >= (lkQuatro() ? 4 : ADMIN_PIN_MAX)) return;
  AJP.erro = 0;
  AJP.pin[AJP.n++] = (char)('0' + (i == LK_ZERO ? 0 : i + 1)); AJP.pin[AJP.n] = 0;
  if (lkQuatro() && AJP.n == 4) lkEnviar();
}
static void lkEvento(SDL_Keycode k) {
  int f = AJP.foco;
  if (uxVoltar(k)) { lkTecla(k == SDLK_BACKSPACE && AJP.n ? LK_APAGAR : LK_VOLTAR); return; }
  if (k >= SDLK_0 && k <= SDLK_9) { lkTecla(k == SDLK_0 ? LK_ZERO : (int)(k - SDLK_1)); return; }
  if (k >= SDLK_KP_1 && k <= SDLK_KP_9) { lkTecla((int)(k - SDLK_KP_1)); return; }
  if (k == SDLK_KP_0) { lkTecla(LK_ZERO); return; }
  if (uxOk(k)) { lkTecla(f); return; }
  if (f == LK_CONCLUIR) { if (k == SDLK_UP) AJP.foco = LK_ZERO; return; }
  if (k == SDLK_LEFT && f % 3) AJP.foco--;
  else if (k == SDLK_RIGHT && f % 3 < 2) AJP.foco++;
  else if (k == SDLK_UP && f > 2) AJP.foco -= 3;
  else if (k == SDLK_DOWN) { if (f < 9) AJP.foco += 3; else if (!lkQuatro()) AJP.foco = LK_CONCLUIR; }
}
static void lkPontFoco(int i, int b) { (void)b; AJP.foco = i; }
static void lkPontTecla(int i, int b) { (void)b; AJP.foco = i; lkTecla(i); }
static void lkAtualizar(float dt, int red) {
  int i;
  if (!lkAtiva()) { if (AJP.n || AJP.erro || AJP.espera) lkLimpar(); AJP.foco = AJP.erro = AJP.espera = 0; return; }
  if (AJP.espera && pfPend == PA_NADA && !atomic_load(&admEstado)) { AJP.espera = 0; AJP.erro = 1; AJP.foco = 0; }   // ainda travado: nao era este
  if (lkQuatro() && AJP.foco == LK_CONCLUIR) AJP.foco = 0;
  for (i = 0; i < 13; i++) { float a = i == AJP.foco; if (red) { AJP.mola[i] = a; AJP.v[i] = 0; } else AJP.mola[i] = anim_mola2(&AJP.v[i], AJP.mola[i], a, dt, NV_MOTION_AJ_FOCO_W); }
}
static void lkDesenhar(void) {
  static const char *const IC[] = { "aj_arrow-left", NULL, "aj_delete" };
  float x = NV_VTELA_W * 0.2028f, y = NV_VTELA_H * 0.3287f, w = 540.0f, kx = NV_VTELA_W * 0.5722f, ky = NV_VTELA_H * 0.395f, h, tx;
  int i, n = lkQuatro() ? 12 : 13, k, np = lkQuatro() ? 4 : AJP.n > 4 ? AJP.n : 4;
  char s[240];
  TxtLinha l;
  ajFundo();
  for (i = 0; i < perfis_n(); i++) { const ContaPerfil *p = perfis_item(i); if (p && p->indice == perfis_ativo()) { afAvatar((GfxRect){ x, y, 132.0f, 132.0f }, i, 1); break; } }
  l = ajTxtC(TXT_VOD_52B, "Ajustes travados", w); txt_desenhar(l, x, y + 180.0f - l.h * 0.5f);
  snprintf(s, sizeof s, i18n("Peça a quem cuida do perfil %s para digitar o PIN."), pfNome(perfis_ativo()));
  h = psTexto(TXT_AJ_TEXTO, s, x, y + 226.0f, w, 32.0f, 0.86f, 3);
  ajIcone("aj_lock-open", x, y + 246.0f + h, 22.0f, 0.72f);
  psTexto(TXT_AJ_SUB, i18n("Depois do PIN, os Ajustes ficam abertos até você sair deles."), x + 34.0f, y + 244.0f + h, w - 34.0f, 28.0f, 0.78f, 3);
  tx = kx + 216.0f;
  for (i = 0; i < np; i++) gfx_cor((GfxRect){ tx - (float)np * 26.0f + 52.0f * (float)i + 11.0f, ky - 113.0f, 30.0f, 30.0f }, 0.5f, 1, 1, 1, i < AJP.n ? 1.0f : 0.24f);
  { const char *t = AJP.espera ? "Conferindo…" : AJP.erro ? "PIN incorreto. Tente de novo." : lkQuatro() ? "Digite os 4 números" : "Digite o PIN";
    if (AJP.erro) l = txt_linha_bruta(AJ_TEXTO(TXT_AJ_TEXTO), i18n(t), GFX_TOK_BYTES(NV_C_PRESSURE_CRIT), 255); else l = ajTxt(TXT_AJ_TEXTO, t);
    txt_desenhar_alpha(l, tx - l.w * 0.5f, ky - 42.0f - l.h * 0.5f, AJP.erro ? 1 : 0.86f); }
  for (i = 0; i < n; i++) {
    float f = AJP.mola[i], a = AJP.espera ? 0.4f : 1.0f;
    GfxRect r = i == LK_CONCLUIR ? (GfxRect){ kx, ky + 352.0f, 432.0f, 76.0f } : (GfxRect){ kx + 148.0f * (float)(i % 3), ky + 88.0f * (float)(i / 3), 136.0f, 76.0f };
    int claro = f > 0.5f;
    if (i == LK_CONCLUIR && AJP.n < ADMIN_PIN_MIN) a *= 0.45f;
    r.x -= 3.0f * f; r.y -= 2.0f * f; r.w += 6.0f * f; r.h += 4.0f * f;
    gfx_cor(r, 18.0f / r.h, 1, 1, 1, 0.08f * (1.0f - f) * a);
    if (f > 0.01f) foco_papel(r, 18, f * a);
    k = i - 9;
    if (i >= 9 && i < 12 && IC[k]) gfx_icone((GfxRect){ r.x + r.w * 0.5f - 13.0f, r.y + r.h * 0.5f - 13.0f, 26.0f, 26.0f }, IC[k], GFX_TOK_RGB(claro ? foco_tinta() : NV_C_GLASS_FG), a);
    else {
      snprintf(s, sizeof s, "%d", i == LK_ZERO ? 0 : i + 1);
      { const char *t = i == LK_CONCLUIR ? i18n("Concluir") : s;
        l = claro ? txt_linha_bruta(AJ_TEXTO(TXT_AJ_TIT28), t, GFX_TOK_BYTES(foco_tinta()), 255) : txt_linha_bruta(AJ_TEXTO(TXT_AJ_TIT28), t, AJ_TX); }
      txt_desenhar_alpha(l, r.x + (r.w - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f, a);
    }
    ponteiro_alvo(r.x, r.y, r.w, r.h, lkPontFoco, lkPontTecla, i, 0);
  }
}
