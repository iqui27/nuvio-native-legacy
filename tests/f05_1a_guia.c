/* Fluxo 05 · Onda 1 · Trilha 1A (Guia & Doca: G-01..15, V-05, T4, T5, T10-lat, VM16).
 * Valida foco unico, candidato vs pagina ativa no cabecalho, prioridade de camadas,
 * bloqueio de repeat, consumo de Back + KEYUP de OK longo, remocao de hitboxes na
 * saida, restauracao por identidade estavel e curvas de f05_mov.h (normal + reduzido). */
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Uint32 f05_ticks = 10000;
static Uint32 f05_get_ticks(void) { return f05_ticks; }
#define SDL_GetTicks f05_get_ticks

static int wave_a_nomes_limpos_, wave_a_transparente_ = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return wave_a_nomes_limpos_; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { wave_a_nomes_limpos_ = v ? 1 : 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return wave_a_transparente_; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { wave_a_transparente_ = v ? 1 : 0; }

#include "../src/guia.c"
#include "tela21.h"
#include "badges.h"

/* Spies leves para verificar textos, relogio unico, hitboxes (ponteiro real) e geometria. */
static int spy_avatar_n;
static int spy_saw_tentar_novamente, spy_saw_tentar_de_novo;
static int spy_saw_altura_dock, spy_saw_editar_celular;
static int spy_saw_limpar_busca, spy_saw_nenhum_num;
static int spy_saw_pin_titulo;
static char spy_ultimo_aviso[200];

static void spy_reset(void) {
  spy_avatar_n = 0;
  spy_saw_tentar_novamente = 0;
  spy_saw_tentar_de_novo = 0;
  spy_saw_altura_dock = 0;
  spy_saw_editar_celular = 0;
  spy_saw_limpar_busca = 0;
  spy_saw_nenhum_num = 0;
  spy_saw_pin_titulo = 0;
}

static void spy_menu_avatar(float x, float y, float lado, float alfa) {
  (void)x; (void)y; (void)lado; (void)alfa;
  spy_avatar_n++;
}
static void spy_aviso_curto(const char *msg) {
  snprintf(spy_ultimo_aviso, sizeof spy_ultimo_aviso, "%s", msg ? msg : "");
}
static TxtLinha spy_texto(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  (void)e; (void)r; (void)g; (void)b; (void)a; (void)w;
  if (s) {
    if (!strcmp(s, "Tentar novamente")) spy_saw_tentar_novamente = 1;
    if (!strcmp(s, "Tentar de novo")) spy_saw_tentar_de_novo = 1;
    if (!strcmp(s, "Altura do guia")) spy_saw_altura_dock = 1;
    if (!strcmp(s, "Editar no celular")) spy_saw_editar_celular = 1;
    if (!strcmp(s, "Limpar busca")) spy_saw_limpar_busca = 1;
    if (!strcmp(s, "Nenhum canal com esse número")) spy_saw_nenhum_num = 1;
    if (!strcmp(s, "PIN do perfil")) spy_saw_pin_titulo = 1;
  }
  return (TxtLinha){.w = s ? (int)strlen(s) * 10 : 0, .h = 24};
}
static float spy_badge(float x, float y, const char *s, BadgeEstilo st, float a) {
  (void)x; (void)y; (void)s; (void)st; (void)a;
  return 80.0f;
}
static int spy_epg_estado_override = -99;
static int spy_epg_estado(const char *id) {
  if (spy_epg_estado_override != -99) return spy_epg_estado_override;
  return guia_canal_epg_estado(id);
}

#define badge_desenhar spy_badge
#define menu_avatar_d21 spy_menu_avatar
#define glem_aviso_curto spy_aviso_curto
#define guia_canal_epg_estado spy_epg_estado
#define txt_linha_corta_bruta spy_texto
#define txt_linha_bruta(e,s,r,g,b,a) spy_texto(e,s,r,g,b,a,1920)
#define guia_logo_placa(...) ((void)0)
#define gfx_cor(...) ((void)0)
#define gfx_degrade(...) ((void)0) /* SDL_INIT_TIMER, sem contexto GL. */
#define gfx_rect(...) ((void)0)
#define gfx_anel(...) ((void)0)
#define gfx_arco(...) ((void)0)
#define gfx_sombra_sob(...) ((void)0)
#define gfx_vidro_material(...) ((void)0)
#define gfx_material_tv_regional(...) ((void)0)
#define gfx_veu_css(...) ((void)0)
#define gfx_veu_css_base(...) ((void)0)
#define gfx_furo_raio(...) ((void)0)
#define gfx_icone(...) ((void)0)
#define gfx_recorte_dentro(...) ((GfxRecorteAnt){0})
#define gfx_recorte_voltar(...) ((void)0)
#define gfx_transformar(...) ((void)0)
#define gfx_sem_transformar() ((void)0)
#define txt_desenhar(l,x,y) ((void)0)
#define txt_desenhar_alpha(l,x,y,a) ((void)0)
#define txt_bloco(...) (24.0f)
#define txt_bloco_bruto(...) (24.0f)
#define t21_ilha(...) ((void)0)
#define t21_ilha_folha(...) ((void)0)
#define plrui_botao_repouso(...) ((void)0)
#define plrui_pilula_foco(...) ((void)0)
#define plrui_linha_foco(...) ((void)0)
#define plrui_kicker(...) ((void)0)
#define plrui_material_s(...) ((void)0)
#define ajustes_ui_interruptor(...) ((void)0)

#include "../src/guiav5ui.c"
#undef SDL_GetTicks

static int failures;
#define CHECK(ok, msg) do { \
  if (!(ok)) { fprintf(stderr, "FAIL: %s\n", msg); failures++; } \
  else puts("PASS: " msg); \
} while (0)

static int spy_tem_alvo(int id) {
  const PonteiroAlvo *lista = NULL;
  int n = ponteiro_teste_lista(&lista);
  for (int i = 0; i < n; i++) if (lista[i].a == id) return 1;
  return 0;
}
static int reg_tem_foco(int id) {
  for (int i = 0; i < num_focus; i++) if (next_focus[i] == id) return 1;
  return 0;
}
static void send_key(Uint32 type, SDL_Keycode sym, int repeat) {
  SDL_Event e = {0};
  e.type = type;
  e.key.keysym.sym = sym;
  e.key.repeat = (Uint8)repeat;
  g5ui_event(&e);
}
static void tap(SDL_Keycode sym) {
  send_key(SDL_KEYDOWN, sym, 0);
  send_key(SDL_KEYUP, sym, 0);
}
static void step_draw(Uint32 dt_ms) {
  f05_ticks += dt_ms;
  ponteiro_quadro(f05_ticks);
  spy_reset();
  g5ui_draw();
  ponteiro_desenhar();
}
static void fmt_epg(time_t t, char *out, size_t cap) {
  struct tm tm;
  gmtime_r(&t, &tm);
  strftime(out, cap, "%Y%m%d%H%M%S +0000", &tm);
}

static void semear_base(int n_fontes, int n_canais_por_fonte) {
  stagingZerar();
  sTeto = 30000;
  for (int s = 0; s < n_fontes; s++) {
    char ref[32], nome[32];
    snprintf(ref, sizeof ref, "src-%d", s);
    snprintf(nome, sizeof nome, "Fonte %d", s + 1);
    int f = sFonte(LTV_M3U, ref, nome, "");
    for (int i = 0; i < n_canais_por_fonte; i++) {
      char id[48], cname[64];
      const char *grp = (i % 3 == 0) ? "Esportes" : (i % 3 == 1) ? "Filmes" : "Noticias";
      snprintf(id, sizeof id, "ch-%d-%d", s, i);
      snprintf(cname, sizeof cname, "Canal %d %s HD", s * 20 + i + 1, grp);
      GCru c = {0};
      c.id = id; c.nome = cname; c.grupo = grp;
      c.logo = c.desc = c.epgId = c.tvgNome = c.url = c.ua = c.ref = "";
      sGrupoInfo(f, grp, 1);
      sCanalAdd(f, &c);
      sLtvF[f].total++;
    }
  }
  favLido = 1;
  adotarStaging();
  estado = G_PRONTO;
  aberta = 1;
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  epg_so_provedores(1);
  dados_iniciar(getenv("NUVIO_DADOS"));
  dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\n");
  ajustes_dir(getenv("NUVIO_DADOS"));
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);
  ponteiro_iniciar();
  ponteiro_teste_janela(1920, 1080);
  ponteiro_teste_toque(1);
  anim_politica_reduzida = 0;
  context();

  /* 1. Cabecalho: candidato vs pagina ativa + limite 1100..1103 + mola 1a ordem + Biblioteca local. */
  semear_base(1, 14);
  g5ui_open("grade");
  gv_snap_force = 1; gv_snapshot();
  gv_zone = 5; focus = 1100;
  step_draw(16);
  CHECK(gd_cab_pagina_ativa() == 0 && gd_cab_candidato() == 0, "cabecalho inicia com Grade ativa e candidata");
  tap(SDLK_RIGHT);
  CHECK(!strcmp(screen, "grade") && gd_cab_pagina_ativa() == 0 && gd_cab_candidato() == 1 && focus == 1101,
        "seta direita no cabecalho move apenas candidato sem trocar pagina");
  tap(SDLK_RIGHT); tap(SDLK_RIGHT); tap(SDLK_RIGHT);
  CHECK(focus == 1103 && gd_cab_candidato() == 3 && !strcmp(screen, "grade"),
        "seta direita para em 1103 sem vazar para 1104");
  /* Repeat no OK nao confirma aba candidata. */
  send_key(SDL_KEYDOWN, SDLK_RETURN, 1);
  CHECK(!strcmp(screen, "grade") && gd_cab_pagina_ativa() == 0,
        "OK com repeat no cabecalho nao confirma troca de pagina");
  send_key(SDL_KEYUP, SDLK_RETURN, 0);
  /* Baixo cancela candidatura e entra na pagina atual. */
  tap(SDLK_DOWN);
  CHECK(!strcmp(screen, "grade") && gd_cab_candidato() == -1 && focus == 1104,
        "Baixo no cabecalho cancela candidatura e entra na pagina atual");
  /* OK sem repeat confirma Cartoes (1101). */
  gv_zone = 5; focus = 1101;
  tap(SDLK_RETURN);
  CHECK(!strcmp(screen, "cartoes") && gd_cab_pagina_ativa() == 1,
        "OK sem repeat confirma aba candidata Cartoes");
  /* G-16: a biblioteca lateral nao abre mais pelo cabecalho. */
  gv_go("grade"); gv_zone = 5; focus = 1100; gv_side_open = 0;
  tap(SDLK_LEFT);
  CHECK(!gv_side_open && gv_zone == 5 && focus == 1100, "Esquerda em 1100 fica na primeira aba");
  /* Em Esportes, Esquerda em 1100 nao abre a Biblioteca do Guia. */
  gv_go("esportes-ligas"); gv_zone = 5; focus = 1100; gv_side_open = 0;
  tap(SDLK_LEFT);
  CHECK(!gv_side_open, "Esquerda em 1100 em Esportes nao abre Biblioteca local do Guia");
  /* O foco do cabecalho acende na aba e apaga na que saiu, sem viajar; no maximo 1 passo por quadro. */
  gv_go("grade"); gv_zone = 5; focus = 1100;
  anim_dt_quadro = .016f; anim_quadro_id += 100;
  step_draw(16);
  focus = 1102; anim_quadro_id++;
  step_draw(16);
  int novo;
  float sai = foco_vivo_acha(gv_ff_dono(1100), 1100, &novo)->v, entra = foco_vivo_acha(gv_ff_dono(1102), 1102, &novo)->v;
  gd_cabecalho(); /* 2a chamada no mesmo quadro nao pode avancar a mola */
  CHECK(sai > .5f && sai < 1 && entra > 0 && entra < .5f &&
        foco_vivo_acha(gv_ff_dono(1102), 1102, &novo)->v == entra,
        "cabecalho acende a aba nova enquanto a antiga apaga, um passo por quadro");
  anim_dt_quadro = 0;

  gv_zone=1;gv_pin=0;focus=-1;
  tap(SDLK_LEFT);
  CHECK(!gv_side_open && gv_zone==8, "G-16: esquerda nos fixados entra nos filtros");
  tap(SDLK_RETURN);
  CHECK(gv_zone==9, "G-17: OK em Todas as categorias abre o painel");
  tap(SDLK_RIGHT);tap(SDLK_ESCAPE);
  CHECK(gv_zone==8 && !gv_side_open, "G-17: Voltar restaura o disparador");
  tap(SDLK_RETURN);tap(SDLK_RIGHT);tap(SDLK_RETURN);
  CHECK(!strcmp(gv_grupo,GV_FAV), "G-17: OK aplica Favoritos");
  gv_filtrar("","grade");
  /* G-16: na faixa a seta troca a categoria e a grade muda na hora. */
  gd_filtros_entrar();
  CHECK(gv_zone==8 && focus==GD_ID_FILTRO, "G-16: a faixa entra na categoria aplicada");
  tap(SDLK_RIGHT);
  CHECK(gv_zone==8 && focus==GD_ID_FILTRO+1 && !strcmp(gv_grupo,GV_FAV), "G-16: direita aplica na hora e fica na faixa");
  tap(SDLK_LEFT);tap(SDLK_LEFT);
  CHECK(gv_zone==8 && focus==GD_ID_FILTRO && !gv_grupo[0], "G-16: esquerda no primeiro filtro fica");
  /* Segurar so anda; os canais trocam ao soltar. */
  send_key(SDL_KEYDOWN,SDLK_RIGHT,0);send_key(SDL_KEYDOWN,SDLK_RIGHT,1);
  CHECK(focus==GD_ID_FILTRO+2 && !strcmp(gv_grupo,GV_FAV), "G-16: segurar anda sem trocar os canais");
  send_key(SDL_KEYUP,SDLK_RIGHT,0);
  CHECK(focus==GD_ID_FILTRO+2 && !strcmp(gv_grupo,GV_RECENT), "G-16: soltar aplica a categoria em foco");
  gv_filtrar("","grade");
  /* Voltar na grade sobe para a faixa; de novo, sai do Guia. */
  gv_zone=0;gv_tfoc=0;tap(SDLK_ESCAPE);
  CHECK(gv_zone==8 && gv_exit_armed, "G-16: Voltar na grade sobe para a faixa");
  tap(SDLK_DOWN);
  CHECK(gv_zone!=8, "G-16: baixo volta aos canais");
  gv_filtrar("","grade");
  /* Um toque não precisa de hover prévio. */
  point_activate(GD_ID_TODAS,0);
  CHECK(gv_zone==9 && focus==GD_ID_CATEGORIA, "G-17: clique sem hover abre a grade");
  point_activate(GD_ID_CATEGORIA+1,0);
  CHECK(!strcmp(gv_grupo,GV_FAV), "G-17: clique sem hover aplica Favoritos");
  gv_filtrar("","grade");
  point_activate(GD_ID_FILTRO+1,0);
  CHECK(!strcmp(gv_grupo,GV_FAV), "G-16: clique sem hover aplica Favoritos");
  gv_filtrar("","grade");
  gv_filtrar(GV_FAV,"cartoes");
  point_activate(GD_ID_TODAS,0);
  CHECK(gv_zone==9 && focus==GD_ID_CATEGORIA+1,"G-17: reabre na categoria ativa em Cartões");
  point_activate(GD_ID_CATEGORIA,0);
  CHECK(!gv_grupo[0] && gv_cartoes(),"G-17: Todos preserva Cartões");
  gv_filtrar(GV_RECENT,"grade");
  point_activate(GD_ID_TODAS,0);
  CHECK(focus==GD_ID_CATEGORIA,"G-17: Recentes só existe na faixa, abre em Todos");
  tap(SDLK_ESCAPE);
  int pins_antes=gv_npins;gv_npins=0;
  tap(SDLK_RIGHT);
  CHECK(gv_zone==8 && focus>=GD_ID_FILTRO+2,"G-16: sem fixados, direita continua na faixa");
  gv_npins=pins_antes;gv_filtrar("","grade");
  step_draw(16);
  {
    int antes=gv_cats;
    char nomes[2][64];memcpy(nomes,gv_cat,sizeof nomes);
    gv_cats=2;strcpy(gv_cat[0],"Cinema");strcpy(gv_cat[1],"Esportes");
    for(int zona=8;zona<=9;zona++){
      G5FocoId origem;
      int primeiro=zona==8?GD_ID_FILTRO+3:GD_ID_CATEGORIA+2;
      gv_zone=zona;focus=primeiro;gv_salvar_foco_id(&origem);
      strcpy(gv_cat[0],"Esportes");strcpy(gv_cat[1],"Cinema");
      gv_restaurar_foco_id(&origem);
      CHECK(gv_zone==zona && focus==primeiro+1,"G-16/17: restaura pelo nome após reordenação");
      gv_cats=1;gv_restaurar_foco_id(&origem);
      CHECK(focus==(zona==8?GD_ID_FILTRO+gd_filtro_ativo():GD_ID_CATEGORIA),"G-16/17: categoria removida tem destino válido");
      gv_cats=2;strcpy(gv_cat[0],"Cinema");strcpy(gv_cat[1],"Esportes");
    }
    memcpy(gv_cat,nomes,sizeof nomes);gv_cats=antes;
  }
  /* 2. T4 (Dock & Heroi): curva B(p), inversao em 65 ms, clipe linha 4 e modo reduzido. */
  gv_go("grade"); gv_zone = 0; gv_lin = 0; gv_top = 0; gv_side_open = 0;
  gd_doca_alta = 0; gd_doca_p = 0; f05_rampa_iniciar(&gd_doca_rampa, 0.0, 0, F05_DUR_MORF_MS);
  tap(SDLK_t);
  CHECK(gd_doca_alta == 1, "tecla t alterna dock para alta");
  gd_doca_passo(0.065f);
  {
    double b65 = f05_B(65.0 / 500.0);
    float y_esp = (float)f05_t4_dock_y(b65);
    float a_esp = (float)f05_t4_heroi_alfa(b65);
    CHECK(fabsf(gd_doca().y - y_esp) < 0.05f && fabsf(gd_doca().y - 299.0674f) < 0.05f,
          "T4 em 65 ms atinge 299.0674 px pela curva B(p)");
    CHECK(fabsf(gd_heroi_alfa() - a_esp) < 0.005f,
          "T4 heroi alfa em 65 ms segue f05_t4_heroi_alfa(B(p))");
    /* Inversao no meio conserva progresso linear p sem salto. */
    float p_mid = gd_doca_p, y_mid = gd_doca().y;
    tap(SDLK_t);
    CHECK(gd_doca_alta == 0 && fabsf(gd_doca_p - p_mid) < 1e-5f && fabsf(gd_doca().y - y_mid) < 0.01f,
          "T4 invertido em 65 ms conserva progresso linear sem salto");
    gd_doca_passo(0.065f);
    CHECK(fabsf(gd_doca_p) < 1e-4f && fabsf(gd_doca().y - 451.0f) < 0.05f,
          "T4 invertido retorna a 451 px em 65 ms");
  }
  /* Clipe da dock baixa recoloca foco na linha 4 mantendo gv_tfoc/gv_tdesl. */
  gd_doca_alta = 1; gd_doca_p = 1.0f; gv_zone = 0; gv_top = 0; gv_lin = 6;
  gv_tfoc = time(NULL) + 3600; gv_tdesl = 60;
  tap(SDLK_t);
  CHECK(gd_doca_alta == 0 && gv_lin == 3 && gv_tdesl == 60 && gv_tfoc > 0,
        "G-02 abaixar dock recoloca linha fora do clipe na linha 4 preservando tempo");
  gv_tfoc = 0; gv_tdesl = 0; gv_lin = 0;
  /* T4 em movimento reduzido: caixa assenta no quadro, dock fica opacidade 1.0 e so heroi faz fade 120 ms. */
  anim_politica_reduzida = 1;
  gd_doca_alta = 0; gd_doca_p = 0.0f;
  f05_trecho_iniciar(&gd_heroi_red_tr, 1.0, 1.0, 0.0);
  tap(SDLK_t);
  gd_doca_passo(0.060f);
  CHECK(gd_doca_p == 1.0f && gd_doca_fade == 1.0f && fabsf(gd_heroi_alfa() - 0.5f) < 0.02f,
        "T4 reduzido assenta dock com opacidade 1.0 e faz fade linear 120 ms so no heroi");
  gd_doca_passo(0.060f);
  CHECK(fabsf(gd_heroi_alfa()) < 0.01f, "T4 reduzido conclui fade do heroi em 120 ms");
  anim_politica_reduzida = 0; gd_doca_alta = 0; gd_doca_p = 0.0f;

  /* 3. T5 (F05Ilha): abrir 320 ms, conteudo 40-200 ms, veu 160 ms, interrupcao proporcional, 0 hitboxes no fundo/saida, relogio 1x. */
  gv_go("grade"); gv_zone = 0; gv_lin = 2;
  step_draw(16);
  gv_go("opcoes");
  CHECK(gd_ilha_est.ativa && gd_ilha_est.abrindo && fabs(gd_ilha_est.dur_ms - 320.0) < 1e-6,
        "T5 Opcoes inicia abertura em F05Ilha de 320 ms");
  step_draw(40); step_draw(40); /* 80 ms */
  CHECK(fabsf(gv_veu_t - 0.5f) < 0.02f && fabsf(gd_ilha_a - 0.25f) < 0.02f,
        "T5 em 80 ms: veu unico em 0.5 (160 ms) e conteudo entrando com a caixa");
  CHECK(spy_avatar_n == 1 && !spy_tem_alvo(1100) && !spy_tem_alvo(GD_ID_LINHA + 0),
        "T5 com folha aberta desenha relogio/avatar UMA unica vez e zera hitboxes do fundo");
  CHECK(spy_saw_altura_dock && spy_saw_editar_celular,
        "G-04 usa rotulos Altura do guia e Editar no celular");
  step_draw(16); /* 96 ms = 0.30 de 320 ms */
  {
    float k_inter = gd_ilha_k;
    double frac_esp = f05_expo(96.0 / 320.0);
    CHECK(fabsf(k_inter - (float)frac_esp) < 0.01f, "T5 em 96 ms segue f05_expo(0.3)");
    tap(SDLK_ESCAPE);
    CHECK(!strcmp(screen, "grade") && gd_ilha_est.ativa && !gd_ilha_est.abrindo &&
          fabs(gd_ilha_est.dur_ms - 180.0 * 0.3) < 0.5 && fabsf(gd_ilha_k - k_inter) < 0.01f,
          "T5 interrompido em 30% congela forma e recolhe em 180 ms x 0.3 (54 ms)");
    CHECK(num_focus == 0, "1o quadro de saida remove hitboxes antigas da folha");
    step_draw(27); /* metade da saida */
    CHECK(!spy_tem_alvo(5100) && spy_avatar_n == 1,
          "folha saindo nao registra hitboxes e mantem relogio/avatar 1x");
    step_draw(30); /* conclui fechamento */
    CHECK(!gd_ilha_est.ativa && !gv_sai[0] && spy_avatar_n == 1,
          "apos fechamento a capsula do relogio retoma sem duplicar avatar");
  }
  /* T5 reaberta no meio da saida: forma e conteudo seguem da pose atual. */
  gv_go("opcoes");
  for (int i = 0; i < 10; i++) step_draw(40);
  tap(SDLK_ESCAPE);
  step_draw(40); step_draw(40); step_draw(40); /* 120 de 180 ms */
  {
    float k0 = gd_ilha_k, a0 = gd_ilha_a;
    gv_go("opcoes");
    CHECK(gd_ilha_est.abrindo && k0 > 0.2f && fabsf(gd_ilha_k - k0) < 0.01f && fabsf(gd_ilha_a - a0) < 0.01f,
          "T5 reaberta no meio da saida segue da pose atual");
    step_draw(16);
    CHECK(gd_ilha_k > k0 && gd_ilha_a >= a0 - 0.01f, "T5 reaberta so cresce a partir dali");
    tap(SDLK_ESCAPE);
    CHECK(gd_ilha_est.dur_ms > 60.0, "T5 fechar logo depois de reabrir nao some num quadro");
  }
  for (int i = 0; i < 10; i++) step_draw(40);
  /* T5 modo reduzido: caixa no lugar e fade 120 ms, relogio sempre 1x. */
  anim_politica_reduzida = 1;
  gv_go("opcoes");
  step_draw(30); step_draw(30); /* 60 ms (dt <= 50 ms por quadro) */
  CHECK(gd_ilha_k == 1.0f && fabsf(gd_ilha_forma_a - 0.5f) < 0.02f && fabsf(gd_ilha_a - 0.25f) < 0.02f && spy_avatar_n == 1,
        "T5 reduzido posiciona caixa imediatamente e aplica fade 120 ms com relogio 1x");
  tap(SDLK_ESCAPE);
  step_draw(15);
  {
    float forma = gd_ilha_forma_a, corpo = gd_ilha_a;
    gv_go("opcoes");
    CHECK(fabsf(gd_ilha_forma_a - forma) < 0.01f && fabsf(gd_ilha_a - corpo) < 0.01f && gd_ilha_k == 1.0f,
          "T5 reduzido conserva o fade sem reaplicar o atraso ao reabrir");
  }
  step_draw(40); step_draw(40); step_draw(40);
  tap(SDLK_ESCAPE);
  step_draw(40); step_draw(40); step_draw(40);
  anim_politica_reduzida = 0;

  /* 4. G-14 (7 acoes + OK longo KEYUP consumido) + G-05 (morph altura folha-sobre-folha + fallback vazio). */
  gv_go("grade"); gv_zone = 0; gv_lin = 3; gv_snap_force = 1; gv_snapshot();
  char id_orig[80]; snprintf(id_orig, sizeof id_orig, "%s", gv_focus()->id);
  send_key(SDL_KEYDOWN, SDLK_RETURN, 0);
  CHECK(gv_ok_pressionado == 1 && gv_ok_desde != 0, "OK pressionado arma segurar");
  f05_ticks += 900;
  gv_tick();
  CHECK(!strcmp(screen, "canal-opcoes") && gv_ok_longo == 1 && focus == 1927,
        "J-24 OK longo abre canal-opcoes em Trocar a fonte");
  step_draw(400);
  CHECK(reg_tem_foco(1920) && reg_tem_foco(1921) && reg_tem_foco(1923) &&
        reg_tem_foco(1924) && reg_tem_foco(1925) && reg_tem_foco(1926) && reg_tem_foco(1916) &&
        reg_tem_foco(1927) && reg_tem_foco(1928),
        "J-24 expoe todas as 9 acoes da prancha");
  /* Folha-sobre-folha: G-14 (560 px) -> G-05 (vincular-epg sem sugestoes -> foco 5140) com morph F05Trecho. */
  float h_g14 = gd_folha_h_vis;
  focus = 1923; gv_activate();
  CHECK(!strcmp(screen, "vincular-epg") && focus == 5140 && gd_ilha_troca == 1 && gd_folha_morph_ativo == 2,
        "G-05 sem sugestoes abre com foco em 5140 (Buscar canal) e arma morph folha-sobre-folha");
  step_draw(40);
  CHECK(gd_ilha_k == 1.0f && gd_folha_morph_ativo == 1 && fabsf(gd_folha_h_vis - h_g14) > 1.0f && spy_avatar_n == 1,
        "G-05 folha-sobre-folha faz morph de altura sem recolher capsula e com relogio 1x");
  CHECK(reg_tem_foco(5140) && reg_tem_foco(5144) && reg_tem_foco(5145),
        "G-23 vazio oferece buscar, voltar ao automatico e deixar sem programacao");
  /* A prancha nao tem botao Voltar: a tecla retorna a G-14 em 1923; Back fecha G-14 e consome KEYUP do OK longo. */
  gv_voltar();
  CHECK(!strcmp(screen, "canal-opcoes") && focus == 1923, "G-05 Voltar retorna a G-14 em 1923");
  { CatItem tmp; while (guia_pediu_preview(&tmp)); guia_pediu_restaurar(); }
  send_key(SDL_KEYDOWN, SDLK_ESCAPE, 0);
  CHECK(!strcmp(screen, "grade") && gv_ok_solta_consumir == 1,
        "Back fechando G-14 com OK longo ainda seguro arma consumo de KEYUP");
  send_key(SDL_KEYUP, SDLK_RETURN, 0);
  { CatItem tmp;
    CHECK(!guia_pediu_preview(&tmp) && !guia_pediu_restaurar() && gv_ok_solta_consumir == 0,
          "soltura do OK longo apos fechar G-14 e consumida sem disparar sintonizacao"); }
  send_key(SDL_KEYUP, SDLK_ESCAPE, 0);
  CHECK(gv_zone == 0 && gv_focus() && !strcmp(gv_focus()->id, id_orig),
        "fechar G-14 restaura canal de origem por identidade estavel");

  /* 5. G-03: cursor temporal de 30 min em programa longo (> 1 h). */
  {
    time_t now = time(NULL);
    char t0s[32], t1s[32], t2s[32], xml[1024];
    fmt_epg(now - 600, t0s, sizeof t0s);
    fmt_epg(now + 6600, t1s, sizeof t1s); /* 2 horas */
    fmt_epg(now + 10200, t2s, sizeof t2s);
    snprintf(xml, sizeof xml,
      "<tv><channel id=\"long-epg\"><display-name>Long</display-name></channel>"
      "<programme start=\"%s\" stop=\"%s\" channel=\"long-epg\"><title>Filme Longo</title></programme>"
      "<programme start=\"%s\" stop=\"%s\" channel=\"long-epg\"><title>Depois</title></programme></tv>",
      t0s, t1s, t1s, t2s);
    assert(epg_xml_processar(xml) == 2);
    guia_epg_manual_definir("ch-0-0", "", "long-epg");
    gv_go("grade"); gv_zone = 0; gv_lin = 0; gv_tfoc = 0; gv_tdesl = 0; gv_snap_force = 1; gv_snapshot();
    tap(SDLK_RIGHT);
    CHECK(gv_tfoc >= now + 1700 && gv_tfoc <= now + 1900 && gv_prog(gv_focus()) == &gv_ch[0].p[0],
          "G-03 seta direita em programa de 2h avanca cursor temporal em 30 min mantendo o bloco");
    time_t step1 = gv_tfoc;
    tap(SDLK_RIGHT);
    CHECK(gv_tfoc == step1 + 1800 && gv_prog(gv_focus()) == &gv_ch[0].p[0],
          "G-03 segundo passo de 30 min continua dentro do programa longo");
    tap(SDLK_LEFT);
    CHECK(gv_tfoc == step1, "G-03 seta esquerda retrocede 30 min no programa longo");
    tap(SDLK_LEFT);
    CHECK(gv_tfoc == 0 && !gv_side_open, "G-03 seta esquerda volta a agora antes de abrir lateral");
  }

  /* 6. G-07: Ir para canal — digitos, repeat bloqueado, Backspace vs Escape, timer 1999 vs 2000 ms, feedback invalido. */
  gv_go("grade"); gv_zone = 0; gv_lin = 1; gv_snap_force = 1; gv_snapshot();
  snprintf(id_orig, sizeof id_orig, "%s", gv_focus()->id);
  send_key(SDL_KEYDOWN, SDLK_9, 0);
  send_key(SDL_KEYDOWN, SDLK_9, 1); /* repeat bloqueado */
  send_key(SDL_KEYUP, SDLK_9, 0);
  CHECK(!strcmp(screen, "numero") && !strcmp(gv_numero, "9"), "G-07 repeat em digito e bloqueado");
  tap(SDLK_9); tap(SDLK_9);
  CHECK(!strcmp(gv_numero, "999"), "G-07 acumula digitos");
  tap(SDLK_BACKSPACE);
  CHECK(!strcmp(screen, "numero") && !strcmp(gv_numero, "99"), "G-07 Backspace apaga um digito");
  tap(SDLK_ESCAPE);
  CHECK(!strcmp(screen, "grade") && !gv_numero[0] && gv_numero_desde == 0,
        "G-07 Escape cancela imediatamente e limpa timer");
  /* Numero invalido: 1999 ms nao confirma, 2000 ms confirma com feedback e mantem canal atual. */
  spy_ultimo_aviso[0] = 0;
  tap(SDLK_9); tap(SDLK_9); tap(SDLK_9); tap(SDLK_9);
  f05_ticks += 1999; gv_tick();
  CHECK(!strcmp(screen, "numero") && !strcmp(gv_numero, "9999"), "G-07 em 1999 ms ainda nao confirmou");
  f05_ticks += 1; gv_tick();
  CHECK(!strcmp(screen, "grade") && !gv_numero[0] && gv_numero_desde == 0 &&
        strstr(spy_ultimo_aviso, "Nenhum canal") != NULL &&
        gv_focus() && !strcmp(gv_focus()->id, id_orig),
        "G-07 numero invalido em 2000 ms da feedback, limpa timer e mantem canal atual");

  /* 7. G-08: Busca — Back nos resultados volta a 5150, Limpar busca (5158), geracao anti-resposta tardia. */
  gv_go("busca-tv"); focus = 5150;
  snprintf(query, sizeof query, "Canal 1");
  step_draw(16);
  CHECK(gd_nachados > 0, "G-08 encontra canais para consulta valida");
  focus = 5151;
  tap(SDLK_ESCAPE);
  CHECK(!strcmp(screen, "busca-tv") && focus == 5150, "G-08 Back nos resultados retorna ao campo 5150");
  /* Resposta tardia: se gen diverge, ativar nao navega. */
  gd_achados[0].gen = gd_busca_gen - 1;
  focus = 5151; gv_activate();
  CHECK(!strcmp(screen, "busca-tv"), "G-08 descarta resposta com geracao antiga");
  /* Consulta sem resultado -> botao 5158 Limpar busca. */
  snprintf(query, sizeof query, "zzzz-inexistente");
  gd_busca_invalidar();
  for (int i = 0; i < 4; i++) step_draw(16);
  CHECK(gd_busca_completa && gd_nachados == 0 && spy_saw_limpar_busca && reg_tem_foco(5158),
        "G-08 consulta sem resultado exibe 5158 Limpar busca");
  focus = 5158; gv_activate();
  CHECK(!query[0] && focus == 5150 && !strcmp(screen, "busca-tv"),
        "G-08 Limpar busca limpa query e retorna foco ao campo 5150");
  tap(SDLK_ESCAPE);
  CHECK(!strcmp(screen, "grade"), "G-08 Back no campo 5150 fecha a folha");

  /* 8. G-10: esqueleto de carregamento nao registra ponteiro_alvo nem foco. */
  gv_go("grade"); gv_zone = 0; gv_lin = 0; gv_snap_force = 1; gv_snapshot();
  gv_ch[0].np = 0;
  spy_epg_estado_override = -1;
  step_draw(16);
  CHECK(!spy_tem_alvo(GD_ID_LINHA + 0), "G-10 esqueleto de carregamento nao registra ponteiro_alvo");
  spy_epg_estado_override = -99;

  /* 9. G-11: faixa de erro usa Tentar novamente; o foco de chegada fica na grade. */
  {
    LtvPref *p = ltv_pref(ltvF[0].chave, 1);
    ltvF[0].saude = LTV_SAUDE_FORA;
    gv_zone = 0; focus = -1;
    step_draw(16);
    CHECK(gd_faixa() == 2 && spy_saw_tentar_novamente && !spy_saw_tentar_de_novo &&
          gv_zone == 0 && focus == -1,
          "G-11 erro de fonte usa Tentar novamente e deixa o foco de chegada na grade");
    gv_lin = 0; gv_event(SDLK_UP, 0);
    CHECK(gv_zone == 7 && focus == 1710, "G-11 a faixa de erro segue ao alcance: CIMA da primeira linha");
    gv_zone = 0; focus = -1;
    /* Fonte desligada pelo dono: nem aviso, nem lista guardada. */
    p->desligada = 1;
    step_draw(16);
    CHECK(gd_faixa() == 0, "fonte desligada nao avisa falha");
    p->desligada = 0;
    /* Lista guardada ainda fresca nao e falha; so a rede sem resposta e. */
    ltvF[0].saude = LTV_SAUDE_DEGRADADA; ltvF[0].deCache = 1; ltvF[0].semResposta = 0;
    step_draw(16);
    CHECK(gd_faixa() == 0, "lista guardada fresca nao vira aviso de falha");
    ltvF[0].semResposta = 1;
    step_draw(16);
    CHECK(gd_faixa() == 2, "fonte ligada que nao respondeu avisa");
    ltvF[0].deCache = ltvF[0].semResposta = 0;
    { char t1[120]; struct tm q = {.tm_year = 126, .tm_mon = 11, .tm_mday = 22, .tm_hour = 17, .tm_min = 4, .tm_isdst = -1};
      time_t salva = mktime(&q);
      gd_grade_salva(t1, sizeof t1, salva, salva + 3600);
      CHECK(!strcmp(t1, "Exibindo a grade salva às 17:04"), "grade salva hoje leva so a hora");
      gd_grade_salva(t1, sizeof t1, salva, salva + 23 * 3600 - 6 * 60);
      CHECK(!strcmp(t1, "Exibindo a grade salva · ontem 17:04"), "grade salva ontem leva o dia");
      gd_grade_salva(t1, sizeof t1, salva, salva + 3 * 86400);
      CHECK(!strcmp(t1, "Exibindo a grade salva · ter 17:04"), "grade salva na semana leva o dia da semana");
      gd_grade_salva(t1, sizeof t1, salva, salva + 20 * 86400);
      CHECK(!strcmp(t1, "Exibindo a grade salva · 22/12 17:04"), "grade salva antiga leva a data"); }
    ltvF[0].saude = LTV_SAUDE_OK;
    step_draw(16);
    CHECK(gd_faixa() != 2, "G-11 a faixa sai quando a fonte se recupera");
  }

  /* 10. T10-lat (G-12) e G-13 (guarda de categoria nomeada vazia + restauracao por identidade). */
  gv_go("grade"); gv_zone = 0; gv_lin = 4; gv_snap_force = 1; gv_snapshot();
  snprintf(id_orig, sizeof id_orig, "%s", gv_focus()->id);
  anim_politica_reduzida = 1;
  gv_side_open = 0; gv_side = 0; gd_lado_red_t = 0;
  gv_side_enter();
  step_draw(30); step_draw(30); /* 60 ms */
  CHECK(gv_side == 1.0f && gd_lado_dx == 0.0f && fabsf(gd_lado_alfa - 0.5f) < 0.02f,
        "T10-lat reduzido posiciona caixa sem slide e faz fade 120 ms");
  step_draw(30); step_draw(30); /* +60 ms = 120 ms */
  CHECK(fabsf(gd_lado_alfa - 1.0f) < 0.01f, "T10-lat reduzido conclui fade em 120 ms");
  gv_side_leave();
  CHECK(!gv_side_open && gv_zone == 0 && gv_focus() && !strcmp(gv_focus()->id, id_orig),
        "G-12 fechar lateral restaura canal por identidade estavel");
  anim_politica_reduzida = 0;
  /* G-13: categoria nomeada que sumiu apos refresh volta a todos os canais. */
  snprintf(gv_grupo, sizeof gv_grupo, "CategoriaSumida");
  gv_snap_force = 1; gv_snapshot();
  CHECK(!gv_grupo[0] && gv_match == gv_total_n,
        "G-13 categoria nomeada esvaziada apos refresh cai de volta para todos os canais");

  /* 11. G-15: Saude do EPG paginada em 1970..1974 sem colidir com 1975. */
  semear_base(7, 2); /* 7 fontes + EPG publico + Manual = 9 linhas -> 2 paginas */
  gv_go("grade"); gv_snap_force = 1; gv_snapshot();
  gv_go("epg-saude"); focus = 1970;
  step_draw(400);
  CHECK(gd_saude_total == 9 && gd_saude_pag == 0 &&
        reg_tem_foco(1970) && reg_tem_foco(1974) && reg_tem_foco(1975) && reg_tem_foco(1977) && !reg_tem_foco(1976),
        "G-15 pagina 1 lista 1970..1974 sem colidir com 1975 e expoe 1977 Proximo");
  focus = 1977; gv_activate();
  step_draw(16);
  CHECK(gd_saude_pag == 1 && focus == 1970 && reg_tem_foco(1970) && reg_tem_foco(1973) && !reg_tem_foco(1974) &&
        reg_tem_foco(1975) && reg_tem_foco(1976) && !reg_tem_foco(1977),
        "G-15 pagina 2 lista 4 itens restantes (1970..1973), 1975 e 1976 Anterior");
  tap(SDLK_ESCAPE);

  /* 12. VM16: capsula de status expande/retrai com borda direita em 1872 e sem vivo no VOD/Esportes. */
  gv_go("grade"); gv_snap_force = 1; gv_snapshot();
  gd_vivo_fixture = 1; gd_caps.ok = 0;
  GfxRect c_vivo = gd_capsula();
  CHECK(gd_status_vivo() == 1 && fabsf(c_vivo.x + c_vivo.w - 1872.0f) < 0.01f,
        "VM16 Grade com previa ativa expande capsula ancorada em x=1872");
  go("vod-filmes");
  CHECK(gd_status_vivo() == 0, "VM16 fora do Guia (VOD) desliga segmento Previa ao vivo");
  GfxRect c_vod0 = gd_capsula();
  f05_ticks += 100;
  GfxRect c_vod1 = gd_capsula();
  f05_ticks += 120;
  GfxRect c_vod2 = gd_capsula();
  CHECK(c_vod1.w < c_vod0.w && c_vod2.w < c_vod1.w && fabsf(c_vod2.x + c_vod2.w - 1872.0f) < 0.01f,
        "VM16 retrai suavemente em 200 ms mantendo borda direita em 1872");
  anim_politica_reduzida = 1;
  CHECK(gd_caps_pulso() == 1.0f, "VM16 ponto fica estatico no movimento reduzido");
  anim_politica_reduzida = 0; gd_vivo_fixture = 0;
  /* A previa pedida e ainda sem imagem: a mesma capsula diz o canal e
   * «Sintonizando…»; quando a imagem chega, o texto troca no lugar. */
  go("grade"); gv_snap_force = 1; gv_snapshot(); f05_ticks += 1000; (void)gd_capsula(); f05_ticks += 1000;
  {
    float so_relogio = gd_capsula().w;
    CatItem tv = {.tipo = "channel", .imdb = "sem-imagem", .titulo = "Canal que sintoniza"};
    player_mini_no_guia(0, 0, 1920, 1080); player_manter_mini();
    cat_acrescentar(&tv); player_abrir(cat_indice_por_imdb("sem-imagem"), NULL); player_marcar_canal(&tv);
    (void)gd_capsula(); f05_ticks += 1000;
    float com_texto = gd_capsula().w;
    CHECK(gd_sintonizando() && gd_status_vivo() == 0 && com_texto > so_relogio + 100 && gd_caps_txt.sint &&
          !strcmp(gd_caps_txt.nome, "Canal que sintoniza"),
          "previa sem imagem: a capsula diz o canal e Sintonizando");
    float cheia = gd_caps_tw(&gd_caps_txt), teto = gd_caps_teto;
    gd_caps_teto = 160;
    CHECK(gd_caps_tw(&gd_caps_txt) < cheia, "nome comprido cede para a fileira de abas");
    gd_caps_teto = teto;
    static const VideoSimulacao no_ar = {.aceita = 1, .pronto = 1, .tocando = 1};
    video_simular(&no_ar); player_definir_fonte("https://example.invalid/live.m3u8");
    float antes = gd_capsula().w; f05_ticks += 1000;
    CHECK(!gd_sintonizando() && gd_status_vivo() && !gd_caps_txt.sint && fabsf(antes - com_texto) < 1 &&
          gd_capsula().w < com_texto, "com imagem o texto vira Previa ao vivo sem salto de largura");
    player_fechar_mini(); video_simular(NULL);
    CHECK(!gd_sintonizando(), "previa fechada nao fica sintonizando");
    (void)gd_capsula(); f05_ticks += 1000; (void)gd_capsula();
  }

  /* 13. V-05: PIN parental na Ilha 640x700 em (1232,31), prioridade sobre lateral, 1 relogio, repeat bloqueado. */
  gv_go("grade"); gv_side_open = 1; /* mesmo se lateral estivesse marcada */
  want_pin(1);
  CHECK(!strcmp(screen, "parental-pin") && !gv_side_open && gd_ilha_est.ativa && gd_ilha_est.abrindo,
        "V-05 want_pin fecha lateral e abre parental-pin pela Ilha T5");
  step_draw(400);
  CHECK(spy_saw_pin_titulo && spy_avatar_n == 1 && !spy_tem_alvo(1100) && spy_tem_alvo(20) && spy_tem_alvo(0) && spy_tem_alvo(1),
        "V-05 desenha PIN na Ilha 640 px com 1 relogio, 0 hitboxes no fundo e teclado 20..31/0/1");
  /* Repeat de digito nao duplica casa do PIN. */
  send_key(SDL_KEYDOWN, SDLK_1, 0);
  send_key(SDL_KEYDOWN, SDLK_1, 1);
  send_key(SDL_KEYUP, SDLK_1, 0);
  CHECK(!strcmp(pin_value, "1"), "V-05 repeat em digito nao duplica entrada do PIN");
  /* Escape fecha PIN via T5 e remove hitboxes no 1o quadro da saida. */
  tap(SDLK_ESCAPE);
  CHECK(strcmp(screen, "parental-pin") != 0 && num_focus == 0 && gd_ilha_est.ativa && !gd_ilha_est.abrindo,
        "V-05 Escape fecha PIN por T5 e remove hitboxes na saida");
  step_draw(90);
  CHECK(!spy_tem_alvo(20) && spy_avatar_n == 1,
        "V-05 PIN saindo registra 0 hitboxes e mantem relogio 1x");
  step_draw(120);
  CHECK(!gd_ilha_est.ativa && spy_avatar_n == 1, "V-05 conclui fechamento e devolve capsula 1x");

  /* 14. Edicao local G-14 (nome e logo via edremoto). */
  gv_go("grade"); gv_zone = 0; gv_lin = 0; gv_snap_force = 1; gv_snapshot();
  gv_go("canal-opcoes");
  focus = 1921; gv_activate();
  CHECK(!strcmp(gv_ed_canal_id, "ch-0-0") && edit == 9, "G-14 acao 1921 arma edicao de nome");
  {
    char cod[16]; time_t exp = 0;
    assert(edremoto_gerar_codigo(cod, sizeof cod, &exp));
    assert(edremoto_aplicar_lote("[{\"id\":\"ch-0-0\",\"nome\":\"HBO Renomeado\"}]", 1) > 0);
    edremoto_encerrar();
    EdremotoCanalEdicao ed;
    CHECK(edremoto_obter_edicao("ch-0-0", &ed) && !strcmp(ed.nome, "HBO Renomeado"),
          "G-14 edicao de canal persiste nome via edremoto");
  }
  edit = -1; gv_ed_canal_id[0] = 0;
  g5ui_close();
  SDL_Quit();
  printf("f05_1a_guia: failures=%d\n", failures);
  return failures ? 1 : 0;
}
