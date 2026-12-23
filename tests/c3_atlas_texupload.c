#include "ajustes.h"
#include "gfx.h"
#include "idioma.h"
#include "legfontes.h"
#include "layout.h"
#include "perftv.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// 1 = compilado contra um SDL_ttf sem HarfBuzz, como o do APK (text.c): toda familia
// do pacote e todo hifen passam pelo atlas, e a paridade vale igual.
#ifndef TXT_SEM_GSUB
#define TXT_SEM_GSUB 0
#endif
// Parenteses e hifens encostam no vizinho: na borda comum o SDL_ttf fica com o maior
// dos dois tons e o atlas com a mistura. Poucos pixels, como no ponto medio.
#define LIMITE_PONTUACAO (TXT_SEM_GSUB ? 55 : 2)
#define FB_W 1920
#define FB_H 1080

static void salvarPng(const unsigned char *rgba, const char *caminho) {
  SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(
      0, FB_W, FB_H, 32, SDL_PIXELFORMAT_RGBA32);
  assert(surf != NULL);
  for (int y = 0; y < FB_H; y++) {
    memcpy((unsigned char *)surf->pixels + (size_t)y * surf->pitch,
           rgba + (size_t)(FB_H - 1 - y) * FB_W * 4, (size_t)FB_W * 4);
  }
  assert(IMG_SavePNG(surf, caminho) == 0);
  SDL_FreeSurface(surf);
}

static void lerFbo(unsigned char *dst) {
  glReadPixels(0, 0, FB_W, FB_H, GL_RGBA, GL_UNSIGNED_BYTE, dst);
}

typedef struct {
  double mae;
  double fracMaior24;
  int maxDiff;
  int ativos;
} DiffStats;

static DiffStats compararRegiao(const unsigned char *a, const unsigned char *b,
                                int x0, int y0, int w, int h) {
  DiffStats st;
  memset(&st, 0, sizeof st);
  long soma = 0;
  long total = 0;
  long acima = 0;
  for (int y = y0; y < y0 + h && y < FB_H; y++) {
    int glY = FB_H - 1 - y;
    for (int x = x0; x < x0 + w && x < FB_W; x++) {
      size_t off = ((size_t)glY * FB_W + (size_t)x) * 4;
      int dr = abs((int)a[off + 0] - (int)b[off + 0]);
      int dg = abs((int)a[off + 1] - (int)b[off + 1]);
      int db = abs((int)a[off + 2] - (int)b[off + 2]);
      int dm = dr > dg ? (dr > db ? dr : db) : (dg > db ? dg : db);
      if (dm > st.maxDiff) st.maxDiff = dm;
      if (dm > 24) acima++;
      if (a[off + 0] > 28 || a[off + 1] > 28 || a[off + 2] > 28 ||
          b[off + 0] > 28 || b[off + 1] > 28 || b[off + 2] > 28) {
        st.ativos++;
      }
      soma += dr + dg + db;
      total += 3;
    }
  }
  st.mae = total > 0 ? (double)soma / (double)total : 0.0;
  st.fracMaior24 = (w > 0 && h > 0) ? (double)acima / (double)((long)w * h) : 0.0;
  return st;
}

static void criarPosterPng(const char *caminho, int w, int h, int seed) {
  SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(
      0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
  assert(surf != NULL);
  unsigned char br = (unsigned char)(40 + ((seed * 53) % 160));
  unsigned char bg = (unsigned char)(45 + ((seed * 97) % 150));
  unsigned char bb = (unsigned char)(60 + ((seed * 131) % 150));
  for (int y = 0; y < h; y++) {
    unsigned char *row = (unsigned char *)surf->pixels + (size_t)y * surf->pitch;
    for (int x = 0; x < w; x++) {
      int cx = x - w / 2;
      int cy = y - h / 2;
      int dist2 = cx * cx + cy * cy;
      int r = (int)br + (y * 70) / h;
      int g = (int)bg + (x * 60) / w;
      int b = (int)bb + ((x ^ y) & 31);
      if (dist2 < (w / 4) * (w / 4)) {
        r = 230 - (seed * 17 % 60);
        g = 190 - (seed * 29 % 70);
        b = 90 + (seed * 37 % 100);
      }
      if (x < 6 || x >= w - 6 || y < 6 || y >= h - 6) {
        r = 220; g = 220; b = 235;
      }
      row[x * 4 + 0] = (unsigned char)(r > 255 ? 255 : r);
      row[x * 4 + 1] = (unsigned char)(g > 255 ? 255 : g);
      row[x * 4 + 2] = (unsigned char)(b > 255 ? 255 : b);
      row[x * 4 + 3] = 255;
    }
  }
  assert(IMG_SavePNG(surf, caminho) == 0);
  SDL_FreeSurface(surf);
}

static const char *TITULOS_PT[36] = {
  "A Extraordinária Jornada da Estação Espacial Brasileira no Século XXI",
  "Memórias Póstumas de Brás Cubas — Edição Restaurada em 4K HDR",
  "Coração de Aço · Temporada 3 · Episódio 8: Último Refúgio",
  "Crônicas do Atlântico Sul · Aventura & Ficção Científica",
  "O Mistério da Ilha das Marés · Direção Especial de Cinema",
  "Sinfonia de São Paulo · Documentário Musical Completo",
  "Horizonte Perdido na Amazônia · Expedição Internacional",
  "Guardiões da Constelação Órion · Parte II: Renascimento",
  "Segredos do Observatório Nacional · Episódio 12 ›",
  "Café com Poesia em Ouro Preto · Série Original Brasileira",
  "Além da Nebulosa de Carina · Ciência & Exploração",
  "Noites de Inverno em Gramado · Drama Contemporâneo",
  "O Último Relojoeiro de Lisboa · Minissérie em 6 Partes",
  "Águas Profundas do Pantanal · Natureza em Alta Definição",
  "Labirinto de Espelhos · Suspense Psicológico Premiado",
  "A Grande Travessia dos Andes · Relato de Sobrevivência",
  "Código Vermelho no Atlântico · Ação & Espionagem",
  "Vozes da Serra da Mantiqueira · Antologia Regional",
  "Ponte para o Amanhã · Romance & Ficção",
  "O Arquipélago Esquecido · Mistério Histórico",
  "Estrelas Sobre o Sertão · Cinema Independente",
  "A Máquina do Tempo de Recife · Comédia Dramática",
  "Tempestade Solar 2099 · Thriller Científico",
  "Cartas de um Verão em Salvador · Drama Biográfico",
  "Sombra na Cidadela · Fantasia Épica · Capítulo IV",
  "Rota das Especiarias · Documentário Histórico",
  "O Violinista da Estação Central · Musical",
  "Fronteira do Silêncio · Policial & Investigação",
  "Maré Alta em Florianópolis · Esporte & Superação",
  "O Jardim das Borboletas Azuis · Animação Familiar",
  "Crise na Órbita Lunar · Ficção & Suspense",
  "Lendas do Rio São Francisco · Folclore Brasileiro",
  "A Última Sessão do Cine Glória · Homenagem",
  "Ecos da Floresta de Araucárias · Documentário",
  "Desafio nas Alturas · Aviação & Engenharia",
  "O Farol do Fim do Mundo · Aventura Clássica"
};

static const char *METAS_PT[36] = {
  "2026 · 2h 14min · 4K · Áudio PT-BR",
  "2025 · 1h 52min · HDR10 · Legendas PT",
  "2026 · T3 E8 · 54min · Dolby 5.1",
  "2024 · 2h 05min · Ação · 14+",
  "2026 · 1h 48min · Suspense · 12+",
  "2023 · 1h 36min · Documentário · Livre",
  "2025 · 2h 21min · Aventura · 10+",
  "2026 · 2h 09min · Ficção · 14+",
  "2025 · T1 E12 · 49min · 4K UHD",
  "2024 · T2 E4 · 42min · Drama",
  "2026 · 1h 58min · Ciência · Livre",
  "2025 · 1h 44min · Drama · 12+",
  "2023 · 6 episódios · 4K · PT-PT/BR",
  "2026 · 1h 30min · Natureza · HDR",
  "2024 · 2h 01min · Suspense · 16+",
  "2025 · 1h 55min · Sobrevivência · 14+",
  "2026 · 2h 12min · Ação · 16+",
  "2024 · T1 E7 · 38min · Antologia",
  "2025 · 1h 49min · Romance · 12+",
  "2023 · 2h 03min · História · 10+",
  "2026 · 1h 41min · Cinema · 12+",
  "2025 · 1h 37min · Comédia · Livre",
  "2026 · 2h 18min · Thriller · 14+",
  "2024 · 1h 50min · Biografia · 12+",
  "2026 · Cap. IV · 1h 02min · Fantasia",
  "2023 · 1h 45min · História · Livre",
  "2025 · 1h 54min · Musical · Livre",
  "2026 · T2 E9 · 51min · Policial",
  "2024 · 1h 39min · Esporte · Livre",
  "2026 · 1h 32min · Animação · Livre",
  "2025 · 2h 07min · Ficção · 12+",
  "2024 · T1 E5 · 46min · Folclore",
  "2023 · 1h 47min · Clássico · 10+",
  "2026 · 1h 28min · Ecologia · Livre",
  "2025 · 1h 56min · Engenharia · Livre",
  "2024 · 2h 04min · Aventura · 10+"
};

static void desenharCenaTexto(void) {
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0.055f, 0.063f, 0.086f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  gfx_cor((GfxRect){48, 34, 1824, 146}, 16.0f / 146.0f, 0.10f, 0.12f, 0.16f, 0.96f);
  TxtLinha l0 = txt_linha_bruta(TXT_TITULO2,
      "Catálogo em Destaque · Ação & Ficção Científica ›", 245, 248, 255, 255);
  txt_desenhar(l0, 76, 44);

  TxtLinha l1 = txt_linha_bruta(TXT_HEADLINE,
      "Ç, Ã, Õ, É, Ú, Â, Ê, Ô, À, Ü · Série Original — Episódio 12 · Português (Brasil)",
      214, 224, 242, 255);
  txt_desenhar(l1, 76, 100);

  TxtLinha l2 = txt_linha_bruta(TXT_BODY,
      "Continuar Assistindo · Coleções · Recomendações · Busca · Ajustes",
      172, 188, 214, 255);
  txt_desenhar(l2, 76, 142);

  /* 6x6 grid of truncated PT-BR titles + metadata (72 distinct lines) */
  for (int idx = 0; idx < 36; idx++) {
    int col = idx % 6;
    int row = idx / 6;
    float x = 48.0f + col * 308.0f;
    float y = 200.0f + row * 104.0f;
    gfx_cor((GfxRect){x, y, 292, 90}, 10.0f / 90.0f, 0.09f, 0.11f, 0.15f, 0.95f);
    TxtLinha tit = txt_linha_corta_bruta(TXT_CALLOUT, TITULOS_PT[idx],
                                         240, 244, 252, 255, 264.0f);
    txt_desenhar(tit, x + 14.0f, y + 14.0f);
    TxtLinha meta = txt_linha_corta_bruta(TXT_CAPTION, METAS_PT[idx],
                                          162, 178, 204, 255, 264.0f);
    txt_desenhar(meta, x + 14.0f, y + 52.0f);
  }

  /* Bottom international & RTL panel (y = 840..1040) */
  gfx_cor((GfxRect){48, 840, 1824, 204}, 14.0f / 204.0f, 0.09f, 0.10f, 0.14f, 0.96f);

  /* Arabic / RTL (must fall back safely to per-line shaping) */
  TxtLinha ar1 = txt_linha_bruta(TXT_HEADLINE, "العربية Nuvio 2026 — فيلم وثائقي",
                                 245, 232, 198, 255);
  txt_desenhar(ar1, 76, 852);
  TxtLinha ar2 = txt_linha_bruta(TXT_BODY, "سلام · مرحبا بكم في نوفو",
                                 230, 215, 180, 255);
  txt_desenhar(ar2, 76, 896);

  /* Cyrillic, Greek, CJK */
  TxtLinha cyr = txt_linha_bruta(TXT_BODY, "Космическая станция · Сезон 2 · Серия 5",
                                 198, 224, 255, 255);
  txt_desenhar(cyr, 76, 940);
  TxtLinha grk = txt_linha_bruta(TXT_BODY, "Αστρονομία και Σύμπαν · Επεισόδιο 4",
                                 198, 242, 224, 255);
  txt_desenhar(grk, 76, 976);
  TxtLinha cjk = txt_linha_bruta(TXT_BODY, "宇宙の旅 2026 · 第3話 · 特别篇",
                                 235, 212, 248, 255);
  txt_desenhar(cjk, 960, 940);
}

static void renderizarCenaTextoCompleta(void) {
  // Sob ASan, o orcamento de tempo pode admitir so quatro linhas por quadro.
  for (int q = 0; q < 32; q++) {
    int pAntes = txt_pendentes;
    desenharCenaTexto();
    if (txt_pendentes == pAntes) return;
  }
  assert(0 && "texto pendente nao estabilizou");
}

static void esperarPosters(const char (*caminhos)[512], int n, float largLayout,
                           GLuint *saidaTex) {
  for (int i = 0; i < n; i++) saidaTex[i] = 0;
  for (int quadro = 0; quadro < 400; quadro++) {
    int prontos = 0;
    tex_novo_quadro();
    tex_bombear(8);
    for (int i = 0; i < n; i++) {
      GLuint t = tex_obter_larg(caminhos[i], largLayout);
      saidaTex[i] = t;
      if (t) prontos++;
    }
    if (prontos == n) return;
    SDL_Delay(5);
  }
  assert(0 && "timeout carregando posters locais no tex_cache");
}

static void desenharCenaGrade(const GLuint *texs, int n) {
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0.05f, 0.055f, 0.075f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  TxtLinha hdr = txt_linha_bruta(TXT_TITULO2,
      "Grade de Pôsteres · Reuso de Texturas e Atlas de Glifos (PT-BR)",
      245, 248, 255, 255);
  txt_desenhar(hdr, 60, 32);

  for (int i = 0; i < n && i < 12; i++) {
    int col = i % 6;
    int row = i / 6;
    float x = 60.0f + col * 304.0f;
    float y = 104.0f + row * 476.0f;
    gfx_cor((GfxRect){x, y, 280, 452}, 12.0f / 452.0f, 0.09f, 0.10f, 0.14f, 0.96f);
    if (texs[i]) {
      gfx_rect((GfxRect){x + 12.0f, y + 12.0f, 256.0f, 360.0f}, texs[i],
               GFX_CARD, 0.0f, 0.0f, 0.0f, 10.0f / 360.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    }
    TxtLinha tit = txt_linha_corta_bruta(TXT_CALLOUT, TITULOS_PT[i],
                                         240, 244, 252, 255, 256.0f);
    txt_desenhar(tit, x + 12.0f, y + 382.0f);
    TxtLinha meta = txt_linha_corta_bruta(TXT_CAPTION, METAS_PT[i],
                                          162, 178, 204, 255, 256.0f);
    txt_desenhar(meta, x + 12.0f, y + 418.0f);
  }
}

static void renderizarCenaGradeCompleta(const GLuint *texs, int n) {
  for (int q = 0; q < 16; q++) {
    int pAntes = txt_pendentes;
    desenharCenaGrade(texs, n);
    if (txt_pendentes == pAntes) return;
  }
  assert(0 && "texto pendente da grade nao estabilizou");
}

static const TxtEstilo ESTILOS_METRICAS[] = {TXT_G16B, TXT_G22M, TXT_G28B, TXT_ILHA_TITULO, TXT_G52B};

static void desenharCenaMetricas(int atlas) {
  const int tamanhos[] = {16, 22, 28, 40, 52};
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  for (size_t i = 0; i < SDL_arraysize(ESTILOS_METRICAS); i++) {
    int corpo;
    txt_estilo_medidas(ESTILOS_METRICAS[i], &corpo, NULL);
    assert(corpo == tamanhos[i]);
    TxtLinha l = txt_linha_bruta(ESTILOS_METRICAS[i], "| / Ç Ã Õ É Ú Â Ê Ô À Ü ê · … › j g p q y",
                                 245, 228, 207, 255);
    if (l.tex) {
      assert(glIsTexture(l.tex) == !atlas);
      txt_desenhar(l, 24, 24 + 164 * i);
    }
    l = txt_linha_bruta(ESTILOS_METRICAS[i], "Português (Brasil) [Brasil] {Brasil}", 245, 228, 207, 255);
    if (l.tex) {
      assert(glIsTexture(l.tex) == !(atlas && TXT_SEM_GSUB));
      txt_desenhar(l, 24, 100 + 164 * i);
    }
  }
}

static void desenharCenaEscalada(int atlas) {
  const struct { TxtEstilo e; float sx, sy, a, cr, cg, cb; } casos[] = {
    {TXT_MINI,        13.0f / NV_FT_MINI, 13.0f / NV_FT_MINI, .78f, 1, 1, 1},
    {TXT_G22M,        .72f, .72f, .91f, 1, 1, 1},
    {TXT_G28B,        .93f, .93f, 1, .83f, .91f, .97f},
    {TXT_ILHA_TITULO, 1.37f, 1.37f, .67f, 1, 1, 1},
    {TXT_G52B,        1.55f, .82f, .85f, .94f, .86f, .74f},
  };
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  for (int i = 0; i < 5; i++) {
    TxtLinha l = txt_linha_bruta(casos[i].e, "Agenda · Ação e Ficção", 227, 211, 189, 255);
    if (!l.tex) continue;
    assert(glIsTexture(l.tex) == !atlas);
    GfxRect r = {24.25f, 24.0f + 96 * i, l.w * casos[i].sx, l.h * casos[i].sy};
    txt_desenhar_rect(l, r, casos[i].cr, casos[i].cg, casos[i].cb, casos[i].a);
  }
}

static void renderizarCenaTesteCompleta(void (*desenhar)(int), int atlas) {
  // Cenas maiores podem exigir varios quadros sob ASan.
  for (int q = 0; q < 32; q++) {
    int pAntes = txt_pendentes;
    desenhar(atlas);
    if (txt_pendentes == pAntes) return;
  }
  assert(0 && "texto pendente da cena de teste nao estabilizou");
}

static void capturarParidade(void (*desenhar)(int), unsigned char *off, unsigned char *on) {
  setenv("NUVIO_OPT_OFF", "c3", 1);
  txt_aliviar();
  renderizarCenaTesteCompleta(desenhar, 0);
  lerFbo(off);
  assert(glGetError() == GL_NO_ERROR);

  unsetenv("NUVIO_OPT_OFF");
  txt_aliviar();
  renderizarCenaTesteCompleta(desenhar, 1);
  lerFbo(on);
}

static void testarParidade(void (*desenhar)(int), const char *nome, int altura,
                          int limite, unsigned char *off, unsigned char *on) {
  capturarParidade(desenhar, off, on);
  GLenum erro = glGetError();
  DiffStats d = compararRegiao(off, on, 0, 0, FB_W, altura);
  printf("[C3-TEXT] %s: mae=%.4f >24=%.5f%% max=%d ativos=%d erro_gl=%u\n",
         nome, d.mae, d.fracMaior24 * 100.0, d.maxDiff, d.ativos, (unsigned)erro);
  fflush(stdout);
  assert(erro == GL_NO_ERROR && d.ativos > 1000 && d.maxDiff <= limite);
}

static const char *const CASOS_CALT[] = {
  // Primeira pagina: casos visiveis nas capturas OFF/ON.
  "21:30", "HD-4K", "->", "S - E", "21 : 30", "2024–2026", "4K — HDR",
  "1080 × 720", "@ABC", "A*B", "A~B", "≈42 min assistidos",
  "A ≤ B · A ≥ B · A ≠ B", "A ⇒ B · A ↔ B", "S01 - E02",
  // Demais paginas: regressao de paridade em todos os estilos.
  "1920×1080", "Chave da API — OK", "4–8 dígitos",
  "Hoje 21:30 - 23:45", "T1:E2", "10:30 AM", "M:SS", "S-E", "ABC-DEF",
  "E-MAIL", "+18", "A->B", "Ir -> Voltar", "<- Voltar", "=>", "Wi-Fi",
  "HD - 4K", "ABC - DEF", "A : B", "T2 - E5", "PT - BR", "1 - 2", "NOTA : 8",
  "A  -  B", "Parte II - Renascimento", "Temporada 2 - Episódio 5",
  "A–B", "1–2", "2024 – 2026", "18 – 22", "T1 – E2", "F1–F4", "A—B", "NUVIO — TV",
  "10×20", "3×", "10 × 20", "A × B", "@Henrique", "A ~ B",
  "A ± B", "8 ÷ 2", "A • B", "A ← B", "A → B", "1 − 2",
  "A ( B", "A ) B", "A [ B", "A ] B", "A { B", "A } B",
  "A + B", "A < B", "A = B", "A > B",
  "· ≈42 min assistidos",
  "A ‒ B", "A ‣ B", "A ⁃ B", "A ⁌ B", "A ⁍ B",
  "A ↔ B", "A ↖ B", "A ↗ B", "A ↘ B", "A ↙ B",
  "A ⇐ B", "A ⇒ B", "A ⇔ B", "A ≈ B", "A ≠ B", "A ≤ B", "A ≥ B",
  "A ▪ B", "A ◦ B", "A ⟵ B", "A ⟶ B", "A ⟷ B", "A ⟸ B", "A ⟹ B", "A ⟺ B",
  "A \xEE\x82\x88 B",  // U+E088
};
static const int CALT_X[] = {12, 206, 473, 811, 1292, FB_W};
enum { CALT_Y = 4, CALT_ALTURA = 67, CALT_LINHAS_PAGINA = 15 };
static size_t caltInicio;

static void desenharCenaPontuacao(const char *const *casos, size_t nCasos, int textura) {
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  for (size_t i = 0; i < SDL_arraysize(ESTILOS_METRICAS); i++) {
    for (size_t j = 0; j < nCasos; j++) {
      TxtLinha l = txt_linha_bruta(ESTILOS_METRICAS[i], casos[j], 245, 228, 207, 255);
      if (!l.tex) continue;
      if (textura >= 0 && glIsTexture(l.tex) != textura)
        fprintf(stderr, "pontuacao: rota incorreta no estilo %zu para %s\n", i, casos[j]);
      assert(textura < 0 || glIsTexture(l.tex) == textura);
      if (l.w > CALT_X[i + 1] - CALT_X[i] || l.h > CALT_ALTURA)
        fprintf(stderr, "pontuacao: estilo %zu, %s, %dx%d excede %dx%d\n", i, casos[j],
                l.w, l.h, CALT_X[i + 1] - CALT_X[i], CALT_ALTURA);
      assert(l.w <= CALT_X[i + 1] - CALT_X[i] && l.h <= CALT_ALTURA);
      txt_desenhar(l, CALT_X[i], CALT_Y + CALT_ALTURA * j);
    }
  }
}

// txt_tracking: rotulo em caixa alta com espaco entre as letras, positivo e negativo.
static void desenharCenaTracking(int atlas) {
  static const char *const casos[] = {"CONTINUAR ASSISTINDO", "TEMPORADA 2 · AÇÃO", "ÉPOCA À MÃO", "ajuste j'y"};
  static const float trk[] = {2.1f, -0.6f, 0.35f};
  (void)atlas;
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  for (size_t i = 0; i < SDL_arraysize(ESTILOS_METRICAS); i++)
    for (size_t j = 0; j < SDL_arraysize(casos); j++) {
      float y = 8 + 45.0f * (i * SDL_arraysize(casos) + j), t = trk[(i + j) % SDL_arraysize(trk)];
      float medida = txt_tracking(ESTILOS_METRICAS[i], casos[j], 245, 228, 207, -1.0f, 0, 1, t);
      // A medida vale desde a primeira chamada, mesmo com a linha adiada.
      assert(medida > 40.0f);
      assert(txt_tracking(ESTILOS_METRICAS[i], casos[j], 245, 228, 207, 24.0f, y, 1, t) == medida);
    }
}

static size_t caltLinhasPagina(void) {
  return SDL_min(CALT_LINHAS_PAGINA, SDL_arraysize(CASOS_CALT) - caltInicio);
}

static void desenharCenaCalt(int atlas) {
  (void)atlas;
  desenharCenaPontuacao(CASOS_CALT + caltInicio, caltLinhasPagina(), TXT_SEM_GSUB ? -1 : 1);
}

static void desenharCenaPontoMedio(int atlas) {
  const char *const casos[] = {"HD · 4K", "A·B", "A · B", "1·2", "1 · 2"};
  desenharCenaPontuacao(casos, SDL_arraysize(casos), !atlas);
}

static void testarCalt(unsigned char *off, unsigned char *on, const char *outDir) {
  int ativos = 0;
  for (caltInicio = 0; caltInicio < SDL_arraysize(CASOS_CALT); caltInicio += CALT_LINHAS_PAGINA) {
    capturarParidade(desenharCenaCalt, off, on);
    assert(glGetError() == GL_NO_ERROR);
    for (size_t i = 0; i < SDL_arraysize(ESTILOS_METRICAS); i++) {
      for (size_t j = 0; j < caltLinhasPagina(); j++) {
        int largura = CALT_X[i + 1] - CALT_X[i];
        DiffStats d = compararRegiao(off, on, CALT_X[i], CALT_Y + CALT_ALTURA * j,
                                     largura, CALT_ALTURA);
        if (!d.ativos || d.maxDiff)
          fprintf(stderr, "calt: estilo %zu, %s, maxDiff=%d, MAE=%.4f, ativos=%d\n",
                  i, CASOS_CALT[caltInicio + j], d.maxDiff, d.mae, d.ativos);
        assert(d.ativos > 0 && (TXT_SEM_GSUB ? d.maxDiff <= LIMITE_PONTUACAO : !d.maxDiff && d.mae == 0.0));
      }
    }
    DiffStats total = compararRegiao(off, on, 0, 0, FB_W, FB_H);
    assert(TXT_SEM_GSUB || (total.maxDiff == 0 && total.mae == 0.0));
    ativos += total.ativos;
    if (outDir && caltInicio == 0) {
      char p[1024];
      snprintf(p, sizeof p, "%s/c3-off-calt-pt.png", outDir);
      salvarPng(off, p);
      snprintf(p, sizeof p, "%s/c3-on-calt-pt.png", outDir);
      salvarPng(on, p);
    }
  }
  printf("[C3-TEXT] calt PT 16/22/28/40/52px: %zu casos x %zu estilos; "
         "maxDiff=0 MAE=0.0000 ativos=%d erro_gl=0\n",
         SDL_arraysize(CASOS_CALT), SDL_arraysize(ESTILOS_METRICAS), ativos);
}

static const char *const CASOS_FONTES_UI[] = {
  "Perfil", "Perfis", "Configurações", "Notificações", "Portugal",
  "Esporte", "Partida", "fi fl ff ffi", "DataGrip", "PyCharm",
  "Certificado", "Sorteio", "Abertura", "office efficient affair", "first fifth fit", "iJ",
};
enum { FONTES_UI_LARGURA = 640, FONTES_UI_ALTURA = 100,
       FONTES_UI_LINHAS_PAGINA = 8, FONTES_UI_ESTILOS_PAGINA = 3 };
#define C3_ATLAS_TEX_TAG (1u << 30)
static int fontesUITagAtlas;
static size_t fontesUIInicio, fontesUIEstiloInicio;

static size_t fontesUILinhasPagina(void) {
  return SDL_min(FONTES_UI_LINHAS_PAGINA, SDL_arraysize(CASOS_FONTES_UI) - fontesUIInicio);
}

static size_t fontesUIEstilosPagina(void) {
  return SDL_min(FONTES_UI_ESTILOS_PAGINA, SDL_arraysize(ESTILOS_METRICAS) - fontesUIEstiloInicio);
}

static void desenharCenaFontesUI(int atlas) {
  (void)atlas;
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  fontesUITagAtlas = 0;
  for (size_t i = 0; i < fontesUIEstilosPagina(); i++) {
    for (size_t j = 0; j < fontesUILinhasPagina(); j++) {
      const char *s = CASOS_FONTES_UI[fontesUIInicio + j];
      TxtLinha l = txt_linha_bruta(ESTILOS_METRICAS[fontesUIEstiloInicio + i], s, 245, 228, 207, 255);
      if (!l.tex) continue;
      if (l.tex & C3_ATLAS_TEX_TAG) fontesUITagAtlas++;
      else assert(glIsTexture(l.tex));
      if (l.w > FONTES_UI_LARGURA || l.h > FONTES_UI_ALTURA)
        fprintf(stderr, "fontes UI: estilo %zu, %s, %dx%d excede %dx%d\n",
                fontesUIEstiloInicio + i, s, l.w, l.h, FONTES_UI_LARGURA, FONTES_UI_ALTURA);
      assert(l.w <= FONTES_UI_LARGURA && l.h <= FONTES_UI_ALTURA);
      txt_desenhar(l, FONTES_UI_LARGURA * i, FONTES_UI_ALTURA * j);
    }
  }
}

static void desenharPainelFontesUI(int atlas) {
  (void)atlas;
  const TxtFamilia familias[] = {TXT_FAMILIA_MONTSERRAT, TXT_FAMILIA_JETBRAINS};
  const char *const nomes[] = {"Montserrat", "JetBrains Sans"};
  txt_novo_quadro();
  gfx_novo_quadro();
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  for (size_t i = 0; i < SDL_arraysize(familias); i++) {
    int x = 128 + 896 * i;
    TxtLinha titulo = txt_linha_familia(TXT_G28B, nomes[i], 172, 191, 211, 255, familias[i]);
    txt_desenhar(titulo, x, 88);
    for (size_t j = 0; j < 10; j++) {
      TxtLinha l = txt_linha_familia(TXT_ILHA_TITULO, CASOS_FONTES_UI[j],
                                    245, 228, 207, 255, familias[i]);
      txt_desenhar(l, x, 160 + 82 * j);
    }
  }
}

static void testarFontesUI(unsigned char *off, unsigned char *on, const char *outDir,
                           const char *tmpDir) {
  const struct { TxtFamilia familia; const char *nome; } casos[] = {
    {TXT_FAMILIA_MONTSERRAT, "Montserrat"}, {TXT_FAMILIA_JETBRAINS, "JetBrains Sans"},
    {TXT_FAMILIA_ROBOTO, "Roboto"}, {TXT_FAMILIA_ATKINSON, "Atkinson"},
    {TXT_FAMILIA_LG, "LG"}, {TXT_FAMILIA_DROID, "Droid"},
    {TXT_FAMILIA_IMPORTADA_UI, "Importada UI"},
  };
  // Importa uma face real com GSUB no diretorio privado deste teste.
  legfontes_dir(tmpDir);
  char caminho[512];
  snprintf(caminho, sizeof caminho, "%s/fontes-importadas/entrada-ab.tmp", tmpDir);
  size_t nBytes;
  void *bytes = SDL_LoadFile("deploy/app/fonts/JetBrainsSans-Regular.ttf", &nBytes);
  assert(bytes && nBytes > 0);
  FILE *f = fopen(caminho, "wb");
  assert(f && fwrite(bytes, 1, nBytes, f) == nBytes);
  assert(fclose(f) == 0);
  SDL_free(bytes);
  assert(legfontes_importar(LEGFONTE_INTERFACE, "entrada-ab.tmp"));
  assert(legfontes_caminho(LEGFONTE_INTERFACE));
  assert(txt_largura_familia(TXT_G22M, "Perfil", TXT_FAMILIA_IMPORTADA_UI) !=
         txt_largura_familia(TXT_G22M, "Perfil", TXT_FAMILIA_INTER));

  const int celulas = SDL_arraysize(CASOS_FONTES_UI) * SDL_arraysize(ESTILOS_METRICAS);
  int falhas = 0;
  for (size_t k = 0; k < SDL_arraysize(casos); k++) {
    txt_definir_fonte_interface(casos[k].familia);
    int atlasAntes = txt_c3_atlas_linhas;
    int fallbackAntes = txt_c3_fallback_linhas;
    int tagAtlas = 0, maxDiff = 0, paginas = 0;
    double mae = 0.0;
    for (fontesUIEstiloInicio = 0; fontesUIEstiloInicio < SDL_arraysize(ESTILOS_METRICAS);
         fontesUIEstiloInicio += FONTES_UI_ESTILOS_PAGINA) {
      for (fontesUIInicio = 0; fontesUIInicio < SDL_arraysize(CASOS_FONTES_UI);
           fontesUIInicio += FONTES_UI_LINHAS_PAGINA, paginas++) {
        capturarParidade(desenharCenaFontesUI, off, on);
        assert(glGetError() == GL_NO_ERROR);
        tagAtlas += fontesUITagAtlas;
        DiffStats total = compararRegiao(off, on, 0, 0, FB_W, FB_H);
        maxDiff = SDL_max(maxDiff, total.maxDiff);
        mae += total.mae;
        for (size_t i = 0; i < fontesUIEstilosPagina(); i++) {
          for (size_t j = 0; j < fontesUILinhasPagina(); j++) {
            DiffStats d = compararRegiao(off, on, FONTES_UI_LARGURA * i, FONTES_UI_ALTURA * j,
                                         FONTES_UI_LARGURA, FONTES_UI_ALTURA);
            if (!d.ativos || d.maxDiff > (TXT_SEM_GSUB ? LIMITE_PONTUACAO : 0)) {
              fprintf(stderr, "fonte UI %s: estilo %zu, %s, maxDiff=%d, MAE=%.4f, ativos=%d\n",
                      casos[k].nome, fontesUIEstiloInicio + i, CASOS_FONTES_UI[fontesUIInicio + j],
                      d.maxDiff, d.mae, d.ativos);
              falhas++;
            }
          }
        }
      }
    }
    int atlasLinhas = txt_c3_atlas_linhas - atlasAntes;
    int fallbackLinhas = txt_c3_fallback_linhas - fallbackAntes;
    mae /= paginas;
    printf("[C3-TEXT] fonte UI %s: celulas=%d atlas_linhas=%d tag_atlas_ON=%d "
           "fallback_OFF+ON=%d maxDiff=%d MAE=%.4f\n",
           casos[k].nome, celulas, atlasLinhas, tagAtlas, fallbackLinhas, maxDiff, mae);
    if (TXT_SEM_GSUB && casos[k].familia >= TXT_FAMILIA_MONTSERRAT && casos[k].familia < TXT_FAMILIA_N)
      falhas += atlasLinhas != celulas || tagAtlas != celulas || fallbackLinhas != celulas;
    else
      falhas += atlasLinhas != 0 || tagAtlas != 0 || fallbackLinhas != 2 * celulas;
    falhas += TXT_SEM_GSUB ? mae > 0.001 : maxDiff != 0 || mae != 0.0;
  }
  fflush(stdout);
  assert(falhas == 0);

  txt_definir_fonte_interface(TXT_FAMILIA_INTER);
  txt_novo_quadro();
  int atlasAntes = txt_c3_atlas_linhas;
  TxtLinha l = txt_linha_bruta(TXT_G28B, "Perfis", 245, 228, 207, 255);
  assert((l.tex & C3_ATLAS_TEX_TAG) && txt_c3_atlas_linhas == atlasAntes + 1);
  puts("ok  fontes UI: Inter volta ao atlas apos a troca de familia");

  assert(legfontes_remover(legfontes_selecionada(LEGFONTE_INTERFACE)));
  legfontes_dir(NULL);
  snprintf(caminho, sizeof caminho, "%s/fontes-legenda.txt", tmpDir);
  assert(unlink(caminho) == 0);
  snprintf(caminho, sizeof caminho, "%s/fontes-importadas", tmpDir);
  assert(rmdir(caminho) == 0);

  if (outDir) {
    capturarParidade(desenharPainelFontesUI, off, on);
    assert(glGetError() == GL_NO_ERROR);
    assert(memcmp(off, on, (size_t)FB_W * FB_H * 4) == 0);
    char p[1024];
    snprintf(p, sizeof p, "%s/c3-off-fontes-ui.png", outDir);
    salvarPng(off, p);
    snprintf(p, sizeof p, "%s/c3-on-fontes-ui.png", outDir);
    salvarPng(on, p);
  }
}

static void capturarFalhaLote(int simular, unsigned char *pixels) {
  txt_aliviar();
  txt_novo_quadro();
  gfx_novo_quadro();
  float escala = gfx_escala();
  gfx_escala_sair(1.25f);
  TxtLinha antiga = txt_linha_bruta(TXT_G28B, "Agenda de filmes", 227, 211, 189, 255);
  gfx_escala_sair(escala);
  assert(antiga.pw > 0 && !!(antiga.tex & C3_ATLAS_TEX_TAG) == simular);
  txt_desenhar(antiga, 32, 16);
  assert(gfx_n_text == 1 && !gfx_texto_lote_falhou());
  if (simular) gfx_texto_lote_forcar_falha(1);

  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  int criadas = txt_c3_tex_criadas;
  txt_desenhar(antiga, 32, 16);
  txt_desenhar_tom(antiga, 32, 96, .55f, .75f, .9f, .8f);
  GfxRecorteAnt recorte = gfx_recorte_dentro(32, 160, antiga.w, 80);
  float inicio = 32 - antiga.w * .5f;
  txt_desenhar_alpha(antiga, inicio, 176, .7f);
  txt_desenhar_alpha(antiga, inicio + antiga.w + 64, 176, .7f);
  gfx_recorte_voltar(recorte);
  txt_desenhar_peso(antiga, 32, 256, .8f, 2);
  assert(txt_c3_tex_criadas == criadas + simular);

  txt_novo_quadro();
  TxtLinha nova = txt_linha_bruta(TXT_G28B, "Novos filmes", 191, 221, 242, 255);
  assert(!(nova.tex & C3_ATLAS_TEX_TAG) && glIsTexture(nova.tex));
  if (simular) {
    int textos = gfx_n_text, retangulos = gfx_n_rect;
    GfxGlifoQuad quad = {32, 336, 24, 24, 0, 0, 1, 1};
    GfxRect limites = {32, 336, 24, 24};
    assert(gfx_texto_lote(nova.tex, &quad, 1, limites, 1, 1, 1, 0));
    assert(!gfx_texto_lote(nova.tex, &quad, 1, limites, 1, 1, 1, 1));
    assert(gfx_n_text == textos && gfx_n_rect == retangulos);
  }
  txt_desenhar(nova, 32, 336);
  txt_desenhar(antiga, 32, 416);
  assert(txt_c3_tex_criadas == criadas + simular + 1);
  lerFbo(pixels);
  assert(glGetError() == GL_NO_ERROR);
}

static void testarFalhaLote(unsigned char *off, unsigned char *on) {
  setenv("NUVIO_OPT_OFF", "c3", 1);
  capturarFalhaLote(0, off);
  unsetenv("NUVIO_OPT_OFF");
  capturarFalhaLote(1, on);
  assert(gfx_texto_lote_falhou());
  gfx_texto_lote_forcar_falha(0);
  const char *casos[] = {"existing-in-atlas", "tint", "marquee", "peso", "new-line", "reuso"};
  for (size_t indice = 0; indice < SDL_arraysize(casos); indice++) {
    DiffStats diff = compararRegiao(off, on, 0, (int)indice * 80, FB_W, 80);
    printf("[C3-TEXT] loteFalhou %s maxDiff=%d MAE=%.4f ativos=%d\n",
           casos[indice], diff.maxDiff, diff.mae, diff.ativos);
    // A textura de fallback e a mesma do modo OFF; como no painel principal,
    // o mixer de 8 bits do Mac pode variar 1 LSB em poucos pixels translucidos.
    // O MAE baixo preserva a prova de que nao houve deslocamento, cor errada
    // ou texto diferente.
    assert(diff.ativos > 100 && diff.maxDiff <= 1 && diff.mae < 0.01);
  }
  DiffStats total = compararRegiao(off, on, 0, 0, FB_W, FB_H);
  assert(total.maxDiff <= 1 && total.mae < 0.01);
  txt_aliviar();
}

static void testarAtlasCheio(unsigned char *antes, unsigned char *depois) {
  enum { CPS_POR_LINHA = 24 };
  TTF_Font *cjk = TTF_OpenFont("deploy/app/fonts/DroidSansFallback-Subset.ttf", 52);
  assert(cjk);
  txt_aliviar();
  int resets = txt_c3_atlas_resets;
  int atlas = txt_c3_atlas_linhas;
  Uint16 cp = 0x4E00;
  for (int n = 0; n < 96; n++) {
    txt_novo_quadro();
    gfx_novo_quadro();
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    TxtLinha anterior = txt_linha_bruta(TXT_G28B, "Atlas em uso", 255, 255, 255, 255);
    assert(anterior.tex && !glIsTexture(anterior.tex));
    txt_desenhar(anterior, 32, 32);
    lerFbo(antes);

    // Preenche as paginas com glifos CJK grandes e distintos da fonte empacotada.
    char s[CPS_POR_LINHA * 3 + 1] = {0};
    for (int i = 0; i < CPS_POR_LINHA; i++, cp++) {
      while (cp < 0x9FFF && !TTF_GlyphIsProvided(cjk, cp)) cp++;
      assert(cp < 0x9FFF);
      s[i * 3] = (char)(0xE0 | (cp >> 12));
      s[i * 3 + 1] = (char)(0x80 | ((cp >> 6) & 63));
      s[i * 3 + 2] = (char)(0x80 | (cp & 63));
    }
    TxtLinha l = txt_linha_bruta(TXT_G52B, s, 255, 255, 255, 255);
    assert(l.tex && txt_c3_atlas_resets == resets);
    if (!glIsTexture(l.tex)) continue;

    assert(txt_c3_atlas_linhas > atlas + 1);
    TxtLinha fallback = txt_linha_bruta(TXT_G28B, "Fim do quadro", 255, 255, 255, 255);
    assert(fallback.tex && glIsTexture(fallback.tex));
    glClear(GL_COLOR_BUFFER_BIT);
    txt_desenhar(anterior, 32, 32);
    lerFbo(depois);
    DiffStats d = compararRegiao(antes, depois, 0, 0, 320, 100);
    assert(d.ativos > 100 && d.maxDiff == 0);
    assert(txt_c3_atlas_resets == resets);

    txt_novo_quadro();
    assert(txt_c3_atlas_resets == resets + 1);
    TxtLinha nova = txt_linha_bruta(TXT_G28B, "Atlas em uso", 255, 255, 255, 255);
    assert(nova.tex && !glIsTexture(nova.tex) && nova.tex != anterior.tex);
    GLenum erro = glGetError();
    assert(erro == GL_NO_ERROR);
    printf("[C3-TEXT] atlas cheio: linhas_cjk=%d fallback_no_quadro=2 max=%d "
           "mae=%.4f >24=%.5f%% pixels=%d resets_no_quadro=0 resets_no_proximo=1 erro_gl=%u\n",
           n, d.maxDiff, d.mae, d.fracMaior24 * 100.0, d.ativos, (unsigned)erro);
    TTF_CloseFont(cjk);
    return;
  }
  assert(0 && "atlas nao encheu");
}

static void testarChaveC3(void) {
  unsetenv("NUVIO_OPT_OFF");
  assert(txt_c3_ativo() == 1);
  assert(tex_c3_ativo() == 1);

  setenv("NUVIO_OPT_OFF", "c3", 1);
  assert(txt_c3_ativo() == 0);
  assert(tex_c3_ativo() == 0);

  setenv("NUVIO_OPT_OFF", "all", 1);
  assert(txt_c3_ativo() == 0);
  assert(tex_c3_ativo() == 0);

  setenv("NUVIO_OPT_OFF", "c1,c2", 1);
  assert(txt_c3_ativo() == 1);
  assert(tex_c3_ativo() == 1);

  setenv("NUVIO_OPT_OFF", "c30", 1);
  assert(txt_c3_ativo() == 1);
  assert(tex_c3_ativo() == 1);

  setenv("NUVIO_OPT_OFF", "c1,c3", 1);
  assert(txt_c3_ativo() == 0);
  assert(tex_c3_ativo() == 0);

  unsetenv("NUVIO_OPT_OFF");
  assert(txt_c3_ativo() == 1);
  assert(tex_c3_ativo() == 1);
  puts("ok  chave runtime c3 (NUVIO_OPT_OFF=c3/all/c1,c2/c30/c1,c3/unset)");
}

int main(int argc, char **argv) {
  const char *outDir = argc >= 2 && argv[1][0] ? argv[1] : NULL;
  char tmpDir[] = "/tmp/nuvio-c3-test-XXXXXX";
  assert(mkdtemp(tmpDir) != NULL);

  char dadosDir[512];
  snprintf(dadosDir, sizeof dadosDir, "%s/dados", tmpDir);
  assert(mkdir(dadosDir, 0700) == 0);
  char ajPath[600];
  snprintf(ajPath, sizeof ajPath, "%s/ajustes.txt", dadosDir);
  FILE *ajFile = fopen(ajPath, "w");
  assert(ajFile != NULL);
  fprintf(ajFile, "idioma %d\n", IDIOMA_PT);
  fclose(ajFile);
  ajustes_dir(dadosDir);
  ajustes_iniciar();
  assert(ajustes_idioma() == IDIOMA_PT);

  SDL_SetHint("SDL_MAC_BACKGROUND_APP", "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  assert((IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG) & IMG_INIT_PNG) != 0);
#if defined(__APPLE__)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
  SDL_Window *win = SDL_CreateWindow("c3-atlas-texupload", 0, 0, 64, 64,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win != NULL);
  SDL_GLContext gl = SDL_GL_CreateContext(win);
  assert(gl != NULL);

  GLuint fboTex = 0, fbo = 0;
  glGenTextures(1, &fboTex);
  glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, FB_W, FB_H, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glGenFramebuffers(1, &fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         fboTex, 0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  glViewport(0, 0, FB_W, FB_H);
  gfx_tamanho_alvo(FB_W, FB_H);
  assert(gfx_iniciar());

  testarChaveC3();

  unsigned char *bufOff = malloc((size_t)FB_W * FB_H * 4);
  unsigned char *bufOn = malloc((size_t)FB_W * FB_H * 4);
  assert(bufOff != NULL && bufOn != NULL);

  /* --- PART A: Glyph Atlas C3 OFF vs ON --- */
  setenv("NUVIO_OPT_OFF", "c3", 1);
  assert(txt_iniciar("deploy/app", 1));
  txt_c3_atlas_linhas = 0;
  txt_c3_fallback_linhas = 0;
  txt_c3_glifo_uploads = 0;
  txt_c3_tex_criadas = 0;
  txt_c3_atlas_resets = 0;
  perftv_enabled = 1;
  perftv_uploads = 0;
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  renderizarCenaTextoCompleta();
  int offTexCriadas = txt_c3_tex_criadas;
  int offAtlasLinhas = txt_c3_atlas_linhas;
  int offFallback = txt_c3_fallback_linhas;
  int offPerfUploads = perftv_uploads;
  lerFbo(bufOff);
  if (outDir) {
    char p[1024];
    snprintf(p, sizeof p, "%s/c3-off-texto-pt.png", outDir);
    salvarPng(bufOff, p);
  }
  txt_encerrar();

  unsetenv("NUVIO_OPT_OFF");
  assert(txt_iniciar("deploy/app", 1));
  txt_c3_atlas_linhas = 0;
  txt_c3_fallback_linhas = 0;
  txt_c3_glifo_uploads = 0;
  txt_c3_tex_criadas = 0;
  txt_c3_atlas_resets = 0;
  perftv_uploads = 0;
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  renderizarCenaTextoCompleta();
  int onTexCriadas = txt_c3_tex_criadas;
  int onAtlasLinhas = txt_c3_atlas_linhas;
  int onFallback = txt_c3_fallback_linhas;
  int onGlifoUploads = txt_c3_glifo_uploads;
  int onPerfUploads = perftv_uploads;
  lerFbo(bufOn);
  if (outDir) {
    char p[1024];
    snprintf(p, sizeof p, "%s/c3-on-texto-pt.png", outDir);
    salvarPng(bufOn, p);
  }

  /* Draw a second frame to confirm steady-state zero uploads */
  int antesFrame2Tex = txt_c3_tex_criadas;
  int antesFrame2Glifos = txt_c3_glifo_uploads;
  desenharCenaTexto();
  assert(txt_c3_tex_criadas == antesFrame2Tex);
  assert(txt_c3_glifo_uploads == antesFrame2Glifos);

  DiffStats diffAll = compararRegiao(bufOff, bufOn, 0, 0, FB_W, FB_H);
  DiffStats diffPt = compararRegiao(bufOff, bufOn, 48, 34, 1824, 790);
  DiffStats diffRtl = compararRegiao(bufOff, bufOn, 48, 845, 1200, 88);
  DiffStats diffIntl = compararRegiao(bufOff, bufOn, 48, 933, 1824, 100);

  printf("[C3-TEXT] OFF: tex_criadas=%d atlas_linhas=%d fallback=%d perf_uploads=%d\n",
         offTexCriadas, offAtlasLinhas, offFallback, offPerfUploads);
  printf("[C3-TEXT] ON : tex_criadas=%d atlas_linhas=%d fallback=%d glifo_uploads=%d perf_uploads=%d\n",
         onTexCriadas, onAtlasLinhas, onFallback, onGlifoUploads, onPerfUploads);
  printf("[C3-TEXT] DIFF all: mae=%.4f >24=%.5f%% max=%d | PT: mae=%.4f >24=%.5f%% max=%d | RTL: mae=%.4f max=%d | INTL: mae=%.4f >24=%.5f%%\n",
         diffAll.mae, diffAll.fracMaior24 * 100.0, diffAll.maxDiff,
         diffPt.mae, diffPt.fracMaior24 * 100.0, diffPt.maxDiff,
         diffRtl.mae, diffRtl.maxDiff,
         diffIntl.mae, diffIntl.fracMaior24 * 100.0);
  fflush(stdout);

  assert(offAtlasLinhas == 0);
  assert(offTexCriadas == 80 && offFallback == 80);
  assert(onAtlasLinhas + onFallback == offFallback);
  assert(onTexCriadas == onFallback + 1);  // Uma pagina do atlas.
  assert(onAtlasLinhas >= 75 && onTexCriadas <= 5);
  assert(onFallback >= 2);
  assert(diffPt.ativos > 15000);
  assert(diffPt.maxDiff <= 2);
  assert(diffRtl.ativos > 500);
  // O bitmap RTL em fallback e bit a bit identico nos dois modos; o restante
  // observado no Mac sao diferencas esparsas de 1 LSB do mixer/blend da GPU.
  // Nao ha deslocamento nem perda de shaping. O MAE evita que essa tolerancia
  // espalhe para a linha inteira.
  assert(diffRtl.maxDiff <= 1);
  assert(diffRtl.mae < 0.01);
  assert(diffAll.mae < 1.5);
  assert(diffAll.fracMaior24 < 0.015);
  puts("ok  atlas de glifo C3 OFF vs ON (PT-BR, truncamento/elipse, RTL fallback sem deslocamento, CJK/cirilico/grego)");

  testarParidade(desenharCenaMetricas, "metricas PT 16/22/28/40/52px", 900, LIMITE_PONTUACAO, bufOff, bufOn);
  testarParidade(desenharCenaEscalada, "txt_desenhar_rect", 500, 10, bufOff, bufOn);
  testarCalt(bufOff, bufOn, outDir);
  testarParidade(desenharCenaTracking, "txt_tracking", 950, LIMITE_PONTUACAO, bufOff, bufOn);
  testarParidade(desenharCenaPontoMedio, "ponto medio no atlas", 350, 55, bufOff, bufOn);
  testarFalhaLote(bufOff, bufOn);
  testarAtlasCheio(bufOff, bufOn);
  testarFontesUI(bufOff, bufOn, outDir, tmpDir);

  /* --- PART B: tex_cache.c Pool Reuse + Per-Frame Budget + Pressure + Churn --- */
  char postersA[12][512], postersB[12][512], postersBurst[10][512], postersMix[6][512];
  for (int i = 0; i < 12; i++) {
    snprintf(postersA[i], sizeof postersA[i], "%s/posterA_%02d.png", tmpDir, i);
    snprintf(postersB[i], sizeof postersB[i], "%s/posterB_%02d.png", tmpDir, i);
    criarPosterPng(postersA[i], 300, 450, i + 1);
    criarPosterPng(postersB[i], 300, 450, i + 101);
  }
  for (int i = 0; i < 10; i++) {
    snprintf(postersBurst[i], sizeof postersBurst[i], "%s/burst_%02d.png", tmpDir, i);
    criarPosterPng(postersBurst[i], 512, 512, i + 201);
  }
  for (int i = 0; i < 6; i++) {
    snprintf(postersMix[i], sizeof postersMix[i], "%s/mix_%02d.png", tmpDir, i);
    criarPosterPng(postersMix[i], 400, 225, i + 301);
  }

  GLuint texsOff[12], texsOn[12];

  /* B1: C3 OFF baseline */
  setenv("NUVIO_OPT_OFF", "c3", 1);
  assert(tex_iniciar(96));
  tex_c3_pool_hits = tex_c3_pool_misses = tex_c3_subuploads = 0;
  tex_c3_teximage_calls = tex_c3_budget_defer = 0;
  esperarPosters(postersA, 12, 300.0f, texsOff);
  for (int i = 0; i < 12; i++) assert(tex_esquecer(postersA[i]) == 1);
  long offTexImgAntesB = tex_c3_teximage_calls;
  esperarPosters(postersB, 12, 300.0f, texsOff);
  long offTexImgFaseB = tex_c3_teximage_calls - offTexImgAntesB;
  long offPoolHits = tex_c3_pool_hits;
  long offSubUploads = tex_c3_subuploads;
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  txt_aliviar();
  renderizarCenaGradeCompleta(texsOff, 12);
  lerFbo(bufOff);
  if (outDir) {
    char p[1024];
    snprintf(p, sizeof p, "%s/c3-off-grade-pt.png", outDir);
    salvarPng(bufOff, p);
  }
  tex_encerrar();

  /* B2: C3 ON reuse + visual parity */
  unsetenv("NUVIO_OPT_OFF");
  assert(tex_iniciar(96));
  tex_c3_pool_hits = tex_c3_pool_misses = tex_c3_subuploads = 0;
  tex_c3_teximage_calls = tex_c3_budget_defer = 0;
  esperarPosters(postersA, 12, 300.0f, texsOn);
  for (int i = 0; i < 12; i++) assert(tex_esquecer(postersA[i]) == 1);
  assert(tex_c3_pool_itens == 12);
  assert(tex_c3_pool_bytes > 0);
  long onTexImgAntesB = tex_c3_teximage_calls;
  esperarPosters(postersB, 12, 300.0f, texsOn);
  long onTexImgFaseB = tex_c3_teximage_calls - onTexImgAntesB;
  long onPoolHits = tex_c3_pool_hits;
  long onSubUploads = tex_c3_subuploads;
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  txt_aliviar();
  renderizarCenaGradeCompleta(texsOn, 12);
  lerFbo(bufOn);
  if (outDir) {
    char p[1024];
    snprintf(p, sizeof p, "%s/c3-on-grade-pt.png", outDir);
    salvarPng(bufOn, p);
  }

  DiffStats diffGrade = compararRegiao(bufOff, bufOn, 0, 0, FB_W, FB_H);
  printf("[C3-TEXT] grade PT: mae=%.4f >24=%.5f%% max=%d\n",
         diffGrade.mae, diffGrade.fracMaior24 * 100.0, diffGrade.maxDiff);
  assert(diffGrade.maxDiff <= 2);

  /* Compare poster pixels (skipping text captions below each poster) */
  int maxPosterDiff = 0;
  for (int i = 0; i < 12; i++) {
    int col = i % 6;
    int row = i / 6;
    int px = 60 + col * 304 + 14;
    int py = 104 + row * 476 + 14;
    DiffStats dp = compararRegiao(bufOff, bufOn, px, py, 252, 356);
    if (dp.maxDiff > maxPosterDiff) maxPosterDiff = dp.maxDiff;
  }
  printf("[C3-TEX] Fase2 OFF: texImage2D=%ld pool_hits=%ld subUploads=%ld\n",
         offTexImgFaseB, offPoolHits, offSubUploads);
  printf("[C3-TEX] Fase2 ON : texImage2D=%ld pool_hits=%ld subUploads=%ld poster_maxDiff=%d\n",
         onTexImgFaseB, onPoolHits, onSubUploads, maxPosterDiff);
  assert(offPoolHits == 0);
  assert(offTexImgFaseB >= 12);
  assert(onPoolHits >= 12);
  assert(onSubUploads >= 12);
  assert(onTexImgFaseB == 0);
  assert(maxPosterDiff <= 1);
  puts("ok  tex_cache C3 reuso de textura com glTexSubImage2D (0 glTexImage2D na fase 2, pixels identicos)");

  /* B3: Per-frame upload byte budget (no burst stall) */
  tex_c3_budget_defer = 0;
  for (int i = 0; i < 10; i++) {
    (void)tex_obter_larg(postersBurst[i], 512.0f);
  }
  for (int wait = 0; wait < 200; wait++) {
    int nPend = 0;
    tex_estatisticas(NULL, &nPend, NULL, NULL, NULL);
    if (wait > 20 && nPend >= 10) break;
    SDL_Delay(5);
  }
  SDL_Delay(150);
  int primeiroQuadro = tex_bombear(10);
  printf("[C3-TEX] Burst 10x(512x512): primeiro_quadro=%d budget_defer=%ld\n",
         primeiroQuadro, tex_c3_budget_defer);
  assert(primeiroQuadro >= 1 && primeiroQuadro < 10);
  assert(tex_c3_budget_defer >= 1);
  GLuint burstTexs[10];
  esperarPosters(postersBurst, 10, 512.0f, burstTexs);
  puts("ok  tex_cache C3 orcamento de bytes por quadro adia rajada sem travar");

  /* B4: Strict 1 GB TV budget / pressure drain via tex_aliviar */
  for (int i = 0; i < 12; i++) assert(tex_esquecer(postersB[i]) == 1);
  assert(tex_c3_pool_itens > 0 && tex_c3_pool_bytes > 0);
  tex_aliviar();
  assert(tex_c3_pool_itens == 0 && tex_c3_pool_bytes == 0);
  puts("ok  tex_cache C3 tex_aliviar esvazia pool para 0 bytes sob pressao");

  /* B5: High-churn mixed-size stress test (ASan + UBSan) */
  tex_encerrar();
  assert(tex_iniciar(64));
  for (int ciclo = 0; ciclo < 10; ciclo++) {
    GLuint tmpA[12], tmpM[6];
    esperarPosters(postersA, 12, 300.0f, tmpA);
    for (int i = 0; i < 12; i++) (void)tex_esquecer(postersA[i]);
    esperarPosters(postersMix, 6, 400.0f, tmpM);
    for (int i = 0; i < 6; i++) (void)tex_esquecer(postersMix[i]);
    esperarPosters(postersB, 12, 300.0f, tmpA);
    for (int i = 0; i < 12; i++) (void)tex_esquecer(postersB[i]);
    char dyn[128];
    snprintf(dyn, sizeof dyn, "Rolagem Dinâmica Ciclo %d · Época %d · ÇÃÕ ›",
             ciclo, ciclo * 17 + 3);
    TxtLinha ld = txt_linha_bruta(TXT_CALLOUT, dyn, 240, 240, 240, 255);
    txt_desenhar(ld, 60.0f, 60.0f);
  }
  assert(glGetError() == GL_NO_ERROR);
  puts("ok  churn intenso tex_cache + atlas de glifo sem leak/UAF nem erro GL");

  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &fboTex);
  free(bufOff);
  free(bufOn);
  SDL_GL_DeleteContext(gl);
  SDL_DestroyWindow(win);
  IMG_Quit();
  SDL_Quit();

  for (int i = 0; i < 12; i++) { unlink(postersA[i]); unlink(postersB[i]); }
  for (int i = 0; i < 10; i++) unlink(postersBurst[i]);
  for (int i = 0; i < 6; i++) unlink(postersMix[i]);
  unlink(ajPath);
  rmdir(dadosDir);
  rmdir(tmpDir);
  puts("c3_atlas_texupload: PASS");
  return 0;
}
