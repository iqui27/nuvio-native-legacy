// CELULAR DE VISITA (digitarcel.h + celbotao.c), na Busca e, com -DSPOT, no Spotlight:
// dois ou tres botoes na ilha, setas nas duas linhas, token novo e so em memoria, o
// endereco da casa intocado, um envio, expiracao e o texto no campo. O servidor e o
// de verdade, em 127.0.0.1; o companion e de mentira. A folha "Conectar celular"
// (celular_visita_folha.c) vem no fim. Com um argumento, grava as capturas <arg>-*.bmp.
#include "celbotao.h"
#include "celular.h"
#include "companion.h"
#include "companionui.h"
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "idiomacod.h"
#include "gfx.h"
#include "ilha.h"
#include "ponteiro.h"
#include "text.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
static int celular = 1, cancelados, chamados;
int t_celdig(void) { return celular; }
extern CompPareamentoInfo t_par;
extern int t_par_cancelados;
int t_folha_col(void);
int t_folha_botoes(GfxRect *r, int max);
void t_folha_ponteiro(int b, int ok);
static int t_disp(CompDispositivo *d, int max) {
  (void)max;
  memset(d, 0, sizeof *d); strcpy(d->nome, "Pixel 8"); strcpy(d->celId, "p"); d->online = 1;
  return 1;
}
static int t_chamar(const char *id, const char *m) {
  (void)id;
  if (!strcmp(m, "cancelado")) cancelados++; else chamados++;
  return 1;
}
#define companion_dispositivos t_disp
#define companion_conectado_n() 1
#define companion_disponivel() 1
#define companion_chamar_celular t_chamar
#define celb_digitar_disponivel t_celdig
#ifdef SPOT
#include "../src/spotlight.c"
#define ATUALIZAR(dt, t) spot_atualizar(dt, t)
#define DESENHAR(t) spot_desenhar(t, 0)
#define EVENTO spot_evento
#define ABRIR() (spot_fechar(), spot_abrir(0))
#define SAIR() spot_fechar()
#define FOCAR() (painel = P_CEL)
#define DONO CELB_SPOT
#define TITULO "Buscar"
#define NOME "spot"
#else
#include "../src/busca.c"
#define ATUALIZAR(dt, t) busca_atualizar(dt, t)
#define DESENHAR(t) busca_desenhar(t)
#define EVENTO busca_evento
#define ABRIR() busca_iniciar()
#define SAIR() celb_fechar_dono(CELB_BUSCA)
#define FOCAR() (painel = 0, campoFoco = 3)
#define DONO CELB_BUSCA
#define TITULO "Buscar filmes e séries"
#define NOME "busca"
#endif

static SDL_Window *janela;
static const char *saida;
static void quadro(void) {
  SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(12); gfx_novo_quadro(); anim_dt_quadro = 1 / 60.f;
  ATUALIZAR(1 / 60.f, SDL_GetTicks());
  companionui_atualizar(1 / 60.f, SDL_GetTicks());
  celb_atualizar(1 / 60.f);
  glClearColor(.12f, .10f, .16f, 1); glClear(GL_COLOR_BUFFER_BIT);
  DESENHAR(SDL_GetTicks());
  ilha_relogio_visivel(1); ilha_desenhar(SDL_GetTicks());
  ponteiro_quadro(SDL_GetTicks());
  companionui_desenhar(SDL_GetTicks());
  celb_desenhar();
  ponteiro_desenhar();
  SDL_GL_SwapWindow(janela);
}
// Cada quadro vale no maximo 50 ms do prazo: um quadro lento (texturas, fontes; 1 a 2 s
// numa maquina carregada) nao come a espera e a ilha chega a ser desenhada.
static void espera(Uint32 ms) {
  Uint32 feito = 0; int n = (int)(ms * 60 / 1000);
  while (feito < ms || n > 0) {
    Uint32 t = SDL_GetTicks(), d;
    quadro(); n--; SDL_Delay(4);
    d = SDL_GetTicks() - t; feito += d < 50 ? d : 50;
  }
}
static void foto(const char *n) {
  char arq[600]; unsigned char *p; SDL_Surface *s;
  if (!saida) return;
  p = malloc(1920 * 1080 * 4); glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, p);
  s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_RGBA32);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, p + (1079 - y) * 7680, 7680);
  snprintf(arq, sizeof arq, "%s-" NOME "-%s.bmp", saida, n); SDL_SaveBMP(s, arq); SDL_FreeSurface(s); free(p);
}
// Cartao, folha de conectar e ilha aberta leem a tecla antes da tela, como no app.
static void entregar(const SDL_Event *e) {
  if (celb_evento(e)) return;
  if (companionui_aberta()) { companionui_evento(e); return; }
  if (!ilha_evento(e)) EVENTO(e);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  entregar(&e);
  quadro();
  e.type = SDL_KEYUP;
  entregar(&e);
  quadro();
}
// Um pedido HTTP em 127.0.0.1; devolve o codigo (0 = ninguem escutando).
static int http(const char *url, const char *corpo) {
  char req[512], res[64] = "";
  const char *tok = strrchr(url, '/');
  int porta = atoi(strrchr(url, ':') + 1), s = socket(AF_INET, SOCK_STREAM, 0), cod = 0, n;
  struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons((unsigned short)porta) };
  assert(tok && s >= 0);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  // Vencido, o socket so fecha com o cartao: conecta e ninguem atende.
  { struct timeval t = { 5, 0 }; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t); }
  if (!connect(s, (struct sockaddr *)&a, sizeof a)) {
    if (corpo) n = snprintf(req, sizeof req, "POST %s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: %zu\r\n\r\n%s", tok, porta, strlen(corpo), corpo);
    else n = snprintf(req, sizeof req, "GET %s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\n\r\n", tok, porta);
    if (send(s, req, (size_t)n, 0) == n && recv(s, res, sizeof res - 1, 0) > 0) sscanf(res, "HTTP/1.1 %d", &cod);
  }
  close(s);
  return cod;
}
static void endereco(char *dst, size_t n) { snprintf(dst, n, "%s", celular_url()); assert(dst[0]); }
static const char *fim(const char *url) { return strrchr(url, '/') + 1; }
static void abrirIlha(void) {
  digitarcel_avisar(); espera(700);
  assert(ilha_aviso_abrir()); espera(1500);
  assert(ilha_modal_aberto() && ilha_modal_teste_foco() == 0);
}
static char *casaNoDisco(void) { return dados_ler("celular_lan_token.txt"); }
#ifdef SPOT
#define ONDE "Spotlight"
#else
#define ONDE "Buscar"
#endif
static void abrirFolha(void) {
  companionui_abrir_digitar(i18n(ONDE)); espera(1700);
  assert(companionui_aberta() && t_par.estado == COMP_PAR_PRONTO && t_folha_col() == 0);
}
static int noBotao(int col) { return t_folha_col() == col; }
// A folha "Conectar celular" (sem celular pareado): o terceiro botao.
static void folha(void) {
  GfxRect r[4];
  char url[96], chave[96];
  int antes;
  ponteiro_iniciar(); ponteiro_teste_toque(1);
  ABRIR(); espera(600);
  (void)chave;

  // sem como digitar pelo celular: a folha de sempre, dois botoes e sem volta
  celular = 0; abrirFolha();
  assert(t_folha_botoes(r, 4) == 2);
  tecla(SDLK_RIGHT); assert(noBotao(1)); tecla(SDLK_RIGHT); assert(noBotao(1));
  tecla(SDLK_LEFT); assert(noBotao(0)); tecla(SDLK_LEFT); assert(noBotao(0));
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); espera(800);
  assert(!companionui_aberta() && !companionui_digitar_visita() && !celb_aberto());

  // tres botoes: Gerar, visita, Voltar
  celular = 1; abrirFolha();
  assert(t_folha_botoes(r, 4) == 3 && r[0].x < r[1].x && r[1].x < r[2].x);
  espera(400); foto("folha-gerar");
  tecla(SDLK_RIGHT); assert(noBotao(1)); espera(400); foto("folha-visita");
  tecla(SDLK_RIGHT); assert(noBotao(2)); espera(400); foto("folha-voltar");
  tecla(SDLK_RIGHT); assert(noBotao(2));
  tecla(SDLK_LEFT); assert(noBotao(1)); tecla(SDLK_LEFT); assert(noBotao(0)); tecla(SDLK_LEFT); assert(noBotao(0));
  t_folha_ponteiro(2, 0); assert(noBotao(2));
  t_folha_ponteiro(1, 0); assert(noBotao(1));
  t_folha_ponteiro(0, 0); assert(noBotao(0));
  // o botao fica nos outros estados
  { static const CompParEstado est[] = { COMP_PAR_CRIANDO, COMP_PAR_EXPIRADO, COMP_PAR_RECUSADO, COMP_PAR_BLOQUEADO, COMP_PAR_ERRO };
    static const char *nome[] = { "folha-criando", "folha-venceu", "folha-recusado", "folha-bloqueado", "folha-erro" };
    for (int i = 0; i < 5; i++) {
      t_par.estado = est[i]; espera(500);
      assert(t_folha_botoes(r, 4) == 3 && noBotao(0));
      tecla(SDLK_RIGHT); espera(400); assert(noBotao(1)); foto(nome[i]);
      tecla(SDLK_LEFT);
    } }
  // o codigo chega sozinho: o foco fica na visita, e o OK nao vira "Gerar um novo codigo"
  t_par.estado = COMP_PAR_CRIANDO; espera(300);
  tecla(SDLK_RIGHT); t_par.estado = COMP_PAR_PRONTO; espera(300); assert(noBotao(1));
  t_par.estado = COMP_PAR_EXPIRADO; espera(300); assert(noBotao(1));
  // da folha de permissao, que tem outros botoes, volta para o primeiro
  t_par.estado = COMP_PAR_PENDENTE; espera(600); tecla(SDLK_RIGHT);
  t_par.estado = COMP_PAR_PRONTO; espera(600); assert(noBotao(0));
  // Voltar (agora o terceiro) so fecha
  antes = t_par_cancelados;
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); espera(800);
  assert(!companionui_aberta() && t_par_cancelados == antes + 1 && !companionui_digitar_visita() && !celb_aberto());

  // a visita: fecha a folha, encerra o pareamento e abre o QR para quem abriu a folha
  abrirFolha(); antes = t_par_cancelados;
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  assert(t_par_cancelados == antes + 1);
  assert(companionui_digitar_visita() && !companionui_digitar_visita());
  digitarcel_visita(DONO, TITULO); espera(1200);   // o que o app.c faz com o aviso
  assert(!companionui_aberta() && celb_dono() == DONO); endereco(url, sizeof url); assert(http(url, NULL) == 200);
  foto("folha-qr");
  tecla(SDLK_ESCAPE); assert(!celb_aberto()); espera(400);
  // o clique do ponteiro faz o mesmo
  abrirFolha(); t_folha_ponteiro(1, 1); espera(800);
  assert(!companionui_aberta() && companionui_digitar_visita());

#ifndef SPOT   // a folha e a mesma nas duas telas: medir uma vez basta
  // a linha cabe ate o desenho do celular (folha.x + 1000 = 1220) em todos os idiomas
  { float pior = 0; int pidi = 0, fora = 0;
    for (int k = 0; k < IDIOMA_N; k++) {
      ajustes_idioma_passo(1); abrirFolha();
      tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); espera(600);
      assert(t_folha_botoes(r, 4) == 3);
      { float fim = r[2].x + r[2].w;
        if (fim > pior) { pior = fim; pidi = ajustes_idioma(); }
        if (fim > 1220.0f) { printf("NAO CABE idioma %d (%s): %.0f\n", ajustes_idioma(), ajustes_idioma_nome(), fim); fora++; } }
      if (ajustes_idioma() == IDIOMA_DE) foto("folha-de");
      if (ajustes_idioma() == IDIOMA_RU) foto("folha-ru");
      companionui_fechar_imediato();
    }
    printf("linha mais larga: idioma %d, fim em %.0f de 1220\n", pidi, pior);
    assert(!fora); }
#endif
}

// O miolo do cartao, sozinho sobre fundo branco e sobre fundo preto: a maior diferenca
// entre os dois nas margens (sem texto nem QR) diz quanto do que esta atras aparece.
static int vazado(void) {
  GfxRect c = celb_cartao_rect();
  float e = gfx_escala_ui();
  unsigned char px[2][3][4];
  int pior = 0;
  assert(c.w > 0);
  for (int f = 0; f < 2; f++) {
    float v = f ? 0.0f : 1.0f;
    gfx_vidro_sujar(); gfx_novo_quadro();
    glClearColor(v, v, v, 1); glClear(GL_COLOR_BUFFER_BIT);
    celb_desenhar();
    for (int i = 0; i < 3; i++)
      glReadPixels((int)((c.x + 16.0f) * e), 1079 - (int)((c.y + c.h * (0.35f + 0.25f * i)) * e),
                   1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px[f][i]);
  }
  for (int i = 0; i < 3; i++)
    for (int k = 0; k < 3; k++) { int d = abs(px[0][i][k] - px[1][i][k]); if (d > pior) pior = d; }
  return pior;
}
// Sem desfoque (fosco desligado, efeitos minimos, qualidade sem frost) a placa e solida;
// com desfoque continua vidro. Roda por ultimo: os ajustes de teste nao voltam.
static void vidro(void) {
  static const struct { const char *nome, *fosco, *qual; int minimos, desfoca; } m[] = {
    { "desfoque", "1", "2", 0, 1 }, { "solido-fosco", "0", "2", 0, 0 },
    { "solido-minimos", "1", "2", 1, 0 }, { "solido-desempenho", "1", "1", 0, 0 } };
  // o teste de largura da folha deixa outro idioma: as capturas sao em portugues
  for (int k = 0; k < IDIOMA_N && ajustes_idioma() != IDIOMA_PT; k++) ajustes_idioma_passo(1);
  ABRIR(); espera(600);
  digitarcel_visita(DONO, TITULO); assert(celb_aberto());
  FOCAR(); espera(900);
  for (int i = 0; i < 4; i++) {
    int d;
    setenv("NUVIO_SHOT_VIDRO_FOSCO", m[i].fosco, 1); setenv("NUVIO_SHOT_VIDRO_QUAL", m[i].qual, 1);
    ajustes_teste_vidro_env(); gfx_definir_efeitos_minimos(m[i].minimos);
    gfx_vidro_sujar(); espera(500); foto(m[i].nome);
    assert(gfx_vidro_fosco_efetivo() == m[i].desfoca);
    d = vazado();
    printf("%s: diferenca no miolo do cartao %d\n", m[i].nome, d);
    assert(m[i].desfoca ? d > 6 : d <= 4);
  }
  gfx_definir_efeitos_minimos(0);
  celb_fechar(); SAIR(); espera(400);
}

int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  char casa[96], v1[96], v2[96], v3[96], chave[96], *disco;
  saida = argc > 1 ? argv[1] : NULL;
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  janela = SDL_CreateWindow("visita", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL); assert(janela && SDL_GL_CreateContext(janela));
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(96); gfx_icones_dir("deploy/app/art");
  dados_iniciar(getenv("NUVIO_DADOS"));
  assert(dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\n")); ajustes_iniciar(); ajustes_dir(dados_dir());
  if (getenv("NUVIO_SHOT_SOLIDO")) ajustes_definir_vidro(0);
  cat_carregar("deploy/app/art");
  { CatFileira fl[1]; memset(fl, 0, sizeof fl); snprintf(fl[0].titulo, sizeof fl[0].titulo, "Populares");
    snprintf(fl[0].tipo, sizeof fl[0].tipo, "movie"); fl[0].n = cat_n() < 12 ? cat_n() : 12; cat_republicar_fileiras(fl, 1); }
  ajustes_definir_busca_celular(2);   // o teclado da TV, como na tela aprovada
  ABRIR(); espera(900);

  // sem como digitar pelo celular: dois botoes, uma linha
  celular = 0; abrirIlha();
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); assert(ilha_modal_teste_foco() == 1);
  tecla(SDLK_DOWN); assert(ilha_modal_teste_foco() == 1);
  tecla(SDLK_ESCAPE); espera(1200); assert(!ilha_modal_aberto()); ilha_retirar(DIGITARCEL_AVISO); espera(600);

  // tres botoes: dois em cima e a visita na linha de baixo
  celular = 1; FOCAR(); espera(300); tecla(SDLK_RETURN); assert(chamados == 1); espera(700);
  assert(ilha_aviso_abrir()); espera(1500);
  tecla(SDLK_DOWN); assert(ilha_modal_teste_foco() == 2);
  tecla(SDLK_UP); assert(ilha_modal_teste_foco() == 0);
  tecla(SDLK_RIGHT); assert(ilha_modal_teste_foco() == 1);
  tecla(SDLK_RIGHT); assert(ilha_modal_teste_foco() == 2);
  tecla(SDLK_RIGHT); assert(ilha_modal_teste_foco() == 2);
  tecla(SDLK_LEFT); assert(ilha_modal_teste_foco() == 1);
  tecla(SDLK_DOWN); assert(ilha_modal_teste_foco() == 2);
  espera(600); foto("ilha");
  tecla(SDLK_RETURN); assert(ilha_aviso_pediu(chave, sizeof chave) == 3 && !strcmp(chave, DIGITARCEL_AVISO));

  // a casa abre uma vez: o token dela fica no disco
  assert(celb_abrir(DONO, TITULO)); endereco(casa, sizeof casa);
  disco = casaNoDisco(); assert(disco && !strcmp(disco, fim(casa))); free(disco);
  celb_fechar();

  // a visita: encerra o chamado, nao mexe no campo e tem endereco proprio
  campoDefinir("abc", 1
#ifdef SPOT
               , 0
#endif
  );
  digitarcel_visita(DONO, TITULO); espera(900);
  assert(celb_dono() == DONO && cancelados == 1 && !strcmp(consulta, "abc"));
  endereco(v1, sizeof v1); assert(strcmp(fim(v1), fim(casa)));
  disco = casaNoDisco(); assert(disco && !strcmp(disco, fim(casa))); free(disco);
  assert(http(v1, NULL) == 200 && http(casa, NULL) == 404);
  FOCAR(); espera(300); foto("qr");
  tecla(SDLK_ESCAPE); assert(!celb_aberto() && !http(v1, NULL));

  // de novo: outro token, e o endereco anterior nao serve
  digitarcel_visita(DONO, TITULO); endereco(v2, sizeof v2);
  assert(strcmp(fim(v2), fim(v1)) && strcmp(fim(v2), fim(casa)));
  assert(http(v2, NULL) == 200 && http(v1, NULL) == 404);
  // um envio: o texto cai no campo, o cartao fecha e o servidor sai
  assert(http(v2, "t=duna") == 200); espera(600);
  assert(!strcmp(consulta, "duna") && !celb_aberto() && !http(v2, "t=outra") && !strcmp(consulta, "duna"));

  // outro campo que sobe o servidor direto nao herda o token da visita
  assert(celular_abrir_digitar("x")); endereco(v3, sizeof v3); assert(strcmp(fim(v3), fim(v2))); celular_fechar();

  // o favorito da casa continua o mesmo
  ABRIR(); espera(600);
  assert(celb_abrir(DONO, TITULO)); endereco(v3, sizeof v3); assert(!strcmp(fim(v3), fim(casa))); celb_fechar();

  // expira; OK gera outro, ainda de visita; sair da tela encerra
  celular_teste_validade_s(1);
  digitarcel_visita(DONO, TITULO); endereco(v1, sizeof v1); espera(2300);
  assert(celular_estado() == CEL_EXPIROU && !http(v1, NULL));
  celular_teste_validade_s(0);
  tecla(SDLK_RETURN); espera(100); endereco(v2, sizeof v2);
  assert(strcmp(fim(v2), fim(v1)) && strcmp(fim(v2), fim(casa)));
  SAIR(); assert(!celb_aberto() && !http(v2, NULL));

  // sem a casa no disco, a visita nao a cria
  dados_apagar("celular_lan_token.txt");
  ABRIR(); espera(300);
  digitarcel_visita(DONO, TITULO); assert(celb_aberto()); assert(!casaNoDisco()); celb_fechar();
  celb_fechar(); SAIR(); espera(600);
  folha();
  vidro();
  puts("PASS celular_visita " NOME); return 0;
}
