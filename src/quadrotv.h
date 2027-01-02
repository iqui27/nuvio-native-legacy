// Trilha curta de bancada. Somente a thread de desenho escreve e le.
// Sem relogio, alocacao ou E/S dentro desta estrutura. Os carimbos usam
// o mesmo contador SDL da aplicacao, inclusive em quadros sem SwapWindow.
#ifndef NV_QUADROTV_H
#define NV_QUADROTV_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL_events.h>

#ifndef NV_LAB_QUADRO_TV_CAP
#define NV_LAB_QUADRO_TV_CAP 512
#endif
#if NV_LAB_QUADRO_TV_CAP < 2
#error A trilha precisa de ao menos dois quadros
#endif
enum { QTV_CAP = NV_LAB_QUADRO_TV_CAP };
enum { QTV_CORTE = 1, QTV_SWAP = 2, QTV_PULOU = 4, QTV_ESPERA = 8 };

typedef struct {
  uint64_t id, inicio, primeira, tecla, entrou, saiu, espera, fim;
  uint64_t preTroca, vigia, monoNs, janela;
  unsigned teclas, flags, contexto;
  int w, h, uploads, pendentes;
  long bytes;
  const char *tela; // apenas identificador estatico de app_tela_nome ou "descanso"
  double eventos, bomba, atualiza, prepara, limpa, desenho, auxiliar, antesBomba;
} QtvQuadro;

typedef struct {
  uint64_t quadros, teclas, sessao;
  unsigned suspenso;
  QtvQuadro dados[QTV_CAP];
} Qtv;

static inline QtvQuadro *qtv_iniciar(Qtv *q, uint64_t agora) {
  QtvQuadro *a = &q->dados[q->quadros % QTV_CAP];
  *a = (QtvQuadro){.id = ++q->quadros, .inicio = agora};
  if (q->suspenso) a->flags |= QTV_CORTE;
  return a;
}

// Ignorar inclusive quadros intermediarios em que a janela segue oculta.
// O sistema e a janela podem entregar os sinais em ordens diferentes.
static inline void qtv_evento(Qtv *q, QtvQuadro *a, const SDL_Event *e) {
  enum { APLICACAO = 1, JANELA = 2, AVISO = 4 };
  switch (e->type) {
    case SDL_APP_WILLENTERBACKGROUND: q->suspenso |= AVISO; break;
    case SDL_APP_DIDENTERBACKGROUND: q->suspenso |= APLICACAO; break;
    case SDL_APP_WILLENTERFOREGROUND: break;
    case SDL_APP_DIDENTERFOREGROUND:
      q->suspenso &= ~(APLICACAO | AVISO);
#ifdef NV_TPK
      // No .tpk a pausa pode ocorrer em appEsperaVez, dentro da troca
      // anterior. O fio so ve o evento SDL quando recupera a superficie.
      if (a->id > 1) {
        QtvQuadro *anterior = &q->dados[(a->id - 2) % QTV_CAP];
        if (anterior->flags & QTV_SWAP) anterior->flags |= QTV_CORTE;
      }
#endif
      break;
    case SDL_WINDOWEVENT:
      switch (e->window.event) {
        case SDL_WINDOWEVENT_HIDDEN:
        case SDL_WINDOWEVENT_MINIMIZED:
        case SDL_WINDOWEVENT_FOCUS_LOST: q->suspenso |= JANELA; break;
        case SDL_WINDOWEVENT_SHOWN:
        case SDL_WINDOWEVENT_RESTORED: q->suspenso &= ~JANELA; break;
        case SDL_WINDOWEVENT_FOCUS_GAINED:
#ifdef NV_ANDROID
          // nativeCheckpoint antecipa a pausa em onPause. Se o foco volta
          // antes de onStop, o SDL nao passa por DIDENTERFOREGROUND.
          // APLICACAO continua bloqueando uma parada ja confirmada.
          q->suspenso &= ~AVISO;
#endif
          q->suspenso &= ~JANELA;
          break;
        case SDL_WINDOWEVENT_RESIZED:
        case SDL_WINDOWEVENT_SIZE_CHANGED: break;
        default: return;
      }
      break;
    default: return;
  }
  a->flags |= QTV_CORTE;
}

// Conta apenas as entregas do laco SDL a app_evento. Nunca guardar a tecla.
// Uma entrega nao estabelece que o destino aceitou ou desenhou a mudanca.
static inline void qtv_tecla(Qtv *q, QtvQuadro *a, uint64_t agora) {
  ++q->teclas;
  if (!a->teclas++) {
    a->primeira = q->teclas;
    a->tecla = agora;
  }
}

static inline void qtv_esperou(QtvQuadro *a, uint64_t de, uint64_t ate) {
  if (ate < de) a->flags |= QTV_CORTE;
  else a->espera += ate - de;
  a->flags |= QTV_ESPERA;
}

static inline const QtvQuadro *qtv_ler(const Qtv *q, uint64_t id) {
  if (!id || id > q->quadros || q->quadros - id >= QTV_CAP) return NULL;
  return &q->dados[(id - 1) % QTV_CAP];
}

static inline int qtv_cena(const char *tela) {
  static const char *const ids[] = {
    "home", "menu", "detalhe", "player", "ajustes", "busca", "guia",
    "fontes", "faixas", "episodios", "escolha-perfil", "descanso",
    "login", "explorar", "biblioteca", "perfil", "diagnostico", "social",
    "addons", "agenda", "livetv-diag", "plugins", "caca", "esportes",
    "diario", "sense", "salvos"
  };
  if (tela)
    for (unsigned i = 0; i < sizeof ids / sizeof *ids; ++i)
      if (!strcmp(tela, ids[i])) return (int)i + 1;
  return 0;
}

// Retorno em microssegundos. -1 identifica uma medida ausente. O intervalo
// so vale em swaps consecutivos da mesma superficie sem suspensao.
static inline long long qtv_us(uint64_t de, uint64_t ate, uint64_t hz) {
  if (!hz || ate < de) return -1;
  double us = (double)(ate - de) * 1.0e6 / (double)hz + 0.5;
  return us < (double)INT64_MAX ? (long long)us : -1;
}

static inline long long qtv_intervalo(const QtvQuadro *p, const QtvQuadro *a, uint64_t hz) {
  if (!p || !(p->flags & QTV_SWAP) || !(a->flags & QTV_SWAP) ||
      (a->flags & QTV_CORTE) || a->id != p->id + 1 ||
      a->contexto != p->contexto || a->w != p->w || a->h != p->h) return -1;
  return qtv_us(p->saiu, a->saiu, hz);
}

// No encerramento, fora do laco. Unidades inteiras evitam a virgula decimal.
// "limpa" mede glClear e ja faz parte de "prepara".
static inline int qtv_linha(char *s, size_t n, const QtvQuadro *p, const QtvQuadro *a, uint64_t hz) {
  int troca = (a->flags & QTV_SWAP) != 0;
  int legivel = !(a->flags & QTV_CORTE) && a->teclas && troca &&
                a->tecla >= a->inicio && a->tecla <= a->entrou;
  int k = snprintf(s, n,
      "[qtv1] %llu,%d,%u,%u,%d,%d,%llu,%u,%lld,%lld,%lld,%lld,%lld,"
      "%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%d,%ld,%d,%.0f,"
      "%lld,%lld,%llu,%lld",
      (unsigned long long)a->id, qtv_cena(a->tela), a->contexto, a->flags, a->w, a->h,
      (unsigned long long)a->primeira, a->teclas,
      qtv_intervalo(p, a, hz), qtv_us(a->inicio, a->fim, hz),
      troca ? qtv_us(a->entrou, a->saiu, hz) : -1, qtv_us(0, a->espera, hz),
      legivel ? qtv_us(a->tecla, a->saiu, hz) : -1,
      a->eventos * 1000, a->bomba * 1000, a->atualiza * 1000, a->prepara * 1000,
      a->limpa * 1000, a->desenho * 1000, a->auxiliar * 1000,
      a->uploads, a->bytes, a->pendentes, a->antesBomba * 1000,
      qtv_us(0, a->preTroca, hz), qtv_us(0, a->vigia, hz),
      (unsigned long long)a->monoNs, qtv_us(0, a->janela, hz));
  return k > 0 && (size_t)k < n;
}

static inline int qtv_escrever(FILE *f, const Qtv *q, uint64_t hz) {
  uint64_t de = q->quadros < QTV_CAP ? 1 : q->quadros - QTV_CAP + 1;
  char linha[512];
  const QtvQuadro *p = NULL;
  if (fprintf(f, "[qtv1] inicio %llu %llu %llu %d 28\n", (unsigned long long)de,
              (unsigned long long)q->quadros, (unsigned long long)hz, QTV_CAP) < 0) return 0;
  for (uint64_t i = de - 1; i < q->quadros; ++i) {
    const QtvQuadro *a = qtv_ler(q, i + 1);
    if (!a || !qtv_linha(linha, sizeof linha, p, a, hz) ||
        fprintf(f, "%s\n", linha) < 0) return 0;
    p = a;
  }
  return fputs("[qtv1] fim\n", f) >= 0 && fflush(f) == 0 && !ferror(f);
}

#ifdef NV_ANDROID
// O leitor de stdout pode morrer com o processo antes de drenar as 514
// linhas. Publicar um arquivo completo no cache privado ao sair do laco.
static inline int qtv_arquivo(const Qtv *q, uint64_t hz, const char *dir) {
  char destino[1024], temp[1032];
  if (!dir || !*dir || !q->sessao) return 0;
  int n = snprintf(destino, sizeof destino, "%s/quadrotv.log", dir);
  if (n < 1 || (size_t)n >= sizeof destino) return 0;
  snprintf(temp, sizeof temp, "%s.tmp", destino);
  FILE *f = fopen(temp, "wb");
  if (!f) return 0;
  int ok = fprintf(f, "[qtv1] arquivo %llu\n", (unsigned long long)q->sessao) >= 0 &&
           qtv_escrever(f, q, hz);
  if (fclose(f) == 0 && ok && rename(temp, destino) == 0) return 1;
  remove(temp);
  return 0;
}
#endif

static inline void qtv_publicar(const Qtv *q, uint64_t hz) {
#ifdef NV_ANDROID
  if (qtv_arquivo(q, hz, getenv("NUVIO_CACHE_ROOT"))) {
    printf("[qtv1-arquivo] fim %llu %llu\n",
           (unsigned long long)q->sessao, (unsigned long long)q->quadros);
    fflush(stdout);
    return;
  }
#endif
  if (!qtv_escrever(stdout, q, hz)) fputs("[qtv1-erro] escrita incompleta\n", stderr);
}
#endif
