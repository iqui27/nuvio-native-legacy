// A conta: tokens em disco, login de TV por codigo, renovacao e saida.
//
// Este e o modulo que troca os arquivos de segredo do dono (art/trakt.txt,
// art/addons.txt) por uma sessao de verdade. Enquanto ele nao existir, o .ipk
// nao pode ser distribuido: ele entrega o token Trakt e as chaves de debrid de
// quem o montou.
//
// FLUXO, lido de js/core/auth/qrLoginService.js. Nao e o login por e-mail e
// senha do web, e nao por preferencia: o teclado do busca.c so tem "a-z0-9",
// sem maiuscula, sem "@" e sem ponto. Um e-mail nao e digitavel neste app hoje.
//   1. sessao ANONIMA (POST /auth/v1/signup; se recusar, /auth/v1/token?
//      grant_type=anonymous). Sem ela o servidor responde 401 as duas RPC
//      seguintes.
//   2. start_tv_login_session -> devolve um CODIGO.
//   3. a pessoa abre a URL no celular e digita o codigo.
//   4. poll_tv_login_session ate autorizar.
//   5. /functions/v1/tv-logins-exchange -> access_token + refresh_token.
//
// O passo 1 e o que mais surpreende: parece que o login comeca do zero, mas a
// TV ja precisa estar autenticada como ALGUEM para pedir um codigo.
#ifndef NV_SESSAO_H
#define NV_SESSAO_H

#include <stddef.h>

typedef enum {
  SES_DESLOGADO = 0,
  SES_PEDINDO,      // buscando codigo
  SES_AGUARDANDO,   // codigo na tela, esperando a pessoa autorizar
  SES_TROCANDO,     // autorizado, trocando pelo token
  SES_LOGADO,
  SES_ERRO,
  SES_EMAIL,        // login por e-mail e senha em andamento (#216)
  SES_ESCANEADO,    // QR lido, espera confirmação no outro aparelho
  SES_CONVIDADO_PEDINDO, SES_CONVIDADO
} SesEstado;

// Carrega a sessao gravada, se houver. Chamar depois de dados_iniciar e
// nuvem_configurar.
void sessao_iniciar(void);

SesEstado   sessao_estado(void);
int         sessao_logada(void);          // 1 so com sessao de USUARIO
int         sessao_convidado(void);       // 1 so com sessao convidado D65 ativa
const char *sessao_codigo(void);          // codigo a exibir; "" fora do fluxo
const char *sessao_url_login(void);       // URL a exibir
const char *sessao_erro(void);            // ultima falha, para a tela mostrar
// os tres numeros da ultima sonda TLS do login (#737): bundle, sistema, semca
// (a ordem de rede_sonda_tls). 0 quando ainda nao ha resultado nesta falha.
int         sessao_sonda_tls(int r3[3]);
const char *sessao_usuario(void);         // `sub` do JWT; "" quando deslogado

// TOKEN DE ACESSO CRU, para quem precisa se autenticar em um servidor que NAO
// e o Supabase do Nuvio. Hoje so o servico de recomendacoes (recomenda.c), que
// manda `Authorization: Bearer <isto>` e pergunta ao proprio Supabase de quem
// e — e por isso ele precisa do token e nao do `sub`.
//
// Devolve "" quando nao ha sessao de USUARIO: uma sessao anonima (ver o passo 1
// do fluxo acima) tem token e nao tem dono, e mandar aquele token a outro
// servidor criaria uma "pessoa" nova a cada arranque. Quem chama nunca deve
// gravar o valor em disco nem em log.
//
// COPIA, nao ponteiro (#203): o token e reescrito pela renovacao em outro fio
// (sync, contapend, visto...), e quem lia o buffer interno enquanto ele era
// trocado podia mandar um JWT pela metade. Copia o token para dst (n bytes,
// 3000 bastam) sob a trava da sessao; devolve 1 quando ha token de USUARIO,
// 0 (e dst = "") quando nao ha. O antigo sessao_token() saiu de proposito:
// nao ha como devolver ponteiro para um buffer que outro fio reescreve.
int sessao_token_copiar(char *dst, size_t n);
// Local immutable identity for queued actions. Never refreshes or performs HTTP.
int sessao_identidade_local_copiar(char *usuario, size_t nUsuario, char *jwt, size_t nJwt);
// Token vencido (ou a 60 s de vencer) NAO sai: a copia renova antes, uma vez,
// pela mesma renovacao unica do 401. Renovacao falha (servidor fora, sem
// refresh token, recusa) = 0 e dst = "": nada vai ao Worker.
// Worker recusou com 401 o token `tok` que mandamos: renova UMA vez, se ainda
// for o token da sessao. Quem ja trocou o token nao renova de novo.
void sessao_token_recusado(const char *tok);

// Comeca o fluxo de login num fio proprio (as chamadas bloqueiam). Idempotente
// enquanto um fluxo estiver em andamento.
void sessao_login_comecar(void);

// Faz um passo do fluxo. Chamar uma vez por quadro; nao bloqueia. E aqui que o
// poll e reagendado — nao existe temporizador escondido dentro do modulo.
void sessao_passo(unsigned agoraMs);

void sessao_cancelar(void);

// LOGIN POR E-MAIL E SENHA (#216), o mesmo do app web (authManager.js
// signInWithEmail): POST /auth/v1/token?grant_type=password com a chave
// anonima. A sessao sai gravada IGUAL a do QR (sessao.txt). Interrompe o
// fluxo do QR. Nao bloqueia: o resultado aparece em sessao_estado() (LOGADO)
// ou em sessao_erro_email() quando volta a DESLOGADO. Email, senha e token
// NUNCA vao para o log; as copias internas sao apagadas logo depois do pedido.
void sessao_login_email(const char *email, const char *senha);
// Ultima falha do login por e-mail, ja traduzida; "" sem falha.
const char *sessao_erro_email(void);

// O TIPO da ultima falha do e-mail, para a tela escolher icone e foco (Fluxo
// 00, Lote 1): senha errada volta para Password; servidor, limite, e-mail nao
// confirmado e recusa HTTP vao para Sign in.
typedef enum {
  SES_EMAIL_ERRO_NENHUM = 0,
  SES_EMAIL_ERRO_CREDENCIAL,
  SES_EMAIL_ERRO_SERVIDOR,
  SES_EMAIL_ERRO_LIMITE,
  SES_EMAIL_ERRO_NAO_CONFIRMADO,
  SES_EMAIL_ERRO_RECUSA
} SesEmailErro;
SesEmailErro sessao_erro_email_classe(void);
// Puro: a mesma regra de sessao_email_erro_de, devolvendo o tipo.
SesEmailErro sessao_email_erro_classe_de(int status, const char *corpo);
// Back durante "Entrando…": o pedido guardado some; o que ja esta em voo
// volta e e descartado (nem tokens, nem erro). O estado cai para DESLOGADO.
void sessao_login_email_cancelar(void);
// TRANSICOES REAIS DA TELA DE LOGIN (Fluxo 00, Lote 1). QR -> formulario do
// e-mail: a tentativa QR acaba sob a trava (pedido, poll e troca no ar nao
// publicam sessao enquanto a pessoa digita). Formulario -> QR: o e-mail em voo
// e cancelado e uma tentativa QR NOVA comeca (geracao e codigo novos).
void sessao_login_ui_email(void);
// Cria/reusa a sessão anônima. O roteador deve tratar SES_CONVIDADO como uso
// local e manter sessao_logada() reservado a contas autenticadas.
void sessao_convidado_comecar(void);
void sessao_convidado_cancelar(void);
void sessao_login_ui_qr(void);
// Relogio monotonico (ms) do PRAZO da tentativa QR, conferido pelos fios no
// instante da resposta. So testes trocam; NULL volta ao CLOCK_MONOTONIC.
void sessao_teste_relogio(unsigned (*relogio)(void));
// Por que o QR esta em SES_ERRO (SES_QR_OK fora de SES_ERRO). O vencimento
// local (LOGIN_LIMITE_MS) e o do servidor (poll "expired"/"cancelled") sao
// "expirou"; rede e recusa sao "nao consegui falar com o servidor".
typedef enum {
  SES_QR_OK = 0,
  SES_QR_EXPIRADO_LOCAL,
  SES_QR_EXPIRADO_REMOTO,
  SES_QR_REDE,
  SES_QR_RECUSA
} SesQrMotivo;
SesQrMotivo sessao_qr_motivo(void);
// 1 quando o SES_ERRO atual e o codigo do QR que venceu (aqui ou no servidor).
int sessao_qr_expirou(void);

// Puro, para tests/sessao_email.c: a frase da tela para uma resposta de erro
// do /auth/v1/token (status + corpo). Escreve em dst.
void sessao_email_erro_de(int status, const char *corpo, char *dst, unsigned tam);

// Apaga tokens do disco e da memoria. Depois disto o app volta a nao ter conta
// nenhuma — e e isso que o usuario espera de "sair".
void sessao_sair(void);

// RPC AUTENTICADA como o usuario. Devolve o corpo (free pelo chamador) ou NULL.
// Em 401 renova o token e repete UMA vez; se a renovacao for RECUSADA (4xx), a
// sessao cai para SES_DESLOGADO em vez de ficar num limbo em que o app parece logado e
// nada sincroniza. BLOQUEIA — chamar de um fio de sync, nunca do laco de
// desenho. Seguro de varios fios ao mesmo tempo (#203): a renovacao e unica —
// quem leva 401 com um token que outro fio ja trocou so repete com o novo, e
// quem chega durante uma renovacao espera o resultado dela.
char *sessao_rpc(const char *funcao, const char *corpoJson, int *status);

// Mesma coisa para /functions/v1/<nome>.
char *sessao_funcao(const char *nome, const char *corpoJson, int *status);

// LEITURA de tabela como o usuario. Existe porque nem toda superficie tem RPC:
// a lista de addons so sai da tabela `addons`, e ler com a chave anonima
// devolve 401 "permission denied for table addons" — o RLS precisa do token de
// quem esta pedindo para saber quais linhas sao dele.
char *sessao_tabela(const char *tabela, const char *consulta, int *status);

#endif
