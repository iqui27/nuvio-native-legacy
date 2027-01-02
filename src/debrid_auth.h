#ifndef NV_DEBRID_AUTH_H
#define NV_DEBRID_AUTH_H

#include "debrid.h"
#include "qr.h"

// Vinculo de dispositivo, sem dependencia de UI. Cada objeto pertence ao
// perfil e a geracao de credencial vigentes no momento da criacao.
typedef struct DebridAuth DebridAuth;
typedef enum {
  DEBRID_AUTH_PEDINDO, DEBRID_AUTH_AGUARDANDO, DEBRID_AUTH_VINCULADO,
  DEBRID_AUTH_EXPIRADO, DEBRID_AUTH_NEGADO, DEBRID_AUTH_CANCELADO,
  DEBRID_AUTH_DESCARTADO, DEBRID_AUTH_ERRO
} DebridAuthEstado;

typedef struct {
  int servico;            // DEBRID_RD, DEBRID_AD ou DEBRID_TB
  const char *clientId;   // identificador publico inicial, obrigatorio para RD
  const char *app;        // agente AD ou nome TB; NULL usa Nuvio
  const char *baseUrl;    // NULL usa a API oficial; override para 127.0.0.1
} DebridAuthConfig;

typedef struct {
  char codigo[32], urlVerificacao[1024], urlQr[QR_MAX_BYTES + 1];
  uint64_t expiraEmMs, proximaConsultaEmMs;
} DebridAuthStatus;

typedef struct {
  int servico;
  unsigned geracao;
  char apiKey[200], refreshToken[200];
  uint64_t expiraEmMs; // validade do access token RD; 0 = sem prazo informado
} DebridAuthCredencial;

DebridAuth *debrid_auth_criar(const DebridAuthConfig *config);
// Ate uma chamada HTTP por passo. Usar em worker e fornecer tempo monotonic
// em ms, no mesmo relogio que o chamador usa para reagendar. Sem sleeps.
DebridAuthEstado debrid_auth_passo(DebridAuth *auth, uint64_t agoraMs);
DebridAuthEstado debrid_auth_status(DebridAuth *auth, DebridAuthStatus *out);
// agenda a renovacao RD no proximo passo. Usa o refresh token e as credenciais
// de cliente emitidas pelo provedor, mantidos em RAM na instancia.
int debrid_auth_renovar(DebridAuth *auth);
void debrid_auth_cancelar(DebridAuth *auth);
// Cópia sensivel para um futuro consumidor do sync: conferir tambem o pedido
// de perfil do sync e a geracao antes de publicar `api_key` para debrid:<id>.
// Nunca enviar o refresh token ao sync de chaves nem registrar a estrutura.
int debrid_auth_credencial_copiar(DebridAuth *auth, DebridAuthCredencial *out);
// Liberar depois de aguardar o retorno de quaisquer chamadas concorrentes.
void debrid_auth_liberar(DebridAuth *auth);

#endif
