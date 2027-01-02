#ifndef NV_COMPANION_H
#define NV_COMPANION_H

#include <stddef.h>
#include <stdint.h>
#include "compcofre.h"

#define COMP_TV_ID_LEN         33
#define COMP_ID_MAX            64
#define COMP_NOME_MAX          64
#define COMP_TELA_MAX          16
#define COMP_CONSULTA_MAX      160
#define COMP_TITULO_MAX        128
#define COMP_EP_MAX            48
#define COMP_IMDB_MAX          32
#define COMP_URL_MAX           384
#define COMP_CODIGO_MAX        16
#define COMP_SALA_COD_MAX      32
#define COMP_TRACK_MAX         48
#define COMP_AVISO_MAX         160
#define COMP_CHAMADO_SEM_RESPOSTA_MS 20000u
#define COMP_LISTA_FAIXAS      12
#define COMP_LISTA_RECENTES    6
#define COMP_SALTO_POS_S       5   /* pulo maior que isto reenvia a posicao */
#define COMP_MAX_DISPOSITIVOS  20  /* = DISPOSITIVOS_MAX do servidor */
#define COMP_MAX_CMDS          8
#define COMP_MAX_CONFS         4
#define COMP_MAX_COFRES        3
#define COMP_MAX_AVISOS        4
#define COMP_MAX_MSG_POR_QUADRO 4
#define COMP_BACKOFF_MIN_MS    1000u
#define COMP_BACKOFF_MAX_MS    30000u

#define COMP_MOTIVO_BUSCA      "chamar_busca"
#define COMP_MOTIVO_CENTRAL    "chamar_central"
#define COMP_MOTIVO_SALA       "convite_sala"
#define COMP_MOTIVO_TRAVA      "convite_trava"
#define COMP_MOTIVO_GRUPO      "chamar_grupo"
#define COMP_MOTIVO_RESENHA    "chamar_resenha"
#define COMP_MOTIVO_DIARIO     "chamar_diario"
#define COMP_MOTIVO_TEXTO      "chamar_texto"   /* um campo de texto aberto (tecladocel.c) */

typedef enum CompParEstado {
  COMP_PAR_NENHUM = 0,
  COMP_PAR_CRIANDO,
  COMP_PAR_PRONTO,
  COMP_PAR_PENDENTE,
  COMP_PAR_CONFIRMADO,
  COMP_PAR_RECUSADO,
  COMP_PAR_EXPIRADO,
  COMP_PAR_BLOQUEADO,
  COMP_PAR_ERRO,
  COMP_PAR_CONFIRMANDO    /* aguardando validação do servidor, sem acesso ainda */
} CompParEstado;

typedef enum CompCmdTipo {
  COMP_CMD_NENHUM = 0,
  COMP_CMD_PLAY,
  COMP_CMD_PAUSA,
  COMP_CMD_SEEK_REL,
  COMP_CMD_SEEK,
  COMP_CMD_LEGENDA,
  COMP_CMD_AUDIO,
  COMP_CMD_ASSISTIR,
  COMP_CMD_SALVAR,
  COMP_CMD_ABRIR_BUSCA,
  COMP_CMD_PEDIR_SALA,
  COMP_CMD_GRUPO_VOTAR,
  COMP_CMD_GRUPO_ABRIR_SALA,
  COMP_CMD_RESENHA_ATUALIZADA,
  COMP_CMD_DIARIO_ATUALIZADO
} CompCmdTipo;

typedef struct CompEstadoTela {
  char tela[COMP_TELA_MAX]; /* home|busca|player|serie|sala|escolha|pin|infantil */
  int  perfil;
  char perfilNome[COMP_NOME_MAX];
  int  emEscolha;
  int  pinAtivo;
  int  infantil;
  char consulta[COMP_CONSULTA_MAX];
  char titulo[COMP_TITULO_MAX];
  char ep[COMP_EP_MAX];
  char imdb[COMP_IMDB_MAX];
  char poster[COMP_URL_MAX];
  int  tocando;
  int  pos;
  int  dur;
  char legenda[COMP_TRACK_MAX];
  int segundaLegenda;  /* 0 desligada, 1 manual, 2 tradução. Nunca transporta as falas. */
  char audio[COMP_TRACK_MAX];
  int  trava;
  char salaId[COMP_ID_MAX];
  char salaCod[COMP_SALA_COD_MAX];
  int  salaMembros;
  int  salaMax;
  char grupoCod[COMP_CODIGO_MAX];
  char grupoFase[COMP_TELA_MAX];
  char grupoVencedor[COMP_TITULO_MAX];
  int  grupoMembros;
  int  grupoProntos;
  char resenhaImdb[COMP_IMDB_MAX];
  int  resenhaNota10;
  int  resenhaSpoiler;
  char resenhaLinkLb[COMP_URL_MAX];
  int  diarioTotal;
  /* Cor de destaque do perfil, "rrggbb"; vazio = ainda nao se sabe.
     marca = a mesma cor legivel como texto sobre o escuro. */
  char acento[8];
  char acentoTinta[8];
  char acentoMarca[8];
  int  acentoImersivo;  /* Cor de reproducao, nunca uma previa do catalogo. */
  int  salvo;
  /* Campo de texto aberto na TV; campoId 0 = nenhum. Nunca o valor digitado. */
  int  campoId;
  char campoTitulo[96];
  char campoDica[160];
  int  campoSenha;
  int  campoMax;
  /* Listas para o celular escolher; a primeira posicao vazia encerra. */
  char legendas[COMP_LISTA_FAIXAS][COMP_TRACK_MAX];
  char audios[COMP_LISTA_FAIXAS][COMP_TRACK_MAX];
  char recentes[COMP_LISTA_RECENTES][COMP_TRACK_MAX];
} CompEstadoTela;

/* Segura a cor enquanto ela anima: so sai a que ficou parada. */
#define COMP_ACENTO_ASSENTA_MS 600u
typedef struct CompAcento {
  int      temValor, temCand, perfil, modo;
  uint32_t rgb, cand, candEm;
} CompAcento;

typedef struct CompDispositivo {
  char     celId[COMP_ID_MAX];
  char     nome[COMP_NOME_MAX];
  int      escopoCasa;   /* 0 = So este perfil ("perfil"), 1 = Perfis desta TV ("casa") */
  int      perfilDono;
  int      pendente;
  int      online;
  int      visivel;
  int      pushAtivo;
  int      emFoco;
  uint32_t vistoEm;
} CompDispositivo;

typedef struct CompPareamentoInfo {
  CompParEstado estado;
  int           escopoCasa;
  char          codigo[COMP_CODIGO_MAX];
  char          url[COMP_URL_MAX];
  char          pagina[COMP_URL_MAX];
  uint32_t      expiraEpochS;
  int           restanteS;
  char          celId[COMP_ID_MAX];
  char          celNome[COMP_NOME_MAX];
  int           celEscopoCasa;
  int           celPerfilDono;
  char          erro[COMP_AVISO_MAX];
} CompPareamentoInfo;

typedef struct CompCmd {
  CompCmdTipo tipo;
  int         delta;
  int         pos;
  char        valor[COMP_CONSULTA_MAX];
  char        imdb[COMP_IMDB_MAX];
  char        salaId[COMP_ID_MAX];
  char        celId[COMP_ID_MAX];
  char        celNome[COMP_NOME_MAX];
  int         nota10;
  int         spoiler;
  int         total;
  char        linkLb[COMP_URL_MAX];
} CompCmd;

/* Envelope cifrado de um celular (compcofre.h), ainda fechado. */
typedef struct CompCofre {
  char celId[COMP_ID_MAX];
  char celNome[COMP_NOME_MAX];
  char k[COMPCOFRE_K_MAX];
  char n[COMPCOFRE_N_MAX];
  char c[COMPCOFRE_C_MAX];
} CompCofre;

typedef struct CompConfirmacao {
  char     celId[COMP_ID_MAX];
  char     celNome[COMP_NOME_MAX];
  int      escopoCasa;
  int      perfilDono;
  uint32_t parReqId;
} CompConfirmacao;

typedef struct CompPushPendente {
  int  ativo;
  char celId[COMP_ID_MAX];
  char motivo[32];
  char exceto[COMP_MAX_DISPOSITIVOS * 33 + 1]; /* celIds já avisados, por vírgula */
} CompPushPendente;

/* Pure protocol & state engine (no SDL, no network, no threads). */
typedef struct CompMotor {
  uint32_t           geracao;
  int                restrito;
  int                wsAberto;
  CompEstadoTela     estado;
  CompEstadoTela     ultimoEnv;
  int                temEnv;
  int                estadoSujo;

  int                conectados;
  char               focoCelId[COMP_ID_MAX];
  char               focoNome[COMP_NOME_MAX];

  CompDispositivo    disps[COMP_MAX_DISPOSITIVOS];
  int                nDisps;

  CompPareamentoInfo par;
  uint32_t           parExpiraMs;
  uint32_t           parReqId;

  int                temBusca;
  char               buscaPendente[COMP_CONSULTA_MAX];
  char               buscaCelNome[COMP_NOME_MAX];

  CompCmd            cmds[COMP_MAX_CMDS];
  int                cmdIni;
  int                cmdN;

  char               chave[COMPCOFRE_K_MAX];   /* publica, vai no estado */
  CompCofre          cofres[COMP_MAX_COFRES];
  int                cofreN;
  CompConfirmacao    confs[COMP_MAX_CONFS];
  int                confN;

  char               avisos[COMP_MAX_AVISOS][COMP_AVISO_MAX];
  int                avisoN;

  char               revogados[COMP_MAX_DISPOSITIVOS][COMP_ID_MAX];
  int                nRevogados;

  CompPushPendente   pushPend;
  int                chamadoId;     /* chamado urgente esperando o celular abrir */
  uint32_t           chamadosAbertos;          /* quantos celulares ja abriram um chamado */
  char               chamadoNome[COMP_NOME_MAX]; /* o ultimo deles */
  uint32_t           chamadoEm;     /* 0 = o relogio comeca no proximo quadro */

  uint32_t           backoffTentativa;
  uint32_t           backoffSemente;
  uint32_t           reconectarEmMs;
  int                aguardandoRecon;
} CompMotor;

/* Pure motor API (always compiled; usable standalone with -DCOMP_MOTOR_PURO). */
void     comp_motor_iniciar(CompMotor *m, uint32_t semente);
int      comp_motor_restrito_estado(const CompEstadoTela *st);
/* 1 = a cor `rgb` assentou e deve ser publicada. `seguir`=0 mantem a ultima
   (tema dinamico na Home: navegar nao pode virar uma mensagem por titulo).
   Trocar de perfil ou de `modo` esquece a anterior. */
int      comp_acento_assentar(CompAcento *a, int perfil, int modo, uint32_t rgb,
                              int seguir, uint32_t agora);
int      comp_motor_publicar_estado(CompMotor *m, const CompEstadoTela *st);
void     comp_motor_marcar_ws_aberto(CompMotor *m, int aberto);
int      comp_motor_gerar_estado_json(CompMotor *m, char *dst, size_t n);
int      comp_motor_gerar_decisao_json(const char *celId, int aceitar, char *dst, size_t n);
int      comp_motor_gerar_revogar_json(const char *celId, char *dst, size_t n);
int      comp_motor_gerar_chamar_json(const char *celId, const char *motivo, char *dst, size_t n);
int      comp_motor_gerar_sala_bilhete_json(const char *salaId, const char *codigoCel,
                                            const char *celId, char *dst, size_t n);
int      comp_motor_gerar_cmd_json(const CompCmd *cmd, uint32_t geracao, char *dst, size_t n);
int      comp_motor_receber_ws(CompMotor *m, const char *json, size_t len);
int      comp_motor_decidir_pareamento(CompMotor *m, const char *celId, int aceitar);
int      comp_motor_marcar_revogado(CompMotor *m, const char *celId);
void     comp_motor_aplicar_lista_rest(CompMotor *m, const CompDispositivo *lista, int n);
int      comp_motor_pegar_busca(CompMotor *m, char *dst, size_t n);
int      comp_motor_pegar_cmd(CompMotor *m, CompCmd *out);
int      comp_motor_pegar_cofre(CompMotor *m, CompCofre *out);
int      comp_motor_gerar_cofre_json(const char *celId, const char *k, const char *n,
                                     const char *c, char *dst, size_t cap);
int      comp_motor_pegar_confirmacao(CompMotor *m, CompConfirmacao *out);
int      comp_motor_pegar_aviso(CompMotor *m, char *dst, size_t n);
int      comp_motor_consumir_push(CompMotor *m, char *celId, size_t nCel,
                                  char *motivo, size_t nMot);
uint32_t comp_motor_calc_backoff_ms(CompMotor *m);
uint32_t comp_motor_agendar_reconexao(CompMotor *m, uint32_t agora);
void     comp_motor_resetar_backoff(CompMotor *m);
void     comp_motor_tick_pareamento(CompMotor *m, uint32_t agora);

#ifndef COMP_MOTOR_PURO

/* Lifecycle */
int  companion_iniciar(void);
void companion_encerrar(void);
void companion_atualizar(uint32_t agora);
int  companion_disponivel(void);
int  companion_tem_vinculo(void);  /* Inclui celular pareado que está offline. */

/* TV Context */
void companion_publicar_estado(const CompEstadoTela *st);
void companion_definir_grupo(const char *codigo, const char *fase,
                             const char *vencedor, int membros, int prontos);
void companion_definir_resenha(const char *imdb, int nota10, int spoiler,
                               const char *linkLb);
void companion_definir_diario(int total);
int  companion_tem_resenha_lb(const char *imdb);
int  companion_resenha_link_lb(const char *imdb, char *dst, size_t n);

/* Pairing & Device Management */
int  companion_iniciar_pareamento(int escopo);
void companion_cancelar_pareamento(void);
int  companion_estado_pareamento(CompPareamentoInfo *out);
int  companion_confirmar_pareamento(const char *celId, int aceitar);
void companion_recarregar_dispositivos(void);
int  companion_dispositivos(CompDispositivo *out, int max);
/* 1 = pedido enviado. O aviso e a remoção da lista aguardam a API. */
int  companion_revogar(const char *celId);
int  companion_definir_escopo(const char *celId, int casa);   // quem pode usar o aparelho

/* Actions & Watch Together bridge */
int  companion_convidar_perfil(const char *motivo, char *nome, size_t capacidade);
int  companion_chamar_celular(const char *celId, const char *motivo);
/* Conta de chamados abertos pelo celular; muda quando mais um abre. `nome` = o ultimo. */
unsigned companion_chamados_abertos(char *nome, size_t n);
int  companion_enviar_bilhete_sala(const char *salaId, const char *codigoCel, const char *celId);

/* UI Queries & Events */
int  companion_conectado_n(void);
int  companion_digitando_nome(char *dst, size_t n);
int  companion_pegar_busca(char *dst, size_t n);
int  companion_pegar_cmd(CompCmd *out);
/* O proximo pedido cifrado, ja aberto em `texto` (JSON). Quem chama apaga com
   compcofre_apagar. `de` serve para responder ao mesmo celular. */
int  companion_pegar_cofre(CompCofre *de, char *texto, size_t n);
int  companion_responder_cofre(const CompCofre *de, const char *texto);
int  companion_pegar_confirmacao(CompConfirmacao *out);
int  companion_pegar_aviso(char *dst, size_t n);

/* Auxiliary UI status helpers */
int  companion_perfil_atual_nome(char *dst, size_t n);
int  companion_carregando_dispositivos(void);

#ifdef NV_TESTE
CompMotor *companion_teste_motor(void);
int        companion_teste_ws_ativo(void);
int        companion_teste_ativo_persistido(void);
void       companion_teste_tv_id(char *dst, size_t n);
uint32_t   companion_teste_proximo_recon_ms(void);
#endif

#endif /* !COMP_MOTOR_PURO */

#endif /* NV_COMPANION_H */
