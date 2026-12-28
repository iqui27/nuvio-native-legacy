#include "login.h"
#include "boot.h"
#include "p8_veu.h"
#include "iconeapp.h"
#include "logoapp.h"
#include "sessao.h"
#include "nuvem.h"
#include "qrtex.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "fluxo00_ui.h"
#include "estreia21_ui.h"
#include "estreia21_tokens.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "sistexto.h"
#include "ponteiro.h"
#include "ajustes.h"
#include "idioma.h"
#include "botoes.h"
#include "plrui.h"
#include "parearrede.h"
#include "parear.h"
#include "tex_cache.h"
#include <SDL2/SDL_image.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// LOGIN [spec] (Fluxo 00, Lote 1). Tres modos — sem servidor, QR e e-mail —
// num CARTAO CENTRAL DE VIDRO sobre o fundo de veus em repouso (desenharArte/desenharVeus). A geometria e
// a das pranchas do Pencil (j97lS, l0neOt, P4iOpp e variantes); o que nao e
// token mora aqui, uma vez, com o id da prancha de onde foi medido.
//
// O QR e o caminho principal, e nao por gosto. MEDIDO na resposta do servidor:
// o codigo tem 32 digitos hexadecimais e a URL ~63 caracteres. Ninguem
// transcreve isso da TV para o celular sem errar — sem QR, esta tela nao
// funciona.
#define LG_CARTAO_W        834.0f   // j97lS, P4iOpp, TGcJ5: cartao estreito
#define LG_CARTAO_QR_W    1440.0f   // l0neOt, FcGTH, iRxk3: QR + coluna remota
#define LG_COL_QR_W        520.0f   // l0neOt: coluna do QR (pilula do e-mail)
#define LG_QR_MOLDURA      380.0f   // l0neOt: papel branco do QR
#define LG_NOVO_W          320.0f   // l0neOt: pilula "New code"
#define LG_CTA_H            64.0f   // todas: pilulas de acao
#define LG_ACCENT_SECUNDARIO 0xC63AA5FFu
#define LG_CAMPO_H          72.0f   // P4iOpp: caixa do campo
#define LG_MOSTRAR_H        48.0f   // BcLyM: "Show" dentro da senha
#define LG_CIRCULO          88.0f   // zUuc6: circulo do icone de estado
#define LG_ICONE_ESTADO     40.0f
#define LG_ICONE_CTA        24.0f
#define LG_LOGO             64.0f   // logo 64x64 em (64,52)
#define LG_LOGO_X           64.0f
#define LG_LOGO_Y           52.0f

#define LG_TXT(P) F00_TXT(P)
// LINE-HEIGHT "AUTO" DO PENCIL: os textos de uma linha das pranchas (kicker,
// titulo, subtitulo, rotulos) nao trazem lineHeight; a caixa e a da propria
// fonte, Inter (ascender 0,96875 + descender 0,2421875 do em). Metrica da
// fonte, nao um espaco: os $leading-flow00-* ficam com os paragrafos.
#define LG_LEAD_AUTO 1.2109375f
#define LG_CAIXA(P, lead) ((float)NV_TXT_##P##_SIZE * (lead))
#define LG_PAD  ((float)NV_SP_TV_SAFE)
#define LG_GAP  ((float)NV_SP_COLUMNS)

// LOGIN POR E-MAIL E SENHA (#216). O QR continua sendo o caminho da TV; o
// e-mail entra como opcao ao lado dele, para quem esta num celular/tablet
// Android (escanear a propria tela nao da) ou nao tem outro aparelho. Os
// campos abrem a modal do teclado (teclado.h), que no Android chama o teclado
// do sistema e na TV oferece a grade, o ditado e o celular.
enum { LG_QR = 0, LG_EMAIL, LG_CONVIDADO, LG_UPGRADE };
enum { LE_EMAIL = 0, LE_SENHA, LE_MOSTRAR, LE_ENTRAR, LE_QR, LE_N };
// Os alvos da camada do QR, pelo NOME (o indice e o do ponteiro).
enum { QF_EMAIL = 0, QF_NOVO, QF_RETRY, QF_SAIR, QF_CONVIDADO, QF_CANCELAR, QF_N };
// O que a camada do QR mostra agora (uma prancha por vista).
typedef enum {
  LV_SEM_SERVIDOR = 0, LV_PEDINDO, LV_AGUARDANDO, LV_TROCANDO, LV_PRONTO,
  LV_ERRO_REDE, LV_EXPIRADO, LV_D64, LV_ESCANEADO, LV_D64_EXPIRADO,
  LV_D65, LV_D65_PEDINDO, LV_D65_ERRO, LV_D65_UPGRADE
} LgVista;

static int modo, foco, focoQr;
static int vistaAnt = -1;
static int campoAberto = -1;
static char email[TECLADO_LONGO + 1], senha[TECLADO_LONGO + 1];
static char aviso[160];          // erro local ("preencha..."), traduzido no desenho
static float animFoco[LE_N], animFocoQr[QF_N];
static int esperando;            // pedido de e-mail saiu, resposta ainda nao veio
static int mostrarErroEmail;     // a resposta voltou com erro nesta visita ao formulario
static int senhaVisivel;         // "Mostrar" na senha (campo e modal)
static int saiu;                 // Exit sem servidor: sai UMA vez
static int permitirVoltar, pediuVoltar;
static float pulso;
static AnimBorda bordaH, bordaV;
static float entradaTempo, troca, trocaVel, painelW, painelH, painelVW, painelVH;
static float sucessoTempo;
// Arranque com sessao restaurada nao passa por login_iniciar: ja nasce liberado.
// login_iniciar zera de novo para segurar a troca ate o fim da animacao de saida.
static float saida = 1.0f;
static float codigoOp, codigoChegada, codigoVel;
static char codigoAnterior[16], codigoMostrado[16];
static int telaMotion, telaAnterior, largoMostrado, largoAntes;
static GfxRect painelAntes;
static float antesOp, tituloRecuo, tituloRecuoAntes, tituloVel, gradeVis;
static int medirPainel, somenteConteudo, vidroMotion, conteudoAntigo;
static float entradaColuna[3];
static GfxRect painelAlvo;

enum { LV_EMAIL_MOTION = LV_D65_UPGRADE + 1 };
static int convidadoHabilitado, tentouConvidado, voltaConvidado, upgradeDispensado, veioUpgrade;
static int d64Visto;
static char d64Codigo[16];
static int d64Restante;

// A capa e os painéis de acesso compartilham a tentativa de login. Só a TV
// habilita o fluxo novo, por abertura. O formulário continua sendo o do app.
static struct {
  int ativa, painel, codigo, acao, anterior;
  Uint32 focoDesde;
} lg21;
static int lg21Evento(SDL_Keycode k, int ok, int voltar);
static void lg21Mostrar(int entrada);

static float glideTempo(float t) {
  float x = NV_MOTION_GLIDE_W * fmaxf(0.0f, t);
  return 1.0f - (1.0f + x) * expf(-x);
}
static float fadeReduzido(float t) {
  return anim_clamp(t * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f);
}

// O e-mail: minusculas (o servidor compara sem caixa), digitos e o que um
// endereco usa. A senha: todo ASCII imprimivel, com espaco — e a senha que a
// pessoa criou no site, nao uma que o app escolhe.
static const char *ALFA_EMAIL = "abcdefghijklmnopqrstuvwxyz0123456789@._-+";
static const char *ALFA_SENHA =
  "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
  " .,_-@!#$%&*+=?/\\:;'\"()[]{}<>^~`|";

static void apagarTexto(char *p, size_t n) { volatile char *v = p; while (n--) *v++ = 0; }

// ESTADO INJETADO (so com AJUSTES_TESTE): o harness tests/fluxo00_lote1_shot.c
// desenha pela funcao de producao os estados que o servidor real nao reproduz
// sob demanda. Fora dos testes, LG_T e so a chamada real.
#ifdef AJUSTES_TESTE
static LoginTeste lgT;
static int lgTAtivo, lgTSaidas, lgTPedidosNovo, lgTPedidosQr, lgTPedidosEmail, lgTCancelados, lgTUiEmail, lgTUiQr;
#define LG_T(campo, real) (lgTAtivo ? (lgT.campo) : (real))
#else
#define LG_T(campo, real) (real)
#endif

static SesEstado lgEstado(void) { return LG_T(estado, sessao_estado()); }
static int lgNuvem(void) { return LG_T(nuvem, nuvem_pronta()); }
static const char *lgUrl(void) { return LG_T(url, sessao_url_login()); }
static SesQrMotivo lgMotivo(void) { return LG_T(motivo, sessao_qr_motivo()); }
static int lgExpirou(void) {
  SesQrMotivo m = lgMotivo();
  return m == SES_QR_EXPIRADO_LOCAL || m == SES_QR_EXPIRADO_REMOTO;
}
static const char *lgCodigo(void) { return LG_T(codigo, parear_rede_codigo()); }
static const char *lgPagina(void) { return LG_T(pagina, parear_rede_pagina()); }
// Quem sai da tela de espera ja apagou codigo e pagina: a vista que se despede
// continua mostrando os ultimos, senao vira coluna unica no meio da troca.
static char paginaMostrada[200];
static const char *codigoVista(void) { return conteudoAntigo ? codigoMostrado : lgCodigo(); }
static const char *paginaVista(void) { return conteudoAntigo ? paginaMostrada : lgPagina(); }
static const char *lgPaginaExibicao(void) { return paginaVista()[0] ? paginaVista() : "nuvio.app/tv"; }
static int lgConvidado(void) { return !lg21.ativa && layout_tv_ativo() && lgNuvem() && LG_T(convidado, convidadoHabilitado); }
static int lgRedeFalhou(void) { return LG_T(codigoFalhou, parear_rede_falhou()); }
static const char *lgErroEmail(void) { return LG_T(erroEmail, sessao_erro_email()); }
static SesEmailErro lgClasse(void) { return LG_T(classe, sessao_erro_email_classe()); }
static int lgLogada(void) { return LG_T(estado == SES_LOGADO, sessao_logada()); }
static int lgConcluida(void) {
  return lgLogada() || (lgConvidado() && modo == LG_CONVIDADO && lgEstado() == SES_CONVIDADO);
}
void login_convidado_habilitar(int ligado) { convidadoHabilitado = ligado; }
int login_convidado_concluido(void) { return lgConvidado() && lgEstado() == SES_CONVIDADO && saida >= 1; }
int login_upgrade_dispensado(void) { int v = upgradeDispensado; upgradeDispensado = 0; return v; }

static void lgComecar(void) {
#ifdef AJUSTES_TESTE
  if (lgTAtivo) { lgTPedidosQr++; return; }
#endif
  sessao_login_comecar();
}
static int lgRenovar(void) {
#ifdef AJUSTES_TESTE
  if (lgTAtivo) {
    lgTPedidosNovo++;
    if (lg21.ativa) { lgT.codigo = ""; lgT.codigoFalhou = 0; }
    return 1;
  }
#endif
  return parear_rede_renovar();
}
static void lgEnviarEmail(const char *e, const char *s) {
#ifdef AJUSTES_TESTE
  if (lgTAtivo) { lgTPedidosEmail++; lgT.estado = SES_EMAIL; lgT.erroEmail = ""; lgT.classe = SES_EMAIL_ERRO_NENHUM; return; }
#endif
  sessao_login_email(e, s);
}
// QR -> formulario e formulario -> QR: a sessao encerra a tentativa QR e o
// codigo remoto (parear) da tentativa velha e esquecido (geracao nova la).
static void lgUiEmail(void) {
#ifdef AJUSTES_TESTE
  if (lgTAtivo) {
    lgTUiEmail++;
    if (lg21.ativa) lgT.estado = SES_DESLOGADO;
    return;
  }
#endif
  sessao_login_ui_email();
  parear_rede_esquecer();
}
static void lgUiQr(void) {
#ifdef AJUSTES_TESTE
  if (lgTAtivo) {
    lgTUiQr++;
    if (lg21.ativa) { lgT.estado = SES_PEDINDO; lgT.motivo = SES_QR_OK; }
    return;
  }
#endif
  parear_rede_esquecer();
  sessao_login_ui_qr();
}
static void lgCancelarEmail(void) {
#ifdef AJUSTES_TESTE
  if (lgTAtivo) { lgTCancelados++; if (lgT.estado == SES_EMAIL) lgT.estado = SES_DESLOGADO; return; }
#endif
  sessao_login_email_cancelar();
}

// A COLUNA REMOTA (codigo de 6 digitos) so existe em paisagem e com espaco
// para ela ao lado da coluna do QR (em retrato a propria pessoa ja digita). O
// cartao largo encolhe ate a margem segura; a coluna direita precisa de
// LG_COL_DIR_MIN. Em 1920x1080 nada muda; 1500x1080 volta a ter o codigo.
#define LG_COL_DIR_MIN 360.0f
#define LG_COL_DIR_X (LG_COL_QR_W + 2.0f * (float)NV_SP_FLOW00_QR_COLUMNS + (float)NV_BORDER_FLOW00_HAIRLINE)
static float lgCartaoLargoW(float telaW) {
  float w = telaW - 2.0f * LG_PAD;
  return w < LG_CARTAO_QR_W ? w : LG_CARTAO_QR_W;
}
static int lgColunaCabe(float telaW, float telaH) {
  return telaH <= telaW && lgCartaoLargoW(telaW) - 2.0f * LG_PAD - LG_COL_DIR_X >= LG_COL_DIR_MIN;
}
static int colunaCabe(void) {
#ifdef AJUSTES_TESTE
  if (lgTAtivo && lgT.semColuna) return 0;
#endif
  return lgColunaCabe((float)NV_TELA_W, (float)NV_TELA_H);
}

// RESOLUCAO DO QR: a URL vira simbolo UMA vez por URL, fora do desenho. Alvos,
// foco e o desenho (papel ou placa gn4Wi) leem a mesma resposta; uma URL que
// nao cabe na versao 6 nunca deixa um New code fantasma navegavel.
static struct { char url[512]; int longa, ok, pronto, marca, novo; Qr q; } lgQr;
static void qrResolver(void) {
  const char *u = lgUrl() ? lgUrl() : "";
  int longa = strlen(u) >= sizeof lgQr.url;
  int d64 = !lg21.ativa && layout_tv_ativo() && (d64Visto || lgConvidado() || lgEstado() == SES_ESCANEADO);
  if (lgQr.pronto && d64 == lgQr.novo && longa == lgQr.longa && !strncmp(lgQr.url, u, sizeof lgQr.url - 1)) return;
  lgQr.pronto = 1;
  lgQr.longa = longa;
  lgQr.novo = d64;
  snprintf(lgQr.url, sizeof lgQr.url, "%s", u);
  lgQr.marca = d64 && u[0] && !longa &&
               (qr_gerar_nivel(&lgQr.q, u, QR_H) || qr_gerar_nivel(&lgQr.q, u, QR_Q));
  lgQr.ok = lgQr.marca || (u[0] && !longa && qr_gerar(&lgQr.q, u));
  if (!lgQr.ok) {
    lgQr.q.lado = 0;
    if (u[0]) printf("[login] stage=qr class=capacity\n");
  }
}
static int qrOk(void) { return lgQr.ok; }
// 0 = ocioso, 1 = aguardando codigo novo, 2 = falhou ou esgotou o tempo.
static int renovando;
static Uint32 renovandoDesde;
static int qrTemNovo(void) {
  if (lgEstado() != SES_AGUARDANDO || !qrOk() || !colunaCabe() || !lgPagina()[0]) return 0;
  return lgCodigo()[0] || renovando;
}

static LgVista vista(void) {
  if (!lgNuvem()) return LV_SEM_SERVIDOR;
  if (modo == LG_UPGRADE) return LV_D65_UPGRADE;
  if (modo == LG_CONVIDADO) {
    if (lgEstado() == SES_CONVIDADO_PEDINDO) return LV_D65_PEDINDO;
    if (lgEstado() == SES_CONVIDADO) return LV_PRONTO;
    if (tentouConvidado && lgEstado() == SES_ERRO) return LV_D65_ERRO;
    return LV_D65;
  }
  if (layout_tv_ativo() && d64Visto && (d64Restante == 0 || lgExpirou()) &&
      (lgEstado() == SES_AGUARDANDO || lgEstado() == SES_ESCANEADO || lgEstado() == SES_ERRO)) return LV_D64_EXPIRADO;
  switch (lgEstado()) {
    case SES_PEDINDO: return LV_PEDINDO;
    case SES_AGUARDANDO: return layout_tv_ativo() && (d64Visto || lgConvidado()) ? LV_D64 : LV_AGUARDANDO;
    case SES_ESCANEADO: return LV_ESCANEADO;
    case SES_TROCANDO: return LV_TROCANDO;
    case SES_LOGADO: return LV_PRONTO;
    case SES_EMAIL: return LV_PEDINDO;
    case SES_ERRO: return lgExpirou() ? LV_EXPIRADO : LV_ERRO_REDE;
    default: return LV_ERRO_REDE;
  }
}

// Foco de entrada de cada vista: o e-mail onde o QR esta (ou vai estar), o
// "Tentar de novo" nos erros (mesmo vindo do "Novo codigo"), o Sair sem
// servidor, e nenhum nas transicoes.
static int focoInicial(LgVista v) {
  switch (v) {
    case LV_SEM_SERVIDOR: return QF_SAIR;
    case LV_ESCANEADO: return QF_CANCELAR;
    case LV_D65: case LV_D65_ERRO: case LV_D65_UPGRADE:
    case LV_ERRO_REDE: case LV_EXPIRADO: case LV_D64_EXPIRADO: return QF_RETRY;
    case LV_TROCANDO: case LV_PRONTO: case LV_D65_PEDINDO: return -1;
    default: return QF_EMAIL;
  }
}
static int alvoExiste(int alvo) {
  LgVista v = vista();
  switch (alvo) {
    case QF_EMAIL: return v == LV_PEDINDO || v == LV_AGUARDANDO || v == LV_ERRO_REDE ||
                          v == LV_EXPIRADO || v == LV_D64 || v == LV_D64_EXPIRADO;
    case QF_NOVO: return (v == LV_AGUARDANDO || v == LV_D64) && qrTemNovo();
    case QF_RETRY: return v == LV_ERRO_REDE || v == LV_EXPIRADO || v == LV_D64_EXPIRADO ||
                          v == LV_D65 || v == LV_D65_ERRO || v == LV_D65_UPGRADE;
    case QF_CONVIDADO: return lgConvidado() && (v == LV_D64 || v == LV_D64_EXPIRADO);
    case QF_CANCELAR: return v == LV_ESCANEADO || v == LV_D65 || v == LV_D65_ERRO || v == LV_D65_UPGRADE;
    case QF_SAIR: return v == LV_SEM_SERVIDOR;
    default: return 0;
  }
}

static void abrirEmail(void) {
  modo = LG_EMAIL; foco = email[0] ? LE_SENHA : LE_EMAIL; aviso[0] = 0;
  mostrarErroEmail = 0; renovando = 0;
  lgUiEmail();
}
static void voltarQr(void) {
  modo = LG_QR; vistaAnt = -1; aviso[0] = 0; mostrarErroEmail = 0; esperando = 0;
  apagarTexto(senha, sizeof senha);
  if (lg21.ativa) senhaVisivel = 0;
  renovando = 0;
  d64Visto = 0; d64Codigo[0] = 0; d64Restante = -1;
  lgQr.pronto = 0;
  if (!lgLogada()) lgUiQr();
}
static void abrirCampo(int c) {
  campoAberto = c;
  if (c == LE_EMAIL) {
    teclado_abrir_fluxo00(TECLADO_TIPO_EMAIL, "E-mail", "O e-mail da sua conta Nuvio.", 120, ALFA_EMAIL, email);
  } else {
    // A senha VOLTA para a modal (em pontos): errar uma letra no fim de uma
    // senha longa nao pode obrigar a redigitar tudo no D-pad.
    teclado_abrir_fluxo00(TECLADO_TIPO_SENHA, "Senha", "A senha da sua conta Nuvio. Ela não aparece na tela.",
                         128, ALFA_SENHA, senha);
    teclado_mascarar(!senhaVisivel);
  }
}
static void enviar(void) {
  if (lgEstado() == SES_EMAIL) return;
  if (!email[0] || !senha[0]) {
    snprintf(aviso, sizeof aviso, "%s", "Preencha o e-mail e a senha.");
    foco = email[0] ? LE_SENHA : LE_EMAIL;
    mostrarErroEmail = 0;
    return;
  }
  aviso[0] = 0;
  mostrarErroEmail = 0;
  // O envio fica registrado ANTES de sair: uma conclusao imediata (sem
  // servidor, recusa sincrona, fio que responde antes do proximo quadro) e
  // consumida uma vez em login_atualizar, com erro e foco. Back/voltarQr zera
  // a bandeira, entao tentativa cancelada nunca volta a ser lida.
  esperando = 1;
  lgEnviarEmail(email, senha);
  // A senha sai da memoria da tela ja: errada, a pessoa digita de novo.
  apagarTexto(senha, sizeof senha);
}
static void okEmail(void) {
  switch (foco) {
    case LE_EMAIL: case LE_SENHA: abrirCampo(foco); break;
    case LE_MOSTRAR: senhaVisivel = !senhaVisivel; break;
    case LE_ENTRAR: enviar(); break;
    default: voltarQr(); break;
  }
}

// SAIR SEM SERVIDOR: o mesmo SDL_QUIT do sistema, uma vez so (OK e Back
// repetidos nao empilham pedidos).
static void sairApp(void) {
  SDL_Event q;
  if (saiu) return;
  saiu = 1;
#ifdef AJUSTES_TESTE
  if (lgTAtivo) { lgTSaidas++; return; }
#endif
  memset(&q, 0, sizeof q);
  q.type = SDL_QUIT;
  SDL_PushEvent(&q);
}

// Ponteiro e dedo: o alvo poe o foco; o OK (do ponteiro) faz o resto.
static void ptFocoEmail(int i, int b) {
  (void)b;
  if (modo == LG_EMAIL && lgEstado() != SES_EMAIL) foco = i;
}
static void ptFocoQr(int i, int b) { (void)b; if (modo != LG_EMAIL && alvoExiste(i)) focoQr = i; }

static GLuint texQr;
static char   qrDe[512];
static int qrMarca;

// FUNDO LEGADO (1.7.2): a arte das listras, a mesma familia do splash. O login
// [spec] nao a usa mais; a escolha de perfil com o mural desligado ainda pinta
// este arquivo (perfilsel.c), por isso a API fica.
// FUNDO [spec] EM REPOUSO: a arte dos veus parados (camada "Background image
// cover" das pranchas j97lS/l0neOt/P4iOpp), o halo neutro e a vinheta radial.
// O shader animado (T1) e do Lote 6.
typedef struct { char cam[600]; GLuint tex; int tentou, w, h; } LgArte;
static LgArte fundoLegado, fundoVeus;
typedef struct {
  int valido;
  int temPainel;
  int vidro;
  int vidroConfig;
  unsigned snapGer;
  unsigned arteGer;
  GLuint texArte;
  int arteW, arteH;
  int bootAtivo, bootQual;
  float bootFase, bootFrente;
  float tom;
  GfxRect painel;
  float telaW, telaH, pxEscala;
  int efMin, efLev, hdrUi;
  unsigned long long modosOff;
} LgFundoSnap;
static LgFundoSnap fundoSnap;
static unsigned fundoArteGer;
// MARCA DA ENTRADA (OA8yI): o quadro 64x64 inteiro, com o glifo ja na posicao
// da prancha (~40x44,6 em 13,3/9,7). So no logo padrao; o icone de apoiador e o
// logo Classico escolhidos em Ajustes continuam vencendo (logoapp_marca).
static char logoEntrada[600];

void login_recursos(const char *dirArte) {
  snprintf(fundoLegado.cam, sizeof fundoLegado.cam, "%s/marcas/login-fundo.jpg", dirArte ? dirArte : ".");
  snprintf(fundoVeus.cam, sizeof fundoVeus.cam, "%s/marcas/login-veus.jpg", dirArte ? dirArte : ".");
  snprintf(logoEntrada, sizeof logoEntrada, "%s/marcas/login-logo.png", dirArte ? dirArte : ".");
  fundoArteGer++;
  fundoSnap.valido = 0;
}

void login_logo_desenhar_em(GfxRect r, float alfa) {
  GLuint t;
  if (alfa <= 0) return;
  if (iconeapp_atual() != 0 || logoapp_atual() != LOGO_NOVO || !logoEntrada[0]) {
    logoapp_marca(r, alfa);
    return;
  }
  t = tex_obter_larg(logoEntrada, r.w);
  if (!t) {
    if (tex_falhou(logoEntrada)) logoapp_marca(r, alfa);
    return;
  }
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, alfa);
}

static void desenharLogo(float alfa, int entrada) {
  GfxRect r = { LG_LOGO_X, LG_LOGO_Y, LG_LOGO, LG_LOGO };
  if (entrada) r = boot_logo(r, &alfa);
  login_logo_desenhar_em(r, alfa);
}
void login_logo_desenhar(float alfa) { desenharLogo(alfa, 0); }

static void carregarArte(LgArte *a) {
  SDL_Surface *s, *c;
  a->tentou = 1;
  if (a == &fundoVeus && layout_tv_ativo()) {
    // A mesma luz azul no vidro, inclusive em GPUs sem o shader de boot.
    // Somente a cópia reduzida fica residente, sem JPEG por baixo do véu.
    const unsigned char *rgba = p8_veu_base(&a->w, &a->h);
    a->tex = gfx_tex_rgba_criar(a->w, a->h, rgba);
    if (a->tex) return;
  }
  if (!a->cam[0]) return;
  s = IMG_Load(a->cam);
  if (!s) { printf("[login] sem o fundo (%s)\n", a->cam); return; }
  c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);   // RGBA em bytes
  SDL_FreeSurface(s);
  if (!c) return;
  glGenTextures(1, &a->tex);
  glBindTexture(GL_TEXTURE_2D, a->tex);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, c->w, c->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, c->pixels);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);   // o gfx guarda a ultima textura ligada
  a->w = c->w; a->h = c->h;
  SDL_FreeSurface(c);
}

static void soltarArte(LgArte *a) {
  if (a->tex) { gfx_tex_esquecer(a->tex); glDeleteTextures(1, &a->tex); a->tex = 0; }
  a->tentou = 0;
}

int login_fundo_desenhar(float alfa) {
  if (!fundoLegado.tentou) carregarArte(&fundoLegado);
  if (!fundoLegado.tex) return 0;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, fundoLegado.tex, GFX_TEXTO,
           0, 0, 0, 0.0f, 1, 1, 1, alfa);
  return 1;
}

// Halo: elipse LG_HALO x LG_HALO em (LG_HALO_X, LG_HALO_Y), $glass-fg-32 com
// opacidade 0.12 e blur 180. A mancha do GFX_SOMBRA cresce o blur para fora e
// cai em 2x o blur, de modo que a borda da elipse fica na meia queda.
#define LG_HALO       800.0f
#define LG_HALO_X     560.0f
#define LG_HALO_Y     140.0f
#define LG_HALO_BLUR  180.0f
#define LG_HALO_OPAC  0.12f
#define LG_VINHETA_ABRE 0.35f

// O fundo sai em duas metades: a arte nitida primeiro; o halo e a vinheta so
// depois do backdrop desfocado do cartao (cartao()), por cima dos dois, como
// as camadas da prancha ficam por baixo do vidro.
static int veusFeitos;
static int cartao(GfxRect c);

static int optIgual(const char *a, size_t n, const char *b) {
  for (size_t i = 0; i < n; i++) {
    char ch = a[i];
    if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a');
    if (ch != b[i]) return 0;
  }
  return b[n] == 0;
}

static int optListaContem(const char *s, const char *chave) {
  if (!s || !*s) return 0;
  while (*s) {
    while (*s == ' ' || *s == '\t' || *s == ',' || *s == ';' || *s == '\n' || *s == '\r') s++;
    if (!*s) break;
    const char *fim = s;
    while (*fim && *fim != ' ' && *fim != '\t' && *fim != ',' && *fim != ';' && *fim != '\n' && *fim != '\r') fim++;
    size_t len = (size_t)(fim - s);
    if (optIgual(s, len, chave) || optIgual(s, len, "all")) return 1;
    s = fim;
  }
  return 0;
}

static int a1Ligada(void) {
  if (optListaContem(getenv("NUVIO_OPT_OFF"), "a1")) return 0;
  FILE *f = fopen("/tmp/nuvio-opt-off", "r");
  if (f) {
    char buf[256];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    if (optListaContem(buf, "a1")) return 0;
  }
  return 1;
}

static void desenharArteAlfaOpt(float alfa, int a1, float tom) {
  veusFeitos = 0;
  if (!fundoVeus.tentou) carregarArte(&fundoVeus);
  int opacoTela = a1 && alfa >= 0.999f && gfx_opacidade_grupo >= 0.999f && !gfx_transformado();
  BootFundoInfo bi = {0};
  if (opacoTela) boot_fundo_info(&bi);
  if (opacoTela && bi.opaco && !(bi.compacto && (gfx_modos_desligados & (1ull << GFX_MINI)))) {
    if (boot_desenhar(alfa, tom)) return;
    bi.ativo = 0;
  }
  int artePronta = fundoVeus.tex && fundoVeus.w > 0 && fundoVeus.h > 0;
  int pularBase = opacoTela && !bi.ativo && artePronta && !(gfx_modos_desligados & (1ull << GFX_SNAP));
  if (!pularBase)
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(NV_C_BG_NEUTRAL), alfa);
  if (bi.ativo || !opacoTela) {
    if (boot_desenhar(alfa, tom)) return;
  }
  if (artePronta) {
    float esc = fmaxf((float)NV_TELA_W / fundoVeus.w, (float)NV_TELA_H / fundoVeus.h);
    float w = fundoVeus.w * esc, h = fundoVeus.h * esc;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h }, fundoVeus.tex,
             GFX_SNAP, 0, 0, 0, 0.0f, 1, 1, 1, alfa);
  }
}
static void desenharVeusAlfa(float alfa) {
  if (veusFeitos) return;
  veusFeitos = 1;
  // Na TV o fundo é só o véu: ele já traz a própria luz e as bordas.
  if (layout_tv_ativo()) return;
  gfx_rect((GfxRect){ LG_HALO_X - LG_HALO_BLUR, LG_HALO_Y - LG_HALO_BLUR,
                      LG_HALO + 2.0f * LG_HALO_BLUR, LG_HALO + 2.0f * LG_HALO_BLUR },
           0, GFX_SOMBRA, 1.0f, 2.0f * LG_HALO_BLUR, 0, 0.5f,
           GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * LG_HALO_OPAC * alfa);
  gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_VINHETA, 0, LG_VINHETA_ABRE, 1.0f, 0.0f,
           GFX_TOK_RGB(NV_C_FLOW00_VIGNETTE_EDGE), GFX_TOK_A(NV_C_FLOW00_VIGNETTE_EDGE) * alfa);
}
static void desenharVeus(void) { desenharVeusAlfa(1.0f); }

static int fundoSnapIgual(const BootFundoInfo *bi, float tom,
                          int temPainel, GfxRect painel, int vidroConfig) {
  if (!fundoSnap.valido) return 0;
  if (fundoSnap.snapGer != gfx_snap_geracao()) return 0;
  if (fundoSnap.arteGer != fundoArteGer) return 0;
  if (fundoSnap.texArte != fundoVeus.tex || fundoSnap.arteW != fundoVeus.w || fundoSnap.arteH != fundoVeus.h) return 0;
  if (fundoSnap.bootAtivo != bi->ativo) return 0;
  if (bi->ativo) {
    if (fundoSnap.bootQual != bi->qualidade ||
        fundoSnap.bootFase != bi->fase ||
        fundoSnap.bootFrente != bi->frente ||
        fundoSnap.tom != tom)
      return 0;
  }
  if (fundoSnap.temPainel != temPainel) return 0;
  if (temPainel) {
    if (fundoSnap.vidroConfig != vidroConfig ||
        fundoSnap.painel.x != painel.x || fundoSnap.painel.y != painel.y ||
        fundoSnap.painel.w != painel.w || fundoSnap.painel.h != painel.h)
      return 0;
  }
  if (fundoSnap.telaW != NV_TELA_W || fundoSnap.telaH != NV_TELA_H ||
      fundoSnap.pxEscala != gfx_px_por_unidade() ||
      fundoSnap.efMin != gfx_efeitos_minimos() ||
      fundoSnap.efLev != gfx_efeitos_leves() ||
      fundoSnap.hdrUi != gfx_hdr_ui ||
      fundoSnap.modosOff != gfx_modos_desligados)
    return 0;
  return 1;
}

static int fundoSnapDesenhar(const BootFundoInfo *bi, float tom, int temPainel, GfxRect painel, int *vidroOut) {
  int vidroConfig = temPainel ? ajustes_vidro() : 0;
  if (!fundoSnapIgual(bi, tom, temPainel, painel, vidroConfig)) {
    float grupoAnt = gfx_opacidade_grupo;
    int vidro = 0;
    gfx_opacidade_grupo = 1.0f;
    gfx_snap_comecar();
    desenharArteAlfaOpt(1.0f, 1, tom);
    if (temPainel) vidro = cartao(painel);
    desenharVeusAlfa(1.0f);
    gfx_snap_terminar();
    gfx_opacidade_grupo = grupoAnt;

    fundoSnap.valido = 1;
    fundoSnap.temPainel = temPainel;
    fundoSnap.vidro = vidro;
    fundoSnap.vidroConfig = vidroConfig;
    fundoSnap.snapGer = gfx_snap_geracao();
    fundoSnap.arteGer = fundoArteGer;
    fundoSnap.texArte = fundoVeus.tex;
    fundoSnap.arteW = fundoVeus.w;
    fundoSnap.arteH = fundoVeus.h;
    fundoSnap.bootAtivo = bi->ativo;
    fundoSnap.bootQual = bi->qualidade;
    fundoSnap.bootFase = bi->fase;
    fundoSnap.bootFrente = bi->frente;
    fundoSnap.tom = tom;
    fundoSnap.painel = painel;
    fundoSnap.telaW = NV_TELA_W;
    fundoSnap.telaH = NV_TELA_H;
    fundoSnap.pxEscala = gfx_px_por_unidade();
    fundoSnap.efMin = gfx_efeitos_minimos();
    fundoSnap.efLev = gfx_efeitos_leves();
    fundoSnap.hdrUi = gfx_hdr_ui;
    fundoSnap.modosOff = gfx_modos_desligados;
  }
  veusFeitos = 1;
  if (vidroOut) *vidroOut = fundoSnap.vidro;
  gfx_snap_desenhar();
  return 1;
}

void login_fundo_spec_desenhar(float alfa) {
  login_fundo_tom(alfa, BOOT_VEU_AZUL);
}

void login_fundo_tom(float alfa, float tom) {
  int a1 = a1Ligada();
  if (!a1) {
    fundoSnap.valido = 0;
    desenharArteAlfaOpt(alfa, 0, tom);
    desenharVeusAlfa(alfa);
    return;
  }
  if (alfa >= 0.999f && gfx_opacidade_grupo >= 0.999f && !gfx_transformado() &&
      gfx_snap_ok() && !gfx_snap_ativo() && !gfx_mini_ativo() &&
      !(gfx_modos_desligados & (1ull << GFX_SNAP))) {
    if (!fundoVeus.tentou) carregarArte(&fundoVeus);
    BootFundoInfo bi = {0};
    boot_fundo_info(&bi);
    int fundoEstatico = bi.ativo ? bi.estatico : (fundoVeus.tex && fundoVeus.w > 0 && fundoVeus.h > 0);
    if (fundoEstatico) {
      GfxRect semPainel = {0.0f, 0.0f, 0.0f, 0.0f};
      if (fundoSnapDesenhar(&bi, tom, 0, semPainel, NULL)) return;
    }
  }
  desenharArteAlfaOpt(alfa, 1, tom);
  desenharVeusAlfa(alfa);
}

void login_soltar(void) {
  soltarArte(&fundoLegado);
  soltarArte(&fundoVeus);
  boot_soltar();
  fundoArteGer++;
  fundoSnap.valido = 0;
}

// Sobe o simbolo como textura em vez de desenhar um retangulo por modulo: a
// versao 4 tem 33x33 = 1089 modulos, e mil chamadas de desenho por quadro
// custam mais que a tela inteira. 1 quando a textura e a DESTA url (um QR
// antigo nunca fica na tela depois de uma falha de capacidade).
static int gerarTexQr(void) {
  if (!qrOk()) return 0;
  if (texQr && qrMarca == lgQr.marca && !strcmp(qrDe, lgQr.url)) return 1;
  qrDe[0] = 0;
  if (!qr_textura_q_marca(&texQr, &lgQr.q, lgQr.marca && lgQr.q.lado >= 29)) return 0;
  snprintf(qrDe, sizeof qrDe, "%s", lgQr.url);
  qrMarca = lgQr.marca;
  return 1;
}

void login_boot_iniciar(void) {
  if (layout_tv_ativo()) boot_iniciar(ajustes_animacoes_reduzidas());
}

void login_iniciar(void) {
  int i;
  memset(&lg21, 0, sizeof lg21);
  pulso = entradaTempo = sucessoTempo = saida = 0.0f;
  painelW = painelH = painelVW = painelVH = trocaVel = 0.0f;
  troca = codigoOp = codigoChegada = 1.0f;
  codigoVel = 0.0f;
  codigoAnterior[0] = codigoMostrado[0] = 0;
  telaMotion = telaAnterior = -1; gradeVis = 0.0f;
  tentouConvidado = voltaConvidado = upgradeDispensado = veioUpgrade = 0;
  d64Visto = 0; d64Codigo[0] = 0; d64Restante = -1;
  painelAlvo = (GfxRect){0};
  modo = LG_QR; foco = LE_EMAIL; focoQr = QF_EMAIL; vistaAnt = -1; campoAberto = -1;
  teclado_fechar_imediato();
  aviso[0] = 0; esperando = 0; mostrarErroEmail = 0; saiu = 0;
  permitirVoltar = 0; pediuVoltar = 0;
  senhaVisivel = 0;
  for (i = 0; i < LE_N; i++) animFoco[i] = 0.0f;
  for (i = 0; i < QF_N; i++) animFocoQr[i] = 0.0f;
  memset(&bordaH, 0, sizeof bordaH); memset(&bordaV, 0, sizeof bordaV);
  apagarTexto(senha, sizeof senha);
  // Pedir o codigo JA, sem esperar o OK: a pessoa que acabou de instalar o app
  // nao tem nada para decidir nesta tela, e um botao "entrar" antes do codigo
  // so acrescenta um toque e uns segundos de espera depois dele.
#ifdef AJUSTES_TESTE
  if (!lgTAtivo)
#endif
  parear_rede_esquecer();
  renovando = 0;
  lgQr.pronto = 0;
  qrResolver();
  if (!lgLogada() && lgNuvem()) lgComecar();
}

int login_upgrade_abrir(void) {
  if (!lgConvidado() || lgEstado() != SES_CONVIDADO) return 0;
  modo = LG_UPGRADE;
  vistaAnt = -1;
  focoQr = QF_RETRY;
  upgradeDispensado = 0;
  veioUpgrade = 1;
  return 1;
}

static void lgPedirConvidado(void) {
  tentouConvidado = 1;
#ifdef AJUSTES_TESTE
  if (lgTAtivo) { lgT.estado = SES_CONVIDADO_PEDINDO; return; }
#endif
  sessao_convidado_comecar();
}

static void lgEntrarConvidado(void) {
  lgUiEmail();  // invalida QR, código remoto e respostas tardias da tentativa
  modo = LG_CONVIDADO;
  tentouConvidado = 0;
}

// A seta sem vizinho nao circula: o alvo focado "bate" na borda (AnimBorda,
// motion T8) e volta. Sem movimento reduzido nao ha deslocamento.
static void bater(SDL_Keycode k) {
  float a = (float)NV_MOTION_SHAKE_PX;
  if (k == SDLK_LEFT) anim_borda_bater(&bordaH, -a);
  else if (k == SDLK_RIGHT) anim_borda_bater(&bordaH, a);
  else if (k == SDLK_UP) anim_borda_bater(&bordaV, -a);
  else if (k == SDLK_DOWN) anim_borda_bater(&bordaV, a);
}
static int ehSeta(SDL_Keycode k) {
  return k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT;
}

static void eventoEmail(SDL_Keycode k, int ok, int voltar) {
  int novo = foco;
  if (voltar) {
    // Back durante "Entrando…": cancela sem resultado tardio e volta ao QR.
    if (lgEstado() == SES_EMAIL) lgCancelarEmail();
    voltarQr();
    return;
  }
  if (lgEstado() == SES_EMAIL) return;   // envio em curso: OK e setas bloqueados
  // Mostrar fica a direita da senha: cima/baixo pulam ele.
  if (k == SDLK_UP)
    novo = foco == LE_QR ? LE_ENTRAR : foco == LE_ENTRAR ? LE_SENHA : LE_EMAIL;
  else if (k == SDLK_DOWN)
    novo = foco == LE_EMAIL ? LE_SENHA : foco == LE_ENTRAR || foco == LE_QR ? LE_QR : LE_ENTRAR;
  else if (k == SDLK_RIGHT && foco == LE_SENHA) novo = LE_MOSTRAR;
  else if (k == SDLK_LEFT && foco == LE_MOSTRAR) novo = LE_SENHA;
  else if (ok) { okEmail(); return; }
  if (!ehSeta(k)) return;
  if (novo == foco) bater(k);
  foco = novo;
}

static void renovarCodigo(void) {
  if (renovando == 1 || !lgRenovar()) return;
  snprintf(codigoAnterior, sizeof codigoAnterior, "%s", codigoMostrado);
  codigoMostrado[0] = 0;
  renovando = 1; renovandoDesde = SDL_GetTicks();
}

static void eventoQr(SDL_Keycode k, int ok, int voltar) {
  LgVista v = vista();
  int novo = focoQr;
  if (modo == LG_CONVIDADO || modo == LG_UPGRADE) {
    if (v == LV_PRONTO) return;
    if (voltar || (ok && focoQr == QF_CANCELAR)) {
      if (modo == LG_UPGRADE) { upgradeDispensado = 1; return; }
#ifdef AJUSTES_TESTE
      if (!lgTAtivo)
#endif
      sessao_convidado_cancelar();
      voltarQr();
      voltaConvidado = 1;
    } else if (v != LV_D65_PEDINDO) {
      if (k == SDLK_UP && focoQr == QF_CANCELAR) focoQr = QF_RETRY;
      else if (k == SDLK_DOWN && focoQr == QF_RETRY) focoQr = QF_CANCELAR;
      else if (ehSeta(k)) bater(k);
      else if (ok && focoQr == QF_RETRY) {
        if (modo == LG_UPGRADE) voltarQr();
        else lgPedirConvidado();
      }
    }
    return;
  }
  if (v == LV_ESCANEADO) {
    if (voltar || ok) voltarQr();
    else if (ehSeta(k)) bater(k);
    return;
  }
  if (voltar && veioUpgrade) { upgradeDispensado = 1; return; }
  if (v == LV_SEM_SERVIDOR) {
    // Sem servidor nao ha o que tentar de novo: o unico alvo e o Sair, e o
    // Back faz o mesmo (ou volta para a tela chamadora quando permitido).
    if (voltar && permitirVoltar) { pediuVoltar = 1; return; }
    if (ok || voltar) { sairApp(); return; }
    if (ehSeta(k)) bater(k);
    return;
  }
  if (v == LV_TROCANDO || v == LV_PRONTO) return;   // transicao: entrada bloqueada
  if (voltar) { if (permitirVoltar) pediuVoltar = 1; return; }   // Back no QR nao herda o Sair
  if (!alvoExiste(focoQr)) focoQr = focoInicial(v);
  if (ehSeta(k)) {
    if (v == LV_D64 || v == LV_D64_EXPIRADO) {
      if (focoQr == QF_EMAIL && k == SDLK_UP) {
        if (v == LV_D64_EXPIRADO) novo = QF_RETRY;
        else if (alvoExiste(QF_NOVO)) novo = QF_NOVO;
      } else if ((focoQr == QF_NOVO || focoQr == QF_RETRY) && k == SDLK_DOWN) novo = QF_EMAIL;
      else if (focoQr == QF_EMAIL && k == SDLK_DOWN && alvoExiste(QF_CONVIDADO)) novo = QF_CONVIDADO;
      else if (focoQr == QF_CONVIDADO && k == SDLK_UP) novo = QF_EMAIL;
    } else if (v == LV_AGUARDANDO && alvoExiste(QF_NOVO)) {
      // "Novo codigo" mora na coluna da direita, ACIMA da pilula do e-mail:
      // direita/cima vao para ele, esquerda/baixo voltam.
      if (focoQr == QF_EMAIL && (k == SDLK_RIGHT || k == SDLK_UP)) novo = QF_NOVO;
      else if (focoQr == QF_NOVO && (k == SDLK_LEFT || k == SDLK_DOWN)) novo = QF_EMAIL;
    } else if (v == LV_ERRO_REDE || v == LV_EXPIRADO) {
      if (focoQr == QF_RETRY && k == SDLK_DOWN) novo = QF_EMAIL;
      else if (focoQr == QF_EMAIL && k == SDLK_UP) novo = QF_RETRY;
    }
    if (novo == focoQr) bater(k);
    focoQr = novo;
    return;
  }
  if (!ok) return;
  switch (focoQr) {
    case QF_EMAIL: abrirEmail(); break;
    case QF_NOVO:
      // NOVO CODIGO: quem ditou errado, ou desconfia que o codigo vazou, troca
      // na hora. Durante a renovacao o OK nao pede outro.
      renovarCodigo();
      break;
    case QF_RETRY: if (v == LV_D64_EXPIRADO) voltarQr(); else lgComecar(); break;
    case QF_CONVIDADO: lgEntrarConvidado(); break;
    default: break;
  }
}

void login_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok, voltar;
  if (teclado_aberto() || campoAberto >= 0) { teclado_evento(e); return; }
  if (lgConcluida()) return;
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (boot_ativo()) {
    if (!e->key.repeat && (nv_tecla_voltar(e) || k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE))
      boot_pular();
    return;
  }
  // OK RETIDO NUNCA REPETE, em nenhuma camada.
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat;
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && e->key.repeat) return;
  voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || (permitirVoltar && k == SDLK_BACKSPACE) || e->key.keysym.scancode == NV_SCANCODE_BACK;
  if (lg21.ativa) voltar = nv_tecla_voltar(e);
  if (voltar && e->key.repeat) return;
  qrResolver();
  if (lg21.ativa && lg21Evento(k, ok, voltar)) return;
  if (modo == LG_EMAIL && lgNuvem()) eventoEmail(k, ok, voltar);
  else eventoQr(k, ok, voltar);
}

// Peso de quem sai e de quem entra no cartao, a partir do relogio da troca.
static float trocaSaida(int red) { return fmaxf(0, 1 - (red ? 2.0f : 2.5f) * troca); }
static float trocaEntrada(int red) {
  float de = red ? 0.5f : 0.25f;   // reduzido: parados no lugar, os textos nao podem se cruzar
  return anim_clamp((troca - de) / (1 - de), 0, 1);
}
// A grade do teclado toma o lugar do formulario: os dois se fundem (gradeVis),
// senao o cartao some um quadro antes de a grade aparecer.
static int sobGrade(void) { return !teclado_credencial_ime() && teclado_fluxo00_ativo(); }
static GfxRect cartaoCentrado(float w, float h);
static int temTitulo(int v) { return v == LV_EMAIL_MOTION || (v >= 0 && v < LV_D65); }
// O titulo desce para dar lugar ao kicker; em cima da troca ele desliza.
static float recuoTitulo(int v) {
  return v == LV_EMAIL_MOTION || v == LV_SEM_SERVIDOR ?
         LG_CAIXA(LABEL_S, LG_LEAD_AUTO) + (float)NV_SP_BUTTONS : 0.0f;
}

void login_atualizar(float dt, Uint32 agora) {
  int i, r;
  LgVista v;
#ifdef AJUSTES_TESTE
  if (!lgTAtivo)
#endif
  {
    sessao_passo((unsigned)agora);
    // O codigo de 6 digitos so existe enquanto o QR esta na tela; fora disso o
    // passo recebe "" e esquece o que tinha.
    parear_rede_passo(sessao_estado() == SES_AGUARDANDO || sessao_estado() == SES_ESCANEADO ? sessao_url_login() : "",
                      ajustes_login_codigo());
  }
  const char *curto = LG_T(codigoD64 ? lgT.codigoD64 : lgCodigo(), lgCodigo());
  if (layout_tv_ativo() && parear_codigo_d64(curto)) {
    d64Visto = 1;
    snprintf(d64Codigo, sizeof d64Codigo, "%s", curto);
    d64Restante = LG_T(d64Restante, parear_rede_d64_restante());
  }
  if (lgEstado() == SES_ESCANEADO) d64Visto = 1;
  qrResolver();
  if (lg21.ativa && !lg21.painel &&
      (lgEstado() == SES_ESCANEADO || lgEstado() == SES_TROCANDO || lgLogada()))
    lg21Mostrar(LOGIN_ESTREIA_CELULAR);
  int red = ajustes_animacoes_reduzidas();
  boot_atualizar(dt, red);
  dt = anim_clamp(dt, 0.0f, 0.05f);
  if (lgCodigo()[0] || lgEstado() != SES_AGUARDANDO)
    renovando = 0;
  else if (renovando == 1 &&
           (lgRedeFalhou() || (int32_t)(agora - renovandoDesde) > 20000))
    renovando = 2;
  pulso = fmodf(pulso + dt, NV_MOTION_BREATHE_MS / 1000.0f);
  if (boot_painel_liberado()) entradaTempo += dt;
  if (lgConcluida()) {
    sucessoTempo += dt;
    float t = fmaxf(0.0f, sucessoTempo - 0.360f);
    saida = anim_clamp(t * 1000.0f / (red ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_EXIT_MS), 0, 1);
  } else sucessoTempo = saida = 0.0f;
  if (lgPagina()[0]) snprintf(paginaMostrada, sizeof paginaMostrada, "%s", lgPagina());
  if (lgCodigo()[0] && strcmp(codigoMostrado, lgCodigo())) {
    snprintf(codigoMostrado, sizeof codigoMostrado, "%s", lgCodigo());
    codigoChegada = codigoAnterior[0] ? 0.0f : 1.0f;
    codigoVel = 0.0f;
  }
  codigoOp = red ? anim_clamp(codigoOp + (renovando == 1 ? -1 : 1) * dt * 1000.0f /
                              NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f) :
             anim_mola(codigoOp, renovando == 1 ? 0.0f : 1.0f, dt, NV_MOTION_FOCUS_K);
  codigoChegada = red ? fminf(1, codigoChegada + dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS) :
                  anim_mola2(&codigoVel, codigoChegada, 1, dt, NV_MOTION_GLIDE_W);
  anim_borda_passo(&bordaH, dt, 0);
  anim_borda_passo(&bordaV, dt, 0);
  teclado_atualizar(dt, agora);
  r = teclado_resultado();
  if (r != TECLADO_NADA && campoAberto >= 0) {
    int seguir = 0;
    if (r == TECLADO_PRONTO) {
      // PRONTO/ENTER AVANCA (#216): do e-mail direto para a senha, da senha
      // para Entrar (sem enviar). So com o controle, sao dois OK a menos.
      if (campoAberto == LE_EMAIL) {
        snprintf(email, sizeof email, "%s", teclado_texto());
        foco = LE_SENHA;
        seguir = 1;
      } else {
        senhaVisivel = !teclado_mascarado();
        snprintf(senha, sizeof senha, "%s", teclado_texto());
        foco = LE_ENTRAR;
      }
      aviso[0] = 0;
    } else foco = campoAberto;
    teclado_esquecer();
    campoAberto = -1;
    if (seguir) abrirCampo(LE_SENHA);
  }
  // A resposta voltou: o foco vai para onde a pessoa conserta. Senha errada,
  // Password; servidor, limite, e-mail nao confirmado e recusa, Sign in.
  // (O estado muda no fio do pedido, entre quadros: por isso a bandeira.)
  if (esperando && lgEstado() != SES_EMAIL) {
    esperando = 0;
    if (modo == LG_EMAIL && !lgLogada()) {
      mostrarErroEmail = lgErroEmail()[0] != 0;
      foco = lgClasse() == SES_EMAIL_ERRO_CREDENCIAL ? LE_SENHA : LE_ENTRAR;
    }
  }
  // Ao ENTRAR numa vista o foco vai para o alvo dela; dentro da mesma vista
  // (renovando, falhou) o foco fica onde estava.
  v = vista();
  if ((int)v != vistaAnt) {
    focoQr = voltaConvidado && alvoExiste(QF_CONVIDADO) ? QF_CONVIDADO : focoInicial(v);
    if (focoQr == QF_CONVIDADO) voltaConvidado = 0;
    vistaAnt = (int)v;
  }
  int visual = modo == LG_EMAIL && lgNuvem() && !lgLogada() ? LV_EMAIL_MOTION : (int)v;
  // O painel novo não é o cartão antigo. Um erro não deve fazer reaparecer
  // o QR ou o código anterior durante a animação de saída desse cartão.
  if (lg21.ativa && (visual == LV_ERRO_REDE || visual == LV_SEM_SERVIDOR) && visual != telaMotion)
    telaMotion = telaAnterior = -1;
  // O codigo que chega depois do QR abre a segunda coluna: e outra pose da mesma vista.
  int largoAgora = visual == LV_AGUARDANDO ? qrTemNovo() : largoMostrado;
  if (visual != telaMotion || (visual == LV_AGUARDANDO && largoAgora != largoMostrado)) {
    // Trocar no meio de outra troca: despede-se quem estava mais visivel, do
    // ponto em que estava. A que mal tinha aparecido nao acende para sair.
    float saiAntes = telaAnterior >= 0 ? antesOp * trocaSaida(red) : 0.0f, mostrada = trocaEntrada(red);
    if (telaAnterior >= 0 && saiAntes >= mostrada) antesOp = saiAntes;
    else {
      telaAnterior = telaMotion; antesOp = mostrada; largoAntes = largoMostrado;
      painelAntes = cartaoCentrado(painelW, painelH);
      tituloRecuoAntes = tituloRecuo;
    }
    if (telaAnterior < 0) tituloRecuo = recuoTitulo(visual);
    telaMotion = visual;
    troca = telaAnterior < 0 ? 1.0f : 0.0f;
    trocaVel = 0.0f;
  }
  gradeVis = anim_clamp(gradeVis + (visual == LV_EMAIL_MOTION && sobGrade() ? 1 : -1) * dt * 1000.0f /
                        (red ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_SETTINGS_SCENE_MS), 0.0f, 1.0f);
  largoMostrado = largoAgora;
  tituloRecuo = anim_mola2_reduzida(&tituloVel, tituloRecuo, recuoTitulo(visual), dt, NV_MOTION_GLIDE_W, red);
  troca = red ? fminf(1, troca + dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS) :
          anim_mola2(&trocaVel, troca, 1, dt, NV_MOTION_GLIDE_W);
  if (painelAlvo.w > 0.0f) {
    painelW = anim_mola2_reduzida(&painelVW, painelW, painelAlvo.w, dt, NV_MOTION_GLIDE_W, red);
    painelH = anim_mola2_reduzida(&painelVH, painelH, painelAlvo.h, dt, NV_MOTION_GLIDE_W, red);
  }
  if (focoQr >= 0 && !alvoExiste(focoQr)) focoQr = focoInicial(v);
  for (i = 0; i < LE_N; i++)
    animFoco[i] = anim_mola(animFoco[i], modo == LG_EMAIL && foco == i && !teclado_aberto() &&
                                         lgEstado() != SES_EMAIL ? 1.0f : 0.0f,
                            dt, NV_MOLA_FOCO);
  for (i = 0; i < QF_N; i++)
    animFocoQr[i] = anim_mola(animFocoQr[i], modo != LG_EMAIL && focoQr == i ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
}

// ------------------------------------------------------------------ desenho

static void corRet(GfxRect r, float raioPx, unsigned cor, float alpha) {
  if (r.h <= 0.0f) return;
  gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * alpha);
}
static void aro(GfxRect r, float raioPx, unsigned cor, float alpha) {
  if (r.h <= 0.0f) return;
  gfx_anel(r, raioPx / r.h, (float)NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * alpha);
}

// Uma linha de texto numa caixa de altura `caixa`, centrada ou a esquerda.
static float linha(TxtEstilo est, float caixa, const char *s, unsigned cor,
                   float x, float y, float larg, int centrar, float alpha) {
  TxtLinha l = txt_linha_corta(est, s, GFX_TOK_BYTES(cor), 255, larg);
  txt_desenhar_alpha(l, centrar ? x + (larg - l.w) * 0.5f : x, y + (caixa - l.h) * 0.5f,
                     alpha * GFX_TOK_A(cor));
  return caixa;
}
// Texto que pode quebrar: centrado quando cabe numa linha, a esquerda em ate
// `max` linhas quando nao cabe. `alpha` 0 so mede.
static float paragrafo(TxtEstilo est, float lead, const char *s, unsigned cor,
                       float x, float y, float larg, int centrar, float alpha, int max) {
  const char *t = i18n(s);
  if (centrar && txt_largura(est, t) <= larg) {
    if (alpha > 0.0f) linha(est, lead, t, cor, x, y, larg, 1, alpha);
    return lead;
  }
  return txt_bloco_corta(est, t, GFX_TOK_BYTES(cor), x, y, larg, lead,
                         alpha * GFX_TOK_A(cor), max);
}

static float deslocX(int focado) { return focado ? bordaH.x : 0.0f; }
static float deslocY(int focado) { return focado ? bordaV.x : 0.0f; }

static unsigned tintaFocoLogin(void) {
  return ajustes_tinta_sobre_acento();
}

static unsigned loginRgbHex(float r, float g, float b) {
  return ((unsigned)lroundf(r * 255.0f) << 16) |
         ((unsigned)lroundf(g * 255.0f) << 8) |
         (unsigned)lroundf(b * 255.0f);
}

static void loginAcentoFocado(float ar, float ag, float ab, int principal,
                              float *r, float *g, float *b) {
  *r = ar; *g = ag; *b = ab;
  if (!principal && tintaFocoLogin() == GFX_CINZA_RGB(255) &&
      loginRgbHex(ar, ag, ab) == (NV_C_ACCENT >> 8)) {
    *r = ((LG_ACCENT_SECUNDARIO >> 24) & 255u) / 255.0f;
    *g = ((LG_ACCENT_SECUNDARIO >> 16) & 255u) / 255.0f;
    *b = ((LG_ACCENT_SECUNDARIO >> 8) & 255u) / 255.0f;
  }
}

// Do repouso ao foco sem degrau: a linha e branca e a cor entra no desenho.
static unsigned tomLogin(unsigned repouso, unsigned foco, float k) {
  unsigned r = 0;
  int s;
  for (s = 0; s < 32; s += 8)
    r |= (unsigned)lroundf(anim_mistura((float)((repouso >> s) & 255u), (float)((foco >> s) & 255u), k)) << s;
  return r;
}

// PILULA DE ACAO (CTA): vidro em repouso; no foco, acento e tinta adaptativa.
static void cta(GfxRect r, const char *rot, const char *icone, float k, int focado,
                int principal, float alpha, PonteiroFn focar, int alvo) {
  float ar, ag, ab, fr, fg, fb, iw = icone ? LG_ICONE_CTA + (float)NV_SP_BUTTONS : 0.0f, x;
  unsigned tinta = tintaFocoLogin();
  TxtLinha l;
  if (focar && !conteudoAntigo && !gfx_transformado()) ponteiro_alvo(r.x, r.y, r.w, r.h, focar, NULL, alvo, 0);
  r.x += deslocX(focado); r.y += deslocY(focado);
  ajustes_acento(&ar, &ag, &ab);
  int papel = fluxo00_padrao(ar, ag, ab);
  loginAcentoFocado(ar, ag, ab, principal, &fr, &fg, &fb);
  if (papel) {
    tinta = NV_C_P8_MANAGE_INK >> 8;
    if (k > 0.01f) fluxo00_luz(r, k * alpha);
  } else if (k > 0.01f) {
    GfxRect luz = { r.x - r.h * 0.9f, r.y - r.h * 0.9f, r.w + r.h * 1.8f, r.h * 2.8f };
    gfx_rect(luz, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ar, ag, ab,
             GFX_TOK_A(NV_C_ACCENT_GLOW) * k * alpha);
  }
  corRet(r, r.h * 0.5f, NV_C_GLASS_CHIP, (1.0f - k) * alpha);
  if (k > 0.01f) {
    if (papel) fluxo00_papel(r, r.h * 0.5f, k * alpha);
    else gfx_cor(r, 0.5f, fr, fg, fb, k * alpha);
  }
  tinta = tomLogin(NV_C_GLASS_FG_88, (tinta << 8) | 255u, k);   // repouso em $glass-fg-88
  float pad = r.w < 260.0f ? (float)NV_SP_FLOW00_COMPACT : LG_PAD;
  l = txt_linha_corta(LG_TXT(LABEL), rot, 255, 255, 255, 255, r.w - 2.0f * pad - iw);
  x = r.x + (r.w - iw - l.w) * 0.5f;
  alpha *= GFX_TOK_A(tinta);
  if (icone) {
    gfx_icone((GfxRect){ x, r.y + (r.h - LG_ICONE_CTA) * 0.5f, LG_ICONE_CTA, LG_ICONE_CTA },
              icone, GFX_TOK_RGB(tinta), alpha);
    x += iw;
  }
  txt_desenhar_tom(l, x, r.y + (r.h - l.h) * 0.5f, GFX_TOK_RGB(tinta), alpha);
}

// O CARTAO DE VIDRO (Dowc0/b8yM9/i3XWA): sombra externa $flow00-shadow com
// deslocamento (0, LG_SOMBRA_DY) e blur LG_SOMBRA_BLUR; por cima dela, dentro
// do cartao, a arte de fundo desfocada ($blur-surface, NV_BLUR_SURFACE);
// depois o halo e a vinheta da tela, o miolo $glass-modal
// e o fio $glass-divider. O $glass-modal (translucido) so existe SOBRE a
// camada de backdrop: sem ela (efeitos minimos, sem alvo de render, sem arte)
// o miolo e o fallback solido $glass-solid (DESIGN.md, vidro em fallback).
#define LG_SOMBRA_DY   24.0f
#define LG_SOMBRA_BLUR 60.0f
// 1 = a camada de backdrop desfocado foi desenhada dentro do cartao.
static int backdropDesfocado(GfxRect c, float raio, float alfa) {
  GLuint d;
  if (gfx_efeitos_minimos() || !fundoVeus.tex || fundoVeus.w <= 0 || fundoVeus.h <= 0) return 0;
  d = gfx_desfocado_tela(fundoVeus.tex, fundoVeus.cam, NV_BLUR_SURFACE);
  if (!d) return 0;
  gfx_tex_aspect_atual = (float)fundoVeus.w / (float)fundoVeus.h;
  gfx_rect(c, d, GFX_TELA_ARTE, 0, (float)NV_TELA_W / (float)NV_TELA_H, 0, raio / c.h,
           1, 1, 1, alfa);
  gfx_tex_aspect_atual = 0.0f;
  return 1;
}
static int cartao(GfxRect c) {
  GfxRect s = { c.x - LG_SOMBRA_BLUR, c.y + LG_SOMBRA_DY - LG_SOMBRA_BLUR,
                c.w + 2.0f * LG_SOMBRA_BLUR, c.h + 2.0f * LG_SOMBRA_BLUR };
  int vidro;
  int opacoA4 = !ajustes_vidro() && gfx_opt_a4_ativo() && gfx_opacidade_grupo >= 0.9995f;
  gfx_rect(s, 0, GFX_SOMBRA, 1.0f, 2.0f * LG_SOMBRA_BLUR, 0, ((float)NV_R_ISLAND + LG_SOMBRA_BLUR) / s.h,
           GFX_TOK_RGB(NV_C_FLOW00_SHADOW), GFX_TOK_A(NV_C_FLOW00_SHADOW));
  vidro = ajustes_vidro() && backdropDesfocado(c, (float)NV_R_ISLAND, 1.0f);
  float grupo = gfx_opacidade_grupo;
  gfx_opacidade_grupo = 1;
  desenharVeus();
  gfx_opacidade_grupo = grupo;
  if (!vidro && opacoA4)
    gfx_cor_painel(c, (float)NV_R_ISLAND / c.h, GFX_TOK_RGB(NV_C_GLASS_SOLID),
                   GFX_TOK_A(NV_C_GLASS_SOLID));
  else corRet(c, (float)NV_R_ISLAND, vidro ? NV_C_GLASS_MODAL : NV_C_GLASS_SOLID, 1.0f);
  aro(c, (float)NV_R_ISLAND, NV_C_GLASS_DIVIDER, 1.0f);
  return vidro;
}

// Painel do Começar, com raio e alfa do chamador. Os veus da tela ja foram
// pintados por login_fundo_spec_desenhar.
void login_vidro_desenhar(GfxRect c, float raio, float alfa, float sombra) {
  GfxRect s = { c.x - LG_SOMBRA_BLUR, c.y + LG_SOMBRA_DY - LG_SOMBRA_BLUR,
                c.w + 2.0f * LG_SOMBRA_BLUR, c.h + 2.0f * LG_SOMBRA_BLUR };
  int vidro;
  gfx_rect(s, 0, GFX_SOMBRA, 1.0f, 2.0f * LG_SOMBRA_BLUR, 0, (raio + LG_SOMBRA_BLUR) / s.h,
           GFX_TOK_RGB(NV_C_FLOW00_SHADOW), GFX_TOK_A(NV_C_FLOW00_SHADOW) * alfa);
  vidro = ajustes_vidro() && backdropDesfocado(c, raio, alfa);
  if (vidro && sombra > 0.0f) corRet(c, raio, NV_C_BG_NEUTRAL, sombra * alfa);
  corRet(c, raio, vidro ? NV_C_GLASS_MODAL : NV_C_GLASS_SOLID, alfa);
  aro(c, raio, NV_C_GLASS_DIVIDER, alfa);
}

// "Entrar na sua conta" com o tracking de -0,6 da prancha.
static void tituloCartao(float x, float y, float larg, float a) {
  const char *t = i18n("Entrar na sua conta");
  TxtLinha l = txt_linha(LG_TXT(DISPLAY), t, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float w = txt_tracking(LG_TXT(DISPLAY), t, GFX_TOK_BYTES(NV_C_GLASS_FG), -1.0f, 0, 1.0f,
                         (float)NV_TRACKING_FLOW00_DISPLAY);
  txt_tracking(LG_TXT(DISPLAY), t, GFX_TOK_BYTES(NV_C_GLASS_FG), x + (larg - w) * 0.5f,
               y + (LG_CAIXA(DISPLAY, LG_LEAD_AUTO) - l.h) * 0.5f, a, (float)NV_TRACKING_FLOW00_DISPLAY);
}

// Cabecalho: kicker (opcional), titulo e subtitulo (opcional). Devolve a altura.
static float cabecalho(float x, float y, float larg, const char *kicker, const char *sub, int desenhar) {
  float y0 = y;
  if (kicker) {
    const char *k = i18n(kicker);
    float w = txt_tracking(LG_TXT(LABEL_S), k, GFX_TOK_BYTES(NV_C_GLASS_FG_55), -1.0f, 0, 1.0f,
                           (float)NV_TRACKING_FLOW00_KICKER);
    float caixa = LG_CAIXA(LABEL_S, LG_LEAD_AUTO);
    if (desenhar) {
      TxtLinha l = txt_linha(LG_TXT(LABEL_S), k, GFX_TOK_BYTES(NV_C_GLASS_FG_55), 255);
      txt_tracking(LG_TXT(LABEL_S), k, GFX_TOK_BYTES(NV_C_GLASS_FG_55), x + (larg - w) * 0.5f,
                   y + (caixa - l.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55), (float)NV_TRACKING_FLOW00_KICKER);
    }
    y += caixa + (float)NV_SP_BUTTONS;
  }
  if (desenhar && !somenteConteudo) tituloCartao(x, y, larg, 1.0f);
  y += LG_CAIXA(DISPLAY, LG_LEAD_AUTO);
  if (sub) {
    y += (float)NV_SP_BUTTONS;
    y += paragrafo(LG_TXT(BODY_L), LG_CAIXA(BODY_L, LG_LEAD_AUTO), sub, NV_C_GLASS_MUT,
                   x, y, larg, 1, desenhar ? 1.0f : 0.0f, 2);
  }
  return y - y0;
}

// Circulo do icone de estado: tinta vermelha nos erros, chip neutro no resto.
static void circulo(float cx, float y, float lado, const char *icone, int erro, float giro) {
  GfxRect c = { cx - lado * 0.5f, y, lado, lado };
  float il = lado * LG_ICONE_ESTADO / LG_CIRCULO;
  GfxRect i = { cx - il * 0.5f, y + (lado - il) * 0.5f, il, il };
  unsigned cor = erro ? NV_C_STATUS_RED : NV_C_GLASS_FG;
  corRet(c, lado * 0.5f, erro ? NV_C_STATUS_RED_TINT : NV_C_GLASS_CHIP, 1.0f);
  if (giro != 0.0f) gfx_girar(giro, cx, y + lado * 0.5f);
  gfx_icone(i, icone, GFX_TOK_RGB(cor), GFX_TOK_A(cor));
  if (giro != 0.0f) gfx_sem_girar();
}

// BLOCO DE ESTADO (j97lS, zUuc6, efx73, ljmO9, pRoie, yRf5i): caixa interna de
// vidro com o circulo e a mensagem. `extra1` (vermelho) e `extra2` (mut) so
// existem sem servidor (j97lS): ali o circulo e maior (icone + $sp-flow00-row
// de cada lado), o topo ganha $sp-in-badge e o circulo fica a $sp-blocks da
// mensagem; nos estados do QR o circulo (icone + $sp-blocks) fica a $sp-items.
static float blocoEstado(float x, float y, float larg, const char *icone, int erro,
                         const char *msg, const char *extra1, const char *extra2,
                         float giro, int desenhar, int vidro) {
  float lado = extra1 ? LG_ICONE_ESTADO + 2.0f * (float)NV_SP_FLOW00_ROW : LG_CIRCULO;
  float topo = extra1 ? LG_PAD + (float)NV_SP_IN_BADGE : LG_PAD;
  float gap = extra1 ? (float)NV_SP_BLOCKS : (float)NV_SP_ITEMS;
  float in = larg - 2.0f * LG_PAD, h = topo + lado + gap, yy;
  TxtEstilo est = LG_TXT(TITLE);
  float lead = LG_CAIXA(TITLE, LG_LEAD_AUTO);
  float hMsg = paragrafo(est, lead, msg, NV_C_GLASS_FG, x + LG_PAD, 0, in, 1, 0.0f, 2);
  float h1 = extra1 ? paragrafo(LG_TXT(BODY_L_STRONG), LG_CAIXA(BODY_L_STRONG, NV_LEADING_FLOW00_NORMAL),
                                extra1, NV_C_STATUS_RED, x + LG_PAD, 0, in, 1, 0.0f, 3) : 0.0f;
  float h2 = extra2 ? paragrafo(LG_TXT(BODY), LG_CAIXA(BODY, NV_LEADING_FLOW00_NORMAL),
                                extra2, NV_C_GLASS_FG_66, x + LG_PAD, 0, in, 1, 0.0f, 3) : 0.0f;
  h += hMsg + (extra1 ? (float)NV_SP_IN_BADGE + h1 : 0.0f) + (extra2 ? (float)NV_SP_IN_BADGE + h2 : 0.0f) + LG_PAD;
  if (!desenhar) return h;
  { GfxRect b = { x, y, larg, h };
    corRet(b, (float)NV_R_CONTAINER, vidro ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, 1.0f);
    aro(b, (float)NV_R_CONTAINER, NV_C_GLASS_DIVIDER, 1.0f); }
  circulo(x + larg * 0.5f, y + topo, lado, icone, erro, giro);
  yy = y + topo + lado + gap;
  yy += paragrafo(est, lead, msg, extra1 ? NV_C_GLASS_FG : erro ? NV_C_STATUS_RED : NV_C_GLASS_FG_88,
                  x + LG_PAD, yy, in, 1, 1.0f, 2);
  if (extra1) {
    yy += (float)NV_SP_IN_BADGE;
    yy += paragrafo(LG_TXT(BODY_L_STRONG), LG_CAIXA(BODY_L_STRONG, NV_LEADING_FLOW00_NORMAL),
                    extra1, NV_C_STATUS_RED, x + LG_PAD, yy, in, 1, 1.0f, 3);
  }
  if (extra2) {
    yy += (float)NV_SP_IN_BADGE;
    paragrafo(LG_TXT(BODY), LG_CAIXA(BODY, NV_LEADING_FLOW00_NORMAL),
              extra2, NV_C_GLASS_FG_66, x + LG_PAD, yy, in, 1, 1.0f, 3);
  }
  return h;
}

// Dica de tecla: "[Back] Exit Nuvio".
static float dicaTecla(float x, float y, float larg, const char *tecla, const char *acao, int desenhar) {
  float caixa = LG_CAIXA(CAPTION, LG_LEAD_AUTO) + 2.0f * (float)NV_SP_FLOW00_HAIRLINE;
  TxtLinha t, a;
  float cw, total, xx;
  if (!desenhar) return caixa;
  t = txt_linha(LG_TXT(CAPTION_STRONG), tecla, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  a = txt_linha(LG_TXT(CAPTION), acao, GFX_TOK_BYTES(NV_C_GLASS_FG_55), 255);
  cw = t.w + 2.0f * (float)NV_SP_IN_BADGE;
  total = cw + (float)NV_SP_IN_BADGE + a.w;
  xx = x + (larg - total) * 0.5f;
  corRet((GfxRect){ xx, y, cw, caixa }, (float)NV_R_BADGE, NV_C_GLASS_KEY, 1.0f);
  txt_desenhar_alpha(t, xx + (float)NV_SP_IN_BADGE, y + (caixa - t.h) * 0.5f, 1.0f);
  txt_desenhar_alpha(a, xx + cw + (float)NV_SP_IN_BADGE, y + (caixa - a.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
  return caixa;
}

static GfxRect cartaoCentrado(float w, float h) {
  float maxW = NV_TELA_W - 2.0f * LG_PAD;
  if (w > maxW) w = maxW;
  return (GfxRect){ (NV_TELA_W - w) * 0.5f, (NV_TELA_H - h) * 0.5f, w, h };
}

// --- vista: sem servidor (j97lS) --------------------------------------------
// Este caso e de COMPILACAO, nao do usuario: o pacote saiu sem a configuracao
// do servidor. Dizer "erro ao entrar" mandaria a pessoa tentar de novo para
// sempre contra algo que nunca vai funcionar.
static void desenharSemServidor(void) {
  float in = LG_CARTAO_W - 2.0f * LG_PAD;
  float hCab = cabecalho(0, 0, in, "BEM-VINDO", NULL, 0);
  float hBloco = blocoEstado(0, 0, in, "aj_server-off", 1, "O login não está disponível",
                             "Este pacote foi montado sem servidor.",
                             "Quem gerou o pacote precisa informar a URL e a chave do projeto.", 0.0f, 0, 0);
  float hDica = dicaTecla(0, 0, in, "", "", 0);
  float h = LG_PAD + hCab + LG_GAP + hBloco + LG_GAP + LG_CTA_H + LG_GAP + hDica + LG_PAD, x, y;
  GfxRect c = cartaoCentrado(LG_CARTAO_W, h);
  in = c.w - 2.0f * LG_PAD;
  if (medirPainel) { painelAlvo = c; return; }
  int vidro = vidroMotion;
  x = c.x + LG_PAD; y = c.y + LG_PAD;
  y += cabecalho(x, y, in, "BEM-VINDO", NULL, 1) + LG_GAP;
  y += blocoEstado(x, y, in, "aj_server-off", 1, "O login não está disponível",
                   "Este pacote foi montado sem servidor.",
                   "Quem gerou o pacote precisa informar a URL e a chave do projeto.", 0.0f, 1, vidro) + LG_GAP;
  cta((GfxRect){ x, y, in, LG_CTA_H }, lg21.ativa ? "Voltar" : "Sair", lg21.ativa ? "aj_arrow-left" : "aj_log-out", animFocoQr[QF_SAIR],
      focoQr == QF_SAIR, 0, 1.0f, ptFocoQr, QF_SAIR);
  y += LG_CTA_H + LG_GAP;
  dicaTecla(x, y, in, i18n("Voltar"), i18n(lg21.ativa ? "Voltar para o login" : "Sair do Nuvio"), 1);
}

// --- vistas de estado do QR (ljmO9, pRoie, yRf5i, zUuc6, efx73) -------------
// A linha da sonda TLS na vista de erro (#737): so faz sentido quando a classe
// da falha e TLS — a etiqueta "[TLS;" e montada por anexarTransporte (sessao.c)
// e nao passa por i18n, entao o casamento e estavel. Funcao pura, testada no
// harness do Fluxo 00 sem gfx.
static int lgCompSonda(const char *det, const int r3[3], char *out, size_t n) {
  if (!det || !r3 || !strstr(det, "[TLS;")) return 0;
  snprintf(out, n, "sonda tls: bundle=%d sistema=%d semca=%d", r3[0], r3[1], r3[2]);
  return 1;
}
static void desenharEstadoQr(LgVista v) {
  const char *icone, *msg;
  int erro = 0, n = 0, i;
  float in = LG_CARTAO_W - 2.0f * LG_PAD, giro = 0.0f, h, x, y, hb;
  GfxRect c;
  static const int ERRO_ALVOS[2] = { QF_RETRY, QF_EMAIL };
  // O MOTIVO EXATO DA FALHA NA TELA (#737). sessao_erro() existe "para a tela
  // mostrar" (sessao.h) e nunca era lida: a vista de erro do QR saia so com a
  // frase generica, e quem nao entra no app nao envia log — o relato chegava
  // sem o curl/classe que decide a triagem (o #737 e curl 35 no login). Na
  // falha de TLS a sonda de tres vias (bundle/sistema/semca) fecha o desenho:
  // ela termina alguns segundos depois do erro e entra sozinha no redesenho,
  // e uma foto da tela carrega a mesma evidencia do log. extra1/extra2 sao as
  // linhas de detalhe que blocoEstado ja mede e desenha (a vista sem servidor
  // usa as duas). Sonar sem TLS na classe nao faz sentido: resultado velho de
  // uma sonda anterior nunca pinta numa falha de DNS/timeout.
  const char *extra1 = NULL, *extra2 = NULL;
  char sondaTxt[96];
  if (v == LV_ERRO_REDE) {
    const char *det = sessao_erro();
    if (det && det[0]) extra1 = det;
    int r3[3];
    if (sessao_sonda_tls(r3) && lgCompSonda(det, r3, sondaTxt, sizeof sondaTxt))
      extra2 = sondaTxt;
  }
  switch (v) {
    case LV_PEDINDO: icone = "aj_loader-circle"; msg = "Preparando o código…"; n = 1;
      if (!anim_politica_reduzida) giro = pulso * 2.0f;
      break;
    case LV_TROCANDO: icone = "aj_circle-check"; msg = "Autorizado. Entrando…"; break;
    case LV_PRONTO: icone = "aj_circle-check"; msg = "Pronto."; break;
    case LV_EXPIRADO: icone = "aj_timer-off"; msg = "o código expirou"; erro = 1; n = 2; break;
    default:
      icone = "aj_wifi-off"; msg = "Não consegui falar com o servidor."; erro = 1; n = 2;
      if (lg21.ativa && lgMotivo() == SES_QR_RECUSA) { icone = "aj_circle-alert"; msg = "Acesso recusado"; }
      break;
  }
  hb = blocoEstado(0, 0, in, icone, erro, msg, extra1, extra2, 0.0f, 0, 0);
  h = LG_PAD + cabecalho(0, 0, in, NULL, NULL, 0) + LG_GAP + hb +
      (n ? LG_GAP + n * LG_CTA_H + (n - 1) * (float)NV_SP_BUTTONS : 0.0f) + LG_PAD;
  c = cartaoCentrado(LG_CARTAO_W, h);
  in = c.w - 2.0f * LG_PAD;
  if (medirPainel) { painelAlvo = c; return; }
  int vidro = vidroMotion;
  x = c.x + LG_PAD; y = c.y + LG_PAD;
  y += cabecalho(x, y, in, NULL, NULL, 1) + LG_GAP;
  y += blocoEstado(x, y, in, icone, erro, msg, extra1, extra2, giro, 1, vidro);
  if (!n) return;
  y += LG_GAP;
  for (i = 0; i < n; i++) {
    int alvo = n == 1 ? QF_EMAIL : ERRO_ALVOS[i];
    if (alvo == QF_RETRY)
      cta((GfxRect){ x, y, in, LG_CTA_H }, "Tentar de novo", "aj_rotate-cw", animFocoQr[alvo],
          focoQr == alvo, 0, 1.0f, ptFocoQr, alvo);
    else
      cta((GfxRect){ x, y, in, LG_CTA_H }, "Entrar com e-mail e senha", "aj_mail", animFocoQr[alvo],
          focoQr == alvo, 0, 1.0f, ptFocoQr, alvo);
    y += LG_CTA_H + (float)NV_SP_BUTTONS;
  }
}

// --- vista: QR aguardando (l0neOt, FcGTH, iRxk3, TGcJ5, gn4Wi) --------------
#define LG_CAIXA_CAPTION LG_CAIXA(CAPTION, NV_LEADING_FLOW00_NORMAL)
static float colunaQrAltura(void) {
  return LG_QR_MOLDURA + (float)NV_SP_BUTTONS + LG_CAIXA_CAPTION + (float)NV_SP_BUTTONS +
         LG_CAIXA_CAPTION + (float)NV_SP_ITEMS + LG_CTA_H;
}
// O QR, o endereco em texto, o sinal de vida e a pilula do e-mail. `larg` e a
// largura da coluna (520 ao lado da coluna remota, o cartao inteiro sem ela).
static void colunaQr(float x, float y, float larg, int vidro) {
  const char *url = lgUrl();
  float cx = x + larg * 0.5f;
  GfxRect papel = { cx - LG_QR_MOLDURA * 0.5f, y, LG_QR_MOLDURA, LG_QR_MOLDURA };
  if (gerarTexQr()) {
    // A textura ja traz a margem de 4 modulos (qrtex.h), branca como o papel:
    // ela cobre o papel inteiro, recuada so o bastante para o canto quadrado
    // ficar dentro do canto redondo (r * (1 - 1/raiz de 2)). Os modulos ficam
    // um pouco menores que os 332 da prancha, e a zona de silencio fica inteira.
    float recuo = (float)NV_R_CONTAINER * (1.0f - 0.70710678f), lado = LG_QR_MOLDURA - 2.0f * recuo;
    GfxRect r = { cx - lado * 0.5f, y + recuo, lado, lado };
    corRet(papel, (float)NV_R_CONTAINER, NV_C_QR_PAPER, 1.0f);
    gfx_tex_aspect_atual = 0.0f;   // 1:1, sem recorte
    GfxRecorteAnt recorte = gfx_recorte_dentro(r.x, r.y, r.w, r.h * entradaColuna[1]);
    gfx_rect(r, texQr, GFX_SNAP, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0, 1.0f);
    gfx_recorte_voltar(recorte);
  } else {
    // gn4Wi: a placa de vidro no lugar do papel, com o aviso. Nenhum alvo
    // invisivel: a pilula do e-mail continua sendo o unico.
    float hTxt = LG_CAIXA(TITLE, NV_LEADING_FLOW00_TIGHT);
    float yy = y + (LG_QR_MOLDURA - LG_CIRCULO - (float)NV_SP_BLOCKS - hTxt) * 0.5f;
    corRet(papel, (float)NV_R_CONTAINER, vidro ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, 1.0f);
    circulo(cx, yy, LG_CIRCULO, "aj_qr-code", 1, 0.0f);
    yy += LG_CIRCULO + (float)NV_SP_BLOCKS;
    linha(LG_TXT(TITLE), hTxt, "não consegui desenhar o código", NV_C_STATUS_RED,
          papel.x + (float)NV_SP_ITEMS, yy, papel.w - 2.0f * (float)NV_SP_ITEMS, 1, 1.0f);
  }
  y += LG_QR_MOLDURA + (float)NV_SP_BUTTONS;
  // O endereco em texto e a saida de emergencia de quem nao tem camera — nao
  // e o caminho principal, e por isso vem em corpo pequeno.
  if (url[0]) linha(LG_TXT(CAPTION), LG_CAIXA_CAPTION, url, NV_C_GLASS_FG_66, x, y, larg, 1, 1.0f);
  y += LG_CAIXA_CAPTION + (float)NV_SP_BUTTONS;
  // Sinal de vida. Sem ele a tela fica parada por minutos e parece travada —
  // e a pessoa reinicia o app no meio do login. Respiracao lenta (ciclo de
  // 2s), nao piscada: piscar em texto de espera le como alerta.
  { TxtLinha l = txt_linha(LG_TXT(CAPTION), "Aguardando a autorização…", GFX_TOK_BYTES(NV_C_GLASS_FG_55), 255);
    float ponto = 2.0f * (float)NV_R_FLOW00_DOT, gap = (float)NV_SP_IN_BADGE;
    float total = ponto + gap + l.w, xx = cx - total * 0.5f;
    float a = ajustes_animacoes_reduzidas() ? 0.85f : 0.65f + 0.20f * sinf(pulso * 6.2831853f * 1000.0f / NV_MOTION_BREATHE_MS);
    corRet((GfxRect){ xx, y + (LG_CAIXA_CAPTION - ponto) * 0.5f, ponto, ponto }, (float)NV_R_FLOW00_DOT,
           NV_C_GLASS_FG, a);
    txt_desenhar_alpha(l, xx + ponto + gap, y + (LG_CAIXA_CAPTION - l.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55)); }
  y += LG_CAIXA_CAPTION + (float)NV_SP_ITEMS;
  cta((GfxRect){ x, y, larg, LG_CTA_H }, "Entrar com e-mail e senha", "aj_mail",
      animFocoQr[QF_EMAIL], focoQr == QF_EMAIL, 0, 1.0f, ptFocoQr, QF_EMAIL);
}

// CODIGO DE 6 DIGITOS (parear.h), a direita do QR: para quem vai configurar
// esta TV de longe. A pessoa na frente da TV so precisa DITAR seis numeros.
// A coluna fica disponivel durante a renovacao. Devolve a altura; `desenhar`
// 0 so mede.
static float desenharCodigoAjuda(float x, float y, float larg, int desenhar) {
  const char *cod = codigoVista(), *pag = paginaVista();
  float y0 = y, a = desenhar ? 1.0f : 0.0f;
  float leadL = LG_CAIXA(BODY, NV_LEADING_FLOW00_NORMAL), caixaCod = LG_CAIXA(HERO, LG_LEAD_AUTO);
  y += paragrafo(LG_TXT(TITLE), LG_CAIXA(TITLE, NV_LEADING_FLOW00_TIGHT),
                 "Alguém vai configurar esta TV de longe?", NV_C_GLASS_FG, x, y, larg, 0, a, 2);
  y += (float)NV_SP_BUTTONS;
  y += paragrafo(LG_TXT(BODY), LG_CAIXA(BODY, LG_LEAD_AUTO), "Diga estes números para a pessoa:", NV_C_GLASS_FG_66, x, y, larg, 0, a, 2);
  y += (float)NV_SP_BLOCKS;
  if (desenhar) {
    const char *s = cod[0] ? cod : renovando == 1 ? codigoAnterior : "--- ---";
    if (s[0] && codigoOp > 0.0f) {
      unsigned cor = cod[0] || renovando == 1 ? NV_C_GLASS_FG : NV_C_GLASS_MUT;
      TxtLinha l = txt_linha_bruta(LG_TXT(HERO), s, GFX_TOK_BYTES(cor), 255);
      float dy = ajustes_animacoes_reduzidas() ? 0 : (1 - codigoChegada) * NV_SP_IN_BADGE;
      txt_tracking(LG_TXT(HERO), s, GFX_TOK_BYTES(cor), x, y + (caixaCod - l.h) * 0.5f + dy,
                   codigoOp * codigoChegada, (float)NV_TRACKING_FLOW00_CODE);
    }
    if (renovando == 1)
      linha(LG_TXT(TITLE), caixaCod, "Gerando um código novo…", NV_C_GLASS_FG_45, x, y, larg, 0, 1 - codigoOp);
  }
  y += caixaCod + (float)NV_SP_BLOCKS;
  if (renovando == 2) {
    // iRxk3: o aviso vermelho entre o codigo e o endereco.
    float ic = LG_CAIXA(BODY, 1.0f), iw = ic + (float)NV_SP_IN_BADGE, hAviso;
    if (desenhar)
      gfx_icone((GfxRect){ x, y + (leadL - ic) * 0.5f, ic, ic }, "aj_circle-alert",
                GFX_TOK_RGBA(NV_C_STATUS_RED));
    hAviso = paragrafo(LG_TXT(BODY), leadL,
                       "Não consegui gerar um código novo. Novo código tenta de novo; o QR da esquerda continua valendo.",
                       NV_C_STATUS_RED, x + iw, y, larg - iw, 0, a, 3);
    y += hAviso + (float)NV_SP_ITEMS;
  }
  y += paragrafo(LG_TXT(BODY), leadL,
                 "Ela digita os números neste endereço e entra com a conta que vai ficar nesta TV:",
                 NV_C_GLASS_FG_66, x, y, larg, 0, a, 3);
  y += (float)NV_SP_BUTTONS;
  if (desenhar) {
    TxtLinha l = txt_linha_corta(LG_TXT(SECTION), pag, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
    txt_desenhar_alpha(l, x, y + (LG_CAIXA(SECTION, NV_LEADING_FLOW00_TIGHT) - l.h) * 0.5f, 1.0f);
  }
  y += LG_CAIXA(SECTION, NV_LEADING_FLOW00_TIGHT) + (float)NV_SP_BLOCKS;
  if (desenhar) {
    float w = larg < LG_NOVO_W ? larg : LG_NOVO_W;
    cta((GfxRect){ x, y, w, LG_CTA_H }, "Novo código", "aj_refresh-cw", animFocoQr[QF_NOVO],
        focoQr == QF_NOVO, 0, 1.0f, ptFocoQr, QF_NOVO);
  }
  y += LG_CTA_H;
  return y - y0;
}

static void desenharAguardando(void) {
  int largo = conteudoAntigo ? largoAntes : qrTemNovo();
  float w = largo ? lgCartaoLargoW((float)NV_TELA_W) : LG_CARTAO_W, in = w - 2.0f * LG_PAD;
  const char *sub = "Aponte a câmera do celular para o código:";
  float hCab = cabecalho(0, 0, in, NULL, sub, 0), hCol = colunaQrAltura(), hDir = 0.0f, hCorpo, x, y;
  float colW = largo ? LG_COL_QR_W : in;
  float xDir = LG_COL_DIR_X;
  GfxRect c;
  if (largo) hDir = desenharCodigoAjuda(0, 0, in - xDir, 0);
  hCorpo = hCol > hDir ? hCol : hDir;
  c = cartaoCentrado(w, LG_PAD + hCab + LG_GAP + hCorpo + LG_PAD);
  in = c.w - 2.0f * LG_PAD;
  if (!largo) colW = in;
  if (medirPainel) { painelAlvo = c; return; }
  int vidro = vidroMotion;
  x = c.x + LG_PAD; y = c.y + LG_PAD;
  float grupo = gfx_opacidade_grupo;
  float dyQr = (1 - entradaColuna[1]) * NV_MOTION_ENTER_DY * 0.5f;
  float dyDir = (1 - entradaColuna[2]) * NV_MOTION_ENTER_DY * 0.5f;
  gfx_opacidade_grupo = grupo * entradaColuna[1];
  y += cabecalho(x, y + dyQr, in, NULL, sub, 1) + LG_GAP;
  colunaQr(x, y + dyQr + (hCorpo - hCol) * 0.5f, colW, vidro);
  gfx_opacidade_grupo = grupo * entradaColuna[2];
  if (largo) {
    float xd = x + LG_COL_QR_W + (float)NV_SP_FLOW00_QR_COLUMNS;
    corRet((GfxRect){ xd, y + LG_PAD + dyDir, (float)NV_BORDER_FLOW00_HAIRLINE, hCorpo - 2.0f * LG_PAD }, 0.0f,
           NV_C_GLASS_DIVIDER, 1.0f);
    desenharCodigoAjuda(x + xDir, y + dyDir + (hCorpo - hDir) * 0.5f, in - xDir, 1);
  }
  gfx_opacidade_grupo = grupo;
}

// --- modo e-mail (P4iOpp e variantes) ----------------------------------------
// P4iOpp/i3XWA/Lc33B: rotulo $txt-label (em foco $glass-fg, fora $glass-fg-66),
// $sp-in-badge ate a caixa de 72; caixa em repouso $glass-key com o fio
// $glass-divider, em foco $glass-seg-on com o anel do acento; padding
// 0/$sp-buttons/0/$sp-blocks; valor $txt-body. Entre os campos, $sp-blocks.
#define LG_CAIXA_ROTULO LG_CAIXA(LABEL, LG_LEAD_AUTO)
static float campoAltura(void) { return LG_CAIXA_ROTULO + (float)NV_SP_IN_BADGE + LG_CAMPO_H; }
static float mostrarLargura(void);

static void campo(float x, float y, float larg, int i, const char *rotulo, const char *valor,
                  int oculto, int ime) {
  int editando = ime == i;
  float k = ime < 0 ? animFoco[i] : (float)editando, ar, ag, ab;
  GfxRect cx = { x, y + LG_CAIXA_ROTULO + (float)NV_SP_IN_BADGE, larg, LG_CAMPO_H };
  { float kr = ime >= 0 ? k : i == LE_SENHA ? fminf(1.0f, k + animFoco[LE_MOSTRAR]) : k;
    unsigned cor = tomLogin(NV_C_GLASS_FG_66, NV_C_GLASS_FG, kr);
    TxtLinha l = txt_linha_corta(LG_TXT(BODY_L), rotulo, 255, 255, 255, 255, larg);
    txt_desenhar_tom(l, x, y + (LG_CAIXA_ROTULO - l.h) * 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor)); }
  if (!teclado_aberto() && !conteudoAntigo && !gfx_transformado()) {
    ponteiro_alvo(cx.x, y, cx.w, cx.h + (cx.y - y), ptFocoEmail, NULL, i, 0);
    cx.x += deslocX(foco == i); cx.y += deslocY(foco == i);
  }
  float raio = ime >= 0 ? NV_R_TILE : NV_R_CARD;
  corRet(cx, raio, NV_C_GLASS_KEY, 1.0f - k);
  aro(cx, raio, NV_C_GLASS_DIVIDER, 1.0f - k);
  if (k > 0.01f) {
    ajustes_acento(&ar, &ag, &ab);
    if (fluxo00_padrao(ar, ag, ab)) fluxo00_campo(cx, raio, k);
    else {
      corRet(cx, raio, NV_C_GLASS_SEG_ON, k);
      gfx_anel(cx, raio / cx.h, (float)NV_FOCUS_RING_W, ar, ag, ab, k);
    }
  }
  if (valor[0] || editando) {
    char pontos[TECLADO_LONGO * 3 + 1];
    TxtLinha t;
    float pad = (float)NV_SP_BLOCKS;
    float lv = cx.w - pad - (float)NV_SP_BUTTONS -
               (i == LE_SENHA ? mostrarLargura() + (float)NV_SP_BUTTONS : 0.0f);
    const char *visivel = valor;
    if (oculto) {
      size_t j, n = strlen(valor);
      for (j = 0; j < n && j < TECLADO_LONGO; j++) memcpy(pontos + j * 3, "\xE2\x80\xA2", 3);
      pontos[j * 3] = 0;
      visivel = pontos;
    }
    float cursor = 0.0f;
    if (visivel[0]) {
      t = txt_linha_bruta(LG_TXT(BODY_L), visivel, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      cursor = t.w;
      if (editando) {
        char prefixo[sizeof pontos];
        if (st_cursor_prefixo(ST_TECLADO, visivel, prefixo, sizeof prefixo))
          cursor = txt_linha_bruta(LG_TXT(BODY_L), prefixo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255).w;
      }
    }
    float reserva = editando ? NV_SP_ICON_LABEL + NV_FOCUS_RING_W : 0.0f;
    float desloc = visivel[0] ? fminf(fmaxf(cursor - lv + reserva, 0.0f), cursor) : 0.0f;
    gfx_recorte(cx.x + pad, cx.y, lv, cx.h);
    if (visivel[0]) txt_desenhar_alpha(t, cx.x + pad - desloc, cx.y + (cx.h - t.h) * 0.5f, 1.0f);
    if (editando) {
      float altura = (float)NV_SP_FLOW00_QR_ROW;
      ajustes_acento(&ar, &ag, &ab);
      gfx_cor((GfxRect){ floorf(cx.x + pad + cursor - desloc + (visivel[0] ? NV_SP_ICON_LABEL : 0.0f)),
                         roundf(cx.y + (cx.h - altura) * 0.5f), NV_FOCUS_RING_W, altura },
              (float)NV_BORDER_FLOW00_HAIRLINE / altura, ar, ag, ab, 1.0f);
    }
    gfx_sem_recorte();
  }
}

// "Mostrar/Ocultar" dentro do campo de senha, a direita (como nos sites):
// pilula $glass-chip de LG_MOSTRAR_H, padding 0/$sp-flow00-compact, rotulo
// $txt-label-s em $glass-fg-88; no foco, o acento com a tinta adaptativa.
static float mostrarLargura(void) {
  float a = (float)txt_largura(LG_TXT(LABEL_S), i18n("Mostrar"));
  float b = (float)txt_largura(LG_TXT(LABEL_S), i18n("Ocultar"));
  return (a > b ? a : b) + 2.0f * (float)NV_SP_FLOW00_COMPACT;
}
static void mostrar(float xCampo, float yCampo, float larg, int ime) {
  float k = ime ? 0.0f : animFoco[LE_MOSTRAR], ar, ag, ab, bw = mostrarLargura();
  float alpha = ime ? GFX_TOK_A(NV_C_GLASS_FG_38) : 1.0f;
  unsigned tinta = tintaFocoLogin();
  GfxRect cx = { xCampo, yCampo + LG_CAIXA_ROTULO + (float)NV_SP_IN_BADGE, larg, LG_CAMPO_H };
  GfxRect b = { cx.x + cx.w - (float)NV_SP_BUTTONS - bw, cx.y + (LG_CAMPO_H - LG_MOSTRAR_H) * 0.5f,
                bw, LG_MOSTRAR_H };
  TxtLinha l;
  if (!teclado_aberto() && !conteudoAntigo && !gfx_transformado()) {
    ponteiro_alvo(b.x, b.y, b.w, b.h, ptFocoEmail, NULL, LE_MOSTRAR, 0);
    b.x += deslocX(foco == LE_MOSTRAR); b.y += deslocY(foco == LE_MOSTRAR);
  }
  corRet(b, b.h * 0.5f, NV_C_GLASS_CHIP, (1.0f - k) * alpha);
  if (k > 0.01f) {
    float fr, fg, fb;
    ajustes_acento(&ar, &ag, &ab);
    if (fluxo00_padrao(ar, ag, ab)) {
      tinta = NV_C_P8_MANAGE_INK >> 8;
      fluxo00_papel(b, b.h * 0.5f, k * alpha);
    } else {
      loginAcentoFocado(ar, ag, ab, 0, &fr, &fg, &fb);
      gfx_cor(b, 0.5f, fr, fg, fb, k * alpha);
    }
  }
  tinta = tomLogin(NV_C_GLASS_FG_88, (tinta << 8) | 255u, k);
  l = txt_linha(LG_TXT(LABEL_S), senhaVisivel ? "Ocultar" : "Mostrar", 255, 255, 255, 255);
  txt_desenhar_tom(l, b.x + (b.w - l.w) * 0.5f, b.y + (b.h - l.h) * 0.5f, GFX_TOK_RGB(tinta),
                   alpha * GFX_TOK_A(tinta));
}

// A linha de erro do formulario: icone e texto, a esquerda, alinhados ao texto
// dos campos. Vermelha nas falhas; mut no aviso local de campo vazio (eBRl8).
static const char *iconeErro(SesEmailErro c) {
  return c == SES_EMAIL_ERRO_LIMITE ? "aj_timer" :
         c == SES_EMAIL_ERRO_NAO_CONFIRMADO ? "aj_mail-warning" : "aj_circle-alert";
}
static float linhaErro(float x, float y, float larg, const char *msg, const char *icone, int local, int desenhar) {
  float lead = LG_CAIXA(BODY_L_STRONG, NV_LEADING_FLOW00_NORMAL), ic = LG_CAIXA(BODY_L, 1.0f);
  float pad = (float)NV_SP_BLOCKS, iw = ic + (float)NV_SP_IN_BADGE;
  unsigned cor = local ? NV_C_GLASS_FG_66 : NV_C_STATUS_RED;
  TxtEstilo est = local ? LG_TXT(BODY_L) : LG_TXT(BODY_L_STRONG);
  float h = txt_bloco_corta(est, msg, GFX_TOK_BYTES(cor), x + pad + iw, y, larg - 2.0f * pad - iw, lead,
                            desenhar ? GFX_TOK_A(cor) : 0.0f, 3);
  if (desenhar) gfx_icone((GfxRect){ x + pad, y + (lead - ic) * 0.5f, ic, ic }, icone, GFX_TOK_RGBA(cor));
  return h;
}

static void desenharEmail(void) {
  SesEstado st = lgEstado();
  int enviando = st == SES_EMAIL || (conteudoAntigo && lgLogada());
  const char *falha = mostrarErroEmail && !enviando ? lgErroEmail() : "";
  int temAviso = aviso[0] != 0, temFalha = !temAviso && falha[0];
  float in = LG_CARTAO_W - 2.0f * LG_PAD, hErro = 0.0f, h, x, y;
  const char *sub = "Use o e-mail e a senha da sua conta Nuvio.";
  float leadDica = LG_CAIXA(BODY_L, NV_LEADING_FLOW00_NORMAL);
  // X2reta: "Entrando…" esmaecido; o QR, inativo no envio, mais apagado ainda.
  float alfaEntrar = enviando ? GFX_TOK_A(NV_C_GLASS_FG_62) : 1.0f;
  float alfaQr = enviando ? GFX_TOK_A(NV_C_GLASS_FG_32) : 1.0f;
  int tipoIme = teclado_credencial_ime();
  int ime = tipoIme == TECLADO_TIPO_EMAIL ? LE_EMAIL : tipoIme == TECLADO_TIPO_SENHA ? LE_SENHA : -1;
  int ctasFocaveis = ime < 0;
  GfxRect c;
  if (gradeVis >= 1.0f && !email[0] && campoAberto == LE_EMAIL) {
    if (medirPainel) painelAlvo = (GfxRect){0};
    return;
  }
  if (temAviso) hErro = linhaErro(0, 0, in, aviso, "aj_circle-alert", 1, 0);
  else if (temFalha) hErro = linhaErro(0, 0, in, falha, iconeErro(lgClasse()), 0, 0);
  h = LG_PAD + cabecalho(0, 0, in, "BEM-VINDO DE VOLTA", sub, 0) + LG_GAP +
      2.0f * campoAltura() + (float)NV_SP_BLOCKS + LG_GAP + 2.0f * LG_CTA_H + (float)NV_SP_BUTTONS +
      (hErro > 0.0f ? LG_GAP + hErro : 0.0f) + (temFalha ? LG_GAP + leadDica : 0.0f) + LG_PAD;
  c = cartaoCentrado(LG_CARTAO_W, h);
  if (ime >= 0) {
    c.y = fminf(c.y, (float)NV_SP_FLOW00_IME);
    alfaEntrar = alfaQr = GFX_TOK_A(NV_C_GLASS_FG_32);
  }
  in = c.w - 2.0f * LG_PAD;
  if (medirPainel) { painelAlvo = c; return; }
  if (gradeVis >= 1.0f) return;
  x = c.x + LG_PAD; y = c.y + LG_PAD;
  y += cabecalho(x, y, in, "BEM-VINDO DE VOLTA", sub, 1) + LG_GAP;
  campo(x, y, in, LE_EMAIL, "E-mail", ime == LE_EMAIL ? teclado_texto() : email, 0, ime);
  y += campoAltura() + (float)NV_SP_BLOCKS;
  campo(x, y, in, LE_SENHA, "Senha", ime == LE_SENHA ? teclado_texto() : senha, ime >= 0 || !senhaVisivel, ime);
  mostrar(x, y, in, ime >= 0);
  y += campoAltura() + LG_GAP;
  cta((GfxRect){ x, y, in, LG_CTA_H }, enviando ? "Entrando…" : "Entrar", "aj_log-in",
      ime >= 0 ? 0.0f : animFoco[LE_ENTRAR], ctasFocaveis && foco == LE_ENTRAR, 1, alfaEntrar,
      ctasFocaveis ? ptFocoEmail : NULL, LE_ENTRAR);
  y += LG_CTA_H + (float)NV_SP_BUTTONS;
  cta((GfxRect){ x, y, in, LG_CTA_H }, "Usar o código QR", "aj_qr-code",
      ime >= 0 ? 0.0f : animFoco[LE_QR], ctasFocaveis && foco == LE_QR, 0, alfaQr,
      ctasFocaveis ? ptFocoEmail : NULL, LE_QR);
  y += LG_CTA_H;
  if (hErro > 0.0f) {
    y += LG_GAP;
    if (temAviso) linhaErro(x, y, in, aviso, "aj_circle-alert", 1, 1);
    // Ja vem traduzida de sessao.c (formato com i18n): nao passa de novo.
    else linhaErro(x, y, in, falha, iconeErro(lgClasse()), 0, 1);
    y += hErro;
  }
  // A senha foi apagada ao enviar: toda falha remota pede para digitar de novo.
  if (temFalha) {
    y += LG_GAP;
    linha(LG_TXT(BODY), leadDica, "Digite a senha de novo.", NV_C_GLASS_FG_66, x, y, in, 1, 1.0f);
  }
}

static void ctaQr(GfxRect r, const char *rotulo, const char *icone, int alvo, int ativo) {
  cta(r, rotulo, icone, ativo ? animFocoQr[alvo] : 0,
      ativo && focoQr == alvo, 1, ativo ? 1 : 0.55f, ativo ? ptFocoQr : NULL, alvo);
}

static void d64Papel(GfxRect r, int escaneado) {
  unsigned info = vidroMotion ? NV_C_GLASS_INFO : NV_C_SOLID_INFO;
  if (!gerarTexQr()) {
    corRet(r, NV_R_CONTAINER, info, 1);
    aro(r, NV_R_CONTAINER, NV_C_GLASS_DIVIDER, 1);
    circulo(r.x + r.w * 0.5f, r.y + (r.h - LG_CIRCULO) * 0.5f, LG_CIRCULO, "aj_qr-code", 1, 0);
    return;
  }
  corRet(r, NV_R_CONTAINER, NV_C_QR_PAPER, 1);
  float recuo = NV_R_CONTAINER * (1 - 0.70710678f);
  GfxRect simbolo = {r.x + recuo, r.y + recuo, r.w - 2 * recuo, r.h - 2 * recuo};
  GfxRecorteAnt tesoura = gfx_recorte_dentro(r.x, r.y, r.w, r.h * entradaColuna[1]);
  gfx_tex_aspect_atual = 0;
  gfx_rect(simbolo, texQr, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, escaneado ? 0.12f : 1);
  if (!escaneado && lgQr.marca && lgQr.q.lado >= 29) {
    float esc = r.w / LG_QR_MOLDURA;
    int raio = qr_marca_raio(lgQr.q.lado);
    float pxMod = simbolo.w / (float)(lgQr.q.lado + 8);
    float maxPlaca = fmaxf(0.0f, (float)(2 * raio + 1) * pxMod - 1.5f);
    float placa = fminf(96.0f * esc, maxPlaca);
    float lado = fminf(64.0f * esc, placa * 0.72f);
    GfxRect fundoLogo = {r.x + (r.w - placa) * 0.5f, r.y + (r.h - placa) * 0.5f, placa, placa};
    GfxRect logo = {r.x + (r.w - lado) * 0.5f, r.y + (r.h - lado) * 0.5f, lado, lado};
    corRet(fundoLogo, NV_R_TILE * esc, NV_C_QR_PAPER, 1);
    GLuint t = logoEntrada[0] ? tex_obter_larg(logoEntrada, lado) : 0;
    if (t) gfx_rect(logo, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 1);
    else logoapp_marca(logo, 1.0f);
  }
  gfx_recorte_voltar(tesoura);
}

static void d64Status(float x, float y, float w, int centrar, unsigned corPonto, float alfaPonto, const char *texto) {
  const char *s = i18n(texto);
  TxtLinha l = txt_linha(LG_TXT(BODY), s, GFX_TOK_BYTES(NV_C_GLASS_FG_55), 255);
  float ponto = 2.0f * (float)NV_R_FLOW00_DOT, gap = (float)NV_SP_BUTTONS;
  float total = ponto + gap + l.w;
  float xx = centrar ? x + (w - total) * 0.5f : x;
  corRet((GfxRect){xx, y + (25.0f - ponto) * 0.5f, ponto, ponto}, (float)NV_R_FLOW00_DOT, corPonto, alfaPonto);
  txt_desenhar_alpha(l, xx + ponto + gap, y + (25.0f - l.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
}

static void d64DicaEsq(float x, float y, const char *tecla, const char *acao) {
  TxtLinha t = txt_linha(LG_TXT(LABEL_S), tecla, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
  TxtLinha a = txt_linha(LG_TXT(BODY), acao, GFX_TOK_BYTES(NV_C_GLASS_FG_55), 255);
  float h = 26.0f, cw = t.w + 2.0f * (float)NV_SP_IN_BADGE;
  corRet((GfxRect){x, y, cw, h}, (float)NV_R_COMPACT, NV_C_GLASS_CHIP, 1.0f);
  txt_desenhar_alpha(t, x + (float)NV_SP_IN_BADGE, y + (h - t.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_88));
  txt_desenhar_alpha(a, x + cw + (float)NV_SP_BUTTONS, y + (h - a.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_55));
}

static void d64ParagrafoCentro(TxtEstilo est, float lead, const char *s, unsigned cor,
                               float x, float y, float larg, int maxLinhas) {
  const char *t = i18n(s), *p = t;
  char lin[256];
  int nl = 0;
  while (*p && nl < maxLinhas) {
    while (*p == ' ') p++;
    if (!*p) break;
    const char *melhor = p, *q = p;
    while (*q) {
      const char *fim = q;
      while (*fim && *fim != ' ') fim++;
      size_t n = (size_t)(fim - p);
      if (n >= sizeof lin) break;
      memcpy(lin, p, n); lin[n] = 0;
      if (txt_largura(est, lin) <= larg || melhor == p) melhor = fim;
      else break;
      q = fim;
      while (*q == ' ') q++;
    }
    size_t n = (size_t)(melhor - p);
    if (n >= sizeof lin) n = sizeof lin - 1;
    memcpy(lin, p, n); lin[n] = 0;
    TxtLinha l = txt_linha_bruta(est, lin, GFX_TOK_BYTES(cor), 255);
    txt_desenhar_alpha(l, x + (larg - l.w) * 0.5f, y + nl * lead + (lead - l.h) * 0.5f, GFX_TOK_A(cor));
    p = melhor;
    nl++;
  }
}

static void d64TextoTracking(TxtEstilo est, float caixa, const char *s, unsigned cor,
                             float x, float y, float w, int centrar, float alpha, float track) {
  float tw = txt_tracking(est, s, GFX_TOK_BYTES(cor), -1.0f, 0, 1.0f, track);
  TxtLinha l = txt_linha_bruta(est, s, GFX_TOK_BYTES(cor), 255);
  float xx = centrar ? x + (w - tw) * 0.5f : x;
  txt_tracking(est, s, GFX_TOK_BYTES(cor), xx, y + (caixa - l.h) * 0.5f, alpha * GFX_TOK_A(cor), track);
}

static void desenharD64(LgVista v) {
  int scan = v == LV_ESCANEADO, expirado = v == LV_D64_EXPIRADO;
  int convidado = lgConvidado();
  GfxRect c = cartaoCentrado(lgCartaoLargoW(NV_TELA_W), 753);
  if (medirPainel) { painelAlvo = c; return; }
  float x = c.x + LG_PAD, y = c.y + 175, in = c.w - 2 * LG_PAD;
  float direita = in * 633 / 1344, col = in * 520 / 1344, w = in - direita;
  float rx = x + direita, ladoQr = fminf(LG_QR_MOLDURA, col);
  float cx = x + col / 2, lead = LG_CAIXA(BODY_L, NV_LEADING_FLOW00_NORMAL);
  unsigned info = vidroMotion ? NV_C_GLASS_INFO : NV_C_SOLID_INFO;
  const char *sub = scan ? "Quase pronto." : expirado ? "O código não vale mais." : "Aponte a câmera do celular para o código:";
  linha(LG_TXT(BODY_L), LG_CAIXA(BODY_L, LG_LEAD_AUTO), sub, NV_C_GLASS_FG_62, x, c.y + LG_PAD + 60, in, 1, 1);
  GfxRect papel = {cx - ladoQr / 2, y + (scan || expirado ? 15.0f : 14.5f), ladoQr, ladoQr};
  float grupo = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= entradaColuna[1];
  if (expirado) {
    corRet(papel, NV_R_CONTAINER, info, 1);
    aro(papel, NV_R_CONTAINER, NV_C_GLASS_DIVIDER, 1);
    circulo(cx, papel.y + (papel.h - LG_CIRCULO) / 2, LG_CIRCULO, "aj_timer-off", 1, 0);
  } else d64Papel(papel, scan);
  if (scan) {
    GfxRect disco = {cx - 60, papel.y + 130, 120, 120};
    corRet(disco, disco.h / 2, NV_C_BG_NEUTRAL, 1);
    gfx_icone((GfxRect){cx - 26, disco.y + 34, 52, 52}, "aj_scan", GFX_TOK_RGBA(NV_C_GLASS_FG));
    corRet((GfxRect){cx - 18, disco.y + 59, 36, 3}, 1.5f, NV_C_GLASS_FG, 1);
    GfxRect selo = {cx - 68, papel.y + 262, 136, 40};
    corRet(selo, selo.h / 2, NV_C_BG_NEUTRAL, 1);
    linha(LG_TXT(LABEL_S), selo.h, "Escaneado", NV_C_GLASS_FG, selo.x, selo.y, selo.w, 1, 1);
  }
  const char *codCurto = d64Codigo[0] ? d64Codigo : codigoVista();
  const char *paginaCurta = lgPaginaExibicao();
  if (!scan && !expirado)
    linha(LG_TXT(TITLE), 34, paginaCurta, NV_C_GLASS_FG_88, x, y + 406.5f, col, 1, 1);
  d64TextoTracking(LG_TXT(HERO), 63, expirado ? "\xE2\x80\x93\xE2\x80\x93\xE2\x80\x93\xE2\x80\x93-\xE2\x80\x93\xE2\x80\x93\xE2\x80\x93\xE2\x80\x93" : codCurto,
                   scan || expirado ? NV_C_GLASS_FG_38 : NV_C_GLASS_FG,
                   x, y + (scan || expirado ? 411.0f : 452.5f), col, 1, 1.0f, (float)NV_TRACKING_FLOW00_CODE);
  if (scan) {
    float aPonto = ajustes_animacoes_reduzidas() ? 0.85f : 0.65f + 0.20f * sinf(pulso * 6.2831853f * 1000.0f / NV_MOTION_BREATHE_MS);
    d64Status(x, y + 490.0f, col, 1, NV_C_STATUS_YELLOW, aPonto, "Aguardando confirmação…");
  } else if (expirado) {
    d64Status(x, y + 490.0f, col, 1, NV_C_STATUS_RED, 1.0f, "Código expirado");
  }
  gfx_opacidade_grupo = grupo * entradaColuna[2];
  corRet((GfxRect){x + in * 576 / 1344, y + 45, NV_BORDER_FLOW00_HAIRLINE, 440}, 0, NV_C_GLASS_DIVIDER, 1);
  if (scan || expirado) {
    linha(LG_TXT(TITLE), 34, scan ? "Confirme no outro aparelho" : "Este código expirou", NV_C_GLASS_FG,
          rx, y + (scan ? 129 : 89), w, 0, 1);
    paragrafo(LG_TXT(BODY_L), lead,
              scan ? "Termine no aparelho que leu ou digitou o código. Esta TV entra sozinha."
                   : "Os códigos valem 5 minutos. Gere um novo para continuar.",
              NV_C_GLASS_FG_66, rx, y + (scan ? 179 : 139), w, 0, 1, 2);
    if (scan) {
      ctaQr((GfxRect){rx, y + 295, w, LG_CTA_H}, "Cancelar", "aj_x", QF_CANCELAR, 1);
      d64DicaEsq(rx, y + 375, "Voltar", "Cancelar e mostrar um novo código");
    } else {
      ctaQr((GfxRect){rx, y + 225, w, LG_CTA_H}, "Gerar novo código", "aj_refresh-cw", QF_RETRY, 1);
      ctaQr((GfxRect){rx, y + 301, w, LG_CTA_H}, "Entrar com e-mail e senha", "aj_mail", QF_EMAIL, 1);
      if (convidado) ctaQr((GfxRect){rx, y + 377, w, LG_CTA_H}, "Usar sem conta", "aj_tv", QF_CONVIDADO, 1);
    }
  } else {
    float topo = y + (convidado ? 39.5f : 79.5f), meio = topo + 126.0f;
    linha(LG_TXT(TITLE), 34, "Alguém ajudando de longe?", NV_C_GLASS_FG, rx, topo, w, 0, 1);
    paragrafo(LG_TXT(BODY_L), lead,
              "A pessoa digita o código no próprio celular ou computador. Não precisa de foto da TV.",
              NV_C_GLASS_FG_66, rx, topo + 50, w, 0, 1, 2);
    GfxRect caixa = {rx, meio, w, 124};
    corRet(caixa, NV_R_PANEL, info, 1);
    aro(caixa, NV_R_PANEL, NV_C_GLASS_DIVIDER, 1);
    const int legado = codigoVista()[0] && !parear_codigo_d64(codigoVista());
    const char *codigo = legado ? codigoVista() : codCurto;
    if (renovando == 1) codigo = codigoAnterior;
    float botaoW = fminf(207, w * 0.51f), tx = rx + NV_SP_FLOW00_COMPACT, tw = w - botaoW - 3 * NV_SP_FLOW00_COMPACT;
    linha(LG_TXT(BODY), 25, "Ou diga estes números:", NV_C_GLASS_FG_66, tx, meio + 16, tw, 0, 1);
    if (codigo[0] && codigoOp > 0.0f) {
      float dy = ajustes_animacoes_reduzidas() ? 0 : (1 - codigoChegada) * NV_SP_IN_BADGE;
      d64TextoTracking(LG_TXT(TITLE), 34, codigo, NV_C_GLASS_FG, tx, meio + 45 + dy, tw, 0,
                       codigoOp * codigoChegada, 4.0f);
    }
    if (renovando == 1)
      linha(LG_TXT(BODY), 34, "Gerando um código novo…", NV_C_GLASS_FG_66, tx, meio + 45, tw, 0, 1 - codigoOp);
    char prazo[64];
    snprintf(prazo, sizeof prazo, i18n("Válido por %d:%02d"), (d64Restante > 0 ? d64Restante : 0) / 60,
             (d64Restante > 0 ? d64Restante : 0) % 60);
    linha(LG_TXT(BODY), 25, paginaVista()[0] ? paginaVista() : prazo, NV_C_GLASS_FG_66, tx, meio + 83, tw, 0, 1);
    if (alvoExiste(QF_NOVO) || conteudoAntigo)
      ctaQr((GfxRect){rx + w - botaoW - NV_SP_FLOW00_COMPACT, meio + 30, botaoW, LG_CTA_H},
            "Novo código", "aj_refresh-cw", QF_NOVO, 1);
    float aPonto = ajustes_animacoes_reduzidas() ? 0.85f : 0.65f + 0.20f * sinf(pulso * 6.2831853f * 1000.0f / NV_MOTION_BREATHE_MS);
    d64Status(rx, meio + 140.0f, w, 0, NV_C_GLASS_FG, aPonto, "Aguardando a autorização…");
    ctaQr((GfxRect){rx, meio + 181, w, LG_CTA_H}, "Entrar com e-mail e senha", "aj_mail", QF_EMAIL, 1);
    if (convidado) ctaQr((GfxRect){rx, meio + 261, w, LG_CTA_H}, "Usar sem conta", "aj_tv", QF_CONVIDADO, 1);
  }
  gfx_opacidade_grupo = grupo;
}

static void desenharD65(LgVista v) {
  int upgrade = v == LV_D65_UPGRADE, falha = v == LV_D65_ERRO, criando = v == LV_D65_PEDINDO;
  GfxRect c = cartaoCentrado(LG_CARTAO_W, upgrade ? 590 : falha ? 696 : 752);
  if (medirPainel) { painelAlvo = c; return; }
  float x = c.x + LG_PAD, y = c.y + LG_PAD, w = c.w - 2 * LG_PAD, cx = x + w / 2;
  const float lead = LG_CAIXA(BODY, NV_LEADING_FLOW00_NORMAL);
  unsigned info = vidroMotion ? NV_C_GLASS_INFO : NV_C_SOLID_INFO;
  if (upgrade) {
    GfxRect caixa = {x, y, w, 314};
    corRet(caixa, NV_R_PANEL, info, 1);
    aro(caixa, NV_R_PANEL, NV_C_GLASS_DIVIDER, 1);
    circulo(cx, y + 48, 96, "aj_cloud", 0, 0);
    linha(LG_TXT(TITLE), 34, "Entre para conectar o Trakt", NV_C_GLASS_FG, x, y + 160, w, 1, 1);
    d64ParagrafoCentro(LG_TXT(BODY), lead,
                       "Trakt, Amigos e sincronização entre TVs precisam de uma conta Nuvio. O que está salvo nesta TV fica.",
                       NV_C_GLASS_FG_62, x + LG_PAD, y + 210, w - 2 * LG_PAD, 3);
    ctaQr((GfxRect){x, y + 354, w, LG_CTA_H}, "Entrar", "aj_log-in", QF_RETRY, 1);
    ctaQr((GfxRect){x, y + 430, w, LG_CTA_H}, "Agora não", NULL, QF_CANCELAR, 1);
    return;
  }
  linha(LG_TXT(DISPLAY), 48, "Use o Nuvio sem conta", NV_C_GLASS_FG, x, y, w, 1, 1);
  linha(LG_TXT(BODY_L), 30, "Use o Nuvio nesta TV agora. Você pode entrar depois.", NV_C_GLASS_FG_62, x, y + 60, w, 1, 1);
  y += 130;
  GfxRect caixa = {x, y, w, falha ? 290.0f : 278.0f};
  corRet(caixa, NV_R_PANEL, info, 1);
  aro(caixa, NV_R_PANEL, NV_C_GLASS_DIVIDER, 1);
  if (falha) {
    circulo(cx, y + 40, LG_CIRCULO, "aj_wifi-off", 1, 0);
    linha(LG_TXT(TITLE), 34, "Não foi possível começar sem conta", NV_C_STATUS_RED, x, y + 144, w, 1, 1);
    d64ParagrafoCentro(LG_TXT(BODY), lead, "Confira a conexão da TV e tente de novo. Nada nesta TV foi alterado.",
                       NV_C_GLASS_FG_62, x + LG_PAD, y + 194, w - 2 * LG_PAD, 3);
    y += 330;
  } else {
    static const char *const icones[] = {"aj_monitor", "aj_users", "aj_file-text"};
    static const char *const rotulos[] = {"Sincronizar entre suas TVs", "Trakt e Amigos", "Relatórios ligados à sua conta"};
    d64TextoTracking(LG_TXT(LABEL_S), 22, i18n("PRECISA DE CONTA"), NV_C_GLASS_FG_55,
                     x + LG_GAP, y + 32, w - 2 * LG_GAP, 0, 1.0f, (float)NV_TRACKING_FLOW00_KICKER);
    for (int i = 0; i < 3; i++) {
      float tx = x + LG_GAP, yy = y + 70 + 64 * i;
      corRet((GfxRect){tx, yy, 48, 48}, 24.0f, NV_C_GLASS_SEG, 1);
      gfx_icone((GfxRect){tx + 12, yy + 12, 24, 24}, icones[i], GFX_TOK_RGBA(NV_C_GLASS_FG_66));
      linha(LG_TXT(BODY_L), 48, rotulos[i], NV_C_GLASS_FG_66, tx + 64, yy, w - 2 * LG_GAP - 64, 0, 1);
    }
    paragrafo(LG_TXT(BODY), lead, "Quando você entrar, seus ajustes e tudo o que salvou nesta TV ficam.",
              NV_C_GLASS_FG_62, x, y + 318, w, 1, 1, 2);
    y += 386;
  }
  if (criando) {
    // Sem alvo enquanto cria: a pílula fica no material de repouso.
    GfxRect r = {x, y, w, LG_CTA_H};
    unsigned tinta = NV_C_GLASS_FG_88;
    corRet(r, r.h * 0.5f, vidroMotion ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, 1);
    TxtLinha l = txt_linha_corta(LG_TXT(LABEL), "Iniciando…", GFX_TOK_BYTES(tinta), 255, w - 2 * LG_PAD);
    float iw = LG_ICONE_CTA + (float)NV_SP_BUTTONS, xx = r.x + (r.w - iw - l.w) * 0.5f;
    gfx_icone((GfxRect){xx, r.y + (r.h - LG_ICONE_CTA) * 0.5f, LG_ICONE_CTA, LG_ICONE_CTA},
              "aj_loader-circle", GFX_TOK_RGBA(tinta));
    txt_desenhar_alpha(l, xx + iw, r.y + (r.h - l.h) * 0.5f, GFX_TOK_A(tinta));
    cta((GfxRect){x, y + 76, w, LG_CTA_H}, "Voltar para o login", "aj_log-in", 0.0f, 0, 1,
        GFX_TOK_A(NV_C_GLASS_FG_45), NULL, QF_CANCELAR);
  } else {
    ctaQr((GfxRect){x, y, w, LG_CTA_H}, falha ? "Tentar de novo" : "Continuar sem conta",
          falha ? "aj_refresh-cw" : "aj_arrow-right", QF_RETRY, 1);
    ctaQr((GfxRect){x, y + 76, w, LG_CTA_H}, "Voltar para o login", "aj_log-in", QF_CANCELAR, 1);
  }
}

static void loginConteudo(int visual) {
  switch (visual) {
    case LV_EMAIL_MOTION: desenharEmail(); break;
    case LV_D64: case LV_ESCANEADO: case LV_D64_EXPIRADO: desenharD64((LgVista)visual); break;
    case LV_D65: case LV_D65_PEDINDO: case LV_D65_ERRO: case LV_D65_UPGRADE: desenharD65((LgVista)visual); break;
    case LV_SEM_SERVIDOR: desenharSemServidor(); break;
    case LV_AGUARDANDO: desenharAguardando(); break;
    default: desenharEstadoQr((LgVista)visual); break;
  }
}

#include "login_estreia.inc"

void login_desenhar(Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  int visual = telaMotion >= 0 ? telaMotion : (int)vista();
  int acentoAnterior = ajustes_acento_entrada(AJ_ACENTO_ENTRADA_CONTRASTE);
  float grupo = gfx_opacidade_grupo;
  GfxRect furoTeclado = { 0 };
  int comFuro = modo == LG_EMAIL && lgNuvem() && saida <= 0.0f &&
                !ajustes_vidro() &&
                teclado_painel_furo(&furoTeclado.x, &furoTeclado.y,
                                    &furoTeclado.w, &furoTeclado.h);
  if (comFuro) gfx_furo_definir(&furoTeclado);
  int a1 = a1Ligada();
  if (!a1) fundoSnap.valido = 0;
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  qrResolver();
  if (lg21.ativa && lg21Proprio()) {
    if (comFuro) gfx_furo_limpar();
    lg21Desenhar(agora);
    ajustes_acento_entrada(acentoAnterior);
    return;
  }
  medirPainel = 1;
  loginConteudo(visual);
  medirPainel = 0;
  int temPainel = painelAlvo.w > 0.0f && boot_painel_liberado();
  float p = 0.0f, sai = 0.0f, dy = 0.0f, op = 0.0f;
  GfxRect painel = {0.0f, 0.0f, 0.0f, 0.0f};
  if (temPainel) {
    if (red || painelW <= 0) { painelW = painelAlvo.w; painelH = painelAlvo.h; }
    p = red ? fadeReduzido(entradaTempo) : glideTempo(entradaTempo);
    sai = red ? saida : anim_saida(saida);
    dy = red ? 0 : (1 - p - sai * 0.5f) * NV_MOTION_ENTER_DY;
    op = grupo * p * (1 - sai);
    if (visual == LV_EMAIL_MOTION && !email[0] && campoAberto == LE_EMAIL) op *= 1 - gradeVis;
    painel = cartaoCentrado(painelW, painelH);
    if (visual == LV_EMAIL_MOTION && teclado_credencial_ime()) painel.y = painelAlvo.y;
    painel.y += dy;
  }
  // Reduzido: o cartao nao muda de tamanho andando, entao um se dissolve no outro.
  int fundePainel = red && temPainel && telaAnterior >= 0 && troca < 1.0f && painelAntes.h > 0.0f &&
                    (fabsf(painelAntes.w - painelW) > 0.5f || fabsf(painelAntes.h - painelH) > 0.5f);
  int usouSnap = 0;
  if (a1 && grupo >= 0.999f && !gfx_transformado() &&
      gfx_snap_ok() && !gfx_snap_ativo() && !gfx_mini_ativo() &&
      !(gfx_modos_desligados & (1ull << GFX_SNAP)) &&
      !boot_ativo() && saida <= 0.0001f) {
    if (!fundoVeus.tentou) carregarArte(&fundoVeus);
    BootFundoInfo bi = {0};
    boot_fundo_info(&bi);
    int fundoEstatico = bi.ativo ? bi.estatico : (fundoVeus.tex && fundoVeus.w > 0 && fundoVeus.h > 0);
    int painelAssentado = !temPainel ||
        (!fundePainel && p >= 0.999f && op >= 0.999f && fabsf(dy) < 0.05f &&
         fabsf(painelW - painelAlvo.w) < 0.05f && fabsf(painelH - painelAlvo.h) < 0.05f &&
         fabsf(painelVW) < 0.5f && fabsf(painelVH) < 0.5f);
    if (fundoEstatico && painelAssentado)
      usouSnap = fundoSnapDesenhar(&bi, BOOT_VEU_AZUL, temPainel, painel, &vidroMotion);
  }
  if (!usouSnap) desenharArteAlfaOpt(1.0f, a1, BOOT_VEU_AZUL);
  if (temPainel) {
    if (!usouSnap) {
      /* Halo e vinheta pertencem ao fundo e permanecem durante o fade do painel. */
      if (fundePainel) {
        gfx_opacidade_grupo = op * fminf(1, 2 - 2 * troca);   // a de chegada ja cobre: sem buraco
        cartao(painelAntes);
      }
      gfx_opacidade_grupo = op * (fundePainel ? fminf(1, 2 * troca) : 1.0f);
      vidroMotion = cartao(painel);
      gfx_opacidade_grupo = grupo;
    }
    for (int i = 0; i < 3; i++)
      entradaColuna[i] = red ? 1 : glideTempo(entradaTempo - i * NV_MOTION_STAGGER_MS / 1000.0f);
    float ant = antesOp * trocaSaida(red), atual = trocaEntrada(red);
    somenteConteudo = 1;
    if (telaAnterior >= 0 && ant > 0.001f) {
      gfx_opacidade_grupo = op * ant;
      conteudoAntigo = 1;
      GfxRect rec = fundePainel ? painelAntes : painel;
      gfx_recorte(rec.x, rec.y, rec.w, rec.h);
      loginConteudo(telaAnterior);
      gfx_sem_recorte();
      conteudoAntigo = 0;
    }
    float form = visual == LV_EMAIL_MOTION && (email[0] || campoAberto != LE_EMAIL) ? 1 - gradeVis : 1.0f;
    gfx_opacidade_grupo = op * atual * form;
    float desloc = dy + (red ? 0 : (1 - troca) * NV_MOTION_ENTER_DY * 0.5f);
    if (fabsf(desloc) > 0.05f) gfx_transformar(0, 0, 1, 0, desloc);
    if (visual != LV_EMAIL_MOTION) gfx_recorte(painel.x, painel.y - desloc, painel.w, painel.h);
    conteudoAntigo = visual == LV_EMAIL_MOTION && sobGrade();   // sob a grade nada recebe toque
    loginConteudo(visual);
    conteudoAntigo = 0;
    if (visual != LV_EMAIL_MOTION) gfx_sem_recorte();
    if (fabsf(desloc) > 0.05f) gfx_sem_transformar();
    somenteConteudo = 0;
    gfx_opacidade_grupo = op;
    float aTitulo = temTitulo(visual) ? (telaAnterior < 0 || temTitulo(telaAnterior) ? 1.0f : atual) :
                    temTitulo(telaAnterior) ? ant : 0.0f;
    aTitulo *= form;
    // Reduzido: o titulo nao desliza, entao o de cima se funde no de baixo.
    if (red && temTitulo(visual) && temTitulo(telaAnterior) && troca < 1.0f && fabsf(tituloRecuoAntes - tituloRecuo) > 0.5f) {
      if (ant > 0.001f)
        tituloCartao(painel.x + LG_PAD, (fundePainel ? painelAntes.y : painel.y) + LG_PAD + tituloRecuoAntes,
                     painel.w - 2 * LG_PAD, ant * form);
      aTitulo *= atual;
    }
    if (aTitulo > 0.001f)
      tituloCartao(painel.x + LG_PAD, painel.y + LG_PAD + tituloRecuo, painel.w - 2 * LG_PAD, aTitulo);
    gfx_opacidade_grupo = grupo;
  }
  if (!usouSnap) desenharVeus();
  if (saida > 0.0f && !red)
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.35f * anim_saida(saida));
  desenharLogo(1.0f, 1);
  if (comFuro) gfx_furo_limpar();
  if (modo == LG_EMAIL && lgNuvem()) teclado_desenhar(agora);
  ajustes_acento_entrada(acentoAnterior);
}

int login_concluido(void) { return lgLogada() && saida >= 1.0f; }
void login_permitir_voltar(int sim) { permitirVoltar = sim ? 1 : 0; if (!sim) pediuVoltar = 0; }
int login_pediu_voltar(void) { int r = pediuVoltar; pediuVoltar = 0; return r; }

#ifdef AJUSTES_TESTE
void login_teste_estado(const LoginTeste *t) {
  if (!t) { lgTAtivo = 0; return; }
  lgT = *t;
  if (!lgT.url) lgT.url = "";
  if (!lgT.codigo) lgT.codigo = "";
  if (!lgT.pagina) lgT.pagina = "";
  if (!lgT.erro) lgT.erro = "";
  if (!lgT.erroEmail) lgT.erroEmail = "";
  lgTAtivo = 1;
}
void login_teste_campos(const char *e, const char *s) {
  snprintf(email, sizeof email, "%s", e ? e : "");
  snprintf(senha, sizeof senha, "%s", s ? s : "");
}
void login_teste_renovando(int r) { renovando = r; renovandoDesde = SDL_GetTicks(); }
int login_teste_contador(const char *nome) {
  if (!strcmp(nome, "saidas")) return lgTSaidas;
  if (!strcmp(nome, "novo")) return lgTPedidosNovo;
  if (!strcmp(nome, "qr")) return lgTPedidosQr;
  if (!strcmp(nome, "email")) return lgTPedidosEmail;
  if (!strcmp(nome, "cancelados")) return lgTCancelados;
  if (!strcmp(nome, "ui-email")) return lgTUiEmail;
  if (!strcmp(nome, "ui-qr")) return lgTUiQr;
  return -1;
}
int login_teste_modo_email(void) { return modo == LG_EMAIL; }
// O codigo que a tela mostra neste instante — para o teste distinguir A de B.
const char *login_teste_codigo_mostrado(void) { return codigoMostrado; }
// O rotulo (no idioma da tela) do alvo com foco; "" quando nada recebe foco.
const char *login_teste_foco(void) {
  if (lg21.ativa) {
    if (!lg21.painel) return "";
    if (!lgNuvem()) return i18n("Voltar");
    if (lg21Proprio()) {
      int a[4], n = lg21Acoes(login_estreia_dados(), a);
      if (!n) return "";
      int i = lg21Indice(a, n, lg21.acao);
      return i18n(lg21Botoes[a[i < 0 ? 0 : i]].rotulo);
    }
  }
  if (modo == LG_EMAIL && lgNuvem()) {
    if (lgEstado() == SES_EMAIL || teclado_aberto()) return "";
    switch (foco) {
      case LE_EMAIL: return i18n("E-mail");
      case LE_SENHA: return i18n("Senha");
      case LE_MOSTRAR: return i18n(senhaVisivel ? "Ocultar" : "Mostrar");
      case LE_ENTRAR: return i18n("Entrar");
      default: return i18n("Usar o código QR");
    }
  }
  if (focoQr < 0 || !alvoExiste(focoQr)) return "";
  switch (focoQr) {
    case QF_EMAIL: return i18n("Entrar com e-mail e senha");
    case QF_NOVO: return i18n("Novo código");
    case QF_RETRY:
      if (vista() == LV_D64_EXPIRADO) return i18n("Gerar novo código");
      if (vista() == LV_D65) return i18n("Continuar sem conta");
      if (vista() == LV_D65_UPGRADE) return i18n("Entrar");
      return i18n("Tentar de novo");
    case QF_CONVIDADO: return i18n("Usar sem conta");
    case QF_CANCELAR: return i18n(vista() == LV_D65_UPGRADE ? "Agora não" : modo == LG_CONVIDADO ? "Voltar para o login" : "Cancelar");
    default: return i18n("Sair");
  }
}
void login_teste_motion(LoginMotionTeste *m) {
  if (!m) return;
  memset(m, 0, sizeof *m);
  m->entradaTempo = entradaTempo;
  m->painelW = painelW;
  m->painelH = painelH;
  m->painelAlvoW = painelAlvo.w;
  m->painelAlvoH = painelAlvo.h;
  m->troca = troca;
  m->codigoOp = codigoOp;
  m->codigoChegada = codigoChegada;
  m->pulso = pulso;
  m->sucessoTempo = sucessoTempo;
  m->saida = saida;
  for (int i = 0; i < 3; i++) m->col[i] = entradaColuna[i];
  m->bordaH = bordaH.x;
  m->bordaV = bordaV.x;
}
#endif
