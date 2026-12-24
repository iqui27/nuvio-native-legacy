// #495: executa os corpos reais de app/ilha e os pedidos de cada pagina.
// SDL e os servicos de conta/camada/desenho sao fronteiras tipadas em memoria;
// nao simula uma TV nem promete testar rede, GL ou o ciclo de login completo.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int32_t SDL_Keycode;
typedef uint32_t Uint32;
typedef uint64_t NvPerfilSessao;
enum { SDL_KEYDOWN=1, SDL_KEYUP, SDL_MOUSEBUTTONDOWN, SDL_MOUSEWHEEL, SDL_FINGERDOWN, SDL_WINDOWEVENT, SDL_APP_WILLENTERBACKGROUND, SDL_APP_DIDENTERBACKGROUND };
enum { SDL_WINDOWEVENT_FOCUS_LOST=30, SDL_WINDOWEVENT_HIDDEN, SDL_WINDOWEVENT_MINIMIZED };
enum { SDLK_RETURN=10, SDLK_KP_ENTER, SDLK_SPACE, SDLK_UP, SDLK_DOWN,
       SDLK_LEFT, SDLK_RIGHT, SDLK_ESCAPE, SDLK_AC_BACK, SDLK_BACKSPACE,
       SDLK_DELETE, SDLK_s, SDLK_F9, SDLK_PAGEUP };
enum { SDL_SCANCODE_UNKNOWN=0, NV_SCANCODE_BLUE=70, NV_SCANCODE_BACK, NV_SCANCODE_CH_UP };
typedef struct { int type; struct { int repeat; struct { SDL_Keycode sym; int scancode; } keysym; } key; struct { int event; } window; } SDL_Event;
#define SDL_zero(x) memset(&(x), 0, sizeof(x))
#include "../src/catalogo.h"
typedef struct { float x,y,w,h; } GfxRect;
#include "relogio_tela.inc"
#include "relogio_ok.inc"
#include "../src/nv_tokens.h"
#include "../src/anim.h"
#define GFX_TOK_RGB(c) ((c >> 24) & 255u)/255.f, ((c >> 16) & 255u)/255.f, ((c >> 8) & 255u)/255.f

// Cada booleano e uma fronteira independente: nenhuma regra de elegibilidade
// e reimplementada aqui; relogioCabe/FocoPermitido reais a combinam.
#define GETTERS(X) \
 X(ajustes_relogio_ligado) X(login_concluido) X(perfilsel_concluido) \
 X(player_aberto) X(player_mini_ativo) X(menu_aberto) X(spainel_aberto) \
 X(central_aberta) X(ilha_modal_aberto) X(registro_aberto) X(registro_envio_aberto) \
 X(estatvivo_aberto) X(spot_aberto) X(teclado_aberto) X(celb_aberto) X(avisos_aberto) \
 X(ctx_aberto) X(ctx_sob_relogio) X(faixas_aberta) X(episodios_aberto) X(stream_folha_aberta) \
 X(guia_overlay_aberta) X(detail_aberto) X(detail_relogio_navegavel) \
 X(ajustes_relogio_navegavel) X(busca_relogio_navegavel) X(agendaui_menu_aberto) \
 X(vertudo_aberta) X(ajustes_relogio_cabe) X(detail_relogio_oculto) \
 X(sintro_aberto) X(novidades_aberto) X(novidades11_aberto) X(novidades12_aberto) \
 X(novidades13_aberto) X(novidades131_aberto) X(novidades132_aberto) \
 X(novidades133_aberto) X(novidades134_aberto) X(novidades139_aberto) \
 X(novidades1312_aberto) X(novidades142_aberto) X(novidades148_aberto) \
 X(novidades170_aberto) X(novidades180_aberto) X(novidades20_aberto) \
 X(novidades201_aberto) X(novidades202_aberto) X(novcartao_aberto) \
 X(telemetria_aberto) X(recintro_aberto) X(atualizacao_aberta) X(agendaviso_aberto) \
 X(avisos_cartao_aberto) X(glem_cartao_aberto) X(recenviar_aberto) X(pessoas_aberto) \
 X(recomenda_aberta) X(pipintro_aberto) X(diagnostico_intro_aberto) \
 X(menu_relogio_cabe) X(layout_tv_ativo) X(layout_desktop_ativo) X(spainel_visivel) \
 X(salaui_aberta) X(companionui_busca_folha) X(companionui_aberta) X(grupoui_aberta) \
 X(travaui_aberta) X(travaui_transicao_ativa) X(travaui_cobre_ilha) X(juntosui_cobre_ilha) X(diarioui_cobre_ilha) \
 X(farolvozui_ativo) X(farolconsentui_visivel) X(farolenvioui_ativo) X(resolver_aberto) \
 X(ilha_ok_aviso) X(abrirSenseDaIlha) X(senseui_ilha_desfazer) X(senseui_aberto) \
 X(companionui_mostra_relogio) X(juntosui_codigo_tela) X(spainel_mostra_relogio) \
 X(salaui_mostra_relogio) X(perfil_travas_abertas) X(farolgostoui_aberto) X(novidades20_visivel)
#define DECLARE_GET(name) static int state_##name; static int name(void) { return state_##name; }
GETTERS(DECLARE_GET)
static Tela tela;
static int homePronta, mobile, detailIdx, pedidos[14];
static NvPerfilSessao sessao;
static CatItem item;
static NvPerfilSessao nv_perfil_sessao_ler(void) { return sessao; }
static int detail_indice(void) { return detailIdx; }
const CatItem *cat_item(int i) { return i == detailIdx ? &item : NULL; }
#ifdef NV_TOUCH_UI
static int layout_modo_mobile(void) { return mobile; }
#endif
static float bibVeu;
static float biblioteca_veu(void) { return bibVeu; }
static int relogioQuer, relogioFocado;
static float modalT, corpoT, relogioFocoA = 1.0f;
static int anelN;
static GfxRect anelRect;
static void gfx_anel_fora(GfxRect r, float raio, float folga, float esp,
                          float cr, float cg, float cb, float alpha) {
  (void)raio; (void)folga; (void)esp; (void)cr; (void)cg; (void)cb; (void)alpha;
  anelN++; anelRect = r;
}
// O foco e a placa; o aro so existe com "Contorno do vidro" (docs/ui-direto/MOVIMENTO.md).
#define GFX_TOK_A(c) ((c & 255u)/255.f)
static int placaN, contorno = 1;
static int ajustes_vidro_contorno(void) { return contorno; }
static void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float alpha) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)alpha;
  placaN++;
}
static int mnAppPronto(void) { return login_concluido() && perfilsel_concluido(); }
enum { OK_AVISO = 1, ILHA_OK_CONSUMIDO = 0, ILHA_OK_CENTRAL, ILHA_OK_SALVOS };
static struct { int alvo; } okPilula;
static void ilha_ok_cancelar(void) { okPilula.alvo = 0; }
static void ilha_ok_armar(void) { okPilula.alvo = 2; }
static int ilha_ok_soltar(void) {
  int armado = okPilula.alvo;
  ilha_ok_cancelar();
  return armado ? ILHA_OK_SALVOS : ILHA_OK_CONSUMIDO;
}
static int senseui_ilha_estado(char *s, size_t n) { (void)s; (void)n; return 0; }
#include "relogio_ilha.inc"

// Os despachos conservam o caminho real de CH+; aqui so seus donos externos
// informam quem consumiu e registram se Salvos foi acionado.
static int ilhaConsome, avisoConsome, ilhaN, avisoN, salvosN, modalPedido;
static int cartao, atividade, retangulo, salvosOrigem, modalPode;
static Uint32 ticks;
static Uint32 SDL_GetTicks(void) { return ticks; }
static int ilha_cartao_na_tela(void) { return cartao; }
static int ilha_atividade_expansivel(void) { return atividade; }
static int ilha_modal_abrir(void) {
  modalPedido++;
  if (modalPode) state_ilha_modal_aberto=1;
  return modalPode;
}
static int ilha_rect(float *x,float *y,float *w,float *h) {
  *x=100; *y=20; *w=140; *h=52; return retangulo;
}
static void spainel_fechar(void) { state_spainel_aberto=0; }
static void spainel_abrir(void) { state_spainel_aberto=1; salvosN++; }
static void spainel_abrir_de(float x,float y,float w,float h) {
  (void)x; (void)y; (void)w; (void)h; salvosOrigem++; spainel_abrir();
}
#include "relogio_salvos.inc"
static int ilha_evento(const SDL_Event *e) {
  if (e->type != SDL_KEYDOWN || e->key.keysym.scancode != NV_SCANCODE_BLUE || e->key.repeat) abort();
  ilhaN++; return ilhaConsome;
}
static int avisos_evento(const SDL_Event *e) {
  if (e->type != SDL_KEYDOWN || e->key.keysym.scancode != NV_SCANCODE_BLUE) abort();
  avisoN++; return avisoConsome;
}
#include "relogio_pedidos.inc"
#include "relogio_app.inc"
#include "relogio_social.inc"

static int checks;
#define CHECK(test, nome) do { if (!(test)) { fprintf(stderr,"FAIL: %s (linha %d)\n",nome,__LINE__); exit(1); } checks++; printf("ok: %s\n",nome); } while (0)
static SDL_Event tecla(int tipo, SDL_Keycode k, int sc, int repeat) {
  SDL_Event e; SDL_zero(e); e.type=tipo; e.key.keysym.sym=k; e.key.keysym.scancode=sc; e.key.repeat=repeat; return e;
}
static int enviar(int tipo, SDL_Keycode k, int sc, int repeat) {
  SDL_Event e=tecla(tipo,k,sc,repeat); return relogioFocoEvento(&e);
}
static void limpar(void) {
#define CLEAR_GET(name) state_##name=0;
  GETTERS(CLEAR_GET)
  memset(&relogioFoco,0,sizeof relogioFoco); memset(pedidos,0,sizeof pedidos);
  state_ajustes_relogio_ligado=state_login_concluido=state_perfilsel_concluido=1;
  state_detail_relogio_navegavel=state_ajustes_relogio_navegavel=state_busca_relogio_navegavel=1;
  state_ajustes_relogio_cabe=1; state_menu_relogio_cabe=1;
  tela=TELA_HOME; homePronta=1; sessao=1; mobile=detailIdx=0;
  snprintf(item.imdb,sizeof item.imdb,"tt1"); snprintf(item.tipo,sizeof item.tipo,"movie");
  ilhaConsome=avisoConsome=ilhaN=avisoN=salvosN=modalPedido=0;
  cartao=atividade=salvosOrigem=0; retangulo=modalPode=1; ticks+=1000;
  relogioQuer=1; relogioFocado=0; modalT=corpoT=0; anelN=0;
}
static void focar(void) { if (!relogioFocoPedir(1)) abort(); }

int main(void) {
  limpar(); focar();
  CHECK(ilha_relogio_focado(),"topo concede foco sem acionar a ilha");
  for(int i=0;i<4;i++) enviar(SDL_KEYDOWN,SDLK_UP,0,i&1);
  enviar(SDL_KEYUP,SDLK_UP,0,0);
  CHECK(!ilhaN && !salvosN && relogioFoco.ativo,"Cima repetido nunca abre nem confirma");
  enviar(SDL_KEYDOWN,SDLK_RETURN,0,0); enviar(SDL_KEYDOWN,SDLK_RETURN,0,0); enviar(SDL_KEYDOWN,SDLK_RETURN,0,1);
  CHECK(!ilhaN && relogioFoco.okArmado,"OK segurado aguarda soltura inclusive repeat zero");
  enviar(SDL_KEYUP,SDLK_KP_ENTER,0,0);
  CHECK(!ilhaN && relogioFoco.okArmado,"soltura de outro OK nao confirma");
  enviar(SDL_KEYUP,SDLK_RETURN,0,0);
  CHECK(ilhaN==1 && avisoN==1 && salvosN==1 && salvosOrigem==1 && !modalPedido && !relogioFoco.ativo,"OK solto usa caminho curto CH+ uma vez");
  CHECK(!enviar(SDL_KEYUP,SDLK_RETURN,0,0) && salvosN==1,"soltura duplicada nao reabre");

  limpar(); cartao=1; focar();
  enviar(SDL_KEYDOWN,SDLK_RETURN,0,0);
  CHECK(!modalPedido && !state_ilha_modal_aberto,"cartao retido aguarda OK solto sem executar Retomar");
  enviar(SDL_KEYUP,SDLK_RETURN,0,0);
  CHECK(modalPedido==1 && state_ilha_modal_aberto && !salvosN,"cartao retido abre o modal existente, sem reproduzir");
  limpar(); atividade=1; focar();
  enviar(SDL_KEYDOWN,SDLK_RETURN,0,0); enviar(SDL_KEYUP,SDLK_RETURN,0,0);
  CHECK(modalPedido==1 && !salvosN,"atividade expansivel usa o mesmo modal de CH+");
  limpar(); cartao=1; modalPode=0; retangulo=0; focar();
  enviar(SDL_KEYDOWN,SDLK_RETURN,0,0); enviar(SDL_KEYUP,SDLK_RETURN,0,0);
  CHECK(modalPedido==1 && salvosN==1 && !salvosOrigem,"cartao indisponivel preserva fallback Salvos sem geometria antiga");

  limpar(); focar(); ilhaConsome=1;
  enviar(SDL_KEYDOWN,SDLK_SPACE,0,0); enviar(SDL_KEYUP,SDLK_SPACE,0,0);
  CHECK(ilhaN==1 && !avisoN && !salvosN,"Espaco respeita aviso/enquete da ilha antes de Salvos");
  limpar(); focar(); avisoConsome=1;
  enviar(SDL_KEYDOWN,SDLK_KP_ENTER,0,0); enviar(SDL_KEYUP,SDLK_KP_ENTER,0,0);
  CHECK(ilhaN==1 && avisoN==1 && !salvosN,"central de avisos conserva prioridade");
  limpar(); focar();
  enviar(SDL_KEYDOWN,SDLK_RETURN,0,0); state_ilha_modal_aberto=1;
  CHECK(enviar(SDL_KEYDOWN,SDLK_RETURN,0,0),"novo modal nao recebe repeticao do OK armado");
  CHECK(enviar(SDL_KEYUP,SDLK_RETURN,0,0) && !salvosN && !relogioFoco.okArmado,"novo modal nao recebe soltura nem ativacao tardia");
  const int janelas[]={SDL_WINDOWEVENT_FOCUS_LOST,SDL_WINDOWEVENT_HIDDEN,SDL_WINDOWEVENT_MINIMIZED};
  for (unsigned i=0;i<sizeof janelas/sizeof janelas[0];i++) {
    limpar(); focar(); enviar(SDL_KEYDOWN,SDLK_RETURN,0,0);
    SDL_Event janela; SDL_zero(janela); janela.type=SDL_WINDOWEVENT; janela.window.event=janelas[i];
    CHECK(relogioFocoEvento(&janela) && !relogioFoco.ativo && !ilha_relogio_focado(),"perder foco/ocultar janela cancela selecao do relogio");
    CHECK(enviar(SDL_KEYUP,SDLK_RETURN,0,0) && !ilhaN && !salvosN,"soltura apos restaurar janela e consumida sem abrir ilha");
  }
  limpar(); focar(); enviar(SDL_KEYDOWN,SDLK_DOWN,0,0);
  SDL_Event perdeu; SDL_zero(perdeu); perdeu.type=SDL_WINDOWEVENT; perdeu.window.event=SDL_WINDOWEVENT_FOCUS_LOST;
  relogioFocoEvento(&perdeu);
  CHECK(!relogioFoco.devolverTecla && !enviar(SDL_KEYDOWN,SDLK_DOWN,0,0),"perda da soltura ao ocultar janela nao prende proxima navegacao");
  limpar(); focar(); enviar(SDL_KEYDOWN,SDLK_RETURN,0,0);
  SDL_Event fundo; SDL_zero(fundo); fundo.type=SDL_APP_WILLENTERBACKGROUND;
  CHECK(relogioFocoEvento(&fundo) && !relogioFoco.ativo && enviar(SDL_KEYUP,SDLK_RETURN,0,0) && !ilhaN,"segundo plano Android cancela foco e nao confirma ao voltar");
  limpar(); focar(); state_spainel_aberto=1; relogioFocoValidar();
  CHECK(!relogioFoco.ativo && !ilha_relogio_focado(),"camada cancela foco antes do proximo quadro");

  const SDL_Keycode backs[]={SDLK_ESCAPE,SDLK_AC_BACK,SDLK_BACKSPACE,SDLK_DELETE};
  for (unsigned i=0;i<sizeof backs/sizeof backs[0];i++) {
    limpar(); focar();
    int a=enviar(SDL_KEYDOWN,backs[i],0,0), b=enviar(SDL_KEYDOWN,backs[i],0,0);
    int c=enviar(SDL_KEYUP,0,NV_SCANCODE_BACK,0);
    CHECK(a && b && c && !relogioFoco.ativo && !relogioFoco.devolverTecla && !enviar(SDL_KEYDOWN,backs[i],0,0),"Voltar restaura pagina, consome gesto e libera proximo Voltar");
  }
  limpar(); focar();
  CHECK(enviar(SDL_KEYDOWN,0,NV_SCANCODE_BACK,0) && enviar(SDL_KEYUP,SDLK_AC_BACK,0,0) && !relogioFoco.devolverTecla,"Back vendor sem simbolo e soltura remapeada combinam");
  limpar(); focar();
  CHECK(enviar(SDL_KEYDOWN,SDLK_DOWN,0,0) && enviar(SDL_KEYUP,SDLK_DOWN,0,0) && !relogioFoco.ativo,"Baixo devolve foco sem navegar a pagina");
  limpar(); focar();
  CHECK(!enviar(SDL_KEYDOWN,SDLK_s,NV_SCANCODE_BLUE,0) && !relogioFoco.ativo,"atalho Channel/AZUL permanece com seu dono");
  limpar(); focar(); SDL_Event toque; SDL_zero(toque); toque.type=SDL_FINGERDOWN;
  CHECK(!relogioFocoEvento(&toque) && !relogioFoco.ativo,"toque continua pelo caminho existente");

  limpar(); focar(); sessao++; relogioFocoValidar();
  CHECK(!relogioFoco.ativo,"troca de perfil invalida mesmo na mesma tela");
  limpar(); focar(); tela=TELA_BUSCA; relogioFocoValidar();
  CHECK(!relogioFoco.ativo,"troca de pagina invalida dono");
  limpar(); state_detail_aberto=1; focar(); strcpy(item.imdb,"tt2"); relogioFocoValidar();
  CHECK(!relogioFoco.ativo,"troca de titulo no mesmo indice invalida dono");
  limpar(); focar(); state_vertudo_aberta=1; relogioFocoValidar();
  CHECK(!relogioFoco.ativo,"abrir colecao invalida dono anterior");
#ifdef NV_TOUCH_UI
  limpar(); focar(); mobile=1; relogioFocoValidar();
  CHECK(!relogioFoco.ativo,"mudar TV/Mobile invalida dono");
#endif
  limpar(); state_ajustes_relogio_ligado=0;
  CHECK(!relogioFocoPedir(1),"relogio desligado mantem navegacao antiga");
  limpar(); homePronta=0;
  CHECK(!relogioFocoPedir(1),"Home ainda indisponivel nao captura foco");
  limpar(); state_detail_aberto=1; state_detail_relogio_oculto=1;
  CHECK(!relogioFocoPedir(1),"cartao de titulo recolhido sem relogio nao captura");

  const Tela permitidas[]={TELA_HOME,TELA_EXPLORAR,TELA_BUSCA,TELA_BIBLIOTECA,TELA_AGENDA,TELA_PERFIL,TELA_SOCIAL,TELA_ADDONS,TELA_PLUGINS,TELA_AJUSTES,TELA_ESPORTES,TELA_DIARIO};
  const int pedidoIndice[]={0,1,2,3,4,5,6,7,8,9,12,13};
  for (unsigned i=0;i<sizeof permitidas/sizeof permitidas[0];i++) {
    limpar(); tela=permitidas[i]; pedidos[pedidoIndice[i]]=1;
    CHECK(relogioFocoPedir(relogioPedidoPagina()) && !relogioPedidoPagina(),"pagina visivel consome seu pedido uma unica vez");
  }
  limpar(); pedidos[10]=pedidos[11]=1;
  CHECK(vertudo_pediu_relogio() && detail_pediu_relogio() && !vertudo_pediu_relogio() && !detail_pediu_relogio(),"colecao e detalhe consomem pedidos separados");
  limpar(); state_teclado_aberto=1; pedidos[0]=1;
  CHECK(!relogioFocoPedir(relogioPedidoPagina()),"pedido negado por teclado e consumido");
  state_teclado_aberto=0;
  CHECK(!relogioPedidoPagina() && !relogioFoco.ativo,"fechar teclado nao reproduz pedido antigo");
  limpar(); tela=TELA_BUSCA; state_busca_relogio_navegavel=0;
  CHECK(!relogioFocoPedir(1),"IME ou voz pertencem a Busca");
  limpar(); tela=TELA_AJUSTES; state_ajustes_relogio_navegavel=0;
  CHECK(!relogioFocoPedir(1),"folha de Ajustes nao transfere foco");
  limpar(); tela=TELA_AGENDA; state_agendaui_menu_aberto=1;
  CHECK(!relogioFocoPedir(1),"menu da Agenda conserva teclado");
  limpar(); state_detail_aberto=1; state_detail_relogio_navegavel=0;
  CHECK(!relogioFocoPedir(1),"modal privado do detalhe conserva teclado");

  const Tela proibidas[]={TELA_LOGIN,TELA_ESCOLHA_PERFIL,TELA_GUIA,TELA_DIAGNOSTICO,TELA_PLAYER,TELA_LIVETV_DIAG};
  for(unsigned i=0;i<sizeof proibidas/sizeof proibidas[0];i++) {
    limpar(); tela=proibidas[i];
    CHECK(!relogioFocoPedir(1),"tela sem relogio navegavel nunca captura");
  }
  limpar(); state_player_aberto=1;
  CHECK(!relogioFocoPedir(1),"player de tela cheia excluido");
  limpar(); state_player_mini_ativo=1;
  CHECK(!relogioFocoPedir(1),"PiP conserva controles");
  limpar(); // Retido nao e player_aberto/mini: o cartao deve continuar acessivel.
  CHECK(relogioFocoPedir(1),"sessao retida nao e bloqueio de navegacao");

  limpar(); focar(); GfxRect r={100,20,140,52}; desenharFocoRelogio(r,26,1);
  CHECK(anelN==1 && placaN==1 && anelRect.x==100 && anelRect.w==140,"foco desenha contorno na pilula real");
  contorno=0; desenharFocoRelogio(r,26,1); contorno=1;
  CHECK(anelN==1 && placaN==2,"sem Contorno do vidro o foco e so a placa");
  // o contorno apaga no primeiro quarto do crescimento
  modalT=.25f; desenharFocoRelogio(r,26,1); modalT=0; corpoT=.25f; desenharFocoRelogio(r,26,1);
  CHECK(anelN==1,"contorno nao aparece sobre modal ou corpo expandindo");
  corpoT=0; ilha_relogio_visivel(0); desenharFocoRelogio(r,26,1);
  CHECK(!ilha_relogio_focado() && anelN==1,"ocultar relogio limpa foco e contorno");
  // O relógio social é desenhado por cima, mas a página continua dona das teclas.
  limpar(); state_layout_tv_ativo=1; state_companionui_aberta=1;
  CHECK(!relogioSocial(), "confirmacao avulsa nao ganha o relogio social");
  state_companionui_mostra_relogio=1;
  CHECK(relogioSocial() && !relogioFocoPedir(1), "Celulares mantem o controle sob a Ilha");
  state_teclado_aberto=1;
  CHECK(!relogioSocial(), "teclado cobre a Ilha social");
  limpar(); state_layout_tv_ativo=1; state_grupoui_aberta=1;
  CHECK(relogioSocial() && !relogioFocoPedir(1), "Grupo mostra avatar sem entregar foco");
  state_grupoui_aberta=0; state_salaui_aberta=1;
  CHECK(!relogioSocial(), "sala ativa mantem a propria barra");
  state_salaui_mostra_relogio=1;
  CHECK(relogioSocial() && !relogioFocoPedir(1), "S-29 pertence ao celular");
  limpar(); state_layout_tv_ativo=1; state_travaui_aberta=1;
  CHECK(relogioSocial(), "modal de Trava conserva relogio");
  state_travaui_cobre_ilha=1;
  CHECK(!relogioSocial(), "Pergunta T-04 assume a unica Ilha");
  limpar(); state_layout_tv_ativo=1; state_pessoas_aberto=1;
  CHECK(relogioSocial() && !relogioFocoPedir(1), "Pessoas nao transfere controle a Home");
  state_layout_tv_ativo=0;
  CHECK(!relogioSocial(), "layout fora de TV preservado");
  // Biblioteca da TV: o relogio continua sob o veu dos menus dela, sem foco.
  limpar(); state_layout_tv_ativo=1; tela=TELA_BIBLIOTECA; state_ctx_aberto=1;
  CHECK(!relogioCabe(), "menu comum esconde o relogio");
  state_ctx_sob_relogio=1;
  CHECK(relogioCabe() && !relogioFocoPedir(1), "menu da Biblioteca mantem o relogio sem foco");
  CHECK(relogioSemClique(), "sob o veu do menu o clique no relogio e do fundo do menu");
  state_detail_aberto=1;
  CHECK(!relogioCabe(), "pagina do titulo sobre a Biblioteca segue a regra geral");
  CHECK(!relogioSemClique(), "pagina do titulo sobre a Biblioteca: o relogio segue a propria regra");
  limpar(); state_layout_tv_ativo=1; tela=TELA_BIBLIOTECA;
  CHECK(!relogioSemClique(), "Biblioteca sem menu: o relogio aceita o clique");
  bibVeu=.42f;
  CHECK(relogioSemClique(), "painel da propria Biblioteca tambem fica com o clique");
  tela=TELA_HOME;
  CHECK(!relogioSemClique(), "fora da Biblioteca o veu antigo dela nao vale");
  bibVeu=0;
  printf("relogio_foco: %d checks passed\n",checks);
  return 0;
}
