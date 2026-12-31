#ifndef NV_PONTOFALAS_H
#define NV_PONTOFALAS_H
#include "legref.h"
#include "pontoleg.h"
/* A LINHA DE FALAS da fonte que toca e o ponto na fonte nova. So tempos, so em
 * memoria. Ainda nao esta ligado ao player. Todas as funcoes sao do MESMO fio
 * (o do laco); a leitura (legref) e a conta (pontoleg) rodam em fios proprios.
 *
 * ORDEM DAS CHAMADAS
 *  a cada abertura de titulo  pontofalas_contexto
 *  a cada quadro              pontofalas_passo, com a fonte aberta, tambem em
 *                             pausa (estavel = 0): e ele que solta a leitura
 *  troca (automatica/manual)  1. pontofalas_trocar, ANTES de parar ou fechar
 *                             2. o player troca url e cabecalhos
 *                             3. pontofalas_ler_nova
 *                             4. pontofalas_resolver, com a duracao nova
 *                             5. pontofalas_consultar a cada quadro
 *  busca, pausa, Voltar       pontofalas_cancelar
 *  fonte fechada sem escolha  pontofalas_fechar_fonte
 *  encerrar sem troca         pontofalas_limpar
 *  saida do app               pontofalas_destruir */

/* Condicoes informadas pelo chamador. */
enum {
  PF_CANAL = 1u << 0, PF_PARTES = 1u << 1, PF_JUNTOS = 1u << 2,
  PF_CONEXAO_UNICA = 1u << 3, PF_P2P = 1u << 4, PF_DO_INICIO = 1u << 5,
  PF_RENOVACAO = 1u << 6,       /* mesmo arquivo: a linha continua */
  /* Nao recusa: a fonte que caiu nem usou o ponto (recusou e caiu antes de
   * 30 s); o ponto ainda e o da anterior, e a linha dela fica. */
  PF_PONTO_DA_ANTERIOR = 1u << 7
};

typedef struct {
  LegRefLer ler; void *lerU;                  /* NULL = HTTP */
  unsigned long long (*agoraMs)(void *u);     /* NULL = relogio monotonico */
  void (*registrar)(void *u, const char *linha); /* NULL = stderr */
  void *u;                                    /* de agoraMs e registrar */
} PontoFalasCfg;

typedef struct {
  const char *url;    /* da fonte que toca */
  const char *idioma; /* preferido; NULL = qualquer */
  double folga;       /* s de video a frente; < 0 = desconhecida */
  int estavel;        /* imagem andando */
  int buscando;       /* busca em curso */
  unsigned condicoes; /* PF_* */
} PontoFalasPasso;

typedef enum { PF_NADA, PF_ESPERANDO, PF_CASOU, PF_NAO_CASOU } PontoFalasEstado;
typedef enum {
  PF_OK,
  PF_NAO_SE_APLICA,   /* ver `condicoes` */
  PF_PONTO_CEDO,      /* ate 120 s */
  PF_MESMA_DURACAO,   /* ate 2 s de diferenca: mesmo segundo, sem espera */
  PF_SEM_DURACAO,
  PF_SEM_LINHA,       /* a fonte antiga nao tem linha */
  PF_SEM_LINHA_NOVA,
  PF_SEM_CASAMENTO,   /* ver `motor` */
  PF_PRAZO,
  PF_CANCELADO        /* so no registro */
} PontoFalasMotivo;

typedef struct {
  PontoFalasEstado estado;
  PontoFalasMotivo motivo;
  PontoLegMotivo motor;
  unsigned condicoes;  /* as que recusaram */
  double destino;      /* CASOU: s na fonte nova */
  int mudou;           /* CASOU: a cena mudou mais de 3 s: buscar o destino */
  int cabe;            /* o ponto antigo cabe na fonte nova */
} PontoFalasSaida;

typedef struct PontoFalas PontoFalas;
PontoFalas *pontofalas_criar(const PontoFalasCfg *cfg);
void pontofalas_destruir(PontoFalas *pf);
/* Outro titulo, episodio ou perfil apaga tudo. */
void pontofalas_contexto(PontoFalas *pf, const char *titulo, const char *episodio, int perfil);
void pontofalas_passo(PontoFalas *pf, const PontoFalasPasso *p);
/* Para a leitura em curso e guarda o que ja tem. */
void pontofalas_fechar_fonte(PontoFalas *pf);
/* `ponto` e `duracao`: os da fonte que sai. `externa` (ou NULL) e uma
 * referencia retida, que passa a ser do modulo, e `pontoExterna` o instante
 * nela (a conta de posicao e do chamador). So vale se nao houver linha do
 * indice, e so deve vir depois de o ajuste automatico aceitar essa legenda. */
void pontofalas_trocar(PontoFalas *pf, unsigned condicoes, double ponto, double duracao,
                       LegendaDocumento *externa, double pontoExterna);
/* 1 = leitura pedida. So depois de o player trocar os cabecalhos. */
int pontofalas_ler_nova(PontoFalas *pf, const char *url, const char *idioma, unsigned condicoes);
void pontofalas_resolver(PontoFalas *pf, double durNova);
/* CASOU e NAO_CASOU saem UMA vez; depois, NADA. */
PontoFalasSaida pontofalas_consultar(PontoFalas *pf);
void pontofalas_cancelar(PontoFalas *pf);
void pontofalas_limpar(PontoFalas *pf);
const char *pontofalas_motivo(PontoFalasMotivo m); /* estavel, para o registro */
/* Diagnostico e teste. */
int pontofalas_tem_linha(PontoFalas *pf, int anterior);
int pontofalas_calculando(PontoFalas *pf);
void pontofalas_teste_sem_linha(PontoFalas *pf); /* solta a linha propria da atual */
#endif
