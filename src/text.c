#ifdef NV_ANDROID
#include <unistd.h>   // access (fontes de /system/fonts)
#endif
#include "text.h"
#include "txtprata.h"
#include "legfontes.h"
#include "sdlcompat.h"
#include "dobra.h"
#include "idioma.h"
#include "ajustes.h"
#include "gfx.h"
#include "uisizing.h"
#include "layout.h"
#include "marco.h"
#include "bidi.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

// 1 = italic lines are drawn upright and sheared by the app, because the
// SDL_ttf linked at run time is older than 2.0.18 and its TTF_STYLE_ITALIC
// spaces letters wrongly (LG firmware). Set by txt_iniciar; see inclinar,
// next to rasterLinha.
static int italicoProprio = 0;

// Quantas linhas de texto ficam guardadas ao mesmo tempo.
//
// 256 chegou ao limite quando a pagina de titulo passou a ter a secao de
// comentarios: cada cartao sao ~7 linhas (nome, cinco de texto e o rodape) e
// eles convivem com episodios, elenco, abas, sinopse e as duas linhas de meta.
// Passando do teto, o LRU despeja linhas que a PROPRIA TELA ainda vai desenhar
// no mesmo quadro; elas voltam pela fila de TXT_POR_QUADRO, duas por vez, e
// sao despejadas de novo. E esse laco que aparece como o texto "piscando".
//
// 512 nao muda o custo de busca (a sondagem parte do hash e para no primeiro
// buraco) nem o de rasterizacao. Custa memoria de textura para linhas que nao
// estao na tela — o preco de nao rerasterizar as que estao.
//
// 1000 desde que a linha comum virou uma lista de glifos do atlas (poucas centenas
// de bytes): numa sessao na TCL a tabela de 512 despejava 30-40 linhas a cada 3 s, e
// todas voltavam a ser montadas ao rolar de volta. O teto de linhas com textura
// PROPRIA continua 512. Menor que ATLAS_TEX_MASK (o numero do slot vai na marca).
#define MAX_LINHAS 1000
#define MAX_LINHAS_TEX 512

typedef struct {
  float dx, dy, w, h;
  float u0, v0, u1, v1;
  unsigned char pagina;
} AtlasPosGlifo;

// Tudo o que decide a imagem de uma linha, com o texto em hash e tamanho.
typedef struct { unsigned long long h; unsigned n; int trk, esc; unsigned short estilo;
                 unsigned char fam, enf, var, cam, piso; } LinhaDe;

typedef struct {
  char chave[288];
  unsigned long hash;   // FNV-1a da chave, para pular o strcmp
  LinhaDe cru;          // o pedido como o chamador o fez (lcMem)
  TxtLinha linha;
  float larg;           // txt_tracking: a largura com o espacamento
  unsigned long uso;
  unsigned long quadroUso;
  int ocupado;
  AtlasPosGlifo *glifos;
  char *atlasTexto;
  TxtEstilo atlasEstilo;
  TxtFamilia atlasFamilia;
  int atlasCamada;
  GLuint fallbackTex;
  int nGlifos, atlasLarguraPx, atlasAlturaPx;
  int atlasTrk; float atlasTrkPx;   // linha de txt_tracking: o espaco entre as letras
  unsigned atlasLote;   // o envio em que os glifos dela sobem (atlasEnviar)
  unsigned char atlasOk;
} Entrada;

// Fator entre o pixel do BUFFER e o pixel de layout. As fontes sao abertas em
// `corpo * escala` e a linha cacheada guarda a medida DIVIDIDA por ele, entao
// todo o resto do app continua medindo em 1920x1080 enquanto o glifo tem a
// resolucao real da tela.
//
// Sem isto o texto era rasterizado a 1080p e ampliado ao dobro na TV 4K — que
// e exatamente o borrao que o dono viu comparando com o app web, onde o
// navegador rasteriza no devicePixelRatio.
static float escalaTxt = 1.0f;
// Only provider text opts into verbatim glyphs; UI modes retain their policy.
static int addonVerbatim;
static char addonEmojiPath[600];
static void addonEmojiFechar(void);
static void addonLayoutFechar(void);
// CAMADA AMPLIADA (gfx.h, "Tamanho da interface"). Dentro de uma camada com
// gfx_escala() != 1 o texto e rasterizado em `corpo * escalaTxt * s` e a
// linha guarda a medida dividida por esse fator: o layout da camada mede em
// unidades virtuais e o glifo sai com a resolucao do tamanho final, nunca uma
// textura de 1x esticada. A camada 0 e o caminho de sempre, intocado; a 1 tem
// as proprias fontes, abertas sob demanda sobre os mesmos bytes, e as proprias
// linhas no cache (a chave leva o fator).
//
// VARIAS CAMADAS AO MESMO TEMPO (04/10). Eram duas (1x e "a ampliada"), e a
// ampliada fechava tudo quando o fator mudava. Mas um mesmo quadro pode
// desenhar em DOIS fatores diferentes de 1: Ajustes a 80% e, por cima, a
// pilula do menu no fator fixo dele (0,9, layout Dinamica). Cada quadro
// trocava 0,8 -> 0,9 -> 0,8, fechava as fontes e despejava as linhas da
// outra: 62 linhas rasterizadas de novo POR QUADRO (tests/ajustes_shot.c,
// NUVIO_SHOT_TXT). No Mac cabe no orcamento; na TV o orcamento por quadro
// (TXT_MS_QUADRO) acaba antes, e o que vem depois na ordem do desenho (os
// chips do resumo, as dicas, o rotulo da pilula) ficava sem texto para
// sempre. Agora cada fator tem a sua casa (TXT_NCAM - 1 fatores vivos); a
// casa menos usada so e reaproveitada quando aparece um fator novo.
// 18/10: quatro fatores vivos num quadro so da Biblioteca com a interface em 85%
// (topo 1,02, grade 0,85, menu 0,78, camadas ESCALA_INI 0,723): com tres casas
// elas se despejavam a cada quadro e o texto do selo "Assistido" sumia/piscava
// na C9. Cinco fatores vivos.
// Telefone (touch): Detail + folha de fontes somam 6+ fatores no mesmo quadro
// (0,68 0,85 1,09 1,14 1,46 1,85); com 5 casas elas se despejam a cada quadro e
// a folha nunca ganha texto. Doze casas.
#ifdef NV_TOUCH_UI
#define TXT_NCAM 12
#else
#define TXT_NCAM 6
#endif
static int camada;
static char arabeBoldCaminho[600];   // Real Sans Arabic Bold (#335), set by txt_iniciar
static char naskhBoldCaminho[600];   // Matching Bold for the Naskh fallback
static int arabeCorpo;
static void arabeBoldFechar(void);
static int pisoCam[TXT_NCAM];
static float escCamSlot[TXT_NCAM];   // o fator de cada casa (0 = livre; a 0 e sempre 1x)
static unsigned long usoCam[TXT_NCAM];
static unsigned long relogioCam;
#define escCam (escCamSlot[camada])
#define ESC_T (camada ? escalaTxt * escCam : escalaTxt)
static TTF_Font *fontesCam[TXT_NCAM][TXT_FAMILIA_N][TXT_NFONTES];
#define fontes (fontesCam[camada])
static TxtFamilia fonteInterface = TXT_FAMILIA_INTER;
static TxtFamilia fonteInterfaceFallback = TXT_FAMILIA_INTER;

// Os arquivos TTF dos tres pesos, LIDOS UMA VEZ e mantidos vivos enquanto o app
// vive: as faces do FreeType leem deles sob demanda, entao liberar aqui e
// leitura de memoria liberada no primeiro glifo novo. Sao ~900 KB no total.
// `donoPeso` marca quais ponteiros sao proprios: pesos que apontam para o mesmo
// arquivo compartilham o buffer e so um deles libera.
static unsigned char *bytesPeso[TXT_FAMILIA_N][3];
static size_t         tamPeso[TXT_FAMILIA_N][3];
static int            donoPeso[TXT_FAMILIA_N][3];
static int            familiaCarregada[TXT_FAMILIA_N];
static int            familiaTentada[TXT_FAMILIA_N];
static char           caminhoPeso[TXT_FAMILIA_N][3][512];
// SemiBold e Light (PESO_SEMI, PESO_LEVE): so a Inter tem; lidos na primeira
// vez que um estilo os pede, vivos ate liberarFamilia.
static char           caminhoExtra[TXT_FAMILIA_N][2][512];
static unsigned char *bytesExtra[TXT_FAMILIA_N][2];
static size_t         tamExtra[TXT_FAMILIA_N][2];
static int            extraTentado[TXT_FAMILIA_N][2];
// O RWops de cada estilo. Guardado porque abrimos com freesrc=0 (o buffer e
// compartilhado, a fonte nao pode fecha-lo) e alguem tem de fechar em
// txt_encerrar.
static SDL_RWops     *rwFonteCam[TXT_NCAM][TXT_FAMILIA_N][TXT_NFONTES];
#define rwFonte (rwFonteCam[camada])
// IDENTIDADE DO GLIFO. Duas camadas abrem a mesma face da Inter no mesmo tamanho
// em pixels e o atlas, chaveado pelo TTF_Font, subia a mesma letra de novo. A
// chave passa a ser peso efetivo + corpo, gravada na abertura; impar, para nunca
// coincidir com um ponteiro. 0 = sem identidade (vale o ponteiro).
static unsigned identInter[TXT_NCAM][TXT_NFONTES];
static unsigned identDe(int peso, int corpo) { return ((unsigned)(peso + 1) << 24) | ((unsigned)corpo << 8) | 1u; }
// A JetBrains Mono do registro (PESO_MONO_R/B): dois arquivos lidos uma vez, na
// primeira familia que abrir um estilo TXT_MONO*, e vivos ate txt_encerrar.
// O TERCEIRO e o numeral fino do relogio da tela de descanso (PESO_FINO,
// fonts/Montserrat-ExtraLight-Relogio.ttf, so digitos e ':'), pelo mesmo
// caminho: um arquivo, em toda familia.
static char           caminhoMono[4][512];
static unsigned char *bytesMono[4];
static size_t         tamMono[4];
static int            monoTentada[4];
// O corte de texto da Inter (PESO_TXT_*): quatro arquivos, lidos sob demanda
// na primeira abertura de um papel TXT_VOD_* com a Inter, vivos ate txt_encerrar.
static char           caminhoTexto[4][512];
static unsigned char *bytesTexto[4];
static size_t         tamTexto[4];
static int            textoTentado[4];

// Le o arquivo inteiro para um buffer novo. NULL se nao abrir.
static unsigned char *lerTudo(const char *caminho, size_t *tam) {
  FILE *f = fopen(caminho, "rb");
  unsigned char *b;
  long n;
  *tam = 0;
  if (!f) return NULL;
  if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
  n = ftell(f);
  if (n <= 0) { fclose(f); return NULL; }
  rewind(f);
  b = malloc((size_t)n);
  if (!b) { fclose(f); return NULL; }
  if (fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); fclose(f); return NULL; }
  fclose(f);
  *tam = (size_t)n;
  return b;
}

// Os bytes de um peso na familia. A mono e o fino sao os mesmos em toda
// familia (sem o arquivo, o Regular/Bold dela); o corte de texto so vale com a
// Inter (sem o arquivo, a Display). `*peso` volta com o peso efetivo.
static int bytesDoPeso(int familia, int *peso, const unsigned char **buf, size_t *tam);
// Pesos de fontes legadas que não têm três faces reais usam síntese. Fontes
// novas e Inter carregam as faces reais, uma família por vez e sob demanda.
#define TXT_LEG_N (TXT_LEG_300 - TXT_LEG_50 + 1)
static TTF_Font *fontesLegendaLGCam[TXT_NCAM][TXT_LEG_N];
#define fontesLegendaLG (fontesLegendaLGCam[camada])
static int avisoFallback[TXT_FAMILIA_N];
static unsigned char tentouLegendaLGCam[TXT_NCAM][TXT_LEG_N];
#define tentouLegendaLG (tentouLegendaLGCam[camada])
const char *const TXT_FAMILIAS_PT[TXT_FAMILIA_N] = {
  "Inter", "LG Display", "Droid Sans", "Montserrat", "Roboto",
  "Atkinson Hyperlegible Next", "JetBrains Sans"
};

static Entrada cache[MAX_LINHAS];

int txt_c3_atlas_linhas = 0;
int txt_c3_fallback_linhas = 0;
int txt_c3_glifo_uploads = 0;
int txt_c3_atlas_envios = 0;
int txt_c3_tex_criadas = 0;
int txt_c3_atlas_resets = 0;

// O SDL_ttf do APK e compilado sem HarfBuzz (android/): sem GSUB, a linha inteira
// sai igual a dos glifos isolados em TODA familia do pacote, e horario ou hifen nao
// pedem textura propria. Com HarfBuzz so a Inter usa o atlas.
#ifndef TXT_SEM_GSUB
#ifdef NV_ANDROID
#define TXT_SEM_GSUB 1
#else
#define TXT_SEM_GSUB 0
#endif
#endif
#define ATLAS_W 1024
#define ATLAS_H 1024
#define ATLAS_PAD 2
// Luminancia + alfa: metade dos bytes do RGBA. Enviar um glifo a uma pagina que o
// quadro ainda usa faz o driver copiar a pagina inteira, e isso pesa na TV.
#define ATLAS_MAX_PAGINAS 4
#define ATLAS_GLIFOS_MAX 4096
#define ATLAS_TEX_TAG (1u << 30)
#define ATLAS_TEX_MASK 1023u

typedef struct {
  GLuint tex;
  int penX, penY, shelfH;
} AtlasPagina;

typedef struct {
  uintptr_t chave;   // identidade do glifo (atlasChave) ou o TTF_Font
  TTF_Font *fonte;   // quem rasterizou (vive enquanto o atlas viver)
  Uint16 cp;
  unsigned char pagina;
  unsigned char ocupado;
  short x, y, w, h;
  short offX, offY, recuoY;
  short adv;
  short minx;
  short maxx;
  short dir;   // so com TXT_SEM_GSUB: onde a linha acaba se acabar neste glifo
} AtlasGlifo;

// Um glifo rasterizado que ainda nao subiu: `px` em luminancia + alfa, linha com
// passo multiplo de 4.
typedef struct {
  unsigned char *px;
  short x, y, w, h;
  unsigned char pagina;
} AtlasEnvio;
#define ATLAS_ENVIOS_MAX 64

// O passo da caneta de uma letra para a seguinte (avanco, kerning e arredondamento).
typedef struct {
  TTF_Font *fonte;
  Uint16 a, b;
  short passo;
} AtlasPar;
#define ATLAS_PARES (TXT_SEM_GSUB ? 4096 : 1)

static AtlasPagina atlasPaginas[ATLAS_MAX_PAGINAS];
static AtlasGlifo atlasGlifos[ATLAS_GLIFOS_MAX];
static int atlasNGlifos = 0;
static AtlasEnvio atlasEnvios[ATLAS_ENVIOS_MAX];
static int atlasNEnvios = 0;
static unsigned atlasLote = 1;
static AtlasPar atlasPares[ATLAS_PARES];
static int atlasResetPendente = 0;
static unsigned atlasLinhaGen = 0;
// AQUECIMENTO (txt_aquecer): os estilos ja pedidos em cada camada e quantas das
// letras comuns cada um ja tem no atlas. PREVISTO veio da sessao anterior.
enum { ESTILO_USADO = 1, ESTILO_PREVISTO };
static unsigned char estiloEmUso[TXT_NCAM][TXT_NFONTES];
static unsigned char aquecido[TXT_NCAM][TXT_NFONTES];
static int estilosUsadosRev;

static int c3ArqDesligado = 0;
static int c3ArqLido = 0;

static int c3TokenContem(const char *s) {
  if (!s) return 0;
  while (*s) {
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n' ||
           *s == ',' || *s == ';' || *s == ':') s++;
    const char *ini = s;
    while (*s && *s != ' ' && *s != '\t' && *s != '\r' && *s != '\n' &&
           *s != ',' && *s != ';' && *s != ':') s++;
    size_t n = (size_t)(s - ini);
    if (n == 2 && (ini[0] == 'c' || ini[0] == 'C') && ini[1] == '3') return 1;
    if (n == 3 && (ini[0] == 'a' || ini[0] == 'A') &&
        (ini[1] == 'l' || ini[1] == 'L') && (ini[2] == 'l' || ini[2] == 'L'))
      return 1;
  }
  return 0;
}

static void c3AtualizarArq(void) {
  FILE *f = fopen("/tmp/nuvio-opt-off", "r");
  c3ArqLido = 1;
  if (!f) { c3ArqDesligado = 0; return; }
  char buf[256];
  size_t n = fread(buf, 1, sizeof buf - 1, f);
  fclose(f);
  buf[n] = 0;
  c3ArqDesligado = c3TokenContem(buf);
}

static int c3_opt_ativo(void) {
  if (!c3ArqLido) c3AtualizarArq();
  if (c3ArqDesligado) return 0;
  const char *env = getenv("NUVIO_OPT_OFF");
  if (env && c3TokenContem(env)) return 0;
  return 1;
}

int txt_c3_ativo(void) {
  c3AtualizarArq();
  return c3_opt_ativo();
}

static int texEhAtlas(GLuint t) { return (t & ATLAS_TEX_TAG) != 0; }

static int slotDeAtlasTex(GLuint t) {
  if (!(t & ATLAS_TEX_TAG)) return -1;
  int slot = (int)(t & ATLAS_TEX_MASK) - 1;
  if (slot < 0 || slot >= MAX_LINHAS) return -1;
  if (!cache[slot].ocupado || !cache[slot].atlasOk || cache[slot].linha.tex != t) return -1;
  return slot;
}

static int linhasComTex;

static void liberarEntrada(Entrada *entrada) {
  if (entrada->ocupado && !entrada->atlasOk) linhasComTex--;
  free(entrada->glifos);
  free(entrada->atlasTexto);
  GLuint tex = texEhAtlas(entrada->linha.tex) ? entrada->fallbackTex : entrada->linha.tex;
  if (tex) {
    gfx_tex_esquecer(tex);
    glDeleteTextures(1, &tex);
  }
  memset(entrada, 0, sizeof *entrada);
}

static void atlasLimparSlots(void) {
  for (int indice = 0; indice < MAX_LINHAS; indice++)
    if (cache[indice].atlasOk) liberarEntrada(&cache[indice]);
}

static void atlasDestruir(void) {
  for (int p = 0; p < ATLAS_MAX_PAGINAS; p++) {
    if (atlasPaginas[p].tex) {
      gfx_tex_esquecer(atlasPaginas[p].tex);
      glDeleteTextures(1, &atlasPaginas[p].tex);
    }
  }
  memset(atlasPaginas, 0, sizeof atlasPaginas);
  memset(atlasGlifos, 0, sizeof atlasGlifos);
  memset(atlasPares, 0, sizeof atlasPares);   // como os glifos: a chave e o TTF_Font
  for (int i = 0; i < atlasNEnvios; i++) free(atlasEnvios[i].px);
  atlasNEnvios = 0;
  memset(aquecido, 0, sizeof aquecido);
  atlasNGlifos = 0;
  atlasResetPendente = 0;
}

static void atlasResetar(void) {
  atlasLimparSlots();
  atlasDestruir();
  txt_c3_atlas_resets++;
}

static void limparCacheTexto(void) {
  c3AtualizarArq();
  for (int indice = 0; indice < MAX_LINHAS; indice++) liberarEntrada(&cache[indice]);
  atlasDestruir();
}

void txt_definir_fonte_interface(TxtFamilia familia) {
  if (familia < TXT_FAMILIA_INTER || (familia >= TXT_FAMILIA_N && familia != TXT_FAMILIA_IMPORTADA_UI) ||
      familia == fonteInterface) return;
  fonteInterface = familia;
  limparCacheTexto();
}

TxtFamilia txt_fonte_interface(void) { return fonteInterface; }

// #415: sob aviso de memoria (tex_aliviar/app.c) a grade de linhas rasterizadas
// inteira sai — sao texturas de texto residentes que o cache de arte nao ve.
// Cada linha se rasteriza de novo sob demanda; o custo e um quadro a mais de
// texto depois do susto, nunca tela cinza.
void txt_aliviar(void) { limparCacheTexto(); }

// Quantas linhas NOVAS podem ser rasterizadas por quadro.
//
// Medido no aparelho: entrar na pagina de detalhe rasteriza 12 linhas de uma
// vez e custa 12 ms — um quadro inteiro, e o tranco aparece exatamente na
// transicao que se quer suave. Rasterizar em conta-gotas faz o texto assentar
// um ou dois quadros depois, o que ninguem ve; o tranco, todo mundo ve.
// 2 e nao 4: com 4 o pior quadro media 6 ms so de texto, e o objetivo aqui e
// que NENHUMA parte sozinha coma mais que um terco do quadro.
// QUATRO, e o numero e MEDIDO e nao escolhido.
//
// Eram dois, e o teto existe por um motivo real: rasterizar custa, e uma tela
// nova pede dezenas de linhas ineditas de uma vez. Mas com dois, ABRIR UM MODAL
// deixava a maior parte do texto em branco por varios quadros — as linhas vao
// entrando de duas em duas e, num aparelho mais lento, isso se le como "o texto
// some". Foi o relato do dono no Tizen, e a mesma coisa que a foto do modal de
// opcoes mostrou com uma linha vazia.
//
// MEDIDO na LG OLED65C9 antes de mexer: "texto 2.5ms em 2 linhas", pior quadro
// 23,6 ms, 0 janks. Quatro linhas custam ~5 ms no quadro em que a tela abre, e
// SO nesse — em regime a telemetria diz "texto 0.0ms em 0 linhas". O contador
// de janks e quem decide se este numero pode subir mais; se ele sair de zero
// abrindo tela, o certo e voltar a tres, nao ignorar.
#define TXT_POR_QUADRO 4
static int rastNesteQuadro;
static unsigned long quadroTxt = 1;
extern double txt_ms;
static double msIniQuadro;

// TEXTO DE UMA VEZ (#172: "o texto aparece aos poucos, nao e fluido"; dono,
// 29/09/2026: "tem como carregar de uma vez?"). Com um teto fixo de 4 linhas por
// quadro, uma tela nova mostrava o texto entrando em degraus por varios quadros.
// Agora o teto de 4 e o PISO: depois dele o rasterizador continua enquanto o
// quadro tiver gasto menos de TXT_MS_QUADRO em texto (e ate TXT_MAX_QUADRO
// linhas). O preco e UM quadro mais longo no instante em que a tela abre —
// coberto pela propria animacao de entrada — em troca de o texto inteiro
// aparecer junto. Em regime nada muda: sem linha nova, nada e rasterizado.
#define TXT_MS_QUADRO  24.0
#define TXT_MAX_QUADRO 64
// Com a tela andando o teto e menor, para o quadro da animacao caber no tempo
// dele. Dobra a cada quadro seguido que ainda recusou linha: texto novo nunca
// passa de uns poucos quadros de atraso.
#define TXT_MS_MOVIMENTO 6.0
static int emMovimento, recusouNoQuadro;
static double msTeto = TXT_MS_QUADRO;

void txt_movimento(int andando) { emMovimento = andando; }

// CONTEXTO NOVO (gfx_encerrar + gfx_iniciar): os nomes guardados sao do contexto
// morto. Esquece sem apagar (o nome ja pode ser de outra textura) e refaz tudo.
static unsigned ctxTxt;
static void fdEsquecer(void);
static void contextoConferir(void) {
  if (ctxTxt == gfx_ctx_geracao()) return;
  ctxTxt = gfx_ctx_geracao();
  for (int p = 0; p < ATLAS_MAX_PAGINAS; p++) atlasPaginas[p].tex = 0;
  for (int i = 0; i < MAX_LINHAS; i++) {
    if (cache[i].atlasOk) cache[i].fallbackTex = 0;
    else cache[i].linha.tex = 0;
  }
  limparCacheTexto();
  fdEsquecer();
}

void txt_novo_quadro(void) {
  contextoConferir();
  if (!emMovimento) msTeto = TXT_MS_QUADRO;
  else if (recusouNoQuadro) msTeto = SDL_min(msTeto * 2.0, TXT_MS_QUADRO);
  else msTeto = TXT_MS_MOVIMENTO;
  recusouNoQuadro = 0;
  rastNesteQuadro = 0; quadroTxt++;
  msIniQuadro = txt_ms;
  if (atlasResetPendente) atlasResetar();
  c3AtualizarArq();
}
static unsigned long relogio = 1;
int    txt_rasterizadas = 0;
// Quantas linhas foram DESPEJADAS para dar lugar a outras. Zero e o estado
// saudavel. Se voltar a subir com a tela parada, a tabela encheu de novo e o
// texto vai piscar — e melhor ler isso num contador do que descobrir pela
// reclamacao de quem esta olhando a tela.
int    txt_despejos = 0;
double txt_ms = 0.0;
// Linhas RECUSADAS por falta de orcamento no quadro (voltam vazias e entram
// num quadro seguinte). Quem quer mostrar uma tela inteira de uma vez le a
// diferenca antes/depois de desenhar: zero = tudo o que foi pedido existe.
int    txt_pendentes = 0;

// Peso por estilo. Cada peso e um ARQUIVO de verdade da Inter Display
// (Regular 400, Medium 500, Bold 700) — nao ha passada repetida nem
// deslocamento sub-pixel para simular peso. O negrito sintetico
// (TTF_SetFontStyle) so entra nas familias de RESERVA (LG, Droid), que nao tem
// arquivo Bold proprio; ver o `if (c > 0 && ...)` em txt_iniciar. Isso importa
// porque negrito sintetico engorda os tracos sem redesenhar nada, e ao lado de
// um Bold de verdade a diferenca aparece logo nos titulos grandes.
//
// COMO O PESO 600 DO WEB E RESOLVIDO, e por que nao ha um valor unico.
// A Inter embarcada nao tem SemiBold, e acrescentar o arquivo esta fora de
// questao (o ipk ja tem 166 MB). Sobra escolher entre Medium (erra 100 para
// baixo) e Bold (erra 100 para cima), e a escolha e OPTICA, nao aritmetica:
//
//   texto CLARO sobre fundo escuro parece mais fino do que e  -> Bold
//   texto ESCURO sobre pilula clara parece mais grosso do que e -> Medium
//
// Por isso `.home-row-title` (600, branco no escuro) fica em Bold e
// `.series-primary-btn` (600, preto na pilula branca de 96px) fica em Medium.
// Sao dois destinos diferentes para o mesmo 600 de propósito, e nao um
// descuido — sem a regra escrita aqui, a proxima pessoa "conserta" um dos dois
// e desalinha a tela.
enum { PESO_REGULAR, PESO_MEDIUM, PESO_BOLD,
       // A MONO DO REGISTRO (JetBrains Mono, OFL, fonts/JetBrainsMonoNL-*.ttf, a variante SEM ligaduras: o "->" do log tem de sair como dois caracteres).
       // Nao e uma familia escolhivel: e a mesma em toda familia, porque so as
       // linhas do log a usam e uma coluna de log so alinha em monoespacada.
       // Sem o arquivo, o estilo cai no Regular/Bold da familia (ver
       // carregarFamilia) — o texto continua legivel, so desalinha.
       PESO_MONO_R, PESO_MONO_B,
       // Numeral fino do relogio da tela de descanso (descanso.c). Sem o
       // arquivo cai no Regular da familia.
       PESO_FINO,
       // Serifa das citacoes do Cinema B (CB-15, decisao do dono em 20/12/2026):
       // Newsreader 500 (OFL), instancia estatica opsz 64 so com latim.
       // Sem o arquivo cai no Medium da familia.
       PESO_SERIFA,
       // SemiBold (600) e Light (300) da Inter, decisao do dono em 17/12/2026:
       // as pranchas do DS 2.1 usam 600 e 200/300, e o 600 saindo Bold e o
       // 200/300 saindo Regular engrossavam a tela inteira. So a Inter tem os
       // arquivos (a JetBrains Sans so o SemiBold); nas outras familias (e sem
       // o arquivo) caem no Bold e no Regular, como antes. Lidos so quando um
       // estilo pede.
       PESO_SEMI, PESO_LEVE,

       // O CORTE DE TEXTO da Inter (fonts/Inter-*.ttf), so nos papeis TXT_VOD_*:
       // as pranchas do VOD usam a Inter de texto, nao a Display. Com outra
       // familia escolhida (ou sem o arquivo) vale o peso da familia (pesoBase).
       PESO_TXT_R, PESO_TXT_M, PESO_TXT_S, PESO_TXT_B };
// Peso da familia para quem nao tem o corte de texto: 600 e 700 viram Bold.
static int pesoBase(int peso) {
  if (peso == PESO_SEMI) return PESO_BOLD;
  if (peso == PESO_LEVE) return PESO_REGULAR;
  if (peso == PESO_TXT_R) return PESO_REGULAR;
  if (peso == PESO_TXT_M) return PESO_MEDIUM;
  if (peso == PESO_TXT_S || peso == PESO_TXT_B) return PESO_BOLD;
  return peso;
}
#define PESO_UI_400 PESO_REGULAR
#define PESO_UI_500 PESO_MEDIUM
#define PESO_UI_700 PESO_BOLD
// 600: o SemiBold de verdade (desde 17/12/2026, ver PESO_SEMI). Os estilos
// antigos que escreveram PESO_BOLD/PESO_MEDIUM direto pela regra optica acima
// continuam como estao; quem passa por PESO_UI(600) ganha o 600 da prancha.
#define PESO_UI_600 PESO_SEMI
#define PESO_UI_800 PESO_BOLD
#define PESO_UI(peso) PESO_UI_(peso)
#define PESO_UI_(peso) PESO_UI_##peso
static const struct { int corpo, peso; } ESTILOS[TXT_NFONTES] = {
  { NV_FT_TITULO1,  PESO_BOLD   },   // titulo do filme na tela de detalhe
  // ERA PESO_REGULAR, pelo cabecalho espacado da pagina de titulo do app da
  // Apple. Esse cabecalho NAO EXISTE MAIS: a tela de detalhe do web e um
  // documento rolavel sem cabecalho fixo, e o do app da Apple saiu do port.
  // Hoje TXT_TITULO2 e usado so por "Biblioteca" (.library-page-title 56/600) e
  // pelos titulos de estado vazio da busca e da biblioteca — os TRES em peso
  // 600 no web. Regular errava 200 para baixo em todos.
  { NV_FT_TITULO2,  PESO_BOLD    },  // .library-page-title e estados vazios
  { NV_FT_TITULO3,  PESO_BOLD   },   // nome dentro do card destaque
  { NV_FT_HEADLINE, PESO_MEDIUM },   // cabecalho de fileira
  { NV_TXT_ROW_SIZE, PESO_UI(NV_TXT_ROW_WEIGHT) }, // rotulo de botao, titulo de episodio
  { NV_FT_CALLOUT,  PESO_MEDIUM },   // linha de genero
  { NV_FT_CAPTION,  PESO_REGULAR },  // sinopse, texto corrido
  { NV_TXT_BODY_SIZE, PESO_UI(NV_TXT_BODY_WEIGHT) }, // creditos, datas, rotulos
  // Abaixo do minimo de 23px que o tvOS estabelece para TEXTO — mas isto nao e
  // texto para ler, e um selo de classificacao indicativa, que no aparelho tem
  // mesmo o tamanho de um icone.
  { NV_FT_MINI,     PESO_BOLD    },  // badge de classificacao
  // Player, do app web: titulo em 700 e o corpo em 400 (.player-title tem
  // font-weight 700; .player-subtitle e .player-time-label nao declaram peso e
  // herdam o normal).
  { NV_FT_PLR_TITULO, PESO_BOLD    },
  { NV_FT_PLR_CORPO,  PESO_REGULAR },
  { NV_FT_ROW_TITULO, PESO_BOLD    },  // .home-row-title (600)
  // Linha secundaria do hero em tela cheia. 600 sobre fundo escuro: Bold,
  // pela mesma regra optica ja escrita acima.
  { NV_FT_HERO_SEC,   PESO_BOLD    },
  // Tela de detalhe, medidos no app web. O peso 600 do rotulo do botao nao
  // existe no pacote da Inter embarcada (so Regular, Medium e Bold): fica em
  // MEDIUM, que erra 100 para baixo, e nao em Bold, que erraria 100 para cima e
  // engorda visivelmente numa pilula clara de 96px de altura.
  { NV_FT_DET_BOTAO, PESO_MEDIUM  },
  { NV_FT_DET_META,  PESO_REGULAR },
  { NV_FT_DET_SIN,   PESO_REGULAR },
  { NV_FT_DET_META2, PESO_REGULAR },
  { NV_FT_HERO_META, PESO_MEDIUM  },   // .home-modern-hero-meta-line (21/500)
  { NV_FT_HERO_SIN,  PESO_REGULAR },   // .home-hero-description (22/400)
  { NV_FT_PG_RELOGIO, PESO_MEDIUM  },  // .player-clock (26/600)
  { NV_FT_PG_FIM,     PESO_REGULAR },  // .player-ends-at (20/400)
  { NV_FT_PG_ROTULO,  PESO_MEDIUM  },  // .player-parental-label (22/600)
  { NV_FT_PG_GRAV,    PESO_REGULAR },  // .player-parental-severity (22/400)
  // ESCALA DOS PAINEIS (30/09, revisao de proporcao): titulo 34, item 26,
  // apoio 22 (NV_FT_PG_FIM). Eram 36 Regular / 24 Bold / 20: o item em Bold
  // pesava mais que o titulo, e o apoio ficava abaixo do piso de leitura.
  { NV_FT_SHEET_TITLE, PESO_MEDIUM }, // headers
  { NV_FT_SHEET_BODY, PESO_MEDIUM },  // episode/source/track rows
  { 28, PESO_MEDIUM },              // titulo no card Continuar assistindo
  { 23, PESO_REGULAR },             // temporada e nome do episodio
  { 20, PESO_MEDIUM },              // tempo restante no badge do card
  { 110, PESO_BOLD },               // posição real no ranking
  { 20, PESO_REGULAR }, { 24, PESO_REGULAR }, { 28, PESO_REGULAR },
  { 32, PESO_REGULAR }, { 36, PESO_REGULAR }, { 40, PESO_REGULAR },
  { 44, PESO_REGULAR }, { 48, PESO_REGULAR }, { 52, PESO_REGULAR },
  { 56, PESO_REGULAR }, { 60, PESO_REGULAR }, { 64, PESO_REGULAR },
  { 68, PESO_REGULAR }, { 72, PESO_REGULAR }, { 76, PESO_REGULAR },
  { 80, PESO_REGULAR },
  { 84, PESO_REGULAR }, { 88, PESO_REGULAR }, { 92, PESO_REGULAR },
  { 96, PESO_REGULAR }, { 100, PESO_REGULAR },   // 210..250% (#335)
  { 104, PESO_REGULAR }, { 108, PESO_REGULAR }, { 112, PESO_REGULAR },
  { 116, PESO_REGULAR }, { 120, PESO_REGULAR },  // 260..300% (#439)
  { NV_TOP10_NUM_CORPO, PESO_BOLD },   // numeral do Top 10 da Dinamica
  // Escala das ilhas (text.h). 600 e 800 claros sobre o vidro escuro vao para
  // Bold pela regra optica escrita acima; 400 fica Regular.
  { NV_TXT_DISPLAY_SIZE, PESO_UI(NV_TXT_DISPLAY_WEIGHT) }, // TXT_ILHA_TITULO
  { 22, PESO_BOLD    },   // TXT_ILHA_SECAO
  { 24, PESO_BOLD    },   // TXT_ILHA_NOME
  { 24, PESO_REGULAR },   // TXT_ILHA_CORPO
  { 19, PESO_BOLD    },   // TXT_ILHA_SEG
  { 19, PESO_REGULAR },   // TXT_ILHA_SUB
  { 16, PESO_REGULAR },   // TXT_ILHA_NUM
  { 15, PESO_REGULAR },   // TXT_ILHA_HORA
  { 20, PESO_BOLD    },   // TXT_ILHA_INICIAL
  { 22, PESO_BOLD    },   // TXT_ILHA_ITEM: nome numa linha de resultado (600)
  { 19, PESO_REGULAR },   // TXT_ILHA_META: ano · duracao · tipo do melhor resultado
  { 17, PESO_REGULAR },   // TXT_ILHA_GENERO
  { 16, PESO_REGULAR },   // TXT_ILHA_APOIO: meta das linhas, dicas do rodape
  { 36, PESO_BOLD    },   // TXT_ILHA_PERGUNTA: a pergunta da confirmacao
  { 20, PESO_REGULAR },   // TXT_ILHA_TEXTO: o texto corrido da confirmacao
  { NV_FT_BODY, PESO_BOLD },           // destaque na frase da ilha (TXT_ILHA_FORTE)
  // Ajustes no Glass UI (text.h). 600/800 claros sobre o miolo escuro: Bold.
  { 23, PESO_MEDIUM  },   // TXT_AJ_ITEM: categoria no indice (mockup 21/500)
  { 25, PESO_MEDIUM  },   // TXT_AJ_ROTULO: nome na linha (23/500)
  { 22, PESO_MEDIUM  },   // TXT_AJ_VALOR: valor na linha (20/500)
  { 18, PESO_BOLD    },   // TXT_AJ_CHIP: "Ligado" / "Desligado" (17/600)
  { 33, PESO_BOLD    },   // TXT_AJ_INSP: titulo do inspetor (32/700)
  { 15, PESO_BOLD    },   // TXT_AJ_KBD: tecla das dicas (14/700)
  { 18, PESO_REGULAR },   // TXT_AJ_ESTADO: meta e texto de apoio (17/400)
  { 14, PESO_BOLD    },   // TXT_AJ_CAPS13: marca pequena em caixa alta (13/700)
  {  9, PESO_REGULAR },   // TXT_AJ_MINI9: texto da home em miniatura
  {  9, PESO_BOLD    },   // TXT_AJ_MINI9B
  { 19, PESO_MEDIUM  },   // TXT_AJ_VALOR18: celulas da folha de fileiras (18/500)
  { 58, PESO_BOLD    },   // TXT_AJ_NUM58: numero do painel de memoria
  { 64, PESO_BOLD    },   // TXT_AJ_NUM64: codigo do vinculo
  { 110, PESO_BOLD   },   // TXT_AJ_NUM110: numeros dos editores e do teste
  { 29, PESO_BOLD    },   // TXT_AJ_TIT28: titulo do painel lateral (28/700)
  { 13, PESO_BOLD    },   // TXT_AJ_MINI12 (12/700)
  { 14, PESO_REGULAR },   // TXT_AJ_MINI13: eixos dos graficos (13/400)
  { 15, PESO_REGULAR },   // TXT_AJ_MINI14 (14/400)
  { 17, PESO_BOLD    },   // TXT_AJ_16B: rotulo das miniaturas (16/600)
  { 20, PESO_REGULAR },   // TXT_AJ_SUB: subtitulo e ajuda (19/400)
  { 20, PESO_BOLD    },   // TXT_AJ_SEG: segmentado e chip (19/600)
  { 19, PESO_REGULAR },   // TXT_AJ_18: estado curto da acao (18/400)
  { 23, PESO_BOLD    },   // TXT_AJ_SECAO: cabecalho de grupo (22/800)
  { 22, PESO_REGULAR },   // TXT_AJ_TEXTO: texto corrido dos modais (20/400)
  { 25, PESO_BOLD    },   // TXT_AJ_NOME: botao e nome forte (24/600)
  // Escala do player no Glass UI (text.h, TXT_G*), na mesma ordem do enum.
  { NV_TXT_MIN_SIZE, PESO_UI(NV_TXT_MIN_WEIGHT) }, // TXT_G14B
  { 16, PESO_BOLD    },   // TXT_G16B
  { 18, PESO_REGULAR },   // TXT_G18R
  { 18, PESO_MEDIUM  },   // TXT_G18M
  { 19, PESO_MEDIUM  },   // TXT_G19M
  { 20, PESO_BOLD    },   // TXT_G20B
  { 20, PESO_MEDIUM  },   // TXT_G20M
  { 21, PESO_BOLD    },   // TXT_G21B
  { 22, PESO_MEDIUM  },   // TXT_G22M
  { 23, PESO_BOLD    },   // TXT_G23B
  { 26, PESO_BOLD    },   // TXT_G26B
  { NV_TXT_TITLE_SIZE, PESO_UI(NV_TXT_TITLE_WEIGHT) }, // TXT_G28B
  { 30, PESO_BOLD    },   // TXT_G30B
  { 30, PESO_MEDIUM  },   // TXT_G30M
  { NV_TXT_HERO_SIZE, PESO_UI(NV_TXT_HERO_WEIGHT) }, // TXT_G52B
  { 21, PESO_BOLD    },   // TXT_G21BB: 700 da prancha; o corte real cai aqui
  { 21, PESO_SEMI    },   // TXT_G21S: 600 da prancha com o SemiBold real
  // Registro do app (text.h, TXT_MONO* e TXT_LOG*), na mesma ordem do enum.
  { 18, PESO_MONO_R  },   // TXT_MONO18
  { 18, PESO_MONO_B  },   // TXT_MONO18B
  { 16, PESO_MONO_R  },   // TXT_MONO16
  { 15, PESO_MONO_R  },   // TXT_MONO15
  { 14, PESO_MONO_R  },   // TXT_MONO14
  { 13, PESO_MONO_R  },   // TXT_MONO13
  { 19, PESO_MONO_R  },   // TXT_MONO19
  { 44, PESO_BOLD    },   // TXT_LOG_N44
  { 35, PESO_BOLD    },   // TXT_LOG_T34 (34 no CSS; a InterDisplay e mais estreita)
  { 88, PESO_BOLD    },   // TXT_LOG_COD
  { 19, PESO_BOLD    },   // TXT_LOG_19B
  { 18, PESO_BOLD    },   // TXT_LOG_18B
  { 14, PESO_MONO_B  },   // TXT_MONO14B
  { 31, PESO_BOLD    },   // TXT_LOG_T31
  { 51, PESO_BOLD    },   // TXT_NOV_TITULO (mockup 50/700)
  { 28, PESO_REGULAR },   // TXT_G28R
  { 33, PESO_MEDIUM  },   // TXT_V2_MENU
  { 33, PESO_BOLD    },   // TXT_V2_MENU_B
  { 26, PESO_REGULAR },   // TXT_V2_26
  { 54, PESO_BOLD    },   // TXT_V2_TIT
  { 19, PESO_BOLD    },   // TXT_V2_KICK
  { 23, PESO_BOLD    },   // TXT_V2_CHIP
  { 29, PESO_BOLD    },   // TXT_V2_GRUPO
  { 24, PESO_REGULAR },   // TXT_V2_24
  { 34, PESO_MEDIUM  },   // TXT_V2_ROT
  { 28, PESO_REGULAR },   // TXT_V2_28
  { 25, PESO_BOLD    },   // TXT_V2_SEG
  { 42, PESO_BOLD    },   // TXT_V2_INSP
  { 21, PESO_BOLD    },   // TXT_V2_KBD20
  { 19, PESO_BOLD    },   // TXT_V2_KBD18
  { 53, PESO_BOLD    },   // TXT_V2_NUM
  { 172, PESO_BOLD    },   // TXT_V2_NUM150
  { 36, PESO_BOLD    },   // TXT_V2_36B
  { 18, PESO_REGULAR },   // TXT_V2_18
  { 26, PESO_MEDIUM  },   // TXT_V2_LN
  { 26, PESO_BOLD    },   // TXT_V2_LN_B
  { 48, PESO_BOLD    },   // TXT_V2_A3TIT
  { 28, PESO_BOLD    },   // TXT_ILHA_NOME_L (24 + 17 %)
  { 22, PESO_REGULAR },   // TXT_ILHA_SUB_L (19 + 16 %)
  { 17, PESO_REGULAR },   // TXT_ILHA_HORA_L (15 + 13 %)
  { 124, PESO_BOLD   },   // TXT_W20_HERO (mockup 120/800)
  { 24, PESO_BOLD    },   // TXT_W20_24B (24/600)
  { 230, PESO_FINO   },   // TXT_DESC_HORA: numeral do relogio da tela de descanso
  { 41, PESO_BOLD    },   // TXT_V3_NOME
  { 33, PESO_REGULAR },   // TXT_V3_VALOR
  { 29, PESO_BOLD    },   // TXT_V3_CHIP
  { 29, PESO_REGULAR },   // TXT_V3_CHIP_R
  { 36, PESO_BOLD    },   // TXT_V3_DESC
  { 29, PESO_REGULAR },   // TXT_V3_SUB
  { 32, PESO_MEDIUM  },   // TXT_V3_LN
  { 32, PESO_BOLD    },   // TXT_V3_LN_B
  { 32, PESO_BOLD    },   // TXT_V3_GRP
  { 32, PESO_REGULAR },   // TXT_V3_VAL
  { 25, PESO_REGULAR },   // TXT_V3_BEN
  { 26, PESO_BOLD    },   // TXT_V3_PILL
  { 18, PESO_BOLD    },   // TXT_V3_SELO
  { 28, PESO_REGULAR },   // TXT_V3_INSP
  { 28, PESO_BOLD    },   // TXT_V3_INSP_B
  { 26, PESO_BOLD   },   // TXT_DET_META_FORTE (meta fica em 26)
  { 26, PESO_MEDIUM },   // TXT_DET_META_GEN
  { NV_TXT_ROW_SIZE, PESO_UI(NV_TXT_ROW_WEIGHT) }, // TXT_TV_ROTULO: item da barra Apple TV (25/500)
  { 24, PESO_BOLD   },   // TXT_TV_SECAO: "STREAMING" em caixa alta (24/700)
  { 24, PESO_REGULAR },  // TXT_HERO_SIN_GRANDE
  { 19, PESO_REGULAR }, { 21, PESO_REGULAR }, { 22, PESO_REGULAR }, { 23, PESO_REGULAR },
  { 24, PESO_REGULAR }, { 25, PESO_REGULAR }, { 26, PESO_REGULAR }, { 27, PESO_REGULAR },
  { 28, PESO_REGULAR }, { 29, PESO_REGULAR }, { 30, PESO_REGULAR }, { 31, PESO_REGULAR },
  { 33, PESO_REGULAR }, { 34, PESO_REGULAR }, { 35, PESO_REGULAR }, { 39, PESO_REGULAR },
  { 20, PESO_REGULAR }, // TXT_SINOPSE_20
  { 58, PESO_BOLD }, { 27, PESO_REGULAR }, { 28, PESO_MEDIUM },
  { 16, PESO_BOLD }, { 17, PESO_REGULAR }, { 16, PESO_REGULAR },
  { 24, PESO_MEDIUM },  // TXT_HERO_META_G
  { 27, PESO_MEDIUM },  // TXT_HERO_META_GG
  { 84, PESO_BOLD },    // TXT_FILMO_ANO
  { 22, PESO_BOLD },    // TXT_PEN_ROW
  { 19, PESO_REGULAR }, // TXT_PEN_VALUE
  { NV_TXT_STAT_SIZE, PESO_UI(NV_TXT_STAT_WEIGHT) },       // TXT_PAPEL_STAT
  { NV_TXT_DISPLAY_SIZE, PESO_UI(NV_TXT_DISPLAY_WEIGHT) }, // TXT_PAPEL_DISPLAY
  { NV_TXT_TITLE_SIZE, PESO_UI(NV_TXT_TITLE_WEIGHT) },     // TXT_PAPEL_TITLE
  { NV_TXT_SECTION_SIZE, PESO_UI(NV_TXT_SECTION_WEIGHT) }, // TXT_PAPEL_SECTION
  { NV_TXT_LABEL_SIZE, PESO_UI(NV_TXT_LABEL_WEIGHT) },     // TXT_PAPEL_LABEL
  { NV_TXT_BODY_L_SIZE, PESO_UI(NV_TXT_BODY_L_WEIGHT) },   // TXT_PAPEL_BODY_L
  { NV_TXT_BODY_L_STRONG_SIZE, PESO_UI(NV_TXT_BODY_L_STRONG_WEIGHT) }, // TXT_PAPEL_BODY_L_STRONG
  { NV_TXT_BODY_SIZE, PESO_UI(NV_TXT_BODY_WEIGHT) },       // TXT_PAPEL_BODY
  { NV_TXT_LABEL_S_SIZE, PESO_UI(NV_TXT_LABEL_S_WEIGHT) }, // TXT_PAPEL_LABEL_S
  { NV_TXT_CAPTION_SIZE, PESO_UI(NV_TXT_CAPTION_WEIGHT) }, // TXT_PAPEL_CAPTION
  { NV_TXT_CAPTION_STRONG_SIZE, PESO_UI(NV_TXT_CAPTION_STRONG_WEIGHT) }, // TXT_PAPEL_CAPTION_STRONG
  { NV_TXT_HERO_SIZE, PESO_UI(NV_TXT_HERO_WEIGHT) },       // TXT_PAPEL_HERO
  { NV_TXT_OSK_GLYPH_SIZE, PESO_UI(NV_TXT_BODY_L_WEIGHT) },
  { NV_TXT_OSK_GLYPH_SIZE, PESO_UI(NV_TXT_LABEL_WEIGHT) },
  { NV_TXT_MIN_SIZE, PESO_UI(NV_TXT_MIN_WEIGHT) },
  { NV_TXT_TITLE_SIZE, PESO_UI(NV_TXT_TITLE_WEIGHT) },                     // TXT_M6_TITULO
  { NV_TXT_LABEL_SIZE, PESO_UI(NV_TXT_LABEL_WEIGHT) },                     // TXT_M6_LABEL
  { NV_TXT_BODY_L_SIZE, PESO_UI(NV_TXT_BODY_L_WEIGHT) },                   // TXT_M6_META
  { NV_TXT_BODY_SIZE, PESO_UI(NV_TXT_BODY_WEIGHT) },                       // TXT_M6_CORPO
  { NV_TXT_CAPTION_STRONG_SIZE, PESO_UI(NV_TXT_CAPTION_STRONG_WEIGHT) },   // TXT_M6_CAP_FORTE
  { NV_TXT_CAPTION_SIZE, PESO_UI(NV_TXT_CAPTION_WEIGHT) },                 // TXT_M6_CAP
  { NV_TXT_NUM_SIZE, PESO_UI(NV_TXT_NUM_WEIGHT) },                         // TXT_M6_NUM
  { NV_TXT_FLOW00_INITIAL_SIZE, PESO_UI(NV_TXT_HERO_WEIGHT) },   // TXT_PAPEL_FLOW00_INITIAL
  { NV_TXT_ROW_SIZE, PESO_UI(NV_TXT_ROW_WEIGHT) },         // TXT_PAPEL_ROW
  { NV_TXT_ROW_SIZE, PESO_UI(NV_TXT_ROW_FOCUS_WEIGHT) },   // TXT_PAPEL_ROW_FOCUS
  { 34, PESO_BOLD    },   // TXT_PAPEL_T34B
  { 34, PESO_REGULAR },   // TXT_PAPEL_T34
  { 44, PESO_REGULAR },   // TXT_PAPEL_T44
  { 28, PESO_MEDIUM  },   // TXT_PAPEL_T28M
  { 22, PESO_BOLD    },   // TXT_PAPEL_T22B
  { 16, PESO_BOLD    },   // TXT_PAPEL_T16B
  { 80, PESO_MEDIUM  },   // TXT_SENSE_DIAL
  { 34, PESO_UI_600  },   // TXT_SENSE_TIT (refs: 600)
  { 46, PESO_UI_600  },   // TXT_SENSE_HEROI (WKvNe: 46/600)
  { 50, PESO_UI_600  },   // TXT_SENSE_GUIA (refs: 600)
  { 44, PESO_UI_600  },   // TXT_EX_TIT
  { 23, PESO_REGULAR },   // TXT_EX_SUB
  { 18, PESO_REGULAR },   // TXT_EX_META
  { 36, PESO_UI_600  },   // TXT_PA_MARCA
  { 22, PESO_MEDIUM  },   // TXT_PA_KICK
  { 22, PESO_REGULAR },   // TXT_PA_KICK2
  { 25, PESO_REGULAR },   // TXT_PA_SIN
  { 22, PESO_MEDIUM  },   // TXT_PA_BOT
  { 22, PESO_BOLD    },   // TXT_PA_BOTF
  { 26, PESO_UI_600  },   // TXT_PA_H2
  { 21, PESO_MEDIUM  },   // TXT_PA_CONT
  { 20, PESO_REGULAR },   // TXT_PA_DICA
  { 18, PESO_UI_600  },   // TXT_PA_KBD
  { 64, PESO_UI_600  },   // TXT_PA_TIT
  { 28, PESO_REGULAR },   // TXT_PA_FSIN
  { 21, PESO_UI_600  },   // TXT_PA_RAZF
  { 24, PESO_REGULAR },   // TXT_PA_TRILHA
  { 20, PESO_UI_600  },   // TXT_PA_PAR
  { 34, PESO_UI_600  },   // TXT_PA_FIO
  { 24, PESO_UI_600  },   // TXT_PA_ESC
  { 22, PESO_UI_600  },   // TXT_PA_CAP
  { 18, PESO_REGULAR },   // TXT_PA_RUN
  { 17, PESO_UI_600  },   // TXT_PA_NOVO
  { 27, PESO_UI_600  },   // TXT_PA_GEN
  { 19, PESO_REGULAR },   // TXT_PA_LIM
  { 25, PESO_BOLD    },   // TXT_LUZ_BTN
  // Ate 32 as pranchas do Cinema B medem na Inter de TEXTO (como o VOD), sem
  // espacamento; de 48 em diante a Display ja da a largura do -1,3/-1,8 delas.
  { 22, PESO_TXT_R},   // TXT_CB_22R
  { 22, PESO_TXT_M},   // TXT_CB_22M
  { 22, PESO_TXT_S},   // TXT_CB_22B
  { 22, PESO_TXT_B},   // TXT_CB_22X
  { 24, PESO_TXT_M},   // TXT_CB_24M
  { 24, PESO_TXT_S},   // TXT_CB_24B (a spec: 125 textos 28/600, 19 em 700)
  { 24, PESO_TXT_R},   // TXT_CB_24R
  { 28, PESO_LEVE    },   // TXT_CB_28R (300)
  { 32, PESO_LEVE    },   // TXT_CB_32L (200 -> Light, o arquivo mais fino)
  { 32, PESO_TXT_B},   // TXT_CB_32B
  { 48, PESO_BOLD    },   // TXT_CB_48B
  { 52, PESO_BOLD    },   // TXT_CB_52B
  { 52, PESO_MEDIUM  },   // TXT_CB_52M
  { 52, PESO_SERIFA  },   // TXT_CB_52S
  { 64, PESO_BOLD    },   // TXT_CB_64B
  { 64, PESO_MEDIUM  },   // TXT_CB_64M
  { 64, PESO_SERIFA  },   // TXT_CB_64S
  { 112, PESO_BOLD   },   // TXT_CB_112B
  { 112, PESO_FINO   },   // TXT_CB_112F (sem o arquivo fino, Regular)
  { 24, PESO_TXT_S},   // TXT_CB_24S
  { 24, PESO_TXT_B},   // TXT_CB_24X
  { 32, PESO_TXT_S},   // TXT_CB_32S
  { 18, PESO_TXT_S},   // TXT_CB_18S
  { 14, PESO_TXT_B},   // TXT_CB_14B
  { 24, PESO_LEVE    },   // TXT_CB_24L (300)
  { 28, PESO_TXT_S},   // TXT_CB_28B
  { 40, PESO_SERIFA  },   // TXT_CB_40S
  { 40, PESO_TXT_M},   // TXT_CB_40M
  { 28, PESO_TXT_M},   // TXT_CB_28M
  { 200, PESO_BOLD }, // TXT_CB_200B
  { 26, PESO_TXT_R},   // TXT_CB_26R
  { 19, PESO_TXT_M},   // TXT_CB_19M
  { 40, PESO_TXT_B},   // TXT_CB_40B
  { 60, PESO_BOLD    },   // TXT_CB_60B
  { 26, PESO_TXT_S},   // TXT_CB_26B
  { 28, PESO_TXT_R},   // TXT_CB_28T
  { 96, PESO_BOLD   },   // TXT_CB_96B
  { 84, PESO_BOLD   },   // TXT_CB_84B
  { 44, PESO_TXT_B},   // TXT_CB_44B
  { 38, PESO_TXT_B},   // TXT_CB_38B
  { 30, PESO_TXT_R},   // TXT_CB_30T
  { 26, PESO_TXT_M},   // TXT_CB_26M
  { 21, PESO_TXT_S},   // TXT_CB_21B
  { 20, PESO_TXT_S},   // TXT_CB_20B
  { 20, PESO_TXT_M},   // TXT_CB_20M
  { 60, PESO_TXT_B },   // TXT_VOD_60B
  { 58, PESO_TXT_B },   // TXT_VOD_58B
  { 28, PESO_TXT_B },   // TXT_VOD_28B
  { 26, PESO_TXT_B },   // TXT_VOD_26B
  { 22, PESO_TXT_B },   // TXT_VOD_22B
  { 22, PESO_TXT_S },   // TXT_VOD_22S
  { 22, PESO_TXT_M },   // TXT_VOD_22M
  { 21, PESO_TXT_R },   // TXT_VOD_21R
  { 20, PESO_TXT_R },   // TXT_VOD_20R
  { 19, PESO_TXT_S },   // TXT_VOD_19S
  { 19, PESO_TXT_M },   // TXT_VOD_19M
  { 18, PESO_TXT_B },   // TXT_VOD_18B
  { 18, PESO_TXT_S },   // TXT_VOD_18S
  { 18, PESO_TXT_M },   // TXT_VOD_18M
  { 17, PESO_TXT_M },   // TXT_VOD_17M
  { 16, PESO_TXT_B },   // TXT_VOD_16B
  { 16, PESO_TXT_S },   // TXT_VOD_16S
  { 16, PESO_TXT_M },   // TXT_VOD_16M
  { 16, PESO_TXT_R },   // TXT_VOD_16R
  { 15, PESO_TXT_S },   // TXT_VOD_15S
  { 15, PESO_TXT_M },   // TXT_VOD_15M
  { 14, PESO_TXT_B },   // TXT_VOD_14B
  { 14, PESO_TXT_S },   // TXT_VOD_14S
  { 14, PESO_TXT_M },   // TXT_VOD_14M
  { 13, PESO_TXT_B },   // TXT_VOD_13B
  { 13, PESO_TXT_M },   // TXT_VOD_13M
  { 12, PESO_TXT_B },   // TXT_VOD_12B
  { 24, PESO_TXT_B },   // TXT_VOD_24B
  { 32, PESO_TXT_B },   // TXT_VOD_32B
  { 20, PESO_TXT_S },   // TXT_VOD_20S
  { 20, PESO_TXT_M },   // TXT_VOD_20M
  { 21, PESO_TXT_M },   // TXT_VOD_21M
  { 15, PESO_TXT_B },   // TXT_VOD_15B
  { 18, PESO_TXT_R },   // TXT_VOD_18R
  { 21, PESO_TXT_S },   // TXT_VOD_21S
  { 21, PESO_TXT_B },   // TXT_VOD_21B
  { 22, PESO_TXT_R },   // TXT_VOD_22R
  { 40, PESO_TXT_B },   // TXT_VOD_40B (título das páginas sociais)
  { 52, PESO_TXT_B },   // TXT_VOD_52B (resultado da votação em grupo)
  { 68, PESO_TXT_B },   // TXT_VOD_68B (Ajustes em ilhas)
  { 57, PESO_TXT_B },   // TXT_VOD_57B (Ajustes em ilhas)
  { 50, PESO_TXT_B },   // TXT_VOD_50B (Ajustes em ilhas)
  { 46, PESO_TXT_B },   // TXT_VOD_46B (Ajustes em ilhas)
  { 44, PESO_TXT_B },   // TXT_VOD_44B (Ajustes em ilhas)
  { 42, PESO_TXT_B },   // TXT_VOD_42B (Ajustes em ilhas)
  { 31, PESO_TXT_B },   // TXT_VOD_31B (Ajustes em ilhas)
  { 23, PESO_TXT_S },   // TXT_VOD_23S (Ajustes em ilhas)
  { 66, PESO_TXT_S },   // TXT_VOD_66S
  { 32, PESO_TXT_S },   // TXT_VOD_32S
  { 32, PESO_TXT_M },   // TXT_VOD_32M
  { 30, PESO_TXT_S },   // TXT_VOD_30S
  { 30, PESO_TXT_M },   // TXT_VOD_30M
  { 26, PESO_TXT_S },   // TXT_VOD_26S
  { 26, PESO_TXT_M },   // TXT_VOD_26M
  { 25, PESO_TXT_S },   // TXT_VOD_25S
  { 25, PESO_TXT_M },   // TXT_VOD_25M
  { 23, PESO_TXT_M },   // TXT_VOD_23M
  { 17, PESO_TXT_B },   // TXT_VOD_17B
  { 88, PESO_TXT_B },   // TXT_VOD_88B
  { 28, PESO_TXT_M },   // TXT_VOD_28M (campo do teclado do fluxo 06)
  { 24, PESO_TXT_S },   // TXT_VOD_24S (ações do painel do Ver tudo)
  { 28, PESO_TXT_S },   // TXT_VOD_28S (Agenda do Fluxo 02)
  { 56, PESO_TXT_B },   // TXT_VOD_56B
  { 48, PESO_TXT_B },   // TXT_VOD_48B
  { 36, PESO_TXT_B },   // TXT_VOD_36B
  { 34, PESO_TXT_B },   // TXT_VOD_34B
  { 30, PESO_TXT_B },   // TXT_VOD_30B
  { 28, PESO_TXT_R },   // TXT_VOD_28R
  { 26, PESO_TXT_R },   // TXT_VOD_26R
  { 19, PESO_TXT_B },   // TXT_VOD_19B
  { 20, PESO_TXT_B },   // TXT_VOD_20B
  { 34, PESO_TXT_S },   // TXT_VOD_34S
  { 66, PESO_TXT_B },   // TXT_VOD_66B
  { 17, PESO_TXT_S },   // TXT_VOD_17S
  { 40, PESO_UI_600  },   // TXT_SENSE_40
  { 42, PESO_UI_600  },   // TXT_SENSE_42
  { 48, PESO_UI_600  },   // TXT_SENSE_48
  { 56, PESO_UI_600  },   // TXT_SENSE_56
  { 28, PESO_UI_600  },   // TXT_SENSE_28
  { 26, PESO_UI_600  },   // TXT_SENSE_26
  { 26, PESO_MEDIUM  },   // TXT_SENSE_26M
  { 17, PESO_MEDIUM  },   // TXT_SENSE_17M
  { 24, PESO_UI_600  },   // TXT_SENSE_24
  { 51, PESO_TXT_S },   // TXT_VOD_51S (Dock)
  { 46, PESO_TXT_S },   // TXT_VOD_46S (Dock)
  { 42, PESO_TXT_S },   // TXT_VOD_42S (Dock)
  { 40, PESO_TXT_S },   // TXT_VOD_40S (Dock)
  { 38, PESO_TXT_S },   // TXT_VOD_38S (Dock)
  { 27, PESO_TXT_S },   // TXT_VOD_27S (Dock)
  { 38, PESO_TXT_B },   // TXT_VOD_38B (Dock)
  { 36, PESO_TXT_S },   // TXT_VOD_36S (Dock)
  { 19, PESO_TXT_R },   // TXT_VOD_19R (Dock)
  { 27, PESO_TXT_B },   // TXT_VOD_27B (célula em foco da grade do guia)
  { 25, PESO_TXT_B },   // TXT_VOD_25B (nome do canal nos cartões do guia)
  { 24, PESO_TXT_R },   // TXT_VOD_24R (vitrine do Guia)
  { 24, PESO_TXT_M },   // TXT_VOD_24M (O-19)
  { 200, PESO_TXT_B },  // TXT_VOD_200B (O-16)
  { 29, PESO_TXT_B },   // TXT_VOD_29B (jogo na troca automática de canal)
  { 112, PESO_TXT_S },  // TXT_VOD_112S (contagem do Fluxo 10)
  { 104, PESO_TXT_B },  // TXT_VOD_104B (resposta do Sense)
  { 44, PESO_TXT_S },   // TXT_VOD_44S (resposta do Sense)
  { 29, PESO_TXT_S },   // TXT_VOD_29S (resposta do Sense)
};

static const struct { int corpo, peso; TxtEstilo estilo; } PAPEIS[] = {
  { NV_TXT_STAT_SIZE, NV_TXT_STAT_WEIGHT, TXT_PAPEL_STAT },
  { NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT, TXT_PAPEL_DISPLAY },
  { NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT, TXT_PAPEL_TITLE },
  { NV_TXT_SECTION_SIZE, NV_TXT_SECTION_WEIGHT, TXT_PAPEL_SECTION },
  { NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT, TXT_PAPEL_LABEL },
  { NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT, TXT_PAPEL_BODY_L },
  { NV_TXT_BODY_L_STRONG_SIZE, NV_TXT_BODY_L_STRONG_WEIGHT, TXT_PAPEL_BODY_L_STRONG },
  { NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT, TXT_PAPEL_BODY },
  { NV_TXT_LABEL_S_SIZE, NV_TXT_LABEL_S_WEIGHT, TXT_PAPEL_LABEL_S },
  { NV_TXT_CAPTION_SIZE, NV_TXT_CAPTION_WEIGHT, TXT_PAPEL_CAPTION },
  { NV_TXT_CAPTION_STRONG_SIZE, NV_TXT_CAPTION_STRONG_WEIGHT, TXT_PAPEL_CAPTION_STRONG },
  { NV_TXT_HERO_SIZE, NV_TXT_HERO_WEIGHT, TXT_PAPEL_HERO },
  { NV_TXT_OSK_GLYPH_SIZE, NV_TXT_BODY_L_WEIGHT, TXT_PAPEL_OSK_GLYPH },
  { NV_TXT_OSK_GLYPH_SIZE, NV_TXT_LABEL_WEIGHT, TXT_PAPEL_OSK_GLYPH_FOCUS },
  { NV_TXT_MIN_SIZE, NV_TXT_MIN_WEIGHT, TXT_PAPEL_MIN },
  { NV_TXT_FLOW00_INITIAL_SIZE, NV_TXT_HERO_WEIGHT, TXT_PAPEL_FLOW00_INITIAL },
  { NV_TXT_ROW_SIZE, NV_TXT_ROW_WEIGHT, TXT_PAPEL_ROW },
  { NV_TXT_ROW_SIZE, NV_TXT_ROW_FOCUS_WEIGHT, TXT_PAPEL_ROW_FOCUS },
  { 34, 700, TXT_PAPEL_T34B },
  { 34, 400, TXT_PAPEL_T34 },
  { 44, 400, TXT_PAPEL_T44 },
  { 28, 500, TXT_PAPEL_T28M },
  { 22, 700, TXT_PAPEL_T22B },
  { 16, 700, TXT_PAPEL_T16B },
};

static const struct { int corpo, peso; TxtEstilo estilo; } PAPEIS_VOD[] = {
  { 60, 700, TXT_VOD_60B },
  { 58, 700, TXT_VOD_58B },
  { 28, 700, TXT_VOD_28B },
  { 26, 700, TXT_VOD_26B },
  { 22, 700, TXT_VOD_22B },
  { 22, 600, TXT_VOD_22S },
  { 22, 500, TXT_VOD_22M },
  { 21, 400, TXT_VOD_21R },
  { 20, 400, TXT_VOD_20R },
  { 19, 600, TXT_VOD_19S },
  { 19, 500, TXT_VOD_19M },
  { 18, 700, TXT_VOD_18B },
  { 18, 600, TXT_VOD_18S },
  { 18, 500, TXT_VOD_18M },
  { 17, 500, TXT_VOD_17M },
  { 16, 700, TXT_VOD_16B },
  { 16, 600, TXT_VOD_16S },
  { 16, 500, TXT_VOD_16M },
  { 16, 400, TXT_VOD_16R },
  { 15, 600, TXT_VOD_15S },
  { 15, 500, TXT_VOD_15M },
  { 14, 700, TXT_VOD_14B },
  { 14, 600, TXT_VOD_14S },
  { 14, 500, TXT_VOD_14M },
  { 13, 700, TXT_VOD_13B },
  { 13, 500, TXT_VOD_13M },
  { 12, 700, TXT_VOD_12B },
  { 24, 700, TXT_VOD_24B },
  { 32, 700, TXT_VOD_32B },
  { 20, 600, TXT_VOD_20S },
  { 20, 500, TXT_VOD_20M },
  { 21, 500, TXT_VOD_21M },
  { 15, 700, TXT_VOD_15B },
  { 18, 400, TXT_VOD_18R },
  { 21, 600, TXT_VOD_21S },
  { 21, 700, TXT_VOD_21B },
  { 22, 400, TXT_VOD_22R },
  { 19, 700, TXT_VOD_19B },
  { 20, 700, TXT_VOD_20B },
  { 26, 400, TXT_VOD_26R },
  { 26, 600, TXT_VOD_26S },
  { 34, 600, TXT_VOD_34S },
  { 36, 700, TXT_VOD_36B },
  { 56, 700, TXT_VOD_56B },
  { 66, 700, TXT_VOD_66B },
  { 17, 600, TXT_VOD_17S },
  { 51, 600, TXT_VOD_51S },
  { 46, 600, TXT_VOD_46S },
  { 42, 600, TXT_VOD_42S },
  { 40, 600, TXT_VOD_40S },
  { 38, 600, TXT_VOD_38S },
  { 32, 600, TXT_VOD_32S },
  { 28, 600, TXT_VOD_28S },
  { 27, 600, TXT_VOD_27S },
  { 25, 600, TXT_VOD_25S },
  { 24, 600, TXT_VOD_24S },
  { 40, 700, TXT_VOD_40B },
  { 38, 700, TXT_VOD_38B },
  { 36, 600, TXT_VOD_36S },
  { 26, 500, TXT_VOD_26M },
  { 19, 400, TXT_VOD_19R },
  { 27, 700, TXT_VOD_27B },
  { 25, 700, TXT_VOD_25B },
  { 34, 700, TXT_VOD_34B },
  { 200, 700, TXT_VOD_200B },
  { 24, 400, TXT_VOD_24R },
  { 24, 500, TXT_VOD_24M },
  { 29, 700, TXT_VOD_29B },
  { 104, 700, TXT_VOD_104B },
  { 44, 600, TXT_VOD_44S },
  { 29, 600, TXT_VOD_29S },
};

TxtEstilo txt_papel_vod(int corpo, int peso) {
  size_t i;
  for (i = 0; i < sizeof PAPEIS_VOD / sizeof PAPEIS_VOD[0]; i++)
    if (PAPEIS_VOD[i].corpo == corpo && PAPEIS_VOD[i].peso == peso) return PAPEIS_VOD[i].estilo;
  return txt_papel(corpo, peso);
}

TxtEstilo txt_papel(int corpo, int peso) {
  size_t i;
  for (i = 0; i < sizeof PAPEIS / sizeof PAPEIS[0]; i++)
    if (PAPEIS[i].corpo == corpo && PAPEIS[i].peso == peso) return PAPEIS[i].estilo;
  return TXT_PAPEL_BODY;
}

// CORPO E PESO de um estilo, para teste e diagnostico (o desenho nao usa:
// vai direto ao cache por estilo).
void txt_estilo_medidas(TxtEstilo estilo, int *corpo, int *peso) {
  int i = (int)estilo;
  if (i < 0 || i >= TXT_NFONTES) i = 0;
  if (corpo) *corpo = ESTILOS[i].corpo;
  if (peso) *peso = ESTILOS[i].peso;
}

// One base per style, shared by measuring and rasterizing. Legacy 100% stays exact.
// Uma camada que ja nasce ampliada (Agenda 120%, Spotlight 130%) so recebe o que
// falta para o degrau. A legenda tem o tamanho que a pessoa escolheu.
static float degrauTxt = 1.0f;
static float corpoAtual(int style) {
  float size=pisoCam[camada] ? ui_size_text(ESTILOS[style].corpo, escCam) : ESTILOS[style].corpo;
  if (degrauTxt > 1.0f && !(style >= TXT_LEG_50 && style <= TXT_LEG_300))
    size = ui_size_degrau(size, camada && escCam > 1.0f ? degrauTxt / escCam : degrauTxt);
#ifdef NV_DESKTOP_UI
  // 22.5 layout units at the 1.5 desktop scale are 15 window points.
  if(layout_desktop_ativo() && (style==TXT_HERO_META || style==TXT_CW_META || style==TXT_DET_META2 || style==TXT_CALLOUT))
    size=fmaxf(size,22.5f);
#endif
  return size;
}

// RESERVA PARA O QUE A INTER NAO TEM.
//
// A Inter cobre latim, e so. Um titulo japones da filmografia de um ator (a
// tela nova de pessoa mostra varios) saia como fileira de quadradinhos — a
// fonte nao tem o glifo e o SDL_ttf desenha .notdef sem reclamar. A TV traz
// /usr/share/fonts/DroidSansFallback.ttf, que cobre CJK; abrimos ela SOB
// DEMANDA, no mesmo corpo do estilo, e so para as linhas que precisam.
//
// Nao e fallback por glifo (isso exigiria compor a linha caractere a caractere
// e perder o kerning): a linha INTEIRA vai para a reserva quando o primeiro
// caractere fora do ASCII nao existir na fonte principal. Titulo misto
// "Deadpool & ウルヴァリン" sairia todo na reserva, o que e feio mas legivel —
// e o caso raro; o comum e a linha ser toda de uma escrita so.
// Uma reserva POR ESCRITA. A primeira versao tinha um arquivo so, escolhido
// como "o CJK", e o nome de uma atriz iraniana continuava em quadradinhos: a
// DroidSansFallback nao tem arabe. A TV traz arquivo separado para cada
// familia de escrita, e e por isso que a escolha e por faixa de codepoint.
//
// CJK TEM TRES VARIANTES, e a que vale e a do IDIOMA DA INTERFACE: o mesmo hanzi
// (骨, 直, 値) tem forma de japones, de chines simplificado e de tradicional, e a
// fonte de sistema errada nao da tofu, da o desenho de outra lingua. ESC_CJK e o
// padrao (japones primeiro, que era o unico), ESC_CJK_SC e ESC_CJK_TC entram
// quando a interface esta em chines simplificado/tradicional.
//
// CADA ESCRITA TEM UMA LISTA de fontes (RES_CAND), em ordem de preferencia, e a
// linha vai para a primeira que a desenha INTEIRA — ou, se nenhuma desenha, para
// a que deixa menos caracteres de fora. A lista unica de antes escolhia "o
// primeiro arquivo que existe": a LG_Display_JP existe em toda LG e nao tem 303
// dos hanzi simplificados, entao um titulo chines saia em quadradinhos com a
// DroidSansFallback (que os tem) logo ali ao lado.
typedef enum { ESC_CJK, ESC_CJK_SC, ESC_CJK_TC, ESC_ARABE, ESC_TAILANDES, ESC_HEBRAICO, ESC_CIRILICO_ETC, ESC_N } Escrita;
#define RES_CAND 9
static TTF_Font *reservasCam[TXT_NCAM][ESC_N][RES_CAND][TXT_NFONTES];
static unsigned char reservaFalhouCam[TXT_NCAM][ESC_N][RES_CAND][TXT_NFONTES];
#define reservas (reservasCam[camada])
#define reservaFalhou (reservaFalhouCam[camada])
static char caminhoReserva[ESC_N][RES_CAND][512];

// Um codepoint DECORATIVO: simbolo, seta, pictograma, emoji, seletor de
// variacao. Nao pertence a escrita nenhuma e por isso nao pode decidir com que
// fonte a LINHA INTEIRA e desenhada.
//
// POR QUE ISTO EXISTE, com a cobertura da Inter MEDIDA e nao suposta.
//
// fonteDe manda a linha toda para a fonte de reserva quando o primeiro
// caractere fora do ASCII nao existe na Inter. A regra e certa para escrita
// ("Deadpool & ウルヴァリン" sai legivel na DroidSansFallback) e ERRADA para
// simbolo. Os nomes de fonte que os addons devolvem sao cheios de decoracao, e
// um simbolo que a Inter nao tem bastava para a lista de fontes INTEIRA trocar
// para a DroidSansFallback, que e uma fonte CJK: o latim dela e mais pesado e
// com outro hinting, o que na tela le exatamente como o issue #7 — "todo o
// texto aparece em negrito, a informacao fica pixelada". Era tambem trabalho a
// mais (abrir um segundo arquivo de fonte por estilo e rasterizar com uma fonte
// muito maior) na tela que o mesmo relato descreve como lenta.
//
// CONFERIDO nos tres pesos da InterDisplay embarcada, por TTF_GlyphIsProvided:
//   TEM      ← ↑ → ↓  •  …  –  —  " '  ★  ▶  ✓  ·
//   NAO TEM  ⚡  ⚙  ⭐
// Ou seja: quem derrubava a linha eram os que a Inter nao tem — e "⚡" e o mais
// comum nos nomes do Torrentio e do AIOStreams. As setas e o "▶" que a PROPRIA
// interface usa nos seus rotulos sempre passaram, e continuam passando: esta
// funcao decide por glifo disponivel, nao por faixa de codepoint.
//
// Emoji tinham o OUTRO sintoma, nao este: fonteDe devolve a fonte principal
// para codepoint fora do BMP, entao "💾" e "🇧🇷" nunca trocaram a fonte da linha
// — saiam como o retangulo do .notdef. Os dois casos morrem aqui.
static int decorativo(Uint32 cp) {
  if (cp >= 0x2000  && cp <= 0x2BFF)  return 1;  // pontuacao, setas, simbolos, dingbats
  if (cp >= 0x2E00  && cp <= 0x2E7F)  return 1;  // pontuacao suplementar
  if (cp >= 0xFE00  && cp <= 0xFE0F)  return 1;  // seletores de variacao
  if (cp >= 0x1F000 && cp <= 0x1FBFF) return 1;  // emoji, pictogramas e blocos
  if (cp >= 0xE000  && cp <= 0xF8FF)  return 1;  // uso privado: icone da fonte do addon
  if (cp >= 0xF0000)                  return 1;  // idem, planos 15 e 16 (Nerd Fonts)
  return 0;
}

// Decodifica um codepoint UTF-8 e diz quantos bytes ele ocupou. Sequencia
// invalida devolve o byte cru com tamanho 1, para nunca travar o laco.
static Uint32 decodifica(const unsigned char *p, int *n) {
  if (*p < 0x80) { *n = 1; return *p; }
  if ((*p & 0xE0) == 0xC0 && p[1]) { *n = 2; return (Uint32)((*p & 0x1F) << 6 | (p[1] & 0x3F)); }
  if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) { *n = 3;
    return (Uint32)((*p & 0x0F) << 12 | (p[1] & 0x3F) << 6 | (p[2] & 0x3F)); }
  if ((*p & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) { *n = 4;
    return (Uint32)((*p & 0x07) << 18 | (p[1] & 0x3F) << 12 |
                    (p[2] & 0x3F) << 6 | (p[3] & 0x3F)); }
  *n = 1; return *p;
}

// Tira da linha os decorativos que a fonte principal NAO TEM, e so eles.
//
// Sem isto sobrariam duas saidas ruins: manter o caractere e desenhar o
// retangulo do .notdef (que e o que acontecia com os emoji, ja hoje), ou trocar
// a fonte da linha inteira (que e o que acontecia com os simbolos do BMP).
// Tirar e a terceira: "⚡ 1080p · 4.2 GB" continua sendo "1080p · 4.2 GB", na
// Inter, sem quadradinho.
//
// O que a fonte TEM fica: en-dash, reticencias, aspas curvas e o proprio "·"
// estao na Inter e passam intactos — a decisao e por glifo disponivel, nao por
// faixa. Emoji fora do BMP saem sempre: TTF_GlyphIsProvided recebe Uint16 e nao
// alcanca esses codepoints, e nenhuma das fontes deste app os tem.
//
// CUSTO: um passe por linha, e ele so acontece quando a linha tem byte fora do
// ASCII — o caminho comum sai na primeira comparacao. A linha rasterizada e
// cacheada por text.c, mas a CHAVE do cache e montada com o texto ja limpo,
// entao este passe roda por quadro; e por isso que a saida rapida importa.
static int temRtl(const char *s);
static const char *semDecorativoSemGlifo(TTF_Font *fonte, TTF_Font *alt, TTF_Font *alt2,
                                         const char *s, char *dst, size_t tam) {
  if (addonVerbatim) return s;
  const unsigned char *p = (const unsigned char *)s;
  size_t k = 0;
  int algum = 0, tirou = 0;
  for (; *p; p++) if (*p >= 0x80 || *p < 0x20) { algum = 1; break; }
  if (!algum) return s;
  // Linha maior que o buffer: fica como esta. Cortar texto visivel para caber
  // num buffer meu seria trocar um defeito visual por perda de informacao.
  if (strlen(s) + 1 > tam) return s;
  p = (const unsigned char *)s;
  while (*p) {
    int n = 1;
    Uint32 cp = decodifica(p, &n);
    int tirar = 0, falta = 0;
    char comum = 0;
    // A line break or tab inside a single line (add-on names bring them) has no
    // glyph and came out as the .notdef box: it is a space here.
    if (cp < 0x20) { dst[k++] = ' '; tirou = 1; p += n; continue; }
    if (cp >= 0x80)
      falta = cp >= 0x10000 || (!TTF_GlyphIsProvided(fonte, (Uint16)cp) &&
                                !(alt && TTF_GlyphIsProvided(alt, (Uint16)cp)) &&
                                !(alt2 && TTF_GlyphIsProvided(alt2, (Uint16)cp)));
    // LETRA ESTILIZADA SEM GLIFO VIRA A LETRA COMUM (#144): "RᴇLᴇAꜱᴇ" sai
    // "RELEASE", e nao "R▯L▯AS▯" nem a linha inteira na fonte de reserva.
    if (falta) comum = nv_dobra_estilizada(cp);
    if (comum) { dst[k++] = comum; p += n; continue; }
    // O RLM de uma linha RTL ainda vai ser lido pelo bidi: visualDe o tira.
    if (decorativo(cp) && !(cp == 0x200F && temRtl(s))) tirar = falta;
    if (!tirar) { int i; for (i = 0; i < n; i++) dst[k++] = (char)p[i]; }
    else tirou = 1;
    p += n;
  }
  dst[k] = 0;
  // Espaco duplo e espaco na borda sao restos do que saiu, nao do texto. Sem
  // nada tirado a linha fica como veio: o "   ·   " do Cinema B (três espaços
  // de cada lado, como nas pranchas) virava " · " aqui, e uma linha só ASCII
  // nunca passou por este corte.
  if (!tirou) return s;
  { size_t r = 0, w = 0;
    while (dst[r] == ' ') r++;
    for (; dst[r]; r++) {
      if (dst[r] == ' ' && w && dst[w - 1] == ' ') continue;
      dst[w++] = dst[r];
    }
    while (w && dst[w - 1] == ' ') w--;
    dst[w] = 0; }
  return dst;
}

// Qual reserva cobre este codepoint. As faixas sao as usuais do Unicode; o que
// nao for arabe/hebraico nem CJK cai na terceira, que e a DroidSansFallback (ela
// cobre cirilico, grego, tailandes e mais).
static Escrita escritaDe(Uint32 cp) {
  if (cp >= 0x0590 && cp <= 0x05FF) return ESC_HEBRAICO;
  if (cp >= 0xFB1D && cp <= 0xFB4F) return ESC_HEBRAICO;    // formas de apresentacao
  if (cp >= 0x0600 && cp <= 0x07FF) return ESC_ARABE;
  if (cp >= 0xFB50 && cp <= 0xFEFF) return ESC_ARABE;       // formas de apresentacao
  if (cp >= 0x0E00 && cp <= 0x0E7F) return ESC_TAILANDES;   // #369: tailandes (tofu antes)
  if (cp >= 0x2E80 && cp <= 0x9FFF) return ESC_CJK;
  if (cp >= 0xAC00 && cp <= 0xD7AF) return ESC_CJK;         // hangul
  if (cp >= 0xF900 && cp <= 0xFAFF) return ESC_CJK;
  if (cp >= 0xFF00 && cp <= 0xFFEF) return ESC_CJK;         // largura total: "（）：～"
  return ESC_CIRILICO_ETC;
}

static int carregarFamilia(TxtFamilia familia);
static void abrirEstiloCamada(TxtFamilia familia, int i);

// TTF_GlyphIsProvided32 entrou na SDL_ttf 2.20; a C9 ainda roda a 2.0.14.
// Nos alvos de TV esse simbolo nem entra no binario. Nos demais, consultar a
// versao ligada antes de chamar evita um lookup dinamico fatal quando aparece
// texto de addon com simbolo fora do BMP.
static int glifoFornecido32(TTF_Font *fonte, Uint32 cp) {
  static int tem32 = -1;
  if (tem32 < 0) {
    const SDL_version *v = TTF_Linked_Version();
    tem32 = v && SDL_VERSIONNUM(v->major, v->minor, v->patch) >= SDL_VERSIONNUM(2, 20, 0);
  }
#if defined(NV_WEBOS) || defined(NV_TPK)
  (void)tem32;
  return cp < 0x10000 && TTF_GlyphIsProvided(fonte, (Uint16)cp);
#else
  if (tem32) return TTF_GlyphIsProvided32(fonte, cp);
  return cp < 0x10000 && TTF_GlyphIsProvided(fonte, (Uint16)cp);
#endif
}
static void camadaAtualizar(void);
// Alvo de composicao do contorno da legenda (ver txt_desenhar_borda).
static GfxMini bordaMini;

// Quantos caracteres da linha `s` a fonte NAO desenha, e o primeiro deles em
// *primeiro. Conta so o que faz falta: ASCII nunca, os DECORATIVOS que a fonte
// nao tem (setas, ⚡, emoji: semDecorativoSemGlifo os tira da linha) tambem nao,
// e as letras estilizadas que nv_dobra_estilizada troca pela comum tambem nao.
// Fora do BMP nao tratamos (TTF_GlyphIsProvided recebe Uint16), como antes.
static int faltantes(TTF_Font *fonte, const char *s, Uint32 *primeiro) {
  const unsigned char *p = (const unsigned char *)s;
  int n = 0;
  if (primeiro) *primeiro = 0;
  while (*p) {
    int tam = 1;
    Uint32 cp;
    if (*p < 0x80) { p++; continue; }
    cp = decodifica(p, &tam);
    p += tam;
    if (addonVerbatim) {
      // Provider symbols and supplementary letters need real coverage checks.
      if (glifoFornecido32(fonte, cp)) continue;
    } else {
      if (cp >= 0x10000 || decorativo(cp)) continue;
      if (TTF_GlyphIsProvided(fonte, (Uint16)cp)) continue;
      if (nv_dobra_estilizada(cp)) continue;
    }
    if (!n && primeiro) *primeiro = cp;
    n++;
  }
  return n;
}

// A variante CJK que a INTERFACE pede (ver Escrita).
static Escrita variacaoCjk(void) {
  int lg = ajustes_idioma();
  return lg == IDIOMA_ZHCN ? ESC_CJK_SC : lg == IDIOMA_ZHTW ? ESC_CJK_TC : ESC_CJK;
}

// A fonte de reserva de `e` que melhor desenha `s`, na lista da escrita: a
// primeira que desenha tudo, ou a que deixa menos de fora. NULL se nenhuma abriu.
static TTF_Font *reservaDe(Escrita e, TxtEstilo estilo, const char *s) {
  TTF_Font *melhor = NULL;
  int menos = 0x7fffffff;
  for (int c = 0; c < RES_CAND && caminhoReserva[e][c][0]; c++) {
    TTF_Font *f = reservas[e][c][estilo];
    int falta;
    if (!f && !reservaFalhou[e][c][estilo]) {
      f = reservas[e][c][estilo] = TTF_OpenFont(caminhoReserva[e][c],
                                                (int)(corpoAtual(estilo) * ESC_T + 0.5f));
      if (!f) reservaFalhou[e][c][estilo] = 1;
    }
    if (!f) continue;
    falta = faltantes(f, s, NULL);
    if (!falta) return f;
    if (falta < menos) { menos = falta; melhor = f; }
  }
  return melhor;
}

// MEMORIA DA ESCOLHA. fonteDe roda para CADA linha de CADA quadro (linhaFamilia
// a chama duas vezes, a medida de largura outras duas), e desde que a escolha
// olha TODOS os caracteres — e nao so o primeiro fora do ASCII — o custo de uma
// linha acentuada e um TTF_GlyphIsProvided por caractere, por chamada. Numa TV
// ARM com 300 linhas na tela isso e dezenas de milhares de consultas por
// quadro. A resposta so muda com a fonte (familia, estilo), com a variante CJK
// (idioma da interface) e com o texto, entao cabe numa tabela direta chaveada
// pelo hash do texto, como a do i18n. ASCII puro nem entra: sai na varredura.
#define FD_MEM 512
static struct { unsigned long long h; unsigned n; unsigned short estilo; unsigned char fam, var, cam; TTF_Font *f; } fdMem[FD_MEM];
// LARGURA MEDIDA, GUARDADA (#191). larguraLinha (abaixo) e TTF_SizeUTF8, que
// passa o texto inteiro pelo HarfBuzz; txt_bloco mede CADA prefixo de CADA
// paragrafo e txt_linha_corta mede cada corte, e isso a cada quadro. Nativo
// custa pouco; no WASM da Samsung era o quadro inteiro: perfil do Chrome (4x
// mais lento) na tela de login com o painel de novidades, 88% do tempo em
// larguraLinha -> hb_shape, c-max 20 ms contra 3 ms da 1.5.3 (que media pela
// linha rasterizada e guardada). Na TV (QE65Q80A, registro 11855) c-max 300 ms
// e 3-5 FPS. A resposta so muda com o texto, a fonte e a variante CJK, e a
// tabela e esquecida junto com a de fonteDe.
#define LG_MEM 4096
#define LG_VIAS 4
static struct { unsigned long long h; unsigned n; unsigned short estilo; unsigned char fam, enf, var, ok, cam; int w; unsigned uso; } lgMem[LG_MEM];
static unsigned lgRelogio, addonLayoutRevisao;
// COBERTURA DAS FORMAS ARABES (bidi.c). Um bit por codepoint de FB50-FEFF, por
// fonte: "ja perguntei" e "tem". Chaveado pelo ponteiro da fonte, esquecido junto
// com as outras tabelas (a fonte pode ser fechada e reaberta).
#define AR_INI 0xFB50u
#define AR_N   (0xFF00u - AR_INI)
#define AR_FONTES 8
static struct { TTF_Font *f; unsigned char viu[(AR_N + 7) / 8], tem[(AR_N + 7) / 8]; } arMem[AR_FONTES];
static TTF_Font *arLogada;
// O CAMINHO CURTO DA LINHA JA PRONTA. Achar no cache uma linha que nao mudou
// custava, por linha e por quadro, a escolha da fonte, a troca de decorativos
// (glifo a glifo se ha um "·"), um snprintf da chave e o strcmp dela. Aqui o
// texto CRU leva direto a casa. A entrada guarda o pedido INTEIRO (LinhaDe), zerado
// quando a casa e liberada: so com o texto, a casa reciclada para o mesmo titulo em
// outro estilo devolvia a linha errada. Fonte nova pode mudar a limpeza do texto,
// entao a tabela e esquecida junto com lgMem.
#define LC_MEM 1024
static int lcMem[LC_MEM];   // casa do cache + 1; 0 = nada
// Onde a linha foi cortada para caber: sem espaco no nome do arquivo o corte
// anda letra a letra, com uma medida a cada uma. `n` < 0: coube inteira.
#define CT_MEM 256
static struct { LinhaDe k; unsigned char ok; float maxW; int n; } ctMem[CT_MEM];
static void fdEsquecer(void) { memset(lcMem, 0, sizeof lcMem); memset(ctMem, 0, sizeof ctMem); addonLayoutRevisao++; memset(fdMem, 0, sizeof fdMem); memset(lgMem, 0, sizeof lgMem); memset(arMem, 0, sizeof arMem); arLogada = NULL; }

// Fonte com que a linha `s` deve ser desenhada. Devolve a principal quando ela
// da conta — que e o caso da esmagadora maioria das linhas.
//
// A LINHA INTEIRA muda de fonte quando falta QUALQUER caractere (e nao so o
// primeiro fora do ASCII, como era): "OK · 再生" comeca por um "·", que a Inter
// tem, e o teste do primeiro caractere a deixava desenhar o resto em
// quadradinhos. Ordem da troca:
//   1. a INTER embarcada, se a familia escolhida nao e a Inter e ela desenha
//      tudo. Cobre latim estendido, vietnamita (pilhas de diacriticos), grego e
//      cirilico nos tres pesos (conferido por tools/idiomas.py) e e a unica
//      fonte que existe em TODA plataforma — inclusive o WASM da Samsung, que nao
//      tem fonte de sistema nenhuma. Antes disso Montserrat/Roboto sem grego ou
//      Atkinson sem vietnamita/cirilico iam para a reserva do sistema, que no
//      WASM nao existe.
//   2. a lista de reserva da ESCRITA do primeiro caractere que a Inter tambem nao
//      tem (japones/chines/hangul, arabe, o resto), fontes de sistema da TV e por
//      ultimo a CJK embarcada (DroidSansFallback-Subset.ttf).
static TTF_Font *fonteDeLento(TxtFamilia familia, TxtEstilo estilo, const char *s,
                              TTF_Font *principal);
// Subtitle slots need only one size each. The interface uses several styles
// in the same frame, so keep its faces per style and scale, opened lazily.
// FreeType reads the private file lazily; no extra font-byte copies are kept.
static struct { TTF_Font *face; int corpo; } importadas[TXT_NCAM][2];
static struct { TTF_Font *face; int corpo; } interfaceImportada[TXT_NCAM][TXT_NFONTES];
static unsigned importadasRevisao;
static int familiaImportada(TxtFamilia f) {
  return f == TXT_FAMILIA_IMPORTADA1 || f == TXT_FAMILIA_IMPORTADA2 || f == TXT_FAMILIA_IMPORTADA_UI;
}
static void importadasFechar(int k) {
  atlasLimparSlots();
  atlasDestruir();
  for (int i = 0; i < TXT_NFONTES; i++) {
    if (interfaceImportada[k][i].face) TTF_CloseFont(interfaceImportada[k][i].face);
    memset(&interfaceImportada[k][i], 0, sizeof interfaceImportada[k][i]);
  }
  for (int slot = 0; slot < 2; slot++) {
    if (importadas[k][slot].face) TTF_CloseFont(importadas[k][slot].face);
    memset(&importadas[k][slot], 0, sizeof importadas[k][slot]);
  }
}
static void importadasAtualizar(void) {
  unsigned rev = legfontes_revisao();
  if (rev == importadasRevisao) return;
  for (int k = 0; k < TXT_NCAM; k++) importadasFechar(k);
  importadasRevisao = rev;
  arabeBoldFechar();
  limparCacheTexto(); fdEsquecer();
}
static TTF_Font *importadaDe(TxtFamilia familia, TxtEstilo estilo) {
  int ui = familia == TXT_FAMILIA_IMPORTADA_UI;
  int slot = ui ? LEGFONTE_INTERFACE : familia == TXT_FAMILIA_IMPORTADA2;
  int corpo = (int)(corpoAtual(estilo) * ESC_T + 0.5f);
  importadasAtualizar();
  if (ui) {
    // Keep the diagnostic log's fixed-width columns aligned.
    if (ESTILOS[estilo].peso == PESO_MONO_R || ESTILOS[estilo].peso == PESO_MONO_B) return NULL;
    if (corpo != interfaceImportada[camada][estilo].corpo) {
      const char *caminho = legfontes_caminho(slot);
      if (!caminho) return NULL;
      if (interfaceImportada[camada][estilo].face) {
        atlasLimparSlots();
        atlasDestruir();
      }
      if (interfaceImportada[camada][estilo].face) TTF_CloseFont(interfaceImportada[camada][estilo].face);
      TTF_Font *f = TTF_OpenFont(caminho, corpo);
      if (f && pesoBase(ESTILOS[estilo].peso) == PESO_BOLD) TTF_SetFontStyle(f, TTF_STYLE_BOLD);
      interfaceImportada[camada][estilo].face = f;
      interfaceImportada[camada][estilo].corpo = corpo;
      arabeBoldFechar(); fdEsquecer();
    }
    return interfaceImportada[camada][estilo].face;
  }
  const char *caminho = legfontes_caminho(slot);
  if (!caminho) return NULL;
  if (corpo != importadas[camada][slot].corpo) {
    if (importadas[camada][slot].face) {
      atlasLimparSlots();
      atlasDestruir();
    }
    if (importadas[camada][slot].face) TTF_CloseFont(importadas[camada][slot].face);
    importadas[camada][slot].face = TTF_OpenFont(caminho, corpo);
    importadas[camada][slot].corpo = corpo;
    arabeBoldFechar(); fdEsquecer();
  }
  return importadas[camada][slot].face;
}
static TTF_Font *fonteDe(TxtFamilia familia, TxtEstilo estilo, const char *s) {
  TTF_Font *principal = NULL, *r;
  if (familiaImportada(familia)) {
    principal = importadaDe(familia, estilo);
    if (principal) return fonteDeLento(familia, estilo, s, principal);
  }
  if (familia < TXT_FAMILIA_INTER || familia >= TXT_FAMILIA_N)
    familia = TXT_FAMILIA_INTER;
  if (!fontes[familia][estilo] && !familiaTentada[familia])
    carregarFamilia(familia);
  if (!fontes[familia][estilo] && familiaCarregada[familia])
    abrirEstiloCamada(familia, estilo);
  if (!fontes[familia][estilo]) {
    if (familia == fonteInterface && !avisoFallback[familia]) {
      printf("fonte de interface %s indisponivel; usando %s\n",
             TXT_FAMILIAS_PT[familia], TXT_FAMILIAS_PT[fonteInterfaceFallback]);
      avisoFallback[familia] = 1;
    }
    familia = familiaCarregada[familia] ? familia : fonteInterfaceFallback;
    if (!fontes[familia][estilo] && familiaCarregada[familia])
      abrirEstiloCamada(familia, estilo);
    if (!fontes[familia][estilo]) familia = TXT_FAMILIA_INTER;
    if (!fontes[familia][estilo] && familiaCarregada[familia])
      abrirEstiloCamada(familia, estilo);
  }
  principal = fontes[familia][estilo];
  if (!principal) return NULL;
  unsigned long long h = 1469598103934665603ull ^ (unsigned)!!addonVerbatim;
  unsigned n = 0, slot;
  { const unsigned char *p = (const unsigned char *)s;
    while (*p && *p < 0x80) p++;
    if (!*p) return principal;              // ASCII puro: o caminho de quase toda linha
    for (p = (const unsigned char *)s; *p; p++, n++) { h ^= *p; h *= 1099511628211ull; } }
  slot = (unsigned)(h % FD_MEM);
  { const unsigned char var = (unsigned char)variacaoCjk();
    if (fdMem[slot].f && fdMem[slot].h == h && fdMem[slot].n == n && fdMem[slot].fam == familia &&
        fdMem[slot].estilo == estilo && fdMem[slot].var == var && fdMem[slot].cam == camada)
      return fdMem[slot].f;
    r = fonteDeLento(familia, estilo, s, principal);
    fdMem[slot].h = h; fdMem[slot].n = n; fdMem[slot].fam = (unsigned char)familia;
    fdMem[slot].estilo = (unsigned short)estilo; fdMem[slot].var = var; fdMem[slot].f = r;
    fdMem[slot].cam = (unsigned char)camada;
    return r; }
}

// A escolha em si (ver fonteDe), para uma linha com caractere fora do ASCII.
static TTF_Font *fonteDeLento(TxtFamilia familia, TxtEstilo estilo, const char *s,
                              TTF_Font *principal) {
  Uint32 cp = 0;
  Escrita e;
  TTF_Font *r;
  if (!faltantes(principal, s, &cp)) return principal;
  if (familia != TXT_FAMILIA_INTER) {
    if (!fontes[TXT_FAMILIA_INTER][estilo] && !familiaTentada[TXT_FAMILIA_INTER])
      carregarFamilia(TXT_FAMILIA_INTER);
    if (!fontes[TXT_FAMILIA_INTER][estilo] && familiaCarregada[TXT_FAMILIA_INTER])
      abrirEstiloCamada(TXT_FAMILIA_INTER, estilo);
    r = fontes[TXT_FAMILIA_INTER][estilo];
    if (r) {
      Uint32 cpInter = 0;
      if (!faltantes(r, s, &cpInter)) return r;
      cp = cpInter;
    }
  }
  if (addonVerbatim && familia != TXT_FAMILIA_ROBOTO) {
    // Reuse the bundled Roboto for phonetic/small-cap letters missing in Inter.
    if (!familiaTentada[TXT_FAMILIA_ROBOTO]) carregarFamilia(TXT_FAMILIA_ROBOTO);
    if (!fontes[TXT_FAMILIA_ROBOTO][estilo] && familiaCarregada[TXT_FAMILIA_ROBOTO])
      abrirEstiloCamada(TXT_FAMILIA_ROBOTO, estilo);
    r = fontes[TXT_FAMILIA_ROBOTO][estilo];
    if (r && !faltantes(r, s, NULL)) return r;
  }
  if (!cp) return principal;
  e = escritaDe(cp);
  if (e == ESC_CJK) e = variacaoCjk();
  r = reservaDe(e, estilo, s);
  return r ? r : principal;
}

typedef struct { TTF_Font *f; int slot; } ArCtx;
static int arTemGlifo(unsigned cp, void *u) {
  ArCtx *c = (ArCtx *)u;
  unsigned i;
  if (!c->f || cp < AR_INI || cp >= 0xFF00u) return 1;
  i = cp - AR_INI;
  if (!(arMem[c->slot].viu[i >> 3] & (1u << (i & 7)))) {
    arMem[c->slot].viu[i >> 3] |= (unsigned char)(1u << (i & 7));
    if (TTF_GlyphIsProvided(c->f, (Uint16)cp)) arMem[c->slot].tem[i >> 3] |= (unsigned char)(1u << (i & 7));
  }
  return (arMem[c->slot].tem[i >> 3] >> (i & 7)) & 1;
}

// O contexto de arTemGlifo para a fonte `f` (a que desenha o arabe): uma casa
// de arMem por fonte. Loga uma vez por FAMILIA se a juncao esta ligada.
static void arCtxDe(TTF_Font *f, ArCtx *c) {
  int i, livre = -1;
  c->f = f; c->slot = 0;
  if (!f) return;
  for (i = 0; i < AR_FONTES; i++) {
    if (arMem[i].f == f) { c->slot = i; livre = -2; break; }
    if (!arMem[i].f && livre == -1) livre = i;
  }
  if (livre != -2) {
    if (livre < 0) { livre = 0; memset(&arMem[0], 0, sizeof arMem[0]); }
    arMem[livre].f = f; c->slot = livre;
  }
  // Uma linha por FAMILIA, nao por troca de fonte: cada tamanho e um
  // TTF_Font proprio e a alternancia entre eles repetia a linha 113 vezes
  // num log de 200 KB (Samsung, 05/10/2026).
  if (arLogada != f) {
    const char *nome = TTF_FontFaceFamilyName(f);
    static char familiaLogada[64];
    arLogada = f;
    if (strcmp(familiaLogada, nome ? nome : "?")) {
      snprintf(familiaLogada, sizeof familiaLogada, "%s", nome ? nome : "?");
      if (arTemGlifo(0xFEFB, c) && arTemGlifo(0xFEE1, c) && arTemGlifo(0xFEB3, c))
        printf("[bidi] arabic: shaping on (font %s)\n", nome ? nome : "?");
      else
        printf("[bidi] arabic: reorder only, font %s lacks presentation forms\n", nome ? nome : "?");
    }
  }
}

// Tem letra de escrita da direita para a esquerda (hebraico, arabe, formas de
// apresentacao)? So entao o texto passa pelo bidi.
static int temRtl(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  while (*p) {
    int n = 1;
    Uint32 cp;
    if (*p < 0x80) { p++; continue; }
    cp = decodifica(p, &n);
    p += n;
    if ((cp >= 0x0590 && cp <= 0x08FF) || (cp >= 0xFB1D && cp <= 0xFDFF) ||
        (cp >= 0xFE70 && cp <= 0xFEFC)) return 1;
  }
  return 0;
}

// Controles de direcao e de formato que o TMDB e os addons mandam no meio do
// texto arabe (LRM/RLM, LRE..RLO/PDF, isolates, ALM, BOM). Nenhuma fonte deste
// app tem glifo para quase todos: viravam o quadradinho "do lado da frase". O
// bidi.c nao implementa embutimento, entao eles tambem nao ajudariam a ordem.
// Os de EMBUTIMENTO (LRE..RLO/PDF, isolates) e o BOM saem antes do bidi; as
// MARCAS (LRM, RLM, ALM) entram nele como letra forte — "John Wick\u200E (2014)"
// depende disso — e saem depois, junto com ZWJ/ZWNJ.
static int formatoInvisivel(Uint32 cp) {
  return (cp >= 0x202A && cp <= 0x202E) || (cp >= 0x2066 && cp <= 0x2069) || cp == 0xFEFF;
}
static int marcaInvisivel(Uint32 cp) {
  return cp == 0x200C || cp == 0x200D || cp == 0x200E || cp == 0x200F || cp == 0x061C;
}

// TEXTO RTL EM ORDEM VISUAL, PARA TODA LINHA (TMDB, addons, legenda). O
// SDL_ttf do .tpk 4/5 (2.22, sem HarfBuzz) desenha um codepoint por vez da
// esquerda para a direita: sinopse, elenco e meta em arabe saiam com as letras
// soltas e de tras para frente. Antes so a legenda passava pelo bidi.c; agora
// linhaFamilia e a medida passam aqui, entao todo caminho (txt_linha, corte com
// reticencias, txt_bloco) recebe o mesmo tratamento. A quebra e o corte
// continuam no texto LOGICO, linha por linha, como bidi.h pede.
// Latim (nenhuma letra RTL) volta o proprio `s`, byte a byte igual.
static const char *visualDe(TTF_Font *f, const char *s, char *dst, size_t tam) {
  char tmp[1024];
  size_t k = 0;
  const unsigned char *p;
  ArCtx c;
  int r;
  if (!temRtl(s) || strlen(s) >= sizeof tmp) return s;
  for (p = (const unsigned char *)s; *p;) {
    int n = 1;
    Uint32 cp = decodifica(p, &n);
    if (!formatoInvisivel(cp)) { memcpy(tmp + k, p, (size_t)n); k += (size_t)n; }
    p += n;
  }
  tmp[k] = 0;
  arCtxDe(f, &c);
  r = bidi_visual_utf8_ex(tmp, dst, tam, c.f ? arTemGlifo : NULL, &c);
  if (r < 0) return s;
  // As marcas ja fizeram o seu trabalho (juncao, direcao); desenhadas, viram caixa.
  { char *w = dst; const unsigned char *q = (const unsigned char *)dst;
    while (*q) {
      int n = 1;
      Uint32 cp = decodifica(q, &n);
      if (!marcaInvisivel(cp)) { memmove(w, q, (size_t)n); w += n; }
      q += n;
    }
    *w = 0; }
  return dst;
}

// Linha de legenda, ja quebrada. Era aqui que a legenda ganhava a ordem
// visual; desde que linhaFamilia faz isso para TODA linha (visualDe), aplicar
// de novo inverteria o texto uma segunda vez. Fica a copia, para quem chama
// (player.c, legendasui.c) nao mudar.
int txt_bidi_legenda(TxtFamilia familia, TxtEstilo estilo, const char *in, char *out, size_t tam) {
  size_t n;
  (void)familia; (void)estilo;
  if (!tam) return 0;
  n = in ? strlen(in) : 0;
  if (n >= tam) {
    n = tam - 1;
    while (n && ((unsigned char)in[n] & 0xC0) == 0x80) n--;
  }
  if (n) memcpy(out, in, n);
  out[n] = 0;
  return 0;
}

// Qual fonte desenharia a linha, em texto: "principal", "inter" (a Inter
// embarcada no lugar da familia escolhida) ou "reserva:<escrita>:<arquivo>". NULL
// se nenhuma fonte carregou. Existe para o teste e para o diagnostico: o
// resultado de fonteDe so aparece na tela, e um quadradinho de .notdef nao se
// mede.
const char *txt_fonte_da_linha(TxtFamilia familia, TxtEstilo estilo, const char *s) {
  static char buf[640];
  static const char *NOME[ESC_N] = { "CJK", "CJK-sc", "CJK-tc", "arabe", "tailandes", "hebraico", "resto" };
  camadaAtualizar();
  TTF_Font *f = (s && estilo >= 0 && estilo < TXT_NFONTES) ? fonteDe(familia, estilo, s) : NULL;
  if (!f) return NULL;
  for (int fam = 0; fam < TXT_FAMILIA_N; fam++)
    if (fontes[fam][estilo] == f)
      return fam == (int)familia || familia < 0 || familia >= TXT_FAMILIA_N ? "principal" : "inter";
  for (int e = 0; e < ESC_N; e++)
    for (int c = 0; c < RES_CAND; c++)
      if (reservas[e][c][estilo] == f) {
        snprintf(buf, sizeof buf, "reserva:%s:%s", NOME[e], caminhoReserva[e][c]);
        return buf;
      }
  return "principal";
}

static TTF_Font *fonteLegendaDe(TxtEstilo estilo, const char *s,
                                TxtFamilia familia) {
  if (familia == TXT_FAMILIA_LG && estilo >= TXT_LEG_50 && estilo <= TXT_LEG_300) {
    int i = estilo - TXT_LEG_50;
    if (!fontesLegendaLG[i] && !tentouLegendaLG[i]) {
      tentouLegendaLG[i] = 1;
#ifdef NV_ANDROID
      fontesLegendaLG[i] = TTF_OpenFont("/system/fonts/Roboto-Regular.ttf",
#else
      fontesLegendaLG[i] = TTF_OpenFont("/usr/share/fonts/LG_Display-Regular.ttf",
#endif
          (int)(corpoAtual(estilo) * ESC_T + 0.5f));
      if (!fontesLegendaLG[i] && !avisoFallback[TXT_FAMILIA_LG]) {
        printf("fonte de legenda LG Display indisponivel; usando fallback\n");
        avisoFallback[TXT_FAMILIA_LG] = 1;
      }
    }
    // #369: a LG Display/Roboto da legenda nao tem tailandes (nem arabe nem CJK);
    // linha com glifo que ela nao desenha segue para a reserva por escrita.
    if (fontesLegendaLG[i] && !faltantes(fontesLegendaLG[i], s, NULL)) return fontesLegendaLG[i];
  }
  return fonteDe(familia, estilo, s);
}

// NEGRITO DA LEGENDA COM A FACE BOLD DE VERDADE. A folha de legenda liga o
// negrito por TTF_STYLE_BOLD sobre a face Regular. Nem o SDL_ttf da C9
// (2.0.14, /usr/lib: nenhum FT_*Embolden entre os simbolos que ele carrega)
// nem o 2.24 do Mac emboldam o contorno: o negrito sintetico sai do BITMAP ja
// rasterizado, o glifo engorda SO na horizontal e a rampa de antialias some
// (tests/legenda_negrito_shot.c). Medido em
// Montserrat 36 px ("Nao depois do que aconteceu no vale."): 789 px de largura
// contra 718 da Montserrat-Bold (+9,9%, a "legenda esticada"), rampa de borda
// de 1,20 px contra 1,55 e 26% de pixels de borda intermediarios contra 35%
// (a "legenda pixelada"). Onde a familia traz o arquivo Bold, a linha em
// negrito usa ESSA face, aberta sob demanda sobre os bytes ja lidos e no mesmo
// corpo. LG Display, Droid e as reservas (CJK, arabe) nao tem o arquivo e
// seguem no sintetico.
static TTF_Font  *fontesNegCam[TXT_NCAM][TXT_FAMILIA_N][TXT_LEG_N];
static SDL_RWops *rwNegCam[TXT_NCAM][TXT_FAMILIA_N][TXT_LEG_N];
static unsigned char tentouNegCam[TXT_NCAM][TXT_FAMILIA_N][TXT_LEG_N];

static void fecharNegrito(int c, int f) {
  for (int i = 0; i < TXT_LEG_N; i++) {
    if (fontesNegCam[c][f][i]) TTF_CloseFont(fontesNegCam[c][f][i]);
    if (rwNegCam[c][f][i]) SDL_FreeRW(rwNegCam[c][f][i]);
    fontesNegCam[c][f][i] = NULL; rwNegCam[c][f][i] = NULL; tentouNegCam[c][f][i] = 0;
  }
}

// #440: corpos iguais nao garantem alturas iguais entre faces. No arabe,
// compare o mim isolado que bidi.c desenha; nas familias, a ascensao.
static int corpoNegrito(TTF_Font *regular, TTF_Font *bold, int corpo, Uint16 glifo) {
  int r = TTF_FontAscent(regular), b = TTF_FontAscent(bold);
  int rmin, rmax, bmin, bmax;
  if (glifo && TTF_GlyphIsProvided(regular, glifo) && TTF_GlyphIsProvided(bold, glifo) &&
      TTF_GlyphMetrics(regular, glifo, NULL, NULL, &rmin, &rmax, NULL) == 0 &&
      TTF_GlyphMetrics(bold, glifo, NULL, NULL, &bmin, &bmax, NULL) == 0) {
    r = rmax - rmin; b = bmax - bmin;
  }
  return r > 0 && b > 0 ? (corpo * r + b / 2) / b : corpo;
}

// A face Bold que substitui o TTF_STYLE_BOLD de `fonte`, ou NULL (fica o
// sintetico). So quando `fonte` e a face principal da familia naquele estilo.
static TTF_Font *fonteNegritoReal(TxtFamilia familia, TxtEstilo estilo, TTF_Font *fonte) {
  int i = estilo - TXT_LEG_50;
  if (familia < TXT_FAMILIA_INTER || familia >= TXT_FAMILIA_N ||
      familia == TXT_FAMILIA_LG || familia == TXT_FAMILIA_DROID) return NULL;
  if (estilo < TXT_LEG_50 || estilo > TXT_LEG_300 || ESTILOS[estilo].peso == PESO_BOLD) return NULL;
  if (!fonte || fonte != fontes[familia][estilo]) return NULL;
  if (!bytesPeso[familia][PESO_BOLD] ||
      bytesPeso[familia][PESO_BOLD] == bytesPeso[familia][PESO_REGULAR]) return NULL;
  if (!fontesNegCam[camada][familia][i] && !tentouNegCam[camada][familia][i]) {
    SDL_RWops *rw = SDL_RWFromConstMem(bytesPeso[familia][PESO_BOLD], (int)tamPeso[familia][PESO_BOLD]);
    tentouNegCam[camada][familia][i] = 1;
    if (rw) {
      int corpo = (int)(corpoAtual(estilo) * ESC_T + 0.5f);
      TTF_Font *bold = TTF_OpenFontRW(rw, 0, corpo);
      int ajustado = bold ? corpoNegrito(fonte, bold, corpo, 0) : corpo;
      if (bold && ajustado != corpo && ajustado >= 4) {
        TTF_CloseFont(bold);
        rw->seek(rw, 0, RW_SEEK_SET);  // SDL_RWseek is not exported before SDL 2.0.10 (webOS 4)
        bold = TTF_OpenFontRW(rw, 0, ajustado);
      }
      fontesNegCam[camada][familia][i] = bold;
      if (fontesNegCam[camada][familia][i]) {
        rwNegCam[camada][familia][i] = rw;
        // Uma vez por familia/tamanho: a prova na TV de que o negrito saiu da
        // face Bold e nao do borrao do SDL_ttf.
        printf("[leg] negrito: face Bold real de %s, %d px (nao TTF_STYLE_BOLD)\n",
               TXT_FAMILIAS_PT[familia], ajustado);
        fflush(stdout);
      } else SDL_FreeRW(rw);
    }
  }
  return fontesNegCam[camada][familia][i];
}

// A fonte e o estilo TTF de uma linha com enfase: troca a Regular pela Bold
// real quando ha, e tira dela o bit de negrito (a face ja e negrita).
static TTF_Font *fonteComEnfase(TxtFamilia familia, TxtEstilo estilo, TTF_Font *fonte,
                                int enfase, int *estiloTtf) {
  int novo = TTF_GetFontStyle(fonte);
  if (enfase & TXT_ENF_NEGRITO) {
    TTF_Font *real = fonteNegritoReal(familia, estilo, fonte);
    if (real) { fonte = real; novo = TTF_GetFontStyle(fonte); }
    else novo |= TTF_STYLE_BOLD;
  }
  if (enfase & TXT_ENF_ITALICO) novo |= TTF_STYLE_ITALIC;
  *estiloTtf = novo;
  return fonte;
}

// Os bits TTF de uma enfase, para as fontes de corrida (ver renderCorridas).
static int enfaseTtf(int enfase) {
  return ((enfase & TXT_ENF_NEGRITO) ? TTF_STYLE_BOLD : 0) |
         ((enfase & TXT_ENF_ITALICO) ? TTF_STYLE_ITALIC : 0);
}

// Fecha as fontes de uma familia numa camada. Estilos do mesmo corpo e peso
// dividem uma TTF_Font (abrirEstiloCamada): so o dono tem o RWops.
static void fecharEstilos(int c, int f) {
  for (int i = 0; i < TXT_NFONTES; i++)
    if (rwFonteCam[c][f][i]) {
      TTF_CloseFont(fontesCam[c][f][i]);
      SDL_FreeRW(rwFonteCam[c][f][i]);
      rwFonteCam[c][f][i] = NULL;
    }
  memset(fontesCam[c][f], 0, sizeof fontesCam[c][f]);
  if (f == TXT_FAMILIA_INTER) memset(identInter[c], 0, sizeof identInter[c]);
}

static void liberarFamilia(TxtFamilia familia) {
  fdEsquecer();
  atlasLimparSlots();
  atlasDestruir();
  for (int c = 0; c < TXT_NCAM; c++) fecharNegrito(c, familia);
  for (int c = 0; c < TXT_NCAM; c++) fecharEstilos(c, familia);
  for (int p = 0; p < 3; p++) {
    if (donoPeso[familia][p]) free(bytesPeso[familia][p]);
    bytesPeso[familia][p] = NULL;
    tamPeso[familia][p] = 0;
    donoPeso[familia][p] = 0;
  }
  for (int e = 0; e < 2; e++) {
    free(bytesExtra[familia][e]);
    bytesExtra[familia][e] = NULL;
    tamExtra[familia][e] = 0;
    extraTentado[familia][e] = 0;
  }
  familiaCarregada[familia] = 0;
}

// Cada família lê só seus três arquivos, e só quando uma linha passa a usar
// aquela família. As dezenas de TTF_Font por tamanho são abertas sobre os
// mesmos buffers em memória; a TV não relê cada arquivo para cada estilo.
// Os bytes do peso de um estilo: os tres da familia, a mono/o fino (um
// arquivo em toda familia), o SemiBold/Light da Display (decisao do dono em
// 17/12/2026) ou o corte de texto da Inter (VOD). Sem o arquivo, cai no peso
// da familia; *peso sai com o peso que de fato vale.
static int bytesDoPeso(int familia, int *peso, const unsigned char **buf, size_t *tam) {
  if (*peso == PESO_SEMI || *peso == PESO_LEVE) {
    int e = *peso == PESO_LEVE;
    if (!extraTentado[familia][e] && caminhoExtra[familia][e][0]) {
      extraTentado[familia][e] = 1;
      bytesExtra[familia][e] = lerTudo(caminhoExtra[familia][e], &tamExtra[familia][e]);
      if (!bytesExtra[familia][e]) printf("fonte indisponivel: %s\n", caminhoExtra[familia][e]);
    }
    if (bytesExtra[familia][e]) { *buf = bytesExtra[familia][e]; *tam = tamExtra[familia][e]; return 1; }
    *peso = pesoBase(*peso);
  } else if (*peso >= PESO_MONO_R && *peso <= PESO_SERIFA) {
    int m = *peso - PESO_MONO_R;
    if (!monoTentada[m]) {
      monoTentada[m] = 1;
      bytesMono[m] = lerTudo(caminhoMono[m], &tamMono[m]);
      if (!bytesMono[m]) printf("fonte mono indisponivel: %s\n", caminhoMono[m]);
    }
    if (bytesMono[m]) { *buf = bytesMono[m]; *tam = tamMono[m]; return 1; }
    *peso = m == 1 ? PESO_BOLD : m == 3 ? PESO_MEDIUM : PESO_REGULAR;
  } else if (*peso >= PESO_TXT_R) {
    int t = *peso - PESO_TXT_R;
    if (familia == TXT_FAMILIA_INTER) {
      if (!textoTentado[t] && caminhoTexto[t][0]) {
        textoTentado[t] = 1;
        bytesTexto[t] = lerTudo(caminhoTexto[t], &tamTexto[t]);
        if (!bytesTexto[t]) printf("fonte Inter de texto indisponivel: %s\n", caminhoTexto[t]);
      }
      if (bytesTexto[t]) { *buf = bytesTexto[t]; *tam = tamTexto[t]; return 1; }
    }
    *peso = pesoBase(*peso);
  }
  *buf = bytesPeso[familia][*peso];
  *tam = tamPeso[familia][*peso];
  return *buf != NULL;
}

static int carregarFamilia(TxtFamilia familia) {
  if (familia < TXT_FAMILIA_INTER || familia >= TXT_FAMILIA_N) return 0;
  if (familiaCarregada[familia]) return 1;
  if (familiaTentada[familia]) return 0;
  familiaTentada[familia] = 1;
  // Antes de txt_iniciar os caminhos ainda sao vazios: nao tenta ler (falharia
  // e marcaria a familia como ausente para sempre), e deixa a tentativa real
  // para quando txt_iniciar preencher caminhoPeso.
  if (!caminhoPeso[familia][0][0]) { familiaTentada[familia] = 0; return 0; }
  for (int p = 0; p < 3; p++) {
    int j;
    for (j = 0; j < p; j++)
      if (!strcmp(caminhoPeso[familia][p], caminhoPeso[familia][j])) break;
    if (j < p) {
      bytesPeso[familia][p] = bytesPeso[familia][j];
      tamPeso[familia][p] = tamPeso[familia][j];
      continue;
    }
    bytesPeso[familia][p] = lerTudo(caminhoPeso[familia][p], &tamPeso[familia][p]);
    donoPeso[familia][p] = bytesPeso[familia][p] != NULL;
    if (!bytesPeso[familia][p]) {
      printf("fonte %s indisponivel: %s\n", TXT_FAMILIAS_PT[familia],
             caminhoPeso[familia][p]);
      liberarFamilia(familia);
      familiaTentada[familia] = 1;
      return 0;
    }
  }
  // So UM estilo de cada peso basico abre aqui, para provar que os tres arquivos
  // prestam (senao a familia inteira cai na reserva, como sempre). Os outros
  // abrem no primeiro uso (abrirEstiloCamada, em fonteDe). Cada TTF_Font aberta
  // custa 0,7 MB com a Inter e 1,1 MB com a Montserrat: abrir os 397 estilos das
  // duas ocupava uns 700 MB antes do primeiro quadro (TCL de 2,4 GB, 22/12/2026).
  for (int i = 0, visto = 0; i < TXT_NFONTES && visto != 7; i++) {
    int peso = ESTILOS[i].peso;
    const unsigned char *buf;
    size_t tam;
    SDL_RWops *rw;
    if (peso < 0 || peso > 2 || (visto & (1 << peso))) continue;
    visto |= 1 << peso;
    bytesDoPeso(familia, &peso, &buf, &tam);
    rw = SDL_RWFromConstMem(buf, (int)tam);
    fontes[familia][i] = rw
      ? TTF_OpenFontRW(rw, 0, (int)(corpoAtual(i) * ESC_T + 0.5f))
      : NULL;
    rwFonte[familia][i] = rw;
    if (familia == TXT_FAMILIA_INTER) identInter[camada][i] = identDe(peso, (int)(corpoAtual(i) * ESC_T + 0.5f));
    if (!fontes[familia][i]) {
      if (rw) SDL_FreeRW(rw);
      rwFonte[familia][i] = NULL;
      printf("TTF_OpenFont %s: %s\n", TXT_FAMILIAS_PT[familia], TTF_GetError());
      liberarFamilia(familia);
      familiaTentada[familia] = 1;
      return 0;
    }
    // As fontes de sistema legadas não trazem faces de todos os pesos.
    if ((familia == TXT_FAMILIA_LG || familia == TXT_FAMILIA_DROID) &&
        peso == PESO_BOLD)
      TTF_SetFontStyle(fontes[familia][i], TTF_STYLE_BOLD);
  }
  familiaCarregada[familia] = 1;
  printf("fonte: %s (%d estilos sob demanda, 3 arquivos)\n", TXT_FAMILIAS_PT[familia], TXT_NFONTES);
  return 1;
}

// Um estilo da camada ATUAL, aberto sobre os bytes ja lidos da familia. E o
// caminho da camada ampliada (que nasce vazia) e o de uma familia carregada
// primeiro dentro dela; falhar aqui so deixa o estilo sem fonte (fonteDe cai
// na reserva), nunca derruba a familia.
static void abrirEstiloCamada(TxtFamilia familia, int i) {
  int peso = ESTILOS[i].peso, corpo = (int)(corpoAtual(i) * ESC_T + 0.5f);
  const unsigned char *buf;
  size_t tam;
  SDL_RWops *rw;
  // Ja ha uma fonte deste corpo e peso: a mesma serve (0,7 MB por TTF_Font, e os
  // glifos do atlas passam a valer para os dois estilos).
  for (int j = 0; j < TXT_NFONTES; j++)
    if (rwFonte[familia][j] && ESTILOS[j].peso == peso &&
        (int)(corpoAtual(j) * ESC_T + 0.5f) == corpo) {
      fontes[familia][i] = fontes[familia][j];
      if (familia == TXT_FAMILIA_INTER) identInter[camada][i] = identInter[camada][j];
      return;
    }
  // A mono do registro: os mesmos bytes que carregarFamilia leu (ou, sem o
  // arquivo, o Regular/Bold da familia, como la).
  bytesDoPeso(familia, &peso, &buf, &tam);
  if (!buf) return;
  rw = SDL_RWFromConstMem(buf, (int)tam);
  if (!rw) return;
  fontes[familia][i] = TTF_OpenFontRW(rw, 0, corpo);
  if (!fontes[familia][i]) { SDL_FreeRW(rw); return; }
  rwFonte[familia][i] = rw;
  if (familia == TXT_FAMILIA_INTER) identInter[camada][i] = identDe(peso, corpo);
  if ((familia == TXT_FAMILIA_LG || familia == TXT_FAMILIA_DROID) && peso == PESO_BOLD)
    TTF_SetFontStyle(fontes[familia][i], TTF_STYLE_BOLD);
}

// Fecha tudo o que a camada ampliada abriu e esquece as linhas dela: o fator
// mudou (o ajuste foi trocado) e as fontes daquele tamanho nao servem mais.
static void fecharCamadaAmpliada(int k) {
  char pre[16];
  size_t np;
  if (k <= 0 || k >= TXT_NCAM) return;
  importadasFechar(k);
  for (int f = 0; f < TXT_FAMILIA_N; f++) fecharEstilos(k, f);
  for (int f = 0; f < TXT_FAMILIA_N; f++) fecharNegrito(k, f);
  for (int i = 0; i < TXT_LEG_N; i++) {
    if (fontesLegendaLGCam[k][i]) TTF_CloseFont(fontesLegendaLGCam[k][i]);
    fontesLegendaLGCam[k][i] = NULL;
  }
  memset(tentouLegendaLGCam[k], 0, sizeof tentouLegendaLGCam[k]);
  for (int e = 0; e < ESC_N; e++)
    for (int c = 0; c < RES_CAND; c++)
      for (int i = 0; i < TXT_NFONTES; i++)
        if (reservasCam[k][e][c][i]) { TTF_CloseFont(reservasCam[k][e][c][i]); reservasCam[k][e][c][i] = NULL; }
  memset(reservaFalhouCam[k], 0, sizeof reservaFalhouCam[k]);
  // Remove only this factor and floor policy from the text cache.
  snprintf(pre, sizeof pre, "E%dF%d:", (int)(escCamSlot[k] * 100.0f + 0.5f), pisoCam[k]);
  np = strlen(pre);
  for (int i = 0; i < MAX_LINHAS; i++)
    if (cache[i].ocupado && escCamSlot[k] > 0.0f && !strncmp(cache[i].chave, pre, np))
      liberarEntrada(&cache[i]);
  atlasLimparSlots();
  atlasDestruir();
  escCamSlot[k] = 0.0f;
  fdEsquecer();
}

// Qual camada vale agora: a casa do fator do gfx (gfx_escala). Barata — uma
// comparacao por casa — e chamada na entrada de quem rasteriza, mede ou desenha.
static void camadaAtualizar(void) {
  float e = gfx_escala();
  int floor = e < 1 && gfx_escala_ui() < 1;
  int k, livre = -1, velha = 1;
  if (e == 1.0f) { camada = 0; return; }
  if (camada > 0 && escCamSlot[camada] == e && pisoCam[camada] == floor) { usoCam[camada] = ++relogioCam; return; }
  for (k = 1; k < TXT_NCAM; k++) {
    if (escCamSlot[k] == e && pisoCam[k] == floor) { camada = k; usoCam[k] = ++relogioCam; return; }
    if (escCamSlot[k] <= 0.0f && livre < 0) livre = k;
    if (usoCam[k] < usoCam[velha]) velha = k;
  }
  // Fator novo: uma casa livre, ou a menos usada (fechada antes de reusar).
  k = livre > 0 ? livre : velha;
  if (livre < 0) fecharCamadaAmpliada(k);
  escCamSlot[k] = e;
  pisoCam[k] = floor;
  usoCam[k] = ++relogioCam;
  camada = k;
}

int txt_iniciar(const char *dirRecursos, float escala) {
  c3AtualizarArq();
  if (escala < 0.5f) escala = 1.0f;
  escalaTxt = escala;
  { const char *t = getenv("NUVIO_DEGRAU_TEXTO"); if (t && *t) degrauTxt = (float)atof(t); }
  ctxTxt = gfx_ctx_geracao();
  if (TTF_Init() != 0) { printf("TTF_Init: %s\n", TTF_GetError()); return 0; }
  // The SDL_ttf linked at run time (the firmware's on the LG) decides whether
  // TTF_STYLE_ITALIC is usable: its italic spacing was fixed in 2.0.18.
  { const SDL_version *tv = TTF_Linked_Version(); SDL_version sv; SDL_GetVersion(&sv);
    italicoProprio = tv && SDL_VERSIONNUM(tv->major, tv->minor, tv->patch) < SDL_VERSIONNUM(2, 0, 18);
    printf("[txt] SDL %d.%d.%d, SDL_ttf %d.%d.%d, italic %s\n", sv.major, sv.minor, sv.patch,
           tv ? tv->major : 0, tv ? tv->minor : 0, tv ? tv->patch : 0,
           italicoProprio ? "sheared by the app" : "TTF_STYLE_ITALIC"); }
  char base[512] = "";
  if (dirRecursos && *dirRecursos) snprintf(base, sizeof base, "%s/", dirRecursos);
  else {
    char *bp = SDL_GetBasePath();
    if (bp) { snprintf(base, sizeof base, "%s", bp); SDL_free(bp); }
  }

  snprintf(addonEmojiPath, sizeof addonEmojiPath, "%sfonts/addon-emoji.png", base);
  snprintf(caminhoPeso[TXT_FAMILIA_INTER][0], 512, "%sfonts/InterDisplay-Regular.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_INTER][1], 512, "%sfonts/InterDisplay-Medium.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_INTER][2], 512, "%sfonts/InterDisplay-Bold.ttf", base);
  snprintf(caminhoExtra[TXT_FAMILIA_INTER][0], 512, "%sfonts/InterDisplay-SemiBold.ttf", base);
  snprintf(caminhoExtra[TXT_FAMILIA_INTER][1], 512, "%sfonts/InterDisplay-Light.ttf", base);
  snprintf(caminhoTexto[0], 512, "%sfonts/Inter-Regular.ttf", base);
  snprintf(caminhoTexto[1], 512, "%sfonts/Inter-Medium.ttf", base);
  snprintf(caminhoTexto[2], 512, "%sfonts/Inter-SemiBold.ttf", base);
  snprintf(caminhoTexto[3], 512, "%sfonts/Inter-Bold.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_MONTSERRAT][0], 512, "%sfonts/Montserrat-Regular.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_MONTSERRAT][1], 512, "%sfonts/Montserrat-Medium.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_MONTSERRAT][2], 512, "%sfonts/Montserrat-Bold.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_ROBOTO][0], 512, "%sfonts/Roboto-Regular.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_ROBOTO][1], 512, "%sfonts/Roboto-Medium.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_ROBOTO][2], 512, "%sfonts/Roboto-Bold.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_ATKINSON][0], 512, "%sfonts/AtkinsonHyperlegibleNext-Regular.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_ATKINSON][1], 512, "%sfonts/AtkinsonHyperlegibleNext-Medium.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_ATKINSON][2], 512, "%sfonts/AtkinsonHyperlegibleNext-Bold.ttf", base);
  // JetBrains Sans (a do Nuvio Desktop) nao tem Medium: o peso do meio e o SemiBold.
  snprintf(caminhoPeso[TXT_FAMILIA_JETBRAINS][0], 512, "%sfonts/JetBrainsSans-Regular.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_JETBRAINS][1], 512, "%sfonts/JetBrainsSans-SemiBold.ttf", base);
  snprintf(caminhoPeso[TXT_FAMILIA_JETBRAINS][2], 512, "%sfonts/JetBrainsSans-Bold.ttf", base);
  // O 600 da JetBrains Sans e o SemiBold dela (o mesmo arquivo do peso do meio).
  snprintf(caminhoExtra[TXT_FAMILIA_JETBRAINS][0], 512, "%sfonts/JetBrainsSans-SemiBold.ttf", base);
  snprintf(caminhoMono[0], 512, "%sfonts/JetBrainsMonoNL-Regular.ttf", base);
  snprintf(caminhoMono[1], 512, "%sfonts/JetBrainsMonoNL-SemiBold.ttf", base);
  snprintf(caminhoMono[2], 512, "%sfonts/Montserrat-ExtraLight-Relogio.ttf", base);
  snprintf(caminhoMono[3], 512, "%sfonts/Newsreader-Medium.ttf", base);
#ifdef NV_ANDROID
  // Android: nao ha LG_Display nem /usr/share/fonts. A "LG" vira Roboto do
  // sistema e a "Droid" a DroidSans (so nas versoes antigas) ou Roboto.
  snprintf(caminhoPeso[TXT_FAMILIA_LG][0], 512, "%s", "/system/fonts/Roboto-Light.ttf");
  snprintf(caminhoPeso[TXT_FAMILIA_LG][1], 512, "%s", "/system/fonts/Roboto-Regular.ttf");
  snprintf(caminhoPeso[TXT_FAMILIA_LG][2], 512, "%s", "/system/fonts/Roboto-Regular.ttf");
  for (int p = 0; p < 3; p++)
    snprintf(caminhoPeso[TXT_FAMILIA_DROID][p], 512, "%s",
             access("/system/fonts/DroidSans.ttf", R_OK) == 0 ? "/system/fonts/DroidSans.ttf"
                                                              : "/system/fonts/Roboto-Regular.ttf");
#else
  snprintf(caminhoPeso[TXT_FAMILIA_LG][0], 512, "%s", "/usr/share/fonts/LG_Display-Light.ttf");
  snprintf(caminhoPeso[TXT_FAMILIA_LG][1], 512, "%s", "/usr/share/fonts/LG_Display-Regular.ttf");
  snprintf(caminhoPeso[TXT_FAMILIA_LG][2], 512, "%s", "/usr/share/fonts/LG_Display-Regular.ttf");
  for (int p = 0; p < 3; p++)
    snprintf(caminhoPeso[TXT_FAMILIA_DROID][p], 512, "%s", "/usr/share/fonts/DroidSans.ttf");
#endif

  // Fallback fonts, in preference order per script. Arabic and Thai prefer
  // bundled UI sans faces; CJK prefers TV system fonts before its subset.
  // Largura RES_CAND: as listas abaixo tem no maximo 7 caminhos, e o laco para
  // no NULL. Com um vetor menor que a lista o terminador era descartado em
  // silencio e a busca seguia lendo a linha de baixo.
  char cjkEmbarcada[600];
  snprintf(cjkEmbarcada, sizeof cjkEmbarcada, "%sfonts/DroidSansFallback-Subset.ttf", base);
  // Arabe: a Samsung nao traz fonte arabe (#253, #258). O recorte tem as formas
  // de apresentacao que o bidi.c produz (tools/fonte-arabe.py).
  char arabeEmbarcada[600], naskhEmbarcada[600];
  snprintf(arabeEmbarcada, sizeof arabeEmbarcada, "%sfonts/NotoSansArabic-Regular-Subset.ttf", base);
  snprintf(naskhEmbarcada, sizeof naskhEmbarcada, "%sfonts/NotoNaskhArabic-Subset.ttf", base);
  // Tailandes (#369): nenhuma outra fonte embarcada tem os glifos U+0E01-0E5B, e
  // o DroidSansFallback-Subset e a Roboto/Inter tambem nao. Noto Sans Thai v2.002
  // Regular (OFL), inteira, 21 KB.
  char tailandesEmbarcada[600];
  snprintf(tailandesEmbarcada, sizeof tailandesEmbarcada, "%sfonts/NotoSansThai-Regular.ttf", base);
  // Hebraico (#793): nenhuma fonte arabe cobre as letras; sem uma face
  // embarcada o Android mostrava caixas. Noto Sans Hebrew v3.001 (OFL).
  char hebraicoEmbarcada[600];
  snprintf(hebraicoEmbarcada, sizeof hebraicoEmbarcada, "%sfonts/NotoSansHebrew-Regular.ttf", base);
  snprintf(arabeBoldCaminho, sizeof arabeBoldCaminho, "%sfonts/NotoSansArabic-Bold-Subset.ttf", base);
  snprintf(naskhBoldCaminho, sizeof naskhBoldCaminho, "%sfonts/NotoNaskhArabic-Bold.ttf", base);
  char symbolsEmbarcada[600];
  snprintf(symbolsEmbarcada, sizeof symbolsEmbarcada, "%sfonts/NotoSansSymbols2-Regular.ttf", base);
  { const char *cand[ESC_N][RES_CAND + 1] = {
      /* ESC_CJK (japones)  */ { "/usr/share/fonts/LG_Display_JP.ttf",
                                 "/usr/share/fonts/DroidSansFallback.ttf",
                                 "/usr/share/fonts/LG_Display-Regular.ttf",
                                 "/System/Library/Fonts/ヒラギノ角ゴシック W3.ttc",
                                 "/System/Library/Fonts/Hiragino Sans GB.ttc",
                                 "/system/fonts/NotoSansCJK-Regular.ttc",
                                 "/system/fonts/NotoSansCJKjp-Regular.otf",
                                 cjkEmbarcada, NULL },
      /* ESC_CJK_SC (zh-CN) */ { "/usr/share/fonts/DroidSansFallback.ttf",
                                 "/usr/share/fonts/LG_Display-Regular.ttf",
                                 "/System/Library/Fonts/Hiragino Sans GB.ttc",
                                 "/System/Library/Fonts/STHeiti Light.ttc",
                                 "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
                                 "/system/fonts/NotoSansCJK-Regular.ttc",
                                 "/system/fonts/NotoSansSC-Regular.otf",
                                 cjkEmbarcada, NULL },
      /* ESC_CJK_TC (zh-TW) */ { "/usr/share/fonts/LG_Display_HK-Regular.ttf",
                                 "/usr/share/fonts/DroidSansFallback.ttf",
                                 "/usr/share/fonts/LG_Display-Regular.ttf",
                                 "/System/Library/Fonts/STHeiti Light.ttc",
                                 "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
                                 "/system/fonts/NotoSansCJK-Regular.ttc",
                                 "/system/fonts/NotoSansTC-Regular.otf",
                                 cjkEmbarcada, NULL },
      /* ESC_ARABE          */ { arabeEmbarcada,
                                 "/usr/share/fonts/DroidNaskh-Regular.ttf",
                                 "/usr/share/fonts/LG_Display_Urdu.ttf",
                                 "/System/Library/Fonts/Supplemental/GeezaPro.ttc",
                                 "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
                                 "/system/fonts/NotoNaskhArabic-Regular.ttf",
                                 "/system/fonts/NotoSansArabic-Regular.ttf",
                                 naskhEmbarcada, NULL },
      /* ESC_TAILANDES      */ { tailandesEmbarcada,
                                 "/system/fonts/NotoSansThai-Regular.ttf",
                                 "/system/fonts/NotoSansThaiUI-Regular.ttf",
                                 "/System/Library/Fonts/Supplemental/Thonburi.ttc", NULL },
      /* ESC_HEBRAICO       */ { hebraicoEmbarcada,
                                 "/system/fonts/NotoSansHebrew-Regular.ttf",
                                 "/usr/share/fonts/DroidSansHebrew-Regular.ttf",
                                 "/System/Library/Fonts/Supplemental/ArialHB.ttc",
                                 "/System/Library/Fonts/Supplemental/Arial Unicode.ttf", NULL },
      /* ESC_CIRILICO_ETC   */ { "/usr/share/fonts/DroidSansFallback.ttf",
                                 "/usr/share/fonts/DroidSans.ttf",
                                 "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
                                 "/system/fonts/NotoSansCJK-Regular.ttc",
                                 "/system/fonts/Roboto-Regular.ttf",
                                 symbolsEmbarcada, cjkEmbarcada, NULL },
    };
    const char *nomeEsc[ESC_N] = { "CJK", "CJK-sc", "CJK-tc", "arabe", "tailandes", "hebraico", "resto" };
    // NUVIO_SEM_RESERVA_DE_SISTEMA=1 finge o WASM da Samsung, onde so existe o
    // que vai em deploy/app/fonts: as fontes de sistema saem da lista. Serve
    // para ver, no Mac, o que aquela plataforma desenha (e para o teste).
    const int soEmbarcada = getenv("NUVIO_SEM_RESERVA_DE_SISTEMA") != NULL;
    for (int e = 0; e < ESC_N; e++) {
      int n = 0;
      for (int i = 0; cand[e][i] && n < RES_CAND; i++) {
        FILE *fr;
        if (soEmbarcada && cand[e][i] != symbolsEmbarcada && cand[e][i] != cjkEmbarcada && cand[e][i] != arabeEmbarcada &&
            cand[e][i] != naskhEmbarcada && cand[e][i] != tailandesEmbarcada &&
            cand[e][i] != hebraicoEmbarcada) continue;
        fr = fopen(cand[e][i], "rb");
        if (fr) { fclose(fr);
                  snprintf(caminhoReserva[e][n], sizeof caminhoReserva[e][n], "%s", cand[e][i]);
                  n++; }
      }
      printf("reserva %s: %d fonte(s)%s%s\n", nomeEsc[e], n, n ? ", 1a " : "",
             n ? caminhoReserva[e][0] : "");
    } }

  marco("fontes: inicio");
  const TxtFamilia fallback[] = { TXT_FAMILIA_INTER, TXT_FAMILIA_LG, TXT_FAMILIA_DROID };
  for (int i = 0; i < (int)(sizeof fallback / sizeof fallback[0]); i++)
    if (carregarFamilia(fallback[i])) {
      fonteInterfaceFallback = fallback[i];
      if (!familiaImportada(fonteInterface) && (fonteInterface < TXT_FAMILIA_INTER || fonteInterface >= TXT_FAMILIA_N))
        fonteInterface = fallback[i];
      marco("fontes: prontas");
      return 1;
    }
  printf("txt: nenhuma fonte carregou\n");
  marco("fontes: nenhuma carregou");
  TTF_Quit();
  return 0;
}

// O degrau mudou em Ajustes: toda fonte aberta esta no corpo antigo. Os arquivos
// continuam em memoria; cada estilo reabre no proximo uso, ja no corpo novo.
void txt_degrau_definir(float k) {
  static int fixo = -1;   // NUVIO_DEGRAU_TEXTO (capturas): Ajustes nao sobrescreve
  if (fixo < 0) { const char *t = getenv("NUVIO_DEGRAU_TEXTO"); fixo = t && *t; }
  if (k > 0.0f && k < 1.0f) k = 1.0f;   // abaixo de 100% a camada da tela ja diminui a letra
  if (fixo || !(k >= 1.0f && k <= 1.3f) || k == degrauTxt) return;
  degrauTxt = k;
  addonLayoutFechar();
  for (int c = 0; c < TXT_NCAM; c++) importadasFechar(c);
  importadasRevisao = 0;
  arabeBoldFechar();
  limparCacheTexto();
  for (int c = 0; c < TXT_NCAM; c++)
    for (int f = 0; f < TXT_FAMILIA_N; f++) { fecharNegrito(c, f); fecharEstilos(c, f); }
  for (int c = 1; c < TXT_NCAM; c++) fecharCamadaAmpliada(c);
  for (int e = 0; e < ESC_N; e++)
    for (int c = 0; c < RES_CAND; c++)
      for (int i = 0; i < TXT_NFONTES; i++)
        if (reservasCam[0][e][c][i]) { TTF_CloseFont(reservasCam[0][e][c][i]); reservasCam[0][e][c][i] = NULL; }
  memset(reservaFalhouCam[0], 0, sizeof reservaFalhouCam[0]);
  atlasLimparSlots();
  fdEsquecer();
}
float txt_degrau(void) { return degrauTxt; }
float txt_degrau_sobe(TxtEstilo estilo) {
  if (degrauTxt <= 1.0f || estilo < 0 || estilo >= TXT_NFONTES) return 0.0f;
  camadaAtualizar();
  return floorf((corpoAtual(estilo) - (float)ESTILOS[estilo].corpo) * 1.21f * 0.5f + 0.5f);
}

void txt_encerrar(void) {
  addonEmojiFechar();
  addonLayoutFechar();
  for (int k = 0; k < TXT_NCAM; k++) importadasFechar(k);
  importadasRevisao = 0;
  arabeBoldFechar();
  gfx_mini_liberar(&bordaMini);
  limparCacheTexto();
  // ORDEM: a fonte primeiro, o RWops depois, o buffer por ultimo. A face do
  // FreeType ainda referencia o stream, e o stream, os bytes.
  for (int f = 0; f < TXT_FAMILIA_N; f++) liberarFamilia((TxtFamilia)f);
  for (int i = 0; i < TXT_LEG_N; i++) {
    if (fontesLegendaLG[i]) TTF_CloseFont(fontesLegendaLG[i]);
    fontesLegendaLG[i] = NULL;
  }
  memset(tentouLegendaLG, 0, sizeof tentouLegendaLG);
  for (int i = 0; i < TXT_NFONTES; i++)
    for (int e = 0; e < ESC_N; e++)
      for (int c = 0; c < RES_CAND; c++)
        if (reservas[e][c][i]) { TTF_CloseFont(reservas[e][c][i]); reservas[e][c][i] = NULL; }
  memset(reservaFalhou, 0, sizeof reservaFalhou);
  for (int k = 1; k < TXT_NCAM; k++) fecharCamadaAmpliada(k);
  fdEsquecer();
  memset(familiaTentada, 0, sizeof familiaTentada);
  memset(avisoFallback, 0, sizeof avisoFallback);
  memset(caminhoReserva, 0, sizeof caminhoReserva);
  for (int m = 0; m < 4; m++) { free(bytesMono[m]); bytesMono[m] = NULL; tamMono[m] = 0; monoTentada[m] = 0; }
  for (int t = 0; t < 4; t++) { free(bytesTexto[t]); bytesTexto[t] = NULL; tamTexto[t] = 0; textoTentado[t] = 0; }
  TTF_Quit();
}

// UMA LINHA, MAIS DE UMA FONTE. A linha com arabe vai inteira para a fonte de
// reserva (fonteDe), preferindo a NotoSansArabic-Regular-Subset.ttf
// embarcada, que NAO TEM LATIM: so espaco, digitos e ", . : !". Um "·" da linha
// de meta, os parenteses, aspas «», o hifen, o "…" do corte e qualquer nome em
// latim ("Breaking Bad") no meio da sinopse saiam como .notdef — os quadrados
// "do lado das frases" do relato do .tpk 4/5. Agora a linha e desenhada em
// CORRIDAS: cada caractere que a reserva nao tem e a fonte da interface (ou a
// Inter) tem vai para ela, e as corridas sao coladas lado a lado na mesma linha
// de base. So acontece quando a fonte da linha e uma reserva; a linha comum (a
// fonte principal ou a Inter) nao passa aqui e sai identica a antes.
#define TXT_CORR_MAX 32
typedef struct { int ini, fim; TTF_Font *f; } Corrida;

// As fontes que completam a reserva `f`: a principal da familia e a Inter.
// NULL nas duas quando `f` ja e uma delas.
static void altDe(TxtFamilia familia, TxtEstilo estilo, TTF_Font *f,
                  TTF_Font **a, TTF_Font **b) {
  *a = *b = NULL;
  if (familia < TXT_FAMILIA_INTER || familia >= TXT_FAMILIA_N) familia = TXT_FAMILIA_INTER;
  if (!f || estilo < 0 || estilo >= TXT_NFONTES) return;
  if (f == fontes[familia][estilo] || f == fontes[TXT_FAMILIA_INTER][estilo]) return;
  if (estilo >= TXT_LEG_50 && estilo <= TXT_LEG_300 && f == fontesLegendaLG[estilo - TXT_LEG_50]) return;
  *a = fontes[familia][estilo];
  *b = fontes[TXT_FAMILIA_INTER][estilo];
  if (*b == *a) *b = NULL;
}

// Corta `s` em corridas de uma fonte so. Espaco fica na corrida de antes (nao
// vira corrida propria). Mais corridas que `max`: uma so, na fonte da linha.
static int corridasDe(TTF_Font *f, TTF_Font *a, TTF_Font *b, const char *s,
                      Corrida *c, int max) {
  const unsigned char *p = (const unsigned char *)s;
  int n = 0;
  if (!a && !b) { c[0].ini = 0; c[0].fim = (int)strlen(s); c[0].f = f; return 1; }
  while (*p) {
    int tam = 1, pos = (int)((const char *)p - s);
    Uint32 cp = decodifica(p, &tam);
    TTF_Font *g = f;
    if (cp == ' ' && n) g = c[n - 1].f;
    else if (cp < 0x10000 && !TTF_GlyphIsProvided(f, (Uint16)cp)) {
      if (a && TTF_GlyphIsProvided(a, (Uint16)cp)) g = a;
      else if (b && TTF_GlyphIsProvided(b, (Uint16)cp)) g = b;
    }
    if (n && c[n - 1].f == g) c[n - 1].fim = pos + tam;
    else if (n == max) { c[0].ini = 0; c[0].fim = (int)strlen(s); c[0].f = f; return 1; }
    else { c[n].ini = pos; c[n].fim = pos + tam; c[n].f = g; n++; }
    p += tam;
  }
  return n;
}

// #335: synthetic Arabic bold merges joined glyphs and blurs dots. Use the
// real Arabic Bold face; Latin in mixed lines keeps its own emphasis.
static int txtTemLatim(const char *s) {
  for (; s && *s; s++) if ((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z')) return 1;
  return 0;
}

// Real Arabic Bold face, opened on demand and matched to the height of the
// regular da linha (#440). Sem o arquivo: arabe sem negrito sintetico.
// Cache por camada, corpo da linha e face regular.
#define ARABE_BOLD_N 32
static struct { int corpo; TTF_Font *regular, *f; } arabeBoldCache[TXT_NCAM][ARABE_BOLD_N];
static TTF_Font *arabeBoldFace(TTF_Font *regular) {
  int i;
  if (!regular || !arabeBoldCaminho[0] || arabeCorpo < 4) return NULL;
  const char *family = TTF_FontFaceFamilyName(regular);
  const char *path = family && !strcmp(family, "Noto Sans Arabic") ? arabeBoldCaminho : naskhBoldCaminho;
  for (i = 0; i < ARABE_BOLD_N; i++) {
    if (arabeBoldCache[camada][i].corpo == arabeCorpo &&
        arabeBoldCache[camada][i].regular == regular) return arabeBoldCache[camada][i].f;
    if (!arabeBoldCache[camada][i].corpo) {
      arabeBoldCache[camada][i].corpo = arabeCorpo;   // tentou: f NULL = arquivo ausente
      arabeBoldCache[camada][i].regular = regular;
      arabeBoldCache[camada][i].f = TTF_OpenFont(path, arabeCorpo);
      int corpo = arabeBoldCache[camada][i].f ?
          corpoNegrito(regular, arabeBoldCache[camada][i].f, arabeCorpo, 0xFEE1) : arabeCorpo;
      if (arabeBoldCache[camada][i].f && corpo != arabeCorpo && corpo >= 4) {
        TTF_CloseFont(arabeBoldCache[camada][i].f);
        arabeBoldCache[camada][i].f = TTF_OpenFont(path, corpo);
      }
      if (arabeBoldCache[camada][i].f)
        printf("[leg] negrito arabe: face Bold real, %d px\n", corpo);
      return arabeBoldCache[camada][i].f;
    }
  }
  return NULL;
}
static void arabeBoldFechar(void) {
  int c, i;
  for (c = 0; c < TXT_NCAM; c++)
    for (i = 0; i < ARABE_BOLD_N; i++) {
      if (arabeBoldCache[c][i].f) TTF_CloseFont(arabeBoldCache[c][i].f);
      arabeBoldCache[c][i].f = NULL; arabeBoldCache[c][i].corpo = 0;
      arabeBoldCache[c][i].regular = NULL;
    }
}

// Estilo TTF somado a uma fonte de corrida (o negrito/italico da legenda), e
// devolvido depois.
static int estiloSoma(TTF_Font *g, TTF_Font *f, int extra) {
  int ant = TTF_GetFontStyle(g);
  if (g != f && extra && (ant | extra) != ant) TTF_SetFontStyle(g, ant | extra);
  return ant;
}
static void estiloVolta(TTF_Font *g, TTF_Font *f, int ant) {
  if (g != f && TTF_GetFontStyle(g) != ant) TTF_SetFontStyle(g, ant);
}

// `h` (may be NULL) gets the height renderCorridas' surface will have: the
// tallest ascent plus the deepest part below it. On SDL_ttf 2.0.14 a glyph
// that hangs below the face's descent makes that taller than TTF_FontHeight.
static int medirCorridas(TTF_Font *f, TTF_Font *a, TTF_Font *b, const char *s,
                         int extra, int *w, int *h) {
#ifdef NV_ADDON_LAYOUT_TEST
  extern void fonte_addon_measure(void);
  fonte_addon_measure();
#endif
  Corrida c[TXT_CORR_MAX];
  int n = corridasDe(f, a, b, s, c, TXT_CORR_MAX), i, soma = 0, asc = 0, abaixo = 0;
  if (n <= 1) { int ah = 0, r = TTF_SizeUTF8(f, s, w, &ah); if (h) *h = ah; return r; }
  for (i = 0; i < n; i++) {
    char pedaco[1600];
    int cw = 0, ch = 0, ant, len = c[i].fim - c[i].ini;
    if (len <= 0 || len >= (int)sizeof pedaco) continue;
    memcpy(pedaco, s + c[i].ini, (size_t)len); pedaco[len] = 0;
    { TTF_Font *g = c[i].f; int ex = extra;
      if (bidi_tem_arabe(pedaco)) {
        TTF_Font *bf = arabeBoldFace(g);
        if (bf) { g = bf; ex &= ~TTF_STYLE_BOLD; }
      }
      ant = estiloSoma(g, f, ex);
      if (TTF_SizeUTF8(g, pedaco, &cw, &ch) == 0) {
        int as = TTF_FontAscent(g);
        soma += cw;
        if (as > asc) asc = as;
        if (ch - as > abaixo) abaixo = ch - as;
      }
      estiloVolta(g, f, ant); }
  }
  *w = soma;
  if (h) *h = asc + abaixo;
  return 0;
}

static SDL_Surface *renderCorridas(TTF_Font *f, TTF_Font *a, TTF_Font *b,
                                   const char *s, SDL_Color cor, int extra) {
  Corrida c[TXT_CORR_MAX];
  SDL_Surface *sf[TXT_CORR_MAX], *out;
  TTF_Font *gf[TXT_CORR_MAX];
  int n = corridasDe(f, a, b, s, c, TXT_CORR_MAX), i, asc = 0, abaixo = 0, w = 0, x = 0;
  if (n <= 1) return TTF_RenderUTF8_Blended(f, s, cor);
  for (i = 0; i < n; i++) {
    char pedaco[1600];
    int ant, len = c[i].fim - c[i].ini, as, ex = extra;
    TTF_Font *g = c[i].f;
    sf[i] = NULL; gf[i] = g;
    if (len <= 0 || len >= (int)sizeof pedaco) continue;
    memcpy(pedaco, s + c[i].ini, (size_t)len); pedaco[len] = 0;
    if (bidi_tem_arabe(pedaco)) {
      TTF_Font *bf = arabeBoldFace(g);
      if (bf) { g = bf; ex &= ~TTF_STYLE_BOLD; }
    }
    gf[i] = g; as = TTF_FontAscent(g);
    ant = estiloSoma(g, f, ex);
    sf[i] = TTF_RenderUTF8_Blended(g, pedaco, cor);
    estiloVolta(g, f, ant);
    if (!sf[i]) continue;
    if (as > asc) asc = as;
    if (sf[i]->h - as > abaixo) abaixo = sf[i]->h - as;
    w += sf[i]->w;
  }
  out = w > 0 && asc + abaixo > 0
      ? nv_superficie(0, w, asc + abaixo, 32, SDL_PIXELFORMAT_ARGB8888) : NULL;
  if (out) SDL_FillRect(out, NULL, 0);
  for (i = 0; i < n; i++) {
    if (!sf[i]) continue;
    if (out) {
      SDL_Rect d = { x, asc - TTF_FontAscent(gf[i]), sf[i]->w, sf[i]->h };
      // Copia crua (alfa incluso): as corridas nao se sobrepoem.
      SDL_SetSurfaceBlendMode(sf[i], SDL_BLENDMODE_NONE);
      SDL_BlitSurface(sf[i], NULL, out, &d);
    }
    x += sf[i]->w;
    SDL_FreeSurface(sf[i]);
  }
  return out;
}

// Color emoji are composed into the same cached surface as their text runs.
#include <SDL2/SDL_image.h>
#include "emoji_atlas.h"
static SDL_Surface *addonAtlas;
static int addonAtlasTried;
static void addonEmojiFechar(void) {
  SDL_FreeSurface(addonAtlas); addonAtlas = NULL; addonAtlasTried = 0;
}
// Longest match keeps ZWJ, modifiers, flags and optional VS16 atomic.
static int addonEmoji(const char *s, int *bytes) {
  unsigned cp[EMOJI_MAX_POINTS] = {0}; int ends[EMOJI_MAX_POINTS] = {0}, count = 0;
  const unsigned char *p = (const unsigned char *)s;
  while (*p && count < EMOJI_MAX_POINTS) {
    int nb;
    unsigned point = decodifica(p, &nb); p += nb;
    // VS15 requests text presentation; never substitute a color image.
    if (point == 0xFE0E) { if (count) cp[count - 1] = 0xFFFFFFFFu; break; }
    if (point == 0xFE0F && count) { ends[count - 1] = (int)((const char *)p - s); continue; }
    cp[count] = point;
    ends[count++] = (int)((const char *)p - s);
  }
  size_t low = 0, high = sizeof emojiKeys / sizeof *emojiKeys;
  while (low < high) {
    size_t mid = low + (high - low) / 2;
    if (emojiKeys[mid][0] < cp[0]) low = mid + 1; else high = mid;
  }
  for (int len = count; len > 0; len--)
    for (size_t i = low; i < sizeof emojiKeys / sizeof *emojiKeys && emojiKeys[i][0] == cp[0]; i++) {
      int match = 1;
      for (int j = 0; j < EMOJI_MAX_POINTS; j++) if (emojiKeys[i][j] != (j < len ? cp[j] : 0)) match = 0;
      if (match) {
        *bytes = ends[len - 1];
        if (!strncmp(s + *bytes, "\xef\xb8\x8f", 3)) *bytes += 3;
        return (int)i;
      }
    }
  return -1;
}

// The source span includes selectors even when the raster has no separate glyph.
static int addonClusterBytes(const char *p) {
  int n;
  if (addonEmoji(p, &n) >= 0) return n;
  decodifica((const unsigned char *)p, &n);
  if (!strncmp(p + n, "\xef\xb8\x8e", 3) || !strncmp(p + n, "\xef\xb8\x8f", 3)) n += 3;
  return n;
}

// #705: os unicos bytes ASCII que abrem uma sequencia de emoji na tabela —
// os keycaps '#', '*' e '0'..'9', sempre seguidos de U+FE0F U+20E3. Montado
// da propria emojiKeys para nunca dessincronizar do atlas: todo outro ASCII
// e descartado sem chamar addonEmoji, e so byte fora do ASCII (ou um desses)
// paga a decodificacao de olhada e a busca binaria. Antes disto o laço de
// addonRun chamava addonEmoji em CADA posicao da linha — uma decodificacao
// de ate EMOJI_MAX_POINTS pontos + busca por caractere, o custo dominante da
// medicao da folha de fontes com 200+ linhas.
static char addonEmojiAscii[128];
static int addonEmojiAsciiPronto;
static void addonEmojiAsciiMontar(void) {
  if (addonEmojiAsciiPronto) return;
  for (size_t i = 0; i < sizeof emojiKeys / sizeof *emojiKeys; i++)
    if (emojiKeys[i][0] < 128) addonEmojiAscii[emojiKeys[i][0]] = 1;
  addonEmojiAsciiPronto = 1;
}

// #1337: letras matemáticas em negrito (serifa, itálica, cursiva, fraktur
// e sem serifa) e as duas séries de dígitos em negrito.
static int addonNegrito(Uint32 cp) {
  return (cp >= 0x1D400 && cp <= 0x1D433) || (cp >= 0x1D468 && cp <= 0x1D49B) ||
         (cp >= 0x1D4D0 && cp <= 0x1D503) || (cp >= 0x1D56C && cp <= 0x1D59F) ||
         (cp >= 0x1D5D4 && cp <= 0x1D607) || (cp >= 0x1D63C && cp <= 0x1D66F) ||
         (cp >= 0x1D7CE && cp <= 0x1D7D7) || (cp >= 0x1D7EC && cp <= 0x1D7F5);
}

static TTF_Font *addonFonteComum(TxtFamilia family, TxtEstilo style, Uint32 cp, char comum) {
  char letra[] = { comum, 0 };
  if (addonNegrito(cp) && !familiaImportada(family) && pesoBase(ESTILOS[style].peso) != PESO_BOLD) {
    TxtEstilo bold = txt_papel_vod(ESTILOS[style].corpo, 700);
    if (pesoBase(ESTILOS[bold].peso) == PESO_BOLD && corpoAtual(bold) == corpoAtual(style)) {
      TTF_Font *forte = fonteDe(family, bold, letra);
      if (forte && TTF_GlyphIsProvided(forte, comum)) return forte;
    }
  }
  return fonteDe(family, style, letra);
}

static int addonRun(TxtEstilo style, TxtFamilia family, const char *p,
                    char *run, int *emoji, TTF_Font **font) {
  int nb;
  *emoji = addonEmoji(p, &nb);
  if (*emoji >= 0) { run[0] = 0; return nb; }
  int n = 0, used = 0;
  *font = NULL;
  addonEmojiAsciiMontar();
  // #705: para um caractere ASCII isolado fonteDe devolve sempre a MESMA
  // fonte principal da cascata (o atalho de ASCII puro em fonteDe) — menos em
  // familia importada, que entra por fonteDeLento antes do atalho. Medir uma
  // vez por corrida com "A" e comparar ponteiros da exatamente o resultado
  // que a chamada por caractere daria, sem uma chamada por byte.
  const int importada = familiaImportada(family);
  TTF_Font *asciiPrincipal = importada ? NULL : fonteDe(family, style, "A");
  while (p[n] && n < 2040) {
    int k;
    unsigned char c0 = (unsigned char)p[n];
    if (n && (c0 >= 0x80 || addonEmojiAscii[c0]) && addonEmoji(p + n, &k) >= 0) break;
    Uint32 cp = decodifica((const unsigned char *)p + n, &k);
    if (n + k >= 2048) break;
    // Presentation controls belong to the source cluster, with no glyph or
    // advance of their own on SDL_ttf builds without HarfBuzz.
    if (cp == 0xFE0E || cp == 0xFE0F) { n += k; continue; }
    TTF_Font *f;
    if (*font && p[n] == ' ') f = *font;
    else if (!importada && k == 1 && c0 < 0x80) f = asciiPrincipal;
    else { char point[5]; memcpy(point, p + n, (size_t)k); point[k] = 0;
           f = fonteDe(family, style, point); }
    // Só dobra no buffer de desenho, depois de tentar o glifo original.
    // n continua contando bytes da fonte do addon, mesmo se used avançar só um.
    char comum = 0;
    if (cp >= 0x1D400 && cp <= 0x1D7FF && (!f || !glifoFornecido32(f, cp))) {
      comum = nv_dobra_estilizada(cp);
      if (comum) f = addonFonteComum(family, style, cp, comum);
    }
    if (*font && f != *font) break;
    *font = f;
    if (comum) run[used++] = comum;
    else { memcpy(run + used, p + n, (size_t)k); used += k; }
    n += k;
  }
  run[used] = 0;
  return n;
}

// Both measurement and rasterization use these exact run widths/heights.
static SDL_Surface *addonSurface(TxtEstilo style, const char *s, SDL_Color color,
                                  TxtFamilia family, int draw, int *width, int *height) {
  int w = 0, h = 0, pass;
  SDL_Surface *out = NULL;
  int em = (int)(corpoAtual(style) * ESC_T + .5f);
  for (pass = 0; pass <= draw; pass++) {
    int x = 0;
    for (const char *p = s; *p;) {
      TTF_Font *f = NULL;
      char run[2048]; int id, n = addonRun(style, family, p, run, &id, &f), rw = em, rh = em;
      SDL_Surface *part = NULL;
      if (!n) break;
      if (id < 0) {
        rw = 0;
        TTF_Font *a, *b;
#ifdef NV_GLYPH_RENDER_TEST
        extern void glyphrender_run(const char *text, TTF_Font *font);
        glyphrender_run(run, f);
#endif
        if (f) {
          char vis[4096]; altDe(family, style, f, &a, &b);
          const char *v = visualDe(f, run, vis, sizeof vis);
          medirCorridas(f, a, b, v, 0, &rw, NULL);
          // Run height includes every fallback face, even during measure-only.
          Corrida c[TXT_CORR_MAX]; int nc = corridasDe(f, a, b, v, c, TXT_CORR_MAX);
          int ascent = 0, below = 0;
          for (int j = 0; j < nc; j++) {
            int a = TTF_FontAscent(c[j].f), b = TTF_FontHeight(c[j].f) - a;
            if (a > ascent) ascent = a;
            if (b > below) below = b;
          }
          rh = ascent + below;
          if (pass) {
            part = renderCorridas(f, a, b, v, color, 0);
            if (part) { rw = part->w; rh = part->h; }
          }
        }
      }
      if (!pass) { w += rw; if (rh > h) h = rh; }
      else if (out) {
        SDL_Rect dest = {x, (h - rh) / 2, rw, rh};
        if (id >= 0) {
          if (!addonAtlasTried) {
            addonAtlasTried = 1;
            SDL_Surface *loaded = IMG_Load(addonEmojiPath);
            if (loaded) addonAtlas = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_ARGB8888, 0);
            SDL_FreeSurface(loaded);
          }
          if (addonAtlas) {
            SDL_Rect src = {(id % EMOJI_COLUMNS) * 32, (id / EMOJI_COLUMNS) * 32, 32, 32};
            SDL_BlitScaled(addonAtlas, &src, out, &dest);
          }
        } else if (part) SDL_BlitSurface(part, NULL, out, &dest);
      }
#ifdef NV_ADDON_LAYOUT_TEST
      if (pass && out) {
        extern void fonte_addon_box(int x, int y, int w, int h, int emoji);
        fonte_addon_box(x, (h-rh)/2, rw, rh, id);
      }
#endif
      SDL_FreeSurface(part); x += rw; p += n;
    }
    if (!pass && draw && w > 0 && h > 0) {
      out = nv_superficie(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
      if (out) SDL_FillRect(out, NULL, 0);
    }
  }
  if (width) *width = w;
  if (height) *height = h;
  return out;
}

// O que linhaFamilia desenharia para `s` (ver text.h): a string visual, em
// quantas corridas e quantos caracteres ficam sem glifo na fonte da corrida
// (o quadradinho). Para o teste e o diagnostico, como txt_fonte_da_linha.
int txt_visual_da_linha(TxtFamilia familia, TxtEstilo estilo, const char *s,
                        char *out, size_t tam, int *nCorridas) {
  char limpo[1024], vis[1600];
  Corrida c[TXT_CORR_MAX];
  TTF_Font *fl, *a1, *a2;
  const char *v;
  int n, i, falta = 0;
  if (out && tam) out[0] = 0;
  if (nCorridas) *nCorridas = 0;
  camadaAtualizar();
  importadasAtualizar();
  if (!familiaImportada(familia) && (familia < TXT_FAMILIA_INTER || familia >= TXT_FAMILIA_N)) familia = TXT_FAMILIA_INTER;
  if (!s || estilo < 0 || estilo >= TXT_NFONTES || !(fl = fonteDe(familia, estilo, s))) return -1;
  altDe(familia, estilo, fl, &a1, &a2);
  s = semDecorativoSemGlifo(fl, a1, a2, s, limpo, sizeof limpo);
  v = visualDe(fl, s, vis, sizeof vis);
  n = corridasDe(fl, a1, a2, v, c, TXT_CORR_MAX);
  for (i = 0; i < n; i++) {
    const unsigned char *p = (const unsigned char *)v + c[i].ini;
    while ((const char *)p < v + c[i].fim) {
      int k = 1;
      Uint32 cp = decodifica(p, &k);
      if (cp != ' ' && (cp >= 0x10000 || !TTF_GlyphIsProvided(c[i].f, (Uint16)cp))) falta++;
      p += k;
    }
  }
  if (out && tam) snprintf(out, tam, "%s", v);
  if (nCorridas) *nCorridas = n;
  return falta;
}

// `enfase` e a combinacao TXT_ENF_* pedida pela LEGENDA ASS, e so por ela.
//
// NEGRITO E ITALICO AQUI SAO SINTETICOS, e isso e uma escolha e nao um
// descuido: o pacote embarca Regular, Medium e Bold da Inter Display e NENHUM
// italico (ver a nota de ESTILOS la em cima — acrescentar arquivo de fonte
// esta fora de questao com o ipk em 166 MB). O SDL_ttf inclina e engorda o
// glifo por conta propria, que e pior do que uma face desenhada e melhor do
// que perder a distincao: num ASS de anime o italico e o que separa o
// pensamento da fala, e o negrito e o que separa o letreiro do dialogo.
//
// A ENFASE ENTRA NA CHAVE DO CACHE. Sem isso a mesma frase em italico e em
// redondo dividiriam a mesma textura, e qual das duas a tela mostra dependeria
// de quem rasterizou primeiro.
static SDL_Surface *rasterLinha(TxtEstilo estilo, const char *s, SDL_Color cor,
                                TxtFamilia familia, int enfase);
static SDL_Surface *rasterTracking(TxtEstilo estilo, const char *s, SDL_Color cor,
                                   TxtFamilia familia, float trk, float *larg);

#define ATLAS_MAX_LINHA_CPS 256
#define ATLAS_MAX_CORPO_PX  72

static int cpComplexoAtlas(Uint32 cp) {
  if (cp == 0 || cp >= 65536u) return 1;
  if (cp == 0x200Cu || cp == 0x200Du || cp == 0x200Eu || cp == 0x200Fu) return 1;
  if (cp >= 0x0300u && cp <= 0x036Fu) return 1;
  if (cp >= 0x0590u && cp <= 0x08FFu) return 1;
  if (cp >= 0x0900u && cp <= 0x109Fu) return 1;
  if (cp >= 0x1100u && cp <= 0x11FFu) return 1;
  if (cp >= 0x1780u && cp <= 0x17FFu) return 1;
  if (cp >= 0x1AB0u && cp <= 0x1AFFu) return 1;
  if (cp >= 0x1DC0u && cp <= 0x1DFFu) return 1;
  if (cp >= 0x202Au && cp <= 0x202Eu) return 1;
  if (cp >= 0x2066u && cp <= 0x2069u) return 1;
  if (cp >= 0x20D0u && cp <= 0x20FFu) return 1;
  if (cp >= 0xA960u && cp <= 0xA97Fu) return 1;
  if (cp >= 0xD7B0u && cp <= 0xD7FFu) return 1;
  if (cp >= 0xFB1Du && cp <= 0xFEFFu) return 1;
  return 0;
}

// A GSUB calt da Inter Display pode mudar glifos mesmo com espacos
// no contexto ("1080 × 720", "≈42 min assistidos"). O atlas usa glifos
// isolados. O ponto medio (U+00B7) e as reticencias (U+2026) ficam no atlas.
static int cpGatilhoCaltAtlas(uint32_t cp) {
  if (TXT_SEM_GSUB) return 0;
  if (cp > 0 && cp < 128u) return strchr("()[]{}:-+<>=*~@", (int)cp) != NULL;
  if ((cp >= 0x2196u && cp <= 0x2199u) ||
      (cp >= 0x27F5u && cp <= 0x27FAu) ||
      (cp >= 0xE000u && cp <= 0xF8FFu)) return 1;
  switch (cp) {
    case 0x00B1u: case 0x00D7u: case 0x00F7u:
    case 0x2012u: case 0x2013u: case 0x2014u:
    case 0x2022u: case 0x2023u: case 0x2043u: case 0x204Cu: case 0x204Du:
    case 0x2190u: case 0x2192u: case 0x2194u:
    case 0x21D0u: case 0x21D2u: case 0x21D4u:
    case 0x2212u: case 0x2248u: case 0x2260u: case 0x2264u: case 0x2265u:
    case 0x25AAu: case 0x25E6u:
      return 1;
    default:
      return 0;
  }
}

static int atlasCriarPagina(int p) {
  if (p < 0 || p >= ATLAS_MAX_PAGINAS) return 0;
  if (atlasPaginas[p].tex) return 1;
  size_t n = (size_t)ATLAS_W * ATLAS_H;
  unsigned char *fundo = malloc(n * 2);
  if (!fundo) return 0;
  // Branco transparente, como no SDL_ttf: GL_LINEAR interpola apenas a cobertura.
  for (size_t i = 0; i < n; i++) { fundo[i * 2] = 255; fundo[i * 2 + 1] = 0; }
  GLuint t = 0;
  glGenTextures(1, &t);
  if (!t) { free(fundo); return 0; }
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE_ALPHA, ATLAS_W, ATLAS_H, 0,
               GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, fundo);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  free(fundo);
  gfx_tex_esquecer(0);
  atlasPaginas[p].tex = t;
  atlasPaginas[p].penX = ATLAS_PAD;
  atlasPaginas[p].penY = ATLAS_PAD;
  atlasPaginas[p].shelfH = 0;
  txt_c3_tex_criadas++;
  return 1;
}

static void atlasSubir(int pagina, int x, int y, int w, int h, const unsigned char *px) {
  glBindTexture(GL_TEXTURE_2D, atlasPaginas[pagina].tex);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, px);
  txt_c3_atlas_envios++;
}

// ENVIO JUNTO. Cada glifo novo subia sozinho, a uma pagina que a GPU ainda usava: na
// TCL a espera do driver em glTexSubImage2D era a pilha de texto mais vista nos quadros
// acima de 22 ms da entrada na Home (6 amostras de ~4 ms). Agora os glifos esperam aqui
// e sobem antes do primeiro desenho que precisa deles. Os vizinhos de prateleira vao num
// retangulo so: entre o primeiro e o ultimo so ha eles e o fundo da pagina
// (atlasCriarPagina), entao nao e preciso guardar copia dela.
static void atlasEnviar(void) {
  if (!atlasNEnvios) return;
  for (int i = 0, j; i < atlasNEnvios; i = j) {
    const AtlasEnvio *a = &atlasEnvios[i];
    int w = a->w, h = a->h;
    for (j = i + 1; j < atlasNEnvios && atlasEnvios[j].pagina == a->pagina && atlasEnvios[j].y == a->y; j++) {
      w = atlasEnvios[j].x + atlasEnvios[j].w - a->x;
      h = SDL_max(h, atlasEnvios[j].h);
    }
    int passo = (w * 2 + 3) & ~3;
    unsigned char *tira = j > i + 1 ? malloc((size_t)passo * (size_t)h) : NULL;
    if (tira) {
      for (int k = 0; k < passo * h; k += 2) { tira[k] = 255; tira[k + 1] = 0; }
      for (int k = i; k < j; k++) {
        const AtlasEnvio *e = &atlasEnvios[k];
        int pe = (e->w * 2 + 3) & ~3;
        for (int y = 0; y < e->h; y++)
          memcpy(tira + (size_t)y * (size_t)passo + (size_t)(e->x - a->x) * 2,
                 e->px + (size_t)y * (size_t)pe, (size_t)e->w * 2);
      }
      atlasSubir(a->pagina, a->x, a->y, w, h, tira);
      free(tira);
    } else
      for (int k = i; k < j; k++) {
        const AtlasEnvio *e = &atlasEnvios[k];
        atlasSubir(e->pagina, e->x, e->y, e->w, e->h, e->px);
      }
  }
  gfx_tex_esquecer(0);
  for (int i = 0; i < atlasNEnvios; i++) free(atlasEnvios[i].px);
  atlasNEnvios = 0;
  atlasLote++;
}

// A chave do glifo de `f`, aberta como `estilo` de `familia`. So a Inter do app:
// reserva, importada e as outras familias ficam no ponteiro.
static uintptr_t atlasChave(TTF_Font *f, TxtFamilia familia, TxtEstilo estilo) {
  static int ligado = -1;   // NUVIO_OPT_OFF=glifoid: um glifo por TTF_Font
  if (ligado < 0) ligado = !gfx_opt_fora("glifoid");
  if (ligado && familia == TXT_FAMILIA_INTER && f == fontes[familia][estilo] && identInter[camada][estilo])
    return identInter[camada][estilo] | ((unsigned)TTF_GetFontStyle(f) << 1);
  return (uintptr_t)f;
}

static AtlasGlifo *atlasObterGlifo(TTF_Font *fonte, uintptr_t fp, Uint16 cp, int *cheio) {
  unsigned h = (unsigned)((fp >> 4) ^ (fp >> 16) ^ ((unsigned)cp * 2654435761u));
  int livre = -1;
  *cheio = 0;
  for (int k = 0; k < ATLAS_GLIFOS_MAX; k++) {
    int idx = (int)((h + (unsigned)k) & (ATLAS_GLIFOS_MAX - 1));
    if (!atlasGlifos[idx].ocupado) { livre = idx; break; }
    if (atlasGlifos[idx].chave == fp && atlasGlifos[idx].cp == cp)
      return &atlasGlifos[idx];
  }
  if (livre < 0 || atlasNGlifos >= (ATLAS_GLIFOS_MAX * 3) / 4) {
    *cheio = 1;
    return NULL;
  }
  int minx = 0, maxx = 0, maxy = 0, adv = 0;
  if (TTF_GlyphMetrics(fonte, cp, &minx, &maxx, NULL, &maxy, &adv) != 0)
    return NULL;
  SDL_Surface *sf = TTF_RenderGlyph_Blended(fonte, cp, (SDL_Color){255, 255, 255, 255});
  if (!sf) return NULL;
  SDL_Surface *cv = SDL_ConvertSurfaceFormat(sf, SDL_PIXELFORMAT_ABGR8888, 0);
  SDL_FreeSurface(sf);
  if (!cv) return NULL;

  int x0 = cv->w, y0 = cv->h, x1 = -1, y1 = -1;
  for (int y = 0; y < cv->h; y++) {
    const Uint32 *row = (const Uint32 *)((const Uint8 *)cv->pixels + (size_t)y * (size_t)cv->pitch);
    for (int x = 0; x < cv->w; x++) {
      if ((row[x] >> 24) > 0) {
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
      }
    }
  }

  AtlasGlifo *g = &atlasGlifos[livre];
  memset(g, 0, sizeof *g);
  g->chave = fp;
  g->fonte = fonte;
  g->cp = cp;
  g->adv = (short)adv;
  g->minx = (short)minx;
  g->maxx = (short)maxx;
  // SDL_ttf desloca o bitmap isolado para baixo quando excede o ascendente.
  // Tire esse recuo aqui para depois aplicar um unico recuo a toda a linha.
  g->recuoY = (short)SDL_max(0, maxy - TTF_FontAscent(fonte));
  if (TXT_SEM_GSUB) {
    const Uint16 so[2] = {cp, 0};
    int w = 0;
    TTF_SizeUNICODE(fonte, so, &w, NULL);
    g->dir = (short)(w + SDL_min(0, minx));
  }

  if (x1 < x0 || y1 < y0) {
    SDL_FreeSurface(cv);
    g->ocupado = 1;
    atlasNGlifos++;
    return g;
  }

  int gw = x1 - x0 + 1;
  int gh = y1 - y0 + 1;
  if (gw + 2 * ATLAS_PAD > ATLAS_W || gh + 2 * ATLAS_PAD > ATLAS_H) {
    SDL_FreeSurface(cv);
    return NULL;
  }

  int pag = -1, px = 0, py = 0;
  for (int p = 0; p < ATLAS_MAX_PAGINAS; p++) {
    if (!atlasCriarPagina(p)) { SDL_FreeSurface(cv); return NULL; }
    AtlasPagina *pg = &atlasPaginas[p];
    int tx = pg->penX, ty = pg->penY, th = pg->shelfH;
    if (tx + gw + ATLAS_PAD > ATLAS_W) {
      tx = ATLAS_PAD;
      ty += th + ATLAS_PAD;
      th = 0;
    }
    if (ty + gh + ATLAS_PAD <= ATLAS_H) {
      pag = p; px = tx; py = ty;
      pg->penX = tx + gw + ATLAS_PAD;
      pg->penY = ty;
      pg->shelfH = gh > th ? gh : th;
      break;
    }
  }
  if (pag < 0) {
    SDL_FreeSurface(cv);
    *cheio = 1;
    return NULL;
  }

  // Linha com passo multiplo de 4: o alinhamento de envio e de quem chamou.
  int passo = (gw * 2 + 3) & ~3;
  unsigned char *pack = (unsigned char *)malloc((size_t)passo * (size_t)gh);
  if (!pack) { SDL_FreeSurface(cv); return NULL; }
  for (int y = 0; y < gh; y++) {
    const Uint32 *src = (const Uint32 *)((const Uint8 *)cv->pixels + (size_t)(y0 + y) * (size_t)cv->pitch) + x0;
    unsigned char *d = pack + (size_t)y * (size_t)passo;
    for (int x = 0; x < gw; x++) { d[x * 2] = 255; d[x * 2 + 1] = (unsigned char)(src[x] >> 24); }
  }
  SDL_FreeSurface(cv);

  if (atlasNEnvios == ATLAS_ENVIOS_MAX) atlasEnviar();
  atlasEnvios[atlasNEnvios++] = (AtlasEnvio){pack, (short)px, (short)py, (short)gw, (short)gh, (unsigned char)pag};
  txt_c3_glifo_uploads++;

  g->pagina = (unsigned char)pag;
  g->x = (short)px;
  g->y = (short)py;
  g->w = (short)gw;
  g->h = (short)gh;
  g->offX = (short)((minx < 0 ? minx : 0) + x0);
  g->offY = (short)(y0 - g->recuoY);
  g->ocupado = 1;
  atlasNGlifos++;
  return g;
}

// A linha montada vira uma entrada da tabela.
static int atlasPublicar(int slot, TxtEstilo estilo, const char *s, TxtFamilia familia,
                         AtlasPosGlifo *pos, int n, int lineW, int lineH) {
  cache[slot].atlasTexto = strdup(s);
  if (!cache[slot].atlasTexto) { free(pos); return 0; }
  cache[slot].atlasEstilo = estilo;
  cache[slot].atlasFamilia = familia;
  cache[slot].atlasCamada = camada;
  cache[slot].glifos = pos;
  cache[slot].nGlifos = n;
  cache[slot].atlasLarguraPx = lineW;
  cache[slot].atlasAlturaPx = lineH;
  cache[slot].atlasOk = 1;
  cache[slot].atlasLote = atlasLote;
  atlasLinhaGen++;
  cache[slot].linha.tex = (GLuint)(ATLAS_TEX_TAG | ((atlasLinhaGen & 1023u) << 10) | (unsigned)(slot + 1));
  cache[slot].linha.w = (int)(lineW / ESC_T + 0.5f);
  cache[slot].linha.h = (int)(lineH / ESC_T + 0.5f);
  cache[slot].linha.pw = lineW;
  cache[slot].linha.ph = lineH;
  txt_c3_atlas_linhas++;
  return 1;
}

// O quad de um glifo com o canto da tinta em (gx, gy), recortado na linha lw x lh.
// Meio texel transparente suporta toda a rampa do GL_LINEAR na escala.
static int atlasPosGlifo(const AtlasGlifo *g, int gx, int gy, int lw, int lh, AtlasPosGlifo *out) {
  float x0 = SDL_max(0.0f, gx - 0.5f);
  float y0 = SDL_max(0.0f, gy - 0.5f);
  float x1 = SDL_min((float)lw, gx + g->w + 0.5f);
  float y1 = SDL_min((float)lh, gy + g->h + 0.5f);
  if (x1 <= x0 || y1 <= y0) return 0;
  *out = (AtlasPosGlifo){
    .dx = x0, .dy = y0, .w = x1 - x0, .h = y1 - y0,
    .u0 = (g->x + x0 - gx) / ATLAS_W,
    .v0 = (g->y + y0 - gy) / ATLAS_H,
    .u1 = (g->x + x1 - gx) / ATLAS_W,
    .v1 = (g->y + y1 - gy) / ATLAS_H,
    .pagina = g->pagina,
  };
  return 1;
}

static int atlasAceita(TxtEstilo estilo, const char *s, TxtFamilia familia) {
  // Os filtros de GSUB (calt/complexos) foram auditados so para a Inter padrao.
  // As demais familias, inclusive as importadas, preservam ligaduras e calt
  // via HarfBuzz na rota de linha inteira (onde ha HarfBuzz).
  if (familia < TXT_FAMILIA_INTER || familia >= TXT_FAMILIA_N ||
      (familia != TXT_FAMILIA_INTER && !TXT_SEM_GSUB)) return 0;
  int corpoPx = (int)(corpoAtual(estilo) * ESC_T + 0.5f);
  if (corpoPx < 8 || corpoPx > ATLAS_MAX_CORPO_PX) return 0;
  return s && *s && !temRtl(s) && !bidi_tem_arabe(s) && familiaCarregada[familia];
}

// O passo da caneta de `a` para `b`, tirado da medida do par. 0 se a medida nao o
// determina (um glifo inteiro dentro do outro).
static int atlasPasso(TTF_Font *fonte, const AtlasGlifo *a, const AtlasGlifo *b, int *passo) {
  uintptr_t fp = (uintptr_t)fonte;
  unsigned h = (unsigned)((fp >> 4) ^ (fp >> 16)) ^ ((a->cp * 31u + b->cp) * 2654435761u >> 16);
  AtlasPar *par = &atlasPares[h % ATLAS_PARES];
  if (par->fonte != fonte || par->a != a->cp || par->b != b->cp) {
    const Uint16 dois[3] = {a->cp, b->cp, 0};
    int w = 0, esq = SDL_min(0, a->minx), x;
    if (TTF_SizeUNICODE(fonte, dois, &w, NULL) != 0) return 0;
    x = w + esq - b->dir;
    if (x + b->dir <= SDL_max(0, a->maxx) || x + b->minx <= esq) return 0;
    *par = (AtlasPar){fonte, a->cp, b->cp, (short)x};
  }
  *passo = par->passo;
  return 1;
}

// A LARGURA DE CADA PREFIXO DE UMA VEZ. Medir "A", "Ab", "Abc"... com TTF_SizeUTF8
// percorre a linha inteira a cada letra (kerning e, com dois glifos na mesma casa do
// cache de 256 do SDL_ttf, TT_Load_Glyph de novo): 60 linhas de amostra faziam
// 30.699 FT_Get_Kerning, e fazem 2.370. Sem HarfBuzz a caneta anda em pixel inteiro e o passo
// so depende do par, entao a mesma conta de TTF_Size_Internal (SDL_ttf 2.22) sai numa
// passada. Tem de fechar com a linha medida; 0 = meca prefixo a prefixo.
static int atlasPrefixos(TTF_Font *fonte, AtlasGlifo *const *gs, int n, int lineW, int *larg) {
  int x = 0, esq = 0, dir = 0;
  if (!TXT_SEM_GSUB) return 0;
  for (int i = 0; i < n; i++) {
    int passo = 0;
    if (i && !atlasPasso(fonte, gs[i - 1], gs[i], &passo)) return 0;
    x += passo;
    esq = SDL_min(esq, x + gs[i]->minx);
    dir = SDL_max(dir, x + gs[i]->maxx);
    larg[i] = SDL_max(dir, x + gs[i]->dir) - esq;
  }
  return larg[n - 1] == lineW;
}

static int atlasMontarLinha(int slot, TxtEstilo estilo, const char *s, TxtFamilia familia) {
  if (!atlasAceita(estilo, s, familia)) return 0;
  TTF_Font *fonte = fonteLegendaDe(estilo, s, familia), *alt1, *alt2;
  if (!fonte) return 0;
  int st = TTF_GetFontStyle(fonte);
  if (st & (TTF_STYLE_ITALIC | TTF_STYLE_UNDERLINE | TTF_STYLE_STRIKETHROUGH)) return 0;
  altDe(familia, estilo, fonte, &alt1, &alt2);
  Corrida c[TXT_CORR_MAX];
  int nCorr = corridasDe(fonte, alt1, alt2, s, c, TXT_CORR_MAX);
  if (nCorr != 1 || c[0].f != fonte) return 0;

  Uint16 cps[ATLAS_MAX_LINHA_CPS];
  int byteEnd[ATLAS_MAX_LINHA_CPS];
  int nCps = 0;
  for (const unsigned char *p = (const unsigned char *)s; *p;) {
    int nb = 1;
    Uint32 cp = decodifica(p, &nb);
    if (nCps >= ATLAS_MAX_LINHA_CPS || cpComplexoAtlas(cp) || cpGatilhoCaltAtlas(cp)) return 0;
    p += nb;
    if (!TTF_GlyphIsProvided(fonte, (Uint16)cp)) return 0;
    byteEnd[nCps] = (int)(p - (const unsigned char *)s);
    cps[nCps++] = (Uint16)cp;
  }
  if (nCps <= 0 || byteEnd[nCps - 1] >= 1024) return 0;

  int lineW = 0, lineH = 0;
  if (TTF_SizeUTF8(fonte, s, &lineW, &lineH) != 0 || lineW <= 0 || lineH <= 0) return 0;
  AtlasGlifo *gs[ATLAS_MAX_LINHA_CPS];
  const uintptr_t chave = atlasChave(fonte, familia, estilo);
  int nVis = 0, recuoY = 0;
  for (int i = 0; i < nCps; i++) {
    int cheio = 0;
    gs[i] = atlasObterGlifo(fonte, chave, cps[i], &cheio);
    if (!gs[i]) {
      // As linhas ja devolvidas continuam validas ate txt_novo_quadro().
      if (cheio) atlasResetPendente = 1;
      return 0;
    }
    if (gs[i]->w > 0 && gs[i]->h > 0) nVis++;
    if (gs[i]->recuoY > recuoY) recuoY = gs[i]->recuoY;
  }
  AtlasPosGlifo *pos = nVis > 0 ? malloc((size_t)nVis * sizeof *pos) : NULL;
  if (nVis > 0 && !pos) return 0;

  int lead = SDL_max(0, -gs[0]->minx);
  char pref[1024];
  int larg[ATLAS_MAX_LINHA_CPS];
  const int medido = nVis > 1 && atlasPrefixos(fonte, gs, nCps, lineW, larg);
  int out = 0;
  for (int i = 0; i < nCps; i++) {
    const AtlasGlifo *glifo = gs[i];
    if (glifo->w <= 0 || glifo->h <= 0) continue;
    int gx = lead + glifo->offX;
    if (i > 0) {
      int wp = lineW;
      if (medido) wp = larg[i];
      else if (i < nCps - 1) {
        int bl = byteEnd[i];
        memcpy(pref, s, (size_t)bl);
        pref[bl] = 0;
        if (TTF_SizeUTF8(fonte, pref, &wp, NULL) != 0) wp = lineW;
      }
      int over = SDL_max(0, glifo->maxx - glifo->adv);
      gx = wp - over - glifo->adv + glifo->offX;
    }
    int gy = glifo->offY + recuoY;
    out += atlasPosGlifo(glifo, gx, gy, lineW, lineH, &pos[out]);
  }
  return atlasPublicar(slot, estilo, s, familia, pos, out, lineW, lineH);
}

// A linha de txt_tracking com os glifos do atlas: cada letra e uma linha de um glifo
// so, na conta de rasterTracking. A letra que a fonte da linha nao tem manda tudo
// para la.
static int atlasMontarTracking(int slot, TxtEstilo estilo, const char *s, TxtFamilia familia,
                               float trk, float *larg) {
  AtlasPosGlifo pos[128], *guarda;
  int n = 0, out = 0, w = 0, h = 0;
  float lx = 0.0f;
  TTF_Font *fonte = NULL;
  struct { AtlasGlifo *g; int px; } l[128];
  if (!atlasAceita(estilo, s, familia) || strlen(s) >= 1024) return 0;
  for (const unsigned char *p = (const unsigned char *)s; *p && n < 128; n++) {
    char c[8];
    int nb = 1, lw = 0, lh = 0, cheio = 0;
    Uint32 cp = decodifica(p, &nb);
    TTF_Font *f;
    memcpy(c, p, (size_t)nb); c[nb] = 0;
    p += nb;
    f = fonteDe(familia, estilo, c);
    if (!fonte) fonte = f;
    if (!f || f != fonte || cpComplexoAtlas(cp) || !TTF_GlyphIsProvided(f, (Uint16)cp) ||
        TTF_GetFontStyle(f) & (TTF_STYLE_ITALIC | TTF_STYLE_UNDERLINE | TTF_STYLE_STRIKETHROUGH) ||
        TTF_SizeUTF8(f, c, &lw, &lh) != 0) return 0;
    l[n].g = atlasObterGlifo(f, atlasChave(f, familia, estilo), (Uint16)cp, &cheio);
    if (!l[n].g) {
      if (cheio) atlasResetPendente = 1;
      return 0;
    }
    l[n].px = (int)(lx * ESC_T + 0.5f);
    if (l[n].px + lw > w) w = l[n].px + lw;
    if (lh > h) h = lh;
    lx += (float)(int)(lw / ESC_T + 0.5f);   // em duas somas, como la: o arredondamento conta
    lx += trk;
  }
  if (!n || w <= 0 || h <= 0) return 0;
  for (int i = 0; i < n; i++) {
    const AtlasGlifo *g = l[i].g;
    if (g->w > 0 && g->h > 0)
      out += atlasPosGlifo(g, l[i].px + SDL_max(0, -g->minx) + g->offX, g->offY + g->recuoY, w, h, &pos[out]);
  }
  guarda = out ? malloc((size_t)out * sizeof *guarda) : NULL;
  if (out && !guarda) return 0;
  if (out) memcpy(guarda, pos, (size_t)out * sizeof *guarda);
  if (!atlasPublicar(slot, estilo, s, familia, guarda, out, w, h)) return 0;
  cache[slot].atlasTrk = 1;
  cache[slot].atlasTrkPx = trk;
  *larg = lx > 0.0f ? lx - trk : 0.0f;
  return 1;
}

// Na ordem em que fazem falta: quase todo texto da interface sai destas.
static const Uint16 COMUNS[] = {
  'a','e','o','i','r','s','n','t','d','m','u','c','l','p','v','g','h','b','q','f','z','j','x','k','y','w',
  ' ','.',',','0','1','2','3','4','5','6','7','8','9',
  'A','S','C','P','E','T','M','D','O','R','F','N','B','I','V','L','G','H','Q','J','U','W','K','X','Y','Z',
  0xE3,0xE7,0xE1,0xE9,0xED,0xF3,0xEA,0xF5,0xFA,0xE2,0xF4,0xE0,0xB7,0x2026,'\'','!','?','%','/','&',
  0xC1,0xC9,0xCD,0xD3,0xDA,0xC7,0xC3,0xD5,0xCA,0xC2,0xD4,
};
#define N_COMUNS ((int)SDL_arraysize(COMUNS))
// O aquecimento para com metade do atlas livre, para o que ele nao previu.
#define ATLAS_AQUECE_PAGINAS (ATLAS_MAX_PAGINAS / 2)
#define ATLAS_AQUECE_GLIFOS  (ATLAS_GLIFOS_MAX / 2)
// Cada TTF_Font custa 0,7 MB: quantas abrem so por previsao.
#define PREVISTAS_MAX 16

void txt_aquecer(double ms) {
  static const int PESOS[] = { PESO_SEMI, PESO_TXT_R, PESO_TXT_M, PESO_TXT_S, PESO_TXT_B };
  static unsigned pesosLidos;
  static int estiloVez, previstas;
  const double freq = (double)SDL_GetPerformanceFrequency();
  const Uint64 t0 = SDL_GetPerformanceCounter();
  const int antes = camada;
  const TxtFamilia fam = fonteInterface;
  if (fam < TXT_FAMILIA_INTER || fam >= TXT_FAMILIA_N || (fam != TXT_FAMILIA_INTER && !TXT_SEM_GSUB) ||
      !familiaCarregada[fam] || !c3_opt_ativo() || atlasResetPendente || gfx_texto_lote_falhou()) return;
  // Os arquivos dos pesos sob demanda, um por chamada: ler 1 MB no quadro em que o
  // titulo abre e um engasgo visivel.
  for (int i = 0; i < (int)SDL_arraysize(PESOS); i++) {
    int peso = PESOS[i];
    const unsigned char *b;
    size_t n;
    if (pesosLidos & (1u << i)) continue;
    pesosLidos |= 1u << i;
    bytesDoPeso(fam, &peso, &b, &n);
    return;
  }
  for (int v = 0; v < TXT_NCAM * TXT_NFONTES; v++) {
    int k = (estiloVez + v) % (TXT_NCAM * TXT_NFONTES), c = k / TXT_NFONTES, e = k % TXT_NFONTES, corpo;
    TTF_Font *f;
    if (!estiloEmUso[c][e] || aquecido[c][e] >= N_COMUNS || (c && escCamSlot[c] <= 0.0f)) continue;
    camada = c;
    corpo = (int)(corpoAtual((TxtEstilo)e) * ESC_T + 0.5f);
    if (estiloEmUso[c][e] == ESTILO_PREVISTO && !fontes[fam][e]) {
      if (previstas >= PREVISTAS_MAX) { aquecido[c][e] = N_COMUNS; continue; }
      fonteDe(fam, (TxtEstilo)e, "a");
      previstas += rwFonte[fam][e] != NULL;
    }
    f = corpo >= 8 && corpo <= ATLAS_MAX_CORPO_PX ? fonteDe(fam, (TxtEstilo)e, "a") : NULL;
    if (!f || f != fontes[fam][e]) { aquecido[c][e] = N_COMUNS; continue; }
    while (aquecido[c][e] < N_COMUNS) {
      int cheio;
      if (atlasPaginas[ATLAS_AQUECE_PAGINAS].tex || atlasNGlifos >= ATLAS_AQUECE_GLIFOS ||
          (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / freq >= ms) {
        estiloVez = k;
        camada = antes;
        atlasEnviar();
        return;
      }
      atlasObterGlifo(f, atlasChave(f, fam, (TxtEstilo)e), COMUNS[aquecido[c][e]++], &cheio);
    }
  }
  camada = antes;
  atlasEnviar();
}

int txt_estilos_usados(char *out, size_t cap) {
  size_t n = 0;
  int e;
  if (cap < TXT_NFONTES / 4 + 16) { if (cap) out[0] = 0; return estilosUsadosRev; }
  n = (size_t)snprintf(out, cap, "%d:", TXT_NFONTES);
  for (e = 0; e < TXT_NFONTES; e += 4) {
    int v = 0, b;
    for (b = 0; b < 4 && e + b < TXT_NFONTES; b++) v |= (estiloEmUso[0][e + b] == ESTILO_USADO) << b;
    out[n++] = "0123456789abcdef"[v];
  }
  out[n] = 0;
  return estilosUsadosRev;
}

void txt_estilos_prever(const char *lista) {
  const char *p = lista ? strchr(lista, ':') : NULL;
  if (!p || atoi(lista) != TXT_NFONTES) return;
  for (int e = 0; e < TXT_NFONTES && p[1 + e / 4]; e++) {
    int ch = p[1 + e / 4], v = ch >= 'a' ? ch - 'a' + 10 : ch - '0';
    if (v >= 0 && v < 16 && (v & (1 << (e & 3))) && !estiloEmUso[0][e])
      estiloEmUso[0][e] = ESTILO_PREVISTO;
  }
}

typedef struct { float inicio, fim, uv0, uv1; } AtlasFaixa;

// Nas bordas da linha, reproduz o CLAMP_TO_EDGE da textura inteira.
// O meio texel de borda tem UV constante no centro do primeiro/ultimo pixel.
static int atlasFaixas(float inicio, float fim, float limite, float uv0, float uv1,
                       float meioTexel, AtlasFaixa faixas[3]) {
  int n = 0;
  if (inicio == 0.0f) {
    uv0 += meioTexel;
    faixas[n++] = (AtlasFaixa){0.0f, 0.5f, uv0, uv0};
    inicio = 0.5f;
  }
  float centroFim = fim, uvCentroFim = uv1;
  if (fim == limite) {
    centroFim -= 0.5f;
    uvCentroFim -= meioTexel;
  }
  if (centroFim > inicio) faixas[n++] = (AtlasFaixa){inicio, centroFim, uv0, uvCentroFim};
  if (fim == limite) faixas[n++] = (AtlasFaixa){centroFim, fim, uvCentroFim, uvCentroFim};
  return n;
}

static GLuint texturaLinha(SDL_Surface *cv) {
  GLuint tex;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, cv->w, cv->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, cv->pixels);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  txt_c3_fallback_linhas++;
  txt_c3_tex_criadas++;
  return tex;
}

static GLuint atlasFallback(int slot) {
  Entrada *entrada = &cache[slot];
  if (!entrada->fallbackTex) {
    int anterior = camada;
    camada = entrada->atlasCamada;
    SDL_Color cor = {255, 255, 255, 255};
    float w;
    SDL_Surface *cv = entrada->atlasTrk
      ? rasterTracking(entrada->atlasEstilo, entrada->atlasTexto, cor, entrada->atlasFamilia, entrada->atlasTrkPx, &w)
      : rasterLinha(entrada->atlasEstilo, entrada->atlasTexto, cor, entrada->atlasFamilia, 0);
    camada = anterior;
    if (!cv) return 0;
    entrada->fallbackTex = texturaLinha(cv);
    SDL_FreeSurface(cv);
  }
  return entrada->fallbackTex;
}

static int atlasDesenhar(int slot, GfxRect r, float cr, float cg, float cb, float alpha) {
  Entrada *e = &cache[slot];
  if (e->nGlifos <= 0 || !e->glifos) return 1;
  if (gfx_texto_lote_falhou()) return 0;
  if (e->atlasLote == atlasLote && atlasNEnvios) {
    // Continua na conta de texto do quadro (msTeto), como quando subia ao montar.
    Uint64 t0 = SDL_GetPerformanceCounter();
    atlasEnviar();
    txt_ms += (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / (double)SDL_GetPerformanceFrequency();
  }
  float sx = r.w / e->atlasLarguraPx, sy = r.h / e->atlasAlturaPx;
  GfxGlifoQuad quads[ATLAS_MAX_LINHA_CPS];
  for (int p = 0; p < ATLAS_MAX_PAGINAS; p++) {
    if (!atlasPaginas[p].tex) continue;
    int nq = 0;
    for (int i = 0; i < e->nGlifos; i++) {
      const AtlasPosGlifo *g = &e->glifos[i];
      if (g->pagina != (unsigned char)p) continue;
      AtlasFaixa xs[3], ys[3];
      int nx = atlasFaixas(g->dx, g->dx + g->w, (float)e->atlasLarguraPx,
                           g->u0, g->u1, 0.5f / ATLAS_W, xs);
      int ny = atlasFaixas(g->dy, g->dy + g->h, (float)e->atlasAlturaPx,
                           g->v0, g->v1, 0.5f / ATLAS_H, ys);
      if (nq + nx * ny > ATLAS_MAX_LINHA_CPS) {
        if (!gfx_texto_lote(atlasPaginas[p].tex, quads, nq, r, cr, cg, cb, alpha)) return 0;
        nq = 0;
      }
      for (int y = 0; y < ny; y++) {
        for (int x = 0; x < nx; x++) {
          quads[nq++] = (GfxGlifoQuad){
            .x = r.x + xs[x].inicio * sx, .y = r.y + ys[y].inicio * sy,
            .w = (xs[x].fim - xs[x].inicio) * sx, .h = (ys[y].fim - ys[y].inicio) * sy,
            .u0 = xs[x].uv0, .v0 = ys[y].uv0, .u1 = xs[x].uv1, .v1 = ys[y].uv1,
          };
        }
      }
    }
    if (nq > 0 && !gfx_texto_lote(atlasPaginas[p].tex, quads, nq, r, cr, cg, cb, alpha))
      return 0;
  }
  return 1;
}
static int larguraLinha(TxtEstilo estilo, const char *s, TxtFamilia familia, int enfase);

// A linha ha mais tempo sem uso, fora as deste quadro. -1 se nao ha.
static int linhaMaisVelha(int soComTex) {
  unsigned long menor = ~0UL;
  int slot = -1;
  for (int i = 0; i < MAX_LINHAS; i++)
    if (cache[i].ocupado && cache[i].quadroUso != quadroTxt && cache[i].uso < menor &&
        (!soComTex || !cache[i].atlasOk)) {
      menor = cache[i].uso;
      slot = i;
    }
  return slot;
}

static LinhaDe linhaDe(TxtEstilo estilo, const char *s, TxtFamilia familia, int enfase, const float *trk) {
  LinhaDe k;
  const unsigned char *p = (const unsigned char *)s;
  memset(&k, 0, sizeof k);
  k.h = 1469598103934665603ull;
  for (; *p; p++) { k.h ^= *p; k.h *= 1099511628211ull; }
  k.n = (unsigned)(p - (const unsigned char *)s);
  k.trk = trk ? (int)(*trk * 100.0f + (*trk < 0 ? -0.5f : 0.5f)) * 2 + 1 : 0;
  k.esc = camada ? (int)(escCam * 100.0f + 0.5f) : 0;
  k.piso = camada ? (unsigned char)pisoCam[camada] : 0;
  k.estilo = (unsigned short)estilo; k.fam = (unsigned char)familia;
  k.enf = (unsigned char)enfase; k.var = (unsigned char)variacaoCjk(); k.cam = (unsigned char)camada;
  return k;
}
static unsigned linhaDeCasa(const LinhaDe *k, unsigned casas) {
  return (unsigned)(k->h ^ (k->h >> 32) ^ k->estilo * 31u ^ k->fam * 131u ^ k->enf * 7u ^ (unsigned)k->trk * 17u) % casas;
}

static TxtLinha linhaTinta(TxtLinha l, int tinta, int r, int g, int b) {
  l.tinta = (unsigned char)tinta;
  l.corR = (unsigned char)r; l.corG = (unsigned char)g; l.corB = (unsigned char)b;
  return l;
}

static float txtBrilho = 1.0f;
void txt_brilho(float k) { txtBrilho = k; }
static void corDaLinha(const TxtLinha *l, float *cr, float *cg, float *cb) {
  if (l->tinta) { *cr *= l->corR / 255.0f; *cg *= l->corG / 255.0f; *cb *= l->corB / 255.0f; }
  if (txtBrilho != 1.0f && fmaxf(*cr, fmaxf(*cg, *cb)) > 0.45f) {
    *cr = fminf(*cr * txtBrilho, 1.0f); *cg = fminf(*cg * txtBrilho, 1.0f); *cb = fminf(*cb * txtBrilho, 1.0f);
  }
}

// A largura de txt_tracking sem montar a linha: a que ele devolve quando a linha fica
// para o proximo quadro, senao o rotulo ancorado por ela pula.
static float larguraTracking(TxtEstilo estilo, const char *s, TxtFamilia familia, float trk) {
  float lx = 0.0f;
  int n = 0;
  for (const unsigned char *p = (const unsigned char *)s; *p && n < 128; n++) {
    char c[8];
    int nb = 1, w = 0;
    TTF_Font *f;
    decodifica(p, &nb);
    memcpy(c, p, (size_t)nb); c[nb] = 0;
    p += nb;
    f = fonteDe(familia, estilo, c);
    if (f) TTF_SizeUTF8(f, c, &w, NULL);
    lx += (float)(int)(w / ESC_T + 0.5f);
    lx += trk;
  }
  return lx > 0.0f ? lx - trk : 0.0f;
}

// `trk` != NULL: a linha de txt_tracking, letra a letra com *trk entre elas,
// numa textura so (a largura volta em *larg).
static TxtLinha linhaCache(TxtEstilo estilo, const char *s, int r, int g, int b,
                           int a, TxtFamilia familia, int enfase,
                           const float *trk, float *larg) {
  TxtLinha vazia = {0};
  char limpo[1024], pre[16] = "";
  if (larg) *larg = 0.0f;
  camadaAtualizar();
  importadasAtualizar();
  if (!familiaImportada(familia) && (familia < TXT_FAMILIA_INTER || familia >= TXT_FAMILIA_N))
    familia = TXT_FAMILIA_INTER;
  if (!s || !*s || estilo < 0 || estilo >= TXT_NFONTES) return vazia;
  const int curta = !addonVerbatim && !familiaImportada(familia);
  LinhaDe cru;
  unsigned casa = 0;
  if (curta) {
    cru = linhaDe(estilo, s, familia, enfase, trk);
    casa = linhaDeCasa(&cru, LC_MEM);
    if (lcMem[casa]) {
      Entrada *e = &cache[lcMem[casa] - 1];
      if (e->ocupado && !memcmp(&e->cru, &cru, sizeof cru)) {
        e->uso = ++relogio;
        e->quadroUso = quadroTxt;
        if (larg) *larg = e->larg;
        return linhaTinta(e->linha, 1, r & 255, g & 255, b & 255);
      }
    }
  }
  if (!fonteDe(familia, estilo, s)) return vazia;

  // ANTES DA CHAVE do cache, para que a linha limpa seja a linha guardada: duas
  // entradas que diferem so por um emoji que ninguem desenha passam a ser a
  // mesma, o que tambem alivia a tabela na tela de fontes.
  // Vale para TODA familia da interface (#186): a limpeza decide por glifo, entao
  // o simbolo que a face sabe desenhar fica; so o que viraria quadrado sai. Ela
  // era so da Inter, e com "LG Display" ou "Droid Sans" o ⚡ dos nomes de fonte
  // de addon aparecia como caixa.
  // Por letra, cada letra e limpa com a fonte dela (rasterTracking).
  if (!trk) {
    TTF_Font *fl = fonteDe(familia, estilo, s), *a1, *a2;
    altDe(familia, estilo, fl, &a1, &a2);
    s = semDecorativoSemGlifo(fl, a1, a2, s, limpo, sizeof limpo);
    if (!*s) return vazia;
  } else snprintf(pre, sizeof pre, "T%d|", (int)(*trk * 100.0f + (*trk < 0 ? -0.5f : 0.5f)));

  // A COR NAO ENTRA NA TEXTURA: a linha e rasterizada em branco e tingida ao
  // desenhar (corR..corB de TxtLinha). Com a cor na chave, o foco que clareia um
  // rotulo rasterizava e subia a mesma linha outra vez no quadro da tecla. Fica de
  // fora quem pode trazer cor propria: bloco de addon (emoji) e fonte importada.
  const int tinta = !addonVerbatim && !familiaImportada(familia);
  const int tr = r & 255, tg = g & 255, tb = b & 255;
  if (tinta) r = g = b = 255;

  // Long release names can share the entire visible cache-key prefix.
  if (addonVerbatim || (!trk && strlen(s) > 200)) {
    unsigned textHash = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) textHash = (textHash ^ *p) * 16777619u;
    snprintf(pre, sizeof pre, "%c%08x|", addonVerbatim ? 'A' : 'L', textHash);
  }
  char chave[288];
  // A VARIANTE CJK entra na chave: o mesmo hanzi tem forma de japones, de chines
  // simplificado e de tradicional (ver Escrita), e trocar o idioma da interface
  // nao pode devolver a textura da lingua anterior.
  if (camada)
    snprintf(chave, sizeof chave, "%sE%dF%d:%d:%d:%d:%d|%02x%02x%02x|%.226s", pre, (int)(escCam * 100.0f + 0.5f), pisoCam[camada],
             (int)familia, (int)estilo, enfase & 3, (int)variacaoCjk(), r & 255, g & 255, b & 255, s);
  else
    snprintf(chave, sizeof chave, "%s%d:%d:%d:%d|%02x%02x%02x|%.232s", pre, (int)familia,
             (int)estilo, enfase & 3, (int)variacaoCjk(), r & 255, g & 255, b & 255, s);

  // Hash da chave para evitar o strcmp em quase todas as entradas: a busca
  // roda para CADA linha de CADA quadro, e comparar 288 bytes centenas de
  // vezes por quadro custa mais que o desenho.
  unsigned long h = 2166136261UL;
  { const char *p = chave;
    for (; *p; p++) { h ^= (unsigned char)*p; h *= 16777619UL; } }

  // Sondagem a partir de h % MAX_LINHAS, e nao varredura das 256 entradas.
  // Esta busca roda para CADA linha de CADA quadro; a varredura completa
  // custava em media 128 comparacoes por acerto. Sondando do ponto do hash o
  // acerto sai nas primeiras casas, e a busca PARA no primeiro slot vazio:
  // quem foi inserido por esta mesma regra nunca esta depois de um buraco.
  //
  // O despejo LRU pode abrir um buraco no meio de uma corrente antiga; o
  // efeito e no maximo uma rerasterizacao daquela linha (que entra de novo
  // mais perto do hash), nunca resultado errado — a chave e conferida por
  // strcmp de qualquer forma.
  int livre = -1;
  for (int k = 0; k < MAX_LINHAS; k++) {
    int i = (int)((h + (unsigned long)k) % MAX_LINHAS);
    if (!cache[i].ocupado) { livre = i; break; }
    if (cache[i].hash == h && strcmp(cache[i].chave, chave) == 0) {
      cache[i].uso = ++relogio;
      cache[i].quadroUso = quadroTxt;
      if (larg) *larg = cache[i].larg;
      if (curta) {
        lcMem[casa] = i + 1;
        cache[i].cru = cru;
      }
      return linhaTinta(cache[i].linha, tinta, tr, tg, tb);
    }
  }

  // Orcamento estourado: devolve vazio e tenta de novo no proximo quadro. A
  // linha aparece com um quadro de atraso em vez de travar o atual.
  if (rastNesteQuadro >= TXT_POR_QUADRO &&
      (rastNesteQuadro >= TXT_MAX_QUADRO || txt_ms - msIniQuadro >= msTeto)) {
    txt_pendentes++;
    recusouNoQuadro = 1;
    // A medida ja vale: o leiaute nao pula quando a textura chega.
    if (!trk) {
      int hp = 0;
      vazia.w = larguraLinha(estilo, s, familia, enfase);
      if (vazia.w > 0 && TTF_SizeUTF8(fonteDe(familia, estilo, s), " ", NULL, &hp) == 0)
        vazia.h = (int)(hp / ESC_T + 0.5f);
      if (vazia.h <= 0) vazia.w = 0;
    } else if (larg) *larg = larguraTracking(estilo, s, familia, *trk);
    return vazia;
  }
  rastNesteQuadro++;
  // Tabela cheia: so agora vale a varredura completa atras do LRU. Isso
  // acontece no maximo TXT_POR_QUADRO vezes por quadro, nao por linha.
  int slot = livre < 0 ? linhaMaisVelha(0) : livre;
  if (slot < 0) { txt_pendentes++; return vazia; }
  if (cache[slot].ocupado) {
    txt_despejos++;
    liberarEntrada(&cache[slot]);
  }

  if (familia == fonteInterface && estiloEmUso[camada][estilo] != ESTILO_USADO) {
    estiloEmUso[camada][estilo] = ESTILO_USADO;
    if (!camada) estilosUsadosRev++;
  }
  Uint64 t0 = SDL_GetPerformanceCounter();
  float w = 0.0f;
  if (!enfase && !addonVerbatim && !atlasResetPendente && c3_opt_ativo() && !gfx_texto_lote_falhou() &&
      (trk ? atlasMontarTracking(slot, estilo, s, familia, *trk, &w) : atlasMontarLinha(slot, estilo, s, familia))) {
    cache[slot].ocupado = 1;
    cache[slot].hash = h;
    strncpy(cache[slot].chave, chave, sizeof cache[slot].chave - 1);
    cache[slot].chave[sizeof cache[slot].chave - 1] = 0;
    cache[slot].larg = trk ? w : (float)cache[slot].linha.w;
    txt_rasterizadas++;
    txt_ms += (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / (double)SDL_GetPerformanceFrequency();
    cache[slot].uso = ++relogio;
    cache[slot].quadroUso = quadroTxt;
    if (larg) *larg = cache[slot].larg;
    return linhaTinta(cache[slot].linha, tinta, tr, tg, tb);
  }

  SDL_Color cor = { (Uint8)r, (Uint8)g, (Uint8)b, (Uint8)a };
  SDL_Surface *cv = trk ? rasterTracking(estilo, s, cor, familia, *trk, &w)
                        : rasterLinha(estilo, s, cor, familia, enfase);
  // O slot ja perdeu a textura: sem linha nova ele sai da tabela.
  if (!cv) { cache[slot].ocupado = 0; return vazia; }

  if (linhasComTex >= MAX_LINHAS_TEX) {
    int velha = linhaMaisVelha(1);
    if (velha >= 0) { txt_despejos++; liberarEntrada(&cache[velha]); }
  }
  linhasComTex++;
  cache[slot].ocupado = 1;
  cache[slot].hash = h;
  strncpy(cache[slot].chave, chave, sizeof cache[slot].chave - 1);
  cache[slot].chave[sizeof cache[slot].chave - 1] = 0;
  // Medida em unidades de LAYOUT, nao em pixeis do buffer.
  cache[slot].linha.tex = texturaLinha(cv);
  cache[slot].linha.w = (int)(cv->w / ESC_T + 0.5f);
  cache[slot].linha.h = (int)(cv->h / ESC_T + 0.5f);
  // Tamanho da textura: o quad e desenhado no pixel exato do glifo (naGrade), e
  // nao em w*s arredondado.
  cache[slot].linha.pw = cv->w;
  cache[slot].linha.ph = cv->h;
  cache[slot].larg = w;
  if (larg) *larg = w;
  txt_rasterizadas++;
  txt_ms += (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / (double)SDL_GetPerformanceFrequency();
  cache[slot].uso = ++relogio;
  cache[slot].quadroUso = quadroTxt;
  SDL_FreeSurface(cv);
  return linhaTinta(cache[slot].linha, tinta, tr, tg, tb);
}

static TxtLinha linhaFamilia(TxtEstilo estilo, const char *s, int r, int g,
                             int b, int a, TxtFamilia familia, int enfase) {
  return linhaCache(estilo, s, r, g, b, a, familia, enfase, NULL, NULL);
}

// ITALICO INCLINADO POR NOS, NAO PELO SDL_ttf (LG). The LG build links the
// firmware's SDL_ttf (2.0.14 on the C2, log 29/11/2026). Its TTF_STYLE_ITALIC
// shears the outline but places the bitmap at the UPRIGHT glyph's left edge
// (horiBearingX), not at the sheared one's (bitmap_left), so some letters
// land far apart and some spaces vanish: "int ricat ely made",
// "programVisionQuest" (photos, 28/11/2026). 2.0.15 does the same. SDL_ttf
// commit 31589bd (31/01/2019, "Lsb/Rsb positioning") places by bitmap_left;
// first released in 2.0.18 (there is no 2.0.16 or 2.0.17).
// Here the line is drawn upright, where the spacing is right, and the
// finished picture is sheared by the same 12 degrees (0.207) SDL_ttf uses,
// about the bottom row. The Outline ring (sombraSuave) is built afterwards
// from this picture, so it follows the slant. Only when the linked SDL_ttf
// is older than 2.0.18 (italicoProprio, set in txt_iniciar); a fixed one, as
// bundled in the .tpk and .apk, keeps TTF_STYLE_ITALIC.
#define TXT_INCLINA 0.207f

// Columns the shear adds to a picture `h` rows tall (+1 for the column the
// subpixel spread can reach).
static int inclinaExtra(int h) {
  return h > 1 ? (int)ceilf(TXT_INCLINA * (float)(h - 1)) + 1 : 0;
}

// A face that is italic already (an imported Italic/Oblique/Slanted file).
// SDL_ttf does not shear those either; shearing again would slant it twice.
static int faceInclinada(TTF_Font *f) {
  const char *st = f ? TTF_FontFaceStyleName(f) : NULL;
  return st && (SDL_strstr(st, "Italic") || SDL_strstr(st, "Oblique") ||
                SDL_strstr(st, "Slant"));
}

// Shears `src` (ABGR8888, one colour, straight alpha) to the right, the top
// row the most. Each row moves by a fractional amount, split between two
// columns, so the slant has no stair steps. Takes ownership of `src`.
static SDL_Surface *inclinar(SDL_Surface *src, SDL_Color cor) {
  int extra = inclinaExtra(src->h), x, y;
  SDL_Surface *out;
  if (extra <= 0) return src;
  out = nv_superficie(0, src->w + extra, src->h, 32, SDL_PIXELFORMAT_ABGR8888);
  if (!out) return src;
  SDL_FillRect(out, NULL, (Uint32)cor.r | (Uint32)cor.g << 8 | (Uint32)cor.b << 16);
  for (y = 0; y < src->h; y++) {
    float d = TXT_INCLINA * (float)(src->h - 1 - y);
    int i = (int)d, wf = (int)((d - (float)i) * 256.0f + 0.5f);
    const Uint32 *o = (const Uint32 *)((const Uint8 *)src->pixels + y * src->pitch);
    Uint32 *dd = (Uint32 *)((Uint8 *)out->pixels + y * out->pitch);
    if (wf >= 256) { i++; wf = 0; }
    for (x = 0; x < src->w; x++) {
      Uint32 sa = o[x] >> 24, a0, a1;
      if (!sa) continue;
      a0 = (dd[x + i] >> 24) + ((sa * (Uint32)(256 - wf)) >> 8);
      dd[x + i] = (dd[x + i] & ((1u << 24) - 1u)) | (a0 > 255 ? 255u : a0) << 24;
      if (wf) {
        a1 = (dd[x + i + 1] >> 24) + ((sa * (Uint32)wf) >> 8);
        dd[x + i + 1] = (dd[x + i + 1] & ((1u << 24) - 1u)) | (a1 > 255 ? 255u : a1) << 24;
      }
    }
  }
  SDL_FreeSurface(src);
  return out;
}

#ifdef NV_TXT_ITALICO_TEST
void txt_teste_italico_proprio(int ligado) { italicoProprio = ligado; }
#endif

// A superficie de uma linha ja limpa, no formato da textura.
static SDL_Surface *rasterLinha(TxtEstilo estilo, const char *s, SDL_Color cor,
                                TxtFamilia familia, int enfase) {
  if (addonVerbatim) {
    SDL_Surface *sf = addonSurface(estilo, s, cor, familia, 1, NULL, NULL);
    SDL_Surface *cv = sf ? SDL_ConvertSurfaceFormat(sf, SDL_PIXELFORMAT_ABGR8888, 0) : NULL;
    SDL_FreeSurface(sf); return cv;
  }
  TTF_Font *fonte = fonteLegendaDe(estilo, s, familia), *alt1, *alt2;
  const int inclina = italicoProprio && (enfase & TXT_ENF_ITALICO) && !faceInclinada(fonte);
  if (inclina) enfase &= ~TXT_ENF_ITALICO;
  if (!fonte) return NULL;
  altDe(familia, estilo, fonte, &alt1, &alt2);
  char vis[1600];
  const char *v = visualDe(fonte, s, vis, sizeof vis);
#ifdef NV_ARABE_BLOCO_TEST
  { extern void arabe_teste_visual(const char *visual); arabe_teste_visual(v); }
#endif
  // SOMA ao estilo que a fonte ja tem, e RESTAURA depois. As familias de
  // reserva nascem com TTF_STYLE_BOLD ligado (ver txt_iniciar); zerar aqui
  // tiraria delas o peso que o app inteiro conta com.
  int estiloAnt, novo = 0;
  arabeCorpo = (int)(corpoAtual(estilo) * ESC_T + 0.5f);
  if (bidi_tem_arabe(v) && !txtTemLatim(v)) {   // #335, #205: Naskh Bold em todo peso
    TTF_Font *bf = arabeBoldFace(fonte);
    if (bf) { fonte = bf; enfase &= ~TXT_ENF_NEGRITO; }
    // Keep synthetic bold when the bundled Bold face is unavailable.
  }
  if (enfase) fonte = fonteComEnfase(familia, estilo, fonte, enfase, &novo);
  estiloAnt = TTF_GetFontStyle(fonte);
  if (enfase && novo != estiloAnt) TTF_SetFontStyle(fonte, novo);
  SDL_Surface *sf = renderCorridas(fonte, alt1, alt2, v, cor, enfaseTtf(enfase));
  if (enfase && novo != estiloAnt) TTF_SetFontStyle(fonte, estiloAnt);
  if (!sf) return NULL;
  SDL_Surface *cv = SDL_ConvertSurfaceFormat(sf, SDL_PIXELFORMAT_ABGR8888, 0);
  SDL_FreeSurface(sf);
  if (cv && inclina) cv = inclinar(cv, cor);
  return cv;
}


// TRACKING NUMA TEXTURA SO. txt_tracking desenhava uma linha por LETRA: um
// kicker de 12 letras eram 12 buscas no cache e 12 desenhos, todo quadro. Nos
// Ajustes isso era 45% dos desenhos (tests/ajustes_perf.sh). Aqui as letras
// sao rasterizadas como antes, uma a uma e limpas pela fonte de cada uma, e
// coladas no lugar em que eram desenhadas: x da letra = soma das larguras de
// layout + trk. A largura devolvida e a mesma conta de antes.
static SDL_Surface *rasterTracking(TxtEstilo estilo, const char *s, SDL_Color cor,
                                   TxtFamilia familia, float trk, float *larg) {
  SDL_Surface *sf[128], *out;
  int px[128], n = 0, i, w = 0, h = 0;
  float lx = 0.0f;
  const unsigned char *p = (const unsigned char *)s;
  while (*p && n < 128) {
    char c[5], limpo[32];
    int k = 0, nb = (*p & 0xF8) == 0xF0 ? 4 : (*p & 0xF0) == 0xE0 ? 3 : (*p & 0xE0) == 0xC0 ? 2 : 1;
    const char *cs = c;
    TTF_Font *fl, *a1, *a2;
    SDL_Surface *g = NULL;
    while (k < nb && p[k]) { c[k] = (char)p[k]; k++; }
    c[k] = 0; p += k ? k : 1;
    if ((fl = fonteDe(familia, estilo, c))) {
      altDe(familia, estilo, fl, &a1, &a2);
      cs = semDecorativoSemGlifo(fl, a1, a2, c, limpo, sizeof limpo);
      if (*cs) g = rasterLinha(estilo, cs, cor, familia, 0);
    }
    if (g) {
      sf[n] = g; px[n] = (int)(lx * ESC_T + 0.5f);
      if (px[n] + g->w > w) w = px[n] + g->w;
      if (g->h > h) h = g->h;
      n++;
      lx += (float)(int)(g->w / ESC_T + 0.5f);
    }
    lx += trk;
  }
  *larg = lx > 0.0f ? lx - trk : 0.0f;
  out = w > 0 && h > 0 ? nv_superficie(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888) : NULL;
  if (out) SDL_FillRect(out, NULL, (Uint32)cor.r | (Uint32)cor.g << 8 | (Uint32)cor.b << 16);
  for (i = 0; i < n; i++) {
    int x, y;
    // "Over" no alfa: as letras eram quads com mistura, e a caixa de uma pode
    // invadir a vizinha com o espacamento pequeno.
    for (y = 0; out && y < sf[i]->h; y++) {
      Uint32 *d = (Uint32 *)((Uint8 *)out->pixels + y * out->pitch) + px[i];
      const Uint32 *o = (const Uint32 *)((const Uint8 *)sf[i]->pixels + y * sf[i]->pitch);
      for (x = 0; x < sf[i]->w; x++) {
        Uint32 sa = o[x] >> 24, da = d[x] >> 24;
        if (!sa) continue;
        d[x] = (o[x] & 0xFFFFFFu) | (sa + da * (255 - sa) / 255) << 24;
      }
    }
    SDL_FreeSurface(sf[i]);
  }
  return out;
}

// LARGURA SEM RASTERIZAR. A quebra de linha (txt_bloco) e o corte com
// reticencias (txt_linha_corta) mediam cada tentativa com txt_linha, e txt_linha
// RASTERIZA E GUARDA a linha: uma sinopse de 60 palavras rasterizava ~60
// prefixos ("A", "A vida", "A vida de"...) so para descobrir onde quebrar, e
// cada um custa ~2,4 ms na C9 (medido para uma linha). Alem de caro, enchia o
// cache com linhas que ninguem desenha. Pior: estourado o orcamento do quadro
// a medida voltava 0, o texto "cabia" em uma linha so e a quebra saia errada
// ate o quadro em que tudo cabia — as palavras entravam aos poucos, que e o
// defeito do #172. Aqui e so TTF_SizeUTF8: sem textura, sem orcamento.
//
// Devolve 0 onde linhaFamilia devolveria vazia (fonte ausente, string vazia).
// HIPOTESE nao medida na TV: TTF_SizeUTF8 e a rotina que o TTF_RenderUTF8_Blended
// usa para dimensionar a superficie, entao as larguras coincidem;
// tests/text_largura.sh confere isso no Mac.
static int larguraLinhaMedir(TxtEstilo estilo, const char *s, TxtFamilia familia,
                             int enfase);
static int larguraLinha(TxtEstilo estilo, const char *s, TxtFamilia familia,
                        int enfase) {
  unsigned long long h = 1469598103934665603ull ^ (unsigned)addonVerbatim;
  unsigned n = 0, slot;
  unsigned char var;
  int w;
  camadaAtualizar();
  importadasAtualizar();
  if (!familiaImportada(familia) && (familia < TXT_FAMILIA_INTER || familia >= TXT_FAMILIA_N))
    familia = TXT_FAMILIA_INTER;
  if (!s || !*s || estilo < 0 || estilo >= TXT_NFONTES) return 0;
  { const unsigned char *p = (const unsigned char *)s;
    for (; *p; p++, n++) { h ^= *p; h *= 1099511628211ull; } }
  // QUATRO CASAS POR CHAVE, a menos usada sai. Era mapeamento direto: duas
  // linhas vivas na MESMA casa se expulsavam a cada quadro e as duas iam ao
  // HarfBuzz de novo, para sempre. MEDIDO no Mac (06/10/2026): na home, a
  // sinopse do destaque ("A science teacher wakes" e a frase inteira, casa
  // 3379) — milhares de medidas a cada 2 s; nos Ajustes, 26% do desenho em
  // larguraLinha -> TTF_SizeUTF8, sem nenhuma limpeza da tabela no meio.
  { unsigned base = (unsigned)(h % (LG_MEM / LG_VIAS)) * LG_VIAS, k, velha = base;
    var = (unsigned char)variacaoCjk();
    for (k = base; k < base + LG_VIAS; k++) {
      if (lgMem[k].ok && lgMem[k].h == h && lgMem[k].n == n &&
          lgMem[k].fam == familia && lgMem[k].estilo == estilo &&
          lgMem[k].enf == (unsigned char)enfase && lgMem[k].var == var &&
          lgMem[k].cam == (unsigned char)camada) {
        lgMem[k].uso = ++lgRelogio;
        return lgMem[k].w;
      }
      if (!lgMem[k].ok) { if (lgMem[velha].ok) velha = k; }
      else if (lgMem[velha].ok && lgMem[k].uso < lgMem[velha].uso) velha = k;
    }
    slot = velha; }
  w = larguraLinhaMedir(estilo, s, familia, enfase);
  lgMem[slot].h = h; lgMem[slot].n = n; lgMem[slot].fam = (unsigned char)familia;
  lgMem[slot].estilo = (unsigned short)estilo; lgMem[slot].enf = (unsigned char)enfase;
  lgMem[slot].var = var; lgMem[slot].w = w; lgMem[slot].ok = 1;
  lgMem[slot].uso = ++lgRelogio;
  lgMem[slot].cam = (unsigned char)camada;
  return w;
}

static int larguraLinhaMedirEx(TxtEstilo estilo, const char *s, TxtFamilia familia,
                               int enfase, int jaVisual) {
  if (addonVerbatim) {
    int w = 0;
    addonSurface(estilo, s, (SDL_Color){255,255,255,255}, familia, 0, &w, NULL);
    return (int)(w / ESC_T + .5f);
  }
  char limpo[1024], vis[1600];
  TTF_Font *fl = fonteDe(familia, estilo, s), *a1, *a2;
  if (!fl) return 0;
  {
    altDe(familia, estilo, fl, &a1, &a2);
    s = semDecorativoSemGlifo(fl, a1, a2, s, limpo, sizeof limpo);
    if (!*s) return 0;
  }
  TTF_Font *fonte = fonteLegendaDe(estilo, s, familia);
  if (!fonte) return 0;
  // As rasterLinha: upright + shear, same face test.
  const int inclina = italicoProprio && (enfase & TXT_ENF_ITALICO) && !faceInclinada(fonte);
  if (inclina) enfase &= ~TXT_ENF_ITALICO;
  altDe(familia, estilo, fonte, &a1, &a2);
  const char *v = jaVisual ? s : visualDe(fonte, s, vis, sizeof vis);
  int estiloAnt, novo = 0;
  arabeCorpo = (int)(corpoAtual(estilo) * ESC_T + 0.5f);
  if (bidi_tem_arabe(v) && !txtTemLatim(v)) {   // #335, #205: Naskh Bold em todo peso
    TTF_Font *bf = arabeBoldFace(fonte);
    if (bf) { fonte = bf; enfase &= ~TXT_ENF_NEGRITO; }
    // Keep synthetic bold when the bundled Bold face is unavailable.
  }
  if (enfase) fonte = fonteComEnfase(familia, estilo, fonte, enfase, &novo);
  estiloAnt = TTF_GetFontStyle(fonte);
  if (enfase && novo != estiloAnt) TTF_SetFontStyle(fonte, novo);
  int w = 0, h = 0;
  int ok = medirCorridas(fonte, a1, a2, v, enfaseTtf(enfase), &w, &h);
  // The shear grows with the rendered picture's real height (see medirCorridas).
  if (inclina) w += inclinaExtra(h);
  if (enfase && novo != estiloAnt) TTF_SetFontStyle(fonte, estiloAnt);
  if (ok != 0) return 0;
  return (int)(w / ESC_T + 0.5f);
}

static int larguraLinhaMedir(TxtEstilo estilo, const char *s, TxtFamilia familia,
                             int enfase) {
  return larguraLinhaMedirEx(estilo, s, familia, enfase, 0);
}

// Medida de uma string JA em ordem visual, sem passar pelo bidi de novo.
// Existe para posicionar cursor em campo RTL; o caminho normal continua medindo texto logico.
int txt_largura_visual_bruta(TxtEstilo estilo, const char *s) {
  camadaAtualizar();
  importadasAtualizar();
  return larguraLinhaMedirEx(estilo, s, fonteInterface, 0, 1);
}

typedef struct { size_t start, len; float y, w, h; } AddonLine;
typedef struct {
  char *text;
  AddonLine *line;
  int count, style, family, layer, variant, maxLines;
  unsigned revision, use;
  float width, height;
} AddonLayout;
// Only measured blocks live here; color and animation never invalidate layout.
#define ADDON_LAYOUT_MAX 128
static AddonLayout addonLayouts[ADDON_LAYOUT_MAX];
static unsigned addonLayoutClock;
static void addonLayoutFechar(void) {
  for (int i=0;i<ADDON_LAYOUT_MAX;i++) {
    free(addonLayouts[i].text); free(addonLayouts[i].line);
  }
  memset(addonLayouts,0,sizeof addonLayouts);
}
static AddonLayout *addonLayout(TxtEstilo style, const char *text, float width, int maxLines) {
  camadaAtualizar(); importadasAtualizar();
  int slot=0, variant=variacaoCjk();
  for (int i=0;i<ADDON_LAYOUT_MAX;i++) {
    AddonLayout *l=&addonLayouts[i];
    if (l->text && l->style==style && l->family==fonteInterface &&
        l->layer==camada && l->variant==variant && l->revision==addonLayoutRevisao &&
        l->width==width && l->maxLines==maxLines && !strcmp(l->text,text)) {
      l->use=++addonLayoutClock; return l;
    }
    if (l->use<addonLayouts[slot].use) slot=i;
  }
  AddonLayout *layout=&addonLayouts[slot];
  free(layout->text); free(layout->line); memset(layout,0,sizeof *layout);
  layout->text=strdup(text);
  if (!layout->text) return NULL;
  layout->style=style; layout->family=fonteInterface; layout->layer=camada;
  layout->variant=variant; layout->width=width; layout->maxLines=maxLines;
  const char *s=layout->text;
  float used=0;
  addonVerbatim++;
  const char *end = s + strlen(s);
  while (end > s && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n')) end--;
  while (s < end && (!maxLines || layout->count < maxLines)) {
    const char *hard = memchr(s, '\n', (size_t)(end - s));
    const char *stop = hard ? hard : end;
    do {
      char line[2048]; size_t len = 0, word = 0;
      const char *p = s;
      while (p < stop) {
        int nb = addonClusterBytes(p);
        if (len + nb >= sizeof line) break;
        memcpy(line + len, p, (size_t)nb); line[len + nb] = 0;
        int w = larguraLinha(style, line, fonteInterface, 0);
        if (w > width && len) { line[len] = 0; break; }
        if (*p == ' ' || *p == '\t') word = len + nb;
        len += nb; p += nb;
      }
      if (p < stop && word && word < len) { len = word; p = s + len; }
      line[len] = 0;
      int w, h;
      addonSurface(style, line[0] ? line : " ", (SDL_Color){255,255,255,255}, fonteInterface, 0, &w, &h);
      float height = h / ESC_T;
      float leading = height > 28 ? height + 2 : 28;
      AddonLine *next=realloc(layout->line,(layout->count+1)*sizeof *next);
      if (!next) { addonVerbatim--; free(layout->text); free(layout->line); memset(layout,0,sizeof *layout); return NULL; }
      layout->line=next;
      next[layout->count++]=(AddonLine){(size_t)(s-layout->text),len,used,w/ESC_T,height};
      used += leading;
      s = p;
    } while (s < stop && (!maxLines || layout->count < maxLines));
    s = hard ? hard + 1 : end;
  }
  addonVerbatim--;
  layout->height=used; layout->revision=addonLayoutRevisao;
  layout->use=++addonLayoutClock;
  return layout;
}

float txt_addon_altura(TxtEstilo style, const char *s, float width, int maxLines) {
  if (!s || !*s || width<=0) return 0;
  AddonLayout *l=addonLayout(style,s,width,0);
  if (!l) return 0;
  if (maxLines>0 && maxLines<l->count) return l->line[maxLines].y;
  return l->height;
}

// Drawing reuses the measured line boundaries and tallest fallback glyph.
static float addonBloco(TxtEstilo style, const char *s, float x, float y, float width,
                         int gray, float alpha, int *lines, int maxLines,
                         float clipTop, float clipBottom) {
  if (lines) *lines=0;
  if (!s || !*s || width<=0) return 0;
  AddonLayout *layout=addonLayout(style,s,width,maxLines);
  if (!layout) return 0;
  addonVerbatim++;
  for (int i=0;i<layout->count;i++) {
    AddonLine *l=&layout->line[i];
    float ly=y+l->y;
    if (ly>clipBottom+4.0f) break;            // l->y is monotonic
    if (ly+l->h<clipTop-4.0f) continue;       // fully above the clip
    char line[2048]; memcpy(line,layout->text+l->start,l->len); line[l->len]=0;
#ifdef NV_ADDON_LAYOUT_TEST
    extern void fonte_addon_line(const char *text, float y, float w, float h, float limit);
    fonte_addon_line(line,y+l->y,l->w,l->h,width);
#endif
    if (alpha>0 && line[0]) {
#ifdef NV_ADDON_LAYOUT_TEST
      extern void fonte_addon_visible(const char *text, float y, float h);
      fonte_addon_visible(line,y+l->y,l->h);
#endif
      txt_desenhar_alpha(txt_linha_bruta(style,line,gray,gray,gray,255),x,y+l->y,alpha);
    }
  }
  addonVerbatim--;
  if (lines) *lines=layout->count;
  return layout->height;
}

float txt_addon_bloco(TxtEstilo style, const char *s, float x, float y, float width,
                       int gray, float alpha, int *lines,
                       float clipTop, float clipBottom) {
  return addonBloco(style,s,x,y,width,gray,alpha,lines,0,clipTop,clipBottom);
}

float txt_addon_previa(TxtEstilo style, const char *s, float x, float y, float width,
                        int gray, float alpha, float clipTop, float clipBottom) {
  if (!s) return 0;
  /* Bound cache copies and scans before layout; never split a UTF-8 code point. */
  char preview[1024];
  size_t n = 0;
  while (s[n]) {
    int bytes = addonClusterBytes(s + n);
    if (n + bytes >= sizeof preview) break;
    n += bytes;
  }
  memcpy(preview,s,n); preview[n]=0;
  return addonBloco(style,preview,x,y,width,gray,alpha,NULL,3,clipTop,clipBottom);
}

#ifdef NV_ADDON_LAYOUT_TEST
int txt_addon_test_surface(TxtEstilo style, const char *s, int *width, int *height) {
  camadaAtualizar(); addonVerbatim++;
  SDL_Surface *surface = addonSurface(style,s,(SDL_Color){255,255,255,255},fonteInterface,1,width,height);
  int color = 0;
  if (surface) {
    for (int y = 0; y < surface->h; y++) for (int x = 0; x < surface->w; x++) {
      Uint8 r,g,b,a;
      Uint32 pixel = ((Uint32 *)((char *)surface->pixels + y * surface->pitch))[x];
      SDL_GetRGBA(pixel,surface->format,&r,&g,&b,&a);
      if (a && (r != g || g != b)) color++;
    }
  }
  SDL_FreeSurface(surface); addonVerbatim--;
  return color;
}
#endif
int txt_addon_emoji(const char *s, int *bytes) {
  int id = addonEmoji(s, bytes);
  return id >= 0;
}

int txt_largura_familia(TxtEstilo estilo, const char *s, TxtFamilia familia) {
  // Consultas de layout antes de txt_iniciar nao devem marcar fontes como
  // ausentes para sempre nem guardar uma largura zero no cache.
  if (!TTF_WasInit()) return 0;
  return larguraLinha(estilo, s, familia, 0);
}
int txt_largura(TxtEstilo estilo, const char *s) {
  return txt_largura_familia(estilo, i18n(s), fonteInterface);
}

TxtLinha txt_linha(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  return linhaFamilia(estilo, i18n(s), r, g, b, a, fonteInterface, 0);
}

TxtLinha txt_linha_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  return linhaFamilia(estilo, s, r, g, b, a, fonteInterface, 0);
}

TxtLinha txt_linha_familia(TxtEstilo estilo, const char *s, int r, int g,
                           int b, int a, TxtFamilia familia) {
  return linhaFamilia(estilo, i18n(s), r, g, b, a, familia, 0);
}

void txt_desenhar(TxtLinha l, float x, float y) { txt_desenhar_alpha(l, x, y, 1.0f); }

// ENCAIXE NO PIXEL DA TELA.
//
// A textura do glifo tem exatamente a resolucao em que vai ser desenhada, mas
// o CANTO caia em coordenada fracionaria o tempo todo: centralizacao
// (`(r.h - l.h) * 0.5f`), pilhas ancoradas na base, molas de rolagem. Com o
// canto em 478.4 o GL_LINEAR amostra ENTRE dois texels e cada letra sai
// espalhada por duas colunas de pixel — o texto inteiro fica meio pixel fora
// de foco, em toda a tela, o tempo todo.
//
// Era isso que restava do "borrao" depois de o 4K se provar impossivel: nao
// falta resolucao, falta o texto cair em cima do pixel. O web nao tem esse
// problema porque o navegador ja posiciona glifo na grade do dispositivo.
//
// O arredondamento e feito na grade do DRAWABLE e nao na de layout: no Mac
// retina meio pixel de layout e um pixel de tela inteiro, e arredondar na
// grade errada jogaria o texto fora do lugar em vez de assenta-lo.
//
// So o TEXTO encaixa. Encaixar cartao e arte transformaria as molas em degraus
// visiveis; o glifo nao sofre disso porque a letra em si nao se deforma, ela
// so anda de um pixel para o outro.
static float encaixa(float v) {
  float e = ESC_T;
  return (float)((int)(v * e + (v < 0.0f ? -0.5f : 0.5f))) / e;
}

// Onde a linha cai quando desenhada no tamanho dela. Fora de 1080p a escala nao e
// inteira e difere nos dois eixos (1366x768): origem E tamanho vao a grade fisica,
// senao o GL_LINEAR reamostra o glifo. O tamanho nao depende da posicao: andando,
// a linha so salta de pixel em pixel, sem mudar de forma.
static GfxRect naGrade(TxtLinha l, float x, float y) {
  GfxRect r = {encaixa(x), encaixa(y), (float)l.w, (float)l.h};
  float ex, ey;
  if (camada && l.pw > 0) { r.w = (float)l.pw / ESC_T; r.h = (float)l.ph / ESC_T; }
  else if (!camada && l.pw > 0 && gfx_texto_grade(&ex, &ey) && fabsf(ex - ESC_T) < 0.0001f) {
    const float v = y * ey;
    r.y = (float)(int)(v + (v < 0.0f ? -0.5f : 0.5f)) / ey;
    r.w = (float)l.pw / ex; r.h = (float)l.ph / ey;
  }
  return r;
}

float txt_base_desenhada(TxtLinha l, float y) {
  camadaAtualizar();
  GfxRect r = naGrade(l, 0.0f, y);
  return r.y + r.h;
}

void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) {
  txt_desenhar_tom(l, x, y, 1, 1, 1, alpha);
}

// Compose the approved snapped overdraw in one submission of the cached line.
void txt_desenhar_peso(TxtLinha l, float x, float y, float alpha, float peso) {
  float cr = 1.0f, cg = 1.0f, cb = 1.0f;
  if (!l.tex || alpha <= 0.0f) return;
  corDaLinha(&l, &cr, &cg, &cb);
  camadaAtualizar();
  GfxRect r = naGrade(l, x, y);
  float x0 = r.x;
  float d1 = peso > .05f ? encaixa(x + peso * .5f) - x0 : -1;
  float d2 = peso > .9f ? encaixa(x + peso) - x0 : -1;
  if (texEhAtlas(l.tex)) {
    int slot = slotDeAtlasTex(l.tex);
    if (slot < 0) return;
    float deslocamentos[] = {0, d1, d2};
    GfxRect parte = r;
    for (size_t indice = 0; indice < SDL_arraysize(deslocamentos); indice++) {
      if (deslocamentos[indice] < 0) continue;
      parte.x = x0 + deslocamentos[indice];
      if (!atlasDesenhar(slot, parte, cr, cg, cb, alpha)) {
        l.tex = atlasFallback(slot);
        break;
      }
    }
    if (!l.tex || texEhAtlas(l.tex)) return;
  }
  float width = r.w;
  r.w += d2 >= 0 ? d2 : (d1 >= 0 ? d1 : 0);
  gfx_rect(r, l.tex, GFX_TEXTO, 0, -width / r.w,
           d1 >= 0 ? d1 / width : -1, d2 >= 0 ? d2 / width : -1,
           cr, cg, cb, alpha);
}

// CONTORNO COMPOSTO, nao empilhado. As 8 estampas da borda se cobrem nas
// bordas retas do glifo (uma coluna de 2 px e vista por 3 delas, um canto
// por todas): estampar cada uma com o `alpha` do usuario compoe a cobertura
// sobreposta N vezes — com a legenda a 25% o miolo do anel sai a ~58% e o
// canto a ~90%, muito mais escuro que o pedido, em qualquer fade. Por isso
// o contorno e composto OPACO num alvo proprio (um GfxMini 1:1 em pixel de
// tela) e so entao desenhado UMA vez com `alpha`: a cobertura final e a de
// um unico desenho. Sem FBO (alvo indisponivel) volta ao empilhado de antes.
void txt_desenhar_borda(TxtLinha b, float x, float y, int borda, float alpha) {
  static const int dir[8][2] = { {-1,-1}, {0,-1}, {1,-1}, {-1,0}, {1,0}, {-1,1}, {0,1}, {1,1} };
  int i;
  if (borda == 2) { txt_desenhar_alpha(b, x + 4.f, y + 4.f, .82f * alpha); return; }
  if (!b.tex || alpha <= 0.0f) return;
  const float m = 4.f;  // margem para a estampa de +-2 e o canto AA
  float esc = gfx_px_por_unidade();
  int mw = (int)((b.w + 2.f * m) * esc + 0.5f), mh = (int)((b.h + 2.f * m) * esc + 0.5f);
  // Minis nao aninham. No GfxGrupo da legenda, desenhamos direto com alpha 1
  // e o dono do alvo aplica a opacidade ao fechar o bloco inteiro.
  if (gfx_mini_ativo() || esc <= 0.0f || mw < 4 || mh < 4 || !gfx_mini_alvo(&bordaMini, mw, mh)) {
    for (i = 0; i < 8; i++) txt_desenhar_alpha(b, x + dir[i][0] * 2.f, y + dir[i][1] * 2.f, alpha);
    return;
  }
  gfx_mini_comecar(&bordaMini, x - m, y - m, esc);
  for (i = 0; i < 8; i++) txt_desenhar_alpha(b, x + dir[i][0] * 2.f, y + dir[i][1] * 2.f, 1.0f);
  gfx_mini_terminar();
  gfx_mini_desenhar(&bordaMini, (GfxRect){ x - m, y - m, (float)mw / esc, (float)mh / esc }, 0.0f, alpha);
}

void txt_prata(TxtLinha l, float x, float y, float u, float largura, float brilho, float alpha) {
  if (!l.tex || alpha <= 0 || largura <= 0) return;
  camadaAtualizar();
  GfxRect r = naGrade(l, x, y);
  if (texEhAtlas(l.tex)) {
    int slot = slotDeAtlasTex(l.tex);
    if (slot < 0 || !(l.tex = atlasFallback(slot))) {
      txt_desenhar_tom(l,x,y,1,1,1,alpha);
      return;
    }
  }
  gfx_rect(r, l.tex, GFX_TEXTO, 0, u, -1.0f-r.w/largura, brilho, 1, 1, 1, alpha);
}

void txt_desenhar_tom(TxtLinha l, float x, float y, float cr, float cg, float cb, float alpha) {
  // Layout probes use alpha zero to measure cached lines without drawing.
  if (!l.tex || alpha <= 0.0f) return;
  camadaAtualizar();
  GfxRect r = naGrade(l, x, y);
#ifdef ESTATVIVO_TESTE
  extern void estatvivo_teste_texto(GfxRect r);
  if (alpha > 0.5f) estatvivo_teste_texto(r);
#endif
  txt_desenhar_rect(l, r, cr, cg, cb, alpha);
}

// Texto sobre a luz do foco (gfx.h): a linha e branca e a cor entra no desenho, entao basta trocar a
// tinta aqui, seja pelo bloco aberto (PLRUI_SOBRE_FOCO) ou pela area que gfx_foco_pintar marcou.
static void tintaNaArea(GfxRect r, float *cr, float *cg, float *cb, float *alpha) {
  int ant = gfx_sobre_claro, d = ant ? ant : gfx_foco_dentro(r);
  if (!d) return;
  gfx_sobre_claro = d; gfx_tinta_sobre_claro(0, cr, cg, cb, alpha); gfx_sobre_claro = ant;
}
// TITULO QUE NAO CABE ENCOLHE (pedido do dono, 17/12/2026): a linha inteira
// e desenhada menor ate caber em `maxW`, no maximo ate `kMin` do corpo; so
// abaixo disso corta com reticencias. A base da linha fica no lugar (o
// titulo encolhe para cima). Devolve a largura desenhada.
float txt_cabe_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, float x, float y,
                     float maxW, float kMin, float alpha) {
  TxtLinha l;
  float k = 1.0f, w, h;
  if (!s || !s[0]) return 0.0f;
  l = txt_linha_bruta(estilo, s, r, g, b, 255);
  if ((float)l.w > maxW && l.w > 0) {
    k = maxW / (float)l.w;
    if (k < kMin) { k = kMin; l = txt_linha_corta_bruta(estilo, s, r, g, b, 255, maxW / kMin); }
  }
  if (k >= 0.999f) { txt_desenhar_alpha(l, x, y, alpha); return (float)l.w; }
  if (!l.tex || alpha <= 0.0f) return (float)l.w * k;
  camadaAtualizar();
  w = (float)l.w; h = (float)l.h;
  if (camada && l.pw > 0) { w = (float)l.pw / ESC_T; h = (float)l.ph / ESC_T; }
  txt_desenhar_rect(l, (GfxRect){ x, y + h * (1.0f - k) * 0.8f, w * k, h * k }, 1, 1, 1, alpha);
  return (float)l.w * k;
}

void txt_desenhar_rect(TxtLinha l, GfxRect r, float cr, float cg, float cb, float alpha) {
  if (!l.tex || alpha <= 0.0f || r.w <= 0.0f || r.h <= 0.0f) return;
  corDaLinha(&l, &cr, &cg, &cb);
  tintaNaArea(r, &cr, &cg, &cb, &alpha);
  if (texEhAtlas(l.tex)) {
    int slot = slotDeAtlasTex(l.tex);
    if (slot < 0 || atlasDesenhar(slot, r, cr, cg, cb, alpha)) return;
    l.tex = atlasFallback(slot);
    if (!l.tex) return;
  }
  gfx_rect(r, l.tex, GFX_TEXTO, 0, cr != 1 || cg != 1 || cb != 1, 0, 0.0f, cr, cg, cb, alpha);
}

float txt_tracking(TxtEstilo estilo, const char *s, int r, int g, int b,
                   float x, float y, float alpha, float tracking) {
  float larg;
  TxtLinha l;
  if (!s || !*s) return 0.0f;
  // RTL captions must stay a joined, reordered line; tracking individual
  // codepoints breaks Arabic shaping and reverses the reading order.
  if (temRtl(s)) {
    l = txt_linha(estilo, s, r, g, b, 255);
    larg = (float)txt_largura(estilo, s);
  } else l = linhaCache(estilo, s, r, g, b, 255, fonteInterface, 0, &tracking, &larg);
  // Only the documented x = -1 probe skips drawing: 2.1 screens draw at
  // negative virtual x when the large-text canvas is centred on the TV.
  if (x != -1.0f) txt_desenhar_alpha(l, x, y, alpha);
  return larg;
}

// O passo UTF-8 de um caractere (o mesmo calculo do rasterTracking).
static int glifoUtf8(const unsigned char *p, char *c) {
  int nb = (*p & 0xF8) == 0xF0 ? 4 : (*p & 0xF0) == 0xE0 ? 3 : (*p & 0xE0) == 0xC0 ? 2 : 1, k = 0;
  while (k < nb && p[k]) { c[k] = (char)p[k]; k++; }
  c[k] = 0;
  return k ? k : 1;
}

void txt_glifos(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float alpha) {
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  if ((int)estilo < 0 || estilo >= TXT_NFONTES) return;
  while (*p) {
    char c[5];
    p += glifoUtf8(p, c);
    if (c[0] != ' ') {
      // Toda superficie de glifo da mesma fonte tem a mesma altura (a caixa do
      // ascento+descenso — medido no Mac: ':' sai 49px como '0'), entao os
      // glifos assentam no mesmo y e as baselines ficam na linha.
      TxtLinha l = txt_linha(estilo, c, 255, 255, 255, 255);
      if (l.w > 0) txt_desenhar_tom(l, x, y, r / 255.0f, g / 255.0f, b / 255.0f, alpha);
    }
    x += (float)txt_largura(estilo, c);
  }
}

float txt_glifos_largura(TxtEstilo estilo, const char *s) {
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  float w = 0.0f;
  if ((int)estilo < 0 || estilo >= TXT_NFONTES) return 0.0f;
  while (*p) {
    char c[5];
    p += glifoUtf8(p, c);
    w += (float)txt_largura(estilo, c);
  }
  return w;
}

// Declarada em text.h desde o inicio e NUNCA implementada. Ninguem chamava,
// entao o link passava; a primeira chamada derrubou o build ARM com
// "undefined reference". No Mac isso NAO aparece: `cc -fsyntax-only` num
// arquivo solto nao linka nada.
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                         int a, float maxW) {
  return txt_linha_corta_familia(estilo, s, r, g, b, a, maxW,
                                 fonteInterface);
}

static TxtLinha cortaFamilia(TxtEstilo estilo, const char *s, int r, int g,
                             int b, int a, float maxW, TxtFamilia familia,
                             int enfase) {
  // Callers translate UI keys before measuring; provider content stays verbatim.
  // Mede sem rasterizar: so a linha FINAL vira textura (ver larguraLinha).
  if (!s || !*s) return linhaFamilia(estilo, s, r, g, b, a, familia, enfase);
  camadaAtualizar();
  importadasAtualizar();
  const int lembra = !addonVerbatim && !familiaImportada(familia);
  LinhaDe k;
  unsigned casa = 0;
  char buf[512];
  if (lembra) {
    k = linhaDe(estilo, s, familia, enfase, NULL);
    casa = linhaDeCasa(&k, CT_MEM);
    if (ctMem[casa].ok && ctMem[casa].maxW == maxW && !memcmp(&ctMem[casa].k, &k, sizeof k)) {
      int c = ctMem[casa].n;
      if (c < 0) return linhaFamilia(estilo, s, r, g, b, a, familia, enfase);
      memcpy(buf, s, (size_t)c);
      memcpy(buf + c, "\xe2\x80\xa6", 4);
      return linhaFamilia(estilo, buf, r, g, b, a, familia, enfase);
    }
  }
#define LEMBRA_CORTE(c) do { if (lembra) { ctMem[casa].k = k; ctMem[casa].maxW = maxW; ctMem[casa].n = (c); ctMem[casa].ok = 1; } } while (0)
  if ((float)larguraLinha(estilo, s, familia, enfase) <= maxW) {
    LEMBRA_CORTE(-1);
    return linhaFamilia(estilo, s, r, g, b, a, familia, enfase);
  }
  size_t n = strlen(s);
  if (n >= sizeof buf - 4) n = sizeof buf - 4;
  memcpy(buf, s, n); buf[n] = 0;
  // Corta por PALAVRA enquanto houver espaco; so quando sobra uma palavra so e
  // que se corta no meio dela. Cortar sempre por caractere deixa meia palavra
  // antes das reticencias, e isso se le como texto corrompido, nao como corte.
  while (n > 0) {
    size_t corte = n;
    while (corte > 0 && buf[corte - 1] != ' ') corte--;
    if (corte > 1) n = corte - 1; else n--;
    // nunca parar no meio de um caractere UTF-8: meio caractere vira tofu
    while (n > 0 && ((unsigned char)buf[n] & 0xC0) == 0x80) n--;
    buf[n] = 0;
    if (!n) break;
    char t[520];
    snprintf(t, sizeof t, "%s\xe2\x80\xa6", buf);
    if ((float)larguraLinha(estilo, t, familia, enfase) <= maxW) {
      LEMBRA_CORTE((int)n);
      return linhaFamilia(estilo, t, r, g, b, a, familia, enfase);
    }
  }
  LEMBRA_CORTE(0);
#undef LEMBRA_CORTE
  return linhaFamilia(estilo, "\xe2\x80\xa6", r, g, b, a, familia, enfase);
}

TxtLinha txt_linha_corta_familia(TxtEstilo estilo, const char *s, int r, int g,
                                 int b, int a, float maxW,
                                 TxtFamilia familia) {
  return cortaFamilia(estilo, i18n(s), r, g, b, a, maxW, familia, 0);
}

TxtLinha txt_linha_corta_enfase(TxtEstilo estilo, const char *s, int r, int g,
                                int b, int a, float maxW, TxtFamilia familia,
                                int enfase) {
  return cortaFamilia(estilo, i18n(s), r, g, b, a, maxW, familia, enfase);
}

TxtLinha txt_linha_corta_bruta(TxtEstilo estilo, const char *s, int r, int g,
                               int b, int a, float maxW) {
  return cortaFamilia(estilo, s, r, g, b, a, maxW, fonteInterface, 0);
}

// Cada linha quebrada vai sozinha ao bidi, que tira a direcao da primeira letra
// forte DELA. Num paragrafo RTL, a linha que comeca por um nome latino saia em
// ordem LTR. O RLM so vale para o desenho (quebra e medida ficam no texto
// logico) e so com letra RTL na linha, senao visualDe nao o tira.
static const char *comRlm(int rtl, const char *s, char *dst, size_t tam) {
  if (!rtl || !temRtl(s) || bidi_primeiro_forte(s) != 0) return s;
  snprintf(dst, tam, "\xe2\x80\x8f%s", s);
  return dst;
}

static void desenhaBlocoLinha(TxtEstilo estilo, const char *s, int r, int g, int b,
                              float x, float y, float larg, float alpha,
                              int reticencias, int centro, int rtl) {
  if (alpha <= 0.0f) return; // medida de bloco sem rasterizar
  if (!reticencias) {
    TxtLinha l = centro ? txt_linha_bruta(estilo, s, r, g, b, 255) : txt_linha(estilo, s, r, g, b, 255);
    txt_desenhar_alpha(l, x + (centro ? (larg-l.w)*.5f : 0), y, alpha);
    return;
  }
  {
    char fim[512];
    size_t n = strlen(s);
    if (n >= sizeof fim - 4) {
      n = sizeof fim - 4;
      while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) n--;
    }
    memcpy(fim, s, n); fim[n] = 0;
    for (;;) {
      char teste[512];
      snprintf(teste, sizeof teste, "%s\xe2\x80\xa6", fim);
      if (txt_largura(estilo, teste) <= larg) {
        char marcada[520];
        const char *d = comRlm(rtl, teste, marcada, sizeof marcada);
        TxtLinha l = centro ? txt_linha_bruta(estilo, d, r, g, b, 255) : txt_linha(estilo, d, r, g, b, 255);
        txt_desenhar_alpha(l, x + (centro ? (larg-l.w)*.5f : 0), y, alpha);
        return;
      }
      // Remove palavras completas primeiro; uma unica palavra longa cai para
      // codepoints UTF-8, para nunca deixar um acento pela metade.
      size_t corte = n;
      while (corte > 0 && fim[corte - 1] != ' ') corte--;
      if (corte > 0) n = corte - 1;
      else {
        if (!n) break;
        n--;
        while (n > 0 && ((unsigned char)fim[n] & 0xC0) == 0x80) n--;
      }
      fim[n] = 0;
      if (!n) break;
    }
    { TxtLinha l = txt_linha(estilo, "\xe2\x80\xa6", r, g, b, 255);
      txt_desenhar_alpha(l, x + (centro ? (larg-l.w)*.5f : 0), y, alpha); }
  }
}

// QUEBRA DE LINHA EM ESCRITA SEM ESPACO. Japones e chines nao separam palavras
// por espaco, entao um paragrafo inteiro era UMA "palavra" para as quebras deste
// arquivo (e de agendaui.c) e saia por cima da borda da coluna. Aqui o
// paragrafo e cortado em TOKENS: uma palavra de escrita com espaco (latim,
// cirilico, grego, hangul) continua sendo a corrida ate o espaco, e cada
// caractere CJK e um token so — com duas regras de tipografia que valem nas duas
// linguas (kinsoku): pontuacao de FECHAR ("、。）」") nunca abre linha, entao
// gruda no token anterior; pontuacao de ABRIR ("（「") nunca fecha linha, entao
// leva o caractere seguinte junto.
// Quem junta os tokens NAO poe espaco entre dois que vieram colados no texto.
static int cjkLivre(Uint32 cp) {
  return (cp >= 0x2E80 && cp <= 0x9FFF) || (cp >= 0xFF00 && cp <= 0xFFEF);
}
static int naoComecaLinha(Uint32 cp) {
  switch (cp) {
    case 0x3001: case 0x3002: case 0xFF0C: case 0xFF0E: case 0x30FB: case 0xFF1A:
    case 0xFF1B: case 0xFF1F: case 0xFF01: case 0x30FC: case 0x3005: case 0x3009:
    case 0x300B: case 0x300D: case 0x300F: case 0x3011: case 0x3015: case 0xFF09:
    case 0xFF3D: case 0xFF5D: case 0xFF5E: case 0xFF65: return 1;
    default: return 0;
  }
}
static int abreCjk(Uint32 cp) {
  switch (cp) {
    case 0x3008: case 0x300A: case 0x300C: case 0x300E: case 0x3010: case 0x3014:
    case 0xFF08: case 0xFF3B: case 0xFF5B: return 1;
    default: return 0;
  }
}
size_t txt_token_tam(const char *s) {
  const unsigned char *q = (const unsigned char *)s;
  int n = 1;
  Uint32 cp;
  if (!s || !*q || *q == ' ' || *q == '\n') return 0;
  cp = decodifica(q, &n);
  if (cjkLivre(cp) && !naoComecaLinha(cp)) {
    q += n;
    if (abreCjk(cp) && *q && *q != ' ' && *q != '\n') { decodifica(q, &n); q += n; }
    while (*q && *q != ' ' && *q != '\n') {
      cp = decodifica(q, &n);
      if (!naoComecaLinha(cp)) break;
      q += n;
    }
    return (size_t)((const char *)q - s);
  }
  for (;;) {
    q += n;
    if (!*q || *q == ' ' || *q == '\n') break;
    cp = decodifica(q, &n);
    if (cjkLivre(cp) && !naoComecaLinha(cp)) break;
  }
  return (size_t)((const char *)q - s);
}

static float txt_bloco_impl(TxtEstilo estilo, const char *s, int r, int g, int b,
                            float x, float y, float larg, float leading,
                            float alpha, int maxLinhas, int reticencias, int traduz, int centro) {
  // Mesma razao do corte: a quebra de linha e feita no texto final.
  if (traduz) s = i18n(s);
  if (!s || !*s) return 0.0f;
  char linha[512]; linha[0] = 0;
  float usado = 0.0f;
  int nLinhas = 0;
  const char *p = s;
  int espacoAntes = 1;     // o token anterior foi separado deste por espaco? (ver txt_token_tam)
  int rtl = bidi_primeiro_forte(s) == 1;   // do paragrafo: recomeca a cada \n
  while (*p && (maxLinhas <= 0 || nLinhas < maxLinhas)) {
    // pega o proximo token (palavra, ou um caractere CJK)
    const char *ini = p;
    int quebra, espaco;
    p += txt_token_tam(p);
    size_t np = (size_t)(p - ini);
    // QUEBRA DURA NO \n, e isto e conserto de defeito visto em foto.
    //
    // Este laco separava palavras SO por espaco. Um \n no meio do texto virava
    // parte da "palavra", chegava inteiro ao TTF_RenderUTF8_Blended e saia como
    // .notdef — o quadradinho. Quem escreveu o rodape de ajuda dos Ajustes
    // ("Navegar\nOK Abrir\nVoltar Ir para as categorias") via tres linhas no
    // codigo e uma linha corrida com dois quadrados na TV. O relator do issue
    // #12 fotografou exatamente isso e eu li a foto como texto sem traducao,
    // que era outra coisa: sao dois defeitos na mesma tela.
    quebra = (*p == '\n');
    espaco = (*p == ' ' || *p == '\n');
    while (*p == ' ' || *p == '\n') { if (*p == '\n') quebra = 1; p++; }

    char tentativa[512];
    size_t nl = strlen(linha);
    if (nl + np + 2 >= sizeof tentativa) {
      if (reticencias) {
        desenhaBlocoLinha(estilo, linha[0] ? linha : ini, r, g, b,
                          x, y + usado, larg, alpha, 1, centro, rtl);
        return usado + leading;
      }
      break;
    }
    memcpy(tentativa, linha, nl);
    if (nl && espacoAntes) tentativa[nl++] = ' ';
    memcpy(tentativa + nl, ini, np);
    tentativa[nl + np] = 0;

    int mw = larguraLinha(estilo, tentativa, fonteInterface, 0);
    if (mw > larg && linha[0]) {
      if (reticencias && maxLinhas > 0 && nLinhas + 1 >= maxLinhas) {
        desenhaBlocoLinha(estilo, linha, r, g, b, x, y + usado, larg,
                          alpha, 1, centro, rtl);
        return usado + leading;
      }
      // nao coube: fecha a linha atual e recomeca com a palavra
      if (alpha > 0.0f) {
        char marcada[520];
        TxtLinha l = txt_linha_bruta(estilo, comRlm(rtl, linha, marcada, sizeof marcada),
                                     r, g, b, 255);
        txt_desenhar_alpha(l, x + (centro ? (larg-l.w)*.5f : 0), y + usado, alpha);
      }
      usado += leading; nLinhas++;
      if (maxLinhas > 0 && nLinhas >= maxLinhas) return usado;
      memcpy(linha, ini, np); linha[np] = 0;
      // Separador "·" sozinho no comeco da linha nova e sobra da linha de
      // cima ("... RELEASE ·" / "· NETFLIX"): quem separa ja ficou la. Some.
      if (np == 2 && (unsigned char)ini[0] == 0xC2 && (unsigned char)ini[1] == 0xB7)
        linha[0] = 0;
      if (reticencias && larguraLinha(estilo, linha, fonteInterface, 0) > larg) {
        desenhaBlocoLinha(estilo, linha, r, g, b, x, y + usado, larg,
                          alpha, 1, centro, rtl);
        return usado + leading;
      }
    } else if (mw > larg && reticencias) {
      // Uma palavra sem espacos pode ser maior que a coluna. O caminho normal
      // de txt_bloco preserva o comportamento antigo; esta variante sinaliza
      // o corte e limita o glifo por largura, inclusive em texto UTF-8 longo.
      desenhaBlocoLinha(estilo, ini, r, g, b, x, y + usado, larg, alpha, 1, centro, rtl);
      return usado + leading;
    } else {
      memcpy(linha, tentativa, nl + np + 1);
    }
    // Fecha a linha AQUI quando o TEXTO pediu, em vez de esperar a largura
    // acabar. `linha` pode estar vazia (dois \n seguidos): ai a linha em branco
    // e desenhada de proposito — e o vao que quem escreveu o texto pediu.
    if (quebra && (maxLinhas <= 0 || nLinhas < maxLinhas)) {
      if (reticencias && maxLinhas > 0 && nLinhas + 1 >= maxLinhas && *p) {
        desenhaBlocoLinha(estilo, linha, r, g, b, x, y + usado, larg,
                          alpha, 1, centro, rtl);
        return usado + leading;
      }
      if (linha[0] && alpha > 0.0f) {
        char marcada[520];
        TxtLinha l = txt_linha_bruta(estilo, comRlm(rtl, linha, marcada, sizeof marcada),
                                     r, g, b, 255);
        txt_desenhar_alpha(l, x + (centro ? (larg-l.w)*.5f : 0), y + usado, alpha);
      }
      usado += leading; nLinhas++;
      linha[0] = 0;
    }
    espacoAntes = espaco;
    if (quebra) rtl = bidi_primeiro_forte(p) == 1;
  }
  if (linha[0] && (maxLinhas <= 0 || nLinhas < maxLinhas)) {
    if (reticencias && maxLinhas > 0 && *p)
      desenhaBlocoLinha(estilo, linha, r, g, b, x, y + usado, larg,
                        alpha, 1, centro, rtl);
    else {
      if (alpha > 0.0f) {
        char marcada[520];
        TxtLinha l = txt_linha_bruta(estilo, comRlm(rtl, linha, marcada, sizeof marcada),
                                     r, g, b, 255);
        txt_desenhar_alpha(l, x + (centro ? (larg-l.w)*.5f : 0), y + usado, alpha);
      }
    }
    usado += leading;
  }
  return usado;
}

float txt_bloco(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float larg, float leading, float alpha,
                int maxLinhas) {
  return txt_bloco_impl(estilo, s, r, g, b, x, y, larg, leading, alpha,
                        maxLinhas, 0, 1, 0);
}

float txt_bloco_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading,
                      float alpha, int maxLinhas) {
  return txt_bloco_impl(estilo, s, r, g, b, x, y, larg, leading, alpha,
                        maxLinhas, 1, 1, 0);
}

float txt_bloco_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha,
                      int maxLinhas) {
  return txt_bloco_impl(estilo, s, r, g, b, x, y, larg, leading, alpha,
                        maxLinhas, 0, 0, 0);
}

float txt_bloco_corta_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                            float x, float y, float larg, float leading,
                            float alpha, int maxLinhas) {
  return txt_bloco_impl(estilo, s, r, g, b, x, y, larg, leading, alpha,
                        maxLinhas, 1, 0, 0);
}

float txt_bloco_centro_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                             float x, float y, float larg, float leading,
                             float alpha, int maxLinhas) {
  return txt_bloco_impl(estilo,s,r,g,b,x,y,larg,leading,alpha,maxLinhas,1,0,1);
}

// Quebra igual a txt_bloco, mas posiciona cada linha pela BORDA DIREITA. A
// duplicacao com txt_bloco e pequena e proposital: unificar as duas exigiria um
// parametro de alinhamento em todas as chamadas, e so este caso precisa.
float txt_bloco_dir(TxtEstilo estilo, const char *s, int r, int g, int b,
                    float xDir, float y, float larg, float leading,
                    float alpha, int maxLinhas) {
  // Mesma razao do corte: a quebra de linha e feita no texto final.
  s = i18n(s);
  if (!s || !*s) return 0.0f;
  char linha[512]; linha[0] = 0;
  float usado = 0.0f;
  int nLinhas = 0;
  const char *p = s;
  int espacoAntes = 1;
  while (*p && (maxLinhas <= 0 || nLinhas < maxLinhas)) {
    const char *ini = p;
    int quebra, espaco;
    p += txt_token_tam(p);
    size_t np = (size_t)(p - ini);
    // QUEBRA DURA NO \n, e isto e conserto de defeito visto em foto.
    //
    // Este laco separava palavras SO por espaco. Um \n no meio do texto virava
    // parte da "palavra", chegava inteiro ao TTF_RenderUTF8_Blended e saia como
    // .notdef — o quadradinho. Quem escreveu o rodape de ajuda dos Ajustes
    // ("Navegar\nOK Abrir\nVoltar Ir para as categorias") via tres linhas no
    // codigo e uma linha corrida com dois quadrados na TV. O relator do issue
    // #12 fotografou exatamente isso e eu li a foto como texto sem traducao,
    // que era outra coisa: sao dois defeitos na mesma tela.
    quebra = (*p == '\n');
    espaco = (*p == ' ' || *p == '\n');
    while (*p == ' ' || *p == '\n') { if (*p == '\n') quebra = 1; p++; }

    char tentativa[512];
    size_t nl = strlen(linha);
    if (nl + np + 2 >= sizeof tentativa) break;
    memcpy(tentativa, linha, nl);
    if (nl && espacoAntes) tentativa[nl++] = ' ';
    memcpy(tentativa + nl, ini, np);
    tentativa[nl + np] = 0;

    int mw = txt_largura(estilo, tentativa);
    if (mw > larg && linha[0]) {
      TxtLinha l = txt_linha(estilo, linha, r, g, b, 255);
      if (xDir >= 0.0f) txt_desenhar_alpha(l, xDir - l.w, y + usado, alpha);
      usado += leading; nLinhas++;
      if (maxLinhas > 0 && nLinhas >= maxLinhas) return usado;
      memcpy(linha, ini, np); linha[np] = 0;
    } else {
      memcpy(linha, tentativa, nl + np + 1);
    }
    // Fecha a linha AQUI quando o TEXTO pediu, em vez de esperar a largura
    // acabar. `linha` pode estar vazia (dois \n seguidos): ai a linha em branco
    // e desenhada de proposito — e o vao que quem escreveu o texto pediu.
    if (quebra && (maxLinhas <= 0 || nLinhas < maxLinhas)) {
      if (linha[0]) {
        TxtLinha l = txt_linha(estilo, linha, r, g, b, 255);
        if (xDir >= 0.0f) txt_desenhar_alpha(l, xDir - l.w, y + usado, alpha);
      }
      usado += leading; nLinhas++;
      linha[0] = 0;
    }
    espacoAntes = espaco;
  }
  if (linha[0] && (maxLinhas <= 0 || nLinhas < maxLinhas)) {
    TxtLinha l = txt_linha(estilo, linha, r, g, b, 255);
    if (xDir >= 0.0f) txt_desenhar_alpha(l, xDir - l.w, y + usado, alpha);
    usado += leading;
  }
  return usado;
}
