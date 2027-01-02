// O ROTULO DO BOTAO PRIMARIO DO DETALHE quando nao ha episodio-alvo (filme, ou
// serie sem episodio a retomar): "Retomar" ou "Reproduzir". Puro, para o teste
// (tests/detrotulo.sh) nao precisar do desenho inteiro de detail.c.
// `concluido` e o Percentual assistido (ajustes_cw_concluido, 90 de fabrica).
#ifndef NV_DETROTULO_H
#define NV_DETROTULO_H

static inline const char *det_rotulo_primario(int progresso, int concluido) {
  // O MESMO CORTE DO PLAYER (player.c, retomarPct) e de temInicio: do
  // Percentual assistido em diante o filme esta visto e toca do comeco.
  return progresso > 0 && progresso < concluido ? "Retomar" : "Reproduzir";
}

// FLUXO 02 · LOTE 1 (hero [spec] da pagina do titulo, srj7l..rMVS2). As SEIS
// acoes do hero, na ordem FIXA da prancha: Continue · Save · Mark as watched ·
// Trailer · Rate · More. A linha pode nascer sem Trailer (titulo sem video) ou
// sem More (nada a mostrar nele); a ordem das que existem nao muda.
// JUNTOS: no Cinema B (estilo Vitrine) Assistir Juntos ocupa o lugar do
// Trailer na linha (cinema-b.md, pendencia 17). A ordem do enum e a da linha.
enum { DET_HERO_CONTINUAR = 0, DET_HERO_SALVAR, DET_HERO_ASSISTIDO,
       DET_HERO_TRAILER, DET_HERO_JUNTOS, DET_HERO_NOTA, DET_HERO_MAIS, DET_HERO_N };

// SEM WRAP NO D-PAD: anda `passo` (-1/+1) de `atual` numa linha de `n` alvos e
// para na ponta. Devolve o novo indice (o mesmo quando ja estava na ponta).
static inline int det_mover(int atual, int n, int passo) {
  int novo = atual + passo;
  if (n <= 0) return 0;
  if (novo < 0 || novo >= n) return atual < 0 ? 0 : atual >= n ? n - 1 : atual;
  return novo;
}

// O QUE O OK FAZ AO SOLTAR no hero [spec]. Segurar NV_HOLD_MS (700 ms) so tem
// sentido no PRIMARIO, onde abre as Fontes (g1Ycd); nas outras acoes o OK longo
// nao faz nada — nem a acao curta, que a pessoa nao pediu.
enum { DET_OK_NADA = 0, DET_OK_AGIR, DET_OK_FONTES };
static inline int det_ok_soltar(int primario, unsigned durMs, unsigned holdMs) {
  if (durMs >= holdMs) return primario ? DET_OK_FONTES : DET_OK_NADA;
  return DET_OK_AGIR;
}

// BUSCA DO TRAILER EM TELA CHEIA (ZnzeM): ESQ/DIR andam `passo` segundos e
// param nas pontas [0, dur]. Sem duracao conhecida (dur <= 0) fica onde esta.
static inline double det_trailer_busca(double pos, double dur, int dir, double passo) {
  double alvo;
  if (!(dur > 0.0) || pos != pos) return pos;
  alvo = pos + (dir > 0 ? passo : -passo);
  if (alvo < 0.0) alvo = 0.0;
  if (alvo > dur) alvo = dur;
  return alvo;
}

#endif
