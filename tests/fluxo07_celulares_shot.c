/* Fluxo 07, S-15..23/S-38 e T8 (capture-map/fixtures/t03-v2.json).
 * Só o serviço de pareamento é sintético. A UI, os eventos SDL, o relógio
 * de transição e a rasterização do QR são os do app. */
#include "fluxo07_visual.h"
#include "companionui.h"
#include "celbotao.h"
#include "ajustes.h"
#include "ilha.h"
#include "dados.h"
#include "perfil.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "sessao.h"
#include <time.h>

static CompPareamentoInfo servidor;
static int nLista, carregando, pedidos, aceites, recusas;

static int f07_lista(CompDispositivo *out, int max) {
  CompDispositivo itens[] = {
    { .celId = "pixel-8", .nome = "Pixel 8", .escopoCasa = 1, .online = 1, .visivel = 1 },
    { .celId = "iphone", .nome = "Ana's iPhone", .visivel = 1 }
  };
  assert(nLista <= 2 && nLista <= max);
  itens[1].vistoEm = (uint32_t)time(NULL) - 2 * 86400u;
  memcpy(out, itens, nLista * sizeof(*out));
  return nLista;
}

static int f07_pedido(int casa) {
  servidor = (CompPareamentoInfo){ .estado = COMP_PAR_PRONTO, .restanteS = 272, .escopoCasa = casa };
  snprintf(servidor.url, sizeof servidor.url,
           "https://example.invalid/fluxo07/companion/synthetic-test-device/never-paired/%06d",
           ++pedidos);
  snprintf(servidor.codigo, sizeof servidor.codigo, "%06d", pedidos);
  return 1;
}

/* Stub local de leitura do telefone. A resposta depende do estado
 * do servidor simulado. A opacidade da textura não entra na decisão. */
static int f07_ler(const char *url) {
  if (servidor.estado != COMP_PAR_PRONTO || !url[0] || strcmp(url, servidor.url)) return 0;
  servidor.estado = COMP_PAR_PENDENTE;
  strcpy(servidor.celId, "pixel-8");
  strcpy(servidor.celNome, "Pixel 8");
  servidor.celEscopoCasa = servidor.escopoCasa;
  return 1;
}

static int f07_permitir(const char *id, int aceitar) {
  assert(servidor.estado == COMP_PAR_PENDENTE && !strcmp(id, servidor.celId));
  servidor.estado = aceitar ? COMP_PAR_CONFIRMADO : COMP_PAR_RECUSADO;
  aceites += aceitar;
  recusas += !aceitar;
  return 1;
}

/* Observar as primitivas sem trocar a rasterização. O teste valida tanto
 * o foco lógico quanto a sua placa de acento e a textura de QR submetidas. */
static int nFocos, nQr;
static float alfaFoco, alfaQr;
static GfxRect placaFoco;
static float focoProntoY;
static char ultimoQr[COMP_URL_MAX];

/* A placa acetinada de pn_foco é um degradê de duas paradas. */
static void observar_foco(GfxRect r, float raio, int horizontal, int n,
                          const float *pos, const unsigned *cor) {
  if (!horizontal && n == 2 && raio == r.h * .5f &&
      (r.h == NV_CTRL_H + 4 || r.h == NV_CTRL_H - 2 * NV_SP_ICON_LABEL)) {
    nFocos++;
    alfaFoco = GFX_TOK_A(cor[0]);
    placaFoco = r;
  }
  gfx_degrade(r, raio, horizontal, n, pos, cor);
}

static void observar_qr(const char *url, float x, float y, float lado, float a) {
  assert(lado == 560 - 2 * NV_R_PANEL && a > 0 && a <= 1);
  nQr++;
  alfaQr = a;
  snprintf(ultimoQr, sizeof ultimoQr, "%s", url);
  celb_qr_desenhar_textura(url, x, y, lado, a);
}

#define gfx_degrade observar_foco
#define celb_qr_desenhar_textura observar_qr

#define companion_iniciar_pareamento f07_pedido
#define companion_confirmar_pareamento f07_permitir
#define companion_estado_pareamento(out) (*(out) = servidor)
#define companion_cancelar_pareamento() (servidor.estado = COMP_PAR_NENHUM)
#define companion_recarregar_dispositivos() ((void)0)
#define companion_dispositivos f07_lista
#define companion_conectado_n() (nLista > 0)
#define companion_carregando_dispositivos() carregando
#include "../src/companionui.c"
#undef gfx_degrade
#undef celb_qr_desenhar_textura

static const char *foco(void) {
  if (!U.aberta || companionui_bloqueio()) return "porta:celulares";
  if (U.modo == COMP_UI_GERENCIAR || (U.t8Kind == T8_CONECTAR && t8_antes_de_m())) {
    if (!U.nDisps && carregando) return "sem alvo";
    if (U.gerRow == U.nDisps && !U.gerCol) return "celular:conectar";
    assert(!U.gerRow && !U.gerCol && !strcmp(U.disps[0].celId, "pixel-8"));
    return "celular:pixel-8/chamar";
  }
  assert(U.modo == COMP_UI_PAREAR);
  CompParEstado estado = t8_antes_de_m() ? U.parAnt.estado : U.parInfo.estado;
  switch (estado) {
    case COMP_PAR_PRONTO:
    case COMP_PAR_CRIANDO:
      assert(U.parRow == 0);
      return U.parCol ? "celular:escopo:perfis-tv" : "celular:escopo:so-este";
    case COMP_PAR_EXPIRADO:
    case COMP_PAR_RECUSADO: return "celular:novo-codigo";
    case COMP_PAR_BLOQUEADO: return "porta:celulares";
    case COMP_PAR_ERRO: return "celular:tentar";
    case COMP_PAR_PENDENTE: return U.parCol ? "celular:permitir" : "celular:recusar";
    case COMP_PAR_CONFIRMADO: return U.parCol ? "celular:fechar" : "celular:ver-celulares";
    default: assert(0); return "";
  }
}

static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  assert(!companionui_gesto(&e));
  if (perfil_celulares_abertos()) perfil_evento(&e);
  else assert(companionui_evento(&e));
  e.type = SDL_KEYUP;
  assert(!companionui_gesto(&e));
  if (perfil_celulares_abertos()) perfil_evento(&e);
  else companionui_evento(&e);
}

enum { T0 = 10000 };

static void passo(float ms, float t) {
  companionui_atualizar(ms / 1000.0f, (Uint32)lroundf(T0 + t));
}

static void repouso(void) {
  for (int i = 0; i < 15; i++) passo(40, i * 40 - 600);
  assert(!t8_ativo() && U.aberta);
}

static void abrir(int n, int carga) {
  companionui_fechar();
  memset(&U, 0, sizeof U);
  nLista = n;
  carregando = carga;
  pedidos = aceites = 0;
  companionui_abrir_gerenciar();
  repouso();
}

static void conectar_da_lista(void) {
  assert(!strcmp(foco(), "celular:pixel-8/chamar"));
  /* A nova tentativa sempre volta ao perfil, mesmo após escolher a casa. */
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  repouso();
  tecla(SDLK_RIGHT);
  repouso();
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  repouso();
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  assert(!strcmp(foco(), "celular:conectar"));
  tecla(SDLK_RETURN);
}

static void conectar(void) {
  abrir(2, 0);
  conectar_da_lista();
}

static void evento(CompParEstado estado) {
  if (estado == COMP_PAR_PENDENTE) assert(f07_ler(servidor.url));
  else servidor.estado = estado;
  passo(0, 0);
}

static void abrir_porta(void) {
  assert(perfil_iniciar());
  perfil_abrir();
  perfil_focar_chave("porta:celulares");
  SDL_Event ev = {0};
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_RETURN;
  assert(!companionui_gesto(&ev));
  perfil_evento(&ev);
  ev.type = SDL_KEYUP;
  assert(!companionui_gesto(&ev));
  perfil_evento(&ev);
}

static void preparar(int tela) {
  if (tela <= 17) {
    abrir(tela == 15 ? 2 : 0, tela == 17);
    return;
  }
  if (tela == 21) {
    companionui_fechar_imediato();
    pedidos = 0;
    assert(perfil_infantil_definir(perfis_ativo(), 1) && perfil_infantil_ativo());
    /* O hub infantil não expõe a porta. A rota externa só mostra o bloqueio. */
    assert(perfil_iniciar());
    perfil_abrir();
    perfil_focar_chave("porta:celulares");
    assert(strcmp(perfil_foco_chave(), "porta:celulares") && !perfil_pediu_login());
    assert(!perfil_celulares_abertos() && !companionui_aberta());
    companionui_abrir_bloqueio();
    repouso();
    assert(!pedidos && companionui_bloqueio());
    return;
  }
  if (perfil_celulares_abertos()) conectar_da_lista();
  else conectar();
  repouso();
  switch (tela) {
    case 18: assert(U.parEscopo == 0 && U.parCol == 0); break;
    case 19: evento(COMP_PAR_EXPIRADO); break;
    case 20: evento(COMP_PAR_RECUSADO); break;
    case 22: evento(COMP_PAR_ERRO); break;
    case 23:
    case 38:
      evento(COMP_PAR_PENDENTE);
      repouso();
      assert(!strcmp(foco(), "celular:recusar"));
      tecla(SDLK_RIGHT); /* A referência S-23 mostra Permitir já selecionado. */
      if (tela == 38) {
        tecla(SDLK_RETURN);
        passo(0, 0);
        assert(aceites == 1);
      }
      break;
    default: assert(0);
  }
  repouso();
}

static void relogio(Uint32 t) {
  ilha_relogio_visivel(1);
  ilha_posicionar(ILHA_POS_PERFIL);
  ilha_coberta(0);
  ilha_desenhar(t);
}

static void desenhar(Fluxo00Shot s, const char *nome, int ms, const char *alvo) {
  int completos = 0;
  assert(!strcmp(foco(), alvo));
  for (int i = 0; i < 120 && completos < 2; i++) {
    Uint32 t = T0 + ms;
    f07v_begin(s, t);
    nFocos = nQr = 0;
    alfaFoco = alfaQr = 0;
    ultimoQr[0] = 0;
    assert(companionui_mostra_relogio());
    companionui_desenhar(t);
    assert(nQr <= 1);
    if (!ajustes_vidro() || U.t8Kind == T8_FOLHA)
      assert(!gfx_modal_blur_capturas && !gfx_modal_blur_passadas);
    if (!strcmp(alvo, "sem alvo") || !strcmp(alvo, "porta:celulares")) assert(nFocos == 0);
    else assert(nFocos == 1 && alfaFoco == 1);
    relogio(t);
    completos = f07v_ready(nome) ? completos + 1 : 0;
  }
  assert(completos == 2 && !strcmp(foco(), alvo));
}

static void estaticas(Fluxo00Shot s, const char *out, int vidro) {
  static const struct { int tela; const char *nome, *alvo; } poses[] = {
    { 15, "after-s-15-Aukin.png",  "celular:pixel-8/chamar" },
    { 16, "after-s-16-R3QF0s.png", "celular:conectar" },
    { 17, "after-s-17-e744ic.png", "sem alvo" },
    { 18, "after-s-18-B1vNnl.png", "celular:escopo:so-este" },
    { 19, "after-s-19-vglWH.png",  "celular:novo-codigo" },
    { 20, "after-s-20-y2l2g.png",  "celular:novo-codigo" },
    { 21, "after-s-21-pMX44.png",  "porta:celulares" },
    { 22, "after-s-22-HC3Yl.png",  "celular:tentar" },
    { 23, "after-s-23-L7Vv9M.png", "celular:permitir" },
    { 38, "after-s-38-EIeqb.png",  "celular:ver-celulares" },
  };
  for (size_t i = 0; i < sizeof poses / sizeof *poses; i++) {
    preparar(poses[i].tela);
    desenhar(s, poses[i].nome, 0, poses[i].alvo);
    if (poses[i].tela == 38) focoProntoY = placaFoco.y;
    f07v_save(s, out, vidro, poses[i].nome, foco(), 0);
    if (poses[i].tela == 21) {
      tecla(SDLK_ESCAPE);
      passo(1000, 1000);
      assert(!companionui_aberta() && !pedidos && strcmp(perfil_foco_chave(), "porta:celulares"));
      perfil_encerrar();
      assert(perfil_infantil_definir(perfis_ativo(), 0) && !perfil_infantil_ativo());
    }
  }
}

/* T8. R8.7a e R8.7b exercitam o segundo evento antes e depois de M. */
enum { CONECTAR = 1, VOLTAR, VENCER, RENOVAR, RECUSAR, ERRO, ANTES_M, PERMITIR, DEPOIS_M };

static const char *const nomes[] = {
  "", "r8-1", "r8-2", "r8-3", "r8-4", "r8-5", "r8-6", "r8-7a", "r8-8", "r8-7b"
};

static void marco_log(const char *rota, float ms, const char *alvo) {
  const char *codigo = !nQr ? "-" : !strcmp(ultimoQr, servidor.url) ? "atual" : "anterior";
  printf("T8\t%s\t%s\t%s\t%.1fms\t%s\tfocos_celulares=%d\tQR=%s\talfa=%.4f\n",
         rota, ajustes_vidro() ? "vidro" : "solido",
         ajustes_animacoes_reduzidas_usuario() ? "reduzido" : "normal",
         ms, alvo, nFocos, codigo, alfaQr);
}

static const char *origem(int rota) {
  if (rota <= VOLTAR) return "celular:conectar";
  if (rota == RENOVAR) return "celular:novo-codigo";
  if (rota == PERMITIR) return "celular:permitir";
  return "celular:escopo:so-este";
}

static const char *destino(int rota) {
  if (rota == VOLTAR) return "celular:conectar";
  if (rota == CONECTAR || rota == RENOVAR) return "celular:escopo:so-este";
  if (rota == ERRO) return "celular:tentar";
  if (rota == PERMITIR) return "celular:ver-celulares";
  return "celular:novo-codigo";
}

static const char *iniciar_roteiro(Fluxo00Shot s, int rota) {
  if (rota <= VOLTAR) conectar();
  else {
    preparar(rota == RENOVAR ? 19 : rota == PERMITIR ? 23 : 18);
    assert(!strcmp(foco(), origem(rota)));
    if (rota == PERMITIR) desenhar(s, "S-23 antes de T0", -17, origem(rota));
    switch (rota) {
      case VENCER: case ANTES_M: case DEPOIS_M: evento(COMP_PAR_EXPIRADO); return "EXPIRADO";
      case RECUSAR: evento(COMP_PAR_RECUSADO); return "RECUSADO";
      case ERRO: evento(COMP_PAR_ERRO); return "ERRO";
      case RENOVAR: case PERMITIR: tecla(SDLK_RETURN); passo(0, 0); break;
      default: assert(0);
    }
  }
  assert(!strcmp(foco(), origem(rota)));
  return "OK";
}

static int marco(int rota, int red) {
  return red ? 60 : rota <= VOLTAR ? 120 : 80;
}

static const char *avancar(int rota, int red, float anterior, float t) {
  float acao = rota == VOLTAR ? (red ? 30 : 60) : rota == ANTES_M ? (red ? 20 : 40) :
               rota == DEPOIS_M ? (red ? 90 : 120) : -1;
  const char *input = "-";
  if (anterior < acao && acao <= t) {
    passo(acao - anterior, acao);
    if (rota == VOLTAR) {
      tecla(SDLK_ESCAPE);
      input = red ? "Back@30ms" : "Back@60ms";
    } else {
      evento(COMP_PAR_RECUSADO);
      input = rota == ANTES_M ? (red ? "RECUSADO@20ms" : "RECUSADO@40ms") :
                                (red ? "RECUSADO@90ms" : "RECUSADO@120ms");
    }
    anterior = acao;
  }
  if (t > anterior) passo(t - anterior, t);
  assert(!strcmp(foco(), t < marco(rota, red) ? origem(rota) : destino(rota)));
  return input;
}


/* M-1, M e M+1 são quadros a 60 Hz relativos ao tempo exato do marco.
 * Não esperar o relógio real, nem usar somente as poses ilustrativas. */
static void verificar_marcos(Fluxo00Shot s, int red) {
  for (int r = CONECTAR; r <= DEPOIS_M; r++) {
    int m = marco(r, red);
    float ant = 0;
    iniciar_roteiro(s, r);
    for (int i = -1; i <= 2; i++) {
      float t = i == 2 ? (red ? 120 : r == CONECTAR ? 320 : 160) : m + i * 16.7f;
      if ((r == VOLTAR && i >= 1) || (r == DEPOIS_M && i == 2)) break;
      avancar(r, red, ant, t);
      desenhar(s, "T8", (int)lroundf(t), i < 0 ? origem(r) : destino(r));
      marco_log(nomes[r], t, foco());
      if (r == CONECTAR || r == RENOVAR) {
        if (i <= 0) assert(!nQr || strcmp(ultimoQr, servidor.url));
        else assert(nQr == 1 && !strcmp(ultimoQr, servidor.url) && (i == 2 ? alfaQr == 1 : alfaQr < 1));
      }
      if (r == VOLTAR) assert(!nQr && servidor.estado == COMP_PAR_NENHUM);
      if (r == VENCER && i >= 0) assert(nQr == 1 && fabsf(alfaQr - .18f) < .001f);
      if (r == ANTES_M) assert(U.parAnt.estado == COMP_PAR_PRONTO && U.parInfo.estado == COMP_PAR_RECUSADO);
      if (r == PERMITIR && i >= 0) assert(focoProntoY > 0 && placaFoco.y == focoProntoY);
      if (r == CONECTAR && i == 0) {
        /* pn_maior abre a aba fina 3 px para a esquerda por intensidade de foco;
         * a placa observada não começa no x do texto. */
        float fFoco = (placaFoco.h - PN_FINO_H) / 4.0f;
        float esperado = NV_CP_TXT_X + (red ? 0 : NV_MOTION_ENTER_DY) - 3.0f * fFoco;
        assert(fabsf(placaFoco.x - esperado) < 1);
      }
      if (i == 0 && r != VOLTAR) assert(U.t8Mfeito && t8_entrada() == 0);
      ant = t;
    }
    if (r == DEPOIS_M) {
      float acao = red ? 90 : 120;
      avancar(r, red, ant, acao);
      ant = acao;
      float m2 = roundf((acao + U.t8M) * 10) / 10;
      assert(U.parAnt.estado == COMP_PAR_EXPIRADO && U.parInfo.estado == COMP_PAR_RECUSADO);
      assert(fabsf(m2 - (red ? 120 : 195.7f)) < .1f);
      for (int i = -1; i <= 2; i++) {
        float t = i == 2 ? acao + U.t8Tot : m2 + i * 16.7f;
        avancar(r, red, ant, t);
        desenhar(s, "R8.7b M2", (int)lroundf(t), destino(r));
        marco_log(nomes[r], t, foco());
        assert(t8_antes_de_m() == (i < 0));
        if (i < 0) assert(nQr == 1 && fabsf(alfaQr - .18f) < .001f);
        else assert(!nQr);
        ant = t;
      }
    }
  }
  /* R8.10. Leitura do QR antigo aos 500 ms de EXPIRADO. */
  preparar(18);
  evento(COMP_PAR_EXPIRADO);
  passo(500, 500);
  desenhar(s, "R8.10", 500, "celular:novo-codigo");
  assert(nQr == 1 && !f07_ler(ultimoQr));
  passo(0, 500);
  assert(U.parInfo.estado == COMP_PAR_EXPIRADO && !aceites && !t8_ativo());
  desenhar(s, "R8.10 negado", 500, "celular:novo-codigo");
  assert(nQr == 1 && fabsf(alfaQr - .18f) < .001f);
  marco_log("r8-10", 500, foco());
  /* R8.2 após M: volta sem salto, com foco na ação Conectar. */
  conectar();
  float t = red ? 90 : 200;
  passo(t, t);
  desenhar(s, "R8.2 após M", (int)t, destino(CONECTAR));
  float alfa = alfaQr;
  tecla(SDLK_ESCAPE);
  desenhar(s, "R8.2 retorno", (int)t, destino(CONECTAR));
  assert(fabsf(alfaQr - alfa) < .001f);
  passo(U.t8M, t + U.t8M);
  desenhar(s, "R8.2 reverso", (int)(t + U.t8M), origem(CONECTAR));
  assert(!nQr);
  /* T1: o foco de Agora não já está opaco na primeira entrega. Um OK
   * segurado em S-18 não autoriza a folha. Back reverte sem salto,
   * nega uma vez e ilumina a ação Conectar sem iniciar outro código. */
  preparar(18);
  SDL_Event retido = {0};
  retido.type = SDL_KEYDOWN;
  retido.key.keysym.sym = SDLK_RETURN;
  assert(!companionui_gesto(&retido) && companionui_evento(&retido));
  int entregue = pedidos, negados = recusas;
  evento(COMP_PAR_PENDENTE);
  assert(U.folha.v == 0 && companionui_gesto(&retido));
  desenhar(s, "T1 S-23 abertura", 0, "celular:recusar");
  retido.type = SDL_KEYUP;
  assert(!companionui_gesto(&retido));
  passo(16.7f, 16.7f);
  float v = U.folha.v;
  assert(v > 0 && v < 1);
  tecla(SDLK_ESCAPE);
  assert(servidor.estado == COMP_PAR_NENHUM && !aceites && recusas == negados + 1);
  assert(U.folha.v == v && U.folhaSaindo);
  desenhar(s, "T1 S-23 Back", 17, "celular:conectar");
  assert(!nQr && pedidos == entregue);
  repouso();
  assert(!U.folhaSaindo && pedidos == entregue && !strcmp(foco(), "celular:conectar"));

  /* Uma permissão recebida durante o dip nunca herda o OK da página. */
  conectar();
  tecla(SDLK_RETURN);
  evento(COMP_PAR_PENDENTE);
  repouso();
  assert(!aceites && !U.t8Fila);
  desenhar(s, "S-23 durante entrada", 0, "celular:recusar");
  tecla(SDLK_RETURN);
  passo(0, 0);
  desenhar(s, "S-23 recusa", 0, "celular:recusar");
  repouso();
  desenhar(s, "S-20 recusado", 0, "celular:novo-codigo");
  /* Só a última direção da fila deve ser aplicada, no quadro posterior ao marco. */
  conectar();
  tecla(SDLK_LEFT);
  tecla(SDLK_RIGHT);
  passo(marco(CONECTAR, red), marco(CONECTAR, red));
  assert(!strcmp(foco(), "celular:escopo:so-este") && U.t8Fila);
  passo(16.7f, marco(CONECTAR, red) + 16.7f);
  assert(!strcmp(foco(), "celular:escopo:perfis-tv") && !U.t8Fila);
  repouso();
  /* A viagem de ida e volta do serviço não devolve o foco ao primeiro
   * segmento enquanto um novo código é gerado para o escopo escolhido. */
  evento(COMP_PAR_CRIANDO);
  repouso();
  assert(!strcmp(foco(), "celular:escopo:perfis-tv") && U.parEscopo == 1);
  evento(COMP_PAR_PRONTO);
  repouso();
  assert(!strcmp(foco(), "celular:escopo:perfis-tv") && U.parEscopo == 1);

  preparar(38);
  tecla(SDLK_ESCAPE);
  assert(companionui_folha_fechando());
  companionui_abrir_gerenciar();
  assert(!companionui_folha_fechando() && companionui_aberta());
  preparar(38);
  tecla(SDLK_ESCAPE);
  companionui_fechar_imediato();
  assert(!companionui_folha_fechando() && !companionui_aberta() && !U.parInfo.celNome[0]);
}

static void desenhar_retorno(Fluxo00Shot s, Uint32 t) {
  int completos = 0;
  for (int i = 0; i < 120 && completos < 2; i++) {
    f07v_begin(s, t);
    perfil_desenhar(t);
    nQr = nFocos = 0;
    companionui_desenhar_folha_saida();
    assert(!nFocos && !nQr);
    relogio(t);
    completos = f07v_ready("R8.9b") ? completos + 1 : 0;
  }
  assert(completos == 2);
}

/* R8.9a e R8.9b. A partir do OK, o dono do input é respectivamente a
 * lista ou a porta real no Perfil, mesmo embaixo da folha que sai. */
static void saida(Fluxo00Shot s, const char *out, int vidro, int red, int fechar) {
  SDL_Event ok = {0};
  ok.type = SDL_KEYDOWN;
  ok.key.keysym.sym = SDLK_RETURN;
  if (fechar) {
    companionui_fechar_imediato();
    nLista = 2;
    carregando = pedidos = aceites = 0;
    abrir_porta();
    for (int i = 0; i < 35; i++) perfil_atualizar(.016f, T0 - 600 + i * 16);
    assert(perfil_celulares_abertos() && companionui_aberta() && !companionui_folha_fechando());
  }
  preparar(38);
  if (fechar) tecla(SDLK_RIGHT);
  desenhar(s, "R8.9 origem", -17, fechar ? "celular:fechar" : "celular:ver-celulares");
  marco_log(fechar ? "r8-9b" : "r8-9a", -16.7f, foco());
  if (fechar) {
    assert(!companionui_gesto(&ok));
    perfil_evento(&ok);
    assert(!perfil_celulares_abertos() && companionui_folha_fechando());
    SDL_Event soltou = ok;
    soltou.type = SDL_KEYUP;
    assert(!companionui_gesto(&soltou));
    perfil_evento(&soltou);
  } else tecla(SDLK_RETURN);

  int fimFolha = red ? 120 : 180;
  int fim = fechar && !red ? 500 : fimFolha;
  char nome[80];
  snprintf(nome, sizeof nome, "t8-r8-9%c-%s-%s", fechar ? 'b' : 'a',
           vidro ? "vidro" : "solido", red ? "reduzido" : "normal");
  int ant = 0;
  for (int i = 0; ; i++) {
    int t = (i * 1000 + 30) / 60;
    if (i) {
      passo(t - ant, t);
      if (fechar) perfil_atualizar((t - ant) / 1000.f, T0 + t);
    }
    const char *alvo = fechar ? perfil_foco_chave() : foco();
    assert(!strcmp(alvo, fechar ? "porta:celulares" : "celular:pixel-8/chamar"));
    assert(U.folhaSaindo == (t < fimFolha));
    if (fechar) {
      assert(!companionui_aberta() && !companionui_evento(&ok));
      assert(companionui_folha_fechando() == (t < fimFolha));
      desenhar_retorno(s, T0 + t);
    } else desenhar(s, nome, t, alvo);
    if (i <= 1 || t >= fim) marco_log(fechar ? "r8-9b" : "r8-9a", t, alvo);
    if (out) f07v_video(s, out, nome, t, i ? "-" : "OK", alvo);
    if (t >= fim) break;
    ant = t;
  }
  if (out) f07v_video_end();
  if (fechar) {
    assert(!companionui_folha_fechando() && !strcmp(perfil_foco_chave(), "porta:celulares"));
    perfil_encerrar();
  }
}

static void movimento(Fluxo00Shot s, const char *out, int vidro, int red) {
  static const struct { int vidro, red, rota, ms; const char *nome; } poses[] = {
    { 1, 0, CONECTAR,   0, "motion-d74psR.png" },
    { 1, 0, CONECTAR,  60, "motion-dE8fG.png" },
    { 1, 0, CONECTAR, 120, "motion-I7WhRy.png" },
    { 1, 0, CONECTAR, 200, "motion-Ivbbh.png" },
    { 1, 0, CONECTAR, 320, "motion-o0Gpm.png" },
    { 1, 0, VOLTAR,    90, "motion-f3lPlS.png" },
    { 1, 0, VENCER,    40, "motion-d4cuD.png" },
    { 1, 0, VENCER,    90, "motion-pdWip.png" },
    { 1, 0, RENOVAR,   90, "motion-zvChN.png" },
    { 1, 0, RECUSAR,   90, "motion-Y5ITT.png" },
    { 1, 0, ERRO,      90, "motion-YiqSP.png" },
    { 1, 0, PERMITIR,  90, "motion-kqX9i.png" },
    { 1, 1, CONECTAR,  30, "motion-vs1k6.png" },
    { 1, 1, CONECTAR,  60, "motion-I3J3FN.png" },
    { 1, 1, CONECTAR,  90, "motion-Q17a17.png" },
    { 0, 0, CONECTAR, 200, "motion-DmiQC.png" },
  };
  for (size_t i = 0; i < sizeof poses / sizeof *poses; i++) {
    if (poses[i].vidro != vidro || poses[i].red != red) continue;
    int rota = poses[i].rota, ms = poses[i].ms;
    iniciar_roteiro(s, rota);
    avancar(rota, red, 0, ms);
    desenhar(s, poses[i].nome, ms, ms < marco(rota, red) ? origem(rota) : destino(rota));
    if (rota == PERMITIR && ms == 90) assert(focoProntoY > 0 && placaFoco.y == focoProntoY);
    f07v_save(s, out, vidro, poses[i].nome, foco(), ms);
  }
}

static void sequencias(Fluxo00Shot s, const char *out, int vidro, int red) {
  for (int r = CONECTAR; r <= DEPOIS_M; r++) {
    int fim = r == VOLTAR ? marco(r, red) : r == DEPOIS_M ? (red ? 180 : 276)
              : red ? 120 : r == CONECTAR ? 320 : 160;
    int ant = 0;
    char nome[80];
    snprintf(nome, sizeof nome, "t8-%s-%s-%s", nomes[r], vidro ? "vidro" : "solido", red ? "reduzido" : "normal");
    const char *input = iniciar_roteiro(s, r);
    for (int i = 0; ; i++) {
      int t = (i * 1000 + 30) / 60;
      if (i) input = avancar(r, red, ant, t);
      desenhar(s, nome, t, t < marco(r, red) ? origem(r) : destino(r));
      f07v_video(s, out, nome, t, input, foco());
      if (t >= fim) break;
      ant = t;
    }
    f07v_video_end();
  }
}

int main(int argc, char **argv) {
  assert(argc == 2 && argv[1][0] == '/');
  Fluxo00Shot s = f07v_start("Fluxo 07 - Celulares");
  /* Mesma conta fictícia local de fluxo07_lote4_hub_shot.c, no diretório
   * privado do executor. Sem cliente de rede ou pareamento de verdade. */
  assert(dados_gravar("sessao.txt",
    "eyJhbGciOiJub25lIn0.eyJzdWIiOiJudXZpby1jb250YS0xIiwiZXhwIjoyNTAwMDAwMDAwfQ.sig\n"
    "ref-token-1\n0\n"));
  sessao_iniciar();
  assert(sessao_logada());
  assert(!perfil_infantil_ativo());
  const char *video = getenv("NV_F07_VIDEO");
  for (int vidro = 1; vidro >= 0; vidro--) {
    for (int red = 0; red <= 1; red++) {
      f07v_mode(vidro, "en", red);
      assert(ajustes_animacoes_reduzidas_usuario() == red);
      /* A troca de política reinicia a entrada da Ilha. Ela já está em
       * repouso quando o usuário inicia T8, inclusive no modo reduzido. */
      for (Uint32 t = T0 - 1000; t < T0 - 100; t += 40) {
        f07v_begin(s, t);
        relogio(t);
      }
      if (!red) estaticas(s, argv[1], vidro);
      verificar_marcos(s, red);
      for (int fechar = 0; fechar <= 1; fechar++)
        saida(s, video && *video ? argv[1] : NULL, vidro, red, fechar);
      movimento(s, argv[1], vidro, red);
      if (video && *video) sequencias(s, argv[1], vidro, red);
    }
  }
  companionui_fechar();
  celb_qr_soltar();
  f07v_end(s);
  return 0;
}
