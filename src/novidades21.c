// Fluxo 00, B01–B03. O filme e as prévias compartilham as mesmas cenas.
// A trilha é local. Não há vídeo em rede. Somente a tela de origem controla
// quando mostrar o guia e o que acontece depois de sair.
#include "novidades21.h"
#include "ajustes.h"
#include "anim.h"
#include "avatar_store.h"
#include "escala.h"
#include "fluxo00_ui.h"
#include "horafmt.h"
#include "idioma.h"
#include "okgesto.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "novidades21_textos.inc"

enum { FECHADO, CAPA, CAPITULOS, FILME, INDICE, EXEMPLO, FIM, RITMO };
enum { VER, ESCOLHER, DEPOIS, CARTAO_SALA, CARTAO_TV, CARTAO_DIARIO };
enum { CAP_VOLTAR = 6, CAP_SAIR, CAP_VER, CAP_TESTAR, CAP_TUDO };
enum { ABA = 0, ITEM = 3, IND_ABRIR = 9, IND_CAPS, IND_VOLTAR };
enum { PASSO, SEGUINTE, TUDO, SAIR };
enum { PAUSA, ANTERIOR, PROXIMO, TESTAR, MENU, VOLTAR };
enum { FIM_VOLTAR, FIM_CAPS, FIM_TUDO, REVER };

typedef struct { int tela, foco, indice, passo; } Lugar;
typedef struct {
  Lugar local;
  // A pilha guarda o botão e a prévia de quem chamou, até ao experimentar
  // um trecho em pausa. O filme mantém o próprio relógio nesse percurso.
  Lugar origem[5];
  int nivel;
  int nova, antes, infantil, vivo, manual;
  int caps[6], nCaps, itens[TOTAL_TEMAS], nItens;
  unsigned vistos;
  int inicio, fim, cena, pausado, painel;
  double segundos;
  float tempoTela, tempoFoco, tempoPasso, tempoPainel, aviso, aberturaPainel;
  int focoAnterior, focoCapa, focoMini;
  OkGesto teclas;
  Uint32 agora, repeticao, movimento;
  SDL_Keycode retida;
} Guia;
static Guia guia;
static int geracao; // invalida um toque da tela anterior entre dois quadros
static char dirArte[512] = "deploy/app/art";

void novidades21_dir(const char *dir) {
  if (dir && *dir) snprintf(dirArte, sizeof dirArte, "%s", dir);
}

int novidades21_aberto(void) { return guia.local.tela != FECHADO; }

// O contador de gerações volta a zero após 30 bits, sem estourar um int.
static void invalidarAlvos(void) { geracao = (geracao + 1) % (1 << 30); }

static void mudouTela(void) {
  guia.tempoTela = guia.tempoPasso = 0;
  guia.tempoFoco = 1;
  guia.focoAnterior = -1;
  invalidarAlvos();
}

static void todos(int tema);
#include "ritmo21.inc"

void novidades21_fechar(void) {
  rtSoltarSom();
  rt = (Ritmo21){0};
  guia = (Guia){0};
  mudouTela();
}

static int secao(int tema) { return tema < BIBLIOTECA ? 0 : tema < EPISODIO ? 1 : 2; }
static int primeiro(int grupo) {
  int i = 0;
  while (i < guia.nItens && secao(guia.itens[i]) < grupo) ++i;
  return i;
}
static int nPassos(int tema) {
  int i = 0;
  while (i < 4 && temas[tema].passos[i]) ++i;
  return i;
}

static int disponivel(int tema) {
  if (tema == MULTIVIEW) return guia.vivo;
  if (guia.infantil && tema == AIO) return 0;
#if !defined(NV_TPK) || defined(NV_TPK40)
  if (tema == TRAILER) return 0;
#endif
#if !defined(NV_WEBOS)
  if (tema == PROTETOR) return 0;
#endif
  return 1;
}

static void abrir(Uint32 agora, int nova, int antes) {
  if (novidades21_aberto()) novidades21_fechar();
  guia = (Guia){.agora = agora, .nova = nova, .antes = antes, .local = {.tela = CAPA}, .focoMini = CARTAO_TV};
  // Antes da escolha ninguém está no comando: o último perfil não decide nada.
  guia.infantil = !antes && perfil_infantil_ativo();
  guia.vivo = !guia.infantil && (antes || ajustes_perfil_livetv(perfis_ativo())) && ajustes_menu_guia();
  guia.manual = ajustes_animacoes_reduzidas();
  for (int i = 0; i < 6; ++i) if (disponivel(capitulos[i].tema)) guia.caps[guia.nCaps++] = i;
  for (int i = 0; i < TOTAL_TEMAS; ++i) if (disponivel(i)) guia.itens[guia.nItens++] = i;
  mudouTela();
  rtComecar();
}
void novidades21_abrir(Uint32 agora) { abrir(agora, 0, 0); }
void novidades21_abrir_nova(Uint32 agora) { abrir(agora, 1, 0); }
void novidades21_abrir_antes(Uint32 agora) { abrir(agora, 0, 1); }

static int deOnde(void) { return guia.nivel ? guia.origem[guia.nivel - 1].tela : FECHADO; }
static void voltar(void) {
  if (!guia.nivel) { novidades21_fechar(); return; }
  guia.local = guia.origem[--guia.nivel];
  mudouTela();
}

// Abrir de novo uma página que já está na pilha retira as intermediárias.
// Capítulos → todas → capítulo e exemplo → todas → exemplo nunca acumulam.
static void entrar(int tela, int foco, int indice) {
  int i;
  for (i = 0; i < guia.nivel; ++i) if (guia.origem[i].tela == tela) break;
  if (i < guia.nivel) guia.nivel = i;
  else if (guia.local.tela != tela) {
    if (guia.nivel >= (int)(sizeof guia.origem / sizeof guia.origem[0])) return;
    guia.origem[guia.nivel++] = guia.local;
  }
  guia.local = (Lugar){tela, foco, indice, 0};
  mudouTela();
}

static int capDoTema(int tema) {
  for (int i = 0; i < guia.nCaps; ++i) if (capitulos[guia.caps[i]].tema == tema) return i;
  return 0;
}
static int posTema(int tema) {
  for (int i = 0; i < guia.nItens; ++i) if (guia.itens[i] == tema) return i;
  return 0;
}
static void lista(int i) {
  if (rt.q.tela) {
    guia.local = (Lugar){.tela=RITMO};
    guia.nivel=0;
    rtIrIndice();
  } else entrar(CAPITULOS, i, i);
}
static void todos(int tema) {
  int p = posTema(tema);
  entrar(INDICE, ITEM + p - primeiro(secao(tema)), p);
}
static void exemplo(int tema) {
  guia.vistos |= 1u << tema;
  entrar(EXEMPLO, PASSO, posTema(tema));
}

static void focar(int f) {
  Lugar *l = &guia.local;
  if (f == l->foco) return;
  guia.focoAnterior = l->foco;
  guia.tempoFoco = 0;
  l->foco = f;
  int antes = l->indice;
  if (l->tela == CAPA) {
    if (f <= DEPOIS) guia.focoCapa = f;
    if (f >= CARTAO_TV) guia.focoMini = f;
  } else if (l->tela == CAPITULOS && f < guia.nCaps) {
    l->indice = f;
  } else if (l->tela == INDICE && f < IND_ABRIR) {
    int grupo = secao(guia.itens[l->indice]);
    if (f < ITEM && f != grupo) {
      l->indice = primeiro(f);
      // A posição da linha pode agora representar outro item ou nem existir.
      invalidarAlvos();
    } else if (f >= ITEM) l->indice = primeiro(grupo) + f - ITEM;
  }
  if (l->indice != antes) guia.tempoPasso = 0;
}

static int cenaFinal(void) { return guia.nCaps + 1; }
static int cenaCap(void) {
  if (guia.cena <= 0 || guia.cena >= cenaFinal()) return -1;
  return guia.caps[guia.cena - 1];
}
static int duracao(int cena) { return cena == 0 || cena == cenaFinal() ? 6 : 8; }
static int inicioCena(int cena) { return cena == 0 ? 0 : 6 + (cena - 1) * 8; }
static int unico(void) { return guia.inicio != 0; }
static int controle(int f) {
  switch (f) {
    case ANTERIOR: return guia.cena > guia.inicio;
    case PROXIMO: return !guia.manual && guia.cena < guia.fim;
    case TESTAR: return cenaCap() >= 0;
    default: return 1;
  }
}

static int estreita(void) {
#ifdef NV_TOUCH_UI
  return NV_TELA_W - nv_inset_e - nv_inset_d < 1.08f*(NV_TELA_H - nv_inset_t - nv_inset_b);
#else
  return 0;
#endif
}
static void painel(int mostrar) {
  if (estreita()) mostrar = 1;
  if (guia.painel != mostrar) invalidarAlvos();
  guia.painel = mostrar;
  guia.tempoPainel = 0;
  focar(PAUSA);
}
static void pausar(int sim) {
  guia.pausado = sim;
  guia.movimento = ponteiro_last_motion();
  guia.aviso = 0;
  painel(sim);
}
static void filme(int primeira, int ultima) {
  entrar(FILME, PAUSA, 0);
  guia.cena = guia.inicio = primeira;
  guia.fim = ultima;
  guia.segundos = 0;
  pausar(guia.manual);
  guia.aberturaPainel = guia.manual ? 1 : 0;
  guia.aviso = guia.manual ? 0 : 2.15f;
}
static void concluir(void) {
  if (unico()) voltar();
  else {
    voltar();
    entrar(FIM, FIM_VOLTAR, 0);
  }
}
static void trocarCena(int delta) {
  int prox = guia.cena + delta;
  int cap = cenaCap();
  if (cap >= 0 && delta > 0) guia.vistos |= 1u << capitulos[cap].tema;
  if (prox > guia.fim) { concluir(); return; }
  invalidarAlvos();
  guia.cena = prox < guia.inicio ? guia.inicio : prox;
  guia.segundos = 0;
  guia.aviso = 0;
  guia.tempoPainel = 0;
  if (!controle(guia.local.foco)) focar(PAUSA);
}

static void comandoFilme(int f) {
  int cap = cenaCap();
  switch (f) {
    case PAUSA:
      if (guia.manual) trocarCena(1); else pausar(!guia.pausado);
      break;
    case ANTERIOR: trocarCena(-1); break;
    case PROXIMO: trocarCena(1); break;
    case TESTAR:
      if (cap < 0) break;
      pausar(1);
      guia.aberturaPainel = 1;
      exemplo(capitulos[cap].tema);
      break;
    case MENU: {
      int i = cap >= 0 ? guia.cena - 1 : (guia.cena ? guia.nCaps - 1 : 0);
      voltar();
      lista(i);
      break;
    }
    case VOLTAR: voltar(); break;
  }
}

static void confirmar(void) {
  int f = guia.local.foco, i = guia.local.indice;
  switch (guia.local.tela) {
    case CAPA:
      if (f == VER) filme(0, cenaFinal());
      else if (f == ESCOLHER) lista(0);
      else if (f == DEPOIS) novidades21_fechar();
      else {
        int tema = f == CARTAO_SALA ? JUNTOS : f == CARTAO_DIARIO ? DIARIO :
                   guia.vivo ? MULTIVIEW : BIBLIOTECA;
        int ini = capDoTema(tema) + 1;
        filme(ini, ini + (tema == DIARIO));
      }
      break;
    case CAPITULOS:
      if (f == CAP_VOLTAR) voltar();
      else if (f == CAP_SAIR) novidades21_fechar();
      else if (f == CAP_TESTAR) exemplo(capitulos[guia.caps[i]].tema);
      else if (f == CAP_TUDO) todos(capitulos[guia.caps[i]].tema);
      else filme(i + 1, i + 1);
      break;
    case FILME: comandoFilme(guia.painel ? f : PAUSA); break;
    case INDICE:
      if (f < ITEM) focar(ITEM + i - primeiro(f));
      else if (f == IND_CAPS) lista(capDoTema(guia.itens[i]));
      else if (f == IND_VOLTAR) voltar();
      else exemplo(guia.itens[i]);
      break;
    case EXEMPLO:
      if (f == PASSO) {
        guia.local.passo = (guia.local.passo + 1) % nPassos(guia.itens[i]);
        guia.tempoPasso = 0;
      } else if (f == TUDO) {
        // Durante uma demonstração aberta do filme, o menu também volta ao
        // mesmo fotograma pausado. Não perder nem o foco, nem o relógio.
        voltar();
        todos(guia.itens[i]);
      } else if (f == SAIR || deOnde() == FILME || i + 1 == guia.nItens) voltar();
      else exemplo(guia.itens[i + 1]);
      break;
    case FIM:
      if (f == FIM_VOLTAR) novidades21_fechar();
      else if (f == FIM_CAPS) lista(0);
      else if (f == FIM_TUDO) todos(JUNTOS);
      else filme(0, cenaFinal());
      break;
  }
}

static int limite(int valor, int menor, int maior) {
  return valor < menor ? menor : valor > maior ? maior : valor;
}

static void direcao(int x, int y) {
  int f = guia.local.foco, i = guia.local.indice;
  switch (guia.local.tela) {
    case CAPA:
      if (f <= DEPOIS) {
        if (y > 0 || (f == DEPOIS && x > 0)) focar(CARTAO_SALA);
        else focar(limite(f + x, VER, DEPOIS));
      } else if (f == CARTAO_SALA) {
        if (x < 0 || y < 0) focar(guia.focoCapa);
        else if (y > 0) focar(guia.focoMini);
      } else if (y < 0) focar(CARTAO_SALA);
      else if (x < 0 && f == CARTAO_TV) focar(guia.focoCapa);
      else focar(limite(f + x, CARTAO_TV, CARTAO_DIARIO));
      break;
    case CAPITULOS:
      if (f < CAP_VOLTAR) {
        if (x > 0) focar(CAP_VER);
        else if (y > 0 && f == guia.nCaps - 1) focar(CAP_VOLTAR);
        else focar(limite(f + y, 0, guia.nCaps - 1));
      } else if (y < 0 || (x < 0 && f == CAP_VER)) focar(i);
      else focar(limite(f + x, CAP_VOLTAR, CAP_TUDO));
      break;
    case FILME:
      if (y && guia.manual) trocarCena(y);
      else if (y) painel(!(y < 0 && guia.painel && !guia.pausado));
      else if (!guia.painel) trocarCena(x);
      else if (x) {
        int k = f + x;
        while (k >= PAUSA && k <= VOLTAR && !controle(k)) k += x;
        if (k >= PAUSA && k <= VOLTAR) focar(k);
        guia.tempoPainel = 0;
      }
      break;
    case INDICE: {
      int grupo = secao(guia.itens[i]);
      int linha = ITEM + i - primeiro(grupo);
      int fim = ITEM + primeiro(grupo + 1) - primeiro(grupo) - 1;
      if (f < ITEM) focar(y > 0 ? linha : limite(f + x, ABA, ITEM - 1));
      else if (f < IND_ABRIR) {
        if (x < 0 || (y < 0 && f == ITEM)) focar(grupo);
        else if (x > 0 || (y > 0 && f == fim)) focar(IND_ABRIR);
        else focar(f + y);
      } else if (y < 0 || (x < 0 && f == IND_ABRIR)) focar(linha);
      else focar(limite(f + x, IND_ABRIR, IND_VOLTAR));
      break;
    }
    case EXEMPLO: focar(limite(f + x + y, PASSO, SAIR)); break;
    case FIM:
      if (y > 0 && f < 2) focar(f + 2);
      else if (y < 0 && f >= 2) focar(f - 2);
      else if ((x > 0 && !(f & 1)) || (x < 0 && (f & 1))) focar(f + x);
      break;
  }
}

void novidades21_evento(const SDL_Event *e) {
  if (!e || !novidades21_aberto()) return;
  if (rtNaTela()) { rtEvento(e); return; }
  if (okgesto_perdeu_foco(e)) {
    guia.teclas = (OkGesto){0};
    guia.retida = 0;
    invalidarAlvos();
    if (guia.local.tela == FILME) pausar(1);
    return;
  }
  if (e->type != SDL_KEYUP && e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  int x = (k == SDLK_RIGHT) - (k == SDLK_LEFT), y = (k == SDLK_DOWN) - (k == SDLK_UP);
  if (x || y) {
    if (e->type == SDL_KEYUP) {
      if (guia.retida == k) guia.retida = 0;
      return;
    }
    int salta = guia.local.tela == FILME && (!guia.painel || (guia.manual && y));
    if ((e->key.repeat || guia.retida == k) && (salta || guia.agora - guia.repeticao < 125)) return;
    guia.retida = k;
    guia.repeticao = guia.agora;
    direcao(x, y);
    return;
  }
  // Há controles que entregam KEYDOWNs com repeat=0 quando o OK é retido.
  int id = okgesto_id(e);
  if (!id) {
    if (nv_tecla_voltar(e)) id = 1100;
    else if (k == SDLK_AUDIOPLAY || k == SDLK_PAUSE || k == SDLK_AUDIONEXT ||
             k == SDLK_AUDIOPREV || k == SDLK_AUDIOSTOP || k == SDLK_SELECT) id = (int)k;
    else return;
  }
  if (okgesto_filtrar_id(&guia.teclas, e, id, guia.local.tela, guia.local.tela) ||
      e->type != SDL_KEYDOWN || e->key.repeat) return;
  if (nv_tecla_voltar(e)) {
    if (guia.local.tela == FIM) novidades21_fechar(); else voltar();
    return;
  }
  if (guia.local.tela == FILME) {
    if (k == SDLK_SPACE || k == SDLK_AUDIOPLAY) { comandoFilme(PAUSA); return; }
    if (k == SDLK_PAUSE) { pausar(1); return; }
    if (k == SDLK_AUDIOSTOP) { voltar(); return; }
    if (k == SDLK_AUDIONEXT || k == SDLK_AUDIOPREV) { trocarCena(k == SDLK_AUDIONEXT ? 1 : -1); return; }
  }
  if (okgesto_tecla_ok(k) || k == SDLK_SELECT) confirmar();
}

void novidades21_atualizar(float dt, Uint32 agora) {
  n21som_atualizar();
  if (!novidades21_aberto()) return;
  Uint32 decorrido = agora - guia.agora;
  guia.agora = agora;
  if (rt.q.tela) {
    int mudou = rt.perfil != perfis_ativo() || guia.infantil != perfil_infantil_ativo();
#ifndef NV_N21_SO_CONTROLE
    mudou = mudou || !perfis_identidade_atual(rt.identidade);
#endif
    // O sync pode trocar a lista de perfis por trás do filme de antes da escolha.
    if (mudou && !guia.antes) { novidades21_fechar(); return; }
    if (rtNaTela()) {
      // A mola do app limita dt em 50 ms. O filme usa o tempo real, como o
      // áudio, para que uma TV a 15 fps não perca um capítulo por minuto.
      float segundos = (dt > 0 && isfinite(dt) && decorrido && decorrido <= INT32_MAX) ? decorrido*.001f : dt;
      rtAtualizar(segundos);
      return;
    }
  }
  int manual = ajustes_animacoes_reduzidas();
  if (manual != guia.manual) {
    guia.manual = manual;
    if (guia.local.tela == FILME) pausar(1);
  }
  if (!isfinite(dt) || dt <= 0) return;
  guia.tempoTela += dt;
  guia.tempoFoco += dt;
  guia.tempoPasso += dt;
  if (guia.local.tela != FILME) return;
  guia.tempoPainel += dt;
  Uint32 movimento = ponteiro_last_motion();
  if (guia.movimento != movimento && ponteiro_mouse() && !guia.pausado) {
    if (!guia.painel) painel(1);
    guia.tempoPainel = 0;
    guia.aviso = 0;
  }
  guia.movimento = movimento;
  guia.aviso = fmaxf(0, guia.aviso - dt);
  if (estreita()) {
    if (!guia.painel) painel(1);
  } else if (!guia.pausado && guia.painel && guia.tempoPainel >= 3.7f) painel(0);
  guia.aberturaPainel = manual ? 1 : anim_mola(guia.aberturaPainel, guia.painel, dt, 18);
  if (guia.pausado || manual) return;
  guia.segundos += dt;
  while (guia.local.tela == FILME && guia.segundos >= duracao(guia.cena)) {
    double sobra = guia.segundos - duracao(guia.cena);
    trocarCena(1);
    guia.segundos = sobra;
  }
}

#ifndef NV_N21_SO_CONTROLE
static void rtDesenhar(void);
#include "novidades21_ui.inc"
#include "ritmo21_palco.inc"
#include "ritmo21_cenas_a.inc"
#include "ritmo21_cenas_b.inc"
#include "ritmo21_indice.inc"
#include "ritmo21_mural.inc"
#include "ritmo21_telas.inc"
#endif
