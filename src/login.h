// Tela de login [spec] (Fluxo 00, Lote 1): cartao central de vidro sobre os
// veus, em tres modos — sem servidor, QR (com a coluna do codigo remoto) e
// e-mail e senha (os campos abrem a modal do teclado.h).
//
// Ela e a PRIMEIRA tela do app quando nao ha conta, e cobre tudo. O QR e o
// caminho principal; o e-mail e a opcao para quem nao tem outro aparelho.
#ifndef NV_LOGIN_H
#define NV_LOGIN_H
#include <SDL2/SDL.h>
#include "sessao.h"
#include "gfx.h"

// Pasta da arte. Na TV o véu de reserva é gerado pelo mesmo renderizador dos perfis.
// O JPEG de login continua disponível nos demais layouts e no fundo legado.
void login_recursos(const char *dirArte);
// Desenha o fundo das listras na tela inteira (carrega no primeiro uso).
// 0 quando o arquivo nao existe; quem chama desenha o proprio fundo.
// Usado tambem pela escolha de perfil com o mural desligado.
int  login_fundo_desenhar(float alfa);
// Solta a textura do fundo; chamado quando a pessoa passa do login e da
// escolha de perfil.
void login_soltar(void);
// Peças do fundo [spec] reaproveitadas pelo Começar (Fluxo 00, Lote 3): o shader
// dos véus (arte estática no fallback) com halo e vinheta, o logo 64x64 em (64,52) e o painel de vidro
// (sombra, backdrop desfocado, $glass-modal ou $glass-solid no fallback, fio
// $glass-divider). `raio` em px.
void login_fundo_spec_desenhar(float alfa);
void login_fundo_tom(float alfa, float tom);
void login_logo_desenhar(float alfa);
// A mesma arte com o enquadramento do Pencil durante a entrada dos perfis.
void login_logo_desenhar_em(GfxRect r, float alfa);
void login_vidro_desenhar(GfxRect r, float raio, float alfa, float sombra);
void login_boot_iniciar(void);
void login_iniciar(void);
void login_evento(const SDL_Event *e);
void login_atualizar(float dt, Uint32 agora);
void login_desenhar(Uint32 agora);

// Primeira abertura da TV. Ative depois de login_iniciar() e continue chamando
// login_atualizar() por quadro. Enquanto painel() for 1, os eventos e o desenho
// ficam com o login (inclusive quando a leitura chega sem apertar um botão).
// Voltar devolve o controle à capa. login_iniciar() desativa esta integração.
enum { LOGIN_ESTREIA_CELULAR, LOGIN_ESTREIA_EMAIL, LOGIN_ESTREIA_CODIGO };
typedef struct {
  int servidor, qr, codigoAtivo, segundos;
  SesEstado estado;
  // Textos do quadro atual. codigo já vem formatado e fica vazio fora do
  // prazo. codigoAtivo indica suporte, segundos fica em -1 sem prazo conhecido.
  const char *codigo, *pagina, *status;
} LoginEstreia;
void login_estreia_ativar(int sim);
int login_estreia_abrir(int entrada);
int login_estreia_painel(void);
LoginEstreia login_estreia_dados(void);
// r cobre só os módulos. O papel branco e a margem ficam a cargo da capa.
int login_estreia_qr(GfxRect r, float alfa);

// 1 quando a tela terminou o trabalho dela (ha sessao) e o app deve seguir.
int  login_concluido(void);
void login_permitir_voltar(int sim);
int  login_pediu_voltar(void);
// O roteador instala a rota local antes de oferecer o D65. A chegada ao
// destino é confirmada só depois da saída da tela de login.
void login_convidado_habilitar(int ligado);
int login_convidado_concluido(void);
int login_upgrade_abrir(void);
int login_upgrade_dispensado(void);

#ifdef AJUSTES_TESTE
// Estado injetado: o harness (tests/fluxo00_lote1_shot.c) e o teste logico
// (tests/fluxo00_lote1.c) desenham e dirigem a tela pela funcao de producao
// sem servidor. NULL volta as chamadas reais.
typedef struct {
  int nuvem;
  SesEstado estado;
  const char *url, *codigo, *pagina, *erro, *erroEmail;
  SesQrMotivo motivo;
  int codigoFalhou, semColuna;
  SesEmailErro classe;
  int convidado, d64Restante;
  const char *codigoD64;
  int semCodigo, segundosCodigo;
} LoginTeste;
void login_teste_estado(const LoginTeste *t);
void login_teste_campos(const char *email, const char *senha);
void login_teste_renovando(int r);
int  login_teste_contador(const char *nome);
int  login_teste_modo_email(void);
const char *login_teste_codigo_mostrado(void);
const char *login_teste_foco(void);
typedef struct {
  float entradaTempo, painelW, painelH, painelAlvoW, painelAlvoH;
  float troca, codigoOp, codigoChegada, pulso, sucessoTempo, saida;
  float col[3], bordaH, bordaV;
} LoginMotionTeste;
void login_teste_motion(LoginMotionTeste *m);
#endif

#endif
