#ifndef NV_HOMEM6_H
#define NV_HOMEM6_H
// FLUXO 01 · M6 — fileiras da Home de TV.
//
// Fonte: atlas v44Kg2 do componentes2.lib.pen (secoes 03 Moderna Kp9hi, 04
// Padrao ycTHB e 09 Catalogo BR579) e docs/fluxos/fluxo01/efeitos-fundo.md.
// Medidas em px de layout a 1920x1080; cor, raio, tipografia e mola so por
// tokens (nv_tokens.h). As decisoes do dono (29/11/2026) que este modulo
// implementa:
//   - foco unico: o cartao em foco cresce $focus-scale (1,06) a partir do slot
//     FIXO, ganha o brilho da propria arte desfocada (142% x 122%, blur 90,
//     opacidade 0,8) ABAIXO dos vizinhos, sombra $flow00-shadow 0,18/40 e
//     sobe uma camada; nunca aro $accent;
//   - vao de 24 px mais o crescimento do cartao (folga final >= 24 px);
//   - a fileira em foco ancora o cabecalho em y 560 e os cartoes em y 614;
//     nada de texto abaixo de y 1032 (margem segura, LvEx7).
//
// home.c continua dono do estado (foco, rolagem, dados); este modulo so mede
// e desenha. Os desenhos recebem as texturas ja resolvidas.
#include "gfx.h"
#include "catalogo.h"
#include "home.h"

// Os estilos da familia de cartoes do M6 com hero fixo.
typedef enum {
  M6_RICO,        // Rico: arte 16:9 recortada no topo, meta e sinopse (x4az4V / FQ7C7)
  M6_POSTER,      // Pôster M 2:3
  M6_PAISAGEM,    // Paisagem/CW: arte deitada com selo "restam", titulo e barra
  M6_PROXIMOS,    // Proximos episodios: paisagem com selo de data e episodio
  M6_TOP10,       // Ranking numerado: posicao "N TOP 10" ABAIXO da capa
  M6_EMPILHADO,   // Ranking empilhado: grupo de 3 posteres em leque com selo
  M6_DIRETOR,     // Pessoas: retrato 200x260 com o nome dentro
  M6_PASTA,       // Pasta de colecao deitada: logo sobre placa clara
  M6_REDONDO,     // Pasta redonda (streaming): logo sobre disco claro
  M6_PAIS_M,      // Paisagem M com logo e meta
  M6_PAIS_P,      // Paisagem P com logo
  M6_LINHA,       // Linha do tempo: poster sobre o eixo dos anos
  M6_Q43_P,       // Destaque 4:3 P
  M6_PG_P,        // Pôster grande P com a ficha na base
  M6_PAIS_L, M6_Q43_M, M6_Q43_G, M6_PG_M, M6_PG_G, M6_DESTAQUE,
  M6_RETOMAR,     // Retomar agora: faixa unica deitada
  M6_HEROI,       // Herói: faixa larga com a ficha dentro (só Dinâmica)
  M6_DIVIDIDO,    // Herói dividido: fileira de pôsteres + painel da ficha à esquerda
  M6_N
} M6Estilo;

typedef struct {
  float w, h;       // cartao em repouso (com o rotulo de baixo, quando ha)
  float fw, fh;     // cartao em foco
  float artH, fArtH;// altura da capa quando ha rotulo abaixo (Top 10, Linha); senao = h
  float passo;      // passo do slot (largura em repouso + vao)
  float raio;       // canto da capa, px
  float vaoV;       // da base dos cartoes em repouso ao cabecalho seguinte
} M6Medida;

// Ancoras da fileira em foco e da area util (px de layout).
#define M6_X            120.0f   // borda esquerda do conteudo
#define M6_X_DIR        1800.0f  // borda direita do conteudo (contador)
#define M6_CAB_Y        560.0f   // topo do cabecalho da fileira em foco
#define M6_CAB_H        34.0f    // altura do cabecalho (titulo $txt-title)
#define M6_CARTAO_DY    54.0f    // do topo do cabecalho ao topo dos cartoes
#define M6_SEGURO_Y     1032.0f  // nenhum texto abaixo daqui
#define M6_CORTE_Y      530.0f   // fileiras acima da em foco somem acima daqui
#define M6_AVISO_DY     41.0f    // aviso de fim: da base da ultima fileira ao icone
#define M6_AVISO_H      55.0f    // aviso de fim: do icone a base do caminho
#define M6_CAB_BORDA    16.0f    // cabecalho: a caixa termina ate 16 px do fim da tela
// Ruido de float da mola da rolagem: em repouso ela assenta a 1e-4 px do alvo
// (976,000122 no p4v0gL). As guardas da margem segura comparam com esta
// tolerancia, mil vezes menor que um pixel, para o resto da conta nao esconder
// um aviso ou cabecalho que termina exatamente na margem; 0,2 px ja fica fora.
#define M6_MARGEM_EPS   0.001f
#define M6_BRILHO_BLUR  90.0f    // effect.blur do IVR3l (sigma 45)
#define M6_BRILHO_ALFA  0.80f
#define M6_BRILHO_LX    1.42f
#define M6_BRILHO_LY    1.22f
// Herói dividido (ad1xz/YxjSt): o painel da ficha à esquerda da fila de
// pôsteres. Os cartões começam M6_DIV_VAO depois da borda direita dele.
#define M6_DIV_PAINEL_W 756.0f
#define M6_DIV_PAINEL_H 372.0f
#define M6_DIV_VAO      36.0f

int  m6_ativo(void);
int  m6_dinamica(void);
int  m6_padrao(void);   // Padrao: hero em faixa de 528 px e sem veu de fileiras
const M6Medida *m6_medida(M6Estilo e);
M6Medida m6_medida_escala(M6Estilo e, float escala);
// O estilo M6 de uma fileira. `redonda` = pasta redonda (estiloCol),
// `pilha` = ranking empilhado, `pessoas` = fileira de pessoas.
M6Estilo m6_estilo_de(TipoFileira t, int redonda, int pilha, int pessoas, int proximos);
// Quantos slots a fileira mostra antes de rolar: a rolagem guarda pelo menos
// um cartao inteiro depois do foco (A3hG4P/J04Sv3: See all no 5o slot).
int  m6_colunas_antes_de_rolar(M6Estilo e);
int  m6_colunas_antes_de_rolar_escala(M6Estilo e, float escala);

// --- camadas de fundo (efeitos-fundo.md §2 e §3) ---------------------------
void m6_hero_veus(GfxRect hero);     // veu lateral (270°) + veu base (180°)
void m6_veu_fileiras(void);
void m6_veu_dinamica(float y, float alfa);          // Moderna: 0,420 1920x660 (Ri2qY)

// --- cabecalho (pdPvm / XsfgY) ---------------------------------------------
// `contador` NULL = sem contador. `focado`: pilula $flow00-media-label-scrim.
// `extra` (Linha do tempo): o ano do foco, a esquerda do contador.
void m6_cabecalho(float y, const char *titulo, const char *contador, int focado,
                  const char *extra, float alfa);

// --- foco (IVR3l, FQ7C7) ---------------------------------------------------
// O brilho: elipse de 142% x 122% da CAPA em foco, centrada nela, com a arte
// `tex` desfocada. Chame ANTES dos cartoes da fileira (os vizinhos o cobrem).
void m6_brilho(GfxRect capa, GLuint tex, float texAsp, float alfa);
void m6_brilho_estavel(GfxRect capa, GfxRect capaFoco, GLuint tex, float texAsp, float alfa);
// Sombra do cartao: repouso 0,12/28, foco 0,18/40, interpolada por `f`.
void m6_sombra(GfxRect capa, float raio, float f, float alfa);

// --- cartoes ---------------------------------------------------------------
typedef struct {
  M6Estilo estilo;
  const CatItem *item;     // NULL no See all e nos grupos sem item
  GfxRect r;               // o cartao inteiro neste quadro
  float f;                 // foco 0..1 (mola)
  GLuint arte; float arteAsp;
  GLuint logo; float logoAsp; int logoEscuro;
  // See all
  int verTudo; int verTudoN;
  // Top 10 / empilhado
  int rank, rankFim;
  GLuint pilha[3]; float pilhaAsp[3];
  // Linha do tempo: ano do cartao e se ele inaugura um ano (rotulo)
  int ano, anoRotulo;
  // Pessoas / pastas: nome
  const char *nome;
  // Proximos: quando ("Novo · sex"); Continuar assistindo: a estreia
  // ("Estreia 20 dez") no selo, no lugar do tempo que falta.
  const char *quando;
  float alfa;
  // Trailer no cartao (modo No card): o fade dele e o retangulo do video em
  // px de tela. Com trailer > 0 e video valido, a capa recebe o furo e sai
  // com 1 - trailer. Um video vazio (w <= 0 ou h <= 0) preserva a capa inteira e opaca.
  float trailer;
  GfxRect video;
} M6Cartao;
// A capa (a parte da arte) de um cartao: Top 10 e Linha tem rotulo abaixo.
GfxRect m6_capa(M6Estilo e, GfxRect cartao, float f);
// A caixa do brilho, ja crescida, a partir da capa em foco.
GfxRect m6_caixa_brilho(GfxRect capa);
void m6_cartao(const M6Cartao *k);

// --- herói dividido: o painel da ficha (RGHxg) -------------------------------
// Desenhado uma vez por fileira, depois dos pôsteres (ele cobre o que passou
// para trás dele). `arte`/`logo` já vêm resolvidos para o item em foco.
void m6_dividido_painel(GfxRect p, const CatItem *ci, GLuint arte, float arteAsp,
                        GLuint logo, float logoAsp, int logoEscuro, float alfa);

// --- linha do tempo: o eixo dos anos ---------------------------------------
void m6_linha_eixo(float yCartoes, float alfa);
void m6_linha_eixo_escala(float yCartoes, float escala, float alfa);

// --- aviso de fim (p4v0gL / A5XOip) ----------------------------------------
// A altura do aviso como ele se desenha (as linhas medidas), nunca menos que
// M6_AVISO_H. A margem segura conta com ela (m6SobeFim e o proprio desenho).
float m6_aviso_altura(const char *linha1, const char *linha2);
// A base que o aviso DESENHA com o topo em yTopo: a altura de layout e cada
// linha com o canto encaixado na grade do drawable (txt_base_desenhada).
float m6_aviso_base(float yTopo, const char *linha1, const char *linha2);
void m6_aviso_fim(float yTopo, const char *linha1, const char *linha2, float alfa);
void m6_aviso_saida(const char *texto, float alfa);

// --- hero fixo: coluna e pager (y6BHN, z1MXH) ------------------------------
typedef struct {
  const CatItem *item;
  GLuint logo; float logoAsp; int logoEscuro;
  const char *meta;      // "Movie · Drama · Romance · 2023 · 1 h 46"
  const char *linhaContinue; // CvhTB: "CONTINUE WHERE YOU LEFT OFF · 18 MIN"
  const char *linhaSocial; // M5: "5 friends watched · latest S2E4 (Maya)"
  const char *sinopse;   // NULL: o ajuste da sinopse esta desligado
  int semNota;           // o ajuste das notas desligado: sem o selo IMDb
  int semBotao;          // M5 Moderna em foco na fileira social: sem View title
  int focoBotao;         // o foco esta no hero (acao principal)
  // TV: acoes do hero (#797). NULL preserva a pilula antiga "Ver título" sem a
  // segunda acao (harnesses e plataformas fora da TV). `acaoFoco` usa os
  // mesmos valores HERO_ACAO_* de home.c: 0 reproducao, 1 biblioteca.
  const char *rotuloPlay, *rotuloLista;
  int playIcone, acaoFoco;
  float alfa, base;      // limite inferior da coluna, antes do cabecalho
} M6Hero;
void m6_hero_coluna(const M6Hero *h);
void m6_pager(int n, int atual, float alfa, float y);
// Arte do hero em cover no retangulo do layout (tela inteira ou faixa).
GfxRect m6_hero_rect(void);

// --- ponte M5 (fileira social, amigosfil.c <-> home.c) -----------------------
typedef struct {
  int  (*carregando)(void);
  int  (*sem_atividade)(void);
  const char *(*titulo_fileira)(void);
  void (*linha_hero)(char *dst, size_t tam);
  float (*altura_total)(int dinamica);
  int  (*ancora_foco)(GfxRect *out);
  const char *(*arte_foco)(void);
  int  (*cartao_foco_por_cima)(void);
} M6SocialPonte;
void m6_social_vincular(const M6SocialPonte *p);
int  m6_social_carregando(void);
int  m6_social_sem_atividade(void);
const char *m6_social_titulo_fileira(void);
void m6_social_linha_hero(char *dst, size_t tam);
float m6_social_altura_total(int dinamica);
int  m6_social_ancora_foco(GfxRect *out);
const char *m6_social_arte_foco(void);
int  m6_social_cartao_foco_por_cima(void);
void ajustes_previa_amigos_estilo(int estilo, int salvar);
unsigned ajustes_amigos_estilo_rev(void);

#endif
