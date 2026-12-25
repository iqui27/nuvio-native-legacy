// O TECLADO NA FOLHA DA TV (pranchas I-32 a I-45 do Fluxo 08): campo, dica, dez
// colunas de 82, a fileira de camadas e atalhos, apagar/limpar/mostrar/Concluir
// e o celular embaixo. Os Ajustes pedem este modo por teclado_apresentacao
// (TECLADO_FOLHA_TV) e desenham a cena que teclado_folha_montar devolve; as teclas
// digitadas, os limites, a senha e o que chega do celular sao os de teclado.c.
#define TEF_COLS   10
#define TEF_TECLA  82.0f
#define TEF_VAO    12.0f
static float teFolhaY0(void) { return dicaAtual[0] || st_aviso()[0] || celRecebido ? 207.0f : 168.0f; }

static void teMontarFolha(int email) {
  const char *a = alfa(), *p;
  char let[27], dig[11], sim[64];
  int nl = 0, nd = 0, ns = 0, espaco = 0, alta = 0, baixa = 0, url, f0, f1 = 0, sobra, rap, teto = TE_FILEIRAS_TV_MAX - 2;
  memset(celula, 0, sizeof celula);
  memset(nCel, 0, sizeof nCel);
  camada = caixa = nTeclasCam = nAtalhos = 0;
  colsTelaMontada = teColsMaxTela();
  nCols = TEF_COLS;
  for (p = a; *p; p++) {
    unsigned char c = (unsigned char)*p;
    if (c == ' ') espaco = 1;
    else if (isalpha(c)) {
      char m = (char)tolower(c);
      if (isupper(c)) alta = 1; else baixa = 1;
      if (nl < 26 && !memchr(let, m, (size_t)nl)) let[nl++] = m;
    } else if (isdigit(c)) { if (nd < 10 && !memchr(dig, c, (size_t)nd)) dig[nd++] = (char)c; }
    else if (ns < (int)sizeof sim && !memchr(sim, c, (size_t)ns)) sim[ns++] = (char)c;
  }
  // Os digitos na ordem da prancha, sem criar o que o campo nao aceita.
  for (int i = 1; i < nd; i++) for (int j = i; j > 0 && dig[j] < dig[j - 1]; j--) { char t = dig[j]; dig[j] = dig[j - 1]; dig[j - 1] = t; }
  url = memchr(sim, ':', (size_t)ns) && memchr(sim, '/', (size_t)ns);
  // Os quatro sinais ao lado do z: os do endereco ou os da conta, se o campo os aceita.
  { const char *pref = url ? ":/.-" : ".,_-";
    int k = 0;
    for (p = pref; *p; p++) { char *q = memchr(sim + k, *p, (size_t)(ns - k)); if (q) { char t = *q; memmove(sim + k + 1, sim + k, (size_t)(q - (sim + k))); sim[k++] = t; } } }
  emCamadas = 1;
  f0 = teEncher(0, 0, dig, nd, teto);
  f0 = teEncher(0, f0, let, nl, teto);
  sobra = f0 > 0 ? nCols - nCel[0][f0 - 1] : 0;
  rap = ns < sobra ? ns : sobra;
  if (rap > 0) { memcpy(celula[0][f0 - 1] + nCel[0][f0 - 1], sim, (size_t)rap); nCel[0][f0 - 1] += rap; }
  if (ns > rap) { f1 = teEncher(1, 0, dig, nd, teto); f1 = teEncher(1, f1, sim, ns, teto); }
  if (alta && baixa) teclaCam[nTeclasCam++] = TE_K_CAIXA;
  if (f1) teclaCam[nTeclasCam++] = TE_K_SINAIS;
  if (email) { teclaCam[nTeclasCam++] = TE_K_COM; teclaCam[nTeclasCam++] = TE_K_GMAIL; teclaCam[nTeclasCam++] = TE_K_HOTMAIL; teclaCam[nTeclasCam++] = TE_K_OUTLOOK; }
  else if (url) { teclaCam[nTeclasCam++] = TE_K_COM; teclaCam[nTeclasCam++] = TE_K_TV; }
  if (espaco) teclaCam[nTeclasCam++] = TE_K_ESPACO;
  if (!nTeclasCam) emCamadas = 0;
  if (f0 < 1) f0 = 1;
  nFileiras = (f0 > f1 ? f0 : f1) + 1 + (emCamadas ? 1 : 0);
}
// --- PIN (P-17 a P-27): o teclado de numeros, quando o campo e senha so de digitos ---
// fileira 0 a 2 = 1 a 9, 3 = 0 e apagar, 4 = Mostrar, Concluir, Cancelar.
static char pinNome[96];
static void (*pinAvatar)(GfxRect, int, float);
static int pinP;
void teclado_folha_dono(const char *nome, void (*avatar)(GfxRect, int, float), int p) {
  snprintf(pinNome, sizeof pinNome, "%s", nome ? nome : ""); pinAvatar = avatar; pinP = p;
}
static int tePin(void) { return folhaTv && ehSenha && !strcmp(alfa(), "0123456789"); }
static int tePinPronto(void) { return n >= 4 || confirmarVazio; }
static void tePinFocar(int f, int c) { if (aberto && (f != 4 || c != 1 || tePinPronto())) { fileira = f; coluna = c; } }
static void tePinEvento(SDL_Keycode k, int repete) {
  if (fileira < 0 || fileira > 4) fileira = coluna = 0;
  if (k == SDLK_UP && fileira > 0) { fileira--; if (fileira == 3 && coluna == 0) coluna = 1; }
  else if (k == SDLK_DOWN && fileira < 4) {
    fileira++;
    if (fileira == 3 && coluna == 0) coluna = 1;
    if (fileira == 4) coluna = tePinPronto() ? 1 : coluna == 2 ? 2 : 0;
  }
  else if (k == SDLK_LEFT && coluna > (fileira == 3)) { coluna--; if (fileira == 4 && coluna == 1 && !tePinPronto()) coluna = 0; }
  else if (k == SDLK_RIGHT && coluna < 2) { coluna++; if (fileira == 4 && coluna == 1 && !tePinPronto()) coluna = 2; }
  else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !repete) {
    if (fileira < 4) {
      if (fileira == 3 && coluna == 2) n = (int)busca_apagar_antes(texto, (size_t)n, &cursorApp);
      else { char d[2] = { (char)(fileira == 3 ? '0' : '1' + fileira * 3 + coluna), 0 };
        if (tePodeInserirTexto(d)) n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, d); }
    }
    else if (coluna == 0) mascarar = !mascarar;
    else if (coluna == 2) fechar(TECLADO_CANCELOU);
    else if (tePinPronto()) fechar(TECLADO_PRONTO);
  }
}
// O FOCO DAS TECLAS (docs/ui-direto/MOVIMENTO.md): cada tecla e cada botao acendem no
// lugar. O foco unico da cena (tfFoco) corria de uma tecla a outra e a letra trocava
// de cor antes de ele chegar.
// SEM RASTRO: a que perde o foco apaga na hora e a nova acende em 50 ms. Com as duas em meio
// tom ao mesmo tempo, correr pelas letras deixava uma fila de teclas acesas para tras.
static float tefVivo(int item, int foco) {
  static int atual = -1;
  static Uint32 desde;
  float k;
  if (!foco) return 0;
  if (item != atual) { atual = item; desde = SDL_GetTicks(); }
  k = (float)(SDL_GetTicks() - desde) / 50.0f;
  if (k >= 1 || ajustes_animacoes_reduzidas()) return 1;
  foco_vivo_mexeu_q = anim_quadro_id;   // ainda acendendo: pede outro quadro
  return 0.5f + 0.5f * k;
}
static void tefLuz(GfxRect r, int p, float a) { tfFocoDesenhar(p & 15, r, (float)(p >> 4), a); }
static void tefApaga(TfCena *c, int desde, float k) { for (; desde < c->n; desde++) c->c[desde].a *= k; }
static void tefFoco(TfCena *c, int tipo, GfxRect r, float raio, float f) {
  int n0 = c->n;
  if (f <= 0) return;
  c->luzPropria = 1;   // sem isto a folha nao acha a luz e devolve a tinta clara a tecla acesa
  tfLivre(c, tefLuz, r, tipo | (int)raio << 4);
  tefApaga(c, n0, f);
}
static float tefBotao(TfCena *c, float x, float y, float w, const char *rot, const char *icone,
                      int foco, int ativo, PonteiroFn focar, int a, int b) {
  float f = tefVivo(4096 + a * 64 + b, foco), larg = w > 0 ? w : tfBotaoLarg(rot, icone);
  int n0 = c->n;
  if (f < 1) tfBotao(c, x, y, w, TF_BOTAO_H, rot, icone, TFF_BRANCO, 0, ativo, focar, NULL, a, b);
  tefApaga(c, n0, 1 - f * f);
  if (f > 0) {
    tefFoco(c, TFF_BRANCO, (GfxRect){ x, y, larg, TF_BOTAO_H }, TF_BOTAO_H * 0.5f, f);
    n0 = c->n;
    tfBotao(c, x, y, w, TF_BOTAO_H, rot, icone, TFF_BRANCO, 1, ativo, focar, NULL, a, b);
    if (f < 1 && ativo) c->n--;   // o alvo do ponteiro ja saiu no desenho de repouso
    tefApaga(c, n0, f);
    c->ft = TFF_NADA;
  }
  return larg;
}
static void tePinMontar(Folha *f, int id) {
  TfCena *c = tfMontar(f, id, 1, TF_CURTA, i18n(tituloAtual), 0);
  int casas = maxN <= 4 ? maxN : n < 4 ? 4 : n < maxN ? n + 1 : maxN, i, j, l;
  float x = 104, passo = 38, x0, w = (c->w - 2 * TF_LADO - 24) / 3, y = 556;
  if (pinAvatar) tfLivre(c, pinAvatar, (GfxRect){ TF_LADO, 84, 56, 56 }, pinP); else x = TF_LADO;
  l = tfLargura(TXT_VOD_16M, i18n(dicaAtual)) > c->w - TF_LADO - x;
  tfTexto(c, TXT_VOD_22M, pinNome, x, l ? 93 : 100, c->w - TF_LADO - x, NV_C_GLASS_FG, TF_ESQ);
  tfBloco(c, TXT_VOD_16M, i18n(dicaAtual), x, l ? 118 : 127, c->w - TF_LADO - x, 20, NV_C_GLASS_FG_66, 2);
  x0 = c->w * 0.5f - (casas - 1) * passo * 0.5f;
  for (i = 0; i < casas; i++) {
    if (!mascarar && i < n) { char d[2] = { texto[i], 0 }; tfTexto(c, TXT_VOD_28B, d, x0 + i * passo, 180, 0, NV_C_GLASS_FG, TF_CEN); }
    else tfRet(c, (GfxRect){ x0 + i * passo - 9, 171, 18, 18 }, 9, i < n ? NV_C_GLASS_FG : NV_C_GLASS_FG_38);
  }
  for (i = 0; i < 4; i++) for (j = i == 3; j < 3; j++) {
    GfxRect r = { 164 + j * 108.0f, 220 + i * 92.0f, 96, 80 };
    int foco = fileira == i && coluna == j;
    float fv = tefVivo(i * 16 + j, foco);
    char d[2] = { (char)(i == 3 ? '0' : '1' + i * 3 + j), 0 };
    int n0 = c->n;
    if (fv < 1) tfRet(c, r, TF_R_LINHA, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY);
    tefApaga(c, n0, 1 - fv * fv);
    tefFoco(c, TFF_BRANCO, r, TF_R_LINHA, fv);
    tfAlvo(c, r, tePinFocar, NULL, i, j);
    for (int p = fv >= 1; p <= (fv > 0); p++) {
      unsigned tinta = p && ajustes_foco_branco() ? NV_C_OSK_FOCUS_INK : NV_C_GLASS_FG;
      n0 = c->n;
      if (i == 3 && j == 2) tfIcone(c, "aj_delete", r.x + 48, r.y + 40, 28, tinta);
      else tfTexto(c, p ? TXT_VOD_28B : TXT_PAPEL_T28M, d, r.x + 48, r.y + 40, 0, tinta, TF_CEN);
      tefApaga(c, n0, p ? fv : 1 - fv);
    }
  }
  if (l) y += 6;
  { static const char *const ic[] = { "aj_eye", "aj_check", NULL };
    const char *rt[] = { mascarar ? "Mostrar" : "Ocultar", "Concluir", "Cancelar" };
    y = 602;
    // Tercos iguais; o rotulo comprido (P-26) toma do vizinho curto o que falta.
    float lb[3], xb = TF_LADO, falta = 0, sobra = 0;
    for (i = 0; i < 3; i++) { lb[i] = tfBotaoLarg(i18n(rt[i]), ic[i]); if (lb[i] > w) falta += lb[i] - w; else sobra += w - lb[i]; }
    for (i = 0; i < 3; i++) if (falta > 0 && lb[i] <= w) lb[i] = w - (w - lb[i]) * fminf(1, falta / fmaxf(sobra, 1)); else if (falta <= 0) lb[i] = w;
    for (i = 0; i < 3; xb += lb[i] + 12, i++)
      tefBotao(c, xb, y, lb[i], i18n(rt[i]), i == 0 && !mascarar ? "aj_eye-off" : ic[i],
               fileira == 4 && coluna == i, i != 1 || tePinPronto(), tePinFocar, 4, i); }
  tfPronta(f, y + TF_BOTAO_H + 32);
}
static const char *teFolhaAtalho(int k) {
  return k == TE_K_COM ? ".com" : k == TE_K_TV ? ".tv" : k == TE_K_GMAIL ? "@gmail.com" : k == TE_K_HOTMAIL ? "@hotmail.com" : k == TE_K_OUTLOOK ? "@outlook.com" : NULL;
}
static GfxRect teFolhaTecla(int f, int c) {
  float passo = TEF_TECLA + TEF_VAO;
  GfxRect r = { TF_LADO + c * passo, teFolhaY0() + f * passo, TEF_TECLA, TEF_TECLA };
  if (!ehChar(f)) {
    int k = colunasDe(f);
    r.w = (TF_TECLADO - 2 * TF_LADO - (k - 1) * TEF_VAO) / k;
    r.x = TF_LADO + c * (r.w + TEF_VAO);
  }
  return r;
}
static void teFolhaPousar(int f, float eixo) {
  float menor = 1e9f;
  fileira = f; coluna = 0;
  for (int c = 0; c < colunasDe(f); c++) {
    GfxRect r = teFolhaTecla(f, c);
    float d = fabsf(r.x + r.w * 0.5f - eixo);
    if (d < menor) { menor = d; coluna = c; }
  }
}
// As setas; devolve 1 se a tecla era de navegacao.
static int teFolhaEvento(SDL_Keycode k) {
  const char *rot[4];
  int col[4], nm = teModos(rot, col), i;
  if (k != SDLK_UP && k != SDLK_DOWN && k != SDLK_LEFT && k != SDLK_RIGHT) return 0;
  if (fileira < 0) {
    if (coluna == TE_B_CAMPO && campoFocavel()) {
      if (teCursorApp() && (k == SDLK_LEFT || k == SDLK_RIGHT)) { busca_cursor_mover(texto, &cursorApp, k == SDLK_LEFT ? -1 : 1); return 1; }
      if (k == SDLK_DOWN && !semGrade()) teFolhaPousar(0, eixoGrade >= 0 ? eixoGrade : TF_LADO);
      else if (k == SDLK_DOWN && nm) coluna = col[0];
      return 1;
    }
    for (i = 0; i < nm && col[i] != coluna; i++) {}
    if (i >= nm) i = 0;
    if (k == SDLK_LEFT && i > 0) coluna = col[i - 1];
    else if (k == SDLK_RIGHT && i + 1 < nm) coluna = col[i + 1];
    else if (k == SDLK_UP) {
      barraAntes = coluna;
      if (!semGrade()) teFolhaPousar(nFileiras - 1, eixoGrade >= 0 ? eixoGrade : TF_LADO);
      else if (campoFocavel()) coluna = TE_B_CAMPO;
    }
    return 1;
  }
  if (k == SDLK_LEFT)  { eixoGrade = -1.0f; if (coluna > 0) coluna--; return 1; }
  if (k == SDLK_RIGHT) { eixoGrade = -1.0f; if (coluna + 1 < colunasDe(fileira)) coluna++; return 1; }
  if (eixoGrade < 0.0f) { GfxRect r = teFolhaTecla(fileira, coluna); eixoGrade = r.x + r.w * 0.5f; }
  { int d = proxFileira(fileira, k == SDLK_UP ? -1 : 1);
    if (d >= 0 && d < nFileiras) teFolhaPousar(d, eixoGrade);
    else if (k == SDLK_UP) { if (campoFocavel()) { voltaF = fileira; voltaC = coluna; fileira = -1; coluna = TE_B_CAMPO; } }
    else if (nm) {
      voltaF = fileira; voltaC = coluna; fileira = -1; coluna = col[0];
      for (i = 0; i < nm; i++) if (col[i] == barraAntes) coluna = col[i];
    } }
  return 1;
}
static void teFolhaCaret(GfxRect r, int p, float a) {
  float ar, ag, ab, op = ajustes_animacoes_reduzidas() || anim_politica_reduzida ? 0.95f : (SDL_GetTicks() / 530u % 2u ? 0.35f : 0.95f);
  (void)p;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor(r, 0.5f * r.w / r.h, ar, ag, ab, op * a);
}
static void teFolhaQr(GfxRect r, int p, float a) {
  (void)p;
  gfx_cor(r, 16 / r.h, 1, 1, 1, a);
  if (!celb_sem_qr(CELB_TECLADO)) celb_desenhar_qr_em(CELB_TECLADO, (GfxRect){ r.x + 4, r.y + 4, r.w - 8, r.h - 8 }, a);
}
static void teFolhaCampo(TfCena *c) {
  GfxRect r = { TF_LADO, 84, TF_TECLADO - 2 * TF_LADO, 64 };
  float x = r.x + 20, yc = r.y + 32, livre = r.w - 44, cx = x;
  int total = teContarChars(texto), antes = cursorApp >= 0 && cursorApp < total ? cursorApp : total;
  TxtEstilo e = TXT_VOD_22M;
  float fv = tefVivo(4095, fileira < 0 && coluna == TE_B_CAMPO && campoFocavel());
  if (fv < 1) tfRet(c, r, TF_R_LINHA, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY);
  tefFoco(c, TFF_CAMPO, r, TF_R_LINHA, fv);
  if (campoFocavel()) tfAlvo(c, r, focarBarra, NULL, TE_B_CAMPO, 0);
  if (mascarar) {
    int vis = (int)((livre - 8) / teSpecPassoPonto), ini = antes > vis ? antes - vis : 0;
    for (int i = ini; i < total && i < ini + vis; i++)
      tfRet(c, (GfxRect){ x + 2 + (i - ini) * teSpecPassoPonto, yc - 3.5f, TE_SPEC_PONTO, TE_SPEC_PONTO }, TE_SPEC_PONTO * 0.5f, NV_C_GLASS_FG);
    cx = x + (antes - ini) * teSpecPassoPonto + (antes ? 4 : 0);
  } else if (n) {
    // O que se ve comeca num caractere inteiro e sempre mostra o cursor.
    static char v[TECLADO_LONGO + 8];
    size_t pos = busca_byte_cursor(texto, antes), ini = 0;
    float w;
    snprintf(v, sizeof v, "%.*s", (int)pos, texto);
    while ((w = tfLargura(e, v + ini)) > livre && ini < pos) {
      size_t salto = (size_t)((w - livre) / 14.0f);
      ini += salto ? salto : 1;
      if (ini > pos) ini = pos;
      while (ini < pos && ((unsigned char)texto[ini] & 0xC0) == 0x80) ini++;
    }
    cx = x + (pos > ini ? tfLargura(e, v + ini) : 0) + 4;
    tfTexto(c, e, texto + ini, x, yc, livre + 14, NV_C_GLASS_FG, TF_ESQ);
  }
  tfLivre(c, teFolhaCaret, (GfxRect){ roundf(cx), yc - 14, 2, 28 }, 0);
}
static void teFolhaTeclas(TfCena *c) {
  for (int f = 0; f < nFileiras; f++) for (int k = 0; k < colunasDe(f); k++) {
    GfxRect r = teFolhaTecla(f, k);
    int foco = fileira == f && coluna == k, m = ehCamadas(f) ? teclaCam[k] : -1;
    int ligado = (m == TE_K_CAIXA && caixa) || (m == TE_K_SINAIS && camada);
    float fv = tefVivo(f * 16 + k, foco);
    int n0 = c->n;
    float xc = r.x + r.w * 0.5f, yc = r.y + r.h * 0.5f;
    if (fv < 1) tfRet(c, r, NV_R_TILE, ligado ? (ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON) : (ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY));
    tefApaga(c, n0, 1 - fv * fv);
    tefFoco(c, TFF_TECLA, r, NV_R_TILE, fv);
    tfAlvo(c, r, focarTecla, NULL, f, k);
    for (int p = fv >= 1; p <= (fv > 0); p++) {
    unsigned tinta = p && ajustes_foco_branco() ? NV_C_OSK_FOCUS_INK : NV_C_GLASS_FG;
    n0 = c->n;
    if (ehChar(f)) {
      char g[] = { teCaixa(celula[camada][f][k]), 0 };
      tfTexto(c, p ? TXT_PAPEL_OSK_GLYPH_FOCUS : TXT_PAPEL_OSK_GLYPH, g, xc, yc, 0, tinta, TF_CEN);
    } else if (m == TE_K_CAIXA) {
      tfIcone(c, caixa == 2 ? "aj_arrow-big-up-dash" : "aj_arrow-big-up", xc, yc, 30, tinta);
      if (caixa == 2) tfRet(c, (GfxRect){ r.x + r.w * 0.25f - 4, yc - 4, 8, 8 }, 4, tinta);
    } else {
      const char *s = m < 0 ? i18n(rotuloExtra(k)) : m == TE_K_SINAIS ? (camada ? "abc" : "#+=") : m == TE_K_ESPACO ? i18n("espaço") : teFolhaAtalho(m);
      TxtEstilo e = p ? TXT_VOD_28B : TXT_PAPEL_T28M;
      float lw = tfLargura(e, s);
      if (lw > r.w - 24 && p) { e = TXT_PAPEL_T28M; lw = tfLargura(e, s); }
      if (lw > r.w - 24) e = p ? TXT_VOD_22B : TXT_VOD_22M;
      tfTexto(c, e, s, xc, yc, r.w - 24, tinta, TF_CEN);
    }
    tefApaga(c, n0, p ? fv : 1 - fv);
    }
  }
}
// O pe da folha: os modos (teclado da TV, voz, celular), o QR hospedado e o que chegou.
static float teFolhaPe(TfCena *c, float y) {
  static const char *const icones[TE_B_N] = { [TE_B_IME] = "aj_keyboard", [TE_B_FALAR] = "aj_mic", [TE_B_CEL] = "aj_smartphone", [TE_B_MASCARA] = "aj_eye" };
  const char *rot[4];
  int col[4], nm = teModos(rot, col), i, qr = celb_embutido(CELB_TECLADO), sem = qr && celb_sem_qr(CELB_TECLADO);
  float x = TF_LADO, w = TF_TECLADO - TF_LADO;
  y += 20;
  if (celRecebido && !qr) {
    tfIcone(c, "aj_check", x + 11, y + 15, 22, NV_C_GLASS_FG_66);
    tfTexto(c, TXT_VOD_22M, i18n("Recebido do celular. Confira e aperte Concluir."), x + 32, y + 15, w - x - 32, NV_C_GLASS_FG_66, TF_ESQ);
    y += 34;
  }
  if (!nm) return celRecebido && !qr ? y + 16 : y + 4;
  if (qr && !sem) {
    int foco = fileira < 0 && coluna == TE_B_CEL, s = celular_restante_s();
    char t[160];
    const char *u = celular_url();
    float bw = tfBotaoLarg(i18n("Fechar QR"), "aj_x");
    tfLivre(c, teFolhaQr, (GfxRect){ x, y, 140, 140 }, 0);
    tfTexto(c, TXT_VOD_16M, i18n("Página do Nuvio no celular"), 194, y + 40, 480, NV_C_GLASS_FG_66, TF_ESQ);
    tfPonto(c, 199, y + 70, NV_C_STATUS_YELLOW);
    tfTexto(c, TXT_VOD_22M, i18n(ehSenha ? "Aguardando a chave do celular" : "Aguardando o texto do celular"), 212, y + 70, w - bw - 24 - 212, NV_C_GLASS_FG, TF_ESQ);
    if (s > 60) snprintf(t, sizeof t, i18n("Vale por mais %d min"), (s + 59) / 60);
    else snprintf(t, sizeof t, i18n("Vale por mais %d s"), s > 0 ? s : 0);
    if (!strncmp(u, "http://", 7)) u += 7;
    if (u[0]) { size_t k = strlen(t); snprintf(t + k, sizeof t - k, " · %s", u); }
    tfTexto(c, TXT_VOD_16M, t, 194, y + 102, w - bw - 24 - 194, NV_C_GLASS_FG_66, TF_ESQ);
    tefBotao(c, w - bw, y + 80, 0, i18n("Fechar QR"), "aj_x", foco, 1, focarBarra, TE_B_CEL, 0);
    x = w - bw - 24;
    for (i = 0; i < nm; i++) if (col[i] != TE_B_CEL) {   // os outros modos seguem alcancaveis
      float b = tfBotaoLarg(i18n(rot[i]), icones[col[i]]);
      tefBotao(c, w - b, y + 14, 0, i18n(rot[i]), icones[col[i]], fileira < 0 && coluna == col[i], 1, focarBarra, col[i], 0);
      w -= b + 12;
    }
    return y + 164;
  }
  if (sem) {
    float b = tfBotaoLarg(i18n("Digitar pelo celular"), "aj_smartphone");
    const char *av = celb_aviso_curto(CELB_TECLADO);
    if (av) tfTexto(c, TXT_VOD_22M, i18n(av), x, y + 50, w - x - b - 24, NV_C_GLASS_FG, TF_ESQ);
    for (i = nm - 1; i >= 0; i--) {
      b = tfBotaoLarg(i18n(rot[i]), icones[col[i]]);
      tefBotao(c, w - b, y, 0, i18n(rot[i]), icones[col[i]], fileira < 0 && coluna == col[i], 1, focarBarra, col[i], 0);
      w -= b + 12;
    }
    return y + 84;
  }
  for (i = 0; i < nm; i++)
    x += 12 + tefBotao(c, x, y, 0, i18n(rot[i]), icones[col[i]], fileira < 0 && coluna == col[i], 1, focarBarra, col[i], 0);
  return y + 84;
}
int teclado_folha(void) { return folhaTv && aberto; }
void teclado_folha_montar(Folha *f, int id) {
  if (folhaCel && folhaCel->montar(f, id)) return;
  if (tePin()) { tePinMontar(f, id); return; }
  TfCena *c = tfMontar(f, id, 0, TF_TECLADO, i18n(tituloAtual), 0);
  const char *dica = st_dono() == ST_TECLADO && st_aviso()[0] ? st_aviso()
                   : ehSenha && !mascarar ? "Sua senha está visível na tela. Escolha ocultar para mascará-la novamente." : dicaAtual;
  if (fileira < 0 && !barraValida(coluna)) coluna = barraPadrao();
  teFolhaCampo(c);
  if (dica[0]) tfTexto(c, TXT_VOD_16M, i18n(dica), TF_LADO, 178, TF_TECLADO - 2 * TF_LADO, NV_C_GLASS_FG_66, TF_ESQ);
  if (!semGrade()) teFolhaTeclas(c);
  { float y = semGrade() ? (dica[0] ? 190 : 148) : teFolhaTecla(nFileiras - 1, 0).y + TEF_TECLA;
    y = teFolhaPe(c, y);
    tfPronta(f, y); }
}
