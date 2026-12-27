// LABORATORIO INTERATIVO DO ESTUDO "HOME CRISTAL": a Home de verdade (home.c),
// sem conta e sem rede, com uma fileira de cada estilo. Setas navegam, 1..3
// trocam o ajuste "Acabamento dos cartoes", Tab alterna Padrao x Cristal, Esc fecha.
// LAB_ROTEIRO="down,s90,shot:nome": teclas, quadros e capturas, e sai.
#include "ajustes.h"
#include "artehero.h"
#include "addons.h"
#include "catalogo.h"
#include "colecoes.h"
#include "corviva.h"
#include "ctxmenu.h"
#include "dados.h"
#include "fileiras.h"
#include "gfx.h"
#include "home.h"
#include "layout.h"
#include "menu.h"
#include "tex_cache.h"
#include "calibra.h"
#include "diario.h"
#include "anim.h"
#include <time.h>
#include "faroldica.h"
#include "sensefatos.h"
#include "sensecard.h"
#include "sensepag.h"
#include "sensedesc.h"
#include "usofil.h"
#include "progresso.h"
#include "text.h"
#include "posterprov.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "gl_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const struct { const char *s, *t, *g, *m, *x; int serie; } T[] = {
 {"severance","Severance","Series · Thriller","2022 · 2 seasons","Office workers have their memories split between work and home.",1},
 {"blade-runner-2049","Blade Runner 2049","Movie · Science Fiction","2017 · 2h44","A young blade runner uncovers a long-buried secret.",0},
 {"dune-part-two","Dune: Part Two","Movie · Science Fiction","2024 · 2h46","Paul Atreides unites with the Fremen to seek revenge.",0},
 {"nope","Nope","Movie · Horror","2022 · 2h10","Ranch owners discover something hiding in the clouds.",0},
 {"oppenheimer","Oppenheimer","Movie · Drama","2023 · 3h","The story of the physicist behind the atomic bomb.",0},
 {"the-bear","The Bear","Series · Comedy","2022 · 4 seasons","A chef comes home to run the family sandwich shop.",1},
 {"past-lives","Past Lives","Movie · Romance","2023 · 1h46","Two childhood friends reunite after twenty years.",0},
 {"andor","Andor","Series · Science Fiction","2022 · 2 seasons","A thief becomes a rebel hero.",1},
 {"the-batman","The Batman","Movie · Crime","2022 · 2h56","Batman follows a killer's trail of riddles.",0},
 {"arrival","Arrival","Movie · Science Fiction","2016 · 1h56","A linguist learns to speak with alien visitors.",0},
 {"interstellar","Interstellar","Movie · Science Fiction","2014 · 2h49","Explorers travel through a wormhole to save humanity.",0},
 {"pulp-fiction","Pulp Fiction","Movie · Crime","1994 · 2h34","Four tales of crime in Los Angeles.",0},
 {"smile","Smile","Movie · Horror","2022 · 1h55","A doctor is haunted after a patient's death.",0},
 {"everything-everywhere-all-at-once","Everything Everywhere All at Once","Movie · Adventure","2022 · 2h19","A laundromat owner must connect with her other lives.",0},
};
#define NT (int)(sizeof T / sizeof *T)
static const char *P[][2] = {{"christopher-nolan","Christopher Nolan"},{"denis-villeneuve","Denis Villeneuve"},{"greta-gerwig","Greta Gerwig"},
 {"jordan-peele","Jordan Peele"},{"quentin-tarantino","Quentin Tarantino"},{"celine-song","Celine Song"}};
static const struct { const char *chave, *titulo; int tipo, n; } F[] = {
 {"continue_watching","Continue Watching",0,7},
 {"farol_gosto1","For fans of Drama",FIL_TIPO_CARTAZ,12},
 {"l_grande","Pôster grande",FIL_TIPO_POSTER_GRANDE,10},
 {"l_cartaz","Pôster",FIL_TIPO_CARTAZ,14},
 {"l_larga","Paisagem",FIL_TIPO_LARGA,10},
 {"l_rank","Ranking numerado",FIL_TIPO_RANKING,10},
 {"l_top","Ranking empilhado",FIL_TIPO_TOP10,10},
 {"l_palco","Palco",FIL_TIPO_PALCO,10},
 {"l_div","Herói dividido",FIL_TIPO_HEROI_DIVIDIDO,10},
 {"l_heroi","Herói",FIL_TIPO_HEROI,5},
 {"l_quad","Destaque 4:3",FIL_TIPO_DESTAQUE_QUADRADO,8},
 {"l_dest","Destaque",FIL_TIPO_DESTAQUE,8},
 {"l_tempo","Linha do tempo",FIL_TIPO_LINHA_TEMPO,12},
 {"l_ficha","Cartaz com ficha",FIL_TIPO_FICHA,10},
 {"l_pessoas","Redonda",FIL_TIPO_REDONDA,6},
};
#define NFIL (int)(sizeof F / sizeof *F)
static SDL_Window *jan; static int dw, dh;
static const char *dirLab; static int leiaute = 2, acab = 1, fundo = 2, cor = 12;
// Pelo mesmo arquivo que a TV le: exercita o ajuste de verdade.
static int forma;
static void ajusta(int v) {
  static const char *N[] = { "Padrão", "Cristal", "Projeção" }; char c[800], t[300];
  acab = v; snprintf(c, sizeof c, "%s/ajustes.txt", dirLab);
  FILE *a = fopen(c, "w");
  fprintf(a, "idioma 1\ntrailerHero 0\nhomeLayoutLocal %d\nheroSectionEnabled 0\nfundoDinamicaLocal %d\nfundoDinamicaCorLocal %d\nmodernLandscapePostersEnabled 0\nacabamentoCartaoLocal %d\nformaCartoesLocal %d\n", leiaute, fundo, cor, v, forma);
  fclose(a); ajustes_dir(dirLab);
  if (ajustes_cartao_acab() != v) printf("[lab] AJUSTE NAO PEGOU %d\n", v);
  static const char *FN[] = { "Cinza", "Cor", "Imersivo", "Cinza escuro", "Brilho" };
  extern const char *ajustes_lab_cor_nome(int);
  snprintf(t, sizeof t, "Nuvio Lab · %s · fundo %s%s%s   (1 2 3 cartão · B fundo · N cor · F tela cheia)", N[v], FN[fundo], fundo == 1 ? " " : "", fundo == 1 ? ajustes_lab_cor_nome(cor) : "");
  SDL_SetWindowTitle(jan, t);
}
static void medir(void) { SDL_GL_GetDrawableSize(jan, &dw, &dh); glViewport(0, 0, dw, dh); gfx_tamanho_alvo(dw, dh); }
static void gravar(const char *nome) {
  char cam[900]; unsigned char *px = malloc((size_t)dw * dh * 4);
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, dw, dh, 32, SDL_PIXELFORMAT_RGBA32);
  glReadPixels(0, 0, dw, dh, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int i = 3; i < dw * dh * 4; i += 4) px[i] = 255;
  for (int y = 0; y < dh; y++) memcpy((char *)s->pixels + y * s->pitch, px + (size_t)(dh - 1 - y) * dw * 4, dw * 4);
  snprintf(cam, sizeof cam, "build/cap/%s.bmp", nome); SDL_SaveBMP(s, cam); SDL_FreeSurface(s); free(px);
}
// dica:N = um card do Sense de cada tipo, sobre os titulos da fileira do farol (itens 7..18).
static long long diaLab; static long long relLab(void) { return 1767225600LL + 86400LL * diaLab + 50000; }
static void dica(int n) {
  static const struct { const char *m, *a, *alvo; const char *acao; } D[] = {
    { "FT_DICA_PAROU_L1\",\"a\":[\"tt9000011\",\"2\",\"4\"]},\"l2\":{\"m\":\"FT_DICA_PAROU_L2\",\"a\":[\"3\"]", "", "tt9000011", "abrir" },
    { "FT_DICA_SALVO_L1\",\"a\":[\"2 months\"]},\"l2\":{\"m\":\"FT_DICA_SALVO_L2\",\"a\":[\"1h46\"]", "", "tt9000010", "abrir" },
    { "FT_DICA_CURTO\",\"a\":[\"tt9000013\"]", "", "tt9000013", "tocar" },
    { "FT_DICA_PERGUNTAS\"", "", "", "escolha" },
    { "FT_DICA_FALTA_L1\",\"a\":[\"3\",\"3\",\"tt9000009\"]", "", "tt9000009", "tocar" },
    { "FT_DICA_TEMPORADA\",\"a\":[\"tt9000011\"]", "", "tt9000011", "tocar" },
    { "FT_DICA_REVER\",\"a\":[\"tt9000014\"]", "", "tt9000014", "abrir" } };
  char j[900], alvo[60] = ""; diaLab += 1; if (diaLab < 5) diaLab = 5;
  faroldica_teste_reiniciar(); faroldica_teste_relogio(relLab); faroldica_ao_escolha(NULL);
  extern void lab_nada(void); faroldica_ao_escolha(lab_nada);
  { char f[200]; snprintf(f, sizeof f, "%d\n2 tt9000009 3 8 3 10\n1 tt9000011 2 1 0 0\n", (int)diaLab); dados_gravar("sense-fatos-p1.txt", f); sensefatos_esquecer(); sensefatos_pronto(1, (int)diaLab); }
  if (n > 6) { static const char *const PG[3][2] = { { "Your Home", "For you" }, { "Your week", "What was left open, night by night" }, { "Your night", "Fits in tonight" } }; faroldica_teste_pagina(FD_TIPO_HOME + n - 7, PG[n - 7][0], PG[n - 7][1]); return; }
  if (D[n].alvo[0]) snprintf(alvo, sizeof alvo, ",\"alvo\":\"%s\"", D[n].alvo);
  snprintf(j, sizeof j, "{\"v\":1,\"tela\":\"home\",\"pecas\":[{\"t\":\"dica\",\"id\":\"lab_%d_%d\",\"l1\":{\"m\":\"%s},\"acao\":{\"tipo\":\"%s\"%s},\"icone\":\"aj_farol\"}]}", n, (int)diaLab, D[n].m, D[n].acao, alvo);
  printf("[lab] dica %d adotou=%d\n", n, faroldica_adotar_cena_json(j, 0, NULL, NULL, NULL));
}
void lab_nada(void) {}
// O que o descanso precisa: temporada nova, reta final, lista com notas, estreia e um ano atras.
static void dicaFatos(void) {
  extern int perfis_ativo(void); const int pf = perfis_ativo() > 0 ? perfis_ativo() : 1; static int ja; if (ja) return; ja = 1;
  const int hj = faroldica_dia_atual(); char f[200]; snprintf(f, sizeof f, "%d\n2 tt9000009 3 8 2 10\n1 tt9000018 2 1 0 0\n", hj); { char a[40]; snprintf(a, sizeof a, "sense-fatos-p%d.txt", pf); dados_gravar(a, f); } sensefatos_esquecer(); for (int i = 0; i < 400 && !sensefatos_pronto(pf, hj); i++) SDL_Delay(20);
  agenda_montar(); for (int i = 0; i < agenda_n(); i++) { AgItem *a = (AgItem *)agenda_lista(i); time_t t = time(NULL) + 86400 * 5; struct tm tm; localtime_r(&t, &tm); strftime(a->dataProx, sizeof a->dataProx, "%Y-%m-%d", &tm); a->temporada = a->episodio = 0; for (int j = 0; j < cat_n(); j++) if (!strcmp(cat_item(j)->titulo, "The Batman")) { snprintf(a->imdb, sizeof a->imdb, "%s", cat_item(j)->imdb); snprintf(a->titulo, sizeof a->titulo, "The Batman"); break; } printf("[lab] estreia %s %s\n", a->imdb, a->titulo); break; }
  for (int i = 1; i <= 12; i++) { DiarioEntrada e; memset(&e, 0, sizeof e); snprintf(e.id, sizeof e.id, "tt9000018"); e.tipo = DIARIO_SERIE; e.temporada = 1; e.episodio = i; e.origem = DIARIO_ORIG_PLAYER; e.quando = time(NULL) - 86400LL * (200 - i); e.seg = e.durSeg = 2400; diario_adicionar(pf, &e); }
  { DiarioEntrada e; memset(&e, 0, sizeof e); const CatItem *c = cat_item(8); snprintf(e.id, sizeof e.id, "%s", c->imdb); e.tipo = DIARIO_FILME; e.origem = DIARIO_ORIG_PLAYER; e.quando = time(NULL) - 86400LL * 365; e.seg = e.durSeg = 7000; e.nota10 = 9; diario_adicionar(pf, &e); }
  { static const int N[] = { 68, 74, 79, 74, 78, 69, 87 }; for (int i = 0, k = 0; i < cat_n() && k < 7; i++) { const CatItem *c = cat_item(i); int rep = 0; if (i < 19 || strcmp(c->tipo, "movie") || cat_visto(c)) continue; for (int j = 19; j < i; j++) rep |= !strcmp(cat_item(j)->titulo, c->titulo); if (rep) continue; ((CatItem *)c)->naLista = 1; ((CatItem *)c)->nota = N[k++]; } }
}
static double pior; static int filmando;
static void quadro(const char *shot) {
  static Uint32 ant, folga; Uint32 agora = SDL_GetTicks() + folga; if (filmando && ant) { folga += ant + 17 - agora; agora = ant + 17; }   // o filme anda a 60 fps, sem contar a gravacao
  float dt = ant ? (agora - ant) / 1000.0f : 1 / 60.0f;
  if (dt > .05f) dt = .05f; ant = agora;
  anim_dt_quadro = dt; anim_quadro_id++; tex_bombear(8);
  home_atualizar(dt, agora);
  corviva_quadro(dt, ajustes_cor_viva(), ajustes_cor_logo(), ajustes_animacoes_reduzidas());
  txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); gfx_ambiente_preparar();
  glClearColor(0.02f, 0.02f, 0.025f, 1); glClear(GL_COLOR_BUFFER_BIT);
  gfx_ambiente(1.0f);
  home_desenhar(agora);
  menu_pilula_mostrar(home_topo_fracao()); menu_atualizar(dt, agora); menu_desenhar(agora);
  ctx_atualizar(dt, agora); ctx_desenhar(agora);
  txt_brilho(ajustes_texto_brilho_k(ajustes_texto_brilho())); if (calibra_aberta()) calibra_desenhar();
  if (sensecard_aberta()) {   // a Home parada na copia, como em app_desenhar
    static int snap; if (!snap) { snap = 1; gfx_snap_iniciar((int)NV_TELA_W, (int)NV_TELA_H); }
    gfx_snap_comecar(); gfx_sem_recorte(); glClearColor(0.02f, 0.02f, 0.025f, 1); glClear(GL_COLOR_BUFFER_BIT); gfx_ambiente(1.0f); home_desenhar(agora); gfx_sem_recorte(); gfx_snap_terminar();
    sensecard_desenhar(1); }
  if (sensepag_aberta()) sensepag_desenhar();
  if (sensedesc_ativo()) { sensedesc_quadro(dt); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); sensedesc_desenhar(1, 1); }
  if (shot) { gravar(shot); printf("[lab] %s fill57=%.2f 60=%.2f 63=%.2f 69=%.2f 25=%.2f\n", shot, gfx_fill_modo[57], gfx_fill_modo[60], gfx_fill_modo[63], gfx_fill_modo[69], gfx_fill_modo[25]); }
  glFinish(); { double ms = SDL_GetTicks() - agora; if (ms > pior) pior = ms; }
  SDL_GL_SwapWindow(jan);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = k; if (sensepag_aberta()) { sensepag_evento(&e); e.type = SDL_KEYUP; sensepag_evento(&e); return; } if (calibra_aberta()) { calibra_evento(&e); return; } if (sensecard_aberta()) { sensecard_evento(&e); e.type = SDL_KEYUP; sensecard_evento(&e); return; } if (ctx_aberto()) ctx_evento(&e); else home_evento(&e);
  e.type = SDL_KEYUP; if (ctx_aberto()) ctx_evento(&e); else home_evento(&e);
}
const char *ajustes_lab_cor_nome(int i) {
  static const char *C[] = { "0","1","2","3","4","5","6","7","8","9","10","11","12","13","14","15","16" }; return C[i % 17];
}
int main(int argc, char **argv) {
  static CatItem it[200]; static CatFileira fl[NFIL]; char c1[800]; int ini = 0; (void)argc; (void)argv;
  dados_iniciar("deploy/app/art");
  const char *dir = dados_dir(); assert(dir && strstr(dir, "cristal-lab"));
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  jan = SDL_CreateWindow("Nuvio · Laboratório Cristal   (setas navegam · 1 Atual · 2 Cristal · 3 Projeção · 4 Cor única · Tab compara)",
    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1600, 900, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
  SDL_GLContext gl = SDL_GL_CreateContext(jan); assert(gl); SDL_GL_SetSwapInterval(1); medir();
  assert(gfx_iniciar()); assert(txt_iniciar("deploy/app", 1)); tex_iniciar(400); gfx_borrao_iniciar(480, 270);
  artehero_definir_falhou(tex_falhou); snprintf(c1, sizeof c1, "%s/cache", dir); tex_cache_dir(c1); gfx_icones_dir("deploy/app/art");
  dirLab = dir; ajusta(1); gfx_escala_txt_definir(ajustes_escala_texto());
  artehero_fundo_addon(ajustes_fundo_addon()); posterprov_preferir_addon(ajustes_poster_addon());
  { extern void farolsinal_iniciar(void); extern void farolsinal_definir_recomendar(int); farolsinal_iniciar(); farolsinal_definir_recomendar(1); }
  assert(home_iniciar("deploy/app/art"));
  fil_definir_limite(NFIL + 2);
  AddonRemoto ad = { .nome = "Lab", .url = "http://127.0.0.1:1/manifest.json", .ativo = 1 }; addons_definir_lista(&ad, 1);
  for (int k = 0; k < NFIL; k++) {
    CatFileira *f = &fl[k]; int pes = F[k].tipo == FIL_TIPO_REDONDA;
    snprintf(f->chave, sizeof f->chave, "%s", F[k].chave); snprintf(f->titulo, sizeof f->titulo, "%s", F[k].titulo); snprintf(f->tipo, sizeof f->tipo, "movie");
    if (k) { snprintf(f->base, sizeof f->base, "https://addon.invalid/x"); snprintf(f->catId, sizeof f->catId, "%s", F[k].chave);
      fil_registrar(F[k].chave, F[k].titulo, "Lab", "movie", F[k].n); if (!fil_definir_tipo(F[k].chave, F[k].tipo)) printf("[lab] recusou %s\n", F[k].chave); }
    f->ini = ini; f->n = F[k].n;
    for (int i = 0; i < f->n; i++) {
      CatItem *c = &it[ini + i]; int a = (k * 3 + i) % NT;
      if (F[k].tipo == FIL_TIPO_LINHA_TEMPO) { static const int O[] = {11,10,9,1,0,3,5,7,8,4,6,2}; a = O[i % 12]; }
      snprintf(c->imdb, sizeof c->imdb, "tt90%05d", ini + i);
      if (pes) { snprintf(c->titulo, sizeof c->titulo, "%s", P[i][1]); snprintf(c->tipo, sizeof c->tipo, "movie");
        snprintf(c->poster, sizeof c->poster, "build/arte/person-%s.jpg", P[i][0]); snprintf(c->backdrop, sizeof c->backdrop, "%s", c->poster); continue; }
      snprintf(c->tipo, sizeof c->tipo, "%s", T[a].serie ? "series" : "movie");
      snprintf(c->titulo, sizeof c->titulo, "%s", T[a].t); snprintf(c->genero, sizeof c->genero, "%s", T[a].g);
      snprintf(c->meta, sizeof c->meta, "%s", T[a].m); snprintf(c->sinopse, sizeof c->sinopse, "%s", T[a].x);
      snprintf(c->backdrop, sizeof c->backdrop, "build/arte/%s-hero.jpg", T[a].s); snprintf(c->backdropCatalogo, sizeof c->backdropCatalogo, "%s", c->backdrop);
      snprintf(c->poster, sizeof c->poster, "build/arte/%s-poster.jpg", T[a].s); snprintf(c->logo, sizeof c->logo, "build/arte/%s-logo.png", T[a].s);
      { static const struct { const char *s; int p; } DE[] = { {"blade-runner-2049",1},{"dune-part-two",1},{"arrival",1},{"interstellar",0},{"oppenheimer",0},{"nope",3},{"past-lives",5},{"pulp-fiction",4} };
        for (int q = 0; q < 8; q++) if (!strcmp(DE[q].s, T[a].s)) { c->nElenco = 1; c->elenco[0].tmdb = 700 + DE[q].p; snprintf(c->elenco[0].nome, 64, "%s", P[DE[q].p][1]); snprintf(c->elenco[0].foto, 512, "build/arte/person-%s.jpg", P[DE[q].p][0]); } }
      if (!k) { c->progresso = 22 + i * 10; c->restanteMin = 84 - i * 9; if (T[a].serie) { c->temporada = 1; c->episodio = i + 2; } }
    }
    ini += f->n;
  }
  if (getenv("LAB_COL")) {   // capas de colecao: LAB_COL=1, artes em build/ban
    static const char *N[] = {"Marvel","DC","A24","Pixar","Disney"}; static char j[8000]; int q = snprintf(j, sizeof j, "[{\"id\":\"st\",\"title\":\"Studios\",\"folders\":[");
    for (int i = 0; i < 5; i++) q += snprintf(j + q, sizeof j - (size_t)q, "%s{\"id\":\"f%d\",\"title\":\"%s\",\"coverImageUrl\":\"build/ban/%s.png\",\"heroBackdropUrl\":\"build/ban/%s.png\",\"tileShape\":\"SQUARE\",\"sources\":[{\"addonBaseUrl\":\"http://127.0.0.1:1\",\"type\":\"movie\",\"catalogId\":\"x\"}]}", i ? "," : "", i, N[i], N[i], N[i]);
    snprintf(j + q, sizeof j - (size_t)q, "]}]"); printf("[lab] colecoes %d\n", col_definir_json(j));
  }
  cat_definir_tudo(it, ini, fl, NFIL);
  { extern int perfis_ativo(void); const int pf = perfis_ativo() > 0 ? perfis_ativo() : 1; diario_iniciar();   // o que "a pessoa" ja viu: os da fileira Poster
    static const int NOTA[] = { 9, 10, 8, 9, 7, 10, 9, 8, 9, 10, 9, 8, 7, 8 }; const time_t ag = time(NULL);
    for (int i = 0; i < 14; i++) { const CatItem *c = &it[fl[3].ini + i]; DiarioEntrada e; memset(&e, 0, sizeof e); if (!strcmp(c->titulo, "Arrival")) continue;
      snprintf(e.id, sizeof e.id, "%s", c->imdb); e.tipo = !strcmp(c->tipo, "series") ? DIARIO_SERIE : DIARIO_FILME; if (e.tipo == DIARIO_SERIE) { e.temporada = 1; e.episodio = 3; }
      e.origem = DIARIO_ORIG_PLAYER; e.quando = ag - 86400LL * (i % 7) - 3600 * i / 7; e.seg = 5400; e.durSeg = 6000; e.nota10 = (unsigned char)NOTA[i]; { struct tm tm; time_t ini2 = (time_t)e.quando - 5400; localtime_r(&ini2, &tm); e.hora = (short)(tm.tm_wday * 24 + tm.tm_hour); }
      diario_adicionar(pf, &e); }
    { FILE *u; char c2[900]; const int hj = (int)((ag + 0 - 5 * 3600) / 86400);   // 30 dias de uso fabricado
      snprintf(c2, sizeof c2, "%s/uso-home-p%d.txt", dirLab, pf); u = fopen(c2, "w");
      fprintf(u, "1 26 %d %d %d 26 0 900 120 100 100\n9 6 %d 1 0 1 0 5 6 2 l_larga\n6 1 %d 1 1 1 1 1 1 0 l_grande\n14 9 %d 2 2 2 2 2 2 2 continue_watching\n4 1 %d 0 1 0 1 1 1 0 farol_gosto1\n1 0 %d 0 0 0 1 0 0 0 l_cartaz\n", hj - 29, hj, hj - 5, hj, hj, hj, hj, hj); fclose(u); usofil_esquecer(); }
    prog_gravar_local("tt9000011", 2, 4, 1600, 2560, 1); prog_gravar_local(it[fl[3].ini].imdb, 1, 3, 1700, 2600, 1); prog_gravar_local(it[fl[2].ini + 1].imdb, 2, 1, 900, 2500, 1);
    printf("[lab] diario %d entradas, perfil %d\n", diario_n(pf), pf); }
  const char *rot = getenv("LAB_ROTEIRO");
#ifdef AJUSTES_TESTE
  { // LAB_AJ="Rotulo em pt[=teclas];...": foto da linha em Ajustes (teclas: o OK, e/d/c/b setas, v volta)
    extern int ajustes_teste_focar_opcao(int); extern const char *ajustes_teste_rotulo_pt(int); static char b2[600]; int nf = 0;
    snprintf(b2, sizeof b2, "%s", getenv("LAB_AJ") ? getenv("LAB_AJ") : "Acabamento dos cartões"); ajustes_iniciar();
    for (char *p = strtok(b2, ";"); p; p = strtok(NULL, ";")) {
      char *q = strchr(p, '='); int op = 0; if (q) *q++ = 0; while (op < 900 && strcmp(ajustes_teste_rotulo_pt(op), p)) op++;
      printf("[lab] op=%d %s focou=%d\n", op, p, ajustes_teste_focar_opcao(op));
      for (;;) {
        for (int i = 0; i < 80; i++) { Uint32 ag = SDL_GetTicks(); anim_dt_quadro = 1 / 60.0f; anim_quadro_id++; tex_bombear(8); ajustes_atualizar(1 / 60.0f, ag); txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); gfx_ambiente_preparar();
          glClearColor(0.02f, 0.02f, 0.025f, 1); glClear(GL_COLOR_BUFFER_BIT); ajustes_desenhar(ag); if (i == 79) { char n[12]; snprintf(n, sizeof n, "l%02d", nf++); gravar(n); } SDL_GL_SwapWindow(jan); }
        if (!q || !*q) break;
        SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = *q == 'o' ? SDLK_RETURN : *q == 'e' ? SDLK_LEFT : *q == 'd' ? SDLK_RIGHT : *q == 'c' ? SDLK_UP : *q == 'b' ? SDLK_DOWN : SDLK_ESCAPE; q++; ajustes_evento(&e); e.type = SDL_KEYUP; ajustes_evento(&e); }
    }
    return 0; }
#endif
  if (rot) {
    static char b[4000]; snprintf(b, sizeof b, "%s", rot); for (int i = 0; i < 90; i++) quadro(NULL);
    for (char *p = strtok(b, ","); p; p = strtok(NULL, ",")) {
      if (!strncmp(p, "shot:", 5)) quadro(p + 5);
      else if (!strncmp(p, "par:", 4)) { char n[40]; for (int q = 0; q < 4; q++) { snprintf(n, sizeof n, "%s%c", p + 4, 'a' + q); quadro(n); } }
      else if (!strncmp(p, "film:", 5)) {   // film:nome:n:passo = n quadros gravados, um a cada `passo`
        char n[40]; int q = 6, d = 4; char *c = strchr(p + 5, ':'); if (c) { *c = 0; sscanf(c + 1, "%d:%d", &q, &d); }
        filmando = 1; for (int i = 0; i < q; i++) { for (int j = 1; j < d; j++) quadro(NULL); snprintf(n, sizeof n, "%s%02d", p + 5, i); quadro(n); } filmando = 0; }
      else if (!strcmp(p, "calibra")) calibra_abrir();
      else if (!strncmp(p, "dica:", 5)) dica(atoi(p + 5));
      else if (!strncmp(p, "pag:", 4)) printf("[lab] pagina %s = %d\n", p + 4, sensepag_abrir(atoi(p + 4)));
      else if (!strncmp(p, "desc:", 5)) {   // desc:N = tela de descanso do Sense, no desenho N (1..9)
        dicaFatos(); if (!sensedesc_ativo()) printf("[lab] descanso %d cenas\n", sensedesc_entrar(7)); for (int q = 0; q < 400 && sensedesc_tipo() != atoi(p + 5); q++) sensedesc_tecla(1); printf("[lab] desenho %d\n", sensedesc_tipo()); }
      else if (!strcmp(p, "emenda")) {   // A noite: toca o bloco em foco, "termina", e a pagina volta no seguinte
        HomeItem it; tecla(SDLK_RETURN); for (int q = 0; q < 40; q++) quadro(NULL); assert(home_pediu_tocar() && home_item_focado(&it));
        const char *id = cat_item(it.indice)->imdb; printf("[lab] tocou %s, na vez=%d\n", id, sensepag_noite_tocando(id));
        printf("[lab] seguiu=%d aberta=%d\n", sensepag_noite_saiu(id, 1, 5), sensepag_aberta()); }
      else if (!strcmp(p, "descok")) {   // OK no descanso: o alvo sobrevive aos quadros da Home e nao vira o cartao em foco
        HomeItem it; HomeFarolAlvo fa; int toca, abre = 0; for (int q = 0; q < 360; q++) quadro(NULL);
        sensedesc_ok(); sensedesc_sair(); quadro(NULL); quadro(NULL); quadro(NULL);
        toca = home_pediu_tocar(); if (!toca) abre = home_pediu_abrir(); assert(toca || abre); assert(home_item_focado(&it));
        printf("[lab] descok toca=%d abre=%d alvo=%d %s (%s)\n", toca, abre, toca ? home_farol_alvo(&it, &fa) : 0, cat_item(it.indice)->imdb, cat_item(it.indice)->titulo); }
      else if (!strncmp(p, "segura:", 7)) {   // segura:quadros[:foto a cada n]
        SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; home_evento(&e); int n = atoi(p + 7); filmando = 1; while (n--) quadro(NULL); filmando = 0;
        e.type = SDL_KEYUP; if (sensecard_aberta()) sensecard_evento(&e); else home_evento(&e); }
      else if (!strncmp(p, "tipo:", 5)) { fil_definir_tipo("farol_gosto1", atoi(p + 5)); }
      else if (!strcmp(p, "volta")) tecla(SDLK_ESCAPE);
      else if (!strcmp(p, "verso")) {   // com motivos, que no laboratorio ninguem compoe
        FarolDica d; SenseCardFil f; memset(&f, 0, sizeof f); static const char *M[] = { "You like Drama", "Because you finished Severance", "From your saved list" }, *I[] = { "aj_heart", "aj_check", "aj_bookmark" };
        snprintf(f.chave, sizeof f.chave, "farol_gosto1"); snprintf(f.titulo, sizeof f.titulo, "For fans of Drama"); f.nTitulos = 12; f.nMot = 3;
        for (int i = 0; i < 3; i++) { snprintf(f.mot[i].rotulo, 200, "%s", M[i]); f.mot[i].icone = I[i]; f.mot[i].n = 7 - i * 2; }
        for (int i = 0; i < 4; i++) snprintf(f.capa[i], 512, "%s", cat_item(8 + i)->poster);
        faroldica_atual(&d); sensecard_abrir(&d, &f, (GfxRect){ 114, 560, 225, 341 }, 0.07f); }
      else if (!strcmp(p, "estilo")) { ctx_abrir_fileira(home_fileira_focada(), "Fileira"); SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYUP; e.key.keysym.sym = SDLK_RETURN; ctx_evento(&e); }
      else if (*p == 'y') { leiaute = atoi(p + 1); ajusta(acab); }   // 0 Moderna, 1 Padrao, 2 Dinamica
      else if (*p == 'b') { fundo = atoi(p + 1); ajusta(acab); }
      else if (*p == 'c') { cor = atoi(p + 1); ajusta(acab); }
      else if (!strncmp(p, "forma:", 6)) { forma = atoi(p + 6); ajusta(acab); for (int i = 3; i < 8; i++) if (F[i].tipo) fil_definir_tipo(F[i].chave, i < 5 ? F[i].tipo : FIL_TIPO_AUTO); }   // as duas primeiras seguem com a escolha da pessoa
      else if (*p == 's') { int n = atoi(p + 1); pior = 0; while (n--) quadro(NULL); printf("[lab] pior quadro %.0f ms\n", pior); }
      else if (*p >= '1' && *p <= '3') ajusta(*p - '1');
      else { tecla(!strcmp(p,"down") ? SDLK_DOWN : !strcmp(p,"up") ? SDLK_UP : !strcmp(p,"left") ? SDLK_LEFT : !strcmp(p,"ok") ? SDLK_RETURN : SDLK_RIGHT); quadro(NULL); }
    }
    return 0;
  }
  for (int i = 0; i < 90; i++) quadro(NULL);
  dica(3); for (int i = 0; i < 40; i++) quadro(NULL);
  for (int i = 0; i < 3; i++) { tecla(SDLK_DOWN); for (int j = 0; j < 20; j++) quadro(NULL); }
  SDL_SetWindowTitle(jan, "Nuvio · Sense   (Enter toca · segurar Enter vira · D outro card · 6 Este ou aquele · 7 Semana · 8 Noite · 9 Sua Home · M Moderna/Dinâmica · F tela cheia · Q sai)");
  for (;;) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT) return 0;
      if (e.type == SDL_WINDOWEVENT) medir();
      if (e.type != SDL_KEYDOWN && e.type != SDL_KEYUP) continue;
      SDL_Keycode k = e.key.keysym.sym;
      if (e.type == SDL_KEYDOWN) {
        if (k == SDLK_q) return 0;
        if (k == SDLK_d && !e.key.repeat && !sensecard_aberta()) { static int n = 3; dica(n = (n + 1) % 10); continue; }
        if (k == SDLK_m && !e.key.repeat) { leiaute = leiaute == 2 ? 0 : 2; ajusta(acab); continue; }
        if (k >= SDLK_6 && k <= SDLK_9 && !e.key.repeat) { sensepag_fechar(); sensepag_abrir(k - SDLK_6 + 1); continue; }
        if (k == SDLK_0 && !e.key.repeat) { dicaFatos(); if (sensedesc_ativo()) sensedesc_sair(); else sensedesc_entrar(SDL_GetTicks()); continue; }
        if (sensedesc_ativo()) { if (k == SDLK_LEFT || k == SDLK_RIGHT) sensedesc_tecla(k == SDLK_LEFT ? -1 : 1); else sensedesc_sair(); continue; }
        if (k == SDLK_c && !e.key.repeat) { calibra_abrir(); continue; }
        if (k == SDLK_f) SDL_SetWindowFullscreen(jan, SDL_GetWindowFlags(jan) & SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
        if (k == SDLK_b) ajusta((fundo = (fundo + 1) % 5, acab));
        if (k == SDLK_n) { fundo = 1; cor = (cor + 1) % 17; ajusta(acab); }
        if (k == SDLK_TAB) ajusta(acab ? 0 : 1);
        if (k >= SDLK_1 && k <= SDLK_3) { ajusta(k - SDLK_1); continue; }
      }
      if (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_RETURN || k == SDLK_SPACE || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) {
        if (sensepag_aberta()) sensepag_evento(&e); else if (calibra_aberta()) calibra_evento(&e); else if (sensecard_aberta()) sensecard_evento(&e); else if (ctx_aberto()) ctx_evento(&e); else home_evento(&e);
        // Aqui nao ha player nem pagina do titulo: o pedido so vai para o terminal.
        if (home_pediu_tocar()) puts("[lab] pediu tocar"); if (home_pediu_abrir()) puts("[lab] pediu abrir");
      }
    }
    quadro(NULL);
  }
}
