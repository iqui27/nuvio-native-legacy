#include "imdbnota.h"
// Home nativa compatível com a interface moderna do Nuvio 1.0.1 legacy:
// hero no topo, rail fixa à esquerda e fileiras horizontais de posters. A
// infraestrutura nativa cuida de cache assíncrono, foco e transições.
#include "home.h"
#include "sensefileira.h"
#include "homeluz.h"
#include "fluxo00_ui.h"
#include "homeassistiu.h"
#include "buscanorm.h"
#include "menu.h"
#include "modal21.h"
#include "modal21_topo.h"
#include "memlog.h"
#include "perfis.h"
#include "botoes.h"
#include "cwretido.h"
#include "focoprof.h"
#include "posterprov.h"
#include "corviva.h"
#include "veuhero.h"
// NV_LEVE (tools/tizen.sh --leve): build de diagnostico sem a animacao do
// cartaz em foco, um dos suspeitos do travamento de #72.
#ifdef NV_LEVE
#  define NV_SEM_GIF 1
#else
#  define NV_SEM_GIF 0
#endif
#include "trakt.h"
#include "simkl.h"
#include "idioma.h"
#include "idiomacod.h"
#include "catordem.h"
#include "homeestado.h"
#include "homevazio.h"
#include "cachearte.h"
#include "fileiras.h"
#include "farol.h"       // fileiras do Farol: ponto de luz, motivo (45)
#include "faroldica.h"   // cartao de dica P2 como coluna 0 da fileira Farol (48)
#include "sensecard.h"   // a frente e o verso do card do Sense
#include "sensefio.h"    // o fio de luz: por que este titulo
#include "sensepag.h"    // Este ou aquele, A semana, A noite e Sua Home
#include "usofil.h"      // o uso da Home, so nesta TV
extern __attribute__((weak)) int  sensepag_abrir(int qual);
extern __attribute__((weak)) int  sensepag_pediu(FarolDica *alvo, int *tocar);
extern __attribute__((weak)) void usofil_abriu(const char *chave, const char *imdb);
extern __attribute__((weak)) void usofil_parou(int cena, float seg);
extern __attribute__((weak)) void usofil_na_home(void);
extern __attribute__((weak)) void usofil_passo(void);
extern __attribute__((weak)) void  sensefio_mostrar(const FarolFio *f, const char *frase, const CatItem *ci);
extern __attribute__((weak)) void  sensefio_apagar(void);
extern __attribute__((weak)) int   sensefio_aceso(void);
extern __attribute__((weak)) float sensefio_op(void);
extern __attribute__((weak)) void  sensefio_passo(float dt);
extern __attribute__((weak)) void  sensefio_desenhar(GfxRect alvo, float queda);
extern __attribute__((weak)) float sensefio_chegou(void);
extern __attribute__((weak)) int   farolfio_de(int perfil, const CatItem *ci, FarolFio *out);
// Weak: os testes que ligam so a Home seguem com o cartao de faroldica.c e o OK direto.
extern __attribute__((weak)) float sensecard_largura(float w, float h);
extern __attribute__((weak)) void sensecard_frente(const FarolDica *d, const SenseCardFil *f, GfxRect r, float raio, float foco, float abre, float alpha);
extern __attribute__((weak)) void sensecard_segurando(float p);
extern __attribute__((weak)) void sensecard_contorno(GfxRect r, float raio, float alpha);
extern __attribute__((weak)) void sensecard_marca(GfxRect r, float alpha);
extern __attribute__((weak)) void sensecard_abrir(const FarolDica *d, const SenseCardFil *f, GfxRect origem, float raio);
extern __attribute__((weak)) int  sensecard_aberta(void);
extern __attribute__((weak)) SenseCardAcao sensecard_pediu(char *chave, size_t cap);
extern __attribute__((weak)) int  farol_motivos(const char *chaveFil, FarolMotivoConta *out, int max);
extern __attribute__((weak)) int  farol_trocar_titulos(const char *chaveFil);
extern __attribute__((weak)) int  faroldica_adiar(void);
extern __attribute__((weak)) int  faroldica_item(const FarolDica *d);
extern __attribute__((weak)) void faroldica_salvar_alternar(const FarolDica *d);
#include "farolsinal.h"  // farolsinal_origem: o Play mede a recomendacao
#include "sensesofa.h"
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern int sensesofa_ativo(void) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak sensesofa_ativo
#endif
extern __attribute__((weak)) int cf_precisa_migrar(void);
extern __attribute__((weak)) int cf_migrar_legado(int temKitDisco);
extern __attribute__((weak)) void farol_registrar_vista(const char *chaveFil);
extern __attribute__((weak)) void farol_registrar_aberta(const char *chaveFil, int coluna, const CatItem *ci);
extern __attribute__((weak)) void farolsinal_uso_limpar_alvo(const CatItem *ci);
#include "curadoria.h"
#include "hero_acoes.h"
#include "progresso.h"
// Os testes isolados da Home nao ligam a ilha nem a biblioteca.
extern __attribute__((weak)) int ilhasalvar_perguntar(const CatItem *, int);
extern __attribute__((weak)) void ilhasalvar_executar(const CatItem *, int);
extern __attribute__((weak)) void biblioteca_alternar_lista(int);
#include "continuar.h"
#include "trava.h"
#include "travaui.h"
#include "proximo.h"
#include "vertudo.h"
#include "ctxmenu.h"
#include "marco.h"
#include "titulotempo.h"
static TituloTempo heroTempo;
static void heroTempoInicio(int indice) {
  const CatItem *c = cat_item(indice);
  if (c && strcmp(heroTempo.id, c->imdb)) titulo_tempo_inicio(&heroTempo, "hero", c);
}
#define NV_TXT_TELA   // NV_TELA_W/H = tela virtual da escala de texto (escala.h)
#include "escala.h"
#include "gfx.h"
#include "text.h"
#include "sinopse.h"
#include "tex_cache.h"
#include "focus.h"
#include "anim.h"
#include "focovivo.h"
#include "padrao_nuvio.h"
#include "detail_troca.inc"
#include "pressdip.h"
#include "revela.h"
#include "layout.h"
#include "telefoneui.h"
#include "ajustes.h"
#include "farolilha.h"
#include "cwordem.h"
#include "vaitocar.h"
#include "plrui.h"
#include "catalogo.h"
#include "artehero.h"
#include "logotitulo.h"
#include "colecoes.h"
#include "homefil.h"
#include "colfileiras.h"
#include "addons.h"   /* addons_nome_por_id: o addon de um grupo de colecoes */
#include "gif.h"
#include "gifcolecao.h"
#include "badges.h"
#include "selospacote.h"
#include "svdesenho.h"
#include "amigostitulo.h"
#include "extras.h"
#include "diretor.h"
#include "descoberta.h"
#include "dados.h"
#include "tendencia.h"
#include <stdatomic.h>
#include <strings.h>
// Os veus da base de cada forma de card (gfx_veu_base): a fracao da altura que
// o degrade cobre e o alfa na base. Nomeados porque o laco da fileira os poe
// DENTRO da arte (veusDoCard) e quem desenha a legenda tem de pedir o mesmo.
#define NV_EDITORIAL_VEU_F 0.62f
#define NV_EDITORIAL_VEU_A 0.90f
#define NV_ABERTA_VEU_F    0.55f
#define NV_ABERTA_VEU_A    0.72f
// Declarado a mao em vez de incluir detail.h: aquele header inclui ESTE (por
// causa do HomeItem), e o ciclo so nao explode por causa das guardas. Uma
// funcao de uma linha nao vale amarrar os dois arquivos.
float detail_progresso(void);
int detail_aberto(void);
int player_aberto(void);
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>
#include <time.h>
#include "trailer.h"
#include "trailercinema.h"
#if defined(NV_TPK) && !defined(__EMSCRIPTEN__)
#include "video.h"   /* cartaoVideoRect: tamanho do quadro para o LetterBox no cartao */
#define NV_TPK_VIDEO_FURO 1
#endif
int video_registro_negado(void); /* video.h: motivo do trailer bloqueado */
#include "trailerimdb.h"
#include "trailerapple.h"
#include "trailerfonte.h"
#include "traileryt.h"
#include "ponteiro.h"
#include "menu.h"
static void navigationTarget(float,float,float,float,PonteiroFn,PonteiroFn,int,int);
static int navigationMove(SDL_Keycode);
#define ponteiro_alvo navigationTarget
#include "amigosfil.h"
#include "socialvis.h"
#include "anos.h"
#include "detail.h"   /* partirMeta: o `meta` do catalogo e "ANO  ·  DURACAO" */
#include "homem6.h"
// Do topo do cabecalho da fileira ao topo dos cartoes. O M6 (Fluxo 01, hero
// fixo) mede 34 de titulo + 20 de respiro (Tetvd: cabecalho em 560, cartoes
// em 614); os outros layouts seguem com o de sempre.
#define HOME_CAB_H (m6_ativo() ? M6_CARTAO_DY : NV_LEGACY_ROW_HEAD_H)
static GfxRect fioAncora;
static GfxRect m6Camada(GfxRect r);

#define MAX_ARTE   64
// Era 32 para as 16 fileiras (CAT_FIL_MAX) do web neste runtime, mais o que a
// home acrescenta por conta propria (grupos de colecao, social, retomada). Com
// CAT_FIL_MAX em 40 (o HOME_MAX_ROWS_DEFAULT do web) o dobro seria 80, mas os
// acrescimos nao crescem junto: 64 sobra para 40 + colecoes + social + retomada.
// Custo: as tabelas por fileira aqui somam ~200 KB estaticos (Fileira pesa
// 1,3 KB); nada disto mora na pilha.
// ANDROID: CAT_FIL_MAX e 224 la (fileiras ilimitadas, 2.0.4); a folga de 24
// e a mesma ideia. ~250 x 1,3 KB x 3 vetores de Fileira = ~1 MB de BSS.
#ifdef NV_ANDROID
#define MAX_FIL    (CAT_FIL_MAX + 24)
#else
#define MAX_FIL    64
#endif
_Static_assert(MAX_FIL >= CAT_FIL_MAX + 16, "a home precisa de folga sobre o teto do catalogo");
// 41: 40 cartazes (teto nativo de "Continuar assistindo", CONT_MAX) mais a
// coluna do card "Ver tudo", que ocupa a posicao seguinte a ultima arte. Com
// menos que isso, animFoco[r][n] escrevia fora do vetor — o card nunca
// acendia ao receber foco e a memoria do vizinho era corrompida em silencio.
#define MAX_CARDS 41
// Mesmo valor que CONT_MAX (CWO_FILEIRA_MAX, issue #205).
#define CW_TETO CWO_FILEIRA_MAX
_Static_assert(DESC_ITENS_POR_FILEIRA <= MAX_CARDS - 1, "itens por fileira + Ver tudo cabem em MAX_CARDS");
// A faixa editorial precisa de uma terceira alternativa para não terminar
// visualmente depois de apenas dois cards. Quando o catálogo que virou
// destaque entrega menos que isso, completamos com títulos já publicados no
// catálogo seguinte — sem inventar item, arte ou metadado.
#define DESTAQUE_OPCOES 3

typedef struct {
  char titulo[96];
  TipoFileira tipo;
  int n;
  // Primeiro item DESTA fileira no catalogo. Antes o desenho fazia `r * 8 + c`,
  // ou seja, cada fileira era uma janela fixa de 8 no vetor plano — o que so
  // funcionava porque as fileiras eram quatro e cravadas. Com as fileiras
  // vindo dos catalogos dos addons cada uma tem tamanho proprio.
  int ini;
  // O card "Ver tudo" ocupa a coluna `n` (a seguinte a ultima arte). Guardado
  // por fileira porque so as que vieram de catalogo de addon o tem.
  int verTudo;
  char base[NV_ADDON_URL_MAX], catId[96];   // a de CatFileira (addonurl.h)
  // Tipo do CATALOGO. O `tipo` acima e a forma do card (retrato/deitado),
  // que e outra coisa — nao da para deduzir um do outro. 16 preserva tipos
  // personalizados para o "Ver tudo" pedir o catalogo certo.
  char catTipo[16];
  // Chave do catalogo desta fileira. Existe para o foco sobreviver a uma
  // republicacao: a descoberta agora publica a cada fileira que chega da rede,
  // e reencontrar por INDICE nao serve — uma fileira nova pode entrar no meio,
  // porque a ordem sai de art/fileiras.txt.
  char chave[192];
  int folders[MAX_CARDS];
  int stackN;
  // M6 (hSVrI): o grupo do ranking empilhado que o OK abriu, como 1 + a
  // posicao do primeiro titulo dele na pilha; 0 = a fileira inteira.
  int grupoAberto;
  // Normalmente os itens de uma fileira são contíguos em `cat[]` e `ini` basta.
  // A faixa de destaque pode ganhar uma alternativa de outro catálogo quando a
  // fonte original tem só dois itens; neste caso guardamos os índices reais,
  // preservando identidade, arte e navegação do título.
  int itens[MAX_CARDS];
  int usaItens;
  int vistosOcultos;   // chip somente quando o filtro removeu cartoes
  // Fator de TAMANHO desta fileira, escolhido em Ajustes (fileiras.c). Fica no
  // Fileira e nao numa consulta por chave dentro do desenho: larguraDe/alturaDe
  // sao chamadas varias vezes por fileira por QUADRO, e cada consulta por chave
  // custa um mutex e uma varredura de 64 strings. 0 = nunca preenchido, lido
  // como 1.0 — e o caso da tabela de reserva abaixo e das fileiras montadas com
  // `Fileira v={0}`.
  float escala;
  float escalaTam;
  // O fator que a FORMA trouxe para dentro de `escala` (fil_tipo_fator): 1 em
  // tudo, 1,25/1,5 nos Destaques 4:3 maiores. Guardado a parte porque so ele
  // tem teto por layout (limita43) — o Tamanho de sempre nao muda de medida.
  float fator;
  // FORMA DO CARTAO numa fileira de colecao (COL_FORMA_*, colecoes.h): a do
  // grupo na conta (tileShape), ou a que a pessoa escolheu por cima. So vale
  // com tipo == FILEIRA_CATALOGOS; o tipo continua sendo o que diz "isto e um
  // grupo de atalhos" para o resto da home.
  int forma;
  // A FORMA DE AUTOMATICO, guardada antes de a escolha da pessoa valer
  // (sincronizarFileiras). Guardada para o menu de estilo poder mostrar a
  // forma que "Automatico" daria, mesmo com outra escolhida.
  TipoFileira tipoAuto;
  int formaAuto;
  // O ESTILO ESCOLHIDO de uma fileira de colecao, ja traduzido (tipoDaEscolha):
  // a pasta e desenhada no card DO ESTILO — a mesma medida do catalogo, so
  // que com a capa da colecao. FILEIRA_CATALOGOS e o Automatico: vale a forma
  // que a conta deu a pasta (`forma`).
  TipoFileira estiloCol;
  // Cartao de dica do Farol (P2, issue 48) como coluna 0 da primeira fileira
  // do Farol: temDica=1 desloca os cartazes para 1..n-1; dicaFocavel=0 exclui
  // a coluna 0 da ordem de foco (acao == FP_ACAO_NADA).
  int temDica;
  int dicaFocavel;
  // M6 (hSVrI): a pilha inteira do ranking, guardada quando o OK abre um grupo
  // (m6AbrirGrupo) para o Back devolve-la (m6FecharGrupo).
  int pilhaItens[MAX_CARDS];
  int pilhaN, pilhaStackN, pilhaUsaItens;
} Fileira;

// Cache local da dica ativa (issue 48): invalida por geracao, dia ou mudanca
// no catalogo, pois os metadados do alvo podem mudar sua elegibilidade.
static FarolDica dicaCache;
static unsigned  dicaCacheGer = ~0u;
static unsigned  dicaCacheItensRev = ~0u;
static int       dicaCacheDia = -1;
static unsigned  dicaCenaGer  = ~0u;
static int       dicaSalva;
static int       homeOculta, heroOcultoAntes;
static Uint32    backDesde;
static int       backPressionando, backLongDisparado, backConsumirSoltura;

static int sofaAtivoNaHome(void) {
  return sensesofa_ativo && sensesofa_ativo();
}

static void dicaSincronizarCache(void) {
  unsigned g = faroldica_geracao();
  unsigned itensRev = cat_revisao_conteudo();
  int dia = faroldica_dia_atual();
  if (g == dicaCacheGer && dia == dicaCacheDia && itensRev == dicaCacheItensRev) return;
  if (g != dicaCacheGer || dia != dicaCacheDia) dicaSalva = 0;
  if (!faroldica_atual(&dicaCache)) memset(&dicaCache, 0, sizeof dicaCache);
  dicaCacheGer = g;
  dicaCacheItensRev = itensRev;
  dicaCacheDia = dia;
}

static int fileiraItemIndice(const Fileira *f, int coluna);
static const char *arte_por_identidade(int indice, int deitado);
// O que o card mostra da propria fileira: cartazes, contagem e os motivos. So os
// cartazes sao lidos por quadro, e so no card sem titulo.
static void dicaCapas(const Fileira *f, SenseCardFil *s) {
  int n = 0;
  for (int c = 1; c < f->n && n < 4; c++) {
    const char *u = arte_por_identidade(fileiraItemIndice(f, c), 0);
    if (!u || !u[0]) continue;
    if (strcmp(s->capa[n], u)) snprintf(s->capa[n], sizeof s->capa[0], "%s", u);
    n++;
  }
  n = 0;
  for (int c = 1; c < f->n && n < SC_CENAS; c++) {
    const char *u = arte_por_identidade(fileiraItemIndice(f, c), 1);
    if (!u || !u[0]) continue;
    if (strcmp(s->cena[n], u)) snprintf(s->cena[n], sizeof s->cena[0], "%s", u);
    n++;
  }
}
static SenseCardFil dicaFil;
static float expDe(int r, int c);
static Fileira fileiras[MAX_FIL];
static void dicaPrincipal(void);
static int  dicaVerso(void);
static float okHold;
static void dicaDesenhar(const Fileira *f, GfxRect r, float raio, float foco) {
  if (!sensecard_frente) { faroldica_desenhar(&dicaCache, r, raio, foco, gfx_opacidade_grupo, ajustes_animacoes_reduzidas(), dicaSalva); return; }
  if (sensecard_aberta && sensecard_aberta()) return;   // ele saiu do lugar (sensecard.c)
  if (!dicaCache.alvo[0]) dicaCapas(f, &dicaFil);
  if (sensecard_segurando) sensecard_segurando(foco > 0.5f ? anim_clamp((okHold * (float)NV_HOLD_MS - 150.0f) / ((float)NV_HOLD_MS - 150.0f), 0.0f, 1.0f) : 0.0f);
  sensecard_frente(&dicaCache, &dicaFil, r, raio, foco, expDe((int)(f - fileiras), 0), 1.0f);
}
// Quanto o card do Sense aberto empurra os vizinhos (a largura dele em foco e `w` x `h`).
static float dicaEmpurra(int r, float w, float h) {
  if (!sensecard_largura || !fileiras[r].temDica) return 0.0f;
  return (sensecard_largura(w, h) - w) * expDe(r, 0);
}
static int fileiraElegivelDica(const Fileira *f) {
  return f && farol_fileira(f->chave) && f->n > 0 &&
         f->tipo != FILEIRA_HEROI && !f->stackN;
}

static int fileiraColMin(const Fileira *f) {
  return (f && f->temDica && !f->dicaFocavel && f->n > 1) ? 1 : 0;
}

static int fileiraNoDica(const Fileira *f, int coluna) {
  return f && f->temDica && coluna == 0;
}

// M6: abre o grupo do ranking empilhado que comeca em `ini` (0, 3, 6, 9): a
// fileira passa a ter so os titulos dele, numerados, e o See all. Os itens ja
// sao os indices do catalogo (sincronizarFileiras, #366), entao o ranking de
// cada um continua o dele.
static void m6AbrirGrupo(Fileira *s, int ini) {
  int n = s->stackN;
  if (ini < 0 || ini >= n) ini = 0;
  memcpy(s->pilhaItens, s->itens, sizeof s->pilhaItens);
  s->pilhaN = s->n; s->pilhaStackN = n; s->pilhaUsaItens = s->usaItens;
  int k = n - ini < 3 ? n - ini : 3;
  for (int c = 0; c < k; c++) s->itens[c] = s->pilhaUsaItens ? s->pilhaItens[ini + c] : s->ini + ini + c;
  s->usaItens = 1;
  s->n = k; s->stackN = 0; s->verTudo = 1;
  s->grupoAberto = ini + 1;
}

// O Back com um grupo aberto devolve a pilha inteira, com o foco no cartao do
// grupo que estava aberto. Devolve a coluna dele, ou -1 se nao havia grupo.
static int m6FecharGrupo(Fileira *s) {
  if (!s || s->grupoAberto <= 0 || s->pilhaStackN <= 0) return -1;
  int col = (s->grupoAberto - 1) / 3;
  memcpy(s->itens, s->pilhaItens, sizeof s->itens);
  s->usaItens = s->pilhaUsaItens;
  s->stackN = s->pilhaStackN; s->n = s->pilhaN;
  s->verTudo = 0; s->grupoAberto = 0; s->pilhaStackN = 0;
  if (col >= s->n) col = s->n > 0 ? s->n - 1 : 0;
  return col;
}

static int fileiraItemIndice(const Fileira *f, int coluna) {
  if (!f || coluna < 0 || coluna >= (f->stackN ? f->stackN : f->n)) return -1;
  if (f->temDica) {
    if (coluna == 0) return -1;
    coluna--;
  }
  // A FILEIRA DE AMIGOS (amigosfil.h): as colunas sao ROSTOS, e nao itens do
  // catalogo. O item dela e o cartao em foco (ou o titulo mais novo do rosto),
  // que e o que o destaque e a memoria de posicao precisam.
  if (f->tipo == FILEIRA_SOCIAL) return amigosfil_indice_cat(coluna);
  return f->usaItens ? f->itens[coluna] : f->ini + coluna;
}

// #366: somente a descoberta muda. O catalogo, as listas e o historico
// continuam inteiros; os indices visiveis conservam a ordem do provedor.
static int filmeVistoOculto(const CatItem *item) {
  return ajustes_ocultar_filmes_vistos() && item &&
         !strcmp(item->tipo, "movie") && cat_visto(item);
}
// #507: the Library row. The saved titles of the Library's source, in catalog
// order, one card per title; drawn like any other poster row.
static void montarBiblioteca(Fileira *f) {
  int teto = ajustes_itens_fileira(), fonte = ajustes_fonte_biblioteca();
  int ordem = fil_ordem("library"), ocultar = ov_ativa("library"), disponivel = 0;
  if (teto > DESC_ITENS_POR_FILEIRA) teto = DESC_ITENS_POR_FILEIRA;
  if (teto > MAX_CARDS) teto = MAX_CARDS;
  memset(f, 0, sizeof *f);
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *it = cat_item(i);
    int c = 0, pos;
    if (!it || !it->naLista || !(it->listaFontes & (1u << fonte))) continue;
    disponivel = 1;
    if (ocultar && cat_visto(it)) continue;
    // cat_item pode dar NULL no meio de uma troca do catalogo (n = 0 por um instante).
    for (; c < f->n; c++) {
      const CatItem *o = cat_item(f->itens[c]);
      if (o && !strcmp(o->imdb, it->imdb)) break;
    }
    if (c < f->n) continue;
    pos = f->n;
    if (ordem == FIL_ORD_AZ || ordem == FIL_ORD_ANO) {
      char titulo[sizeof it->titulo];
      int ano = nv_ano_meta(it->meta);
      if (ordem == FIL_ORD_AZ) busca_normalizar(it->titulo, titulo, sizeof titulo);
      for (pos = 0; pos < f->n; pos++) {
        const CatItem *outro = cat_item(f->itens[pos]);
        if (!outro) continue;   // cat_item pode dar NULL no meio de uma troca do catalogo
        if (ordem == FIL_ORD_AZ) {
          char outroTitulo[sizeof outro->titulo];
          busca_normalizar(outro->titulo, outroTitulo, sizeof outroTitulo);
          if (strcmp(outroTitulo, titulo) > 0) break;
        } else if (nv_ano_meta(outro->meta) < ano) break;
      }
    }
    if (pos >= teto) continue;
    if (f->n < teto) f->n++;
    memmove(&f->itens[pos + 1], &f->itens[pos], (size_t)(f->n - pos - 1) * sizeof f->itens[0]);
    f->itens[pos] = i;
  }
  f->usaItens = 1;
  f->tipo = FILEIRA_NORMAL;
  // "Ver tudo" no fim (#672): itens alem do teto da fileira nao apareceriam.
  // O card nao chama vertudo_abrir (que pede um catalogo de addon); abre a
  // Biblioteca inteira — veja o ramo noVerTudo no KEYUP.
  f->verTudo = disponivel;
  f->catTipo[0] = 'x';   // catTipo vazio casaria com um tipo de canal
  snprintf(f->titulo, sizeof f->titulo, "%s", i18n("Biblioteca"));
  snprintf(f->chave, sizeof f->chave, "library");
}
static void filtrarFilmesVistos(Fileira *f, const CatFileira *cf) {
  if (!f || !cf || !ajustes_ocultar_filmes_vistos() ||
      !cf->base[0] || !cf->catId[0]) return;
  int teto = f->n, visiveis = 0;
  for (int c = 0; c < cf->n && visiveis < teto && visiveis < MAX_CARDS; c++) {
    int indice = cf->ini + c;
    const CatItem *item = cat_item(indice);
    if (item && !filmeVistoOculto(item)) f->itens[visiveis++] = indice;
  }
  f->usaItens = 1;
  f->n = visiveis;
  if (!visiveis) f->verTudo = 0;
}

static int fileiraRanking(const Fileira *f, int coluna) {
  int idx = fileiraItemIndice(f, coluna);
  const CatItem *it = idx >= 0 ? cat_item(idx) : NULL;
  return it && it->ranking > 0 ? it->ranking : idx - f->ini + 1;
}

static char bd[MAX_ARTE][512];    int nBd = 0;    // backdrops 16:9
static char pst[MAX_ARTE][512];   int nPst = 0;   // posters 2:3

// RESERVA, e so isso: e o que a home mostra enquanto a rede nao respondeu, ou
// quando nao respondeu nenhuma. As fileiras de verdade vem de cat_fileira(),
// montadas em descoberta.c a partir dos catalogos que os addons declaram.
// SEM "Continuar assistindo" AQUI, e a ausencia e o conserto.
//
// Esta tabela e a reserva mostrada enquanto a rede nao respondeu, e ela aponta
// para as primeiras posicoes do catalogo DO PACOTE. Chamar essas posicoes de
// "Continuar assistindo" dizia ao usuario que aqueles eram OS TITULOS DELE pela
// metade — quando sao os quarenta titulos de demonstracao de quem empacotou. No
// primeiro arranque, antes de a conta responder, a home abria com o "continue
// assistindo" de um estranho. E o issue #19.
//
// As outras tres continuam: "Popular" e "Em alta" sao uma vitrine e nao afirmam
// pertencer a ninguem. A fileira de continuar so nasce de progresso de verdade
// — progresso.c, a conta ou o Trakt — em montarContinuar (descoberta.c).
static Fileira fileiras[MAX_FIL] = {
  { "Popular - Filme",      FILEIRA_NORMAL,   8, 0  },
  { "Popular - S\xc3\xa9rie", FILEIRA_NORMAL, 8, 8  },
  { "Em alta",              FILEIRA_NORMAL,   8, 16 },
};
static int nFileiras = 3;
static int retomarIndice = -1;
static char retomarId[64];
static unsigned retomarRev, retomarAplicada;
static int pedidoSocial;
static int pedidoPessoaSocial;
static CatItem pessoaSocial;
int home_pediu_pessoa_social(CatItem *saida) {
  if (!pedidoPessoaSocial) return 0;
  pedidoPessoaSocial=0; if(saida)*saida=pessoaSocial; return 1;
}
int home_pediu_social(void) { int v=pedidoSocial;pedidoSocial=0;return v; }

// Guide request retained for the navigation API. Addon catalog cards use
// the normal detail and See all paths; Guide remains its own screen.
static int pedidoGuia;
static char guiaId[80];
static int fileiraEhCanal(const Fileira *f) {
  static const char *tipos[] = { "channel", "tv", "channels", "live", "iptv" };
  int i;
  if (!f) return 0;
  for (i = 0; i < (int)(sizeof tipos / sizeof tipos[0]); i++)
    if (!strcmp(f->catTipo, tipos[i])) return 1;
  return 0;
}
int home_pediu_guia(char *id, int tam) {
  if (!pedidoGuia) return 0;
  pedidoGuia = 0;
  if (id && tam > 0) { snprintf(id, (size_t)tam, "%s", guiaId); guiaId[0] = 0; }
  return 1;
}
// "Ver tudo" da fileira da Biblioteca (#672): pede a tela inteira.
static int pedidoBiblioteca;
int home_pediu_biblioteca(void) { int v = pedidoBiblioteca; pedidoBiblioteca = 0; return v; }

// Classifica somente os nomes públicos do catálogo. Nunca inspeciona a URL
// (que pode conter tokens) nem inventa premiações ou disponibilidade.
static int contemNome(const char *nome, const char *termo) {
  size_t n = strlen(termo);
  for (; nome && *nome; nome++) {
    size_t i;
    for (i = 0; i < n && nome[i] &&
         tolower((unsigned char)nome[i]) == (unsigned char)termo[i]; i++) {}
    if (i == n) return 1;
  }
  return 0;
}
static TipoFileira perfilCatalogo(const char *nome) {
  static const char *premios[] = {"oscar", "academy", "award", "premia", "cannes", "golden globe"};
  static const char *servicos[] = {"netflix", "disney", "prime video", "amazon", "apple tv", "hbo", "max -", "paramount", "globoplay", "mubi", "crunchyroll"};
  // Top 100 / Top 10 viram a pilha com ranking. Detecta pelo titulo que o
  // catalogo trouxe (ex: "Top 100 · Movies"), nao pelo id — o id e do addon e
  // pode ser qualquer coisa.
  if (contemNome(nome, "top 100") || contemNome(nome, "top100") ||
      contemNome(nome, "top 10") || contemNome(nome, "top10"))
    return FILEIRA_TOP10;
  // SAGA / FILMOGRAFIA / CRONOLOGIA: a ordem e o assunto, e a linha do tempo
  // diz isso sem palavra nenhuma (06/10).
  { static const char *cronologia[] = {"saga", "franquia", "franchise", "filmograf",
                                       "timeline", "cronolog", "linha do tempo"};
    for (size_t i = 0; i < sizeof cronologia / sizeof cronologia[0]; i++)
      if (contemNome(nome, cronologia[i])) return FILEIRA_LINHA_TEMPO; }
  for (size_t i = 0; i < sizeof premios / sizeof premios[0]; i++)
    if (contemNome(nome, premios[i])) return FILEIRA_COLECAO;
  for (size_t i = 0; i < sizeof servicos / sizeof servicos[0]; i++)
    if (contemNome(nome, servicos[i])) return FILEIRA_SERVICO;
  return FILEIRA_NORMAL;
}
static int editorial(TipoFileira t) {
  return t == FILEIRA_DESTAQUE || t == FILEIRA_DESTAQUE_QUADRADO
      || t == FILEIRA_COLECAO || t == FILEIRA_SERVICO
      || t == FILEIRA_SOCIAL;
}


/* Sense rows carry their own provenance. Keep this mark beside the row title,
 * where the person can see source and meaning before opening a card. */
static float desenharSeloSense(float x, float y, float h, float focoA, float maxX) {
  const float a = 0.82f + 0.18f * focoA;
  TxtLinha texto = txt_linha(TXT_HERO_META, i18n("Gerado pelo Sense"), GFX_TOK_BYTES(NV_C_EO_TEXT_88), 255);
  float w = 50.0f + texto.w;
  float cy = y + h * 0.5f;
  if (x + w > maxX) w = 38.0f;
  gfx_cor((GfxRect){x, cy - 17, w, 34}, 17, GFX_TOK_RGB(NV_C_PANEL), a);
  GfxRect marca = {x + 8, cy - 11, 22, 22};
  if (!gfx_sense_fluxo(marca, 11, 0, 5, a))
    gfx_icone(marca, "aj_sparkles", GFX_TOK_RGB(NV_C_SENSE_CYAN), a);
  if (w > 38) txt_desenhar_alpha(texto, x + 36, cy - texto.h * 0.5f, a);
  return x + w + 18.0f;
}


static Foco foco;
static HomeItem itemFoco;      // preenchido durante o desenho, lido pela transicao
static int  temItemFoco = 0;
// O cartao focado de QUALQUER fileira (pilha e pasta inclusas, que nao tem
// itemFoco): onde o menu contextual da fileira (ctxmenu.c) nasce ao lado.
static GfxRect ancoraFoco; static int temAncoraFoco = 0;
static uint64_t itemFocoSessao;
static unsigned itemFocoCatalogo;
static struct {
  int      ativo;
  int      indice;
  int      perfil;
  int      dia;
  int      temporada;
  int      episodio;
  uint64_t sessao;
  unsigned catRev;
  unsigned dicaGer;
  char     id[FAROL_ID_TAM];
  char     imdb[64];
  char     tipo[8];
} farolAlvoPend;
static void farolAlvoLimpar(void) {
  memset(&farolAlvoPend, 0, sizeof farolAlvoPend);
}
static void farolAlvoDefinir(const FarolDica *d, const FarolDicaExec *ex) {
  farolAlvoLimpar();
  if (!d || !ex || !ex->ok || ex->tipo != FD_EXEC_TOCAR) return;
  farolAlvoPend.ativo = 1;
  farolAlvoPend.indice = ex->catIdx;
  farolAlvoPend.perfil = d->perfil;
  farolAlvoPend.dia = d->dia;
  farolAlvoPend.temporada = ex->temporada;
  farolAlvoPend.episodio = ex->episodio;
  farolAlvoPend.sessao = itemFocoSessao;
  farolAlvoPend.catRev = itemFocoCatalogo;
  farolAlvoPend.dicaGer = faroldica_geracao();
  snprintf(farolAlvoPend.id, sizeof farolAlvoPend.id, "%s", d->id);
  snprintf(farolAlvoPend.imdb, sizeof farolAlvoPend.imdb, "%s", ex->imdb);
  snprintf(farolAlvoPend.tipo, sizeof farolAlvoPend.tipo, "%s", ex->alvoTipo);
}
// O ALVO DE UM PEDIDO QUE NAO E O CARTAO EM FOCO (paginas do Sense e a tela de descanso). O
// pedido nasce em home_atualizar e app.c so o atende no quadro seguinte; no meio, o desenho do
// cartao em foco publica o item DELE por cima, e o OK do descanso abria o titulo que estava
// embaixo. O alvo fica guardado aqui e volta no instante em que o pedido e consumido.
static struct { int ativo, pagina; HomeItem item; uint64_t sessao; unsigned catRev; __typeof__(farolAlvoPend) alvo; } itemPreso;
// 1 = devolveu o de um card; 2 = o de uma pagina ou do descanso (nao saiu da fileira em foco).
static int itemPresoDevolver(void) {
  if (!itemPreso.ativo) return 0;
  itemPreso.ativo = 0;
  itemFoco = itemPreso.item; itemFocoSessao = itemPreso.sessao; itemFocoCatalogo = itemPreso.catRev;
  farolAlvoPend = itemPreso.alvo; temItemFoco = 1;
  return itemPreso.pagina ? 2 : 1;
}
static void publicarItemFoco(void) {
  farolAlvoLimpar();
  itemFocoSessao = perfis_sessao_geracao();
  itemFocoCatalogo = cat_revisao();
  temItemFoco = 1;
}
static float animFoco[MAX_FIL][MAX_CARDS];
// M6: a opacidade do brilho de cada cartao. Segue animFoco, mas com movimento
// reduzido nao salta: troca por fade de $motion-fade-reduced-ms
// (efeitos-fundo.md, "Com movimento reduzido").
static float m6BriA[MAX_FIL][MAX_CARDS];
static float m6DinHeroRedA = 1.0f;
// O TITULO DA FILEIRA acende (branco) quando a fileira e a focada e volta ao
// cinza secundario quando nao e (dono, 14/10: "quando a fileira nao tiver
// focada deixar o titulo da fileira em cinza") — a mesma mola do foco do card.
static float animFocoFil[MAX_FIL];
static unsigned char subidaAtiva[MAX_FIL];   // a fileira esta no trecho lento (subidaFileira)
// Rampa em ms pelo passo do quadro; sem relogio (testes) vai direto ao alvo.
static float passoMs(float v, float alvo, float ms) {
  return anim_dt_quadro <= 0.0f ? alvo : anim_rampa(v, alvo, anim_dt_quadro, ms);
}
// Special hero copy follows the same fade duration as a normal Home title.
static int heroEspecialCol[MAX_FIL], heroEspecialAnt[MAX_FIL];   // a pasta no banner e a que sai
static float heroEspecialAlpha[MAX_FIL];
// MICRO-ANIMACOES DE CARD (revela.h). Um registro por lugar da grade para a
// arte chegando; um so para a luz do foco, porque so ha um card em foco; e o
// instante em que cada fileira comecou a entrar (0 = ja entrou).
static RevelaArte  revArte[MAX_FIL][MAX_CARDS];
static RevelaVarre revVarre = { -1, 0, 0 };
static Uint32      filEntraEm[MAX_FIL];
static int         filNAntes[MAX_FIL];
// Ultimo quadro em que as fileiras foram desenhadas. Uma ausencia longa (a
// home escondida atras do player, de Ajustes, da selecao de perfil) faz as
// fileiras visiveis entrarem de novo, em cascata, na volta. Atomico: alem
// do desenho, home_fileiras_na_tela() le do fio da descoberta (Farol).
static _Atomic Uint32 fileirasVistasEm;
// Primeira vez que um card de fileira foi PINTADO (ver o marcador em
// home_desenhar): -1 enquanto nao aconteceu. Nao e o mesmo que
// fileirasVistasEm — aquele e o ultimo quadro, este e o PRIMEIRO e so uma
// vez por sessao, para o par publicar -> pintar do arranque.
static int          tPrimeiraFileiraPintada = -1;
static float scrollX[MAX_FIL];
static float scrollY = 0.0f;
static float m6SubidaAviso;
#ifdef NV_TOUCH_UI
static int toqueLivreY, toqueLivreX[MAX_FIL], toqueFileira = -1;
static int toqueHeroYPreso;
#ifdef NV_DESKTOP_UI
static GfxRect desktopRowRect[MAX_FIL];
#endif
static float toqueHeroPaginaW, toqueHeroPaginaH;
static float toqueHeroPaginaMin, toqueHeroPaginaMax;
static void toqueHomeLimpar(void) {
  toqueLivreY = 0; toqueFileira = -1;
  toqueHeroYPreso = 0;
  memset(toqueLivreX, 0, sizeof toqueLivreX);
}
#endif
// Pastas da fileira "Streaming" que o layout Dinamica levou para a barra.
static int streamBarra[MAX_CARDS], nStreamBarra;
// Velocidades das molas de 2a ordem do deslize. Ficam ao lado da posicao
// porque anim_mola2() precisa das duas. Ver anim.h.
static float velX[MAX_FIL];
// Fileiras que o limite cortou na ultima montagem — colecoes incluidas. Ver o
// comentario no corte, em remontar().
static int   cortadasPeloLimite;
static char  motivoCorte[128];
static float velY = 0.0f;
// RETORNO DE FIM DE FILEIRA (anim.h: AnimBorda). Um deslocamento em x por
// fileira e um em y para a pagina, somados so no DESENHO: nao tocam scrollX,
// scrollY nem o foco, e em repouso valem zero.
#define NV_BORDA_AMP 20.0f
static AnimBorda bordaFil[MAX_FIL];
static AnimBorda bordaPag;
static float bordaX(int r) { return (r >= 0 && r < MAX_FIL) ? bordaFil[r].x : 0.0f; }
static int sair = 0, pedidoAbrir = 0, pedidoTocar = 0, pedidoMenu = 0;
static int pedidoRelogio;
// VOLTAR NA HOME PEDE CONFIRMACAO. Ver home_evento; o aviso e desenhado em
// home_desenhar enquanto a janela esta aberta.
#define HOME_SAIR_MS 3000
static Uint32 sairPerguntadoEm;
static Modal21P5 sairP5;
static int sairModalAberto = 0;
static int sairFoco = 0;
static Uint32 okDesde = 0;
static int okPressionando = 0;
static int okLongDisparado = 0;
static int okConsumirSoltura = 0;
static float okHold = 0.0f;
static float okDip = 1.0f;   // escala do card sob o OK apertado (pressdip.h)

// --- hero-carrossel ---
// O DESTAQUE E A PRIMEIRA FILEIRA DA HOME, e nao um cabecalho decorativo.
//
// Pedido do dono: "o hero ficar uma fileira que a gente pode ir trocando para o
// lado e com o botao de reproduzir; quando descer fica normal como ja ta".
//
// A alternativa era transformar o destaque na fileira 0 de verdade, dentro de
// `fileiras[]`. Nao serve: aquele vetor e a lista de CATALOGOS (cada fileira
// tem base, catId, cards e rolagem horizontal propria), e o destaque nao tem
// nada disso — ele tem um item por vez e ocupa a tela. Um bit de estado ao lado
// do foco descreve melhor o que a tela faz: existe um degrau ACIMA da fileira 0.
static int focoHero = 1;
// Quando a ultima tecla foi vista. O carrossel do destaque so anda depois de o
// controle ficar QUIETO: com o destaque em foco ha um contador na tela ("3 / 10")
// e uma arte que a pessoa escolheu — trocar por baixo dela a cada sete segundos
// le como a TV desobedecendo, e cada troca custa uma textura de 1920 (~8 MB),
// que na C9 (teto de 128 MB) despeja os cartazes visiveis.
//
// NUNCA fica em 0 depois da home viva: static zero fazia `agora - 0 >= 12 s`
// virar verdade assim que o arranque (login + catalogo) passava de 12 s, e o
// carrossel avancava no MESMO instante em que a home assentava — matando a
// janela do trailer do destaque (#86: detalhe toca, hero nao inicia).
static Uint32 heroUltTecla;
#define HOME_HERO_OCIO_MS 12000
// Quantos titulos o destaque percorre com a seta. O carrossel automatico
// atravessava o catalogo inteiro (281 titulos na conta do dono) — invisivel
// enquanto ninguem contava, mentira assim que aparece um "3 / 281" na tela e a
// pessoa tenta chegar ao fim.
#define HERO_LISTA_MAX 20
// #797: o tamanho e ajuste ("Títulos no carrossel do destaque", 5/10/20);
// HERO_LISTA_MAX e so a capacidade do vetor.
static int heroListaN(void) { return ajustes_hero_lista(); }
static int heroAtual = 0, heroAnterior = 0;
// Candidato a heroi e desde quando ele e o candidato. Ver NV_HERO_REPOUSO_MS.
static int    heroPendente = 0;
static Uint32 heroPendenteEm = 0;
// ARTE JA ESCOLHIDA MAS AINDA NAO NO AR.
//
// O repouso de NV_HERO_REPOUSO_MS decide QUANDO trocar; isto decide SE ja da
// para trocar. Antes, no instante do repouso a arte velha comecava a apagar e a
// nova so aparecia quando a textura ficasse pronta — no meio ficava VAZIO, e
// andando depressa pela fileira o dono via o fundo piscar entre uma arte e
// outra. Agora a velha fica NO LUGAR ate a nova estar decodificada; so entao a
// troca comeca. Andar rapido deixa de mexer no fundo.
static int    heroDesejado = -1;
// Quando heroDesejado foi anunciado. E o relogio do teto de NV_HERO_ESPERA_MS.
static Uint32 heroDesejadoEm = 0;
// Telemetria da espera do heroi — ver o bloco que a imprime, no desenho.
static int heroEstourou, heroEsperaN, heroEsperaEstouros;
static unsigned heroEsperaSoma, heroEsperaPior;
// O item cujo heroi estourou o prazo e ainda nao teve a arte decodificada, e o
// instante em que ele passou a ser desejado. -1 = ninguem atrasado.
static int      heroTardeItem = -1;
static unsigned heroTardeEm;
// PRE-BUSCA DO PROXIMO DO CARROSSEL (07/10, TCL Android 2.0.2). O carrossel
// sabe quem vem a seguir ~7 s antes, mas so pedia a arte NO INSTANTE da troca —
// download (500-1300 ms) mais decode contra um prazo de 600 ms: o log mostrava
// `ESTOUROU, sem arte` em toda primeira volta e `arte atrasada chegou em
// 1400-1700 ms`. Nos ultimos NV_HERO_PRE_MS antes da troca o proximo e pedido
// como destaque (arte de 1920 e logo), e a troca encontra tudo pronto. O custo
// e UMA arte de tela a mais por ate NV_HERO_PRE_MS — o mesmo par atual+proximo
// que a mistura da troca ja segura — e nenhuma qualidade a menos: o pedido e
// o mesmo tex_obter_hero da troca, no mesmo teto.
// -1 = nada a pre-buscar. Escrito no passo (home_atualizar), lido no desenho.
#define NV_HERO_PRE_MS 3000
static int heroPreItem = -1;
// O item cuja pre-busca ja foi anunciada no log (uma linha por item).
static int heroPreLogado = -1;
// Diagnostico de `pre-busca nao saiu`: assinatura do motivo e instante da
// ultima linha (ver o bloco no passo).
static Uint32 heroPreDiagEm;
static unsigned heroPreDiagSig;
// AQUECIMENTO DOS VIZINHOS +-1 (09/10, C9 2.0.3). A pre-busca acima so serve a
// rotacao AUTOMATICA: tem de estar ligada (!heroAutoDesligado — a seta esquerda
// a desliga) e, com o foco no destaque, sem tecla ha 12 s (ver a condicao no
// passo). Quem vira o hero na mao nunca atende a nenhuma das duas, entao nada era
// aquecido (`pre-busca nao saiu: alvo=-1 desejado=-1 ... focoHero=1`) e 8 de 13
// viradas pagavam resolucao + rede + decode e estouravam os ~610 ms. Com o hero
// no comando (sem card em foco, sem virada em curso) a arte de heroAtual+-1 e
// pedida UMA vez por posicao com tex_obter_hero_quente: mesma arte e mesmo teto
// da virada, mas sem furar a fila de quem esta na tela; a virada a promove.
// heroVizBase = o heroAtual cujos vizinhos ja foram pedidos; bits de heroVizFeito:
// 1 = anterior, 2 = proximo (so marca quando a URL resolveu).
static int heroVizBase = -1;
static int heroVizFeito;
static Uint32 heroVizTentaEm;

// --- EXPANSAO DO CARTAZ FOCADO EM REPOUSO ------------------------------------
//
// `focusedPosterBackdropExpandEnabled` e `...DelaySeconds` ja existiam em
// art/ajustes.txt e em ajustes.c, mas NADA no desenho os lia — o ajuste estava
// na tela de Ajustes sem efeito nenhum. E o comportamento que o dono chama de
// "o card crescer quando ta parado": o foco pousa num cartaz, e depois de
// alguns segundos ele se abre na arte DEITADA, empurrando os vizinhos.
//
// Guardado por fileira/coluna e nao so o alvo, porque mover o foco tem de
// FECHAR o que estava aberto no mesmo quadro em que abre o relogio do novo.
static int    expFileira = -1, expColuna = -1;
static int estColuna = -1;   // a coluna em foco quando o Row style abriu; -1 = fechado
static Uint32 expDesde = 0;
static float  expAbre = 0.0f;   // 0 fechado, 1 aberto (o cartao em foco)
// A abertura e POR CARTAO: o que perde o foco fecha andando, na mesma mola da
// rolagem, em vez de sumir num quadro e puxar os vizinhos de uma vez.
static float  expA[MAX_FIL][MAX_CARDS], expV[MAX_FIL][MAX_CARDS];
static float  expArte[MAX_FIL][MAX_CARDS];   // 0 cartaz, 1 arte deitada

// MEDIDO na TCL (1920x1080, com.nuvio.tv), capturando 0,8 s e 7,8 s apos a
// tecla: o card focado vai de 214x320 para 565x320. A ALTURA NAO MUDA e a
// borda ESQUERDA fica parada em x=102 — ele cresce so para a direita e empurra
// os vizinhos. 565/320 = 1,77, ou seja 16:9 na mesma altura.
#define NV_EXP_ASPECTO (16.0f / 9.0f)

// Fileira que pode expandir: so a de cartaz EM PE. A de continuar assistindo e
// a de posteres deitados ja mostram a arte larga — nao ha para o que abrir.
static float expDe(int r, int c) {
  return r >= 0 && r < MAX_FIL && c >= 0 && c < MAX_CARDS ? expA[r][c] : 0.0f;
}
static void expZerar(void) {
  expFileira = expColuna = -1; expDesde = 0; expAbre = 0.0f;
  memset(expA, 0, sizeof expA); memset(expV, 0, sizeof expV); memset(expArte, 0, sizeof expArte);
}
static int podeExpandir(int r) {
  if (r < 0 || r >= nFileiras) return 0;
  if (fileiras[r].tipo == FILEIRA_POSTER) return 1;
  if (fileiras[r].tipo != FILEIRA_NORMAL) return 0;
  return !ajustes_posteres_deitados();
}
// As formas que nao dao lugar ao card aberto: o painel do Heroi dividido, o Palco e os rankings.
static int dicaPodeAbrir(int r) {
  const TipoFileira t = fileiras[r].tipo;
  return t != FILEIRA_PALCO && t != FILEIRA_HEROI_DIVIDIDO && t != FILEIRA_HEROI && t != FILEIRA_TOP10 && t != FILEIRA_TOP10_NUM && t != FILEIRA_REDONDA;
}
static Uint32 heroTrocaEm = 0;
// APAGAR -> VAZIO -> CORTE SECO. Ver a medida em NV_HERO_FADE_MS.
// `heroSai`   alfa da arte que esta SAINDO: 1 no instante da troca, 0 no fim.
// `heroEntra` 0 enquanto a arte nova esta escondida; vira 1 de uma vez, no
//             quadro em que a textura fica pronta E o esvanecimento acabou.
static float heroSai   = 0.0f;
static float heroEntra = 1.0f;
// A arte que sai fica inteira sob a que entra e so solta no fim: com as duas em
// alfa complementar o destaque escurecia ~25% no meio de toda troca.
static float heroSaiAlfa(void) {
  float s = anim_suave(heroEntra), q = s * s * s;
  return heroSai > 0.0f ? 1.0f - q * q : 0.0f;
}
// O TEXTO do titulo: o antigo sai em 80 ms, o novo entra nos 140 seguintes.
static float heroTextoSai(void)   { return heroSai > 0.0f ? anim_clamp(1.0f - (1.0f - heroSai) / 0.36f, 0.0f, 1.0f) : 0.0f; }
static float heroTextoEntra(void) { return heroSai > 0.0f ? anim_suave(((1.0f - heroSai) - 0.36f) / 0.64f) : 1.0f; }
// Stage switches fade through the base background, never stack fullscreen passes.
static int palcoFundoModo = 1, palcoFundoAlvo = 1, palcoFundoItem = -1;
static float palcoFundoT = 1.0f, palcoFundoInicio = 1.0f;
static float palcoFundoAlpha = 1.0f;
// Keep outgoing art until the incoming texture is ready, then crossfade.
static int palcoMostra = -1, palcoAnterior = -1;
// Metadata can replace artwork without changing the catalogue index.
static CatItem palcoItens[2]; // displayed and outgoing; URLs keep their cache entries warm
static float palcoItemA = 1.0f;
static int dinPalcoSplit(void) {
  // FLUXO 01 · M6 (Dinâmica): o Palco e o Herói dividido passam a ser fileiras
  // M6 como as demais — cartões sobre o fundo neutro com a luz da arte, nunca
  // o modo "split" que escondia as fileiras atrás da arte em tela cheia.
  // Na Moderna o palco de fundo segue como sempre foi (palcoFundoDestino).
  return 0;
}
static int palcoFundoDestino(void) {
  if (dinPalcoSplit() && fileiras[foco.fileira].tipo == FILEIRA_HEROI_DIVIDIDO) return PALCO_ARTE;
  if (!((ajustes_home_layout() == HOME_LAYOUT_MODERNA || dinPalcoSplit()) && !focoHero &&
        foco.fileira >= 0 && foco.fileira < nFileiras &&
        fileiras[foco.fileira].tipo == FILEIRA_PALCO)) return PALCO_ATUAL;
  // #659: a fileira pode pedir um fundo proprio; sem escolha dela manda o global.
  int p = fil_palco(fileiras[foco.fileira].chave);
  return p >= 0 ? p : ajustes_palco_fundo();
}
// TROCA DESLIZADA (dono, 30/09: "a hero passando animado, tipo trocando a
// imagem pro lado e a outra bem grudada nela"; ajuste "Transicao do destaque").
// No lugar do esvanecimento, a arte e o texto do titulo que sai andam para um
// lado e os do que entra vem colados atras, sem vao, como um carrossel.
// `heroDesliza`    progresso 0..1 do deslize; 1 = parado (nada a mais em repouso).
// `heroDeslizaDir` +1 = o proximo entra pela direita; -1 = o anterior, pela
//                  esquerda.
// `heroDirDesejado` a direcao que acompanha heroDesejado. So a seta no destaque
//                  e o carrossel automatico dizem uma; o hero que segue o
//                  cartaz das fileiras deixa 0 e troca como sempre trocou.
// Cubica de saida (anim_saida), sem mola: nao ha repique a assentar.
#define NV_HERO_DESLIZA_MS 520.0f
// LUZ B (Dinamica): as duas artes se fundem com uma deriva curta, no lugar do empurrao de
// tela inteira (dono, 25/12/2026). Depois de NV_HERO_LUZ_LIVRE a proxima seta ja vale.
#define NV_HERO_LUZ_MS     760.0f
// Moderna e Padrao, e "Esmaecer": a fusao das duas artes (eram 220 ms afundando no preto).
#define NV_HERO_FUSAO_MS   480.0f
#define NV_HERO_LUZ_LIVRE  0.80f
static int luzB(int lay);
static float heroDesliza = 1.0f;
static int   heroDeslizaDir = 0, heroDirDesejado = 0;
#ifdef NV_TOUCH_UI
static GfxRect heroArteRect = {0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H};
static struct {
  int estado, origem, alvo, direcao, confirmar;
  float x, largura, inicio, destino, tempo, telaW, telaH;
  char imdb[64], alvoImdb[64];
  Uint32 desde;
} toqueHero;
#endif
// TRAILER NO DESTAQUE (trailer.h; dono, 20/09/2026: "coloca para tocar no
// hero tb"). Com o foco parado no hero e a arte assentada, espera o ajuste
// "Espera do trailer no destaque" (heroTrailerEspera) e troca a arte pelo
// trailer do titulo, mudo salvo com "Som do trailer", no mesmo
// retangulo. Mover o foco, sair da home ou abrir qualquer coisa por
// cima (app.c diz, por `topo`) volta para a arte. Uma tentativa por titulo
// por parada de foco: o trailer que acabou nao recomeca.
static Uint32 heroTrailerDesde = 0;
static int    heroTrailerItem = -1, heroTrailerTentado = 0;
static char   heroTrailerImdb[24];
static Uint32 heroTrailerPreparandoAte = 0;
// 0 = ainda sem fonte, 1 = Apple, 2 = outra fonte, 3 = falha final.
// Falhas seguem a ordem real do destaque; nenhuma URL falhada reabre nesta
// parada de foco, inclusive IMDb -> Apple no TPK.
static int    heroTrailerFonte = 0, heroTrailerAppleFalhou = 0;
// TRF_* da fonte aberta, usado pela transicao e pelo diagnostico.
static int    heroTrailerQual = 0;
/* Per-focus attempt: a failed source can never reopen while waiting for its
 * next source. On native TPK the real Home order is IMDb -> Apple (#228). */
static unsigned heroTrailerFalhas;
static float  heroTrailerFade = 0.0f;
// MODO CINEMA no destaque (dono, 29/09/2026: "quando o trailer comecar no hero,
// deixar ele igual a quando ta no details do titulo: so a arte do titulo
// embaixo e passando o trailer, e voltar ao normal quando acabar"). A conta e
// a do detalhe (trailercinema.h). Vale so para o trailer do DESTAQUE; o do
// cartaz em foco (Tela cheia e No card) toca com a Home no lugar, como no
// 2.0.4 (#509) — esconder as fileiras apagaria o cartaz e o resto da home.
static TrailerCinema heroCinema;
// TRAILER DENTRO DO CARTAZ EM FOCO (modo "No card" do "Trailer do cartaz em
// foco", dono 08/10/2026). E o MESMO trailer do destaque — mesma maquina de
// fontes, mesmo "uma vez por titulo", mesma espera — so o destino muda: o
// plano de video vai para o retangulo do cartaz e o furo arredondado e aberto
// la, no pintarCartao. `heroTrailerNoCartao` e o destino do trailer ABERTO
// (fixado no trailer_abrir; destino diferente fecha e recomeca).
//
// O desenho escreve, a cada quadro, o cartaz em foco que pode receber o
// trailer; o passo (que roda ANTES do desenho) le o do quadro anterior.
//   cartaoTrailerPode   o cartaz serve EM PRINCIPIO: deitado/4:3, ou em pe que
//                       ainda vai abrir por "Expandir poster" (pede a fonte ja);
//   cartaoTrailerServe  serve AGORA: deitado e, se expande, ja todo aberto.
// Cartaz em pe sem "Expandir poster" nunca serve: o trailer nao cabe nele.
static int     heroTrailerNoCartao;
static int     cartaoTrailerItem = -1, cartaoTrailerPode, cartaoTrailerServe;
static GfxRect cartaoTrailerRect;
// Android fraco (Onn): the video window is a SurfaceView laid out apart from the
// GL hole, so moving it every frame while the card expands or the row scrolls
// flickers and stutters. Open and follow only once the card rect sat still.
#define NV_CARTAO_ASSENTA_MS 300u
static GfxRect cartaoAssentaRect;
static Uint32  cartaoAssentaDesde;
static int cartaoAssentado(Uint32 agora) {
  if (!memlog_android_fraco()) return 1;
  const GfxRect *r = &cartaoTrailerRect, *a = &cartaoAssentaRect;
  if (fabsf(r->x - a->x) > 1.0f || fabsf(r->y - a->y) > 1.0f ||
      fabsf(r->w - a->w) > 1.0f || fabsf(r->h - a->h) > 1.0f) {
    cartaoAssentaRect = *r;
    cartaoAssentaDesde = agora;
  }
  return agora - cartaoAssentaDesde >= NV_CARTAO_ASSENTA_MS;
}
static float cartaoTrailerAlpha(int item, Uint32 agora) {
  if (heroTrailerNoCartao && heroTrailerItem == item && heroTrailerFade > 0.004f &&
      trailer_dono() != TRAILER_DONO_DETALHE) {
    // Draw publishes current geometry after the trailer step used the previous
    // frame. Close the hole before exposing a still-unmoved Android surface.
    if (!cartaoAssentado(agora) || (memlog_android_fraco() && !trailer_mostra_video())) heroTrailerFade = 0.0f;
    return heroTrailerFade;
  }
  return 0.0f;
}
// Proporcao minima (largura/altura) do cartaz que recebe o trailer: o 4:3
// (1,33) entra, o 2:3 em pe (0,67) nao.
#define NV_CARTAO_TRAILER_ASP 1.2f
// UMA TENTATIVA POR PARADA DE FOCO (#353). Se o trailer acaba ou falha
// enquanto o mesmo titulo continua parado no destaque, heroTrailerTentado
// impede o loop imediato. Trocar de titulo/foco zera esse estado; voltar ao
// titulo e uma parada nova, entao o trailer pode tocar de novo. Nao ha uma
// lista de titulos ja tocados na sessao — foi ela que prendeu a volta vista
// no relato.
// ROTACAO AUTOMATICA DO DESTAQUE. Ela roda so quando TODAS valem (home_atualizar):
//   1. nenhum detalhe/player por cima (heroOculto: o relogio e rearmado na volta);
//   2. o foco NAO esta num cartaz das fileiras (ali o hero segue o cartaz);
//   3. o intervalo de NV_HERO_INTERVALO_MS (7 s) passou — toda troca manual, pela
//      seta ou por ponteiro, o reinicia;
//   4. com o foco no destaque, a ultima tecla foi ha HOME_HERO_OCIO_MS (12 s);
//   5. nenhum trailer tocando, preparando ou ainda dentro da janela da fonte
//      (heroTrailerSegurando);
//   6. NOVO: a pessoa nao VOLTOU um titulo no destaque (esquerda). Voltar
//      significa navegar a mao; a rotacao fica desligada ate a proxima visita a
//      home (heroAutoDesligado, zerado quando as fileiras voltam a aparecer
//      depois de uma ausencia). Avancar continua so reiniciando os relogios 3 e 4.
static int heroAutoDesligado;
#ifdef NV_SHOT_HOOKS
// Trava do harness de provas (home_teste_carrossel_parado): igual ao desligado
// mas ninguem rearma — o reentra em render lento devolvia o carrossel.
static int heroTesteParado;
#endif
static char   heroTrailerYoutubeId[16];
static int heroTrailerSegurando(Uint32 agora);
static int heroTrailerTocando(void);
// A espera e ajuste; a janela da Apple (NV_TRAILER_HERO_JANELA_MS) conta a
// partir dela, senao uma espera longa venceria a janela antes de abrir.
static Uint32 heroTrailerEspera(void) { return ajustes_trailer_hero_espera_ms(); }
// Destino pedido ao trailer; o furo usa o plano final aplicado em video_tpk.c.
static GfxRect cartaoVideoRect(GfxRect c) {
#if defined(NV_TPK) && !defined(__EMSCRIPTEN__)
  float s = gfx_escala_tela_txt();
  GfxRect v;
  video_tpk_cartao_destino(c.x * s, c.y * s, c.w * s, c.h * s, &v.x, &v.y, &v.w, &v.h);
  return (GfxRect){ v.x / s, v.y / s, v.w / s, v.h / s };
#else
  return c;
#endif
}
static Uint32 heroTrailerMaxEspera(void) { return heroTrailerEspera() + NV_TRAILER_HERO_JANELA_MS; }

static Uint32 heroTrailerPrazoPreparacao(Uint32 agora) {
  // A janela de heroTrailerMaxEspera resolve a primeira fonte; depois de escolher Apple ou
  // YouTube, cada elemento precisa de sua propria janela para produzir
  // `playing`. Isso evita abrir o fallback ja vencido quando a Apple chega no
  // ultimo instante da janela de resolucao. Com no maximo duas fontes, o teto
  // total continua finito e esta declarado em layout.h.
  return agora + NV_TRAILER_HERO_PREPARA_MS;
}

static void carregaDir(const char *dir, char destino[][512], int *n, const char *sub) {
  char caminho[512];
  if (sub) snprintf(caminho, sizeof caminho, "%s/%s", dir, sub);
  else snprintf(caminho, sizeof caminho, "%s", dir);
  DIR *d = opendir(caminho);
  if (!d) return;
  struct dirent *e;
  while ((e = readdir(d)) && *n < MAX_ARTE) {
    if (!strstr(e->d_name, ".jpg") && !strstr(e->d_name, ".png")) continue;
    snprintf(destino[*n], 512, "%s/%s", caminho, e->d_name);
    (*n)++;
  }
  closedir(d);
}

// A forma do card sai de DUAS preferencias, e nao do tipo da fileira:
//
//   `modernLandscapePostersEnabled` troca o poster 2:3 (212x322) pelo card
//   deitado 16:9 (318x182.9). MEDIDO no app web com a preferencia ligada.
//
//   `continueWatchingCardStyle` decide a fileira de "Continuar assistindo":
//   "card" e "largo" desenham deitado, "poster" usa o mesmo 2:3 das outras.
// "Largura do item" (posterCardWidthDp) VIRANDO TAMANHO DE VERDADE.
//
// A opcao existia em Ajustes, era gravada e sincronizava com a conta — e nao
// mexia em UM pixel: ajustes_largura_poster_dp() nao tinha NENHUM consumidor no
// app inteiro. So o arredondamento (o ajuste vizinho) era aplicado. Relato do
// @praveencudz no #42: "poster size increases in the settings was not working".
//
// ESCALA RELATIVA, e nao a formula do web. O web calcula a largura a partir do
// dp (`buildModernHomeSizingStyle`: dp * 0,84 * 1,08 * 2), e aplicar isso aqui
// daria 229 px no padrao de fabrica contra os 212 que este app usa — e 212 nao
// e um chute, e a MEDICAO do app web rodando em 1920x1080 (ver NV_CARD_W em
// layout.h). Escalar pelo padrao preserva exatamente o que ja estava medido: em
// 126 dp o fator e 1,0 e nada muda; 200 dp da 1,59x e 72 dp da 0,57x, a mesma
// amplitude que a opcao oferece la.
//
// A ALTURA ACOMPANHA, senao o cartaz deixa de ser 2:3 e a arte distorce.
static float escalaDoAjuste(void) {
  int dp = ajustes_largura_poster_dp();
  if (dp < 72 || dp > 200) return 1.0f;    // valor de outra versao: nao mexe
  return (float)dp / 126.0f;               // 126 = o padrao de fabrica
}

// --- LAYOUT DA HOME (Ajustes > Layout > Layout da home) -----------------------
//
// Tres desenhos da MESMA home: o mesmo foco, as mesmas fileiras, as mesmas
// molas. O que muda e onde as coisas ficam (estas funcoes), qual e a arte do
// destaque e como ele se comporta (desenhaHero), e o fundo por baixo das
// fileiras (home_desenhar). MODERNA devolve exatamente as constantes que este
// arquivo sempre usou: tests/homelayouts_shot.sh compara o quadro byte a byte.
// Focused Stage/Split share Moderna geometry; the saved layout stays Dinamica.
static int layoutHome(void) {
  if (layout_desktop_ativo()) return HOME_LAYOUT_DINAMICA;
  return dinPalcoSplit() ? HOME_LAYOUT_MODERNA : ajustes_home_layout();
}
static int homeRetratoTelefone(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile() && NV_TELA_H > NV_TELA_W;
#else
  return 0;
#endif
}

// TV Moderna: a fileira move o veu, nunca a escala da fotografia.
static int heroModernoFixo(int lay) {
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) return 0;
#endif
  return lay == HOME_LAYOUT_MODERNA && !m6_ativo() && !layout_desktop_ativo();
}
static float homeConteudoX(void) {
  if (m6_ativo()) return M6_X;
  // Retrato usa a barra como camada. Se ainda houver uma rail visivel,
  // espelha sua reserva para centralizar sem desenhar por baixo dela.
  if (homeRetratoTelefone())
    return ajustes_rail_largura_fixa() > 0.0f ? fmaxf(48.0f, ajustes_conteudo_x()) : 48.0f;
  return ANC(ajustes_conteudo_x());
}
static float homeMargemDireita(void) {
  if (m6_ativo()) return NV_TELA_W - M6_X_DIR;
  if (layout_desktop_ativo()) return ANC(40.0f);
  return homeRetratoTelefone() ? homeConteudoX() : ANC(NV_HOME_SAFE_RIGHT);
}
static float homeConteudoDireita(void) { return NV_TELA_W - homeMargemDireita(); }
static float homeLarguraUtil(void) {
  return fmaxf(120.0f, homeConteudoDireita() - homeConteudoX());
}
static float homeTextoLargura(float largura) {
  return homeRetratoTelefone()
       ? fmaxf(1.0f, fminf(largura, homeLarguraUtil()))
       : largura;
}
static float escalaPosterTelefone(void) {
  return homeRetratoTelefone() ? homeLarguraUtil() * 0.28f / (NV_CARD_W * gfx_poster_k()) : 1.0f;
}

// A tela larga de um telefone precisa deixar uma fileira ao alcance sem
// ocupar quase toda a altura com o destaque. Tablets e a edicao para TV
// conservam suas medidas.
static int heroCompactoTelefone(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile() && (homeRetratoTelefone() || NV_TELA_W / NV_TELA_H >= 1.95f);
#else
  return 0;
#endif
}
// MEDIDAS DO MOCK EM PE (ios-01-home, iPhone Duo fechado, 466 pt de largura).
// retPt: pontos do mock -> camada atual. retFator: o fator de camada
// (gfx_escala_sair) em que um estilo de `corpo` px sai com corpo * pt/px pontos;
// o glifo e rasterizado nele, nitido, sem esticar textura.
#define RET_MOCK_W       466.0f
#define RET_TIPO_G       (17.0f / 21.0f)  // meta e nota a 17 pt; rotulo da pilula a 20
#define RET_TIPO_P       0.56f            // selos de 16 pt; titulo da fileira a 18
#define RET_FIL_ESPIA_PT   5.0f   // do pe (menos o indicador) ao topo da fileira
#define RET_TIT_ACIMA_PT  30.0f   // topo do titulo da fileira -> cartoes
#define RET_DISCO_FIL_PT  41.0f   // pe dos discos -> topo do titulo da fileira
#define RET_LOGO_W_PT    245.0f
#define RET_LOGO_H_PT     60.0f
static float retPt(float pt) { return pt * NV_LAYOUT_REAL_W / (RET_MOCK_W * gfx_escala()); }
static float retFator(float ptPorPx) { return ptPorPx * NV_LAYOUT_REAL_W / RET_MOCK_W; }
// Em pe a primeira fileira repousa no pe da tela, so o titulo e a ponta dos
// cartoes a vista (mock ios-01-home); o destaque fica com o resto.
static float repousoRetrato(void) { return NV_TELA_H - ANC(nv_inset_b) - retPt(RET_FIL_ESPIA_PT); }
static float alturaTextoHeroDin(void) {
  if (layout_desktop_ativo()) return NV_TELA_H - ANC(80.0f);
  if (homeRetratoTelefone())
    return repousoRetrato() + HOME_CAB_H + ANC(NV_DIN_TEXTO_BASE)
         - retPt(RET_TIT_ACIMA_PT + RET_DISCO_FIL_PT);
  return ANC(NV_DIN_HERO_H) * (heroCompactoTelefone() ? 0.75f : 1.0f);
}
static float repousoFileirasDin(void) {
  if (layout_desktop_ativo()) return NV_TELA_H * .94f;
  if (homeRetratoTelefone()) return repousoRetrato();
  return ANC(NV_DIN_REPOUSO_FIL) * (heroCompactoTelefone() ? 0.75f : 1.0f);
}
static float empurraHeroModerna(void) {
  if (homeRetratoTelefone()) return repousoRetrato() - ANC(NV_SHELF_TOP);
  return heroCompactoTelefone()
       ? (ANC(NV_SHELF_TOP) + ANC(NV_HOME_HERO_EMPURRA)) * 0.75f - ANC(NV_SHELF_TOP)
       : ANC(NV_HOME_HERO_EMPURRA);
}
static float heroVisivelToque(void) {
#ifdef NV_TOUCH_UI
  if (heroCompactoTelefone() && toqueLivreY) {
    if (layoutHome() == HOME_LAYOUT_MODERNA) {
      return anim_clamp(-scrollY / empurraHeroModerna(), 0.0f, 1.0f);
    }
    if (layoutHome() == HOME_LAYOUT_PADRAO)
      // A ficha de colecao tambem ocupa este banner. Ela deve sumir antes
      // de a primeira fileira chegar ao rodape fixo de sua legenda.
      return anim_clamp(1.0f - scrollY / 64.0f, 0.0f, 1.0f);
  }
#endif
  return 1.0f;
}

// Onde a fileira EM FOCO ancora o titulo dela. E tambem a referencia do
// esvanecer das de cima (o `fade` de home_desenhar).
#define M6_DIN_TOPO_HERO 520.0f
#define M6_DIN_TOPO_LIVRE 116.0f
#define M6_DIN_SUBIDA 410.0f

// Sem "Destaque" nada mora em cima das fileiras: na TV a primeira sobe para o topo
// em todos os layouts (dono, 23/12) e o foco nasce nela, nao no destaque ausente.
static int semDestaqueTV(void) { return layout_tv_ativo() && !m6_ativo() && !ajustes_hero_ligado(); }

static float topoFileiras(void) {
  if (m6_dinamica()) return ajustes_hero_ligado() ? M6_DIN_TOPO_HERO : M6_DIN_TOPO_LIVRE;
  if (m6_ativo()) return M6_CAB_Y;
  if (layout_desktop_ativo()) return ANC(NV_DESKTOP_TOOLBAR_H + 32.0f);
  int heroOn = ajustes_hero_ligado();
  if (homeRetratoTelefone() && !heroOn) return ANC(NV_DIN_TOPO_FIL);
  switch (layoutHome()) {
    case HOME_LAYOUT_PADRAO:
      return ANC(heroOn ? NV_PAD_TOPO_FIL : NV_DIN_TOPO_FIL - 10.0f);
    case HOME_LAYOUT_DINAMICA: return ANC(NV_DIN_TOPO_FIL);
    default:                   return ANC(semDestaqueTV() ? NV_DIN_TOPO_FIL - 10.0f : NV_SHELF_TOP);
  }
}
// Acima disto nada de fileira se desenha (o gfx_recorte): a Moderna deixa as
// fileiras subirem 96 px por cima da arte; o Padrao corta rente ao banner, para
// a fileira que sai NAO passar por cima dele; a Dinamica nao corta — a fileira
// some pelo esvanecer e o destaque ja subiu.
static float m6SobeFim(void);
static float corteFileirasBase(void);
static float corteFileiras(void) { return corteFileirasBase() * (1.0f - ctx_estilo_t()); }   // o trilho dos estilos solta a fileira
static float corteFileirasBase(void) {
  if (m6_dinamica()) return 100.0f;
  if (m6_ativo()) return M6_CORTE_Y - m6SubidaAviso;
  if (homeRetratoTelefone() && !ajustes_hero_ligado()) return 132.0f;
#ifdef NV_TOUCH_UI
  if (heroCompactoTelefone() && toqueLivreY) {
    if (!ajustes_hero_ligado()) return 132.0f;
    if (layoutHome() == HOME_LAYOUT_PADRAO)
      return fmaxf(132.0f, ANC(NV_PAD_BANNER_Y + NV_PAD_BANNER_H + 8.0f) - scrollY);
    if (layoutHome() == HOME_LAYOUT_DINAMICA) return 132.0f;
    return 132.0f + (ANC(NV_SHELF_TOP) - 132.0f) * heroVisivelToque();
  }
#endif
  switch (layoutHome()) {
    case HOME_LAYOUT_PADRAO:
      return ajustes_hero_ligado() ? ANC(NV_PAD_BANNER_Y + NV_PAD_BANNER_H + 8.0f) : 0.0f;
    case HOME_LAYOUT_DINAMICA: return 0.0f;
    default:                   return semDestaqueTV() ? 0.0f : ANC(NV_SHELF_TOP - (heroCompactoTelefone() ? 0.0f : 96.0f));
  }
}
// Quanto as fileiras DESCEM com o foco no destaque (a rolagem vale menos isto).
// Padrao: nada — o banner ja mostra o destaque inteiro e a fileira 0 fica onde
// esta. Dinamica: a distancia entre "primeira fileira espiando" e "fileira em
// foco", que e o quanto o destaque sobe ao descer.
static float empurraHero(void) {
  // M6: o hero e fixo e a primeira fileira fica no lugar com o foco nele.
  if (m6_ativo()) return 0.0f;
  int heroOn = ajustes_hero_ligado();
  if ((homeRetratoTelefone() && !heroOn) || semDestaqueTV()) return 0.0f;
  switch (layoutHome()) {
    case HOME_LAYOUT_PADRAO:   return 0.0f;
    case HOME_LAYOUT_DINAMICA: return heroOn ? repousoFileirasDin() - topoFileiras() : 0.0f;
    default:                   return empurraHeroModerna();
  }
}
// Fluxo00, FJsqp / CQCiN / XHNnE. O primeiro cartão ainda pertence ao
// destaque. Na fileira seguinte vale a âncora normal da Home. O deslocamento
// usa a mesma mola da página, inclusive na volta com Back.
static int retomadaInicialTV(void) {
  return nFileiras > 0 && fileiras[0].tipo == FILEIRA_CONTINUE &&
         layoutHome() == HOME_LAYOUT_MODERNA && layout_tv_ativo() && !m6_ativo() &&
         ajustes_hero_ligado() && ajustes_hero_cheio();
}
#define HOME_CW_FOCO 0.08f   // 419 × 236 para 453 × 255 nas pranchas de retomada.
static int destaqueRetomadaTV(void) {
  return (focoHero || foco.fileira == 0 || scrollY < 0.0f) && retomadaInicialTV();
}

// Rolagem em que o destaque da Dinamica esta TODO na tela: y do topo dele.
// Segue a mola das fileiras (scrollY) — um so relogio para o gesto inteiro.
static float dinHeroY(void) {
  float y = -(scrollY + empurraHero());
  return y > 0.0f ? 0.0f : y;
}
static GfxRect padBannerRect(void) {
  float y = ANC(NV_PAD_BANNER_Y);
#ifdef NV_TOUCH_UI
  if (heroCompactoTelefone() && toqueLivreY) y -= scrollY;
#endif
  return (GfxRect){ 0.0f, y, NV_TELA_W, ANC(NV_PAD_BANNER_H) };
}
// O numeral do Top 10 mora ANTES do cartaz: a fileira comeca deslocada por esta
// faixa (e o passo dela ja a inclui, em gapDe).
// HERÓI DIVIDIDO: o painel do foco mora na mesma faixa, a esquerda da fila.
// A arte é 16:9 da largura do painel; fora da Dinâmica a fileira em foco fica
// sempre no mesmo Y, e a arte encolhe para a ficha caber até a base da tela.
static float divPainelW(void) { return homeLarguraUtil() * NV_DIV_PAINEL_F; }
static float divArteH(void) {
  float h = divPainelW() * 9.0f / 16.0f;
  // Fit three complete 2:3 neighbours and two gaps in the remaining width.
  float fit = (homeLarguraUtil() - divPainelW() - NV_DIV_VAO - 2 * NV_CARD_GAP) * 0.5f;
  if (h > fit) h = fit;
  if (layoutHome() != HOME_LAYOUT_DINAMICA) {
    float hMax = NV_TELA_H - topoFileiras() - HOME_CAB_H - NV_DIV_META_H - 24.0f;
    if (h > hMax) h = hMax;
  }
  return h;
}
#define NV_TOP10_ROTULO_H 48.0f   // faixa do "1 TOP 10" sob o cartaz
static float xOffTipo(TipoFileira t) {
  if (t == FILEIRA_HEROI_DIVIDIDO) return divPainelW() + NV_DIV_VAO;
  // TOP 10 DA PRANCHA (oT09L; dono, 14/12/2026): o numero foi para BAIXO do
  // cartaz ("1 TOP 10"), entao a fileira nao reserva mais a faixa do numeral.
  (void)NV_TOP10_NUM_FAIXA;
  return 0.0f;
}

// O CARTAZ EM PE DO PADRAO (decisao do dono, 29/09): 260x390 no padrao de
// fabrica, o tamanho da home original do Nuvio. "Largura do item" segue sendo
// um FATOR relativo aos 126 dp de fabrica, como nos outros layouts — so a base
// muda. Assim a escolha da pessoa nunca inverte (subir o numero sempre aumenta
// o cartaz) e ninguem que ja mexeu perde o ajuste: 150 dp continuam ~19% maior
// que o de fabrica, so que o de fabrica aqui e 260.
// TETO: a fileira em foco se ancora em topoFileiras(); o cartaz nunca passa da
// altura que cabe entre o titulo dela e a base da tela, com 40 px de folga
// (destaque ligado: 450 px de altura, alcancado em ~145 dp). Acima disso o
// ajuste para de crescer no Padrao, em vez de cortar o cartaz em foco na borda.
static int cartazPadrao(void) {
  return layoutHome() == HOME_LAYOUT_PADRAO && !ajustes_posteres_deitados();
}
static float escalaCartazPadrao(void) {
  // Em px reais: a escala de texto engorda o topo (hero, titulos) mas nao o
  // cartaz; o teto nunca fica abaixo do que seria com a escala em 100%.
  float teto = (NV_TELA_H / gfx_poster_k() - topoFileiras() - HOME_CAB_H - NV_PAD_CARTAZ_FOLGA)
             / NV_PAD_CARTAZ_H;
  float e = escalaDoAjuste();
  if (homeRetratoTelefone()) e *= homeLarguraUtil() * 0.28f / (NV_PAD_CARTAZ_W * gfx_poster_k());
  return e < teto ? e : teto;
}

// AS TRES FORMAS DA PASTA, nas medidas do web (components.css,
// .home-collection-card): PAISAGEM e a deitada compacta que o nativo sempre
// desenhou; QUADRADO tem o lado da altura do cartaz (`flex-basis:
// var(--home-poster-height)`); POSTER e o cartaz em pe das fileiras de
// catalogo. Cartaz sempre 2:3, mesmo com "posteres deitados": a pasta pediu
// pôster.
static void medidaColecao(int forma, float *w, float *h) {
  float pw = cartazPadrao() ? escalaCartazPadrao() * (NV_PAD_CARTAZ_W * gfx_poster_k())
                            : escalaDoAjuste() * escalaPosterTelefone() * (NV_CARD_W * gfx_poster_k());
  float ph = cartazPadrao() ? escalaCartazPadrao() * (NV_PAD_CARTAZ_H * gfx_poster_k())
                            : escalaDoAjuste() * escalaPosterTelefone() * (NV_CARD_H * gfx_poster_k());
  switch (forma) {
    case COL_FORMA_QUADRADO: *w = ph;  *h = ph;  break;
    case COL_FORMA_POSTER:   *w = pw;  *h = ph;  break;
    default:
      // A pasta deitada acompanha o card de titulo deitado, inclusive sua
      // moldura. A altura do poster em pe faria a pasta quase duas vezes
      // maior. A preferencia da fileira e o teto de retrato seguem abaixo.
      if (telefoneui_ativo()) {
        float e = escalaDoAjuste() * escalaPosterTelefone();
        *w = e * (NV_CARD_LAND_W * gfx_poster_k());
        *h = e * (NV_CARD_LAND_H * gfx_poster_k());
      } else { *w = 360.0f * gfx_poster_k(); *h = 203.0f * gfx_poster_k(); }
      break;
  }
}

// FLUXO 01 · M6 (hero fixo): as formas que so existem na Dinamica (Palco,
// Ficha, Heroi, Heroi dividido — LOTES.md, Lote 2) viram o Pôster no
// Moderna e no Padrao. A troca e no `tipo`, uma vez por sincronizacao, para
// a selecao, a medida, o desenho e a rolagem verem a MESMA forma: com o Palco
// salvo, o desenho do M6 caia no pôster mas a rolagem horizontal ainda pulava
// a fileira (palcoPasso) e o foco saia da tela. A preferencia salva fica
// intacta e volta a valer na Dinamica.
static TipoFileira m6TipoEfetivo(TipoFileira t) {
  switch (t) {
    case FILEIRA_PALCO: case FILEIRA_FICHA: case FILEIRA_HEROI:
    case FILEIRA_HEROI_DIVIDIDO: return FILEIRA_POSTER;
    default: return t;
  }
}

// FLUXO 01 · M6: o aviso de fim (p4v0gL/A5XOip) fica M6_AVISO_DY abaixo da
// ultima fileira em repouso, e com o Pôster (322 px) o caminho dele termina
// em y 1032. Uma ultima fileira mais alta (Rico, Top 10, Linha do tempo,
// Destaque 4:3 P...) o empurraria para fora da margem segura — com o Destaque
// 4:3 P ele comecava em y 1060. Com o foco nela, a pilha sobe o que falta, e o
// recorte das fileiras (corteFileiras) sobe junto para o cabecalho em foco
// continuar inteiro. O mesmo teste do desenho: so com o aviso na tela.
// A conta usa a base que o aviso DESENHA (m6_aviso_base: altura medida e o
// texto encaixado na grade do drawable), com o mesmo texto que o desenho poe
// na tela (m6AvisoFimTexto). O encaixe depende de onde o aviso cai, entao a
// subida e refeita na posicao nova ate a base caber (em 720p a grade e de 1,5
// e bastam 1 ou 2 passos; a 1080p o primeiro ja cabe).
#define M6_AVISO_CAMINHO "Ajustes  ·  Fileiras da Home  ·  Limite de fileiras"
static const char *m6AvisoFimTexto(char *s, size_t n, int fora) {
  snprintf(s, n, fora == 1 ? i18n("Cabe %d fileira a mais aqui")
                           : i18n("Cabem %d fileiras a mais aqui"), fora);
  return s;
}
static M6Medida m6MedFil(int r);
static float m6SobeFim(void) {
  if (!m6_ativo() || focoHero || nFileiras < 1 || homevazio_ativo(nFileiras) || m6_dinamica() ||
      foco.fileira != nFileiras - 1)
    return 0.0f;
  int fora = desc_catalogos_fora() + cortadasPeloLimite;
  if (fora <= 0) return 0.0f;
  char aviso[160];
  const char *linha1 = m6AvisoFimTexto(aviso, sizeof aviso, fora);
  const M6Medida m = m6MedFil(nFileiras - 1);
  const float yTopo = M6_CAB_Y + M6_CARTAO_DY + m.h + M6_AVISO_DY;
  float sobe = 0.0f;
  for (int i = 0; i < 8; i++) {
    float passa = m6_aviso_base(yTopo - sobe, linha1, M6_AVISO_CAMINHO) - M6_SEGURO_Y;
    if (passa <= 0.0f) break;
    sobe += passa;
  }
  return sobe;
}

// FLUXO 01 · M6 (hero fixo): o estilo da familia de cartoes de cada fileira
// (homem6.h). A forma escolhida em Ajustes chega aqui pelo `tipo`; o pôster
// deitado de sempre vira a Paisagem P (catalogo r5: os posteres horizontais
// foram fundidos em Paisagem P/M).
static M6Estilo m6EstiloFil(int r) {
  const Fileira *f = &fileiras[r];
  if (m6_dinamica()) {
    if (f->tipo == FILEIRA_HEROI) return M6_HEROI;
    if (f->tipo == FILEIRA_HEROI_DIVIDIDO) return M6_DIVIDIDO;
    if (f->tipo == FILEIRA_DESTAQUE) return M6_DESTAQUE;
    if (f->tipo == FILEIRA_LARGA) return M6_PAIS_L;
    if (f->tipo == FILEIRA_DESTAQUE_QUADRADO) {
      if (f->fator >= 1.45f) return M6_Q43_G;
      if (f->fator >= 1.20f) return M6_Q43_M;
    }
    if (f->tipo == FILEIRA_POSTER_GRANDE) {
      if (f->fator >= 1.20f) return M6_PG_G;
      if (f->fator >= 0.95f) return M6_PG_M;
    }
  }
  if (f->tipo == FILEIRA_CATALOGOS)
    return m6_estilo_de(FILEIRA_CATALOGOS, f->estiloCol == FILEIRA_REDONDA, 0, 0, 0);
  // Proximos episodios (upcoming_section) tem forma propria no catalogo r5.
  if (!strcmp(f->chave, "upcoming_section")) return M6_PROXIMOS;
  if (f->tipo == FILEIRA_NORMAL && ajustes_posteres_deitados()) return M6_PAIS_P;
  // REDONDA so e retrato de DIRETOR quando os itens sao pessoas (Q1iDCA): a
  // mesma forma aplicada a uma fileira de filmes vira os discos claros do
  // streaming (M6_REDONDO), nunca o retangulo com o nome dentro.
  int pessoas = 0;
  if (f->tipo == FILEIRA_REDONDA) {
    const CatItem *pri = cat_item(fileiraItemIndice(f, 0));
    pessoas = pri && !strcmp(pri->tipo, "person");
  }
  return m6_estilo_de(f->tipo, 0, f->stackN > 0, pessoas,
                      !strcmp(f->chave, "upcoming_section"));
}

static float m6EscalaFil(int r) {
  if (r < 0 || r >= MAX_FIL) return 1.0f;
  if (fileiras[r].escalaTam > 0.05f)
    return fabsf(fileiras[r].escalaTam - 1.0f) < 0.001f ? 1.0f : fileiras[r].escalaTam;
  float e = fileiras[r].escala > 0.05f ? fileiras[r].escala : 1.0f;
  const float f = fileiras[r].fator;
  // As medidas M6 ja incluem a forma. Aqui so entra o ajuste de tamanho.
  if (f > 0.05f && fabsf(f - 1.0f) >= 0.001f) e /= f;
  return fabsf(e - 1.0f) < 0.001f ? 1.0f : e;
}

static M6Medida m6MedFil(int r) {
  return m6_medida_escala(m6EstiloFil(r), m6EscalaFil(r));
}

static float larguraDe(TipoFileira t) {
  switch (t) {
    case FILEIRA_POSTER:
      return layoutHome() == HOME_LAYOUT_PADRAO
        ? escalaCartazPadrao() * NV_PAD_CARTAZ_W * gfx_poster_k()
        : escalaDoAjuste() * escalaPosterTelefone() * NV_CARD_W * gfx_poster_k();
    case FILEIRA_CONTINUE: return (layout_desktop_ativo() ? 300.0f : NV_DESTAQUE_W) * gfx_poster_k();
    // Opção editorial já existente: card panorâmico 16:9.
    case FILEIRA_DESTAQUE: return layoutHome() == HOME_LAYOUT_DINAMICA
                                ? NV_DIN_DEST_W * gfx_poster_k() : NV_DESTAQUE_EDITORIAL_W * gfx_poster_k();
    case FILEIRA_TOP10_NUM: return (NV_CARD_W * gfx_poster_k()) * escalaPosterTelefone();
    case FILEIRA_LINHA_TEMPO: return (NV_CARD_W * gfx_poster_k());
    case FILEIRA_FICHA: return NV_CARD_H * 2.0f / 3.0f * gfx_poster_k() *
                              (homeRetratoTelefone() ? 1.8f : 1);
    case FILEIRA_PALCO:    return (NV_CARD_W * gfx_poster_k()) * NV_PALCO_ESC;
    case FILEIRA_POSTER_GRANDE: return (NV_POSTER_G_W * gfx_poster_k());
    case FILEIRA_HEROI_DIVIDIDO: return divArteH() * 2.0f / 3.0f;
    case FILEIRA_REDONDA:  return (NV_REDONDA_D * gfx_poster_k());
    case FILEIRA_HEROI:    return homeLarguraUtil();   // o cartão É a fileira
    case FILEIRA_LARGA:    return NV_DIN_LARGA_W * gfx_poster_k();
    // Opção adicional da referência: maior e quase quadrada, em 4:3.
    case FILEIRA_DESTAQUE_QUADRADO: return NV_DESTAQUE_QUADRADO_W * gfx_poster_k();
    case FILEIRA_COLECAO: return 480.0f * gfx_poster_k();
    case FILEIRA_SERVICO: return 360.0f * gfx_poster_k();
    case FILEIRA_SOCIAL: return 540.0f * gfx_poster_k();
    case FILEIRA_TOP10: return 358.0f * gfx_poster_k();   /* grupo 1–3 da prancha hSVrI (14/12/2026) */
    case FILEIRA_RETORNO: return 680.0f * gfx_poster_k();
    case FILEIRA_CATALOGOS: return 360.0f * gfx_poster_k();
    default:               if (cartazPadrao())
                             return escalaCartazPadrao() * (NV_PAD_CARTAZ_W * gfx_poster_k());
                           return escalaDoAjuste() * escalaPosterTelefone() *
                             (ajustes_posteres_deitados() ? (NV_CARD_LAND_W * gfx_poster_k())
                                                          : (NV_CARD_W * gfx_poster_k()));
  }
}
// Quantos titulos o hero percorre. Vem do catalogo quando existe.
static int nAcervoHero(void) { int n = cat_n(); if (n) return n; return nBd ? nBd : 1; }
// O CONJUNTO DE TITULOS QUE O DESTAQUE PERCORRE.
//
// Tres fontes, escolhidas na folha de fileiras (fil_hero_fonte):
//   ""   os primeiros do catalogo, que e o que a home sempre fez
//   "*"  um sorteio do catalogo
//   ...  a chave de uma fileira: o destaque mostra os titulos dela
//
// GUARDA OS INDICES, e nao um intervalo: a fileira escolhida pode encolher, o
// catalogo pode ser republicado e o sorteio nao e contiguo por definicao. Um
// intervalo sobreviveria a nenhum dos tres.
static int heroSet[HERO_LISTA_MAX];
static int heroSetN;
// Assinatura do que a lista depende. Refazer a lista a cada quadro custaria o
// strcmp da preferencia e uma varredura das fileiras; refazer so quando algo
// mudou custa tres comparacoes de inteiro.
static unsigned heroSetRev, heroSetFilRev, heroSetItensRev;
static int heroSetOcultaVistos;
static int heroSetCat, heroSetNFil, heroSetListaN;

// Sorteio ESTAVEL dentro da sessao: o embaralhamento usa uma semente propria
// que so muda quando a lista e refeita. Sortear a cada quadro daria um destaque
// diferente por quadro; sortear uma vez por arranque e o que "lista aleatoria"
// quer dizer para quem esta no sofa.
static unsigned heroSemente;

static void heroMontarSet(void) {
  const char *fonte = fil_hero_fonte();
  int total = nAcervoHero();
  int i;
  heroSetN = 0;
  if (fonte[0] == '*' && !fonte[1]) {
    // Sorteio sem repeticao: embaralha os `total` indices por Fisher-Yates
    // parcial, usando so os heroListaN() primeiros passos.
    int n = total < heroListaN() ? total : heroListaN();
    static int baralho[512];
    int m = total < (int)(sizeof baralho / sizeof *baralho)
          ? total : (int)(sizeof baralho / sizeof *baralho);
    unsigned x = heroSemente ? heroSemente : (heroSemente = (unsigned)SDL_GetTicks() | 1u);
    int candidatos = 0;
    for (i = 0; i < m; i++)
      if (!filmeVistoOculto(cat_item(i))) baralho[candidatos++] = i;
    m = candidatos;
    if (n > m) n = m;
    for (i = 0; i < n && i < m; i++) {
      int j;
      x = x * 1103515245u + 12345u;
      j = i + (int)((x >> 16) % (unsigned)(m - i));
      { int t = baralho[i]; baralho[i] = baralho[j]; baralho[j] = t; }
      heroSet[heroSetN++] = baralho[i];
    }
    return;
  }
  if (fonte[0]) {
    // FILEIRA ESCOLHIDA. Nao existir nao apaga a escolha: o addon pode voltar,
    // e ate la o destaque cai no automatico — que e o comportamento de quem
    // nunca escolheu nada, nao um estado de erro.
    for (i = 0; i < nFileiras; i++) {
      if (strcmp(fileiras[i].chave, fonte)) continue;
      { int k;
        for (k = 0; k < fileiras[i].n && heroSetN < heroListaN(); k++) {
          int idx = fileiraItemIndice(&fileiras[i], k);
          if (idx >= 0 && idx < cat_n()) heroSet[heroSetN++] = idx;
        } }
      break;
    }
    // #327: a fileira escolhida pode nao estar DESENHADA (catalogo dentro de
    // uma pasta de colecao, ou fora da Home): a descoberta a baixa so para
    // alimentar o destaque. Os titulos dela estao no catalogo publicado.
    if (!heroSetN) {
      for (i = 0; i < cat_n_fileiras(); i++) {
        const CatFileira *cf = cat_fileira(i);
        int k;
        if (!cf || strcmp(cf->chave, fonte)) continue;
        for (k = 0; k < cf->n && heroSetN < heroListaN(); k++)
          if (cf->ini + k >= 0 && cf->ini + k < cat_n() &&
              !filmeVistoOculto(cat_item(cf->ini + k))) heroSet[heroSetN++] = cf->ini + k;
        break;
      }
    }
    if (heroSetN) return;
  }
  for (i = 0; i < total && heroSetN < heroListaN(); i++)
    if (!filmeVistoOculto(cat_item(i))) heroSet[heroSetN++] = i;
}

static void heroSetGarantir(void) {
  unsigned fr = fil_revisao();
  int ocultar = ajustes_ocultar_filmes_vistos();
  unsigned ir = ocultar ? cat_revisao_itens() : 0;
  int cn = cat_n(), nf = nFileiras;
  int lista = heroListaN();
  if (heroSetRev && fr == heroSetFilRev && cn == heroSetCat && nf == heroSetNFil &&
      ocultar == heroSetOcultaVistos && ir == heroSetItensRev && lista == heroSetListaN)
    return;
  if (heroSetRev && lista != heroSetListaN) heroSemente = 0; /* sorteio refeito (#797) */
  heroSetOcultaVistos = ocultar; heroSetItensRev = ir;
  heroSetFilRev = fr; heroSetCat = cn; heroSetNFil = nf; heroSetListaN = lista; heroSetRev = 1;
  heroMontarSet();
  // Os candidatos ja sao conhecidos: completa em segundo plano a sinopse dos
  // que vieram rasos (lista do Trakt), antes de o carrossel chegar a eles.
  desc_sinopse_hero(heroSet, heroSetN);
}

// Quantos titulos o destaque oferece.
static int heroNLista(void) {
  heroSetGarantir();
  return heroSetN;
}

// Posicao do titulo `idx` (indice de catalogo) dentro do conjunto, ou -1.
static int heroPosDe(int idx) {
  int i;
  heroSetGarantir();
  for (i = 0; i < heroSetN; i++) if (heroSet[i] == idx) return i;
  return -1;
}
// O indice de catalogo na posicao `pos`, ou -1.
static int heroIdxEm(int pos) {
  heroSetGarantir();
  return (pos >= 0 && pos < heroSetN) ? heroSet[pos] : -1;
}
// O indice que a seta move. `heroAtual` so muda quando a arte nova esta pronta
// (ver a troca em desenhaHero), entao ele NAO serve de ponto de partida para o
// passo seguinte: dois toques rapidos na direita voltariam ao mesmo titulo. A
// intencao mora em `heroDesejado`, que muda no toque.
static int heroIntencao(void) {
  return heroDesejado >= 0 ? heroDesejado : heroAtual;
}

// Arte de um titulo nunca pode ser preenchida por uma posição equivalente de
// outro vetor. O catalogo chega em lotes, e a ordem dos backdrops do pacote não
// tem relação estável com a ordem dos itens da rede. Retornar somente arte que
// pertence ao próprio item deixa o estado sem arte explícito, em vez de trocar
// identidade silenciosamente.
static const char *arteDoItem(const CatItem *item, int *ehPoster) {
  if (ehPoster) *ehPoster = 0;
  if (!item) return NULL;
  if (item->backdrop[0]) return item->backdrop;
  if (item->poster[0]) {
    if (ehPoster) *ehPoster = 1;
    return item->poster;
  }
  return NULL;
}

// Um poster é uma boa reserva editorial, mas não deve ser cover-stretched num
// hero 16:9, pois isso corta justamente o rosto e o título. Ele fica contido no
// lado direito, com a mesma vinheta do hero, e o restante da composição segue
// disponível para a cópia do título.
// Parametros do GFX_VITRINE (Padrao e Dinamica), definidos por desenhaHero antes
// de desenhar a arte. Globais de modulo e nao argumentos porque a arte sai por
// tres caminhos (a que entra, a que sai, o poster) e todos leem os mesmos.
static float vitVeu = 0.9f, vitAncora = 0.5f, vitDissolve = 0.0f, vitRaio = 0.0f;
// Onde o veu de baixo comeca, 0..1 da altura da arte (0 = o padrao do shader).
static float vitVeuIni = 0.0f;
// #232 (re-relato do #177): "Desfocar proximo episodio" so valia para o cartao
// do fim do player. O destaque da home (arte_hero_do_item) pede o STILL do
// episodio de quem e "a seguir" e o desenhava nitido: ajustes_cw_desfocar_proximo
// nao tinha nenhum chamador. Aqui: item de serie sem progresso que e o proximo
// episodio de uma serie, desenhado com o still do episodio (nunca a arte do
// titulo, que nao entrega nada), com o ajuste ligado.
int home_proximo_desfocar(const CatItem *ci, const char *arte) {
  const char *still;
  if (!ci || !arte || !arte[0] || !ajustes_cw_desfocar_proximo() || !ajustes_cw_ligado()) return 0;
  if (strcmp(ci->tipo, "series") || ci->progresso != 0) return 0;
  if (!(trakt_e_a_seguir(ci->imdb) || simkl_e_a_seguir(ci->imdb) || cwo_conta_a_seguir(ci->imdb))) return 0;
  still = artehero_url_episodio(ci);
  return still && !strcmp(still, arte);
}

// `desl` = deslize de lado em fracao de r.w (troca deslizada); 0 = no lugar.
// A arte de tela anda DENTRO do retangulo pelo shader, com as rampas paradas;
// o poster (que nao preenche o retangulo) anda o rect inteiro, e quem chama
// recorta em r.
// Um catálogo pode repetir o fundo 16:9 como capa de reserva. Conter a
// imagem em 42% do destaque só faz sentido se ela for mesmo um pôster.
// Antes de a textura chegar, mantenha a reserva conservadora.
static int heroUsaPoster(const CatItem *item, const char *path) {
  if (!item || !path || !path[0] || !item->poster[0] || strcmp(path, item->poster)) return 0;
  return strcmp(path, item->backdrop) || tex_aspecto(path) <= 1.0f;
}

static int desenhaArteHero(GfxRect r, GfxModo modo, const CatItem *item,
                           const char *path, float alpha, float desl) {
  int ehPoster = 0;
  // O `path` GANHA (22/09). Aqui era `item ? arteDoItem(item) : path`, e o
  // arteDoItem devolve item->backdrop cru: o que arte_hero_do_item escolhia
  // (fonte dos Ajustes, still do episodio, `original` da Alta) era pedido ao
  // cache e decodificado, mas o que ia para a tela era sempre o backdrop do
  // catalogo. MEDIDO no tests/heroarte_shot.sh com um printf temporario:
  // arteA = nuvio.invalid/arte/tmdb/w1280/tt0468569, tAtu = 41 (textura
  // pronta) e na captura o fundo do metahub. Esta linha e o "a settings de
  // selecionar o source das artes nao ta funcionando" do destaque. A
  // identidade continua garantida: `path` sai de arte_por_identidade com o
  // MESMO indice de `item`; arteDoItem fica para quando nao ha path.
  const char *arte = (path && path[0]) ? path
                   : item ? arteDoItem(item, &ehPoster) : NULL;
  GLuint tex;
  if (heroUsaPoster(item, path)) ehPoster = 1;
  if (!arte || !arte[0]) return 0;
  if (alpha <= 0.004f) return 1;   // invisivel: nem o quad de tela cheia
  tex = tex_obter_hero(arte);
  if (!tex) return 0;
  if (home_proximo_desfocar(item, arte)) {
    tex = gfx_desfocado(tex, arte);   // copia 96x54; sem ela, nada (nunca o still nitido)
    if (!tex) return 0;
  }
  if (modo == GFX_ARTE_M6) {
    // M6: cover puro no retangulo, o deslize do carrossel pelo proprio rect.
    GfxRect rr = r;
    rr.x += desl * r.w;
    gfx_arte_cover(rr, tex, tex_aspecto(arte), 0.0f, 0, alpha);
    return 1;
  }
  gfx_tex_aspect_atual = tex_aspecto(arte);
  gfx_desliza_atual = ehPoster ? 0.0f : desl;
  if (!ehPoster && modo == GFX_VITRINE) {
    gfx_rect(r, tex, modo, vitVeu, vitAncora, vitDissolve, vitRaio, vitVeuIni, 0, 0, alpha);
  } else if (!ehPoster) {
    gfx_rect(r, tex, modo, 0, 0, 0, 0, 0, 0, 0, alpha);
  } else {
    r.x += desl * r.w;
    float ap = gfx_tex_aspect_atual > 0.05f ? gfx_tex_aspect_atual : (2.0f / 3.0f);
    float h = r.h, w = h * ap, limite = r.w * 0.42f;
    if (w > limite) { w = limite; h = w / ap; }
    GfxRect poster = { r.x + r.w - w, r.y + (r.h - h) * 0.5f, w, h };
    gfx_rect(poster, tex, GFX_HERO, 0, 0, 0, 0, 0, 0, 0, alpha);
  }
  gfx_tex_aspect_atual = 0.0f;
  gfx_desliza_atual = 0.0f;
  return 1;
}

// `esperando` separa DUAS COISAS QUE NAO SAO A MESMA, e a diferenca nasceu com
// o teto de NV_HERO_ESPERA_MS: passado o prazo o heroi troca sem a arte, e a
// arte esta A CAMINHO — dizer "Arte indisponível" ali seria trocar uma mentira
// (a arte do titulo anterior) por outra (a arte nao existe). Sem o teto so
// havia o caso de arte que de fato nao existe, e por isso a frase era uma so.
// A arte de um item e PLANA (nao poster), para gfx_hero_camadas — a mesma
// decisao de desenhaArteHero. Devolve a proporcao da textura em *asp. NAO
// pede a textura ao cache (quem chama ja a tem): um pedido a mais por quadro
// mudava a ordem do cache e, por ela, em que quadro cada arte chega.
static int heroArtePlana(const CatItem *item, const char *path, float *asp) {
  int ehPoster = 0;
  const char *arte = (path && path[0]) ? path
                   : item ? arteDoItem(item, &ehPoster) : NULL;
  if (heroUsaPoster(item, path)) ehPoster = 1;
  if (!arte || !arte[0] || ehPoster) return 0;
  if (home_proximo_desfocar(item, arte)) return 0;   // camadas usa a textura nitida
  *asp = tex_aspecto(arte);
  return 1;
}

// O LOGO DA PASTA NUM AZULEJO (M7: C0fpc, BpAGi). O logo recortado (borda
// transparente) vai inteiro sobre a placa clara $glass-fg-88, com a cor dele;
// marca clara de um tom so sumiria nela e fica sem placa. Capa que ja e uma
// composicao fechada (borda opaca) nao passa por aqui.
// A borda opaca sozinha nao basta: o Marvel Studios enche a caixa dele, passava
// por capa e saia como uma tarja preta (o transparente vira preto no cover).
static int logoRecortado(const char *url) {
  return url && url[0] && (tex_cor_fundo(url, NULL, NULL, NULL) == 2 || tex_vazada(url));
}
static int logoClaro(const char *url) { return tex_luminancia(url) >= 200 && tex_logo_tom_unico(url) == 1; }
static void logoContido(GfxRect caixa, GLuint t, float asp, int esquerda, float a) {
  float w = caixa.w, h;
  if (!t || asp <= 0.0f) return;
  h = w / asp;
  if (h > caixa.h) { h = caixa.h; w = h * asp; }
  gfx_logo((GfxRect){ esquerda ? caixa.x : caixa.x + (caixa.w - w) * 0.5f, caixa.y + (caixa.h - h) * 0.5f, w, h }, t, a);
}
static void colecaoLinha(TxtEstilo e, const char *txt, unsigned cor, float x, float meio, float larg, float a) {
  TxtLinha l;
  if (!txt || !txt[0]) return;
  l = txt_linha_corta(e, txt, GFX_TOK_BYTES(cor), 255, larg);
  txt_desenhar_alpha(l, x, meio - (float)l.h * 0.5f, a * GFX_TOK_A(cor));
}
// O TEXTO DO DESTAQUE COM UMA PASTA EM FOCO (C0fpc, BpAGi, onLTC): o grupo em
// caixa alta, o logo na placa (ou o nome), a ficha do diretor e a dica do OK.
static void colecaoHeroTexto(const ColFolder *folder, float a, int ehDiretor, int details) {
  const float x = homeConteudoX(), larg = homeTextoLargura(860.0f);
  const float k = !layout_tv_ativo() ? 190.0f : layoutHome() == HOME_LAYOUT_PADRAO ? NV_COLLECTION_HERO_PADRAO_Y
                                                                                   : NV_COLLECTION_HERO_GROUP_Y;
  float base;
  const char *url = !ehDiretor && folder->logo[0] ? artehero_url_logo_larg(folder->logo, NV_COLLECTION_HERO_PLACA_W) : NULL;
  GLuint logo = url ? tex_obter_logo_larg(url, NV_COLLECTION_HERO_PLACA_W) : 0;
  if (details) {
    char alto[96];
    const char *gr = ehDiretor ? i18n("Diretores")
                   : !strcasecmp(folder->group, "Studios") ? i18n("Estúdios")
                   : !strcasecmp(folder->group, "Awards") ? i18n("Prêmios")
                   : !strcasecmp(folder->group, "Franchises") ? i18n("Franquias")
                   : !strcasecmp(folder->group, "Collections") ? i18n("Coleções")
                   : folder->group;
    idioma_maiusc_em(ajustes_idioma(), alto, sizeof alto, gr);
    txt_tracking(TXT_PAPEL_LABEL_S, alto, GFX_TOK_BYTES(NV_C_GLASS_FG_4), x, k - 11.0f,
                 a * GFX_TOK_A(NV_C_GLASS_FG_4), NV_TRACKING_FLOW00_KICKER);
  }
  if (logo && tex_aspecto(url) > 0.0f) {
    const GfxRect placa = { x, k + 28.0f, NV_COLLECTION_HERO_PLACA_W, NV_COLLECTION_HERO_PLACA_H };
    const int solto = !logoRecortado(url) || logoClaro(url);
    if (!solto) gfx_cor(placa, (float)NV_R_CARD / placa.h, GFX_TOK_RGB(NV_C_GLASS_FG_88), GFX_TOK_A(NV_C_GLASS_FG_88) * a);
    logoContido(solto ? placa : (GfxRect){ placa.x + placa.w * 0.19f, placa.y + placa.h * 0.16f, placa.w * 0.62f, placa.h * 0.68f },
                logo, tex_aspecto(url), solto, a);
    base = k + 207.0f;
  } else {
    colecaoLinha(TXT_TITULO2, folder->title, NV_C_GLASS_FG, x, k + 59.0f, larg, a);
    base = k + 120.0f;
  }
  if (!details) return;
  if (ehDiretor) {
    // A ficha do TMDB chega em segundo plano; ate chegar, a dica fica logo
    // abaixo do nome e desce quando as linhas entram.
    diretor_pedir(folder->title);
    if (diretor_pronto(folder->title)) {
      const char *meta = diretor_meta(folder->title), *con = diretor_conhecido(folder->title);
      if (meta[0]) { colecaoLinha(TXT_PAPEL_BODY_L, meta, NV_C_GLASS_FG_2, x, base, larg, a); base += 42.0f; }
      if (con[0]) {
        char l[300];
        snprintf(l, sizeof l, i18n("Conhecido por  %s"), con);
        colecaoLinha(TXT_PAPEL_BODY, l, NV_C_GLASS_FG_5, x, base, larg, a); base += 42.0f;
      }
    }
  }
  { char dica[96];
    snprintf(dica, sizeof dica, i18n("%d %s · OK para explorar"), folder->nSources, i18n(folder->nSources == 1 ? "lista" : "listas"));
    colecaoLinha(TXT_PAPEL_BODY_L, dica, NV_C_GLASS_FG_2, x, base, larg, a); }
}

static void desenhaPlaceholderHero(GfxRect r, const CatItem *item, float alpha,
                                   int esperando) {
  // A CAMINHO, NADA (#164). O bloco "Carregando arte…" entrava a cada troca
  // de foco em que a arte passava do prazo — na Samsung o decode de uma arte
  // de destaque leva 300-900 ms, entao era quase toda troca — e o bloco
  // aparecendo e sumindo lia como um piscar. O que o #21 exige continua: a
  // arte do titulo ANTERIOR ja saiu (heroSai), nada falso fica na tela. So
  // nao ha mais um cartao por cima do vazio; a arte nova entra quando chegar.
  // "Arte indisponível" (titulo sem arte nenhuma) continua sendo desenhado.
  if (esperando) return;
  // v7dCk/LcYKo/E56AGw: a area da arte fica na superficie $glass-solid, com o
  // icone e a frase no centro. Na Moderna ela so existe na metade direita: a
  // esquerda e a base seguem na cor da pagina, como os veus da arte de verdade.
  const int moderna = layoutHome() == HOME_LAYOUT_MODERNA;
  const float cx = r.x + r.w * (moderna && r.w > 1200.0f ? 0.75f : 0.5f), cy = r.y + r.h * 0.5f;
  (void)item;
  gfx_cor(r, 0.0f, GFX_TOK_RGB(NV_C_GLASS_SOLID), alpha);
  if (moderna) {
    static const float pos[3] = { 0.0f, 0.45f, 0.62f };
    const unsigned v = NV_C_BG_NEUTRAL & ~255u, c = v | (unsigned)(anim_clamp(alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
    const unsigned lado[3] = { c, c, v };
    static const float posB[2] = { 0.6f, 1.0f };
    const unsigned base[2] = { v, c };
    if (r.w > 1200.0f) gfx_degrade(r, 0.0f, 1, 3, pos, lado);
    if (r.h > 700.0f) gfx_degrade(r, 0.0f, 0, 2, posB, base);
  }
  gfx_icone((GfxRect){ cx - 20.0f, cy - 35.0f, 40.0f, 40.0f }, "aj_image-off",
            GFX_TOK_RGB(NV_C_GLASS_FG_4), GFX_TOK_A(NV_C_GLASS_FG_4) * alpha);
  { TxtLinha t = txt_linha(TXT_PAPEL_CAPTION, "Arte indisponível", GFX_TOK_BYTES(NV_C_GLASS_FG_5), 255);
    txt_desenhar_alpha(t, cx - (float)t.w * 0.5f, cy + 17.0f, GFX_TOK_A(NV_C_GLASS_FG_5) * alpha); }
}

// A HOME CARREGANDO (M2): a pagina abriu pelo teto do arranque e as fileiras
// ainda estao a caminho. Duas fileiras de esqueleto no lugar delas — a primeira
// deitada, a segunda em cartaz —, com a mesma luz dos cartoes que carregam.
static int homeCarregando(void) { return nFileiras < 1 && layout_tv_ativo() && desc_montando(); }
static void desenhaFileirasEsqueleto(float y0, float a) {
  const float x0 = homeConteudoX(), vao = (float)NV_SP_BLOCKS;
  const int din = layoutHome() == HOME_LAYOUT_DINAMICA;
  float y = y0;
  if (a <= 0.003f) return;
  for (int f = 0; f < 2 && y < NV_TELA_H; f++) {
    const float w = din ? 640.0f : f ? 212.0f : 419.0f, h = din ? 360.0f : f ? 322.0f : 236.0f;
    if (!din) {
      gfx_cor((GfxRect){ x0, y, 260.0f, 28.0f }, (float)NV_R_BADGE / 28.0f, GFX_TOK_RGB(NV_C_GLASS_SOLID), a);
      y += 52.0f;
    }
    for (float x = x0; x < NV_TELA_W; x += w + vao) {
      GfxRect c = { x, y, w, h };
      gfx_esqueleto(c, (float)NV_R_CARD / h, GFX_TOK_RGB(NV_C_GLASS_SOLID), a);
      gfx_anel(c, (float)NV_R_CARD / h, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
    }
    y += h + 60.0f;
  }
}

static void desenhaArteAusente(GfxRect r, float raio, const CatItem *item,
                               float alpha) {
  gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G,
          NV_COR_ESQUELETO_B, alpha);
  TxtLinha estado = txt_linha_corta(TXT_CAPTION, "Arte indisponível",
                                    184, 188, 198, 255, r.w - 32.0f);
  float centro = r.y + r.h * 0.5f;
  txt_desenhar_alpha(estado, r.x + (r.w - estado.w) * 0.5f,
                     centro - estado.h * 0.5f - (item && item->titulo[0] ? 8.0f : 0.0f),
                     alpha * 0.9f);
  if (item && item->titulo[0]) {
    TxtLinha nome = txt_linha_corta(TXT_MINI, item->titulo,
                                    160, 165, 178, 255, r.w - 32.0f);
    txt_desenhar_alpha(nome, r.x + (r.w - nome.w) * 0.5f,
                       centro + 12.0f, alpha * 0.78f);
  }
}

// CARD CARREGANDO: a mesma superficie do esqueleto, com a luz passando
// (gfx_esqueleto) e so o nome do titulo — sem o aviso de indisponivel, que
// leria como quebrado algo que ainda esta a caminho.
static void desenhaCarregando(GfxRect r, float raio, const CatItem *item) {
  gfx_esqueleto(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G,
                NV_COR_ESQUELETO_B, 1.0f);
  if (item && item->titulo[0]) {
    TxtLinha nome = txt_linha_corta(TXT_MINI, item->titulo,
                                    160, 165, 178, 255, r.w - 32.0f);
    txt_desenhar_alpha(nome, r.x + (r.w - nome.w) * 0.5f,
                       r.y + (r.h - nome.h) * 0.5f, 0.78f);
  }
}

// Escolha de formato para cards. O helper arteDoItem acima informa se precisou
// usar poster como fallback; aqui a ordem visual do card continua explicita.
// ARTE DO CARD. A url que o catalogo guarda ja foi dimensionada para ele —
// subir para a versao grande aqui seria baixar 3840 px para desenhar 419.
static const char *arte_por_formato(const CatItem *item, int deitado) {
  if (!item) return NULL;
  // Deitado e a url guardada (w1280 no TMDB, 1920 no metahub) — o MESMO
  // arquivo que o heroi e o detalhe vao promover (artehero_url): um download
  // por titulo. O decode escalado (jpegrapido.c) faz o card custar pouco.
  // A FONTE ESCOLHIDA NOS AJUSTES VALE AQUI TAMBEM (22/09): antes o card lia
  // item->backdrop cru e "Background do hero" nunca chegava nele. Lido a cada
  // quadro, entao trocar o ajuste muda o card na volta a home, sem reiniciar.
  if (deitado) {
    const char *b = artehero_url_card_fonte(item, ajustes_hero_fonte(),
                                            ajustes_hero_arte_diferente());
    // ARTE EM PE NUM CARD DEITADO: alguns addons (a "AI for you" na C9,
    // 29/09) mandam o cartaz no lugar do fundo, e ele saia como uma faixa
    // estreita no meio do card escuro. Medido pelo arquivo ja decodificado:
    // mais alto que largo = cartaz; o metahub monta o fundo pelo IMDb.
    if (b) { float ap = tex_aspecto(b);
      if (ap > 0.0f && ap < 1.0f) { const char *m = artehero_url_metahub_fundo(item);
        if (m) return m; } }
    return posterprov_card_formato(item->origem, item->imdb, item->tmdb, item->tipo,
                                   b ? b : (item->poster[0] ? item->poster : NULL), 1);
  }
  // POSTER PERSONALIZADO (posterprov.h): so o cartaz retrato de card. Desligado
  // (padrao) ou sem id que o provedor entenda, devolve item->poster como veio.
  { const char *p = posterprov_card_addon(item->origem, item->imdb, item->tmdb, item->tipo, item->poster);
    if (p && p[0]) return p; }
  return item->backdrop[0] ? item->backdrop : NULL;
}

// ARTE DE TELA CHEIA, que e outra pergunta: o destaque desenha 1920 e por isso
// pede a versao grande da mesma arte (artehero.h).
//
// EPISODIO PRIMEIRO. Um item de "Continuar assistindo" de serie e um episodio,
// e o still dele e a unica imagem que diz onde a pessoa parou — a arte da serie
// e a mesma para as dez temporadas. Nem todo episodio tem still (o log da TV ja
// mostrou 404), entao a escolha e feita com tex_falhou: enquanto nao se sabe,
// pede-se o still; quando o cache diz que ele nao vem, cai na arte do titulo,
// uma vez e sem piscar.
static const char *arte_hero_do_item(const CatItem *item) {
  int fonte = ajustes_hero_fonte();
  int diferente = ajustes_hero_arte_diferente();
  // A ARTE ESCOLHIDA A MAO (#142) VENCE ATE O STILL DO EPISODIO: quem apontou
  // a foto na tela "Trocar arte" quer ve-la no destaque, e o still e regra
  // automatica. Tabela vazia = um retorno NULL, nada mais no quadro.
  { const char *esc = artehero_url_escolhida(item); if (esc) return esc; }
  // Ao escolher uma origem, o usuario esta pedindo a arte do titulo — nao o
  // still automatico do episodio. Automatico mantem o comportamento anterior,
  // inclusive o still de Continuar assistindo. A escolha entre fonte, card e
  // "outra arte" mora em artehero_url_destaque, que o detalhe tambem usa: os
  // dois tem de concordar, senao abrir o titulo troca a foto.
  if (fonte > 0) return artehero_url_destaque(item, fonte, diferente);
  const char *ep = artehero_url_episodio(item);
  // STILL PEQUENO NAO VAI AO DESTAQUE (#85, pokazideia: "backdrop pixelado
  // em alguns titulos de Continuar assistindo"). O metahub serve o still no
  // tamanho que a fonte tiver, e para varios episodios isso e 400 px — a
  // 1920 vira mosaico. Abaixo de 900 px de origem, o fundo do titulo.
  if (ep && !tex_falhou(ep)) {
    int w = tex_largura_fonte(ep);
    if (w == 0 || w >= 900) return ep;
  }
  return artehero_url_destaque(item, 0, diferente);
}

// `cat_item()` faz wrap para telas que percorrem listas circulares. A home nao
// pode usar esse contrato para resolver arte: indice stale vira ausencia, nunca
// outro titulo.
static const CatItem *cat_item_exato(int i) {
  int n = cat_n();
  if (i < 0 || i >= n) return NULL;
  return cat_item(i);
}

// A pasta art/ e acervo de reserva apenas no modo sem catalogo. Quando a rede
// publicou itens, nenhum arquivo generico pode ocupar o lugar de outro titulo.
// `deitado` 2 quer dizer TELA CHEIA (o destaque). 1 e o card deitado.
// `deitado`: 0 = cartaz em pe, 1 = deitado, 2 = destaque (tela cheia), 3 = card
// de "Continuar assistindo" (deitado, com o still do episodio quando a
// "Miniatura do episodio" — useEpisodeThumbnailsInCw — esta ligada). O 3 e o
// relato da Shield (teste 318.3): o ajuste existia sem nenhum chamador e o
// card mostrava sempre o fundo da serie. Still que o cache sabe que nao vem
// (404 do metahub) cai na arte do titulo, como no destaque.
static const char *arte_card_retomada(const CatItem *item) {
  if (item && ajustes_cw_thumb_episodio() && !strcmp(item->tipo, "series")) {
    CatItem copia = *item;
    ProxSugestao prox;
    const char *ep;
    // Match continuar_desenhar: a completed card advertises the next episode.
    if (item->progresso >= ajustes_cw_concluido()) {
      int idx = cat_indice_titulo(item->imdb, cat_indice_por_imdb(item->imdb));
      int nEps = 0;
      const CatEp *eps = idx >= 0 ? cat_episodios(idx, &nEps) : NULL;
      if (eps && prox_seguinte(item, eps, nEps,
                                  ajustes_cw_concluido(), (long long)time(NULL) * 1000LL, &prox)) {
        copia.temporada = prox.temporada;
        copia.episodio = prox.episodio;
      }
    }
    ep = artehero_url_episodio(&copia);
    if (ep && !tex_falhou(ep))
      return posterprov_card_formato(item->origem, item->imdb, item->tmdb, item->tipo, ep, 1);
  }
  return arte_por_formato(item, 1);
}
static const char *arte_por_identidade(int indice, int deitado) {
  const CatItem *item = cat_item_exato(indice);
  const char *arte = (deitado == 2) ? arte_hero_do_item(item)
                   : (deitado == 3) ? arte_card_retomada(item)
                                    : arte_por_formato(item, deitado);
  if (arte) return arte;
  if (cat_n() == 0 && indice >= 0) {
    if (!deitado && indice < nPst) return pst[indice];
    if (indice < nBd) return bd[indice];
  }
  return NULL;
}

// UM PASSO DO DESTAQUE, pela seta. Anuncia o desejo do mesmo jeito que o
// carrossel automatico: quem efetiva a troca continua sendo o desenho, quando a
// arte estiver pronta (ou quando a espera estourar). Assim o gesto tem a mesma
// resposta visual que a troca sozinha ja tinha, sem um segundo caminho.
static void heroPasso(int d) {
  int n = heroNLista();
  // O PASSO E NA POSICAO DENTRO DO CONJUNTO, e a arte vem do indice de
  // catalogo que mora nela: com a fonte "fileira escolhida" ou "sorteio" os
  // indices nao sao contiguos, e somar 1 ao indice andaria para um titulo que
  // nao esta na lista — e o contador da tela deixaria de bater com a arte.
  int pos = heroPosDe(heroIntencao());
  int alvo;
  if (pos < 0) pos = 0;
  alvo = heroIdxEm(pos + d);
  if (n <= 0 || alvo < 0) return;
  heroPendente = alvo;
  heroTempoInicio(alvo);
  // Sem repouso: aqui a pessoa DISSE qual titulo quer. O repouso de
  // NV_HERO_REPOUSO_MS existe para o foco que atravessa uma fileira, onde cada
  // passo e caminho e nao destino.
  heroPendenteEm = SDL_GetTicks() - NV_HERO_REPOUSO_MS;
  if (heroDesejado != alvo) heroDesejadoEm = SDL_GetTicks();
  heroDesejado = alvo;
  heroDirDesejado = d > 0 ? 1 : -1;
  // O carrossel automatico so volta a contar depois do intervalo inteiro: uma
  // troca sozinha logo depois do toque leria como "a TV ignorou o que eu fiz".
  heroTrocaEm = SDL_GetTicks() + NV_HERO_INTERVALO_MS;
  { const char *quente = arte_por_identidade(alvo, 2);
    if (quente) tex_arquivo(quente); }
}

// SEGURAR OK NUM CARTAO: o menu do titulo, e a fileira dele para o "Estilo da
// fileira". Continuar assistindo, o Top 10 (pilha ou numeral) e o destaque
// ficam com o visual proprio — nao passam chave, e o menu nao oferece forma.
// Pasta de colecao nao tem titulo: abre o menu so da fileira.
static void abrirMenuCartaz(void) {
  const Fileira *s;
  if (focoHero || foco.fileira < 0 || foco.fileira >= nFileiras) {
    ctx_fileira(NULL, NULL);
    ctx_dispensar_retomar(0);
    ctx_abrir(heroAtual);
    return;
  }
  s = &fileiras[foco.fileira];
  if (fileiraNoDica(s, foco.coluna)) return;
  if (sensefileira_eh(s->chave)) {
    ctx_abrir_filmenu(s->chave, s->titulo, "", 1);
    return;
  }
  if (!strcmp(s->chave, "library") && s->verTudo && foco.coluna == s->n) {
    ctx_abrir_filmenu(s->chave, s->titulo, "", 1);
    return;
  }
  if (s->tipo == FILEIRA_CATALOGOS ||
      (!strncmp(s->chave, CF_PREFIXO, strlen(CF_PREFIXO)) &&
       fileiraItemIndice(s, foco.coluna) < 0)) {
    // A pasta fixada conserva o menu de desafixar tambem com titulos locais.
    int fixada = !strncmp(s->chave, CF_PREFIXO, strlen(CF_PREFIXO));
    char pinId[CF_ID_MAX] = "";
    const ColFolder *pf = !fixada && foco.coluna >= 0 && foco.coluna < s->n ? col_folder(s->folders[foco.coluna]) : NULL;
    if (pf) cf_pin_id_pasta(pf, pinId, sizeof pinId);
    ctx_abrir_filmenu(s->chave, s->titulo, fixada ? s->chave + strlen(CF_PREFIXO) : pinId,
                      s->tipo != FILEIRA_CATALOGOS);
    return;
  }
  if (s->tipo == FILEIRA_SOCIAL) {
    const char *ts = m6_social_titulo_fileira();
    const char *tit = (ts && ts[0]) ? ts : s->titulo;
    int idx = amigosfil_indice_cat(foco.coluna);
    if (amigosfil_convite() || m6_social_sem_atividade() || idx < 0 || !cat_item(idx)) {
      ctx_abrir_fileira(s->chave, tit);
      return;
    }
    ctx_fileira(s->chave, tit);
    ctx_dispensar_retomar(0);
    ctx_abrir(idx);
    return;
  }
  // A PILHA FECHADA nao e um titulo (sao ate seis num card so): como a pasta
  // de colecao, abre direto no estilo da fileira.
  if (s->tipo == FILEIRA_TOP10 && s->stackN) { ctx_abrir_fileira(s->chave, s->titulo); return; }
  // OS RANKINGS LEVAM "Estilo da fileira" desde que viraram escolha (#201):
  // ficavam de fora, e quem escolhia Ranking numerado ou empilhado no menu nao
  // tinha mais como voltar por ele — so pelos Ajustes. Continuar assistindo
  // segue fora: a forma dela e o estilo da retomada (Ajustes > Continuar).
  if (s->tipo == FILEIRA_CONTINUE || !strcmp(s->chave, "continue_watching")) {
    if (layout_tv_ativo()) {
      ctx_abrir_continuar(fileiraItemIndice(s, foco.coluna));
      return;
    }
    ctx_fileira(NULL, NULL);
  } else ctx_fileira(s->chave, s->titulo);
  // "Dispensar" so no cartao de "Retomar agora" (ctxmenu.h).
  ctx_dispensar_retomar(s->tipo == FILEIRA_RETORNO);
  ctx_abrir(fileiraItemIndice(s, foco.coluna));
}

static int foco_pode_pressao_longa(void) {
  // No destaque ha sempre um titulo do catalogo por tras, entao o menu do
  // cartaz vale ali como vale num card.
  if (focoHero) return cat_n() > 0;
  if (foco.fileira < 0 || foco.fileira >= nFileiras) return 0;
  const Fileira *s = &fileiras[foco.fileira];
  // Pasta de colecao: o menu e so o do estilo da fileira (ctx_abrir_fileira).
  if (s->tipo == FILEIRA_SOCIAL)
    return !m6_social_carregando() && foco.coluna >= 0 && foco.coluna < s->n;
  if (fileiraNoDica(s, foco.coluna)) return s->dicaFocavel && sensecard_abrir;   // segurar vira o card
  // Pilha fechada: so o estilo da fileira, entao so quando ela aceita forma.
  if (s->tipo == FILEIRA_TOP10 && s->stackN)
    return fil_estilos(s->chave, NULL, NULL, FIL_TIPO_N) > 0;
  if (s->verTudo && foco.coluna == s->n) return !strcmp(s->chave, "library");
  return foco.coluna >= 0 && foco.coluna < s->n;
}


static float alturaDe(TipoFileira t) {
  switch (t) {
    case FILEIRA_POSTER:
      return layoutHome() == HOME_LAYOUT_PADRAO
        ? escalaCartazPadrao() * NV_PAD_CARTAZ_H * gfx_poster_k()
        : escalaDoAjuste() * escalaPosterTelefone() * NV_CARD_H * gfx_poster_k();
    case FILEIRA_CONTINUE: return (layout_desktop_ativo() ? 169.0f : NV_DESTAQUE_H) * gfx_poster_k();
    case FILEIRA_DESTAQUE: return layoutHome() == HOME_LAYOUT_DINAMICA
                                ? NV_DIN_DEST_H * gfx_poster_k() : NV_DESTAQUE_EDITORIAL_H * gfx_poster_k();
    case FILEIRA_TOP10_NUM: return (NV_CARD_H * gfx_poster_k()) * escalaPosterTelefone();
    case FILEIRA_LINHA_TEMPO: return NV_CARD_H * gfx_poster_k();
    case FILEIRA_FICHA: return NV_CARD_H * gfx_poster_k() * (homeRetratoTelefone() ? 1.8f : 1);
    case FILEIRA_PALCO:    return (NV_CARD_H * gfx_poster_k()) * NV_PALCO_ESC;
    case FILEIRA_POSTER_GRANDE: return (NV_POSTER_G_H * gfx_poster_k());
    case FILEIRA_HEROI_DIVIDIDO: return divArteH();
    case FILEIRA_REDONDA:  return (NV_REDONDA_D * gfx_poster_k());
    case FILEIRA_HEROI:    return homeLarguraUtil() * NV_HEROI_ASPECT;
    case FILEIRA_LARGA:    return NV_DIN_LARGA_H * gfx_poster_k();
    case FILEIRA_DESTAQUE_QUADRADO: return NV_DESTAQUE_QUADRADO_H * gfx_poster_k();
    case FILEIRA_COLECAO: return 270.0f * gfx_poster_k();
    case FILEIRA_SERVICO: return 203.0f * gfx_poster_k();
    case FILEIRA_SOCIAL:
      if (ajustes_amigos_estilo() != 5 && amigosfil_convite()) return (NV_DESTAQUE_H + 76.0f) * gfx_poster_k();
      switch (ajustes_amigos_estilo()) {
        case 0: return (NV_DESTAQUE_H + 76.0f) * gfx_poster_k();
        case 1: return 320.0f * gfx_poster_k();
        case 2: return 410.0f * gfx_poster_k();
        case 3: return 112.0f * gfx_poster_k();
        case 4: return 376.0f * gfx_poster_k();
        default: return 240.0f * gfx_poster_k();
      }
    case FILEIRA_RETORNO: return 178.0f * gfx_poster_k();
    case FILEIRA_TOP10: return 320.0f * gfx_poster_k();
    case FILEIRA_CATALOGOS: return 203.0f * gfx_poster_k();
    default:               if (cartazPadrao())
                             return escalaCartazPadrao() * (NV_PAD_CARTAZ_H * gfx_poster_k());
                           return escalaDoAjuste() * escalaPosterTelefone() *
                             (ajustes_posteres_deitados() ? (NV_CARD_LAND_H * gfx_poster_k())
                                                          : (NV_CARD_H * gfx_poster_k()));
  }
}
static int temRotulo(TipoFileira t) {
  // O rotulo abaixo do poster so existe no poster EM PE. No card deitado o web
  // poe a legenda DENTRO da moldura (.home-poster-landscape-copy) e esconde o
  // bloco de fora (.home-poster-card.is-landscape .home-poster-copy{display:none}).
  // Split hero sem legenda sob os cartazes (prancha sa7Fh; dono, 14/12/2026).
  if (t == FILEIRA_HEROI_DIVIDIDO) return 0;
  if (t == FILEIRA_REDONDA) return 1;   // pessoa sem nome embaixo nao se reconhece
  return ajustes_rotulos_poster() && (t == FILEIRA_POSTER ||
         (t == FILEIRA_NORMAL && !ajustes_posteres_deitados()));
}
// O gap comum é 24px. Cards editoriais grandes precisam de 40px porque crescem
// 8% quando focados e, com o gap menor, quase encostam no vizinho.
static float gapDe(TipoFileira t) {
  // Espaco entre titulos (Ajustes): so o vao medido escala, nunca o xOffTipo. Os
  // cards grandes crescem 6% no foco, entao o vao deles nao desce de 24.
  float f = ajustes_espaco_titulos();
  if (t == FILEIRA_HEROI_DIVIDIDO) return NV_CARD_GAP;
  if (t == FILEIRA_FICHA) return 32.0f * f;
  if (t == FILEIRA_DESTAQUE || t == FILEIRA_DESTAQUE_QUADRADO) {
    float g = NV_CARD_GAP_GRANDE * f;
    return g < NV_CARD_GAP ? NV_CARD_GAP : g;
  }
  return NV_CARD_GAP * f + (t == FILEIRA_TOP10_NUM ? xOffTipo(t) : 0.0f);
}
// Passo vertical entre fileiras. `.home-modern-landscape-posters` aperta o
// `--home-row-gap` de 32 para 24 (components.css:6473) — a fileira deitada e
// mais baixa e o respiro do poster em pe sobraria nela.
static float fileiraGapBase(void);
// No M6 o vao vertical e do ESTILO (M6Medida.vaoV) e entra em alturaTotalFil.
static float fileiraGap(void) { return m6_ativo() ? 0.0f : fileiraGapBase() * ajustes_espaco_fileiras(); }
// O vao M6 obedece ao "Espaco entre fileiras" para MAIS, nunca para menos: o
// do estilo ja e o minimo da spec (LOTES.md, decisao 3: 24 px mais o
// crescimento do maior cartao, folga final em foco de pelo menos 24 px).
static float m6VaoFil(int r) {
  const float fator = ajustes_espaco_fileiras();
  return m6MedFil(r).vaoV * (fator > 1.0f ? fator : 1.0f);
}
static float fileiraGapBase(void) {
  // Padrao: o respiro largo entre secoes da home original do Nuvio (~100 px da
  // base dos cartoes ao titulo seguinte na captura do dono); o fundo e liso, e
  // e o vazio que separa uma fileira da outra.
  if (layoutHome() == HOME_LAYOUT_PADRAO) return NV_PAD_FILEIRA_GAP;
  // Dinamica: um vao so, mais justo, para caber mais fileiras em volta da do
  // meio (layout.h, NV_DIN_FILEIRA_GAP).
  if (layoutHome() == HOME_LAYOUT_DINAMICA) return NV_DIN_FILEIRA_GAP;
  return ajustes_posteres_deitados() ? NV_FILEIRA_GAP_LAND : NV_FILEIRA_GAP;
}
// Raio do card, em fracao do menor lado (o SDF do shader e normalizado). Este e
// o UNICO numero do card moderno que sai mesmo de `posterCardCornerRadiusDp`:
// 12dp x 2 = 24px, conferido no app rodando. A largura NAO sai de la (ver a
// nota em ajustes.h).
// O DIVISOR E A ALTURA, e isto foi conferido no shader, nao deduzido: em
// FS_SDF (gfx.c) o fragmento faz `p = (uv - 0.5) * vec2(asp, 1.0)` e
// `b = vec2(0.5*asp, 0.5) - r`, ou seja a meia-extensao vertical e sempre 0,5 e
// o `r` e medido contra ela. Dividir pelo MENOR LADO, como estava aqui, so
// acerta em retangulo mais largo que alto; num cartaz (retrato) o menor lado e
// a LARGURA, e pedir 24/largura sobre uma altura maior pedia um canto bem mais
// fechado que os 24 px que o comentario dizia garantir. O teto e metade da
// LARGURA medida na mesma escala, senao um retangulo mais largo que alto
// termina com canto reto na horizontal e redondo na vertical.
static float raioDe(float w, float h) {
  if (h <= 0.0f) return NV_RAIO_CARD;
  { float r = ajustes_raio_poster_px() / h;
    float teto = 0.5f * w / h;
    if (r > 0.5f)  r = 0.5f;
    if (r > teto)  r = teto;
    return r; }
}

// --- Profundidade dos cartoes (`cardDepth*`) ---------------------------------
// O web faz isto com dois pseudo-elementos sobre a arte: um brilho na borda de
// CIMA com opacidade `--card-depth-edge` e uma faixa clara e discreta —
// `--card-depth-sheen` — atravessando a parte alta do cartao. `--card-depth-
// coverage` engorda a banda da borda: `12 + round(18 * coverage)` px
// (layoutPreferences.js:181). Sao os mesmos tres numeros da tela de Ajustes.
// Faixa de informacao do CARD ABERTO — ver a chamada. `esc` e a escala de
// foco do card (as medidas seguem o card, nao a tela).
static void desenhaFaixaAberta(const CatItem *ci, int r, float px, float py,
                               float w, float h, float esc, float abre) {
  float pad = 34.0f * esc, ch = 34.0f * esc, gap = 10.0f * esc;
  float cx = px + w - pad, cy = py + h - pad - ch;
  float a = anim_suave((abre - 0.45f) / 0.55f);   // o conteudo entra com a largura pronta
  int delta = 0, novo = 0, temTend;
  // VEU SO NA METADE DE BAIXO, onde a faixa mora. Era o GFX_VEU do cartao
  // inteiro (base + esquerda de cima a baixo): o card aberto e o maior desenho
  // da home parada, e na C9 a fileira de cards grandes caia de 60 para 44 fps
  // so por ficar parada nele (29/09, clr=33 ms = GPU presa). Mesmo veu da
  // legenda do cartaz deitado: zero no topo do retangulo, raio convertido para
  // a altura dele.
  //
  // O RAIO E O DO CARD (raioDe), nao NV_RAIO_CARD: 0,055 da altura sao 19 px
  // no card aberto e o cartaz tem 24, entao os cantos de baixo do veu
  // passavam por fora da curva (MEDIDO em homelayouts_shot, 01/10/2026: ~50
  // px escurecidos fora do card). E o mesmo defeito do #144 no Continuar.
  gfx_veu_base((GfxRect){ px, py, w, h }, raioDe(w, h), NV_ABERTA_VEU_F,
               NV_ABERTA_VEU_A * abre);
  temTend = (r >= 0 && r < nFileiras)
          ? tend_delta(fileiras[r].chave, ci->imdb, &delta, &novo) : 0;

  // Da direita para a esquerda, cada chip devolve a largura que ocupou.
  // 1. Tendencia.
  if (temTend && (novo || delta != 0)) {
    char rot[24];
    float cr, cg, cb;
    TxtLinha l;
    if (novo) { ajustes_acento(&cr, &cg, &cb); snprintf(rot, sizeof rot, "%s", i18n("Novo")); }
    else if (delta > 0) { cr = 0.30f; cg = 0.78f; cb = 0.45f;
                          snprintf(rot, sizeof rot, "\xe2\x86\x91 %d", delta); }
    else { cr = 0.90f; cg = 0.36f; cb = 0.36f;
           snprintf(rot, sizeof rot, "\xe2\x86\x93 %d", -delta); }
    l = txt_linha(TXT_CAPTION, rot, 255, 255, 255, 255);
    { float bw = l.w + 22.0f;
      cx -= bw;
      gfx_cor((GfxRect){ cx, cy, bw, ch }, 0.5f, cr, cg, cb, 0.92f * a);
      { float lum = 0.2126f * cr + 0.7152f * cg + 0.0722f * cb;
        int c = lum > 0.55f ? 17 : 255;
        TxtLinha lt = txt_linha(TXT_CAPTION, rot, c, c, c, 255);
        txt_desenhar_alpha(lt, cx + 11.0f, cy + (ch - lt.h) * 0.5f, a); }
      cx -= gap; }
  }
  // 2. Classificacao etaria.
  if (ci->classificacao[0]) {
    TxtLinha l = txt_linha(TXT_CAPTION, ci->classificacao, 235, 235, 240, 255);
    float bw = l.w + 22.0f;
    cx -= bw;
    if (ajustes_vidro()) gfx_vidro_chip((GfxRect){ cx, cy, bw, ch }, 0.22f, 0.94f, a);
    else {
      gfx_cor((GfxRect){ cx, cy, bw, ch }, 0.22f, GFX_TOK_RGB(NV_C_HOME21_C_212429), 0.94f * a);
      gfx_rect((GfxRect){ cx, cy, bw, ch }, 0, GFX_ANEL, 0, 0.006f, 0, 0.22f, 1, 1, 1, 0.35f * a);
    }
    txt_desenhar_alpha(l, cx + 11.0f, cy + (ch - l.h) * 0.5f, a);
    cx -= gap;
  }
  // 3. Ano · temporadas (o `meta` do catalogo, ja formatado).
  if (ci->meta[0]) {
    TxtLinha l = txt_linha(TXT_CAPTION, ci->meta, 226, 228, 233, 255);
    cx -= l.w;
    txt_desenhar_alpha(l, cx, cy + (ch - l.h) * 0.5f, 0.95f * a);
    cx -= gap + 4.0f;
  }
  // 4. IMDb + nota (o selo do heroi, na mesma escala).
  // Sem ID nao ha como atribuir a nota ao IMDb; em itens `tmdb:` a nota pode
  // ser do TMDB e o rotulo amarelo seria enganoso. O restante da faixa segue
  // independente e continua aparecendo quando existe.
  int imdbRating = imdbnota_obter(ci->imdb, ci->nota, !strcmp(ci->tipo,"series"));
  if (imdbRating > 0) {
    float bw = badge_imdb_largura(imdbRating);
    float xMin = px + pad + (ci->logo[0] ? w * 0.34f : 0.0f);
    float badgeX = cx - bw;
    // O logo ocupa a esquerda da mesma faixa. Se os outros chips consumirem
    // todo o espaço, omitir o par é melhor que atravessar o logo ou o canto
    // arredondado do card.
    // No meio da abertura o cartao alarga e passa a caber: o selo acende, nao pula.
    static char donoSelo;
    float cabe = foco_vivo(&donoSelo, (int)((uintptr_t)ci >> 4), badgeX >= xMin);
    if (cabe > 0.004f) {
      cx = badgeX;
      badge_imdb(cx, cy + (ch - BADGE_H) * 0.5f, imdbRating, 0, a * cabe);
    }
  }
  // 5. Progresso em andamento: fio na base, dentro do raio do card.
  if (ci->progresso > 0 && ci->progresso < 90) {
    float fx = px + pad, fw = w - pad * 2, fy = py + h - 12.0f * esc, fh = 4.0f;
    float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
    gfx_cor((GfxRect){ fx, fy, fw, fh }, 0.5f, 1, 1, 1, 0.22f * a);
    // Anda do valor anterior ate o novo, como no Continuar (revela.h).
    float prog = revela_progresso(ci->imdb, ci->temporada, ci->episodio,
                                  (float)ci->progresso, SDL_GetTicks());
    gfx_cor((GfxRect){ fx, fy, fw * prog / 100.0f, fh }, 0.5f, ar, ag, ab, a);
  }
}

// ZERO. MEDIDO no app web (sessao logada, perfil do dono): o card em foco tem
// `transform: none`, `scale: none` e o mesmo getBoundingClientRect do card ao
// lado — 212x322 nos dois, mesma linha, mesmo topo. A escala de 9% e o
// levantamento de 8px vinham das tabelas de Top Shelf do tvOS, e nao desta
// interface. Eram eles que faziam o card focado subir 22px e encostar no titulo
// da fileira, que fica 15px acima dos cards (titulo 518..549, cards em 564).
//
// O foco no web se marca por um ANEL de 2px `#f5f5f5` desenhado por dentro e
// por fora da arte (box-shadow inset + outset), com o card mantendo a caixa.
//
// E POR ISSO QUE O CRESCIMENTO VOLTOU AMARRADO AO ANEL, e nao solto: com a
// borda ligada o card mantem a caixa, como na referencia; com a borda
// DESLIGADA o foco perderia a unica marca que tinha, entao quem marca passa a
// ser o tamanho. Pedido do dono: "vamos deixar ele crescer ao focar quando
// tirar o contorno". As duas coisas nunca acontecem juntas.
//
// 8%, e o teto vem da medida que ja estava escrita aqui: o titulo da fileira
// fica 15 px acima dos cards, o crescimento e simetrico em torno do centro, e
// um poster de 322 px sobe metade de 322*0,08 = 12,9 px. Os 9% do tvOS subiam
// 14,5 px e era isso que encostava no titulo.
static float escalaDe(TipoFileira t) {
  if (m6_ativo()) return FOCO_ZOOM;   // todos os estilos
  // O cartão Herói já é a fileira inteira: crescer no foco o tiraria da
  // tela. Quem diz que ele está em foco é o anel, como no redondo.
  if (t == FILEIRA_HEROI || t == FILEIRA_FICHA) return 0.0f;
  // 8 % em todo cartaz (D1, dono, 30/12/2026); a prancha MM6l2 dizia 7 %.
  return layout_desktop_ativo() ? .025f : FOCO_ZOOM;
}
// --- MEDIDA POR FILEIRA, e nao por tipo -------------------------------------
//
// O tipo continua dando a FORMA (proporcao e medida base, tudo medido no app
// web); a fileira acrescenta o fator de tamanho que a pessoa escolheu em
// Ajustes -> Fileiras da Home. Sao duas coisas: mudar a forma troca 2:3 por
// 16:9, mudar o tamanho mantem a proporcao.
//
// O gap NAO entra na escala de proposito. Ele foi dimensionado para caber o
// crescimento do foco (a nota em gapDe), e um respiro que encolhe junto com o
// card faz dois cards grandes se encostarem exatamente quando um deles cresce.
// O TETO DOS 4:3 MAIORES POR LAYOUT. Na Moderna e no Padrao com destaque a
// fileira em foco fica SEMPRE no mesmo Y (a nota em alvoY), embaixo do
// destaque: o 4:3 grande (608 px) MEDIDO na captura saia ~110 px pela base da
// tela, com o foco nele. Ali o maior vira o que cabe ate a base, e o medio fica
// no meio do caminho — os tres continuam diferentes. A Dinamica centra a
// fileira em foco e o grande cabe inteiro (captura), sem teto. O 4:3 de sempre
// (fator 1) nunca passa por aqui.
#define NV_43_FOLGA_BASE 24.0f
static float limita43(float fator, float e) {
  float hMax, eMax, teto;
  if (fator <= 1.0f || layoutHome() == HOME_LAYOUT_DINAMICA) return e;
  hMax = NV_TELA_H - (topoFileiras() + HOME_CAB_H) - NV_43_FOLGA_BASE;
  // O foco cresce para BAIXO no 4:3 (cardY), e o anel fica por fora.
  hMax = hMax / (1.0f + escalaDe(FILEIRA_DESTAQUE_QUADRADO))
;
  eMax = hMax / (NV_DESTAQUE_QUADRADO_H * gfx_poster_k());
  if (eMax < 1.0f) eMax = 1.0f;
  teto = fator >= fil_tipo_fator(FIL_TIPO_DESTAQUE_QUADRADO_G)
       ? eMax : 1.0f + (eMax - 1.0f) * 0.5f;
  return e > teto ? teto : e;
}
// A MEDIDA DO CARD DA FILEIRA DE COLECAO: a do estilo escolhido (a mesma
// larguraDe/alturaDe do catalogo, com a pasta no lugar do cartaz) ou, em
// Automatico, a da forma que a conta deu a pasta (medidaColecao).
static void medidaCol(const Fileira *f, float *w, float *h) {
  if (f->estiloCol != FILEIRA_CATALOGOS) { *w = larguraDe(f->estiloCol); *h = alturaDe(f->estiloCol); }
  else medidaColecao(f->forma, w, h);
}

// O MESMO TETO DO 4:3 MAIOR para o Pôster grande: na Moderna e no Padrao a
// fileira em foco fica sempre no mesmo Y, embaixo do destaque, e um card mais
// alto que a base da tela cortaria a sinopse — a informação que só esta
// fileira tem. Na Dinamica a fileira em foco e centrada e cabe inteira (o
// mesmo motivo pelo qual limita43 nao pega la).
static float limitaPosterG(float e) {
  float hMax;
  if (layoutHome() == HOME_LAYOUT_DINAMICA) return e;
  hMax = NV_TELA_H - (topoFileiras() + HOME_CAB_H) - NV_43_FOLGA_BASE;
  hMax = hMax / (1.0f + escalaDe(FILEIRA_POSTER_GRANDE))
;
  return e * (NV_POSTER_G_H * gfx_poster_k()) > hMax ? hMax / (NV_POSTER_G_H * gfx_poster_k()) : e;
}
// A fileira do Pôster grande, ou a pasta vestida dele. A pasta so entra nos
// tamanhos novos (fator > 1): o M de sempre nao muda de medida.
static int fileiraPosterG(int r) {
  return r >= 0 && r < MAX_FIL && (fileiras[r].tipo == FILEIRA_POSTER_GRANDE ||
         (fileiras[r].tipo == FILEIRA_CATALOGOS && fileiras[r].fator > 1.0f &&
          fileiras[r].estiloCol == FILEIRA_POSTER_GRANDE));
}
// O maior nao cabe mais ALTO que o M na Moderna/Padrao (o teto acima: o M ja
// encosta na base), entao o que o teto tira da altura volta na LARGURA, ate
// 30%. Sem teto (Dinamica) o fator e 1 e o cartao segue 3:4.
static float alargaPosterG(int r) {
  float e0, k;
  if (!fileiraPosterG(r) || fileiras[r].fator <= 1.0f || homeRetratoTelefone()) return 1.0f;
  e0 = fileiras[r].escala > 0.05f ? fileiras[r].escala : 1.0f;
  k = e0 / limitaPosterG(e0);
  return k > 1.3f ? 1.3f : k;
}
static float escalaFil(int r) {
  float e = (r >= 0 && r < MAX_FIL) ? fileiras[r].escala : 0.0f;
  e = e > 0.05f ? e : 1.0f;
  // O teto dos 4:3 maiores vale tambem para a fileira de colecao vestida de
  // 4:3: o card e o mesmo do catalogo.
  if (r >= 0 && r < MAX_FIL && fileiras[r].fator > 1.0f &&
      (fileiras[r].tipo == FILEIRA_DESTAQUE_QUADRADO ||
       (fileiras[r].tipo == FILEIRA_CATALOGOS &&
        fileiras[r].estiloCol == FILEIRA_DESTAQUE_QUADRADO)))
    e = limita43(fileiras[r].fator, e);
  if (fileiraPosterG(r)) e = limitaPosterG(e);
  if (homeRetratoTelefone() && r >= 0 && r < MAX_FIL) {
    float w = larguraDe(fileiras[r].tipo);   /* grupos do Top 10 tem a largura do tipo (14/12/2026) */
    if (fileiras[r].tipo == FILEIRA_CATALOGOS) { float h; medidaCol(&fileiras[r], &w, &h); }
    float limite = (homeLarguraUtil() - xOffTipo(fileiras[r].tipo)) * 0.9f;
    if (w > 0.0f && e * w > limite) e = limite / w;
  }
  return e;
}
static int m6FileiraAtiva(int r) {
  if (!m6_ativo()) return 0;
  TipoFileira t = fileiras[r].tipo;
  // O Herói e o Herói dividido viram fileiras M6 só na Dinâmica (o catálogo
  // rSH1B é dela); na Moderna e no Padrão eles já viram Pôster na
  // sincronização (m6TipoEfetivo). Palco e Ficha seguem no desenho clássico.
  if (m6_dinamica() && (t == FILEIRA_HEROI || t == FILEIRA_HEROI_DIVIDIDO)) return 1;
  return t != FILEIRA_PALCO && t != FILEIRA_FICHA && t != FILEIRA_HEROI && t != FILEIRA_HEROI_DIVIDIDO;
}
static float larguraFil(int r) {
  if (m6FileiraAtiva(r)) return m6MedFil(r).w;
  // 680 e a largura da PILHA do Top 10, que nao sai de larguraDe: ela e uma
  // fileira de um card so, com o ranking dentro. Estava repetida nos dois
  // lugares que mediam a fileira e agora esta num.
  float w = larguraDe(fileiras[r].tipo);   /* grupos do Top 10 (hSVrI), nao a pilha de 680 */
  if (fileiras[r].tipo == FILEIRA_CATALOGOS) { float h; medidaCol(&fileiras[r], &w, &h); }
  // O Tamanho (Compacto/Grande) nao entra no Herói: o cartão é a fileira
  // inteira, e 1,2 x a largura da tela não é um tamanho, é um corte.
  if (fileiras[r].tipo == FILEIRA_HEROI || fileiras[r].tipo == FILEIRA_HEROI_DIVIDIDO) return w;
  return w * escalaFil(r) * alargaPosterG(r);
}
static float alturaFil(int r) {
  if (m6FileiraAtiva(r)) return m6MedFil(r).h;
  float h = alturaDe(fileiras[r].tipo);
  if (fileiras[r].tipo == FILEIRA_CATALOGOS) { float w; medidaCol(&fileiras[r], &w, &h); }
  if (fileiras[r].tipo == FILEIRA_HEROI || fileiras[r].tipo == FILEIRA_HEROI_DIVIDIDO) return h;
  return h * escalaFil(r);
}
// Altura TOTAL que a fileira ocupa: a arte mais o bloco de rotulo, quando ele
// existe. Sem somar o rotulo aqui, a fileira seguinte sobe por cima do texto —
// foi o mesmo defeito que o titulo de fileira ja tinha tido sobre os cards.
// A Linha do tempo leva a faixa dos anos; o Palco, o nome do titulo do centro.
static float recuoRetomadaTV(void) {
  // O tamanho dos cartões é configurável. Em tamanho grande a fileira sobe
  // só o necessário para manter a base do cartão focado dentro da área segura.
  float base = ANC(NV_SHELF_TOP) + HOME_CAB_H + alturaFil(0) * (1.0f + HOME_CW_FOCO);
  return anim_clamp(NV_TELA_H - NV_SP_TV_SAFE - base, 0.0f, ANC(712.0f - NV_SHELF_TOP));
}
static float extraTipo(TipoFileira t) {
  return t == FILEIRA_LINHA_TEMPO ? NV_TEMPO_FAIXA_H : t == FILEIRA_PALCO ? 70.0f
       : t == FILEIRA_HEROI_DIVIDIDO ? NV_DIV_META_H
       : t == FILEIRA_TOP10_NUM ? NV_TOP10_ROTULO_H : 0.0f;
}
static float alturaTotalFil(int r) {
  if (m6FileiraAtiva(r)) {
    if (fileiras[r].tipo == FILEIRA_SOCIAL) return m6_social_altura_total(m6_dinamica());
    float h = m6MedFil(r).h;
    // Herói dividido: a fileira cobre o painel da ficha, mais alto que os
    // pôsteres (756x372 sobre cartões de 212x322).
    if (fileiras[r].tipo == FILEIRA_HEROI_DIVIDIDO) {
      float ph = M6_DIV_PAINEL_H * m6EscalaFil(r);
      if (ph > h) h = ph;
    }
    return h + m6VaoFil(r);
  }
  // Fileira de amigos: cartao de 236 mais as tres linhas (M5); o cabecalho
  // seguinte fica 384 px abaixo do topo dos cartoes (z1XtmW: 556 e 940).
  if (fileiras[r].tipo == FILEIRA_SOCIAL && layout_tv_ativo())
    return m6_social_altura_total(layoutHome() == HOME_LAYOUT_DINAMICA) - fileiraGap();
  if (r == 0 && retomadaInicialTV())
    return alturaFil(r) * (1.0f + HOME_CW_FOCO) + NV_SP_BLOCKS;
  int rotulo = temRotulo(fileiras[r].tipo) ||
    (fileiras[r].tipo == FILEIRA_CATALOGOS && fileiras[r].estiloCol == FILEIRA_REDONDA);
  return alturaFil(r) + (rotulo && fileiras[r].tipo != FILEIRA_HEROI_DIVIDIDO
                         ? NV_POSTER_COPY_H : 0.0f) + extraTipo(fileiras[r].tipo);
}
static float alfaFileiraHomeBase(int r, float y, float topo, float corte);
static float subidaTrecho(int r);
// ROW STYLE ABERTO: a previa e a fileira inteira, mesmo quando ela sobe acima do
// lugar de sempre para caber (o esvanecer do topo a apagava); as de cima saem.
static float alfaFileiraHome(int r, float y, float topo, float corte) {
  const float fade = alfaFileiraHomeBase(r, y, topo, corte), t = ctx_estilo_t();
  // So a fileira que muda fica: a de baixo apareceria cortada pela faixa dos estilos.
  return t <= 0.0f ? fade : r == foco.fileira ? fmaxf(fade, t) : fade * (1.0f - t);
}
static float alfaFileiraHomeBase(int r, float y, float topo, float corte) {
  // M6: a pilha subiu para o aviso de fim caber; a referencia do
  // esvanecer sobe junto (como corteFileiras), senao a ultima fileira em foco
  // passava de y 480 e apagava.
  if (m6_ativo()) topo -= m6SubidaAviso;
  float fade = anim_clamp((y - (topo - 80.0f)) / 80.0f, 0.0f, 1.0f);
  // Ao quadrado: o titulo da fileira que sobe passa por cima dos cartoes desta,
  // e na reta os dois textos ficavam a meio tom no mesmo lugar.
  if (subidaTrecho(r) > 0.0f) fade *= fade;
  if (m6_ativo() && !m6_dinamica()) {
    float passoV = HOME_CAB_H + alturaTotalFil(r) + fileiraGap();
    float alcance = fmaxf(passoV * 0.82f, 80.0f);
    fade = anim_clamp(1.0f + (y - topo) / alcance, 0.0f, 1.0f);
  }
  if (layoutHome() == HOME_LAYOUT_DINAMICA) {
    // FAIXA LIVRE NO TOPO (prancha FnOT8/JwtyQ; dono, 14/12/2026): a fileira
    // cujo titulo sobe acima de ~110 px some por inteiro em 80 px de rolagem.
    // Antes ela ficava cortada na borda, com o relogio por cima dos cartoes.
    // So os CARTOES contam (dono, 14/12/2026: "some a fileira de cima"): a
    // fileira fica inteira enquanto o topo dos cartoes nao entra na faixa do
    // topo (~100 px); o titulo pode subir alem dela antes disso.
    fade = anim_clamp((y + HOME_CAB_H - 100.0f) / 60.0f, 0.0f, 1.0f);
    // A FILEIRA EM FOCO NUNCA APAGA (dono, 25/12/2026): com o Row style aberto um
    // estilo alto sobe a fileira para dentro da faixa e ela sumia como "sem foco".
    if (r >= 0 && r < MAX_FIL) fade = fmaxf(fade, anim_clamp(animFocoFil[r], 0.0f, 1.0f));
  }
#ifdef NV_TOUCH_UI
  if ((layout_rolagem_livre() && toqueLivreY) || homeRetratoTelefone())
    fade = anim_clamp((y + HOME_CAB_H + alturaTotalFil(r) - corte) / 80.0f, 0.0f, 1.0f);
#endif
  return fade;
}
// A FILEIRA DE CIMA SOBE POUCO E DEVAGAR. Ela so aparecia nos ultimos 80 px da
// rolagem: subindo, a faixa das fileiras ficava vazia ~270 ms e o titulo entrava
// depois da mola quase parada. Os mesmos 80 px de esvanecer agora cobrem 3/4
// do passo, entao a de cima ja acende enquanto a de baixo desce.
#define HOME_SUBIDA 80.0f
static float subidaTrecho(int r) {
  if (m6_ativo() || layoutHome() == HOME_LAYOUT_DINAMICA || layout_rolagem_livre() || r < 0 || r >= nFileiras) return 0.0f;
  float trecho = (HOME_CAB_H + alturaTotalFil(r) + fileiraGap()) * 0.75f;
  return trecho > HOME_SUBIDA ? trecho : 0.0f;
}
static float subidaFileira(int r, float y, float topo) {
  float trecho = subidaTrecho(r), off = topo - y;
  if (trecho <= 0.0f || off <= 0.0f) return y;
  const float lenta = off < trecho ? topo - off * HOME_SUBIDA / trecho : y + trecho - HOME_SUBIDA;
  // Com o trilho dos estilos aberto a fileira vai ate onde a rolagem pede.
  return r == foco.fileira ? anim_mistura(lenta, y, ctx_estilo_t()) : lenta;
}
// Quanto a fileira anda na tela por px de rolagem.
static float subidaFator(int r) {
  float trecho = subidaTrecho(r);
  return trecho > 0.0f && subidaAtiva[r] && !(r == foco.fileira && ctx_estilo_t() > 0.5f) ? HOME_SUBIDA / trecho : 1.0f;
}
static float passoFil(int r) {
  if (m6FileiraAtiva(r)) return m6MedFil(r).passo;
  // Fileira de colecao com estilo escolhido: o vao e o do estilo — os cards
  // grandes pedem o gap grande —, menos a faixa do numeral do ranking, que
  // nao existe para pasta. Nas DEMAIS fileiras o vao e o de sempre: o gapDe de
  // cada tipo ja traz o que ela pede (a faixa do numeral do Ranking numerado
  // entra no vao dos titulos, como sempre entrou).
  if (fileiras[r].tipo == FILEIRA_CATALOGOS) {
    TipoFileira e = fileiras[r].estiloCol;
    return larguraFil(r) + gapDe(e) - xOffTipo(e);
  }
  // PALCO: a vaga e do tamanho de um VIZINHO. O foco (maior) transborda para
  // os dois lados dela (palcoGeo); as vagas nunca andam com o foco.
  if (fileiras[r].tipo == FILEIRA_PALCO)
    return larguraFil(r) * NV_PALCO_VIZ + gapDe(FILEIRA_PALCO);
  return larguraFil(r) + gapDe(fileiras[r].tipo);
}
// One geometry for painting, scrolling, touch and the context-menu anchor.
static float fichaExtraW(int r) {
  return fmaxf(0, fminf(NV_FICHA_INFO_W * escalaFil(r) * gfx_poster_k(),
                        homeLarguraUtil() - larguraFil(r)));
}
static float fichaOffset(int r, int c) {
  float f = 0;
  for (int i = 0; i < c && i < fileiras[r].n; i++)
    f += anim_clamp(animFoco[r][i], 0, 1);
  return fichaExtraW(r) * f;
}
static float deslocamentoSlot(int r, int c) {
  const float passo = passoFil(r);
  if (m6_dinamica() && fileiras[r].tipo == FILEIRA_DESTAQUE && c > 0)
    return passo + (c - 1) * m6_medida(M6_RICO)->passo;
  float x = c * passo;
  // Herói dividido M6: a fila de pôsteres começa depois do painel da ficha.
  if (m6_dinamica() && fileiras[r].tipo == FILEIRA_HEROI_DIVIDIDO && m6FileiraAtiva(r))
    x += M6_DIV_PAINEL_W * m6EscalaFil(r) + M6_DIV_VAO;
  return x;
}
// #260: fileiras da Home clássica de TV.
// Índices, molas e pedidos de textura continuam em coordenadas lógicas.
static int homeRtlEnv = -1;   // -1: seguir o ajuste do perfil
static int homeRtl(void) {
  int rtl = homeRtlEnv < 0 ? ajustes_home_rtl() : homeRtlEnv;
  return rtl && layout_tv_ativo() && !m6_ativo();
}
static int fileiraRtl(int r) {
  return homeRtl() && r >= 0 && r < nFileiras;
}
static int heroBotoesTV(void) {
  return layout_tv_ativo() && ajustes_hero_acoes() && ajustes_hero_ligado();
}
static int heroDinamicoRtl(void) {
  return homeRtl() && (ajustes_home_layout() == HOME_LAYOUT_DINAMICA || heroBotoesTV());
}

// #797. O foco e a acao, nao a coluna: uma serie sem episodio pula Play.
enum { HB_PLAY, HB_TITULO, HB_LISTA, HB_N };
static struct {
  GfxRect alvo[HB_N];
  int foco, armado, indice, fonte, limite;
  char imdb[sizeof ((CatItem *)0)->imdb];
  unsigned revisao;
  HeroAcoes acoes;
} hb = { .indice = -1, .armado = -1 };

static int heroMoverBotao(int dir) {
  if (!heroBotoesTV()) return 0;
  for (int i = hb.foco + dir; i >= 0 && i < HB_N; i += dir) {
    if (hb.alvo[i].w > 0) {
      hb.foco = i;
      // Mexer nos botoes e navegacao manual como a seta de titulo: o carrossel
      // para. Se ele virasse com o foco em Ver titulo/Minha lista, o foco cairia
      // em Assistir de OUTRA obra e o OK reproduziria o titulo errado.
      heroAutoDesligado = 1;
      bt_seta(homeRtl() ? -dir : dir);
      return 1;
    }
  }
  return 0;
}

static void heroConfirmarBotao(void) {
  HomeItem it;
  if (hb.armado != hb.foco || hb.indice != heroAtual || !hb.alvo[hb.foco].w ||
      !home_item_focado(&it) || it.indice != heroAtual) return;
  const CatItem *ci = cat_item_exato(heroAtual);
  if (!ci || strcmp(ci->imdb, hb.imdb)) return;
  int fonte = ajustes_fonte_biblioteca();
  HeroAcoes a = hero_acoes_tv(ci, 1, 1, fonte, ajustes_cw_concluido());
  if (hb.foco == HB_TITULO) pedidoAbrir = 1;
  else if (hb.foco == HB_PLAY) pedidoTocar = a.reproducao != HERO_SEM_PLAY;
  else if (a.biblioteca && fonte == hb.fonte && a.biblioteca == hb.acoes.biblioteca &&
           ilhasalvar_perguntar && ilhasalvar_executar) {
    int entrar = a.biblioteca == HERO_SALVAR;
    if (!ilhasalvar_perguntar(ci, entrar)) {
      ilhasalvar_executar(ci, entrar);
      if (biblioteca_alternar_lista) biblioteca_alternar_lista(heroAtual);
    }
  }
}

// Para elementos com desenho próprio, espelhe o retângulo já dimensionado.
static float fileiraTelaX(int r, float x, float w) {
  return fileiraRtl(r) ? homeConteudoX() + homeConteudoDireita() - x - w : x;
}

static float homeFileiraX(int r, int c) {
  return homeConteudoX() + deslocamentoSlot(r, c) - scrollX[r] + bordaX(r)
       + (fileiras[r].tipo == FILEIRA_FICHA ? fichaOffset(r, c) : 0);
}

// ROLAGEM DA DINAMICA. `off` e a soma das fileiras acima da `r`: a rolagem que a
// ancora em NV_DIN_TOPO_FIL. A tela sempre comeca numa fileira inteira: a
// anterior a do foco quando as duas cabem (OrpmB, nPzN0: a em foco fica no meio
// e a lista rola por baixo), senao a propria. Centrar pela altura deixava a de
// cima cortada, ela apagava inteira e sobrava um vao no alto (dono, 23/12). No
// fim da lista vale a primeira fileira que ja mostra a ultima com
// NV_DIN_FOLGA_BASE embaixo (a folga e a do aviso de "cabem mais fileiras").
#define HOME_AVISO_DY    30.0f    // da base da ultima fileira ao aviso de fim
#define HOME_AVISO_FOLGA 140.0f   // aviso de duas linhas ate a margem segura
#define DIN_FOLGA_FOCO   40.0f    // da base da fileira em foco a borda da tela
static float dinRolagemTopo(int r, float off) {
  float total = 0.0f, s, sMax;
  int i;
  if (r < 0 || r >= nFileiras) return off;
  if (m6_dinamica()) {
    if (r == 0 && ajustes_hero_ligado() && m6FileiraAtiva(r)) return 0.0f;
    const float ancora = r == 1 && fileiras[0].tipo == FILEIRA_CONTINUE && ajustes_hero_ligado()
                       ? 446.0f : M6_DIN_TOPO_LIVRE;
    return fmaxf(0.0f, topoFileiras() + off - ancora);
  }
  // Hero A keeps its approved heading anchor, including after changing rows.
  if (fileiras[r].tipo == FILEIRA_HEROI || fileiras[r].tipo == FILEIRA_HEROI_DIVIDIDO)
    return off + NV_DIN_TOPO_FIL - (fileiras[r].tipo == FILEIRA_HEROI ? 98.0f : 78.0f);
  for (i = 0; i < nFileiras; i++)
    total += HOME_CAB_H + alturaTotalFil(i) + (i ? fileiraGap() : 0.0f);
  // Com o aviso de fim na TV, a ultima fileira para acima dele (G93hW).
  const int fora = layout_tv_ativo() ? desc_catalogos_fora() + cortadasPeloLimite : 0;
  sMax = ANC(NV_DIN_TOPO_FIL) + total -
         (NV_TELA_H - ANC(fora > 0 ? HOME_AVISO_FOLGA : NV_DIN_FOLGA_BASE));
  s = off;
  if (r > 0) {
    const float acima = HOME_CAB_H + alturaTotalFil(r - 1) + fileiraGap();
    if (ANC(NV_DIN_TOPO_FIL) + acima + HOME_CAB_H + alturaTotalFil(r) <= NV_TELA_H - DIN_FOLGA_FOCO)
      s = off - acima;
  }
  if (s > sMax) {
    float topo = 0.0f;
    for (i = 0; i < r && topo < sMax; i++) topo += HOME_CAB_H + alturaTotalFil(i) + fileiraGap();
    if (topo < s) s = topo;
  }
  if (s < 0.0f) s = 0.0f;
  return s;
}

// QUANTO O CARD EM FOCO PASSA DA CAIXA EM REPOUSO, pela DIREITA (#103).
//
// O alvo da rolagem horizontal media o card parado e somava so metade da
// escala de foco. Faltavam as outras duas parcelas, e o sintoma foi o da foto
// do issue: com o foco no fim da fileira o cartao cresce, encosta na borda e e
// cortado — a fileira nao anda o bastante para ele caber INTEIRO.
//
// As tres parcelas, nas mesmas contas que o desenho faz la embaixo:
//
//   ESCALA   lw*(esc-1)/2. Sao os 8% de escalaDe: num cartaz de 322 px, 12,9 px
//            de cada lado. VALE ZERO com a borda de foco ligada — la o foco se
//            marca pelo anel e o card nao cresce (ver escalaDe).
//
//   ABERTURA (w - lw*esc). Com `expandir_poster` o cartao em repouso vira 16:9
//            a partir do centro e, como o vizinho e EMPURRADO, o crescimento e
//            todo para a direita. Num cartaz de 322x483 o aberto mede
//            483*1,06*16/9 = 910 px contra 341 px fechados: 569 px de sobra,
//            CINCO VEZES os 104 px de NV_HOME_SAFE_RIGHT. Era esta a parcela
//            que faltava na foto — o card cortado la esta aberto, nao so
//            crescido.
//
//   ANEL     NV_ANEL_FOCO, 4 px POR FORA da arte, e so existe justamente
//            quando a escala vale zero. Com a conta antiga a fileira com borda
//            ligada reservava NADA.
//
// `abre` e o expAbre do quadro (0 fechado, 1 aberto) — entra como parametro em
// vez de ser lido do estatico para esta funcao ficar pura e o teste de layout
// conseguir cobrar o card aberto sem mexer no relogio da expansao.
static float sobraDireitaFoco(int r, float abre) {
  if (fileiras[r].tipo == FILEIRA_FICHA) return 0;
  float lw  = larguraFil(r);
  float esc = 1.0f + escalaDe(fileiras[r].tipo);
  float w   = lw * esc;
  if (abre > 0.0f)
    w += (alturaFil(r) * esc * NV_EXP_ASPECTO - lw * esc) * abre;
  return (w - lw * esc) * 0.5f + w * 0.5f - lw * 0.5f
;
}

// Alvo da rolagem horizontal da fileira `r` com a coluna `col` em foco, a
// partir da rolagem `atual`. Separada de home_atualizar porque e ELA que o
// #103 errava, e um teste sem janela nao consegue chamar o laco de atualizacao
// inteiro (ele arrasta trailer, sync e SDL atras de si).
static float alvoScrollFil(int r, int col, float atual, float abre) {
  float passo = passoFil(r);
  // M6: a fileira anda em passos inteiros e o foco para no slot K, deixando
  // pelo menos um cartao inteiro depois dele (A3hG4P/J04Sv3: o See all no
  // fim da fileira fica no slot 4 do Rico e no 5 do Pôster). O slot nao anda
  // com o foco: so a fileira.
  if (m6FileiraAtiva(r)) {
    const M6Estilo e = m6EstiloFil(r);
    const float esc = m6EscalaFil(r);
    const int nCol = fileiras[r].n + (fileiras[r].verTudo ? 1 : 0);
    int k = m6_colunas_antes_de_rolar_escala(e, esc);
    // Herói dividido: o painel da ficha é fixo e não rola. O slot seguro tem
    // de sair da largura que SOBRA depois dele; usando a largura inteira, os
    // pôsteres do meio/fim ficam escondidos atrás do painel ou fora da tela.
    if (fileiras[r].tipo == FILEIRA_HEROI_DIVIDIDO) {
      const M6Medida m = m6_medida_escala(e, esc);
      const float livre = (M6_X_DIR - M6_X) - (M6_DIV_PAINEL_W * esc + M6_DIV_VAO);
      k = (int)(livre / m.passo) - 2;
      if (k < 1) k = 2.0f * m.passo + m.w <= livre ? 1 : 0;
    }
    // Destaque grande: o 1o slot e o cartao largo (passo 707) e os demais
    // Ricos (312). Na medida larga a conta generica fecha em k = 0 e rolaria
    // a fileira ja no foco da coluna 1 — no xM67d o Destaque e os tres
    // primeiros Ricos cabem inteiros sem rolagem.
    if (m6_dinamica() && fileiras[r].tipo == FILEIRA_DESTAQUE) k = 3;
    // No fim, o segundo slot pode mostrar o foco e manter o anterior inteiro.
    if (k == 0 && col >= nCol - 1) {
      const M6Medida m = m6_medida_escala(e, esc);
      if (M6_X + m.passo + 0.5f * (m.w + m.fw) <= NV_TELA_W) k = 1;
    }
    (void)atual; (void)abre;
    float alvoM6 = col > k ? deslocamentoSlot(r, col - k) : 0.0f;
    // Herói dividido: o painel é fixo; a rolagem cobre só os pôsteres.
    if (alvoM6 > 0.0f && fileiras[r].tipo == FILEIRA_HEROI_DIVIDIDO)
      alvoM6 -= M6_DIV_PAINEL_W * esc + M6_DIV_VAO;
    return alvoM6 < 0.0f ? 0.0f : alvoM6;
  }
  float esq   = (float)col * passo;
  // Cartao de dica nao focavel (acao: nada) mora na coluna 0: ao voltar ao
  // primeiro cartaz (col 1), ancora em 0 para o cartao ficar inteiro a vista.
  if (fileiras[r].temDica && !fileiras[r].dicaFocavel && col == 1) esq = 0.0f;
  float dir   = (float)col * passo + larguraFil(r) + xOffTipo(fileiras[r].tipo);
  float util  = homeLarguraUtil();
  if (fileiras[r].tipo == FILEIRA_FICHA) {
    esq += fichaOffset(r, col);
    dir = esq + larguraFil(r) + (col < fileiras[r].n ? fichaExtraW(r) : 0);
  }
  // PALCO: a ficha a direita do foco entra na tela junto com ele.
  if (fileiras[r].tipo == FILEIRA_PALCO) {
    dir += NV_PALCO_INFO_VAO + NV_PALCO_INFO_W;
    if (fileiras[r].verTudo && col == fileiras[r].n - 1)
      dir += larguraFil(r) * NV_PALCO_VIZ + gapDe(FILEIRA_PALCO);
  }
  float folga = sobraDireitaFoco(r, abre);
  float alvo  = atual;
  // HERÓI DIVIDIDO: o card em foco É o painel; a fila ao lado dele começa no
  // PRÓXIMO título (o do foco sai dela, atrás do painel).
  if (fileiras[r].tipo == FILEIRA_HEROI_DIVIDIDO) return esq + passo;
  if (dir + folga - alvo > util) alvo = dir + folga - util;
  // A esquerda ganha a MESMA folga: sem ela o card em foco na primeira coluna
  // visivel apoia a caixa em repouso na margem e o que cresce (ou o anel) fica
  // por baixo da barra lateral. Na coluna 0 o alvo fica negativo e o corte
  // abaixo o devolve a zero, que e o inicio da fileira de sempre.
  if (esq - folga - alvo < 0.0f) alvo = esq - folga;
  if (alvo < 0) alvo = 0;
  return alvo;
}

// PALCO (#205): a geometria comprimida que o toque usa — os corpos moram
// la embaixo, junto do palcoGeo e do resto do Palco (em NV_TOUCH_UI ou no
// teste de layout, NV_TESTE_HOME).
#if defined(NV_TOUCH_UI) || defined(NV_TESTE_HOME)
static float palcoExtent(int r, int n);
static int palcoColunaEm(int r, float u);
#endif
#ifdef NV_TOUCH_UI
static float toqueHomeMaxY(void) {
  float fim = topoFileiras();
  for (int r = 0; r < nFileiras; r++)
    fim += HOME_CAB_H + alturaTotalFil(r) + (r + 1 < nFileiras ? fileiraGap() : 0.0f);
  return fmaxf(-empurraHero(), fim - NV_TELA_H + 48.0f);
}
static float toqueHomeMaxX(int r) {
  int n = fileiras[r].n + (fileiras[r].verTudo ? 1 : 0);
  float extra = r == expFileira ? fmaxf(0.0f, alturaFil(r) * NV_EXP_ASPECTO - larguraFil(r)) * expAbre : 0.0f;
  float util = homeLarguraUtil();
  if (fileiras[r].tipo == FILEIRA_FICHA) extra = fichaOffset(r, n);
  // PALCO: os cards se apinham ao redor do foco (palcoGeo) — o alcance segue
  // a extensao comprimida, senao sobra um vao morto no fim da rolagem.
  if (fileiras[r].tipo == FILEIRA_PALCO)
    return fmaxf(0.0f, palcoExtent(r, n) + extra - util);
  return fmaxf(0.0f, (n - 1) * passoFil(r) + larguraFil(r) + xOffTipo(fileiras[r].tipo) + extra - util);
}
static void toqueHeroCancelar(void) { memset(&toqueHero, 0, sizeof toqueHero); }

static void toqueHeroDeslocamentos(float largura, float *anterior, float *atual) {
  // The shader and title copy use the width drawn in this frame. It can
  // expand when a swipe moves focus from a row into the main hero.
  if (toqueHero.largura != largura) {
    toqueHero.largura = largura;
    if (toqueHero.estado == 2) {
      toqueHero.inicio = toqueHero.x;
      toqueHero.destino = toqueHero.confirmar ? -toqueHero.direcao * largura : 0;
      toqueHero.tempo = 0;
    }
  }
  *anterior = toqueHero.x / largura;
  *atual = *anterior + (toqueHero.direcao > 0 ? 1.0f : -1.0f);
}


static int toqueHeroVizinho(int direcao) {
  int pos = heroPosDe(toqueHero.origem), n = heroNLista();
  if (n < 2) return -1;
  if (pos < 0) return heroIdxEm(direcao > 0 ? 0 : n - 1);
  return heroIdxEm(pos + direcao);
}

static int toqueHeroValido(void) {
  const CatItem *origem = cat_item_exato(toqueHero.origem);
  const CatItem *alvo = cat_item_exato(toqueHero.alvo);
  return toqueHero.telaW == NV_TELA_W && toqueHero.telaH == NV_TELA_H &&
         origem && !strcmp(origem->imdb, toqueHero.imdb) &&
         (toqueHero.alvo < 0 || (alvo && !strcmp(alvo->imdb, toqueHero.alvoImdb) &&
                                toqueHeroVizinho(toqueHero.direcao) == toqueHero.alvo));
}

static void toqueHeroAtualizar(float dt, Uint32 agora, int oculto, int reduzido) {
  if (!toqueHero.estado) return;
  if (!telefoneui_ativo() || oculto || !ajustes_hero_ligado() || !toqueHeroValido()) {
    toqueHeroCancelar(); return;
  }
  heroUltTecla = agora;
  heroTrocaEm = agora + NV_HERO_INTERVALO_MS;
  if (toqueHero.estado != 2) return;
  toqueHero.tempo += fmaxf(0.0f, dt);
  float t = reduzido ? 1.0f : anim_clamp(toqueHero.tempo / .22f, 0.0f, 1.0f);
  toqueHero.x = anim_mistura(toqueHero.inicio, toqueHero.destino, anim_saida(t));
  if (t < 1.0f) return;
  if (toqueHero.confirmar && toqueHero.alvo >= 0) {
    // The pair already moved into place. Commit its identity once, without
    // starting another arrow animation or displaying the previous title's art.
    heroAnterior = toqueHero.origem;
    heroAtual = heroPendente = toqueHero.alvo;
    heroPendenteEm = agora;
    heroDesejado = -1; heroDirDesejado = 0;
    heroDesliza = 1.0f; heroDeslizaDir = 0;
    heroSai = 0.0f; heroEntra = 1.0f;
    heroTardeItem = heroAtual; heroTardeEm = toqueHero.desde;
  }
  toqueHeroCancelar();
}

static int toqueHeroRolar(const PonteiroRolagem *e) {
  if (!telefoneui_ativo()) { toqueHeroCancelar(); return 0; }
  if (e->fase == PONT_ROL_INICIO) {
    if (e->eixoY || toqueHero.estado || !ajustes_hero_ligado() ||
        heroVisivelToque() <= .25f || detail_aberto() || player_aberto() ||
        e->x < homeConteudoX() || e->x >= NV_TELA_W ||
        e->y < fmaxf(0.0f, heroArteRect.y) ||
        e->y >= fminf(NV_TELA_H, heroArteRect.y + heroArteRect.h) ||
        heroArteRect.w <= 0.0f || heroNLista() < 2) return 0;
    if (foco.fileira >= 0 && foco.fileira < nFileiras &&
        (fileiras[foco.fileira].tipo == FILEIRA_SOCIAL ||
         fileiras[foco.fileira].tipo == FILEIRA_CATALOGOS)) return 0;
    const CatItem *origem = cat_item_exato(heroAtual);
    if (!origem) return 0;
    toqueHero.estado = 1; toqueHero.origem = heroAtual; toqueHero.alvo = -1;
    toqueHero.largura = heroArteRect.w;
    toqueHero.telaW = NV_TELA_W; toqueHero.telaH = NV_TELA_H;
    toqueHero.desde = SDL_GetTicks();
    snprintf(toqueHero.imdb, sizeof toqueHero.imdb, "%s", origem->imdb);
    focoHero = 1; toqueFileira = -1;
    // Horizontal title movement keeps the page where the finger found it.
    // The vertical-gesture flag also fades the hero; that gesture has not begun.
    toqueHeroYPreso = 1; velY = 0;
    toqueHeroPaginaW = NV_TELA_W; toqueHeroPaginaH = NV_TELA_H;
    toqueHeroPaginaMin = -empurraHero(); toqueHeroPaginaMax = toqueHomeMaxY();
    heroDesejado = -1; heroDirDesejado = 0;
    heroPendente = heroAtual; heroPendenteEm = toqueHero.desde;
    heroSai = 0; heroEntra = 1; heroDesliza = 1;
    heroTrailerFade = 0;
    return 1;
  }
  if (!toqueHero.estado || e->eixoY) return 0;
  if (e->fase == PONT_ROL_CANCELAR || !toqueHeroValido()) {
    toqueHeroCancelar(); return 1;
  }
  if (e->fase == PONT_ROL_MOVER && toqueHero.estado == 1) {
    float x = anim_clamp(toqueHero.x + e->delta, -toqueHero.largura, toqueHero.largura);
    toqueHero.direcao = x < 0 ? 1 : -1;
    toqueHero.alvo = toqueHeroVizinho(toqueHero.direcao);
    const CatItem *alvo = cat_item_exato(toqueHero.alvo);
    if (alvo) {
      snprintf(toqueHero.alvoImdb, sizeof toqueHero.alvoImdb, "%s", alvo->imdb);
      toqueHero.x = x;
    } else {
      toqueHero.alvo = -1;
      // At either end, show a small elastic pull and return to this title.
      toqueHero.x = anim_clamp(x, -.10f * toqueHero.largura, .10f * toqueHero.largura);
    }
    return 1;
  }
  if (e->fase == PONT_ROL_SOLTAR && toqueHero.estado == 1) {
    float distancia = fabsf(toqueHero.x) / toqueHero.largura;
    float velocidade = e->velocidade * (toqueHero.x < 0 ? -1.0f : 1.0f);
    toqueHero.confirmar = toqueHero.alvo >= 0 &&
                         (distancia >= .20f || (distancia >= .035f && velocidade >= .65f));
    toqueHero.inicio = toqueHero.x;
    toqueHero.destino = toqueHero.confirmar ? -toqueHero.direcao * toqueHero.largura : 0;
    toqueHero.tempo = 0; toqueHero.estado = 2;
  }
  // The hero owns its snap. It never uses the list's inertial scrolling.
  return e->fase != PONT_ROL_INERCIA;
}

static int toqueHomeRolar(const PonteiroRolagem *input) {
  const PonteiroRolagem *e=input;
#ifdef NV_DESKTOP_UI
  PonteiroRolagem local=*input;
  float scale=gfx_escala();
  local.x/=scale;local.y/=scale;local.delta/=scale;local.velocidade/=scale;
  e=&local;
#endif
  if (!layout_rolagem_livre()) { toqueHomeLimpar(); toqueHeroCancelar(); return 0; }
  if (!layout_desktop_ativo() && (toqueHero.estado || (e->fase == PONT_ROL_INICIO && !e->eixoY))) {
    int capturado = toqueHeroRolar(e);
    if (capturado || toqueHero.estado) return capturado;
  }
  if (e->fase == PONT_ROL_INICIO) {
    float y = topoFileiras() - scrollY;
    float topoToque = layout_desktop_ativo() ? NV_DESKTOP_TOOLBAR_H : heroCompactoTelefone() ? 132.0f : corteFileiras();
    float direita = homeRetratoTelefone() ? homeConteudoDireita() : NV_TELA_W;
    if (e->x < homeConteudoX() || e->x >= direita || e->y < topoToque || e->y >= NV_TELA_H || nFileiras < 1) return 0;
    toqueFileira = -1;
    if (!e->eixoY) {
      for (int r = 0; r < nFileiras; r++) {
        float h = HOME_CAB_H + alturaTotalFil(r);
#ifdef NV_DESKTOP_UI
        GfxRect hit=desktopRowRect[r];
        if (e->y >= hit.y && e->y < hit.y+hit.h) { toqueFileira = r; break; }
#else
        if (e->y >= y && e->y < y + h) { toqueFileira = r; break; }
#endif
        y += h + fileiraGap();
      }
      if (toqueFileira < 0) return 0;
      if (fileiras[toqueFileira].tipo == FILEIRA_SOCIAL && !amigosfil_rolagem(input)) return 0;
#ifdef NV_DESKTOP_UI
      if (fileiras[toqueFileira].tipo != FILEIRA_SOCIAL && e->delta > 0 && scrollX[toqueFileira] <= .5f) return 0;
#endif
      toqueLivreX[toqueFileira] = 1; velX[toqueFileira] = 0.0f;
      memset(&bordaFil[toqueFileira], 0, sizeof bordaFil[toqueFileira]);
    }
    toqueLivreY = 1; toqueHeroYPreso = 0; velY = 0.0f;
    memset(&bordaPag, 0, sizeof bordaPag);
    return 1;
  }
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float *s, antes, minimo, maximo;
    if (e->eixoY) { s = &scrollY; minimo = -empurraHero(); maximo = toqueHomeMaxY(); }
    else {
      if (toqueFileira < 0 || toqueFileira >= nFileiras) return 0;
      if (fileiras[toqueFileira].tipo == FILEIRA_SOCIAL) return amigosfil_rolagem(input);
      s = &scrollX[toqueFileira]; minimo = 0.0f; maximo = toqueHomeMaxX(toqueFileira);
    }
    antes = *s; *s = layout_scroll_delta(*s, e->delta, minimo, maximo);
#ifdef NV_DESKTOP_UI
    ponteiro_scroll_offset(e->eixoY?-1:toqueFileira,-1,*s);
    if(getenv("NUVIO_DESKTOP_FRAME_LOG")) {
      printf("[desktop-offset] axis=%c row=%d delta=%.4f offset=%.4f\n",e->eixoY?'y':'x',toqueFileira,e->delta,*s);fflush(stdout);
    }
#endif
    return fabsf(*s - antes) > 0.001f;
  }
  if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) {
    if (!e->eixoY && toqueFileira >= 0 && toqueFileira < nFileiras && fileiras[toqueFileira].tipo == FILEIRA_SOCIAL)
      amigosfil_rolagem(input);
    toqueFileira = -1;
  }
  return 1;
}
// O controle retoma da parte visivel, sem devolver a pagina ao foco que ficou
// fora da tela durante o gesto. Tocar um card continua escolhendo aquele card.
static void toqueHomeRetomarFoco(void) {
  if (!layout_rolagem_livre()) { toqueHomeLimpar(); return; }
  if (toqueLivreY && nFileiras > 0) {
    float y = topoFileiras() - scrollY, melhor = 1e9f;
    int escolhido = foco.fileira;
    for (int r = 0; r < nFileiras; r++) {
      float h = HOME_CAB_H + alturaTotalFil(r);
      float d = fabsf(y + h * 0.5f - (corteFileiras() + NV_TELA_H) * 0.5f);
      if (d < melhor) { melhor = d; escolhido = r; }
      y += h + fileiraGap();
    }
    focoHero = 0; foco.fileira = escolhido;
    foco.coluna = foco.colunaLembrada[escolhido];
  }
  for (int r = 0; r < nFileiras; r++) if (toqueLivreX[r] && foco.nColunas[r] > 0) {
    int c = fileiras[r].tipo == FILEIRA_PALCO
          ? palcoColunaEm(r, scrollX[r] + homeLarguraUtil() * 0.35f)
          : (int)((scrollX[r] + homeLarguraUtil() * 0.35f) / passoFil(r));
    if (fileiras[r].tipo == FILEIRA_FICHA) {
      float u = scrollX[r] + homeLarguraUtil() * .35f;
      c = 0;
      while (c + 1 < foco.nColunas[r] &&
             homeFileiraX(r, c + 1) - homeConteudoX() + scrollX[r] <= u) c++;
    }
    if (fileiras[r].tipo == FILEIRA_SOCIAL) { c = foco.colunaLembrada[r]; amigosfil_retomar_foco(&c); }
    if (c >= foco.nColunas[r]) c = foco.nColunas[r] - 1;
    if (c < 0) c = 0;
    foco.colunaLembrada[r] = c;
    if (foco.fileira == r) foco.coluna = c;
  }
  toqueHomeLimpar();
}
#endif

static float homeScrollYPasso(float alvo, float dt, int reduzido, float aviso) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo() && toqueHeroYPreso) {
    float minimo = -empurraHero(), maximo = toqueHomeMaxY();
    if (toqueHeroPaginaW != NV_TELA_W || toqueHeroPaginaH != NV_TELA_H ||
        toqueHeroPaginaMin != minimo || toqueHeroPaginaMax != maximo) {
      scrollY = anim_clamp(scrollY, minimo, maximo);
      toqueHeroPaginaW = NV_TELA_W; toqueHeroPaginaH = NV_TELA_H;
      toqueHeroPaginaMin = minimo; toqueHeroPaginaMax = maximo;
    }
    return scrollY;
  }
  if (layout_rolagem_livre() && toqueLivreY)
    return layout_scroll_assentar(scrollY, -empurraHero(), toqueHomeMaxY(), dt);
#endif
  float novo = anim_mola2_reduzida(&velY, scrollY, alvo, dt, NV_MOLA2_SCROLL, reduzido);
  // So o trecho alem do repouso normal da ultima fileira move a coluna.
  // Na volta o foco ja mudou: desconta da subida o que a mola percorreu
  // neste quadro, ate zerar. Sem segunda mola nem salto na troca de foco.
  if (aviso > 0)
    m6SubidaAviso = anim_clamp(novo - (alvo - aviso), 0, aviso);
  else if (m6SubidaAviso > 0)
    m6SubidaAviso = reduzido || !m6_ativo() || m6_dinamica() || alvo >= scrollY
                  ? 0 : fmaxf(0, m6SubidaAviso + (novo - scrollY));
  return novo;
}

// FilTipo (escolha em Ajustes) -> TipoFileira (forma que o desenho conhece).
// A traducao vive aqui porque este e o unico arquivo que sabe o que cada forma
// mede; fileiras.h nao pode incluir home.h sem fechar um ciclo de headers.
static TipoFileira tipoDaEscolha(int t) {
  switch (t) {
    case FIL_TIPO_CARTAZ:   return FILEIRA_POSTER;
    case FIL_TIPO_DESTAQUE: return FILEIRA_DESTAQUE;
    // Os tres tamanhos sao a MESMA forma; o fator vem por fil_escala.
    case FIL_TIPO_DESTAQUE_QUADRADO:
    case FIL_TIPO_DESTAQUE_QUADRADO_M:
    case FIL_TIPO_DESTAQUE_QUADRADO_G: return FILEIRA_DESTAQUE_QUADRADO;
    case FIL_TIPO_COLECAO:  return FILEIRA_COLECAO;
    case FIL_TIPO_SERVICO:  return FILEIRA_SERVICO;
    case FIL_TIPO_RANKING:  return FILEIRA_TOP10_NUM;
    case FIL_TIPO_LARGA:    return FILEIRA_LARGA;
    case FIL_TIPO_LINHA_TEMPO: return FILEIRA_LINHA_TEMPO;
    case FIL_TIPO_FICHA:    return FILEIRA_FICHA;
    case FIL_TIPO_PALCO:    return FILEIRA_PALCO;
    case FIL_TIPO_REDONDA:  return FILEIRA_REDONDA;
    case FIL_TIPO_HEROI:    return FILEIRA_HEROI;
    // Os tres tamanhos sao a MESMA forma; o fator vem por fil_escala.
    case FIL_TIPO_POSTER_GRANDE:
    case FIL_TIPO_POSTER_GRANDE_P:
    case FIL_TIPO_POSTER_GRANDE_G: return FILEIRA_POSTER_GRANDE;
    case FIL_TIPO_HEROI_DIVIDIDO: return FILEIRA_HEROI_DIVIDIDO;
    // Fora da M6 o Rico e o Poster grande pequeno (arte, meta e sinopse;
    // pranchas JwtyQ/Tetvd; dono, 14/12/2026): FILEIRA_RICO so a M6 desenha.
    case FIL_TIPO_RICO:     return m6_ativo() ? FILEIRA_RICO : FILEIRA_POSTER_GRANDE;
    default:                return FILEIRA_TOP10;
  }
}

// "Forma dos cartoes" (Ajustes > Tela inicial > Cartoes) e o que Automatico quer dizer nas
// fileiras de titulos. As do app (Continuar, Amigos...) e as de colecao tem a forma delas.
static int formaDaFileira(const char *chave) {
  static const int F[8] = { FIL_TIPO_AUTO, FIL_TIPO_CARTAZ, FIL_TIPO_RICO, FIL_TIPO_POSTER_GRANDE, FIL_TIPO_COLECAO, FIL_TIPO_LARGA, FIL_TIPO_DESTAQUE_QUADRADO, FIL_TIPO_PALCO };
  const int t = fil_tipo(chave), o = fil_origem_de(chave);
  if (t != FIL_TIPO_AUTO) return t;
  return o == FIL_ORIGEM_CATALOGO || o == FIL_ORIGEM_SERVIDOR || farol_fileira(chave) ? F[ajustes_fil_forma()] : t;
}

// --- ONDE A PESSOA ESTAVA NA HOME -------------------------------------------
//
// DENTRO DA SESSAO, e so dentro dela. Ir ao detalhe e voltar, trocar de perfil,
// mexer em Ajustes ou receber mais um catalogo da rede devolve a pessoa a
// coluna e a rolagem em que ela estava; FECHAR O APP nao devolve nada, e as
// fileiras reabrem no primeiro cartaz.
//
// O defeito que isto conserta e o 2, e e o unico que sobrou:
// `colunaLembrada[]` MORRIA A CADA REPUBLICACAO. focus_iniciar faz
// `memset(f, 0, sizeof *f)`, e a remontagem so devolvia `fileira` e `coluna`.
// Depois de qualquer republicacao — catalogo da rede chegando (sao ~16 nos
// primeiros segundos), mudanca em Ajustes, fim de reproducao — descer e subir
// de fileira caia na coluna 0 em vez da coluna lembrada. E exatamente o defeito
// que o comentario no topo de focus.h diz que a estrutura existe para evitar.
//
// O QUE FOI EMBORA DAQUI, e por que nao volta (#95): havia um `home-pos.txt`
// que gravava a coluna e a rolagem de CADA fileira e as devolvia no arranque
// seguinte. O relato foi direto — "I would expect the row to start from the
// first tile again after restarting the app" — e nao ha meio-termo util: a
// unica coisa que aquele arquivo carregava era exatamente a coluna que o
// arranque tem de esquecer. Com ele foram tambem a guarda de "leitura pendente"
// espalhada pelo teclado e o relogio de repouso de 1,2 s que existia so para
// nao gravar um arquivo por movimento de D-pad — nao ha mais o que gravar.
//
// NAO ACRESCENTE UM AJUSTE para escolher entre as duas. O issue pede o
// comportamento, nao a opcao, e um interruptor aqui custaria de volta o arquivo
// inteiro (leitura, casamento por conjunto, gravacao em repouso) para servir o
// lado que ninguem pediu.
//
// A CHAVE, NUNCA O INDICE. `colunaLembrada[]` e `scrollX[]` sao indexados por
// INDICE de fileira, e o indice nao sobrevive a nada: a ordem sai de
// art/fileiras.txt e de Ajustes, uma fileira nova entra no meio, o limite corta
// o fim. Guardar por indice devolveria a coluna 11 de "Continuar assistindo"
// para dentro de "Oscars 2026". Toda linha aqui e casada por chave.

// Uma fileira, do jeito que a posicao a conhece. `scrollX` em INTEIRO de
// proposito: sub-pixel de rolagem nao e informacao — e o que sobreviveu do
// formato de texto que o arquivo tinha.
typedef struct { char chave[192]; char itemId[64]; char itemTipo[16]; int coluna; int scrollX; } HomePos;

// INSTANTANEO VIVO: tirado no comeco de sincronizarFileiras, devolvido no fim.
// E o que conserta o defeito acima. static e nao pilha pelo mesmo motivo do
// `arranjo` la embaixo: sao ~6,5 KB e a funcao ja carrega dois vetores desse
// porte. So o fio do desenho toca nisto.
static HomePos posViva[MAX_FIL];
static int     nPosViva;
static char    posVivaFoco[192];
static int     posVivaCol;
// F-03 (Sense): se a fileira do foco sumir (Desfazer tirou a recem-criada),
// o foco vai para a vizinha que estava logo abaixo dela e, sem essa, para a
// de cima — nao para o topo da Home.
static char    posVivaVizAbaixo[192], posVivaVizAcima[192];

static const HomePos *posAchar(const HomePos *t, int n, const char *chave) {
  int i;
  if (!chave || !chave[0]) return NULL;
  for (i = 0; i < n; i++) if (!strcmp(t[i].chave, chave)) return &t[i];
  return NULL;
}

// "Retomar agora" FICA DE FORA de tudo isto. Ela nao vem do catalogo: nasce de
// uma sessao interrompida nesta execucao (retomarIndice e static, nao e
// gravado) e some sozinha. Inclui-la no conjunto gravado faria o casamento
// falhar sempre que a pessoa fechasse o app logo depois de assistir a algo —
// justo a vez em que reabrir no mesmo lugar mais importa.
static int posIgnora(const char *chave) {
  return !chave[0] || !strcmp(chave, "last_session");
}

static void posCapturar(void) {
  int r, antigoN = nPosViva;
  HomePos antigo[MAX_FIL];
  char antigoFoco[192];
  memcpy(antigo, posViva, sizeof antigo);
  snprintf(antigoFoco, sizeof antigoFoco, "%s", posVivaFoco);
  nPosViva = 0;
  posVivaFoco[0] = 0;
  posVivaCol = 0;
  for (r = 0; r < nFileiras && nPosViva < MAX_FIL; r++) {
    HomePos *p;
    if (posIgnora(fileiras[r].chave)) continue;
    p = &posViva[nPosViva++];
    snprintf(p->chave, sizeof p->chave, "%s", fileiras[r].chave);
    // A coluna do foco e a MAIS NOVA das duas: colunaLembrada[r] so e escrita
    // quando o foco SAI da fileira r, entao para a fileira em foco ela esta
    // atrasada de uma travessia inteira.
    p->coluna  = (r == foco.fileira) ? foco.coluna : foco.colunaLembrada[r];
    // Para uma fileira que nao esta em foco, o ultimo ID conhecido e mais
    // confiavel que o indice: a publicacao incremental pode ja ter trocado o
    // bloco do catalogo quando este snapshot for capturado.
    { int a, idx = fileiraItemIndice(&fileiras[r], p->coluna);
      const CatItem *it = (idx >= 0 && p->coluna < fileiras[r].n) ? cat_item(idx) : NULL;
      p->itemId[0] = p->itemTipo[0] = 0;
      for (a = 0; a < antigoN; a++)
        // Keep the saved identity across publications, but refresh it after
        // navigation. See More is a synthetic tile with no catalogue ID.
        if (p->coluna < fileiras[r].n &&
            !strcmp(antigo[a].chave, p->chave) && antigo[a].itemId[0] &&
            antigo[a].coluna == p->coluna) {
          if (r != foco.fileira || !strcmp(antigoFoco, p->chave)) {
            snprintf(p->itemId, sizeof p->itemId, "%s", antigo[a].itemId);
            snprintf(p->itemTipo, sizeof p->itemTipo, "%s", antigo[a].itemTipo);
            break;
          }
        }
      if (!p->itemId[0] && it) {
        snprintf(p->itemId, sizeof p->itemId, "%s", it->imdb);
        snprintf(p->itemTipo, sizeof p->itemTipo, "%s", it->tipo);
      }
    }
    p->scrollX = (int)(scrollX[r] + 0.5f);
  }
  if (foco.fileira >= 0 && foco.fileira < nFileiras
      && !posIgnora(fileiras[foco.fileira].chave)) {
    snprintf(posVivaFoco, sizeof posVivaFoco, "%s", fileiras[foco.fileira].chave);
    posVivaCol = foco.coluna;
    posVivaVizAbaixo[0] = posVivaVizAcima[0] = 0;
    for (r = foco.fileira + 1; r < nFileiras; r++)
      if (!posIgnora(fileiras[r].chave)) {
        snprintf(posVivaVizAbaixo, sizeof posVivaVizAbaixo, "%s", fileiras[r].chave); break; }
    for (r = foco.fileira - 1; r >= 0; r--)
      if (!posIgnora(fileiras[r].chave)) {
        snprintf(posVivaVizAcima, sizeof posVivaVizAcima, "%s", fileiras[r].chave); break; }
  }
}

// Fileira e titulo sob o foco na ultima captura ("" sem identidade).
static void posItemEmFoco(char *chave, size_t nc, char *item, size_t ni) {
  snprintf(chave, nc, "%s", posVivaFoco);
  item[0] = 0;
  for (int k = 0; k < nPosViva; k++)
    if (posVivaFoco[0] && !strcmp(posViva[k].chave, posVivaFoco)) snprintf(item, ni, "%s", posViva[k].itemId);
}

static int primeiraFileiraNavegavel(void) {
  for (int r = 0; r < foco.nFileiras; r++)
    if (foco.nColunas[r] > 0) return r;
  return -1;
}

// Onde o Voltar ja nao tem para onde subir: o destaque ou, sem ele, o primeiro cartao.
static int focoNoTopo(void) {
  const int p = primeiraFileiraNavegavel();
  return focoHero || (semDestaqueTV() && p >= 0 && foco.fileira == p &&
                      foco.coluna <= fileiraColMin(&fileiras[p]));
}

// Restaura a chave somente quando tem cards. Se ficou vazia, usa a primeira
// fileira navegavel; sem nenhuma, conserva o destaque.
static char fm1FocoPend[192];
static void fm1Consumir(void);
static int posAplicarTabela(const HomePos *t, int n,
                            const char *chFoco, int colFoco) {
  int r, achou = -1;
  fm1Consumir();
  // F-01: com a fileira nova do Sense publicada, o foco vai ao 1o titulo dela.
  if (fm1FocoPend[0])
    for (r = 0; r < nFileiras; r++)
      if (!strcmp(fileiras[r].chave, fm1FocoPend) && foco.nColunas[r] > 0) {
        chFoco = fm1FocoPend; colFoco = 0; focoHero = 0;
        foco.colunaLembrada[r] = 0; scrollX[r] = 0.0f;
        break;
      }
  for (r = 0; r < nFileiras; r++) {
    const HomePos *p = posAchar(t, n, fileiras[r].chave);
    int c;
    if (!p) continue;
    c = p->coluna;
    // Durante a sessao o item e a identidade primaria: uma resposta
    // incremental pode inserir/remover cards dentro da mesma chave sem
    // deslocar o foco para outro titulo. Coluna continua sendo fallback para
    // o caso de o item ter saído legitimamente do catalogo.
    //
    // COLUNA 0 NAO SEGUE ITEM NENHUM (#95, "It's back" na 1.4.3). Fileira na
    // coluna 0 e fileira que ninguem andou: o lugar dela e o COMECO, qualquer
    // que seja o item que esteja la. Seguir o ID era o defeito: o arranque
    // monta primeiro com o cache (a lista de ontem) e depois com a rede, e o
    // primeiro item de ontem numa lista que reordena todo dia (Top 100,
    // tendencias) esta hoje na coluna 3 ou 4 — a coluna lembrada ia junto, e
    // descer ate a fileira caia no 3o/4o cartaz depois de reabrir o app.
    // Social cards can repeat a title across friends; matching itemId alone teleports backward across duplicates.
    if (fileiras[r].tipo != FILEIRA_SOCIAL && p->itemId[0] && p->coluna > 0) {
      int q;
      for (q = 0; q < fileiras[r].n; q++) {
        int idx = fileiraItemIndice(&fileiras[r], q);
        const CatItem *it = idx >= 0 ? cat_item(idx) : NULL;
        if (it && !strcmp(it->imdb, p->itemId) &&
            !strcmp(it->tipo, p->itemTipo)) { c = q; break; }
      }
    }
    // A fileira pode ter encolhido entre uma publicacao e outra, ou entre
    // ontem e hoje.
    if (c >= foco.nColunas[r]) c = foco.nColunas[r] - 1;
    if (c < fileiraColMin(&fileiras[r])) c = fileiraColMin(&fileiras[r]);
    foco.colunaLembrada[r] = c;
    scrollX[r] = (float)p->scrollX;
  }
  if (chFoco && chFoco[0])
    for (r = 0; r < nFileiras; r++)
      if (!strcmp(fileiras[r].chave, chFoco) && foco.nColunas[r] > 0) { achou = r; break; }
  if (achou >= 0) {
    int c = colFoco;
    const HomePos *pf = posAchar(t, n, chFoco);
    // Mesma regra de cima: o foco no primeiro cartaz fica no primeiro cartaz.
    if (fileiras[achou].tipo != FILEIRA_SOCIAL && pf && pf->itemId[0] && colFoco > 0) {
      int q;
      for (q = 0; q < fileiras[achou].n; q++) {
        int idx = fileiraItemIndice(&fileiras[achou], q);
        const CatItem *it = idx >= 0 ? cat_item(idx) : NULL;
        if (it && !strcmp(it->imdb, pf->itemId) &&
            !strcmp(it->tipo, pf->itemTipo)) { c = q; break; }
      }
    }
    if (c >= foco.nColunas[achou]) c = foco.nColunas[achou] - 1;
    if (c < fileiraColMin(&fileiras[achou])) c = fileiraColMin(&fileiras[achou]);
    foco.fileira = achou;
    foco.coluna  = c;
    foco.colunaLembrada[achou] = c;
    // `focoHero` NAO E DESLIGADO AQUI. Esta tabela e a da SESSAO, e ela e
    // reaplicada a cada uma das ~16 republicacoes do arranque: apagar o
    // destaque aqui faria a home sair dele sozinha assim que o segundo
    // catalogo chegasse da rede. Nada se perde — `foco` fica onde a tabela o
    // pos, e o primeiro toque para baixo cai la, com a fileira ja rolada.
  }
  if (achou < 0 && chFoco && chFoco[0] && t == posViva) {
    const char *viz[2] = { posVivaVizAbaixo, posVivaVizAcima };
    for (int v = 0; v < 2 && achou < 0; v++)
      if (viz[v][0])
        for (r = 0; r < nFileiras; r++)
          if (!strcmp(fileiras[r].chave, viz[v]) && foco.nColunas[r] > 0) {
            achou = r;
            foco.fileira = r;
            foco.coluna = foco.colunaLembrada[r];
            if (foco.coluna >= foco.nColunas[r]) foco.coluna = foco.nColunas[r] - 1;
            if (foco.coluna < 0) foco.coluna = 0;
            break;
          }
  }
  if (foco.fileira < 0 || foco.fileira >= foco.nFileiras ||
      foco.nColunas[foco.fileira] < 1) {
    int primeira = primeiraFileiraNavegavel();
    foco.fileira = primeira >= 0 ? primeira : 0;
    foco.coluna = 0;
    if (primeira < 0) focoHero = 1;
  }
  if (fm1FocoPend[0] && achou >= 0 && chFoco == fm1FocoPend) fm1FocoPend[0] = 0;
  return achou;
}

static void homeMarcarURL(const char *url, float largura) {
  if (!url || (strncmp(url, "http://", 7) && strncmp(url, "https://", 8))) return;
  tex_cache_marcar_larg(NV_CACHE_ARTE_GRUPO_HOME, url, largura, 1, 0);
}

static int referenciasArteFileira = -1, referenciasArteHero;
static void homeAtualizarReferenciasArte(void) {
  // Register one row per frame. Returning from Search must not pin every
  // row and every hero candidate synchronously on the event/draw thread.
  if (referenciasArteFileira < 0) return;
  int r = referenciasArteFileira, i;
  if (r == 0) cachearte_limpar_referencias_grupo(NV_CACHE_ARTE_GRUPO_HOME);
  if (r < nFileiras) {
    int limite = fileiras[r].n < 8 ? fileiras[r].n : 8;
    float largura = larguraFil(r);
    for (i = 0; i < limite; i++) {
      int idx = fileiraItemIndice(&fileiras[r], i);
      const CatItem *it = idx >= 0 ? cat_item(idx) : NULL;
      if (!it) continue;
      homeMarcarURL(posterprov_card_addon(it->origem, it->imdb, it->tmdb, it->tipo, it->poster), largura);
      homeMarcarURL(it->logo, largura * 0.65f);
      homeMarcarURL(it->backdrop, largura);
    }
    referenciasArteFileira++;
    return;
  }
  // Hero references also advance one candidate per frame.
  heroSetGarantir();
  if (referenciasArteHero < heroSetN) {
    homeMarcarURL(arte_por_identidade(heroSet[referenciasArteHero++], 2), NV_TELA_W);
    return;
  }
  referenciasArteFileira = -1;
  cachearte_estatisticas_pedir();
}

static char homeDirArte[512];

// NUVIO_UI_PREVIEW=1 (--slot teste): main.c pula desc_iniciar() e sync_iniciar()
// retorna sem login, entao reabrir a sessao (cat_cache_substituido + home_abrir_sessao)
// derrubava o catalogo do pacote e nunca publicava o progresso.txt local em
// "continue_watching". Restaura o catalogo local e projeta o progresso local sem rede.
static void homePreviewRestaurarLocal(void) {
  const char *prev = getenv("NUVIO_UI_PREVIEW");
  if (!prev || strcmp(prev, "1")) return;
  if (cat_n() == 0 && homeDirArte[0]) {
    if (!cat_ler_cache(homeDirArte)) cat_carregar(homeDirArte);
  }
  if (cat_n() > 0 && cat_n_fileiras() == 0) {
    CatFileira f;
    memset(&f, 0, sizeof f);
    snprintf(f.chave, sizeof f.chave, "preview_catalog");
    snprintf(f.titulo, sizeof f.titulo, "%s", i18n("Populares"));
    snprintf(f.tipo, sizeof f.tipo, "movie");
    f.ini = 0;
    f.n = cat_n();
    cat_republicar_fileiras(&f, 1);
  }
  if (!ajustes_cw_ligado()) return;
  for (int r = 0; r < cat_n_fileiras(); r++) {
    const CatFileira *cf = cat_fileira(r);
    if (cf && !strcmp(cf->chave, "continue_watching") && cf->n > 0) return;
  }
  ProgRegistro reg[40];
  int nr = prog_ler(reg, 40);
  if (nr <= 0) return;
  static CatItem cwLocal[24];
  int nCw = 0, pctMin = ajustes_cw_minimo(), pctMax = ajustes_cw_concluido();
  for (int i = 0; i < nr && nCw < 24; i++) {
    const ProgRegistro *p = &reg[i];
    if (!p->contentId[0] || p->durSeg < 60.0) continue;
    if (!prog_inicio_continuar(p, pctMin)) continue;
    int pct = (int)(p->posSeg * 100.0 / p->durSeg + 0.5);
    if (pct >= pctMax) continue;
    if (prog_removido_vence(p->contentId, p->lastWatchedMs) ||
        prog_oculto_vence(p->contentId, p->lastWatchedMs)) continue;
    int dup = 0;
    for (int j = 0; j < nCw; j++) {
      char b0[48];
      prog_content_id(b0, sizeof b0, cwLocal[j].imdb, NULL, NULL);
      if (!strcmp(b0, p->contentId)) { dup = 1; break; }
    }
    if (dup) continue;
    CatItem *it = &cwLocal[nCw];
    int idx = cat_indice_por_imdb(p->contentId);
    if (idx >= 0 && cat_item(idx)) *it = *cat_item(idx);
    else {
      memset(it, 0, sizeof *it);
      snprintf(it->imdb, sizeof it->imdb, "%s", p->contentId);
      snprintf(it->titulo, sizeof it->titulo, "%s", p->contentId);
      snprintf(it->tipo, sizeof it->tipo, "%s",
               p->tipo[0] ? p->tipo : (p->episodio > 0 ? "series" : "movie"));
    }
    it->temporada = p->temporada;
    it->episodio = p->episodio;
    it->progresso = pct < 1 ? 1 : pct;
    int rest = (int)((p->durSeg - p->posSeg + 59.0) / 60.0);
    it->restanteMin = rest > 0 ? rest : 0;
    nCw++;
  }
  if (nCw > 0) cat_trocar_continuar(cwLocal, nCw);
}

int home_iniciar(const char *dirArte) {
  const char *rtl = getenv("NUVIO_HOME_RTL");
  homeRtlEnv = rtl ? !strcmp(rtl, "1") : -1;
  snprintf(homeDirArte, sizeof homeDirArte, "%s", dirArte ? dirArte : "");
  extras_carregar(dirArte);
  col_carregar(dirArte);
  badges_carregar(dirArte);
  selospacote_dir_embutidos(dirArte);   // pacotes de selos embutidos (padrao + colorido)
  cat_carregar(dirArte);
  // O cache da ULTIMA sessao entra por cima do catalogo do pacote, antes de
  // qualquer rede. Se nao existir (primeira execucao) ou for de outra build,
  // segue-se com o do pacote, como sempre foi.
  // E com o texto/arte localizados que a sessao anterior ja buscou (#213): o
  // Continuar gravado no cache podia ter saido antes da traducao.
  if (cat_ler_cache(dirArte)) {
    desc_localizar_catalogo_cache();
    marco("catalogo do cache na tela");
  }
  homePreviewRestaurarLocal();
  carregaDir(dirArte, bd, &nBd, NULL);
  carregaDir(dirArte, pst, &nPst, "poster");
  if (!nBd) { printf("home: nenhum backdrop em %s\n", dirArte); return 0; }
  if (!nPst) { printf("home: sem posters retrato, Top 10 usara backdrop\n"); }

  // A HOME ABRE NO DESTAQUE. Era aqui que morava a nota dizendo que o hero e
  // informativo e que a navegacao comeca na primeira fileira — deixou de ser
  // verdade: ele recebe foco, anda para o lado e tem botao. A fileira 0
  // continua sendo o primeiro degrau ABAIXO dele, e posAplicarTabela desliga
  // este estado quando ha posicao de ontem para restaurar.
  focoHero = 1;
  int cols[MAX_FIL];
  for (int i = 0; i < nFileiras; i++)
    cols[i] = fileiras[i].n + (fileiras[i].verTudo ? 1 : 0);
  focus_iniciar(&foco, nFileiras, cols);
  // NADA E LIDO DO DISCO AQUI (#95). A home abre no destaque e cada fileira
  // abre no primeiro cartaz; o que a sessao lembra nasce em posCapturar, na
  // primeira remontagem.
  heroTrocaEm = SDL_GetTicks() + NV_HERO_INTERVALO_MS;
  printf("home: %d backdrops, %d posters, %d fileiras\n", nBd, nPst, nFileiras);
  return 1;
}

// Logical rows own vertical navigation, including rows outside the viewport.
// focus_mover restores the destination row's saved column.
static int focoVertical(int dy) {
  int moveu = focus_mover(&foco, 0, dy);
  if (moveu && foco.fileira >= 0 && foco.fileira < nFileiras) {
    int cMin = fileiraColMin(&fileiras[foco.fileira]);
    if (foco.coluna < cMin) {
      foco.coluna = cMin;
      foco.colunaLembrada[foco.fileira] = cMin;
    }
  }
  return moveu;
}

// O Back na fileira em foco com um grupo aberto: fecha o grupo e poe o foco no
// cartao dele. 1 = o Back foi consumido aqui.
static int m6VoltarGrupo(void) {
  if (focoHero || foco.fileira < 0 || foco.fileira >= nFileiras ||
      fileiras[foco.fileira].grupoAberto <= 0)
    return 0;
  Fileira *s = &fileiras[foco.fileira];
  int col = m6FecharGrupo(s);
  if (col < 0) return 0;
  foco.coluna = col;
  if (foco.fileira < FOCUS_MAX_FILEIRAS) {
    foco.colunaLembrada[foco.fileira] = col;
    foco.nColunas[foco.fileira] = s->n + (s->verTudo ? 1 : 0);
  }
  return 1;
}

static void home_evento_(const SDL_Event *e) {
  pedidoRelogio = 0;
  if (e->type == SDL_QUIT) { sair = 1; return; }
  if (sairModalAberto || sairP5.estado != M21_FECHADO) {
    int ativar = 0, voltar = 0;
    if (modal21_p5_evento(&sairP5, e, &ativar, &voltar)) {
      if (voltar) {
        sairModalAberto = 0;
      } else if (ativar) {
        if (sairFoco == 0) {
          modal21_p5_fechar(&sairP5);
          sairModalAberto = 0;
        } else {
          modal21_p5_fechar(&sairP5);
          sairModalAberto = 0;
          sair = 1;
        }
      }
      return;
    }
    if (e->type == SDL_KEYDOWN) {
      SDL_Keycode sk = e->key.keysym.sym;
      if (sk == SDLK_LEFT) sairFoco = 0;
      else if (sk == SDLK_RIGHT) sairFoco = 1;
    }
    return;
  }
  if (homevazio_ativo(nFileiras)) {
    if (homevazio_evento(e)) return;
    if (e->type == SDL_KEYDOWN) {
      SDL_Keycode k = e->key.keysym.sym;
      if (k == SDLK_LEFT || (k == SDLK_UP && ajustes_menu_topo())) { pedidoMenu = 1; return; }
      if (k == SDLK_UP) { pedidoRelogio = 1; return; }
      if (k == SDLK_DOWN || k == SDLK_RIGHT) return;
    }
  }
#ifdef NV_TOUCH_UI
  if (e->type == SDL_KEYDOWN && (!layout_desktop_ativo() || e->key.keysym.sym==SDLK_UP || e->key.keysym.sym==SDLK_DOWN ||
      e->key.keysym.sym==SDLK_LEFT || e->key.keysym.sym==SDLK_RIGHT)) {
    toqueHeroCancelar();
    toqueHomeRetomarFoco();
  }
#endif

  // MODO CINEMA: a primeira tecla devolve a UI (o trailer segue, como no
  // detalhe). Esquerda/direita/baixo NAO se perdem: sao navegacao, e o destaque
  // muda ou o foco desce mesmo — o trailer acaba junto e a UI ja esta voltando.
  // OK, Voltar e Cima so devolvem: nao abrem o titulo nem perguntam se sai sem
  // a pessoa ter visto a tela. (O KEYUP do OK que sobra e ignorado la embaixo:
  // okPressionando nao foi armado.)
  if (heroCinema.oculta && e->type == SDL_KEYDOWN && !e->key.repeat) {
    SDL_Keycode kc = e->key.keysym.sym;
    trailercinema_tecla(&heroCinema);
    if (kc != SDLK_LEFT && kc != SDLK_RIGHT && kc != SDLK_DOWN) return;
  }

  // SEGURAR O OK ABRE O MENU DO CARTAZ.
  //
  // O tempo so e conhecido quando a tecla SOBE, entao o KEYUP tem de ser visto
  // — e ele era descartado logo abaixo, junto com todo evento que nao fosse
  // KEYDOWN. A tela de titulo ja usa esta mesma medida (NV_HOLD_MS) para
  // separar "Reproduzir" de "escolher fonte".
  { SDL_Keycode kk = e->key.keysym.sym;
    int ehOk = (kk == SDLK_RETURN || kk == SDLK_KP_ENTER || kk == SDLK_SPACE);
    if (e->type == SDL_KEYDOWN && ehOk) {
      if (!okPressionando) {
        hb.armado = focoHero && heroBotoesTV() ? hb.foco : -1;
        if (hb.armado >= 0) bt_ok();
        okPressionando = 1;
        okLongDisparado = 0;
        okConsumirSoltura = 0;
        okDesde = SDL_GetTicks();
      }
      return;
    } else if (e->type == SDL_KEYUP && ehOk) {
      // SOLTAR SEM TER PRESSIONADO AQUI NAO E CLIQUE — a mesma guarda que
      // detail.c ja tem, e que faltava nesta tela.
      //
      // A barra lateral decide no KEYDOWN (menu.c: escolher()) e se fecha ali
      // mesmo. O KEYUP do MESMO toque chega quando menu_aberto() ja e 0, e o
      // roteador de app.c entao o entrega a home — que abria o card em foco.
      // Escolhendo "Trocar de usuário" no rodape o efeito era o do issue #8: o
      // app ia para a tela de perfis e, ao voltar para a home, o pedido de
      // abrir que ficou pendente disparava e "abria um filme aleatorio de
      // Continuar assistindo". Vale para todo item da barra, e o mesmo para o
      // OK que fecha qualquer folha desenhada acima da home.
      if (!okPressionando) { okDesde = 0; okHold = 0.0f; return; }
      if (okConsumirSoltura) {
        okConsumirSoltura = 0;
        okDesde = 0;
        okPressionando = 0;
        okHold = 0.0f;
        return;
      }
      Uint32 dur = ponteiro_ok_longo() ? NV_HOLD_MS : (okDesde ? SDL_GetTicks() - okDesde : 0);
      // O DESTAQUE RESPONDE AO OK ANTES DAS FILEIRAS. Toque curto abre a pagina
      // do titulo; segurar abre o menu do cartaz, como em qualquer card.
      if (focoHero) {
        okDesde = 0; okPressionando = 0; okLongDisparado = 0; okHold = 0.0f;
        if (dur >= NV_HOLD_MS) abrirMenuCartaz();
        else if (heroBotoesTV()) {
          farolAlvoLimpar();
          if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
          heroConfirmarBotao();
        } else if (layout_desktop_ativo()) {
          const CatItem *ci = cat_item_exato(heroAtual);
          farolAlvoLimpar();
          if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
          if (ci && (strcmp(ci->tipo, "series") || ci->episodio > 0)) pedidoTocar = 1;
          else pedidoAbrir = 1;
        } else {
          farolAlvoLimpar();
          if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
          pedidoAbrir = 1;
        }
        return;
      }
      int noVerTudo = (foco.fileira >= 0 && foco.fileira < nFileiras &&
                       fileiras[foco.fileira].verTudo &&
                       foco.coluna == fileiras[foco.fileira].n);
      okDesde = 0;
      okPressionando = 0;
      okLongDisparado = 0;
      okHold = 0.0f;
      if (foco.fileira < 0 || foco.fileira >= nFileiras) return;
      // Cartao de dica do Farol (P2, coluna 0): executa a acao tipada.
      if (fileiraNoDica(&fileiras[foco.fileira], foco.coluna)) {
        if (dur >= NV_HOLD_MS || sofaAtivoNaHome()) return;
        dicaSincronizarCache();
        if (sensecard_abrir) { dicaPrincipal(); return; }   // OK toca; segurar vira (dicaVerso)
        if (dicaCache.ativa && dicaCache.focavel) {
          FarolDicaExec ex = faroldica_executar(&dicaCache);
          if (ex.ok && (ex.tipo == FD_EXEC_ABRIR || ex.tipo == FD_EXEC_TOCAR)) {
            const CatItem *ci = ex.catIdx >= 0 ? cat_item_exato(ex.catIdx) : NULL;
            if (ci) farolsinal_origem(ci, FS_ORIGEM_FAROL);
            itemFoco.indice = ex.catIdx;
            itemFoco.rect   = temAncoraFoco ? ancoraFoco : (GfxRect){ 0, 0, 0, 0 };
            itemFoco.arte   = ex.catIdx >= 0 ? arte_por_identidade(ex.catIdx, 0) : NULL;
            itemFoco.titulo = ci ? ci->titulo : dicaCache.alvoTitulo;
            itemFoco.genero = ci ? ci->genero : NULL;
            itemFoco.meta   = ci ? ci->meta : NULL;
            publicarItemFoco();
            if (ex.tipo == FD_EXEC_TOCAR) {
              farolAlvoDefinir(&dicaCache, &ex);
              pedidoTocar = 1;
            } else {
              pedidoAbrir = 1;
            }
          } else if (ex.ok && ex.tipo == FD_EXEC_SALVAR) {
            dicaSalva = 1;
          }
        }
        return;
      }
      if(fileiras[foco.fileira].tipo==FILEIRA_TOP10 && fileiras[foco.fileira].stackN) {
        Fileira *s=&fileiras[foco.fileira];
        // M6 (hSVrI, LOTES.md): o OK abre SO o grupo em foco ("4–6"), no
        // primeiro titulo dele; fora do M6, a fileira inteira (issue #201).
        if (m6_ativo()) m6AbrirGrupo(s, foco.coluna * 3);
        else { s->n=s->stackN; s->stackN=0; s->verTudo=1; }
        foco.coluna=0;foco.colunaLembrada[foco.fileira]=0;
        foco.nColunas[foco.fileira]=s->n+1;
        return;
      }
      // A FILEIRA DE AMIGOS decide o proprio OK: rosto = perfil, cartao =
      // titulo, "+ Adicionar"/convite = tela de amigos ou o QR do celular.
      if(fileiras[foco.fileira].tipo==FILEIRA_SOCIAL) {
        if (dur >= NV_HOLD_MS) abrirMenuCartaz();
        else {
          amigosfil_ok(foco.coluna);
          if(amigosfil_pediu_ajustes())pedidoSocial=1;
        }
        return;
      }
      if (fileiras[foco.fileira].tipo == FILEIRA_CATALOGOS) {
        if (dur >= NV_HOLD_MS) abrirMenuCartaz();
        else if (foco.coluna >= 0 && foco.coluna < fileiras[foco.fileira].n) {
          vertudo_colecao(col_folder(fileiras[foco.fileira].folders[foco.coluna]));
        }
      } else if (noVerTudo) {
        if (!strcmp(fileiras[foco.fileira].chave, "library"))
          pedidoBiblioteca = 1;   // a Biblioteca e tela propria, nao catalogo
        else
          vertudo_abrir(fileiras[foco.fileira].base, fileiras[foco.fileira].catTipo,
                        fileiras[foco.fileira].catId, fileiras[foco.fileira].titulo);
      } else if (dur >= NV_HOLD_MS) {
        abrirMenuCartaz();
      } else if (fileiras[foco.fileira].tipo == FILEIRA_CONTINUE ||
                 fileiras[foco.fileira].tipo == FILEIRA_RETORNO ||
                 !strcmp(fileiras[foco.fileira].chave, "continue_watching") ||
                 !strcmp(fileiras[foco.fileira].chave, "upcoming_section")) {
        farolAlvoLimpar();
        if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
        if (ajustes_cw_ok_toca() && strcmp(fileiras[foco.fileira].chave, "upcoming_section"))
          pedidoTocar = 1;
        else pedidoAbrir = 1;
      } else {
        // Abrir pela fileira do Farol: a origem do Play mede se a
        // recomendacao serviu (farolsinal, secao 2.3). O item e o cartaz
        // em foco — o mesmo que home_pediu_abrir vai entregar.
        if (farol_fileira(fileiras[foco.fileira].chave)) {
          int idx = fileiraItemIndice(&fileiras[foco.fileira], foco.coluna);
          int colMot = foco.coluna - (fileiras[foco.fileira].temDica ? 1 : 0);
          const CatItem *ci = idx >= 0 ? cat_item(idx) : NULL;
          if (ci) {
            farolsinal_origem(ci, FS_ORIGEM_FAROL);
            if (farol_registrar_aberta)
              farol_registrar_aberta(fileiras[foco.fileira].chave, colMot, ci);
          }
        } else {
          if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
        }
        farolAlvoLimpar();
        pedidoAbrir = 1;
      }
      return;
    } }

  // VOLTAR LONGO NO CARTAO DE DICA (P2, coluna 0): dispensa a dica (avisodisp)
  // e ela nao volta. Toque curto preserva o Voltar normal da Home.
  { SDL_Keycode bk = e->key.keysym.sym;
    int ehBack = (bk == SDLK_ESCAPE || bk == SDLK_AC_BACK || bk == SDLK_BACKSPACE);
    int noDica = !focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
                 fileiraNoDica(&fileiras[foco.fileira], foco.coluna);
    if (e->type == SDL_KEYDOWN && ehBack && noDica) {
      if (!backPressionando) {
        backPressionando = 1;
        backLongDisparado = 0;
        backConsumirSoltura = 0;
        backDesde = SDL_GetTicks();
      }
      return;
    } else if (e->type == SDL_KEYUP && ehBack) {
      if (backConsumirSoltura) {
        backConsumirSoltura = 0; backPressionando = 0;
        backLongDisparado = 0; backDesde = 0;
        return;
      }
      if (backPressionando) {
        Uint32 dur = backDesde ? SDL_GetTicks() - backDesde : 0;
        backPressionando = 0; backLongDisparado = 0; backDesde = 0;
        if (noDica && dur >= NV_HOLD_MS && !sofaAtivoNaHome()) {
          faroldica_dispensar();
          dicaSincronizarCache();
          return;
        }
        if (!layout_desktop_ativo() && !focoNoTopo()) {
          focoHero = 1;
          foco.fileira = 0;
          foco.coluna = 0;
          foco.colunaLembrada[0] = 0;
          sairPerguntadoEm = 0;
        }
        return;
      }
    }
  }

  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  // M6 (hSVrI): com um grupo do ranking aberto, o Back fecha o grupo e volta
  // a pilha inteira, no cartao dele — antes de subir ao topo ou sair.
  if ((k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) && m6VoltarGrupo()) return;
#if defined(__APPLE__) || defined(NV_LINUX_DESKTOP)
  if (k == SDLK_q) { sair = 1; return; }
  if (layout_desktop_ativo() && (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE)) return;
#endif
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) {
    // DOIS DEGRAUS no layout de TV:
    //   1. Fora do destaque, Voltar sobe ate ele.
    //   2. No destaque, o primeiro Voltar arma o aviso por HOME_SAIR_MS (3 s);
    //      o segundo dentro da janela fecha no aparelho (ou via SDLK_AC_BACK).
    if (!focoNoTopo()) {
      focoHero = 1;
      foco.fileira = 0;
      foco.coluna = 0;
      foco.colunaLembrada[0] = 0;
      sairPerguntadoEm = 0;
      return;
    }
    if (layout_tv_ativo()) {
      home_sair_modal_abrir();
      return;
    }
    Uint32 agoraEv = SDL_GetTicks();
    if (! agoraEv) agoraEv = 1u;
    if (!sairPerguntadoEm || agoraEv - sairPerguntadoEm > HOME_SAIR_MS) {
      sairPerguntadoEm = agoraEv;
      return;
    }
#if defined(__APPLE__) || defined(NV_LINUX_DESKTOP)
    if (k == SDLK_AC_BACK) sair = 1;
    else sairPerguntadoEm = agoraEv;
#else
    sair = 1;
#endif
    return;
  }
  // O OK NAO AGE MAIS NO KEYDOWN. Abrir o titulo ali tornava o "segurar"
  // impossivel: quando a tecla subia, o detalhe ja estava aberto ha meio
  // segundo. Toda a decisao — abrir, "Ver tudo" ou menu do cartaz — mora no
  // KEYUP acima, que e o unico ponto que conhece a DURACAO.
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) return;
  heroUltTecla = SDL_GetTicks();
  // O DESTAQUE E UM DEGRAU ACIMA DA FILEIRA 0, e nao uma fileira do vetor: as
  // setas dele sao tratadas aqui e nao chegam ao focus_mover.
  if (focoHero) {
    const int rtl = heroDinamicoRtl();
    if (rtl && (k == SDLK_LEFT || k == SDLK_RIGHT))
      k = k == SDLK_LEFT ? SDLK_RIGHT : SDLK_LEFT;
    if ((k == SDLK_LEFT || k == SDLK_RIGHT) && heroMoverBotao(k == SDLK_RIGHT ? 1 : -1)) return;
    if (k == SDLK_RIGHT) { heroPasso(1); return; }
    if (k == SDLK_LEFT) {
      // A seta de retorno na primeira posição chama o menu
      // lateral. O destaque nao da a volta justamente para que essa saida
      // exista sempre no mesmo lugar.
      if (heroPosDe(heroIntencao()) <= 0) {
        if (!ajustes_menu_topo()) pedidoMenu = rtl ? HOME_MENU_RTL : 1;
        return;
      }
      heroAutoDesligado = 1;   // voltou um titulo: navega a mao, o carrossel para
      heroPasso(-1); return;
    }
    if (k == SDLK_DOWN) {
      if (foco.fileira < 0 || foco.fileira >= foco.nFileiras ||
          foco.nColunas[foco.fileira] < 1) {
        int primeira = primeiraFileiraNavegavel();
        if (primeira < 0) return;
        foco.fileira = primeira; foco.coluna = 0;
      }
      if (foco.fileira >= 0 && foco.fileira < nFileiras) {
        int cMin = fileiraColMin(&fileiras[foco.fileira]);
        if (foco.coluna < cMin) {
          foco.coluna = cMin;
          foco.colunaLembrada[foco.fileira] = cMin;
        }
      }
      hb.foco = HB_PLAY;
      focoHero = 0; return;
    }
    // Up reaches the top menu or focuses the clock until OK is pressed.
    if (k == SDLK_UP) {
      if (ajustes_menu_topo()) pedidoMenu = 1;
      else { pedidoRelogio = 1; anim_borda_bater(&bordaPag, -NV_BORDA_AMP); }
      return;
    }
  }
  const int rtl = (k == SDLK_LEFT || k == SDLK_RIGHT) && fileiraRtl(foco.fileira);
  if (rtl)
    k = k == SDLK_LEFT ? SDLK_RIGHT : SDLK_LEFT;
  // A FILEIRA DE AMIGOS ANDA POR DENTRO antes da home: direita entra nos
  // cartoes do rosto em foco, esquerda volta ao rosto (amigosfil.h).
  if (foco.fileira >= 0 && foco.fileira < nFileiras &&
      fileiras[foco.fileira].tipo == FILEIRA_SOCIAL) {
    int c = foco.coluna;
    if (amigosfil_tecla(k, &c)) {
      if (c != foco.coluna) {
        foco.coluna = c;
        if (foco.fileira < FOCUS_MAX_FILEIRAS) foco.colunaLembrada[foco.fileira] = c;
      }
      return;
    }
  }
  // Hero, friends and horizontal row scrolling own their arrows.
  if (k != SDLK_LEFT && k != SDLK_RIGHT && navigationMove(k)) return;
  if (k == SDLK_RIGHT) {
    // O `&&` aqui era um curto-circuito com efeito colateral: escrito como
    // `if (fileira == 0 && !focus_mover(...))`, o focus_mover so era chamado
    // NO HERO — em qualquer outra fileira a seta direita nao movia nada. Mover
    // primeiro, decidir depois.
    // Sem mover (ultimo cartao, ou o "Ver tudo"), a fileira bate na borda.
    if (!focus_mover(&foco, 1, 0) && foco.fileira < MAX_FIL)
      anim_borda_bater(&bordaFil[foco.fileira], NV_BORDA_AMP);
  } else if (k == SDLK_LEFT) {
  // Esquerda na primeira coluna chama o menu lateral, em QUALQUER fileira —
    // inclusive no hero. Antes o hero era excecao e usava a esquerda para
    // voltar um titulo no carrossel: quem chegava ali (voltando de outra tela,
    // por exemplo) nao tinha como abrir o menu sem antes descer. O carrossel
    // continua acessivel pela direita e pela troca automatica.
    // Por isso a esquerda nunca bate na borda: a coluna 0 e a porta do menu.
    int colMin = (foco.fileira >= 0 && foco.fileira < nFileiras)
               ? fileiraColMin(&fileiras[foco.fileira]) : 0;
    if (foco.coluna <= colMin) {
      if (!ajustes_menu_topo()) pedidoMenu = rtl ? HOME_MENU_RTL : 1;
      else if (foco.fileira < MAX_FIL) anim_borda_bater(&bordaFil[foco.fileira], -NV_BORDA_AMP);
      return;
    }
    if (!focus_mover(&foco, -1, 0) && foco.fileira < MAX_FIL)
      anim_borda_bater(&bordaFil[foco.fileira], -NV_BORDA_AMP);
  }
  else if (k == SDLK_DOWN)  focoVertical(1);
  else if (k == SDLK_UP && !focoVertical(-1)) {
    if (ajustes_hero_ligado() && cat_n() > 0) focoHero = 1;
    else if (ajustes_menu_topo()) pedidoMenu = 1;
    else pedidoRelogio = 1;
  }
}

// Reconstroi a lista a partir do catalogo. Chamada a cada quadro porque a
// descoberta roda noutro fio e pode trocar o catalogo a qualquer momento; sai
// cedo quando nada mudou, entao custa uma comparacao de inteiro.
static int filsAplicadas = -1;
// Assinatura das preferencias que MUDAM a lista de fileiras. Sem isto, desligar
// "Continuar assistindo" em Ajustes so valia depois que a rede trocasse o
// catalogo — a comparacao de `nCat` saia cedo e a fileira continuava na tela.
static int prefsAplicadas = -1;
static int assinaturaPrefs(int sofaAtivo) {
  return (ajustes_cw_ligado() ? 1 : 0)
       | (ajustes_cw_estilo() << 1)
       | (ajustes_posteres_deitados() ? 8 : 0)
       | (ajustes_rotulos_poster() ? 16 : 0)
       // A Ordenacao (issue #127): "Separar futuros" parte a fileira em duas
       // sem a descoberta publicar nada novo quando a lista ja e a mesma.
       | (ajustes_cw_ordem() << 5)
       // O layout muda a FORMA das fileiras (dinAtribuirTipos) e o tamanho do
       // destaque: escolher outro em Ajustes remonta a lista ao voltar.
       | (ajustes_home_layout() << 8)
       // Ligar/desligar o destaque decide se a primeira fileira vira vitrine
       // (vitrineNaPrimeira).
       | (ajustes_hero_ligado() ? 1 << 12 : 0)
       | (ajustes_ocultar_filmes_vistos() ? 1 << 13 : 0)
       | (ajustes_bib_home() ? 1 << 14 : 0)
       // O M6 (homem6.h) tambem depende do desktop e do telefone: a forma
       // efetiva das fileiras muda com ele (m6TipoEfetivo).
       | (m6_ativo() ? 1 << 15 : 0)
       | (sofaAtivo ? 1 << 16 : 0)
       | ((int)(ajustes_amigos_estilo_rev() & 7u) << 17)
       | (m6_social_carregando() ? 1 << 20 : 0)
       | (ajustes_fil_forma() << 21);
}

// A PRIMEIRA FILEIRA DE CATALOGO VIRA VITRINE (cartoes 16:9 grandes) so quando
// ela e a vitrine da home: na Dinamica, onde a forma de cada fileira sai do que
// ela e (dinAtribuirTipos), e com o destaque DESLIGADO, quando nada mais faz
// esse papel.
//
// Na Moderna e no Padrao com o destaque ligado, nao (#201, mackojanko: "First
// row after the Spotlight on top row automatic setting make it different
// (landscape) from the next other rows"). Ali o destaque ja e a vitrine — e,
// sem fonte escolhida, percorre OS MESMOS titulos dessa fileira (heroMontarSet
// cai nos primeiros do catalogo) — entao a fileira repetia o destaque em
// cartoes deitados e era a unica em Automatico que nao saia como as outras.
// Quem quer a vitrine ali escolhe "Paisagem grande" no Estilo da fileira.
static int vitrineNaPrimeira(void) {
  return ajustes_home_layout() == HOME_LAYOUT_DINAMICA || !ajustes_hero_ligado();
}

// --- DINAMICA: A FORMA DE CADA FILEIRA SAI DO QUE ELA E ------------------------
//
// A Apple TV nao empilha "fileira de cartaz, fileira de cartaz...": cada
// prateleira tem a forma do que carrega. A regra, na ordem em que vale (so para
// fileira em modo Automatico em Ajustes -> Fileiras da Home; a forma que a
// pessoa escolheu la nunca e trocada):
//
//   1. a PRIMEIRA fileira de catalogo virou destaque em sincronizarFileiras
//      (cartoes grandes 16:9, com logo) — a vitrine;
//   2. "Continuar assistindo" continua deitado (419x236), e colecoes, servicos,
//      "Entre amigos" e atalhos ficam como estao: ja sao cartoes largos;
//   3. o PRIMEIRO catalogo cujo NOME diz ranking — Top 10/100 (que ja vinha
//      como pilha), "Em alta", "Popular", "Tendencias", "Mais vistos" — vira
//      TOP 10: numeral grande ao lado de cada cartaz, com TODOS os itens da
//      fileira (o "Itens por fileira" de Ajustes, 12/18/24 — issue #201; ate
//      a 1.6.5 cortava em 10 e o resto do catalogo sumia da home). So
//      UM por home, decisao do dono (29/09): os rankings seguintes ("Em alta"
//      depois de "Top 10", "Trending"...) voltam ao cartaz em pe de sempre —
//      dois numerados na mesma tela disputam, e o segundo le como repeticao;
//   4. o resto alterna cartaz em pe / faixa deitada, comecando por cartaz. E o
//      padrao FIXO para quando nao ha sinal nenhum: a home nunca fica com duas
//      fileiras iguais coladas.
//
// Nao ha inferencia de conteudo alem do nome publico do catalogo — o mesmo
// criterio de perfilCatalogo (nunca a URL, que pode carregar token).
// O termo tem de COMECAR uma palavra: "top" sem isto acerta "Christopher Nolan".
static int comecaPalavra(const char *nome, const char *termo) {
  size_t n = strlen(termo);
  for (const char *p = nome; p && *p; p++) {
    size_t i;
    if (p != nome && (isalnum((unsigned char)p[-1]) || (unsigned char)p[-1] >= 0x80)) continue;
    for (i = 0; i < n && p[i] &&
         tolower((unsigned char)p[i]) == (unsigned char)termo[i]; i++) {}
    if (i == n) return 1;
  }
  return 0;
}
static int sinalRanking(const Fileira *f) {
  static const char *palavras[] = { "top", "em alta", "trending", "popular",
                                    "mais vist", "most watched", "ranking",
                                    "tend\xc3\xaa" "ncia" };
  size_t i;
  for (i = 0; i < sizeof palavras / sizeof palavras[0]; i++)
    if (comecaPalavra(f->titulo, palavras[i]) || comecaPalavra(f->catId, palavras[i]))
      return 1;
  return 0;
}
static void dinAtribuirTipos(int total) {
  int ranking = 0, planas = 0, i;
  for (i = 0; i < total; i++) {
    Fileira *f = &fileiras[i];
    if (f->n < 1 || formaDaFileira(f->chave) != FIL_TIPO_AUTO) continue;
    if (f->tipo == FILEIRA_TOP10 && f->base[0] && f->catId[0]) {
      // A pilha do Top 10 so tem sentido como ranking; sem a vaga, e uma
      // fileira de cartazes como outra qualquer (a pilha de um card so da
      // Moderna nao e forma da Dinamica).
      // Um desenho so de Top 10 (prancha oT09L; dono, 14/12/2026).
      f->tipo = FILEIRA_TOP10_NUM; ranking++;
    } else if (f->tipo == FILEIRA_NORMAL) {
      if (!strcmp(f->chave, "continue_watching") || !strcmp(f->chave, "upcoming_section") ||
          !strcmp(f->chave, HOME_ASSISTIU_CHAVE))
        continue;
      if (f->base[0] && f->catId[0] && ranking < 1 && f->n >= 5 && sinalRanking(f)) {
        f->tipo = FILEIRA_TOP10_NUM; ranking++;
      } else if (ranking && f->base[0] && f->catId[0] && sinalRanking(f)) {
        // Ranking a mais: o mesmo Top 10 (dono, 14/12/2026), nao um cartaz cru.
        f->tipo = FILEIRA_TOP10_NUM; planas = 1;
      } else {
        f->tipo = (planas++ & 1) ? FILEIRA_LARGA : FILEIRA_NORMAL;
      }
    }
  }
}

// OS CARDS FUTUROS DE "CONTINUAR ASSISTINDO" com a Ordenacao em "Separar
// futuros" (issue #127, ver cwordem.h): indices no catalogo, na ordem da
// fileira (a montagem ja os pos pela estreia). Separados no laco das fileiras
// e reinseridos como "upcoming_section" logo abaixo da retomada DEPOIS do
// arranjo por fil_unir: a fileira nao e do catalogo nem da conta, e sim uma
// metade da retomada — registra-la em fileiras.c a poria no fim da home (chave
// nova vai para o fim) e deixaria a pessoa separa-la da outra metade.
static int proxHome[MAX_CARDS], nProxHome;

// A CURADORIA DA FILEIRA HERÓI RESOLVIDA EM ÍNDICE de catálogo — e só quando
// muda (curadoria_revisao): cat_indice_por_imdb é uma varredura, e a home
// remonta toda vez que um catálogo chega. -1 quando a curadoria não existe
// ou o imdb dela não está no catálogo deste aparelho: aí a fileira cai no
// título próprio (curadoria_escolher).
static int heroiCuradoriaIndice(void) {
  static unsigned rev, catRevAntes;
  static int idx = -2;
  if (!curadoria_ativa()) return -1;
  // Re-resolve também quando o CATÁLOGO muda (cat_revisao), não só quando a
  // curadoria muda: o feed pode trocar/reordenar os itens no meio da sessão, e
  // o índice antigo passaria a apontar outro filme — com o selo e o texto da
  // curadoria mentindo sobre ele até o próximo baixe (30 min).
  if (idx == -2 || rev != curadoria_revisao() || catRevAntes != cat_revisao()) {
    rev = curadoria_revisao();
    catRevAntes = cat_revisao();
    idx = cat_indice_por_imdb(curadoria_imdb());
    if (idx < 0 || idx >= cat_n()) idx = -1;
  }
  return idx;
}

static int socialRowCols(const Fileira *s) {
  int nc = amigosfil_n_colunas();
  if (amigosfil_convite() && s->ini >= 0) {
    for (int q = 0; q < cat_n_fileiras(); q++) {
      const CatFileira *cf = cat_fileira(q);
      if (cf && !strcmp(cf->chave, "social_activity")) { if (cf->n == 0) nc = 0; break; }
    }
  }
  return nc;
}

static void sincronizarFileiras(void) {
  homePreviewRestaurarLocal();
  desc_ocultar_vistos_atualizar();
  unsigned assistiuRev = home_assistiu_passo(SDL_GetTicks());
  static unsigned ultAssistiuRev;
  int nCat = cat_n_fileiras(), r, destino = 0;
  int sofaAtivo = sofaAtivoNaHome();
  int assin = assinaturaPrefs(sofaAtivo);
  // #392: reservas expiram em 30 s, mesmo sem nova resposta da rede.
  // ponytail: resposta depois do prazo pode mover CW; usar o fim da rodada
  // de descoberta se for preciso esperar catalogos por mais tempo.
  static unsigned reservaGeracao;
  static Uint32 reservaDesde;
  static int reservaEstado; // 0 ainda nao usada, 1 ativa, 2 expirada
  unsigned geracao = fil_passada_ler().geracao;
  if (geracao != reservaGeracao) {
    reservaGeracao = geracao;
    reservaEstado = 0;
    filsAplicadas = -1;
  }
  if (reservaEstado == 1 && SDL_GetTicks() - reservaDesde >= 30000u) {
    reservaEstado = 2;
    filsAplicadas = -1;
  }
  static unsigned ultimaRevisao;
  // GUARDA CURTO POR CONTADORES, antes do hash das fileiras. O hash FNV sobre
  // todas as chaves/titulos/ini/n de cada CatFileira e o guarda de seguranca
  // (logo abaixo) e continua existindo — este so evita computa-lo quando nenhum
  // dos contadores relevantes mudou desde a ultima montagem. Cada contador e
  // um inteiro lido sob mutex barato (fil_revisao, fil_limite, col_revisao) ou
  // direto (cat_revisao); cat_revisao e bumpado em cat_definir_tudo,
  // cat_trocar_continuar E cat_republicar_fileiras, cobrindo todo caminho
  // que troca fils[].
  static unsigned ultCatRev, ultFilRev, ultColRev, ultFilLim, ultCwoRev, ultOrdemRev, ultRetRev, ultCfRev, ultOvRev, ultItensRev, ultCurRev, ultDicaRev, ultCenaGer = ~0u, ultTravaGer = ~0u, ultTravaIdent = ~0u, ultEpGer = ~0u;
  static int ultDicaDia = -1, ultOculta = -1;
  unsigned catRev = cat_revisao(), filRev = fil_revisao();
  unsigned itensRev = cat_revisao_conteudo();
  unsigned dicaRev = faroldica_geracao();
  int dicaDia = faroldica_dia_atual();
  unsigned cenaGer = farol_cena_geracao();
  unsigned travaGer = trava_geracao();
  unsigned travaIdent = trava_identidade_geracao();
  unsigned epGer = trava_n() > 0 ? cat_geracao_episodios() : 0u;
  int oculta = homeOculta;
  int filLim = fil_limite();
  // A CURADORIA da fileira Herói entra na guarda: a recomendação chega DEPOIS
  // do catálogo (e volta a cada 30 min), e sem este termo o cartão só trocaria
  // na próxima publicação da descoberta — que pode demorar a noite inteira.
  unsigned curRev = curadoria_revisao();
  unsigned colRev = col_revisao();
  unsigned ordemRev = catordem_revisao();
  // cwo_revisao tambem: o conjunto de futuros pode mudar sem o catalogo mudar
  // (a mesma lista publicada, so a divisao outra), e o hash abaixo ja o pesa.
  unsigned cwoRev = cwo_revisao();
  if (nCat == filsAplicadas && assin == prefsAplicadas &&
      catRev == ultCatRev && itensRev == ultItensRev && filRev == ultFilRev &&
      colRev == ultColRev && ordemRev == ultOrdemRev &&
      filLim == ultFilLim && cwoRev == ultCwoRev &&
      retomarAplicada == retomarRev && cw_retido_rev() == ultRetRev &&
      cf_revisao() == ultCfRev && ov_revisao() == ultOvRev &&
      curRev == ultCurRev && assistiuRev == ultAssistiuRev &&
      dicaRev == ultDicaRev && dicaDia == ultDicaDia &&
      cenaGer == ultCenaGer && travaGer == ultTravaGer &&
      travaIdent == ultTravaIdent && epGer == ultEpGer &&
      oculta == ultOculta &&
      ultCatRev) {   // ultCatRev=0: primeira chamada, cai no hash
    ultFilRev = filRev; ultColRev = colRev; ultFilLim = (unsigned)filLim;
    ultCurRev = curRev; ultAssistiuRev = assistiuRev; ultDicaRev = dicaRev;
    ultDicaDia = dicaDia; ultCenaGer = cenaGer; ultOculta = oculta;
    ultTravaGer = travaGer; ultTravaIdent = travaIdent; ultEpGer = epGer;
    return;
  }
  // Local group visibility changes also change which source rows are wrapped.
  // Reconcile only after the fast guard fails, never on an unchanged frame.
  if (filRev != ultFilRev || colRev != ultColRev || ordemRev != ultOrdemRev)
    colfileiras_sincronizar();
  if (colRev != ultColRev && cf_precisa_migrar && cf_precisa_migrar()) cf_migrar_legado(-1);
  filRev = fil_revisao(); colRev = col_revisao();
  ultCatRev = catRev; ultFilRev = filRev; ultColRev = colRev; ultFilLim = (unsigned)filLim;
  ultItensRev = itensRev;
  ultCwoRev = cwoRev;
  ultOrdemRev = ordemRev;
  ultRetRev = cw_retido_rev();
  ultCurRev = curRev;
  ultAssistiuRev = assistiuRev;
  ultDicaRev = dicaRev;
  ultDicaDia = dicaDia;
  ultCenaGer = cenaGer;
  ultTravaGer = travaGer;
  ultTravaIdent = travaIdent;
  ultEpGer = epGer;
  ultOculta = oculta;
  ultCfRev = cf_revisao(); ultOvRev = ov_revisao(); ultItensRev = itensRev;
  unsigned revisao = 2166136261u;
  // Colecao fixada e "vistos ocultos" (homefil.h) mudam a lista sem o catalogo mudar.
  revisao = (revisao ^ ultCfRev) * 16777619u;
  revisao = (revisao ^ ultOvRev) * 16777619u;
  revisao = (revisao ^ itensRev) * 16777619u;
  revisao = (revisao ^ dicaRev) * 16777619u;
  revisao = (revisao ^ (unsigned)dicaDia) * 16777619u;
  revisao = (revisao ^ cenaGer) * 16777619u;
  revisao = (revisao ^ travaGer) * 16777619u;
  revisao = (revisao ^ travaIdent) * 16777619u;
  revisao = (revisao ^ epGer) * 16777619u;
  revisao = (revisao ^ (unsigned)oculta) * 16777619u;
  revisao = (revisao ^ (unsigned)reservaEstado) * 16777619u;
  // A escolha LOCAL de fileiras entra na mesma assinatura do catalogo: ordem,
  // liga/desliga, forma, tamanho e limite mudam a lista tanto quanto uma
  // fileira nova da rede. Sem isto, sair de Ajustes deixaria a home igual ate a
  // proxima publicacao da descoberta — que e o defeito que a assinatura de
  // preferencias logo acima existe para nao repetir. Duas chamadas por quadro,
  // nao uma varredura: fil_revisao e fil_limite leem um inteiro sob mutex.
  revisao = (revisao ^ filRev) * 16777619u;
  revisao = (revisao ^ (unsigned)filLim) * 16777619u;
  // AS COLECOES ENTRAM NA ASSINATURA. Sem este termo a home so remontava quando
  // uma fileira de CATALOGO mudava — e as colecoes da conta chegam depois de o
  // catalogo ja ter se acomodado (sync.c chama col_definir_json e so entao pede
  // a remontagem). Resultado: as pastas existiam em memoria e nao entravam na
  // tela ate alguma outra coisa mexer no catalogo.
  //
  // Era isso que o relator do #30 contornava desligando e religando uma fileira
  // em Ajustes: aquilo bumpa fil_revisao(), a assinatura muda, a home remonta e
  // a colecao aparece. Fechar e reabrir voltava ao mesmo lugar.
  revisao = (revisao ^ colRev) * 16777619u;
  revisao = (revisao ^ ordemRev) * 16777619u;
  // Quem a montagem publicou como futuro (issue #127): so pesa em "Separar
  // futuros", mas e um inteiro — mais barato perguntar sempre que ramificar.
  revisao = (revisao ^ cwo_revisao()) * 16777619u;
  // O titulo retido pelo cartao/faixa (cwretido.h) muda a fileira desenhada.
  revisao = (revisao ^ cw_retido_rev()) * 16777619u;
  // A curadoria também pesa no hash: ela muda sem o catálogo mudar.
  revisao = (revisao ^ curRev) * 16777619u;
  revisao = (revisao ^ assistiuRev) * 16777619u;
  for (r = 0; r < nCat; r++) {
    const CatFileira *cf = cat_fileira(r);
    if (!cf) break;
    for (const unsigned char *s = (const unsigned char *)cf->chave; *s; s++)
      revisao = (revisao ^ *s) * 16777619u;
    for (const unsigned char *s = (const unsigned char *)cf->titulo; *s; s++)
      revisao = (revisao ^ *s) * 16777619u;
    revisao = (revisao ^ (unsigned)cf->ini) * 16777619u;
    revisao = (revisao ^ (unsigned)cf->n) * 16777619u;
    // A fileira pode manter a mesma chave/janela enquanto o feed incremental
    // insere ou substitui itens. A identidade exibida tambem participa da
    // revisao para que o foco seja remapeado pelo ID, e nao pela coluna velha.
    for (int ci = 0; ci < cf->n; ci++) {
      const CatItem *it = cat_item(cf->ini + ci);
      if (it) for (const unsigned char *s = (const unsigned char *)it->imdb; *s; s++)
        revisao = (revisao ^ *s) * 16777619u;
    }
  }
  int assistiuItens[HOME_ASSISTIU_MAX];
  int assistiuN = home_assistiu_itens(assistiuItens);
  if ((nCat < 1 && !col_n() && !nFileiras && !assistiuN) || (nCat == filsAplicadas && assin == prefsAplicadas
      && revisao == ultimaRevisao && retomarAplicada == retomarRev)) return;
  // Guardar o estado por chave: inserir o hub não deve transferir a rolagem
  // horizontal de uma fileira para outra.
  //
  // TIRADO ANTES do laco abaixo, que sobrescreve fileiras[]: depois dele nao ha
  // mais como saber em que fileira o foco estava. posCapturar leva a chave do
  // foco, a coluna, o `colunaLembrada[]` INTEIRO e os scrollX — antes daqui
  // saiam so a chave do foco, a coluna e os scrollX, e era a ausencia do
  // colunaLembrada que fazia a memoria de coluna morrer a cada republicacao.
  posCapturar();
  // O cartao aberto atravessa a republicacao: sem isto cada fileira que chega
  // da rede (e a que sai com o menu rapido por cima) fechava o cartao num
  // quadro e o abria de novo.
  char expChave[192], expItem[64];
  const int expGuarda = expFileira == foco.fileira && expColuna == foco.coluna && !!expDesde;
  const float expGuardaA = expDe(expFileira, expColuna);
  const float expGuardaArte = expGuarda && expGuardaA > 0.0f ? expArte[expFileira][expColuna] : 0.0f;
  const Uint32 expGuardaDesde = expDesde;
  posItemEmFoco(expChave, sizeof expChave, expItem, sizeof expItem);
  // static: com MAX_FIL em 64 isto sao ~82 KB, e a funcao ja carrega outro vetor
  // do mesmo tamanho (arranjo). Roda so no fio de desenho.
  static Fileira antigas[MAX_FIL];
  int nAntigas = nFileiras;
  // So as que existem: no Android sao 248 vagas de ~3 KB, ~770 KB por remontagem.
  memcpy(antigas, fileiras, sizeof *antigas * (size_t)nAntigas);
#ifdef NV_TOUCH_UI
  int livresAntes[MAX_FIL], toqueAntes = toqueFileira;
  memcpy(livresAntes, toqueLivreX, sizeof livresAntes);
#endif
  int temDestaque = 0;
  int destaqueIndice = -1;
  int bib = ajustes_bib_home();
  nProxHome = 0;
  for (r = 0; r < nCat && destino < MAX_FIL - 1; r++) {
    const CatFileira *cf = cat_fileira(r);
    if (!cf) break;
    // `continueWatchingEnabled: false` tira a fileira da home inteira — nao a
    // esvazia, tira. E o que renderModernHomeLayout faz quando
    // computeContinueWatchingRenderState devolve a fileira desligada.
    if (!strcmp(cf->chave, "continue_watching") && !ajustes_cw_ligado()) continue;
    // "Recursos sociais" desligado: a fileira de amigos nao existe.
    if (!strcmp(cf->chave, "social_activity") && !ajustes_social()) continue;
    if (!strncmp(cf->chave, CF_PREFIXO, sizeof CF_PREFIXO - 1) &&
        !cf_fixada(cf->chave + sizeof CF_PREFIXO - 1)) continue;
    // Um slot pode pertencer a outro catalogo depois da republicacao.
    memset(&fileiras[destino], 0, sizeof fileiras[destino]);
    fileiras[destino].usaItens = 0;
    fileiras[destino].temDica = 0;
    fileiras[destino].dicaFocavel = 0;
    snprintf(fileiras[destino].titulo, sizeof fileiras[destino].titulo, "%s", cf->titulo);
    // "Continuar assistindo" e a unica landscape: e o
    // `continueWatchingCardStyle: "card"` do perfil. Todo o resto e poster 2:3.
    // `continueWatchingCardStyle`: "card" e "largo" desenham landscape, "poster"
    // usa o mesmo 2:3 das outras fileiras. E a preferencia, nao o tipo da
    // fileira, que decide a forma.
    fileiras[destino].tipo = (!strcmp(cf->chave, "continue_watching")
                              && ajustes_cw_estilo() != 2)
                           ? FILEIRA_CONTINUE : perfilCatalogo(cf->titulo);
    if (!strcmp(cf->chave, "continue_watching")) {
      if (ajustes_cw_estilo() == 2) fileiras[destino].tipo = FILEIRA_NORMAL;
    } else if (!temDestaque && vitrineNaPrimeira() && cf->n > 0 && cf->base[0]
               && cf->catId[0]) {
      fileiras[destino].tipo = FILEIRA_DESTAQUE;
      temDestaque = 1;
      destaqueIndice = destino;
    }
    // MAX_CARDS - 1: a ultima coluna e do card "Ver tudo". Sem reservar, uma
    // fileira cheia empurraria o card para fora do vetor de animacao.
    // "Itens por fileira" (#163), no maximo DESC_ITENS_POR_FILEIRA, que tem de
    // caber em MAX_CARDS - 1. Diminuir vale na hora (corta aqui); aumentar,
    // quando os catalogos forem pedidos de novo.
    { int teto = ajustes_itens_fileira();
      // "Continuar assistindo" nao segue "Itens por fileira": lista local que
      // a pessoa ja preencheu, nao catalogo de rede — o teto e o nativo
      // (CONT_MAX de descoberta.c); o web da 300.
      if (!strcmp(cf->chave, "continue_watching")) teto = CW_TETO;
      else if (teto > DESC_ITENS_POR_FILEIRA) teto = DESC_ITENS_POR_FILEIRA;
      fileiras[destino].n = cf->n > teto ? teto : cf->n; }
    // UMA COLUNA A MAIS: o card "Ver tudo" no fim. So em fileira que veio de um
    // CATALOGO de addon — "Continuar assistindo" e as listas do Trakt nao tem
    // continuacao para pedir (o base fica vazio nelas).
    // Um catalogo pode responder vazio validamente. Mantemos o titulo da
    // fileira como estado visivel, mas nao inventamos um card "Ver tudo" sem
    // nenhum item para representar a consulta.
    { int srv = fil_origem_de(cf->chave) == FIL_ORIGEM_SERVIDOR;
      fileiras[destino].verTudo = cf->n > 0 && (srv || (cf->base[0] && cf->catId[0]));
      // A janela cheia NAO prova fim de catalogo: uma pagina de "Trending"
      // pode caber inteira na fileira e ainda ter continuacao. Por isso o
      // Ver tudo so sai depois, quando a fileira realmente vira ranking
      // numerado/pilha (N7ACm); cartaz comum continua sendo porta do resto.
      snprintf(fileiras[destino].base, sizeof fileiras[destino].base, "%s", srv ? "servidores" : cf->base);
      snprintf(fileiras[destino].catId, sizeof fileiras[destino].catId, "%s", srv ? cf->chave : cf->catId);
    }
    snprintf(fileiras[destino].catTipo, sizeof fileiras[destino].catTipo, "%s", cf->tipo);
    fileiras[destino].ini = cf->ini;
    filtrarFilmesVistos(&fileiras[destino], cf);
    if(!strcmp(cf->chave,"social_activity"))fileiras[destino].tipo=FILEIRA_SOCIAL;
    // UM TITULO, UM LUGAR (cwretido.h): o que o cartao da ilha ou a faixa
    // "Retomar agora" segura nao entra aqui. So a lista desenhada muda; o
    // catalogo continua com o item. Passa pela janela INTEIRA (cf->n), nao so
    // pelo teto ja cortado, para a fileira nao encolher um card a toa.
    if (!strcmp(cf->chave, "continue_watching") &&
        (ajustes_cw_ordem() == CWO_SEPARAR || cw_retido()[0])) {
      Fileira *cw = &fileiras[destino];
      int c, nm = 0, tirou = 0, teto = cw->n;
      // Future cards follow the main row; scan them even when it is full.
      for (c = 0; c < cf->n; c++) {
        int idx = cf->ini + c;
        const CatItem *it = cat_item(idx);
        if (it && cw_retido_exclui(it->imdb)) { tirou = 1; continue; }
        if (it && ajustes_cw_ordem() == CWO_SEPARAR && cwo_e_futuro(it->imdb)) {
          if (nProxHome < MAX_CARDS) proxHome[nProxHome++] = idx;
          continue;
        }
        if (nm < teto && nm < MAX_CARDS) cw->itens[nm++] = idx;
      }
      if (nProxHome || tirou) { cw->usaItens = 1; cw->n = nm; }
    }
    if (!strcmp(cf->chave, "continue_watching") && fileiras[destino].n > 1) {
      Fileira *cw = &fileiras[destino];
      int pesos[MAX_CARDS];
      int moveu = 0;
      int lim = cw->n < MAX_CARDS ? cw->n : MAX_CARDS;
      if (!cw->usaItens) {
        for (int c = 0; c < lim; c++) cw->itens[c] = cw->ini + c;
        cw->n = lim;
      }
      for (int c = 0; c < cw->n; c++) {
        int cidx = cw->itens[c];
        pesos[c] = continuar_trava_peso(cat_item(cidx), cidx);
      }
      for (int c = 1; c < cw->n; c++) {
        int cidx = cw->itens[c], peso = pesos[c], j = c;
        while (j > 0 && pesos[j - 1] > peso) {
          cw->itens[j] = cw->itens[j - 1];
          pesos[j] = pesos[j - 1];
          j--;
          moveu = 1;
        }
        cw->itens[j] = cidx;
        pesos[j] = peso;
      }
      if (moveu) cw->usaItens = 1;
    }
    if (fil_origem_de(cf->chave) == FIL_ORIGEM_SERVIDOR) {
      Fileira *srv = &fileiras[destino];
      int order = fil_servidor_ordem(cf->chave), hide = fil_servidor_ocultar_vistos(cf->chave);
      if (order || hide) {
        int n = 0, teto = srv->n;
        for (int c = 0; c < cf->n && n < MAX_CARDS - 1; c++) {
          const CatItem *it = cat_item(cf->ini + c);
          if (!it || (hide && cat_visto(it))) continue;
          srv->itens[n++] = cf->ini + c;
        }
        if (order) for (int c = 1; c < n; c++) {
          int idx = srv->itens[c], j = c;
          while (j > 0 && strcasecmp(cat_item(srv->itens[j-1])->titulo, cat_item(idx)->titulo) > 0) {
            srv->itens[j] = srv->itens[j-1]; j--;
          }
          srv->itens[j] = idx;
        }
        srv->usaItens = 1; srv->n = n < teto ? n : teto;
      }
    }
    snprintf(fileiras[destino].chave, sizeof fileiras[destino].chave,
             "%s", cf->chave);
    destino++;
    // #507: the Library row sits right below Continue Watching.
    if (bib && !strcmp(cf->chave, "continue_watching") && destino < MAX_FIL - 1) {
      montarBiblioteca(&fileiras[destino++]); bib = 0;
    }
  }
  if (bib && destino < MAX_FIL - 1) montarBiblioteca(&fileiras[destino++]);
  // UMA TERCEIRA OPÇÃO NO DESTAQUE. A fonte principal continua sendo a
  // primeira fileira escolhida pela conta; quando ela tem só dois títulos, a
  // terceira posição vem do próximo catálogo que já foi carregado. Assim o
  // card é real e comparável aos outros (arte, logo e metadados próprios), sem
  // fabricar um placeholder nem alterar a ordem das fileiras originais.
  if (destaqueIndice >= 0 && destaqueIndice < destino &&
      fileiras[destaqueIndice].n < DESTAQUE_OPCOES) {
    Fileira *d = &fileiras[destaqueIndice];
    int baseN = d->n;
    int c, r;
    for (c = 0; c < baseN && c < MAX_CARDS; c++) d->itens[c] = fileiraItemIndice(d, c);
    d->usaItens = 1;
    for (r = destaqueIndice + 1;
         r < destino && d->n < DESTAQUE_OPCOES; r++) {
      Fileira *fonte = &fileiras[r];
      if (!fonte->base[0] || !fonte->catId[0]) continue;
      for (c = 0; c < fonte->n && d->n < DESTAQUE_OPCOES; c++) {
        int idx = fileiraItemIndice(fonte, c);
        int repetido = 0, k;
        if (idx < 0 || idx >= cat_n()) continue;
        for (k = 0; k < d->n; k++)
          if (d->itens[k] == idx) { repetido = 1; break; }
        if (repetido) continue;
        d->itens[d->n++] = idx;
      }
    }
  }
  if (col_n()) {
    // GRUPOS DE COLECAO entram no fim, na ordem em que a conta os declarou.
    // A ordem da home e a ordem que a pessoa escolheu na conta (catordem) ou
    // na TV (fil_unir); esta lista so ACRESCENTA o que a conta tem e a home
    // ainda nao mostra. Nenhuma tabela fixa reordena por cima.
    //
    // A ORDEM DAS PASTAS e escolha da fileira (2.0.5: "alem do estilo da
    // fileira, ordenar elas por ano, ordem alfabetica, ordem da lista ou
    // aleatorio"). A semente do embaralhado e fixada UMA VEZ por SESSAO: a
    // home remonta a cada publicacao do catalogo e uma semente nova a cada
    // remontagem faria as pastas dançarem enquanto a pessoa rola — o
    // embaralhado so muda de um arranque do app para o outro.
    static unsigned sementePastas;
    static int sementePastasOk;
    if (!sementePastasOk) { sementePastasOk = 1; sementePastas = SDL_GetTicks() | 1u; }
    const ColFolder *anterior=NULL;
    for(int i=0;i<col_n() && destino<MAX_FIL;i++) {
      const ColFolder *folder=col_folder(i);
      int grupoVisto=0;
      char chaveGrupo[192];
      if(!folder||!folder->group[0])continue;
      // Pastas do mesmo grupo vem juntas: a anterior ja decidiu por esta, e a
      // chave (snprintf) com a procura nas fileiras so rodam uma vez por grupo.
      if(anterior&&!strcmp(anterior->groupId,folder->groupId)&&
         !strcmp(anterior->group,folder->group))continue;
      anterior=folder;
      col_chave_pasta(folder,chaveGrupo,sizeof chaveGrupo);
      for(int j=0;j<destino;j++) {
        if(!strcmp(fileiras[j].chave,chaveGrupo)){grupoVisto=1;break;}
      }
      if(grupoVisto)continue;
      { Fileira v={0};
        v.n=col_grupo_chave(chaveGrupo,v.folders,MAX_CARDS);
        if(!v.n)continue;
        // Uma pasta nao se ordena: sem pedir a trava das fileiras por nada (a
        // espera nela aparece duas vezes na pilha do quadro de 58 ms).
        if(v.n>1)col_ordenar_pastas(v.folders,v.n,fil_ordem(chaveGrupo),sementePastas);
        v.tipo=FILEIRA_CATALOGOS;
        v.forma=col_grupo_forma_chave(chaveGrupo);
        snprintf(v.chave,sizeof v.chave,"%s",chaveGrupo);
        snprintf(v.titulo,sizeof v.titulo,"%s",folder->group);
        fileiras[destino++]=v;
      }
    }
  }
  // COLECAO FIXADA = FILEIRA PROPRIA (Home 2.1, "colpin_<id>"). A ordem dos
  // titulos vem das fontes ja carregadas (cf_itens). Sem dado local suficiente,
  // mostra o cartao da propria colecao, que abre o "Ver tudo" dela. Escolha
  // local por perfil; a chave entra no registro de ordem como as demais.
  for(int i=0;i<cf_n() && destino<MAX_FIL;i++) {
    char pinId[CF_ID_MAX];
    if(!cf_id(i,pinId,sizeof pinId))continue;
    const ColFolder *pf=cf_buscar_pasta_qualificada(pinId);
    int fi=-1;
    Fileira v={0};
    if(!pf)continue;
    for(int k=0;k<col_n();k++)if(col_folder(k)==pf){fi=k;break;}
    if(fi<0)continue;
    snprintf(v.chave,sizeof v.chave,CF_PREFIXO "%s",pinId);
    snprintf(v.titulo,sizeof v.titulo,"%s",pf->title);
    v.tipo=FILEIRA_CATALOGOS;
    v.forma=pf->forma>=0&&pf->forma<COL_FORMA_N?pf->forma:COL_FORMA_PAISAGEM;
    // #700: a descoberta ja publicou esta chave com a janela do genero (no
    // topo, sem base). Ela vem para ESTE lugar, o da fixada, com a forma da
    // pasta: com ou sem genero, a fileira fica onde o cartao ficaria.
    { int j; for(j=0;j<destino&&strcmp(fileiras[j].chave,v.chave);j++);
      if(j<destino){ Fileira g=fileiras[j]; g.forma=v.forma;
        memmove(fileiras+j,fileiras+j+1,sizeof *fileiras*(size_t)(destino-1-j));
        fileiras[destino-1]=g; continue; } }
    v.n=cf_itens(pf,v.itens,MAX_CARDS-1);
    if(v.n) { v.tipo=FILEIRA_NORMAL;v.usaItens=1; }
    else { v.n=1;v.folders[0]=fi; }
    fileiras[destino++]=v;
  }
  if (assistiuN > 0) {
    int fora[2 * MAX_CARDS], nFora = 0;
    for (int i = 0; i < destino; i++) {
      if (!farol_fileira(fileiras[i].chave)) continue;
      for (int c = 0; c < fileiras[i].n && nFora < (int)(sizeof fora / sizeof *fora); c++) {
        int idx = fileiraItemIndice(&fileiras[i], c);
        if (idx >= 0) fora[nFora++] = idx;
      }
    }
    assistiuN = home_assistiu_sem_farol(assistiuItens, assistiuN, fora, nFora);
  }
  if (assistiuN > 0 && destino < MAX_FIL) {
    Fileira v = {0};
    int pos = 0;
    for (int i = 0; i < destino; i++)
      if (!strcmp(fileiras[i].chave, "continue_watching")) { pos = i + 1; break; }
    v.n = assistiuN;
    memcpy(v.itens, assistiuItens, (size_t)assistiuN * sizeof *v.itens);
    v.usaItens = 1;
    v.tipo = FILEIRA_NORMAL;
    snprintf(v.chave, sizeof v.chave, "%s", HOME_ASSISTIU_CHAVE);
    home_assistiu_rotulo(v.titulo, sizeof v.titulo);
    memmove(fileiras + pos + 1, fileiras + pos, sizeof v * (size_t)(destino - pos));
    fileiras[pos] = v;
    destino++;
  }
  // FORMA E TAMANHO ESCOLHIDOS POR FILEIRA (Ajustes -> Fileiras da Home).
  // Aplicado AQUI, antes da normalizacao do Top 10 logo abaixo: quem escolhe
  // "Top 10" espera a pilha com o ranking, e ela sai daquele laco. Depois dele,
  // a mesma escolha viraria uma fileira de cartazes de 212 px — o ajuste
  // pareceria sem efeito.
  for(int i=0;i<destino;i++) {
    int t = formaDaFileira(fileiras[i].chave);
    fileiras[i].escala = fil_escala(fileiras[i].chave);
    fileiras[i].escalaTam = fil_escala_tipo(fileiras[i].chave, FIL_TIPO_AUTO);
    fileiras[i].fator = fil_tipo_fator(t);
    if (fileiraEhCanal(&fileiras[i])) fileiras[i].tipo = FILEIRA_LARGA;
    fileiras[i].tipoAuto = fileiras[i].tipo;
    fileiras[i].formaAuto = fileiras[i].forma;
    // Grupo de colecao: TODOS os estilos do catalogo valem, com a pasta no
    // lugar do cartaz. O tipo continua FILEIRA_CATALOGOS — e ele que diz "isto
    // abre colecoes" para o resto da home; a medida do card vem do estilo
    // (estiloCol, medidaCol). Em Automatico vale a forma que a conta deu a
    // pasta (forma, medidaColecao).
    if (fileiras[i].tipo == FILEIRA_CATALOGOS)
      fileiras[i].estiloCol = t != FIL_TIPO_AUTO ? tipoDaEscolha(t) : FILEIRA_CATALOGOS;
    else if (t != FIL_TIPO_AUTO) fileiras[i].tipo = tipoDaEscolha(t);
    if (t == FIL_TIPO_RICO && !m6_ativo()) fileiras[i].fator = fil_tipo_fator(FIL_TIPO_POSTER_GRANDE);
    if (m6_ativo() && !m6_dinamica()) fileiras[i].tipo = m6TipoEfetivo(fileiras[i].tipo);
  }
  if (ajustes_home_layout() == HOME_LAYOUT_DINAMICA) dinAtribuirTipos(destino);
  // PRANCHA (JwtyQ; dono, 14/12/2026): "Porque voce assistiu" usa o cartao
  // RICO — o Poster grande no tamanho pequeno (~278x370, meta e sinopse) — a
  // menos que a pessoa tenha escolhido outra forma em Ajustes.
  for (int i = 0; i < destino; i++)
    if (!strcmp(fileiras[i].chave, HOME_ASSISTIU_CHAVE) &&
        fil_tipo(fileiras[i].chave) == FIL_TIPO_AUTO) {
      fileiras[i].tipo = FILEIRA_POSTER_GRANDE;
      fileiras[i].fator = fil_tipo_fator(FIL_TIPO_POSTER_GRANDE);
    }
  for (int i = 0; i < destino; i++) {
    Fileira *s = &fileiras[i];
    // So a forma numerada encerra a fileira no ultimo numero. A decisao fica
    // depois de dinAtribuirTipos para valer tanto a escolha explicita quanto
    // o ranking inferido da Dinamica, sem esconder paginacao de cartazes comuns.
    if (s->tipo == FILEIRA_TOP10_NUM) s->verTudo = 0;
    s->stackN = 0;
    s->grupoAberto = 0;
    s->pilhaN = 0;
    s->pilhaStackN = 0;
    s->pilhaUsaItens = 0;
    memset(s->pilhaItens, 0, sizeof s->pilhaItens);
    if(s->tipo==FILEIRA_TOP10 && s->n > 0 && s->base[0] && s->catId[0]) {
      int c;
      // #366: a pilha desenha estes indices, nao idxCat+k. Com o filtro os
      // visiveis deixam de ser contiguos no catalogo.
      for (c = 0; c < s->n && c < MAX_CARDS; c++)
        s->itens[c] = fileiraItemIndice(s, c);
      s->usaItens = 1;
      // M6 (hSVrI): cada cartao e um GRUPO de 3 posteres em leque ("1–3",
      // "4–6", "7–9", "10"); fora do M6, a pilha unica de sempre.
      // Fora do M6 tambem em GRUPOS de 3 (prancha hSVrI; dono, 14/12/2026).
      s->stackN=s->n;s->n=(s->stackN+2)/3;s->verTudo=0;
    }
    // A FILEIRA HEROI (#205): um cartao so. A FONTE do titulo, nesta ordem:
    // a curadoria do Nuvio Legacy (se o imdb baixado esta no catalogo), o
    // PRIMEIRO titulo da fileira — a colecao onde a pessoa aplicou o estilo
    // — e, vazia, o sorteio estavel do catalogo (curadoria.h). O "Ver tudo"
    // sai: nao ha fileira para percorrer atras de um cartao que ja e a dela.
    // FLUXO 01 · M6 (Dinâmica): o Herói é uma fileira de verdade — um banner
    // largo por título, percorrido na horizontal como os demais cartões
    // (n3qP7Z, pager 2/8). Nos demais layouts segue o cartão único de sempre.
    if (s->tipo == FILEIRA_HEROI && m6_dinamica()) {
      s->verTudo = 0;
    } else if (s->tipo == FILEIRA_HEROI) {
      static unsigned semente;   // o sorteio da sessao, guardado
      int c, idx = -1, itens[MAX_CARDS], nIt = 0;
      for (c = 0; c < s->n && c < MAX_CARDS; c++) {
        int j = s->usaItens ? s->itens[c] : s->ini + c;
        if (j >= 0 && j < cat_n()) itens[nIt++] = j;
      }
      idx = curadoria_escolher(itens, nIt, cat_n(), heroiCuradoriaIndice(), &semente);
      if (idx >= 0) { s->itens[0] = idx; s->usaItens = 1; s->n = 1; }
      else s->n = 0;
      s->verTudo = 0;
    }
    // LINHA DO TEMPO: os titulos em ordem de lancamento (sem ano no fim).
    // Insercao estavel sobre os indices; o catalogo nao muda de ordem.
    if (s->tipo == FILEIRA_LINHA_TEMPO && s->n > 1 && s->n <= MAX_CARDS) {
      int anos[MAX_CARDS], c, k;
      for (c = 0; c < s->n; c++) {
        const CatItem *it;
        s->itens[c] = s->usaItens ? s->itens[c] : s->ini + c;
        it = cat_item_exato(s->itens[c]);
        anos[c] = it ? nv_ano_meta(it->meta) : 0;
        if (!anos[c]) anos[c] = 9999;
      }
      for (c = 1; c < s->n; c++) {
        int v = s->itens[c], a = anos[c];
        for (k = c; k > 0 && anos[k - 1] > a; k--) { s->itens[k] = s->itens[k - 1]; anos[k] = anos[k - 1]; }
        s->itens[k] = v; anos[k] = a;
      }
      s->usaItens = 1;
    }
  }
  // "VISTOS OCULTOS" (#366, homefil.h): a fileira marcada perde os titulos ja
  // vistos. Se so sobrar o vazio, a fileira fica inteira — fileira sem nada
  // nao tem foco nem saida; o chip so aparece se algum cartao saiu.
  for(int i=0;i<destino;i++) {
    Fileira *s=&fileiras[i];
    int k=0;
    s->vistosOcultos=0;
    if(!ov_ativa(s->chave)||s->stackN||s->n<1||s->n>MAX_CARDS)continue;
    if(s->tipo==FILEIRA_CATALOGOS||s->tipo==FILEIRA_SOCIAL||s->tipo==FILEIRA_CONTINUE||(!s->base[0]&&strncmp(s->chave,CF_PREFIXO,strlen(CF_PREFIXO))))continue;
    int novo[MAX_CARDS];
    for(int c=0;c<s->n;c++) {
      int idx=s->usaItens?s->itens[c]:s->ini+c;
      const CatItem *it=cat_item_exato(idx);
      if(it&&cat_visto(it))continue;
      novo[k++]=idx;
    }
    if(k<1||k==s->n)continue;
    memcpy(s->itens,novo,(size_t)k*sizeof *novo);
    s->usaItens=1;s->n=k;s->vistosOcultos=1;
  }
  int socialExiste=0;
  for(int i=0;i<destino;i++)if(fileiras[i].tipo==FILEIRA_SOCIAL)socialExiste=1;
  if(!socialExiste && destino<MAX_FIL && ajustes_social()) {
    int pos=destino>0?1:0;
    if (pos < destino && !strcmp(fileiras[pos].chave, HOME_ASSISTIU_CHAVE)) {
      pos++;
      if (pos < destino && !strcmp(fileiras[pos].chave, "farol_gosto1")) pos++;
    }
    memmove(fileiras+pos+1,fileiras+pos,(destino-pos)*sizeof *fileiras);
    Fileira *s=&fileiras[pos];memset(s,0,sizeof *s);
    s->tipo=FILEIRA_SOCIAL;s->ini=-1;s->n=1;
    snprintf(s->titulo,sizeof s->titulo,"Amigos assistindo");
    snprintf(s->chave,sizeof s->chave,"social_activity");destino++;
  }
  // Um retorno do player e contexto, nao catalogo: entra acima das fileiras e
  // desaparece quando nao existe sessao incompleta. Nao duplica dados nem faz
  // rede; aponta para o item que o player acabou de atualizar em memoria.
  if (retomarId[0]) retomarIndice = cat_indice_por_imdb(retomarId);
  // Com o relogio ligado a ilha mostra a mesma sessao (ilhacart.c, mesmo
  // criterio home_retorno_vale): a faixa repetiria o cartao, entao sai.
  if (retomarIndice >= 0 && destino < MAX_FIL && !ajustes_relogio_ligado()) {
    memmove(fileiras + 1, fileiras, sizeof(Fileira) * (size_t)destino);
    memset(&fileiras[0], 0, sizeof fileiras[0]);
    snprintf(fileiras[0].titulo, sizeof fileiras[0].titulo, "Retomar agora");
    snprintf(fileiras[0].chave, sizeof fileiras[0].chave, "last_session");
    fileiras[0].tipo = FILEIRA_RETORNO;
    fileiras[0].ini = retomarIndice; fileiras[0].n = 1;
    destino++;
  }
  // --- ESCOLHA LOCAL: registro, ordem, ocultacao e LIMITE --------------------
  //
  // POR QUE AQUI E NAO NA DESCOBERTA. A descoberta ja corta o que vai PEDIR
  // pela rede (menos fileiras = menos GET, e e la que o limite economiza
  // trabalho de verdade), mas ela nao conhece a lista final: o feed dos amigos,
  // os grupos de colecao e "Retomar agora" nascem aqui. O limite que a pessoa
  // ve tem de valer sobre o que a tela desenha, entao o corte final e neste
  // ponto — e e um corte na LISTA, nao no desenho: fileira invisivel desenhada
  // continuaria custando quadro.
  //
  // Cortar a lista e seguro para o foco e para a rolagem porque as duas coisas
  // sao reencontradas por CHAVE mais abaixo, nunca por indice.
  {
    // static, e nao pilha: sao ~35 KB e esta funcao ja carrega dois vetores
    // desse tamanho (antigas, orig). Roda so no fio de desenho.
    static Fileira arranjo[MAX_FIL];
    const char *ch[MAX_FIL], *ti[MAX_FIL];
    int ord[MAX_FIL], q, k, w = 0, lim = fil_limite();
    // Account order includes collection groups, which are assembled here and
    // never pass through discovery's catalogue ordering. Preserve app rows,
    // then let the local TV order override this complete account projection.
    {
      const char *rem[MAX_FIL];
      int slots[MAX_FIL], ordenados[MAX_FIL], nr = 0;
      for (q = 0; q < destino; q++)
        if (fileiras[q].tipo == FILEIRA_CATALOGOS || fileiras[q].base[0]) {
          slots[nr] = q; rem[nr++] = fileiras[q].chave;
        }
      int n = catordem_unir(rem, nr, ordenados, MAX_FIL);
      memcpy(arranjo, fileiras, sizeof(Fileira) * (size_t)destino);
      for (q = 0; q < n; q++) arranjo[slots[q]] = fileiras[slots[ordenados[q]]];
      memcpy(fileiras, arranjo, sizeof(Fileira) * (size_t)destino);
    }
    for (q = 0; q < destino; q++) {
      const char *tituloRegistro = !strcmp(fileiras[q].chave, HOME_ASSISTIU_CHAVE)
                                   ? "Porque você assistiu…" : fileiras[q].titulo;
      // REGISTRA TAMBEM O QUE VAI SAIR abaixo. E o registro que deixa a tela de
      // Ajustes RELIGAR uma fileira desligada: desligada, ela nao existe mais
      // nem aqui nem em cat_fileira(), e sem a lista de conhecidas desligar
      // seria irreversivel pela TV.
      // Addon vazio: quem sabe o nome dele e a descoberta, que registra a mesma
      // chave com ele (o primeiro a saber preenche). Daqui saem o TIPO do
      // catalogo e a CONTAGEM, que so existem depois de a fileira ser montada.
      if (strcmp(fileiras[q].chave, "last_session")) {
        // GRUPO DE COLECOES leva o nome do addon dominante, para a tela de
        // fileiras agrupa-lo junto dos catalogos daquele addon ("deixar
        // agrupado as fileiras e colecoes por addons"). Misto ou sem addon
        // fica "" e a tela o rotula "Colecao".
        const char *addonNome = "";
        if (!strncmp(fileiras[q].chave, "collection_", 11)) {
          char id[96];
          if (col_grupo_addon(fileiras[q].titulo, id, sizeof id))
            addonNome = addons_nome_por_id(id);
        }
        fil_registrar(fileiras[q].chave, tituloRegistro,
                      addonNome, fileiras[q].catTipo, fileiras[q].n);
      }
      ch[q] = fileiras[q].chave;
      ti[q] = tituloRegistro;
    }
    fil_gravar_registro();
    // A lista de Ajustes passa a espelhar ESTA ordem enquanto ninguem tiver
    // reordenado. Sem isto o primeiro movimento em Ajustes reembaralhava a home
    // inteira em vez de mover uma fileira — ver fil_espelhar_ordem. O titulo
    // vai junto para a chave resgatada de tabela cheia nao mostrar a si mesma.
    fil_espelhar_ordem(ch, ti, destino);
    // #392: fil_unir projeta apenas as chaves presentes. Sem reservar as
    // anteriores, CW sobe na Home parcial e desce a cada resposta da rede.
    // Reusa a fileira vazia (titulo, zero colunas), sem dados nem GET novos.
    int temCw = 0;
    for (int i = 0; i < destino; i++)
      if (!strcmp(fileiras[i].chave, "continue_watching")) temCw = 1;
    if (reservaEstado != 2 && temCw && fil_tem_ordem() && !fil_oculta("continue_watching")) {
      int cw = -1;
      for (int i = 0; i < fil_n(); i++)
        if (!strcmp(fil_chave(i), "continue_watching")) { cw = i; break; }
      for (int i = 0; i < cw && destino < MAX_FIL; i++) {
        const char *key = fil_chave(i);
        if (fil_linha_origem(i) == FIL_ORIGEM_APP || fil_estado(i) != FIL_NA_HOME) continue;
        int existe = 0;
        for (int j = 0; j < destino; j++) if (!strcmp(fileiras[j].chave, key)) existe = 1;
        if (existe) continue;
        if (!reservaEstado) { reservaDesde = SDL_GetTicks(); reservaEstado = 1; }
        Fileira *f = &fileiras[destino];
        memset(f, 0, sizeof *f);
        snprintf(f->chave, sizeof f->chave, "%s", key);
        snprintf(f->titulo, sizeof f->titulo, "%s", fil_titulo(i));
        f->ini = -1;
        f->tipoAuto = FILEIRA_NORMAL;
        int t = formaDaFileira(key);
        f->tipo = t == FIL_TIPO_AUTO ? FILEIRA_NORMAL : tipoDaEscolha(t);
        if (m6_ativo() && !m6_dinamica()) f->tipo = m6TipoEfetivo(f->tipo);
        f->escala = fil_escala(key); f->fator = fil_tipo_fator(t);
        ch[destino++] = f->chave;
      }
    }
    // "Retomar agora" e contexto do player, nao fileira de catalogo: fica presa
    // no topo, fora da ordem e fora do liga/desliga. Ela aparece por causa de
    // uma sessao interrompida e desaparece sozinha; deixar a pessoa mover ou
    // desligar uma fileira que ela nao controla seria um ajuste fantasma.
    if (destino > 0 && !strcmp(fileiras[0].chave, "last_session"))
      arranjo[w++] = fileiras[0];
    q = fil_unir(ch, destino, ord, MAX_FIL);
    int offTv = 0, offConta = 0;
    for (k = 0; k < q && w < MAX_FIL; k++) {
      Fileira *f = &fileiras[ord[k]];
      int j, repetida = 0;
      if (!strcmp(f->chave, "last_session")) continue;
      if (fil_oculta(f->chave)) { offTv++; continue; }
      if (f->tipo == FILEIRA_CATALOGOS && (catordem_oculta(f->chave, f->chave) && !fil_adicionada_na_tv(f->chave))) { offConta++; continue; }
      // UMA FILEIRA POR CHAVE (issue #127, "Proximos episodios" duplicada na
      // C9 do dono). A chave e a identidade da fileira em todo o resto — foco,
      // rolagem, registro, ordem —, e duas com a mesma chave desenhariam o
      // mesmo conteudo duas vezes. Nenhum caminho medido produz isso, mas a
      // home tem de ser idempotente sobre o que chega; e o log diz de onde
      // veio se voltar a acontecer.
      for (j = 0; j < w && !repetida; j++) repetida = !strcmp(arranjo[j].chave, f->chave);
      if (repetida) {
        printf("[home] fileira repetida descartada: %s\n", f->chave);
        continue;
      }
      arranjo[w++] = *f;
    }
    // QUANTAS FILEIRAS ESTE CORTE ENGOLIU. O aviso do fim da home contava so
    // `desc_catalogos_fora()` — catalogos que a DESCOBERTA nao chegou a pedir.
    // O corte daqui e outro: ele acontece depois, sobre a lista ja montada, e
    // pega tambem as fileiras de COLECAO, que nao passam pela descoberta.
    //
    // E o relato do rawldon (#30): ligar o Trakt fez colecoes sumirem da home.
    // Nao sumiram — foram empurradas para fora do limite pelas fileiras que o
    // Trakt trouxe, e como elas nao sao catalogo, o aviso que existe desde o
    // #11 nao dizia nada. Silencio, que e exatamente o defeito que aquele aviso
    // foi criado para nao deixar acontecer.
    //
    // Fileira que a pessoa DESLIGOU nao conta: ela ja saiu no laco acima, e
    // anunciar como "cabe mais uma" o que ela mandou embora seria ruido.
    // O LIMITE CONTA O QUE CUSTA REQUISICAO, E SO ISSO.
    //
    // A definicao esta escrita em descoberta.c, onde o mesmo numero e aplicado:
    // "corta o que vai ser PEDIDO pela rede, e nao o desenho: sete fileiras tem
    // de custar sete GET, senao o ajuste economiza pixel e nao trabalho".
    //
    // Aqui ele estava sendo aplicado uma SEGUNDA vez, sobre a lista ja montada,
    // e nessa lista entram coisas que nao pedem nada a rede: as fileiras de
    // COLECAO (pastas que ja estao em memoria) e as fixas — "Continuar
    // assistindo", "Amigos assistindo", "Retomar agora". Elas consumiam vagas
    // de um orcamento que existe para poupar REDE, e o que sobrava do teto era
    // cortado pelo fim — que e onde as colecoes entram (ver o bloco de col_n()
    // acima). Com o Trakt ligado, as fileiras dele empurravam o corte para
    // cima e as colecoes eram as primeiras a cair. E a metade do #30 que o
    // conserto da assinatura nao resolvia.
    //
    // Agora so conta quem tem `base` e `catId`, que e exatamente o par que
    // define um catalogo de addon — a mesma condicao que decide o card
    // "Ver tudo" mais acima. MAX_FIL continua sendo o teto duro da estrutura.
    // COMPACTA, NAO TRUNCA. Truncar no primeiro catalogo excedente jogaria fora
    // tudo que vem DEPOIS dele — e as fileiras de colecao entram justamente no
    // fim da lista. O corte tem de pular o catalogo que passou do orcamento e
    // seguir, deixando passar quem nao pede rede.
    { int q2, rede = 0, mantidas = 0, naFila = 0, fora = 0, alem = 0;
      for (q2 = 0; q2 < w; q2++) {
        int pedeRede = arranjo[q2].base[0] && arranjo[q2].catId[0];
        // FILA NAO DESENHA. Editor e Home usam a mesma cota de catalogos;
        // colecoes e fixas ficam fora dela. Catalogo na fila ou fora nao
        // entra; abre vaga sozinho quando o estado muda na remontagem.
        if (pedeRede) {
          int est = fil_estado_chave(arranjo[q2].chave);
          if (est == FIL_NA_FILA) { naFila++; continue; }
          if (est == FIL_FORA) { fora++; continue; }
        }
        if (pedeRede && ++rede > lim) { alem++; continue; }
        if (mantidas != q2) arranjo[mantidas] = arranjo[q2];
        mantidas++;
      }
      cortadasPeloLimite = w - mantidas;
      // #545: which rows the catalogue had and the Home did not draw, by reason.
      snprintf(motivoCorte, sizeof motivoCorte, "off on TV %d, off on account %d, "
               "queued %d, out %d, over limit %d", offTv, offConta, naFila, fora, alem);
      w = mantidas; }
    memcpy(fileiras, arranjo, sizeof(Fileira) * (size_t)w);
    destino = w;
  }
  // STREAMING NA BARRA (so no layout Dinamica; dono, 01/10/2026, foto do app
  // da Apple TV): a fileira de colecao do grupo "Streaming" (Netflix, Prime
  // Video...) sai da home e as pastas dela viram uma secao da barra aberta
  // (menu.c). Depois do corte acima de proposito: fileira que a pessoa
  // desligou em Ajustes nao reaparece na barra. Ordem = a da fileira.
  nStreamBarra = 0;
  if (ajustes_home_layout() == HOME_LAYOUT_DINAMICA && !m6_dinamica()) {
    int q;
    for (q = 0; q < destino; q++) {
      if (fileiras[q].tipo != FILEIRA_CATALOGOS ||
          strncmp(fileiras[q].chave, "collection_", 11) ||
          strcasecmp(fileiras[q].titulo, "Streaming")) continue;
      nStreamBarra = fileiras[q].n < MAX_CARDS ? fileiras[q].n : MAX_CARDS;
      memcpy(streamBarra, fileiras[q].folders, sizeof(int) * (size_t)nStreamBarra);
      memmove(fileiras + q, fileiras + q + 1, sizeof(Fileira) * (size_t)(destino - q - 1));
      destino--;
      printf("[home] Streaming na barra (Dinamica): %d pastas\n", nStreamBarra);
      break;
    }
  }
  // "PROXIMOS EPISODIOS" LOGO ABAIXO DA RETOMADA (issue #127) — e onde o web
  // poe a `upcoming_section`. Mesma forma, tamanho e tipo da retomada (a copia
  // leva o que fil_tipo/fil_escala decidiram para ela). Retomada escondida pela
  // pessoa leva esta junto; retomada que ficou SO com futuros da o lugar a esta,
  // em vez de sobrar um cabecalho sem card.
  if (nProxHome) {
    int c = -1, q, ja = 0;
    for (q = 0; q < destino; q++) {
      if (c < 0 && !strcmp(fileiras[q].chave, "continue_watching")) c = q;
      if (!strcmp(fileiras[q].chave, "upcoming_section")) ja = 1;
    }
    if (c >= 0 && !ja) {
      Fileira u = fileiras[c];
      u.n = nProxHome;
      memcpy(u.itens, proxHome, sizeof(int) * (size_t)nProxHome);
      u.usaItens = 1;
      u.verTudo = 0;
      snprintf(u.titulo, sizeof u.titulo, "%s", "Pr\xc3\xb3ximos epis\xc3\xb3""dios");
      snprintf(u.chave, sizeof u.chave, "upcoming_section");
      if (fileiras[c].n < 1) fileiras[c] = u;
      else if (destino < MAX_FIL) {
        memmove(fileiras + c + 2, fileiras + c + 1, sizeof(Fileira) * (size_t)(destino - c - 1));
        fileiras[c + 1] = u;
        destino++;
      }
    }
  }
  // CARTAO DE DICA DO FAROL (P2, issue 48): entra como coluna 0 da PRIMEIRA
  // fileira do Farol visivel e elegivel na Home (normalmente farol_gosto1).
  // A cota so e gasta quando ja existe fileira elegivel visivel; na virada do
  // dia com a mesma geracao de cena, a dica vencida e invalidada sem recompor.
  if (!sofaAtivo) dicaSincronizarCache();
  for (r = 0; r < destino; r++) {
    fileiras[r].temDica = 0;
    fileiras[r].dicaFocavel = 0;
  }
  if (!sofaAtivo) {
    int rDica = -1;
    for (r = 0; r < destino; r++) {
      if (fileiraElegivelDica(&fileiras[r])) { rDica = r; break; }
    }
    if (rDica >= 0 && !homeOculta) {
      if (!dicaCache.ativa && cenaGer != dicaCenaGer) {
        if (faroldica_preparar()) {
          dicaCenaGer = cenaGer;
          dicaSincronizarCache();
        }
      }
      if (dicaCache.ativa) {
        int capD = MAX_CARDS - (fileiras[rDica].verTudo ? 1 : 0);
        fileiras[rDica].temDica = 1;
        fileiras[rDica].dicaFocavel = faroldica_focavel(&dicaCache);
        if (fileiras[rDica].n < capD) fileiras[rDica].n++;
        dicaCenaGer = cenaGer;
      }
    }
  }
  ultDicaRev = sofaAtivo ? dicaRev : dicaCacheGer;
  nFileiras = destino;
  heroSetRev = 0; // Row contents can change without changing either count.
  retomarAplicada = retomarRev;
  ultimaRevisao = revisao;
  filsAplicadas = nCat;
  prefsAplicadas = assin;
  // AS MOLAS DO FOCO NAO ZERAM NA REMONTAGEM (dono, 14/12/2026). Na abertura
  // cada catalogo que chega remonta as fileiras; zerar animFoco/animFocoFil
  // aqui fazia o cartao em foco encolher e crescer de novo a cada chegada —
  // "parece alguem clicando repetidamente". As molas seguem de onde estao e
  // so caminham para o alvo novo; o reset completo continua em home_esquecer.
  memset(m6BriA, 0, sizeof m6BriA);
  m6DinHeroRedA = 1.0f;
  memset(heroEspecialCol, 0, sizeof heroEspecialCol);
  memset(heroEspecialAnt, 0, sizeof heroEspecialAnt);
  memset(heroEspecialAlpha, 0, sizeof heroEspecialAlpha);
  memset(revArte, 0, sizeof revArte);
  memset(velX, 0, sizeof velX);
  float rolava[MAX_FIL]; memcpy(rolava, scrollX, sizeof rolava);
  memset(scrollX, 0, sizeof scrollX);
#ifdef NV_TOUCH_UI
  memset(toqueLivreX, 0, sizeof toqueLivreX); toqueFileira = -1;
#endif
  memset(bordaFil, 0, sizeof bordaFil);
  for (r = 0; r < nFileiras; r++)
    for (int a = 0; a < nAntigas; a++)
      if (fileiras[r].chave[0] && !strcmp(fileiras[r].chave, antigas[a].chave)) {
#ifdef NV_TOUCH_UI
        toqueLivreX[r] = livresAntes[a];
        if (a == toqueAntes) toqueFileira = r;
#endif
        if(fileiras[r].tipo==FILEIRA_TOP10 && antigas[a].tipo==FILEIRA_TOP10 &&
           !antigas[a].stackN && antigas[a].verTudo && fileiras[r].stackN) {
          if (antigas[a].grupoAberto && m6_ativo())
            m6AbrirGrupo(&fileiras[r], antigas[a].grupoAberto - 1);
          else {
            fileiras[r].n=fileiras[r].stackN;
            fileiras[r].stackN=0;fileiras[r].verTudo=1;
          }
        }
        break;
      }
  expZerar();
  referenciasArteFileira = referenciasArteHero = 0;
  if (nFileiras < 1) return;
  {
    int cols[MAX_FIL], k;
    // PRESERVAR O FOCO. focus_iniciar faz memset e zera fileira e coluna, e a
    // descoberta agora publica o catalogo A CADA FILEIRA que chega da rede —
    // sao ~16 publicacoes nos primeiros segundos. Com o reset, o foco do dono
    // saltaria para o primeiro card umas dezesseis vezes enquanto ele tenta
    // navegar. Antes isso nao aparecia porque a publicacao era unica.
    //
    // A fileira e reencontrada pela CHAVE do catalogo, nao pelo indice: uma
    // fileira nova pode entrar no meio (a ordem vem de art/fileiras.txt), e o
    // indice antigo passaria a apontar para outra coisa.
    for (k = 0; k < nFileiras; k++) {
      if (fileiras[k].tipo == FILEIRA_SOCIAL) {
        fileiras[k].n = socialRowCols(&fileiras[k]);
        fileiras[k].verTudo = 0;
      }
      cols[k] = fileiras[k].n + (fileiras[k].verTudo ? 1 : 0);
    }
    focus_iniciar(&foco, nFileiras, cols);
    posAplicarTabela(posViva, nPosViva, posVivaFoco, posVivaCol);
    // Garante que nenhuma fileira com dica nao focavel (acao: nada) fique com
    // foco ou coluna lembrada na coluna 0.
    for (k = 0; k < nFileiras; k++) {
      int cMin = fileiraColMin(&fileiras[k]);
      if (foco.colunaLembrada[k] < cMin) foco.colunaLembrada[k] = cMin;
    }
    if (foco.fileira >= 0 && foco.fileira < nFileiras) {
      int cMin = fileiraColMin(&fileiras[foco.fileira]);
      if (foco.coluna < cMin) foco.coluna = cMin;
    }
    // Prova de estilos: Heroi tem UM cartao, e passar por ele fazia a fileira esquecer o
    // titulo em que a pessoa estava.
    if (estColuna >= 0 && foco.fileira >= 0 && foco.fileira < nFileiras && cols[foco.fileira] > 0)
      foco.coluna = foco.colunaLembrada[foco.fileira] = estColuna < cols[foco.fileira] ? estColuna : cols[foco.fileira] - 1;
    // A ROLAGEM LATERAL FICA (dono, 25/12/2026): zerada aqui, cada estilo provado no Row
    // style puxava a fileira do comeco ate o cartao em foco. Forma nova: ja nasce no lugar.
    for (k = 0; k < nFileiras; k++)
      for (int a = 0; a < nAntigas; a++)
        if (fileiras[k].chave[0] && !strcmp(fileiras[k].chave, antigas[a].chave)) {
          if (fileiras[k].tipo != FILEIRA_PALCO && cols[k] > 0)
            scrollX[k] = fileiras[k].tipo == antigas[a].tipo ? rolava[a]
                       : alvoScrollFil(k, foco.colunaLembrada[k], rolava[a], 0.0f);
          break;
        }
    // Rebase saved IDs on the restored columns. Otherwise navigation back
    // onto an old column can resurrect its previous ID on the next rebuild.
    nPosViva = 0;
    posCapturar();
    if (expGuarda && expItem[0] && foco.fileira < MAX_FIL && foco.coluna < MAX_CARDS) {
      char ch[192], it[64];
      posItemEmFoco(ch, sizeof ch, it, sizeof it);
      if (!strcmp(ch, expChave) && !strcmp(it, expItem)) {
        expFileira = foco.fileira; expColuna = foco.coluna; expDesde = expGuardaDesde;
        expA[expFileira][expColuna] = expAbre = expGuardaA;
        expArte[expFileira][expColuna] = expGuardaArte;
      }
    }
  }
  // Diz TAMBEM o limite e quantas vinham do catalogo. Com um numero so, uma
  // home de 5 fileiras nao distinguia "o limite e 5" de "so 5 catalogos
  // responderam" — as duas perguntas que o dono faz quando a home vem curta.
  printf("[home] %d fileiras na tela (limite %d, %d fileira(s) no catalogo; fora da tela: %s)\n",
         nFileiras, fil_limite(), nCat, motivoCorte);
}

int home_tem_fileiras(void) { return nFileiras > 0; }
// Chave da fileira sob o foco ("" com o destaque em foco) e quantos cartoes ela
// tem na tela agora (com o filtro de vistos). Para os testes de tela.
const char *home_fileira_focada(void) {
  return (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras) ? fileiras[foco.fileira].chave : "";
}
int home_coluna_focada(void) {
  return (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras) ? foco.coluna : -1;
}
int home_fileiras_n(void) { return nFileiras; }
const char *home_fileira_chave(int i) { return (i >= 0 && i < nFileiras) ? fileiras[i].chave : ""; }
int home_fileira_n(const char *chave) {
  for (int r = 0; r < nFileiras; r++) if (!strcmp(fileiras[r].chave, chave)) return fileiras[r].n;
  return -1;
}

// As artes dos primeiros itens da fileira (deitadas ou cartazes), para as
// miniaturas do Estilo da fileira. Ponteiros do catalogo: valem neste quadro.
int home_fileira_artes(const char *chave, int deitada, const char **url, int max) {
  int k = 0;
  for (int r = 0; r < nFileiras; r++) {
    const Fileira *f = &fileiras[r];
    if (strcmp(f->chave, chave)) continue;
    for (int c = 0; c < f->n && k < max; c++) {
      const char *u = NULL;
      if (f->tipo == FILEIRA_CATALOGOS) {
        const ColFolder *p = col_folder(f->folders[c]);
        if (p) u = p->cover;
      } else {
        const int ic = fileiraItemIndice(f, c);   // o card do Sense nao e titulo da fileira
        const CatItem *ci = ic >= 0 ? cat_item(ic) : NULL;
        if (ci) u = deitada && ci->backdrop[0] ? ci->backdrop : ci->poster[0] ? ci->poster : ci->backdrop;
      }
      if (u && u[0]) url[k++] = u;
    }
    break;
  }
  return k;
}

// A HOME DE OUTRO PERFIL ABRE NO TOPO, como no arranque: destaque em foco,
// fileira 0 no primeiro cartaz, sem rolagem, e a memoria de posicao da sessao
// esquecida — ela e das fileiras do perfil anterior, e a proxima remontagem a
// reaplicaria por chave (Continuar assistindo, Em alta...) no perfil novo.
void home_ir_topo(void) {
  int r;
  hb.foco = HB_PLAY;
#ifdef NV_TOUCH_UI
  toqueHomeLimpar();
  toqueHeroCancelar();
#endif
  focoHero = 1;
  foco.fileira = 0;
  foco.coluna = 0;
  memset(foco.colunaLembrada, 0, sizeof foco.colunaLembrada);
  for (r = 0; r < MAX_FIL; r++) { scrollX[r] = 0.0f; velX[r] = 0.0f; }
  scrollY = layout_desktop_ativo() ? -empurraHero() : 0.0f;
  m6SubidaAviso = 0;
  velY = 0.0f;
  m6DinHeroRedA = 1.0f;
  nPosViva = 0;
  posVivaFoco[0] = posVivaVizAbaixo[0] = posVivaVizAcima[0] = 0;
  posVivaCol = 0;
  sairPerguntadoEm = 0;
  backPressionando = backLongDisparado = backConsumirSoltura = 0;
  backDesde = 0;
  heroUltTecla = SDL_GetTicks();
}
int home_rolando(void) {
  if (fabsf(velY) > 6.0f) return 1;
  for (int i = 0; i < MAX_FIL; i++) if (fabsf(velX[i]) > 6.0f) return 1;
  return 0;
}

// A HOME SE MONTA POR TRAS DA ESCOLHA DE PERFIL (app.c), mas NAO E PINTADA. Sem
// isto o carrossel girava no vazio: marcava o proximo desejo a cada 7 s, o
// desenho (quem efetiva a troca) nunca rodava e o desejo ficava preso — medido
// na C9 (08/10, 2.0.3): 38 min na escolha de perfil, 0 linhas `[hero] espera` e
// 327 de `pre-busca nao saiu: desejado=322`. Escondida, vale o mesmo que o
// detalhe/player na frente: o hero nao muda e o relogio e rearmado na volta.
void home_oculta(int oculta) { homeOculta = oculta ? 1 : 0; }
// O painel de Salvos/Social na frente: a home de tras fica congelada numa copia
// (spainel_fundo) e so e desenhada nas repinturas dela, entao o carrossel nao
// pode girar por baixo: a troca e efetivada no DESENHO e uma repintura caia no
// quadro inicial dela (texto em opacidade 0, arte velha ja despejada), que a
// copia guardava ate fechar o painel (relato do dono, 13/10: sem fileiras e sem
// destaque atras do painel).
// 2 = a copia parada esta na tela (Salvos, Sense, Busca cheia): nem a troca do
// destaque nem a abertura do cartao em foco andam por baixo, senao ao fechar a
// Home sai da copia ja noutra pose, num corte. 1 = o menu, com a Home viva atras.
static int homePainel, homePainelFoi;
void home_painel_aberto(int aberto) { homePainel = aberto; }
static int homeSobMenu;
static float sobMenuFade = 1.0f;
// A copia do destaque sai sob a barra e com Row style aberto: a fileira da previa
// sobe para o lugar dela.
static float copiaHeroAlfa(void) { return sobMenuFade * (1.0f - ctx_estilo_t()); }
void home_sob_menu(int sim) { homeSobMenu = sim ? 1 : 0; }

// Pede (uma vez por posicao) a arte do hero de heroAtual+-1, em prioridade
// baixa. Barato no quadro: depois de pedidos os dois, so compara dois inteiros;
// enquanto a URL nao resolve (catalogo chegando) tenta no maximo a cada 250 ms.
static void heroPedirLogo(const CatItem *ci, int lay, int cheio);
extern __attribute__((weak)) void desc_localizar_destaque(const int *idx, int n);
static int heroInfoItem = -1;
static void heroPreBuscarInfo(int indice) {
  if (indice < 0 || heroInfoItem == indice) return;
  heroInfoItem = indice;
  int lista[3] = { indice, -1, -1 }, n = 1;
  if (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras) {
    const Fileira *f = &fileiras[foco.fileira];
    for (int d = -1; d <= 1; d += 2) {
      int col = foco.coluna + d;
      if (col >= 0 && col < f->n) {
        int idxV = fileiraItemIndice(f, col);
        if (idxV >= 0) lista[n++] = idxV;
      }
    }
  }
  desc_sinopse_hero(lista, n);
  if (desc_localizar_destaque) desc_localizar_destaque(lista, n);
  heroPedirLogo(cat_item_exato(indice), ajustes_home_layout(), focoHero);
  // Logo dos vizinhos: nivel de logo (fura os fundos) e o MESMO teto do hero,
  // para a chegada nao promover nem decodificar de novo.
  for (int k = 1; k < n; k++)
    heroPedirLogo(cat_item_exato(lista[k]), ajustes_home_layout(), focoHero);
}
static void heroAquecerVizinhos(Uint32 agora) {
  int n = heroNLista(), pos, d;
  if (heroAtual != heroVizBase) { heroVizBase = heroAtual; heroVizFeito = 0; heroVizTentaEm = 0; }
  if (n < 2 || heroVizFeito == 3) return;
  if (heroVizTentaEm && agora - heroVizTentaEm < 250) return;
  heroVizTentaEm = agora ? agora : 1;
  pos = heroPosDe(heroAtual);
  if (pos < 0) return;
  for (d = -1; d <= 1; d += 2) {
    const int bit = d < 0 ? 1 : 2;
    int viz = heroIdxEm((pos + d + n) % n);
    const char *arte;
    if (heroVizFeito & bit) continue;
    if (viz < 0 || viz == heroAtual || (d > 0 && n == 2)) { heroVizFeito |= bit; continue; }
    // O logo vai ANTES da arte e sem esperar por ela: pedido como logo (nivel
    // 2) ele fura a fila dos fundos, que era onde o aquecimento a 128 px
    // (nivel 0) ficava parado — o logo do vizinho chegava depois da virada.
    heroPedirLogo(cat_item_exato(viz), ajustes_home_layout(), focoHero);
    arte = arte_por_identidade(viz, 2);
    if (!arte) continue;
    heroVizFeito |= bit;
    (void)tex_obter_hero_quente(arte);
    printf("[hero] pre-busca vizinho %s hash=%08lx\n", d < 0 ? "anterior" : "proximo",
           tex_hash_public(arte));
    fflush(stdout);
  }
}

// SEGURAR OK no card do Sense: ele gira e mostra as opcoes. 0 = o foco nao esta nele.
static int dicaVerso(void) {
  if (!sensecard_abrir || focoHero || foco.fileira < 0 || foco.fileira >= nFileiras || !fileiraNoDica(&fileiras[foco.fileira], foco.coluna)) return 0;
  dicaSincronizarCache();
  if (sofaAtivoNaHome() || !temAncoraFoco || !dicaCache.ativa || !dicaCache.focavel) return 1;
  const Fileira *fd = &fileiras[foco.fileira];
  dicaCapas(fd, &dicaFil);
  snprintf(dicaFil.chave, sizeof dicaFil.chave, "%s", fd->chave);
  snprintf(dicaFil.titulo, sizeof dicaFil.titulo, "%s", fd->titulo);
  dicaFil.nTitulos = fd->n - 1;
  dicaFil.nMot = farol_motivos ? farol_motivos(fd->chave, dicaFil.mot, 4) : 0;
  sensecard_abrir(&dicaCache, &dicaFil, ancoraFoco, raioDe(ancoraFoco.w, ancoraFoco.h));
  return 1;
}
static void dicaExecutar(SenseCardAcao a);
static void dicaIr(FarolDica d, SenseCardAcao a);
static void dicaPrincipal(void) { if (dicaCache.ativa && dicaCache.focavel) dicaExecutar(SC_PRINCIPAL); }
// O que a pessoa escolheu no verso do card.
static void dicaCardAcao(void) {
  char chave[64] = "";
  const SenseCardAcao a = sensecard_pediu ? sensecard_pediu(chave, sizeof chave) : SC_NADA;
  if (a == SC_NADA) return;
  dicaSincronizarCache();
  printf("[sense] card acao=%d\n", (int)a); fflush(stdout);
  if (a == SC_TROCAR) { if (farol_trocar_titulos && farol_trocar_titulos(chave)) home_fm1_iniciar(chave); return; }
  if (a == SC_OCULTAR) { homefil_ocultar(chave); return; }
  if (a == SC_ESTILO) {
    for (int i = 0; i < nFileiras; i++) if (!strcmp(fileiras[i].chave, chave)) { ctx_abrir_fileira(chave, fileiras[i].titulo); ctx_ok_solto(); break; }
    return;
  }
  if (a == SC_HOJE_NAO) { if (faroldica_adiar) faroldica_adiar(); dicaSincronizarCache(); return; }
  dicaExecutar(a);
}
static void dicaExecutar(SenseCardAcao a) {
  if (!dicaCache.ativa) return;                 // virou o dia com o card aberto
  if (sensepag_abrir && a == SC_PRINCIPAL && !dicaCache.alvo[0]) {   // o card e a porta de uma pagina do Sense
    const int t = dicaCache.tipo;
    if (sensepag_abrir(t == FD_TIPO_HOME ? SPG_HOME : t == FD_TIPO_SEMANA ? SPG_SEMANA : t == FD_TIPO_NOITE ? SPG_NOITE : SPG_DUELO)) return;
    if (t >= FD_TIPO_HOME) { sensepag_abrir(SPG_DUELO); return; }   // a pagina ficou sem assunto: o OK nunca fica mudo
  }
  dicaIr(dicaCache, a);
}
static void dicaIr(FarolDica d, SenseCardAcao a) {
  if (a == SC_SALVAR) {
    if (faroldica_salvar_alternar) faroldica_salvar_alternar(&d);
    return;
  }
  if (d.acao != FP_ACAO_ESCOLHA && !(d.acao == FP_ACAO_COMPARAR && a == SC_PRINCIPAL)) d.acao = a == SC_PRINCIPAL && d.tocavel ? FP_ACAO_TOCAR : FP_ACAO_ABRIR;
  const FarolDicaExec ex = faroldica_executar(&d);
  if (!ex.ok || (ex.tipo != FD_EXEC_ABRIR && ex.tipo != FD_EXEC_TOCAR)) return;
  const CatItem *ci = ex.catIdx >= 0 ? cat_item_exato(ex.catIdx) : NULL;
  if (ci) farolsinal_origem(ci, FS_ORIGEM_FAROL);
  itemFoco.indice = ex.catIdx;
  itemFoco.rect   = temAncoraFoco && strcmp(d.id, "pagina") ? ancoraFoco : (GfxRect){ 0, 0, 0, 0 };
  itemFoco.arte   = ex.catIdx >= 0 ? arte_por_identidade(ex.catIdx, 0) : NULL;
  itemFoco.titulo = ci ? ci->titulo : d.alvoTitulo[0] ? d.alvoTitulo : dicaCache.alvoTitulo;
  itemFoco.genero = ci ? ci->genero : NULL;
  itemFoco.meta   = ci ? ci->meta : NULL;
  publicarItemFoco();
  if (ex.tipo == FD_EXEC_TOCAR) { farolAlvoDefinir(&d, &ex); pedidoTocar = 1; }
  else pedidoAbrir = 1;
  itemPreso.ativo = 1; itemPreso.pagina = !strcmp(d.id, "pagina"); itemPreso.item = itemFoco; itemPreso.sessao = itemFocoSessao; itemPreso.catRev = itemFocoCatalogo; itemPreso.alvo = farolAlvoPend;
}

// O FIO segue o foco na fileira do Sense: acende com 0,60 s parado e, aceso, acompanha.
static void fioSeguir(float dt, Uint32 agora) {
  static char chave[64], visto[64]; static int col = -1; static Uint32 desde;
  if (!sensefio_mostrar || !farolfio_de) return;
  const int na = !focoHero && !homeRetratoTelefone() && foco.fileira >= 0 && foco.fileira < nFileiras && farol_fileira(fileiras[foco.fileira].chave) && !sofaAtivoNaHome() &&
                 foco.coluna >= 0 && foco.coluna < fileiras[foco.fileira].n && !fileiraNoDica(&fileiras[foco.fileira], foco.coluna) && dicaPodeAbrir(foco.fileira);
  const CatItem *ci = na ? cat_item_exato(fileiraItemIndice(&fileiras[foco.fileira], foco.coluna)) : NULL;
  if (!ci || !ci->imdb[0]) { sensefio_apagar(); col = -1; visto[0] = 0; }
  else {
    const Fileira *F = &fileiras[foco.fileira];
    if (col != foco.coluna || strcmp(chave, F->chave)) { col = foco.coluna; snprintf(chave, sizeof chave, "%s", F->chave); desde = agora; }
    if (strcmp(visto, ci->imdb) && !ctx_aberto() && agora - desde >= (sensefio_aceso() ? SENSEFIO_TROCA_MS : SENSEFIO_ESPERA_MS)) {
      static FarolFio fio; const char *m = farol_motivo(F->chave, foco.coluna - (F->temDica ? 1 : 0), ci->imdb);
      snprintf(visto, sizeof visto, "%s", ci->imdb);
      char fr[200]; if (farolfio_de(perfis_ativo() > 0 ? perfis_ativo() : 1, ci, &fio)) { const FarolFioProva *pv = &fio.ev[fio.nEv - 1]; if (pv->terminou) { snprintf(fr, sizeof fr, i18n("Porque você terminou %s."), pv->titulo); m = fr; } else if (!m || strstr(m, fio.quem)) { snprintf(fr, sizeof fr, "%s", ci->titulo); m = fr; } sensefio_mostrar(&fio, m, ci); } else sensefio_apagar();
    }
  }
  sensefio_passo(dt);
}
// Quanto o foco para em cada cartao, e em que forma (Sua Home do seu jeito).
static void usoSeguir(Uint32 agora) {
  static int fil = -1, col = -1, cena; static Uint32 desde;
  if (!usofil_parou || focoHero || foco.fileira < 0 || foco.fileira >= nFileiras) { fil = -1; if (usofil_passo) { usofil_na_home(); usofil_passo(); } return; }
  usofil_na_home(); usofil_passo();
  if (fil == foco.fileira && col == foco.coluna) return;
  if (fil >= 0 && desde) usofil_parou(cena, (float)(agora - desde) / 1000.0f);
  fil = foco.fileira; col = foco.coluna; desde = agora;
  { const Fileira *F = &fileiras[fil]; cena = F->tipo == FILEIRA_LARGA || F->tipo == FILEIRA_DESTAQUE || F->tipo == FILEIRA_DESTAQUE_QUADRADO || F->tipo == FILEIRA_PALCO || (F->tipo == FILEIRA_NORMAL && ajustes_posteres_deitados()); if (F->tipo == FILEIRA_CONTINUE || F->tipo == FILEIRA_SOCIAL || F->tipo == FILEIRA_CATALOGOS || fileiraNoDica(F, col)) desde = 0; }
}
static void home_atualizar_(float dt, Uint32 agora) {
  dicaCardAcao();
  { static FarolDica pg; int tocar; if (sensepag_pediu && sensepag_pediu(&pg, &tocar)) dicaIr(pg, tocar ? SC_PRINCIPAL : SC_DETALHES); }
  fioSeguir(dt, agora);
  usoSeguir(agora);
  sensefileira_atualizar_diario();
  modal21_p5_atualizar(&sairP5, dt);
  if (sairModalAberto && sairP5.estado == M21_FECHADO) sairModalAberto = 0;
  curadoria_passo();   // a curadoria da fileira Herói, no seu tempo (curadoria.h)
  if (backPressionando) {
    int noDica = !focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
                 fileiraNoDica(&fileiras[foco.fileira], foco.coluna);
    if (!noDica || sofaAtivoNaHome()) {
      backPressionando = 0; backDesde = 0;
    } else if (!backLongDisparado && backDesde && agora - backDesde >= NV_HOLD_MS) {
      backLongDisparado = 1;
      backConsumirSoltura = 1;
      backPressionando = 0;
      backDesde = 0;
      faroldica_dispensar();
      dicaSincronizarCache();
    }
  }
#ifdef NV_TOUCH_UI
  if (!layout_rolagem_livre()) { toqueHomeLimpar(); toqueHeroCancelar(); }
#endif
  if (!menu_ocupado(agora)) {
    sincronizarFileiras();
    homeAtualizarReferenciasArte();
  }
  if (focoHero && semDestaqueTV()) {
    const int p = primeiraFileiraNavegavel();
    if (p >= 0) {
      focoHero = 0;
      foco.fileira = p;
      foco.coluna = foco.colunaLembrada[p] = fileiraColMin(&fileiras[p]);
    }
  }
  // A FILEIRA DE AMIGOS tem tantas colunas quantos rostos (+ "Adicionar"), e
  // isso muda sem o catalogo mudar (um amigo novo chega do recomenda.c).
  for (int r = 0; r < nFileiras; r++) {
    if (fileiras[r].tipo != FILEIRA_SOCIAL) continue;
    int focada = !focoHero && foco.fileira == r;
    int c = focada ? foco.coluna : foco.colunaLembrada[r];
    amigosfil_atualizar(dt, focada, &c);
    int nc = socialRowCols(&fileiras[r]);
    if (fileiras[r].n != nc || fileiras[r].verTudo) {
      fileiras[r].n = nc; fileiras[r].verTudo = 0;
      if (r < FOCUS_MAX_FILEIRAS) foco.nColunas[r] = nc;
    }
    if (focada && nc <= 0) {
      int p = primeiraFileiraNavegavel();
      if (p >= 0) { foco.fileira = p; foco.coluna = foco.colunaLembrada[p]; }
      else focoHero = 1;
    } else if (focada) {
      if (c >= nc) c = nc - 1;
      if (c < 0) c = 0;
      foco.coluna = c;
      if (r < FOCUS_MAX_FILEIRAS) foco.colunaLembrada[r] = c;
    }
  }
  // Primeira batida da home viva: ancora o ocio do carrossel no "agora", nao
  // no zero do BSS (ver nota em heroUltTecla).
  if (!heroUltTecla) heroUltTecla = agora;

  // A Home continua atualizando catalogo e progresso enquanto uma tela de
  // detalhe/player esta na frente, mas o hero nao pode mudar escondido. Se a
  // troca vencer nesse intervalo, a volta exibiria uma arte que nunca foi
  // observada e a seleção de logo poderia divergir do detalhe que acabou de
  // sair. O relógio é rearmado na volta, preservando a escolha visível.
  const int heroOculto = detail_aberto() || player_aberto() || homeOculta || homePainel;
  if (homePainel) homePainelFoi = 1;
  static int heroOcultoAntes;
  if (heroOculto) {
    if (!heroOcultoAntes) {
      // Um desejo armado antes da abertura nao pode ser efetivado pelo
      // desenho que ainda aparece por baixo durante a transição.
      heroDesejado = -1;
      heroPendenteEm = agora;
    }
    heroUltTecla = agora;
    heroOcultoAntes = 1;
  } else if (heroOcultoAntes) {
    heroUltTecla = agora;
    heroPendenteEm = agora;
    heroTrocaEm = agora + NV_HERO_INTERVALO_MS;
    heroDesejado = -1;
    heroOcultoAntes = 0;
    // Fechar o painel nao e "voltar de outra tela" (a copia mantem
    // fileirasVistasEm fresco, ver home_fileiras_vistas), entao `reentra` nao
    // dispara: quem tinha voltado um titulo na home (heroAutoDesligado) ficava
    // sem o carrossel ate sair e entrar de novo.
    if (homePainelFoi) heroAutoDesligado = 0;
    homePainelFoi = 0;
  }

  const int motionReduzido = ajustes_animacoes_reduzidas();
  { float alvoSob = homeSobMenu ? 0.0f : 1.0f;
    float passo = dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS;
    sobMenuFade = motionReduzido ? anim_clamp(alvoSob, sobMenuFade - passo, sobMenuFade + passo)
                : anim_mola(sobMenuFade, alvoSob, dt, NV_MOLA_TELA); }
#ifdef NV_TOUCH_UI
  toqueHeroAtualizar(dt, agora, heroOculto, motionReduzido);
#endif
  if (okPressionando && foco_pode_pressao_longa())
    // O MESMO NV_HOLD_MS do resto do app: a barra que enche na tela E o
    // gatilho, entao ela nao pode correr num relogio proprio. Aqui havia um
    // NV_HOLD_FEEDBACK_MS de 110 ms, e era ele quem abria o menu.
    okHold = anim_clamp((agora - okDesde) / (float)NV_HOLD_MS, 0.0f, 1.0f);
  else if (!okPressionando)
    okHold = 0.0f;
  okDip = pressdip_passo(okDip, okPressionando && !focoHero, dt);
  if (okPressionando && okHold >= 1.0f && !okLongDisparado) {
    okLongDisparado = 1;
    okConsumirSoltura = 1;
    okPressionando = 0;
    okDesde = 0;
    // O menu contextual continua sendo o dono das acoes e da UI. A home so
    // dispara uma vez no limiar e consome o KEYUP seguinte.
    if (!dicaVerso()) abrirMenuCartaz();
  }

  // O catalogo pode encolher entre duas respostas. Normalizar os indices do
  // carrossel evita que um estado stale caia no wrap de cat_item().
  { int total = nAcervoHero();
    if (heroAtual < 0 || heroAtual >= total) heroAtual = 0;
    // COMECAR DENTRO DO CONJUNTO — E SO QUANDO O DESTAQUE ESTA NO COMANDO.
    //
    // `focoHero` e a condicao que faltava, e a falta dela foi um defeito de
    // tela inteira: nas fileiras o heroi segue o CARD em foco, e o card quase
    // nunca esta entre os dez do conjunto. Sem esta guarda, o quadro seguinte a
    // cada movimento via `heroAtual` "fora da lista" e o devolvia para o
    // primeiro item — a arte voltava para o mesmo titulo a cada passo, que e o
    // "travado no Tenet e piscando mesmo movendo" que o dono relatou.
    //
    // Com o destaque em foco a regra continua valendo e continua necessaria:
    // ali o contador "3 / 10" tem de corresponder a arte, e um `heroAtual`
    // fora do conjunto nao tem posicao para mostrar.
    if (!heroOculto && focoHero && heroNLista() > 0 && heroPosDe(heroAtual) < 0
#ifdef NV_TOUCH_UI
        && !toqueHero.estado
#endif
        ) {
      int primeiro = heroIdxEm(0);
      if (primeiro >= 0) heroAtual = heroAnterior = heroPendente = primeiro;
      heroDesliza = 1.0f;
    }
    if (heroAnterior < 0 || heroAnterior >= total) heroAnterior = heroAtual;
    if (heroPendente < 0 || heroPendente >= total) heroPendente = heroAtual;
  }

  // O HERO SEGUE O FOCO. Pedido do dono, e e uma DIVERGENCIA DELIBERADA do app
  // web: medi duas vezes com o foco andando de verdade (o card mudou de "54
  // minutos restantes" para "1h 12m restantes") e a arte do
  // `.home-hero-backdrop` continuou a mesma — no web ela nao acompanha a
  // selecao. Fica registrado para ninguem "corrigir" isto de volta achando que
  // e desvio: e melhoria escolhida, nao erro.
  //
  // Enquanto ha foco num card, o carrossel automatico nao roda: duas fontes
  // mexendo na mesma arte dariam trocas em cima da escolha do usuario.
  //
  // Sob o menu a troca que o cartao em foco ja pediu termina: parada, a Home voltava
  // de outra tela com o destaque anterior e so entao trocava.
  const int soMenu = homePainel == 1 && !detail_aberto() && !player_aberto() && !homeOculta;
  if ((!heroOculto || (soMenu && !focoHero && foco.fileira >= 0))
#ifdef NV_TOUCH_UI
      && !toqueHero.estado
#endif
      ) {
  {
    int alvo = -1;
    // COM O DESTAQUE EM FOCO, a arte e escolhida por ele — pela seta ou pelo
    // carrossel — e nao pelo card que ficou para tras nas fileiras.
    if (!m6_dinamica() && !focoHero && foco.fileira >= 0 && foco.fileira < nFileiras) {
      // No ranking empilhado do M6 a coluna e um GRUPO de 3: o hero e o
      // primeiro titulo dele (hSVrI: "4–6" mostra Dune: Part Two, o 4).
      const Fileira *ff = &fileiras[foco.fileira];
      int i = fileiraItemIndice(ff, ff->stackN ? foco.coluna * 3 : foco.coluna);
      // No card do Sense o destaque e o titulo da dica: sem isto o topo ficava com a arte
      // do titulo anterior e nenhum texto. Fora do catalogo, ele entra uma vez.
      if (fileiraNoDica(ff, foco.coluna) && dicaCache.alvo[0]) {
        i = cat_indice_por_imdb(dicaCache.alvo);
        static unsigned pedido = ~0u;
        if (i < 0 && faroldica_item && pedido != dicaCacheGer) { pedido = dicaCacheGer; i = faroldica_item(&dicaCache); }
      }
      if (fileiras[foco.fileira].tipo == FILEIRA_CATALOGOS)
        i = -1;
      else if (foco.coluna >= fileiras[foco.fileira].n) i = -1;
      if (i >= 0 && i < cat_n()) alvo = i;
    }
    // TROCA SO COM O FOCO EM REPOUSO. `heroPendente` e o candidato; enquanto o
    // dono anda pela fileira ele muda a cada passo e o relogio reinicia, entao
    // nenhuma troca chega a acontecer. Quando o foco para por
    // NV_HERO_REPOUSO_MS, o candidato vira o heroi.
    //
    // Isto nao e so estetica: cada troca pede uma textura de 1920 (~8 MB), e
    // atravessar uma fileira pedia uma dezena delas em dois segundos — o cache
    // estourava e despejava os posteres visiveis. Ver a nota em layout.h.
    if (alvo >= 0 && alvo != heroPendente) {
      heroInfoItem = -1;
      heroPendente = alvo;
      heroTempoInicio(alvo);
      heroPendenteEm = agora;
      // AQUECE O ARQUIVO JA, no passo do foco e nao no da troca. O pedido de
      // 1920 so acontecia quando o candidato virava heroi desejado — depois do
      // repouso — e o download+decode de uma arte de tela cheia nao cabe no
      // prazo de NV_HERO_ESPERA_MS: o log do #39 media arte chegando entre
      // ~700 ms e ~8,6 s DEPOIS do estouro. tex_arquivo baixa para o cache de
      // disco por um pedido de 128 px — centavos de textura, nao os ~8 MB do
      // hero — e quem atravessa a fileira rapido tem o decode descartado por
      // pedidoObsoleto antes de virar textura. Quando a troca enfim acontece,
      // garantirLocal acha o arquivo no disco e so resta o decode.
      { const char *quente = arte_por_identidade(alvo, 2);
        if (quente) tex_arquivo(quente); }
      // Voltou para a arte que ja esta no ar: cancela a troca que ainda nao
      // aconteceu, senao ela dispararia depois sem ninguem ter pedido.
      if (heroPendente == heroAtual || (heroModernoFixo(layoutHome()) && heroDesejado != alvo))
        heroDesejado = -1;
    }
    // M6 (hero fixo): com o foco nas fileiras o hero e o do titulo delas. No
    // See all e nas pastas (alvo < 0) ele fica no ultimo titulo em repouso
    // (A3hG4P = Tetvd, J04Sv3 = wClgk); o carrossel so volta no destaque.
    // O mesmo na fileira de amigos vazia ou carregando (IgzdA, inQbN).
    const int m6HeroParado = !focoHero && (m6_ativo() ||
        (foco.fileira >= 0 && foco.fileira < nFileiras &&
         fileiras[foco.fileira].tipo == FILEIRA_SOCIAL));
    if (alvo >= 0 && agora - heroPendenteEm >= 300u)
      heroPreBuscarInfo(alvo);
    else if (focoHero && agora - heroUltTecla >= 300u)
      heroPreBuscarInfo(heroDesejado >= 0 ? heroDesejado : heroAtual);
    if (alvo >= 0 && heroPendente != heroAtual &&
        agora - heroPendenteEm >= NV_HERO_REPOUSO_MS) {
      // So ANUNCIA o desejo. Quem efetiva a troca e o desenho, quando a textura
      // da arte nova estiver pronta — ver heroDesejado.
      if (heroDesejado != heroPendente) heroDesejadoEm = agora;
      heroDesejado = heroPendente;
      heroDirDesejado = 0;   // seguir o cartaz nao e carrossel: esvanece
    } else if (alvo < 0 && !heroOculto && agora >= heroTrocaEm && !m6HeroParado &&
               (!focoHero || agora - heroUltTecla >= HOME_HERO_OCIO_MS) &&
               !heroAutoDesligado &&
#ifdef NV_SHOT_HOOKS
               !heroTesteParado &&
#endif
               // Com o trailer tocando, preparando ou ainda dentro da janela
               // finita de fonte, o carrossel espera. Se o ajuste for desligado
               // ou o prazo vencer, heroTrailerSegurando libera a rotacao no
               // mesmo quadro e home_trailer_passo fecha o elemento velho.
               !heroTrailerSegurando(agora)) {
      // Sem card em foco, agenda o proximo item e deixa o desenho efetivar a
      // troca somente quando a textura ou o placeholder ja estiver pronto.
      // A MESMA LISTA QUE A SETA PERCORRE. O carrossel andava pelo catalogo
      // inteiro; com o contador na tela isso viraria um "3 / 281" que ninguem
      // atravessa e que contradiz o que a seta faz.
      int total = heroNLista();
      int pos = heroPosDe(heroAtual);
      int proximo = total > 0 ? heroIdxEm(((pos < 0 ? 0 : pos) + 1) % total) : 0;
      if (proximo < 0) proximo = 0;
      heroPendente = proximo;
      heroTempoInicio(proximo);
      heroPendenteEm = agora - NV_HERO_REPOUSO_MS;
      // O carrossel tambem ganha o arquivo quente: o proximo item ja e
      // conhecido aqui, muito antes de o prazo de espera comecar a contar.
      { const char *quente = arte_por_identidade(proximo, 2);
        if (quente) tex_arquivo(quente); }
      if (heroDesejado != proximo) heroDesejadoEm = agora;
      heroDesejado = proximo;
      heroDirDesejado = 1;   // o carrossel sempre anda para o proximo
      heroTrocaEm = agora + NV_HERO_INTERVALO_MS;
    }
    // PRE-BUSCA (ver heroPreItem): as MESMAS condicoes da troca automatica
    // acima, so que NV_HERO_PRE_MS antes — com UMA diferenca, de proposito: o
    // trailer SENDO PROCURADO ou preparado nao impede a pre-busca. Medido na C9
    // (08/10, 2.0.3): nenhuma linha `pre-busca` em duas sessoes, porque cada
    // titulo do carrossel tem a busca do trailer (`[trailer] apple ...`,
    // `[trailer] imdb ...`) e heroTrailerSegurando segura o carrossel durante
    // ela; quando a busca termina, heroTrocaEm ja venceu e a troca sai no
    // mesmo quadro, sem a janela de 3 s. Esse tempo de busca e curto e limitado
    // (heroTrailerMaxEspera), entao pre-buscar nele custa uma arte a mais por
    // poucos segundos. Com o trailer TOCANDO nada: ele pode durar minutos e a
    // arte ficaria ocupando memoria parada.
    // Hero no comando e nenhuma virada em curso: aquece os vizinhos (ver
    // heroVizBase). Com card em foco (alvo>=0) o hero segue o card, e durante a
    // virada (heroDesejado>=0) o pedido de quem esta chegando e que manda.
    if (alvo < 0 && !heroOculto && heroDesejado < 0 && !homeOculta && !m6HeroParado) heroAquecerVizinhos(agora);
    heroPreItem = -1;
    { const int janela = agora + NV_HERO_PRE_MS >= heroTrocaEm;
      const int seg = heroTrailerSegurando(agora);
      const int tocando = heroTrailerTocando();
      if (alvo < 0 && !heroOculto && heroDesejado < 0 && !heroAutoDesligado && janela && !m6HeroParado &&
#ifdef NV_SHOT_HOOKS
          !heroTesteParado &&
#endif
          (!focoHero || agora + NV_HERO_PRE_MS - heroUltTecla >= HOME_HERO_OCIO_MS) &&
          (!seg || !tocando)) {
        int total = heroNLista();
        int pos = heroPosDe(heroAtual);
        int proximo = total > 0 ? heroIdxEm(((pos < 0 ? 0 : pos) + 1) % total) : 0;
        if (proximo < 0) proximo = 0;
        if (proximo != heroAtual) heroPreItem = proximo;
      }
      // DIAGNOSTICO: a janela abriu e a pre-busca nao saiu — diz quem a
      // impediu. Sai quando o MOTIVO muda (e no maximo a cada 5 s) ou, com o
      // mesmo motivo, uma vez por minuto: na C9 eram 327 linhas em 38 min.
      if (janela && heroPreItem < 0) {
        const unsigned sig = (unsigned)(alvo >= 0) | (unsigned)(heroDesejado >= 0) << 1 |
                             (unsigned)heroAutoDesligado << 2 | (unsigned)seg << 3 |
                             (unsigned)tocando << 4 | (unsigned)focoHero << 5;
        const Uint32 desde = agora - heroPreDiagEm;
        if (heroPreDiagEm == 0 || (sig != heroPreDiagSig && desde >= 5000) || desde >= 60000) {
          heroPreDiagSig = sig; heroPreDiagEm = agora ? agora : 1;
          printf("[hero] pre-busca nao saiu: alvo=%d desejado=%d autoDesligado=%d "
                 "segurando=%d tocando=%d focoHero=%d ocio=%d lista=%d\n",
                 alvo, heroDesejado, heroAutoDesligado, seg, tocando, focoHero,
                 (int)(agora - heroUltTecla), heroNLista());
          fflush(stdout);
        }
      }
    }
  }
  }
  float expAlvo = -1.0f;   // -1: o cartao em foco fica como esta
  // Relogio da expansao. Zera a cada movimento; conta so com o foco parado.
  // O card do Sense abre sempre, 0,40 s depois de o foco parar nele, com ou sem o ajuste.
  const int expDica = sensecard_largura && !focoHero && foco.fileira >= 0 && foco.fileira < nFileiras && fileiras[foco.fileira].dicaFocavel &&
                      fileiraNoDica(&fileiras[foco.fileira], foco.coluna) && dicaPodeAbrir(foco.fileira);
  if ((ajustes_expandir_poster() || expDica) && !homeRetratoTelefone()) {
    if (foco.fileira != expFileira || foco.coluna != expColuna) {
      expFileira = foco.fileira; expColuna = foco.coluna;
      expDesde = agora;
      expAbre = expDe(expFileira, expColuna);   // voltou antes de fechar: segue da pose atual
    }
    // MENU DO CARTAZ ABERTO = O CARTAO NAO EXPANDE (dono, 03/10: "se esta com
    // o menu contextual aberto ele nao expande"). O relogio nao anda e a mola
    // fica onde esta: o que ja abriu continua aberto, o que nao abriu espera.
    // Ao fechar, a contagem do atraso recomeca do zero — sem salto. O que foi
    // pego no meio da abertura so termina de abrir.
    if (ctx_aberto() || homePainel == 2 || (okPressionando && okHold > 0.0f)) {
      if (expAbre < 0.02f) expDesde = agora;
    } else
    { float atraso = expDica ? 0.40f : ajustes_expandir_poster_atraso();
      int pronto = expAbre > 0.98f || (expDesde && (agora - expDesde) >= (Uint32)(atraso * 1000.0f));
      // Fileira DEITADA (e a de continuar assistindo) ja mostra a arte larga:
      // nao ha para o que expandir.
      if (pronto && (expDica || (podeExpandir(foco.fileira) &&
          !(foco.fileira >= 0 && foco.fileira < nFileiras &&
            fileiraNoDica(&fileiras[foco.fileira], foco.coluna)))))
        expAlvo = 1.0f;
      else expAlvo = 0.0f; }
  } else {
    expAbre = 0.0f; expFileira = expColuna = -1;
  }
  for (int r = 0; r < nFileiras && r < MAX_FIL; r++)
    for (int c = 0; c < fileiras[r].n && c < MAX_CARDS; c++) {
      int meu = r == expFileira && c == expColuna;
      if (meu ? expAlvo < 0.0f : expA[r][c] <= 0.0f) { expV[r][c] = 0.0f; continue; }
      expA[r][c] = anim_mola2_reduzida(&expV[r][c], expA[r][c], meu ? expAlvo : 0.0f, dt,
                                       NV_MOLA2_SCROLL, motionReduzido);
      if (expA[r][c] < 0.002f && (!meu || expAlvo < 0.5f)) expA[r][c] = 0.0f;
      if (expA[r][c] > 0.9995f && meu && expAlvo > 0.5f) expA[r][c] = 1.0f;
    }
  expAbre = expDe(expFileira, expColuna);

  { int alvo = palcoFundoDestino();
    if (alvo != PALCO_ATUAL) palcoFundoItem = fileiraItemIndice(&fileiras[foco.fileira], foco.coluna);
    if (alvo != palcoFundoAlvo) {
      palcoFundoAlvo = alvo; palcoFundoT = 0.0f;
      palcoFundoInicio = palcoFundoAlpha;
    }
    palcoFundoT = fminf(1.0f, palcoFundoT + dt * 1000.0f / NV_HERO_FADE_MS);
    if (motionReduzido) palcoFundoT = 1.0f;
    if (palcoFundoModo != palcoFundoAlvo) {
      palcoFundoAlpha = palcoFundoInicio * (1.0f - anim_saida(palcoFundoT));
      if (palcoFundoT >= 1.0f) {
        palcoFundoModo = palcoFundoAlvo; palcoFundoT = 0.0f; palcoFundoInicio = 0.0f;
      }
    } else palcoFundoAlpha = palcoFundoModo == PALCO_PRETO ? 0.0f : palcoFundoT >= 1.0f ? 1.0f :
      palcoFundoInicio + (1.0f - palcoFundoInicio) * anim_saida(palcoFundoT);
    float k = motionReduzido ? 1.0f : dt * 1000.0f / NV_HERO_FADE_MS;
    palcoItemA = fminf(1.0f, palcoItemA + k);
  }

  // Reduzidas: a cena funde em 120 ms no lugar, sem deslize nem corte seco.
  const float fusaoCenaMs = motionReduzido ? (float)NV_MOTION_FADE_REDUCED_MS :
                            heroModernoFixo(layoutHome()) ? 400.0f : NV_HERO_FADE_MS;
  if (heroSai > 0.0f) {
    heroSai -= dt * (1000.0f / fusaoCenaMs);
    if (heroSai < 0.0f) heroSai = 0.0f;
    heroEntra = 1.0f - heroSai;
  } else {
    heroEntra = 1.0f;
  }
  if (heroDesliza < 1.0f) {
    heroDesliza = motionReduzido ? 1.0f
                : heroDesliza + dt * (1000.0f / (luzB(layoutHome()) ? NV_HERO_LUZ_MS : NV_HERO_DESLIZA_MS));
    if (heroDesliza > 1.0f) heroDesliza = 1.0f;
  }

  // O passeio automatico do foco era so para ver o protótipo se mexendo sem
  // ninguem no controle. Com o app navegavel ele atrapalha: rouba o foco no
  // meio de qualquer teste.

  for (int r = 0; r < nFileiras; r++) {
    if (!focoHero && foco.fileira == r &&
        (fileiras[r].tipo == FILEIRA_SOCIAL || fileiras[r].tipo == FILEIRA_CATALOGOS)) {
      // O banner novo entra POR CIMA do que sai: apagar um para acender o outro
      // deixava a tela no fundo no meio de cada passo. A seta segurada espera a
      // troca em curso e vale a ultima pasta.
      float *fa = &heroEspecialAlpha[r];
      if (heroEspecialCol[r] != foco.coluna && (*fa >= 1.0f || *fa <= 0.0f)) {
        heroEspecialAnt[r] = *fa >= 1.0f ? heroEspecialCol[r] : foco.coluna;
        heroEspecialCol[r] = foco.coluna;
        *fa = 0.0f;
      }
      *fa = fminf(1.0f, *fa + dt * (1000.0f / fusaoCenaMs));
    }
    int nAnim = fileiras[r].n + (fileiras[r].verTudo ? 1 : 0);
    if (nAnim > MAX_CARDS) nAnim = MAX_CARDS;
    for (int c = 0; c < nAnim; c++) {
      // UM FOCO POR VEZ. Com o destaque em foco, o card que ficou para tras
      // continuava com o anel aceso: a tela mostrava dois lugares selecionados
      // e o D-pad so obedecia a um deles. O `foco` nao e zerado — ele guarda
      // onde a pessoa estava, e e para la que o baixo devolve.
      float alvo = (!focoHero && focus_indice(&foco, r, c)) ? 1.0f : 0.0f;
      animFoco[r][c] = motionReduzido
                     ? alvo
                     : anim_mola(animFoco[r][c], alvo, dt,
                                 alvo > animFoco[r][c] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
      if (motionReduzido) {
        float passo = dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS, d = alvo - m6BriA[r][c];
        m6BriA[r][c] += anim_clamp(d, -passo, passo);
      } else m6BriA[r][c] = animFoco[r][c];
    }
    { float alvoFil = (!focoHero && foco.fileira == r) ? 1.0f : 0.0f;
      animFocoFil[r] = motionReduzido ? alvoFil
                      : anim_mola(animFocoFil[r], alvoFil, dt, NV_MOLA_FOCO); }
#ifdef NV_TOUCH_UI
    if (toqueLivreX[r]) scrollX[r] = layout_scroll_assentar(scrollX[r], 0.0f, toqueHomeMaxX(r), dt);
#endif
    // Finish an interrupted row's spring; stale velocity also blocks idle prefetch (#579).
    if ((r == foco.fileira || velX[r] != 0.0f)
#ifdef NV_TOUCH_UI
        && !toqueLivreX[r]
#endif
       ) {
      // Roda so o necessario para o item focado caber na area util. Deslocar
      // proporcional a coluna, como estava, jogava o primeiro card para fora da
      // tela assim que o foco ia para o segundo — some conteudo a esquerda sem
      // que o usuario tenha andado ate la.
      // A folga cobre TUDO o que o card em foco tem por fora da caixa em
      // repouso — escala, abertura 16:9 e anel. Ver sobraDireitaFoco (#103).
      // `expAbre` so vale para a coluna que esta aberta: o alvo acompanha a
      // abertura enquanto ela acontece, e a fileira desliza junto em vez de
      // deixar o card crescer para fora da tela.
      int col = r == foco.fileira ? foco.coluna : foco.colunaLembrada[r];
      float abre = (r == expFileira && col == expColuna) ? expAbre : 0.0f;
      float alvo = alvoScrollFil(r, col, scrollX[r], abre);
      // SETA SEGURADA: a 20 cartoes por segundo a mola fica ~3,5 passos atras e o
      // foco corria fora da tela. Acima de um passo e meio de atraso ela aperta
      // (ate 2x); o passo solto continua na mola de sempre.
      const float atraso = fabsf(alvo - scrollX[r]) / fmaxf(passoFil(r), 1.0f);
      if (fileiras[r].tipo != FILEIRA_PALCO)
        scrollX[r] = anim_mola2_reduzida(&velX[r], scrollX[r], alvo, dt,
                                       NV_MOLA2_SCROLL * anim_clamp(atraso / 1.5f, 1.0f, 2.0f), motionReduzido);
    }
  }

  // A FILEIRA EM FOCO FICA SEMPRE NO MESMO Y, e as de cima SOMEM.
  //
  // Observado nas duas capturas de referencia do dono: com o foco em "Continuar
  // assistindo" esse titulo aparece na mesma altura em que, ao descer uma
  // fileira, aparece "For You - Filme". A fileira anterior nao sobe — ela deixa
  // de ser desenhada. Palavras dele: "quando desce uma linha as coisas somem e
  // nao sobem".
  //
  // O que estava aqui era uma CAMERA: mantinha a fileira em foco dentro de um
  // viewport e rolava o minimo necessario. Isso desliza tudo para cima, e foi o
  // que fez o texto do hero passar por cima do titulo da fileira.
  //
  // O deslocamento e a soma das fileiras ANTES da que tem foco, entao o topo da
  // focada cai exatamente em NV_SHELF_TOP. Continua com mola: o salto seco
  // entre fileiras de alturas diferentes le como corte, nao como navegacao.
  float alvoY = m6SobeFim();
  const float aviso = alvoY;
  if (focoHero) {
    // ROLAGEM NEGATIVA: as fileiras sao desenhadas em NV_SHELF_TOP - scrollY,
    // entao empurra-las para baixo e o mesmo movimento de sempre com o sinal
    // trocado — a mola que ja existe faz a ida e a volta, e nao ha um segundo
    // relogio para descasar do primeiro.
    alvoY = -empurraHero();
  } else {
    int r = foco.fileira;
    for (int i = 0; i < r && i < nFileiras; i++)
      // A fileira social nasce presa embaixo do destaque (OS04Y), mas sai da
      // tela com as demais quando o foco desce. Exclui-la da soma reservava o
      // espaco dela duas vezes e deixava so uma faixa da fileira focada visivel.
      alvoY += HOME_CAB_H + alturaTotalFil(i) + fileiraGap();
    const float soma = alvoY;
    if (r == 0 && retomadaInicialTV()) alvoY -= recuoRetomadaTV();
    if (layoutHome() == HOME_LAYOUT_DINAMICA || m6_dinamica())
      alvoY = dinRolagemTopo(r, alvoY);
    // ROW STYLE ABERTO (Fluxo01, "Row style novo"; dono, 25/12/2026): a faixa dos estilos
    // fica embaixo e a fileira em foco sobe para caber INTEIRA acima dela. A mola de
    // sempre faz a ida e a volta. O seletor dos amigos segue ao lado da fileira.
    { GfxRect er;
      if (!ctx_estilo_rect(&er)) estColuna = -1;
      else if (er.w > 1000.0f) {
        if (estColuna < 0) estColuna = foco.coluna;
        const float alt = HOME_CAB_H + alturaTotalFil(r);
        float titulo = fminf(150.0f, er.y - 24.0f - alt);
        if (titulo < 24.0f) titulo = 24.0f;
        alvoY = topoFileiras() + soma - titulo;
      } }
  }
  scrollY = homeScrollYPasso(alvoY, dt, motionReduzido, aviso);
  if (motionReduzido) {
    float alvoHeroDin = (-dinHeroY() >= M6_DIN_SUBIDA * 0.5f) ? 0.0f : 1.0f;
    m6DinHeroRedA = anim_rampa(m6DinHeroRedA, alvoHeroDin, dt, (float)NV_MOTION_FADE_REDUCED_MS);
  } else {
    m6DinHeroRedA = 1.0f - anim_suave(anim_clamp(-dinHeroY() / M6_DIN_SUBIDA, 0.0f, 1.0f));
  }
  for (int r = 0; r < nFileiras && r < MAX_FIL; r++)
    (void)anim_borda_passo(&bordaFil[r], dt, motionReduzido);
  (void)anim_borda_passo(&bordaPag, dt, motionReduzido);

  // Mantem um snapshot vivo para a proxima publicacao incremental. O
  // sincronizador ainda usa posCapturar como fallback nos testes/caminhos que
  // nao passam por este loop, mas no arranque normal este snapshot e tomado
  // antes de um worker trocar o bloco de catalogo.
  posCapturar();

}

// ---------- Fundo da Dinamica: SO COR ------------------------------------------
//
// O fundo antigo (a arte do titulo desfocada por tras das fileiras, mais a
// prateleira de vidro na fileira em foco) custava demais na C9 e saiu. O que
// ficou e uma COR: um degrade vertical de uma cor so, tirada da paleta que a
// cor viva (corviva.c) JA extraiu da arte do titulo em foco — nenhum decode e
// nenhum assado a mais, e um unico quad opaco por quadro (gfx_fundo_din_desenhar).
// A cor CRUZA da anterior para a nova (~0,45 s), ou corta seco com animacoes
// reduzidas. Sem paleta (arte cinza, ou ainda nao decodificada) mantem a cor
// que estava; sem NENHUMA, o cinza de sempre.
//
// A paleta e a do destaque: so a arte pedida no teto do hero e anotada. Com o
// destaque desligado a fonte e a arte do primeiro cartao da fileira em foco, e
// ela so tem cor se ja foi vista como destaque (corviva.txt lembra) — nao se
// decodifica arte grande so para tingir o fundo.
// Background modes (ajustes_fundo_din, #205). O dono viu o fundo inteiro piscar de cor a
// cada titulo ("fica feio"), entao o PADRAO e uma cor so:
//   Cinza    #1C1C1E, o cinza escuro do tvOS (systemGray6 escuro). Liso, nunca muda.
//   Cor      a cor escolhida em Ajustes, escurecida para o nivel do fundo (OKLab,
//            L fixo): "Branco" ou "Dourado" cheios matariam o contraste do texto.
//   Imersivo a cor do titulo de antes, mas presa: L numa faixa estreita, croma
//            com teto, troca longa (~1,2 s) e so depois que o foco assenta (400 ms).
// Cinza e Cor sao lisos (queda 1); Imersivo e Cinza escuro usam degrade.
#define DIN_FUNDO_CINZA    0
#define DIN_FUNDO_COR      1
#define DIN_FUNDO_IMERSIVO 2
#define DIN_FUNDO_CINZA_ESCURO 3
#define DIN_FUNDO_BRILHO 4   // mockup F01 "Rico em foco": quase preto + a luz da arte (m6LuzDin)
#define DIN_TROCA_TAU      0.11f   // s; troca de modo ou de cor fixa: ~0,45 s
#define DIN_IMERSIVO_TAU   0.30f   // s; ~1,2 s para assentar, sem piscada
#define DIN_ASSENTA_MS     400u    // foco parado ha isto antes de retingir
static const float DIN_CINZA[3] = { 28 / 255.0f, 28 / 255.0f, 31 / 255.0f };   // #1C1C1F
#define DIN_QUEDA_BASE 0.46f   // as cinco opcoes caem igual para a base
#define DIN_COR_L      0.235f  // OKLab: o mesmo peso de luz do Cinza
#define DIN_COR_CROMA  0.052f
static const float DIN_CINZA_ESCURO[3] = { 16 / 255.0f, 16 / 255.0f, 18 / 255.0f };   // #101012; base ~#070708
static char  dinColArte[512];   // banner de colecao mostrado ("" = nenhum), ver dinArteColecao
static float dinColAlfa = 0.0f;
static float dinCor[3]  = { 28 / 255.0f, 28 / 255.0f, 30 / 255.0f };
static float dinAlvo[3] = { 28 / 255.0f, 28 / 255.0f, 30 / 255.0f };
static float dinQueda = 1.0f, dinQuedaAlvo = 1.0f;
static Uint32 dinUlt = 0, dinVistaDesde = 0;
static char dinArteVista[512], dinArteAssentada[512];
// `rgb` (sRGB) vira um fundo escuro do mesmo matiz: L entre l0 e l1 (segue a
// luminosidade de `rgb`), croma * fator com teto `cap`.
static void dinTinge(const float rgb[3], float l0, float l1, float fator, float cap, float out[3]) {
  float lab[3], c, k;
  corviva_srgb_para_oklab(rgb, lab);
  c = sqrtf(lab[1] * lab[1] + lab[2] * lab[2]);
  k = c > 1e-5f ? fminf(c * fator, cap) / c : 0.0f;
  lab[0] = l0 + (l1 - l0) * fminf(fmaxf(lab[0], 0.0f), 1.0f);
  lab[1] *= k; lab[2] *= k;
  corviva_oklab_para_srgb(lab, out);
  for (int i = 0; i < 3; i++) out[i] = fminf(fmaxf(out[i], 0.0f), 1.0f);
}
static void dinCorDaArte(const char *arte) {
  CorvivaPaleta p;
  if (!arte || !arte[0]) return;
  tex_publicar_paleta(arte);
  if (!corviva_paleta(arte, &p) || !p.ok) return;   // mantem a cor
  dinTinge(p.acento, DIN_COR_L, DIN_COR_L, 0.55f, DIN_COR_CROMA, dinAlvo);
}
// Um passo do fundo: escolhe o alvo do modo e cruza dinCor ate ele. Devolve dt.
static float dinPasso(Uint32 agora, const char *arte) {
  int modo = ajustes_fundo_din(), primeiro = !dinUlt;
  float dt = dinUlt ? (float)(agora - dinUlt) / 1000.0f : 0.0f, tau = DIN_TROCA_TAU, e;
  if (dt > 0.1f) dt = 0.1f;
  dinUlt = agora ? agora : 1u;
  // AS CINCO OPCOES NO MESMO PADRAO (dono, 24/12/2026: "mesmo padrao de
  // qualidade, melhor contraste, premium"): mesma queda para a base, luz com teto
  // (o cinza #898C93 do contador fica >= 4,5:1 em todas) e UMA fonte de cor so, o
  // cartao em foco. Antes a base vinha do destaque e a luz do cartao: duas cores
  // de titulos diferentes na mesma tela.
  dinQuedaAlvo = DIN_QUEDA_BASE;
  if (modo == DIN_FUNDO_CINZA) memcpy(dinAlvo, DIN_CINZA, sizeof dinAlvo);
  else if (modo == DIN_FUNDO_CINZA_ESCURO || modo == DIN_FUNDO_BRILHO) memcpy(dinAlvo, DIN_CINZA_ESCURO, sizeof dinAlvo);
  else if (modo == DIN_FUNDO_COR) {
    float c[3];
    ajustes_fundo_din_cor(c);
    dinTinge(c, DIN_COR_L, DIN_COR_L, 0.55f, DIN_COR_CROMA, dinAlvo);
  } else {
    tau = DIN_IMERSIVO_TAU;
    if (arte && arte[0] && strcmp(arte, dinArteVista)) {   // o foco andou: recomeca a espera
      snprintf(dinArteVista, sizeof dinArteVista, "%s", arte);
      dinVistaDesde = dinUlt;
    }
    if (arte && arte[0] && strcmp(dinArteVista, dinArteAssentada) &&
        (!dinArteAssentada[0] || dinUlt - dinVistaDesde >= DIN_ASSENTA_MS))
      snprintf(dinArteAssentada, sizeof dinArteAssentada, "%s", dinArteVista);
    dinCorDaArte(dinArteAssentada);
  }
  e = (primeiro || ajustes_animacoes_reduzidas()) ? 1.0f : 1.0f - expf(-dt / tau);
  for (int k = 0; k < 3; k++) dinCor[k] += (dinAlvo[k] - dinCor[k]) * e;
  dinQueda += (dinQuedaAlvo - dinQueda) * e;
  // Encaixa no alvo a menos de 1/4 de nivel: a exponencial mexia nos bits por 4 s
  // depois de a cor parar aos olhos, e a tabela do fundo (gfx.c) era refeita todo quadro.
  for (int k = 0; k < 3; k++) if (fabsf(dinAlvo[k] - dinCor[k]) < 0.25f / 255.0f) dinCor[k] = dinAlvo[k];
  if (fabsf(dinQuedaAlvo - dinQueda) < 0.001f) dinQueda = dinQuedaAlvo;
  return dt;
}
// A arte de onde a cor sai: a do destaque no ar, ou (sem destaque) a do
// primeiro cartao da fileira em foco — a mesma escolha de antes, sem textura.
static const char *dinArteDaCor(void) {
  if (dinColArte[0] && dinColAlfa > 0.3f) return dinColArte;   // colecao em foco
  if (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras) {
    const Fileira *f = &fileiras[foco.fileira];
    if (f->tipo == FILEIRA_SOCIAL) return m6_social_arte_foco();
    if (f->tipo != FILEIRA_CATALOGOS && foco.coluna >= 0 && foco.coluna < f->n) {
      const char *a = arte_por_identidade(fileiraItemIndice(f, f->stackN ? foco.coluna * 3 : foco.coluna), 2);
      if (a && *a) { (void)tex_obter_larg(a, 480.0f); return a; }   // a mesma copia da luz; a paleta sai dela
    }
    return NULL;
  }
  return ajustes_hero_ligado() ? arte_por_identidade(heroAtual, 2) : NULL;
}
// O BANNER DA COLECAO NA DINAMICA. Com o foco num grupo de colecao o destaque
// ja rolou para fora, entao o banner da pasta focada entra por tras do cabecalho
// da fileira: a arte de cima da tela, dissolvida para o fundo (o mesmo
// GFX_VITRINE do destaque, sem canto e sem moldura). Um quad so, e so enquanto a
// fileira de colecao esta em foco; a arte sai do cache de destaque, que ja
// anota a cor dela para o fundo (dinArteDaCor).
#define DIN_COL_H 560.0f
static const char *dinColQuer(void) {
  const ColFolder *f;
  if (focoHero || foco.fileira < 0 || foco.fileira >= nFileiras) return "";
  if (fileiras[foco.fileira].tipo != FILEIRA_CATALOGOS) return "";
  if (foco.coluna < 0 || foco.coluna >= fileiras[foco.fileira].n) return "";
  f = col_folder(fileiras[foco.fileira].folders[foco.coluna]);
  return f ? col_banner(f) : "";
}
// Uma pasta entra POR CIMA da outra, so com a arte ja pronta (dono, 25/12/2026): antes
// a velha apagava ate zero e a nova estalava na tela quando o decode terminava.
#define DIN_COL_MS      520.0f
#define DIN_COL_ESPERA  900u
static char  dinColAntes[sizeof dinColArte];
static float dinColAntesA, dinColT = 1.0f;
static int dinColDesenha(const char *arte, float a) {
  GLuint t = arte[0] ? tex_obter_hero(arte) : 0;
  if (!t || a <= 0.004f) return 0;
  GfxRect r = { 0.0f, 0.0f, NV_TELA_W, DIN_COL_H };
  GLuint src = tex_obter_larg(arte, 480.0f);   // a mesma copia da luz (m6LuzDin)
  GLuint desf = src ? gfx_desfocado_tela(src, arte, 140.0f) : 0;
  if (!gfx_banner(r, t, desf, tex_aspecto(arte), a)) {
    gfx_tex_aspect_atual = tex_aspecto(arte);
    gfx_rect(r, t, GFX_VITRINE, 0.92f, 0.28f, 1.0f, 0.0f, 0.0f, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
  }
  return 1;
}
static void dinArteColecao(float dt) {
  static char pedida[sizeof dinColArte]; static Uint32 desde;
  const char *quer = dinColQuer();
  const float cin = 1.0f - trailercinema_t(&heroCinema);
  if (strcmp(quer, pedida)) { snprintf(pedida, sizeof pedida, "%s", quer); desde = SDL_GetTicks(); }
  if (strcmp(quer, dinColArte) &&
      (!quer[0] || tex_obter_hero(quer) || SDL_GetTicks() - desde > DIN_COL_ESPERA)) {
    snprintf(dinColAntes, sizeof dinColAntes, "%s", dinColArte);
    dinColAntesA = dinColArte[0] ? dinColAlfa : 0.0f;
    snprintf(dinColArte, sizeof dinColArte, "%s", quer);
    dinColT = 0.0f;
  }
  dinColT = ajustes_animacoes_reduzidas() ? 1.0f : fminf(1.0f, dinColT + dt * 1000.0f / DIN_COL_MS);
  const float k = anim_suave(dinColT);
  if (dinColArte[0] && !tex_obter_hero(dinColArte)) dinColT = 0.0f;   // so conta com ela na mao
  dinColAlfa = dinColArte[0] ? k : 0.0f;
  if (dinColAntes[0] && k < 1.0f) (void)dinColDesenha(dinColAntes, dinColAntesA * (1.0f - k) * cin);
  else dinColAntes[0] = 0;
  (void)dinColDesenha(dinColArte, dinColAlfa * cin);
}
static float m6DinHeroAlfa(void) {
  if (!ajustes_hero_ligado()) return 0.0f;
  if (ajustes_animacoes_reduzidas()) return m6DinHeroRedA;
  return 1.0f - anim_suave(anim_clamp(-dinHeroY() / M6_DIN_SUBIDA, 0.0f, 1.0f));
}

#define SALA_ASSENTA_MS 350u    // foco parado ha isto antes de trocar a luz (#205: nada de piscar por seta)
#define SALA_TROCA_MS   1100.0f
static void m6LuzDin(Uint32 agora) {
  static char atual[sizeof ((CatItem *)0)->backdrop], anterior[sizeof atual];
  static uint64_t sessao;
  static Uint32 inicio;
  static int perfil = -1;
  const int perfilAtual = perfis_ativo();
  const uint64_t geracao = perfis_sessao_geracao();
  if (perfil != perfilAtual || sessao != geracao) {
    atual[0] = anterior[0] = 0;
    perfil = perfilAtual;
    sessao = geracao;
  }
  const float luz = 1.0f - m6DinHeroAlfa();
  if (luz <= .004f) {
    // A luz ja nasce com a cor do destaque: quando ele se dissolve, o fundo e a luz dele,
    // e dali cruza para o cartao em foco. Sem isto ficava preto por ~0,4 s.
    const char *h = !m6_ativo() && focoHero && heroDesliza >= 1.0f ? arte_por_identidade(heroAtual, 2) : NULL;
    if (h && *h && strcmp(atual, h)) {
      GLuint src = tex_obter_larg(h, 480.0f);
      if (src && gfx_desfocado_tela(src, h, 140.0f)) {
        anterior[0] = 0; snprintf(atual, sizeof atual, "%s", h); inicio = agora - 5000u;
      }
    }
    return;
  }
  const char *arte = NULL;
  if (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras) {
    const Fileira *f = &fileiras[foco.fileira];
    if (foco.coluna >= 0 && foco.coluna < f->n) {
      if (f->tipo == FILEIRA_CATALOGOS) arte = dinColQuer();
      else if (f->tipo == FILEIRA_SOCIAL) arte = m6_social_arte_foco();
      else {
        const int c = f->stackN ? foco.coluna * 3 : foco.coluna;
        arte = arte_por_identidade(fileiraItemIndice(f, c), 2);
      }
    } else if (!atual[0] && f->n > 0 && f->tipo != FILEIRA_CATALOGOS && f->tipo != FILEIRA_SOCIAL) {
      const int c = f->stackN ? (f->n - 1) * 3 : (f->n - 1);
      arte = arte_por_identidade(fileiraItemIndice(f, c), 2);
    }
  }
  const float duracao = ajustes_animacoes_reduzidas() ? NV_MOTION_FADE_REDUCED_MS
                      : !m6_ativo() ? SALA_TROCA_MS : NV_MOTION_EXIT_MS;
  if (!m6_ativo() && arte && *arte) {
    static char vista[sizeof atual]; static Uint32 desde;
    if (strcmp(vista, arte)) { snprintf(vista, sizeof vista, "%s", arte); desde = agora; }
    if (atual[0] && (agora - desde < SALA_ASSENTA_MS || (float)(agora - inicio) < SALA_TROCA_MS)) arte = NULL;
  }
  // Uma fusao por vez: trocar no meio cortava a cor que estava na tela.
  if (arte && *arte && strcmp(atual, arte) && (!anterior[0] || (float)(agora - inicio) >= duracao)) {
    GLuint src = tex_obter_larg(arte, 480.0f);
    if (src && gfx_desfocado_tela(src, arte, 140.0f)) {
      snprintf(anterior, sizeof anterior, "%s", atual);
      snprintf(atual, sizeof atual, "%s", arte);
      inicio = agora;
    }
  }
  if (!atual[0]) return;
  const float t = anim_suave(anim_clamp((float)(agora - inicio) / duracao, 0.0f, 1.0f));
  const float alpha = .60f * luz * (1.0f - (NV_C_FLOW00_HERO_SCRIM_65 & 255u) / 255.0f);
  if (!m6_ativo()) {
    // A LUZ DA SALA segue o cartao em foco, com mola, e troca de cor junto.
    static float sx = 0.3f, sy = 0.6f; static Uint32 ult;
    float dt = ult ? fminf((float)(agora - ult) / 1000.0f, 0.1f) : 0.0f, ax = sx, ay = sy;
    ult = agora ? agora : 1u;
    // temItemFoco zera antes do fundo e so volta quando o cartao e desenhado: vale o
    // retangulo do quadro anterior, senao a luz ficava parada onde nasceu.
    if (itemFoco.rect.w > 0.0f && !focoHero) { ax = (itemFoco.rect.x + itemFoco.rect.w * 0.5f) / NV_TELA_W;
                                    ay = (itemFoco.rect.y + itemFoco.rect.h * 0.5f) / NV_TELA_H; }
    ax = anim_clamp(ax, 0.0f, 1.0f); ay = anim_clamp(ay, 0.1f, 1.0f);
    sx = anim_mola(sx, ax, dt, 2.4f); sy = anim_mola(sy, ay, dt, 2.4f);
    const float A = ajustes_luz_fundo_k(ajustes_luz_fundo()) * luz;
    const char *cs[] = { anterior, atual };
    const float as[] = { A * (1.0f - t) / (1.0f - A * t), A * t };
    GLuint ts[2] = { 0, 0 }; float aspS[2] = { 0, 0 };
    for (int i = 0; i < 2; ++i) {
      if (!cs[i][0] || as[i] <= .004f) continue;
      GLuint src = tex_obter_larg(cs[i], 480.0f);
      ts[i] = src ? gfx_desfocado_tela(src, cs[i], 140.0f) : 0;
      aspS[i] = tex_aspecto(cs[i]);
    }
    if (ts[0] || ts[1]) gfx_sala_fundo(dinCor, dinQueda, ts, aspS, as, sx, sy);
    return;
  }
  const GfxRect r = {-200.0f, -200.0f, 2320.0f, 1480.0f};
  const char *cam[] = {anterior, atual};
  const float a[] = {alpha * (1.0f - t) / (1.0f - alpha * t), alpha * t};
  for (int i = 0; i < 2; ++i) {
    if (!cam[i][0] || a[i] <= .004f) continue;
    GLuint src = tex_obter_larg(cam[i], 480.0f);
    GLuint desf = src ? gfx_desfocado_tela(src, cam[i], 140.0f) : 0;
    if (desf) gfx_arte_cover(r, desf, tex_aspecto(cam[i]), 0.0f, 0, a[i]);
  }
}

static void desenhaFundoDin(Uint32 agora) {
  float dt = dinPasso(agora, dinArteDaCor());
  // A flat background needs no gradient shader; gfx_cor clears opaque full screens.
  if (dinQueda == 1.0f)
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, dinCor[0], dinCor[1], dinCor[2], 1);
  else
    gfx_fundo_din_desenhar(dinCor, dinQueda);
  // BRILHO (dono, 14/12/2026): a arte em foco, bem desfocada, acende o
  // fundo atras das fileiras — a mesma luz da M6 Dinamica (mockup F01).
  // O fundo e escolha da pessoa, a mesma em todo acabamento de cartao.
  if (ajustes_fundo_din() == DIN_FUNDO_BRILHO) m6LuzDin(agora);
  if (!layout_desktop_ativo()) dinArteColecao(dt);
}

// ---------- Hero do layout moderno legacy ----------------------------------
//
// A mídia ocupa a direita dos 650px superiores; o texto fica no bloco esquerdo
// e as fileiras rolam em um viewport independente abaixo. O hero não captura
// foco: a navegação espacial começa no primeiro card, como no DOM legacy.
// Rect da ARTE do hero no ultimo quadro. A tela de detalhe le isto para
// comecar o backdrop dela EXATAMENTE onde a arte ja estava, em vez de aparecer
// do nada: o fundo e o mesmo do titulo, entao ele nao deve piscar nem crescer.
#ifndef NV_TOUCH_UI
static GfxRect heroArteRect = { 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H };
#endif
#ifdef NV_TOUCH_UI
static void heroPublicarFoco(const CatItem *ci, float aTexto) {
  if (!telefoneui_ativo() || !focoHero || !ci || toqueHero.estado || aTexto <= 0.004f) return;
  itemFoco.indice = heroAtual;
  itemFoco.rect = heroArteRect;
  itemFoco.arte = arteDoItem(ci, NULL);
  itemFoco.titulo = ci->titulo;
  itemFoco.genero = ci->genero;
  itemFoco.meta = ci->meta;
  publicarItemFoco();
}
#endif
int home_streaming_barra(const int **pastas) {
  if (pastas) *pastas = streamBarra;
  return layout_desktop_ativo() || ajustes_home_layout() == HOME_LAYOUT_DINAMICA ? nStreamBarra : 0;
}

// A pilula da barra (layout Dinamica, menu.c) so aparece com a pagina no
// topo: 1 com o destaque inteiro na tela, 0 depois de ~140 px de rolagem.
float home_topo_fracao(void) {
  float f;
#ifdef NV_IOS
  // Em pe a barra vertical do sistema ja diz onde se esta e leva as abas.
  if (homeRetratoTelefone()) return 0.0f;
#endif
  // Barra no topo (#461): so com o foco no destaque, como a pilula na pagina rolada.
  if (ajustes_home_layout() != HOME_LAYOUT_DINAMICA) return ajustes_menu_topo() ? (float)focoHero : 1.0f;
  f = 1.0f + dinHeroY() / 140.0f;
  return f < 0.0f ? 0.0f : (f > 1.0f ? 1.0f : f);
}

void home_hero_rect(float *x, float *y, float *w, float *h) {
  GfxRect r = heroArteRect;
  // Dinamica com o destaque ja rolado para fora: a pagina do titulo cresce a
  // partir do CARTAO que abriu, e nao de uma faixa que ninguem ve.
  if (layoutHome() == HOME_LAYOUT_DINAMICA && -dinHeroY() >= NV_DIN_ARTE_FADE_B - 60.0f && temItemFoco)
    r = itemFoco.rect;
  *x = r.x; *y = r.y; *w = r.w; *h = r.h;
}

// Only a language attached to this exact image confirms a foreign logo.
// An unknown language or a pending decode keeps the artwork slot stable.
static int heroNomeLogo(const CatItem *ci, const char *url, int loaded,
                        const char *language) {
  if (!url || !url[0]) return !loaded;
  if (!ci || !language || !ci->logoIdiomaUrl[0] || !ci->logoIdioma[0] ||
      !strcmp(ci->logoIdioma, "und")) return 0;
  const char *actual = strrchr(url, '/');
  const char *known = strrchr(ci->logoIdiomaUrl, '/');
  int same = !strcmp(url, ci->logoIdiomaUrl) ||
    (!strncmp(url, "https://image.tmdb.org/t/p/", 27) &&
     !strncmp(ci->logoIdiomaUrl, "https://image.tmdb.org/t/p/", 27) &&
     actual && known && !strcmp(actual, known));
  return same && strncmp(ci->logoIdioma, language, 2) != 0;
}

// Hero size (Settings): 0 Normal, 1 Grande, 2 Muito grande. The logo and the
// information lines scale together; the layout below measures everything.
static float heroMetaLinha(void) { return NV_LD_HERO_META * ajustes_hero_escala_info(); }
static float heroSecLinha(void) {
  return (ajustes_hero_tamanho() ? fmaxf(NV_LD_HERO_SEC, BADGE_H) : NV_LD_HERO_SEC) * ajustes_hero_escala_info();
}
static TxtEstilo heroMetaEstilo(void) {
  int t = ajustes_hero_tamanho();
  return t == 2 ? TXT_HERO_META_GG : t == 1 ? TXT_HERO_META_G : TXT_HERO_META;
}
static float heroSinEntrelinha(void) {
  if (ajustes_hero_tamanho() == 2) return 38.0f;
  return ajustes_hero_sinopse_grande() ? 32.0f : NV_LD_HERO_SIN;
}
static TxtEstilo heroSinEstilo(void) {
  if (ajustes_hero_tamanho() == 2) return TXT_SINOPSE_28;
  return ajustes_hero_sinopse_grande() ? TXT_HERO_SIN_GRANDE : TXT_HERO_SIN;
}

typedef struct {
  float logo, logoHeight, action, caption, friends, meta, secondary, synopsis;
} HeroCopyLayout;

// One bottom boundary, measured text and the same order for every layout:
// LOGO, then the information (caption, friends, meta, secondary, synopsis),
// then the ACTION at the bottom (owner 06/10, Apple TV reference: logo at the
// top-left, "type • genre • year", three lines of synopsis, a compact button).
// `slot` 1 = the button is (or may be) on screen and the text sits above it;
// `slot` 0 = no button (Moderna with focus on the rows): the button slot
// collapses and the whole block settles on `base`. The button rides right under
// the synopsis, so a fading button never overlaps the text. The logo size is
// computed with the full slot, so it never rescales while the slot moves.
static HeroCopyLayout heroCopyLayout(float base, float hSin, int hasMeta,
                                     int hasSec, float captionH, float logoH,
                                     float btnH, float btnGap, float minTop,
                                     float slot, float friendsH) {
  HeroCopyLayout p;
  float s = slot < 0.0f ? 0.0f : slot > 1.0f ? 1.0f : slot;
  // Keep the information slots in screen pixels; text grows into their gaps.
  int fixed = !heroCompactoTelefone() && !homeRetratoTelefone();
  float slotH = fixed ? ANC(btnH + btnGap) : btnH + btnGap;
  float gap = fixed ? ANC(NV_HERO_COPY_LINHA) : NV_HERO_COPY_LINHA;
  if (fixed) { btnGap = ANC(btnGap); friendsH = ANC(friendsH); captionH = ANC(captionH); }
  // A larger final synopsis line borrows decorative gaps in the compact
  // phone hero, keeping its logo, metadata and action inside the same area.
  if (heroCompactoTelefone())
    gap = fmaxf(0, gap - (sinopse_entrelinha(TXT_HERO_SIN, NV_LD_HERO_SIN) - NV_LD_HERO_SIN));
  p.synopsis = base - slotH * s - hSin;
  p.action = p.synopsis + hSin + btnGap;
  p.secondary = p.synopsis - (hasSec ? (hSin > 0 ? gap : 0) + (fixed ? ANC(heroSecLinha()) : heroSecLinha()) : 0);
  p.meta = p.secondary - (hasMeta ? ((hasSec || hSin > 0) ? gap : 0) + (fixed ? ANC(heroMetaLinha()) : heroMetaLinha()) : 0);
  // A linha de AMIGOS (quem gostou / assistiu) fica logo acima da meta.
  p.friends = p.meta - (friendsH > 0 ? gap + friendsH : 0);
  p.caption = p.friends - (captionH > 0 ? gap + captionH : 0);
  // Logo bottom one gap above the first information line.
  float bottom = p.caption - btnGap;
  float bottomCheio = bottom - slotH * (1.0f - s);   // where it is with the slot open
  p.logoHeight = fminf(logoH, fmaxf(48.0f, bottomCheio - minTop));
  p.logo = bottom - p.logoHeight;
  return p;
}

// Mantem titulo, ficha e acao legiveis no destaque compacto. Uma sinopse
// longa perde primeiro a ultima linha; informacao opcional so cede espaco
// quando nao cabe acima do limite do cabecalho. A altura real do nome sem
// logo tambem participa da conta, em vez de desenhar acima de seu slot.
static HeroCopyLayout heroCopyTelefone(float base, float *hSin, int hasMeta,
                                       int hasSec, float *captionH, float logoH,
                                       float btnH, float btnGap, float minTop,
                                       float slot, float *friendsH, float minLogo) {
  HeroCopyLayout p;
  *hSin = fminf(*hSin, 2.0f * heroSinEntrelinha());
  if (ajustes_hero_tamanho()) minLogo = fmaxf(minLogo, logoH);
  for (;;) {
    p = heroCopyLayout(base, *hSin, hasMeta, hasSec, *captionH, logoH,
                       btnH, btnGap, minTop, slot, *friendsH);
    float bottom = p.logo + p.logoHeight;
    if (bottom - minTop >= minLogo) {
      p.logoHeight = fminf(logoH, bottom - minTop);
      if (p.logoHeight < minLogo) p.logoHeight = minLogo;
      p.logo = bottom - p.logoHeight;
      return p;
    }
    if (*hSin > heroSinEntrelinha()) *hSin -= heroSinEntrelinha();
    else if (*friendsH > 0.0f) *friendsH = 0.0f;
    else if (*hSin > 0.0f) *hSin = 0.0f;
    else if (*captionH > 0.0f) *captionH = 0.0f;
    else {
      p.logoHeight = fmaxf(minLogo, logoH);
      p.logo = bottom - p.logoHeight;
      return p;
    }
  }
}

// A marca ativa cresce no proprio centro, sem deslocar as vizinhas.
#define HERO_PONTOS_MAX 12
static void desenhaPontosHero(float xDir, float yc, int n, int atual, float a) {
  if (n <= 1 || a <= 0.004f) return;
  static char dono;
  const int m = n < HERO_PONTOS_MAX ? n : HERO_PONTOS_MAX;
  const int ini = (int)anim_clamp(atual - m / 2, 0, n - m);
  const float passo = 23, largura = 12, ativa = 21;
  const int rtl = heroDinamicoRtl();
  const float x = xDir - ativa * 0.5f - (m - 1) * passo;

  // Sobre a arte, clarear o acetinado para a marca continuar legivel sem placa.
  const Acetinado *mat = movfoco_acento();
  const unsigned cima = pn_mistura(pn_rgb(mat->cima, 255), NV_C_GLASS_FG, 0.72f);
  const unsigned baixo = pn_mistura(pn_rgb(mat->baixo, 255), NV_C_GLASS_FG, 0.54f);
  const float pos[2] = { 0, 1 };
  for (int i = 0; i < m; i++) {
    const float f = foco_vivo(&dono, ini + i, ini + i == atual);
    const float w = anim_mistura(largura, ativa, f), h = 3 + 3 * f;
    const int slot = rtl ? m - 1 - i : i;
    GfxRect marca = { x + slot * passo - w * 0.5f, yc - h * 0.5f, w, h };
    const float op = anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_38), 1, f) * a;
    if (f <= 0.004f) {
      gfx_cor(marca, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), op);
    } else {
      const unsigned cor[2] = { fluxo00_alfa(pn_mistura(NV_C_GLASS_FG, cima, f), op),
                                fluxo00_alfa(pn_mistura(NV_C_GLASS_FG, baixo, f), op) };
      gfx_degrade(marca, h * 0.5f, 0, 2, pos, cor);
    }
  }
}

// O BLOCO DE TEXTO DE UM TITULO do destaque (logo, meta, selos, sinopse),
// ancorado pela base em `base` e a partir de `x`. Separado de desenhaHero para
// a troca deslizada desenhar DOIS: o do titulo que sai e o do que entra, cada
// um andando com a sua arte. `principal` 0 = o que sai: nao observa a selecao
// de logo da sessao nem manda na cor viva.
// A largura do logo do titulo no destaque, por layout. Partilhada pelo
// desenho e pelos pedidos antecipados (heroPedirLogo): o MESMO teto cai no
// MESMO item do cache, sem promocao nem segundo decode.
// Quanto da arte do destaque ja esta em TELA CHEIA (1) contra a faixa (0), e a
// largura do logo que acompanha. So a Moderna com o ajuste desligado anda.
static VeuMola veuFileira, veuCheio;
static float heroCheioT = -1.0f;
static Uint32 heroCheioEm;
static void heroCheioPasso(int lay, int cheio, Uint32 agora) {
  float dt = anim_dt_quadro > 0.0f ? anim_dt_quadro : (float)(agora - heroCheioEm) / 1000.0f;
  // A pausa conta em QUADROS sem o destaque, e nao em ms: um quadro lento (texto
  // novo, decode) passava de 250 ms e o enquadramento cortava seco.
  static unsigned visto;
  int fora = anim_dt_quadro > 0.0f ? anim_quadro_id - visto > 12u : agora - heroCheioEm > 250u;
  int parado = heroCheioT < 0.0f || fora || lay != HOME_LAYOUT_MODERNA;
  heroCheioEm = agora;
  visto = anim_quadro_id;
  if (dt > 0.05f) dt = 0.05f;
  static int ultimoLay=-1;
  veuPasso(&veuFileira, focoHero ? 0 : 1, dt, lay==HOME_LAYOUT_DINAMICA ? 13 : 16,
           fora || ultimoLay!=lay, ajustes_animacoes_reduzidas());
  ultimoLay=lay;
  veuPasso(&veuCheio, cheio ? 1 : 0, dt, 16, parado, ajustes_animacoes_reduzidas());
  heroCheioT=veuCheio.p;
}
static float heroLogoMaxW(int lay, int cheio) {
  float e = ajustes_hero_escala_logo();
  if (homeRetratoTelefone()) return homeTextoLargura(retPt(RET_LOGO_W_PT) * e);
  if (lay == HOME_LAYOUT_PADRAO) return homeTextoLargura(NV_PAD_LOGO_MAX_W * e);
  if (lay == HOME_LAYOUT_DINAMICA) return homeTextoLargura(NV_DIN_LOGO_MAX_W * e);
  return homeTextoLargura((cheio ? NV_LOGO_HERO_CHEIO_MAX_W : NV_LOGO_HERO_MAX_W) * e);
}

// O LOGO DO TITULO JUNTO COM A ARTE (07/10, TCL Android 2.0.2). O logo so era
// pedido por desenhaCopiaHero, e ela so desenha heroAtual — que so muda quando
// a arte nova fica pronta ou a espera estoura. O logo entrava na fila 600 ms
// depois da arte, no melhor caso (`pedido role=logo` sempre logo apos o
// `ESTOUROU` no log). Pedido aqui, ele baixa EM PARALELO com a arte. So pede:
// nao observa a sessao de logo (artehero_logo_sessao_observar), que e do
// titulo que esta na tela.
static void heroPedirLogo(const CatItem *ci, int lay, int cheio) {
  const char *url = ci ? artehero_logo_sessao(ci) : NULL;
  if (url && url[0]) {
    GLuint tex = tex_obter_logo_larg_qualquer(url, heroLogoMaxW(lay, cheio));
    if (ci && !strcmp(heroTempo.id, ci->imdb))
      titulo_tempo_logo(&heroTempo, "hero", url, tex, 0);
  }
}

// O logo do titulo em primeiro plano. Quando o traduzido chega depois de o
// destaque ja estar na tela, o antigo fica ate o novo decodificar: trocar antes
// deixava o lugar do logo vazio.
static const char *heroLogoObservar(const CatItem *ci, float maxW) {
  const char *novo = artehero_logo_sessao_troca(ci);
  if (novo && tex_obter_logo_larg_qualquer(novo, maxW)) artehero_logo_sessao_trocar(ci, novo);
  return artehero_logo_sessao_observar(ci);
}

// A LINHA DE META DO DESTAQUE, pronta para desenhar: o episodio em andamento
// ("S1 E2 nome", dono 20/09/2026: "A SEGUIR" e o PROXIMO episodio, quem
// parou no meio "continua de onde parou"), o genero (com o ajuste "Mostrar
// genero no destaque"), o ano e a duracao — cada um no seu ajuste, sem
// buraco: o que sobra junta com o mesmo ponto cheio ("TIPO • GENERO • ANO",
// dono 06/10, referencia da Apple TV). Separada do desenho para o teste da
// combinacao dos ajustes (tests/herometa.c).
void hero_meta_linha(const CatItem *ci, char *dst, size_t n) {
  int contHero = (ci && ci->progresso > 0 && ci->restanteMin > 0);
  int seguirHero = (ci && ci->progresso == 0 && (trakt_e_a_seguir(ci->imdb) || simkl_e_a_seguir(ci->imdb) || cwo_conta_a_seguir(ci->imdb)));
  const char *generoHero = ci && ajustes_hero_genero() ? ci->genero : "";
  char cab[192];
  cab[0] = 0;
  if ((contHero || seguirHero) && ci->temporada > 0)
    snprintf(cab, sizeof cab, "S%d E%d%s%s", ci->temporada, ci->episodio,
             ci->nomeEpisodio[0] ? "  \xc2\xb7  " : "", ci->nomeEpisodio);
  // O `meta` do catalogo ja chega como "ANO  ·  DURACAO" (descoberta.c):
  // partirMeta separa os dois para cada um obedecer ao seu ajuste.
  char ano[28], dur[64];
  if (ci && ci->meta[0]) {
    partirMeta(ci->meta, ano, sizeof ano, dur, sizeof dur);
    // SEM ANO NO CATALOGO (meta so com a duracao): partirMeta poe tudo em
    // `ano`; ano de verdade e so digitos — o que nao for vai para a duracao.
    if (ano[0] && dur[0] == 0) {
      int soDigitos = 1;
      for (const char *p = ano; *p; p++) if (*p < '0' || *p > '9') { soDigitos = 0; break; }
      if (!soDigitos) { snprintf(dur, sizeof dur, "%s", ano); ano[0] = 0; }
    }
  } else { ano[0] = 0; dur[0] = 0; }
  const char *campos[4];
  int nc = 0;
  if (cab[0]) campos[nc++] = cab;
  if (generoHero[0]) campos[nc++] = generoHero;
  if (ajustes_hero_ano() && ano[0]) campos[nc++] = ano;
  if (ajustes_hero_duracao() && dur[0]) campos[nc++] = dur;
  size_t o = 0;
  dst[0] = 0;
  for (int k = 0; k < nc && o + 7 < n; k++) {
    size_t l = strlen(campos[k]);
    if (o && o + 6 + l >= n) break;
    if (o) { memcpy(dst + o, "  \xc2\xb7  ", 6); o += 6; }
    if (o + l >= n) break;
    memcpy(dst + o, campos[k], l); o += l;
    dst[o] = 0;
  }
  { char t[288]; size_t i = 0, w = 0;
    const char *de = " \xc2\xb7 ", *para = "  \xc2\xb7  ";
    size_t nd = strlen(de), np = strlen(para);
    size_t tn = n < sizeof t ? n : sizeof t;
    while (dst[i] && w + np < tn) {
      if (!strncmp(dst + i, para, np)) { memcpy(t + w, para, np); w += np; i += np; }
      else if (!strncmp(dst + i, de, nd)) { memcpy(t + w, para, np); w += np; i += nd; }
      else t[w++] = dst[i++];
    }
    t[w] = 0;
    memcpy(dst, t, w + 1); }
}

// Teto e topo do bloco da Vitrine da colecao (home_vitrine_texto); 0 = Home.
static float vitTeto, vitTopoBloco;
static float heroBaseTexto;   // base do botao do destaque no ultimo quadro (x44Mh)
// O BRILHO DO FOCO, um quadro atrasado (ver o ponto de brilhoGuardar no laco
// das fileiras): guardado durante o desenho, pintado antes da primeira fileira.
#define HOME_BRILHO_MAX 12
typedef struct { GfxRect capa, capaF; char arte[512]; float larg, asp, a, grupo; int r, opaco; float sx; } HomeBrilho;
static HomeBrilho homeBrilho[HOME_BRILHO_MAX];
static int homeBrilhoN;
static float brilhoY;   // topo da pilha das fileiras quando os brilhos foram guardados
static Uint32 homeBrilhoEm;   // quando foi guardado: brilho de uma visita antiga nao volta
static void brilhoGuardar(int r, GfxRect capa, GfxRect capaF, const char *arte, float larg, float asp, float a) {
  HomeBrilho *b;
  if (!arte || !arte[0] || homeBrilhoN >= HOME_BRILHO_MAX) return;
  b = &homeBrilho[homeBrilhoN++];
  b->capa = capa; b->capaF = capaF; b->larg = larg; b->asp = asp; b->a = a;
  b->grupo = gfx_opacidade_grupo;
  b->opaco = 0;
  b->r = r; b->sx = r >= 0 && r < MAX_FIL ? scrollX[r] : 0.0f;
  snprintf(b->arte, sizeof b->arte, "%s", arte);
  homeBrilhoEm = SDL_GetTicks();
}
// Pinta o que o quadro anterior guardou e esvazia: o quadro atual reenche.
// `y0` e o topo da pilha neste quadro: o que a fileira andou desde que o brilho
// foi guardado vai para a caixa, senao a luz corre um quadro atras do cartao.
static void brilhosPintar(float y0) {
  float dy = y0 - brilhoY;
  brilhoY = y0;
  float grupo = gfx_opacidade_grupo;
  if (SDL_GetTicks() - homeBrilhoEm < 200u)
    for (int i = 0; i < homeBrilhoN; i++) {
      HomeBrilho *b = &homeBrilho[i];
      GLuint t = tex_obter_larg(b->arte, b->larg);
      if (!t) continue;
      gfx_opacidade_grupo = b->grupo;
      if (b->r >= 0 && b->r < MAX_FIL && fileiras[b->r].tipo != FILEIRA_PALCO) {
        // Na fileira RTL o cartao anda no sentido contrario da rolagem (o
        // espelho inverte o sinal): a correcao do brilho acompanha o desenho.
        float ds = scrollX[b->r] - b->sx;
        b->capa.x += fileiraRtl(b->r) ? ds : -ds;
      }
      b->capa.y += dy * subidaFator(b->r);
      GLuint d = gfx_desfocado_tela(t, b->arte, 90.0f);
      GfxRect q = { b->capa.x - b->capa.w * 0.275f, b->capa.y + b->capa.h - 6.0f,
                    b->capa.w * 1.55f, fminf(b->capa.h * 0.80f, 260.0f) };
      gfx_projecao(q, d ? d : t, 0.62f * b->a);
    }
  homeBrilhoN = 0;
  gfx_opacidade_grupo = grupo;
}
// A linha de amigos do destaque, ou NULL fora da fileira de amigos (a Dinamica
// nao mostra destaque com o foco nas fileiras). O texto so troca quando o
// destaque ja e o do cartao em foco: durante o repouso e o esvanecimento a
// linha continua sendo a do titulo que esta na tela.
static const char *heroLinhaAmigos(const CatItem *ci, int principal) {
  static char linha[200], anterior[200];
  if (focoHero || layoutHome() == HOME_LAYOUT_DINAMICA || foco.fileira < 0 ||
      foco.fileira >= nFileiras || fileiras[foco.fileira].tipo != FILEIRA_SOCIAL) {
    linha[0] = anterior[0] = 0;
    return NULL;
  }
  if (!principal) return anterior;
  int alvo = fileiraItemIndice(&fileiras[foco.fileira], foco.coluna);
  if (alvo < 0 || cat_item_exato(alvo) == ci || !linha[0]) {
    char nova[sizeof linha];
    m6_social_linha_hero(nova, sizeof nova);
    if (strcmp(nova, linha)) {
      snprintf(anterior, sizeof anterior, "%s", linha);
      snprintf(linha, sizeof linha, "%s", nova);
    }
  }
  return linha;
}
// Selo e nota viram a linha de amigos (e voltam) quando o foco entra na fileira
// de amigos: a que esta na tela sai em 80 ms e a outra entra em 160.
static const char *heroLinhaAmigosFusao(const CatItem *ci, int principal, float *alfa) {
  static int modo = -1;
  static float a = 1.0f;
  static unsigned visto;
  static char ultima[200];
  const char *linha = heroLinhaAmigos(ci, principal);
  if (!principal) return linha;
  int quer = linha != NULL;
  if (modo < 0 || anim_quadro_id - visto > 12u) { modo = quer; a = 1.0f; }
  visto = anim_quadro_id;
  if (modo != quer) {
    a = passoMs(a, 0.0f, 80.0f);
    if (a <= 0.0f) modo = quer;
  } else a = passoMs(a, 1.0f, 160.0f);
  if (linha) snprintf(ultima, sizeof ultima, "%s", linha);
  *alfa = anim_suave(a);
  return modo ? (linha ? linha : ultima) : NULL;
}
static float desenhaCopiaHero(const CatItem *ci, int principal, float x,
                             float base, int lay, int cheio, float logoH,
                             float sinW, int sinLinhas, float aTexto,
                             float aCopy, float cin, float btnH, float btnGap,
                             float slot) {
  // The selected Ficha owns the copy; keep only the logo in the hero.
  int ficha = !focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
              (fileiras[foco.fileira].tipo == FILEIRA_FICHA ||
               fileiras[foco.fileira].tipo == FILEIRA_POSTER_GRANDE);
  if (ficha) {
    const char *logo = ci ? artehero_logo_sessao(ci) : NULL;
    GLuint t = logo ? tex_obter_logo_larg_qualquer(logo, 430) : 0;
    float aspect = logo ? tex_aspecto(logo) : 0;
    if (t && aspect > 0) {
      float w = fminf(430, 120 * aspect), h = w / aspect;
      gfx_rect((GfxRect){x, 120 + 120 - h, w, h}, t, GFX_TEXTO,
               0, 0, 0, 0, 1, 1, 1, aTexto);
    } else if (ci) {
      txt_desenhar_alpha(txt_linha_corta(TXT_TITULO3, ci->titulo,
                         243, 242, 239, 255, 430), x, 120, aTexto);
    }
    return base;
  }
  logoH *= ajustes_hero_escala_logo();
  sinW = fminf(homeLarguraUtil(), sinW * ajustes_hero_escala_info());
  int contHero = (ci && ci->progresso > 0 && ci->restanteMin > 0);
  int seguirHero = (ci && ci->progresso == 0 && (trakt_e_a_seguir(ci->imdb) || simkl_e_a_seguir(ci->imdb) || cwo_conta_a_seguir(ci->imdb)));

  // Linha de meta. No web sao tokens juntados por "•"; ci->genero ja chega
  // como "Filme · Terror", que e o par (tipo, primeiro genero) do web.
  char metaLinha[288];
  hero_meta_linha(ci, metaLinha, sizeof metaLinha);

  // Linha secundaria: destaque de progresso, selos e a nota do IMDb. O web so
  // mostra o IMDb aqui quando ja existe destaque ou selo (showImdbSecondary);
  // no outro caso ele vai para o fim da linha de meta.
  char destaque[64];
  destaque[0] = 0;
  if (contHero) snprintf(destaque, sizeof destaque, i18n("CONTINUAR DE ONDE PAROU  \xc2\xb7  %d MIN"),
                         ci->restanteMin);
  else if (seguirHero) {
    // O FUTURO DIZ QUANDO (issue #127): "ESTREIA 21 OUT", nao o "A SEGUIR" do
    // episodio que ja pode tocar. Mesma decisao e mesma data do card
    // (continuar.c), para os dois nao discordarem.
    // Futuro tambem na Ordenacao padrao, que nao separa futuros: estreia
    // conhecida ainda por vir.
    char quando[32];
    long long agoraMs = (long long)time(NULL) * 1000LL, estreia = cwo_estreia(ci->imdb);
    if ((cwo_e_futuro(ci->imdb) || (estreia != CWO_SEM_DATA && estreia > agoraMs)) &&
        cwo_data_curta(estreia, agoraMs, ajustes_idioma(), 1, quando, sizeof quando))
      snprintf(destaque, sizeof destaque, i18n("ESTREIA %s"), quando);
    else snprintf(destaque, sizeof destaque, "%s", i18n("A SEGUIR"));
  }
  const char *selo = (ci && ci->classificacao[0] && !contHero && !seguirHero) ? ci->classificacao : NULL;
  char nota[8];
  nota[0] = 0;
  int imdbRating = ci ? imdbnota_obter(ci->imdb, ci->nota, !strcmp(ci->tipo,"series")) : 0;
  // "Mostrar notas no destaque" desligado: nem o selo, nem a nota na linha
  // secundaria (nota[0] fica 0 e temSec nao conta com ela).
  if (ajustes_hero_notas() && imdbRating > 0) { snprintf(nota, sizeof nota, "%.1f", imdbRating / 10.0f); idioma_decimal_texto(nota, ajustes_idioma()); }
  // FILEIRA DE AMIGOS: a linha de quem assistiu, com o ponto do acento, ocupa a
  // linha secundaria (z1XtmW, hSc2e, IgzdA) no lugar de selo, nota e rostos.
  float aSec = 1.0f;
  const char *linhaAmigos = heroLinhaAmigosFusao(ci, principal, &aSec);
  if (linhaAmigos) { destaque[0] = 0; selo = NULL; nota[0] = 0; }
  int temSec = (destaque[0] || selo || nota[0] || (linhaAmigos && linhaAmigos[0]));

  // "Mostrar sinopse no destaque" desligado: hSin fica 0 e o layout (heroCopyLayout)
  // recolhe o espaco — o que esta embaixo sobe, sem buraco.
  const char *sinopse = (ci && ci->sinopse[0] && ajustes_hero_sinopse() && !layout_desktop_ativo()) ? ci->sinopse : "";

  float hSin = sinopse[0] ? txt_bloco_corta(heroSinEstilo(), sinopse, 255, 255, 255, -1, 0,
                                            sinW, heroSinEntrelinha(), 0.0f, sinLinhas)
                          : 0.0f;

  // Logo do titulo, ou o nome em texto quando nao ha logo
  // (.home-hero-title-text, 56/600 no modern — nao os 76 do TXT_TITULO1).
  // O catalogo guarda o logo do TMDB em `original` (4127 px de largura medidos
  // na C9, 1,3 a 1,6 s de decodificacao) e aqui ele nunca passa de
  // NV_LOGO_HERO_CHEIO_MAX_W. A politica de tamanho e a mesma do fundo e mora
  // em artehero.c; url que nao e do TMDB passa intacta.
  // Só o logo do hero fixa a seleção da sessão. Os cards vizinhos consultam a
  // seleção, mas não podem substituir a identidade que está na tela grande.
  // Durante a abertura/saída do detalhe a Home ainda pode ser desenhada por
  // baixo do backdrop. Nesse intervalo o item do hero pode ser A enquanto a
  // sessão ativa já é B; observar A ali sobrescreveria o snapshot de B antes
  // do primeiro frame do detalhe. A leitura simples mantém A no plano de
  // fundo, e a observação volta a ser permitida quando a Home recupera o
  // primeiro plano.
  // O titulo que SAI deslizando so e lido: quem observa e o que fica.
  const char *urlLogo = ci ? ((!principal || detail_aberto() || player_aberto())
                              ? artehero_logo_sessao(ci)
                              : heroLogoObservar(ci, heroLogoMaxW(lay, cheio))) : NULL;
  float maxWLogo = heroLogoMaxW(lay, cheio);
  // Durante a troca de enquadramento o decode pede a largura maior (uma textura
  // so) e o desenho mistura as duas larguras junto com a arte.
  float larguraLogo = maxWLogo;
  if (lay == HOME_LAYOUT_MODERNA && heroCheioT > 0.0f && heroCheioT < 1.0f) {
    float t = anim_suave(heroCheioT);
    maxWLogo = heroLogoMaxW(lay, 1);
    larguraLogo = anim_mistura(heroLogoMaxW(lay, 0), maxWLogo, t);
  }
  if (destaqueRetomadaTV()) {
    maxWLogo = fminf(maxWLogo, 420.0f * ajustes_hero_escala_logo());
    larguraLogo = fminf(larguraLogo, maxWLogo);
  }
  // Durante a promoção para o hero, entregar a textura menor já pronta evita
  // um quadro vazio; o cache continua reprocessando para o teto final.
  GLuint tlogo = urlLogo ? tex_obter_logo_larg_qualquer(urlLogo, maxWLogo) : 0;
  if (principal && ci) {
    if (!heroTempo.id[0]) heroTempoInicio(heroAtual);
    if (!strcmp(heroTempo.id, ci->imdb)) {
      titulo_tempo_logo(&heroTempo, "hero", urlLogo, tlogo, aTexto * heroEntra > 0.05f);
      if (aCopy > 0.05f) titulo_tempo_info(&heroTempo, "hero", ci, 0);
    }
  }
  // COR VIVA: o logo do mesmo titulo do destaque ("Cor da logo").
  if (urlLogo && principal) corviva_definir_logo(urlLogo, CORVIVA_HOME);
  // Igual ao detalhe: nome escrito so quando nao ha logo ou o cache ja falhou.
  // Antes, qualquer decode pendente caia no ramo de texto — ao voltar do
  // detalhe (catalogo com url nova do TMDB) parecia "sumiu a arte do titulo".
  int mostraNomeLogo = heroNomeLogo(ci, urlLogo && tex_falhou(urlLogo) ? NULL : urlLogo,
                                    tlogo != 0, desc_tmdb_idioma());
  int caption = mostraNomeLogo && urlLogo && !tex_falhou(urlLogo) && ci && ci->titulo[0];
  float captionH = caption ? txt_bloco_corta(heroMetaEstilo(), ci->titulo, 255, 255, 255,
                                            -1, 0, sinW, heroMetaLinha(), 0, 1) : 0;
  // Padrão has a shorter banner: fit the logo into the measured remaining
  // space when every real information line exists, including a caption.
  float minTop = 24.0f;
  if (lay == HOME_LAYOUT_PADRAO)
    minTop = base - ANC(NV_PAD_BANNER_H - NV_PAD_TEXTO_BASE) + 24.0f;
  else if (lay == HOME_LAYOUT_DINAMICA)
    minTop = base - ANC(NV_DIN_HERO_H - NV_DIN_TEXTO_BASE) + 54.0f;
  if (!heroCompactoTelefone() && !homeRetratoTelefone() && sinopse[0])
    hSin += txt_linha(heroSinEstilo(), "Ag", 255, 255, 255, 255).h - heroSinEntrelinha();
  AmigosTitulo amigos;
  int temAmigos = !linhaAmigos && ci && ci->imdb[0] && amigostitulo_obter(ci->imdb, &amigos);
  float friendsH = temAmigos ? NV_AMIGOS_HERO_H : 0.0f;
  if (vitTeto > minTop) minTop = vitTeto;
  HeroCopyLayout copy = heroCopyLayout(base, hSin, metaLinha[0] != 0, temSec,
                                      captionH, logoH, btnH, btnGap, minTop, slot, friendsH);
  TxtLinha tituloTelefone = {0};
  if (ajustes_hero_tamanho() && !heroCompactoTelefone()) {
    // Keep the enlarged block above the same row boundary and below the header.
    while (copy.logo + copy.logoHeight - minTop < logoH && sinopse[0] && sinLinhas > 1) {
      sinLinhas--;
      hSin = txt_bloco_corta(heroSinEstilo(), sinopse, 255, 255, 255, -1, 0,
                             sinW, heroSinEntrelinha(), 0, sinLinhas);
      hSin += txt_linha(heroSinEstilo(), "Ag", 255, 255, 255, 255).h - heroSinEntrelinha();
      copy = heroCopyLayout(base, hSin, metaLinha[0] != 0, temSec,
                            captionH, logoH, btnH, btnGap, minTop, slot, friendsH);
    }
  }
  if (vitTeto > 0.0f && !heroCompactoTelefone()) {
    // VITRINE DA COLECAO: o bloco nao sobe no cabecalho (anel, seletor). O
    // logo encolhe ate 88 px (o nome, ate a altura dele); faltando espaco a
    // sinopse perde linhas, depois a linha de amigos.
    float minLogo = 88.0f;
    if (!tlogo && mostraNomeLogo && ci && ci->titulo[0])
      minLogo = (float)txt_linha_corta(TXT_TITULO1, ci->titulo, 255, 255, 255, 255, maxWLogo).h;
    while (copy.logo + copy.logoHeight - minTop < minLogo && (hSin > 0.0f || friendsH > 0.0f)) {
      if (hSin > 0.0f) hSin = fmaxf(0.0f, hSin - heroSinEntrelinha());
      else friendsH = 0.0f, temAmigos = 0;
      copy = heroCopyLayout(base, hSin, metaLinha[0] != 0, temSec,
                            captionH, logoH, btnH, btnGap, minTop, slot, friendsH);
    }
    sinLinhas = (int)ceilf(hSin / heroSinEntrelinha());
    float fundo = copy.logo + copy.logoHeight;
    copy.logoHeight = fminf(logoH, fmaxf(minLogo, fundo - minTop));
    copy.logo = vitTopoBloco = fundo - copy.logoHeight;
  }
  if (heroCompactoTelefone()) {
    float minLogo = 48.0f;
    if (!tlogo && mostraNomeLogo && ci && ci->titulo[0]) {
      tituloTelefone = txt_linha_corta(TXT_TITULO2, ci->titulo, 255, 255, 255, 255, maxWLogo);
      minLogo = (float)tituloTelefone.h;
    }
    minTop = 132.0f;
    if (lay == HOME_LAYOUT_PADRAO)
      minTop += base - ANC(NV_PAD_BANNER_H - NV_PAD_TEXTO_BASE);
    else if (lay == HOME_LAYOUT_DINAMICA)
      minTop += base - (alturaTextoHeroDin() - ANC(NV_DIN_TEXTO_BASE));
    copy = heroCopyTelefone(base, &hSin, metaLinha[0] != 0, temSec, &captionH,
                            logoH * 0.75f, btnH, btnGap, minTop, slot, &friendsH, minLogo);
    sinLinhas = hSin > 0.0f ? (int)ceilf(hSin / heroSinEntrelinha()) : 0;
    temAmigos = friendsH > 0.0f;
    caption = captionH > 0.0f;
  }
  logoH = copy.logoHeight;
  float ySin = copy.synopsis, ySec = copy.secondary, yMeta = copy.meta;
  float logoY = copy.logo - cin * NV_CINEMA_DESCE;
  if (tlogo) {
    float ap = tex_aspecto(urlLogo);
    if (ap <= 0.0f) ap = 4.0f;
    float hTit = logoH, wTit = hTit * ap;
    if (wTit > larguraLogo) { wTit = larguraLogo; hTit = wTit / ap; }
    // Align the image to the slot base so actions sit directly below even
    // when a wide logo uses less than the maximum reserved height.
    GfxRect rl = { x, logoY + logoH - hTit, wTit, hTit };
    // MODO CINEMA: o logo ENCOLHE e ANDA ate o canto inferior esquerdo (o do
    // detalhe cruza-apaga, mas la o logo pequeno e outro desenho; aqui e o mesmo
    // logo, entao o caminho e continuo). Mesmas medidas de trailercinema.h.
    if (cin > 0.0f) {
      float wc, hc, fim;
      trailercinema_logo(ap, &wc, &hc);
      fim = trailercinema_base();
      rl.w = anim_mistura(wTit, wc, cin);
      rl.h = anim_mistura(hTit, hc, cin);
      rl.y = anim_mistura(logoY + logoH, fim, cin) - rl.h;
    }
    gfx_tex_aspect_atual = 0.0f;
    // Logo escuro vira branco. Mesma regra da tela de detalhe: o TMDB nao marca
    // claro/escuro, entao a decisao sai da luminancia MEDIDA (tex_luminancia).
    // Logo claro ou colorido passa intacto; -1 (ainda carregando) nao tinge.
    { GfxModo m = tex_marca_escura(urlLogo) ? GFX_MARCA : GFX_TEXTO;
      // O alfa da troca (sai o antigo, entra o novo) ja vem em aTexto.
      // OLED: com a opcao ligada o logo some enquanto o trailer toca (cin = 1) em vez
      // de ficar parado no canto; volta quando o trailer para.
      gfx_rect(rl, tlogo, m, 0, 0, 0, 0.0f, 1, 1, 1,
               aTexto * (ajustes_esconder_logo_trailer() ? 1.0f - cin : 1.0f)); }
  } else if (mostraNomeLogo && !caption) {
    // .legacy-webos .home-hero-title-text: 76px (components.css:19164), nao os
    // 56 do tema padrao.
    // Sem titulo NAO se inventa titulo. Aqui havia uma lista de demonstracao
    // ("Ruptura", "Silo", "Shrinking"...) que preenchia o hero com o nome de
    // outra serie quando o item ainda nao tinha nome — indistinguivel de dado
    // real para quem olha a tela. Mesma familia do elenco e da classificacao
    // que ja sairam do detalhe. Sem nome, o hero fica so com a arte, que ja
    // basta, e o texto aparece quando o dado chegar.
    if (ci && ci->titulo[0]) {
      TxtLinha tit = heroCompactoTelefone() ? tituloTelefone
                   : txt_linha_corta(TXT_TITULO1, ci->titulo, 255, 255, 255, 255, maxWLogo);
      txt_desenhar_alpha(tit, x, logoY + logoH - (float)tit.h,
                         aTexto * (1.0f - cin));
      // Sem logo, o nome pequeno entra embaixo (o mesmo do detalhe).
      if (cin > 0.005f) {
        TxtLinha t2 = txt_linha_corta(TXT_TITULO2, ci->titulo, 255, 255, 255, 255,
                                      NV_DETW_LOGO_MAXW * 0.5f);
        txt_desenhar_alpha(t2, x, trailercinema_base() - t2.h, ajustes_esconder_logo_trailer() ? 0.0f : aTexto * cin);
      }
    }
  }

  if (caption && aCopy > 0.004f)
    txt_bloco_corta(heroMetaEstilo(), ci->titulo, 255, 255, 255, x, copy.caption,
                    sinW, heroMetaLinha(), aCopy, 1);

  if (temAmigos && aCopy > 0.004f) {
    const float aCopyFora = aCopy;
    aCopy *= aSec;
    static const float ANEL[3] = { 0.04f, 0.045f, 0.055f };
    char linha[200];
    float d = NV_AMIGOS_HERO_H, lx;
    lx = x + svd_amigos_pilha(x, copy.friends, d, &amigos, amigos.n < 3 ? amigos.n : 3, 1, ANEL, aCopy) + 14.0f;
    amigostitulo_linha_destaque(&amigos, linha, sizeof linha);
    if (linha[0]) {
      TxtLinha lf = txt_linha_corta(heroMetaEstilo(), linha, 214, 217, 224, 255, sinW - (lx - x));
      txt_desenhar_alpha(lf, lx, copy.friends + (d - lf.h) * 0.5f, aCopy);
    }
    aCopy = aCopyFora;
  }

  if (metaLinha[0] && aCopy > 0.004f) {
    float badgeW=ci?badges_desenhar(badges_provedor(ci->provNome),x,yMeta,150,24,aCopy):0;
    TxtLinha lm = txt_linha_corta(heroMetaEstilo(), metaLinha, 179, 179, 179, 255,
                                  sinW-badgeW);
    // Meta e sinopse trocam JUNTO com o logo (heroTextoSai/Entra): o bloco e um
    // texto so, e o novo entra depois de rasterizado.
    txt_desenhar_alpha(lm, x+badgeW, yMeta, aCopy);
  }

  if (temSec && aCopy > 0.004f) {
    float cx = x;
    float a = aCopy * aSec;
    float scale = ajustes_hero_escala_info();
    float rowW = sinW / scale;
    if (scale != 1.0f) gfx_transformar(x, ySec, scale, 0, 0);
    if (linhaAmigos && linhaAmigos[0]) {
      float ar, ag, ab;
      ajustes_acento(&ar, &ag, &ab);
      TxtLinha la = txt_linha_corta(TXT_PAPEL_LABEL_S, linhaAmigos,
                                    GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, rowW - 22.0f);
      float cy = ySec + heroSecLinha() / scale * 0.5f;
      gfx_cor((GfxRect){ cx, cy - 5.0f, 10.0f, 10.0f }, 0.5f, ar, ag, ab, a);
      txt_desenhar_alpha(la, cx + 10.0f + NV_SP_BUTTONS, cy - la.h * 0.5f, a);
    }
    if (destaque[0]) {
      // .home-modern-hero-highlight: branco cheio, peso 600, tracking 0.04em.
      cx += txt_tracking(TXT_HERO_SEC, destaque, 255, 255, 255, cx, ySec, a,
                         NV_FT_HERO_SEC * 0.04f);
      cx += 14.0f;
    }
    if (selo) {
      // O mesmo selo de 28 px da aba Salvos e do detalhe; classificacao nao
      // ganha uma caixa vermelha propria em cada superficie.
      float bw = badge_largura(selo);
      if (cx + bw <= x + rowW)
        cx += badge_desenhar(cx, ySec + (heroSecLinha() / scale - BADGE_H) * 0.5f,
                             selo, BADGE_NEUTRO, a) + 14.0f;
    }
    if (nota[0] && imdbRating > 0) {
      float bw = badge_imdb_largura(imdbRating);
      if (cx + bw <= x + rowW)
        badge_imdb(cx, ySec + (heroSecLinha() / scale - BADGE_H) * 0.5f,
                   imdbRating, 0, a);
    }
    if (scale != 1.0f) gfx_sem_transformar();
  }

  if (sinopse[0] && (!(heroCompactoTelefone() || vitTeto > 0.0f) || hSin > 0.0f) && aCopy > 0.004f)
    txt_bloco_corta(heroSinEstilo(), sinopse, 255, 255, 255, x, ySin, sinW,
                    heroSinEntrelinha(), aCopy, sinLinhas);
  return copy.action;
}

#ifdef NV_TOUCH_UI
// TELEFONE EM PE (mock ios-01-home, tela fechada): logo, meta e selos
// centrados na area de conteudo (tela menos a barra do sistema), a pilula
// primaria do detalhe na largura dela e os quatro discos do detalhe embaixo.
// Sem sinopse. Os mesmos componentes do detalhe nas medidas do mock, em pt
// (retPt); o texto no fator do tamanho dele (retFator). Toque >= 44 pt.
enum { RET_PLAY, RET_LISTA, RET_FONTES, RET_TRAILER, RET_MAIS, RET_N };
#define RET_ALVO_MIN   128.0f   // px reais: 44 pt no telefone mais estreito
#define RET_BTN_PT      54.0f   // pilula e discos
#define RET_DISCO_GAP_PT 13.0f
#define RET_PILULA_GAP_PT 13.0f // pilula -> discos
#define RET_PILULA_MARGEM_PT 16.0f
#define RET_SELO_H_PT   20.0f   // faixa dos selos (o do IMDb tem 16)
#define RET_SELO_GAP_PT 20.0f   // selos -> pilula
#define RET_META_GAP_PT 14.0f   // meta -> selos
#define RET_LOGO_GAP_PT 16.0f   // logo -> meta
static GfxRect retAlvo[RET_N];
static int retAlvoOk[RET_N];
static int retFoco = -1, retSoAbre;
static float retMola[RET_N];
static Uint32 retTick;
static int pedidoAcaoDetalhe = -1;
static void ponteiroHero(int a, int b);

static GfxRect retEscala(GfxRect r, float s) {
  float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
  r.w *= s; r.h *= s; r.x = cx - r.w * 0.5f; r.y = cy - r.h * 0.5f;
  return r;
}
static void retAlvoDefinir(int i, GfxRect r, int ok) {
  float m = ANC(RET_ALVO_MIN);
  if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
  if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  retAlvo[i] = r; retAlvoOk[i] = ok;
}
// Liga o fator `f` e devolve o que leva medidas da camada da home (fator `eh`)
// para as dele; gfx_escala_sair(eh) volta.
static float retEm(float f, float eh) { gfx_escala_sair(f); return eh / f; }

static void desenhaCopiaRetrato(const CatItem *ci, int principal, float cx, float base,
                                int lay, int cheio, float aTexto, float aCopy, float cin) {
  if (!ci) return;
  const float a = aCopy, eh = gfx_escala();
  const float hBtn = retPt(RET_BTN_PT), dC = hBtn, gapD = retPt(RET_DISCO_GAP_PT);
  const float fG = retFator(RET_TIPO_G), fP = retFator(RET_TIPO_P);
  const float fMeta = fG * ajustes_hero_escala_info();   // o ajuste cresce a partir do mock
  float pw = fmaxf(4.0f * dC + 3.0f * gapD,
                   NV_TELA_W - ANC(nv_inset_d) - 2.0f * retPt(RET_PILULA_MARGEM_PT));
  int serie = !strcmp(ci->tipo, "series");
  int temEp = serie && ci->temporada > 0 && ci->episodio > 0;
  int soAbre = serie && !temEp;   // sem episodio conhecido o toque so abre a pagina
  if (principal) {
    Uint32 t = SDL_GetTicks();
    float dt = retTick ? (float)(Uint32)(t - retTick) * 0.001f : 0.0f;
    retTick = t;
    if (!focoHero) retFoco = -1;
    for (int i = 0; i < RET_N; i++)
      retMola[i] = ajustes_animacoes_reduzidas() ? (float)(retFoco == i)
                 : anim_mola(retMola[i], retFoco == i ? 1.0f : 0.0f, fminf(dt, 0.08f), NV_MOLA_FOCO);
    retSoAbre = soAbre;
  }

  // Rotulo do primario: o mesmo do detalhe ("Continuar T1:E3" / "Assistir").
  char rot[96];
  const char *verbo = i18n(ci->progresso > 0 ? "Continuar" : "Assistir");
  if (temEp) snprintf(rot, sizeof rot, i18n("%s T%d:E%d"), verbo, ci->temporada, ci->episodio);
  else snprintf(rot, sizeof rot, "%s", soAbre ? i18n("Ver título") : verbo);

  // Meta sem o episodio quando a pilula ja o diz.
  char meta[288];
  hero_meta_linha(ci, meta, sizeof meta);
  if (temEp) {
    char cab[192];
    snprintf(cab, sizeof cab, "S%d E%d%s%s", ci->temporada, ci->episodio,
             ci->nomeEpisodio[0] ? "  \xc2\xb7  " : "", ci->nomeEpisodio);
    size_t n = strlen(cab);
    if (!strncmp(meta, cab, n)) {
      const char *r = meta + n;
      if (!strncmp(r, "  \xc2\xb7  ", 6)) r += 6;
      memmove(meta, r, strlen(r) + 1);
    }
  }
  // Selos: classificacao e a marca do IMDb no fator pequeno (16 pt de altura),
  // a nota ao lado no da meta, como no mock. Larguras em unidades da home.
  const char *selo = ci->classificacao[0] ? ci->classificacao : NULL;
  int nota = ajustes_hero_notas() ? imdbnota_obter(ci->imdb, ci->nota, serie) : 0;
  VaiTocar vt;
  vt_montar(&vt, ci->imdb, temEp ? ci->temporada : 0, temEp ? ci->episodio : 0);
  char qualidade[128] = "", estado[80] = "";
  if (vt.tem) {
    vt.idiomas[0] = vt.tamanho[0] = 0;
    if (!strcmp(vt.hdr, "Dolby Vision")) snprintf(vt.hdr, sizeof vt.hdr, "DV");
    vt_chip_texto(&vt, qualidade, sizeof qualidade);
  }
  char rawStatus[32];
  const char *status = extras_status_titulo(ci->imdb, rawStatus, sizeof rawStatus)
    ? desc_status_chave(rawStatus, serie) : NULL;
  if (status) idioma_maiusc(estado, sizeof estado, i18n(status));
  float wSelo = 0.0f, wMarca = 0.0f, kP, kG, kM, wEstado = 0, wQualidade = 0;
  TxtLinha ln = {0}, lm = {0}, le = {0}, lq = {0};
  kP = retEm(fP, eh);
  if (selo) wSelo = badge_largura(selo) / kP;
  if (nota > 0) wMarca = badge_imdb_marca(0, 0, 0.0f) / kP;
  if (estado[0]) { le = txt_linha(TXT_MINI, estado, 235,235,235,255); wEstado = le.w / kP + retPt(10); }
  if (qualidade[0]) {
    lq = txt_linha_corta(TXT_MINI, qualidade, 225,227,232,255, pw * kP * .42f);
    wQualidade = lq.w / kP + retPt(20);
  }
  kG = retEm(fG, eh);
  if (nota > 0) { char t[8]; badge_nota_texto(t, sizeof t, nota); ln = txt_linha(TXT_CAPTION2, t, 235, 235, 235, 255); }
  kM = retEm(fMeta, eh);
  if (meta[0]) lm = txt_linha_corta(TXT_HERO_META, meta, 235, 235, 235, 255, pw * kM);
  gfx_escala_sair(eh);
  const float gSelo = retPt(8.0f), gNota = retPt(5.0f);
  float wNota = nota > 0 ? wMarca + gNota + (float)ln.w / kG : 0.0f;
  int temSelos = wSelo > 0.0f || wNota > 0.0f || wEstado > 0 || wQualidade > 0;

  // De baixo para cima: discos, pilula, selos, meta, logo.
  float yDisco = base - dC;
  float yPil = yDisco - retPt(RET_PILULA_GAP_PT) - hBtn;
  float hSelo = retPt(RET_SELO_H_PT);
  float ySelo = yPil - retPt(RET_SELO_GAP_PT) - hSelo;
  float yFim = temSelos ? ySelo - retPt(RET_META_GAP_PT) : yPil - retPt(RET_SELO_GAP_PT);
  float yMeta = yFim - (meta[0] ? (float)lm.h / kM : 0.0f);
  float baseLogo = (meta[0] ? yMeta : yFim) - retPt(RET_LOGO_GAP_PT);

  // Logo (o mesmo pedido e o mesmo cache do destaque largo), centrado.
  const char *urlLogo = (!principal || detail_aberto() || player_aberto())
                      ? artehero_logo_sessao(ci) : heroLogoObservar(ci, heroLogoMaxW(lay, cheio));
  float maxWLogo = heroLogoMaxW(lay, cheio);
  GLuint tlogo = urlLogo ? tex_obter_logo_larg_qualquer(urlLogo, maxWLogo) : 0;
  if (principal) {
    if (!heroTempo.id[0]) heroTempoInicio(heroAtual);
    if (!strcmp(heroTempo.id, ci->imdb)) {
      titulo_tempo_logo(&heroTempo, "hero", urlLogo, tlogo, aTexto * heroEntra > 0.05f);
      if (aCopy > 0.05f) titulo_tempo_info(&heroTempo, "hero", ci, 0);
    }
    if (urlLogo) corviva_definir_logo(urlLogo, CORVIVA_HOME);
  }
  int mostraNome = heroNomeLogo(ci, urlLogo && tex_falhou(urlLogo) ? NULL : urlLogo,
                                tlogo != 0, desc_tmdb_idioma());
  float aLogo = aTexto * heroEntra * (1.0f - cin);   // em pe nao ha segunda copia: segue a arte
  if (tlogo && !mostraNome) {
    float ap = tex_aspecto(urlLogo);
    if (ap <= 0.0f) ap = 4.0f;
    float h = retPt(RET_LOGO_H_PT) * ajustes_hero_escala_logo(), w = h * ap;
    float wMax = fminf(maxWLogo, pw);
    if (w > wMax) { w = wMax; h = w / ap; }
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ cx - w * 0.5f, baseLogo - h, w, h }, tlogo,
             tex_marca_escura(urlLogo) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, aLogo);
  } else if (ci->titulo[0]) {
    TxtLinha tit = txt_linha_corta(TXT_TITULO2, ci->titulo, 255, 255, 255, 255, pw);
    txt_desenhar_alpha(tit, cx - tit.w * 0.5f, baseLogo - (float)tit.h, aLogo);
  }
  if (a <= 0.004f) return;

  if (meta[0]) {
    retEm(fMeta, eh);
    txt_desenhar_alpha(lm, cx * kM - lm.w * 0.5f, yMeta * kM, a);
    gfx_escala_sair(eh);
  }
  if (temSelos) {
    int nSelos = (wSelo > 0) + (wNota > 0) + (wEstado > 0) + (wQualidade > 0);
    float x = cx - (wSelo + wNota + wEstado + wQualidade + (nSelos - 1) * gSelo) * .5f;
    float yc = ySelo + hSelo * 0.5f;
    if (wEstado > 0) {
      plrui_material_plano((GfxRect){x,ySelo,wEstado,hSelo},retPt(3),a);
      retEm(fP, eh);
      txt_desenhar_alpha(le, (x + retPt(5))*kP, yc*kP-le.h*.5f,a);
      gfx_escala_sair(eh);
      x += wEstado + gSelo;
    }
    retEm(fP, eh);
    if (selo) { badge_desenhar(x * kP, yc * kP - BADGE_H * 0.5f, selo, BADGE_NEUTRO, a); x += wSelo + gSelo; }
    if (nota > 0) badge_imdb_marca(x * kP, yc * kP - BADGE_H * 0.5f, a);
    if (nota > 0) {
      retEm(fG, eh);
      txt_desenhar_alpha(ln, (x + wMarca + gNota) * kG, yc * kG - ln.h * 0.5f, a);
    }
    gfx_escala_sair(eh);
    x += wNota + (wNota > 0 ? gSelo : 0);
    if (wQualidade > 0) {
      plrui_material_plano((GfxRect){x,ySelo,wQualidade,hSelo},hSelo*.5f,a);
      gfx_cor((GfxRect){x+retPt(4),yc-retPt(2),retPt(4),retPt(4)},.5f,GFX_TOK_RGB(NV_C_HOME21_C_4CD973),a);
      retEm(fP, eh);
      txt_desenhar_alpha(lq,(x+retPt(12))*kP,yc*kP-lq.h*.5f,a);
      gfx_escala_sair(eh);
    }
  }

  // Primario: a superficie da pilula primaria do app (realce) com o triangulo
  // e o rotulo do Play do detalhe, grupo centrado.
  { float f = principal ? retMola[RET_PLAY] : 0.0f;
    GfxRect rp = { cx - pw * 0.5f, yPil, pw, hBtn };
    if (principal) retAlvoDefinir(RET_PLAY, rp, a > 0.3f && cin < 0.005f);
    rp = retEscala(rp, 1.0f + (NV_DETW2_FOCO_SX - 1.0f) * f);
    unsigned tb = botao_superficie_rgb(rp, 1.0f, a);
    float s = rp.h / NV_DETW2_BTN_H;
    float iw = soAbre ? 0.0f : NV_DETW2_BTN_ICONE_W * s, ih = NV_DETW2_BTN_ICONE_H * s;
    float gi = soAbre ? 0.0f : NV_DETW2_BTN_GAPI * s;
    retEm(fG, eh);
    TxtLinha lb = txt_linha_corta(TXT_DET_BOTAO, rot, GFX_RGB_BYTES(tb), 255,
                                  (rp.w - NV_DETW2_BTN_PADX * 2 * s - iw - gi) * kG);
    float lw = (float)lb.w / kG;
    float x = rp.x + (rp.w - (iw + gi + lw)) * 0.5f;
    txt_desenhar_alpha(lb, (x + iw + gi) * kG, (rp.y + rp.h * 0.5f) * kG - lb.h * 0.5f, a);
    gfx_escala_sair(eh);
    if (!soAbre)
      gfx_rect((GfxRect){ x, rp.y + (rp.h - ih) * 0.5f, iw, ih }, 0, GFX_PLAY,
               0, 0, 0, 0.0f, GFX_RGB_NORMALIZADO(tb), a); }

  // Discos do detalhe: biblioteca, fontes, trailer, mais.
  { static const char *const ICONE[RET_N] = { NULL, "mais", "aj_layers", "aj_clapperboard", "aj_ellipsis" };
    float x = cx - (4.0f * dC + 3.0f * gapD) * 0.5f;
    for (int i = RET_LISTA; i < RET_N; i++, x += dC + gapD) {
      float f = principal ? retMola[i] : 0.0f;
      GfxRect rc = { x, yDisco, dC, dC };
      if (principal) retAlvoDefinir(i, rc, a > 0.3f && cin < 0.005f);
      rc = retEscala(rc, 1.0f + (NV_DETW2_FOCO_SY - 1.0f) * f);
      botao_disco(rc, i == RET_LISTA && ci->naLista ? "check" : ICONE[i], f, a);
    } }
}

// Toque num botao do destaque em pe: o mesmo foco do toque no destaque, o
// item publicado na hora (a abertura parte da arte) e o pedido da acao.
static void retFocar(int i, int b) {
  (void)b;
  ponteiroHero(0, 0);
  retFoco = i;
}
static void retAtivar(int i, int b) {
  const CatItem *ci = cat_item_exato(heroAtual);
  retFocar(i, b);
  if (!ci) return;
  itemFoco.indice = heroAtual;
  itemFoco.rect = heroArteRect;
  itemFoco.arte = arteDoItem(ci, NULL);
  itemFoco.titulo = ci->titulo;
  itemFoco.genero = ci->genero;
  itemFoco.meta = ci->meta;
  publicarItemFoco();
  pedidoAcaoDetalhe = -1;
  switch (i) {
    case RET_PLAY:    if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL); if (retSoAbre) pedidoAbrir = 1; else pedidoTocar = 1; break;
    case RET_LISTA:   if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL); pedidoAbrir = 1; pedidoAcaoDetalhe = DETAIL_BARRA_LISTA; break;
    case RET_FONTES:  if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL); pedidoAbrir = 1; pedidoAcaoDetalhe = DETAIL_BARRA_FONTES; break;
    case RET_TRAILER: if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL); pedidoAbrir = 1; pedidoAcaoDetalhe = DETAIL_BARRA_TRAILER; break;
    default:          abrirMenuCartaz(); break;
  }
}
#endif
int home_pediu_acao_detalhe(void) {
#ifdef NV_TOUCH_UI
  int v = pedidoAcaoDetalhe; pedidoAcaoDetalhe = -1; return v;
#else
  return -1;
#endif
}

// `saida` = 0..1 de quanto o detalhe ja tomou a tela. So o TEXTO do hero sai
// (desce e apaga); a arte fica parada, porque e a mesma arte que o detalhe vai
// usar. Era isso que faltava para a abertura ler como rearranjo de layout e
// nao como troca de tela.
static void ponteiroHero(int a, int b);
static GfxRect heroArtworkRect(int lay, int cheio) {
  if (layout_desktop_ativo())
    return (GfxRect){0, dinHeroY(), NV_TELA_W, NV_TELA_H};
  if (lay == HOME_LAYOUT_PADRAO) return padBannerRect();
  GfxRect r = lay == HOME_LAYOUT_DINAMICA
            ? (GfxRect){0, dinHeroY(), NV_TELA_W, ANC(NV_DIN_ARTE_H)}
            : cheio ? (GfxRect){0, 0, NV_TELA_W, ANC(NV_HERO_CHEIO_H)}
                    : (GfxRect){ANC(NV_HERO_ARTE_X), 0, ANC(NV_HERO_ARTE_W), ANC(NV_HERO_ARTE_H)};
#ifdef NV_TOUCH_UI
  if (heroCompactoTelefone()) {
    if (lay == HOME_LAYOUT_DINAMICA) r.h = repousoFileirasDin() - 20.0f;
    else {
      float repouso = ANC(NV_SHELF_TOP) + empurraHeroModerna() - 20.0f;
      float primeira = topoFileiras() - scrollY - 20.0f;
      r.h = fminf(r.h, fminf(repouso, fmaxf(132.0f, primeira)));
      if (homeRetratoTelefone()) { r.x = 0.0f; r.w = NV_TELA_W; }
      else r.w = fminf(r.w, NV_TELA_W - r.x);
    }
  }
#endif
  return r;
}

static GfxRect heroArtworkOverlayRect(GfxRect r, GfxRect hero) {
#ifdef NV_TOUCH_UI
  if (heroCompactoTelefone()) {
    float x = fmaxf(r.x, hero.x), y = fmaxf(r.y, hero.y);
    float dir = fminf(r.x + r.w, hero.x + hero.w);
    float base = fminf(r.y + r.h, hero.y + hero.h);
    if (r.w <= 0.0f || r.h <= 0.0f || dir <= x || base <= y)
      return (GfxRect){x, y, 0, 0};
    float escala = fminf(1.0f, fminf((dir - x) / r.w, (base - y) / r.h));
    float w = r.w * escala, h = r.h * escala;
    return (GfxRect){dir - w, y, w, h};
  }
#else
  (void)hero;
#endif
  return r;
}

static float m6BaseCopia(float cab, float arteY, int dinamica) {
  return cab - NV_SP_BLOCKS + (dinamica ? arteY : -m6SubidaAviso);
}

static float heroBaseCopia(int lay, GfxRect r, float empurra, float descida) {
  if (lay == HOME_LAYOUT_PADRAO) return r.y + r.h - ANC(NV_PAD_TEXTO_BASE) + descida;
  if (lay == HOME_LAYOUT_DINAMICA) return r.y + alturaTextoHeroDin() - ANC(NV_DIN_TEXTO_BASE) + descida;
  return ANC(NV_SHELF_TOP - NV_HERO_COPY_GAP - 24.0f) + empurra + descida;
}
static GfxRect heroEditorialRect(int editorial, float aspect) {
  float largura = NV_TELA_W;
  GfxRect r = {0, 0, largura, homeRetratoTelefone() ? largura * (500.0f / 1920.0f) : ANC(500.0f)};
  if (editorial == 2 && aspect > 0.0f) {
    r.w = fminf(largura, ANC(500.0f) * aspect);
    r.h = r.w / aspect; r.x = largura - r.w;
  }
  return r;
}
#ifdef NV_TOUCH_UI
static void heroTrailerAtualizaRect(GfxRect r, float saida) {
  if (telefoneui_ativo() && !heroTrailerNoCartao && saida <= 0.001f && heroTrailerItem >= 0 && heroTrailerItem == heroAtual &&
      trailer_aberto() && !trailer_cheia() && trailer_dono() == TRAILER_DONO_HOME)
    trailer_rect(r);
}
#endif
// Estado dos botoes por titulo, separado do desenho para o harness cobrir a
// regra de foco sem GL. A consulta por titulo percorre copias do catalogo:
// so refazer na mudanca.
static void heroBotoesSincronizar(const CatItem *ci) {
  unsigned rev = cat_revisao_itens();
  int fonte = ajustes_fonte_biblioteca();
  int limite = ajustes_cw_concluido();
  if (hb.indice != heroAtual || hb.revisao != rev || hb.fonte != fonte || hb.limite != limite) {
    if (hb.indice != heroAtual || strcmp(hb.imdb, ci->imdb)) {
      snprintf(hb.imdb, sizeof hb.imdb, "%s", ci->imdb);
      // O foco NAO volta para Assistir na virada: na rotacao automatica o OK
      // reproduzia outra obra enquanto a pessoa lia a sinopse. O botao focado
      // que nao existir no titulo novo cai no fallback ao fim.
      hb.armado = -1;
    }
    hb.indice = heroAtual;
    hb.revisao = rev;
    hb.fonte = fonte;
    hb.limite = limite;
    hb.acoes = hero_acoes_tv(ci, 1, 1, fonte, limite);
  }
  if ((hb.foco == HB_PLAY && !hb.acoes.reproducao) || (hb.foco == HB_LISTA && !hb.acoes.biblioteca))
    hb.foco = hb.acoes.reproducao ? HB_PLAY : HB_TITULO;
}

static void heroDesenharBotoes(const CatItem *ci, float x, float y, float h, float alpha, int ativo) {
  static char dono;
  heroBotoesSincronizar(ci);
  HeroAcoes a = hb.acoes;
  char play[128];
  const char *verbo = i18n(a.reproducao == HERO_CONTINUAR ? "Continuar" : "Assistir");
  if (ci->episodio > 0)
    snprintf(play, sizeof play, i18n("%s T%d:E%d"), verbo, ci->temporada, ci->episodio);
  else snprintf(play, sizeof play, "%s", verbo);
  const char *rot[HB_N] = { a.reproducao ? play : NULL,
                            i18n("Ver título"), a.biblioteca ? i18n("Minha lista") : NULL };
  const char *ico[HB_N] = { "pl_play-f", NULL, a.biblioteca == HERO_SALVO ? "pl_check" : "aj_plus" };
  // Preserva a ancora da sinopse. Em RTL a primeira acao fica a direita do grupo.
  int rtl = homeRtl();
  y += (h - BT_ACAO) * 0.5f;
  for (int j = 0; j < HB_N; j++) {
    int i = rtl ? HB_N - 1 - j : j;
    if (!rot[i]) continue;
    float f = foco_vivo(&dono, i, focoHero && i == hb.foco);
    float w = bt(x, y, BT_ACAO, ico[i], rot[i], NULL, 0, NULL, f, BT_PAGINA, alpha);
    if (ativo) hb.alvo[i] = (GfxRect){ x, y, w, BT_ACAO };
    x += w + NV_SP_BUTTONS;
  }
  heroBaseTexto = y + BT_ACAO;
}

static void alvoAcaoHero(GfxRect r, float saida, float cin, float alpha) {
  float primeira = topoFileiras() - scrollY;
  if (homeRetratoTelefone() && (r.x < homeConteudoX() || r.x + r.w > homeConteudoDireita())) return;
  if (saida <= 0.001f && cin <= 0.005f && alpha > 0.25f &&
      r.y >= 132.0f && r.y + r.h <= fminf(NV_TELA_H, primeira - 24.0f))
    ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroHero, NULL, 0, 0);
}
// O veu do destaque dos layouts novos (GFX_VITRINE), `h` = altura da arte. Na
// Dinamica o veu de baixo comeca no MESMO y absoluto que tinha com a arte de
// 780 (0,38 x 780): o texto le igual, e a arte segue escurecendo ate a base.
// LUZ AMBIENTE B (Fluxo 01, 15/12/2026): a Dinamica na TV, sem M6, desenha a
// arte em cover e os veus/luz da paleta da arte (homeluz.c) por cima, no lugar
// das rampas do GFX_VITRINE. Moderna, Padrao, mobile e desktop ficam como estao.
static int luzB(int lay) {
  // O APK tambem compila NV_TOUCH_UI nas TVs. A interface pode mudar
  // sem recriar a janela, portanto decidir pelo modo ativo em cada uso.
  return lay == HOME_LAYOUT_DINAMICA && layout_tv_ativo() && !m6_ativo();
}
static void heroVeuLayout(int lay, float h) {
  vitVeu = 0.92f; vitDissolve = 1.0f; vitRaio = 0.0f;
  vitAncora = lay == HOME_LAYOUT_PADRAO ? 0.30f : 0.28f;
  vitVeuIni = lay == HOME_LAYOUT_DINAMICA ? 0.38f * alturaTextoHeroDin() / h : 0.0f;
}
static const char *palcoArte(const CatItem *item) {
  if (!item) return NULL;
  const char *poster = arte_por_formato(item, 0);
  // Resolve the selected source before detail has enriched the catalog.
  const char *art = artehero_url_destaque(item, ajustes_hero_fonte(),
                                         ajustes_hero_arte_diferente());
  if (!art || !art[0] || artehero_mesma_foto(art, item->poster) ||
      artehero_mesma_foto(art, poster) || tex_falhou(art)) return NULL;
  return art;
}
// Triptych side panels: another backdrop variant of the same title, never the
// poster nor the centre art; NULL = reuse the centre art with another crop.
static const char *palcoArteOutra(const CatItem *item, const char *centro, const char *evita) {
  const char *v[3] = { item->backdropTmdb, item->backdropTrakt, item->backdropCatalogo };
  for (int i = 0; i < 3; i++) {
    if (!v[i][0] || artehero_mesma_foto(v[i], centro) || (evita && artehero_mesma_foto(v[i], evita)) ||
        artehero_mesma_foto(v[i], item->poster) || artehero_mesma_foto(v[i], arte_por_formato(item, 0)) ||
        tex_falhou(v[i])) continue;
    return v[i];
  }
  return NULL;
}
// Stage art concepts (owner 18/10): backdrops only, then the title logo.
static void desenhaPalcoItem(const CatItem *item, float a) {
  // Snapshots keep the resolved URL, including outgoing art after a setting change.
  const char *art = item->backdrop;
  GLuint tex = art[0] ? tex_obter_palco(art) : 0;
  if (!tex || a <= 0.004f) return;
  const float W = NV_TELA_W, H = NV_TELA_H;
  const int m = palcoFundoModo;
  gfx_tex_aspect_atual = tex_aspecto(art);
  if (m == PALCO_ARTE) {
    gfx_rect((GfxRect){0, 0, W, H}, tex, GFX_VITRINE, 0.20f, 0.5f, 0, 0, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0;
    return;
  }
  // Logo box (x, y, w, h) and alignment, from the approved concept CSS.
  float lx = W * 0.054f, ly = H * 0.116f, lw = W * 0.30f, lh = H * 0.196f;
  int centro = 1, meio = 0;
  if (m == PALCO_CORTINA) {
    centro = 0;
    gfx_rect((GfxRect){W * 0.22f, 0, W * 0.78f, H * 0.62f}, tex, GFX_PALCO_ARTE, 0, 0, 0.5f, 0, 0, 0, 0, a);
  } else if (m == PALCO_AURA) {
    GLuint b = gfx_desfocado(tex, art);
    if (b) gfx_rect((GfxRect){0, 0, W, H}, b, GFX_PALCO_ARTE, 0, 1, 0.5f, 0, 0, 0, 0, a);
    lw = W * 0.36f; ly = H * 0.142f;
  } else if (m == PALCO_MONUMENTO) {
    gfx_rect((GfxRect){0, 0, W, H}, tex, GFX_PALCO_ARTE, 0, 4, 0.5f, 0, 0, 0, 0, a);
    lw = W * 0.58f; ly = H * 0.053f; lh = H * 0.338f; meio = 1;
  } else {
    // skewX(-8deg) strips, flex 1 / 1.6 / 1 with a 0.6% gap, 4% bleed per side.
    const char *lado[2];
    lado[0] = palcoArteOutra(item, art, NULL);
    lado[1] = palcoArteOutra(item, art, lado[0]);
    float h = H * 0.533f, s = h * 0.1405f, gap = W * 0.006f;
    float u = (W * 1.08f - gap * 2.0f) / 3.6f, x = -W * 0.04f;
    for (int i = 0; i < 3; i++) {
      float w = i == 1 ? u * 1.6f : u;
      const char *url = i == 1 ? art : lado[i / 2];
      GLuint t = url ? tex_obter_palco(url) : 0;
      if (!t) { url = art; t = tex; }
      gfx_tex_aspect_atual = tex_aspecto(url);
      gfx_rect((GfxRect){x - s * 0.5f, 0, w + s, h}, t, GFX_PALCO_ARTE, s / (w + s),
               i == 1 ? 2 : 3, url == art && i != 1 ? (i ? 0.85f : 0.15f) : 0.5f,
               0, 0, 0, 0, a);
      x += w + gap;
    }
    lw = W * 0.26f; ly = H * 0.284f; lh = H * 0.142f;
  }
  gfx_tex_aspect_atual = 0;
  if (centro) lx = (W - lw) * 0.5f;
  const char *uL = logotitulo_url(item, lw);
  GLuint tl = uL ? tex_obter_logo_larg_qualquer(uL, lw) : 0;
  float asp = tl ? tex_aspecto(uL) : 0.0f;
  if (tl && asp > 0.01f) {
    float wL = lw, hL = wL / asp;
    if (hL > lh) { hL = lh; wL = hL * asp; }
    gfx_rect((GfxRect){ centro ? lx + (lw - wL) * 0.5f : lx, meio ? ly + (lh - hL) * 0.5f : ly + lh - hL, wL, hL },
             tl, tex_marca_escura(uL) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, a);
  } else if (item->titulo[0]) {
    TxtLinha t = txt_linha_corta(TXT_ILHA_TITULO, item->titulo, 255, 255, 255, 255, lw);
    txt_desenhar_alpha(t, centro ? lx + (lw - t.w) * 0.5f : lx, ly + lh - t.h, a);
  }
  if (m == PALCO_CORTINA && item->sinopse[0]) {
    char frase[sizeof item->sinopse];
    snprintf(frase, sizeof frase, "%s", item->sinopse);
    char *fim = strstr(frase, ". ");
    if (fim) fim[1] = 0;
    txt_bloco_corta(heroSinEstilo(), frase, 255, 255, 255, lx, H * 0.33f, lw,
                    heroSinEntrelinha(), a * 0.8f, 2);
  }
}
static void desenhaPalcoArte(void) {
  const CatItem *item = cat_item_exato(palcoFundoItem);
  const char *art = palcoArte(item);
  GLuint tex = art ? tex_obter_palco(art) : 0;
  int mudou = palcoMostra != palcoFundoItem ||
    strcmp(palcoItens[0].backdrop, art ? art : "") ||
    (item && (strcmp(palcoItens[0].backdropTmdb, item->backdropTmdb) ||
              strcmp(palcoItens[0].backdropTrakt, item->backdropTrakt) ||
              strcmp(palcoItens[0].backdropCatalogo, item->backdropCatalogo) ||
              strcmp(palcoItens[0].logo, item->logo)));
  if (mudou && palcoItemA >= 1.0f && (tex || !art)) {
    palcoAnterior = palcoMostra;
    palcoItens[1] = palcoItens[0];
    palcoMostra = palcoFundoItem;
    if (item) palcoItens[0] = *item;
    else memset(&palcoItens[0], 0, sizeof palcoItens[0]);
    snprintf(palcoItens[0].backdrop, sizeof palcoItens[0].backdrop, "%s", art ? art : "");
    palcoItemA = palcoAnterior < 0 || ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
  }
  if (palcoItemA < 1.0f)
    desenhaPalcoItem(&palcoItens[1], palcoFundoAlpha * (1.0f - palcoItemA));
  desenhaPalcoItem(&palcoItens[0], palcoFundoAlpha * palcoItemA);
}
// M6 (y6BHN): a linha "Movie · Drama · 2023 · 1 h 46" do hero fixo, com cada
// campo obedecendo ao seu ajuste (genero, ano, duracao), como no hero de
// sempre. Com tudo ligado e o `meta` do catalogo inteiro, sem remontar.
static void m6HeroMeta(const CatItem *ci, char *dst, size_t n) {
  dst[0] = 0;
  if (!ci) return;
  const char *gen = ajustes_hero_genero() ? ci->genero : "";
  char resto[200] = "";
  if (ajustes_hero_ano() && ajustes_hero_duracao()) snprintf(resto, sizeof resto, "%s", ci->meta);
  else if (ci->meta[0]) {
    // O `meta` chega como "ANO  ·  DURACAO" (descoberta.c); sem o separador e
    // so digitos e o ano, senao e a duracao (o mesmo corte do hero de sempre).
    char ano[28] = "", dur[96] = "";
    const char *sep = strstr(ci->meta, "\xc2\xb7");
    if (sep) {
      size_t k = (size_t)(sep - ci->meta);
      while (k && ci->meta[k - 1] == ' ') k--;
      if (k >= sizeof ano) k = sizeof ano - 1;
      memcpy(ano, ci->meta, k); ano[k] = 0;
      const char *d = sep + 2;
      while (*d == ' ') d++;
      snprintf(dur, sizeof dur, "%s", d);
    } else {
      int soDigitos = 1;
      for (const char *p = ci->meta; *p; p++) if (*p < '0' || *p > '9') { soDigitos = 0; break; }
      snprintf(soDigitos ? ano : dur, soDigitos ? sizeof ano : sizeof dur, "%s", ci->meta);
    }
    if (!ajustes_hero_ano()) ano[0] = 0;
    if (!ajustes_hero_duracao()) dur[0] = 0;
    snprintf(resto, sizeof resto, "%s%s%s", ano, ano[0] && dur[0] ? " \xc2\xb7 " : "", dur);
  }
  char baseMeta[280];
  snprintf(baseMeta, sizeof baseMeta, "%s%s%s", gen, gen[0] && resto[0] ? " \xc2\xb7 " : "", resto);
  if (ci->restanteMin > 0 && ci->temporada > 0 && ci->episodio > 0 && baseMeta[0])
    snprintf(dst, n, i18n("T%d E%d · %s"), ci->temporada, ci->episodio, baseMeta);
  else if (ci->restanteMin > 0 && ci->temporada > 0 && ci->episodio > 0)
    snprintf(dst, n, i18n("T%d:E%d"), ci->temporada, ci->episodio);
  else
    snprintf(dst, n, "%s", baseMeta);
}

static void m6HeroLinhaContinue(const CatItem *ci, char *dst, size_t n) {
  dst[0] = 0;
  // O "a seguir" que ainda nao foi ao ar: "ESTREIA 20 DEZ" na mesma linha,
  // a mesma decisao do cartao (continuar_estreia).
  if (continuar_estreia(ci, 1, dst, n)) return;
  if (!ci || ci->restanteMin <= 0) return;
  char t[48];
  int h = ci->restanteMin / 60, m = ci->restanteMin % 60;
  if (h && m) snprintf(t, sizeof t, i18n("%dH %dMIN"), h, m);
  else if (h) snprintf(t, sizeof t, i18n("%dH"), h);
  else snprintf(t, sizeof t, i18n("%d MIN"), m);
  snprintf(dst, n, i18n("CONTINUAR DE ONDE PAROU · %s"), t);
}

// O hero M6 com os textos que os ajustes do destaque deixam: a linha de
// meta, a sinopse e o selo IMDb (zera o resto de `h`).
static void m6HeroTextos(const CatItem *ci, M6Hero *h, char *meta, size_t n) {
  memset(h, 0, sizeof *h);
  m6HeroMeta(ci, meta, n);
  h->item = ci; h->meta = meta;
  h->sinopse = ci && ajustes_hero_sinopse() ? ci->sinopse : NULL;
  h->semNota = !ajustes_hero_notas();
}

static void desenhaFundo(Uint32 agora);
static int m6FundoPendente;
static void m6FundoDescarregar(Uint32 agora) {
  if (!m6FundoPendente) return;
  m6FundoPendente = 0;
  float g = gfx_opacidade_grupo;
  gfx_opacidade_grupo = 1.0f;
  desenhaFundo(agora);
  gfx_opacidade_grupo = g;
}

static void desenhaHero(Uint32 agora, float saida) {
  const int motionReduzido = ajustes_animacoes_reduzidas();
  float aArte = 1.0f;
  if (!layout_desktop_ativo() && ajustes_home_layout() == HOME_LAYOUT_DINAMICA && palcoFundoModo == PALCO_ARTE) {
    m6FundoDescarregar(agora);
    const CatItem *item = cat_item_exato(palcoFundoItem);
    const char *art = palcoArte(item);
    GLuint tex = art ? tex_obter_hero(art) : 0;
    if (tex && palcoFundoAlpha > 0.004f) {
      gfx_tex_aspect_atual = tex_aspecto(art);
      int split = dinPalcoSplit() && fileiras[foco.fileira].tipo == FILEIRA_HEROI_DIVIDIDO;
      gfx_rect((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, tex,
               split ? GFX_HERO_CHEIO : GFX_VITRINE,
               split ? 0.0f : 0.20f, split ? 0.0f : 0.5f, 0, 0, 0, 0, 0, palcoFundoAlpha);
      gfx_tex_aspect_atual = 0;
    }
    return;
  }
  if (!layout_desktop_ativo() && palcoFundoModo != PALCO_ATUAL) { m6FundoDescarregar(agora); desenhaPalcoArte(); return; }
  // MEDIDO no app web: .home-modern-hero-media fica em x=555, y=0, 1421x670.
  // A conta que estava aqui (0.28*W - 56 = 481,6 de largura 1438) vinha de
  // proporcao estimada e punha a arte 73px a esquerda do lugar.
  // Faixa ou tela cheia, conforme `modernHeroFullScreenBackdropEnabled`. Sao os
  // dois estados da MESMA tela, nao dois layouts — e cada um tem a sua rampa de
  // degrade, medida separadamente (ver GFX_HERO e GFX_HERO_CHEIO em gfx.c).
  const int lay = layoutHome();
  // O DESTAQUE PRINCIPAL DA MODERNA E SEMPRE TELA CHEIA (dono, 04/10): com o
  // foco no proprio destaque ele e outra coisa que o resto da home. O ajuste
  // "Fundo em tela cheia" so decide a arte quando o foco esta nas fileiras.
  // A fileira de AMIGOS tambem (dono, 05/10): o destaque dela e o do titulo em
  // foco, com a arte inteira (pranchas z1XtmW, hSc2e, IgzdA).
  int cheio = homeRetratoTelefone() || ajustes_hero_cheio() ||
              (lay == HOME_LAYOUT_MODERNA &&
               (focoHero || (foco.fileira >= 0 && foco.fileira < nFileiras &&
                             fileiras[foco.fileira].tipo == FILEIRA_SOCIAL)));
  // Em tela cheia o bloco sobe 70px (ver layout.h).
  GfxModo modoHero = cheio ? GFX_HERO_CHEIO : GFX_HERO;
  GfxRect r = heroArtworkRect(lay, cheio);
  // A largura do logo continua acompanhando o layout escolhido.
  heroCheioPasso(lay, cheio, agora);
  // LAYOUTS NOVOS. O destaque deles e sempre "de titulo" (a arte do titulo em
  // foco) e nunca o de colecao/social da Moderna, que sao telas cheias de
  // outro assunto. Medidas do bloco de texto: a Moderna as le das constantes
  // de sempre, e os dois novos, do layout.h.
  float dinY = 0.0f, aVis = 1.0f;
  float logoH = NV_LOGO_HERO_H, sinW = NV_HERO_SIN_W;
  float btnH = NV_HERO_BOTAO_COMPACTO_H, btnGap = NV_HOME_HERO_BOTAO_GAP;
  int sinLinhas = 3;
  if (lay == HOME_LAYOUT_PADRAO) {
    // TELA CHEIA NA LARGURA (dono, 30/09): sem cartao, sem canto. A arte vai de
    // borda a borda e do topo da tela e se DISSOLVE na base para o fundo, onde
    // comecam as fileiras (o texto fica no trecho ainda opaco, com o veu).
    cheio = 0; modoHero = GFX_VITRINE;
    heroVeuLayout(lay, r.h);
    logoH = NV_PAD_LOGO_H; sinW = NV_PAD_SIN_W; sinLinhas = 3;
    btnH = NV_HERO_BOTAO_COMPACTO_H; btnGap = 22.0f;
  } else if (lay == HOME_LAYOUT_DINAMICA) {
    cheio = 0; modoHero = GFX_VITRINE;
    dinY = r.y;
    // A ARTE E A TELA INTEIRA (dono, 30/09: "como a Apple TV"); o texto fica
    // na zona de NV_DIN_HERO_H, acima da fileira que espia por baixo.
    // A arte apaga enquanto sobe (de NV_DIN_ARTE_FADE_A ate _B de rolagem): ela
    // e uma tela inteira e, sem isso, a ponta dela ficaria atras da primeira
    // fileira ancorada em cima.
    { float t = anim_clamp((-dinY - NV_DIN_ARTE_FADE_A) /
                           (NV_DIN_ARTE_FADE_B - NV_DIN_ARTE_FADE_A), 0.0f, 1.0f);
      aArte *= 1.0f - t * t * (3.0f - 2.0f * t); }
    // O texto sai ANTES de o destaque terminar de subir: rolar com o texto
    // inteiro na tela le como arrasto, e ele ja nao e o assunto da tela.
    aVis = anim_clamp(1.0f + dinY / 320.0f, 0.0f, 1.0f);
    heroVeuLayout(lay, r.h);
    if (luzB(lay)) modoHero = GFX_ARTE_M6;   // cover puro; os veus B vem depois
    logoH = NV_DIN_LOGO_H; sinW = 760.0f;
    btnH = NV_HERO_BOTAO_COMPACTO_H; btnGap = 22.0f;
  }

  if (layout_desktop_ativo()) {
    logoH = 210.0f; sinW = 700.0f; sinLinhas = 0;
    vitRaio = 0;
    aArte = 1;
    aVis = anim_clamp(1 + dinY / NV_TELA_H, 0, 1);
  }
  // M6 (efeitos-fundo.md §2): a arte em cover no retangulo do layout — tela
  // inteira na Moderna, faixa de 528 no Padrao —, sem as rampas do shader:
  // os veus lateral e base vem por cima, com as paradas exatas da prancha.
  if (m6_ativo()) {
    r = m6_hero_rect(); modoHero = GFX_ARTE_M6; cheio = 0; aVis = 1.0f;
    if (m6_dinamica()) {
      r.y = ajustes_animacoes_reduzidas() ? 0.0f : dinHeroY();
      aArte = m6DinHeroAlfa();
      if (aArte <= .004f) { m6FundoDescarregar(agora); return; }
      aVis = ajustes_animacoes_reduzidas()
           ? aArte
           : anim_clamp(1.0f + r.y / (M6_DIN_SUBIDA * .4f), 0.0f, 1.0f);
    }
  }
  sinW = homeTextoLargura(sinW);
  // COLECAO EM FOCO: o destaque vira o banner da pasta. Moderna e Padrao; a
  // Dinamica nao tem destaque parado no topo e mostra o mesmo banner por tras
  // do cabecalho da fileira (dinArteColecao).
  if(!m6_ativo()&&!focoHero&&lay!=HOME_LAYOUT_DINAMICA&&foco.fileira>=0&&foco.fileira<nFileiras&&fileiras[foco.fileira].tipo==FILEIRA_CATALOGOS) {
    const float andou = heroEspecialAlpha[foco.fileira], aArteCheia = aArte;
    const int duas = andou < 1.0f && heroEspecialAnt[foco.fileira] != heroEspecialCol[foco.fileira];
    GLuint tSai = 0; float aspSai = 0.0f;
    int pintou = 0;
    for (int vez = duas ? 0 : 1; vez < 2; vez++) {
    const ColFolder *folder=col_folder(fileiras[foco.fileira].folders[vez ? heroEspecialCol[foco.fileira] : heroEspecialAnt[foco.fileira]]);
    // Texto: o antigo sai em 80 ms e o novo entra depois. Arte: a antiga fica
    // inteira por baixo ate a nova fechar.
    const float ms = andou * NV_HERO_FADE_MS;
    const float fade = !vez ? 1.0f - anim_clamp(ms / 80.0f, 0.0f, 1.0f)
                     : duas ? anim_suave(anim_clamp((ms - 80.0f) / (NV_HERO_FADE_MS - 80.0f), 0.0f, 1.0f)) : anim_suave(andou);
    aArte = aArteCheia * (vez ? anim_suave(andou) : 1.0f);
    if(folder) {
      pintou = 1;
      int details=ajustes_hero_pasta_detalhes();
      if(folder->editorial) {
        /* Art is authored for this rectangle, not cropped as a movie backdrop.
           The neutral canvas continues below it; no art behind the shelves. */
        float x=homeConteudoX(),a=(1-saida)*heroVisivelToque()*fade*copiaHeroAlfa();
        float ha=(1-saida)*heroVisivelToque()*(vez ? anim_suave(andou) : 1.0f)*copiaHeroAlfa();
        GLuint art=tex_obter_hero(folder->hero);
        GfxRect header=heroArtworkOverlayRect(heroEditorialRect(folder->editorial,
                      folder->editorial==2 ? tex_aspecto(folder->hero) : 0.0f), r);
        if(art && header.w>0 && header.h>0)
          gfx_rect(header,art,folder->editorial==2?GFX_EDITORIAL:GFX_TEXTO,0,0,0,0,1,1,1,ha);
        heroArteRect=header;
        int director=!strcasecmp(folder->group,"Directors");
        const char *section=director?"DIRETORES":!strcmp(folder->group,"Streaming")?"STREAMING":!strcmp(folder->group,"Themes")?"TEMAS":!strcmp(folder->group,"Genres")?"GÊNEROS":"COLEÇÕES";
        if(details) txt_desenhar_alpha(txt_linha(TXT_HERO_META,section,190,193,200,255),x,122,a);
        txt_bloco(TXT_TITULO1,folder->title,244,243,247,x,183,homeTextoLargura(860),72,a,2);
        if(details) {
          char caption[160];
          snprintf(caption,sizeof caption,"%s  ·  %d %s",i18n(director?"Filmografia":"Seleção de cinema e séries"),folder->nSources,i18n(folder->nSources==1?"lista":"listas"));
          txt_desenhar_alpha(txt_linha_corta(TXT_HERO_META,caption,190,193,200,255,homeTextoLargura(860)),x,358,a);
          txt_desenhar_alpha(txt_linha(TXT_HERO_META,"OK para explorar",224,225,230,255),x,406,a);
        }
        continue;
      }
      int ehDiretor=!strcasecmp(folder->group,"Directors");
      // A colecao ja traz o banner certo: e um fundo neutro, sem lettering,
      // feito para receber o conteudo por cima. O retrato do diretor entra como
      // uma segunda camada dissolvida no lado direito — nunca como um card e
      // nunca como o backdrop de um filme conhecido.
      // A ORDEM DO WEB: heroBackdropUrl > coverImageUrl > backdropImageUrl da
      // colecao (col_banner). Antes a pasta sem hero proprio pegava o fundo do
      // grupo antes da capa, e a sem nada ficava vazia.
      const char *art=col_banner(folder);
      GLuint t=0;
      if (ehDiretor) {
        // Pessoa: o fundo e o backdrop do titulo mais conhecido; sem ele, um
        // fundo escuro liso. Nunca o retrato (nem o do pacote) ampliado.
        diretor_pedir(folder->title);
        art=diretor_hero(folder->title);
        if (!art[0]) gfx_cor(r,0,GFX_TOK_RGB(NV_C_HOME21_C_09090D),aArte);
      }
      if (!t && art[0]) t=tex_obter_hero(art);
      if (art[0]) corviva_definir(art, CORVIVA_HOME);
      // Como no destaque de titulo: a troca espera a arte nova, ate o mesmo teto.
      { static Uint32 desde; static char quem[96];
        if (vez && strcmp(quem, folder->title)) { snprintf(quem, sizeof quem, "%s", folder->title); desde = agora; }
        if (vez && duas && !t && art[0] && !tex_falhou(art) && agora - desde < NV_HERO_ESPERA_MS)
          heroEspecialAlpha[foco.fileira] = 0.004f; }
      if (!vez && modoHero != GFX_VITRINE && t) { tSai = t; aspSai = tex_aspecto(art); t = 0; }
      if (vez && tSai && t && gfx_hero_camadas(r, modoHero, t, tex_aspecto(art), aArte, tSai, aspSai, aArteCheia)) t = tSai = 0;
      if (vez && tSai) {
        gfx_tex_aspect_atual = aspSai;
        gfx_rect(r, tSai, modoHero, 0, 0, 0, 0, 0, 0, 0, aArteCheia);
        gfx_tex_aspect_atual = 0;
        tSai = 0;
      }
      if(t){gfx_tex_aspect_atual=tex_aspecto(art);
        if(modoHero==GFX_VITRINE)   // Padrao: tela cheia, dissolvida na base
          gfx_rect(r,t,modoHero,vitVeu,vitAncora,vitDissolve,vitRaio,vitVeuIni,0,0,aArte);
        else gfx_rect(r,t,modoHero,0,0,0,0,0,0,0,aArte);
        gfx_tex_aspect_atual=0;}
      heroArteRect=r;
      colecaoHeroTexto(folder,(1-saida)*heroVisivelToque()*fade*copiaHeroAlfa(),ehDiretor,details);
    }
    }
    if (pintou) return;
    aArte = aArteCheia;
  }

  // TROCA SO COM A ARTE NOVA JA DECODIFICADA.
  //
  // O pedido e feito aqui, no desenho, porque e aqui que se sabe qual arquivo a
  // arte e (o caminho sai do catalogo, com a pasta como reserva). Enquanto o
  // cache nao devolve textura, heroAtual nao muda e a tela segue com a arte que
  // ja estava — que e exatamente o que o dono pediu ao andar depressa.
  // Com um deslize em curso a troca seguinte espera ele assentar: comecar
  // outro no meio faria o titulo que esta entrando saltar de volta ao lugar.
  // A seta segurada nao acumula: vale o ultimo desejo.
  // O logo do desejado entra na fila JUNTO com a arte (ver heroPedirLogo).
  // M6 (hero fixo): o foco desceu para as fileiras com uma virada do destaque
  // (carrossel ou seta, heroDirDesejado != 0) ainda pendente. No See all e nas
  // pastas nada substitui o desejo, e ele trocaria o hero sozinho depois da
  // saida; so o que segue um cartao (direcao 0) vale.
  if (m6_ativo() && !focoHero && heroDirDesejado != 0) { heroDesejado = -1; heroDirDesejado = 0; }
  if (heroDesejado >= 0 && heroDesejado != heroAtual)
    heroPedirLogo(cat_item_exato(heroDesejado), lay, cheio);
  // O proximo do carrossel, nos ultimos NV_HERO_PRE_MS (ver heroPreItem).
  if (heroPreItem >= 0 && heroPreItem != heroAtual && heroDesejado < 0) {
    const char *arteP = arte_por_identidade(heroPreItem, 2);
    if (arteP) (void)tex_obter_hero(arteP);
    heroPedirLogo(cat_item_exato(heroPreItem), lay, cheio);
    if (heroPreLogado != heroPreItem) {
      heroPreLogado = heroPreItem;
      printf("[hero] pre-busca do proximo hash=%08lx (%d ms antes da troca)\n",
             tex_hash_public(arteP), NV_HERO_PRE_MS);
      fflush(stdout);
    }
  }
  // Voltar ao anterior durante a fusao troca as pontas sem reiniciar o tempo.
  if (heroModernoFixo(lay) && heroSai>0 && heroDesejado>=0 && heroDesejado==heroAnterior && heroAnterior!=heroAtual) {
    heroAnterior=heroAtual; heroAtual=heroDesejado; heroDesejado=-1;
    heroSai=heroEntra; heroEntra=1.0f-heroSai; heroDirDesejado=0;
  }
  if (heroDesejado >= 0 && heroDesejado != heroAtual && heroDesliza >= (luzB(lay) ? NV_HERO_LUZ_LIVRE : 1.0f) &&
      heroSai <= (heroModernoFixo(lay) ? 0.0f : 0.2f)) {   // no meio da fusao a proxima espera: cortar ali seria um pulo
    const char *arteD = arte_por_identidade(heroDesejado, 2);
    // Ausencia de arte tambem e um estado pronto: o placeholder pertence ao
    // item e pode entrar sem apagar o hero anterior primeiro.
    int artePronta = !arteD || tex_obter_hero(arteD);
    // A pre-busca valeu? Uma linha por troca que foi pre-buscada.
    if (heroPreLogado == heroDesejado && (artePronta ||
        SDL_GetTicks() - heroDesejadoEm >= NV_HERO_ESPERA_MS)) {
      const CatItem *cD = cat_item_exato(heroDesejado);
      const char *uL = cD ? artehero_logo_sessao(cD) : NULL;
      printf("[hero] pre-busca %s hash=%08lx logo=%s\n",
             artePronta ? "acertou" : "nao chegou a tempo", tex_hash_public(arteD),
             !uL ? "sem" : tex_obter_logo_larg_qualquer(uL, heroLogoMaxW(lay, cheio)) ? "pronto" : "a caminho");
      fflush(stdout);
      heroPreLogado = -1;
    }
    // ...OU A ESPERA ESTOUROU. Ver NV_HERO_ESPERA_MS em layout.h: passar do
    // prazo troca mesmo sem textura, e o heroi mostra o marcador do titulo
    // novo em vez da arte do anterior. O pedido acima ja enfileirou o decode,
    // entao a arte entra sozinha assim que chegar.
    if (!artePronta && (!heroModernoFixo(lay) || tex_falhou(arteD)) &&
        SDL_GetTicks() - heroDesejadoEm >= NV_HERO_ESPERA_MS) {
      artePronta = 1;
      heroEstourou = 1;
    }
    if (artePronta) {
      // A ESPERA REAL, medida e nao suposta. E o intervalo entre o foco parar
      // (heroDesejadoEm) e o heroi corresponder — que e exatamente o que o
      // relator do #21 descreve como "don't match for a moment". Sem este
      // numero, pre-buscar os vizinhos seria adivinhacao, e pre-busca custa
      // textura de 1920 (~8 MB) que pode despejar os posteres da tela.
      unsigned esperou = (unsigned)(SDL_GetTicks() - heroDesejadoEm);
      // AMOSTRA ABSURDA NAO ENTRA NA CONTA, e a primeira quase sempre e uma.
      //
      // `heroDesejadoEm` e marcado quando o heroi PASSA A SER desejado, e no
      // arranque isso acontece antes de existir gente apertando tecla. Medindo
      // na LG saiu "espera 122713 ms" na amostra 1 — dois minutos de app
      // PARADO — e a media foi de 125 ms reais para 40989. Um numero desses nao
      // e espera de arte, e ele afoga justamente o dado que a medicao existe
      // para produzir. O teto de descarte e generoso de proposito: uma espera
      // real de 10 s ja seria um defeito gritante e continua sendo contada.
      if (esperou > 10000u) {
        printf("[hero] amostra de %u ms descartada (app parado, nao espera)\n",
               esperou);
        fflush(stdout);
      } else {
        heroEsperaN++;
        heroEsperaSoma += esperou;
        if (esperou > heroEsperaPior) heroEsperaPior = esperou;
        if (heroEstourou) heroEsperaEstouros++;
        printf("[hero] espera %u ms%s hash=%08lx | n=%d media=%u pior=%u estouros=%d\n",
               esperou, heroEstourou ? " (ESTOUROU, sem arte)" : "",
               tex_hash_public(arteD),
               heroEsperaN, (unsigned)(heroEsperaSoma / (unsigned)heroEsperaN),
               heroEsperaPior, heroEsperaEstouros);
      }
      fflush(stdout);
      // O NUMERO ACIMA NAO MEDE A DEMORA, MEDE O NOSSO PRAZO.
      //
      // A espera e interrompida em NV_HERO_ESPERA_MS (400), entao ela NUNCA
      // passa muito de 400 — o relator do #21 mandou "media=412 pior=426
      // estouros=5" em n=6, que lido de fora parece "410 ms de demora" e na
      // verdade quer dizer "estourou todas as vezes, e nao sei por quanto".
      // Com esse numero nao da para saber se a arte chega aos 450 ms ou aos 4 s,
      // e as duas pedem conserto diferente.
      //
      // Por isso o item que estourou continua sendo cronometrado DEPOIS da
      // troca, ate a textura existir de verdade (ver heroTardeItem abaixo).
      if (heroEstourou) { heroTardeItem = heroDesejado; heroTardeEm = heroDesejadoEm; }
      // DESLIZA so com a arte nova JA pronta (ou sem arte nenhuma, o marcador):
      // estourado o prazo, o lado que entra seria vazio passando pela tela, e
      // ai vale o esvanecimento de sempre. Efeitos minimos (GPU fraca) tambem
      // esvanecem: o deslize pinta duas artes de tela por quadro durante a
      // troca. Animacoes reduzidas: funde no lugar.
      int desliza = !heroModernoFixo(lay) && heroDirDesejado != 0 && !heroEstourou && !motionReduzido &&
                    ajustes_hero_deslizar() && !gfx_efeitos_minimos();
      // Luz B funde sempre; a direcao so diz para que lado as artes derivam.
      if (luzB(lay)) {
        desliza = !heroEstourou && !motionReduzido && arteD;
        if (!ajustes_hero_deslizar()) heroDirDesejado = 0;
      }
      heroEstourou = 0;
      heroAnterior = heroAtual;
      heroAtual = heroDesejado;
      heroDesejado = -1;
      if (desliza) {
        heroSai = 0.0f;
        heroEntra = 1.0f;
        heroDesliza = 0.0f;
        heroDeslizaDir = heroDinamicoRtl() ? -heroDirDesejado : heroDirDesejado;
      } else {
        heroDesliza = 1.0f;
        heroSai = !arteD ? 0.0f : 1.0f;
        heroEntra = !arteD ? 1.0f : 0.0f;
      }
      heroDirDesejado = 0;
      heroTrocaEm = SDL_GetTicks() + NV_HERO_INTERVALO_MS;
    }
  }

  int indiceAtual = heroAtual, indiceAnterior = heroAnterior;
#ifdef NV_TOUCH_UI
  if (toqueHero.estado) {
    indiceAnterior = toqueHero.origem;
    indiceAtual = toqueHero.alvo >= 0 ? toqueHero.alvo : toqueHero.origem;
  }
#endif
  const CatItem *ci = cat_item_exato(indiceAtual);
  const char *arteA = arte_por_identidade(indiceAtual, 2);
  // COR VIVA: o titulo do destaque e quem manda na cor da home. heroAtual so
  // troca quando a arte nova ja decodificou (acima), entao a cor chega junto
  // com a arte, e corviva ainda espera 150 ms parado antes de mudar.
  if (arteA) corviva_definir(arteA, CORVIVA_HOME);
  const CatItem *cAnt = cat_item_exato(indiceAnterior);
  const char *arteB = arte_por_identidade(indiceAnterior, 2);
  // Teto de 1920: o hero ocupa a tela e a 960 saia esticado ao dobro.
  // O ANTERIOR so e pedido ENQUANTO a mistura acontece. Estava sendo pedido em
  // TODO quadro, mesmo com a troca ja terminada, quando ele nao e desenhado: se o
  // cache ja o tinha despejado, o pedido o trazia de volta — uma textura de
  // 1920 (~8 MB) re-decodificada para NAO ser desenhada, empurrando os posteres
  // visiveis para fora do orcamento.
  // No deslize o anterior tambem e desenhado (sai pelo lado), e so enquanto
  // ele dura: parado, nada a mais.
  const int luzTroca = luzB(lay) && heroDesliza < 1.0f;
  int deslizando = heroDesliza < 1.0f && !luzTroca;
  float pDesl = deslizando ? anim_saida(heroDesliza) : 1.0f;
  // Em fracao da largura da arte. As duas bordas andam JUNTAS: o que sai
  // termina onde o que entra comeca, sem vao nem sobreposicao.
  float dAnt = deslizando ? -(float)heroDeslizaDir * pDesl : 0.0f;
  float dAtu = deslizando ? (float)heroDeslizaDir * (1.0f - pDesl) : 0.0f;
#ifdef NV_TOUCH_UI
  if (toqueHero.estado) {
    deslizando = 1;
    toqueHeroDeslocamentos(r.w, &dAnt, &dAtu);
  }
#endif
  GLuint tAnt = ((heroSai > 0.0f || deslizando || luzTroca) && arteB) ? tex_obter_hero(arteB) : 0;
  // Pedir a nova JA, durante o esvanecimento: e este pedido que enfileira o
  // decode, e e por isso que o vazio dura o tempo do carregamento e nao mais.
  GLuint tAtu = arteA ? tex_obter_hero(arteA) : 0;
  // A ARTE ATRASADA CHEGOU — e so agora da para dizer quanto ela demorou.
  if (heroTardeItem >= 0) {
    if (heroTardeItem != heroAtual) {
      // O foco andou de novo antes de a arte chegar. Cronometrar ate aqui
      // mediria a paciencia de quem esta com o controle, nao o decode.
      heroTardeItem = -1;
    } else if (tAtu) {
      printf("[hero] arte atrasada chegou em %u ms (prazo e %d) hash=%08lx\n",
             (unsigned)(SDL_GetTicks() - heroTardeEm), NV_HERO_ESPERA_MS,
             tex_hash_public(arteA));
      fflush(stdout);
      heroTardeItem = -1;
    }
  }
  // TRAILER TOCANDO ATRAS DO CANVAS no lugar da arte: furo no retangulo do
  // hero e a arte se apaga por cima dele (heroTrailerFade); as rampas do hero
  // voltam por cima do video (#290, ver o fim do bloco). So no hero de titulo (colecao e social nao chegam aqui com
  // trailer: ver home_trailer_passo).
  float aTrailer = (heroTrailerFade > 0.005f && heroTrailerItem == heroAtual &&
                    !heroTrailerNoCartao) ? heroTrailerFade : 0.0f;
  const int veuMod=heroModernoFixo(lay);
  if (veuMod) { r=heroArtworkRect(lay,1); modoHero=GFX_ARTE_M6; }
  GfxRect furo = r;
  if (furo.y + furo.h > NV_TELA_H) furo.h = NV_TELA_H - furo.y;
  if (furo.y < 0.0f) { furo.h += furo.y; furo.y = 0.0f; }
  // Video pleno: o furo antes e a arte nao sai. No meio do fade a arte sai
  // inteira e o furo parcial vem depois dela (gfx_furo_alfa).
  if (aTrailer >= 0.995f) {
    m6FundoDescarregar(agora);
    gfx_furo(furo);
    aArte *= (1.0f - aTrailer);
  }
  int heroM6Unico = 0, heroLuzUnico = 0, veuPronto = 0, veuFeito = 0;
  if (luzB(lay) && !luzTroca) homeluz_alvo(arteA, agora);
  // LUZ B: a arte NAO sobe com a pagina. Subindo, a borda de baixo dela aparecia cortada
  // por cima do fundo e o veu apagava antes (dono, 25/12/2026: "mudar de fileira").
  const GfxRect rLuz = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  if (luzB(lay)) r=rLuz;
  // FAIXA E TELA CHEIA NA MESMA TROCA: a faixa opaca embaixo e a tela cheia por
  // cima com o alfa da troca. Fora dela e uma camada so, como sempre. Com o
  // trailer no ar o furo e do retangulo final, e nao ha mistura.
  const GfxRect rFinal = r;
  const GfxModo modoFinal = modoHero;
  const float aArteFinal = aArte;
  int enquadres = 1;
  if (!veuMod && !m6_ativo() && lay == HOME_LAYOUT_MODERNA && aTrailer <= 0.0f &&
      heroCheioT > 0.0f && heroCheioT < 1.0f) enquadres = 2;
  for (int enq = 0; enq < enquadres; enq++) {
  if (enquadres == 2) {
    // As duas camadas andam no mesmo retangulo: com cada uma no seu, o rosto da
    // arte aparecia em dois lugares. No reduzido nada anda: funde no lugar.
    if (motionReduzido) r = heroArtworkRect(lay, enq);
    else {
      GfxRect ra = heroArtworkRect(lay, 0), rb = heroArtworkRect(lay, 1);
      float e = anim_suave(heroCheioT);
      r = (GfxRect){ anim_mistura(ra.x, rb.x, e), anim_mistura(ra.y, rb.y, e),
                     anim_mistura(ra.w, rb.w, e), anim_mistura(ra.h, rb.h, e) };
    }
    modoHero = enq ? GFX_HERO_CHEIO : GFX_HERO;
    aArte = enq ? aArteFinal * anim_suave(heroCheioT) : aArteFinal;
  }
  int empurrou = 0, noDedo = 0;
#ifdef NV_TOUCH_UI
  noDedo = toqueHero.estado != 0;   // o arrasto pode nao ter arte do outro lado
#endif
  if (deslizando && !noDedo && modoHero == GFX_VITRINE && tAnt && tAtu && vitRaio <= 0.0f && aArte >= 0.999f) {
    float aspA = 0.0f, aspB = 0.0f;
    if (heroArtePlana(ci, arteA, &aspA) && heroArtePlana(cAnt, arteB, &aspB))
      empurrou = gfx_vitrine_desliza(r, tAtu, aspA, dAtu, tAnt, aspB, dAnt, vitVeu, vitAncora, vitDissolve, vitVeuIni);
  }
  if (empurrou) {
  } else if (deslizando) {
    m6FundoDescarregar(agora);
    // O que sai do retangulo da arte nao pinta: o shader corta a arte de tela,
    // e o recorte aqui corta o poster e o marcador, que andam o rect inteiro.
    float y0 = r.y < 0.0f ? 0.0f : r.y;
    float y1 = r.y + r.h > NV_TELA_H ? NV_TELA_H : r.y + r.h;
    GfxRect rAnt = r, rAtu = r;
    rAnt.x += dAnt * r.w;
    rAtu.x += dAtu * r.w;
    // RECORTE POR LADO. A arte que sai so existe em [r.x + dAnt*w, r.x + w +
    // dAnt*w] e a que entra em [r.x + dAtu*w, ...]: fora disso o shader ja
    // devolvia alfa 0 (`dentro`), mas cada fragmento era executado e
    // misturado — duas telas cheias por quadro durante o deslize, numa GPU
    // presa em preenchimento. Com a tesoura em cada lado, a soma dos dois e
    // UMA tela, e o pixel e o mesmo (o que a tesoura tira era transparente).
    { float ax0 = r.x + (dAnt < 0.0f ? 0.0f : dAnt) * r.w;
      float ax1 = r.x + (1.0f + (dAnt > 0.0f ? 0.0f : dAnt)) * r.w;
      float bx0 = r.x + (dAtu < 0.0f ? 0.0f : dAtu) * r.w;
      float bx1 = r.x + (1.0f + (dAtu > 0.0f ? 0.0f : dAtu)) * r.w;
      if (ax1 > ax0) {
        gfx_recorte(ax0, y0, ax1 - ax0, y1 - y0);
        if (tAnt) (void)desenhaArteHero(r, modoHero, cAnt, arteB, aArte, dAnt);
        else if (!arteB
#ifdef NV_TOUCH_UI
                 || toqueHero.estado
#endif
                 ) desenhaPlaceholderHero(rAnt, cAnt, aArte, arteB != NULL && arteB[0] != 0);
      }
      if (bx1 > bx0
#ifdef NV_TOUCH_UI
          && !(toqueHero.estado && toqueHero.alvo < 0)
#endif
          ) {
        gfx_recorte(bx0, y0, bx1 - bx0, y1 - y0);
        if (tAtu) (void)desenhaArteHero(r, modoHero, ci, arteA, aArte, dAtu);
        else desenhaPlaceholderHero(rAtu, ci, aArte, arteA != NULL && arteA[0] != 0);
      } }
    gfx_sem_recorte();
  } else {
  if (m6_ativo() && modoHero == GFX_ARTE_M6 && gfx_opt_a3_ativo() &&
      aTrailer <= 0.0f && aArte >= 0.999f && gfx_opacidade_grupo >= 0.999f &&
      heroSai <= 0.0f && heroEntra >= 0.999f && tAtu != 0) {
    int ehPoster = 0;
    const char *arte = (arteA && arteA[0]) ? arteA
                     : ci ? arteDoItem(ci, &ehPoster) : NULL;
    GLuint texUso = (arte && arte[0]) ? tAtu : 0;
    if (texUso && home_proximo_desfocar(ci, arte))
      texUso = gfx_desfocado(texUso, arte);
    if (texUso) {
      const int cobreTela = r.x <= 0.0f && r.y <= 0.0f &&
                            r.x + r.w >= NV_TELA_W && r.y + r.h >= NV_TELA_H;
      if (!cobreTela) m6FundoDescarregar(agora);
      heroM6Unico = gfx_hero_m6(r, texUso, tex_aspecto(arte), NV_C_BG_NEUTRAL);
      if (heroM6Unico && cobreTela) m6FundoPendente = 0;
    }
  }
  // Mesmo veu sobre a fusao e sobre a arte parada, inclusive ao inverter a rolagem.
  if (luzTroca && tAtu) {
    const float k = anim_suave(anim_clamp(heroDesliza / NV_HERO_LUZ_LIVRE, 0.0f, 1.0f));
    homeluz_alvo_em(arteA, agora, k);
    const int limpa = !(ci && home_proximo_desfocar(ci, arteA)) && !(cAnt && home_proximo_desfocar(cAnt, arteB));
    if (limpa && aTrailer<=0 && aArte>=.999f && tAnt)
      heroLuzUnico=gfx_hero_duo(rLuz,tAtu,tex_aspecto(arteA),tAnt,tex_aspecto(arteB),
                                k,anim_saida(heroDesliza),(float)heroDeslizaDir);
    if (!heroLuzUnico) {
      m6FundoDescarregar(agora);
      if (tAnt && k < 1.0f) (void)desenhaArteHero(rLuz, modoHero, cAnt, arteB, aArte, 0.0f);
      (void)desenhaArteHero(rLuz, modoHero, ci, arteA, (tAnt ? k : 1.0f) * aArte, 0.0f);
    }
    heroLuzUnico=1;
  }
  // ARTE E VEU NUMA PASSADA OPACA. Eram duas telas cheias, e o veu contado ponto a ponto
  // era a mais cara das duas (veuDinAssar). Fusao, trailer e entrada seguem em camadas.
  if (luzB(lay)) {
    const float t = veuTemperatura();   // as mesmas contas de veuHero
    veuPronto = gfx_veu_din(veuFileira.p, anim_clamp((t - .025f) * 5.0f, 0.0f, 1.0f),
                            anim_clamp((-t - .025f) * 5.0f, 0.0f, 1.0f));
    float asp = 0.0f;
    if (veuPronto && !heroLuzUnico && modoHero == GFX_ARTE_M6 && tAtu && aTrailer <= 0.0f && aArte >= 0.999f &&
        heroSai <= 0.0f && heroEntra >= 0.999f && heroArtePlana(ci, arteA, &asp))
      heroLuzUnico = veuFeito = gfx_hero_veu_din(rLuz, tAtu, asp);
  }
  if (!heroM6Unico && !heroLuzUnico) {
  m6FundoDescarregar(agora);
  // CROSSFADE NUMA PASSADA: a arte que sai e a que entra compostas no
  // fragmento sobre a luz (gfx_hero_camadas) — eram tres telas cheias por
  // quadro, duas misturadas, e a C9 caia a 42 ms em toda troca de destaque.
  // Cai no caminho de sempre quando uma das artes e poster ou o modo nao e
  // o do destaque.
  int camadas = 0;
  // E OPACA: por cima do outro enquadramento ela apagaria a faixa e a troca
  // cairia no preto. Ali valem as duas artes misturadas por alfa.
  if (enq == 0 && tAnt && tAtu && heroSai > 0.004f && heroEntra > 0.0f && aArte > 0.004f) {
    float aspA = 0.0f, aspB = 0.0f;
    if (heroArtePlana(ci, arteA, &aspA) && heroArtePlana(cAnt, arteB, &aspB))
      camadas = modoHero == GFX_VITRINE
        ? gfx_vitrine_duas(r, tAtu, aspA, anim_suave(heroEntra) * aArte, tAnt, aspB, heroSaiAlfa() * aArte,
                           vitVeu, vitAncora, vitDissolve, vitRaio, vitVeuIni)
        : gfx_hero_camadas(r, modoHero, tAtu, aspA, anim_suave(heroEntra) * aArte,
                           tAnt, aspB, heroSaiAlfa() * aArte);
  }
  if (camadas) {
  } else if (tAnt) {
    // Esvanecimento com aceleracao e desaceleracao: o medido fica ~25% do
    // percurso quase parado no comeco, entao rampa reta le como corte na saida.
    (void)desenhaArteHero(r, modoHero, cAnt, arteB,
                          (veuMod ? 1.0f : heroSaiAlfa()) * aArte, 0.0f);
  } else if (heroSai > 0.0f) {
    desenhaPlaceholderHero(r, cAnt, heroSaiAlfa() * aArte, 0);
  }
  if (camadas) {
  } else if (tAtu && heroEntra > 0.0f) {
    (void)desenhaArteHero(r, modoHero, ci, arteA,
                          anim_suave(heroEntra) * aArte, 0.0f);
  } else if (!tAtu && aTrailer <= 0.0f) {
    // ESPERANDO quando ha caminho de arte e ela ainda nao decodificou; ausente
    // quando o titulo nao tem arte nenhuma para pedir.
    desenhaPlaceholderHero(r, ci,
                           aArte * (heroEntra > 0.0f ? 1.0f : heroEntra),
                           arteA != NULL && arteA[0] != 0);
  }
  }
  }
  }
  r = rFinal; modoHero = modoFinal; aArte = aArteFinal;
  // RAMPAS SOBRE O TRAILER (#290, dono 06/10: "vamos colocar o gradiente
  // mesmo, vamos fazer ficar bonito"). Sem elas o video era um retangulo de
  // borda dura ao lado do painel do texto. Aqui so as RAMPAS do proprio hero
  // (uPar.x > 0.5: a esquerda, 45% da largura, e o pe, 18% da altura), as
  // mesmas que dissolvem a arte parada — trailer e arte ficam com o mesmo
  // enquadramento, e o miolo do video fica limpo (o veu de 20/09 que o dono
  // tirou escurecia o trailer; este nao toca no miolo). Um quad, sem textura.
  // Alfa = heroTrailerFade: entra enquanto a arte sai, entao a soma das duas
  // rampas fica constante no crossfade. Desenhado DEPOIS do furo, com alfa:
  // no .tpk/LG/Android o plano de video aparece com 1 - alfa sob a rampa.
  if (aTrailer > 0.0f && aTrailer < 0.995f) gfx_furo_alfa(furo, aTrailer);
  if (aTrailer > 0.0f && (modoHero == GFX_HERO || (!veuMod && modoHero == GFX_HERO_CHEIO)))
    gfx_rect(r, 0, modoHero, 0, 1.0f, 0, 0.0f, 0, 0, 0, aTrailer);
  gfx_tex_aspect_atual = 0.0f;
  // LUZ B: lateral, vertical e radial na paleta da arte, sobre a arte (e sobre
  // o trailer, como as rampas de #290), antes de qualquer texto.
  if (luzB(lay)) {
    const float a = fmaxf(aArte, aTrailer);
    if (!veuFeito && a > .002f && !(veuPronto && gfx_veu_din_desenhar(rLuz, a)))
      veuHero(rLuz, VEU_DIN, veuFileira.p, a);
  }
  else if (veuMod) veuHero(rLuz,VEU_MOD,veuFileira.p,1.0f);
  heroArteRect = m6_ativo() ? m6Camada(r) : r;
  if (m6_ativo()) {
    // Os veus valem tambem sobre o trailer (sao as rampas dele, #290).
    if (!heroM6Unico) {
      const float grupo = gfx_opacidade_grupo;
      if (m6_dinamica()) gfx_opacidade_grupo *= m6DinHeroAlfa();
      m6_hero_veus(r);
      gfx_opacidade_grupo = grupo;
    }
    float aT = aVis * (1.0f - saida) * heroVisivelToque() * (1.0f - trailercinema_t(&heroCinema));
    // y6BHN: "Movie · Drama · Romance · 2023 · 1 h 46" — genero e a meta do
    // catalogo numa linha so, com o separador " · " das pranchas.
    // Cada campo, o IMDb e a sinopse obedecem aos ajustes do destaque.
    char meta[sizeof ((CatItem *)0)->genero + 4 + 200], socHero[200] = "", contHero[128] = "";
    M6Hero h;
    m6HeroTextos(ci, &h, meta, sizeof meta);
    m6HeroLinhaContinue(ci, contHero, sizeof contHero);
    if (contHero[0]) h.linhaContinue = contHero;
    int temSocial = 0;
    for (int si = 0; si < nFileiras; si++) {
      if (fileiras[si].tipo == FILEIRA_SOCIAL) { temSocial = 1; break; }
    }
    if (!m6_dinamica() && !focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
        fileiras[foco.fileira].tipo == FILEIRA_SOCIAL) {
      m6_social_linha_hero(socHero, sizeof socHero);
      if (socHero[0]) h.linhaSocial = socHero;
    }
    if (!m6_dinamica() && !m6_padrao() && temSocial) h.semBotao = 1;
    if (sensefio_op) aT *= 1.0f - sensefio_op();
    h.focoBotao = focoHero; h.alfa = aT;
    // A coluna acompanha a arte na Dinamica. Nas demais a fileira em
    // foco sempre ocupa o mesmo cabecalho, mesmo durante a rolagem.
    h.base = m6BaseCopia(topoFileiras(), r.y, m6_dinamica());
    { const char *u = ci ? artehero_logo_sessao_larg(ci, 380.0f) : NULL;
      GLuint tl = u ? tex_obter_logo_larg(u, 380.0f) : 0;
      if (tl && tex_aspecto(u) > 0.0f) { h.logo = tl; h.logoAsp = tex_aspecto(u); h.logoEscuro = tex_marca_escura(u); } }
    int botoes = heroBotoesTV() && ci;
    float botoesY = h.base - BT_ACAO;
    if (botoes) {
      h.semBotao = 1;
      h.base = botoesY - NV_SP_ITEMS;
    }
    m6_hero_coluna(&h);
    if (botoes && aT > 0.004f)
      heroDesenharBotoes(ci, M6_X, botoesY, BT_ACAO, aT, aT > 0.25f);
    { int p = heroPosDe(heroIntencao());
      m6_pager(heroNLista(), p < 0 ? 0 : p, aT, m6_dinamica() ? 470.0f + r.y : 488.0f); }
    if (!telefoneui_ativo() && focoHero && ci) {
      itemFoco.indice = heroAtual;
      itemFoco.rect   = heroArteRect;
      itemFoco.arte   = arteDoItem(ci, NULL);
      itemFoco.titulo = ci->titulo;
      itemFoco.genero = ci->genero;
      itemFoco.meta   = ci->meta;
      publicarItemFoco();
    }
    return;
  }
#ifdef NV_TOUCH_UI
  heroTrailerAtualizaRect(r, saida);
#endif

  float aTexto = (1.0f - saida) * aVis * heroVisivelToque() * copiaHeroAlfa();
  // Herói dividido em foco: o painel da fileira já mostra logo/meta/sinopse;
  // fica só o fundo, para a ficha aparecer uma vez.
  if (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
      fileiras[foco.fileira].tipo == FILEIRA_HEROI_DIVIDIDO) aTexto = 0.0f;
  // MODO CINEMA: o bloco desce NV_CINEMA_DESCE enquanto apaga (o do detalhe) e
  // so o logo fica. `aCopy` e a opacidade do que SOME; o logo segue `aTexto`.
  float cin = trailercinema_t(&heroCinema);
  float aCopy = aTexto * (1.0f - cin);
  float descidaCopy = saida * NV_TELA_H * 0.06f + cin * NV_CINEMA_DESCE;
  if (aTexto <= 0.004f) return;

  // Logo, actions, then the real information and compact synopsis. Keep
  // each layout's bottom boundary; use the measured copy for the action Y.
  float empurra = scrollY < 0.0f ? -scrollY : 0.0f;
  float empurraMax = lay == HOME_LAYOUT_MODERNA ? empurraHero() : ANC(NV_HOME_HERO_EMPURRA);
  int retomada = destaqueRetomadaTV();
  if (retomada) {
    empurraMax = fmaxf(1.0f, recuoRetomadaTV());
    btnH = 56.0f;
    logoH = 150.0f;
    sinW = 560.0f;
  }
  float aBotao = anim_clamp(empurra / empurraMax, 0.0f, 1.0f);
  float base = heroBaseCopia(lay, r, empurra, descidaCopy);
  // Padrao e Dinamica ancoram o bloco na BASE DO PROPRIO DESTAQUE (e o botao
  // sempre existe, com o foco ou sem ele): o texto anda com a arte, e nao com
  // as fileiras como na Moderna.
  if (lay == HOME_LAYOUT_PADRAO) {
    aBotao = 1.0f;
  } else if (lay == HOME_LAYOUT_DINAMICA) {
    aBotao = aVis;
  }
  base += bordaPag.x;   // retorno de borda do Cima no destaque
  // Moderna: without the button the logo hugs the text (owner 03/10).
  float slotBtn = (lay == HOME_LAYOUT_MODERNA) ? aBotao : 1.0f;
  float x = homeConteudoX();
  float xAnterior = x + dAnt * r.w;
  float xAtual = x + dAtu * r.w;
#ifdef NV_TOUCH_UI
  if (homeRetratoTelefone()) {
    if (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
        fileiras[foco.fileira].tipo == FILEIRA_FICHA) {
      desenhaCopiaHero(ci, 1, (NV_TELA_W - 430) * .5f, base, lay, cheio,
                       logoH, sinW, sinLinhas, aTexto, aCopy, cin, btnH, btnGap, slotBtn);
      return;
    }
    // Em pe: o bloco centrado na area de conteudo, sem "Ver titulo" e sem pontos.
    float cx = (NV_TELA_W - ANC(nv_inset_d)) * 0.5f;
    if (deslizando && cAnt && (cAnt != ci || toqueHero.estado))
      desenhaCopiaRetrato(cAnt, 0, cx + dAnt * r.w, base, lay, cheio, aTexto, aCopy, cin);
    if (!(toqueHero.estado && toqueHero.alvo < 0))
      desenhaCopiaRetrato(ci, !toqueHero.estado, cx + dAtu * r.w, base, lay, cheio,
                          aTexto, aCopy, cin);
    if (toqueHero.estado || saida > 0.001f) memset(retAlvoOk, 0, sizeof retAlvoOk);
    if (toqueHero.estado) return;
    heroPublicarFoco(ci, aTexto);
    return;
  }
#endif
  // TROCA DESLIZADA: o bloco do titulo que sai anda junto com a arte dele, e o
  // do que entra vem colado atras, na mesma distancia (a largura da arte).
  if (deslizando && cAnt && (cAnt != ci
#ifdef NV_TOUCH_UI
                           || toqueHero.estado
#endif
                           ))
    desenhaCopiaHero(cAnt, 0, xAnterior, base, lay, cheio, logoH, sinW,
                     sinLinhas, aTexto, aCopy, cin, btnH, btnGap, slotBtn);
  // LUZ B: o texto que sai apaga primeiro, e o que entra assenta depois da arte virar.
  float aNovo = 1.0f, xNovo = 0.0f;
  if (luzTroca && cAnt && cAnt != ci) {
    const float dir = (float)heroDeslizaDir;
    const float s = anim_suave(anim_clamp(heroDesliza / 0.30f, 0.0f, 1.0f));
    const float t = anim_clamp((heroDesliza - 0.28f) / 0.72f, 0.0f, 1.0f);
    aNovo = anim_suave(anim_clamp(t / 0.60f, 0.0f, 1.0f));
    xNovo = dir * 36.0f * (1.0f - anim_saida(t));
    if (s < 0.996f)
      desenhaCopiaHero(cAnt, 0, x - dir * 28.0f * s, base, lay, cheio, logoH, sinW,
                       sinLinhas, aTexto * (1.0f - s), aCopy * (1.0f - s), cin, btnH, btnGap, slotBtn);
  }
  const float cede = sensefio_op ? 1.0f - sensefio_op() : 1.0f;   // o fio de luz ocupa o alto da tela
  const float txSai = (cAnt && cAnt != ci ? heroTextoSai() : 0.0f) * cede, txEntra = (cAnt != ci ? heroTextoEntra() : 1.0f) * cede;
  if (!deslizando && txSai > 0.004f)
    desenhaCopiaHero(cAnt, 0, x, base, lay, cheio, logoH, sinW, sinLinhas,
                     aTexto * txSai, aCopy * txSai, cin, btnH, btnGap, slotBtn);
  float actionY = 0;
#ifdef NV_TOUCH_UI
  if (!(toqueHero.estado && toqueHero.alvo < 0))
#endif
    actionY = desenhaCopiaHero(ci,
#ifdef NV_TOUCH_UI
                    toqueHero.estado ? 0 : 1,
#else
                    1,
#endif
                    xAtual + xNovo, base, lay, cheio, logoH, sinW,
                    sinLinhas, aTexto * aNovo * txEntra, aCopy * aNovo * txEntra, cin, btnH, btnGap, slotBtn);
  // Titulos com blocos de alturas diferentes: o botao anda ate o lugar novo, sem pulo.
  { static float de, para, agoraY;
    if (fabsf(actionY - para) > 0.5f) { de = agoraY; para = actionY; }
    agoraY = luzTroca ? de + (para - de) * anim_saida(heroDesliza) : para;
    actionY = agoraY; }
#ifdef NV_TOUCH_UI
  // During a drag/snap the copy moves but its stationary buttons cannot be
  // used. The original FINGERUP belongs to the gesture, never to a title.
  if (toqueHero.estado) return;
  // A horizontal swipe can retain the row-focus Y, where Moderna hides its
  // button. Opening the visible hero still needs that hero's current identity.
  heroPublicarFoco(ci, aTexto);
#endif

  // O BOTAO E A POSICAO, que so existem enquanto o destaque tem o foco.
  //
  // A opacidade vem da ROLAGEM, e nao de uma mola propria: `scrollY` ja e
  // negativo na medida exata do empurrao das fileiras, entao o botao aparece e
  // some EXATAMENTE junto com o movimento que o trouxe. Duas molas para o mesmo
  // gesto descasariam, e o olho le descasamento como defeito.
  { int n = heroNLista();
    if (aBotao > 0.004f && n > 0) {
      // OK ABRE A PAGINA DO TITULO — e o rotulo diz isso. "Reproduzir" seria a
      // promessa de comecar o filme, e quem aperta acaba numa pagina: o rotulo
      // tem de descrever o que a tecla FAZ, nao o que seria bonito escrever.
      char desktopRot[96];
      const char *rot = i18n("Ver título");
      if (layout_desktop_ativo() && ci && (strcmp(ci->tipo, "series") || ci->episodio > 0)) {
        const char *verb = i18n(ci->progresso > 0 ? "Continuar" : "Assistir");
        if (ci->temporada > 0 && ci->episodio > 0)
          snprintf(desktopRot, sizeof desktopRot, i18n("%s T%d:E%d"), verb, ci->temporada, ci->episodio);
        else snprintf(desktopRot, sizeof desktopRot, "%s", verb);
        rot = desktopRot;
      }
      // Em cinema o botao e o contador nao se desenham (o itemFoco la embaixo
      // segue valendo: a tecla que devolve a UI nao pode abrir o titulo errado).
      // Na Moderna ele apaga nos primeiros 60 % da rolagem: ate o fim, a pilula a
      // meio tom ficava por tras do titulo da fileira que sobe.
      float aBtn = (lay == HOME_LAYOUT_MODERNA && !retomada ? anim_clamp((aBotao - 0.4f) / 0.6f, 0.0f, 1.0f) : aBotao) *
                   (1.0f - cin) * heroVisivelToque();
      if (aBtn > 0.004f && heroBotoesTV() && ci) {
        float h = ANC(btnH);
        heroDesenharBotoes(ci, x, actionY, h, aBtn, saida <= 0.001f && cin <= 0.005f && aBtn > 0.25f);
        int p = heroPosDe(heroIntencao());
        if (focoHero || retomada)
          desenhaPontosHero(NV_TELA_W - homeConteudoX(), actionY + h * 0.5f, n, p < 0 ? 0 : p, aBtn);
      } else if (aBtn > 0.004f) {
        // Na Moderna a rolagem ja apaga o botao inteiro. Nos demais layouts
        // o foco troca o vidro pelo acetinado, como nas outras acoes da pagina.
        static char donoBotao;
        const int moderna = lay == HOME_LAYOUT_MODERNA && !retomada;
        const BtMola *mov = bt_mola(foco_vivo(&donoBotao, 0, moderna || focoHero));
        const float bf = moderna ? 1.0f : anim_clamp(mov->x, 0.0f, 1.0f);
        const float luz = anim_suave((bf - 0.30f) / 0.40f);
        const unsigned tintaFoco = movfoco_tinta(1, 1);
        const unsigned tinta = pn_mistura(retomada ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG, tintaFoco, luz);
        TxtLinha lb = txt_linha(TXT_DET_BOTAO, rot, 255, 255, 255, 255);
        float bh = (heroCompactoTelefone() || homeRetratoTelefone()) ? btnH : ANC(btnH);
        float bw = lb.w + 38.0f * 2;   // NV_DETW2_BTN_PADX, igual ao detalhe
        if (retomada) {
          lb = txt_linha(TXT_PAPEL_LABEL, rot, 255, 255, 255, 255);
          bw = fmaxf(269.0f, lb.w + 2 * NV_SP_BLOCKS);
        }
        float by = actionY;
        GfxRect bt = { x, by, bw, bh };
        heroBaseTexto = by + bh;
        // O botao pode ficar abaixo do alvo amplo do destaque. Seu proprio
        // retangulo mantem toque e Magic Remote corretos, sem cobrir a primeira fileira.
        alvoAcaoHero(bt, saida, cin, aBtn);
#ifdef NV_TOUCH_UI
        if (layout_desktop_ativo()) {
          retSoAbre = !ci || (!strcmp(ci->tipo, "series") && ci->episodio <= 0);
          retAlvo[RET_PLAY] = bt; retAlvoOk[RET_PLAY] = aBtn > .3f;
          for (int j = 0; j < 2; j++) {
            GfxRect disc = {bt.x + bt.w + 18 + j * (bh + 14), by, bh, bh};
            gfx_vidro_folha(disc, .5f, aBtn);
            TxtLinha icon = txt_linha(TXT_ILHA_NOME, j ? "…" : "+", 243, 242, 239, 255);
            txt_desenhar_alpha(icon, disc.x + (disc.w - icon.w) * .5f, disc.y + (disc.h - icon.h) * .5f, aBtn);
            int action = j ? RET_MAIS : RET_LISTA;
            retAlvo[action] = disc; retAlvoOk[action] = aBtn > .3f;
          }
        }
#endif

        // A Dinamica mantem a capsula com seta.
        if (luzB(lay)) {
          TxtLinha ll = txt_linha(TXT_LUZ_BTN, rot, 255, 255, 255, 255);
          const HeroRotulo linha = { 54.0f, ll.w, ll.h, ajustes_texto_brilho_k(ajustes_texto_brilho()) };
          const HeroPintura pintura = hero_pintura(luz, bf, linha.brilho, tinta, NV_C_GLASS_FG, tintaFoco, movfoco_acento());
          float lw = linha.x + ll.w + 11.0f + 28.0f + 51.0f;
          GfxRect cap = { x, by, lw > 254.0f ? lw : 254.0f, 64.0f };
          if (pintura.luz < 0.996f) gfx_cor(cap, 0.5f, 1.0f, 1.0f, 1.0f, (float)GFX_HEXBYTE_F(0x21) * aBtn * (1.0f - pintura.luz));
          movfoco_acetinado_rotulo(cap, mov->idade, pintura.luz, aBtn, &linha);
          txt_desenhar_tom(ll, cap.x + linha.x, cap.y + (cap.h - ll.h) * 0.5f, GFX_TOK_RGB(pintura.tinta), aBtn);
          float chx = cap.x + linha.x + ll.w + 11.0f;
          gfx_icone((GfxRect){ chx, cap.y + 18.0f, 28.0f, 28.0f }, "pl_chevron-right", GFX_TOK_RGB(pintura.seta), aBtn);
          if (bf > 0.004f) {
            int p = heroPosDe(heroIntencao());
            // A prancha pede y 1000, mas ali a fileira que espia (2.0.8) poe o
            // contador dela: os pontos ficam na altura do botao, como antes.
            desenhaPontosHero(NV_TELA_W - homeConteudoX(), cap.y + cap.h * 0.5f, n, p < 0 ? 0 : p, aBtn * bf);
          }
        } else {
        // O repouso continua usando a folha fosca em cache, mesmo sem vidro.
        if (luz < 0.996f) gfx_vidro_folha(bt, 0.5f, aBtn * (1.0f - luz));
        movfoco_acetinado(bt, mov->idade, luz, aBtn);
        txt_desenhar_tom(lb, x + (bw - lb.w) * 0.5f, by + (bh - lb.h) * 0.5f,
                         GFX_TOK_RGB(tinta), GFX_TOK_A(tinta) * aBtn);

        // Paginacao alinhada ao botao, na margem direita da Home.
        if (bf > 0.004f || retomada) {
          int p = heroPosDe(heroIntencao());
          desenhaPontosHero(homeRetratoTelefone() ? homeConteudoDireita() : NV_TELA_W - homeConteudoX(), by + bh * 0.5f,
                            n, p < 0 ? 0 : p, retomada ? aBtn : aBtn * bf);
        }
        }
      }

      // CONTINUIDADE DA ABERTURA: a pagina de titulo cresce a partir do
      // retangulo que o item ocupava. Com o foco no destaque esse retangulo e a
      // arte do proprio destaque, e sem isto o OK abriria o ULTIMO card que
      // recebeu foco — o titulo errado, com a animacao vindo de fora da tela.
      if (!telefoneui_ativo() && focoHero && ci) {
        itemFoco.indice = heroAtual;
        itemFoco.rect   = heroArteRect;
        itemFoco.arte   = arteDoItem(ci, NULL);
        itemFoco.titulo = ci->titulo;
        itemFoco.genero = ci->genero;
        itemFoco.meta   = ci->meta;
        publicarItemFoco();
      }
    } }
}

// Fundo CINZA, e so. Eu tinha posto aqui a arte do titulo em destaque
// desfocada, achando que era isso o "cinza do Apple TV" — mas o efeito era o
// oposto do pedido: a arte do hero subia e saia normalmente, e a copia
// desfocada dela continuava no fundo, dando a impressao de que a imagem nunca
// tinha subido. Fundo neutro nao compete com nada.
static void desenhaFundo(Uint32 agora) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  // So a Dinamica pinta fundo (o vidro fosco); Moderna e Padrao ficam com o
  // clear, como sempre.
  if (layoutHome() == HOME_LAYOUT_DINAMICA && !m6_dinamica()) { desenhaFundoDin(agora); return; }
  // CvhTB / M6 (efeitos-fundo.md §1, auditoria F01 item 17): base opaca $bg-neutral.
  // Cor chapada de tela cheia vira glClear em gfx_rect (nenhum fragmento a mais).
  gfx_cor(tela, 0.0f, ((NV_C_BG_NEUTRAL >> 24) & 255u) / 255.0f, ((NV_C_BG_NEUTRAL >> 16) & 255u) / 255.0f,
          ((NV_C_BG_NEUTRAL >> 8) & 255u) / 255.0f, 1.0f);
  if (m6_ativo() && m6_dinamica()) m6LuzDin(agora);
}

// PONTEIRO (#99). Poe o foco pelas MESMAS variaveis que as setas mexem em
// home_evento — fileira, coluna e a memoria de coluna da fileira —, com os
// mesmos efeitos colaterais de uma tecla (relogio do destaque, pergunta de
// sair desarmada). O OK do clique chega depois, pelo caminho de sempre.
static void ponteiroCard(int r, int c) {
  if (layout_desktop_ativo()) menu_fechar();
  if (r < 0 || r >= nFileiras || c < fileiraColMin(&fileiras[r]) || c >= foco.nColunas[r]) return;
#ifdef NV_TOUCH_UI
  if (!layout_desktop_ativo()) toqueHomeLimpar();
  if(layout_desktop_ativo() && ponteiro_mouse()) { toqueLivreY=1; toqueLivreX[r]=1; }
#endif
  focoHero = 0;
  foco.fileira = r; foco.coluna = c; foco.colunaLembrada[r] = c;
  heroUltTecla = SDL_GetTicks();
  sairPerguntadoEm = 0;
}
static void ponteiroHero(int a, int b) {
  (void)b;
  hb.foco = a;
  if (layout_desktop_ativo()) menu_fechar();
#ifdef NV_TOUCH_UI
  toqueHomeLimpar();
  if (layout_desktop_ativo() && ponteiro_mouse()) toqueLivreY=1;
#endif
  focoHero = 1;
  heroUltTecla = SDL_GetTicks();
  sairPerguntadoEm = 0;
}
#ifdef NV_TOUCH_UI
static int ponteiroSocialFileira;
static void ponteiroSocial(int coluna, int cartao) {
  ponteiroCard(ponteiroSocialFileira, coluna);
  amigosfil_focar(coluna, cartao);
}
#endif
// So a parte VISIVEL do card: acima do viewport das fileiras (o gfx_recorte
// de home_desenhar) o card esta cortado e por baixo mora o destaque.
static void desktopCardMenu(int r,int c);
static void alvoCard(float x, float y, float w, float h, int r, int c) {
  float topo = corteFileiras();
  // Todo cartao passa por aqui (pilha, pasta, "Ver tudo"): o focado e a ancora
  // do menu de estilo, ao lado dele.
  if (!focoHero && focus_indice(&foco, r, c)) {
    ancoraFoco = (GfxRect){ x, y, w, h };
    temAncoraFoco = 1;
  }
  if (y < topo) { h -= topo - y; y = topo; }
  if (homeRetratoTelefone() || layout_desktop_ativo()) {
    float dir = fminf(x + w, homeConteudoDireita());
    x = fmaxf(x, homeConteudoX()); w = dir - x;
    if (w <= 0.0f || h <= 0.0f) return;
  }
  ponteiro_alvo(x, y, w, h, ponteiroCard, NULL, r, c);
  if(layout_desktop_ativo()) ponteiro_alvo_segurar(desktopCardMenu);
}
static void desktopCardMenu(int r,int c) {
  ponteiroCard(r,c);
  abrirMenuCartaz();
#ifdef NV_DESKTOP_UI
  ctx_desktop_ancorar(ponteiro_x(),ponteiro_y());
#endif
}
static void desktopContinueRow(int r,int unused) {
  (void)unused;
  ponteiroCard(r,0);
  focoHero=0;
  // Continue Watching has no remote catalog: focus its first resumable title.
}
static struct {GfxRect rect;int row,col;} navigation[512];
static int navigationCount;
#undef ponteiro_alvo
static void navigationTarget(float x,float y,float w,float h,PonteiroFn fn,PonteiroFn activate,int r,int c){
  if((fn==ponteiroCard||fn==ponteiroHero)&&w>0&&h>0&&navigationCount<512){navigation[navigationCount].rect=(GfxRect){x,y,w,h};navigation[navigationCount].row=fn==ponteiroHero?-1:r;navigation[navigationCount++].col=c;}
  ponteiro_alvo(x,y,w,h,fn,activate,r,c);
}
#define ponteiro_alvo navigationTarget
static int navigationMove(SDL_Keycode key){
  if(key==SDLK_UP || key==SDLK_DOWN)return 0;
  if(key!=SDLK_UP&&key!=SDLK_DOWN&&key!=SDLK_LEFT&&key!=SDLK_RIGHT)return 0;
  GfxRect rects[512];int current=-1;
  for(int i=0;i<navigationCount;i++){rects[i]=navigation[i].rect;if(navigation[i].row==(focoHero?-1:foco.fileira)&&navigation[i].col==(focoHero?0:foco.coluna))current=i;}
  int next=focus_rect_nearest(rects,navigationCount,current,(key==SDLK_RIGHT)-(key==SDLK_LEFT),(key==SDLK_DOWN)-(key==SDLK_UP));
  if(next<0||next==current)return 0;
  if(navigation[next].row<0)ponteiroHero(0,0);else ponteiroCard(navigation[next].row,navigation[next].col);return 1;
}

static void desenhaRedonda(const CatItem *ci, GLuint t, const char *caminho,
                           GfxRect base, GfxRect disco, float f, const char *nome);

static void desenhaAtalhos(int r, float y) {
  float w = larguraFil(r), h = alturaFil(r);
  const int redonda = fileiras[r].estiloCol == FILEIRA_REDONDA;
  static int ultimo=-1;static Uint32 desde;
  // Estado do ramo de GIF (#29), SEPARADO do da sequencia de JPEG desde o #141:
  // o GIF passou a poder sair da CAPA, e a troca de fonte no mesmo cartaz
  // tambem zera a pergunta ao arquivo. Ver gifcolecao.h.
  static GcFoco gcFoco; static int gcIniciado;
  // Quadro da sequencia de JPEG que ja esta resolvido, para nao reconsultar
  // o cache nos ~4 quadros de tela que cabem entre dois passos de 67 ms.
  static int seqIndice=-1;static GLuint seqTex;
  static uint64_t sessaoColecao;
  uint64_t sessao = perfis_sessao_geracao();
  if (!gcIniciado || sessaoColecao != sessao) {
    gifcol_foco_iniciar(&gcFoco); gcIniciado = 1;
    sessaoColecao = sessao; ultimo = -1; desde = 0;
    seqIndice = -1; seqTex = 0;
    gif_parar();
  }
  for (int c = 0; c < fileiras[r].n; c++) {
    float x0 = fileiraTelaX(r, homeFileiraX(r, c), w);
    if (x0 + w < 0 || x0 > NV_TELA_W) continue;
    // O MESMO CRESCIMENTO DO FOCO das outras fileiras (escalaDe), a partir do
    // centro do cartao. Sem ele, com o anel desligado, a colecao em foco nao
    // mudava em nada.
    float f = animFoco[r][c], esc = 1.0f + escalaDe(FILEIRA_CATALOGOS) * f;
    float cw = w * esc, ch = h * esc, x = x0 - (cw - w) * 0.5f, cy = y - (ch - h) * 0.5f;
    float raio = raioDe(cw, ch);
    GfxRect card = {x, cy, cw, ch};
    alvoCard(x, cy, cw, ch, r, c);
    // Unified 2.1 focus: elevation on TV, accent ring only for Desktop keyboard.
    if (!redonda && f > 0.01f) {
      gfx_vidro_elevacao(card, f, 1.0f);
      if (layout_desktop_ativo() && !ponteiro_mouse()) foco_anel(card, raio, f, 1.0f);
    }
    if (!redonda) gfx_cor(card, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1);
    const ColFolder *folder=col_folder(fileiras[r].folders[c]);if(!folder)continue;
    const char *arte = col_capa(folder);
    if ((!arte || !arte[0]) && folder->logo[0]) arte = folder->logo;
    // POR CARTAZ, e nao estatico: diz se ESTE quadro esta desenhando o GIF, e a
    // resposta muda de cartaz para cartaz dentro do mesmo laco.
    int gifDesenhando = 0;
    GLuint tex = arte && arte[0] ? tex_obter_larg(arte, w) : 0;
    // GIF DA CONTA, quando nao ha sequencia de JPEG (#29).
    //
    // O importador converte `focusGifUrl` em 001.jpg…090.jpg com ffmpeg, e o
    // ramo de baixo toca isso. Mas 117 das 169 pastas do pacote saem com
    // frames==0 — o importador so gera a sequencia quando o perfil trazia a URL
    // NA HORA da importacao —, e pasta que vem da conta nunca tem sequencia
    // nenhuma. Para todas essas, a unica animacao possivel e o proprio GIF.
    //
    // A FONTE (#141): focusGifUrl, ou a propria CAPA quando os bytes que
    // chegaram dela sao GIF e a conta nao mandou focusGifUrl. E, quando nao
    // anima, UMA linha por cartaz dizendo por que (gifcol_registrar).
    //
    // So o Tizen anima: la gif.c decodifica o GIF num fio proprio e conta o
    // tempo. No webOS gif_pode_animar e 0 e o cartaz fica na capa parada,
    // como hoje — e o arquivo nem e pedido; so o motivo vai ao log. Ver gif.h.
    if(foco.fileira==r&&foco.coluna==c&&folder->frames<1) {
      int id=fileiras[r].folders[c];Uint32 now=SDL_GetTicks();
      unsigned char magCapa[4], mag[4];
      int temMagCapa=0, daCapa=0, temMag=0;
      GcMotivo motivo=GC_ANIMA;
      const char *fonte;
      char chave[200];
      // A magica da capa so interessa sem focusGif: e uma busca no cache.
      if(!folder->focusGif[0]&&arte&&arte[0]) temMagCapa=tex_magica(arte,magCapa);
      fonte=gifcol_fonte(folder->focusGif,arte,temMagCapa?magCapa:NULL,&daCapa);
      if(gifcol_focar(&gcFoco,id,fonte,now)) {
        // gif_parar SOLTA O FIO DE DECODE do cartaz anterior; e gif_textura
        // devolve 0 ate o primeiro quadro DESTE chegar (a textura e uma so, e
        // ainda tem o ultimo quadro do outro).
        gif_parar();
      }
      if(!fonte) motivo=gifcol_sem_fonte(arte,temMagCapa?magCapa:NULL);
      else if(NV_SEM_GIF||ajustes_animacoes_reduzidas()) motivo=GC_REDUZIDAS;
      else if(!gif_pode_animar()) motivo=GC_APARELHO;
      else {
        // O ARQUIVO E PEDIDO FORA DO ATRASO de 350 ms. Dentro dele, o download so
        // comecaria depois do atraso e o primeiro quadro chegaria tarde; pedir
        // cedo custa uma consulta ao cache, que devolve NULL enquanto nao chegou.
        const char *arq = tex_arquivo(fonte);
        if(!arq) {
          // Sem arquivo: ou ainda nao chegou, ou chegou e nao e GIF (no Tizen
          // so GIF vira arquivo), ou era GIF e a poda levou (tex_arquivo ja
          // pediu de novo, uma vez).
          temMag=tex_magica(fonte,mag);
          motivo=!temMag?GC_ARQ_AINDA:(gifcol_eh_gif(mag)?GC_SUMIU:GC_FORMATO);
        } else {
          // gif_animado LE O ARQUIVO INTEIRO. Uma vez por cartaz, e nao por quadro.
          if(gcFoco.anima<0) {
            gcFoco.anima=gif_animado(arq);
            gcFoco.motivoArq=gifcol_motivo_arquivo(arq,gcFoco.anima,gcFoco.magicaArq);
          }
          if(gcFoco.anima<=0) { motivo=gcFoco.motivoArq; memcpy(mag,gcFoco.magicaArq,4); temMag=1; }
          else if(now-gcFoco.desde>350) {
            // A CADA DESENHO, sem passo de 67 ms (1.4.7): o relogio e de gif.c,
            // que so sobe as linhas que mudaram quando o quadro do GIF vence. O
            // passo de 67 ms prendia o GIF a 15 fps, abaixo do ritmo do arquivo.
            GLuint motion=gif_textura(arq,480);
            if(motion){
              tex=motion;
              // A PROPORCAO DA CAPA NAO VALE AQUI. Abaixo o desenho usa
              // tex_aspecto(arte), que e a da capa; o GIF do CDN pode vir em
              // qualquer proporcao. Zero deixa o desenho usar a moldura.
              gifDesenhando=1;
            } else if(gif_recusou(arq)) motivo=GC_ORCAMENTO;
          }
        }
      }
      // OS PROVISORIOS ESPERAM O PRAZO: "ainda nao chegou" aos 200 ms e so um
      // download em andamento. Os definitivos saem na hora.
      if(motivo!=GC_ANIMA&&
         ((motivo!=GC_ARQ_AINDA&&motivo!=GC_CAPA_AINDA)||now-gcFoco.desde>GIFCOL_PRAZO_MS)) {
        snprintf(chave,sizeof chave,"%s|%s",folder->groupId,folder->id);
        gifcol_registrar(chave,folder->title,motivo,fonte?fonte:arte,fonte?daCapa:1,
                         temMag?mag:NULL);
      }
    }
    if(foco.fileira==r&&foco.coluna==c&&folder->frames>0 && !NV_SEM_GIF &&
       !ajustes_animacoes_reduzidas()) {
      int id=fileiras[r].folders[c];Uint32 now=SDL_GetTicks();
      if(ultimo!=id){ultimo=id;desde=now;seqIndice=-1;seqTex=0;}
      if(now-desde>350) {
        char frame[700];int index=(int)((now-desde-350)/67)%folder->frames+1;
        // SO QUANDO O QUADRO DA SEQUENCIA MUDA, e nao a 60 por segundo.
        //
        // Este bloco pedia TRES texturas ao cache em TODO quadro — a atual e
        // duas de pre-busca — enquanto o indice so avanca a cada 67 ms. Numa
        // TV a 60 fps sao 180 consultas por segundo aos mesmos tres arquivos,
        // cada uma pegando o mutex que os dois fios de decode tambem disputam,
        // e cada uma remarcando `ultimoQuadro` das tres entradas — o que
        // distorce o LRU a favor da sequencia e contra os cartazes visiveis.
        // O ramo do GIF logo acima ja andava no passo certo (`>=67`); este
        // ficou de fora.
        //
        // A textura resolvida fica guardada entre os passos, senao o cartaz
        // voltaria a capa parada nos quadros em que nao se consulta nada.
        if(index!=seqIndice){
          seqIndice=index;
          snprintf(frame,sizeof frame,"%s/%03d.jpg",folder->frameDir,index);
          // PASSAGEIRA, e nao tex_obter_larg: o quadro vale 67 ms, e pedido
          // como cartaz ele expulsava do cache, um por quadro, os posteres
          // das fileiras de cima (medido: 15 despejos/s com a tela parada).
          seqTex=tex_obter_passageira(frame,480);
          // UMA de pre-busca, nao duas: a segunda so existia para cobrir o
          // caso de a primeira nao ter chegado, e a 67 ms de passo ela chega.
          // Cada quadro da sequencia e 480x270 RGBA = 518 KB no cache; uma
          // pasta de 90 quadros sao 46 MB de um orcamento de 96.
          snprintf(frame,sizeof frame,"%s/%03d.jpg",folder->frameDir,index%folder->frames+1);
          tex_obter_passageira(frame,480);
        }
        if(seqTex)tex=seqTex;
      }
    }
    if (redonda) {
      desenhaRedonda(NULL, tex, gifDesenhando ? NULL : arte,
                     (GfxRect){x0, y, w, h}, card, f, folder->title);
      continue;
    }
    if (tex && tex != seqTex && !gifDesenhando && logoRecortado(arte)) {
      // Studios (C0fpc): o logo inteiro na placa clara, sem o corte do cover.
      if (!logoClaro(arte)) gfx_cor(card, raio, GFX_TOK_RGB(NV_C_GLASS_FG_88), GFX_TOK_A(NV_C_GLASS_FG_88));
      logoContido((GfxRect){ card.x + cw * 0.10f, card.y + ch * 0.155f, cw * 0.80f, ch * 0.69f }, tex, tex_aspecto(arte), 0, 1.0f);
      if (f > 0.01f) gfx_anel(card, raio, 1.0f, GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS), GFX_TOK_A(NV_C_GLASS_ROW_FOCUS) * f);
    } else if (tex) {
      gfx_tex_aspect_atual = gifDesenhando ? 0.0f : tex_aspecto(arte);
      // PASSA O FOCO, como a fileira de cartazes faz. Antes ia 0 fixo: o card
      // de COLECAO era o unico formato que nao clareava, nao ganhava o
      // especular e nao respondia ao foco de jeito nenhum — a queixa do dono
      // de que "tem cards que nao tem as animacoes de foco". A forma continua
      // diferente; a resposta ao foco, nao.
      if (gfx_home_estilo >= 2) {        gfx_cristal(card, tex, gfx_tex_aspect_atual, raio, f, 0, 0, 0.5f, 0, 1); }
      else
      gfx_rect(card, tex, GFX_CARD, f, 0, 0, raio, 0, 0, 0, 1);
      gfx_tex_aspect_atual = 0;
    }
    if (!folder->hideTitle && (!strcasecmp(folder->group, "Directors") || !arte || !arte[0])) {
      // Diretores (onLTC): a foto nao diz de quem e; o nome vai na base, em caixa
      // alta. Pasta sem capa e sem logo tambem se identifica pelo nome.
      static const float pos[2] = { 0.55f, 1.0f };
      static const unsigned cor[2] = { NV_C_FLOW00_VIGNETTE_OPEN, NV_C_FLOW00_TITLE_SCRIM };
      char alto[160];
      TxtLinha n;
      idioma_maiusc_em(ajustes_idioma(), alto, sizeof alto, folder->title);
      if (tex) gfx_degrade(card, raio * ch, 0, 2, pos, cor);
      n = txt_linha_corta(TXT_M6_CAP_FORTE, alto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w - 16.0f);
      txt_desenhar(n, x0 + (w - (float)n.w) * 0.5f, cy + ch - 22.0f - (float)n.h * 0.5f);
    }
    // A propria capa e a identidade do catalogo. O nome/logo vinha sendo
    // desenhado novamente por cima dela e criava exatamente a duplicacao que
    // o usuario apontou em Netflix, Prime Video, Disney+ e nas listas IMDb.
    // Titulo de fileira continua no cabecalho; dentro do card fica somente a
    // arte, sem veu, badge ou logo auxiliar.
  }
}

static const char *heroTrailerYoutube(const char *imdb) {
  size_t j, tam;
  if (!extras_hero_trailer_obter(imdb, heroTrailerYoutubeId,
                                 sizeof heroTrailerYoutubeId)) return NULL;
  tam = strlen(heroTrailerYoutubeId);
  if (tam < 6 || tam > 15) return NULL;
  for (j = 0; j < tam; j++)
    if (!((heroTrailerYoutubeId[j] >= 'A' && heroTrailerYoutubeId[j] <= 'Z') ||
          (heroTrailerYoutubeId[j] >= 'a' && heroTrailerYoutubeId[j] <= 'z') ||
          (heroTrailerYoutubeId[j] >= '0' && heroTrailerYoutubeId[j] <= '9') ||
          heroTrailerYoutubeId[j] == '_' || heroTrailerYoutubeId[j] == '-')) return NULL;
  return heroTrailerYoutubeId;
}

// O carrossel compartilha o mesmo contrato do pedido de trailer: espera
// enquanto a fonte ainda pode chegar, segura enquanto o elemento prepara e
// nunca segura quando a preferencia foi desligada. `home_atualizar` chama esta
// funcao antes de home_trailer_passo, entao o prazo tambem e o que libera a
// rotacao no quadro em que o trailer falhou.
// O trailer do destaque esta no ar, tocando? (Diferente de segurando, que
// tambem vale durante a busca e o preparo.)
static int heroTrailerTocando(void) {
  const CatItem *ci;
  if (!ajustes_trailer_hero() || heroTrailerItem != heroAtual) return 0;
  ci = cat_item_exato(heroAtual);
  if (!ci || strcmp(heroTrailerImdb, ci->imdb) != 0) return 0;
  return trailer_aberto() && trailer_tocando();
}

static int heroTrailerSegurando(Uint32 agora) {
  const CatItem *ci;
  if (!ajustes_trailer_hero() || heroTrailerItem != heroAtual) return 0;
  ci = cat_item_exato(heroAtual);
  if (!ci || strcmp(heroTrailerImdb, ci->imdb) != 0) return 0;
  if (trailer_aberto()) {
    if (trailer_tocando()) return 1;
    if (heroTrailerPreparandoAte &&
        (Sint32)(heroTrailerPreparandoAte - agora) >= 0) return 1;
  }
  if (!heroTrailerTentado && heroTrailerDesde && trailerfonte_yt_local()) {
    const char *ytId = heroTrailerYoutube(heroTrailerImdb);
    if (ytId && !traileryt_respondeu(ytId)) return 1;
  }
  return !heroTrailerTentado && heroTrailerDesde &&
         agora - heroTrailerDesde <= heroTrailerMaxEspera();
}

enum { HERO_GATE_READY, HERO_GATE_UNSUPPORTED, HERO_GATE_OVERLAY,
       HERO_GATE_DISABLED, HERO_GATE_SETTING, HERO_GATE_DYNAMIC,
       HERO_GATE_POSTER_WAIT, HERO_GATE_TRANSITION, HERO_GATE_NONCONTENT,
       HERO_GATE_NO_ID };
static int heroTrailerGateAnterior = -1;
static const char *heroTrailerTopoMotivo, *heroTrailerTopoAnterior;
void home_trailer_topo_motivo(const char *motivo) { heroTrailerTopoMotivo = motivo; }
static void heroTrailerGateLog(int motivo, int enabled) {
  static const char *const nomes[] = { "ready", "unsupported", "top-overlay",
    "hero-disabled", "focused-setting-disabled", "dynamic-poster-hidden",
    "poster-wait", "art-transition", "non-content-row", "missing-content-id" };
  const char *porque = motivo == HERO_GATE_OVERLAY ? heroTrailerTopoMotivo : NULL;
  if (!enabled) { heroTrailerGateAnterior = -1; heroTrailerTopoAnterior = NULL; return; }
  // The overlay names a string literal from app.c: pointer compare is enough.
  if (motivo != heroTrailerGateAnterior || porque != heroTrailerTopoAnterior) {
    heroTrailerGateAnterior = motivo;
    heroTrailerTopoAnterior = porque;
    if (porque) printf("[home-trailer] autoplay gate=%s (%s)\n", nomes[motivo], porque);
    else printf("[home-trailer] autoplay gate=%s\n", nomes[motivo]);
    fflush(stdout);
  }
}
// Raw ligado, efetivo fora: o log acima nao imprime nada (enabled=0) e a tela
// nao diz por que. Uma linha por sessao, com o nome do veto.
static void heroTrailerVetoLog(void) {
  static int vetoLogado;
  int v = ajustes_trailer_hero_vetado();
  if (!v || vetoLogado == v) return;
  vetoLogado = v;
  printf("[home-trailer] autoplay off: setting on but vetoed (%s)\n",
         v == 2 ? "low-gpu" : "safe-mode");
  fflush(stdout);
}

// Next hero source after `qual` fails. Samsung: the hero only opens YouTube
// for the dubbed trailer (Trailer audio), ranked first, so a failed embed
// falls back to Apple -> IMDb instead of keeping the art.
static int heroTrailerDepois(int qual) {
  unsigned falhas = heroTrailerFalhas;
  if (qual > 0 && qual <= TRF_YOUTUBE) falhas |= 1u << qual;
  if (trailerfonte_ajuste() == TRF_AUTO &&
      ((falhas & (1u << TRF_APPLE)) ||
       (trailerfonte_yt_local() && (falhas & (1u << TRF_YOUTUBE))))) {
    int ordem[3], n = trailerfonte_ordem_destaque(TRF_AUTO, trailerfonte_tizen(), ordem);
    for (int i = 0; i < n; i++)
      if (!(falhas & (1u << ordem[i]))) return ordem[i];
    return 0;
  }
#ifdef __EMSCRIPTEN__
  if (qual == TRF_YOUTUBE || (heroTrailerFalhas & (1u << TRF_YOUTUBE)))
    return trailerfonte_depois_dublado(trailerfonte_ajuste(), trailerfonte_tizen(), qual);
#endif
  return trailerfonte_depois_destaque(trailerfonte_ajuste(), trailerfonte_tizen(), qual);
}

static void heroTrailerFonteFalhou(void) {
  if(heroTrailerQual>0&&heroTrailerQual<=TRF_YOUTUBE)
    heroTrailerFalhas|=1u<<heroTrailerQual;
  if(heroTrailerQual==TRF_APPLE)heroTrailerAppleFalhou=1;
  heroTrailerTentado=heroTrailerDepois(heroTrailerQual)==0;
  heroTrailerFonte=heroTrailerTentado?3:0;
  heroTrailerPreparandoAte=0;heroTrailerFade=0.0f;
}

#ifdef NV_SHOT_HOOKS
// CAPTURAS SEM TRAILER DE VERDADE (no Mac trailer_suportado() e 0): o passo
// finge um trailer que ja TOCA, com os mesmos portoes de destino do passo real
// (foco, modo, cartaz capaz e aberto), e a captura compoe um "video" sob o
// furo. So o que o desenho le: item, destino, fade e o modo cinema.
static int shotTrailer;
void home_shot_trailer(int sim) { shotTrailer = sim; }
static void shotTrailerPasso(int topo, float dt, Uint32 agora, int heroSetting, int posterSetting) {
  int dest = -1;   // -1 nenhum, 0 destaque, 1 cartaz
  float alvo;
  if (topo && heroAtual >= 0 && heroPendente == heroAtual && heroDesejado < 0) {
    if (focoHero) { if (heroSetting) dest = 0; }
    else if (agora - heroPendenteEm >= (Uint32)(ajustes_expandir_poster_atraso() * 1000.0f)) {
      if (posterSetting == AJ_TRAILER_CARTAZ_CHEIA) dest = 0;
      else if (posterSetting == AJ_TRAILER_CARTAZ_CARD && cartaoTrailerItem == heroAtual &&
               cartaoTrailerServe) dest = 1;
    }
  }
  if (dest < 0 || heroTrailerItem != heroAtual || heroTrailerNoCartao != (dest == 1)) heroTrailerFade = 0.0f;
  heroTrailerItem = dest >= 0 ? heroAtual : -1;
  heroTrailerNoCartao = dest == 1;
  alvo = dest >= 0 ? 1.0f : 0.0f;
  heroTrailerFade = anim_mola(heroTrailerFade, alvo, dt, NV_MOLA_SCROLL);
  { int toca = topo && dest == 0 && focoHero && layoutHome() != HOME_LAYOUT_PADRAO;
    trailercinema_passo(&heroCinema, toca, dt, ajustes_animacoes_reduzidas()); }
}
#endif

static void home_trailer_passo_(int topo, float dt, Uint32 agora) {
  const CatItem *ci = NULL;
  int pronto;
  Uint32 decorrido;
  int heroSetting = ajustes_trailer_hero(), posterSetting = ajustes_trailer_cartaz();
  int enabled = heroSetting || posterSetting, motivo = HERO_GATE_READY;
  if (!enabled) heroTrailerVetoLog();   // so imprime quando a linha esta Ligada
  // Destino deste foco: o cartaz (modo No card) ou o retangulo do destaque.
  const int destCartao = !focoHero && posterSetting == AJ_TRAILER_CARTAZ_CARD;
  // The card owns its identity and readiness; a hidden hero may never draw
  // the pending title, and Dynamic layout scrolls only the hero offscreen.
  const int itemAtual = destCartao ? cartaoTrailerItem : heroAtual;
#ifdef NV_SHOT_HOOKS
  if (shotTrailer) { shotTrailerPasso(topo, dt, agora, heroSetting, posterSetting); return; }
#endif
  if (!trailer_suportado()) {
    heroTrailerGateLog(HERO_GATE_UNSUPPORTED, enabled);
    // UMA linha, uma vez: por que este aparelho nao tem plano de trailer.
    // A linha do Ajustes fica Ligada; sem isto o registro so diz unsupported.
    { static int suporteLogado;
#if defined(__APPLE__) || defined(NV_LINUX_DESKTOP)
      const char *porque = "desktop-stub";
#elif defined(NV_TPK)
      const char *porque =
        video_conflito_recurso() ? "video-taken-by-other-app" :
                                   "host-player-unavailable";
#elif defined(NV_ANDROID)
      const char *porque = "player-pipeline-unavailable";
#else
      const char *porque =
        video_registro_negado() ? "ls2-registration-denied" :
                                  "ls2-pipeline-unavailable";
#endif
      if (!suporteLogado && enabled) {
        suporteLogado = 1;
        printf("[home-trailer] unsupported: %s\n", porque);
        fflush(stdout);
      } }
    return;
  }
  // DUAS PORTAS PARA O MESMO TRAILER. Com o foco no destaque, "Trailer no
  // destaque". Com o foco num CARTAZ das fileiras (#124: "parado num titulo do
  // catalogo, nada toca"), "Trailer do cartaz em foco" — o
  // focusedPosterBackdropTrailerEnabled do web, destino hero_media: o destaque
  // ja segue o card em repouso (heroAtual, ver "O HERO SEGUE O FOCO"), entao o
  // trailer toca onde a arte dele ja esta. Espera o mesmo tempo da expansao do
  // cartaz, contado de quando o foco parou nele.
  { int noHero = focoHero && ajustes_hero_ligado() && heroSetting;
    // Use the saved layout: Dinamica keeps hero trailers disabled even when
    // Stage/Split borrow Moderna geometry.
    int noCartaz = !focoHero && posterSetting &&
                   (destCartao || (ajustes_hero_ligado() && ajustes_home_layout() != HOME_LAYOUT_DINAMICA)) &&
                   (destCartao || heroPendente == heroAtual) &&
                   agora - heroPendenteEm >= (Uint32)(ajustes_expandir_poster_atraso() * 1000.0f);
    // No card: the focused card drawn last frame must accept the video.
    if (destCartao) noCartaz = noCartaz && cartaoTrailerPode && itemAtual >= 0;
    if (destCartao && !cartaoAssentado(agora)) cartaoTrailerServe = 0;
    pronto = topo && (noHero || noCartaz);
    if (!topo) motivo = HERO_GATE_OVERLAY;
    else if (!destCartao && !ajustes_hero_ligado()) motivo = HERO_GATE_DISABLED;
    else if (focoHero ? !heroSetting : !posterSetting) motivo = HERO_GATE_SETTING;
    else if (!destCartao && !focoHero && ajustes_home_layout() == HOME_LAYOUT_DINAMICA) motivo = HERO_GATE_DYNAMIC;
    else if (!noHero && !noCartaz) motivo = HERO_GATE_POSTER_WAIT;
  }
  pronto = pronto && itemAtual >= 0 &&
           (destCartao || (heroDesejado < 0 && heroEntra >= 0.999f && heroSai <= 0.001f &&
                          heroDesliza >= 1.0f)) &&   // hero artwork must settle
#ifdef NV_TOUCH_UI
           !toqueHero.estado &&
#endif
           !(!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
             (fileiras[foco.fileira].tipo == FILEIRA_CATALOGOS ||
              fileiras[foco.fileira].tipo == FILEIRA_SOCIAL));
  if (motivo == HERO_GATE_READY && !pronto) {
    if (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
        (fileiras[foco.fileira].tipo == FILEIRA_CATALOGOS || fileiras[foco.fileira].tipo == FILEIRA_SOCIAL))
      motivo = HERO_GATE_NONCONTENT;
    else motivo = HERO_GATE_TRANSITION;
  }
  if (pronto) ci = cat_item_exato(itemAtual);
  if (pronto && (!ci || !ci->imdb[0])) motivo = HERO_GATE_NO_ID;
  heroTrailerGateLog(motivo, enabled);
  if (!pronto || !ci || !ci->imdb[0]) {
    // Hero deixou de estar pronto (foco saiu, transicao da arte, detalhe por
    // cima): fecha. E o outro caminho de fechamento que o prazo nao ve —
    // o emulador mostrou "estado -1 -> -2 +8613ms" sem mais nada.
    // Adotado pela pagina do titulo (trailer.h, TRAILER_DONO_DETALHE): o
    // trailer continua la, e nao e mais desta tela fechar.
    if (heroTrailerItem >= 0 && trailer_aberto() && !trailer_cheia() &&
        trailer_dono() != TRAILER_DONO_DETALHE) {
      printf("[trailer] hero: saiu de cena, fecha o trailer %s (estado %d, +%u ms)\n",
             trailer_tocando() ? "tocando" : "sem playing", trailer_estado(),
             heroTrailerDesde ? (unsigned)(agora - heroTrailerDesde) : 0u);
      fflush(stdout);
      trailer_fechar();
    }
    heroTrailerItem = -1; heroTrailerDesde = 0; heroTrailerTentado = 0;
    heroTrailerImdb[0] = 0;
    heroTrailerPreparandoAte = 0; heroTrailerFonte = 0; heroTrailerAppleFalhou = 0;
    heroTrailerFalhas = 0;heroTrailerQual = 0;
    heroTrailerFade = 0.0f; heroTrailerNoCartao = 0;
  } else if (heroTrailerItem != itemAtual || strcmp(heroTrailerImdb, ci->imdb) != 0 ||
             (trailer_aberto() && !trailer_cheia() && trailer_dono() == TRAILER_DONO_HOME &&
              heroTrailerNoCartao != destCartao)) {
    // O DESTINO MUDOU com o mesmo titulo (cartaz -> destaque): o trailer no
    // retangulo do cartaz nao pode seguir para o hero sem fechar.
    // A rotacao do carrossel roda ANTES deste passo (home_atualizar): quando
    // o prazo de preparo vence, heroTrailerSegurando solta e o hero troca de
    // titulo no mesmo quadro — o fechamento acontece AQUI, nao no ramo do
    // prazo abaixo. Sem esta linha o registro so mostrava o elemento sumir
    // (emulador, 22/09/2026: "estado -1 -> -2 +5157ms" e nada mais).
    if (trailer_aberto() && !trailer_cheia() && trailer_dono() != TRAILER_DONO_DETALHE) {
      printf("[trailer] hero: troca de titulo fecha o trailer %s (estado %d, +%u ms)\n",
             trailer_tocando() ? "tocando" : "sem playing", trailer_estado(),
             heroTrailerDesde ? (unsigned)(agora - heroTrailerDesde) : 0u);
      fflush(stdout);
      trailer_fechar();
    }
    heroTrailerItem = itemAtual; heroTrailerDesde = agora; heroTrailerTentado = 0;
    snprintf(heroTrailerImdb, sizeof heroTrailerImdb, "%s", ci->imdb);
    heroTrailerPreparandoAte = 0; heroTrailerFonte = 0; heroTrailerAppleFalhou = 0;
    heroTrailerFalhas = 0;heroTrailerQual = 0;
    heroTrailerFade = 0.0f; heroTrailerNoCartao = 0;
    traileryt_sondar();
    trailerapple_pedir(ci->imdb, ci->titulo, ci->meta, ci->tipo[0] ? !strcmp(ci->tipo, "series") : 0);
    if (trailerfonte_tizen() || trailerfonte_yt_local()) {
      // A consulta do hero e so /videos; extras_pedir (ficha, creditos,
      // relacionados e imagens) continua reservado para a pagina de detalhe.
      extras_hero_trailer_pedir(ci->imdb,
                                ci->tipo[0] ? !strcmp(ci->tipo, "series") : 0,
                                ci->tmdb);
    }
    // O IMDb exige Referer, que navegador nenhum deixa por (e o CORS dele so
    // aceita imdb.com): na Samsung so pelo servico de recomendacoes (#136).
    if (!trailerfonte_tizen() || trailerfonte_imdb_tizen()) trailerimdb_pedir(ci->imdb);
  } else {
    decorrido = agora - heroTrailerDesde;
    // O worker tem uma janela de retry própria. Chamar aqui é barato e
    // idempotente enquanto a mesma fonte ainda pode chegar; depois de uma
    // falha transitória, o cooldown deixa a mesma obra tentar de novo sem
    // depender de uma troca de destaque.
    if (!heroTrailerTentado && (trailerfonte_tizen() || trailerfonte_yt_local()))
      extras_hero_trailer_pedir(ci->imdb,
                                ci->tipo[0] ? !strcmp(ci->tipo, "series") : 0,
                                ci->tmdb);
    // Um elemento que ficou em buffering nao pode congelar a home. Fechar
    // aqui tambem invalida a fonte antiga antes de a proxima arte entrar.
    if (trailer_aberto() && !trailer_tocando() && heroTrailerPreparandoAte &&
        (Sint32)(agora - heroTrailerPreparandoAte) >= 0) {
      printf("[trailer] hero: sem playing em %d ms (%s, estado %d), %s\n",
             NV_TRAILER_HERO_PREPARA_MS, trailerfonte_nome(heroTrailerQual),
             trailer_estado(),
             heroTrailerDepois(heroTrailerQual)
               ? "tenta a proxima fonte" : "desiste");
      fflush(stdout);
      trailer_fechar();
      heroTrailerFonteFalhou();
    }
  }
  // trailer_atualizar fecha a fonte que recebeu erro depois deste passo.
  // Falha anda na ordem REAL do destaque, diferente no TPK; ended/Voltar
  // continua sem fallback. A mascara impede reabrir uma fonte recusada.
  if (heroTrailerQual>0 && heroTrailerFonte>0 && heroTrailerFonte<3 &&
      !trailer_aberto() && trailer_falhou() && !(heroTrailerFalhas&(1u<<heroTrailerQual))) {
    printf("[home-trailer] source failed source=%s action=%s\n",trailerfonte_nome(heroTrailerQual),
           heroTrailerDepois(heroTrailerQual)
             ? "try_next_source" : "keep_art");
    fflush(stdout);
    heroTrailerFonteFalhou();
  }
  decorrido = agora - heroTrailerDesde;
  if (pronto && ci && ci->imdb[0] && heroTrailerItem == itemAtual &&
      !trailer_aberto() && !heroTrailerTentado &&
      (!destCartao || cartaoTrailerServe) &&   // No card: em pe, so todo aberto
      agora - heroTrailerDesde >= heroTrailerEspera()) {
    // A ORDEM e a do ajuste "Fonte do trailer" (trailerfonte.h). Automatico:
    // Apple (HLS matted) antes do IMDb (MP4 com tarja, LG) ou do YouTube (id
    // da busca enxuta do TMDB, Samsung); uma fonte fixa e a unica tentada.
    //
    // A APPLE TEM A JANELA INTEIRA (ate heroTrailerMaxEspera) antes
    // da seguinte, tambem na Samsung. Antes, com um id do YouTube em maos, o
    // hero o abria ja aos 1,2 s se a Apple ainda nao tinha respondido — e a
    // resposta da Apple agora inclui baixar o master para escolher a variante
    // (trailerapple.c, varianteMidia), ~0,3 s a mais. No emulador isso deu
    // YouTube aos 90,1 s e a Apple pronta aos 90,4 s; o embed do YouTube nao
    // produziu `playing` em 3,5 s (na TV ele cai em "Video player
    // configuration error", #82/#86), e o trailer bom ficou de fora.
    // Vencida a janela, quem nao respondeu conta como "sem trailer" e a fila
    // anda (trailerfonte_escolher cede a vez a quem respondeu vazio).
    TrailerCandidatos c;
    TrailerDecisao d;
    const char *u = NULL;
    int qual = 0, venceu = decorrido >= heroTrailerMaxEspera();
    int ytTipo = TRYT_TIPO_DESCONHECIDO;
    memset(&c, 0, sizeof c);
    c.apple = trailerapple_url(ci->imdb);
    c.appleIdiomaPreferido = trailerapple_idioma_preferido(ci->imdb);
    c.appleRespondeu = trailerapple_respondeu(ci->imdb) || venceu;
    c.appleFalhou = heroTrailerAppleFalhou;
    if (!trailerfonte_tizen() || trailerfonte_imdb_tizen()) {
      c.imdb = trailerimdb_url(ci->imdb, NULL);
      c.imdbRespondeu = trailerimdb_respondeu(ci->imdb) || venceu;
    } else c.imdbRespondeu = 1;
    if(heroTrailerFalhas&(1u<<TRF_APPLE)){c.apple=NULL;c.appleRespondeu=1;c.appleFalhou=1;}
    if(heroTrailerFalhas&(1u<<TRF_IMDB)){c.imdb=NULL;c.imdbRespondeu=1;}
#ifdef __EMSCRIPTEN__
    // SEM YOUTUBE NO DESTAQUE DA SAMSUNG (#136). O iframe do embed custa
    // segundos de fio principal nesta TV — registro da AU7000: raf-max=1034
    // ms, longtask-max=934 ms atribuido ao iframe, FPS=6.7 — e depois cai no
    // erro 153 ("Video player configuration error") e o hero fecha sem
    // `playing` aos 6,5 s. O destaque troca a cada seta: e o pior lugar para
    // ele. Aqui so <video> (Apple, IMDb); o YouTube fica na pagina do titulo.
    // A lista do TMDB ainda e pedida (heroTrailerYoutube), mas so abre o
    // trailer no idioma escolhido em "Audio do trailer"; ate o TMDB responder
    // (ou a janela vencer) o ingles da Apple/IMDb espera.
    c.youtubeIdiomaPreferido = extras_hero_trailer_idioma_preferido(ci->imdb);
    if (c.youtubeIdiomaPreferido < 0 && venceu) c.youtubeIdiomaPreferido = 0;
    c.youtube = c.youtubeIdiomaPreferido > 0 ? heroTrailerYoutube(ci->imdb) : NULL;
    if (heroTrailerFalhas & (1u << TRF_YOUTUBE)) { c.youtube = NULL; c.youtubeIdiomaPreferido = 0; }
    c.youtubeRespondeu = 1;
#else
    if (trailerfonte_yt_local() && !(heroTrailerFalhas & (1u << TRF_YOUTUBE))) {
      const char *ytId = heroTrailerYoutube(ci->imdb);
      c.youtubeIdiomaPreferido = extras_hero_trailer_idioma_preferido(ci->imdb);
      if (c.youtubeIdiomaPreferido < 0 && venceu) c.youtubeIdiomaPreferido = 0;
      if (ytId) {
        char lang[16] = "";
        extras_trailer_audio_iso(lang);
        traileryt_pedir(ytId, lang, ajustes_trailer_qualidade());
        c.youtube = traileryt_url(ytId, &ytTipo);
        // A late local response must keep the preferred-language trailer in
        // the queue; `venceu` only bounds sources that can answer on their own.
        c.youtubeRespondeu = traileryt_respondeu(ytId);
      } else {
        c.youtubeRespondeu = venceu;
      }
    } else {
      c.youtubeRespondeu = venceu;
    }
#endif
    // _destaque: igual a trailerfonte_escolher, salvo no .tpk com
    // NV_TRAILER_CONTINUA_DETALHE (IMDb antes da Apple, para o trailer poder
    // continuar COM SOM na pagina do titulo; ver trailerfonte.h).
    d = trailerfonte_escolher_destaque(trailerfonte_ajuste(), trailerfonte_tizen(), &c, &u, &qual);
    // A preferred local YouTube lookup has its own resolver timeout; never
    // convert a still-pending dubbed result into the English fallback here.
    if (d == TRF_ESPERA) goto trailer_hero_fim;
    if (d == TRF_ABRE && u) {
      // The source kind is diagnostic state, not proof it is the last source:
      // native TPK prefers IMDb, so its Apple fallback may still remain.
      heroTrailerTentado = 1;
      heroTrailerFonte = qual==TRF_APPLE?1:2;
      heroTrailerQual = qual;
      heroTrailerPreparandoAte = heroTrailerPrazoPreparacao(agora);
      // SOM (#509): UM ajuste ("Som do trailer") vale onde quer que o
      // trailer toca na home — destaque, Tela cheia ou No card. Na Samsung
      // (.wgt) trailer_abrir forca mudo de qualquer jeito.
      heroTrailerNoCartao = destCartao;
      trailer_no_cartao(destCartao);
#ifndef __EMSCRIPTEN__
      video_definir_cabecalhos(NULL);
      video_definir_dv(0);
      video_definir_mp4(qual == TRF_IMDB ||
                        (qual == TRF_YOUTUBE && ytTipo == TRYT_TIPO_MP4));
#endif
      trailer_abrir_preview_home(u, destCartao ? cartaoVideoRect(cartaoTrailerRect) : heroArteRect,
                                 ajustes_trailer_som(), 0);
      trailer_marcar_dono(TRAILER_DONO_HOME, ci->imdb);
      // trailer_abrir e void por compatibilidade com o player nativo; no
      // browser ainda pode recusar a criacao (canvas ausente). Tratar isso
      // como erro da fonte evita deixar a tentativa marcada para sempre.
      if (!trailer_aberto()) {
        heroTrailerFonteFalhou();
      }
    } else {
      // Sem fonte depois do orçamento, deixa a arte e o carrossel seguirem.
      printf("[trailer] hero: sem fonte em %u ms (ajuste %d, apple %s), fica a arte\n", decorrido,
             trailerfonte_ajuste(),
             heroTrailerAppleFalhou ? "falhou" : trailerapple_respondeu(ci->imdb) ? "sem trailer" : "sem resposta");
      fflush(stdout);
      heroTrailerTentado = 1;
      heroTrailerFonte = 3;
      heroTrailerFade = 0.0f;
    }
  }
trailer_hero_fim:
  // Follow artwork geometry too: focusing the hero can expand last frame's
  // banner after the trailer opened (#500). Only update on a real move;
  // trailer_rect rebuilds the native video window and crop.
  if (heroTrailerItem >= 0 && heroTrailerItem == itemAtual &&
      trailer_aberto() && !trailer_cheia() && trailer_dono() == TRAILER_DONO_HOME &&
      (!heroTrailerNoCartao || cartaoTrailerItem == heroTrailerItem)) {
    GfxRect alvoR = heroTrailerNoCartao ? cartaoVideoRect(cartaoTrailerRect) : heroArteRect;
    GfxRect atual = trailer_retangulo();
    if ((fabsf(alvoR.x - atual.x) > 1.0f || fabsf(alvoR.y - atual.y) > 1.0f ||
         fabsf(alvoR.w - atual.w) > 1.0f || fabsf(alvoR.h - atual.h) > 1.0f) &&
        (!heroTrailerNoCartao || cartaoAssentado(agora)))
      trailer_rect(alvoR);
  }
  { float alvo = (heroTrailerItem >= 0 && heroTrailerItem == itemAtual &&
                  trailer_aberto() && !trailer_cheia() && trailer_tocando() &&
                  trailer_mostra_video() &&
                  (!heroTrailerNoCartao || cartaoAssentado(agora))) ? 1.0f : 0.0f;   // .tpk: ate o recorte assentar (#178)
    heroTrailerFade = anim_mola(heroTrailerFade, alvo, dt, NV_MOLA_SCROLL);
    // Android fraco: card moving = no hole at all (a fade would leave the video plane still while the card moves).
    if (alvo == 0.0f && heroTrailerNoCartao && !cartaoAssentado(agora)) heroTrailerFade = 0.0f;
    // MODO CINEMA: so com o trailer do DESTAQUE tocando (foco no hero). No do
    // cartaz em foco as fileiras sao o assunto — Tela cheia (e No card) tocam
    // com a Home no lugar, como no 2.0.4 (#509: o modo cinema do cartaz, que
    // sumia com a home, voltou a ser apenas o trailer na arte do destaque).
    // Fora do topo zera de vez, senao a volta de outra tela mostraria um quadro
    // do estado velho.
    // O modo cinema tira as fileiras da tela para o trailer ficar inteiro. No
    // Padrao o trailer toca num BANNER e as fileiras sao o assunto da tela:
    // sem cinema, o texto e a arte seguem como estao.
    { int toca = topo && alvo > 0.5f && !heroTrailerNoCartao &&
                 focoHero && ajustes_trailer_hero() &&
                 layoutHome() != HOME_LAYOUT_PADRAO;
      trailercinema_passo(&heroCinema, toca, dt, ajustes_animacoes_reduzidas());
      if (!topo) trailercinema_zerar(&heroCinema); } }
}

// NUMERAIS DO TOP 10 DA DINAMICA: o bloco inteiro ou nada (o mesmo principio do
// textogate.h). Um algarismo de 260 px e rasterizacao cara o bastante para o
// orcamento de text.c soltar um por quadro, e a fileira "contava" 1, 2, 3 na
// frente da pessoa. Pede os dez a cada quadro (dez consultas de cache depois
// de prontos) e so os revela, num esvanecer unico, quando todos existem; ai
// nao esconde mais. Teto de espera igual ao do portao de texto.
// Quase branco e um degrau translucido: grande assim, o branco cheio disputava
// com os cartazes; a 0,86 o fundo passa por ele e o numero fica
// atras do cartaz tambem no tom, sem perder leitura.
#define NUM_COR 232, 234, 240, 255
#define NUM_ALFA 0.86f
static Uint32 numPedidoEm[MAX_FIL], numProntoEm[MAX_FIL];
static float numeraisAlfa(int r, Uint32 agora) {
  if (r < 0 || r >= MAX_FIL) return 0.0f;
  if (!numProntoEm[r]) {
    int c, falta = 0;
    char rank[8];
    if (!numPedidoEm[r]) numPedidoEm[r] = agora ? agora : 1u;
    for (c = 0; c < fileiras[r].n; c++) {
      snprintf(rank, sizeof rank, "%d", fileiraRanking(&fileiras[r], c));
      if (!txt_linha(TXT_RANK_GRANDE, rank, NUM_COR).tex) falta = 1;
    }
    if (falta && (Uint32)(agora - numPedidoEm[r]) < 400u) return 0.0f;
    numProntoEm[r] = agora ? agora : 1u;
  }
  if (ajustes_animacoes_reduzidas()) return 1.0f;
  return revela_saida((float)(Uint32)(agora - numProntoEm[r]) / 180.0f);
}

// --- O DESENHO DE UM CARTAO, EM PEDACOS ------------------------------------
//
// Saidos do laco de home_desenhar: o cartao, em pedacos, para o laco e as
// vitrines desenharem com o MESMO codigo — a mesma arte, o mesmo shader, a
// mesma legenda.

// O numeral grande do ranking, no vao `vao` a esquerda do cartaz.
static void desenhaNumeral(int pos, float px, float py, float h, float vao, float alfa) {
  char rank[8];
  snprintf(rank, sizeof rank, "%d", pos);
  TxtLinha nu = txt_linha(TXT_RANK_GRANDE, rank, NUM_COR);
  if (nu.tex) {
    float e = vao / ((1.0f - NV_TOP10_NUM_SOB) * (float)nu.w);
    if (e > 1.0f) e = 1.0f;
    { float nw = (float)nu.w * e, nh = (float)nu.h * e;
      float nx = px + nw * NV_TOP10_NUM_SOB - nw;
      float ny = py + h - nh * NV_TOP10_NUM_BASE;
      txt_desenhar_rect(nu, (GfxRect){ nx, ny, nw, nh }, 1, 1, 1, alfa * NUM_ALFA); }
  }
}

// --- AS FILEIRAS DE 06/10: Linha do tempo, Cartaz com ficha, Palco ----------
//
// Pedido do dono: "3 fileiras novas bonitonas, tipo uma de timeline tambem,
// que passe a linha com os anos animado". Tudo aqui e retangulo, texto em
// cache e a arte que o card ja pediu: nenhum blur, nenhuma textura nova.
static float  palcoPos[MAX_FIL];
static Uint32 palcoUlt[MAX_FIL];
static struct {
  float de, scrollDe, scrollAlvo, texto;
  int alvo, anterior;
} palcoMov[MAX_FIL];
static float  tempoCol[MAX_FIL], tempoAno[MAX_FIL];
static Uint32 tempoEntraEm[MAX_FIL], tempoUlt[MAX_FIL];
static float dtFil(Uint32 *ult, Uint32 agora) {
  float dt = *ult ? (float)(Uint32)(agora - *ult) / 1000.0f : 0.0f;
  *ult = agora;
  return dt > 0.1f ? 0.1f : dt;
}
// A coluna que a fileira mostra: a do foco, ou a lembrada quando ela nao o tem.
// A coluna do contador: a do foco (inclusive "Ver tudo"), ou a lembrada.
// O fio desce sobre o titulo da fileira quando o foco esta no primeiro cartaz: o titulo cede.
static int fioNoTitulo(int r) { return sensefio_op && r == foco.fileira && farol_fileira(fileiras[r].chave) && fioAncora.x + fioAncora.w * 0.5f < homeConteudoX() + 340.0f; }
static int colunaFocoFil(int r) {
  return foco.fileira == r ? foco.coluna : (r < FOCUS_MAX_FILEIRAS ? foco.colunaLembrada[r] : 0);
}
static int colunaDaFileira(int r) {
  int c = foco.fileira == r ? foco.coluna
        : (r < FOCUS_MAX_FILEIRAS ? foco.colunaLembrada[r] : 0);
  if (c >= fileiras[r].n) c = fileiras[r].n - 1;
  return c < 0 ? 0 : c;
}
// PALCO (#205): cada card mora numa VAGA fixa (passoFil: um vizinho + gap) e o
// foco cresce POR CIMA dela, empurrando so os dois vizinhos imediatos. Os
// demais ficam parados na vaga, so deslocados do mesmo tanto para a esquerda
// ou a direita (clamp de d em -1..1): mover o foco nao arrasta a fileira
// inteira (dono, 14/10: "as fileiras mexendo junto ao inves de ficar parada").
// Poster and scroll share the same timed ease-out in palcoPasso.
// Os da direita tambem abrem o vao da ficha (palcoFicha), como na Split.
static float palcoDesloca(float lw, float d) {
  float k = d < -1.0f ? -1.0f : d > 1.0f ? 1.0f : d;
  return k * (lw - lw * NV_PALCO_VIZ) * 0.5f
       + (k > 0.0f ? k * (NV_PALCO_INFO_W + NV_PALCO_INFO_VAO) : 0.0f);
}
static void palcoGeo(int r, int c, float lw, float *cx, float *s) {
  float d = (float)c - palcoPos[r], ad = fabsf(d);
  *s = 1.0f - (1.0f - NV_PALCO_VIZ) * (ad < 1.0f ? ad : 1.0f);
  *cx = homeFileiraX(r, c) + lw * 0.5f + palcoDesloca(lw, d);
}
// O toque da Palco so existe em NV_TOUCH_UI; no resto a dupla abaixo e
// compilada so para o teste de layout (home_layout.c define NV_TESTE_HOME).
#if defined(NV_TOUCH_UI) || defined(NV_TESTE_HOME)
// Extensao DIREITA da fileira Palco comprimida (origem no scroll zero): o
// ultimo card para no palcoGeo, nao na vaga dele. O alcance do toque media a
// fileira em PASSO DE VAGAS e sobrava um vao morto no fim da rolagem (revisao
// #205). Purinha, sem janela, para o teste cobrar o math do toque.
static float palcoExtent(int r, int n) {
  float lw = larguraFil(r);
  float d = (float)(n - 1) - palcoPos[r], ad = fabsf(d);
  float sc = 1.0f - (1.0f - NV_PALCO_VIZ) * (ad < 1.0f ? ad : 1.0f);
  return (float)(n - 1) * passoFil(r) + lw * 0.5f + palcoDesloca(lw, d) + lw * sc * 0.5f;
}
// A coluna do Palco cujo card cai na posicao `u` da fileira (origem no scroll
// zero): inverte o palcoGeo. O toque retomava o foco pela CONTA DAS VAGAS e o
// anel caia num card ao lado do que a pessoa tinha centrado (revisao #205).
// Os centros crescem com a coluna, entao vale o mais proximo de `u`.
static int palcoColunaEm(int r, float u) {
  float lw = larguraFil(r), melhor = 1e30f;
  int col = 0;
  for (int c = 0; c < fileiras[r].n; c++) {
    float cx = (float)c * passoFil(r) + lw * 0.5f + palcoDesloca(lw, (float)c - palcoPos[r]);
    float dist = fabsf(cx - u);
    if (dist < melhor) { melhor = dist; col = c; }
  }
  return col;
}
#endif // NV_TOUCH_UI || NV_TESTE_HOME
static float palcoProgresso(Uint32 ms) {
  if (anim_politica_reduzida) return 1.0f;
  float t = anim_clamp(((float)ms - NV_PALCO_START_MS) / NV_PALCO_MOVE_MS, 0, 1);
  float u = 1.0f - t;
  return 1.0f - u * u * u * u * u;
}
// Frame-time driven: retargets from the current position, never queues.
static void palcoPasso(int r, Uint32 agora) {
  int alvo = colunaDaFileira(r);
  if (!palcoUlt[r]) {
    palcoMov[r].alvo = palcoMov[r].anterior = alvo;
    palcoMov[r].de = palcoPos[r] = (float)alvo;
    palcoMov[r].scrollDe = palcoMov[r].scrollAlvo = scrollX[r];
    palcoMov[r].texto = 1;
    palcoUlt[r] = agora ? agora : 1;
  } else if (alvo != palcoMov[r].alvo) {
    palcoMov[r].anterior = palcoMov[r].texto >= .5f ? palcoMov[r].alvo : palcoMov[r].anterior;
    palcoMov[r].alvo = alvo;
    palcoMov[r].scrollAlvo = alvoScrollFil(r, alvo, scrollX[r], 0);
    palcoMov[r].de = palcoPos[r];
    palcoMov[r].scrollDe = scrollX[r];
    palcoUlt[r] = agora;
    palcoMov[r].texto = 0;
  }
  Uint32 ms = agora - palcoUlt[r];
  float k = palcoProgresso(ms);
  palcoPos[r] = k >= 1 ? (float)alvo : anim_mistura(palcoMov[r].de, (float)alvo, k);
#ifdef NV_TOUCH_UI
  if (!toqueLivreX[r])
#endif
  {
    // Recheck viewport geometry even when focus stays on the same column.
    palcoMov[r].scrollAlvo = alvoScrollFil(r, alvo, palcoMov[r].scrollAlvo, 0);
    scrollX[r] = k >= 1 ? palcoMov[r].scrollAlvo : anim_mistura(palcoMov[r].scrollDe, palcoMov[r].scrollAlvo, k);
  }
  if (palcoMov[r].alvo == palcoMov[r].anterior || anim_politica_reduzida) palcoMov[r].texto = 1;
  else palcoMov[r].texto = anim_clamp(((float)ms - NV_PALCO_TEXT_DELAY_MS) / NV_PALCO_TEXT_MS, 0, 1);
  if (palcoMov[r].texto >= 1) palcoMov[r].anterior = alvo;
}
// Stage B: panel and light share one continuous, poster-top anchor.
static GfxRect holoPoster;
static int holoTem, holoRtl;
static GfxRect palcoInfoRect(int r, float cardY, float lw, float artH) {
  float cx = homeFileiraX(r, 0) + palcoPos[r] * passoFil(r) + lw * .5f;
  return (GfxRect){cx + lw * .5f + NV_PALCO_INFO_VAO, cardY, NV_PALCO_INFO_W, artH};
}
static void palcoTexto(int r, int c, GfxRect p, float a) {
  const CatItem *it = cat_item_exato(fileiraItemIndice(&fileiras[r], c));
  float x = p.x, y = p.y, ar, ag, ab;
  if (!it || a < .004f) return;
  ajustes_acento(&ar, &ag, &ab);
  (void)ar; (void)ag; (void)ab;
  // d5PjkV: a marca do titulo (ou o nome em caixa alta espacada) abre a ficha,
  // no lugar do kicker de genero que vinha primeiro.
  // logotitulo_desenhar ja escreve o NOME quando nao ha logo (devolve 0);
  // escrever de novo em caixa alta duplicava o titulo (fantasma, 14/12/2026).
  if (!logotitulo_desenhar(it, it->titulo, TXT_TITULO3, x, y + 4.0f, p.w - 24.0f, 60.0f, p.w - 24.0f, a))
    y += 46;
  else y += 72.0f;
  y += 18;
  {
    int nota = imdbnota_obter(it->imdb, it->nota, !strcmp(it->tipo, "series"));
    char metaTexto[sizeof it->meta + sizeof it->genero + 8];
    snprintf(metaTexto, sizeof metaTexto, "%s%s%s", it->genero,
             it->genero[0] && it->meta[0] ? " \xc2\xb7 " : "", it->meta);
    TxtLinha meta = txt_linha_corta(TXT_CW_META, metaTexto, 214, 216, 224, 255, p.w);
    txt_desenhar_alpha(meta, x, y, a);
    y += meta.h + 14;
    if (nota > 0) { badge_imdb(x, y, nota, 0, a); y += BADGE_H + 18; }
    else y += 8;
  }
  if (it->sinopse[0]) {
    int lines = (int)((p.y + p.h - y - 8) / 38);
    if (lines > 3) lines = 3;
    if (lines > 0) sinopse_bloco_corta(TXT_DET_SIN, it->sinopse, 214, 218, 228,
                                     x, y, p.w, 38, .95f * a, lines);
  }
}
static void palcoFicha(int r, float cardY, float lw, float artH) {
  GfxRect p = palcoInfoRect(r, cardY, lw, artH);
  if (r == foco.fileira && !focoHero) {
    holoPoster = (GfxRect){p.x - NV_PALCO_INFO_VAO - lw, cardY, lw, artH};
    holoRtl = fileiraRtl(r);
    holoPoster.x = fileiraTelaX(r, holoPoster.x, lw);
    holoTem = 1;
  }
  p.x = fileiraTelaX(r, p.x, p.w);
  int c = colunaDaFileira(r);
  float t = palcoUlt[r] ? palcoMov[r].texto : 1;
  if (palcoMov[r].anterior != c && t < 1)
    palcoTexto(r, palcoMov[r].anterior, p, 1 - t);
  palcoTexto(r, c, p, palcoMov[r].anterior == c ? 1 : t);
}
// d5PjkV: a ficha e o poster formam UM cartao arredondado — a placa solida
// comeca na metade do poster e cobre o vao e a area do texto. Ela tem de sair
// ANTES dos cartazes da fileira: a arte do poster emenda nela pela esquerda,
// e pintada depois dela cobriria a metade do poster em foco.
static void palcoUniao(int r, float cardY, float lw, float artH) {
  if (r != foco.fileira || focoHero) return;
  GfxRect p = palcoInfoRect(r, cardY, lw, artH);
  // A placa comeca na borda ESQUERDA do poster: os cantos dela coincidem com
  // os dele e o cartao inteiro le como uma peca so. A arte, pintada depois,
  // cobre a metade do poster — e a emenda some.
  GfxRect uniao = { p.x - NV_PALCO_INFO_VAO - lw, p.y,
                    p.w + NV_PALCO_INFO_VAO + lw, p.h };
  uniao.x = fileiraTelaX(r, uniao.x, uniao.w);
  if (gfx_home_estilo >= 2) {
    const char *pa = arte_por_identidade(fileiraItemIndice(&fileiras[r], colunaDaFileira(r)), 1);
    GLuint t = pa ? tex_obter_larg(pa, uniao.w) : 0;
    if (t) {
      gfx_vidro_elevacao(uniao, 1.0f, 1.0f);
      gfx_cristal(uniao, t, tex_aspecto(pa), 22.0f / uniao.h, 1.0f, 0.0f, 2.0f, 0.3f, 0.0f, 1.0f);
      return;
    }
  }
  gfx_cor(uniao, 22.0f / uniao.h, GFX_TOK_RGB(NV_C_HOME21_C_121316), 0.97f);
}
// O holofote so acende com o foco NA fileira Palco (nem no destaque, nem em
// outra fileira): fora dela o veu apaga e nada e desenhado.
static int holofoteAlvo(void) {
  return !focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
         fileiras[foco.fileira].tipo == FILEIRA_PALCO;
}
// HOLOFOTE (dono, 17/10: "o dimming da tela toda quando tiver no stage, como
// se o foco de luz estivesse no filme"): UM quad de tela cheia (GFX_HOLOFOTE)
// por cima da home e da barra, depois de tudo. A elipse cobre cartaz + ficha
// follows palcoPos with the poster's timed curve. Cone and floor pool work
// with glass off. Light effects disable the decoration; the quad
// inteiro sai nos efeitos minimos. Custo: uma tela de preenchimento por quadro.
static float  holoA;
static Uint32 holoUlt;
static void holofote(Uint32 agora) {
  float alvo = holofoteAlvo() && holoTem ? 1.0f : 0.0f, H = NV_TELA_H, W = NV_TELA_W;
  holoA = anim_mola(holoA, alvo, dtFil(&holoUlt, agora), 12.0f);
  if (alvo == 0.0f && holoA < 0.01f) { holoA = 0.0f; holoTem = 0; return; }
  { GfxRect p = holoPoster;
    float abre = 1.6f;
    float bw = p.w + NV_PALCO_INFO_VAO + NV_PALCO_INFO_W;
    float bx = holoRtl ? p.x + p.w - bw : p.x;
    // Clean modes draw only the floor pool, keeping the legacy shader intact.
    int clean = palcoFundoDestino() != PALCO_ATUAL;
    if (clean) gfx_recorte(0, p.y + p.h - H * 0.017f, W, H * 0.07f);
    gfx_rect((GfxRect){ 0, 0, W, H }, 0, clean ? GFX_PALCO_CHAO : GFX_HOLOFOTE,
             p.h * 0.5f * abre / H, (bx + bw * 0.5f) / W, (p.y + p.h * 0.5f) / H,
             bw * 0.5f * abre / H,
             (p.y + p.h) / H, (p.x + p.w * 0.5f) / W, p.w * 0.55f / H,
             NV_HOLOFOTE_VEU * holoA);
    if (clean) gfx_sem_recorte(); }
  holoTem = 0;
}
void home_holofote_desenhar(Uint32 agora) { TXT_INI(); holofote(agora); TXT_FIM(); }
// V1: a single opaque card opens from the intact portrait. Only the selected
// item owns copy; its fixed measure is cached, never rewrapped during motion.
static GfxMini fichaCopy;
static struct {
  uint64_t session;
  unsigned revision;
  int index, font, language, synopsis, rating, ready;
  float width, height, scale, textScale;
} fichaCopyKey;
static void fichaTexto(const CatItem *it, float x, float y, float w, float h, int rating) {
  float tw = w - 56;
  float top = y + 28;
  TxtLinha title = txt_linha_corta_bruta(TXT_ILHA_NOME_L, it->titulo, 243, 242, 239, 255, tw);
  txt_desenhar(title, x + 28, top);
  top += title.h + 14;
  txt_desenhar(txt_linha_corta_bruta(TXT_CW_META, it->meta, 214, 216, 224, 255, tw), x + 28, top);
  top += 34;
  txt_desenhar(txt_linha_corta_bruta(TXT_CW_META, it->genero, 184, 189, 200, 255, tw), x + 28, top);
  top += 38;
  if (rating > 0) { badge_imdb(x + 28, top, rating, 0, 1); top += BADGE_H + 18; }
  int lines = (int)((y + h - 24 - top) / sinopse_entrelinha(TXT_ILHA_TEXTO, 28));
  if (lines > 3) lines = 3;
  if (lines > 0)
    sinopse_bloco_corta(TXT_ILHA_TEXTO, it->sinopse, 214, 216, 224,
                        x + 28, top, tw, 28, 1, lines);
}
static void desenhaFicha(const CatItem *it, const char *path, GLuint tex, float artAlpha,
                         GfxRect b, int r, int c, float f) {
  float pw = larguraFil(r), radius = 22.0f / b.h;
  f = anim_clamp(f, 0, 1);
  if (f > .001f) {
    gfx_rect((GfxRect){b.x - 12, b.y - 6, b.w + 24, b.h + 28},
             0, GFX_SOMBRA, f, 0, 0, .07f, 0, 0, 0, .55f);
  }
  // DESIGN.md solid surface, even when the rest of the app uses glass.
  const char *paC = gfx_home_estilo >= 2 && it ? arte_por_identidade(fileiraItemIndice(&fileiras[r], c), 1) : NULL;
  GLuint txC = paC && b.w > pw + 2.0f ? tex_obter_larg(paC, 640.0f) : 0;
  if (txC) gfx_cristal(b, txC, tex_aspecto(paC), radius, f, 0.0f, 2.0f, 0.3f, 0.0f, 1.0f);
  else gfx_cor(b, radius, GFX_TOK_RGB(NV_C_HOME21_C_121316), 1);
  const int rtl = fileiraRtl(r);
  GfxRect poster = {rtl ? b.x + b.w - pw : b.x, b.y, pw, b.h};
  gfx_tex_aspect_atual = path ? tex_aspecto(path) : 0;
  if (tex && gfx_home_estilo >= 2) gfx_cristal(poster, tex, gfx_tex_aspect_atual, radius, f, 0, 0, 0.3f, 0, artAlpha);
  else if (tex) gfx_rect(poster, tex, GFX_CARD, 0, 0, 0, radius, 1, 1, 1, artAlpha);
  else if (it) {
    txt_desenhar(txt_linha_corta_bruta(TXT_ILHA_NOME, it->titulo,
                 243, 242, 239, 255, pw - 32), poster.x + 16, b.y + b.h - 60);
  }
  gfx_tex_aspect_atual = 0;
  if (!it || focoHero || !focus_indice(&foco, r, c)) return;
  float alpha = anim_clamp((f - .35f) / .65f, 0, 1);
  float width = fichaExtraW(r);
  if (alpha <= .001f || width < 100) return;
  int rating = imdbnota_obter(it->imdb, it->nota, !strcmp(it->tipo, "series"));
  int index = fileiraItemIndice(&fileiras[r], c);
  float scale = gfx_px_por_unidade();
  float textScale = homeRetratoTelefone() ? 1.8f : 1;
  if (!fichaCopyKey.ready || fichaCopyKey.session != perfis_sessao_geracao() ||
      fichaCopyKey.revision != cat_revisao() || fichaCopyKey.index != index ||
      fichaCopyKey.font != (int)txt_fonte_interface() || fichaCopyKey.language != ajustes_idioma() ||
      fichaCopyKey.synopsis != ajustes_sinopse_tamanho() || fichaCopyKey.rating != rating ||
      fichaCopyKey.width != width || fichaCopyKey.height != b.h ||
      fichaCopyKey.scale != scale || fichaCopyKey.textScale != textScale) {
    fichaCopyKey.session = perfis_sessao_geracao(); fichaCopyKey.revision = cat_revisao();
    fichaCopyKey.index = index; fichaCopyKey.font = txt_fonte_interface();
    fichaCopyKey.language = ajustes_idioma(); fichaCopyKey.synopsis = ajustes_sinopse_tamanho();
    fichaCopyKey.rating = rating; fichaCopyKey.width = width;
    fichaCopyKey.height = b.h; fichaCopyKey.scale = scale;
    fichaCopyKey.textScale = textScale; fichaCopyKey.ready = 1;
    if (gfx_mini_alvo(&fichaCopy, (int)ceilf(width * scale), (int)ceilf(b.h * scale))) {
      float group = gfx_opacidade_grupo;
      gfx_opacidade_grupo = 1;
      gfx_mini_comecar(&fichaCopy, 0, 0, scale * textScale);
      fichaTexto(it, 0, 0, width / textScale, b.h / textScale, rating);
      gfx_mini_terminar();
      gfx_opacidade_grupo = group;
    }
  }
  float tx = rtl ? poster.x - width : b.x + pw;
  GfxRecorteAnt clip = gfx_recorte_dentro(rtl ? b.x : tx, b.y, b.w - pw, b.h);
  if (fichaCopy.tex)
    gfx_mini_desenhar(&fichaCopy, (GfxRect){tx, b.y, width, b.h}, 0, alpha);
  else {
    float group = gfx_opacidade_grupo; gfx_opacidade_grupo *= alpha;
    fichaTexto(it, tx, b.y, width, b.h, rating);
    gfx_opacidade_grupo = group;
  }
  gfx_recorte_voltar(clip);
}
// PÔSTER GRANDE (14/10, dono: "o pôster só que do tamanho do grande, tipo o
// 3:4 grande. Ele teria mais informação. Com o overlay ao invés de preto com a
// cor predominante. A letra seguiria o contraste"): a ficha de texto na BASE do
// cartaz 3:4 — logo, "Filme · Gênero · Gênero" com o selo da classificação e
// duas linhas de sinopse — sobre um veu na COR PREDOMINANTE do cartaz em vez de
// preto. A cor sai da paleta que o fio de decode JA extraiu de cada arte
// (tex_cache; tex_publicar_paleta publica a do retrato sob demanda, sem
// decodificar de novo), e a tinta do texto e a regra que ja existia do Cor
// viva: branca quando o branco contrasta mais com o preenchimento que a tinta
// escura (corviva_tokens). Sem paleta (arte ausente, cinza ou a caminho) o veu
// cai no preto do card aberto e o texto fica branco — o overlay da Apple TV.
//
// TRES TAMANHOS (dono: "esse estilo de fileira pode ter 3 tamanhos tb"): `fator`
// e o da fileira (fil_tipo_fator). Menor: 1 linha de sinopse e recuo menor; o de
// sempre (fator 1, intocado): 2; maior: 3. Fora do medio o veu cresce o que as
// linhas pedem, para a logo ter ao menos NV_POSTER_G_LOGO_MIN px de caixa (abaixo
// de 40 ela nem o titulo em texto desenha).
#define NV_POSTER_G_LOGO_MIN 70.0f
static void desenhaPosterGrande(const CatItem *ci, const char *caminho,
                                float px, float py, float w, float h,
                                float raio, float a, float fator) {
  CorvivaPaleta p;
  CorvivaTokens tk;
  int tem, tr, tg, tb, sr, sg, sb, linhas = fator < 0.9f ? 1 : fator > 1.1f ? 3 : 2;
  float cr, cg, cb, pad = fator < 0.9f ? 26.0f : 34.0f, veuTopo, veuF, y, logoMaxH, yLogo;
  // "Mostrar genero no destaque" desligado: so arte e logo, sem sinopse nem
  // linha de genero/classificacao (dono: TV Samsung, interface limpa).
  const int semMeta = !ajustes_hero_genero();
  // A arte agora e sempre a sem titulo; a logo vem sempre por cima do painel.
  const int temPoster = 0;
  const int temTexto = !semMeta && ci && (ci->sinopse[0] || ci->genero[0]);
  if (!ci) return;
  veuF = NV_POSTER_G_VEU_F;
  if (temPoster) {
    float pede = temTexto ? (pad + 30.0f * (float)linhas + (ci->genero[0] ? 52.0f : 18.0f)) / h : 0.0f;
    veuF = temTexto ? fmaxf(0.18f, fminf(NV_POSTER_G_VEU_F, pede)) : 0.0f;
  } else if (linhas != 2) {
    float pede = (pad + 30.0f * (float)linhas + 46.0f + 18.0f + 24.0f + NV_POSTER_G_LOGO_MIN) / h;
    if (pede > veuF) veuF = pede < 0.85f ? pede : 0.85f;
  }
  // PAINEL ESCURO DA PRANCHA (dono, 14/12/2026): a base deixa de ser a cor
  // predominante do cartaz (pedido de 14/10) e vira o painel neutro escuro,
  // com o texto sempre claro. A paleta nao e mais lida aqui.
  (void)p; (void)tem;
  cr = DIN_CINZA_ESCURO[0]; cg = DIN_CINZA_ESCURO[1]; cb = DIN_CINZA_ESCURO[2];
  tk.tintaBranca = 1;
  if (tk.tintaBranca) { tr = 245; tg = 246; tb = 250; sr = 218; sg = 222; sb = 232; }
  else                { tr = 18;  tg = 19;  tb = 22;  sr = 70;  sg = 74;  sb = 84; }
  veuTopo = py + h * (1.0f - veuF);
  if (veuF > 0.001f && gfx_home_estilo < 2) {
    GfxRect v = { px, veuTopo, w, h * veuF };
    gfx_rect(v, 0, GFX_BRILHO_TOPO, 0, 1.0f, 0.42f,
             raio / veuF, cr, cg, cb, NV_POSTER_G_VEU_A * a);
  }
  // Sinopse: 1, 2 ou 3 linhas ancoradas na base do card. ESCALA DA PRANCHA
  // (dono, 14/12/2026, "letra mais harmonica"): sinopse no corpo 21/400 e
  // mais apagada, meta 22/600 logo acima, com vao curto — antes as duas linhas
  // tinham o mesmo peso visual e um vao de 46 px entre elas.
  y = py + h - pad - 28.0f * (float)linhas;
  if (!semMeta && ci->sinopse[0])
    txt_bloco_corta(TXT_M6_CORPO, ci->sinopse, sr, sg, sb,
                    px + pad, y, w - pad * 2.0f, 28.0f, 0.72f * a, linhas);
  // Linha de meta: o genero ("Filme · Terror · Suspense") e, ao lado, o selo da
  // classificacao — o mesmo chip do card aberto (desenhaFaixaAberta), na tinta.
  y -= 36.0f;
  yLogo = semMeta ? py + h - pad : y - 18.0f;   // base do logo
  if (!semMeta && ci->genero[0]) {
    // O selo mora a direita do genero, DENTRO do card: o genero cede a largura
    // dele (e ganha reticencias), em vez de empurrar o selo para fora.
    TxtLinha cl = { 0 };
    float gmMax = w - pad * 2.0f;
    if (ci->classificacao[0] && layoutHome() != HOME_LAYOUT_DINAMICA) {   /* sem chip na Dinamica (prancha saEGY) */
      cl = txt_linha(TXT_MINI, ci->classificacao, tr, tg, tb, 255);
      gmMax -= cl.w + 22.0f + 12.0f;
    }
    TxtLinha gm = txt_linha_corta(TXT_M6_LABEL, ci->genero, tr, tg, tb, 255, gmMax);
    txt_desenhar_alpha(gm, px + pad, y, a);
    if (ci->classificacao[0] && layoutHome() != HOME_LAYOUT_DINAMICA) {
      float bw = cl.w + 22.0f, ch = 34.0f, cx = px + pad + gm.w + 12.0f;
      float cy = y + (gm.h - ch) * 0.5f;
      float fr = tk.tintaBranca ? 1.0f : 0.0f;
      gfx_cor((GfxRect){ cx, cy, bw, ch }, 0.24f, fr, fr, fr, 0.18f * a);
      gfx_rect((GfxRect){ cx, cy, bw, ch }, 0, GFX_ANEL, 0, 0.006f, 0,
               0.28f, 1, 1, 1, 0.35f * a);
      txt_desenhar_alpha(cl, cx + 11.0f, cy + (ch - cl.h) * 0.5f, a);
    }
  }
  // Logo: a arte de logo do titulo (logotitulo), rente a linha de meta. Sem
  // logo, o nome em texto NA MESMA CAIXA e na tinta do veu — a caixa e
  // reservada, o card nao pula quando a logo chega.
  logoMaxH = yLogo - (veuTopo + 24.0f);
  if (!temPoster && logoMaxH > 40.0f) {
    const char *uL = logotitulo_url(ci, w - pad * 2.0f);
    GLuint tl = uL ? tex_obter_logo_larg_qualquer(uL, w - pad * 2.0f) : 0;
    float asp = tl ? tex_aspecto(uL) : 0.0f;
    if (tl && asp > 0.01f) {
      float wL = w - pad * 2.0f, hL = wL / asp;
      GfxModo m = tex_marca_escura(uL) ? GFX_MARCA : GFX_TEXTO;
      if (hL > logoMaxH) { hL = logoMaxH; wL = hL * asp; }
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ px + pad, yLogo - hL, wL, hL }, tl, m,
               0, 0, 0, 0.0f, 1, 1, 1, a);
      gfx_tex_aspect_atual = 0.0f;
    } else if (ci->titulo[0]) {
      TxtLinha lt = txt_linha_corta(TXT_CW_TITULO, ci->titulo, tr, tg, tb, 255,
                                    w - pad * 2.0f);
      txt_desenhar_alpha(lt, px + pad, yLogo - lt.h, a);
    }
  }
}

// LINHA DO TEMPO: a faixa dos anos sob os cartazes.
//  - a linha SE DESENHA da esquerda para a direita quando a fileira entra;
//  - o trecho ate o card em foco acende no acento e anda junto com o foco;
//  - um no por cartaz, o ano embaixo so quando muda, um traco na virada de
//    decada; o ano em foco cresce numa pilula;
//  - no cabecalho, ao lado do contador, o ano do foco CONTA ate o novo ("os
//    anos passando"), no acento.
static void desenhaLinhaTempo(int r, float topoFil, float top, float passo, float lw, Uint32 agora, int tituloRtl) {
  const Fileira *fl = &fileiras[r];
  float dt = dtFil(&tempoUlt[r], agora), ar, ag, ab, x0, xN, yl = top + 26.0f, prog, xCab;
  int c, alvo = colunaDaFileira(r), focada = foco.fileira == r && !focoHero, anoAnt = -1;
  if (fl->n < 1) return;
  if (!tempoEntraEm[r]) { tempoEntraEm[r] = agora ? agora : 1; tempoCol[r] = 0.0f; }
  prog = anim_clamp((float)(Uint32)(agora - tempoEntraEm[r]) / 900.0f, 0.0f, 1.0f);
  prog = 1.0f - (1.0f - prog) * (1.0f - prog) * (1.0f - prog);
  tempoCol[r] = anim_mola(tempoCol[r], (float)alvo, dt, NV_MOLA_FOCO);
  ajustes_acento(&ar, &ag, &ab);
#define XCOL(k) (homeConteudoX() + (k) * passo - scrollX[r] + lw * 0.5f + bordaX(r))
  x0 = XCOL(0.0f); xN = XCOL((float)(fl->n - 1));
  if (fl->n == 1) xN = x0 + lw;
  { float xf = x0 + (xN - x0) * prog;
    gfx_cor((GfxRect){ fileiraTelaX(r, x0, xf - x0), yl - 1.0f, xf - x0, 2.0f }, 0.5f, 1, 1, 1, 0.22f);
    xCab = XCOL(tempoCol[r]);
    if (xCab > xf) xCab = xf;
    gfx_cor((GfxRect){ fileiraTelaX(r, x0, xCab - x0), yl - 2.0f, xCab - x0, 4.0f }, 0.5f, ar, ag, ab, focada ? 0.95f : 0.55f);
    for (c = 0; c < fl->n; c++) {
      const CatItem *it = cat_item_exato(fileiraItemIndice(fl, c));
      float x = XCOL((float)c), d;
      int ano = it ? nv_ano_meta(it->meta) : 0, esta = c == alvo && focada;
      if (x > xf + 1.0f) { anoAnt = ano; continue; }
      x = fileiraTelaX(r, x, 0);
      if (x < -60.0f || x > NV_TELA_W + 60.0f) { anoAnt = ano; continue; }
      // Sem o traco de decada (prancha j5dc5; dono, 14/12/2026).
      d = esta ? 18.0f : 10.0f;
      if ((float)c <= tempoCol[r] + 0.01f) gfx_cor((GfxRect){ x - d * 0.5f, yl - d * 0.5f, d, d }, 0.5f, ar, ag, ab, 1.0f);
      else gfx_cor((GfxRect){ x - d * 0.5f, yl - d * 0.5f, d, d }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_8C919E), 1.0f);
      if (esta) gfx_rect((GfxRect){ x - 18.0f, yl - 18.0f, 36.0f, 36.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ar, ag, ab, 0.35f);
      if (ano && (ano != anoAnt || esta)) {
        char s[8]; snprintf(s, sizeof s, "%d", ano);
        if (esta) {
          // Pilula cinza translucida com o ano em branco (prancha j5dc5;
          // dono, 14/12/2026), e nao o realce cheio.
          TxtLinha t = txt_linha(TXT_HERO_META, s, 243, 242, 239, 255);
          GfxRect p = { x - t.w * 0.5f - 14.0f, yl + 16.0f, t.w + 28.0f, t.h + 8.0f };
          gfx_cor(p, 0.5f, 1, 1, 1, 0.16f);
          txt_desenhar(t, p.x + 14.0f, p.y + 4.0f);
        } else {
          TxtLinha t = txt_linha(TXT_CAPTION, s, 170, 176, 188, 255);
          txt_desenhar(t, x - t.w * 0.5f, yl + 18.0f);
        }
      }
      anoAnt = ano;
    } }
#undef XCOL
  // O CONTADOR: o ano do foco, contando de um ano ao outro pela mola.
  { const CatItem *it = cat_item_exato(fileiraItemIndice(fl, alvo));
    int ano = it ? nv_ano_meta(it->meta) : 0;
    if (ano) {
      char s[8]; TxtLinha t;
      if (tempoAno[r] < 1000.0f) tempoAno[r] = (float)ano;
      tempoAno[r] = anim_mola(tempoAno[r], (float)ano, dt, NV_MOLA_FOCO * 0.6f);
      snprintf(s, sizeof s, "%d", (int)(tempoAno[r] + 0.5f));
      t = txt_linha(TXT_ROW_TITULO, s, 255, 255, 255, 255);
      const float x = NV_TELA_W - ANC(NV_HOME_SAFE_RIGHT) - 150.0f - t.w;
      if (focada) txt_desenhar_tom(t, tituloRtl ? fileiraTelaX(r, x, t.w) : x, topoFil, ar, ag, ab, 1);
    } }
}

// A pilha do ranking empilhado: ate seis cartazes num card so. `s` e a escala
// da previa (1 na fileira).
static float pilhaFoco;   // mola do grupo que desenhaPilha pinta (estudo cristal)
static void desenhaPilha(const Fileira *f, int coluna, int stackN, float px, float py, float h, float s) {
  // GRUPO DO TOP 10 (prancha hSVrI; dono, 14/12/2026): cada cartao e um painel
  // escuro com ate tres cartazes em leque e a pilula "1–3 TOP 10" embaixo.
  // `coluna` e o GRUPO; os cartazes sao os itens 3*coluna .. 3*coluna+2.
  if (telefoneui_ativo()) s = fminf(s, h / alturaDe(FILEIRA_TOP10));
  s *= gfx_poster_k();
  const float w = larguraDe(FILEIRA_TOP10) * (s / gfx_poster_k());
  const GfxRect painel = { px, py, w, h };
  const char *paF = gfx_home_estilo >= 2 ? arte_por_identidade(fileiraItemIndice(f, coluna * 3), 1) : NULL;
  GLuint txF = paF ? tex_obter_larg(paF, w) : 0;
  if (txF) {
    if (pilhaFoco > 0.01f) gfx_vidro_elevacao(painel, pilhaFoco, 1.0f);
    gfx_cristal(painel, txF, tex_aspecto(paF), 18.0f / h, pilhaFoco, 0.0f, 2.0f, 0.3f, 0.0f, 1.0f);
  } else {
  gfx_cor(painel, 18.0f / h, GFX_TOK_RGB(NV_C_HOME21_C_121316), 0.94f);
  gfx_anel(painel, 18.0f / h, 1.0f, 1, 1, 1, 0.06f);
  }
  int ini = coluna * 3, fim = ini + 3;
  if (fim > stackN) fim = stackN;
  const float ph = h - 96.0f * s, pw = ph * 2.0f / 3.0f, passoP = 62.0f * s;
  for (int k = fim - 1; k >= ini; k--) {   // o primeiro por cima
    const CatItem *it = cat_item_exato(fileiraItemIndice(f, k)); if (!it) continue;
    GfxRect pr = { px + 14.0f * s + (float)(k - ini) * passoP, py + 14.0f * s, pw, ph };
    const char *pa = arte_por_formato(it, 0);
    GLuint tx = pa ? tex_obter_larg(pa, pw) : 0;
    if (tx) { gfx_tex_aspect_atual = tex_aspecto(pa); gfx_rect(pr, tx, GFX_CARD, 0, 0, 0, 10.0f / ph, 1, 1, 1, 1); gfx_tex_aspect_atual = 0; }
    else desenhaArteAusente(pr, 10.0f / ph, it, 1);
  }
  { char num[16];
    if (fim - ini > 1) snprintf(num, sizeof num, "%d\xe2\x80\x93%d", ini + 1, fim);
    else snprintf(num, sizeof num, "%d", ini + 1);
    TxtLinha ln = txt_linha(TXT_M6_LABEL, num, 0xF3, 0xF2, 0xEF, 255);
    TxtLinha lr = txt_linha(TXT_M6_CAP_FORTE, "TOP 10", 0xB4, 0xB3, 0xAF, 255);
    float pilW = 16.0f + ln.w + 8.0f + lr.w + 16.0f, pilH = ln.h + 10.0f;
    GfxRect pil = { px + 14.0f * s, py + h - 14.0f * s - pilH, pilW, pilH };
    gfx_cor(pil, 0.5f, 1, 1, 1, 0.08f);
    txt_desenhar(ln, pil.x + 16.0f, pil.y + 5.0f);
    txt_desenhar(lr, pil.x + 16.0f + ln.w + 8.0f, pil.y + 5.0f + (ln.h - lr.h) * 0.6f); }
}

// A arte do cartao (ou o esqueleto / "arte indisponivel" sem ela). `varre` e a
// luz do foco; 0 fora do cartao em foco.
// 1 enquanto o pintarCartao desenha a arte POR CIMA do trailer (No card): o
// esqueleto opaco de baixo taparia o furo.
static int arteSobreTrailer;
static void desenhaArteCard(GfxRect card, TipoFileira tipo, const char *caminho, GLuint t,
                            const CatItem *cItem, float f, float raio, float aArte,
                            float varre) {
  if (t && home_proximo_desfocar(cItem, caminho)) t = gfx_desfocado(t, caminho);
  if (t) {
    // SEM PARALAXE OSCILANTE no card focado.
    //
    // Havia aqui um sen/cos do relogio deslocando a arte do card em
    // foco para sempre — um "respirar" estilo tvOS. A referencia NAO
    // tem isso, e a prova e direta: o screenrecord do aparelho so
    // escreve quadro quando algo muda na tela, e depois de a navegacao
    // assentar ele ficou 1,8 s e 2,4 s SEM EMITIR UM UNICO QUADRO, em
    // duas gravacoes diferentes. Tela parada de verdade, nao "quase".
    //
    // Alem de nao existir la, era o pior tipo de animacao para esta
    // GPU: obrigava a redesenhar a fileira inteira em todo quadro para
    // sempre, e o custo dominante aqui e fill rate.
    // A variante 4:3 deve ocupar a moldura inteira. GFX_CARD tem um
    // fallback contain para posters servidos por catálogos deitados;
    // aqui a forma já foi escolhida como editorial, então o recorte
    // cover é intencional e fica limitado a esta opção.
    // "RETOMAR AGORA" (680x178, ~3,8:1) TAMBEM: o fallback contain do
    // GFX_CARD dispara com a moldura 25% fora da arte, e qualquer arte (fundo
    // 16:9 ou cartaz) ficava no meio do card com faixas cinza dos lados (dono,
    // 03/10: "tem que colocar uma imagem cropada para preencher tudo").
    gfx_card_forcar_cover_atual = (tipo == FILEIRA_DESTAQUE_QUADRADO ||
                                   tipo == FILEIRA_RETORNO ||
                                   tipo == FILEIRA_HEROI ||
                                   tipo == FILEIRA_POSTER_GRANDE) ? 1.0f
                                   : gfx_card_forcar_cover_atual;   // o cartao no meio da abertura (cartaoCobre)
    gfx_tex_aspect_atual = tex_aspecto(caminho);
    // O esqueleto fica por baixo so enquanto a arte esvanece: um
    // desenho do tamanho do card por ~220 ms, e depois nenhum.
    if (aArte < 0.999f && !arteSobreTrailer)
      gfx_cor(card, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G,
              NV_COR_ESQUELETO_B, 1.0f);
    if (gfx_home_estilo >= 2) {
      // O fosco comeca onde o veu escuro de antes comecava.
      float base = 0.0f, lado = 0.0f, fr = 0.0f;
      for (int i = 0; i < 4; i += 2)
        if (gfx_veu_card_atual[i] > 0.0f) fr = fmaxf(fr, gfx_veu_card_atual[i] * fminf(1.0f, gfx_veu_card_atual[i + 1] / 0.6f));
      if (fr > 0.01f) base = 1.0f - fr * 0.88f;
      if (tipo == FILEIRA_POSTER_GRANDE) base = 1.0f - NV_POSTER_G_VEU_F * 0.95f;
      if (tipo == FILEIRA_HEROI) { base = 0.0f; lado = 0.62f; }
      gfx_cristal(card, t, tex_aspecto(caminho), raio, f, base, lado, 0.30f, varre, aArte);
      if (aArte >= 0.999f) gfx_mascara_opaca(card, raio * card.h);
    } else {
    gfx_varre_atual = varre;
    gfx_rect(card, t, GFX_CARD, f, 0.0f, 0.0f,
             raio, 0, 0, 0, aArte);
    // Cartaz assentado e opaco: o fundo adiado nao precisa ser pintado
    // embaixo dele (gfx_mascara_opaca; no-op fora do regime).
    if (aArte >= 0.999f) gfx_mascara_opaca(card, raio * card.h);
    }
    gfx_varre_atual = 0.0f;
    gfx_tex_aspect_atual = 0.0f;
    gfx_card_forcar_cover_atual = 0.0f;
  } else {
    // CARD SEM ARTE: superficie SOLIDA e visivel, nao o vazio.
    //
    // Aqui era #242429 (0.14,0.14,0.16) — MEDIDO contra o fundo que
    // havia entao, #252629: diferenca de (1,2,0), contraste 1,0:1. O
    // card existia e era literalmente invisivel, e essa foi a origem da
    // queixa "nao aparecem todos os posteres". Eles apareciam, do tom
    // exato do fundo, e o unico sinal era o anel de foco em volta de um
    // retangulo vazio — que le como QUEBRADO, nao como carregando.
    //
    // A referencia usa #2C2C2C sobre #0D0D0D: luminancia ~22x a do
    // fundo, impossivel nao ver.
    //
    // CARREGANDO NAO E INDISPONIVEL. Enquanto o cache nao disse que a
    // arte falhou, o card mostra o esqueleto com a luz passando e o
    // nome; "Arte indisponivel" fica para quando ela nao vem mesmo.
    if (caminho && !tex_falhou(caminho)) desenhaCarregando(card, raio, cItem);
    else desenhaArteAusente(card, raio, cItem, 1.0f);
  }
}

// O veu da legenda do cartaz DEITADO: 1 e a fracao em `fVeu` se este card leva
// (as mesmas condicoes de desenhaRotuloCard, que o desenha). Separado para o
// laco da fileira saber o veu ANTES da arte (veusDoCard).
static int veuRotulo(const CatItem *cItem, TipoFileira tipo, int deitado, float *fVeu) {
  if (tipo == FILEIRA_CONTINUE || tipo == FILEIRA_RETORNO || editorial(tipo) ||
      !(ajustes_rotulos_poster() || tipo == FILEIRA_LARGA) || !cItem ||
      !deitado || !cItem->titulo[0]) return 0;
  *fVeu = tipo == FILEIRA_LARGA ? NV_DIN_LARGA_VEU : NV_LAND_VEU;
  return 1;
}
#define NV_ROTULO_VEU_A 0.86f

// OS VEUS DA BASE VAO DENTRO DA ARTE (gfx.h, gfx_veu_card_atual). Fotos do dono
// (01/10/2026): "o card da fileira ta com o overlay sobrando um pouco na borda
// inferior". MEDIDO em homelayouts_shot: a arte e o veu, cada um com a sua
// cobertura de borda, no pixel da borda deixavam a arte com menos da metade
// do veu — a ultima linha do card saia MAIS CLARA que a de cima (45 contra 37
// num card aberto sobre fundo 6), um fio da arte por baixo do veu, que na TV
// (720p esticada para o painel) vira traco. Com o veu no mesmo fragmento a
// arte e escurecida inteira e so depois a borda recorta. As condicoes sao as
// de quem desenha cada legenda; gfx_veu_base pula so o veu que estiver aqui.
// `comCw`: o card leva o conteudo de continuar_desenhar (so o laco da home).
static void veusDoCard(const CatItem *cItem, TipoFileira tipo, int deitado, float abre,
                       int comCw) {
  float fVeu;
  if (veuRotulo(cItem, tipo, deitado, &fVeu)) gfx_veu_card_por(fVeu, NV_ROTULO_VEU_A);
  if (comCw && (tipo == FILEIRA_CONTINUE || tipo == FILEIRA_RETORNO) && cItem)
    gfx_veu_card_por(NV_CW_VEU_F, NV_CW_VEU_A);
  if (abre > 0.01f && cItem) gfx_veu_card_por(NV_ABERTA_VEU_F, NV_ABERTA_VEU_A * abre);
  if (editorial(tipo)) gfx_veu_card_por(NV_EDITORIAL_VEU_F, NV_EDITORIAL_VEU_A);
}

// A legenda do cartaz (dentro do deitado, abaixo do cartaz em pe).
static void desenhaRotuloCard(const CatItem *cItem, TipoFileira tipo, int deitado,
                              int rotuloFora, float px, float py, float w, float h,
                              float raio) {
  if (tipo != FILEIRA_CONTINUE && tipo != FILEIRA_RETORNO && !editorial(tipo) &&
      (ajustes_rotulos_poster() || tipo == FILEIRA_LARGA || tipo == FILEIRA_HEROI_DIVIDIDO) && cItem) {
    const char *nome = cItem->titulo[0] ? cItem->titulo : NULL;
    const char *sub  = cItem->genero[0] ? cItem->genero : NULL;
    if (deitado && nome) {
      // VEU SO VERTICAL, que chega a ZERO no topo do retangulo. Era o
      // GFX_VEU (base + ESQUERDA): a rampa da esquerda ja vale 0,78 no
      // alto do retangulo, e o que se via era uma placa escura de canto
      // arredondado no meio da arte — degrau duro, com canto. O raio vai
      // convertido para a altura DESTE retangulo (o shader mede o raio
      // pela altura), senao o canto de baixo do veu fica mais fechado
      // que o do cartaz e o escuro vaza pela curva. Mesmo retangulo,
      // mesmo fill de antes.
      // gfx_veu_base e o mesmo retangulo, o mesmo raio e o mesmo fill; com a
      // arte na tela ele ja saiu dentro dela (veusDoCard) e aqui nao repete.
      const int larga = tipo == FILEIRA_LARGA;
      const float fVeu = larga ? NV_DIN_LARGA_VEU : NV_LAND_VEU;
      gfx_veu_base((GfxRect){ px, py, w, h }, raio, fVeu, NV_ROTULO_VEU_A);
      float maxW = w * NV_LAND_COPY_MAXW;
      float bx = px + (larga ? NV_DIN_LARGA_PAD : NV_LAND_COPY_PAD);
      float base = larga ? NV_DIN_LARGA_PAD - 4.0f : NV_LAND_COPY_BASE;
      // A faixa da Dinamica e cartao de LER do sofa: nome no corpo de
      // botao (25) e a linha de baixo em legenda (21), e nao os 22/15
      // do cartaz deitado da Moderna, que vem do web.
      // DEITADO DA PRANCHA (S5TLuy; dono, 14/12/2026): na faixa da Dinamica a
      // logo do titulo (ou o nome em 25/600), sem a linha de genero.
      if (larga) {
        const char *uL = logotitulo_url(cItem, maxW);
        GLuint tl = uL ? tex_obter_logo_larg_qualquer(uL, maxW) : 0;
        float asp = tl ? tex_aspecto(uL) : 0.0f;
        if (tl && asp > 0.01f) {
          float hL = h * 0.26f, wL = hL * asp;
          if (wL > maxW) { wL = maxW; hL = wL / asp; }
          gfx_tex_aspect_atual = 0.0f;
          gfx_rect((GfxRect){ bx, py + h - base - hL, wL, hL }, tl,
                   tex_marca_escura(uL) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, 1.0f);
          return;
        }
        TxtLinha tt = txt_linha_corta(TXT_DET_BOTAO, nome, 245, 246, 250, 255, maxW);
        txt_desenhar_alpha(tt, bx, py + h - base - tt.h, 0.98f);
        return;
      }
      TxtLinha tn = txt_linha_corta(larga ? TXT_BODY : TXT_CAPTION, nome,
                                    245, 246, 250, 255, maxW);
      if (sub) {
        TxtLinha ts = txt_linha_corta(larga ? TXT_CAPTION2 : TXT_MINI, sub,
                                      200, 202, 210, 255, maxW);
        txt_desenhar_alpha(ts, bx, py + h - base - ts.h, 0.85f);
        txt_desenhar_alpha(tn, bx,
                           py + h - base - ts.h - (larga ? 2.0f : 4.0f) - tn.h, 0.98f);
      } else {
        txt_desenhar_alpha(tn, bx, py + h - base - tn.h, 0.98f);
      }
    } else if (tipo == FILEIRA_HEROI_DIVIDIDO) {
      char l[64]; const char *e = strstr(cItem->meta, " \xc2\xb7 ");
      int nota = imdbnota_obter(cItem->imdb, cItem->nota, !strcmp(cItem->tipo, "series"));
      size_t n = e ? (size_t)(e - cItem->meta) : strlen(cItem->meta);
      if (n > 12) n = 12;
      snprintf(l, sizeof l, "%.*s%s", (int)n, cItem->meta, n && nota > 0 ? " · " : "");
      float bw = badge_imdb_largura(nota), by = py + h + 18.0f;
      TxtLinha year = txt_linha_corta(TXT_CAPTION2, l, 218,222,232,255, fmaxf(0, w - bw - 8));
      float bh = fmaxf(34.0f, year.h);
      if (l[0]) txt_desenhar(year, px, by + (bh - year.h) * 0.5f);
      if (nota > 0 && bw <= w)
        badge_imdb(px + (l[0] ? year.w + 8 : 0), by + (bh - BADGE_H) * 0.5f, nota, 0, 1);
    } else if (rotuloFora && nome) {
      float bx = px + NV_POSTER_COPY_PADX;
      float by = py + h + NV_POSTER_COPY_PADT;
      float maxW = w - NV_POSTER_COPY_PADX * 2.0f;
      // 16/500 e 13/400 rgba(255,255,255,.7) — os corpos de
      // .home-poster-title e .home-poster-subtitle.
      TxtLinha tn = txt_linha_corta(TXT_CAPTION2, nome, 245, 246, 250, 255, maxW);
      txt_desenhar_alpha(tn, bx, by, 0.98f);
      if (sub) {
        TxtLinha ts = txt_linha_corta(TXT_MINI, sub, 255, 255, 255, 255, maxW);
        txt_desenhar_alpha(ts, bx, by + tn.h + 2.0f, 0.70f);
      }
    }
  }
}

// O numero pequeno do ranking empilhado aberto, sobre o canto do cartaz.
static void desenhaRankPequeno(int pos, float px, float py, float h) {
  char rank[8];snprintf(rank,sizeof rank,"%d",pos);
  TxtLinha number=txt_linha(TXT_RANK,rank,240,241,245,255);
  TxtLinha ink=txt_linha(TXT_RANK,rank,16,17,20,255);
  float nx=px-12,ny=py+h-number.h-8;
  for(int dx=-2;dx<=2;dx+=2)for(int dy=-2;dy<=2;dy+=2)
    txt_desenhar(number,nx+dx,ny+dy);
  txt_desenhar(ink,nx,ny);
}

// O que o cartao editorial (destaque, colecao, servico, 4:3) leva DENTRO da
// arte: veu na base, logo ou nome, genero, nota.
static void desenhaEditorialCard(const CatItem *cItem, TipoFileira tipo, float px, float py,
                                 float w, float h, float raio) {
  // Base e nao cartao inteiro: logo, nome e genero moram no terco de
  // baixo. O GFX_VEU inteiro era 1,18 tela na "AI for you" e a C9
  // parada nela ficava a 48 fps; sem ele, 60 (29/09).
  gfx_veu_base((GfxRect){ px, py, w, h }, raio, NV_EDITORIAL_VEU_F, NV_EDITORIAL_VEU_A);


  // Logo do titulo, como no aparelho: cada producao tem tipografia
  // propria, e escrever o nome com a fonte da interface apaga isso.
  const CatItem *ci = cItem;
  const char *urlCl = ci ? artehero_logo_sessao_larg(ci, w * .65f) : NULL;
  GLuint tlogo = urlCl ? tex_obter_logo_larg(urlCl, w * .65f) : 0;
  // Sem dado, sem texto — nao a lista de demonstracao que ficava
  // aqui e carimbava nome e genero de outro titulo no card.
  const char *nome   = (ci && ci->titulo[0]) ? ci->titulo : NULL;
  // "Mostrar genero no destaque" desligado: so arte e logo no DESTAQUE —
  // a linha de baixo inteira (genero, IMDb, classificacao) sai. As
  // fileiras COLECAO/SERVICO/SOCIAL nao sao destaque e ficam como estao.
  const int semMeta = (tipo == FILEIRA_DESTAQUE || tipo == FILEIRA_DESTAQUE_QUADRADO)
                    && !ajustes_hero_genero();
  const char *genero = semMeta ? NULL
                      : (ci && ci->genero[0]) ? ci->genero
                      : ci ? i18n(!strcmp(ci->tipo, "series") ? "Série" : "Filme") : NULL;
  // DEITADO GRANDE DA PRANCHA (XbYhu; dono, 14/12/2026): a linha leva
  // genero + ano/duracao (o `meta` do catalogo) e nao o selo IMDb.
  char gm[256];
  if (genero && ci && ci->meta[0] && layoutHome() == HOME_LAYOUT_DINAMICA) {
    snprintf(gm, sizeof gm, "%s \xc2\xb7 %s", genero, ci->meta);
    genero = gm;
  }
  TxtLinha tg = genero
              ? txt_linha_corta(TXT_HERO_META, genero, 226, 228, 233, 255, w - 64)
              : (TxtLinha){ 0, 0, 0 };

  float pad = (tipo == FILEIRA_DESTAQUE || tipo == FILEIRA_DESTAQUE_QUADRADO)
            ? 28.0f : 22.0f;
  float base = py + h - pad;
  // 4:3 DA DINAMICA: uma linha de sinopse sob a meta (prancha gsxtH; dono,
  // 14/12/2026). A meta e a logo sobem o que ela ocupa.
  if (tipo == FILEIRA_DESTAQUE_QUADRADO && layoutHome() == HOME_LAYOUT_DINAMICA &&
      !semMeta && ci && ci->sinopse[0]) {
    TxtLinha ts = txt_linha_corta(TXT_M6_CORPO, ci->sinopse, 218, 222, 232, 255, w - pad * 2);
    txt_desenhar_alpha(ts, px + pad, base - ts.h, 0.72f);
    base -= ts.h + 8.0f;
  }
  float yMeta = base - tg.h;
  float hTit;
  // PADRAO E DINAMICA SEGUEM A HOME ORIGINAL DO NUVIO (captura do
  // dono, 29/09): o logo do titulo GRANDE no canto de baixo (~28% da
  // altura do cartao, contra os 22% da Moderna) e, sem logo, o nome
  // em Bold de titulo, nao no corpo do card de Continuar. A Moderna
  // fica como estava (baseline byte a byte de homelayouts_shot).
  const int orig = layoutHome() != HOME_LAYOUT_MODERNA && tipo == FILEIRA_DESTAQUE;
  if (tlogo) {
    float ap = tex_aspecto(urlCl);
    if (ap <= 0.0f) ap = 4.0f;
    hTit = h * (orig ? .28f : .22f);
    float wTit = hTit * ap, maxW = w * (orig ? .55f : .65f);
    if (wTit > maxW) { wTit = maxW; hTit = wTit / ap; }
    GfxRect rl = { px + pad, yMeta - hTit - 10.0f, wTit, hTit };
    gfx_tex_aspect_atual = 0.0f;
    { GfxModo m = tex_marca_escura(urlCl) ? GFX_MARCA : GFX_TEXTO;
    gfx_rect(rl, tlogo, m, 0, 0, 0, 0.0f, 1, 1, 1, 1.0f); }
  } else if (nome) {
    TxtLinha tn = txt_linha_corta(orig ? TXT_TITULO3 : TXT_CW_TITULO, nome,
                                  245, 246, 249, 255, w - pad*2);
    hTit = (float)tn.h;
    txt_desenhar(tn, px + pad, yMeta - hTit - (orig ? 6.0f : 10.0f));
  } else {
    hTit = 0.0f;
  }
  if (genero) txt_desenhar(tg, px + pad, yMeta);

  // A LINHA DE BAIXO DA HOME ORIGINAL e "tipo · genero · nota": a nota
  // entra com o selo IMDb que o app usa em toda tela (hero, card de
  // Continuar, faixa do card aberto), e nao com uma estrela solta —
  // um so vocabulario de nota. Com o selo, a classificacao etaria sai
  // da linha (a referencia nao a tem); sem nota atribuivel ao IMDb
  // (sem ID, ou `tmdb:` sem vínculo IMDb verificado), a classificacao volta como antes.
  int notaFeita = 0;
  int imdbRating = 0;   /* prancha XbYhu: sem selo IMDb no deitado grande (dono, 14/12/2026) */
  if (imdbRating > 0) {
    float bx = px + pad + tg.w + (genero ? 14.0f : 0.0f);
    if (bx + badge_imdb_largura(imdbRating) < px + w - pad) {
      badge_imdb(bx, yMeta + (tg.h - BADGE_H) * 0.5f, imdbRating, 0, 1.0f);
      notaFeita = 1;
    }
  }

  // Selo etario vermelho, a direita da linha de genero. SO COM VALOR:
  // o "16" de reserva que estava aqui carimbava uma faixa etaria em
  // todo card sem classificacao, e o selo vermelho tem cara de aviso
  // oficial — e o mesmo defeito do "14" cravado em descoberta.c, so
  // que na home.
  // Dinamica: sem o chip de classificacao (pranchas BdW3F, gsxtH; dono, 14/12/2026).
  if (!notaFeita && !semMeta && ci && ci->classificacao[0] && layoutHome() != HOME_LAYOUT_DINAMICA &&
      tg.w + BADGE_H + 24.0f < w - pad*2) {
    char clas[8];
    snprintf(clas, sizeof clas, "%s%s", (ci->classificacao[0] >= '0' && ci->classificacao[0] <= '9') ? "A" : "", ci->classificacao);
    { float bx = px + pad + tg.w + (genero ? 14.0f : 0.0f);
      badge_desenhar(bx, yMeta + (tg.h - BADGE_H) * 0.5f, clas,
                     BADGE_NEUTRO, 0.95f); }
  }
}

// --- FORWARDS DO CARTAO HEROI E DA REDONDA ----------------------------------

static void desenhaHeroiCard(const CatItem *ci, int completo, const char *texto,
                             const char *caminho, GLuint t, float aArte,
                             float px, float py, float w, float h, float raio,
                             float f, float varre);   // o cartão da fileira Herói (#205)

// --- VITRINE DAS COLECOES (vertudo.c) -------------------------------------------
// A exibicao "Vitrine" de uma colecao e a Home em miniatura: destaque no alto e
// fileiras abaixo. Os itens dela NAO estao no catalogo global (vieram da pagina
// que so a colecao leu), entao as pecas da Home que dependiam de um indice do
// catalogo ganham aqui uma porta que recebe o CatItem direto. Nada novo e
// desenhado: e a mesma arte do destaque (arte_hero_do_item), o mesmo bloco de
// texto (desenhaCopiaHero) e o mesmo cartaz de fileira (desenhaArteCard,
// veusDoCard, desenhaRotuloCard).
// O destaque segue o layout da Home (Moderna, Padrao, Dinamica), parado: a
// Vitrine nao rola o destaque, as fileiras e que sobem por baixo dele. No
// telefone fica a Moderna (a forma compacta dos outros depende da rolagem).
int home_vitrine_layout(void) {
  return homeRetratoTelefone() || heroCompactoTelefone() ? HOME_LAYOUT_MODERNA : layoutHome();
}
// Topo do titulo da primeira fileira; `filH` = altura de uma fileira inteira.
// Padrao: rente ao banner, como na Home. Dinamica: a fileira em foco no pe da
// tela, embaixo da arte inteira (a da Home com o foco no destaque).
float home_vitrine_topo(float filH) {
  switch (home_vitrine_layout()) {
    case HOME_LAYOUT_PADRAO:   return NV_PAD_TOPO_FIL;
    case HOME_LAYOUT_DINAMICA: return NV_TELA_H - filH;
    default:                   return ANC(NV_SHELF_TOP);
  }
}
void home_vitrine_medida(float *w, float *h, float *passo, float *rotH, int redonda) {
  TipoFileira tipo = redonda ? FILEIRA_REDONDA : FILEIRA_NORMAL;
  *w = larguraDe(tipo); *h = alturaDe(tipo);
  *passo = *w + gapDe(tipo);
  *rotH = temRotulo(tipo) ? NV_POSTER_COPY_H : 0.0f;
}
// 1 quando a arte do destaque do item ja esta decodificada (e pede o decode).
int home_vitrine_arte_pronta(const CatItem *ci) {
  const char *a = ci ? arte_hero_do_item(ci) : NULL;
  return !a || !a[0] || tex_obter_hero(a) != 0 || tex_falhou(a);
}
// A arte do destaque em tela cheia (a mesma camada da Home Moderna com o fundo
// cheio). 1 se desenhou.
int home_vitrine_arte(const CatItem *ci, float alfa) {
  const char *a = ci ? arte_hero_do_item(ci) : NULL;
  int lay = home_vitrine_layout();
  GfxRect r = { 0, 0, NV_TELA_W, ANC(NV_HERO_CHEIO_H) };
  if (!a || !a[0] || alfa <= 0.004f) return 0;
  if (lay == HOME_LAYOUT_MODERNA) return desenhaArteHero(r, GFX_HERO_CHEIO, ci, a, alfa, 0.0f);
  if (lay == HOME_LAYOUT_PADRAO) r = (GfxRect){ 0, ANC(NV_PAD_BANNER_Y), NV_TELA_W, ANC(NV_PAD_BANNER_H) };
  else r.h = ANC(NV_DIN_ARTE_H);
  heroVeuLayout(lay, r.h);
  return desenhaArteHero(r, GFX_VITRINE, ci, a, alfa, 0.0f);
}
// Logo, meta, selos e sinopse do titulo, ancorados acima das fileiras.
// `topo` = home_vitrine_topo; o bloco usa o logo e a largura do layout e nunca
// sobe alem de `teto` (o fim do cabecalho da colecao). Devolve o topo do bloco.
// Sem botao na Vitrine: o logo nao reserva a vaga dele.
float home_vitrine_texto(const CatItem *ci, float topo, float teto, float alfa) {
  int lay = home_vitrine_layout();
  float base = topo - NV_HERO_COPY_GAP - 24.0f;
  float logoH = lay == HOME_LAYOUT_PADRAO ? NV_PAD_LOGO_H : lay == HOME_LAYOUT_DINAMICA ? NV_DIN_LOGO_H : 150.0f;
  float sinW = lay == HOME_LAYOUT_PADRAO ? NV_PAD_SIN_W : lay == HOME_LAYOUT_DINAMICA ? 760.0f : NV_HERO_SIN_W;
  if (!ci || alfa <= 0.004f) return teto;
  vitTeto = teto; vitTopoBloco = teto;
  (void)desenhaCopiaHero(ci, 0, ajustes_conteudo_x(), base, lay, lay == HOME_LAYOUT_MODERNA,
                         logoH, homeTextoLargura(sinW), 3, alfa, alfa, 0.0f,
                         0.0f, NV_HOME_HERO_BOTAO_GAP, 0.0f);
  vitTeto = 0.0f;
  return vitTopoBloco;
}
// Um cartaz de fileira normal. `base` e a caixa em repouso (o rotulo fica nela)
// e `card` a caixa com o foco ja aplicado.
void home_vitrine_cartao(const CatItem *ci, GfxRect base, GfxRect card, float alfa, int redonda, float foco) {
  int deitado = ajustes_posteres_deitados();
  const char *cam = arte_por_formato(ci, deitado);
  float raio = raioDe(card.w, card.h), og = gfx_opacidade_grupo;
  GLuint t = cam ? tex_obter_larg(cam, redonda ? base.w : card.w) : 0;
  gfx_opacidade_grupo = alfa;
  if (redonda) {
    desenhaRedonda(ci, t, cam, base, card, foco, NULL);
    gfx_opacidade_grupo = og;
    return;
  }
  gfx_veu_card_limpar();
  if (t) veusDoCard(ci, FILEIRA_NORMAL, deitado, 0.0f, 0);
  desenhaArteCard(card, FILEIRA_NORMAL, cam, t, ci, 0.0f, raio, 1.0f, 0.0f);
  if (t) gfx_veu_na_arte = 1; else gfx_veu_card_limpar();
  desenhaRotuloCard(ci, FILEIRA_NORMAL, deitado, temRotulo(FILEIRA_NORMAL),
                    base.x, base.y, base.w, base.h, raio);
  gfx_veu_card_limpar();
  gfx_opacidade_grupo = og;
}

// O CARTAO FOCADO, PINTADO DE UM LUGAR SO. A home o pinta na fileira e o menu do
// cartaz (ctxmenu.c) o pinta DE NOVO por cima do veu: a mesma funcao, com os
// mesmos parametros, para o cartao nao mudar de arte, recorte, rotulo ou logo
// quando o menu abre (home_cartao_foco_por_cima).
typedef struct {
  int r, c; TipoFileira tipo; const CatItem *cItem; const char *caminho; GLuint t;
  float aArte; int deitado, rotuloFora; float abre, esc, f, px, py, w, h, varre;
  float trailer;   // 0..1: o trailer do modo No card entra por baixo da arte
  const char *caminhoD; GLuint tD; float mist;   // a arte deitada do cartao que abre
} CartaoFoco;
static CartaoFoco cartaoFoco; static float cartaoFocoRaio; static int temCartaoFoco;
static M6Cartao m6Foco; static int m6TemFoco;   // M6: repintado por cima do menu do cartao
// O caminho da arte mora num buffer que o proximo cartao sobrescreve: copia propria.
static char cartaoFocoArte[NV_TEX_URL_MAX], cartaoFocoArteD[NV_TEX_URL_MAX];
// CHIP DE AMIGOS no canto de cima A ESQUERDA do cartaz (amigostitulo.h): ate 2
// rostos + "+N". Fica longe do titulo (embaixo) e do selo "Assistido" (a
// direita): `limiteX` e a borda esquerda desse selo, e o chip encolhe para nao
// passar dela.
static void desenhaChipAmigos(const CatItem *ci, float px, float py, float w, float limiteX, float a) {
  AmigosTitulo at;
  float h = w * 0.17f, m = w * 0.045f;
  if (!ci || !ci->imdb[0] || w < 110.0f) return;
  if (!amigostitulo_obter(ci->imdb, &at)) return;
  if (h < 28.0f) h = 28.0f;
  if (h > 38.0f) h = 38.0f;
  if (m < 8.0f) m = 8.0f;
  if (m > 14.0f) m = 14.0f;
  svd_amigos_chip(px + m, py + m, h, limiteX - 6.0f - (px + m), &at, a);
}

// Fileira redonda: disco com anel de foco que segue a curva, foto cortada no alto
// (o pacote do Xperience traz o nome assado nos ~20% de baixo; fora do disco) e
// o nome centrado embaixo.
static void desenhaRedonda(const CatItem *ci, GLuint t, const char *caminho,
                           GfxRect base, GfxRect disco, float f, const char *nome) {
  if (f > 0.01f && layout_desktop_ativo() && !ponteiro_mouse()) foco_anel(disco, .5f, f, 1.0f);
  gfx_rect(disco, 0, GFX_DISCO, 0, 0, 0, 0, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G,
           NV_COR_ESQUELETO_B, 1);
  if (t && !ci && logoRecortado(caminho)) {
    // Streaming (C0fpc): disco claro com o logo inteiro no meio.
    if (!logoClaro(caminho))
      gfx_rect(disco, 0, GFX_DISCO, 0, 0, 0, 0, GFX_TOK_RGB(NV_C_GLASS_FG_88), GFX_TOK_A(NV_C_GLASS_FG_88));
    logoContido((GfxRect){ disco.x + disco.w * 0.195f, disco.y + disco.h * 0.30f, disco.w * 0.61f, disco.h * 0.40f },
                t, tex_aspecto(caminho), 0, 1.0f);
  } else if (t) {
    gfx_tex_aspect_atual = caminho ? tex_aspecto(caminho) : 0.0f;
    // Collection covers stay centered; catalog portraits keep their face crop.
    if (gfx_home_estilo >= 2) {      gfx_cristal(disco, t, gfx_tex_aspect_atual, 0.5f, f, 0, 0, ci ? 0.12f : 0.5f, 0, 1); }
    else
    gfx_rect(disco, t, GFX_AVATAR, 0, 0.0f, ci ? 0.10f : 0.0f, 0, 1, 1, 1, 1);
    gfx_tex_aspect_atual = 0.0f;
  }
  if (ci && ajustes_selo_visto() && cat_visto(ci)) badges_check_cartao(disco, 1, 1.0f);
  if (!nome && ci) nome = ci->titulo;
  if (nome && nome[0]) {
    // Keep truncation and baseline fixed while the shared focus spring grows the photo.
    TxtLinha tn = txt_linha_corta(TXT_CAPTION2, nome, 245, 246, 250, 255, base.w);
    txt_desenhar_alpha(tn, base.x + (base.w - tn.w) * .5f,
                      base.y + base.h + NV_POSTER_COPY_PADT,
                      .65f + .33f * anim_clamp(f, 0, 1));
  }
}

// One metadata baseline for both Hero A rows; reserve the measured badge first.
static float heroiMeta(const CatItem *ci, float x, float y, float w) {
  char linha[256];
  if (!ci) return BADGE_H;
  int nota = imdbnota_obter(ci->imdb, ci->nota, !strcmp(ci->tipo, "series"));
  float bw = badge_imdb_largura(nota);
  snprintf(linha, sizeof linha, "%s%s%s%s", ci->meta,
           ci->meta[0] && ci->genero[0] ? " · " : "", ci->genero,
           nota > 0 && (ci->meta[0] || ci->genero[0]) ? " · " : "");
  TxtLinha m = txt_linha_corta(TXT_CW_META, linha, 218, 222, 232, 255,
                               fmaxf(0.0f, w - bw - 8.0f));
  float h = fmaxf(34.0f, fmaxf(m.h, BADGE_H));
  if (linha[0]) txt_desenhar(m, x, y + (h - m.h) * 0.5f);
  if (nota > 0 && bw <= w)
    badge_imdb(x + (linha[0] ? m.w + 8.0f : 0.0f), y + (h - BADGE_H) * 0.5f, nota, 0, 1);
  return h;
}

// Hero A: ring only, tinted reading veil, logo, metadata and two synopsis lines.
static void desenhaHeroiCard(const CatItem *ci, int completo, const char *texto,
                             const char *caminho, GLuint t, float aArte,
                             float px, float py, float w, float h, float raio,
                             float f, float varre) {
  const float pad = completo ? NV_HEROI_PAD : 32.0f;
  GfxRect card = { px, py, w, h };
  if (f > 0.01f) {
    gfx_vidro_elevacao_sob(card, f, 1.0f, raio * h, t && !arteSobreTrailer ? aArte : 0.0f);
    if (layout_desktop_ativo() && !ponteiro_mouse()) foco_anel(card, raio, f, 1.0f);
  }
  if (completo) {
    CorvivaPaleta p;
    float cr = 0.02f, cg = 0.07f, cb = 0.09f;
    if (caminho) tex_publicar_paleta(caminho);
    if (caminho && corviva_paleta(caminho, &p) && p.ok) {
      cr = p.base[0] * 0.45f; cg = p.base[1] * 0.45f; cb = p.base[2] * 0.45f;
    }
    gfx_card_heroi_veu_atual[0] = cr;
    gfx_card_heroi_veu_atual[1] = cg;
    gfx_card_heroi_veu_atual[2] = cb;
    gfx_card_heroi_veu_atual[3] = 0.95f;
  }
  if (t) gfx_veu_card_por(completo ? NV_HEROI_VEU_F : 0.52f,
                           completo ? NV_HEROI_VEU_A : 0.80f);
  desenhaArteCard(card, FILEIRA_HEROI, caminho, t, ci, f, raio, aArte, varre);
  gfx_card_heroi_veu_atual[3] = 0;
  if (t) gfx_veu_na_arte = 1;
  if (completo && !t)
    gfx_rect(card, 0, GFX_VEU, 0, 1, 0, raio,
             gfx_card_heroi_veu_atual[0], gfx_card_heroi_veu_atual[1],
             gfx_card_heroi_veu_atual[2], 0.95f);
  gfx_veu_base(card, raio, completo ? NV_HEROI_VEU_F : 0.52f,
               completo ? NV_HEROI_VEU_A : 0.80f);
  gfx_veu_card_limpar();
  float tw = fminf(760.0f, w - pad * 2.0f);
  float base = py + h - (completo ? 44.0f : 30.0f);
  if (completo) {
    float bloco = texto && texto[0]
      ? sinopse_bloco_corta(TXT_DET_SIN, texto, 243, 242, 239,
                            px + pad, 0, tw, 36.0f, 0, 2) : 0;
    if (bloco > 0) {
      base -= bloco;
      sinopse_bloco_corta(TXT_DET_SIN, texto, 243, 242, 239,
                          px + pad, base, tw, 36.0f, 1, 2);
      base -= 12.0f;
    }
    float mh = fmaxf(34.0f, txt_linha(TXT_CW_META, "2025", 218,222,232,255).h);
    base -= mh;
    heroiMeta(ci, px + pad, base, tw);
    base -= 20.0f;
  }
  const char *urlL = ci ? artehero_logo_sessao_larg(ci, w * NV_HEROI_LOGO_W) : NULL;
  GLuint tl = urlL ? tex_obter_logo_larg(urlL, w * NV_HEROI_LOGO_W) : 0;
  if (tl && tex_aspecto(urlL) > 0) {
    float ap = tex_aspecto(urlL), hL = fminf(96.0f, h * 0.24f), wL = hL * ap;
    float maxW = completo ? tw : w - pad * 2;
    if (wL > maxW) { wL = maxW; hL = wL / ap; }
    gfx_tex_aspect_atual = 0;
    gfx_rect((GfxRect){px + pad, base - hL, wL, hL}, tl,
             tex_marca_escura(urlL) ? GFX_MARCA : GFX_TEXTO, 0,0,0,0,1,1,1,1);
  } else if (ci && ci->titulo[0]) {
    TxtLinha tn = txt_linha_corta(TXT_TITULO3, ci->titulo, 245,246,249,255,tw);
    txt_desenhar(tn, px + pad, base - tn.h);
  }
}

// Split Hero A: logo on art; metadata and two synopsis lines share the caption band.
// The row runs to the screen edge: the last poster is clipped there, not at the margin.
static float divididoDireita(void) {
  return homeRetratoTelefone() ? homeConteudoDireita() : NV_TELA_W;
}
static int divididoItem(int r) { return fileiraItemIndice(&fileiras[r], colunaDaFileira(r)); }
// O cartaz `c` (centro cx, largura w) entra na fila a direita do painel? O que
// ja passou fica atras do painel (pintado depois).
static int divididoCartazVisivel(int r, float cx, float w) {
  return cx + w * 0.5f > homeConteudoX() + bordaX(r) + divPainelW() + NV_DIV_VAO + 0.5f &&
         cx - w * 0.5f < divididoDireita() - 0.5f;
}
static GfxRect divididoPainel(int r, float cardY) {
  return (GfxRect){ fileiraTelaX(r, homeConteudoX() + bordaX(r), divPainelW()), cardY, divPainelW(), divArteH() };
}
// O titulo e o contador ficam com o foco (prancha sa7Fh, 14/12/2026).
static float divididoRotuloAlfa(float k) { (void)k; return 1.0f; }
// Focused: no card; the logo block ends on the text line of the side posters.
static float divididoFimY(float cardY, float yh) {
  return cardY + divArteH() + 18.0f + (fmaxf(34.0f, yh) + yh) * 0.5f;
}
typedef struct { float logoB, meta, ov; } DivBloco;
// ovH is the block advance (lines x leading); the last line ends textH below its top.
static DivBloco divididoBloco(float fim, float ovH, float lead, float textH, float metaH) {
  DivBloco b = { 0, 0, fim - (ovH > 0 ? ovH - lead + textH : 0) };
  b.meta = b.ov - 14.0f - metaH;
  b.logoB = b.meta - 20.0f;
  return b;
}
static GfxRect divididoLogoRect(float x, float bottom, float ap) {
  float w = NV_DIV_LOGO_W, h = w / ap;
  if (h > NV_DIV_LOGO_H) { h = NV_DIV_LOGO_H; w = h * ap; }
  return (GfxRect){ x, bottom - h, w, h };
}
static void desenhaDividido(int r, float cardY) {
  // SPLIT HERO DA PRANCHA (sa7Fh; dono, 14/12/2026): o cartao largo da
  // esquerda existe SEMPRE, com a arte, a logo (ou o nome), a meta e a
  // sinopse — o mesmo painel da M6 (m6_dividido_painel). Antes, com o foco,
  // o cartao sumia e o texto ficava solto no fundo.
  GfxRect p = divididoPainel(r, cardY);
  int idx = divididoItem(r), d;
  const CatItem *ci = cat_item_exato(idx);
  const char *caminho = arte_por_identidade(idx, 1);
  const int em = foco.fileira == r && !focoHero;
  GLuint t = caminho ? tex_obter_larg(caminho, p.w) : 0;
  for (d = -1; d <= 1; d += 2) {
    int c = colunaDaFileira(r) + d;
    if (c >= 0 && c < fileiras[r].n) {
      const char *v = arte_por_identidade(fileiraItemIndice(&fileiras[r], c), 1);
      if (v) (void)tex_lookahead_pedir(v, p.w);
    }
  }
  GLuint lp = 0; float aspL = 0.0f; int escuroL = 0;
  if (ci && ci->logo[0]) {
    const char *u = artehero_logo_sessao_larg(ci, NV_DIV_LOGO_W);
    if (u) { lp = tex_obter_logo_larg(u, NV_DIV_LOGO_W); aspL = tex_aspecto(u); escuroL = tex_marca_escura(u); }
  }
  if (!lp) aspL = 0.0f;
  m6_dividido_painel(p, ci, t, caminho ? tex_aspecto(caminho) : 0.0f, lp, aspL, escuroL, gfx_opacidade_grupo);
  // O foco mora no painel: o poster dele nao e mais desenhado na fila.
  if (em) {
    itemFoco = (HomeItem){ .indice = idx, .rect = p, .arte = caminho,
      .titulo = ci ? ci->titulo : NULL, .genero = ci ? ci->genero : NULL,
      .meta = ci ? ci->meta : NULL };
    publicarItemFoco();
    ancoraFoco = p; temAncoraFoco = 1;
  }
}

static void pintarCartaoBase(const CartaoFoco *k, float raio);
// F-M1 (SENSE.md 18): a fileira que o Sense acabou de criar entra recolhendo,
// rolando, embaralhando e assentando (farolilha_fm1_amostrar). O veu do Sense
// fica atras das capas. Reduzido: dissolve em 200 ms, sem giro nem veu.
static char   fm1Chave[192];
static Uint32 fm1Ini;
static volatile int fm1Pede;
static char   fm1PedeChave[192];
#define FM1_TOTAL_MS (FAROL_FM1_COLLAPSE_MS + FAROL_FM1_ROLL_MS + 760 + 60 * (FAROL_FM1_CARDS - 1) + FAROL_FM1_SETTLE_MS)
void home_fm1_iniciar(const char *chave) {
  if (!chave || !chave[0]) return;
  snprintf(fm1PedeChave, sizeof fm1PedeChave, "%s", chave);
  fm1Pede = 1;
}
static void fm1Consumir(void) {
  if (!fm1Pede) return;
  fm1Pede = 0;
  snprintf(fm1Chave, sizeof fm1Chave, "%s", fm1PedeChave);
  snprintf(fm1FocoPend, sizeof fm1FocoPend, "%s", fm1PedeChave);
  fm1Ini = 0;
}
static void pintarCartao(const CartaoFoco *k, float raio) {
  int red, ms, i;
  fm1Consumir();
  FarolFm1Pose pose;
  CartaoFoco k2;
  if (!fm1Chave[0] || k->r < 0 || k->r >= nFileiras || strcmp(fileiras[k->r].chave, fm1Chave)) {
    pintarCartaoBase(k, raio);
    return;
  }
  Uint32 agora = SDL_GetTicks();
  if (!fm1Ini) fm1Ini = agora ? agora : 1;
  ms = (int)(agora - fm1Ini);
  red = ajustes_animacoes_reduzidas();
  if (ms >= (red ? 2 * FAROL_FM1_REDUCED_FADE_MS : FM1_TOTAL_MS)) {
    fm1Chave[0] = 0; fm1Ini = 0;
    pintarCartaoBase(k, raio);
    return;
  }
  i = k->c < FAROL_FM1_CARDS ? k->c : FAROL_FM1_CARDS - 1;
  farolilha_fm1_amostrar(ms, red, i, &pose);
  k2 = *k;
  // Na fileira RTL os deslocamentos e a rotacao do embaralho espelham como
  // todo o resto da fileira: sem o sinal trocado a coreografia ia contra o
  // espelho da rolagem, e o cartaz inclinava ao contrario da trajetoria.
  const float dxRtl = fileiraRtl(k->r) ? -1.0f : 1.0f;
  { float sx = k->w / 132.0f, sy = k->h / 198.0f;   /* a prancha mede o cartaz em 132x198 */
    float w2 = k->w * pose.scale, h2 = k->h * pose.scale;
    k2.px = k->px + pose.dx * dxRtl * sx + (k->w - w2) * 0.5f;
    k2.py = k->py + pose.dy * sy + (k->h - h2) * 0.5f;
    k2.w = w2; k2.h = h2; }
  if (!red && k->c == 0) {
    /* o veu atras das capas: so enquanto a fileira esta em movimento */
    float env = ms < 300 ? (float)ms / 300.0f : ms > FM1_TOTAL_MS - 400 ? (float)(FM1_TOTAL_MS - ms) / 400.0f : 1.0f;
    GfxRect v = { k->px - 60.0f, k->py + k->h * 0.45f, passoFil(k->r) * 6.0f + 120.0f, k->h * 0.75f };
    gfx_sense_fluxo(v, v.h * 0.5f, (float)agora * 0.0006f, 2, 0.55f * env);
  }
  /* capa velha desconhecida depois da troca: o verso do cartao ate a nova virar */
  if (pose.novaCapaAlpha < 0.999f)
    gfx_cor((GfxRect){ k2.px, k2.py, k2.w, k2.h }, raio, GFX_TOK_RGB(NV_C_HOME21_C_212636),
            (1.0f - pose.novaCapaAlpha) * k->aArte);
  k2.aArte = k->aArte * pose.novaCapaAlpha;
  if (pose.rotDeg != 0.0f) gfx_girar(pose.rotDeg * dxRtl * 0.0174533f, k2.px + k2.w * 0.5f, k2.py + k2.h * 0.5f);
  { float og = gfx_opacidade_grupo;
    gfx_opacidade_grupo = og * (red ? pose.novaCapaAlpha : 1.0f);
    pintarCartaoBase(&k2, raio);
    gfx_opacidade_grupo = og; }
  if (pose.rotDeg != 0.0f) gfx_sem_girar();
}
// NO MEIO DO CAMINHO AS DUAS ARTES ENCHEM O CARTAO. O shader do cartao mostra a
// arte inteira, com faixas, quando ela nao tem a forma dele: enquanto o cartaz
// alarga, isso punha tarjas cinza nos lados de uma arte e em cima da outra. Arte
// de proporcao fora do comum continua como repousa, para nao pular no fim.
static float cartaoCobre(const CartaoFoco *k, const char *arte, int aberta) {
  if (!k->tD || k->abre <= 0.004f || k->abre >= 0.996f) return 0.0f;
  float a = tex_aspecto(arte);
  return (aberta ? a > 1.5f && a < 2.0f : a > 0.55f && a < 0.8f) ? 1.0f : 0.0f;
}
static void pintarCartaoBase(const CartaoFoco *k, float raio) {
  const int r = k->r, c = k->c; const TipoFileira tipo = k->tipo; const CatItem *cItem = k->cItem;
  const char *caminho = k->caminho; const GLuint t = k->t; const float aArte = k->aArte;
  const int deitado = k->deitado, rotuloFora = k->rotuloFora;
  const float abre = k->abre, esc = k->esc, f = k->f, px = k->px, py = k->py, w = k->w, h = k->h;
  const float varreFoco = k->varre;
  if (tipo == FILEIRA_FICHA) {
    desenhaFicha(k->cItem, k->caminho, k->t, k->aArte,
                 (GfxRect){px, py, w, h}, r, c, f);
    return;
  }
  if (tipo == FILEIRA_REDONDA) {
    float d = larguraFil(r);
    GfxRect base = {px + (w - d) * .5f, py + (h - d) * .5f, d, d};
    desenhaRedonda(cItem, t, caminho, base, (GfxRect){px, py, w, h}, f, NULL);
    return;
  }
  // Hero A keeps the curated copy or synopsis; the row heading names its source.
  if (tipo == FILEIRA_HEROI) {
    const char *texto = NULL;
    if (curadoria_ativa() && cItem && heroiCuradoriaIndice() >= 0 &&
        fileiraItemIndice(&fileiras[r], c) == heroiCuradoriaIndice())
      texto = curadoria_texto();
    if (!texto || !texto[0]) texto = cItem ? cItem->sinopse : NULL;
    desenhaHeroiCard(cItem, 1, texto, caminho, t, aArte, px, py, w, h, raio,
                     f, varreFoco);
    return;
  }
          // 2.1: a arte em foco sobe com sombra + escala, sem aro no acento.
          GfxRect card = { px, py, w, h };
          if (f > 0.01f) {
            // Na troca de arte, a segunda textura pode substituir a primeira.
            float alfa = t && k->trailer <= 0.004f ? aArte : 0.0f;
            if (k->tD && k->mist >= 0.999f) alfa *= k->mist;
            gfx_vidro_elevacao_sob(card, f, 1.0f, raio * h, alfa);
          }
          if (layout_desktop_ativo() && f>.01f && !ponteiro_mouse()) foco_anel(card,raio,f,1);
          // TRAILER NO CARTAZ (modo No card): o furo arredondado DEPOIS do anel
          // (que fica inteiro, por fora) e ANTES da arte, que sai com 1 - fade
          // por cima — o video entra por baixo dela, como no destaque. No .tpk o
          // quadro fica encaixado, com barras pretas fora do furo.
          float aArteCard = aArte;
          if (k->trailer > 0.004f) {
            GfxRect v = cartaoVideoRect(card);
#if defined(NV_TPK) && !defined(__EMSCRIPTEN__)
            // The native plane is in screen px; intersect there, then draw in layer px.
            float s = gfx_escala_tela_txt();
            video_tpk_cartao_furo(card.x * s, card.y * s, card.w * s, card.h * s,
                                 &v.x, &v.y, &v.w, &v.h);
            v = (GfxRect){ v.x / s, v.y / s, v.w / s, v.h / s };
#endif
            if (v.x != card.x || v.y != card.y || v.w != card.w || v.h != card.h) {
              gfx_cor(card, raio, 0.0f, 0.0f, 0.0f, 1.0f);
              gfx_furo(v);
            } else gfx_furo_raio(card, raio);
            aArteCard = aArte * (1.0f - k->trailer);
          }
          // CARD SEM ARTE: superficie solida, nao o vazio. Sem isto o card
          // ficava da cor do fundo — MEDIDO: #242429 sobre #252629, diferenca
          // de (1,2,0), contraste 1,0:1. Era literalmente invisivel, e foi a
          // origem da queixa "nao aparecem todos os posteres": eles apareciam,
          // do tom exato do fundo. A referencia desenha #2C2C2C na caixa exata.
          gfx_veu_card_limpar();
          if (t) veusDoCard(cItem, tipo, deitado, abre, 1);
          // Sem arte e com trailer, o "card sem arte" (superficie solida) nao
          // pode tapar o video: o mesmo desenho, com o alfa que sobra.
          arteSobreTrailer = k->trailer > 0.004f;
          gfx_card_forcar_cover_atual = cartaoCobre(k, caminho, 0);
          if ((!arteSobreTrailer || (t && aArteCard > 0.004f)) && (k->mist < 0.999f || !k->tD))
            desenhaArteCard(card, tipo, caminho, t, cItem, f, raio, aArteCard,
                            varreFoco);
          if (k->mist > 0.0f && k->tD && aArteCard * k->mist > 0.004f) {
            const int sobre = arteSobreTrailer;
            arteSobreTrailer = sobre || k->mist < 0.999f;   // por cima do cartaz: sem esqueleto
            if (!t) veusDoCard(cItem, tipo, deitado, abre, 1);
            gfx_card_forcar_cover_atual = cartaoCobre(k, k->caminhoD, 1);
            desenhaArteCard(card, tipo, k->caminhoD, k->tD, cItem, f, raio, aArteCard * k->mist, varreFoco);
            arteSobreTrailer = sobre;
          }
          arteSobreTrailer = 0;
          gfx_card_forcar_cover_atual = 0.0f;
          if (t) gfx_veu_na_arte = 1; else gfx_veu_card_limpar();
          // SOBRE O TRAILER so ficam o anel e o logo do card aberto (o mesmo
          // principio do modo cinema): selos, rotulo, faixa e o resto apagam
          // junto com a arte. gfx_opacidade_grupo e o multiplicador de tudo.
          const float ogCartao = gfx_opacidade_grupo;
          gfx_opacidade_grupo = ogCartao * (1.0f - k->trailer);
          // SELO DE ASSISTIDO: disco branco com um "v" escuro, no canto
          // superior direito do poster. A referencia o tem e nos nao tinhamos
          // indicador nenhum na home — sem ele nao da para varrer uma fileira e
          // ver o que ja foi visto, que e o principal uso da tela.
          //
          // >= 90% e "visto", nao 100%: quase ninguem assiste os creditos, e o
          // proprio player ja arredonda para o fim quando falta menos de um
          // minuto (player_encerrar). Marcar so em 100% deixaria de fora
          // justamente o que acabou de ser assistido.
          //
          // MEDIDO no web (.title-watched-badge, components.css:4744): disco de
          // 34 px a 14 px do canto, fundo na COR DE REALCE (--secondary-color),
          // icone de 28 px em on-secondary. Tamanho FIXO, nao proporcional ao
          // card: era `w * 0.16`, e no card aberto (w ~730) virava um disco de
          // 117 px — a "badge" que o dono fotografou e perguntou o que era.
          //
          // O "v" e o icone check.png (art/icones, com o .svg ao lado), nao
          // dois retangulos: gfx_rect nao gira, e os dois tracos horizontais
          // liam como um traco "—", nao como um check. Nao e o visto.png: esse
          // e um OLHO, o do botao "marcar como visto" do detalhe, e no disco
          // de 34 px virava um olho sobre o poster.
          //
          // O ESTADO E cat_visto (#212), nao mais `progresso >= 90`: o
          // progresso so existe para o que esta pausado, entao filme visto
          // no Trakt (ou marcado pelo menu, que zera o progresso) nunca
          // ganhava o selo. Leitura O(1) por cartaz (hash em catalogo.c),
          // sem pedido de rede: o mapa ja veio no ciclo da descoberta.
          float limiteSelo = px + w;
          if (cItem && tipo != FILEIRA_CONTINUE && tipo != FILEIRA_RETORNO &&
              ajustes_selo_visto() && cat_visto(cItem)) {
            limiteSelo = badges_selo_visto(px, py, w, 1.0f);
          }
          if (cItem && tipo != FILEIRA_CONTINUE && tipo != FILEIRA_RETORNO)
            desenhaChipAmigos(cItem, px, py, w, limiteSelo, aArte);

          // --- posterLabelsEnabled ---------------------------------------
          // Card DEITADO: a legenda vai DENTRO da moldura, sobre um degrade que
          // cobre 54% da altura, com 14 de recuo lateral e 12 da base
          // (.home-poster-landscape-copy). Card EM PE: vai ABAIXO do poster, num
          // bloco de 74 de altura com 8 de padding no topo (.home-poster-copy).
          // A faixa deitada da Dinamica SEMPRE leva o titulo dentro do cartao (a
          // Apple TV nao deixa cartao sem nome), com o rotulo ligado ou nao.
          desenhaRotuloCard(cItem, tipo, deitado, rotuloFora, px, py, w, h, raio);

          // PÔSTER GRANDE: a ficha na base, sobre o veu da cor predominante.
          if (tipo == FILEIRA_POSTER_GRANDE && cItem)
            desenhaPosterGrande(cItem, caminho, px, py, w, h, raio, 1.0f, fileiras[r].fator);

          if(tipo==FILEIRA_TOP10) desenhaRankPequeno(c+1, px, py, h);

          if (tipo == FILEIRA_CONTINUE) continuar_desenhar(cItem, (GfxRect){px, py, w, h}, raio);
          {
            if(layout_desktop_ativo() && ponteiro_ativo() &&
               ponteiro_x()/gfx_escala()>=px && ponteiro_x()/gfx_escala()<px+w &&
               ponteiro_y()/gfx_escala()>=py && ponteiro_y()/gfx_escala()<py+h) {
              GfxRect more={px+w-48,py+h-48,40,40};
              gfx_cor(more,.5f,GFX_TOK_RGB(NV_C_HOME21_C_0D0E11),.85f);
              gfx_icone((GfxRect){more.x+8,more.y+8,24,24},"aj_ellipsis",.95f,.95f,.96f,1);
              ponteiro_alvo(more.x,more.y,more.w,more.h,NULL,desktopCardMenu,r,c);
            }
          }
          if (tipo == FILEIRA_RETORNO)
            continuar_desenhar(cItem, (GfxRect){px, py, w, h}, raio);

          // 4. DESTAQUE: titulo e metadados DENTRO da arte, sobre um veu
          // escuro na base — como o Apple TV faz. O titulo faz o papel do logo
          // embutido na arte-chave, que nos nao temos (o TMDB nem sempre tem
          // logo; quando tiver, entra aqui no lugar do texto).
          // CARD ABERTO: veu na base e o LOGO do titulo, como na TCL.
          //
          // O logo e nao o nome escrito com a fonte da interface: cada producao
          // tem tipografia propria, e escrever "The Pitt" em Inter apaga
          // justamente o que faz o titulo ser reconhecido de longe. Sem logo no
          // catalogo o card fica so com a arte — melhor que um nome generico
          // por cima dela.
          // FAIXA DE DECISAO no card aberto (pedido do dono, 20/09/2026:
          // "quando abrir o card, mais informacoes — nota, se subiu ou caiu
          // no trending, coisas uteis para tomada de decisao"). Canto INFERIOR
          // DIREITO, oposto ao logo, sobre o mesmo veu: selo IMDb + nota,
          // ano/temporadas, classificacao e a VARIACAO na fileira desde a
          // ultima visita (tendencia.h): ↑n verde, ↓n vermelho, "Novo" na cor
          // de realce. Sem historico ainda, sem chip — nada de inventar.
          // Progresso em andamento vira um fio na base do card.
          if (abre > 0.01f && cItem) desenhaFaixaAberta(cItem, r, px, py, w, h, esc, abre);
          gfx_opacidade_grupo = ogCartao;
          if (abre > 0.01f && cItem && cItem->logo[0]) {
            // Largura pedida pela tela, nao o teto generico de 640: o logo
            // nunca passa de ~65% do card, e decodificar o arquivo inteiro
            // so para encolher depois era cache e tempo jogados fora.
            const float wA = h * NV_EXP_ASPECTO;   // a largura FINAL: um arquivo so, um tamanho so
            const char *urlL = artehero_logo_sessao_larg(cItem, wA * 0.65f);
            GLuint tl = tex_obter_logo_larg(urlL, wA * 0.65f);
            if (tl) {
              float pad = 34.0f * esc;
              float ap = tex_aspecto(urlL);
              float hL, wL, maxW;
              // O veu ja saiu em desenhaFaixaAberta, o mesmo para o logo e
              // para a faixa.
              // SEM CHUTE DE ASPECTO. O fallback de 4.0 que estava aqui
              // desenhava um retangulo mais largo que a imagem, e o modo de
              // cartao RECORTA o que sobra — o "REACHER" saia com as duas
              // pontas cortadas. Sem medida do arquivo, nao desenha.
              if (ap <= 0.0f) { tl = 0; }
              // Largura MANDA, altura sai dela: assim o retangulo tem sempre o
              // aspecto da imagem e o recorte nunca acontece.
              //
              // MEDIDO na TCL no card aberto: logo de 163 px num card de 565
              // (29% da largura) e 66 de altura num card de 320 (21%). O teto de
              // altura existe para logo quadrado nao virar um bloco.
              maxW = wA * 0.30f;
              wL = maxW; hL = wL / ap;
              if (hL > h * 0.22f) { hL = h * 0.22f; wL = hL * ap; }
              // GFX_MARCA/GFX_TEXTO, NAO GFX_CARD. O modo de cartao e para
              // ARTE: ele faz cover com 3% de over-scan de proposito (a margem
              // de parallax) e descarta o alfa da textura. Num logo isso corta
              // as duas pontas — o "REACHER" saia como "EACHE" — e ainda pinta
              // de preto onde deveria ser transparente.
              //
              // O par certo ja existia no projeto, na fileira de destaque:
              // tex_marca_escura decide se a forma vem do alfa (logo claro) ou
              // do desenho (logo escuro). Reusado aqui em vez de reinventado.
              if (tl) { GfxRect rl = { px + pad, py + h - pad - hL, wL, hL };
                GfxModo m = tex_marca_escura(urlL) ? GFX_MARCA : GFX_TEXTO;
                gfx_tex_aspect_atual = 0.0f;
                gfx_rect(rl, tl, m, 0, 0, 0, 0.0f, 1, 1, 1, anim_suave((abre - 0.45f) / 0.55f)); }
            }
          }
  gfx_opacidade_grupo = ogCartao * (1.0f - k->trailer);
  if (editorial(tipo)) desenhaEditorialCard(cItem, tipo, px, py, w, h, raio);
  gfx_opacidade_grupo = ogCartao;
  gfx_veu_card_limpar();
}

// Chamado pelo menu do cartaz, DEPOIS do veu: repinta o cartao focado inteiro
// (anel, arte, veus, rotulo, logo) onde a home o pintou neste quadro. 0 se o
// cartao focado nao foi pintado (destaque, pasta, pilha).
static int home_cartao_foco_por_cima_(int indice) {
  float og;
  if (m6_ativo()) {
    if (!m6TemFoco && temItemFoco && itemFoco.indice == indice && !focoHero &&
        foco.fileira >= 0 && foco.fileira < nFileiras &&
        fileiras[foco.fileira].tipo == FILEIRA_SOCIAL) {
      og = gfx_opacidade_grupo;
      gfx_opacidade_grupo = 1.0f;
      int ok = m6_social_cartao_foco_por_cima();
      gfx_opacidade_grupo = og;
      return ok;
    }
    if (!m6TemFoco || !temItemFoco || itemFoco.indice != indice) return 0;
    og = gfx_opacidade_grupo;
    gfx_opacidade_grupo = 1.0f;
    m6_cartao(&m6Foco);
    gfx_opacidade_grupo = og;
    return 1;
  }
  if (!temCartaoFoco || !temItemFoco || itemFoco.indice != indice) return 0;
  og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = 1.0f;
  pintarCartao(&cartaoFoco, cartaoFocoRaio);
  gfx_opacidade_grupo = og;
  return 1;
}

// O painel de Salvos parado mostra a copia da home sem desenha-la: as fileiras
// continuam na tela, so nao passam por home_desenhar. Sem isto a copia refeita
// depois de um intervalo longo (a repintura de 4 s) lia a ausencia como volta
// de outra tela e recomecava a cascata de entrada no quadro congelado.
void home_fileiras_vistas(Uint32 agora) {
  if (fileirasVistasEm) fileirasVistasEm = agora ? agora : 1u;
}

// As fileiras da Home estao a vista AGORA? Marcadas no quadro recente por
// home_desenhar_ ou pela copia parada do painel de Salvos (home_fileiras_
// vistas) — o menu lateral e sobreposicoes por cima da Home contam como
// "a vista", porque e ela quem continua pintada. O Farol le isto do fio da
// descoberta para nao trocar a cena debaixo dos olhos (revisao FAROL45 r1).
// A janela e a mesma do reentra (1,5 s): cobre um quadro de pausa sem abrir
// margem para "saiu da home" virar visivel.
int home_fileiras_na_tela(void) {
  Uint32 v = fileirasVistasEm;
  if (!v) return 0;
  return (Uint32)(SDL_GetTicks() - v) <= 1500u;
}

// TITULO DA FILEIRA (Ajustes > Titulo das fileiras): 0 Classico (o de sempre,
// texto puro), 1 Ilha (pilula de vidro com icone e contagem), 2 Editorial
// (kicker em caixa alta na cor de destaque + titulo espacado), 3 Acento (ponto
// que vira traco na fileira em foco, com "Ver tudo >"). Todas desenham a partir
// de `y` e do mesmo tl.h do Classico: a altura do cabecalho nao muda.
static void tfAcento(float *r, float *g, float *b) {
  ajustes_acento(r, g, b);
  // Acento escuro (ou da cor do fundo) some sem caixa: sobe ate luz 0,5.
  float l = 0.2126f * *r + 0.7152f * *g + 0.0722f * *b;
  if (l < 0.5f) { float t = (0.5f - l) / (1.0f - l); *r += (1 - *r) * t; *g += (1 - *g) * t; *b += (1 - *b) * t; }
}
static const char *tfIcone(const Fileira *f) {
  switch (f->tipo) {
    case FILEIRA_CONTINUE: case FILEIRA_RETORNO: return "aj_circle-play";
    case FILEIRA_TOP10: case FILEIRA_TOP10_NUM: return "aj_star";
    case FILEIRA_SOCIAL: return "aj_users";
    case FILEIRA_COLECAO: case FILEIRA_CATALOGOS: return "aj_layout-list";
    case FILEIRA_SERVICO: return "aj_tv-minimal-play";
    default: break;
  }
  return !strcmp(f->catTipo, "series") ? "aj_tv-minimal-play" : !strcmp(f->catTipo, "movie") ? "aj_film" : "aj_sparkles";
}
static const char *tfKicker(const Fileira *f) {
  if (!strcmp(f->chave, HOME_ASSISTIU_CHAVE) || farol_fileira(f->chave)) return "Recomendado";
  if (strstr(f->chave, "watchlist") || strstr(f->catId, "watchlist")) return "Sua lista";
  if (strstr(f->chave, "trakt") || strstr(f->catId, "trakt")) return "Trakt";
  if (strstr(f->chave, "simkl") || strstr(f->catId, "simkl")) return "Simkl";
  switch (f->tipo) {
    case FILEIRA_CONTINUE: case FILEIRA_RETORNO: return "Retomar";
    case FILEIRA_TOP10: case FILEIRA_TOP10_NUM: return "Ranking";
    case FILEIRA_SOCIAL: return "Amigos";
    case FILEIRA_COLECAO: return "Coleção";
    case FILEIRA_CATALOGOS: return "Catálogos";
    case FILEIRA_DESTAQUE: case FILEIRA_DESTAQUE_QUADRADO: return "Destaque";
    default: break;
  }
  return !strcmp(f->catTipo, "series") ? "Séries" : !strcmp(f->catTipo, "movie") ? "Filmes" : "Catálogo";
}
// Devolve o x onde o titulo (e o que vem junto) termina; `tl` sai com o texto
// do titulo (w/h) para quem mede o resto do cabecalho.
static float desenhaTituloFil(int r, float y, const char *rot, int cr, int cg, int cb,
                              float k, float maxW, int desenhar, int rtl, TxtLinha *tl) {
  const Fileira *f = &fileiras[r];
  // PONTO DE LUZ DO FAROL (issue 45): o titulo recua 18 px para o ponto de
  // acento que o chamador desenha a esquerda (marca de "veio do seu gosto").
  const float x0 = homeConteudoX() + (farol_fileira(f->chave) ? sensecard_marca ? 36.0f : 18.0f : 0.0f);
  const int est = desenhar ? ajustes_titulo_fil() : 0;
  float ar, ag, ab;
  tfAcento(&ar, &ag, &ab);
  if (est == 1) {   // ILHA
    char nb[16] = "";
    if (f->n > 0) snprintf(nb, sizeof nb, "%d", f->n);
    TxtLinha tn = txt_linha(TXT_HERO_META, nb[0] ? nb : " ", 168, 173, 181, 255);
    *tl = txt_linha_corta(TXT_ROW_TITULO, rot, 255, 255, 255, 255, maxW - 120.0f);
    const float isz = tl->h * 0.56f, ph = tl->h + 4.0f;
    const float w = 22.0f + isz + 12.0f + tl->w + (nb[0] ? 18.0f + tn.w : 0.0f) + 22.0f;
    GfxRect p = { x0, y - 2.0f, w, ph };
    if (ajustes_vidro()) gfx_vidro_chip(p, 0.5f, 0.8f, 1.0f);
    else gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_171A1F), 0.84f);
    if (k > 0.01f) gfx_cor(p, 0.5f, ar, ag, ab, 0.16f * k);
    gfx_anel(p, 0.5f, 1.5f, 1, 1, 1, 0.10f);
    if (k > 0.01f) gfx_anel(p, 0.5f, 1.5f, ar, ag, ab, 0.60f * k);
    gfx_icone((GfxRect){ x0 + 22.0f, y - 2.0f + (ph - isz) * 0.5f, isz, isz }, tfIcone(f),
              0.66f + (ar - 0.66f) * k, 0.68f + (ag - 0.68f) * k, 0.71f + (ab - 0.71f) * k, 1.0f);
    float tx = x0 + 22.0f + isz + 12.0f;
    txt_desenhar_tom(*tl, tx, y, cr / 255.0f, cg / 255.0f, cb / 255.0f, 1);
    if (nb[0]) {
      float dx = tx + tl->w + 9.0f;
      gfx_cor((GfxRect){ dx, y - 2.0f + ph * 0.3f, 1.5f, ph * 0.4f }, 0.0f, 1, 1, 1, 0.20f);
      txt_desenhar(tn, dx + 9.0f, y + (tl->h - tn.h) * 0.5f);
    }
    return x0 + w;
  }
  if (est == 2) {   // EDITORIAL
    char up[96];
    idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(tfKicker(f)));
    const float trk = 1.0f;
    float tw = txt_tracking(TXT_ROW_TITULO, rot, cr, cg, cb, -1, 0, 1, trk);
    *tl = txt_linha_corta(TXT_ROW_TITULO, rot, 255, 255, 255, 255, maxW);
    if (tw > 0 && tw <= maxW) {
      const float ky = y - 12.0f, ty = y + 10.0f;
      txt_tracking(TXT_HERO_META, up, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255),
                   x0, ky, 0.78f + 0.22f * k, 3.0f);
      txt_tracking(TXT_ROW_TITULO, rot, cr, cg, cb, x0, ty, 1, trk);
      tl->w = (int)tw;
      return x0 + tw;
    }
    txt_desenhar_tom(*tl, x0, y, cr / 255.0f, cg / 255.0f, cb / 255.0f, 1);
    return x0 + tl->w;
  }
  if (homeRetratoTelefone()) {
    // EM PE o titulo segue o mock: 18 pt, o topo 30 pt acima dos cartoes,
    // rasterizado no fator dele. `tl` volta em unidades da camada, com o
    // centro no do titulo (a origem e o acento centram nele).
    const float eh = gfx_escala(), yT = y + HOME_CAB_H - retPt(RET_TIT_ACIMA_PT);
    const float kT = eh / retFator(RET_TIPO_P);
    gfx_escala_sair(retFator(RET_TIPO_P));
    *tl = txt_linha_corta(TXT_ROW_TITULO, rot, 255, 255, 255, 255, maxW * kT);
    if (desenhar) txt_desenhar_tom(*tl, x0 * kT, yT * kT,
                                 cr / 255.0f, cg / 255.0f, cb / 255.0f, 1);
    gfx_escala_sair(eh);
    tl->w = (int)((float)tl->w / kT + 0.5f);
    tl->h = (int)((float)tl->h / kT + 2.0f * (yT - y) + 0.5f);
  } else {
    // Focus color changes every spring frame; keep it out of the raster cache key.
    // Corpo da prancha: $txt-title 28/700 (TXT_M6_TITULO), dono 14/12/2026.
    *tl = txt_linha_corta(TXT_M6_TITULO, rot, 255, 255, 255, 255, maxW);
    const float tx = rtl ? homeConteudoDireita() - tl->w : x0;
    if (desenhar) txt_desenhar_tom(*tl, tx, y, cr / 255.0f, cg / 255.0f, cb / 255.0f, 1);
  }
  if (est == 3) {   // ACENTO
    const float bw = 10.0f + 44.0f * k, bh = 10.0f - 3.0f * k;
    const float bx = x0 + tl->w + 16.0f, cy = y + tl->h * 0.52f;
    GfxRect b = { bx, cy - bh * 0.5f, bw, bh };
    gfx_cor((GfxRect){ b.x - 2, b.y - 2, b.w + 4, b.h + 4 }, 0.5f, 0, 0, 0, 0.45f);
    gfx_cor(b, 0.5f, ar, ag, ab, 1.0f);
    if (k > 0.02f && f->verTudo) {
      TxtLinha lv = txt_linha(TXT_HERO_META, "Ver tudo", 255, 255, 255, 255);
      float vx = bx + bw + 16.0f - (1.0f - k) * 10.0f, vy = cy - lv.h * 0.5f;
      txt_desenhar_tom(lv, vx, vy, ar, ag, ab, k);
      gfx_icone((GfxRect){ vx + lv.w + 4.0f, cy - 11.0f, 22, 22 }, "aj_chevron-right", ar, ag, ab, k);
    }
    return bx + 54.0f;
  }
  return x0 + tl->w;
}

// Register cached horizontal slices before draw can admit new requests.
static void homeResidencia(void) {
  tex_residencia_inicio(foco.fileira);
  for (int r = 0; r < nFileiras; r++) {
    TipoFileira tipo = fileiras[r].tipo;
    if (tipo == FILEIRA_SOCIAL || tipo == FILEIRA_CATALOGOS || fileiraEhCanal(&fileiras[r])) continue;
    float lw = larguraFil(r);
    int deitado = editorial(tipo) || tipo == FILEIRA_LARGA || tipo == FILEIRA_HEROI ||
      (tipo != FILEIRA_TOP10_NUM && tipo != FILEIRA_TOP10 && tipo != FILEIRA_CONTINUE &&
       tipo != FILEIRA_POSTER_GRANDE && tipo != FILEIRA_HEROI_DIVIDIDO && tipo != FILEIRA_LINHA_TEMPO && ajustes_posteres_deitados());
    for (int c = 0; c < fileiras[r].n; c++) {
      float x = homeFileiraX(r, c);
      if (x < -lw * 1.5f || x > NV_TELA_W + lw) continue;
      int idx = fileiraItemIndice(&fileiras[r], c);
      if (idx < 0) continue;
      tex_residencia_marcar(arte_por_identidade(idx,
        (tipo == FILEIRA_CONTINUE || tipo == FILEIRA_RETORNO) ? 3 : deitado), r);
      // Expanded cards may have a second cached landscape variant.
      if (!deitado) tex_residencia_marcar(arte_por_identidade(idx, 1), r);
    }
  }
}

// --- FLUXO 01 · M6: a fileira de hero fixo ----------------------------------
// Uma fileira inteira na ordem de efeitos-fundo.md §6: cabecalho, BRILHO do
// foco, cartoes em repouso (cobrem o brilho) e o cartao em foco por cima de
// tudo. Os dados, o foco e a rolagem continuam os de sempre; so a medida
// (m6EstiloFil) e o desenho (homem6.c) sao do M6.

// Px de tela (o M6 desenha na escala 1) -> unidade da camada do texto, a dos
// retangulos que home_ancora_foco/home_item_focado e o trailer leem.
static GfxRect m6Camada(GfxRect r) {
  float u = gfx_escala_txt();
  if (u <= 0.0f) return r;
  return (GfxRect){ r.x / u, r.y / u, r.w / u, r.h / u };
}

// O titulo da fileira sem o sufixo " - Filme"/" - Série" quando o ajuste pede
// (o mesmo corte do desenho de sempre, catalogTypeSuffixEnabled).
static const char *m6TituloFil(int r, char *buf, size_t n) {
  const char *rot = fileiras[r].titulo;
  if (ajustes_sufixo_tipo() || !rot) return rot;
  const char *c = strstr(rot, " - "), *ult = NULL;
  while (c) { ult = c; c = strstr(c + 3, " - "); }
  if (ult && (!strcmp(ult + 3, "Filme") || !strcmp(ult + 3, "S\xc3\xa9rie") ||
              !strcmp(ult + 3, i18n("Filme")) || !strcmp(ult + 3, i18n("S\xc3\xa9rie")))) {
    size_t k = (size_t)(ult - rot);
    if (k >= n) k = n - 1;
    memcpy(buf, rot, k); buf[k] = 0;
    return buf;
  }
  return rot;
}

// A arte do cartao no estilo: deitada nos cartoes de paisagem e no Rico, a de
// retomada no CW, o pôster nas capas em pe e nas pessoas.
static const char *m6ArteDe(M6Estilo e, int idx) {
  switch (e) {
    case M6_PAISAGEM: return arte_por_identidade(idx, 3);
    case M6_RICO: case M6_PROXIMOS: case M6_PAIS_M: case M6_PAIS_P:
    case M6_Q43_P: case M6_Q43_M: case M6_Q43_G: case M6_PAIS_L: case M6_DESTAQUE: case M6_RETOMAR:
    case M6_HEROI: return arte_por_identidade(idx, 1);
    default: return arte_por_identidade(idx, 0);
  }
}

// O cartao `c` da fileira `r` no quadro: geometria interpolada entre repouso e
// foco a partir do slot fixo, texturas e o item. Devolve 0 fora da tela.
static int m6Montar(int r, int c, float cardY, M6Estilo e, M6Cartao *k, const char **arteOut) {
  const Fileira *F = &fileiras[r];
  M6Medida m = m6MedFil(r);
  if (e == M6_DESTAQUE && c > 0) {
    e = M6_RICO;
    m = *m6_medida(e);
  }
  float f = animFoco[r][c < MAX_CARDS ? c : MAX_CARDS - 1];
  float w = m.w + (m.fw - m.w) * f, h = m.h + (m.fh - m.h) * f;
  float x0 = homeFileiraX(r, c);
  if (x0 > NV_TELA_W + 40.0f || x0 + m.w < -m.w) return 0;
  memset(k, 0, sizeof *k);
  k->estilo = e; k->f = f; k->alfa = 1.0f;
  // Cresce a partir do centro do slot; na Linha do tempo o centro e o da capa
  // (o marco fica no eixo dos anos).
  float yc = e == M6_LINHA ? (m.artH - (m.artH + (m.fArtH - m.artH) * f)) * 0.5f
                           : (m.h - h) * 0.5f;
  // Destaque grande (xM67d/LBPZk): a fileira mistura o cartao largo com os
  // Ricos e todos assentam pela BASE — o Rico em repouso toca a linha de base
  // do Destaque e o cartao em foco cresce so para cima. A linha de base e a
  // do maior foco da mistura (372/394 e 372/394 dividem o mesmo teto).
  if (m6_dinamica() && F->tipo == FILEIRA_DESTAQUE) {
    const float base = m6_medida(M6_DESTAQUE)->fh;
    yc = base - h;
  }
  k->r = (GfxRect){ x0 + (m.w - w) * 0.5f, cardY + yc, w, h };
  // O CARD DO SENSE ABERTO: ele cresce para a direita e empurra a fileira, sem tirar o foco do lugar.
  if (F->temDica) {
    const float mais = dicaEmpurra(r, m.fw, m.fh);
    if (c == 0) k->r.w += mais; else k->r.x += mais;
  }
  if (arteOut) *arteOut = NULL;
  if (c >= F->n) {   // o See all no fim da fileira
    k->verTudo = 1;
    k->verTudoN = F->n;
    return 1;
  }
  if ((e == M6_PASTA || e == M6_REDONDO) && F->tipo == FILEIRA_CATALOGOS) {
    const ColFolder *fo = col_folder(F->folders[c]);
    if (!fo) return 1;
    k->nome = fo->title;
    if (fo->logo[0]) {
      k->logo = tex_obter_logo_larg(fo->logo, w);
      k->logoAsp = tex_aspecto(fo->logo);
      if (arteOut) *arteOut = fo->logo;
    } else {
      const char *capa = col_capa(fo);
      if (capa && capa[0]) { k->arte = tex_obter_larg(capa, w); k->arteAsp = tex_aspecto(capa);
        if (arteOut) *arteOut = capa; }
    }
    return 1;
  }
  if (e == M6_EMPILHADO) {
    int base = c * 3;
    k->rank = base + 1;
    k->rankFim = base + 3 < F->stackN ? base + 3 : F->stackN;
    for (int i = 0; i < 3 && base + i < F->stackN; i++) {
      const char *pa = arte_por_identidade(fileiraItemIndice(F, base + i), 0);
      if (!pa) continue;
      k->pilha[i] = tex_obter_larg(pa, w * 0.45f);
      k->pilhaAsp[i] = tex_aspecto(pa);
      if (i == 0 && arteOut) *arteOut = pa;
    }
    k->item = cat_item_exato(fileiraItemIndice(F, base));
    k->arte = k->pilha[0]; k->arteAsp = k->pilhaAsp[0];
    return 1;
  }
  int idx = fileiraItemIndice(F, c);
  const CatItem *ci = cat_item_exato(idx);
  k->item = ci;
  const char *arte = idx >= 0 ? m6ArteDe(e, idx) : NULL;
  if (arte) { k->arte = tex_obter_larg(arte, w); k->arteAsp = tex_aspecto(arte); }
  if (arteOut) *arteOut = arte;
  if (ci && ci->logo[0] && e != M6_POSTER && e != M6_TOP10 && e != M6_LINHA &&
      e != M6_DIRETOR && e != M6_PG_P && e != M6_DIVIDIDO) {
    float lw = e == M6_HEROI ? 620.0f : e == M6_Q43_P ? 260.0f : e == M6_PAIS_M ? 220.0f : 160.0f;
    const char *u = artehero_logo_sessao_larg(ci, lw);
    GLuint tl = u ? tex_obter_logo_larg(u, lw) : 0;
    if (tl && tex_aspecto(u) > 0.0f) {
      k->logo = tl; k->logoAsp = tex_aspecto(u); k->logoEscuro = tex_marca_escura(u);
    }
  }
  if (e == M6_TOP10) k->rank = fileiraRanking(F, c) > 0 ? fileiraRanking(F, c) : c + 1;
  if (e == M6_DIRETOR) k->nome = ci ? ci->titulo : NULL;
  if (e == M6_LINHA && ci) {
    k->ano = nv_ano_meta(ci->meta);
    // Um ponteiro so: a descoberta pode publicar outro catalogo entre duas
    // chamadas, e a segunda voltaria NULL.
    const CatItem *ant = c > 0 ? cat_item_exato(fileiraItemIndice(F, c - 1)) : NULL;
    int antes = ant ? nv_ano_meta(ant->meta) : 0;
    k->anoRotulo = k->ano > 0 && k->ano != antes;
  }
  if (e == M6_PROXIMOS && ci) {
    static char quando[MAX_CARDS][48];
    static const char *const DIAS[7] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" };
    int qi = c < MAX_CARDS ? c : MAX_CARDS - 1;
    quando[qi][0] = 0;
    if (cwo_e_futuro(ci->imdb)) {
      // wsNPX: "New · Fri" na semana que vem (dias pelo calendario UTC, como
      // cwo_data_curta); dali em diante a data curta ("Dec 17").
      long long est = cwo_estreia(ci->imdb), agora = (long long)time(NULL) * 1000LL;
      long long dias = est / 86400000LL - agora / 86400000LL;
      time_t te = (time_t)(est / 1000LL);
      struct tm dt;
      if (est != CWO_SEM_DATA && dias >= 0 && dias < 7 && gmtime_r(&te, &dt) &&
          dt.tm_wday >= 0 && dt.tm_wday < 7) {
        snprintf(quando[qi], sizeof quando[qi], i18n("Novo · %s"), i18n(DIAS[dt.tm_wday]));
        k->quando = quando[qi];
      } else if (cwo_data_curta(est, agora, ajustes_idioma(), 0, quando[qi], sizeof quando[qi]))
        k->quando = quando[qi];
    }
  }
  // Continuar assistindo: o "a seguir" que ainda nao foi ao ar diz quando
  // estreia no selo do cartao (homem6.c), no lugar do tempo que falta.
  if (e == M6_PAISAGEM && F->tipo == FILEIRA_CONTINUE && ci) {
    static char estreia[MAX_CARDS][48];
    int qi = c < MAX_CARDS ? c : MAX_CARDS - 1;
    if (continuar_estreia(ci, 0, estreia[qi], sizeof estreia[qi])) k->quando = estreia[qi];
  }
  return 1;
}

// M6: o cartao da dica do Farol no slot da coluna `c` (o mesmo que o caminho
// classico faz em home_desenhar_): alvo so quando focavel, ancora e item de
// foco quando o foco esta nela, e o crescimento da mola do slot.
static void m6Dica(int r, int c, const M6Cartao *k) {
  const Fileira *F = &fileiras[r];
  GfxRect q = k->r;
  if (F->dicaFocavel) alvoCard(q.x, q.y, q.w, q.h, r, c);
  if (!focoHero && focus_indice(&foco, r, c)) {
    ancoraFoco = m6Camada(q);
    temAncoraFoco = 1;
    if (!pedidoAbrir && !pedidoTocar) temItemFoco = 0;
  }
  dicaDesenhar(F, q, raioDe(q.w, q.h), F->dicaFocavel ? k->f : 0.0f);
}

// No Herói dividido, o alvo do Magic Remote cobre só a fatia do pôster que
// escapa do painel fixo. Sem o recorte, um cartão já escondido podia receber
// foco ao passar o controle pela margem/painel.
static void m6AlvoCardDividido(GfxRect q, float limite, int recorta, int r, int c) {
  if (recorta) {
    const float dir = q.x + q.w;
    if (dir <= limite) return;
    if (q.x < limite) { q.x = limite; q.w = dir - limite; }
    if (q.w <= 0.0f) return;
  }
  alvoCard(q.x, q.y, q.w, q.h, r, c);
}

static void m6Fileira(int r, float y, float cardY, float corte, Uint32 agora) {
  Fileira *F = &fileiras[r];
  const M6Estilo e = m6EstiloFil(r);
  const int focada = !focoHero && foco.fileira == r;
  const int nCol = F->n + (F->verTudo ? 1 : 0);
  char tit[96], cont[48] = "", anoFoco[12] = "";
  const char *rot = m6TituloFil(r, tit, sizeof tit);
  if (F->tipo == FILEIRA_SOCIAL) {
    const char *ts = m6_social_titulo_fileira();
    if (ts && ts[0]) rot = ts;
  }
  // Contador: "2 / 14" na fileira em foco (pilula), "See all" com o foco no
  // fim, o total em cinza nas outras (Tetvd, A3hG4P, MM6l2).
  int nTit = e == M6_EMPILHADO ? F->n : F->n;
  if (F->tipo == FILEIRA_SOCIAL &&
      (m6_social_carregando() || amigosfil_convite() || m6_social_sem_atividade())) {
    cont[0] = 0;
  } else if (focada) {
    if (foco.coluna >= F->n) snprintf(cont, sizeof cont, "%s", i18n("Ver tudo"));
    else snprintf(cont, sizeof cont, "%d / %d", foco.coluna + 1, nTit);
  } else if (nTit > 0) snprintf(cont, sizeof cont, "%d", nTit);
  if (e == M6_LINHA && focada && foco.coluna < F->n && !fileiraNoDica(F, foco.coluna)) {
    const CatItem *it = cat_item_exato(fileiraItemIndice(F, foco.coluna));
    int ano = it ? nv_ano_meta(it->meta) : 0;
    if (ano > 0) snprintf(anoFoco, sizeof anoFoco, "%d", ano);
  }
  m6_cabecalho(y, rot, cont[0] ? cont : NULL,
               F->tipo == FILEIRA_SOCIAL ? 0 : focada,
               anoFoco[0] ? anoFoco : NULL, 1.0f);
  if (F->tipo == FILEIRA_SOCIAL) {
#ifdef NV_TOUCH_UI
    ponteiroSocialFileira = r;
    amigosfil_ponteiro(ponteiroSocial);
#endif
    amigosfil_desenhar(homeConteudoX() + bordaX(r), cardY, alturaFil(r), corte,
                       focada, foco.coluna, agora);
    if (focada) {
      GfxRect q;
      if (m6_social_ancora_foco(&q)) {
        ancoraFoco = m6Camada(q);
        temAncoraFoco = 1;
        int idx = amigosfil_indice_cat(foco.coluna);
        const CatItem *ci = cat_item_exato(idx);
        if (ci && !amigosfil_convite() && !m6_social_sem_atividade()) {
          itemFoco.indice = idx;
          itemFoco.rect   = ancoraFoco;
          itemFoco.arte   = m6_social_arte_foco();
          itemFoco.titulo = ci->titulo;
          itemFoco.genero = ci->genero;
          itemFoco.meta   = ci->meta;
          publicarItemFoco();
        } else if (!pedidoAbrir && !pedidoTocar) {
          temItemFoco = 0;
        }
      } else if (!pedidoAbrir && !pedidoTocar) {
        temItemFoco = 0;
      }
    }
    return;
  }
  // Abaixo da fileira em foco so entra o que cabe com capa e rotulo acima da
  // margem segura (LvEx7): o cabecalho seguinte aparece, os cartoes dele nao
  // (B9tD42, MM6l2, J04Sv3). As pastas de logo, sem texto, espiam inteiras
  // pela base (Studios em H2DHpT e m1XN3K).
  const M6Medida me = m6MedFil(r);
  if (!m6_dinamica() && !focada && cardY + me.h > M6_SEGURO_Y && e != M6_PASTA && e != M6_REDONDO) {
    // Cabecalho seguinte ja visivel: pre-aquece as capas visiveis para a
    // primeira descida subir a arte junto com o titulo, sem quadros em branco.
    if (y < NV_TELA_H) {
      for (int c = 0; c < nCol && c < 8; c++) {
        M6Cartao kp; const char *ap = NULL;
        (void)m6Montar(r, c, cardY, e, &kp, &ap);
      }
    }
    return;
  }
  if (e == M6_LINHA) {
    const M6Medida *mb = m6_medida(e);
    const float escEixo = mb->w > 0.0f ? me.w / mb->w : 1.0f;
    m6_linha_eixo_escala(cardY, escEixo, 1.0f);
  }
  // Primeiro os BRILHOS (efeitos-fundo.md §6), por baixo de todos os cartoes:
  // o do foco e os residuais que ele acabou de deixar (ate 4 vagas para A->B->C
  // decair ate alfa zero sem corte precoce). Na fileira em foco o recorte das
  // fileiras (y 530) nao vale para eles: a elipse desfocada se dissolve por
  // cima do hero, como no Pencil. Os cartoes seguem recortados.
  int cf = focada ? foco.coluna : -1;
  { int bc[4] = { -1, -1, -1, -1 }; float bf[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    for (int c = 0; c < nCol && c < MAX_CARDS; c++) {
      if (fileiraNoDica(F, c)) continue;   // a dica do Farol nao tem arte nem brilho
      float f = c == cf ? 2.0f : m6BriA[r][c];   // o foco primeiro, sempre
      if (f <= 0.004f) continue;
      for (int k = 0; k < 4; k++) {
        if (f > bf[k]) {
          for (int m = 3; m > k; m--) { bc[m] = bc[m - 1]; bf[m] = bf[m - 1]; }
          bc[k] = c; bf[k] = f;
          break;
        }
      }
    }
    if (focada && bc[0] >= 0) gfx_recorte(0.0f, 0.0f, NV_TELA_W, NV_TELA_H);
    for (int i = 3; i >= 0; i--) {   // os residuais mais antigos por baixo do que entra
      M6Cartao kb; const char *ab = NULL;
      if (bc[i] < 0) continue;
      float bA = m6BriA[r][bc[i]];
      if (bA <= 0.004f || !m6Montar(r, bc[i], cardY, e, &kb, &ab)) continue;
      // O BRILHO: a arte do proprio cartao; o See all (sem arte) usa a do
      // ultimo titulo da fileira.
      GLuint bt = kb.arte ? kb.arte : kb.logo;
      float ba = kb.arte ? kb.arteAsp : kb.logoAsp;
      if (kb.verTudo && F->n > 0) {
        M6Cartao ku; const char *au = NULL;
        if (m6Montar(r, F->n - 1, cardY, e, &ku, &au)) { bt = ku.arte; ba = ku.arteAsp; }
      }
      GfxRect rFoco = { kb.r.x, kb.r.y, me.fw, me.fh };
      m6_brilho_estavel(m6_capa(kb.estilo, kb.r, kb.f), m6_capa(kb.estilo, rFoco, 1.0f),
                        bt, ba, bA * gfx_opacidade_grupo);
    }
    if (focada && bc[0] >= 0) gfx_recorte(0.0f, corte, NV_TELA_W, NV_TELA_H - corte); }
  M6Cartao kf; const char *arteF = NULL; int temF = 0;
  // A DICA DO FAROL (issue 48) e a coluna 0 da fileira que a recebeu: no slot
  // do cartao M6 (mesma medida e crescimento) entra o cartao da dica, como no
  // caminho classico, e nunca um cartao M6 vazio. Com o foco nela ela e
  // desenhada por ultimo, por cima das vizinhas.
  const int cfDica = cf >= 0 && fileiraNoDica(F, cf);
  // No Herói dividido a fila rola por trás do painel fixo. Cobrir com o painel
  // não basta: depois de alguns passos o primeiro cartaz atravessa o painel e
  // uma fatia reaparece fora da margem esquerda da tela. O recorte começa na
  // borda direita real do painel; o vão continua livre para o cartão em foco
  // crescer sem ser cortado.
  GfxRecorteAnt recorteFila = { 0, { 0, 0, 0, 0 } };
  const int recortaDividido = e == M6_DIVIDIDO;
  float limiteDividido = 0.0f;
  if (recortaDividido) {
    limiteDividido = homeConteudoX() + bordaX(r) + M6_DIV_PAINEL_W * m6EscalaFil(r);
    recorteFila = gfx_recorte_dentro(limiteDividido, 0.0f, NV_TELA_W - limiteDividido, NV_TELA_H);
  }
  if (cf >= 0 && cf < nCol && !cfDica && m6Montar(r, cf, cardY, e, &kf, &arteF)) temF = 1;
  for (int c = 0; c < nCol && c < MAX_CARDS; c++) {
    if (c == cf && (temF || cfDica)) continue;
    M6Cartao k; const char *arte = NULL;
    if (!m6Montar(r, c, cardY, e, &k, &arte)) continue;
    if (fileiraNoDica(F, c)) { m6Dica(r, c, &k); continue; }
    k.alfa = 1.0f;
    m6AlvoCardDividido(k.r, limiteDividido, recortaDividido, r, c);
    m6_cartao(&k);
  }
  if (cfDica) {
    M6Cartao kd;
    if (m6Montar(r, cf, cardY, e, &kd, NULL)) m6Dica(r, cf, &kd);
  }
  if (temF) {
    m6AlvoCardDividido(kf.r, limiteDividido, recortaDividido, r, cf);
    // TRAILER NO CARTAO (modo No card), como no cartao de sempre: o cartao em
    // foco diz ao passo se recebe o trailer e, com ele tocando, abre o furo
    // na capa. Retangulos na escala 1 do M6 (px de tela).
    if (!kf.verTudo && kf.item && e != M6_EMPILHADO && e != M6_PASTA && e != M6_REDONDO &&
        F->tipo != FILEIRA_CONTINUE && F->tipo != FILEIRA_RETORNO &&
        F->tipo != FILEIRA_SOCIAL && F->tipo != FILEIRA_CATALOGOS &&
        F->tipo != FILEIRA_HEROI && F->tipo != FILEIRA_FICHA) {
      const GfxRect capa = m6_capa(e, kf.r, kf.f);
      const int idx = fileiraItemIndice(F, cf);
      const int deitadoJa = capa.h > 1.0f && capa.w / capa.h >= NV_CARTAO_TRAILER_ASP;
      const int naTela = capa.x >= 0.0f && capa.y >= 0.0f &&
                         capa.x + capa.w <= NV_TELA_W && capa.y + capa.h <= NV_TELA_H;
      cartaoTrailerItem = idx;
      cartaoTrailerRect = m6Camada(capa);
      cartaoTrailerPode = cartaoTrailerServe = naTela && deitadoJa;
      kf.trailer = cartaoTrailerAlpha(idx, agora);
      if (kf.trailer > 0.004f) {
        GfxRect v = capa;
#ifdef NV_TPK_VIDEO_FURO
        video_tpk_cartao_furo(capa.x, capa.y, capa.w, capa.h, &v.x, &v.y, &v.w, &v.h);
#endif
        kf.video = v;
      }
    }
    m6_cartao(&kf);
    m6Foco = kf; m6TemFoco = 1;
    ancoraFoco = m6Camada(kf.r); temAncoraFoco = 1;
    const int recipiente = (e == M6_PASTA || e == M6_REDONDO) && F->tipo == FILEIRA_CATALOGOS;
    if (kf.verTudo || e == M6_EMPILHADO || recipiente) {
      if (!pedidoAbrir && !pedidoTocar) temItemFoco = 0;
    } else {
      const CatItem *ci = kf.item;
      itemFoco.indice = fileiraItemIndice(F, cf);
      itemFoco.rect   = m6Camada(kf.r);
      itemFoco.arte   = arteF;
      itemFoco.titulo = ci ? ci->titulo : NULL;
      itemFoco.genero = ci ? ci->genero : NULL;
      itemFoco.meta   = ci ? ci->meta : NULL;
      publicarItemFoco();
    }
  }
  if (recortaDividido) gfx_recorte_voltar(recorteFila);
  // HERÓI DIVIDIDO (RGHxg): o painel da ficha fica à esquerda, fixo, e cobre
  // os pôsteres que passam para trás dele — por isso sai depois de todos.
  if (e == M6_DIVIDIDO && F->n > 0) {
    const float esc = m6EscalaFil(r);
    GfxRect p = { homeConteudoX() + bordaX(r), cardY,
                  M6_DIV_PAINEL_W * esc, M6_DIV_PAINEL_H * esc };
    int cFoco = colunaDaFileira(r);
    int idx = fileiraItemIndice(F, cFoco);
    const CatItem *ci = cat_item_exato(idx);
    const char *arteP = idx >= 0 ? arte_por_identidade(idx, 1) : NULL;
    GLuint tp = arteP ? tex_obter_larg(arteP, p.w) : 0;
    float aspP = arteP ? tex_aspecto(arteP) : 0.0f;
    GLuint lp = 0; float aspL = 0.0f; int escuroL = 0;
    if (ci && ci->logo[0]) {
      const char *u = artehero_logo_sessao_larg(ci, 420.0f);
      if (u) { lp = tex_obter_logo_larg(u, 420.0f); aspL = tex_aspecto(u);
               escuroL = tex_marca_escura(u); }
    }
    if (!lp) aspL = 0.0f;
    m6_dividido_painel(p, ci, tp, aspP, lp, aspL, escuroL, gfx_opacidade_grupo);
    if (focada) {
      ancoraFoco = m6Camada(p); temAncoraFoco = 1;
      itemFoco.indice = idx;
      itemFoco.rect   = m6Camada(p);
      itemFoco.arte   = arteP;
      itemFoco.titulo = ci ? ci->titulo : NULL;
      itemFoco.genero = ci ? ci->genero : NULL;
      itemFoco.meta   = ci ? ci->meta : NULL;
      publicarItemFoco();
    }
  }
}

static void home_desenhar_(Uint32 agora) {
  // Glass reads a blurred backdrop copy: while the hero crossfades or the stage
  // backdrop eases, the hash still moves every frame unless we key the capture
  // (gfx.c fundoPasso; tests/gpu1080_shot.c).
  if (heroSai > 0.004f || heroDesliza < 0.999f || palcoFundoT < 0.999f || palcoItemA < 0.999f)
    gfx_vidro_fundo_passo(((heroAnterior * 512 + heroAtual) * 512) +
                          (int)(heroSai * 255.0f + 0.5f) * 4 +
                          (int)(heroDesliza * 255.0f + 0.5f) * 2 +
                          (int)(palcoFundoT * 255.0f + 0.5f));
  else
    gfx_vidro_fundo_passo(-1);
  navigationCount=0;
  homeResidencia();
  // Nao conservar ponteiros para o catalogo de outro quadro/perfil quando
  // nenhuma tela de titulo publica um item (pasta, social ou estado vazio).
  if (!pedidoAbrir && !pedidoTocar) {
    temItemFoco = 0;
    farolAlvoLimpar();
  }
#ifdef NV_TOUCH_UI
  if (!layout_rolagem_livre()) { toqueHomeLimpar(); toqueHeroCancelar(); }
#endif
  // O cartaz capaz do trailer No card e reescrito por quem o pintar neste quadro.
  cartaoTrailerItem = -1; cartaoTrailerPode = cartaoTrailerServe = 0;
  amigostitulo_atualizar();   // barato: so remonta quando o feed social mudou
  // O REBORDO DO CARTAZ EM FOCO e ajuste da pessoa, e ele mora no shader do
  // GFX_CARD (nao e um retangulo desenhado por cima): por isso vai por uma
  // variavel de modulo, uma vez por quadro, e nao em cada chamada.
  gfx_borda_foco_atual = 0.0f;
  float pd = detail_progresso();
  const int vazioQr = homevazio_ativo(nFileiras);   // sem add-ons: o cartao com o QR no lugar da Home
  const int querHero = (ajustes_hero_ligado() || dinPalcoSplit() || palcoFundoModo != PALCO_ATUAL) &&
                       !vazioQr && (layout_desktop_ativo() || palcoFundoAlpha > 0.004f);
  m6FundoPendente = (m6_ativo() && !m6_padrao() && querHero && gfx_opt_a3_ativo()) ? 1 : 0;
  memset(hb.alvo, 0, sizeof hb.alvo);
  if (!m6FundoPendente) desenhaFundo(agora);
#ifdef NV_TOUCH_UI
  memset(retAlvoOk, 0, sizeof retAlvoOk);
#endif
  if (querHero) {
    gfx_opacidade_grupo = !layout_desktop_ativo() && palcoFundoModo == PALCO_ATUAL ? palcoFundoAlpha : 1.0f;
    // As rampas se dissolvem na cor que desenhaFundo pintou: com a de tema.h (#0D0D0D)
    // sobre #080809 a borda esquerda da arte era uma linha na OLED.
    if (layoutHome() != HOME_LAYOUT_DINAMICA) {
      gfx_fundo_rampa[0] = ((NV_C_BG_NEUTRAL >> 24) & 255u) / 255.0f;
      gfx_fundo_rampa[1] = ((NV_C_BG_NEUTRAL >> 16) & 255u) / 255.0f;
      gfx_fundo_rampa[2] = ((NV_C_BG_NEUTRAL >> 8) & 255u) / 255.0f;
    }
    desenhaHero(agora, pd);
    gfx_fundo_rampa[0] = -1.0f;
    gfx_opacidade_grupo = 1.0f;
  }
  m6FundoDescarregar(agora);
  // M6 Moderna: o veu das fileiras sobre o hero e abaixo delas (Ri2qY).
  if (m6_ativo() && !m6_padrao() && ajustes_hero_ligado() && !vazioQr) {
    if (m6_dinamica()) {
      const float a = m6DinHeroAlfa();
      if (a > .004f) m6_veu_dinamica(ajustes_animacoes_reduzidas() ? 0.0f : dinHeroY(), a);
    } else m6_veu_fileiras();
  }
  if (ajustes_hero_ligado() && !vazioQr && heroVisivelToque() > 0.25f) {
    float heroBaixo = layoutHome() == HOME_LAYOUT_DINAMICA
                    ? dinHeroY() + alturaTextoHeroDin() : corteFileiras();
    float heroX = layout_desktop_ativo() ? ANC(NV_DESKTOP_RAIL_W) : 0;
    if (heroBaixo > 0.0f)
      ponteiro_alvo(heroX, 0, NV_TELA_W - heroX, heroBaixo,
#ifdef NV_TOUCH_UI
                    toqueHero.estado ? NULL : ponteiroHero,
#else
                    ponteiroHero,
#endif
                    NULL, HB_TITULO, 0);
    for (int i = 0; i < HB_N; i++) {
      GfxRect r = hb.alvo[i];
      if (r.w > 0) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroHero, NULL, i, 0);
    }
#ifdef NV_TOUCH_UI
    // Os botoes do destaque em pe ficam por cima do alvo amplo dele.
    for (int i = 0; i < RET_N; i++)
      if (retAlvoOk[i])
        ponteiro_alvo(retAlvo[i].x, retAlvo[i].y, retAlvo[i].w, retAlvo[i].h,
                      retFocar, retAtivar, i, 0);
#endif
  }

  // ABERTURA DO DETALHE: as fileiras DESCEM e apagam; a arte de fundo fica.
  //
  // E o movimento que o dono descreveu — "so os posters descem e mantem o
  // background". O detalhe ja nao voa mais a partir do card: a arte dele entra
  // em tela cheia ganhando opacidade, entao o que o olho segue e a saida das
  // fileiras. Descer 8% da altura da tela e o bastante para ler como saida sem
  // que a ultima fileira suma antes da hora.
  //
  // O `pd` vem da MESMA mola que o detalhe usa para desenhar (detail_progresso),
  // e nao de um relogio proprio: dois relogios descasariam e a home sairia
  // adiantada ou atrasada em relacao a arte que entra.
  float descida = pd * NV_TELA_H * 0.08f;
  if (pd >= 0.996f) return;
  // MODO CINEMA: as fileiras descem NV_CINEMA_DESCE e apagam (o mesmo que o
  // bloco do hero faz), para o trailer ficar inteiro. Assentado, NAO SE
  // DESENHAM: nem fileiras, nem cartazes, nem o aviso de "cabem mais fileiras".
  const float cinema = trailercinema_t(&heroCinema);
  const int fileirasOcultas = cinema >= 0.996f;
#ifdef NV_TOUCH_UI
  if (!fileirasOcultas) ponteiro_rolagem(toqueHomeRolar);
#endif
  descida += cinema * NV_CINEMA_DESCE;   // detalhe assentado: nada da home aparece

  // VIEWPORT DAS FILEIRAS. `.home-modern-rows-viewport` (components.css:6929) e
  // um bloco absoluto com bottom:0, height 52% e overflow-y:auto — ou seja as
  // fileiras rolam DENTRO dos 52% de baixo e o que sobe alem disso e CLIPADO.
  // O port desenhava as fileiras soltas sobre a tela inteira, e por isso a
  // fileira que saia por cima aparecia atravessada no bloco do hero em vez de
  // sumir. O hero nao rola: so o conteudo dele muda com o foco.
  const float corte = corteFileiras() * (1.0f - ctx_estilo_t());
  // Desktop rows clip at the persistent sidebar.
  float recorteX = layout_desktop_ativo() ? ANC(NV_DESKTOP_RAIL_W) : 0;
  gfx_recorte(recorteX, corte, NV_TELA_W - recorteX, NV_TELA_H - corte);
  const float topoFil = topoFileiras();
  float y = topoFil - scrollY + descida + bordaPag.x;
#ifdef NV_DESKTOP_UI
  memset(desktopRowRect,0,sizeof desktopRowRect);
#endif
  // NENHUMA FILEIRA. Nao e o arranque (ali a home mostra o catalogo do pacote
  // ou o do cache): e o caso de a pessoa ter desligado todas em Ajustes. Sem
  // texto, o hero sozinho com o resto da tela vazia le como travamento — e ela
  // nao teria como adivinhar que foi ela quem apagou a home.
  if (vazioQr && !fileirasOcultas) {
    gfx_sem_recorte();
    homevazio_desenhar(1.0f - pd);
    gfx_recorte(0.0f, corte, NV_TELA_W, NV_TELA_H - corte);
  } else if (homeCarregando() && !fileirasOcultas) {
    desenhaFileirasEsqueleto(y, 1.0f - pd);
  } else if (nFileiras < 1 && !fileirasOcultas) {
    // x44Mh: as duas linhas logo abaixo do botao do destaque, que e o que ficou
    // na tela; sem destaque, no lugar da primeira fileira.
    float tx = homeConteudoX(), ty = topoFil;
    if (layout_tv_ativo() && ajustes_hero_ligado() && heroBaseTexto > 0.0f) ty = heroBaseTexto + (float)NV_SP_ITEMS;
    TxtLinha t = txt_linha(TXT_PAPEL_LABEL, "Nenhuma fileira ativa", GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar(t, tx, ty);
    txt_bloco(TXT_PAPEL_CAPTION,
              "Ative fileiras em Ajustes, na categoria Fileiras da Home.",
              GFX_TOK_BYTES(NV_C_GLASS_FG_5), tx, ty + t.h + 14.0f,
              homeConteudoDireita() - tx, 22, GFX_TOK_A(NV_C_GLASS_FG_5), 2);
  }
  // ENTRADA EM CASCATA. Reentra quando as fileiras ficaram fora da tela por
  // um tempo — MAS NAO na volta do detalhe: ali elas ja sobem de volta pela
  // mola do proprio detalhe (`descida`), e duas animacoes no mesmo gesto
  // descasariam.
  int reentra = (!fileirasVistasEm || agora - fileirasVistasEm > 1500u) && pd <= 0.001f;
  if (reentra) heroAutoDesligado = 0;   // outra visita a home: o carrossel volta
  int ordemFil = 0;
  fileirasVistasEm = agora ? agora : 1u;
  temCartaoFoco = 0;
  if (temAncoraFoco) fioAncora = ancoraFoco;   // a do quadro anterior: o fio se desenha antes dos cartazes
  temAncoraFoco = 0;
  m6TemFoco = 0;
  // A LUZ DO FOCO: uma varredura por foco novo, nenhuma com a tecla presa.
  float varreFoco = revela_varre(&revVarre,
                                 focoHero ? -1 : foco.fileira * 64 + foco.coluna, agora);
  if (!fileirasOcultas && !vazioQr) brilhosPintar(y);
  if (sensefio_op && sensefio_op() > 0.004f && fioAncora.w > 1.0f) { gfx_recorte(0.0f, 0.0f, NV_TELA_W, NV_TELA_H); sensefio_desenhar(fioAncora, ajustes_home_layout() == HOME_LAYOUT_DINAMICA ? 110.0f : 420.0f); gfx_recorte(0.0f, corte, NV_TELA_W, NV_TELA_H - corte); }
  for (int r = 0; r < (fileirasOcultas || vazioQr ? 0 : nFileiras); r++) {
    TipoFileira tipo = fileiras[r].tipo;
    const float yProx = y + HOME_CAB_H + alturaTotalFil(r) + fileiraGap();
    { const float yRol = y;
      y = subidaFileira(r, y, topoFil);
      subidaAtiva[r] = y > yRol; }
    // No retrato a visibilidade acompanha o recorte real, inclusive antes
    // do primeiro gesto; a memoria do foco nao esconde fileiras acessiveis.
    float fade=alfaFileiraHome(r, y, topoFil, corte);
    if (sensefio_op && r < foco.fileira) fade *= 1.0f - sensefio_op();
    gfx_opacidade_grupo=fade*fade*(3-2*fade)*(1.0f-cinema);
    const float grupoFil = gfx_opacidade_grupo;
    { int n = fileiras[r].n;
      int visivel = y < NV_TELA_H && y + HOME_CAB_H + alturaFil(r) > corte;
      // Fileira que acabou de ganhar itens (o catalogo chegou) ou a volta
      // depois de uma ausencia. So as VISIVEIS: as de baixo ja estarao
      // assentadas quando o foco descer ate elas.
      if (n > 0 && visivel && (reentra || filNAntes[r] == 0))
        filEntraEm[r] = agora + (Uint32)(ordemFil * NV_ENTRA_FIL_MS);
      else if (!visivel)
        filEntraEm[r] = 0;
      if (visivel && n > 0) ordemFil++;
      filNAntes[r] = n;
      // Assentou de vez: zera para o card perguntar de graca.
      if (filEntraEm[r] && (Sint32)(agora - filEntraEm[r]) >
          (Sint32)(NV_ENTRA_MS + NV_ENTRA_PASSO_MS * NV_ENTRA_MAX_COL + 40))
        filEntraEm[r] = 0;
      gfx_opacidade_grupo = grupoFil * revela_entra(filEntraEm[r], 0.0f, agora); }
#ifdef NV_DESKTOP_UI
    desktopRowRect[r]=(GfxRect){homeConteudoX(),fmaxf(corte,y),homeLarguraUtil(),
      fmaxf(0,fminf(NV_TELA_H,y+HOME_CAB_H+alturaTotalFil(r))-fmaxf(corte,y))};
#endif
    float lw = larguraFil(r);
    float lh = alturaFil(r), passo = passoFil(r);
    float artH = lh;
    // `y` é o topo do cabeçalho da fileira; os cards começam depois do título.
    // Separar os dois evita que o título da fileira seguinte seja desenhado
    // sobre a arte da anterior quando a fileira tem cards altos.
    float cardY = y + (tipo == FILEIRA_HEROI ? 62.0f :
                       tipo == FILEIRA_HEROI_DIVIDIDO ? 59.0f : HOME_CAB_H);

    int deitado = editorial(tipo) || tipo == FILEIRA_LARGA || tipo == FILEIRA_HEROI ||
                  ((tipo != FILEIRA_POSTER && tipo != FILEIRA_TOP10_NUM && tipo != FILEIRA_TOP10 && tipo != FILEIRA_CONTINUE && tipo != FILEIRA_POSTER_GRANDE && tipo != FILEIRA_HEROI_DIVIDIDO && tipo != FILEIRA_PALCO &&
                    tipo != FILEIRA_LINHA_TEMPO) &&   // o cartao dela e sempre em pe (ufo31)
                   ajustes_posteres_deitados());
    int rotuloFora = temRotulo(tipo);
    const int rtl = fileiraRtl(r);
    const float somaBordas = rtl ? homeConteudoX() + homeConteudoDireita() : 0.0f;
    if (m6FileiraAtiva(r)) {
      if (y < NV_TELA_H && y + HOME_CAB_H + lh > corte) m6Fileira(r, y, cardY, corte, agora);
      gfx_opacidade_grupo = grupoFil;
      y = yProx;
      continue;
    }
    if (y < NV_TELA_H + 200 && y + HOME_CAB_H + lh > -200) {
      // `catalogTypeSuffixEnabled`. formatCatalogRowTitle (homeUtils.js:62) faz
      // `if (!showTypeSuffix) return base;` — devolve o nome capitalizado e
      // pronto. Aqui o sufixo e tirado no DESENHO e nao na descoberta, senao a
      // preferencia so valeria depois que a rede trouxesse os catalogos de
      // novo — ou seja, so no proximo arranque.
      const char *rotFil = fileiras[r].titulo;
      char semSufixo[96];
      if (!ajustes_sufixo_tipo() && rotFil) {
        const char *corte = strstr(rotFil, " - ");
        const char *ultimo = NULL;
        while (corte) { ultimo = corte; corte = strstr(corte + 3, " - "); }
        if (ultimo && (!strcmp(ultimo + 3, "Filme") || !strcmp(ultimo + 3, "S\xc3\xa9rie")
                       || !strcmp(ultimo + 3, i18n("Filme")) || !strcmp(ultimo + 3, i18n("S\xc3\xa9rie")))) {
          size_t n = (size_t)(ultimo - rotFil);
          if (n >= sizeof semSufixo) n = sizeof semSufixo - 1;
          memcpy(semSufixo, rotFil, n);
          semSufixo[n] = 0;
          rotFil = semSufixo;
        }
      }
      // TITULO DA FILEIRA: BRANCO na fileira focada, cinza secundario nas
      // outras (o #A8ADB5 do titulo do Centro de Controle), esmaecendo pela
      // mola animFocoFil quando o foco muda de fileira.
      const float kFil = animFocoFil[r];
      if (tipo == FILEIRA_SOCIAL) {
        const char *ts = m6_social_titulo_fileira();
        if (ts && ts[0]) rotFil = ts;
      }
      TxtLinha tl;
      // Cabeçalhos compostos (selos, chips e estilos) mantêm o layout próprio.
      const int tituloRtl = rtl && tipo != FILEIRA_CATALOGOS && ajustes_titulo_fil() == 0 &&
          !farol_fileira(fileiras[r].chave) && !sensefileira_eh(fileiras[r].chave) &&
          strncmp(fileiras[r].catId, "ai_", 3) && !fileiras[r].vistosOcultos &&
          strncmp(fileiras[r].chave, CF_PREFIXO, strlen(CF_PREFIXO));
      float fimTit;
      // PRANCHA (dono, 14/12/2026; MM6l2, B9tD42): o titulo fica no MESMO tom
      // #D1D0CD com ou sem foco — quem diz onde esta o foco e o cartao.
      { float k = animFocoFil[r];
        int cr = 0xD1, cg = 0xD0, cb = 0xCD;
        const float maxW = homeRetratoTelefone() ? homeLarguraUtil() - 76.0f : NV_TELA_W - homeConteudoX() - 180.0f;
        const int mudo = tipo == FILEIRA_SOCIAL && ajustes_amigos_estilo() == 3 && !amigosfil_convite();
        const float og = gfx_opacidade_grupo;
        if (tipo == FILEIRA_HEROI_DIVIDIDO) gfx_opacidade_grupo = og * divididoRotuloAlfa(k);
        if (fioNoTitulo(r)) gfx_opacidade_grupo *= 1.0f - sensefio_op();
        fimTit = desenhaTituloFil(r, y, rotFil, cr, cg, cb, k, maxW, !mudo, tituloRtl, &tl);
        gfx_opacidade_grupo = og; }
      // PONTO DE LUZ + MOTIVO DO FAROL (issue 45, PLANO-GOSTO 4.2). O ponto de
      // acento marca a fileira; com o foco num cartaz, a linha "motivo" daquele
      // item aparece sob o titulo (fade de 150 ms; animacoes reduzidas: troca
      // seca). Sem motivo verdadeiro, sem linha — nunca um texto generico.
      if (farol_fileira(fileiras[r].chave)) {
        static char motStr[MAX_FIL][200], motImdb[MAX_FIL][64], vistaChave[MAX_FIL][32];
        static Uint32 motDesde[MAX_FIL];
        static unsigned motGer[MAX_FIL], vistaGer[MAX_FIL];
        static int motCol[MAX_FIL];
        float ar, ag, ab;
        if (farol_registrar_vista) {
          unsigned cg = farol_cena_geracao();
          if (cg != vistaGer[r] || strcmp(vistaChave[r], fileiras[r].chave)) {
            farol_registrar_vista(fileiras[r].chave);
            vistaGer[r] = cg;
            snprintf(vistaChave[r], sizeof vistaChave[r], "%s", fileiras[r].chave);
          }
        }
        const float titY = (ajustes_titulo_fil() == 2 && !homeRetratoTelefone()) ? y + 10.0f : y;
        tfAcento(&ar, &ag, &ab);
        if (sensecard_marca) sensecard_marca((GfxRect){ homeConteudoX(), titY + tl.h * 0.5f - 13.0f, 26.0f, 26.0f }, (0.85f + 0.15f * animFocoFil[r]) * (fioNoTitulo(r) ? 1.0f - sensefio_op() : 1.0f));
        else gfx_cor((GfxRect){ homeConteudoX() + 3.0f, titY + tl.h * 0.5f - 5.0f,
                           10.0f, 10.0f }, 0.5f, ar, ag, ab,
                0.85f + 0.15f * animFocoFil[r]);
        if (foco.fileira == r && !focoHero &&
            foco.coluna >= 0 && foco.coluna < fileiras[r].n) {
          int idxF = fileiraItemIndice(&fileiras[r], foco.coluna);
          int colMot = foco.coluna - (fileiras[r].temDica ? 1 : 0);
          const CatItem *fi = idxF >= 0 ? cat_item(idxF) : NULL;
          // O motivo e da cena adotada e muda so com ela: o cache por
          // (geracao da cena, coluna, imdb publicado) dispensa a trava da
          // cena a cada quadro, e o imdb do cartaz impede a linha de um item
          // que a fileira na tela ja nao tem (revisao FAROL45 r1).
          if (!fi || !fi->imdb[0] || colMot < 0) { motStr[r][0] = motImdb[r][0] = 0; }
          else if (farol_cena_geracao() != motGer[r] ||
                   colMot != motCol[r] ||
                   strcmp(motImdb[r], fi->imdb)) {
            const char *mot = farol_motivo(fileiras[r].chave, colMot,
                                           fi->imdb);
            motGer[r] = farol_cena_geracao();
            motCol[r] = colMot;
            snprintf(motImdb[r], sizeof motImdb[r], "%s", fi->imdb);
            if (!mot) mot = "";
            if (strcmp(mot, motStr[r])) {
              snprintf(motStr[r], sizeof motStr[r], "%s", mot);
              motDesde[r] = agora;
            }
          }
        } else { motStr[r][0] = motImdb[r][0] = 0; }
        if (motStr[r][0]) {
          const float ma = ajustes_animacoes_reduzidas() ? 1.0f
            : fminf(1.0f, (float)(agora - motDesde[r]) / 150.0f);
          const float edY = ajustes_titulo_fil() == 2 ? 10.0f : 0.0f;
          float remW = homeConteudoDireita() - (fimTit + 22.0f);
          if (!homeRetratoTelefone() && remW >= 260.0f) {
            TxtLinha lm = txt_linha_corta(TXT_HERO_META, motStr[r],
                                        168, 173, 181, 255, remW);
            txt_desenhar_alpha(lm, fimTit + 22.0f, titY + edY + (tl.h - lm.h) * 0.5f, ma);
            fimTit += 22.0f + lm.w;
          } else {
            TxtLinha lm = txt_linha_corta(TXT_HERO_META, motStr[r],
                                        168, 173, 181, 255,
                                        homeLarguraUtil() - 40.0f);
            float my = fminf(titY + tl.h + (edY > 0.0f ? 12.0f : 4.0f), cardY - lm.h - 10.0f);
            txt_desenhar_alpha(lm, homeConteudoX() + 18.0f, my, ma);
          }
        }
      }
      if(layout_desktop_ativo() && tipo==FILEIRA_CONTINUE) {
        gfx_icone((GfxRect){fimTit+6,y+(tl.h-24)*.5f,24,24},"aj_chevron-right",.7f,.72f,.75f,1);
        ponteiro_alvo(homeConteudoX(),y,fimTit-homeConteudoX()+36,tl.h,NULL,desktopContinueRow,r,0);
        fimTit+=36;
      }
      if (sensefileira_eh(fileiras[r].chave)) {
        fimTit = desenharSeloSense(fimTit + 16.0f, y, tl.h, animFocoFil[r],
                                   homeConteudoDireita() - 20.0f);
      }
      // A FONTE (Trakt, Simkl...) NAO APARECE NA FILEIRA DE AMIGOS: a pessoa
      // quer saber quem viu e o que achou, nao de onde veio o dado. Ela fica
      // so no perfil do amigo (amigoperfil.c). Era a marca do Trakt aqui.
      if(!strncmp(fileiras[r].catId,"ai_",3)) {
        TxtLinha ai=txt_linha(TXT_HERO_META,"AI-powered",183,192,219,255);
        txt_desenhar(ai,fimTit+22,y+(tl.h-ai.h)*.5f);
      }
      {
        // ORIGEM DA FILEIRA (home.html `.org`): "Trakt · Este aparelho" ao lado
        // do titulo de Continuar e dos Proximos episodios.
        const char *partes[3];
        float chipX = (layout_desktop_ativo() ? fimTit : homeConteudoX() + tl.w) + 22;
        // PRANCHA (FnOT8, B9tD42; dono, 14/12/2026): sem a origem ao lado do
        // titulo; o cabecalho do Continuar leva so o contador a direita.
        int np = 0; (void)partes;
        if (np > 0) {
          char org[96] = "";
          for (int k = 0; k < np; k++) {
            size_t u = strlen(org);
            snprintf(org + u, sizeof org - u, "%s%s", k ? " \xc2\xb7 " : "", i18n(partes[k]));
          }
          TxtLinha lo = txt_linha(TXT_HERO_META, org, 183, 192, 219, 255);
          txt_desenhar(lo, chipX, y + (tl.h - lo.h) * .5f);
          chipX += lo.w + 18.0f;
        }
        // Colecao fixada: identifica tanto os titulos locais quanto o atalho.
        if (!strncmp(fileiras[r].chave, CF_PREFIXO, strlen(CF_PREFIXO))) {
          TxtLinha lc = txt_linha(TXT_HERO_META, i18n("Coleção fixada"), 183, 192, 219, 255);
          txt_desenhar(lc, chipX, y + (tl.h - lc.h) * .5f);
          chipX += lc.w + 18.0f;
        }
        // Chip "vistos ocultos" (#366).
        if (fileiras[r].vistosOcultos) {
          TxtLinha lv = txt_linha(TXT_HERO_META, i18n("vistos ocultos"), 238, 240, 245, 255);
          float py = y + (tl.h - lv.h) * .5f;
          gfx_cor((GfxRect){ chipX - 12.0f, py - 5.0f, lv.w + 24.0f, lv.h + 10.0f }, 0.5f,
                  GFX_TOK_RGB(NV_C_HOME21_C_0A0B0E), 0.62f);
          txt_desenhar(lv, chipX, py);
          chipX += lv.w + 30.0f;
        }
        // Dica de colecoes: o que segurar OK faz.
        if (fileiras[r].tipo == FILEIRA_CATALOGOS && kFil > 0.004f &&
            strncmp(fileiras[r].chave, CF_PREFIXO, strlen(CF_PREFIXO))) {
          TxtLinha lh = txt_linha(TXT_M6_CAP, i18n("Segure OK: fixar na Home · mover · ocultar"),
                                  GFX_TOK_BYTES(NV_C_GLASS_FG_5), NV_C_GLASS_FG_5 & 255u);
          txt_desenhar_alpha(lh, chipX - 4.0f, y + (tl.h - lh.h) * .5f + 6.0f, kFil);
        }
      }
      if (kFil > 0.004f && tipo == FILEIRA_PALCO) {
        int temD = fileiras[r].temDica;
        int col = temD ? colunaDaFileira(r) : colunaDaFileira(r) + 1;
        int tot = fileiras[r].n - (temD ? 1 : 0);
        if (tot < 0) tot = 0;
        if (temD && colunaDaFileira(r) == 0) {
          TxtLinha l = txt_linha(TXT_CW_META, i18n("Dica"), 137, 140, 147, 255);
          txt_desenhar_alpha(l, tituloRtl ? homeConteudoX() : homeConteudoDireita() - l.w, y + (tl.h - l.h) * .5f, kFil);
        } else {
          char current[32], total[32];
          snprintf(current, sizeof current, "%d", col);
          snprintf(total, sizeof total, " / %d", tot);
          TxtLinha n = txt_linha(TXT_ROW_TITULO, current, 243, 242, 239, 255);
          TxtLinha t = txt_linha(TXT_CW_META, total, 137, 140, 147, 255);
          float x = tituloRtl ? homeConteudoX() : homeConteudoDireita() - n.w - t.w;
          txt_desenhar_alpha(n, x, y + (tl.h - n.h) * .5f, kFil);
          txt_desenhar_alpha(t, x + n.w, y + (tl.h - t.h) * .5f, kFil);
        }
      } else if (tipo == FILEIRA_SOCIAL) {
        // Contador solto, sem pilula, e nenhum no convite, no vazio ou
        // carregando (z1XtmW, hSc2e, IgzdA, inQbN).
        if (fileiras[r].n > 0 && !m6_social_carregando() && !amigosfil_convite() && !m6_social_sem_atividade()) {
          char pos[32];
          if (foco.fileira == r && !focoHero) snprintf(pos, sizeof pos, "%d / %d", foco.coluna + 1, fileiras[r].n);
          else snprintf(pos, sizeof pos, "%d", fileiras[r].n);
          TxtLinha lp = txt_linha(TXT_M6_CAP_FORTE, pos, GFX_TOK_BYTES(NV_C_GLASS_FG_5), NV_C_GLASS_FG_5 & 255u);
          txt_desenhar(lp, tituloRtl ? homeConteudoX() : homeConteudoDireita() - lp.w, y + (tl.h - lp.h) * .5f);
        }
      } else if (tipo != FILEIRA_HEROI && tipo != FILEIRA_FICHA) {
        // Os dois textos trocam pela mola da fileira: o total sai primeiro, a
        // posicao entra depois, sem os numeros se cruzarem a meio tom.
        const float kPos = anim_suave((kFil - 0.35f) / 0.65f) * (sensefio_op && r == foco.fileira ? 1.0f - sensefio_op() : 1.0f), kTot = 1.0f - anim_clamp(kFil / 0.35f, 0.0f, 1.0f);
        const int col = colunaFocoFil(r);
        // PRANCHA (FnOT8, xM67d; dono, 14/12/2026): fileira SEM foco mostra o
        // total em cinza a direita ("18"); com foco vira "1 / 18" (abaixo).
        if (kTot > 0.004f && tipo != FILEIRA_CATALOGOS && fileiras[r].n > 0) {
          char tot[16];
          snprintf(tot, sizeof tot, "%d", fileiras[r].n - (fileiras[r].temDica ? 1 : 0));
          TxtLinha lt = txt_linha(TXT_HERO_META, tot, 137, 140, 147, 255);
          txt_desenhar_alpha(lt, tituloRtl ? homeConteudoX() : homeConteudoDireita() - lt.w,
                             y + (tl.h - lt.h) * .5f, kTot);
        }
        if (kPos > 0.004f) {
        int temD = fileiras[r].temDica;
        int nTit = fileiras[r].n - (temD ? 1 : 0);
        char pos[32];
        if (nTit < 0) nTit = 0;
        if (temD && col == 0)
          snprintf(pos, sizeof pos, "%s", i18n("Dica"));
        else if (col < fileiras[r].n)
          snprintf(pos, sizeof pos, "%d / %d", col + (temD ? 0 : 1), nTit);
        else snprintf(pos, sizeof pos, "%s", i18n("Ver tudo"));
        // Pastas (C0fpc, onLTC): contador solto, como o dos amigos.
        if (tipo == FILEIRA_CATALOGOS) {
          TxtLinha lc = txt_linha(TXT_M6_CAP_FORTE, pos, GFX_TOK_BYTES(NV_C_GLASS_FG_5), NV_C_GLASS_FG_5 & 255u);
          txt_desenhar_alpha(lc, homeConteudoDireita() - lc.w, y + (tl.h - lc.h) * .5f, kPos);
        } else {
        TxtLinha lp = txt_linha(TXT_HERO_META, pos, 238, 240, 245, 255);
        float px = tituloRtl ? homeConteudoX() : homeConteudoDireita() - lp.w;
        float py = y + (tl.h - lp.h)*.5f;
        // xJ7IO: o "See all" do cabecalho e texto solto (sem pilula), como o
        // contador ao lado dele nas demais colunas.
        // A3hG4P/J04Sv3: no See all a pilula tambem aparece (dono, 14/12/2026).
        gfx_cor((GfxRect){ px - 16.0f, py - 6.0f, lp.w + 32.0f, lp.h + 12.0f }, 0.5f,
                GFX_TOK_RGB(NV_C_HOME21_C_0A0B0E), 0.62f * kPos);
        txt_desenhar_alpha(lp, px, py, kPos);
        } }
      }
      if (tipo == FILEIRA_SOCIAL) {
#ifdef NV_TOUCH_UI
        ponteiroSocialFileira = r;
        amigosfil_ponteiro(ponteiroSocial);
#endif
        amigosfil_desenhar_tv(homeConteudoX() + bordaX(r), cardY, alturaFil(r), corte,
                           foco.fileira == r && !focoHero, foco.coluna, agora, somaBordas);
        if (foco.fileira == r && !focoHero) temItemFoco = 0;
        y = yProx;
        continue;
      }
      if (tipo == FILEIRA_CATALOGOS) {
        desenhaAtalhos(r, cardY);
        y = yProx;
        continue;
      }

      if (tipo == FILEIRA_PALCO) palcoPasso(r, agora);
      if (tipo == FILEIRA_PALCO) palcoUniao(r, cardY, lw, artH);
      // CARD "VER TUDO" no fim da fileira. Desenhado antes do laco dos cartazes
      // para nao herdar as variaveis dele; ele nao e um titulo e nao usa arte.
      //
      // MEDIDO no web (.home-seeall-card-inner): moldura de 2 px em
      // rgba(255,255,255,0.12) sobre rgba(255,255,255,0.06), seta e rotulo
      // empilhados e centrados. Focado, a moldura acende.
      if (fileiras[r].verTudo) {
        int c = fileiras[r].n;
        float f = animFoco[r][c];
        float esc = 1.0f + escalaDe(tipo) * f;
        float w = lw * esc, h = artH * esc;
        float cx = homeFileiraX(r, c) + lw * 0.5f + xOffTipo(tipo);
        float cy = cardY + artH * 0.5f;
        if (tipo == FILEIRA_PALCO) { float s; palcoGeo(r, c, lw, &cx, &s); w = lw * s; h = artH * s; }
        if (rtl) cx = somaBordas - cx;
        if (cx > -lw * 1.5f && cx < NV_TELA_W + lw) {
          float px = cx - w * 0.5f, py = cy - h * 0.5f;
          // O foco pode aumentar o card. No 4:3 ele nao pode subir sobre o
          // titulo da fileira; a expansão acontece para baixo, preservando a
          // separação visual da referência.
          if (tipo == FILEIRA_DESTAQUE_QUADRADO && py < cardY) py = cardY;
          float raio = raioDe(w, h);
          GfxRect r0 = { px, py, w, h };
          alvoCard(px, py, w, h, r, c);
          if (f > 0.01f) {
            gfx_vidro_elevacao(r0, f, 1.0f);
            if (layout_desktop_ativo() && !ponteiro_mouse()) foco_anel(r0, raio, f, 1.0f);
          }
          float lum = (tipo == FILEIRA_PALCO ? 0.035f : 0.06f) + 0.10f * f;
          // GAteU: o cartao nao tem arte; a luz atras dele e a do ultimo item da
          // fileira, na mesma vaga e na mesma mola do brilho dos outros cartoes.
          if (f > 0.01f && !focoHero && tipo != FILEIRA_SOCIAL && tipo != FILEIRA_CATALOGOS && gfx_home_estilo == 3) {
            const CatItem *ult = cat_item(fileiraItemIndice(&fileiras[r], fileiras[r].n - 1));
            const char *luz = ult ? (ult->backdrop[0] ? ult->backdrop : ult->poster) : NULL;
            if (luz && luz[0]) {
              float asp = tex_aspecto(luz), wF = lw * (1.0f + escalaDe(tipo)), hF = artH * (1.0f + escalaDe(tipo));
              brilhoGuardar(r, r0, (GfxRect){ cx - wF * 0.5f, cy - hF * 0.5f, wF, hF }, luz, lw, asp > 0.01f ? asp : w / h, f);
            }
          }
          gfx_cor(r0, raio, 1, 1, 1, lum);
          if (tipo != FILEIRA_PALCO)
            gfx_rect(r0, 0, GFX_ANEL, 0, 2.0f / h, 0, raio,
                     1, 1, 1, 0.12f);
          if (tipo == FILEIRA_PALCO) {
            float d = 68, x = cx - d * .5f, y0 = cy - 52;
            gfx_anel((GfxRect){x, y0, d, d}, .5f, 2.5f, 1, 1, 1, .8f);
            TxtLinha arrow = txt_linha(TXT_TITULO2, "\xe2\x86\x92", 243, 242, 239, 255);
            TxtLinha label = txt_linha(TXT_CALLOUT, "Ver tudo", 243, 242, 239, 255);
            txt_desenhar(arrow, cx - arrow.w * .5f, y0 + (d - arrow.h) * .5f);
            txt_desenhar(label, cx - label.w * .5f, y0 + d + 20);
          } else {
            // SEE ALL DA PRANCHA (A3hG4P, xJ7IO; dono, 14/12/2026): seta 40,
            // "Ver tudo" 22/600 e a contagem do catalogo em cinza embaixo.
            TxtLinha lr = txt_linha(TXT_M6_LABEL, i18n("Ver tudo"), 243, 242, 239, 255);
            char cont[64] = "";
            int nTot = fileiras[r].n;
            if (nTot > 0)
              snprintf(cont, sizeof cont, nTot == 1 ? i18n("%d título no catálogo")
                                                    : i18n("%d títulos no catálogo"), nTot);
            TxtLinha lc = txt_linha(TXT_M6_CAP, cont, 243, 242, 239, 255);
            float bloco = 40.0f + 12.0f + lr.h + (cont[0] ? 10.0f + lc.h : 0.0f);
            float by = py + (h - bloco) * 0.5f;
            gfx_icone((GfxRect){ px + (w - 40.0f) * 0.5f, by, 40.0f, 40.0f },
                      rtl ? "aj_arrow-left" : "aj_arrow-right", 0.95f, 0.95f, 0.94f, 1.0f);
            txt_desenhar_alpha(lr, px + (w - lr.w) * 0.5f, by + 52.0f, 1.0f);
            if (cont[0]) txt_desenhar_alpha(lc, px + (w - lc.w) * 0.5f, by + 52.0f + lr.h + 10.0f, 0.62f); }
        }
      }

      const float numA = tipo == FILEIRA_TOP10_NUM ? numeraisAlfa(r, agora) : 0.0f;
      // ITEM 4 (plx): recusa no ponto do pedido. A fileira diz se esta em
      // movimento (limiar MOVING_SPEED = 120 px/s, o mesmo da grade) e marca os
      // cartoes fora da tela; o cache recusa so pedido NOVO dessa arte enquanto
      // a fileira corre, antes de enfileirar rede/decode. Parada, nada recusa.
      tex_grade_movendo(fabsf(velX[r]) > 120.0f);
      // A direcao, em cards por quadro, alimenta o nivel 3 (lado que entra)
      // e o tex_lookahead_mover da fileira.
      const float velocidadeTela = rtl ? -velX[r] : velX[r];
      tex_grade_velocidade(velX[r] / passo);
      // Keep partial posters moving inside the strip, with the row's vertical clip.
      if (tipo == FILEIRA_HEROI_DIVIDIDO) {
        float left = homeConteudoX() + bordaX(r) + divPainelW() + NV_DIV_VAO;
        float width = divididoDireita() - left;
        gfx_recorte(fileiraTelaX(r, left, width), corte, width, NV_TELA_H - corte);
      }
      int retomada = r == 0 && retomadaInicialTV();
      for (int passe = 1; passe < 2; passe++) {
        float extraRetomada = 0, empurraAc = 0;   // o que os abertos antes deste empurram
        struct { GfxRect r; float a; } aro[MAX_CARDS]; int nAro = 0;   // o contorno do Sense, por cima dos cards
        for (int c = 0; c < fileiras[r].n; c++) {
          float f = animFoco[r][c];
          if (passe == 0 && f < 0.01f) continue;
          float esc = 1.0f + (retomada ? HOME_CW_FOCO : escalaDe(tipo)) * f;
          if (r == foco.fileira && c == foco.coluna && tipo != FILEIRA_FICHA) esc *= okDip;
          float w = lw * esc, h = artH * esc;
          if (tipo == FILEIRA_FICHA) w += fichaExtraW(r) * anim_clamp(f, 0, 1);
          // EXPANSAO EM REPOUSO. `abre` so e diferente de zero no card focado
          // desta fileira; os DEPOIS dele sao empurrados pela mesma medida.
          //
          // A altura nao entra na conta: na referencia ela nao muda, e o card
          // cresce so para a direita a partir de uma borda esquerda parada.
          float abre = expDe(r, c);
          float larguraAberta = artH * esc * NV_EXP_ASPECTO;
          // Cascata: atraso pela coluna VISIVEL, nao pela absoluta — a
          // fileira rolada ate a coluna 20 entra pelo primeiro card da tela.
          float entra = 1.0f;
          if (filEntraEm[r]) {
            int c0 = passo > 0.0f ? (int)(scrollX[r] / passo) : 0;
            int ordem = c - c0;
            if (ordem < 0) ordem = 0;
            if (ordem > NV_ENTRA_MAX_COL) ordem = NV_ENTRA_MAX_COL;
            entra = revela_entra(filEntraEm[r], ordem * NV_ENTRA_PASSO_MS, agora);
          }
          gfx_opacidade_grupo = grupoFil * entra;
          const float empurra = empurraAc;
          // O empurrao e medido no card aberto COM a escala de foco dele, nao
          // no de escala 1: o aberto mede artH*escF*16/9 e o empurrao contava
          // artH*16/9 — faltavam (escF-1)*artH*16/9 ≈ 40 px, e o vizinho da
          // direita ficava por baixo do aberto ("alguns cards quando abrem
          // ficam por cima do outro", 20/09/2026). Com o vizinho empurrado
          // pela medida certa sobra so a folga normal de um card focado.
          if (abre > 0.0f && c == 0 && fileiras[r].temDica) {
            const float mais = dicaEmpurra(r, w, h);
            empurraAc += mais; w += mais;
          } else if (abre > 0.0f) {
            const float escF = 1.0f + escalaDe(tipo) * f;
            empurraAc += (artH * escF * NV_EXP_ASPECTO - lw * escF) * abre;
            w = lw * esc + (larguraAberta - lw * esc) * abre;
          }
          float cx = homeFileiraX(r, c) + lw * 0.5f
                   + empurra + (w - lw * esc) * 0.5f + xOffTipo(tipo);
          if (tipo == FILEIRA_PALCO) { palcoGeo(r, c, lw, &cx, &esc); if (r == foco.fileira && c == foco.coluna) esc *= okDip; w = lw * esc; h = artH * esc; }
          // Sem levantamento: no web o card focado nao sai do lugar. O que
          // desloca aqui e so a cascata de entrada, e so enquanto ela dura.
          float cy = cardY + artH * 0.5f + (1.0f - entra) * NV_ENTRA_DY
                   - (tipo == FILEIRA_FICHA ? 10.0f * anim_clamp(f, 0, 1) : 0);
          if (retomada) {
            // Cresce a partir do canto superior esquerdo. O próximo cartão
            // acompanha a mola sem perder o vão entre títulos.
            float extra = lw * HOME_CW_FOCO * f;
            cx += extraRetomada + extra * 0.5f;
            cy += artH * HOME_CW_FOCO * f * 0.5f;
            extraRetomada += extra;
          }
          // HERÓI DIVIDIDO: o que já passou fica atrás do painel (pintado depois).
          if (tipo == FILEIRA_HEROI_DIVIDIDO && !divididoCartazVisivel(r, cx, w)) continue;
          // Espelha o centro final, já com escala, expansão e deslocamento dos
          // vizinhos. O mesmo px abaixo alimenta desenho, foco e ponteiro.
          if (rtl) cx = somaBordas - cx;
          if (tipo == FILEIRA_FICHA
              ? cx + w * .5f < -lw || cx - w * .5f > NV_TELA_W + lw
              : cx < -lw * 1.5f || cx > NV_TELA_W + lw) continue;
          // Cartao TOTALMENTE fora da tela (mas dentro da faixa de cull que
          // ainda e desenhada): NIVEL 2, recusa sempre — EXCETO no lado em
          // que a rolagem entra (NIVEL 3): aquele card vira visivel nos
          // proximos quadros, e recusa-lo e o "poster que carrega na frente".
          // O focado nunca conta como fora.
          tex_pedido_fora(
            (cx + w * 0.5f < 0.0f || cx - w * 0.5f > NV_TELA_W) &&
            !(r == foco.fileira && c == foco.coluna)
              ? ((velocidadeTela > 0.0f && cx > NV_TELA_W) ||
                 (velocidadeTela < 0.0f && cx < 0.0f) ? 3 : 2)
              : 0);
          float px = cx - w * 0.5f, py = cy - h * 0.5f;
          // O foco pode aumentar o card. No 4:3 ele nao pode subir sobre o
          // titulo da fileira; a expansão acontece para baixo, preservando a
          // separação visual da referência.
          if (tipo == FILEIRA_DESTAQUE_QUADRADO && py < cardY) py = cardY;

          if (passe == 0) {
            // Sem sombra. Ela existia para separar o card do fundo, mas sobre
            // arte colorida vira um halo escuro em volta do item focado — e o
            // aparelho nao tem isso: la o foco se marca por escala e brilho.
            (void)f;
            continue;
          }
          if (c == 0 && fileiras[r].temDica) {
            if (fileiras[r].dicaFocavel) alvoCard(px, py, w, h, r, c);
            if (!focoHero && focus_indice(&foco, r, c)) {
              ancoraFoco = (GfxRect){ px, py, w, h };
              temAncoraFoco = 1;
              if (!pedidoAbrir && !pedidoTocar) temItemFoco = 0;
            }
            dicaDesenhar(&fileiras[r], (GfxRect){ px, py, w, h }, raioDe(w, h), fileiras[r].dicaFocavel ? f : 0.0f);
            continue;
          }
          alvoCard(px, py, w, h, r, c);
          if (sensecard_contorno && nAro < MAX_CARDS && farol_fileira(fileiras[r].chave) && px < NV_TELA_W && px + w > 0.0f &&
              tipo != FILEIRA_PALCO && tipo != FILEIRA_TOP10_NUM && tipo != FILEIRA_FICHA && tipo != FILEIRA_HEROI && tipo != FILEIRA_REDONDA) {
            aro[nAro].r = (GfxRect){ px, py, w, h }; aro[nAro++].a = 0.42f * (1.0f - anim_clamp(f, 0, 1)) * entra;
          }

          const int idxCat = fileiraItemIndice(&fileiras[r], c);
          // TOP 10 da Dinamica: o numeral mora no vao a esquerda do cartaz e o
          // cartaz, desenhado depois, cobre a ponta direita dele — como na
          // Apple TV. Grande (~60% da altura do cartaz, TXT_RANK_GRANDE), sem
          // sombra: sobre o fundo escuro ele nao precisa de
          // separacao, e a sombra deslocada lia como adesivo. Base do algarismo
          // na base do cartaz. O "10" encolhe para caber no vao em vez de
          // invadir o cartaz anterior. So aparece quando os dez ja existem
          // como textura (numeraisAlfa): entram juntos, nunca um a um.
          if (tipo == FILEIRA_TOP10_NUM) {
            // "1 TOP 10" sob o cartaz (prancha oT09L): o numero no corpo de
            // titulo e o rotulo em caixa alta pequena, alinhados pela base.
            (void)numA; (void)passo; (void)lw;
            char num[8];
            snprintf(num, sizeof num, "%d", fileiraRanking(&fileiras[r], c));
            TxtLinha ln = txt_linha(TXT_M6_TITULO, num, 0xF3, 0xF2, 0xEF, 255);
            TxtLinha lr = txt_linha(TXT_M6_CAP_FORTE, "TOP 10", 0xB4, 0xB3, 0xAF, 255);
            float yb = py + h + 12.0f;
            txt_desenhar(ln, px + 2.0f, yb);
            txt_desenhar(lr, px + 2.0f + ln.w + 10.0f, yb + (ln.h - lr.h) * 0.62f);
          }
          if(tipo==FILEIRA_TOP10 && fileiras[r].stackN) {
            pilhaFoco = focoHero ? 0.0f : f;
            if (pilhaFoco > 0.01f && gfx_home_estilo == 3) {   // Projecao: a luz da arte do painel, como nos outros cartoes
              const char *luz = arte_por_identidade(fileiraItemIndice(&fileiras[r], c * 3), 1);
              float asp = luz && luz[0] ? tex_aspecto(luz) : 0.0f;
              brilhoGuardar(r, (GfxRect){ px, py, w, h }, (GfxRect){ px, py, w, h }, luz, larguraDe(FILEIRA_TOP10),
                            asp > 0.01f ? asp : w / h, pilhaFoco);
            }
            // A pilha tem largura fixa. Em RTL, alinhe-a à borda direita do cartão escalado.
            const float pilhaX = rtl ? px + w - larguraDe(FILEIRA_TOP10) : px;
            desenhaPilha(&fileiras[r], c, fileiras[r].stackN, pilhaX, py, h, 1.0f);
            pilhaFoco = 0.0f;
            if(foco.fileira==r)temItemFoco=0;
            continue;
          }
          if(tipo==FILEIRA_SOCIAL && fileiras[r].ini<0) {
            // ESTADO VAZIO NA COR DE REALCE (nao num roxo fixo) e com a tinta que
            // contrasta com ela; sem repetir "Entre amigos", que ja e o titulo da
            // fileira logo acima (revisao da home, 29/09/2026).
            GfxRect b={px,py,w,h};
            float ar,ag,ab; ajustes_acento(&ar,&ag,&ab);
            int t1=ajustes_tinta_foco(), t2=ajustes_tinta_foco2();
            gfx_cor(b,.055f,ar,ag,ab,1);
            if(f>.01f)gfx_rect(b,0,GFX_ANEL,0,.008f,0,.055f,t1/255.0f,t1/255.0f,t1/255.0f,f);
            txt_desenhar(txt_linha_corta(TXT_CALLOUT,"Nenhuma atividade disponível agora.",t1,t1,t1,255,w-48),px+24,py+24);
            txt_bloco(TXT_CAPTION,i18n("Siga pessoas no Trakt ou adicione amigos do Nuvio."),t2,t2,t2,px+24,py+91,w-48,30.0f,1.0f,2);
            txt_desenhar(txt_linha_corta(TXT_CAPTION,"OK · Conferir conexão",t1,t1,t1,255,w-48),px+24,py+h-50);
            if(foco.fileira==r)temItemFoco=0;
            continue;
          }
          const CatItem *cItem = cat_item_exato(idxCat);
          // LOGO DO CARD ABERTO JA NO FOCO. So era pedido quando o card abria
          // (abre > 0), depois do atraso de expansao: o download so comecava
          // ali, e o logo aparecia atras do card. Pedir agora, na largura do card
          // ABERTO (a mesma do desenho abaixo), usa esse atraso para baixar e
          // decodificar, e nao promove depois por largura diferente.
          if (cItem && cItem->logo[0] && abre <= 0.01f && r == expFileira &&
              c == expColuna && ajustes_expandir_poster() && podeExpandir(r)) {
            float wFim = artH * (1.0f + escalaDe(tipo)) * NV_EXP_ASPECTO;
            const char *uP = artehero_logo_sessao_larg(cItem, wFim * 0.65f);
            if (uP) (void)tex_obter_logo_larg(uP, wFim * 0.65f);
            // A arte deitada tambem, com o foco parado: a fusao comeca pronta.
            if (agora - expDesde > 250u) {
              const char *uD = arte_por_identidade(idxCat, 1);
              if (uD) (void)tex_obter_larg(uD, wFim);
            }
          }
          if(tipo==FILEIRA_SOCIAL && cItem) {
            if(foco.fileira==r)temItemFoco=0;
            // A atividade social precisa de contexto, nao de um segundo hero.
            // Sem painel e sem contorno: o palco neutro da home faz o trabalho
            // de fundo. A imagem tem um papel editorial menor, thumbnail da
            // obra, enquanto autoria e acao respiram diretamente na tela.
            const float conteudoTopo=py+24.0f;
            const float conteudoBase=py+h-24.0f;
            const float arteW=134.0f;
            const float arteX=px+w-24.0f-arteW;
            const char *thumbPath=arte_por_formato(cItem,0);
            if(thumbPath){GLuint thumb=tex_obter_larg(thumbPath,arteW);
              if(thumb){GfxRect tr={arteX,conteudoTopo,arteW,conteudoBase-conteudoTopo};
                gfx_tex_aspect_atual=tex_aspecto(thumbPath);
                gfx_rect(tr,thumb,GFX_CARD,0,0,0,.055f,0,0,0,1);gfx_tex_aspect_atual=0;
              }
            }
            // Avatar maior e centralizado na mesma faixa vertical da arte.
            // O eixo comum deixa a composicao com cara de ficha editorial,
            // em vez de avatar solto no topo e thumbnail separado embaixo.
            float d=120.0f, ax=px+24.0f, ay=py+(h-d)*.5f;
            GfxRect avatar={ax,ay,d,d};
            GLuint foto=cItem->socialAvatar[0]?tex_obter_larg(cItem->socialAvatar,220):0;
            // O foco e um disco atras da imagem, nunca um stroke por cima.
            // Assim as duas circunferencias compartilham o mesmo centro e o
            // aro permanece uniforme inclusive no limite superior da fileira.
            float pad=5.0f*f;
            if(f>.01f)gfx_rect(avatar,0,GFX_DISCO,0,0,0,0,.96f,.96f,.98f,f);
            GfxRect miolo={ax+pad,ay+pad,d-pad*2,d-pad*2};
            gfx_rect(miolo,0,GFX_DISCO,0,0,0,0,.15f,.16f,.18f,1);
            if(foto){gfx_tex_aspect_atual=tex_aspecto(cItem->socialAvatar);
              gfx_rect(miolo,foto,GFX_AVATAR,0,0,0,0,1,1,1,1);gfx_tex_aspect_atual=0;}
            else {char inicial[8]="?";const char *nome=cItem->socialNome[0]?cItem->socialNome:cItem->pais;
              if(nome[0]){size_t z=1;while(z<4 && (nome[z]&0xc0)==0x80)z++;memcpy(inicial,nome,z);inicial[z]=0;}
              TxtLinha l=txt_linha(TXT_TITULO2,inicial,235,236,240,255);txt_desenhar(l,ax+(d-l.w)*.5f,ay+(d-l.h)*.5f);}
            float tx=ax+d+24.0f,tw=thumbPath?arteX-tx-24.0f:w-192.0f;
            TxtLinha nome=txt_linha_corta(TXT_CW_TITULO,cItem->socialNome[0]?cItem->socialNome:cItem->pais,245,245,247,255,tw);
            txt_desenhar(nome,tx,conteudoTopo);
            TxtLinha acao=txt_linha_corta(TXT_MINI,cItem->socialAcao[0]?i18n(cItem->socialAcao):cItem->provNome,181,185,196,255,tw);
            txt_desenhar(acao,tx,conteudoTopo+38.0f);
            TxtLinha titulo=txt_linha_corta(TXT_CW_META,cItem->titulo,228,231,239,255,tw);
            txt_desenhar(titulo,tx,conteudoTopo+92.0f);
            TxtLinha ep=txt_linha_corta(TXT_MINI,(cItem->temporada||!strcmp(cItem->tipo,"series"))?cItem->direcao:i18n("Filme"),181,185,196,255,tw);
            txt_desenhar(ep,tx,conteudoTopo+130.0f);
            TxtLinha fonte=txt_linha_corta(TXT_MINI,cItem->provNome[0]?cItem->provNome:"Trakt",155,161,174,255,tw);
            txt_desenhar(fonte,tx,conteudoBase-14.0f);
            if(f>.1f){TxtLinha ver=txt_linha(TXT_MINI,"Ver perfil",235,237,244,255);txt_desenhar_alpha(ver,tx,conteudoBase-40.0f,f);}
            continue;
          }
          const char *caminho = NULL;
          // Card DEITADO pede arte deitada. No web o poster do card landscape sai
          // de `landscapePoster` -> `background` -> `backdrop` -> `poster`
          // (homeScreen.js:3155), nao do poster 2:3 — usar o retrato aqui faria o
          // shader recortar a cabeca de todo mundo para caber em 16:9.
          // Aberto, o card mostra a arte DEITADA: e para isso que ele abre.
          // Uma funde na outra enquanto a moldura alarga (expArte), e so depois de
          // a deitada estar na memoria.
          // POSTER GRANDE (dono, 14/12/2026): a arte SEM o titulo escrito
          // (o fundo deitado, recortado em 3:4) e a logo separada por cima
          // do painel escuro — o poster ja traz o nome e brigava com o texto.
          caminho = arte_por_identidade(idxCat, tipo == FILEIRA_FICHA ? 0 :
                                        (tipo == FILEIRA_CONTINUE || tipo == FILEIRA_RETORNO) ? 3
                                        : tipo == FILEIRA_POSTER_GRANDE ? 1
                                        : deitado);
          const char *caminhoD = NULL;
          GLuint tD = 0;
          float mist = 0.0f;
          const float wAberto = artH * (1.0f + escalaDe(tipo)) * NV_EXP_ASPECTO;
          if (abre > 0.0f && podeExpandir(r)) {
            caminhoD = arte_por_identidade(idxCat, 1);
            if (caminhoD && caminho && !strcmp(caminhoD, caminho)) caminhoD = NULL;
            if (caminhoD) tD = tex_obter_larg(caminhoD, wAberto);
            expArte[r][c] = tD ? passoMs(expArte[r][c], 1.0f, 180.0f) : 0.0f;
            mist = anim_suave(fminf(expArte[r][c], anim_clamp((abre - 0.12f) / 0.55f, 0.0f, 1.0f)));
          } else if (abre <= 0.0f && c < MAX_CARDS) expArte[r][c] = 0.0f;

          // `!focoHero` E A CONDICAO QUE FALTAVA AQUI, e e o mesmo defeito que
          // o anel de foco ja tinha resolvido dez linhas acima (linha 1747).
          //
          // Com o destaque focado, `foco` continua apontando para a fileira 0,
          // coluna 0 — ele nao e zerado, para que descer devolva a pessoa ao
          // lugar de onde ela saiu. Este bloco roda DEPOIS do destaque no mesmo
          // quadro (cards sao desenhados abaixo dele), entao ele sobrescrevia
          // o itemFoco que o destaque tinha acabado de preencher.
          //
          // Efeito relatado pelo dono: "o hero sempre seleciona o primeiro
          // filme, nao importa qual apareca". Era literal — o OK abria sempre
          // o primeiro card da primeira fileira, porque foi ele o ultimo a
          // escrever em itemFoco antes de app.c ler.
          if (!focoHero && focus_indice(&foco, r, c)) {
            GfxRect aqui = { px, py, w, h };
            itemFoco.indice = idxCat;
            itemFoco.rect   = aqui;
            itemFoco.arte   = mist > 0.5f ? caminhoD : caminho;
            itemFoco.titulo = cItem ? cItem->titulo : NULL;
            itemFoco.genero = cItem ? cItem->genero : NULL;
            itemFoco.meta   = cItem ? cItem->meta : NULL;
            publicarItemFoco();
          }
          // Pede pela largura REAL do card: e esta fileira que multiplica.
          // Com o teto unico de 640 cada poster custava 2,4 MB e o cache
          // estourava com ~40 texturas, despejando o que ainda estava na tela.
          GLuint t = caminho ? tex_obter_larg(caminho,
            tipo == FILEIRA_PALCO || tipo == FILEIRA_REDONDA || tipo == FILEIRA_FICHA ? lw : lw * esc) : 0;
          // ARTE CHEGANDO: so esvanece quem foi visto esperando (revela.h).
          float aArte = revela_arte(&revArte[r][c], t != 0, agora);
          // ANEL DE FOCO: 4 px de #FFFFFF, POR FORA da arte.
          //
          // Era 2 px de #f5f5f5, tirado do `box-shadow` do app WEB. MEDIDO no
          // aparelho de referencia (TCL, mesmo card, mesma fileira): 4 px
          // solidos de #FFFFFF, x 102->105 sem rampa. O nosso media 2 px com
          // antialias (#A1A1A2 -> #C6C6C7 -> #E3E3E4 -> #F3F3F3) e a rampa ja
          // entrava na arte.
          //
          // A 3 m de distancia, 2 px cinza-suave contra 4 px branco solido e a
          // diferenca entre ver onde se esta e procurar o foco na tela. O mesmo
          // valor aparece em card de episodio e botao de detalhe na referencia:
          // e UM numero para o app inteiro (NV_DETW_ANEL ja valia 4 e so era
          // usado no detalhe).
          const float raio = raioDe(w, h);
          // MODO NO CARD: o cartaz em foco diz ao passo se recebe o trailer
          // (ver cartaoTrailerPode/Serve) e, com ele tocando, abre o furo.
          float trailerCard = 0.0f;
          if (!focoHero && focus_indice(&foco, r, c) && cItem &&
              tipo != FILEIRA_CONTINUE && tipo != FILEIRA_RETORNO &&
              tipo != FILEIRA_SOCIAL && tipo != FILEIRA_CATALOGOS &&
              tipo != FILEIRA_HEROI && tipo != FILEIRA_FICHA) {
            int expande = ajustes_expandir_poster() && podeExpandir(r) &&
                          r == expFileira && c == expColuna;
            int deitadoJa = h > 1.0f && w / h >= NV_CARTAO_TRAILER_ASP;
            // INTEIRO NA TELA: o plano nunca recebe retangulo fora dela (no
            // .tpk, #188/#195, mostraria o que esta atras do app). Cartaz que
            // sai da tela tocando deixa de servir e o passo fecha o trailer.
            int naTela = px >= 0.0f && py >= 0.0f && px + w <= NV_TELA_W && py + h <= NV_TELA_H;
            cartaoTrailerItem = idxCat;
            cartaoTrailerRect = (GfxRect){ px, py, w, h };
            cartaoTrailerPode = naTela && (deitadoJa || expande);
            cartaoTrailerServe = naTela && deitadoJa && (!expande || abre >= 0.999f);
            trailerCard = cartaoTrailerAlpha(idxCat, agora);
          }
          // PROJECAO: a luz da arte cai embaixo do cartao em foco. Aqui so se
          // GUARDA; ela e pintada no proximo quadro antes da primeira fileira
          // (brilhosPintar), e nenhum cartao fica sob a luz. O halo atras do
          // cartao saiu de todos os acabamentos (dono, 24/12/2026).
          if (t && f > 0.01f && !focoHero && tipo != FILEIRA_SOCIAL &&
              tipo != FILEIRA_CATALOGOS && gfx_home_estilo == 3) {
            // Aberto, sao DUAS luzes paradas (a do cartaz fechado e a da arte
            // deitada aberta) que se fundem: nenhuma e desfocada de novo pela
            // largura do quadro.
            const float kF = 1.0f + escalaDe(tipo);
            const int fixa = tipo == FILEIRA_PALCO || tipo == FILEIRA_REDONDA;
            float wF = abre > 0.0f ? lw * kF : w * kF / (esc > 0.01f ? esc : 1.0f);
            float hF = h * kF / (esc > 0.01f ? esc : 1.0f);
            GfxRect capa = { px, py, w, h };
            float asp = caminho ? tex_aspecto(caminho) : 0.0f;
            if (mist < 0.999f) {
              int antes = homeBrilhoN;
              brilhoGuardar(r, capa, (GfxRect){ rtl ? px + w - wF : px, py, wF, hF }, caminho, fixa ? lw : lw * esc,
                            asp > 0.01f ? asp : lw / artH, f * aArte * (1.0f - mist));
              // PNG, WebP e GIF podem ter furo; o circulo e o palco nao enchem a caixa.
              if (homeBrilhoN > antes)
                homeBrilho[antes].opaco = !fixa && mist <= 0.0f && aArte >= 0.999f && gfx_opacidade_grupo >= 0.999f &&
                                          !fm1Pede && !(fm1Chave[0] && !strcmp(fileiras[r].chave, fm1Chave)) &&   // F-M1: o cartao anda
                                          !strstr(caminho, ".png") && !strstr(caminho, ".webp") && !strstr(caminho, ".gif");
            }
            if (mist > 0.0f) {
              asp = tex_aspecto(caminhoD);
              brilhoGuardar(r, capa, (GfxRect){ rtl ? px + w - wAberto : px, py, wAberto, artH * kF }, caminhoD, wAberto,
                            asp > 0.01f ? asp : NV_EXP_ASPECTO, f * mist);
            }
          }
          CartaoFoco ck = { r, c, tipo, cItem, caminho, t, aArte, deitado, rotuloFora, abre, esc, f,
                            px, py, w, h, (!focoHero && focus_indice(&foco, r, c)) ? varreFoco : 0.0f,
                            trailerCard, caminhoD, tD, mist };
          pintarCartao(&ck, raio);
          // MARCADOR "PRIMEIRA FILEIRA PINTADA" (#7 do handoff de desempenho,
          // 05/10). "primeira fileira da rede pronta" e "catalogo da rede
          // publicado" (descoberta.c) medem quando o DADO esta pronto; nada
          // media quando ele chegou aos PIXELS — sem este marco nao se mede
          // publicar -> pintar, a janela que a pessoa sente no arranque ("hero
          // sem arte no prazo" e a maior dor de campo medida no D1). Aqui, no
          // primeiro card NORMAL de fileira de verdade que foi PINTADO (o
          // pintarCartao acima): uma unica vez por sessao, no primeiro card —
          // pintar uma fileira inteira so para marcar atrasaria o numero que
          // o marcador existe para medir. Hero/social/top10 nao contam: nao
          // representam a fileira comum da home.
          if (tPrimeiraFileiraPintada < 0 && tipo != FILEIRA_SOCIAL &&
              tipo != FILEIRA_TOP10 && !focoHero) {
            tPrimeiraFileiraPintada = (int)agora;
            marco("primeira fileira pintada");
          }
          if (!focoHero && focus_indice(&foco, r, c)) { cartaoFoco = ck; cartaoFocoRaio = raio; temCartaoFoco = 1;
            snprintf(cartaoFocoArte, sizeof cartaoFocoArte, "%s", caminho ? caminho : "");
            cartaoFoco.caminho = caminho ? cartaoFocoArte : NULL;
            snprintf(cartaoFocoArteD, sizeof cartaoFocoArteD, "%s", caminhoD ? caminhoD : "");
            cartaoFoco.caminhoD = caminhoD ? cartaoFocoArteD : NULL; }


          // Feedback progressivo do gesto, sem duplicar o menu contextual. A
          // barra aparece somente enquanto o mesmo item esta sob pressao;
          // atingido o limiar, ctxmenu ja foi aberto e a soltura e consumida.
          // Mesma guarda: segurar o OK no destaque desenhava a barra de
          // progresso no primeiro card, que nao e o item sob pressao.
          if (!focoHero && okPressionando && okHold > 0.0f &&
              foco_pode_pressao_longa() && focus_indice(&foco, r, c)) {
            float bx = px + NV_HOME_TEXT_GUTTER;
            float bw = w - NV_HOME_TEXT_GUTTER * 2.0f;
            // Os primeiros 150 ms sao um toque: a dica piscava em todo OK.
            float dicaA = anim_clamp((okHold * (float)NV_HOLD_MS - 150.0f) / 120.0f, 0.0f, 1.0f);
            GfxRect trilho = { bx, py + h - 12.0f, bw, 4.0f };
            if (ajustes_vidro()) gfx_vidro_chip(trilho, 0.5f, 0.92f, dicaA);
            else gfx_cor(trilho, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2E3038), 0.92f * dicaA);
            gfx_cor((GfxRect){ bx, trilho.y, bw * okHold, trilho.h },
                    0.5f, GFX_TOK_RGB(NV_C_HOME21_C_EBEDF5), dicaA);
            TxtLinha dica = txt_linha(TXT_MINI,
                                      okHold >= 1.0f ? "Solte para abrir opções"
                                                     : "Segure para opções",
                                      225, 228, 235, 255);
            txt_desenhar_alpha(dica, bx, py + h - 38.0f, 0.92f * dicaA);
          }
        }
        gfx_opacidade_grupo = grupoFil;
        for (int i = 0; i < nAro; i++) sensecard_contorno(aro[i].r, raioDe(aro[i].r.w, aro[i].r.h), aro[i].a);
      }
      if (tipo == FILEIRA_HEROI_DIVIDIDO)
        gfx_recorte(0.0f, corte, NV_TELA_W, NV_TELA_H - corte);
      tex_pedido_fora(0);
      // EM MOVIMENTO: pede a arte do proximo card que vai entrar na borda,
      // antes de a rolagem chegar nele. Parado, o lookahead de repouso cobre.
      { static TexLookahead lado[MAX_FIL];
        int d = tex_lookahead_mover(&lado[r]);
        if (d) {
          // Um passo alem do card que JA entra na borda pela frente: esse ja
          // foi pedido como nivel 3 (ou esta na tela); a pre-busca antecipa
          // o seguinte.
          int c2 = (int)(scrollX[r] / passo) +
                   (d > 0 ? (int)(NV_TELA_W / passo) + 2 : -2);
          if (c2 >= 0 && c2 < fileiras[r].n) {
            int idx2 = fileiraItemIndice(&fileiras[r], c2);
            if (idx2 >= 0)
              tex_lookahead_pedir(arte_por_identidade(idx2,
                (tipo == FILEIRA_CONTINUE || tipo == FILEIRA_RETORNO) ? 3 : deitado),
                lw);
          }
        }
      }
      gfx_opacidade_grupo = grupoFil;
      if (tipo == FILEIRA_LINHA_TEMPO) desenhaLinhaTempo(r, y, cardY + artH, passo, lw, agora, tituloRtl);
      // The single neighbour gradient is fused into the spotlight quad.
      if (tipo == FILEIRA_PALCO) palcoFicha(r, cardY, lw, artH);
      if (tipo == FILEIRA_HEROI_DIVIDIDO) desenhaDividido(r, cardY);
    } else if (tipo == FILEIRA_LINHA_TEMPO) tempoEntraEm[r] = 0;   // fora: redesenha ao voltar
    y = yProx;
  }

  // DEPOIS DA ULTIMA FILEIRA: o aviso de que ha mais catalogo do que caberia.
  //
  // O limite de fileiras corta o que e PEDIDO pela rede, e isso e deliberado
  // (sete fileiras tem de custar sete GET). O que NAO pode acontecer e a pessoa
  // perder uma fileira que ela tinha e nao ter como saber por que — foi o relato
  // do issue #11: "recommended no longer showing up like before".
  //
  // AQUI e nao no topo: e onde quem procura a fileira que faltou vai parar. A
  // rolagem e mirada na fileira em foco, entao esta linha aparece justamente
  // quando o foco chega na ultima, com ~160 px de sobra abaixo dela.
  //
  // O texto diz O CAMINHO e nao so o fato. "Ha mais catalogos" sem dizer onde
  // mudar seria informar e nao resolver.
  { int fora = desc_catalogos_fora() + cortadasPeloLimite;
    if (fora > 0 && nFileiras > 0 && !fileirasOcultas && !vazioQr && m6_ativo()) {
      // Lq3po/heO2O: 41 px abaixo da base da ultima fileira em repouso (o vao
      // do estilo ja esta no `y`), centrado, o caminho terminando em y 1032.
      char aviso[160];
      m6_aviso_fim(y - m6VaoFil(nFileiras - 1) + M6_AVISO_DY, m6AvisoFimTexto(aviso, sizeof aviso, fora),
                   M6_AVISO_CAMINHO, 1.0f - cinema);
    } else if (fora > 0 && nFileiras > 0 && !fileirasOcultas && !vazioQr && layout_tv_ativo()) {
      // Fora da M6: o MESMO aviso centrado da prancha (G93hW) nos tres layouts,
      // e nao o texto solto a esquerda.
      char aviso[160];
      m6_aviso_fim(y - fileiraGap() + HOME_AVISO_DY, m6AvisoFimTexto(aviso, sizeof aviso, fora),
                   M6_AVISO_CAMINHO, 1.0f - cinema);
    } else if (fora > 0 && nFileiras > 0 && !fileirasOcultas && !vazioQr) {
      char aviso[160];
      snprintf(aviso, sizeof aviso,
               fora == 1 ? i18n("Cabe %d fileira a mais aqui")
                         : i18n("Cabem %d fileiras a mais aqui"), fora);
      TxtLinha l = txt_linha(TXT_CAPTION, aviso, 196, 199, 208, 255);
      txt_desenhar_alpha(l, homeConteudoX(), y, 0.92f * (1.0f - cinema));
      { TxtLinha c = txt_linha(TXT_CAPTION2,
                               "Ajustes  ·  Fileiras da Home  ·  Limite de fileiras",
                               150, 152, 160, 255);
        txt_desenhar_alpha(c, homeConteudoX(), y + l.h + 6.0f, 0.92f * (1.0f - cinema)); }
    } }

  // PERGUNTA DE SAIDA. Fica por cima de tudo e some sozinha em 3 s; o segundo
  // Voltar dentro da janela e que fecha (ver home_evento).
  if (sairPerguntadoEm && SDL_GetTicks() - sairPerguntadoEm <= HOME_SAIR_MS) {
    Uint32 decorrido = SDL_GetTicks() - sairPerguntadoEm;
    Uint32 resta = HOME_SAIR_MS - decorrido;
    float aEntra = anim_clamp((float)decorrido / (float)NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f);
    float aSai = anim_clamp((float)resta / (float)NV_MOTION_EXIT_MS, 0.0f, 1.0f);
    float aAviso = fminf(decorrido == 0 ? 1.0f : aEntra, aSai);
    if (m6_ativo()) {
      gfx_sem_recorte();
      m6_aviso_saida(i18n("Aperte Voltar de novo para sair do aplicativo"), aAviso);
      gfx_recorte(recorteX, corte, NV_TELA_W - recorteX, NV_TELA_H - corte);
    } else {
      TxtLinha t = txt_linha(TXT_CAPTION,
                             i18n("Aperte Voltar de novo para sair do aplicativo"),
                             GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      GfxRect caixa = { (NV_TELA_W - t.w - 56.0f) * 0.5f, NV_TELA_H - 118.0f,
                        t.w + 56.0f, t.h + 28.0f };
      gfx_vidro_ou_solido(caixa, 14.0f / caixa.h, GFX_VIDRO_DENS, 1.0f,
                          GFX_TOK_RGB(NV_C_ISLAND_SOLID_FILL_MODAL), 0.96f * aAviso);
      txt_desenhar_alpha(t, caixa.x + 28.0f, caixa.y + 14.0f, 0.98f * aAviso);
    }
  }

  gfx_opacidade_grupo=1;
  // The top mask belongs to the row viewport and follows its transitions.
  if (!fileirasOcultas && !vazioQr && corte < 96.0f &&
      !focoHero && foco.fileira >= 0 && foco.fileira < nFileiras &&
      (fileiras[foco.fileira].tipo == FILEIRA_HEROI ||
       fileiras[foco.fileira].tipo == FILEIRA_HEROI_DIVIDIDO)) {
    float alpha = (1.0f - pd) * (1.0f - cinema);
    float cor[3] = { NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B };
    int dinamica = layoutHome() == HOME_LAYOUT_DINAMICA;
    if (dinamica) memcpy(cor, dinCor, sizeof cor);
    gfx_recorte(0, corte, NV_TELA_W, 96.0f - corte);
    if (dinamica && dinQueda != 1.0f) {
      // Preserve the full-screen background gradient inside the mask viewport.
      gfx_rect((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, GFX_FUNDO_DIN,
               dinQueda, 43.2f / NV_TELA_H, 96.0f / NV_TELA_H, 0,
               cor[0], cor[1], cor[2], alpha);
    } else {
      if (alpha == 1.0f) {
        gfx_recorte(0, corte, NV_TELA_W, fmaxf(0, 43.2f - corte));
        glClearColor(cor[0], cor[1], cor[2], 1);
        glClear(GL_COLOR_BUFFER_BIT);
        gfx_recorte(0, corte, NV_TELA_W, 96.0f - corte);
      } else {
        gfx_cor((GfxRect){0, 0, NV_TELA_W, 43.2f}, 0,
                cor[0], cor[1], cor[2], alpha);
      }
      gfx_rect((GfxRect){0, 43.2f, NV_TELA_W, 52.8f}, 0, GFX_VEU_CSS, 0, 1, 1, 0,
               cor[0], cor[1], cor[2], alpha);
    }
  }
  // DEVOLVE O REBORDO ao sair: a variavel e global e o detalhe, a busca e a
  // biblioteca desenham GFX_CARD tambem. O ajuste e "na Home", entao ele nao
  // pode vazar para as outras telas — mesma disciplina de gfx_opacidade_grupo
  // logo acima.
  gfx_borda_foco_atual = 1.0f;
  gfx_sem_recorte();

  static TexLookahead adiante;
  int parado = tex_lookahead_parado(&adiante, scrollY);
  for (int r = 0; r < nFileiras; r++)
    if (fabsf(velX[r]) > 0.25f) parado = 0;
  if (parado && pd <= 0.001f && cinema <= 0.001f) {
    int primeira = -1, ultima = -1;
    float fy = topoFil - scrollY + bordaPag.x;
    for (int r = 0; r < nFileiras; r++) {
      if (fy < NV_TELA_H + 200 && fy + HOME_CAB_H + alturaFil(r) > -200) {
        if (primeira < 0) primeira = r;
        ultima = r;
      }
      fy += HOME_CAB_H + alturaTotalFil(r) + fileiraGap();
    }
    int dir = adiante.direcao < 0 ? -1 : 1, pediu = 0;
    for (int passo = 1; primeira >= 0 &&
         passo <= tex_residencia_fileiras() && !pediu; passo++) {
      int r = (dir > 0 ? ultima : primeira) + passo * dir;
      if (r < 0 || r >= nFileiras) break;
      TipoFileira tipo = fileiras[r].tipo;
      if (tipo == FILEIRA_SOCIAL || tipo == FILEIRA_CATALOGOS ||
          fileiraEhCanal(&fileiras[r])) continue;
      float lw = larguraFil(r);
      int deitado = editorial(tipo) || tipo == FILEIRA_LARGA || tipo == FILEIRA_HEROI ||
                    (tipo != FILEIRA_TOP10_NUM && tipo != FILEIRA_TOP10 &&
                     tipo != FILEIRA_CONTINUE && tipo != FILEIRA_POSTER_GRANDE && tipo != FILEIRA_HEROI_DIVIDIDO && tipo != FILEIRA_LINHA_TEMPO &&
                     ajustes_posteres_deitados());
      for (int c = 0; c < fileiras[r].n && !pediu; c++) {
        float x = homeFileiraX(r, c);
        if (x < -lw * 1.5f || x > NV_TELA_W + lw) continue;
        int idx = fileiraItemIndice(&fileiras[r], c);
        if (idx < 0) continue;
        const char *cam = arte_por_identidade(idx,
          (tipo == FILEIRA_CONTINUE || tipo == FILEIRA_RETORNO) ? 3 : deitado);
        pediu = tex_lookahead_pedir(cam, lw);
      }
    }
  }
}

// Rede de seguranca, nao o gatilho principal. Numa TV o app raramente sai por
// aqui: a tecla Home do controle mata o processo e este caminho nao roda. Por
// isso a gravacao de verdade e a de repouso, em home_atualizar; esta so pega o
// caso em que a pessoa moveu o foco e saiu antes de completar o repouso.
// Nada a gravar (#95): a posicao na home vive so enquanto o app esta aberto.
void home_encerrar(void) {
  gfx_mini_liberar(&fichaCopy); memset(&fichaCopyKey, 0, sizeof fichaCopyKey);
}
const char *home_perf_tag(void) {
  if (!focoHero && foco.fileira >= 0 && foco.fileira < nFileiras) {
    if (fileiras[foco.fileira].tipo == FILEIRA_PALCO) return "home-stage";
    if (fileiras[foco.fileira].tipo == FILEIRA_REDONDA) return "home-round";
  }
  return "home";
}
void home_perf_style_menu(void) {
  if (!perftv_enabled || focoHero || foco.fileira < 0 || foco.fileira >= nFileiras) return;
  const Fileira *f = &fileiras[foco.fileira];
  ctx_abrir_fileira(f->chave, f->titulo);
}
// Rastro de desempenho (main.c, [qd]): onde o foco esta neste quadro.
const char *home_rastro_foco(void) {
  static char b[160];
  if (focoHero) snprintf(b, sizeof b, "hero");
  else if (foco.fileira >= 0 && foco.fileira < nFileiras)
    snprintf(b, sizeof b, "f%d/%d tipo=%d col=%d \"%.40s\"", foco.fileira, nFileiras,
             (int)fileiras[foco.fileira].tipo, foco.coluna, fileiras[foco.fileira].titulo);
  else snprintf(b, sizeof b, "f%d", foco.fileira);
  return b;
}
int home_retorno_vale(int indice, double posSeg, double durSeg) {
  double p;
  if (indice < 0 || durSeg <= 1.0) return 0;
  p = posSeg / durSeg;
  return p * 100.0 >= (double)ajustes_cw_minimo() && p * 100.0 < ajustes_cw_concluido();
}
void home_registrar_retorno(int indice, double posSeg, double durSeg) {
  int novo = home_retorno_vale(indice, posSeg, durSeg) ? indice : -1;
  if (novo != retomarIndice) { retomarIndice = novo; retomarRev++; }
  else if (novo >= 0) retomarRev++; // atualiza barra/tempo da mesma sessao
  const CatItem *c = novo >= 0 ? cat_item_exato(novo) : NULL;
  snprintf(retomarId, sizeof retomarId, "%s", c ? c->imdb : "");
}
const char *home_retomar_imdb(void) { return retomarId; }
// DISPENSAR o cartao "Retomar agora" (menu do cartao). Esquece o titulo: a
// faixa some e NAO volta numa republicacao (retomarId vazio), so quando uma
// NOVA saida do player a recolocar (home_registrar_retorno). Progresso e sync
// nao sao tocados. Quem segura o titulo fora de "Continuar assistindo"
// (cwretido) solta no passo seguinte do app (cwRetidoSincronizar) e o poe na
// FRENTE da fileira, sem refazer o resto.
void home_retomar_dispensar(void) {
  if (!retomarId[0] && retomarIndice < 0) return;
  retomarId[0] = 0;
  retomarIndice = -1;
  retomarRev++;
  printf("[home] cartao Retomar agora dispensado\n");
  fflush(stdout);
}
// Troca de conta/perfil: o cartao era da pessoa anterior. Solta o hold em
// silencio (sem por o titulo na frente do Continuar da pessoa nova).
void home_retomar_esquecer(void) {
  if (!retomarId[0] && retomarIndice < 0) return;
  retomarId[0] = 0;
  retomarIndice = -1;
  retomarRev++;
  cw_retido_definir("");
}
int home_quer_sair(void) { return sair; }
int home_hero_focado(void) { return focoHero; }
int home_aviso_saida_ativo(void) {
  return sairModalAberto || sairP5.estado != M21_FECHADO ||
         (sairPerguntadoEm != 0 && SDL_GetTicks() - sairPerguntadoEm <= HOME_SAIR_MS);
}
int home_cobre_ilha(void) { return sairModalAberto || sairP5.estado != M21_FECHADO; }
const char *home_texto_aviso_saida(void) { return i18n("Aperte Voltar de novo para sair do aplicativo"); }
void home_sair_modal_abrir(void) {
  sairPerguntadoEm = 0;
  sairFoco = 0;
  sairModalAberto = 1;
  modal21_p5_abrir(&sairP5, MODAL21_FORMA_PERGUNTA,
                   modal21_p5_origem_padrao(), 0.0f,
                   modal21_p5_destino_pergunta(285.0f), (float)NV_R_ISLAND,
                   1, 0, anim_politica_reduzida || ajustes_animacoes_reduzidas());
}
void home_sair_modal_fechar(void) { modal21_p5_fechar(&sairP5); sairModalAberto = 0; }
int home_sair_modal_aberto(void) { return sairModalAberto; }
int home_sair_modal_foco(void) { return sairFoco; }
static void sairPontFocar(int id, int b) { (void)b; sairFoco = id; }
static void sairPontAtivar(int id, int b) {
  (void)b;
  if (!sairModalAberto || !modal21_p5_pode_ativar(&sairP5)) return;
  sairFoco = id;
  if (id == 0) home_sair_modal_fechar();
  else { modal21_p5_fechar(&sairP5); sairModalAberto = 0; sair = 1; }
}
static void sairPontFora(int a, int b) { (void)a; (void)b; home_sair_modal_fechar(); }
void home_sair_modal_desenhar(Uint32 agora) {
  (void)agora;
  if (sairP5.estado == M21_FECHADO) return;
  modal21_p5_desenhar_fundo(&sairP5, 1.0f);
  float ca = sairP5.alfaConteudo;
  if (ca <= 0.01f) return;
  GfxRecorteAnt rec = modal21_p5_recorte_iniciar(&sairP5);
  GfxRect box = sairP5.destino;
  float pad = MODAL21_PERGUNTA_PAD;
  float areaW = box.w - 2.0f * pad;
  float y = modal21_cabecalho_relogio(box, pad, box.y + pad, i18n("Sair do Nuvio?"), ca);
  txt_bloco_corta_bruto(TXT_PAPEL_BODY_L, i18n("O que você estava assistindo continua de onde parou."),
                        GFX_TOK_BYTES(NV_C_GLASS_FG), box.x + pad, y, areaW, MODAL21_LINHA,
                        ca * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  const char *r0 = i18n("Ficar");
  const char *r1 = i18n("Sair");
  float natW[2] = { modal21_botao_largura(r0, NULL), modal21_botao_largura(r1, NULL) };
  float outW[2] = { natW[0], natW[1] };
  modal21_botoes_dividir(areaW, 2, natW, outW);
  float by = box.y + box.h - pad - MODAL21_BOTAO_H;
  float bx = box.x + pad;
  modal21_botao((GfxRect){ bx, by, outW[0], MODAL21_BOTAO_H }, r0, NULL, sairFoco == 0, MODAL21_BTN_NORMAL, ca);
  modal21_botao((GfxRect){ bx + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H }, r1, NULL, sairFoco == 1, MODAL21_BTN_NORMAL, ca);
  if (sairModalAberto && ca > 0.3f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, sairPontFora, 0, 0);
    ponteiro_alvo(box.x, box.y, box.w, box.h, NULL, NULL, 0, 0);
    ponteiro_alvo(bx, by, outW[0], MODAL21_BOTAO_H, sairPontFocar, sairPontAtivar, 0, 0);
    ponteiro_alvo(bx + outW[0] + MODAL21_BOTAO_GAP, by, outW[1], MODAL21_BOTAO_H, sairPontFocar, sairPontAtivar, 1, 0);
  }
  modal21_p5_recorte_encerrar(rec);
}
float home_din_hero_alfa(void) { return m6DinHeroAlfa(); }
float home_scroll_y_dbg(void) { return scrollY; }
// Harness de provas: para o carrossel automatico do destaque (o mesmo efeito
// de heroAutoDesligado da seta esquerda) sem navegar. As capturas em repouso
// nao podem cair no meio de um deslize — duas artes abertas na emenda leem
// como costura vertical na prova.
//
// heroAutoDesligado NAO BASTA: no software rendering cada quadro passa de 1,5
// s de relogio, o reentra lê isso como "voltou de outra tela" a cada poucos
// quadros e rearma o carrossel — o Widow's Bay que invadia o ORRNq (que so
// aceita o Fallout da posicao inicial). A trava propria do harness ninguem
// rearma.
#ifdef NV_SHOT_HOOKS
void home_teste_carrossel_parado(int parado) {
  heroTesteParado = parado ? 1 : 0;
  heroAutoDesligado = parado ? 1 : 0;
}
#endif
int home_brilhos_ativos(int r, float outAlfa[4]) {
  if (outAlfa) for (int i = 0; i < 4; i++) outAlfa[i] = 0.0f;
  if (r < 0 || r >= nFileiras || r >= MAX_FIL) return 0;
  float top[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
  int n = 0;
  int lim = fileiras[r].n + (fileiras[r].verTudo ? 1 : 0);
  if (lim > MAX_CARDS) lim = MAX_CARDS;
  for (int c = 0; c < lim; c++) {
    float v = m6BriA[r][c];
    if (v <= 0.004f) continue;
    n++;
    for (int k = 0; k < 4; k++) {
      if (v > top[k]) {
        for (int m = 3; m > k; m--) top[m] = top[m - 1];
        top[k] = v;
        break;
      }
    }
  }
  if (outAlfa) for (int i = 0; i < 4; i++) outAlfa[i] = top[i];
  return n;
}

static int home_ancora_foco_(GfxRect *out) {
  if (!temAncoraFoco || !out) return 0;
  *out = ancoraFoco;
  return 1;
}

static int home_item_focado_(HomeItem *out) {
  if (!out || !temItemFoco || !perfis_sessao_atual(itemFocoSessao) ||
      itemFocoCatalogo != cat_revisao()) return 0;
  *out = itemFoco;
  return 1;
}

int home_n_artes(void) { return nBd; }
// Quando ha catalogo, a arte vem dele (na ordem certa, casada com o titulo);
// sem catalogo, cai na varredura da pasta.
const char *home_backdrop(int i) {
  const CatItem *c = cat_item_exato(i);
  return c && c->backdrop[0] ? c->backdrop : NULL;
}
const char *home_arte(int i) { return (nBd && i >= 0 && i < nBd) ? bd[i] : NULL; }

int home_farol_alvo(const HomeItem *it, HomeFarolAlvo *out) {
  if (out) memset(out, 0, sizeof *out);
  if (!farolAlvoPend.ativo) return 0;
  const int pagina = !strcmp(farolAlvoPend.id, "pagina");   // escolhido numa pagina do Sense, nao no card
  FarolDica d;
  const CatItem *ci = (it && it->indice >= 0) ? cat_item(it->indice) : NULL;
  int ok = it && out &&
           !sofaAtivoNaHome() &&
           perfis_sessao_atual(farolAlvoPend.sessao) &&
           farolAlvoPend.catRev == cat_revisao() &&
           (pagina || farolAlvoPend.dicaGer == faroldica_geracao()) &&
           farolAlvoPend.dia == faroldica_dia_atual() &&
           farolAlvoPend.indice == it->indice &&
           ci && farolAlvoPend.imdb[0] && !strcmp(ci->imdb, farolAlvoPend.imdb) &&
           (pagina || (faroldica_atual(&d) && d.ativa && (d.acao == FP_ACAO_TOCAR || d.tocavel) &&
           d.perfil == farolAlvoPend.perfil &&
           !strcmp(d.id, farolAlvoPend.id) &&
           !strcmp(d.alvo, farolAlvoPend.imdb)));
  if (ok) {
    out->indice = farolAlvoPend.indice;
    snprintf(out->imdb, sizeof out->imdb, "%s", farolAlvoPend.imdb);
    snprintf(out->tipo, sizeof out->tipo, "%s", farolAlvoPend.tipo);
    out->temporada = farolAlvoPend.temporada;
    out->episodio = farolAlvoPend.episodio;
  }
  farolAlvoLimpar();
  return ok ? 1 : -1;
}

// Consome o pedido de abrir: quem le, zera. Assim o OK vale uma vez so, mesmo
// que o quadro demore.
static void usoAbriu(void) {
  const CatItem *ci = temItemFoco ? cat_item_exato(itemFoco.indice) : NULL;
  if (!usofil_abriu) return;
  if (focoHero) usofil_abriu(NULL, NULL); else if (foco.fileira >= 0 && foco.fileira < nFileiras) usofil_abriu(fileiras[foco.fileira].chave, ci ? ci->imdb : "");
}
int home_pediu_abrir(void) {
  int v = pedidoAbrir;
  pedidoAbrir = 0;
  if (v) { const int preso = itemPresoDevolver(); farolAlvoLimpar(); if (preso < 2) usoAbriu(); }
  return v;
}
// "Ver detalhes" do menu do cartao de retomada (#350): OK ali toca, e a pagina
// do titulo ficava sem porta. O foco nao mudou, entao e o mesmo pedido que o OK
// faria com "OK no card = abre a pagina": app.c o atende por abrirTitulo.
void home_pedir_abrir(void) { farolAlvoLimpar(); itemPreso.ativo = 0; pedidoAbrir = 1; }
// O card focado e de retomada e o OK nele TOCA (Ajustes > Continuar)?
int home_foco_retomada(void) {
  const Fileira *s;
  if (focoHero || foco.fileira < 0 || foco.fileira >= nFileiras) return 0;
  s = &fileiras[foco.fileira];
  return strcmp(s->chave, "upcoming_section") &&
         (s->tipo == FILEIRA_CONTINUE || s->tipo == FILEIRA_RETORNO ||
          !strcmp(s->chave, "continue_watching"));
}
int home_pediu_tocar(void) { int v = pedidoTocar; pedidoTocar = 0; if (v && itemPresoDevolver() < 2) usoAbriu(); return v; }

// Consome o pedido de abrir o menu lateral: quem le, zera.
int home_pediu_menu(void) { int v = pedidoMenu; pedidoMenu = 0; return v; }
int home_pediu_relogio(void) { int v = pedidoRelogio; pedidoRelogio = 0; return v; }
int home_pediu_ilha(void) { return home_pediu_relogio(); }

// CARROSSEL DA DINAMICA (detail.c): os titulos da fileira em foco, na ordem
// da fileira, e a posicao do card focado entre eles. So nas fileiras de
// TITULO: destaque, pilha do Top 10, colecoes (atalhos de pasta) e canais
// devolvem 0 e a pagina abre como nos outros layouts. O "Ver tudo" nao e
// titulo e nao entra.
int home_fileira_titulos(int *out, int max, int *pos) {
  const Fileira *fl;
  int c, n = 0;
  if (pos) *pos = -1;
  if (layoutHome() != HOME_LAYOUT_DINAMICA || focoHero) return 0;
  if (foco.fileira < 0 || foco.fileira >= nFileiras) return 0;
  fl = &fileiras[foco.fileira];
  if (fl->tipo == FILEIRA_CATALOGOS || fileiraEhCanal(fl)) return 0;
  if (fl->tipo == FILEIRA_TOP10 && fl->stackN) return 0;
  // CONTINUAR ASSISTINDO NAO ABRE O CARROSSEL (pedido do dono, 01/10): OK no
  // CW faz o que fazia antes dele — toca direto ou abre o detalhe direto,
  // conforme Ajustes > Continuar. Vale para a "Retomar agora" e para o CW no
  // estilo poster (FILEIRA_NORMAL, identificado pela chave), e para os
  // "Proximos episodios", que tambem nao sao fileira de catalogo.
  if (fl->tipo == FILEIRA_CONTINUE || fl->tipo == FILEIRA_RETORNO ||
      !strcmp(fl->chave, "continue_watching") || !strcmp(fl->chave, "upcoming_section"))
    return 0;
  if (foco.coluna < 0 || foco.coluna >= fl->n) return 0;
  for (c = 0; c < fl->n && n < max; c++) {
    int i = fileiraItemIndice(fl, c);
    if (i < 0 || !cat_item(i)) continue;
    if (c == foco.coluna && pos) *pos = n;
    out[n++] = i;
  }
  if (pos && *pos < 0) return 0;
  return n;
}

// Leva o foco da fileira para o titulo `indice` do catalogo (o que o
// carrossel deixou em cena), para o Voltar cair nele. A rolagem horizontal
// segue o foco sozinha no proximo home_atualizar.
void home_focar_titulo(int indice) {
  const Fileira *fl;
  int c;
  if (focoHero || foco.fileira < 0 || foco.fileira >= nFileiras) return;
  fl = &fileiras[foco.fileira];
  for (c = 0; c < fl->n; c++)
    if (fileiraItemIndice(fl, c) == indice) {
      foco.coluna = c;
      foco.colunaLembrada[foco.fileira] = c;
      // A FILEIRA JA FICA NO LUGAR FINAL: o cartao do carrossel encolhe ate o
      // cartaz, e o detalhe le onde ele esta num quadro so (ver detail.c,
      // carEsperaRect) — com a rolagem ainda andando o alvo fugiria.
      scrollX[foco.fileira] = alvoScrollFil(foco.fileira, c, scrollX[foco.fileira], 0.0f);
      velX[foco.fileira] = 0.0f;
      return;
    }
}

void home_abrir_sessao(void) {
  Uint32 agora = SDL_GetTicks();
  home_ir_topo();
  // So estado derivado/transitorio. A arte cacheada pode ser reutilizada;
  // escolhas e dados persistidos continuam sendo do perfil que os carregou.
  temItemFoco = temCartaoFoco = 0;
  farolAlvoLimpar(); itemPreso.ativo = 0;
  memset(&itemFoco, 0, sizeof itemFoco);
  memset(&cartaoFoco, 0, sizeof cartaoFoco);
  gfx_mini_liberar(&fichaCopy); memset(&fichaCopyKey, 0, sizeof fichaCopyKey);
  itemFocoSessao = 0; itemFocoCatalogo = 0;
  sair = pedidoAbrir = pedidoTocar = pedidoMenu = pedidoRelogio = 0;
  pedidoSocial = pedidoPessoaSocial = pedidoGuia = pedidoBiblioteca = 0;
  memset(&pessoaSocial, 0, sizeof pessoaSocial); guiaId[0] = 0;
  okDesde = 0; okPressionando = okLongDisparado = okConsumirSoltura = 0;
  okHold = 0.0f;
  backDesde = 0; backPressionando = backLongDisparado = backConsumirSoltura = 0;
  memset(&dicaCache, 0, sizeof dicaCache);
  dicaCacheGer = ~0u; dicaCacheItensRev = ~0u;
  dicaCacheDia = -1; dicaCenaGer = ~0u; dicaSalva = 0;
  faroldica_esquecer();
  home_retomar_esquecer();
  nFileiras = nStreamBarra = nProxHome = 0;
  memset(fileiras, 0, sizeof fileiras);
  filsAplicadas = prefsAplicadas = -1;
  memset(animFoco, 0, sizeof animFoco);
  memset(m6BriA, 0, sizeof m6BriA);
  m6DinHeroRedA = 1.0f;
  memset(revArte, 0, sizeof revArte); revVarre = (RevelaVarre){ -1, 0, 0 };
  memset(filEntraEm, 0, sizeof filEntraEm); memset(filNAntes, 0, sizeof filNAntes);
  memset(bordaFil, 0, sizeof bordaFil); memset(&bordaPag, 0, sizeof bordaPag);
  memset(numPedidoEm, 0, sizeof numPedidoEm); memset(numProntoEm, 0, sizeof numProntoEm);
  memset(palcoPos, 0, sizeof palcoPos); memset(palcoUlt, 0, sizeof palcoUlt);
  memset(palcoMov, 0, sizeof palcoMov);
  memset(tempoCol, 0, sizeof tempoCol); memset(tempoAno, 0, sizeof tempoAno);
  memset(tempoEntraEm, 0, sizeof tempoEntraEm); memset(tempoUlt, 0, sizeof tempoUlt);
  fileirasVistasEm = 0;
  expZerar();
  hb.indice = -1;
  heroAtual = heroAnterior = heroPendente = 0;
  heroDesejado = heroTardeItem = heroPreItem = heroPreLogado = heroInfoItem = -1;
  heroPendenteEm = heroUltTecla = agora;
  heroDesejadoEm = heroTardeEm = heroPreDiagEm = 0;
  heroSai = 0.0f; heroEntra = heroDesliza = 1.0f;
  heroDeslizaDir = heroDirDesejado = heroAutoDesligado = heroOcultoAntes = 0;
  heroTrocaEm = agora + NV_HERO_INTERVALO_MS;
  heroSetN = heroSetCat = heroSetNFil = 0;
  heroSetRev = heroSetFilRev = heroSemente = 0;
  heroVizBase = -1; heroVizFeito = 0; heroVizTentaEm = 0;
  memset(&heroTempo, 0, sizeof heroTempo);
  if (trailer_aberto() && trailer_dono() == TRAILER_DONO_HOME) trailer_fechar();
  heroTrailerItem = cartaoTrailerItem = -1;
  heroTrailerImdb[0] = heroTrailerYoutubeId[0] = 0;
  heroTrailerDesde = heroTrailerPreparandoAte = 0;
  heroTrailerTentado = heroTrailerFonte = heroTrailerAppleFalhou = heroTrailerQual = 0;
  heroTrailerFalhas = 0; heroTrailerFade = 0.0f;
  heroTrailerNoCartao = cartaoTrailerPode = cartaoTrailerServe = 0;
  trailercinema_zerar(&heroCinema);
  dinColArte[0] = dinColAntes[0] = 0; dinColAlfa = 0.0f; dinColT = 1.0f; dinUlt = 0;
  dinArteVista[0] = dinArteAssentada[0] = 0; dinVistaDesde = 0;
  for (int i = 0; i < 3; i++) dinCor[i] = dinAlvo[i] = DIN_CINZA[i];
  dinQueda = dinQuedaAlvo = 1.0f;
  homePreviewRestaurarLocal();
}


// ESCALA DE TEXTO E COMPONENTES (escala.h): a home mede e desenha na tela
// virtual real / texto; so os cartazes voltam ao tamanho real (gfx_poster_k).
// As entradas publicas ligam a camada. Os retangulos de foco sao sempre em
// pixels da tela real (home.h), inclusive durante o desenho de outra camada.
static float homeUnidade(void) { return gfx_escala_txt(); }
void home_evento(const SDL_Event *e) { TXT_INI(); home_evento_(e); TXT_FIM(); }
void home_atualizar(float dt, Uint32 agora) { TXT_INI(); home_atualizar_(dt, agora); TXT_FIM(); }
// heroArteRect is layer px: the trailer step runs in the same layer (#205).
void home_trailer_passo(int topo, float dt, Uint32 agora) { TXT_INI(); home_trailer_passo_(topo, dt, agora); TXT_FIM(); }
// M6 (Fluxo 01, hero fixo): as pranchas medem px de TELA a 1920x1080, entao a
// Home M6 desenha fora da camada do tamanho do texto (escala 1). Os retangulos
// que saem daqui para outras telas (ancora do menu, item em foco, arte do
// hero) voltam para a unidade da camada em m6Camada.
void home_desenhar(Uint32 agora) {
  gfx_home_estilo = ajustes_cartao_acab() + 1;
  TXT_INI();
  if (m6_ativo()) { float a = gfx_escala(); gfx_escala_sair(1.0f); home_desenhar_(agora); gfx_escala_sair(a); }
  else {
    // UMA COR DE FUNDO SO. A base da Moderna e do Padrao e $bg-neutral e as
    // rampas do destaque dissolviam em NV_COR_FUNDO, um cinza um pouco mais
    // claro: na borda da arte sobrava uma emenda vertical. Durante o desenho da
    // Home a rampa usa a mesma cor da base; a Dinamica tem fundo proprio.
    float antes[3];
    memcpy(antes, nv_cor_fundo_viva, sizeof antes);
    if (layoutHome() != HOME_LAYOUT_DINAMICA) {
      nv_cor_fundo_viva[0] = GFX_HEXBYTE_F(NV_C_BG_NEUTRAL >> 24);
      nv_cor_fundo_viva[1] = GFX_HEXBYTE_F((NV_C_BG_NEUTRAL >> 16) & 255u);
      nv_cor_fundo_viva[2] = GFX_HEXBYTE_F((NV_C_BG_NEUTRAL >> 8) & 255u);
    }
    home_desenhar_(agora);
    memcpy(nv_cor_fundo_viva, antes, sizeof antes);
  }
  TXT_FIM();
}
int home_cartao_foco_por_cima(int indice) {
  int r;
  TXT_INI();
  if (m6_ativo()) { float a = gfx_escala(); gfx_escala_sair(1.0f); r = home_cartao_foco_por_cima_(indice); gfx_escala_sair(a); }
  else r = home_cartao_foco_por_cima_(indice);
  TXT_FIM();
  return r;
}
int home_ancora_foco(GfxRect *out) {
  float u = homeUnidade();
  if (!home_ancora_foco_(out)) return 0;
  out->x *= u; out->y *= u; out->w *= u; out->h *= u;
  return 1;
}
int home_item_focado(HomeItem *out) {
  float u = homeUnidade();
  if (!home_item_focado_(out)) return 0;
  out->rect.x *= u; out->rect.y *= u; out->rect.w *= u; out->rect.h *= u;
  return 1;
}
