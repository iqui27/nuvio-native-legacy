// AJUSTES · RODADA 2: ARMAZENAMENTO (Esta TV › Armazenamento, pranchas Y7JXXk e XfS1C).
// Os lugares que existem hoje, esta TV e o pendrive, medidos de verdade (lugares.c), o cache
// de filmes e o que da para apagar. Rede e Tailscale ainda nao: ver DECISOES-AJUSTES.md.
#define LG_USB     (-300)   // foco sem opcao (psLink), abaixo dos celulares (CL_LINHA - i)
#define LG_FILMES  (-301)
#define LG_IMAGENS (-302)
static int psLink;
static float psTexto(TxtEstilo e, const char *s, float x, float y, float w, float lh, float a, int linhas);   // ajustes_r2_servicos.inc
static struct { int armado, viu; Lugar l[LUGAR_N]; } LG;
static float lgB[4], lgV[4];   // a barra: fracao de cada parte
#if defined(AJUSTES_TESTE) || defined(NV_TESTE_TECLADOCEL)
#include "../tests/ajustes_lugares_falso.inc"
#else
static int lgMedir(Lugar *l) { lugares_medir(0); return lugares_ler(l); }
static int lgApagar(int q) { return lugares_limpar(q); }
static int lgApagando(void) { return lugares_limpando(); }
static int lgTocando(void) { return player_aberto(); }
#endif
static int lgEh(int pag) { return pag > 0 && !strcmp(PS_PAGINAS[pag - 1].peca, "armazenamento"); }
static void lgLer(void) { LG.viu = lgMedir(LG.l); }
static const char *lgTam(uint64_t b, char *o, size_t n) {
  uint64_t dec = b >= (1ull << 40) ? ((b >> 30) * 10 + 512) >> 10 : ((b >> 20) * 10 + 512) >> 10;   // decimos
  if (b >= (1ull << 40)) snprintf(o, n, dec % 10 ? "%u.%u TB" : "%u TB", (unsigned)(dec / 10), (unsigned)(dec % 10));
  else if (b >= (10ull << 30)) snprintf(o, n, "%u GB", (unsigned)(b >> 30));
  else if (b >= (1ull << 30)) snprintf(o, n, dec % 10 ? "%u.%u GB" : "%u GB", (unsigned)(dec / 10), (unsigned)(dec % 10));
  else snprintf(o, n, "%u MB", (unsigned)(b >> 20));
  idioma_decimal_texto(o, ajustes_idioma());
  return o;
}
static const char *lgLivre(const Lugar *l, char *o, size_t n) {
  char a[24], b[24];
  snprintf(o, n, i18n("%s livres de %s"), lgTam(l->livre, a, sizeof a), lgTam(l->total, b, sizeof b));
  return o;
}
static const char *lgResumo(void) {   // o valor da linha
  static char b[80];
  lgLer();
  if (!LG.viu) return i18n("Medindo…");
  return LG.l[LUGAR_TV].existe ? lgLivre(&LG.l[LUGAR_TV], b, sizeof b) : i18n("Indisponível");
}
static uint64_t lgFilmes(void) { return LG.l[LUGAR_TV].filmes + LG.l[LUGAR_USB].filmes; }
static const char *lgDetApagar(int op, uint64_t v, char *o, size_t n) {
  char a[24];
  if (!LG.viu) return "Medindo…";
  if (lgApagando() & (op == LG_FILMES ? LUGAR_FILMES : LUGAR_IMAGENS)) return "Apagando…";
  if (v < (1u << 20)) return "Nada para apagar";
  snprintf(o, n, i18n(LG.armado == op ? "OK de novo apaga %s. Qualquer seta cancela." : "%s, seguro apagar"), lgTam(v, a, sizeof a));
  return o;
}
static const PsPagina *lgPagina(void) {
  static PsPagina p;
  static char d[3][160];
  int n = 0;
  const Lugar *u = &LG.l[LUGAR_USB];
  lgLer();
  memset(&p, 0, sizeof p);
  p.peca = "armazenamento"; p.tit = "Armazenamento"; p.res = "Quanto espaço há e o que o Nuvio guarda."; p.chave = -1;
#define LG_IT(...) p.it[n++] = (PsItem){ __VA_ARGS__ }
  LG_IT(PS_SUB, -1, -1, "Lugares");
  LG_IT(PS_LINHA, AJ_ARMAZENAMENTO, -1, "Esta TV", NULL, "aj_tv");
  LG_IT(PS_LINHA, LG_USB, -1, "Pendrive", !LG.viu ? "Medindo…" : u->existe ? lgLivre(u, d[0], sizeof d[0]) : "Nenhum pendrive encontrado", "aj_usb");
  LG_IT(PS_SUB, -1, -1, "Cache de filmes");
  LG_IT(PS_FUNC, AJ_P2P_DESTINO, -1);
  LG_IT(PS_FUNC, AJ_P2P_LIMITE, -1);
  LG_IT(PS_FUNC, AJ_DIRECT_CACHE_USB, -1);
  LG_IT(PS_SUB, -1, -1, "Liberar espaço");
  LG_IT(PS_LINHA, LG_FILMES, -1, "Cache de filmes", lgDetApagar(LG_FILMES, lgFilmes(), d[1], sizeof d[1]), "aj_film");
  LG_IT(PS_LINHA, LG_IMAGENS, -1, "Imagens e miniaturas", lgDetApagar(LG_IMAGENS, LG.l[LUGAR_TV].imagens, d[2], sizeof d[2]), "aj_image");
  LG_IT(PS_FUNC, AJ_LIMPAR_CACHE, -1);
  LG_IT(PS_VIT, -1, -1);
#undef LG_IT
  return &p;
}
// No fim da linha, o que o OK faz: medir de novo ou apagar.
static const char *lgIcone(int op) { return op == AJ_ARMAZENAMENTO || op == LG_USB ? "aj_refresh-cw" : op == LG_FILMES || op == LG_IMAGENS ? "aj_trash-2" : NULL; }
// 1 = a tecla ja foi. O resto segue o caminho das paginas.
static int lgEvento(SDL_Keycode k) {
  int q = psLink == LG_FILMES ? LUGAR_FILMES : psLink == LG_IMAGENS ? LUGAR_IMAGENS : 0;
  if (!uxOk(k)) { int tinha = LG.armado; LG.armado = 0; return tinha && uxVoltar(k); }
  if (psLink == LG_USB) { lugares_medir(1); return 1; }
  if (!q) return 0;
  if (!LG.viu || lgApagando()) return 1;
  if ((q == LUGAR_FILMES ? lgFilmes() : LG.l[LUGAR_TV].imagens) < (1u << 20)) { uxNotificar("Nada para apagar"); return 1; }
  if (q == LUGAR_FILMES && lgTocando()) { uxNotificar("Feche o vídeo antes de apagar o cache de filmes."); return 1; }
  if (LG.armado != psLink) { LG.armado = psLink; return 1; }
  LG.armado = 0;
  if (!lgApagar(q)) uxNotificar("Não foi possível agora. Tente novamente.");
  return 1;
}
// O lugar que a vitrine mostra: o que tem o foco, ou onde esta o que vai sair.
static int lgLugar(void) {
  int usb = LG.l[LUGAR_USB].existe;
  if (psLink == LG_USB) return LUGAR_USB;
  if (psLink == LG_FILMES || focoOp == AJ_P2P_DESTINO || focoOp == AJ_P2P_LIMITE || focoOp == AJ_DIRECT_CACHE_USB)
    if (psLink != LG_IMAGENS && usb && (psLink != LG_FILMES || LG.l[LUGAR_USB].filmes >= LG.l[LUGAR_TV].filmes)) return LUGAR_USB;
  return LUGAR_TV;
}
static uint64_t lgParte(const Lugar *l, int i) {
  uint64_t us = l->total > l->livre ? l->total - l->livre : 0, nosso = l->gravacoes + l->pausa + l->filmes + l->imagens;
  return i == 0 ? l->gravacoes : i == 1 ? l->pausa + l->imagens : i == 2 ? l->filmes : us > nosso ? us - nosso : 0;
}
static void lgAtualizar(float dt, int red) {
  const Lugar *l;
  int i;
  if (!lgEh(psQuer())) { memset(lgB, 0, sizeof lgB); memset(lgV, 0, sizeof lgV); LG.armado = 0; return; }
  l = &LG.l[lgLugar()];
  for (i = 0; i < 4; i++) {
    float a = l->existe && l->total ? (float)((double)lgParte(l, i) / (double)l->total) : 0;
    if (red) { lgB[i] = a; lgV[i] = 0; } else lgB[i] = anim_mola2(&lgV[i], lgB[i], a, dt, NV_MOTION_AJ_PAINEL_W);
  }
}
static void lgVitrine(GfxRect r) {
  static const unsigned COR[] = { NV_C_GLASS_FG, NV_C_AJ_PECA_8FB8FF, NV_C_AJ_PECA_B79CFF, NV_C_AJ_PECA_5C6270 };
  int q = lgLugar(), i, sai = psLink == LG_FILMES ? 2 : psLink == LG_IMAGENS ? 1 : -1;
  const Lugar *l = &LG.l[q];
  const char *const NOME[] = { "Gravações", q == LUGAR_USB ? "Pausa da TV ao vivo" : "Imagens e miniaturas", "Cache de filmes", "Outros arquivos" };
  const char *tit, *txt;
  char a[24], c[24], s[120], t[120];
  float x = r.x + 30.0f, w = r.w - 60.0f, y = r.y + 30.0f, bx;
  TxtLinha n;
  acCartaoDes(r, AC_NEUTRO, 1);
  gfx_cor((GfxRect){ x, y, 76.0f, 76.0f }, 0.26f, 1, 1, 1, 0.08f);
  gfx_icone((GfxRect){ x + 20.0f, y + 20.0f, 36.0f, 36.0f }, q == LUGAR_USB ? "aj_usb" : "aj_tv", GFX_TOK_RGB(NV_C_GLASS_FG), 1);
  n = ajTxtC(TXT_G30B, q == LUGAR_USB ? "Pendrive" : "Esta TV", w - 100.0f);
  txt_desenhar_alpha(n, x + 96.0f, y + 22.0f - n.h * 0.5f, 1);
  if (!LG.viu) snprintf(s, sizeof s, "%s", i18n("Medindo…"));
  else if (!l->existe) snprintf(s, sizeof s, "%s", i18n("Nenhum pendrive encontrado"));
  else snprintf(s, sizeof s, i18n("%s usados de %s"), lgTam(l->total - l->livre, a, sizeof a), lgTam(l->total, c, sizeof c));
  n = txt_linha_corta_bruta(AJ_TEXTO(TXT_AJ_SUB), s, AJ_TX, w - 100.0f);
  txt_desenhar_alpha(n, x + 96.0f, y + 56.0f - n.h * 0.5f, 0.78f);
  y += 98.0f;
  gfx_cor((GfxRect){ x, y, w, 40.0f }, 0.30f, 1, 1, 1, 0.08f);
  { GfxRecorteAnt ra = gfx_recorte_dentro(x, y, w, 40.0f);
    for (bx = x, i = 0; i < 4; i++) {
      float bw = lgB[i] * w;
      if (bw < 0.5f) continue;
      if (bw < 4.0f) bw = 4.0f;
      gfx_cor((GfxRect){ bx, y, bw, 40.0f }, fminf(12.0f / 40.0f, 0.5f * bw / 40.0f), GFX_TOK_RGB(COR[i]), sai == i ? 0.35f : 1);
      bx += bw + 3.0f;
    }
    gfx_recorte_voltar(ra); }
  y += 62.0f;
  if (LG.viu && l->existe) for (i = 0; i < 4; i++) {
    uint64_t v = lgParte(l, i);
    if (v < (1u << 20) && i < 3) continue;
    gfx_cor((GfxRect){ x, y + 16.0f, 16.0f, 16.0f }, 0.31f, GFX_TOK_RGB(COR[i]), 1);
    n = ajTxtC(TXT_AJ_SUB, NOME[i], w - 220.0f); txt_desenhar_alpha(n, x + 30.0f, y + 24.0f - n.h * 0.5f, 1);
    lgTam(v, a, sizeof a);
    if (sai == i) snprintf(t, sizeof t, i18n("vai sair, %s"), a); else snprintf(t, sizeof t, "%s", a);
    n = txt_linha_bruta(AJ_TEXTO(TXT_G21B), t, AJ_TX); txt_desenhar_alpha(n, x + w - n.w, y + 24.0f - n.h * 0.5f, 1);
    y += 48.0f;
  }
  if (!LG.viu) return;
  if (!l->existe) { tit = i18n("Conecte um pendrive"); 
#ifdef NV_ANDROID
    txt = "Com ele, dá para guardar o cache de filmes sem ocupar esta TV.";
#else
    txt = "Com ele, dá para pausar a TV ao vivo e guardar filmes sem ocupar esta TV. Na LG, conecte antes de ligar a TV.";
#endif
  }
  else if (sai >= 0) { tit = i18n("Pode apagar sem medo"); txt = "O Nuvio baixa de novo quando precisar. Contas, progresso e gravações ficam."; }
  else {
    snprintf(s, sizeof s, i18n("%s livres"), lgTam(l->livre, a, sizeof a)); tit = s;
    txt = q == LUGAR_USB ? "Tire o pendrive só quando nada estiver tocando ou gravando nele."
        : l->livre < (1ull << 30) ? "Pouco espaço. Vale apagar o cache ou usar um pendrive." : "Espaço de sobra para imagens e para o cache.";
  }
  { float h = txt_bloco(TXT_AJ_SUB, i18n(txt), 0, 0, 0, 0, -4000, w, 28, 0, 3);
    n = txt_linha_corta_bruta(AJ_TEXTO(TXT_G30B), tit, AJ_TX, w);
    txt_desenhar_alpha(n, x, r.y + r.h - 30.0f - h - 46.0f, 1);
    psTexto(TXT_AJ_SUB, i18n(txt), x, r.y + r.h - 30.0f - h, w, 28.0f, 0.78f, 3); }
}
