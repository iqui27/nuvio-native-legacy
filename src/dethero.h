// O HERO [spec] DA PAGINA DO TITULO (Fluxo 02, Lote 1: secao H, AOyaa) e as
// pecas de painel que os overlays do lote dividem (secao O, pQvxU).
//
// POR QUE UM MODULO A PARTE. O hero de detail.c desenha lendo o catalogo, a
// sessao e uma duzia de estados da pagina; o harness das pranchas
// (tests/fluxo02_lote1_shot.c) precisa desenhar o MESMO pixel com dados fixos.
// Aqui o desenho recebe tudo pronto num DetHeroDados: detail.c o monta do
// titulo aberto, o harness de uma fixture. Nada deste arquivo le catalogo.
//
// MEDIDAS da prancha srj7l (1920x1080): coluna em x 120; logo numa caixa
// 640x122 em y 600 (contain, encostado em cima e a esquerda); meta em y 746;
// acoes em y 797 (altura 64, vao 12); etiqueta da acao em foco 24 depois do
// More; progresso em y 885 (trilho 420x4 em y 912); sinopse em y 940 (760 de
// largura, entrelinha 25, 2 linhas). Nenhum texto passa de y 1032. Os y sao
// da prancha em 1080; numa camada ampliada a coluna sobe junto com a base.
#ifndef NV_DETHERO_H
#define NV_DETHERO_H
#include "notasui.h"
#include <SDL2/SDL.h>
#include "gfx.h"
#include "detrotulo.h"

typedef struct {
  GLuint logo;            // 0 = sem logo: o titulo em $txt-hero no lugar (rMVS2)
  float logoAspecto;      // largura / altura da arte do logo
  int logoMarca;          // 1 = marca escura, tingida de $glass-fg (GFX_MARCA)
  const char *titulo;     // o fallback do logo
  const char *meta;       // "Crime · Drama · 2025–2026 · 2 seasons", ja traduzida
  const char *imdb;       // "8.3"; NULL ou "" = sem selo
  const char *tmdb;       // CINEMA B: "8,4" no selo claro do TMDB (CB-01); com
                          // ela o selo do IMDb nao entra
  const NotasPlano *notas; // CINEMA B: as notas escolhidas em Ajustes (ate 3); com
                          // ela, tmdb e imdb nao entram na vitrine
  int servidores;         // bits 0 Plex, 1 Jellyfin, 2 Emby: onde a obra existe
                          // (marca + nome no fim da meta)
  const char *primario;   // "Continue S2:E2", ja traduzido
  int tem[DET_HERO_N];    // quais acoes existem (o primario sempre)
  const char *etiqueta[DET_HERO_N];  // o que a acao em foco diz, ja traduzido
  int salvo;              // ja esta na Watchlist: o "+" vira o check
  int visto;              // CINEMA B: ja assistido, o botao fica preenchido
  const char *progresso;  // "S2:E2 · The Afterhours · 22m left"; NULL = sem linha
  const char *progressoDir; // CINEMA B: "27 min restantes", alinhado ao fim do trilho
  float progressoPct;     // 0..1; < 0 = sem trilho
  const char *chipEp;     // STAGE (iqYfG): "S2:E2 · 22m left" na pilula grudada
                          // no primario; a largura entra na medida da linha
  const char *sinopse;    // texto do provedor (nao traduz); NULL = sem bloco
  float foco[DET_HERO_N]; // 0..1, quanto cada acao esta em foco (anima)
  int focoEtiqueta;       // DET_HERO_* cuja etiqueta aparece; -1 = nenhuma
  int maisOculto;         // a ilha More nasceu do circular: ele nao se desenha
  int filme;              // CINEMA B: o primario do filme (CF-01) tem outra folga
  int vitrine;            // CINEMA B (CB-01 OtT0u): a coluna da srj7l a 26 px,
                          // logo 640x106 em y 478, trilho 760x8, sinopse de 3
                          // linhas no fim. 0 = a coluna de base da srj7l.
} DetHeroDados;

typedef struct {
  GfxRect botao[DET_HERO_N];   // onde cada acao ficou (w = 0: nao existe)
  // A abertura do player parte daqui (player_morph_de/_linha). So dethero_desenhar
  // preenche; w = 0: o logo ou o trilho nao foi desenhado.
  GfxRect logo, trilho;
  float trilhoCor[3];
} DetHeroSaida;

// A arte em "cover" na tela inteira, sem a vinheta legada (veu 0): os veus da
// prancha vem de dethero_veus.
void dethero_fundo(GLuint tex, float aspecto, float a);
// A mesma arte em `r`, maior que a tela (o zoom das pranchas).
void dethero_fundo_em(GfxRect r, GLuint tex, float aspecto, float a);
// Os dois veus da prancha: lateral (da esquerda, $flow00-hero-scrim-95 em 0,
// -65 em 38%, aberto em 72%) e de base (aberto em 50%, -90 em 86%,
// $bg-neutral em 100%).
void dethero_veus(float a);
// Os mesmos veus dentro de uma janela arredondada sobre o hero (cartao do
// carrossel, CB-23): `ox` e quanto a arte da janela esta deslocada da tela.
void dethero_veus_janela(GfxRect r, float raioPx, float ox, float a);
// O cartao inteiro (arte + veus) numa passada; 0 = nada desenhado, use as duas.
int dethero_janela(GfxRect r, GLuint tex, float asp, float raioPx, float ox, float pg, float e, float a);
// 1 quando a sinopse do hero Cinema B nao coube e saiu cortada.
int dethero_sinopse_cortada(void);
// A coluna do hero. `out` (opcional) recebe os retangulos das acoes.
void dethero_desenhar(const DetHeroDados *d, float a, DetHeroSaida *out);
void dethero_meta_sala(const char *meta, const char *tmdb, const char *imdb, float a);
// A mesma linha com as notas escolhidas em Ajustes.
void dethero_meta_sala_notas(const char *meta, const NotasPlano *notas, float a);
// Onde a linha de acoes e o primario ficaram na ultima coluna medida: a sala do
// Assistir Juntos usa a mesma ancora, para nenhum botao mudar de lugar.
float dethero_acoes_y(void);
float dethero_primario_w(void);
float dethero_primario_h(void);
// O que a pagina mostrava em cada botao: a sala parte dai, sem botao vazio.
const char *dethero_primario_rotulo(void);
const char *dethero_circulo_icone(int k);
// x do k-esimo circular da pagina (0 = o primeiro depois do primario); < 0 = nao ha.
float dethero_circulo_x(int k);
// Quanto a coluna da sala desce. UM valor para logo, meta, botoes e pessoas:
// com dois, a meta caia em cima dos botoes. `comProg` = ha linha de progresso.
float dethero_sala_dy(int comProg);
float dethero_sala_dy_atual(void);
// O mesmo calculo de posicao, sem desenhar (ancora do More, alvos de toque).
void dethero_medir(const DetHeroDados *d, DetHeroSaida *out);
// A base do ultimo texto da coluna (sinopse), em px da camada ativa. A coluna
// e ancorada na base da tela ativa: com qualquer escala de texto, piso * escala
// fica em 990 (abaixo de 1032 nada).
float dethero_piso(void);
// Um botao da linha do hero (o primario e pilula; os outros circulares).
void dethero_botao(GfxRect r, int acao, const char *rotulo, int salvo, float foco, float a);

// ---- pecas dos overlays (NjJ50, BExHu, vcR3S, ZnzeM) ----------------------
// O veu modal: $bg-neutral a 0,70 sobre a tela inteira.
void dethero_veu_modal(float a);
// O painel: sombra (0, 18, blur 40), miolo $glass-tinta, fio $glass-row-focus,
// raio $r-container.
void dethero_painel(GfxRect r, float a);
// Kicker em maiusculas ($txt-label-s, $glass-fg-62, tracking do kicker).
// Devolve a altura da caixa. `s` ja traduzido.
float dethero_kicker(float x, float y, const char *s, float a);
// Uma linha (titulo, meta) numa caixa de corpo*1,21. Devolve a altura.
float dethero_linha(int corpo, int peso, unsigned cor, float x, float y, float larg,
                    const char *s, float a);
// Paragrafo quebrado em `larg`, entrelinha corpo*`lead`. alpha 0 so mede.
float dethero_paragrafo(int corpo, int peso, unsigned cor, float x, float y, float larg,
                        float lead, const char *s, int maxLinhas, float a);
// Pilula de acao de altura 64: acento cheio no foco (texto $glass-fg), chip
// $glass-chip fora dele. Devolve a largura (r.w <= 0 so mede).
float dethero_pilula(GfxRect r, const char *icone, const char *rot, float foco, float a);
// Dica de tecla: a tecla num chip ($glass-chip, raio 8) e o texto em
// $glass-fg-62. `tecla` NULL e `setas` 1 = ◀▶, 2 = ▲▼. Devolve a largura.
enum { DETHERO_TECLA_TEXTO = 0, DETHERO_SETAS_LADO, DETHERO_SETAS_CIMA };
float dethero_dica(float x, float y, const char *tecla, int setas, const char *texto, float a);
// Altura da linha de dicas.
float dethero_dica_altura(void);

// ---- "Reacao de hoje" (BExHu) ---------------------------------------------
// Rate no hero abre este painel, ancorado no circular do Rate. Foco na reacao
// ja gravada no alvo (Loved sem nota);
// ESQ/DIR andam sem wrap (Loved, Liked, Not for me, sino); OK grava e fecha;
// Voltar fecha sem gravar. A nota vai para reacao_nota_definir pela chave
// `chave` ("<imdb>:T:E" no episodio, "<imdb>" no filme).
enum { DETHERO_NOTA_AMEI = 0, DETHERO_NOTA_CURTI, DETHERO_NOTA_NAO, DETHERO_NOTA_SINO,
       DETHERO_NOTA_N };
typedef struct {
  const char *kicker;    // "S2:E2 · The Afterhours" (ja traduzido; vira maiusculas)
  const char *pergunta;  // "How was today's episode?"
  int sinoLigado;        // lembrete do proximo episodio ja ligado
} DetHeroNota;
void dethero_nota_abrir(const char *chave, const char *imdb, GfxRect ancora);
void dethero_nota_fechar(void);
// Perda de foco da janela: o OK descido no painel deixa de valer (o KEYUP que
// chegar depois e orfao). O painel continua aberto.
void dethero_nota_soltar_ok(void);
int  dethero_nota_aberta(void);
int  dethero_nota_foco(void);
// Come o teclado enquanto aberta. Devolve 1 quando gravou (OK numa reacao).
int  dethero_nota_evento(const SDL_Event *e);
void dethero_nota_desenhar(const DetHeroNota *n, float a);
// A nota de cada reacao (Loved 10, Liked 8, Not for me 3; o sino 0).
int  dethero_nota_valor(int item);
// A reacao que a nota ja gravada no alvo representa (>= 9 Loved, >= 6 Liked,
// 1..5 Not for me); sem nota, Loved. dethero_nota_abrir nasce nela.
int  dethero_nota_item(int nota);


// ---- trailer em tela cheia (ZnzeM) ----------------------------------------
// A moldura por cima do video: veus de topo (0..260, $flow00-hero-scrim-90) e
// de base (740..1080, -95), kicker "MOBLAND · TRAILER 1 OF 7" e titulo em
// x 120 y 72, e em y 900 o tempo, o trilho de 6 px e a duracao, com as dicas
// OK Pause/Play, ◀▶ Seek 10s e Back "Close and return to Trailer" embaixo.
// Pura: quem chama decide quando aparece (trailer_osd_visivel).
typedef struct {
  const char *serie;   // "MobLand" (vira maiusculas no kicker)
  const char *nome;    // "Official Series Trailer" (do provedor)
  int k, n;            // trailer k de n; n <= 0 = sem contagem
  double pos, dur;     // segundos; dur <= 0 = sem trilho
  int pausado;         // a dica do OK diz Play em vez de Pause
} DetHeroTrailer;
void dethero_trailer_moldura(const DetHeroTrailer *t, float a);
// "m:ss" (ou "h:mm:ss") de `seg` segundos.
void dethero_tempo(char *buf, size_t cap, double seg);

#endif
