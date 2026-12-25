// A AGENDA DA TV (Fluxo 02, AG-01 a AG-11; pranchas de 22/12). Incluido por
// agendaui.c: dados, foco e teclas sao os de la; aqui moram so a geometria, o
// desenho e as molas da versao de TV. O telefone continua com as pecas de la.
//
// As medidas sao as das pranchas, em 1920x1080: a tela e desenhada em escala 1
// (agendaui_desenhar), sem o piso de 120% que a versao anterior tinha.
//
// Tons do texto: a prancha pinta $glass-fg-2 a 66% e $glass-fg-3 a 88%, o
// inverso de nv_tokens.h. O que vale e o que a prancha mostra, entao o texto de
// apoio usa NV_C_GLASS_FG_3 e o texto claro NV_C_GLASS_FG_2.
//
// O texto e a Inter de TEXTO (TXT_AG_*, TXT_VOD_*), a das pranchas: a
// InterDisplay do resto da tabela sai de 4 a 8 % mais estreita e quebra as
// frases noutro ponto.
#define TV_CLARO  NV_C_GLASS_FG_2
#define TV_APOIO  NV_C_GLASS_FG_3
#define TV_ROTULO NV_C_GLASS_FG_45
#define TV_CTA    NV_C_HOME21_C_F4F5F7FF   // $cta-focus-base
#define TV_TINTA  NV_C_GLASS_TINTA
// O $glass-solid da prancha de 22/12 e #1F2127; o de nv_tokens.h ainda e o
// #15161A antigo. $solid-key (#202127) e o token existente que da o mesmo tom.
#define TV_FUNDO  NV_C_SOLID_KEY
#define TV_SOMBRA NV_C_FLOW00_SHADOW       // $shadow-cta-focus
// $peach, $peach-glow e $peach-text: hoje, lembrete ativo, Estreia e Final. Os
// tres existem na prancha, mas gen-nv-tokens.py nao os gera; ficam isolados aqui
// ate o dono decidir se entram em nv_tokens.h.
#define TV_SINAL   242, 202, 154
#define TV_SINAL_T 42, 26, 12
#define TV_HALO_A  (85.0f / 255.0f)

#define TV_M      80.0f     // margem lateral
#define TV_Y      184.0f    // topo das ilhas
#define TV_BASE   56.0f     // folga embaixo delas
#define TV_R_ILHA 36.0f
#define TV_R_CARD 24.0f
#define TV_R_PEQ  12.0f
#define TV_LINHA  104.0f
#define TV_FOCO   24.0f     // o quanto a linha cresce em foco (128)

static float tvAbaF[AG_CAB_PROXIMO + 1], tvAcaoF[AC_N], tvCelF[42], tvEvF[AG_MAX], tvManF[NOT_MAX];
static float tvAbaT[AG_CAB_PROXIMO + 1], tvAcaoT[AC_N], tvCelT[42], tvEvT[AG_MAX], tvManT = 1.0f, tvLinhaT = 1.0f;   // tamanho
static float tvListaViva = 1.0f;          // 1 = foco na lista, 0 = no cabecalho
static float tvDiaY, tvDiaV, tvDiaAlvo;   // rolagem do painel do dia
static float tvManY, tvManV, tvManAlvo;   // rolagem das manchetes
static int   tvMesEra = -1, tvDiaEra = -1, tvCtxEra, tvAcaoFoco, tvAcaoEncaixa = 1;
static float tvLinhaY[AG_MAX], tvGrupoY[AG_MAX], tvDocH;

typedef struct { float x, w, k, h; } TvArea;   // k = largura / 1760 (rail fixa)
static TvArea tvArea(void) {
  TvArea A;
  A.x = ajustes_rail_largura_fixa() + TV_M;
  A.w = NV_TELA_W - TV_M - A.x;
  A.k = A.w / 1760.0f;
  A.h = NV_TELA_H - TV_Y - TV_BASE;
  return A;
}

// --- pecas ------------------------------------------------------------------

static unsigned tvSup(unsigned vidro, unsigned solido) { return ajustes_vidro() ? vidro : solido; }
#include "movimento.h"
#include "focovivo.h"
#define TV_INFO  tvSup(NV_C_GLASS_INFO, NV_C_SOLID_INFO)
#define TV_CARTA tvSup(NV_C_GLASS_INFO, NV_C_SOLID_KEY)   // cartao dentro da folha: $solid-info some sobre ela
#define TV_CHIP  tvSup(NV_C_GLASS_CHIP, NV_C_SOLID_CHIP)
#define TV_KEY   tvSup(NV_C_GLASS_KEY, NV_C_SOLID_KEY)
#define TV_SEG   tvSup(NV_C_GLASS_SEG, NV_C_SOLID_SEG)
#define TV_SEGON tvSup(NV_C_GLASS_SEG_ON, NV_C_SOLID_SEG_ON)
#define TV_ROW   tvSup(NV_C_GLASS_ROW_FOCUS, NV_C_SOLID_ROW_FOCUS)

static int tvR(unsigned t) { return (int)(t >> 24) & 255; }
static int tvG(unsigned t) { return (int)(t >> 16) & 255; }
static int tvB(unsigned t) { return (int)(t >> 8) & 255; }
static float tvLim(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static unsigned tvAlfa(unsigned tok, float a) {
  return (tok & ~255u) | (unsigned)(GFX_TOK_A(tok) * tvLim(a) * 255.0f + 0.5f);
}
static void tvCor(GfxRect r, float raioPx, unsigned tok, float a) {
  float raio = raioPx / r.h;
  if (a <= 0.002f) return;
  gfx_cor(r, raio > 0.5f ? 0.5f : raio, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void tvSinal(GfxRect r, float a) {
  const int c[3] = { TV_SINAL };
  gfx_cor(r, 0.5f, c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, a);
}
static void tvIcone(const char *nome, float x, float y, float lado, unsigned tok, float a) {
  gfx_icone((GfxRect){ x, y, lado, lado }, nome, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}
static void tvIconePar(const char *nome, float x, float y, float lado, unsigned t0, unsigned t1, float f, float a) {
  gfx_icone((GfxRect){ x, y, lado, lado }, nome, anim_mistura(GFX_TOK_R(t0), GFX_TOK_R(t1), f),
            anim_mistura(GFX_TOK_G(t0), GFX_TOK_G(t1), f), anim_mistura(GFX_TOK_B(t0), GFX_TOK_B(t1), f),
            anim_mistura(GFX_TOK_A(t0), GFX_TOK_A(t1), f) * a);
}
static void tvIconeSinal(const char *nome, float x, float y, float lado, float a) {
  const int c[3] = { TV_SINAL };
  gfx_icone((GfxRect){ x, y, lado, lado }, nome, c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, a);
}
static float tvLargura(TxtEstilo e, const char *s, unsigned tok) {
  return (float)txt_linha(e, s, tvR(tok), tvG(tok), tvB(tok), 255).w;
}
// Uma linha cortada em `w`; devolve a largura desenhada.
static float tvTxt(TxtEstilo e, const char *s, unsigned tok, float x, float y, float w, float a) {
  TxtLinha l;
  if (!s || !s[0] || w <= 0.0f) return 0.0f;
  l = txt_linha_corta(e, s, tvR(tok), tvG(tok), tvB(tok), 255, w);
  txt_desenhar_alpha(l, x, y, GFX_TOK_A(tok) * a);
  return (float)l.w;
}
// O mesmo texto em repouso e em foco: as duas linhas ficam prontas e uma cede a
// outra pela entrada do foco, sem trocar de peso nem de cor num quadro so.
static void tvPar(TxtEstilo e0, unsigned t0, TxtEstilo e1, unsigned t1, const char *s, float x, float y,
                  float w, float f, float a) {
  if (f < 0.998f) tvTxt(e0, s, t0, x, y, w, a * (1.0f - f));
  if (f > 0.002f) tvTxt(e1, s, t1, x, y, w, a * f);
}
static float tvTxtDir(TxtEstilo e, const char *s, unsigned tok, float xDir, float y, float w, float a) {
  TxtLinha l;
  if (!s || !s[0] || w <= 0.0f) return 0.0f;
  l = txt_linha_corta(e, s, tvR(tok), tvG(tok), tvB(tok), 255, w);
  txt_desenhar_alpha(l, xDir - (float)l.w, y, GFX_TOK_A(tok) * a);
  return (float)l.w;
}
static float tvTxtSinal(TxtEstilo e, const char *s, float x, float y, float w, float a) {
  TxtLinha l;
  if (!s || !s[0] || w <= 0.0f) return 0.0f;
  l = txt_linha_corta(e, s, TV_SINAL, 255, w);
  txt_desenhar_alpha(l, x, y, a);
  return (float)l.w;
}
// Com espacamento entre letras; o que nao cabe cai na linha cortada comum.
static float tvEsp(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w,
                   float esp, float a) {
  float larg;
  TxtLinha l;
  if (!s || !s[0] || w <= 0.0f) return 0.0f;
  larg = txt_tracking(e, s, r, g, b, -1.0f, 0.0f, 1.0f, esp);
  if (larg <= w + 1.0f) return txt_tracking(e, s, r, g, b, x, y, a, esp);
  l = txt_linha_corta(e, s, r, g, b, 255, w);
  txt_desenhar_alpha(l, x, y, a);
  return (float)l.w;
}
static float tvTitulo(TxtEstilo e, const char *s, float esp, float x, float y, float w, float a) {
  return tvEsp(e, s, tvR(NV_C_GLASS_FG), tvG(NV_C_GLASS_FG), tvB(NV_C_GLASS_FG), x, y, w, esp, a);
}
// O titulo da serie: 52 como na prancha; o que nao cabe cai para 40 antes de
// ganhar reticencias ("Dexter: Resurrection" nao cabe em 52 ao lado do cartaz).
static void tvTituloSerie(const char *s, float x, float y, float w, float a) {
  int cabe = txt_tracking(TXT_VOD_52B, s, tvR(NV_C_GLASS_FG), tvG(NV_C_GLASS_FG), tvB(NV_C_GLASS_FG),
                          -1.0f, 0.0f, 1.0f, -1.0f) <= w + 1.0f;
  if (cabe) tvTitulo(TXT_VOD_52B, s, -1.0f, x, y, w, a);
  else tvTitulo(TXT_VOD_40B, s, -0.5f, x, y + 9.0f, w, a);
}
// Rotulo de secao: 26/700, caixa alta e 1,5 de espaco.
static float tvRotulo(const char *cru, int sinal, float x, float y, float w, float a) {
  const int c[3] = { TV_SINAL };
  char caps[240];
  maiusc(caps, sizeof caps, cru);
  if (sinal) return tvEsp(TXT_VOD_26B, caps, c[0], c[1], c[2], x, y, w, 1.5f, a);
  return tvEsp(TXT_VOD_26B, caps, tvR(TV_ROTULO), tvG(TV_ROTULO), tvB(TV_ROTULO), x, y, w, 1.5f,
               GFX_TOK_A(TV_ROTULO) * a);
}
// Texto corrido pela quebra lembrada (agQuebra), com o meio entrelinha da
// prancha. Devolve quantas linhas sairam.
static int tvBloco(TxtEstilo e, const char *s, unsigned tok, float x, float y, float w,
                   float lead, int max, float esp, float a) {
  char lin[AG_SIN_MAX][512];
  const char *resto;
  float larg = esp < 0.0f ? w * (1.0f - esp * 2.2f / lead) : w;
  float meio = (lead - altLinha(e, tvR(tok))) * 0.5f, al = GFX_TOK_A(tok) * a;
  int n, k, r = tvR(tok), g = tvG(tok), b = tvB(tok);
  if (!s || !s[0] || max <= 0) return 0;
  n = agQuebra(e, s, larg, max, lin, &resto, r, g, b);
  for (k = 0; k < n; k++) {
    if (esp < 0.0f) tvEsp(e, lin[k], r, g, b, x, y + meio + lead * (float)k, w, esp, al);
    else txt_desenhar_alpha(txt_linha_corta(e, lin[k], r, g, b, 255, w), x, y + meio + lead * (float)k, al);
  }
  if (resto[0]) {
    txt_desenhar_alpha(txt_linha_corta(e, resto, r, g, b, 255, w), x, y + meio + lead * (float)n, al);
    n++;
  }
  return n;
}
static void tvIlha(GfxRect r) { gfx_material_tv(r, TV_R_ILHA / r.h, GFX_MAT_ILHA, 1.0f); }
// De um modal ao outro (serie, manchetes, artigo) a folha e UMA: o retangulo vai
// do antigo ao novo e o conteudo velho sai antes de o novo entrar.
static GfxRect tvFolhaR, tvFolhaDe;
static float tvFolhaT = 1.0f, tvFolhaA;
static float tvFolhaM, tvFolhaV;   // o tamanho da folha: a mola da superficie
static int tvFolhaMuda;           // desenhando o conteudo que sai: sem fundo
static void tvModalFundo(GfxRect r, float a) {
  if (tvFolhaMuda) return;
  a = tvFolhaA;
  if (tvFolhaT < 1.0f) {
    float u = 1.0f - tvFolhaT, k = 1.0f - u * u * u;
    r = (GfxRect){ anim_mistura(tvFolhaDe.x, r.x, k), anim_mistura(tvFolhaDe.y, r.y, k),
                   anim_mistura(tvFolhaDe.w, r.w, k), anim_mistura(tvFolhaDe.h, r.h, k) };
  }
  tvFolhaR = r;
  gfx_sombra_caixa(r, TV_R_ILHA, 0.0f, 14.0f, 40.0f, tvAlfa(TV_SOMBRA, a));
  // A folha cobre as ilhas da tela, que tambem sao vidro: sem a camada ela
  // sairia chapada, com o texto de tras aparecendo nitido.
  { int antes = gfx_vidro_camada;
    gfx_vidro_camada = 1;
    gfx_material_tv(r, TV_R_ILHA / r.h, GFX_MAT_MODAL, a);
    gfx_vidro_camada = antes; }
}
// A superficie do controle em foco: $cta-focus-base com a sombra curta.
static void tvCta(GfxRect r, float raioPx, float f) {
  if (f <= 0.002f) return;
  gfx_sombra_caixa(r, raioPx, 0.0f, 10.0f, 28.0f, tvAlfa(TV_SOMBRA, f));
  tvCor(r, raioPx, TV_CTA, f);
}
// Tecla e o que ela faz. `icone` no lugar do rotulo quando a tecla e a de Voltar.
static float tvDica(const char *tecla, const char *icone, const char *rot, float x, float y, float a) {
  float w = icone ? 40.0f : tvLargura(TXT_VOD_26B, tecla, TV_CLARO) + 24.0f;
  tvCor((GfxRect){ x, y, w, 40.0f }, TV_R_PEQ, TV_KEY, a);
  if (icone) tvIcone(icone, x + 8.0f, y + 8.0f, 24.0f, TV_CLARO, a);
  else tvTxt(TXT_VOD_26B, tecla, TV_CLARO, x + 12.0f, y + 5.0f, 200.0f, a);
  return w + 12.0f + tvTxt(TXT_VOD_26M, rot, TV_APOIO, x + w + 12.0f, y + 5.0f, 400.0f, a);
}
static float tvDicaLargura(const char *tecla, const char *rot) {
  return tvLargura(TXT_VOD_26B, tecla, TV_CLARO) + 36.0f + tvLargura(TXT_VOD_26M, rot, TV_APOIO);
}
static int tvComDicas(void) { return !layout_desktop_ativo(); }

// O estado do lembrete: sino cortado e "Sem lembrete", ou sino tocando e a frase
// no tom de sinal. Devolve a largura; 0 em serie que nao pode ter lembrete.
static float tvLembrete(const AgItem *it, int comDesde, float x, float y, float w, float a) {
  char frase[120];
  if (!temChip(it)) return 0.0f;
  if (!it->lembrete) {
    tvIcone("aj_bell-off", x, y + 2.0f, 28.0f, TV_APOIO, a);
    return 38.0f + tvTxt(TXT_VOD_26M, i18n("Sem lembrete"), TV_APOIO, x + 38.0f, y, w - 38.0f, a);
  }
  snprintf(frase, sizeof frase, "%s", i18n("Lembrete ativo"));
  if (comDesde) {
    const char *desde = agenda_lembrete_desde(it->imdb);
    if (desde[0]) {
      char d[32];
      dataCurtaIso(desde, d, sizeof d);
      snprintf(frase, sizeof frase, i18n("Lembrete ativo desde %s"), d);
    }
  }
  tvIconeSinal("aj_bell-ring", x, y + 2.0f, 28.0f, a);
  return 38.0f + tvTxtSinal(TXT_VOD_26M, frase, x + 38.0f, y, w - 38.0f, a);
}
// O monograma do veiculo: a inicial sobre o chip.
static void tvMonograma(const char *nome, float x, float y, float lado, float raioPx, TxtEstilo e, float a) {
  char ini[16] = "", um[8];
  size_t n = 1;
  TxtLinha l;
  tvCor((GfxRect){ x, y, lado, lado }, raioPx, TV_CHIP, a);
  if (!nome || !nome[0]) return;
  while (n < 4 && ((unsigned char)nome[n] & 0xC0) == 0x80) n++;
  memcpy(um, nome, n); um[n] = 0;
  maiusc(ini, sizeof ini, um);
  l = txt_linha(e, ini, tvR(NV_C_GLASS_FG), tvG(NV_C_GLASS_FG), tvB(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(l, x + (lado - (float)l.w) * 0.5f, y + (lado - (float)l.h) * 0.5f, a);
}
static void tvCartaz(const AgItem *it, GfxRect r, float raioPx, float a) {
  GLuint t = it->poster[0] ? tex_obter_larg(it->poster, r.w) : 0;
  float asp = t ? tex_aspecto(it->poster) : 0.0f;
  float k = arte_chega(it->poster, t && asp > 0.0f, SDL_GetTicks());
  if (k < 1.0f) tvCor(r, raioPx, TV_CHIP, a);
  if (k > 0.0f) gfx_arte_cover(r, t, asp, raioPx, 0, a * k);
}

// A arte da serie cobrindo a moldura inteira (as pranchas cortam, nunca encolhem).
// So com cartaz, vale o arteItem: a peca antiga centra o cartaz sobre ele mesmo.
// `larg` = a largura pedida ao cache: fixa quando a moldura cresce com a mola,
// senao cada passo dela pediria outra resolucao da mesma arte.
static void tvArteEm(GfxRect r, const AgItem *it, float raioPx, float larg, float a) {
  if (it && it->fundo[0] && a > 0.001f) {
    GLuint t = tex_obter_larg(it->fundo, larg);
    float asp = t ? tex_aspecto(it->fundo) : 0.0f;
    float k = arte_chega(it->fundo, t && asp > 0.0f, SDL_GetTicks());
    if (k < 1.0f) arteItem(r, it, raioPx, a);
    if (k > 0.0f) gfx_arte_cover(r, t, asp, raioPx, 0, a * k);
    return;
  }
  arteItem(r, it, raioPx, a);
}
static void tvArte(GfxRect r, const AgItem *it, float raioPx, float a) { tvArteEm(r, it, raioPx, r.w, a); }
// A manchete entre aspas que cabe em `w`: o corte cai numa palavra e a aspa
// fecha depois das reticencias. Medida so quando a manchete ou a largura muda.
static const char *tvCitacao(const char *s, float w) {
  static char de[400], cab[416];
  static float deW;
  char lim[400];
  size_t n;
  snprintf(lim, sizeof lim, "%.390s", s);
  if (deW == w && !strcmp(de, lim)) return cab;
  snprintf(de, sizeof de, "%s", lim);
  deW = w;
  snprintf(cab, sizeof cab, "\xe2\x80\x9c%s\xe2\x80\x9d", de);
  n = strlen(lim);
  while (n > 0 && (float)txt_largura(TXT_VOD_26M, cab) > w) {
    while (n > 0 && lim[n - 1] != ' ') n--;
    while (n > 0 && lim[n - 1] == ' ') n--;
    lim[n] = 0;
    if (!n) { snprintf(cab, sizeof cab, "\xe2\x80\x9c%s\xe2\x80\x9d", de); break; }
    snprintf(cab, sizeof cab, "\xe2\x80\x9c%s\xe2\x80\xa6\xe2\x80\x9d", lim);
  }
  return cab;
}

// --- textos -----------------------------------------------------------------

// "Sab 14", "Qui 3/12" (outro mes leva o mes). Diferente de dataLinha, hoje
// tambem sai como dia: quem escreve "Hoje" e quem chama.
static void tvDia(const char *iso, char *dst, size_t tam) {
  char sem[32];
  const char *hj = agenda_hoje();
  int d = agenda_dia(iso), m = agenda_mes(iso);
  capital(sem, sizeof sem, i18n(agenda_semana_nome(agenda_semana(iso))));
  if (hj && (agenda_mes(hj) != m || agenda_ano(hj) != agenda_ano(iso))) snprintf(dst, tam, "%s %d/%d", sem, d, m);
  else snprintf(dst, tam, "%s %d", sem, d);
}
// Quanto falta. A prancha conta em dias ate a quarta semana ("em 18 dias");
// dali em diante vale agenda_falta (semanas e meses).
static void tvFalta(const char *iso, char *dst, size_t tam) {
  int d = agenda_dias(iso);
  if (d > 7 && d < 28) snprintf(dst, tam, i18n("em %d dias"), d);
  else agenda_falta(iso, dst, tam);
}
static void tvJunta(char *dst, size_t tam, const char *parte) {
  size_t u = strlen(dst);
  if (!parte || !parte[0] || u + 1 >= tam) return;
  snprintf(dst + u, tam - u, "%s%s", u ? " \xc2\xb7 " : "", parte);
}
static void tvEpisodio(const AgItem *it, char *dst, size_t tam) {
  dst[0] = 0;
  if (it->temporada > 0 && it->episodio > 0) snprintf(dst, tam, i18n("T%d E%d"), it->temporada, it->episodio);
}
// "Estreia" / "Final": o marco curto da linha.
static const char *tvSelo(const AgItem *it) {
  if (!strcmp(it->tipoEp, "premiere")) return i18n("Estreia");
  if (!strcmp(it->tipoEp, "finale")) return i18n("Final");
  return "";
}
// "Hoje" ou "Sab 14 · em 6 dias".
static void tvQuando(const AgItem *it, char *dst, size_t tam) {
  char parte[64];
  dst[0] = 0;
  if (!temData(it)) return;
  if (agenda_dias(it->dataProx) == 0) { snprintf(dst, tam, "%s", i18n("Hoje")); return; }
  tvDia(it->dataProx, dst, tam);
  tvFalta(it->dataProx, parte, sizeof parte);
  tvJunta(dst, tam, parte);
}
static void tvMeta(const AgItem *it, char *dst, size_t tam) {
  char ep[220];
  dst[0] = 0;
  if (temData(it)) {
    tvQuando(it, dst, tam);
    tvEpisodio(it, ep, sizeof ep);
    tvJunta(dst, tam, ep);
    tvJunta(dst, tam, it->rede);
    return;
  }
  // Sem data: o marco ja vai no selo; sem marco, a situacao da serie.
  if (!tvSelo(it)[0]) tvJunta(dst, tam, situacaoTxt(it));
  linhaEpisodio(it, ep, sizeof ep);
  tvJunta(dst, tam, ep);
  if (!dst[0] && !tvSelo(it)[0])
    snprintf(dst, tam, "%s", !it->titulo[0] && agenda_atualizando() ? i18n("Carregando…") : i18n("Sem data"));
}
// "T2 E3 · Paramount+ · 58 min", com o marco na frente quando `marco`.
static void tvDetalhe(const AgItem *it, int marco, char *dst, size_t tam) {
  char parte[220];
  dst[0] = 0;
  if (!temData(it)) { linhaEpisodio(it, parte, sizeof parte); tvJunta(dst, tam, parte); tvJunta(dst, tam, it->rede); return; }
  if (marco) {
    if (tvSelo(it)[0]) tvJunta(dst, tam, tvSelo(it));
    else if (agenda_marco(it, parte, sizeof parte)) tvJunta(dst, tam, parte);
  }
  tvEpisodio(it, parte, sizeof parte);
  tvJunta(dst, tam, parte);
  agenda_apoio(it, parte, sizeof parte);
  tvJunta(dst, tam, parte);
}
// "8 de novembro". O modelo com "de" e o do portugues e do espanhol; nos outros
// idiomas a ordem sai de idioma_data_curta com o mes por extenso.
static void tvDataLonga(int dia, int mes, char *dst, size_t tam) {
  int id = ajustes_idioma();
  const char *nome = idioma_mes_data(mes, agenda_mes_nome(mes));
  if (id == IDIOMA_PT || id == IDIOMA_PTPT || id == IDIOMA_ES) snprintf(dst, tam, "%d de %s", dia, nome);
  else idioma_data_curta(id, dia, nome, 0, dst, tam);
}
static const char *tvTituloDe(const AgItem *it) { return it->titulo[0] ? it->titulo : i18n("Série"); }

// --- medidas da lista -------------------------------------------------------

// Uma passada so: o y de cada linha e do rotulo de cada grupo. `alvo` mede com o
// foco ja assentado (e o que a rolagem persegue); sem ele, com as molas do quadro.
static void tvMedeLista(int alvo) {
  int i, n = agenda_n(), g = -1;
  float y = 28.0f;
  for (i = 0; i < n && i < AG_MAX; i++) {
    int gi = grupo(i);
    tvGrupoY[i] = -1.0f;
    if (gi != g) { if (i) y += 20.0f; tvGrupoY[i] = y; y += 44.0f; g = gi; }
    else y += 8.0f;
    tvLinhaY[i] = y;
    y += TV_LINHA + TV_FOCO * (alvo ? (i == foco ? 1.0f : 0.0f) : animFoco[i]);
  }
  tvDocH = y + 28.0f;
}
static float tvRolagem(float atual, float y0, float y1, float janela, float doc) {
  float max = doc - janela;
  if (y0 < atual) atual = y0;
  if (y1 > atual + janela) atual = y1 - janela;
  if (atual > max) atual = max;
  return atual < 0.0f ? 0.0f : atual;
}
#define TV_DIA_CARD 380.0f
#define TV_DIA_VAO  16.0f
static float tvDiaDoc(int eventos, int prox) {
  return (eventos ? (float)eventos * (TV_DIA_CARD + TV_DIA_VAO) : 47.0f) +
         (prox ? 64.0f + 77.0f * (float)prox - 10.0f + 32.0f : 12.0f);
}
// Quantos "Próximos lançamentos" o painel do dia mostra (ate tres).
static int tvDiaProx(void) {
  char iso[12];
  int i, n = 0;
  dataSelecionada(iso, sizeof iso);
  for (i = 0; i < agenda_n() && n < 3; i++) {
    const AgItem *it = agenda_lista(i);
    n += temData(it) && strcmp(it->dataProx, iso) > 0;
  }
  return n;
}
// Manchetes: a em foco tem 236 e as outras 92. O respiro do cartao em foco soma
// sempre 20, entao a lista nao muda de altura quando o foco anda.
#define TV_MAN_H    92.0f
#define TV_MAN_FOCO 236.0f
#define TV_MAN_VIS  5
static float tvManJanela(int n) {
  int v = n > TV_MAN_VIS ? TV_MAN_VIS : n;
  return TV_MAN_FOCO + (v > 1 ? 24.0f + (float)(v - 1) * TV_MAN_H + (float)(v - 2) * 4.0f : 0.0f);
}
static float tvManVao(int i, int n, float f) { return f * (i == 0 || i == n - 1 ? 20.0f : 10.0f); }
static float tvManYDe(int alvo, int n, int qual) {
  float y = 0.0f;
  int i;
  for (i = 0; i < qual; i++) {
    float f = alvo ? (i == notFoco) : tvManF[i], g = alvo ? (i + 1 == notFoco) : (i + 1 < n ? tvManF[i + 1] : 0.0f);
    y += TV_MAN_H + (TV_MAN_FOCO - TV_MAN_H) * f;
    if (i + 1 < n) y += 4.0f + tvManVao(i, n, f) + tvManVao(i + 1, n, g);
  }
  return y;
}

static void tvReiniciar(void) {
  memset(tvAbaF, 0, sizeof tvAbaF); memset(tvAcaoF, 0, sizeof tvAcaoF);
  memset(tvCelF, 0, sizeof tvCelF); memset(tvEvF, 0, sizeof tvEvF); memset(tvManF, 0, sizeof tvManF);
  tvListaViva = 1.0f;
  tvDiaY = tvDiaV = tvDiaAlvo = tvManY = tvManV = tvManAlvo = 0.0f;
  tvMesEra = tvDiaEra = -1; tvCtxEra = 0; tvAcaoFoco = 0; tvAcaoEncaixa = 1;
}
static float tvMola(float v, int ligado, float dt, int direto) {
  float alvo = ligado ? 1.0f : 0.0f;
  return direto ? alvo : anim_mola(v, alvo, dt, NV_MOLA_FOCO);
}
// O TAMANHO do foco, a parte da luz (movimento.h): passa um pouco do lugar e volta, e
// afunda no OK. Vai so no desenho; altura, largura de texto e vizinho usam a luz.
// `vao`: o espaco livre ate o vizinho, em px, que o crescimento nao invade.
static float tvEscala(float lado, float vao) { float e = 1.0f + vao / lado; return e < NV_FOCUS_SCALE ? e : NV_FOCUS_SCALE; }
static GfxRect tvGradeIlha(const TvArea *A);
static GfxRect tvCelulaR(GfxRect ilha, int c);
static GfxTransforma tvItemIni(GfxRect r, float tam) { return gfx_item_ini(r, tam > 0.0f ? tam : 1.0f); }
// As molas de foco e as rolagens da TV. Trocar de mes ou de dia nao desliza a
// grade (guia da Agenda, item 11): o conteudo funde no lugar.
static void tvAtualizar(float dt, int reduz) {
  int i, n = agenda_n(), mes = calAno * 12 + calMes, dia = mes * 32 + calDia;
  int outroMes = reduz || mes != tvMesEra, outroDia = reduz || dia != tvDiaEra;
  for (i = AG_CAB_LISTA; i <= AG_CAB_PROXIMO; i++) {
    tvAbaF[i] = tvMola(tvAbaF[i], focoCabecalho == i, dt, reduz);
    tvAbaT[i] = foco_vivo_escala(tvAbaT, i, focoCabecalho == i,
                                 i == AG_CAB_ANTERIOR || i == AG_CAB_PROXIMO ? NV_MOTION_FOCUS_CIRCLE : NV_FOCUS_SCALE);
  }
  tvListaViva = tvMola(tvListaViva, !focoCabecalho, dt, reduz);
  if (ctxAberto != tvCtxEra) {
    if (ctxAberto == 1 && !tvCtxEra) tvAcaoEncaixa = 1;
    if (ctxAberto == 2 && tvCtxEra == 1) {
      for (i = 0; i < NOT_MAX; i++) tvManF[i] = i == notFoco;
      tvManY = tvManV = tvManAlvo = 0.0f;
    }
    tvCtxEra = ctxAberto;
  }
  for (i = 0; i < AC_N; i++) {
    tvAcaoF[i] = tvMola(tvAcaoF[i], i == tvAcaoFoco, dt, reduz || tvAcaoEncaixa);
    tvAcaoT[i] = foco_vivo_escala(tvAcaoT, i, ctxAberto == 1 && i == tvAcaoFoco, 1.0f);   // linha larga: so afunda
  }
  tvManT = foco_vivo_toque(&tvManT, notFoco, ctxAberto == 2);
  tvLinhaT = foco_vivo_toque(&tvLinhaT, foco, !ctxAberto && !vistaMes && !focoCabecalho);
  tvFolhaM = reduz ? 1.0f : ctxAberto ? mov_mola_assenta(&tvFolhaV, tvFolhaM, 1.0f, dt, MOV_FOLHA)
                                      : mov_mola_assenta(&tvFolhaV, tvFolhaM, 0.0f, dt, MOV_SAIR);
  if (ctxAberto == 2) {
    const AgItem *it = agenda_lista(ctxItem);
    int nn = it ? noticias_n(it->imdb) : 0;
    for (i = 0; i < NOT_MAX; i++) tvManF[i] = tvMola(tvManF[i], i == notFoco, dt, reduz);
    if (nn > 0) {
      float y = tvManYDe(1, nn, notFoco), doc = tvManYDe(1, nn, nn);
      tvManAlvo = tvRolagem(tvManAlvo, y, y + TV_MAN_FOCO, tvManJanela(nn), doc);
    }
    tvManY = anim_mola2_reduzida(&tvManV, tvManY, tvManAlvo, dt, NV_MOLA2_SCROLL, reduz);
  }
  if (vistaMes) {
    TvArea A = tvArea();
    int qtd = eventosDoDia(NULL, 0), prox = tvDiaProx();
    GfxRect cel = tvCelulaR(tvGradeIlha(&A), 0);
    for (i = 0; i < 42; i++) {
      int fo = i == calCelula && !calPainel && !focoCabecalho;
      tvCelF[i] = tvMola(tvCelF[i], fo, dt, outroMes);
      tvCelT[i] = foco_vivo_escala(tvCelT, i, fo, tvEscala(cel.w, 12.0f));
    }
    for (i = 0; i < AG_MAX; i++) {
      int fo = calPainel && !focoCabecalho && i == calEvento;
      tvEvF[i] = tvMola(tvEvF[i], fo, dt, outroDia);
      tvEvT[i] = foco_vivo_escala(tvEvT, i, fo, tvEscala(TV_DIA_CARD, TV_DIA_VAO));
    }
    if (dia != tvDiaEra) tvDiaY = tvDiaV = tvDiaAlvo = 0.0f;
    // "Próximos lançamentos" nao recebe foco: quem o traz a vista e o ultimo
    // episodio do dia, que cabe inteiro junto com ele.
    { float y = calPainel ? (float)calEvento * (TV_DIA_CARD + TV_DIA_VAO) : 0.0f, doc = tvDiaDoc(qtd, prox);
      float y1 = calPainel && prox && calEvento == qtd - 1 ? doc : y + TV_DIA_CARD + 28.0f;
      tvDiaAlvo = tvRolagem(tvDiaAlvo, y, y1, A.h - 127.0f, doc); }
    tvDiaY = anim_mola2_reduzida(&tvDiaV, tvDiaY, tvDiaAlvo, dt, NV_MOLA2_SCROLL, reduz);
    tvMesEra = mes; tvDiaEra = dia;
    return;
  }
  tvMesEra = tvDiaEra = -1;
  if (n <= 0) { scrollY = velY = 0.0f; return; }
  { TvArea A = tvArea();
    float y0, y1, alvo;
    tvMedeLista(1);
    // O rotulo do grupo entra junto da primeira linha dele, e a linha em foco
    // para antes do veu do fim da lista.
    y0 = (tvGrupoY[foco] >= 0.0f ? tvGrupoY[foco] : tvLinhaY[foco]) - 28.0f;
    y1 = tvLinhaY[foco] + TV_LINHA + TV_FOCO + (foco == n - 1 ? 28.0f : 88.0f);
    alvo = tvRolagem(scrollY, y0, y1, A.h, tvDocH);
    scrollY = anim_mola2_reduzida(&velY, scrollY, alvo, dt, NV_MOLA2_SCROLL, reduz); }
}

// --- cabecalho --------------------------------------------------------------

// A borda direita do seletor: 20 px antes do relogio quando ele esta no canto
// direito, seja na pilula de repouso ou crescida por um aviso.
static float tvSeletorDir(void) {
  float dir = NV_TELA_W - TV_M, x, y, w, h;
  GfxRect r;
  if (!ajustes_relogio_ligado()) return dir;
  r = ilha_relogio_repouso();
  if (r.w > 0.0f && r.x > NV_TELA_W * 0.5f) dir = r.x - 20.0f;
  if (ilha_rect(&x, &y, &w, &h) && h <= 90.0f && x > NV_TELA_W * 0.5f && x - 20.0f < dir) dir = x - 20.0f;
  return dir;
}
static float tvSeletor(float xDir) {
  const char *rot[2] = { i18n("Lista"), i18n("Mês") };
  const int id[2] = { AG_CAB_LISTA, AG_CAB_MES };
  float w[2], x;
  const float vao = 4.0f, hSeg = REL_H - 2.0f * vao;   // o segmento a 4 da borda da capsula
  int k;
  for (k = 0; k < 2; k++) {
    int ativo = (id[k] == AG_CAB_MES) == (vistaMes != 0);
    float neg = tvLargura(TXT_VOD_26B, rot[k], TV_TINTA);
    w[k] = 56.0f + (ativo ? neg : anim_mistura(tvLargura(TXT_VOD_26S, rot[k], TV_APOIO), neg, tvAbaF[id[k]]));
  }
  x = xDir - (w[0] + w[1] + 3.0f * vao);
  tvCor((GfxRect){ x, REL_TOPO, w[0] + w[1] + 3.0f * vao, REL_H }, REL_H * 0.5f, TV_SEG, 1.0f);
  xDir = x;
  x += vao;
  for (k = 0; k < 2; k++) {
    int ativo = (id[k] == AG_CAB_MES) == (vistaMes != 0);
    float f = tvAbaF[id[k]];
    GfxRect r = { x, REL_TOPO + vao, w[k], hSeg };
    if (!ctxAberto) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCab, NULL, id[k], 0);
    GfxTransforma tr = tvItemIni(r, tvAbaT[id[k]]);
    if (ativo) tvCor(r, hSeg * 0.5f, TV_SEGON, 1.0f - f);
    tvCta(r, hSeg * 0.5f, f);
    tvPar(ativo ? TXT_VOD_26B : TXT_VOD_26S, ativo ? NV_C_GLASS_FG : TV_APOIO, TXT_VOD_26B, TV_TINTA, rot[k],
          x + 28.0f, REL_YC - 15.0f, w[k], f, 1.0f);
    gfx_transforma_por(tr);
    x += w[k] + vao;
  }
  return xDir;
}
static void tvCabecalho(const TvArea *A, int n) {
  char sub[240] = "";
  float selX = tvSeletor(tvSeletorDir()), w;
  int i, comData = 0;
  if (!menu_pilula_titulo()) tvTitulo(TXT_VOD_56B, i18n("Agenda"), -1.0f, A->x, MODAL21_FOLHA_TOPO, selX - A->x - 20.0f, 1.0f);
  for (i = 0; i < n; i++) if (temData(agenda_lista(i))) comData++;
  if (n) snprintf(sub, sizeof sub, i18n(comData == 1 ? "%d série com data confirmada · %d acompanhadas"
                                                     : "%d séries com data confirmada · %d acompanhadas"), comData, n);
  // Mes sem nenhuma serie: a grade continua (o foco mora nela) e a frase do
  // vazio, que na Lista tem lugar proprio, vai na linha da contagem.
  else if (vistaMes) snprintf(sub, sizeof sub, "%s", i18n("Salve uma série ou comece a assistir para ela aparecer aqui"));
  if (agenda_atualizando()) tvJunta(sub, sizeof sub, i18n("Carregando…"));
  w = tvTxt(TXT_VOD_26M, sub, TV_APOIO, A->x, MODAL21_FOLHA_TOPO + 74.0f, A->w, 1.0f);
  // No Mes o aviso de fonte nao tem coluna: segue na mesma linha da contagem.
  if (vistaMes) tvTxt(TXT_VOD_26M, avisoFonte(), NV_C_STATUS_YELLOW, A->x + w + 24.0f, MODAL21_FOLHA_TOPO + 74.0f, A->w - w - 24.0f, 1.0f);
}

// --- AG-01, AG-02: a serie em foco e a lista ---------------------------------

static void tvEsquerdaTexto(const TvArea *A, const AgItem *it, float a) {
  float w = 700.0f * A->k, y = TV_Y + 394.0f * A->k + 18.0f;
  const char *aviso = avisoFonte();
  char buf[400], parte[160];
  if (temData(it)) {
    tvDia(it->dataProx, buf, sizeof buf);
    if (agenda_dias(it->dataProx) == 0) tvJunta(buf, sizeof buf, i18n("Hoje"));
    else { tvFalta(it->dataProx, parte, sizeof parte); tvJunta(buf, sizeof buf, parte); }
  } else snprintf(buf, sizeof buf, "%s", i18n("Sem data prevista"));
  tvRotulo(buf, 1, A->x, y, w, a);
  tvTituloSerie(tvTituloDe(it), A->x, y + 37.0f, w, a);
  tvDetalhe(it, 1, buf, sizeof buf);
  if (!buf[0]) tvMeta(it, buf, sizeof buf);
  tvTxt(TXT_VOD_28M, buf, TV_CLARO, A->x, y + 106.0f, w, a);
  y += 158.0f;
  if (it->sinopse[0]) {
    float lead = sinopse_entrelinha(TXT_VOD_26R, 35.0f);
    int max = sinopse_linhas(TXT_VOD_26R, 35.0f, aviso ? 2 : 3);
    y += lead * (float)tvBloco(sinopse_estilo(TXT_VOD_26R), it->sinopse, TV_APOIO, A->x, y, w, lead, max, 0.0f, a) + 18.0f;
  }
  { const Noticia *nt = noticias_item(it->imdb, 0);
    if (nt && nt->titulo[0]) {
      tvIcone("aj_newspaper", A->x, y + 3.0f, 26.0f, TV_ROTULO, a);
      tvTxt(TXT_VOD_26M, tvCitacao(nt->titulo, w - 38.0f), NV_C_GLASS_FG_62, A->x + 38.0f, y, w - 38.0f, a);
      y += 49.0f;
    } }
  { float lw = tvLembrete(it, 0, A->x, y + 5.0f, w, a), x = A->x + (lw > 0.0f ? lw + 32.0f : 0.0f);
    if (tvComDicas()) {
      if (tvListaViva > 0.002f) tvDica("OK", NULL, i18n("Opções"), x, y, a * tvListaViva);
      if (tvListaViva < 0.998f) tvDica("OK", NULL, i18n("Trocar"), x, y, a * (1.0f - tvListaViva));
    }
    y += 40.0f + 18.0f; }
  if (aviso) tvBloco(TXT_VOD_26R, aviso, NV_C_STATUS_YELLOW, A->x, y, w, 31.0f, 2, 0.0f, a);
}
// Quanto o texto que chega ainda tem de subir, pela entrada dele (0..1).
static float tvSobe(float entra) {
  float u = 1.0f - tvLim(entra);
  return anim_politica_reduzida ? 0.0f : u * u * (float)NV_MOTION_TEXT_DY;
}
static void tvEsquerda(const TvArea *A) {
  const AgItem *it = arteCur.imdb[0] ? &arteCur : NULL;
  float t = arteT * arteT * (3.0f - 2.0f * arteT), ms = arteT * 240.0f;
  GfxRect art = { A->x, TV_Y, 700.0f * A->k, 394.0f * A->k };
  if (t < 1.0f && arteAnt.imdb[0]) tvArte(art, &arteAnt, TV_R_CARD, 1.0f);
  tvArte(art, it, TV_R_CARD, arteAnt.imdb[0] ? t : 1.0f);
  if (t < 1.0f && arteAnt.imdb[0]) {
    if (ms < 80.0f) tvEsquerdaTexto(A, &arteAnt, 1.0f - ms / 80.0f);
    if (it && ms > 80.0f) {   // o novo sobe ate o lugar, depois de o antigo sair
      GfxTransforma tr = gfx_transforma_ler();
      gfx_transformar_sobre(0.0f, 0.0f, 1.0f, 0.0f, tvSobe(tvLim((ms - 80.0f) / 160.0f)));
      tvEsquerdaTexto(A, it, tvLim((ms - 80.0f) / 160.0f));
      gfx_transforma_por(tr);
    }
  } else if (it) tvEsquerdaTexto(A, it, 1.0f);
}

// O ponto da linha no fio: hoje e o sinal com halo; os outros, um aro que
// acende quando a linha esta em foco.
static void tvPonto(float cx, float cy, int hoje, float f) {
  if (hoje) {
    tvSinal((GfxRect){ cx - 13.0f, cy - 13.0f, 26.0f, 26.0f }, TV_HALO_A);
    tvSinal((GfxRect){ cx - 7.0f, cy - 7.0f, 14.0f, 14.0f }, 1.0f);
    return;
  }
  { GfxRect r = { cx - 6.0f, cy - 6.0f, 12.0f, 12.0f };
    tvCor(r, 6.0f, NV_C_GLASS_SOLID, 1.0f);
    gfx_anel(r, 0.5f, 2.0f, GFX_TOK_RGB(TV_ROTULO), GFX_TOK_A(TV_ROTULO));
    tvCor(r, 6.0f, NV_C_GLASS_FG, f); }
}

static void tvLinha(const AgItem *it, GfxRect r, float f, float forma) {
  char meta[320];
  int sino = temChip(it);
  float tw = 152.0f + 24.0f * f;
  float x = r.x + 14.0f + tw + 20.0f, w = r.x + r.w - (sino ? 68.0f : 20.0f) - x;
  float y = floorf(r.y + (r.h - (71.0f + 3.0f * f)) * 0.5f + 0.5f);
  const char *selo = tvSelo(it);
  // A luz e a altura seguem `f`; a miniatura cresce com a mola do tamanho.
  float aw = 152.0f + 24.0f * forma, ah = 86.0f + 13.0f * forma;
  if (f > 0.002f) {
    tvCor(r, TV_R_CARD, TV_ROW, f * tvListaViva);
    tvCor(r, TV_R_CARD, TV_INFO, f * (1.0f - tvListaViva));
  }
  tvArteEm((GfxRect){ r.x + 14.0f, r.y + (r.h - ah) * 0.5f, aw, ah }, it, TV_R_PEQ, 176.0f, 1.0f);
  if (sino) {
    float ys = r.y + (r.h - 28.0f) * 0.5f;
    if (it->lembrete) tvIconeSinal("aj_bell-ring", r.x + r.w - 48.0f, ys, 28.0f, 1.0f);
    else tvIcone("aj_bell", r.x + r.w - 48.0f, ys, 28.0f, NV_C_GLASS_FG_38, 1.0f);
  }
  tvPar(TXT_VOD_30S, NV_C_GLASS_FG, TXT_VOD_32B, NV_C_GLASS_FG, tvTituloDe(it), x, y, w, f, 1.0f);
  y += 40.0f + 3.0f * f;
  tvMeta(it, meta, sizeof meta);
  if (selo[0]) {
    char s[64];
    float sw;
    snprintf(s, sizeof s, meta[0] ? "%s \xc2\xb7 " : "%s", selo);
    sw = tvTxtSinal(TXT_VOD_26B, s, x, y, w, 1.0f);
    x += sw; w -= sw;
  }
  { float claro = GFX_TOK_A(TV_CLARO), apoio = GFX_TOK_A(TV_APOIO);
    tvTxt(TXT_VOD_26M, meta, NV_C_GLASS_FG, x, y, w, apoio + (claro - apoio) * f); }
}

// O fim da lista: some quando nao ha mais nada abaixo.
static void tvVeuFim(GfxRect ilha, float falta) {
  const float pos[2] = { 0.0f, 1.0f };
  unsigned cor[2] = { NV_C_FLOW00_HERO_SCRIM_OPEN, tvAlfa(NV_C_FLOW00_HERO_SCRIM_90, falta / 40.0f) };
  if (falta <= 0.5f) return;
  gfx_degrade((GfxRect){ ilha.x, ilha.y + ilha.h - 88.0f, ilha.w, 88.0f }, TV_R_ILHA, 0, 2, pos, cor);
}

static GfxRect tvListaIlha(const TvArea *A) { return (GfxRect){ A->x + 740.0f * A->k, TV_Y, 1020.0f * A->k, A->h }; }
static void tvLista(const TvArea *A, int n) {
  GfxRect ilha = tvListaIlha(A);
  int i, semData = 0;
  float topo = ilha.y - scrollY, x = ilha.x + 60.0f, w = ilha.w - 84.0f;
  tvIlha(ilha);
  tvMedeLista(0);
  for (i = 0; i < n; i++) if (grupo(i) == 3) semData++;
  gfx_recorte(ilha.x, ilha.y, ilha.w, ilha.h);
  tvCor((GfxRect){ ilha.x + 39.0f, ilha.y, 2.0f, ilha.h }, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
  for (i = 0; i < n && i < AG_MAX; i++) {
    const AgItem *it = agenda_lista(i);
    GfxRect r = { x, topo + tvLinhaY[i], w, TV_LINHA + TV_FOCO * animFoco[i] };
    if (!it) continue;
    if (tvGrupoY[i] >= 0.0f) {
      float gy = topo + tvGrupoY[i];
      int g = grupo(i);
      if (gy + 31.0f > ilha.y && gy < ilha.y + ilha.h) {
        char rot[120];
        if (g == 3) snprintf(rot, sizeof rot, "%s \xc2\xb7 %d", i18n("Sem data prevista"), semData);
        else snprintf(rot, sizeof rot, "%s", g == 0 ? i18n("Hoje") : g == 1 ? i18n("Esta semana") : i18n("Mais tarde"));
        tvRotulo(rot, 0, ilha.x + 74.0f, gy, w - 14.0f, 1.0f);
      }
    }
    if (r.y + r.h < ilha.y || r.y > ilha.y + ilha.h) continue;
    if (!ctxAberto) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, ilha.y, ilha.y + ilha.h, ponteiroLinha, NULL, i, 0);
    { GfxTransforma tr = tvItemIni(r, i == foco ? tvLinhaT : 1.0f);
      tvLinha(it, r, animFoco[i], foco_vivo_forma(tvLinhaY, i, i == foco));
      gfx_transforma_por(tr); }
    tvPonto(ilha.x + 40.0f, r.y + r.h * 0.5f, temData(it) && agenda_dias(it->dataProx) == 0, animFoco[i]);
  }
  tvVeuFim(ilha, tvDocH - ilha.h - scrollY);
  gfx_sem_recorte();
}

// --- AG-11: vazia -----------------------------------------------------------

static void tvVazia(const TvArea *A) {
  static const float fy[3] = { 72.0f, 196.0f, 320.0f }, fo[3] = { 1.0f, 0.7f, 0.4f };
  static const float fw[3][2] = { { 300.0f, 460.0f }, { 260.0f, 400.0f }, { 220.0f, 340.0f } };
  GfxRect art = { A->x, TV_Y, 700.0f * A->k, 394.0f * A->k };
  GfxRect ilha = { A->x + 740.0f * A->k, TV_Y, 1020.0f * A->k, A->h };
  int i;
  tvCor(art, TV_R_CARD, TV_INFO, 1.0f);
  tvIcone("aj_bell", art.x + (art.w - 150.0f) * 0.5f, art.y + (art.h - 150.0f) * 0.5f, 150.0f, NV_C_GLASS_FG_32, 1.0f);
  if (!agenda_atualizando())
    tvBloco(TXT_VOD_40B, i18n("Salve uma série ou comece a assistir para ela aparecer aqui"),
            NV_C_GLASS_FG, A->x, art.y + art.h + 28.0f, art.w - 12.0f, 48.0f, 4, -0.5f, 1.0f);   // 12 = a quebra da prancha
  tvIlha(ilha);
  tvCor((GfxRect){ ilha.x + 39.0f, ilha.y, 2.0f, ilha.h }, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
  tvRotulo(i18n("Hoje"), 0, ilha.x + 74.0f, ilha.y + 28.0f, ilha.w - 98.0f, 1.0f);
  for (i = 0; i < 3; i++) {
    float x = ilha.x + 60.0f, y = ilha.y + fy[i];
    tvCor((GfxRect){ x + 14.0f, y + 9.0f, 152.0f, 86.0f }, TV_R_PEQ, TV_INFO, fo[i]);
    tvCor((GfxRect){ x + 186.0f, y + 26.0f, fw[i][0], 22.0f }, 8.0f, TV_CHIP, fo[i]);
    tvCor((GfxRect){ x + 186.0f, y + 62.0f, fw[i][1], 16.0f }, 8.0f, TV_INFO, fo[i]);
    tvPonto(ilha.x + 40.0f, y + 52.0f, i == 0, 0.0f);
  }
}

// --- a fusao do que troca de conteudo ----------------------------------------

// O mes, o dia e a vista (Lista/Mes) trocam fundindo: o velho some por baixo
// enquanto o novo cobre. Com a tecla repetindo o conteudo espera a tecla parar;
// quem responde na hora e o proprio dia em foco.
#define TV_FUSAO_VELHA 170.0f
#define TV_FUSAO_NOVA  230.0f
#define TV_FUSAO_CALMA 0.14f
typedef struct { int de, ate, quer; float ms, calma; unsigned q; } TvFusao;
static TvFusao tvFusVista, tvFusMes, tvFusDia;
static int tvFusMuda;             // desenhando a vista que sai
static float tvFusTxt = 1.0f;     // no mes: o texto troca em sequencia, as casas em fusao
static void tvFusaoPasso(TvFusao *u, int quer, int espera) {
  float dt = anim_dt_quadro;
  int nova = !u->q || anim_quadro_id - u->q > 12u || dt <= 0.0f;
  if (u->q == anim_quadro_id && u->q) return;
  u->q = anim_quadro_id;
  if (nova) { u->de = u->ate = u->quer = quer; u->ms = 1.0e6f; u->calma = 1.0f; return; }
  // Reduzido, a fusao inteira cabe em 120 ms.
  u->ms += dt * 1000.0f * (anim_politica_reduzida ? TV_FUSAO_NOVA / 120.0f : 1.0f);
  if (quer != u->quer) {
    // O primeiro passo depois de um descanso troca ja; os seguidos esperam.
    int seguido = espera && u->calma < TV_FUSAO_CALMA * 1.8f;
    u->quer = quer; u->calma = seguido ? 0.0f : TV_FUSAO_CALMA;
  } else u->calma += dt;
  if (!espera && u->quer != u->ate) u->calma = TV_FUSAO_CALMA;
  if (u->quer != u->ate && u->calma >= TV_FUSAO_CALMA) {
    if (u->ms > TV_FUSAO_VELHA * 0.5f) u->de = u->ate;
    u->ate = u->quer; u->ms = 0.0f; u->calma = 0.0f;
  }
}
static float tvFusVelha(const TvFusao *u) { return 1.0f - tvLim(u->ms / TV_FUSAO_VELHA); }
static float tvFusNova(const TvFusao *u) { float v = 1.0f - tvLim(u->ms / TV_FUSAO_NOVA); return 1.0f - v * v; }

// Desenha o conteudo do dia `chave` (ano*12+mes, *32+dia) no lugar do atual.
static void tvComDia(int chave, void (*pinta)(const TvArea *), const TvArea *A) {
  int a = calAno, m = calMes, d = calDia, mes = chave / 32 - 1;
  calAno = mes / 12; calMes = mes % 12 + 1; calDia = chave % 32;
  pinta(A);
  calAno = a; calMes = m; calDia = d;
}
// `texto`: o que sai e o que entra sao linhas no mesmo lugar. Sai em 80 ms e so
// entao entra em 160, subindo ate o lugar, para as duas datas nao se lerem uma por cima da outra. No mes
// so os numeros fazem isso (tvFusTxt): as casas ficam, senao a grade piscaria.
static void tvFundido(TvFusao *u, void (*pinta)(const TvArea *), const TvArea *A, int texto) {
  const float op = gfx_opacidade_grupo;
  const int antes = tvFusMuda;
  float velha = texto ? 1.0f - tvLim(u->ms / 80.0f) : tvFusVelha(u);
  if (velha > 0.0f && !antes) {
    gfx_opacidade_grupo = op * velha;
    tvFusMuda = 1;
    tvFusTxt = (1.0f - tvLim(u->ms / 80.0f)) / velha;
    tvComDia(u->de, pinta, A);
    tvFusMuda = antes;
  }
  { float nova = texto ? 0.0f : tvFusNova(u);
    tvFusTxt = nova > 0.0f ? tvLim((u->ms - 80.0f) / 160.0f) / nova : 1.0f; }
  gfx_opacidade_grupo = op * (texto ? tvLim((u->ms - 80.0f) / 160.0f) : tvFusNova(u));
  { GfxTransforma tr = gfx_transforma_ler();
    if (texto) gfx_transformar_sobre(0.0f, 0.0f, 1.0f, 0.0f, tvSobe((u->ms - 80.0f) / 160.0f));
    tvComDia(u->ate, pinta, A);
    gfx_transforma_por(tr); }
  tvFusTxt = 1.0f;
  gfx_opacidade_grupo = op;
}

// --- AG-03, AG-04: o mes ----------------------------------------------------

static void tvBotaoMes(int id, GfxRect r, const char *icone, const char *rot) {
  float f = tvAbaF[id];
  if (!ctxAberto) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCab, NULL, id, 0);
  GfxTransforma tr = tvItemIni(r, tvAbaT[id]);
  tvCor(r, 30.0f, TV_CHIP, 1.0f - f);
  tvCta(r, 30.0f, f);
  tvIconePar(icone, r.x + (rot ? 26.0f : 16.0f), r.y + 16.0f, 28.0f, TV_CLARO, TV_TINTA, f, 1.0f);
  if (rot) tvPar(TXT_VOD_26S, NV_C_GLASS_FG, TXT_VOD_26B, TV_TINTA, rot, r.x + 64.0f, r.y + 15.0f, r.w, f, 1.0f);
  gfx_transforma_por(tr);
}

static void tvCelula(GfxRect r, int c, const char *iso, int mesmoMes, const AgItem *it, int qtd) {
  const int txt[3] = { TV_SINAL_T };
  float f = tvFusMuda ? 0.0f : tvCelF[c], op = mesmoMes ? 1.0f : 0.35f;
  char num[12];
  int hoje = agenda_dias(iso) == 0;
  // O dia em foco cresce e o numero dele acende; o aro so com o contorno ligado.
  GfxTransforma tr = tvItemIni(r, tvFusMuda ? 1.0f : tvCelT[c]);
  if (f > 0.002f) gfx_sombra_caixa(r, TV_R_PEQ, 0.0f, 10.0f, 28.0f, tvAlfa(TV_SOMBRA, f));
  if (it) {
    const float pos[2] = { 0.0f, 0.62f };
    unsigned cor[2] = { tvAlfa(NV_C_FLOW00_HERO_SCRIM_70, op), NV_C_FLOW00_HERO_SCRIM_OPEN };
    tvArte(r, it, TV_R_PEQ, op);
    gfx_degrade(r, TV_R_PEQ, 0, 2, pos, cor);
    if (it->lembrete) tvIconeSinal("aj_bell-ring", r.x + r.w - 40.0f, r.y + 12.0f, 26.0f, op);
  } else if (mesmoMes) tvCor(r, TV_R_PEQ, TV_INFO, 1.0f);
  if (!it) tvCor(r, TV_R_PEQ, TV_ROW, f);
  snprintf(num, sizeof num, "%d", agenda_dia(iso));
  if (hoje) {
    TxtLinha l = txt_linha(TXT_VOD_26B, num, txt[0], txt[1], txt[2], 255);
    tvSinal((GfxRect){ r.x + 8.0f, r.y + 7.0f, 42.0f, 42.0f }, tvFusTxt);
    txt_desenhar_alpha(l, r.x + 29.0f - (float)l.w * 0.5f, r.y + 13.0f, tvFusTxt);
  } else if (f > 0.002f) {
    TxtLinha l = txt_linha(TXT_VOD_28S, num, tvR(TV_TINTA), tvG(TV_TINTA), tvB(TV_TINTA), 255);
    tvTxt(TXT_VOD_28S, num, it ? NV_C_TEXT_PRIMARY : TV_CLARO, r.x + 14.0f, r.y + 9.0f, 80.0f, tvFusTxt * (1.0f - f));
    tvCor((GfxRect){ r.x + 14.0f + (float)l.w * 0.5f - 21.0f, r.y + 9.0f + ((float)l.h - 42.0f) * 0.5f, 42.0f, 42.0f }, 21.0f, TV_CTA, f * tvFusTxt);
    txt_desenhar_alpha(l, r.x + 14.0f, r.y + 9.0f, f * tvFusTxt);
  } else tvTxt(TXT_VOD_28S, num, !mesmoMes ? NV_C_GLASS_FG_32 : it ? NV_C_TEXT_PRIMARY : TV_CLARO, r.x + 14.0f, r.y + 9.0f, 80.0f, tvFusTxt);
  if (qtd > 1) {
    snprintf(num, sizeof num, "+%d", qtd - 1);
    tvTxtDir(TXT_VOD_26B, num, NV_C_TEXT_PRIMARY, r.x + r.w - 14.0f, r.y + r.h - 40.0f, 80.0f, op * tvFusTxt);
  }
  if (c == calCelula && !tvFusMuda && f < 0.998f) gfx_anel(r, TV_R_PEQ / r.h, 2.0f, GFX_TOK_RGB(TV_ROTULO), GFX_TOK_A(TV_ROTULO) * (1.0f - f));
  if (f > 0.002f && ajustes_vidro_contorno()) gfx_anel(r, TV_R_PEQ / r.h, 4.0f, GFX_TOK_RGB(TV_CTA), f);
  gfx_transforma_por(tr);
}

static GfxRect tvGradeIlha(const TvArea *A) { return (GfxRect){ A->x, TV_Y, 1160.0f * A->k, A->h }; }
static GfxRect tvDiaIlha(const TvArea *A) { return (GfxRect){ A->x + 1200.0f * A->k, TV_Y, 560.0f * A->k, A->h }; }
static GfxRect tvCelulaR(GfxRect ilha, int c) {
  float cw = (ilha.w - 96.0f) / 7.0f, ch = (ilha.h - 210.0f) / 6.0f;
  return (GfxRect){ floorf(ilha.x + 28.0f + (float)(c % 7) * (cw + 40.0f / 6.0f) + 0.5f),
                    floorf(ilha.y + 152.0f + (float)(c / 7) * (ch + 6.0f) + 0.5f), cw, ch };
}
static float tvMesDir;            // onde o nome do mes acaba: o primeiro botao
static void tvGradeMes(const TvArea *A) {
  GfxRect ilha = tvGradeIlha(A);
  char datas[42][12], nome[64], rot[96];
  int cont[42] = { 0 }, ev[42], c, i, semana;
  capital(nome, sizeof nome, i18n(agenda_mes_nome(calMes)));
  idioma_mes_ano(ajustes_idioma(), nome, calAno, rot, sizeof rot);
  tvTitulo(TXT_VOD_40B, rot, -0.5f, ilha.x + 28.0f, ilha.y + 34.0f, tvMesDir - ilha.x - 48.0f, tvFusTxt);
  dataIso(calAno, calMes, 1, rot, sizeof rot);
  semana = agenda_semana(rot);
  if (semana < 0) semana = 0;
  for (c = 0; c < 42; c++) {
    int d = c - semana + 1, ano = calAno, mes = calMes;
    ev[c] = -1;
    if (d < 1) { if (--mes < 1) { mes = 12; --ano; } d += diasNoMes(ano, mes); }
    else if (d > diasNoMes(ano, mes)) { d -= diasNoMes(ano, mes); if (++mes > 12) { mes = 1; ++ano; } }
    dataIso(ano, mes, d, datas[c], sizeof datas[c]);
  }
  for (i = 0; i < agenda_n(); i++) {
    const AgItem *it = agenda_lista(i);
    if (!temData(it)) continue;
    for (c = 0; c < 42; c++)
      if (!strcmp(it->dataProx, datas[c])) { if (!cont[c]++) ev[c] = i; break; }
  }
  for (c = 0; c < 42; c++) {
    GfxRect r = tvCelulaR(ilha, c);
    int mesmoMes = agenda_mes(datas[c]) == calMes;
    // So os dias do mes: um dia vizinho trocaria o mes debaixo do cursor.
    if (mesmoMes && !ctxAberto) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroDia, NULL, c, 0);
    if (c != calCelula) tvCelula(r, c, datas[c], mesmoMes, ev[c] >= 0 ? agenda_lista(ev[c]) : NULL, cont[c]);
  }
  // O dia em foco por ultimo: ele cresce sobre os vizinhos.
  c = calCelula;
  if (c >= 0 && c < 42)
    tvCelula(tvCelulaR(ilha, c), c, datas[c], agenda_mes(datas[c]) == calMes, ev[c] >= 0 ? agenda_lista(ev[c]) : NULL, cont[c]);
}

static void tvGrade(const TvArea *A) {
  GfxRect ilha = tvGradeIlha(A);
  float dir = ilha.x + ilha.w - 28.0f;
  int c;
  tvIlha(ilha);
  { const char *hoje = i18n("Hoje");
    float hw = 90.0f + tvLargura(TXT_VOD_26S, hoje, NV_C_GLASS_FG), xp = dir - 60.0f, xh = xp - 10.0f - hw, xa = xh - 70.0f;
    tvMesDir = xa;
    tvBotaoMes(AG_CAB_ANTERIOR, (GfxRect){ xa, ilha.y + 28.0f, 60.0f, 60.0f }, "aj_chevron-left", NULL);
    tvBotaoMes(AG_CAB_HOJE, (GfxRect){ xh, ilha.y + 28.0f, hw, 60.0f }, "aj_calendar-check", hoje);
    tvBotaoMes(AG_CAB_PROXIMO, (GfxRect){ xp, ilha.y + 28.0f, 60.0f, 60.0f }, "aj_chevron-right", NULL); }
  for (c = 0; c < 7; c++)
    tvRotulo(i18n(agenda_semana_nome(c)), 0, tvCelulaR(ilha, c).x + 14.0f, ilha.y + 108.0f, tvCelulaR(ilha, c).w - 14.0f, 1.0f);
  if (!tvFusMuda) tvFusaoPasso(&tvFusMes, (calAno * 12 + calMes) * 32 + 1, 0);
  tvFundido(&tvFusMes, tvGradeMes, A, 0);
}

// --- AG-05: o painel do dia --------------------------------------------------

static void tvLancamento(const AgItem *it, GfxRect r, float f) {
  char det[240];
  float w = r.w - 32.0f;
  if (f > 0.002f) gfx_sombra_caixa(r, TV_R_CARD, 0.0f, 10.0f, 28.0f, tvAlfa(TV_SOMBRA, f));
  tvCor(r, TV_R_CARD, TV_INFO, 1.0f - f);
  tvCor(r, TV_R_CARD, TV_ROW, f);
  tvArte((GfxRect){ r.x + 16.0f, r.y + 16.0f, w, 208.0f }, it, TV_R_PEQ, 1.0f);
  tvTxt(TXT_VOD_34B, tvTituloDe(it), NV_C_GLASS_FG, r.x + 16.0f, r.y + 236.0f, w, 1.0f);
  tvDetalhe(it, 1, det, sizeof det);
  tvTxt(TXT_VOD_26M, det, TV_CLARO, r.x + 16.0f, r.y + 281.0f, w, 1.0f);
  tvLembrete(it, 0, r.x + 16.0f, r.y + 329.0f, w - (f > 0.002f ? 200.0f : 0.0f), 1.0f);
  if (f > 0.002f && tvComDicas())
    tvDica("OK", NULL, i18n("Opções"), r.x + r.w - 16.0f - tvDicaLargura("OK", i18n("Opções")), r.y + 324.0f, f);
}

static void tvPainelDiaCorpo(const TvArea *A) {
  static const char *const DIAS[7] = { "domingo", "segunda-feira", "terça-feira", "quarta-feira",
                                       "quinta-feira", "sexta-feira", "sábado" };
  GfxRect p = tvDiaIlha(A);
  float x = p.x + 28.0f, w = p.w - 56.0f, topo = p.y + 127.0f, y, fim = p.y + p.h;
  int itens[AG_MAX], qtd = eventosDoDia(itens, AG_MAX), i, s, prox = 0;
  char iso[12], rot[120];
  dataSelecionada(iso, sizeof iso);
  s = agenda_semana(iso);
  snprintf(rot, sizeof rot, "%s", s >= 0 && s < 7 ? i18n(DIAS[s]) : "");
  if (agenda_dias(iso) == 0) tvJunta(rot, sizeof rot, i18n("Hoje"));
  tvRotulo(rot, agenda_dias(iso) == 0, x, p.y + 28.0f, w, 1.0f);
  tvDataLonga(calDia, calMes, rot, sizeof rot);
  tvTitulo(TXT_VOD_40B, rot, -0.5f, x, p.y + 63.0f, w, 1.0f);
  gfx_recorte(p.x, topo - 8.0f, p.w, fim - topo + 8.0f);
  y = topo - tvDiaY;
  if (qtd > AG_MAX) qtd = AG_MAX;
  for (i = 0; i < qtd; i++, y += TV_DIA_CARD + TV_DIA_VAO) {
    GfxRect r = { x, y, w, TV_DIA_CARD };
    const AgItem *it = agenda_lista(itens[i]);
    if (!it || r.y + r.h < topo - 8.0f || r.y > fim) continue;
    if (!ctxAberto) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, fim, ponteiroEvento, NULL, i, 0);
    { GfxTransforma tr = tvItemIni(r, tvFusMuda ? 1.0f : tvEvT[i]);
      tvLancamento(it, r, tvFusMuda ? 0.0f : tvEvF[i]);
      gfx_transforma_por(tr); }
  }
  if (!qtd) {
    snprintf(rot, sizeof rot, i18n("%d episódios"), 0);
    tvTxt(TXT_VOD_26M, rot, TV_APOIO, x, y, w, 1.0f);
    y += 47.0f;
  }
  // Os tres seguintes ao dia escolhido, na ordem da propria Agenda.
  for (i = 0; i < agenda_n() && prox < 3; i++) {
    const AgItem *it = agenda_lista(i);
    float yi = y + 64.0f + 77.0f * (float)prox;
    if (!temData(it) || strcmp(it->dataProx, iso) <= 0) continue;
    if (!prox) {
      tvCor((GfxRect){ x, y, w, 1.0f }, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
      tvRotulo(i18n("Próximos lançamentos"), 0, x, y + 17.0f, w, 1.0f);
    }
    prox++;
    if (yi > fim) continue;
    tvCartaz(it, (GfxRect){ x, yi + 1.0f, 44.0f, 66.0f }, 8.0f, 1.0f);
    tvTxt(TXT_VOD_28S, tvTituloDe(it), NV_C_GLASS_FG, x + 60.0f, yi, w - (it->lembrete ? 102.0f : 60.0f), 1.0f);
    tvQuando(it, rot, sizeof rot);
    tvTxt(TXT_VOD_26M, rot, TV_APOIO, x + 60.0f, yi + 36.0f, w - (it->lembrete ? 102.0f : 60.0f), 1.0f);
    if (it->lembrete) tvIconeSinal("aj_bell-ring", x + w - 26.0f, yi + 21.0f, 26.0f, 1.0f);
  }
  tvVeuFim(p, y + (prox ? 64.0f + 77.0f * (float)prox - 10.0f : 0.0f) - fim);
  gfx_sem_recorte();
}

static void tvPainelDia(const TvArea *A) {
  tvIlha(tvDiaIlha(A));
  if (!tvFusMuda) tvFusaoPasso(&tvFusDia, (calAno * 12 + calMes) * 32 + calDia, !calPainel);
  tvFundido(&tvFusDia, tvPainelDiaCorpo, A, 1);
}

// --- AG-06, AG-07: o modal da serie -------------------------------------------

static GfxRect tvModalR(float w, float h) {
  float dy = anim_politica_reduzida ? 0.0f : (1.0f - tvFolhaM) * (float)NV_MOTION_ENTER_DY;
  return (GfxRect){ (NV_TELA_W - w) * 0.5f, floorf((NV_TELA_H - h) * 0.5f) + dy, w, h };
}

// Onde assistir: os provedores que a ficha do catalogo ja carrega (assinatura,
// aluguel, compra). Nenhum pedido novo; sem dado, a secao nao aparece. Relida
// so quando muda a serie ou o catalogo.
static struct { char id[24]; unsigned rev; int n, lido; char nome[6][64]; } tvOnde;
static void tvOndePor(const char *lista) {
  while (lista && *lista && tvOnde.n < 6) {
    const char *fim = strpbrk(lista, ",|");
    size_t k = fim ? (size_t)(fim - lista) : strlen(lista);
    char um[64];
    int i;
    while (k && *lista == ' ') { lista++; k--; }
    if (k >= sizeof um) k = sizeof um - 1;
    memcpy(um, lista, k); um[k] = 0;
    for (i = 0; i < tvOnde.n; i++) if (!strcmp(tvOnde.nome[i], um)) break;
    if (um[0] && i == tvOnde.n) snprintf(tvOnde.nome[tvOnde.n++], sizeof um, "%s", um);
    if (!fim) break;
    lista = fim + 1;
  }
}
static void tvOndeLer(const char *imdb) {
  static CatItem ci;
  unsigned rev = cat_revisao();
  if (tvOnde.lido && tvOnde.rev == rev && !strcmp(tvOnde.id, imdb)) return;
  memset(&tvOnde, 0, sizeof tvOnde);
  tvOnde.lido = 1; tvOnde.rev = rev;
  snprintf(tvOnde.id, sizeof tvOnde.id, "%s", imdb);
  if (!cat_copiar_por_id(imdb, "series", &ci)) return;
  tvOndePor(ci.provNome); tvOndePor(ci.alugNome); tvOndePor(ci.compNome);
}

static float tvChega = 1.0f;   // 0..1 desde que os episodios chegaram com a folha ja aberta
static void tvEpisodios(const AgItem *it, const AgModal *m, float x, float y, float w, float a) {
  const float sai = a * (1.0f - tvLim(tvChega / 0.4f));
  const char *desde = agenda_lembrete_desde(it->imdb);
  char rot[160], resumo[64] = "";
  int i, vistos = 0, sabidos = 0, comNota = 0;
  float rw;
  if (it->lembrete && desde[0]) {
    char d[32];
    dataCurtaIso(desde, d, sizeof d);
    snprintf(rot, sizeof rot, i18n("Lançados desde o lembrete · %s"), d);
  } else snprintf(rot, sizeof rot, "%s", i18n("Últimos episódios"));
  rw = tvRotulo(rot, 0, x, y, w, a);
  for (i = 0; i < m->n; i++) {
    if (m->eps[i].visto >= 0) sabidos++;
    if (m->eps[i].visto == 1) vistos++;
    if (m->eps[i].nota > 0) comNota = 1;
  }
  if (m->estado == AG_HIST_PRONTO && m->n > 0 && sabidos == m->n) {
    snprintf(resumo, sizeof resumo, i18n("%d de %d assistidos"), vistos, m->n);
    if (rw + 24.0f + tvLargura(TXT_VOD_26M, resumo, TV_APOIO) <= w)
      tvTxtDir(TXT_VOD_26M, resumo, TV_APOIO, x + w, y, w, a);
  }
  y += 45.0f;
  const int vindo = m->estado == AG_HIST_BUSCANDO || m->estado == AG_HIST_NADA;
  if (vindo || sai > 0.002f) {   // o esqueleto sai antes de a lista acender no lugar dele
    const float ae = vindo ? a : sai;
    tvTxt(TXT_VOD_28M, i18n("Carregando episódios…"), TV_APOIO, x, y + 12.0f, w, ae);
    for (i = 1; i < AG_HIST_VIS; i++) {
      GfxRect sk = { x + 42.0f, y + 58.0f * (float)i + 20.0f, (w - 42.0f) * (i % 3 == 1 ? 0.62f : 0.78f), 18.0f };
      gfx_esqueleto(sk, 0.5f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, ae);
    }
    return;
  }
  a *= tvLim((tvChega - 0.4f) / 0.6f);
  if (m->estado == AG_HIST_FALHOU || m->n == 0) {
    const char *msg = m->estado == AG_HIST_FALHOU ? i18n("Não foi possível carregar os episódios.")
                    : it->lembrete ? i18n("Nada foi lançado desde o lembrete.") : i18n("Nenhum episódio lançado ainda.");
    tvIcone(m->estado == AG_HIST_FALHOU ? "aj_circle-alert" : "aj_calendar-clock", x, y + 158.0f, 32.0f, TV_ROTULO, a);
    tvTxt(TXT_VOD_28M, msg, TV_APOIO, x + 46.0f, y + 157.0f, w - 46.0f, a);
    return;
  }
  for (i = 0; i < m->n; i++, y += 58.0f) {
    const AgEp *e = &m->eps[i];
    char cod[24], dia[32];
    float dir = x + (comNota ? w - 92.0f : w), dw;
    // O circulo so existe quando o mapa de vistos sabe: vazio nao visto, com o
    // visto quando ja foi. Ninguem sabe = nada, em vez de afirmar que nao viu.
    if (e->visto >= 0)
      tvIcone(e->visto ? "aj_circle-check" : "aj_circle", x, y + 16.0f, 26.0f, e->visto ? TV_CLARO : NV_C_GLASS_FG_38, a);
    snprintf(cod, sizeof cod, i18n("T%dE%d"), e->temporada, e->episodio);
    tvTxt(TXT_VOD_26B, cod, TV_APOIO, x + 42.0f, y + 14.0f, 104.0f, a);
    dataCurtaIso(e->data, dia, sizeof dia);
    dw = tvTxtDir(TXT_VOD_26M, dia, TV_APOIO, dir, y + 14.0f, 200.0f, a);
    tvTxt(TXT_VOD_28S, e->nome[0] ? e->nome : cod, e->visto == 1 ? TV_APOIO : NV_C_GLASS_FG, x + 154.0f, y + 12.0f,
          dir - dw - 16.0f - x - 154.0f, a);
    if (e->nota > 0) {
      char nota[12];
      unsigned tok = e->nota >= 90 ? NV_C_MINT : TV_CLARO;
      GfxRect r = { x + w - 76.0f, y + 9.0f, 76.0f, 40.0f };
      snprintf(nota, sizeof nota, idioma_ponto_decimal(ajustes_idioma()) ? "%d.%d" : "%d,%d", e->nota / 10, e->nota % 10);
      tvCor(r, 20.0f, TV_CHIP, a);
      tvTxt(TXT_VOD_26B, nota, tok, r.x + (r.w - tvLargura(TXT_VOD_26B, nota, tok)) * 0.5f, r.y + 5.0f, r.w, a);
    }
  }
}

static void tvModalSerie(const AgItem *it, float a) {
  static const char *const ICONE[AC_N] = { "aj_play", "aj_tv", "aj_newspaper", "aj_check-check", "aj_bell-plus" };
  GfxRect r = tvModalR(1320.0f, 746.0f);
  float x = r.x + 44.0f, y = r.y + 44.0f, tx = x + 152.0f, xe = x + 658.0f, we = 574.0f;
  char buf[260], parte[80];
  AgModal m;
  int i;
  montaModal(it, &m);
  if (ctxFoco >= m.nAc) ctxFoco = m.nAc > 0 ? m.nAc - 1 : 0;
  tvAcaoFoco = m.nAc > 0 ? m.ac[ctxFoco] : 0;
  { // Os episodios podem chegar com a folha ainda abrindo e por "Assistir" na
    // frente da lista: o foco ja nasce nele, sem passar pela acao de baixo.
    static int nAcAntes;
    if (tvFolhaA < 0.999f && m.nAc != nAcAntes) tvAcaoEncaixa = 1;
    nAcAntes = m.nAc; }
  // Com a folha ja aberta, o que chega entra em fusao e as acoes abrem o lugar.
  static float de[AC_N], em[AC_N];   // a linha de onde cada acao parte e onde esta; -1 = nao estava
  static int linhaAntes[AC_N], vindoAntes;
  const int vindo = m.estado == AG_HIST_BUSCANDO || m.estado == AG_HIST_NADA;
  int linha[AC_N], mudou = 0;
  for (i = 0; i < AC_N; i++) linha[i] = -1;
  for (i = 0; i < m.nAc; i++) linha[m.ac[i]] = i;
  for (i = 0; i < AC_N; i++) mudou |= linha[i] != linhaAntes[i];
  tvChega = fusao_rampa(tvChega, 1.0f, anim_dt_quadro, anim_politica_reduzida ? (float)NV_MOTION_FADE_REDUCED_MS : 240.0f);
  if (tvAcaoEncaixa || vindo) tvChega = 1.0f;
  else if (mudou || vindoAntes) {
    tvChega = 0.0f;
    for (i = 0; i < AC_N; i++) de[i] = linhaAntes[i] < 0 ? -1.0f : em[i];
  }
  for (i = 0; i < AC_N; i++) {
    linhaAntes[i] = linha[i];
    em[i] = tvChega >= 1.0f || anim_politica_reduzida || de[i] < 0.0f ? (float)linha[i]
          : anim_mistura(de[i], (float)linha[i], anim_suave(tvChega));
  }
  vindoAntes = vindo;
  if (tvAcaoEncaixa) { for (i = 0; i < AC_N; i++) tvAcaoF[i] = i == tvAcaoFoco; tvAcaoEncaixa = 0; }
  tvModalFundo(r, a);

  tvCartaz(it, (GfxRect){ x, y, 128.0f, 188.0f }, TV_R_PEQ, a);
  tvTituloSerie(tvTituloDe(it), tx, y + 7.0f, 458.0f, a);
  snprintf(buf, sizeof buf, "%s", i18n("Série"));
  tvJunta(buf, sizeof buf, it->rede);
  tvRotulo(buf, 0, tx, y + 76.0f, 458.0f, a);
  if (temData(it)) {
    tvEpisodio(it, buf, sizeof buf);
    tvQuando(it, parte, sizeof parte);
    tvJunta(buf, sizeof buf, parte);
  } else tvMeta(it, buf, sizeof buf);
  tvTxt(TXT_VOD_26M, buf, TV_CLARO, tx, y + 113.0f, 458.0f, a);
  tvLembrete(it, 1, tx, y + 150.0f, 458.0f, a);

  for (i = 0; i < m.nAc; i++) {
    int ac = m.ac[i];
    float f = tvAcaoF[ac];
    GfxTransforma tr;
    float al = tvChega < 1.0f && de[ac] < 0.0f ? a * tvLim((tvChega - 0.4f) / 0.6f) : a;
    GfxRect l = { x, y + 216.0f + 76.0f * em[ac], 610.0f, 70.0f };
    const char *rot = rotuloAcao(it, &m, ac, buf, sizeof buf);
    const char *ic = ac == AC_LEMBRETE && it->lembrete ? "aj_bell-off" : ICONE[ac];
    if (a > 0.99f && ctxAberto == 1) ponteiro_alvo(l.x, l.y, l.w, l.h, ponteiroAcao, NULL, i, 0);
    tr = tvItemIni(l, tvAcaoT[ac]);
    tvCta(l, 20.0f, f * al);
    tvIconePar(ic, l.x + 22.0f, l.y + 21.0f, 28.0f, TV_APOIO, TV_TINTA, f, al);
    tvPar(TXT_VOD_28S, TV_CLARO, TXT_VOD_28B, TV_TINTA, rot, l.x + 66.0f, l.y + 18.0f, l.w - 88.0f, f, al);
    gfx_transforma_por(tr);
  }

  tvEpisodios(it, &m, xe, y, we, a);
  tvOndeLer(it->imdb);
  if (tvOnde.n > 0) {
    float cx = xe;
    tvCor((GfxRect){ xe, y + 407.0f, we, 1.0f }, 0.0f, NV_C_GLASS_DIVIDER, a);
    tvRotulo(i18n("Onde assistir"), 0, xe, y + 422.0f, we, a);
    for (i = 0; i < tvOnde.n; i++) {
      float lw = tvLargura(TXT_VOD_26S, tvOnde.nome[i], TV_CLARO) + 70.0f;
      if (cx + lw > xe + we) { if (i) continue; lw = we; }
      tvCor((GfxRect){ cx, y + 467.0f, lw, 48.0f }, 24.0f, TV_CHIP, a);
      tvIcone("aj_tv", cx + 18.0f, y + 479.0f, 24.0f, TV_APOIO, a);
      tvTxt(TXT_VOD_26S, tvOnde.nome[i], TV_CLARO, cx + 52.0f, y + 476.0f, lw - 70.0f, a);
      cx += lw + 10.0f;
    }
  }
  if (tvComDicas()) tvDica(NULL, "aj_arrow-left", i18n("Voltar"), x, r.y + r.h - 84.0f, a);
}

// --- AG-08: as manchetes -------------------------------------------------------

// A capa da materia: a foto que a leitura ja trouxe; vindo, o lugar dela; sem
// foto, o monograma do veiculo.
static void tvCapa(const NoticiaTexto *nx, int est, int vindo, const char *veiculo, GfxRect r, float a) {
  const char *img = nx ? nx->l.imagem : "";
  GLuint t = img[0] ? tex_obter_larg(img, r.w) : 0;
  float asp = t ? tex_aspecto(img) : 0.0f;
  float k = arte_chega(img, t && asp > 0.0f, SDL_GetTicks());
  if (k > 0.0f) {
    if (k < 1.0f) tvCor(r, TV_R_PEQ, TV_CARTA, a);
    gfx_arte_cover(r, t, asp, TV_R_PEQ, 0, a * k);
    return;
  }
  if (vindo || est == NTC_BUSCANDO || (img[0] && !tex_falhou(img))) {
    gfx_esqueleto(r, TV_R_PEQ / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
    return;
  }
  tvCor(r, TV_R_PEQ, TV_CARTA, a);
  tvMonograma(veiculo, r.x + (r.w - 96.0f) * 0.5f, r.y + (r.h - 96.0f) * 0.5f, 96.0f, TV_R_CARD, TXT_VOD_48B, a);
}

// `vivo` = a manchete em foco. A que acabou de perder o foco passa por aqui com
// 0 enquanto encolhe: mostra o que ja tinha, sem pedir pagina nem mexer no
// portao do trecho, que ja e da nova.
static void tvMancheteFoco(const Noticia *nt, const char *sub, GfxRect r, int vivo, float a) {
  int est = NTC_NADA, antes, linhas, k;
  const NoticiaTexto *nx;
  const char *trecho = NULL;
  float tx = r.x + 338.0f, tw = r.w - 358.0f, y, th;
  Uint32 parado = SDL_GetTicks() - notDesde;
  // A pagina so e pedida quando o foco para (AGN_ESPERA_MS): e a mesma que o
  // OK abre, entao nada e baixado a toa.
  if (vivo && nt->link[0] && parado >= AGN_ESPERA_MS) noticia_pedir(nt->link);
  nx = nt->link[0] ? noticia_texto(nt->link, &est) : NULL;
  if (nx && est == NTC_PRONTA) trecho = nx->l.resumo[0] ? nx->l.resumo : nx->l.n ? nx->l.par[0] : NULL;
  { int vindo = nt->link[0] && (est == NTC_BUSCANDO || (est == NTC_NADA && (!vivo || parado < AGN_ESPERA_MS + 50u)));
    int comTrecho = vindo || (trecho && trecho[0]);
    tvCapa(nx, est, vindo, nt->fonte, (GfxRect){ r.x + 20.0f, r.y + 20.0f, 294.0f, 196.0f }, a);
    linhas = agendaui_sinopse_linhas(TXT_VOD_30B, nt->titulo, tw, 2, tvR(NV_C_GLASS_FG), tvG(NV_C_GLASS_FG), tvB(NV_C_GLASS_FG));
    th = 39.0f + 36.6f * (float)linhas + (comTrecho ? 76.0f : 0.0f);
    y = r.y + floorf((r.h - th) * 0.5f);
    tvTxt(TXT_VOD_26S, sub, TV_CLARO, tx, y, tw, a);
    tvBloco(TXT_VOD_30B, nt->titulo, NV_C_GLASS_FG, tx, y + 39.0f, tw, 36.6f, 2, 0.0f, a);
    y += 47.0f + 36.6f * (float)linhas;
    if (trecho && trecho[0] && !vivo) tvBloco(TXT_VOD_26R, trecho, TV_APOIO, tx, y, tw, 33.8f, 2, 0.0f, a);
    else if (trecho && trecho[0]) {
      float ga = a * notTrechoA;
      antes = txt_pendentes;
      tvBloco(TXT_VOD_26R, trecho, TV_APOIO, tx, y, tw, 33.8f, 2, 0.0f, ga > NV_TXTGATE_AQUECER ? ga : NV_TXTGATE_AQUECER);
      notTrechoA = textogate_passo(&notTrechoGate, txt_pendentes - antes, SDL_GetTicks());
    } else {
      if (vivo) { textogate_reiniciar(&notTrechoGate); notTrechoA = 0.0f; }
      if (vindo) for (k = 0; k < 2; k++)
        gfx_esqueleto((GfxRect){ tx, y + 33.8f * (float)k + 9.0f, tw * (k ? 0.58f : 0.9f), 16.0f }, 0.5f,
                      NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
    } }
}

static void tvManchetes(const AgItem *it, float a) {
  int n = noticias_n(it->imdb), i;
  float janela = n > 0 ? tvManJanela(n) : TV_MAN_H, topo, y;
  long long agora = (long long)time(NULL);
  GfxRect r;
  char buf[200];
  if (n > NOT_MAX) n = NOT_MAX;
  r = tvModalR(1160.0f, 163.0f + janela + 100.0f);
  tvModalFundo(r, a);
  tvTitulo(TXT_VOD_48B, tvTituloDe(it), -1.0f, r.x + 44.0f, r.y + 44.0f, 1072.0f, a);
  tvRotulo(i18n("Últimas notícias · Google News"), 0, r.x + 44.0f, r.y + 108.0f, 800.0f, a);
  if (n > 0) {
    snprintf(buf, sizeof buf, i18n(n == 1 ? "%d artigo" : "%d artigos"), n);
    tvTxtDir(TXT_VOD_26M, buf, TV_APOIO, r.x + r.w - 44.0f, r.y + 108.0f, 240.0f, a);
  }
  topo = r.y + 163.0f;
  if (n <= 0) {
    int resp = noticias_respondeu(it->imdb);
    tvIcone(resp ? "aj_newspaper" : "aj_search", r.x + 44.0f, topo + 30.0f, 32.0f, TV_ROTULO, a);
    tvTxt(TXT_VOD_28M, resp ? i18n("Nada publicado recentemente sobre este título.") : i18n("Procurando…"),
          TV_APOIO, r.x + 90.0f, topo + 29.0f, 1026.0f, a);
  } else {
    if (notFoco >= n) notFoco = n - 1;
    gfx_recorte(r.x, topo, r.w, janela);
    y = topo - tvManY;
    for (i = 0; i < n; i++) {
      const Noticia *nt = noticias_item(it->imdb, i);
      float f = tvManF[i], g = i + 1 < n ? tvManF[i + 1] : 0.0f;
      GfxRect c = { r.x + 44.0f, y, 1072.0f, TV_MAN_H + (TV_MAN_FOCO - TV_MAN_H) * f };
      y += c.h + 4.0f + tvManVao(i, n, f) + tvManVao(i + 1, n, g);
      if (!nt || c.y + c.h < topo || c.y > topo + janela) continue;
      if (a > 0.99f && ctxAberto == 2)
        ponteiro_alvo_faixa(c.x, c.y, c.w, c.h, topo, topo + janela, ponteiroManchete, NULL, i, 0);
      snprintf(buf, sizeof buf, "%s", nt->fonte);
      { char q[48]; noticias_quando(nt, agora, q, sizeof q); tvJunta(buf, sizeof buf, q); }
      GfxTransforma tr = tvItemIni(c, i == notFoco ? tvManT : 1.0f);
      tvCor(c, TV_R_CARD, TV_ROW, f * a);
      // O resumo sai cedo e o cartao aberto entra por cima do fim dele.
      if (f > 0.25f) tvMancheteFoco(nt, buf, c, i == notFoco, a * tvLim((f - 0.25f) / 0.75f));
      if (f < 0.5f) {
        float s = a * tvLim(1.0f - f * 2.0f);
        tvMonograma(nt->fonte, c.x + 20.0f, c.y + 18.0f, 56.0f, 28.0f, TXT_VOD_26B, s);
        tvTxt(TXT_VOD_28S, nt->titulo, NV_C_GLASS_FG, c.x + 96.0f, c.y + 13.0f, 956.0f, s);
        tvTxt(TXT_VOD_26M, buf, TV_APOIO, c.x + 96.0f, c.y + 49.0f, 956.0f, s);
      }
      gfx_transforma_por(tr);
    }
    gfx_sem_recorte();
  }
  if (tvComDicas()) {
    float x = r.x + 44.0f, yd = r.y + r.h - 76.0f;
    if (n > 0) x += tvDica("OK", NULL, i18n("Ler"), x, yd, a) + 32.0f;
    tvDica(NULL, "aj_arrow-left", i18n("Voltar"), x, yd, a);
  }
}

// --- AG-09, AG-10: o artigo ----------------------------------------------------

static void tvQr(const char *url, float x, float y, float lado, float a) {
  GLuint q = qrTextura(url);
  tvCor((GfxRect){ x, y, lado, lado }, TV_R_PEQ, NV_C_TEXT_PRIMARY, a);
  if (q) gfx_rect((GfxRect){ x + 10.0f, y + 10.0f, lado - 20.0f, lado - 20.0f }, q, GFX_SNAP, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0, a);
}

static void tvArtigoTexto(const Noticia *nt, const NoticiaTexto *nx, int est, const char *veiculo,
                          const char *quando, const char *qrUrl, const char *onde, GfxRect r, float a) {
  float x = r.x + 44.0f, y = r.y + 44.0f, xt = r.x + 448.0f, yy;
  char buf[260];
  int k;
  tvCapa(nx, est, est == NTC_NADA, veiculo, (GfxRect){ x, y, 360.0f, 203.0f }, a);
  tvMonograma(veiculo, x, y + 229.0f, 56.0f, 28.0f, TXT_VOD_26B, a);
  tvTxt(TXT_VOD_28B, veiculo, NV_C_GLASS_FG, x + 72.0f, y + 223.0f, 288.0f, a);
  snprintf(buf, sizeof buf, "%s", quando);
  tvJunta(buf, sizeof buf, "Google News");
  tvTxt(TXT_VOD_26M, buf, TV_APOIO, x + 72.0f, y + 259.0f, 288.0f, a);
  if (onde[0]) {
    float xq = qrUrl[0] ? 158.0f : 16.0f, wq = 344.0f - xq, yq = y + 452.0f;
    tvCor((GfxRect){ x, yq, 360.0f, 160.0f }, TV_R_CARD, TV_CARTA, a);
    if (qrUrl[0]) {
      tvQr(qrUrl, x + 16.0f, yq + 18.0f, 124.0f, a);
      k = tvBloco(TXT_VOD_26B, i18n("Abrir no celular"), NV_C_GLASS_FG, x + xq, yq + 16.0f, wq, 31.0f, 2, 0.0f, a);
      tvBloco(TXT_VOD_26M, onde, TV_APOIO, x + xq, yq + 20.0f + 31.0f * (float)k, wq, 31.0f, 2, 0.0f, a);
    } else tvBloco(TXT_VOD_26M, onde, TV_APOIO, x + xq, yq + 49.0f, wq, 31.0f, 2, 0.0f, a);
  }

  gfx_recorte(xt, y, 680.0f, 612.0f);
  if (est == NTC_PRONTA && nx) {
    int antes = txt_pendentes;
    float ga = a * (notGateA > NV_TXTGATE_AQUECER ? notGateA : NV_TXTGATE_AQUECER);
    const char *res = nx->l.resumo;
    yy = y - notRol;
    yy += 43.0f * (float)tvBloco(TXT_VOD_36B, nx->l.titulo[0] ? nx->l.titulo : nt->titulo, NV_C_GLASS_FG,
                                 xt, yy, 672.0f, 43.0f, 5, -0.5f, ga) + 22.0f;
    // O resumo ja foi lido na manchete: aqui ele so aparece quando e o unico texto.
    for (k = nx->l.n > 0 || !res[0] ? 0 : -1; k < nx->l.n; k++)
      yy += txt_bloco_corta_bruto(TXT_VOD_28R, k < 0 ? res : nx->l.par[k], tvR(TV_CLARO), tvG(TV_CLARO), tvB(TV_CLARO),
                                  xt, yy + 4.0f, 672.0f, 42.0f, GFX_TOK_A(TV_CLARO) * ga, 0) + 22.0f;
    notGateA = textogate_passo(&notGate, txt_pendentes - antes, SDL_GetTicks());
    // O fim do texto para acima das dicas.
    notRolMax = yy + notRol - y - 22.0f - 540.0f;
    if (notRolMax < 0.0f) notRolMax = 0.0f;
  } else {
    notRolMax = 0.0f;
    yy = y + 43.0f * (float)tvBloco(TXT_VOD_36B, nt->titulo, NV_C_GLASS_FG, xt, y, 672.0f, 43.0f, 5, -0.5f, a) + 22.0f;
    tvTxt(TXT_VOD_28M, i18n("Carregando a notícia…"), TV_APOIO, xt, yy, 672.0f, a);
    for (k = 0; k < 7; k++)
      gfx_esqueleto((GfxRect){ xt, yy + 60.0f + 42.0f * (float)k, 672.0f * (k % 3 == 2 ? 0.64f : 0.96f), 20.0f }, 0.5f,
                    NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
  }
  if (notRolMax > 1.0f) {
    // O veu do fim do texto sai quando a ultima linha chega.
    const float pos[2] = { 0.0f, 0.62f };
    float falta = tvLim((notRolMax - notRol) / 60.0f) * a;
    unsigned tom = tvSup(NV_C_SOLID_SHEET_BG, NV_C_SOLID_LOBBY_BG);
    unsigned cor[2] = { tom & ~255u, tvAlfa(tom, falta) };   // o tom da folha nas duas pontas
    if (falta > 0.002f) gfx_degrade((GfxRect){ xt, y + 452.0f, 680.0f, 160.0f }, 0.0f, 0, 2, pos, cor);
  }
  gfx_sem_recorte();
  if (notRolMax > 1.0f) {
    float h = 440.0f * 540.0f / (540.0f + notRolMax);
    if (h < 60.0f) h = 60.0f;
    tvCor((GfxRect){ xt + 702.0f, y, 6.0f, 440.0f }, 3.0f, TV_CHIP, a);
    tvCor((GfxRect){ xt + 702.0f, y + (440.0f - h) * tvLim(notRol / notRolMax), 6.0f, h }, 3.0f, TV_ROTULO, a);
  }
  if (tvComDicas()) {
    float xd = xt;
    if (notRolMax > 1.0f) xd += tvDica("\xe2\x86\x91 \xe2\x86\x93", NULL, i18n("Rolar"), xd, y + 572.0f, a) + 32.0f;
    tvDica(NULL, "aj_arrow-left", i18n("Manchetes"), xd, y + 572.0f, a);
  }
}

static void tvCentro(TxtEstilo e, const char *s, unsigned tok, float cx, float y, float w, float a) {
  TxtLinha l;
  if (!s[0]) return;
  l = txt_linha_corta(e, s, tvR(tok), tvG(tok), tvB(tok), 255, w);
  txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y, GFX_TOK_A(tok) * a);
}
static void tvArtigoQr(const Noticia *nt, const char *veiculo, const char *quando, const char *qrUrl,
                       const char *onde, GfxRect r, float a) {
  float x = r.x + 44.0f, y = r.y + 44.0f, xc = r.x + 344.0f, wc = r.w - 388.0f, cx = x + 130.0f, larg;
  int linhas;
  notRolMax = 0.0f;
  tvCor((GfxRect){ x, y, 260.0f, 502.0f }, TV_R_CARD, TV_CARTA, a);
  tvMonograma(veiculo, cx - 48.0f, y + 135.0f, 96.0f, TV_R_CARD, TXT_VOD_48B, a);
  tvCentro(TXT_VOD_32B, veiculo, NV_C_GLASS_FG, cx, y + 243.0f, 228.0f, a);
  tvCentro(TXT_VOD_26M, quando, TV_APOIO, cx, y + 294.0f, 228.0f, a);
  larg = txt_tracking(TXT_VOD_26B, "GOOGLE NEWS", tvR(TV_ROTULO), tvG(TV_ROTULO), tvB(TV_ROTULO), -1.0f, 0.0f, 1.0f, 1.5f);
  tvRotulo("Google News", 0, cx - larg * 0.5f, y + 337.0f, 260.0f, a);

  linhas = tvBloco(TXT_VOD_40B, nt->titulo, NV_C_GLASS_FG, xc, y, wc, 48.0f, 2, -0.5f, a);
  y += linhas == 1 ? 48.0f : 96.0f;
  tvIcone("aj_circle-alert", xc, y + 23.0f, 28.0f, NV_C_STATUS_YELLOW, a);
  tvTxt(TXT_VOD_28M, i18n("Não deu para trazer o texto desta página."), TV_CLARO, xc + 40.0f, y + 20.0f, wc - 40.0f, a);
  y += 74.0f;
  if (qrUrl[0]) {
    float xt = xc + 252.0f, wt = wc - 276.0f;
    int k;
    tvCor((GfxRect){ xc, y, wc, 248.0f }, TV_R_CARD, TV_CARTA, a);
    tvQr(qrUrl, xc + 24.0f, y + 24.0f, 200.0f, a);
    tvTxt(TXT_VOD_32B, i18n("Abrir no celular"), NV_C_GLASS_FG, xt, y + 47.0f, wt, a);
    k = tvBloco(TXT_VOD_26R, i18n("Aponte a câmera do celular para ler a matéria completa."), TV_APOIO, xt, y + 94.0f, wt, 34.0f, 2, 0.0f, a);
    if (onde[0]) {
      tvIcone("aj_link", xt, y + 106.0f + 34.0f * (float)k, 24.0f, TV_APOIO, a);
      tvTxt(TXT_VOD_26S, onde, TV_CLARO, xt + 34.0f, y + 102.0f + 34.0f * (float)k, wt - 34.0f, a);
    }
  } else if (onde[0]) {
    tvCor((GfxRect){ xc, y, wc, 88.0f }, TV_R_CARD, TV_CARTA, a);
    tvIcone("aj_link", xc + 24.0f, y + 32.0f, 24.0f, TV_APOIO, a);
    tvTxt(TXT_VOD_26S, onde, TV_CLARO, xc + 58.0f, y + 28.0f, wc - 82.0f, a);
  }
  if (tvComDicas()) tvDica(NULL, "aj_arrow-left", i18n("Manchetes"), xc, r.y + r.h - 84.0f, a);
}

static void tvArtigo(const AgItem *it, float a) {
  const Noticia *nt = noticias_item(it->imdb, notFoco);
  char qrUrl[160] = "", host[120] = "", quando[48] = "", onde[200] = "";
  const NoticiaTexto *nx;
  const char *veiculo;
  int est = NTC_NADA;
  GfxRect r;
  float h;
  if (!nt) return;
  nx = nt->link[0] ? noticia_texto(nt->link, &est) : NULL;
  if (!nt->link[0]) est = NTC_FALHOU;
  veiculo = nx && nx->l.site[0] ? nx->l.site : nt->fonte;
  noticias_quando(nt, (long long)time(NULL), quando, sizeof quando);
  if (nx && nx->url[0]) { leitura_url_qr(nx->url, qrUrl, sizeof qrUrl); leitura_host(nx->url, host, sizeof host); }
  if (host[0] || (est == NTC_FALHOU && nt->fonte[0])) snprintf(onde, sizeof onde, i18n("Leia em %s"), host[0] ? host : nt->fonte);
  // O painel troca de tamanho pela mola que ja existia (notH): com texto
  // 1200x700, so com o QR 1280x590.
  notHAlvo = est == NTC_FALHOU ? 590.0f : 700.0f;
  h = notH > 0.0f ? notH : notHAlvo;
  r = tvModalR(1200.0f + 80.0f * tvLim((700.0f - h) / 110.0f), h);
  tvModalFundo(r, a);
  if (est == NTC_FALHOU) tvArtigoQr(nt, veiculo, quando, qrUrl, onde, r, a * tvLim((680.0f - h) / 60.0f));
  else tvArtigoTexto(nt, nx, est, veiculo, quando, qrUrl, onde, r, a);
}

// --- a tela -------------------------------------------------------------------

static void tvModal(const AgItem *it, int qual, float a) {
  if (qual == 3) tvArtigo(it, a);
  else if (qual == 2) tvManchetes(it, a);
  else tvModalSerie(it, a);
}
static void tvContexto(float a) {
  const AgItem *it = agenda_lista(ctxItem);
  int qual = ctxAberto ? ctxAberto : ctxUltimo;
  if (!it) return;
  // PONTEIRO (#99): o modal e uma camada; a lista de tras deixa de valer.
  if (ctxAberto) ponteiro_camada();
  tvCor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, NV_C_BG_NEUTRAL, (ajustes_vidro() ? 0.82f : 0.74f) * a);
  { static int era, sai;
    int mudou = era && qual != era && a > 0.5f;
    if (mudou && !anim_politica_reduzida && anim_dt_quadro > 0.0f) { sai = era; tvFolhaDe = tvFolhaR; tvFolhaT = 0.0f; }
    if (a <= 0.5f && !ctxAberto) tvFolhaT = 1.0f;
    era = qual;
    // A folha cobre a pagina antes de o texto dela entrar e so descobre depois
    // de ele sair: os dois textos nao se leem um sobre o outro.
    tvFolhaA = tvLim(a * 1.6f);
    a = tvLim((a - 0.45f) / 0.55f);
    { const GfxTransforma tr = gfx_transforma_ler();   // a folha cresce de 0,96
      if (!anim_politica_reduzida)
        gfx_transformar_sobre(NV_TELA_W * 0.5f, NV_TELA_H * 0.5f, anim_mistura(NV_MOTION_SHEET_SCALE, 1.0f, tvFolhaM), 0.0f, 0.0f);
      if (tvFolhaT >= 1.0f) { tvModal(it, qual, a); gfx_transforma_por(tr); return; }
      { float ms = tvFolhaT * 260.0f;
        tvModal(it, qual, a * tvLim((ms - 80.0f) / 180.0f));
        if (ms < 80.0f) { tvFolhaMuda = 1; tvModal(it, sai, a * (1.0f - ms / 80.0f)); tvFolhaMuda = 0; }
        tvFolhaT += anim_dt_quadro * 1000.0f / 260.0f; }
      gfx_transforma_por(tr); } }
}

static void tvVista(const TvArea *A, int n) {
  if (vistaMes) { tvGrade(A); tvPainelDia(A); }
  else if (n == 0) tvVazia(A);
  else { tvEsquerda(A); tvLista(A, n); }
}
static void tvDesenhar(void) {
  const float op = gfx_opacidade_grupo;
  TvArea A = tvArea();
  int n = agenda_n();
  // O fundo da prancha: degrade diagonal de $glass-solid (canto superior
  // direito) a $glass-bg em 62 %. As linhas de mesma cor seguem a diagonal da
  // tela, e gfx_degrade so faz os eixos: um circulo com o centro bem longe,
  // na direcao do canto, da a mesma faixa reta numa camada so e opaca.
  { const float K = 6.0f, D = 1.41421f * K, R = D + 0.5f;
    const float pos[2] = { (D - 0.5f) / R, (D + 0.12f) / R };
    const unsigned cor[2] = { TV_FUNDO, NV_C_GLASS_BG };
    gfx_degrade_radial((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.5f + K, 0.5f - K, R, R, 2, pos, cor); }
  tvCabecalho(&A, n);
  tvFusaoPasso(&tvFusVista, vistaMes, 0);
  if (tvFusVista.ms < TV_FUSAO_VELHA) {
    int aqui = vistaMes;
    gfx_opacidade_grupo = op * tvFusVelha(&tvFusVista);
    vistaMes = tvFusVista.de; tvFusMuda = 1;
    tvVista(&A, n);
    vistaMes = aqui; tvFusMuda = 0;
  }
  gfx_opacidade_grupo = op * tvFusNova(&tvFusVista);
  tvVista(&A, n);
  gfx_opacidade_grupo = op;
  if (ctxA > 0.01f) tvContexto(ctxA);
}
