// Perguntas e Folhas do Fluxo 09 (G01-G12, I01-I08, F03, F07) com os renderers de
// producao e os textos das pranchas. Uso: fluxo09_modais_shot <pasta>; NV_ARTE = artes.
#include "fluxo00_shot_common.h"
// Os sinais de rede sao os unicos trocados: sessao do Trakt, pedidos e lista.
#define traktauth_estado fx_traktauth_estado
#define recomenda_n_pedidos fx_n_pedidos
#define recomenda_pedido fx_pedido
#include "../src/ilhasinais.c"
#include "../src/enquete.c"
#include "ajustes.h"
#include "anim.h"
#include "app.h"
#include "atualizacao.h"
#include "avisos.h"
#include "ctxmenu.h"
#include "diarionuvem.h"
#include "farolgostoui.h"
#include "home.h"
#include "layout.h"
#include "menu.h"
#include "modal21_topo.h"
#include "perfilsel.h"

TraEstado fx_traktauth_estado(void) { return TRA_INVALIDO; }
int fx_n_pedidos(void) { return 1; }
int fx_pedido(int i, RecPessoa *p) {
  memset(p, 0, sizeof *p);
  snprintf(p->pub, sizeof p->pub, "rin%d", i);
  snprintf(p->apelido, sizeof p->apelido, "Rin");
  for (int g = 0; g < REC_GENEROS_N; g++) {
    const char *r = rec_genero_rotulo(g);
    if (!strncmp(r, "Fic", 3) || !strcmp(r, "Suspense") || !strncmp(r, "Document", 8)) p->generos |= 1u << g;
  }
  return 1;
}

static Uint32 agora = 1000;
Uint32 __wrap_SDL_GetTicks(void) { return agora; }
time_t __wrap_time(time_t *o) { const time_t f = 1796765580; if (o) *o = f; return f; }

static Fluxo00Shot shot;
static const char *saida;
static char arrival[256], clara[256], posterA[256], fundo[256];
static void (*camadaExtra)(void);

static void arte(char *d, const char *n, const char *r) {
  const char *dir = getenv("NV_ARTE");
  if (dir && *dir) snprintf(d, 256, "%s/%s", dir, n); else snprintf(d, 256, "%s", r);
}
static void carregar(const char *u) {
  for (int i = 0; i < 250; i++) { tex_novo_quadro(); tex_bombear(16); if (tex_obter(u)) return; SDL_Delay(8); }
  fprintf(stderr, "arte ausente: %s\n", u);
}
static void passo(Uint32 ms) {
  agora += ms;
  glClearColor(.04f, .04f, .04f, 1);
  fluxo00_shot_quadro(shot, agora);
  GLuint t = tex_obter(fundo);
  gfx_tex_aspect_atual = tex_aspecto(fundo);
  gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, t, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, 1);
  gfx_tex_aspect_atual = 0;
  int coberta_ = home_cobre_ilha() || atualizacao_cobre_ilha() || ctx_cobre_ilha();
  if (farolgostoui_aberto()) { farolgostoui_atualizar(ms / 1000.f, agora); farolgostoui_desenhar(agora); }
  ilha_relogio_visivel(!farolgostoui_aberto());
  ilha_posicionar(1);
  ilha_coberta(coberta_);
  ilha_desenhar(agora);
  if (home_cobre_ilha()) home_atualizar(ms / 1000.f, agora);
  home_sair_modal_desenhar(agora);
  atualizacao_atualizar(ms / 1000.f, agora); atualizacao_desenhar(agora);
  ctx_atualizar(ms / 1000.f, agora); ctx_desenhar(agora);
  if (camadaExtra) camadaExtra();
}
static void assentar(void) { for (int i = 0; i < 30; i++) passo(60); }
static void capturar(const char *id) {
  char n[512];
  snprintf(n, sizeof n, "%s/%s.png", saida, id);
  fluxo00_shot_png(shot, n);
  printf("captura\t%s\n", id);
}
static void limpar(void) {
  ilha_modal_fechar(1);
  ilha_abrir_sessao();
  while (ilha_aviso_vez()[0]) { char c[80]; snprintf(c, sizeof c, "%s", ilha_aviso_vez()); ilha_retirar(c); }
  camadaExtra = NULL;
  assentar();
}
static void modalDaIlha(const char *id, int focoEsperado) {
  assentar();
  if (!ilha_modal_aberto()) { ilha_aviso_abrir(); assentar(); }
  assert(ilha_modal_aberto());
  if (ilha_modal_teste_foco() != focoEsperado) printf("FOCO %s = %d\n", id, ilha_modal_teste_foco());
  assert(ilha_modal_teste_foco() == focoEsperado);
  capturar(id);
}
static void teclar(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; ilha_evento(&e);
  e.type = SDL_KEYUP; ilha_evento(&e);
}
static void camadaErro(void) {
  GfxRect b = modal21_p5_destino_pergunta(285.f);
  modal21_desenhar_fundo((GfxRect){0, 0, SHOT_W, SHOT_H}, b, NV_R_ISLAND, 1.f);
  modal21_desenhar_erro(b, "Não foi possível carregar esta página", "O servidor não respondeu em 10 segundos.", 0, 1.f);
}

static void cenas(const char *suf) {
  char id[40];
#define ID(x) (snprintf(id, sizeof id, "%s%s", x, suf), id)
  limpar();
  home_sair_modal_abrir(); assentar(); assert(home_sair_modal_foco() == 0); capturar(ID("GkdCj"));
  home_sair_modal_fechar();
  limpar(); camadaExtra = camadaErro; assentar(); capturar(ID("PdEOG"));
  limpar(); diarionuvem_pedir_desligar(); modalDaIlha(ID("b2YOZ"), 0);
  limpar(); avisos_teste_queda("O Nuvio parou."); modalDaIlha(ID("f7aEUi"), 0);
  limpar(); farolgostoui_abrir_zerar(); assentar(); assert(farolgostoui_foco() == 1); capturar(ID("TJe9w"));
  farolgostoui_fechar();
  limpar();
  snprintf(cur.id, sizeof cur.id, "g1"); snprintf(cur.pergunta, sizeof cur.pergunta, "Qual gênero merece mais indicações?");
  cur.n = 3; mostrarConvite(0); modalDaIlha(ID("bmJgC"), 1);
  limpar(); nPend = 0; pedidosDeAmizade(); modalDaIlha(ID("FNpd5"), 0);
  limpar();
  { JuntosConvite c = {0};
    snprintf(c.id, sizeof c.id, "c1"); snprintf(c.titulo, sizeof c.titulo, "Arrival");
    snprintf(c.deNome, sizeof c.deNome, "Sam"); snprintf(c.poster, sizeof c.poster, "%s", posterA);
    juntosui_convite(&c); modalDaIlha(ID("EF7JT"), 0); }
  limpar(); traktAvisado = 0; trakt(); modalDaIlha(ID("ii1aC"), 0);
  limpar();
  { // I01: extplayer.c so existe no Android; os campos sao os que ele preenche.
    IlhaModal m = {0}; IlhaAvisoEx e = {0};
    snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Onde reproduzir?"));
    snprintf(m.texto, sizeof m.texto, i18n("%s abre no player do Nuvio ou em outro app desta TV."), "MobLand T2:E2");
    m.cabecalho = 1; m.tipo = ILHA_ACENTO; m.nBotoes = 2;
    snprintf(m.botao[0], sizeof m.botao[0], "%s", i18n("Player do Nuvio"));
    snprintf(m.botao[1], sizeof m.botao[1], "%s", i18n("Outro app"));
    e.chave = "extplayer:onde"; e.tipo = ILHA_ACENTO; e.icone = "aj_monitor-play"; e.texto = m.titulo;
    e.ms = 60000u; e.modal = &m; e.abrir = 1;
    ilha_avisar_ex(&e); modalDaIlha(ID("a0z1Rl"), 0); }
  limpar();
  { // I02: ilhasalvar_perguntar com o Trakt ligado (sem conta no harness).
    IlhaModal m = {0}; IlhaAvisoEx e = {0};
    const char *n[4] = {"Salvos", "Lista do Trakt", "Ambos", "Agora não"}, *ic[3] = {"aj_bookmark", "aj_list", "aj_copy"};
    const char *d[3] = {"Nesta TV, no painel Salvos", "Sincronizada com sua conta Trakt", "Salvos e Trakt ao mesmo tempo"};
    snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Onde o + salva?"));
    snprintf(m.texto, sizeof m.texto, "%s", i18n("Escolha onde o botão + adiciona um título. Você pode mudar depois em Ajustes › Listas."));
    m.tipo = ILHA_ACENTO; m.opcoes = 3; m.nBotoes = 4; m.focoInicial = 3;
    for (int i = 0; i < 4; i++) snprintf(m.botao[i], sizeof m.botao[i], "%s", i18n(n[i]));
    for (int i = 0; i < 3; i++) { snprintf(m.botaoIcone[i], 32, "%s", ic[i]); snprintf(m.opcaoNota[i], 96, "%s", i18n(d[i])); }
    e.chave = "salvar:onde"; e.tipo = ILHA_ACENTO; e.icone = "aj_bookmark"; e.texto = m.titulo; e.ms = 60000u; e.modal = &m; e.abrir = 1;
    ilha_avisar_ex(&e); modalDaIlha(ID("opXol"), 3);
    teclar(SDLK_LEFT); assert(ilha_modal_teste_foco() == 3);
    teclar(SDLK_UP); teclar(SDLK_UP); assert(ilha_modal_teste_foco() == 1);
    assentar(); capturar(ID("opXol-linha")); }
  limpar();
  const char *notas = "- A reprodução não trava mais em TVs LG\n- A Home abre mais rápido\n- Legendas mantêm o tamanho após avançar\n";
  atualizacao_teste_f03(0, 0, "", "2.1.4", notas, 0, 1); assentar(); capturar(ID("weRF0"));
  atualizacao_teste_f03(2, 42, "", "2.1.4", notas, 0, 1); assentar(); capturar(ID("F03-U2"));
  atualizacao_teste_f03(3, 0, "", "2.1.4", notas, 1, 1); assentar(); capturar(ID("fCZVR"));
  atualizacao_teste_f03(4, 0, "", "2.1.4", notas, 0, 1); assentar(); capturar(ID("tSZrD"));
  { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE; atualizacao_evento(&e); assentar(); }
  limpar();
  { CatItem it = {0}; snprintf(it.titulo, sizeof it.titulo, "The Martian"); snprintf(it.imdb, sizeof it.imdb, "tt3659388");
    ctx_f06_abrir_teste(&it, "Filme · 1 h 26 min restantes", 1); passo(16); passo(16);
    for (int i = 0; i < 10; i++) passo(40);
    capturar(ID("e9BdPE")); ctx_abrir_sessao(); }
}

int main(int argc, char **argv) {
  assert(argc == 2);
  setvbuf(stdout, NULL, _IOLBF, 0);
  saida = argv[1];
  arte(arrival, "arrival-hero.jpg", "deploy/app/art/19.jpg");
  arte(clara, "dune-part-two-hero.jpg", "deploy/app/art/28.jpg");
  arte(posterA, "arrival-poster.jpg", "deploy/app/art/poster/02.jpg");
  snprintf(fundo, sizeof fundo, "%s", clara);
  const char *dados = getenv("NUVIO_DADOS"); assert(dados);
  dados_iniciar(dados);
  dados_gravar("aparencia-20.txt", "1\n");
  dados_gravar("ajustes.txt", "idioma 0\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\ncollapseSidebar 1\n");
  dados_gravar("perfis.txt", "1\t0\t1\t0\t#7C5CFF\tAna\t\t\t0\n");
  dados_gravar("perfil.txt", "1\n");
  perfis_carregar_ativo();
  ajustes_dir(dados);
  layout_modo_definir(0);
  assert(layout_tv_ativo());
  app_shot_sessao_pronta();
  layout_tela_definir(SHOT_W, SHOT_H);
  shot = fluxo00_shot_iniciar("Modais do Fluxo 09");
  gfx_escala_ui_definir(1.f); gfx_escala_txt_definir(1.f);
  gfx_icones_dir("deploy/app/art");
  assert(gfx_snap_iniciar(SHOT_W, SHOT_H));
  assert(menu_iniciar());
  carregar(clara); carregar(arrival); carregar(posterA);
  ajustes_definir_envio_auto(0);   // so desligado a ilha pergunta da queda
  ajustes_definir_vidro(1); cenas("");
  ajustes_definir_vidro(0); cenas("-solido");
  fluxo00_shot_fechar(shot);
  puts("fluxo09_modais_shot: ok");
  return 0;
}
