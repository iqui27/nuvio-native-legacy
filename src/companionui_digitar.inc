// FOLHA · DIGITAR PELO CELULAR (prancha Iikw8): o pareamento por cima do campo de
// onde ele foi pedido (Busca e Spotlight), sem trocar de pagina. O codigo, o QR e o
// prazo sao os de companion_estado_pareamento, os mesmos da pagina Celulares; muda
// o desenho e o foco (dois botoes; tres com o Celular de visita). Quem pede para entrar ve a folha de permissao
// de sempre; ao conectar, esta folha fecha e avisa quem abriu
// (companionui_digitar_conectou).
#define DG_W 1480.0f
#define DG_H  800.0f
#define DG_R   36.0f
#define DG_PAD 56.0f

static int digitarSemEscopo(void) { return U.digitar && U.modo == COMP_UI_PAREAR; }
// Gerar, [visita], Voltar.
static int digitar_n(void) { return celb_digitar_disponivel() ? 3 : 2; }

void companionui_abrir_digitar(const char *onde) {
  companionui_abrir_parear();
  U.digitar = 1;
  copiar_ui_str(U.digOnde, sizeof U.digOnde, onde);
  U.parRow = 1; U.parCol = 0;
  U.modoAnt = COMP_UI_FECHADA;
  U.digDesde = 0;
  U.digForma = nv_mola(ajustes_animacoes_reduzidas_usuario() ? 1.0f : 0.0f, NV_MV_ILHA_A);
  U.digFoco[0] = nv_mola(1.0f, NV_MV_FOCO); U.digFoco[1] = U.digFoco[2] = nv_mola(0.0f, NV_MV_FOCO);
  U.digToque = nv_mola(1.0f, NV_MV_TOQUE);
  gfx_modal_blur_invalidar();
}
int companionui_digitar_conectou(void) {
  int c = U.digConectou;
  U.digConectou = 0;
  return c;
}
int companionui_digitar_visita(void) {
  int v = U.digVisita;
  U.digVisita = 0;
  return v;
}
// 1 = o estado mudou e a folha cuidou dele (sem o T8 da pagina Celulares).
static int digitar_estado(CompParEstado antes) {
  if (!digitarSemEscopo()) return 0;
  if (U.parInfo.estado == COMP_PAR_PENDENTE) abrir_pedido();
  else if (U.parInfo.estado == COMP_PAR_CONFIRMADO) {
    U.digConectou = 1;
    U.aberta = 0; U.entrada = 0.0f; U.modo = COMP_UI_FECHADA; U.digitar = 0;
  } else {   // o codigo chega sozinho: o foco fica onde a pessoa deixou
    U.parRow = 1;
    if (antes == COMP_PAR_PENDENTE) U.parCol = 0;   // veio da folha de permissao, de outros botoes
  }
  return 1;
}
static void digitar_ativar(int col, int versao) {
  if (!alvo_atual(versao)) return;
  U.parRow = 1; U.parCol = col;
  if (!ajustes_animacoes_reduzidas_usuario()) { U.digToque.x = NV_MV_TOQUE_ESC; U.digToque.v = -0.6f; }
  if (col) {   // visita e Voltar fecham igual; a visita ainda avisa quem abriu
    U.digVisita = col < digitar_n() - 1;
    companionui_fechar();
    return;
  }
  if (U.parInfo.estado != COMP_PAR_CRIANDO) companion_iniciar_pareamento(U.parEscopo);
}
static int digitar_evento(SDL_Keycode k) {
  if (k == SDLK_LEFT) { if (U.parCol > 0) U.parCol--; }
  else if (k == SDLK_RIGHT) { if (U.parCol < digitar_n() - 1) U.parCol++; }
  else if (tecla_ok(k)) digitar_ativar(U.parCol, versaoAlvos);
  return 1;
}
static void digitar_passo(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas_usuario();
  if (!U.digitar) return;
  if (!U.digDesde) U.digDesde = agora ? agora : 1u;
  nv_mola_vai(&U.digForma, U.aberta ? 1.0f : 0.0f, U.aberta ? NV_MV_ILHA_A : NV_MV_SAIR);
  nv_mola_anda(&U.digForma, dt, red);
  for (int i = 0; i < 3; i++) {
    nv_mola_vai(&U.digFoco[i], U.parCol == i ? 1.0f : 0.0f, U.parCol == i ? NV_MV_FOCO : NV_MV_DESFOCO);
    nv_mola_anda(&U.digFoco[i], dt, red);
  }
  U.digToque.alvo = 1.0f;
  nv_mola_anda(&U.digToque, dt, red);
}
// Chegar em cascata: devolve o alfa do item `i` e desce o `y` dele.
static float digitar_chega(int i, Uint32 agora, float *dy) {
  float t = !U.digDesde ? 0.0f : ((float)(int)(agora - U.digDesde) - 90.0f - (float)nv_cascata_ms(i)) * 0.001f * NV_MV_CHEGAR.w, v;
  if (ajustes_animacoes_reduzidas_usuario()) { *dy = 0; return 1; }
  v = t <= 0.0f ? 0.0f : 1.0f - (1.0f + t) * expf(-t);
  *dy = (1.0f - v) * NV_MV_ENTRA_Y;
  return v;
}
static float digitar_botao(float x, float y, const char *rot, const char *ico, int i, float a) {
  float f = anim_clamp(U.digFoco[i].x, 0, 1), e = 1.0f + (NV_MV_FOCO_BOTAO - 1.0f) * U.digFoco[i].x, tom, w;
  static const float pos[2] = { 0, 1 };
  TxtLinha l = txt_linha_bruta(TXT_VOD_22B, rot, 255, 255, 255, 255);
  GfxRect r, b;
  w = 24.0f + (ico ? 34.0f : 0.0f) + l.w + 24.0f;
  b = r = (GfxRect){ x, y, w, 60.0f };
  if (U.parCol == i) e *= U.digToque.x;
  b.w *= e; b.h *= e; b.x -= (b.w - r.w) * .5f; b.y -= (b.h - r.h) * .5f + NV_MV_FOCO_LIFT * f;
  gfx_cor(b, 18.0f / b.h, 1, 1, 1, .08f * (1 - f) * a);
  if (f > .01f) {
    unsigned v = (unsigned)(f * a * 255.0f + .5f), c[2] = { (NV_C_AC_BRANCO & ~255u) | v, (NV_C_HOME21_C_E1E4ED & ~255u) | v };
    gfx_sombra_caixa(b, 18.0f, 0, 12, 30, (unsigned)(128.0f * f * a));
    gfx_degrade(b, 18.0f * e, 0, 2, pos, c);
  }
  tom = anim_mistura(.953f, .045f, f);
  { float cx = b.x + b.w * .5f - (l.w + (ico ? 34.0f : 0.0f)) * .5f, cy = b.y + b.h * .5f;
    if (ico) { gfx_icone((GfxRect){ cx, cy - 11, 22, 22 }, ico, tom, tom, tom, a); cx += 34.0f; }
    txt_desenhar_tom(l, cx, cy - l.h * .5f, tom, tom, tom, a); }
  if (U.aberta) ponteiro_alvo(r.x, r.y, r.w, r.h, ptr_par_rodape_focar, digitar_ativar, i, versaoAlvos);
  return w;
}
// O celular da direita, com o codigo que esta valendo (nada de tela ilustrada: o
// numero dela contradiria o do lado).
static void digitar_celular(GfxRect folha, const char *cod, int vale, Uint32 agora, float a, float dy) {
  GfxRect t = { folha.x + 1000, folha.y + 92 + dy, 414, 868 }, m = { t.x + 12, t.y + 12, 390, 844 }, k;
  float ar, ag, ab, x = m.x + 26, lw = m.w - 52;
  GfxRecorteAnt rec = gfx_recorte_dentro(folha.x, folha.y, folha.w, folha.h - 1);
  ajustes_acento(&ar, &ag, &ab);
  gfx_sombra_caixa(t, 62, 0, 24, 60, (unsigned)(150.0f * a));
  gfx_cor(t, 62 / t.h, GFX_TOK_RGB(NV_C_FLOW00_VIGNETTE_EDGE), a);
  gfx_anel(t, 62 / t.h, 1.5f, 1, 1, 1, .30f * a);
  gfx_cor((GfxRect){ m.x + (m.w - 112) * .5f, m.y + 18, 112, 32 }, .5f, 0, 0, 0, a);   // recorte da camera
  k = (GfxRect){ x, m.y + 74, lw, 172 };
  gfx_cor(k, 24 / k.h, 0, 0, 0, .75f * a);
  gfx_anel(k, 24 / k.h, 1, 1, 1, 1, .10f * a);
  { TxtLinha l = txt_linha_bruta(TXT_VOD_16M, i18n("Conectar celular"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    TxtLinha n = txt_linha_bruta(TXT_VOD_40B, cod[0] ? cod : "··· ···", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(l, k.x + (k.w - l.w) * .5f, k.y + 46, .66f * a);
    txt_desenhar_alpha(n, k.x + (k.w - n.w) * .5f, k.y + 76, (vale ? 1.0f : .30f) * a); }
  linha(TXT_VOD_28B, i18n("Código de pareamento"), x, k.y + k.h + 48, lw, NV_C_GLASS_FG, a);
  { // seis casas; a que espera pulsa no acento, uma por vez, como quem digita
    const float vao = 10, cw = (lw - 5 * vao) / 6;
    int i, d = 0, casa = ajustes_animacoes_reduzidas_usuario() ? 6 : (int)((agora - U.digDesde) / 420u % 9u);
    for (i = 0; i < 6; i++) {
      GfxRect c = { x + i * (cw + vao), k.y + k.h + 92, cw, 60 };
      char um[2] = { 0, 0 };
      while (cod[d] == ' ') d++;
      if (cod[d]) um[0] = cod[d++];
      gfx_cor(c, 14 / c.h, 1, 1, 1, .09f * a);
      if (vale && i == casa) gfx_anel(c, 14 / c.h, 2, ar, ag, ab, a);
      if (vale && um[0] && i < casa) {
        TxtLinha n = txt_linha_bruta(TXT_VOD_28B, um, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(n, c.x + (c.w - n.w) * .5f, c.y + (c.h - n.h) * .5f, a);
      }
    } }
  k = (GfxRect){ x, k.y + k.h + 180, lw, 78 };
  gfx_cor(k, 24 / k.h, 1, 1, 1, .08f * a);
  icone("aj_smartphone", k.x + 36, k.y + 39, 28, NV_C_GLASS_FG, a);
  gfx_cor((GfxRect){ k.x + 70, k.y + 24, 150, 12 }, .5f, 1, 1, 1, .34f * a);
  gfx_cor((GfxRect){ k.x + 70, k.y + 46, 200, 9 }, .5f, 1, 1, 1, .16f * a);
  gfx_recorte_voltar(rec);
}
#define NV_CP_FOLHA_R    NV_R_ISLAND
static GLuint blur_fixo(void) {
  if (!ajustes_vidro() || gfx_efeitos_leves() || gfx_efeitos_minimos()) return 0;
  return gfx_modal_blur_obter();
}

static void folha_material(GfxRect r, GLuint fundo, float a) {
  if (a <= 0 || r.w <= 0 || r.h <= 0) return;
  float raio = NV_CP_FOLHA_R / r.h;
  unsigned sombra = NV_C_VEU_MOMENTO_VIDRO;
  sombra = (sombra & ~255u) | (unsigned)((sombra & 255u) * a + .5f);
  gfx_sombra_caixa(r, NV_CP_FOLHA_R, 0, NV_SP_BLOCKS, NV_SP_FLOW00_IME, sombra);
  if (fundo) {
    /* A captura fica no espaço da tela. Só o recorte da folha acompanha
     * a altura do T8. O véu incide também na região sob o vidro. */
    const float aspecto = (float)NV_TELA_W / NV_TELA_H;
    float anterior = gfx_tex_aspect_atual;
    gfx_tex_aspect_atual = aspecto;
    gfx_rect(r, fundo, GFX_TELA_ARTE, 0, aspecto, 0, raio, 1, 1, 1, a);
    gfx_tex_aspect_atual = anterior;
    tok_cor(r, raio, NV_C_VEU_TELA_VIDRO, a);
  }
  tok_cor(r, raio, ajustes_vidro() ? NV_C_GLASS_MODAL : NV_C_GLASS_SOLID, a);
  if (ajustes_vidro())
    gfx_brilho_topo(r, raio, NV_SP_FLOW00_HAIRLINE / r.h, GFX_TOK_RGB(NV_C_STROKE_SOFT),
                    a * GFX_TOK_A(NV_C_STROKE_SOFT));
}
static void digitar_desenhar(float a, Uint32 agora) {
  const CompPareamentoInfo *pi = &U.parInfo;
  const CompParEstado e = pi->estado;
  const int vale = e == COMP_PAR_PRONTO, criando = e == COMP_PAR_CRIANDO || e == COMP_PAR_NENHUM;
  GfxRect f = { (NV_TELA_W - DG_W) * .5f, (NV_TELA_H - DG_H) * .5f, DG_W, DG_H };
  float x = f.x + DG_PAD, y = f.y + DG_PAD, ar, ag, ab, dy, v, forma = U.digForma.x;
  int trans = 0;
  char cod[16] = "", txt[256];
  GLuint fundo = blur_fixo();
  if (strlen(pi->codigo) == 6) snprintf(cod, sizeof cod, "%.3s %.3s", pi->codigo, pi->codigo + 3);
  tok_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, ajustes_vidro() ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, a);
  if (!gfx_transformado() && fabsf(forma - 1.0f) > .0005f) {
    gfx_transformar(NV_TELA_W * .5f, NV_TELA_H * .5f, .94f + .06f * forma, 0, 0);
    trans = 1;
  }
  folha_material(f, fundo, a);
  { static const float pos[2] = { 0, 1 };   // $folha: #26272E -> #17181D, quase opaco: ha QR e codigo para ler
    unsigned c[2] = { (NV_C_SOLID_CHIP & ~255u) | (unsigned)(247.0f * a), (NV_C_SOLID_LOBBY_BG & ~255u) | (unsigned)(250.0f * a) };
    gfx_degrade(f, DG_R, 0, 2, pos, c); }
  ajustes_acento(&ar, &ag, &ab);
  gfx_luz_canto(f, DG_R / f.h, f.w * .82f, f.h, 760, ar, ag, ab, .25f * a);
  gfx_anel(f, DG_R / f.h, 1, 1, 1, 1, .14f * a);
  if (U.aberta) ponteiro_alvo(f.x, f.y, f.w, f.h, NULL, NULL, 0, 0);   // clicar na folha nao fecha

  v = digitar_chega(5, agora, &dy) * a;
  digitar_celular(f, cod, vale, agora, v, dy);

  v = digitar_chega(0, agora, &dy) * a;
  icone("aj_smartphone", x + 13, y + 14 + dy, 26, NV_C_GLASS_FG, v);
  snprintf(txt, sizeof txt, "%s · %s", U.digOnde, i18n("Digitar pelo celular"));
  linha(TXT_VOD_22M, txt, x + 40, y + 14 + dy, 800, NV_C_GLASS_FG_66, v);
  v = digitar_chega(1, agora, &dy) * a;
  linha(TXT_VOD_40B, e == COMP_PAR_BLOQUEADO ? i18n("Disponível apenas em perfis adultos.")
                   : e == COMP_PAR_RECUSADO ? i18n("Conexão recusada")
                   : e == COMP_PAR_ERRO ? i18n("Não foi possível conectar") : i18n("Conectar celular"),
        x, y + 80 + dy, 840, NV_C_GLASS_FG, v);
  if (e == COMP_PAR_ERRO)
    snprintf(txt, sizeof txt, "%s", pi->erro[0] ? pi->erro : i18n("Confira a conexão da TV e tente novamente."));
  else if (e == COMP_PAR_BLOQUEADO) snprintf(txt, sizeof txt, "%s", i18n("Mude para um perfil adulto para conectar um celular."));
  else if (e == COMP_PAR_RECUSADO)
    snprintf(txt, sizeof txt, "%s", i18n("A solicitação foi recusada nesta TV. Gere um novo código para tentar novamente."));
  else snprintf(txt, sizeof txt, "%s", i18n("Conecte um celular para digitar buscas e controlar a TV do sofá."));
  v = digitar_chega(2, agora, &dy) * a;
  txt_bloco_bruto(TXT_VOD_22M, txt, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + 118 + dy, 820, 34, .88f * v, 2);

  { // QR de 260 e, ao lado, codigo, prazo e estado
    GfxRect q = { x, y + 204, 260, 260 };
    v = digitar_chega(3, agora, &dy) * a; q.y += dy;
    if ((vale || e == COMP_PAR_EXPIRADO) && pi->url[0]) {
      celb_qr_desenhar_placa(pi->url, q.x, q.y, q.w, 26, v);
      if (!vale) gfx_cor(q, 26 / q.h, GFX_TOK_RGB(NV_C_HOME21_C_1A1A1F), .84f * v);   // vencido: nao le mais
    } else {
      gfx_cor(q, 26 / q.h, 1, 1, 1, .08f * v);
      if (criando) plrui_anel_solto(q.x + 130, q.y + 130, 56, agora, v);
      else icone(e == COMP_PAR_BLOQUEADO ? "aj_baby" : e == COMP_PAR_RECUSADO ? "aj_x" : "aj_wifi-off",
                 q.x + 130, q.y + 130, 72, NV_C_GLASS_FG_45, v);
    }
    if (vale || criando || e == COMP_PAR_EXPIRADO) {
      float cx = q.x + q.w + 36, cy = q.y + 34;
      v = digitar_chega(4, agora, &dy) * a;
      linha(TXT_VOD_22M, i18n("Código de pareamento"), cx, cy + 14, 540, NV_C_GLASS_FG_66, v);
      { TxtLinha n = txt_linha_bruta(TXT_AJ_NUM64, cod[0] ? cod : "··· ···", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(n, cx, cy + 74 - n.h * .5f, (vale ? 1.0f : .34f) * v); }
      if (vale) {
        int s = pi->restanteS > 0 ? pi->restanteS : 0;
        snprintf(txt, sizeof txt, i18n("Válido por %d:%02d"), s / 60, s % 60);
        linha(TXT_VOD_22M, txt, cx, cy + 134, 540, NV_C_GLASS_FG, .88f * v);
      }
      { float pulso = vale && !ajustes_animacoes_reduzidas_usuario() ? .65f + .35f * cosf((float)(agora % 1600u) * .003927f) : 1.0f;
        const char *st = vale ? i18n("Esperando o celular") : criando ? i18n("Preparando código...") : i18n("O código venceu");
        float sy = vale ? cy + 170 : cy + 134;
        if (vale) gfx_cor((GfxRect){ cx, sy - 5, 10, 10 }, .5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), pulso * v);
        else gfx_cor((GfxRect){ cx, sy - 5, 10, 10 }, .5f, 1, 1, 1, .45f * v);
        linha(TXT_VOD_22M, st, cx + 22, sy, 520, NV_C_GLASS_FG, v); }
    } }
  v = digitar_chega(6, agora, &dy) * a;
  { float by = f.y + f.h - DG_PAD - 60 + dy;
    float bx = x + digitar_botao(x, by, i18n("Gerar um novo código"), "aj_refresh-cw", 0, v) + 18;
    int i = 1;
    bx += NV_MV_VIZINHO_PX * U.digFoco[0].x;
    if (digitar_n() == 3) {
      bx += digitar_botao(bx, by, i18n("Celular de visita"), "aj_qr-code", i, v) + 18 + NV_MV_VIZINHO_PX * U.digFoco[i].x;
      i++;
    }
    digitar_botao(bx, by, i18n("Voltar"), NULL, i, v); }
  if (trans) gfx_sem_transformar();
}
