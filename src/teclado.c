// Ver teclado.h para por que esta modal existe e o que ela NAO tenta ser.
#include "teclado.h"
#define NV_TXT_TELA   // antes de perfis_ui.h: ele tambem mede a tela
#include "escala.h"
#include "perfis_ui.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "fusao.h"
#include "focovivo.h"
#include "layout.h"
#include "fluxo00_ui.h"
#include "ajustes.h"
#include "idioma.h"
#include "sistexto.h"
#include "buscanorm.h"
#include "entrada_texto.h"
#include "ponteiro.h"
#include "celbotao.h"
#include "celular.h"
#include "telefoneui.h"
#include "rolagemtoque.h"
#include "desktop_native.h"
#include "nv_tokens.h"
#include "f06_mov.h"
#include "folhatv.h"
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// AS MESMAS MEDIDAS DA GRADE DA BUSCA (busca.c): tecla de 74 com vao de 12, e
// o mesmo crescimento de 10% no foco. Nao e coincidencia nem copia — e o
// tamanho ja medido para uma tecla que se acerta com o D-pad a tres metros, e
// duas grades do mesmo app com teclas de tamanhos diferentes leem como dois
// aplicativos.
#define TE_TECLA     74.0f
#define TE_GAP       12.0f
#define TE_COLS       6
// ALFABETO LONGO GANHA COLUNAS, NAO FILEIRAS (#88). O de usuario/senha Xtream
// tem 73 simbolos: em 6 colunas pedia 13 fileiras, o teto e 7 de caractere
// (8 com apagar/limpar/pronto = 1080 px de modal, a tela inteira), e tudo
// depois do indice 42 — 'Q' em diante, TODOS os digitos — ficava fora da grade,
// nem desenhado nem alcancavel. O usuario fotografou o teclado cortado em "P".
//
// 13 e metade do alfabeto latino: a grade le a-m / n-z / A-M / N-Z /
// 0-9._- / @!#$%&*+=, cada fileira uma metade de algo que a pessoa ja conhece,
// e cabe em 6 fileiras — a MESMA altura do teclado padrao (994 px). Largura:
// 13 x 74 + 12 x 12 = 1106 de grade, 1194 de modal, folga de 363 de cada lado
// em 1920. Rolagem foi descartada: com tudo a vista nao ha "tem mais embaixo"
// para a pessoa adivinhar, e cada tecla a mais de distancia no D-pad custa o
// mesmo que numa grade rolada.
//
// So entra acima de 42 (7 x 6): padrao (36), portal (39) e MAC (17) continuam
// em 6 colunas, pixel por pixel o layout de antes.
#define TE_COLS_LONGO 13
// Teto de colunas: alfabeto que nem em 13 x 7 coubesse (91+) alarga ate aqui,
// 20 x 74 + 19 x 12 = 1708 + 88 = 1796 < 1920. Acima de 140 simbolos o resto
// fica de fora, como ficava antes — nenhum chamador chega perto.
#define TE_COLS_MAX  20
// TETO das fileiras de caractere + a de apagar/limpar/pronto. O alfabeto
// PADRAO ocupa 6 (36 caracteres); o do portal IPTV precisa de ponto, dois
// pontos e hifen alem de a-z0-9, e nao cabe em 36. Quem abre escolhe o
// alfabeto, e a modal se ajusta — as fileiras de verdade sao `nFileiras`.
#ifdef NV_TOUCH_UI
#define TE_FILEIRAS_MAX 16
#else
#define TE_FILEIRAS_MAX 8
#endif
#define TE_FILEIRAS_TV_MAX 8
#define TE_FILEIRAS_PAD 7          // 6 de a-z0-9 + 1 de apagar/limpar/pronto
#define TE_PASSO     (TE_TECLA + TE_GAP)

#define TE_ESCALA     0.10f

// Caixa de um caractere digitado. 6 delas com vao de 12 cabem nos 504 da
// grade de 6 colunas, e a caixa por caractere e o que torna o codigo DITAVEL ao telefone:
// separada, ninguem confunde "rn" com "m" nem conta letra errada.
#define TE_CX        76.0f
#define TE_CY        92.0f
#define TE_CGAP      12.0f
// Piso de largura da caixa por caractere: abaixo disto o glifo de TXT_TITULO2
// nao cabe e as letras se sobrepoem. Medido na captura do dono com maxN=24,
// onde a conta dava 9,5 px por caixa.
#define TE_CX_MIN    44.0f
#define TE_CAMPO_PAD 18.0f

#define TE_PAD       44.0f
// TITULO (46) + DICA em ate duas linhas (2 x 28) + CAIXAS (92) + folgas.
//
// ERA 176, DE CABECA, e a primeira captura mostrou o resultado: as caixas do
// que foi digitado nasciam ACIMA da linha de dica e as duas se sobrepunham. A
// altura do cabecalho de uma modal nao se estima — ela e a soma do que esta
// dentro dela.
#define TE_DICA_Y    (TE_PAD + 50.0f)
#define TE_DICA_H     56.0f
#define TE_CAIXA_Y   (TE_DICA_Y + TE_DICA_H + 10.0f)
// 44 DE FOLGA ATE A GRADE, e nao 26: as caixas do que foi digitado tem a
// mesma largura das teclas, e coladas nelas a primeira captura leu como uma
// SETIMA FILEIRA do teclado em vez de "o que voce ja digitou".
#define TE_CAB       (TE_CAIXA_Y + TE_CY + 44.0f)
#define TE_RODAPE    64.0f
#define TE_W        (gradeW() + TE_PAD * 2.0f)

// DIGITAR PELO CELULAR (celbotao.h): era um painel fixo de 440 px a direita
// da modal, com o QR sempre a vista. Virou o MESMO botao do Spotlight e da
// Busca, ao lado do campo (depois do Falar): um so gesto em todo o app, a
// modal volta a ser centrada e da largura da grade, e o servidor so sobe
// quando a pessoa pede (OK no botao), nao a cada teclado aberto.
#define TE_X        ((NV_TELA_W - TE_W) * 0.5f)


static const char *ALFABETO = "abcdefghijklmnopqrstuvwxyz0123456789";

// fileira -1 = a COLUNA DA ESQUERDA (o campo e os modos). `coluna` diz qual
// alvo dela: TE_B_CAMPO o campo de texto (OK chama o teclado da TV), e os
// segmentos TE_B_FALAR, TE_B_CEL e TE_B_IME ("Teclado da TV"). O campo e o
// segmento do teclado da TV sao alvos SEPARADOS porque sao desenhados
// separados: enquanto os dois acendiam juntos, o foco nao dizia onde estava.
//
// COMO SE CHEGA NELA (dono, 05/10, Android TV): a coluna fica a ESQUERDA da
// grade, entao ESQUERDA na primeira coluna de qualquer fileira entra nela e
// DIREITA volta para a tecla de onde o foco saiu (voltaF/voltaC). Era CIMA da
// primeira fileira, heranca de quando o campo ficava ACIMA da grade: a pessoa
// apertava para o lado onde via o campo e nada acontecia. La dentro o foco
// segue o desenho — campo em cima, segmentos embaixo, em quantas fileiras o
// segmentado quebrou (segFila[]).
enum { TE_B_CAMPO = 0, TE_B_FALAR, TE_B_CEL, TE_B_IME, TE_B_MASCARA, TE_B_N };
static int   aberto, fileira, coluna;
static int   voltaF, voltaC, barraAntes;
// IME pendente do modo "Do Android": teclado_abrir_com nao abre na hora porque
// o chamador pode chamar teclado_tipo em seguida e trocar o tipo; o primeiro
// teclado_atualizar abre, uma vez so (abrirImeAgora desarma).
static int   pendIme, fluxo00, imeCredencial, imeIndisponivel, perfilNome;
static int   modoF06, fechandoF06, maxCharsN;
static Faixa06 f06Faixa;
static float f06RelogioF;
static uint32_t f06Relogio, f06TravaAte;
static int   f06TravaAtiva;
static float eixoGrade = -1.0f;
static float animBarra[TE_B_N];
// Coluna de caractere de onde o foco desceu para apagar/limpar/pronto. Sem ela,
// subir de "pronto" (coluna 2) numa grade de 13 caia no 'c', a dez teclas de
// onde a pessoa estava; com ela, volta para a mesma tecla.
static int   colunaAntes;
static float anim, focoAnim[TE_FILEIRAS_MAX][TE_COLS_MAX];
static const char *alfabetoAtual = NULL;   // NULL = o padrao
static int   nFileiras = TE_FILEIRAS_PAD;
static int   nCols = TE_COLS;

// LOGIN POR E-MAIL (#216, decisao do dono): quem entra por e-mail e senha e
// justamente quem nao tem celular a mao — se tivesse, logava pelo QR. Nesses
// campos o botao "Digitar pelo celular" some.
static int semCel;
static int soTv;   // teclado_so_na_tv: nem o QR nem o celular pareado preenchem
// O que existe AQUI, com a porta de teste (teclado_teste_modos): no Mac nao ha
// como desligar o servidor do celular nem ligar so a voz, e a navegacao muda
// com cada combinacao.
static int forcaIme = -1, forcaVoz = -1, forcaCel = -1;
void teclado_teste_modos(int ime, int voz, int cel) { forcaIme = ime; forcaVoz = voz; forcaCel = cel; }
static int ehSenha, ehSegredo, semContador;
static int modoTeclado(void);
// Campo de senha onde o teclado do sistema nao sabe o modo senha (host antigo do
// .tpk): a senha nao vai a um campo comum com previsao, fica na grade do app.
static int senhaSemIme(void) {
#ifdef NV_TPK
  return ehSenha && !st_ime_senha_ok();
#else
  return fluxo00 && ehSenha && !st_ime_senha_ok();
#endif
}
static int imeOk(void) {
  if (ehSegredo) return 0;
  if (fluxo00 && (imeIndisponivel || senhaSemIme() || modoTeclado() == 1)) return 0;
  return forcaIme >= 0 ? forcaIme : st_ime_disponivel() && !senhaSemIme();
}
// No .tpk a voz e o botao de microfone das BUSCAS (teclado da Samsung, Voz.cs):
// o teclado modal (chaves, nomes) fica sem o "Falar".
static int vozAparelho(void) { return forcaVoz >= 0 ? forcaVoz : st_voz_disponivel() && !texto_sistema_voz_pelo_teclado(); }
static int celAparelho(void) { return forcaCel >= 0 ? forcaCel : celb_digitar_disponivel(); }
static int vozOk(void) { return !ehSegredo && !(fluxo00 && ehSenha) && vozAparelho(); }
static int celOk(void) { return !semCel && !soTv && celAparelho(); }
// Ajuste "Teclado" (Android): 0 automatico, 1 so a grade do app, 2 o teclado do
// sistema direto. Onde o ajuste nao existe (Mac) st_teclado_modo() e 0.
static int modoTeclado(void) { return st_teclado_modo(); }
static int teTelefoneIme(void) { return telefoneui_ativo() && imeOk() && modoTeclado() != 1; }
#ifdef NV_TOUCH_UI
enum { TE_P_CAMPO=0, TE_P_FALAR, TE_P_CEL, TE_P_APAGAR, TE_P_LIMPAR,
       TE_P_MASCARA, TE_P_PRONTO, TE_P_CANCELAR, TE_P_ATALHO=16 };
static int tePhoneFoco;
static float tePhoneOffset;
static ToqueRolagem tePhoneRol;
static void tePhoneFocar(int id,int b);
static void tePhoneAcao(int id,int b);
static int tePhoneEvento(const SDL_Event *e);
static void tePhoneDesenhar(Uint32 agora);
#endif

static int folhaDireitaPend, folhaDireita, folhaTv;   // folhaTv: teclado_folha.inc
void teclado_apresentacao(int modo) { folhaDireitaPend = modo; }
static char folhaAvisoPend[96], folhaAviso[96];
static char frasePend[4][64], frases[4][64];
static int nFrasePend, nFrases, fraseFoco = -1, fraseOk = -1;
void teclado_folha_frases(const char *const *f, int q) {
  nFrasePend = q < 0 ? 0 : q > 4 ? 4 : q;
  for (int i = 0; i < nFrasePend; i++) snprintf(frasePend[i], sizeof frasePend[i], "%s", f[i]);
}
int teclado_frase_escolhida(void) { int v = fraseOk; fraseOk = -1; return v; }
void teclado_folha_aviso(const char *texto) { snprintf(folhaAvisoPend, sizeof folhaAvisoPend, "%s", texto ? texto : ""); }
static float gradeW(void) {
  return (float)nCols * TE_TECLA + (float)(nCols - 1) * TE_GAP;   // 504 com 6
}
// A coluna da esquerda existe como destino do foco se tiver algum alvo: um
// modo que seja (o campo so e alvo onde ha teclado da TV, que ja e um modo).
static int teCursorApp(void);
static int semGrade(void);
static int temBarra(void) { return imeOk() || vozOk() || celOk() || teCursorApp() || (ehSenha && semGrade()); }

// A altura da modal depende de quantas fileiras o alfabeto pediu, entao as tres
// medidas que dela dependem viraram funcao. Continuam sendo a mesma conta.
static float gradeH(void) {
  return (float)nFileiras * TE_TECLA + (float)(nFileiras - 1) * TE_GAP;
}
// GLASS UI (mockup de Ajustes, quadro "teclado", 03/10): a modal virou uma
// ilha de DUAS COLUNAS para caber a 3 m sem rolar — a esquerda o titulo, a
// dica, o campo e os modos (teclado da TV, falar, celular); a direita a grade
// de 74 px e a fileira apagar / limpar / concluir, de 56.
#define TE_ILHA_PX   52.0f
#define TE_ILHA_PY   48.0f
#define TE_COL_GAP   56.0f
#define TE_EXTRA_H   56.0f
static int teRetrato(void) {
#ifdef NV_TOUCH_UI
  return NV_TELA_H > NV_TELA_W;
#else
  return 0;
#endif
}
static int teColsMaxTela(void) {
  if (teRetrato()) {
    int n = (int)((NV_TELA_W - 80.0f - 2 * TE_ILHA_PX + TE_GAP) / TE_PASSO);
    return n < 3 ? 3 : n > TE_COLS_MAX ? TE_COLS_MAX : n;
  }
  return TE_COLS_MAX;
}
static int teFileirasMax(void) { return teRetrato() ? TE_FILEIRAS_MAX : TE_FILEIRAS_TV_MAX; }
static int colsTelaMontada;
static float ladoVao;   // > 0: a modal mora nos primeiros `ladoVao` px (teclado_ao_lado)
static float teTetoW(void) { return ladoVao > 0.0f ? ladoVao - 48.0f : NV_TELA_W - 80.0f; }
static float teEsqW0(void) {
  if (teRetrato()) return NV_TELA_W - 80.0f - 2 * TE_ILHA_PX;
  float w = 1340.0f - 2 * TE_ILHA_PX - TE_COL_GAP - gradeW();
  float teto = teTetoW() - 2 * TE_ILHA_PX - TE_COL_GAP - gradeW();
  if (w > teto) w = teto;
  if (w < fminf(420.0f, teto)) w = fminf(420.0f, teto);
  return w;
}

// LAYOUT MEDIDO DA COLUNA DA ESQUERDA. Nada aqui e largura fixa: o segmentado
// (teclado da TV | falar | celular), as dicas da base e o rotulo de caixa alta
// tem a largura do texto JA TRADUZIDO, e a coluna e a modal se ajustam a ele.
// A captura do dono (TCL, ingles, chave do Seekr) mostrou "Type on your phone"
// saindo da pilula e entrando na grade, e as dicas do alemao passando da coluna.
//   1. a coluna alarga ate o teto da tela;
//   2. se ainda nao cabe: folga interna menor, depois UM degrau de tamanho de
//      letra, depois o segmentado quebra em fileiras (cada uma sua pilula);
//   3. as dicas da base quebram em fileiras.
// Medido em teMedir(), a cada quadro desenhado (a ponte de texto guarda as
// linhas em cache, medir e barato); antes do primeiro quadro valem os numeros
// de antes.
#define TE_SEG_PAD     20.0f
#define TE_SEG_PAD_MIN 12.0f
#define TE_FILA_GAP     8.0f
static int   medido, segNFilas = 1, dicasFilas = 1, segFila[4];
static float ewMed, esqHMed, segPad = TE_SEG_PAD, qrH, qrHAnt;
static TxtEstilo segEst = TXT_AJ_SEG;
static float teEsqW(void) { return medido ? ewMed : teEsqW0(); }
static float teEsqH(void) {
  return medido ? esqHMed : 22 + 48 + 10 + 57 + 30 + 76 + 22 + 55 + 16 + 50 + 40 + 30;
}
static float teGradeH(void) {
  return (float)(nFileiras - 1) * TE_PASSO - TE_GAP + 20.0f + TE_EXTRA_H;
}
static int semGrade(void);
static float teW(void) {
  if (teRetrato()) return 2 * TE_ILHA_PX + fmaxf(teEsqW(), gradeW());
  if (semGrade()) return 2 * TE_ILHA_PX + teEsqW();
  return 2 * TE_ILHA_PX + teEsqW() + TE_COL_GAP + gradeW();
}
// AO LADO de um painel da direita (Achar em Salvos): a modal fica no vao da esquerda e o veu
// quase some, para a lista que esta filtrando continuar a vista.
void teclado_ao_lado(float vao) { ladoVao = vao; }
static float teX(void) { if (ladoVao > 0.0f) return fmaxf(24.0f, (ladoVao - teW()) * 0.5f); return folhaDireita ? NV_TELA_W - 24.0f - teW() : (NV_TELA_W - teW()) * 0.5f; }
static float teGradeX(void) {
  if (teRetrato()) return teX() + (teW() - gradeW()) * 0.5f;
  return teX() + TE_ILHA_PX + teEsqW() + TE_COL_GAP;
}
static float teH(void) {
  float grade = teGradeH();
  // A coluna da esquerda tem altura propria (titulo, dica, campo, modos e
  // as dicas na base): com um alfabeto curto (hexadecimal, 3 fileiras) a
  // grade sozinha deixaria as dicas em cima do texto.
  float esq = teEsqH();
  if (teRetrato()) return 2 * TE_ILHA_PY + esq + TE_COL_GAP + grade;
  if (semGrade()) return 2 * TE_ILHA_PY + esq;
  return 2 * TE_ILHA_PY + (grade > esq ? grade : esq);
}
static float teY(void) { return (NV_TELA_H - teH()) * 0.5f; }
static float teGradeY(void) {
  return teY() + TE_ILHA_PY + (teRetrato() ? teEsqH() + TE_COL_GAP : 0.0f);
}
static const char *alfa(void) { return alfabetoAtual ? alfabetoAtual : ALFABETO; }
static char  texto[TECLADO_LONGO + 1];
static int   cursorApp = -1;   // cursor do teclado do app, em caracteres; -1 = no fim
static int   n, maxN, resultado;
static int   confirmarVazio;
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
static int   nativo, nativoPend;   // NSAlert sheet pending / on screen
#endif
static char  tituloAtual[96], dicaAtual[160];
static int   celRecebido;
static const TecladoCel *folhaCel;   // tecladocel.c, quando ligado
static Folha teCelFolha;             // modal flutuante do celular quando o teclado abre fora de Folha (Biblioteca / F06)
static GfxRect f06Ancora;            // botão que abriu o teclado/balão (w > 0 = ancora em balão hover)
void teclado_ancora(GfxRect r) { f06Ancora = r; }
static int   celFocoPend;            // campo novo: o foco comeca no celular, se ele puder
void teclado_ligar_celular(const TecladoCel *c) { folhaCel = c; }
int  teclado_celular_conectado(void) { return folhaCel && folhaCel->conectado && folhaCel->conectado(); }
static int   aberturas;    // numero da abertura atual (teclado_campo_id)
// SENHA (#216): o campo mostra pontos, nunca o texto. A modal fica na tela e
// a tela vira foto.
static int   mascarar, tipoIme, aceitaUtf8, abriuComValor;
// O que foi digitado aparece em CAIXAS (codigo curto) ou num campo de texto.
// So o campo de texto e alvo de foco: as caixas nao tem estado de foco
// desenhado, e um foco que nao se ve e um foco perdido.
static int campoCaixas(void) {
  if (fluxo00) return 0;
  return !mascarar && maxN > 0 && (teEsqW() - (float)(maxN - 1) * TE_CGAP) / (float)maxN >= TE_CX_MIN;
}
// .tpk (6+) com a grade do app: o campo vira alvo de foco (ESQUERDA da primeira
// coluna) e Esquerda/Direita nele andam o cursor; Direita no fim volta a grade.
static int teCursorApp(void) {
#if defined(NV_TPK) && !defined(NV_TPK40)
  return !imeOk() && !campoCaixas();
#else
  return 0;
#endif
}
static int campoFocavel(void) { return (imeOk() || teCursorApp()) && !campoCaixas(); }
// O QR do celular aberto DENTRO da modal (celbotao.h, "hospedado"): 0..1.
static float animQr;
// ATALHOS DE E-MAIL (#216): uma fileira de teclas que digitam o pedaco
// inteiro. Com o D-pad, "@gmail.com" sao dez teclas a menos.
static const char *ATALHOS_EMAIL[] = { ".com", "@gmail.com", "@hotmail.com", "@outlook.com" };
#define TE_N_ATALHOS ((int)(sizeof ATALHOS_EMAIL / sizeof ATALHOS_EMAIL[0]))
static int   nAtalhos;

// CAMADAS (dono, 05/10, chave do Real-Debrid no Android TV): quem precisa de
// maiuscula passava um alfabeto so, comprido, e a grade mostrava tudo de uma
// vez — a-m / n-z / A-M / N-Z / 0-9 e sinais, 5 x 13 = 65 teclas para achar
// uma. Quando o alfabeto tem as DUAS CAIXAS a grade passa a ter camadas, como
// todo teclado que a pessoa ja usa:
//   LETRAS    0-9 / a-j / k-t / u-z + os primeiros sinais do alfabeto
//   SINAIS    0-9 / todos os sinais (so existe se nao couberam na de letras;
//             sem o 0-9 quando os sinais sozinhos ja enchem a altura)
// em 10 colunas (848 px em vez de 1106) e 4 fileiras de 74 em vez de 5 a 7.
//
// Os digitos ficam na PRIMEIRA fileira das duas camadas: endereco e IP alternam
// digito e sinal, e trocar de camada a cada ponto custaria mais que a grade
// densa de antes. Pelo mesmo motivo as celulas que sobram depois do "z" recebem
// os primeiros sinais NA ORDEM DO CHAMADOR — os alfabetos de endereco comecam
// por ":/.-", os de conta por "._-@", que sao os que mais se digitam.
//
// AS TECLAS DE CAMADA moram numa fileira propria entre os caracteres e
// apagar/limpar/concluir (o lugar da fileira de atalhos do e-mail):
// maiusculas, sinais e espaco, cada uma so se o alfabeto tiver do que. Nao
// foram para a fileira de apagar/limpar/concluir porque ali, com a senha, ja
// sao quatro palavras traduzidas em 848 px; sete nao cabem em alemao. Na
// fileira propria BAIXO a partir de qualquer coluna chega nelas, e CIMA volta
// para a mesma tecla (colunaAntes).
//
// O QUE PODE SER DIGITADO NAO MUDA: cada celula sai do alfabeto do chamador, e
// a maiuscula de uma letra so e digitada se ELA estiver no alfabeto (teCaixa).
// Alfabeto de uma caixa so (padrao, portal, MAC, e-mail) nao tem camada
// nenhuma e continua pixel por pixel como era.
#define TE_COLS_CAMADA 10
enum { TE_K_CAIXA = 0, TE_K_SINAIS, TE_K_ESPACO, TE_K_HIFEN, TE_K_COM, TE_K_TV, TE_K_GMAIL, TE_K_HOTMAIL, TE_K_OUTLOOK };
static char celula[2][TE_FILEIRAS_MAX][TE_COLS_MAX];
static int  nCel[2][TE_FILEIRAS_MAX];
static int  emCamadas, camada, teclaCam[8], nTeclasCam;
// 0 minuscula, 1 so a PROXIMA letra (um toque), 2 travada (dois toques).
static int  caixa;

// Fileiras: as de caractere, a do meio (atalhos no e-mail, teclas de camada
// onde ha camadas) e a de apagar/limpar/(mostrar)/pronto, sempre a ultima.
static int fileirasChar(void) { return nFileiras - 1 - ((nAtalhos || emCamadas) ? 1 : 0); }
static int ehChar(int f) { return f >= 0 && f < fileirasChar(); }
static int ehAtalho(int f) { return nAtalhos && f == fileirasChar(); }
static int ehCamadas(int f) { return emCamadas && f == fileirasChar(); }
static int emailCompacto(void) { return fluxo00 && tipoIme == ST_IME_EMAIL; }
static int colunaPronto(void) { return (ehSenha && !ehSegredo) ? 3 : emailCompacto() ? 1 : 2; }

// A letra como sai AGORA: na caixa pedida se o alfabeto a tiver, senao na que
// ele tem. Nunca devolve o que nao esta no alfabeto.
static char teCaixa(char c) {
  char quer;
  if (!emCamadas || !isalpha((unsigned char)c)) return c;
  quer = (char)(caixa ? toupper((unsigned char)c) : tolower((unsigned char)c));
  if (strchr(alfa(), quer)) return quer;
  return (char)(caixa ? tolower((unsigned char)c) : toupper((unsigned char)c));
}

// Enche uma camada, fileira por fileira, a partir de `f`; devolve a proxima.
static int teEncher(int cam, int f, const char *src, int n, int teto) {
  int i;
  for (i = 0; i < n; i++) {
    if (nCel[cam][f] == nCols) f++;
    if (f >= teto) return teto;   // o resto fica de fora, como sempre ficou
    celula[cam][f][nCel[cam][f]++] = src[i];
  }
  return n > 0 ? f + 1 : f;
}
// Monta a grade a partir do alfabeto: as celulas de cada camada, colunas e
// fileiras. `email` = a grade de 13 colunas com a fileira de atalhos.
static void teMontarFolha(int email);
static const char *teFolhaAtalho(int k);
static int teFolhaEvento(SDL_Keycode k), tePin(void);
static void tePinEvento(SDL_Keycode k, int repete);
static int tefToque;
static void teMontar(int email) {
  if (folhaTv) { teMontarFolha(email); return; }
  const char *a = email && fluxo00 ? "abcdefghijklmnopqrstuvwxyz@1234567890._-+" : alfa(), *p;
  int letras = (int)strlen(a), teto, f;
  memset(celula, 0, sizeof celula);
  memset(nCel, 0, sizeof nCel);
  emCamadas = camada = caixa = nTeclasCam = 0;
  nAtalhos = email ? TE_N_ATALHOS : 0;
  colsTelaMontada = teColsMaxTela();
  if (!email)
    for (p = a; *p; p++)
      if (isupper((unsigned char)*p) && strchr(a, tolower((unsigned char)*p))) { emCamadas = 1; break; }
  if (!emCamadas) {
    // Colunas: 6, ou 13 quando 7 fileiras de 6 nao bastam (ver TE_COLS_LONGO),
    // ou o que fizer caber em 7 fileiras, ate TE_COLS_MAX. O e-mail e sempre
    // 13 (a-m / n-z / 0-9@._ / -+) + atalhos: 6 fileiras, a altura do padrao.
    nCols = TE_COLS;
    if (email) nCols = fluxo00 ? 9 : TE_COLS_LONGO;
    else if (letras > (TE_FILEIRAS_TV_MAX - 1) * TE_COLS) {
      nCols = TE_COLS_LONGO;
      if (letras > (TE_FILEIRAS_TV_MAX - 1) * nCols)
        nCols = (letras + TE_FILEIRAS_TV_MAX - 2) / (TE_FILEIRAS_TV_MAX - 1);
      if (nCols > TE_COLS_MAX) nCols = TE_COLS_MAX;
    }
    // Fileiras de caractere = quantas o alfabeto pede, arredondando para cima,
    // mais a do meio e a de apagar/limpar/pronto. O teto existe porque
    // `focoAnim` e vetor fixo e uma grade mais alta que isto nao cabe na tela;
    // a ULTIMA fileira de caractere pode ser parcial (39 simbolos em 6 colunas
    // deixam tres na setima), e nCel[] e o que impede o foco de entrar em
    // celula vazia.
    if (nCols > colsTelaMontada) nCols = colsTelaMontada;
    teto = teFileirasMax() - 1 - (email ? 1 : 0);
    f = teEncher(0, 0, a, letras, teto);
    if (f < 1) f = 1;
    nFileiras = f + 1 + (email ? 1 : 0);
    return;
  }
  { char let[27], dig[11], sim[64];
    int nl = 0, nd = 0, ns = 0, espaco = 0, f0, f1, sobra, rap;
    for (p = a; *p; p++) {
      unsigned char c = (unsigned char)*p;
      if (c == ' ') espaco = 1;
      else if (isalpha(c)) {
        char m = (char)tolower(c);
        if (nl < 26 && !memchr(let, m, (size_t)nl)) let[nl++] = m;
      } else if (isdigit(c)) { if (nd < 10 && !memchr(dig, c, (size_t)nd)) dig[nd++] = (char)c; }
      else if (ns < (int)sizeof sim && !memchr(sim, c, (size_t)ns)) sim[ns++] = (char)c;
    }
    if (perfilNome) {
      char seq[36];
      int nseq = 0;
      for (int i = 0; i < nl && nseq < (int)sizeof seq; i++) seq[nseq++] = let[i];
      for (int i = 0; i < nd && nseq < (int)sizeof seq; i++) seq[nseq++] = dig[i];
      nCols = TE_COLS;
      if (nCols > colsTelaMontada) nCols = colsTelaMontada;
      teto = teFileirasMax() - 2;
      f0 = teEncher(0, 0, seq, nseq, teto);
      if (f0 < 1) f0 = 1;
      teclaCam[nTeclasCam++] = TE_K_CAIXA;
      if (espaco) teclaCam[nTeclasCam++] = TE_K_ESPACO;
      if (ns > 0 && memchr(sim, '-', (size_t)ns)) teclaCam[nTeclasCam++] = TE_K_HIFEN;
      nFileiras = f0 + 2;
      return;
    }
    nCols = TE_COLS_CAMADA;
    if (nCols > colsTelaMontada) nCols = colsTelaMontada;
    teto = teFileirasMax() - 2;
    f0 = teEncher(0, 0, dig, nd, teto);
    f0 = teEncher(0, f0, let, nl, teto);
    // Os sinais rapidos: o que couber depois da ultima letra.
    sobra = f0 > 0 ? nCols - nCel[0][f0 - 1] : 0;
    rap = ns < sobra ? ns : sobra;
    if (rap > 0) { memcpy(celula[0][f0 - 1] + nCel[0][f0 - 1], sim, (size_t)rap); nCel[0][f0 - 1] += rap; }
    f1 = 0;
    if (ns > rap) {
      // Os digitos repetem em cima dos sinais enquanto isso nao fizer a camada
      // de sinais mais alta que a de letras (a senha da conta tem 32 sinais:
      // quatro fileiras so deles) — a modal nao muda de altura ao trocar.
      int soSinais = (ns + nCols - 1) / nCols, comDig = soSinais + (nd + nCols - 1) / nCols;
      if (comDig <= f0) f1 = teEncher(1, 0, dig, nd, teto);
      f1 = teEncher(1, f1, sim, ns, teto);
    }
    teclaCam[nTeclasCam++] = TE_K_CAIXA;
    if (f1) teclaCam[nTeclasCam++] = TE_K_SINAIS;
    if (espaco) teclaCam[nTeclasCam++] = TE_K_ESPACO;
    nFileiras = (f0 > f1 ? f0 : f1) + 2; }
}
#ifdef NV_TOUCH_UI
typedef struct { int tipo, coluna; char letra; } TeFocoAntes;
static TeFocoAntes teGuardarFoco(int f, int c) {
  TeFocoAntes r = { f < 0 ? -1 : ehChar(f) ? 0 : f == nFileiras - 1 ? 2 : 1, c, 0 };
  if (r.tipo == 0 && c >= 0 && c < nCel[camada][f]) r.letra = celula[camada][f][c];
  return r;
}
static void teRestaurarFoco(TeFocoAntes r, int *f, int *c) {
  *c = r.coluna;
  if (r.tipo < 0) { *f = -1; return; }
  if (r.tipo == 0) {
    for (int y = 0; y < fileirasChar(); y++) for (int x = 0; x < nCel[camada][y]; x++)
      if (celula[camada][y][x] == r.letra) { *f = y; *c = x; return; }
    *f = *c = 0;
  } else *f = r.tipo == 2 ? nFileiras - 1 : fileirasChar();
}
static void teRefluir(void) {
  if (colsTelaMontada == teColsMaxTela()) return;
  TeFocoAntes foco = teGuardarFoco(fileira, coluna), volta = teGuardarFoco(voltaF, voltaC);
  int cam = camada, cx = caixa, email = nAtalhos != 0;
  teMontar(email);
  camada = cam; caixa = cx;
  teRestaurarFoco(foco, &fileira, &coluna);
  teRestaurarFoco(volta, &voltaF, &voltaC);
  if (colunaAntes >= nCols) colunaAntes = nCols - 1;
  memset(focoAnim, 0, sizeof focoAnim);
  medido = 0;
}
#endif
static void abrirImeAgora(void);
void teclado_tipo(int tipo) {
  tipoIme = tipo == TECLADO_TIPO_EMAIL ? ST_IME_EMAIL : tipo == TECLADO_TIPO_SENHA ? ST_IME_SENHA : ST_IME_TEXTO;
  ehSenha = tipo == TECLADO_TIPO_SENHA || ehSegredo;
  mascarar = ehSenha;
  // Na folha da TV (I-41, I-43) a senha tambem pode vir do celular; o PIN e o segredo, nao.
  semCel = tipo == TECLADO_TIPO_EMAIL || ehSegredo || (ehSenha && !(folhaTv && strcmp(alfa(), "0123456789")));
  // 13 colunas (a-m / n-z / 0-9@._ / -+) + atalhos: 6 fileiras, a altura
  // do teclado padrao, em vez de 8 de 6 colunas.
  if (tipo == TECLADO_TIPO_EMAIL && !ehSegredo) teMontar(1);
  // Senha sem o modo senha do teclado do sistema: nada de abrir o IME pendente,
  // e o foco desce para a grade (a barra ficou so com o campo).
  if (senhaSemIme() || ehSegredo) {
    pendIme = 0;
    if (fileira < 0) { fileira = 0; coluna = 0; }
  }
  // Onde o teclado do sistema abre sozinho (Android), ele ja vem aberto: quem
  // toca no campo de e-mail quer o teclado do aparelho, nao a grade.
  if (aberto && imeOk() && (modoTeclado() == 2 ||
      (!fluxo00 && (semCel || ehSenha) && st_abre_sozinho() && modoTeclado() == 0))) {
    voltaF = 0; voltaC = 0;
    fileira = -1; coluna = campoFocavel() ? TE_B_CAMPO : TE_B_IME;
    abrirImeAgora();
  }
}
void teclado_mascarar(int liga) { mascarar = ehSegredo ? 1 : (liga != 0); }
void teclado_segredo(int liga) {
  ehSegredo = liga != 0;
  if (ehSegredo) {
    ehSenha = 1;
    mascarar = 1;
    semCel = 1;
    pendIme = 0;
    tipoIme = ST_IME_TEXTO;
    if (fileira < 0) { fileira = 0; coluna = 0; }
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
    nativoPend = 0;
#endif
  }
}
int  teclado_mascarado(void) { return mascarar; }
void teclado_ocultar_contador(int ocultar) { semContador = ocultar != 0; }
// Na senha do Fluxo 00 a contagem aparece: o campo só mostra pontos.
int  teclado_contador_visivel(void) {
  if (semContador || ehSegredo) return 0;
  return fluxo00 && !perfilNome ? 1 : !(ehSenha || mascarar);
}

const char *teclado_alfabeto(void) { return ALFABETO; }
static int fechandoFluxo00;
int teclado_aberto(void) { return aberto || fechandoFluxo00 || fechandoF06; }
int teclado_foco_campo(void) { return modoF06 ? 0 : (fileira < 0 ? coluna + 1 : 0); }
int teclado_camada(void) { return camada; }
int teclado_foco_tipo(void) {
  if (modoF06) return fileira == 5 ? TECLADO_FOCO_ACOES : TECLADO_FOCO_CARACTERE;
  if (fileira < 0) return TECLADO_FOCO_ESQUERDA;
  return ehChar(fileira) ? TECLADO_FOCO_CARACTERE : fileira == nFileiras - 1 ? TECLADO_FOCO_ACOES : TECLADO_FOCO_MEIO;
}
void teclado_teste_quebra(int f0, int f1, int f2) {
  segFila[0] = f0; segFila[1] = f1; segFila[2] = f2;
  segNFilas = (f2 > f1 ? f2 : f1 > f0 ? f1 : f0) + 1;
}
int teclado_caixa(void) { return caixa; }
const char *teclado_texto(void) { return texto; }
void teclado_esquecer(void) { volatile char *p = texto; size_t k = sizeof texto; while (k--) *p++ = 0; n = 0; cursorApp = -1; }

int teclado_resultado(void) {
  if (fechandoFluxo00 || fechandoF06) return TECLADO_NADA;
  int r = resultado;
  resultado = TECLADO_NADA;
  return r;
}

// O contexto da modal ("Contas e serviços · Chaves"), consumido pela proxima
// abertura: quem chama poe antes de teclado_abrir_com, e a seguinte nasce sem.
// Vale por um instante: quem pos e nao abriu nao contamina a proxima modal.
static char kickerPend[120], kickerAtual[120];
static Uint32 kickerQuando;
void teclado_contexto(const char *kicker) {
  snprintf(kickerPend, sizeof kickerPend, "%s", kicker ? kicker : "");
  kickerQuando = SDL_GetTicks();
}
#ifdef AJUSTES_TESTE
void teclado_teste_texto(const char *t) { snprintf(texto, sizeof texto, "%s", t); n = (int)strlen(texto); cursorApp = -1; }
void teclado_teste_foco(int f, int c) { fileira = f; coluna = c; eixoGrade = -1.0f; }
static void fechar(int r);
void teclado_teste_concluir(void) { fechar(TECLADO_PRONTO); }
int teclado_teste_fileira(void) { return fileira; }   // < 0: a barra dos modos
// O texto que chega do celular ou do teclado do sistema: o MESMO filtro de
// alfabeto e teto de definirDoSistema (#390).
static void definirDoSistema(const char *t);
void teclado_teste_sistema(const char *t) { definirDoSistema(t); }
// Poe a camada (0 letras, 1 sinais) e a caixa (0, 1, 2) direto; 0 se este
// alfabeto nao tem o que foi pedido.
int teclado_teste_camada(int cam, int cx) {
  int i, sinais = 0;
  for (i = 0; i < nTeclasCam; i++) if (teclaCam[i] == TE_K_SINAIS) sinais = 1;
  if ((cx && !emCamadas) || (cam && !sinais)) return 0;
  camada = cam; caixa = cx; fileira = 0; coluna = 0;
  return 1;
}
#endif

void teclado_aceitar_utf8(int liga) { aceitaUtf8 = liga != 0; }

// Tamanho da sequencia UTF-8 VALIDA (RFC-3629 estrito) que comeca em s (1 a 4), ou 0.
static int utf8Tam(const unsigned char *s) {
  unsigned char c = s[0];
  if (c == 0) return 0;
  if (c < 0x80) return 1;
  if (c >= 0xC2 && c <= 0xDF)
    return (s[1] >= 0x80 && s[1] <= 0xBF) ? 2 : 0;
  if (c == 0xE0)
    return (s[1] >= 0xA0 && s[1] <= 0xBF && s[2] >= 0x80 && s[2] <= 0xBF) ? 3 : 0;
  if ((c >= 0xE1 && c <= 0xEC) || (c >= 0xEE && c <= 0xEF))
    return (s[1] >= 0x80 && s[1] <= 0xBF && s[2] >= 0x80 && s[2] <= 0xBF) ? 3 : 0;
  if (c == 0xED)
    return (s[1] >= 0x80 && s[1] <= 0x9F && s[2] >= 0x80 && s[2] <= 0xBF) ? 3 : 0;
  if (c == 0xF0)
    return (s[1] >= 0x90 && s[1] <= 0xBF && s[2] >= 0x80 && s[2] <= 0xBF &&
            s[3] >= 0x80 && s[3] <= 0xBF) ? 4 : 0;
  if (c >= 0xF1 && c <= 0xF3)
    return (s[1] >= 0x80 && s[1] <= 0xBF && s[2] >= 0x80 && s[2] <= 0xBF &&
            s[3] >= 0x80 && s[3] <= 0xBF) ? 4 : 0;
  if (c == 0xF4)
    return (s[1] >= 0x80 && s[1] <= 0x8F && s[2] >= 0x80 && s[2] <= 0xBF &&
            s[3] >= 0x80 && s[3] <= 0xBF) ? 4 : 0;
  return 0;
}
// Maior prefixo de s[0..n) que nao termina no meio de um caractere UTF-8.
static int utf8Inteiro(const char *s, int n) {
  int k = n;
  while (k > 0 && ((unsigned char)s[k - 1] & 0xC0) == 0x80 && n - k < 3) k--;
  if (k > 0 && (unsigned char)s[k - 1] >= 0xC0) {
    int l = utf8Tam((const unsigned char *)s + k - 1);
    if (!l || k - 1 + l > n) return k - 1;   // sequencia cortada ou invalida: fica de fora
  }
  return n;
}
static int teContarChars(const char *s);
// Trunca `s` in-place para no maximo `maxBytes` bytes e (se `maxChars > 0`)
// `maxChars` codepoints UTF-8, descartando qualquer byte/sequencia invalida.
static int teTruncarUtf8(char *s, int maxBytes, int maxChars) {
  int out = 0, chars = 0;
  const unsigned char *p = (const unsigned char *)s;
  if (!s || maxBytes < 0) return 0;
  while (*p) {
    int l = utf8Tam(p);
    if (!l) { p++; continue; }
    if (maxChars > 0 && chars >= maxChars) break;
    if (out + l > maxBytes) break;
    if (out != (int)(p - (const unsigned char *)s))
      memmove(s + out, p, (size_t)l);
    out += l;
    p += l;
    chars++;
  }
  s[out] = 0;
  return out;
}

#ifdef NV_DESKTOP_UI
// DESKTOP: no grid. One text field with caret and selection; the physical
// keyboard and the system IME type into it (SDL_TEXTINPUT/SDL_TEXTEDITING).
// Byte offsets into `texto`, always on UTF-8 boundaries.
enum { TE_D_CAMPO = 0, TE_D_CANCELAR, TE_D_PRONTO, TE_D_MASCARA };
static int deCaret, deAncora, deFoco;
static char deComp[SDL_TEXTEDITINGEVENT_TEXT_SIZE];
static float deRolagem, deTextoX;
#endif
void teclado_abrir(const char *titulo, const char *dica, int max) {
  teclado_abrir_com(titulo, dica, max, NULL, NULL);
}
void teclado_permitir_vazio(int permitir) { confirmarVazio = aberto && permitir; }
void teclado_so_na_tv(void) { soTv = aberto; }

static void abrirCom(const char *titulo, const char *dica, int max,
                     const char *alfabeto, const char *inicial, int compacto) {
#ifdef NV_TOUCH_UI
  if (teTelefoneIme()) {
    // Uma nova modal nao herda nem o editor nem um dedo da entrada anterior.
    // O proximo abrirImeAgora descarta a fila antiga antes de abrir o valor novo.
    st_fechar(ST_TECLADO);
    ponteiro_cancelar_toque();
  }
#endif
  fluxo00 = compacto && !layout_modo_mobile();
#ifdef NV_DESKTOP_UI
  fluxo00 = 0;
#endif
  modoF06 = 0;
  fechandoF06 = 0;
  maxCharsN = 0;
  f06TravaAtiva = 0;
  f06RelogioF = 0.0f;
  f06Relogio = 0u;
  f06TravaAte = 0u;
  perfilNome = compacto == 2;
  alfabetoAtual = (alfabeto && *alfabeto) ? alfabeto : fluxo00 ?
    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -" : NULL;
  celb_fechar_dono(CELB_TECLADO);   // reabrir por cima nao herda o QR da anterior
  mascarar = 0; tipoIme = ST_IME_TEXTO; ehSenha = 0; ehSegredo = 0; semContador = 0; semCel = 0; soTv = 0; pendIme = 0; aceitaUtf8 = 0;
  imeCredencial = imeIndisponivel = 0;
  eixoGrade = -1.0f;
  // Uma abertura consome o modo pedido: a proxima volta a modal central.
  ladoVao = 0.0f; folhaDireita = folhaDireitaPend == 1; folhaTv = folhaDireitaPend == TECLADO_FOLHA_TV; folhaDireitaPend = 0;
  snprintf(folhaAviso, sizeof folhaAviso, "%s", folhaAvisoPend); folhaAvisoPend[0] = 0;
  nFrases = folhaTv ? nFrasePend : 0; nFrasePend = 0; memcpy(frases, frasePend, sizeof frases); fraseFoco = fraseOk = -1;
  teMontar(0);
  aberto = 1;
  if (++aberturas <= 0) aberturas = 1;
  fileira = 0; coluna = 0; colunaAntes = 0;
  voltaF = voltaC = 0; barraAntes = -1;
  medido = 0;
  fechandoFluxo00 = 0;
  resultado = TECLADO_NADA;
  confirmarVazio = 0;
  maxN = max > 0 && max <= TECLADO_LONGO ? max : TECLADO_MAX;
  // TEXTO INICIAL: editar um portal ja cadastrado nao pode obrigar a redigitar
  // o endereco inteiro. Cortado em maxN, nunca truncado no meio de nada porque
  // o alfabeto e de um byte por caractere — e o texto inicial em UTF-8 (a regex
  // guardada) e cortado antes do caractere que nao cabe, nunca no meio dele.
  snprintf(texto, sizeof texto, "%s", inicial ? inicial : "");
  texto[maxN] = 0;
  n = (int)strlen(texto);
  n = utf8Inteiro(texto, n);
  cursorApp = -1;
  texto[n] = 0;
  abriuComValor = n > 0;
  snprintf(tituloAtual, sizeof tituloAtual, "%s", titulo ? titulo : "");
  snprintf(dicaAtual,   sizeof dicaAtual,   "%s", dica   ? dica   : "");
  snprintf(kickerAtual, sizeof kickerAtual, "%s", SDL_GetTicks() - kickerQuando < 1000u ? kickerPend : "");
  kickerPend[0] = 0;
  memset(focoAnim, 0, sizeof focoAnim);
  memset(animBarra, 0, sizeof animBarra);
  celRecebido = 0;
  celFocoPend = folhaTv || (!modoF06 && !fluxo00 && layout_tv_ativo());
  animQr = 0.0f;
#ifdef NV_TOUCH_UI
  tePhoneFoco=TE_P_CAMPO;tePhoneOffset=0;tePhoneRol=(ToqueRolagem){0};
#endif
  // "Do Android": o teclado do sistema abre direto em todo campo. Voltar o
  // fecha e deixa a grade do app, com o botao Teclado da TV em foco. A abertura
  // fica PENDENTE (pendIme): login e ajustes chamam teclado_tipo logo depois,
  // e abrir duas vezes no mesmo quadro (a primeira com o tipo errado) faz o
  // IME piscar em alguns aparelhos.
  if (imeOk() && modoTeclado() == 2) {
    fileira = -1; coluna = campoFocavel() ? TE_B_CAMPO : TE_B_IME;
    pendIme = 1;
  }
#ifdef NV_DESKTOP_UI
  // Inline physical-keyboard field: used when the Mac sheet is unavailable.
  deCaret = deAncora = n; deFoco = TE_D_CAMPO; deComp[0] = 0; deRolagem = 0;
  SDL_StartTextInput();
#endif
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  nativoPend = layout_desktop_ativo();
#endif
}

void teclado_abrir_com(const char *titulo, const char *dica, int max,
                       const char *alfabeto, const char *inicial) {
  abrirCom(titulo, dica, max, alfabeto, inicial, 0);
}

void teclado_abrir_fluxo00(int tipo, const char *titulo, const char *dica, int max,
                          const char *alfabeto, const char *inicial) {
  abrirCom(titulo, dica, max, alfabeto, inicial, 1);
  if (tipo != TECLADO_TIPO_TEXTO) teclado_tipo(tipo);
  else if (fluxo00) teclado_aceitar_utf8(1);
}

static float veuPerfil;
static int veuPerfilDesfoque = 1;
void teclado_perfis_veu(float presenca, int desfoque) { veuPerfil = presenca; veuPerfilDesfoque = desfoque; }

void teclado_perfis_abrir(const char *nome, int max, int criando) {
  (void)criando;   // criar e renomear trazem o mesmo título e a mesma linha
  veuPerfil = 0;
  abrirCom("Nome do perfil", "Nome do perfil", max,
           "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -", nome, 2);
  teclado_aceitar_utf8(1);
}

void teclado_abrir_f06(const char *titulo, const char *dica, int maxChars,
                       const char *alfabeto, const char *inicial) {
  int lim = maxChars > 0 ? maxChars : TECLADO_MAX;
  int maxBytes;
  if (lim > TECLADO_F06_CHARS_MAX) lim = TECLADO_F06_CHARS_MAX;
  maxBytes = lim * 4;
  if (maxBytes > 2000) maxBytes = 2000;
  if (maxBytes > TECLADO_LONGO) maxBytes = TECLADO_LONGO;
  abrirCom(titulo, dica, maxBytes, alfabeto, inicial, 0);
  modoF06 = 1;
  fechandoF06 = 0;
  aceitaUtf8 = 1;
  maxCharsN = lim;
  maxN = maxBytes;
  n = teTruncarUtf8(texto, maxN, maxCharsN);
  cursorApp = -1;
  abriuComValor = n > 0;
  camada = 0;
  caixa = 0;
  fileira = 3; // foco inicial na tecla 'd' (fileira 3: a s d f g h j k l ')
  coluna = 2;
  eixoGrade = -1.0f;
  pendIme = 0;
  {
    int red = ajustes_animacoes_reduzidas() || anim_politica_reduzida;
    uint32_t dur = red ? 120u : 220u;
    f06RelogioF = 0.0f;
    f06Relogio = 0u;
    f06Faixa = (Faixa06){ 0.0f, 1.0f, 0u, dur, red ? LINEAR06 : ENTRA06 };
    f06TravaAte = dur;
    f06TravaAtiva = 1;
    anim = 0.0f;
  }
  tfSumir(&teCelFolha);
  if (layout_tv_ativo() && folhaCel && folhaCel->conectado && folhaCel->conectado() &&
      ajustes_busca_celular() != 2) {
    if (folhaCel->abrir(i18n("Biblioteca"), tituloAtual[0] ? i18n(tituloAtual) : "", ehSenha || mascarar))
      f06TravaAtiva = 0;
  }
}

void teclado_limite_caracteres(int maxChars) {
  if (maxChars <= 0) {
    maxCharsN = 0;
    return;
  }
  if (maxChars > TECLADO_F06_CHARS_MAX) maxChars = TECLADO_F06_CHARS_MAX;
  maxCharsN = maxChars;
  {
    int maxBytes = maxCharsN * 4;
    if (maxBytes > 2000) maxBytes = 2000;
    if (maxBytes > TECLADO_LONGO) maxBytes = TECLADO_LONGO;
    maxN = maxBytes;
  }
  n = teTruncarUtf8(texto, maxN, maxCharsN);
  if (cursorApp > maxCharsN) cursorApp = -1;
}

int teclado_f06_ativo(void) { return modoF06 && aberto; }

int teclado_credencial_ime(void) {
  return aberto && imeCredencial ? (ehSenha ? TECLADO_TIPO_SENHA : TECLADO_TIPO_EMAIL) : TECLADO_TIPO_TEXTO;
}
int teclado_fluxo00_ativo(void) { return fluxo00 && aberto; }

// O texto do sistema passa pelo ALFABETO da modal: o codigo de pareamento e
// a-z0-9, o MAC e 0-9a-f — caixa alta vira baixa quando so a baixa existe, e
// o que nao existe nele (acento, emoji) fica de fora. Com teclado_aceitar_utf8
// o caractere fora do ASCII entra INTEIRO (sequencia UTF-8 valida) se couber.
// Quando `capChars >= 0`, impoe tambem teto estrito por codepoints UTF-8.
static int filtrarUtf8(const char *t, char *dst, int cap, int capChars, int utf8) {
  const char *a = alfa();
  int w = 0, chars = 0;
  if (!dst || cap < 0) return 0;
  for (; t && *t && w < cap; t++) {
    unsigned char c = (unsigned char)*t;
    if (capChars >= 0 && chars >= capChars) break;
    if (c >= 0x80) {
      int l = utf8 ? utf8Tam((const unsigned char *)t) : 0;
      if (l && w + l > cap) break;           // nao cabe inteiro: para aqui
      if (l) { memcpy(dst + w, t, (size_t)l); w += l; t += l - 1; chars++; }
      continue;
    }
    if (((perfilNome || modoF06) && c >= ' ' && c <= '~') || strchr(a, c)) {
      dst[w++] = (char)c;
      chars++;
    } else if (isupper(c) && strchr(a, tolower(c))) {
      dst[w++] = (char)tolower(c);
      chars++;
    } else if (islower(c) && strchr(a, toupper(c))) {
      dst[w++] = (char)toupper(c);
      chars++;
    }
  }
  dst[w] = 0;
  return w;
}
static void definirDoSistema(const char *t) {
  int capChars = maxCharsN > 0 ? maxCharsN : -1;
  n = filtrarUtf8(t, texto, maxN, capChars, aceitaUtf8);
  cursorApp = -1;
}

#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
// Mac: the same contract as an NSAlert sheet with a text field. Opened on the
// first poll, after the caller's teclado_tipo/permitir_vazio.
static void fechar(int r);
static int teNativo(void) {
  if (!aberto) { nativo = nativoPend = 0; return 0; }
  if (nativoPend) {
    const char *botoes[] = { i18n("Concluir"), i18n("Cancelar") };
    nativoPend = 0;
    nativo = !desktop_native_alert(i18n(tituloAtual), dicaAtual[0] ? i18n(dicaAtual) : "", botoes, 2, 0, texto, ehSenha);
  }
  if (!nativo) return 0;
  char digitado[sizeof texto];
  int r = desktop_native_alert_result(digitado, sizeof digitado);
  if (r < 0) return 1;
  nativo = 0;
  if (r == 0) {
    definirDoSistema(digitado);
    if (n > 0 || abriuComValor || confirmarVazio) { fechar(TECLADO_PRONTO); return 1; }
  }
  fechar(TECLADO_CANCELOU);
  return 1;
}
#else
static int teNativo(void) { return 0; }
#endif
static void fechar(int r) {
#ifndef NV_DESKTOP_UI
  fechandoFluxo00 = fluxo00 && !imeCredencial && anim >= 0.01f &&
                    !(r == TECLADO_PRONTO && emailCompacto());
#ifdef NV_TOUCH_UI
  if (teTelefoneIme()) fechandoFluxo00 = 0;
#endif
#endif
  if (imeCredencial) anim = 0.0f;
  aberto = 0;
  if (folhaCel) folhaCel->fechou();
  pendIme = imeCredencial = 0;
  celb_fechar_dono(CELB_TECLADO);
  resultado = r;
  st_fechar(ST_TECLADO);
}

void teclado_fechar_imediato(void) {
  aberto = 0;
  fechandoFluxo00 = 0;
  fechandoF06 = 0;
  fluxo00 = 0;
  modoF06 = 0;
  maxCharsN = 0;
  f06TravaAtiva = 0;
  f06Ancora = (GfxRect){ 0, 0, 0, 0 };
  if (folhaCel) folhaCel->fechou();
  tfSumir(&teCelFolha);
  f06RelogioF = 0.0f;
  f06Relogio = 0u;
  f06TravaAte = 0u;
  perfilNome = 0;
  fileira = 0;
  coluna = 0;
  voltaF = 0;
  voltaC = 0;
  barraAntes = -1;
  colunaAntes = 0;
  eixoGrade = -1.0f;
  anim = 0.0f;
  animQr = 0.0f;
  pendIme = 0;
  imeCredencial = 0;
  imeIndisponivel = 0;
  mascarar = 0;
  ehSenha = 0;
  ehSegredo = 0;
  semContador = 0;
  semCel = 0;
  soTv = 0;
  aceitaUtf8 = 0;
  abriuComValor = 0;
  tipoIme = ST_IME_TEXTO;
  camada = 0;
  caixa = 0;
  confirmarVazio = 0;
  celRecebido = 0;
  resultado = TECLADO_NADA;
  memset(focoAnim, 0, sizeof focoAnim);
  memset(animBarra, 0, sizeof animBarra);
#ifdef NV_TOUCH_UI
  tePhoneFoco = TE_P_CAMPO;
  tePhoneOffset = 0;
  tePhoneRol = (ToqueRolagem){0};
#endif
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  nativo = 0;
  nativoPend = 0;
#endif
#ifdef NV_DESKTOP_UI
  deCaret = 0;
  deAncora = 0;
  deFoco = TE_D_CAMPO;
  deRolagem = 0;
  deComp[0] = 0;
#endif
  teclado_esquecer();
  celb_fechar_dono(CELB_TECLADO);
  st_fechar(ST_TECLADO);
}

static void sairBarra(void);
static void restaurarGrade(void) {
  fileira = voltaF;
  coluna = voltaC;
  eixoGrade = -1.0f;
}
static void abrirImeAgora(void) {
  int credencial = fluxo00 && semCel;
  pendIme = 0;
  if (credencial && !imeOk()) {
    restaurarGrade();
    return;
  }
  st_ime_tipo(tipoIme);
  char rotuloIme[320];
  const char *tituloIme = tituloAtual[0] ? i18n(tituloAtual) : dicaAtual[0] ? i18n(dicaAtual) : "";
  if (kickerAtual[0] && tituloIme[0]) snprintf(rotuloIme, sizeof rotuloIme, "%s · %s", i18n(kickerAtual), tituloIme);
  else snprintf(rotuloIme, sizeof rotuloIme, "%s", tituloIme);
  st_ime_rotulo(rotuloIme);
  int abriu = st_ime_abrir(ST_TECLADO, texto, maxN);
  if (!credencial) return;
  imeCredencial = abriu;
  if (abriu) { fileira = -1; coluna = TE_B_CAMPO; }
  else { imeIndisponivel = 1; restaurarGrade(); }
}
static int celSoRede;
static void okBarra(void) {
  if (coluna == TE_B_CAMPO && teCursorApp()) { sairBarra(); return; }   // OK volta as letras
  if (coluna == TE_B_MASCARA) { mascarar = !mascarar; medido = 0; return; }
  if (coluna == TE_B_CEL && (folhaTv || (!modoF06 && !fluxo00 && layout_tv_ativo())) && folhaCel && !celSoRede && folhaCel->pode() && folhaCel->abrir(kickerAtual[0] ? i18n(kickerAtual) : "", i18n(tituloAtual), ehSenha || mascarar)) {
    celb_fechar_dono(CELB_TECLADO); st_fechar(ST_TECLADO);
    return;
  }
  if (coluna == TE_B_CEL) {
    // O QR abre AQUI DENTRO, embaixo do segmentado (celb_desenhar_em). OK com
    // o codigo na tela nao faz nada (quem aperta esta "confirmando"); com o
    // endereco vencido ou sem rede, gera outro.
    st_fechar(ST_TECLADO);
    if (!celb_embutido(CELB_TECLADO) || celular_estado() != CEL_ESPERANDO)
      celb_abrir_embutido(CELB_TECLADO, tituloAtual);
    else if (folhaTv) celb_fechar_dono(CELB_TECLADO);   // o botao virou "Fechar QR"
    return;
  }
  celb_fechar_dono(CELB_TECLADO);   // um modo de cada vez
  if (coluna == TE_B_FALAR) {
    st_voz_teclado_inicial(texto);
    st_voz_iniciar(ST_TECLADO);
    if (emailCompacto() && st_estado() == ST_DIGITANDO && st_dono() == ST_TECLADO) {
      imeCredencial = 1;
      coluna = TE_B_CAMPO;
    }
  }
  else abrirImeAgora();
}

void teclado_comecar_maiusculas(void) { if (emCamadas) caixa = 2; }
int teclado_voz_disponivel(void) { return teclado_modo_existe(TECLADO_MODO_FALAR); }
void teclado_voz_abrir(void) {
  if (!teclado_aberto() || !vozOk()) return;
  fileira = -1; coluna = TE_B_FALAR;
  okBarra();
}
void teclado_qr_rede(void) { if (!aberto) return; fileira = -1; coluna = TE_B_CEL; if (celb_embutido(CELB_TECLADO)) return; celSoRede = 1; okBarra(); celSoRede = 0; }
void teclado_folha_salvar(void) {
  if (!aberto || (n < 1 && !abriuComValor && !confirmarVazio)) return;
  fechar(TECLADO_PRONTO);
}
void teclado_celular_abrir(void) {
  if (!teclado_aberto() || soTv || !celb_digitar_disponivel()) return;
  fileira = -1; coluna = TE_B_CEL;
  okBarra();
}

// Os modos que existem agora: rotulo e alvo de foco de cada um, na ordem em
// que sao desenhados.
static int teModos(const char **rot, int *col) {
  int k = 0;
  if (imeOk()) { rot[k] = "Teclado da TV"; col[k++] = TE_B_IME; }
  if (vozOk()) { rot[k] = "Falar"; col[k++] = TE_B_FALAR; }
  if (celOk()) { rot[k] = "Digitar pelo celular"; col[k++] = TE_B_CEL; }
  // No fluxo00 semGrade() e imeCredencial, e com o IME de credencial aberto
  // o teSpecDesenhar volta sem desenhar: a tecla existiria na lista sem nunca
  // aparecer (alvo de foco fantasma). Fora dele o sistema tem o proprio olho.
  if (ehSenha && semGrade() && !fluxo00) { rot[k] = mascarar ? "Mostrar" : "Ocultar"; col[k++] = TE_B_MASCARA; }
  return k;
}
// O alvo `c` da coluna da esquerda existe agora?
static int barraValida(int c) {
  const char *rot[4];
  int col[4], k = teModos(rot, col), i;
  if (c == TE_B_CAMPO) return campoFocavel();
  for (i = 0; i < k; i++) if (col[i] == c) return 1;
  return 0;
}
// Fechado, responde pelo aparelho: as restricoes do ultimo campo (senha, e-mail)
// ficam ate a proxima abertura e nao valem para o botao que ainda vai abrir.
int teclado_modo_existe(int modo) {
  if (modo == TECLADO_MODO_FALAR) return aberto ? vozOk() : vozAparelho();
  if (modo == TECLADO_MODO_CELULAR) return aberto ? celOk() : celAparelho();
  return 0;
}
void teclado_iniciar_modo(int modo) {
  int c = modo == TECLADO_MODO_FALAR ? TE_B_FALAR : TE_B_CEL;
  if (!teclado_modo_existe(modo) || !barraValida(c)) return;
  pendIme = 0;
  fileira = -1; coluna = c;
  okBarra();
}
static int barraPadrao(void) {
  const char *rot[4];
  int col[4], k = teModos(rot, col);
  return campoFocavel() ? TE_B_CAMPO : (k ? col[0] : TE_B_CAMPO);
}
// Entra na coluna da esquerda guardando de onde saiu; volta para o alvo em que
// a pessoa estava da ultima vez (campo na primeira).
static void entrarBarra(int alvo) {
  if (!temBarra()) return;
  fraseFoco = -1;
  if (fileira >= 0) { voltaF = fileira; voltaC = coluna; }
  if (alvo < 0 || !barraValida(alvo)) alvo = barraValida(barraAntes) ? barraAntes : barraPadrao();
  fileira = -1; coluna = alvo;
}
static int colunasDe(int f);
// .tpk com "Teclado: Do sistema": a grade do app fica escondida e o foco nunca
// entra nela. Excecao: texto que chegou do celular, que a pessoa confere e
// conclui na tecla "Concluir".
static int semGrade(void) {
  if (fluxo00) return imeCredencial;
  return st_teclado_so_sistema() && !celRecebido && !senhaSemIme();
}
static void sairBarra(void) {
  int f = voltaF, c = voltaC;
  if (semGrade()) { barraAntes = coluna; return; }
  barraAntes = coluna;
  if (f < 0 || f >= nFileiras || colunasDe(f) < 1) { f = 0; c = 0; }
  if (c >= colunasDe(f)) c = colunasDe(f) - 1;
  fileira = f; coluna = c < 0 ? 0 : c;
}
static void focarBarra(int c, int b) { (void)b; if (aberto) entrarBarra(c); }
static void focarTecla(int f, int c) {
  if (!aberto || f < 0 || f >= nFileiras || semGrade()) return;
  if (fileira < 0) barraAntes = coluna;
  else if (!ehChar(f) && ehChar(fileira)) colunaAntes = coluna;
  fileira = f; coluna = c;
  fraseFoco = -1;
  eixoGrade = -1.0f;
}

// Quantas teclas a fileira tem NA CAMADA A VISTA. Pode ser 0: a camada de
// sinais costuma ter menos fileiras que a de letras, e a navegacao pula as
// vazias (proxFileira) em vez de pousar numa celula que nao existe.
static int colunasDe(int f) {
  if (f >= nFileiras - 1) return colunaPronto() + 1;
  if (ehAtalho(f)) return nAtalhos;
  if (ehCamadas(f)) return nTeclasCam;
  if (emailCompacto() && f == fileirasChar() - 1) return nCel[0][f] + 1;
  return f >= 0 ? nCel[camada][f] : 0;
}
// --- FLUXO 06 (B5): teclado largo opaco 1200x605 + campo 1200x84 -------------
enum { TE_F06_LINHAS = 6, TE_F06_ACENTOS = 12, TE_F06_COLS = 10, TE_F06_ACOES = 5 };
static const char *const TE_F06_AC_MIN[TE_F06_ACENTOS] = {
  "á", "à", "â", "ã", "é", "ê", "í", "ó", "ô", "õ", "ú", "ç"
};
static const char *const TE_F06_AC_MAI[TE_F06_ACENTOS] = {
  "Á", "À", "Â", "Ã", "É", "Ê", "Í", "Ó", "Ô", "Õ", "Ú", "Ç"
};
static const char *const TE_F06_LETRAS[4][TE_F06_COLS] = {
  { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0" },
  { "q", "w", "e", "r", "t", "y", "u", "i", "o", "p" },
  { "a", "s", "d", "f", "g", "h", "j", "k", "l", "'" },
  { "z", "x", "c", "v", "b", "n", "m", ",", ".", "@" }
};
static const char *const TE_F06_MAIUSC[4][TE_F06_COLS] = {
  { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0" },
  { "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P" },
  { "A", "S", "D", "F", "G", "H", "J", "K", "L", "'" },
  { "Z", "X", "C", "V", "B", "N", "M", ",", ".", "@" }
};
static const char *const TE_F06_SINAIS[4][TE_F06_COLS] = {
  { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0" },
  { "!", "@", "#", "$", "%", "&", "*", "(", ")", "-" },
  { "+", "=", "/", "\\", ":", ";", "\"", "?", "_", "~" },
  { "[", "]", "{", "}", "<", ">", "|", "^", "`", "—" }
};
static const float TE_F06_ACAO_W[TE_F06_ACOES] = {
  162.0f, 162.0f, 448.0f, 162.0f, 162.0f
};

static int teF06Cols(int f) {
  if (f == 0) return TE_F06_ACENTOS;
  if (f >= 1 && f <= 4) return TE_F06_COLS;
  if (f == 5) return TE_F06_ACOES;
  return 0;
}

static float teF06BaseX(void) {
  if (f06Ancora.w > 0.0f) {
    float x = f06Ancora.x;
    if (x + 1200.0f > NV_TELA_W - 120.0f) x = f06Ancora.x + f06Ancora.w - 1200.0f;
    if (x < 120.0f) x = 120.0f;
    if (x + 1200.0f > NV_TELA_W - 96.0f) x = NV_TELA_W - 96.0f - 1200.0f;
    return x;
  }
  return (NV_TELA_W - 1200.0f) * 0.5f;
}
static int teF06TemCel(void) {
  return layout_tv_ativo() && ((folhaCel && folhaCel->pode && folhaCel->pode()) || celOk());
}
static float teF06TopoY(void) {
  if (f06Ancora.w > 0.0f) {
    float y = f06Ancora.y + f06Ancora.h + 14.0f;
    float hTot = 82.0f + 605.0f;
    if (y + hTot > NV_TELA_H - 24.0f) y = NV_TELA_H - 24.0f - hTot;
    return y;
  }
  return 152.0f;
}
static float teF06PainelY(void) {
  if (f06Ancora.w > 0.0f) return teF06TopoY() + 82.0f;
  return dicaAtual[0] ? 309.0f : 260.0f;
}

#define TE_F06_X (teF06BaseX())
#define TE_F06_PAINEL_R 44.0f   // canto do painel largo nas pranchas B5
static GfxRect teF06TeclaRect(int f, int c) {
  const float painelX = TE_F06_X, painelY = teF06PainelY();
  const float pad = 32.0f, gap = 10.0f;
  const float innerX = painelX + pad;
  const float innerW = 1200.0f - 2.0f * pad; // 1136 px
  GfxRect r = { innerX, painelY + pad, 0.0f, 84.0f };
  if (f == 0) {
    float kw = (innerW - (float)(TE_F06_ACENTOS - 1) * gap) / (float)TE_F06_ACENTOS;
    r.x = innerX + (float)c * (kw + gap);
    r.y = painelY + pad;
    r.w = kw;
    r.h = 60.0f;
  } else if (f >= 1 && f <= 4) {
    float kw = (innerW - (float)(TE_F06_COLS - 1) * gap) / (float)TE_F06_COLS;
    r.x = innerX + (float)c * (kw + gap);
    // pad(32) + acentos(60) + gap(10) + divisor(1) + gap(10) = 113
    r.y = painelY + 113.0f + (float)(f - 1) * (84.0f + gap);
    r.w = kw;
    r.h = 84.0f;
  } else {
    float x = innerX;
    for (int i = 0; i < c && i < TE_F06_ACOES; i++) x += TE_F06_ACAO_W[i] + gap;
    r.x = x;
    r.y = painelY + 113.0f + 4.0f * (84.0f + gap); // +489
    r.w = (c >= 0 && c < TE_F06_ACOES) ? TE_F06_ACAO_W[c] : 162.0f;
    r.h = 84.0f;
  }
  return r;
}

static const char *teF06TeclaTexto(int f, int c) {
  if (f == 0 && c >= 0 && c < TE_F06_ACENTOS)
    return caixa ? TE_F06_AC_MAI[c] : TE_F06_AC_MIN[c];
  if (f >= 1 && f <= 4 && c >= 0 && c < TE_F06_COLS) {
    if (camada) return TE_F06_SINAIS[f - 1][c];
    return caixa ? TE_F06_MAIUSC[f - 1][c] : TE_F06_LETRAS[f - 1][c];
  }
  return "";
}

static int teF06TemTexto(const char *s) {
  for (const unsigned char *p = (const unsigned char *)s; p && *p; p++)
    if (*p > ' ') return 1;
  return 0;
}

static int tePodeInserirTexto(const char *s) {
  int addBytes = 0, addChars = 0;
  const unsigned char *p = (const unsigned char *)s;
  if (!p || !*p) return 0;
  while (*p) {
    int l = utf8Tam(p);
    if (!l) return 0;
    addBytes += l;
    addChars++;
    p += l;
  }
  if (n + addBytes > maxN) return 0;
  if (maxCharsN > 0 && teContarChars(texto) + addChars > maxCharsN) return 0;
  return 1;
}

static void teF06AbrirCelular(void) {
  if (folhaCel && folhaCel->pode && folhaCel->pode() &&
      folhaCel->abrir(i18n("Biblioteca"), tituloAtual[0] ? i18n(tituloAtual) : "", ehSenha || mascarar)) {
    return;
  }
  if (celOk()) {
    if (!celb_embutido(CELB_TECLADO) || celular_estado() != CEL_ESPERANDO)
      celb_abrir_embutido(CELB_TECLADO, tituloAtual);
    else celb_fechar_dono(CELB_TECLADO);
  }
}
static void teF06FocarCel(int a, int b) { (void)a; (void)b; if (aberto && modoF06) { fileira = -1; coluna = 0; } }
static void teF06AtivarCel(int a, int b) { (void)a; (void)b; if (aberto && modoF06) teF06AbrirCelular(); }

static void teF06MoverVertical(int dir) {
  if (fileira == 0 && dir < 0 && teF06TemCel()) {
    fileira = -1;
    coluna = 0;
    return;
  }
  if (fileira == -1 && dir > 0) {
    fileira = 0;
    coluna = teF06Cols(0) - 1;
    eixoGrade = -1.0f;
    return;
  }
  int destino = fileira + dir;
  int cols;
  float menor = 1e9f;
  int melhor = 0;
  if (destino < 0 || destino >= TE_F06_LINHAS) return;
  if (eixoGrade < 0.0f) {
    GfxRect origem = teF06TeclaRect(fileira, coluna);
    eixoGrade = origem.x + origem.w * 0.5f;
  }
  cols = teF06Cols(destino);
  for (int c = 0; c < cols; c++) {
    GfxRect r = teF06TeclaRect(destino, c);
    float dist = fabsf(r.x + r.w * 0.5f - eixoGrade);
    if (dist < menor) { menor = dist; melhor = c; }
  }
  fileira = destino;
  coluna = melhor;
}

static void fecharF06(int r) {
  int red = ajustes_animacoes_reduzidas() || anim_politica_reduzida;
  float cur = valor06(f06Faixa, f06Relogio);
  if (cur > 0.01f) {
    alvo06(&f06Faixa, f06Relogio, 0.0f, red ? 120u : 160u, red ? LINEAR06 : SAI06);
    fechandoF06 = 1;
  } else {
    fechandoF06 = 0;
    anim = 0.0f;
  }
  aberto = 0;
  f06TravaAtiva = 0;
  f06Ancora = (GfxRect){ 0, 0, 0, 0 };
  if (folhaCel) folhaCel->fechou();
  tfSumir(&teCelFolha);
  pendIme = imeCredencial = 0;
  celb_fechar_dono(CELB_TECLADO);
  resultado = r;
  st_fechar(ST_TECLADO);
}

static void teF06Aplicar(void) {
  if (fileira == -1) {
    teF06AbrirCelular();
    return;
  }
  if (fileira >= 0 && fileira <= 4) {
    const char *s = teF06TeclaTexto(fileira, coluna);
    int anterior = n;
    if (s[0] && tePodeInserirTexto(s)) {
      n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, s);
      if (caixa == 1 && n > anterior && (fileira == 0 || !camada)) {
        unsigned char c0 = (unsigned char)s[0];
        if (c0 >= 0x80 || isalpha(c0)) caixa = 0;
      }
    }
    return;
  }
  if (fileira == 5) {
    if (coluna == 0) { caixa = (caixa + 1) % 3; return; }
    if (coluna == 1) { camada = !camada; return; }
    if (coluna == 2) {
      if (tePodeInserirTexto(" "))
        n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, " ");
      return;
    }
    if (coluna == 3) {
      n = (int)busca_apagar_antes(texto, (size_t)n, &cursorApp);
      return;
    }
    if (coluna == 4) {
      if (!confirmarVazio && !teF06TemTexto(texto)) return;
      fecharF06(TECLADO_PRONTO);
      return;
    }
  }
}

static void focarF06(int f, int c) {
  if (!aberto || !modoF06 || f06TravaAtiva || f < 0 || f >= TE_F06_LINHAS) return;
  if (c < 0 || c >= teF06Cols(f)) return;
  fileira = f;
  coluna = c;
  eixoGrade = -1.0f;
}

static void ativarF06(int f, int c) {
  if (!aberto || !modoF06 || f06TravaAtiva || f < 0 || f >= TE_F06_LINHAS) return;
  if (c < 0 || c >= teF06Cols(f)) return;
  fileira = f;
  coluna = c;
  eixoGrade = -1.0f;
  teF06Aplicar();
}

#ifdef AJUSTES_TESTE
int teclado_teste_colunas(void) { return modoF06 ? teF06Cols(fileira) : nCols; }
char teclado_teste_glifo(void) {
  if (modoF06) {
    if (!teclado_aberto() || fileira < 1 || fileira > 4 || coluna < 0 || coluna >= TE_F06_COLS) return 0;
    return teF06TeclaTexto(fileira, coluna)[0];
  }
  if (!teclado_aberto() || !ehChar(fileira) || coluna < 0 || coluna >= nCel[camada][fileira]) return 0;
  return teCaixa(celula[camada][fileira][coluna]);
}
#endif
static int proxFileira(int f, int d) {
  do f += d; while (f >= 0 && f < nFileiras && colunasDe(f) < 1);
  return f;
}
// AS TECLAS DE CAMADA OCUPAM DUAS COLUNAS CADA, a partir da esquerda, e o
// espaco (sempre a ultima) vai dali ate o fim da grade — como os modificadores
// do canto de um teclado de verdade, alinhados as teclas de cima. Vindo de uma
// fileira de caractere, BAIXO cai na tecla que esta EMBAIXO daquela coluna.
#define TE_CAM_COLS 2
static int camDeColuna(int c) {
  int i = c / TE_CAM_COLS;
  return i < nTeclasCam ? i : nTeclasCam - 1;
}

static GfxRect retangulo(int f, int c) {
  GfxRect r;
  r.y = teGradeY() + (float)f * TE_PASSO;
  r.h = TE_TECLA;
  if (ehChar(f)) {
    r.x = teGradeX() + (float)c * TE_PASSO;
    r.w = TE_TECLA;
  } else if (f == nFileiras - 1) {
    // apagar / limpar / (mostrar) / CONCLUIR: o ultimo e 1,3 vez os outros.
    int k = colunasDe(f), i;
    float unid = (gradeW() - (float)(k - 1) * TE_GAP) / ((float)(k - 1) + 1.3f);
    r.y = teGradeY() + (float)(nFileiras - 1) * TE_PASSO - TE_GAP + 20.0f;
    r.h = TE_EXTRA_H;
    r.x = teGradeX();
    for (i = 0; i < c; i++) r.x += unid + TE_GAP;
    r.w = c == k - 1 ? unid * 1.3f : unid;
  } else if (ehCamadas(f)) {
    r.x = teGradeX() + (float)(c * TE_CAM_COLS) * TE_PASSO;
    r.w = (teclaCam[c] == TE_K_ESPACO && c == nTeclasCam - 1) ? teGradeX() + gradeW() - r.x
                                                              : (float)TE_CAM_COLS * TE_PASSO - TE_GAP;
  } else {
    int k = colunasDe(f);
    r.w = (gradeW() - (float)(k - 1) * TE_GAP) / (float)k;
    r.x = teGradeX() + (float)c * (r.w + TE_GAP);
  }
  return r;
}

enum { TE_SPEC_TECLA = 82, TE_SPEC_NOME_W = 480, TE_SPEC_CRED_W = 480 };
static float teSpecGradeW(void) {
  return nCols * TE_SPEC_TECLA + (nCols - 1) * NV_SP_BUTTONS;
}
static GfxRect teSpecTecla(int f, int c) {
  float passo = TE_SPEC_TECLA + NV_SP_BUTTONS;
  GfxRect r = { c * passo, f * passo, TE_SPEC_TECLA, TE_SPEC_TECLA };
  if (ehChar(f)) {
    if (emailCompacto() && c >= nCel[0][f]) r.w = teSpecGradeW() - r.x;
  } else {
    int quantidade = colunasDe(f);
    r.w = (teSpecGradeW() - (quantidade - 1) * NV_SP_BUTTONS) / quantidade;
    r.x = c * (r.w + NV_SP_BUTTONS);
  }
  return r;
}

static void teSpecMoverVertical(int dir) {
  int destino = proxFileira(fileira, dir);
  if (destino < 0 || destino >= nFileiras) return;
  if (eixoGrade < 0.0f) {
    GfxRect origem = teSpecTecla(fileira, coluna);
    eixoGrade = origem.x + origem.w * 0.5f;
  }
  float menor = teSpecGradeW();
  for (int c = 0; c < colunasDe(destino); c++) {
    GfxRect tecla = teSpecTecla(destino, c);
    float distancia = fabsf(tecla.x + tecla.w * 0.5f - eixoGrade);
    if (distancia < menor) { menor = distancia; coluna = c; }
  }
  fileira = destino;
}

// O rotulo da ultima fileira. As tres teclas sao o unico ponto da modal com
// palavra em vez de caractere, e por isso as tres estao na tabela de i18n.
static const char *rotuloExtra(int c) {
  if (c == 0) return "apagar";
  if (c == 1) return "limpar";
  if (ehSenha && !ehSegredo && c == 2) return mascarar ? "mostrar" : "ocultar";
  return "Concluir";
}

static void aplicar(void) {
  if (ehChar(fileira)) {
    if (coluna >= colunasDe(fileira)) return;
    if (emailCompacto() && coluna >= nCel[0][fileira]) {
      n = (int)busca_apagar_antes(texto, (size_t)n, &cursorApp);
      return;
    }
    char letra = celula[camada][fileira][coluna];
    char digitado[] = { teCaixa(letra), 0 };
    int anterior = n;
    if (tePodeInserirTexto(digitado))
      n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, digitado);
    if (caixa == 1 && (!fluxo00 || (n > anterior && isalpha((unsigned char)letra)))) caixa = 0;
    return;
  }
  if (ehCamadas(fileira)) {
    int k = teclaCam[coluna < nTeclasCam ? coluna : 0];
    if (k == TE_K_CAIXA) caixa = (caixa + 1) % 3;
    else if (k == TE_K_SINAIS) camada = !camada;
    else if (k == TE_K_HIFEN) {
      if (tePodeInserirTexto("-"))
        n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, "-");
    } else if (teFolhaAtalho(k)) {
      const char *a = teFolhaAtalho(k);
      if (a[0] == '@' && strchr(texto, '@')) a++;
      if (tePodeInserirTexto(a)) n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, a);
    } else if (tePodeInserirTexto(" ")) {
      n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, " ");
    }
    return;
  }
  if (ehAtalho(fileira)) {
    const char *a = ATALHOS_EMAIL[coluna < nAtalhos ? coluna : 0];
    // "@gmail.com" depois de um "@" ja digitado nao duplica a arroba.
    if (a[0] == '@' && strchr(texto, '@')) a++;
    if (tePodeInserirTexto(a))
      n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, a);
    return;
  }
  int acao = coluna + emailCompacto();
  // Apagar tira UM caractere (nao um byte: o texto pode ter UTF-8), o de antes do cursor.
  if (acao == 0) { n = (int)busca_apagar_antes(texto, (size_t)n, &cursorApp); return; }
  if (acao == 1) { teclado_esquecer(); return; }
  if (ehSenha && !ehSegredo && acao == 2) { mascarar = !mascarar; return; }
  // Preserve clearing an existing field; optional fields may also explicitly
  // confirm an empty value when they opened empty. Pairing remains nonempty.
  if (n < 1 && !abriuComValor && !confirmarVazio && !(fluxo00 && semCel)) return;
  fechar(TECLADO_PRONTO);
}

int teclado_campo_id(void) {
  const char *a = alfa();
  if (!aberto || semCel || soTv || ehSegredo) return 0;
  if (ehSenha && a[strspn(a, "0123456789")] == 0) return 0;   // PIN
  return aberturas;
}
void teclado_campo_info(char *titulo, size_t nT, char *dica, size_t nD, int *senha, int *max) {
  snprintf(titulo, nT, "%s", tituloAtual[0] ? i18n(tituloAtual) : "");
  snprintf(dica, nD, "%s", dicaAtual[0] ? i18n(dicaAtual) : "");
  *senha = ehSenha || mascarar;
  *max = maxCharsN > 0 ? maxCharsN : maxN;
}
int teclado_campo_receber(int id, const char *t, int pronto) {
  if (!id || id != teclado_campo_id() || !t) return 0;
  st_fechar(ST_TECLADO);
  celb_fechar_dono(CELB_TECLADO);
  definirDoSistema(t);
  celRecebido = 1;
  if (folhaCel && folhaCel->recebeu()) {
    if (!modoF06) { fileira = nFileiras - 1; coluna = colunaPronto(); }
    return 1;
  }   // a pessoa confere na TV
  if (!modoF06) { fileira = nFileiras - 1; coluna = colunaPronto(); }
#ifdef NV_TOUCH_UI
  if (teTelefoneIme()) tePhoneFoco = TE_P_PRONTO;
#endif
#ifdef NV_DESKTOP_UI
  deCaret = deAncora = n;
#endif
  if (!pronto) return 1;
  if (modoF06 ? !confirmarVazio && !teF06TemTexto(texto) : n < 1 && !abriuComValor && !confirmarVazio) return 0;
  if (modoF06) fecharF06(TECLADO_PRONTO); else fechar(TECLADO_PRONTO);
  return 1;
}

// Accents, IME and emoji reach free-text fields (both cases and a space);
// codes, PINs, MAC and lowercase-only fields keep the caller's alphabet.
static int teLivre(void) { return aceitaUtf8 || (strchr(alfa(), ' ') && strchr(alfa(), 'A')); }
#ifdef NV_DESKTOP_UI
static int deLivre(void) { return teLivre(); }
static int dePasso(int i, int d) {
  if (d < 0) { if (i > 0) do i--; while (i > 0 && ((unsigned char)texto[i] & 0xC0) == 0x80); }
  else if (i < n) do i++; while (i < n && ((unsigned char)texto[i] & 0xC0) == 0x80);
  return i;
}
static void deLimitar(void) {
  if (deCaret > n) deCaret = n;
  if (deAncora > n) deAncora = n;
}
static void deApagarSelecao(void) {
  int a = deAncora < deCaret ? deAncora : deCaret, b = deAncora < deCaret ? deCaret : deAncora;
  memmove(texto + a, texto + b, (size_t)(n - b + 1));
  n -= b - a; deCaret = deAncora = a;
}
static void deInserir(const char *s) {
  char f[TECLADO_LONGO + 1];
  int k, remChars;
  deApagarSelecao();
  remChars = maxCharsN > 0 ? maxCharsN - teContarChars(texto) : -1;
  if (maxCharsN > 0 && remChars <= 0) return;
  k = filtrarUtf8(s, f, maxN - n, remChars, deLivre());
  memmove(texto + deCaret + k, texto + deCaret, (size_t)(n - deCaret + 1));
  memcpy(texto + deCaret, f, (size_t)k);
  n += k; deCaret = deAncora = deCaret + k;
}
static void deConcluir(void) {
  if (n < 1 && !abriuComValor && !confirmarVazio) return;
  fechar(TECLADO_PRONTO);
}
static void deAcionar(int id, int b) {
  (void)b;
  if (!aberto) return;
  if (id == TE_D_CANCELAR) fechar(TECLADO_CANCELOU);
  else if (id == TE_D_MASCARA && ehSenha && !ehSegredo) mascarar = !mascarar;
  else if (id == TE_D_PRONTO) deConcluir();
}
// Click in the field: caret at the nearest character boundary.
static void deClique(int id, int b) {
  char pre[TECLADO_LONGO + 1];
  int i = 0, melhor = 0;
  float x = ponteiro_x() - deTextoX, dist = 1e9f;
  (void)id; (void)b;
  if (!aberto || mascarar) { deCaret = deAncora = n; deFoco = TE_D_CAMPO; return; }
  for (;;) {
    float w, d;
    memcpy(pre, texto, (size_t)i); pre[i] = 0;
    w = (float)txt_largura(TXT_AJ_INSP, pre); d = fabsf(w - x);
    if (d < dist) { dist = d; melhor = i; }
    if (i >= n) break;
    i = dePasso(i, 1);
  }
  deCaret = deAncora = melhor; deFoco = TE_D_CAMPO;
}
static void deEvento(const SDL_Event *e) {
  SDL_Keycode k;
  int cmd, sh, a, b;
  deLimitar();
  if (e->type == SDL_TEXTEDITING) { snprintf(deComp, sizeof deComp, "%s", e->edit.text); return; }
  if (e->type == SDL_TEXTINPUT) { deComp[0] = 0; deFoco = TE_D_CAMPO; deInserir(e->text.text); return; }
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  cmd = (e->key.keysym.mod & (KMOD_GUI | KMOD_CTRL)) != 0;
  sh = (e->key.keysym.mod & KMOD_SHIFT) != 0;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    if (deComp[0]) return;   // Esc first cancels an IME composition
    fechar(TECLADO_CANCELOU); return;
  }
  if (deComp[0]) return;     // the IME owns the keys while composing
  a = deAncora < deCaret ? deAncora : deCaret; b = deAncora < deCaret ? deCaret : deAncora;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (!e->key.repeat) { if (deFoco == TE_D_CAMPO) deConcluir(); else deAcionar(deFoco, 0); }
    return;
  }
  if (k == SDLK_TAB) {
    static const int ordem[] = { TE_D_CAMPO, TE_D_MASCARA, TE_D_CANCELAR, TE_D_PRONTO };
    int i = 0, d = sh ? 3 : 1;
    while (ordem[i] != deFoco) i++;
    do i = (i + d) % 4; while (ordem[i] == TE_D_MASCARA && (!ehSenha || ehSegredo));
    deFoco = ordem[i]; return;
  }
  if (cmd && k == SDLK_a) { deAncora = 0; deCaret = n; return; }
  if (cmd && (k == SDLK_c || k == SDLK_x)) {
    if (mascarar || a == b) return;   // a password never leaves through the clipboard
    { char sel[TECLADO_LONGO + 1];
      memcpy(sel, texto + a, (size_t)(b - a)); sel[b - a] = 0;
      SDL_SetClipboardText(sel); }
    if (k == SDLK_x) deApagarSelecao();
    return;
  }
  if (cmd && k == SDLK_v) {
    char *c = SDL_GetClipboardText(), *q;
    if (!c) return;
    for (q = c; *q; q++) if ((unsigned char)*q < ' ') *q = ' ';   // one line
    deInserir(c); SDL_free(c);
    return;
  }
  if (k == SDLK_BACKSPACE || k == SDLK_DELETE) {
    if (a == b) deAncora = cmd ? (k == SDLK_BACKSPACE ? 0 : n) : dePasso(deCaret, k == SDLK_BACKSPACE ? -1 : 1);
    deApagarSelecao(); return;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_HOME || k == SDLK_END || k == SDLK_UP || k == SDLK_DOWN) {
    int ini = k == SDLK_HOME || k == SDLK_UP || (cmd && k == SDLK_LEFT);
    int fim = k == SDLK_END || k == SDLK_DOWN || (cmd && k == SDLK_RIGHT);
    int c = ini ? 0 : fim ? n : (!sh && a != b) ? (k == SDLK_LEFT ? a : b)
          : dePasso(deCaret, k == SDLK_LEFT ? -1 : 1);
    deCaret = c; if (!sh) deAncora = c;
    deFoco = TE_D_CAMPO;
  }
}
#endif

static void teclado_evento_(const SDL_Event *e) {
  SDL_Keycode k;
#ifdef NV_DESKTOP_UI
  if (aberto) deEvento(e);
  return;
#endif
  if (modoF06) {
    if (fechandoF06 || !aberto) return;
    if (st_evento(e)) return;   // teclado nativo do sistema: mesma entrega por sistexto
    if (e->type == SDL_TEXTINPUT) {
      if (f06TravaAtiva) return;
      char f[TECLADO_LONGO + 1];
      int remChars = maxCharsN > 0 ? maxCharsN - teContarChars(texto) : -1;
      int klen = (maxCharsN > 0 && remChars <= 0)
        ? 0 : filtrarUtf8(e->text.text, f, maxN - n, remChars, 1);
      if (klen > 0) n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, f);
      return;
    }
    if (e->type != SDL_KEYDOWN) return;
    k = e->key.keysym.sym;
    if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
      if (e->key.repeat) return;
      fecharF06(TECLADO_CANCELOU);
      return;
    }
    if (f06TravaAtiva) return;
    if (k == SDLK_BACKSPACE) {
      if (n > 0) { n = (int)busca_apagar_antes(texto, (size_t)n, &cursorApp); return; }
      if (!e->key.repeat) fecharF06(TECLADO_CANCELOU);
      return;
    }
    if (k == SDLK_DELETE) {
      if (n > 0) n = (int)busca_apagar_antes(texto, (size_t)n, &cursorApp);
      return;
    }
#ifdef NV_TOUCH_UI
    // Interface movel (o desenho mostra tePhoneDesenhar, nao a grade F06):
    // navegacao e OK seguem o fluxo do teclado nativo, como no modo padrao.
    if (teTelefoneIme() && tePhoneEvento(e)) return;
#endif
    if (k == SDLK_UP || k == SDLK_DOWN) { teF06MoverVertical(k == SDLK_UP ? -1 : 1); return; }
    if (k == SDLK_LEFT)  { eixoGrade = -1.0f; if (coluna > 0) coluna--; return; }
    if (k == SDLK_RIGHT) { eixoGrade = -1.0f; if (coluna + 1 < teF06Cols(fileira)) coluna++; return; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      if (e->key.repeat) return;
      teF06Aplicar();
      return;
    }
    return;
  }
  if (!aberto) return;
  if (st_evento(e)) return;   // teclado da TV: valor inteiro por sistexto
  if (e->type == SDL_TEXTINPUT) {
    if (imeCredencial) return;
    char f[TECLADO_LONGO + 1];
    int remChars = maxCharsN > 0 ? maxCharsN - teContarChars(texto) : -1;
    int klen = (maxCharsN > 0 && remChars <= 0)
      ? 0 : filtrarUtf8(e->text.text, f, maxN - n, remChars, teLivre());
    if (klen > 0) n = (int)busca_inserir(texto, (size_t)n, (size_t)maxN + 1, &cursorApp, f);
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (!imeCredencial && k == SDLK_BACKSPACE && n > 0) {
    n = (int)busca_apagar_antes(texto, (size_t)n, &cursorApp);
    return;
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || e->key.keysym.scancode == NV_SCANCODE_BACK ||
      (!imeCredencial && (k == SDLK_BACKSPACE || k == SDLK_DELETE))) {
    if (fluxo00 && e->key.repeat) return;
    fechar(TECLADO_CANCELOU);
    return;
  }
  if (imeCredencial) return;
#ifdef NV_TOUCH_UI
  if (teTelefoneIme() && tePhoneEvento(e)) return;
#endif
  if (folhaTv && !e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE)) tefToque = 1;
  if (tePin()) { tePinEvento(k, e->key.repeat); return; }
  // A FILEIRA DE FRASES, acima das teclas: ↑ da primeira fileira entra, ↓ volta.
  if (folhaTv && nFrases) {
    if (fraseFoco >= 0) {
      if (k == SDLK_LEFT && fraseFoco > 0) fraseFoco--;
      else if (k == SDLK_RIGHT && fraseFoco + 1 < nFrases) fraseFoco++;
      else if (k == SDLK_DOWN) { fraseFoco = -1; fileira = coluna = 0; }
      else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) { fraseOk = fraseFoco; fechar(TECLADO_PRONTO); }
      return;
    }
    if (k == SDLK_UP && fileira == 0) { fraseFoco = 0; fileira = -1; coluna = -1; return; }
  }
  if (folhaTv && teFolhaEvento(k)) return;
  if (fileira < 0) {
    const char *rot[4];
    int col[4], nm = teModos(rot, col), i, ini, fim;
    if (!barraValida(coluna)) {
      if (fluxo00 && !temBarra()) { restaurarGrade(); return; }
      coluna = barraPadrao();
    }
    if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) { okBarra(); return; }
    if (coluna == TE_B_CAMPO) {
      // O CAMPO, em cima: BAIXO desce para o segmentado, DIREITA volta a grade.
      // Com o teclado do app, Esquerda/Direita antes andam o cursor do texto.
      if (teCursorApp() && (k == SDLK_LEFT || k == SDLK_RIGHT) &&
          (busca_cursor_mover(texto, &cursorApp, k == SDLK_LEFT ? -1 : 1) || k == SDLK_LEFT)) return;
      if (k == SDLK_DOWN && nm) coluna = col[0];
      else if (k == SDLK_RIGHT) sairBarra();
      return;
    }
    for (i = 0; i < nm && col[i] != coluna; i++) {}
    if (i >= nm) return;
    // A fileira do segmentado em que este segmento caiu (medida no desenho).
    for (ini = i; ini > 0 && segFila[ini - 1] == segFila[i]; ini--) {}
    for (fim = i; fim + 1 < nm && segFila[fim + 1] == segFila[i]; fim++) {}
    if (k == SDLK_LEFT) { if (i > ini) coluna = col[i - 1]; }
    else if (k == SDLK_RIGHT) { if (i < fim) coluna = col[i + 1]; else sairBarra(); }
    else if (k == SDLK_UP) {
      // Fileira de cima do segmentado, na mesma posicao; da primeira, o campo.
      if (ini > 0) {
        int pini = ini - 1, j;
        while (pini > 0 && segFila[pini - 1] == segFila[ini - 1]) pini--;
        j = pini + (i - ini);
        coluna = col[j < ini ? j : ini - 1];
      } else if (campoFocavel()) coluna = TE_B_CAMPO;
    } else if (k == SDLK_DOWN && fim + 1 < nm) {
      int pfim = fim + 1, j;
      while (pfim + 1 < nm && segFila[pfim + 1] == segFila[fim + 1]) pfim++;
      j = fim + 1 + (i - ini);
      coluna = col[j > pfim ? pfim : j];
    }
    return;
  }
  if (fluxo00 && (k == SDLK_UP || k == SDLK_DOWN)) {
    teSpecMoverVertical(k == SDLK_UP ? -1 : 1);
    return;
  }
  if (k == SDLK_UP) {
    // CIMA da primeira fileira nao faz nada: a coluna do campo fica a
    // ESQUERDA, nao acima.
    int nf = proxFileira(fileira, -1);
    if (nf < 0) return;
    if (!ehChar(fileira) && ehChar(nf)) coluna = colunaAntes;
    fileira = nf;
    if (coluna >= colunasDe(fileira)) coluna = colunasDe(fileira) - 1;
    return;
  }
  if (k == SDLK_DOWN) {
    int nf = proxFileira(fileira, 1);
    if (nf >= nFileiras) return;
    if (ehChar(fileira) && !ehChar(nf)) colunaAntes = coluna;
    if (ehChar(fileira) && ehCamadas(nf)) coluna = camDeColuna(coluna);
    fileira = nf;
    if (coluna >= colunasDe(fileira)) coluna = colunasDe(fileira) - 1;
    return;
  }
  // ESQUERDA na primeira coluna de QUALQUER fileira entra na coluna do campo.
  if (k == SDLK_LEFT)  { eixoGrade = -1.0f; if (coluna > 0) coluna--; else entrarBarra(-1); return; }
  if (k == SDLK_RIGHT) { eixoGrade = -1.0f; if (coluna + 1 < colunasDe(fileira)) coluna++; return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (e->key.repeat) return;   // manter OK apertado nao digita a mesma letra
    aplicar();
    return;
  }
}

static void teclado_atualizar_(float dt, Uint32 agora) {
  int f, c;
  (void)agora;
  if (modoF06 && (aberto || fechandoF06)) {
    float p;
    f06RelogioF += fmaxf(0.0f, dt) * 1000.0f;
    f06Relogio = (uint32_t)f06RelogioF;
    if (aberto && f06TravaAtiva && f06Relogio >= f06TravaAte) f06TravaAtiva = 0;
    p = valor06(f06Faixa, f06Relogio);
    anim = p;
    if (fechandoF06 && (f06Relogio >= f06Faixa.inicio + f06Faixa.ms || p <= 0.0001f)) {
      fechandoF06 = 0;
      anim = 0.0f;
      return;
    }
    for (f = 0; f < TE_F06_LINHAS; f++) {
      int cols = teF06Cols(f);
      for (c = 0; c < cols; c++) {
        float alvo = (aberto && f == fileira && c == coluna) ? 1.0f : 0.0f;
        focoAnim[f][c] = (ajustes_animacoes_reduzidas() || anim_politica_reduzida)
          ? alvo : anim_mola(focoAnim[f][c], alvo, dt, NV_MOLA_FOCO);
      }
    }
#ifdef NV_TOUCH_UI
    // O celular mostra a interface movel mesmo no modo F06: sem esta leitura o
    // valor digitado no editor nativo nunca chega ao campo (#1174 review).
    // definirDoSistema ja aplica o alfabeto e o teto de caracteres do campo.
    if (aberto && teTelefoneIme()) {
      char t[TECLADO_LONGO + 1];
      int valorRecebido = 0;
      st_ler_valor(ST_TECLADO, t, sizeof t, &valorRecebido);
      if (valorRecebido) definirDoSistema(t);
    }
#endif
    return;
  }
  if (aberto) {
    char t[TECLADO_LONGO + 1];
    // O IME que teclado_abrir_com deixou pendente ("Do Android") abre aqui,
    // um quadro depois: teclado_tipo ja teve a chance de trocar o tipo.
    if (pendIme) abrirImeAgora();
    int voz = st_estado() == ST_OUVINDO || st_estado() == ST_PERMISSAO || st_estado() == ST_VOZ_SISTEMA;
    int r;
    if (celb_pegar(CELB_TECLADO, t, sizeof t)) {
      // O texto do celular e o VALOR INTEIRO do campo, como o do teclado da
      // TV: passa pelo mesmo filtro de alfabeto. Nao confirma sozinho — a
      // pessoa ve o que chegou, e o foco vai para "pronto": um OK salva.
      st_fechar(ST_TECLADO);
      definirDoSistema(t);
      memset(t, 0, sizeof t);
      celRecebido = 1;
      fileira = nFileiras - 1; coluna = colunaPronto();
#ifdef NV_TOUCH_UI
      if (teTelefoneIme()) tePhoneFoco = TE_P_PRONTO;
#endif
    }
    if (imeCredencial) {
      int valorRecebido = 0;
      r = st_ler_credencial(ST_TECLADO, t, sizeof t, &valorRecebido);
      if (r == ST_FECHOU_IME) {
        if (valorRecebido) definirDoSistema(t);
        st_fechar(ST_TECLADO);
        imeCredencial = 0;
        fileira = nFileiras - 1;
        coluna = colunaPronto();
        eixoGrade = -1.0f;
      }
    } else if (teTelefoneIme()) {
      int valorRecebido = 0;
      r = st_ler_valor(ST_TECLADO, t, sizeof t, &valorRecebido);
      // X pode vir no mesmo lote do ultimo T, inclusive um valor vazio.
      // Fechar o editor nativo conserva esse valor e a modal do chamador.
      if (valorRecebido) definirDoSistema(t);
    } else r = st_ler(ST_TECLADO, t, sizeof t);
    if (imeCredencial && r == ST_CANCELOU) {
      if (st_ime_falhou()) {
        st_fechar(ST_TECLADO);
        imeCredencial = 0;
        imeIndisponivel = 1;
        restaurarGrade();
      } else fechar(TECLADO_CANCELOU);
    } else if (r == ST_PEDE_TECLADO) {
      if (fileira < 0) coluna = campoFocavel() ? TE_B_CAMPO : TE_B_IME;
      abrirImeAgora();
    }
    else if (r == ST_TEXTO || r == ST_FIM) {
      if (!teTelefoneIme()) definirDoSistema(t);
      // "Concluir" no teclado da TV e o "pronto" da modal; o fim da FALA nao —
      // a pessoa confere o que o reconhecedor entendeu antes de enviar.
      if (r == ST_FIM && !voz && (n > 0 || confirmarVazio || imeCredencial)) fechar(TECLADO_PRONTO);
    }
    // .tpk com "Teclado: Do sistema": Voltar no teclado da Samsung fecha a modal,
    // em vez de mostrar a grade do app (que nesse ajuste fica desligada).
    else if (r == ST_CANCELOU && !voz && st_teclado_so_sistema()) fechar(TECLADO_CANCELOU);
  }
  if (fechandoFluxo00) {
    float ms = ajustes_animacoes_reduzidas() ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_EXIT_MS;
    anim = fmaxf(0.0f, anim - fmaxf(0.0f, dt) * 1000.0f / ms);
    if (anim <= 0.0001f) { anim = 0; fechandoFluxo00 = 0; }
    return;
  }
  if (!aberto && !fechandoFluxo00 && resultado == TECLADO_PRONTO && emailCompacto()) return;
  { float alvo = (aberto && celb_embutido(CELB_TECLADO)) ? 1.0f : 0.0f;
    animQr = fusao_mola(animQr, alvo, dt, NV_MOLA_TELA); }
  for (c = 0; c < TE_B_N; c++)
    animBarra[c] = anim_mola(animBarra[c], (aberto && fileira < 0 && coluna == c) ? 1.0f : 0.0f,
                             dt, NV_MOLA_FOCO);
  if (!aberto && anim < 0.002f) { anim = 0.0f; return; }
  anim = fusao_mola(anim, aberto ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  for (f = 0; f < nFileiras; f++)
    for (c = 0; c < nCols; c++) {
      float alvo = (aberto && f == fileira && c == coluna) ? 1.0f : 0.0f;
      focoAnim[f][c] = ajustes_animacoes_reduzidas()
        ? alvo : anim_mola(focoAnim[f][c], alvo, dt, NV_MOLA_FOCO);
    }
}

// Material da ilha (o mesmo de ajustes_ux_desenho.inc): vidro a 86% com a
// luz do canto, solido #15161A; foco de tecla/chip = cheio no acento.
static void teNeutro(GfxRect r, float raioPx, float vid, float sr, float sg, float sb, float a) {
  if (ajustes_vidro()) gfx_cor(r, raioPx / r.h, 1, 1, 1, vid * a);
  else gfx_cor(r, raioPx / r.h, sr, sg, sb, a);
}
static void teAcento(GfxRect r, float raioPx, float k, float a) {
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  gfx_rect((GfxRect){ r.x - 12, r.y - 2, r.w + 24, r.h + 26 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ar, ag, ab, 0.35f * k * a);
  gfx_cor(r, raioPx / r.h, ar, ag, ab, k * a);
}
// Tecla em foco das pranchas B5: acento cheio com o halo dele
// em volta ($accent-glow com a cor do perfil).
static void teF06Foco(GfxRect r, float raioPx, float k, float a) {
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  if (!gfx_efeitos_minimos()) {
    unsigned luz = ((unsigned)(ar * 255.0f + .5f) << 24) | ((unsigned)(ag * 255.0f + .5f) << 16) |
                   ((unsigned)(ab * 255.0f + .5f) << 8) | (unsigned)((float)(NV_C_ACCENT_GLOW & 255u) * k * a + .5f);
    gfx_sombra_caixa(r, raioPx, 0.0f, 4.0f, 24.0f, luz);
  }
  gfx_cor(r, raioPx / r.h, ar, ag, ab, k * a);
}
// Rotulo em caixa alta: se o texto traduzido passa da coluna, o espacamento
// entre letras diminui, e se ainda passar o recorte para na borda da coluna.
static float teCaps(const char *s, float x, float y, float ew, float a) {
  char up[200];
  float trk = 2.1f, w;
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n(s));
  w = txt_tracking(TXT_MINI, up, 243, 242, 239, -1, 0, 0, trk);
  if (w > ew) { trk = 0.8f; w = txt_tracking(TXT_MINI, up, 243, 242, 239, -1, 0, 0, trk); }
  if (w > ew) {
    float r;
    gfx_recorte(x, y - 4, ew, 30);
    r = txt_tracking(TXT_MINI, up, 243, 242, 239, x, y, 0.45f * a, trk);
    gfx_sem_recorte();
    return r;
  }
  return txt_tracking(TXT_MINI, up, 243, 242, 239, x, y, 0.45f * a, trk);
}
static int teContarChars(const char *s) {
  int c = 0;
  const unsigned char *p = (const unsigned char *)s;
  while (p && *p) {
    int l = utf8Tam(p);
    if (l > 0) { c++; p += l; }
    else p++;
  }
  return c;
}

static void teDica(float *x, float y, const char *k, const char *l, float a) {
  TxtLinha tk = txt_linha(TXT_AJ_KBD, k, 243, 242, 239, 255), tl = txt_linha(TXT_ILHA_APOIO, l, 243, 242, 239, 255);
  float kw = tk.w + 18.0f < 34.0f ? 34.0f : tk.w + 18.0f;
  teNeutro((GfxRect){ *x, y, kw, 30 }, 15, 0.09f, 0.141f, 0.149f, 0.173f, a);
  txt_desenhar_alpha(tk, *x + (kw - tk.w) * 0.5f, y + (30 - tk.h) * 0.5f, 0.82f * a);
  txt_desenhar_alpha(tl, *x + kw + 9, y + (30 - tl.h) * 0.5f, 0.45f * a);
  *x += kw + 9 + tl.w + 20;
}

static const char *TE_FRASE_CEL = "Pelo celular, o texto chega aqui para você conferir antes de concluir.";
static float teDicaLarg(const char *k, const char *l) {
  TxtLinha tk = txt_linha(TXT_AJ_KBD, k, 243, 242, 239, 255), tl = txt_linha(TXT_ILHA_APOIO, l, 243, 242, 239, 255);
  float kw = tk.w + 18.0f < 34.0f ? 34.0f : tk.w + 18.0f;
  return kw + 9 + tl.w + 20;
}
// Fileiras que n dicas de largura w[] ocupam em ew (a ultima nao paga o vao).
static int teDicasFilas(const float *w, int n, float ew) {
  int i, filas = 1;
  float x = 0;
  for (i = 0; i < n; i++) {
    if (x > 0 && x + w[i] - 20.0f > ew) { filas++; x = 0; }
    x += w[i];
  }
  return filas;
}
static float teChipsLarg(TxtEstilo e, float pad, const char **rot, int a, int b) {
  float w = 10.0f;
  int i;
  for (i = a; i < b; i++) w += txt_linha(e, rot[i], 0, 0, 0, 255).w + 2 * pad + (i > a ? 4.0f : 0.0f);
  return w;
}
static void teMedir(void) {
#ifdef NV_TOUCH_UI
  teRefluir();
#endif
  const char *rot[4];
  int col[4], k = teModos(rot, col), i;
  float base = teEsqW0(), teto = teTetoW() - 2 * TE_ILHA_PX - TE_COL_GAP - gradeW();
  if (teRetrato()) teto = NV_TELA_W - 80.0f - 2 * TE_ILHA_PX;
  float ew, segNeed = k ? teChipsLarg(TXT_AJ_SEG, TE_SEG_PAD, rot, 0, k) : 0.0f;
  float wA[3], wB[3], dicaMax = 0, h;
  const char *lc[3] = { "Digitar pelo celular", "Falar", "Teclado da TV" };
  // Dicas: a fileira com o foco na barra (OK muda de rotulo: vale o maior) e a
  // das teclas.
  for (i = 0; i < 3; i++) { float w = teDicaLarg("OK", lc[i]); if (w > dicaMax) dicaMax = w; }
  wA[0] = dicaMax; wA[1] = teDicaLarg("→", "Teclado"); wA[2] = teDicaLarg("Voltar", "Cancelar");
  wB[0] = teDicaLarg("Setas", "Navegar"); wB[1] = teDicaLarg("OK", "Digitar"); wB[2] = wA[2];
  if (emCamadas) { float w = teDicaLarg("OK", "Maiúsculas"); if (w > wB[1]) wB[1] = w; }
  { float na = wA[0] + wA[1] + wA[2] - 20.0f, nb = wB[0] + wB[1] + wB[2] - 20.0f;
    float need = segNeed > na ? segNeed : na;
    if (nb > need) need = nb;
    ew = need > base ? need : base;
    if (ew > teto) ew = teto; }
  ewMed = ew;
  // O segmentado: folga, degrau de letra, depois fileiras.
  segEst = TXT_AJ_SEG; segPad = TE_SEG_PAD; segNFilas = 1;
  for (i = 0; i < 4; i++) segFila[i] = 0;
  if (k && segNeed > ew) {
    if (teChipsLarg(TXT_AJ_SEG, TE_SEG_PAD_MIN, rot, 0, k) <= ew) segPad = TE_SEG_PAD_MIN;
    else if (teChipsLarg(TXT_ILHA_SEG, TE_SEG_PAD_MIN, rot, 0, k) <= ew) { segEst = TXT_ILHA_SEG; segPad = TE_SEG_PAD_MIN; }
    else {
      int ini = 0;
      for (i = 1; i <= k; i++)
        if (i == k || teChipsLarg(TXT_AJ_SEG, TE_SEG_PAD, rot, ini, i + 1) > ew) {
          int j;
          for (j = ini; j < i; j++) segFila[j] = segNFilas - 1;
          if (i < k) { segNFilas++; ini = i; }
        }
    }
  }
  dicasFilas = teDicasFilas(wA, 3, ew);
  { int fb = teDicasFilas(wB, 3, ew); if (fb > dicasFilas) dicasFilas = fb; }
  // Altura da coluna, somada na ordem em que ela e desenhada.
  h = 0;
  if (kickerAtual[0]) h += 22.0f;
  h += 48.0f;
  if (dicaAtual[0]) h += 10.0f + txt_bloco(TXT_AJ_SUB, dicaAtual, 243, 242, 239, 0, 0, ew, 28.5f, 0.0f, 3);
  h += 30.0f;
  h += (!mascarar && maxN > 0 && (ew - (float)(maxN - 1) * TE_CGAP) / (float)maxN >= TE_CX_MIN) ? TE_CY : 76.0f;
  if (k) h += 22.0f + 55.0f + (float)(segNFilas - 1) * (55.0f + TE_FILA_GAP);
  { float base = 24.0f + 30.0f + (float)(dicasFilas - 1) * (30.0f + TE_FILA_GAP);
    if (k && celOk()) {
      // Embaixo do segmentado mora a frase do celular e, com o QR aberto, o
      // proprio QR: a coluna (e a modal) cresce para ele caber no tamanho de
      // sempre, ate o que a tela deixa — celb escolhe o arranjo que cabe.
      float frase = txt_bloco(TXT_ILHA_GENERO, TE_FRASE_CEL, 243, 242, 239, 0, 0, ew, 25.0f, 0.0f, 3);
      float teto = NV_TELA_H - 48.0f - 2 * TE_ILHA_PY - h - 16.0f - base;
      if (teRetrato()) teto -= teGradeH() + TE_COL_GAP;
      qrH = celb_embutido(CELB_TECLADO) ? celb_embutido_altura(CELB_TECLADO, ew, teto) : 0.0f;
      if (qrH > 0) qrHAnt = qrH;   // fechando, a altura encolhe a partir da ultima
      h += 16.0f + anim_mistura(frase, qrHAnt, anim_suave(animQr));
    }
    h += base; }
  esqHMed = h;
  medido = 1;
}
// Desenha n dicas (rotulo da tecla, texto) quebrando em fileiras de largura ew;
// a ultima fileira fica em `by`, as outras acima dela.
static void teDicas(const char **ks, const char **ls, int n, float x0, float by, float ew, float a) {
  float w[4], x;
  int i, filas, f = 0;
  for (i = 0; i < n; i++) w[i] = teDicaLarg(ks[i], ls[i]);
  filas = teDicasFilas(w, n, ew);
  x = x0;
  for (i = 0; i < n; i++) {
    if (x > x0 && x + w[i] - 20.0f > x0 + ew) { f++; x = x0; }
    { float xx = x;
      teDica(&xx, by - (float)(filas - 1 - f) * (30.0f + TE_FILA_GAP), ks[i], ls[i], a); }
    x += w[i];
  }
}

// O TEXTO NUM CAMPO DE UMA LINHA. A linha inteira numa textura so passa do
// limite da GPU (4096 px sao umas 200 letras, uma URL de lista comum) e sai um
// retangulo preto. Cabendo no campo ela e a de sempre; sem caber, so o trecho a
// vista vira textura, no lugar exato em que a linha inteira o poria.
static float teLarguraAte(const char *s, int b) {
  char ate[TECLADO_LONGO * 3 + SDL_TEXTEDITINGEVENT_TEXT_SIZE + 1];
  if (b >= (int)sizeof ate) b = (int)sizeof ate - 1;
  memcpy(ate, s, (size_t)b); ate[b] = 0;
  return (float)txt_largura_familia(TXT_AJ_INSP, ate, txt_fonte_interface());
}
static int teMeioChar(char c) { return ((unsigned char)c & 0xC0) == 0x80; }
// A ultima fronteira de caractere cujo texto anterior mede no maximo `x`.
static int teByteEm(const char *s, int len, float x) {
  int a = 0, b = len;
  while (a < b) {
    int m = (a + b + 1) / 2;
    while (m > a && teMeioChar(s[m])) m--;
    if (m == a) { m++; while (m < b && teMeioChar(s[m])) m++; }
    if (teLarguraAte(s, m) <= x) a = m;
    else { b = m - 1; while (b > a && teMeioChar(s[b])) b--; }
  }
  return a;
}
// `rol` e quanto da linha ja passou da borda esquerda; `w` a largura da linha;
// `h` > 0 centra nessa altura, 0 poe o topo em `y`.
static void teLinhaCampo(const char *s, float w, float x, float rol, float larg, float y, float h, float a) {
  char trecho[TECLADO_LONGO * 3 + SDL_TEXTEDITINGEVENT_TEXT_SIZE + 1];
  int len = (int)strlen(s), ini = 0, fim = len;
  float fimX = x + w;
  if (w > larg) {
    ini = teByteEm(s, len, rol);
    if (ini > 0) do ini--; while (ini > 0 && teMeioChar(s[ini]));   // a sobra do traco de quem saiu
    fim = teByteEm(s, len, rol + larg);
    if (fim < len) do fim++; while (fim < len && teMeioChar(s[fim]));   // o cortado pela borda direita
    if (fim - ini >= (int)sizeof trecho) return;
    if (ini) x += teLarguraAte(s, ini);
    memcpy(trecho, s + ini, (size_t)(fim - ini)); trecho[fim - ini] = 0;
    s = trecho;
  }
  TxtLinha t = txt_linha_bruta(TXT_AJ_INSP, s, 243, 242, 239, 255);
  if (ini && fim == len) x = fimX - t.w;   // com o fim a vista e ele que nao anda
  txt_desenhar_alpha(t, x - rol, h > 0 ? y + (h - t.h) * 0.5f : y, a);
}

#ifdef NV_TOUCH_UI
typedef struct { int id; const char *rotulo; GfxRect r; } TePhoneControle;
typedef struct {
  GfxRect painel, corpo, rodape, qr;
  TePhoneControle controles[16];
  int n, nativo;
  float x, w, total, maximo, kickerY, tituloY, dicaY, avisoY, fraseY;
  const char *aviso;
} TePhoneLayout;

static int tePhoneNativo(void) {
  return st_dono() == ST_TECLADO && st_estado() == ST_DIGITANDO;
}
static float tePhoneTexto(TxtEstilo estilo, const char *s, float w, float passo) {
  return s[0] ? txt_bloco(estilo, s, 243, 242, 239, 0, 0, w, passo, 0, 0) : 0;
}
static float tePhoneBotaoH(const char *s, float w) {
  return fmaxf(64, tePhoneTexto(TXT_ILHA_SEG, s, w - 32, 28) + 28);
}
static void tePhoneAdicionar(TePhoneLayout *l, int id, const char *s, GfxRect r) {
  l->controles[l->n++] = (TePhoneControle){ id, s, r };
}
static void tePhoneFileira(TePhoneLayout *l, float *y, const int *ids,
                           const char **rotulos, int quantidade) {
  for (int ini = 0; ini < quantidade; ini += 2) {
    int k = quantidade - ini > 1 ? 2 : 1;
    float w = (l->w - (k - 1) * 12) / k, h = 64;
    for (int i = 0; i < k; i++) h = fmaxf(h, tePhoneBotaoH(rotulos[ini + i], w));
    for (int i = 0; i < k; i++)
      tePhoneAdicionar(l, ids[ini + i], rotulos[ini + i],
                       (GfxRect){ l->x + i * (w + 12), *y, w, h });
    *y += h + 12;
  }
}
// O layout tambem e usado fora do desenho, com o fator CONFIGURADO: eventos,
// rolagem e alvos nunca medem uma tela diferente da camada que sera desenhada.
static TePhoneLayout tePhoneMedir(void) {
  float escalaAnt = gfx_escala_entrar();
  TePhoneLayout l = {0};
  float escala = gfx_escala_ui(), vw = NV_LAYOUT_REAL_W / escala,
        vh = NV_LAYOUT_REAL_H / escala;
  float pw = fminf(900, vw - 64), y = 0, fh = 0;
  l.nativo = tePhoneNativo();
  l.painel.w = pw; l.painel.x = (vw - pw) * .5f;
  l.x = l.painel.x + 24; l.w = pw - 48;
  {
    float bw = (l.w - 12) * .5f;
    fh = fmaxf(tePhoneBotaoH("Concluir", bw), tePhoneBotaoH("Cancelar", bw));
  }
  l.kickerY = y;
  if (kickerAtual[0]) y += tePhoneTexto(TXT_CAPTION, kickerAtual, l.w, 28) + 8;
  l.tituloY = y;
  y += tePhoneTexto(TXT_ILHA_TITULO, tituloAtual, l.w, 48);
  l.dicaY = y + 10;
  if (dicaAtual[0]) y = l.dicaY + tePhoneTexto(TXT_ILHA_CORPO, dicaAtual, l.w, 30);
  {
    y += 24;
    tePhoneAdicionar(&l, TE_P_CAMPO, "", (GfxRect){ l.x, y, l.w, 104 });
    y += 120;
    { int ids[2], k = 0; const char *s[2];
      if (vozOk()) { ids[k] = TE_P_FALAR; s[k++] = "Falar"; }
      if (celOk()) { ids[k] = TE_P_CEL; s[k++] = "Digitar pelo celular"; }
      tePhoneFileira(&l, &y, ids, s, k); }
    { int ids[3] = { TE_P_APAGAR, TE_P_LIMPAR, TE_P_MASCARA };
      const char *s[3] = { "apagar", "limpar", mascarar ? "mostrar" : "ocultar" };
      tePhoneFileira(&l, &y, ids, s, (ehSenha && !ehSegredo) ? 3 : 2); }
    if (nAtalhos) {
      int ids[4]; const char *s[4];
      for (int i = 0; i < nAtalhos; i++) { ids[i] = TE_P_ATALHO + i; s[i] = ATALHOS_EMAIL[i]; }
      tePhoneFileira(&l, &y, ids, s, nAtalhos);
    }
    l.fraseY = y;
    if (celOk()) {
      y += tePhoneTexto(TXT_ILHA_CORPO, TE_FRASE_CEL, l.w, 30) + 12;
      if (celb_embutido(CELB_TECLADO)) {
        float h = celb_embutido_altura(CELB_TECLADO, l.w, vh - 64 - 48 - 20 - fh);
        l.qr = (GfxRect){ l.x, y, l.w, h }; y += h + 12;
      }
    }
    l.aviso = st_dono() == ST_TECLADO ? st_aviso() : "";
    if (!l.aviso[0] && celRecebido) l.aviso = "Recebido do celular. Confira e aperte Concluir.";
    l.avisoY = y;
    y += tePhoneTexto(TXT_ILHA_CORPO, l.aviso, l.w, 30);
  }
  l.total = y;
  {
    float bw = (l.w - 12) * .5f;
    l.painel.h = fminf(vh - 64, y + 48 + 20 + fh);
    l.painel.y = (vh - l.painel.h) * .5f;
    l.rodape = (GfxRect){ l.x, l.painel.y + l.painel.h - 24 - fh, l.w, fh };
    tePhoneAdicionar(&l, TE_P_PRONTO, "Concluir", (GfxRect){ l.x, l.rodape.y, bw, fh });
    tePhoneAdicionar(&l, TE_P_CANCELAR, "Cancelar", (GfxRect){ l.x + bw + 12, l.rodape.y, bw, fh });
  }
  l.corpo = (GfxRect){ l.x, l.painel.y + 24, l.w, l.rodape.y - 20 - l.painel.y - 24 };
  l.maximo = fmaxf(0, l.total - l.corpo.h);
  tePhoneOffset = toquerol_clamp(tePhoneOffset, 0, l.maximo);
  gfx_escala_sair(escalaAnt);
  return l;
}
static int tePhoneValido(int id) {
  if (!aberto || !teTelefoneIme() || tePhoneNativo()) return 0;
  if (id == TE_P_FALAR) return vozOk();
  if (id == TE_P_CEL) return celOk();
  if (id == TE_P_MASCARA) return ehSenha && !ehSegredo;
  if (id >= TE_P_ATALHO) return id < TE_P_ATALHO + nAtalhos;
  return id == TE_P_CAMPO || id == TE_P_APAGAR || id == TE_P_LIMPAR ||
         id == TE_P_PRONTO || id == TE_P_CANCELAR;
}
static void tePhoneFocar(int id, int b) {
  (void)b;
  if (tePhoneValido(id)) tePhoneFoco = id;
}
static void tePhoneAcao(int id, int b) {
  (void)b;
  if (!tePhoneValido(id)) return;
  tePhoneFoco = id;
  if (id == TE_P_CANCELAR) { fechar(TECLADO_CANCELOU); return; }
  if (id == TE_P_CAMPO || id == TE_P_FALAR || id == TE_P_CEL) {
    int f = fileira, c = coluna;
    if (id == TE_P_CAMPO) { tePhoneOffset = 0; toquerol_limpar(&tePhoneRol); }
    coluna = id == TE_P_CEL ? TE_B_CEL : id == TE_P_FALAR ? TE_B_FALAR : TE_B_CAMPO;
    okBarra(); fileira = f; coluna = c;
    return;
  }
  { int f = fileira, c = coluna;
    fileira = nFileiras - 1;
    coluna = id == TE_P_APAGAR ? 0 : id == TE_P_LIMPAR ? 1 :
             id == TE_P_MASCARA ? 2 : colunaPronto();
    if (id >= TE_P_ATALHO) {
      for (int i = 0; i < nFileiras - 1; i++) if (ehAtalho(i)) { fileira = i; break; }
      coluna = id - TE_P_ATALHO;
    }
    aplicar(); fileira = f; coluna = c; }
}
static int tePhoneRolagem(const PonteiroRolagem *e) {
  if (!aberto || !teTelefoneIme() || tePhoneNativo()) return 0;
  return toquerol_evento(&tePhoneRol, e);
}
static int tePhoneEvento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  // Nem uma seta nem um OK podem voltar para a grade invisivel. O teclado
  // Android tem seu proprio Concluir enquanto esta digitando.
  if (tePhoneNativo()) return 1;
  TePhoneLayout l = tePhoneMedir();
  int pos = 0;
  while (pos < l.n && l.controles[pos].id != tePhoneFoco) pos++;
  if (pos == l.n) pos = 0;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    if (!e->key.repeat) tePhoneAcao(l.controles[pos].id, 0);
  } else if (k == SDLK_UP || k == SDLK_LEFT || k == SDLK_DOWN || k == SDLK_RIGHT ||
             k == SDLK_HOME || k == SDLK_END || k == SDLK_PAGEUP || k == SDLK_PAGEDOWN) {
    if (k == SDLK_HOME) pos = 0;
    else if (k == SDLK_END) pos = l.n - 1;
    else pos += (k == SDLK_UP || k == SDLK_LEFT || k == SDLK_PAGEUP) ? -1 : 1;
    if (pos < 0) pos = 0;
    if (pos >= l.n) pos = l.n - 1;
    tePhoneFoco = l.controles[pos].id;
    toquerol_limpar(&tePhoneRol);
    if (tePhoneFoco != TE_P_PRONTO && tePhoneFoco != TE_P_CANCELAR) {
      GfxRect r = l.controles[pos].r;
      if (r.y < tePhoneOffset) tePhoneOffset = r.y;
      else if (r.y + r.h > tePhoneOffset + l.corpo.h) tePhoneOffset = r.y + r.h - l.corpo.h;
      tePhoneOffset = toquerol_clamp(tePhoneOffset, 0, l.maximo);
    }
  }
  return 1;
}
static void tePhoneRecorte(GfxRect r) { gfx_recorte(r.x, r.y, r.w, r.h); }
static void tePhoneCampo(GfxRect r, GfxRect corpo, float a, Uint32 agora) {
  char pontos[TECLADO_LONGO * 3 + 1], q[48];
  int nChars = teContarChars(texto);
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  teNeutro(r, 20, .08f, .13f, .14f, .16f, a);
  if (tePhoneFoco == TE_P_CAMPO) teNeutro(r, 20, .15f, .22f, .23f, .26f, a);
  if (mascarar) {
    for (int i = 0; i < nChars; i++) memcpy(pontos + i * 3, "\xE2\x80\xA2", 3);
    pontos[nChars * 3] = 0;
  }
  const char *vis = mascarar ? pontos : texto;
  float w = teLarguraAte(vis, (int)strlen(vis));
  float largura = r.w - 40, desloc = fmaxf(0, w - largura + 6);
  float y0 = fmaxf(r.y + 12, corpo.y), y1 = fminf(r.y + 62, corpo.y + corpo.h);
  if (y1 > y0) {
    gfx_recorte(r.x + 20, y0, largura, y1 - y0);
    teLinhaCampo(vis, w, r.x + 20, desloc, largura, r.y + 14, 0, a);
    float op = ajustes_animacoes_reduzidas() ? .95f : (agora / 500 % 2 ? .35f : .95f);
    gfx_cor((GfxRect){ r.x + 20 + w - desloc + 3, r.y + 16, 2, 32 }, .5f, ar, ag, ab, op * a);
  }
  tePhoneRecorte(corpo);
  if (teclado_contador_visivel()) {
    snprintf(q, sizeof q, nChars == 1 ? i18n("%d caractere") : i18n("%d caracteres"), nChars);
    TxtLinha contagem = txt_linha_corta(TXT_ILHA_APOIO, q, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, r.w - 40);
    txt_desenhar_alpha(contagem, r.x + 20, r.y + 68, .5f * a);
  }
}
static void tePhoneBotao(TePhoneControle c, float a) {
  int foco = tePhoneFoco == c.id;
  unsigned tinta = foco ? ajustes_tinta_preenchimento(18, 255) : GFX_CINZA_RGB(243);
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  if (foco) gfx_cor(c.r, 20 / c.r.h, ar, ag, ab, a);
  else teNeutro(c.r, 20, c.id == TE_P_CEL && celb_embutido(CELB_TECLADO) ? .16f : .08f,
                .14f, .15f, .17f, a);
  float h = tePhoneTexto(TXT_ILHA_SEG, c.rotulo, c.r.w - 32, 28);
  txt_bloco(TXT_ILHA_SEG, c.rotulo, GFX_RGB_BYTES(tinta), c.r.x + 16,
            c.r.y + (c.r.h - h) * .5f, c.r.w - 32, 28,
            (c.id == TE_P_PRONTO && !n && !confirmarVazio ? .4f : .95f) * a, 0);
}
static void tePhoneDesenhar(Uint32 agora) {
  if (anim < .005f && !aberto) return;
  float a = anim_suave(anim), base;
  if (ponteiro_ativo()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, NULL, 0, 0);
  }
  if (anim < .01f) return;
  gfx_cor((GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, 0, 0, 0, 0, .84f * a);
  // O editor e o IME do Android ocupam areas em dp, distintas em cada
  // aparelho. Nenhum campo, contexto ou botao C compete com essa sobreposicao.
  // X devolve a carta completa e conserva o valor, sem resultado do chamador.
  if (tePhoneNativo()) return;
  TePhoneLayout l = tePhoneMedir();
  if (ajustes_vidro()) {
    gfx_vidro_material(l.painel, 28 / l.painel.h, GFX_VIDRO_DENS_MODAL, a);
    gfx_luz_canto(l.painel, 28 / l.painel.h, l.painel.w * .22f, -l.painel.h * .4f,
                  l.painel.h * .62f, 1, 1, 1, .1f * a);
  } else gfx_cor(l.painel, 28 / l.painel.h, .082f, .086f, .102f, a);
  if (aberto && ponteiro_ativo()) {
    toquerol_vincular(&tePhoneRol, l.corpo, gfx_escala_ui(), 0, l.maximo, 1, &tePhoneOffset);
    ponteiro_rolagem(tePhoneRolagem);
  }
  tePhoneRecorte(l.corpo);
  base = l.corpo.y - tePhoneOffset;
  if (kickerAtual[0]) txt_bloco(TXT_CAPTION, kickerAtual, 243, 242, 239, l.x, base + l.kickerY, l.w, 28, .5f * a, 0);
  txt_bloco(TXT_ILHA_TITULO, tituloAtual, 243, 242, 239, l.x, base + l.tituloY, l.w, 48, a, 0);
  if (dicaAtual[0]) txt_bloco(TXT_ILHA_CORPO, dicaAtual, 243, 242, 239, l.x, base + l.dicaY, l.w, 30, .65f * a, 0);
  if (!l.nativo) {
    for (int i = 0; i < l.n; i++) {
      TePhoneControle c = l.controles[i];
      if (c.id == TE_P_PRONTO || c.id == TE_P_CANCELAR) continue;
      c.r.y += base;
      if (aberto && ponteiro_ativo())
        ponteiro_alvo_faixa(c.r.x, c.r.y, c.r.w, c.r.h, l.corpo.y, l.corpo.y + l.corpo.h,
                            tePhoneFocar, tePhoneAcao, c.id, 0);
      if (c.id == TE_P_CAMPO) tePhoneCampo(c.r, l.corpo, a, agora);
      else tePhoneBotao(c, a);
    }
    if (celOk()) txt_bloco(TXT_ILHA_CORPO, TE_FRASE_CEL, 243, 242, 239, l.x, base + l.fraseY, l.w, 30, .5f * a, 0);
    if (l.qr.h > 0) {
      l.qr.y += base;
      // O helper do QR publica seu proprio alvo de regerar. So o desenhamos
      // inteiramente dentro do corpo, para desenho e alvo terem o mesmo corte.
      if (l.qr.y >= l.corpo.y && l.qr.y + l.qr.h <= l.corpo.y + l.corpo.h)
        celb_desenhar_em(CELB_TECLADO, l.qr, a);
    }
    if (l.aviso[0]) txt_bloco(TXT_ILHA_CORPO, l.aviso, 240, 196, 140, l.x, base + l.avisoY, l.w, 30, .7f * a, 0);
  }
  gfx_sem_recorte();
  for (int i = 0; i < l.n; i++) {
    TePhoneControle c = l.controles[i];
    if (c.id != TE_P_PRONTO && c.id != TE_P_CANCELAR) continue;
    tePhoneBotao(c, a);
    if (aberto && ponteiro_ativo()) ponteiro_alvo(c.r.x, c.r.y, c.r.w, c.r.h, tePhoneFocar, tePhoneAcao, c.id, 0);
  }
}
#endif

void teclado_evento(const SDL_Event *e) {
  if (teNativo()) return;
  if (e->type == SDL_KEYDOWN) celFocoPend = 0;
  if (aberto && folhaCel && folhaCel->evento(e)) return;
  TXT_INI(); teclado_evento_(e); TXT_FIM();
}
void teclado_atualizar(float dt, Uint32 agora) {
  if (teNativo()) return;
  if (folhaCel) folhaCel->atualizar(dt);
  if (!folhaTv && tfVisivel(&teCelFolha)) tfAtualizar(&teCelFolha, dt);
  if (celFocoPend) {   // o tipo do campo (senha, e-mail) chega logo depois da abertura
    celFocoPend = 0;
    if (aberto && !tePin() && !n && fileira == 0 && !coluna && folhaCel && celOk() && folhaCel->pode()) {
      if (folhaTv) { fileira = -1; coluna = TE_B_CEL; }
      if (folhaCel->conectado && folhaCel->conectado() && ajustes_busca_celular() != 2) {
        if (folhaCel->abrir(kickerAtual[0] ? i18n(kickerAtual) : "", i18n(tituloAtual), ehSenha || mascarar)) {
          celb_fechar_dono(CELB_TECLADO); st_fechar(ST_TECLADO);
        }
      }
    }
  }
  TXT_INI(); teclado_atualizar_(dt, agora); TXT_FIM();
}

static void teDesenhar(Uint32 agora);
static void teSpecDesenhar(void);
static void teF06Desenhar(Uint32 agora);
#ifdef NV_DESKTOP_UI
static int deGradeDesenhos;   // tests: the TV grid never draws on desktop
static float deBotao(const char *rotulo, float xDir, float y, int id, int ativo, float a) {
  TxtLinha t = txt_linha(TXT_ILHA_SEG, rotulo, 243, 242, 239, 255);
  float w = t.w + 48.0f, h = 56.0f, x = xDir - w, ar, ag, ab;
  int destaque = id == TE_D_PRONTO;
  ajustes_acento(&ar, &ag, &ab);
  if (destaque) gfx_cor((GfxRect){ x, y, w, h }, 0.5f, ar, ag, ab, (ativo ? 1.0f : 0.4f) * a);
  else teNeutro((GfxRect){ x, y, w, h }, h * 0.5f, 0.10f, 0.17f, 0.18f, 0.20f, a);
  if (deFoco == id) gfx_anel_fora((GfxRect){ x, y, w, h }, 0.5f, 2.0f, 3.0f, ar, ag, ab, 0.8f * a);
  if (destaque) {
    unsigned tinta = ajustes_tinta_preenchimento(18, 255);
    t = txt_linha(TXT_ILHA_SEG, rotulo, GFX_RGB_BYTES(tinta), 255);
  }
  txt_desenhar_alpha(t, x + 24.0f, y + (h - t.h) * 0.5f, (ativo ? 1.0f : 0.5f) * a);
  if (aberto && ponteiro_ativo()) ponteiro_alvo(x, y, w, h, NULL, deAcionar, id, 0);
  return x;
}
static void deDesenhar(Uint32 agora) {
  float a = anim_suave(anim), pw, px, py, ph, x, y, ew, dy, ar, ag, ab;
  char vis[TECLADO_LONGO * 3 + SDL_TEXTEDITINGEVENT_TEXT_SIZE + 1];
  int i, k = 0, cv = 0, av = 0, pv;
  if (anim < 0.01f) return;
  deLimitar();
  ajustes_acento(&ar, &ag, &ab);
  if (aberto && ponteiro_ativo()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  }
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, 0.55f * anim);
  pw = fminf(820.0f, NV_TELA_W - 80.0f); ew = pw - 96.0f;
  ph = 48.0f + (kickerAtual[0] ? 26.0f : 0.0f) + 50.0f +
       (dicaAtual[0] ? 10.0f + txt_bloco(TXT_AJ_SUB, dicaAtual, 0, 0, 0, 0, 0, ew, 28.5f, 0, 3) : 0.0f) +
       28.0f + 72.0f + 36.0f + 56.0f + 40.0f;
  dy = anim_politica_reduzida ? 0.0f : (1.0f - a) * 24.0f;
  px = (NV_TELA_W - pw) * 0.5f; py = (NV_TELA_H - ph) * 0.5f + dy;
  { GfxRect p = { px, py, pw, ph };
    float raio = 28.0f / p.h;
    gfx_rect((GfxRect){ p.x - 20, p.y - 6, p.w + 40, p.h + 46 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.40f * a);
    if (ajustes_vidro()) {
      gfx_vidro_material(p, raio, GFX_VIDRO_DENS_MODAL, a);
      gfx_luz_canto(p, raio, p.w * 0.22f, -p.h * 0.40f, p.h * 0.62f, 1, 1, 1, 0.10f * a);
    } else gfx_cor(p, raio, 0.082f, 0.086f, 0.102f, a);
    if (aberto && ponteiro_ativo()) ponteiro_alvo(p.x, p.y, p.w, p.h, NULL, NULL, 0, 0); }
  x = px + 48.0f; y = py + 48.0f;
  if (kickerAtual[0]) { teCaps(kickerAtual, x, y + 2, ew, a); y += 26.0f; }
  { TxtLinha t = txt_linha_corta(TXT_ILHA_TITULO, tituloAtual, 243, 242, 239, 255, ew);
    txt_desenhar_alpha(t, x, y, a); y += 50.0f; }
  if (dicaAtual[0]) { y += 10.0f; y += txt_bloco(TXT_AJ_SUB, dicaAtual, 243, 242, 239, x, y, ew, 28.5f, 0.58f * a, 3); }
  y += 28.0f;
  // The visible string: masked dots or the text, with the IME composition at
  // the caret. cv/av/pv are byte offsets of caret, anchor and composition end.
  for (i = 0; i < n && k < (int)sizeof vis - 4; ) {
    int j = dePasso(i, 1);
    if (i == deCaret) { cv = k; }
    if (i == deAncora) { av = k; }
    if (i == deCaret && deComp[0]) { int l = (int)strlen(deComp); memcpy(vis + k, deComp, (size_t)l); k += l; }
    if (mascarar) { memcpy(vis + k, "\xE2\x80\xA2", 3); k += 3; }
    else { memcpy(vis + k, texto + i, (size_t)(j - i)); k += j - i; }
    i = j;
  }
  if (deCaret >= n) { cv = k; if (deComp[0]) { int l = (int)strlen(deComp); memcpy(vis + k, deComp, (size_t)l); k += l; } }
  if (deAncora >= n) av = deCaret >= n ? cv : k;
  vis[k] = 0;
  pv = cv + (int)strlen(deComp);
  { GfxRect campo = { x, y, ew, 72.0f };
    float tx = campo.x + 22.0f, larg = campo.w - 44.0f, xc, xa, xp;
    char pre[sizeof vis];
    teNeutro(campo, 14, 0.07f, 0.125f, 0.129f, 0.153f, a);
    if (deFoco == TE_D_CAMPO)
      gfx_anel_fora(campo, 14.0f / campo.h, 1.0f, 3.0f, ar, ag, ab, 0.7f * a);
    memcpy(pre, vis, (size_t)cv); pre[cv] = 0; xc = (float)txt_largura(TXT_AJ_INSP, pre);
    memcpy(pre, vis, (size_t)av); pre[av] = 0; xa = (float)txt_largura(TXT_AJ_INSP, pre);
    memcpy(pre, vis, (size_t)pv); pre[pv] = 0; xp = (float)txt_largura(TXT_AJ_INSP, pre);
    if (xp - deRolagem > larg - 4.0f) deRolagem = xp - larg + 4.0f;
    if (xc - deRolagem < 0.0f) deRolagem = xc;
    if (deRolagem < 0.0f) deRolagem = 0.0f;
    deTextoX = tx - deRolagem;
    if (aberto && ponteiro_ativo()) ponteiro_alvo(campo.x, campo.y, campo.w, campo.h, NULL, deClique, 0, 0);
    gfx_recorte(tx - 2.0f, campo.y, larg + 4.0f, campo.h);
    if (xa != xc && !deComp[0]) {
      float s0 = fminf(xa, xc), s1 = fmaxf(xa, xc);
      gfx_cor((GfxRect){ deTextoX + s0, campo.y + 16, s1 - s0, campo.h - 32 }, 0.1f, ar, ag, ab, 0.38f * a);
    }
    if (k) {
      teLinhaCampo(vis, teLarguraAte(vis, k), tx, deRolagem, larg + 4.0f, campo.y, campo.h, a);
    } else {
      TxtLinha t = txt_linha_corta(TXT_AJ_INSP, tituloAtual, 243, 242, 239, 255, larg);
      txt_desenhar_alpha(t, tx, campo.y + (campo.h - t.h) * 0.5f, 0.32f * a);
    }
    if (deComp[0]) gfx_cor((GfxRect){ deTextoX + xc, campo.y + campo.h - 18, xp - xc, 2 }, 0, 243 / 255.0f, 242 / 255.0f, 239 / 255.0f, 0.7f * a);
    if (deFoco == TE_D_CAMPO) {
      float op = ajustes_animacoes_reduzidas() ? 0.95f : (agora / 530 % 2 ? 0.0f : 0.95f);
      gfx_cor((GfxRect){ deTextoX + xp, campo.y + 18, 2, campo.h - 36 }, 0, ar, ag, ab, op * a);
    }
    gfx_sem_recorte();
    y += campo.h + 36.0f; }
  { float xd = px + pw - 48.0f;
    xd = deBotao("Concluir", xd, y, TE_D_PRONTO, n > 0 || abriuComValor || confirmarVazio, a) - 14.0f;
    deBotao("Cancelar", xd, y, TE_D_CANCELAR, 1, a);
    if (ehSenha && !ehSegredo) {
      TxtLinha t = txt_linha(TXT_ILHA_SEG, mascarar ? "mostrar" : "ocultar", 243, 242, 239, 255);
      deBotao(mascarar ? "mostrar" : "ocultar", x + t.w + 48.0f, y, TE_D_MASCARA, 1, a);
    } }
}
#endif
// TV follows text scale; the virtual viewport keeps the modal centered.
void teclado_desenhar(Uint32 agora) {
  if (folhaTv) return;   // quem abriu desenha a folha
  if (teNativo()) return;
#ifdef NV_DESKTOP_UI
  { TXT_INI(); deDesenhar(agora); TXT_FIM(); }
  return;
#endif
#ifdef NV_TOUCH_UI
  if (teTelefoneIme()) {
    ESCALA_INI();
    tePhoneDesenhar(agora);
    ESCALA_FIM();
    return;
  }
#endif
  TXT_INI();
  if (modoF06) {
    teF06Desenhar(agora);
  } else if (fluxo00) {
    int acentoAnterior = ajustes_acento_entrada(1);
    teSpecDesenhar();
    ajustes_acento_entrada(acentoAnterior);
  } else if (aberto && layout_tv_ativo() && folhaCel && folhaCel->montar(&teCelFolha, 9601)) {
    teCelFolha.escala = ajustes_tamanho_ajustes();
    gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, 0.56f);
    tfDesenhar(&teCelFolha);
  } else {
    if (tfVisivel(&teCelFolha)) tfSumir(&teCelFolha);
    teDesenhar(agora);
  }
  TXT_FIM();
}

// O teclado do F06 segue na Display; o do Fluxo 00 usa a Inter de texto.
#define TE_SPEC_TXT(papel) (modoF06 ? txt_papel(NV_TXT_##papel##_SIZE, NV_TXT_##papel##_WEIGHT) : F00_TXT(papel))
enum { TE_SPEC_CAMPO_H = 76, TE_SPEC_PERFIL_CAMPO_H = 72, TE_SPEC_PERFIL_CEL_W = 292, TE_SPEC_PERFIL_MODO_H = 55, TE_SPEC_PERFIL_ICONE = 22, TE_SPEC_F00_ICONE = 20, TE_SPEC_PERFIL_APAGAR = 24, TE_SPEC_MODO_H = 56, TE_SPEC_CARET_H = 36,
       TE_SPEC_ICONE = 18, TE_SPEC_HINT_H = 21, TE_SPEC_PONTO = 7 };
static const float teSpecPassoPonto = 11.7f;

static void teSpecCor(GfxRect r, float raio, unsigned cor, float alpha) {
  gfx_cor(r, raio / r.h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * alpha);
}

// Tinta que anda entre dois tons do contrato pela mesma entrada do foco.
typedef struct { float r, g, b, a; } TeTom;
static TeTom teTom(unsigned de, unsigned ate, float k) {
  return (TeTom){ anim_mistura(GFX_TOK_R(de), GFX_TOK_R(ate), k), anim_mistura(GFX_TOK_G(de), GFX_TOK_G(ate), k),
                  anim_mistura(GFX_TOK_B(de), GFX_TOK_B(ate), k), anim_mistura(GFX_TOK_A(de), GFX_TOK_A(ate), k) };
}
static void teSpecAro(GfxRect r, float raio, float espessura, unsigned cor, float alpha) {
  gfx_anel(r, raio / r.h, espessura, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * alpha);
}

static void teSpecCampo(GfxRect campo, float a, float ar, float ag, float ab) {
  float kf = foco_vivo(animBarra, TE_B_CAMPO, fileira < 0 && coluna == TE_B_CAMPO && campoFocavel());
  float raio = perfilNome ? NV_R_TILE : NV_R_CONTAINER;
  char quantidade[64];
  int caracteres = 0;
  for (int i = 0; i < n; i++)
    if (((unsigned char)texto[i] & 0xC0) != 0x80) caracteres++;
  int mostrarConta = teclado_contador_visivel();
  TxtEstilo corpo = TE_SPEC_TXT(BODY_L);
  TxtLinha conta = {0};
  if (mostrarConta) {
    snprintf(quantidade, sizeof quantidade, i18n(caracteres == 1 ? "%d caractere" : "%d caracteres"), caracteres);
    conta = txt_linha_bruta(TE_SPEC_TXT(CAPTION), quantidade, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  }
  TxtLinha valorLinha = {0};
  if (!mascarar && n) valorLinha = txt_linha_bruta(corpo, texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float x = campo.x + NV_SP_BLOCKS, direita = campo.x + campo.w - NV_SP_BLOCKS - conta.w;
  float livre = mostrarConta ? (direita - NV_SP_ITEMS - x) : (direita - x);
  float cursor = valorLinha.w;
  int antes = cursorApp >= 0 && cursorApp < caracteres ? cursorApp : caracteres;
  if (mascarar) {
    if (antes) cursor = antes * teSpecPassoPonto + NV_BORDER_FLOW00_HAIRLINE;
  } else if (antes < caracteres) {
    size_t pos = busca_byte_cursor(texto, antes);
    char prefixo[sizeof texto];
    memcpy(prefixo, texto, pos);
    prefixo[pos] = 0;
    cursor = txt_linha_bruta(corpo, prefixo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255).w;
  }
  float desloc = fmaxf(0.0f, cursor - livre + NV_SP_IN_BADGE + NV_FOCUS_RING_W);
  { int papel = fluxo00_padrao(ar, ag, ab);
    unsigned repouso = !perfilNome ? NV_C_GLASS_KEY : ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
    TeTom fundo = teTom(repouso, NV_C_GLASS_SEG_ON, papel ? 0.0f : kf);
    if (papel && kf > 0.0f) fluxo00_campo(campo, raio, a * kf);
    if (papel) fundo.a *= 1.0f - kf;
    gfx_cor(campo, raio / campo.h, fundo.r, fundo.g, fundo.b, fundo.a * a);
    teSpecAro(campo, raio, NV_BORDER_FLOW00_HAIRLINE, NV_C_GLASS_DIVIDER, papel ? a * (1.0f - kf) : a);
    if (!papel && kf > 0.0f) gfx_anel(campo, raio / campo.h, NV_FOCUS_RING_W, ar, ag, ab, a * kf);
  }
  if (aberto && ponteiro_ativo() && campoFocavel())
    ponteiro_alvo(campo.x, campo.y, campo.w, campo.h, focarBarra, NULL, TE_B_CAMPO, 0);
  if (mostrarConta)
    txt_desenhar_alpha(conta, direita, campo.y + (campo.h - conta.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_66) * a);
  gfx_recorte(x, campo.y, livre, campo.h);
  if (mascarar) {
    float yPonto = roundf(campo.y + (campo.h - TE_SPEC_PONTO) * 0.5f);
    for (int i = 0; i < caracteres; i++) {
      float xPonto = floorf(x - desloc + NV_FOCUS_RING_W + i * teSpecPassoPonto);
      if (xPonto + TE_SPEC_PONTO > x && xPonto < x + livre)
        teSpecCor((GfxRect){ xPonto, yPonto, TE_SPEC_PONTO, TE_SPEC_PONTO },
                  TE_SPEC_PONTO * 0.5f, NV_C_GLASS_FG, a);
    }
  } else if (n) txt_desenhar_alpha(valorLinha, x - desloc, campo.y + (campo.h - valorLinha.h) * 0.5f, a);
  float caretH = perfilNome ? NV_SP_FLOW00_TRACKER : TE_SPEC_CARET_H;
  GfxRect caret = { floorf(x + cursor - desloc + (!n ? 0 : perfilNome ? NV_BORDER_FLOW00_FIELD : NV_SP_IN_BADGE)),
                    floorf(campo.y + (campo.h - caretH) * 0.5f),
                    perfilNome ? NV_BORDER_FLOW00_FIELD : NV_FOCUS_RING_W, caretH };
  if (perfilNome) teSpecCor(caret, NV_R_FLOW00_MICRO, NV_C_GLASS_FG, a);
  else gfx_cor(caret, NV_BORDER_FLOW00_HAIRLINE / caretH, ar, ag, ab, a);
  gfx_sem_recorte();
}

static float teSpecModos(float x, float y, float largura, float a, float ar, float ag, float ab) {
  static const char *const icones[TE_B_N] = {
    [TE_B_IME] = "aj_keyboard", [TE_B_FALAR] = "aj_mic", [TE_B_CEL] = "aj_smartphone"
  };
  const char *rotulo[4];
  int alvos[4], quantidade = teModos(rotulo, alvos);
  float medidas[4], total = 0.0f, pad = NV_SP_FLOW00_COMPACT;
  float altura = perfilNome ? TE_SPEC_PERFIL_MODO_H : TE_SPEC_MODO_H, ladoIc = perfilNome ? TE_SPEC_PERFIL_ICONE : modoF06 ? TE_SPEC_ICONE : TE_SPEC_F00_ICONE;
  float vaoIc = perfilNome ? NV_SP_BUTTONS : NV_SP_IN_BADGE;
  if (perfilNome) pad = NV_SP_BLOCKS;
  TxtEstilo estilos[4];
  for (int i = 0; i < quantidade; i++) {
    int celularPerfil = perfilNome && alvos[i] == TE_B_CEL;
    estilos[i] = celularPerfil ? TE_SPEC_TXT(BODY_L) : TE_SPEC_TXT(CAPTION_STRONG);
    medidas[i] = txt_largura(estilos[i], i18n(rotulo[i])) + ladoIc + vaoIc;
    if (celularPerfil)
      medidas[i] = fmaxf(medidas[i], TE_SPEC_PERFIL_CEL_W - 2 * pad);
    total += medidas[i] + 2.0f * pad;
  }
  if (total > largura) pad = NV_SP_BUTTONS;
  // Tres modos numa fila so: a pilula tem a largura do conteudo e pode entrar no
  // vao ate a grade, como na prancha do nome; os respiros so encolhem se precisar.
  if (quantidade == 3 && !perfilNome) {
    float soma = medidas[0] + medidas[1] + medidas[2];
    if (soma + 2 * quantidade * NV_SP_BUTTONS <= largura + NV_SP_BUTTONS) {
      largura += NV_SP_BUTTONS;
      pad = fminf(NV_SP_FLOW00_COMPACT, (largura - soma) / (2 * quantidade));
    }
  }
  segNFilas = 0;
  for (int inicio = 0; inicio < quantidade; ) {
    int fim = inicio;
    float trecho = 0.0f;
    while (fim < quantidade && (fim == inicio || trecho + medidas[fim] + 2 * pad <= largura))
      trecho += medidas[fim++] + 2 * pad;
    trecho = fminf(trecho, largura);
    teSpecCor((GfxRect){ x, y, trecho, altura }, altura * 0.5f,
              perfilNome ? (ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP) : NV_C_GLASS_SEG, a);
    float sx = x;
    for (int i = inicio; i < fim; i++) {
      int alvo = alvos[i];
      float kf = foco_vivo(animBarra, alvo, fileira < 0 && coluna == alvo);
      int ativo = alvo == TE_B_CEL && (celRecebido || celb_embutido(CELB_TECLADO));
      float w = fminf(medidas[i] + 2.0f * pad, largura);
      GfxRect chip = { sx, y, w, altura };
      segFila[i] = segNFilas;
      if (aberto && ponteiro_ativo()) ponteiro_alvo(chip.x, chip.y, chip.w, chip.h, focarBarra, NULL, alvo, 0);
      if (ativo || kf > 0.0f) teSpecCor(chip, chip.h * 0.5f, NV_C_GLASS_SEG_ON, ativo ? a : a * kf);
      if (kf > 0.0f) gfx_anel(chip, 0.5f, NV_FOCUS_RING_W, ar, ag, ab, a * kf);
      TeTom tinta = teTom(perfilNome && alvo == TE_B_CEL ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_66, NV_C_GLASS_FG, kf);
      float alfaTexto = tinta.a * a;
      const char *ic = alvo == TE_B_MASCARA ? (mascarar ? "aj_eye" : "aj_eye-off") : icones[alvo];
      if (ic) gfx_icone((GfxRect){ sx + pad, y + (chip.h - ladoIc) * 0.5f, ladoIc, ladoIc },
                        ic, tinta.r, tinta.g, tinta.b, alfaTexto);
      TxtLinha t = txt_linha_corta(estilos[i], rotulo[i], 255, 255, 255, 255,
                                   w - 2 * pad - ladoIc - vaoIc);
      txt_desenhar_tom(t, sx + pad + ladoIc + vaoIc, y + (chip.h - t.h) * 0.5f, tinta.r, tinta.g, tinta.b, alfaTexto);
      sx += w;
    }
    segNFilas++;
    y += altura + NV_SP_IN_BADGE;
    inicio = fim;
  }
  return y;
}

static float teSpecRodape(float x, float base, float largura, float a) {
  const char *const teclas[] = { "Setas", "OK", "Voltar" };
  const char *const acoes[] = { "Navegar", "Digitar", "Cancelar" };
  TxtLinha chaves[3], descricoes[3];
  float chW[3], pos[3], usado = 0.0f, passo = TE_SPEC_HINT_H + NV_SP_IN_BADGE;
  int linha[3], ultima = 0;
  for (int i = 0; i < 3; i++) {
    chaves[i] = txt_linha(TE_SPEC_TXT(MIN), teclas[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    chW[i] = chaves[i].w + 2 * NV_SP_IN_BADGE;
    descricoes[i] = txt_linha_corta(TE_SPEC_TXT(CAPTION), acoes[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                    largura - chW[i] - NV_SP_IN_BADGE);
    float w = chW[i] + NV_SP_IN_BADGE + descricoes[i].w;
    if (usado + w > largura && usado > 0.0f) { ultima++; usado = 0.0f; }
    pos[i] = x + usado;
    linha[i] = ultima;
    usado += w + NV_SP_ITEMS;
  }
  for (int i = 0; i < 3; i++) {
    float y = base - TE_SPEC_HINT_H - (ultima - linha[i]) * passo;
    teSpecCor((GfxRect){ pos[i], y, chW[i], TE_SPEC_HINT_H }, NV_R_BADGE, NV_C_GLASS_CHIP, a);
    txt_desenhar_alpha(chaves[i], pos[i] + NV_SP_IN_BADGE, y + (TE_SPEC_HINT_H - chaves[i].h) * 0.5f,
                       GFX_TOK_A(NV_C_GLASS_FG_88) * a);
    txt_desenhar_alpha(descricoes[i], pos[i] + chW[i] + NV_SP_IN_BADGE,
                       y + (TE_SPEC_HINT_H - descricoes[i].h) * 0.5f, GFX_TOK_A(perfilNome ? NV_C_GLASS_FG_55 : NV_C_GLASS_FG_66) * a);
  }
  return base - TE_SPEC_HINT_H - ultima * passo;
}

static void teSpecDesenharTecla(int f, int c, GfxRect r, float a, float ar, float ag, float ab) {
  float k = foco_vivo(focoAnim, f * TE_COLS_MAX + c, fileira == f && coluna == c);
  int caractere = ehChar(f) && c < nCel[camada][f];
  int modificador = ehCamadas(f) ? teclaCam[c] : -1;
  int ligado = (modificador == TE_K_CAIXA && caixa) || (modificador == TE_K_SINAIS && camada);
  int travado = modificador == TE_K_CAIXA && caixa == 2;
  TeTom tinta = teTom(NV_C_GLASS_FG, NV_C_OSK_FOCUS_INK, k);
  unsigned base = ligado ? NV_C_GLASS_SEG_ON : ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY;
  char glifo[] = { caractere ? teCaixa(celula[camada][f][c]) : 0, 0 };
  const char *rotulo = caractere ? glifo : ehChar(f) ? "apagar" : ehAtalho(f) ? ATALHOS_EMAIL[c] :
    modificador == TE_K_CAIXA ? "shift" : modificador == TE_K_SINAIS ? (camada ? "abc" : "#+=") :
    modificador == TE_K_ESPACO ? "espaço" : modificador == TE_K_HIFEN ? "-" : rotuloExtra(c + emailCompacto());
  // Os dois pesos ficam prontos e um cede ao outro: a letra nao salta de peso.
  TxtEstilo est = TE_SPEC_TXT(LABEL), estRep = est;
  if (caractere) {
    est = modoF06 ? txt_papel(NV_TXT_OSK_GLYPH_SIZE, NV_TXT_LABEL_WEIGHT) : fluxo00_txt(NV_TXT_OSK_GLYPH_SIZE, NV_TXT_LABEL_WEIGHT);
    estRep = modoF06 ? txt_papel(NV_TXT_OSK_GLYPH_SIZE, NV_TXT_BODY_L_WEIGHT) : fluxo00_txt(NV_TXT_OSK_GLYPH_SIZE, NV_TXT_BODY_L_WEIGHT);
  }
  else if (f == nFileiras - 1) estRep = TE_SPEC_TXT(BODY_L);
  float marca = travado ? NV_SP_IN_BADGE + NV_SP_FLOW00_CAPTION : 0.0f;
  TxtLinha par[2] = {{0}};
  for (int i = 0; i < 2; i++) if (i ? k > 0.0f : k < 1.0f)
    par[i] = caractere || ehAtalho(f) || modificador == TE_K_HIFEN ?
      txt_linha_bruta(i ? est : estRep, rotulo, 255, 255, 255, 255) :
      txt_linha_corta(i ? est : estRep, rotulo, 255, 255, 255, 255, r.w - 2 * NV_SP_IN_BADGE - marca);
  float largT = k <= 0.0f ? par[0].w : k >= 1.0f ? par[1].w : anim_mistura(par[0].w, par[1].w, k);
  if (aberto && ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, focarTecla, NULL, f, c);
  int papel = fluxo00_padrao(ar, ag, ab);
  if (papel) {
    teSpecCor(r, NV_R_TILE, base, a * (1.0f - k));
    if (k > 0.0f) { fluxo00_elevar(r, NV_R_TILE, a * k); fluxo00_papel(r, NV_R_TILE, a * k); }
  } else {
    TeTom fundo = teTom(base, NV_C_OSK_FOCUS_PAPER, k);
    gfx_cor(r, NV_R_TILE / r.h, fundo.r, fundo.g, fundo.b, fundo.a * a);
  }
  if (k > 0.0f && !papel) {
    float margem = NV_BORDER_FLOW00_EMPHASIS * 0.5f;
    GfxRect aro = { r.x - margem, r.y - margem, r.w + 2 * margem, r.h + 2 * margem };
    gfx_anel(aro, (NV_R_TILE + margem) / aro.h, NV_BORDER_FLOW00_EMPHASIS, ar, ag, ab, a * k);
  }
  if (ligado && modoF06 && k < 1.0f)   // no Fluxo 00 o ligado é só o papel mais claro
    teSpecAro(r, NV_R_TILE, NV_BORDER_FLOW00_FIELD, NV_C_GLASS_FG_55, a * (1.0f - k));
  const char *icone = perfilNome && f == nFileiras - 1 ? c == 0 ? "aj_delete" : c == 2 ? "aj_check" : NULL : NULL;
  float icl = c == 0 ? TE_SPEC_PERFIL_APAGAR : TE_SPEC_F00_ICONE, icw = icone ? icl + NV_SP_IN_BADGE : 0;
  float x = r.x + (r.w - largT - marca - icw) * 0.5f;
  if (icone && k < 1.0f) perfis_ui_icone((GfxRect){ x, r.y + (r.h - icl) * 0.5f, icl, icl }, icone, NV_C_GLASS_FG, a * (1.0f - k));
  if (icone && k > 0.0f) perfis_ui_icone((GfxRect){ x, r.y + (r.h - icl) * 0.5f, icl, icl }, icone, NV_C_OSK_FOCUS_INK, a * k);
  x += icw;
  if (travado)
    gfx_cor((GfxRect){ x, r.y + (r.h - NV_SP_IN_BADGE) * 0.5f, NV_SP_IN_BADGE, NV_SP_IN_BADGE },
            0.5f, anim_mistura(ar, tinta.r, k), anim_mistura(ag, tinta.g, k), anim_mistura(ab, tinta.b, k), a);
  for (int i = 0; i < 2; i++) if (par[i].w)
    txt_desenhar_tom(par[i], x + marca + (largT - par[i].w) * 0.5f, r.y + (r.h - par[i].h) * 0.5f,
                     tinta.r, tinta.g, tinta.b, a * (i ? k : 1.0f - k));
}

static float teSpecDica(float x, float y, float largura, float a) {
  const char *chave = ehSenha && !mascarar ?
    "Sua senha está visível na tela. Escolha ocultar para mascará-la novamente." : dicaAtual;
  const char *dica = i18n(chave);
  if (!dica[0]) return 0.0f;
  float alfa = GFX_TOK_A(NV_C_GLASS_FG_66) * a, leading = NV_TXT_BODY_SIZE * NV_LEADING_FLOW00_NORMAL;
  const char *quebra = NULL;
  if (ajustes_idioma() == 1) {
    if (ehSenha) quebra = strstr(dica, mascarar ? " on screen." : " hide to mask");
    else if (!semCel) quebra = strstr(dica, "filled.");
  }
  if (quebra) {
    char linhas[sizeof dicaAtual];
    snprintf(linhas, sizeof linhas, "%.*s\n%s", (int)(quebra - dica), dica, quebra + (*quebra == ' '));
    return txt_bloco_bruto(TE_SPEC_TXT(BODY), linhas, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, largura,
                          leading, alfa, 3) + NV_SP_ITEMS;
  }
  return txt_bloco_corta(TE_SPEC_TXT(BODY), chave, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, largura,
                         leading, alfa, 3) + NV_SP_ITEMS;
}

static void teSpecDesenhar(void) {
  if (imeCredencial || anim < 0.01f) return;
  float a = fechandoFluxo00 && ajustes_animacoes_reduzidas() ? anim : anim_suave(anim), esq = semCel || perfilNome ? TE_SPEC_CRED_W : TE_SPEC_NOME_W;
  float gradeH = teSpecTecla(nFileiras - 1, 0).y + TE_SPEC_TECLA;
  float pad = NV_SP_FLOW00_PANEL, w = esq + NV_SP_COLUMNS + teSpecGradeW() + 2 * pad, h = gradeH + 2 * pad;
  float anterior = gfx_escala();
  float escala = fminf(anterior, fminf((NV_LAYOUT_REAL_W - 2 * NV_SP_TV_SAFE) / w,
                                      (NV_LAYOUT_REAL_H - 2 * NV_SP_TV_SAFE) / h));
  gfx_escala_sair(escala);
  float telaW = NV_LAYOUT_REAL_W / escala, telaH = NV_LAYOUT_REAL_H / escala;
  GfxRect p = { (telaW - w) * 0.5f, (telaH - h) * 0.5f, w, h };
  float raio = NV_R_ISLAND, ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  if (teclado_aberto() && ponteiro_ativo()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, telaW, telaH, NULL, NULL, 0, 0);
  }
  int opacoA4 = gfx_opt_a4_ativo() && !ajustes_vidro() && !fechandoFluxo00 &&
                a >= 0.9995f && gfx_opacidade_grupo >= 0.9995f && !gfx_transformado();
  float margemFuro = raio + 3.0f;
  GfxRect furoLocal = { (p.x + margemFuro) * escala, (p.y + margemFuro) * escala,
                        (p.w - 2.0f * margemFuro) * escala, (p.h - 2.0f * margemFuro) * escala };
  int comFuroLocal = opacoA4 && furoLocal.w >= 64.0f && furoLocal.h >= 64.0f;
  if (comFuroLocal) gfx_furo_definir(&furoLocal);
  if (perfilNome) {
    // O editor já tinha o véu na tela: ele não recomeça do zero com o teclado.
    gfx_escala_sair(anterior);
    perfis_ui_veu_fluxo00(fechandoFluxo00 ? 0 : fmaxf(a, veuPerfil), veuPerfilDesfoque);
    gfx_escala_sair(escala);
  } else teSpecCor((GfxRect){ 0, 0, telaW, telaH }, 0.0f, NV_C_FLOW00_PREVIEW_SCRIM, a);
  const float blur = 60.0f;
  GfxRect sombra = { p.x - blur, p.y + NV_SP_BLOCKS - blur, p.w + 2 * blur, p.h + 2 * blur };
  gfx_rect(sombra, 0, GFX_SOMBRA, 1.0f, 2 * blur, 0, (raio + blur) / sombra.h,
           GFX_TOK_RGB(NV_C_FLOW00_SHADOW), GFX_TOK_A(NV_C_FLOW00_SHADOW) * a);
  if (comFuroLocal) gfx_furo_limpar();
  if (perfilNome && layout_tv_ativo() && ajustes_vidro()) perfis_ui_modal_fluxo00(p, a);
  else perfis_ui_painel(p, a);   // o material borra a tela de tras: nada vaza nitido

  float x = p.x + pad, y = p.y + pad, base = y + gradeH;
  TxtLinha titulo = txt_linha_corta(TE_SPEC_TXT(TITLE), tituloAtual, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, esq);
  txt_desenhar_alpha(titulo, x, y, a);
  float alturaCampo = perfilNome ? TE_SPEC_PERFIL_CAMPO_H : TE_SPEC_CAMPO_H;
  if (perfilNome) {
    TxtLinha sub = txt_linha(TE_SPEC_TXT(BODY), dicaAtual, GFX_TOK_BYTES(NV_C_GLASS_FG_55), 255);
    txt_desenhar_alpha(sub, x, y + titulo.h + NV_SP_IN_BADGE, a * GFX_TOK_A(NV_C_GLASS_FG_55));
    y += titulo.h + sub.h + NV_SP_FLOW00_INSET;
  } else {
    y += titulo.h + NV_SP_ITEMS;
    y += teSpecDica(x, y, esq, a);
  }
  teSpecCampo((GfxRect){ x, y, esq, alturaCampo }, a, ar, ag, ab);
  y = teSpecModos(x, y + alturaCampo + (perfilNome ? NV_SP_BLOCKS : NV_SP_ITEMS), esq, a, ar, ag, ab);
  if (perfilNome && celOk() && !celb_embutido(CELB_TECLADO))
    y += txt_bloco_corta(TE_SPEC_TXT(BODY), TE_FRASE_CEL, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + NV_SP_BUTTONS - NV_SP_IN_BADGE,
                         esq, NV_TXT_BODY_SIZE * NV_LEADING_FLOW00_NORMAL,
                         a * GFX_TOK_A(NV_C_GLASS_FG_55), 3);

  const char *aviso = st_dono() == ST_TECLADO ? st_aviso() : "";
  if (celRecebido && !aviso[0]) aviso = "Recebido do celular. Confira e aperte Concluir.";
  float rodape = teSpecRodape(x, base, esq, a);
  if (aviso[0]) {
    rodape -= NV_TXT_CAPTION_SIZE * NV_LEADING_FLOW00_NORMAL + NV_SP_IN_BADGE;
    TxtLinha t = txt_linha_corta(TE_SPEC_TXT(CAPTION), aviso, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, esq);
    txt_desenhar_alpha(t, x, rodape, a);
  }
  if (celOk() && celb_embutido(CELB_TECLADO) && rodape > y + NV_SP_ITEMS)
    celb_desenhar_em(CELB_TECLADO, (GfxRect){ x, y + NV_SP_IN_BADGE, esq, rodape - y - NV_SP_ITEMS }, a * animQr);

  if (!semGrade())
    for (int f = 0; f < nFileiras; f++) for (int c = 0; c < colunasDe(f); c++) {
      GfxRect r = teSpecTecla(f, c);
      r.x += p.x + pad + esq + NV_SP_COLUMNS;
      r.y += p.y + pad;
      teSpecDesenharTecla(f, c, r, a, ar, ag, ab);
    }
  gfx_escala_sair(anterior);
}

static void teF06PontaBalao(float pontaX, float topoY, float a) {
  int segs = 6;
  float half = 9.0f;
  for (int i = 0; i < segs; i++) {
    float frac = (float)(i + 1) / (float)segs;
    float w = 18.0f * frac;
    float h = half / (float)segs + 0.75f;
    float y = topoY - half + (float)i * (half / (float)segs);
    gfx_cor((GfxRect){ pontaX - w * 0.5f, y, w, h }, i == 0 ? 0.45f : 0.0f,
            GFX_TOK_RGB(NV_C_GLASS_SOLID), (ajustes_vidro() ? 0.92f : 1.0f) * a);
  }
}

static void teF06Desenhar(Uint32 agora) {
  if (!aberto && !fechandoF06) return;
  if (aberto && folhaCel && folhaCel->montar(&teCelFolha, 9600)) {
    if (f06Ancora.w > 0.0f) {
      float by = f06Ancora.y + f06Ancora.h + 14.0f;
      if (by + teCelFolha.cx.h > NV_TELA_H - 20.0f) by = NV_TELA_H - 20.0f - teCelFolha.cx.h;
      float bx = f06Ancora.x - 32.0f;
      if (bx + teCelFolha.cx.w > NV_TELA_W - 64.0f) bx = NV_TELA_W - 64.0f - teCelFolha.cx.w;
      if (bx < 64.0f) bx = 64.0f;
      teCelFolha.cx.x = bx;
      teCelFolha.cx.y = by;
      teCelFolha.p5.destino = teCelFolha.cx;
      teCelFolha.p5.origem = f06Ancora;
    }
    tfDesenhar(&teCelFolha);
    if (f06Ancora.w > 0.0f && tfVisivel(&teCelFolha)) {
      float px = anim_clamp(f06Ancora.x + f06Ancora.w * 0.5f, teCelFolha.cx.x + 40.0f, teCelFolha.cx.x + teCelFolha.cx.w - 40.0f);
      teF06PontaBalao(px, teCelFolha.cx.y, 1.0f);
    }
    return;
  }
  if (tfVisivel(&teCelFolha)) tfSumir(&teCelFolha);
  int red = ajustes_animacoes_reduzidas() || anim_politica_reduzida;
  int ancorado = f06Ancora.w > 0.0f;
  float p = valor06(f06Faixa, f06Relogio);
  float baseA = aberto ? 1.0f : p;
  float dy = red ? 0.0f : ancorado ? (1.0f - p) * -8.0f : (1.0f - p) * (float)NV_MOTION_ENTER_DY;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  if (teclado_aberto() && ponteiro_ativo()) {
    ponteiro_camada();
    ponteiro_alvo(0.0f, 0.0f, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  }
  // Balão hover ancorado (véu 35% leve) ou modal popup central (véu 52%).
  teSpecCor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, NV_C_GLASS_BG, (ancorado ? 0.35f : 0.52f) * baseA);
  if (p < 0.005f) return;

  float bx = teF06BaseX(), topoY = teF06TopoY();
  float barraY = topoY + dy;
  float campoH = ancorado ? 68.0f : 84.0f;
  float pontaX = ancorado ? anim_clamp(f06Ancora.x + f06Ancora.w * 0.5f, bx + 40.0f, bx + 1200.0f - 40.0f)
                          : bx + 600.0f;
  if (ancorado && !red) {
    float esc = anim_mistura(0.86f, 1.0f, p);
    gfx_transformar(pontaX, barraY - 10.0f, esc, 0.0f, 0.0f);
  }
  if (ancorado) teF06PontaBalao(pontaX, barraY, p);

  // Título centrado apenas quando modal sem âncora
  if (!ancorado && tituloAtual[0]) {
    TxtLinha tit = txt_linha_corta(TXT_VOD_40B, tituloAtual, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1200.0f);
    txt_desenhar_alpha(tit, (NV_TELA_W - tit.w) * 0.5f, 80.0f + (48.0f - (float)tit.h) * 0.5f + dy, p);
  }

  // Botão "Digitar pelo celular" ao lado do campo de texto (fileira == -1)
  int temCel = teF06TemCel();
  float celW = 0.0f;
  if (temCel) {
    const char *celRot = i18n("Digitar pelo celular");
    TxtLinha cl = txt_linha_bruta(TXT_CB_22B, celRot, 255, 255, 255, 255);
    celW = (float)cl.w + 22.0f + 22.0f + 10.0f + 26.0f;
    GfxRect cr = { bx + 1200.0f - celW, barraY, celW, campoH };
    int cf = aberto && fileira == -1;
    static char celDono;
    float kf = foco_vivo(&celDono, 1, cf);
    if (ajustes_vidro() && !gfx_efeitos_minimos()) {
      int semAroAnt = gfx_vidro_sem_aro;
      gfx_vidro_sem_aro = 1;
      gfx_vidro_material(cr, 0.5f, GFX_VIDRO_DENS, p);
      gfx_vidro_sem_aro = semAroAnt;
    } else {
      teSpecCor(cr, cr.h * 0.5f, NV_C_GLASS_SOLID, p);
    }
    if (kf > 0.004f) foco_papel(cr, cr.h * 0.5f, kf * p);
    unsigned ct = (kf > 0.5f && ajustes_foco_branco()) ? NV_C_GLASS_BG : NV_C_GLASS_FG;
    gfx_icone((GfxRect){ cr.x + 22.0f, cr.y + (cr.h - 22.0f) * 0.5f, 22.0f, 22.0f }, "aj_smartphone", GFX_TOK_RGB(ct), p);
    txt_desenhar_tom(cl, cr.x + 54.0f, cr.y + (cr.h - (float)cl.h) * 0.5f, GFX_TOK_RGB(ct), p);
    if (teclado_aberto() && ponteiro_ativo())
      ponteiro_alvo(cr.x, cr.y, cr.w, cr.h, teF06FocarCel, teF06AtivarCel, 0, 0);
  }

  // Campo de entrada (pílula limpa, sem caixa externa extra)
  {
    GfxRect campo = { bx, barraY, temCel ? (1200.0f - celW - 14.0f) : 1200.0f, campoH };
    // B5-01..04: o limite vai no contexto, sem contador dentro do campo.
    const float padX = 32.0f;
    const float tx = campo.x + padX;
    const float livre = campo.w - 2.0f * padX;
    TxtEstilo estCampo = TXT_VOD_28M;
    TxtLinha valLinha = { 0 };
    float cursorX = tx;
    teSpecCor(campo, campo.h * 0.5f, NV_C_SOLID_INFO, p);
    float maxVisW = fmaxf(24.0f, livre - (float)NV_SP_IN_BADGE);
    if (n > 0) {
      TxtFamilia fam = txt_fonte_interface();
      int largTotal = txt_largura_familia(estCampo, texto, fam);
      if ((float)largTotal <= maxVisW) {
        valLinha = txt_linha_bruta(estCampo, texto, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      } else {
        /* Alinhar rolagem horizontal a fronteira inteira de glifo UTF-8 com "…"
           para nunca fatiar o 1o caractere ao meio na borda esquerda (P2-06). */
        static int pos[TECLADO_LONGO + 1];
        static char visBuf[TECLADO_LONGO + 8];
        int nPos = 0, bi = 0;
        while (bi < n && nPos < TECLADO_LONGO) {
          int l = utf8Tam((const unsigned char *)texto + bi);
          pos[nPos++] = bi;
          bi += l > 0 ? l : 1;
        }
        int lo = 0, hi = nPos;
        while (lo < hi) {
          int mid = lo + (hi - lo) / 2;
          int off = mid < nPos ? pos[mid] : n;
          snprintf(visBuf, sizeof visBuf, "\xE2\x80\xA6%s", texto + off);
          if ((float)txt_largura_familia(estCampo, visBuf, fam) <= maxVisW) hi = mid;
          else lo = mid + 1;
        }
        int off = lo < nPos ? pos[lo] : n;
        while (off < n && texto[off] == ' ') off++;
        snprintf(visBuf, sizeof visBuf, "\xE2\x80\xA6%s", texto + off);
        valLinha = txt_linha_bruta(estCampo, visBuf, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      }
    }
    gfx_recorte(tx, campo.y, livre, campo.h);
    if (n > 0) {
      txt_desenhar_alpha(valLinha, tx, campo.y + (campo.h - valLinha.h) * 0.5f, p);
      cursorX = tx + valLinha.w + 4.0f;
    } else if (tituloAtual[0] || dicaAtual[0]) {
      const char *ph = dicaAtual[0] ? i18n(dicaAtual) : i18n(tituloAtual);
      TxtLinha pl = txt_linha_corta_bruta(TXT_VOD_24M, ph, GFX_TOK_BYTES(NV_C_GLASS_FG_45), 255, maxVisW);
      txt_desenhar_alpha(pl, tx, campo.y + (campo.h - (float)pl.h) * 0.5f, GFX_TOK_A(NV_C_GLASS_FG_45) * p);
    }
    {
      float op = red ? 0.95f : ((agora / 530u) % 2u ? 0.35f : 0.95f);
      GfxRect caret = { floorf(cursorX), campo.y + (campo.h - 30.0f) * 0.5f, 2.0f, 30.0f };
      teSpecCor(caret, 1.0f, NV_C_GLASS_FG, op * p);
    }
    gfx_sem_recorte();
  }

  // Contexto opcional abaixo do campo (B5-01..04); no modo balão já vai ao lado do título
  if (!ancorado && dicaAtual[0]) {
    TxtLinha sub = txt_linha_corta(TXT_VOD_21M, dicaAtual,
                                   GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1200.0f);
    txt_desenhar_alpha(sub, (NV_TELA_W - sub.w) * 0.5f, 260.0f + (25.0f - (float)sub.h) * 0.5f + dy,
                       GFX_TOK_A(NV_C_GLASS_FG_88) * p);
  }

  // Painel largo polido N7hYOK (1200x605, canto 44, vidro/sólido limpo, sem borda extra)
  {
    GfxRect painel = { TE_F06_X, teF06PainelY() + dy, 1200.0f, 605.0f };
    if (!gfx_efeitos_minimos())
      gfx_sombra_caixa_sob(painel, TE_F06_PAINEL_R, 0.0f, 20.0f, 44.0f, NV_C_BIBLIO_DEPTH, p);
    if (ajustes_vidro() && !gfx_efeitos_minimos()) {
      int semAroAnt = gfx_vidro_sem_aro;
      gfx_vidro_sem_aro = 1;
      gfx_vidro_material(painel, TE_F06_PAINEL_R / painel.h, GFX_VIDRO_DENS_MODAL, p);
      gfx_vidro_sem_aro = semAroAnt;
    } else {
      teSpecCor(painel, TE_F06_PAINEL_R, NV_C_GLASS_SOLID, p);
    }
    // Divisor entre fileira de acentos (60 px) e numeros/QWERTY
    teSpecCor((GfxRect){ painel.x + 32.0f, painel.y + 102.0f, 1136.0f, 1.0f },
              0.0f, NV_C_GLASS_DIVIDER, p);
  }

  // 6 fileiras: 12 acentos, 10 digitos, 3x10 QWERTY, 5 acoes
  for (int f = 0; f < TE_F06_LINHAS; f++) {
    int cols = teF06Cols(f);
    for (int c = 0; c < cols; c++) {
      GfxRect r = teF06TeclaRect(f, c);
      r.y += dy;
      int emFoco = aberto && fileira == f && coluna == c;
      float k = focoAnim[f][c];
      if (emFoco && k < 0.5f && red) k = 1.0f;
      int ehAcao = f == 5;
      int ehConcluir = ehAcao && c == 4;
      int ligada = ehAcao && ((c == 0 && caixa > 0) || (c == 1 && camada > 0));
      int podeConcluir = confirmarVazio || teF06TemTexto(texto);
      unsigned fundo = ehConcluir ? NV_C_SOLID_SEG_ON
                     : (f == 0 || ehAcao) ? (ligada ? NV_C_SOLID_SEG_ON : NV_C_SOLID_SEG)
                     : NV_C_SOLID_CHIP;
      const char *rot;
      int bruto = 1;
      if (f <= 4) {
        rot = teF06TeclaTexto(f, c);
      } else if (c == 0) {
        rot = caixa ? "abc" : "ABC";
      } else if (c == 1) {
        rot = camada ? "abc" : "&?!";
      } else if (c == 2) {
        rot = "espaço";
        bruto = 0;
      } else if (c == 3) {
        rot = "apagar";
        bruto = 0;
      } else {
        rot = "Concluir";
        bruto = 0;
      }
      if (aberto && !f06TravaAtiva && ponteiro_ativo())
        ponteiro_alvo(r.x, r.y, r.w, r.h, focarF06, ativarF06, f, c);
      teSpecCor(r, (float)NV_R_TILE, fundo, p);
      if (emFoco || k > 0.01f) {
        float kf = emFoco ? fmaxf(k, 0.85f) : k;
        teF06Foco(r, (float)NV_R_TILE, kf, p);
      }
      unsigned tintaRgb = emFoco ? ajustes_tinta_sobre_acento() : (NV_C_GLASS_FG >> 8);
      int cr = (int)((tintaRgb >> 16) & 255u);
      int cg = (int)((tintaRgb >> 8) & 255u);
      int cb = (int)(tintaRgb & 255u);
      TxtEstilo est = (f == 0 || (ehAcao && c != 1)) ? (ehConcluir || emFoco ? TXT_VOD_26B : TXT_VOD_26M)
                    : (emFoco ? TXT_VOD_32B : TXT_VOD_32M);
      TxtLinha t = bruto
        ? txt_linha_bruta(est, rot, cr, cg, cb, 255)
        : txt_linha_corta(est, rot, cr, cg, cb, 255, r.w - 24.0f);
      float aTxt = (ehConcluir && !podeConcluir && !emFoco) ? 0.45f * p : p;
      txt_desenhar_alpha(t, r.x + (r.w - t.w) * 0.5f, r.y + (r.h - t.h) * 0.5f, aTxt);
      if (ehAcao && c == 0 && caixa == 2) {
        GfxRect ponto = { r.x + r.w - 22.0f, r.y + 14.0f, 8.0f, 8.0f };
        if (emFoco) gfx_cor(ponto, 0.5f, cr / 255.0f, cg / 255.0f, cb / 255.0f, p);
        else gfx_cor(ponto, 0.5f, ar, ag, ab, p);
      }
    }
  }
  if (celOk() && celb_embutido(CELB_TECLADO)) {
    GfxRect qr = { TE_F06_X + 360.0f, teF06PainelY() + 80.0f + dy, 480.0f, 440.0f };
    celb_desenhar_em(CELB_TECLADO, qr, p);
  }
  if (ancorado && !red) gfx_sem_transformar();
}

static void teDesenhar(Uint32 agora) {
  float a = anim_suave(anim), dy, x, y, ew;
  int f, c, i;
#ifdef NV_DESKTOP_UI
  deGradeDesenhos++;
#endif
  teMedir();
  if (anim < 0.01f) {
#ifdef NV_TOUCH_UI
    if (aberto && ponteiro_ativo()) {
      ponteiro_camada();
      ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
    }
#endif
    return;
  }
  dy = (1.0f - a) * 36.0f;
  if (aberto && ponteiro_ativo()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  }
  { GfxRect p = { teX(), teY() + dy, teW(), teH() };
    float raio = 36.0f / p.h;
    int opacoA4 = gfx_opt_a4_ativo() && !ajustes_vidro() && aberto &&
                  a >= 0.9995f && anim >= 0.9995f &&
                  gfx_opacidade_grupo >= 0.9995f && !gfx_transformado();
    float escLocal = gfx_escala();
    float margemFuro = 39.0f;
    GfxRect furoLocal = { (p.x + margemFuro) * escLocal, (p.y + margemFuro) * escLocal,
                          (p.w - 2.0f * margemFuro) * escLocal, (p.h - 2.0f * margemFuro) * escLocal };
    int comFuroLocal = opacoA4 && furoLocal.w >= 64.0f && furoLocal.h >= 64.0f;
    if (comFuroLocal) gfx_furo_definir(&furoLocal);
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, (folhaDireita || ladoVao > 0.0f ? 0.18f : 0.84f) * anim);
    gfx_rect((GfxRect){ p.x - 20, p.y - 6, p.w + 40, p.h + 46 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.40f * a);
    if (comFuroLocal) gfx_furo_limpar();
    if (ajustes_vidro()) {
      gfx_vidro_material(p, raio, GFX_VIDRO_DENS_MODAL, a);
      gfx_luz_canto(p, raio, p.w * 0.22f, -p.h * 0.40f, p.h * 0.62f, 1, 1, 1, 0.10f * a);
    } else if (opacoA4) gfx_cor_painel(p, raio, 0.082f, 0.086f, 0.102f, a);
    else gfx_cor(p, raio, 0.082f, 0.086f, 0.102f, a); }

  // COLUNA DA ESQUERDA
  x = teX() + TE_ILHA_PX; ew = teEsqW();
  y = teY() + dy + TE_ILHA_PY;
  if (kickerAtual[0]) { teCaps(kickerAtual, x, y + 2, ew, a); y += 22.0f; }
  { TxtLinha t = txt_linha_corta(TXT_ILHA_TITULO, tituloAtual, 243, 242, 239, 255, ew);
    txt_desenhar_alpha(t, x, y, a); y += 48.0f; }
  if (dicaAtual[0]) {
    y += 10.0f;
    y += txt_bloco(TXT_AJ_SUB, dicaAtual, 243, 242, 239, x, y, ew, 28.5f, 0.58f * a, 3);
  }
  y += 30.0f;
  { float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    // O QUE FOI DIGITADO: caixas quando cada uma cabe o glifo (codigos
    // curtos), senao o campo de texto com cursor.
    if (!mascarar && (ew - (float)(maxN - 1) * TE_CGAP) / (float)maxN >= TE_CX_MIN) {
      float bw = (ew - (float)(maxN - 1) * TE_CGAP) / (float)maxN, bx = x;
      if (bw > TE_CX) bw = TE_CX;
      for (i = 0; i < maxN; i++) {
        GfxRect b = { bx, y, bw, TE_CY };
        teNeutro(b, 20, i < n ? 0.16f : 0.05f, i < n ? 0.20f : 0.12f, i < n ? 0.205f : 0.125f, i < n ? 0.23f : 0.145f, a);
        if (i < n) {
          char ch[2] = { texto[i], 0 };
          TxtLinha t = txt_linha(TXT_TITULO2, ch, 243, 242, 239, 255);
          txt_desenhar_alpha(t, b.x + (b.w - t.w) * 0.5f, b.y + (b.h - t.h) * 0.5f, a);
        }
        bx += bw + TE_CGAP;
      }
      y += TE_CY;
    } else {
      GfxRect campo = { x, y, ew, 76.0f };
      float tx = campo.x + 24.0f, cursorX = tx + 5.0f, larg;
      char q[48];
      TxtLinha lq;
      teNeutro(campo, 24, 0.07f, 0.125f, 0.129f, 0.153f, a);
      // Foco no campo: o mesmo degrau de claridade de antes, um pouco mais
      // alto — agora ele acende SOZINHO (o segmento do teclado da TV e outro
      // alvo) e precisa ser lido a 3 m sem a pilula do lado.
      if (animBarra[TE_B_CAMPO] > 0.01f) {
        float kf = animBarra[TE_B_CAMPO];
        gfx_rect((GfxRect){ campo.x - 12, campo.y - 2, campo.w + 24, campo.h + 26 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.45f * kf * a);
        teNeutro(campo, 24, 0.07f, 0.125f, 0.129f, 0.153f, a);   // por cima da propria sombra
        teNeutro(campo, 24, 0.17f * kf, 0.255f, 0.263f, 0.298f, kf * a);
      }
      if (imeOk() && ponteiro_ativo()) ponteiro_alvo(campo.x, campo.y, campo.w, campo.h, focarBarra, NULL, TE_B_CAMPO, 0);
      int nChars = teContarChars(texto);
      if (teclado_contador_visivel()) {
        snprintf(q, sizeof q, nChars == 1 ? i18n("%d caractere") : i18n("%d caracteres"), nChars);
        lq = txt_linha(TXT_ILHA_APOIO, q, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(lq, campo.x + campo.w - 24 - lq.w, campo.y + (campo.h - lq.h) * 0.5f, 0.4f * a);
        larg = campo.w - 48.0f - lq.w - 20.0f;
      } else {
        (void)q; (void)lq;
        larg = campo.w - 48.0f;
      }
      if (n) {
        char pontos[TECLADO_LONGO * 3 + 1];
        float ox, w;
        if (mascarar) {
          int i2;
          for (i2 = 0; i2 < nChars && i2 < TECLADO_LONGO; i2++) memcpy(pontos + i2 * 3, "\xE2\x80\xA2", 3);
          pontos[i2 * 3] = 0;
        }
        float pw = -1.0f;   // largura do trecho ANTES do cursor, se ele esta no meio do texto
        const char *vis = mascarar ? pontos : texto;
        w = teLarguraAte(vis, (int)strlen(vis));
        // Cursor movido para dentro do texto (Esquerda/Direita no teclado do sistema, .tpk).
        { char antes[TECLADO_LONGO * 3 + 1];
          int meio = 0;
          if (mascarar) {
            int c = cursorApp >= 0 ? cursorApp : st_cursor_chars(ST_TECLADO);
            if (c >= 0 && c < nChars && c < TECLADO_LONGO) { memcpy(antes, pontos, (size_t)c * 3); antes[c * 3] = 0; meio = 1; }
          } else if (!(meio = st_cursor_prefixo(ST_TECLADO, texto, antes, sizeof antes)) && cursorApp >= 0) {
            size_t b = busca_byte_cursor(texto, cursorApp);   // cursor do teclado do app
            memcpy(antes, texto, b); antes[b] = 0; meio = 1;
          }
          if (meio) pw = teLarguraAte(antes, (int)strlen(antes));
        }
        ox = w > larg ? w - larg : 0.0f;
        if (pw >= 0.0f) {   // o cursor fica a vista
          if (pw - ox > larg) ox = pw - larg;
          if (pw < ox) ox = pw;
        }
        gfx_recorte(tx, campo.y, larg, campo.h);
        teLinhaCampo(vis, w, tx, ox, larg, campo.y, campo.h, a);
        gfx_sem_recorte();
        // No vao entre as letras quando o cursor esta no meio do texto.
        cursorX = tx - ox + (pw >= 0.0f ? pw + 1.0f : w + 5.0f);
      }
      ajustes_ui_cursor(cursorX, campo.y + 38.0f, 36.0f, agora, a);
      y += 76.0f;
    } }
  // MODOS: teclado da TV, falar e celular, num segmentado (o que existir).
  { const char *rot[4]; int col[4], k = teModos(rot, col);
    if (k) {
      float h = 55.0f, ih = 45.0f;
      int fila, ini = 0;
      y += 22.0f;
      for (fila = 0; fila < segNFilas; fila++) {
        int fim = ini;
        float sx = x, py = y + (float)fila * (h + TE_FILA_GAP);
        while (fim < k && segFila[fim] == fila) fim++;
        GfxRect track = { sx, py, teChipsLarg(segEst, segPad, rot, ini, fim), h };
        if (ajustes_vidro()) gfx_vidro_folha(track, 0.5f, a);
        else teNeutro(track, h * 0.5f, 0.06f, 0.114f, 0.118f, 0.137f, a);
        sx += 5.0f;
        for (i = ini; i < fim; i++) {
          float kf = animBarra[col[i]];
          TeTom tinta = teTom(GFX_CINZA_RGB(243) << 8, ajustes_tinta_preenchimento(18, 255) << 8, kf);
          TxtLinha t = txt_linha(segEst, rot[i], 255, 255, 255, 255);
          GfxRect r = { sx, py + 5.0f, t.w + 2 * segPad, ih };
          if (aberto && ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, focarBarra, NULL, col[i], 0);
          if (kf > 0.01f) teAcento(r, ih * 0.5f, kf, a);
          if (kf < 0.99f && col[i] == TE_B_CEL && (celRecebido || celb_embutido(CELB_TECLADO)))
            teNeutro(r, ih * 0.5f, 0.14f, 0.204f, 0.212f, 0.243f, a * (1.0f - kf));   // o modo em uso fica marcado
          txt_desenhar_tom(t, r.x + segPad, r.y + (ih - t.h) * 0.5f, tinta.r, tinta.g, tinta.b, anim_mistura(0.55f, 1.0f, kf) * a);
          sx += r.w + 4.0f;
        }
        ini = fim;
      }
      y += h + (float)(segNFilas - 1) * (h + TE_FILA_GAP);
      if (celOk()) {
        float t = anim_suave(animQr);
        y += 16.0f;
        if (t < 0.99f) txt_bloco(TXT_ILHA_GENERO, TE_FRASE_CEL, 243, 242, 239, x, y, ew, 25.0f, 0.45f * a * (1.0f - t), 3);
        // O QR DO CELULAR, AQUI: no lugar da frase, embaixo do segmento que o
        // abriu. Era um cartao solto no canto da tela (celb_desenhar), sem
        // ligacao com a modal.
        if (qrH > 0 && celb_embutido(CELB_TECLADO))
          celb_desenhar_em(CELB_TECLADO, (GfxRect){ x, y, ew, qrH }, a * t);
      }
    } }
  // Dicas na base da coluna.
  { const char *av = st_dono() == ST_TECLADO ? st_aviso() : "";
    float by = teRetrato() ? teY() + dy + TE_ILHA_PY + teEsqH() - 30.0f
                          : teY() + dy + teH() - TE_ILHA_PY - 30.0f;
    if (av[0]) {
      TxtLinha t = txt_linha_corta(TXT_ILHA_GENERO, av, 240, 196, 140, 255, ew);
      txt_desenhar_alpha(t, x, by + (30 - t.h) * 0.5f, a);
    } else if (celRecebido && fileira == nFileiras - 1) {
      TxtLinha t = txt_linha_corta(TXT_ILHA_GENERO, "Recebido do celular. Confira e aperte Concluir.", 243, 242, 239, 255, ew);
      txt_desenhar_alpha(t, x, by + (30 - t.h) * 0.5f, 0.62f * a);
    } else if (fileira < 0) {
      const char *acao = coluna == TE_B_CEL ? "Digitar pelo celular" : coluna == TE_B_FALAR ? "Falar"
                         : coluna == TE_B_MASCARA ? (mascarar ? "Mostrar" : "Ocultar")
                         : teCursorApp() ? "Digitar" : "Teclado da TV";
      if (semGrade()) {
        const char *ks[2] = { "OK", "Voltar" };
        const char *ls[2] = { acao, "Cancelar" };
        teDicas(ks, ls, 2, x, by, ew, a);
      } else {
        const char *ks[3] = { "OK", "→", "Voltar" };
        const char *ls[3] = { acao, "Teclado", "Cancelar" };
        teDicas(ks, ls, 3, x, by, ew, a);
      }
    } else {
      const char *ks[3] = { "Setas", "OK", "Voltar" };
      const char *ls[3] = { "Navegar", "Digitar", "Cancelar" };
      // Na tecla das maiusculas o OK diz o que ela e: a tecla so tem a seta.
      if (ehCamadas(fileira) && teclaCam[coluna < nTeclasCam ? coluna : 0] == TE_K_CAIXA) ls[1] = "Maiúsculas";
      teDicas(ks, ls, 3, x, by, ew, a);
    } }

  // COLUNA DA DIREITA: a grade (escondida com o teclado do sistema, ver semGrade).
  for (f = 0; f < nFileiras && !semGrade(); f++) {
    for (c = 0; c < colunasDe(f); c++) {
      float k = focoAnim[f][c];
      GfxRect base = retangulo(f, c);
      int extra = f == nFileiras - 1, concluir = extra && c == colunasDe(f) - 1;
      int cam = ehCamadas(f), kc = cam ? teclaCam[c] : -1;
      // Maiusculas ligadas (um toque ou travada) e a camada de sinais a vista:
      // a tecla fica ERGUIDA, e o estado dela, nao o foco.
      int ligada = (kc == TE_K_CAIXA && caixa) || (kc == TE_K_SINAIS && camada);
      // As teclas de camada sao largas: 10% de 848 px passaria da ilha.
      float esc = 1.0f + (extra ? 0.0f : TE_ESCALA * k * (cam ? 0.3f : 1.0f));
      float alfaTxt = 0.9f;
      TxtEstilo est = TXT_AJ_TIT28;
      GfxRect t;
      const char *s;
      char ch[2];
      base.y += dy;
      if (aberto && ponteiro_ativo()) ponteiro_alvo(base.x, base.y, base.w, base.h, focarTecla, NULL, f, c);
      t.w = base.w * esc; t.h = base.h * esc;
      t.x = base.x - (t.w - base.w) * 0.5f;
      t.y = base.y - (t.h - base.h) * 0.5f;
      if (extra) teNeutro(t, t.h * 0.5f, 0.08f, 0.141f, 0.149f, 0.173f, a);
      else if (ligada) teNeutro(t, 20.0f * esc, 0.17f, 0.235f, 0.243f, 0.275f, a);
      else teNeutro(t, 20.0f * esc, 0.07f, 0.125f, 0.129f, 0.153f, a);
      if (k > 0.01f) teAcento(t, extra ? t.h * 0.5f : 20.0f * esc, k, a);
      if (ehAtalho(f)) { s = ATALHOS_EMAIL[c]; est = TXT_AJ_ESTADO; }
      else if (cam) {
        est = TXT_AJ_SEG;
        if (kc == TE_K_CAIXA) {
          // A seta do Shift, e a do Caps Lock quando TRAVADA (com o ponto na
          // cor do realce); um toque so ergue a tecla. Sem palavra: a tecla
          // tem duas colunas e "Großbuchstaben" nao cabe nelas — a palavra
          // esta na dica da base. Na camada de sinais nao ha letra para
          // mudar: a seta esmaece.
          s = caixa == 2 ? "\xE2\x87\xAA" : "\xE2\x87\xA7";   // U+21EA, U+21E7 (Inter)
          est = TXT_AJ_TIT28;
          alfaTxt = camada ? 0.4f : (caixa ? 1.0f : 0.85f);
        } else if (kc == TE_K_SINAIS) { s = camada ? "abc" : "#+="; alfaTxt = 0.85f; }
        else if (kc == TE_K_HIFEN) { s = "-"; alfaTxt = 0.85f; }
        else { s = i18n("espaço"); alfaTxt = 0.85f; }
        // Rotulo traduzido numa tecla de largura fixa: um degrau de letra
        // antes de cortar.
        if (txt_linha(est, s, 243, 243, 243, 255).w > t.w - 28.0f) est = TXT_AJ_ESTADO;
      } else if (ehChar(f)) {
        ch[0] = teCaixa(celula[camada][f][c]); ch[1] = 0;
        s = ch;
        if (ch[0] == ' ') { s = i18n("espaço"); est = TXT_AJ_ESTADO; }
      } else { s = rotuloExtra(c); est = TXT_AJ_SEG; alfaTxt = 0.85f; }
      TeTom tinta = teTom(GFX_CINZA_RGB(243) << 8, ajustes_tinta_preenchimento(18, 255) << 8, k);
      { TxtLinha l = cam ? txt_linha_corta(est, s, 255, 255, 255, 255, t.w - 28.0f) : txt_linha(est, s, 255, 255, 255, 255);
        const char *ic = extra ? (c == 0 ? "aj_delete" : concluir ? "aj_check" : NULL) : NULL;
        int ponto = kc == TE_K_CAIXA && caixa == 2;
        float iw = ic ? 22.0f + 10.0f : ponto ? 8.0f + 10.0f : 0.0f, lx = t.x + (t.w - l.w - iw) * 0.5f;
        if (ic) gfx_icone((GfxRect){ lx, t.y + (t.h - 22) * 0.5f, 22, 22 }, ic, tinta.r, tinta.g, tinta.b, anim_mistura(0.85f, 1.0f, k) * a);
        if (ponto) {
          GfxRect marca = { lx, t.y + (t.h - 8.0f) * 0.5f, 8.0f, 8.0f };
          float ar, ag, ab;
          ajustes_acento(&ar, &ag, &ab);
          gfx_cor(marca, 0.5f, anim_mistura(ar, tinta.r, k), anim_mistura(ag, tinta.g, k), anim_mistura(ab, tinta.b, k), a);
        }
        txt_desenhar_tom(l, lx + iw, t.y + (t.h - l.h) * 0.5f, tinta.r, tinta.g, tinta.b, anim_mistura(alfaTxt, 1.0f, k) * a); }
    }
  }
}

int teclado_painel_furo(float *x, float *y, float *w, float *h) {
  if (!x || !y || !w || !h) return 0;
  if (!gfx_opt_a4_ativo() || teNativo() || folhaTv) return 0;
#ifdef NV_DESKTOP_UI
  return 0;
#else
#ifdef NV_TOUCH_UI
  if (teTelefoneIme()) return 0;
#endif
  if (ajustes_vidro() || !aberto || fechandoFluxo00 || fechandoF06 || modoF06 || imeCredencial) return 0;
  if (gfx_transformado() || gfx_opacidade_grupo < 0.9995f ||
      gfx_osd_mult < 0.999f || gfx_hdr_ui < 0.999f)
    return 0;
  float px, py, pw, ph, margem;
  if (fluxo00) {
    float a = anim_suave(anim);
    if (a < 0.9995f) return 0;
    TXT_INI();
    float esq = semCel || perfilNome ? TE_SPEC_CRED_W : TE_SPEC_NOME_W;
    float gradeH = teSpecTecla(nFileiras - 1, 0).y + TE_SPEC_TECLA;
    float pad = NV_SP_FLOW00_PANEL;
    float lw = esq + NV_SP_COLUMNS + teSpecGradeW() + 2.0f * pad;
    float lh = gradeH + 2.0f * pad;
    float escala = fminf(gfx_escala(),
                         fminf((NV_LAYOUT_REAL_W - 2.0f * NV_SP_TV_SAFE) / lw,
                               (NV_LAYOUT_REAL_H - 2.0f * NV_SP_TV_SAFE) / lh));
    TXT_FIM();
    pw = lw * escala;
    ph = lh * escala;
    px = (NV_LAYOUT_REAL_W - pw) * 0.5f;
    py = (NV_LAYOUT_REAL_H - ph) * 0.5f;
    margem = (float)NV_R_ISLAND * escala + 3.0f;
  } else {
    float a = anim_suave(anim);
    if (a < 0.9995f || anim < 0.9995f) return 0;
    TXT_INI();
    teMedir();
    float escala = gfx_escala();
    px = teX() * escala;
    py = teY() * escala;
    pw = teW() * escala;
    ph = teH() * escala;
    margem = 36.0f * escala + 3.0f;
    TXT_FIM();
  }
  float x0 = ceilf(px + margem);
  float y0 = ceilf(py + margem);
  float x1 = floorf(px + pw - margem);
  float y1 = floorf(py + ph - margem);
  if (x1 - x0 < 64.0f || y1 - y0 < 64.0f) return 0;
  *x = x0;
  *y = y0;
  *w = x1 - x0;
  *h = y1 - y0;
  return 1;
#endif
}

#include "teclado_folha.inc"
