// FAROL — telas 4, 5, 6 e estados §3.3 do envio do registro (issue 22).
// Zero armazenamento por thread; zero log com URL/token/titulo/perfil.
#include "farolenvioui.h"
#include "farolvai.h"
#include "farol.h"
#include "farolpacote.h"
#include "farolperfil.h"
#include "faroltexto.h"
#include "resolver.h"
#include "resolverregra.h"
#include "addons.h"
#include "ajustes.h"
#include "atualizacao.h"
#include "dados.h"
#include "farolrelatoriotexto.h"
#include "farolrelatoriovisual.h"
#include "debrid.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "player.h"
#include "qrtex.h"
#include "redesaude.h"
#include "simkl.h"
#include "streams.h"
#include "text.h"
#include "trakt.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FEUI_LISTA_VISIVEIS  5
#define FEUI_MAX_IT        (FEUI_LISTA_VISIVEIS + 2)
#define FEUI_RESP_MS      1600.0f
#define FEUI_T4_MS        160.0f
#define FEUI_T4_SAIDA_MS   40.0f
#define FEUI_B_ESTADO      -1

/* Ganchos fracos para testes unitarios sem o app inteiro linkado;
 * na build do app, as definicoes fortes dos modulos reais vencem. */
__attribute__((weak)) const char *atualizacao_nova(void) { return ""; }
__attribute__((weak)) void atualizacao_abrir(void) {}
__attribute__((weak)) void atualizacao_procurar_agora(void) {}
__attribute__((weak)) int  rede_saude_offline(void) { return 0; }
__attribute__((weak)) int  addons_n(void) { return 0; }
__attribute__((weak)) int  addons_ativo(int i) { (void)i; return 0; }
__attribute__((weak)) int  addons_fornece(int i, int oque) { (void)i; (void)oque; return 0; }
__attribute__((weak)) const char *debrid_servico_id(int s) { (void)s; return ""; }
__attribute__((weak)) const char *debrid_chave_mascarada(const char *s, char *d, unsigned n) {
  (void)s; if (d && n) d[0] = '\0'; return d;
}
__attribute__((weak)) int  trakt_ativo(void) { return 0; }
__attribute__((weak)) int  simkl_ativo(void) { return 0; }
__attribute__((weak)) int  stream_atual(void) { return -1; }
__attribute__((weak)) const Stream *stream_item(int i) { (void)i; return NULL; }
extern __attribute__((weak)) int player_ultimo_titulo(CatItem *, int *, int *);
extern __attribute__((weak)) float txt_bloco_centro_bruto(TxtEstilo, const char *, int, int, int,
                                                          float, float, float, float, float, int);

typedef struct { int id; GfxRect r; const char *rotulo; } FeuiItem;

static FarolEnvioUiTela telaAtual = FEUI_FECHADO;
static int              focoAtual = FEUI_B_AGORA_NAO;
static int              incluirLog;
static int              envIniciado;
static int              fecharPendente, voltarPendente, pedidoPendente;
static int              recarregarPendente, doFarolPendente, doFarolOkPendente = -1;
static int              envioPendenteSubmeter;
static int              temUltGeracao;
static uint64_t         ultGeracao;
static float            respiraMs;
static float            t4Ms = FEUI_T4_MS;
static ResolverEnviado  enviados[RES_ENVIADOS_MAX];
static int              enviadosN, enviadosInicio;
static char             apagarPendente[sizeof enviados[0].codigo];

/* Contexto capturado ao abrir a fase de envio */
static int              ctxSintoma = RES_S_GERAL;
static int              ctxVolta = RESOLVER_FASE_SINTOMA;
static int              ctxDoFarol;
static FarolVeredito    ctxVered;
static int              ctxTemVered;
static FarolFatos       ctxFatos;
static int              ctxEstados[RES_T_N];
static int              ctxTemEstados;
static char             ctxUltCodigo[8];
static char             ctxTitulo[sizeof ((CatItem *)0)->titulo];

/* Ultimo snapshot de farolenvio_info() para tela/QR */
static FarolEnvioInfo   envInfo;
static GLuint           texQr;
static char             qrUrl[256];
static char             qrOverride[256];

/* ------------------------------------------------------------------- QR --- */
static void liberar_qr(void) {
  if (texQr) {
    gfx_tex_esquecer(texQr);
    glDeleteTextures(1, &texQr);
    texQr = 0;
  }
  qrUrl[0] = '\0';
}

static void atualizar_qr_para(const char *codigo) {
  liberar_qr();
  if (!qrOverride[0] || strlen(codigo) != 6) return;
  for (size_t i = 0; i < 6; i++) {
    char c = codigo[i];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'))) return;
  }
  if (snprintf(qrUrl, sizeof qrUrl, "%s/v1/farol/r/%s", qrOverride, codigo) >= (int)sizeof qrUrl) {
    qrUrl[0] = '\0';
    return;
  }
  if (!qr_textura(&texQr, qrUrl)) texQr = 0;
}

/* ------------------------------------------------------- estado / transicao */
static int foco_padrao_para(FarolEnvioUiTela t) {
  switch (t) {
    case FEUI_TELA4_CONFIRMA:  return FEUI_B_AGORA_NAO;
    case FEUI_ENVIANDO:        return FEUI_B_VOLTAR;
    case FEUI_TELA5_ENVIADO:   return FEUI_B_PRONTO;
    case FEUI_TELA6_CORRIGIDO: return FEUI_B_FECHAR;
    case FEUI_PENDENTE:        return FEUI_B_PRONTO;
    case FEUI_FALHOU_RECUSOU:  return FEUI_B_TENTAR;
    case FEUI_FALHOU_429:      return FEUI_B_PRONTO;
    case FEUI_FALHOU_SEM_CONTA:
    case FEUI_LISTA_ENVIADOS: return FEUI_B_FECHAR;
    default:                   return FEUI_B_PRONTO;
  }
}

static FarolEnvioUiTela tela_de_info(const FarolEnvioInfo *inf) {
  switch (inf->estado) {
    case FAROLENVIO_ENVIANDO:     return FEUI_ENVIANDO;
    case FAROLENVIO_OK:           return FEUI_TELA5_ENVIADO;
    case FAROLENVIO_JA_CORRIGIDO: return FEUI_TELA6_CORRIGIDO;
    case FAROLENVIO_PENDENTE:     return FEUI_PENDENTE;
    case FAROLENVIO_FALHOU:
      if (inf->motivo == FAROLENVIO_M_LIMITE) return FEUI_FALHOU_429;
      if (inf->motivo == FAROLENVIO_M_CONTA)  return FEUI_FALHOU_SEM_CONTA;
      return FEUI_FALHOU_RECUSOU;
    default:
      return FEUI_TELA4_CONFIRMA;
  }
}

static void ir_tela(FarolEnvioUiTela t) {
  if (t != FEUI_TELA5_ENVIADO) liberar_qr();
  t4Ms = t == FEUI_TELA5_ENVIADO && telaAtual == FEUI_ENVIANDO &&
         !ajustes_animacoes_reduzidas() ? 0 : FEUI_T4_MS;
  telaAtual = t;
  focoAtual = foco_padrao_para(t);
  if (t == FEUI_TELA5_ENVIADO) atualizar_qr_para(envInfo.codigo);
}

/* -------------------------------------------------------- montar pacote --- */
static const char *map_container(const char *s) {
  static const char *const OK[] = { "mkv", "mp4", "ts", "hls", "dash", "avi", "webm", "outro" };
  size_t i;
  if (!s || !*s) return "x";
  for (i = 0; i < sizeof OK / sizeof *OK; i++)
    if (strcmp(s, OK[i]) == 0) return OK[i];
  return "outro";
}

static void montar_perfil_envio(FarolPerfil *p) {
  int i, nAdd, ativos = 0;
  unsigned tipos = 0, debMask = 0, contas = 0;
  char masc[32];
  farolperfil_obter(p);

  p->aparelho.rede.offline = rede_saude_offline() ? 1 : 0;
  p->cliente.ajustes.glass_ui = ajustes_vidro() ? 1 : 0;

  nAdd = addons_n();
  if (nAdd < 0) nAdd = 0;
  for (i = 0; i < nAdd; i++) {
    if (addons_ativo(i)) ativos++;
    if (addons_fornece(i, ADD_CATALOGO)) tipos |= FAROL_ADDON_CATALOGO;
    if (addons_fornece(i, ADD_STREAM))   tipos |= FAROL_ADDON_FONTES;
    if (addons_fornece(i, ADD_LEGENDA))  tipos |= FAROL_ADDON_LEGENDAS;
    if (addons_fornece(i, ADD_META))     tipos |= FAROL_ADDON_META;
  }
  p->cliente.addons.total = nAdd;
  p->cliente.addons.ativos = ativos;
  if (p->cliente.addons.isolados < 0) p->cliente.addons.isolados = 0;
  p->cliente.addons.tipos_mask = tipos;

  for (i = 0; i < DEBRID_N; i++) {
    const char *id = debrid_servico_id(i);
    if (!id || !id[0]) continue;
    masc[0] = '\0';
    debrid_chave_mascarada(id, masc, sizeof masc);
    if (!masc[0]) continue;
    if (strcmp(id, "realdebrid") == 0 || strcmp(id, "real-debrid") == 0) debMask |= FAROL_DEBRID_REALDEBRID;
    else if (strcmp(id, "torbox") == 0) debMask |= FAROL_DEBRID_TORBOX;
    else if (strcmp(id, "premiumize") == 0) debMask |= FAROL_DEBRID_PREMIUMIZE;
    else if (strcmp(id, "alldebrid") == 0 || strcmp(id, "all-debrid") == 0) debMask |= FAROL_DEBRID_ALLDEBRID;
  }
  p->cliente.debrid_mask = debMask;

  if (trakt_ativo()) contas |= FAROL_CONTA_TRAKT;
  if (simkl_ativo()) contas |= FAROL_CONTA_SIMKL;
  p->cliente.contas_mask = contas;
}

static void disparar_envio(void) {
  FarolPacoteEntrada in;
  FarolPerfil perfil;
  FarolEnvioOpcoes op;
  const Stream *st;
  int i;

  farolpacote_entrada_padrao(&in);
  if (ctxSintoma == RES_S_GERAL) in.gatilho = FAROL_G_MANUAL;
  else if (ctxFatos.falhasSeguidas >= 2) in.gatilho = FAROL_G_FALHA_REPETIDA;
  else in.gatilho = FAROL_G_FALHA_SEM_CONSERTO;

  in.sintoma = farolpacote_sintoma_de_resolver(ctxSintoma);
  if (ctxTemVered && ctxVered.regra) {
    in.codigo = farolregra_codigo_nome((int)ctxVered.regra->codigo);
    if (ctxVered.regra->codigo != FAROL_C_NADA_ACHADO &&
        ctxVered.regra->estagio < RES_T_N)
      in.estagio = (int)ctxVered.regra->estagio;
  }
  if (ctxFatos.haFalha) in.erro = ctxFatos.erro;

  if (ctxSintoma != RES_S_GERAL && resolverregra_mascara(ctxSintoma) != 0 && ctxTemEstados) {
    in.tem_cadeia = 1;
    for (i = 0; i < RES_T_N; i++) in.cadeia[i].estado = ctxEstados[i];
  }

  st = stream_atual() >= 0 ? stream_item(stream_atual()) : NULL;
  if (st) {
    if (st->container[0]) in.midia.container = map_container(st->container);
    else if (st->mp4) in.midia.container = "mp4";
    if (st->dolbyVision > 0) in.midia.hdr = "dv";
    if (st->altura >= 2160) in.midia.res = "2160p";
    else if (st->altura >= 1080) in.midia.res = "1080p";
    else if (st->altura >= 720) in.midia.res = "720p";
    else if (st->altura >= 480) in.midia.res = "480p";
    if (st->tamanhoBytes > 0) in.midia.gb = (double)st->tamanhoBytes / 1000000000.0;
    if (st->debridServico > 0) in.midia.entrega = "debrid";
    else if (st->infoHash[0]) in.midia.entrega = "torrent";
    else if (st->url[0]) in.midia.entrega = "http";
  }
  if (strcmp(in.midia.hdr, "x") == 0) {
    if (ctxFatos.fonteDv > 0) in.midia.hdr = "dv";
    else if (ctxFatos.fonteHdr > 0) in.midia.hdr = "hdr10";
  }
  if (ctxFatos.sondaRange > 0) in.midia.http = ctxFatos.sondaRange;

  montar_perfil_envio(&perfil);
  in.perfil = &perfil;

  farolenvio_opcoes_padrao(&op);
  op.incluir_log = incluirLog ? 1 : 0;
  op.res_sintoma = ctxSintoma;

  doFarolPendente = ctxDoFarol ? 1 : 0;
  envioPendenteSubmeter = 0;
  if (!farol_enviar(&in, &op)) {
    farolenvio_info(&envInfo);
    if (farolenvio_em_voo() && envInfo.estado != FAROLENVIO_ENVIANDO) {
      /* J_CARREGAR/J_DESCARTAR em curso: submete no passo assim que encerrar. */
      envioPendenteSubmeter = 1;
      ir_tela(FEUI_ENVIANDO);
      return;
    }
  }
  farolenvio_info(&envInfo);
  if (!temUltGeracao) { ultGeracao = envInfo.geracao; temUltGeracao = 1; }
  else ultGeracao = envInfo.geracao;
  ir_tela(tela_de_info(&envInfo));
}

/* O mesmo layout fornece as caixas do D-pad, ponteiro e desenho. */
static int montar(FarolEnvioUiTela tela, FeuiItem *it, float ox, float oy, float alfa);

static int lista_ler(ResolverEnviado *itens) {
  char *dados = dados_ler(FAROLENVIO_ENVIADOS_ARQ);
  int n = resolverregra_enviados_ler(dados, (long)time(NULL), itens, RES_ENVIADOS_MAX);
  free(dados);
  return n;
}

static void lista_focar(int indice) {
  if (!enviadosN) {
    enviadosInicio = 0;
    focoAtual = FEUI_B_FECHAR;
    return;
  }
  int ultimoInicio = enviadosN > FEUI_LISTA_VISIVEIS ? enviadosN - FEUI_LISTA_VISIVEIS : 0;
  if (enviadosInicio > ultimoInicio) enviadosInicio = ultimoInicio;
  if (indice < 0) return; /* Os botões continuam em foco ao atualizar. */
  if (indice >= enviadosN) indice = enviadosN - 1;
  if (indice < enviadosInicio) enviadosInicio = indice;
  if (indice >= enviadosInicio + FEUI_LISTA_VISIVEIS) enviadosInicio = indice - FEUI_LISTA_VISIVEIS + 1;
  focoAtual = FEUI_B_ENVIADO_0 + indice;
}

static void abrir_lista(void) {
  enviadosN = lista_ler(enviados);
  enviadosInicio = 0;
  ir_tela(FEUI_LISTA_ENVIADOS);
  lista_focar(0);
}

static void lista_apagar(void) {
  /* O fio de envio também grava esse arquivo. A UI só edita quando ele está livre. */
  if (!apagarPendente[0] || farolenvio_em_voo()) return;
  ResolverEnviado itens[RES_ENVIADOS_MAX];
  char buf[RES_ENVIADOS_MAX * 40];
  int n = lista_ler(itens);
  int restantes = resolverregra_enviados_remover(itens, n, apagarPendente);
  apagarPendente[0] = '\0';
  if (restantes == n) return;
  if (!resolverregra_enviados_serializar(itens, restantes, buf, sizeof buf) && restantes) return;
  if (!dados_gravar(FAROLENVIO_ENVIADOS_ARQ, buf)) return;
  recarregarPendente = 1;
  if (telaAtual == FEUI_LISTA_ENVIADOS) {
    enviadosN = restantes;
    memcpy(enviados, itens, enviadosN * sizeof enviados[0]);
    lista_focar(focoAtual - FEUI_B_ENVIADO_0);
  }
}

void farolenvioui_abrir_lista(int voltaFase) {
  farolenvioui_abrir(RES_S_GERAL, voltaFase, 0, NULL, NULL, NULL, NULL);
  abrir_lista();
}

static void mover(int dx, int dy) {
  if (telaAtual == FEUI_LISTA_ENVIADOS && focoAtual >= FEUI_B_ENVIADO_0) {
    int proximo = focoAtual - FEUI_B_ENVIADO_0 + dy;
    if (dy && proximo >= 0 && proximo < enviadosN) lista_focar(proximo);
    else if (proximo == enviadosN) focoAtual = FEUI_B_FECHAR;
    return;
  }
  FeuiItem it[FEUI_MAX_IT];
  int n = montar(telaAtual, it, 0.0f, 0.0f, 0), i, cur = -1, melhor = -1;
  float cx, cy, bs = 1e9f;
  for (i = 0; i < n; i++) if (it[i].id == focoAtual) cur = i;
  if (cur < 0) { focoAtual = foco_padrao_para(telaAtual); return; }
  cx = it[cur].r.x + it[cur].r.w * 0.5f;
  cy = it[cur].r.y + it[cur].r.h * 0.5f;
  for (i = 0; i < n; i++) {
    float ax, ay, along, cross, s;
    if (i == cur) continue;
    ax = it[i].r.x + it[i].r.w * 0.5f - cx;
    ay = it[i].r.y + it[i].r.h * 0.5f - cy;
    along = ax * (float)dx + ay * (float)dy;
    cross = dx ? fabsf(ay) : fabsf(ax);
    if (along < 1.0f) continue;
    s = along + 3.0f * cross;
    if (s < bs) { bs = s; melhor = i; }
  }
  if (melhor >= 0) focoAtual = it[melhor].id;
}

static void acionar_ok(void) {
  if (telaAtual == FEUI_TELA4_CONFIRMA) {
    if (focoAtual == FEUI_B_TOGGLE_LOG) {
      incluirLog = !incluirLog;
    } else if (focoAtual == FEUI_B_MANDAR) {
      disparar_envio();
    } else if (focoAtual == FEUI_B_AGORA_NAO) {
      voltarPendente = 1;
      farolenvioui_fechar();
    }
  } else if (telaAtual == FEUI_ENVIANDO) {
    envioPendenteSubmeter = 0;
    farolenvio_cancelar();
    if (doFarolPendente) {
      doFarolOkPendente = 0;
      doFarolPendente = 0;
    }
    voltarPendente = 1;
    farolenvioui_fechar();
  } else if (telaAtual == FEUI_FALHOU_429 && focoAtual == FEUI_B_LISTA) {
    abrir_lista();
  } else if (telaAtual == FEUI_LISTA_ENVIADOS && focoAtual >= FEUI_B_ENVIADO_0) {
    int indice = focoAtual - FEUI_B_ENVIADO_0;
    if (!apagarPendente[0] && indice < enviadosN) {
      snprintf(apagarPendente, sizeof apagarPendente, "%s", enviados[indice].codigo);
      lista_apagar();
    }
  } else if (telaAtual == FEUI_LISTA_ENVIADOS && focoAtual == FEUI_B_MANDAR) {
    farolenvioui_abrir(RES_S_GERAL, ctxVolta, 0, NULL, NULL, NULL, NULL);
  } else if (telaAtual == FEUI_TELA5_ENVIADO || telaAtual == FEUI_PENDENTE ||
             telaAtual == FEUI_FALHOU_429 || telaAtual == FEUI_LISTA_ENVIADOS) {
    if (telaAtual == FEUI_PENDENTE && focoAtual == FEUI_B_CANCELAR &&
        !farolenvio_descartar_pendente()) return;
    voltarPendente = 1;
    farolenvioui_fechar();
  } else if (telaAtual == FEUI_TELA6_CORRIGIDO) {
    if (focoAtual == FEUI_B_ATUALIZAR) {
      const char *nova = atualizacao_nova();
      if (nova && nova[0]) atualizacao_abrir();
      else atualizacao_procurar_agora();
      fecharPendente = 1;
      farolenvioui_fechar();
    } else {
      voltarPendente = 1;
      farolenvioui_fechar();
    }
  } else if (telaAtual == FEUI_FALHOU_RECUSOU) {
    if (focoAtual == FEUI_B_TENTAR) {
      farolenvio_info(&envInfo);
      if (envInfo.temPendente && farolenvio_retentar()) {
        farolenvio_info(&envInfo);
        ir_tela(tela_de_info(&envInfo));
      } else {
        disparar_envio();
      }
    } else {
      voltarPendente = 1;
      farolenvioui_fechar();
    }
  } else if (telaAtual == FEUI_FALHOU_SEM_CONTA) {
    if (focoAtual == FEUI_B_CONTAS) {
      pedidoPendente = RESOLVER_PEDIU_CONTAS;
      fecharPendente = 1;
      farolenvioui_fechar();
    } else {
      voltarPendente = 1;
      farolenvioui_fechar();
    }
  }
}

static void acionar_voltar(void) {
  if (telaAtual == FEUI_ENVIANDO) {
    envioPendenteSubmeter = 0;
    farolenvio_cancelar();
    if (doFarolPendente) {
      doFarolOkPendente = 0;
      doFarolPendente = 0;
    }
  }
  voltarPendente = 1;
  farolenvioui_fechar();
}

/* ---------------------------------------------------------------- API ----- */
int farolenvioui_presente(void) { return 1; }
int farolenvioui_ativo(void) { return telaAtual != FEUI_FECHADO; }
FarolEnvioUiTela farolenvioui_tela(void) { return telaAtual; }
int farolenvioui_foco(void) { return focoAtual; }
int farolenvioui_incluir_log(void) { return incluirLog; }
const char *farolenvioui_qr_url(void) { return qrUrl; }
int farolenvioui_qr_ativo(void) { return texQr != 0; }
const char *farolenvioui_codigo_exibir(void) { return envInfo.codigoExibir; }

void farolenvioui_definir_url(const char *baseUrl) {
  farolenvio_definir_url(baseUrl);
}

void farolenvioui_definir_url_qr(const char *baseUrl) {
  liberar_qr();
  snprintf(qrOverride, sizeof qrOverride, "%s", baseUrl ? baseUrl : "");
  size_t n = strlen(qrOverride);
  while (n > 0 && qrOverride[n - 1] == '/') qrOverride[--n] = '\0';
}

void farolenvioui_abrir(int sintoma, int voltaFase, int doFarol,
                        const FarolVeredito *vered, const FarolFatos *ff,
                        const int *estados, const char *ultCodigo) {
  if (!envIniciado) { farolenvio_iniciar(); envIniciado = 1; }
  incluirLog = 0; /* SEMPRE nasce desligado (opt-in) e reseta ao reabrir */
  fecharPendente = 0;
  voltarPendente = 0;
  pedidoPendente = RESOLVER_PEDIU_NADA;
  ctxSintoma = sintoma;
  ctxVolta = voltaFase;
  ctxDoFarol = doFarol ? 1 : 0;
  ctxTemVered = vered != NULL;
  if (vered) ctxVered = *vered; else memset(&ctxVered, 0, sizeof ctxVered);
  if (ff) ctxFatos = *ff; else memset(&ctxFatos, 0, sizeof ctxFatos);
  ctxTemEstados = estados != NULL;
  if (estados) memcpy(ctxEstados, estados, sizeof ctxEstados);
  else memset(ctxEstados, 0, sizeof ctxEstados);
  snprintf(ctxUltCodigo, sizeof ctxUltCodigo, "%s", ultCodigo ? ultCodigo : "");
  ctxTitulo[0] = '\0';
  if (resolverregra_sintoma_valido(sintoma) && player_ultimo_titulo) {
    CatItem item;
    if (player_ultimo_titulo(&item, NULL, NULL))
      snprintf(ctxTitulo, sizeof ctxTitulo, "%s", item.titulo);
  }

  farolenvio_info(&envInfo);
  if (!temUltGeracao) { ultGeracao = envInfo.geracao; temUltGeracao = 1; }
  if (envInfo.estado == FAROLENVIO_ENVIANDO) ir_tela(FEUI_ENVIANDO);
  else ir_tela(FEUI_TELA4_CONFIRMA);
}

void farolenvioui_fechar(void) {
  envioPendenteSubmeter = 0;
  liberar_qr();
  telaAtual = FEUI_FECHADO;
}

void farolenvioui_esquecer(void) {
  farolenvioui_fechar();
  envioPendenteSubmeter = 0;
  incluirLog = 0;
  envIniciado = 0;
  fecharPendente = 0;
  voltarPendente = 0;
  pedidoPendente = RESOLVER_PEDIU_NADA;
  recarregarPendente = 0;
  doFarolPendente = 0;
  doFarolOkPendente = -1;
  temUltGeracao = 0;
  ultGeracao = 0;
  respiraMs = 0.0f;
  t4Ms = FEUI_T4_MS;
  enviadosN = enviadosInicio = 0;
  apagarPendente[0] = '\0';
  qrOverride[0] = '\0';
  ctxSintoma = RES_S_GERAL;
  ctxVolta = RESOLVER_FASE_SINTOMA;
  ctxDoFarol = 0;
  ctxTemVered = 0;
  ctxTemEstados = 0;
  ctxUltCodigo[0] = '\0';
  ctxTitulo[0] = '\0';
  memset(&ctxVered, 0, sizeof ctxVered);
  memset(&ctxFatos, 0, sizeof ctxFatos);
  memset(ctxEstados, 0, sizeof ctxEstados);
  memset(&envInfo, 0, sizeof envInfo);
}

void farolenvioui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (telaAtual == FEUI_FECHADO || !e || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    acionar_voltar();
    return;
  }
  if (t4Ms < FEUI_T4_MS * .5f && !ajustes_animacoes_reduzidas()) return;
  if (telaAtual == FEUI_ENVIANDO) {
    if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat) acionar_ok();
    return;
  }
  if (k == SDLK_LEFT)  { mover(-1, 0); return; }
  if (k == SDLK_RIGHT) { mover(1, 0); return; }
  if (k == SDLK_UP)    { mover(0, -1); return; }
  if (k == SDLK_DOWN)  { mover(0, 1); return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (!e->key.repeat) acionar_ok();
    return;
  }
}

int farolenvioui_passo(float dt, int *outPedido, int *outFechar,
                       int *outVolta, int *outRecarregar,
                       int *outDoFarolOk) {
  FarolEnvioEstado st;
  int mudou = 0;

  if (!envIniciado) { farolenvio_iniciar(); envIniciado = 1; }
  lista_apagar();
  farolenvio_passo();
  if (ajustes_animacoes_reduzidas()) t4Ms = FEUI_T4_MS;
  else if (dt > 0 && t4Ms < FEUI_T4_MS) t4Ms = fminf(FEUI_T4_MS, t4Ms + dt * 1000);
  if (envioPendenteSubmeter && telaAtual == FEUI_ENVIANDO && !farolenvio_em_voo()) {
    disparar_envio();
  }

  if (dt > 0.0f && telaAtual == FEUI_ENVIANDO && !ajustes_animacoes_reduzidas()) {
    respiraMs = fmodf(respiraMs + dt * 1000.0f, FEUI_RESP_MS);
  } else if (ajustes_animacoes_reduzidas()) {
    respiraMs = 0.0f;
  }

  st = farolenvio_info(&envInfo);
  if (!temUltGeracao || envInfo.geracao != ultGeracao) {
    temUltGeracao = 1;
    ultGeracao = envInfo.geracao;
    if (st == FAROLENVIO_OK && envInfo.codigoNovo) {
      recarregarPendente = 1;
      if (telaAtual == FEUI_LISTA_ENVIADOS) {
        enviadosN = lista_ler(enviados);
        lista_focar(focoAtual - FEUI_B_ENVIADO_0);
      }
      snprintf(ctxUltCodigo, sizeof ctxUltCodigo, "%s", envInfo.codigo);
    }
    if (doFarolPendente && st != FAROLENVIO_ENVIANDO && st != FAROLENVIO_PENDENTE &&
        st != FAROLENVIO_OCIOSO) {
      doFarolOkPendente = (st == FAROLENVIO_OK) ? 1 : 0;
      doFarolPendente = 0;
    }
    if (telaAtual == FEUI_ENVIANDO || telaAtual == FEUI_PENDENTE) {
      if (st != FAROLENVIO_OCIOSO && st != FAROLENVIO_CANCELADO) {
        ir_tela(tela_de_info(&envInfo));
      }
    }
  }

  if (outPedido) { *outPedido = pedidoPendente; if (pedidoPendente) mudou = 1; }
  if (outFechar) { *outFechar = fecharPendente; if (fecharPendente) mudou = 1; }
  if (outVolta)  { *outVolta = voltarPendente;  if (voltarPendente) mudou = 1; }
  if (outRecarregar) { *outRecarregar = recarregarPendente; if (recarregarPendente) mudou = 1; }
  if (outDoFarolOk) { *outDoFarolOk = doFarolOkPendente; if (doFarolOkPendente >= 0) mudou = 1; }

  pedidoPendente = RESOLVER_PEDIU_NADA;
  fecharPendente = 0;
  voltarPendente = 0;
  recarregarPendente = 0;
  doFarolOkPendente = -1;
  return mudou;
}

/* --------------------------------------------------------------- desenho */

static void pt_foco(int id, int nada) { (void)nada; focoAtual = id; }

static void item(FeuiItem *it, int *n, int id, GfxRect r, const char *rotulo) {
  if (*n < FEUI_MAX_IT) it[(*n)++] = (FeuiItem){ id, r, rotulo };
}

static void acoes(FeuiItem *it, int *n, float x, float y, float w,
                  int id1, const char *rot1, int id2, const char *rot2) {
  float bw = id2 ? (w - NV_SP_BUTTONS) * .5f : w;
  item(it, n, id1, (GfxRect){ x, y, bw, MODAL21_BOTAO_H }, rot1);
  if (id2) item(it, n, id2, (GfxRect){ x + bw + NV_SP_BUTTONS, y, bw, MODAL21_BOTAO_H }, rot2);
}

static const char *rotulo_espelho(const char *chave) {
  static const struct { const char *campo, *rotulo; } compacto[] = {
    { FT_VAI_MODELO, "Modelo e sistema da TV" },
    { FT_VAI_REDE, "Estado da rede, sem IP" },
    { FT_VAI_FORMATO, "Codec de vídeo, HDR, áudio" },
    { FT_VAI_AJUSTES, "Ajustes alterados" },
    { FT_VAI_ADDONS, "Add-ons (quantidade e tipos)" },
    { FT_VAI_SERVICOS, "Serviços vinculados, sem conta" },
    { FT_VAI_EVENTOS, "Últimos 5 min de eventos técnicos" },
    { FT_NUNCA_TITULOS, "Nome do filme ou série" },
  };
  for (size_t i = 0; i < sizeof compacto / sizeof compacto[0]; i++)
    if (strcmp(chave, compacto[i].campo) == 0) return i18n(compacto[i].rotulo);
  return i18n(chave);
}

static float coluna(float x, float y, float w, int inclui, float alfa) {
  size_t n;
  const char *const *linhas = inclui ? farolvai_vai_junto(&n) : farolvai_nunca_vai(&n);
  const float inicio = y, ic = 18.0f, linha = 26.0f;
  const char *rotulo = inclui ? FT_VAI_JUNTO : FT_NUNCA_VAI;
  fr_texto(TXT_PAPEL_CAPTION, i18n(rotulo), x, y, w, NV_C_GLASS_FG_55, alfa);
  y += NV_TXT_CAPTION_SIZE + NV_SP_FLOW00_CAPTION + 3;
  for (size_t i = 0; i < n; i++) {
    if (alfa > .002f)
      gfx_icone((GfxRect){ x, y + 3, ic, ic }, inclui ? "aj_check" : "aj_x",
                GFX_TOK_RGB(FR_TEXTO), .72f * alfa);
    unsigned cor = inclui ? FR_TEXTO : NV_C_GLASS_FG_66;
    float maxW = w - ic - NV_SP_FLOW00_CAPTION - (inclui && i + 1 == n ? NV_SP_BLOCKS : 0);
    y += txt_bloco(TXT_PAPEL_BODY, rotulo_espelho(linhas[i]), GFX_TOK_BYTES(cor),
                   x + ic + NV_SP_FLOW00_CAPTION, y, maxW,
                   linha, GFX_TOK_A(cor) * alfa, 3) + NV_SP_FLOW00_CAPTION;
  }
  return y - inicio - NV_SP_FLOW00_CAPTION;
}

static const char *descricao_anexo(void) { return i18n(incluirLog ? FR_ANEXO_ON : FR_ANEXO_OFF); }

static void toggle(GfxRect r, int focado, float alfa) {
  const float lx = r.x, tw = r.w - 88.0f;
  GfxRect trilha = { r.x + r.w - 64, r.y + (r.h - 36) * .5f, 64, 36 };
  GfxRect disco = { trilha.x + (incluirLog ? 32 : 4), trilha.y + 4, 28, 28 };
  unsigned tinta = FR_TEXTO, meta = FR_SUAVE;
  if (focado) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    GfxRect foco = { r.x - NV_SP_BUTTONS, r.y - NV_SP_IN_BADGE, r.w + 2 * NV_SP_BUTTONS, r.h + NV_SP_IN_BADGE + NV_SP_BUTTONS };
    gfx_cor(foco, (float)NV_R_TILE / foco.h, ar, ag, ab, alfa);
    unsigned v = (unsigned)(ajustes_acento_tinta(NULL, NULL, NULL) * 255);
    tinta = (v << 24) | (v << 16) | (v << 8) | 255u;
    meta = tinta;
  }
  fr_texto(TXT_PAPEL_BODY_L, i18n(FR_ANEXO), lx, r.y, tw, tinta, alfa);
  fr_bloco(descricao_anexo(), (GfxRect){ lx, r.y + 30, tw, 0 }, meta, alfa, 3);

  /* B17: o fundo focado usa acento. A trilha permanece em tinta neutra. */
  unsigned corTrilha = ajustes_vidro() && !focado
    ? (incluirLog ? NV_C_GLASS_SEG_ON : NV_C_GLASS_SEG)
    : (incluirLog ? NV_C_SOLID_SEG_ON : NV_C_SOLID_SEG);
  fr_cor(trilha, trilha.h * .5f, corTrilha, alfa);
  if (focado)
    gfx_anel(trilha, .5f, 2, GFX_TOK_RGB(NV_C_GLASS_FG), .78f * alfa);
  fr_cor(disco, disco.h * .5f, incluirLog ? NV_C_GLASS_FG : NV_C_GLASS_FG_55, alfa);
}

static int desenhar_previa(FarolEnvioUiTela tela, FeuiItem *it, float ox, float oy, float alfa) {
  const float pad = NV_SP_TV_SAFE, w = 840.0f - 2 * pad, cw = (w - NV_SP_COLUMNS) * .5f;
  const char *corpo = i18n(FR_ENVIO_CORPO);
  float cwCorpo = w - NV_SP_COLUMNS - NV_SP_ITEMS;
  float hc = fr_bloco(corpo, (GfxRect){ 0, 0, cwCorpo, 0 }, FR_SUAVE, 0, 4);
  float he = fmaxf(coluna(0, 0, cw, 1, 0), coluna(0, 0, cw, 0, 0));
  float ht = 30 + fr_bloco(descricao_anexo(), (GfxRect){ 0, 0, w - 88, 0 }, FR_SUAVE, 0, 3);
  float h = 2 * pad + 36 + hc + he + ht + 4 * NV_SP_BLOCKS + 2 * NV_SP_ITEMS + MODAL21_BOTAO_H;
  GfxRect r = { ox + 540, oy + fminf((NV_TELA_H - h) * .5f + 27, NV_TELA_H - h - NV_SP_TV_SAFE), 840, h };
  float x = r.x + pad, y = r.y + pad + 36 + NV_SP_BLOCKS;
  if (alfa > .002f) {
    fr_painel(r, 0, alfa);
    fr_topo(r, pad, r.y + pad, i18n(FR_ENVIO_TITULO), alfa);
    fr_bloco(corpo, (GfxRect){ x, y, cwCorpo, 0 }, FR_SUAVE, alfa, 4);
  }
  y += hc + NV_SP_BLOCKS;
  if (alfa > .002f) {
    coluna(x, y, cw, 1, alfa);
    coluna(x + cw + NV_SP_COLUMNS, y, cw, 0, alfa);
  }
  y += he + NV_SP_BLOCKS + NV_SP_ITEMS;
  int n = 0;
  item(it, &n, FEUI_B_TOGGLE_LOG, (GfxRect){ x, y, w, ht }, FR_ANEXO);
  if (tela == FEUI_ENVIANDO)
    acoes(it, &n, x, y + ht + NV_SP_BLOCKS + NV_SP_ITEMS, w,
          FEUI_B_VOLTAR, FT_ACAO_VOLTAR, FEUI_B_ESTADO, FT_ENVIANDO);
  else
    acoes(it, &n, x, y + ht + NV_SP_BLOCKS + NV_SP_ITEMS, w,
          FEUI_B_AGORA_NAO, FT_ACAO_AGORA_NAO, FEUI_B_MANDAR, FR_ENVIO_ACAO);
  return n;
}

static int desenhar_folha(FarolEnvioUiTela tela, FeuiItem *it, float ox, float oy, float alfa) {
  int sucesso = tela == FEUI_TELA5_ENVIADO;
  const float pad = NV_R_PANEL_LG, w = sucesso ? 696 : 576;
  GfxRect r = { ox + (sucesso ? 1112 : 1232), oy + 31, w + 2 * pad, 0 };
  float x = r.x + pad, y = r.y + NV_SP_BUTTONS + 40 + NV_SP_BLOCKS;
  const char *corpo = i18n(sucesso ? FR_CODIGO_CORPO : FR_LISTA_CORPO);
  float hCorpo = fr_bloco(corpo, (GfxRect){ 0, 0, w, 0 }, FR_SUAVE, 0, 3);
  float hVazio = 0;
  if (!sucesso && !enviadosN) {
    hVazio = 72 + 2 * NV_SP_ITEMS + 36 + fr_bloco(i18n(FR_LISTA_VAZIA_CORPO),
             (GfxRect){ 0, 0, w - 2 * NV_SP_BLOCKS, 0 }, FR_SUAVE, 0, 4) + 2 * NV_SP_BLOCKS;
  }
  int visiveis = enviadosN < FEUI_LISTA_VISIVEIS ? enviadosN : FEUI_LISTA_VISIVEIS;
  float hLista = visiveis * (MODAL21_BOTAO_H + NV_SP_BUTTONS);
  if (enviadosN > visiveis) hLista += 28.0f;
  float acoesY = y + hCorpo + NV_SP_BLOCKS + NV_SP_ITEMS +
                  (sucesso ? 30 + 62 + 2 * NV_SP_BLOCKS : hVazio + hLista + NV_SP_BLOCKS);
  int n = 0;
  r.h = acoesY - r.y + MODAL21_BOTAO_H + pad;
  if (alfa > .002f) {
    fr_painel(r, 1, alfa);
    GfxRect topo = r;
    float topoY = r.y + NV_SP_BUTTONS + 3;
    if (sucesso) {
      GfxRect gota = { x, topoY + 7, 19, 19 };
      gfx_cor(gota, .36f, GFX_TOK_RGB(NV_C_SENSE_VIOLET), alfa);
      gfx_cor((GfxRect){ gota.x + 2, gota.y + 2, 8, 8 }, .5f, GFX_TOK_RGB(NV_C_SENSE_CYAN), .86f * alfa);
      topo.x += 31;
      topo.w -= 31;
    }
    fr_topo(topo, pad, topoY, i18n(sucesso ? FR_NOME : FR_LISTA), alfa);
    if (sucesso) {
      gfx_icone((GfxRect){ x, y + 4, 22, 22 }, "aj_check", GFX_TOK_RGB(NV_C_PRESSURE_OK), alfa);
      fr_texto(TXT_PAPEL_BODY_L, i18n(FR_ENVIADO), x + 32, y, w - 32, FR_TEXTO, alfa);
      y += 30 + NV_SP_BLOCKS;
      fr_texto(TXT_PAPEL_HERO, envInfo.codigoExibir, x, y, w, FR_TEXTO, alfa);
      y += 62 + NV_SP_BLOCKS;
    }
    fr_bloco(corpo, (GfxRect){ x, y, w, 0 }, FR_SUAVE, alfa, 3);
    if (!sucesso) {
      y += hCorpo + NV_SP_BLOCKS;
      if (hVazio > 0) {
        float iy = y + NV_SP_BLOCKS;
        gfx_icone((GfxRect){ x + (w - 32) * .5f, iy + 20, 32, 32 }, "aj_inbox", GFX_TOK_RGB(FR_TEXTO), alfa);
        iy += 72 + NV_SP_ITEMS;
        TxtLinha titulo = txt_linha_corta(TXT_PAPEL_TITLE, i18n(FR_LISTA_VAZIA), GFX_TOK_BYTES(FR_TEXTO), 255, w);
        txt_desenhar_alpha(titulo, x + (w - titulo.w) * .5f, iy, alfa);
        if (txt_bloco_centro_bruto)
          txt_bloco_centro_bruto(TXT_PAPEL_BODY, i18n(FR_LISTA_VAZIA_CORPO), GFX_TOK_BYTES(FR_SUAVE),
                                x + (w - 520) * .5f, iy + 36 + NV_SP_ITEMS, 520, FR_LINHA,
                                GFX_TOK_A(FR_SUAVE) * alfa, 4);
      }
    }
  }
  if (!sucesso && visiveis) {
    float linhaY = r.y + NV_SP_BUTTONS + 40 + 2 * NV_SP_BLOCKS + hCorpo;
    for (int i = 0; i < visiveis; i++) {
      int id = FEUI_B_ENVIADO_0 + enviadosInicio + i;
      GfxRect linha = { x, linhaY, w, MODAL21_BOTAO_H };
      item(it, &n, id, linha, "Apagar");
      linhaY += MODAL21_BOTAO_H + NV_SP_BUTTONS;
    }
    if (enviadosN > visiveis && alfa > .002f) {
      char contador[48];
      snprintf(contador, sizeof contador, i18n("%d de %d"), enviadosInicio + visiveis, enviadosN);
      fr_texto(TXT_PAPEL_CAPTION, contador, x, linhaY, w, FR_SUAVE, alfa);
    }
  }
  if (sucesso) acoes(it, &n, x, acoesY, 134, FEUI_B_PRONTO, FT_ACAO_PRONTO, 0, NULL);
  else acoes(it, &n, x, acoesY, w, FEUI_B_FECHAR, FT_ACAO_FECHAR, FEUI_B_MANDAR, "Enviar registro");
  return n;
}

static void desenhar_linha_enviada(const FeuiItem *item, int foco, float alfa) {
  if (alfa <= .002f) return;
  GfxRect r = item->r;
  const ResolverEnviado *enviado = &enviados[item->id - FEUI_B_ENVIADO_0];
  unsigned tinta = FR_TEXTO;
  if (foco) {
    float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor(r, .5f, ar, ag, ab, alfa);
    unsigned v = (unsigned)(ajustes_acento_tinta(NULL, NULL, NULL) * 255);
    tinta = (v << 24) | (v << 16) | (v << 8) | 255u;
  }
  char codigo[16];
  if (!resolverregra_codigo_exibir(enviado->codigo, codigo, sizeof codigo))
    snprintf(codigo, sizeof codigo, "%s", enviado->codigo);
  TxtEstilo estilo = foco ? TXT_PAPEL_T22B : TXT_PAPEL_BODY_L;
  TxtLinha esq = txt_linha_corta(estilo, codigo, GFX_TOK_BYTES(tinta), 255, r.w * .4f);
  TxtLinha dir = txt_linha_corta(estilo, i18n(item->rotulo), GFX_TOK_BYTES(tinta), 255, r.w * .5f);
  txt_desenhar_alpha(esq, r.x + NV_SP_BLOCKS, r.y + (r.h - esq.h) * .5f, alfa);
  txt_desenhar_alpha(dir, r.x + r.w - NV_SP_BLOCKS - dir.w, r.y + (r.h - dir.h) * .5f, alfa);
}

static void campo(float x, float y, float w, const char *rotulo, const char *valor, float alfa) {
  fr_texto(TXT_PAPEL_CAPTION, i18n(rotulo), x, y + 3, 200, NV_C_GLASS_FG_55, alfa);
  fr_texto(TXT_PAPEL_BODY_L, valor, x + 224, y, w - 224, FR_TEXTO, alfa);
}

static int desenhar_estado(FarolEnvioUiTela tela, FeuiItem *it, float ox, float oy, float alfa) {
  const float pad = NV_SP_TV_SAFE, w = 840.0f - 2 * pad;
  const char *titulo, *corpo, *rot1, *rot2 = NULL;
  int id1, id2 = 0;
  float extra = 0;
  char tituloBuf[256];
  switch (tela) {
    case FEUI_PENDENTE:
      titulo = FR_PENDENTE;
      corpo = envInfo.motivo == FAROLENVIO_M_OFFLINE ? FR_PENDENTE_CORPO : FT_PENDENTE_24H;
      id1 = FEUI_B_PRONTO; rot1 = FT_ACAO_PRONTO;
      id2 = FEUI_B_CANCELAR; rot2 = FR_CANCELAR; extra = 3 * 36;
      break;
    case FEUI_FALHOU_RECUSOU:
      titulo = FR_FALHA; corpo = FR_FALHA_CORPO; id1 = FEUI_B_TENTAR; rot1 = FT_ACAO_TENTAR;
      id2 = FEUI_B_FECHAR; rot2 = FT_ACAO_FECHAR;
      break;
    case FEUI_FALHOU_429:
      titulo = FR_LIMITE; corpo = FR_LIMITE_CORPO; id1 = FEUI_B_PRONTO; rot1 = FT_ACAO_PRONTO;
      id2 = FEUI_B_LISTA; rot2 = FR_VER_ENVIOS; extra = 2 * 36;
      break;
    case FEUI_FALHOU_SEM_CONTA:
      titulo = FR_ENTRAR; corpo = FR_ENTRAR_CORPO; id1 = FEUI_B_FECHAR; rot1 = FT_ACAO_FECHAR;
      id2 = FEUI_B_CONTAS; rot2 = "Entrar";
      break;
    case FEUI_TELA6_CORRIGIDO:
      snprintf(tituloBuf, sizeof tituloBuf, i18n(FR_CORRIGIDO), envInfo.conhecidoVersao);
      titulo = tituloBuf; corpo = FR_CORRIGIDO_CORPO; id1 = FEUI_B_FECHAR; rot1 = "Depois";
      id2 = FEUI_B_ATUALIZAR; rot2 = "Atualizar agora";
      break;
    default:
      return 0;
  }
  float hc = corpo ? fr_bloco(i18n(corpo), (GfxRect){ 0, 0, w, 0 }, FR_SUAVE, 0, 4) : 0;
  float h = 2 * pad + 36 + hc + 2 * NV_SP_BLOCKS + NV_SP_ITEMS + MODAL21_BOTAO_H +
            (extra > 0 ? NV_SP_BLOCKS + extra : 0);
  GfxRect r = { ox + 540, oy + (NV_TELA_H - h) * .5f, 840, h };
  float x = r.x + pad, y = r.y + pad + 36 + NV_SP_BLOCKS;
  if (alfa > .002f) {
    fr_painel(r, 0, alfa);
    fr_topo(r, pad, r.y + pad, i18n(titulo), alfa);
    if (corpo) fr_bloco(i18n(corpo), (GfxRect){ x, y, w, 0 }, FR_SUAVE, alfa, 4);
  }
  y += hc;
  if (extra > 0) {
    y += NV_SP_BLOCKS;
    if (alfa > .002f) {
      if (tela == FEUI_PENDENTE) {
        char hora[32] = "", quando[64] = "", assunto[224];
        if (envInfo.pendenteCriado && ajustes_relogio_12h) {
          time_t criado = (time_t)envInfo.pendenteCriado, agora = time(NULL);
          struct tm diaCriado, diaAtual;
          hora_tela_t(hora, sizeof hora, criado);
          int hoje = localtime_r(&criado, &diaCriado) && localtime_r(&agora, &diaAtual) &&
                     diaCriado.tm_year == diaAtual.tm_year && diaCriado.tm_yday == diaAtual.tm_yday;
          if (hoje) snprintf(quando, sizeof quando, i18n("Hoje às %s"), hora);
          else snprintf(quando, sizeof quando, "%s", hora);
        }
        const char *tipo = i18n(ctxSintoma == RES_S_GERAL ? FR_RELATORIO : FR_ERRO_REPRODUCAO);
        snprintf(assunto, sizeof assunto, "%s%s%s", tipo, ctxTitulo[0] ? " · " : "", ctxTitulo);
        campo(x, y, w, FR_RELATORIO, assunto, alfa);
        campo(x, y + 36, w, FR_INCLUI, i18n(envInfo.incluirLog ? FR_ANEXO_RESUMO_ON : FR_ANEXO_RESUMO_OFF), alfa);
        if (quando[0]) campo(x, y + 72, w, FR_AGUARDANDO, quando, alfa);
      } else if (tela == FEUI_FALHOU_429) {
        char ultimo[16];
        const char *codigo = envInfo.codigo[0] ? envInfo.codigo : ctxUltCodigo;
        if (!resolverregra_codigo_exibir(codigo, ultimo, sizeof ultimo)) snprintf(ultimo, sizeof ultimo, "—");
        campo(x, y, w, FR_ULTIMO_CODIGO, ultimo, alfa);
        campo(x, y + 36, w, FR_PROXIMO_ENVIO, i18n(FR_PROXIMO_VALOR), alfa);
      }
    }
    y += extra;
  }
  int n = 0;
  acoes(it, &n, x, y + NV_SP_BLOCKS + NV_SP_ITEMS, w, id1, rot1, id2, rot2);
  return n;
}

static int montar(FarolEnvioUiTela tela, FeuiItem *it, float ox, float oy, float alfa) {
  if (tela == FEUI_TELA4_CONFIRMA || tela == FEUI_ENVIANDO)
    return desenhar_previa(tela, it, ox, oy, alfa);
  if (tela == FEUI_TELA5_ENVIADO || tela == FEUI_LISTA_ENVIADOS)
    return desenhar_folha(tela, it, ox, oy, alfa);
  return desenhar_estado(tela, it, ox, oy, alfa);
}

void farolenvioui_desenhar(float ox, float oy, float a) {
  if (telaAtual == FEUI_FECHADO || a <= .002f) return;
  FarolEnvioUiTela visivel = telaAtual;
  float alfa = a;
  if (t4Ms < FEUI_T4_MS) {
    /* A Pergunta sai antes da Folha. Só uma instância de relógio é desenhada. */
    if (t4Ms < FEUI_T4_SAIDA_MS) {
      visivel = FEUI_TELA4_CONFIRMA;
      alfa *= 1 - t4Ms / FEUI_T4_SAIDA_MS;
    } else {
      float restante = (FEUI_T4_MS - t4Ms) / (FEUI_T4_MS - FEUI_T4_SAIDA_MS);
      alfa *= 1 - restante * restante;
    }
  }
  fr_veu(a);
  FeuiItem it[FEUI_MAX_IT];
  int n = montar(visivel, it, ox, oy, alfa);
  for (int i = 0; i < n; i++) {
    int focado = it[i].id == (telaAtual == visivel ? focoAtual : FEUI_B_AGORA_NAO);
    if (it[i].id == FEUI_B_TOGGLE_LOG) {
      if (alfa > .002f) toggle(it[i].r, focado, alfa);
    } else if (it[i].id >= FEUI_B_ENVIADO_0) {
      desenhar_linha_enviada(&it[i], focado, alfa);
    } else {
      unsigned cor = it[i].id == FEUI_B_CANCELAR ? NV_C_PRESSURE_CRIT : FR_TEXTO;
      float opacidade = alfa;
      if (it[i].id == FEUI_B_ESTADO)
        opacidade *= ajustes_animacoes_reduzidas() ? .66f : .725f + .275f * cosf(respiraMs / FEUI_RESP_MS * 6.2831853f);
      fr_botao(it[i].r, i18n(it[i].rotulo), focado, cor, opacidade);
    }
    if (telaAtual == visivel && alfa >= .5f &&
        (visivel != FEUI_ENVIANDO || it[i].id == FEUI_B_VOLTAR))
      ponteiro_alvo(it[i].r.x, it[i].r.y, it[i].r.w, it[i].r.h, pt_foco, NULL, it[i].id, 0);
  }
}
