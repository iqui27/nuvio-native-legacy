/* Nuvio Companion — pure protocol/state engine (CompMotor) and async TV client. */

#ifndef COMP_MOTOR_PURO
#define _POSIX_C_SOURCE 200809L
#endif

#include "companion.h"
#include "js.h"
#include "jsw.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef COMP_MOTOR_PURO
#ifndef i18n
#define i18n(s) (s)
#endif
#else
#include "dados.h"
#include "discordws.h"
#include "idioma.h"
#include "nvbackend.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "recomenda.h"
#include "rede.h"
#include "sessao.h"
#include "trakt.h"
#include <pthread.h>
#include <time.h>
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif
#endif

#ifndef NV_REC_URL
#define NV_REC_URL ""
#endif

#define COMP_ARQ_TV_ID "companion-tv.txt"
#define COMP_ARQ_ATIVO "companion-ativo.txt"
#define COMP_ARQ_TRAKT "companion-tv-trakt.txt"
#define COMP_HTTP_CAP  8
#define COMP_WS_OUT_CAP 8

static void copiar_str(char *dst, size_t n, const char *src) {
  size_t len;
  if (!dst || n == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  len = strlen(src);
  if (len >= n) len = n - 1;
  if (len > 0) memcpy(dst, src, len);
  dst[len] = '\0';
}

static int clamp_int_num(double v, int lo, int hi, int def) {
  if (!(v == v)) return def;
  if (v <= (double)lo) return lo;
  if (v >= (double)hi) return hi;
  return (int)v;
}

static const char *motivo_seguro(const char *motivo) {
  size_t i;
  if (!motivo || !motivo[0]) return COMP_MOTIVO_BUSCA;
  for (i = 0; motivo[i]; i++) {
    unsigned char c = (unsigned char)motivo[i];
    if (i >= 31 || !((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
      return COMP_MOTIVO_BUSCA;
  }
  return motivo;
}

#ifndef COMP_MOTOR_PURO
static int eh_hex32(const char *s) {
  int i;
  if (!s) return 0;
  for (i = 0; i < 32; i++) {
    unsigned char c = (unsigned char)s[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return 0;
  }
  return s[32] == '\0';
}
#endif

static int estado_em_escolha(const CompEstadoTela *st) {
  return st && (st->emEscolha || strcmp(st->tela, "escolha") == 0);
}

static int estado_pin_ativo(const CompEstadoTela *st) {
  return st && (st->pinAtivo || strcmp(st->tela, "pin") == 0);
}

static int estado_infantil(const CompEstadoTela *st) {
  return st && (st->infantil || strcmp(st->tela, "infantil") == 0);
}

int comp_motor_restrito_estado(const CompEstadoTela *st) {
  if (!st) return 0;
  return estado_em_escolha(st) || estado_pin_ativo(st) || estado_infantil(st);
}

static void limpar_pendencias_motor(CompMotor *m) {
  int i;
  m->temBusca = 0;
  m->buscaPendente[0] = '\0';
  m->buscaCelNome[0] = '\0';
  m->cmdIni = 0;
  m->cmdN = 0;
  memset(m->cmds, 0, sizeof m->cmds);
  m->cofreN = 0;
  memset(m->cofres, 0, sizeof m->cofres);
  m->confN = 0;
  memset(m->confs, 0, sizeof m->confs);
  m->focoCelId[0] = '\0';
  m->focoNome[0] = '\0';
  for (i = 0; i < m->nDisps; i++)
    m->disps[i].emFoco = 0;
}

static void push_aviso_motor(CompMotor *m, const char *msg) {
  int i;
  if (!m || !msg || !msg[0]) return;
  if (m->avisoN >= COMP_MAX_AVISOS) {
    for (i = 1; i < m->avisoN; i++)
      copiar_str(m->avisos[i - 1], sizeof m->avisos[i - 1], m->avisos[i]);
    m->avisoN = COMP_MAX_AVISOS - 1;
  }
  copiar_str(m->avisos[m->avisoN], sizeof m->avisos[m->avisoN], msg);
  m->avisoN++;
}

static void push_cmd_motor(CompMotor *m, const CompCmd *c) {
  int idx;
  if (m->cmdN == COMP_MAX_CMDS) {
    m->cmdIni = (m->cmdIni + 1) % COMP_MAX_CMDS;
    m->cmdN--;
  }
  idx = (m->cmdIni + m->cmdN) % COMP_MAX_CMDS;
  m->cmds[idx] = *c;
  m->cmdN++;
}

static void push_conf_motor(CompMotor *m, const CompConfirmacao *c) {
  int i;
  if (!c || !c->celId[0]) return;
  for (i = 0; i < m->confN; i++) {
    if (strcmp(m->confs[i].celId, c->celId) == 0) {
      m->confs[i] = *c;
      return;
    }
  }
  if (m->confN >= COMP_MAX_CONFS) {
    for (i = 1; i < m->confN; i++) m->confs[i - 1] = m->confs[i];
    m->confN = COMP_MAX_CONFS - 1;
  }
  m->confs[m->confN++] = *c;
}

static void remover_conf_motor(CompMotor *m, const char *celId) {
  int i, w = 0;
  if (!celId || !celId[0]) return;
  for (i = 0; i < m->confN; i++) {
    if (strcmp(m->confs[i].celId, celId) != 0)
      m->confs[w++] = m->confs[i];
  }
  m->confN = w;
}

static int esta_revogado(const CompMotor *m, const char *celId) {
  int i;
  if (!celId || !celId[0]) return 0;
  for (i = 0; i < m->nRevogados; i++) {
    if (strcmp(m->revogados[i], celId) == 0) return 1;
  }
  return 0;
}

static void desmarcar_revogado(CompMotor *m, const char *celId) {
  int i, w = 0;
  if (!celId || !celId[0]) return;
  for (i = 0; i < m->nRevogados; i++) {
    if (strcmp(m->revogados[i], celId) != 0)
      copiar_str(m->revogados[w++], sizeof m->revogados[0], m->revogados[i]);
  }
  m->nRevogados = w;
}

static CompDispositivo *achar_ou_criar_disp(CompMotor *m, const char *celId) {
  int i;
  if (!m || !celId || !celId[0]) return NULL;
  for (i = 0; i < m->nDisps; i++) {
    if (strcmp(m->disps[i].celId, celId) == 0) return &m->disps[i];
  }
  if (m->nDisps >= COMP_MAX_DISPOSITIVOS) return NULL;
  memset(&m->disps[m->nDisps], 0, sizeof m->disps[0]);
  copiar_str(m->disps[m->nDisps].celId, sizeof m->disps[0].celId, celId);
  return &m->disps[m->nDisps++];
}

static void sanitizar_estado_copia(const CompEstadoTela *in, CompEstadoTela *out) {
  int esc = estado_em_escolha(in);
  int pin = estado_pin_ativo(in);
  int inf = estado_infantil(in);
  memset(out, 0, sizeof *out);
  if (in) *out = *in;
  out->emEscolha = esc;
  out->pinAtivo = pin;
  out->infantil = inf;
  if (esc || pin || inf || strcmp(out->tela, "player") ||
      (out->segundaLegenda != 1 && out->segundaLegenda != 2))
    out->segundaLegenda = 0;
  if (esc || pin || inf) {
    copiar_str(out->tela, sizeof out->tela,
               pin ? "pin" : (esc ? "escolha" : "infantil"));
    out->perfilNome[0] = '\0';
    out->consulta[0] = '\0';
    out->titulo[0] = '\0';
    out->ep[0] = '\0';
    out->imdb[0] = '\0';
    out->poster[0] = '\0';
    out->tocando = 0;
    out->pos = 0;
    out->dur = 0;
    out->legenda[0] = '\0';
    out->audio[0] = '\0';
    out->trava = 0;
    out->salaId[0] = '\0';
    out->salaCod[0] = '\0';
    out->salaMembros = 0;
    out->salaMax = 0;
    out->grupoCod[0] = '\0';
    out->grupoFase[0] = '\0';
    out->grupoVencedor[0] = '\0';
    out->grupoMembros = 0;
    out->grupoProntos = 0;
    out->resenhaImdb[0] = '\0';
    out->resenhaNota10 = 0;
    out->resenhaSpoiler = 0;
    out->resenhaLinkLb[0] = '\0';
    out->diarioTotal = 0;
    out->acento[0] = '\0';
    out->acentoTinta[0] = '\0';
    out->acentoMarca[0] = '\0';
    out->acentoImersivo = 0;
    out->salvo = 0;
    out->campoId = 0;
    out->campoTitulo[0] = '\0';
    out->campoDica[0] = '\0';
    out->campoSenha = 0;
    out->campoMax = 0;
    memset(out->legendas, 0, sizeof out->legendas);
    memset(out->audios, 0, sizeof out->audios);
    memset(out->recentes, 0, sizeof out->recentes);
  } else {
    if (!out->tela[0]) copiar_str(out->tela, sizeof out->tela, "home");
    if (out->grupoMembros < 0) out->grupoMembros = 0;
    if (out->grupoProntos < 0) out->grupoProntos = 0;
    if (out->resenhaNota10 < 0) out->resenhaNota10 = 0;
    if (out->resenhaNota10 > 10) out->resenhaNota10 = 10;
    out->resenhaSpoiler = out->resenhaSpoiler ? 1 : 0;
    if (out->diarioTotal < 0) out->diarioTotal = 0;
  }
}

static int estados_discretos_iguais(const CompEstadoTela *a, const CompEstadoTela *b) {
  /* Intentionally excludes continuous playback `pos` so 1s ticks emit 0 WS frames. */
  return a->perfil == b->perfil &&
         a->emEscolha == b->emEscolha &&
         a->pinAtivo == b->pinAtivo &&
         a->infantil == b->infantil &&
         a->tocando == b->tocando &&
         a->dur == b->dur &&
         a->trava == b->trava &&
         a->salaMembros == b->salaMembros &&
         a->salaMax == b->salaMax &&
         a->grupoMembros == b->grupoMembros &&
         a->grupoProntos == b->grupoProntos &&
         a->resenhaNota10 == b->resenhaNota10 &&
         a->resenhaSpoiler == b->resenhaSpoiler &&
         a->diarioTotal == b->diarioTotal &&
         strcmp(a->tela, b->tela) == 0 &&
         strcmp(a->perfilNome, b->perfilNome) == 0 &&
         strcmp(a->consulta, b->consulta) == 0 &&
         strcmp(a->titulo, b->titulo) == 0 &&
         strcmp(a->ep, b->ep) == 0 &&
         strcmp(a->imdb, b->imdb) == 0 &&
         strcmp(a->poster, b->poster) == 0 &&
         a->segundaLegenda == b->segundaLegenda &&
         strcmp(a->legenda, b->legenda) == 0 &&
         strcmp(a->audio, b->audio) == 0 &&
         strcmp(a->salaId, b->salaId) == 0 &&
         strcmp(a->salaCod, b->salaCod) == 0 &&
         strcmp(a->grupoCod, b->grupoCod) == 0 &&
         strcmp(a->grupoFase, b->grupoFase) == 0 &&
         strcmp(a->grupoVencedor, b->grupoVencedor) == 0 &&
         strcmp(a->resenhaImdb, b->resenhaImdb) == 0 &&
         strcmp(a->resenhaLinkLb, b->resenhaLinkLb) == 0 &&
         strcmp(a->acento, b->acento) == 0 &&
         strcmp(a->acentoTinta, b->acentoTinta) == 0 &&
         strcmp(a->acentoMarca, b->acentoMarca) == 0 &&
         a->acentoImersivo == b->acentoImersivo &&
         a->salvo == b->salvo &&
         a->campoId == b->campoId &&
         a->campoSenha == b->campoSenha &&
         a->campoMax == b->campoMax &&
         strcmp(a->campoTitulo, b->campoTitulo) == 0 &&
         strcmp(a->campoDica, b->campoDica) == 0 &&
         memcmp(a->legendas, b->legendas, sizeof a->legendas) == 0 &&
         memcmp(a->audios, b->audios, sizeof a->audios) == 0 &&
         memcmp(a->recentes, b->recentes, sizeof a->recentes) == 0;
}

void comp_motor_iniciar(CompMotor *m, uint32_t semente) {
  if (!m) return;
  memset(m, 0, sizeof *m);
  m->geracao = 1u;
  m->backoffSemente = semente ? semente : 0x9e3779b9u;
  copiar_str(m->estado.tela, sizeof m->estado.tela, "home");
}

int comp_acento_assentar(CompAcento *a, int perfil, int modo, uint32_t rgb,
                         int seguir, uint32_t agora) {
  if (!a) return 0;
  if (a->perfil != perfil || a->modo != modo) {
    memset(a, 0, sizeof *a);
    a->perfil = perfil;
    a->modo = modo;
  }
  if (a->temValor && (!seguir || a->rgb == rgb)) { a->temCand = 0; return 0; }
  if (!a->temCand || a->cand != rgb) {
    a->temCand = 1;
    a->cand = rgb;
    a->candEm = agora;
    return 0;
  }
  if (agora - a->candEm < COMP_ACENTO_ASSENTA_MS) return 0;
  a->temCand = 0;
  a->temValor = 1;
  a->rgb = rgb;
  return 1;
}

int comp_motor_publicar_estado(CompMotor *m, const CompEstadoTela *st) {
  CompEstadoTela san;
  int esc, pin, inf, prevEsc, prevPin, prevInf;
  int agoraRestrito, alternouRestrito, mudouPerfil;

  if (!m || !st) return 0;

  esc = estado_em_escolha(st);
  pin = estado_pin_ativo(st);
  inf = estado_infantil(st);
  agoraRestrito = (esc || pin || inf) ? 1 : 0;

  prevEsc = estado_em_escolha(&m->estado);
  prevPin = estado_pin_ativo(&m->estado);
  prevInf = estado_infantil(&m->estado);
  alternouRestrito = (esc != prevEsc) || (pin != prevPin) || (inf != prevInf);
  mudouPerfil = m->temEnv && (st->perfil != m->estado.perfil);

  if ((agoraRestrito && !m->restrito) || alternouRestrito || mudouPerfil) {
    m->geracao++;
    if (m->geracao == 0u) m->geracao = 1u;
    limpar_pendencias_motor(m);
    if ((agoraRestrito || mudouPerfil) &&
        (m->par.estado == COMP_PAR_CRIANDO || m->par.estado == COMP_PAR_PRONTO ||
         m->par.estado == COMP_PAR_PENDENTE || m->par.estado == COMP_PAR_CONFIRMANDO)) {
      memset(&m->par, 0, sizeof m->par);
      m->parExpiraMs = 0;
      m->par.estado = agoraRestrito ? COMP_PAR_BLOQUEADO : COMP_PAR_EXPIRADO;
      copiar_str(m->par.erro, sizeof m->par.erro,
                 agoraRestrito ? i18n("Disponível apenas em perfis adultos.") :
                                  i18n("Este código venceu antes do celular confirmar."));
    }
  }

  m->restrito = agoraRestrito;
  sanitizar_estado_copia(st, &san);

  if (!m->temEnv || alternouRestrito || mudouPerfil ||
      !estados_discretos_iguais(&san, &m->ultimoEnv)) {
    m->estado = san;
    m->ultimoEnv = san;
    m->temEnv = 1;
    m->estadoSujo = 1;
    return 1;
  }

  /* Tique normal nao gera mensagem; pulo na TV gera, para a barra do celular. */
  if (abs(san.pos - m->estado.pos) > COMP_SALTO_POS_S) {
    m->estado.pos = san.pos;
    m->estadoSujo = 1;
    return 1;
  }
  m->estado.pos = san.pos;
  return 0;
}

void comp_motor_marcar_ws_aberto(CompMotor *m, int aberto) {
  if (!m) return;
  m->wsAberto = aberto ? 1 : 0;
  if (m->wsAberto) {
    m->aguardandoRecon = 0;
    m->estadoSujo = 1;
  } else {
    int i;
    m->conectados = 0;
    m->focoCelId[0] = '\0';
    m->focoNome[0] = '\0';
    for (i = 0; i < m->nDisps; i++) {
      m->disps[i].online = 0;
      m->disps[i].visivel = 0;
      m->disps[i].emFoco = 0;
    }
  }
}

static void jsw_lista(Jsw *w, const char *chave, const char itens[][COMP_TRACK_MAX], int cap) {
  jsw_chave(w, chave);
  jsw_arr_ini(w);
  for (int i = 0; i < cap && itens[i][0]; i++) jsw_str(w, itens[i]);
  jsw_arr_fim(w);
}

int comp_motor_gerar_estado_json(CompMotor *m, char *dst, size_t n) {
  CompEstadoTela pub;
  Jsw w;
  const char *txt;
  if (!m || !dst || n == 0) return 0;
  sanitizar_estado_copia(&m->estado, &pub);
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "estado");
  jsw_ci(&w, "geracao", (long long)m->geracao);
  jsw_ci(&w, "perfil", pub.perfil);
  jsw_cs(&w, "perfilNome", pub.perfilNome);
  jsw_ci(&w, "emEscolha", pub.emEscolha ? 1 : 0);
  jsw_ci(&w, "pinAtivo", pub.pinAtivo ? 1 : 0);
  jsw_ci(&w, "inf", pub.infantil ? 1 : 0);
  jsw_cs(&w, "tela", pub.tela);
  jsw_cs(&w, "consulta", pub.consulta);
  jsw_cs(&w, "titulo", pub.titulo);
  jsw_cs(&w, "ep", pub.ep);
  jsw_cs(&w, "imdb", pub.imdb);
  jsw_cs(&w, "poster", pub.poster);
  jsw_ci(&w, "tocando", pub.tocando ? 1 : 0);
  jsw_ci(&w, "pos", pub.pos);
  jsw_ci(&w, "dur", pub.dur);
  jsw_cs(&w, "legenda", pub.legenda);
  jsw_ci(&w, "segundaLegenda", pub.segundaLegenda);
  jsw_cs(&w, "audio", pub.audio);
  jsw_ci(&w, "trava", pub.trava ? 1 : 0);
  jsw_cs(&w, "salaId", pub.salaId);
  jsw_cs(&w, "salaCod", pub.salaCod);
  jsw_ci(&w, "salaMembros", pub.salaMembros);
  jsw_ci(&w, "salaMax", pub.salaMax);
  jsw_cs(&w, "grupoCod", pub.grupoCod);
  jsw_cs(&w, "grupoFase", pub.grupoFase);
  jsw_cs(&w, "grupoVencedor", pub.grupoVencedor);
  jsw_ci(&w, "grupoMembros", pub.grupoMembros);
  jsw_ci(&w, "grupoProntos", pub.grupoProntos);
  jsw_cs(&w, "resenhaImdb", pub.resenhaImdb);
  jsw_ci(&w, "resenhaNota10", pub.resenhaNota10);
  jsw_ci(&w, "resenhaSpoiler", pub.resenhaSpoiler ? 1 : 0);
  jsw_cs(&w, "resenhaLinkLb", pub.resenhaLinkLb);
  jsw_ci(&w, "diarioTotal", pub.diarioTotal);
  if (pub.acento[0]) {
    jsw_cs(&w, "acento", pub.acento);
    jsw_cs(&w, "acentoTinta", pub.acentoTinta);
    jsw_cs(&w, "acentoMarca", pub.acentoMarca);
    jsw_ci(&w, "acentoImersivo", pub.acentoImersivo ? 1 : 0);
  }
  jsw_ci(&w, "salvo", pub.salvo ? 1 : 0);
  if (m->chave[0]) jsw_cs(&w, "chave", m->chave);
  jsw_ci(&w, "campoId", pub.campoId);
  if (pub.campoId) {
    jsw_cs(&w, "campoTitulo", pub.campoTitulo);
    jsw_cs(&w, "campoDica", pub.campoDica);
    jsw_ci(&w, "campoSenha", pub.campoSenha ? 1 : 0);
    jsw_ci(&w, "campoMax", pub.campoMax);
  }
  jsw_lista(&w, "legendas", pub.legendas, COMP_LISTA_FAIXAS);
  jsw_lista(&w, "audios", pub.audios, COMP_LISTA_FAIXAS);
  jsw_lista(&w, "recentes", pub.recentes, COMP_LISTA_RECENTES);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) {
    jsw_livre(&w);
    return 0;
  }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  m->estadoSujo = 0;
  return 1;
}

int comp_motor_gerar_decisao_json(const char *celId, int aceitar, char *dst, size_t n) {
  Jsw w;
  const char *txt;
  if (!celId || !celId[0] || !dst || n == 0) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "parear_decisao");
  jsw_cs(&w, "celId", celId);
  jsw_ci(&w, "aceitar", aceitar ? 1 : 0);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) { jsw_livre(&w); return 0; }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  return 1;
}

int comp_motor_gerar_revogar_json(const char *celId, char *dst, size_t n) {
  Jsw w;
  const char *txt;
  if (!celId || !celId[0] || !dst || n == 0) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "revogar");
  jsw_cs(&w, "celId", celId);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) { jsw_livre(&w); return 0; }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  return 1;
}

int comp_motor_gerar_chamar_json(const char *celId, const char *motivo, char *dst, size_t n) {
  Jsw w;
  const char *txt;
  const char *m = motivo_seguro(motivo);
  if (!dst || n == 0) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "chamar_celular");
  if (celId && celId[0]) jsw_cs(&w, "celId", celId);
  jsw_cs(&w, "motivo", m);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) { jsw_livre(&w); return 0; }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  return 1;
}

int comp_motor_gerar_sala_bilhete_json(const char *salaId, const char *codigoCel,
                                       const char *celId, char *dst, size_t n) {
  Jsw w;
  const char *txt;
  if (!salaId || !salaId[0] || !codigoCel || !codigoCel[0] || !dst || n == 0) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "sala_bilhete");
  jsw_cs(&w, "salaId", salaId);
  jsw_cs(&w, "codigoCel", codigoCel);
  if (celId && celId[0]) jsw_cs(&w, "celId", celId);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) { jsw_livre(&w); return 0; }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  return 1;
}

static const char *cmd_op_str(CompCmdTipo tipo) {
  switch (tipo) {
    case COMP_CMD_PLAY: return "play";
    case COMP_CMD_PAUSA: return "pausa";
    case COMP_CMD_SEEK_REL: return "seek_rel";
    case COMP_CMD_SEEK: return "seek";
    case COMP_CMD_LEGENDA: return "legenda";
    case COMP_CMD_AUDIO: return "audio";
    case COMP_CMD_ASSISTIR: return "assistir";
    case COMP_CMD_SALVAR: return "salvar";
    case COMP_CMD_ABRIR_BUSCA: return "abrir_busca";
    case COMP_CMD_PEDIR_SALA: return "pedir_sala";
    case COMP_CMD_GRUPO_VOTAR: return "grupo_votar";
    case COMP_CMD_GRUPO_ABRIR_SALA: return "grupo_abrir_sala";
    case COMP_CMD_RESENHA_ATUALIZADA: return "resenha_atualizada";
    case COMP_CMD_DIARIO_ATUALIZADO: return "diario_atualizado";
    case COMP_CMD_NENHUM:
    default:
      return NULL;
  }
}

int comp_motor_gerar_cmd_json(const CompCmd *cmd, uint32_t geracao, char *dst, size_t n) {
  Jsw w;
  const char *op;
  const char *txt;
  if (!cmd || !dst || n == 0 || geracao == 0u) return 0;
  op = cmd_op_str(cmd->tipo);
  if (!op) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "cmd");
  jsw_ci(&w, "geracao", (long long)geracao);
  jsw_cs(&w, "op", op);
  if (cmd->delta != 0) jsw_ci(&w, "delta", cmd->delta);
  if (cmd->pos != 0) jsw_ci(&w, "pos", cmd->pos);
  if (cmd->valor[0]) jsw_cs(&w, "valor", cmd->valor);
  if (cmd->imdb[0]) jsw_cs(&w, "imdb", cmd->imdb);
  if (cmd->salaId[0]) jsw_cs(&w, "salaId", cmd->salaId);
  if (cmd->celId[0]) jsw_cs(&w, "celId", cmd->celId);
  if (cmd->celNome[0]) jsw_cs(&w, "celNome", cmd->celNome);
  if (cmd->tipo == COMP_CMD_RESENHA_ATUALIZADA || cmd->nota10 > 0)
    jsw_ci(&w, "nota10", clamp_int_num((double)cmd->nota10, 0, 10, 0));
  if (cmd->tipo == COMP_CMD_RESENHA_ATUALIZADA || cmd->spoiler != 0)
    jsw_ci(&w, "spoiler", cmd->spoiler ? 1 : 0);
  if (cmd->tipo == COMP_CMD_DIARIO_ATUALIZADO || cmd->total > 0)
    jsw_ci(&w, "diarioTotal", cmd->total < 0 ? 0 : cmd->total);
  if (cmd->linkLb[0]) jsw_cs(&w, "linkLb", cmd->linkLb);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) { jsw_livre(&w); return 0; }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  return 1;
}

static CompCmdTipo mapear_cmd_op(const char *op) {
  if (!op || !op[0]) return COMP_CMD_NENHUM;
  if (strcmp(op, "play") == 0) return COMP_CMD_PLAY;
  if (strcmp(op, "pausa") == 0) return COMP_CMD_PAUSA;
  if (strcmp(op, "seek_rel") == 0) return COMP_CMD_SEEK_REL;
  if (strcmp(op, "seek") == 0) return COMP_CMD_SEEK;
  if (strcmp(op, "legenda") == 0) return COMP_CMD_LEGENDA;
  if (strcmp(op, "audio") == 0) return COMP_CMD_AUDIO;
  if (strcmp(op, "assistir") == 0) return COMP_CMD_ASSISTIR;
  if (strcmp(op, "salvar") == 0) return COMP_CMD_SALVAR;
  if (strcmp(op, "abrir_busca") == 0) return COMP_CMD_ABRIR_BUSCA;
  if (strcmp(op, "pedir_sala") == 0) return COMP_CMD_PEDIR_SALA;
  if (strcmp(op, "grupo_votar") == 0) return COMP_CMD_GRUPO_VOTAR;
  if (strcmp(op, "grupo_abrir_sala") == 0) return COMP_CMD_GRUPO_ABRIR_SALA;
  if (strcmp(op, "resenha_atualizada") == 0) return COMP_CMD_RESENHA_ATUALIZADA;
  if (strcmp(op, "diario_atualizado") == 0) return COMP_CMD_DIARIO_ATUALIZADO;
  return COMP_CMD_NENHUM;
}

static int processar_ws_presenca(CompMotor *m, const char *ini, const char *fim) {
  const char *arr;
  int con, i;
  char fId[COMP_ID_MAX] = {0}, fNome[COMP_NOME_MAX] = {0};

  if (js_tem(ini, fim, "geracao")) {
    double g = js_num(ini, fim, "geracao", -1.0);
    if (!(g == g) || g < 1.0 || g > 4294967295.0 || (uint32_t)g != m->geracao) return 0;
  }

  con = clamp_int_num(js_num(ini, fim, "conectados", -1.0), -1, COMP_MAX_DISPOSITIVOS * 4, -1);
  js_texto_raiz_em(ini, fim, "focoCelId", fId, sizeof fId);
  js_texto_raiz_em(ini, fim, "focoNome", fNome, sizeof fNome);

  if (m->restrito) {
    fId[0] = '\0';
    fNome[0] = '\0';
  }
  copiar_str(m->focoCelId, sizeof m->focoCelId, fId);
  copiar_str(m->focoNome, sizeof m->focoNome, fNome);

  arr = js_array(ini, fim, "celulares");
  if (arr) {
    int vivos = 0;
    const char *el = arr;
    for (i = 0; i < m->nDisps; i++) {
      m->disps[i].online = 0;
      m->disps[i].visivel = 0;
      m->disps[i].emFoco = 0;
    }
    while (el) {
      const char *elFim = js_fim(el);
      char cId[COMP_ID_MAX] = {0};
      char cNome[COMP_NOME_MAX] = {0};
      char cEsc[16] = {0};
      if (!elFim) break;
      js_texto_raiz_em(el, elFim, "celId", cId, sizeof cId);
      if (cId[0] && !esta_revogado(m, cId)) {
        CompDispositivo *d = achar_ou_criar_disp(m, cId);
        if (d) {
          js_texto_raiz_em(el, elFim, "nome", cNome, sizeof cNome);
          js_texto_raiz_em(el, elFim, "escopo", cEsc, sizeof cEsc);
          if (cNome[0]) copiar_str(d->nome, sizeof d->nome, cNome);
          d->escopoCasa = (strcmp(cEsc, "casa") == 0) ? 1 : 0;
          d->perfilDono = js_int(el, elFim, "perfilDono", (double)d->perfilDono);
          d->pendente = js_num(el, elFim, "pendente", 0.0) ? 1 : 0;
          d->online = js_num(el, elFim, "on", 1.0) ? 1 : 0;
          d->visivel = js_num(el, elFim, "visivel", 0.0) ? 1 : 0;
          d->emFoco = (!m->restrito && m->focoCelId[0] &&
                       strcmp(d->celId, m->focoCelId) == 0) ? 1 : 0;
          /* Presença não substitui o consentimento local nem a resposta HTTP. */
          if ((m->par.estado == COMP_PAR_PENDENTE || m->par.estado == COMP_PAR_CONFIRMANDO) &&
              strcmp(m->par.celId, d->celId) == 0) d->pendente = 1;
          if (d->online && !d->pendente) vivos++;
        }
      }
      el = js_prox(elFim);
    }
    m->conectados = (con >= 0) ? con : vivos;
  } else {
    for (i = 0; i < m->nDisps; i++) {
      m->disps[i].emFoco = (!m->restrito && m->focoCelId[0] &&
                            strcmp(m->disps[i].celId, m->focoCelId) == 0) ? 1 : 0;
    }
    if (con >= 0) m->conectados = con;
  }

  return 1;
}

int comp_motor_receber_ws(CompMotor *m, const char *json, size_t len) {
  const char *ini, *fim;
  char tipo[32] = {0};

  if (!m || !json || len == 0) return 0;
  ini = strchr(json, '{');
  if (!ini || (size_t)(ini - json) >= len) return 0;
  fim = js_fim(ini);
  if (!fim) return 0;
  if (!js_texto_raiz_em(ini, fim, "t", tipo, sizeof tipo)) return 0;

  if (strcmp(tipo, "presenca") == 0)
    return processar_ws_presenca(m, ini, fim);

  if (strcmp(tipo, "parear_pendente") == 0) {
    char cId[COMP_ID_MAX] = {0}, cNome[COMP_NOME_MAX] = {0}, cEsc[16] = {0};
    char cCod[COMP_CODIGO_MAX] = {0};
    int pDono, casa;
    CompConfirmacao cf;
    /* Um único resgate por QR. Retransmissões não substituem o aparelho
     * em foco. Bilhetes anteriores sem expira continuam válidos só em PRONTO. */
    if (m->restrito || m->par.estado != COMP_PAR_PRONTO) return 0;
    if (js_tem(ini, fim, "parReqId")) {
      double rid = js_num(ini, fim, "parReqId", -1.0);
      if (!m->parReqId || rid != (double)m->parReqId) return 0;
    }
    if (m->par.expiraEpochS > 1700000000u && js_tem(ini, fim, "expira") &&
        js_num(ini, fim, "expira", -1.0) != (double)m->par.expiraEpochS) return 0;
    js_texto_raiz_em(ini, fim, "codigo", cCod, sizeof cCod);
    if (cCod[0] && strcmp(cCod, m->par.codigo) != 0) return 0;
    js_texto_raiz_em(ini, fim, "celId", cId, sizeof cId);
    if (!cId[0]) return 0;
    js_texto_raiz_em(ini, fim, "nome", cNome, sizeof cNome);
    js_texto_raiz_em(ini, fim, "escopo", cEsc, sizeof cEsc);
    pDono = js_int(ini, fim, "perfilDono", 0.0);
    casa = (strcmp(cEsc, "casa") == 0) ? 1 : 0;
    if ((cEsc[0] && !casa && strcmp(cEsc, "perfil") != 0) || casa != m->par.escopoCasa ||
        (!casa && m->temEnv && pDono > 0 && pDono != m->estado.perfil)) return 0;

    m->par.estado = COMP_PAR_PENDENTE;
    copiar_str(m->par.celId, sizeof m->par.celId, cId);
    copiar_str(m->par.celNome, sizeof m->par.celNome,
               cNome[0] ? cNome : i18n("Celular"));
    m->par.celEscopoCasa = casa;
    m->par.celPerfilDono = pDono;

    memset(&cf, 0, sizeof cf);
    copiar_str(cf.celId, sizeof cf.celId, cId);
    copiar_str(cf.celNome, sizeof cf.celNome, cNome[0] ? cNome : i18n("Celular"));
    cf.escopoCasa = casa;
    cf.perfilDono = pDono;
    cf.parReqId = m->parReqId;
    push_conf_motor(m, &cf);
    return 1;
  }

  if (strcmp(tipo, "busca_texto") == 0) {
    double g;
    char cId[COMP_ID_MAX] = {0}, cNome[COMP_NOME_MAX] = {0};
    char q[COMP_CONSULTA_MAX] = {0};
    if (m->restrito) return 0;
    g = js_num(ini, fim, "geracao", -1.0);
    if (!(g == g) || g < 1.0 || g > 4294967295.0 || (uint32_t)g != m->geracao) return 0;
    js_texto_raiz_em(ini, fim, "celId", cId, sizeof cId);
    js_texto_raiz_em(ini, fim, "celNome", cNome, sizeof cNome);
    js_texto_raiz_em(ini, fim, "q", q, sizeof q);

    if (m->focoCelId[0] && cId[0] && strcmp(cId, m->focoCelId) != 0)
      return 0;
    if (!m->focoCelId[0] && cId[0]) {
      copiar_str(m->focoCelId, sizeof m->focoCelId, cId);
      copiar_str(m->focoNome, sizeof m->focoNome, cNome);
    }
    copiar_str(m->buscaPendente, sizeof m->buscaPendente, q);
    copiar_str(m->buscaCelNome, sizeof m->buscaCelNome, cNome);
    m->temBusca = 1;
    return 1;
  }

  if (strcmp(tipo, "cofre") == 0) {
    CompCofre *q;
    double g = js_num(ini, fim, "geracao", -1.0);
    if (m->restrito || !(g >= 1.0) || g > 4294967295.0 || (uint32_t)g != m->geracao) return 0;
    if (m->cofreN == COMP_MAX_COFRES) return 0;   /* cheio: o celular tenta de novo */
    q = &m->cofres[m->cofreN];
    memset(q, 0, sizeof *q);
    js_texto_raiz_em(ini, fim, "celId", q->celId, sizeof q->celId);
    js_texto_raiz_em(ini, fim, "celNome", q->celNome, sizeof q->celNome);
    js_texto_raiz_em(ini, fim, "k", q->k, sizeof q->k);
    js_texto_raiz_em(ini, fim, "n", q->n, sizeof q->n);
    js_texto_raiz_em(ini, fim, "c", q->c, sizeof q->c);
    if (!q->celId[0] || !q->k[0] || !q->n[0] || !q->c[0]) return 0;
    m->cofreN++;
    return 1;
  }

  if (strcmp(tipo, "cmd") == 0) {
    double g;
    char opStr[32] = {0};
    CompCmd c;
    if (m->restrito) return 0;
    g = js_num(ini, fim, "geracao", -1.0);
    if (!(g == g) || g < 1.0 || g > 4294967295.0 || (uint32_t)g != m->geracao) return 0;
    js_texto_raiz_em(ini, fim, "op", opStr, sizeof opStr);
    memset(&c, 0, sizeof c);
    c.tipo = mapear_cmd_op(opStr);
    if (c.tipo == COMP_CMD_NENHUM) return 0;
    c.delta = clamp_int_num(js_num(ini, fim, "delta", 0.0), -86400, 86400, 0);
    c.pos = clamp_int_num(js_num(ini, fim, "pos", 0.0), 0, 86400, 0);
    js_texto_raiz_em(ini, fim, "valor", c.valor, sizeof c.valor);
    js_texto_raiz_em(ini, fim, "imdb", c.imdb, sizeof c.imdb);
    js_texto_raiz_em(ini, fim, "salaId", c.salaId, sizeof c.salaId);
    if (!c.salaId[0] &&
        (c.tipo == COMP_CMD_GRUPO_VOTAR || c.tipo == COMP_CMD_GRUPO_ABRIR_SALA)) {
      js_texto_raiz_em(ini, fim, "grupoCod", c.salaId, sizeof c.salaId);
      if (!c.salaId[0])
        js_texto_raiz_em(ini, fim, "codigo", c.salaId, sizeof c.salaId);
    }
    js_texto_raiz_em(ini, fim, "celId", c.celId, sizeof c.celId);
    js_texto_raiz_em(ini, fim, "celNome", c.celNome, sizeof c.celNome);
    js_texto_raiz_em(ini, fim, "linkLb", c.linkLb, sizeof c.linkLb);

    if (c.tipo == COMP_CMD_RESENHA_ATUALIZADA && !c.linkLb[0] &&
        strncmp(c.valor, "https://", 8) == 0) {
      copiar_str(c.linkLb, sizeof c.linkLb, c.valor);
    }
    if (!c.valor[0] && c.linkLb[0] && strlen(c.linkLb) < sizeof c.valor)
      copiar_str(c.valor, sizeof c.valor, c.linkLb);

    if (c.tipo == COMP_CMD_GRUPO_VOTAR) {
      if (!c.valor[0])
        js_texto_raiz_em(ini, fim, "voto", c.valor, sizeof c.valor);
      if (c.delta == 0 && js_tem(ini, fim, "voto"))
        c.delta = clamp_int_num(js_num(ini, fim, "voto", 0.0), -1, 2, 0);
    }

    if (js_tem(ini, fim, "nota10"))
      c.nota10 = clamp_int_num(js_num(ini, fim, "nota10", 0.0), 0, 10, 0);
    else if (c.tipo == COMP_CMD_RESENHA_ATUALIZADA && js_tem(ini, fim, "pos"))
      c.nota10 = clamp_int_num((double)c.pos, 0, 10, 0);

    if (js_tem(ini, fim, "spoiler"))
      c.spoiler = js_num(ini, fim, "spoiler", 0.0) != 0.0 ? 1 : 0;
    else if (c.tipo == COMP_CMD_RESENHA_ATUALIZADA && js_tem(ini, fim, "delta"))
      c.spoiler = c.delta != 0 ? 1 : 0;

    if (js_tem(ini, fim, "diarioTotal"))
      c.total = clamp_int_num(js_num(ini, fim, "diarioTotal", 0.0), 0, 1000000, 0);
    else if (js_tem(ini, fim, "total"))
      c.total = clamp_int_num(js_num(ini, fim, "total", 0.0), 0, 1000000, 0);
    else if (js_tem(ini, fim, "totalTitulos"))
      c.total = clamp_int_num(js_num(ini, fim, "totalTitulos", 0.0), 0, 1000000, 0);
    else if (c.tipo == COMP_CMD_DIARIO_ATUALIZADO && js_tem(ini, fim, "pos"))
      c.total = clamp_int_num((double)c.pos, 0, 1000000, 0);

    push_cmd_motor(m, &c);
    return 1;
  }

  if (strcmp(tipo, "chamado_aberto") == 0) {
    char nome[COMP_NOME_MAX] = {0}, aviso[COMP_AVISO_MAX];
    if (m->restrito) return 0;
    if (js_int(ini, fim, "id", 0.0) == m->chamadoId) m->chamadoId = 0;
    js_texto_raiz_em(ini, fim, "nome", nome, sizeof nome);
    m->chamadosAbertos++;
    copiar_str(m->chamadoNome, sizeof m->chamadoNome, nome);
    snprintf(aviso, sizeof aviso, i18n("Aberto no celular de %s"), nome[0] ? nome : i18n("Celular"));
    push_aviso_motor(m, aviso);
    return 1;
  }

  if (strcmp(tipo, "push_resultado") == 0) {
    int disparar = js_num(ini, fim, "dispararPush", 0.0) ? 1 : 0;
    int suprimido = js_num(ini, fim, "suprimido", 0.0) ? 1 : 0;
    int envWs = clamp_int_num(js_num(ini, fim, "enviadosWs", 0.0), 0, 1000, 0);
    char motCh[32] = {0};
    js_texto_raiz_em(ini, fim, "motivo", motCh, sizeof motCh);
    /* Retirada de chamado: nada a avisar nem a esperar. */
    if (!strcmp(motCh, "cancelado")) { m->chamadoId = 0; return 1; }
    /* Servidor antigo nao manda id: sem espera. Resenha e afins nao tem pressa. */
    m->chamadoId = !strcmp(motCh, COMP_MOTIVO_RESENHA) || !strcmp(motCh, "chamar_diario") ||
                   !strcmp(motCh, "convite_trava") ? 0 : js_int(ini, fim, "id", 0.0);
    m->chamadoEm = 0u;
    if (disparar) {
      char cId[COMP_ID_MAX] = {0}, mot[32] = {0};
      js_texto_raiz_em(ini, fim, "celId", cId, sizeof cId);
      js_texto_raiz_em(ini, fim, "motivo", mot, sizeof mot);
      m->pushPend.ativo = 1;
      copiar_str(m->pushPend.celId, sizeof m->pushPend.celId, cId);
      copiar_str(m->pushPend.motivo, sizeof m->pushPend.motivo,
                 motivo_seguro(mot));
      m->pushPend.exceto[0] = '\0';
    } else if (suprimido || envWs > 0) {
      char exceto[sizeof m->pushPend.exceto] = {0};
      js_texto_raiz_em(ini, fim, "pushExceto", exceto, sizeof exceto);
      if (exceto[0]) {
        /* Um celular viu na tela; os outros ainda recebem push. */
        m->pushPend.ativo = 1;
        m->pushPend.celId[0] = '\0';
        js_texto_raiz_em(ini, fim, "motivo", m->pushPend.motivo, sizeof m->pushPend.motivo);
        copiar_str(m->pushPend.motivo, sizeof m->pushPend.motivo,
                   motivo_seguro(m->pushPend.motivo));
        copiar_str(m->pushPend.exceto, sizeof m->pushPend.exceto, exceto);
      }
      push_aviso_motor(m, i18n("Aviso enviado para o celular."));
    }
    return 1;
  }

  return 0;
}

int comp_motor_decidir_pareamento(CompMotor *m, const char *celId, int aceitar) {
  if (!m || m->restrito || !celId || !celId[0] ||
      (m->par.estado != COMP_PAR_PENDENTE && m->par.estado != COMP_PAR_CONFIRMANDO) ||
      strcmp(m->par.celId, celId) != 0) return 0;
  remover_conf_motor(m, celId);
  if (aceitar) {
    CompDispositivo *d = achar_ou_criar_disp(m, celId);
    desmarcar_revogado(m, celId);
    if (d) {
      if (!d->nome[0] && m->par.celNome[0])
        copiar_str(d->nome, sizeof d->nome, m->par.celNome);
      d->escopoCasa = m->par.celEscopoCasa;
      d->perfilDono = m->par.celPerfilDono;
      d->pendente = 0;
      d->online = 1;
    }
    m->par.estado = COMP_PAR_CONFIRMADO;
  } else {
    comp_motor_marcar_revogado(m, celId);
    m->par.estado = COMP_PAR_RECUSADO;
  }
  return 1;
}

int comp_motor_marcar_revogado(CompMotor *m, const char *celId) {
  int i, w = 0;
  if (!m || !celId || !celId[0]) return 0;
  if (!esta_revogado(m, celId) && m->nRevogados < COMP_MAX_DISPOSITIVOS)
    copiar_str(m->revogados[m->nRevogados++], sizeof m->revogados[0], celId);

  for (i = 0; i < m->nDisps; i++) {
    if (strcmp(m->disps[i].celId, celId) != 0)
      m->disps[w++] = m->disps[i];
  }
  m->nDisps = w;

  if (strcmp(m->focoCelId, celId) == 0) {
    m->focoCelId[0] = '\0';
    m->focoNome[0] = '\0';
  }
  remover_conf_motor(m, celId);
  {
    int vivos = 0;
    for (i = 0; i < m->nDisps; i++) {
      if (m->disps[i].online && !m->disps[i].pendente) vivos++;
    }
    m->conectados = vivos;
  }
  return 1;
}

void comp_motor_aplicar_lista_rest(CompMotor *m, const CompDispositivo *lista, int n) {
  CompDispositivo antigos[COMP_MAX_DISPOSITIVOS];
  int nAnt, i, j;
  if (!m) return;
  nAnt = m->nDisps;
  if (nAnt > 0) memcpy(antigos, m->disps, (size_t)nAnt * sizeof antigos[0]);

  m->nDisps = 0;
  if (!lista || n <= 0) return;

  for (i = 0; i < n && m->nDisps < COMP_MAX_DISPOSITIVOS; i++) {
    CompDispositivo item = lista[i];
    if (!item.celId[0] || esta_revogado(m, item.celId)) continue;
    for (j = 0; j < nAnt; j++) {
      if (strcmp(antigos[j].celId, item.celId) == 0) {
        item.online = antigos[j].online;
        item.visivel = antigos[j].visivel;
        item.emFoco = (!m->restrito && m->focoCelId[0] &&
                       strcmp(item.celId, m->focoCelId) == 0) ? 1 : 0;
        break;
      }
    }
    m->disps[m->nDisps++] = item;
  }
}

int comp_motor_pegar_busca(CompMotor *m, char *dst, size_t n) {
  if (!m || !dst || n == 0 || !m->temBusca || m->restrito) return 0;
  copiar_str(dst, n, m->buscaPendente);
  m->temBusca = 0;
  m->buscaPendente[0] = '\0';
  return 1;
}

int comp_motor_pegar_cofre(CompMotor *m, CompCofre *out) {
  if (!m || !out || m->cofreN <= 0) return 0;
  if (m->restrito) { m->cofreN = 0; return 0; }   /* PIN, infantil ou troca de perfil no meio */
  *out = m->cofres[0];
  m->cofreN--;
  memmove(&m->cofres[0], &m->cofres[1], (size_t)m->cofreN * sizeof m->cofres[0]);
  return 1;
}

int comp_motor_gerar_cofre_json(const char *celId, const char *k, const char *n,
                                const char *c, char *dst, size_t cap) {
  Jsw w;
  const char *txt;
  int ok;
  if (!celId || !celId[0] || !dst || cap == 0) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "cofre");
  jsw_cs(&w, "celId", celId);
  jsw_cs(&w, "k", k);
  jsw_cs(&w, "n", n);
  jsw_cs(&w, "c", c);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  ok = txt && strlen(txt) < cap;
  if (ok) copiar_str(dst, cap, txt);
  jsw_livre(&w);
  return ok;
}

int comp_motor_pegar_cmd(CompMotor *m, CompCmd *out) {
  if (!m || !out || m->cmdN <= 0 || m->restrito) return 0;
  *out = m->cmds[m->cmdIni];
  m->cmdIni = (m->cmdIni + 1) % COMP_MAX_CMDS;
  m->cmdN--;
  return 1;
}

int comp_motor_pegar_confirmacao(CompMotor *m, CompConfirmacao *out) {
  int i;
  if (!m || !out || m->confN <= 0 || m->restrito) return 0;
  *out = m->confs[0];
  for (i = 1; i < m->confN; i++) m->confs[i - 1] = m->confs[i];
  m->confN--;
  return 1;
}

int comp_motor_pegar_aviso(CompMotor *m, char *dst, size_t n) {
  int i;
  if (!m || !dst || n == 0 || m->avisoN <= 0) return 0;
  copiar_str(dst, n, m->avisos[0]);
  for (i = 1; i < m->avisoN; i++)
    copiar_str(m->avisos[i - 1], sizeof m->avisos[i - 1], m->avisos[i]);
  m->avisoN--;
  return 1;
}

int comp_motor_consumir_push(CompMotor *m, char *celId, size_t nCel,
                             char *motivo, size_t nMot) {
  if (!m || !m->pushPend.ativo) return 0;
  if (celId && nCel) copiar_str(celId, nCel, m->pushPend.celId);
  if (motivo && nMot) copiar_str(motivo, nMot, m->pushPend.motivo);
  m->pushPend.ativo = 0;
  return 1;
}

uint32_t comp_motor_calc_backoff_ms(CompMotor *m) {
  uint32_t tent, base, x, span, jitter, res;
  if (!m) return COMP_BACKOFF_MIN_MS;
  tent = m->backoffTentativa;
  if (tent > 6u) tent = 6u;
  base = COMP_BACKOFF_MIN_MS << tent;
  if (base > COMP_BACKOFF_MAX_MS) base = COMP_BACKOFF_MAX_MS;

  x = m->backoffSemente ? m->backoffSemente : 0x9e3779b9u;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  m->backoffSemente = x ? x : 0x9e3779b9u;

  span = base / 4u;
  if (span < 1u) span = 1u;
  jitter = x % (span + 1u);
  res = base + jitter;
  if (res < COMP_BACKOFF_MIN_MS) res = COMP_BACKOFF_MIN_MS;
  if (res > COMP_BACKOFF_MAX_MS) res = COMP_BACKOFF_MAX_MS;
  return res;
}

uint32_t comp_motor_agendar_reconexao(CompMotor *m, uint32_t agora) {
  uint32_t atraso;
  if (!m) return COMP_BACKOFF_MIN_MS;
  atraso = comp_motor_calc_backoff_ms(m);
  if (m->backoffTentativa < 16u) m->backoffTentativa++;
  m->reconectarEmMs = agora + atraso;
  m->aguardandoRecon = 1;
  return atraso;
}

void comp_motor_resetar_backoff(CompMotor *m) {
  if (!m) return;
  m->backoffTentativa = 0u;
  m->aguardandoRecon = 0;
}

void comp_motor_tick_pareamento(CompMotor *m, uint32_t agora) {
  if (!m) return;
  if (m->chamadoId) {
    if (!m->chamadoEm) m->chamadoEm = agora ? agora : 1u;
    else if ((uint32_t)(agora - m->chamadoEm) >= COMP_CHAMADO_SEM_RESPOSTA_MS) {
      m->chamadoId = 0;
      push_aviso_motor(m, i18n("Sem resposta"));
    }
  }
  if ((m->par.estado == COMP_PAR_PRONTO || m->par.estado == COMP_PAR_PENDENTE) &&
      m->parExpiraMs != 0u) {
    int32_t diff = (int32_t)(m->parExpiraMs - agora);
    if (diff <= 0) {
      m->par.restanteS = 0;
      m->par.estado = COMP_PAR_EXPIRADO;
      m->confN = 0;
      copiar_str(m->par.erro, sizeof m->par.erro,
                 i18n("Este código venceu antes do celular confirmar."));
    } else {
      m->par.restanteS = (diff + 999) / 1000;
    }
  } else {
    m->par.restanteS = 0;
  }
}

#ifndef COMP_MOTOR_PURO

typedef enum CompHttpOp {
  COMP_HTTP_NENHUM = 0,
  COMP_HTTP_SESSAO,
  COMP_HTTP_PAREAR_INI,
  COMP_HTTP_PAREAR_CONF,
  COMP_HTTP_PAREAR_CANCELAR,
  COMP_HTTP_LEGADO,
  COMP_HTTP_DISPOSITIVOS,
  COMP_HTTP_REVOGAR,
  COMP_HTTP_ESCOPO,
  COMP_HTTP_PUSH_CHAMAR
} CompHttpOp;

typedef struct CompHttpReq {
  CompHttpOp op;
  uint32_t   epocaConta;
  char       url[COMP_URL_MAX + 96];
  char       corpo[1536];
  char       auth[NV_AUT_TAM];
  char       via[64];
  char       perfilHdr[32];
  int        isPost;
  int        silencioso; /* sem aviso na TV: já houve um pelo WS */
  char       celId[COMP_ID_MAX];
  int        aceitar;
  int        escopoCasa;
  uint32_t   geracao;
  uint32_t   parReqId;
  uint32_t   parExpiraMs;
} CompHttpReq;

typedef struct CompHttpResp {
  CompHttpOp op;
  int        status;
  char      *corpo;
  size_t     nCorpo;
  int        silencioso;
  char       celId[COMP_ID_MAX];
  int        aceitar;
  int        escopoCasa;
  uint32_t   geracao;
  uint32_t   parReqId;
  uint32_t   parExpiraMs;
} CompHttpResp;

/* Os dados que a API da TV persiste fora do canal ao vivo. Uma única
 * /tv/sessao pode estar na fila ou em trânsito por vez. */
typedef struct CompContextoTv {
  int perfil, principal, infantil;
  uint32_t geracao;
  char nome[COMP_NOME_MAX];
} CompContextoTv;

static struct CompCliente {
  int             iniciado;
  pthread_mutex_t mtx;
  pthread_cond_t  cond;
  pthread_t       fio;
  int             fioAtivo;
  int             sair;
  uint32_t        agoraAtual;
  uint32_t        epocaConta;
  char            conta[84];
  char            arqTv[112], arqAtivo[112];

  /* Daqui em diante tudo é exclusivo da conta e deve ser descartado
   * em conjunto antes de publicar o primeiro quadro do próximo login. */
  char            tvId[COMP_TV_ID_LEN];
  char            legado[COMP_TV_ID_LEN];
  char            revogando[COMP_ID_MAX];
  char            reconciliarId[COMP_ID_MAX], aceiteAposEstado[COMP_ID_MAX];
  uint32_t        legadoEm, reconciliarEm, reconciliarPrazo;
  int             reconciliar, parearAposLegado;
  int             flagAtivo;
  int             carregandoDisps;
  int             sessaoEmCurso;
  CompContextoTv  sessaoEnviada;
  unsigned        sessaoFalhas;
  uint32_t        sessaoRepetirEm;
  CompMotor       motor;
  DiscordWs      *ws;
  char            wsBase[COMP_URL_MAX];
  char            bilhete[1600];
  char            wsOut[COMP_WS_OUT_CAP][1024];
  int             wsOutN;

  CompHttpReq     reqs[COMP_HTTP_CAP];
  int             reqN;
  CompHttpResp    resps[COMP_HTTP_CAP];
  int             respN;

  int             grupoDefAtivo;
  char            grupoCodDef[COMP_CODIGO_MAX];
  char            grupoFaseDef[COMP_TELA_MAX];
  char            grupoVencedorDef[COMP_TITULO_MAX];
  int             grupoMembrosDef;
  int             grupoProntosDef;

  int             resenhaDefAtivo;
  char            resenhaImdbDef[COMP_IMDB_MAX];
  int             resenhaNota10Def;
  int             resenhaSpoilerDef;
  char            resenhaLinkLbDef[COMP_URL_MAX];

  int             diarioDefAtivo;
  int             diarioTotalDef;
  struct {
    char          imdb[COMP_IMDB_MAX];
    char          link[COMP_URL_MAX];
  }               lbCache[32];
  int             lbCacheN;
  int             lbCacheProx;
  int             lbCachePerfil;
} G;

static const char *nome_tv_padrao(void) {
#ifdef NV_WEBOS
  return "Nuvio TV (webOS)";
#elif defined(NV_TPK) || defined(__EMSCRIPTEN__)
  return "Nuvio TV (Tizen)";
#elif defined(NV_ANDROID)
  return "Nuvio TV (Android TV)";
#else
  return "Nuvio TV";
#endif
}

static void gerar_hex32(char dst[COMP_TV_ID_LEN]) {
  unsigned char b[16];
  size_t lidos = 0;
  FILE *f = fopen("/dev/urandom", "rb");
  if (f) {
    lidos = fread(b, 1, sizeof b, f);
    fclose(f);
  }
  if (lidos < sizeof b) {
    uint64_t s1 = (uint64_t)time(NULL) ^ (uint64_t)(uintptr_t)dst;
#ifdef _WIN32
    uint64_t s2 = (uint64_t)_getpid() * 0x9e3779b97f4a7c15ULL;
#else
    uint64_t s2 = (uint64_t)getpid() * 0x9e3779b97f4a7c15ULL;
#endif
    size_t i;
    for (i = 0; i < 16; i++) {
      s1 ^= s1 >> 12; s1 ^= s1 << 25; s1 ^= s1 >> 27;
      s2 = s2 * 6364136223846793005ULL + 1442695040888963407ULL;
      b[i] = (unsigned char)(((s1 * 0x2545F4914F6CDD1DULL) ^ s2) >> ((i % 4) * 8));
    }
  }
  {
    static const char hex[] = "0123456789abcdef";
    int i;
    for (i = 0; i < 16; i++) {
      dst[i * 2]     = hex[(b[i] >> 4) & 0x0f];
      dst[i * 2 + 1] = hex[b[i] & 0x0f];
    }
    dst[32] = '\0';
  }
}

static void ler_tv_id(const char *arquivo, char id[COMP_TV_ID_LEN]) {
  char *lido = dados_ler(arquivo);
  if (lido) {
    lido[strcspn(lido, " \t\r\n")] = '\0';
    if (eh_hex32(lido)) copiar_str(id, COMP_TV_ID_LEN, lido);
    free(lido);
  }
}

/* '?' = primeiro aceite enviado, ainda sem resposta. Mesmo se o app
 * encerrar ou sair da conta, só o GET autenticado pode torná-lo ativo. */
static char ler_marca_vinculo(const char *arquivo) {
  char *lido = dados_ler(arquivo);
  char marca = lido ? lido[0] : '0';
  free(lido);
  return marca;
}

static void limpar_cliente_locked(void) {
  G.epocaConta++;
  if (G.ws) dws_fechar(G.ws);
  for (int i = 0; i < G.respN; ++i) free(G.resps[i].corpo);
  size_t inicio = offsetof(struct CompCliente, tvId);
  memset((unsigned char *)&G + inicio, 0, sizeof G - inicio);
  pthread_cond_broadcast(&G.cond);
  // Escalone as novas tentativas das TVs após uma queda compartilhada.
  // A semente só governa a variação do prazo de reconexão.
  comp_motor_iniciar(&G.motor, (uint32_t)time(NULL) ^ (uint32_t)clock() ^ G.epocaConta);
  copiar_str(G.motor.chave, sizeof G.motor.chave, compcofre_chave());
}

/* O sub só muda no laço principal (login/saída). A chave é da conta,
 * nunca do perfil escolhido. Não usar recomenda_meu_id, que pode ficar
 * em cache depois do logout. Trakt sem conta Nuvio tem seu próprio espaço. */
static void travar_cliente(void) {
  char conta[sizeof G.conta] = {0};
  if (sessao_logada()) {
    const char *u = sessao_usuario();
    if (u && *u && strlen(u) < sizeof conta - 2 &&
        !u[strspn(u, "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-")])
      snprintf(conta, sizeof conta, "u-%s", u);
  } else if (recomenda_ativo()) {
    char assinatura[65];
    if (trakt_conta_assinatura(assinatura)) snprintf(conta, sizeof conta, "t-%s", assinatura);
  }
  pthread_mutex_lock(&G.mtx);
  if (!strcmp(conta, G.conta)) return;
  limpar_cliente_locked();
  copiar_str(G.conta, sizeof G.conta, conta);
  if (!conta[0]) return;
  snprintf(G.arqTv, sizeof G.arqTv, "companion-tv-%s.txt", conta);
  snprintf(G.arqAtivo, sizeof G.arqAtivo, "companion-ativo-%s.txt", conta);
  ler_tv_id(G.arqTv, G.tvId);
  if (G.tvId[0]) {
    char marca = ler_marca_vinculo(G.arqAtivo);
    G.flagAtivo = marca == '1';
    if (marca == '?') {
      copiar_str(G.legado, sizeof G.legado, G.tvId);
      G.tvId[0] = '\0';
    }
  } else {
    /* Só uma consulta autenticada pode associar a instalação pré-2.1
     * a esta conta. O Trakt também troca a assinatura a cada renovação.
     * Seu último vínculo é só um candidato, nunca uma autorização. */
    if (conta[0] == 't') ler_tv_id(COMP_ARQ_TRAKT, G.legado);
    if (!G.legado[0] && ler_marca_vinculo(COMP_ARQ_ATIVO) == '1')
      ler_tv_id(COMP_ARQ_TV_ID, G.legado);
  }
  G.legadoEm = G.agoraAtual;
}

static void garantir_tv_id_locked(void) {
  if (eh_hex32(G.tvId)) return;
  gerar_hex32(G.tvId);
  if (ler_marca_vinculo(G.arqAtivo) != '0') dados_gravar(G.arqAtivo, "0");
  dados_gravar(G.arqTv, G.tvId);
  dados_sincronizar_logo();
}

static void definir_flag_ativo_locked(int ativo) {
  int val = ativo ? 1 : 0;
  if (G.flagAtivo == val) return;
  G.flagAtivo = val;
  dados_gravar(G.arqAtivo, val ? "1" : "0");
  if (val && G.conta[0] == 't') dados_gravar(COMP_ARQ_TRAKT, G.tvId);
  dados_sincronizar_logo();
}

static int base_rec_copiar(char *dst, size_t n) {
  if (!dst || n == 0) return 0;
  if (nv_rec_url_copiar(dst, n)) return 1;
  if (NV_REC_URL[0]) {
    snprintf(dst, n, "%s", NV_REC_URL);
    return 1;
  }
  dst[0] = '\0';
  return 0;
}

static int quer_canal_locked(void) {
  if (G.flagAtivo) return 1;
  return G.motor.par.estado == COMP_PAR_CRIANDO ||
         G.motor.par.estado == COMP_PAR_PRONTO ||
         G.motor.par.estado == COMP_PAR_PENDENTE ||
         G.motor.par.estado == COMP_PAR_CONFIRMANDO;
}

static void enfileirar_ws_out_locked(const char *json) {
  if (!json || !json[0]) return;
  if (strlen(json) >= sizeof G.wsOut[0]) return;
  if (G.wsOutN >= COMP_WS_OUT_CAP) {
    memmove(&G.wsOut[0], &G.wsOut[1], (size_t)(COMP_WS_OUT_CAP - 1) * sizeof G.wsOut[0]);
    G.wsOutN = COMP_WS_OUT_CAP - 1;
  }
  copiar_str(G.wsOut[G.wsOutN++], sizeof G.wsOut[0], json);
}

static int preencher_auth_req(CompHttpReq *r) {
  if (!G.conta[0]) return 0;
  if (G.conta[0] == 'u') {
    /* O JWT só entra no pedido local do worker, após validar a época. */
    if (!sessao_logada() || strcmp(sessao_usuario(), G.conta + 2)) return 0;
    snprintf(r->via, sizeof r->via, "%s", "X-Nuvio-Auth: nuvio");
    if (perfis_ativo() > 0 && !perfis_precisa_escolher())
      snprintf(r->perfilHdr, sizeof r->perfilHdr, "X-Nuvio-Perfil: %d", perfis_ativo());
    return 1;
  }
  if (recomenda_ativo()) {
    const char *cab[5] = { NULL, NULL, NULL, NULL, NULL };
    char aut[NV_AUT_TAM] = {0}, via[64] = {0}, pf[32] = {0};
    char assinatura[65];
    if (recomenda_cabecalhos(cab, aut, sizeof aut, via, sizeof via, pf, sizeof pf) &&
        !strcmp(via, "X-Nuvio-Auth: trakt") && trakt_conta_assinatura(assinatura) &&
        !strcmp(assinatura, G.conta + 2)) {
      copiar_str(r->auth, sizeof r->auth, aut);
      copiar_str(r->via, sizeof r->via, via);
      copiar_str(r->perfilHdr, sizeof r->perfilHdr, pf);
      return r->auth[0] != '\0';
    }
  }
  return 0;
}

static void *companion_worker(void *arg) {
  (void)arg;
  for (;;) {
    CompHttpReq req;
    int tem = 0;

    pthread_mutex_lock(&G.mtx);
    while (!G.sair && G.reqN == 0)
      pthread_cond_wait(&G.cond, &G.mtx);
    if (G.sair) {
      pthread_mutex_unlock(&G.mtx);
      break;
    }
    if (G.reqN > 0) {
      req = G.reqs[0];
      memmove(&G.reqs[0], &G.reqs[1], (size_t)(G.reqN - 1) * sizeof G.reqs[0]);
      G.reqN--;
      tem = 1;
    }
    pthread_mutex_unlock(&G.mtx);

    if (!tem) continue;

    {
      CompHttpResp resp;
      const char *cab[6];
      int nc = 0;
      memset(&resp, 0, sizeof resp);
      resp.op = req.op;
      resp.silencioso = req.silencioso;
      copiar_str(resp.celId, sizeof resp.celId, req.celId);
      resp.aceitar = req.aceitar;
      resp.escopoCasa = req.escopoCasa;
      resp.geracao = req.geracao;
      resp.parReqId = req.parReqId;
      resp.parExpiraMs = req.parExpiraMs;

      /* Renovação de JWT pode usar a rede. Nunca fazê-la no render nem
       * segurando a trava do Companion. Não reutilizar uma requisição de
       * outra conta com o token que chegou depois da troca. */
      if (!strcmp(req.via, "X-Nuvio-Auth: nuvio")) {
        char tok[3000], dono[84];
        int valido = sessao_token_copiar(tok, sizeof tok) &&
                     sessao_identidade_local_copiar(dono, sizeof dono, tok, sizeof tok);
        pthread_mutex_lock(&G.mtx);
        int vigente = !G.sair && req.epocaConta == G.epocaConta;
        if (valido) valido = vigente && !strcmp(dono, G.conta + 2);
        pthread_mutex_unlock(&G.mtx);
        if (!vigente) continue;
        if (!valido) goto resposta;
        snprintf(req.auth, sizeof req.auth, "Authorization: Bearer %s", tok);
      }

      if (req.auth[0]) cab[nc++] = req.auth;
      if (req.via[0]) cab[nc++] = req.via;
      if (req.perfilHdr[0]) cab[nc++] = req.perfilHdr;
      if (req.isPost) cab[nc++] = "Content-Type: application/json";
      cab[nc] = NULL;

#ifdef __EMSCRIPTEN__
      if (req.isPost)
        resp.corpo = rede_postar_st(req.url, 12, cab, req.corpo, &resp.status);
      else
        resp.corpo = rede_baixar_st(req.url, 12, cab, &resp.status);
      if (resp.corpo) resp.nCorpo = strlen(resp.corpo);
#else
      {
        RedePedido p;
        RedeResposta rr;
        memset(&p, 0, sizeof p);
        memset(&rr, 0, sizeof rr);
        p.metodo = req.isPost ? "POST" : "GET";
        p.url = req.url;
        p.cabecalhos = cab;
        if (req.isPost) {
          p.corpo = req.corpo;
          p.n_corpo = strlen(req.corpo);
        }
        p.prazo_ms = 12000u;
        p.max_bytes = 256u * 1024u;
        p.seguir = 1;
        p.mesmo_host = 1;
        rede_pedir(&p, &rr);
        resp.status = rr.status;
        if (rr.corpo && rr.n_corpo > 0) {
          resp.corpo = rr.corpo;
          resp.nCorpo = rr.n_corpo;
          rr.corpo = NULL;
        }
        rede_resposta_limpar(&rr);
      }
#endif

resposta:
      pthread_mutex_lock(&G.mtx);
      /* Nunca perder uma decisão já gravada no servidor por falta de
       * espaço na fila. O render libera o fio ao consumir as respostas. */
      while (!G.sair && req.epocaConta == G.epocaConta && G.respN >= COMP_HTTP_CAP)
        pthread_cond_wait(&G.cond, &G.mtx);
      if (G.sair || req.epocaConta != G.epocaConta) {
        free(resp.corpo);
      } else {
        G.resps[G.respN++] = resp;
      }
      pthread_mutex_unlock(&G.mtx);
    }
  }
  return NULL;
}

static int garantir_fio_locked(void) {
  if (G.fioAtivo) return 1;
  if (pthread_create(&G.fio, NULL, companion_worker, NULL) != 0) return 0;
  G.fioAtivo = 1;
  return 1;
}

static int enfileirar_http_locked(const CompHttpReq *req) {
  int i;
  if (!req || !req->url[0] || !garantir_fio_locked()) return 0;
  for (i = 0; i < G.reqN; i++) {
    if (G.reqs[i].op == req->op && strcmp(G.reqs[i].celId, req->celId) == 0 &&
        (req->op == COMP_HTTP_SESSAO || req->op == COMP_HTTP_DISPOSITIVOS))
      return 1;
  }
  if (G.reqN >= COMP_HTTP_CAP) return 0;
  G.reqs[G.reqN] = *req;
  G.reqs[G.reqN++].epocaConta = G.epocaConta;
  pthread_cond_signal(&G.cond);
  return 1;
}

static int parsear_dispositivos_json(const char *corpo, const char *fim,
                                     CompDispositivo out[COMP_MAX_DISPOSITIVOS]) {
  const char *arr, *el;
  int n = 0;
  if (!corpo) return 0;
  arr = js_array(corpo, fim, "dispositivos");
  if (!arr) return 0;
  el = arr;
  while (el && n < COMP_MAX_DISPOSITIVOS) {
    const char *elFim = js_fim(el);
    CompDispositivo d;
    char esc[16] = {0}, est[16] = {0};
    if (!elFim) break;
    memset(&d, 0, sizeof d);
    js_texto_raiz_em(el, elFim, "celId", d.celId, sizeof d.celId);
    if (!d.celId[0]) js_texto_raiz_em(el, elFim, "id", d.celId, sizeof d.celId);
    js_texto_raiz_em(el, elFim, "nome", d.nome, sizeof d.nome);
    js_texto_raiz_em(el, elFim, "escopo", esc, sizeof esc);
    js_texto_raiz_em(el, elFim, "estado", est, sizeof est);
    d.escopoCasa = (strcmp(esc, "casa") == 0) ? 1 : 0;
    d.perfilDono = js_int(el, elFim, "perfilDono", 0.0);
    d.pendente = (strcmp(est, "pendente") == 0) ? 1 : 0;
    d.pushAtivo = js_num(el, elFim, "pushAtivo", 0.0) ? 1 : 0;
    d.vistoEm = (uint32_t)js_num(el, elFim, "vistoEm", 0.0);
    if (d.celId[0] && (d.pendente || !strcmp(est, "ativo")))
      out[n++] = d;
    el = js_prox(elFim);
  }
  return n;
}

static CompContextoTv contexto_tv_locked(void) {
  CompContextoTv tv = {
    .perfil = G.motor.temEnv ? G.motor.estado.perfil : perfis_ativo(),
    .principal = perfis_principal(),
    .infantil = G.motor.estado.infantil || perfil_infantil_ativo(),
    .geracao = G.motor.geracao
  };
  copiar_str(tv.nome, sizeof tv.nome, G.motor.estado.perfilNome);
  return tv;
}

static int sessao_atual_locked(const CompContextoTv *tv) {
  const CompContextoTv *enviada = &G.sessaoEnviada;
  return enviada->perfil == tv->perfil && enviada->principal == tv->principal &&
         enviada->infantil == tv->infantil && enviada->geracao == tv->geracao &&
         !strcmp(enviada->nome, tv->nome);
}

static void repetir_sessao_locked(uint32_t agora) {
  if (!G.ws) {
    if (quer_canal_locked()) comp_motor_agendar_reconexao(&G.motor, agora);
    return;
  }
  /* Mensagens do WS reiniciam a espera do próprio canal. O POST tem
   * um relógio independente, com espera entre 1 e 30 segundos. */
  uint32_t atraso = COMP_BACKOFF_MIN_MS << G.sessaoFalhas;
  if (G.sessaoFalhas < 5) ++G.sessaoFalhas;
  G.sessaoRepetirEm = agora + (atraso < COMP_BACKOFF_MAX_MS ? atraso : COMP_BACKOFF_MAX_MS);
}

static void enfileirar_sessao_locked(uint32_t agora) {
  CompHttpReq r;
  char base[COMP_URL_MAX];
  Jsw w;
  const char *txt;
  if (G.sessaoEmCurso) return;
  CompContextoTv tv = contexto_tv_locked();
  if (!sessao_atual_locked(&tv)) G.sessaoFalhas = 0;
  else if (G.ws && (!G.sessaoFalhas || (int32_t)(agora - G.sessaoRepetirEm) < 0)) return;
  G.sessaoEnviada = tv;
  memset(&r, 0, sizeof r);
  if (!base_rec_copiar(base, sizeof base) || !preencher_auth_req(&r)) {
    repetir_sessao_locked(agora);
    return;
  }
  garantir_tv_id_locked();

  r.op = COMP_HTTP_SESSAO;
  r.isPost = 1;
  snprintf(r.url, sizeof r.url, "%s/v1/companion/tv/sessao", base);
  r.geracao = tv.geracao;

  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "tvId", G.tvId);
  jsw_cs(&w, "nomeTv", nome_tv_padrao());
  jsw_ci(&w, "perfilPrincipal", tv.principal);
  jsw_ci(&w, "perfil", tv.perfil);
  jsw_cs(&w, "perfilNome", tv.nome);
  jsw_ci(&w, "inf", tv.infantil);
  jsw_ci(&w, "geracao", tv.geracao);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (txt) copiar_str(r.corpo, sizeof r.corpo, txt);
  jsw_livre(&w);

  if (r.corpo[0] && enfileirar_http_locked(&r)) G.sessaoEmCurso = 1;
  else repetir_sessao_locked(agora);
}

static void enfileirar_dispositivos_locked(void) {
  CompHttpReq r;
  char base[COMP_URL_MAX];
  const char *id = G.legado[0] ? G.legado : G.tvId;
  if (!eh_hex32(id) || (G.legado[0] && G.carregandoDisps)) return;
  if (!base_rec_copiar(base, sizeof base)) return;
  memset(&r, 0, sizeof r);
  if (!preencher_auth_req(&r)) return;
  r.op = G.legado[0] ? COMP_HTTP_LEGADO : COMP_HTTP_DISPOSITIVOS;
  r.isPost = 0;
  snprintf(r.url, sizeof r.url, "%s/v1/companion/dispositivos?tvId=%s", base, id);
  if (enfileirar_http_locked(&r))
    G.carregandoDisps = 1;
}

static void abrir_ws_locked(void) {
  char full[2048];
  const char *sep;
  if (G.ws || !G.wsBase[0] || !G.bilhete[0]) return;
  sep = strchr(G.wsBase, '?') ? "&" : "?";
  snprintf(full, sizeof full, "%s%sb=%s", G.wsBase, sep, G.bilhete);
  G.bilhete[0] = '\0'; /* Single-use WS ticket: force fresh ticket on reconnect. */
  G.ws = dws_abrir(full);
  if (!G.ws) {
    comp_motor_agendar_reconexao(&G.motor, G.agoraAtual);
  }
}

static const char *mensagem_erro_parear(int status, const char *erroMsg) {
  if (status == 403) {
    if (erroMsg && strstr(erroMsg, "infantil"))
      return i18n("Disponível apenas em perfis adultos.");
    return i18n("Entre com sua conta na TV para conectar um celular.");
  }
  if (status == 429)
    return i18n("Muitas tentativas seguidas. Aguarde um momento e tente novamente.");
  if (status == 404 || status == 503)
    return i18n("O serviço de celular não está disponível agora.");
  return i18n("Não foi possível gerar o código agora.");
}

static void avisar_decisao_locked(const char *celId, int aceitar) {
  char msg[256];
  if (!comp_motor_gerar_decisao_json(celId, aceitar, msg, sizeof msg)) return;
  if (G.ws && G.motor.wsAberto) dws_enviar(G.ws, msg);
  else if (G.ws || quer_canal_locked()) enfileirar_ws_out_locked(msg);
}

/* O cancelamento se refere ao código, nunca a um telefone já vinculado.
 * Se o serviço antigo não tiver a rota, o prazo e o estado local seguem valendo. */
static int post_pareamento_locked(const char *codigo, const char *celId, int aceitar) {
  CompHttpReq r = {0};
  char base[COMP_URL_MAX];
  Jsw w;
  const char *txt;
  if (!codigo || !codigo[0] || !base_rec_copiar(base, sizeof base) || !preencher_auth_req(&r))
    return 0;
  r.op = celId ? COMP_HTTP_PAREAR_CONF : COMP_HTTP_PAREAR_CANCELAR;
  r.isPost = 1;
  r.parReqId = G.motor.parReqId;
  r.parExpiraMs = G.motor.parExpiraMs;
  snprintf(r.url, sizeof r.url, "%s/v1/companion/parear/%s", base, celId ? "confirmar" : "cancelar");
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "tvId", G.tvId);
  jsw_cs(&w, "codigo", codigo);
  if (celId) {
    copiar_str(r.celId, sizeof r.celId, celId);
    r.aceitar = !!aceitar;
    jsw_cs(&w, "celId", celId);
    jsw_ci(&w, "aceitar", r.aceitar);
  }
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (txt) copiar_str(r.corpo, sizeof r.corpo, txt);
  jsw_livre(&w);
  return r.corpo[0] && enfileirar_http_locked(&r);
}

static void cancelar_codigo_locked(const CompPareamentoInfo *par) {
  if (par->estado != COMP_PAR_PRONTO && par->estado != COMP_PAR_PENDENTE) return;
  if (par->estado == COMP_PAR_PENDENTE)
    avisar_decisao_locked(par->celId, 0);
  post_pareamento_locked(par->codigo, NULL, 0);
}

static int tem_ativo_locked(void) {
  for (int i = 0; i < G.motor.nDisps; ++i)
    if (!G.motor.disps[i].pendente) return 1;
  return 0;
}

static void sincronizar_vinculo_locked(void) {
  definir_flag_ativo_locked(tem_ativo_locked());
  if (quer_canal_locked()) return;
  if (G.ws) dws_fechar(G.ws);
  G.ws = NULL;
  G.bilhete[0] = '\0';
  G.wsOutN = 0;
  G.aceiteAposEstado[0] = '\0';
  comp_motor_marcar_ws_aberto(&G.motor, 0);
}

static void confirmar_ativo_locked(const char *celId) {
  /* A resposta pertence à mesma conta (época conferida no worker), mesmo
   * se o PIN ou uma troca de perfil já fechou a folha de confirmação.
   * Só o pedido ainda visível recebe os dados e o aviso daquele perfil. */
  int atual = G.motor.par.estado == COMP_PAR_CONFIRMANDO &&
              comp_motor_decidir_pareamento(&G.motor, celId, 1);
  if (G.reconciliar && !strcmp(G.reconciliarId, celId)) G.reconciliar = 0;
  definir_flag_ativo_locked(1);
  copiar_str(G.aceiteAposEstado, sizeof G.aceiteAposEstado, celId);
  if (atual) push_aviso_motor(&G.motor, i18n("Celular conectado."));
  else enfileirar_sessao_locked(G.agoraAtual);
}

static void aplicar_lista_locked(const char *c, const char *fim) {
  CompDispositivo lista[COMP_MAX_DISPOSITIVOS];
  int nd = parsear_dispositivos_json(c, fim, lista);
  if (G.reconciliar) {
    for (int i = 0; i < nd; ++i)
      if (!lista[i].pendente && !strcmp(lista[i].celId, G.reconciliarId))
        confirmar_ativo_locked(lista[i].celId);
  }
  comp_motor_aplicar_lista_rest(&G.motor, lista, nd);
  sincronizar_vinculo_locked();
}

static void processar_http_resp_locked(const CompHttpResp *rr, uint32_t agora) {
  const char *c = rr->corpo;
  const char *fim = c ? (c + rr->nCorpo) : NULL;
  char erroMsg[COMP_AVISO_MAX] = {0};

  if (c && fim) js_texto_raiz_em(c, fim, "erro", erroMsg, sizeof erroMsg);

  if ((rr->op == COMP_HTTP_SESSAO || rr->op == COMP_HTTP_DISPOSITIVOS) &&
      rr->status == 403) {
    /* A API negou a titularidade desta TV. Nem um WS ainda aberto pode
     * continuar publicando. Guardar o vínculo em disco para o próximo
     * login da conta, mas um pareamento novo aqui terá outro ID. */
    int pareando = G.motor.par.estado != COMP_PAR_NENHUM;
    limpar_cliente_locked();
    if (pareando) {
      G.motor.par.estado = COMP_PAR_ERRO;
      copiar_str(G.motor.par.erro, sizeof G.motor.par.erro,
                 i18n("Entre com sua conta na TV para conectar um celular."));
    }
    return;
  }

  switch (rr->op) {
    case COMP_HTTP_SESSAO: {
      CompContextoTv atual = contexto_tv_locked();
      G.sessaoEmCurso = 0;
      if (!sessao_atual_locked(&atual)) {
        /* Não aplicar a lista nem o bilhete do perfil anterior. O único
         * pedido seguinte já carrega o último perfil, inclusive o principal. */
        if (quer_canal_locked()) enfileirar_sessao_locked(agora);
        break;
      }
      if (rr->status == 200 && c && js_int(c, fim, "ok", 0) == 1 &&
          js_array_presente(c, fim, "dispositivos") &&
          (G.ws || (js_tem(c, fim, "ws") && js_tem(c, fim, "bilhete")))) {
        G.sessaoFalhas = 0;
        /* A atualização em HTTP não substitui uma conexão já estabelecida.
         * Na próxima reconexão será pedido um bilhete de uso único, novo. */
        if (!G.ws) {
          js_texto_raiz_em(c, fim, "ws", G.wsBase, sizeof G.wsBase);
          js_texto_raiz_em(c, fim, "bilhete", G.bilhete, sizeof G.bilhete);
          if (!G.wsBase[0] || !G.bilhete[0]) {
            repetir_sessao_locked(agora);
            break;
          }
        }
        aplicar_lista_locked(c, fim);
        if (!G.ws && quer_canal_locked() && G.wsBase[0] && G.bilhete[0])
          abrir_ws_locked();
      } else repetir_sessao_locked(agora);
      break;
    }

    case COMP_HTTP_PAREAR_INI:
      if (G.motor.par.estado != COMP_PAR_CRIANDO || rr->parReqId != G.motor.parReqId) {
        /* A pessoa voltou antes de receber o QR. A renovação já invalida o anterior. */
        if (G.motor.par.estado != COMP_PAR_CRIANDO && rr->status == 200 && c) {
          char codigo[COMP_CODIGO_MAX] = {0};
          js_texto_raiz_em(c, fim, "codigo", codigo, sizeof codigo);
          post_pareamento_locked(codigo, NULL, 0);
        }
        break;
      }
      if (rr->status >= 200 && rr->status < 300 && c) {
        double exp = js_num(c, fim, "expira", 0.0);
        uint32_t expEpoch = exp > 0 && exp <= UINT32_MAX ? (uint32_t)exp : 0;
        uint32_t durMs = 300000u;
        if (expEpoch > 1700000000u) {
          time_t agoraS = time(NULL);
          if (agoraS > 1700000000) {
            int64_t delta = (int64_t)expEpoch - (int64_t)agoraS;
            if (delta < 0) delta = 0;
            if (delta > 600) delta = 600;
            durMs = (uint32_t)delta * 1000u;
          }
        } else if (expEpoch >= 30u && expEpoch <= 3600u) {
          durMs = expEpoch * 1000u;
        }
        js_texto_raiz_em(c, fim, "codigo", G.motor.par.codigo, sizeof G.motor.par.codigo);
        js_texto_raiz_em(c, fim, "url", G.motor.par.url, sizeof G.motor.par.url);
        js_texto_raiz_em(c, fim, "pagina", G.motor.par.pagina, sizeof G.motor.par.pagina);
        G.motor.par.expiraEpochS = expEpoch;
        G.motor.parExpiraMs = agora + durMs;
        G.motor.par.restanteS = (int)(durMs / 1000u);
        G.motor.par.estado = G.motor.par.codigo[0] ? COMP_PAR_PRONTO : COMP_PAR_ERRO;
        if (G.motor.par.estado == COMP_PAR_ERRO) {
          copiar_str(G.motor.par.erro, sizeof G.motor.par.erro,
                     i18n("Não foi possível gerar o código agora."));
        } else if (!G.ws && !G.sessaoEmCurso) {
          enfileirar_sessao_locked(agora);
        }
      } else {
        int bloqueado = (rr->status == 403 &&
                         (!erroMsg[0] || strstr(erroMsg, "infantil") != NULL));
        G.motor.par.estado = bloqueado ? COMP_PAR_BLOQUEADO : COMP_PAR_ERRO;
        copiar_str(G.motor.par.erro, sizeof G.motor.par.erro,
                   mensagem_erro_parear(rr->status, erroMsg));
      }
      break;

    case COMP_HTTP_PAREAR_CONF: {
      char estado[24] = {0};
      if (c) js_texto_raiz_em(c, fim, "estado", estado, sizeof estado);
      if (!rr->aceitar) break;
      if (rr->status == 200 && c && js_num(c, fim, "ok", 0.0) == 1.0 && !strcmp(estado, "ativo")) {
        confirmar_ativo_locked(rr->celId);
        enfileirar_dispositivos_locked();
        if (!G.ws && !G.sessaoEmCurso) enfileirar_sessao_locked(agora);
      } else if (rr->status < 400 || rr->status >= 500 || rr->status == 408) {
        /* A resposta pode ter se perdido DEPOIS da gravação. A TV nunca
         * deve anunciar uma recusa em nome de quem acabou de aceitar. */
        G.reconciliar = 1;
        G.reconciliarEm = agora;
        G.reconciliarPrazo = rr->parExpiraMs;
        copiar_str(G.reconciliarId, sizeof G.reconciliarId, rr->celId);
      } else if (rr->parReqId == G.motor.parReqId &&
                 G.motor.par.estado == COMP_PAR_CONFIRMANDO && !strcmp(G.motor.par.celId, rr->celId)) {
        int venceu = rr->status == 404 || rr->status == 410;
        if (!G.flagAtivo) {
          dados_gravar(G.arqAtivo, "0");
          dados_sincronizar_logo();
        }
        G.motor.par.estado = venceu ? COMP_PAR_EXPIRADO : COMP_PAR_ERRO;
        copiar_str(G.motor.par.erro, sizeof G.motor.par.erro,
                   venceu ? i18n("Este código venceu antes do celular confirmar.") :
                            i18n("Não foi possível confirmar agora."));
      }
      break;
    }

    case COMP_HTTP_LEGADO:
    case COMP_HTTP_DISPOSITIVOS:
      G.carregandoDisps = 0;
      if (rr->status == 200 && c && js_int(c, fim, "ok", 0) == 1 &&
          js_array_presente(c, fim, "dispositivos")) {
        if (rr->op == COMP_HTTP_LEGADO) {
          copiar_str(G.tvId, sizeof G.tvId, G.legado);
          G.legado[0] = '\0';
          dados_gravar(G.arqTv, G.tvId);
          if (ler_marca_vinculo(G.arqAtivo) == '?') dados_gravar(G.arqAtivo, "0");
          dados_sincronizar_logo();
        }
        aplicar_lista_locked(c, fim);
        if (G.flagAtivo && !G.ws && !G.sessaoEmCurso && !G.motor.aguardandoRecon)
          enfileirar_sessao_locked(agora);
      } else if (rr->op == COMP_HTTP_LEGADO) {
        if (rr->status == 403 || rr->status == 404) G.legado[0] = '\0';
        else {
          G.legadoEm = agora + COMP_BACKOFF_MAX_MS;
          if (G.parearAposLegado) {
            G.parearAposLegado = 0;
            G.motor.par.estado = COMP_PAR_ERRO;
            copiar_str(G.motor.par.erro, sizeof G.motor.par.erro, mensagem_erro_parear(rr->status, erroMsg));
          }
        }
      }
      break;

    case COMP_HTTP_REVOGAR: {
      G.revogando[0] = '\0';
      if (rr->status == 200 && c && js_int(c, fim, "ok", 0) == 1) {
        char msg[256];
        comp_motor_marcar_revogado(&G.motor, rr->celId);
        if (G.ws && comp_motor_gerar_revogar_json(rr->celId, msg, sizeof msg)) {
          if (G.motor.wsAberto) dws_enviar(G.ws, msg);
          else enfileirar_ws_out_locked(msg);
        }
        sincronizar_vinculo_locked();
        push_aviso_motor(&G.motor, i18n("Celular desconectado."));
        enfileirar_dispositivos_locked();
      } else push_aviso_motor(&G.motor, i18n("Não foi possível agora. Tente novamente."));
      break;
    }

    case COMP_HTTP_ESCOPO:
      if (rr->status == 200 && c && js_int(c, fim, "ok", 0) == 1) {
        char msg[256];
        int dono = js_int(c, fim, "perfilDono", 0);
        if (dono <= 0 && !rr->escopoCasa) dono = (int)rr->parReqId;
        Jsw w;
        const char *txt;
        jsw_iniciar(&w);
        jsw_obj_ini(&w);
        jsw_cs(&w, "t", "escopo");
        jsw_cs(&w, "celId", rr->celId);
        jsw_cs(&w, "escopo", rr->escopoCasa ? "casa" : "perfil");
        if (dono > 0) jsw_ci(&w, "perfilDono", dono);
        jsw_obj_fim(&w);
        txt = jsw_texto_final(&w);
        if (txt) copiar_str(msg, sizeof msg, txt);
        jsw_livre(&w);
        if (txt && G.ws && G.motor.wsAberto) dws_enviar(G.ws, msg);
        else if (txt && G.ws) enfileirar_ws_out_locked(msg);
        for (int i = 0; i < G.motor.nDisps; i++) {
          CompDispositivo *d = &G.motor.disps[i];
          if (strcmp(d->celId, rr->celId)) continue;
          d->escopoCasa = rr->escopoCasa;
          if (dono > 0) d->perfilDono = dono;
        }
      } else push_aviso_motor(&G.motor, i18n("Não foi possível mudar quem usa este celular."));
      enfileirar_dispositivos_locked();
      break;

    case COMP_HTTP_PUSH_CHAMAR:
      if (rr->silencioso) break;
      if (rr->status >= 200 && rr->status < 300 && c) {
        int env = js_int(c, fim, "enviados", 0.0);
        int semVapid = js_num(c, fim, "semVapid", 0.0) ? 1 : 0;
        if (env <= 0) G.motor.chamadoId = 0;   /* o motivo ja vai na tela: sem "Sem resposta" depois */
        if (env > 0)
          push_aviso_motor(&G.motor, i18n("Chamado enviado para o celular."));
        else if (semVapid)
          push_aviso_motor(&G.motor, i18n("O celular precisa estar aberto para receber avisos."));
        else if (js_num(c, fim, "silenciados", 0.0) > 0)   /* avisos ligados, mas em silencio */
          push_aviso_motor(&G.motor, i18n("Não foi possível chamar o celular agora."));
        else
          push_aviso_motor(&G.motor, i18n("Este celular ainda não ativou notificações."));
      } else {
        G.motor.chamadoId = 0;
        push_aviso_motor(&G.motor, i18n("Não foi possível chamar o celular agora."));
      }
      break;

    case COMP_HTTP_PAREAR_CANCELAR:
    case COMP_HTTP_NENHUM:
      break;
  }
}

int companion_iniciar(void) {
  if (G.iniciado) return 1;
  memset(&G, 0, sizeof G);
  pthread_mutex_init(&G.mtx, NULL);
  pthread_cond_init(&G.cond, NULL);

  travar_cliente();
  if (!G.epocaConta) limpar_cliente_locked();
  pthread_mutex_unlock(&G.mtx);
  G.iniciado = 1;
  return 1;
}

void companion_encerrar(void) {
  int i, tinhaFio;
  if (!G.iniciado) return;

  pthread_mutex_lock(&G.mtx);
  G.sair = 1;
  tinhaFio = G.fioAtivo;
  pthread_cond_broadcast(&G.cond);
  pthread_mutex_unlock(&G.mtx);

  if (tinhaFio)
    pthread_join(G.fio, NULL);

  pthread_mutex_lock(&G.mtx);
  if (G.ws) {
    dws_fechar(G.ws);
    G.ws = NULL;
  }
  for (i = 0; i < G.respN; i++)
    free(G.resps[i].corpo);
  G.respN = 0;
  G.reqN = 0;
  pthread_mutex_unlock(&G.mtx);

  pthread_cond_destroy(&G.cond);
  pthread_mutex_destroy(&G.mtx);
  memset(&G, 0, sizeof G);
}

int companion_tem_vinculo(void) {
  if (!G.iniciado) return 0;
  travar_cliente();
  int ativo = G.flagAtivo || tem_ativo_locked();
  pthread_mutex_unlock(&G.mtx);
  return ativo;
}

int companion_disponivel(void) {
  char base[COMP_URL_MAX];
  if (!base_rec_copiar(base, sizeof base)) return 0;
  char assinatura[65];
  return sessao_logada() || (recomenda_ativo() && trakt_conta_assinatura(assinatura));
}

static void montar_corpo_push_locked(const char *celId, const char *motivo,
                                     const char *exceto, char *dst, size_t n) {
  Jsw w;
  const char *txt;
  if (!dst || n == 0) return;
  dst[0] = '\0';
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "tvId", G.tvId);
  if (celId && celId[0]) jsw_cs(&w, "celId", celId);
  jsw_cs(&w, "motivo", motivo_seguro(motivo));
  if (exceto && exceto[0]) jsw_cs(&w, "exceto", exceto);
  if (!G.motor.restrito) {
    const char *tit = G.motor.estado.titulo[0]
                          ? G.motor.estado.titulo
                          : G.motor.estado.grupoVencedor;
    if (G.motor.estado.perfilNome[0])
      jsw_cs(&w, "perfilNome", G.motor.estado.perfilNome);
    if (tit[0])
      jsw_cs(&w, "titulo", tit);
    if (G.motor.estado.grupoCod[0])
      jsw_cs(&w, "grupoCod", G.motor.estado.grupoCod);
  }
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (txt) copiar_str(dst, n, txt);
  jsw_livre(&w);
}

void companion_atualizar(uint32_t agora) {
  int iniciar = 0, casa = 0;
  if (!G.iniciado) return;

  travar_cliente();
  G.agoraAtual = agora;

  /* 1. Drain completed HTTP jobs from worker thread. */
  while (G.respN > 0) {
    CompHttpResp rr = G.resps[0];
    memmove(&G.resps[0], &G.resps[1], (size_t)(G.respN - 1) * sizeof G.resps[0]);
    G.respN--;
    pthread_cond_signal(&G.cond);
    processar_http_resp_locked(&rr, agora);
    free(rr.corpo);
  }

  if (G.legado[0] && !G.carregandoDisps && (int32_t)(agora - G.legadoEm) >= 0) {
    enfileirar_dispositivos_locked();
    G.legadoEm = agora + COMP_BACKOFF_MIN_MS;
  }
  if (G.parearAposLegado && !G.legado[0]) {
    G.parearAposLegado = 0;
    iniciar = G.motor.par.estado == COMP_PAR_CRIANDO;
    casa = G.motor.par.escopoCasa;
  }
  if (G.reconciliar && !G.carregandoDisps && (int32_t)(agora - G.reconciliarEm) >= 0) {
    if ((int32_t)(agora - G.reconciliarPrazo) >= 0 && G.reconciliar > 1) {
      G.reconciliar = 0;
      if (G.motor.par.estado == COMP_PAR_CONFIRMANDO && !strcmp(G.motor.par.celId, G.reconciliarId)) {
        G.motor.par.estado = COMP_PAR_ERRO;
        copiar_str(G.motor.par.erro, sizeof G.motor.par.erro, i18n("Não foi possível confirmar agora."));
      }
    } else {
      G.reconciliar = 2;
      G.reconciliarEm = agora + 2500u;
      enfileirar_dispositivos_locked();
    }
  }

  /* 2. Tick pairing expiration countdown. */
  if (G.motor.par.estado == COMP_PAR_PENDENTE && G.motor.parExpiraMs &&
      (int32_t)(G.motor.parExpiraMs - agora) <= 0)
    cancelar_codigo_locked(&G.motor.par);
  comp_motor_tick_pareamento(&G.motor, agora);

  /* 3. Advance WebSocket state & pump at most COMP_MAX_MSG_POR_QUADRO (4) msgs/frame. */
  if (G.ws) {
    int st = dws_estado(G.ws);
    if (st == DWS_CAIU) {
      int cod = dws_codigo_fechamento(G.ws);
      dws_fechar(G.ws);
      G.ws = NULL;
      comp_motor_marcar_ws_aberto(&G.motor, 0);
      if (cod == 4403) {
        enfileirar_dispositivos_locked();
      } else if (quer_canal_locked()) {
        comp_motor_agendar_reconexao(&G.motor, agora);
      }
    } else if (st == DWS_ABERTO) {
      int lidas = 0;
      if (!G.motor.wsAberto) {
        comp_motor_marcar_ws_aberto(&G.motor, 1);
        comp_motor_resetar_backoff(&G.motor);
      }
      while (lidas < COMP_MAX_MSG_POR_QUADRO) {
        char *msg = dws_receber(G.ws);
        if (!msg) break;
        lidas++;
        comp_motor_resetar_backoff(&G.motor);
        comp_motor_receber_ws(&G.motor, msg, strlen(msg));
        free(msg);
      }
      /* Flush pending queued WS writes & dirty discrete state. */
      while (G.wsOutN > 0) {
        dws_enviar(G.ws, G.wsOut[0]);
        memmove(&G.wsOut[0], &G.wsOut[1], (size_t)(G.wsOutN - 1) * sizeof G.wsOut[0]);
        G.wsOutN--;
      }
      if (G.motor.estadoSujo) {
        char json[8192];
        if (comp_motor_gerar_estado_json(&G.motor, json, sizeof json) && dws_enviar(G.ws, json) != 0)
          G.motor.estadoSujo = 1;
      }
      /* O aceite libera um snapshot no servidor. Publicar primeiro o novo
       * estado (eventualmente PIN/infantil) para não liberar o título anterior. */
      if (G.aceiteAposEstado[0] && !G.motor.estadoSujo) {
        avisar_decisao_locked(G.aceiteAposEstado, 1);
        G.aceiteAposEstado[0] = '\0';
      }
    }
  } else if (!G.legado[0] && !iniciar && quer_canal_locked() && companion_disponivel() && !G.sessaoEmCurso) {
    int pode = 1;
    if (G.motor.aguardandoRecon) {
      int32_t diff = (int32_t)(agora - G.motor.reconectarEmMs);
      if (diff < 0) pode = 0;
    }
    if (pode) {
      if (G.wsBase[0] && G.bilhete[0]) {
        G.motor.aguardandoRecon = 0;
        abrir_ws_locked();
      } else {
        G.motor.aguardandoRecon = 0;
        enfileirar_sessao_locked(agora);
      }
    }
  }

  if (G.ws && G.sessaoFalhas && quer_canal_locked()) enfileirar_sessao_locked(agora);

  /* 4. Handle async HTTP push fallback requested by DO (`push_resultado.dispararPush == 1`). */
  {
    char cId[COMP_ID_MAX], mot[32];
    if (comp_motor_consumir_push(&G.motor, cId, sizeof cId, mot, sizeof mot)) {
      CompHttpReq r;
      char base[COMP_URL_MAX];
      if (base_rec_copiar(base, sizeof base)) {
        memset(&r, 0, sizeof r);
        if (preencher_auth_req(&r)) {
          garantir_tv_id_locked();
          r.op = COMP_HTTP_PUSH_CHAMAR;
          r.isPost = 1;
          r.silencioso = G.motor.pushPend.exceto[0] != '\0';
          snprintf(r.url, sizeof r.url, "%s/v1/companion/push/chamar", base);
          montar_corpo_push_locked(cId, mot, G.motor.pushPend.exceto, r.corpo, sizeof r.corpo);
          enfileirar_http_locked(&r);
        }
      }
    }
  }

  pthread_mutex_unlock(&G.mtx);
  if (iniciar) companion_iniciar_pareamento(casa);
}

static void aplicar_defs_em_estado_locked(CompEstadoTela *st) {
  int restrito;
  if (!st) return;
  restrito = comp_motor_restrito_estado(st);
  if (st->grupoCod[0] || st->grupoFase[0] || st->grupoVencedor[0] ||
      st->grupoMembros > 0 || st->grupoProntos > 0) {
    G.grupoDefAtivo = 0;
  } else if (G.grupoDefAtivo && !restrito) {
    copiar_str(st->grupoCod, sizeof st->grupoCod, G.grupoCodDef);
    copiar_str(st->grupoFase, sizeof st->grupoFase, G.grupoFaseDef);
    copiar_str(st->grupoVencedor, sizeof st->grupoVencedor, G.grupoVencedorDef);
    st->grupoMembros = G.grupoMembrosDef;
    st->grupoProntos = G.grupoProntosDef;
  }

  if (st->resenhaImdb[0] || st->resenhaNota10 > 0 ||
      st->resenhaSpoiler || st->resenhaLinkLb[0]) {
    G.resenhaDefAtivo = 0;
  } else if (G.resenhaDefAtivo && !restrito) {
    copiar_str(st->resenhaImdb, sizeof st->resenhaImdb, G.resenhaImdbDef);
    st->resenhaNota10 = G.resenhaNota10Def;
    st->resenhaSpoiler = G.resenhaSpoilerDef;
    copiar_str(st->resenhaLinkLb, sizeof st->resenhaLinkLb, G.resenhaLinkLbDef);
  }

  if (st->diarioTotal > 0) {
    G.diarioDefAtivo = 0;
  } else if (G.diarioDefAtivo && !restrito) {
    st->diarioTotal = G.diarioTotalDef;
  }
}

void companion_publicar_estado(const CompEstadoTela *st) {
  CompEstadoTela merged;
  if (!G.iniciado || !st) return;
  travar_cliente();
  merged = *st;
  aplicar_defs_em_estado_locked(&merged);
  if (estado_em_escolha(&merged) || estado_pin_ativo(&merged) || estado_infantil(&merged) ||
      (G.motor.temEnv && merged.perfil != G.motor.estado.perfil))
    cancelar_codigo_locked(&G.motor.par);
  comp_motor_publicar_estado(&G.motor, &merged);
  if (G.ws && quer_canal_locked()) enfileirar_sessao_locked(G.agoraAtual);
  pthread_mutex_unlock(&G.mtx);
}

static void preparar_estado_base_locked(CompEstadoTela *st) {
  *st = G.motor.estado;
  if (!G.motor.temEnv) {
    if (perfil_infantil_ativo()) st->infantil = 1;
    if (perfis_precisa_escolher()) st->emEscolha = 1;
  }
}

void companion_definir_grupo(const char *codigo, const char *fase,
                             const char *vencedor, int membros, int prontos) {
  CompEstadoTela st;
  if (!G.iniciado) return;
  travar_cliente();
  copiar_str(G.grupoCodDef, sizeof G.grupoCodDef, codigo ? codigo : "");
  copiar_str(G.grupoFaseDef, sizeof G.grupoFaseDef, fase ? fase : "");
  copiar_str(G.grupoVencedorDef, sizeof G.grupoVencedorDef, vencedor ? vencedor : "");
  G.grupoMembrosDef = membros < 0 ? 0 : membros;
  G.grupoProntosDef = prontos < 0 ? 0 : prontos;
  G.grupoDefAtivo = (G.grupoCodDef[0] || G.grupoFaseDef[0] || G.grupoVencedorDef[0] ||
                     G.grupoMembrosDef > 0 || G.grupoProntosDef > 0) ? 1 : 0;

  preparar_estado_base_locked(&st);
  copiar_str(st.grupoCod, sizeof st.grupoCod, G.grupoCodDef);
  copiar_str(st.grupoFase, sizeof st.grupoFase, G.grupoFaseDef);
  copiar_str(st.grupoVencedor, sizeof st.grupoVencedor, G.grupoVencedorDef);
  st.grupoMembros = G.grupoMembrosDef;
  st.grupoProntos = G.grupoProntosDef;
  comp_motor_publicar_estado(&G.motor, &st);
  pthread_mutex_unlock(&G.mtx);
}

static void registrar_lb_cache_locked(const char *imdb, const char *linkLb) {
  int i, p = perfis_ativo();
  if (p != G.lbCachePerfil) {
    G.lbCacheN = 0;
    G.lbCacheProx = 0;
    G.lbCachePerfil = p;
  }
  if (!imdb || !imdb[0] || !linkLb || !linkLb[0]) return;
  for (i = 0; i < G.lbCacheN; i++) {
    if (strcmp(G.lbCache[i].imdb, imdb) == 0) {
      copiar_str(G.lbCache[i].link, sizeof G.lbCache[i].link, linkLb);
      return;
    }
  }
  if (G.lbCacheN < (int)(sizeof G.lbCache / sizeof G.lbCache[0])) {
    i = G.lbCacheN++;
  } else {
    i = G.lbCacheProx;
    G.lbCacheProx = (G.lbCacheProx + 1) % (int)(sizeof G.lbCache / sizeof G.lbCache[0]);
  }
  copiar_str(G.lbCache[i].imdb, sizeof G.lbCache[i].imdb, imdb);
  copiar_str(G.lbCache[i].link, sizeof G.lbCache[i].link, linkLb);
}

void companion_definir_resenha(const char *imdb, int nota10, int spoiler,
                               const char *linkLb) {
  CompEstadoTela st;
  if (!G.iniciado) return;
  travar_cliente();
  if (imdb && imdb[0] && linkLb && linkLb[0] && !perfil_infantil_ativo())
    registrar_lb_cache_locked(imdb, linkLb);
  copiar_str(G.resenhaImdbDef, sizeof G.resenhaImdbDef, imdb ? imdb : "");
  G.resenhaNota10Def = clamp_int_num((double)nota10, 0, 10, 0);
  G.resenhaSpoilerDef = spoiler ? 1 : 0;
  copiar_str(G.resenhaLinkLbDef, sizeof G.resenhaLinkLbDef, linkLb ? linkLb : "");
  G.resenhaDefAtivo = (G.resenhaImdbDef[0] || G.resenhaNota10Def > 0 ||
                       G.resenhaSpoilerDef || G.resenhaLinkLbDef[0]) ? 1 : 0;

  preparar_estado_base_locked(&st);
  copiar_str(st.resenhaImdb, sizeof st.resenhaImdb, G.resenhaImdbDef);
  st.resenhaNota10 = G.resenhaNota10Def;
  st.resenhaSpoiler = G.resenhaSpoilerDef;
  copiar_str(st.resenhaLinkLb, sizeof st.resenhaLinkLb, G.resenhaLinkLbDef);
  comp_motor_publicar_estado(&G.motor, &st);
  pthread_mutex_unlock(&G.mtx);
}

int companion_resenha_link_lb(const char *imdb, char *dst, size_t n) {
  int i, p, achou = 0;
  if (dst && n > 0) dst[0] = '\0';
  if (!G.iniciado || !imdb || !imdb[0] || perfil_infantil_ativo() ||
      perfis_precisa_escolher() || !companion_disponivel())
    return 0;
  travar_cliente();
  p = perfis_ativo();
  if (p != G.lbCachePerfil) {
    G.lbCacheN = 0;
    G.lbCacheProx = 0;
    G.lbCachePerfil = p;
  }
  if (G.resenhaImdbDef[0] && strcmp(G.resenhaImdbDef, imdb) == 0 && G.resenhaLinkLbDef[0]) {
    if (dst && n > 0) copiar_str(dst, n, G.resenhaLinkLbDef);
    achou = 1;
  } else {
    for (i = 0; i < G.lbCacheN; i++) {
      if (strcmp(G.lbCache[i].imdb, imdb) == 0 && G.lbCache[i].link[0]) {
        if (dst && n > 0) copiar_str(dst, n, G.lbCache[i].link);
        achou = 1;
        break;
      }
    }
  }
  pthread_mutex_unlock(&G.mtx);
  return achou;
}

int companion_tem_resenha_lb(const char *imdb) {
  return companion_resenha_link_lb(imdb, NULL, 0);
}

void companion_definir_diario(int total) {
  CompEstadoTela st;
  if (!G.iniciado) return;
  travar_cliente();
  G.diarioTotalDef = total < 0 ? 0 : total;
  G.diarioDefAtivo = (G.diarioTotalDef > 0) ? 1 : 0;

  preparar_estado_base_locked(&st);
  st.diarioTotal = G.diarioTotalDef;
  comp_motor_publicar_estado(&G.motor, &st);
  pthread_mutex_unlock(&G.mtx);
}

int companion_iniciar_pareamento(int escopo) {
  CompHttpReq r;
  char base[COMP_URL_MAX];
  Jsw w;
  const char *txt;
  int casa = escopo ? 1 : 0;

  if (!G.iniciado) return 0;

  travar_cliente();
  G.parearAposLegado = 0;
  if (G.motor.restrito || perfil_infantil_ativo() || perfis_precisa_escolher()) {
    memset(&G.motor.par, 0, sizeof G.motor.par);
    G.motor.par.estado = COMP_PAR_BLOQUEADO;
    G.motor.par.escopoCasa = casa;
    copiar_str(G.motor.par.erro, sizeof G.motor.par.erro,
               i18n("Disponível apenas em perfis adultos."));
    pthread_mutex_unlock(&G.mtx);
    return 0;
  }
  if (!companion_disponivel() || !base_rec_copiar(base, sizeof base)) {
    memset(&G.motor.par, 0, sizeof G.motor.par);
    G.motor.par.estado = COMP_PAR_ERRO;
    copiar_str(G.motor.par.erro, sizeof G.motor.par.erro,
               i18n("Entre com sua conta na TV para conectar um celular."));
    pthread_mutex_unlock(&G.mtx);
    return 0;
  }

  memset(&r, 0, sizeof r);
  if (!preencher_auth_req(&r)) {
    memset(&G.motor.par, 0, sizeof G.motor.par);
    G.motor.par.estado = COMP_PAR_ERRO;
    copiar_str(G.motor.par.erro, sizeof G.motor.par.erro,
               i18n("Entre com sua conta na TV para conectar um celular."));
    pthread_mutex_unlock(&G.mtx);
    return 0;
  }

  memset(&G.motor.par, 0, sizeof G.motor.par);
  G.motor.par.estado = COMP_PAR_CRIANDO;
  G.motor.par.escopoCasa = casa;
  if (G.legado[0]) {
    enfileirar_dispositivos_locked();
    G.parearAposLegado = G.carregandoDisps;
    int aguardando = G.parearAposLegado;
    if (!aguardando) {
      G.motor.par.estado = COMP_PAR_ERRO;
      copiar_str(G.motor.par.erro, sizeof G.motor.par.erro, mensagem_erro_parear(0, NULL));
    }
    pthread_mutex_unlock(&G.mtx);
    return aguardando;
  }
  garantir_tv_id_locked();
  G.motor.parExpiraMs = 0u;
  G.motor.parReqId = (G.motor.parReqId + 1u) ? (G.motor.parReqId + 1u) : 1u;
  G.motor.confN = 0;

  r.op = COMP_HTTP_PAREAR_INI;
  r.isPost = 1;
  r.escopoCasa = casa;
  r.parReqId = G.motor.parReqId;
  snprintf(r.url, sizeof r.url, "%s/v1/companion/parear/iniciar", base);

  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "tvId", G.tvId);
  jsw_cs(&w, "nomeTv", nome_tv_padrao());
  jsw_ci(&w, "perfilPrincipal", perfis_principal());
  jsw_ci(&w, "parReqId", r.parReqId);
  jsw_ci(&w, "perfil", G.motor.temEnv ? G.motor.estado.perfil : perfis_ativo());
  jsw_cs(&w, "perfilNome", G.motor.estado.perfilNome);
  jsw_cs(&w, "escopo", casa ? "casa" : "perfil");
  jsw_ci(&w, "infantil", 0);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (txt) copiar_str(r.corpo, sizeof r.corpo, txt);
  jsw_livre(&w);

  if (!r.corpo[0] || !enfileirar_http_locked(&r)) {
    G.motor.par.estado = COMP_PAR_ERRO;
    copiar_str(G.motor.par.erro, sizeof G.motor.par.erro,
               i18n("Não foi possível gerar o código agora."));
    pthread_mutex_unlock(&G.mtx);
    return 0;
  }
  if (!G.ws && !G.sessaoEmCurso)
    enfileirar_sessao_locked(G.agoraAtual);
  pthread_mutex_unlock(&G.mtx);
  return 1;
}

void companion_cancelar_pareamento(void) {
  if (!G.iniciado) return;
  travar_cliente();
  G.parearAposLegado = 0;
  /* A decisão já enviada termina mesmo se a pessoa fechar a folha. */
  if (G.motor.par.estado == COMP_PAR_CONFIRMANDO) {
    pthread_mutex_unlock(&G.mtx);
    return;
  }
  cancelar_codigo_locked(&G.motor.par);
  memset(&G.motor.par, 0, sizeof G.motor.par);
  G.motor.parExpiraMs = 0u;
  G.motor.parReqId = (G.motor.parReqId + 1u) ? (G.motor.parReqId + 1u) : 1u;
  G.motor.confN = 0;
  if (!G.flagAtivo && G.ws) {
    dws_fechar(G.ws);
    G.ws = NULL;
    comp_motor_marcar_ws_aberto(&G.motor, 0);
  }
  pthread_mutex_unlock(&G.mtx);
}

int companion_estado_pareamento(CompPareamentoInfo *out) {
  if (!G.iniciado || !out) return 0;
  travar_cliente();
  *out = G.motor.par;
  pthread_mutex_unlock(&G.mtx);
  return out->estado != COMP_PAR_NENHUM;
}

int companion_confirmar_pareamento(const char *celId, int aceitar) {
  int enviado;
  if (!G.iniciado || !celId || !celId[0]) return 0;
  travar_cliente();
  comp_motor_tick_pareamento(&G.motor, G.agoraAtual);
  if (G.motor.par.estado != COMP_PAR_PENDENTE || strcmp(G.motor.par.celId, celId) ||
      G.motor.restrito || perfil_infantil_ativo() || perfis_precisa_escolher()) {
    pthread_mutex_unlock(&G.mtx);
    return 0;
  }
  remover_conf_motor(&G.motor, celId);
  enviado = post_pareamento_locked(G.motor.par.codigo, celId, aceitar);
  if (aceitar && enviado) {
    /* O pedido é recuperável após sair da conta. Só o 200 do servidor
     * libera o telefone por WS e persiste a conexão como ativa. */
    if (!G.flagAtivo) {
      dados_gravar(G.arqAtivo, "?");
      dados_sincronizar_logo();
    }
    G.motor.par.estado = COMP_PAR_CONFIRMANDO;
  } else {
    comp_motor_decidir_pareamento(&G.motor, celId, 0);
    avisar_decisao_locked(celId, 0);
    if (aceitar) {
      G.motor.par.estado = COMP_PAR_ERRO;
      copiar_str(G.motor.par.erro, sizeof G.motor.par.erro,
                 i18n("Não foi possível confirmar agora."));
    }
    if (!G.flagAtivo && G.motor.nDisps == 0 && G.ws) {
      dws_fechar(G.ws);
      G.ws = NULL;
      comp_motor_marcar_ws_aberto(&G.motor, 0);
    }
  }
  pthread_mutex_unlock(&G.mtx);
  return !aceitar || enviado;
}

void companion_recarregar_dispositivos(void) {
  if (!G.iniciado || !companion_disponivel()) return;
  travar_cliente();
  if (!eh_hex32(G.tvId) && !G.legado[0] && !G.flagAtivo) {
    /* Never paired on this TV: keep zero files/network overhead until pairing starts. */
    G.motor.nDisps = 0;
    G.carregandoDisps = 0;
    pthread_mutex_unlock(&G.mtx);
    return;
  }
  enfileirar_dispositivos_locked();
  pthread_mutex_unlock(&G.mtx);
}

int companion_dispositivos(CompDispositivo *out, int max) {
  int i, n = 0;
  if (!G.iniciado || !out || max <= 0) return 0;
  travar_cliente();
  for (i = 0; i < G.motor.nDisps && n < max; i++) {
    if (!G.motor.disps[i].pendente)
      out[n++] = G.motor.disps[i];
  }
  pthread_mutex_unlock(&G.mtx);
  return n;
}

int companion_revogar(const char *celId) {
  CompHttpReq r;
  char base[COMP_URL_MAX];
  int ok = 0;
  Jsw w;
  const char *txt;

  if (!G.iniciado || !celId || !celId[0]) return 0;
  travar_cliente();
  if (G.revogando[0]) {
    ok = !strcmp(G.revogando, celId);
    pthread_mutex_unlock(&G.mtx);
    return ok;
  }

  if (eh_hex32(G.tvId) && !G.motor.restrito && !perfil_infantil_ativo() &&
      !perfis_precisa_escolher() && base_rec_copiar(base, sizeof base)) {
    memset(&r, 0, sizeof r);
    if (preencher_auth_req(&r)) {
      r.op = COMP_HTTP_REVOGAR;
      r.isPost = 1;
      copiar_str(r.celId, sizeof r.celId, celId);
      snprintf(r.url, sizeof r.url, "%s/v1/companion/dispositivos/revogar", base);
      jsw_iniciar(&w);
      jsw_obj_ini(&w);
      jsw_cs(&w, "tvId", G.tvId);
      jsw_cs(&w, "celId", celId);
      jsw_obj_fim(&w);
      txt = jsw_texto_final(&w);
      if (txt) copiar_str(r.corpo, sizeof r.corpo, txt);
      jsw_livre(&w);
      ok = r.corpo[0] && enfileirar_http_locked(&r);
      if (ok) copiar_str(G.revogando, sizeof G.revogando, celId);
    }
  }
  pthread_mutex_unlock(&G.mtx);
  return ok;
}

// So muda na tela depois que o servidor aceitar.
int companion_definir_escopo(const char *celId, int casa) {
  CompHttpReq r;
  char base[COMP_URL_MAX];
  Jsw w;
  const char *txt;
  int perfil, ok = 0;
  if (!G.iniciado || !celId || !celId[0]) return 0;
  travar_cliente();
  perfil = G.motor.temEnv ? G.motor.estado.perfil : perfis_ativo();
  memset(&r, 0, sizeof r);
  if (eh_hex32(G.tvId) && perfil > 0 && !G.motor.restrito && base_rec_copiar(base, sizeof base) && preencher_auth_req(&r)) {
    r.op = COMP_HTTP_ESCOPO;
    r.isPost = 1;
    r.escopoCasa = !!casa;
    r.parReqId = (uint32_t)perfil;        // volta na resposta como o novo dono
    copiar_str(r.celId, sizeof r.celId, celId);
    snprintf(r.url, sizeof r.url, "%s/v1/companion/dispositivos/escopo", base);
    jsw_iniciar(&w);
    jsw_obj_ini(&w);
    jsw_cs(&w, "tvId", G.tvId);
    jsw_cs(&w, "celId", celId);
    jsw_cs(&w, "escopo", casa ? "casa" : "perfil");
    jsw_ci(&w, "perfil", perfil);
    jsw_obj_fim(&w);
    txt = jsw_texto_final(&w);
    if (txt) { copiar_str(r.corpo, sizeof r.corpo, txt); ok = 1; }
    jsw_livre(&w);
    if (ok) ok = enfileirar_http_locked(&r);
  }
  pthread_mutex_unlock(&G.mtx);
  return ok;
}

// Prefere o aparelho em primeiro plano. Nunca divulga a URL da sala local.
int companion_convidar_perfil(const char *motivo, char *nome, size_t capacidade) {
  CompDispositivo pares[COMP_MAX_DISPOSITIVOS];
  int perfil = perfis_ativo(), melhor = -1, prioridade = 0;
  if (!nome || !capacidade) return 0;
  nome[0] = 0;
  if (!G.iniciado || perfil <= 0 || perfil_infantil_ativo() || perfis_precisa_escolher()) return 0;
  travar_cliente();
  int restrito = G.motor.restrito;
  pthread_mutex_unlock(&G.mtx);
  if (restrito) return 0;
  int n = companion_dispositivos(pares, COMP_MAX_DISPOSITIVOS);
  for (int i = 0; i < n; i++) {
    const CompDispositivo *d = &pares[i];
    if (!d->nome[0] || !d->celId[0] || (!d->escopoCasa && d->perfilDono != perfil)) continue;
    int p = d->online && d->visivel ? 2 + d->emFoco : d->pushAtivo;
    if (p > prioridade) { melhor = i; prioridade = p; }
  }
  if (melhor < 0 || !companion_chamar_celular(pares[melhor].celId, motivo)) return 0;
  copiar_str(nome, capacidade, pares[melhor].nome);
  return 1;
}

unsigned companion_chamados_abertos(char *nome, size_t n) {
  unsigned q;
  if (nome && n) nome[0] = 0;
  if (!G.iniciado) return 0;
  travar_cliente();
  q = G.motor.chamadosAbertos;
  if (nome && n) copiar_str(nome, n, G.motor.chamadoNome);
  pthread_mutex_unlock(&G.mtx);
  return q;
}

int companion_chamar_celular(const char *celId, const char *motivo) {
  const char *mot = motivo_seguro(motivo);
  char wsMsg[256];

  if (!G.iniciado || !companion_disponivel()) return 0;
  travar_cliente();
  if (!eh_hex32(G.tvId) && !G.flagAtivo && G.motor.nDisps == 0) {
    pthread_mutex_unlock(&G.mtx);
    return 0;
  }
  if (strcmp(mot, "cancelado") == 0) G.motor.chamadoId = 0;   /* sem "Sem resposta" depois */

  if (G.ws && G.motor.wsAberto &&
      comp_motor_gerar_chamar_json(celId, mot, wsMsg, sizeof wsMsg) &&
      dws_enviar(G.ws, wsMsg) == 0) {
    pthread_mutex_unlock(&G.mtx);
    return 1;
  }

  /* Cancelar só retira o aviso de quem está com o app aberto; nunca vira push. */
  if (strcmp(mot, "cancelado") == 0) {
    pthread_mutex_unlock(&G.mtx);
    return 0;
  }

  /* WS offline or unavailable: go directly to Web Push endpoint. */
  {
    CompHttpReq r;
    char base[COMP_URL_MAX];
    if (!base_rec_copiar(base, sizeof base)) {
      pthread_mutex_unlock(&G.mtx);
      return 0;
    }
    memset(&r, 0, sizeof r);
    if (!preencher_auth_req(&r)) {
      pthread_mutex_unlock(&G.mtx);
      return 0;
    }
    garantir_tv_id_locked();
    r.op = COMP_HTTP_PUSH_CHAMAR;
    r.isPost = 1;
    if (celId && celId[0]) copiar_str(r.celId, sizeof r.celId, celId);
    snprintf(r.url, sizeof r.url, "%s/v1/companion/push/chamar", base);
    montar_corpo_push_locked(celId, mot, NULL, r.corpo, sizeof r.corpo);
    int enviado = enfileirar_http_locked(&r);
    pthread_mutex_unlock(&G.mtx);
    return enviado;
  }
}

int companion_enviar_bilhete_sala(const char *salaId, const char *codigoCel, const char *celId) {
  char wsMsg[384];
  int ok = 0;
  if (!G.iniciado || !salaId || !salaId[0] || !codigoCel || !codigoCel[0] || !celId || !celId[0]) return 0;
  int perfil = perfis_ativo();
  if (perfil <= 0 || perfil_infantil_ativo() || perfis_precisa_escolher()) return 0;

  travar_cliente();
  // O aparelho pode ter saído ou mudado de perfil enquanto a sala gerava o
  // bilhete. A TV pode tentar de novo enquanto o convite ainda estiver ativo.
  if (G.ws && G.motor.wsAberto && !G.motor.restrito) {
    for (int i = 0; i < G.motor.nDisps; i++) {
      const CompDispositivo *d = &G.motor.disps[i];
      if (strcmp(d->celId, celId) || !d->online || d->pendente) continue;
      if (!d->escopoCasa && d->perfilDono != perfil) break;
      if (comp_motor_gerar_sala_bilhete_json(salaId, codigoCel, celId, wsMsg, sizeof wsMsg))
        ok = (dws_enviar(G.ws, wsMsg) == 0);
      break;
    }
  }
  pthread_mutex_unlock(&G.mtx);
  return ok;
}

int companion_conectado_n(void) {
  int n;
  if (!G.iniciado) return 0;
  travar_cliente();
  n = G.motor.conectados;
  pthread_mutex_unlock(&G.mtx);
  return n;
}

int companion_digitando_nome(char *dst, size_t n) {
  int tem = 0;
  if (!dst || n == 0) return 0;
  dst[0] = '\0';
  if (!G.iniciado) return 0;
  travar_cliente();
  if (!G.motor.restrito && G.motor.focoCelId[0]) {
    copiar_str(dst, n, G.motor.focoNome[0] ? G.motor.focoNome : i18n("Celular"));
    tem = 1;
  }
  pthread_mutex_unlock(&G.mtx);
  return tem;
}

int companion_pegar_busca(char *dst, size_t n) {
  int ok;
  if (!G.iniciado) return 0;
  travar_cliente();
  ok = comp_motor_pegar_busca(&G.motor, dst, n);
  pthread_mutex_unlock(&G.mtx);
  return ok;
}

int companion_pegar_cmd(CompCmd *out) {
  int ok;
  if (!G.iniciado) return 0;
  travar_cliente();
  ok = comp_motor_pegar_cmd(&G.motor, out);
  pthread_mutex_unlock(&G.mtx);
  return ok;
}

int companion_pegar_cofre(CompCofre *de, char *texto, size_t n) {
  int ok;
  if (!G.iniciado || !de || !texto) return 0;
  travar_cliente();
  ok = comp_motor_pegar_cofre(&G.motor, de);
  pthread_mutex_unlock(&G.mtx);
  return ok && compcofre_abrir(de->k, de->n, de->c, texto, n) > 0;
}

int companion_responder_cofre(const CompCofre *de, const char *texto) {
  static char c[COMPCOFRE_C_MAX], json[COMPCOFRE_C_MAX + 512];   /* so o fio de desenho */
  char n[COMPCOFRE_N_MAX];
  int ok = 0;
  if (!G.iniciado || !de || !compcofre_fechar(de->k, texto, n, sizeof n, c, sizeof c)) return 0;
  /* A chave que volta e a do celular: e por ela que ele sabe qual pedido foi. */
  if (!comp_motor_gerar_cofre_json(de->celId, de->k, n, c, json, sizeof json)) return 0;
  travar_cliente();
  if (G.ws && G.motor.wsAberto) ok = dws_enviar(G.ws, json) == 0;
  pthread_mutex_unlock(&G.mtx);
  return ok;
}

int companion_pegar_confirmacao(CompConfirmacao *out) {
  int ok;
  if (!G.iniciado) return 0;
  travar_cliente();
  ok = comp_motor_pegar_confirmacao(&G.motor, out);
  pthread_mutex_unlock(&G.mtx);
  return ok;
}

int companion_pegar_aviso(char *dst, size_t n) {
  int ok;
  if (!G.iniciado) return 0;
  travar_cliente();
  ok = comp_motor_pegar_aviso(&G.motor, dst, n);
  pthread_mutex_unlock(&G.mtx);
  return ok;
}

int companion_perfil_atual_nome(char *dst, size_t n) {
  if (!dst || n == 0) return 0;
  dst[0] = '\0';
  if (!G.iniciado) return 0;
  travar_cliente();
  if (G.motor.estado.perfilNome[0]) {
    copiar_str(dst, n, G.motor.estado.perfilNome);
    pthread_mutex_unlock(&G.mtx);
    return 1;
  }
  pthread_mutex_unlock(&G.mtx);
  return 0;
}

int companion_carregando_dispositivos(void) {
  int c;
  if (!G.iniciado) return 0;
  travar_cliente();
  c = G.carregandoDisps;
  pthread_mutex_unlock(&G.mtx);
  return c;
}

#ifdef NV_TESTE
CompMotor *companion_teste_motor(void) { return &G.motor; }
int        companion_teste_ws_ativo(void) { return G.ws != NULL; }
int        companion_teste_ativo_persistido(void) { return G.flagAtivo; }
void       companion_teste_tv_id(char *dst, size_t n) { copiar_str(dst, n, G.tvId); }
uint32_t   companion_teste_proximo_recon_ms(void) { return G.motor.reconectarEmMs; }
#endif

#endif /* !COMP_MOTOR_PURO */
