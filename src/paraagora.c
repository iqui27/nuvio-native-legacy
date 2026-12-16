// EXPLORAR · PARA AGORA — ver paraagora.h.
//
// Medidas da base 1920 x 1080 tiradas de explorar/navegacao/cinema.css (a
// folha final do prototipo Lho8F, island=jrbbs) e conferidas por sobreposicao
// nas pranchas explorar-jrbbs-agora (a0 destaque, b0 ficha, c0 conexoes).
#include "paraagora.h"
#include "catalogo.h"
#include "posterprov.h"
#include "tex_cache.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "ajustes.h"
#include "idioma.h"
#include "farolacha.h"
#include "mapa.h"
#include "modal21.h"
#include "descoberta.h"
#include "teclavoltar.h"
#include "nv_tokens.h"
#include "ilha.h"
#include "ilhaacao.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define PA_LISTA   160         // capacidade de uma lista (Seus salvos chega a 160)
#define PA_ESCOLHAS 12         // "Escolhas do Sense", conexoes e a fonte do Mix: 12
#define PA_MIX     8           // grade do Mix: 4 x 2
#define PA_MIX_X   813.0f
#define PA_MIX_Y   165.0f
#define PA_MIX_W   219.0f
#define PA_MIX_H   328.0f
#define PA_PILHA   8           // niveis da trilha
#define PA_X       86.0f       // margem esquerda do conteudo
#define PA_DIR     1834.0f     // margem direita do conteudo
#define PA_CAPA_W  186.0f
#define PA_CAPA_H  279.0f
#define PA_PASSO   224.0f      // capa + intervalo de 38
#define PA_CAPA_Y  696.0f      // fileira (shelf top 625 + 42 + 29)
#define PA_CONEX_Y 701.0f      // fileira das conexoes (shelf top 630)

enum { M_TODOS, M_PERGUNTAS, M_MIX, M_SALVOS, M_CONEX };
enum { V_INICIO, V_FICHA };
// Areas de foco. F_NAV e o menu (4 abas + movimento), F_ACAO as acoes do
// destaque, F_CAPA a fileira, F_FICHA as acoes da ficha.
enum { F_NAV, F_ACAO, F_CAPA, F_FICHA };

typedef struct {
  int  modo;
  char pai[64];                   // imdb da obra de origem (conexoes)
  char ids[PA_LISTA][64];         // imdb das obras, na ordem
  int  n, pos;
} PaNivel;

static int ativo, vista, area, navFoco, acaoFoco, fichaFoco;
static PaNivel lista;
static PaNivel pilha[PA_PILHA];
static int nPilha;
static int sair, pediuRelogio, pediuSalvar, pediuSalvarIdx, pediuPerguntas;
static int reduzLocal;
static unsigned revLista;           // cat_revisao() da montagem
static float tempo;
// Movimento
static float trilhaX, trilhaDe, trilhaPara; static Uint32 trilhaT0;
static Uint32 fichaT0, voltaT0;     // abrir 480 ms, voltar 360 ms
static GfxRect vooDe, vooPara;
static Uint32 cenaT0;               // troca da arte 520 ms + aproximacao 15 s
static char cenaUrl[NV_ARTE_URL_MAX], cenaAntes[NV_ARTE_URL_MAX];
static Uint32 paginaT0;             // troca de pagina 300 ms
static float navLarg[5], navRot[5];
static float xIlha = 1667.0f;
// Rodape: a frase de estado a direita ("Salvo neste dispositivo", "Acao
// desfeita"...), 6 s. desfazerAte: ate quando o OK abre a confirmacao da ilha.
static char status[128]; static Uint32 statusT0;
static Uint32 desfazerAte;
static int salvoAntes;                 // naLista antes do pedido de salvar
// Vigia do Desfazer do salvar: o Desfazer acontece no modal da ilha
// (ilhasalvar), entao a tela percebe pela volta do naLista.
static struct { char imdb[64]; int estado, deSalvos; Uint32 ate; } vigia;
static int nSalvos;                    // filmes salvos (rotulo "Salvos · N")
// O que esta salvo, pelo mesmo criterio do "+" do app (biblioteca_na_lista:
// naLista com o bit do destino de Ajustes), relido a cada 500 ms e logo
// depois de salvar. biblioteca_na_lista varre o catalogo por item; aqui a
// varredura e uma so.
#define PA_SALVOS_MAX 512
static char salvosIds[PA_SALVOS_MAX][24];
static int nSalvosIds;
// Mix surpresa: a grade atual e a anterior (o Desfazer do sorteio).
static PaNivel mixLista, mixAnt;
static unsigned char mixNovo[PA_LISTA], mixNovoAnt[PA_LISTA];
static int sorteio, sorteioAnt, mixFonte, mixDesfeito;

static int reduzido(void) { return reduzLocal || ajustes_animacoes_reduzidas(); }

// --- dados ------------------------------------------------------------------

static const CatItem *itemDe(const char *imdb, int *idxOut) {
  int i = imdb && imdb[0] ? cat_indice_por_imdb(imdb) : -1;
  if (idxOut) *idxOut = i;
  return i >= 0 ? cat_item(i) : NULL;
}
static const CatItem *atual(int *idx) {
  if (lista.n <= 0) { if (idx) *idx = -1; return NULL; }
  return itemDe(lista.ids[lista.pos], idx);
}
static int ehFilme(const CatItem *c) { return c && (!strcmp(c->tipo, "movie") || !c->tipo[0]); }
static int minutosDe(const CatItem *c) { return c ? farolacha_minutos_meta(c->meta) : 0; }
static int anoDe(const CatItem *c) { return c ? mapa_ano_meta(c->meta) : 0; }

// Primeiro genero de verdade em "Filme · Drama · Misterio" (sem o rotulo de tipo).
static void generoDe(const CatItem *c, char *dst, size_t cap) {
  dst[0] = 0;
  if (!c) return;
  const char *s = c->genero;
  while (*s) {
    const char *f = strstr(s, " \xc2\xb7 ");
    size_t n = f ? (size_t)(f - s) : strlen(s);
    char tok[64];
    if (n >= sizeof tok) n = sizeof tok - 1;
    memcpy(tok, s, n); tok[n] = 0;
    { char *a = tok; while (*a == ' ') a++;            // "Filme  Â·  Drama": espacos duplos
      size_t m = strlen(a); while (m && a[m - 1] == ' ') a[--m] = 0;
      memmove(tok, a, m + 1); }
    if (tok[0] && strcmp(tok, "Filme") && strcmp(tok, "Movie") && strcmp(tok, "S\xc3\xa9rie")
        && strcmp(tok, "Series") && strcmp(tok, "Programa de TV") && strcmp(tok, "TV Show")) {
      snprintf(dst, cap, "%s", tok); return;
    }
    if (!f) break;
    s = f + 4;
  }
}

static void duracaoTxt(int min, char *dst, size_t cap) {
  if (min <= 0) { dst[0] = 0; return; }
  if (min < 60) snprintf(dst, cap, "%d min", min);
  else snprintf(dst, cap, "%d h %02d min", min / 60, min % 60);
}

static int naPilha(const char *imdb) {
  for (int i = 0; i < nPilha; i++)
    if (pilha[i].n > 0 && !strcmp(pilha[i].ids[pilha[i].pos], imdb)) return 1;
  return 0;
}

// Ate 12 filmes nao vistos, com capa e arte, na ordem do dia (semente diaria).
static unsigned diaSemente(void) { return (unsigned)(SDL_GetTicks() / 86400000u) + 1u; }
static void montarEscolhasEm(PaNivel *out) {
  FarolAchado a[64];
  int n = farolacha_listar_rev(FA_NAO_VI, 0, a, 64, diaSemente(), &revLista);
  memset(out, 0, sizeof *out);
  out->modo = M_TODOS;
  for (int i = 0; i < n && out->n < PA_ESCOLHAS; i++) {
    const CatItem *c = farolacha_item(&a[i], revLista);
    if (!c || !ehFilme(c) || !c->imdb[0] || !c->backdrop[0] || !c->poster[0]) continue;
    snprintf(out->ids[out->n++], 64, "%s", c->imdb);
  }
  if (out->n == 0) {   // catalogo sem o perfil de vistos: o topo do catalogo
    for (int i = 0; i < cat_n() && out->n < PA_ESCOLHAS; i++) {
      const CatItem *c = cat_item(i);
      if (!c || !ehFilme(c) || !c->imdb[0] || !c->backdrop[0] || !c->poster[0]) continue;
      snprintf(out->ids[out->n++], 64, "%s", c->imdb);
    }
  }
  revLista = cat_revisao();
}
static void montarEscolhas(void) { montarEscolhasEm(&lista); }

static void salvosLer(void) {
  unsigned bit = 1u << ajustes_fonte_biblioteca();
  nSalvosIds = 0; nSalvos = 0;
  for (int i = 0; i < cat_n() && nSalvosIds < PA_SALVOS_MAX; i++) {
    const CatItem *c = cat_item(i);
    if (!c || !c->naLista || !(c->listaFontes & bit) || !c->imdb[0]) continue;
    int rep = 0;
    for (int k = 0; k < nSalvosIds; k++) if (!strcmp(salvosIds[k], c->imdb)) { rep = 1; break; }
    if (rep) continue;
    snprintf(salvosIds[nSalvosIds++], sizeof salvosIds[0], "%s", c->imdb);
    if (ehFilme(c)) nSalvos++;
  }
}
static int ehSalvo(const CatItem *c) {
  if (!c || !c->imdb[0]) return 0;
  for (int k = 0; k < nSalvosIds; k++) if (!strcmp(salvosIds[k], c->imdb)) return 1;
  return 0;
}

// Seus salvos: os filmes da lista, na ordem do catalogo (chave canonica IMDb).
static int montarSalvos(PaNivel *out) {
  memset(out, 0, sizeof *out);
  out->modo = M_SALVOS;
  for (int i = 0; i < cat_n() && out->n < PA_LISTA; i++) {
    const CatItem *c = cat_item(i);
    if (!c || !ehFilme(c) || !c->imdb[0] || !c->poster[0] || !ehSalvo(c)) continue;
    int rep = 0;
    for (int k = 0; k < out->n; k++) if (!strcmp(out->ids[k], c->imdb)) { rep = 1; break; }
    if (!rep) snprintf(out->ids[out->n++], 64, "%s", c->imdb);
  }
  return out->n;
}

// Mix: 8 dos 12 das Escolhas, sem repor (Fisher-Yates com semente do dia e
// do numero do sorteio). "Novo" = o que nao estava na grade anterior.
static void mixSortear(int numero, const PaNivel *anterior) {
  PaNivel e;
  montarEscolhasEm(&e);
  mixFonte = e.n;
  int ordem[PA_LISTA];
  for (int i = 0; i < e.n; i++) ordem[i] = i;
  unsigned r = diaSemente() * 2654435761u + (unsigned)numero * 40503u + 7u;
  for (int i = e.n - 1; i > 0; i--) {
    r = r * 1664525u + 1013904223u;
    int j = (int)((r >> 8) % (unsigned)(i + 1));
    int t = ordem[i]; ordem[i] = ordem[j]; ordem[j] = t;
  }
  memset(&mixLista, 0, sizeof mixLista);
  mixLista.modo = M_MIX;
  memset(mixNovo, 0, sizeof mixNovo);
  for (int i = 0; i < e.n && mixLista.n < PA_MIX; i++) {
    const char *id = e.ids[ordem[i]];
    int k = mixLista.n++;
    snprintf(mixLista.ids[k], 64, "%s", id);
    if (anterior && anterior->n) {
      int achou = 0;
      for (int q = 0; q < anterior->n; q++) if (!strcmp(anterior->ids[q], id)) { achou = 1; break; }
      mixNovo[k] = (unsigned char)!achou;
    }
  }
  sorteio = numero;
}
static int mixNovidades(void) {
  int n = 0;
  if (lista.modo != M_MIX) return 0;
  for (int i = 0; i < lista.n; i++) n += mixNovo[i];
  return n;
}

// Conexoes de `origem`: primeiro mesma direcao, depois mesmo genero, depois
// mesmo ano; sem a propria obra nem as da trilha; ordem estavel do catalogo.
static int ligacao(const CatItem *a, const CatItem *b) {
  char ga[64], gb[64];
  if (a->direcao[0] && !strcmp(a->direcao, b->direcao)) return 3;
  generoDe(a, ga, sizeof ga); generoDe(b, gb, sizeof gb);
  if (ga[0] && !strcmp(ga, gb)) return 2;
  if (anoDe(a) && anoDe(a) == anoDe(b)) return 1;
  return 0;
}
static int montarConexoes(const char *origem, PaNivel *out) {
  const CatItem *o = itemDe(origem, NULL);
  memset(out, 0, sizeof *out);
  out->modo = M_CONEX;
  snprintf(out->pai, sizeof out->pai, "%s", origem);
  if (!o) return 0;
  for (int nivel = 3; nivel >= 1; nivel--)
    for (int i = 0; i < cat_n() && out->n < PA_ESCOLHAS; i++) {
      const CatItem *c = cat_item(i);
      if (!c || !ehFilme(c) || !c->imdb[0] || !c->poster[0]) continue;
      if (!strcmp(c->imdb, origem) || naPilha(c->imdb)) continue;
      if (ligacao(o, c) != nivel) continue;
      int rep = 0;
      for (int k = 0; k < out->n; k++) if (!strcmp(out->ids[k], c->imdb)) { rep = 1; break; }
      if (!rep) snprintf(out->ids[out->n++], 64, "%s", c->imdb);
    }
  return out->n;
}

// --- tom da obra (cinema.js: --tone e --night) ----------------------------

static void tomDe(const CatItem *c, float tom[3], float noite[3]) {
  unsigned char px[16 * 16 * 4];
  const char *url = c ? posterprov_card(c->imdb, c->tmdb, c->tipo, c->poster) : NULL;
  float br = 0.61f, bg = 0.86f, bb = 1.0f, melhor = -1.0f;
  if (url && url[0] && tex_cores(url, px)) {
    for (int i = 0; i < 256; i++) {
      float r = px[i * 4] / 255.0f, g = px[i * 4 + 1] / 255.0f, b = px[i * 4 + 2] / 255.0f;
      float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b));
      float sat = mx > 0.0f ? (mx - mn) / mx : 0.0f;
      float nota = sat * (0.35f + mx);
      if (mx > 0.18f && nota > melhor) { melhor = nota; br = r; bg = g; bb = b; }
    }
  }
  float mx = fmaxf(br, fmaxf(bg, bb));
  if (mx < 0.01f) mx = 1.0f;
  for (int k = 0; k < 3; k++) {
    float v = (k == 0 ? br : k == 1 ? bg : bb) / mx;     // matiz na luz cheia
    tom[k] = 0.55f + 0.45f * v;                           // claro, como #A9C9FF
    noite[k] = 0.06f + 0.22f * v;                         // escuro, como #253768
  }
}

// --- foco e navegacao ------------------------------------------------------

static void trilhaPosicionar(int anima) {
  int vis = 8;
  float s = (float)(lista.pos - 5);
  float mx = (float)(lista.n - vis);
  if (mx < 0) mx = 0;
  if (s < 0) s = 0;
  if (s > mx) s = mx;
  trilhaPara = -PA_PASSO * s;
  if (!anima || reduzido()) { trilhaX = trilhaDe = trilhaPara; trilhaT0 = 0; return; }
  trilhaDe = trilhaX; trilhaT0 = SDL_GetTicks();
}

static void escolher(int k) {
  if (k < 0 || k >= lista.n) return;
  lista.pos = k;
  trilhaPosicionar(1);
}

static int conexoesDe(const char *imdb) {
  PaNivel tmp;
  return montarConexoes(imdb, &tmp);
}

// Onde a capa `i` da lista atual esta: fileira (trilha) ou grade 4 x 2 do Mix.
static GfxRect capaRect(int i) {
  if (lista.modo == M_MIX)
    return (GfxRect){ PA_MIX_X + (PA_MIX_W + 45.0f) * (i % 4), PA_MIX_Y + (PA_MIX_H + 96.0f) * (i / 4),
                      PA_MIX_W, PA_MIX_H };
  return (GfxRect){ PA_X + PA_PASSO * i + trilhaX, lista.modo == M_CONEX ? PA_CONEX_Y : PA_CAPA_Y,
                    PA_CAPA_W, PA_CAPA_H };
}

static void avisar(const char *frase) {
  snprintf(status, sizeof status, "%s", frase ? frase : "");
  statusT0 = SDL_GetTicks();
}

static void abrirFicha(int anima) {
  int idx; const CatItem *c = atual(&idx);
  if (!c) return;
  vooDe = capaRect(lista.pos);
  vooPara = (GfxRect){ 90.0f, 187.0f, 416.0f, 624.0f };
  vista = V_FICHA; area = F_FICHA; fichaFoco = 0;
  fichaT0 = anima && !reduzido() ? SDL_GetTicks() : 0;
  voltaT0 = 0;
}

static void fecharFicha(void) {
  vista = V_INICIO; area = F_CAPA;
  vooDe = (GfxRect){ 90.0f, 187.0f, 416.0f, 624.0f };
  vooPara = capaRect(lista.pos);
  voltaT0 = reduzido() ? 0 : SDL_GetTicks();
  fichaT0 = 0;
}

static void entrarConexoes(void) {
  int idx; const CatItem *c = atual(&idx);
  PaNivel nova;
  if (!c || nPilha >= PA_PILHA) return;
  pilha[nPilha++] = lista;                // a origem entra na trilha
  if (!montarConexoes(c->imdb, &nova)) { nPilha--; return; }
  lista = nova;
  vista = V_INICIO; area = F_CAPA;
  trilhaPosicionar(0);
  paginaT0 = reduzido() ? 0 : SDL_GetTicks();
}

// 1 = a lista trocou (o foco desce); 0 = fica no menu (pergunta, Salvos vazio).
static int trocarModo(int m) {
  if (m == M_PERGUNTAS) { pediuPerguntas = 1; return 0; }
  if (m == lista.modo && nPilha == 0) return 1;
  if (m == M_SALVOS) {
    PaNivel s;
    if (!montarSalvos(&s)) { avisar(i18n("Use Salvar na ficha para come\xc3\xa7\x61r.")); return 0; }
    lista = s;
  } else if (m == M_MIX) {
    if (!sorteio) mixSortear(1, NULL);
    if (mixLista.n == 0) { avisar(i18n("Ainda n\xc3\xa3o h\xc3\xa1 filmes para sortear.")); return 0; }
    lista = mixLista; lista.pos = 0;
  } else montarEscolhas();
  nPilha = 0;
  lista.pos = 0; trilhaPosicionar(0);
  vista = V_INICIO;
  paginaT0 = reduzido() ? 0 : SDL_GetTicks();
  return 1;
}

static void pedirSalvar(int idx) {
  const CatItem *c = cat_item(idx);
  if (!c) return;
  salvoAntes = ehSalvo(c);
  pediuSalvar = 1; pediuSalvarIdx = idx;
}

// Sortear novamente: guarda a grade de agora (Desfazer) e posta na ilha.
static void mixDesfazerIlha(const void *ctx) { (void)ctx; mixDesfeito = 1; }
static void mixNovoSorteio(void) {
  if (lista.modo != M_MIX || lista.n <= 1) return;
  mixAnt = lista; sorteioAnt = sorteio;
  memcpy(mixNovoAnt, mixNovo, sizeof mixNovo);
  mixSortear(sorteio + 1, &mixAnt);
  lista = mixLista; lista.pos = 0;
  paginaT0 = reduzido() ? 0 : SDL_GetTicks();
  const CatItem *pri = NULL;
  for (int i = 0; i < lista.n && !pri; i++) if (mixNovo[i]) pri = itemDe(lista.ids[i], NULL);
  if (!pri) pri = itemDe(lista.ids[0], NULL);
  IlhaAcao a;
  memset(&a, 0, sizeof a);
  a.icone = "aj_shuffle"; a.frase = i18n("Mix sorteado"); a.titulo = i18n("Mix surpresa"); a.onde = "";
  a.thumb = pri ? pri->poster : NULL; a.arte = pri ? pri->backdrop : NULL;
  a.tipo = ILHA_ACENTO; a.voar = 1; a.voltarMantem = 1;
  a.desfazer = mixDesfazerIlha;
  ilhaacao_feita(&a);
  desfazerAte = SDL_GetTicks() + 6000u;
  status[0] = 0;
}

// OK nos 6 s depois de salvar/sortear: abre a confirmacao (Desfazer) da ilha.
static int abrirConfirmacao(void) {
  if (!desfazerAte || SDL_TICKS_PASSED(SDL_GetTicks(), desfazerAte)) return 0;
  if (!ilha_aviso_abrir()) { desfazerAte = 0; return 0; }
  desfazerAte = 0;
  return 1;
}

static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT; }

static void voltar(void) {
  if (vista == V_FICHA) { fecharFicha(); return; }
  if (nPilha > 0) {        // de uma lista de conexoes: a ficha de origem
    lista = pilha[--nPilha];
    trilhaPosicionar(0);
    abrirFicha(0);
    return;
  }
  if (area != F_CAPA) { area = F_CAPA; return; }
  sair = 1;
}

void paraagora_evento(const SDL_Event *e) {
  if (!ativo || !e || e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  int rep = e->key.repeat;
  if (nv_tecla_voltar(e)) { if (!rep) voltar(); return; }
  if (ehOk(k) && rep) return;     // OK repetido nao conta; setas sim
  int nAcoes = 2;
  if (vista == V_FICHA) {
    if (k == SDLK_LEFT && fichaFoco > 0) fichaFoco--;
    else if (k == SDLK_RIGHT && fichaFoco < 2) fichaFoco++;
    else if (ehOk(k)) {
      if (fichaFoco == 0) {
        int idx; const CatItem *c = atual(&idx);
        if (c && conexoesDe(c->imdb) > 0) entrarConexoes();
        else if (nPilha > 0) voltar();          // fim da trilha: Retomar trilha
      } else if (fichaFoco == 1) {
        int idx; if (atual(&idx)) pedirSalvar(idx);
      } else fecharFicha();
    }
    return;
  }
  int mix = lista.modo == M_MIX;
  if (mix) nAcoes = 3;
  if (ehOk(k) && (area == F_CAPA || area == F_ACAO) && abrirConfirmacao()) return;
  if (mix && area == F_CAPA) {
    int col = lista.pos % 4;
    if (k == SDLK_LEFT) { if (col == 0) { area = F_ACAO; acaoFoco = 2; } else lista.pos--; }
    else if (k == SDLK_RIGHT) { if (col < 3 && lista.pos + 1 < lista.n) lista.pos++; }
    else if (k == SDLK_DOWN) { if (lista.pos + 4 < lista.n) lista.pos += 4; }
    else if (k == SDLK_UP) { if (lista.pos >= 4) lista.pos -= 4; else { area = F_NAV; navFoco = M_MIX; } }
    else if (ehOk(k)) abrirFicha(1);
    return;
  }
  switch (area) {
  case F_CAPA:
    if (k == SDLK_LEFT) escolher(lista.pos - 1);
    else if (k == SDLK_RIGHT) escolher(lista.pos + 1);
    else if (k == SDLK_UP) { area = F_ACAO; acaoFoco = 0; }
    else if (ehOk(k)) abrirFicha(1);
    break;
  case F_ACAO:
    if (k == SDLK_LEFT && acaoFoco > 0) acaoFoco--;
    else if (k == SDLK_RIGHT && acaoFoco < nAcoes - 1) acaoFoco++;
    else if (k == SDLK_RIGHT && mix) { area = F_CAPA; lista.pos = 0; }
    else if (k == SDLK_DOWN) { if (!mix) area = F_CAPA; }
    else if (k == SDLK_UP) {
      area = F_NAV;
      navFoco = lista.modo == M_CONEX ? M_TODOS : lista.modo;
    } else if (ehOk(k)) {
      if (acaoFoco == 0) abrirFicha(1);
      else if (acaoFoco == 1) { int idx; if (atual(&idx)) pedirSalvar(idx); }
      else if (mix) mixNovoSorteio();
    }
    break;
  case F_NAV:
    if (k == SDLK_LEFT && navFoco > 0) navFoco--;
    else if (k == SDLK_RIGHT && navFoco < 4) navFoco++;
    else if (k == SDLK_DOWN) { area = F_ACAO; acaoFoco = 0; }
    else if (k == SDLK_UP) pediuRelogio = 1;
    else if (ehOk(k)) {
      if (navFoco == 4) {
        reduzLocal = !reduzLocal;
        avisar(reduzLocal ? i18n("Movimento reduzido") : i18n("Movimento normal"));
      } else if (trocarModo(navFoco)) area = F_CAPA;
    }
    break;
  }
}

// --- ciclo -----------------------------------------------------------------

void paraagora_iniciar(void) {
  ativo = 1;
  vista = V_INICIO; area = F_CAPA; navFoco = 0; acaoFoco = 0; fichaFoco = 0;
  nPilha = 0; sair = pediuRelogio = pediuSalvar = pediuPerguntas = 0;
  tempo = 0.0f; cenaUrl[0] = cenaAntes[0] = 0; cenaT0 = 0;
  fichaT0 = voltaT0 = 0; paginaT0 = 0;
  status[0] = 0; statusT0 = 0; desfazerAte = 0; vigia.ate = 0;
  sorteio = 0; mixDesfeito = 0; mixAnt.n = 0;
  for (int i = 0; i < 5; i++) navLarg[i] = navRot[i] = 0.0f;
  salvosLer();
  montarEscolhas();
  trilhaPosicionar(0);
}
void paraagora_encerrar(void) { ativo = 0; }
int  paraagora_ativo(void) { return ativo; }
int  paraagora_quer_sair(void) { int v = sair; sair = 0; return v; }
int  paraagora_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }
int  paraagora_pediu_perguntas(void) { int v = pediuPerguntas; pediuPerguntas = 0; return v; }
int  paraagora_pediu_salvar(int *idx) {
  if (!pediuSalvar) return 0;
  pediuSalvar = 0;
  if (idx) *idx = pediuSalvarIdx;
  return 1;
}
// Depois do salvarAlternarIndice do app: o estado novo vira a frase do rodape
// e o vigia do Desfazer. A primeira vez o app pergunta onde salvar (ilha) e
// nada muda ainda: sem frase.
static void salvosRefazer(void) {
  PaNivel s;
  int pos = lista.pos;
  if (!montarSalvos(&s)) {   // tirou o ultimo: volta a lista geral
    montarEscolhas(); lista.pos = 0;
    vista = V_INICIO; area = F_CAPA; nPilha = 0;
    trilhaPosicionar(0);
    paginaT0 = reduzido() ? 0 : SDL_GetTicks();
    return;
  }
  s.pos = pos < s.n ? pos : s.n - 1;
  lista = s;
  if (vista == V_FICHA) { vista = V_INICIO; area = F_CAPA; }
  trilhaPosicionar(0);
}
void paraagora_salvo_mudou(void) {
  const CatItem *c = cat_item(pediuSalvarIdx);
  salvosLer();
  if (!c || ehSalvo(c) == salvoAntes) return;
  int entrou = ehSalvo(c);
  if (entrou) {
    int d = ajustes_fonte_biblioteca();
    avisar(d == AJ_SALVOS_TRAKT ? i18n("Salvo no Trakt") : d == AJ_SALVOS_SIMKL ? i18n("Salvo no Simkl")
                                : i18n("Salvo neste dispositivo"));
  } else avisar(i18n("Removido dos salvos"));
  snprintf(vigia.imdb, sizeof vigia.imdb, "%s", c->imdb);
  vigia.estado = entrou;
  vigia.deSalvos = lista.modo == M_SALVOS && nPilha == 0;
  vigia.ate = SDL_GetTicks() + 30000u;
  desfazerAte = SDL_GetTicks() + 6000u;
  if (vigia.deSalvos) salvosRefazer();
}void paraagora_foco_do_relogio(void) { area = F_NAV; }
void paraagora_ilha_x(float x) { if (x > 1000.0f) xIlha = x; }

void paraagora_atualizar(float dt, Uint32 agora) {
  if (!ativo) return;
  tempo += dt;
  // O catalogo se refez: as listas guardam IMDb, entao so a lista geral vazia
  // (catalogo chegando) precisa ser montada de novo.
  if (lista.modo == M_TODOS && nPilha == 0 && lista.n == 0 && cat_revisao() != revLista) {
    montarEscolhas(); trilhaPosicionar(0);
  }
  // Ficha curta (direcao, generos, duracao, sinopse) da fileira, a cada 2 s:
  // barato e repetivel, o fio pula o que ja tem ou ja tentou.
  { static Uint32 ultimo;
    if (agora - ultimo > 2000u && lista.n > 0) {
      int idx[PA_LISTA], n = 0;
      ultimo = agora;
      for (int k = 0; k < lista.n && n < PA_LISTA; k++) {
        int j = (lista.pos + k) % lista.n, ci;
        if (itemDe(lista.ids[j], &ci)) idx[n++] = ci;
      }
      if (n > 10) n = 10;
      desc_ficha_curta(idx, n);
    } }
  { static Uint32 contT0;
    if (agora - contT0 > 250u && vigia.ate) { contT0 = agora; salvosLer(); } }
  // Desfazer do salvar (modal da ilha): a marca volta.
  if (vigia.ate) {
    const CatItem *c = itemDe(vigia.imdb, NULL);
    if (SDL_TICKS_PASSED(agora, vigia.ate) || !c) vigia.ate = 0;
    else if (ehSalvo(c) != vigia.estado) {
      vigia.ate = 0; desfazerAte = 0;
      avisar(i18n("A\xc3\xa7\xc3\xa3o desfeita"));
      if (vigia.deSalvos && nPilha == 0) {
        PaNivel s;
        if (montarSalvos(&s)) {
          int k = 0;
          for (int i = 0; i < s.n; i++) if (!strcmp(s.ids[i], vigia.imdb)) k = i;
          s.pos = k; lista = s; vista = V_INICIO; area = F_CAPA; trilhaPosicionar(0);
        }
      }
    }
  }
  // Desfazer do sorteio (modal da ilha): a grade anterior volta.
  if (mixDesfeito) {
    mixDesfeito = 0; desfazerAte = 0;
    if (mixAnt.n) {
      mixLista = mixAnt; sorteio = sorteioAnt;
      memcpy(mixNovo, mixNovoAnt, sizeof mixNovo);
      mixAnt.n = 0;
      if (lista.modo == M_MIX && nPilha == 0) { lista = mixLista; lista.pos = 0; vista = V_INICIO; }
      avisar(i18n("Mix anterior restaurado"));
    }
  }
  { static Uint32 contT;
    if (agora - contT > 500u) {
      contT = agora; salvosLer();
    } }
  if (trilhaT0) {
    float t = (float)(agora - trilhaT0) / 390.0f;
    if (t >= 1.0f) { trilhaX = trilhaPara; trilhaT0 = 0; }
    else trilhaX = trilhaDe + (trilhaPara - trilhaDe) * modal21_bezier(0.22f, 0.82f, 0.24f, 1.0f, t);
  }
  // Abas: so o rotulo da aba em foco se expande (300 ms; rotulo 120 ms apos 45).
  for (int i = 0; i < 5; i++) {
    float alvo = (area == F_NAV && navFoco == i && i < 4) ? 1.0f : 0.0f;
    if (reduzido()) navLarg[i] = navRot[i] = alvo;
    else {
      navLarg[i] = anim_rampa(navLarg[i], alvo, dt, 300.0f);
      navRot[i] = alvo > 0.5f ? (navLarg[i] > 0.15f ? anim_rampa(navRot[i], 1.0f, dt, 120.0f) : 0.0f)
                              : anim_rampa(navRot[i], 0.0f, dt, 120.0f);
    }
  }
}

// --- desenho ---------------------------------------------------------------

static void corHex(unsigned c, float *r, float *g, float *b, float *a) {
  *r = ((c >> 24) & 255) / 255.0f; *g = ((c >> 16) & 255) / 255.0f;
  *b = ((c >> 8) & 255) / 255.0f;  *a = (c & 255) / 255.0f;
}
static void cor(GfxRect r, float raio, unsigned c, float a) {
  float cr, cg, cb, ca; corHex(c, &cr, &cg, &cb, &ca);
  gfx_cor(r, raio, cr, cg, cb, ca * a);
}

static void imagem(const char *url, GfxRect r, float raio, float a, float larg) {
  GLuint t = url && url[0] ? tex_obter_larg(url, larg) : 0;
  if (!t) { cor(r, raio, 0x202839FFu, a); return; }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 1, 1, 1, a);
  gfx_tex_aspect_atual = 0.0f;
}

static const char *capaUrl(const CatItem *c) {
  return c ? posterprov_card(c->imdb, c->tmdb, c->tipo, c->poster) : NULL;
}

// Arte panoramica acima da fileira (#scenery bottom 213), com a aproximacao de
// 15 s e a troca de 520 ms; a anterior fica ate a nova estar pronta.
static void cena(const CatItem *c, float a, int cheia) {
  const char *url = c ? c->backdrop : NULL;
  Uint32 agora = SDL_GetTicks();
  if (url && url[0] && tex_obter_larg(url, 1920.0f) && strcmp(url, cenaUrl)) {
    snprintf(cenaAntes, sizeof cenaAntes, "%s", cenaUrl);
    snprintf(cenaUrl, sizeof cenaUrl, "%s", url);
    cenaT0 = agora;
  }
  float h = cheia ? 1080.0f : 867.0f;
  float u = (cenaT0 && !reduzido()) ? anim_clamp((float)(agora - cenaT0) / 520.0f, 0, 1) : 1.0f;
  float s = reduzido() ? 1.0f : 1.01f + 0.075f * modal21_bezier(0.21f, 0.6f, 0.3f, 1.0f,
                                   anim_clamp((float)(agora - cenaT0) / 15000.0f, 0, 1));
  // transform-origin 72% 39%
  GfxRect r = { 1920.0f * 0.72f * (1.0f - s), h * 0.39f * (1.0f - s), 1920.0f * s, h * s };
  if (cenaAntes[0] && u < 1.0f) {
    GLuint t = tex_obter_larg(cenaAntes, 1920.0f);
    if (t) { gfx_tex_aspect_atual = tex_aspecto(cenaAntes);
             gfx_rect((GfxRect){ 0, 0, 1920.0f, h }, t, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, a * (1.0f - u));
             gfx_tex_aspect_atual = 0.0f; }
  }
  if (cenaUrl[0]) {
    GLuint t = tex_obter_larg(cenaUrl, 1920.0f);
    if (t) {
      gfx_recorte(0, 0, 1920.0f, h);
      gfx_tex_aspect_atual = tex_aspecto(cenaUrl);
      gfx_rect(r, t, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, a * u);
      gfx_tex_aspect_atual = 0.0f;
      gfx_sem_recorte();
    }
  }
}

// #shade + #light: leitura a esquerda e embaixo, luz da noite da obra.
static void sombras(const float noite[3], float luz, float a) {
  GfxRect t = { 0, 0, 1920.0f, 1080.0f };
  { float pos[4] = { 0.0f, 0.28f, 0.52f, 0.78f };
    unsigned c[4] = { 0x040711FAu, 0x070914BDu, 0x07091440u, 0x07091400u };
    for (int i = 0; i < 4; i++) c[i] = (c[i] & 0xFFFFFF00u) | (unsigned)((c[i] & 255) * a);
    gfx_degrade(t, 0, 1, 4, pos, c); }
  { float pos[4] = { 0.0f, 0.36f, 0.63f, 0.80f };   // de cima: 0deg invertido
    unsigned c[4] = { 0x030610BAu, 0x03061019u, 0x070A1100u, 0x070A11DFu };
    for (int i = 0; i < 4; i++) c[i] = (c[i] & 0xFFFFFF00u) | (unsigned)((c[i] & 255) * a);
    gfx_degrade(t, 0, 0, 4, pos, c);
    cor((GfxRect){ 0, 864.0f, 1920.0f, 216.0f }, 0, 0x070A11FFu, a); }
  gfx_luz_canto(t, 0, 1920.0f * 0.12f, 1080.0f * 0.65f, 900.0f, noite[0], noite[1], noite[2], luz * a);
}

static float textoW(TxtEstilo e, const char *s) { return (float)txt_largura(e, s); }

static void linha(TxtEstilo e, const char *s, float x, float cy, unsigned c, float a) {
  float cr, cg, cb, ca; corHex(c, &cr, &cg, &cb, &ca);
  TxtLinha l = txt_linha(e, s, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255);
  txt_desenhar_alpha(l, x, cy - l.h * 0.5f, a * ca);
}
static float linhaCorta(TxtEstilo e, const char *s, float x, float cy, float maxW, unsigned c, float a) {
  float cr, cg, cb, ca; corHex(c, &cr, &cg, &cb, &ca);
  TxtLinha l = txt_linha_corta(e, s, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, maxW);
  txt_desenhar_alpha(l, x, cy - l.h * 0.5f, a * ca);
  return (float)l.w;
}

// Botao em pilula (.steps/#actions): 60 de altura, 32 de folga, icone 22 a 10.
static float botaoFolga = 32.0f;     // 32; o Mix usa 21 (cinema.css)
static float botaoLarg(const char *icone, const char *rot, int foco) {
  return botaoFolga * 2.0f + (icone ? 32.0f : 0.0f) + textoW(foco ? TXT_PA_BOTF : TXT_PA_BOT, rot);
}
static float botao(float x, float y, const char *icone, const char *rot, int foco, float a) {
  float w = botaoLarg(icone, rot, foco);
  GfxRect r = { x, y, w, 60.0f };
  if (foco) {
    gfx_sombra_caixa(r, 30.0f, 0, 12.0f, 32.0f, 0x00000066u);
    cor(r, 0.5f, 0xF4F5F7FFu, a);
  } else {
    if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.0f, a);
    cor(r, 0.5f, 0xFFFFFF14u, a);
    cor((GfxRect){ x + 30.0f, y, w - 60.0f, 1.0f }, 0, 0xFFFFFF1Au, a);
  }
  unsigned c = foco ? 0x0B0C0EFFu : 0xF3F2EFFFu;
  float cx = x + botaoFolga;
  if (icone) {
    float cr, cg, cb, ca; corHex(c, &cr, &cg, &cb, &ca);
    gfx_icone((GfxRect){ cx, y + 19.0f, 22.0f, 22.0f }, icone, cr, cg, cb, a);
    cx += 32.0f;
  }
  linha(foco ? TXT_PA_BOTF : TXT_PA_BOT, rot, cx, y + 30.0f, c, a);
  return w;
}

static void kbd(float *x, float cy, const char *icone1, const char *icone2, const char *txt, const char *rot, float a) {
  float w = 20.0f + (icone1 ? 16.0f : 0) + (icone2 ? 22.0f : 0) + (txt ? textoW(TXT_PA_KBD, txt) : 0);
  GfxRect r = { *x, cy - 15.0f, w, 30.0f };
  cor(r, 8.0f / 30.0f, 0xFFFFFF12u, a);
  gfx_anel(r, 8.0f / 30.0f, 1.0f, 1, 1, 1, 0.10f * a);
  float ix = *x + 10.0f;
  if (icone1) { gfx_icone((GfxRect){ ix, cy - 8.0f, 16.0f, 16.0f }, icone1, 1, 1, 1, a); ix += 16.0f; }
  if (icone2) { gfx_icone((GfxRect){ ix + 6.0f, cy - 8.0f, 16.0f, 16.0f }, icone2, 1, 1, 1, a); ix += 22.0f; }
  if (txt) linha(TXT_PA_KBD, txt, ix, cy, 0xFFFFFFFFu, a);
  *x += w + 10.0f;
  linha(TXT_PA_DICA, rot, *x, cy, 0xF3F2EFE0u, a);
  *x += textoW(TXT_PA_DICA, rot) + 32.0f;
}

static void rodape(const char *rotOk, float a) {
  float x = PA_X, cy = 1038.0f;
  Uint32 agora = SDL_GetTicks();
  // Nos 6 s do Desfazer o OK abre a confirmacao da ilha.
  if (desfazerAte && !SDL_TICKS_PASSED(agora, desfazerAte) && vista == V_INICIO
      && (area == F_CAPA || area == F_ACAO))
    rotOk = i18n("Abrir confirma\xc3\xa7\xc3\xa3o");
  kbd(&x, cy, "aj_arrow-left", "aj_arrow-right", NULL, i18n("Navegar"), a);
  kbd(&x, cy, "aj_arrow-up", "aj_arrow-down", NULL, i18n("Mudar de \xc3\xa1rea"), a);
  kbd(&x, cy, NULL, NULL, "OK", rotOk, a);
  kbd(&x, cy, NULL, NULL, "Esc", i18n("Voltar"), a);
  // Estado a direita (#status, #b3dcd4): o foco no Movimento diz o que o OK faz.
  const char *st = NULL; float sa = 1.0f;
  if (area == F_NAV && navFoco == 4 && vista == V_INICIO && !(statusT0 && agora - statusT0 < 6000u))
    st = reduzLocal ? i18n("Movimento reduzido") : i18n("Reduzir movimento");
  else if (status[0] && statusT0 && agora - statusT0 < 6000u) {
    st = status;
    float resta = (float)(6000u - (agora - statusT0));
    if (resta < 300.0f && !reduzido()) sa = resta / 300.0f;
  }
  if (st && st[0]) {
    float w = textoW(TXT_PA_DICA, st);
    linha(TXT_PA_DICA, st, PA_DIR - w, cy, 0xB3DCD4FFu, a * sa);
  }
}

// Marca + "Explorar" e o menu de abas (icone 56; a aba em foco abre o rotulo).
static void cabecalho(int comMenu, float a) {
  gfx_sense_fluxo((GfxRect){ 86.0f, 45.0f, 36.0f, 36.0f }, 18.0f, 0.0f, 5, a);
  linha(TXT_PA_MARCA, i18n("Explorar"), 135.0f, 63.0f, 0xF3F2EFFFu, a);
  if (!comMenu) return;
  static const char *icones[4] = { "aj_tv-minimal-play", "aj_sparkle", "aj_shuffle", "aj_bookmark" };
  char rotSalvos[64];
  snprintf(rotSalvos, sizeof rotSalvos, i18n("Salvos \xc2\xb7 %d"), nSalvos);
  const char *rots[4] = { i18n("Para agora"), i18n("3 perguntas"), i18n("Mix"), rotSalvos };
  float larg[4], total = 10.0f;
  for (int i = 0; i < 4; i++) {
    float aberto = 48.0f + 10.0f + textoW(TXT_PA_BOTF, rots[i]) + 22.0f;
    larg[i] = 56.0f + (aberto - 56.0f) * anim_suave(navLarg[i]);
    total += larg[i] + (i < 3 ? 4.0f : 0.0f);
  }
  GfxRect p = { 318.0f, 31.0f, total, 64.0f };
  if (ajustes_vidro()) gfx_vidro_painel(p, 0.5f, 0.55f, a);
  { float pos[3] = { 0.0f, 0.5f, 1.0f };
    unsigned c[3] = { 0x303646DEu, 0x191F2EDBu, 0x161B29DFu };
    for (int i = 0; i < 3; i++) c[i] = (c[i] & 0xFFFFFF00u) | (unsigned)((c[i] & 255) * a);
    gfx_degrade(p, 32.0f, 0, 3, pos, c); }
  cor((GfxRect){ p.x + 32.0f, p.y, p.w - 64.0f, 1.0f }, 0, 0xFFFFFF1Au, a);
  float x = p.x + 5.0f;
  int atualModo = lista.modo == M_CONEX ? M_TODOS : lista.modo;
  for (int i = 0; i < 4; i++) {
    GfxRect b = { x, p.y + 4.0f, larg[i], 56.0f };
    int foco = area == F_NAV && navFoco == i && vista == V_INICIO;
    if (foco) cor(b, 0.5f, 0xF4F5F7FFu, a);
    else if (i == atualModo) cor(b, 0.5f, 0xFFFFFF24u, a);
    float ix = b.x + (larg[i] > 60.0f ? 24.0f : 18.0f);
    unsigned c = foco ? 0x0B0C0EFFu : 0xF3F2EFFFu;
    float cr, cg, cb, ca; corHex(c, &cr, &cg, &cb, &ca);
    gfx_icone((GfxRect){ ix, b.y + 18.0f, 20.0f, 20.0f }, icones[i], cr, cg, cb, a);
    if (navRot[i] > 0.01f) {
      gfx_recorte(b.x, b.y, b.w, b.h);
      linha(TXT_PA_BOTF, rots[i], ix + 30.0f, b.y + 28.0f, c, a * navRot[i]);
      gfx_sem_recorte();
    }
    x += larg[i] + 4.0f;
  }
  // Movimento: disco de vidro a esquerda da ilha do relogio.
  GfxRect m = { xIlha - 17.0f - 56.0f, 34.0f, 56.0f, 56.0f };
  int mf = area == F_NAV && navFoco == 4 && vista == V_INICIO;
  if (mf) cor(m, 0.5f, 0xF4F5F7FFu, a);
  else { if (ajustes_vidro()) gfx_vidro_chip(m, 0.5f, 0.0f, a); cor(m, 0.5f, 0x0E0F12CCu, a); }
  if (reduzLocal) gfx_anel(m, 0.5f, 2.0f, 0.66f, 0.86f, 1.0f, a);
  { unsigned c = mf ? 0x0B0C0EFFu : 0xF3F2EFFFu; float cr, cg, cb, ca; corHex(c, &cr, &cg, &cb, &ca);
    gfx_icone((GfxRect){ m.x + 17.0f, m.y + 17.0f, 22.0f, 22.0f }, "aj_sliders-horizontal", cr, cg, cb, a); }
}

static void capa(const CatItem *c, GfxRect r, int sel, int ativa, float a) {
  float raio = 19.0f / r.w;
  if (sel) {
    gfx_sombra_caixa(r, 19.0f, 0, 12.0f, 32.0f, 0x00000066u);
    GfxRect anel = { r.x - 4.0f, r.y - 4.0f, r.w + 8.0f, r.h + 8.0f };
    cor(anel, 23.0f / anel.w, 0xFFFFFFFFu, a);
  }
  imagem(capaUrl(c), r, raio, a * (sel || ativa ? 1.0f : 0.84f), 220.0f);
  // Selo de salvo: vidro 12 de raio no canto (right 9, top 9) com o check.
  if (ehSalvo(c)) {
    GfxRect st = { r.x + r.w - 9.0f - 40.0f, r.y + 9.0f, 40.0f, 37.0f };
    if (ajustes_vidro()) gfx_vidro_chip(st, 12.0f / 37.0f, 0.0f, a);
    cor(st, 12.0f / 37.0f, 0x0E0F12CCu, a);
    gfx_icone((GfxRect){ st.x + 9.0f, st.y + 7.5f, 22.0f, 22.0f }, "aj_check", 1, 1, 1, a);
  }
}

static void fileira(const char *titulo, float topo, float a, int esconderAtual) {
  float cy = topo + 21.0f;
  linha(TXT_PA_H2, titulo, PA_X, cy, 0xF3F2EFFFu, a);
  char cont[32];
  snprintf(cont, sizeof cont, i18n("%d de %d"), lista.n ? lista.pos + 1 : 0, lista.n);
  float bx = PA_DIR - 122.0f;
  float tw = textoW(TXT_PA_CONT, cont);
  linha(TXT_PA_CONT, cont, bx - 16.0f - tw, cy, 0xDFE6F0FFu, a);
  cor((GfxRect){ bx, cy - 2.0f, 122.0f, 4.0f }, 0.5f, 0xFFFFFF2Bu, a);
  float tom[3], noite[3]; tomDe(atual(NULL), tom, noite);
  if (lista.n) gfx_cor((GfxRect){ bx, cy - 2.0f, 122.0f * (lista.pos + 1) / lista.n, 4.0f }, 0.5f, tom[0], tom[1], tom[2], a);
  float y = topo + 42.0f + 29.0f;
  gfx_recorte(0, y - 30.0f, 1920.0f, PA_CAPA_H + 60.0f);
  for (int i = 0; i < lista.n; i++) {
    float x = PA_X + PA_PASSO * i + trilhaX;
    if (x > 1920.0f || x + PA_CAPA_W < 0) continue;
    if (esconderAtual && i == lista.pos) continue;    // a capa esta voando
    const CatItem *c = itemDe(lista.ids[i], NULL);
    capa(c, (GfxRect){ x, y, PA_CAPA_W, PA_CAPA_H }, area == F_CAPA && i == lista.pos && vista == V_INICIO,
         i == lista.pos, a);
  }
  gfx_sem_recorte();
}

static void destaque(const CatItem *c, float a, float dy) {
  float tom[3], noite[3]; tomDe(c, tom, noite);
  char kick[200], gen[64], dur[32], meta[256];
  generoDe(c, gen, sizeof gen);
  duracaoTxt(minutosDe(c), dur, sizeof dur);
  if (c->direcao[0]) snprintf(kick, sizeof kick, i18n("Dire\xc3\xa7\xc3\xa3o de %s"), c->direcao);
  else snprintf(kick, sizeof kick, "%s", lista.modo == M_SALVOS ? i18n("Seus salvos") : i18n("Escolhas do Sense"));
  float y = 165.0f + dy;
  gfx_icone((GfxRect){ PA_X + 1.0f, y + 1.0f, 24.0f, 24.0f }, "aj_sparkle", tom[0], tom[1], tom[2], a);
  linhaCorta(TXT_PA_KICK, kick, PA_X + 38.0f, y + 13.5f, 900.0f, 0xEDF1FAFFu, a);
  // Logo em contain a esquerda (738 x 136); sem logo, o nome em 88.
  GfxRect lr = { PA_X + 1.0f, y + 40.0f, 738.0f, 136.0f };
  GLuint lt = c->logo[0] ? tex_obter_logo_larg(c->logo, 738.0f) : 0;
  if (lt) {
    float asp = tex_aspecto(c->logo);
    float w = lr.w, h = asp > 0 ? w / asp : lr.h;
    if (h > lr.h) { h = lr.h; w = h * asp; }
    gfx_tex_aspect_atual = asp;
    gfx_rect((GfxRect){ lr.x, lr.y + (lr.h - h) * 0.5f, w, h }, lt, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0.0f;
  } else {
    linhaCorta(TXT_PA_TIT74, c->titulo, lr.x, lr.y + lr.h * 0.5f, 1000.0f, 0xF6F8FFFFu, a);
  }
  // Nome · ano · duracao · genero, pontos de 5 px a 19 de cada lado.
  float x = PA_X + 1.0f, cy = y + 206.0f;
  const char *partes[4]; int np = 0;
  char ano[8] = "";
  if (anoDe(c)) snprintf(ano, sizeof ano, "%d", anoDe(c));
  partes[np++] = c->titulo; if (ano[0]) partes[np++] = ano;
  if (dur[0]) partes[np++] = dur; if (gen[0]) partes[np++] = gen;
  for (int i = 0; i < np; i++) {
    if (i) { cor((GfxRect){ x + 19.0f, cy - 2.5f, 5.0f, 5.0f }, 0.5f, 0xBCC5D3FFu, a); x += 43.0f; }
    x += linhaCorta(TXT_PA_META, partes[i], x, cy, 600.0f, 0xE4E8EFFFu, a);
  }
  snprintf(meta, sizeof meta, "%s", c->sinopse);
  txt_bloco_corta(TXT_PA_SIN, c->sinopse, 0xE2, 0xE5, 0xEE, PA_X + 1.0f, y + 241.0f, 850.0f, 36.4f, a, 2);
}

static void acoes(const CatItem *c, int idx, float y, float xFim, float a) {
  int salvo = ehSalvo(c);
  const char *rot[2] = { i18n("Ver ficha"), salvo ? i18n("Salvo") : i18n("Salvar") };
  const char *ic[2] = { "aj_info", salvo ? "aj_check" : "aj_bookmark" };
  float x = PA_X;
  (void)idx;
  if (xFim > 0) {   // alinhado a direita (conexoes)
    float w = botaoLarg(ic[0], rot[0], area == F_ACAO && acaoFoco == 0) + 12.0f
            + botaoLarg(ic[1], rot[1], area == F_ACAO && acaoFoco == 1);
    x = xFim - w;
  }
  for (int i = 0; i < 2; i++)
    x += botao(x, y, ic[i], rot[i], area == F_ACAO && acaoFoco == i && vista == V_INICIO, a) + 12.0f;
}

// Ponte das conexoes: origem a esquerda, motivo no meio, destino a direita.
static void ponte(float a) {
  const CatItem *o = itemDe(lista.pai, NULL), *d = atual(NULL);
  if (!o || !d) return;
  float tom[3], noite[3]; tomDe(d, tom, noite);
  // Trilha: os nomes da pilha, separados por ›.
  char tr[512] = "";
  for (int i = 0; i < nPilha; i++) {
    const CatItem *c = itemDe(pilha[i].ids[pilha[i].pos], NULL);
    if (!c) continue;
    if (tr[0]) strncat(tr, "\xe3\x80\x80\xe2\x80\xba\xe3\x80\x80", sizeof tr - strlen(tr) - 1);
    strncat(tr, c->titulo, sizeof tr - strlen(tr) - 1);
  }
  linhaCorta(TXT_PA_TRILHA, tr, PA_X, 143.0f + 14.0f, 1748.0f, 0xCCD9ECFFu, a);
  float y = 143.0f + 28.0f + 28.0f;
  const CatItem *lado[2] = { o, d };
  for (int k = 0; k < 2; k++) {
    const CatItem *c = lado[k];
    GfxRect img = { k == 0 ? PA_X : PA_DIR - 208.0f, y, 208.0f, 312.0f };
    gfx_sombra_caixa(img, 17.0f, 0, 12.0f, 40.0f, 0x00000077u);
    imagem(capaUrl(c), img, 17.0f / 208.0f, a, 220.0f);
    char l1[64] = "", dur[32];
    duracaoTxt(minutosDe(c), dur, sizeof dur);
    if (anoDe(c)) snprintf(l1, sizeof l1, "%d \xc2\xb7 %s", anoDe(c), dur);
    else snprintf(l1, sizeof l1, "%s", dur);
    float tx = k == 0 ? img.x + 208.0f + 33.0f : img.x - 33.0f;
    float cy = y + 156.0f;
    const char *ls[3] = { c->titulo, l1, c->direcao };
    float hs[3] = { -40.0f, 16.0f, 46.0f };
    for (int i = 0; i < 3; i++) {
      if (!ls[i][0]) continue;
      TxtEstilo e = i == 0 ? TXT_PA_PAR : TXT_PA_RAZ;
      float w = fminf(textoW(e, ls[i]), 380.0f);
      linhaCorta(e, ls[i], k == 0 ? tx : tx - w, cy + hs[i], 380.0f, i == 0 ? 0xF6F8FFFFu : 0xD7DFEDFFu, a);
    }
  }
  // Fio no meio: elo, linhas que somem nas pontas, motivo e valor no tom.
  int lg = ligacao(o, d);
  char gen[64], val[160];
  generoDe(d, gen, sizeof gen);
  const char *mot = lg == 3 ? i18n("Mesma dire\xc3\xa7\xc3\xa3o") : lg == 2 ? i18n("Mesmo g\xc3\xaanero") : i18n("Mesmo ano de estreia");
  if (lg == 3) snprintf(val, sizeof val, "%s", d->direcao);
  else if (lg == 2) snprintf(val, sizeof val, "%s", gen);
  else snprintf(val, sizeof val, "%d", anoDe(d));
  float cx = 960.0f, cy = y + 100.0f;
  { float pos[2] = { 0.0f, 1.0f };
    unsigned c0 = ((unsigned)(tom[0] * 255) << 24) | ((unsigned)(tom[1] * 255) << 16) | ((unsigned)(tom[2] * 255) << 8);
    unsigned ca[2] = { c0, c0 | (unsigned)(255 * a) }, cb[2] = { c0 | (unsigned)(255 * a), c0 };
    gfx_degrade((GfxRect){ cx - 230.0f, cy - 1.0f, 188.0f, 2.0f }, 0, 1, 2, pos, ca);
    gfx_degrade((GfxRect){ cx + 42.0f, cy - 1.0f, 188.0f, 2.0f }, 0, 1, 2, pos, cb); }
  gfx_icone((GfxRect){ cx - 21.5f, cy - 21.5f, 43.0f, 43.0f }, "aj_link", tom[0], tom[1], tom[2], a);
  float w = textoW(TXT_PA_RAZ, mot);
  linha(TXT_PA_RAZ, mot, cx - w * 0.5f, cy + 55.0f, 0xF3F2EFFFu, a);
  w = fminf(textoW(TXT_PA_FIO, val), 460.0f);
  { TxtLinha l = txt_linha_corta(TXT_PA_FIO, val, (int)(tom[0] * 255), (int)(tom[1] * 255), (int)(tom[2] * 255), 255, 460.0f);
    txt_desenhar_alpha(l, cx - l.w * 0.5f, cy + 98.0f - l.h * 0.5f, a); }
}

// Texto em degrade horizontal (o "Mix surpresa" do prototipo): a linha em
// branco, desenhada em faixas verticais, cada uma no seu tom.
static void linhaDegrade(TxtEstilo e, const char *s, float x, float cy, int n,
                         const float *pos, const unsigned *cores, float a) {
  TxtLinha l = txt_linha(e, s, 255, 255, 255, 255);
  float y = cy - l.h * 0.5f;
  const int FAIXAS = 32;
  for (int i = 0; i < FAIXAS; i++) {
    float t0 = (float)i / FAIXAS, tm = (i + 0.5f) / FAIXAS;
    int k = 0;
    while (k < n - 2 && tm > pos[k + 1]) k++;
    float u = anim_clamp((tm - pos[k]) / (pos[k + 1] - pos[k]), 0, 1);
    float c0[4], c1[4];
    corHex(cores[k], &c0[0], &c0[1], &c0[2], &c0[3]);
    corHex(cores[k + 1], &c1[0], &c1[1], &c1[2], &c1[3]);
    gfx_recorte(x + l.w * t0, y - 4.0f, l.w / FAIXAS + 1.0f, l.h + 8.0f);
    txt_desenhar_tom(l, x, y, c0[0] + (c1[0] - c0[0]) * u, c0[1] + (c1[1] - c0[1]) * u,
                     c0[2] + (c1[2] - c0[2]) * u, a);
  }
  gfx_sem_recorte();
}

static void duracaoCurta(int min, char *dst, size_t cap) {
  if (min <= 0) dst[0] = 0;
  else snprintf(dst, cap, "%dh%02d", min / 60, min % 60);
}

// Linha de meta com pontos de 5 px (19 de cada lado).
static void metaPontos(TxtEstilo e, const char **partes, int np, float x, float cy, float a) {
  int feitas = 0;
  for (int i = 0; i < np; i++) {
    if (!partes[i] || !partes[i][0]) continue;
    if (feitas++) { cor((GfxRect){ x + 19.0f, cy - 2.5f, 5.0f, 5.0f }, 0.5f, 0xBCC5D3FFu, a); x += 43.0f; }
    x += linhaCorta(e, partes[i], x, cy, 600.0f, 0xE4E8EFFFu, a);
  }
}

// MIX SURPRESA (d22-d28): resumo a esquerda, grade 4 x 2 a direita, fundo
// com a arte do filme em foco a 23% e desfocada (textura pequena ampliada).
static void mixTela(const CatItem *c, int idx, float a, float dy, int voando) {
  if (c && c->backdrop[0]) {
    GLuint t = tex_obter_larg(c->backdrop, 96.0f);
    if (t) { gfx_tex_aspect_atual = tex_aspecto(c->backdrop);
             gfx_rect((GfxRect){ -40.0f, -40.0f, 2000.0f, 1160.0f }, t, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, 0.23f * a);
             gfx_tex_aspect_atual = 0.0f; }
  }
  float x = PA_X, y = dy;
  // Sense | Sorteio N
  gfx_sense_fluxo((GfxRect){ x + 1.0f, 175.0f + y, 34.0f, 34.0f }, 17.0f, 0.0f, 5, a);
  float w = textoW(TXT_PA_H2, i18n("Sense"));
  linha(TXT_PA_H2, i18n("Sense"), x + 49.0f, 192.0f + y, 0xF3F2EFFFu, a);
  cor((GfxRect){ x + 49.0f + w + 17.0f, 180.0f + y, 1.0f, 24.0f }, 0, 0xFFFFFF40u, a);
  char sr[40];
  snprintf(sr, sizeof sr, i18n("Sorteio %d"), sorteio);
  linha(TXT_PA_BOT, sr, x + 49.0f + w + 35.0f, 192.0f + y, 0xF3F2EFA8u, a);
  { float pos[5] = { 0.0f, 0.2f, 0.52f, 0.7f, 1.0f };
    unsigned cs[5] = { 0xFFFFFFFFu, 0xE9F4FFFFu, 0xB6CFFFFFu, 0xBDBDFFFFu, 0xEED8FAFFu };
    linhaDegrade(TXT_PA_MIX, i18n("Mix surpresa"), x - 2.0f, 278.0f + y, 5, pos, cs, a); }
  char p[200];
  snprintf(p, sizeof p, i18n("O Sense sorteia %d dos %d filmes dispon\xc3\xadveis, sem repetir t\xc3\xadtulos na grade."),
           lista.n, mixFonte);
  txt_bloco_corta(TXT_PA_FSIN, p, 0xD4, 0xDA, 0xE6, x, 348.0f + y, 590.0f, 38.0f, a, 2);
  // 4 generos · 4 novidades
  { char gs[PA_MIX][64]; int ng = 0;
    for (int i = 0; i < lista.n; i++) {
      char g[64]; generoDe(itemDe(lista.ids[i], NULL), g, sizeof g);
      if (!g[0]) continue;
      int rep = 0; for (int k = 0; k < ng; k++) if (!strcmp(gs[k], g)) rep = 1;
      if (!rep && ng < PA_MIX) snprintf(gs[ng++], 64, "%s", g);
    }
    char nb[16]; float sx = x, cy = 467.0f + y;
    snprintf(nb, sizeof nb, "%d", ng);
    linha(TXT_PA_FIO, nb, sx, cy, 0xF3F2EFFFu, a); sx += textoW(TXT_PA_FIO, nb) + 12.0f;
    const char *gl = ng == 1 ? i18n("g\xc3\xaanero") : i18n("g\xc3\xaaneros");
    linha(TXT_PA_META, gl, sx, cy, 0xF3F2EFFFu, a); sx += textoW(TXT_PA_META, gl);
    int nn = mixNovidades();
    if (sorteio > 1 && nn > 0) {
      cor((GfxRect){ sx + 20.0f, cy - 2.5f, 5.0f, 5.0f }, 0.5f, 0x8994A6FFu, a); sx += 45.0f;
      snprintf(nb, sizeof nb, "%d", nn);
      linha(TXT_PA_FIO, nb, sx, cy, 0xF3F2EFFFu, a); sx += textoW(TXT_PA_FIO, nb) + 12.0f;
      linha(TXT_PA_META, nn == 1 ? i18n("novidade") : i18n("novidades"), sx, cy, 0xF3F2EFFFu, a);
    } }
  // Acoes: Ver ficha, Salvar/Salvo, Sortear novamente (folga 21)
  { int salvo = ehSalvo(c);
    const char *rot[3] = { i18n("Ver ficha"), salvo ? i18n("Salvo") : i18n("Salvar"), i18n("Sortear novamente") };
    const char *ic[3] = { "aj_info", salvo ? "aj_check" : "aj_bookmark", "aj_shuffle" };
    float bx = x;
    botaoFolga = 21.0f;
    for (int i = 0; i < 3; i++) {
      float ba = (i == 2 && lista.n <= 1) ? 0.45f : 1.0f;   // 1 filme: sem novo sorteio
      bx += botao(bx, 513.0f + y, ic[i], rot[i], area == F_ACAO && acaoFoco == i && vista == V_INICIO, a * ba) + 12.0f;
    }
    botaoFolga = 32.0f; }
  (void)idx;
  // Filme em foco
  cor((GfxRect){ x, 627.0f + y, 630.0f, 1.0f }, 0, 0xFFFFFF30u, a);
  linha(TXT_PA_CAP, i18n("Filme em foco"), x, 666.0f + y, 0xF3F2EFFFu, a);
  if (c) {
    float my;
    GLuint lt = c->logo[0] ? tex_obter_logo_larg(c->logo, 480.0f) : 0;
    if (lt) {
      float asp = tex_aspecto(c->logo), lw = 480.0f, lh = asp > 0 ? lw / asp : 108.0f;
      if (lh > 108.0f) { lh = 108.0f; lw = lh * asp; }
      gfx_tex_aspect_atual = asp;
      gfx_rect((GfxRect){ x, 690.0f + y + (108.0f - lh), lw, lh }, lt, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a);
      gfx_tex_aspect_atual = 0.0f;
      my = 825.0f;
    } else {
      linhaCorta(TXT_PA_ESC, c->titulo, x, 711.0f + y, 630.0f, 0xF6F8FFFFu, a);
      my = 762.0f;
    }
    char ano[8] = "", dur[32], gen[64];
    if (anoDe(c)) snprintf(ano, sizeof ano, "%d", anoDe(c));
    duracaoTxt(minutosDe(c), dur, sizeof dur);
    generoDe(c, gen, sizeof gen);
    const char *ps[3] = { ano, dur, gen };
    metaPontos(TXT_PA_BOT, ps, 3, x, my + y, a);
    txt_bloco_corta(TXT_PA_TRILHA, c->sinopse, 0xD4, 0xDA, 0xE6, x, my + 29.0f + y, 600.0f, 34.0f, a, 2);
  }
  // Grade
  for (int i = 0; i < lista.n; i++) {
    const CatItem *k = itemDe(lista.ids[i], NULL);
    GfxRect r = capaRect(i);
    r.y += y;
    int sel = area == F_CAPA && i == lista.pos && vista == V_INICIO;
    if (!(voando && i == lista.pos)) capa(k, r, sel, 1, a);
    if (mixNovo[i]) {
      float nw = textoW(TXT_PA_NOVO, i18n("Novo")) + 24.0f;
      GfxRect nr = { r.x + 10.0f, r.y + 10.0f, nw, 32.0f };
      if (ajustes_vidro()) gfx_vidro_chip(nr, 8.0f / 32.0f, 0.0f, a);
      cor(nr, 8.0f / 32.0f, 0x0E0F12CCu, a);
      linha(TXT_PA_NOVO, i18n("Novo"), nr.x + 12.0f, nr.y + 16.0f, 0xF3F2EFFFu, a);
    }
    if (!k) continue;
    linhaCorta(TXT_PA_CAP, k->titulo, r.x, r.y + r.h + 12.0f + 14.0f, PA_MIX_W, 0xFFFFFFFFu, a);
    char g[64], d[16], ln[96];
    generoDe(k, g, sizeof g); duracaoCurta(minutosDe(k), d, sizeof d);
    if (g[0] && d[0]) snprintf(ln, sizeof ln, "%s \xc2\xb7 %s", g, d);
    else snprintf(ln, sizeof ln, "%s", g[0] ? g : d);
    linhaCorta(TXT_PA_RUN, ln, r.x, r.y + r.h + 41.0f + 11.0f, PA_MIX_W, 0xBFCBDFFFu, a);
  }
}

static void inicio(float a) {
  int idx; const CatItem *c = atual(&idx);
  float tom[3], noite[3]; tomDe(c, tom, noite);
  int conex = lista.modo == M_CONEX;
  if (c) cena(c, conex ? 0.28f * a : a, 0);
  sombras(noite, 0.54f, a);
  float pg = 1.0f, dy = 0.0f;
  if (paginaT0) {
    float t = anim_clamp((float)(SDL_GetTicks() - paginaT0) / 300.0f, 0, 1);
    float e = modal21_bezier(0.2f, 0.78f, 0.2f, 1.0f, t);
    pg = 0.1f + 0.9f * e; dy = 10.0f * (1.0f - e);
    if (t >= 1.0f) paginaT0 = 0;
  }
  cabecalho(1, a);
  if (!c) {
    linha(TXT_PA_H2, i18n("Carregando cat\xc3\xa1logo\xe2\x80\xa6"), PA_X, 646.0f, 0xF3F2EFFFu, a);
    rodape(i18n("Selecionar"), a);
    return;
  }
  int voando = voltaT0 != 0;
  if (lista.modo == M_MIX) {
    mixTela(c, idx, a * pg, dy, voando);
    rodape(area == F_CAPA ? i18n("Ver ficha") : i18n("Selecionar"), a);
    return;
  }
  if (conex) {
    ponte(a * pg);
    acoes(c, idx, 545.0f + dy, PA_DIR, a * pg);
    char t[200];
    const CatItem *o = itemDe(lista.pai, NULL);
    snprintf(t, sizeof t, i18n("Conex\xc3\xb5\x65s com %s"), o ? o->titulo : "");
    fileira(t, 630.0f + dy, a * pg, voando);
  } else {
    destaque(c, a * pg, dy);
    acoes(c, idx, 518.0f + dy, 0, a * pg);
    fileira(lista.modo == M_SALVOS ? i18n("Seus salvos") : i18n("Escolhas do Sense"), 625.0f + dy, a * pg, voando);
  }
  rodape(area == F_CAPA ? i18n("Ver ficha") : i18n("Selecionar"), a);
}

// Texto da ficha: y +20 -> y, alfa 0 -> 1, 315 ms, comeco 80 + 36 x indice.
static float subir(int i, float *dy) {
  if (!fichaT0) { *dy = 0; return 1.0f; }
  float ms = (float)(SDL_GetTicks() - fichaT0) - (i < 0 ? 235.0f : 80.0f + 36.0f * i);
  float t = anim_clamp(ms / 315.0f, 0, 1);
  float e = modal21_bezier(0.2f, 0.8f, 0.2f, 1.0f, t);
  *dy = 20.0f * (1.0f - e);
  return e;
}

static void ficha(float a) {
  int idx; const CatItem *c = atual(&idx);
  if (!c) return;
  float tom[3], noite[3]; tomDe(c, tom, noite);
  cena(c, 0.84f * a, 1);
  { float pos[3] = { 0.0f, 0.63f, 1.0f };
    unsigned cc[3] = { 0x040611DAu, 0x060914A8u, 0x05071524u };
    gfx_degrade((GfxRect){ 0, 0, 1920.0f, 1080.0f }, 0, 1, 3, pos, cc); }
  gfx_luz_canto((GfxRect){ 0, 0, 1920.0f, 1080.0f }, 0, 230.0f, 702.0f, 900.0f, noite[0], noite[1], noite[2], 0.13f * a);
  cabecalho(0, a);
  // Capa: voa da fileira em 480 ms (0,2 / 0,8 / 0,2 / 1).
  GfxRect cr = { 90.0f, 187.0f, 416.0f, 624.0f };
  if (fichaT0) {
    float t = anim_clamp((float)(SDL_GetTicks() - fichaT0) / 480.0f, 0, 1);
    float e = modal21_bezier(0.2f, 0.8f, 0.2f, 1.0f, t);
    cr.x = vooDe.x + (vooPara.x - vooDe.x) * e; cr.y = vooDe.y + (vooPara.y - vooDe.y) * e;
    cr.w = vooDe.w + (vooPara.w - vooDe.w) * e; cr.h = vooDe.h + (vooPara.h - vooDe.h) * e;
  }
  gfx_sombra_caixa(cr, 22.0f, 0, 30.0f, 70.0f, 0x000000AAu);
  imagem(capaUrl(c), cr, 22.0f / cr.w, a, 440.0f);
  // Historia
  float x = 585.0f, y = 163.0f, dy, al;
  char gen[64], dur[32], meta[200], dir[200];
  generoDe(c, gen, sizeof gen);
  duracaoTxt(minutosDe(c), dur, sizeof dur);
  al = subir(0, &dy);
  gfx_icone((GfxRect){ x, y + 2.0f + dy, 24.0f, 24.0f }, "aj_sparkle", tom[0], tom[1], tom[2], a * al);
  linha(TXT_PA_KICK, i18n("Ficha do filme"), x + 36.0f, y + 14.0f + dy, 0xC4D9FFFFu, a * al);
  size_t nt = strlen(c->titulo);
  TxtEstilo te = nt > 25 ? TXT_PA_TIT49 : nt > 13 ? TXT_PA_TIT74 : TXT_PA_TIT88;
  al = subir(1, &dy);
  linhaCorta(te, c->titulo, x, 257.0f + dy, 1180.0f, 0xF6F8FFFFu, a * al);
  meta[0] = 0;
  if (anoDe(c)) snprintf(meta, sizeof meta, "%d", anoDe(c));
  if (dur[0]) { if (meta[0]) strncat(meta, "\xe3\x80\x80\xc2\xb7\xe3\x80\x80", sizeof meta - strlen(meta) - 1); strncat(meta, dur, sizeof meta - strlen(meta) - 1); }
  if (gen[0]) { if (meta[0]) strncat(meta, "\xe3\x80\x80\xc2\xb7\xe3\x80\x80", sizeof meta - strlen(meta) - 1); strncat(meta, gen, sizeof meta - strlen(meta) - 1); }
  al = subir(2, &dy);
  linhaCorta(TXT_PA_META, meta, x, 335.0f + dy, 1180.0f, 0xD3DDEEFFu, a * al);
  float ty = 372.0f;
  if (c->direcao[0]) {
    snprintf(dir, sizeof dir, i18n("Dire\xc3\xa7\xc3\xa3o de %s"), c->direcao);
    al = subir(3, &dy);
    linhaCorta(TXT_PA_FSIN, dir, x, ty + 18.0f + dy, 1180.0f, 0xE6EBF5FFu, a * al);
    ty += 36.7f + 22.0f;
  }
  al = subir(4, &dy);
  ty += txt_bloco_corta(TXT_PA_FSIN, c->sinopse, 0xE6, 0xEB, 0xF5, x, ty + dy, 940.0f, 36.7f, a * al, 3);
  // Razao: a primeira conexao, com ate tres capas em leque.
  PaNivel cx;
  int nc = montarConexoes(c->imdb, &cx);
  al = subir(5, &dy);
  float ry = ty + 22.0f + dy;
  if (nc > 0) {
    const CatItem *m = itemDe(cx.ids[0], NULL);
    int lg = m ? ligacao(c, m) : 0;
    char fr[200], gm[64];
    generoDe(m, gm, sizeof gm);
    if (lg == 3) snprintf(fr, sizeof fr, i18n("Tamb\xc3\xa9m de %s"), m->direcao);
    else if (lg == 2) snprintf(fr, sizeof fr, i18n("Tamb\xc3\xa9m em %s"), gm);
    else snprintf(fr, sizeof fr, i18n("Tamb\xc3\xa9m de %d"), anoDe(m));
    float fx = x + 16.0f;
    int nCl = 0;
    for (int i = 0; i < cx.n && nCl < 3; i++) {
      const CatItem *k = itemDe(cx.ids[i], NULL);
      if (!k || ligacao(c, k) != lg) continue;
      GfxRect r = { fx - 15.0f + nCl * 42.0f, ry, 57.0f, 85.0f };
      cor((GfxRect){ r.x - 2, r.y - 2, r.w + 4, r.h + 4 }, 11.0f / 61.0f, 0x0C101BFFu, a * al);
      imagem(capaUrl(k), r, 9.0f / 57.0f, a * al, 80.0f);
      nCl++;
    }
    float tx = fx - 15.0f + (nCl - 1) * 42.0f + 57.0f + 23.0f;
    TxtLinha l = txt_linha_corta(TXT_PA_RAZF, fr, (int)(tom[0] * 255), (int)(tom[1] * 255), (int)(tom[2] * 255), 255, 900.0f);
    txt_desenhar_alpha(l, tx, ry + 42.0f - 5.0f - l.h, a * al);
    linhaCorta(TXT_PA_RAZ, m->titulo, tx, ry + 42.0f + 14.0f, 900.0f, 0xDCE6FAFFu, a * al);
  } else if (nPilha > 0) {
    txt_bloco_corta(TXT_PA_RAZ, i18n("Voc\xc3\xaa chegou ao fim desta trilha. Volte para explorar outra liga\xc3\xa7\xc3\xa3o."),
                    0xDC, 0xE6, 0xFA, x, ry, 900.0f, 32.0f, a * al, 2);
  }
  // Acoes (desde 235 ms): Ver conexoes · N | Retomar trilha, Salvar, Voltar.
  al = subir(-1, &dy);
  char vc[64];
  // Sem conexoes e fora de uma trilha: o botao fica apagado (nada a abrir).
  int semNada = nc == 0 && nPilha == 0;
  if (nc > 0) snprintf(vc, sizeof vc, i18n("Ver conex\xc3\xb5\x65s \xc2\xb7 %d"), nc);
  else if (nPilha > 0) snprintf(vc, sizeof vc, "%s", i18n("Retomar trilha"));
  else snprintf(vc, sizeof vc, "%s", i18n("Sem conex\xc3\xb5\x65s"));
  float bx = x;
  bx += botao(bx, 741.0f + dy, nc > 0 || semNada ? "aj_link" : "aj_arrow-left", vc, fichaFoco == 0,
              a * al * (semNada ? 0.45f : 1.0f)) + 12.0f;
  bx += botao(bx, 741.0f + dy, ehSalvo(c) ? "aj_check" : "aj_bookmark",
              ehSalvo(c) ? i18n("Remover dos salvos") : i18n("Salvar"), fichaFoco == 1, a * al) + 12.0f;
  botao(bx, 741.0f + dy, "aj_arrow-left", i18n("Voltar"), fichaFoco == 2, a * al);
  // Caminho
  char cam[600];
  { int base = nPilha > 0 ? pilha[0].modo : lista.modo;
    const char *nb = base == M_SALVOS ? i18n("Seus salvos") : base == M_MIX ? i18n("Mix surpresa")
                   : i18n("Escolhas do Sense");
    snprintf(cam, sizeof cam, "%s\xe3\x80\x80\xe2\x80\xba\xe3\x80\x80%s", i18n("Explorar"), nb); }
  for (int i = 1; i < nPilha; i++) {
    const CatItem *k = itemDe(pilha[i].ids[pilha[i].pos], NULL);
    if (k) { strncat(cam, "\xe3\x80\x80\xe2\x80\xba\xe3\x80\x80", sizeof cam - strlen(cam) - 1); strncat(cam, k->titulo, sizeof cam - strlen(cam) - 1); }
  }
  strncat(cam, "\xe3\x80\x80\xe2\x80\xba\xe3\x80\x80", sizeof cam - strlen(cam) - 1);
  strncat(cam, c->titulo, sizeof cam - strlen(cam) - 1);
  linhaCorta(TXT_PA_TRILHA, cam, 90.0f, 960.0f, 1650.0f, 0xC8D3E8FFu, a);
  rodape(i18n("Selecionar"), a);
  if (fichaT0 && SDL_GetTicks() - fichaT0 > 600u) fichaT0 = 0;
}

void paraagora_desenhar(Uint32 agora) {
  (void)agora;
  if (!ativo) return;
  cor((GfxRect){ 0, 0, 1920.0f, 1080.0f }, 0, 0x080B12FFu, 1.0f);
  if (vista == V_FICHA) { ficha(1.0f); return; }
  inicio(1.0f);
  // Volta da ficha: a capa encolhe ate o lugar dela na fileira em 360 ms.
  if (voltaT0) {
    float t = anim_clamp((float)(SDL_GetTicks() - voltaT0) / 360.0f, 0, 1);
    float e = modal21_bezier(0.2f, 0.8f, 0.2f, 1.0f, t);
    GfxRect r = { vooDe.x + (vooPara.x - vooDe.x) * e, vooDe.y + (vooPara.y - vooDe.y) * e,
                  vooDe.w + (vooPara.w - vooDe.w) * e, vooDe.h + (vooPara.h - vooDe.h) * e };
    imagem(capaUrl(atual(NULL)), r, 22.0f / r.w, 1.0f, 440.0f);
    if (t >= 1.0f) voltaT0 = 0;
  }
}
