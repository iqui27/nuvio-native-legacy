// A folha do perfil (2.1): lista de acoes, escolha de perfil, checklist da copia,
// confirmacao e o bloqueio de perfil infantil. Ver ajustes_ux_perfil.inc.
#include "perfis_ui.h"
#include "horafmt.h"

#define PF_LH 56.0f
#define PF_GAP 6.0f

static void pfTextos(char *kick, size_t nk, const char *tit[1], char *corpo, size_t nc) {
  corpo[0] = 0;
  switch (pfTela) {
    case PF_LIMITES:
      snprintf(kick, nk, "%s", i18n("Perfil · Administrador"));
      tit[0] = i18n("Controle parental");
      snprintf(corpo, nc, "%s", i18n("Escolha o perfil. O PIN de administrador é pedido uma vez por visita. Enquanto edita, nada muda no seu perfil."));
      break;
    case PF_EDITAR:
      snprintf(kick, nk, "%s", i18n("Perfil · Administrador"));
      tit[0] = i18n("Editar ajustes de outro perfil");
      snprintf(corpo, nc, "%s", i18n("Escolha o perfil. O PIN de administrador é pedido uma vez por visita. Enquanto edita, nada muda no seu perfil."));
      break;
    case PF_COPIAR:
      snprintf(kick, nk, "%s", i18n("Perfil · Administrador"));
      tit[0] = i18n("Copiar meus ajustes para…");
      snprintf(corpo, nc, "%s", i18n("Copia aparência, player, home e legendas. Não copia Jellyfin, IPTV, chaves de API, histórico nem o que é da TV."));
      break;
    case PF_CONFIRMA:
      snprintf(kick, nk, "%s", i18n("Perfil"));
      if (pfConfirmaTipo == PL_COPIAR) {
        char nomes[160] = "";
        int i;
        for (i = 0; i < perfis_n(); i++) {
          const ContaPerfil *p = perfis_item(i);
          if (!p || p->indice == perfis_ativo() || p->indice < 1 || p->indice > CONTA_PERFIL_MAX) continue;
          if (pfMarcado(p)) { size_t l = strlen(nomes); snprintf(nomes + l, sizeof nomes - l, "%s%s", l ? ", " : "", p->nome); }
        }
        tit[0] = i18n("Copiar os seus ajustes?");
        snprintf(corpo, nc, i18n("Os ajustes de %s serão trocados pelos seus. Eles podem mudar de novo depois."), nomes);
      } else {
        tit[0] = i18n("Restaurar o padrão deste perfil?");
        snprintf(corpo, nc, "%s", i18n("As opções do perfil voltam ao padrão de fábrica. O que é da TV, as contas e o histórico não mudam."));
      }
      break;
    default:   /* PF_BLOQUEIO */
      snprintf(kick, nk, "%s", i18n("Perfil infantil"));
      tit[0] = i18n("Ajustes bloqueados");
      snprintf(corpo, nc, "%s", i18n("O administrador travou os ajustes deste perfil. Digite o PIN de administrador para abrir."));
      break;
  }
}

static void pfModal(void) {
  PfLinha L[PF_MAX];
  char kick[160], corpo[400];
  const char *tit[1] = { "" };
  GfxRect m = { 460, 0, 1000, 0 };
  float x, y, hTxt;
  int n = pfLinhas(L), i;
  pfTextos(kick, sizeof kick, tit, corpo, sizeof corpo);
  hTxt = txt_bloco(TXT_AJ_TEXTO, corpo, 0, 0, 0, 0, -4000, m.w - 88, 30, 0, 4);
  m.h = 44 + 22 + 8 + 44 + 10 + hTxt + 22 + (float)n * (PF_LH + PF_GAP) + 18 + 44;
  m.y = (NV_VTELA_H - m.h) * 0.5f;
  ajCentraModal(&m);
  ajVeuModal();
  if (teclado_aberto()) return;   // a modal de PIN fica por cima; a folha so some atras
  ajIlha(m, 36, 1, 1);
  x = m.x + 44; y = m.y + 44;
  if (pfTela == PF_BLOQUEIO) { gfx_icone((GfxRect){ x, y - 2, 22, 22 }, "aj_shield", 0.961f, 0.784f, 0.298f, 1); txt_desenhar(ajTxt(TXT_G22M, kick), x + 34, y); }
  else txt_desenhar(ajTxt(TXT_G22M, kick), x, y);
  y += 22 + 8;
  { TxtLinha t = ajTxtC(TXT_ILHA_PERGUNTA, tit[0], m.w - 88); txt_desenhar(t, x, y); y += 44 + 10; }
  y += ajBloco(TXT_AJ_TEXTO, corpo, x, y, m.w - 88, 30, 0.62f, 4) + 22;
  for (i = 0; i < n; i++) {
    const PfLinha *l = &L[i];
    int foco = i == pfFoco;
    GfxRect r = { x, y, m.w - 88, PF_LH };
    float al = (l->id == PL_COPIAR_AGORA && !l->ativa) ? 0.45f : 1.0f, tx = r.x + 26;
    TxtLinha t;
    char rot[128];
    snprintf(rot, sizeof rot, "%s", l->id == PL_PERFIL ? l->rot : i18n(l->rot));
    if (foco) ajPilulaAcento(r, PF_LH * 0.5f, al); else ajNeutro(r, PF_LH * 0.5f, 0.07f, AJ_CHIP_SOL, al);
    if (pfTela == PF_COPIAR && l->id == PL_PERFIL) {
      GfxRect c = { tx, r.y + (PF_LH - 28) * 0.5f, 28, 28 };
      if (l->marca) { if (foco) ajIconeT("aj_circle-check", c.x, c.y, 28, 1); else ajIcone("aj_circle-check", c.x, c.y, 28, 1); }
      else ajNeutro(c, 14, 0.18f, 0.35f, 0.36f, 0.4f, 1);
      tx += 28 + 16;
    } else if (l->id == PL_PERFIL) {
      if (foco) ajIconeT("aj_user-round", tx, r.y + (PF_LH - 26) * 0.5f, 26, 1); else ajIcone("aj_user-round", tx, r.y + (PF_LH - 26) * 0.5f, 26, 0.85f);
      tx += 26 + 14;
    }
    t = foco ? ajTxtT(TXT_ILHA_ITEM, rot) : ajTxt(TXT_ILHA_ITEM, rot);
    txt_desenhar_alpha(t, tx, r.y + (PF_LH - t.h) * 0.5f, al);
    if (l->apoio[0]) {
      char ap[160];
      float lim = r.x + r.w - 26 - (tx + t.w + 24);
      TxtLinha a;
      snprintf(ap, sizeof ap, "%s", l->id == PL_PERFIL ? l->apoio : i18n(l->apoio));
      a = foco ? ajTxtT(TXT_V2_24, ap) : ajTxt(TXT_V2_24, ap);
      if (a.w <= lim) txt_desenhar_alpha(a, r.x + r.w - 26 - a.w, r.y + (PF_LH - a.h) * 0.5f, (foco ? 0.78f : 0.5f) * al);
    }
    y += PF_LH + PF_GAP;
  }
  y += 12;
  { AjDica d[2] = { { "OK", pfTela == PF_COPIAR ? "Marcar" : "Escolher" }, { "Voltar", pfTela == PF_BLOQUEIO ? "Sair dos ajustes" : "Fechar" } };
    aj2DicasLinha(d, 2, x, y + 20, TXT_G22M, 40, 44, 9, TXT_V2_26, 10, 28, 1, 1); }
}

// G-14 a G-16. As duas colunas usam o mesmo quadro de 1920 x 1080 nos dois materiais.
static TxtLinha pfTexto(TxtEstilo estilo, const char *texto, float limite) {
  return txt_linha_corta_bruta(estilo, texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, limite);
}

static void pfAvatar(const ContaPerfil *p, GfxRect r, int relogio) {
  unsigned cor = NV_C_AVATAR_VIOLET, rgb;
  char inicial[8] = "";
  if (p && p->corHex[0] == '#' && strlen(p->corHex) == 7 && sscanf(p->corHex + 1, "%6x", &rgb) == 1)
    cor = (rgb << 8) | 255u;
  if (p && p->avatarUrl[0]) {
    GLuint foto = tex_obter_larg(p->avatarUrl, r.w);
    if (foto) {
      float aspecto = gfx_tex_aspect_atual;
      gfx_tex_aspect_atual = tex_aspecto(p->avatarUrl);
      gfx_rect(r, foto, GFX_AVATAR, 0, 0, 0, 0, 1, 1, 1, 1);
      gfx_tex_aspect_atual = aspecto;
      return;
    }
  }
  if (relogio) perfis_ui_cor(r, r.h / 2, cor, 1);
  else {
    const float pos[] = { 0, 1 };
    unsigned base = cor & ~255u;
    const unsigned cores[] = { base | 242u, base | 140u };
    gfx_degrade(r, r.h / 2, 0, 2, pos, cores);
  }
  if (p && p->nome[0]) {
    size_t n = 1;
    while (n < sizeof inicial - 1 && ((unsigned char)p->nome[n] & 192) == 128) n++;
    memcpy(inicial, p->nome, n);
    if (n == 1) inicial[0] = (char)toupper((unsigned char)inicial[0]);
    TxtEstilo estilo = r.h > 40 ? TXT_PAPEL_FLOW00_INITIAL : PERFIS_TXT(MIN);
    perfis_ui_texto(txt_linha_bruta(estilo, inicial, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255), r, 1);
  }
}

static void pfRelogio(void) {
  char hora[16];
  if (!ajustes_relogio_ligado()) return;
  hora_tela_t(hora, sizeof hora, time(NULL));
#ifdef AJUSTES_TESTE
  if (pfHoraTeste[0]) snprintf(hora, sizeof hora, "%s", pfHoraTeste);
#endif
  TxtLinha t = pfTexto(PERFIS_TXT(BODY_L), hora, 180);
  float w = fmaxf(57, t.w);
  GfxRect r = { 1752 - w, 31, 108 + w, 58 };
  perfis_ui_cor(r, 29, ajVid() ? NV_C_GLASS_ISLAND : NV_C_GLASS_SOLID, 1);
  perfis_ui_texto(t, (GfxRect){ r.x + 24, 31, w, 58 }, 1);
  perfis_ui_cor((GfxRect){ 1791, 50, 1, 20 }, 0, NV_C_GLASS_DIVIDER, 1);
  pfAvatar(pfPerfil(perfis_ativo()), (GfxRect){ 1806, 41, 38, 38 }, 1);
}

static void pfFundo(float w, float h) {
  perfis_ui_cor((GfxRect){ 0, 0, w, h }, 0, ajVid() ? NV_C_BG : NV_C_BG_NEUTRAL, 1);
  if (ajVid()) {
    // A vinheta cobre a cor de canto ate reencontrar o fundo na borda da elipse.
    GfxRect luz = { -0.57f * w, -0.78f * h, 1.30f * w, 1.60f * h };
    perfis_ui_cor(luz, 0, NV_C_HERO_PURPLE, 1.0f / 3.0f);
    gfx_rect(luz, 0, GFX_VINHETA, 0, 0, 1, 0, GFX_TOK_RGBA(NV_C_BG));
  }
}

static void pfFocoLinha(GfxRect r) {
  unsigned cor = ajVid() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS;
  gfx_sombra_caixa_sob(r, 20, 0, 12, 28, NV_C_FLOW00_SHADOW, GFX_TOK_A(cor));
  perfis_ui_cor(r, 20, cor, 1);
  if (ajVid()) perfis_ui_cor((GfxRect){ r.x + 20, r.y, r.w - 40, 1 }, 0, NV_C_GLASS_HIGHLIGHT, 1);
}

static void pfLinhaPainel(const PfLinha *l, float y, int foco) {
  GfxRect r = { 128, y, 816, 72 };
  unsigned tinta = foco ? NV_C_GLASS_FG : NV_C_GLASS_FG_88;
  float limite = 726;
  if (foco) pfFocoLinha(r);
  if (l->icone) perfis_ui_icone((GfxRect){ 152, y + 23, 26, 26 }, l->icone, tinta, 1);
  if (l->ligado >= 0) {
    GfxRect trilho = { 868, y + 20, 52, 32 };
    if (l->ligado) {
      float cr, cg, cb;
      ajustes_acento(&cr, &cg, &cb);
      gfx_cor(trilho, 0.5f, cr, cg, cb, 1);
    } else perfis_ui_cor(trilho, 16, ajVid() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, 1);
    perfis_ui_cor((GfxRect){ l->ligado ? 892 : 872, y + 24, 24, 24 }, 12, NV_C_TEXT_PRIMARY, 1);
    limite -= 68;
  } else if (l->valor[0]) {
    TxtLinha v = pfTexto(PERFIS_TXT(CAPTION), l->valor, 260);
    txt_desenhar_alpha(v, 920 - v.w, y + (72 - v.h) / 2, GFX_TOK_A(NV_C_GLASS_FG_66));
    limite -= v.w + 16;
  }
  int bruto = l->id == PL_INFO || l->id == PL_PERFIL || l->id == PL_TERMINAR || l->id == PL_RESTAURAR_ED;
  const char *rotulo = bruto ? l->rot : i18n(l->rot);
  const char *apoio = l->id == PL_REGRA || l->id == PL_PERFIL ? l->apoio : i18n(l->apoio);
  TxtLinha t = pfTexto(PERFIS_TXT(BODY_L), rotulo, limite);
  TxtLinha a = pfTexto(PERFIS_TXT(CAPTION), apoio, limite);
  txt_desenhar_alpha(t, 194, y + 25 - t.h / 2, GFX_TOK_A(tinta));
  txt_desenhar_alpha(a, 194, y + 51 - a.h / 2, GFX_TOK_A(NV_C_GLASS_FG_66));
}

static void pfResumoInfantil(int idx, char *dst, size_t n) {
  int tempo = perfil_regra(idx, PR_TEMPO), idade = perfil_regra(idx, PR_IDADE);
  char duracao[80], faixa[80];
  if (tempo == 120 && idade == 10) {
    snprintf(dst, n, "%s", i18n("2 h por dia · classificação livre e 10 anos"));
    return;
  }
  pfRegraValor(PR_TEMPO, tempo, duracao, sizeof duracao);
  pfRegraValor(PR_IDADE, idade, faixa, sizeof faixa);
  snprintf(dst, n, i18n("%s · %s"), duracao, faixa);
}

static float pfCorpo(const char *texto, float y, float alfa) {
  return txt_bloco_bruto(PERFIS_TXT(BODY), texto, GFX_TOK_BYTES(NV_C_GLASS_FG),
                         1080, y, 624, 29.4f, alfa, 3);
}

static void pfPrevia(int idx, int edicao, const char *chip) {
  const ContaPerfil *p = pfPerfil(idx);
  const char *nome = p && p->nome[0] ? p->nome : i18n("Perfil");
  const char *estado = i18n(pfEstadoTexto(idx));
  const char *detalhe = "";
  char resumo[200];
  if (pfTela == PF_MENU) {
    TxtLinha t = pfTexto(PERFIS_TXT(BODY_L), chip, 616);
    unsigned cor = edicao ? (ajVid() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON)
                          : (ajVid() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP);
    perfis_ui_cor((GfxRect){ 1040, 120, 88 + t.w, 56 }, 28, cor, 1);
    pfAvatar(p, (GfxRect){ 1052, 128, 40, 40 }, 0);
    txt_desenhar(t, 1104, 148 - t.h / 2);
    if (edicao) detalhe = i18n("Você está editando os ajustes deste perfil.");
    else {
      if (pfEhAdmin() && !perfil_infantil_ativo()) estado = i18n("Administrador · em uso nesta TV");
      detalhe = i18n("Trocar de perfil fica no seletor, quando o app abre.");
    }
  } else if (perfil_infantil(idx)) {
    pfResumoInfantil(idx, resumo, sizeof resumo);
    detalhe = resumo;
  }
  float h = pfCorpo(estado, -4000, 0);
  float h2 = detalhe[0] ? 16 + pfCorpo(detalhe, -4000, 0) : 0;
  perfis_ui_cor((GfxRect){ 1040, 216, 704, 305 + h + h2 }, NV_R_ISLAND,
                ajVid() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, 1);
  pfAvatar(p, (GfxRect){ 1080, 256, 160, 160 }, 0);
  TxtLinha t = pfTexto(PERFIS_TXT(TITLE), nome, 624);
  txt_desenhar(t, 1080, 449 - t.h / 2);
  pfCorpo(estado, 482, GFX_TOK_A(NV_C_GLASS_FG_66));
  if (detalhe[0]) pfCorpo(detalhe, 498 + h, GFX_TOK_A(NV_C_GLASS_FG_66));
}

static void pfEscolhaRegra(const PfLinha *l) {
  int regra = l->marca;
  const int *valores = regra == PR_TEMPO ? AJ_PEN_TIME : AJ_PEN_AGE;
  int binaria = regra == PR_BUSCA_LIVRE || regra == PR_COMPRAS;
  int n = binaria ? 2 : regra == PR_TEMPO ? 7 : 6;
  GfxRect painel = { 1040, 216, 704, 122 + n * 64 };
  perfis_ui_cor(painel, NV_R_ISLAND, ajVid() ? NV_C_GLASS_MODAL : NV_C_GLASS_SOLID, 1);
  txt_desenhar(pfTexto(PERFIS_TXT(TITLE), i18n(l->rot), 624), 1080, 248);
  for (int i = 0; i < n; i++) {
    int valor = binaria ? i : valores[i];
    char texto[120];
    GfxRect r = { 1072, 306 + i * 64, 640, 60 };
    if (valor == ajPenParentDraft) pfFocoLinha(r);
    pfRegraValor(regra, valor, texto, sizeof texto);
    TxtLinha t = pfTexto(PERFIS_TXT(BODY_L), texto, 592);
    txt_desenhar(t, r.x + 24, r.y + (r.h - t.h) / 2);
  }
}

static void pfPainel(void) {
  PfLinha linhas[PF_MAX];
  int n = pfLinhas(linhas), edicao = ajustes_edicao_perfil();
  int idx = edicao ? edicao : perfis_ativo();
  char chip[160];
  pfRotuloChip(chip, sizeof chip);
  const char *titulo = pfTela == PF_INFANTIL ? i18n("Perfil infantil") : edicao ? chip : i18n("Perfil");
  const int visiveis = n < 10 ? n : 10;
  int inicio = pfFoco >= visiveis ? pfFoco - visiveis + 1 : 0;
  GfxRect r = { 96, 96, 880, 167 + 76 * visiveis };
  float escala = fminf(NV_LAYOUT_REAL_W / 1920.0f, NV_LAYOUT_REAL_H / 1080.0f);
  float anterior = gfx_escala();
  gfx_escala_sair(escala);
  pfFundo(NV_LAYOUT_REAL_W / escala, NV_LAYOUT_REAL_H / escala);
  pfRelogio();
  unsigned cor = ajVid() ? NV_C_GLASS_MODAL : NV_C_GLASS_SOLID;
  gfx_sombra_caixa_sob(r, NV_R_ISLAND, 0, 24, 64, NV_C_FLOW00_SHADOW, GFX_TOK_A(cor));
  perfis_ui_cor(r, NV_R_ISLAND, cor, 1);
  TxtLinha a = pfTexto(PERFIS_TXT(CAPTION), i18n("Conta e serviços"), 816);
  TxtLinha t = pfTexto(PERFIS_TXT(DISPLAY), titulo, 816);
  txt_desenhar_alpha(a, 128, 138 - a.h / 2, GFX_TOK_A(NV_C_GLASS_FG_66));
  txt_desenhar(t, 128, 191 - t.h / 2);
  for (int i = 0; i < visiveis; i++) {
    int pos = inicio + i;
    pfLinhaPainel(&linhas[pos], 235 + 76 * i, pos == pfFoco);
  }
  if (pfTela == PF_INFANTIL) idx = n ? linhas[pfFoco].arg : 0;
  if (pfRegraAtual()) pfEscolhaRegra(&linhas[pfFoco]);
  else if (idx) pfPrevia(idx, edicao, chip);
  gfx_escala_sair(anterior);
}

static void pfDesenhar(void) {
  ponteiro_camada();
  if (pfTela == PF_MENU || pfTela == PF_INFANTIL) pfPainel();
  else pfModal();
  if (uxAviso[0]) {
    TxtLinha t = ajTxtC(TXT_AJ_SUB, uxAviso, 1100);
    txt_desenhar_alpha(t, (NV_VTELA_W - t.w) * 0.5f, NV_VTELA_H - 70, 0.8f);
  }
}

// Enquanto a edicao de outro perfil esta aberta, uma faixa no alto diz de quem
// sao os ajustes que se mexe.
static void pfFaixaEdicao(void) {
  char t[160];
  TxtLinha l;
  GfxRect r;
  int ed = ajustes_edicao_perfil();
  if (!ed) return;
  snprintf(t, sizeof t, i18n("Editando os ajustes de %s"), pfNome(ed));
  l = ajTxtT(TXT_V2_SEG, t);
  r = (GfxRect){ (NV_VTELA_W - (l.w + 112)) * 0.5f, 22, l.w + 112, 52 };
  ajPilulaAcento(r, 26, 0.96f);
  ajIconeT("aj_user-round", r.x + 24, r.y + 13, 26, 1);
  txt_desenhar(l, r.x + 24 + 26 + 14, r.y + (52 - l.h) * 0.5f);
}
