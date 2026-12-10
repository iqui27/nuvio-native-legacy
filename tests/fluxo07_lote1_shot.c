#include "perfil.h"
#include "diarioui.h"
#include "perfildados.h"
#include "diarioperfil.h"
#include "diario.h"
#include "diarionuvem.h"
#include "catalogo.h"
#include "conquistasdados.h"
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

// Relogio deterministico: 2026-10-26 21:33:00 UTC
#define RELOGIO_FIXO ((time_t)1793049180)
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

static void gravarSessaoTeste(void) {
  dados_gravar("sessao.txt",
    "eyJhbGciOiJub25lIn0.eyJzdWIiOiJudXZpby1jb250YS0xIiwiZXhwIjoyNTAwMDAwMDAwfQ.sig\n"
    "ref-token-1\n0\n");
  sessao_iniciar();
  assert(sessao_logada() == 1);
  dados_gravar("perfis.txt",
    "1\t0\t1\t0\t#3A88F0\tHenrique\tdeploy/app/art/elenco/00_0.jpg\t\t0\n");
  dados_gravar("perfil.txt", "1\n");
  perfis_carregar_ativo();
}

static void semearRecomendacoes(const char *dir) {
  char path[768];
  FILE *f;
  long long ag = (long long)RELOGIO_FIXO;
  snprintf(path, sizeof path, "%s/recomendacoes.txt", dir);
  f = fopen(path, "wb");
  assert(f);
  fprintf(f, "# nuvio recomendacoes v2\n");
  fprintf(f, "7\t%lld\t0\t2\tmovie\t1994\ttrakt:gustavo\tGustavo\ttt0111161\t"
             "deploy/app/art/00.jpg\t\t93\tdeploy/app/art/elenco/00_0.jpg\t"
             "The Shawshank Redemption\n", ag - 900);
  fprintf(f, "6\t%lld\t0\t-1\tseries\t2008\tnuvio:9a1c\tMarina\ttt0903747\t"
             "deploy/app/art/01.jpg\tMust watch finale\t95\t\t"
             "Breaking Bad\n", ag - 9000);
  fprintf(f, "5\t%lld\t1\t4\tmovie\t2014\ttrakt:gustavo\tGustavo\ttt2582802\t"
             "deploy/app/art/02.jpg\t\t85\tdeploy/app/art/elenco/00_0.jpg\t"
             "Whiplash\n", ag - 200000);
  fprintf(f, "4\t%lld\t1\t0\tseries\t2016\tnuvio:3b2d\tCarolina\ttt4574334\t"
             "deploy/app/art/03.jpg\t\tStranger Things\n", ag - 400000);
  fclose(f);
  recomenda_iniciar();
}

static void addDiario(const char *id, char tipo, int t, int e, long long q,
                      unsigned char nota, unsigned short flags, unsigned short tags,
                      int dormiuSeg, int durSeg, char orig, unsigned cor,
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
  d.dormiuSeg = dormiuSeg;
  d.durSeg = durSeg;
  d.origem = orig;
  d.cor = cor;
  assert(diario_adicionar(0, &d) >= 0);
  diario_nome_definir(id, titulo, ano, poster);
}

static void semearCatalogoEDiario(void) {
  diario_esquecer();
  diario_dono("f07-l1-shot");
  diario_iniciar();

  // Catalogo sintetico por decadas para H-07/H-08 Mapa de Descobertas
  static const struct {
    const char *id, *tit, *meta, *poster, *pais, *lang;
  } CAT[8] = {
    { "tt0068646", "The Godfather", "1972", "deploy/app/art/poster/04.jpg", "US", "en" },
    { "tt0083658", "Blade Runner", "1982", "deploy/app/art/poster/05.jpg", "US", "en" },
    { "tt0110912", "Pulp Fiction", "1994", "deploy/app/art/poster/06.jpg", "US", "en" },
    { "tt0209144", "Memento", "2000", "deploy/app/art/poster/07.jpg", "US", "en" },
    { "tt0468569", "The Dark Knight", "2008", "deploy/app/art/poster/08.jpg", "GB", "en" },
    { "tt0816692", "Interstellar", "2014", "deploy/app/art/poster/09.jpg", "US", "en" },
    { "tt15239678", "Dune: Part Two", "2024", "deploy/app/art/poster/10.jpg", "CA", "fr" },
    { "tt6751668", "Parasite", "2019", "deploy/app/art/poster/11.jpg", "KR", "ko" }
  };
  CatItem itens[8];
  memset(itens, 0, sizeof itens);
  for (int i = 0; i < 8; i++) {
    snprintf(itens[i].imdb, sizeof itens[i].imdb, "%s", CAT[i].id);
    snprintf(itens[i].tipo, sizeof itens[i].tipo, "movie");
    snprintf(itens[i].titulo, sizeof itens[i].titulo, "%s", CAT[i].tit);
    snprintf(itens[i].meta, sizeof itens[i].meta, "%s", CAT[i].meta);
    snprintf(itens[i].poster, sizeof itens[i].poster, "%s", CAT[i].poster);
    snprintf(itens[i].pais, sizeof itens[i].pais, "%s", CAT[i].pais);
  }
  cat_definir_tudo(itens, 8, NULL, 0);

  // Outubro 2026: 11 registros -> D-01 (pagina 1), D-04 (pagina 2), D-03 (dias ativos), D-14 (sono)
  addDiario("tt15239678", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 25, 20, 30),
            9, DIARIO_F_CORACAO, (1u << 0) | (1u << 3), 0, 9960,
            DIARIO_ORIG_PLAYER, 0xD28A42u, "Dune: Part Two", 2024, "deploy/app/art/poster/10.jpg");
  addDiario("tt11280740", DIARIO_SERIE, 2, 4, dataUtc(2026, 10, 24, 22, 10),
            8, DIARIO_F_DORMIU | DIARIO_F_PARCIAL, (1u << 1), 2460, 3120,
            DIARIO_ORIG_PLAYER, 0x3A88F0u, "Severance", 2025, "deploy/app/art/poster/12.jpg");
  addDiario("tt6751668", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 22, 21, 0),
            10, DIARIO_F_CORACAO, (1u << 2), 0, 7920,
            DIARIO_ORIG_TRAKT, 0xE05533u, "Parasite", 2019, "deploy/app/art/poster/11.jpg");
  addDiario("tt0816692", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 20, 19, 45),
            9, 0, (1u << 0), 0, 10140,
            DIARIO_ORIG_PLAYER, 0x4A90E2u, "Interstellar", 2014, "deploy/app/art/poster/09.jpg");
  addDiario("tt0209144", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 18, 21, 15),
            8, DIARIO_F_DATA_APROX | DIARIO_F_DORMIU, 0, 1800, 6780,
            DIARIO_ORIG_PLAYER, 0x8E44ADu, "Memento", 2000, "deploy/app/art/poster/07.jpg");
  addDiario("tt0468569", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 15, 20, 0),
            9, 0, 0, 0, 9120,
            DIARIO_ORIG_TRAKT, 0x2980B9u, "The Dark Knight", 2008, "deploy/app/art/poster/08.jpg");
  addDiario("tt0110912", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 12, 22, 0),
            9, DIARIO_F_CORACAO, 0, 0, 9240,
            DIARIO_ORIG_PLAYER, 0xC0392Bu, "Pulp Fiction", 1994, "deploy/app/art/poster/06.jpg");
  addDiario("tt0083658", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 10, 21, 30),
            8, 0, 0, 0, 7020,
            DIARIO_ORIG_PLAYER, 0x16A085u, "Blade Runner", 1982, "deploy/app/art/poster/05.jpg");
  addDiario("tt0068646", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 6, 20, 0),
            10, DIARIO_F_CORACAO, 0, 0, 10500,
            DIARIO_ORIG_PLAYER, 0xD35400u, "The Godfather", 1972, "deploy/app/art/poster/04.jpg");
  addDiario("tt0903747", DIARIO_SERIE, 5, 14, dataUtc(2026, 10, 4, 23, 0),
            10, DIARIO_F_JUNTOS, 0, 0, 2880,
            DIARIO_ORIG_PLAYER, 0x27AE60u, "Breaking Bad", 2013, "deploy/app/art/poster/01.jpg");
  addDiario("tt2582802", DIARIO_FILME, 0, 0, dataUtc(2026, 10, 2, 19, 30),
            9, 0, 0, 0, 6420,
            DIARIO_ORIG_SIMKL, 0xF39C12u, "Whiplash", 2014, "deploy/app/art/poster/02.jpg");

  // Setembro 2026: 3 registros para H-12
  addDiario("tt0111161", DIARIO_FILME, 0, 0, dataUtc(2026, 9, 18, 21, 0),
            10, DIARIO_F_CORACAO, 0, 0, 8520,
            DIARIO_ORIG_PLAYER, 0x2C3E50u, "The Shawshank Redemption", 1994, "deploy/app/art/poster/00.jpg");
  addDiario("tt4574334", DIARIO_SERIE, 4, 9, dataUtc(2026, 9, 12, 22, 0),
            8, 0, 0, 0, 5100,
            DIARIO_ORIG_PLAYER, 0xE74C3Cu, "Stranger Things", 2022, "deploy/app/art/poster/03.jpg");
  addDiario("tt0209144", DIARIO_FILME, 0, 0, dataUtc(2026, 9, 5, 20, 0),
            8, 0, 0, 0, 6780,
            DIARIO_ORIG_PLAYER, 0x8E44ADu, "Memento", 2000, "deploy/app/art/poster/07.jpg");
}

static void preencherPerfilDados(PerfilDados *d, int ano, int mes) {
  diario_perfil_dados_mes(0, ano, mes, d, (long long)RELOGIO_FIXO);
  snprintf(d->nome, sizeof d->nome, "Henrique");
  snprintf(d->usuario, sizeof d->usuario, "@henrique");
  snprintf(d->avatar, sizeof d->avatar, "deploy/app/art/elenco/00_0.jpg");
  d->nGeneros = 4;
  snprintf(d->generos[0].nome, sizeof d->generos[0].nome, "Sci-Fi"); d->generos[0].quantidade = 12;
  snprintf(d->generos[1].nome, sizeof d->generos[1].nome, "Drama");  d->generos[1].quantidade = 9;
  snprintf(d->generos[2].nome, sizeof d->generos[2].nome, "Thriller"); d->generos[2].quantidade = 7;
  snprintf(d->generos[3].nome, sizeof d->generos[3].nome, "Mystery"); d->generos[3].quantidade = 4;
  d->nDestaques = 4;
  snprintf(d->destaques[0].id, 64, "tt15239678");
  snprintf(d->destaques[0].titulo, 128, "Dune: Part Two");
  snprintf(d->destaques[0].detalhe, 96, "Film · 2h 46m");
  snprintf(d->destaques[0].poster, NV_ARTE_URL_MAX, "deploy/app/art/10.jpg");
  snprintf(d->destaques[0].backdrop, 768, "deploy/app/art/10.jpg");
  d->destaques[0].plays = 2; d->destaques[0].minutos = 166;
  snprintf(d->destaques[1].id, 64, "tt11280740");
  snprintf(d->destaques[1].titulo, 128, "Severance");
  snprintf(d->destaques[1].detalhe, 96, "S2E4 · 52 min");
  snprintf(d->destaques[1].poster, NV_ARTE_URL_MAX, "deploy/app/art/12.jpg");
  snprintf(d->destaques[1].backdrop, 768, "deploy/app/art/12.jpg");
  d->destaques[1].plays = 3; d->destaques[1].minutos = 156;
  snprintf(d->destaques[2].id, 64, "tt6751668");
  snprintf(d->destaques[2].titulo, 128, "Parasite");
  snprintf(d->destaques[2].detalhe, 96, "Film · 2h 12m");
  snprintf(d->destaques[2].poster, NV_ARTE_URL_MAX, "deploy/app/art/11.jpg");
  snprintf(d->destaques[2].backdrop, 768, "deploy/app/art/11.jpg");
  d->destaques[2].plays = 1; d->destaques[2].minutos = 132;
  snprintf(d->destaques[3].id, 64, "tt0816692");
  snprintf(d->destaques[3].titulo, 128, "Interstellar");
  snprintf(d->destaques[3].detalhe, 96, "Film · 2h 49m");
  snprintf(d->destaques[3].poster, NV_ARTE_URL_MAX, "deploy/app/art/09.jpg");
  snprintf(d->destaques[3].backdrop, 768, "deploy/app/art/09.jpg");
  d->destaques[3].plays = 1; d->destaques[3].minutos = 169;
  d->ultimaSync = (long long)RELOGIO_FIXO;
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

static void salvarPerfilShot(Fluxo00Shot s, const char *dir, const char *sub,
                             const char *spec, Uint32 agoraMs, int quadros) {
  char out[768];
  Uint32 t = agoraMs;
  for (int i = 0; i < quadros; i++) {
    t += 50u;
    perfil_teste_definir_agora_ms(t, (long long)RELOGIO_FIXO);
    fluxo00_shot_quadro(s, t);
    glClearColor(0.05f, 0.05f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    perfil_atualizar(0.05f, t);
    perfil_desenhar(t);
    ilha_relogio_visivel(1);
    ilha_posicionar(1);
    ilha_coberta(0);
    ilha_desenhar(t);
    glFlush();
  }
  snprintf(out, sizeof out, "%s/%s/%s.png", dir, sub, spec);
  fluxo00_shot_png(s, out);
}

static void salvarDiarioShot(Fluxo00Shot s, const char *dir, const char *sub,
                             const char *spec, int quadros, int comIlha) {
  char out[768];
  Uint32 t = 5000u;
  for (int i = 0; i < quadros; i++) {
    t += 50u;
    fluxo00_shot_quadro(s, t);
    glClearColor(0.05f, 0.05f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    diarioui_atualizar(0.05f, t);
    diarioui_desenhar(t);
    ilha_relogio_visivel(1);
    ilha_posicionar(1);
    ilha_coberta(comIlha ? 0 : 0);
    ilha_desenhar(t);
    glFlush();
  }
  snprintf(out, sizeof out, "%s/%s/%s.png", dir, sub, spec);
  fluxo00_shot_png(s, out);
}

static void capturarLote(Fluxo00Shot s, const char *dir, const char *sub, int vidro) {
  PerfilDados d10, d9;
  ajustes_definir_vidro(vidro);
  gravarSessaoTeste();
  trakt_definir("nvteste-token", "nvteste-cliente");
  socialvis_demo(3);
  semearCatalogoEDiario();
  preencherPerfilDados(&d10, 2026, 10);
  preencherPerfilDados(&d9, 2026, 9);

  // Warm up decode queue with local posters before first capture
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(1000u, (long long)RELOGIO_FIXO);
  perfil_abrir();
  perfil_definir_dados(&d10);
  for (int pi = 0; pi <= 12; pi++) {
    char pbuf[64];
    snprintf(pbuf, sizeof pbuf, "deploy/app/art/poster/%02d.jpg", pi);
    tex_obter_larg(pbuf, 300.0f);
  }
  for (int w = 0; w < 24; w++) {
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

  // H-04: focus on Diary door (default on open, Item 65 live previews visible)
  perfil_focar_chave("porta:diario");
  salvarPerfilShot(s, dir, sub, "H-04", 1500u, 10);

  // H-01: Hub overview focus on Journeys & Highlights row or default clean Overview
  perfil_focar_chave("perfil:aba:geral");
  salvarPerfilShot(s, dir, sub, "H-01", 1600u, 4);

  // H-03: Hub focus on 1st Highlight card
  perfil_focar_chave("destaque:tt15239678");
  salvarPerfilShot(s, dir, sub, "H-03", 1700u, 4);

  // H-05: Journeys & Badges door
  perfil_focar_chave("porta:jornadas");
  salvarPerfilShot(s, dir, sub, "H-05", 1800u, 4);

  // H-10: Locks door
  perfil_focar_chave("porta:travas");
  salvarPerfilShot(s, dir, sub, "H-10", 1900u, 4);

  // H-06: Phones door
  perfil_focar_chave("porta:celulares");
  salvarPerfilShot(s, dir, sub, "H-06", 2000u, 4);

  // H-11: Compare button focused
  perfil_focar_chave("perfil:aba:geral");
  teclaPerfil(SDLK_DOWN); // Z1_COMP
  salvarPerfilShot(s, dir, sub, "H-11", 2100u, 4);

  // H-07: About you tab
  perfil_teste_definir_aba(1);
  perfil_teste_sobre_focar(4, 0, 8); // sobre:mapa
  salvarPerfilShot(s, dir, sub, "H-07", 2200u, 8);

  // H-08: Discovery Map fullscreen
  perfil_teste_abrir_mapa(1);
  salvarPerfilShot(s, dir, sub, "H-08", 2400u, 8);
  perfil_teste_abrir_mapa(0);

  // H-09: Stale offline with cached Oct data
  perfil_teste_definir_aba(0);
  perfil_definir_sync_epoch((long long)RELOGIO_FIXO - 300);
  perfil_teste_estado_t9(PERFIL_ESTADO_STALE, "Offline", 0, 0u);
  salvarPerfilShot(s, dir, sub, "H-09", 2600u, 4);

  // H-15: Updating with cached data
  perfil_teste_estado_t9(PERFIL_ESTADO_ATUALIZANDO, NULL, 1, 2650u);
  salvarPerfilShot(s, dir, sub, "H-15", 2700u, 4);

  // H-12: Previous month (September 2026)
  perfil_teste_estado_t9(PERFIL_ESTADO_PRONTO, NULL, 0, 0u);
  perfil_focar_chave("perfil:mes");
  teclaPerfil(SDLK_LEFT); // September 2026
  perfil_definir_dados(&d9);
  salvarPerfilShot(s, dir, sub, "H-12", 2800u, 10);

  // H-19: Skeleton loading (>= 200ms) on uncached month (July 2026)
  teclaPerfil(SDLK_LEFT); // Aug
  teclaPerfil(SDLK_LEFT); // Jul
  perfil_teste_estado_t9(PERFIL_ESTADO_CARREGANDO, NULL, 1, 2900u);
  salvarPerfilShot(s, dir, sub, "H-19", 3150u, 4); // >= 250ms past 2900u

  // H-02: No activity in month (June 2026)
  teclaPerfil(SDLK_LEFT); // Jun
  perfil_teste_estado_t9(PERFIL_ESTADO_SEM_ATIVIDADE, NULL, 0, 0u);
  salvarPerfilShot(s, dir, sub, "H-02", 3400u, 4);

  // H-16: Error state uncached (May 2026)
  teclaPerfil(SDLK_LEFT); // May
  perfil_teste_estado_t9(PERFIL_ESTADO_ERRO, NULL, 0, 0u);
  salvarPerfilShot(s, dir, sub, "H-16", 3600u, 4);

  // H-17: Private profile / unshared history
  perfil_teste_estado_t9(PERFIL_ESTADO_PRIVADO, NULL, 0, 0u);
  salvarPerfilShot(s, dir, sub, "H-17", 3800u, 4);

  // H-18: Phones locked without Nuvio session (with Oct data / Trakt active)
  perfil_fechar();
  sessao_sair();
  trakt_definir("nvteste-token", "nvteste-cliente");
  perfil_abrir();
  perfil_definir_dados(&d10);
  perfil_focar_chave("porta:celulares");
  salvarPerfilShot(s, dir, sub, "H-18", 4000u, 14);

  // H-13: Local Diary mode (!sessao_logada && !trakt_ativo with local Diary items)
  trakt_esquecer();
  perfil_fechar();
  perfil_abrir();
  perfil_focar_chave("porta:diario");
  salvarPerfilShot(s, dir, sub, "H-13", 4800u, 14);

  // H-14: Disconnected & completely empty Diary
  perfil_fechar();
  diario_esquecer();
  diario_dono("f07-vazio");
  diario_iniciar();
  perfil_abrir();
  salvarPerfilShot(s, dir, sub, "H-14", 5600u, 14);
  perfil_fechar();
  perfil_encerrar();

  // ---------------- SECAO D: DIARIO (D-01..D-16) ----------------
  gravarSessaoTeste();
  trakt_definir("nvteste-token", "nvteste-cliente");
  semearCatalogoEDiario();
  diarioui_relogio_teste = RELOGIO_FIXO;

  diarioui_abrir();
  // D-01: Overview (Oct 2026)
  salvarDiarioShot(s, dir, sub, "D-01", 16, 0);

  // D-02: Filtered by Movies (DF_FILMES)
  teclaDiario(SDLK_UP); // Z_FILTROS
  teclaDiario(SDLK_RIGHT);
  teclaDiario(SDLK_RETURN);
  salvarDiarioShot(s, dir, sub, "D-02", 10, 0);

  // D-14: Filtered by Sleep (DF_SONO)
  teclaDiario(SDLK_RIGHT); // Series
  teclaDiario(SDLK_RIGHT); // Rated
  teclaDiario(SDLK_RIGHT); // Sleep
  teclaDiario(SDLK_RETURN);
  salvarDiarioShot(s, dir, sub, "D-14", 4, 0);

  // D-04: All -> Page 2
  teclaDiario(SDLK_LEFT); teclaDiario(SDLK_LEFT); teclaDiario(SDLK_LEFT); teclaDiario(SDLK_LEFT);
  teclaDiario(SDLK_RETURN); // All (11 entries)
  teclaDiario(SDLK_PAGEDOWN);
  salvarDiarioShot(s, dir, sub, "D-04", 10, 0);
  teclaDiario(SDLK_PAGEUP);

  // D-15: Header focus on Vault pill (diario:cofre)
  teclaDiario(SDLK_UP); // Z_RITMO
  teclaDiario(SDLK_UP); // Z_CAB diario:mes
  teclaDiario(SDLK_RIGHT); // diario:cofre
  salvarDiarioShot(s, dir, sub, "D-15", 4, 0);

  // D-03: Active days sheet populated (T1 settled 400ms)
  diarioui_teste_abrir_dias();
  salvarDiarioShot(s, dir, sub, "D-03", 10, 0);
  teclaDiario(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) diarioui_atualizar(0.05f, (Uint32)(5600 + i * 50));

  // Return focus cleanly from Z_CAB -> Z_RITMO -> Z_FILTROS -> Z_MURAL slot 0 (Dune: Part Two)
  teclaDiario(SDLK_DOWN);
  teclaDiario(SDLK_DOWN);
  teclaDiario(SDLK_DOWN);

  // D-08: Rating & tags sheet on Dune: Part Two
  diarioui_teste_abrir_nota();
  salvarDiarioShot(s, dir, sub, "D-08", 10, 0);
  teclaDiario(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) diarioui_atualizar(0.05f, (Uint32)(6000 + i * 50));

  // D-09: Actions sheet on Severance (has dormiuSeg -> 4 rows)
  teclaDiario(SDLK_RIGHT); // Severance slot 1
  diarioui_teste_abrir_acoes();
  salvarDiarioShot(s, dir, sub, "D-09", 10, 0);
  teclaDiario(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) diarioui_atualizar(0.05f, (Uint32)(6500 + i * 50));

  // D-10: Diary sync connected
  diarioui_teste_sync_sim(1, 1, "Up to date", 0, 1, "Connected", 0, 1, 0, 1, 0);
  diarioui_teste_abrir_sync();
  salvarDiarioShot(s, dir, sub, "D-10", 10, 0);

  // D-13: Diary sync error (Trakt expired)
  diarioui_teste_sync_sim(1, 1, "Session expired", 1, 0, "Up to date", 0, 1, 1, 0, 2);
  salvarDiarioShot(s, dir, sub, "D-13", 6, 0);

  // D-11: Diary sync disconnected (Sync now non-focusable, Sign in focused)
  diarioui_teste_sync_sim(1, 0, "Offline", 0, 0, "Offline", 0, 0, 0, 0, 0);
  diarioui_teste_abrir_sync();
  salvarDiarioShot(s, dir, sub, "D-11", 10, 0);
  diarioui_teste_sync_sim(0, 0, NULL, 0, 0, NULL, 0, 0, 0, 0, 0);
  teclaDiario(SDLK_ESCAPE);
  for (int i = 0; i < 6; i++) diarioui_atualizar(0.05f, (Uint32)(7000 + i * 50));

  // D-12: Island Vault opt-in modal (m.kicker == "")
  diarionuvem_mostrar_pergunta();
  salvarDiarioShot(s, dir, sub, "D-12", 14, 1);
  ilha_abrir_sessao();

  // D-07: Empty month (August 2026 while history exists in Oct/Sep -> Previous month CTA)
  diarioui_abrir_mes(2026, 8);
  salvarDiarioShot(s, dir, sub, "D-07", 6, 0);

  // D-06: Empty filter inside non-empty month (September 2026 filtered by Sleep -> See all CTA)
  diarioui_abrir_mes(2026, 9);
  teclaDiario(SDLK_UP); // Z_FILTROS
  teclaDiario(SDLK_RIGHT); // Movies
  teclaDiario(SDLK_RIGHT); // TV Shows
  teclaDiario(SDLK_RIGHT); // Rated
  teclaDiario(SDLK_RIGHT); // Sleep (0 in Sept)
  teclaDiario(SDLK_RETURN);
  teclaDiario(SDLK_DOWN); // CTA "See all" (D-06)
  salvarDiarioShot(s, dir, sub, "D-06", 6, 0);

  // D-16: Empty Active days sheet (August 2026)
  diarioui_abrir_mes(2026, 8);
  diarioui_teste_abrir_dias();
  salvarDiarioShot(s, dir, sub, "D-16", 10, 0);
  teclaDiario(SDLK_ESCAPE);
  diarioui_fechar();

  // D-05: Completely empty Diary (0 items everywhere)
  diario_esquecer();
  diario_dono("f07-vazio");
  diario_iniciar();
  diarioui_abrir();
  salvarDiarioShot(s, dir, sub, "D-05", 16, 0);
  diarioui_fechar();
  diario_esquecer();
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
  {
    char path[768];
    FILE *f;
    snprintf(path, sizeof path, "%s/ajustes.txt", dir);
    f = fopen(path, "w");
    assert(f);
    fprintf(f, "idioma 1\ntrailerHero 1\ntrailerAuto 1\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n");
    fclose(f);
  }
  ajustes_dir(dir);
  assert(ajustes_idioma_ingles());
  ajustes_acento_entrada(1);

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
  semearRecomendacoes(dir);
  caca_iniciar();
  companion_iniciar();
  salvos_iniciar();
  ponteiro_teste_janela(1920, 1080);

  capturarLote(s, saida, "glass", 1);
  capturarLote(s, saida, "solid", 0);

  fluxo00_shot_fechar(s);
  printf("fluxo07_lote1_shot: ok\n");
  return 0;
}
