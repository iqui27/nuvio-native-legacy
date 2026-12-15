// SESSAO: A SALA DECIDE PELO CELULAR — a tela da TV e a pagina do celular.
//
// PRIMEIRA ETAPA (pesquisa de mercado 4.6): tudo na REDE LOCAL. A TV sobe o
// servidor de celular.h (o mesmo de "Digitar pelo celular": token no endereco,
// Host/Origin conferidos, nada sai da TV), mostra o QR, e cada celular que
// abre a pagina recebe os MESMOS cartoes. A regra (quem entrou, quem votou, o
// primeiro titulo com sim de todos) e de sala.h.
//
// O QUE A PAGINA EXPOE: so o baralho desta rodada (titulo, ano/genero curto e
// o endereco https do cartaz) e os nomes que os proprios visitantes digitaram.
// Nada da conta, do perfil, do historico ou dos add-ons. O baralho sai do
// catalogo que a Home ja mostra (filmes primeiro; series so se faltar); num
// perfil infantil so entram titulos de classificacao livre/10 anos
// (perfil_infantil_classif_ok).
//
// O QUE NAO E (ainda): sala pela internet (servidor de retransmissao), fila
// compartilhada, reacoes na tela e tocar sozinho. O vencedor abre a PAGINA do
// titulo; quem aperta Reproduzir e a pessoa.
//
// Sem servidor local (.wgt): salaui_disponivel() = 0 e a acao nao aparece.
// FIO PRINCIPAL.
#ifndef NV_SALAUI_H
#define NV_SALAUI_H
#include <SDL2/SDL.h>
#include "nv_tokens.h"

// T1 (Fluxo 07): entrada 320 ms expo (.16,1,.3,1) e saida 180 ms; reduzido 120 ms
// lineares. `s` e a FRACAO DE TEMPO (0..1) e o valor visual e uma funcao dela, o
// que mantem a reversao continua (sem salto) e sem numeros magicos 260/160.
#define SALAUI_ABRIR_MS 320.0f
#define SALAUI_SAIR_MS  ((float)NV_MOTION_EXIT_MS)
#define SALAUI_RED_MS   ((float)NV_MOTION_FADE_REDUCED_MS)
static inline float salaui_expo(float x) {
  float lo = 0.0f, hi = 1.0f, t = x;
  int i;
  if (x <= 0.0f) return 0.0f;
  if (x >= 1.0f) return 1.0f;
  for (i = 0; i < 18; i++) {
    float u = 1.0f - t, cx = 3.0f * u * u * t * .16f + 3.0f * u * t * t * .3f + t * t * t;
    if (cx < x) lo = t; else hi = t;
    t = (lo + hi) * 0.5f;
  }
  { float u = 1.0f - t;
    return 3.0f * u * u * t * 1.0f + 3.0f * u * t * t * 1.0f + t * t * t; }
}
static inline float salaui_entrada_passo(float s, int aberta, float dtMs, int reduzido) {
  float dur = reduzido ? SALAUI_RED_MS : (aberta ? SALAUI_ABRIR_MS : SALAUI_SAIR_MS);
  float passo = dtMs / dur;
  if (aberta) { s += passo; return s > 1.0f ? 1.0f : s; }
  s -= passo;
  return s < 0.0f ? 0.0f : s;
}
static inline float salaui_entrada_valor(float s, int reduzido) { return reduzido ? s : salaui_expo(s); }

int  salaui_disponivel(void);
void salaui_abrir(void);
void salaui_fechar(void);
int  salaui_aberta(void);
int  salaui_evento(const SDL_Event *e);     // 1 = consumiu
void salaui_atualizar(float dt);
void salaui_desenhar(void);
// O titulo vencedor, 1 UMA VEZ depois do OK: o app abre a pagina dele.
int  salaui_pediu_titulo(char *imdb, size_t n);
#endif
