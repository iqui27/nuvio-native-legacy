// Busca, alinhada com a tela do app web (MEDIDA rodando, perfil do dono).
//
// ------------------------------------------------------------------------
// O QUE MUDOU, E POR QUE
//
// O port tinha um teclado em GRADE a esquerda e uma GRADE de posteres 4x a
// direita. Medida a tela do web, nenhuma das duas coisas confere:
//
//   1. O web nao tem grade de resultados. Tem FILEIRAS horizontais, uma por
//      catalogo de addon, com o nome do catalogo em 48/600 e a origem
//      ("from Xperience") em 20/400 logo abaixo. Card de 248 de largura, poster
//      248x372, nome 28/500 e ano 20/400 embaixo; passo 280 entre cards e 562.4
//      entre fileiras.
//   2. O web nao tem teclado nenhum: tem um <input> largo no topo, e quem
//      levanta o teclado e o SISTEMA da TV.
//
// A (1) foi portada inteira. A (2) NAO da para portar: este app e SDL puro e
// nao existe IME para chamar — sem teclado na tela nao ha como digitar, e uma
// busca em que nao se digita nao e uma busca. O teclado ficou, agora ABAIXO do
// cabecalho e a esquerda, ocupando a faixa onde o web desenha o estado vazio; as
// fileiras de resultado correm a direita dele. E a unica divergencia deliberada
// desta tela, e esta anotada aqui para nao ser confundida com descuido.
//
// DECISAO DE PROJETO — o teclado e em GRADE, nao a linha unica do tvOS.
// A faixa horizontal do tvOS e bonita e cabe em pouca altura, mas custa caro no
// D-pad: sao 38 teclas em UMA dimensao, entao a distancia media entre duas
// letras e ~13 toques e o pior caso passa de 37. A grade 6x7 poe a mesma tecla a
// no maximo 5+6 toques e ~5 em media.
#include "menu.h"
#include "busca.h"
extern __attribute__((weak)) void farolsinal_uso_limpar_alvo(const CatItem *ci);
#include "posterprov.h"
#include "idioma.h"
#include "gfx.h"
#include "text.h"
#include "focoprof.h"
#include "tex_cache.h"
#include "focus.h"
#include "teclado.h"
#include "kbbusca.h"
#include "anim.h"
#include "revela.h"
#include "motbusca.h"
#include "capabusca.h"
#include "digitarcel.h"
#include "layout.h"
#define NV_TXT_TELA
#include "escala.h"
#include "segurar.h"
#include "ajustes.h"
#include "catalogo.h"
#include "perfilregras.h"
#include "sensepolitica.h"
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern void     sensepolitica_atual(SensePoliticaSnap *snap) __attribute__((weak_import));
extern int      sensepolitica_permite(const SensePolitica *p, const CatItem *ci) __attribute__((weak_import));
extern unsigned farol_selo(void) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak sensepolitica_atual
#pragma weak sensepolitica_permite
#pragma weak farol_selo
extern void     sensepolitica_atual(SensePoliticaSnap *snap);
extern int      sensepolitica_permite(const SensePolitica *p, const CatItem *ci);
extern unsigned farol_selo(void);
#endif
static unsigned seloBuscaVisto;
#include "descoberta.h"
#include "buscasrec.h"
#include "buscanorm.h"
#include "bidi.h"
#include "botoes.h"
#include "fundo.h"
#include "sistexto.h"
#include "ponteiro.h"
#include "leitor_tv.h"
#include "celbotao.h"
#include "companion.h"
#include "companionui.h"
#include "ilha.h"
#include "spotpessoa.h"
#include "spotlight.h"
#include "ctxlista.h"
#include "corviva.h"
#include "plrui.h"
#include "tela21.h"
#ifdef NV_DESKTOP_UI
#include "desktop_native.h"
#define BU_DESKTOP layout_desktop_ativo()
#else
#define BU_DESKTOP 0
#endif
#include <string.h>
#include <stdio.h>

// --- GLASS UI "ILHA" (mockup aprovado, secao 10 de design/glass-ilha) ---------
// Campo e teclado sao DUAS ILHAS na coluna da esquerda (520 de largura); a
// direita ficam o melhor resultado, os titulos e as buscas recentes. Margem 96
// (a .pg do mockup), rail fixa entra antes. Sem contorno: foco = superficie
// mais clara (linhas, cartoes) ou pilula no acento (tecla, chip).
//   campo   520 x 76, raio 38, padding 28, lupa 28, texto 28/500
//   teclado ilha 520, raio 32, padding 20, teclas 62 (raio 18) com vao 12
//   dica    16, a 16 abaixo do teclado
// Descobrir nao aparece: nao ha acao de descoberta nesta tela nativa. ONDE HA
// TECLADO E VOZ DO SISTEMA (Android, sistexto.h) o campo vira alvo de foco —
// CIMA da primeira fileira do teclado — e OK nele chama o teclado da TV; o
// microfone (Falar) e o celular entram dentro do campo, no fim.
#define BU_MARG        96.0f
#define BU_COL_W      buColW()
#define BU_COL_BASE    (layout_tv_ativo() ? KBB_LARG + 2.0f * KBB_PAD : 520.0f)
#define BU_COL_GAP     56.0f
#define BU_CAMPO_H     buCampoH()
#define BU_ILHA_GAP    (layout_tv_ativo() ? 16.0f : 22.0f)
#define BU_KB_PAD      (layout_tv_ativo() ? KBB_PAD : 20.0f)
#define BU_CAMPO_PADX  (layout_tv_ativo() ? 30.0f : 28.0f)
static int buRetrato(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile() && NV_TELA_H > NV_TELA_W;
#else
  return 0;
#endif
}
static int buTelefone(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static int buRetratoTelefone(void) { return buRetrato() && buTelefone(); }
static int buTecladoNativo(void) {
#ifdef NV_DESKTOP_UI
  return 1;
#endif
  return st_ime_disponivel() && st_teclado_modo() != 1 &&
         (buTelefone() || st_abre_sozinho());
}
// .tpk com "Teclado: Do sistema": a grade do app some e o foco fica no campo.
// Digitando pelo celular (digitarcel.h) nao ha grade: o mesmo arranjo do teclado so do
// sistema, com o campo no topo e os resultados na largura toda.
static int celLivre;
static int buSoSistema(void) { return celLivre || st_teclado_so_sistema(); }
// ...e na TV: sem a grade, o campo sobe ao topo, no meio, e os resultados (ou a
// tela vazia) usam a largura toda por baixo dele. "Do app"/Automatico: igual a antes.
static int buCampoTopo(void) { return buSoSistema() && !buTelefone(); }
static int buResultadosPagina(void);
static int buUmaColuna(void) { return layout_desktop_ativo() || buRetrato() || buTecladoNativo() || buCampoTopo(); }
// .tpk (6+) com a grade do app (Automatico/"Do app"): o campo vira alvo de foco
// e Esquerda/Direita andam o cursor do texto; Direita no fim segue ao
// microfone e ao celular. Letras, espaco e apagar valem no cursor.
static int buCursorApp(void) {
#if defined(NV_BUSCA_TESTE_CURSOR)   // bancada host exercita o caminho do .tpk
  return 1;
#elif defined(NV_TPK) && !defined(NV_TPK40)
  return !buSoSistema() && !buTecladoNativo() && !st_ime_disponivel();
#else
  return 0;
#endif
}
static float buCampoH(void) { return BU_DESKTOP ? 52.0f : buTecladoNativo() ? 104.0f : buTelefone() ? 76.0f : 88.0f; }
static float buMargem(void) { return buTelefone() ? 48.0f : ANC(BU_MARG); }
static float buX(void)   { return ANC(ajustes_rail_largura_fixa()) + (BU_DESKTOP ? 80.0f : buMargem()); }
static float buDir(void) { return NV_TELA_W - (BU_DESKTOP ? 224.0f/3 : buRetratoTelefone() ? buX() : buMargem()); }
static float buColW(void) { return buUmaColuna() ? buDir() - buX() : fminf(BU_COL_BASE, ANC(BU_COL_BASE)); }
static float buResY(void);
// A coluna da esquerda desce quando a pilula da Dinamica ocupa o canto. A
// pilula vem em px REAIS e esta tela mede pela virtual (real / escala de
// texto): sem a conversao o campo colava na pilula com texto menor que 100%.
#define BU_TOPO_VAO 28.0f
static float buTopoEsq(void) {
  float px, py, pw, ph;
  if (BU_DESKTOP) return 72.0f;   // under the title bar
  // Na mesma linha da pilula "‹ Buscar" e do relogio: a barra fica entre os dois.
  if (celLivre && gfx_escala_txt() == 1.0f) return 32.0f;
  if (menu_pilula_rect(&px, &py, &pw, &ph)) return ANC(fmaxf(64.0f, py + ph + BU_TOPO_VAO));
  return ANC(64.0f);
}

// --- Teclado -----------------------------------------------------------------
#define BU_TECLA_W     (buTelefone() ? 66.0f : 72.0f)
#define BU_TECLA_GAP   (layout_tv_ativo() ? KBB_VAO : 10.0f)
#define BU_KB_COLS      kbCols   // 6; 7 no cirilico da TV
// FILEIRAS DE TECLAS DE LETRA, no maximo (o layout latino usa 6; o cirilico, 7)
// mais a de baixo (espaco/apagar/limpar/layout). O numero vivo e kbFil.
#define BU_KB_MAX_FIL   8
#define BU_KB_PASSO   (BU_TECLA_W + BU_TECLA_GAP)
#define BU_KB_W       (6 * BU_TECLA_W + 5 * BU_TECLA_GAP)
#define BU_KB_X       buX()
#define BU_KB_Y       (buTopoEsq() + BU_CAMPO_H + BU_ILHA_GAP)   // topo da ilha do teclado
#define BU_TECLA_RAIO   20.0f
#define BU_MAX_CONSULTA 48

// --- Coluna da direita --------------------------------------------------------
// A coluna da esquerda e o vao: ancora acima de 100%, encolhem junto a 90%.
#define BU_COL_AVANCO  fminf(BU_COL_BASE + BU_COL_GAP, ANC(BU_COL_BASE + BU_COL_GAP))
#define BU_RES_X       (buUmaColuna() ? buX() : buX() + BU_COL_AVANCO)
#define BU_RES_Y       buResY()
#define BU_DIR         buDir()
// Na largura toda as dicas do rodape ficam sob os resultados: eles param antes delas.
#define BU_RES_AREA_H  (NV_TELA_H - (celLivre ? 100.0f : 48.0f) - BU_RES_Y)
// 32 fixas, e nao FOCUS_MAX_FILEIRAS: aquele teto subiu para a grade da
// Biblioteca caber inteira, e a busca nao precisa de mais fileiras por isso.
#define BU_MAX_FILEIRAS 32
#define BU_MAX_POR_FIL  DESC_BUSCA_POR_ALVO
// Rotulo em caixa alta (15/700) 18 acima do conteudo; melhor resultado 226 de
// altura (capa 330x186 + padding 20); cartaz 180x270, nome 17 a 10 abaixo.
#define BU_KICK_H       (layout_tv_ativo() ? 42.0f : 34.0f)   // na TV o titulo da secao e 24/700
// Na TV a placa do foco sobra 12 em volta da arte: 20 de raio por fora, 8 na arte.
#define BU_MELHOR_PAD   12.0f
#define BU_MELHOR_H    (BU_DESKTOP ? 200.0f : layout_tv_ativo() ? 186.0f * gfx_poster_k() + 2.0f * BU_MELHOR_PAD : fmaxf(226.0f, 186.0f * gfx_poster_k() + 40.0f))
#define BU_CARTAZ_W    (180.0f * gfx_poster_k())
#define BU_CARTAZ_H    (270.0f * gfx_poster_k())
#define BU_NOME_ALT     (BU_DESKTOP ? 184.0f/3 : buTecladoNativo() ? 50.0f : 30.0f)
#define BU_SECAO_GAP    (BU_DESKTOP ? 56.0f/3 : 34.0f)

// --- Buscas recentes (campo vazio; regras em buscasrec.h) ---------------------
// Chips de 56 (o .chip do mockup) a partir de BU_RES_Y + 34, em LINHAS que
// quebram na borda direita, porque dez termos de tamanho livre nao cabem numa
// fileira rolavel sem esconder o "Limpar" no fim.
#define BU_REC_Y       (BU_RES_Y + BU_KICK_H)
#define BU_REC_H       56.0f
#define BU_REC_PADX    22.0f
#define BU_REC_GAP     14.0f
#define BU_REC_LINHA   (BU_REC_H + 16.0f)
#define BU_REC_ITENS   (BUSCASREC_MAX + 1)   // termos + "Limpar"

// --- Estado ------------------------------------------------------------------
static Foco  focoKb;
static Foco  focoRes;
// 0 = teclado, 1 = resultados, 2 = buscas recentes (so com o campo vazio).
static int   painel = 0;
static GfxMini fundoBusca;
static int buResultadosPagina(void) { return buTecladoNativo() && painel == 1; }
// Desktop has no other query surface since the toolbar pill went away.
static int buCampoVisivel(void) { return layout_desktop_ativo() || !buResultadosPagina(); }
static char  consulta[BU_MAX_CONSULTA];
static int   nConsulta = 0;
static int   cursorApp = -1;   // cursor do teclado do app, em caracteres; -1 = no fim
static char consultaFiltrada[BU_MAX_CONSULTA];
// Resultados agrupados por CATALOGO, como no web: uma fileira por catalogo que
// teve pelo menos um titulo casando. Guardamos indices do catalogo global.
static struct {
  const char *titulo;      // nome do catalogo ("Top 100 Today - Filme")
  const char *origem;      // "from <addon>"; vazio quando nao se sabe
  int itens[BU_MAX_POR_FIL];
  int n;
  int melhor;              // 1 = a entrada do MELHOR RESULTADO (1 item, tile grande)
  int pessoas;             // 1 = fileira de PESSOAS: itens[] indexa pess[], nao o catalogo
} fil[BU_MAX_FILEIRAS];
// PESSOAS: atores e diretores que casam com a consulta. O elenco dos titulos ja
// carregados entra primeiro; o TMDB (spotpessoa.h, a mesma busca do Spotlight)
// completa quando a resposta chega. Abrir uma pessoa devolve o MESMO pedido que
// o Spotlight devolve (SpotPedido), e o app abre a filmografia pelo mesmo caminho.
#define BU_MAX_PESS 8
static struct {
  long tmdb, tituloTmdb;
  char tituloTipo[8];
  int  ref2;               // indice de catalogo de onde veio do elenco; -1 = TMDB
  char nome[96];
  char foto[200];
  char conhecido[200];     // "Duna · Wolverine": a linha de baixo do cartao (TV)
} pess[BU_MAX_PESS];
static int nPess = 0;
static unsigned gerPessoa = 0;
// 1 = campo vazio (ou 1 letra): fil[] guarda SUGESTOES (Populares), nao
// resultados. Os dois usam a mesma maquina de foco, rolagem e abertura.
static int sugestao = 0;
// Altura que o bloco de buscas recentes ocupa acima das sugestoes (preenchida
// pelo desenho, lida pela rolagem).
static float sugDesloc = 0.0f;
static int   pedidoPessoa = 0;
static SpotPedido pedidoP;
static int nFil = 0;
static int sair = 0;
static int pediuRelogio;
static int pedido = -1;             // indice de catalogo escolhido, -1 = nenhum
static float animTecla[BU_KB_MAX_FIL + 1][KBB_COLS_MAX];
static float animRes[BU_MAX_FILEIRAS][BU_MAX_POR_FIL];
static NvMola movRes[BU_MAX_FILEIRAS][BU_MAX_POR_FIL], movTecla[9][KBB_COLS_MAX], movRec[24];
static MotFoco motTecla, motRes, motRec;   // guia de docs/motion: motbusca.h
// TV, com texto no campo e nada para mostrar: `buscandoTela` = a resposta ainda vem
// (esqueleto); `nada` = veio vazia (aviso, pesquisas recentes e Populares).
static int nada, buscandoTela;
// O AVISO no alto da coluna: nada encontrado ou o que o microfone disse. O conteudo
// desce `avDesce` para ele caber.
static struct { char t1[192], t2[224]; int grande; NvMola a; float h; } buAv;
static NvMola avDesce;
static MotTexto motConvite;
static DcPainel dcBu;   // o celular pareado no lugar da grade (digitarcel.h)
// Arte chegando e luz do foco, as mesmas da home (revela.h).
static RevelaArte  revRes[BU_MAX_FILEIRAS][BU_MAX_POR_FIL];
static RevelaVarre revVarre = { -1, 0, 0 };
// ONDA das fileiras de resultado (revela.h). Uma fileira entra UMA vez, na
// primeira vez que aparece para a consulta: a identidade e titulo + origem,
// entao a letra digitada que so refina uma fileira que ja estava na tela nao a
// faz entrar de novo — so a fileira nova (um addon que respondeu agora) entra.
static char   filChave[BU_MAX_FILEIRAS][96];
static int    filNova[BU_MAX_FILEIRAS];
static Uint32 filEntraEm[BU_MAX_FILEIRAS];
static float scrollY = 0.0f, scrollAlvo = 0.0f;
static float scrollX[BU_MAX_FILEIRAS];
#ifdef NV_TOUCH_UI
static int toqueLivreY, toqueLivreX[BU_MAX_FILEIRAS], toqueFileira = -1;
static void toqueBuscaLimpar(void) {
  toqueLivreY = 0; toqueFileira = -1;
  memset(toqueLivreX, 0, sizeof toqueLivreX);
}
static void toqueBuscaRetomarFoco(void);
#ifdef NV_TOUCH_UI
static int retTec;
static int retFiltro;
#endif
#endif
// Velocidade da mola de 2a ordem da rolagem (anim_mola2): partida macia e
// cauda exponencial, a MESMA curva que a home mede. A de 1a ordem que estava
// aqui partia na velocidade maxima e o primeiro quadro ja saltava 12%.
static float velY = 0.0f, velX[BU_MAX_FILEIRAS], alvoFilX[BU_MAX_FILEIRAS];
static float animCampo = 0.0f;
static HomeItem itemFoco;
static int   temItemFoco = 0;
// SEGURAR OK NUM RESULTADO = o menu do cartaz (ctxlista.h). So titulo: a
// fileira de pessoas abre a filmografia, que nao tem menu.
static CtxHold holdRes;

// Buscas recentes. focoRec vai de 0 a n (n = o "Limpar"). recRect/recLin sao
// preenchidos pelo DESENHO (a largura de cada pilula depende do texto
// rasterizado) e lidos pela navegacao: cima/baixo procuram a pilula de x mais
// proximo na linha vizinha, e isso so se sabe com a geometria real.
static int     focoRec = 0;
static float   animRec[BU_REC_ITENS];
static GfxRect recRect[BU_REC_ITENS];
static int     recLin[BU_REC_ITENS];
static int     nRecLayout = 0;
// Pressao longa na pilula: o tempo corre do KEYDOWN e a remocao DISPARA em
// busca_atualizar ao cruzar NV_HOLD_MS, com o dedo ainda no botao — como no
// guia (guia.c). Esperar o KEYUP deixaria o dono segurando sem saber se ja
// pode soltar. okLongo faz o KEYUP daquela pressao nao virar tambem um OK
// curto.
static int     okPress = 0, okLongo = 0;
static Uint32  okDesde = 0;
// Foco na barra: 0 = teclado, 1 = campo, 2 = Falar (estes dois so com sistexto),
// 3 = Digitar pelo celular (celbotao.h, onde ha servidor).
static int     campoFoco = 0;
static float   animFocoCampo = 0.0f, animMic = 0.0f, animCel = 0.0f;

// Minusculas como no aparelho: o campo mostra o que foi digitado, e uma consulta
// em caixa alta le como grito. A comparacao ignora caixa de qualquer forma.
//
// O ALFABETO MORA EM teclado.c desde que a modal de digitacao existe. Ele
// estava escrito aqui, e este arquivo era a referencia que o servidor de
// recomendacoes cita para dizer que o codigo de pareamento e `a-z0-9`
// (servidor/recomendacoes/src/index.js) — com duas copias, a segunda a ganhar
// uma letra deixaria um codigo indigitavel numa das duas telas.

// LAYOUTS DO TECLADO DA TELA. O latino (a-z0-9) e o de sempre; o cirilico
// (russo + ucraniano) existe porque a pessoa que tem um addon de metadados em
// russo ou ucraniano e um teclado so de a-z nao tinha como escrever o nome que
// o addon conhece (#176: "para achar um filme romeno preciso do nome em
// ingles"). O arabe (#1288) atende quem busca titulo nessa escrita sem sair
// para o teclado do sistema. A tecla de layout fica sempre disponivel e troca
// em ciclo; com metadados em cirilico, esse layout continua sendo o primeiro
// depois do latino, como antes. As teclas moram em kbTeclas como UTF-8, uma por casa.
#define BU_KB_MAX_TECLAS (BU_KB_MAX_FIL * 6)
static int  layoutKb = KB_LAYOUT_LATINO;
static char kbTeclas[BU_KB_MAX_TECLAS][5];
static int  kbN;                           // teclas de letra do layout ativo
static int  kbCols = 6;                    // letras por fileira
static float kbLimparW;                    // largura da palavra "limpar" (medida no desenho)
static int  kbFil = 6;                     // fileiras de letra do layout ativo
static int  pagSim;                        // 1 = pagina de acentos e sinais (?!#)
static int  KB_COLUNAS[BU_KB_MAX_FIL + 1] = { 6, 6, 6, 6, 6, 6, 3 };
static float buResY(void) {
  if (BU_DESKTOP) return 520.0f/3;   // below the typed field
  if (buResultadosPagina()) return buTopoEsq();
  if (buTecladoNativo() || buCampoTopo()) return buTopoEsq() + BU_CAMPO_H + 44.0f;
  if (!buRetrato()) return ANC(64.0f);
  return BU_KB_Y + 2.0f * BU_KB_PAD + (kbFil + 1) * BU_TECLA_W
       + kbFil * BU_TECLA_GAP + 92.0f;
}

// Separa `texto` (UTF-8) em teclas de uma casa cada.
static void kbCarregar(const char *texto) {
  const unsigned char *p = (const unsigned char *)texto;
  kbN = 0;
  while (*p && kbN < BU_KB_MAX_TECLAS) {
    int len = *p < 0x80 ? 1 : (*p >= 0xF0 ? 4 : (*p >= 0xE0 ? 3 : 2)), i;
    for (i = 0; i < len; i++) kbTeclas[kbN][i] = (char)p[i];
    kbTeclas[kbN][len] = 0;
    kbN++;
    p += len;
  }
}

// Monta teclas e colunas do layout ativo.
static void kbMontar(void) {
  int r, resto;
  kbCarregar(pagSim ? SIMBOLOS : kbb_texto(layoutKb));
  kbCols = layout_tv_ativo() ? kbb_colunas(layoutKb, pagSim) : 6;
  kbFil = (kbN + BU_KB_COLS - 1) / BU_KB_COLS;
  resto = kbN - (kbFil - 1) * BU_KB_COLS;
  for (r = 0; r < kbFil; r++) KB_COLUNAS[r] = (r == kbFil - 1) ? resto : BU_KB_COLS;
  KB_COLUNAS[kbFil] = pagSim ? 4 : 5;
}

// Sentinela forte de uma direcao so, ausente do texto, para achar onde o
// caractere inserido no cursor apareceria na linha visual. Mede-se o prefixo
// visual antes dele: a proxima letra nasce nesse ponto tanto em LTR quanto em RTL.
typedef struct { char texto[5]; char formas[5][5]; int nFormas; } SentinelaIns;

static int cpUtf8(unsigned cp, char out[5]) {
  int n = cp < 0x80 ? 1 : cp < 0x800 ? 2 : 3;
  if (n == 1) out[0] = (char)cp;
  else if (n == 2) { out[0] = (char)(0xC0 | (cp >> 6)); out[1] = (char)(0x80 | (cp & 0x3F)); }
  else { out[0] = (char)(0xE0 | (cp >> 12)); out[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); out[2] = (char)(0x80 | (cp & 0x3F)); }
  out[n] = 0;
  return n;
}

static int textoTemCp(const char *s, unsigned cp) {
  char u[5];
  cpUtf8(cp, u);
  return strstr(s, u) != NULL;
}

static int sentinelaInsercao(const char *s, int rtl, SentinelaIns *out) {
  memset(out, 0, sizeof *out);
  if (rtl) {
    // Letras arabes/persas de juncao dupla fora do teclado da tela. Assim a
    // sentinela provoca o mesmo shaping contextual que a proxima letra arabe;
    // procuramos depois a base e as quatro formas possiveis.
    static const unsigned cand[][5] = {
      { 0x067E, 0xFB56, 0xFB57, 0xFB58, 0xFB59 },
      { 0x0686, 0xFB7A, 0xFB7B, 0xFB7C, 0xFB7D },
      { 0x06A9, 0xFB8E, 0xFB8F, 0xFB90, 0xFB91 },
      { 0x06AF, 0xFB92, 0xFB93, 0xFB94, 0xFB95 },
      { 0x06CC, 0xFBFC, 0xFBFD, 0xFBFE, 0xFBFF }
    };
    size_t i;
    int j, livre;
    for (i = 0; i < sizeof cand / sizeof cand[0]; i++) {
      livre = 1;
      for (j = 0; j < 5; j++) livre &= !textoTemCp(s, cand[i][j]);
      if (!livre) continue;
      cpUtf8(cand[i][0], out->texto);
      for (j = 0; j < 5; j++) cpUtf8(cand[i][j], out->formas[j]);
      out->nFormas = 5;
      return 1;
    }
    return 0;
  }
  // 52 letras ASCII fortes L; o campo inteiro nao consegue conter todas.
  { static const char letras[] = "QqJjXxZzKkWwVvYyGgBbDdFfHhLlMmNnPpRrSsTtCcAaEeIiOoUu";
    const char *p;
    for (p = letras; *p; p++) {
      char c[2] = { *p, 0 };
      if (!strstr(s, c)) {
        out->texto[0] = *p; out->texto[1] = 0;
        memcpy(out->formas[0], out->texto, 2);
        out->nFormas = 1;
        return 1;
      }
    } }
  return 0;
}

// Direcao da proxima digitacao. O teclado do app sabe o alfabeto escolhido;
// o teclado da Samsung nao informa, entao usa o nivel bidi do caractere
// seguinte (ou, no fim, do anterior) como aproximacao local — sem tentar
// adivinhar o idioma inteiro do campo.
static int campoInsercaoRtl(const char *s, int cur) {
  enum { CM_MAX = 64 };
  int nivel[CM_MAX], ord[CM_MAX];
  int n = bidi_ordem_visual_utf8(s, ord, nivel, CM_MAX);
  if (buCursorApp()) return layoutKb == KB_LAYOUT_ARABE;
  if (n <= 0) return 0;
  if (cur < 0) cur = n;
  if (cur > n) cur = n;
  if (cur < n) return nivel[cur] & 1;
  if (cur > 0) return nivel[cur - 1] & 1;
  return 0;
}

static int campoInsercaoVisualRtl(const char *s, int cur);

// X visual do ponto de insercao em texto com Arabe. A consulta continua em
// ordem logica; so a posicao desenhada do cursor usa uma copia com sentinela.
static float campoCursorRtlX(TxtEstilo estilo, float tx, int cur, int *ok) {
  char com[BU_MAX_CONSULTA + 8], vis[1600], antes[1600];
  SentinelaIns sent;
  const char *pos = NULL;
  size_t n = strlen(consulta), b = busca_byte_cursor(consulta, cur), sn, pb;
  int i;
  *ok = 0;
  if (!sentinelaInsercao(consulta, campoInsercaoVisualRtl(consulta, cur), &sent)) return tx;
  sn = strlen(sent.texto);
  if (b > n || n + sn + 1 > sizeof com) return tx;
  memcpy(com, consulta, b);
  memcpy(com + b, sent.texto, sn);
  memcpy(com + b + sn, consulta + b, n - b + 1);
  if (txt_visual_da_linha(txt_fonte_interface(), estilo, com, vis, sizeof vis, NULL) < 0) return tx;
  for (i = 0; i < sent.nFormas && !pos; i++) pos = strstr(vis, sent.formas[i]);
  if (!pos) return tx;
  pb = (size_t)(pos - vis);
  if (pb >= sizeof antes) return tx;
  memcpy(antes, vis, pb);
  antes[pb] = 0;
  *ok = 1;
  return tx + (float)txt_largura_visual_bruta(estilo, antes) + 1.0f;
}

// Posicao horizontal relativa de cada limite logico. Sem Arabe e o prefixo
// logico de sempre; com Arabe passa pela sentinela visual acima.
static float campoCursorPosicaoX(TxtEstilo estilo, int cur) {
  int ok = 0;
  if (bidi_tem_arabe(consulta)) {
    float x = campoCursorRtlX(estilo, 0.0f, cur, &ok);
    if (ok) return x;
  }
  { char antes[BU_MAX_CONSULTA * 2];
    size_t b = busca_byte_cursor(consulta, cur);
    if (b >= sizeof antes) return 0.0f;
    memcpy(antes, consulta, b);
    antes[b] = 0;
    return (float)txt_largura_familia(estilo, antes, txt_fonte_interface()) + 1.0f;
  }
}

// ORDEM VISUAL do cursor, nao da consulta. O texto continua logico; aqui so
// montamos a sequencia de limites que as setas atravessam, usando exatamente a
// ordenacao simplificada de bidi.c. Empates de direcao entram como duas
// posicoes consecutivas, e cursorVisual guarda qual delas esta ativa — por isso
// a fronteira latino/arabe pode ser cruzada nos dois sentidos sem pular nem
// repetir um limite.
static void campoSeqInsere(int *seq, int *dirs, int *m, int cap, int v, int dir) {
  if (*m < cap && (*m == 0 || seq[*m - 1] != v)) {
    seq[*m] = v;
    if (dirs) dirs[*m] = dir;
    (*m)++;
  }
}
// Preenche seq com os limites logicos em ordem visual. Devolve o comprimento,
// ou 0 para usar a navegacao logica simples de sempre.
static int campoCursorSequenciaEx(const char *s, int *seq, int *dirs, int cap) {
  enum { CM_MAX = 64 };
  int nivel[CM_MAX], ord[CM_MAX];
  int n, i, m = 0;
  n = bidi_ordem_visual_utf8(s, ord, nivel, CM_MAX);
  if (n <= 0 || cap < 2 * n + 1) return 0;
  for (i = 0; i < n; i++) {
    int c = ord[i], rtl = nivel[c] & 1;
    campoSeqInsere(seq, dirs, &m, cap, rtl ? c + 1 : c, rtl);
    campoSeqInsere(seq, dirs, &m, cap, rtl ? c : c + 1, rtl);
  }
  return m;
}
static int campoCursorSequencia(const char *s, int *seq, int cap) {
  return campoCursorSequenciaEx(s, seq, NULL, cap);
}
static int cursorVisual = -1;
static void campoCursorTocou(void) { cursorVisual = -1; }
// Na fronteira visual ha dois lugares para o MESMO limite logico. Quando a
// navegacao guardou qual deles esta ativo, a direcao do glifo visualmente
// encostado naquela ocorrencia decide a forma da sentinela; sem esse estado
// vale a direcao da proxima digitacao.
static int campoInsercaoVisualRtl(const char *s, int cur) {
  int seq[130], dirs[130];
  int nseq = campoCursorSequenciaEx(s, seq, dirs,
                                    (int)(sizeof seq / sizeof seq[0]));
  if (nseq && cursorVisual >= 0 && cursorVisual < nseq && seq[cursorVisual] == cur)
    return dirs[cursorVisual];
  return campoInsercaoRtl(s, cur);
}
static int campoCursorMover(TxtEstilo estilo, int d) {
  int total, cur, seq[130], nseq, i, achou = -1, preferido, novo;
  (void)estilo;
  if (!bidi_tem_arabe(consulta)) return busca_cursor_mover(consulta, &cursorApp, d);
  total = busca_codepoints(consulta);
  cur = cursorApp < 0 || cursorApp > total ? total : cursorApp;
  nseq = campoCursorSequencia(consulta, seq, (int)(sizeof seq / sizeof seq[0]));
  if (!nseq) return busca_cursor_mover(consulta, &cursorApp, d);
  if (cursorVisual >= 0 && cursorVisual < nseq && seq[cursorVisual] == cur) achou = cursorVisual;
  if (achou < 0) {
    preferido = d < 0 ? 1 : 0;
    for (i = 0; i < nseq; i++) if (seq[i] == cur) {
      if (!preferido) { achou = i; break; }
      achou = i;
    }
  }
  if (achou < 0) return 0;
  novo = achou + (d < 0 ? -1 : 1);
  if (novo < 0 || novo >= nseq) return 0;
  cursorVisual = novo;
  cur = seq[novo];
  cursorApp = cur >= total ? -1 : cur;
  return 1;
}

// --- Normalizacao -----------------------------------------------------------
// Vive em buscanorm.c (testada sozinha). Aqui so o nome curto.
#define normalizar busca_normalizar

// --- Pessoas e sugestoes -------------------------------------------------------
// O nome casa quando a consulta e o inicio do nome ou de alguma palavra dele
// (nome ou sobrenome), como o Spotlight. Os dois ja vem normalizados.
static int nomeCasa(const char *nome, const char *alvo) {
  const char *p;
  size_t n = strlen(alvo);
  if (!n) return 0;
  if (!strncmp(nome, alvo, n)) return 1;
  for (p = nome; (p = strstr(p, alvo)) != NULL; p++)
    if (p > nome && (p[-1] == ' ' || p[-1] == '-' || p[-1] == ':')) return 1;
  return 0;
}

static int pessoaJa(long tmdb) {
  for (int i = 0; i < nPess; i++) if (pess[i].tmdb == tmdb) return 1;
  return 0;
}

static void pessoaAcrescentar(long tmdb, const char *nome, const char *foto, int ref2,
                              long tituloTmdb, const char *tituloTipo) {
  if (nPess >= BU_MAX_PESS) return;
  pess[nPess].tmdb = tmdb;
  pess[nPess].tituloTmdb = tituloTmdb;
  snprintf(pess[nPess].tituloTipo, sizeof pess[nPess].tituloTipo, "%s", tituloTipo ? tituloTipo : "");
  pess[nPess].ref2 = ref2;
  snprintf(pess[nPess].nome, sizeof pess[nPess].nome, "%s", nome);
  snprintf(pess[nPess].foto, sizeof pess[nPess].foto, "%s", foto ? foto : "");
  pess[nPess].conhecido[0] = 0;
  nPess++;
}

// Quem casa: primeiro o elenco dos titulos que ja estao no catalogo (abre na
// hora), depois o TMDB na ordem de popularidade dele (spotpessoa.h). Sem
// resposta ainda (debounce, rede) ficam so as do elenco, e a fileira se refaz
// quando a resposta chega (busca_atualizar vigia spotpessoa_geracao).
static void montarPessoas(const char *alvo) {
  int n = cat_n(), i, j, deElenco = 0;
  char nome[160];
  nPess = 0;
  for (i = 0; i < n && deElenco < (BU_DESKTOP ? BU_MAX_PESS : 4); i++) {
    const CatItem *ci = cat_item(i);
    if (!ci || ci->nElenco <= 0) continue;
    for (j = 0; j < ci->nElenco && deElenco < (BU_DESKTOP ? BU_MAX_PESS : 4); j++) {
      if (ci->elenco[j].tmdb <= 0 || !ci->elenco[j].nome[0] || pessoaJa(ci->elenco[j].tmdb)) continue;
      busca_normalizar(ci->elenco[j].nome, nome, sizeof nome);
      if (!nomeCasa(nome, alvo)) continue;
      pessoaAcrescentar(ci->elenco[j].tmdb, ci->elenco[j].nome, ci->elenco[j].foto, i, 0, NULL);
      deElenco++;
    }
  }
  if (layout_tv_ativo())
    for (i = 0; i < nPess; i++) {
      const CatItem *ci = cat_item(pess[i].ref2);
      if (ci) snprintf(pess[i].conhecido, sizeof pess[i].conhecido, "%s", ci->titulo);
    }
  { int nt = spotpessoa_n(consulta), exatas = 0;
    // O TMDB devolve nomes so parecidos ("silo" -> Shiloh): na TV eles ficam de
    // fora quando ha alguem com o termo no nome.
    if (layout_tv_ativo())
      for (i = 0; i < nt; i++) {
        SpotPessoa sp;
        if (!spotpessoa_item(consulta, i, &sp)) break;
        busca_normalizar(sp.nome, nome, sizeof nome);
        if (nomeCasa(nome, alvo)) exatas++;
        for (j = 0; j < nPess; j++) if (pess[j].tmdb == sp.tmdb) {
          if (sp.conhecido[0]) snprintf(pess[j].conhecido, sizeof pess[j].conhecido, "%s", sp.conhecido);
          if (!pess[j].foto[0]) snprintf(pess[j].foto, sizeof pess[j].foto, "%s", sp.foto);
        }
      }
    if (layout_tv_ativo() && nPess) exatas++;
    for (i = 0; i < nt && nPess < SPP_MAX && nPess < BU_MAX_PESS; i++) {
      SpotPessoa sp;
      if (!spotpessoa_item(consulta, i, &sp)) break;
      if (pessoaJa(sp.tmdb)) continue;
      busca_normalizar(sp.nome, nome, sizeof nome);
      if (exatas && !nomeCasa(nome, alvo)) continue;
      pessoaAcrescentar(sp.tmdb, sp.nome, sp.foto, -1, sp.tituloTmdb, sp.tituloTipo);
      snprintf(pess[nPess - 1].conhecido, sizeof pess[0].conhecido, "%s", sp.conhecido);
    } }
}

// CAMPO VAZIO: nada de vazio no meio da tela. Os POPULARES sao as primeiras
// fileiras de filme/serie que o catalogo ja tem (as mesmas da home), com a
// mesma maquina dos resultados — foco, rolagem, abrir. A primeira leva o rotulo
// "Populares"; a segunda, o nome do proprio catalogo.
static void montarSugestoes(const SensePolitica *pol) {
  int nCat = cat_n_fileiras(), r;
  for (r = 0; r < nCat && nFil < 2; r++) {
    const CatFileira *cf = cat_fileira(r);
    int achou = 0, i;
    if (!cf || !cf->titulo[0] || !strcmp(cf->tipo, "channel") || !strcmp(cf->tipo, "tv") ||
        !strcmp(cf->tipo, "channels") || !strcmp(cf->tipo, "live") || !strcmp(cf->tipo, "iptv")) continue;
    for (i = 0; i < cf->n && achou < BU_MAX_POR_FIL; i++) {
      const CatItem *ci = cat_item(cf->ini + i);
      if (!ci || !perfil_regra_busca(ci->classificacao) || !ci->titulo[0] || (!ci->poster[0] && !ci->backdrop[0])) continue;
      if (pol && sensepolitica_permite && !sensepolitica_permite(pol, ci)) continue;
      if (!strcmp(ci->tipo, "channel")) continue;
      fil[nFil].itens[achou++] = cf->ini + i;
    }
    if (achou < 3) continue;
    fil[nFil].titulo = nFil == 0 ? i18n("Populares") : cf->titulo;
    fil[nFil].origem = NULL;
    fil[nFil].n = achou;
    fil[nFil].melhor = 0; fil[nFil].pessoas = 0;
    nFil++;
  }
}

// --- Filtro ------------------------------------------------------------------
// Uma fileira por CATALOGO, exatamente como o web monta `.search-results-row`.
// Antes isto era uma lista plana do acervo inteiro, o que perdia a informacao de
// ONDE cada resultado foi achado — e e essa informacao que o subtitulo "from
// <addon>" mostra.
// DEBOUNCE DA REDE (#368). Cada tecla chamava desc_buscar: geracao nova,
// contagens zeradas, TODOS os alvos (ate 16 + Nuvio) refeitos em 3 fios. Em TV
// antiga isso engasgava a digitacao. Agora refiltrar so ANOTA o termo; o pedido
// sai quando o texto assenta (BU_ESPERA_REDE_MS). O filtro LOCAL segue imediato.
#define BU_ESPERA_REDE_MS 300
#define BU_COALESCE_MS    150
static int    redeImediata;        // 1 = esta chamada dispara a rede sem esperar
static int    redePend;            // ha termo anotado e ainda nao disparado
static Uint32 redePendDesde;
static char   redePendTermo[BU_MAX_CONSULTA];
static char   redeDisparado[BU_MAX_CONSULTA];   // ultimo termo entregue a desc_buscar
// Fileiras de add-on do termo ANTERIOR, mantidas ate a 1a resposta do novo.
static struct { const char *titulo, *origem; int itens[BU_MAX_POR_FIL]; int n; } velho[BU_MAX_FILEIRAS];
static int    nVelho;
static Uint32 ultimoRefiltro;

// A TROCA DE RESULTADOS E UMA FUSAO. O que estava na tela fica por baixo e some
// enquanto o novo o cobre; sem isto cada letra apagava a coluna inteira e a onda
// partia do vazio. Mesmo desenho nos dois: a cena velha entra no lugar das
// globais so durante a sua passada (cenaVelha: sem alvo de ponteiro nem foco).
#define BU_FUSAO_VELHA_MS 170.0f
#define BU_FUSAO_NOVA_MS  230.0f
typedef struct {
  __typeof__(fil) fil;
  __typeof__(pess) pess;
  float scrollX[BU_MAX_FILEIRAS], scrollY, sugDesloc;
  int nFil, nPess, sugestao, recentes, vazioLongo, nada, buscando;
} BuCena;
static BuCena cenaAnt, cenaTroca;
static float fusaoMs = 1.0e6f;
static int cenaVelha, cenaVista;
static void cenaGuardar(BuCena *c) {
  memcpy(c->fil, fil, sizeof fil); memcpy(c->pess, pess, sizeof pess);
  memcpy(c->scrollX, scrollX, sizeof scrollX);
  c->scrollY = scrollY; c->sugDesloc = sugDesloc;
  c->nFil = nFil; c->nPess = nPess; c->sugestao = sugestao; c->nada = nada; c->buscando = buscandoTela;
}
static void cenaPor(const BuCena *c) {
  memcpy(fil, c->fil, sizeof fil); memcpy(pess, c->pess, sizeof pess);
  memcpy(scrollX, c->scrollX, sizeof scrollX);
  scrollY = c->scrollY; sugDesloc = c->sugDesloc;
  nFil = c->nFil; nPess = c->nPess; sugestao = c->sugestao; nada = c->nada; buscandoTela = c->buscando;
}
static int cenaIgual(const BuCena *c) {
  if (c->nFil != nFil || c->nPess != nPess || c->sugestao != sugestao ||
      c->nada != nada || c->buscando != buscandoTela) return 0;
  if (!nFil) return c->recentes == (nConsulta == 0) && c->vazioLongo == (nConsulta >= 2);
  for (int r = 0; r < nFil; r++)
    if (c->fil[r].n != fil[r].n || c->fil[r].melhor != fil[r].melhor || c->fil[r].pessoas != fil[r].pessoas ||
        memcmp(c->fil[r].itens, fil[r].itens, (size_t)fil[r].n * sizeof(int))) return 0;
  for (int i = 0; i < nPess; i++) if (strcmp(c->pess[i].nome, pess[i].nome)) return 0;
  return 1;
}

static void refiltrarCorpo(void);
static BuCena antes;       // a cena de antes do refiltrar corrente (com animRes/revRes dela)
static int refiltroMesma;  // 1 = o refiltrar corrente foi do mesmo texto (chegou resposta)
static void refiltrar(void) {
  int recAntes = cenaVista == 2, longoAntes = cenaVista == 3;
  cenaGuardar(&antes);
  antes.recentes = recAntes; antes.vazioLongo = longoAntes;
  refiltrarCorpo();
  if (!cenaVista || anim_politica_reduzida || cenaIgual(&antes)) return;
  // TV: resposta que chega para o MESMO texto so acrescenta. A fusao refazia a
  // coluna inteira, e o foco e as capas piscavam a cada addon.
  if (layout_tv_ativo() && refiltroMesma && antes.nFil && nFil) return;
  // No comeco de uma fusao o que se ve ainda e a cena velha: ela continua sendo.
  if (fusaoMs > BU_FUSAO_VELHA_MS * 0.5f) cenaAnt = antes;
  fusaoMs = 0.0f;
  if (antes.buscando) return;   // depois do esqueleto os resultados chegam em cascata
  for (int r = 0; r < nFil; r++) { filNova[r] = 0; filEntraEm[r] = 0; }
}
static void refiltrarJa(void) { redeImediata = 1; refiltrar(); redeImediata = 0; }

static void redeDisparar(void) {
  redePend = 0;
  snprintf(redeDisparado, sizeof redeDisparado, "%s", consulta);
  desc_buscar(consulta);
}

// ORDEM E ARTE COM O TMDB, as mesmas do Spotlight (spottitulo_*): dentro de cada
// fileira os titulos vao do mais provavel ao menos; a fileira do melhor de todos
// sobe, e dela sai o "Melhor resultado". O que nao tem o termo no nome e o TMDB
// nao conhece sai, se houver resultado de verdade.
#define BU_ARTES 160
static struct { int idx; char poster[128], fundo[128]; long tmdb; } buArtes[BU_ARTES];
static int buNArtes;
static int buArteIdx(int idx) {
  for (int i = 0; i < buNArtes; i++) if (buArtes[i].idx == idx) return i;
  return -1;
}
static const char *buPoster(int idx, const CatItem *ci) {
  int k = buArteIdx(idx);
  if (k < 0 || !buArtes[k].poster[0] || posterprov_addon_vence(ci->origem, ci->poster))
    return posterprov_card_addon(ci->origem, ci->imdb, ci->tmdb, ci->tipo, ci->poster);
  return posterprov_card_addon(ci->origem, ci->imdb, buArtes[k].tmdb, ci->tipo, buArtes[k].poster);
}
static void buOrdenar(const char *alvo) {
  static SpotTitulo t[SPT_MAX];
  int nt, r, i, j, melhorF = -1, melhorP = -1, bons = 0;
  int pont[BU_MAX_FILEIRAS][BU_MAX_POR_FIL];
  buNArtes = 0;
  if (!layout_tv_ativo() || (nt = spottitulo_lista(consulta, t, SPT_MAX)) <= 0) return;
  for (r = 0; r < nFil; r++)
    for (i = 0; i < fil[r].n; i++) {
      const CatItem *ci = cat_item(fil[r].itens[i]);
      char nome[320];
      int k = ci ? spottitulo_casa(t, nt, ci) : -1, p = 0;
      if (ci) {
        normalizar(ci->titulo, nome, sizeof nome);
        if (k >= 0 || spottitulo_nome(nome, alvo))
          p = spottitulo_placar(alvo, ci, k >= 0 ? &t[k] : NULL, ci->naLista || ci->progresso > 0);
      }
      if (k >= 0 && buNArtes < BU_ARTES && buArteIdx(fil[r].itens[i]) < 0) {
        buArtes[buNArtes].idx = fil[r].itens[i]; buArtes[buNArtes].tmdb = t[k].tmdb;
        buArtes[buNArtes].poster[0] = buArtes[buNArtes].fundo[0] = 0;
        if (t[k].poster[0]) snprintf(buArtes[buNArtes].poster, 128, "https://image.tmdb.org/t/p/w342%s", t[k].poster);
        if (t[k].fundo[0]) snprintf(buArtes[buNArtes].fundo, 128, "https://image.tmdb.org/t/p/w780%s", t[k].fundo);
        buNArtes++;
      }
      // insercao estavel: empate mantem a ordem do addon
      { int v = fil[r].itens[i];
        for (j = i; j > 0 && pont[r][j - 1] < p; j--) { pont[r][j] = pont[r][j - 1]; fil[r].itens[j] = fil[r].itens[j - 1]; }
        pont[r][j] = p; fil[r].itens[j] = v; }
      if (p > 0) bons++;
    }
  if (!bons) return;
  for (r = 0, j = 0; r < nFil; r++) {
    while (fil[r].n > 0 && pont[r][fil[r].n - 1] <= 0) fil[r].n--;
    if (!fil[r].n) continue;
    if (pont[r][0] > melhorP) { melhorP = pont[r][0]; melhorF = j; }
    if (j != r) fil[j] = fil[r];
    j++;
  }
  nFil = j;
  if (melhorF > 0) {
    typeof(fil[0]) x = fil[melhorF];
    memmove(&fil[1], &fil[0], sizeof fil[0] * (size_t)melhorF);
    fil[0] = x;
  }
}
// O FOCO ESTA NA LISTA: o que ja estava la fica onde estava e o novo entra no fim
// (da fileira ou da tela). Sem isto o cartao focado trocava de lugar a cada resposta.
static int filMesma(const typeof(fil[0]) *a, const typeof(fil[0]) *b) {
  return a->melhor == b->melhor && a->pessoas == b->pessoas &&
         !strcmp(a->titulo ? a->titulo : "", b->titulo ? b->titulo : "") &&
         !strcmp(a->origem ? a->origem : "", b->origem ? b->origem : "");
}
static int filTem(const typeof(fil[0]) *a, int idx) {
  for (int i = 0; i < a->n; i++) if (a->itens[i] == idx) return 1;
  return 0;
}
static void buEstabilizar(void) {
  static typeof(fil) novo;
  int usada[BU_MAX_FILEIRAS] = { 0 }, nn = nFil, melhor = -1, melhorNovo = -1, r = 0, j, k, i;
  memcpy(novo, fil, sizeof novo);
  for (j = 0; j < nn; j++) if (novo[j].melhor && novo[j].n) melhorNovo = novo[j].itens[0];
  for (k = 0; k < antes.nFil; k++) if (antes.fil[k].melhor && antes.fil[k].n)
    for (j = 0; j < nn; j++) if (!novo[j].pessoas && filTem(&novo[j], antes.fil[k].itens[0])) melhor = antes.fil[k].itens[0];
  if (melhor < 0) melhor = melhorNovo;
  for (k = 0; k < antes.nFil && r < BU_MAX_FILEIRAS; k++) {
    for (j = 0; j < nn; j++) if (!usada[j] && filMesma(&novo[j], &antes.fil[k])) break;
    if (j == nn) continue;
    usada[j] = 1;
    fil[r] = novo[j];
    if (novo[j].melhor) fil[r].itens[0] = melhor;
    else if (!novo[j].pessoas) {
      fil[r].n = 0;
      for (i = 0; i < antes.fil[k].n; i++) {
        int v = antes.fil[k].itens[i];
        if (v != melhor && (v == melhorNovo || filTem(&novo[j], v))) fil[r].itens[fil[r].n++] = v;
      }
      for (i = 0; i < novo[j].n && fil[r].n < BU_MAX_POR_FIL; i++)
        if (novo[j].itens[i] != melhor && !filTem(&fil[r], novo[j].itens[i])) fil[r].itens[fil[r].n++] = novo[j].itens[i];
      if (!fil[r].n) continue;
    }
    r++;
  }
  for (j = 0; j < nn && r < BU_MAX_FILEIRAS; j++) if (!usada[j]) fil[r++] = novo[j];
  nFil = r;
  // O melhor de agora saiu da fileira dele para o tile; como o tile nao troca, ele volta.
  if (melhorNovo >= 0 && melhorNovo != melhor) {
    int ha = 0, primeira = -1;
    for (r = 0; r < nFil; r++) if (!fil[r].pessoas && !fil[r].melhor) {
      if (primeira < 0) primeira = r;
      ha |= filTem(&fil[r], melhorNovo);
    }
    if (!ha && primeira >= 0 && fil[primeira].n < BU_MAX_POR_FIL) fil[primeira].itens[fil[primeira].n++] = melhorNovo;
  }
}
static int buBuscando(void) { return redePend || desc_buscando() || spotpessoa_vem(consulta); }
static void refiltrarCorpo(void) {
  char alvo[BU_MAX_CONSULTA * 2];
  SensePoliticaSnap pSnap;
  float focoAntes = 0.0f;
  int anterior = -1, mesmaConsulta = !strcmp(consultaFiltrada, consulta);
  int filAntes = focoRes.fileira, colAntes = focoRes.coluna;
  long pessoaAntes = 0;
  static float animAntes[BU_MAX_FILEIRAS][BU_MAX_POR_FIL];
  static RevelaArte revAntes[BU_MAX_FILEIRAS][BU_MAX_POR_FIL];
  memcpy(animAntes, animRes, sizeof animAntes); memcpy(revAntes, revRes, sizeof revAntes);
  refiltroMesma = mesmaConsulta;
  if (mesmaConsulta && painel == 1 && filAntes < nFil && fil[filAntes].pessoas && colAntes < fil[filAntes].n)
    pessoaAntes = pess[fil[filAntes].itens[colAntes]].tmdb;
  memset(&pSnap, 0, sizeof pSnap);
  if (sensepolitica_atual) sensepolitica_atual(&pSnap);
  if (farol_selo) {
    unsigned sl = farol_selo();
    if (sl != seloBuscaVisto) { seloBuscaVisto = sl; nVelho = 0; }
  }
  if (mesmaConsulta && painel == 1 && focoRes.fileira < nFil && !fil[focoRes.fileira].pessoas &&
      focoRes.coluna < fil[focoRes.fileira].n)
    { anterior = fil[focoRes.fileira].itens[focoRes.coluna]; focoAntes = animRes[focoRes.fileira][focoRes.coluna]; }
  snprintf(consultaFiltrada, sizeof consultaFiltrada, "%s", consulta);
  normalizar(consulta, alvo, sizeof alvo);
  nFil = 0; nPess = 0; nada = buscandoTela = 0;
  // Menos de 2 caracteres = estado vazio, como o web ("Digite ao menos 2
  // caracteres"). Buscar com uma letra devolve o acervo inteiro e nao ajuda.
  // Em vez do vazio, as SUGESTOES (Populares). So derruba o painel de
  // RESULTADOS: o de buscas recentes vive justamente com o campo vazio.
  if (busca_codepoints(alvo) < 2) {
    if (painel == 1 && !sugestao) painel = 0;
    sugestao = 1;
    redePend = 0; nVelho = 0; redeDisparado[0] = 0;
    montarSugestoes(&pSnap.pol);
    goto montado;
  }
  sugestao = 0;
  spotpessoa_pedir(consulta, SDL_GetTicks());
  gerPessoa = spotpessoa_geracao();

  // BUSCA NA REDE. A tela so filtrava o que ja estava em memoria — as ~12
  // primeiras linhas de cada catalogo da home — entao qualquer titulo fora
  // disso simplesmente nao existia para a busca. Dispara e volta na hora; o
  // resultado aparece sozinho quando chegar, porque refiltrar roda a cada
  // tecla e desc_busca_n so responde para o termo corrente.
  // O TERMO QUE VAI AOS ADDONS E O QUE A PESSOA ESCREVEU (#176), nao o dobrado.
  // `alvo` e a forma sem acento e sem caixa, boa para o filtro LOCAL; mandada a
  // um addon localizado ela perde justamente o que ele indexa ("Ștefan",
  // "Друзья"). O addon faz o seu proprio casamento.
  if (!strcmp(consulta, redeDisparado)) { redePend = 0; desc_buscar(consulta); }   // mesmo termo: so confere o interruptor
  else if (redeImediata) redeDisparar();
  else {
    // O relogio so recomeca quando o TEXTO muda; uma resposta que refaz a tela
    // com o mesmo texto nao pode adiar o pedido.
    if (!redePend || strcmp(consulta, redePendTermo)) {
      redePendDesde = SDL_GetTicks();
      snprintf(redePendTermo, sizeof redePendTermo, "%s", consulta);
    }
    redePend = 1;
  }

  // UMA FILEIRA POR CATALOGO CONSULTADO, com a origem embaixo — igual ao web,
  // que monta uma `.search-results-row` por catalogo em vez de uma lista unica.
  //
  // Antes so o Cinemeta era consultado e tudo caia numa fileira "Resultados da
  // busca". Com dez alvos numa lista so o dono nao tinha como saber de onde
  // veio nada, e os resultados do addon lento pareciam nunca chegar (chegavam;
  // ficavam no fim de uma fileira de 12 que ja estava cheia de Cinemeta).
  //
  // Os itens entram no catalogo global via cat_acrescentar_lote porque a tela
  // abre titulo por INDICE de catalogo — um resultado que vivesse so aqui nao
  // seria abrivel.
  // #311: o catalogo do Nuvio pode ir para o FIM dos alvos (passo 1) ou nem ser
  // consultado (desc_busca_*); o Continuar assistindo, que vem das fileiras
  // locais abaixo, nao muda de lugar. A "fonte" sob o grupo some com o ajuste
  // ou quando so ha uma fonte de busca ativa.
  // UM cat_acrescentar_lote POR refiltrar (#368): cada chamada copia o catalogo
  // inteiro (CatItem = 16 KB) sob trava, no fio de desenho. Antes era um por
  // alvo com titulo novo. Fase A monta as fileiras e junta os novos de TODOS os
  // alvos (marcador -(k+2) em itens[]); fase B acrescenta de uma vez e resolve.
  { int alvoIdx, passo, nAlvos = desc_busca_n_alvos();
    // So os alvos remotos acrescentam itens neste lote. As fileiras locais
    // usam indices existentes: nao reservar 32 fileiras de CatItem para elas.
    int capNovos = (nAlvos < BU_MAX_FILEIRAS ? nAlvos : BU_MAX_FILEIRAS) * BU_MAX_POR_FIL;
    int nuvioDepois = ajustes_busca_nuvio() == 1;
    int mostraFonte = ajustes_busca_origem() && desc_busca_n_fontes() > 1;
    int chegou = desc_busca_chegou(consulta);
    int fil0 = nFil, nNovos = 0, k;
    CatItem *novos = NULL;
    int *idxNovos = NULL;
    for (passo = 0; passo < (nuvioDepois ? 2 : 1); passo++)
     for (alvoIdx = 0; alvoIdx < nAlvos && nFil < BU_MAX_FILEIRAS; alvoIdx++) {
      int nRem = desc_busca_alvo_n(alvoIdx, consulta), i, achou = 0;
      if (nRem <= 0) continue;
      if (nuvioDepois && (desc_busca_alvo_nuvio(alvoIdx) != 0) != (passo == 1)) continue;
      for (i = 0; i < nRem && achou < BU_MAX_POR_FIL; i++) {
        CatItem it;
        int idx;
        if (!desc_busca_alvo_item(alvoIdx, i, &it) || !perfil_regra_busca(it.classificacao)) continue;
        if (sensepolitica_permite && !sensepolitica_permite(&pSnap.pol, &it)) continue;
        idx = it.imdb[0] ? cat_indice_por_imdb(it.imdb) : -1;
        if (idx < 0 && it.imdb[0]) {   // ja juntado por outro alvo neste refiltrar?
          for (k = 0; k < nNovos; k++)
            if (!strcmp(novos[k].imdb, it.imdb)) { idx = -(k + 2); break; }
        }
        if (idx >= 0 || idx <= -2) {
          fil[nFil].itens[achou++] = idx;
        } else {
          if (!novos) {
            novos = malloc(sizeof(CatItem) * (size_t)capNovos);
            idxNovos = malloc(sizeof(int) * (size_t)capNovos);
            if (!novos || !idxNovos) { free(novos); free(idxNovos); novos = NULL; idxNovos = NULL; break; }
          }
          if (nNovos >= capNovos) break;
          novos[nNovos] = it;
          fil[nFil].itens[achou++] = -(nNovos + 2);
          nNovos++;
        }
      }
      if (achou > 0) {
        fil[nFil].titulo = desc_busca_alvo_titulo(alvoIdx);
        fil[nFil].origem = mostraFonte ? desc_busca_alvo_addon(alvoIdx) : NULL;
        fil[nFil].n = achou;
        nFil++;
      }
    }
    if (nNovos > 0) {
      int entraram = cat_acrescentar_lote(novos, nNovos, idxNovos);
      for (k = fil0; k < nFil; k++) {
        int r, w = 0;
        for (r = 0; r < fil[k].n; r++) {
          int v = fil[k].itens[r];
          if (v <= -2) { int q = -v - 2; v = q < entraram ? idxNovos[q] : -1; }
          // Os que nao couberam (catalogo no teto) saem COMPACTADOS: buraco no
          // meio apontaria o card para o item errado.
          if (v >= 0) fil[k].itens[w++] = v;
        }
        fil[k].n = w;
      }
      { int w = fil0;
        for (k = fil0; k < nFil; k++) if (fil[k].n > 0) { if (w != k) fil[w] = fil[k]; w++; }
        nFil = w; }
    }
    free(novos); free(idxNovos);
    // SEM PISCAR: ate a 1a resposta do termo novo, as fileiras do termo anterior
    // ficam. Com resposta (mesmo vazia), so o que e do termo corrente.
    if (chegou) {
      nVelho = 0;
      for (k = fil0; k < nFil && nVelho < BU_MAX_FILEIRAS; k++, nVelho++) {
        velho[nVelho].titulo = fil[k].titulo; velho[nVelho].origem = fil[k].origem;
        velho[nVelho].n = fil[k].n;
        memcpy(velho[nVelho].itens, fil[k].itens, sizeof velho[nVelho].itens);
      }
    } else if (nFil == fil0) {
      for (k = 0; k < nVelho && nFil < BU_MAX_FILEIRAS; k++) {
        int m, w = 0;
        for (m = 0; m < velho[k].n && w < BU_MAX_POR_FIL; m++) {
          const CatItem *cv = cat_item(velho[k].itens[m]);
          if (!cv) continue;
          if (sensepolitica_permite && !sensepolitica_permite(&pSnap.pol, cv)) continue;
          fil[nFil].itens[w++] = velho[k].itens[m];
        }
        if (w > 0) {
          fil[nFil].titulo = velho[k].titulo; fil[nFil].origem = velho[k].origem;
          fil[nFil].n = w;
          nFil++;
        }
      }
    }
  }

  int nCat = cat_n_fileiras();
  for (int r = 0; r < nCat && nFil < BU_MAX_FILEIRAS; r++) {
    const CatFileira *cf = cat_fileira(r);
    if (!cf) break;
    if (desc_busca_base_oculta(cf->base)) continue;   // "Buscar no Cinemeta" desligado
    int achou = 0;
    for (int i = 0; i < cf->n && achou < BU_MAX_POR_FIL; i++) {
      const CatItem *ci = cat_item(cf->ini + i);
      if (!ci || !perfil_regra_busca(ci->classificacao)) continue;
      if (sensepolitica_permite && !sensepolitica_permite(&pSnap.pol, ci)) continue;
      char titulo[320];
      normalizar(ci->titulo, titulo, sizeof titulo);
      if (strstr(titulo, alvo)) fil[nFil].itens[achou++] = cf->ini + i;
    }
    if (!achou) continue;
    fil[nFil].titulo = cf->titulo;
    // `catalogAddonNameEnabled` decide a linha "de <addon>" sob o titulo da
    // fileira. O dado NAO existe deste lado: `CatFileira` guarda chave, titulo,
    // tipo e a janela no vetor — o nome do addon fica em addons.c e a fileira
    // nao o carrega. Ate descoberta.c passar esse campo adiante, a linha nao e
    // desenhada; escrever o TIPO ("movie") no lugar seria pior que a ausencia,
    // porque leria como se fosse a origem.
    fil[nFil].origem = NULL;
    fil[nFil].n = achou;
    nFil++;
  }

  // O MELHOR RESULTADO (mockup): o primeiro titulo da primeira fileira sai dela
  // e vira uma entrada propria, de um item, desenhada como o tile grande. Foco,
  // abertura e onda tratam essa entrada como qualquer fileira.
  buOrdenar(alvo);
  for (int i = 0; i < nFil; i++) { fil[i].melhor = 0; fil[i].pessoas = 0; }
  if (nFil > 0 && nFil < BU_MAX_FILEIRAS && fil[0].n > 0) {
    int melhorIdx = fil[0].itens[0];
    memmove(&fil[1], &fil[0], (size_t)nFil * sizeof fil[0]);
    nFil++;
    fil[0].titulo = NULL; fil[0].origem = NULL;
    fil[0].itens[0] = melhorIdx; fil[0].n = 1; fil[0].melhor = 1;
    if (!BU_DESKTOP) {
      memmove(&fil[1].itens[0], &fil[1].itens[1], (size_t)(fil[1].n - 1) * sizeof(int));
      if (--fil[1].n == 0) { memmove(&fil[1], &fil[2], (size_t)(nFil - 2) * sizeof fil[0]); nFil--; }
    }
  }

  // PESSOAS (mockup): a fileira entra logo depois da primeira de titulos.
  montarPessoas(alvo);
  if (nPess > 0 && nFil < BU_MAX_FILEIRAS) {
    int pos = nFil < (fil[0].melhor ? 2 : 1) ? nFil : (fil[0].melhor ? 2 : 1);
    if (nFil == 0) pos = 0;
    memmove(&fil[pos + 1], &fil[pos], (size_t)(nFil - pos) * sizeof fil[0]);
    nFil++;
    memset(&fil[pos], 0, sizeof fil[pos]);
    fil[pos].titulo = i18n("Pessoas");
    fil[pos].pessoas = 1;
    fil[pos].n = nPess;
    for (int i = 0; i < nPess; i++) fil[pos].itens[i] = i;
  }
  if (layout_tv_ativo() && nFil == 0) {
    buscandoTela = buBuscando();
    if (!buscandoTela) { nada = 1; sugestao = 1; montarSugestoes(&pSnap.pol); }
  }
montado:
  if (layout_tv_ativo() && mesmaConsulta && painel == 1 && !sugestao && antes.nFil && nFil) buEstabilizar();
  // Quem ja estava na tela herda o estado da onda; quem nao estava e nova.
  { char chaveAntes[BU_MAX_FILEIRAS][96];
    Uint32 entraAntes[BU_MAX_FILEIRAS];
    int novaAntes[BU_MAX_FILEIRAS];
#ifdef NV_TOUCH_UI
    int livresAntes[BU_MAX_FILEIRAS], toqueAntes = toqueFileira;
    float scrollAntes[BU_MAX_FILEIRAS];
    memcpy(livresAntes, toqueLivreX, sizeof livresAntes);
    memcpy(scrollAntes, scrollX, sizeof scrollAntes);
    memset(toqueLivreX, 0, sizeof toqueLivreX); toqueFileira = -1;
#endif
    memcpy(chaveAntes, filChave, sizeof chaveAntes);
    memcpy(entraAntes, filEntraEm, sizeof entraAntes);
    memcpy(novaAntes, filNova, sizeof novaAntes);
    for (int r = 0; r < BU_MAX_FILEIRAS; r++) {
      filChave[r][0] = 0; filNova[r] = 0; filEntraEm[r] = 0;
      if (r >= nFil) continue;
      snprintf(filChave[r], sizeof filChave[r], "%s|%s",
               fil[r].titulo ? fil[r].titulo : "", fil[r].origem ? fil[r].origem : "");
      filNova[r] = 1;
      for (int k = 0; k < BU_MAX_FILEIRAS; k++)
        if (chaveAntes[k][0] && !strcmp(chaveAntes[k], filChave[r])) {
          filNova[r] = novaAntes[k]; filEntraEm[r] = entraAntes[k];
#ifdef NV_TOUCH_UI
          if (buTelefone() && mesmaConsulta && livresAntes[k]) {
            toqueLivreX[r] = 1; scrollX[r] = scrollAntes[k]; velX[r] = 0.0f;
          }
          if (buTelefone() && mesmaConsulta && k == toqueAntes) toqueFileira = r;
#endif
          break;
        }
    } }

  int cols[BU_MAX_FILEIRAS];
  for (int i = 0; i < nFil; i++) cols[i] = fil[i].n;
  focus_iniciar(&focoRes, nFil > 0 ? nFil : 1, nFil > 0 ? cols : (int[]){ 1 });
  if (anterior >= 0) {
    int encontrado = 0;
    for (int r = 0; r < nFil && !encontrado; r++)
      for (int c = 0; c < fil[r].n; c++)
        if (!fil[r].pessoas && fil[r].itens[c] == anterior) {
          focoRes.fileira = r; focoRes.coluna = c;
          focoRes.colunaLembrada[r] = c;
          encontrado = 1; break;
        }
    // O focado saiu da lista: o foco fica no lugar, nao volta ao topo.
    if (!encontrado && layout_tv_ativo() && nFil > 0) {
      int r = filAntes < nFil ? filAntes : nFil - 1, c = colAntes < fil[r].n ? colAntes : fil[r].n - 1;
      focoRes.fileira = r; focoRes.coluna = focoRes.colunaLembrada[r] = c < 0 ? 0 : c;
    }
  }
  if (pessoaAntes)
    for (int r = 0; r < nFil; r++) if (fil[r].pessoas)
      for (int c = 0; c < fil[r].n; c++) if (pess[fil[r].itens[c]].tmdb == pessoaAntes) {
        focoRes.fileira = r; focoRes.coluna = focoRes.colunaLembrada[r] = c;
        anterior = -1; focoAntes = 1.0f;
      }
  if (nFil == 0 && painel == 1 && !buResultadosPagina()) painel = 0;
  memset(animRes, 0, sizeof animRes); memset(revRes, 0, sizeof revRes);
  if (anterior >= 0 && focoRes.coluna < BU_MAX_POR_FIL) animRes[focoRes.fileira][focoRes.coluna] = focoAntes;
  // Quem ja estava na tela mantem o foco e a capa que ja apareceu.
  if (layout_tv_ativo() && mesmaConsulta)
    for (int r = 0; r < nFil; r++)
      for (int c = 0; c < fil[r].n && c < BU_MAX_POR_FIL; c++)
        for (int k = 0, achou = 0; k < antes.nFil && !achou; k++) {
          if (antes.fil[k].pessoas != fil[r].pessoas || antes.fil[k].melhor != fil[r].melhor) continue;
          for (int q = 0; q < antes.fil[k].n; q++) {
            int igual = fil[r].pessoas ? antes.pess[antes.fil[k].itens[q]].tmdb == pess[fil[r].itens[c]].tmdb
                                       : antes.fil[k].itens[q] == fil[r].itens[c];
            if (!igual) continue;
            animRes[r][c] = animAntes[k][q]; revRes[r][c] = revAntes[k][q]; achou = 1; break;
          }
        }
  if (!mesmaConsulta) {
#ifdef NV_TOUCH_UI
    toqueBuscaLimpar();
#endif
    memset(scrollX, 0, sizeof scrollX); memset(velX, 0, sizeof velX); memset(alvoFilX, 0, sizeof alvoFilX);
    scrollY = scrollAlvo = 0.0f; velY = 0.0f;
  }
}

static float buPasso(void);
static float buCartazW(void);

// --- Buscas recentes --------------------------------------------------------
// QUANDO UMA BUSCA CONTA COMO FEITA. Nao a cada letra: refiltrar roda por
// tecla, e gravar ali encheria a lista de "ma", "mat", "matr". Conta quando o
// dono DEMONSTRA que a busca serviu — entrou nos resultados, abriu um titulo,
// saiu da tela ou apagou o campo com resultado na tela (viu e desistiu; o que
// viu ainda e o que ele buscou), ou refez pela pilula. O limite de 2
// caracteres e o dedupe ficam em buscasrec.c.
static void registrarConsulta(void) {
  // Em UTF-8 uma letra arabe/cirilica ja ocupa 2 bytes; contar bytes salvaria
  // um caractere isolado, que nunca chega a pesquisar (so mostra sugestoes).
  if (busca_codepoints(consulta) >= 2 && !sugestao && nFil > 0) {
    buscasrec_registrar(consulta);
    if (layout_tv_ativo() && fil[0].melhor) {   // a capa que o Spotlight mostra ao lado do termo
      const CatItem *ci = cat_item(fil[0].itens[0]);
      char a[320], b[BU_MAX_CONSULTA * 2], sub[200] = "", ano[8] = "";
      if (!ci) return;
      if (strspn(ci->meta, "0123456789") >= 4) snprintf(ano, sizeof ano, "%.4s", ci->meta);
      normalizar(ci->titulo, a, sizeof a); normalizar(consulta, b, sizeof b);
      if (strcmp(a, b)) snprintf(sub, sizeof sub, "%s%s%s", ci->titulo, ano[0] ? " \xc2\xb7 " : "", ano);
      else snprintf(sub, sizeof sub, "%s", ano);
      buscasrec_vestir(consulta, buPoster(fil[0].itens[0], ci), sub, 0, 0);
    }
  }
}

static int recentesVisiveis(void) { return (nConsulta == 0 || nada) && buscasrec_n() > 0; }
// Quantas pesquisas a tela mostra. TV: cinco, que com o Limpar fecham duas fileiras de tres.
static int recentesN(void) { int n = buscasrec_n(); return layout_tv_ativo() && n > 5 ? 5 : n; }
// Resultados DE VERDADE (e nao as sugestoes do campo vazio).
static int temResultados(void) { return !sugestao && nFil > 0; }

static void recentesAjustarFoco(void) {
  int n = recentesN();
  if (focoRec > n) focoRec = n;
  if (focoRec < 0) focoRec = 0;
  if (n == 0 && painel == 2) painel = 0;
}

// Entrar na lista vindo do teclado: a pilula da linha mais proxima, na altura,
// da tecla em foco — a mesma continuidade que a ponte teclado->resultados tem.
// Sem geometria ainda (primeiro quadro), a primeira pilula.
static void recentesEntrar(void) {
  float ky = BU_KB_Y + BU_KB_PAD + focoKb.fileira * BU_KB_PASSO + BU_TECLA_W * 0.5f;
  float melhor = 1e9f;
  int i;
  painel = 2;
  focoRec = 0;
  for (i = 0; i < nRecLayout; i++) {
    float d = recRect[i].y + recRect[i].h * 0.5f - ky;
    if (d < 0) d = -d;
    if (d < melhor - 0.5f) { melhor = d; focoRec = i; }
  }
  recentesAjustarFoco();
  motfoco_andou(&motRec, 1, 0);
}

// Cima/baixo: a pilula da linha vizinha cujo CENTRO em x esta mais perto.
static int recentesVertical(int dy) {
  int alvoLin, i, melhorI = -1;
  float cx, melhor = 1e9f;
  if (focoRec >= nRecLayout) return 0;
  alvoLin = recLin[focoRec] + dy;
  cx = recRect[focoRec].x + recRect[focoRec].w * 0.5f;
  for (i = 0; i < nRecLayout; i++) {
    float d;
    if (recLin[i] != alvoLin) continue;
    d = recRect[i].x + recRect[i].w * 0.5f - cx;
    if (d < 0) d = -d;
    if (d < melhor) { melhor = d; melhorI = i; }
  }
  if (melhorI >= 0) { focoRec = melhorI; motfoco_andou(&motRec, 0, dy); return 1; }
  // Abaixo da ultima linha de pilulas: a fileira de Populares, na coluna mais
  // proxima. Acima da primeira, nada (o teclado fica a esquerda).
  else if (dy > 0 && sugestao && nFil > 0) {
    float passo = buPasso();
    int c = (int)((cx - BU_RES_X + scrollX[0]) / passo);
    if (c < 0) c = 0;
    if (c >= fil[0].n) c = fil[0].n - 1;
    painel = 1; focoRes.fileira = 0; focoRes.coluna = c;
    return 1;
  } else if (dy < 0 && (buTecladoNativo() || buCampoTopo())) {   // o campo esta em cima
    painel = 0; campoFoco = 1; return 1;
  } else if (dy < 0 && !ajustes_menu_topo()) { pediuRelogio = 1; return 1; }
  return 0;
}

// OK curto: refaz a busca com o termo (e ele sobe para o topo), ou, no
// "Limpar", apaga tudo. O foco volta ao TECLADO depois de refazer: os
// resultados chegam da rede em seguida e a ponte -> e a mesma de sempre;
// deixar o foco numa lista que acabou de sumir o poria em lugar nenhum.
static void recentesAcionar(void) {
  int n = recentesN();
  if (focoRec >= n) { buscasrec_limpar(); recentesAjustarFoco(); return; }
  snprintf(consulta, sizeof consulta, "%s", buscasrec_termo(focoRec));
  nConsulta = (int)strlen(consulta); cursorApp = -1; campoCursorTocou();
  buscasrec_registrar(consulta);
  painel = 0;
  refiltrarJa();
}

// Pressao longa: remove o termo em foco; no "Limpar", o mesmo que o OK curto.
static void recentesRemover(void) {
  if (focoRec >= recentesN()) buscasrec_limpar();
  else buscasrec_remover(focoRec);
  recentesAjustarFoco();
}

// --- Teclas ------------------------------------------------------------------
// Acrescenta texto UTF-8 ao campo se couber inteiro (nunca meia sequencia).
// Entra no cursor (no fim, fora do modo buCursorApp).
static void campoAcrescentar(const char *t) {
  nConsulta = (int)busca_inserir(consulta, (size_t)nConsulta, BU_MAX_CONSULTA, &cursorApp, t);
  campoCursorTocou();
}

static void campoApagar(void) {
  nConsulta = (int)busca_apagar_antes(consulta, (size_t)nConsulta, &cursorApp);
  campoCursorTocou();
}

// O campo INTEIRO vindo do teclado/voz do sistema. Cortado sem meia sequencia
// UTF-8; `aparar` tira os espacos das pontas (a voz as vezes manda).
static void campoDefinir(const char *t, int aparar) {
  size_t i, w = 0;
  if (aparar) while (*t == ' ') t++;
  for (i = 0; t[i] && w + 1 < sizeof consulta; i++)
    consulta[w++] = (t[i] == '\n' || t[i] == '\t') ? ' ' : t[i];
  // cortou no meio de um caractere: volta ao comeco dele (i == w, copia 1:1)
  if (t[w]) while (w > 0 && ((unsigned char)t[w] & 0xC0) == 0x80) w--;
  if (aparar) while (w > 0 && consulta[w - 1] == ' ') w--;
  consulta[w] = 0;
  nConsulta = (int)w;
  cursorApp = -1;
  campoCursorTocou();
}

// Consulta vinda de fora (deeplink): como o campo digitado, resultados na hora.
void busca_definir_consulta(const char *t) {
  campoDefinir(t, 1);
  refiltrarJa();
  campoFoco = 0;
}

static int vozBusca(void) {
  return st_dono() == ST_BUSCA && (st_estado() == ST_OUVINDO || st_estado() == ST_PERMISSAO ||
                                   st_estado() == ST_VOZ_SISTEMA);
}
static int buCelDisponivel(void) {
  if (celb_digitar_disponivel()) return 1;
#ifdef NV_DESKTOP_UI
  return 0;
#else
  return companion_disponivel() || companion_conectado_n() > 0;
#endif
}

// O rotulo e o nome que o TalkBack le no campo nativo. No celular ele apareceria
// desenhado como dica, entao la nao vai.
static void abrirIme(void) {
  if (!buTelefone()) st_ime_rotulo(i18n("Buscar filmes e séries"));
  st_ime_abrir(ST_BUSCA, consulta, BU_MAX_CONSULTA - 1);
}
static void campoOk(void) {
  if (campoFoco == 3) {
    st_fechar(ST_BUSCA);
    digitarcel_ok(CELB_BUSCA, "Buscar", "Buscar filmes e séries");
  }
  else if (campoFoco == 2) { st_voz_teclado_inicial(consulta); st_voz_iniciar(ST_BUSCA); }
  else if (celLivre) busca_teclado_da_tv();
  else if (buCursorApp()) campoFoco = 0;   // OK no campo volta as letras
  else abrirIme();
}
static void voltarCampo(void) {
  painel = 0;
  if (buTecladoNativo()) {
    campoFoco = 1;
    abrirIme();
  }
}
static void buscarNovamente(int a, int b) {
  (void)a; (void)b;
  voltarCampo();
}
static void focarCampoPonteiro(int a, int b) {
  (void)b;
#ifdef NV_TOUCH_UI
  toqueBuscaLimpar();
#endif
  painel = 0; campoFoco = a;
}

// PONTEIRO (#99) NO TECLADO E NOS RESULTADOS: a tecla ou o titulo sob o cursor
// ganha o foco pelas mesmas variaveis das setas; o OK do clique digita a tecla
// ou abre o titulo, pelo caminho de sempre.
static void ponteiroTecla(int f, int c) {
  if (f < 0 || f > kbFil || c < 0 || c >= KB_COLUNAS[f]) return;
#ifdef NV_TOUCH_UI
  toqueBuscaLimpar();
#endif
  painel = 0; campoFoco = 0; focoKb.fileira = f; focoKb.coluna = c; focoKb.colunaLembrada[f] = c;
}
static void ponteiroResultado(int r, int c) {
  if (r < 0 || r >= nFil || c < 0 || c >= fil[r].n) return;
#ifdef NV_TOUCH_UI
  toqueBuscaLimpar();
#endif
  painel = 1; focoRes.fileira = r; focoRes.coluna = c; focoRes.colunaLembrada[r] = c;
}
static void ponteiroRecente(int i, int b) {
  (void)b;
  if (i < 0 || i >= nRecLayout) return;
#ifdef NV_TOUCH_UI
  toqueBuscaLimpar();
#endif
  painel = 2; focoRec = i;
}

static int buPainelCel(void) { return dcBu.modo == DC_PERGUNTA && layout_tv_ativo() && !buTecladoNativo() && !buSoSistema(); }
static void ponteiroCelular(int i, int b) { (void)b; painel = 0; campoFoco = 0; dcBu.foco = i; }
void busca_celular_novo(void) { dcBu.tocado = dcBu.teclado = 0; dcBu.chamou = 1; }
static void aplicarTecla(void) {
  motfoco_toque(&motTecla);   // a letra entra na hora: esperar o afundar engoliria quem digita depressa
  if (focoKb.fileira < kbFil) {
    int k = focoKb.fileira * BU_KB_COLS + focoKb.coluna;
    if (k < kbN) campoAcrescentar(kbTeclas[k]);
  } else if (focoKb.coluna == 0) {
    // espaco no comeco nao entra: nao muda o filtro e so acumula lixo no campo
    if (nConsulta > 0 && cursorApp != 0) campoAcrescentar(" ");
  } else if (focoKb.coluna == 1) {
    campoApagar();
  } else if (focoKb.coluna == 2) {
    registrarConsulta();
    nConsulta = 0; cursorApp = -1; campoCursorTocou();
  } else {
    // Troca de pagina (?!#/abc, coluna 3) ou de alfabeto (coluna 4):
    // a tecla de troca continua no mesmo lugar da fileira de baixo.
    int col = focoKb.coluna;
    if (col == 3) pagSim = !pagSim; else { layoutKb = kbb_proximo(layoutKb); pagSim = 0; }
    kbMontar();
    focus_iniciar(&focoKb, kbFil + 1, KB_COLUNAS);
    focoKb.fileira = kbFil; focoKb.coluna = col == 3 ? 3 : 4;
    memset(animTecla, 0, sizeof animTecla);
    return;
  }
  consulta[nConsulta] = 0;
  refiltrar();
}

static GfxRect retanguloTecla(int fileira, int coluna) {
  GfxRect r;
  // A grade de teclas fica centrada na ilha (o justify-content:center do mockup).
  float fit = fminf(1.0f, (BU_COL_W - 2.0f * BU_KB_PAD) / BU_KB_W);
  float gx = BU_KB_X + (BU_COL_W - BU_KB_W * fit) * 0.5f;
  int colunaTela = coluna;
  r.y = BU_KB_Y + BU_KB_PAD + fileira * BU_KB_PASSO;
  r.h = BU_TECLA_W;
  if (fileira < kbFil) {
    // O arabe le da direita para a esquerda: a primeira letra fica na ponta
    // direita, sem mudar a ordem logica usada para digitar nem a fileira de baixo.
    if (layoutKb == KB_LAYOUT_ARABE && !pagSim) colunaTela = KB_COLUNAS[fileira] - 1 - coluna;
    r.w = (BU_KB_W - (BU_KB_COLS - 1) * BU_TECLA_GAP) / (float)BU_KB_COLS;
    r.x = gx + colunaTela * (r.w + BU_TECLA_GAP);
  } else if (layout_tv_ativo()) {
    kbb_acao(KB_COLUNAS[kbFil], coluna, kbLimparW, &r.x, &r.w);
    r.x += gx;
  } else {
    int n = KB_COLUNAS[kbFil];
    r.w = (BU_KB_W - (n - 1) * BU_TECLA_GAP) / (float)n;
    r.x = gx + coluna * (r.w + BU_TECLA_GAP);
  }
  r.x = gx + (r.x - gx) * fit;
  r.w *= fit;
  return r;
}

static int moverTecla(int dx,int dy) {
  GfxRect rects[(BU_KB_MAX_FIL+1)*KBB_COLS_MAX];
  int rows[(BU_KB_MAX_FIL+1)*KBB_COLS_MAX],cols[(BU_KB_MAX_FIL+1)*KBB_COLS_MAX],n=0,current=-1;
  for(int r=0;r<=kbFil;r++)for(int c=0;c<KB_COLUNAS[r];c++) {
    if(focoKb.fileira==r&&focoKb.coluna==c)current=n;
    rows[n]=r;cols[n]=c;rects[n++]=retanguloTecla(r,c);
  }
  int next=focus_rect_nearest(rects,n,current,dx,dy);
  if(next<0||next==current)return 0;
  focoKb.fileira=rows[next];focoKb.coluna=cols[next];motfoco_andou(&motTecla,dx,dy);return 1;
}

// --- Ciclo de vida -----------------------------------------------------------
// A mudanca de interface abandona offsets e editor medidos na outra tela.
static void buInterfaceAtualizar(void) {
#ifdef NV_TOUCH_UI
  static int modoAnterior = -1;
  int mobile = buTelefone();
  if (modoAnterior == mobile) return;
  if (modoAnterior == 1 && !mobile) st_fechar(ST_BUSCA);
  modoAnterior = mobile;
  toqueBuscaLimpar();
  scrollY = scrollAlvo = velY = 0.0f;
  memset(scrollX, 0, sizeof scrollX); memset(velX, 0, sizeof velX); memset(alvoFilX, 0, sizeof alvoFilX);
  nRecLayout = 0; sugDesloc = 0.0f; temItemFoco = 0; cenaVista = 0; fusaoMs = 1.0e6f;
  campoFoco = 0;
#endif
}

int busca_iniciar(void) {
  buInterfaceAtualizar();
#ifdef NV_TOUCH_UI
  toqueBuscaLimpar();
#endif
  layoutKb = KB_LAYOUT_LATINO; pagSim = 0;
  kbMontar();
  focus_iniciar(&focoKb, kbFil + 1, KB_COLUNAS);
  painel = 0; sair = 0; pediuRelogio = 0; pedido = -1; pedidoPessoa = 0;
  sugestao = 0; nPess = 0; sugDesloc = 0.0f;
  dc_abrir(&dcBu); celLivre = layout_tv_ativo() && dcBu.modo == DC_CELULAR && !buTecladoNativo() && !st_teclado_so_sistema();
  nada = buscandoTela = 0; memset(&buAv, 0, sizeof buAv); memset(&avDesce, 0, sizeof avDesce); memset(&motConvite, 0, sizeof motConvite);
  nConsulta = 0; consulta[0] = 0; cursorApp = -1; campoCursorTocou();
  consultaFiltrada[0] = 0;
  scrollY = scrollAlvo = 0.0f; velY = 0.0f;
  animCampo = 0.0f;
  temItemFoco = 0;
  memset(animTecla, 0, sizeof animTecla);
  memset(animRes, 0, sizeof animRes); memset(revRes, 0, sizeof revRes);
  memset(scrollX, 0, sizeof scrollX); memset(velX, 0, sizeof velX); memset(alvoFilX, 0, sizeof alvoFilX);
  memset(animRec, 0, sizeof animRec);
  focoRec = 0; nRecLayout = 0;
  okPress = okLongo = 0; okDesde = 0;
  campoFoco = buTecladoNativo() || celLivre ? 1 : 0; animFocoCampo = animMic = animCel = 0.0f;
#ifdef NV_TOUCH_UI
  retTec = 0; retFiltro = 0;
#endif
  // "Do sistema" no ajuste Teclado: abre o IME logo ao entrar na busca.
  if (st_ime_disponivel() && st_teclado_modo() != 1 &&
      (st_abre_sozinho() || buTelefone() || st_teclado_modo() == 2)) {
    campoFoco = 1;
    abrirIme();
  }
  if (layout_desktop_ativo()) SDL_StartTextInput();
  refiltrar();
  return 1;
}

void busca_encerrar(void) {
  temItemFoco = 0; pediuRelogio = 0;
  st_fechar(ST_BUSCA); celb_fechar_dono(CELB_BUSCA);
  gfx_mini_liberar(&fundoBusca);
}
#ifdef NV_DESKTOP_UI
void busca_desktop_editar(const char *text) { campoDefinir(text,0); painel=0; refiltrar(); }
#endif
const char *busca_consulta(void) { return consulta; }
int busca_foco_campo(void) { return painel == 0 ? campoFoco : 0; }
#ifdef NV_TESTE
void busca_teste_layout_recentes(void) {
  int n = buscasrec_n();
  nRecLayout = n + 1 < BU_REC_ITENS ? n + 1 : BU_REC_ITENS;
  for (int i = 0; i < nRecLayout; i++) {
    recRect[i] = (GfxRect){ BU_RES_X + i * 180.0f, BU_REC_Y, 160.0f, BU_REC_H };
    recLin[i] = 0;
  }
}
#endif
int  busca_quer_sair(void) { return sair; }
int busca_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }
int busca_relogio_navegavel(void) { return !teclado_aberto() && st_estado() == ST_PARADO; }

int busca_pediu_abrir(int *indiceCatalogo) {
  if (pedido < 0) return 0;
  if (indiceCatalogo) *indiceCatalogo = pedido;
  if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
  pedido = -1;
  return 1;
}

int busca_pediu_pessoa(SpotPedido *p) {
  if (!pedidoPessoa) return 0;
  pedidoPessoa = 0;
  if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
  if (p) *p = pedidoP;
  return 1;
}

int busca_item_focado(HomeItem *out) {
  if (!out || painel != 1 || focoRes.fileira < 0 || focoRes.fileira >= nFil ||
      fil[focoRes.fileira].pessoas || focoRes.coluna < 0 ||
      focoRes.coluna >= fil[focoRes.fileira].n) return 0;
  int i = fil[focoRes.fileira].itens[focoRes.coluna];
  const CatItem *ci = cat_item(i);
  if (!ci) return 0;
  // Events can select another card before the next draw. Only reuse its rect
  // when the cached card matches; title identity always comes from selection.
  memset(out, 0, sizeof *out);
  out->indice = i;
  out->rect = temItemFoco && itemFoco.indice == i ? itemFoco.rect
            : (GfxRect){0, 0, NV_TELA_W, NV_TELA_H};
  { const float u = gfx_escala_txt() / gfx_escala();   // quem pede mede fora da camada da Busca
    if (temItemFoco && itemFoco.indice == i) { out->rect.x *= u; out->rect.y *= u; out->rect.w *= u; out->rect.h *= u; } }
  out->arte = ci->backdrop[0] ? ci->backdrop : ci->poster;
  out->titulo = ci->titulo; out->genero = ci->genero; out->meta = ci->meta;
  return 1;
}

// O OK num resultado (toque curto). Titulo: o pedido do indice; pessoa: a
// filmografia dela, que app.c abre.
static void abrirResultado(void) {
  if (focoRes.fileira < nFil && focoRes.coluna < fil[focoRes.fileira].n) {
    registrarConsulta();
    if (fil[focoRes.fileira].pessoas) {
      int q = fil[focoRes.fileira].itens[focoRes.coluna];
      memset(&pedidoP, 0, sizeof pedidoP);
      pedidoP.tipo = SPOT_PESSOA; pedidoP.indice = pess[q].ref2; pedidoP.tmdb = pess[q].tmdb;
      pedidoP.tituloTmdb = pess[q].tituloTmdb;
      snprintf(pedidoP.tituloTipo, sizeof pedidoP.tituloTipo, "%s", pess[q].tituloTipo);
      snprintf(pedidoP.nome, sizeof pedidoP.nome, "%s", pess[q].nome);
      snprintf(pedidoP.arte, sizeof pedidoP.arte, "%s", pess[q].foto);
      pedidoPessoa = 1;
    } else pedido = fil[focoRes.fileira].itens[focoRes.coluna];
  }
}

// O resultado em foco aceita o menu do cartaz?
static int resultadoAceitaMenu(void) {
  return painel == 1 && temItemFoco && focoRes.fileira >= 0 && focoRes.fileira < nFil &&
         !fil[focoRes.fileira].pessoas && focoRes.coluna < fil[focoRes.fileira].n &&
         itemFoco.indice >= 0 && itemFoco.indice < cat_n();
}
static int menuNoResultado(void) {
  const CatItem *ci;
  const char *arte;
  if (!resultadoAceitaMenu()) return 0;
  ci = cat_item(itemFoco.indice);
  if (!ci) return 0;
  // "Melhor resultado" mostra o backdrop deitado; o cartaz em pe usa o poster.
  arte = itemFoco.rect.w > itemFoco.rect.h ? itemFoco.arte
       : posterprov_card_addon(ci->origem, ci->imdb, ci->tmdb, ci->tipo, ci->poster);
  if (!arte || !arte[0]) arte = itemFoco.arte;
  registrarConsulta();
  return ctxlista_abrir(itemFoco.indice, itemFoco.rect, arte);
}

#ifdef NV_TOUCH_UI
static int retMover(SDL_Keycode key);
#endif
static int desktopTexto(const SDL_Event *e) {
#ifndef NV_DESKTOP_UI
  return 0;
#endif
  if (e->type == SDL_TEXTINPUT) { painel = 0; campoAcrescentar(e->text.text); return 1; }
  if (e->type == SDL_KEYDOWN && (e->key.keysym.mod & (KMOD_CTRL | KMOD_GUI)) && e->key.keysym.sym == SDLK_v) {
    char *c = SDL_GetClipboardText(), *q;
    if (!c) return 1;
    for (q = c; *q; q++) if ((unsigned char)*q < ' ') *q = ' ';
    painel = 0; campoAcrescentar(c); SDL_free(c);
    return 1;
  }
  if (e->type == SDL_KEYDOWN && !(e->key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI))) {
    if (e->key.keysym.sym == SDLK_BACKSPACE) { campoApagar(); return 1; }
    // SDL_TEXTINPUT owns letters, punctuation and composed Unicode.
    if (e->key.keysym.sym >= SDLK_SPACE && e->key.keysym.sym <= SDLK_z) return 1;
  }
  return 0;
}
// No microfone ou no celular do campo, com a grade do app embaixo, Voltar devolve as letras.
static int buVoltaAoTeclado(void) {
  return layout_tv_ativo() && painel == 0 && campoFoco >= 2 && !buTecladoNativo() && !buSoSistema();
}
static void busca_evento_(const SDL_Event *e) {
  pediuRelogio = 0;
  buInterfaceAtualizar();
  if (e->type == SDL_QUIT) { sair = 1; return; }
#ifdef NV_TOUCH_UI
  if (buTelefone() && e->type == SDL_KEYDOWN) toqueBuscaRetomarFoco();
#endif
  if (desktopTexto(e)) { refiltrar(); return; }
  if (st_evento(e)) return;   // teclado da TV: o valor inteiro vem por sistexto
  // TEXTO DE TECLADO FISICO OU IME (#176): o que nao e ASCII (cirilico, ș, ț,
  // ă...) chega como SDL_TEXTINPUT. O ASCII fica com o SDL_KEYDOWN abaixo — o
  // mesmo caractere chega pelos dois, e entrar nos dois duplicaria a letra.
  if (e->type == SDL_TEXTINPUT) {
    if (painel == 0 && (unsigned char)e->text.text[0] >= 0x80) {
      campoAcrescentar(e->text.text);
      refiltrar();
    }
    return;
  }
  SDL_Keycode k = e->key.keysym.sym;

  // OK NUM RESULTADO DECIDE NA SOLTURA, como a pilula: toque abre o titulo,
  // segurar abre o menu do cartaz.
  if (painel == 1 && e->type == SDL_KEYDOWN && !e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) motfoco_toque(&motRes);
  switch (ctxhold_evento(&holdRes, e, resultadoAceitaMenu())) {
    case CTXH_LONGO: if (!menuNoResultado()) abrirResultado(); return;
    case CTXH_CONSUMIDO: return;
    case CTXH_TOQUE: abrirResultado(); return;
    default: break;
  }

  // OK NA PILULA DECIDE NA SOLTURA: so ali se sabe se foi toque ou pressao
  // longa. KEYUP sem KEYDOWN visto aqui nao e clique (a barra lateral decide no
  // KEYDOWN e o KEYUP do mesmo toque cai nesta tela — o issue #8 da home).
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && painel == 2) {
    if (e->type == SDL_KEYDOWN) {
      if (!okPress) { motfoco_toque(&motRec); okPress = 1; okLongo = 0; okDesde = SDL_GetTicks(); }
    } else if (e->type == SDL_KEYUP && okPress) {
      Uint32 dur = ponteiro_ok_longo() ? NV_HOLD_MS : SDL_GetTicks() - okDesde;
      okPress = 0; okDesde = 0;
      if (okLongo) okLongo = 0;
      else if (dur >= NV_HOLD_MS) recentesRemover();
      else recentesAcionar();
    }
    return;
  }
  if (e->type == SDL_KEYUP && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    okPress = 0; okLongo = 0; okDesde = 0;
  }
  if (e->type != SDL_KEYDOWN) return;
  dcBu.tocado = 1;
  if ((buTecladoNativo() || buSoSistema()) && painel == 0 && !campoFoco) campoFoco = 1;

  if (k == SDLK_BACKSPACE && painel == 0) {
    if (nConsulta > 0) { campoApagar(); refiltrar(); }
    return;
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) {
    // Nos resultados, o Back volta ao teclado: e o movimento inverso do que
    // levou ate la. So do teclado ele fecha a tela.
    if (painel != 0) voltarCampo();
    else if (buVoltaAoTeclado()) { st_fechar(ST_BUSCA); campoFoco = 0; }
    else { registrarConsulta(); sair = 1; }
    return;
  }

  if (painel == 2) {
    // Letra do teclado FISICO com o foco nas pilulas: vai para o teclado da
    // tela e digita — o dono comecou uma busca nova, nao quer escolher pilula.
    if (!(e->key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) &&
        e->key.keysym.scancode != NV_SCANCODE_BLUE &&   // a AZUL/CH+ do controle chega com sym "s"
        ((k >= SDLK_a && k <= SDLK_z) || (k >= SDLK_0 && k <= SDLK_9))) {
      painel = 0;
    } else {
      switch (k) {
        case SDLK_TAB: painel = 0; break;
        case SDLK_LEFT:
          // Primeira pilula da LINHA devolve ao teclado, como a primeira coluna
          // dos resultados. Nas outras, anda para a anterior.
          if (focoRec == 0 || focoRec >= nRecLayout || focoRec - 1 >= nRecLayout ||
              recLin[focoRec - 1] != recLin[focoRec]) painel = 0;
          else { focoRec--; motfoco_andou(&motRec, -1, 0); }
          break;
        case SDLK_RIGHT:
          // Fim da linha para: pular para a linha de baixo pela direita
          // desencontra do ESQUERDA, que no comeco da linha volta ao teclado.
          if (focoRec + 1 < nRecLayout && recLin[focoRec + 1] == recLin[focoRec])
            { focoRec++; motfoco_andou(&motRec, 1, 0); }
          else motfoco_limite(&motRec, 1, 0);
          break;
        case SDLK_UP:
          if (!recentesVertical(-1) && ajustes_menu_topo()) sair = 1;
          break;
        case SDLK_DOWN: recentesVertical(1);  break;
        default: break;
      }
      return;
    }
  }

  if (painel == 0 && campoFoco) {
    switch (k) {
      case SDLK_DOWN:
        if (buTecladoNativo() || buSoSistema()) {
          if (nFil > 0 && !sugestao) { registrarConsulta(); painel = 1; }
          else if (recentesVisiveis()) recentesEntrar();
          else if (nFil > 0) painel = 1;
        } else campoFoco = 0;
        return;
      // DIREITA anda campo -> Falar -> Celular, o que existir aqui. Com o
      // cursor do teclado do app, antes anda o cursor ate o fim do texto.
      case SDLK_RIGHT:
        if (campoFoco == 1 && buCursorApp() &&
            campoCursorMover(buTecladoNativo() ? TXT_HEADLINE : TXT_CALLOUT, 1)) return;
        if (campoFoco == 1 && st_voz_disponivel()) campoFoco = 2;
        else if (campoFoco < 3 && buCelDisponivel()) campoFoco = 3;
        return;
      case SDLK_LEFT:
        // No comeco do texto, segurar ESQUERDA para ali; um novo toque sai.
        if (campoFoco == 1 && buCursorApp() &&
            (campoCursorMover(buTecladoNativo() ? TXT_HEADLINE : TXT_CALLOUT, -1) || e->key.repeat)) return;
        if (campoFoco == 3 && st_voz_disponivel()) campoFoco = 2;
        else if (campoFoco >= 2 && (st_ime_disponivel() || buCursorApp() || celLivre)) campoFoco = 1;
        else if (campoFoco >= 2) campoFoco = 0;
        else { registrarConsulta(); sair = 1; }
        return;
      case SDLK_UP:
        if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1;
        return;
      case SDLK_RETURN: case SDLK_KP_ENTER: if (!e->key.repeat) campoOk(); return;
      default: break;
    }
  }
  if (painel == 0) {
    if (!(e->key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) &&
        e->key.keysym.scancode != NV_SCANCODE_BLUE &&
        ((k >= SDLK_a && k <= SDLK_z) || (k >= SDLK_0 && k <= SDLK_9) || k == SDLK_SPACE)) {
      if (nConsulta + 1 < BU_MAX_CONSULTA && (k != SDLK_SPACE || nConsulta)) {
        char um[2] = { (char)k, 0 };
        campoAcrescentar(um); refiltrar();
      }
      return;
    }
    if (k == SDLK_TAB && temResultados()) { registrarConsulta(); painel = 1; return; }
    if (k == SDLK_TAB && recentesVisiveis()) { recentesEntrar(); return; }
    if (k == SDLK_TAB && nFil > 0) { painel = 1; return; }
    if (buPainelCel() && k != SDLK_LEFT) {   // ESQUERDA sai como no teclado
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (!e->key.repeat) dc_ok(&dcBu); }
      else if (k == SDLK_DOWN) { if (!dc_mover(&dcBu, 1)) motfoco_limite(&dcBu.mot, 0, 1); }
      else if (k == SDLK_UP) { if (!dc_mover(&dcBu, -1)) campoFoco = buCelDisponivel() ? 3 : 0; }
      else if (k == SDLK_RIGHT) {
        if (temResultados()) { registrarConsulta(); painel = 1; }
        else if (recentesVisiveis()) recentesEntrar();
        else if (nFil > 0) painel = 1;
        else motfoco_limite(&dcBu.mot, 1, 0);
      }
      return;
    }
    switch (k) {
      case SDLK_LEFT:
        if (buPainelCel() || !moverTecla(-1, 0)) { registrarConsulta(); sair = 1; }
        break;
      case SDLK_RIGHT:
        // Passar da ULTIMA coluna do teclado entra nos resultados. E a unica
        // ponte entre os dois paineis, e por isso ela nao pode falhar em
        // silencio: sem resultado nenhum, o foco fica onde esta.
        // Com o campo vazio a ponte leva as buscas recentes, que ocupam o
        // mesmo lugar das fileiras.
        if (!moverTecla(1, 0)) {
          if (temResultados()) { registrarConsulta(); painel = 1; }
          else if (recentesVisiveis()) recentesEntrar();
          else if (nFil > 0) painel = 1;   // Populares
          else motfoco_limite(&motTecla, 1, 0);
        }
        break;
      // GRADE, e nao fileiras: ver focus_mover_grade. Era daqui que saia o
      // salto para uma letra aleatoria ao subir ou descer no teclado.
      // CIMA da primeira fileira: o campo, onde ha teclado do sistema.
      case SDLK_UP:
        // Sem teclado do sistema o campo nao e alvo: cima vai ao microfone
        // da Samsung, ou ao celular onde nao ha voz. Sem esses alvos,
        // a primeira fileira abre a barra do topo.
        if (!moverTecla(0, -1)) {
          if (st_ime_disponivel() || buCursorApp()) campoFoco = 1;
          else if (st_voz_disponivel()) campoFoco = 2;
          else if (buCelDisponivel()) campoFoco = 3;
          else if (ajustes_menu_topo()) sair = 1;
          else pediuRelogio = 1;
        }
        break;
      case SDLK_DOWN:   if (!moverTecla(0, 1)) motfoco_limite(&motTecla, 0, 1); break;
      case SDLK_RETURN: case SDLK_KP_ENTER: aplicarTecla(); break;
      default: break;
    }
    return;
  }

#ifdef NV_TOUCH_UI
  if (buRetratoTelefone() && retMover(k)) return;
#endif
  switch (k) {
    case SDLK_TAB: voltarCampo(); break;
    case SDLK_LEFT:
      // Voltar da primeira coluna dos resultados devolve o foco ao teclado.
      if (focoRes.coluna == 0) voltarCampo();
      else if (focus_mover(&focoRes, -1, 0)) motfoco_andou(&motRes, -1, 0);
      break;
    case SDLK_RIGHT:
      // Um toque anda um item. So a repeticao da tecla acelera ate tres.
      if (focus_mover(&focoRes, 1, 0)) motfoco_andou(&motRes, 1, 0); else motfoco_limite(&motRes, 1, 0);
      if (e->key.repeat && ajustes_navegacao_horizontal_rapida()) {
        focus_mover(&focoRes, 1, 0);
        focus_mover(&focoRes, 1, 0);
      }
      break;
    case SDLK_UP: {
      int moveu = focus_mover(&focoRes, 0, -1);
      if (moveu) motfoco_andou(&motRes, 0, -1);
      if (!moveu && sugestao && focoRes.fileira == 0 && recentesVisiveis()) {
        // Do primeiro Populares de volta as pilulas: a mais proxima em x.
        float cx = BU_RES_X + focoRes.coluna * buPasso() - scrollX[0] + buCartazW() * 0.5f;
        float melhor = 1e9f;
        int i;
        painel = 2; focoRec = 0;
        for (i = 0; i < nRecLayout; i++) {
          float d = recRect[i].x + recRect[i].w * 0.5f - cx;
          if (recLin[i] != recLin[nRecLayout - 1]) continue;
          if (d < 0) d = -d;
          if (d < melhor) { melhor = d; focoRec = i; }
        }
        recentesAjustarFoco();
      } else if (!moveu && buTecladoNativo()) voltarCampo();
      else if (!moveu && buSoSistema()) { painel = 0; campoFoco = 1; }
      else if (!moveu) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; }
      break;
    }
    case SDLK_DOWN:
      if (focus_mover(&focoRes, 0, 1)) motfoco_andou(&motRes, 0, 1); else motfoco_limite(&motRes, 0, 1);
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER: abrirResultado(); break;
    default: break;
  }
}

// --- Geometria das entradas da direita ---------------------------------------
// Five columns at 100%; scaled text keeps enough stride for preserved artwork.
static float buPasso(void) {
  if (BU_DESKTOP) return 280.0f;
  float larg = BU_DIR - BU_RES_X;
  if (buTelefone()) {
    if (buTecladoNativo()) {
      int cols = buRetrato() ? 3 : (int)((larg + 22.0f) / 270.0f);
      if (cols < 1) cols = 1;
      if (cols > 8) cols = 8;
      return (fmaxf(1.0f, larg) - (cols - 1) * 22.0f) / cols + 22.0f;
    }
    int cols = (int)((larg + 22.0f) / 182.0f);
    if (cols < 1) cols = 1;
    if (cols > 5) cols = 5;
    return (fmaxf(1.0f, larg) - (cols - 1) * 22.0f) / cols + 22.0f;
  } else {
    // Campo no topo ("Do sistema"): o mesmo passo da tela de duas colunas, e
    // a largura a mais mostra mais cartazes em vez de abrir vaos entre eles.
    if (buCampoTopo()) larg -= BU_COL_AVANCO;
    // A 90% o passo encolhe junto do cartaz, e entra mais um na fileira.
    float passo = (larg * fminf(1.0f, gfx_escala_txt()) - 4.0f * 22.0f) / 5.0f + 22.0f;
    return gfx_escala_txt() != 1.0f ? fmaxf(passo, BU_CARTAZ_W + 22.0f) : passo;
  }
}
static float buCartazW(void) {
  if (BU_DESKTOP) return 192.0f * gfx_poster_k();
  if (gfx_escala_txt() != 1.0f) {
    if (!buTelefone()) return BU_CARTAZ_W;
    float old = gfx_escala();
    gfx_escala_sair(1.0f);
    float w = buPasso() - 22.0f;
    if (!buTecladoNativo() && w > BU_CARTAZ_W) w = BU_CARTAZ_W;
    gfx_escala_sair(old);
    return w * gfx_poster_k();
  }
  float w = buPasso() - 22.0f;
  return buTecladoNativo() || w < BU_CARTAZ_W ? w : BU_CARTAZ_W;
}
// PESSOAS: avatar 64 + 14 + nome (18), vao 26 entre pessoas (o .av do mockup).
#define BU_PESS_AV     (BU_DESKTOP ? 72.0f : layout_tv_ativo() ? 128.0f : buTecladoNativo() ? 96.0f : 64.0f)
#define BU_PESS_GAP    26.0f
#define BU_PESS_NOMEMAX 230.0f
// x (relativo a coluna) e largura de cada pessoa, preenchidos pelo desenho (a
// largura do nome vem do texto rasterizado) e lidos pela rolagem.
static float pessX[BU_MAX_PESS], pessW[BU_MAX_PESS];
static float filKickH(int r) {
  if (BU_DESKTOP) return fil[r].melhor ? 104.0f/3 : 40.0f;
  if (buTelefone()) {
    int origem = !fil[r].melhor && fil[r].origem && fil[r].origem[0];
    if (origem && (buRetrato() || BU_DIR - BU_RES_X < 760.0f))
      return buTecladoNativo() ? 78.0f : 58.0f;
    if (buTecladoNativo()) return 46.0f;
  }
  // Cartaz que cresce 6 % sobe uns 11 px: o vao guarda o titulo da secao.
  return BU_KICK_H + (layout_tv_ativo() && !fil[r].melhor && !fil[r].pessoas ? 8.0f : 0.0f);
}
static float filAlt(int r) {
  // O alvo e a pilula de foco chegam 8px abaixo do avatar no telefone.
  if (fil[r].pessoas) return filKickH(r) + BU_PESS_AV + (buTelefone() ? 8.0f : 0.0f);
  if (fil[r].melhor) return filKickH(r) + BU_MELHOR_H;
  return filKickH(r) + buCartazW() * 1.5f + BU_NOME_ALT;
}
static float filTopo(int r) {
  float y = avDesce.x + (sugestao ? sugDesloc : 0.0f);
  for (int i = 0; i < r; i++) y += filAlt(i) + BU_SECAO_GAP;
  return y;
}

#ifdef NV_TOUCH_UI
// RETRATO DE TELEFONE (iOS M2, mock ios-02-search): medidas em pt do mock (466 pt).
// Texto desenhado no fator proprio da camada (gfx_escala_sair), como a Home.
#define RET_MOCK_W 466.0f
#define RET_ALVO_MIN 128.0f
#define RET_MAX_CEL (BU_MAX_FILEIRAS * BU_MAX_POR_FIL)
static float retPt(float pt) { return pt * NV_LAYOUT_REAL_W / (RET_MOCK_W * gfx_escala()); }
static float retFator(float ptPorPx) { return ptPorPx * NV_LAYOUT_REAL_W / RET_MOCK_W; }
static float retEm(float f, float eh) { gfx_escala_sair(f); return eh / f; }
static int retTec = 0;       // teclado do app aberto
static int retFiltro = 0;    // 0 Todos, 1 Filmes, 2 Series, 3 Pessoas
static int retN;
static int retR[RET_MAX_CEL], retC[RET_MAX_CEL];
static const char *const RET_CHIPS[4] = { "Todos", "Filmes", "Séries", "Pessoas" };

// Texto de `pt` pontos num estilo de `px` px base; x e yCentro na camada atual; devolve a largura.
static float retTxt(TxtEstilo st, float px, float pt, const char *s, float x, float yCentro,
                    float maxW, int centrado, int r, int g, int b, float a) {
  float eh = gfx_escala(), f = retFator(pt / px), k = retEm(f, eh);
  TxtLinha ln = txt_linha_corta(st, s, r, g, b, 255, maxW * k);
  float w = ln.w / k;
  txt_desenhar_alpha(ln, (centrado ? x - w * 0.5f : x) * k, (yCentro - ln.h / k * 0.5f) * k, a);
  gfx_escala_sair(eh);
  return w;
}
static float retLargTxt(TxtEstilo st, float px, float pt, const char *s) {
  float eh = gfx_escala(), f = retFator(pt / px), k = retEm(f, eh);
  TxtLinha ln = txt_linha(st, s, 255, 255, 255, 255);
  float w = ln.w / k;
  gfx_escala_sair(eh);
  return w;
}
static float retAreaTopo(void) { return retPt(208.0f); }
static float retTecTopo(void) {
  int linhas = kbFil + 1;
  float h = retPt(20.0f) + linhas * retPt(44.0f) + (linhas - 1) * retPt(5.0f);
  return NV_TELA_H - ANC(nv_inset_b) - h;
}
static float retAreaBase(void) { return retTec ? retTecTopo() : NV_TELA_H; }
static int retPassa(int r, int c) {
  const CatItem *ci;
  if (fil[r].melhor && nFil > 1) return 0;
  if (fil[r].pessoas) return retFiltro == 0 || retFiltro == 3;
  if (retFiltro == 3) return 0;
  ci = cat_item(fil[r].itens[c]);
  if (!ci) return 0;
  if (retFiltro == 1) return strcmp(ci->tipo, "series") != 0;
  if (retFiltro == 2) return strcmp(ci->tipo, "series") == 0;
  return 1;
}
static void retMonta(void) {
  retN = 0;
  for (int r = 0; r < nFil; r++)
    for (int c = 0; c < fil[r].n && retN < RET_MAX_CEL; c++)
      if (retPassa(r, c)) { retR[retN] = r; retC[retN] = c; retN++; }
}
static int retFoco(void) {
  retMonta();
  for (int i = 0; i < retN; i++)
    if (retR[i] == focoRes.fileira && retC[i] == focoRes.coluna) return i;
  if (retN) { focoRes.fileira = retR[0]; focoRes.coluna = retC[0]; }
  else if (painel == 1) voltarCampo();
  return 0;
}
static int retMover(SDL_Keycode key) {
  int i = retFoco(), next = i;
  if (!retN) return 1;
  switch (key) {
    case SDLK_LEFT: if (i % 3) next--; else voltarCampo(); break;
    case SDLK_RIGHT: if (i % 3 < 2 && i + 1 < retN) next++; break;
    case SDLK_UP: if (i >= 3) next -= 3; else voltarCampo(); break;
    case SDLK_DOWN: if (i / 3 < (retN - 1) / 3) next = (i + 3 < retN ? i + 3 : retN - 1); break;
    default: return 0;
  }
  focoRes.fileira = retR[next]; focoRes.coluna = retC[next];
  return 1;
}
static float retPasso(void) { return retPt(204.0f); }
static float retMaxY(void) {
  float h;
  retMonta();
  h = retPt(35.0f) + ((retN + 2) / 3) * retPasso() + retPt(24.0f);
  return fmaxf(0.0f, h - (retAreaBase() - retAreaTopo()));
}
static void retChip(int i, int b) { (void)b; retFiltro = i; retFoco(); scrollY = scrollAlvo = 0.0f; velY = 0.0f; }
static void retCampo(int a, int b) { retTec = 1; focarCampoPonteiro(a, b); }
static void retToque(int a, int b) { (void)a; (void)b; retTec = 0; }
#endif

#ifdef NV_TOUCH_UI
static float toqueBuscaMaxY(void) {
  if (buRetratoTelefone()) return retMaxY();
  float fim = nFil > 0 ? filTopo(nFil - 1) + filAlt(nFil - 1)
                      : recentesVisiveis() ? sugDesloc - BU_SECAO_GAP : 0.0f;
  return fmaxf(0.0f, fim - BU_RES_AREA_H);
}
static float toqueBuscaMaxX(int r) {
  int n = fil[r].n;
  float fim;
  if (n < 1 || fil[r].melhor) return 0.0f;
  fim = fil[r].pessoas ? pessX[n - 1] + pessW[n - 1]
                      : (n - 1) * buPasso() + buCartazW();
  return fmaxf(0.0f, fim - (BU_DIR - BU_RES_X));
}
static int toqueBuscaRolar(const PonteiroRolagem *e) {
  if (!layout_rolagem_livre()) { toqueBuscaLimpar(); return 0; }
  if (buRetratoTelefone()) {  // retrato: so vertical, grade de 3 colunas
    if (e->fase == PONT_ROL_INICIO) {
      if (e->y < retAreaTopo() || e->y >= retAreaBase() || e->x >= NV_TELA_W) return 0;
      toqueLivreY = 1; velY = 0.0f; scrollAlvo = scrollY;
      ctxhold_cancelar(&holdRes);
      retTec = 0;
      return 1;
    }
    if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
      float antes = scrollY;
      scrollY = anim_clamp(scrollY - e->delta, 0.0f, retMaxY());
      scrollAlvo = scrollY;
      return fabsf(scrollY - antes) > 0.001f;
    }
    return 1;
  }
  if (e->fase == PONT_ROL_INICIO) {
    if (e->x < BU_RES_X || e->x >= BU_DIR || e->y < BU_RES_Y - 20.0f ||
        e->y >= BU_RES_Y + BU_RES_AREA_H || (nFil < 1 && !recentesVisiveis())) return 0;
    toqueFileira = -1;
    if (!e->eixoY) {
      for (int r = 0; r < nFil; r++) {
        float y = BU_RES_Y + filTopo(r) - scrollY;
        if (e->y >= y && e->y < y + filAlt(r)) { toqueFileira = r; break; }
      }
      if (toqueFileira < 0) return 0;
#ifdef NV_DESKTOP_UI
      if (e->delta > 0 && scrollX[toqueFileira] <= .5f) return 0;
#endif
      toqueLivreX[toqueFileira] = 1; velX[toqueFileira] = 0.0f;
    }
    toqueLivreY = 1; velY = 0.0f; scrollAlvo = scrollY;
    ctxhold_cancelar(&holdRes);
    return 1;
  }
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float *s, antes, maximo;
    if (e->eixoY) { s = &scrollY; maximo = toqueBuscaMaxY(); }
    else {
      if (toqueFileira < 0 || toqueFileira >= nFil) return 0;
      s = &scrollX[toqueFileira]; maximo = toqueBuscaMaxX(toqueFileira);
    }
    antes = *s; *s = layout_scroll_delta(*s, e->delta, 0.0f, maximo);
    if (e->eixoY) scrollAlvo = scrollY;
    return fabsf(*s - antes) > 0.001f;
  }
  if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) toqueFileira = -1;
  return 1;
}
static void toqueBuscaRetomarFoco(void) {
  if (!layout_rolagem_livre()) { toqueBuscaLimpar(); return; }
  if (buRetratoTelefone()) { toqueBuscaLimpar(); return; }
  if (toqueLivreY && nFil > 0) {
    float ponto = scrollY + BU_RES_AREA_H * 0.35f;
    int r = 0;
    while (r + 1 < nFil && filTopo(r) + filAlt(r) < ponto) r++;
    painel = 1; focoRes.fileira = r; focoRes.coluna = focoRes.colunaLembrada[r];
  }
  for (int r = 0; r < nFil; r++) if (toqueLivreX[r] && fil[r].n > 0) {
    float ponto = scrollX[r] + (BU_DIR - BU_RES_X) * 0.35f;
    int c = (int)(ponto / buPasso());
    if (fil[r].pessoas) { c = 0; while (c + 1 < fil[r].n && pessX[c] + pessW[c] < ponto) c++; }
    if (c >= fil[r].n) c = fil[r].n - 1;
    if (c < 0) c = 0;
    focoRes.colunaLembrada[r] = c;
    if (focoRes.fileira == r) focoRes.coluna = c;
  }
  toqueBuscaLimpar();
}
#endif

// Com e sem a grade a tela muda de arranjo: o conteudo chega em cascata no lugar novo.
static void buCelArranjo(void) {
  int livre = layout_tv_ativo() && dcBu.modo == DC_CELULAR && !buTecladoNativo() && !st_teclado_so_sistema();
  if (livre == celLivre) return;
  celLivre = livre;
  if (painel == 0) campoFoco = livre ? 1 : 0;
  scrollY = scrollAlvo = velY = 0.0f;
  memset(scrollX, 0, sizeof scrollX); memset(velX, 0, sizeof velX); memset(alvoFilX, 0, sizeof alvoFilX);
  fusaoMs = 1.0e6f;
  for (int r = 0; r < nFil; r++) { filNova[r] = 1; filEntraEm[r] = 0; }
}
void busca_teclado_da_tv(void) {
  if (!layout_tv_ativo()) return;
  dc_teclado(&dcBu); painel = 0;
  buCelArranjo();
}
static void buAvisoPasso(float dt) {
  char t1[192] = "", t2[224] = "";
  int grande = 0;
  const char *av = st_dono() == ST_BUSCA ? st_aviso() : "";
  if (!layout_tv_ativo()) return;
  if (nada) {
    snprintf(t1, sizeof t1, i18n("Nada encontrado para “%s”."), consulta);
    snprintf(t2, sizeof t2, "%s", i18n("Confira a grafia ou tente o nome original."));
    grande = 1;
  } else if (!nConsulta && vozBusca()) {
    if (st_estado() == ST_PERMISSAO) snprintf(t1, sizeof t1, "%s", i18n("Permita o microfone para falar…"));
  } else if (!nConsulta && av[0]) mot_partir(i18n(av), t1, sizeof t1, t2, sizeof t2);
  if (!buAv.a.w) { buAv.a = nv_mola(0.0f, NV_MV_TEXTO); avDesce = nv_mola(0.0f, NV_MV_TEXTO); }
  if (strcmp(t1, buAv.t1) || strcmp(t2, buAv.t2)) {   // o de antes sai primeiro
    nv_mola_vai(&buAv.a, 0.0f, NV_MV_SAIR);
    if (buAv.a.x < 0.04f || !buAv.t1[0]) {
      snprintf(buAv.t1, sizeof buAv.t1, "%s", t1); snprintf(buAv.t2, sizeof buAv.t2, "%s", t2);
      buAv.grande = grande;
      buAv.h = !t1[0] ? 0.0f : (grande ? 48.0f : 39.0f) + (t2[0] ? 39.0f : 0.0f) + 28.0f;
    }
  } else nv_mola_vai(&buAv.a, t1[0] ? 1.0f : 0.0f, NV_MV_CHEGAR);
  nv_mola_vai(&avDesce, t1[0] ? buAv.h : 0.0f, NV_MV_TEXTO);
  nv_mola_anda(&buAv.a, dt, anim_politica_reduzida); nv_mola_anda(&avDesce, dt, anim_politica_reduzida);
}
static void busca_atualizar_(float dt, Uint32 agora) {
  buInterfaceAtualizar();
  // Sem a grade do app (.tpk, Teclado "Do sistema"), o foco do teclado e o campo.
  if (buSoSistema() && painel == 0 && !campoFoco) campoFoco = 1;
  // TECLADO/VOZ DO SISTEMA (sistexto.h): o texto vem inteiro e substitui o campo.
  { char t[BU_MAX_CONSULTA * 2];
    int voz = vozBusca();
    int r;
    // DO CELULAR: o campo inteiro, como se a pessoa tivesse digitado; com
    // resultado o foco vai para eles, como no "Concluir" do teclado da TV.
    if (celb_pegar(CELB_BUSCA, t, sizeof t)) {
      st_fechar(ST_BUSCA);
      campoDefinir(t, 1);
      memset(t, 0, sizeof t);
      refiltrarJa();
      campoFoco = 0;
      if (temResultados()) { registrarConsulta(); painel = 1; }
    }
    if (companion_pegar_busca(t, sizeof t)) {
      char aparado[BU_MAX_CONSULTA];
      size_t j = 0, w = 0;
      while (t[j] == ' ') j++;
      while (t[j] && w + 1 < sizeof aparado) {
        aparado[w++] = (t[j] == '\n' || t[j] == '\t') ? ' ' : t[j];
        j++;
      }
      while (w > 0 && aparado[w - 1] == ' ') w--;
      aparado[w] = 0;
      if (strcmp(aparado, consulta) != 0) {
        st_fechar(ST_BUSCA);
        campoDefinir(aparado, 1);
        refiltrar();   // chega letra a letra: com a pausa da digitacao
        campoFoco = 0;
      }
    }
    r = st_ler(ST_BUSCA, t, sizeof t);
    if (r == ST_PEDE_TECLADO) { campoFoco = 1; abrirIme(); }
    else if (r == ST_TEXTO || r == ST_FIM) {
      campoDefinir(t, voz || r == ST_FIM);
      // Concluir / voz entregam o texto FINAL: sem esperar o debounce.
      if (voz || r == ST_FIM) refiltrarJa(); else refiltrar();
      if (r == ST_FIM && (temResultados() || buTecladoNativo())) {
        st_fechar(ST_BUSCA);
        registrarConsulta(); painel = 1; campoFoco = 0;
      }
    } }
  // O RESULTADO DA REDE CHEGA DEPOIS DA TECLA. refiltrar() so roda quando o
  // dono digita, entao sem isto a resposta do Cinemeta chegava, ficava guardada
  // e NUNCA aparecia — a tela seguia mostrando o filtro local do momento em que
  // a ultima letra foi apertada. Aqui a contagem do termo corrente e vigiada
  // por quadro, e uma mudanca remonta a lista uma vez so.
  // PESSOAS: o pedido ao TMDB sai quando o texto assenta (debounce); a resposta
  // refaz a fileira. Com o campo vazio, o catalogo que chega depois da abertura
  // refaz os Populares.
  // DEBOUNCE DA REDE: o texto assentou? Entao o pedido sai (uma vez por palavra).
  if (redePend && agora - redePendDesde >= BU_ESPERA_REDE_MS) {
    redeDisparar();
  }
  static char textoVisto[BU_MAX_CONSULTA];
  static Uint32 textoEm;
  int segura = 0;
  { static int ultimoCat = -1;
    spotpessoa_atualizar(agora);
    // TV: TMDB e addons entram juntos. Ate 1,1 s depois da ultima letra a lista
    // espera o TMDB, que e quem sabe a ordem; depois disso, um refeito por BU_COALESCE_MS.
    if (strcmp(textoVisto, consulta)) { snprintf(textoVisto, sizeof textoVisto, "%s", consulta); textoEm = agora; }
    segura = layout_tv_ativo() && (!sugestao || nada) &&
             ((spotpessoa_vem(consulta) && agora - textoEm < 1100) || agora - ultimoRefiltro < BU_COALESCE_MS);
    if (!segura && (!sugestao || nada) && spotpessoa_geracao() != gerPessoa) { ultimoRefiltro = agora; refiltrar(); }
    // A espera acabou sem nada (ou recomecou): o esqueleto vira o aviso.
    if (layout_tv_ativo() && nConsulta && (nFil == 0 || nada) && busca_codepoints(consulta) >= 2 && buBuscando() != buscandoTela) refiltrar();
    if (painel == 2 && !recentesVisiveis()) painel = 0;
    buAvisoPasso(dt);
    if (layout_tv_ativo()) { dc_passo(&dcBu, buPainelCel() && painel == 0 && !campoFoco, dt); buCelArranjo(); }
    if (sugestao && cat_n() != ultimoCat) { ultimoCat = cat_n(); refiltrar(); }
    if (farol_selo) {
      unsigned sl = farol_selo();
      if (sl != seloBuscaVisto) { seloBuscaVisto = sl; nVelho = 0; refiltrar(); }
    } }
  { char alvo[BU_MAX_CONSULTA * 2];
    static int ultimoRemoto = -1, ultimoChegou = -1;
    normalizar(consulta, alvo, sizeof alvo);
    if (busca_codepoints(alvo) >= 2) {
      int n = desc_busca_n(consulta);
      // A CONTAGEM SOZINHA NAO BASTA: "matrix" -> "matrixs" fica em 0 itens
      // enquanto a resposta nao chega (fileiras antigas mantidas de proposito)
      // e continua 0 quando ela chega VAZIA — n nao muda, o refiltro nao roda e
      // os cartoes de "matrix" ficariam clicaveis para sempre. Chegada e parte
      // da chave: a transicao "sem resposta" -> "resposta vazia" tambem refaz.
      int chegou = desc_busca_chegou(consulta);
      // Respostas de varios alvos no mesmo instante viram UM refiltrar por
      // BU_COALESCE_MS; `ultimoRemoto` so avanca quando ele roda, entao o
      // resto nao se perde (roda no proximo quadro depois da janela).
      if (!segura && (n != ultimoRemoto || chegou != ultimoChegou) && agora - ultimoRefiltro >= BU_COALESCE_MS) {
        ultimoRemoto = n; ultimoChegou = chegou; ultimoRefiltro = agora; refiltrar();
      }
    } else {
      ultimoRemoto = -1; ultimoChegou = -1;
    } }
  for (int f = 0; f <= kbFil; f++)
    for (int c = 0; c < KB_COLUNAS[f]; c++) {
      float alvo = (painel == 0 && !campoFoco && !buPainelCel() && focus_indice(&focoKb, f, c)) ? 1.0f : 0.0f;
      if (layout_tv_ativo()) mot_foco(&animTecla[f][c], &movTecla[f][c], alvo > 0.5f, dt);
      else animTecla[f][c] = anim_mola(animTecla[f][c], alvo, dt,
                                  alvo > animTecla[f][c] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    }
  for (int r = 0; r < nFil; r++)
    for (int c = 0; c < fil[r].n; c++) {
      float alvo = (painel == 1 && focus_indice(&focoRes, r, c)) ? 1.0f : 0.0f;
      if (layout_tv_ativo()) mot_foco(&animRes[r][c], &movRes[r][c], alvo > 0.5f, dt);
      else animRes[r][c] = anim_mola(animRes[r][c], alvo, dt,
                                alvo > animRes[r][c] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    }
  motfoco_anda(&motTecla, dt); motfoco_anda(&motRes, dt); motfoco_anda(&motRec, dt);
  animCampo = anim_mola(animCampo, painel == 0 ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  if (painel != 0) campoFoco = 0;
  animFocoCampo = anim_mola(animFocoCampo, painel == 0 && campoFoco == 1 ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  animMic = anim_mola(animMic, painel == 0 && campoFoco == 2 ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  animCel = anim_mola(animCel, painel == 0 && campoFoco == 3 ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  if (painel != 1) ctxhold_cancelar(&holdRes);
  else if (ctxhold_passo(&holdRes, agora, 1) && menuNoResultado()) ctxhold_cancelar(&holdRes);
  if (painel == 2 && okPress && !okLongo && segurar_venceu(agora, okDesde ? okDesde : 1, "busca recentes")) {
    okLongo = 1;
    recentesRemover();
  }
  if (painel != 2) { okPress = 0; okLongo = 0; }
  for (int i = 0; i < BU_REC_ITENS; i++) {
    float alvo = (painel == 2 && i == focoRec) ? 1.0f : 0.0f;
    if (layout_tv_ativo() && i < 24) mot_foco(&animRec[i], &movRec[i], alvo > 0.5f, dt);
    else animRec[i] = anim_mola(animRec[i], alvo, dt,
                           alvo > animRec[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
  }

  // Rola so o necessario para a fileira em foco caber inteira na area util —
  // rolagem proporcional ao indice esconderia a primeira fileira antes de o
  // usuario ter chegado nela.
#ifdef NV_TOUCH_UI
  if (buRetratoTelefone()) {
    int i = retFoco();
    if (painel == 1 && retN && !toqueLivreY) {
      float top = retPt(35.0f) + (i / 3) * retPasso();
      float height = retAreaBase() - retAreaTopo();
      if (top < scrollAlvo) scrollAlvo = top;
      if (top + retPasso() > scrollAlvo + height) scrollAlvo = top + retPasso() - height;
    }
  } else
#endif
  if (painel == 1 && nFil > 0) {
    int r = focoRes.fileira;
    float topo = filTopo(r);
    float base = topo + filAlt(r);
#ifdef NV_TOUCH_UI
    if (!layout_rolagem_livre() || !toqueLivreY) {
#endif
      if (topo - scrollAlvo < 0.0f)             scrollAlvo = topo;
      if (base - scrollAlvo > BU_RES_AREA_H)    scrollAlvo = base - BU_RES_AREA_H;
#ifdef NV_TOUCH_UI
    }
#endif

    // Rolagem horizontal da fileira em foco, mesma regra da home.
    float util = BU_DIR - BU_RES_X;
    float passo = buPasso();
    float esq = focoRes.coluna * passo;
    float dir = esq + buCartazW();
    if (fil[r].pessoas && focoRes.coluna < BU_MAX_PESS) {
      esq = pessX[focoRes.coluna]; dir = esq + pessW[focoRes.coluna];
    }
    float alvoX = alvoFilX[r];
    if (dir - alvoX > util) alvoX = dir - util;
    if (esq - alvoX < 0.0f) alvoX = esq;
    if (alvoX < 0.0f) alvoX = 0.0f;
    alvoFilX[r] = alvoX;
  } else {
#ifdef NV_TOUCH_UI
    if (!layout_rolagem_livre() || !toqueLivreY)
#endif
    scrollAlvo = 0.0f;
  }
  // Todas as fileiras andam ate o fim: a que perde o foco no meio do passo nao
  // fica parada entre dois cartazes.
  for (int r = 0; r < nFil; r++) {
#ifdef NV_TOUCH_UI
    if (layout_rolagem_livre() && toqueLivreX[r]) { alvoFilX[r] = scrollX[r]; continue; }
#endif
    scrollX[r] = anim_mola2(&velX[r], scrollX[r], alvoFilX[r], dt, NV_MOLA2_SCROLL);
  }
  if (scrollAlvo < 0.0f) scrollAlvo = 0.0f;
#ifdef NV_TOUCH_UI
  if (buTelefone()) {
    for (int r = 0; r < nFil; r++)
      scrollX[r] = anim_clamp(scrollX[r], 0.0f, toqueBuscaMaxX(r));
    scrollAlvo = anim_clamp(scrollAlvo, 0.0f, toqueBuscaMaxY());
  }
  if (layout_rolagem_livre() && toqueLivreY) scrollY = scrollAlvo = layout_scroll_assentar(scrollY, 0.0f, toqueBuscaMaxY(), dt);
  else
#endif
    scrollY = anim_mola2(&velY, scrollY, scrollAlvo, dt, NV_MOLA2_SCROLL);
#ifdef NV_TOUCH_UI
  if (buTelefone()) scrollY = anim_clamp(scrollY, 0.0f, toqueBuscaMaxY());
#endif
}

// --- Desenho -----------------------------------------------------------------
// Tudo no material da ilha (ajustes_ui_*): vidro ou solido pela escolha do dono.
// Sem contorno em lugar nenhum: foco = superficie mais clara (campo, tile) ou
// pilula no acento (tecla, chip). O corpo do texto e o #F3F2EF do mockup.
#define BU_TX 243, 242, 239, 255

static void buAlvoResultado(GfxRect r, PonteiroFn focar, int a, int b) {
  if (cenaVelha) return;
  if (buTelefone()) {
    float x = fmaxf(r.x, BU_RES_X), y = fmaxf(r.y, BU_RES_Y - 20.0f);
    float dir = fminf(r.x + r.w, BU_DIR);
    float base = fminf(r.y + r.h, BU_RES_Y + BU_RES_AREA_H);
    if (dir > x && base > y) ponteiro_alvo(x, y, dir - x, base - y, focar, NULL, a, b);
  } else {
    ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, BU_RES_Y - 20.0f,
                        BU_RES_Y + BU_RES_AREA_H + 20.0f, focar, NULL, a, b);
  }
}

// Titulo de secao: na TV, frase normal em 24/700 a 66 % (o mesmo do Spotlight na
// tela); fora dela, o kicker de sempre. Devolve a largura.
#define BU_SECAO_ORIGEM txt_papel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT)
static float buSecao(const char *t, float x, float y, float a) {
  if (!layout_tv_ativo()) return ajustes_ui_kicker(t, x, y, a);
  TxtLinha l = txt_linha(txt_papel(NV_TXT_SECTION_SIZE, NV_TXT_SECTION_WEIGHT), t, BU_TX);
  txt_desenhar_alpha(l, x, y, GFX_TOK_A(NV_C_GLASS_FG_66) * a);
  return (float)l.w;
}

static void buCabecalho(int r, float y, float larg) {
  const char *titulo = fil[r].melhor ? i18n("Melhor resultado") : fil[r].titulo;
#ifdef NV_TOUCH_UI
  if (buTelefone()) {
  int origem = !fil[r].melhor && fil[r].origem && fil[r].origem[0];
  int empilhado = origem && (buRetrato() || larg < 760.0f);
  float reserva = origem && !empilhado ? fminf(360.0f, larg * 0.32f) + 16.0f : 0.0f;
  TxtLinha t = txt_linha_corta(buTecladoNativo() ? TXT_ILHA_SECAO : TXT_MINI,
                              titulo, BU_TX, fmaxf(1.0f, larg - reserva));
  txt_desenhar_alpha(t, BU_RES_X, y, 0.45f);
  if (origem) {
    char org[96];
    float x = empilhado ? BU_RES_X : BU_RES_X + fminf((float)t.w, larg - reserva) + 16.0f;
    float w = BU_DIR - x;
    snprintf(org, sizeof org, i18n("de %s"), fil[r].origem);
    if (w > 24.0f) {
      TxtLinha ts = txt_linha_corta(buTecladoNativo() ? TXT_ILHA_CORPO : TXT_ILHA_APOIO,
                                   org, BU_TX, w);
      txt_desenhar_alpha(ts, x, y + (empilhado ? (buTecladoNativo() ? 32.0f : 24.0f) : 0.0f), 0.36f);
    }
  }
  return;
  }
#endif
  {
  float kw = buSecao(titulo, BU_RES_X, y, 1.0f);
  if (!fil[r].melhor && fil[r].origem) {
    char org[96];
    snprintf(org, sizeof org, i18n("de %s"), fil[r].origem);
    const int tv = layout_tv_ativo();
    TxtLinha ts = txt_linha_corta(tv ? BU_SECAO_ORIGEM : TXT_ILHA_APOIO, org, BU_TX, larg - kw - 16.0f);
    txt_desenhar_alpha(ts, BU_RES_X + kw + (tv ? 8.0f : 16.0f), y, tv ? GFX_TOK_A(NV_C_GLASS_FG_66) : 0.36f);
  }
  }
}

static void buPilulaAcento(GfxRect r, float raioPx, float a) {
  float ar, ag, ab;
  if (a <= 0.003f) return;
  if (layout_tv_ativo()) { mot_pilula(r, raioPx, a); return; }
  ajustes_acento(&ar, &ag, &ab);
  gfx_rect((GfxRect){ r.x - 14, r.y - 2, r.w + 28, r.h + 30 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
           ar, ag, ab, 0.32f * a);
  gfx_cor(r, raioPx / r.h, ar, ag, ab, a);
}

// Neutro da tecla/chip em repouso: branco 7-8% no vidro, #202127/#24262C no solido.
static void buNeutro(GfxRect r, float raioPx, float vidA, float a) {
  const float g = gfx_opacidade_grupo;
  gfx_opacidade_grupo = g * a;
  // Solido na TV: o tom do Spotlight; o de Ajustes sumia no fundo escuro desta tela.
  if (layout_tv_ativo() && !ajustes_vidro()) gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(NV_C_SOLID_CHIP), 1.0f);
  else ajustes_ui_neutro(r, raioPx, vidA);
  gfx_opacidade_grupo = g;
}

static void buArte(GfxRect r, const char *url, float raioPx, float a) {
  float raio = raioPx / r.h;
  GLuint tex = (url && url[0]) ? tex_obter_larg(url, r.w) : 0;
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    if (layout_tv_ativo()) gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, a);
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_tex_aspect_atual = 0.0f;
  } else if (url && url[0] && !tex_falhou(url))
    gfx_esqueleto(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
  else
    gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
}

static GfxRect buCampoRect(void) {
  GfxRect c = { buX(), buTopoEsq(), BU_COL_W, BU_CAMPO_H };
  if (buCampoTopo()) {   // metade da largura, centrado sobre os resultados
    c.w = fminf(c.w, celLivre ? 800.0f : fminf(960.0f, ANC(960.0f)));
    c.x = (buX() + buDir() - c.w) * 0.5f;
    // A ilha do relogio cresce com um aviso (e mais ainda aberta): a ponta direita do
    // campo recua com ela, no mesmo passo, e o texto nao sai do lugar.
    float ix, iy, iw, ih;
    if (layout_tv_ativo() && ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih)) {
      // A 90% a ilha e a pagina medem na mesma camada (ilha_rect nao e px real).
      if (ix > NV_TELA_W * 0.5f && iy < c.y + c.h && iy + ih > c.y)
        c.w = fmaxf(420.0f, fminf(c.w, ix - 20.0f - c.x));
    }
  }
  return c;
}

static void desenharPilulaDigitando(GfxRect ref, int topoDireita) {
  char nome[COMP_NOME_MAX], frase[128];
  if (!companion_digitando_nome(nome, sizeof nome) || !nome[0]) return;
  snprintf(frase, sizeof frase, i18n("%s digitando"), nome);
  TxtLinha tl = txt_linha_corta_bruta(TXT_ILHA_HORA, frase, 243, 242, 239, 255,
                                      fmaxf(120.0f, ref.w - 44.0f));
  float ph = fmaxf(26.0f, (float)tl.h + 8.0f);
  float pw = fminf(ref.w, (float)tl.w + 34.0f);
  float px = topoDireita ? ref.x + ref.w - pw : ref.x;
  float py = topoDireita ? ref.y + (ref.h - ph) * 0.5f
                         : (ref.y >= ph + 10.0f ? ref.y - ph - 6.0f : ref.y + ref.h + 6.0f);
  GfxRect pill = { px, py, pw, ph };
  ajustes_ui_ilha(pill, ph * 0.5f, 0);
  gfx_cor((GfxRect){ pill.x + 11.0f, pill.y + (pill.h - 7.0f) * 0.5f, 7.0f, 7.0f },
          0.5f, 0.24f, 0.80f, 0.45f, 0.95f);
  txt_desenhar_alpha(tl, pill.x + 24.0f, pill.y + (pill.h - (float)tl.h) * 0.5f, 0.92f);
}

#ifdef NV_TOUCH_UI
// Retrato de telefone (mock ios-02-search): titulo, campo, chips, grade 3 colunas, teclado.
static void retCelula(int i, float x, float y, float w, Uint32 agora, float y0, float y1) {
  int r = retR[i], c = retC[i];
  float f = c < BU_MAX_POR_FIL ? animRes[r][c] : 0.0f;
  float entra = filEntraEm[r] ? revela_entra(filEntraEm[r], revela_onda_atraso(i % 3, 0), agora) : 1.0f;
  float grupo = gfx_opacidade_grupo, esc = 1.0f + 0.05f * f;
  int ehPess = fil[r].pessoas;
  float h = ehPess ? w : w * 1.5f;
  GfxRect p = { x - w * (esc - 1.0f) * 0.5f, y - h * (esc - 1.0f) * 0.5f + (1.0f - entra) * NV_ENTRA_DY,
                w * esc, h * esc };
  const char *tit, *sub = "";
  if (ehPess) {
    tit = pess[fil[r].itens[c]].nome;
  } else {
    const CatItem *ci = cat_item(fil[r].itens[c]);
    if (!ci) return;
    tit = ci->titulo; sub = ci->meta;
  }
  ponteiro_alvo_faixa(x, y, w, retPasso() - retPt(10.0f), y0, y1, ponteiroResultado, NULL, r, c);
  gfx_opacidade_grupo = grupo * entra;
  if (ehPess) {
    { const char *ft = pess[fil[r].itens[c]].foto;
      if (ft[0] && !tex_falhou(ft)) buArte(p, ft, p.h * 0.5f, 1.0f);
      else {
        gfx_cor(p, 0.5f, 0.20f, 0.205f, 0.225f, 1.0f);
        gfx_icone((GfxRect){ p.x + p.w * 0.25f, p.y + p.h * 0.25f, p.w * 0.5f, p.h * 0.5f }, "aj_user-round", 0.78f, 0.79f, 0.82f, 1.0f);
      } }
  } else {
    const CatItem *ci = cat_item(fil[r].itens[c]);
    const char *arte = posterprov_card_addon(ci->origem, ci->imdb, ci->tmdb, ci->tipo, ci->poster);
    GLuint tex;
    float raio = retPt(10.0f) / p.h, aArte;
    if (!arte[0]) arte = ci->backdrop[0] ? ci->backdrop : NULL;
    tex = arte ? tex_obter_larg(arte, p.w) : 0;
    aArte = revela_arte(&revRes[r][c], tex != 0, agora);
    if (tex) {
      if (aArte < 0.999f) gfx_cor(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
      gfx_tex_aspect_atual = tex_aspecto(arte);
      gfx_rect(p, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, aArte);
      gfx_tex_aspect_atual = 0.0f;
    } else if (arte && !tex_falhou(arte))
      gfx_esqueleto(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    else gfx_cor(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    if (painel == 1 && focus_indice(&focoRes, r, c)) {
      itemFoco.indice = fil[r].itens[c]; itemFoco.rect = p;
      itemFoco.arte = ci->backdrop[0] ? ci->backdrop : ci->poster;
      itemFoco.titulo = ci->titulo; itemFoco.genero = ci->genero; itemFoco.meta = ci->meta;
      temItemFoco = 1;
    }
  }
  retTxt(TXT_ILHA_NOME, 24.0f, 13.0f, tit, x, y + h + retPt(14.0f), w, 0, 243, 242, 239, anim_mistura(0.85f, 1.0f, f));
  if (sub[0]) retTxt(TXT_ILHA_META, 19.0f, 11.5f, sub, x, y + h + retPt(31.0f), w, 0, 243, 242, 239, 0.5f);
  gfx_opacidade_grupo = grupo;
}

static void desenhaBuscaRetrato(Uint32 agora) {
  float cw = NV_TELA_W - ANC(nv_inset_d), mg = retPt(20.0f), ar, ag, ab;
  float areaT = retAreaTopo(), areaB = retAreaBase();
  GfxRect c = { mg, retPt(111.0f), cw - 2.0f * mg, retPt(45.0f) };
  float x, ico = retPt(20.0f);
  ajustes_acento(&ar, &ag, &ab);
  temItemFoco = 0;
  retMonta();
  // Titulo
  retTxt(TXT_ILHA_TITULO, 40.0f, 30.0f, i18n("Buscar"), mg, retPt(82.0f), cw - 2.0f * mg, 0, 243, 242, 239, 1.0f);
  desenharPilulaDigitando((GfxRect){ mg, retPt(66.0f), cw - 2.0f * mg, retPt(32.0f) }, 1);
  // Campo
  ajustes_ui_ilha(c, c.h * 0.5f, 0);
  ponteiro_alvo(c.x, c.y, c.w, fmaxf(c.h, retPt(44.0f)), retCampo, NULL, 1, 0);
  { float ci = 0.62f + 0.30f * animCampo;
    gfx_icone((GfxRect){ c.x + retPt(14.0f), c.y + (c.h - ico) * 0.5f, ico, ico }, "menu_search", ci, ci, ci + 0.01f, 1.0f); }
  x = c.x + retPt(14.0f) + ico + retPt(10.0f);
  if (nConsulta) {
    x += retTxt(TXT_ILHA_NOME, 24.0f, 17.0f, consulta, x, c.y + c.h * 0.5f, c.x + c.w - x - retPt(14.0f), 0, 243, 242, 239, 1.0f);
  } else {
    retTxt(TXT_ILHA_NOME, 24.0f, 17.0f, i18n("Títulos, pessoas"), x, c.y + c.h * 0.5f, c.x + c.w - x - retPt(14.0f), 0, 243, 242, 239, 0.42f);
  }
  if (painel == 0 && (nConsulta > 0 || campoFoco == 1) && (agora / 500) % 2 == 0)
    gfx_cor((GfxRect){ nConsulta ? x + retPt(2.0f) : x, c.y + (c.h - retPt(22.0f)) * 0.5f, retPt(1.5f), retPt(22.0f) },
            0.5f, ar, ag, ab, 1.0f);
  // Chips
  x = mg;
  for (int i = 0; i < 4; i++) {
    const char *s = i18n(RET_CHIPS[i]);
    float w = retLargTxt(TXT_ILHA_GENERO, 17.0f, 14.0f, s) + retPt(28.0f), h = retPt(30.0f);
    GfxRect b = { x, retPt(170.0f), w, h };
    float m = ANC(RET_ALVO_MIN), k = i == retFiltro ? 1.0f : 0.0f;
    GfxRect t = b;
    if (t.w < m) { t.x -= (m - t.w) * 0.5f; t.w = m; }
    if (t.h < m) { t.y -= (m - t.h) * 0.5f; t.h = m; }
    ponteiro_alvo(t.x, t.y, t.w, t.h, NULL, retChip, i, 0);
    buNeutro(b, h * 0.5f, 0.07f, 1.0f - k);
    buPilulaAcento(b, h * 0.5f, k);
    retTxt(TXT_ILHA_GENERO, 17.0f, 14.0f, s, b.x + w * 0.5f, b.y + h * 0.5f, w, 1,
           k > 0.5f ? ajustes_tinta_foco() : 243, k > 0.5f ? ajustes_tinta_foco() : 242,
           k > 0.5f ? ajustes_tinta_foco() : 239, 1.0f);
    x += w + retPt(8.0f);
  }
  // Resultados
  gfx_recorte(0, areaT, NV_TELA_W, areaB - areaT);
  if (retN == 0) {
    const char *t1 = nConsulta >= 2 ? "Nenhum título recebido" : "O que vamos assistir?";
    const char *t2 = nConsulta >= 2 ? "Os resultados dos addons aparecem aqui."
                                    : "Digite ao menos 2 letras de um filme ou série.";
    float my = areaT + (areaB - areaT) * 0.42f;
    retTxt(TXT_ILHA_SECAO, 22.0f, 18.0f, i18n(t1), cw * 0.5f, my, cw - 2.0f * mg, 1, 243, 242, 239, 1.0f);
    retTxt(TXT_ILHA_GENERO, 17.0f, 13.0f, i18n(t2), cw * 0.5f, my + retPt(24.0f), cw - 2.0f * mg, 1, 243, 242, 239, 0.55f);
  } else {
    char hd[96];
    float colW = retPt(107.0f), gap = (cw - 2.0f * mg - 3.0f * colW) * 0.5f, y0 = areaT + retPt(35.0f) - scrollY;
    snprintf(hd, sizeof hd, "%s · %d", i18n("RESULTADOS"), retN);
    retTxt(TXT_ILHA_GENERO, 17.0f, 12.0f, hd, mg, areaT + retPt(16.0f) - scrollY, cw - 2.0f * mg, 0, 243, 242, 239, 0.55f);
    for (int i = 0; i < retN; i++) {
      float y = y0 + (i / 3) * retPasso();
      if (y > areaB || y + retPasso() < areaT) continue;
      retCelula(i, mg + (i % 3) * (colW + gap), y, colW, agora, areaT, areaB);
    }
  }
  gfx_sem_recorte();
  // Teclado
  if (retTec) {
    int linhas = kbFil + 1;
    float pad = retPt(10.0f), kh = retPt(44.0f), kg = retPt(5.0f), top = retTecTopo();
    GfxRect ilha = { retPt(8.0f), top, cw - retPt(16.0f), NV_TELA_H - ANC(nv_inset_b) - top };
    char rot[8];
    ajustes_ui_ilha(ilha, retPt(16.0f), 0);
    for (int f = 0; f < linhas; f++) {
      int n = KB_COLUNAS[f];
      float kw = (ilha.w - 2.0f * pad - (n - 1) * kg) / n;
      for (int cc = 0; cc < n; cc++) {
        float k = animTecla[f][cc], tom;
        const char *s;
        int colunaTela = f < kbFil && layoutKb == KB_LAYOUT_ARABE && !pagSim ? n - 1 - cc : cc;
        GfxRect t = { ilha.x + pad + colunaTela * (kw + kg), top + pad * 0.5f + f * (kh + kg), kw, kh };
        ponteiro_alvo(t.x, t.y, t.w, t.h, ponteiroTecla, NULL, f, cc);
        buNeutro(t, retPt(9.0f), 0.07f, 1.0f - k);
        buPilulaAcento(t, retPt(9.0f), k);
        if (f < kbFil) { snprintf(rot, sizeof rot, "%s", kbTeclas[f * BU_KB_COLS + cc]); s = rot; }
        else s = cc == 0 ? i18n("espaço") : cc == 1 ? i18n("apagar") : cc == 2 ? i18n("limpar")
               : cc == 3 ? (pagSim ? "abc" : "?!#") : kbb_rotulo(kbb_proximo(layoutKb));
        tom = anim_mistura(243.0f, (float)ajustes_tinta_foco(), k);
        if (f < kbFil) retTxt(TXT_G26B, 26.0f, 17.0f, s, t.x + kw * 0.5f, t.y + kh * 0.5f, kw, 1, (int)tom, (int)tom, (int)tom, 1.0f);
        else retTxt(TXT_AJ_SEG, 20.0f, 11.0f, s, t.x + kw * 0.5f, t.y + kh * 0.5f, kw, 1, (int)tom, (int)tom, (int)tom, 1.0f);
      }
    }
  }
}
#endif

typedef struct {
  GfxRect voz, celular;
  float fimTexto;
} BuBarra;

// O bidi muda a ordem do texto, nao a posicao dos discos na barra.
static BuBarra buBarra(GfxRect c, int temVoz, int temComp) {
  const float vao = layout_tv_ativo() ? 12.0f : 10.0f;
  float d = c.h - 2.0f * vao, y = c.y + vao;
  float cx = c.x + c.w - vao - d;
  float mx = temComp ? cx - vao - d : cx;
  float fim = temVoz ? mx - 10.0f : temComp ? cx - 10.0f : c.x + c.w;
  return (BuBarra){ { mx, y, d, d }, { cx, y, d, d }, fim };
}

int busca_botoes_acessiveis(BuscaBotao out[3]) {
  if (!out || !layout_tv_ativo() || celLivre || !buTecladoNativo() || !buCampoVisivel()) return 0;
  // Outra camada e dona da entrada: teclado/voz do sistema, folha do celular,
  // Spotlight ou a tela saindo. A barra por baixo nao se anuncia nem age.
  if (sair || st_estado() != ST_PARADO || celb_aberto() || spot_aberto()) return 0;
  TXT_INI();
  GfxRect campo = buCampoRect();
  int voz = st_voz_disponivel(), celular = buCelDisponivel();
  BuBarra barra = buBarra(campo, voz, celular);
  campo.w = barra.fimTexto - campo.x;
  int foco = busca_foco_campo();
  int n = 0;
  out[n++] = (BuscaBotao){ BUSCA_CAMPO, i18n("Buscar"), consulta, campo, foco == BUSCA_CAMPO };
  if (voz)
    out[n++] = (BuscaBotao){ BUSCA_FALAR, i18n("Falar"), NULL, barra.voz, foco == BUSCA_FALAR };
  if (celular)
    out[n++] = (BuscaBotao){ BUSCA_CELULAR, i18n("Digitar pelo celular"), NULL, barra.celular, foco == BUSCA_CELULAR };
  float s = gfx_escala_txt();
  for (int i = 0; i < n; i++) {
    GfxRect r = out[i].limites;
    out[i].limites = (GfxRect){ r.x * s, r.y * s, r.w * s, r.h * s };
  }
  TXT_FIM();
  return n;
}

int busca_acao_acessivel(BuscaAlvo alvo, int ativar) {
  BuscaBotao botoes[3];
  int n = busca_botoes_acessiveis(botoes);
  for (int i = 0; i < n; i++) {
    if (botoes[i].alvo != alvo) continue;
    focarCampoPonteiro(alvo, 0);
    if (ativar) campoOk();
    return 1;
  }
  return 0;
}

// Ilha do campo: lupa, texto 28/500, cursor no acento; com teclado/voz do
// sistema (Android) o campo e alvo de foco e o microfone/celular entram no fim.
#ifdef NV_DESKTOP_UI
static void desktopLimpar(int a,int b) { (void)a;(void)b; busca_desktop_editar(""); }
#endif
static void desenhaCampo(Uint32 agora) {
  GfxRect c = { buX(), buTopoEsq(), BU_COL_W, BU_CAMPO_H };
#ifdef NV_DESKTOP_UI
  if (BU_DESKTOP) {
    if (desktop_native_search(consulta, c.x/NV_TELA_W, c.y/NV_TELA_H, c.w/NV_TELA_W, c.h/NV_TELA_H)) return;
    // GL readback cannot composite AppKit; keep the same compact query surface.
    ajustes_ui_neutro(c, c.h*.5f, .08f);
    gfx_icone((GfxRect){c.x+12,c.y+16,20,20}, "mt_busca", .8f,.8f,.8f,1);
    TxtLinha line=txt_linha_corta(TXT_ILHA_META, nConsulta?consulta:i18n("Buscar"), BU_TX, c.w-90);
    txt_desenhar_alpha(line,c.x+44,c.y+(c.h-line.h)*.5f,nConsulta?1:.5f);
    ponteiro_alvo(c.x,c.y,c.w-44,c.h,focarCampoPonteiro,NULL,1,0);
    if(nConsulta) {
      GfxRect clear={c.x+c.w-38,c.y+16,20,20};
      gfx_icone(clear,"aj_x",.75f,.75f,.75f,1);
      ponteiro_alvo(clear.x-8,c.y,36,c.h,NULL,desktopLimpar,0,0);
    }
    return;
  }
#endif
  if (buCampoTopo()) c = buCampoRect();
  TxtEstilo estilo = buTecladoNativo() ? TXT_HEADLINE : TXT_CALLOUT;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  const float raioCampo = layout_tv_ativo() ? c.h * 0.5f : 38.0f;
  ajustes_ui_ilha(c, raioCampo, 0);
  if (layout_tv_ativo()) mot_ilha_luz(c, raioCampo, 1.0f);
  { int temIme = st_ime_disponivel(), temVoz = st_voz_disponivel(),
        temCel = celb_digitar_disponivel(), temComp = buCelDisponivel();
    BuBarra barra = buBarra(c, temVoz, temComp);
    float d = barra.celular.w, my = barra.celular.y;
    float cx = barra.celular.x, mx = barra.voz.x, fim = barra.fimTexto;
    if ((temIme || buCursorApp()) && animFocoCampo > 0.01f) {
      const float g = gfx_opacidade_grupo;
      gfx_opacidade_grupo = g * animFocoCampo;
      ajustes_ui_foco_linha(c, raioCampo);
      gfx_opacidade_grupo = g;
    }
    if (temIme && ponteiro_ativo())
      ponteiro_alvo(c.x, c.y, (buUmaColuna() ? fminf(fim + 4.0f, c.x + c.w) : fim + 4.0f) - c.x,
                    c.h, focarCampoPonteiro, NULL, 1, 0);
    if (temCel)
      celb_botao(CELB_BUSCA, barra.celular, painel == 0 && campoFoco == 3,
                 focarCampoPonteiro, 3, 0, 1.0f);
    else if (temComp) {
      float k = animCel;
      GfxRect bc = barra.celular;
      if (ponteiro_ativo()) ponteiro_alvo(cx - 4, c.y, d + 14, c.h, focarCampoPonteiro, NULL, 3, 0);
      buNeutro(bc, d * 0.5f, 0.08f, 1.0f - k);
      if (k > 0.01f) buPilulaAcento(bc, d * 0.5f, k);
      { float t = anim_mistura(220.0f, (float)ajustes_tinta_foco(), k) / 255.0f;
        gfx_icone((GfxRect){ cx + d * 0.27f, my + d * 0.27f, d * 0.46f, d * 0.46f },
                  "aj_smartphone", t, t, t, 1.0f); }
    }
    if (temComp && companion_conectado_n() > 0) {
      gfx_cor((GfxRect){ cx + d - 10.0f, my + 2.0f, 8.0f, 8.0f },
              0.5f, 0.24f, 0.80f, 0.45f, 1.0f);
    }
    if (temVoz) {
      int ouve = vozBusca();
      float k = ouve ? 1.0f : animMic;
      GfxRect m = barra.voz;
      if (ponteiro_ativo()) ponteiro_alvo(mx - 4, c.y, d + 14, c.h, focarCampoPonteiro, NULL, 2, 0);
      buNeutro(m, d * 0.5f, 0.08f, 1.0f - k);
      if (k > 0.01f) {
        if (ouve) gfx_rect((GfxRect){ mx - 12, my - 12, d + 24, d + 24 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
                           ar, ag, ab, 0.4f * st_nivel() * k);
        buPilulaAcento(m, d * 0.5f, k);
      }
      { float t = anim_mistura(220.0f, (float)ajustes_tinta_foco(), k) / 255.0f;
        gfx_icone((GfxRect){ mx + d * 0.27f, my + d * 0.27f, d * 0.46f, d * 0.46f }, "aj_mic", t, t, t, 1.0f); }
    }
    { float ci = 0.62f + 0.30f * animCampo;
      gfx_icone((GfxRect){ c.x + BU_CAMPO_PADX, c.y + (c.h - 28.0f) * 0.5f, 28.0f, 28.0f },
                "menu_search", ci, ci, ci + 0.01f, 1.0f); }
    if (celLivre) {   // quem esta escrevendo, na ponta do campo
      char nome[COMP_NOME_MAX], frase[128];
      if (companion_digitando_nome(nome, sizeof nome) && nome[0]) {
        TxtLinha q;
        snprintf(frase, sizeof frase, i18n("%s digitando"), nome);
        q = txt_linha_corta_bruta(txt_papel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), frase, 243, 242, 239, 255, 260.0f);
        fim -= q.w + 26.0f;
        gfx_cor((GfxRect){ fim, c.y + (c.h - 10.0f) * .5f, 10.0f, 10.0f }, .5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), 1.0f);
        txt_desenhar_alpha(q, fim + 18.0f, c.y + (c.h - q.h) * .5f, GFX_TOK_A(NV_C_GLASS_FG_66));
        fim -= 12.0f;
      }
    }
    { float tx = c.x + BU_CAMPO_PADX + 28.0f + (layout_tv_ativo() ? 18.0f : 16.0f);
      float maxW = fim - tx - 14.0f;
      if (buUmaColuna()) gfx_recorte(tx - 8.0f, c.y + 4.0f, fim - tx, c.h - 8.0f);
      const char *av = st_dono() == ST_BUSCA ? st_aviso() : "";
      float cursorX = nConsulta ? tx + 5.0f : tx - 5.0f;
      static float campoRolagem;
      if (nConsulta && (!av[0] || layout_tv_ativo())) {
        motConvite.t[0][0] = motConvite.t[1][0] = 0;
        TxtLinha l = txt_linha(estilo, consulta, BU_TX);
        char antes[BU_MAX_CONSULTA * 2];
        // Cursor no MEIO do texto (Esquerda/Direita no teclado do sistema, .tpk):
        // no vao entre as letras, nao por cima da seguinte.
        int meio = st_cursor_prefixo(ST_BUSCA, consulta, antes, sizeof antes);
        if (!meio && cursorApp >= 0) {   // cursor do teclado do app
          size_t b = busca_byte_cursor(consulta, cursorApp);
          memcpy(antes, consulta, b); antes[b] = 0; meio = 1;
        }
        int cur = cursorApp >= 0 ? cursorApp : meio ? busca_codepoints(antes) : busca_codepoints(consulta);
        float pos = campoCursorPosicaoX(estilo, cur);
        float largura = (float)l.w;
        float margem = 6.0f;
        if (largura <= maxW || pos <= 0.0f) campoRolagem = 0.0f;
        else {
          float maxRolagem = largura - maxW;
          int total = busca_codepoints(consulta);
          if (cur <= 0) campoRolagem = 0.0f;
          else if (cur >= total) campoRolagem = maxRolagem;
          else {
            if (campoRolagem > 0.0f && pos < campoRolagem + margem) campoRolagem = pos - margem;
            if (pos > campoRolagem + maxW - margem) campoRolagem = pos - (maxW - margem);
            if (campoRolagem > maxRolagem) campoRolagem = maxRolagem;
            if (campoRolagem < 0.0f) campoRolagem = 0.0f;
          }
        }
        if (largura > maxW) {
          GfxRecorteAnt rec = gfx_recorte_dentro(tx - 1.0f, c.y + 4.0f, maxW + 4.0f, c.h - 8.0f);
          txt_desenhar(l, tx - campoRolagem, c.y + (c.h - l.h) * 0.5f);
          gfx_recorte_voltar(rec);
        } else {
          txt_desenhar(l, tx, c.y + (c.h - l.h) * 0.5f);
        }
        cursorX = tx + pos - campoRolagem;
        if (cursorX < tx + 1.0f) cursorX = tx + 1.0f;
        if (cursorX > tx + maxW + 1.0f) cursorX = tx + maxW + 1.0f;
      } else {
        campoRolagem = 0.0f;
        if (layout_tv_ativo()) {   // o que o microfone tem a dizer sai do campo: buAvisoPasso
          int ouve = vozBusca() && st_estado() != ST_PERMISSAO;
          mot_texto(&motConvite, estilo, ouve ? i18n("Ouvindo…") : i18n("Títulos, pessoas"), tx, c.y + c.h * 0.5f, maxW,
                    GFX_TOK_A(NV_C_GLASS_FG_66), anim_dt_quadro);
        } else {
        const char *ph = vozBusca() ? i18n("Ouvindo…") : av[0] ? i18n(av) : "Títulos, pessoas";
        TxtLinha l = txt_linha_corta(estilo, ph, 255, av[0] && !vozBusca() ? 200 : 243,
                                     av[0] && !vozBusca() ? 140 : 239, 255, maxW);
        txt_desenhar_alpha(l, tx, c.y + (c.h - l.h) * 0.5f,
                           av[0] ? 0.9f : 0.42f);
        }
      }
      if (painel == 0 && (nConsulta > 0 || campoFoco == 1))
        ajustes_ui_cursor(cursorX, c.y + c.h * 0.5f, layout_tv_ativo() ? 22.0f : 30.0f, agora, 1.0f);
      if (buUmaColuna()) gfx_sem_recorte();
    }
  }
}

#ifdef NV_TV_ATK
static int leitorGrade(void) {
  return layout_tv_ativo() && !sair && !celb_aberto() && !spot_aberto() && st_estado() == ST_PARADO &&
         !buTecladoNativo() && !buSoSistema() && !buPainelCel();
}

static int leitorEscolher(int f, int c, int ativar) {
  if (!leitorGrade() || f < 0 || f > kbFil || c < 0 || c >= KB_COLUNAS[f]) return 0;
  TXT_INI();
  ponteiroTecla(f, c);
  if (ativar) aplicarTecla();
  TXT_FIM();
  return 1;
}
#endif

// Ilha do teclado: teclas de 72 (raio 20), a focada na pilula do acento.
static void desenhaTeclado(void) {
  if (buTecladoNativo() || buSoSistema()) return;
  char rotulo[8];
  int linhas = kbFil + 1;
  GfxRect ilha = { BU_KB_X, BU_KB_Y, BU_COL_W,
                   2.0f * BU_KB_PAD + linhas * BU_TECLA_W + (linhas - 1) * BU_TECLA_GAP };
  ajustes_ui_ilha(ilha, layout_tv_ativo() ? NV_R_ISLAND : 32.0f, 0);
  if (layout_tv_ativo()) mot_ilha_luz(ilha, NV_R_ISLAND, 1.0f);
  if (buPainelCel()) {
    const DcMedida m = { 1.0f, TXT_V3_LN_B, txt_papel(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), TXT_VOD_22B };
    dc_desenhar(&dcBu, (GfxRect){ ilha.x + BU_KB_PAD, ilha.y + BU_KB_PAD, ilha.w - 2 * BU_KB_PAD, ilha.h - 2 * BU_KB_PAD }, &m,
                painel == 0 && !campoFoco, ponteiroCelular, 1.0f);
    return;
  }
#ifdef NV_TV_ATK
  int expor = leitor_ativo && leitorGrade() && !gfx_transformado();
  if (expor) leitor_painel(i18n("Buscar"), consulta, leitorEscolher);
#endif
  // Duas passadas na TV: a tecla em foco cresce por cima das vizinhas.
  for (int passe = 0; passe < (layout_tv_ativo() ? 2 : 1); passe++)
  for (int f = 0; f <= kbFil; f++) {
    for (int c = 0; c < KB_COLUNAS[f]; c++) {
      float k = animTecla[f][c];
      const int focada = painel == 0 && !campoFoco && focus_indice(&focoKb, f, c);
      if (layout_tv_ativo() && (passe == 1) != (k > 0.01f)) continue;
      GfxRect t = retanguloTecla(f, c);
      ponteiro_alvo(t.x, t.y, t.w, t.h, ponteiroTecla, NULL, f, c);
      const int mot = mot_ini(t, &movTecla[f][c], focada ? &motTecla : NULL, NV_MV_FOCO_BOTAO, mot_vizinho(movTecla[f], KB_COLUNAS[f], c));
      buNeutro(t, BU_TECLA_RAIO, 0.07f, 1.0f - k);
      mot_brilho_s = focada ? motTecla.idade : -1.0f;
      buPilulaAcento(t, BU_TECLA_RAIO, k);
      mot_brilho_s = -1.0f;
      const char *s;
      if (f < kbFil) {
        snprintf(rotulo, sizeof rotulo, "%s", kbTeclas[f * BU_KB_COLS + c]);
        s = rotulo;
      } else s = (c == 0) ? i18n("espaço") : (c == 1 ? i18n("apagar")
               : (c == 2 ? i18n("limpar") : c == 3 ? (pagSim ? "abc" : "?!#")
               : (kbb_rotulo(kbb_proximo(layoutKb)))));
#ifdef NV_TV_ATK
      // A ordem logica independe das duas passadas e da inversao em arabe.
      if (expor) leitor_botao(f == kbFil ? kbN + c : f * kbCols + c,
                              f, c, f < kbFil ? kbTeclas[f * kbCols + c] : s,
                              focada, t, gfx_escala_txt());
#endif
      // The tone eases every frame while focus moves: tint the cached white
      // line at draw time instead of rasterizing one line per tone.
      float tom = anim_mistura(243.0f, (float)ajustes_tinta_foco(), k) / 255.0f;
      const int tv = layout_tv_ativo();
      if (tv && f == kbFil && c < 2) {   // espaco e apagar sao simbolos: iguais em qualquer idioma
        gfx_icone((GfxRect){ t.x + (t.w - 30.0f) * 0.5f, t.y + (t.h - 30.0f) * 0.5f, 30.0f, 30.0f },
                  c ? "aj_delete" : "aj_space", tom, tom, tom, 1.0f);
        mot_fim(mot);
        continue;
      }
      if (tv && f == kbFil && c == 2)
        kbLimparW = (float)txt_linha(txt_papel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT), s, 255, 255, 255, 255).w;
      TxtLinha l = f < kbFil ? txt_linha(tv ? txt_papel(28, 500) : TXT_G26B, s, 255, 255, 255, 255)
                             : txt_linha_corta(tv ? txt_papel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT) : TXT_AJ_SEG,
                                               s, 255, 255, 255, 255, t.w - 8.0f);
      txt_desenhar_tom(l, t.x + (t.w - l.w) * 0.5f, t.y + (t.h - l.h) * 0.5f, tom, tom, tom, 1.0f);
      mot_fim(mot);
    }
  }

}

// Enquanto a resposta nao vem: o lugar do melhor resultado e dos cartazes, nas
// mesmas medidas, para nada pular quando eles chegam.
static void desenhaEspera(void) {
  #define ESP(x, y, w, h, raio) gfx_esqueleto((GfxRect){ (x), (y), (w), (h) }, (raio) / (h), NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.62f)
  const float y = BU_RES_Y + avDesce.x, k = gfx_poster_k(), ay = y + BU_KICK_H + BU_MELHOR_PAD;
  const float tx = BU_RES_X + 330.0f * k + 28.0f, my = ay + 93.0f * k, cw = buCartazW();
  const float cy = y + BU_KICK_H + BU_MELHOR_H + BU_SECAO_GAP + BU_KICK_H + 8.0f;
  buSecao(i18n("Buscando nos seus addons…"), BU_RES_X, y + ANC(4.0f), 1.0f);
  ESP(BU_RES_X, ay, 330.0f * k, 186.0f * k, (float)NV_R_BADGE);
  ESP(tx, my - 52.0f, 300.0f, 36.0f, 8.0f);
  ESP(tx, my - 2.0f, 220.0f, 20.0f, 8.0f);
  ESP(tx, my + 32.0f, 160.0f, 20.0f, 8.0f);
  for (float x = BU_RES_X; x < BU_DIR; x += buPasso()) ESP(x, cy, cw, cw * 1.5f, (float)NV_R_TILE);
  #undef ESP
}
static void desenhaVazio(void) {
  const int longo = cenaVelha ? cenaAnt.vazioLongo : nConsulta >= 2;
  if (layout_tv_ativo() && longo) {   // sem nada: so o aviso do alto (buAv)
    if (buscandoTela) {
      gfx_recorte(BU_RES_X - 30.0f, BU_RES_Y - 20.0f, (BU_DIR - BU_RES_X) + 60.0f, BU_RES_AREA_H + 40.0f);
      desenhaEspera();
      gfx_sem_recorte();
    }
    return;
  }
  const char *t1 = longo ? "Nenhum título recebido" : "O que vamos assistir?";
  const char *t2 = longo ? "Os resultados dos addons aparecem aqui."
                             : "Digite ao menos 2 letras de um filme ou série.";
  float larg = fmaxf(1.0f, BU_DIR - BU_RES_X);
  if (!buTelefone()) {
    float cw = fminf(fmaxf(320.0f, larg - 40.0f), 760.0f);
    float ch = longo ? 320.0f : 270.0f;
    GfxRect panel = { BU_RES_X + (larg - cw) * 0.5f, BU_RES_Y + 120.0f + avDesce.x, cw, ch };
    t21_estado(panel, T21_EMPTY, "aj_search", t1, t2, NULL, (float)SDL_GetTicks() * 0.001f, 1.0f);
    if (longo)
      txt_bloco_corta(TXT_ILHA_GENERO, "Se não aparecerem, confira a conexão ou tente outro nome.",
                      T21_TEXT_R, T21_TEXT_G, T21_TEXT_B,
                      panel.x + T21_SHEET_PAD, panel.y + panel.h - 56.0f,
                      panel.w - 2.0f * T21_SHEET_PAD, 24.0f, 0.45f, 2);
    return;
  }
  TxtLinha l1 = txt_linha_corta(TXT_ILHA_TITULO, t1, BU_TX, larg);
  TxtLinha l2 = txt_linha_corta(TXT_ILHA_CORPO, t2, BU_TX, larg);
  float cx = BU_RES_X + (BU_DIR - BU_RES_X) * 0.5f;
  float y = BU_RES_Y + 220.0f;
  txt_desenhar(l1, cx - l1.w * 0.5f, y);
  txt_desenhar_alpha(l2, cx - l2.w * 0.5f, y + l1.h + 14.0f, 0.55f);
  if (longo) {
    TxtLinha ajuda = txt_linha_corta(TXT_ILHA_GENERO,
        "Se não aparecerem, confira a conexão ou tente outro nome.", BU_TX, larg);
    txt_desenhar_alpha(ajuda, cx - ajuda.w * 0.5f, y + l1.h + l2.h + 36.0f, 0.42f);
  }
}

// Buscas recentes: chips de 56 (o .chip do mockup), em linhas que quebram na
// borda; foco = pilula no acento; o filete enche enquanto o OK segura.
// TV: cartoes com a capa do que a pesquisa trouxe, na mesma linguagem da lista do
// Spotlight (miniatura, termo, legenda) e com a placa clara no foco.
static void desenhaRecentesTv(Uint32 agora, float dy) {
  static struct { char termo[BUSCASREC_TERMO], arte[NV_ARTE_URL_MAX], sub[200]; int redonda; } capa[5];
  static unsigned rev; static int nRev = -1;
  const int n = recentesN();
  const float pad = 12.0f, h = 72.0f, vao = 8.0f, x0 = BU_RES_X - pad, w = (BU_DIR + pad - x0 - 2.0f * pad) / 3.0f, y0 = BU_REC_Y + dy;
  const int renova = rev != cat_revisao_itens() || nRev != n;
  rev = cat_revisao_itens(); nRev = n;
  buSecao(i18n("Buscas recentes"), BU_RES_X, BU_RES_Y + dy, 1.0f);
  nRecLayout = 0;
  for (int i = 0; i <= n && i < BU_REC_ITENS; i++) {
    const int foc = !cenaVelha && painel == 2 && i == focoRec;
    const float f = cenaVelha ? 0.0f : animRec[i], lado = 40.0f, ah = h - 2.0f * pad;
    GfxRect r = { x0 + (float)(i % 3) * (w + pad), y0 + (float)(i / 3) * (h + vao), w, h }, m = { r.x + pad, r.y + pad, lado, ah };
    const char *t = i < n ? buscasrec_termo(i) : i18n("Limpar"), *arte = "", *sub = "";
    int red = 0;
    if (i < n) {   // procurar no catalogo a cada quadro custaria caro: so quando algo muda
      if (renova || strcmp(capa[i].termo, t) || !capa[i].arte[0] != !buscasrec_capa(i)) {
        snprintf(capa[i].termo, sizeof capa[i].termo, "%s", t);
        if (renova || buscasrec_capa(i) || !capa[i].arte[0])
          capa[i].redonda = capabusca(i, capa[i].arte, sizeof capa[i].arte, capa[i].sub, sizeof capa[i].sub);
      }
      arte = capa[i].arte; sub = capa[i].sub; red = capa[i].redonda;
    }
    recRect[i] = r; recLin[i] = i / 3; nRecLayout = i + 1;
    buAlvoResultado(r, ponteiroRecente, i, 0);
    const int mot = cenaVelha || i >= 24 ? 0 : mot_ini(r, &movRec[i], foc ? &motRec : NULL, 1.03f, 0.0f);
    if (f > 0.01f) {
      const float g = gfx_opacidade_grupo;
      gfx_opacidade_grupo = g * f;
      ajustes_ui_foco_linha(r, NV_R_TILE);
      gfx_opacidade_grupo = g;
    }
    if (arte[0] && !tex_falhou(arte)) {
      GLuint tex = tex_obter_larg(arte, lado);
      if (red) m = (GfxRect){ m.x, r.y + (h - lado) * 0.5f, lado, lado };
      if (red && tex) { gfx_tex_aspect_atual = tex_aspecto(arte); gfx_rect(m, tex, GFX_AVATAR, 0, 0, 0.09f, 0, 0, 0, 0, 1); gfx_tex_aspect_atual = 0.0f; }
      else buArte(m, arte, red ? lado * 0.5f : (float)NV_R_BADGE, 1.0f);
    } else {
      buNeutro(m, (float)NV_R_BADGE, 0.08f, 1.0f);
      gfx_icone((GfxRect){ m.x + (lado - 24.0f) * 0.5f, m.y + (ah - 24.0f) * 0.5f, 24.0f, 24.0f },
                i < n ? "aj_rotate-ccw-clock" : "aj_trash-2", .953f, .949f, .937f, .9f);
    }
    { const float tx = m.x + lado + 20.0f, tw = r.x + w - tx - pad;
      TxtLinha a = txt_linha_corta(TXT_ILHA_NOME, t, BU_TX, tw), b = { 0, 0, 0 };
      float ty;
      if (sub[0]) b = txt_linha_corta(txt_papel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), sub, BU_TX, tw);
      ty = r.y + (h - a.h - (b.h ? b.h + 2.0f : 0.0f)) * 0.5f;
      txt_desenhar_alpha(a, tx, ty, 1.0f);
      if (b.h) txt_desenhar_alpha(b, tx, ty + a.h + 2.0f, anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_88), f)); }
    if (foc && okPress && !okLongo) {
      float p = anim_clamp((agora - okDesde) / (float)NV_HOLD_MS, 0.0f, 1.0f);
      if (p > 0.02f) gfx_cor((GfxRect){ r.x + 20.0f, r.y + h - 8.0f, (w - 40.0f) * p, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.9f);
    }
    mot_fim(mot);
  }
  sugDesloc = BU_KICK_H + (float)(n / 3) * (h + vao) + h + BU_SECAO_GAP;
}
static void desenhaRecentes(Uint32 agora, float dy) {
  if (layout_tv_ativo()) { desenhaRecentesTv(agora, dy); return; }
  int n = buscasrec_n(), i, lin = 0;
  float x = BU_RES_X, y = BU_REC_Y + dy, maxW = BU_DIR - BU_RES_X;
  const char *limpar = i18n("Limpar");
#ifdef NV_TOUCH_UI
  if (buTelefone()) {
    TxtLinha t = txt_linha_corta(TXT_MINI, i18n("Buscas recentes"), BU_TX, maxW);
    txt_desenhar_alpha(t, BU_RES_X, BU_RES_Y + dy, 0.45f);
  } else
#endif
  buSecao(i18n("Buscas recentes"), BU_RES_X, BU_RES_Y + dy, 1.0f);
  nRecLayout = 0;
  for (i = 0; i <= n && i < BU_REC_ITENS; i++) {
    float f = cenaVelha ? 0.0f : animRec[i];
    float tinta = anim_mistura(235.0f, (float)ajustes_tinta_foco(), f) / 255.0f;
    float w;
    TxtLinha l = i < n
      ? txt_linha_corta(TXT_AJ_SEG, buscasrec_termo(i), 255, 255, 255, 255, maxW - 2.0f * BU_REC_PADX)
      : buTelefone() ? txt_linha_corta(TXT_AJ_SEG, limpar, 255, 255, 255, 255, maxW - 2.0f * BU_REC_PADX)
                     : txt_linha(TXT_AJ_SEG, limpar, 255, 255, 255, 255);
    w = (float)l.w + 2.0f * BU_REC_PADX;
    if (buTelefone()) w = fminf(w, maxW);
    if (x > BU_RES_X && x + w > BU_DIR) { x = BU_RES_X; y += BU_REC_LINHA; lin++; }
    recRect[i] = (GfxRect){ x, y, w, BU_REC_H };
    recLin[i] = lin;
    nRecLayout = i + 1;
    buAlvoResultado(recRect[i], ponteiroRecente, i, 0);
    const int mot = cenaVelha || i >= 24 ? 0 : mot_ini(recRect[i], &movRec[i], painel == 2 && i == focoRec ? &motRec : NULL, NV_MV_FOCO_BOTAO, 0.0f);
    buNeutro(recRect[i], 28.0f, 0.08f, 1.0f - f);
    mot_brilho_s = !cenaVelha && painel == 2 && i == focoRec ? motRec.idade : -1.0f;
    buPilulaAcento(recRect[i], 28.0f, f);
    mot_brilho_s = -1.0f;
    txt_desenhar_tom(l, x + BU_REC_PADX, y + (BU_REC_H - l.h) * 0.5f, tinta, tinta, tinta,
                     i < n ? 1.0f : anim_mistura(0.85f, 1.0f, f));
    if (!cenaVelha && painel == 2 && i == focoRec && okPress && !okLongo) {
      float p = anim_clamp((agora - okDesde) / (float)NV_HOLD_MS, 0.0f, 1.0f);
      int t = ajustes_tinta_foco();
      GfxRect barra = { x + BU_REC_PADX, y + BU_REC_H - 10.0f, (w - 2.0f * BU_REC_PADX) * p, 4.0f };
      if (barra.w > 1.0f) gfx_cor(barra, 0.5f, t / 255.0f, t / 255.0f, t / 255.0f, 0.9f);
    }
    mot_fim(mot);
    x += w + BU_REC_GAP;
  }
  sugDesloc = (y - dy) + BU_REC_H + BU_SECAO_GAP - BU_RES_Y;
}

// Chegar em cascata (TV) ou a onda de antes (celular e desktop).
#define BU_ENTRA_DY (layout_tv_ativo() ? NV_MV_ENTRA_Y : NV_ENTRA_DY)
static float buEntra(int r, int i, Uint32 agora) {
  if (!filEntraEm[r]) return 1.0f;
  return layout_tv_ativo() ? mot_chegar(filEntraEm[r], i, agora) : revela_entra(filEntraEm[r], revela_onda_atraso(i, 0), agora);
}
// PESSOAS NA TV: retrato redondo de 120 (recortado no rosto), nome e os titulos
// pelos quais e conhecida. O foco e a placa atras do cartao inteiro.
#define BU_PESS_TV_W 420.0f
static void desenhaPessoasTv(int r, float cy, float grupo, Uint32 agora) {
  const float d = BU_PESS_AV - 8.0f, tx = d + 22.0f, tw = BU_PESS_TV_W - 20.0f - tx - 18.0f;
  for (int c = 0; c < fil[r].n && c < BU_MAX_PESS; c++) {
    int q = fil[r].itens[c];
    float f = cenaVelha ? 0.0f : animRes[r][c];
    float entra = buEntra(r, c, agora);
    GfxRect av = { BU_RES_X + c * BU_PESS_TV_W - scrollX[r], cy + 12.0f + (1.0f - entra) * BU_ENTRA_DY, d, d };
    GfxRect placa = { av.x - 12.0f, av.y - 10.0f, BU_PESS_TV_W - 8.0f, d + 20.0f };
    GLuint tex;
    float h, y;
    pessX[c] = c * BU_PESS_TV_W; pessW[c] = BU_PESS_TV_W - 20.0f;
    if (av.x > BU_DIR + 30.0f || av.x + BU_PESS_TV_W < BU_RES_X - 30.0f) continue;
    buAlvoResultado(placa, ponteiroResultado, r, c);
    const int mot = cenaVelha ? 0 : mot_ini(placa, &movRes[r][c], painel == 1 && focus_indice(&focoRes, r, c) ? &motRes : NULL,
                                            1.03f, mot_vizinho(movRes[r], fil[r].n, c));
    if (f > 0.01f) {
      gfx_opacidade_grupo = grupo * entra * f;
      ajustes_ui_foco_linha(placa, NV_R_TILE);
    }
    gfx_opacidade_grupo = grupo * entra;
    tex = pess[q].foto[0] ? tex_obter_larg(pess[q].foto, d) : 0;
    if (tex) {
      float asp = tex_aspecto(pess[q].foto);
      gfx_tex_aspect_atual = asp;
      // retrato em pe: sobe a janela do recorte para o rosto
      gfx_rect(av, tex, GFX_AVATAR, 0, 0, asp > 0.0f && asp < 0.9f ? 0.09f : 0.0f, 0.5f, 0, 0, 0, 1);
      gfx_tex_aspect_atual = 0.0f;
    } else if (pess[q].foto[0] && !tex_falhou(pess[q].foto))
      gfx_esqueleto(av, 0.5f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    else {
      gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_323339), 1.0f);
      gfx_icone((GfxRect){ av.x + d * .3f, av.y + d * .3f, d * .4f, d * .4f }, "aj_user-round", .78f, .79f, .82f, 1);
    }
    { TxtLinha nm = txt_linha_corta(TXT_ILHA_NOME, pess[q].nome, BU_TX, tw);
      char rot[80];
      snprintf(rot, sizeof rot, i18n("Conhecido por  %s"), "");   // o rotulo sozinho, da traducao que ja existe
      for (size_t n = strlen(rot); n && rot[n - 1] == ' '; ) rot[--n] = 0;
      TxtLinha k = txt_linha_corta(TXT_ILHA_GENERO, rot, BU_TX, tw);
      TxtLinha m = txt_linha(TXT_ILHA_GENERO, "Ag", BU_TX);
      const float lh = m.h + 2.0f;
      h = nm.h + (pess[q].conhecido[0] ? 6.0f + k.h + 2.0f + 2.0f * lh : 0.0f);
      y = av.y + (d - h) * 0.5f;
      txt_desenhar_alpha(nm, av.x + tx, y, anim_mistura(0.92f, 1.0f, f));
      if (pess[q].conhecido[0]) {
        y += nm.h + 6.0f;
        txt_desenhar_alpha(k, av.x + tx, y, 0.50f);
        txt_bloco_corta(TXT_ILHA_GENERO, pess[q].conhecido, 243, 242, 239, av.x + tx, y + k.h + 2.0f, tw, lh,
                        anim_mistura(0.72f, 0.92f, f), 2);
      } }
    mot_fim(mot);
  }
  gfx_opacidade_grupo = grupo;
}

static void desenhaResultadosCena(Uint32 agora) {
  const int recentes = cenaVelha ? cenaAnt.recentes : recentesVisiveis();
  float varreFoco = cenaVelha ? 0.0f : revela_varre(&revVarre, painel == 1
                                 ? focoRes.fileira * 64 + focoRes.coluna : -1, agora);
  int movel = 0;
  if (!cenaVelha) temItemFoco = 0;
#ifdef NV_TOUCH_UI
  // Mobile: drawing, gesture and targets share the same results window.
  movel = buTelefone();
  if (movel) {
    gfx_recorte(BU_RES_X, BU_RES_Y - 20.0f, BU_DIR - BU_RES_X, BU_RES_AREA_H + 20.0f);
    scrollY = anim_clamp(scrollY, 0.0f, toqueBuscaMaxY());
    scrollAlvo = anim_clamp(scrollAlvo, 0.0f, toqueBuscaMaxY());
    for (int r = 0; r < nFil; r++) scrollX[r] = anim_clamp(scrollX[r], 0.0f, toqueBuscaMaxX(r));
  }
#endif
  if (nFil == 0 && recentes) {
    sugDesloc = 0.0f;
    if (!cenaVelha) cenaVista = 2;
    desenhaRecentes(agora, movel ? -scrollY : avDesce.x);
    if (movel) gfx_sem_recorte();
    return;
  }
  nRecLayout = 0;
  if (nFil == 0) {
    if (!cenaVelha) cenaVista = nConsulta >= 2 ? 3 : 1;
    desenhaVazio();
    if (movel) gfx_sem_recorte();
    return;
  }

  if (!cenaVelha) cenaVista = recentes ? 2 : 1;
  if (!movel)
    gfx_recorte(BU_RES_X - 30.0f, BU_RES_Y - 20.0f,
                (BU_DIR - BU_RES_X) + 60.0f, BU_RES_AREA_H + 40.0f);
  // CAMPO VAZIO: as pilulas das buscas recentes em cima e os Populares logo
  // abaixo, na mesma coluna e na mesma rolagem.
  if (sugestao && recentes) desenhaRecentes(agora, avDesce.x - scrollY);
  else sugDesloc = 0.0f;
  const float grupo = gfx_opacidade_grupo;
  const float larg = BU_DIR - BU_RES_X;
  int ordemFil = 0;
  for (int r = 0; r < nFil; r++) {
    float ry = BU_RES_Y + filTopo(r) - scrollY;
    if (ry > NV_TELA_H + 100.0f || ry + filAlt(r) < -100.0f) {
      if (!cenaVelha) { filNova[r] = 0; filEntraEm[r] = 0; }   // assenta fora da tela
      continue;
    }
    if (!cenaVelha && filNova[r]) {
      filEntraEm[r] = anim_politica_reduzida ? 0u
                    : (agora ? agora : 1u) + (Uint32)(ordemFil * NV_ENTRA_FIL_MS);
      filNova[r] = 0;
    }
    if (filEntraEm[r]) ordemFil++;
    if (filEntraEm[r] && (layout_tv_ativo() ? mot_chegou(filEntraEm[r], agora) : revela_onda_fim(filEntraEm[r], agora))) filEntraEm[r] = 0;
    gfx_opacidade_grupo = grupo * buEntra(r, 0, agora);

    // Rotulo da entrada: "Melhor resultado" ou o nome do catalogo (+ origem).
    buCabecalho(r, ry + ANC(4.0f), larg);
    gfx_opacidade_grupo = grupo;
    float cy = ry + filKickH(r);

    if (fil[r].pessoas) {
      // PESSOAS (mockup): avatar redondo de 64, nome 18 a 14 ao lado, vao 26.
      // O foco e a pilula de superficie mais clara em volta do conjunto.
      float x = 0.0f;
      if (layout_tv_ativo()) { desenhaPessoasTv(r, cy, grupo, agora); continue; }
      for (int c = 0; c < fil[r].n && c < BU_MAX_PESS; c++) {
        int q = fil[r].itens[c];
        float f = cenaVelha ? 0.0f : animRes[r][c];
        float entra = filEntraEm[r] ? revela_entra(filEntraEm[r], revela_onda_atraso(c, 0), agora) : 1.0f;
        TxtLinha nm = txt_linha_corta(BU_DESKTOP ? TXT_ILHA_META : buTecladoNativo() ? TXT_ILHA_NOME : TXT_ILHA_META,
                                     pess[q].nome, BU_TX, BU_PESS_NOMEMAX);
#ifdef NV_DESKTOP_UI
        float avatar = BU_DESKTOP ? 24.0f : BU_PESS_AV;
        float w = avatar + 14.0f + (float)nm.w;
        float px = BU_RES_X + x - scrollX[r];
        GfxRect av = { px + (BU_DESKTOP ? 10.0f : 0), cy + (BU_PESS_AV-avatar)*.5f + (1.0f - entra) * NV_ENTRA_DY, avatar, avatar };
        pessX[c] = x; pessW[c] = w;
        x += BU_DESKTOP ? fmaxf(856.0f/3, w + BU_PESS_GAP) : w + BU_PESS_GAP;
#else
        float w = BU_PESS_AV + 14.0f + (float)nm.w;
        float px = BU_RES_X + x - scrollX[r];
        GfxRect av = { px, cy + (1.0f - entra) * NV_ENTRA_DY, BU_PESS_AV, BU_PESS_AV };
        pessX[c] = x; pessW[c] = w;
        x += w + BU_PESS_GAP;
#endif
        if (px > BU_DIR + 30.0f || px + w < BU_RES_X - 30.0f) continue;
        buAlvoResultado((GfxRect){av.x - 12.0f, cy - 8.0f, w + 30.0f, BU_PESS_AV + 16.0f},
                        ponteiroResultado, r, c);
        gfx_opacidade_grupo = grupo * entra;
        if (f > 0.01f) {
          GfxRect pil = { av.x - 12.0f, BU_DESKTOP ? cy - 8.0f : av.y - 8.0f, w + 30.0f, BU_PESS_AV + 16.0f };
          gfx_opacidade_grupo = grupo * entra * f;
          ajustes_ui_foco_linha(pil, pil.h * 0.5f);
          gfx_opacidade_grupo = grupo * entra;
        }
        if (BU_DESKTOP) gfx_icone(av, "aj_user", .95f, .95f, .95f, 1);
        else if (pess[q].foto[0] && !tex_falhou(pess[q].foto)) buArte(av, pess[q].foto, BU_PESS_AV * 0.5f, 1.0f);
        else {
          // Sem foto no TMDB: o disco com o icone de pessoa, nao um buraco.
          gfx_cor(av, 0.5f, 0.20f, 0.205f, 0.225f, 1.0f);
          gfx_icone((GfxRect){ av.x + av.w * 0.25f, av.y + av.h * 0.25f, av.w * 0.5f, av.h * 0.5f },
                    "aj_user-round", 0.78f, 0.79f, 0.82f, 1.0f);
        }
#ifdef NV_DESKTOP_UI
        txt_desenhar_alpha(nm, av.x + avatar + 14.0f, av.y + (avatar - nm.h) * 0.5f,
                           anim_mistura(0.75f, 1.0f, f));
#else
        txt_desenhar_alpha(nm, av.x + BU_PESS_AV + 14.0f, av.y + (BU_PESS_AV - nm.h) * 0.5f,
                           anim_mistura(0.75f, 1.0f, f));
#endif
      }
      gfx_opacidade_grupo = grupo;
      continue;
    }

    if (fil[r].melhor) {
      // O MELHOR RESULTADO: tile de 226 (ilha), capa 330x186, titulo 40/700.
      const CatItem *ci = cat_item(fil[r].itens[0]);
      float f = cenaVelha ? 0.0f : animRes[r][0];
      float entra = buEntra(r, 0, agora);
      if (!ci) continue;
      GfxRect t = { BU_RES_X, cy + (1.0f - entra) * BU_ENTRA_DY, larg, BU_MELHOR_H };
      if (layout_tv_ativo()) { t.x -= BU_MELHOR_PAD; t.w += 2.0f * BU_MELHOR_PAD; }   // a arte alinha com a coluna
      buAlvoResultado((GfxRect){BU_RES_X, cy, larg, BU_MELHOR_H}, ponteiroResultado, r, 0);
      gfx_opacidade_grupo = grupo * entra;
      const int mot = cenaVelha ? 0 : mot_ini(t, &movRes[r][0], painel == 1 && focoRes.fileira == r ? &motRes : NULL, 1.015f, 0.0f);
      if (BU_DESKTOP) {
        ajustes_ui_neutro(t, 26.0f, .06f);
        gfx_anel(t,26.0f/t.h,1.333f,.85f,.82f,.78f,.18f);
      } else if (!layout_tv_ativo()) ajustes_ui_ilha(t, 26.0f, 0);
      // Na TV o resultado e conteudo: fica direto no fundo e so o foco traz a placa.
      if (f > 0.01f) {
        gfx_opacidade_grupo = grupo * entra * f;
        ajustes_ui_foco_linha(t, layout_tv_ativo() ? NV_R_TILE : 26.0f);
        gfx_opacidade_grupo = grupo * entra;
      }
      { const int kA = buArteIdx(fil[r].itens[0]);
        const char *fundoC = kA >= 0 && buArtes[kA].fundo[0] ? buArtes[kA].fundo : ci->backdrop;
        int temFundo = fundoC[0] && strcmp(fundoC, ci->poster) != 0;
        const char *url = temFundo ? fundoC : kA >= 0 && buArtes[kA].poster[0] ? buArtes[kA].poster : ci->poster;
        float pad = BU_DESKTOP ? 16.0f : layout_tv_ativo() ? BU_MELHOR_PAD : 20.0f;
        GfxRect art = { t.x + pad, t.y + pad,
          (BU_DESKTOP ? 896.0f/3 : 330.0f) * gfx_poster_k(),
          (BU_DESKTOP ? 168.0f : 186.0f) * gfx_poster_k() };
        float tx, ty, bloco;
        if (!temFundo) art.w = art.h * 2.0f / 3.0f;
        if (buTelefone()) art.w = fminf(art.w, fmaxf(1.0f, (t.w - 68.0f) * 0.45f));
        buArte(art, posterprov_card_formato(ci->origem, ci->imdb, ci->tmdb, ci->tipo, url, temFundo),
               BU_DESKTOP ? 0 : layout_tv_ativo() ? NV_R_BADGE : 14.0f, 1.0f);
        tx = art.x + art.w + (BU_DESKTOP ? 88.0f/3 : 28.0f);
        { float tw = t.x + t.w - tx - 26.0f;
          TxtLinha nome = txt_linha_corta(BU_DESKTOP ? TXT_V3_LN : TXT_ILHA_TITULO, ci->titulo, BU_TX, tw);
          const int tv = layout_tv_ativo();
          TxtLinha meta = txt_linha_corta(tv ? txt_papel(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT) : TXT_ILHA_META, ci->meta, BU_TX, tw);
          TxtLinha gen = { 0, 0, 0 };
          if (ci->genero[0]) gen = txt_linha_corta(tv ? txt_papel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT) : TXT_ILHA_GENERO, ci->genero, BU_TX, tw);
          bloco = nome.h + 6.0f + (ci->meta[0] ? meta.h + 6.0f : 0.0f) + gen.h;
          ty = t.y + (t.h - bloco) * 0.5f;
          txt_desenhar(nome, tx, ty);
          ty += nome.h + 6.0f;
          if (ci->meta[0]) { txt_desenhar_alpha(meta, tx, ty, tv ? GFX_TOK_A(NV_C_GLASS_FG_88) : 0.62f); ty += meta.h + 6.0f; }
          if (gen.h) txt_desenhar_alpha(gen, tx, ty, tv ? GFX_TOK_A(NV_C_GLASS_FG_66) : 0.42f); }
        if (!cenaVelha && painel == 1 && focus_indice(&focoRes, r, 0)) {
          itemFoco.indice = fil[r].itens[0];
          itemFoco.rect   = art;
          itemFoco.arte   = ci->backdrop[0] ? ci->backdrop : ci->poster;
          itemFoco.titulo = ci->titulo;
          itemFoco.genero = ci->genero;
          itemFoco.meta   = ci->meta;
          temItemFoco = 1;
        } }
      mot_fim(mot);
      gfx_opacidade_grupo = grupo;
      continue;
    }

    // TITULOS: cartazes 180x270 (raio 14), nome 17/400 a 10 abaixo. O foco
    // levanta o cartaz com sombra, sem contorno.
    { float passo = buPasso(), cw = buCartazW(), ch = cw * 1.5f;
      int c0 = (int)(scrollX[r] / passo);
      for (int passe = 0; passe < 2; passe++)
        for (int c = 0; c < fil[r].n && c < BU_MAX_POR_FIL; c++) {
          float f = cenaVelha ? 0.0f : animRes[r][c];
          if ((passe == 1) != (f > 0.01f)) continue;
          const CatItem *ci = cat_item(fil[r].itens[c]);
          if (!ci) continue;
          float px = BU_RES_X + c * passo - scrollX[r];
          if (px > BU_DIR + 30.0f || px + cw < BU_RES_X - passo) continue;
          if (passe == 0 || f > 0.01f) {
            if (buTelefone()) buAlvoResultado((GfxRect){px, cy - 6.0f, cw, ch + 40.0f}, ponteiroResultado, r, c);
            else {
              float ax = px < BU_RES_X - 30.0f ? BU_RES_X - 30.0f : px;
              float aw = (px + cw > BU_DIR + 30.0f ? BU_DIR + 30.0f : px + cw) - ax;
              if (aw > 0.0f && !cenaVelha) ponteiro_alvo_faixa(ax, cy - 6.0f, aw, ch + 40.0f, BU_RES_Y - 20.0f,
                                                 BU_RES_Y + BU_RES_AREA_H + 20.0f, ponteiroResultado, NULL, r, c);
            }
          }
          float entra = buEntra(r, c - c0, agora);
          const int tvM = layout_tv_ativo() && !cenaVelha, focado = tvM && painel == 1 && focus_indice(&focoRes, r, c);
          float esc = tvM ? 1.0f + FOCO_ZOOM * (anim_politica_reduzida ? 0.0f : movRes[r][c].x) : 1.0f + 0.05f * f;
          if (tvM) {
            esc *= NV_MV_ENTRA_ESC + (1.0f - NV_MV_ENTRA_ESC) * entra;
            if (!anim_politica_reduzida) px += mot_vizinho(movRes[r], fil[r].n < BU_MAX_POR_FIL ? fil[r].n : BU_MAX_POR_FIL, c);
            if (focado) { esc *= motRes.toque.x; px += motRes.x.x; }
          }
          GfxRect p = { px - cw * (esc - 1.0f) * 0.5f, cy - ch * (esc - 1.0f) * 0.5f - (tvM ? NV_MV_FOCO_LIFT : 6.0f) * f
                          + (1.0f - entra) * BU_ENTRA_DY + (focado ? motRes.y.x : 0.0f), cw * esc, ch * esc };
          float raio = (layout_tv_ativo() ? NV_R_TILE : 14.0f) / p.h;
          gfx_opacidade_grupo = grupo * entra;
          if (f > 0.01f)
            gfx_rect((GfxRect){ p.x - 16, p.y - 4, p.w + 32, p.h + 40 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
                     0, 0, 0, 0.50f * f);
          { const char *arte = buPoster(fil[r].itens[c], ci);
            if (!arte[0]) arte = ci->backdrop[0] ? ci->backdrop : NULL;
            GLuint tex = arte ? tex_obter_larg(arte, p.w) : 0;
            float aArte = cenaVelha ? 1.0f : revela_arte(&revRes[r][c], tex != 0, agora);
            if (tex) {
              if (aArte < 0.999f)
                gfx_cor(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
              gfx_tex_aspect_atual = tex_aspecto(arte);
              if (!cenaVelha && painel == 1 && focoRes.fileira == r && focoRes.coluna == c)
                gfx_varre_atual = varreFoco;
              gfx_rect(p, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, aArte);
              gfx_varre_atual = 0.0f;
              gfx_tex_aspect_atual = 0.0f;
            } else if (arte && !tex_falhou(arte))
              gfx_esqueleto(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
            else
              gfx_cor(p, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f); }
          { TxtLinha tn = txt_linha_corta(BU_DESKTOP ? TXT_ILHA_META : buTelefone() ? TXT_ILHA_GENERO : TXT_ILHA_NOME,
                                         ci->titulo, BU_TX, cw);
            txt_desenhar_alpha(tn, p.x, p.y + p.h + 10.0f,
                               anim_mistura(layout_tv_ativo() ? GFX_TOK_A(NV_C_GLASS_FG_88) : 0.62f, 1.0f, f)); }
          if (!cenaVelha && painel == 1 && focus_indice(&focoRes, r, c)) {
            itemFoco.indice = fil[r].itens[c];
            itemFoco.rect   = p;
            itemFoco.arte   = ci->backdrop[0] ? ci->backdrop : ci->poster;
            itemFoco.titulo = ci->titulo;
            itemFoco.genero = ci->genero;
            itemFoco.meta   = ci->meta;
            temItemFoco = 1;
          }
        }
    }
    gfx_opacidade_grupo = grupo;
  }
  gfx_opacidade_grupo = grupo;
  gfx_sem_recorte();
}

static void desenhaResultados(Uint32 agora) {
  const float grupo = gfx_opacidade_grupo;
  float nova = 1.0f;
  if (fusaoMs < BU_FUSAO_NOVA_MS) {
    float velha = 1.0f - anim_clamp(fusaoMs / BU_FUSAO_VELHA_MS, 0.0f, 1.0f), u = 1.0f - fusaoMs / BU_FUSAO_NOVA_MS;
    nova = 1.0f - u * u;
    if (velha > 0.0f) {
      cenaGuardar(&cenaTroca);
      cenaPor(&cenaAnt);
      cenaVelha = 1;
      gfx_opacidade_grupo = grupo * velha;
      desenhaResultadosCena(agora);
      cenaVelha = 0;
      cenaPor(&cenaTroca);
    }
    fusaoMs += anim_dt_quadro > 0.0f ? anim_dt_quadro * 1000.0f : BU_FUSAO_NOVA_MS;
  }
  gfx_opacidade_grupo = grupo * nova;
  desenhaResultadosCena(agora);
  gfx_opacidade_grupo = grupo;
  if (layout_tv_ativo() && buAv.t1[0] && buAv.a.x > 0.01f) {
    // 160 a menos: a ponta direita do alto e da ilha do relogio.
    const float w = BU_DIR - BU_RES_X - 160.0f, v = buAv.a.x, y = BU_RES_Y - scrollY + (buAv.a.alvo > 0.5f ? 16.0f : -8.0f) * (1.0f - v);
    TxtLinha t = txt_linha_corta(buAv.grande ? TXT_ILHA_TITULO : TXT_V3_LN_B, buAv.t1, BU_TX, w);
    gfx_recorte(BU_RES_X - 30.0f, BU_RES_Y - 20.0f, w + 60.0f, BU_RES_AREA_H);
    mot_texto_linha(t, BU_RES_X, y, v, 1.0f);
    if (buAv.t2[0])
      mot_texto_linha(txt_linha_corta(txt_papel(NV_TXT_SECTION_SIZE, 500), buAv.t2, BU_TX, w), BU_RES_X,
                      y + (buAv.grande ? 58.0f : 49.0f), v, GFX_TOK_A(NV_C_GLASS_FG_66));
    gfx_sem_recorte();
  }
}

static void desenhaFundoDireto(int emFbo) {
#ifdef NV_DESKTOP_UI
  if (!emFbo && BU_DESKTOP && nFil && !fil[0].pessoas) {
    const CatItem *item=cat_item(fil[0].itens[0]);
    if(item) {
      fundo_desenhar_modo(FUNDO_BORRADA,(GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,
                         item->backdropTmdb[0]?item->backdropTmdb:item->backdrop[0]?item->backdrop:item->poster,1);
      gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,0,0,0,.10f);
      return;
    }
  }
#endif
  GfxRect area = { 0, 0, emFbo ? NV_LAYOUT_REAL_W : NV_TELA_W,
                   emFbo ? NV_LAYOUT_REAL_H : NV_TELA_H };
  // No FBO vale o modo escolhido como fora dele: forcar Frost aqui ignorava
  // Arte/Borrada na TV, onde TODO o fundo passa pelo cache.
  if (buRetratoTelefone())
    fundo_desenhar_modo(FUNDO_FROST, area, 0, NULL, 1);
  else ajustes_ui_fundo();
  // TV (prancha: #2E2110 no canto caindo para #101012): um cinza quase preto por
  // cima baixa a SATURACAO e deixa um resto de cor. So preto apagava o vidro; sem
  // nada a tela inteira ficava da cor do tema.
  if (layout_tv_ativo()) gfx_cor(area, 0.0f, GFX_TOK_RGB(NV_C_HOME21_C_0E0F11), 0.46f);
  else gfx_veu_css_base(area, 0, 1.0f, 1.0f, 0.60f, 0.45f);
}
static void desenhaFundo(void) {
  static float cor[3], largura, altura;
  static int leves, modoFundo = -1;
  static unsigned long long modos;
  float ac[3]; ajustes_acento(&ac[0], &ac[1], &ac[2]);
  // Cache only the static backdrop. Live ambient light keeps its own clock.
  int semCache = layout_desktop_ativo() || buRetratoTelefone() || nv_ambiente_forca > 0 || gfx_snap_ativo() || gfx_mini_ativo();
#ifdef NV_ANDROID
  // No Android o primeiro FBO da Busca pode ficar atras do desmonte do plano
  // de video no compositor e impedir a tela de aparecer ao abrir por deep
  // link. O desenho direto e o mesmo fallback visual dos casos acima. So na
  // chegada: depois de 1,5 s o plano ja saiu, e gelo mais veu em tela cheia a
  // cada quadro era o que segurava o teclado na TCL.
  { static float aberta; static unsigned vista;
    if (!vista || anim_quadro_id - vista > 12u) aberta = 0.0f;
    vista = anim_quadro_id; aberta += anim_dt_quadro;
    if (aberta < 1.5f) semCache = 1; }
#endif
  if (semCache) {
    gfx_mini_liberar(&fundoBusca);
    desenhaFundoDireto(0); return;
  }
  if (fundoBusca.tex && !glIsTexture(fundoBusca.tex)) memset(&fundoBusca, 0, sizeof fundoBusca);
  if (!fundoBusca.tex || largura != NV_TELA_W || altura != NV_TELA_H ||
      leves != gfx_efeitos_leves() || modos != gfx_modos_desligados ||
      modoFundo != fundo_modo() || memcmp(cor, ac, sizeof cor)) {
    if (!gfx_mini_alvo(&fundoBusca, 480, (int)(480.0f * NV_LAYOUT_REAL_H / NV_LAYOUT_REAL_W))) {
      desenhaFundoDireto(0); return;
    }
    float grupo = gfx_opacidade_grupo;
    gfx_opacidade_grupo = 1;
    gfx_mini_comecar(&fundoBusca, 0, 0, 480.0f / NV_LAYOUT_REAL_W);
    desenhaFundoDireto(1);
    gfx_mini_terminar();
    gfx_opacidade_grupo = grupo;
    memcpy(cor, ac, sizeof cor); largura = NV_TELA_W; altura = NV_TELA_H;
    leves = gfx_efeitos_leves(); modos = gfx_modos_desligados;
    modoFundo = fundo_modo();
  }
  gfx_mini_desenhar(&fundoBusca, (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 1);
}

static void busca_desenhar_(Uint32 agora) {
  buInterfaceAtualizar();
#ifdef NV_TOUCH_UI
  if (layout_rolagem_livre()) ponteiro_rolagem(toqueBuscaRolar);
#endif
  desenhaFundo();
#ifdef NV_TOUCH_UI
  if (buRetratoTelefone()) { desenhaBuscaRetrato(agora); return; }
#endif
  if (buCampoVisivel()) {   // desktop: the physical keyboard types here, no grid
    desenhaCampo(agora);
    desenhaTeclado();
    // Na TV o "digitando" vive dentro do campo largo; na coluna estreita, o ponto verde do
    // botao basta (a pilula caia por cima do "‹ Buscar").
    if (!layout_tv_ativo()) desenharPilulaDigitando(buCampoRect(), 0);
  }
  desenhaResultados(agora);
  if (!BU_DESKTOP && !buTelefone() && (!buUmaColuna() || celLivre) && !buResultadosPagina()) {
    const char *ks[3], *ls[3];
    int nD = 0;
    if (painel == 0) {
      const int apaga = !campoFoco && focoKb.fileira == kbFil && focoKb.coluna == 1;
      ks[nD] = "OK"; ls[nD++] = celLivre && campoFoco == 1 ? "Teclado da TV" : buPainelCel() && !campoFoco ? "Selecionar" : campoFoco == 2 ? "Falar" : campoFoco == 3 ? "Digitar pelo celular" : apaga ? "Apagar" : "Digitar";
      if (nFil > 0 || recentesVisiveis()) { ks[nD] = celLivre ? "\xe2\x86\x93" : "\xe2\x86\x92"; ls[nD++] = "Resultados"; }
      ks[nD] = "Voltar"; ls[nD++] = buVoltaAoTeclado() ? "Teclado" : "Fechar";
    } else if (painel == 2) {
      ks[nD] = "OK"; ls[nD++] = "Buscar";
      ks[nD] = "Segure OK"; ls[nD++] = "Remover";
      ks[nD] = "Voltar"; ls[nD++] = "Fechar";
    } else {
      ks[nD] = "OK"; ls[nD++] = "Abrir";
      ks[nD] = "Segure OK"; ls[nD++] = "Opções";
      ks[nD] = "Voltar"; ls[nD++] = celLivre ? "Campo" : "Teclado";
    }
    plrui_dicas(ks, ls, nD, BU_KB_X, NV_TELA_H - 36.0f, 0, 1.0f);
  }
  if (!layout_desktop_ativo() && buResultadosPagina()) {
    // Overlay the search action; reserve no row or keyboard space for it.
    GfxRect b = { BU_DIR - 64.0f, buTopoEsq(), 64.0f, 64.0f };
    ajustes_ui_ilha(b, 32.0f, 0);
    gfx_icone((GfxRect){ b.x + 18, b.y + 18, 28, 28 }, "aj_search", 1, 1, 1, 1);
    ponteiro_alvo(b.x, b.y, b.w, b.h, NULL, buscarNovamente, 0, 0);
  }
}

void busca_evento(const SDL_Event *e) { TXT_INI(); busca_evento_(e); TXT_FIM(); }
void busca_atualizar(float dt, Uint32 agora) { TXT_INI(); busca_atualizar_(dt, agora); TXT_FIM(); }
// TV: o contorno do vidro segue o ajuste, como nos paineis de Ajustes.
void busca_desenhar(Uint32 agora) { int rim=gfx_vidro_sem_aro;if(!layout_tv_ativo())gfx_vidro_sem_aro=1;TXT_INI(); busca_desenhar_(agora); TXT_FIM();gfx_vidro_sem_aro=rim; }

#ifdef NV_BUSCA_TESTE_CURSOR
int busca_n_resultados_teste(void) { return sugestao ? 0 : nFil; }
#endif
#ifdef NV_BUSCA_TESTE
// Gancho de teste (tests/busca_debounce.sh): soma dos itens das fileiras de titulos.
int busca_teste_itens(void) {
  int i, t = 0;
  for (i = 0; i < nFil; i++) if (!fil[i].pessoas) t += fil[i].n;
  return t;
}
#endif
