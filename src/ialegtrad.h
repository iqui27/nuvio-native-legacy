#ifndef NV_IALEGTRAD_H
#define NV_IALEGTRAD_H

// IALEGTRAD — traducao experimental de legendas na segunda faixa (etapa
// posterior do plano IA-via-worker). Ingles -> pt-BR, blocos curtos a frente
// do video, fila cancelada em saltos e trocas, texto recolocado nos tempos
// originais. Consentimento ESPECIFICO desligado por padrao: sem ele nada
// alimenta o driver e nenhuma fala sai do aparelho.
//
// A segunda faixa so e usada SE ESTIVER LIVRE (legenda2 NENHUMA); a faixa
// principal e a escolha da pessoa continuam intactas — isto e um acrescimo
// experimental, nunca uma substituicao. Cue sem traducao pronta a tempo
// mostra o ORIGINAL: o documento montado nunca deixa buraco.

/* Alimenta o corpo da legenda principal recem-carregada (SRT/VTT; ASS fica
 * fora nesta etapa — o worker piloto e en->pt-BR em texto simples). So age
 * com consentimento ligado; idioma declarado da faixa tem de ser ingles. */
void ialegtrad_alimentar(const char *corpo, const char *idiomaFaixa, double duracaoSeg);

/* Batida de reproducao: informa a posicao atual. O driver dispara janelas a
 * frente e publica/atualiza a segunda faixa quando ha novidade. Chamar uma
 * vez por quadro e barato: tudo pesado roda fora deste fio. */
void ialegtrad_quadro(double posSeg);

/* Salto ou troca de episodio/faixa: cancela a fila e o que esta a caminho. */
void ialegtrad_invalidar(void);

/* Desliga tudo (fim da reproducao). */
void ialegtrad_encerrar(void);

/* ---- internals de teste: o produto usa legenda2 e ialegenda de verdade -- */
typedef struct {
  int cuesTotal;        // cues reconhecidos no corpo alimentado
  int cuesTraduzidos;   // com traducao aplicada no documento publicado
  int publicacoes;      // quantas vezes a segunda faixa foi (re)publicada
  int pedidos;          // janelas enviadas ao worker
} IaLegTradStats;
void ialegtrad_stats(IaLegTradStats *s);

#endif
