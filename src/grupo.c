/* Escolher em grupo — motor puro (GrupoMotor) e cliente conectado (/v1/grupo + /grupo/ws). */

#ifndef GRUPO_MOTOR_PURO
#define _POSIX_C_SOURCE 200809L
#endif

#include "grupo.h"
#include "js.h"
#include "jsw.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef GRUPO_MOTOR_PURO
#ifndef i18n
#define i18n(s) (s)
#endif
#else
#include "catalogo.h"
#include "discordws.h"
#include "idioma.h"
#include "nvbackend.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "recomenda.h"
#include "rede.h"
#include "sessao.h"
#include <pthread.h>
#include <time.h>
#endif

#ifndef NV_REC_URL
#define NV_REC_URL ""
#endif

#ifndef JUNTOS_URL
#ifdef NV_JUNTOS_URL
#define JUNTOS_URL NV_JUNTOS_URL
#else
#define JUNTOS_URL ""
#endif
#endif

#define GR_WS_OUT_CAP 16

static void copiar_str(char *dst, size_t n, const char *src) {
  if (!dst || n == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  snprintf(dst, n, "%s", src);
}

#ifndef GRUPO_MOTOR_PURO
static int contem_ci(const char *hay, const char *needle) {
  size_t nl;
  if (!hay || !needle || !needle[0]) return 0;
  nl = strlen(needle);
  for (; *hay; hay++) {
    size_t i = 0;
    while (i < nl && hay[i] &&
           tolower((unsigned char)hay[i]) == tolower((unsigned char)needle[i])) {
      i++;
    }
    if (i == nl) return 1;
  }
  return 0;
}
#endif

static uint32_t misturar32(uint32_t h) {
  h ^= h >> 16;
  h *= 0x85ebca6bu;
  h ^= h >> 13;
  h *= 0xc2b2ae35u;
  h ^= h >> 16;
  return h;
}

static uint32_t fnv_str(uint32_t h, const char *s) {
  if (!s) return h;
  while (*s) {
    h ^= (unsigned char)*s++;
    h *= 16777619u;
  }
  return h;
}

static int achar_eu_idx(const GrupoMotor *m) {
  int i;
  if (!m || m->nMembros <= 0) return -1;
  for (i = 0; i < m->nMembros; i++) {
    if (m->membros[i].eu) return i;
  }
  return 0;
}

static int achar_carta_por_imdb(const GrupoCarta *v, int n, const char *imdb) {
  int i;
  if (!v || !imdb || !imdb[0]) return -1;
  for (i = 0; i < n; i++) {
    if (strcmp(v[i].imdb, imdb) == 0) return i;
  }
  return -1;
}

static int achar_membro_por_id(const GrupoMotor *m, const char *id) {
  int i;
  if (!m || !id || !id[0]) return -1;
  for (i = 0; i < m->nMembros; i++) {
    if (strcmp(m->membros[i].id, id) == 0) return i;
  }
  return -1;
}

void grupo_motor_qr_url_de(const char *baseUrl, const char *codigo, char *dst, size_t n) {
  char base[192];
  size_t len;
  const char *cod = (codigo && codigo[0]) ? codigo : "000000";
  if (!dst || n == 0) return;

  if (baseUrl && baseUrl[0]) copiar_str(base, sizeof base, baseUrl);
  else if (JUNTOS_URL[0]) copiar_str(base, sizeof base, JUNTOS_URL);
  else copiar_str(base, sizeof base, "https://nuvio.app");

  len = strlen(base);
  while (len > 0 && base[len - 1] == '/') base[--len] = '\0';
  if (len >= 2 && strcmp(base + len - 2, "/g") == 0) {
    base[len - 2] = '\0';
  }
  snprintf(dst, n, "%s/g/%s", base, cod);
}

static void reconstruir_pilha(GrupoMotor *m) {
  int i;
  if (!m) return;
  m->nPilha = 0;
  for (i = 0; i < m->nPool && m->nPilha < GR_MAX_CARTAS; i++) {
    if (grupo_motor_carta_casa_filtro(&m->pool[i], &m->filtro)) {
      m->pilha[m->nPilha] = m->pool[i];
      m->pilha[m->nPilha].meuVoto = GR_VOTO_NENHUM;
      m->nPilha++;
    }
  }
  m->cartaAtual = 0;
  m->vencedorIdx = -1;
  m->semMatch = 0;
  m->unanime = 0;
  m->nRunners = 0;
  m->aguardandoColegas = 0;
  memset(&m->desempate, 0, sizeof m->desempate);
  m->desempate.idxA = -1;
  m->desempate.idxB = -1;
  m->desempate.sorteadoIdx = -1;
  memset(m->privVotos, 0, sizeof m->privVotos);
  memset(m->pontosCache, 0, sizeof m->pontosCache);
  memset(m->apoiosCache, 0, sizeof m->apoiosCache);
}

void grupo_motor_iniciar(GrupoMotor *m, uint32_t semente) {
  if (!m) return;
  memset(m, 0, sizeof *m);
  m->fase = GR_MONTANDO;
  m->semente = semente ? semente : 0x5a17c391u;
  m->vencedorIdx = -1;
  m->desempate.idxA = -1;
  m->desempate.idxB = -1;
  m->desempate.sorteadoIdx = -1;
  m->desempate.semente = m->semente;
  copiar_str(m->codigo, sizeof m->codigo, "619482");
  if (JUNTOS_URL[0]) copiar_str(m->webBase, sizeof m->webBase, JUNTOS_URL);
  grupo_motor_qr_url_de(m->webBase, m->codigo, m->qrUrl, sizeof m->qrUrl);
}

void grupo_motor_definir_base_url(GrupoMotor *m, const char *baseUrl) {
  if (!m) return;
  copiar_str(m->webBase, sizeof m->webBase, baseUrl ? baseUrl : "");
  grupo_motor_qr_url_de(m->webBase, m->codigo, m->qrUrl, sizeof m->qrUrl);
}

void grupo_motor_definir_codigo(GrupoMotor *m, const char *codigo) {
  char limpo[GR_CODIGO_MAX];
  int i, k = 0;
  if (!m || !codigo) return;
  for (i = 0; codigo[i] && k < (int)sizeof limpo - 1; i++) {
    unsigned char ch = (unsigned char)codigo[i];
    if (isalnum(ch)) limpo[k++] = (char)toupper(ch);
  }
  limpo[k] = '\0';
  if (!limpo[0]) return;
  copiar_str(m->codigo, sizeof m->codigo, limpo);
  grupo_motor_qr_url_de(m->webBase, m->codigo, m->qrUrl, sizeof m->qrUrl);
}

int grupo_motor_adicionar_pool(GrupoMotor *m, const GrupoCarta *c) {
  GrupoCarta item;
  if (!m || !c || !c->imdb[0] || !c->titulo[0]) return 0;
  if (achar_carta_por_imdb(m->pool, m->nPool, c->imdb) >= 0) return 0;
  if (m->nPool >= GR_MAX_CARTAS) return 0;
  item = *c;
  item.meuVoto = GR_VOTO_NENHUM;
  if (item.tipo != GR_TIPO_FILMES && item.tipo != GR_TIPO_SERIES)
    item.tipo = GR_TIPO_FILMES;
  m->pool[m->nPool++] = item;
  if (m->fase == GR_MONTANDO) reconstruir_pilha(m);
  return 1;
}

int grupo_motor_adicionar_sugestao(GrupoMotor *m, const GrupoCarta *c) {
  GrupoCarta item;
  if (!m || !c || !c->imdb[0] || !c->titulo[0]) return 0;
  if (achar_carta_por_imdb(m->pool, m->nPool, c->imdb) >= 0) return 0;
  if (achar_carta_por_imdb(m->sugestoes, m->nSugestoes, c->imdb) >= 0) return 0;
  if (m->nSugestoes >= GR_MAX_SUGESTOES) return 0;
  item = *c;
  item.meuVoto = GR_VOTO_NENHUM;
  if (item.tipo != GR_TIPO_FILMES && item.tipo != GR_TIPO_SERIES)
    item.tipo = GR_TIPO_FILMES;
  m->sugestoes[m->nSugestoes++] = item;
  return 1;
}

static void remover_sugestao_imdb(GrupoMotor *m, const char *imdb) {
  int i;
  if (!m || !imdb || !imdb[0]) return;
  for (i = 0; i < m->nSugestoes; i++) {
    if (strcmp(m->sugestoes[i].imdb, imdb) == 0) {
      if (i + 1 < m->nSugestoes)
        memmove(&m->sugestoes[i], &m->sugestoes[i + 1],
                (size_t)(m->nSugestoes - 1 - i) * sizeof m->sugestoes[0]);
      m->nSugestoes--;
      return;
    }
  }
}

int grupo_motor_adicionar_carta(GrupoMotor *m, const GrupoCarta *c) {
  GrupoCarta item;
  int idx;
  if (!m || !c || !c->imdb[0] || !c->titulo[0]) return 0;
  if (m->fase != GR_MONTANDO) return 0;

  item = *c;
  item.meuVoto = GR_VOTO_NENHUM;
  item.extra = 1;
  if (item.tipo != GR_TIPO_FILMES && item.tipo != GR_TIPO_SERIES)
    item.tipo = GR_TIPO_FILMES;

  idx = achar_carta_por_imdb(m->pool, m->nPool, item.imdb);
  if (idx < 0) {
    if (m->nPool >= GR_MAX_CARTAS) return 0;
    m->pool[m->nPool++] = item;
  } else {
    m->pool[idx] = item;
  }
  remover_sugestao_imdb(m, item.imdb);

  /* Preserva consistencia estrita: se o titulo adicionado nao casa com os filtros
   * ativos, limpa o filtro conflitante para que a pilha e o filtro sempre concordem. */
  if (!grupo_motor_carta_casa_filtro(&item, &m->filtro)) {
    memset(&m->filtro, 0, sizeof m->filtro);
  }
  reconstruir_pilha(m);
  return 1;
}

int grupo_motor_sugerir(GrupoMotor *m, int idxSug) {
  GrupoCarta c;
  if (!m || m->fase != GR_MONTANDO) return 0;
  if (idxSug < 0 || idxSug >= m->nSugestoes) return 0;
  c = m->sugestoes[idxSug];
  c.extra = 1;
  return grupo_motor_adicionar_carta(m, &c);
}

int grupo_motor_definir_membro_eu(GrupoMotor *m, const char *id, const char *nome,
                                  const char *avatar, const char *dispositivo) {
  int i;
  GrupoMembro *eu = NULL;
  if (!m) return 0;
  for (i = 0; i < m->nMembros; i++) {
    if (m->membros[i].eu) { eu = &m->membros[i]; break; }
  }
  if (!eu) {
    if (m->nMembros >= GR_MAX_MEMBROS) return 0;
    if (m->nMembros > 0)
      memmove(&m->membros[1], &m->membros[0], (size_t)m->nMembros * sizeof m->membros[0]);
    eu = &m->membros[0];
    m->nMembros++;
  }
  memset(eu, 0, sizeof *eu);
  copiar_str(eu->id, sizeof eu->id, (id && id[0]) ? id : "eu");
  copiar_str(eu->nome, sizeof eu->nome, (nome && nome[0]) ? nome : i18n("Você"));
  copiar_str(eu->avatar, sizeof eu->avatar, avatar ? avatar : "");
  copiar_str(eu->dispositivo, sizeof eu->dispositivo,
             (dispositivo && dispositivo[0]) ? dispositivo : i18n("Na TV"));
  eu->eu = 1;
  eu->online = 1;
  return 1;
}

int grupo_motor_adicionar_membro(GrupoMotor *m, const char *id, const char *nome,
                                 const char *avatar, const char *dispositivo, int online) {
  int idx;
  GrupoMembro *mb;
  if (!m || !id || !id[0]) return -1;
  idx = achar_membro_por_id(m, id);
  if (idx < 0) {
    if (m->nMembros >= GR_MAX_MEMBROS) return -1;
    idx = m->nMembros++;
    memset(&m->membros[idx], 0, sizeof m->membros[idx]);
    copiar_str(m->membros[idx].id, sizeof m->membros[idx].id, id);
  }
  mb = &m->membros[idx];
  if (nome && nome[0]) copiar_str(mb->nome, sizeof mb->nome, nome);
  else if (!mb->nome[0]) copiar_str(mb->nome, sizeof mb->nome, id);
  if (avatar && avatar[0]) copiar_str(mb->avatar, sizeof mb->avatar, avatar);
  if (dispositivo && dispositivo[0])
    copiar_str(mb->dispositivo, sizeof mb->dispositivo, dispositivo);
  else if (!mb->dispositivo[0])
    copiar_str(mb->dispositivo, sizeof mb->dispositivo, i18n("No celular"));
  mb->online = online ? 1 : 0;
  return idx;
}

int grupo_motor_carta_casa_filtro(const GrupoCarta *c, const GrupoFiltro *f) {
  if (!c) return 0;
  if (!f) return 1;
  if (f->tipo != GR_TIPO_TODOS && c->tipo != f->tipo) return 0;
  if (f->dur == GR_DUR_CURTO) {
    if (c->tipo == GR_TIPO_SERIES) return 0;
    if (c->durMin > 120) return 0;
  } else if (f->dur == GR_DUR_MARATONA) {
    if (c->tipo == GR_TIPO_FILMES && c->durMin > 0 && c->durMin <= 120) return 0;
  }
  if (f->climas != GR_CLIMA_QUALQUER) {
    if ((c->climas & f->climas) == 0u) return 0;
  }
  return 1;
}

void grupo_motor_aplicar_filtro(GrupoMotor *m, GrupoFiltro f) {
  if (!m || m->fase != GR_MONTANDO) return;
  m->filtro = f;
  reconstruir_pilha(m);
}

// Outra ordem para a mesa. A sala so recebe a pilha ao abrir a votacao.
void grupo_motor_embaralhar(GrupoMotor *m) {
  if (!m || m->fase != GR_MONTANDO) return;
  for (int i = m->nPool - 1; i > 0; i--) {
    m->semente = m->semente * 1664525u + 1013904223u;
    int j = (int)((m->semente >> 8) % (uint32_t)(i + 1));
    GrupoCarta c = m->pool[i];
    m->pool[i] = m->pool[j];
    m->pool[j] = c;
  }
  reconstruir_pilha(m);
}

void grupo_motor_limpar_filtros(GrupoMotor *m) {
  GrupoFiltro limpo = { GR_TIPO_TODOS, GR_DUR_QUALQUER, GR_CLIMA_QUALQUER };
  if (!m || m->fase != GR_MONTANDO) return;
  m->filtro = limpo;
  reconstruir_pilha(m);
}

int grupo_motor_abrir_votacao(GrupoMotor *m) {
  int i;
  if (!m || m->fase != GR_MONTANDO) return 0;
  if (m->nPilha <= 0) return 0;
  if (m->nMembros <= 0)
    grupo_motor_definir_membro_eu(m, "eu", i18n("Você"), "", i18n("Na TV"));

  for (i = 0; i < m->nPilha; i++)
    m->pilha[i].meuVoto = GR_VOTO_NENHUM;
  memset(m->privVotos, 0, sizeof m->privVotos);
  memset(m->pontosCache, 0, sizeof m->pontosCache);
  memset(m->apoiosCache, 0, sizeof m->apoiosCache);
  for (i = 0; i < m->nMembros; i++) {
    m->membros[i].pos = 0;
    m->membros[i].pronto = 0;
  }
  m->cartaAtual = 0;
  m->vencedorIdx = -1;
  m->semMatch = 0;
  m->unanime = 0;
  m->nRunners = 0;
  m->aguardandoColegas = 0;
  memset(&m->desempate, 0, sizeof m->desempate);
  m->desempate.idxA = -1;
  m->desempate.idxB = -1;
  m->desempate.sorteadoIdx = -1;
  m->desempate.semente = m->semente;
  m->fase = GR_VOTANDO;
  return 1;
}

int grupo_motor_super_disponivel(const GrupoMotor *m) {
  int i;
  if (!m || m->fase != GR_VOTANDO) return 0;
  for (i = 0; i < m->nPilha; i++) {
    if (m->pilha[i].meuVoto == GR_VOTO_SUPER) return 0;
  }
  return 1;
}

static int todos_membros_prontos(const GrupoMotor *m) {
  int i;
  if (!m || m->nMembros <= 0) return 1;
  for (i = 0; i < m->nMembros; i++) {
    if (m->membros[i].online && !m->membros[i].pronto) return 0;
  }
  return 1;
}

static void recalcular_runners(GrupoMotor *m) {
  int order[GR_MAX_CARTAS];
  int i, j;
  m->nRunners = 0;
  if (!m || m->nPilha <= 0) return;
  for (i = 0; i < m->nPilha; i++) order[i] = i;
  for (i = 0; i < m->nPilha; i++) {
    for (j = i + 1; j < m->nPilha; j++) {
      int a = order[i], b = order[j];
      if (m->pontosCache[b] > m->pontosCache[a] ||
          (m->pontosCache[b] == m->pontosCache[a] && m->apoiosCache[b] > m->apoiosCache[a]) ||
          (m->pontosCache[b] == m->pontosCache[a] && m->apoiosCache[b] == m->apoiosCache[a] && b < a)) {
        order[i] = b;
        order[j] = a;
      }
    }
  }
  for (i = 0; i < m->nPilha && m->nRunners < 2; i++) {
    int idx = order[i];
    if (idx != m->vencedorIdx && m->pontosCache[idx] > 0)
      m->runners[m->nRunners++] = idx;
  }
}

int grupo_motor_fechar_votacao(GrupoMotor *m) {
  int order[GR_MAX_CARTAS];
  int i, j, k;
  if (!m || m->fase != GR_VOTANDO) return 0;
  if (m->nPilha <= 0) {
    m->fase = GR_MATCH;
    m->vencedorIdx = -1;
    m->semMatch = 1;
    m->unanime = 0;
    m->nRunners = 0;
    return 1;
  }

  for (i = 0; i < m->nPilha; i++) {
    int pts = 0, apoios = 0;
    for (k = 0; k < m->nMembros; k++) {
      int v = m->privVotos[k][i];
      if (v == GR_VOTO_SUPER) { pts += 2; apoios++; }
      else if (v == GR_VOTO_TOPO) { pts += 1; apoios++; }
    }
    m->pontosCache[i] = pts;
    m->apoiosCache[i] = apoios;
    order[i] = i;
  }

  for (i = 0; i < m->nPilha; i++) {
    for (j = i + 1; j < m->nPilha; j++) {
      int a = order[i], b = order[j];
      if (m->pontosCache[b] > m->pontosCache[a] ||
          (m->pontosCache[b] == m->pontosCache[a] && m->apoiosCache[b] > m->apoiosCache[a]) ||
          (m->pontosCache[b] == m->pontosCache[a] && m->apoiosCache[b] == m->apoiosCache[a] && b < a)) {
        order[i] = b;
        order[j] = a;
      }
    }
  }

  m->aguardandoColegas = 0;
  if (m->pontosCache[order[0]] <= 0) {
    m->fase = GR_MATCH;
    m->vencedorIdx = -1;
    m->semMatch = 1;
    m->unanime = 0;
    m->nRunners = 0;
    return 1;
  }

  if (m->nPilha >= 2 && m->pontosCache[order[0]] == m->pontosCache[order[1]]) {
    m->fase = GR_DESEMPATE;
    m->vencedorIdx = -1;
    m->semMatch = 0;
    m->unanime = 0;
    m->desempate.idxA = order[0];
    m->desempate.idxB = order[1];
    m->desempate.votosA = m->pontosCache[order[0]];
    m->desempate.votosB = m->pontosCache[order[1]];
    m->desempate.sorteadoIdx = -1;
    m->desempate.semente = m->semente;
    m->desempate.decisaoManual = 0;
    recalcular_runners(m);
    return 1;
  }

  m->fase = GR_MATCH;
  m->vencedorIdx = order[0];
  m->semMatch = 0;
  m->unanime = (m->nMembros > 0 && m->apoiosCache[order[0]] == m->nMembros) ? 1 : 0;
  recalcular_runners(m);
  return 1;
}

int grupo_motor_votar(GrupoMotor *m, int voto) {
  int euIdx;
  if (!m || m->fase != GR_VOTANDO) return 0;
  if (m->cartaAtual < 0 || m->cartaAtual >= m->nPilha) return 0;
  if (voto != GR_VOTO_PASSO && voto != GR_VOTO_TOPO && voto != GR_VOTO_SUPER) return 0;
  if (voto == GR_VOTO_SUPER && !grupo_motor_super_disponivel(m)) return 0;

  euIdx = achar_eu_idx(m);
  if (euIdx < 0) {
    grupo_motor_definir_membro_eu(m, "eu", i18n("Você"), "", i18n("Na TV"));
    euIdx = 0;
  }

  m->pilha[m->cartaAtual].meuVoto = voto;
  m->privVotos[euIdx][m->cartaAtual] = voto;
  m->cartaAtual++;
  m->membros[euIdx].pos = m->cartaAtual;
  m->membros[euIdx].pronto = (m->cartaAtual >= m->nPilha) ? 1 : 0;

  if (m->cartaAtual >= m->nPilha) {
    if (todos_membros_prontos(m)) {
      grupo_motor_fechar_votacao(m);
    } else {
      m->aguardandoColegas = 1;
    }
  }
  return 1;
}

int grupo_motor_voltar_voto(GrupoMotor *m) {
  int euIdx;
  if (!m || m->fase != GR_VOTANDO) return 0;
  euIdx = achar_eu_idx(m);
  if (m->cartaAtual > 0) {
    m->cartaAtual--;
    m->pilha[m->cartaAtual].meuVoto = GR_VOTO_NENHUM;
    if (euIdx >= 0) {
      m->privVotos[euIdx][m->cartaAtual] = GR_VOTO_NENHUM;
      m->membros[euIdx].pos = m->cartaAtual;
      m->membros[euIdx].pronto = 0;
    }
    m->aguardandoColegas = 0;
    return 1;
  }
  m->fase = GR_MONTANDO;
  m->aguardandoColegas = 0;
  return 1;
}

int grupo_motor_registrar_voto_membro(GrupoMotor *m, int membroIdx, int pilhaIdx, int voto) {
  int i, euIdx, respondidas = 0;
  if (!m || m->fase != GR_VOTANDO) return 0;
  if (membroIdx < 0 || membroIdx >= m->nMembros) return 0;
  if (pilhaIdx < 0 || pilhaIdx >= m->nPilha) return 0;
  if (voto != GR_VOTO_PASSO && voto != GR_VOTO_NENHUM &&
      voto != GR_VOTO_TOPO && voto != GR_VOTO_SUPER) return 0;

  /* Garante maximo de 1 super-voto por pessoa por rodada */
  if (voto == GR_VOTO_SUPER) {
    for (i = 0; i < m->nPilha; i++) {
      if (i != pilhaIdx && m->privVotos[membroIdx][i] == GR_VOTO_SUPER)
        return 0;
    }
  }

  m->privVotos[membroIdx][pilhaIdx] = voto;
  euIdx = achar_eu_idx(m);
  if (membroIdx == euIdx)
    m->pilha[pilhaIdx].meuVoto = voto;

  for (i = 0; i < m->nPilha; i++) {
    if (m->privVotos[membroIdx][i] != GR_VOTO_NENHUM) respondidas++;
  }
  m->membros[membroIdx].pos = respondidas;
  m->membros[membroIdx].pronto = (respondidas >= m->nPilha) ? 1 : 0;

  if (todos_membros_prontos(m)) {
    grupo_motor_fechar_votacao(m);
  }
  return 1;
}

int grupo_motor_votos_revelados(const GrupoMotor *m) {
  if (!m) return 0;
  return m->fase == GR_MATCH || m->fase == GR_DESEMPATE;
}

int grupo_motor_pontos_carta(const GrupoMotor *m, int pilhaIdx) {
  if (!m || !grupo_motor_votos_revelados(m)) return -1;
  if (pilhaIdx < 0 || pilhaIdx >= m->nPilha) return -1;
  return m->pontosCache[pilhaIdx];
}

int grupo_motor_voto_membro_visivel(const GrupoMotor *m, int membroIdx, int pilhaIdx) {
  int euIdx;
  if (!m || membroIdx < 0 || membroIdx >= m->nMembros) return 0;
  if (pilhaIdx < 0 || pilhaIdx >= m->nPilha) return 0;
  euIdx = achar_eu_idx(m);
  if (membroIdx != euIdx && !grupo_motor_votos_revelados(m)) return 0;
  return m->privVotos[membroIdx][pilhaIdx];
}

int grupo_motor_desempate_escolher(GrupoMotor *m, int contIdx) {
  int escolhido;
  if (!m || m->fase != GR_DESEMPATE) return 0;
  if (contIdx == 0) escolhido = m->desempate.idxA;
  else if (contIdx == 1) escolhido = m->desempate.idxB;
  else return 0;
  if (escolhido < 0 || escolhido >= m->nPilha) return 0;

  m->desempate.decisaoManual = 1;
  m->desempate.sorteadoIdx = escolhido;
  m->vencedorIdx = escolhido;
  m->semMatch = 0;
  m->unanime = (m->nMembros > 0 && m->apoiosCache[escolhido] == m->nMembros) ? 1 : 0;
  m->fase = GR_MATCH;
  recalcular_runners(m);
  return 1;
}

int grupo_motor_sortear_desempate(GrupoMotor *m, uint32_t sementeExtra) {
  uint32_t h;
  int escolhido;
  if (!m) return 0;
  /* Ja sorteado / travado: nunca alterna nem re-sorteia */
  if (m->desempate.sorteadoIdx >= 0) {
    if (m->fase == GR_DESEMPATE) {
      m->vencedorIdx = m->desempate.sorteadoIdx;
      m->fase = GR_MATCH;
      recalcular_runners(m);
    }
    return 1;
  }
  if (m->fase != GR_DESEMPATE) return 0;
  if (m->desempate.idxA < 0 || m->desempate.idxA >= m->nPilha ||
      m->desempate.idxB < 0 || m->desempate.idxB >= m->nPilha) return 0;

  h = 2166136261u ^ m->semente ^ sementeExtra;
  h = fnv_str(h, m->codigo);
  h = fnv_str(h, m->pilha[m->desempate.idxA].imdb);
  h = fnv_str(h, m->pilha[m->desempate.idxB].imdb);
  h ^= (uint32_t)m->desempate.idxA * 2654435761u;
  h ^= (uint32_t)m->desempate.idxB * 2246822519u;
  h = misturar32(h);

  escolhido = ((h >> 15) & 1u) ? m->desempate.idxB : m->desempate.idxA;
  m->desempate.semente = h;
  m->desempate.decisaoManual = 0;
  m->desempate.sorteadoIdx = escolhido;
  m->vencedorIdx = escolhido;
  m->semMatch = 0;
  m->unanime = (m->nMembros > 0 && m->apoiosCache[escolhido] == m->nMembros) ? 1 : 0;
  m->fase = GR_MATCH;
  recalcular_runners(m);
  return 1;
}

int grupo_motor_promover(GrupoMotor *m, int pilhaIdx) {
  if (!m || m->fase != GR_MATCH) return 0;
  if (pilhaIdx < 0 || pilhaIdx >= m->nPilha) return 0;
  if (m->pontosCache[pilhaIdx] <= 0) return 0;
  m->vencedorIdx = pilhaIdx;
  m->semMatch = 0;
  m->unanime = (m->nMembros > 0 && m->apoiosCache[pilhaIdx] == m->nMembros) ? 1 : 0;
  recalcular_runners(m);
  return 1;
}

void grupo_motor_nova_rodada(GrupoMotor *m) {
  int i;
  if (!m) return;
  m->fase = GR_MONTANDO;
  reconstruir_pilha(m);
  for (i = 0; i < m->nMembros; i++) {
    m->membros[i].pos = 0;
    m->membros[i].pronto = 0;
  }
}

int grupo_motor_pedir_assistir(GrupoMotor *m) {
  const GrupoCarta *w;
  if (!m || m->fase != GR_MATCH) return 0;
  if (m->vencedorIdx < 0 || m->vencedorIdx >= m->nPilha) return 0;
  w = &m->pilha[m->vencedorIdx];
  if (!w->imdb[0] || !w->titulo[0]) return 0;
  m->pediuAssistir = 1;
  copiar_str(m->assistirImdb, sizeof m->assistirImdb, w->imdb);
  copiar_str(m->assistirTitulo, sizeof m->assistirTitulo, w->titulo);
  return 1;
}

int grupo_motor_consumir_assistir(GrupoMotor *m, char *imdbOut, size_t nImdb,
                                  char *tituloOut, size_t nTit) {
  if (!m || !m->pediuAssistir) return 0;
  m->pediuAssistir = 0;
  if (imdbOut && nImdb > 0) copiar_str(imdbOut, nImdb, m->assistirImdb);
  if (tituloOut && nTit > 0) copiar_str(tituloOut, nTit, m->assistirTitulo);
  m->assistirImdb[0] = '\0';
  m->assistirTitulo[0] = '\0';
  return 1;
}

/* --- Serializacao / Parse JSON (puro) --- */

static const char *fase_para_str(GrupoFase f) {
  switch (f) {
    case GR_VOTANDO:   return "votando";
    case GR_MATCH:     return "match";
    case GR_DESEMPATE: return "desempate";
    default:           return "montando";
  }
}

static GrupoFase str_para_fase(const char *s, GrupoFase atual) {
  if (!s || !s[0]) return atual;
  if (strcmp(s, "montando") == 0) return GR_MONTANDO;
  if (strcmp(s, "votando") == 0) return GR_VOTANDO;
  if (strcmp(s, "match") == 0) return GR_MATCH;
  if (strcmp(s, "desempate") == 0) return GR_DESEMPATE;
  return atual;
}

static void escrever_carta_jsw(Jsw *w, const GrupoCarta *c) {
  jsw_obj_ini(w);
  jsw_cs(w, "imdb", c->imdb);
  jsw_cs(w, "titulo", c->titulo);
  jsw_ci(w, "ano", c->ano);
  jsw_cs(w, "durLabel", c->durLabel);
  jsw_cs(w, "generos", c->generos);
  jsw_cs(w, "poster", c->poster);
  jsw_cs(w, "motivo", c->motivo);
  jsw_cs(w, "notaStr", c->notaStr);
  jsw_cs(w, "tipo", c->tipo == GR_TIPO_SERIES ? "series" : "movie");
  jsw_ci(w, "durMin", c->durMin);
  jsw_ci(w, "climas", (long long)c->climas);
  jsw_obj_fim(w);
}

int grupo_motor_gerar_criar_json(const GrupoMotor *m, char *dst, size_t n) {
  Jsw w;
  const char *txt;
  int i;
  if (!m || !dst || n == 0) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_chave(&w, "filtro");
  jsw_obj_ini(&w);
  jsw_ci(&w, "tipo", m->filtro.tipo);
  jsw_ci(&w, "dur", m->filtro.dur);
  jsw_ci(&w, "climas", (long long)m->filtro.climas);
  jsw_obj_fim(&w);
  jsw_chave(&w, "pilha");
  jsw_arr_ini(&w);
  for (i = 0; i < m->nPilha; i++)
    escrever_carta_jsw(&w, &m->pilha[i]);
  jsw_arr_fim(&w);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) { jsw_livre(&w); return 0; }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  return 1;
}

int grupo_motor_gerar_voto_json(const GrupoMotor *m, int pilhaIdx, int voto, char *dst, size_t n) {
  Jsw w;
  const char *txt;
  if (!m || !dst || n == 0) return 0;
  if (pilhaIdx < 0 || pilhaIdx >= m->nPilha) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "voto");
  jsw_cs(&w, "imdb", m->pilha[pilhaIdx].imdb);
  jsw_ci(&w, "idx", pilhaIdx);
  jsw_ci(&w, "voto", voto);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) { jsw_livre(&w); return 0; }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  return 1;
}

int grupo_motor_gerar_sugerir_json(const GrupoCarta *c, char *dst, size_t n) {
  Jsw w;
  const char *txt;
  if (!c || !dst || n == 0) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "sugerir");
  jsw_chave(&w, "carta");
  escrever_carta_jsw(&w, c);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) { jsw_livre(&w); return 0; }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  return 1;
}

int grupo_motor_gerar_desempate_json(const GrupoMotor *m, int opEscolher, int idx, char *dst, size_t n) {
  Jsw w;
  const char *txt;
  if (!m || !dst || n == 0) return 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "t", "desempate");
  jsw_cs(&w, "op", opEscolher ? "escolher" : "sortear");
  if (idx >= 0 && idx < m->nPilha) {
    jsw_cs(&w, "imdb", m->pilha[idx].imdb);
    jsw_ci(&w, "idx", idx);
  }
  jsw_ci(&w, "semente", (long long)m->desempate.semente);
  jsw_obj_fim(&w);
  txt = jsw_texto_final(&w);
  if (!txt || strlen(txt) >= n) { jsw_livre(&w); return 0; }
  copiar_str(dst, n, txt);
  jsw_livre(&w);
  return 1;
}

static void montar_ws_url_grupo(const char *wsBase, const char *webBase, const char *bilhete,
                                char *dst, size_t n) {
  char base[256] = {0};
  const char *sep;
  if (!dst || n == 0) return;
  dst[0] = '\0';

  if (wsBase && wsBase[0]) {
    copiar_str(base, sizeof base, wsBase);
  } else if (webBase && webBase[0]) {
    if (strncmp(webBase, "https://", 8) == 0)
      snprintf(base, sizeof base, "wss://%s", webBase + 8);
    else if (strncmp(webBase, "http://", 7) == 0)
      snprintf(base, sizeof base, "ws://%s", webBase + 7);
    else
      copiar_str(base, sizeof base, webBase);
  } else if (JUNTOS_URL[0]) {
    if (strncmp(JUNTOS_URL, "https://", 8) == 0)
      snprintf(base, sizeof base, "wss://%s", &JUNTOS_URL[8]);
    else if (strncmp(JUNTOS_URL, "http://", 7) == 0)
      snprintf(base, sizeof base, "ws://%s", &JUNTOS_URL[7]);
    else
      copiar_str(base, sizeof base, JUNTOS_URL);
  }
  if (!base[0]) return;

  {
    size_t len = strlen(base);
    while (len > 0 && base[len - 1] == '/') base[--len] = '\0';
    if (len >= 2 && strcmp(base + len - 2, "/g") == 0) base[len - 2] = '\0';
  }
  if (!strstr(base, "/grupo/ws")) {
    size_t len = strlen(base);
    snprintf(base + len, sizeof base - len, "/grupo/ws");
  }
  sep = strchr(base, '?') ? "&" : "?";
  if (bilhete && bilhete[0]) snprintf(dst, n, "%s%sb=%s", base, sep, bilhete);
  else copiar_str(dst, n, base);
}

int grupo_motor_receber_post_json(GrupoMotor *m, const char *json, size_t len,
                                  char *wsUrlOut, size_t nWs, char *bilheteOut, size_t nBilhete) {
  const char *ini, *fim;
  char id[GR_ID_MAX] = {0}, cod[GR_CODIGO_MAX] = {0};
  char ws[256] = {0}, web[192] = {0}, bil[1600] = {0};
  if (wsUrlOut && nWs) wsUrlOut[0] = '\0';
  if (bilheteOut && nBilhete) bilheteOut[0] = '\0';
  if (!m || !json || len == 0) return 0;

  ini = strchr(json, '{');
  if (!ini || (size_t)(ini - json) >= len) return 0;
  fim = js_fim(ini);
  if (!fim) return 0;

  js_texto_raiz_em(ini, fim, "id", id, sizeof id);
  if (!id[0]) js_texto_raiz_em(ini, fim, "grupoId", id, sizeof id);
  js_texto_raiz_em(ini, fim, "codigo", cod, sizeof cod);
  js_texto_raiz_em(ini, fim, "ws", ws, sizeof ws);
  js_texto_raiz_em(ini, fim, "web", web, sizeof web);
  js_texto_raiz_em(ini, fim, "bilhete", bil, sizeof bil);

  if (!cod[0] && !id[0]) return 0;
  if (id[0]) copiar_str(m->grupoId, sizeof m->grupoId, id);
  if (web[0]) copiar_str(m->webBase, sizeof m->webBase, web);
  if (cod[0]) grupo_motor_definir_codigo(m, cod);
  else grupo_motor_qr_url_de(m->webBase, m->codigo, m->qrUrl, sizeof m->qrUrl);
  m->offlineFallback = 0;

  if (bilheteOut && nBilhete) copiar_str(bilheteOut, nBilhete, bil);
  if (wsUrlOut && nWs) montar_ws_url_grupo(ws, m->webBase, bil, wsUrlOut, nWs);
  return 1;
}

static void ler_carta_json(const char *ini, const char *fim, GrupoCarta *c) {
  char tp[16] = {0};
  memset(c, 0, sizeof *c);
  js_texto_raiz_em(ini, fim, "imdb", c->imdb, sizeof c->imdb);
  js_texto_raiz_em(ini, fim, "titulo", c->titulo, sizeof c->titulo);
  c->ano = js_int(ini, fim, "ano", 0.0);
  js_texto_raiz_em(ini, fim, "durLabel", c->durLabel, sizeof c->durLabel);
  js_texto_raiz_em(ini, fim, "generos", c->generos, sizeof c->generos);
  js_texto_raiz_em(ini, fim, "poster", c->poster, sizeof c->poster);
  js_texto_raiz_em(ini, fim, "backdrop", c->backdrop, sizeof c->backdrop);
  js_texto_raiz_em(ini, fim, "pitch", c->pitch, sizeof c->pitch);
  js_texto_raiz_em(ini, fim, "motivo", c->motivo, sizeof c->motivo);
  js_texto_raiz_em(ini, fim, "notaStr", c->notaStr, sizeof c->notaStr);
  js_texto_raiz_em(ini, fim, "tipo", tp, sizeof tp);
  c->tipo = (strcmp(tp, "series") == 0 || strcmp(tp, "show") == 0)
            ? GR_TIPO_SERIES : GR_TIPO_FILMES;
  c->durMin = js_int(ini, fim, "durMin", c->tipo == GR_TIPO_SERIES ? 180.0 : 110.0);
  c->climas = (unsigned)js_num(ini, fim, "climas", (double)GR_CLIMA_PENSAR);
}

int grupo_motor_receber_ws(GrupoMotor *m, const char *json, size_t len) {
  const char *ini, *fim;
  char tipo[32] = {0};
  if (!m || !json || len == 0) return 0;

  ini = strchr(json, '{');
  if (!ini || (size_t)(ini - json) >= len) return 0;
  fim = js_fim(ini);
  if (!fim) return 0;
  if (!js_texto_raiz_em(ini, fim, "t", tipo, sizeof tipo)) return 0;

  if (strcmp(tipo, "membro") == 0 || strcmp(tipo, "membro_entrou") == 0) {
    char id[96] = {0}, nome[64] = {0}, disp[32] = {0}, av[256] = {0};
    int idx;
    js_texto_raiz_em(ini, fim, "id", id, sizeof id);
    if (!id[0]) js_texto_raiz_em(ini, fim, "celId", id, sizeof id);
    if (!id[0]) return 0;
    js_texto_raiz_em(ini, fim, "nome", nome, sizeof nome);
    js_texto_raiz_em(ini, fim, "dispositivo", disp, sizeof disp);
    js_texto_raiz_em(ini, fim, "avatar", av, sizeof av);
    idx = grupo_motor_adicionar_membro(m, id, nome, av, disp[0] ? disp : i18n("No celular"),
                                       js_num(ini, fim, "on", 1.0) ? 1 : 0);
    if (idx >= 0) {
      if (js_tem(ini, fim, "pos")) m->membros[idx].pos = js_int(ini, fim, "pos", 0.0);
      if (js_tem(ini, fim, "pronto")) m->membros[idx].pronto = js_num(ini, fim, "pronto", 0.0) ? 1 : 0;
    }
    return idx >= 0;
  }

  if (strcmp(tipo, "progresso") == 0) {
    char id[96] = {0};
    int idx;
    js_texto_raiz_em(ini, fim, "id", id, sizeof id);
    idx = achar_membro_por_id(m, id);
    if (idx < 0) return 0;
    if (js_tem(ini, fim, "pos")) m->membros[idx].pos = js_int(ini, fim, "pos", 0.0);
    if (js_tem(ini, fim, "pronto")) m->membros[idx].pronto = js_num(ini, fim, "pronto", 0.0) ? 1 : 0;
    return 1;
  }

  if (strcmp(tipo, "voto") == 0) {
    char id[96] = {0}, imdb[GR_IMDB_MAX] = {0};
    int mIdx, cIdx, v;
    js_texto_raiz_em(ini, fim, "id", id, sizeof id);
    if (!id[0]) js_texto_raiz_em(ini, fim, "membroId", id, sizeof id);
    mIdx = achar_membro_por_id(m, id);
    if (mIdx < 0) return 0;
    js_texto_raiz_em(ini, fim, "imdb", imdb, sizeof imdb);
    cIdx = imdb[0] ? achar_carta_por_imdb(m->pilha, m->nPilha, imdb)
                   : js_int(ini, fim, "idx", -1.0);
    v = js_int(ini, fim, "voto", 0.0);
    return grupo_motor_registrar_voto_membro(m, mIdx, cIdx, v);
  }

  if (strcmp(tipo, "sugerir") == 0) {
    const char *sub = js_tem(ini, fim, "carta") ? strstr(ini, "\"carta\"") : ini;
    const char *cIni = sub ? strchr(sub, '{') : ini;
    const char *cFim = cIni ? js_fim(cIni) : fim;
    GrupoCarta c;
    if (!cIni || !cFim || cFim > fim) return 0;
    ler_carta_json(cIni, cFim, &c);
    return grupo_motor_adicionar_carta(m, &c);
  }

  if (strcmp(tipo, "fechar") == 0 || strcmp(tipo, "resultado") == 0) {
    const char *arr = js_array(ini, fim, "votos");
    char sortImdb[GR_IMDB_MAX] = {0};
    if (arr) {
      const char *el = arr;
      while (el) {
        const char *ef = js_fim(el);
        char mid[96] = {0}, imdb[GR_IMDB_MAX] = {0};
        int mIdx, cIdx, v;
        if (!ef) break;
        js_texto_raiz_em(el, ef, "id", mid, sizeof mid);
        js_texto_raiz_em(el, ef, "imdb", imdb, sizeof imdb);
        mIdx = achar_membro_por_id(m, mid);
        cIdx = imdb[0] ? achar_carta_por_imdb(m->pilha, m->nPilha, imdb)
                       : js_int(el, ef, "idx", -1.0);
        v = js_int(el, ef, "voto", 0.0);
        if (mIdx >= 0 && cIdx >= 0 && m->fase == GR_VOTANDO)
          grupo_motor_registrar_voto_membro(m, mIdx, cIdx, v);
        el = js_prox(ef);
      }
    }
    if (m->fase == GR_VOTANDO) grupo_motor_fechar_votacao(m);
    js_texto_raiz_em(ini, fim, "sorteado", sortImdb, sizeof sortImdb);
    if (!sortImdb[0]) js_texto_raiz_em(ini, fim, "vencedor", sortImdb, sizeof sortImdb);
    if (sortImdb[0]) {
      int wIdx = achar_carta_por_imdb(m->pilha, m->nPilha, sortImdb);
      if (wIdx >= 0) {
        m->desempate.sorteadoIdx = wIdx;
        m->vencedorIdx = wIdx;
        m->fase = GR_MATCH;
        recalcular_runners(m);
      }
    }
    return 1;
  }

  if (strcmp(tipo, "desempate") == 0) {
    char sortImdb[GR_IMDB_MAX] = {0};
    js_texto_raiz_em(ini, fim, "sorteado", sortImdb, sizeof sortImdb);
    if (sortImdb[0] && m->desempate.sorteadoIdx < 0) {
      int wIdx = achar_carta_por_imdb(m->pilha, m->nPilha, sortImdb);
      if (wIdx >= 0 && (wIdx == m->desempate.idxA || wIdx == m->desempate.idxB)) {
        m->desempate.sorteadoIdx = wIdx;
        m->vencedorIdx = wIdx;
        m->fase = GR_MATCH;
        recalcular_runners(m);
        return 1;
      }
    }
    return 0;
  }

  if (strcmp(tipo, "estado") == 0) {
    char cod[GR_CODIGO_MAX] = {0}, fs[24] = {0};
    const char *mArr;
    js_texto_raiz_em(ini, fim, "codigo", cod, sizeof cod);
    if (cod[0]) grupo_motor_definir_codigo(m, cod);
    mArr = js_array(ini, fim, "membros");
    if (mArr) {
      const char *el = mArr;
      while (el) {
        const char *ef = js_fim(el);
        char id[96] = {0}, nome[64] = {0}, disp[32] = {0}, av[256] = {0};
        int idx;
        if (!ef) break;
        js_texto_raiz_em(el, ef, "id", id, sizeof id);
        js_texto_raiz_em(el, ef, "nome", nome, sizeof nome);
        js_texto_raiz_em(el, ef, "dispositivo", disp, sizeof disp);
        js_texto_raiz_em(el, ef, "avatar", av, sizeof av);
        if (id[0]) {
          idx = grupo_motor_adicionar_membro(m, id, nome, av, disp,
                                             js_num(el, ef, "on", 1.0) ? 1 : 0);
          if (idx >= 0) {
            m->membros[idx].pos = js_int(el, ef, "pos", (double)m->membros[idx].pos);
            m->membros[idx].pronto = js_num(el, ef, "pronto", (double)m->membros[idx].pronto) ? 1 : 0;
          }
        }
        el = js_prox(ef);
      }
    }
    js_texto_raiz_em(ini, fim, "fase", fs, sizeof fs);
    if (fs[0]) {
      GrupoFase nf = str_para_fase(fs, m->fase);
      if (nf == GR_VOTANDO && m->fase == GR_MONTANDO) grupo_motor_abrir_votacao(m);
      else if ((nf == GR_MATCH || nf == GR_DESEMPATE) && m->fase == GR_VOTANDO)
        grupo_motor_fechar_votacao(m);
    }
    return 1;
  }

  (void)fase_para_str;
  return 0;
}

#ifndef GRUPO_MOTOR_PURO

/* --- Cliente conectado (/v1/grupo + /grupo/ws) e catalogo real --- */

typedef struct {
  uint64_t geracao;
  char  url[384];
  char  corpo[8192];
  char  auth[NV_AUT_TAM];
  char  via[64];
  char  perfilHdr[32];
} GrHttpReq;

typedef struct {
  uint64_t geracao;
  int   status;
  char *corpo;
  size_t nCorpo;
} GrHttpResp;

static struct {
  int             iniciado;
  pthread_mutex_t mtx;
  pthread_cond_t  cond;
  pthread_t       fio;
  int             fioAtivo;
  int             sair;

  GrupoMotor      motor;
  DiscordWs      *ws;
  char            wsUrl[384];
  char            wsOut[GR_WS_OUT_CAP][1024];
  int             wsOutN;

  /* Um POST por abertura. Todos os acessos pelo fio passam pelo mutex. */
  uint64_t        geracao;
  uint64_t        sessaoPerfil;
  int             fechada;
  GrHttpReq       req;
  GrHttpResp      resp;
} C;

static int parse_ano_meta(const char *meta) {
  const char *p = meta;
  if (!p) return 0;
  while (*p) {
    if (isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1]) &&
        isdigit((unsigned char)p[2]) && isdigit((unsigned char)p[3]) &&
        !isdigit((unsigned char)p[4])) {
      int y = (p[0] - '0') * 1000 + (p[1] - '0') * 100 + (p[2] - '0') * 10 + (p[3] - '0');
      if (y >= 1900 && y <= 2100) return y;
    }
    p++;
  }
  return 0;
}

static int parse_dur_min_meta(const char *meta, int isSeries) {
  const char *p = meta;
  int h = 0, min = 0;
  if (!p) return isSeries ? 180 : 110;
  while (*p) {
    if (isdigit((unsigned char)*p)) {
      int val = (int)strtol(p, (char **)&p, 10);
      while (*p == ' ') p++;
      if (*p == 'h' || *p == 'H') {
        h = val;
        p++;
        while (*p == ' ') p++;
        if (isdigit((unsigned char)*p))
          min = (int)strtol(p, (char **)&p, 10);
        return h * 60 + min;
      }
      if (strncmp(p, "min", 3) == 0) {
        return val;
      }
      if (contem_ci(p, "temp") || contem_ci(p, "season")) {
        return val > 1 ? val * 240 : 180;
      }
    } else {
      p++;
    }
  }
  return isSeries ? 180 : 110;
}

static unsigned inferir_climas_genero(const char *genero) {
  unsigned mask = GR_CLIMA_QUALQUER;
  if (!genero || !genero[0]) return GR_CLIMA_PENSAR;
  if (contem_ci(genero, "Sci-Fi") || contem_ci(genero, "Fic") ||
      contem_ci(genero, "Mystery") || contem_ci(genero, "Mist") ||
      contem_ci(genero, "Drama") || contem_ci(genero, "Doc"))
    mask |= GR_CLIMA_PENSAR;
  if (contem_ci(genero, "Action") || contem_ci(genero, "Fantasy") ||
      contem_ci(genero, "Fantasia") || contem_ci(genero, "Adventure") ||
      contem_ci(genero, "Avent") || contem_ci(genero, "War"))
    mask |= GR_CLIMA_EPICO;
  if (contem_ci(genero, "Thriller") || contem_ci(genero, "Suspense") ||
      contem_ci(genero, "Crime") || contem_ci(genero, "Horror") ||
      contem_ci(genero, "Terror"))
    mask |= GR_CLIMA_TENSO;
  if (contem_ci(genero, "Comedy") || contem_ci(genero, "Com") ||
      contem_ci(genero, "Anim") || contem_ci(genero, "Family") ||
      contem_ci(genero, "Romance"))
    mask |= GR_CLIMA_LEVE;
  return mask ? mask : GR_CLIMA_PENSAR;
}

static void limpar_generos_cat(const char *src, char *dst, size_t n) {
  const char *p = src;
  const char *sep;
  if (!dst || n == 0) return;
  dst[0] = '\0';
  if (!p || !p[0]) return;
  sep = strstr(p, "\xc2\xb7");
  if (sep && (contem_ci(p, "Filme") || contem_ci(p, "Programa") ||
              contem_ci(p, "Movie") || contem_ci(p, "Series"))) {
    p = sep + 2;
    while (*p == ' ') p++;
  }
  copiar_str(dst, n, p);
}

static void carta_de_cat_item(const CatItem *ci, GrupoCarta *out, int extra) {
  int isSeries;
  memset(out, 0, sizeof *out);
  copiar_str(out->imdb, sizeof out->imdb, ci->imdb);
  copiar_str(out->titulo, sizeof out->titulo, ci->titulo);
  isSeries = (strcmp(ci->tipo, "series") == 0 || strcmp(ci->tipo, "show") == 0);
  out->tipo = isSeries ? GR_TIPO_SERIES : GR_TIPO_FILMES;
  out->ano = parse_ano_meta(ci->meta);
  out->durMin = parse_dur_min_meta(ci->meta, isSeries);
  if (isSeries) {
    if (ci->nTemporadas > 0)
      snprintf(out->durLabel, sizeof out->durLabel,
               ci->nTemporadas == 1 ? i18n("%d temp.") : i18n("%d temps."), ci->nTemporadas);
    else if (out->durMin > 0 && out->durMin < 120)
      snprintf(out->durLabel, sizeof out->durLabel, "%d min", out->durMin);
    else
      copiar_str(out->durLabel, sizeof out->durLabel, i18n("Série"));
  } else {
    if (out->durMin >= 60)
      snprintf(out->durLabel, sizeof out->durLabel, "%dh%02d", out->durMin / 60, out->durMin % 60);
    else
      snprintf(out->durLabel, sizeof out->durLabel, "%d min", out->durMin);
  }
  limpar_generos_cat(ci->genero, out->generos, sizeof out->generos);
  copiar_str(out->poster, sizeof out->poster, ci->poster);
  copiar_str(out->backdrop, sizeof out->backdrop, ci->backdrop);
  copiar_str(out->pitch, sizeof out->pitch, ci->sinopse);
  out->climas = inferir_climas_genero(ci->genero);
  out->extra = extra ? 1 : 0;
  if (ci->nota > 0)
    snprintf(out->notaStr, sizeof out->notaStr, "%d,%d ★", ci->nota / 10, ci->nota % 10);
  if (extra) {
    copiar_str(out->motivo, sizeof out->motivo, i18n("Sugestão extra da noite"));
  } else if (ci->socialNome[0]) {
    snprintf(out->motivo, sizeof out->motivo, i18n("Favorito de %s"), ci->socialNome);
  } else if (ci->naLista) {
    copiar_str(out->motivo, sizeof out->motivo, i18n("Na sua lista"));
  } else if (ci->nota >= 80) {
    copiar_str(out->motivo, sizeof out->motivo, i18n("Bem avaliado"));
  } else {
    copiar_str(out->motivo, sizeof out->motivo, i18n("Do seu catálogo"));
  }
}

static void semear_reserva_offline(GrupoMotor *m) {
  static const struct {
    const char *imdb, *tit, *dur, *gen, *nota, *pitch, *motivo;
    int ano, tipo, durMin;
    unsigned climas;
  } BASE[8] = {
    { "tt2543164", "A Chegada", "1h56", "Ficção / Drama", "8,0 ★",
      "Uma linguista tenta decifrar a linguagem de visitantes para evitar um conflito global.",
      "Bem avaliado", 2016, GR_TIPO_FILMES, 116, GR_CLIMA_PENSAR },
    { "tt15239678", "Duna: Parte Dois", "2h46", "Ficção / Drama", "8,5 ★",
      "Paul Atreides se une aos Fremen em uma jornada decisiva pelo futuro de Arrakis.",
      "Do seu catálogo", 2024, GR_TIPO_FILMES, 166, GR_CLIMA_EPICO },
    { "tt1856101", "Blade Runner 2049", "2h44", "Ficção / Suspense", "8,0 ★",
      "Um novo blade runner descobre um segredo enterrado há décadas que ameaça a sociedade.",
      "Na sua lista", 2017, GR_TIPO_FILMES, 164, GR_CLIMA_PENSAR | GR_CLIMA_TENSO },
    { "tt11280740", "Ruptura", "2 temps.", "Suspense / Ficção", "8,7 ★",
      "Funcionários passam por um procedimento que separa memórias do trabalho e da vida pessoal.",
      "Bem avaliado", 2022, GR_TIPO_SERIES, 240, GR_CLIMA_PENSAR | GR_CLIMA_TENSO },
    { "tt3397884", "Sicario", "2h01", "Suspense / Drama", "7,6 ★",
      "Uma agente do FBI entra em uma força-tarefa na fronteira onde as regras deixam de valer.",
      "Do seu catálogo", 2015, GR_TIPO_FILMES, 121, GR_CLIMA_TENSO },
    { "tt0816692", "Interestelar", "2h49", "Ficção / Drama", "8,7 ★",
      "Exploradores atravessam um buraco de minhoca em busca de um novo lar para a humanidade.",
      "Sugestão extra da noite", 2014, GR_TIPO_FILMES, 169, GR_CLIMA_EPICO | GR_CLIMA_PENSAR },
    { "tt0482571", "O Grande Truque", "2h10", "Suspense / Drama", "8,5 ★",
      "Dois ilusionistas rivais travam uma disputa obsessiva pela apresentação perfeita.",
      "Sugestão extra da noite", 2006, GR_TIPO_FILMES, 130, GR_CLIMA_TENSO | GR_CLIMA_PENSAR },
    { "tt27995114", "Black Doves", "6 ep.", "Suspense", "7,2 ★",
      "Uma espiã infiltrada investiga o assassinato do homem que amava em plena Londres.",
      "Sugestão extra da noite", 2024, GR_TIPO_SERIES, 240, GR_CLIMA_TENSO }
  };
  int i;
  for (i = 0; i < 8; i++) {
    GrupoCarta c;
    memset(&c, 0, sizeof c);
    copiar_str(c.imdb, sizeof c.imdb, BASE[i].imdb);
    copiar_str(c.titulo, sizeof c.titulo, i18n(BASE[i].tit));
    c.ano = BASE[i].ano;
    if (!strcmp(BASE[i].dur, "2 temps."))
      snprintf(c.durLabel, sizeof c.durLabel, i18n("%d temps."), 2);
    else if (!strcmp(BASE[i].dur, "6 ep."))
      snprintf(c.durLabel, sizeof c.durLabel, i18n("%d episódios"), 6);
    else
      copiar_str(c.durLabel, sizeof c.durLabel, BASE[i].dur);
    if (!strcmp(BASE[i].gen, "Suspense / Drama"))
      snprintf(c.generos, sizeof c.generos, "%s / %s", i18n("Suspense"), i18n("Drama"));
    else
      copiar_str(c.generos, sizeof c.generos, i18n(BASE[i].gen));
    copiar_str(c.notaStr, sizeof c.notaStr, BASE[i].nota);
    copiar_str(c.pitch, sizeof c.pitch, i18n(BASE[i].pitch));
    copiar_str(c.motivo, sizeof c.motivo, i18n(BASE[i].motivo));
    c.tipo = BASE[i].tipo;
    c.durMin = BASE[i].durMin;
    c.climas = BASE[i].climas;
    if (i < 5) grupo_motor_adicionar_pool(m, &c);
    else grupo_motor_adicionar_sugestao(m, &c);
  }
}

static void semear_do_catalogo(GrupoMotor *m) {
  int i, n = cat_n();
  int inf = perfil_infantil_ativo();
  int adicionadosPool = 0;
  for (i = 0; i < n && (adicionadosPool < 5 || m->nSugestoes < 8); i++) {
    const CatItem *ci = cat_item(i);
    GrupoCarta c;
    if (!ci || !ci->titulo[0] || strncmp(ci->imdb, "tt", 2) != 0) continue;
    if (inf && ci->classificacao[0] && !perfil_infantil_classif_ok(ci->classificacao)) continue;
    carta_de_cat_item(ci, &c, adicionadosPool >= 5);
    if (adicionadosPool < 5) {
      if (grupo_motor_adicionar_pool(m, &c)) adicionadosPool++;
    } else {
      grupo_motor_adicionar_sugestao(m, &c);
    }
  }
  if (m->nPool == 0) semear_reserva_offline(m);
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

static int preencher_auth_req(GrHttpReq *r) {
  char tok[3000] = {0};
  if (sessao_logada() && sessao_token_copiar(tok, sizeof tok) && tok[0]) {
    snprintf(r->auth, sizeof r->auth, "Authorization: Bearer %s", tok);
    snprintf(r->via, sizeof r->via, "%s", "X-Nuvio-Auth: nuvio");
    return 1;
  }
  if (recomenda_ativo()) {
    const char *cab[5] = { NULL, NULL, NULL, NULL, NULL };
    char aut[NV_AUT_TAM] = {0}, via[64] = {0}, pf[32] = {0};
    if (recomenda_cabecalhos(cab, aut, sizeof aut, via, sizeof via, pf, sizeof pf)) {
      copiar_str(r->auth, sizeof r->auth, aut);
      copiar_str(r->via, sizeof r->via, via);
      copiar_str(r->perfilHdr, sizeof r->perfilHdr, pf);
      return r->auth[0] != '\0';
    }
  }
  return 0;
}

/* A UI troca a geracao a cada abertura/fechamento. No fio consultar
 * somente sob C.mtx. A geracao do perfil e atomica, inclusive durante I/O. */
static int sessao_ativa(void) {
  return C.iniciado && !C.fechada && perfis_sessao_atual(C.sessaoPerfil);
}

static int pedido_valido(const GrHttpReq *req) {
  return !C.sair && req->geracao == C.geracao && sessao_ativa();
}

static int pedido_cancelado(void *ctx) {
  int cancelar;
  pthread_mutex_lock(&C.mtx);
  cancelar = !pedido_valido(ctx);
  pthread_mutex_unlock(&C.mtx);
  return cancelar;
}

static void *grupo_worker(void *arg) {
  (void)arg;
  for (;;) {
    GrHttpReq req;
    pthread_mutex_lock(&C.mtx);
    while (!C.sair && !C.req.url[0])
      pthread_cond_wait(&C.cond, &C.mtx);
    if (C.sair) {
      pthread_mutex_unlock(&C.mtx);
      break;
    }
    req = C.req;
    C.req.url[0] = '\0';
    pthread_mutex_unlock(&C.mtx);

    /* A renovacao de token pode fazer rede. Nunca na UI nem sob C.mtx. */
    if (pedido_cancelado(&req) || !preencher_auth_req(&req) || pedido_cancelado(&req))
      continue;
    {
      GrHttpResp resp = { .geracao = req.geracao };
      const char *cab[6];
      int nc = 0;
      if (req.auth[0]) cab[nc++] = req.auth;
      if (req.via[0]) cab[nc++] = req.via;
      if (req.perfilHdr[0]) cab[nc++] = req.perfilHdr;
      cab[nc++] = "Content-Type: application/json";
      cab[nc] = NULL;

#ifdef __EMSCRIPTEN__
      resp.corpo = rede_postar_st(req.url, 12, cab, req.corpo, &resp.status);
      if (resp.corpo) resp.nCorpo = strlen(resp.corpo);
#else
      {
        RedePedido p;
        RedeResposta rr;
        memset(&p, 0, sizeof p);
        memset(&rr, 0, sizeof rr);
        p.metodo = "POST";
        p.url = req.url;
        p.cabecalhos = cab;
        p.corpo = req.corpo;
        p.n_corpo = strlen(req.corpo);
        p.prazo_ms = 12000u;
        p.max_bytes = 256u * 1024u;
        p.seguir = 1;
        p.mesmo_host = 1;
        p.parar = pedido_cancelado;
        p.parar_usuario = &req;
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

      /* WGT nao aceita cancelamento e um 200 pode vencer o cancelamento. */
      pthread_mutex_lock(&C.mtx);
      if (pedido_valido(&req)) C.resp = resp;
      else free(resp.corpo);
      pthread_mutex_unlock(&C.mtx);
    }
  }
  return NULL;
}

static void enfileirar_ws(const char *json) {
  if (!json || !json[0] || strlen(json) >= sizeof C.wsOut[0]) return;
  if (C.ws && dws_estado(C.ws) == DWS_ABERTO) {
    if (dws_enviar(C.ws, json) == 0) return;
  }
  if (C.wsOutN >= GR_WS_OUT_CAP) {
    memmove(&C.wsOut[0], &C.wsOut[1], (size_t)(GR_WS_OUT_CAP - 1) * sizeof C.wsOut[0]);
    C.wsOutN = GR_WS_OUT_CAP - 1;
  }
  copiar_str(C.wsOut[C.wsOutN++], sizeof C.wsOut[0], json);
}

static void fechar_ws(void) {
  if (C.ws) {
    dws_fechar(C.ws);
    C.ws = NULL;
  }
  C.wsUrl[0] = '\0';
  C.wsOutN = 0;
  C.motor.conectado = 0;
}

static void trocar_sessao(int fechar) {
  pthread_mutex_lock(&C.mtx);
  C.geracao++;
  C.fechada = fechar;
  C.sessaoPerfil = perfis_sessao_geracao();
  memset(&C.req, 0, sizeof C.req);
  free(C.resp.corpo);
  C.resp = (GrHttpResp){0};
  pthread_mutex_unlock(&C.mtx);

  fechar_ws();
  /* Preservar os dados visuais durante a saida, sem acao pendente. */
  grupo_motor_consumir_assistir(&C.motor, NULL, 0, NULL, 0);
}

int grupo_iniciar(void) {
  if (C.iniciado) return 1;
  memset(&C, 0, sizeof C);
  pthread_mutex_init(&C.mtx, NULL);
  pthread_cond_init(&C.cond, NULL);
  grupo_motor_iniciar(&C.motor, (uint32_t)time(NULL) ^ 0x47525550u);
  C.sessaoPerfil = perfis_sessao_geracao();
  C.iniciado = 1;
  return 1;
}

void grupo_encerrar(void) {
  int juntar;
  if (!C.iniciado) return;
  grupo_fechar_sessao();
  pthread_mutex_lock(&C.mtx);
  C.sair = 1;
  juntar = C.fioAtivo;
  pthread_cond_broadcast(&C.cond);
  pthread_mutex_unlock(&C.mtx);
  if (juntar) pthread_join(C.fio, NULL);
  C.fioAtivo = 0;
  pthread_cond_destroy(&C.cond);
  pthread_mutex_destroy(&C.mtx);
  C.iniciado = 0;
}

void grupo_abrir_sessao(void) {
  char base[256] = {0};
  const ContaPerfil *pf;
  const char *meuId, *meuNome, *meuAv;
  char cod[8];
  uint32_t s;
  if (!C.iniciado) grupo_iniciar();
  trocar_sessao(0);

  /* Duas aberturas no mesmo segundo nao aceitam o mesmo codigo local. */
  s = (uint32_t)time(NULL) ^ (uint32_t)(uintptr_t)&C ^ (uint32_t)C.geracao;
  const uint32_t sementeLocal = 6395010u;
  unsigned codigo = misturar32(s ? s : sementeLocal) % 1000000u;
  snprintf(cod, sizeof cod, "%06u", codigo);
  if (!strcmp(cod, C.motor.codigo))
    snprintf(cod, sizeof cod, "%06u", (codigo + 1u) % 1000000u);
  grupo_motor_iniciar(&C.motor, s);
  grupo_motor_definir_codigo(&C.motor, cod);
  C.motor.offlineFallback = 1;

  pf = perfis_item_ativo();
  meuId = recomenda_meu_id();
  meuNome = recomenda_meu_nome();
  if (!meuNome || !meuNome[0]) meuNome = (pf && pf->nome[0]) ? pf->nome : i18n("Você");
  meuAv = (pf && pf->avatarUrl[0]) ? pf->avatarUrl : "";
  grupo_motor_definir_membro_eu(&C.motor, (meuId && meuId[0]) ? meuId : "eu",
                                meuNome, meuAv, i18n("Na TV"));

  semear_do_catalogo(&C.motor);

  if (base_rec_copiar(base, sizeof base)) {
    GrHttpReq req = { .geracao = C.geracao };
    int perfil = perfis_ativo();
    if (perfil > 0 && !perfis_precisa_escolher())
      snprintf(req.perfilHdr, sizeof req.perfilHdr, "X-Nuvio-Perfil: %d", perfil);
    snprintf(req.url, sizeof req.url, "%s/v1/grupo", base);
    if (!grupo_motor_gerar_criar_json(&C.motor, req.corpo, sizeof req.corpo)) return;
    pthread_mutex_lock(&C.mtx);
    if (!C.fioAtivo && pthread_create(&C.fio, NULL, grupo_worker, NULL) == 0)
      C.fioAtivo = 1;
    if (C.fioAtivo) {
      C.req = req;
      pthread_cond_signal(&C.cond);
    }
    pthread_mutex_unlock(&C.mtx);
  }
}

void grupo_fechar_sessao(void) {
  if (C.iniciado && !C.fechada) trocar_sessao(1);
}

void grupo_atualizar(uint32_t agora) {
  GrHttpResp resp;
  int i;
  (void)agora;
  if (!C.iniciado || C.fechada) return;

  pthread_mutex_lock(&C.mtx);
  resp = C.resp;
  C.resp = (GrHttpResp){0};
  pthread_mutex_unlock(&C.mtx);

  if (!sessao_ativa()) {
    free(resp.corpo);
    grupo_fechar_sessao();
    return;
  }
  if (resp.geracao == C.geracao && resp.corpo && resp.status >= 200 && resp.status < 300) {
    char wsUrl[384] = {0}, bil[1600] = {0};
    if (grupo_motor_receber_post_json(&C.motor, resp.corpo, resp.nCorpo,
                                      wsUrl, sizeof wsUrl, bil, sizeof bil) && wsUrl[0]) {
      fechar_ws();
      copiar_str(C.wsUrl, sizeof C.wsUrl, wsUrl);
      C.ws = dws_abrir(C.wsUrl);
    }
  }
  free(resp.corpo);

  if (C.ws) {
    int st = dws_estado(C.ws);
    if (st == DWS_ABERTO) {
      C.motor.conectado = 1;
      for (i = 0; i < C.wsOutN; i++)
        dws_enviar(C.ws, C.wsOut[i]);
      C.wsOutN = 0;
      for (;;) {
        char *msg = dws_receber(C.ws);
        if (!msg) break;
        grupo_motor_receber_ws(&C.motor, msg, strlen(msg));
        free(msg);
      }
    } else if (st == DWS_CAIU) {
      fechar_ws();
      C.motor.offlineFallback = 1;
    }
  }
}

const GrupoMotor *grupo_motor(void) {
  if (!C.iniciado) grupo_iniciar();
  return &C.motor;
}

GrupoMotor *grupo_motor_mut(void) {
  if (!C.iniciado) grupo_iniciar();
  return &C.motor;
}

void grupo_aplicar_filtro(GrupoFiltro f) {
  if (!sessao_ativa()) return;
  grupo_motor_aplicar_filtro(&C.motor, f);
}

void grupo_embaralhar(void) {
  if (sessao_ativa()) grupo_motor_embaralhar(&C.motor);
}

void grupo_limpar_filtros(void) {
  if (!sessao_ativa()) return;
  grupo_motor_limpar_filtros(&C.motor);
}

int grupo_sugerir(int idxSug) {
  int ok;
  if (!sessao_ativa()) return 0;
  ok = grupo_motor_sugerir(&C.motor, idxSug);
  if (ok && C.motor.nPool > 0 && C.ws) {
    char json[1024];
    if (grupo_motor_gerar_sugerir_json(&C.motor.pool[C.motor.nPool - 1], json, sizeof json))
      enfileirar_ws(json);
  }
  return ok;
}

int grupo_abrir_votacao(void) {
  int ok;
  if (!sessao_ativa()) return 0;
  ok = grupo_motor_abrir_votacao(&C.motor);
  if (ok && C.ws) {
    char json[4096];
    if (grupo_motor_gerar_criar_json(&C.motor, json, sizeof json))
      enfileirar_ws(json);
  }
  return ok;
}

int grupo_votar(int voto) {
  int idx, ok;
  if (!sessao_ativa()) return 0;
  idx = C.motor.cartaAtual;
  ok = grupo_motor_votar(&C.motor, voto);
  if (ok && C.ws) {
    char json[512];
    if (grupo_motor_gerar_voto_json(&C.motor, idx, voto, json, sizeof json))
      enfileirar_ws(json);
  }
  return ok;
}

int grupo_voltar_voto(void) {
  if (!sessao_ativa()) return 0;
  return grupo_motor_voltar_voto(&C.motor);
}

int grupo_fechar_votacao(void) {
  if (!sessao_ativa()) return 0;
  return grupo_motor_fechar_votacao(&C.motor);
}

int grupo_desempate_escolher(int contIdx) {
  int ok;
  if (!sessao_ativa()) return 0;
  ok = grupo_motor_desempate_escolher(&C.motor, contIdx);
  if (ok && C.ws) {
    char json[512];
    if (grupo_motor_gerar_desempate_json(&C.motor, 1, C.motor.vencedorIdx, json, sizeof json))
      enfileirar_ws(json);
  }
  return ok;
}

int grupo_desempate_sortear(void) {
  int ok;
  if (!sessao_ativa()) return 0;
  ok = grupo_motor_sortear_desempate(&C.motor, (uint32_t)time(NULL));
  if (ok && C.ws) {
    char json[512];
    if (grupo_motor_gerar_desempate_json(&C.motor, 0, C.motor.vencedorIdx, json, sizeof json))
      enfileirar_ws(json);
  }
  return ok;
}

int grupo_promover(int pilhaIdx) {
  if (!sessao_ativa()) return 0;
  return grupo_motor_promover(&C.motor, pilhaIdx);
}

void grupo_nova_rodada(void) {
  if (!sessao_ativa()) return;
  grupo_motor_nova_rodada(&C.motor);
}

int grupo_pedir_assistir(void) {
  if (!sessao_ativa()) return 0;
  return grupo_motor_pedir_assistir(&C.motor);
}

int grupo_consumir_assistir(char *imdbOut, size_t nImdb, char *tituloOut, size_t nTit) {
  if (!sessao_ativa()) return 0;
  return grupo_motor_consumir_assistir(&C.motor, imdbOut, nImdb, tituloOut, nTit);
}

int grupo_conectado(void) {
  return sessao_ativa() && C.motor.conectado;
}

int grupo_offline_fallback(void) {
  return !C.iniciado || C.motor.offlineFallback;
}

void grupo_qr_url(const char *codigo, char *dst, size_t n) {
  grupo_motor_qr_url_de(C.iniciado ? C.motor.webBase : "", codigo, dst, n);
}

#endif /* !GRUPO_MOTOR_PURO */
