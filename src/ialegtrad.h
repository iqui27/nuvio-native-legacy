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
// experimental, nunca uma substituicao. Uma fala ainda sem traducao fica
// somente na faixa original, sem repeti-la na segunda.

enum {
  IALEGTRAD_SEM_FAIXA = 0, // selecione uma legenda SRT/VTT em ingles
  IALEGTRAD_DISPONIVEL,    // pode iniciar o fluxo de consentimento
  IALEGTRAD_OCUPADA,       // outra segunda faixa foi selecionada
  IALEGTRAD_BLOQUEADA,     // perfil infantil ou ajustes travados
  IALEGTRAD_INDISPONIVEL,  // servico desligado ou sem servidor
  IALEGTRAD_ATIVA,         // preparando ou exibindo a traducao
  IALEGTRAD_FALHA,         // rede ou formato: repetir exige uma acao
  IALEGTRAD_COTA,          // HTTP 429: nunca insistir automaticamente
  IALEGTRAD_DESLIGADA      // o Worker declarou a traducao indisponivel
};
int ialegtrad_disponibilidade(void);

// TV, fio da UI. Depois de encerrar a selecao anterior, informar tipo e
// imdb do CatItem (NULL para canal). Aceita o id com ou sem episodio.
// A escolha persistida e independente de ATIVA e nunca concede permissoes.
// O quadro tenta retomar uma vez com a base pronta e permissoes vigentes.
void ialegtrad_serie(const char *tipo, const char *id);
int ialegtrad_serie_ligada(void);
// Companion: cobertura da janela no tempo efetivo da principal. Inclui
// silencios entre falas traduzidas e nunca devolve texto.
int ialegtrad_cobre(double posOriginal);
// Fio da UI. 1 exige as duas permissoes e usa a faixa ATUAL, sem baixar
// de novo. 0 encerra o envio e revoga a permissao de falas. Retorna sucesso.
int ialegtrad_permitir(int permitir);
// A troca de perfil ou revogacao no Farol cancela tambem o desempate.
void ialegtrad_revogar_ia(void);

/* Alimenta o corpo da legenda principal recem-carregada (SRT/VTT; ASS fica
 * fora nesta etapa — o worker piloto e en->pt-BR em texto simples). So age
 * com consentimento ligado; idioma declarado da faixa tem de ser ingles. */
void ialegtrad_alimentar(const char *corpo, const char *idiomaFaixa, double duracaoSeg);

/* Batida de reproducao. O player fornece o instante efetivo da principal
 * quando o tradutor esta ativo. posSeg e o relogio reserva da bancada.
 * NAN durante a previa de salto apenas revalida a autorizacao. */
void ialegtrad_quadro(double posSeg);

/* Salto ou troca de episodio/faixa: cancela a fila e o que esta a caminho. */
void ialegtrad_invalidar(void);

/* Desliga tudo (fim da reproducao). */
void ialegtrad_encerrar(void);

/* 0 = so da posicao atual em diante (padrao, gasta menos cota).
 * 1 = episodio inteiro: a frente no ritmo da janela e, no mesmo pedido,
 * o que ficou para tras e ainda nao foi traduzido. */
enum { IALEGTRAD_FLUXO_POSICAO = 0, IALEGTRAD_FLUXO_EPISODIO = 1 };
void ialegtrad_definir_fluxo(int fluxo);
int  ialegtrad_fluxo(void);

/* ---- internals de teste: o produto usa legenda2 e ialegenda de verdade -- */
/* Captura para a UI e os testes. O total da embutida cresce durante a leitura. */
typedef struct {
  int cuesTotal;        // cues reconhecidos no corpo alimentado
  int cuesTraduzidos;   // com traducao aplicada no documento publicado (clampado no total)
  int cuesTraduzidosBruto; // o contador SEM o clamp: traduzida sempre entra no denominador,
                           // entao bruto > total denuncia conta furada — o clamp esconderia
  int publicacoes;      // quantas vezes a segunda faixa foi (re)publicada
  int pedidos;          // janelas enviadas ao worker
} IaLegTradStats;
void ialegtrad_stats(IaLegTradStats *s);

#endif
