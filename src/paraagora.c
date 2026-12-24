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
#include "fusao.h"
#include "focovivo.h"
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
#include "farol.h"
#include "faroltexto.h"
#include "ilha.h"
#include <math.h>
#include <time.h>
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
enum { V_INICIO, V_FICHA, V_QUIZ };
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
static int pediuAbrir, pediuAbrirIdx;
static int sair, pediuRelogio, pediuSalvar, pediuSalvarIdx, pediuPerguntas;
static int reduzLocal;
// Aberto pela pagina do titulo ("Mais como este"): a obra de origem. Voltar na
// ficha dela devolve a pagina (pediuAbrir) em vez de cair nas escolhas.
static char origemPagina[64];
static unsigned revLista;           // cat_revisao() da montagem
// Relogio do movimento: anda com o dt do quadro. Um engasgo do aparelho nao pula
// o fim da animacao, e 0 fica livre para dizer "parada".
static double relAcc;
static Uint32 relMs(void) { return (Uint32)relAcc + 1000u; }
// Movimento
static float trilhaX, trilhaV;
// Uma tela sobre a outra e UM movimento so: fichaK/quizK vao de 0 (inicio) a 1
// (ficha/perguntas) e tudo sai deles: arte, sombras, capa em voo e textos. A
// reversao parte da pose em que estava.
static float fichaK, fichaV, quizK, quizV;
typedef struct { PaNivel l; float tx; int np; } PaPagina;
static PaPagina visto, pagAnt, fichaPag;   // ultimo inicio desenhado, o que sai na troca, a ficha
static Uint32 paginaT0, paginaVista;       // troca de pagina 300 ms
// Troca de arte com fusao exata: a antiga fica inteira por baixo da nova.
typedef struct { char url[NV_ARTE_URL_MAX], antes[NV_ARTE_URL_MAX]; float u, s, sAntes, vida; } PaArte;
static PaArte arteCena, arteQuiz, arteMix;
#define PA_ARTE_MS 520.0f
#define PA_DEST_MS 210.0f
// Com a tecla presa a cena e o texto do destaque esperam o foco parar; capa,
// contagem e barra respondem na hora.
static char focoId[64], destId[64], destAnt[64];
static Uint32 focoEm; static int focoRapido;
static float destMs, destDe;
static float tomV[3], noiteV[3]; static int tomOk;
static float barraX;
static int paginaMuda;                     // desenhando a pagina que sai: sem memoria de foco
static float navLarg[5], navRot[5];
static float xIlha = 1683.0f;
// Rodape: a frase de estado a direita ("Salvo neste dispositivo", "Acao
// desfeita"...), 6 s. desfazerAte: ate quando o OK abre a confirmacao da ilha.
static char status[128]; static Uint32 statusT0;
static Uint32 desfazerAte;
static int salvoAntes;                 // naLista antes do pedido de salvar
// Vigia do Desfazer do salvar: o Desfazer acontece no modal da ilha
// (ilhasalvar), entao a tela percebe pela volta do naLista.
static struct { char imdb[64]; int estado, deSalvos; Uint32 ate; } vigia;
static int nSalvos;                    // obras salvas (rotulo "Salvos · N")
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

// Foco por item, no lugar. Capas a partir de PF_CAPA; PF_ATIVA e a escolhida.
enum { PF_NAV = 0, PF_MODO = 8, PF_ACAO = 16, PF_FICHA = 24, PF_QUIZ = 32, PF_PASSO = 40, PF_CAPA = 1000, PF_ATIVA = 2000 };
static float pf(int item, int on) {
  static char dono;
  if (paginaMuda) return item >= PF_ATIVA ? 1.0f : 0.0f;
  if (reduzLocal) return on ? 1.0f : 0.0f;
  return foco_vivo(&dono, item, on);
}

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

// O que cabe em Seus salvos: filme e serie, como a ficha salva.
static int obraSalvavel(const CatItem *c) { return ehFilme(c) || (c && !strcmp(c->tipo, "series")); }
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
    if (obraSalvavel(c)) nSalvos++;
  }
}
static int ehSalvo(const CatItem *c) {
  if (!c || !c->imdb[0]) return 0;
  for (int k = 0; k < nSalvosIds; k++) if (!strcmp(salvosIds[k], c->imdb)) return 1;
  return 0;
}

// Seus salvos: os filmes e as series da lista, na ordem do catalogo (chave canonica IMDb).
static int montarSalvos(PaNivel *out) {
  memset(out, 0, sizeof *out);
  out->modo = M_SALVOS;
  for (int i = 0; i < cat_n() && out->n < PA_LISTA; i++) {
    const CatItem *c = cat_item(i);
    if (!obraSalvavel(c) || !c->imdb[0] || !c->poster[0] || !ehSalvo(c)) continue;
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
      if (!c || ehFilme(c) != ehFilme(o) || !c->imdb[0] || !c->poster[0]) continue;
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

static float trilhaAlvo(void) {
  float s = (float)(lista.pos - 5), mx = (float)(lista.n - 8);
  return -PA_PASSO * anim_clamp(s, 0, mx > 0 ? mx : 0);
}
static void trilhaPosicionar(int anima) {
  if (!anima || reduzido()) { trilhaX = trilhaAlvo(); trilhaV = 0; }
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

// Onde a capa `i` de uma lista esta: fileira (trilha) ou grade 4 x 2 do Mix.
static GfxRect capaRectEm(const PaNivel *l, float tx, int i) {
  if (l->modo == M_MIX)
    return (GfxRect){ PA_MIX_X + (PA_MIX_W + 45.0f) * (i % 4), PA_MIX_Y + (PA_MIX_H + 96.0f) * (i / 4),
                      PA_MIX_W, PA_MIX_H };
  return (GfxRect){ PA_X + PA_PASSO * i + tx, l->modo == M_CONEX ? PA_CONEX_Y : PA_CAPA_Y,
                    PA_CAPA_W, PA_CAPA_H };
}
static GfxRect capaRect(int i) { return capaRectEm(&lista, trilhaX, i); }

static void avisar(const char *frase) {
  snprintf(status, sizeof status, "%s", frase ? frase : "");
  statusT0 = SDL_GetTicks();
}

static void abrirFicha(void) {
  if (!atual(NULL)) return;
  vista = V_FICHA; area = F_FICHA; fichaFoco = 0;
}

static void fecharFicha(void) { vista = V_INICIO; area = F_CAPA; }

static void entrarConexoes(void) {
  int idx; const CatItem *c = atual(&idx);
  PaNivel nova;
  if (!c || nPilha >= PA_PILHA) return;
  pilha[nPilha++] = lista;                // a origem entra na trilha
  if (!montarConexoes(c->imdb, &nova)) { nPilha--; return; }
  lista = nova;
  vista = V_INICIO; area = F_CAPA;
  trilhaPosicionar(0);
  paginaT0 = relMs();
}

static void qAbrir(void);
// 1 = a lista trocou (o foco desce); 0 = fica no menu (pergunta, Salvos vazio).
static int trocarModo(int m) {
  if (m == M_PERGUNTAS) { qAbrir(); return 0; }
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
  nPilha = 0; origemPagina[0] = 0;
  lista.pos = 0; trilhaPosicionar(0);
  vista = V_INICIO;
  paginaT0 = relMs();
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
  paginaT0 = relMs();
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

// FIXAR NA HOME (do A, dono 15/12): grava a grade do sorteio atual como uma
// fileira do perfil (farol, uma por tag). Fixar de novo depois de outro
// sorteio troca a fileira pela grade nova; Tirar da Home a remove. O rotulo
// e o aviso mudam juntos.
#define PA_MIX_TAG "sense_usr_mix_agora"
static int mixFixado(void) {
  return lista.modo == M_MIX && lista.n > 0 &&
         farol_fileira_usuario_tag_confere_imdb(PA_MIX_TAG, lista.ids, lista.n);
}
static void mixFixar(void) {
  if (lista.modo != M_MIX || lista.n <= 0) return;
  if (mixFixado()) {
    if (farol_fileira_usuario_remover_tag(PA_MIX_TAG)) avisar(i18n("Tirado da Home."));
    else avisar(i18n(FT_SENSE_FALHA_GRAVAR));
    return;
  }
  FarolUsrItem it[FAROL_USR_FIL_ITENS]; int n = 0;
  memset(it, 0, sizeof it);
  for (int i = 0; i < lista.n && n < FAROL_USR_FIL_ITENS; i++) {
    const CatItem *c = itemDe(lista.ids[i], NULL);
    if (!c) continue;
    snprintf(it[n].imdb, sizeof it[n].imdb, "%s", c->imdb);
    snprintf(it[n].tipo, sizeof it[n].tipo, "%s", c->tipo);
    snprintf(it[n].titulo, sizeof it[n].titulo, "%s", c->titulo);
    snprintf(it[n].poster, sizeof it[n].poster, "%s", c->poster);
    snprintf(it[n].backdrop, sizeof it[n].backdrop, "%s", c->backdrop);
    snprintf(it[n].genero, sizeof it[n].genero, "%s", c->genero);
    snprintf(it[n].meta, sizeof it[n].meta, "%s", c->meta);
    n++;
  }
  char chave[64] = "";
  int st = farol_fileira_usuario_gravar_tag(i18n("Mix surpresa"), PA_MIX_TAG, it, n, chave, sizeof chave);
  if (st == FAROL_USR_OK) {
    avisar(i18n(FT_SENSE_MIX_FIXADO));
  } else if (st == FAROL_USR_CHEIA) avisar(i18n(FT_SENSE_MIX_HOME_CHEIA));
  else if (st == FAROL_USR_FALHA_GRAVAR) avisar(i18n(FT_SENSE_FALHA_GRAVAR));
  else avisar(i18n("N\xc3\xa3o foi poss\xc3\xadvel fixar."));
}

// OK nos 6 s depois de salvar/sortear: abre a confirmacao (Desfazer) da ilha.
static int abrirConfirmacao(void) {
  if (!desfazerAte || SDL_TICKS_PASSED(SDL_GetTicks(), desfazerAte)) return 0;
  if (!ilha_aviso_abrir()) { desfazerAte = 0; return 0; }
  desfazerAte = 0;
  return 1;
}

static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT; }

// --- 3 PERGUNTAS (d15-d21) -------------------------------------------------
// Duracao (100/110/140/180 min), genero (os da base que sobram), epoca (desde
// 2000/2015/2020). Cada opcao so entra com ao menos um filme; o resultado e a
// intersecao inclusiva das respostas ("Tanto faz" nao filtra). A base sao as
// 12 Escolhas do Sense, como no Mix.
#define PA_QOPC 12
static PaNivel qBase;
static int qIdx;                          // pergunta 0..2
static int qFeito[3];                     // 0 = ainda nao, 1 = valor, 2 = Tanto faz
static int qDur, qAno; static char qGen[64];
static int qOpc[PA_QOPC]; static char qGenOpc[PA_QOPC][64]; static int qN, qSel, qFoco; // 0 valor, 1 Tanto faz, 2 voltar
static int qIndo; static Uint32 qIndoEm;  // pergunta + 1 que espera a atual apagar
static Uint32 qT0;                        // subida da pergunta (315 ms)
static char qTxt[16], qTxtAnt[16]; static int qDir; static Uint32 qTxtT0;   // digitos (290 ms)
static float qArcDe, qArcPara; static Uint32 qArcT0;                       // ponteiro (350 ms)
static float qDeckX[PA_QOPC], qDeckV[PA_QOPC], qDeckA[PA_QOPC];             // leque: mola por capa
// De onde a pessoa veio (Voltar do resultado devolve) e o resultado guardado
// para a ilha "N filmes · OK Abrir".
static PaNivel qOrigem, qOrigemPilha[PA_PILHA]; static int qOrigemN, qTemOrigem;
static PaNivel qResultado; static int qTemResultado;
static int qCrit[3], qCritDur, qCritAno; static char qCritGen[64];

static int qCasa(const CatItem *c, int ate, int k, int v, const char *g) {
  if (!c) return 0;
  // respostas das perguntas anteriores a `ate`
  if (ate > 0 && qFeito[0] == 1 && !(minutosDe(c) > 0 && minutosDe(c) <= qDur)) return 0;
  if (ate > 1 && qFeito[1] == 1) { char cg[64]; generoDe(c, cg, sizeof cg); if (strcmp(cg, qGen)) return 0; }
  if (ate > 2 && qFeito[2] == 1 && anoDe(c) < qAno) return 0;
  // a opcao em teste (k < 0 = Tanto faz)
  if (k == 0) return minutosDe(c) > 0 && minutosDe(c) <= v;
  if (k == 1) { char cg[64]; generoDe(c, cg, sizeof cg); return !strcmp(cg, g); }
  if (k == 2) return anoDe(c) >= v;
  return 1;
}
static int qConta(int k, int i, int *primeiro) {
  int n = 0;
  if (primeiro) *primeiro = -1;
  for (int j = 0; j < qBase.n; j++) {
    int ci; const CatItem *c = itemDe(qBase.ids[j], &ci);
    if (!qCasa(c, k, i < 0 ? -1 : k, i < 0 ? 0 : qOpc[i], i < 0 ? "" : qGenOpc[i])) continue;
    if (!n && primeiro) *primeiro = j;
    n++;
  }
  return n;
}
static void qRotulo(int k, char *dst, size_t cap) {
  dst[0] = 0;
  if (qFeito[k] == 2) { snprintf(dst, cap, "%s", i18n("Tanto faz")); return; }
  if (k == 0 && qDur == 100) snprintf(dst, cap, "%s", i18n("Curto para hoje"));
  else if (k == 0) { char d[32]; duracaoTxt(qDur, d, sizeof d); snprintf(dst, cap, i18n("At\xc3\xa9 %s"), d); }
  else if (k == 1) snprintf(dst, cap, "%s", qGen);
  else snprintf(dst, cap, i18n("Desde %d"), qAno);
}
static void qValorTxt(char *dst, size_t cap) {
  if (qN <= 0) { dst[0] = 0; return; }
  if (qIdx == 0) snprintf(dst, cap, "%d:%02d", qOpc[qSel] / 60, qOpc[qSel] % 60);
  else snprintf(dst, cap, "%d", qOpc[qSel]);
}
static float qDeckAlvo(int i) {          // showGenre: o leque em volta de qSel
  float off = (float)(i - qSel);
  if (off > qN / 2.0f) off -= qN;
  if (off < -qN / 2.0f) off += qN;
  return off;
}
static void qDeckPasso(float dt, int anima) {
  for (int i = 0; i < qN; i++) {
    float alvo = qDeckAlvo(i);
    if (!anima || reduzido()) { qDeckX[i] = alvo; qDeckV[i] = 0; qDeckA[i] = 1.0f; continue; }
    // A volta do fim troca de lado sem cruzar o leque: some la e acende aqui.
    if (fabsf(alvo - qDeckX[i]) > 2.6f) { qDeckX[i] = alvo; qDeckV[i] = 0; qDeckA[i] = 0; }
    qDeckX[i] = anim_mola2(&qDeckV[i], qDeckX[i], alvo, dt, 14.0f);
    qDeckA[i] = anim_rampa(qDeckA[i], 1.0f, dt, 200.0f);
  }
}
// Escolhe a opcao `i`; dir = -1/+1 anima os digitos e o ponteiro.
static void qMudar(int i, int dir) {
  if (qN <= 0) return;
  qSel = (i % qN + qN) % qN;
  snprintf(qTxtAnt, sizeof qTxtAnt, "%s", qTxt);
  qValorTxt(qTxt, sizeof qTxt);
  qDir = dir;
  qTxtT0 = dir && !reduzido() ? relMs() : 0;
  if (qIdx == 0) {
    float atualV = qArcPara;
    if (qArcT0) {
      float u = anim_clamp((float)(relMs() - qArcT0) / 350.0f, 0, 1);
      atualV = qArcDe + (qArcPara - qArcDe) * modal21_bezier(0.25f, 0.1f, 0.25f, 1.0f, u);
    }
    qArcDe = dir ? atualV : (float)qOpc[qSel]; qArcPara = (float)qOpc[qSel];
    qArcT0 = dir && !reduzido() ? relMs() : 0;
  }
  if (qIdx == 1 && !dir) qDeckPasso(0, 0);
}
static void qPergunta(int k) {
  qIndo = 0; qIdx = k; qN = 0;
  if (k == 0) {
    // 100 = «Curto para hoje» do A (dono, 15/12: entra no quiz do B), so com
    // duracao conhecida e positiva, como as demais.
    static const int D[4] = { 100, 110, 140, 180 };
    for (int i = 0; i < 4; i++) { qOpc[qN] = D[i]; if (qConta(0, qN, NULL) > 0) qN++; }
  } else if (k == 1) {
    for (int j = 0; j < qBase.n && qN < PA_QOPC; j++) {
      const CatItem *c = itemDe(qBase.ids[j], NULL);
      if (!qCasa(c, 1, -1, 0, "")) continue;
      char g[64]; generoDe(c, g, sizeof g);
      if (!g[0]) continue;
      int rep = 0; for (int q = 0; q < qN; q++) if (!strcmp(qGenOpc[q], g)) rep = 1;
      if (!rep) { snprintf(qGenOpc[qN], 64, "%s", g); qOpc[qN] = 0; qN++; }
    }
  } else {
    static const int A[3] = { 2000, 2015, 2020 };
    for (int i = 0; i < 3; i++) { qOpc[qN] = A[i]; if (qConta(2, qN, NULL) > 0) qN++; }
  }
  // A resposta anterior volta escolhida (Pergunta anterior, Rever respostas).
  int sel = 0;
  for (int i = 0; i < qN; i++)
    if (qFeito[k] == 1 && ((k == 0 && qOpc[i] == qDur) || (k == 1 && !strcmp(qGenOpc[i], qGen))
                           || (k == 2 && qOpc[i] == qAno))) sel = i;
  qTxt[0] = 0; qTxtT0 = 0; qArcT0 = 0; qArcPara = 0;
  qMudar(sel, 0);
  qFoco = (qFeito[k] == 2 || qN == 0) ? 1 : 0;
  qT0 = reduzido() ? 0 : relMs();
  vista = V_QUIZ;
}
// Troca de pergunta: a que esta na tela apaga primeiro (80 ms). Uma tecla no
// meio aplica a troca na hora, para nenhuma resposta cair na pergunta errada.
static void qAplicarIda(void) {
  int k = qIndo - 1;
  if (!qIndo) return;
  qIndo = 0;
  qPergunta(k);
}
static void qIr(int k) {
  if (reduzido()) { qPergunta(k); return; }
  qIndo = k + 1; qIndoEm = relMs();
}
static void qAbrir(void) {
  if (lista.modo != M_PERGUNTAS || !qTemOrigem) {
    qOrigem = lista; qOrigemN = nPilha;
    memcpy(qOrigemPilha, pilha, sizeof(PaNivel) * (size_t)nPilha);
    qTemOrigem = 1;
  }
  montarEscolhasEm(&qBase);
  qTemResultado = 0;
  qFeito[0] = qFeito[1] = qFeito[2] = 0;
  qPergunta(0);
}
static void qParaOrigem(void) {
  if (qTemOrigem) {
    lista = qOrigem; nPilha = qOrigemN;
    memcpy(pilha, qOrigemPilha, sizeof(PaNivel) * (size_t)nPilha);
  }
  if (lista.modo == M_PERGUNTAS) montarEscolhas();
  vista = V_INICIO; area = F_NAV; navFoco = M_PERGUNTAS;
  trilhaPosicionar(0);
  paginaT0 = relMs();
}
static void qResponder(int tantoFaz) {
  if (!tantoFaz && qN > 0) {
    qFeito[qIdx] = 1;
    if (qIdx == 0) qDur = qOpc[qSel];
    else if (qIdx == 1) snprintf(qGen, sizeof qGen, "%s", qGenOpc[qSel]);
    else qAno = qOpc[qSel];
  } else qFeito[qIdx] = 2;
  if (qIdx < 2) { qIr(qIdx + 1); return; }
  PaNivel r;
  memset(&r, 0, sizeof r);
  r.modo = M_PERGUNTAS;
  for (int j = 0; j < qBase.n; j++)
    if (qCasa(itemDe(qBase.ids[j], NULL), 3, -1, 0, "")) snprintf(r.ids[r.n++], 64, "%s", qBase.ids[j]);
  memcpy(qCrit, qFeito, sizeof qCrit); qCritDur = qDur; qCritAno = qAno;
  snprintf(qCritGen, sizeof qCritGen, "%s", qGen);
  lista = r; nPilha = 0;
  vista = V_INICIO; area = r.n ? F_CAPA : F_ACAO; acaoFoco = 2;
  trilhaPosicionar(0);
  paginaT0 = relMs();
}
static void qRever(void) {
  memcpy(qFeito, qCrit, sizeof qFeito); qDur = qCritDur; qAno = qCritAno;
  snprintf(qGen, sizeof qGen, "%s", qCritGen);
  montarEscolhasEm(&qBase);
  qPergunta(2);
}
// Voltar do resultado: a lista de origem, e a ilha guarda "N filmes · OK Abrir".
static void qGuardarResultado(void) {
  qResultado = lista; qTemResultado = 1;
  char t[64];
  snprintf(t, sizeof t, lista.n == 1 ? i18n("%d filme") : i18n("%d filmes"), lista.n);
  IlhaAvisoEx av;
  memset(&av, 0, sizeof av);
  av.chave = "pa:resultado"; av.tipo = ILHA_ACENTO; av.icone = "aj_sparkle";
  av.texto = t; av.ms = 30000u; av.tecla = 1; av.acao = 1; av.dica = i18n("Abrir");
  ilha_avisar_ex(&av);
  qParaOrigem();
}
static void qAbrirResultado(void) {
  if (!qTemResultado) return;
  if (lista.modo != M_PERGUNTAS) {
    qOrigem = lista; qOrigemN = nPilha;
    memcpy(qOrigemPilha, pilha, sizeof(PaNivel) * (size_t)nPilha);
    qTemOrigem = 1;
  }
  ilha_retirar("pa:resultado");      // aberto pelo menu: a ilha nao oferece mais
  lista = qResultado; nPilha = 0; qTemResultado = 0;
  vista = V_INICIO; area = F_CAPA;
  trilhaPosicionar(0);
  paginaT0 = relMs();
}
void paraagora_ilha_acao(const char *chave, int botao) {
  (void)botao;
  if (!ativo || !chave || strcmp(chave, "pa:resultado")) return;
  qAbrirResultado();
}
static void qEvento(SDL_Keycode k) {
  if (qFoco == 0) {
    if (k == SDLK_LEFT) qMudar(qSel - 1, -1);
    else if (k == SDLK_RIGHT) qMudar(qSel + 1, 1);
    else if (k == SDLK_DOWN) qFoco = 1;
    else if (k == SDLK_UP) pediuRelogio = 1;
    else if (ehOk(k)) qResponder(0);
    return;
  }
  if (k == SDLK_LEFT) qFoco = 1;
  else if (k == SDLK_RIGHT) qFoco = 2;
  else if (k == SDLK_UP) { if (qN > 0) qFoco = 0; else pediuRelogio = 1; }
  else if (ehOk(k)) {
    if (qFoco == 1) qResponder(1);
    else if (qIdx > 0) qIr(qIdx - 1);
    else qParaOrigem();
  }
}


// Fecha a ficha da obra que veio da pagina do titulo: a pagina volta, com as
// escolhas do dia por baixo. 0 = a ficha nao e a de origem.
static int voltarParaPagina(void) {
  int idx;
  if (vista != V_FICHA || nPilha || !origemPagina[0] || !atual(&idx) || idx < 0
      || strcmp(lista.ids[lista.pos], origemPagina)) return 0;
  pediuAbrir = 1; pediuAbrirIdx = idx;
  origemPagina[0] = 0;
  montarEscolhas(); trilhaPosicionar(0);
  vista = V_INICIO; area = F_CAPA;
  return 1;
}

static void voltar(void) {
  if (vista == V_QUIZ) { if (qIdx > 0) qIr(qIdx - 1); else qParaOrigem(); return; }
  if (vista == V_FICHA) { if (!voltarParaPagina()) fecharFicha(); return; }
  if (nPilha > 0) {        // de uma lista de conexoes: a ficha de origem
    lista = pilha[--nPilha];
    trilhaPosicionar(0);
    abrirFicha();
    return;
  }
  if (area != F_CAPA) { area = F_CAPA; return; }
  if (lista.modo == M_PERGUNTAS) { qGuardarResultado(); return; }
  if (lista.modo != M_TODOS) {           // Mix/Salvos: Voltar leva a lista geral
    montarEscolhas(); lista.pos = 0; trilhaPosicionar(0);
    paginaT0 = relMs();
    return;
  }
  sair = 1;
}

void paraagora_evento(const SDL_Event *e) {
  if (!ativo || !e || e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  int rep = e->key.repeat;
  qAplicarIda();
  if (nv_tecla_voltar(e)) { if (!rep) voltar(); return; }
  if (ehOk(k) && rep) return;     // OK repetido nao conta; setas sim
  int nAcoes = 2;
  if (vista == V_QUIZ) { qEvento(k); return; }
  // Qualquer seta no inicio tira o "Abrir resultado" (pendingResult).
  if (qTemResultado && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)
) {
    qTemResultado = 0; ilha_retirar("pa:resultado");
  }
  if (vista == V_FICHA) {
    if (k == SDLK_LEFT && fichaFoco > -1) fichaFoco--;
    else if (k == SDLK_RIGHT && fichaFoco < 2) fichaFoco++;
    else if (ehOk(k)) {
      if (fichaFoco == -1) {                   // Assistir: a pagina do titulo (dono, 15/12)
        int idx; if (atual(&idx) && idx >= 0) { pediuAbrir = 1; pediuAbrirIdx = idx; }
      } else if (fichaFoco == 0) {
        int idx; const CatItem *c = atual(&idx);
        if (c && conexoesDe(c->imdb) > 0) entrarConexoes();
        else if (nPilha > 0) voltar();          // fim da trilha: Retomar trilha
      } else if (fichaFoco == 1) {
        int idx; if (atual(&idx)) pedirSalvar(idx);
      } else voltar();
    }
    return;
  }
  int mix = lista.modo == M_MIX;
  if (lista.modo == M_PERGUNTAS) nAcoes = 3;
  if (mix) nAcoes = 4;                    // + Fixar na Home
  if (lista.modo == M_PERGUNTAS && lista.n == 0 && area != F_NAV) {   // resultado vazio: so Rever
    area = F_ACAO; acaoFoco = 2;
    if (k == SDLK_UP) { area = F_NAV; navFoco = M_PERGUNTAS; }
    else if (ehOk(k)) qRever();
    return;
  }
  if (ehOk(k) && (area == F_CAPA || area == F_ACAO) && abrirConfirmacao()) return;
  if (mix && area == F_CAPA) {
    int col = lista.pos % 4;
    if (k == SDLK_LEFT) { if (col == 0) { area = F_ACAO; acaoFoco = 2; } else lista.pos--; }
    else if (k == SDLK_RIGHT) { if (col < 3 && lista.pos + 1 < lista.n) lista.pos++; }
    else if (k == SDLK_DOWN) { if (lista.pos + 4 < lista.n) lista.pos += 4; }
    else if (k == SDLK_UP) { if (lista.pos >= 4) lista.pos -= 4; else { area = F_NAV; navFoco = M_MIX; } }
    else if (ehOk(k)) abrirFicha();
    return;
  }
  switch (area) {
  case F_CAPA:
    if (k == SDLK_LEFT) { if (lista.pos > 0) escolher(lista.pos - 1); else sair = 1; }   // borda: a barra
    else if (k == SDLK_RIGHT) escolher(lista.pos + 1);
    else if (k == SDLK_UP) { area = F_ACAO; acaoFoco = 0; }
    else if (ehOk(k)) abrirFicha();
    break;
  case F_ACAO:
    if (k == SDLK_LEFT) { if (acaoFoco > 0) acaoFoco--; else sair = 1; }
    else if (k == SDLK_RIGHT && acaoFoco < nAcoes - 1) acaoFoco++;
    else if (k == SDLK_RIGHT && mix) { area = F_CAPA; lista.pos = 0; }
    else if (k == SDLK_DOWN) { if (!mix) area = F_CAPA; }
    else if (k == SDLK_UP) {
      area = F_NAV;
      navFoco = lista.modo == M_CONEX ? M_TODOS : lista.modo;
    } else if (ehOk(k)) {
      if (acaoFoco == 0) abrirFicha();
      else if (acaoFoco == 1) { int idx; if (atual(&idx)) pedirSalvar(idx); }
      else if (mix && acaoFoco == 3) mixFixar();
      else if (mix) mixNovoSorteio();
      else if (lista.modo == M_PERGUNTAS) qRever();
    }
    break;
  case F_NAV:
    if (k == SDLK_LEFT) { if (navFoco > 0) navFoco--; else sair = 1; }
    else if (k == SDLK_RIGHT && navFoco < 4) navFoco++;
    else if (k == SDLK_DOWN) { area = F_ACAO; acaoFoco = 0; }
    else if (k == SDLK_UP) pediuRelogio = 1;
    else if (ehOk(k)) {
      if (navFoco == 4) {
        reduzLocal = !reduzLocal;
        avisar(reduzLocal ? i18n("Movimento reduzido") : i18n("Movimento normal"));
      } else if (navFoco == M_PERGUNTAS && qTemResultado) qAbrirResultado();
      else if (trocarModo(navFoco)) area = F_CAPA;
    }
    break;
  }
}

// --- ciclo -----------------------------------------------------------------

void paraagora_iniciar(void) {
  ativo = 1;
  vista = V_INICIO; area = F_CAPA; navFoco = 0; acaoFoco = 0; fichaFoco = 0;
  nPilha = 0; origemPagina[0] = 0; pediuAbrir = 0; sair = pediuRelogio = pediuSalvar = pediuPerguntas = 0;
  relAcc = 0; paginaT0 = paginaVista = 0;
  memset(&arteCena, 0, sizeof arteCena); memset(&arteQuiz, 0, sizeof arteQuiz); memset(&arteMix, 0, sizeof arteMix);
  fichaK = fichaV = quizK = quizV = trilhaV = 0;
  visto.l.n = pagAnt.l.n = fichaPag.l.n = 0;
  focoId[0] = destId[0] = destAnt[0] = 0; tomOk = 0; focoRapido = 0; barraX = 0;
  status[0] = 0; statusT0 = 0; desfazerAte = 0; vigia.ate = 0;
  sorteio = 0; mixDesfeito = 0; mixAnt.n = 0;
  for (int i = 0; i < 5; i++) navLarg[i] = navRot[i] = 0.0f;
  salvosLer();
  montarEscolhas();
  trilhaPosicionar(0);
}
void paraagora_encerrar(void) { ativo = 0; origemPagina[0] = 0; }
int  paraagora_abrir_obra(const char *imdb) {
  int idx; const CatItem *c = itemDe(imdb, &idx);
  if (!c || idx < 0) return 0;
  paraagora_iniciar();
  memset(&lista, 0, sizeof lista);
  lista.modo = M_TODOS; lista.n = 1;
  snprintf(lista.ids[0], sizeof lista.ids[0], "%s", imdb);
  trilhaPosicionar(0);
  snprintf(origemPagina, sizeof origemPagina, "%s", imdb);
  abrirFicha();
  fichaK = 1.0f; fichaV = 0;              // chega pela pagina do titulo: ja aberta
  return 1;
}
int  paraagora_ativo(void) { return ativo; }
int  paraagora_quer_sair(void) { int v = sair; sair = 0; return v; }
int  paraagora_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }
int  paraagora_pediu_abrir(int *idx) {
  if (!pediuAbrir) return 0;
  pediuAbrir = 0;
  if (idx) *idx = pediuAbrirIdx;
  return 1;
}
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
    paginaT0 = relMs();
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

// Abre com a mola da tela; sair e mais rapido. Reduzido: fade de 120 ms.
static void telaPasso(float *k, float *v, int aberta, float dt) {
  float alvo = aberta ? 1.0f : 0.0f;
  if (reduzido()) { *k = fusao_rampa(*k, alvo, dt, 120.0f); *v = 0; return; }
  *k = anim_clamp(anim_mola2(v, *k, alvo, dt, aberta ? 12.0f : 15.0f), 0.0f, 1.0f);
  if (fabsf(*k - alvo) < 0.002f && fabsf(*v) < 0.05f) { *k = alvo; *v = 0; }
}
static int destParado(void) { return !focoRapido || relMs() - focoEm >= 140u; }
static float destEntra(void) {
  return reduzido() ? anim_clamp((destMs - 50.0f) / 70.0f, 0, 1) : anim_clamp((destMs - 50.0f) / (PA_DEST_MS - 50.0f), 0, 1);
}
static void arteVida(PaArte *a, float dt, int comPressa) {
  a->vida += dt * 1000.0f;
  a->u = fusao_rampa(a->u, 1.0f, dt, reduzido() ? 120.0f : comPressa ? 160.0f : PA_ARTE_MS);
}
static void focoPasso(float dt) {
  const CatItem *c = vista == V_QUIZ ? NULL : atual(NULL);
  const char *id = c ? c->imdb : "";
  if (id[0] && strcmp(id, focoId)) {
    focoRapido = focoId[0] && relMs() - focoEm < 260u;
    focoEm = relMs();
    snprintf(focoId, sizeof focoId, "%s", id);
  }
  destMs += dt * 1000.0f;
  if (id[0] && strcmp(id, destId) && (destParado() || paginaT0)) {
    // A pagina nova ja entra inteira; so a troca de obra na mesma pagina funde.
    int funde = destId[0] && vista == V_INICIO && !paginaT0 && fichaK < 0.02f;
    destDe = destMs < PA_DEST_MS ? destEntra() : 1.0f;
    snprintf(destAnt, sizeof destAnt, "%s", funde ? destId : "");
    snprintf(destId, sizeof destId, "%s", id);
    destMs = funde ? 0.0f : PA_DEST_MS;
  }
  if (c) {
    float tom[3], noite[3];
    tomDe(c, tom, noite);
    for (int k = 0; k < 3; k++) {
      tomV[k] = tomOk ? anim_mola(tomV[k], tom[k], dt, 9.0f) : tom[k];
      noiteV[k] = tomOk ? anim_mola(noiteV[k], noite[k], dt, 9.0f) : noite[k];
    }
    tomOk = 1;
  }
  { float alvo = lista.n ? 122.0f * (float)(lista.pos + 1) / (float)lista.n : 0.0f;
    barraX = barraX <= 0.0f || reduzido() ? alvo : anim_mola(barraX, alvo, dt, 18.0f); }
  arteVida(&arteCena, dt, arteCena.url[0] && c && strcmp(arteCena.url, c->backdrop));
  arteVida(&arteQuiz, dt, 0);
  arteVida(&arteMix, dt, arteMix.url[0] && c && strcmp(arteMix.url, c->backdrop));
}

void paraagora_atualizar(float dt, Uint32 agora) {
  if (!ativo) return;
  relAcc += dt * 1000.0;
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
  { float alvo = trilhaAlvo();
    if (reduzido()) { trilhaX = alvo; trilhaV = 0; }
    else trilhaX = anim_mola2(&trilhaV, trilhaX, alvo, dt, NV_MOLA2_SCROLL); }
  telaPasso(&fichaK, &fichaV, vista == V_FICHA, dt);
  telaPasso(&quizK, &quizV, vista == V_QUIZ, dt);
  focoPasso(dt);
  if (vista == V_QUIZ && qIdx == 1) qDeckPasso(dt, 1);
  if (qIndo && relMs() - qIndoEm >= 80u) qAplicarIda();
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

// Capa que faltava quando o lugar apareceu acende sobre o esqueleto (200 ms) em
// vez de estalar. Quem ja estava pronta entra inteira: nao ha registro dela.
static float faltaHa;   // segundos que a ultima arte pedida a chegada() esperou
static float chegada(const char *url, int pronta) {
  static struct { unsigned h, q; float u, ha; } falta[32];
  unsigned h = 2166136261u;
  int i, livre = 0;
  faltaHa = 0.0f;
  if (!url || !url[0]) return pronta ? 1.0f : 0.0f;
  for (const char *p = url; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
  if (!h) h = 1;
  for (i = 0; i < 32 && falta[i].h != h; i++) {
    if (falta[livre].h && (!falta[i].h || anim_quadro_id - falta[i].q > anim_quadro_id - falta[livre].q)) livre = i;
  }
  if (!pronta) {
    if (i == 32) { i = livre; falta[i].h = h; falta[i].ha = 0.0f; falta[i].q = 0; }
    if (falta[i].q != anim_quadro_id) falta[i].ha += anim_dt_quadro;
    falta[i].u = 0.0f; falta[i].q = anim_quadro_id;
    faltaHa = falta[i].ha;
    return 0.0f;
  }
  if (i == 32) return 1.0f;
  if (anim_dt_quadro <= 0.0f || anim_quadro_id - falta[i].q > 12u) falta[i].u = 1.0f;
  else if (falta[i].q != anim_quadro_id) falta[i].u += anim_dt_quadro / (anim_politica_reduzida ? 0.12f : 0.2f);
  falta[i].q = anim_quadro_id;
  faltaHa = falta[i].ha;
  if (falta[i].u >= 1.0f) { falta[i].h = 0; return 1.0f; }
  return falta[i].u;
}

// O logo que chega depois: o nome escrito sai na primeira metade e ele entra na
// outra. O nome so aparece se o logo tardar: escrever e apagar em 200 ms piscava.
static float logoEntra(const char *url, int pronto, float *nome) {
  float u = url[0] ? chegada(url, pronto) : 0.0f;
  float ha = url[0] ? anim_clamp((faltaHa - 0.4f) / 0.16f, 0, 1) : 1.0f;
  *nome = ha * (1.0f - anim_clamp(u * 2.0f, 0, 1));
  if (ha <= 0.0f) return u;
  return anim_clamp(u * 2.0f - 1.0f, 0, 1);
}

static void imagem(const char *url, GfxRect r, float raio, float a, float larg) {
  GLuint t = url && url[0] ? tex_obter_larg(url, larg) : 0;
  if (!t && url && url[0] && larg > 220.0f) t = tex_obter_larg(url, 220.0f);   // a da fileira, ate a grande chegar
  float u = chegada(url, t != 0);
  if (u < 1.0f) cor(r, raio, NV_C_HOME21_C_202839FF, a);
  if (!t) return;
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 1, 1, 1, a * u);
  gfx_tex_aspect_atual = 0.0f;
}

// Pede a arte e desenha a fusao: `r1` e o retangulo em escala 1, com a origem
// da aproximacao em (ox, oy). A que sai fica no zoom em que estava.
static void arteDesenha(PaArte *p, const char *url, float larg, GfxRect r1, float ox, float oy, int aproxima, float a) {
  if (url && url[0] && strcmp(url, p->url) && (p->u >= 1.0f || !p->url[0]) && destParado() && tex_obter_larg(url, larg)) {
    snprintf(p->antes, sizeof p->antes, "%s", p->url);
    snprintf(p->url, sizeof p->url, "%s", url);
    p->sAntes = p->s; p->u = 0.0f; p->vida = 0;   // a primeira tambem acende: chegar inteira estalava a tela
  }
  p->s = !aproxima || reduzido() ? 1.0f
       : 1.01f + 0.075f * modal21_bezier(0.21f, 0.6f, 0.3f, 1.0f, anim_clamp(p->vida / 15000.0f, 0, 1));
  float an = a * p->u, aa = an < 0.999f ? a * (1.0f - p->u) / (1.0f - an) : 0.0f;
  gfx_recorte(r1.x < 0 ? 0 : r1.x, r1.y < 0 ? 0 : r1.y, 1920.0f, r1.h);
  for (int k = 0; k < 2; k++) {
    const char *q = k ? p->url : p->antes;
    float s = k ? p->s : p->sAntes, al = k ? an : aa;
    if (!q[0] || al <= 0.001f || s <= 0.0f) continue;
    GLuint t = tex_obter_larg(q, larg);
    if (!t) continue;
    gfx_tex_aspect_atual = tex_aspecto(q);
    gfx_rect((GfxRect){ r1.x + r1.w * ox * (1.0f - s), r1.y + r1.h * oy * (1.0f - s), r1.w * s, r1.h * s },
             t, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, al);
    gfx_tex_aspect_atual = 0.0f;
  }
  gfx_sem_recorte();
}

static const char *capaUrl(const CatItem *c) {
  return c ? posterprov_card(c->imdb, c->tmdb, c->tipo, c->poster) : NULL;
}

// Arte panoramica acima da fileira (#scenery bottom 213; cheia na ficha), com a
// aproximacao de 15 s e a troca de 520 ms.
static void cena(const CatItem *c, float h, float a) {
  arteDesenha(&arteCena, c ? c->backdrop : NULL, 1920.0f, (GfxRect){ 0, 0, 1920.0f, h }, 0.72f, 0.39f, 1, a);
}

static unsigned corMix(unsigned a, unsigned b, float t) {
  unsigned r = 0;
  for (int i = 0; i < 32; i += 8)
    r |= (unsigned)(anim_mistura((float)((a >> i) & 255u), (float)((b >> i) & 255u), t) + 0.5f) << i;
  return r;
}
// `alto` corta o que outra camada ja cobre; a ponta transparente nao se pinta.
static void degradeMix(int horizontal, float alto, int n, const float *p0, const unsigned *c0,
                       const float *p1, const unsigned *c1, float t) {
  float pos[5]; unsigned c[5];
  for (int i = 0; i < n; i++) { pos[i] = anim_mistura(p0[i], p1[i], t); c[i] = corMix(c0[i], c1[i], t); }
  GfxRect r = { 0, 0, 1920.0f, alto };
  if (horizontal && pos[n - 1] < 1.0f && !(c[n - 1] & 255u)) {
    float fim = pos[n - 1];
    r.w *= fim;
    for (int i = 0; i < n; i++) pos[i] /= fim;
  }
  gfx_degrade(r, 0, horizontal, n, pos, c);
}
// #shade + #light: leitura a esquerda e embaixo, luz da noite da obra. O inicio,
// a ficha (k) e as perguntas (q) tem as mesmas camadas com outros valores: a
// passagem mistura os valores e nao empilha tela sobre tela.
static void sombras(float k, float q) {
  static const float hI[4] = { 0.0f, 0.28f, 0.52f, 0.78f }, hF[4] = { 0.0f, 0.315f, 0.63f, 1.0f }, hQ[4] = { 0.0f, 0.24f, 0.39f, 0.69f };
  static const unsigned cI[4] = { 0x040711FAu, 0x070914BDu, 0x07091440u, 0x07091400u },
                        cF[4] = { 0x040611DAu, 0x050813C1u, 0x060914A8u, 0x05071524u },
                        cQ[4] = { 0x080B12FFu, 0x080B12F5u, 0x080B12BDu, 0x080B1200u };
  // De cima para baixo; a do inicio fecha opaca em 864, senao a arte clara corta em linha.
  static const float vI[5] = { 0.0f, 0.36f, 0.63f, 0.80f, 1.0f }, vQ[5] = { 0.0f, 0.25f, 0.56f, 0.81f, 1.0f };
  static const unsigned dI[5] = { 0x030610BAu, 0x03061019u, 0x070A1100u, NV_C_HOME21_C_070A11FF, NV_C_HOME21_C_070A11FF },
                        dF[5] = { 0x03061000u, 0x03061000u, 0x070A1100u, 0x070A1100u, 0x070A1100u },
                        dQ[5] = { 0x080B1290u, 0x080B1200u, 0x080B1200u, 0x080B12B8u, 0x080B12FFu };
  float t = q > 0.0f ? q : k;
  // No inicio parado a vertical fecha opaca em 864: a horizontal para ali.
  degradeMix(1, k <= 0.0f && q <= 0.0f ? 864.0f : 1080.0f, 4, hI, cI, q > 0.0f ? hQ : hF, q > 0.0f ? cQ : cF, t);
  if (k < 1.0f) degradeMix(0, 1080.0f, 5, vI, dI, q > 0.0f ? vQ : vI, q > 0.0f ? dQ : dF, t);
  float luz = anim_mistura(0.54f, 0.13f, k) * (1.0f - q);
  if (luz > 0.004f)
    gfx_luz_canto((GfxRect){ 0, 0, 1920.0f, 1080.0f }, 0, anim_mistura(230.4f, 230.0f, k), 702.0f, 900.0f,
                  noiteV[0], noiteV[1], noiteV[2], luz);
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

// A mesma linha indo de uma cor a outra com o foco: um raster branco so.
static void linhaFoco(TxtEstilo e, const char *s, float x, float cy, unsigned c0, unsigned c1, float f, float a) {
  float r, g, b, ca; corHex(corMix(c0, c1, f), &r, &g, &b, &ca);
  TxtLinha l = txt_linha(e, s, 255, 255, 255, 255);
  txt_desenhar_tom(l, x, cy - l.h * 0.5f, r, g, b, a * ca);
}
static void iconeFoco(GfxRect r, const char *ic, unsigned c0, unsigned c1, float f, float a) {
  float cr, cg, cb, ca; corHex(corMix(c0, c1, f), &cr, &cg, &cb, &ca);
  gfx_icone(r, ic, cr, cg, cb, a);
}
// Rotulo de botao: dois pesos fundidos no mesmo lugar.
static void rotuloFoco(const char *s, float x, float cy, unsigned c0, unsigned c1, float f, float a) {
  if (f < 0.995f) linhaFoco(TXT_PA_BOT, s, x, cy, c0, c0, 0, a * (1.0f - f));
  if (f > 0.005f) linhaFoco(TXT_PA_BOTF, s, x, cy, c1, c1, 0, a * f);
}
static float rotuloW(const char *s, float f) { return anim_mistura(textoW(TXT_PA_BOT, s), textoW(TXT_PA_BOTF, s), f); }

// Botao em pilula (.steps/#actions): 60 de altura, 32 de folga, icone 22 a 10.
static float botaoFolga = 32.0f;     // 32; o Mix usa 21 (cinema.css)
static float botaoLarg(const char *icone, const char *rot, float f) {
  return botaoFolga * 2.0f + (icone ? 32.0f : 0.0f) + rotuloW(rot, f);
}
// Vidro em repouso e placa branca com o foco, no mesmo lugar.
static void placaFoco(GfxRect r, float f, float a) {
  if (f < 0.995f) {
    if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.0f, a * (1.0f - f));
    cor(r, 0.5f, NV_C_GLASS_CHIP, a * (1.0f - f));
    if (r.w > r.h) cor((GfxRect){ r.x + 30.0f, r.y, r.w - 60.0f, 1.0f }, 0, NV_C_GLASS_HIGHLIGHT, a * (1.0f - f));
  }
  if (f > 0.005f) {
    gfx_sombra_caixa(r, 30.0f, 0, 12.0f, 32.0f, corMix(0u, NV_C_HOME21_C_00000066, f * a));
    cor(r, 0.5f, NV_C_HOME21_C_F4F5F7FF, a * f);
  }
}
static float botao(float x, float y, const char *icone, const char *rot, float f, float a) {
  float w = botaoLarg(icone, rot, f), cx = x + botaoFolga;
  placaFoco((GfxRect){ x, y, w, 60.0f }, f, a);
  if (icone) {
    iconeFoco((GfxRect){ cx, y + 19.0f, 22.0f, 22.0f }, icone, 0xF3F2EFFFu, 0x0B0C0EFFu, f, a);
    cx += 32.0f;
  }
  rotuloFoco(rot, cx, y + 30.0f, 0xF3F2EFFFu, 0x0B0C0EFFu, f, a);
  return w;
}

static void kbd(float *x, float cy, const char *icone1, const char *icone2, const char *txt, const char *rot, float a) {
  float w = 20.0f + (icone1 ? 16.0f : 0) + (icone2 ? 22.0f : 0) + (txt ? textoW(TXT_PA_KBD, txt) : 0);
  GfxRect r = { *x, cy - 15.0f, w, 30.0f };
  cor(r, 8.0f / 30.0f, NV_C_GLASS_KEY, a);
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
  else if (qTemResultado && vista == V_INICIO) rotOk = i18n("Abrir resultado");
  kbd(&x, cy, "aj_arrow-left", "aj_arrow-right", NULL, i18n("Navegar"), a);
  kbd(&x, cy, "aj_arrow-up", "aj_arrow-down", NULL, i18n("Mudar de \xc3\xa1rea"), a);
  kbd(&x, cy, NULL, NULL, "OK", rotOk, a);
  kbd(&x, cy, "aj_corner-up-left", NULL, NULL, i18n("Voltar"), a);   // controle de TV nao tem Esc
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

// Marca + "Explorar": o inicio e a ficha dividem a mesma, parada.
static void marca(float a) {
  gfx_sense_fluxo((GfxRect){ 86.0f, 45.0f, 36.0f, 36.0f }, 18.0f, 0.0f, 5, a);
  linha(TXT_PA_MARCA, i18n("Explorar"), 135.0f, 63.0f, 0xF3F2EFFFu, a);
}
// O menu de abas (icone 56; a aba em foco abre o rotulo).
static void menuAbas(float a) {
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
  cor((GfxRect){ p.x + 32.0f, p.y, p.w - 64.0f, 1.0f }, 0, NV_C_GLASS_HIGHLIGHT, a);
  float x = p.x + 5.0f;
  int atualModo = lista.modo == M_CONEX ? M_TODOS : lista.modo;
  for (int i = 0; i < 4; i++) {
    GfxRect b = { x, p.y + 4.0f, larg[i], 56.0f };
    float f = pf(PF_NAV + i, area == F_NAV && navFoco == i && vista == V_INICIO);
    cor(b, 0.5f, NV_C_EO_GLASS_STROKE, a * pf(PF_MODO + i, i == atualModo) * (1.0f - f));
    cor(b, 0.5f, NV_C_HOME21_C_F4F5F7FF, a * f);
    float ix = b.x + 18.0f + 6.0f * anim_suave(navLarg[i]);
    iconeFoco((GfxRect){ ix, b.y + 18.0f, 20.0f, 20.0f }, icones[i], 0xF3F2EFFFu, 0x0B0C0EFFu, f, a);
    if (navRot[i] > 0.01f) {
      gfx_recorte(b.x, b.y, b.w, b.h);
      linhaFoco(TXT_PA_BOTF, rots[i], ix + 30.0f, b.y + 28.0f, 0xF3F2EFFFu, 0x0B0C0EFFu, f, a * navRot[i]);
      gfx_sem_recorte();
    }
    x += larg[i] + 4.0f;
  }
  // Movimento: disco de vidro a esquerda da ilha do relogio.
  GfxRect m = { xIlha - 17.0f - 56.0f, 35.0f, 56.0f, 56.0f };
  float mf = pf(PF_NAV + 4, area == F_NAV && navFoco == 4 && vista == V_INICIO);
  if (ajustes_vidro() && mf < 0.995f) gfx_vidro_chip(m, 0.5f, 0.0f, a * (1.0f - mf));
  cor(m, 0.5f, NV_C_GLASS_ISLAND, a * (1.0f - mf));
  cor(m, 0.5f, NV_C_HOME21_C_F4F5F7FF, a * mf);
  if (reduzLocal) gfx_anel(m, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_HOME21_C_A8DBFF), a);
  iconeFoco((GfxRect){ m.x + 17.0f, m.y + 17.0f, 22.0f, 22.0f }, "aj_sliders-horizontal", NV_C_GLASS_FG, NV_C_GLASS_BG, mf, a);
}

static void anelCapa(GfxRect r, float raioPx, float f, float a) {
  if (f <= 0.005f) return;
  gfx_sombra_caixa(r, raioPx, 0, 12.0f, 32.0f, corMix(0u, NV_C_HOME21_C_00000066, f * a));
  GfxRect anel = { r.x - 4.0f, r.y - 4.0f, r.w + 8.0f, r.h + 8.0f };
  cor(anel, (raioPx + 4.0f) / anel.w, 0xFFFFFFFFu, a * f);
}
static void capa(const CatItem *c, GfxRect r, float f, float ativa, float a) {
  float raio = 19.0f / r.w;
  anelCapa(r, 19.0f, f, a);
  imagem(capaUrl(c), r, raio, a * anim_mistura(0.84f, 1.0f, fmaxf(f, ativa)), 220.0f);
  // Selo de salvo: vidro 12 de raio no canto (right 9, top 9) com o check.
  if (ehSalvo(c)) {
    GfxRect st = { r.x + r.w - 9.0f - 40.0f, r.y + 9.0f, 40.0f, 37.0f };
    if (ajustes_vidro()) gfx_vidro_chip(st, 12.0f / 37.0f, 0.0f, a);
    cor(st, 12.0f / 37.0f, NV_C_GLASS_ISLAND, a);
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
  cor((GfxRect){ bx, cy - 2.0f, 122.0f, 4.0f }, 0.5f, NV_C_HOME21_C_FFFFFF2B, a);
  if (lista.n) gfx_cor((GfxRect){ bx, cy - 2.0f, barraX, 4.0f }, 0.5f, tomV[0], tomV[1], tomV[2], a);
  float y = topo + 42.0f + 29.0f;
  gfx_recorte(0, y - 30.0f, 1920.0f, PA_CAPA_H + 60.0f);
  for (int i = 0; i < lista.n; i++) {
    float x = PA_X + PA_PASSO * i + trilhaX;
    if (x > 1920.0f || x + PA_CAPA_W < 0) continue;
    if (esconderAtual && i == lista.pos) continue;    // a capa esta voando
    const CatItem *c = itemDe(lista.ids[i], NULL);
    capa(c, (GfxRect){ x, y, PA_CAPA_W, PA_CAPA_H }, pf(PF_CAPA + i, area == F_CAPA && i == lista.pos && vista == V_INICIO),
         pf(PF_ATIVA + i, i == lista.pos), a);
  }
  gfx_sem_recorte();
}

// O texto de uma obra da lugar ao da outra: o antigo sai em 80 ms e o novo entra
// logo atras. `fn` desenha o texto de uma obra com a opacidade dada.
static void trocaObra(void (*fn)(const CatItem *, float, float), const CatItem *c, float a, float dy) {
  if (paginaMuda) { fn(c, a, dy); return; }
  const CatItem *novo = itemDe(destId, NULL), *velho = destAnt[0] ? itemDe(destAnt, NULL) : NULL;
  if (destMs >= PA_DEST_MS || !velho) { fn(novo && vista == V_INICIO ? novo : c, a, dy); return; }
  float sai = destDe * (1.0f - anim_clamp(destMs / (reduzido() ? 50.0f : 80.0f), 0, 1)), entra = destEntra();
  if (sai > 0.004f) fn(velho, a * sai, dy);
  if (entra > 0.004f && novo) fn(novo, a * entra, dy);
}

static void destaque(const CatItem *c, float a, float dy) {
  const float *tom = tomV;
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
  float nome, la = logoEntra(c->logo, lt != 0, &nome);
  if (la > 0.0f) {
    float asp = tex_aspecto(c->logo);
    float w = lr.w, h = asp > 0 ? w / asp : lr.h;
    if (h > lr.h) { h = lr.h; w = h * asp; }
    gfx_tex_aspect_atual = asp;
    gfx_rect((GfxRect){ lr.x, lr.y + (lr.h - h) * 0.5f, w, h }, lt, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a * la);
    gfx_tex_aspect_atual = 0.0f;
  }
  if (nome > 0.0f) linhaCorta(TXT_PA_TIT74, c->titulo, lr.x, lr.y + lr.h * 0.5f, 1000.0f, 0xF6F8FFFFu, a * nome);
  // Nome · ano · duracao · genero, pontos de 5 px a 19 de cada lado.
  float x = PA_X + 1.0f, cy = y + 206.0f;
  const char *partes[4]; int np = 0;
  char ano[8] = "";
  if (anoDe(c)) snprintf(ano, sizeof ano, "%d", anoDe(c));
  partes[np++] = c->titulo; if (ano[0]) partes[np++] = ano;
  if (dur[0]) partes[np++] = dur; if (gen[0]) partes[np++] = gen;
  for (int i = 0; i < np; i++) {
    if (i) { cor((GfxRect){ x + 19.0f, cy - 2.5f, 5.0f, 5.0f }, 0.5f, NV_C_HOME21_C_BCC5D3FF, a); x += 43.0f; }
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
  float f[3];
  for (int i = 0; i < 3; i++) f[i] = pf(PF_ACAO + i, area == F_ACAO && acaoFoco == i && vista == V_INICIO);
  if (xFim > 0)     // alinhado a direita (conexoes)
    x = xFim - botaoLarg(ic[0], rot[0], f[0]) - 12.0f - botaoLarg(ic[1], rot[1], f[1]);
  for (int i = 0; i < 2; i++) x += botao(x, y, ic[i], rot[i], f[i], a) + 12.0f;
  if (lista.modo == M_PERGUNTAS && xFim <= 0) botao(x, y, "aj_arrow-left", i18n("Rever respostas"), f[2], a);
}

// Ponte das conexoes: origem a esquerda, motivo no meio, destino a direita.
static const GfxRect PONTE_ORIGEM = { PA_X, 199.0f, 208.0f, 312.0f };
static void ponteCapa(const CatItem *c, GfxRect img, float a) {
  imagem(capaUrl(c), img, 17.0f / 208.0f, a, 220.0f);
}
static void ponteTexto(const CatItem *c, GfxRect img, int k, float a) {
  char l1[64] = "", dur[32];
  duracaoTxt(minutosDe(c), dur, sizeof dur);
  if (anoDe(c)) snprintf(l1, sizeof l1, "%d \xc2\xb7 %s", anoDe(c), dur);
  else snprintf(l1, sizeof l1, "%s", dur);
  float tx = k == 0 ? img.x + 208.0f + 33.0f : img.x - 33.0f;
  const char *ls[3] = { c->titulo, l1, c->direcao };
  float hs[3] = { -40.0f, 16.0f, 46.0f };
  for (int i = 0; i < 3; i++) {
    if (!ls[i][0]) continue;
    TxtEstilo e = i == 0 ? TXT_PA_PAR : TXT_PA_RAZ;
    float w = fminf(textoW(e, ls[i]), 380.0f);
    linhaCorta(e, ls[i], k == 0 ? tx : tx - w, img.y + 156.0f + hs[i], 380.0f, i == 0 ? 0xF6F8FFFFu : 0xD7DFEDFFu, a);
  }
}
// O que muda com o destino: os textos dele e o motivo no fio.
static void ponteMotivo(const CatItem *d, float a, float dy) {
  const CatItem *o = itemDe(lista.pai, NULL);
  (void)dy;
  if (!o || !d) return;
  ponteTexto(d, (GfxRect){ PA_DIR - 208.0f, PONTE_ORIGEM.y, 208.0f, 312.0f }, 1, a);
  int lg = ligacao(o, d);
  char gen[64], val[160];
  generoDe(d, gen, sizeof gen);
  const char *mot = lg == 3 ? i18n("Mesma dire\xc3\xa7\xc3\xa3o") : lg == 2 ? i18n("Mesmo g\xc3\xaanero") : i18n("Mesmo ano de estreia");
  if (lg == 3) snprintf(val, sizeof val, "%s", d->direcao);
  else if (lg == 2) snprintf(val, sizeof val, "%s", gen);
  else snprintf(val, sizeof val, "%d", anoDe(d));
  float cx = 960.0f, cy = PONTE_ORIGEM.y + 100.0f, w = textoW(TXT_PA_RAZ, mot);
  linha(TXT_PA_RAZ, mot, cx - w * 0.5f, cy + 55.0f, 0xF3F2EFFFu, a);
  TxtLinha l = txt_linha_corta(TXT_PA_FIO, val, 255, 255, 255, 255, 460.0f);
  txt_desenhar_tom(l, cx - l.w * 0.5f, cy + 98.0f - l.h * 0.5f, tomV[0], tomV[1], tomV[2], a);
}
static void ponte(float a, int esconderOrigem) {
  const CatItem *o = itemDe(lista.pai, NULL), *d = atual(NULL);
  if (!o || !d) return;
  const float *tom = tomV;
  // Trilha: os nomes da pilha, separados por ›.
  char tr[512] = "";
  for (int i = 0; i < nPilha; i++) {
    const CatItem *c = itemDe(pilha[i].ids[pilha[i].pos], NULL);
    if (!c) continue;
    if (tr[0]) strncat(tr, " \xe2\x80\xba ", sizeof tr - strlen(tr) - 1);
    strncat(tr, c->titulo, sizeof tr - strlen(tr) - 1);
  }
  linhaCorta(TXT_PA_TRILHA, tr, PA_X, 143.0f + 14.0f, 1748.0f, 0xCCD9ECFFu, a);
  GfxRect dest = { PA_DIR - 208.0f, PONTE_ORIGEM.y, 208.0f, 312.0f };
  float y = PONTE_ORIGEM.y;
  gfx_sombra_caixa(PONTE_ORIGEM, 17.0f, 0, 12.0f, 40.0f, corMix(0u, NV_C_HOME21_C_00000077, a));
  gfx_sombra_caixa(dest, 17.0f, 0, 12.0f, 40.0f, corMix(0u, NV_C_HOME21_C_00000077, a));
  if (!esconderOrigem) ponteCapa(o, PONTE_ORIGEM, a);
  ponteTexto(o, PONTE_ORIGEM, 0, a);
  { const CatItem *velho = !paginaMuda && destAnt[0] ? itemDe(destAnt, NULL) : NULL, *novo = paginaMuda ? d : itemDe(destId, NULL);
    float u = velho ? anim_suave(anim_clamp(destMs / PA_DEST_MS, 0, 1)) : 1.0f, an = a * u;
    if (velho && an < 0.999f) ponteCapa(velho, dest, a * (1.0f - u) / (1.0f - an));
    ponteCapa(novo ? novo : d, dest, an); }
  float cx = 960.0f, cy = y + 100.0f;
  { float pos[2] = { 0.0f, 1.0f };
    unsigned c0 = ((unsigned)(tom[0] * 255) << 24) | ((unsigned)(tom[1] * 255) << 16) | ((unsigned)(tom[2] * 255) << 8);
    unsigned ca[2] = { c0, c0 | (unsigned)(255 * a) }, cb[2] = { c0 | (unsigned)(255 * a), c0 };
    gfx_degrade((GfxRect){ cx - 230.0f, cy - 1.0f, 188.0f, 2.0f }, 0, 1, 2, pos, ca);
    gfx_degrade((GfxRect){ cx + 42.0f, cy - 1.0f, 188.0f, 2.0f }, 0, 1, 2, pos, cb); }
  gfx_icone((GfxRect){ cx - 21.5f, cy - 21.5f, 43.0f, 43.0f }, "aj_link", tom[0], tom[1], tom[2], a);
  trocaObra(ponteMotivo, d, a, 0);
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
    if (feitas++) { cor((GfxRect){ x + 19.0f, cy - 2.5f, 5.0f, 5.0f }, 0.5f, NV_C_HOME21_C_BCC5D3FF, a); x += 43.0f; }
    x += linhaCorta(e, partes[i], x, cy, 600.0f, 0xE4E8EFFFu, a);
  }
}

// MIX SURPRESA (d22-d28): resumo a esquerda, grade 4 x 2 a direita, fundo
// com a arte do filme em foco a 23% e desfocada (textura pequena ampliada).
static void mixFilme(const CatItem *c, float a, float y) {
  float x = PA_X;
  if (c) {
    GLuint lt = c->logo[0] ? tex_obter_logo_larg(c->logo, 480.0f) : 0;
    float nome, la = logoEntra(c->logo, lt != 0, &nome), my = anim_mistura(825.0f, 762.0f, nome);
    if (la > 0.0f) {
      float asp = tex_aspecto(c->logo), lw = 480.0f, lh = asp > 0 ? lw / asp : 108.0f;
      if (lh > 108.0f) { lh = 108.0f; lw = lh * asp; }
      gfx_tex_aspect_atual = asp;
      gfx_rect((GfxRect){ x, 690.0f + y + (108.0f - lh), lw, lh }, lt, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a * la);
      gfx_tex_aspect_atual = 0.0f;
    }
    if (nome > 0.0f) linhaCorta(TXT_PA_ESC, c->titulo, x, 711.0f + y, 630.0f, 0xF6F8FFFFu, a * nome);
    char ano[8] = "", dur[32], gen[64];
    if (anoDe(c)) snprintf(ano, sizeof ano, "%d", anoDe(c));
    duracaoTxt(minutosDe(c), dur, sizeof dur);
    generoDe(c, gen, sizeof gen);
    const char *ps[3] = { ano, dur, gen };
    metaPontos(TXT_PA_BOT, ps, 3, x, my + y, a);
    txt_bloco_corta(TXT_PA_TRILHA, c->sinopse, 0xD4, 0xDA, 0xE6, x, my + 29.0f + y, 600.0f, 34.0f, a, 2);
  }
}

static void mixTela(const CatItem *c, int idx, float a, float dy, int voando) {
  arteDesenha(&arteMix, c ? c->backdrop : NULL, 96.0f, (GfxRect){ -40.0f, -40.0f, 2000.0f, 1160.0f }, 0.5f, 0.5f, 0, 0.23f * a);
  float x = PA_X, y = dy;
  // Sense | Sorteio N
  gfx_sense_fluxo((GfxRect){ x + 1.0f, 175.0f + y, 34.0f, 34.0f }, 17.0f, 0.0f, 5, a);
  float w = textoW(TXT_PA_H2, i18n("Sense"));
  linha(TXT_PA_H2, i18n("Sense"), x + 49.0f, 192.0f + y, 0xF3F2EFFFu, a);
  cor((GfxRect){ x + 49.0f + w + 17.0f, 180.0f + y, 1.0f, 24.0f }, 0, NV_C_FLOW00_PROGRESS_TRACK, a);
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
      cor((GfxRect){ sx + 20.0f, cy - 2.5f, 5.0f, 5.0f }, 0.5f, NV_C_HOME21_C_8994A6FF, a); sx += 45.0f;
      snprintf(nb, sizeof nb, "%d", nn);
      linha(TXT_PA_FIO, nb, sx, cy, 0xF3F2EFFFu, a); sx += textoW(TXT_PA_FIO, nb) + 12.0f;
      linha(TXT_PA_META, nn == 1 ? i18n("novidade") : i18n("novidades"), sx, cy, 0xF3F2EFFFu, a);
    } }
  // Acoes: Ver ficha, Salvar/Salvo, Sortear novamente, Fixar na Home (folga 21).
  // A quarta so com o rotulo quando cabe antes da grade; senao, so o pino
  // num botao redondo de 60 (o rotulo vai no aviso ao acionar).
  { int salvo = ehSalvo(c), fix = mixFixado();
    const char *rot[4] = { i18n("Ver ficha"), salvo ? i18n("Salvo") : i18n("Salvar"), i18n("Sortear novamente"),
                           fix ? i18n("Tirar da Home") : i18n("Fixar na Home") };
    const char *ic[4] = { "aj_info", salvo ? "aj_check" : "aj_bookmark", "aj_shuffle", fix ? "aj_pin-off" : "aj_pin" };
    float bx = x;
    botaoFolga = 21.0f;
    float soma = 0.0f;
    for (int i = 0; i < 4; i++) soma += botaoLarg(ic[i], rot[i], area == F_ACAO && acaoFoco == i ? 1.0f : 0.0f) + 12.0f;
    int cabe = x + soma - 12.0f <= PA_MIX_X - 40.0f;
    for (int i = 0; i < 4; i++) {
      float ba = (i == 2 && lista.n <= 1) ? 0.45f : 1.0f;   // 1 filme: sem novo sorteio
      float f = pf(PF_ACAO + i, area == F_ACAO && acaoFoco == i && vista == V_INICIO);
      if (i == 3 && !cabe) {
        GfxRect r = { bx, 513.0f + y, 60.0f, 60.0f };
        placaFoco(r, f, a);
        iconeFoco((GfxRect){ bx + 19.0f, 513.0f + y + 19.0f, 22.0f, 22.0f }, ic[3], NV_C_GLASS_FG, NV_C_GLASS_BG, f, a);
        continue;
      }
      bx += botao(bx, 513.0f + y, ic[i], rot[i], f, a * ba) + 12.0f;
    }
    botaoFolga = 32.0f; }
  (void)idx;
  // Filme em foco
  cor((GfxRect){ x, 627.0f + y, 630.0f, 1.0f }, 0, NV_C_HOME21_C_FFFFFF30, a);
  linha(TXT_PA_CAP, i18n("Filme em foco"), x, 666.0f + y, 0xF3F2EFFFu, a);
  if (c) trocaObra(mixFilme, c, a, y);
  // Grade
  for (int i = 0; i < lista.n; i++) {
    const CatItem *k = itemDe(lista.ids[i], NULL);
    GfxRect r = capaRect(i);
    r.y += y;
    if (!(voando && i == lista.pos)) capa(k, r, pf(PF_CAPA + i, area == F_CAPA && i == lista.pos && vista == V_INICIO), 1.0f, a);
    if (mixNovo[i]) {
      float nw = textoW(TXT_PA_NOVO, i18n("Novo")) + 24.0f;
      GfxRect nr = { r.x + 10.0f, r.y + 10.0f, nw, 32.0f };
      if (ajustes_vidro()) gfx_vidro_chip(nr, 8.0f / 32.0f, 0.0f, a);
      cor(nr, 8.0f / 32.0f, NV_C_GLASS_ISLAND, a);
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

// --- desenho das 3 perguntas (d16-d18) --------------------------------------
// Medidas de #questions no prototipo (Explorar-interativo.html): marca no
// lugar da de Explorar, passos cy 197, pergunta 62 cy 288, relogio de 448 com
// centro (461, 576), leque de capas 228 x 342 com centro x 491, ano 186.
static void qFundo(const CatItem *f, float a) {
  arteDesenha(&arteQuiz, f ? f->backdrop : NULL, 1920.0f, (GfxRect){ 1920.0f * 0.12f, 0, 1920.0f, 1080.0f }, 0, 0, 0, a);   // right: -12%
}

// Botao em texto do prototipo (#qback): sem fundo, branco com o foco.
static float qBotaoTexto(float x, float cy, const char *rot, float f, float a) {
  float w = 60.0f + rotuloW(rot, f);
  cor((GfxRect){ x, cy - 30.0f, w, 60.0f }, 0.5f, 0xFFFFFFFFu, a * f);
  iconeFoco((GfxRect){ x + 14.0f, cy - 11.0f, 22.0f, 22.0f }, "aj_arrow-left", 0xC4CBD8FFu, 0x10141DFFu, f, a);
  rotuloFoco(rot, x + 46.0f, cy, 0xC4CBD8FFu, 0x10141DFFu, f, a);
  return w;
}
static float qF(int i) { return pf(PF_QUIZ + i, vista == V_QUIZ && qFoco == i); }
static void qAcoes(float cx, float cy, float a) {
  const char *rt = i18n("Tanto faz");
  const char *rv = qIdx ? i18n("Pergunta anterior") : i18n("Voltar ao Explorar");
  float f1 = qF(1), f2 = qF(2);
  botaoFolga = 21.0f;
  float w1 = botaoLarg(NULL, rt, f1), w2 = 60.0f + rotuloW(rv, f2);
  float x = cx - (w1 + 24.0f + w2) * 0.5f;
  botao(x, cy - 30.0f, NULL, rt, f1, a);
  botaoFolga = 32.0f;
  qBotaoTexto(x + w1 + 24.0f, cy, rv, f2, a);
}

static void qSeta(float cx, float cy, float d, int esq, float claro, float a) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  cor(r, 0.5f, corMix(NV_C_HOME21_C_FFFFFF1C, NV_C_HOME21_C_F3F6FFFF, claro), a);
  iconeFoco((GfxRect){ cx - 15.0f, cy - 15.0f, 30.0f, 30.0f }, esq ? "aj_chevron-left" : "aj_chevron-right",
            0xFFFFFFFFu, 0x10141DFFu, claro, a);
}

// Digitos que deslizam (290 ms, 108% da celula) quando a opcao muda.
static void qDigitos(TxtEstilo e, float px, float cx, float cy, float a) {
  float cel[16], tot = 0;
  int n = (int)strlen(qTxt);
  if (n > 15) n = 15;
  for (int i = 0; i < n; i++) { cel[i] = qTxt[i] == ':' ? px * 0.30f + 16.0f : px * 0.60f; tot += cel[i]; }
  float u = 1.0f;
  if (qTxtT0) {
    u = anim_clamp((float)(relMs() - qTxtT0) / 290.0f, 0, 1);
    u = modal21_bezier(0.2f, 0.8f, 0.2f, 1.0f, u);
    if (u >= 1.0f) qTxtT0 = 0;
  }
  float x = cx - tot * 0.5f;
  int mesmoTam = (int)strlen(qTxtAnt) == n;
  for (int i = 0; i < n; i++) {
    char s[2] = { qTxt[i], 0 }, o[2] = { mesmoTam ? qTxtAnt[i] : 0, 0 };
    TxtLinha l = txt_linha(e, s, 255, 255, 255, 255);
    float gx = x + (cel[i] - l.w) * 0.5f, gy = cy - l.h * 0.5f;
    if (u < 1.0f && qDir && o[0] && o[0] != s[0]) {
      gfx_recorte(x, gy, cel[i], (float)l.h);
      TxtLinha lo = txt_linha(e, o, 255, 255, 255, 255);
      txt_desenhar_alpha(lo, x + (cel[i] - lo.w) * 0.5f - qDir * 1.08f * cel[i] * u, gy, a);
      txt_desenhar_alpha(l, gx + qDir * 1.08f * cel[i] * (1.0f - u), gy, a);
      gfx_sem_recorte();
    } else txt_desenhar_alpha(l, gx, gy, a);
    x += cel[i];
  }
}

static void qRelogio(float cx, float cy, int contagem, float a) {
  float v = qArcPara;
  if (qArcT0) {
    float u = anim_clamp((float)(relMs() - qArcT0) / 350.0f, 0, 1);
    v = qArcDe + (qArcPara - qArcDe) * modal21_bezier(0.25f, 0.1f, 0.25f, 1.0f, u);
    if (u >= 1.0f) qArcT0 = 0;
  }
  GfxRect fundo = { cx - 219.5f, cy - 219.5f, 439.0f, 439.0f };
  cor(fundo, 0.5f, NV_C_HOME21_C_101520B0, a);
  gfx_anel(fundo, 0.5f, 9.0f, 1, 1, 1, 0.19f * a);
  for (int i = 0; i < 60; i++) {           // marcas: a cada 5 maior
    int g = i % 5 == 0;
    float w = g ? 4.0f : 2.0f, h = g ? 18.0f : 8.0f;
    gfx_girar((float)i * 6.0f * 3.14159265f / 180.0f, cx, cy);
    cor((GfxRect){ cx - w * 0.5f, cy - 194.0f, w, h }, 0, g ? NV_C_HOME21_C_FFFFFFBA : NV_C_HOME21_C_FFFFFF55, a);
    gfx_sem_girar();
  }
  gfx_arco((GfxRect){ cx - 220.0f, cy - 220.0f, 440.0f, 440.0f }, 10.0f, 0.0f, v / 180.0f,
           GFX_HEXBYTE_F(0xC6), GFX_HEXBYTE_F(0xD6), 1.0f, a);
  float ang = v * 2.0f * 3.14159265f / 180.0f;
  float hx = cx + 215.0f * sinf(ang), hy = cy - 215.0f * cosf(ang);
  GfxRect m = { hx - 14.0f, hy - 14.0f, 28.0f, 28.0f };
  cor(m, 0.5f, 0xFFFFFFFFu, a);
  gfx_anel(m, 0.5f, 4.0f, GFX_TOK_RGB(NV_C_HOME21_C_A7BBF7), a);
  char t[48];
  snprintf(t, sizeof t, contagem == 1 ? i18n("%d filme") : i18n("%d filmes"), contagem);
  float w = textoW(TXT_PA_Q25, t);
  linha(TXT_PA_Q25, t, cx - w * 0.5f, cy - 106.0f, 0xD4DEF3FFu, a);
  { time_t fim = time(NULL) + (time_t)qOpc[qSel] * 60; struct tm tm; char h[16];
    localtime_r(&fim, &tm); strftime(h, sizeof h, "%H:%M", &tm);
    snprintf(t, sizeof t, i18n("At\xc3\xa9 %s"), h);
    w = textoW(TXT_PA_Q25, t);
    linha(TXT_PA_Q25, t, cx - w * 0.5f, cy + 107.0f, 0xD4DEF3FFu, a); }
  qDigitos(TXT_PA_DIAL, 108.0f, cx, cy, a);
}

static float qLeqX(float o) {               // showGenre: com 4, os lados abrem 1,25 / 1,85
  if (qN != 4) return o;
  float d = fabsf(o), s = o < 0 ? -1.0f : 1.0f;
  return s * (d <= 1.0f ? 1.25f * d : 1.25f + 0.6f * (d - 1.0f));
}
static void qLeque(float cx, float cy, float a) {
  const float *off = qDeckX;
  // de tras para frente: a mais distante primeiro
  int ordem[PA_QOPC];
  for (int k = 0; k < qN; k++) ordem[k] = k;
  for (int k = 1; k < qN; k++)
    for (int q = k; q > 0 && fabsf(off[ordem[q]]) > fabsf(off[ordem[q - 1]]); q--) {
      int t = ordem[q]; ordem[q] = ordem[q - 1]; ordem[q - 1] = t;
    }
  for (int camada = 0; camada < qN; camada++) {
    int i = ordem[camada];
    if (i < 0) continue;
    float d = fabsf(off[i]);
    if (d > 3.0f) continue;
    float s = 1.0f - d * 0.13f, luz = 1.0f - d * 0.27f;
    float w = 228.0f * s, h = 342.0f * s;
    float x = cx + qLeqX(off[i]) * 96.0f - w * 0.5f, y = cy + d * 8.0f - h * 0.5f;
    GfxRect r = { x, y, w, h };
    int primeiro;
    qConta(1, i, &primeiro);
    const CatItem *f = primeiro >= 0 ? itemDe(qBase.ids[primeiro], NULL) : NULL;
    gfx_girar(off[i] * 9.0f * 3.14159265f / 180.0f, x + w * 0.5f, y + h * 0.5f);
    float ca = a * qDeckA[i], an = qF(0) * anim_clamp(1.0f - 2.0f * d, 0.0f, 1.0f);
    if (an > 0.005f) {
      cor((GfxRect){ x - 10.0f, y - 10.0f, w + 20.0f, h + 20.0f }, 28.0f / (h + 20.0f), 0xFFFFFFFFu, ca * an);
      cor((GfxRect){ x - 5.0f, y - 5.0f, w + 10.0f, h + 10.0f }, 23.0f / (h + 10.0f), NV_C_HOME21_C_080B12, ca * an);
    }
    gfx_sombra_caixa(r, 18.0f, 0, 20.0f, 36.0f, NV_C_HOME21_C_00000088);
    const char *url = capaUrl(f);
    GLuint t = url && url[0] ? tex_obter_larg(url, 240.0f) : 0;
    float ch = chegada(url, t != 0);
    if (ch < 1.0f) cor(r, 18.0f / w, NV_C_HOME21_C_202839FF, ca);
    if (t) { gfx_tex_aspect_atual = tex_aspecto(url);
             gfx_rect(r, t, GFX_CARD, 0, 0, 0, 18.0f / w, luz, luz, luz, ca * ch); gfx_tex_aspect_atual = 0.0f; }
    gfx_sem_girar();
  }
  float claro = qF(0);
  qSeta(cx - 371.0f, cy - 5.0f, 68.0f, 1, claro, a);
  qSeta(cx + 371.0f, cy - 5.0f, 68.0f, 0, claro, a);
  if (qN > 0) {
    float w = textoW(TXT_PA_GEN, qGenOpc[qSel]);
    linha(TXT_PA_GEN, qGenOpc[qSel], cx - w * 0.5f, cy + 225.0f, 0xF3F2EFFFu, a);
    char t[48]; int nc = qConta(1, qSel, NULL);
    snprintf(t, sizeof t, nc == 1 ? i18n("%d filme") : i18n("%d filmes"), nc);
    w = textoW(TXT_PA_META, t);
    linha(TXT_PA_META, t, cx - w * 0.5f, cy + 272.0f, 0xCCD8EAFFu, a);
  }
}

static void qPassos(float y, float a) {
  float x = PA_X;
  const char *nomes[3] = { i18n("Dura\xc3\xa7\xc3\xa3o"), i18n("G\xc3\xaanero"), i18n("\xc3\x89poca") };
  for (int k = 0; k < 3; k++) {
    if (k) { cor((GfxRect){ x + 11.0f, y - 1.0f, 54.0f, 2.0f }, 0, NV_C_FLOW00_PROGRESS_TRACK, a); x += 76.0f; }
    int feito = k < qIdx;
    float at = pf(PF_PASSO + k, k == qIdx);
    GfxRect b = { x, y - 18.0f, 36.0f, 36.0f };
    cor(b, 0.5f, corMix(NV_C_BIBLIO_LIGHT, NV_C_HOME21_C_D0DDFFFF, at), a);
    if (feito) gfx_icone((GfxRect){ x + 7.0f, y - 11.0f, 22.0f, 22.0f }, "aj_check", 1, 1, 1, a);
    else { char nb[4]; snprintf(nb, sizeof nb, "%d", k + 1);
           float w = textoW(TXT_PA_KBD, nb);
           linhaFoco(TXT_PA_KBD, nb, x + 18.0f - w * 0.5f, y, 0xFFFFFFFFu, 0x101627FFu, at, a); }
    x += 47.0f;
    char rot[80];
    if (feito) qRotulo(k, rot, sizeof rot); else snprintf(rot, sizeof rot, "%s", nomes[k]);
    linhaFoco(TXT_PA_META, rot, x, y, feito ? 0xCADBFFFFu : 0xBFC8D9FFu, 0xFFFFFFFFu, at, a);
    x += textoW(TXT_PA_META, rot);
  }
}

static const CatItem *qExemplo(void) {
  int primeiro = -1;
  if (qFoco == 0 && qN > 0) qConta(qIdx, qSel, &primeiro);
  else qConta(qIdx, -1, &primeiro);
  const CatItem *f = primeiro >= 0 ? itemDe(qBase.ids[primeiro], NULL) : NULL;
  return f;
}

static void quizFrente(float a) {
  const CatItem *f = qExemplo();
  // A pergunta que sai apaga em 80 ms; a nova sobe 20 px em 315 ms.
  float dy = 0, al = 1.0f;
  if (qT0) {
    float u = modal21_bezier(0.2f, 0.8f, 0.2f, 1.0f, anim_clamp((float)(relMs() - qT0) / 315.0f, 0, 1));
    dy = 20.0f * (1.0f - u); al = u;
    if (u >= 1.0f) qT0 = 0;
  }
  if (qIndo) al = 1.0f - anim_clamp((float)(relMs() - qIndoEm) / 80.0f, 0, 1);
  gfx_sense_fluxo((GfxRect){ 86.0f, 45.0f, 36.0f, 36.0f }, 18.0f, 0.0f, 5, a);
  linha(TXT_PA_MARCA, i18n("3 perguntas"), 135.0f, 63.0f, 0xF3F2EFFFu, a);
  float qa = a * al;
  qPassos(197.0f, a);
  const char *perg[3] = { i18n("Quanto tempo voc\xc3\xaa tem?"), i18n("Qual g\xc3\xaanero voc\xc3\xaa prefere?"),
                          i18n("A partir de que ano?") };
  linhaCorta(TXT_PA_Q, perg[qIdx], PA_X, 288.0f + dy, 1100.0f, 0xF3F2EFFFu, qa);
  if (qN == 0) {
    linha(TXT_PA_FSIN, i18n("Nenhum filme combina com as respostas anteriores."), PA_X, 480.0f + dy, 0xE4EBFAFFu, qa);
    qAcoes(461.0f, 600.0f + dy, qa);
  } else if (qIdx == 0) {
    float f0 = qF(0), va = anim_mistura(0.66f, 1.0f, f0);
    qRelogio(461.0f, 576.0f + dy, qConta(0, qSel, NULL), qa * va);
    qSeta(124.0f, 576.0f + dy, 76.0f, 1, f0, qa * va);
    qSeta(798.0f, 576.0f + dy, 76.0f, 0, f0, qa * va);
    qAcoes(461.0f, 857.0f + dy, qa);
  } else if (qIdx == 1) {
    qLeque(491.0f, 543.0f + dy, qa);
    qAcoes(491.0f, 887.0f + dy, qa);
  } else {
    float f0 = qF(0), va = anim_mistura(0.66f, 1.0f, f0), cx = 461.0f;
    float w = textoW(TXT_PA_LIM, i18n("Desde"));
    linha(TXT_PA_LIM, i18n("Desde"), cx - w * 0.5f, 398.0f + dy, 0xD1DCF5FFu, qa * va);
    qDigitos(TXT_PA_ANO, 186.0f, cx, 530.0f + dy, qa * va);
    qSeta(125.0f, 530.0f + dy, 76.0f, 1, f0, qa * va);
    qSeta(798.0f, 530.0f + dy, 76.0f, 0, f0, qa * va);
    char t[48]; int nc = qConta(2, qSel, NULL);
    snprintf(t, sizeof t, nc == 1 ? i18n("%d filme") : i18n("%d filmes"), nc);
    w = textoW(TXT_PA_FSIN, t);
    linha(TXT_PA_FSIN, t, cx - w * 0.5f, 665.0f + dy, 0xE4EBFAFFu, qa * va);
    qAcoes(cx, 752.0f + dy, qa);
  }
  // O filme de exemplo, embaixo a direita (#quizFilm).
  if (f) {
    float cx = 1920.0f - 95.0f - 370.0f;
    GLuint lt = f->logo[0] ? tex_obter_logo_larg(f->logo, 490.0f) : 0;
    float nome, la = logoEntra(f->logo, lt != 0, &nome);
    if (la > 0.0f) {
      float asp = tex_aspecto(f->logo), lw = 490.0f, lh = asp > 0 ? lw / asp : 152.0f;
      if (lh > 152.0f) { lh = 152.0f; lw = lh * asp; }
      gfx_tex_aspect_atual = asp;
      gfx_rect((GfxRect){ cx - lw * 0.5f, 916.0f - lh, lw, lh }, lt, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a * la);
      gfx_tex_aspect_atual = 0.0f;
    }
    if (nome > 0.0f) {
      float w = fminf(textoW(TXT_PA_ESC, f->titulo), 740.0f);
      linhaCorta(TXT_PA_ESC, f->titulo, cx - w * 0.5f, 880.0f, 740.0f, 0xF6F8FFFFu, a * nome);
    }
    char ano[8] = "", dur[32];
    if (anoDe(f)) snprintf(ano, sizeof ano, "%d", anoDe(f));
    duracaoTxt(minutosDe(f), dur, sizeof dur);
    const char *ps[3] = { f->titulo, ano, dur };
    float tw = 0; int np = 0;
    for (int i = 0; i < 3; i++) if (ps[i][0]) { tw += textoW(TXT_PA_META, ps[i]) + (np++ ? 43.0f : 0); }
    metaPontos(TXT_PA_META, ps, 3, cx - tw * 0.5f, 954.0f, a);
  }
  float x = PA_X, cy = 1038.0f;
  kbd(&x, cy, "aj_arrow-left", "aj_arrow-right", NULL, qIdx == 1 ? i18n("Mudar g\xc3\xaanero") : i18n("Ajustar"), a);
  kbd(&x, cy, "aj_arrow-up", "aj_arrow-down", NULL, i18n("Navegar"), a);
  kbd(&x, cy, NULL, NULL, "OK", i18n("Selecionar"), a);
  kbd(&x, cy, "aj_corner-up-left", NULL, NULL, i18n("Voltar"), a);   // controle de TV nao tem Esc
}

// "Suas respostas" do resultado (d19): vidro a direita, 495 de largura.
static void qResumo(float a) {
  GfxRect p = { 1920.0f - 85.0f - 495.0f, 185.0f, 495.0f, 64.0f + 27.0f + 3.0f * 52.0f };
  if (ajustes_vidro()) gfx_vidro_painel(p, 32.0f / p.h, 0.55f, a);
  cor(p, 32.0f / p.h, NV_C_GLASS_ISLAND, a);
  gfx_anel(p, 32.0f / p.h, 1.0f, 1, 1, 1, 0.10f * a);
  float x = p.x + 36.0f, y = p.y + 32.0f + 13.0f;
  gfx_icone((GfxRect){ x, y - 11.0f, 22.0f, 22.0f }, "aj_sparkle", GFX_HEXBYTE_F(0xF3), GFX_HEXBYTE_F(0xF2), GFX_HEXBYTE_F(0xEF), a);
  linha(TXT_PA_KICK, i18n("Suas respostas"), x + 32.0f, y, 0xF3F2EFFFu, a);
  const char *nomes[3] = { i18n("Dura\xc3\xa7\xc3\xa3o"), i18n("G\xc3\xaanero"), i18n("\xc3\x89poca") };
  int f0[3]; memcpy(f0, qFeito, sizeof f0);
  int d0 = qDur, a0 = qAno; char g0[64]; snprintf(g0, sizeof g0, "%s", qGen);
  memcpy(qFeito, qCrit, sizeof qFeito); qDur = qCritDur; qAno = qCritAno; snprintf(qGen, sizeof qGen, "%s", qCritGen);
  for (int k = 0; k < 3; k++) {
    float cy = y + 52.0f * (k + 1);
    char v[80]; qRotulo(k, v, sizeof v);
    linha(TXT_PA_RAZ, nomes[k], x, cy, 0xC0CCDFFFu, a);
    float w = fminf(textoW(TXT_PA_RAZF, v), 300.0f);
    linhaCorta(TXT_PA_RAZF, v, p.x + p.w - 36.0f - w, cy, 300.0f, 0xFFFFFFFFu, a);
  }
  memcpy(qFeito, f0, sizeof f0); qDur = d0; qAno = a0; snprintf(qGen, sizeof qGen, "%s", g0);
}

// O miolo de uma pagina do inicio (destaque ou ponte, acoes e fileira).
static void pagina(const CatItem *c, int idx, float a, float dy, int voo) {
  if (lista.modo == M_MIX) { mixTela(c, idx, a, dy, voo == 1); return; }
  if (lista.modo == M_CONEX) {
    ponte(a, voo == 2);
    acoes(c, idx, 545.0f + dy, PA_DIR, a);
    char t[200];
    const CatItem *o = itemDe(lista.pai, NULL);
    snprintf(t, sizeof t, i18n("Conex\xc3\xb5\x65s com %s"), o ? o->titulo : "");
    fileira(t, 630.0f + dy, a, voo == 1);
    return;
  }
  trocaObra(destaque, c, a, dy);
  acoes(c, idx, 518.0f + dy, 0, a);
  char rt[120];
  if (lista.modo == M_PERGUNTAS) {
    snprintf(rt, sizeof rt, lista.n == 1 ? i18n("%d filme combina com suas respostas")
                                         : i18n("%d filmes combinam com suas respostas"), lista.n);
    qResumo(a);
  } else snprintf(rt, sizeof rt, "%s", lista.modo == M_SALVOS ? i18n("Seus salvos") : i18n("Escolhas do Sense"));
  fileira(rt, 625.0f + dy, a, voo == 1);
}

// Poe uma pagina guardada no lugar da atual e devolve a que estava.
static PaPagina paginaPor(const PaPagina *p) {
  PaPagina era = { lista, trilhaX, nPilha };
  lista = p->l; trilhaX = p->tx; nPilha = p->np;
  return era;
}

// Tudo do inicio que nao e fundo. `voo`: 1 = a capa da fileira esta em voo para
// a ficha, 2 = a da origem na ponte.
static void inicioFrente(float a, int voo) {
  int idx; const CatItem *c = atual(&idx);
  float pg = 1.0f, dy = 0.0f;
  // Troca de pagina: a que sai apaga por baixo da que entra. Vindo da ficha ou
  // das perguntas quem funde e a tela inteira.
  if (paginaT0 && paginaT0 != paginaVista) {
    paginaVista = paginaT0;
    pagAnt = visto;
    if (fichaK > 0.01f || quizK > 0.01f) paginaT0 = 0;
  }
  if (paginaT0) {
    float t = anim_clamp((float)(relMs() - paginaT0) / (reduzido() ? 120.0f : 300.0f), 0, 1);
    float e = reduzido() ? t : modal21_bezier(0.2f, 0.78f, 0.2f, 1.0f, t);
    float sai = 1.0f - anim_clamp(t * 300.0f / 130.0f, 0, 1);
    if (reduzido()) sai = 1.0f - t;
    pg = e; dy = reduzido() ? 0 : 10.0f * (1.0f - e);
    if (pagAnt.l.n > 0 && sai > 0.004f) {
      PaPagina era = paginaPor(&pagAnt);
      int i0; const CatItem *c0 = atual(&i0);
      paginaMuda = 1;
      if (c0) pagina(c0, i0, a * sai, 0, 0);
      paginaMuda = 0;
      (void)paginaPor(&era);
    }
    if (t >= 1.0f) paginaT0 = 0;
  }
  menuAbas(a);
  if (!c && lista.modo == M_PERGUNTAS) {
    qResumo(a * pg);
    linha(TXT_PA_H2, i18n("Nenhum filme combina com suas respostas."), PA_X, 646.0f, 0xF3F2EFFFu, a);
    botao(PA_X, 518.0f, "aj_arrow-left", i18n("Rever respostas"), pf(PF_ACAO + 2, area == F_ACAO), a);
    return;
  }
  if (!c) {
    linha(TXT_PA_H2, i18n("Carregando cat\xc3\xa1logo\xe2\x80\xa6"), PA_X, 646.0f, 0xF3F2EFFFu, a);
    return;
  }
  pagina(c, idx, a * pg, dy, voo);
}

// Texto da ficha: y +20 -> y, alfa 0 -> 1, em cascata sobre fichaK. Fechar
// percorre a mesma cascata ao contrario.
static float subir(int i, float *dy) {
  float t = reduzido() ? fichaK : anim_clamp((fichaK - (i < 0 ? 0.55f : 0.38f + 0.04f * i)) / 0.40f, 0, 1);
  *dy = reduzido() ? 0 : 20.0f * (1.0f - t);
  return t;
}

#define FICHA_CAPA ((GfxRect){ 90.0f, 187.0f, 416.0f, 624.0f })
static void fichaFrente(float a, GfxRect cr, float anel) {
  int idx; const CatItem *c = atual(&idx);
  if (!c) return;
  const float *tom = tomV;
  // Historia
  float x = 585.0f, y = 163.0f, dy, al;
  char gen[64], dur[32], meta[200], dir[200];
  generoDe(c, gen, sizeof gen);
  duracaoTxt(minutosDe(c), dur, sizeof dur);
  al = subir(0, &dy);
  gfx_icone((GfxRect){ x, y + 2.0f + dy, 24.0f, 24.0f }, "aj_sparkle", tom[0], tom[1], tom[2], a * al);
  linha(TXT_PA_KICK, i18n(ehFilme(c) ? "Ficha do filme" : "Ficha da s\xc3\xa9rie"), x + 36.0f, y + 14.0f + dy, 0xC4D9FFFFu, a * al);
  size_t nt = strlen(c->titulo);
  TxtEstilo te = nt > 25 ? TXT_PA_TIT49 : nt > 13 ? TXT_PA_TIT74 : TXT_PA_TIT88;
  al = subir(1, &dy);
  linhaCorta(te, c->titulo, x, 257.0f + dy, 1180.0f, 0xF6F8FFFFu, a * al);
  meta[0] = 0;
  if (anoDe(c)) snprintf(meta, sizeof meta, "%d", anoDe(c));
  if (dur[0]) { if (meta[0]) strncat(meta, "    \xc2\xb7    ", sizeof meta - strlen(meta) - 1); strncat(meta, dur, sizeof meta - strlen(meta) - 1); }
  if (gen[0]) { if (meta[0]) strncat(meta, "    \xc2\xb7    ", sizeof meta - strlen(meta) - 1); strncat(meta, gen, sizeof meta - strlen(meta) - 1); }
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
      cor((GfxRect){ r.x - 2, r.y - 2, r.w + 4, r.h + 4 }, 11.0f / 61.0f, NV_C_HOME21_C_0C101BFF, a * al);
      imagem(capaUrl(k), r, 9.0f / 57.0f, a * al, 80.0f);
      nCl++;
    }
    float tx = fx - 15.0f + (nCl - 1) * 42.0f + 57.0f + 23.0f;
    TxtLinha l = txt_linha_corta(TXT_PA_RAZF, fr, 255, 255, 255, 255, 900.0f);
    txt_desenhar_tom(l, tx, ry + 42.0f - 5.0f - l.h, tom[0], tom[1], tom[2], a * al);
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
  // Assistir (pedido do dono, 15/12): abre a pagina do titulo, onde o Play esta.
  bx += botao(bx, 741.0f + dy, "aj_play", i18n("Assistir"), pf(PF_FICHA + 0, vista == V_FICHA && fichaFoco == -1), a * al) + 12.0f;
  bx += botao(bx, 741.0f + dy, nc > 0 || semNada ? "aj_link" : "aj_arrow-left", vc, pf(PF_FICHA + 1, vista == V_FICHA && fichaFoco == 0),
              a * al * (semNada ? 0.45f : 1.0f)) + 12.0f;
  bx += botao(bx, 741.0f + dy, ehSalvo(c) ? "aj_check" : "aj_bookmark",
              ehSalvo(c) ? i18n("Remover dos salvos") : i18n("Salvar"), pf(PF_FICHA + 2, vista == V_FICHA && fichaFoco == 1), a * al) + 12.0f;
  botao(bx, 741.0f + dy, "aj_arrow-left", i18n("Voltar"), pf(PF_FICHA + 3, vista == V_FICHA && fichaFoco == 2), a * al);
  // Caminho
  char cam[600];
  { int base = nPilha > 0 ? pilha[0].modo : lista.modo;
    const char *nb = base == M_SALVOS ? i18n("Seus salvos") : base == M_MIX ? i18n("Mix surpresa")
                   : i18n("Escolhas do Sense");
    snprintf(cam, sizeof cam, "%s \xe2\x80\xba %s", i18n("Explorar"), nb); }
  for (int i = 1; i < nPilha; i++) {
    const CatItem *k = itemDe(pilha[i].ids[pilha[i].pos], NULL);
    if (k) { strncat(cam, " \xe2\x80\xba ", sizeof cam - strlen(cam) - 1); strncat(cam, k->titulo, sizeof cam - strlen(cam) - 1); }
  }
  strncat(cam, " \xe2\x80\xba ", sizeof cam - strlen(cam) - 1);
  strncat(cam, c->titulo, sizeof cam - strlen(cam) - 1);
  linhaCorta(TXT_PA_TRILHA, cam, 90.0f, 960.0f, 1650.0f, 0xC8D3E8FFu, a * al);
  // A capa em voo passa por cima dos textos que ainda entram.
  float cap = reduzido() ? fichaK : 1.0f;   // sem voo a capa so funde
  anelCapa(cr, anim_mistura(19.0f, 22.0f, fichaK), anel, a * cap);
  gfx_sombra_caixa(cr, 22.0f, 0, 30.0f, 70.0f, corMix(0u, NV_C_HOME21_C_000000AA, fichaK));
  imagem(capaUrl(c), cr, anim_mistura(19.0f, 22.0f, fichaK) / cr.w, a * cap, 440.0f);
}

void paraagora_desenhar(Uint32 agora) {
  (void)agora;
  if (!ativo) return;
  // Entrada direta (pagina do titulo, primeira abertura): sem quadro anterior.
  if (vista == V_FICHA) fichaPag = (PaPagina){ lista, trilhaX, nPilha };
  float k = fichaK, q = quizK, m = fmaxf(k, q);
  float sai = reduzido() ? 1.0f - m : 1.0f - anim_clamp(m / 0.45f, 0, 1);
  float qa = reduzido() ? q : anim_clamp((q - 0.35f) / 0.65f, 0, 1);
  const CatItem *c = vista == V_QUIZ ? itemDe(focoId, NULL) : atual(NULL);
  float conex = vista == V_FICHA ? visto.l.n && visto.l.modo == M_CONEX : lista.modo == M_CONEX;
  // Parado no inicio, a arte inteira e a sombra opaca de baixo escondem o fundo liso.
  int coberto = m <= 0.0f && c && !conex && arteCena.u >= 1.0f && arteCena.url[0] && tex_obter_larg(arteCena.url, 1920.0f);
  if (!coberto) cor((GfxRect){ 0, 0, 1920.0f, 1080.0f }, 0, NV_C_HOME21_C_080B12, 1.0f);
  if (q < 1.0f) {
    if (c) cena(c, anim_mistura(867.0f, 1080.0f, k), anim_mistura(conex ? 0.28f : 1.0f, 0.84f, k));
  }
  if (q > 0.0f) qFundo(qExemplo(), q);
  sombras(k, q);
  // De onde a capa da ficha sai: a fileira/grade, ou a origem da ponte.
  int voo = 0; GfxRect cr = FICHA_CAPA; float anel = 0;
  if (k > 0.0f && k < 1.0f && !reduzido() && fichaPag.l.n) {
    const PaPagina *p = vista == V_FICHA ? &visto : NULL;
    const PaNivel *l = p ? &p->l : &lista;
    const char *id = fichaPag.l.ids[fichaPag.l.pos];
    GfxRect de = cr;
    if (l->n && !strcmp(l->ids[l->pos], id)) { voo = 1; de = capaRectEm(l, p ? p->tx : trilhaX, l->pos); }
    else if (l->modo == M_CONEX && !strcmp(l->pai, id)) { voo = 2; de = PONTE_ORIGEM; }
    cr = (GfxRect){ anim_mistura(de.x, cr.x, k), anim_mistura(de.y, cr.y, k), anim_mistura(de.w, cr.w, k), anim_mistura(de.h, cr.h, k) };
    if (voo == 1) anel = 1.0f - anim_clamp(k * 3.0f, 0, 1);
  }
  if (sai > 0.0f) {
    if (vista == V_INICIO || !visto.l.n) inicioFrente(sai, voo);
    else {
      PaPagina era = paginaPor(&visto);
      inicioFrente(sai, voo);
      (void)paginaPor(&era);
    }
  }
  if (vista == V_INICIO) visto = (PaPagina){ lista, trilhaX, nPilha };
  if (qa < 1.0f) {
    marca(1.0f - qa);
    rodape(vista == V_INICIO && area == F_CAPA && atual(NULL) ? i18n("Ver ficha") : i18n("Selecionar"), 1.0f - qa);
  }
  if (k > 0.0f && fichaPag.l.n) {
    PaPagina era = paginaPor(&fichaPag);
    fichaFrente(1.0f, cr, anel);
    (void)paginaPor(&era);
  }
  if (qa > 0.0f) quizFrente(qa);
}
