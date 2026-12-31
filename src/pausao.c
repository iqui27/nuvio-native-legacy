#include "pausao.h"
#include "catalogo.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "sinopse.h"
#include "anim.h"
#include "layout.h"
#include "nv_tokens.h"
#include "telefoneui.h"
#include "idioma.h"
#include "relogiofim.h"
#include "plrui.h"
#include "plrcurva.h"
#include "plracao.h"
#include "plrbotao.h"
#include "plrilha.h"
#include "artehero.h"
#include "pausacom.h"
#include "extras.h"
#include "notasui.h"
#include "imdbnota.h"
#include "agendaui.h"
#include "comentordem.h"
#include "ambiente.h"
#include "idiomacod.h"
#include "neste.h"
#include "tex_cache.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "ponteiro.h"
#include <ctype.h>
#include <limits.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

// Os quatro segundos (o web usa cinco, playerScreen.js:567; o dono pediu 4).
// Nao e um numero de gosto: e o que separa "parei um instante" de "parei para ler". Encurtar faz o painel
// pular na cara de quem so ajustou o volume.
#define PAUSAO_ESPERA_MS  4000u

// P3 (Fluxo 11 Lote 2): duas colunas sobre o quadro pausado (obra + Sense D6 a
// esquerda, comentario Trakt + elenco a direita), barra O6ZZHA em x96..1824 e
// 5 acoes k4vOg com os mesmos alvos e rotulos do OSD.
#define PAUSAO_X          96.0f    // mesmo recuo do conteudo do player (PLR_MARGEM)
#define PAUSAO_LARG      900.0f    // teto da coluna esquerda (sinopse e notas D39)
#define PAUSAO_COL_DIR_X 1040.0f   // coluna direita (Trakt + elenco, x1040..1824)
#define PAUSAO_LD_SIN     29.0f
#define PAUSAO_SIN_LINHAS     3
#define PAUSAO_SENSE_W   PAUSAO_SENSE_W_PX
#define PAUSAO_SENSE_H   PAUSAO_SENSE_H_PX
#define PAUSAO_SENSE_ORB  26.0f
#define PAUSAO_ACOES_GAP  16.0f
#define PAUSAO_BARRA_Y   (NV_TELA_H - PLR_ACAO_TRILHO)
#define PAUSAO_ACOES_Y   (NV_TELA_H - PLR_ACAO_BASE)
#define PAUSAO_COL_BASE  (PAUSAO_BARRA_Y - 43.0f)
// NOTAS: todas as que o titulo tem (IMDb, TMDB, Rotten Tomatoes, Metacritic,
// Letterboxd...), numa linha propria embaixo da meta, com vao de 40 entre elas
// (a pagina do titulo usa 24; aqui o painel e mais calmo). Sem caber, cai a de
// menor prioridade, nunca aperta.
#define PAUSAO_NOTAS_H    34.0f
#define PAUSAO_NOTAS_VAO  40.0f

// Quantos nomes de elenco cabem: o que o CatItem guarda; no layout P3 de 2
// colunas exibimos ate 5 discos na coluna direita (x1040..1824).
#define PAUSAO_ELENCO_MAX CAT_ELENCO_MAX
#define PAUSAO_ELENCO_VIS  5
#define PAUSAO_FOTO       68.0f
#define PAUSAO_CARTA_H    (PAUSAO_FOTO + 10.0f + 24.0f + 19.0f)
#define PAUSAO_COM_LINHAS      2
#define PAUSAO_COM_H      122.0f
#define PAUSAO_COM_MS    6500u
#define PAUSAO_COM_FADE   350.0f
#define PAUSAO_VEU_BORDA  520.0f

static int    visivel;
static float  anim;            // 0..1, entrada/saida (mola normal; fade linear 120 ms reduzido)
static Uint32 desdeQuando;     // quando a condicao passou a valer; 0 = nao vale
static Uint32 comT0;           // quando o painel subiu: relogio da rotacao dos comentarios
static Uint32 ambT0;           // relogio da tela ambiente: o Sense aberto por cima o segura
static int    comProntos;      // havia comentarios quando o painel subiu (nao pula depois)
static int    idxItem = -1;
static char   idItem[64];      // o titulo de idxItem (#190; ver pausao.h)
static char   epLinha[220];
static int    epTemp, epEp;    // temporada/episodio em cena (0 = filme)
static char   epSinopse[420];  // sinopse do EPISODIO; vazia cai na da serie
// TELA AMBIENTE (ambiente.h): a arte do titulo por baixo da ficha. `ambAlfa`
// fica com o ultimo valor enquanto o painel sai, para a arte sair junto dele.
static Ambiente amb;
static float    ambAlfa;
static int      ambOverride;   // 0 = automatico, 1 = forcar ambiente, -1 = forcar quadro
static int      ambAguardaArte; // a TV ja tentou abrir Ambiente, textura ainda ausente

enum { PAC_RETOMAR = 0, PAC_PERDI, PAC_MARCAR, PAC_CENAS, PAC_AMBIENTE, PAC_N };
static int   acaoLista[PAC_N], nAcoes, acaoIdx;
static int   focoZona;         // PAUSAO_FOCO_ACOES / PAUSAO_FOCO_SENSE / PAUSAO_FOCO_COM
static int   comManual = -1, comAtualVisivel, ultimoNCom;
static int   comAntIdx = -1, comCurIdx = -1;
static float comFade = 1.0f;   // 0..1 crossfade de 350 ms entre comentarios (auto e manual)
static float acaoFoco[PAC_N];
static float senseFocoA;
static float comFocoA;
static int   acaoPendente;
static int   sensePedido;
static int   focoBarraPedido;
static int   nesteProntoSubida;
static int   semIlhaModo;      // P3-F10 (F11-08): suprime plrilha_pedir("Pausado")
static char  senseTexto[160];  // resumo de estado exibido na Linha Nuvio Sense D6
static int   senseAlerta;      // 1 = estado de alerta (ponto ambar em destaque)

// O painel novo da TV (pausao_tv.inc) tem o proprio foco: acoes, Sense, elenco e comentario.
static int senseFoco, temSense, comFoco, elFoco;
static int ptvAtivo(void);
static void ptvReset(void);
static int ptvTecla(SDL_Keycode k);

static int pausaoReduzido(void) {
  return ajustes_animacoes_reduzidas() || anim_politica_reduzida;
}

static float ambienteReduzido(float alvo, float dt) {
  return ptvAtivo() ? passoFadeReduzido(ambAlfa, alvo, dt) : alvo;
}

// Relogio das luzes em laco do painel (P3 · M5, prancha u5l3PM): segundos desde
// a entrada, sem reinicio na troca de foco; parado no primeiro quadro se reduzido.
static float pausaoLuzT(Uint32 agora) {
  return pausaoReduzido() ? 0.0f : (float)(agora - comT0) * 0.001f;
}

static float pausaoFadeLinear(float atual, float alvo, float dt, float durMs) {
  float passo;
  if (durMs <= 0.0f) return alvo;
  if (dt <= 0.0f) return atual;
  passo = dt * (1000.0f / durMs);
  if (alvo > atual) { atual += passo; if (atual >= alvo - 1e-4f) atual = alvo; }
  else              { atual -= passo; if (atual <= alvo + 1e-4f) atual = alvo; }
  return atual;
}

static void painelResetInteracao(void) {
  int i;
  ptvReset();
  acaoIdx = 0;
  focoZona = PAUSAO_FOCO_ACOES;
  comManual = -1;
  comAtualVisivel = 0;
  comAntIdx = -1;
  comCurIdx = -1;
  comFade = 1.0f;
  ultimoNCom = 0;
  ambOverride = ambAguardaArte = 0;
  acaoPendente = 0;
  sensePedido = 0;
  nesteProntoSubida = 0;
  senseFocoA = 0.0f;
  comFocoA = 0.0f;
  for (i = 0; i < PAC_N; i++) acaoFoco[i] = (i == 0) ? 1.0f : 0.0f;
}

// O painel comeca a SAIR: teclas e pedidos voltam a origem ja, mas foco,
// comentario e elenco ficam como estavam nos 180 ms em que ele apaga (M5). A
// proxima subida e pausao_fechar zeram o resto.
static void painelSaindo(void) {
  acaoIdx = 0;
  focoZona = PAUSAO_FOCO_ACOES;
  ambOverride = ambAguardaArte = 0;
  acaoPendente = 0;
  sensePedido = 0;
}

// See pausao.h. Clearing `desdeQuando` makes pausao_atualizar re-arm from NOW
// on the next frame, which is exactly what the web's schedulePauseOverlay() does.
void pausao_activity(void) {
  desdeQuando = 0;
  // O proprio clique tambem conta como atividade. So cancele a espera se
  // ja houve uma tentativa de mostrar a arte e a pessoa voltou a navegar.
  if (ambAguardaArte) { ambOverride = -1; ambAguardaArte = 0; }
}

// O Sense aberto por cima da pausa: ler o painel dele nao conta como espera, e
// Voltar devolve o Painel de Pausa, nao a tela ambiente.
void pausao_segurar_ambiente(Uint32 agora) {
  if (visivel && ambOverride == 0 && ambAlfa <= 0.0f) ambT0 = agora;
}

void pausao_dispensar(void) {
  visivel = 0;
  desdeQuando = 0;
  painelSaindo();
}

void pausao_fechar(void) {
  visivel = 0;
  anim = 0.0f;
  desdeQuando = 0;
  idxItem = -1;
  ambiente_zerar(&amb); ambAlfa = 0.0f;
  idItem[0] = 0;
  epLinha[0] = 0;
  epSinopse[0] = 0;
  focoBarraPedido = 0;
  semIlhaModo = 0;
  senseTexto[0] = 0;
  senseAlerta = 0;
  painelResetInteracao();
  nAcoes = 0;
}

int pausao_indice(void) { return cat_indice_vivo(idxItem, idItem); }

void pausao_definir_sem_ilha(int semIlha) { semIlhaModo = semIlha ? 1 : 0; }
int  pausao_sem_ilha(void) { return semIlhaModo; }

void pausao_definir_sense(const char *resumo, int alerta) {
  snprintf(senseTexto, sizeof senseTexto, "%s", resumo ? resumo : "");
  senseAlerta = alerta ? 1 : 0;
}

int pausao_sense_consumir(void) {
  int p = sensePedido;
  sensePedido = 0;
  if (p && acaoPendente == PAUSAO_SENSE) acaoPendente = 0;
  return p;
}

int pausao_focar_barra_consumir(void) {
  int p = focoBarraPedido;
  focoBarraPedido = 0;
  return p;
}

int pausao_foco_zona(void) {
  if (!visivel || !ptvAtivo()) return focoZona;
  if (senseFoco) return PAUSAO_FOCO_SENSE;
  if (elFoco) return PAUSAO_FOCO_ELENCO;
  return comFoco ? PAUSAO_FOCO_COM : PAUSAO_FOCO_ACOES;
}
int   pausao_foco_acao_idx(void) { return acaoIdx; }
float pausao_anim_alfa(void)     { return anim; }
float pausao_anim_desloc(void)   { return pausaoReduzido() ? 0.0f : (1.0f - anim) * (float)NV_MOTION_ENTER_DY; }
int   pausao_ambiente_ativo(void){ return ambAlfa > 0.5f; }
int   pausao_com_indice(void)    { return comManual >= 0 ? comManual : comAtualVisivel; }

#ifdef NV_SHOT_HOOKS
float pausao_shot_anim(void)     { return pausao_anim_alfa(); }
float pausao_shot_sobe(void)     { return pausao_anim_desloc(); }
int   pausao_shot_acao(void)     { return pausao_foco_acao_idx(); }
#endif

void pausao_preparar_acoes_teste(int temPerdi, int temMarcar, int nCenas,
                                 int temAmbiente, int nCom) {
  nAcoes = 0;
  acaoLista[nAcoes++] = PAC_RETOMAR;
  if (temPerdi)    acaoLista[nAcoes++] = PAC_PERDI;
  if (temMarcar)   acaoLista[nAcoes++] = PAC_MARCAR;
  if (nCenas > 0)  acaoLista[nAcoes++] = PAC_CENAS;
  if (temAmbiente) acaoLista[nAcoes++] = PAC_AMBIENTE;
  if (acaoIdx < 0) acaoIdx = 0;
  if (acaoIdx >= nAcoes) acaoIdx = nAcoes - 1;
  ultimoNCom = nCom > 0 ? nCom : 0;
  comProntos = ultimoNCom > 0;
  if (ultimoNCom <= 1 && focoZona == PAUSAO_FOCO_COM) focoZona = PAUSAO_FOCO_ACOES;
}

// Copia um unico codepoint UTF-8 de `src` para `dst` (com maiuscula ASCII).
// Devolve quantos bytes foram gravados em `dst`.
static size_t copiarCodepointMaiusc(const char *src, char *dst, size_t livre) {
  unsigned char c0;
  size_t len = 1, i;
  if (!src || !src[0] || livre < 2) return 0;
  c0 = (unsigned char)src[0];
  if (c0 < 0x80) {
    dst[0] = (c0 >= 'a' && c0 <= 'z') ? (char)(c0 - 32) : (char)c0;
    dst[1] = 0;
    return 1;
  }
  if ((c0 & 0xE0) == 0xC0) len = 2;
  else if ((c0 & 0xF0) == 0xE0) len = 3;
  else if ((c0 & 0xF8) == 0xF0) len = 4;
  else return 0; // byte de continuacao orfao: ignora com seguranca
  if (len + 1 > livre) return 0;
  for (i = 1; i < len; i++) {
    if (!src[i] || (((unsigned char)src[i] & 0xC0) != 0x80)) return 0;
  }
  memcpy(dst, src, len);
  dst[len] = 0;
  return len;
}

void pausao_iniciais(const char *nome, char *out, size_t cap) {
  const char *p, *prim = NULL, *ult = NULL;
  size_t pos = 0;
  if (!out || cap == 0) return;
  out[0] = 0;
  if (!nome || !nome[0]) return;
  p = nome;
  while (*p) {
    while (*p && (unsigned char)*p <= ' ') p++;
    if (!*p) break;
    if (!prim) prim = p;
    ult = p;
    while (*p && (unsigned char)*p > ' ') p++;
  }
  if (!prim) return;
  pos += copiarCodepointMaiusc(prim, out + pos, cap - pos);
  if (ult && ult != prim && pos + 1 < cap) {
    pos += copiarCodepointMaiusc(ult, out + pos, cap - pos);
  }
  out[pos] = 0;
}

static void iniciarTrocaComentario(int novo) {
  if (novo == comCurIdx) return;
  if (comCurIdx >= 0) comAntIdx = comCurIdx;
  comCurIdx = novo;
  comFade = pausaoReduzido() ? 1.0f : 0.0f;
}

static void normalizarLinhaEp(char *out, size_t cap, const char *linhaEp, int temporada, int episodio) {
  if (!out || cap == 0) return;
  out[0] = 0;
  if (!linhaEp || !linhaEp[0]) {
    if (episodio > 0 && temporada >= 0) snprintf(out, cap, "T%d:E%d", temporada, episodio);
    return;
  }
  // F11-07 (P3): normaliza prefixo legado "S01E04" / "S1E4" / "T1E4" para "T%d:E%d".
  if ((linhaEp[0] == 'S' || linhaEp[0] == 's' || linhaEp[0] == 'T' || linhaEp[0] == 't') &&
      linhaEp[1] >= '0' && linhaEp[1] <= '9') {
    const char *p = linhaEp + 1;
    int t = 0, e = 0, ok = 1;
    while (*p >= '0' && *p <= '9') {
      int d = *p - '0';
      if (t > 99999 || t > (INT_MAX - d) / 10) { ok = 0; break; }
      t = t * 10 + d; p++;
    }
    if (ok && *p == ':') p++;
    if (ok && (*p == 'E' || *p == 'e') && p[1] >= '0' && p[1] <= '9') {
      p++;
      while (*p >= '0' && *p <= '9') {
        int d = *p - '0';
        if (e > 99999 || e > (INT_MAX - d) / 10) { ok = 0; break; }
        e = e * 10 + d; p++;
      }
      if (ok && (!*p || *p == ' ' || *p == '-' || (unsigned char)*p == 0xC2)) {
        snprintf(out, cap, "T%d:E%d%s", t, e, p);
        return;
      }
    }
  }
  snprintf(out, cap, "%s", linhaEp);
}

void pausao_atualizar(float dt, Uint32 agora, int podeSubir, int idx,
                      const char *imdb, int temporada, int episodio,
                      const char *linhaEp, const char *sinopseEp) {
  int red = pausaoReduzido();
  int i;
  int saindo = !podeSubir && anim > 0.0f && idx == idxItem && temporada == epTemp && episodio == epEp;
  idxItem = idx;
  snprintf(idItem, sizeof idItem, "%s", imdb ? imdb : "");
  normalizarLinhaEp(epLinha, sizeof epLinha, linhaEp, temporada, episodio);
  // Quem pausa deixa de mandar a sinopse assim que o painel nao pode subir:
  // enquanto ele apaga vale a que estava na tela.
  if (!saindo) snprintf(epSinopse, sizeof epSinopse, "%s", sinopseEp ? sinopseEp : "");
  epTemp = temporada; epEp = episodio;
  // As notas tambem sao pedidas na espera (resumo por IMDb, cache e fio proprios).
  if (podeSubir && ajustes_pausa_overlay() && ajustes_pausa_notas() && imdb && !strncmp(imdb, "tt", 2) && episodio <= 0) {
    const CatItem *c = cat_item(pausao_indice());
    if (c) extras_resumo_pedir(imdb, !strcmp(c->tipo, "series"), c->sinopse[0] == 0);
  }
  // Os comentarios sao pedidos enquanto o painel ainda espera os 4 s: quando
  // ele sobe ja estao la. Idempotente por chave (pausacom.h).
  // Sem imdb o pedido limpa a lista: comentario de outro titulo nunca fica.
  if (podeSubir && ajustes_pausa_overlay() && ajustes_pausa_comentarios()) {
    pausacom_definir_idioma(idioma_iso(ajustes_idioma()));
    pausacom_pedir(imdb, temporada, episodio);
  } else if (!ajustes_pausa_comentarios()) {
    pausacom_limpar();   // desligado com o painel de pe: nada fica na tela nem na memoria
  }
  if (podeSubir && ajustes_pausa_overlay() && ajustes_pausa_elenco() &&
      imdb && imdb[0] && episodio > 0) {
    neste_pedir(imdb, temporada, episodio);
  }

  // O ajuste e consultado AQUI e nao na abertura: desligar a opcao com o painel
  // de pe tem de derrubar o painel, e nao valer so no filme seguinte.
  if (!podeSubir || !ajustes_pausa_overlay()) {
    // schedulePauseOverlay/syncPauseOverlayState (:7397): condicao que cai
    // derruba o painel e ZERA o relogio. Rearmar de onde parou faria uma
    // sequencia de pausas curtas somar quatro segundos e o painel subir sozinho
    // no meio de uma cena.
    visivel = 0;
    desdeQuando = 0;
    painelSaindo();
  } else {
    if (!desdeQuando) {
      desdeQuando = agora;
      // Navegar pela ficha adia a arte automatica enquanto a pessoa a le.
      if (visivel && ptvAtivo()) pausao_segurar_ambiente(agora);
    }
    if (!visivel && agora - desdeQuando >= PAUSAO_ESPERA_MS) {
      painelResetInteracao();
      visivel = 1; comT0 = ambT0 = agora;
      // So entra no painel o que ja chegou: comentario tardio faria a ficha
      // inteira subir 140 px no meio da leitura.
      comProntos = pausacom_n() > 0;
      nesteProntoSubida = (temporada >= 0 && episodio > 0 && imdb && imdb[0] &&
                           neste_estado(imdb, temporada, episodio, NULL) == NESTE_PRONTO);
    }
  }

  // M5 entrada/saida: 320 ms expo-out e 180 ms ease-in; reduzido = fade linear
  // de 120 ms sem deslocamento (nunca corte seco).
  { static PlrCurvaAnim curva;
    anim = passoCurvaAnim(&curva, anim, visivel, PLR_CURVA_ABRE_MS, PLR_CURVA_FECHA_MS, dt, red); }

  // Foco interno (acoes k4vOg, Linha Sense D6, Comentario Trakt): mola FOCO/DESFOCO
  // no modo normal, corte em 1 quadro no reduzido (contrato M5). Na saida o foco
  // fica como estava: as acoes nao mudam enquanto o painel apaga.
  if (visivel || anim <= 0.0f) {
    float alvoSense = (visivel && focoZona == PAUSAO_FOCO_SENSE) ? 1.0f : 0.0f;
    float alvoCom   = (visivel && focoZona == PAUSAO_FOCO_COM)   ? 1.0f : 0.0f;
    senseFocoA = red ? alvoSense
                     : anim_mola(senseFocoA, alvoSense, dt,
                                 alvoSense > 0.5f ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    comFocoA   = red ? alvoCom
                     : anim_mola(comFocoA, alvoCom, dt,
                                 alvoCom > 0.5f ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    for (i = 0; i < PAC_N; i++) {
      float alvoA = (visivel && focoZona == PAUSAO_FOCO_ACOES && i == acaoIdx) ? 1.0f : 0.0f;
      acaoFoco[i] = red ? alvoA
                        : anim_mola(acaoFoco[i], alvoA, dt,
                                    alvoA > 0.5f ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    } }

  // Crossfade de 350 ms entre comentarios (automatico a cada 6500 ms e manual <-/->).
  if (comFade < 1.0f) {
    comFade = red ? 1.0f : pausaoFadeLinear(comFade, 1.0f, dt, PAUSAO_COM_FADE);
  }

  // TELA AMBIENTE. A mesma url e o mesmo pedido da tela de carga do player
  // (tex_obter_hero(artehero_url)): no caso comum a textura ja esta no cache e
  // nada novo e decodificado com o filme parado.
  if (visivel) {
    const CatItem *c = cat_item(pausao_indice());
    const char *arte = c && c->backdrop[0] ? artehero_url(c) : NULL;
    unsigned ms = agora - ambT0;
    int liga = ajustes_pausa_ambiente();
    if (ambOverride > 0) {
      GLuint t = (liga && arte && arte[0]) ? tex_obter_hero(arte) : 0;
      float alvo = t ? 1.0f : 0.0f;
      ambAguardaArte = !t && ptvAtivo();
      ambAlfa = red ? ambienteReduzido(alvo, dt) : anim_mola(ambAlfa, alvo, dt, t ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    } else if (ambOverride < 0) {
      ambAlfa = red ? ambienteReduzido(0.0f, dt) : anim_mola(ambAlfa, 0.0f, dt, NV_MOLA_DESFOCO);
      if (ambAlfa < 0.004f) ambAlfa = 0.0f;
    } else {
      GLuint t = ambiente_pedir(ms, liga, arte && arte[0]) ? tex_obter_hero(arte) : 0;
      float aPasso = ambiente_passo(&amb, agora, ms, liga, t != 0);
      ambAlfa = red ? ambienteReduzido(aPasso > 0.0f ? 1.0f : 0.0f, dt) : aPasso;
    }
  } else {
    ambiente_zerar(&amb);
    if (anim <= 0.0f) ambAlfa = 0.0f;
  }
}

// Enquanto o painel ainda esta saindo ele continua desenhado, mas ja NAO e
// visivel para quem pergunta: se fosse, o player manteria os controles
// recolhidos durante a saida e a barra so voltaria depois do fade.
int pausao_visivel(void) { return visivel; }

int pausao_consumir_acao(void) {
  int a = acaoPendente;
  acaoPendente = 0;
  if (a == PAUSAO_SENSE) sensePedido = 0;
  return a;
}

static void passoComentario(int d) {
  int base, novo;
  if (ultimoNCom <= 1) return;
  base = comManual >= 0 && comManual < ultimoNCom ? comManual : comAtualVisivel;
  novo = (base + d + ultimoNCom) % ultimoNCom;
  comManual = novo;
  if (ptvAtivo()) { senseFoco = elFoco = 0; comFoco = 1; }
  else focoZona = PAUSAO_FOCO_COM;
  iniciarTrocaComentario(novo);
}

int pausao_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!visivel || !e || e->type != SDL_KEYDOWN) return PAUSAO_LIVRE;
  k = e->key.keysym.sym;

  // player_evento dismisses this panel on Back before reaching this handler.
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE) return PAUSAO_LIVRE;

  // Segurar OK na barra não deve ativar uma segunda ação quando o painel sobe.
  if (e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && ptvAtivo())
    return PAUSAO_INTERNO;

  if (k == SDLK_SPACE) {
    visivel = 0;
    desdeQuando = 0;
    painelSaindo();
    return PAUSAO_RETOMAR;
  }

  if (ptvAtivo()) { int t = ptvTecla(k); if (t >= 0) return t; }

  // Modo Ambiente (F11-09): a pilula "Ver quadro" esta em foco; OK devolve o quadro P3.
  if (ambAlfa > 0.5f && !ptvAtivo() && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    ambOverride = -1;
    return PAUSAO_INTERNO;
  }

  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = (k == SDLK_RIGHT) ? 1 : -1;
    if (focoZona == PAUSAO_FOCO_COM || (ptvAtivo() && comFoco)) {
      if (ultimoNCom > 1) passoComentario(d);
      return PAUSAO_INTERNO;
    }
    if (focoZona == PAUSAO_FOCO_SENSE) {
      if (d > 0 && ultimoNCom > 1) {
        focoZona = PAUSAO_FOCO_COM;
        if (comManual < 0 || comManual >= ultimoNCom) comManual = comAtualVisivel % ultimoNCom;
      }
      return PAUSAO_INTERNO;
    }
    // Fileira de 5 acoes k4vOg: presa nas extremidades (nunca derruba nem envolve).
    if (nAcoes > 0) {
      int prox = acaoIdx + d;
      if (prox >= 0 && prox < nAcoes) acaoIdx = prox;
    }
    return PAUSAO_INTERNO;
  }

  if (k == SDLK_UP) {
    if (focoZona == PAUSAO_FOCO_ACOES) {
      int ac = (nAcoes > 0 && acaoIdx >= 0 && acaoIdx < nAcoes) ? acaoLista[acaoIdx] : PAC_RETOMAR;
      int metadeDir = (ac == PAC_CENAS || ac == PAC_AMBIENTE || acaoIdx >= 3);
      if (metadeDir && ultimoNCom > 1) {
        focoZona = PAUSAO_FOCO_COM;
        if (comManual < 0 || comManual >= ultimoNCom) comManual = comAtualVisivel % ultimoNCom;
      } else {
        focoZona = PAUSAO_FOCO_SENSE;
      }
    }
    return PAUSAO_INTERNO;
  }

  if (k == SDLK_DOWN) {
    if (focoZona == PAUSAO_FOCO_SENSE || focoZona == PAUSAO_FOCO_COM) {
      focoZona = PAUSAO_FOCO_ACOES;
      return PAUSAO_INTERNO;
    }
    // Seta Baixo das acoes derruba P3 (180 ms) e sinaliza focar a barra no OSD.
    visivel = 0;
    desdeQuando = 0;
    painelSaindo();
    focoBarraPedido = 1;
    return PAUSAO_CONSUMIU;
  }

  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (focoZona == PAUSAO_FOCO_SENSE || (ptvAtivo() && senseFoco)) {
      sensePedido = 1;
      return PAUSAO_SENSE;
    }
    if (focoZona == PAUSAO_FOCO_COM || (ptvAtivo() && comFoco)) {
      if (ultimoNCom > 1) passoComentario(1);
      return PAUSAO_INTERNO;
    }
    { int ac = (nAcoes > 0 && acaoIdx >= 0 && acaoIdx < nAcoes) ? acaoLista[acaoIdx] : PAC_RETOMAR;
      switch (ac) {
        case PAC_PERDI:  return PAUSAO_PERDI;
        case PAC_MARCAR: return PAUSAO_MARCAR_CENA;
        case PAC_CENAS:  return PAUSAO_CENAS;
        case PAC_AMBIENTE:
          ambOverride = (!ptvAtivo() && ambAlfa > 0.5f) ? -1 : 1;
          return PAUSAO_INTERNO;
        case PAC_RETOMAR:
        default:
          visivel = 0;
          desdeQuando = 0;
          painelSaindo();
          return PAUSAO_RETOMAR;
      } }
  }

  visivel = 0;
  desdeQuando = 0;
  painelSaindo();

  // Qualquer outra tecla (:22218): derruba o painel e devolve os controles. O
  // relogio dos 4s recomeca sozinho no proximo `pausao_atualizar`, porque
  // `desdeQuando` foi zerado — que e o `schedulePauseOverlay()` do web.
  return PAUSAO_CONSUMIU;
}

// O SELO "Pausado" (pilula de 56 px com o icone). Publico desde 29/09/2026: o
// OSD do canal ao vivo pausado usa este mesmo selo, e nao um parecido.
float pausao_selo(float x, float y, int direita, float a) {
  TxtLinha lp = txt_linha(TXT_PLR_CORPO, i18n("Pausado"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float d = PAUSAO_SELO_H, pw = d + 18.0f + (float)lp.w + 26.0f;
  GfxRect pil, ic;
  if (direita) x -= pw;
  pil = (GfxRect){ x, y, pw, d };
  ic  = (GfxRect){ x + 8.0f, y + 8.0f, d - 16.0f, d - 16.0f };
  if (ajustes_vidro()) gfx_vidro_painel(pil, 0.5f, 0.55f, a);
  else                 gfx_cor(pil, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.16f * a);
  gfx_icone(ic, "pause", GFX_TOK_RGB(NV_C_GLASS_FG), 0.94f * a);
  txt_desenhar_alpha(lp, x + d + 6.0f, y + (d - (float)lp.h) * 0.5f, a);
  return pw;
}

// Os campos da meta do catalogo com o ponto de 4 px entre eles (21/400 a 66%).
static float metaPontos(const char *meta, float x, float y, float maxW, float a) {
  char m[192];
  char *q = m, *f;
  float x0 = x;
  int prim = 1;
  snprintf(m, sizeof m, "%s", meta);
  while (q && *q) {
    TxtLinha l;
    f = strstr(q, " \xc2\xb7 ");
    if (f) *f = 0;
    if (!*q) { q = f ? f + 4 : NULL; continue; }   // campo vazio: sem ponto solto
    l = txt_linha(TXT_CAPTION2, q, GFX_TOK_BYTES(NV_C_GLASS_FG), 168);
    if (!prim) {
      gfx_cor((GfxRect){ x + 10.0f, y + l.h * 0.5f - 2.0f, 4.0f, 4.0f }, 0.5f,
              GFX_TOK_RGB(NV_C_GLASS_FG), 0.40f * a);
      x += 24.0f;
    }
    if (x + l.w > x0 + maxW) break;
    txt_desenhar_alpha(l, x, y, a);
    x += l.w; prim = 0;
    q = f ? f + 4 : NULL;
  }
  return (float)txt_linha(TXT_CAPTION2, "Ag", 0, 0, 0, 255).h;
}

// PONTEIRO (#99): alvo de fundo na tela inteira para manter a ficha clicavel;
// as pilulas de acao, linha Sense e setas de comentario registradas depois vencem.
static void ponteiroFicha(int a, int b) { (void)a; (void)b; }
static void ponteiroFichaRetomar(int a, int b) { (void)a; (void)b; if (visivel) acaoPendente = PAUSAO_RETOMAR; }
static void ponteiroAcaoFocar(int idx, int b) {
  (void)b;
  if (visivel && idx >= 0 && idx < nAcoes) { acaoIdx = idx; focoZona = PAUSAO_FOCO_ACOES; senseFoco = comFoco = elFoco = 0; }
}
static void ponteiroAcaoAtivar(int idx, int b) {
  int ac;
  if (!visivel || idx < 0 || idx >= nAcoes) return;
  ponteiroAcaoFocar(idx, b);
  ac = acaoLista[idx];
  switch (ac) {
    case PAC_AMBIENTE: ambOverride = (!ptvAtivo() && ambAlfa > 0.5f) ? -1 : 1; break;
    case PAC_PERDI:    acaoPendente = PAUSAO_PERDI; break;
    case PAC_MARCAR:   acaoPendente = PAUSAO_MARCAR_CENA; break;
    case PAC_CENAS:    acaoPendente = PAUSAO_CENAS; break;
    case PAC_RETOMAR:
    default:           acaoPendente = PAUSAO_RETOMAR; break;
  }
}
static void ponteiroSenseFocar(int a, int b) { (void)a; (void)b; if (visivel) focoZona = PAUSAO_FOCO_SENSE; }
static void ponteiroSenseAtivar(int a, int b) {
  (void)a; (void)b;
  if (!visivel) return;
  focoZona = PAUSAO_FOCO_SENSE;
  sensePedido = 1;
  acaoPendente = PAUSAO_SENSE;
}
static void ponteiroComFocar(int a, int b) { (void)a; (void)b; if (visivel && ultimoNCom > 1) focoZona = PAUSAO_FOCO_COM; }
static void ponteiroComPasso(int d, int b) { (void)b; if (visivel) passoComentario(d); }
static void ponteiroVerQuadro(int a, int b) { (void)a; (void)b; if (visivel) ambOverride = -1; }

static int nomesIguais(const char *a, const char *b) {
  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    a++; b++;
  }
  return *a == *b;
}

typedef struct {
  const char *nome;
  const char *papel;
  const char *foto;
  int convidado;
} PausaoPessoa;

// A duracao dentro da linha de metadados ("2024 · 2h 46min · Ficcao · 14"): o
// primeiro trecho que comeca com algarismo e nao e so numero.
static void metaDuracao(const char *meta, char *dst, size_t cap) {
  const char *q = meta;
  dst[0] = 0;
  while (q && *q) {
    const char *f = strstr(q, "\xc2\xb7");
    size_t n = f ? (size_t)(f - q) : strlen(q);
    while (n && *q == ' ') { q++; n--; }
    while (n && q[n - 1] == ' ') n--;
    if (n && isdigit((unsigned char)*q) && strspn(q, "0123456789") < n && (memchr(q, 'm', n) || memchr(q, 'h', n))) {
      snprintf(dst, cap, "%.*s", (int)n, q);
      return;
    }
    q = f ? f + 2 : NULL;
  }
}

// Token 0xRRGGBBAA com o alfa trocado por `a` (0..1).
static unsigned senseTok(unsigned c, float a) {
  return (c & ~255u) | (unsigned)(anim_clamp(a, 0.0f, 1.0f) * 255.0f + 0.5f);
}

// Sombra so do lado de fora da placa: no Vidro o miolo e translucido e a
// sombra inteira o escureceria.
static void sombraEmVolta(GfxRect p, float dy, float blur, unsigned cor) {
  float m = blur * 1.5f;
  GfxRect faixa[4] = { { p.x - m, p.y - m, p.w + 2.0f * m, m }, { p.x - m, p.y + p.h, p.w + 2.0f * m, m + dy },
                       { p.x - m, p.y, m, p.h }, { p.x + p.w, p.y, m, p.h } };
  int i;
  if (!(cor & 255u)) return;
  for (i = 0; i < 4; i++) {
    GfxRecorteAnt ant = gfx_recorte_dentro(faixa[i].x, faixa[i].y, faixa[i].w, faixa[i].h);
    gfx_sombra_caixa(p, 0.0f, 0.0f, dy, blur, cor);
    gfx_recorte_voltar(ant);
  }
}

// Textura colorida de art/marcas no retangulo; 0 enquanto nao carregou.
static int senseArte(const char *nome, GfxRect r, float a) {
  const char *cam = extras_caminho_marca_nome(nome);
  GLuint t = cam && cam[0] ? tex_obter_larg(cam, r.w) : 0;
  if (!t) return 0;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, t, GFX_ARTE, 0, 0, 0, 0.0f, 0, 0, 0, a);
  return 1;
}

// Desenha a Linha Nuvio Sense D6 (uDcOk, 728 x 52 px): mantem superficie em
// repouso (Vidro/Solido, zero hex literal) e eleva brilho/aurora no foco, sem
// escala, para o texto nao perder nitidez. `t` move a aurora (6,25 s), a onda
// (5,5 s), o cintilar da malha (3,1 s), o cometa (7,4 s) e a gota (7,6 s).
static void desenharLinhaSense(float x, float y, float w, float a, float t, const PausaoCena *cena) {
  float f = senseFocoA;
  float cy = y + PAUSAO_SENSE_H * 0.5f;
  GfxRect r = { x, y, w, PAUSAO_SENSE_H };
  int vid = ajustes_vidro();
  float orbX, orbY;
  GfxRect orb;
  char engBuf[160];
  const char *msg;
  int alerta = senseAlerta;
  TxtLinha lNome, lMsg;
  float tx, maxMsgW;

  if (senseTexto[0]) {
    msg = senseTexto;
  } else if (cena && cena->engasgos >= 2) {
    snprintf(engBuf, sizeof engBuf, i18n("A reprodução engasgou %d vezes em %d minutos"),
             cena->engasgos, cena->engasgosMin > 0 ? cena->engasgosMin : 2);
    msg = engBuf;
    alerta = 1;
  } else {
    msg = i18n("Diagnóstico do Nuvio Sense");
  }

  if (a <= 0.004f) return;

  // Brilho azul em volta da linha no foco (P3 · Poses de foco): acompanha a
  // capsula inteira, 26 px de desfoque e 4 px abaixo. Uma passada, so em foco.
  if (f > 0.01f)
    gfx_sombra_caixa(r, r.h * 0.5f, 0.0f, 4.0f, 26.0f, senseTok(NV_C_SENSE_BLUE, 0.35f * f * a));

  // Superficie escura nos dois estados: o foco nao lava de branco (dono, 09/12).
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), ((vid ? 0.68f : 0.82f) + 0.14f * f) * a);

  // A luz azul entra pela esquerda e some antes do meio; a malha de pontos e o
  // fio da borda vem prontos numa textura (F11-07, tools/sense-linha.py).
  { float onda = 0.05f * plrOnda(t, 5.5f);
    float pos[4] = { 0.0f, 0.42f + onda, 0.66f + onda, 1.0f };
    float k = (1.0f + 1.0f * f) * (1.0f + 0.22f * plrOnda(t, 6.25f)) * a;
    unsigned cor[4] = { senseTok(NV_C_SENSE_BLUE, 0.21f * k), senseTok(NV_C_SENSE_BLUE, 0.05f * k),
                        senseTok(NV_C_SENSE_VIOLET, 0.02f * k), senseTok(NV_C_SENSE_VIOLET, 0.04f * k) };
    gfx_degrade(r, r.h * 0.5f, 1, 4, pos, cor); }
  plrLuzPassa(r, r.h * 0.5f, t, 7.4f, 110.0f, senseTok(NV_C_SENSE_BLUE, 0.22f + 0.14f * f), a);
  if (!senseArte("sense-malha", r, a * (1.0f - 0.12f * fabsf(plrOnda(t, 6.2f)))))
    gfx_anel(r, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_STROKE_SOFT) * a);
  if (f > 0.01f)
    gfx_anel(r, 0.5f, 1.5f, GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_66) * f * a);

  // Gota Nuvio Sense 26 px + brilho suave.
  orbX = r.x + 20.0f;
  orbY = cy - PAUSAO_SENSE_ORB * 0.5f;
  orb = (GfxRect){ orbX, orbY, PAUSAO_SENSE_ORB, PAUSAO_SENSE_ORB };
  gfx_rect((GfxRect){ orb.x - 8.0f, orb.y - 8.0f, orb.w + 16.0f, orb.h + 16.0f }, 0, GFX_SOMBRA,
           1.0f, 0, 0, 0.5f, GFX_TOK_RGB(NV_C_SENSE_BLUE), (0.35f + 0.25f * f) * a);
  if (!senseArte("sense-gota", orb, a)) {   // arte ainda carregando: a esfera de luz
    gfx_cor(orb, 0.5f, GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.94f * a);
    gfx_luz_canto(orb, 0.5f, 7.0f, 7.0f, 18.0f, GFX_TOK_RGB(NV_C_SENSE_CYAN), 0.85f * a);
    gfx_luz_canto(orb, 0.5f, 20.0f, 20.0f, 18.0f, GFX_TOK_RGB(NV_C_SENSE_MAGENTA), 0.76f * a);
  }

  if (t > 0.0f) {   // perola: a luz da a volta na gota
    float ang = t * 6.2831853f / 7.6f, vai = 0.5f - 0.5f * cosf(ang);
    gfx_luz_canto(orb, 0.5f, orb.w * (0.5f + 0.28f * sinf(ang)), orb.h * (0.5f - 0.28f * cosf(ang)),
                  orb.w * 0.55f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.30f * vai * a);
  }

  // Nome "Nuvio Sense".
  tx = orb.x + orb.w + 14.0f;
  lNome = txt_linha(TXT_PAPEL_BODY_L_STRONG, i18n("Nuvio Sense"), GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
  txt_desenhar_alpha(lNome, tx, cy - (float)lNome.h * 0.5f, (0.94f + 0.06f * f) * a);
  tx += (float)lNome.w + 12.0f;

  // Ponto de estado (NV_C_PRESSURE_WARN / token warn).
  { float dotD = 6.0f;
    float glowA = (alerta ? 0.60f : 0.35f) * (1.0f + 0.45f * plrOnda(t, 3.5f));
    gfx_rect((GfxRect){ tx - 4.0f, cy - dotD * 0.5f - 4.0f, dotD + 8.0f, dotD + 8.0f }, 0, GFX_SOMBRA,
             1.0f, 0, 0, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), glowA * a);
    gfx_cor((GfxRect){ tx, cy - dotD * 0.5f, dotD, dotD }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), a);
    tx += dotD + 10.0f; }

  // Texto de estado truncado antes do chevron.
  maxMsgW = (r.x + r.w - 44.0f) - tx;
  if (maxMsgW > 40.0f) {
    lMsg = txt_linha_corta(TXT_PAPEL_CAPTION, msg,
                           GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, maxMsgW);
    txt_desenhar_alpha(lMsg, tx, cy - (float)lMsg.h * 0.5f, (0.88f + 0.12f * f) * a);
  }

  // Chevron ">" a direita.
  gfx_icone((GfxRect){ r.x + r.w - 34.0f, cy - 9.0f, 18.0f, 18.0f },
            "pl_chevron-right", GFX_TOK_RGB(NV_C_TEXT_PRIMARY), (0.62f + 0.36f * f) * a);

  if (visivel) {
    ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroSenseFocar, ponteiroSenseAtivar, 0, 0);
  }
}

// Desenha UM comentario Trakt (fh5Fj) na coluna direita sem placa em repouso;
// no foco, a placa $glass-fg-38 (x1020..1844) e as setas < > surgem sem mover
// nenhuma quebra de linha.
static void desenharTextoComentario(const PcComentario *cm, int idx, int nCom,
                                    float x, float y, float w, float ca,
                                    float focoA, float progresso) {
  char cab[64], rodape[128], notaBuf[16], quote[PC_TEXTO + 16];
  TxtLinha lCab, lNota = {0}, lRod;
  float fA = focoA;
  float yQuote = y + 32.0f;
  float yRod = y + PAUSAO_COM_H - 22.0f;

  if (!cm || ca <= 0.004f) return;

  // Cabecalho: "Trakt · 2 de 6" + (< > no foco) a esquerda, "9/10" a direita.
  { char idxBuf[32];
    snprintf(idxBuf, sizeof idxBuf, i18n("%d de %d"), idx + 1, nCom);
    snprintf(cab, sizeof cab, "%s \xc2\xb7 %s", i18n("Trakt"), idxBuf); }
  lCab = txt_linha(TXT_PAPEL_CAPTION_STRONG, cab, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
  txt_desenhar_alpha(lCab, x, y, ca * (0.66f + 0.32f * fA));

  // Setas < > apenas no foco (sem deslocar texto ou quebras).
  if (nCom > 1 && fA > 0.01f) {
    float ax = x + (float)lCab.w + 12.0f;
    float ay = y + ((float)lCab.h - 16.0f) * 0.5f;
    GfxRect rAnt = { ax, ay, 16.0f, 16.0f };
    GfxRect rProx = { ax + 22.0f, ay, 16.0f, 16.0f };
    gfx_icone(rAnt, "pl_chevron-left", GFX_TOK_RGB(NV_C_TEXT_PRIMARY), ca * fA * 0.92f);
    gfx_icone(rProx, "pl_chevron-right", GFX_TOK_RGB(NV_C_TEXT_PRIMARY), ca * fA * 0.92f);
    if (visivel) {
      ponteiro_alvo(rAnt.x - 6.0f, rAnt.y - 6.0f, rAnt.w + 12.0f, rAnt.h + 12.0f,
                    ponteiroComFocar, ponteiroComPasso, -1, 0);
      ponteiro_alvo(rProx.x - 6.0f, rProx.y - 6.0f, rProx.w + 12.0f, rProx.h + 12.0f,
                    ponteiroComFocar, ponteiroComPasso, 1, 0);
    }
  }

  if (cm->nota > 0) {
    snprintf(notaBuf, sizeof notaBuf, "%d/10", cm->nota);
    lNota = txt_linha(TXT_PAPEL_CAPTION_STRONG, notaBuf, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    txt_desenhar_alpha(lNota, x + w - (float)lNota.w, y, ca * (0.72f + 0.26f * fA));
  }

  // Citacao em 2 linhas fixas.
  snprintf(quote, sizeof quote, "\xE2\x80\x9C%s\xE2\x80\x9D", cm->texto);
  agendaui_sinopse(TXT_PAPEL_BODY, quote, x, yQuote, w, 29.0f,
                   PAUSAO_COM_LINHAS, GFX_TOK_BYTES(NV_C_GLASS_FG), ca * 0.95f);

  // Rodape: "marcus.l · 214 curtidas · PT" + barra de timer a direita.
  { char curtBuf[48], langBuf[16] = "";
    snprintf(curtBuf, sizeof curtBuf, i18n("%d curtidas"), cm->curtidas);
    if (cm->lingua[0]) {
      char tag[8];
      size_t q;
      for (q = 0; q < sizeof tag - 1 && cm->lingua[q]; q++)
        tag[q] = (char)((cm->lingua[q] >= 'a' && cm->lingua[q] <= 'z') ? cm->lingua[q] - 32 : cm->lingua[q]);
      tag[q] = 0;
      snprintf(langBuf, sizeof langBuf, " \xc2\xb7 %s", tag);
    }
    snprintf(rodape, sizeof rodape, "%s \xc2\xb7 %s%s",
             cm->autor[0] ? cm->autor : "Trakt", curtBuf, langBuf);
    lRod = txt_linha_corta(TXT_PAPEL_CAPTION, rodape, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, w - 120.0f);
    txt_desenhar_alpha(lRod, x, yRod, ca * (0.62f + 0.34f * fA)); }

  if (nCom > 1) {
    float tw = 96.0f, th = 2.0f;
    float tx = x + w - tw, ty = yRod + (float)lRod.h * 0.5f - th * 0.5f;
    float p = anim_clamp(progresso, 0.0f, 1.0f);
    gfx_cor((GfxRect){ tx, ty, tw, th }, 0.5f, GFX_TOK_RGB(NV_C_STROKE_SOFT),
            GFX_TOK_A(NV_C_STROKE_SOFT) * ca);
    if (tw * p > 1.0f)
      gfx_cor((GfxRect){ tx, ty, tw * p, th }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), 0.88f * ca);
  }
}

static void pausao_desenharCorpo_(Uint32 agora, const PausaoCena *cena);
static void ponteiroSense(int i, int b) { (void)i; (void)b; if (visivel && temSense) { senseFoco = 1; comFoco = elFoco = 0; } }
static void ativarSense(int i, int b) { ponteiroSense(i, b); if (visivel && senseFoco) acaoPendente = PAUSAO_SENSE; }
#include "pausao_tv.inc"
int pausao_voltar(void) {
  if (!visivel || !ptvAtivo() || !ptvEmAmbiente()) return 0;
  ambOverride = -1;
  return 1;
}
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void pausao_desenhar(Uint32 agora, const PausaoCena *cena) {
  ESCALA_INI();
  pausao_desenharCorpo_(agora, cena);
  ESCALA_FIM();
}

static void pausao_desenharCorpo_(Uint32 agora, const PausaoCena *cena) {
  if (ptvAtivo()) { ptvDesenhar(agora, cena); return; }
  const CatItem *c;
  float luzT = pausaoLuzT(agora);
  float a = anim, sobe, altEsq = 0.0f, altDir = 0.0f, hSin = 0.0f, hMeta = 0.0f, lw = 0.0f, lh = 0.0f;
  float panelA, ambA, colEsqW, colDirX, colDirW;
  int duasColunas, semIlha;
  const char *marca, *sin;
  GLuint logo = 0;
  TxtLinha lEp = { 0 }, lFim = { 0 };   // lFim: ano e tempo que falta
  int temEp = 0, temCast, nCom, i;
  int nPessoas = 0, temConvidado = 0;
  PausaoPessoa pessoas[PAUSAO_ELENCO_MAX + NESTE_MAX];
  NesteElenco nel;
  NotasPlano notas;

  if (a <= 0.004f) return;
  if (visivel) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, ponteiroFicha, ponteiroFichaRetomar, 0, 0);
  // PELO TITULO, e nao so pelo indice (#190): uma troca de bloco entre o
  // pausao_atualizar e este desenho poe outro titulo na mesma posicao.
  { int idxVivo = cat_indice_vivo(idxItem, idItem);
    if (idxVivo < 0) return;
    idxItem = idxVivo; }
  c = cat_item(idxItem);
  if (!c) return;

  ambA = anim_clamp(ambAlfa, 0.0f, 1.0f);
  panelA = a * (1.0f - ambA);
  semIlha = semIlhaModo || (cena && cena->semIlha);

  // --- TELA AMBIENTE: a arte do titulo cobre o quadro congelado, PARADA ------
  if (ambA > 0.004f && c->backdrop[0]) {
    const char *arte = artehero_url(c);
    GLuint t = arte && arte[0] ? tex_obter_hero(arte) : 0;
    if (t) gfx_arte_cover((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, t, tex_aspecto(arte), 0, 0, ambA * a);
  }

  // --- VEUS P3 (sem divisor horizontal): veu de tela 30% Vidro / 42% Solido +
  // veu de borda 520 px e as sombras de leitura de P3, sem arestas visiveis no
  // quadro congelado, numa passada unica com dither. --------------------------
  { int vid = ajustes_vidro();
    unsigned veuTelaTok = vid ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    float baseA = GFX_TOK_A(veuTelaTok) * panelA;
    float bordaH = anim_mistura(PAUSAO_VEU_BORDA, 400.0f, ambA);
    float ponto = anim_mistura(0.45f, 0.55f, ambA);
    int direita = NV_TELA_W >= 1500.0f && (comProntos || (ajustes_pausa_elenco() && c->nElenco));
    plrVeuPausa(NV_TELA_W, NV_TELA_H, bordaH, baseA, ponto, a, panelA, direita); }

  // --- A PILULA DA ILHA diz "Pausado" (suprimida em P3-F10 sem Ilha ou sem relogio) ---
  if (visivel && !semIlha && ajustes_relogio_ligado() && !(cena && cena->temAviso)) {
    PlrIlhaPedido p;
    memset(&p, 0, sizeof p);
    p.icone = "aj_pause"; p.texto = i18n("Pausado");
    plrilha_pedir(&p);
  }

  // --- LOGO (usado tanto no P3 completo quanto no modo Ambiente) -------------
  marca = artehero_logo_sessao(c);
  logo = marca ? tex_obter_larg_qualquer(marca, 420) : 0;
  if (logo) {
    float ar = tex_aspecto(marca);
    lw = 384.0f; lh = ar > 0.0f ? lw / ar : 64.0f;
    if (lh > 64.0f) { lh = 64.0f; lw = lh * ar; }
  } else {
    lh = (float)txt_linha_corta(TXT_TITULO2, c->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, PAUSAO_LARG).h;
  }

  // --- MODO AMBIENTE (F11-09 · hcBxI): tela limpa + titulo base-esq + "Ver quadro" base-dir ---
  if (ambA > 0.004f) {
    float aa = a * ambA;
    float yAmbBase = NV_TELA_H - 123.0f;
    char infoAmb[280] = "";
    char t1[24] = "", d[24] = "";
    if (cena && cena->dur > 0.0f) {
      plrui_tempo(t1, sizeof t1, cena->pos);
      plrui_tempo(d, sizeof d, cena->dur);
    }
    if (epLinha[0] && t1[0]) snprintf(infoAmb, sizeof infoAmb, "%s \xc2\xb7 %s / %s", epLinha, t1, d);
    else if (epLinha[0])     snprintf(infoAmb, sizeof infoAmb, "%s", epLinha);
    else if (t1[0])          snprintf(infoAmb, sizeof infoAmb, "%s / %s", t1, d);

    // Logo + linha ep/tempo no canto inferior esquerdo.
    { float subH = infoAmb[0] ? 19.0f : 0.0f;
      float ly = yAmbBase - subH - (subH > 0.0f ? 10.0f : 0.0f) - lh * (logo ? 0.75f : 1.0f);
      if (logo) {
        gfx_rect((GfxRect){ PAUSAO_X, ly, lw * 0.75f, lh * 0.75f }, logo,
                 tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0,
                 GFX_TOK_RGB(NV_C_GLASS_FG), aa);
      } else {
        TxtLinha lt = txt_linha_corta(TXT_TITULO2, c->titulo, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, PAUSAO_LARG);
        txt_desenhar_alpha(lt, PAUSAO_X, ly, aa);
      }
      if (infoAmb[0]) {
        TxtLinha ls = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, infoAmb, GFX_TOK_BYTES(NV_C_GLASS_FG), 230, PAUSAO_LARG);
        txt_desenhar_alpha(ls, PAUSAO_X, yAmbBase - (float)ls.h, aa);
      } }

    { PlrAcaoTV ver = plrAcaoMedir("aj_eye", i18n("Ver quadro"), 1, NULL, 0);
      ver.largura = fminf(ver.largura, NV_TELA_W - PAUSAO_X * 2);
      GfxRect rp = plrAcaoDesenhar(ver, NV_TELA_W - PAUSAO_X - ver.largura, PAUSAO_ACOES_Y, aa);
      if (visivel && ambA > 0.5f) {
        ponteiro_alvo(rp.x, rp.y, rp.w, rp.h, NULL, ponteiroVerQuadro, 0, 0);
      } }
  }

  // Lista de acoes sempre atualizada para navegacao.
  nAcoes = 0;
  acaoLista[nAcoes++] = PAC_RETOMAR;
  if (cena && cena->temPerdi) acaoLista[nAcoes++] = PAC_PERDI;
  if (cena && cena->temMarcar) acaoLista[nAcoes++] = PAC_MARCAR;
  if (cena && cena->nCenas > 0) acaoLista[nAcoes++] = PAC_CENAS;
  if (ajustes_pausa_ambiente() && c->backdrop[0]) acaoLista[nAcoes++] = PAC_AMBIENTE;
  if (acaoIdx < 0) acaoIdx = 0;
  if (acaoIdx >= nAcoes) acaoIdx = nAcoes - 1;

  if (panelA <= 0.004f) return;

  // --- LAYOUT P3 COMPLETO (2 colunas quando tela virtual >= 1500 px) ---------
  duasColunas = (NV_TELA_W >= 1500.0f);
  colEsqW = duasColunas ? (PAUSAO_COL_DIR_X - PAUSAO_X - 44.0f) : PAUSAO_LARG;
  if (colEsqW > PAUSAO_LARG) colEsqW = PAUSAO_LARG;
  if (colEsqW > NV_TELA_W - 2.0f * PAUSAO_X) colEsqW = NV_TELA_W - 2.0f * PAUSAO_X;
  colDirX = PAUSAO_COL_DIR_X;
  colDirW = NV_TELA_W - PAUSAO_X - colDirX;

  // Notas D39 (bloco preservado para compatibilidade com tests/pausao_ratings.py).
  { int f, cru[EX_NFONTES];
    unsigned char querer[EX_NFONTES];
    float disp = PAUSAO_LARG;
    memset(cru, 0, sizeof cru);
    for (f = 0; f < EX_NFONTES; f++)
      querer[f] = epEp > 0 ? ajustes_nota_episodio(f) : ajustes_nota_titulo(f);
    if (!ajustes_pausa_notas()) {
      /* desligado nas Opcoes: sem fileira, sem pedido */
    } else if (epEp > 0) {
      // EPISODIO: so o que existe POR EPISODIO (IMDb e TMDB, no catalogo). A nota
      // da serie nao e a do episodio, e uma fonte sem nota nao aparece.
      int k;
      for (k = 0; k < cat_n_episodios(idxItem); k++) {
        const CatEp *ep = cat_episodio(idxItem, k);
        if (ep && ep->temporada == epTemp && ep->episodio == epEp) {
          cru[EX_IMDB] = ep->notaImdb;      // x10, como o IMDb do titulo
          cru[EX_TMDB] = ep->nota * 10;     // a escala do site (79 = 7,9 -> 790)
          break;
        }
      }
    } else {
      ExResumo r;
      if (idItem[0] && extras_resumo_obter(idItem, &r))
        for (f = 0; f < EX_NFONTES; f++) cru[f] = r.cru[f];
      if (!cru[EX_IMDB] && ajustes_mdblist_fonte(EX_IMDB) && c->imdb[0])
        cru[EX_IMDB] = imdbnota_obter(c->imdb, c->nota, !strcmp(c->tipo, "series"));
    }
    notasui_modo_icone(1);
    // O plano encaixa com o vao de 24; com o de 40 pode passar: aperta o espaco
    // ate caber (cai uma nota), em vez de juntar as que ficam.
    do {
      notasui_planejar(&notas, cru, disp, 0.0f, querer);
      disp -= 16.0f;
    } while (notas.n > 0 && notasui_ladrilhos(&notas, 0, 0, PAUSAO_NOTAS_VAO, 0, 0) > colEsqW);
    notasui_modo_icone(0); }

  // Mede altura da coluna esquerda (ep/meta -> logo -> notas D39 -> sinopse -> Linha Sense D6).
  if (epLinha[0] || (!strcmp(c->tipo, "movie") && c->meta[0])) {
    char ponto[384], restante[24], falta[80] = "", filme[96];
    const char *base = epLinha;
    char ano[5] = "";
    if (strspn(c->meta, "0123456789") == 4) snprintf(ano, sizeof ano, "%.4s", c->meta);
    // Filme (P3 · FILME): "Filme · 2017 · 2h 44m · faltam 1:31:20".
    if (!epLinha[0]) {
      char dur[40];
      metaDuracao(c->meta, dur, sizeof dur);
      snprintf(filme, sizeof filme, "%s%s%s%s%s", i18n("Filme"), ano[0] ? " · " : "", ano, dur[0] ? " · " : "", dur);
      base = filme;
    }
    int temAno = ano[0] && !strstr(base, ano);
    if (cena && cena->dur > 0.0f) {
      plrui_tempo(restante, sizeof restante, fmaxf(0, cena->dur - cena->pos));
      snprintf(falta, sizeof falta, i18n("faltam %s"), restante);
    }
    // So o titulo do episodio cede a linha longa; ano e "faltam" ficam (g0crIk).
    snprintf(ponto, sizeof ponto, "%s%s%s%s", temAno ? " · " : "", temAno ? ano : "",
             falta[0] ? " · " : "", falta);
    if (ponto[0]) lFim = txt_linha(TXT_PAPEL_CAPTION_STRONG, ponto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    lEp = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, base, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, colEsqW - (float)lFim.w);
    temEp = 1;
    altEsq += (float)lEp.h + 16.0f;
  } else if (c->meta[0]) {
    hMeta = 24.0f;
    altEsq += hMeta + 10.0f;
  }
  altEsq += lh;
  if (notas.n > 0) altEsq += 16.0f + PAUSAO_NOTAS_H;
  sin = epSinopse[0] ? epSinopse : c->sinopse;
  if (sin[0]) {
    hSin = sinopse_bloco_corta(TXT_PAPEL_BODY, sin, 0, 0, 0, -1.0f, 0.0f,
                               fminf(780, colEsqW), PAUSAO_LD_SIN, 0.0f, PAUSAO_SIN_LINHAS);
    altEsq += 16.0f + hSin;
  }
  altEsq += 16.0f + PAUSAO_SENSE_H; // Linha Nuvio Sense D6

  // Elenco + convidados + comentarios Trakt (coluna direita).
  for (i = 0; i < c->nElenco && i < PAUSAO_ELENCO_MAX; i++) {
    if (!c->elenco[i].nome[0]) continue;
    pessoas[nPessoas].nome = c->elenco[i].nome;
    pessoas[nPessoas].papel = c->elenco[i].papel;
    pessoas[nPessoas].foto = c->elenco[i].foto;
    pessoas[nPessoas].convidado = 0;
    nPessoas++;
  }
  if (epEp > 0 && ajustes_pausa_elenco() && idItem[0] &&
      (nPessoas > 0 || nesteProntoSubida) &&
      neste_estado(idItem, epTemp, epEp, &nel) == NESTE_PRONTO && nel.n > 0) {
    for (i = 0; i < nel.n && nPessoas < PAUSAO_ELENCO_MAX + NESTE_MAX; i++) {
      int dup = 0, q;
      if (!nel.p[i].nome[0]) continue;
      for (q = 0; q < nPessoas; q++)
        if (nomesIguais(pessoas[q].nome, nel.p[i].nome)) { dup = 1; break; }
      if (dup) continue;
      pessoas[nPessoas].nome = nel.p[i].nome;
      pessoas[nPessoas].papel = nel.p[i].personagem[0] ? nel.p[i].personagem : i18n("Convidado");
      pessoas[nPessoas].foto = "";
      pessoas[nPessoas].convidado = 1;
      nPessoas++;
      temConvidado = 1;
    }
  }
  temCast = nPessoas > 0 && ajustes_pausa_elenco() && duasColunas;
  nCom = (comProntos && duasColunas) ? pausacom_n() : 0;
  ultimoNCom = nCom;
  if (nCom <= 1) {
    if (focoZona == PAUSAO_FOCO_COM) focoZona = PAUSAO_FOCO_ACOES;
    comManual = -1;
  }
  if (nCom > 0) altDir += PAUSAO_COM_H;
  if (temCast)  altDir += (nCom > 0 ? 36.0f : 0.0f) + 20.0f + 14.0f + PAUSAO_CARTA_H;

  // Sobe 24 px entrando no modo normal; 0 px no modo reduzido (fade 120 ms).
  sobe = pausaoReduzido() ? 0.0f : (1.0f - a) * (float)NV_MOTION_ENTER_DY;

  // --- COLUNA ESQUERDA (x96, ancorada acima da barra) ------------------------
  { float y = PAUSAO_COL_BASE - (duasColunas ? 44.0f : 0) - altEsq + sobe;
    float senseW = PAUSAO_SENSE_W < colEsqW ? PAUSAO_SENSE_W : colEsqW;
    if (y < 96.0f) y = 96.0f;

    if (temEp) {
      txt_desenhar_alpha(lEp, PAUSAO_X, y, panelA);
      if (lFim.w > 0) txt_desenhar_alpha(lFim, PAUSAO_X + (float)lEp.w, y, panelA);
      y += (float)lEp.h + 16.0f;
    } else if (hMeta > 0.0f) {
      metaPontos(c->meta, PAUSAO_X, y, colEsqW, panelA);
      y += hMeta + 10.0f;
    }

    if (logo) {
      gfx_rect((GfxRect){ PAUSAO_X, y, lw, lh }, logo,
               tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0,
               GFX_TOK_RGB(NV_C_GLASS_FG), panelA);
    } else {
      txt_desenhar_alpha(txt_linha_corta(TXT_TITULO2, c->titulo,
                                         GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, colEsqW),
                         PAUSAO_X, y, panelA);
    }
    y += lh;

    if (notas.n > 0) {
      y += 16.0f;
      notasui_modo_icone(1);
      notasui_ladrilhos(&notas, PAUSAO_X, y + PAUSAO_NOTAS_H * 0.5f, PAUSAO_NOTAS_VAO, 1, panelA);
      notasui_modo_icone(0);
      y += PAUSAO_NOTAS_H;
    }
    if (hSin > 0.0f) {
      y += 16.0f;
      sinopse_bloco_corta(TXT_PAPEL_BODY, sin, GFX_TOK_BYTES(NV_C_GLASS_FG),
                          PAUSAO_X, y, fminf(780, colEsqW), PAUSAO_LD_SIN, panelA * 0.88f, PAUSAO_SIN_LINHAS);
      y += hSin;
    }

    // Linha Nuvio Sense D6 (uDcOk), abaixo da sinopse.
    y += 16.0f;
    desenharLinhaSense(PAUSAO_X, y, senseW, panelA, luzT, cena); }

  // --- COLUNA DIREITA (x1040..1824): Comentario Trakt + Elenco ---------------
  if (duasColunas && (nCom > 0 || temCast)) {
    float y = PAUSAO_COL_BASE - altDir + sobe;
    if (y < 120.0f) y = 120.0f;

    // COMENTARIO DO TRAKT (fh5Fj): sem placa em repouso; placa $glass-fg-38 em
    // x1020..1844 + < > apenas no foco sem deslocar quebras; rotacao 6500 ms /
    // crossfade 350 ms.
    if (nCom > 0) {
      Uint32 t = agora - comT0;
      int k = (comManual >= 0 && comManual < nCom)
              ? comManual
              : (int)((t / PAUSAO_COM_MS) % (Uint32)nCom);
      float prog = (comManual < 0 && nCom > 1)
                   ? (float)(t % PAUSAO_COM_MS) / (float)PAUSAO_COM_MS
                   : 1.0f;
      PcComentario cmAtual, cmAnt;
      comAtualVisivel = k;
      if (comCurIdx < 0) { comCurIdx = k; comFade = 1.0f; }
      else if (k != comCurIdx) iniciarTrocaComentario(k);

      // Placa de foco expandida 20 px para fora (x1020..1844) sem mover texto.
      if (comFocoA > 0.01f) {
        GfxRect placa = { colDirX - 20.0f, y - 16.0f, colDirW + 40.0f, PAUSAO_COM_H + 28.0f };
        float rPlaca = (float)NV_R_TILE / placa.h, fa = comFocoA * panelA;
        sombraEmVolta(placa, 8.0f, 40.0f, senseTok(NV_C_FLOW00_SHADOW, 0.55f * fa));
        if (ajustes_vidro())
          gfx_cor(placa, rPlaca, GFX_TOK_RGB(NV_C_GLASS_BG), 0.54f * comFocoA * panelA);
        else
          gfx_cor(placa, rPlaca, GFX_TOK_RGB(NV_C_SOLID_CHIP), comFocoA * panelA);
        { // Luz que sobe da base da placa (u_sheen 0,12 no Vidro e 0,08 no Solido).
          float pos[4] = { 0.0f, 0.30f, 0.90f, 1.0f };
          unsigned cor[4] = { senseTok(NV_C_GLASS_FG, 0.0f), senseTok(NV_C_GLASS_FG, 0.008f * fa),
                              senseTok(NV_C_GLASS_FG, 0.085f * fa), senseTok(NV_C_GLASS_FG, 0.075f * fa) };
          gfx_degrade(placa, (float)NV_R_TILE, 0, 4, pos, cor); }
        gfx_anel(placa, rPlaca, 1.0f, GFX_TOK_RGB(NV_C_GLASS_FG_45),
                 GFX_TOK_A(NV_C_GLASS_FG_45) * comFocoA * panelA);
        plrLuzPassa(placa, (float)NV_R_TILE, luzT, ajustes_vidro() ? 18.0f : 21.0f, 220.0f,
                    NV_C_GLASS_CHIP, comFocoA * panelA);
      }

      if (visivel && nCom > 1) {
        ponteiro_alvo(colDirX - 20.0f, y - 16.0f, colDirW + 40.0f, PAUSAO_COM_H + 28.0f,
                      ponteiroComFocar, NULL, 0, 0);
      }

      if (comFade < 0.99f && comAntIdx >= 0 && comAntIdx != comCurIdx &&
          pausacom_obter(comAntIdx, &cmAnt)) {
        desenharTextoComentario(&cmAnt, comAntIdx, nCom, colDirX, y, colDirW,
                                panelA * (1.0f - comFade), comFocoA, prog);
      }
      if (pausacom_obter(k, &cmAtual)) {
        desenharTextoComentario(&cmAtual, k, nCom, colDirX, y, colDirW,
                                panelA * comFade, comFocoA, prog);
      }
      y += PAUSAO_COM_H + (temCast ? 36.0f : 0.0f);
    }

    // ELENCO (h2AjM5): 5 discos na coluna direita, iniciais de 2 letras (YV), nunca recebe foco.
    if (temCast) {
      int maxVis = nPessoas < PAUSAO_ELENCO_VIS ? nPessoas : PAUSAO_ELENCO_VIS;
      float passo = (colDirW + 26.0f) / (float)PAUSAO_ELENCO_VIS;
      TxtLinha titulo = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG,
          i18n(temConvidado || epEp > 0 ? "Elenco e participações" : "Elenco"),
          GFX_TOK_BYTES(NV_C_GLASS_FG), 255, colDirW);
      txt_desenhar_alpha(titulo, colDirX, y, panelA);
      y += 20.0f + 14.0f;
      for (i = 0; i < maxVis; i++) {
        const char *nome = pessoas[i].nome, *foto = pessoas[i].foto, *papel = pessoas[i].papel;
        float x = colDirX + (float)i * passo;
        // O último papel pode ocupar o respiro até a margem segura da TV.
        float cw = i + 1 == maxVis ? NV_TELA_W - NV_SP_TV_SAFE - x : passo - 12.0f;
        GfxRect av = { x, y, PAUSAO_FOTO, PAUSAO_FOTO };
        GLuint tf;
        if (!nome[0]) continue;
        tf = foto[0] ? tex_obter_larg(foto, PAUSAO_FOTO) : 0;
        if (tf) {
          gfx_tex_aspect_atual = tex_aspecto(foto);
          gfx_rect(av, tf, GFX_AVATAR, 0, 0, 0, 0.0f, 0, 0, 0, panelA);
          gfx_tex_aspect_atual = 0.0f;
        } else {
          char ini[12] = {0};
          if (ajustes_vidro())
            gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), 0.38f * panelA);
          else
            gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_SOLID_SEG), panelA);   // disco da prancha: media do degrade
          gfx_anel(av, 0.5f, 1.0f, GFX_TOK_RGB(NV_C_STROKE_SOFT),
                   GFX_TOK_A(NV_C_STROKE_SOFT) * 0.7f * panelA);
          plrLuzPassa(av, av.h * 0.5f, luzT, ajustes_vidro() ? 18.0f : 21.0f, av.w * 0.7f, NV_C_GLASS_CHIP, panelA);
          pausao_iniciais(nome, ini, sizeof ini);
          { TxtLinha li = txt_linha(TXT_G18M, ini, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
            txt_desenhar_alpha(li, av.x + (av.w - (float)li.w) * 0.5f,
                               av.y + (av.h - (float)li.h) * 0.5f, panelA * 0.90f); }
        }
        { TxtLinha ln = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, nome, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, cw);
          txt_desenhar_alpha(ln, x, y + PAUSAO_FOTO + 10.0f, panelA); }
        if (papel && papel[0]) {
          TxtLinha lp = txt_linha_corta(TXT_PAPEL_CAPTION, papel,
                                        GFX_TOK_BYTES(NV_C_GLASS_FG), 255, cw);
          txt_desenhar_alpha(lp, x, y + PAUSAO_FOTO + 10.0f + 24.0f, panelA * GFX_TOK_A(NV_C_GLASS_FG_66));
        }
      }
    }
  }

  // --- BARRA O6ZZHA (x96..1824, acima das acoes, sem foco no P3) -------------
  if (cena && cena->dur > 0.0f) {
    float yBarra = PAUSAO_BARRA_Y;
    if (cena->barra) {
      cena->barra(PAUSAO_X, yBarra, NV_TELA_W - 2.0f * PAUSAO_X, panelA);
    } else {
      plrui_barra(PAUSAO_X, yBarra, NV_TELA_W - 2.0f * PAUSAO_X,
                  cena->pos / cena->dur, 0.0f, 0, NULL, 0, panelA);
      if (cena->marcas && cena->nMarcas > 0)
        plrui_barra_marcas(PAUSAO_X, yBarra, NV_TELA_W - 2.0f * PAUSAO_X,
                           0, cena->marcas, cena->nMarcas, panelA);
    }
  }

  // A barra e as acoes permanecem na mesma posicao durante a transicao P1 → P3.
  { float ax = PAUSAO_X, livre = NV_TELA_W - 2 * PAUSAO_X;
    PlrAcaoTV tv[PAC_N];
    char contagem[16];
    snprintf(contagem, sizeof contagem, "%d", cena ? cena->nCenas : 0);
    if (cena && cena->dur > 0) {
      char total[24];
      plrui_tempo(total, sizeof total, cena->dur);
      livre -= txt_largura(TXT_PAPEL_BODY_L, total) + txt_largura(TXT_PAPEL_BODY, total) + 84;
    }
    for (i = 0; i < nAcoes; ++i) {
      float f = acaoFoco[i];
      switch (acaoLista[i]) {
        case PAC_PERDI: tv[i] = plrAcaoMedir("aj_sparkles", i18n("O que eu perdi?"), f, NULL, 0); break;
        case PAC_MARCAR:
          tv[i] = cena && cena->cenaMarcada ? plrAcaoMedir("pl_bookmark-f", i18n("Cena marcada"), f, i18n("Enviar"), 1)
                                           : plrAcaoMedir("pl_bookmark", i18n("Marcar cena"), f, NULL, 0);
          break;
        case PAC_CENAS: tv[i] = plrAcaoMedir("pl_clapperboard", i18n("Cenas"), f, contagem, 0); break;
        case PAC_AMBIENTE: tv[i] = plrAcaoMedir("aj_image", i18n("Ambiente"), f, NULL, 0); break;
        default: tv[i] = plrAcaoMedir("pl_play-f", i18n("Continuar"), f, NULL, 0); break;
      }
    }
    plrAcaoEncaixar(tv, nAcoes, livre, PAUSAO_ACOES_GAP);
    for (i = 0; i < nAcoes; ++i) {
      tv[i].pulso = plrOnda(luzT, 3.1f);
      GfxRect rp = plrAcaoDesenhar(tv[i], ax, PAUSAO_ACOES_Y, panelA);
      if (visivel) ponteiro_alvo(rp.x, rp.y, rp.w, rp.h, ponteiroAcaoFocar, ponteiroAcaoAtivar, i, 0);
      ax += rp.w + PAUSAO_ACOES_GAP;
    } }

  // --- TEMPO (18:42 / 57:10) alinhado a direita na linha das acoes -----------
  if (cena && cena->dur > 0.0f) {
    char t1[24], t2[32], d[24];
    plrui_tempo(t1, sizeof t1, cena->pos);
    plrui_tempo(d, sizeof d, cena->dur);
    snprintf(t2, sizeof t2, "/ %s", d);
    { TxtLinha l2 = txt_linha(TXT_PAPEL_BODY, t2, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      TxtLinha l1 = txt_linha(TXT_PAPEL_BODY_L, t1, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      float xr = NV_TELA_W - PAUSAO_X - (float)l2.w;
      float timeY = PAUSAO_ACOES_Y + (PLR_ACAO_H - (float)l1.h) * 0.5f;
      txt_desenhar_alpha(l2, xr, timeY + l1.h - l2.h, panelA * GFX_TOK_A(NV_C_GLASS_FG_66));
      txt_desenhar_alpha(l1, xr - 6.0f - (float)l1.w, timeY, panelA); }
  }
}
