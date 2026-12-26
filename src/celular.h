// DIGITAR PELO CELULAR: um servidor HTTP minimo, na LAN, enquanto o cartao do
// botao do celular (celbotao.c) esta aberto — em qualquer campo de texto.
//
// POR QUE EXISTE (pedido do dono, 02/10/2026): a chave do Seekr tem 64
// caracteres, e digitar 64 simbolos de a-zA-Z0-9_- no D-pad e a pior parte de
// configurar o app. A modal mostra um QR com http://<ip-da-TV>:<porta>/<token>;
// o celular abre uma pagina com um campo grande, a pessoa cola e envia, e o
// texto entra no campo da modal pelo mesmo caminho do teclado do sistema (valor
// inteiro, filtrado pelo alfabeto do campo).
//
// SEGURANCA (o texto e chave de API na maioria dos campos):
//   - token aleatorio de /dev/urandom, de uso unico: o primeiro POST valido
//     consome o token e o servidor fecha;
//   - expira em CEL_VALIDADE_S ou quando o cartao fecha (celular_fechar);
//   - so a pagina (GET) e o envio (POST) no caminho exato do token; o resto e
//     404, e CEL_ERROS_MAX caminhos errados derrubam o servidor (adivinhar o
//     token custaria 2^39 tentativas, nao 30);
//   - corpo de no maximo CEL_CORPO_MAX bytes, Content-Length obrigatorio;
//   - Host tem de ser o endereco que o QR mostra (ou 127.0.0.1), e um Origin,
//     se vier, tem de ser o mesmo: sem CORS, e sem DNS rebinding;
//   - nada sai da TV: o servidor so responde, nunca chama ninguem;
//   - o texto recebido NUNCA vai para o log — so "recebido N bytes".
//
// PLATAFORMAS: sockets POSIX (LG webOS, Samsung .tpk, Android, Mac). No .wgt
// (Emscripten) o navegador nao escuta socket: celular_disponivel() = 0 e a
// modal fica como era (sem painel).
//   MEDIDO (02/10/2026): Mac (curl + Chrome) e Android na TCL (APK de release,
//   curl do Mac para a TV: pagina 200, envio entregue ao campo, servidor fecha
//   com o Voltar).
//   NAO MEDIDO: LG (o jail ou o firewall do webOS podem barrar conexao de fora
//   em porta alta; o proxy de TS so escuta em 127.0.0.1) e Samsung .tpk (tem
//   privilegio internet; escuta nao testada). O log diz: "[celular] servidor no
//   ar" = bind/listen deram certo; "[celular] pagina aberta" = o celular chegou.
//   Se a TV nao deixar entrar, o painel aparece mas o celular nao abre a pagina.
#ifndef NV_CELULAR_H
#define NV_CELULAR_H
#include <stddef.h>

#ifndef CEL_VALIDADE_S
#define CEL_VALIDADE_S 300
#endif
// Diagnostico: o endereco fica de pe enquanto o cartao esta aberto, ate isto.
#ifndef CEL_VALIDADE_RELATORIO_S
#define CEL_VALIDADE_RELATORIO_S 1800
#endif
// Porta fixa do diagnostico (endereco de favorito no computador).
#define CEL_RELATORIO_PORTA 47801
#define CEL_DIGITAR_PORTA    47802
#define CEL_CORPO_MAX  4096
#define CEL_ERROS_MAX  30

enum { CEL_PARADO = 0, CEL_ESPERANDO, CEL_RECEBIDO, CEL_EXPIROU, CEL_FALHOU };

int  celular_disponivel(void);
// Quantos segundos o endereco aberto ainda vale (0 = nenhum).
int  celular_restante_s(void);
// Sobe o servidor com um token novo. `titulo` (ja traduzido ou nao: passa por
// i18n aqui) vai para o cabecalho da pagina. 1 = no ar; 0 = sem rede/sem IP.
// Thread do app (usa i18n).
int  celular_abrir(const char *titulo);
int  celular_abrir_digitar(const char *titulo);
/* Read-only sanitized snapshot. GET/HEAD only; same expiring LAN token. */
int celular_abrir_relatorio(const char *snapshot);
/* Diagnostics only: reuse this token (8 symbols of the token alphabet) and try
 * this port first, so the address stays the same between openings. Invalid
 * token = a random one per opening; port 0 = system port. */
void celular_relatorio_fixo(const char *token, int porta);
/* A fresh random token (for the caller to save). 1 = ok. */
int  celular_gerar_token(char *dst, size_t n);
// Share one HTTP(S) destination through the same expiring LAN token.
int  celular_abrir_link(const char *titulo, const char *destino);
/* Optional HTML for the next pairing only; same token/Host/Origin/expiry and
 * single-use POST. Form action must remain empty (the current token URL). */
int celular_abrir_pagina(const char *titulo, const char *html, const char *enviado);
/* Guided setup session: same token/Host/Origin/expiry pairing, but the server
 * stays up after each POST so the page can poll GET /<token>/s (a short app-set
 * status, never credentials) and send the next step. Ends on celular_fechar()
 * or the same expiry. */
int  celular_abrir_sessao(const char *titulo, const char *html);
/* For the NEXT celular_abrir_sessao only: lifetime in seconds (0 = the usual
 * CEL_VALIDADE_S) and whether its page may load https images (CSP img-src
 * https:; Referrer-Policy stays same-origin, so the image host never sees the
 * token). Every other opening keeps default-src 'none'. */
void celular_sessao_opcoes(int validade_s, int imagens);
// Sala: a pagina usa este atributo no <html> e envia ?r=N no POST e no
// GET /s. A primeira rodada e 0. Rodadas antigas recebem HTTP 410.
#define CEL_SESSAO_RODADA "data-rodada=\"0000000000\""
// Thread do app. Troca pagina e estado juntos, descartando o pedido pendente.
// Preserva URL e validade. 0 se inativa ou se algum texto faltar/nao couber.
int celular_sessao_renovar(const char *pagina, const char *estado);
// 1 se a sessao continua ativa no mesmo IPv4 anunciado no QR.
int celular_sessao_rede(void);
int celular_sessao_ip_mudou(void);
void celular_status(const char *s);
void celular_fechar(void);
int  celular_estado(void);
// A valid session page or status request reached this TV; reset on close.
int  celular_conectado(void);
// http://<ip>:<porta>/<token>, ou "" fora do ar.
const char *celular_url(void);
/* Why the last opening failed ("" after a success): short, technical, English. */
const char *celular_motivo(void);
// 1 UMA VEZ, quando o texto chegou (ja sem espacos nas pontas). `dst` recebe
// ate n-1 bytes.
int  celular_pegar(char *dst, size_t n);
// Entrega unica de chave BYOK: indisponivel sem identidade TLS confiavel.
int  celular_segredo_disponivel(void);
int  celular_abrir_segredo(const char *titulo);
void celular_teste_validade_s(int segundos);
// 1 quando o endereco vencido/bloqueado/sem rede pode ser trocado por outro
// (e ja o marca); 0 quando algo foi recebido ou ainda esta no ar.
int  celular_reivindicar_regen(void);

// --- testes ---
int  celular_porta(void);
#endif
