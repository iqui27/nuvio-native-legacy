// "ACAO FEITA" NA ILHA (pedido do dono, 03/10/2026): "toda confirmacao, tipo
// adicionado a biblioteca ou a lista, tem que aparecer na ilha do relogio; se
// clicar, mostra o que foi feito e se quer desfazer".
//
// Quem faz a acao chama ilhaacao_feita DEPOIS de gravar. A pilula diz a frase
// (com o voo da capa quando ha `thumb` e `voar`); AZUL/OK/clique nela abre o
// modal: capa + titulo, a frase, onde, e "Desfazer" (so se `desfazer` existe) e
// "Fechar" ("Ok" fora da TV). Desfazer chama a funcao com a copia do contexto e a ilha diz "Desfeito".
// Com `voltarMantem`, Voltar so recolhe o modal: a pilula continua valida e
// reabre ate vencer; escolher um botao responde o aviso de vez.
//
// SO SE OFERECE DESFAZER ONDE HA INVERSO DE VERDADE. Quem nao tem passa
// `desfazer` NULL e o modal fica so com "Ok". Ver a lista no relatorio da
// ilhasalvar/ctxmenu: Salvar/Remover da lista e Assistido/Nao assistido (sem
// posicao de retomada que se perderia) tem; Tirar de Continuar nao tem (apaga o
// ponto de retomada local e nas contas, e nao ha como restaurar).
#ifndef NV_ILHAACAO_H
#define NV_ILHAACAO_H
#include <stddef.h>
#include <SDL2/SDL.h>

typedef void (*IlhaDesfazer)(const void *ctx);

typedef struct {
  const char *icone;     // art/icones; NULL = "check"
  const char *frase;     // ja traduzida: "Salvo em Lista do Nuvio"
  const char *titulo;    // do modal: o nome do titulo ("" = sem)
  const char *onde;      // linha apagada do modal ("Lista do Nuvio"), pode ser ""
  const char *thumb;     // url da capa (voo ate a pilula; modal se `arte` vazio)
  const char *arte;      // opcional: fundo/paisagem do titulo; o modal prefere (senao o cartaz em moldura 2:3)
  int tipo;              // ILHA_ACENTO / ILHA_INFO ...
  int voar;              // 1 = a capa voa ate a pilula
  int voltarMantem;      // 1 = Voltar recolhe sem consumir; a pilula reabre ate vencer
  IlhaDesfazer desfazer; // NULL = sem Desfazer
  const void *ctx;       // copiado (ctxN bytes) para o desfazer
  size_t ctxN;
  const char *desfeito;  // ja traduzida: o aviso depois do Desfazer; NULL = "Desfeito"
  // O que a folha de 640 da TV mostra alem disso (docs/ui-direto/ILHA-FOLHA-640.md).
  // Tudo ja traduzido e opcional; as outras telas ignoram.
  const char *cab;       // a frase do cabecalho, quando a da pilula e longa; NULL = `frase`
  const char *ladrilho;  // o icone grande, sem capa; NULL = `icone`
  const char *linha;     // ao lado da capa: "2024 · Ficção científica"
  const char *fala;      // a frase que a pessoa mandou
  int vistos, total;     // progresso em segmentos
  const char *faltaTitulo, *faltaArte;   // "Falta ver": o proximo filme
  int abre;              // ILHAACAO_ABRE_*: o segundo botao, com `alvo` (imdb ou chave da caca)
  const char *alvo;
} IlhaAcao;
enum { ILHAACAO_ABRE_NADA = 0, ILHAACAO_ABRE_TITULO, ILHAACAO_ABRE_CACA };

void ilhaacao_feita(const IlhaAcao *a);
// "Detalhes" ou "Ver filmes" pedido na folha, entregue uma vez: ILHAACAO_ABRE_* e o alvo.
int  ilhaacao_pediu_abrir(char *alvo, size_t tam);
// O titulo da pagina aberta, para "Detalhes" nao levar ao mesmo lugar; "" = nenhuma,
// "*" = o player, de onde a folha nao abre nada.
void ilhaacao_pagina(const char *imdb);
// Botao do modal (1 = Desfazer quando existe; depois o de abrir; o ultimo e Fechar).
void ilhaacao_botao(int botao);
// 1 se a ultima acao postada ainda tem Desfazer a oferecer (testes).
int  ilhaacao_tem_desfazer(void);
// Solta a copia da acao anterior, sem executar Desfazer.
void ilhaacao_abrir_sessao(void);

#endif
