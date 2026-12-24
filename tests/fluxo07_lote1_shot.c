// Capturas 1080p do Fluxo 07 Lote 1 (35 Glass + 35 Solid = 70 PNGs)
// Alinhado 1:1 com CAPTURE-MAP.lote-1-hub-diario.json (revisao PR #1038 / P0-3).
#include "perfil.h"
#include "diarioui.h"
#include "perfildados.h"
#include "diarioperfil.h"
#include "diario.h"
#include "diarionuvem.h"
#include "catalogo.h"
#include "conquistasdados.h"
#include "farolficha.h"
#include "trava.h"
#define NV_SOCIALVIS_DEMO 1
#include "socialvis.h"
extern long long diarioui_relogio_teste;
#include "recomenda.h"
#include "salvos.h"
#include "caca.h"
#include "companion.h"
#include "ilha.h"
#include "trakt.h"
#include "simkl.h"
#include "sessao.h"
#include "perfis.h"
#include "ajustes.h"
#include "idioma.h"
#include "dados.h"
#include "gfx.h"
#include "gl_compat.h"
#include "text.h"
#include "tex_cache.h"
#include "ponteiro.h"
#include "logoapp.h"
#include "app.h"
#include "fluxo00_shot_common.h"

#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Relogio deterministico: 2026-11-28 20:14:00 UTC (Novembro 2026)
#define RELOGIO_FIXO ((time_t)1795896840)
time_t time(time_t *t) {
  if (t) *t = RELOGIO_FIXO;
  return RELOGIO_FIXO;
}

static long long dataUtc(int ano, int mes, int dia, int h, int m) {
  struct tm tm0;
  memset(&tm0, 0, sizeof tm0);
  tm0.tm_year = ano - 1900;
  tm0.tm_mon = mes - 1;
  tm0.tm_mday = dia;
  tm0.tm_hour = h;
  tm0.tm_min = m;
  return (long long)mktime(&tm0);
}

static void setSocialAtivo(int ativo, int vidro) {
  const char *dir = dados_dir();
  char path[768];
  FILE *f;
  assert(dir && dir[0]);
  snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  f = fopen(path, "w");
  assert(f);
  // ajustes.c: V_LIGA usa 0 = ligado, 1 = desligado (socialLocal 1 => recomenda_ativo() == 0)
  fprintf(f,
          "idioma 1\n"
          "trailerHero 1\n"
          "trailerAuto 1\n"
          "tamanhoUiLocal 0\n"
          "escalaTextoLocal 2\n"
          "escalaTextoVersaoLocal 2\n"
          "socialLocal %d\n",
          ativo ? 0 : 1);
  fclose(f);
  ajustes_dir(dir);
  assert(ajustes_idioma_ingles());
  ajustes_definir_vidro(vidro);
  assert(ajustes_vidro() == vidro);
  assert(ajustes_tamanho_ui() == 1.f && ajustes_escala_texto() == 1.f);
  ajustes_acento_entrada(1);
  assert(recomenda_ativo() == (ativo ? 1 : 0));
}

static void gravarSessaoTeste(void) {
  dados_gravar("sessao.txt",
    "eyJhbGciOiJub25lIn0.eyJzdWIiOiJudXZpby1jb250YS0xIiwiZXhwIjoyNTAwMDAwMDAwfQ.sig\n"
    "ref-token-1\n0\n");
  sessao_iniciar();
  assert(sessao_logada() == 1);
  dados_gravar("perfis.txt",
    "1\t0\t1\t0\t#3A88F0\tHenrique\tdeploy/app/art/elenco/00_0.jpg\t\t0\n"
    "2\t0\t0\t0\t#E05A9F\tMarina\tdeploy/app/art/elenco/00_1.jpg\t\t0\n"
    "3\t0\t0\t0\t#3DD9A0\tLucas\tdeploy/app/art/elenco/00_2.jpg\t\t0\n");
  dados_gravar("perfil.txt", "1\n");
  perfis_carregar_ativo();
}

static void semearRecomendacoes(void) {
  const char *dir = dados_dir();
  char path[768];
  FILE *f;
  long long ag = (long long)RELOGIO_FIXO;
  assert(dir && dir[0]);
  snprintf(path, sizeof path, "%s/recomendacoes.txt", dir);
  f = fopen(path, "wb");
  assert(f);
  fprintf(f, "# nuvio recomendacoes v2\n");
  // Fixture recomenda-v1.json#A: exatamente 3 recomendacoes no total, 2 novas (lido=0)
  fprintf(f, "7\t%lld\t0\t2\tmovie\t1994\ttrakt:gustavo\tGustavo\ttt0111161\t"
             "deploy/app/art/00.jpg\t\t93\tdeploy/app/art/elenco/00_0.jpg\t"
             "The Shawshank Redemption\n", ag - 900);
  fprintf(f, "6\t%lld\t0\t-1\tseries\t2008\tnuvio:9a1c\tMarina\ttt0903747\t"
             "deploy/app/art/01.jpg\tMust watch finale\t95\t\t"
             "Breaking Bad\n", ag - 9000);
  fprintf(f, "5\t%lld\t1\t4\tmovie\t2014\ttrakt:gustavo\tGustavo\ttt2582802\t"
             "deploy/app/art/02.jpg\t\t85\tdeploy/app/art/elenco/00_0.jpg\t"
             "Whiplash\n", ag - 200000);
  fclose(f);
  recomenda_iniciar();
  assert(recomenda_n() == 3);
  assert(recomenda_n_novas() == 2);
}

static void addDiario(const char *id, char tipo, int t, int e, long long q,
                      unsigned char nota, unsigned short flags, unsigned short tags,
                      unsigned comPerfis, int dormiuSeg, int durSeg,
                      char orig, unsigned cor,
                      const char *titulo, int ano, const char *poster) {
  DiarioEntrada d;
  memset(&d, 0, sizeof d);
  d.hora = -1;
  snprintf(d.id, sizeof d.id, "%s", id);
  d.tipo = tipo;
  d.temporada = t;
  d.episodio = e;
  d.quando = q;
  d.nota10 = nota;
  d.flags = flags;
  d.tags = tags;
  d.comPerfis = comPerfis;
  d.dormiuSeg = dormiuSeg;
  d.durSeg = durSeg;
  d.origem = orig;
  d.cor = cor;
  assert(diario_adicionar(0, &d) >= 0);
  diario_nome_definir(id, titulo, ano, poster);
}

static void semearCatalogo(int gravarFichas) {
  const char *dir = dados_dir();
  static const struct {
    const char *id, *tipo, *tit, *meta, *poster, *backdrop, *pais, *lang;
  } CAT[15] = {
    { "tt0068646",  "movie",  "The Godfather",            "1972", "deploy/app/art/poster/04.jpg", "deploy/app/art/04.jpg", "US", "en" },
    { "tt0083658",  "movie",  "Blade Runner",             "1982", "deploy/app/art/poster/05.jpg", "deploy/app/art/05.jpg", "US", "en" },
    { "tt0110912",  "movie",  "Pulp Fiction",             "1994", "deploy/app/art/poster/06.jpg", "deploy/app/art/06.jpg", "US", "en" },
    { "tt0111161",  "movie",  "The Shawshank Redemption", "1994", "deploy/app/art/poster/00.jpg", "deploy/app/art/00.jpg", "US", "en" },
    { "tt0209144",  "movie",  "Memento",                  "2000", "deploy/app/art/poster/07.jpg", "deploy/app/art/07.jpg", "US", "en" },
    { "tt0468569",  "movie",  "The Dark Knight",          "2008", "deploy/app/art/poster/08.jpg", "deploy/app/art/08.jpg", "GB", "en" },
    { "tt0903747",  "series", "Breaking Bad",             "2008", "deploy/app/art/poster/01.jpg", "deploy/app/art/01.jpg", "US", "en" },
    { "tt0816692",  "movie",  "Interstellar",             "2014", "deploy/app/art/poster/09.jpg", "deploy/app/art/09.jpg", "US", "en" },
    { "tt2582802",  "movie",  "Whiplash",                 "2014", "deploy/app/art/poster/02.jpg", "deploy/app/art/02.jpg", "US", "en" },
    { "tt2543164",  "movie",  "Arrival",                  "2016", "deploy/app/art/poster/13.jpg", "deploy/app/art/13.jpg", "CA", "fr" },
    { "tt1856101",  "movie",  "Blade Runner 2049",        "2017", "deploy/app/art/poster/14.jpg", "deploy/app/art/14.jpg", "JP", "ja" },
    { "tt6751668",  "movie",  "Parasite",                 "2019", "deploy/app/art/poster/11.jpg", "deploy/app/art/11.jpg", "KR", "ko" },
    { "tt11280740", "series", "Severance",                "2022", "deploy/app/art/poster/12.jpg", "deploy/app/art/12.jpg", "US", "en" },
    { "tt14452776", "series", "The Bear",                 "2022", "deploy/app/art/poster/01.jpg", "deploy/app/art/01.jpg", "US", "en" },
    { "tt15239678", "movie",  "Dune: Part Two",           "2024", "deploy/app/art/poster/10.jpg", "deploy/app/art/10.jpg", "US", "en" }
  };
  CatItem itens[15];
  memset(itens, 0, sizeof itens);
  for (int i = 0; i < 15; i++) {
    snprintf(itens[i].imdb, sizeof itens[i].imdb, "%s", CAT[i].id);
    snprintf(itens[i].tipo, sizeof itens[i].tipo, "%s", CAT[i].tipo);
    snprintf(itens[i].titulo, sizeof itens[i].titulo, "%s", CAT[i].tit);
    snprintf(itens[i].meta, sizeof itens[i].meta, "%s", CAT[i].meta);
    snprintf(itens[i].poster, sizeof itens[i].poster, "%s", CAT[i].poster);
    snprintf(itens[i].backdrop, sizeof itens[i].backdrop, "%s", CAT[i].backdrop);
    snprintf(itens[i].pais, sizeof itens[i].pais, "%s", CAT[i].pais);
  }
  cat_definir_tudo(itens, 15, NULL, 0);

  if (gravarFichas) {
    FarolFichaCache *fc = calloc(1, sizeof *fc);
    char fpath[768];
    assert(fc);
    farolficha_cache_iniciar(fc);
    for (int i = 0; i < 15; i++) {
      FarolFicha ff;
      if (farolficha_ler_item(&itens[i], &ff)) {
        ff.idioma = (uint16_t)(((unsigned char)CAT[i].lang[0] << 8) |
                                (unsigned char)CAT[i].lang[1]);
        farolficha_guardar(fc, &ff);
      }
    }
    assert(dir && dir[0]);
    snprintf(fpath, sizeof fpath, "%s/farol-fichas.bin", dir);
    assert(farolficha_gravar(fc, fpath) == 1);
    free(fc);
  }
}

static void semearDiario(const char *sub) {
  char dono[64];
  snprintf(dono, sizeof dono, "f07-l1-shot-%s", sub);
  diario_esquecer();
  diario_dono(dono);
  diario_iniciar();

  // Novembro 2026 (13 entradas): cobre D-01 (slot 0 Severance), D-04, D-03, D-08, D-09 (The Bear),
  // H-01, H-07 (Parceiros de sofa + Pegou no sono + Ano em cores + pico sabado ~21h > 1 sessao), H-08 (2010s)
  addDiario("tt11280740", DIARIO_SERIE, 2, 8, dataUtc(2026, 11, 28, 21, 10),
            9, DIARIO_F_CORACAO | DIARIO_F_JUNTOS, (1u << 0) | (1u << 3),
            (1u << 1) | (1u << 2), 0, 3120,
            DIARIO_ORIG_PLAYER, 0x3A88F0u, "Severance", 2025, "deploy/app/art/poster/12.jpg");
  addDiario("tt11280740", DIARIO_SERIE, 2, 7, dataUtc(2026, 11, 26, 20, 45),
            9, 0, (1u << 0),
            (1u << 1), 0, 3000,
            DIARIO_ORIG_PLAYER, 0x3A88F0u, "Severance", 2025, "deploy/app/art/poster/12.jpg");
  addDiario("tt15239678", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 27, 21, 0),
            9, DIARIO_F_CORACAO | DIARIO_F_JUNTOS, (1u << 0),
            (1u << 1), 0, 9960,
            DIARIO_ORIG_PLAYER, 0xD28A42u, "Dune: Part Two", 2024, "deploy/app/art/poster/10.jpg");
  addDiario("tt14452776", DIARIO_SERIE, 3, 2, dataUtc(2026, 11, 25, 22, 15),
            8, DIARIO_F_DORMIU | DIARIO_F_PARCIAL, (1u << 1),
            0, 2040, 3120,
            DIARIO_ORIG_PLAYER, 0xE67E22u, "The Bear", 2024, "deploy/app/art/poster/01.jpg");
  addDiario("tt6751668", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 21, 21, 15),
            10, DIARIO_F_CORACAO | DIARIO_F_JUNTOS, (1u << 2),
            (1u << 1) | (1u << 2), 0, 7920,
            DIARIO_ORIG_TRAKT, 0xE05533u, "Parasite", 2019, "deploy/app/art/poster/11.jpg");
  addDiario("tt1856101", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 19, 22, 30),
            9, DIARIO_F_DORMIU | DIARIO_F_PARCIAL, (1u << 0),
            0, 5400, 9840,
            DIARIO_ORIG_PLAYER, 0x9B59B6u, "Blade Runner 2049", 2017, "deploy/app/art/poster/14.jpg");
  addDiario("tt2543164", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 16, 20, 0),
            9, DIARIO_F_DATA_APROX, 0,
            0, 0, 6960,
            DIARIO_ORIG_PLAYER, 0x3498DBu, "Arrival", 2016, "deploy/app/art/poster/13.jpg");
  addDiario("tt0816692", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 14, 21, 5),
            9, 0, (1u << 0),
            0, 0, 10140,
            DIARIO_ORIG_PLAYER, 0x4A90E2u, "Interstellar", 2014, "deploy/app/art/poster/09.jpg");
  addDiario("tt2582802", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 11, 20, 30),
            9, 0, 0,
            0, 0, 6420,
            DIARIO_ORIG_SIMKL, 0xF39C12u, "Whiplash", 2014, "deploy/app/art/poster/02.jpg");
  addDiario("tt0209144", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 7, 21, 10),
            8, 0, 0,
            0, 0, 6780,
            DIARIO_ORIG_PLAYER, 0x8E44ADu, "Memento", 2000, "deploy/app/art/poster/07.jpg");
  addDiario("tt0110912", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 5, 22, 0),
            9, DIARIO_F_CORACAO, 0,
            0, 0, 9240,
            DIARIO_ORIG_PLAYER, 0xC0392Bu, "Pulp Fiction", 1994, "deploy/app/art/poster/06.jpg");
  addDiario("tt0083658", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 4, 21, 30),
            8, 0, 0,
            0, 0, 7020,
            DIARIO_ORIG_PLAYER, 0x16A085u, "Blade Runner", 1982, "deploy/app/art/poster/05.jpg");
  addDiario("tt0068646", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 2, 20, 0),
            10, DIARIO_F_CORACAO, 0,
            0, 0, 10500,
            DIARIO_ORIG_PLAYER, 0xD35400u, "The Godfather", 1972, "deploy/app/art/poster/04.jpg");
  addDiario("tt0468569", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 1, 19, 45),
            9, 0, 0,
            0, 0, 9120,
            DIARIO_ORIG_TRAKT, 0x2980B9u, "The Dark Knight", 2008, "deploy/app/art/poster/08.jpg");

  // Outubro 2026 (4 registros, SEM sono): para H-06 (mes anterior) e D-06 (filtro sono vazio)
  addDiario("tt0468569", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 22, 20, 0),
            9, 0, 0, 0, 0, 9120,
            DIARIO_ORIG_PLAYER, 0x2980B9u, "The Dark Knight", 2008, "deploy/app/art/poster/08.jpg");
  addDiario("tt0083658", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 18, 21, 30),
            8, 0, 0, 0, 0, 7020,
            DIARIO_ORIG_PLAYER, 0x16A085u, "Blade Runner", 1982, "deploy/app/art/poster/05.jpg");
  addDiario("tt0111161", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 12, 21, 0),
            10, DIARIO_F_CORACAO, 0, 0, 0, 8520,
            DIARIO_ORIG_PLAYER, 0x2C3E50u, "The Shawshank Redemption", 1994, "deploy/app/art/poster/00.jpg");
  addDiario("tt0903747", DIARIO_SERIE, 5, 14, dataUtc(2026, 10, 5, 22, 15),
            10, DIARIO_F_JUNTOS, (1u << 0), (1u << 1), 0, 2880,
            DIARIO_ORIG_PLAYER, 0x27AE60u, "Breaking Bad", 2008, "deploy/app/art/poster/01.jpg");

  // Setembro 2026: 0 registros -> H-17 (Recentes antes de Setembro), D-07 (mes passado vazio), D-16 (folha dias vazia)

  // Agosto 2026 (4 registros): alimenta "Recentes antes de Setembro" em H-17 e cores anuais em H-07
  addDiario("tt0111161", DIARIO_FILME, 0, 0, dataUtc(2026, 8, 24, 21, 0),
            10, DIARIO_F_CORACAO, 0, 0, 0, 8520,
            DIARIO_ORIG_PLAYER, 0x2C3E50u, "The Shawshank Redemption", 1994, "deploy/app/art/poster/00.jpg");
  addDiario("tt0110912", DIARIO_FILME, 0, 0, dataUtc(2026, 8, 18, 22, 0),
            9, 0, 0, 0, 0, 9240,
            DIARIO_ORIG_PLAYER, 0xC0392Bu, "Pulp Fiction", 1994, "deploy/app/art/poster/06.jpg");
  addDiario("tt0068646", DIARIO_FILME, 0, 0, dataUtc(2026, 8, 11, 20, 0),
            10, 0, 0, 0, 0, 10500,
            DIARIO_ORIG_PLAYER, 0xD35400u, "The Godfather", 1972, "deploy/app/art/poster/04.jpg");
  addDiario("tt0083658", DIARIO_FILME, 0, 0, dataUtc(2026, 8, 4, 21, 15),
            8, 0, 0, 0, 0, 7020,
            DIARIO_ORIG_PLAYER, 0x16A085u, "Blade Runner", 1982, "deploy/app/art/poster/05.jpg");
}

static void semearJornadasTravasECelulares(void) {
  // 1) Jornada ativa customizada ("trilha:custom-sci-fi", 1 de 3 filmes visto -> 1/3)
  const unsigned char *u = (const unsigned char *)sessao_usuario();
  char hex[160], cacasArq[200];
  size_t n = 0;
  while (u && *u && n + 2 < sizeof hex) {
    snprintf(hex + n, 3, "%02x", *u++);
    n += 2;
  }
  hex[n] = 0;

  dados_gravar("caca-l-trilha_custom-sci-fi.txt",
    "v1 1795896840\n"
    "#nome\tModern Essentials\n"
    "#foto\tdeploy/app/art/poster/11.jpg\n"
    "496243\ttt6751668\t20190530\t0\tdeploy/app/art/poster/11.jpg\tParasite\n"
    "240\ttt0071562\t19741212\t0\tdeploy/app/art/poster/04.jpg\tThe Godfather Part II\n"
    "424\ttt0108052\t19931130\t0\tdeploy/app/art/poster/00.jpg\tSchindler's List\n");
  snprintf(cacasArq, sizeof cacasArq, "cacas-%s-p1.txt", hex[0] ? hex : "anon");
  dados_gravar(cacasArq,
    "v1\t6\t0\tcustom-sci-fi\t0\t0\t1795800000\t0\t0\tModern Essentials\tdeploy/app/art/poster/11.jpg\n");

  // Carregar a trilha via fio de background antes de perfil_abrir()
  for (int it = 0; it < 200; it++) {
    CacaInfo ci;
    caca_passo(1000u + (unsigned)it * 10u, 1);
    if (caca_n() == 1 && caca_info(0, &ci) && ci.total == 3 && ci.vistos == 1) break;
    SDL_Delay(5);
  }
  {
    CacaInfo ci;
    assert(caca_n() >= 1);
    assert(caca_info(0, &ci) && ci.total == 3 && ci.vistos == 1);
  }

  // 2) Exatamente 7 emblemas (CqEstado) considerando o que cqd_atualizar_local() ja extrai
  {
    CqEstado cq;
    memset(&cq, 0, sizeof cq);
    cqd_gravar(&cq);
    cqd_atualizar_local();
    cqd_carregar(&cq);
    static const char *const EXTRA_KEYS[7] = {
      "dir:kubrick", "dir:kurosawa", "dir:hitchcock", "dir:scorsese",
      "dir:coppola", "dir:bong", "saga:999001"
    };
    int curEarned = 0;
    for (int i = 0; i < cq.n; i++) if (cq.e[i].nivel >= 1) curEarned++;
    for (int i = 0; i < 7 && curEarned < 7; i++) {
      if (cqregra_buscar(&cq, EXTRA_KEYS[i])) continue;
      if (cqregra_registrar(&cq, EXTRA_KEYS[i], CQ_FAM_DIRETOR, "Director", 1, 1, 5, (long)RELOGIO_FIXO) >= 0) {
        cq.e[cq.n - 1].avisado = 1;
        curEarned++;
      }
    }
    assert(cqd_gravar(&cq) == 1);
  }

  // 3) 2 travas de serie ativas para perfil 1
  {
    static const TravaPerfil TP[3] = {
      { 1, 1, 0, 0, "Henrique", "deploy/app/art/elenco/00_0.jpg", "#3A88F0" },
      { 2, 0, 0, 0, "Marina",   "deploy/app/art/elenco/00_1.jpg", "#E05A9F" },
      { 3, 0, 0, 0, "Lucas",    "deploy/app/art/elenco/00_2.jpg", "#3DD9A0" }
    };
    static const int P12[2] = { 1, 2 };
    static const int P13[2] = { 1, 3 };
    trava_definir_conta(sessao_usuario());
    trava_definir_perfis(TP, 3, 1);
    if (trava_n() == 0) {
      assert(trava_criar("tt11280740", "Severance", "deploy/app/art/poster/12.jpg",
                         TRAVA_SEPARADOS, 0, P12, 2) >= 0);
      assert(trava_criar("tt14452776", "The Bear", "deploy/app/art/poster/01.jpg",
                         TRAVA_JUNTOS, 0, P13, 2) >= 0);
    }
  }

  // 4) 2 celulares pareados, 1 online
  {
    CompDispositivo disps[2];
    CompMotor *cm = companion_teste_motor();
    memset(disps, 0, sizeof disps);
    snprintf(disps[0].celId, sizeof disps[0].celId, "cel-1");
    snprintf(disps[0].nome, sizeof disps[0].nome, "iPhone 16 Pro");
    disps[0].escopoCasa = 0; disps[0].perfilDono = 1;
    disps[0].online = 1; disps[0].visivel = 1; disps[0].vistoEm = (uint32_t)RELOGIO_FIXO;
    snprintf(disps[1].celId, sizeof disps[1].celId, "cel-2");
    snprintf(disps[1].nome, sizeof disps[1].nome, "Pixel 9");
    disps[1].escopoCasa = 1; disps[1].perfilDono = 1;
    disps[1].online = 0; disps[1].visivel = 1; disps[1].vistoEm = (uint32_t)(RELOGIO_FIXO - 7200);
    comp_motor_aplicar_lista_rest(cm, disps, 2);
    cm->conectados = 1;
  }
}

static void limparEstadoPerfilUI(void) {
  CompMotor *cm = companion_teste_motor();
  comp_motor_aplicar_lista_rest(cm, NULL, 0);
  cm->conectados = 0;
  trava_esquecer();
}

static void preencherPerfilDados(PerfilDados *d, int ano, int mes) {
  diario_perfil_dados_mes(0, ano, mes, d, (long long)RELOGIO_FIXO);
  snprintf(d->nome, sizeof d->nome, "Henrique");
  snprintf(d->usuario, sizeof d->usuario, "@henrique");
  snprintf(d->avatar, sizeof d->avatar, "deploy/app/art/elenco/00_0.jpg");
  d->nGeneros = 4;
  snprintf(d->generos[0].nome, sizeof d->generos[0].nome, "Sci-Fi");   d->generos[0].quantidade = 12;
  snprintf(d->generos[1].nome, sizeof d->generos[1].nome, "Drama");    d->generos[1].quantidade = 9;
  snprintf(d->generos[2].nome, sizeof d->generos[2].nome, "Thriller"); d->generos[2].quantidade = 7;
  snprintf(d->generos[3].nome, sizeof d->generos[3].nome, "Mystery");  d->generos[3].quantidade = 4;
  d->ultimaSync = (long long)RELOGIO_FIXO;

  // Garantir backdrop landscape nos cards (preservando os destaques reais e destaquesRecentes de d)
  for (int i = 0; i < d->nDestaques; i++) {
    CatItem ci;
    if (!d->destaques[i].backdrop[0] && cat_copiar_por_id(d->destaques[i].id, NULL, &ci) && ci.backdrop[0]) {
      snprintf(d->destaques[i].backdrop, sizeof d->destaques[i].backdrop, "%s", ci.backdrop);
    }
    if (!d->destaques[i].backdrop[0] && d->destaques[i].poster[0]) {
      snprintf(d->destaques[i].backdrop, sizeof d->destaques[i].backdrop, "%s", d->destaques[i].poster);
    }
  }
}

static void teclaPerfil(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  perfil_evento(&e);
  e.type = SDL_KEYUP;
  perfil_evento(&e);
}

static void teclaDiario(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  diarioui_evento(&e);
  e.type = SDL_KEYUP;
  diarioui_evento(&e);
}

static void quadroLote1(Fluxo00Shot s, Uint32 t, int final,
                        void (*atualizar)(float, Uint32), void (*desenhar)(Uint32)) {
  // A última pose precisa de dois desenhos completos. O orçamento de texto
  // renova a cada quadro e os ícones carregam em segundo plano. Repetir só
  // o desenho mantém H-19 em 100 ms e a Ilha no instante programado.
  int completos = 0;
  for (int tentativa = 0; tentativa < 120; tentativa++) {
    int antes = txt_pendentes, pendentes = 0;
    fluxo00_shot_quadro(s, t);
    glClearColor(0.05f, 0.05f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (tentativa == 0) atualizar(0.05f, t);
    desenhar(t);
    ilha_relogio_visivel(1);
    ilha_posicionar(ILHA_POS_PERFIL);   // como app.c no Perfil e no Diario
    ilha_coberta(0);
    ilha_desenhar(t);
    glFlush();
    if (!final) return;
    tex_estatisticas(NULL, &pendentes, NULL, NULL, NULL);
    completos = !pendentes && txt_pendentes == antes ? completos + 1 : 0;
    if (completos == 2) return;
    if (pendentes) SDL_Delay(5);
  }
  assert(0 && "Fluxo 07: a captura ficou com texto ou textura pendente");
}

static void salvarPerfilShotEx(Fluxo00Shot s, const char *dir, const char *sub,
                               const char *spec, Uint32 agoraMs, Uint32 passoMs, int quadros) {
  char out[768];
  Uint32 t = agoraMs;
  for (int i = 0; i < quadros; i++) {
    t += passoMs;
    perfil_teste_definir_agora_ms(t, (long long)RELOGIO_FIXO);
    quadroLote1(s, t, i + 1 == quadros, perfil_atualizar, perfil_desenhar);
  }
  snprintf(out, sizeof out, "%s/%s/%s.png", dir, sub, spec);
  fluxo00_shot_png(s, out);
}

static void salvarPerfilShot(Fluxo00Shot s, const char *dir, const char *sub,
                             const char *spec, Uint32 agoraMs, int quadros) {
  salvarPerfilShotEx(s, dir, sub, spec, agoraMs, 50u, quadros);
}

static Uint32 dtClock = 5000u;
#ifdef __linux__
// A barra de 15 s da Ilha lê o relógio SDL. Só o fio que captura D-12 usa
// o tempo da cena. O decoder e os demais fios mantêm o relógio real.
static _Thread_local int relogioD12;
Uint32 __real_SDL_GetTicks(void);
Uint32 __wrap_SDL_GetTicks(void) {
  return relogioD12 ? dtClock : __real_SDL_GetTicks();
}
#endif

static void quadrosDiario(Fluxo00Shot s, int quadros) {
  for (int i = 0; i < quadros; i++) {
    dtClock += 50u;
    quadroLote1(s, dtClock, i + 1 == quadros, diarioui_atualizar, diarioui_desenhar);
  }
}

static void salvarDiarioShot(Fluxo00Shot s, const char *dir, const char *sub,
                             const char *spec, int quadros, int comIlha) {
  char out[768];
  if (comIlha) {
    // Na TV o usuário abre o aviso visível. A expansão do modal começa
    // só depois dessa ação e leva 320 ms (120 ms com movimento reduzido).
    quadrosDiario(s, 16);
    assert(ilha_mostrou("diario-cofre") && !ilha_modal_aberto());
    assert(!strcmp(ilha_aviso_vez(), "diario-cofre"));
#ifdef __linux__
    relogioD12 = 1;
    assert(SDL_GetTicks() == dtClock);
#endif
    assert(ilha_aviso_abrir());
  }
  quadrosDiario(s, quadros);
  if (comIlha) {
    assert(ilha_modal_aberto() == 1);
    assert(ilha_modal_teste_foco() == 0); // Guardar
#ifdef __linux__
    relogioD12 = 0;
#endif
  }
  snprintf(out, sizeof out, "%s/%s/%s.png", dir, sub, spec);
  fluxo00_shot_png(s, out);
}

static int pedirTexturas(void) {
  int faltam = 0;
  for (int pi = 0; pi <= 19; pi++) {
    char pbuf[64], bbuf[64];
    snprintf(pbuf, sizeof pbuf, "deploy/app/art/poster/%02d.jpg", pi);
    if (!tex_obter_larg(pbuf, 300.0f)) faltam++;
    snprintf(bbuf, sizeof bbuf, "deploy/app/art/%02d.jpg", pi);
    if (!tex_obter_larg(bbuf, 420.0f)) faltam++;
  }
  for (int ei = 0; ei <= 5; ei++) {
    char ebuf[64];
    snprintf(ebuf, sizeof ebuf, "deploy/app/art/elenco/00_%d.jpg", ei);
    if (!tex_obter_larg(ebuf, 120.0f)) faltam++;
  }
  return faltam;
}

static void warmupTexturas(Fluxo00Shot s) {
  // Avançar os 72 quadros com a fila cheia pode expirar as artes de H-06
  // a H-08. Publicar as 46 texturas no tamanho pedido antes de animar.
  int faltam = pedirTexturas();
  for (int i = 0; faltam && i < 600; i++) {
    tex_bombear(12);
    faltam = pedirTexturas();
    if (faltam) SDL_Delay(5);
  }
  assert(!faltam && "Fluxo 07: arte local indisponível no aquecimento");
  for (int w = 0; w < 72; w++) {
    Uint32 wt = (Uint32)(1000 + w * 20);
    fluxo00_shot_quadro(s, wt);
    glClearColor(0.05f, 0.05f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    perfil_atualizar(0.05f, wt);
    perfil_desenhar(wt);
    ilha_relogio_visivel(1);
    ilha_posicionar(1);
    ilha_coberta(0);
    ilha_desenhar(wt);
  }
}

static void capturarLote(Fluxo00Shot s, const char *saida, const char *sub, int vidro) {
  PerfilDados d11, d10, d09;
  static int gravouFichas = 0;

  gravarSessaoTeste();
  setSocialAtivo(1, vidro);
  semearRecomendacoes();
  setSocialAtivo(0, vidro); // Padrao Item 61 OFF para H-01..H-06, H-15..H-17
  trakt_definir("nvteste-token", "nvteste-cliente");
  socialvis_demo(3);
  semearCatalogo(!gravouFichas);
  gravouFichas = 1;
  semearDiario(sub);
  semearJornadasTravasECelulares();

  preencherPerfilDados(&d11, 2026, 11);
  preencherPerfilDados(&d10, 2026, 10);
  preencherPerfilDados(&d09, 2026, 9);
  assert(d11.plays > 0 && d11.destaquesRecentes == 0);
  assert(d10.plays > 0 && d10.destaquesRecentes == 0);
  assert(d09.plays == 0 && d09.destaquesRecentes == 1 && d09.nDestaques == 4);

  // ---------------- SECAO H: HUB DO PERFIL (H-01..H-19) ----------------
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(1000u, (long long)RELOGIO_FIXO);
  perfil_abrir();
  perfil_definir_dados(&d11);
  warmupTexturas(s);

  // H-01 (eTJ4D): Overview com dados (Nov 2026), recomenda_ativo() == 0, foco porta:diario
  perfil_focar_chave("porta:diario");
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  salvarPerfilShot(s, saida, sub, "H-01", 1500u, 8);

  // H-03 (kPwxU): porta:jornadas (1/3 + 7 emblemas)
  perfil_focar_chave("porta:jornadas");
  assert(!strcmp(perfil_foco_chave(), "porta:jornadas"));
  salvarPerfilShot(s, saida, sub, "H-03", 1700u, 4);

  // H-04 (c4LCd): porta:travas (2 travas de serie)
  perfil_focar_chave("porta:travas");
  assert(!strcmp(perfil_foco_chave(), "porta:travas"));
  salvarPerfilShot(s, saida, sub, "H-04", 1900u, 4);

  // H-05 (PDNZb): porta:celulares (1 online agora . 2 pareados)
  perfil_focar_chave("porta:celulares");
  assert(!strcmp(perfil_foco_chave(), "porta:celulares"));
  salvarPerfilShot(s, saida, sub, "H-05", 2100u, 4);

  // H-06 (PijoB): Outubro 2026 (mes anterior), foco perfil:mes
  perfil_focar_chave("perfil:mes");
  teclaPerfil(SDLK_LEFT); // Outubro 2026
  perfil_definir_dados(&d10);
  assert(!strcmp(perfil_foco_chave(), "perfil:mes"));
  salvarPerfilShot(s, saida, sub, "H-06", 2300u, 6);

  // H-17 (gc4DN): Setembro 2026 (0 reproducoes + Recentes antes de Setembro), foco porta:diario
  teclaPerfil(SDLK_LEFT); // Setembro 2026
  perfil_definir_dados(&d09);
  perfil_focar_chave("porta:diario");
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  salvarPerfilShot(s, saida, sub, "H-17", 2500u, 8);

  // H-18 (Z50jj): Overview Nov 2026 com 4a metrica "3 recommendations" (recomenda_ativo() == 1)
  setSocialAtivo(1, vidro);
  assert(recomenda_n() == 3 && recomenda_n_novas() == 2);
  perfil_definir_dados(&d11);
  perfil_focar_chave("porta:diario");
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  salvarPerfilShot(s, saida, sub, "H-18", 2700u, 6);
  setSocialAtivo(0, vidro);

  // H-15 (xoCyr): Atualizando com cache (Nov 2026)
  perfil_teste_estado_t9(PERFIL_ESTADO_ATUALIZANDO, NULL, 1, 2850u);
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  salvarPerfilShot(s, saida, sub, "H-15", 2900u, 4);

  // H-16 (v47oBy): Stale offline com cache (Nov 2026)
  perfil_definir_sync_epoch((long long)RELOGIO_FIXO - 300);
  perfil_teste_estado_t9(PERFIL_ESTADO_STALE, "Offline", 0, 0u);
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  salvarPerfilShot(s, saida, sub, "H-16", 3100u, 4);

  // H-07 (TBetP): Sobre voce (Horarios + Ano em cores + Parceiros de sofa + Pegou no sono + Mapa)
  perfil_teste_estado_t9(PERFIL_ESTADO_PRONTO, NULL, 0, 0u);
  perfil_teste_definir_aba(1);
  perfil_teste_sobre_focar(2 /* Z2_HORA */, 0, 9);
  assert(!strcmp(perfil_foco_chave(), "sobre:horarios"));
  salvarPerfilShot(s, saida, sub, "H-07", 3300u, 8);

  // H-08 (DuDzM): Mapa de Descobertas tela inteira com foco decada:2010
  perfil_teste_sobre_focar(6 /* Z2_MAPA */, 0, 9);
  perfil_teste_abrir_mapa(1);
  assert(!strcmp(perfil_foco_chave(), "decada:2010"));
  salvarPerfilShot(s, saida, sub, "H-08", 3500u, 8);
  perfil_teste_abrir_mapa(0);

  // Estados sem cache (Nov 2026)
  perfil_teste_definir_aba(0);
  perfil_definir_dados(NULL); // zera temDados para Nov 2026

  // H-19 (pHE4o): Primeira carga < 200ms (100ms): spinner inline "Loading...", centro limpo (SEM esqueleto)
  perfil_teste_estado_t9(PERFIL_ESTADO_CARREGANDO, NULL, 1, 4000u);
  perfil_focar_chave("porta:diario");
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  salvarPerfilShotEx(s, saida, sub, "H-19", 4000u, 50u, 2); // ultimo frame em t = 4100u (dt = 100ms < 200ms)

  // H-09 (SOy0l): Esqueleto >= 200ms
  salvarPerfilShotEx(s, saida, sub, "H-09", 4250u, 50u, 2); // ultimo frame em t = 4350u (dt = 350ms >= 200ms)

  // H-10 (M1Kt6): Erro bloqueante
  perfil_teste_estado_t9(PERFIL_ESTADO_ERRO, NULL, 0, 0u);
  assert(!strcmp(perfil_foco_chave(), "perfil:tentar"));
  salvarPerfilShot(s, saida, sub, "H-10", 4500u, 4);

  // H-11 (b54oOt): Perfil indisponivel
  perfil_teste_estado_t9(PERFIL_ESTADO_INDISPONIVEL, NULL, 0, 0u);
  assert(!strcmp(perfil_foco_chave(), "perfil:tentar"));
  salvarPerfilShot(s, saida, sub, "H-11", 4700u, 4);

  // H-12 (reX89): Perfil privado / historico nao compartilhado
  perfil_teste_estado_t9(PERFIL_ESTADO_PRIVADO, NULL, 0, 0u);
  assert(!strcmp(perfil_foco_chave(), "perfil:tentar"));
  salvarPerfilShot(s, saida, sub, "H-12", 4900u, 4);

  // H-13 (EbKcN): Sem atividade no mes
  perfil_teste_estado_t9(PERFIL_ESTADO_SEM_ATIVIDADE, NULL, 0, 0u);
  perfil_focar_chave("porta:diario");
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  salvarPerfilShot(s, saida, sub, "H-13", 5100u, 4);

  // Estados deslogados / vazios
  perfil_fechar();
  limparEstadoPerfilUI();
  sessao_sair();
  trakt_esquecer();
  socialvis_demo(0);
  diario_esquecer();
  diario_dono("f07-vazio");
  diario_iniciar();
  perfil_abrir();

  // H-14 (O1effy): Desconectado & Diario vazio
  assert(perfil_estado() == PERFIL_ESTADO_DESCONECTADO);
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  salvarPerfilShot(s, saida, sub, "H-14", 5300u, 14);

  // H-02 (HkQ5l): Vazio sem login (Nothing watched in November + No friends yet + chip Sign in)
  perfil_teste_estado_t9(PERFIL_ESTADO_PRONTO, NULL, 0, 0u);
  perfil_focar_chave("porta:diario");
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  salvarPerfilShot(s, saida, sub, "H-02", 6100u, 8);

  perfil_fechar();
  perfil_encerrar();

  // ---------------- SECAO D: DIARIO (D-01..D-16) ----------------
  gravarSessaoTeste();
  trakt_definir("nvteste-token", "nvteste-cliente");
  socialvis_demo(3);
  semearCatalogo(0);
  semearDiario(sub);
  diarioui_relogio_teste = RELOGIO_FIXO;

  diarioui_abrir(); // Novembro 2026 (slot 0: Severance S2E8)

  // D-01 (q6XOT): Mural Nov 2026 foco slot 0
  assert(!strcmp(diarioui_foco_chave(), "diario:tt11280740:2:8"));
  salvarDiarioShot(s, saida, sub, "D-01", 16, 0);

  // D-08 (GsXwp): Folha de nota e tags sobre Severance (nota 9 focada)
  diarioui_teste_abrir_nota();
  assert(!strcmp(diarioui_foco_chave(), "nota:9"));
  salvarDiarioShot(s, saida, sub, "D-08", 10, 0);
  teclaDiario(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) diarioui_atualizar(0.05f, (Uint32)(8200 + i * 50));

  // D-09 (q54JP2): Folha de acoes sobre The Bear S3E2 (slot 2, dormiu + parcial -> 4 linhas com setas chevron)
  teclaDiario(SDLK_RIGHT);
  teclaDiario(SDLK_RIGHT);
  diarioui_teste_abrir_acoes();
  assert(!strcmp(diarioui_foco_chave(), "acao:data"));
  salvarDiarioShot(s, saida, sub, "D-09", 10, 0);
  teclaDiario(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) diarioui_atualizar(0.05f, (Uint32)(8600 + i * 50));
  teclaDiario(SDLK_LEFT);
  teclaDiario(SDLK_LEFT);

  // D-04 (B0TG68): Diario filtrado por Filmes
  teclaDiario(SDLK_UP); // Z_FILTROS
  teclaDiario(SDLK_RIGHT); // DF_FILMES
  teclaDiario(SDLK_RETURN);
  assert(!strcmp(diarioui_foco_chave(), "diario:filtro:filmes"));
  salvarDiarioShot(s, saida, sub, "D-04", 8, 0);
  teclaDiario(SDLK_LEFT); // Volta para Tudo
  teclaDiario(SDLK_RETURN);

  // D-02 (hPjbL): Foco no banner de Ritmo do mes
  teclaDiario(SDLK_UP); // Z_RITMO
  assert(!strcmp(diarioui_foco_chave(), "diario:ritmo"));
  salvarDiarioShot(s, saida, sub, "D-02", 6, 0);

  // D-03 (mAOq7): Folha de Dias ativos populada (Novembro 2026, primeiro dia ativo = 2026-11-28)
  diarioui_teste_abrir_dias();
  assert(!strcmp(diarioui_foco_chave(), "dias:2026-11-28"));
  salvarDiarioShot(s, saida, sub, "D-03", 10, 0);
  teclaDiario(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) diarioui_atualizar(0.05f, (Uint32)(9000 + i * 50));

  // D-10 (wnrrL): Sincronizacao conectada (Cofre ligado + Trakt conectado + Sync now focado)
  diarioui_teste_sync_sim_ex(1, 1, 1, "Connected", 1, 0, 0, "Offline", 0, 0, 0, 0, 0, 0);
  diarioui_teste_abrir_sync();
  assert(!strcmp(diarioui_foco_chave(), "sync:agora"));
  salvarDiarioShot(s, saida, sub, "D-10", 10, 0);

  // D-13 (tcEm1): Cofre sincronizando + 3 pendentes . Trakt com erro . Simkl sincronizando
  diarioui_teste_sync_sim_ex(1, 1, 1, "Error · your Trakt session expired", 1, 1, 0,
                             "Syncing…", 1, 0, 1, 0, 1, 3);
  assert(!strcmp(diarioui_foco_chave(), "sync:agora"));
  salvarDiarioShot(s, saida, sub, "D-13", 6, 0);

  // D-14 (QcLgf): Cofre com erro . Trakt sincronizando . Simkl com erro
  diarioui_teste_sync_sim_ex(1, 1, 1, "Syncing…", 1, 0, 1,
                             "Error", 1, 1, 0, 1, 0, 3);
  assert(!strcmp(diarioui_foco_chave(), "sync:agora"));
  salvarDiarioShot(s, saida, sub, "D-14", 6, 0);

  // D-15 (P484oT): Cofre disponivel desligado + Trakt conectado + Sync now habilitado/focado
  diarioui_teste_sync_sim_ex(1, 1, 0, "Connected", 1, 0, 0,
                             "Offline", 0, 0, 0, 0, 0, 0);
  assert(!strcmp(diarioui_foco_chave(), "sync:agora"));
  salvarDiarioShot(s, saida, sub, "D-15", 6, 0);

  // D-11 (qkyYR): Sincronizacao sem conta Nuvio (Sign in focado, Sync now desabilitado)
  diarioui_teste_sync_sim_ex(1, 0, 0, "Offline", 0, 0, 0,
                             "Offline", 0, 0, 0, 0, 0, 0);
  diarioui_teste_abrir_sync();
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  salvarDiarioShot(s, saida, sub, "D-11", 10, 0);
  teclaDiario(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) diarioui_atualizar(0.05f, (Uint32)(9400 + i * 50));

  // G08: a TV sem rede troca os serviços pela explicação, com e sem data.
  diarioui_teste_sync_sim_ex(1, 1, 1, "Offline", 1, 0, 0,
                             "Offline", 0, 0, 0, 0, 0, 0);
  diarioui_teste_sync_offline(1, (long long)RELOGIO_FIXO - 3 * 3600);
  diarioui_teste_abrir_sync();
  salvarDiarioShot(s, saida, sub, "G08", 10, 0);
  diarioui_teste_sync_offline(1, 0);
  salvarDiarioShot(s, saida, sub, "G08-nunca", 4, 0);
  diarioui_teste_sync_offline(0, 0);
  diarioui_teste_sync_sim_ex(0, 0, 0, NULL, 0, 0, 0, NULL, 0, 0, 0, 0, 0, 0);
  teclaDiario(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) diarioui_atualizar(0.05f, (Uint32)(9500 + i * 50));

  // D-12 (E2GrNp): Modal Ilha "Save your diary to your account?" sobre o mural Nov 2026
  teclaDiario(SDLK_DOWN); // Z_FILTROS
  teclaDiario(SDLK_DOWN); // Z_MURAL
  diarionuvem_mostrar_pergunta();
  salvarDiarioShot(s, saida, sub, "D-12", 16, 1);
  ilha_modal_fechar(1);
  ilha_abrir_sessao();

  // D-06 (lYfYe): Filtro sem resultados (Outubro 2026 tem 4 itens, 0 com Sleep -> CTA "See all")
  diarioui_abrir_mes(2026, 10);
  teclaDiario(SDLK_UP); // Z_FILTROS
  teclaDiario(SDLK_RIGHT); // Filmes
  teclaDiario(SDLK_RIGHT); // Series
  teclaDiario(SDLK_RIGHT); // Avaliados
  teclaDiario(SDLK_RIGHT); // Sono (0 em Outubro)
  teclaDiario(SDLK_RETURN);
  teclaDiario(SDLK_DOWN); // CTA "See all"
  assert(!strcmp(diarioui_foco_chave(), "diario:vazio:tudo"));
  salvarDiarioShot(s, saida, sub, "D-06", 8, 0);

  // D-07 (tbAes): Mes sem atividade com historico em Agosto (Setembro 2026 -> CTA "Previous month")
  diarioui_abrir_mes(2026, 9);
  assert(!strcmp(diarioui_foco_chave(), "diario:vazio:mes-anterior"));
  salvarDiarioShot(s, saida, sub, "D-07", 8, 0);

  // D-16 (Ws9ma): Folha de Dias ativos vazia em Setembro 2026 (sem alvo; Back fecha)
  diarioui_teste_abrir_dias();
  assert(diarioui_foco_chave()[0] == '\0');
  salvarDiarioShot(s, saida, sub, "D-16", 10, 0);
  teclaDiario(SDLK_ESCAPE);
  diarioui_fechar();

  // D-05 (z8pkIt): Diario completamente vazio (foco diario:mes)
  diario_esquecer();
  diario_dono("f07-vazio");
  diario_iniciar();
  diarioui_abrir();
  assert(!strcmp(diarioui_foco_chave(), "diario:mes"));
  salvarDiarioShot(s, saida, sub, "D-05", 16, 0);

  diarioui_fechar();
  diario_esquecer();
  sessao_sair();
  trakt_esquecer();
  socialvis_demo(0);
}

// Os dados das pranchas H-02 e H-13 (Ana, sem foto, mes vazio) e o caso F07-04:
// obra sem nome conhecido aparece pelo tipo, nunca pelo codigo tt.
static void capturarExtras(Fluxo00Shot s, const char *saida, const char *sub, int vidro) {
  PerfilDados d;
  gravarSessaoTeste();
  dados_gravar("perfis.txt", "1\t0\t1\t0\t#6B4EE6\tAna\t\t\t0\n");
  perfis_carregar_ativo();
  setSocialAtivo(0, vidro);
  sessao_sair();
  trakt_esquecer();
  socialvis_demo(0);
  diario_esquecer();
  diario_dono(vidro ? "f07-extra-vazio-v" : "f07-extra-vazio-s");
  diario_iniciar();
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(1000u, (long long)RELOGIO_FIXO);
  perfil_abrir();
  perfil_teste_estado_t9(PERFIL_ESTADO_PRONTO, NULL, 0, 0u);
  perfil_focar_chave("porta:diario");
  if (vidro) salvarPerfilShot(s, saida, sub, "H-02-ana", 1500u, 8);   // so o primeiro material parte sem emblemas
  perfil_fechar();
  perfil_encerrar();

  gravarSessaoTeste();
  dados_gravar("perfis.txt", "1\t0\t1\t0\t#6B4EE6\tAna\t\t\t0\n");
  perfis_carregar_ativo();
  trakt_definir("nvteste-token", "nvteste-cliente");
  semearCatalogo(vidro);
  semearDiario(sub);   // a jornada em andamento nasce do Diario cheio
  semearJornadasTravasECelulares();
  diario_esquecer();
  diario_dono(vidro ? "f07-extra-nome-v" : "f07-extra-nome-s");
  diario_iniciar();
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(1000u, (long long)RELOGIO_FIXO);
  perfil_abrir();
  perfil_definir_dados(NULL);
  perfil_teste_estado_t9(PERFIL_ESTADO_SEM_ATIVIDADE, NULL, 0, 0u);
  perfil_focar_chave("porta:diario");
  salvarPerfilShot(s, saida, sub, "H-13-ana", 3000u, 6);

  addDiario("tt0412142", DIARIO_SERIE, 1, 3, dataUtc(2026, 11, 28, 20, 0), 8, 0, 0, 0, 0, 2600,
            DIARIO_ORIG_PLAYER, 0, "", 0, "");
  addDiario("tt9990001", DIARIO_FILME, 0, 0, dataUtc(2026, 11, 27, 20, 0), 0, DIARIO_F_DORMIU | DIARIO_F_PARCIAL,
            0, 0, 2040, 6000, DIARIO_ORIG_PLAYER, 0, "", 0, "");
  diario_perfil_dados_mes(0, 2026, 11, &d, (long long)RELOGIO_FIXO);
  for (int i = 0; i < d.nDestaques; i++) assert(strncmp(d.destaques[i].titulo, "tt", 2) != 0);
  perfil_teste_estado_t9(PERFIL_ESTADO_PRONTO, NULL, 0, 0u);
  perfil_definir_dados(&d);
  perfil_focar_chave("porta:diario");
  salvarPerfilShot(s, saida, sub, "F07-04", 4500u, 8);
  perfil_teste_definir_aba(1);
  salvarPerfilShot(s, saida, sub, "F07-04-sobre", 6000u, 8);
  perfil_fechar();
  perfil_encerrar();
  diarioui_relogio_teste = RELOGIO_FIXO;
  diarioui_abrir();
  salvarDiarioShot(s, saida, sub, "F07-04-diario", 12, 0);
  limparEstadoPerfilUI();
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  const char *saida = argc > 1 ? argv[1] : ".";
  Fluxo00Shot s;
  if (!dir || !dir[0]) {
    fprintf(stderr, "fluxo07_lote1_shot: NUVIO_DADOS ausente\n");
    return 2;
  }
  setenv("TZ", "UTC", 1);
  tzset();
  dados_iniciar(dir);
  setSocialAtivo(0, 1);

  s = fluxo00_shot_iniciar("fluxo07-lote1-shot");
  assert(gfx_borrao_iniciar(480, 270));
  {
    char cache[768];
    snprintf(cache, sizeof cache, "%s/cache", dir);
    tex_cache_dir(cache);
  }
  {
    char ic[4096];
    const char *arte = realpath("deploy/app/art", ic) ? ic : "deploy/app/art";
    gfx_icones_dir(arte);
    logoapp_iniciar(arte);
  }
  caca_iniciar();
  companion_iniciar();
  salvos_iniciar();
  ponteiro_teste_janela(1920, 1080);

  if (getenv("NUVIO_F07_EXTRAS")) {
    capturarExtras(s, saida, "glass", 1);
    capturarExtras(s, saida, "solid", 0);
  } else {
    capturarLote(s, saida, "glass", 1);
    capturarLote(s, saida, "solid", 0);
  }

  fluxo00_shot_fechar(s);
  printf("fluxo07_lote1_shot: ok\n");
  return 0;
}
