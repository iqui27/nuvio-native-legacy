// Casos que nao podem misturar tempo de desenho, apresentacao e espera.
#include "quadrotv.h"
#include <assert.h>

static Qtv serie;

#ifdef NV_ANDROID
// O onPause da Activity publica um checkpoint mesmo quando o Android
// devolve o foco antes de onStop. Nesse caso o SDL nao retoma a aplicacao.
static void pausa_android(void) {
  static Qtv q;
  for (int parou = 0; parou <= 1; ++parou) {
    SDL_Event e = { .type = SDL_APP_WILLENTERBACKGROUND };
    QtvQuadro *a = qtv_iniciar(&q, 10);
    assert(!a->flags);
    qtv_evento(&q, a, &e);
    e.type = SDL_WINDOWEVENT;
    e.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    qtv_evento(&q, a, &e);
    if (parou) {
      e.type = SDL_APP_DIDENTERBACKGROUND;
      qtv_evento(&q, a, &e);
      // O segundo checkpoint nao pode apagar a parada confirmada.
      e.type = SDL_APP_WILLENTERBACKGROUND;
      qtv_evento(&q, a, &e);
    }
    assert(a->flags == QTV_CORTE);
    assert(qtv_iniciar(&q, 11)->flags == QTV_CORTE);
    e.type = SDL_WINDOWEVENT;
    e.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
    a = qtv_iniciar(&q, 12);
    qtv_evento(&q, a, &e);
    assert(a->flags == QTV_CORTE);
    if (parou) {
      assert(qtv_iniciar(&q, 13)->flags == QTV_CORTE);
      e.type = SDL_APP_DIDENTERFOREGROUND;
      qtv_evento(&q, qtv_iniciar(&q, 14), &e);
    }
    assert(!qtv_iniciar(&q, 15)->flags);
  }
}
#endif

static void ciclo(void) {
#ifdef NV_ANDROID
  pausa_android();
#endif
  static Qtv q;
  SDL_Event e = { .type = SDL_WINDOWEVENT };
  const unsigned char idas[] = { SDL_WINDOWEVENT_HIDDEN, SDL_WINDOWEVENT_MINIMIZED, SDL_WINDOWEVENT_FOCUS_LOST };
  const unsigned char voltas[] = { SDL_WINDOWEVENT_SHOWN, SDL_WINDOWEVENT_FOCUS_GAINED, SDL_WINDOWEVENT_RESTORED };
  for (unsigned i = 0; i < 3; ++i) {
    QtvQuadro *a = qtv_iniciar(&q, 0);
    assert(!a->flags);
    e.window.event = idas[i];
    qtv_evento(&q, a, &e);
    assert(a->flags == QTV_CORTE);
    a = qtv_iniciar(&q, 1);
    assert(a->flags == QTV_CORTE);
    e.window.event = voltas[i];
    qtv_evento(&q, a, &e);
    assert(a->flags == QTV_CORTE);
  }
  QtvQuadro *a = qtv_iniciar(&q, 4);
  assert(!a->flags);
  e.window.event = SDL_WINDOWEVENT_RESIZED;
  qtv_evento(&q, a, &e);
  assert(a->flags == QTV_CORTE);
  e.type = SDL_APP_WILLENTERBACKGROUND;
  qtv_evento(&q, a, &e);
  e.type = SDL_WINDOWEVENT;
  e.window.event = SDL_WINDOWEVENT_SHOWN;
  qtv_evento(&q, a, &e);
  assert(qtv_iniciar(&q, 5)->flags == QTV_CORTE);
  e.type = SDL_APP_DIDENTERFOREGROUND;
  qtv_evento(&q, qtv_iniciar(&q, 6), &e);
  a = qtv_iniciar(&q, 7);
  assert(!a->flags);
  a->flags = QTV_SWAP;
  QtvQuadro *b = qtv_iniciar(&q, 8);
  qtv_evento(&q, b, &e);
  assert(b->flags == QTV_CORTE);
#ifdef NV_TPK
  assert(a->flags == (QTV_SWAP | QTV_CORTE));
#else
  assert(a->flags == QTV_SWAP);
#endif
}

static void cobrir(void) {
  serie.sessao = 12003;
  assert(qtv_us(100, 100, 3) == 0);
  assert(qtv_us(0, 1, 3) == 333333);
  assert(qtv_us(UINT64_MAX - 1, UINT64_MAX, 1000000) == 1);
  assert(qtv_us(0, UINT64_MAX, 1) == -1);
  assert(qtv_us(1, 0, 1) == -1 && qtv_us(1, 2, 0) == -1);
  assert(qtv_ler(&serie, 0) == NULL && qtv_ler(&serie, 1) == NULL);
  assert(!qtv_cena(NULL) && !qtv_cena("identificador de fora"));
  assert(qtv_cena("descanso") == 12 && qtv_cena("login") == 13);
#ifdef NV_ANDROID
  char longo[1100];
  memset(longo, 'x', sizeof longo - 1);
  longo[sizeof longo - 1] = 0;
  assert(!qtv_arquivo(&serie, 1, NULL) && !qtv_arquivo(&serie, 1, ""));
  assert(!qtv_arquivo(&serie, 1, longo));
#endif
  for (uint64_t i = 1; i <= 2 * QTV_CAP + 3; ++i) {
    QtvQuadro *a = qtv_iniciar(&serie, i * 100);
    assert(a->id == i && a->inicio == i * 100 && !a->flags && !a->teclas && !a->espera);
    qtv_tecla(&serie, a, a->inicio + 1);
    qtv_tecla(&serie, a, a->inicio + 2);
    assert(a->primeira == 2 * i - 1 && a->teclas == 2 && a->tecla == a->inicio + 1);
    qtv_esperou(a, 10, 21);
    qtv_esperou(a, 22, 23);
    assert(a->espera == 12 && a->flags == QTV_ESPERA);
    qtv_esperou(a, 23, 22);
    assert(a->espera == 12 && a->flags == (QTV_ESPERA | QTV_CORTE));
  }
  assert(!qtv_ler(&serie, serie.quadros - QTV_CAP));
  assert(!qtv_ler(&serie, serie.quadros + 1));
  for (uint64_t i = serie.quadros - QTV_CAP + 1; i <= serie.quadros; ++i)
    assert(qtv_ler(&serie, i)->id == i && qtv_ler(&serie, i)->inicio == i * 100);
}

static void intervalos(void) {
  QtvQuadro ant = {.id = 4, .flags = QTV_SWAP, .saiu = 100};
  QtvQuadro a = {.id = 5, .inicio = 110, .entrou = 121, .saiu = 129, .fim = 138,
                 .flags = QTV_SWAP, .tela = "home", .tecla = 114, .primeira = 32, .teclas = 2,
                 .eventos = .005, .bomba = .001, .atualiza = .001, .prepara = .002,
                 .limpa = .001, .desenho = .001, .auxiliar = .001, .uploads = 1,
                 .bytes = 2000000, .pendentes = 3};
  char s[512];
  qtv_esperou(&a, 130, 138);
  assert(qtv_intervalo(&ant, &a, 1000000) == 29);
  assert(!qtv_linha(s, 10, &ant, &a, 1000000));
  assert(qtv_linha(s, sizeof s, &ant, &a, 1000000));
  assert(!strcmp(s, "[qtv1] 5,1,0,10,0,0,32,2,29,28,8,8,15,5,1,1,2,1,1,1,1,2000000,3,0,0,0,0,0"));
  assert(qtv_intervalo(NULL, &a, 1000000) == -1);
  ++a.contexto; assert(qtv_intervalo(&ant, &a, 1000000) == -1); --a.contexto;
  ++a.w; assert(qtv_intervalo(&ant, &a, 1000000) == -1); --a.w;
  ++a.h; assert(qtv_intervalo(&ant, &a, 1000000) == -1); --a.h;
  ++a.id; assert(qtv_intervalo(&ant, &a, 1000000) == -1); --a.id;
  a.flags |= QTV_CORTE;
  assert(qtv_intervalo(&ant, &a, 1000000) == -1);
  assert(qtv_linha(s, sizeof s, &ant, &a, 1000000) && strstr(s, ",-1,28,8,8,-1,"));
  a.flags = QTV_PULOU | QTV_ESPERA;
  a.tela = "nao deve aparecer";
  assert(qtv_linha(s, sizeof s, &ant, &a, 1000000) && strstr(s, ",-1,28,-1,8,-1,"));
  assert(!strstr(s, a.tela));
  assert(qtv_intervalo(&a, &(QtvQuadro){.id=6, .flags=QTV_SWAP, .saiu=159}, 1000000) == -1);
}

int main(int argc, char **argv) {
  ciclo();
  cobrir();
  intervalos();
  if (argc == 2 && !strcmp(argv[1], "log")) {
    for (int i = 0; i < QTV_CAP; ++i) {
      QtvQuadro *a = qtv_iniciar(&serie, 1000u + i * 16000u);
      a->tela = "home";
      a->flags = QTV_SWAP;
      a->entrou = a->inicio + 4000;
      a->saiu = a->inicio + 12000;
      a->fim = a->saiu;
      if (i == 1 || i == 7) qtv_tecla(&serie, a, a->inicio + 10);
      if (i == 2) a->flags |= QTV_CORTE;
      if (i == 3) {
        a->flags = QTV_PULOU;
        qtv_esperou(a, a->inicio, a->fim);
      } else {
        a->preTroca = 100;
        a->vigia = 4;
        a->monoNs = 1000 * a->saiu + 3000;
        a->janela = 5;
        a->fim += 9;
      }
    }
    if (getenv("QTV_OUTRA_PARTIDA")) ++serie.sessao;
    qtv_publicar(&serie, 1000000);
    return 0;
  }
  puts("PASS quadrotv");
  return 0;
}
