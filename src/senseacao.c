// NUVIO SENSE — motor de intencoes, Generative UI e acoes reversiveis (Onda 2).
// Sem armazenamento por thread; zero logs de frase, titulo, perfil, URL ou token.
#include "senseacao.h"
#include "recomenda.h"  // NV_AUT_TAM
#include "senseoverlay.h"
#include "farolescolha.h"
// O motor da escolha guiada e opcional no link (suites de teste do Sense).
#pragma weak farolescolha_iniciar
#pragma weak farolescolha_responder
#pragma weak farolescolha_responder_minutos
#pragma weak farolescolha_pular
#pragma weak farolescolha_voltar
#pragma weak farolescolha_terminou
#pragma weak farolescolha_pergunta
#pragma weak farolescolha_n_opcoes
#pragma weak farolescolha_opcao
#pragma weak farolescolha_conta
#pragma weak farolescolha_tanto
#pragma weak farolescolha_pergunta_rotulo
#pragma weak farolescolha_opcao_rotulo
#pragma weak farolescolha_passo
#pragma weak farolescolha_de
#pragma weak farolescolha_resultado
#include "catalogo.h"
#include "farol.h"
#include "farolacha.h"
#include "farolconsent.h"
#include "farolficha.h"
#include "farolgosto.h"
#include "farolsinal.h"
#include "faroltexto.h"
#include "js.h"
#include "lembrete.h"
#include "perfisessao.h"
#include "rede.h"
#include "salvosorg.h"
#include "sensesaude.h"
#include "sensepolitica.h"
#include "senseregras.h"
#include "sensesofa.h"
#include "sensetv.h"
#include "sensebyok.h"
#include "sensemix.h"
#include "perfis.h"
#include "video.h"
#include "agenda.h"
#include "redesaude.h"
#include "ondever.h"

#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifndef AJ_RAPIDO_COR
#define AJ_RAPIDO_COR 9000
#endif

// Ganchos fracos para modulos de UI/conta/ajustes: mantem o motor puro em
// testes sem SDL2 nem dependencias pesadas.
extern __attribute__((weak)) size_t nv_rec_url_copiar(char *dst, size_t tam);
extern __attribute__((weak)) int recomenda_cabecalhos(const char **cab, char *aut, size_t na,
                                                      char *via, size_t nv, char *perfil, size_t np);
extern __attribute__((weak)) void trakt_http_recusada(void);
extern __attribute__((weak)) int farolconsent_estado(void);
extern __attribute__((weak)) int perfis_ativo(void);
extern __attribute__((weak)) int perfil_infantil_ativo(void);
extern __attribute__((weak)) int perfil_ajustes_travados(int idx);
extern __attribute__((weak)) int seguro_perfil_ativo(void);
extern __attribute__((weak)) const char *ajustes_tmdb_idioma(void);
extern __attribute__((weak)) int rede_saude_offline(void);
extern __attribute__((weak)) const char *app_tela_nome(void);

extern __attribute__((weak)) int salvos_tem(const char *imdb);
extern __attribute__((weak)) int salvos_definir(const CatItem *ci, int salvo);
extern __attribute__((weak)) const char *salvos_tipo_de(const char *imdb);
extern __attribute__((weak)) int agenda_pode_lembrar(const char *imdb);
extern __attribute__((weak)) int agenda_lembrete(const char *imdb);
extern __attribute__((weak)) int agenda_alternar_lembrete(const char *imdb);
extern __attribute__((weak)) int agenda_n(void);
extern __attribute__((weak)) void glem_aviso_curto(const char *texto);

extern __attribute__((weak)) int ajustes_sense_entender(const char *frase, AjSenseEntendido *out);
extern __attribute__((weak)) int ajustes_sense_mudar(int op, int de, int para, int desfazendo);
extern __attribute__((weak)) int ajustes_rapido_op(const char *chave);
extern __attribute__((weak)) const char *ajustes_rapido_rotulo(int op);
extern __attribute__((weak)) const char *ajustes_rapido_valor(int op);
extern __attribute__((weak)) int ajustes_rapido_ligado(int op);
extern __attribute__((weak)) int ajustes_rapido_passo(int op, int dir);
extern __attribute__((weak)) int ajustes_rapido_cor_n(void);
extern __attribute__((weak)) const char *ajustes_rapido_cor_nome(int i);
extern __attribute__((weak)) int ajustes_rapido_cor_atual(void);
extern __attribute__((weak)) int ajustes_rapido_cor_definir(int i);
extern __attribute__((weak)) int ajustes_rapido_cor_retrato(void);
extern __attribute__((weak)) int ajustes_rapido_cor_restaurar(int tema);

extern __attribute__((weak)) int cat_n(void);
extern __attribute__((weak)) const CatItem *cat_item(int i);
extern __attribute__((weak)) int cat_indice_por_imdb(const char *imdb);
extern __attribute__((weak)) int cat_copiar_item(int indice, CatItem *saida);
extern __attribute__((weak)) int cat_copiar_por_id(const char *id, const char *tipo, CatItem *saida);
extern __attribute__((weak)) unsigned cat_revisao(void);
extern __attribute__((weak)) unsigned rede_pedido_capacidades(void);

extern __attribute__((weak)) int sorg_criar_categoria(const char *nome);
extern __attribute__((weak)) void sorg_excluir_categoria(int id);
extern __attribute__((weak)) int sorg_categoria_de(const char *imdb);
extern __attribute__((weak)) void sorg_mover(const char *imdb, int id);
extern __attribute__((weak)) int sorg_n_categorias(void);
extern __attribute__((weak)) int sorg_categoria_id(int i);
extern __attribute__((weak)) const char *sorg_categoria_nome_id(int id);

extern __attribute__((weak)) void home_fm1_iniciar(const char *chave);
extern __attribute__((weak)) int farol_fileira_usuario_criar(const char *titulo, const FarolUsrItem *itens,
                                                               int n, char *chaveOut, size_t chaveCap);
extern __attribute__((weak)) int farol_fileira_usuario_criar_estrito(const char *titulo, const char *mixTag,
                                                                       const FarolUsrItem *itens, int n,
                                                                       char *chaveOut, size_t chaveCap,
                                                                       int *jaExistiaOut);
extern __attribute__((weak)) int farol_fileira_usuario_remover(const char *chave);
extern __attribute__((weak)) int sensesaude_listar(SenseSaudeLinha *out, int max, unsigned *revisao);
extern __attribute__((weak)) int sensesaude_retomar_addon(const char *chave);
extern __attribute__((weak)) const char *i18n(const char *s);
extern __attribute__((weak)) int farolsinal_recomendar(void);
extern __attribute__((weak)) int farolsinal_calibrar_cinco(int perfil, uint64_t sessao,
                                                            const CatItem *itens, int n);
extern __attribute__((weak)) int farolficha_ler_item(const CatItem *ci, FarolFicha *f);
extern __attribute__((weak)) int farolacha_minutos_meta(const char *meta);
extern __attribute__((weak)) int farolacha_listar_rev(FarolAchaTipo t, int maxMin,
                                                        FarolAchado *out, int max,
                                                        unsigned semente,
                                                        unsigned *revisaoOut);
extern __attribute__((weak)) const CatItem *farolacha_item(const FarolAchado *a,
                                                           unsigned revisao);
extern __attribute__((weak)) int farolsinal_modelo(FarolGosto *dst);
extern __attribute__((weak)) uint16_t farolsinal_dia_atual(void);
extern __attribute__((weak)) int32_t farolgosto_peso(const FarolGosto *g, int dim,
                                                     int32_t id, uint16_t dia);
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
#pragma weak sensesofa_definir
#pragma weak sensesofa_ativo
#pragma weak sensesofa_familia_ativa
#pragma weak sensesofa_tem_combinacao
#pragma weak sensesofa_obter
#pragma weak sensesofa_carregando
#pragma weak sensesofa_participante_estado
#pragma weak sensesofa_explicacao
#pragma weak sensepolitica_atual
#pragma weak sensepolitica_permite
#pragma weak sensepolitica_bonus
#pragma weak sensepolitica_ordenar_sofa
#pragma weak senseregras_ler
#pragma weak senseregras_revisao
#pragma weak senseregras_compilar_ex
#pragma weak senseregras_reconstruir
#pragma weak senseregras_gravar
#pragma weak senseregras_genero_chave
#pragma weak perfis_n
#pragma weak perfis_item
#pragma weak perfis_acao
#pragma weak perfis_trava_confirmada
#pragma weak perfis_sofa_elegivel
#pragma weak perfis_sessao_geracao
#pragma weak perfil_infantil
#pragma weak farol_gosto_atualizado
#pragma weak sensetv_avaliar
#pragma weak ajustes_sense_aplicar
#pragma weak ajustes_sense_desfazer
#pragma weak ajustes_sense_geracao
#pragma weak ajustes_sense_op_rotulo
#pragma weak ajustes_sense_op_valor_nome
#pragma weak sensebyok_provedor
#pragma weak sensebyok_tem_chave
#pragma weak sensebyok_revisao
#pragma weak sensebyok_copiar_chave_interna
#pragma weak sensebyok_montar_envelope
#pragma weak sensebyok_limpar_req
#pragma weak sensebyok_extrair_texto_provedor
#pragma weak sensebyok_validar_resposta
#pragma weak cat_copiar_por_id
#pragma weak sensepeca_entender
#pragma weak sensepeca_responder
#pragma weak sensepeca_data_local
#pragma weak sensepeca_sem_rede
#pragma weak ondever_pais
#pragma weak agenda_hoje
#pragma weak cat_revisao
#pragma weak rede_pedido_capacidades
#pragma weak sensemix_sortear
#pragma weak sensemix_limpar_vistos
#pragma weak sensemix_revalidar_item
#pragma weak sensemix_revalidar_resultado
#pragma weak sensemix_para_usr_itens
#pragma weak sensemix_tag_fileira
#pragma weak sensemix_titulo_pt
#pragma weak video_estatisticas
#pragma weak video_tocando
#pragma weak video_falhou
#pragma weak video_bufferando_ms
#pragma weak rede_hosts_ler
#pragma weak agenda_registro
#pragma weak cat_visto
#elif defined(__GNUC__) || defined(__clang__)
#pragma weak sensesofa_definir
#pragma weak sensesofa_ativo
#pragma weak sensesofa_familia_ativa
#pragma weak sensesofa_tem_combinacao
#pragma weak sensesofa_obter
#pragma weak sensesofa_carregando
#pragma weak sensesofa_participante_estado
#pragma weak sensesofa_explicacao
#pragma weak sensepolitica_atual
#pragma weak sensepolitica_permite
#pragma weak sensepolitica_bonus
#pragma weak sensepolitica_ordenar_sofa
#pragma weak senseregras_ler
#pragma weak senseregras_revisao
#pragma weak senseregras_compilar_ex
#pragma weak senseregras_reconstruir
#pragma weak senseregras_gravar
#pragma weak senseregras_genero_chave
#pragma weak perfis_n
#pragma weak perfis_item
#pragma weak perfis_acao
#pragma weak perfis_trava_confirmada
#pragma weak perfis_sofa_elegivel
#pragma weak perfis_sessao_geracao
#pragma weak perfil_infantil
#pragma weak farol_gosto_atualizado
#pragma weak sensetv_avaliar
#pragma weak ajustes_sense_aplicar
#pragma weak ajustes_sense_desfazer
#pragma weak ajustes_sense_geracao
#pragma weak ajustes_sense_op_rotulo
#pragma weak ajustes_sense_op_valor_nome
#pragma weak sensebyok_provedor
#pragma weak sensebyok_tem_chave
#pragma weak sensebyok_revisao
#pragma weak sensebyok_copiar_chave_interna
#pragma weak sensebyok_montar_envelope
#pragma weak sensebyok_limpar_req
#pragma weak sensebyok_extrair_texto_provedor
#pragma weak sensebyok_validar_resposta
#pragma weak cat_copiar_por_id
#pragma weak sensepeca_entender
#pragma weak sensepeca_responder
#pragma weak sensepeca_data_local
#pragma weak sensepeca_sem_rede
#pragma weak ondever_pais
#pragma weak agenda_hoje
#pragma weak cat_revisao
#pragma weak rede_pedido_capacidades
#pragma weak sensemix_sortear
#pragma weak sensemix_limpar_vistos
#pragma weak sensemix_revalidar_item
#pragma weak sensemix_revalidar_resultado
#pragma weak sensemix_para_usr_itens
#pragma weak sensemix_tag_fileira
#pragma weak sensemix_titulo_pt
#pragma weak video_estatisticas
#pragma weak video_tocando
#pragma weak video_falhou
#pragma weak video_bufferando_ms
#pragma weak rede_hosts_ler
#pragma weak agenda_registro
#pragma weak cat_visto
#endif
extern int perfil_infantil(int idx);
extern __attribute__((weak)) int player_aberto(void);
extern __attribute__((weak)) int stream_atual(void);
extern __attribute__((weak)) void stream_farol_fatos(int *fonteDv, int *fonteHdr, int *fonteGBx10, int *fonteMbps,
                                                     int *fonteDebrid, int *temOutraFonte, int *temFonteMenor,
                                                     int *temFonteSemDv, int *temFonteSemDts, int *tvHdr,
                                                     int *tvDv, int *vazaoMbps);

#define SENSE_PRAZO_MS 5500u
#define SENSE_PECA_MS 3500
#define SENSE_HTTP_MAX 32768u
#define SENSE_UNDO_ITEMS 8
#define SENSE_SAUDE_CACHE_MAX 132
#define SENSE_SAUDE_POR_PAGINA 8   /* D8-09: ate oito sem paginar (SAU_POR_PAG) */

typedef struct {
  int         ativa;
  SenseAcaoTipo tipo;
  uint64_t    geracao;
  int         perfil;
  uint64_t    sessao;
  // lista
  int         catId;
  int         nSalvos;
  struct {
    char imdb[64];
    char titulo[120];
    char tipo[8];
    int  eraSalvo;
    int  prevCatId;
    int  catAplicada;
  } salvos[SENSE_UNDO_ITEMS];
  // lembrete
  char        lemCanal[80];
  char        lemNome[64];
  char        lemTitulo[120];
  time_t      lemIni;
  time_t      lemFim;
  char        agendaImdb[64];
  int         agendaAlternou;
  // fileira
  char        fileiraChave[32];
  // ajuste
  int         ajOp;
  int         ajPrevTema;
  int         ajPassosAplicados;
  int         ajMotor, ajDe, ajPara;   // mudado pelo motor de frases dos Ajustes
  char        ajChave[40];
  // sofa / familia
  unsigned    sofaPrevMask;
  int         sofaPrevFam;
  // regras permanentes
  SenseRegras regrasPrev;
  uint64_t    regrasRevDepois;
} SenseUndoState;

typedef struct SenseJob SenseJob;
struct SenseJob {
  uint64_t    gen;
  int         cancelar;
  int         perfilId;
  uint64_t    sessao;
  char        frase[SENSE_FRASE_MAX];
  char        url[512];
  char        aut[NV_AUT_TAM];
  char        via[128];
  char        perfil[64];
  char        idioma[16];
  char        tela[32];
  int         infantil;
  int         consentiu;
  long long   fimMs;
  unsigned    prazoMs;
  char       *corpo;
  size_t      nCorpo;
  SenseResposta preLocal;
  SenseByokProvedor byokProvedor;
  uint64_t    byokRev;
  unsigned    byokCatRev;
  int         byokCandN;
  SenseByokCandidato byokCands[SENSE_BYOK_CAND_MAX];
  SenseTitulo byokTitulos[SENSE_BYOK_CAND_MAX];
  char        byokRestricoes[512];
  int         temPeca;      // series, pessoas e sagas: o TMDB responde antes do servidor
  PecaPedido  peca;
  char        pecaHoje[12], pecaPais[8];
};

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static uint64_t        geracaoAtual = 0;
static SenseEstado     estadoAtual = SENSE_EST_LIVRE;
static SenseResposta   respAtual;
// A RESPOSTA PRONTA ANTERIOR (O1-05 "Voltar a resposta"): guardada quando um
// pedido novo chega por frase; vale so no mesmo perfil e sessao e so ate o
// proximo pedido.
static SenseResposta   respAnterior;
static int             temRespAnterior, respAntPerfil;
static uint64_t        respAntSessao;
static SenseJob       *jobAtual = NULL;
static pthread_t       fioAtual;
static int             fioVivo = 0;
static int             acaoExecutadaGen = 0;
static SenseUndoState  undoAtual;
static SenseTitulo     lastTitulos[SENSE_TITULOS_MAX];
static int             nLastTitulos = 0;
static char            navPendente[64];
static int             testeRedeOff = -1;
static long long     (*testeRelogioFn)(void) = NULL;
static int             sessaoPerfilAtual = -1;
static uint64_t        sessaoGenAtual = 0;
static SenseSaudeLinha saudeCache[SENSE_SAUDE_CACHE_MAX];
static int             saudeCacheN = 0;
static unsigned        saudeCacheRev = 0;
static int             saudeModo = 0;
static int             paginaAtual = 0;
static int             paginaTotal = 0;

#define SENSE_E5_POOL_MAX   36
#define SENSE_E5_POR_PAGINA  6
#define SENSE_E5_ALVO        5

static int             e5Ativo = 0;
static SenseTitulo     e5Pool[SENSE_E5_POOL_MAX];
static int             e5PoolN = 0;
static struct {
  char tipo[8];
  char imdb[64];
} e5Sel[SENSE_E5_ALVO];
static int             e5SelN = 0;
// RASCUNHO DA ESCOLHA 5 (SENSE.md 8): as marcas guardadas ao fechar para
// "Continuar", por perfil e sessao; restauradas ao reabrir so se ainda
// estiverem no conjunto; limpas ao concluir.
static struct { char tipo[8]; char imdb[64]; } e5Rasc[SENSE_E5_ALVO];
static int      e5RascN = 0, e5RascPerfil = -1;
static uint64_t e5RascSessao;

static int             sofaUiAtivo = 0;
static struct {
  int  indice;
  char nome[64];
  int  estado;
  int  elegivel;
} sofaSlots[SENSE_SOFA_MAX];
static int             sofaSlotN = 0;
static unsigned        sofaDraftMask = 0;

#define SENSE_TV_POR_PAGINA 4
static int             tvAtivo = 0;
static int             tvAplicado = 0;
static SenseTvMatriz   tvMatriz;
static char            tvStatusMsg[160];
#define SENSE_MIX_POR_PAGINA 6
static int               mixAtivo = 0;
static SenseMixTipo      mixTipoAtual = SENSE_MIX_COMEDIA;
static unsigned          mixSeedSeq = 1u;
static unsigned          mixSemente = 1u;
static int               mixFixado = 0;
static int               mixReshuffled = 0;
static char              mixChaveFixada[64];
static char              mixStatusMsg[160];

// Z01Irc: cada sorteio pede uma semente ESTRITAMENTE nova. O padrao antigo
// "(mixSeedSeq++) | 1u" no sorteio inicial contra "(++mixSeedSeq) | 1u" no
// re-embaralhar colidia: seq par fazia as duas cairem no MESMO numero impar
// e o cache de sensemix_sortear (lastSeed) devolvia a selecao anterior —
// o "Sortear outro" virava a mesma pagina do mix original. Aqui o passo de
// 2 mantem as sementes impares e sempre crescentes, sem colisao possivel
// entre os dois caminhos.
static unsigned mixProximaSemente(void) {
  mixSeedSeq += 2u;
  if (!mixSeedSeq) mixSeedSeq = 3u;
  return mixSeedSeq | 1u;
}
static SenseMixResultado mixRes;
static int             byokRespAtiva = 0;
static uint64_t        byokRespGen = 0;
static unsigned        byokRespCatRev = 0;
static SenseResposta   byokRespFallback;

static void byokZerarMem(void *p, size_t n) {
  volatile unsigned char *vp = (volatile unsigned char *)p;
  if (!vp || !n) return;
  while (n--) *vp++ = 0;
}

static void limparByokRespSemTrava(void) {
  byokRespAtiva = 0;
  byokRespGen = 0;
  byokRespCatRev = 0;
  memset(&byokRespFallback, 0, sizeof byokRespFallback);
}

static const char *txtLoc(const char *k) {
  const char *r = (k && i18n) ? i18n(k) : k;
  return (r && r[0]) ? r : (k ? k : "");
}

static void limparMixSemTrava(void) {
  mixAtivo = 0;
  mixTipoAtual = SENSE_MIX_COMEDIA;
  mixSemente = 1u;
  mixFixado = 0;
  mixReshuffled = 0;
  mixChaveFixada[0] = 0;
  mixStatusMsg[0] = 0;
  memset(&mixRes, 0, sizeof mixRes);
}

static void limparTvSemTrava(void) {
  tvAtivo = 0;
  tvAplicado = 0;
  memset(&tvMatriz, 0, sizeof tvMatriz);
  tvStatusMsg[0] = 0;
  limparMixSemTrava();
  limparByokRespSemTrava();
}

static void limparEstadoSessaoSemTrava(int novoP, uint64_t novaG) {
  geracaoAtual++;
  if (jobAtual) jobAtual->cancelar = 1;
  estadoAtual = SENSE_EST_LIVRE;
  memset(&respAtual, 0, sizeof respAtual);
  memset(&undoAtual, 0, sizeof undoAtual);
  nLastTitulos = 0;
  memset(lastTitulos, 0, sizeof lastTitulos);
  navPendente[0] = 0;
  acaoExecutadaGen = 0;
  saudeCacheN = 0;
  saudeCacheRev = 0;
  saudeModo = 0;
  paginaAtual = 0;
  paginaTotal = 0;
  e5Ativo = 0;
  e5PoolN = 0;
  e5SelN = 0;
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  limparTvSemTrava();
  sessaoPerfilAtual = novoP;
  sessaoGenAtual = novaG;
}

static void sincronizarSessaoSemTrava(int p, uint64_t g) {
  if (sessaoPerfilAtual < 0) {
    sessaoPerfilAtual = p;
    sessaoGenAtual = g;
  } else if (p != sessaoPerfilAtual || g != sessaoGenAtual) {
    limparEstadoSessaoSemTrava(p, g);
  }
}

// ------------------------------------------------------------ utilitarios ----
static void copiarTxt(char *dst, size_t cap, const char *src) {
  size_t n;
  if (!dst || !cap) return;
  if (!src) { dst[0] = 0; return; }
  n = strlen(src);
  if (n >= cap) {
    n = cap - 1;
    while (n > 0 && ((unsigned char)src[n] & 0xc0) == 0x80) n--;
  }
  if (n) memcpy(dst, src, n);
  dst[n] = 0;
}

static long long agoraMs(void) {
  if (testeRelogioFn) return testeRelogioFn() * 1000LL;
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

static time_t agoraSec(void) {
  if (testeRelogioFn) return (time_t)testeRelogioFn();
  return time(NULL);
}

static void dobrarAsciiMapa(const char *in, char *out, size_t cap, uint16_t *origOff) {
  size_t w = 0, i = 0;
  const unsigned char *s = (const unsigned char *)in;
  if (!out || !cap) return;
  if (!in) { out[0] = 0; if (origOff) origOff[0] = 0; return; }
  while (s[i] && w + 1 < cap) {
    size_t startI = i;
    unsigned char c = s[i++];
    if (c < 0x80) {
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = (char)tolower(c);
    } else if (c == 0xC3 && s[i]) {
      unsigned char d = s[i++];
      unsigned char ch = ' ';
      if ((d >= 0x80 && d <= 0x85) || (d >= 0xA0 && d <= 0xA5)) ch = 'a';
      else if (d == 0x87 || d == 0xA7) ch = 'c';
      else if ((d >= 0x88 && d <= 0x8B) || (d >= 0xA8 && d <= 0xAB)) ch = 'e';
      else if ((d >= 0x8C && d <= 0x8F) || (d >= 0xAC && d <= 0xAF)) ch = 'i';
      else if ((d >= 0x92 && d <= 0x96) || (d >= 0xB2 && d <= 0xB6)) ch = 'o';
      else if ((d >= 0x99 && d <= 0x9C) || (d >= 0xB9 && d <= 0xBC)) ch = 'u';
      else if (d == 0x91 || d == 0xB1) ch = 'n';
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = (char)ch;
    } else if ((c == 0xD0 || c == 0xD1) && s[i]) {
      // Cirilico -> ASCII para o fallback offline continuar entendendo pedidos
      // de catalogo em russo sem rede nem modelo. Apos ASCII, os aliases abaixo
      // cruzam com os generos PT/EN gravados no catalogo.
      static const char *const RU[32] = {
        "a","b","v","g","d","e","zh","z","i","i","k","l","m","n","o","p",
        "r","s","t","u","f","kh","ts","ch","sh","shch","","y","","e","yu","ya"
      };
      unsigned char d = s[i++];
      unsigned cp = ((unsigned)(c & 0x1F) << 6) | (unsigned)(d & 0x3F);
      const char *tr = NULL;
      if (cp == 0x401 || cp == 0x451) tr = "yo";
      else if (cp >= 0x410 && cp <= 0x42F) tr = RU[cp - 0x410];
      else if (cp >= 0x430 && cp <= 0x44F) tr = RU[cp - 0x430];
      if (!tr) tr = " ";
      for (size_t z = 0; tr[z] && w + 1 < cap; z++) {
        if (origOff) origOff[w] = (uint16_t)startI;
        out[w++] = tr[z];
      }
    } else if ((c & 0xE0) == 0xC0 && s[i]) {
      i++;
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = ' ';
    } else if ((c & 0xF0) == 0xE0 && s[i] && s[i + 1]) {
      i += 2;
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = ' ';
    } else if ((c & 0xF8) == 0xF0 && s[i] && s[i + 1] && s[i + 2]) {
      i += 3;
      if (origOff) origOff[w] = (uint16_t)startI;
      out[w++] = ' ';
    }
  }
  out[w] = 0;
  if (origOff) origOff[w] = (uint16_t)i;
}

static void dobrarAscii(const char *in, char *out, size_t cap) {
  dobrarAsciiMapa(in, out, cap, NULL);
}

/* O trecho precisa COMECAR uma palavra: «ass» nao vale em «classico», nem «erro»
   em «terror». O fim fica livre, para os radicais («lembr», «ativ»). */
static int temSubstr(const char *hay, const char *needle) {
  if (!hay || !needle || !needle[0]) return 0;
  for (const char *p = hay; (p = strstr(p, needle)) != NULL; p++)
    if (p == hay || !isalnum((unsigned char)needle[0]) || !isalnum((unsigned char)p[-1])) return 1;
  return 0;
}
/* A palavra (ou expressao) INTEIRA: «o que e» nao vale em «o que eu vejo». */
static int temPalavra(const char *hay, const char *pal) {
  size_t n = pal ? strlen(pal) : 0;
  if (!hay || !n) return 0;
  for (const char *p = hay; (p = strstr(p, pal)) != NULL; p++)
    if ((p == hay || !isalnum((unsigned char)p[-1])) && !isalnum((unsigned char)p[n])) return 1;
  return 0;
}
static int temAlguma(const char *hay, const char *const *pal) {
  for (; *pal; pal++) if (temPalavra(hay, *pal)) return 1;
  return 0;
}

static void limparTextoSimples(const char *in, char *out, size_t cap) {
  size_t w = 0;
  int esp = 1;
  if (!out || !cap) return;
  if (!in) { out[0] = 0; return; }
  for (size_t i = 0; in[i] && w + 1 < cap; i++) {
    unsigned char c = (unsigned char)in[i];
    if (c < 0x20 || c == 0x7F) {
      if (!esp && w + 1 < cap) { out[w++] = ' '; esp = 1; }
    } else if (c == ' ') {
      if (!esp && w + 1 < cap) { out[w++] = ' '; esp = 1; }
    } else {
      out[w++] = (char)c;
      esp = 0;
    }
  }
  while (w > 0 && out[w - 1] == ' ') w--;
  out[w] = 0;
}

static void capitalizarInicio(char *s) {
  if (s && (unsigned char)s[0] >= 'a' && (unsigned char)s[0] <= 'z')
    s[0] = (char)(s[0] - ('a' - 'A'));
}

static int extrairAnoMeta(const char *meta, char *anoOut, size_t cap) {
  if (!anoOut || !cap) return 0;
  anoOut[0] = 0;
  if (!meta) return 0;
  for (size_t i = 0; meta[i]; i++) {
    if (isdigit((unsigned char)meta[i]) && isdigit((unsigned char)meta[i + 1]) &&
        isdigit((unsigned char)meta[i + 2]) && isdigit((unsigned char)meta[i + 3])) {
      snprintf(anoOut, cap, "%.4s", meta + i);
      return atoi(anoOut);
    }
  }
  return 0;
}

static void preencherSenseTituloDeCat(int idx, const CatItem *ci, const char *motivo, SenseTitulo *out) {
  memset(out, 0, sizeof *out);
  out->catIndice = idx;
  if (!ci) return;
  copiarTxt(out->imdb, sizeof out->imdb, ci->imdb);
  copiarTxt(out->tipo, sizeof out->tipo, ci->tipo[0] ? ci->tipo : "movie");
  copiarTxt(out->titulo, sizeof out->titulo, ci->titulo);
  extrairAnoMeta(ci->meta, out->ano, sizeof out->ano);
  if (ci->nota > 0) snprintf(out->nota, sizeof out->nota, "%d%%", ci->nota);
  copiarTxt(out->poster, sizeof out->poster, ci->poster);
  copiarTxt(out->backdrop, sizeof out->backdrop, ci->backdrop);
  copiarTxt(out->sinopse, sizeof out->sinopse, ci->sinopse);
  if (motivo && motivo[0]) copiarTxt(out->motivo, sizeof out->motivo, txtLoc(motivo));
  else copiarTxt(out->motivo, sizeof out->motivo, txtLoc(ci->genero));
}

static int itemSeguroParaPerfil(const CatItem *ci) {
  if (!ci || !ci->imdb[0] || !ci->titulo[0]) return 0;
  if (sensepolitica_atual && sensepolitica_permite) {
    SensePoliticaSnap snap;
    sensepolitica_atual(&snap);
    if (!sensepolitica_permite(&snap.pol, ci)) return 0;
  }
  if (perfil_infantil_ativo && perfil_infantil_ativo()) {
    char gen[160];
    dobrarAscii(ci->genero, gen, sizeof gen);
    if (strstr(gen, "terror") || strstr(gen, "horror") ||
        strstr(gen, "crime") || strstr(gen, "adult"))
      return 0;
    if (strstr(ci->classificacao, "16") || strstr(ci->classificacao, "18"))
      return 0;
  }
  return 1;
}

static int tipoSerie(const char *t) {
  return t && (!strcmp(t, "series") || !strcmp(t, "show"));
}

// Mesma obra pelo tipo: texto identico, ou os dois certos da mesma base
// ("show" = "series"). Um tipo incerto ("anime") so casa com ele mesmo e vazio
// vale "movie" (o arquivo legado de Salvos le coluna vazia como "movie").
static int tipoCerto(const char *t) {
  return t && (!strcmp(t, "movie") || !strcmp(t, "series") || !strcmp(t, "show"));
}
static int tiposMesmaObra(const char *a, const char *b) {
  if (!a || !a[0]) a = "movie";
  if (!b || !b[0]) b = "movie";
  if (!strcmp(a, b)) return 1;
  return tipoCerto(a) && tipoCerto(b) && tipoSerie(a) == tipoSerie(b);
}

// O titulo confirmado na previa pela identidade estavel (id + tipo), nunca pelo
// indice: o catalogo pode ter sido trocado depois da previa e o indice antigo
// hoje aponta para outro titulo. A copia tem de ser da mesma obra da previa,
// inclusive sem tipo (cai na reconstrucao pela previa). 0 = nao ha copia valida.
static int copiarTituloConfirmado(const SenseTitulo *st, CatItem *ci) {
  int idx, ok;
  if (!st || !st->imdb[0] || !ci) return 0;
  if (cat_copiar_por_id) {
    ok = cat_copiar_por_id(st->imdb, st->tipo, ci);
  } else {
    if (!cat_indice_por_imdb || !cat_copiar_item) return 0;
    idx = cat_indice_por_imdb(st->imdb);
    ok = idx >= 0 && cat_copiar_item(idx, ci) && !strcmp(ci->imdb, st->imdb);
  }
  if (ok && st->tipo[0] && (!ci->tipo[0] || !tiposMesmaObra(ci->tipo, st->tipo))) ok = 0;
  return ok;
}

// A linha ja salva (Salvos: uma por id base) e a mesma obra do tipo dado?
// Sem a linha, ou sem salvos_tipo_de, nao ha o que confundir.
static int linhaSalvaOutraObra(const char *imdb, const char *tipo) {
  const char *salvo = salvos_tipo_de ? salvos_tipo_de(imdb) : NULL;
  return salvo && !tiposMesmaObra(salvo, tipo);
}

// A linha atual ainda e a alteracao que o Sense fez: mesmo id, mesma obra e a
// categoria que ele aplicou. Trocada ou editada depois, o Desfazer nao toca.
static int linhaAindaDoSense(const char *imdb, const char *tipo, int catAplicada) {
  if (salvos_tipo_de) {
    const char *salvo = salvos_tipo_de(imdb);
    if (!salvo || !tiposMesmaObra(salvo, tipo)) return 0;
  } else if (salvos_tem && !salvos_tem(imdb)) {
    return 0;
  }
  return !sorg_categoria_de || sorg_categoria_de(imdb) == catAplicada;
}

// ------------------------------------------------------ catalog matcher ------
static int tokenRelevante(const char *tok) {
  static const char *const STOP[] = {
    "a", "as", "o", "os", "um", "uma", "uns", "umas", "de", "do", "da", "dos", "das",
    "em", "no", "na", "nos", "nas", "por", "para", "pro", "pra", "com", "sem", "e", "ou",
    "que", "quero", "ver", "assistir", "filme", "filmes", "serie", "series", "algo",
    "cria", "criar", "nova", "novo", "lista", "categoria", "fileira", "prateleira",
    "home", "sobre", "fala", "fale", "me", "sobre", "esse", "esses", "essa", "essas",
    "comparar", "compara", "entre", "curto", "curtos", "bom", "boa", "hoje", "noite",
    "busca", "buscar", "procura", "procurar", "mostra", "mostrar", "lembre", "lembrete",
    /* como se pede e como se pergunta: nada disto e nome de titulo */
    "qual", "quais", "quem", "quando", "onde", "quantas", "quantos", "aquele", "aquela", "meu", "minha",
    "nota", "elenco", "sinopse", "dirige", "diretor", "tem", "episodio", "episodios", "temporada",
    "temporadas", "proximo", "proxima", "programa", "vejo", "vendo", "visto", "recomenda", "recomende",
    "sugere", "sugira", "indica", "alguma", "algum", "coisa", "qualquer", "ideia", "escolhe", "mim",
    "surpreenda", "estou", "tenho", "agora", "antes", "depois", "dormir", "favor", "opcoes",
    "the", "and", "for", "with", "from", "some", "something", "anything", "movie", "movies", "film", "films",
    "show", "shows", "watch", "what", "when", "where", "who", "which", "how", "should", "want", "tonight",
    "now", "have", "minutes", "about", "was", "recommend", "suggest",
    "una", "veo", "esta", "noche", "quiero", "pelicula", "peliculas",
    "une", "des", "les", "regarder", "soir", "veux", "quelque", "chose",
    "ich", "ein", "eine", "einen", "soll", "heute", "abend", "schauen", "etwas", "mochte",
    "cosa", "guardo", "stasera", "voglio", "qualcosa", "aksam", "izlesem", "istiyorum", "filmi", "bir", "sey"
  };
  if (strlen(tok) < 3) return 0;
  for (size_t i = 0; i < sizeof STOP / sizeof *STOP; i++)
    if (!strcmp(tok, STOP[i])) return 0;
  return 1;
}

static const char *mapearGeneroAliasSing(const char *tok);
/* Plural do pt/es: «comedias», «animacoes», «aventuras» valem o singular
   (I1-07: «crie uma fileira de comédias curtas» caia no topo do catalogo). */
static const char *mapearGeneroAlias(const char *tok) {
  const char *g = mapearGeneroAliasSing(tok);
  size_t n = strlen(tok);
  char sg[32];
  if (g || n < 4 || n >= sizeof sg) return g;
  if (n > 4 && !strcmp(tok + n - 3, "oes")) {   /* animacoes -> animacao */
    memcpy(sg, tok, n - 3); memcpy(sg + n - 3, "ao", 3);
    if ((g = mapearGeneroAliasSing(sg))) return g;
  }
  if (tok[n - 1] == 's') {
    memcpy(sg, tok, n - 1); sg[n - 1] = 0;
    if ((g = mapearGeneroAliasSing(sg))) return g;
  }
  return NULL;
}
static const char *mapearGeneroAliasSing(const char *tok) {
  if (!strcmp(tok, "ficcao") || !strcmp(tok, "scifi") || !strcmp(tok, "cientifica") ||
      !strcmp(tok, "science") || !strcmp(tok, "fantastika")) return "ficcao";
  if (!strcmp(tok, "suspense") || !strcmp(tok, "thriller") || !strcmp(tok, "triller")) return "thriller";
  if (!strcmp(tok, "acao") || !strcmp(tok, "action") || !strcmp(tok, "actionfilm") ||
      !strcmp(tok, "boevik")) return "action";
  if (!strcmp(tok, "comedia") || !strcmp(tok, "comedy") || !strcmp(tok, "engracado") ||
      !strcmp(tok, "komodie") || !strcmp(tok, "komediya")) return "comedia";
  if (!strcmp(tok, "terror") || !strcmp(tok, "horror") || !strcmp(tok, "medo") ||
      !strcmp(tok, "horreur") || !strcmp(tok, "horrorfilm") || !strcmp(tok, "korku") || !strcmp(tok, "uzhasy")) return "terror";
  if (!strcmp(tok, "animacao") || !strcmp(tok, "anime") || !strcmp(tok, "desenho") ||
      !strcmp(tok, "zeichentrick") || !strcmp(tok, "multfilm")) return "anim";
  if (!strcmp(tok, "romance") || !strcmp(tok, "romantico") || !strcmp(tok, "romantik") ||
      !strcmp(tok, "melodrama")) return "romanc";
  if (!strcmp(tok, "documentario") || !strcmp(tok, "doc") || !strcmp(tok, "dokumentarfilm") ||
      !strcmp(tok, "dokumentalny")) return "document";
  if (!strcmp(tok, "fantasia") || !strcmp(tok, "fantasy") || !strcmp(tok, "fantasie") ||
      !strcmp(tok, "fentezi")) return "fantas";
  if (!strcmp(tok, "aventura") || !strcmp(tok, "adventure") || !strcmp(tok, "abenteuer") ||
      !strcmp(tok, "priklyuchenie")) return "avent";
  return NULL;
}

static int ehNegacao(const char *w) {
  static const char *const N[] = { "sem", "no", "without", "nada", "menos", "exceto", "except", "nem",
                                   "sin", "sans", "ohne", "senza", NULL };
  for (int i = 0; N[i]; i++) if (!strcmp(w, N[i])) return 1;
  return 0;
}
/* Miolo sintatico da negacao: «sans scenes d'horreur» e «sem cenas de
   terror» negam o genero no fim do complemento, nao o substantivo generico. */
static int ehMioloNegacao(const char *w) {
  static const char *const M[] = { "cena", "cenas", "scene", "scenes", "the", "of", NULL };
  if (strlen(w) < 3) return 1;
  for (int i = 0; M[i]; i++) if (!strcmp(w, M[i])) return 1;
  return 0;
}
static int generoExcluido(const CatItem *ci, const char *const *excl, int n) {
  char ng[180];
  dobrarAscii(ci->genero, ng, sizeof ng);
  for (int i = 0; i < n; i++) {
    if (strstr(ng, excl[i])) return 1;
    if (!strcmp(excl[i], "terror") && strstr(ng, "horror")) return 1;
    if (!strcmp(excl[i], "anim") && strstr(ng, "anime")) return 1;
    if (!strcmp(excl[i], "ficcao") && (strstr(ng, "sci") || strstr(ng, "ficc"))) return 1;
    if (!strcmp(excl[i], "thriller") && strstr(ng, "suspense")) return 1;
    if (!strcmp(excl[i], "comedia") && strstr(ng, "comed")) return 1;
    if (!strcmp(excl[i], "action") && strstr(ng, "acao")) return 1;
  }
  return 0;
}
/* «sem terror», «no horror»: o nome do genero negado, para a fala. */
static const char *generoNegadoDaFrase(const char *norm) {
  static const struct { const char *alias, *nome; } NOMES[] = {
    { "terror", "terror" }, { "anim", "anime" }, { "comedia", "comédia" },
    { "action", "ação" }, { "romanc", "romance" }, { "thriller", "suspense" },
    { "ficcao", "ficção" }, { "document", "documentário" }, { "fantas", "fantasia" },
    { "avent", "aventura" }
  };
  const char *p = norm;
  int neg = 0;
  while (*p) {
    char w[32]; size_t k = 0;
    while (*p && !isalnum((unsigned char)*p)) p++;
    while (p[k] && isalnum((unsigned char)p[k]) && k + 1 < sizeof w) { w[k] = p[k]; k++; }
    w[k] = 0; p += k;
    if (!w[0]) break;
    if (ehNegacao(w)) { neg = 1; continue; }
    if (neg) {
      const char *ga = mapearGeneroAlias(w);
      if (ga) for (size_t i = 0; i < sizeof NOMES / sizeof NOMES[0]; i++)
        if (!strcmp(NOMES[i].alias, ga)) return NOMES[i].nome;
      neg = ehMioloNegacao(w);
    }
  }
  return NULL;
}
/* So as negacoes de genero da frase («sem terror sem anime»), na forma que
   buscarNoCatalogo entende; em `excl` os generos, para quem filtra sem busca. */
static int generosNegadosDaFrase(const char *norm, char *consulta, size_t cap, const char **excl, int max) {
  const char *p = norm;
  int neg = 0, n = 0;
  consulta[0] = 0;
  while (*p && n < max) {
    char w[32]; size_t k = 0;
    while (*p && !isalnum((unsigned char)*p)) p++;
    while (p[k] && isalnum((unsigned char)p[k]) && k + 1 < sizeof w) { w[k] = p[k]; k++; }
    w[k] = 0; p += k;
    if (!w[0]) break;
    if (ehNegacao(w)) { neg = 1; continue; }   /* «sem terror nem anime» */
    if (neg) {
      const char *ga = mapearGeneroAlias(w);
      size_t u = strlen(consulta);
      if (ga && u + strlen(w) + 6 < cap) { snprintf(consulta + u, cap - u, "sem %s ", w); excl[n++] = ga; }
      neg = ehMioloNegacao(w);
    }
  }
  return n;
}
static const char *consultaSemComandoBusca(const char *consulta) {
  static const char *const comandos[] = {
    "buscar ", "busca ", "procurar ", "procura ", "mostrar ", "mostra ",
    "quero ver ", "quero assistir "
  };
  for (size_t i = 0; i < sizeof comandos / sizeof *comandos; i++) {
    size_t n = strlen(comandos[i]);
    if (!strncmp(consulta, comandos[i], n)) return consulta + n;
  }
  return consulta;
}

// O que cabe no tempo (O6-05): limite de duracao em minutos para a busca seguinte;
// 0 = sem limite. Duracao conhecida acima do limite sai; desconhecida fica,
// atras, sem garantia (SENSE.md 11/12).
static int buscaLimiteMin;
// O que a ultima busca entendeu, para a resposta vazia dizer o motivo certo.
static struct { int nTok, nExcl, genero, barrados; } buscaInfo;

/* A palavra esta em `txt`? Inteira, ou o comeco de outra a partir de 5 letras
   («vingador» vale «vingadores»); nunca o meio («una» em «unaccustomed»). */
static int palavraEm(const char *txt, const char *tok) {
  return strlen(tok) >= 5 ? temSubstr(txt, tok) : temPalavra(txt, tok);
}
/* Todas as palavras que contam no titulo foram ditas? («onde assistir The Bear») */
static int tituloTodoDito(const char *nt, char tokens[][32], int nTok) {
  int n = 0;
  while (*nt) {
    char w[32]; size_t k = 0;
    while (*nt && !isalnum((unsigned char)*nt)) nt++;
    while (nt[k] && isalnum((unsigned char)nt[k]) && k + 1 < sizeof w) { w[k] = nt[k]; k++; }
    w[k] = 0; nt += k;
    if (!w[0]) break;
    if (!tokenRelevante(w)) continue;
    int dito = 0;
    for (int t = 0; t < nTok && !dito; t++) dito = !strcmp(tokens[t], w);
    if (!dito) return 0;
    n++;
  }
  return n > 0;
}
// Filme começado só precisa do que falta. A partir de 90% ele conta como visto.
static int minutosParaTerminar(const CatItem *ci) {
  if (!ci) return 0;
  if (!tipoSerie(ci->tipo) && ci->progresso > 0 && ci->progresso < 90 && ci->restanteMin > 0) return ci->restanteMin;
  return farolacha_minutos_meta ? farolacha_minutos_meta(ci->meta) : 0;
}
static int ehPedidoVago(const char *norm);
static void canonFraseBusca(const char *in, char *out, size_t cap);
static int buscarNoCatalogoModo(const char *consulta, int maxTitulos, int soTipoFilme,
                                int soTipoSerie, int soCurto, SenseTitulo *out,
                                int modoComparacao) {
  char normQ[256], tokens[10][32];
  int nTok = 0, totalCat, got = 0;
  int bestIdx[64];
  int bestScore[64];
  int bestNome[64];   /* pontos de nome, sem as palavras de genero */
  int nBest = 0;
  SensePoliticaSnap pSnap;
  int temPol = 0, usaSofaOrd = 0;
  char sofaExp[120];
  int temSofaExp = 0;

  if (!cat_n || !cat_item || !out || maxTitulos < 1) return 0;
  if (maxTitulos > SENSE_TITULOS_MAX) maxTitulos = SENSE_TITULOS_MAX;

  memset(&pSnap, 0, sizeof pSnap);
  if (sensepolitica_atual) { sensepolitica_atual(&pSnap); temPol = 1; }
  usaSofaOrd = temPol && !pSnap.pol.infantil && pSnap.pol.nPerfis >= 2 &&
               sensepolitica_ordenar_sofa;
  sofaExp[0] = 0;
  if (sensesofa_ativo && sensesofa_ativo() && sensesofa_explicacao)
    temSofaExp = sensesofa_explicacao(sofaExp, sizeof sofaExp) && sofaExp[0];

  dobrarAscii(consulta, normQ, sizeof normQ);
  const char *tituloPedido = consultaSemComandoBusca(normQ);
  char pedidoCan[256];
  int temExato = 0;
  canonFraseBusca(tituloPedido, pedidoCan, sizeof pedidoCan);
  totalCat = cat_n();
  if (pedidoCan[0]) {
    for (int i = 0; i < totalCat && !temExato; i++) {
      const CatItem *ci = cat_item(i);
      char nt[180], ntCan[180];
      if (!ci || !ci->imdb[0] || !ci->titulo[0]) continue;
      if (soTipoFilme && strcmp(ci->tipo, "movie") != 0) continue;
      if (soTipoSerie && strcmp(ci->tipo, "series") != 0) continue;
      dobrarAscii(ci->titulo, nt, sizeof nt);
      canonFraseBusca(nt, ntCan, sizeof ntCan);
      temExato = !strcmp(ntCan, pedidoCan);
    }
  }
  /* «sem terror», «no horror», «without anime»: o genero depois da negacao
     sai desta busca (nao pontua e exclui o titulo). */
  const char *excl[4];
  int nExcl = 0;
  {
    const char *p = normQ;
    int neg = 0;
    while (*p && nTok < 10) {
      while (*p && !isalnum((unsigned char)*p)) p++;
      if (!*p) break;
      size_t k = 0;
      char w[32];
      while (p[k] && isalnum((unsigned char)p[k]) && k + 1 < sizeof w) { w[k] = p[k]; k++; }
      w[k] = 0;
      p += k;
      if (ehNegacao(w)) { neg = 1; continue; }
      if (neg) {
        const char *ga = mapearGeneroAlias(w);
        neg = 0;
        if (ga && nExcl < 4) { excl[nExcl++] = ga; continue; }
        if (ehMioloNegacao(w)) { neg = 1; continue; }   /* «nada de terror», «sans scenes d'horreur» */
      }
      if (!strcmp(w, "olmayan") && nTok > 0) {   /* turco nega depois: «korku olmayan» */
        const char *ga = mapearGeneroAlias(tokens[nTok - 1]);
        if (ga && nExcl < 4) { excl[nExcl++] = ga; nTok--; continue; }
      }
      if (tokenRelevante(w)) copiarTxt(tokens[nTok++], sizeof tokens[0], w);
    }
  }

  memset(&buscaInfo, 0, sizeof buscaInfo);
  buscaInfo.nTok = nTok;
  buscaInfo.nExcl = nExcl;
  for (int t = 0; t < nTok; t++) if (mapearGeneroAlias(tokens[t])) buscaInfo.genero = 1;
  // Frase sem nome, genero nem condicao: so um pedido vago («me recomenda algo») ganha o topo.
  if (normQ[0] && !nTok && !nExcl && !soTipoFilme && !soTipoSerie && !soCurto && !buscaLimiteMin &&
      !temExato && !ehPedidoVago(normQ)) return 0;

  for (int i = 0; i < totalCat; i++) {
    const CatItem *ci = cat_item(i);
    char nt[180], ntCan[180], ng[180], nd[140];
    int score = 0;
    int ptPedido = 0;
    int dup = 0;

    if (!ci || !ci->imdb[0] || !ci->titulo[0]) continue;
    if (soTipoFilme && strcmp(ci->tipo, "movie") != 0) continue;
    if (soTipoSerie && strcmp(ci->tipo, "series") != 0) continue;
    if (nExcl && generoExcluido(ci, excl, nExcl)) continue;

    for (int b = 0; b < nBest; b++) {
      const CatItem *prev = cat_item(bestIdx[b]);
      if (prev && !strcmp(prev->imdb, ci->imdb)) { dup = 1; break; }
    }
    if (dup) continue;

    dobrarAscii(ci->titulo, nt, sizeof nt);
    canonFraseBusca(nt, ntCan, sizeof ntCan);
    dobrarAscii(ci->genero, ng, sizeof ng);
    dobrarAscii(ci->direcao, nd, sizeof nd);
    int tituloExato = pedidoCan[0] && !strcmp(ntCan, pedidoCan);

    if (temExato) {
      score = tituloExato ? 1000 + (ci->nota / 10) : 0;
    } else if (nTok == 0) {
      score = 10 + (ci->nota / 10);
    } else {
      /* Genero dito vale sozinho. O resto da frase precisa ser nome: a maioria das
         palavras no titulo ou na direcao, ou o titulo inteiro na frase. Uma palavra
         solta em comum («final», «que») nao e resposta. */
      int nNome = 0, nAchou = 0, ptNome = 0, ptSoNome = 0;
      for (int t = 0; t < nTok; t++) {
        const char *gAlias = mapearGeneroAlias(tokens[t]);
        int noTitulo = palavraEm(nt, tokens[t]), naDirecao = palavraEm(nd, tokens[t]);
        int noGenero = palavraEm(ng, tokens[t]) || (gAlias && (strstr(ng, gAlias) ||
            (!strcmp(gAlias, "ficcao") && (strstr(ng, "sci") || strstr(ng, "ficc"))) ||
            (!strcmp(gAlias, "thriller") && (strstr(ng, "suspense") || strstr(ng, "thrill"))) ||
            (!strcmp(gAlias, "action") && (strstr(ng, "acao") || strstr(ng, "action"))) ||
            (!strcmp(gAlias, "comedia") && (strstr(ng, "comed"))) ||
            (!strcmp(gAlias, "terror") && (strstr(ng, "terror") || strstr(ng, "horror")))));
        if (noGenero) score += 20;
        if (!gAlias && !noGenero) { nNome++; nAchou += noTitulo || naDirecao; }
        ptNome += (noTitulo ? 30 : 0) + (naDirecao ? 15 : 0);
        if (!gAlias && !noGenero) ptSoNome += (noTitulo ? 30 : 0) + (naDirecao ? 15 : 0);
      }
      if (ptNome && (score > 0 || !nNome || 2 * nAchou > nNome || tituloExato ||
                     (modoComparacao && nAchou > 0) || tituloTodoDito(nt, tokens, nTok))) {
        score += ptNome;
        ptPedido = ptSoNome;
      }
      if (score > 0) {
        if (tituloExato) score += 32;
        if (ci->nota >= 70) score += 3;
      }
    }

    if (score > 0 && temPol && pSnap.pol.familia && sensepolitica_bonus)
      score += sensepolitica_bonus(&pSnap.pol, ci);

    if (buscaLimiteMin > 0) {
      int mins = minutosParaTerminar(ci);
      if (mins > buscaLimiteMin) continue;
      if (mins > 0) score += 40;
    }
    if (soCurto) {
      /* «algo curto» (IDRAT): duracao conhecida acima do limite sai;
         desconhecida fica atras, sem garantia (SENSE.md 11/12). */
      int mins = farolacha_minutos_meta ? farolacha_minutos_meta(ci->meta) : 0;
      if (mins > FAROL_ACHA_CURTO_PADRAO) continue;
      if (mins > 0) score += 40;
    }

    if (score <= 0) continue;
    if (!itemSeguroParaPerfil(ci)) { buscaInfo.barrados++; continue; }

    int cap = (usaSofaOrd || (temPol && pSnap.pol.familia)) ? 64 : maxTitulos;
    if (nBest < cap) {
      bestIdx[nBest] = i;
      bestScore[nBest] = score;
      bestNome[nBest] = ptPedido;
      nBest++;
    } else {
      int minPos = 0;
      for (int b = 1; b < nBest; b++)
        if (bestScore[b] < bestScore[minPos]) minPos = b;
      if (score > bestScore[minPos]) {
        bestIdx[minPos] = i;
        bestScore[minPos] = score;
        bestNome[minPos] = ptPedido;
      }
    }
  }

  for (int a = 0; a < nBest; a++) {
    for (int b = a + 1; b < nBest; b++) {
      if (bestScore[b] > bestScore[a]) {
        int ti = bestIdx[a], ts = bestScore[a], tn = bestNome[a];
        bestIdx[a] = bestIdx[b]; bestScore[a] = bestScore[b]; bestNome[a] = bestNome[b];
        bestIdx[b] = ti; bestScore[b] = ts; bestNome[b] = tn;
      }
    }
  }

  if (usaSofaOrd && nBest > 1) {
    const CatItem *ptrs[64];
    int idxs[64], tmp[64], nOrd = nBest > 64 ? 64 : nBest;
    for (int k = 0; k < nOrd; k++) {
      ptrs[k] = cat_item(bestIdx[k]);
      idxs[k] = k;
    }
    sensepolitica_ordenar_sofa(&pSnap.pol, ptrs, idxs, nOrd);
    /* O gosto do grupo so desempata quem atende igual ao nome pedido. */
    for (int k = 1; k < nOrd; k++) {
      int v = idxs[k], j = k;
      for (; j > 0 && bestNome[idxs[j - 1]] < bestNome[v]; j--) idxs[j] = idxs[j - 1];
      idxs[j] = v;
    }
    for (int k = 0; k < nOrd; k++) tmp[k] = bestIdx[idxs[k]];
    for (int k = 0; k < nOrd; k++) bestIdx[k] = tmp[k];
  }

  if (nBest > maxTitulos) nBest = maxTitulos;

  for (int k = 0; k < nBest && got < maxTitulos; k++) {
    const CatItem *ci = cat_item(bestIdx[k]);
    char mot[120];
    if (!ci) continue;
    if (temSofaExp)
      copiarTxt(mot, sizeof mot, sofaExp);
    else if (ci->nota > 0 && ci->genero[0])
      snprintf(mot, sizeof mot, "%d%% · %.96s", ci->nota, txtLoc(ci->genero));
    else if (ci->genero[0])
      copiarTxt(mot, sizeof mot, ci->genero);
    else
      copiarTxt(mot, sizeof mot, ci->meta);
    preencherSenseTituloDeCat(bestIdx[k], ci, mot, &out[got++]);
  }
  return got;
}

static int buscarNoCatalogo(const char *consulta, int maxTitulos, int soTipoFilme,
                            int soTipoSerie, int soCurto, SenseTitulo *out) {
  return buscarNoCatalogoModo(consulta, maxTitulos, soTipoFilme, soTipoSerie, soCurto, out, 0);
}

static void canonFraseBusca(const char *in, char *out, size_t cap) {
  size_t w = 0;
  int esp = 1;
  if (!out || !cap) return;
  if (!in) { out[0] = 0; return; }
  for (size_t i = 0; in[i] && w + 1 < cap; i++) {
    unsigned char c = (unsigned char)in[i];
    if (isalnum(c)) {
      out[w++] = (char)c;
      esp = 0;
    } else if (!esp && w + 1 < cap) {
      out[w++] = ' ';
      esp = 1;
    }
  }
  while (w > 0 && out[w - 1] == ' ') w--;
  out[w] = 0;
}

static int tituloMencionadoNaFrase(const char *norm, const char *tituloNorm) {
  size_t n;
  const char *p;
  if (!norm || !tituloNorm || !tituloNorm[0]) return 0;
  n = strlen(tituloNorm);
  p = strstr(norm, tituloNorm);
  while (p) {
    int antesOk = (p == norm) || !isalnum((unsigned char)p[-1]);
    int depoisOk = !p[n] || !isalnum((unsigned char)p[n]);
    if (antesOk && depoisOk) return (int)(p - norm) + 1;
    p = strstr(p + 1, tituloNorm);
  }
  return 0;
}

// Comparacao e o caso em que a frase traz dois titulos completos. A busca por
// tokens perde o segundo titulo longo (o limite de dez tokens e consumido pelo
// primeiro) e pode responder com o fallback generico mesmo quando os dois estao
// no catalogo offline; primeiro procure os titulos como frase exata.
static int contarTituloNaFrase(const char *norm, const char *tituloNorm) {
  size_t n;
  const char *p;
  int total = 0;
  if (!norm || !tituloNorm || !tituloNorm[0]) return 0;
  n = strlen(tituloNorm);
  p = strstr(norm, tituloNorm);
  while (p) {
    int antesOk = (p == norm) || !isalnum((unsigned char)p[-1]);
    int depoisOk = !p[n] || !isalnum((unsigned char)p[n]);
    if (antesOk && depoisOk) total++;
    p = strstr(p + 1, tituloNorm);
  }
  return total;
}

static int anoDeQuatroDigitos(const char *p) {
  if (!p) return 0;
  for (int i = 0; i < 4; i++)
    if (!isdigit((unsigned char)p[i])) return 0;
  if (isdigit((unsigned char)p[4])) return 0;
  return (p[0] - '0') * 1000 + (p[1] - '0') * 100 + (p[2] - '0') * 10 + (p[3] - '0');
}

static int anoLogoAposTrecho(const char *canon, long pos, int len) {
  if (!canon || pos < 1 || len < 1) return 0;
  const char *p = canon + pos - 1 + len;
  for (int passo = 0; passo < 3 && p[passo]; passo++) {
    if ((passo == 0 || !isdigit((unsigned char)p[passo - 1])) && isdigit((unsigned char)p[passo])) {
      int ano = anoDeQuatroDigitos(p + passo);
      if (ano >= 1900 && ano <= 2100) return ano;
    }
  }
  return 0;
}

static int anoDoMeta(const char *meta) {
  return meta ? anoDeQuatroDigitos(meta) : 0;
}

static const char *semArtigoInicial(const char *titulo) {
  if (!strncmp(titulo, "the ", 4)) return titulo + 4;
  if (!strncmp(titulo, "os ", 3) || !strncmp(titulo, "as ", 3)) return titulo + 3;
  if (!strncmp(titulo, "o ", 2) || !strncmp(titulo, "a ", 2)) return titulo + 2;
  return titulo;
}

// O sufixo numerado ocupa um ou dois digitos inteiros, nunca o ano da edicao.
static int lerNumeroSequencia(const char *p, int *largura) {
  if (*p != ' ' || p[1] < '1' || p[1] > '9') return 0;
  int num = p[1] - '0', n = 2;
  if (isdigit((unsigned char)p[n])) num = num * 10 + (p[n++] - '0');
  if (p[n] && p[n] != ' ') return 0;
  *largura = n;
  return num;
}

static int acumularImdbUnico(int atual, int indice, const char *imdb) {
  if (atual == -2) return atual;
  if (atual == -1) return indice;
  const CatItem *prev = cat_item(atual);
  return prev && !strcmp(prev->imdb, imdb) ? atual : -2;
}

enum { SEQUENCIA_INCERTA = -2, SEQUENCIA_NAO_PEDIDA = -1 };

// Apelidos numerados conhecidos, ligados à obra e não à ordem do catálogo.
static const struct {
  const char *base;
  const char *imdb[3];
} apelidosSequencia[] = {
  { "matrix", { "tt0133093", "tt0234215", "tt0242653" } },
};

static int resolverSequenciaCatalogo(const char *base, size_t n, int numero) {
  int idxLiteral = -1, nivelLiteral = 0, temBase = 0;
  const char *imdbAlias = NULL;
  if (!n || numero < 1) return SEQUENCIA_NAO_PEDIDA;
  const char *semArtigo = semArtigoInicial(base);
  size_t artigo = (size_t)(semArtigo - base);
  if (artigo >= n) return SEQUENCIA_NAO_PEDIDA;
  base = semArtigo;
  n -= artigo;
  for (size_t a = 0; a < sizeof apelidosSequencia / sizeof *apelidosSequencia; a++) {
    if (strlen(apelidosSequencia[a].base) != n || strncmp(base, apelidosSequencia[a].base, n)) continue;
    temBase = 1;
    if ((size_t)numero <= sizeof apelidosSequencia[a].imdb / sizeof *apelidosSequencia[a].imdb)
      imdbAlias = apelidosSequencia[a].imdb[numero - 1];
    break;
  }
  int total = cat_n && cat_item ? cat_n() : 0;
  for (int i = 0; i < total; i++) {
    const CatItem *ci = cat_item(i);
    char norm[180], canon[180];
    if (!ci || !ci->imdb[0] || strcmp(ci->tipo, "movie")) continue;
    if (imdbAlias) {
      if (!strcmp(ci->imdb, imdbAlias) && itemSeguroParaPerfil(ci)) return i;
      continue;
    }
    dobrarAscii(ci->titulo, norm, sizeof norm);
    canonFraseBusca(norm, canon, sizeof canon);
    const char *t = semArtigoInicial(canon);
    if (strncmp(t, base, n) || (t[n] && t[n] != ' ')) continue;
    temBase = 1;
    int largura;
    int literal = lerNumeroSequencia(t + n, &largura);
    if (literal == numero) {
      int nivel = t[n + largura] ? 1 : 2;
      if (nivel > nivelLiteral) {
        nivelLiteral = nivel;
        idxLiteral = i;
      } else if (nivel == nivelLiteral)
        idxLiteral = acumularImdbUnico(idxLiteral, i, ci->imdb);
    }
  }
  if (nivelLiteral) {
    const CatItem *ci = idxLiteral >= 0 ? cat_item(idxLiteral) : NULL;
    return itemSeguroParaPerfil(ci) ? idxLiteral : SEQUENCIA_INCERTA;
  }
  return temBase ? SEQUENCIA_INCERTA : SEQUENCIA_NAO_PEDIDA;
}

static int buscarSequenciaDireta(const char *normConsulta, SenseTitulo *out) {
  char canon[SENSE_FRASE_MAX];
  canonFraseBusca(normConsulta, canon, sizeof canon);
  const char *titulo = consultaSemComandoBusca(canon);
  const char *sufixo = strrchr(titulo, ' ');
  int largura;
  if (!sufixo) return 0;
  int numero = lerNumeroSequencia(sufixo, &largura);
  if (!numero) return 0;
  int idx = resolverSequenciaCatalogo(titulo, (size_t)(sufixo - titulo), numero);
  if (idx == SEQUENCIA_INCERTA) return SEQUENCIA_INCERTA;
  if (idx < 0) return 0;
  const CatItem *ci = cat_item(idx);
  if (!itemSeguroParaPerfil(ci)) return SEQUENCIA_INCERTA;
  preencherSenseTituloDeCat(idx, ci, ci->genero, out);
  return 1;
}

static int canonEhConectorComparacao(const char *canon) {
  return canon && (!strcmp(canon, "contra") || !strcmp(canon, "versus") || !strcmp(canon, "vs"));
}

static int limiteTituloComparado(const char *resto) {
  if (!*resto) return 1;
  size_t n = strcspn(resto + 1, " ");
  return (n == 1 && (resto[1] == 'e' || resto[1] == 'y')) ||
         (n == 2 && !strncmp(resto + 1, "vs", n)) ||
         (n == 3 && (!strncmp(resto + 1, "com", n) || !strncmp(resto + 1, "and", n))) ||
         (n == 6 && !strncmp(resto + 1, "contra", n)) ||
         (n == 6 && !strncmp(resto + 1, "versus", n));
}

// A contagem em aposto não faz parte dos títulos mencionados.
static const char *inicioQuantidadeComparada(const char *norm) {
  const char *virgula = strrchr(norm, ',');
  if (!virgula) return NULL;
  const char *p = virgula + 1;
  while (*p == ' ') p++;
  if ((strncmp(p, "os", 2) && strncmp(p, "as", 2)) || p[2] != ' ') return NULL;
  p += 3;
  size_t digitos = strspn(p, "0123456789");
  if (!digitos || p[0] == '0') return NULL;
  p += digitos;
  return p[strspn(p, " .?!")] ? NULL : virgula;
}

static int canonTemToken(const char *canon, const char *token) {
  const char *q = canon;
  if (!canon || !token || !token[0]) return 0;
  while (*q) {
    while (*q && !isalnum((unsigned char)*q)) q++;
    size_t z = 0;
    char wt[32];
    while (q[z] && isalnum((unsigned char)q[z]) && z + 1 < sizeof wt) { wt[z] = q[z]; z++; }
    wt[z] = 0;
    q += z;
    if (!strcmp(wt, token)) return 1;
  }
  return 0;
}

static int buscarTitulosMencionados(const char *normConsulta, int maxTitulos,
                                    int soTipoFilme, int soTipoSerie,
                                    SenseTitulo *out, int *sequenciaIncerta) {
#define SENSE_MATCH_EXATO_MAX 32
  int totalCat, got = 0, nMatch = 0;
  long mpos[SENSE_MATCH_EXATO_MAX];
  int mind[SENSE_MATCH_EXATO_MAX], mlen[SENSE_MATCH_EXATO_MAX], mord[SENSE_MATCH_EXATO_MAX], mcross[SENSE_MATCH_EXATO_MAX], manoOk[SENSE_MATCH_EXATO_MAX];
  int mliteral[SENSE_MATCH_EXATO_MAX];
  char mcan[SENSE_MATCH_EXATO_MAX][180];
  int escolhidos[SENSE_MATCH_EXATO_MAX], nEsc = 0;
  if (!normConsulta || !cat_n || !cat_item || !out || maxTitulos < 1) return 0;
  if (maxTitulos > SENSE_TITULOS_MAX) maxTitulos = SENSE_TITULOS_MAX;
  char consultaCan[SENSE_FRASE_MAX];
  canonFraseBusca(normConsulta, consultaCan, sizeof consultaCan);
  totalCat = cat_n();

  int nApelidos = (int)(sizeof apelidosSequencia / sizeof *apelidosSequencia);
  for (int i = -nApelidos; i < totalCat; i++) {
    const CatItem *ci = i >= 0 ? cat_item(i) : NULL;
    char nt[180], ntCan[180];
    const char *p;
    if (i < 0) {
      if (soTipoSerie) continue;
      copiarTxt(ntCan, sizeof ntCan, apelidosSequencia[i + nApelidos].base);
    } else {
      if (!itemSeguroParaPerfil(ci)) continue;
      if (soTipoFilme && strcmp(ci->tipo, "movie") != 0) continue;
      if (soTipoSerie && strcmp(ci->tipo, "series") != 0) continue;
      dobrarAscii(ci->titulo, nt, sizeof nt);
      canonFraseBusca(nt, ntCan, sizeof ntCan);
    }
    int filme = i < 0 || !strcmp(ci->tipo, "movie");
    const char *titulo = filme ? semArtigoInicial(ntCan) : ntCan;
    if (!titulo[0]) continue;
    size_t n = strlen(titulo);
    size_t artigo = (size_t)(titulo - ntCan);
    p = strstr(consultaCan, titulo);
    while (p && nMatch < SENSE_MATCH_EXATO_MAX) {
      int antesOk = (p == consultaCan) || !isalnum((unsigned char)p[-1]);
      int depoisOk = !p[n] || !isalnum((unsigned char)p[n]);
      if (antesOk && depoisOk) {
        const char *inicio = p;
        if (artigo && (size_t)(p - consultaCan) >= artigo &&
            !strncmp(p - artigo, ntCan, artigo) &&
            (p - artigo == consultaCan || (p - artigo)[-1] == ' '))
          inicio -= artigo;
        size_t nTrecho = n + (size_t)(p - inicio);
        int largura = 0, idx = i;
        int numero = filme ? lerNumeroSequencia(p + n, &largura) : 0;
        if (numero) idx = resolverSequenciaCatalogo(inicio, nTrecho, numero);
        else if (i < 0) { p = strstr(p + 1, titulo); continue; }
        if (idx == SEQUENCIA_NAO_PEDIDA) { idx = i; largura = 0; }
        mpos[nMatch] = (long)(inicio - consultaCan) + 1;
        mlen[nMatch] = (int)nTrecho + largura;
        mind[nMatch] = idx;
        mliteral[nMatch] = i < 0 ? 2 : !largura && (size_t)(p - inicio) == artigo;
        copiarTxt(mcan[nMatch], sizeof mcan[0], ntCan);
        mcross[nMatch] = canonTemToken(ntCan, "vs") || canonTemToken(ntCan, "versus");
        int anoPedido = anoLogoAposTrecho(consultaCan, mpos[nMatch], mlen[nMatch]);
        const CatItem *citado = idx >= 0 ? cat_item(idx) : NULL;
        manoOk[nMatch] = anoPedido && citado && anoDoMeta(citado->meta) == anoPedido;
        nMatch++;
      }
      p = strstr(p + 1, titulo);
    }
    if (nMatch >= SENSE_MATCH_EXATO_MAX) break;
  }

  for (int i = 0; i < nMatch; i++) mord[i] = i;
  for (int a = 0; a < nMatch; a++) {
    for (int b = a + 1; b < nMatch; b++) {
      int ma = mord[a], mb = mord[b];
      int antes = 0;
      if (mpos[mb] < mpos[ma]) antes = 1;
      else if (mpos[mb] == mpos[ma]) {
        if (mcross[mb] != mcross[ma]) antes = !mcross[mb];
        else if (mlen[mb] != mlen[ma]) antes = mlen[mb] > mlen[ma];
        else if (mliteral[mb] != mliteral[ma]) antes = mliteral[mb] > mliteral[ma];
        else if (manoOk[mb] != manoOk[ma]) antes = manoOk[mb];
        else antes = mb < ma;
      }
      if (antes) {
        mord[a] = mb;
        mord[b] = ma;
      }
    }
  }

  int baseM[SENSE_MATCH_EXATO_MAX], nBase = 0;
  long cobertoAte = -1;
  for (int om = 0; om < nMatch; om++) {
    int mi = mord[om];
    if (canonEhConectorComparacao(mcan[mi])) {
      int temAntes = 0, temDepois = 0;
      for (int k = 0; k < nMatch; k++) {
        if (k == mi || canonEhConectorComparacao(mcan[k])) continue;
        if (mpos[k] < mpos[mi]) temAntes = 1;
        if (mpos[k] > mpos[mi]) temDepois = 1;
      }
      if (temAntes && temDepois) continue;
    }
    if ((long)mpos[mi] < cobertoAte) continue;
    baseM[nBase++] = mi;
    cobertoAte = mpos[mi] + mlen[mi];
    if (mind[mi] == SEQUENCIA_INCERTA) *sequenciaIncerta = 1;
  }
  // Sem o título-base no catálogo, a busca aproximada não pode descartar o número.
  if (!soTipoSerie && !*sequenciaIncerta) {
    for (const char *p = strchr(consultaCan, ' '); p; p = strchr(p + 1, ' ')) {
      int largura, coberto = 0;
      if (!lerNumeroSequencia(p, &largura) || !limiteTituloComparado(p + largura)) continue;
      long iniNum = (long)(p - consultaCan) + 2;
      long fimNum = (long)(p - consultaCan) + largura + 1;
      for (int b = 0; b < nBase; b++) {
        int mi = baseM[b];
        if (mpos[mi] <= iniNum && mpos[mi] + mlen[mi] >= fimNum) { coberto = 1; break; }
      }
      if (!coberto) { *sequenciaIncerta = 1; break; }
    }
  }

  for (int om = 0; om < nMatch && nEsc < maxTitulos; om++) {
    int mi = mord[om];
    int trechoBase = 0, mencoes = 0, mesmoTitulo = 0, dupImdb = 0, trechoUsado = 0;
    const CatItem *ci = mind[mi] >= 0 ? cat_item(mind[mi]) : NULL;
    if (!ci) continue;
    for (int b = 0; b < nBase; b++) {
      int bm = baseM[b];
      if (!strcmp(mcan[bm], mcan[mi])) mencoes++;
      if (mpos[bm] == mpos[mi] && mlen[bm] == mlen[mi] &&
          !strcmp(mcan[bm], mcan[mi]))
        trechoBase = 1;
    }
    if (!trechoBase) continue;
    for (int k = 0; k < nEsc; k++) {
      const CatItem *prev = cat_item(mind[escolhidos[k]]);
      if (prev && !strcmp(prev->imdb, ci->imdb)) dupImdb = 1;
      if (!strcmp(mcan[escolhidos[k]], mcan[mi])) mesmoTitulo++;
      if (mpos[escolhidos[k]] == mpos[mi] && mlen[escolhidos[k]] == mlen[mi]) trechoUsado = 1;
    }
    if (dupImdb || trechoUsado || mesmoTitulo >= mencoes) continue;
    escolhidos[nEsc++] = mi;
  }

  for (int i = 0; i < nEsc; i++) {
    int idx = mind[escolhidos[i]];
    const CatItem *ci = cat_item(idx);
    preencherSenseTituloDeCat(idx, ci, ci->genero, &out[got++]);
  }
  return got;
#undef SENSE_MATCH_EXATO_MAX
}

static int tituloSenseRepetido(const SenseTitulo *base, int n, const SenseTitulo *cand,
                               const char *normConsulta) {
  char ca[180], cb[180], ta[180], tb[180], consultaCan[SENSE_FRASE_MAX];
  int mesmos = 0, ocorrencias;
  if (!base || !cand) return 0;
  if (cand->imdb[0]) {
    for (int i = 0; i < n; i++)
      if (!strcmp(base[i].imdb, cand->imdb)) return 1;
  }
  dobrarAscii(cand->titulo, ta, sizeof ta);
  canonFraseBusca(ta, ca, sizeof ca);
  for (int i = 0; i < n; i++) {
    dobrarAscii(base[i].titulo, tb, sizeof tb);
    canonFraseBusca(tb, cb, sizeof cb);
    if (ca[0] && !strcmp(ca, cb)) mesmos++;
  }
  if (!mesmos) return 0;
  canonFraseBusca(normConsulta, consultaCan, sizeof consultaCan);
  ocorrencias = contarTituloNaFrase(consultaCan, ca);
  return mesmos >= ocorrencias;
}

static int tituloTemTokenExato(const SenseTitulo *titulo, const char *token) {
  char nt[180], nc[180];
  if (!titulo || !token || !token[0]) return 0;
  dobrarAscii(titulo->titulo, nt, sizeof nt);
  canonFraseBusca(nt, nc, sizeof nc);
  const char *q = nc;
  while (*q) {
    while (*q && !isalnum((unsigned char)*q)) q++;
    size_t z = 0;
    char wt[32];
    while (q[z] && isalnum((unsigned char)q[z]) && z + 1 < sizeof wt) { wt[z] = q[z]; z++; }
    wt[z] = 0;
    q += z;
    if (!strcmp(wt, token)) return 1;
  }
  return 0;
}

// Quando dois titulos ja foram reconhecidos, so o restante da frase pode
// representar um terceiro pedido. Buscar a frase inteira faria conectivos e
// palavras dos proprios titulos competirem com o titulo abreviado.
static int montarBuscaComplementar(const char *normConsulta, const SenseTitulo *titulos,
                                   int nTitulos, char *out, size_t cap) {
  char consultaCan[SENSE_FRASE_MAX];
  size_t wout = 0;
  if (!out || !cap) return 0;
  out[0] = 0;
  if (!normConsulta) return 0;
  canonFraseBusca(normConsulta, consultaCan, sizeof consultaCan);
  const char *p = consultaCan;
  while (*p) {
    while (*p && !isalnum((unsigned char)*p)) p++;
    if (!*p) break;
    size_t k = 0;
    char w[32];
    while (p[k] && isalnum((unsigned char)p[k]) && k + 1 < sizeof w) { w[k] = p[k]; k++; }
    w[k] = 0;
    p += k;
    if (!tokenRelevante(w)) continue;
    if (!strcmp(w, "contra") || !strcmp(w, "versus") || !strcmp(w, "vs")) {
      int separador = 0;
      for (int i = 0; i < nTitulos; i++) {
        char nt[180], nc[180];
        dobrarAscii(titulos[i].titulo, nt, sizeof nt);
        canonFraseBusca(nt, nc, sizeof nc);
        if (tituloMencionadoNaFrase(p, nc)) { separador = 1; break; }
      }
      if (separador) continue;
    }
    int noTitulo = 0;
    for (int i = 0; i < nTitulos; i++) {
      if (tituloTemTokenExato(&titulos[i], w)) { noTitulo = 1; break; }
    }
    if (noTitulo) continue;
    size_t nw = strlen(w);
    if (wout + nw + 2 >= cap) break;
    if (wout) out[wout++] = ' ';
    memcpy(out + wout, w, nw + 1);
    wout += nw;
  }
  return wout > 0;
}

static void registrarContextoTitulos(const SenseResposta *r) {
  SenseTitulo buf[SENSE_TITULOS_MAX];
  int nb = 0;
  if (!r) return;
  for (int b = 0; b < r->nBlocos && nb < SENSE_TITULOS_MAX; b++) {
    const SenseBloco *bl = &r->blocos[b];
    if (bl->tipo != SENSE_B_TITULOS && bl->tipo != SENSE_B_COMPARAR && bl->tipo != SENSE_B_FICHA)
      continue;
    for (int i = 0; i < bl->nTitulos && nb < SENSE_TITULOS_MAX; i++) {
      if (bl->titulos[i].imdb[0] && bl->titulos[i].titulo[0])
        buf[nb++] = bl->titulos[i];
    }
  }
  if (nb > 0) {
    memcpy(lastTitulos, buf, sizeof buf[0] * (size_t)nb);
    nLastTitulos = nb;
  }
}

static void adicionarSugestao(SenseResposta *r, const char *s) {
  if (!r || !s || !s[0] || r->nSugestoes >= SENSE_SUGESTOES_MAX) return;
  for (int i = 0; i < r->nSugestoes; i++)
    if (!strcmp(r->sugestoes[i], s)) return;
  copiarTxt(r->sugestoes[r->nSugestoes++], sizeof r->sugestoes[0], s);
}

static void adicionarFato(SenseBloco *b, const char *k, const char *v) {
  if (!b || !k || !v || !k[0] || !v[0] || b->nFatos >= SENSE_FATOS_MAX) return;
  copiarTxt(b->fatos[b->nFatos][0], sizeof b->fatos[0][0], k);
  copiarTxt(b->fatos[b->nFatos][1], sizeof b->fatos[0][1], v);
  b->nFatos++;
}

// ------------------------------------------------ extraidores de parametros --
static void extrairNomeApos(const char *orig, const char *norm, const uint16_t *origOff,
                            const char *const *marcas, int nMarcas, char *out,
                            size_t cap, const char *padrao) {
  const char *pBest = NULL;
  for (int i = 0; i < nMarcas; i++) {
    const char *m = strstr(norm, marcas[i]);
    if (m) {
      const char *ap = m + strlen(marcas[i]);
      if (!pBest || ap > pBest) pBest = ap;
    }
  }
  if (pBest) {
    size_t normStart = (size_t)(pBest - norm);
    char normRest[SENSE_FRASE_MAX];
    copiarTxt(normRest, sizeof normRest, pBest);
    static const char *const CAUDAS[] = {
      " na home", " nos salvos", " pra mim", " para mim", " por favor",
      " hoje", " amanha", " com esses", " com essas", " desses", " dessas"
    };
    size_t cutNormLen = strlen(normRest);
    for (size_t c = 0; c < sizeof CAUDAS / sizeof *CAUDAS; c++) {
      char *hit = strstr(normRest, CAUDAS[c]);
      if (hit && (size_t)(hit - normRest) < cutNormLen)
        cutNormLen = (size_t)(hit - normRest);
    }
    if (!strncmp(normRest, "de ", 3)) { normStart += 3; cutNormLen = cutNormLen > 3 ? cutNormLen - 3 : 0; }
    else if (!strncmp(normRest, "da ", 3)) { normStart += 3; cutNormLen = cutNormLen > 3 ? cutNormLen - 3 : 0; }
    else if (!strncmp(normRest, "do ", 3)) { normStart += 3; cutNormLen = cutNormLen > 3 ? cutNormLen - 3 : 0; }
    else if (!strncmp(normRest, "para ", 5)) { normStart += 5; cutNormLen = cutNormLen > 5 ? cutNormLen - 5 : 0; }
    else if (!strncmp(normRest, "sobre ", 6)) { normStart += 6; cutNormLen = cutNormLen > 6 ? cutNormLen - 6 : 0; }
    else if (!strncmp(normRest, "a ", 2)) { normStart += 2; cutNormLen = cutNormLen > 2 ? cutNormLen - 2 : 0; }
    else if (!strncmp(normRest, "o ", 2)) { normStart += 2; cutNormLen = cutNormLen > 2 ? cutNormLen - 2 : 0; }

    size_t oIni = origOff ? origOff[normStart] : normStart;
    size_t oFim = origOff ? origOff[normStart + cutNormLen] : strlen(orig);
    size_t oLen = oFim > oIni ? oFim - oIni : 0;
    char tmp[SENSE_FRASE_MAX];
    if (oLen >= sizeof tmp) oLen = sizeof tmp - 1;
    if (oIni < strlen(orig) && oLen > 0) {
      memcpy(tmp, orig + oIni, oLen);
      tmp[oLen] = 0;
      while (oLen > 0 && (tmp[oLen - 1] == '?' || tmp[oLen - 1] == '!' || tmp[oLen - 1] == '.' || tmp[oLen - 1] == ' '))
        tmp[--oLen] = 0;
      limparTextoSimples(tmp, out, cap);
      capitalizarInicio(out);
      if (out[0]) return;
    }
  }
  copiarTxt(out, cap, padrao);
}

static void calcularHorarioLembrete(const char *norm, time_t *iniOut, time_t *fimOut, char *hhmmOut, size_t cap) {
  time_t agora = agoraSec();
  struct tm lt;
  int minDelta = -1;
  int hora = -1, min = 0;
  int amanha = temSubstr(norm, "amanha") || temSubstr(norm, "tomorrow");

  localtime_r(&agora, &lt);

  // "daqui 30 min" / "em 15 min" / "in 20 min"
  for (const char *p = norm; *p; p++) {
    if ((!strncmp(p, "daqui ", 6) || !strncmp(p, "em ", 3) || !strncmp(p, "in ", 3)) &&
        isdigit((unsigned char)p[strcspn(p, "0123456789")])) {
      const char *q = p;
      while (*q && !isdigit((unsigned char)*q)) q++;
      int v = atoi(q);
      if (v > 0 && v <= 720) {
        if (strstr(q, "hora") || strstr(q, "hour")) minDelta = v * 60;
        else minDelta = v;
        break;
      }
    }
  }

  if (minDelta > 0) {
    time_t alvo = agora + (time_t)minDelta * 60;
    struct tm t2;
    localtime_r(&alvo, &t2);
    *iniOut = alvo;
    *fimOut = alvo + 3600;
    snprintf(hhmmOut, cap, "%02d:%02d", t2.tm_hour, t2.tm_min);
    return;
  }

  // Procura HH:MM ou HHhMM ou HHh
  for (const char *p = norm; *p; p++) {
    if (isdigit((unsigned char)*p)) {
      char *fimNum = NULL;
      long h = strtol(p, &fimNum, 10);
      if (fimNum > p && h >= 0 && h <= 23 && (*fimNum == ':' || *fimNum == 'h' || *fimNum == 'H')) {
        hora = (int)h;
        min = 0;
        if (isdigit((unsigned char)fimNum[1])) {
          min = (int)strtol(fimNum + 1, NULL, 10);
          if (min < 0 || min > 59) min = 0;
        }
        break;
      }
      if (p > norm && (p[-1] == ' ' || p[-1] == 's') && h >= 1 && h <= 23 &&
          (strstr(norm, "hora") || strstr(norm, "pm") || strstr(norm, "am") ||
           temSubstr(norm, "as ") || temSubstr(norm, "at "))) {
        hora = (int)h;
        if (strstr(norm, "pm") && hora < 12) hora += 12;
        min = 0;
        break;
      }
    }
  }

  if (hora >= 0) {
    struct tm t2 = lt;
    t2.tm_hour = hora;
    t2.tm_min = min;
    t2.tm_sec = 0;
    time_t alvo = mktime(&t2);
    if (amanha || alvo <= agora + 60) alvo += 86400;
    *iniOut = alvo;
    *fimOut = alvo + 3600;
    snprintf(hhmmOut, cap, "%02d:%02d", hora, min);
    return;
  }

  // Padrao: proxima hora cheia (+1h)
  time_t alvo = agora + 3600;
  struct tm t2;
  localtime_r(&alvo, &t2);
  *iniOut = alvo;
  *fimOut = alvo + 3600;
  snprintf(hhmmOut, cap, "%02d:%02d", t2.tm_hour, t2.tm_min);
}

static void resolverChaveAjuste(const char *norm, char *chaveOut, size_t cap,
                                char *valOut, size_t vcap, char *alvoOut, size_t acap) {
  int desligar = temSubstr(norm, "deslig") || temSubstr(norm, "desativ") ||
                 temSubstr(norm, "tirar") || temSubstr(norm, "sem ") ||
                 temSubstr(norm, "turn off") || temSubstr(norm, "disable");
  copiarTxt(valOut, vcap, desligar ? "desligar" : "ligar");
  alvoOut[0] = 0;

  if (temSubstr(norm, "atmos")) { copiarTxt(chaveOut, cap, "dolbyAtmos"); return; }
  if (temSubstr(norm, "dolby") || temSubstr(norm, "vision")) { copiarTxt(chaveOut, cap, "dolbyVision"); return; }
  if (temSubstr(norm, "hdr")) { copiarTxt(chaveOut, cap, "fonteHdrLocal"); return; }
  if (temSubstr(norm, "vidro") || temSubstr(norm, "glass")) { copiarTxt(chaveOut, cap, "vidroLocal"); return; }
  if (temSubstr(norm, "animac")) { copiarTxt(chaveOut, cap, "animacoes"); return; }
  if (temSubstr(norm, "relogio")) { copiarTxt(chaveOut, cap, "relogioTelaLocal"); return; }
  if (temSubstr(norm, "trailer")) { copiarTxt(chaveOut, cap, "trailerAuto"); return; }
  if (temSubstr(norm, "esmaec")) { copiarTxt(chaveOut, cap, "esmaecerLocal"); return; }
  if (temSubstr(norm, "manual")) { copiarTxt(chaveOut, cap, "escolherFonteManual"); return; }
  if (temSubstr(norm, "selo") && temSubstr(norm, "visto")) { copiarTxt(chaveOut, cap, "seloVistoLocal"); return; }
  if (temSubstr(norm, "qualidade") || temSubstr(norm, "4k") || temSubstr(norm, "1080")) {
    copiarTxt(chaveOut, cap, "qualidade");
    if (temSubstr(norm, "4k")) copiarTxt(valOut, vcap, "4k");
    else if (temSubstr(norm, "1080")) copiarTxt(valOut, vcap, "1080p");
    return;
  }
  if (temSubstr(norm, "cor") || temSubstr(norm, "acento") ||
      temSubstr(norm, "azul") || temSubstr(norm, "roxo") || temSubstr(norm, "verde") ||
      temSubstr(norm, "vermelh") || temSubstr(norm, "dourad")) {
    copiarTxt(chaveOut, cap, "corDestaque");
    if (temSubstr(norm, "azul")) copiarTxt(alvoOut, acap, "azul");
    else if (temSubstr(norm, "roxo")) copiarTxt(alvoOut, acap, "roxo");
    else if (temSubstr(norm, "verde")) copiarTxt(alvoOut, acap, "verde");
    else if (temSubstr(norm, "vermelh")) copiarTxt(alvoOut, acap, "vermelho");
    else if (temSubstr(norm, "dourad")) copiarTxt(alvoOut, acap, "dourado");
    return;
  }
  chaveOut[0] = 0;
}

// -------------------------------------------------- respostas locais Nuvio ---
typedef struct {
  const char *chaves[8];
  const char *titulo;
  const char *corpo;
  const char *fatos[4][2];
  const char *sug[3];
} SenseKbItem;

static const SenseKbItem SENSE_KB[] = {
  {
    { "legenda", "subtitle", "subtit", "sincron", "caption" },
    "Configurar legendas no Nuvio",
    "Ajuste idioma, estilo e sincronia em Ajustes › Idiomas e legendas. Durante o filme, aperte CIMA para trocar a faixa ou ajustar o atraso.",
    {
      { "Caminho", "Ajustes › Idiomas e legendas" },
      { "No player", "Botão Legendas ou Seta para cima" },
      { "ASS com estilo", "Motor ASS + tamanho e contorno" },
      { "Sincronia", "Atraso ou AutoSync direto no filme" }
    },
    { "Abrir Ajustes", "Ativar Dolby Vision", "Como funciona o Vai Tocar?" }
  },
  {
    { "ilha", "relogio", "central", "segurar", "ch+", "atalho" },
    "Ilha do relógio e botão CH+",
    "Toque em CH+ ou no botão azul para abrir a Ilha do relógio na aba Sense. Segure CH+ para abrir o Nuvio Sense já ouvindo e acessar a Central de controle.",
    {
      { "Toque curto em CH+", "Abre a Ilha do relógio (aba Sense)" },
      { "Segurar CH+", "Abre o Nuvio Sense já ouvindo" },
      { "Trocar atalho", "Ajustes › Sobre e ajuda › Sense › Segurar botão da ilha" },
      { "Dentro do Sense", "Botão para a Central de controle" }
    },
    { "Abrir Central de controle", "Ativar Dolby Vision", "Como funciona o Vai Tocar?" }
  },
  {
    { "vai tocar", "verde", "cache", "debrid", "fonte", "stream" },
    "Vai Tocar e qualidade das fontes",
    "O Vai Tocar testa a fonte antes da reprodução. Se algo falhar, o Sense pode trocar a fonte ou o formato automaticamente.",
    {
      { "Ponto verde", "Em cache e compatível com esta TV" },
      { "Correção automática do Sense", "Troca a fonte, ajusta o som ou amplia o buffer se travar" },
      { "Detalhes", "Linha técnica no topo da página do título" },
      { "Diagnóstico", "6 etapas dentro do player ou aqui" }
    },
    { "Diagnosticar vídeo", "Comparar dois filmes", "Criar lista de ficção científica" }
  },
  {
    { "lista", "salvos", "categoria", "lembrete", "fileira", "home" },
    "Listas, lembretes e fileiras por voz",
    "Peça ao Sense para criar categorias em Salvos, marcar lembretes ou montar fileiras na Tela inicial. As ações são imediatas e podem ser desfeitas com um clique.",
    {
      { "Criar lista", "'Cria uma lista de ficção científica'" },
      { "Lembrete", "'Me lembre às 21h de ver Duna'" },
      { "Fileira na Tela inicial", "'Cria uma fileira de suspense'" },
      { "Reverter", "Botão Desfazer no próprio cartão" }
    },
    { "Criar lista de ficção científica", "Me lembre às 21h de ver algo", "Criar fileira de suspense na Home" }
  },
  {
    { "nuvio", "sense", "ajuda" },
    "Como funciona o Nuvio Sense",
    "O Sense responde dúvidas sobre o Nuvio e filmes, busca nos catálogos, compara títulos, diagnostica travamentos e executa ações na TV que você pode desfazer com um clique.",
    {
      { "Catálogos", "Busca e recomenda por voz ou texto" },
      { "Ações locais", "Listas, lembretes, fileiras e ajustes" },
      { "Correção automática", "Resolve problemas de fonte, som e HDR durante a reprodução" },
      { "Privacidade", "Pode rodar 100% nesta TV" }
    },
    { "Como configurar legendas?", "Quero filmes de ficção científica", "Ativar Dolby Vision" }
  }
};

// -------------------------------------------------- saude local e paginacao --
static const char *estadoSaudeKey(SenseSaudeEstado e) {
  switch (e) {
    case SENSE_SAUDE_OK:              return FT_SENSE_SAUDE_OK;
    case SENSE_SAUDE_LENTO:           return FT_SENSE_SAUDE_LENTO;
    case SENSE_SAUDE_FORA:            return FT_SENSE_SAUDE_FORA;
    case SENSE_SAUDE_DESLIGADO:       return FT_SENSE_SAUDE_DESLIGADO;
    case SENSE_SAUDE_NAO_CONFIGURADO: return FT_SENSE_SAUDE_NAO_CONFIGURADO;
    case SENSE_SAUDE_OFFLINE:         return FT_SENSE_SAUDE_OFFLINE;
    case SENSE_SAUDE_SEM_MEDIDA:
    default:                          return FT_SENSE_SAUDE_SEM_MEDIDA;
  }
}

static void adicionarFato(SenseBloco *b, const char *k, const char *v);

static int saudeGravidade(const SenseSaudeLinha *l) {
  /* yBL1F: fora, depois lento, em dia e o resto */
  if (sensesaude_linha_fora(l)) return 0;
  if (l->estado == SENSE_SAUDE_LENTO) return 1;
  if (l->estado == SENSE_SAUDE_OK) return 2;
  return 3;
}
static int coletarLinhasSaude(int modo, SenseSaudeLinha *out, int max, unsigned *revOut) {
  SenseSaudeLinha todas[SENSE_SAUDE_CACHE_MAX];
  unsigned rev = 0;
  int total = sensesaude_listar ? sensesaude_listar(todas, SENSE_SAUDE_CACHE_MAX, &rev) : 0;
  int n = 0;
  if (total > SENSE_SAUDE_CACHE_MAX) total = SENSE_SAUDE_CACHE_MAX;
  for (int i = 0; i < total && n < max; i++) {
    if (modo == 2 && todas[i].origem != SENSE_SAUDE_DEBRID) continue;
    /* D8-09: no painel so entram os servicos em uso (nao configurado fica de fora) */
    if (modo == 1 && todas[i].estado == SENSE_SAUDE_NAO_CONFIGURADO) continue;
    out[n++] = todas[i];
  }
  /* yBL1F: os problemas primeiro (fora/isolado, lento), depois os OK e o resto */
  if (modo == 1) {
    for (int i = 1; i < n; i++) {
      SenseSaudeLinha x = out[i];
      int px = saudeGravidade(&x), j = i - 1;
      while (j >= 0 && saudeGravidade(&out[j]) > px) { out[j + 1] = out[j]; j--; }
      out[j + 1] = x;
    }
  }
  if (revOut) *revOut = rev;
  return n;
}

/* D8-09/10: as linhas da Saude aberta no painel (todas as paginas). */
int senseacao_saude_linhas(SenseSaudeLinha *out, int max) {
  int n = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  if (!out || max <= 0) return 0;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (saudeModo != 0) {
    n = saudeCacheN < max ? saudeCacheN : max;
    if (n > 0) memcpy(out, saudeCache, sizeof out[0] * (size_t)n);
  }
  pthread_mutex_unlock(&trava);
  return n;
}

static void preencherPaginaSaude(const SenseSaudeLinha *linhas, int n, int modo,
                                 int pag, SenseResposta *out) {
  SenseBloco *bf;
  int ini, fim, totalPags;
  int nConfDeb = 0, nMedDeb = 0, nLentoDeb = 0, semRede = 0;
  const char *primeiroLento = NULL;

  if (!out) return;
  memset(out, 0, sizeof *out);
  totalPags = n > 0 ? (n + SENSE_SAUDE_POR_PAGINA - 1) / SENSE_SAUDE_POR_PAGINA : 1;
  if (pag < 0) pag = 0;
  if (pag >= totalPags) pag = totalPags - 1;
  ini = pag * SENSE_SAUDE_POR_PAGINA;
  fim = ini + SENSE_SAUDE_POR_PAGINA;
  if (fim > n) fim = n;

  copiarTxt(out->intencao, sizeof out->intencao, modo == 2 ? "saude_debrid" : "saude");
  out->usouServidor = 0;
  out->nBlocos = 1;
  bf = &out->blocos[0];
  bf->tipo = SENSE_B_FICHA;
  copiarTxt(bf->cabecalho, sizeof bf->cabecalho,
            txtLoc(modo == 2 ? FT_SENSE_SAUDE_DEBRIDS : FT_SENSE_SAUDE_ADDONS));

  for (int i = 0; i < n; i++) {
    if (linhas[i].origem != SENSE_SAUDE_DEBRID) continue;
    if (linhas[i].estado != SENSE_SAUDE_NAO_CONFIGURADO) {
      nConfDeb++;
      if (linhas[i].estado == SENSE_SAUDE_OFFLINE) semRede = 1;
      if (linhas[i].amostras > 0) nMedDeb++;
      if (linhas[i].estado == SENSE_SAUDE_LENTO) {
        nLentoDeb++;
        if (!primeiroLento) primeiroLento = linhas[i].nome;
      }
    }
  }

  if (modo == 2) {
    if (nConfDeb == 0) {
      copiarTxt(bf->corpo, sizeof bf->corpo, txtLoc(FT_SENSE_SAUDE_NAO_CONFIGURADO));
      copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_SAUDE_NAO_CONFIGURADO));
    } else if (semRede) {   /* sem internet, "nenhum lento" seria chute */
      copiarTxt(bf->corpo, sizeof bf->corpo, txtLoc(FT_SENSE_SAUDE_OFFLINE));
      copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_SAUDE_OFFLINE));
    } else if (nMedDeb == 0) {
      copiarTxt(bf->corpo, sizeof bf->corpo, txtLoc(FT_SENSE_SAUDE_SEM_MEDIDA));
      copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_SAUDE_SEM_MEDIDA));
    } else if (nLentoDeb == 0) {
      copiarTxt(bf->corpo, sizeof bf->corpo, txtLoc(FT_SENSE_SAUDE_NENHUM_LENTO));
      copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_SAUDE_NENHUM_LENTO));
    } else {
      snprintf(out->fala, sizeof out->fala, "%s: %s",
               primeiroLento ? primeiroLento : txtLoc(FT_SENSE_SAUDE_DEBRIDS),
               txtLoc(FT_SENSE_SAUDE_LENTO));
      copiarTxt(bf->corpo, sizeof bf->corpo, out->fala);
    }
  } else if (n == 0) {
    copiarTxt(bf->corpo, sizeof bf->corpo, txtLoc(FT_SENSE_SEM_RESULTADOS));
    copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_SEM_RESULTADOS));
  } else {
    copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_SAUDE_ADDONS));
  }

  for (int i = ini; i < fim; i++) {
    const SenseSaudeLinha *ln = &linhas[i];
    char val[160], msBuf[40] = "", qBuf[48] = "";
    if (ln->respostas > 0 && ln->estado != SENSE_SAUDE_OFFLINE)
      snprintf(msBuf, sizeof msBuf, txtLoc(FT_SENSE_SAUDE_MEDIANA_MS), ln->medianaMs);
    if (ln->origem == SENSE_SAUDE_ADDON && ln->quarentena && ln->estado != SENSE_SAUDE_OFFLINE) {
      int hrs = (int)((ln->restamS + 3599u) / 3600u);
      if (hrs < 1) hrs = 1;
      snprintf(qBuf, sizeof qBuf, txtLoc(FT_SENSE_SAUDE_QUARENTENA_RESTA), hrs);
    }
    if (msBuf[0] && qBuf[0]) {
      snprintf(val, sizeof val, "%s · %s · %s", txtLoc(estadoSaudeKey(ln->estado)), msBuf, qBuf);
    } else if (msBuf[0]) {
      snprintf(val, sizeof val, "%s · %s", txtLoc(estadoSaudeKey(ln->estado)), msBuf);
    } else if (qBuf[0]) {
      snprintf(val, sizeof val, "%s · %s", txtLoc(estadoSaudeKey(ln->estado)), qBuf);
    } else {
      snprintf(val, sizeof val, "%s", txtLoc(estadoSaudeKey(ln->estado)));
    }
    adicionarFato(bf, ln->nome, val);
  }

  for (int i = ini; i < fim && out->nBlocos < SENSE_BLOCOS_MAX; i++) {
    const SenseSaudeLinha *ln = &linhas[i];
    if (ln->origem != SENSE_SAUDE_ADDON || !ln->quarentena || ln->estado == SENSE_SAUDE_OFFLINE || !ln->chave[0]) continue;
    SenseBloco *ba = &out->blocos[out->nBlocos++];
    int hrs = (int)((ln->restamS + 3599u) / 3600u);
    if (hrs < 1) hrs = 1;
    memset(ba, 0, sizeof *ba);
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_RETOMAR_ADDON;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, ln->nome);
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, ln->nome);
    copiarTxt(ba->acaoChave, sizeof ba->acaoChave, ln->chave);
    snprintf(ba->acaoResumo, sizeof ba->acaoResumo, txtLoc(FT_SENSE_SAUDE_QUARENTENA_RESTA), hrs);
  }
}

static void preencherPaginaTv(const SenseTvMatriz *m, int aplicado, const char *statusMsg,
                              int pag, SenseResposta *out) {
  SenseBloco *bt;
  int total, totalPags, ini, fim, k = 0;
  if (!out) return;
  memset(out, 0, sizeof *out);
  copiarTxt(out->intencao, sizeof out->intencao, "avaliar_tv");
  out->usouServidor = 0;
  copiarTxt(out->fala, sizeof out->fala,
            (statusMsg && statusMsg[0]) ? statusMsg : txtLoc(FT_SENSE_TV_FORMATOS));

  out->nBlocos = 1;
  bt = &out->blocos[0];
  bt->tipo = SENSE_B_TV;
  copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc(FT_SENSE_TV_FORMATOS));
  if (statusMsg && statusMsg[0]) copiarTxt(bt->corpo, sizeof bt->corpo, statusMsg);
  else if (m && m->pacote.n > 0) copiarTxt(bt->corpo, sizeof bt->corpo, txtLoc(FT_SENSE_TV_PROPOSTA));
  else copiarTxt(bt->corpo, sizeof bt->corpo, txtLoc(FT_SENSE_TV_SEM_AJUSTES));
  bt->acaoTipo = SENSE_AC_AVALIAR_TV;
  bt->acaoExecutada = aplicado ? 1 : 0;

  total = m ? m->nLinhas : 0;
  if (total < 0) total = 0;
  if (total > SENSE_TV_LINHAS_MAX) total = SENSE_TV_LINHAS_MAX;
  totalPags = total > 0 ? (total + SENSE_TV_POR_PAGINA - 1) / SENSE_TV_POR_PAGINA : 1;
  if (pag < 0) pag = 0;
  if (pag >= totalPags) pag = totalPags - 1;
  ini = pag * SENSE_TV_POR_PAGINA;
  fim = ini + SENSE_TV_POR_PAGINA;
  if (fim > total) fim = total;

  for (int i = ini; i < fim && k < SENSE_FATOS_MAX; i++, k++) {
    const SenseTvLinha *ln = &m->linhas[i];
    copiarTxt(bt->fatos[k][0], sizeof bt->fatos[k][0], ln->nome);
    if (ln->valor[0])
      snprintf(bt->fatos[k][1], sizeof bt->fatos[k][1], "%s · %s", ln->resultado, ln->valor);
    else
      copiarTxt(bt->fatos[k][1], sizeof bt->fatos[k][1], ln->resultado);
  }
  bt->nFatos = k;
}

static void construirRespostaAvaliarTv(SenseResposta *out, SenseTvMatriz *matOut) {
  SenseTvMatriz m;
  memset(&m, 0, sizeof m);
  if (sensetv_avaliar) sensetv_avaliar(&m);
  if (matOut) *matOut = m;
  preencherPaginaTv(&m, 0, NULL, 0, out);
}

static int e5NormalizarId(const char *src, char *dst, size_t cap) {
  size_t i = 0;
  if (!src || !dst || cap < 2) return 0;
  while (*src && (unsigned char)*src <= ' ') src++;
  while (*src && *src != ':' && *src != '/' && (unsigned char)*src > ' ') {
    if (i + 1 >= cap) return 0;
    dst[i++] = *src++;
  }
  dst[i] = 0;
  if (i >= 2 && (dst[0] == 't' || dst[0] == 'T') &&
      (dst[1] == 't' || dst[1] == 'T')) {
    dst[0] = 't';
    dst[1] = 't';
  }
  return i > 0;
}

static int e5EhSerie(const char *tipo) {
  return tipo && !strcmp(tipo, "series");
}

static int e5ChaveIgual(const char *tipoA, const char *idA,
                        const char *tipoB, const char *idB) {
  char na[64], nb[64];
  if (!e5NormalizarId(idA, na, sizeof na) || !e5NormalizarId(idB, nb, sizeof nb))
    return 0;
  return e5EhSerie(tipoA) == e5EhSerie(tipoB) && !strcmp(na, nb);
}

static int e5ItemValido(const CatItem *ci) {
  FarolFicha f;
  if (!ci || !ci->imdb[0]) return 0;
  if (strcmp(ci->tipo, "movie") != 0 && strcmp(ci->tipo, "series") != 0)
    return 0;
  if (!itemSeguroParaPerfil(ci)) return 0;
  if (farolficha_ler_item) {
    if (!farolficha_ler_item(ci, &f)) return 0;
    return (f.nGenero > 0 || f.nTema > 0 || f.nPessoa > 0);
  }
  return ci->genero[0] != 0;
}

static int e5PermitidoPerfil(void) {
  int inf = (perfil_infantil_ativo && perfil_infantil_ativo()) ? 1 : 0;
  int seg = (seguro_perfil_ativo && seguro_perfil_ativo()) ? 1 : 0;
  int rec = farolsinal_recomendar ? farolsinal_recomendar() : 1;
  int trav = (perfil_ajustes_travados && perfis_ativo)
    ? perfil_ajustes_travados(perfis_ativo()) : 0;
  return !inf && !seg && !trav && rec;
}

static int e5ColetarPool(SenseTitulo *out, int max) {
  int tot = cat_n ? cat_n() : 0, n = 0;
  char gens[12][32];
  int nGen = 0;
  if (!cat_item || !out || max < 1 || tot < 1) return 0;
  if (max > SENSE_E5_POOL_MAX) max = SENSE_E5_POOL_MAX;

  for (int pass = 0; pass < 2 && n < max; pass++) {
    for (int i = 0; i < tot && n < max; i++) {
      const CatItem *ci = cat_item(i);
      char mot[120], gTok[32];
      int dup = 0;
      if (!e5ItemValido(ci)) continue;
      for (int k = 0; k < n; k++) {
        if (e5ChaveIgual(out[k].tipo, out[k].imdb, ci->tipo, ci->imdb)) {
          dup = 1;
          break;
        }
      }
      if (dup) continue;
      gTok[0] = 0;
      if (pass == 0 && nGen < 12 && ci->genero[0]) {
        const char *gStart = ci->genero;
        size_t gl = 0;
        int genVisto = 0;
        while (*gStart == ' ') gStart++;
        while (gStart[gl] && gStart[gl] != ',' && gStart[gl] != '|' &&
               gStart[gl] != '/' && gl + 1 < sizeof gTok) {
          gTok[gl] = (char)tolower((unsigned char)gStart[gl]);
          gl++;
        }
        gTok[gl] = 0;
        for (int g = 0; g < nGen; g++) {
          if (!strcmp(gens[g], gTok)) { genVisto = 1; break; }
        }
        if (genVisto) continue;
        if (gTok[0]) copiarTxt(gens[nGen++], sizeof gens[0], gTok);
      }
      if (ci->nota > 0 && ci->genero[0])
        snprintf(mot, sizeof mot, "%d%% · %.96s", ci->nota, ci->genero);
      else if (ci->genero[0])
        copiarTxt(mot, sizeof mot, ci->genero);
      else
        copiarTxt(mot, sizeof mot, ci->meta);
      preencherSenseTituloDeCat(i, ci, mot, &out[n++]);
    }
  }
  return n;
}

static void e5PreencherPagina(const SenseTitulo *pool, int poolN, int pag,
                              int selN, SenseResposta *out) {
  int ini, show;
  SenseBloco *bl;
  memset(out, 0, sizeof *out);
  copiarTxt(out->intencao, sizeof out->intencao, "escolha5");
  copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_ESCOLHA5_SUB));
  out->nBlocos = 1;
  bl = &out->blocos[0];
  bl->tipo = SENSE_B_ESCOLHA5;
  copiarTxt(bl->cabecalho, sizeof bl->cabecalho, txtLoc(FT_SENSE_ESCOLHA5_TITULO));
  copiarTxt(bl->corpo, sizeof bl->corpo, txtLoc(FT_SENSE_ESCOLHA5_SUB));
  ini = pag * SENSE_E5_POR_PAGINA;
  if (ini < 0) ini = 0;
  if (ini >= poolN) ini = 0;
  show = poolN - ini;
  if (show > SENSE_E5_POR_PAGINA) show = SENSE_E5_POR_PAGINA;
  for (int i = 0; i < show; i++) bl->titulos[i] = pool[ini + i];
  bl->nTitulos = show;
  bl->nFatos = 1;
  snprintf(bl->fatos[0][0], sizeof bl->fatos[0][0],
           txtLoc(FT_SENSE_ESCOLHA5_CONTAGEM), selN);
  copiarTxt(bl->fatos[0][1], sizeof bl->fatos[0][1], txtLoc(FT_SENSE_ESCOLHA5_CONCLUIR));
}

static void construirRespostaEscolha5(SenseResposta *out, SenseTitulo *poolOut,
                                      int *poolNOut) {
  SenseTitulo tmp[SENSE_E5_POOL_MAX];
  int n = 0;
  if (poolNOut) *poolNOut = 0;
  if (!out) return;
  memset(out, 0, sizeof *out);
  copiarTxt(out->intencao, sizeof out->intencao, "escolha5");
  if (!e5PermitidoPerfil()) {
    out->nBlocos = 1;
    out->blocos[0].tipo = SENSE_B_TEXTO;
    out->blocos[0].acaoBloqueada = 1;
    copiarTxt(out->blocos[0].cabecalho, sizeof out->blocos[0].cabecalho,
              txtLoc(FT_SENSE_ESCOLHA5_TITULO));
    copiarTxt(out->blocos[0].corpo, sizeof out->blocos[0].corpo,
              txtLoc(FT_SENSE_OV_BLOQUEADO));
    copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_OV_BLOQUEADO));
    return;
  }
  n = e5ColetarPool(tmp, SENSE_E5_POOL_MAX);
  if (n < SENSE_E5_ALVO) {
    out->nBlocos = 1;
    out->blocos[0].tipo = SENSE_B_TEXTO;
    copiarTxt(out->blocos[0].cabecalho, sizeof out->blocos[0].cabecalho,
              txtLoc(FT_SENSE_ESCOLHA5_TITULO));
    copiarTxt(out->blocos[0].corpo, sizeof out->blocos[0].corpo,
              txtLoc(FT_SENSE_ESCOLHA5_POUCOS));
    copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_ESCOLHA5_POUCOS));
    return;
  }
  if (poolOut) memcpy(poolOut, tmp, sizeof tmp[0] * (size_t)n);
  if (poolNOut) *poolNOut = n;
  e5PreencherPagina(tmp, n, 0, 0, out);
}

static void sofaColetarSlots(unsigned *maskInit, SenseResposta *out,
                             int *slotNOut,
                             void *slotsOut) {
  typedef struct { int indice; char nome[64]; int estado; int elegivel; } SSlot;
  SSlot *sl = (SSlot *)slotsOut;
  int np = perfis_n ? perfis_n() : 0;
  int n = 0, pNow = perfis_ativo ? perfis_ativo() : 1;
  unsigned curMask = 0;
  SenseSofa sAt;
  if (sensesofa_obter && sensesofa_obter(&sAt)) curMask = sAt.participantes;
  for (int i = 0; i < np && n < SENSE_SOFA_MAX; i++) {
    const ContaPerfil *cp = perfis_item ? perfis_item(i) : NULL;
    int el = 0, st = SOFA_PART_LIVRE;
    if (!cp || cp->indice < 1 || cp->indice > SENSE_SOFA_MAX) continue;
    if (perfil_infantil && perfil_infantil(cp->indice)) {
      st = SOFA_PART_INFANTIL;
    } else if (!perfis_sofa_elegivel || !perfis_sofa_elegivel(cp->indice)) {
      if ((perfis_trava_confirmada && !perfis_trava_confirmada(cp->indice)) ||
          (perfis_acao && perfis_acao(i) == PERFIL_ACAO_PIN))
        st = SOFA_PART_PROTEGIDO;
      else
        st = SOFA_PART_INDISPONIVEL;
    } else {
      el = 1;
      st = sensesofa_participante_estado ? sensesofa_participante_estado(cp->indice) : SOFA_PART_LIVRE;
    }
    sl[n].indice = cp->indice;
    copiarTxt(sl[n].nome, sizeof sl[n].nome, cp->nome);
    sl[n].estado = st;
    sl[n].elegivel = el;
    n++;
  }
  unsigned mask = 0;
  for (int i = 0; i < n; i++) {
    if (!sl[i].elegivel) continue;
    if (curMask ? (curMask & (1u << (sl[i].indice - 1))) : (sl[i].indice == pNow))
      mask |= (1u << (sl[i].indice - 1));
  }
  if (maskInit) *maskInit = mask;
  if (slotNOut) *slotNOut = n;

  if (out) {
    int cnt = 0;
    for (int i = 0; i < n; i++)
      if (sl[i].elegivel && (mask & (1u << (sl[i].indice - 1)))) cnt++;
    memset(out, 0, sizeof *out);
    copiarTxt(out->intencao, sizeof out->intencao, "sofa");
    copiarTxt(out->fala, sizeof out->fala,
              cnt >= 2 ? txtLoc(FT_SENSE_SOFA_COMBINAR) : txtLoc(FT_SENSE_SOFA_MINIMO));
    out->nBlocos = 1;
    SenseBloco *bl = &out->blocos[0];
    bl->tipo = SENSE_B_SOFA;
    copiarTxt(bl->cabecalho, sizeof bl->cabecalho, txtLoc(FT_SENSE_SOFA_QUEM));
    copiarTxt(bl->corpo, sizeof bl->corpo,
              cnt >= 2 ? txtLoc(FT_SENSE_SOFA_COMBINAR) : txtLoc(FT_SENSE_SOFA_MINIMO));
    bl->nTitulos = n;
    for (int i = 0; i < n && i < SENSE_TITULOS_MAX; i++) {
      snprintf(bl->titulos[i].imdb, sizeof bl->titulos[i].imdb, "%d", sl[i].indice);
      copiarTxt(bl->titulos[i].titulo, sizeof bl->titulos[i].titulo, sl[i].nome);
      copiarTxt(bl->titulos[i].motivo, sizeof bl->titulos[i].motivo,
                sl[i].estado == SOFA_PART_PROTEGIDO ? txtLoc(FT_SENSE_SOFA_PROTEGIDO)
                : sl[i].estado == SOFA_PART_SEM_GOSTO ? txtLoc(FT_SENSE_SOFA_SEM_GOSTO)
                : "");
      bl->titulos[i].catIndice = sl[i].elegivel;
    }
    adicionarFato(bl, txtLoc(FT_SENSE_SOFA_COMBINAR),
                  txtLoc(cnt >= 2 ? FT_SENSE_SOFA_COMBINAR : FT_SENSE_SOFA_MINIMO));
  }
}

static void montarRespostaSofaDeSlots(unsigned mask, SenseResposta *out) {
  int cnt = 0;
  for (int i = 0; i < sofaSlotN; i++)
    if (sofaSlots[i].elegivel && (mask & (1u << (sofaSlots[i].indice - 1)))) cnt++;
  memset(out, 0, sizeof *out);
  copiarTxt(out->intencao, sizeof out->intencao, "sofa");
  copiarTxt(out->fala, sizeof out->fala,
            cnt >= 2 ? txtLoc(FT_SENSE_SOFA_COMBINAR) : txtLoc(FT_SENSE_SOFA_MINIMO));
  out->nBlocos = 1;
  SenseBloco *bl = &out->blocos[0];
  bl->tipo = SENSE_B_SOFA;
  copiarTxt(bl->cabecalho, sizeof bl->cabecalho, txtLoc(FT_SENSE_SOFA_QUEM));
  copiarTxt(bl->corpo, sizeof bl->corpo,
            cnt >= 2 ? txtLoc(FT_SENSE_SOFA_COMBINAR) : txtLoc(FT_SENSE_SOFA_MINIMO));
  bl->nTitulos = sofaSlotN > SENSE_TITULOS_MAX ? SENSE_TITULOS_MAX : sofaSlotN;
  for (int i = 0; i < bl->nTitulos; i++) {
    snprintf(bl->titulos[i].imdb, sizeof bl->titulos[i].imdb, "%d", sofaSlots[i].indice);
    copiarTxt(bl->titulos[i].titulo, sizeof bl->titulos[i].titulo, sofaSlots[i].nome);
    bl->titulos[i].catIndice = sofaSlots[i].elegivel;
  }
  adicionarFato(bl, txtLoc(FT_SENSE_SOFA_COMBINAR),
                txtLoc(cnt >= 2 ? FT_SENSE_SOFA_COMBINAR : FT_SENSE_SOFA_MINIMO));
}

// O4-04/05/06 (W9f8qA, G6MdXo, s9twd): a sessao do sofa na propria cena. Os
// participantes vao em fatos "part:<n>" (o perfil desta TV primeiro) e as acoes
// em "pill:<tipo>"; `sofaDesde` e a hora em que o grupo se juntou nesta TV.
static time_t sofaDesde;
static int    sofaDesdePerfil;
static int sofaNomes(unsigned mask, int comEu, char nomes[][64], int max) {
  int np = perfis_n ? perfis_n() : 0, eu = perfis_ativo ? perfis_ativo() : 1, n = 0;
  if (comEu && max > 0 && eu >= 1 && (mask & (1u << (eu - 1)))) copiarTxt(nomes[n++], 64, txtLoc("Você"));
  for (int i = 0; i < np && n < max; i++) {
    const ContaPerfil *cp = perfis_item ? perfis_item(i) : NULL;
    if (!cp || cp->indice < 1 || cp->indice > SENSE_SOFA_MAX || cp->indice == eu) continue;
    if (mask & (1u << (cp->indice - 1))) copiarTxt(nomes[n++], 64, cp->nome);
  }
  return n;
}
// "Você, Ana e Bruno".
static void sofaJuntarNomes(char nomes[][64], int n, char *dst, size_t cap) {
  char ini[256] = "";
  if (cap) dst[0] = 0;
  if (n <= 0) return;
  if (n == 1) { copiarTxt(dst, cap, nomes[0]); return; }
  for (int i = 0; i < n - 1; i++) {
    size_t u = strlen(ini);
    snprintf(ini + u, sizeof ini - u, "%s%s", i ? ", " : "", nomes[i]);
  }
  snprintf(dst, cap, txtLoc("%s e %s"), ini, nomes[n - 1]);
}
// Monta a sessao com ate quatro sugestoes. Sem titulo no catalogo devolve 0.
static int sofaMontarSessao(unsigned mask, int retomada, SenseResposta *out) {
  char nomes[SENSE_SOFA_MAX][64], quem[320];
  int n = sofaNomes(mask, 1, nomes, SENSE_SOFA_MAX), nr;
  SenseTitulo recs[SENSE_TITULOS_MAX];
  SenseBloco *ba = &out->blocos[0], *bt = &out->blocos[1];
  if (n < 2) return 0;
  memset(recs, 0, sizeof recs);
  nr = buscarNoCatalogo("", 4, 0, 0, 0, recs);
  if (nr <= 0) return 0;
  if (nr > 4) nr = 4;
  memset(out, 0, sizeof *out);
  copiarTxt(out->intencao, sizeof out->intencao, "sofa");
  sofaJuntarNomes(nomes, n, quem, sizeof quem);
  if (retomada) snprintf(out->fala, sizeof out->fala, txtLoc("%s estão juntos de novo"), quem);
  else if (nr == 1) copiarTxt(out->fala, sizeof out->fala, txtLoc("1 sugestão para vocês"));
  else snprintf(out->fala, sizeof out->fala, txtLoc("%d sugestões para vocês"), nr);
  out->nBlocos = 2;
  ba->tipo = SENSE_B_ACAO;
  ba->acaoTipo = SENSE_AC_SOFA;
  ba->acaoExecutada = 1;
  ba->acaoDesfeita = retomada;
  copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc(FT_SENSE_SOFA_QUEM));
  if (sofaDesde && sofaDesdePerfil == (perfis_ativo ? perfis_ativo() : 0)) {
    struct tm tmv; char hm[8] = "", res[420];
#if defined(_WIN32)
    if (localtime_s(&tmv, &sofaDesde) == 0) strftime(hm, sizeof hm, "%H:%M", &tmv);
#else
    if (localtime_r(&sofaDesde, &tmv)) strftime(hm, sizeof hm, "%H:%M", &tmv);
#endif
    snprintf(res, sizeof res, txtLoc("%s · juntos desde %s"), quem, hm);
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, res);   /* corta em caractere inteiro */
  } else copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, quem);
  for (int i = 0; i < n && i < 6; i++) {
    char k[16];
    snprintf(k, sizeof k, "part:%d", i);
    adicionarFato(ba, k, nomes[i]);
  }
  adicionarFato(ba, "pill:trocar", txtLoc("Trocar perfis"));
  adicionarFato(ba, "pill:encerrar", txtLoc("Encerrar sessão"));
  bt->tipo = SENSE_B_TITULOS;
  copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc(FT_SENSE_PARA_AGORA));
  bt->nTitulos = nr;
  for (int i = 0; i < nr; i++) bt->titulos[i] = recs[i];
  return 1;
}

static void preencherRespostaFamilia(int ligou, SenseResposta *out) {
  SenseBloco *ba;
  SenseTitulo recs[SENSE_TITULOS_MAX];
  int nr;
  memset(out, 0, sizeof *out);
  copiarTxt(out->intencao, sizeof out->intencao, "familia");
  copiarTxt(out->fala, sizeof out->fala,
            txtLoc(ligou ? FT_SENSE_FAMILIA_ATIVA : FT_SENSE_FAMILIA_ENCERRADA));
  out->nBlocos = 1;
  ba = &out->blocos[0];
  ba->tipo = SENSE_B_ACAO;
  ba->acaoTipo = SENSE_AC_FAMILIA;
  ba->acaoExecutada = 1;
  copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc(FT_SENSE_FAMILIA_NOITE));
  copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo,
            txtLoc(ligou ? FT_SENSE_FAMILIA_ATIVA : FT_SENSE_FAMILIA_ENCERRADA));
  out->temUndo = 1;
  out->undoDisponivel = 1;
  out->undoDesfeito = 0;
  copiarTxt(out->undoResumo, sizeof out->undoResumo, ba->acaoResumo);
  nr = buscarNoCatalogo("", SENSE_TITULOS_MAX, 0, 0, 0, recs);
  if (nr > 0) {
    SenseBloco *bt = &out->blocos[out->nBlocos++];
    bt->tipo = SENSE_B_TITULOS;
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc(FT_SENSE_PARA_AGORA));
    bt->nTitulos = nr;
    for (int i = 0; i < nr; i++) bt->titulos[i] = recs[i];
  }
}

static int blocoTravadoParaMutacao(SenseAcaoTipo t);

static int normTemRegraPermanente(const char *norm, int *clearModoOut) {
  static const char *const FRASES_CLEAR[] = {
    "apagar todas as regras", "apaga todas as regras",
    "limpar todas as regras", "limpa todas as regras",
    "remover todas as regras", "clear all rules",
    "apagar regra", "apaga regra", "limpar regra", "limpa regra",
    "remover regra", "remove regra", "clear rule"
  };
  static const char *const FRASES_REGRA[] = {
    "nunca recomende", "nao recomende", "nao me recomende",
    "nao mostre", "nao quero mais", "never recommend",
    "dont recommend", "don't recommend", "no more",
    "regra permanente", "sem terror", "no horror",
    "sem anime", "no anime", "sem series longas", "no long series",
    "filmes ate 1h45", "filmes ate 105", "movies up to 105",
    "prefiro dublado", "sempre dublado", "prefer dubbed",
    "excluir genero", "exclude genre"
  };
  if (clearModoOut) *clearModoOut = 0;
  for (size_t i = 0; i < sizeof FRASES_CLEAR / sizeof *FRASES_CLEAR; i++) {
    if (temSubstr(norm, FRASES_CLEAR[i])) {
      if (clearModoOut) *clearModoOut = (i < 6) ? 1 : -1;
      return 1;
    }
  }
  /* «Algo curto, sem terror» (IDRAT/U6h8j) e um pedido de titulos com um
     filtro so desta busca, nao uma regra permanente: o filtro curto sozinho
     ("sem terror") continua regra; com pedido de titulo, vira busca. */
  static const char *const PISTA_BUSCA[] = {
    "algo", "curto", "curta", "filme", "serie", "titulo", "quero", "me da", "me de",
    "something", "short", "movie", "show", "title", "watch", "assistir", "ver "
  };
  int pistaBusca = 0;
  for (size_t i = 0; i < sizeof PISTA_BUSCA / sizeof *PISTA_BUSCA && !pistaBusca; i++)
    pistaBusca = temSubstr(norm, PISTA_BUSCA[i]);
  for (size_t i = 0; i < sizeof FRASES_REGRA / sizeof *FRASES_REGRA; i++) {
    if (temSubstr(norm, FRASES_REGRA[i])) {
      int filtroSimples = !strncmp(FRASES_REGRA[i], "sem ", 4) || !strncmp(FRASES_REGRA[i], "no ", 3);
      if (filtroSimples && pistaBusca) continue;
      return 1;
    }
  }
  if (!strncmp(norm, "regra ", 6) || !strncmp(norm, "regra:", 6) ||
      !strncmp(norm, "rule ", 5) || !strncmp(norm, "rule:", 5) ||
      !strncmp(norm, "prefiro ", 8) || !strncmp(norm, "i prefer ", 9) ||
      !strncmp(norm, "sempre ", 7) || !strncmp(norm, "always ", 7) ||
      !strncmp(norm, "nunca ", 6) || !strncmp(norm, "never ", 6) ||
      !strncmp(norm, "excluir ", 8) || !strncmp(norm, "exclude ", 8)) {
    return 1;
  }
  return 0;
}

static int aplicarOuVisualizarRegra(const SensePedidoLocal *ped, int executar,
                                    SenseResposta *out, SenseRegras *prevOut,
                                    uint64_t *revDepoisOut) {
  SenseBloco *ba;
  SenseRegras prev, nova;
  SenseRegraLivre comp;
  char sug[192] = "";
  int parcial = 0, clearModo = 0;
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  uint64_t pSess = perfis_sessao_geracao ? perfis_sessao_geracao() : gNow;

  if (!ped || !out) return 0;
  memset(out, 0, sizeof *out);
  copiarTxt(out->intencao, sizeof out->intencao, "regras");
  out->nBlocos = 1;
  ba = &out->blocos[0];
  ba->tipo = SENSE_B_ACAO;
  ba->acaoTipo = SENSE_AC_REGRAS;
  copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc(FT_SENSE_REGRAS_TITULO));

  if (blocoTravadoParaMutacao(SENSE_AC_REGRAS)) {
    ba->acaoBloqueada = 1;
    ba->acaoExecutada = 0;
    copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_OV_BLOQUEADO));
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, txtLoc(FT_SENSE_OV_BLOQUEADO));
    return 0;
  }

  clearModo = ped->arg;
  memset(&comp, 0, sizeof comp);
  if (clearModo == 0) {
    if (!senseregras_compilar_ex ||
        !senseregras_compilar_ex(ped->frase, &comp, &parcial)) {
      ba->tipo = SENSE_B_TEXTO;
      copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_REGRA_NAO_ENTENDIDA));
      if (parcial && comp.ativa && senseregras_reconstruir &&
          senseregras_reconstruir(&comp, sug, sizeof sug)) {
        copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, sug);
        copiarTxt(ba->corpo, sizeof ba->corpo, sug);
      } else {
        copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, txtLoc(FT_SENSE_REGRA_NAO_ENTENDIDA));
        copiarTxt(ba->corpo, sizeof ba->corpo, txtLoc(FT_SENSE_REGRA_NAO_ENTENDIDA));
      }
      return 0;
    }
  }

  memset(&prev, 0, sizeof prev);
  if (senseregras_ler && pNow > 0) senseregras_ler(pNow, &prev);
  nova = prev;
  if (clearModo > 0) {
    memset(&nova, 0, sizeof nova);
  } else if (clearModo < 0) {
    memset(&nova.livre, 0, sizeof nova.livre);
  } else {
    nova.livre = comp;
  }

  if (nova.livre.ativa && senseregras_reconstruir &&
      senseregras_reconstruir(&nova.livre, sug, sizeof sug)) {
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, sug);
  } else {
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, txtLoc(FT_SENSE_REGRA_APLICADA));
  }
  copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_REGRA_APLICADA));

  if (!executar) return 1;

  if (!senseregras_gravar || !senseregras_gravar(pNow, pSess, &nova)) {
    ba->tipo = SENSE_B_TEXTO;
    ba->acaoExecutada = 0;
    copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_REGRA_NAO_ENTENDIDA));
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, txtLoc(FT_SENSE_REGRA_NAO_ENTENDIDA));
    copiarTxt(ba->corpo, sizeof ba->corpo, txtLoc(FT_SENSE_REGRA_NAO_ENTENDIDA));
    out->temUndo = 0;
    out->undoDisponivel = 0;
    return 0;
  }

  if (farol_gosto_atualizado) farol_gosto_atualizado();
  if (prevOut) *prevOut = prev;
  if (revDepoisOut) *revDepoisOut = senseregras_revisao ? senseregras_revisao() : 0;
  ba->acaoExecutada = 1;
  out->temUndo = 1;
  out->undoDisponivel = 1;
  out->undoDesfeito = 0;
  copiarTxt(out->undoResumo, sizeof out->undoResumo, ba->acaoResumo);
  return 1;
}

static int classificarPedidoLocal(const char *limpa, const char *norm, SensePedidoLocal *out) {
  int clearModo = 0;
  if (!norm || !norm[0] || !out) return 0;
  memset(out, 0, sizeof *out);
  if (temSubstr(norm, "noite em familia") || temSubstr(norm, "modo familia") ||
      temSubstr(norm, "family night") ||
      ((temSubstr(norm, "encerrar") || temSubstr(norm, "desligar") ||
        temSubstr(norm, "desativar") || temSubstr(norm, "sair")) &&
       temSubstr(norm, "familia"))) {
    out->tipo = SENSE_PED_FAMILIA;
    out->arg = (temSubstr(norm, "encerrar") || temSubstr(norm, "desligar") ||
                temSubstr(norm, "desativar") || temSubstr(norm, "sair")) ? -1 : 1;
    return 1;
  }
  if (temSubstr(norm, "quem esta no sofa") || temSubstr(norm, "no sofa") ||
      temSubstr(norm, "combinar perfis") || temSubstr(norm, "modo sofa") ||
      temSubstr(norm, "encerrar sofa") || temSubstr(norm, "who is on the couch") ||
      temSubstr(norm, "blend tastes")) {
    out->tipo = SENSE_PED_SOFA;
    out->arg = (temSubstr(norm, "encerrar") || temSubstr(norm, "desligar") ||
                temSubstr(norm, "sair") || temSubstr(norm, "end couch")) ? -1 : 0;
    return 1;
  }
  if ((temSubstr(norm, "debrid") &&
       (temSubstr(norm, "lento") || temSubstr(norm, "saude") ||
        temSubstr(norm, "como estao") || temSubstr(norm, "status") ||
        temSubstr(norm, "health") || temSubstr(norm, "slow"))) ||
      temSubstr(norm, "qual debrid esta lento")) {
    out->tipo = SENSE_PED_SAUDE_DEBRID;
    return 1;
  }
  /* D8-09 (yBL1F): "how's my TV doing?" / "como esta minha TV?" e a Saude no painel */
  if (temSubstr(norm, "como esta minha tv") || temSubstr(norm, "como esta a tv") ||
      temSubstr(norm, "saude da tv") || temSubstr(norm, "saude desta tv") ||
      temSubstr(norm, "how's my tv") || temSubstr(norm, "hows my tv") ||
      temSubstr(norm, "how is my tv") || temSubstr(norm, "tv health")) {
    out->tipo = SENSE_PED_SAUDE;
    return 1;
  }
  if ((temSubstr(norm, "saude") && (temSubstr(norm, "addon") || temSubstr(norm, "add-on"))) ||
      ((temSubstr(norm, "como estao") || temSubstr(norm, "status") || temSubstr(norm, "health")) &&
       (temSubstr(norm, "addon") || temSubstr(norm, "add-on")))) {
    out->tipo = SENSE_PED_SAUDE;
    return 1;
  }
  if (temSubstr(norm, "avaliar minha tv") || temSubstr(norm, "avaliar tv") ||
      temSubstr(norm, "testar formatos") || temSubstr(norm, "assess my tv") ||
      temSubstr(norm, "format check")) {
    out->tipo = SENSE_PED_AVALIAR_TV;
    return 1;
  }
  if (temSubstr(norm, "calibrar gosto") || temSubstr(norm, "calibrar perfil") ||
      temSubstr(norm, "calibra meu gosto") || temSubstr(norm, "escolha 5") ||
      temSubstr(norm, "escolher 5") || temSubstr(norm, "calibrate taste") ||
      temSubstr(norm, "pick 5") || temSubstr(norm, "5 titulos")) {
    out->tipo = SENSE_PED_ESCOLHA5;
    return 1;
  }
  if (normTemRegraPermanente(norm, &clearModo)) {
    out->tipo = SENSE_PED_REGRAS;
    out->arg = clearModo;
    if (limpa && limpa[0]) copiarTxt(out->frase, sizeof out->frase, limpa);
    return 1;
  }
  if (temSubstr(norm, "mix de comedia") || temSubstr(norm, "mix comedia") ||
      temSubstr(norm, "comedy mix")) {
    out->tipo = SENSE_PED_MIX;
    out->arg = SENSE_MIX_COMEDIA;
    return 1;
  }
  if (temSubstr(norm, "mix anos 90") || temSubstr(norm, "mix dos anos 90") ||
      temSubstr(norm, "90s mix") ||
      (temSubstr(norm, "anos 90") &&
       (temSubstr(norm, "mix") || !strcmp(norm, "anos 90")))) {
    out->tipo = SENSE_PED_MIX;
    out->arg = SENSE_MIX_ANOS_90;
    return 1;
  }
  if (temSubstr(norm, "series aleatorias") || temSubstr(norm, "serie aleatoria") ||
      temSubstr(norm, "episodio aleatorio") || temSubstr(norm, "random series")) {
    out->tipo = SENSE_PED_MIX;
    out->arg = SENSE_MIX_SERIES;
    return 1;
  }
  if (!strcmp(norm, "mixes") || !strcmp(norm, "mix") ||
      temSubstr(norm, "abrir mixes")) {
    out->tipo = SENSE_PED_MIX;
    out->arg = SENSE_MIX_COMEDIA;
    return 1;
  }
  return 0;
}

static void preencherPaginaMix(const SenseMixResultado *mr, int fixado,
                               const char *statusMsg, int pag,
                               int reshuffled, SenseResposta *out) {
  const char *titMix;
  SenseBloco *bm;
  int ini, fim, i;

  if (!mr || !out) return;
  memset(out, 0, sizeof *out);
  titMix = sensemix_titulo_pt ? txtLoc(sensemix_titulo_pt(mr->tipo))
                              : txtLoc(FT_SENSE_MIX_TITULO);
  copiarTxt(out->intencao, sizeof out->intencao, "mix");
  if (statusMsg && statusMsg[0])
    copiarTxt(out->fala, sizeof out->fala, statusMsg);
  else if (mr->n <= 0)
    copiarTxt(out->fala, sizeof out->fala, txtLoc(FT_SENSE_MIX_SEM_CANDIDATOS));
  else
    copiarTxt(out->fala, sizeof out->fala, titMix);

  out->nBlocos = 1;
  bm = &out->blocos[0];
  bm->tipo = SENSE_B_MIX;
  bm->acaoTipo = SENSE_AC_MIX;
  bm->acaoExecutada = fixado ? 1 : 0;
  {
    char cntBuf[48];
    snprintf(cntBuf, sizeof cntBuf, txtLoc("%d títulos"), mr->n);
    // Z01Irc: depois do Sortear outro a manchete distingue a NOVA selecao
    // da mistura original — sem o selo, O6-01 e O6-02 ficam indistinguiveis.
    if (reshuffled)
      snprintf(bm->cabecalho, sizeof bm->cabecalho, "%s%s · %s",
               titMix, txtLoc(" · sorteado de novo"), cntBuf);
    else
      snprintf(bm->cabecalho, sizeof bm->cabecalho, "%s · %s", titMix, cntBuf);
  }
  if (statusMsg && statusMsg[0])
    copiarTxt(bm->corpo, sizeof bm->corpo, statusMsg);
  else if (mr->n <= 0)
    copiarTxt(bm->corpo, sizeof bm->corpo, txtLoc(FT_SENSE_MIX_SEM_CANDIDATOS));

  ini = pag * SENSE_MIX_POR_PAGINA;
  if (ini < 0) ini = 0;
  fim = ini + SENSE_MIX_POR_PAGINA;
  if (fim > mr->n) fim = mr->n;

  for (i = ini; i < fim && bm->nTitulos < SENSE_TITULOS_MAX; i++) {
    const SenseMixItem *src = &mr->itens[i];
    SenseTitulo *dst = &bm->titulos[bm->nTitulos++];
    memset(dst, 0, sizeof *dst);
    copiarTxt(dst->imdb, sizeof dst->imdb, src->imdb);
    copiarTxt(dst->tipo, sizeof dst->tipo, src->tipo);
    copiarTxt(dst->titulo, sizeof dst->titulo, src->titulo);
    copiarTxt(dst->poster, sizeof dst->poster, src->poster);
    copiarTxt(dst->backdrop, sizeof dst->backdrop, src->backdrop);
    dst->catIndice = src->catIdx;
    if (src->temEp && src->episodio > 0) {
      char mBuf[240];
      const char *epTit = src->epNome[0] ? src->epNome : src->titulo;
      dst->temporada = src->temporada;
      dst->episodio = src->episodio;
      copiarTxt(dst->epVid, sizeof dst->epVid, src->epVid);
      copiarTxt(dst->epNome, sizeof dst->epNome, src->epNome);
      snprintf(mBuf, sizeof mBuf, txtLoc(FT_SENSE_MIX_EPISODIO),
               src->temporada, src->episodio, epTit);
      copiarTxt(dst->motivo, sizeof dst->motivo, mBuf);
    } else if (src->meta[0]) {
      copiarTxt(dst->motivo, sizeof dst->motivo, src->meta);
    }
  }
  if (fixado) {
    out->temUndo = 1;
    out->undoDisponivel = 1;
    copiarTxt(out->undoResumo, sizeof out->undoResumo, txtLoc(FT_SENSE_MIX_FIXADO));
  }
}

static void executarSorteioMix(SenseMixTipo tipo, unsigned seed,
                               SenseMixResultado *out) {
  SensePoliticaSnap snap;
  memset(out, 0, sizeof *out);
  out->tipo = tipo;
  out->semente = seed;
  memset(&snap, 0, sizeof snap);
  if (sensepolitica_atual) sensepolitica_atual(&snap);
  if (sensemix_sortear) sensemix_sortear(tipo, seed, &snap.pol, out);
}

// -------------------------------------------------- motor local deterministico
// ----------------------------------------------------- escolha guiada (O7) --
extern __attribute__((weak)) int farolescolhaui_candidatos(FarolEscCand *out, int *catIdx, int max, FarolEscCtx *ctx);
static FarolEsc     gEsc;
static FarolEscCand gCand[FESC_CAND_MAX];
static int          gIdx[FESC_CAND_MAX], gN, gAtivo, gPerfil;
int senseacao_guiada_pode_voltar(void) {
  return gAtivo && gPerfil == (perfis_ativo ? perfis_ativo() : 0) && gEsc.nPilha > 0;
}
static void guiadaPublicar(SenseResposta *out) {
  copiarTxt(out->intencao, sizeof out->intencao, "escolha_guiada");
  if (!farolescolha_terminou(&gEsc)) {
    int perg = farolescolha_pergunta(&gEsc), no = farolescolha_n_opcoes(&gEsc);
    SenseBloco *bp = &out->blocos[out->nBlocos++];
    bp->tipo = SENSE_B_PERGUNTA;
    copiarTxt(bp->cabecalho, sizeof bp->cabecalho, txtLoc(farolescolha_pergunta_rotulo(perg)));
    copiarTxt(out->fala, sizeof out->fala, bp->cabecalho);
    snprintf(bp->acaoValor, sizeof bp->acaoValor, "%d,%d", farolescolha_passo(&gEsc), farolescolha_de(&gEsc));
    /* O7-08 (Ywqy5): Novidade tem layout proprio (duas colunas + Tanto faz largo) */
    copiarTxt(bp->acaoAlvo, sizeof bp->acaoAlvo, perg == FESC_TEMPO ? "escolha guiada|tempo"
              : perg == FESC_NOVIDADE ? "escolha guiada|novidade" : "escolha guiada|");
    if (perg == FESC_NOVIDADE)
      copiarTxt(bp->corpo, sizeof bp->corpo, txtLoc("Os títulos que você já começou também entram em “Já conheço”."));
    for (int i = 0; i < no && i < 4; i++) {
      int o = farolescolha_opcao(&gEsc, i), c = farolescolha_conta(&gEsc, perg, o);
      char apoio[48];
      if (o == farolescolha_tanto(perg))
        copiarTxt(apoio, sizeof apoio, txtLoc(perg == FESC_NOVIDADE ? "Pode misturar os dois" : "Você decide"));
      else snprintf(apoio, sizeof apoio, txtLoc(c == 1 ? "%d título" : "%d títulos"), c);
      adicionarFato(bp, txtLoc(farolescolha_opcao_rotulo(perg, o)), apoio);
    }
    /* JJRj8: a pergunta pulada vira a nota sob Pular */
    if (gEsc.nPilha > 0) {
      int q = gEsc.pilha[gEsc.nPilha - 1];
      if (gEsc.orig[q] == FESC_ORIG_NADA) {
        char nota[200];
        snprintf(nota, sizeof nota, txtLoc("Você pulou “%s”."), txtLoc(farolescolha_pergunta_rotulo(q)));
        copiarTxt(bp->corpo, sizeof bp->corpo, nota);
      }
    }
    return;
  }
  { FarolEscResultado r;
    SenseBloco *bt = &out->blocos[out->nBlocos++];
    char cab[160];
    farolescolha_resultado(&gEsc, &r);
    bt->tipo = SENSE_B_TITULOS;
    for (int k = 0; k < r.n && bt->nTitulos < SENSE_TITULOS_MAX; k++) {
      int ci = (r.id[k] >= 0 && r.id[k] < gN) ? gIdx[r.id[k]] : -1;
      const CatItem *it = (ci >= 0 && cat_item) ? cat_item(ci) : NULL;
      if (it) preencherSenseTituloDeCat(ci, it, it->meta, &bt->titulos[bt->nTitulos++]);
    }
    if (bt->nTitulos > 0) {
      /* F-27 (lsUsf): "Para os seus 90 minutos" e, abaixo, as respostas
         dadas pela pessoa ("Comédia · Filmes"), sem o "Tanto faz" */
      if (r.tempoMin > 0 && r.tempoMin < 999) snprintf(cab, sizeof cab, txtLoc("Para os seus %d minutos"), r.tempoMin);
      else copiarTxt(cab, sizeof cab, txtLoc(bt->nTitulos == 1 ? "Achei este para você" : "Achei estes para você"));
      { char resumo[200] = "";
        for (int q = 0; q < FESC_N; q++) {
          if (q == FESC_TEMPO || gEsc.orig[q] != FESC_ORIG_PESSOA || gEsc.resp[q] < 0) continue;
          if (gEsc.resp[q] == farolescolha_tanto(q)) continue;
          { const char *rot = txtLoc(farolescolha_opcao_rotulo(q, gEsc.resp[q]));
            size_t u = strlen(resumo);
            snprintf(resumo + u, sizeof resumo - u, "%s%s", u ? " \xc2\xb7 " : "", rot); }
        }
        copiarTxt(bt->corpo, sizeof bt->corpo, resumo); }
      adicionarSugestao(out, "Me ajuda a escolher de novo");
    } else {
      /* O7-03 (SfyXN): nada exato -> titulos gerais do catalogo, ditos como tal */
      bt->nTitulos = buscarNoCatalogo("", 4, 0, 0, 0, bt->titulos);
      if (bt->nTitulos > 0) {
        copiarTxt(cab, sizeof cab, txtLoc("Nada exato — aqui vão boas opções gerais do seu catálogo"));
        adicionarSugestao(out, "Refazer as perguntas");
      } else {   /* F-28 (Fc5Pp): nem as gerais cabem */
        if (r.tempoMin > 0 && r.tempoMin < 999) snprintf(cab, sizeof cab, txtLoc("Para os seus %d minutos"), r.tempoMin);
        else copiarTxt(cab, sizeof cab, txtLoc("Nada para agora"));
        copiarTxt(bt->corpo, sizeof bt->corpo, txtLoc("Nada no seu catálogo cabe. Tente mais tempo ou outro clima."));
        adicionarSugestao(out, "Me ajuda a escolher de novo");
      }
    }
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, cab);
    copiarTxt(out->fala, sizeof out->fala, cab);
    gAtivo = 0;
  }
}
static void guiadaPasso(const char *frase, SenseResposta *out) {
  if (!farolescolha_iniciar) {
    copiarTxt(out->fala, sizeof out->fala, txtLoc("Escolha guiada indisponível nesta versão."));
    return;
  }
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  int cmd = !strncmp(frase, "escolha guiada|", 15);
  if (!cmd || !gAtivo || gPerfil != pNow) {
    FarolEscCtx ctx;
    memset(&ctx, 0, sizeof ctx);
    ctx.hora = -1;
    gN = farolescolhaui_candidatos ? farolescolhaui_candidatos(gCand, gIdx, FESC_CAND_MAX, &ctx) : 0;
    farolescolha_iniciar(&gEsc, gCand, gN, &ctx);
    gAtivo = 1; gPerfil = pNow;
  }
  if (cmd) {
    const char *c = frase + 15;
    if (!strncmp(c, "r=", 2)) farolescolha_responder(&gEsc, atoi(c + 2));
    else if (!strncmp(c, "m=", 2)) farolescolha_responder_minutos(&gEsc, atoi(c + 2));
    else if (!strcmp(c, "pular")) farolescolha_pular(&gEsc);
    else if (!strcmp(c, "voltar")) farolescolha_voltar(&gEsc);
  }
  guiadaPublicar(out);
}

// ------------------------------------------- comandos sobre UMA obra (O3) --
static int idiomaEn(void) {
  const char *i = ajustes_tmdb_idioma ? ajustes_tmdb_idioma() : NULL;
  return i && !strncmp(i, "en", 2);
}
static time_t agoraParede(void) { return testeRelogioFn ? (time_t)testeRelogioFn() : time(NULL); }
static int horaLocal(time_t t, struct tm *tmv) {
#if defined(_WIN32)
  return localtime_s(tmv, &t) == 0;
#else
  return localtime_r(&t, tmv) != NULL;
#endif
}
// "23h30", "22h"; em ingles "23:30".
static void horaTexto(int h, int m, char *dst, size_t cap) {
  if (idiomaEn()) snprintf(dst, cap, "%02d:%02d", h, m);
  else if (m) snprintf(dst, cap, "%dh%02d", h, m);
  else snprintf(dst, cap, "%dh", h);
}
// Fato com chave ou valor vazio (adicionarFato os recusa).
static void fatoCru(SenseBloco *b, const char *k, const char *v) {
  if (b->nFatos >= SENSE_FATOS_MAX) return;
  copiarTxt(b->fatos[b->nFatos][0], sizeof b->fatos[0][0], k);
  copiarTxt(b->fatos[b->nFatos][1], sizeof b->fatos[0][1], v);
  b->nFatos++;
}
// O resto da frase depois de um dos comandos, sem pontuacao; NULL sem comando.
static const char *restoDoComando(const char *canon, const char *const *cmd, int n) {
  for (int i = 0; i < n; i++) {
    size_t k = strlen(cmd[i]);
    if (!strncmp(canon, cmd[i], k) && canon[k]) return canon + k;
  }
  return NULL;
}
// A obra cujo titulo e EXATAMENTE `nome` (sem acento, caixa, pontuacao nem
// artigo inicial). Homonimos: a que esta em andamento, a mais recente primeiro.
static int obraPeloNome(const char *nome) {
  int melhor = -1, mAnd = 0, n = cat_n ? cat_n() : 0;
  long long mMs = 0;
  if (!nome || !nome[0] || !cat_item) return -1;
  for (int i = 0; i < n; i++) {
    const CatItem *ci = cat_item(i);
    char nt[180], c[180];
    int and;
    if (!itemSeguroParaPerfil(ci)) continue;
    dobrarAscii(ci->titulo, nt, sizeof nt);
    canonFraseBusca(nt, c, sizeof c);
    if (!c[0] || (strcmp(c, nome) && strcmp(semArtigoInicial(c), semArtigoInicial(nome)))) continue;
    and = ci->progresso > 0 && ci->progresso < 100;
    if (melhor < 0 || and > mAnd || (and == mAnd && ci->retomadoMs > mMs)) { melhor = i; mAnd = and; mMs = ci->retomadoMs; }
  }
  return melhor;
}
// O atalho "Abrir <titulo>" no idioma da tela; o titulo longo sai cortado.
static void atalhoAbrir(const char *titulo, char *dst, size_t cap) {
  char t[64];
  copiarTxt(t, sizeof t, titulo);
  snprintf(dst, cap, txtLoc("Abrir %s"), t);
}
// A obra do atalho que voltou como pergunta. A posicao do verbo muda por idioma
// ("Ouvrir Dune", "Dune öffnen"), entao a frase inteira e comparada com a que o
// titulo formaria: identica ou, com letras que o ASCII cobre, sem acento e caixa.
static int obraDoAtalho(const char *limpa) {
  char fc[SENSE_FRASE_MAX], norm[SENSE_FRASE_MAX];
  int n = cat_n ? cat_n() : 0;
  if (!cat_item) return -1;
  dobrarAscii(limpa, norm, sizeof norm);
  canonFraseBusca(norm, fc, sizeof fc);
  for (int i = 0; i < n; i++) {
    const CatItem *ci = cat_item(i);
    char bruto[80], sg[80], nt[180], c[180], ct[180];
    int igual;
    if (!itemSeguroParaPerfil(ci) || !ci->titulo[0]) continue;
    atalhoAbrir(ci->titulo, bruto, sizeof bruto);
    limparTextoSimples(bruto, sg, sizeof sg);
    dobrarAscii(ci->titulo, nt, sizeof nt);
    canonFraseBusca(nt, ct, sizeof ct);
    igual = !strcmp(sg, limpa);
    if (!igual && ct[0] && strstr(fc, ct)) {
      dobrarAscii(sg, nt, sizeof nt);
      canonFraseBusca(nt, c, sizeof c);
      igual = strcmp(c, ct) && !strcmp(c, fc);   /* o verbo que o ASCII apaga nao conta */
    }
    if (igual) {   /* homonimos: a mesma escolha do titulo digitado */
      int k = ct[0] ? obraPeloNome(ct) : -1;
      return k >= 0 ? k : i;
    }
  }
  return -1;
}
static void textoDuracao(int min, char *dst, size_t cap) {
  if (min >= 60) snprintf(dst, cap, txtLoc("%d h %02d min"), min / 60, min % 60);
  else snprintf(dst, cap, txtLoc("%d min"), min);
}
static int minutosDoItem(const CatItem *ci) {
  return ci && farolacha_minutos_meta ? farolacha_minutos_meta(ci->meta) : 0;
}
// "continuar Ruptura" (O3-01), "abrir Duna: Parte Dois" (O3-02) e o filme que
// ainda nao estreou (O3-03). So com o titulo exato no catalogo: sem ele a frase
// segue o caminho de antes. Nada roda sozinho, a pessoa escolhe na pilula.
static int resolverObra(const char *limpa, const char *norm, SenseResposta *out) {
  static const char *const RETOMAR[] = { "continuar a ver ", "continuar assistindo ", "continuar vendo ", "continuar ", "continua ",
                                         "continue watching ", "continue ", "retomar ", "retome ", "resume " };
  static const char *const ABRIR[] = { "abrir ", "abre ", "abra ", "open " };
  static const char *const CAUDA[] = { " de onde parei", " where i left off", " por favor", " please" };
  char canon[SENSE_FRASE_MAX], nome[SENSE_FRASE_MAX], aux[160];
  const char *r;
  int querRetomar = 0, idx = -1;
  const CatItem *ci;
  SenseBloco *b;
  canonFraseBusca(norm, canon, sizeof canon);
  { size_t f = strlen(canon); while (f && canon[f - 1] == ' ') canon[--f] = 0; }
  if ((r = restoDoComando(canon, RETOMAR, sizeof RETOMAR / sizeof *RETOMAR))) querRetomar = 1;
  else r = restoDoComando(canon, ABRIR, sizeof ABRIR / sizeof *ABRIR);
  copiarTxt(nome, sizeof nome, r);
  for (size_t i = 0; i < sizeof CAUDA / sizeof *CAUDA; i++) {
    size_t a = strlen(nome), k = strlen(CAUDA[i]);
    if (a > k && !strcmp(nome + a - k, CAUDA[i])) nome[a - k] = 0;
  }
  if (r) idx = obraPeloNome(nome);
  if (idx < 0 && !querRetomar) idx = obraDoAtalho(limpa);
  if (idx < 0) return 0;
  ci = cat_item(idx);
  copiarTxt(out->intencao, sizeof out->intencao, "obra");
  copiarTxt(out->fala, sizeof out->fala, ci->titulo);
  b = &out->blocos[out->nBlocos++];
  b->tipo = SENSE_B_ACAO;
  b->acaoTipo = SENSE_AC_NENHUMA;
  copiarTxt(b->cabecalho, sizeof b->cabecalho, ci->titulo);
  preencherSenseTituloDeCat(idx, ci, ci->genero, &b->titulos[0]);
  b->nTitulos = 1;
  if (querRetomar && ci->progresso > 0 && ci->progresso < 100) {
    int serie = tipoSerie(ci->tipo) && ci->episodio > 0;
    char quando[64] = "";
    aux[0] = 0;
    if (serie && ci->restanteMin > 0)
      snprintf(aux, sizeof aux, txtLoc("T%d E%d   ·   %d min restantes"), ci->temporada, ci->episodio, ci->restanteMin);
    else if (serie) snprintf(aux, sizeof aux, txtLoc("T%d E%d"), ci->temporada, ci->episodio);
    else if (ci->restanteMin > 0) snprintf(aux, sizeof aux, txtLoc("%d min restantes"), ci->restanteMin);
    if (ci->retomadoMs > 0) {
      struct tm q, h;
      time_t tq = (time_t)(ci->retomadoMs / 1000), th = agoraParede();
      if (horaLocal(tq, &q) && horaLocal(th, &h)) {
        struct tm o = h;
        time_t to;
        o.tm_mday--; o.tm_hour = 12; o.tm_isdst = -1;
        to = mktime(&o);
        if (q.tm_year == h.tm_year && q.tm_yday == h.tm_yday)
          snprintf(quando, sizeof quando, txtLoc("hoje às %02d:%02d"), q.tm_hour, q.tm_min);
        else if (to != (time_t)-1 && horaLocal(to, &o) && q.tm_year == o.tm_year && q.tm_yday == o.tm_yday)
          snprintf(quando, sizeof quando, txtLoc("ontem às %02d:%02d"), q.tm_hour, q.tm_min);
        else snprintf(quando, sizeof quando, "%02d/%02d", idiomaEn() ? q.tm_mon + 1 : q.tm_mday, idiomaEn() ? q.tm_mday : q.tm_mon + 1);
      }
    }
    copiarTxt(b->acaoResumo, sizeof b->acaoResumo, aux);
    if (quando[0]) {
      size_t u = strlen(b->acaoResumo);
      if (u) snprintf(b->acaoResumo + u, sizeof b->acaoResumo - u, "   ·   ");
      u = strlen(b->acaoResumo);
      snprintf(b->acaoResumo + u, sizeof b->acaoResumo - u, txtLoc("Visto por último %s"), quando);
    }
    snprintf(aux, sizeof aux, "%d", ci->progresso);
    fatoCru(b, "progresso", aux);
    if (serie) snprintf(aux, sizeof aux, txtLoc("Retomar T%d E%d"), ci->temporada, ci->episodio);
    else copiarTxt(aux, sizeof aux, txtLoc("Retomar"));
    fatoCru(b, "pill:retomar", aux);
    fatoCru(b, "pill:inicio", txtLoc(serie ? "Do início do episódio" : "Do início"));
    return 1;
  }
  /* O3-03: filme com estreia futura. Sem data conhecida nao se afirma nada. */
  if (!tipoSerie(ci->tipo) && agenda_registro && agenda_pode_lembrar && agenda_lembrete && agenda_alternar_lembrete) {
    const AgItem *ag = agenda_registro(ci->imdb);
    int a = 0, m = 0, d = 0;
    if (ag && agenda_pode_lembrar(ci->imdb) && sscanf(ag->dataProx, "%d-%d-%d", &a, &m, &d) == 3) {
      char data[24];
      snprintf(data, sizeof data, "%02d/%02d/%04d", idiomaEn() ? m : d, idiomaEn() ? d : m, a);
      b->acaoBloqueada = 1;
      snprintf(aux, sizeof aux, txtLoc("Ainda não estreou. A data prevista é %s; o Nuvio pode avisar você nesse dia."), data);
      copiarTxt(b->acaoResumo, sizeof b->acaoResumo, aux);
      fatoCru(b, "pill:sec", txtLoc("Abrir"));
      fatoCru(b, "pill:avisar", txtLoc(agenda_lembrete(ci->imdb) ? "Aviso ligado" : "Avisar na estreia"));
      fatoCru(b, "pill:parecidos", txtLoc("Ver parecidos"));
      return 1;
    }
  }
  { int min = minutosDoItem(ci);
    char dur[32] = "";
    const char *p[3];
    if (min > 0) textoDuracao(min, dur, sizeof dur);
    p[0] = b->titulos[0].ano; p[1] = dur; p[2] = ci->provNome;
    for (int i = 0; i < 3; i++) {
      size_t u = strlen(b->corpo);
      if (p[i][0]) snprintf(b->corpo + u, sizeof b->corpo - u, "%s%s", u ? "   ·   " : "", p[i]);
    } }
  if (cat_visto) copiarTxt(b->acaoResumo, sizeof b->acaoResumo, txtLoc(cat_visto(ci) ? "Você já assistiu." : "Você ainda não assistiu."));
  fatoCru(b, "hero", "");
  fatoCru(b, "pill:nav", txtLoc("Abrir"));
  if (!salvos_tem || !salvos_tem(ci->imdb)) fatoCru(b, "pill:salvar", txtLoc("Salvar"));
  return 1;
}
// "algo parecido com Duna": os do mesmo genero, sem ela.
static int resolverParecidos(const char *norm, SenseResposta *out) {
  static const char *const MARCA[] = { "parecidos com ", "parecido com ", "parecidas com ", "parecida com ", "similar to ", "something like " };
  char canon[SENSE_FRASE_MAX], loc[SENSE_FRASE_MAX], locC[SENSE_FRASE_MAX], gen[64], cab[96];
  const char *r = NULL;
  SenseBloco *b;
  SenseTitulo tmp[SENSE_TITULOS_MAX];
  int idx, n;
  canonFraseBusca(norm, canon, sizeof canon);
  { size_t f = strlen(canon); while (f && canon[f - 1] == ' ') canon[--f] = 0; }
  for (size_t i = 0; i < sizeof MARCA / sizeof *MARCA && !r; i++)
    if ((r = strstr(canon, MARCA[i]))) r += strlen(MARCA[i]);
  if (!r) {   /* a pilula manda a frase ja traduzida */
    char *pc;
    copiarTxt(loc, sizeof loc, txtLoc("Algo parecido com %s"));
    if ((pc = strstr(loc, "%s"))) *pc = 0;
    { char d[SENSE_FRASE_MAX]; dobrarAscii(loc, d, sizeof d); canonFraseBusca(d, locC, sizeof locC); }
    { size_t k = strlen(locC); if (k > 3 && !strncmp(canon, locC, k)) { r = canon + k; while (*r == ' ') r++; } }
  }
  if (!r || !r[0] || (idx = obraPeloNome(r)) < 0) return 0;
  { const CatItem *ci = cat_item(idx);
    size_t k = strcspn(ci->genero, ",/|");
    const char *pt = strstr(ci->genero, " \xc2\xb7 ");
    char imdb[64];
    if (pt && (size_t)(pt - ci->genero) < k) k = (size_t)(pt - ci->genero);
    if (k >= sizeof gen) k = sizeof gen - 1;
    memcpy(gen, ci->genero, k); gen[k] = 0;
    if (!gen[0]) return 0;
    copiarTxt(imdb, sizeof imdb, ci->imdb);
    { char t[96]; copiarTxt(t, 64, ci->titulo); snprintf(cab, sizeof cab, txtLoc("Parecidos com %s"), t); }
    n = buscarNoCatalogo(gen, SENSE_TITULOS_MAX, !tipoSerie(ci->tipo), tipoSerie(ci->tipo), 0, tmp);
    b = &out->blocos[0];
    for (int i = 0; i < n && b->nTitulos < 5; i++) if (strcmp(tmp[i].imdb, imdb)) b->titulos[b->nTitulos++] = tmp[i];
    if (!b->nTitulos) return 0; }
  out->nBlocos = 1;
  b->tipo = SENSE_B_TITULOS;
  copiarTxt(out->intencao, sizeof out->intencao, "parecidos");
  copiarTxt(b->cabecalho, sizeof b->cabecalho, cab);
  copiarTxt(out->fala, sizeof out->fala, cab);
  adicionarSugestao(out, SENSE_LISTA_CHIP);
  adicionarSugestao(out, "Comparar opções");
  return 1;
}
int senseacao_avisar_titulo(void) {
  int ligou = 0;
  SenseBloco *b = &respAtual.blocos[0];
  if (estadoAtual != SENSE_EST_PRONTO || respAtual.nBlocos < 1 || b->tipo != SENSE_B_ACAO || b->nTitulos < 1 ||
      !b->acaoBloqueada || !agenda_alternar_lembrete || !agenda_lembrete) return 0;
  (void)agenda_alternar_lembrete(b->titulos[0].imdb);
  ligou = agenda_lembrete(b->titulos[0].imdb) != 0;
  pthread_mutex_lock(&trava);
  for (int k = 0; k < b->nFatos; k++)
    if (!strcmp(b->fatos[k][0], "pill:avisar"))
      copiarTxt(b->fatos[k][1], sizeof b->fatos[k][1], txtLoc(ligou ? "Aviso ligado" : "Avisar na estreia"));
  pthread_mutex_unlock(&trava);
  return ligou;
}

// ------------------------------------------------ o que cabe no tempo (O6) --
// Segundos daqui ate a hora dita ("ate 23h30", "ate as 22h", "ate meia-noite",
// "until 23:30"); 0 sem hora. Passou da hora, vale a de amanha, ate 12 h; mais
// longe que isso devolve -1: a frase disse uma hora, que nao e uma duracao.
static int segundosAteDaFrase(const char *norm) {
  static const char *const ATE[] = { "ate as ", "ate a ", "ate ", "until ", "till ", "before ", "antes das ", "by " };
  char loc[48];
  struct tm tmv;
  const char *q = NULL;
  int h = -1, m = 0, d;
  dobrarAscii(txtLoc("Até %s"), loc, sizeof loc);
  { char *pc = strchr(loc, '%'); if (pc) *pc = 0; }
  for (const char *p = norm; *p && h < 0; p++) {
    if (p != norm && p[-1] != ' ') continue;
    if (p - norm >= 3 && !strncmp(p - 3, "de ", 3)) continue;   /* "filmes de ate 2h" e duracao */
    q = NULL;
    for (size_t i = 0; i < sizeof ATE / sizeof *ATE && !q; i++)
      if (!strncmp(p, ATE[i], strlen(ATE[i]))) q = p + strlen(ATE[i]);
    if (!q && loc[0] && !strncmp(p, loc, strlen(loc))) q = p + strlen(loc);
    if (!q) continue;
    if (!strncmp(q, "meia-noite", 10) || !strncmp(q, "meia noite", 10) || !strncmp(q, "midnight", 8)) { h = 0; break; }
    if (!isdigit((unsigned char)*q)) continue;
    { int hh = 0, mm = 0, k = 0;
      while (isdigit((unsigned char)*q) && k < 2) { hh = hh * 10 + (*q++ - '0'); k++; }
      if ((*q == ':' || *q == 'h') && isdigit((unsigned char)q[1]) && isdigit((unsigned char)q[2])) {
        mm = (q[1] - '0') * 10 + (q[2] - '0'); q += 3;
      } else if (*q == 'h' && (!q[1] || !isalpha((unsigned char)q[1]))) q++;
      else if (!strncmp(q, " hora", 5) && !strncmp(p, "ate as ", 7)) q += 5;   /* "ate 2 horas" e duracao */
      else {
        const char *z = q; while (*z == ' ') z++;
        if (strncmp(z, "pm", 2) && strncmp(z, "p.m", 3)) continue;   /* "ate 90 min" nao e hora */
      }
      while (*q == ' ') q++;
      if ((!strncmp(q, "pm", 2) || !strncmp(q, "p.m", 3)) && hh < 12) hh += 12;
      if (hh == 24) hh = 0;
      if (hh < 24 && mm < 60) { h = hh; m = mm; } }
  }
  if (h < 0 || !horaLocal(agoraParede(), &tmv)) return 0;
  d = (h * 60 + m) * 60 - (tmv.tm_hour * 60 + tmv.tm_min) * 60;
  if (d <= 0) d += 86400;
  return d <= 12 * 3600 ? d : -1;
}
// O6-05/06: o que termina antes da hora. As duracoes sao as do catalogo; sem
// duracao o titulo entra por ultimo e sem promessa.
static int resolverJanela(const char *norm, int soFilme, int soSerie, SenseResposta *out) {
  int seg = segundosAteDaFrase(norm), n, nc = 0, jan, menor = 0, soFilmes = 1;
  char ate[16], cedo[16], aux[280], so[48], semGen[160];
  const char *excl[4];
  int nExcl;
  struct tm t0, tf;
  time_t agora = agoraParede();
  SenseBloco *b;
  if (seg < 0) return 0;
  dobrarAscii(txtLoc("Só filmes"), so, sizeof so);
  if (!seg && !(temSubstr(norm, "da tempo") || temSubstr(norm, "time for") || !strcmp(norm, "so filmes") || !strcmp(norm, so))) return 0;
  if (!seg) seg = senseacao_janela_segundos();
  if (seg < 60) return 0;
  jan = seg / 60;
  if (!horaLocal(agora, &t0) || !horaLocal(agora + (time_t)jan * 60, &tf)) return 0;
  if (!strcmp(norm, "so filmes") || !strcmp(norm, so)) soFilme = 1;
  horaTexto(tf.tm_hour, tf.tm_min, ate, sizeof ate);
  horaTexto(t0.tm_hour, t0.tm_min, cedo, sizeof cedo);
  copiarTxt(out->intencao, sizeof out->intencao, "janela");
  b = &out->blocos[out->nBlocos++];
  nExcl = generosNegadosDaFrase(norm, semGen, sizeof semGen, excl, 4);
  buscaLimiteMin = jan;
  n = buscarNoCatalogo(semGen, 4, soFilme, soSerie, 0, b->titulos);
  buscaLimiteMin = 0;
  for (int i = 0; i < n; i++) {
    const CatItem *ci = b->titulos[i].catIndice >= 0 ? cat_item(b->titulos[i].catIndice) : NULL;
    int min = minutosParaTerminar(ci);
    struct tm tt;
    if (min > 0 && min <= jan && horaLocal(agora + (time_t)min * 60, &tt)) {
      char f[16];
      SenseTitulo mv = b->titulos[i];
      horaTexto(tt.tm_hour, tt.tm_min, f, sizeof f);
      snprintf(mv.motivo, sizeof mv.motivo, txtLoc("%d min · termina às %s"), min, f);
      if (tipoSerie(mv.tipo)) soFilmes = 0;
      { int p = nc++;   /* HIAFt: do que termina antes para o que termina depois */
        while (p > 0 && minutosParaTerminar(cat_item(b->titulos[p - 1].catIndice)) > min) p--;
        memmove(&b->titulos[p + 1], &b->titulos[p], sizeof mv * (size_t)(i - p));
        b->titulos[p] = mv; }
    } else copiarTxt(b->titulos[i].motivo, sizeof b->titulos[i].motivo, txtLoc("Sem duração"));
  }
  if (nc > 0) {
    b->tipo = SENSE_B_TITULOS;
    b->nTitulos = n;
    snprintf(aux, sizeof aux, txtLoc(soFilmes ? (nc == 1 ? "%d filme que termina até %s" : "%d filmes que terminam até %s")
                                              : (nc == 1 ? "%d título que termina até %s" : "%d títulos que terminam até %s")), nc, ate);
    copiarTxt(out->fala, sizeof out->fala, aux);
    snprintf(aux, sizeof aux, txtLoc(soFilmes ? "Se começar às %s, você tem %d minutos. As barras mostram quanto falta de cada filme."
                                              : "Se começar às %s, você tem %d minutos. As barras mostram quanto falta de cada título."), cedo, jan);
    copiarTxt(b->corpo, sizeof b->corpo, aux);
    if (!soFilme) adicionarSugestao(out, "Só filmes");
    if (tf.tm_hour >= 18 && (24 * 60 - tf.tm_hour * 60 - tf.tm_min) > 0) adicionarSugestao(out, "Até meia-noite");
  } else {
    int tot = cat_n ? cat_n() : 0;
    memset(b->titulos, 0, sizeof b->titulos);
    b->tipo = SENSE_B_TEXTO;
    for (int i = 0; i < tot; i++) {
      const CatItem *ci = cat_item(i);
      int min;
      if (!itemSeguroParaPerfil(ci) || (cat_visto && cat_visto(ci))) continue;
      if ((soFilme && tipoSerie(ci->tipo)) || (soSerie && !tipoSerie(ci->tipo))) continue;
      if (nExcl && generoExcluido(ci, excl, nExcl)) continue;
      min = minutosDoItem(ci);
      if (min > jan && (!menor || min < menor)) menor = min;
    }
    snprintf(out->fala, sizeof out->fala, txtLoc("Nenhum título termina até %s"), ate);
    snprintf(b->corpo, sizeof b->corpo, txtLoc("Você tem %d minutos."), jan);
    if (menor) {
      size_t u = strlen(b->corpo);
      snprintf(b->corpo + u, sizeof b->corpo - u, " ");
      snprintf(b->corpo + u + 1, sizeof b->corpo - u - 1, txtLoc("O título mais curto que ainda não viu dura %d minutos."), menor);
    }
    { struct tm t2;
      char h2[16], sg[64];
      if (horaLocal(agora + (time_t)(jan + 30) * 60, &t2)) {
        horaTexto(t2.tm_hour, t2.tm_min, h2, sizeof h2);
        snprintf(sg, sizeof sg, txtLoc("Até %s"), h2);
        adicionarSugestao(out, sg);
      } }
    adicionarSugestao(out, "Episódio curto");
  }
  copiarTxt(b->cabecalho, sizeof b->cabecalho, out->fala);
  return 1;
}

// ------------------------------------------- reproducao de agora (O7-04..06) --
// Um anel de 30 s do nivel do buffer e das pausas, amostrado 1x/s enquanto o
// player esta aberto (senseui_atualizar, fio principal). So leituras do
// pipeline; fonte nova ou nova tentativa comeca do zero.
#define DIAG_SEG 30
static struct {
  signed char nivel[DIAG_SEG];           // 0..100; -1 = a TV nao informou
  unsigned char vazio[DIAG_SEG], pausa[DIAG_SEG];
  int n, aberta, fonte, tocou, falhou, buf, segVazio, segPausa, primeiroMs;
  unsigned tSeg, tFim, tAgora;
} dgn;
void senseacao_diag_amostrar(unsigned agora) {
  int aberto = player_aberto && player_aberto();
  int fonte = stream_atual ? stream_atual() : 0, falhou, buf;
  dgn.tAgora = agora;
  if (!aberto) {
    if (dgn.aberta) { dgn.aberta = 0; dgn.tFim = agora; }
    return;
  }
  falhou = video_falhou ? video_falhou() : 0;
  if (!dgn.aberta || fonte != dgn.fonte || (dgn.falhou && !falhou)) {
    memset(&dgn, 0, sizeof dgn);
    dgn.aberta = 1; dgn.fonte = fonte; dgn.primeiroMs = -1;
    dgn.tSeg = dgn.tAgora = agora;
  }
  dgn.falhou = falhou;
  if (video_tocando && video_tocando()) dgn.tocou = 1;
  buf = dgn.tocou && video_bufferando_ms && video_bufferando_ms() > 0;
  if (buf) { dgn.segVazio = 1; if (!dgn.buf) dgn.segPausa = 1; }
  dgn.buf = buf;
  if (agora - dgn.tSeg < 1000u) return;
  dgn.tSeg = agora;
  { VideoStats vs;
    int nivel = -1, k;
    video_stats_vazio(&vs);
    if (video_estatisticas) video_estatisticas(&vs);
    if (vs.primeiroByteMs >= 0) dgn.primeiroMs = vs.primeiroByteMs;
    if (vs.bufferPct >= 0) nivel = vs.bufferPct;
    else if (vs.bufferSeg >= 0.0)   /* a mesma conta da barra das Estatisticas */
      nivel = (int)(vs.bufferSeg * 100.0 / (vs.bufferAlvoSeg > 0.0 ? vs.bufferAlvoSeg : 60.0) + 0.5);
    if (nivel > 100) nivel = 100;
    if (!dgn.tocou) return;             /* antes do 1o quadro nao ha historico */
    if (dgn.n == DIAG_SEG) {
      memmove(dgn.nivel, dgn.nivel + 1, DIAG_SEG - 1);
      memmove(dgn.vazio, dgn.vazio + 1, DIAG_SEG - 1);
      memmove(dgn.pausa, dgn.pausa + 1, DIAG_SEG - 1);
      dgn.n--;
    }
    k = dgn.n++;
    dgn.nivel[k] = (signed char)nivel;
    dgn.vazio[k] = (unsigned char)dgn.segVazio;
    dgn.pausa[k] = (unsigned char)dgn.segPausa;
    dgn.segVazio = dgn.segPausa = 0; }
}
// Os tres cartoes: 1 = confirmado, 2 = atencao, 0 = sem leitura.
static int diagRede(char *dst, size_t cap) {
  int mbps = 0;
  unsigned lat = 0;
  if (testeRedeOff > 0 || (testeRedeOff < 0 && rede_saude_offline && rede_saude_offline())) {
    copiarTxt(dst, cap, txtLoc("A TV está sem internet."));
    return 2;
  }
  if (rede_hosts_ler) {
    RedeHost h[REDE_HOSTS_MAX];
    int n = rede_hosts_ler(h, REDE_HOSTS_MAX);
    for (int i = 0; i < n && i < REDE_HOSTS_MAX && !lat; i++) lat = h[i].tipicoMs;
  }
  if (stream_farol_fatos) {
    int d[11];
    stream_farol_fatos(&d[0], &d[1], &d[2], &d[3], &d[4], &d[5], &d[6], &d[7], &d[8], &d[9], &d[10], &mbps);
  }
  if (mbps > 0 && lat > 0) snprintf(dst, cap, txtLoc("%d Mb/s de velocidade\n%u ms de latência"), mbps, lat);
  else if (mbps > 0) snprintf(dst, cap, txtLoc("%d Mb/s de velocidade"), mbps);
  else if (lat > 0) snprintf(dst, cap, txtLoc("%u ms de latência"), lat);
  else copiarTxt(dst, cap, txtLoc("TV conectada. Velocidade e latência ainda não medidas."));
  return 1;
}
static void construirDiagReproducao(SenseResposta *out) {
  SenseBloco *b = &out->blocos[out->nBlocos++];
  char rede[96], fonte[96], repro[96], est[16], graf[64] = "chart:", paus[96] = "pauses:";
  int eR = diagRede(rede, sizeof rede), eF = 0, eP = 0, nivel = -1, nPausa = 0, temNivel = 0;
  int semInicio = !dgn.tocou && (dgn.aberta || (dgn.falhou && dgn.tAgora - dgn.tFim < 600000u));
  copiarTxt(out->intencao, sizeof out->intencao, "diagnosticar");
  b->tipo = SENSE_B_DIAG;
  if (dgn.primeiroMs >= 0) {
    int dec = (dgn.primeiroMs + 50) / 100;
    char seg[16];
    snprintf(seg, sizeof seg, "%d%c%d", dec / 10, idiomaEn() ? '.' : ',', dec % 10);
    snprintf(fonte, sizeof fonte, txtLoc("Respondeu em %s s."), seg);
    eF = 1;
  }
  if (dgn.aberta && dgn.tocou) {                                            /* padeP */
    int ini = DIAG_SEG - dgn.n;
    size_t u = strlen(graf), v = strlen(paus);
    for (int i = 0; i < DIAG_SEG; i++) {
      int k = i - ini, l = k >= 0 ? dgn.nivel[k] : -1;
      if (l >= 0) { temNivel = 1; nivel = l; }
      graf[u++] = l > 0 && !dgn.vazio[k] ? (char)('0' + (l <= 10 ? 0 : (l - 5) / 10 > 9 ? 9 : (l - 5) / 10)) : '-';
      if (k >= 0 && dgn.pausa[k]) { nPausa++; v += (size_t)snprintf(paus + v, sizeof paus - v, "%s%d", nPausa > 1 ? "," : "", i); }
    }
    graf[u] = 0;
    if (nPausa == 0) copiarTxt(out->fala, sizeof out->fala, txtLoc("Nenhuma pausa em 30 segundos"));
    else snprintf(out->fala, sizeof out->fala, txtLoc(nPausa == 1 ? "O vídeo parou %d vez em 30 segundos" : "O vídeo parou %d vezes em 30 segundos"), nPausa);
    if (!eF) { copiarTxt(fonte, sizeof fonte, txtLoc(temNivel ? "A fonte respondeu. A TV informa apenas o nível do buffer." : "A fonte respondeu.")); eF = 1; }
    if (dgn.falhou) { copiarTxt(repro, sizeof repro, txtLoc("A reprodução parou. Tente outra fonte.")); eP = 2; }
    else if (temNivel && nivel < 50 && nPausa) { copiarTxt(repro, sizeof repro, txtLoc("Buffer baixo. Tente outra fonte para evitar pausas.")); eP = 2; }
    else if (nPausa) { copiarTxt(repro, sizeof repro, txtLoc("Houve pausas para carregar. Tente outra fonte para evitá-las.")); eP = 2; }
    else { copiarTxt(repro, sizeof repro, txtLoc("Sem pausas para carregar.")); eP = 1; }
    if (temNivel) { char ev[24]; snprintf(ev, sizeof ev, "EV_BUFFER %d", nivel); fatoCru(b, ev, ""); }
    else fatoCru(b, txtLoc("Sem leitura"), txtLoc("Esta TV não informa o nível do buffer."));
  } else if (semInicio) {                                                   /* V0kx8c */
    copiarTxt(out->fala, sizeof out->fala, txtLoc("O vídeo não iniciou"));
    fatoCru(b, txtLoc("Sem leitura"), txtLoc(eF ? "A fonte respondeu, mas o vídeo não começou. Ainda não há dados de buffer."
                                                : "O vídeo não começou. Ainda não há dados de buffer."));
    if (!eF) copiarTxt(fonte, sizeof fonte, txtLoc("A TV não informou a resposta da fonte."));
    copiarTxt(repro, sizeof repro, txtLoc(dgn.falhou ? "Parou antes do primeiro quadro." : "Ainda sem o primeiro quadro."));
    eP = 2;
  } else {                                                                  /* wQKcx */
    copiarTxt(out->fala, sizeof out->fala, txtLoc("Diagnóstico da reprodução"));
    fatoCru(b, txtLoc("Nenhum vídeo em reprodução"), txtLoc("Inicie um vídeo para ver o buffer e o histórico. Esta tela é só para consulta."));
    copiarTxt(fonte, sizeof fonte, txtLoc("Nenhuma fonte solicitada."));
    copiarTxt(repro, sizeof repro, txtLoc("Sem sessão ativa."));
    eF = 0;
  }
  copiarTxt(b->cabecalho, sizeof b->cabecalho, out->fala);
  fatoCru(b, txtLoc("Conexão da TV"), rede);
  fatoCru(b, txtLoc("Resposta da fonte"), fonte);
  fatoCru(b, txtLoc("Reprodução"), repro);
  if (temNivel) { fatoCru(b, graf, ""); if (nPausa) fatoCru(b, paus, ""); }
  snprintf(est, sizeof est, "%d,%d,%d", eR, eF, eP);
  fatoCru(b, "est", est);
  if (dgn.aberta || semInicio) {
    fatoCru(b, "pill:sec", txtLoc("Ver outras fontes"));
    fatoCru(b, "pill:tentar", txtLoc("Tentar de novo"));
  }
}
// O2-04/05: nota, onde ver, genero e direcao lado a lado, so do que o catalogo
// tem. As celulas sao posicionais (linha x coluna): a vazia fica vazia.
static void compararFatos(SenseResposta *out, SenseBloco *b) {
  const CatItem *ci[3] = { NULL };
  int n = b->nTitulos > 3 ? 3 : b->nTitulos, menor = -1, unico = 1, mins[3] = { 0 };
  if (n < 2 || !cat_item) return;
  for (int i = 0; i < n; i++) {
    ci[i] = b->titulos[i].catIndice >= 0 ? cat_item(b->titulos[i].catIndice) : NULL;
    if (ci[i] && strcmp(ci[i]->imdb, b->titulos[i].imdb)) ci[i] = NULL;
    mins[i] = tipoSerie(b->titulos[i].tipo) ? 0 : minutosDoItem(ci[i]);
  }
  for (int l = 0; l < 4; l++)
    for (int c = 0; c < n; c++) {
      static const char *const ROT[4] = { "Nota", "Onde ver", "Gênero", "Direção" };
      const CatItem *k = ci[c];
      const char *v = !k ? "" : l == 1 ? k->provNome : l == 2 ? txtLoc(k->genero) : l == 3 ? k->direcao : b->titulos[c].nota;
      fatoCru(b, txtLoc(ROT[l]), v);
    }
  for (int i = 0; i < n; i++) {
    if (mins[i] <= 0) { menor = -1; break; }
    if (menor < 0 || mins[i] < mins[menor]) { menor = i; unico = 1; }
    else if (mins[i] == mins[menor]) unico = 0;
  }
  if (menor >= 0 && unico) {
    char d[32], t[121];
    textoDuracao(mins[menor], d, sizeof d);
    copiarTxt(t, sizeof t, b->titulos[menor].titulo);
    snprintf(out->fala, sizeof out->fala, txtLoc("%s é a opção mais curta, com %s."), t, d);
    copiarTxt(b->cabecalho, sizeof b->cabecalho, out->fala);
  }
}

// Os Ajustes entendem a frase primeiro (ajustes_sense_motor.inc). Aqui a conversa tambem e sobre
// filmes: so vale o que e claro, e a mudanca espera a execucao, com o Desfazer deste cartao.
#define SENSE_CHAVE_MOTOR "@motor"   // nunca aceita do servidor
static int resolverPeloMotor(const char *limpa, const char *norm, int sobreTitulo, int reproducao, int ehAjuste, SenseResposta *out) {
  AjSenseEntendido e;
  int t = ajustes_sense_entender ? ajustes_sense_entender(limpa, &e) : AJ_ENT_NADA;
  if (t == AJ_ENT_NADA || t == AJ_ENT_OPCOES || (t == AJ_ENT_AJUSTE && !ehAjuste)) return 0;
  if ((t == AJ_ENT_PROBLEMA || t == AJ_ENT_TV) && (sobreTitulo || reproducao)) return 0;   // o player mediu: ele responde melhor
  // Falando de filme ou serie, ou com "mostra", o pedido e por titulos: so liga e desliga mudam algo.
  if ((sobreTitulo || temSubstr(norm, "mostr") || temSubstr(norm, "show") || temSubstr(norm, "muestr")) && !temSubstr(norm, "deslig") && !temSubstr(norm, "desativ") && !temSubstr(norm, "ligar") && !temSubstr(norm, "liga ") && !temSubstr(norm, "ligue ") && !temSubstr(norm, "ative") && !temSubstr(norm, "ativa") &&
      !temSubstr(norm, "activa") && !temSubstr(norm, "turn o") && !temSubstr(norm, "enable") && !temSubstr(norm, "disable")) return 0;
  // «mais antigo», «mais curto»: continua a conversa sobre titulos, nao e ajuste.
  { static const char *const DE_TITULO[] = { "antigo", "antiga", "antigos", "antigas", "novo", "nova", "novos", "novas",
      "recente", "recentes", "curto", "curta", "longo", "longa", "leve", "assustador", "assustadora", "older", "newer", "shorter", "longer", NULL };
    if (t == AJ_ENT_MUDAR && (temPalavra(norm, "mais") || temPalavra(norm, "menos") || temPalavra(norm, "more") || temPalavra(norm, "less") ||
        temPalavra(norm, "older") || temPalavra(norm, "newer")) && temAlguma(norm, DE_TITULO) && strlen(norm) < 24) return 0; }
  SenseBloco *b = &out->blocos[out->nBlocos++];
  copiarTxt(b->cabecalho, sizeof b->cabecalho, e.titulo);
  if (t == AJ_ENT_PROBLEMA || t == AJ_ENT_TV) {
    copiarTxt(out->intencao, sizeof out->intencao, t == AJ_ENT_TV ? "ajustes_tv" : "ajustes_problema");
    copiarTxt(out->fala, sizeof out->fala, t == AJ_ENT_TV ? e.titulo : e.texto);
    b->tipo = SENSE_B_FICHA;
    copiarTxt(b->corpo, sizeof b->corpo, e.texto);
    for (; b->nFatos < e.n && b->nFatos < SENSE_FATOS_MAX; b->nFatos++) {
      copiarTxt(b->fatos[b->nFatos][0], sizeof b->fatos[0][0], e.linha[b->nFatos][0]);
      copiarTxt(b->fatos[b->nFatos][1], sizeof b->fatos[0][1], e.linha[b->nFatos][1]);
    }
    adicionarSugestao(out, "Abrir Ajustes");
    return 1;
  }
  copiarTxt(out->intencao, sizeof out->intencao, "mudar_ajuste");
  copiarTxt(out->fala, sizeof out->fala, e.titulo);
  b->tipo = SENSE_B_ACAO;
  b->acaoTipo = SENSE_AC_MUDAR_AJUSTE;
  copiarTxt(b->acaoAlvo, sizeof b->acaoAlvo, e.titulo);
  if (t == AJ_ENT_MUDAR) {
    copiarTxt(b->acaoChave, sizeof b->acaoChave, SENSE_CHAVE_MOTOR);
    snprintf(b->acaoValor, sizeof b->acaoValor, "%d %d %d", e.op, e.de, e.para);
    char nm[61], de[41], pa[41];   // copiarTxt corta em limite de caractere
    copiarTxt(nm, sizeof nm, e.titulo); copiarTxt(de, sizeof de, e.valDe); copiarTxt(pa, sizeof pa, e.valPara);
    snprintf(b->acaoResumo, sizeof b->acaoResumo, txtLoc("%.60s: de %.40s para %.40s."), nm, de, pa);
  } else {   // nada a executar: o cartao so conta
    b->acaoTipo = SENSE_AC_NENHUMA;
    b->tipo = SENSE_B_TEXTO;
    if (t == AJ_ENT_NAO_PODE) copiarTxt(b->corpo, sizeof b->corpo, txtLoc("Este eu não mudo sozinho. Abra os Ajustes para mudar."));
    else snprintf(b->corpo, sizeof b->corpo, txtLoc(t == AJ_ENT_IGUAL ? "Já estava em %s." : "Agora está em %s."), e.valDe);
    adicionarSugestao(out, "Abrir Ajustes");
  }
  return 1;
}

static int ehPedidoVago(const char *norm) {
  static const char *const VAGO[] = { "o que eu vejo", "o que vejo", "o que ver", "o que assistir", "recomenda", "recomende",
    "sugere", "sugira", "indica", "sem ideia", "escolhe", "surpreenda", "qualquer coisa", "should i watch", "recommend", "suggest",
    "que veo", "que regarder", "was soll ich", "cosa guardo", "ne izlesem", NULL };
  return temAlguma(norm, VAGO);
}
// Nada a mostrar, com o motivo certo. `entendeu`: o pedido fez sentido, faltou titulo.
// Usa buscaInfo da busca que acabou de falhar.
static void responderVazio(SenseResposta *out, int entendeu) {
  const char *cab;
  char corpo[320] = "";
  if (!cat_n || cat_n() < 1) {
    out->vazio = SENSE_VAZIO_CARREGANDO;
    cab = "Catálogo ainda carregando";
  } else if (entendeu && buscaInfo.barrados > 0) {
    out->vazio = SENSE_VAZIO_PERFIL;
    cab = "Indisponível neste perfil";
  } else if (entendeu) {
    out->vazio = SENSE_VAZIO_SEM_PAR;
    cab = "Nada encontrado";   // a frase inteira nao cabe no titulo do cartao da Dock
    copiarTxt(corpo, sizeof corpo, txtLoc("Nenhum título correspondente no catálogo agora."));
  } else {
    out->vazio = SENSE_VAZIO_NAO_SEI;
    cab = "Não entendi. Tente de novo.";
    copiarTxt(corpo, sizeof corpo, txtLoc("Não achei títulos para esse pedido. Tente com outras palavras."));
  }
  copiarTxt(out->intencao, sizeof out->intencao, "buscar");
  copiarTxt(out->fala, sizeof out->fala, out->vazio == SENSE_VAZIO_SEM_PAR ? corpo : txtLoc(cab));
  SenseBloco *b = &out->blocos[0];
  memset(b, 0, sizeof *b);
  out->nBlocos = 1;
  b->tipo = SENSE_B_TEXTO;
  copiarTxt(b->cabecalho, sizeof b->cabecalho, txtLoc(cab));
  copiarTxt(b->corpo, sizeof b->corpo, corpo);
  if (out->vazio != SENSE_VAZIO_CARREGANDO) adicionarSugestao(out, "Me ajuda a escolher?");
}

void senseacao_resolver_local(const char *frase, SenseResposta *out) {
  char limpa[SENSE_FRASE_MAX], norm[SENSE_FRASE_MAX];
  uint16_t origOff[SENSE_FRASE_MAX];
  SensePedidoLocal pedLoc;
  int ehPerguntaNuvio = 0, ehInfoFilme = 0, ehComparar = 0, ehDiag = 0, ehAbrir = 0;
  int ehLista = 0, ehLembrete = 0, ehFileira = 0, ehAjuste = 0;
  int soFilme = 0, soSerie = 0, soCurto = 0;

  if (!out) return;
  memset(out, 0, sizeof *out);
  limparTextoSimples(frase, limpa, sizeof limpa);
  dobrarAsciiMapa(limpa, norm, sizeof norm, origOff);

  // O7 · ESCOLHA GUIADA (SENSE.md 12): o motor farolescolha escolhe ate 3
  // perguntas uteis sobre os candidatos do catalogo. Comeca pela frase; o
  // overlay manda "escolha guiada|r=<opcao>", "|m=<minutos>" (0 = a noite
  // toda), "|pular" e "|voltar". Sempre local.
  if (!strncmp(frase, "escolha guiada|", 15) ||
      temSubstr(norm, "ajuda a escolher") || temSubstr(norm, "me ajuda escolher") ||
      temSubstr(norm, "help me pick") || temSubstr(norm, "help me choose") ||
      temSubstr(norm, "3 perguntas") || temSubstr(norm, "tres perguntas") ||
      temSubstr(norm, "refazer as perguntas")) {
    guiadaPasso(frase, out);
    return;
  }

  if (classificarPedidoLocal(limpa, norm, &pedLoc)) {
    if (pedLoc.tipo == SENSE_PED_SAUDE || pedLoc.tipo == SENSE_PED_SAUDE_DEBRID) {
      SenseSaudeLinha tmp[SENSE_SAUDE_CACHE_MAX];
      int modo = (pedLoc.tipo == SENSE_PED_SAUDE_DEBRID) ? 2 : 1;
      int n = coletarLinhasSaude(modo, tmp, SENSE_SAUDE_CACHE_MAX, NULL);
      preencherPaginaSaude(tmp, n, modo, 0, out);
    } else if (pedLoc.tipo == SENSE_PED_AVALIAR_TV) {
      construirRespostaAvaliarTv(out, NULL);
    } else if (pedLoc.tipo == SENSE_PED_ESCOLHA5) {
      construirRespostaEscolha5(out, NULL, NULL);
    } else if (pedLoc.tipo == SENSE_PED_SOFA) {
      struct { int indice; char nome[64]; int estado; int elegivel; } tmpSlots[SENSE_SOFA_MAX];
      unsigned mk = 0;
      int sn = 0;
      sofaColetarSlots(&mk, out, &sn, tmpSlots);
    } else if (pedLoc.tipo == SENSE_PED_FAMILIA) {
      copiarTxt(out->intencao, sizeof out->intencao, "familia");
      copiarTxt(out->fala, sizeof out->fala,
                txtLoc(pedLoc.arg < 0 ? FT_SENSE_FAMILIA_ENCERRADA : FT_SENSE_FAMILIA_ATIVA));
      out->nBlocos = 1;
      out->blocos[0].tipo = SENSE_B_ACAO;
      out->blocos[0].acaoTipo = SENSE_AC_FAMILIA;
      copiarTxt(out->blocos[0].cabecalho, sizeof out->blocos[0].cabecalho,
                txtLoc(FT_SENSE_FAMILIA_NOITE));
    } else if (pedLoc.tipo == SENSE_PED_REGRAS) {
      aplicarOuVisualizarRegra(&pedLoc, 0, out, NULL, NULL);
    } else if (pedLoc.tipo == SENSE_PED_MIX) {
      SenseMixResultado tmpMix;
      SenseMixTipo mTipo = (pedLoc.arg >= 0 && pedLoc.arg < SENSE_MIX_N)
                         ? (SenseMixTipo)pedLoc.arg : SENSE_MIX_COMEDIA;
      unsigned seed;
      pthread_mutex_lock(&trava);
      seed = mixProximaSemente();
      pthread_mutex_unlock(&trava);
      executarSorteioMix(mTipo, seed, &tmpMix);
      preencherPaginaMix(&tmpMix, 0, "", 0, 0, out);
    }
    return;
  }
  if (resolverObra(limpa, norm, out) || resolverParecidos(norm, out)) return;

  soFilme = temSubstr(norm, "film") || temSubstr(norm, "movie");
  soSerie = temSubstr(norm, "serie") || temSubstr(norm, "temporada") || temSubstr(norm, "episodio") ||
            temSubstr(norm, "serial") || temSubstr(norm, "seriya");
  soCurto = temSubstr(norm, "curto") || temSubstr(norm, "curta") || temSubstr(norm, "90 min") ||
            (temSubstr(norm, "rapido") && (soFilme || soSerie || temPalavra(norm, "algo") || temPalavra(norm, "ver"))) ||
            (temSubstr(norm, "cabe") && temSubstr(norm, "noite")) ||
            (temSubstr(norm, "fits") && (temSubstr(norm, "night") || temSubstr(norm, "tonight"))) ||
            temSubstr(norm, "kurz") || temSubstr(norm, "korotk");

  // 1. Classifica intencao com prioridade clara (mutacoes explicitas primeiro)
  // Mexer em algo pede verbo claro: ter a palavra «lista» ou «lembra» nao basta.
  static const char *const V_CRIAR[] = { "cria", "criar", "crie", "faz", "fazer", "faca", "monta", "montar", "monte",
    "adiciona", "adicionar", "adicione", "nova lista", "lista nova", "nova categoria", "nova colecao", "nova fileira", NULL };
  static const char *const V_FIXAR[] = { "fixa", "fixar", "fixe", "coloca", "colocar", "coloque", "bota", "botar", "bote", NULL };
  static const char *const V_LEMBRAR[] = { "lembrete", "lembre", "lembrar", "avise", "avisa", "avisar", "remind", "reminder", NULL };
  static const char *const V_ABRIR[] = { "abrir", "abre", "abra", "ir para", "voltar para", NULL };
  int querCriar = temAlguma(norm, V_CRIAR);
  ehLista = querCriar && (temSubstr(norm, "lista") || temSubstr(norm, "categoria") || temSubstr(norm, "colecao"));
  char listaLoc[SENSE_FRASE_MAX];
  dobrarAscii(txtLoc(SENSE_LISTA_CHIP), listaLoc, sizeof listaLoc);
  int listaDestes = !strcmp(norm, "criar lista com esses") ||
                    !strcmp(norm, "crie uma lista com esses") || !strcmp(norm, listaLoc);
  ehLista = ehLista || listaDestes || !strncmp(norm, "create a list of ", 17) ||
            !strncmp(norm, "create a list called ", 21);
  // «lembra daquele filme» pergunta; «me lembra de ver» pede.
  ehLembrete = (temAlguma(norm, V_LEMBRAR) || temPalavra(norm, "me lembra de")) &&
               !temPalavra(norm, "nao") && !temPalavra(norm, "nome");
  ehFileira = (querCriar || temAlguma(norm, V_FIXAR)) &&
              (temSubstr(norm, "fileira") || temSubstr(norm, "prateleira") || temPalavra(norm, "home"));
  ehAjuste = ((temSubstr(norm, "ativ") || temSubstr(norm, "desativ") || temSubstr(norm, "lig") ||
               temSubstr(norm, "deslig") || temSubstr(norm, "mud") || temSubstr(norm, "troc") ||
               temSubstr(norm, "alter") || temSubstr(norm, "turn")) &&
              (temSubstr(norm, "dolby") || temSubstr(norm, "vision") || temSubstr(norm, "atmos") ||
               temSubstr(norm, "hdr") || temSubstr(norm, "vidro") || temSubstr(norm, "animac") ||
               temSubstr(norm, "relogio") || temSubstr(norm, "trailer") || temSubstr(norm, "esmaec") ||
               temSubstr(norm, "manual") || temSubstr(norm, "qualidade") || temSubstr(norm, "4k") ||
               temPalavra(norm, "cor") || temPalavra(norm, "cores") || temSubstr(norm, "azul") || temSubstr(norm, "roxo") ||
               temSubstr(norm, "verde") || temSubstr(norm, "selo")));

  ehComparar = temSubstr(norm, "compar") || temSubstr(norm, " versus ") || temSubstr(norm, " vs ");
  ehDiag = temSubstr(norm, "trava") || temSubstr(norm, "nao abre") || temSubstr(norm, "nao toca") ||
           temSubstr(norm, "sem som") || temSubstr(norm, "cor estranha") || temSubstr(norm, "diagnos") ||
           temSubstr(norm, "buffer") || temSubstr(norm, "tela preta");
  /* O7-04..06: perguntas sobre a REPRODUCAO respondem no palco, com o que a TV
     mediu; "diagnostico", som e cor seguem para o reparo completo. */
  int ehReproducao = temSubstr(norm, "trava") || temSubstr(norm, "nao abre") || temSubstr(norm, "nao toca") ||
                     temSubstr(norm, "buffer") || temSubstr(norm, "tela preta") || temSubstr(norm, "como esta a reproducao") ||
                     temSubstr(norm, "nao iniciou") || temSubstr(norm, "won't play") || temSubstr(norm, "won't start") ||
                     temSubstr(norm, "wont play") || temSubstr(norm, "stutter") || temSubstr(norm, "keeps pausing") ||
                     temSubstr(norm, "how is playback");
  if (temSubstr(norm, "diagnos") || temSubstr(norm, "sem som") || temSubstr(norm, "cor estranha")) ehReproducao = 0;
  ehAbrir = temAlguma(norm, V_ABRIR) &&
            (temSubstr(norm, "central") || temSubstr(norm, "ajuste") || temSubstr(norm, "explorar") ||
             temSubstr(norm, "agenda") || temSubstr(norm, "biblioteca") || temSubstr(norm, "salvos"));

  ehPerguntaNuvio = temSubstr(norm, "como configur") || temSubstr(norm, "como funcion") ||
                    temSubstr(norm, "como uso") || temPalavra(norm, "o que e") ||
                    temSubstr(norm, "o que faz") || temSubstr(norm, "para que serve") ||
                    temSubstr(norm, "vai tocar") || temSubstr(norm, "legenda") ||
                    temSubstr(norm, "debrid") || temSubstr(norm, "trakt") ||
                    temSubstr(norm, "simkl") || temSubstr(norm, "ilha") ||
                    temSubstr(norm, "central de controle") || temSubstr(norm, "addon") ||
                    // A UI traduz as sugestoes (o chip em ingles manda "How do I set
                    // up subtitles?"): o roteador local precisa reconhecer a pergunta
                    // de ajuda tambem em ingles, ou ela cai na busca do catalogo.
                    temSubstr(norm, "how do i") || temSubstr(norm, "how to ") ||
                    temSubstr(norm, "how does") || temSubstr(norm, "set up") ||
                    temSubstr(norm, "setup") || temSubstr(norm, "subtit") ||
                    temSubstr(norm, "what is") || temSubstr(norm, "what does") ||
                    temSubstr(norm, "add-on") || temSubstr(norm, "control center");

  ehInfoFilme = temSubstr(norm, "fala sobre") || temSubstr(norm, "fale sobre") ||
                temSubstr(norm, "conta sobre") || temPalavra(norm, "sobre o que e") || temSubstr(norm, "sinopse") ||
                temSubstr(norm, "quem dirige") || temSubstr(norm, "diretor") ||
                temSubstr(norm, "elenco") || temSubstr(norm, "nota de") ||
                temSubstr(norm, "sobre o filme") || temSubstr(norm, "sobre a serie");

  // V0kx8c/padeP: a pilula "Ver outras fontes" do diagnostico submete este
  // pedido de continuacao. Resolver localmente mantem a transicao limpa
  // (Pensando -> Pronto) mesmo sem servidor — o cartao explica o que acontece
  // quando se troca de fonte e oferece as proximas acoes em vez de devolver
  // a resposta generica de fallback.
  // A pilula submete a frase JA TRADUZIDA (i18n("mostrar outras fontes") —
  // "show other sources" em ingles), entao o casamento cobre a chave canonica
  // PT, a traducao do idioma ativo dobrada para o mesmo ASCII da frase e as
  // variantes EN digitadas a mao ("other sources", caixa livre — norm ja
  // desce para minusculas no dobrarAscii).
  {
    char fontesLoc[SENSE_FRASE_MAX];
    int ehOutrasFontes = temSubstr(norm, "mostrar outras fontes") ||
                         temSubstr(norm, "show other sources") ||
                         temSubstr(norm, "other sources");
    dobrarAscii(txtLoc("mostrar outras fontes"), fontesLoc, sizeof fontesLoc);
    if (!ehOutrasFontes && fontesLoc[0]) ehOutrasFontes = temSubstr(norm, fontesLoc);
    if (ehOutrasFontes) {
      copiarTxt(out->intencao, sizeof out->intencao, "outras_fontes");
      copiarTxt(out->fala, sizeof out->fala,
                txtLoc("Vou conferir as fontes alternativas deste título."));

      SenseBloco *ba = &out->blocos[out->nBlocos++];
      ba->tipo = SENSE_B_ACAO;
      ba->acaoTipo = SENSE_AC_DIAGNOSTICAR;
      copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc("Fontes alternativas"));
      copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, "diagnostico");
      copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo,
                txtLoc("Ao voltar a tocar, escolha outra fonte na lista — o diagnóstico acompanha se a nova também falhar."));

      SenseBloco *bt = &out->blocos[out->nBlocos++];
      bt->tipo = SENSE_B_TEXTO;
      copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc("O que muda"));
      copiarTxt(bt->corpo, sizeof bt->corpo,
                txtLoc("A reserva de reprodução é medida de novo a cada fonte: fontes mais lentas enchem menos e travam antes. Prefira as primeiras da lista, com melhor taxa."));

      adicionarSugestao(out, FT_SENSE_OV_SUG4);
      adicionarSugestao(out, FT_SENSE_OV_SUG5);
      return;
    }
  }

  if (ehLista) {
    static const char *const MARCAS[] = {
      "lista de ", "lista ", "categoria de ", "categoria ", "list of ", "list called "
    };
    char nome[48];
    if (listaDestes) copiarTxt(nome, sizeof nome, txtLoc(SENSE_LISTA_NOME));
    else extrairNomeApos(limpa, norm, origOff, MARCAS, sizeof MARCAS / sizeof *MARCAS,
                        nome, sizeof nome, txtLoc("Favoritos do Sense"));
    copiarTxt(out->intencao, sizeof out->intencao, "criar_lista");
    snprintf(out->fala, sizeof out->fala, txtLoc("Lista '%s' pronta nos seus Salvos."), nome);

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_CRIAR_LISTA;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc("Nova categoria em Salvos"));
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, nome);
    copiarTxt(ba->acaoChave, sizeof ba->acaoChave, nome);

    if ((listaDestes || temSubstr(norm, "esses") || temSubstr(norm, "essas")) && nLastTitulos > 0) {
      for (int i = 0; i < nLastTitulos && ba->nTitulos < SENSE_TITULOS_MAX; i++)
        ba->titulos[ba->nTitulos++] = lastTitulos[i];
    } else {
      ba->nTitulos = buscarNoCatalogo(nome, SENSE_TITULOS_MAX, soFilme, soSerie, 0, ba->titulos);
    }

    if (ba->nTitulos > 0 && out->nBlocos < SENSE_BLOCOS_MAX) {
      SenseBloco *bt = &out->blocos[out->nBlocos++];
      bt->tipo = SENSE_B_TITULOS;
      snprintf(bt->cabecalho, sizeof bt->cabecalho, txtLoc("Títulos incluídos em %s"), nome);
      bt->nTitulos = ba->nTitulos;
      memcpy(bt->titulos, ba->titulos, sizeof bt->titulos[0] * (size_t)ba->nTitulos);
    }
    adicionarSugestao(out, FT_SENSE_OV_SUG3);
    adicionarSugestao(out, FT_SENSE_OV_SUG2);
    return;
  }

  if (ehLembrete) {
    static const char *const MARCAS[] = {
      "de assistir ", "de ver ", "assistir ", "ver ", "sobre ", "lembrete de ", "lembrar de "
    };
    char assunto[80], hhmm[16];
    time_t ini = 0, fim = 0;
    extrairNomeApos(limpa, norm, origOff, MARCAS, 7, assunto, sizeof assunto, txtLoc("Hora do filme"));
    // Remove horarios soltos do nome ("21h", "as 21h", "21:00")
    {
      char *h = strstr(assunto, "21h");
      if (!h) h = strstr(assunto, "às ");
      if (!h) h = strstr(assunto, "as ");
      if (h && h > assunto) {
        *h = 0;
        limparTextoSimples(assunto, assunto, sizeof assunto);
      }
    }
    if (!assunto[0] || !strcmp(assunto, "Algo")) copiarTxt(assunto, sizeof assunto, txtLoc("Sessão de hoje"));
    calcularHorarioLembrete(norm, &ini, &fim, hhmm, sizeof hhmm);

    copiarTxt(out->intencao, sizeof out->intencao, "criar_lembrete");
    snprintf(out->fala, sizeof out->fala, txtLoc("Lembrete marcado para %s: %s."), hhmm, assunto);

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_CRIAR_LEMBRETE;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc("Lembrete agendado"));
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, assunto);
    copiarTxt(ba->acaoValor, sizeof ba->acaoValor, hhmm);
    snprintf(ba->acaoChave, sizeof ba->acaoChave, "%lld", (long long)ini);

    SenseBloco *bf = &out->blocos[out->nBlocos++];
    bf->tipo = SENSE_B_FICHA;
    copiarTxt(bf->cabecalho, sizeof bf->cabecalho, txtLoc("Detalhes do aviso"));
    adicionarFato(bf, txtLoc("Programa"), assunto);
    adicionarFato(bf, txtLoc("Horário"), hhmm);
    adicionarFato(bf, txtLoc("Cartão"), txtLoc("Aparece na tela na hora"));

    adicionarSugestao(out, FT_SENSE_OV_SUG1);
    adicionarSugestao(out, FT_SENSE_OV_SUG4);
    return;
  }

  if (ehFileira) {
    static const char *const MARCAS[] = {
      "fileira de ", "fileira com ", "fileira ", "prateleira de ", "home de "
    };
    char nome[64];
    extrairNomeApos(limpa, norm, origOff, MARCAS, 5, nome, sizeof nome, txtLoc("Seleção do Sense"));
    SenseTitulo daFileira[SENSE_TITULOS_MAX];
    int nFil = 0;
    if ((temSubstr(norm, "esses") || temSubstr(norm, "essas")) && nLastTitulos > 0)
      for (int i = 0; i < nLastTitulos && nFil < SENSE_TITULOS_MAX; i++) daFileira[nFil++] = lastTitulos[i];
    else
      nFil = buscarNoCatalogo(nome, SENSE_TITULOS_MAX, soFilme, soSerie, soCurto, daFileira);
    if (!nFil) { responderVazio(out, 1); return; }   // sem titulos nao ha fileira a publicar
    copiarTxt(out->intencao, sizeof out->intencao, "criar_fileira");
    snprintf(out->fala, sizeof out->fala, txtLoc("Fileira '%s' publicada na sua Tela inicial."), nome);

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_CRIAR_FILEIRA;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc("Fileira na Tela inicial"));
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, nome);
    copiarTxt(ba->acaoChave, sizeof ba->acaoChave, nome);

    ba->nTitulos = nFil;
    memcpy(ba->titulos, daFileira, sizeof daFileira[0] * (size_t)nFil);

    if (ba->nTitulos > 0 && out->nBlocos < SENSE_BLOCOS_MAX) {
      SenseBloco *bt = &out->blocos[out->nBlocos++];
      bt->tipo = SENSE_B_TITULOS;
      snprintf(bt->cabecalho, sizeof bt->cabecalho, txtLoc("Títulos na fileira: %s"), nome);
      bt->nTitulos = ba->nTitulos;
      memcpy(bt->titulos, ba->titulos, sizeof bt->titulos[0] * (size_t)ba->nTitulos);
    }
    adicionarSugestao(out, FT_SENSE_OV_SUG1);
    adicionarSugestao(out, FT_SENSE_OV_SUG5);
    return;
  }

  if (resolverJanela(norm, soFilme, soSerie, out)) return;

  if (!ehAbrir && !ehComparar && !ehInfoFilme && resolverPeloMotor(limpa, norm, soFilme || soSerie, ehReproducao || ehDiag, ehAjuste, out)) return;

  if (ehReproducao && !ehAjuste) {
    construirDiagReproducao(out);
    return;
  }

  if (ehAjuste) {
    char chave[40], val[24], alvo[32];
    resolverChaveAjuste(norm, chave, sizeof chave, val, sizeof val, alvo, sizeof alvo);
    copiarTxt(out->intencao, sizeof out->intencao, "mudar_ajuste");
    copiarTxt(out->fala, sizeof out->fala, txtLoc("Ajustes"));

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_MUDAR_AJUSTE;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc("Ajustes"));
    copiarTxt(ba->acaoChave, sizeof ba->acaoChave, chave);
    copiarTxt(ba->acaoValor, sizeof ba->acaoValor, val);
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, alvo);

    adicionarSugestao(out, FT_SENSE_OV_SUG4);
    adicionarSugestao(out, "Abrir Central de controle");
    return;
  }

  if (ehDiag) {
    VideoStats vs;
    video_stats_vazio(&vs);
    if (video_estatisticas) video_estatisticas(&vs);

    copiarTxt(out->intencao, sizeof out->intencao, "diagnosticar");
    copiarTxt(out->fala, sizeof out->fala, txtLoc("Posso abrir o diagnóstico completo ou testar outra fonte agora."));

    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_DIAGNOSTICAR;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc(FT_SENSE_DIAG_TITULO));
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, "diagnostico");
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, txtLoc("Verifica rede, cache e add-ons e abre o reparo em 6 etapas."));

    SenseBloco *bt = &out->blocos[out->nBlocos++];
    bt->tipo = SENSE_B_TEXTO;
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc("Reserva de reprodução"));
    if (vs.bufferSeg >= 0.0) {
      int seg = (int)(vs.bufferSeg + 0.5);
      snprintf(bt->corpo, sizeof bt->corpo,
               txtLoc("Reserva medida nesta sessão: %d s."), seg);
    } else if (vs.bufferPct >= 0 && vs.bufferPct <= 100) {
      time_t agoraSeg = testeRelogioFn ? (time_t)testeRelogioFn() : time(NULL);
      struct tm tmv;
      int hh = 0, mm = 0;
#if defined(_WIN32)
      if (localtime_s(&tmv, &agoraSeg) == 0) { hh = tmv.tm_hour; mm = tmv.tm_min; }
#else
      if (localtime_r(&agoraSeg, &tmv)) { hh = tmv.tm_hour; mm = tmv.tm_min; }
#endif
      snprintf(bt->corpo, sizeof bt->corpo,
               txtLoc("Sem leitura em segundos nesta TV; faixa EV_BUFFER: %d%% às %02d:%02d."),
               vs.bufferPct, hh, mm);
    } else {
      copiarTxt(bt->corpo, sizeof bt->corpo,
                txtLoc("Sem amostras da reserva nesta sessão."));
    }

    adicionarSugestao(out, FT_SENSE_OV_SUG4);
    adicionarSugestao(out, FT_SENSE_OV_SUG5);
    return;
  }

  if (ehAbrir) {
    const char *alvo = "central";
    const char *rot = txtLoc("Central de controle");
    if (temSubstr(norm, "ajuste") || temSubstr(norm, "config")) { alvo = "ajustes"; rot = txtLoc("Ajustes"); }
    else if (temSubstr(norm, "explorar")) { alvo = "explorar"; rot = txtLoc("Explorar"); }
    else if (temSubstr(norm, "agenda")) { alvo = "agenda"; rot = txtLoc("Agenda"); }
    else if (temSubstr(norm, "biblio") || temSubstr(norm, "salvos")) { alvo = "biblioteca"; rot = txtLoc("Biblioteca"); }

    copiarTxt(out->intencao, sizeof out->intencao, "abrir_central");
    snprintf(out->fala, sizeof out->fala, txtLoc("Abrindo %s."), rot);
    SenseBloco *ba = &out->blocos[out->nBlocos++];
    ba->tipo = SENSE_B_ACAO;
    ba->acaoTipo = SENSE_AC_ABRIR_TELA;
    copiarTxt(ba->cabecalho, sizeof ba->cabecalho, txtLoc("Atalho rápido"));
    copiarTxt(ba->acaoAlvo, sizeof ba->acaoAlvo, alvo);
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, rot);
    return;
  }

  if (ehComparar) {
    const char *quantidade = inicioQuantidadeComparada(norm);
    if (quantidade) {
      size_t corte = (size_t)(quantidade - norm);
      limpa[origOff[corte]] = norm[corte] = 0;
    }
    copiarTxt(out->intencao, sizeof out->intencao, "comparar");
    copiarTxt(out->fala, sizeof out->fala, txtLoc("Comparação lado a lado pelo seu catálogo."));
    SenseBloco *bc = &out->blocos[out->nBlocos++];
    bc->tipo = SENSE_B_COMPARAR;
    copiarTxt(bc->cabecalho, sizeof bc->cabecalho, txtLoc("Comparar opções"));
    SenseTitulo exatos[3], achados[3];
    int sequenciaIncerta = 0;
    int nExatos = buscarTitulosMencionados(norm, 3, soFilme, soSerie, exatos, &sequenciaIncerta);
    int nAchados = 0;
    bc->nTitulos = 0;
    for (int i = 0; i < nExatos && bc->nTitulos < 3; i++)
      bc->titulos[bc->nTitulos++] = exatos[i];
    if (!sequenciaIncerta && nExatos < 3) {
      char complemento[96];
      const char *consultaBusca = limpa;
      int buscarComplemento = 1;
      if (nExatos > 0) {
        buscarComplemento = montarBuscaComplementar(norm, exatos, nExatos, complemento, sizeof complemento);
        consultaBusca = complemento;
      }
      if (buscarComplemento)
        nAchados = buscarNoCatalogoModo(consultaBusca, 3, soFilme, soSerie, 0, achados, 1);
      if (!buscaInfo.nTok) nAchados = 0;
    }
    for (int i = 0; i < nAchados && bc->nTitulos < 3; i++) {
      if (!tituloSenseRepetido(bc->titulos, bc->nTitulos, &achados[i], norm))
        bc->titulos[bc->nTitulos++] = achados[i];
    }
    if (!sequenciaIncerta && bc->nTitulos < 2 && nLastTitulos >= 2) {
      bc->nTitulos = 0;
      for (int i = 0; i < nLastTitulos && i < 3; i++)
        bc->titulos[bc->nTitulos++] = lastTitulos[i];
    }
    if (sequenciaIncerta)
      copiarTxt(out->fala, sizeof out->fala, txtLoc("Não consegui confirmar a sequência pelo catálogo."));
    if (!sequenciaIncerta && bc->nTitulos >= 2) {
      char t0[121], t1[121], corpoMontado[512];
      copiarTxt(t0, sizeof t0, bc->titulos[0].titulo);
      copiarTxt(t1, sizeof t1, bc->titulos[1].titulo);
      // printf conta bytes na precisao de %s. Copie primeiro cada titulo com
      // o mesmo teto, em limite UTF-8, para nao deixar um caractere pela metade.
      snprintf(corpoMontado, sizeof corpoMontado,
               txtLoc("%.120s contra %.120s: veja nota, gênero e resumo para decidir."),
               t0, t1);
      copiarTxt(bc->corpo, sizeof bc->corpo, corpoMontado);
      compararFatos(out, bc);
      adicionarSugestao(out, "Abrir no Comparar");   /* UWCYc: a acao das duas obras */
      return;
    } else {
      copiarTxt(bc->corpo, sizeof bc->corpo, txtLoc("Busque dois títulos ou informe os nomes para comparar."));
    }
    adicionarSugestao(out, FT_SENSE_OV_SUG1);
    adicionarSugestao(out, FT_SENSE_OV_SUG3);
    return;
  }

  if (ehInfoFilme) {
    SenseTitulo tit[2];
    int achou = buscarNoCatalogo(limpa, 2, soFilme, soSerie, 0, tit);
    if (!buscaInfo.nTok) achou = 0;   // «quem dirige?» nao disse qual titulo
    copiarTxt(out->intencao, sizeof out->intencao, "responder_titulo");
    if (achou > 0) {
      snprintf(out->fala, sizeof out->fala, "%s%s%s.", tit[0].titulo,
               tit[0].ano[0] ? " · " : "", tit[0].ano);
      SenseBloco *bf = &out->blocos[out->nBlocos++];
      bf->tipo = SENSE_B_FICHA;
      copiarTxt(bf->cabecalho, sizeof bf->cabecalho, tit[0].titulo);
      copiarTxt(bf->corpo, sizeof bf->corpo, tit[0].sinopse[0] ? tit[0].sinopse : txtLoc("Título disponível no seu catálogo."));
      bf->titulos[0] = tit[0];
      bf->nTitulos = 1;
      adicionarFato(bf, txtLoc("Tipo"), !strcmp(tit[0].tipo, "series") ? txtLoc("Série") : txtLoc("Filme"));
      if (tit[0].ano[0]) adicionarFato(bf, txtLoc("Ano"), tit[0].ano);
      if (tit[0].nota[0]) adicionarFato(bf, txtLoc("Nota"), tit[0].nota);
      if (tit[0].catIndice >= 0 && cat_item) {
        const CatItem *ci = cat_item(tit[0].catIndice);
        if (ci && ci->direcao[0]) adicionarFato(bf, txtLoc("Direção"), ci->direcao);
        if (ci && ci->genero[0]) adicionarFato(bf, txtLoc("Gênero"), ci->genero);
      }

      SenseBloco *bt = &out->blocos[out->nBlocos++];
      bt->tipo = SENSE_B_TITULOS;
      copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc("Abrir agora"));
      bt->titulos[0] = tit[0];
      bt->nTitulos = 1;

      { char t[64], sg[80];
        copiarTxt(t, sizeof t, tit[0].titulo);
        snprintf(sg, sizeof sg, txtLoc("Algo parecido com %s"), t);
        adicionarSugestao(out, sg); }
      adicionarSugestao(out, FT_SENSE_OV_SUG1);
      return;
    }
    copiarTxt(out->fala, sizeof out->fala, txtLoc("Título não encontrado no catálogo atual."));
    SenseBloco *bt = &out->blocos[out->nBlocos++];
    bt->tipo = SENSE_B_TEXTO;
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc("Título não encontrado no catálogo atual"));
    copiarTxt(bt->corpo, sizeof bt->corpo,
              txtLoc("Esse nome não apareceu no catálogo atual. Tente pelo título original ou busque por gênero."));
    adicionarSugestao(out, FT_SENSE_OV_SUG1);
    adicionarSugestao(out, FT_SENSE_OV_SUG2);
    return;
  }

  if (ehPerguntaNuvio) {
    const SenseKbItem *melhor = &SENSE_KB[sizeof SENSE_KB / sizeof *SENSE_KB - 1];
    int melhorPts = 0;
    for (size_t k = 0; k < sizeof SENSE_KB / sizeof *SENSE_KB; k++) {
      int pts = 0;
      for (int w = 0; w < 8 && SENSE_KB[k].chaves[w]; w++)
        if (temSubstr(norm, SENSE_KB[k].chaves[w])) pts++;
      if (pts > melhorPts) { melhorPts = pts; melhor = &SENSE_KB[k]; }
    }
    if (!melhorPts) { responderVazio(out, 0); return; }   // duvida que os textos nao cobrem
    copiarTxt(out->intencao, sizeof out->intencao, "responder_nuvio");
    copiarTxt(out->fala, sizeof out->fala, txtLoc(melhor->titulo));

    SenseBloco *bt = &out->blocos[out->nBlocos++];
    bt->tipo = SENSE_B_TEXTO;
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc(melhor->titulo));
    copiarTxt(bt->corpo, sizeof bt->corpo, txtLoc(melhor->corpo));

    SenseBloco *bf = &out->blocos[out->nBlocos++];
    bf->tipo = SENSE_B_FICHA;
    copiarTxt(bf->cabecalho, sizeof bf->cabecalho, txtLoc("Resumo prático"));
    for (int f = 0; f < 4 && melhor->fatos[f][0]; f++)
      adicionarFato(bf, txtLoc(melhor->fatos[f][0]), txtLoc(melhor->fatos[f][1]));

    for (int s = 0; s < 3 && melhor->sug[s]; s++)
      adicionarSugestao(out, melhor->sug[s]);
    return;
  }

  // Fallback padrao: busca inteligente no catalogo
  copiarTxt(out->intencao, sizeof out->intencao, "buscar");
  SenseBloco *bt = &out->blocos[out->nBlocos++];
  bt->tipo = SENSE_B_TITULOS;
  copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc("Sugestões no seu catálogo"));
  int sequencia = !soSerie && !soCurto ? buscarSequenciaDireta(norm, bt->titulos) : 0;
  if (sequencia == SEQUENCIA_INCERTA) {
    bt->tipo = SENSE_B_TEXTO;
    copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc("Nenhum título correspondente no catálogo agora."));
    copiarTxt(out->fala, sizeof out->fala, txtLoc("Não consegui confirmar a sequência pelo catálogo."));
    return;
  }
  bt->nTitulos = sequencia;
  if (!bt->nTitulos)
    bt->nTitulos = buscarNoCatalogo(limpa, SENSE_TITULOS_MAX, soFilme, soSerie, soCurto, bt->titulos);
  int temFiltro = soFilme || soSerie || soCurto || buscaInfo.nExcl || buscaInfo.genero;
  if (bt->nTitulos > 0) {
    /* IDRAT/U6h8j/a0fJs1: a fala resume o pedido («3 títulos curtos, sem
       terror»); a ilha leva ate a virgula e o overlay usa como manchete. */
    const char *semG = generoNegadoDaFrase(norm);
    char base[96];
    if (soCurto) snprintf(base, sizeof base, txtLoc(bt->nTitulos == 1 ? "%d título curto" : "%d títulos curtos"), bt->nTitulos);
    else snprintf(base, sizeof base, txtLoc(bt->nTitulos == 1 ? "%d título" : "%d títulos"), bt->nTitulos);
    if (semG) snprintf(out->fala, sizeof out->fala, txtLoc("%s, sem %s"), base, txtLoc(semG));
    else if (soCurto) copiarTxt(out->fala, sizeof out->fala, base);
    else snprintf(out->fala, sizeof out->fala, txtLoc("%d opções encontradas para \"%s\"."), bt->nTitulos, limpa);
    if (soCurto || semG) copiarTxt(bt->cabecalho, sizeof bt->cabecalho, out->fala);
    adicionarSugestao(out, SENSE_LISTA_CHIP);
    adicionarSugestao(out, "Criar fileira na Home com esses");
    adicionarSugestao(out, "Comparar opções");
  } else {
    out->nBlocos = 0;
    // Um nome curto que nao existe no catalogo foi entendido; uma frase longa ou pergunta, nao.
    int entendeu = temFiltro || (buscaInfo.nTok > 0 && buscaInfo.nTok < 3 && !strchr(limpa, '?'));
    responderVazio(out, entendeu);
  }
}

// -------------------------------------------------- JSON response parser -----
static void enriquecerTituloDoCatalogo(SenseTitulo *st) {
  if (!st || !cat_indice_por_imdb || !cat_copiar_item) return;
  if (st->imdb[0]) {
    int idx = cat_indice_por_imdb(st->imdb);
    if (idx >= 0) {
      CatItem ci;
      if (cat_copiar_item(idx, &ci)) {
        st->catIndice = idx;
        if (!st->poster[0]) copiarTxt(st->poster, sizeof st->poster, ci.poster);
        if (!st->backdrop[0]) copiarTxt(st->backdrop, sizeof st->backdrop, ci.backdrop);
        if (!st->sinopse[0]) copiarTxt(st->sinopse, sizeof st->sinopse, ci.sinopse);
        return;
      }
    }
  }
  st->catIndice = -1;
}

static void lerArrayItens(const char *obj, const char *fimObj, SenseTitulo *dst, int *nOut, int max) {
  const char *arr = js_array(obj, fimObj, "itens");
  *nOut = 0;
  if (!arr) return;
  while (arr && *nOut < max) {
    const char *f = js_fim(arr);
    if (!f) break;
    SenseTitulo *t = &dst[*nOut];
    memset(t, 0, sizeof *t);
    t->catIndice = -1;
    js_texto(arr, f, "imdb", t->imdb, sizeof t->imdb);
    if (!t->imdb[0]) {
      long tm = (long)js_num(arr, f, "tmdb", 0);
      if (tm > 0) snprintf(t->imdb, sizeof t->imdb, "tmdb:%ld", tm);
    }
    js_texto(arr, f, "tipo", t->tipo, sizeof t->tipo);
    if (!t->tipo[0]) copiarTxt(t->tipo, sizeof t->tipo, "movie");
    js_texto(arr, f, "titulo", t->titulo, sizeof t->titulo);
    int ano = js_int(arr, f, "ano", 0);
    if (ano > 1900 && ano < 2100) snprintf(t->ano, sizeof t->ano, "%d", ano);
    int nota = js_int(arr, f, "nota", 0);
    if (nota > 0) snprintf(t->nota, sizeof t->nota, "%d%%", nota);
    js_texto(arr, f, "poster", t->poster, sizeof t->poster);
    js_texto(arr, f, "sinopse", t->sinopse, sizeof t->sinopse);
    int permitido = 1;
    enriquecerTituloDoCatalogo(t);
    if (t->catIndice >= 0 && cat_copiar_item) {
      CatItem ci;
      if (cat_copiar_item(t->catIndice, &ci) && !itemSeguroParaPerfil(&ci))
        permitido = 0;
    }
    if (permitido && t->titulo[0]) (*nOut)++;
    arr = js_prox(f);
  }
}

int senseacao_parsear_resposta(const char *json, size_t len, SenseResposta *out) {
  const char *fim, *b, *s;
  char tit[120], sub[160];
  (void)len;
  if (!json || !out) return 0;
  memset(out, 0, sizeof *out);
  fim = js_fim(json);
  if (!fim) return 0;

  if (!js_texto(json, fim, "intencao", out->intencao, sizeof out->intencao)) return 0;
  tit[0] = 0; sub[0] = 0;
  js_texto(json, fim, "titulo", tit, sizeof tit);
  js_texto(json, fim, "subtitulo", sub, sizeof sub);
  if (tit[0] && sub[0]) snprintf(out->fala, sizeof out->fala, "%.110s — %.150s", tit, sub);
  else copiarTxt(out->fala, sizeof out->fala, tit[0] ? tit : sub);

  b = js_array(json, fim, "blocos");
  while (b && out->nBlocos < SENSE_BLOCOS_MAX) {
    const char *bf = js_fim(b);
    char tipo[24] = "";
    SenseBloco *bl = &out->blocos[out->nBlocos];
    if (!bf) break;
    memset(bl, 0, sizeof *bl);
    if (js_texto(b, bf, "tipo", tipo, sizeof tipo)) {
      if (!strcmp(tipo, "texto")) {
        bl->tipo = SENSE_B_TEXTO;
        js_texto(b, bf, "titulo", bl->cabecalho, sizeof bl->cabecalho);
        js_texto(b, bf, "corpo", bl->corpo, sizeof bl->corpo);
        if (bl->corpo[0]) out->nBlocos++;
      } else if (!strcmp(tipo, "ficha")) {
        bl->tipo = SENSE_B_FICHA;
        js_texto(b, bf, "titulo", bl->cabecalho, sizeof bl->cabecalho);
        js_texto(b, bf, "sinopse", bl->corpo, sizeof bl->corpo);
        int ano = js_int(b, bf, "ano", 0);
        if (ano > 1900) {
          char ys[12];
          snprintf(ys, sizeof ys, "%d", ano);
          adicionarFato(bl, "Ano", ys);
        }
        const char *fa = js_array(b, bf, "fatos");
        while (fa && bl->nFatos < SENSE_FATOS_MAX) {
          const char *ff = js_fim(fa);
          char fk[48] = "", fv[96] = "";
          if (!ff) break;
          if (js_texto(fa, ff, "k", fk, sizeof fk) && js_texto(fa, ff, "v", fv, sizeof fv))
            adicionarFato(bl, fk, fv);
          fa = js_prox(ff);
        }
        lerArrayItens(b, bf, bl->titulos, &bl->nTitulos, 2);
        if (bl->cabecalho[0] || bl->nFatos > 0 || bl->corpo[0]) out->nBlocos++;
      } else if (!strcmp(tipo, "titulos")) {
        bl->tipo = SENSE_B_TITULOS;
        js_texto(b, bf, "titulo", bl->cabecalho, sizeof bl->cabecalho);
        js_texto(b, bf, "motivo", bl->corpo, sizeof bl->corpo);
        lerArrayItens(b, bf, bl->titulos, &bl->nTitulos, SENSE_TITULOS_MAX);
        if (bl->nTitulos > 0) out->nBlocos++;
      } else if (!strcmp(tipo, "comparar")) {
        bl->tipo = SENSE_B_COMPARAR;
        js_texto(b, bf, "titulo", bl->cabecalho, sizeof bl->cabecalho);
        js_texto(b, bf, "veredito", bl->corpo, sizeof bl->corpo);
        lerArrayItens(b, bf, bl->titulos, &bl->nTitulos, 3);
        if (bl->nTitulos >= 2) out->nBlocos++;
      } else if (!strcmp(tipo, "acao")) {
        char subtipo[24] = "";
        bl->tipo = SENSE_B_ACAO;
        js_texto(b, bf, "subtipo", subtipo, sizeof subtipo);
        if (!strcmp(subtipo, "lista")) bl->acaoTipo = SENSE_AC_CRIAR_LISTA;
        else if (!strcmp(subtipo, "lembrete")) bl->acaoTipo = SENSE_AC_CRIAR_LEMBRETE;
        else if (!strcmp(subtipo, "fileira")) bl->acaoTipo = SENSE_AC_CRIAR_FILEIRA;
        else if (!strcmp(subtipo, "ajuste")) bl->acaoTipo = SENSE_AC_MUDAR_AJUSTE;
        else if (!strcmp(subtipo, "diagnostico")) bl->acaoTipo = SENSE_AC_DIAGNOSTICAR;
        else if (!strcmp(subtipo, "central")) bl->acaoTipo = SENSE_AC_ABRIR_TELA;

        js_texto(b, bf, "nome", bl->acaoAlvo, sizeof bl->acaoAlvo);
        if (!strcmp(subtipo, "lembrete")) {
          js_texto(b, bf, "assunto", bl->acaoAlvo, sizeof bl->acaoAlvo);
          js_texto(b, bf, "horario", bl->acaoValor, sizeof bl->acaoValor);
        } else if (!strcmp(subtipo, "ajuste")) {
          js_texto(b, bf, "chave_ajuste", bl->acaoChave, sizeof bl->acaoChave);
          if (!strcmp(bl->acaoChave, SENSE_CHAVE_MOTOR)) bl->acaoChave[0] = 0;   // so esta TV fala com o motor
          js_texto(b, bf, "valor", bl->acaoValor, sizeof bl->acaoValor);
        } else {
          js_texto(b, bf, "nome", bl->acaoChave, sizeof bl->acaoChave);
        }
        lerArrayItens(b, bf, bl->titulos, &bl->nTitulos, SENSE_TITULOS_MAX);
        if (bl->acaoTipo != SENSE_AC_NENHUMA) out->nBlocos++;
      }
    }
    b = js_prox(bf);
  }

  s = js_array(json, fim, "sugestoes");
  while (s && out->nSugestoes < SENSE_SUGESTOES_MAX) {
    const char *sf = js_fim(s);
    char txt[80] = "";
    if (!sf) break;
    if (js_cadeia(s, txt, sizeof txt) && txt[0]) adicionarSugestao(out, txt);
    s = js_prox(sf);
  }

  return out->nBlocos > 0;
}

// -------------------------------------------- execucao imediata + Desfazer ----
static int blocoTravadoParaMutacao(SenseAcaoTipo t) {
  int p = perfis_ativo ? perfis_ativo() : 1;
  int trav = (perfil_ajustes_travados && perfil_ajustes_travados(p)) ? 1 : 0;
  int kids = (perfil_infantil_ativo && perfil_infantil_ativo()) ? 1 : 0;
  int seg = (seguro_perfil_ativo && seguro_perfil_ativo()) ? 1 : 0;
  if (t == SENSE_AC_MUDAR_AJUSTE) return trav || kids;
  if (t == SENSE_AC_REGRAS) return trav || kids || seg;
  if (t == SENSE_AC_CRIAR_FILEIRA || t == SENSE_AC_CRIAR_LISTA || t == SENSE_AC_MIX)
    return trav || seg;
  return 0;
}

static void pecaTitulo(const PecaItem *i, SenseTitulo *t);
static void pecaFileiraFeita(SenseResposta *r, const char *chave);
static void pecaBotao(PecaResposta *p, int acao, const char *rot, const char *icone);
int senseacao_executar_acao(SenseResposta *resp) {
  SenseBloco *ba = NULL;
  if (!resp) return 0;
  for (int i = 0; i < resp->nBlocos; i++) {
    if (resp->blocos[i].tipo == SENSE_B_ACAO) { ba = &resp->blocos[i]; break; }
  }
  if (!ba || ba->acaoTipo == SENSE_AC_NENHUMA ||
      ba->acaoTipo == SENSE_AC_RETOMAR_ADDON ||
      ba->acaoTipo == SENSE_AC_AVALIAR_TV ||
      ba->acaoTipo == SENSE_AC_REGRAS ||
      ba->acaoExecutada || ba->acaoBloqueada)
    return 0;

  if (blocoTravadoParaMutacao(ba->acaoTipo)) {
    ba->acaoBloqueada = 1;
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, txtLoc(FT_SENSE_OV_BLOQUEADO));
    return 0;
  }

  if (ba->acaoTipo == SENSE_AC_DIAGNOSTICAR) {
    copiarTxt(navPendente, sizeof navPendente, "diagnostico");
    ba->acaoExecutada = 1;
    return 1;
  }
  if (ba->acaoTipo == SENSE_AC_ABRIR_TELA) {
    copiarTxt(navPendente, sizeof navPendente, ba->acaoAlvo[0] ? ba->acaoAlvo : "central");
    ba->acaoExecutada = 1;
    return 1;
  }

  memset(&undoAtual, 0, sizeof undoAtual);
  undoAtual.geracao = resp->geracao;
  undoAtual.tipo = ba->acaoTipo;
  undoAtual.perfil = perfis_ativo ? perfis_ativo() : 0;
  undoAtual.sessao = nv_perfil_sessao_ler();

  if (ba->acaoTipo == SENSE_AC_CRIAR_LISTA) {
    const char *nome = ba->acaoAlvo[0] ? ba->acaoAlvo : "Sense";
    int existeAntes = 0;
    if (sorg_n_categorias && sorg_categoria_id && sorg_categoria_nome_id) {
      int nc = sorg_n_categorias();
      for (int i = 0; i < nc; i++) {
        int id = sorg_categoria_id(i);
        const char *nm = sorg_categoria_nome_id(id);
        if (nm && !strcasecmp(nm, nome)) { existeAntes = id; break; }
      }
    }
    int cid = sorg_criar_categoria ? sorg_criar_categoria(nome) : 0;
    if (cid <= 0) return 0;

    undoAtual.ativa = 1;
    undoAtual.catId = existeAntes ? 0 : cid;

    // Adiciona titulos do bloco (ou do contexto recente) a lista criada
    SenseTitulo cands[SENSE_UNDO_ITEMS];
    int nC = 0;
    for (int i = 0; i < ba->nTitulos && nC < SENSE_UNDO_ITEMS; i++)
      cands[nC++] = ba->titulos[i];
    if (nC == 0) {
      for (int b = 0; b < resp->nBlocos && nC < SENSE_UNDO_ITEMS; b++) {
        if (resp->blocos[b].tipo == SENSE_B_TITULOS)
          for (int i = 0; i < resp->blocos[b].nTitulos && nC < SENSE_UNDO_ITEMS; i++)
            cands[nC++] = resp->blocos[b].titulos[i];
      }
    }

    int addCount = 0;
    for (int i = 0; i < nC && undoAtual.nSalvos < SENSE_UNDO_ITEMS; i++) {
      CatItem ci;
      memset(&ci, 0, sizeof ci);
      if (copiarTituloConfirmado(&cands[i], &ci)) {
        // usa item completo do catalogo
      } else if (cands[i].imdb[0] && cands[i].titulo[0]) {
        memset(&ci, 0, sizeof ci);
        copiarTxt(ci.imdb, sizeof ci.imdb, cands[i].imdb);
        copiarTxt(ci.tipo, sizeof ci.tipo, cands[i].tipo[0] ? cands[i].tipo : "movie");
        copiarTxt(ci.titulo, sizeof ci.titulo, cands[i].titulo);
        copiarTxt(ci.poster, sizeof ci.poster, cands[i].poster);
      } else {
        continue;
      }

      // Salvos guarda uma linha por id base: com outra obra de mesmo id ja salva
      // (filme x serie, anime x filme), confirmar moveria e contaria a dela. Fica
      // onde esta: sem gesto, sem mover, sem contar e sem Desfazer.
      if (linhaSalvaOutraObra(ci.imdb, ci.tipo)) continue;
      int eraS = salvos_tem ? salvos_tem(ci.imdb) : 0;
      int prevCat = sorg_categoria_de ? sorg_categoria_de(ci.imdb) : 0;
      if (salvos_definir) salvos_definir(&ci, 1);
      if (sorg_mover) sorg_mover(ci.imdb, cid);
      copiarTxt(undoAtual.salvos[undoAtual.nSalvos].imdb,
                sizeof undoAtual.salvos[0].imdb, ci.imdb);
      copiarTxt(undoAtual.salvos[undoAtual.nSalvos].titulo,
                sizeof undoAtual.salvos[0].titulo, ci.titulo);
      copiarTxt(undoAtual.salvos[undoAtual.nSalvos].tipo,
                sizeof undoAtual.salvos[0].tipo, ci.tipo[0] ? ci.tipo : "movie");
      undoAtual.salvos[undoAtual.nSalvos].eraSalvo = eraS;
      undoAtual.salvos[undoAtual.nSalvos].prevCatId = prevCat;
      undoAtual.salvos[undoAtual.nSalvos].catAplicada = cid;
      undoAtual.nSalvos++;
      addCount++;
    }

    ba->acaoExecutada = 1;
    if (addCount > 0)
      snprintf(ba->acaoResumo, sizeof ba->acaoResumo,
               txtLoc("Categoria '%s' ativa com %d títulos."), nome, addCount);
    else
      snprintf(ba->acaoResumo, sizeof ba->acaoResumo,
               txtLoc("Categoria '%s' criada em Salvos."), nome);
    resp->temUndo = 1;
    resp->undoDisponivel = 1;
    resp->undoDesfeito = 0;
    copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
    return 1;
  }

  if (ba->acaoTipo == SENSE_AC_CRIAR_LEMBRETE) {
    const char *titulo = ba->acaoAlvo[0] ? ba->acaoAlvo : "Sessao Sense";
    char hhmm[16], tituloCurto[91], horaCurta[13], resumoMontado[512];
    time_t ini = 0, fim = 0;
    if (ba->acaoChave[0] && isdigit((unsigned char)ba->acaoChave[0])) {
      ini = (time_t)strtoll(ba->acaoChave, NULL, 10);
      fim = ini + 3600;
      copiarTxt(hhmm, sizeof hhmm, ba->acaoValor[0] ? ba->acaoValor : "21:00");
    } else {
      char normH[64];
      dobrarAscii(ba->acaoValor, normH, sizeof normH);
      calcularHorarioLembrete(normH, &ini, &fim, hhmm, sizeof hhmm);
    }

    copiarTxt(undoAtual.lemCanal, sizeof undoAtual.lemCanal, "sense_usr");
    copiarTxt(undoAtual.lemNome, sizeof undoAtual.lemNome, "Nuvio Sense");
    copiarTxt(undoAtual.lemTitulo, sizeof undoAtual.lemTitulo, titulo);
    undoAtual.lemIni = ini;
    undoAtual.lemFim = fim;

    int ok = lembrete_alternar("sense_usr", "Nuvio Sense", titulo, "", ini, fim);
    if (ok < 0) return 0;
    // Se ja existia identico e alternou para desligado, alterna mais uma vez para ligar
    if (ok == 0) {
      ok = lembrete_alternar("sense_usr", "Nuvio Sense", titulo, "", ini, fim);
      if (ok != 1) return 0;
    }

    if (ba->nTitulos > 0 && ba->titulos[0].imdb[0] &&
        agenda_pode_lembrar && agenda_lembrete && agenda_alternar_lembrete &&
        agenda_pode_lembrar(ba->titulos[0].imdb) && !agenda_lembrete(ba->titulos[0].imdb)) {
      if (agenda_alternar_lembrete(ba->titulos[0].imdb)) {
        copiarTxt(undoAtual.agendaImdb, sizeof undoAtual.agendaImdb, ba->titulos[0].imdb);
        undoAtual.agendaAlternou = 1;
      }
    }

    undoAtual.ativa = 1;
    ba->acaoExecutada = 1;
    copiarTxt(tituloCurto, sizeof tituloCurto, titulo);
    copiarTxt(horaCurta, sizeof horaCurta, hhmm);
    snprintf(resumoMontado, sizeof resumoMontado,
             txtLoc("Lembrete '%.90s' marcado para %.12s."), tituloCurto, horaCurta);
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, resumoMontado);
    if (glem_aviso_curto) glem_aviso_curto(ba->acaoResumo);

    resp->temUndo = 1;
    resp->undoDisponivel = 1;
    resp->undoDesfeito = 0;
    copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
    return 1;
  }

  if (ba->acaoTipo == SENSE_AC_CRIAR_FILEIRA) {
    const char *nome = ba->acaoAlvo[0] ? ba->acaoAlvo : i18n("Seleção do Sense");
    char nomeCurto[91], resumoMontado[512];
    FarolUsrItem items[FAROL_USR_FIL_ITENS];
    int ni = 0;
    memset(items, 0, sizeof items);

    // A fileira de um pedido sobre pessoa e so o que ele trouxe: nada do catalogo completa a conta.
    int daPeca = resp->peca.tipo == PCT_FILEIRA;
    for (int i = 0; daPeca && i < resp->peca.nItens && ni < FAROL_USR_FIL_ITENS; i++) {
      SenseTitulo t;
      pecaTitulo(&resp->peca.item[i], &t);
      copiarTxt(items[ni].imdb, sizeof items[0].imdb, t.imdb);
      copiarTxt(items[ni].tipo, sizeof items[0].tipo, t.tipo);
      copiarTxt(items[ni].titulo, sizeof items[0].titulo, t.titulo);
      copiarTxt(items[ni].poster, sizeof items[0].poster, t.poster);
      copiarTxt(items[ni].backdrop, sizeof items[0].backdrop, t.backdrop);
      ni++;
    }
    for (int i = 0; !daPeca && i < ba->nTitulos && ni < FAROL_USR_FIL_ITENS; i++) {
      if (!ba->titulos[i].imdb[0] || !ba->titulos[i].titulo[0]) continue;
      copiarTxt(items[ni].imdb, sizeof items[0].imdb, ba->titulos[i].imdb);
      copiarTxt(items[ni].tipo, sizeof items[0].tipo, ba->titulos[i].tipo[0] ? ba->titulos[i].tipo : "movie");
      copiarTxt(items[ni].titulo, sizeof items[0].titulo, ba->titulos[i].titulo);
      copiarTxt(items[ni].poster, sizeof items[0].poster, ba->titulos[i].poster);
      copiarTxt(items[ni].backdrop, sizeof items[0].backdrop, ba->titulos[i].backdrop);
      ni++;
    }
    if (ni < 4 && !daPeca) {
      SenseTitulo extra[FAROL_USR_FIL_ITENS];
      int ne = buscarNoCatalogo(nome, FAROL_USR_FIL_ITENS, 0, 0, 0, extra);
      for (int i = 0; i < ne && ni < FAROL_USR_FIL_ITENS; i++) {
        int dup = 0;
        for (int k = 0; k < ni; k++)
          if (!strcmp(items[k].imdb, extra[i].imdb)) { dup = 1; break; }
        if (dup) continue;
        copiarTxt(items[ni].imdb, sizeof items[0].imdb, extra[i].imdb);
        copiarTxt(items[ni].tipo, sizeof items[0].tipo, extra[i].tipo);
        copiarTxt(items[ni].titulo, sizeof items[0].titulo, extra[i].titulo);
        copiarTxt(items[ni].poster, sizeof items[0].poster, extra[i].poster);
        copiarTxt(items[ni].backdrop, sizeof items[0].backdrop, extra[i].backdrop);
        ni++;
      }
    }

    if (ni < 1 || !farol_fileira_usuario_criar) return 0;
    char chave[32] = "";
    if (!farol_fileira_usuario_criar(nome, items, ni, chave, sizeof chave)) return 0;
    if (home_fm1_iniciar) home_fm1_iniciar(chave);   /* F-M1 na Home */

    undoAtual.ativa = 1;
    copiarTxt(undoAtual.fileiraChave, sizeof undoAtual.fileiraChave, chave);
    pecaFileiraFeita(resp, chave);
    ba->acaoExecutada = 1;
    copiarTxt(ba->acaoUndoId, sizeof ba->acaoUndoId, chave);
    copiarTxt(nomeCurto, sizeof nomeCurto, nome);
    snprintf(resumoMontado, sizeof resumoMontado,
             txtLoc("Fileira '%.90s' fixada na Tela inicial (%d títulos)."), nomeCurto, ni);
    copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, resumoMontado);
    resp->temUndo = 1;
    resp->undoDisponivel = 1;
    resp->undoDesfeito = 0;
    copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
    return 1;
  }

  if (ba->acaoTipo == SENSE_AC_MUDAR_AJUSTE) {
    const char *chave = ba->acaoChave;
    if (!strcmp(chave, SENSE_CHAVE_MOTOR)) {
      int op, de, para;
      if (sscanf(ba->acaoValor, "%d %d %d", &op, &de, &para) != 3 || !ajustes_sense_mudar || !ajustes_sense_mudar(op, de, para, 0)) {
        copiarTxt(ba->acaoResumo, sizeof ba->acaoResumo, txtLoc("Não foi possível agora. Tente novamente."));
        return 0;
      }
      undoAtual.ajMotor = 1; undoAtual.ajOp = op; undoAtual.ajDe = de; undoAtual.ajPara = para;
      undoAtual.ativa = 1;
      ba->acaoExecutada = 1;
      resp->temUndo = resp->undoDisponivel = 1;
      resp->undoDesfeito = 0;
      copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
      return 1;
    }
    if (!chave[0] || !ajustes_rapido_op) return 0;
    int op = ajustes_rapido_op(chave);
    if (op < 0) return 0;

    undoAtual.ajOp = op;
    copiarTxt(undoAtual.ajChave, sizeof undoAtual.ajChave, chave);

    if (op == AJ_RAPIDO_COR) {
      int prevIdx = ajustes_rapido_cor_atual ? ajustes_rapido_cor_atual() : 0;
      int prevTema = ajustes_rapido_cor_retrato && ajustes_rapido_cor_restaurar
        ? ajustes_rapido_cor_retrato() : prevIdx;
      int nc = ajustes_rapido_cor_n ? ajustes_rapido_cor_n() : 0;
      int alvoIdx = (prevIdx + 1 < nc) ? prevIdx + 1 : 0;
      if (ba->acaoAlvo[0] && ajustes_rapido_cor_nome && nc > 0) {
        char normA[32];
        dobrarAscii(ba->acaoAlvo, normA, sizeof normA);
        for (int i = 0; i < nc; i++) {
          char ncNom[48];
          dobrarAscii(ajustes_rapido_cor_nome(i), ncNom, sizeof ncNom);
          if (strstr(ncNom, normA)) { alvoIdx = i; break; }
        }
      }
      if (!ajustes_rapido_cor_definir || !ajustes_rapido_cor_definir(alvoIdx)) return 0;
      undoAtual.ativa = 1;
      undoAtual.ajPrevTema = prevTema;
      ba->acaoExecutada = 1;
      snprintf(ba->acaoResumo, sizeof ba->acaoResumo, txtLoc("Cor alterada para %s."),
               txtLoc(ajustes_rapido_cor_nome ? ajustes_rapido_cor_nome(alvoIdx) : "nova cor"));
    } else {
      const char *rot = ajustes_rapido_rotulo ? ajustes_rapido_rotulo(op) : chave;
      int lig = ajustes_rapido_ligado ? ajustes_rapido_ligado(op) : -1;
      int querDesligar = temSubstr(ba->acaoValor, "deslig");
      int precisaMudar = lig < 0 || lig != !querDesligar;
      int passos = precisaMudar && ajustes_rapido_passo && ajustes_rapido_passo(op, 1) > 0;
      if (precisaMudar && !passos) return 0;
      if (passos > 0) {
        undoAtual.ativa = 1;
        undoAtual.ajPassosAplicados = passos;
      }
      ba->acaoExecutada = 1;
      const char *valNow = ajustes_rapido_valor ? ajustes_rapido_valor(op) : "";
      snprintf(ba->acaoResumo, sizeof ba->acaoResumo, "%s: %s.", txtLoc(rot ? rot : chave), txtLoc(valNow ? valNow : "Atualizado"));
      resp->temUndo = passos > 0;
      resp->undoDisponivel = passos > 0;
      resp->undoDesfeito = 0;
      copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
      return 1;
    }

    resp->temUndo = undoAtual.ativa;
    resp->undoDisponivel = undoAtual.ativa;
    resp->undoDesfeito = 0;
    copiarTxt(resp->undoResumo, sizeof resp->undoResumo, ba->acaoResumo);
    return 1;
  }

  return 0;
}

int senseacao_desfazer(void) {
  int rev = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  SenseUndoState u;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!undoAtual.ativa || undoAtual.perfil != pNow || undoAtual.sessao != gNow) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  u = undoAtual;
  pthread_mutex_unlock(&trava);

  if (blocoTravadoParaMutacao(u.tipo)) return 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!undoAtual.ativa || undoAtual.geracao != u.geracao ||
      undoAtual.perfil != pNow || undoAtual.sessao != gNow) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  u = undoAtual;
  undoAtual.ativa = 0;
  pthread_mutex_unlock(&trava);

  if (u.tipo == SENSE_AC_CRIAR_LISTA) {
    for (int i = 0; i < u.nSalvos; i++) {
      if (!linhaAindaDoSense(u.salvos[i].imdb, u.salvos[i].tipo, u.salvos[i].catAplicada))
        continue;
      if (sorg_mover) sorg_mover(u.salvos[i].imdb, u.salvos[i].prevCatId);
      if (!u.salvos[i].eraSalvo && salvos_definir) {
        CatItem ci;
        memset(&ci, 0, sizeof ci);
        copiarTxt(ci.imdb, sizeof ci.imdb, u.salvos[i].imdb);
        copiarTxt(ci.tipo, sizeof ci.tipo, u.salvos[i].tipo);
        copiarTxt(ci.titulo, sizeof ci.titulo, u.salvos[i].titulo);
        salvos_definir(&ci, 0);
      }
    }
    if (u.catId > 0 && sorg_excluir_categoria) sorg_excluir_categoria(u.catId);
    rev = 1;
  } else if (u.tipo == SENSE_AC_CRIAR_LEMBRETE) {
    if (lembrete_achar(u.lemCanal, u.lemIni, u.lemTitulo) >= 0)
      lembrete_alternar(u.lemCanal, u.lemNome, u.lemTitulo, "", u.lemIni, u.lemFim);
    if (u.agendaAlternou && u.agendaImdb[0] && agenda_alternar_lembrete &&
        agenda_lembrete && agenda_lembrete(u.agendaImdb))
      agenda_alternar_lembrete(u.agendaImdb);
    rev = 1;
  } else if (u.tipo == SENSE_AC_CRIAR_FILEIRA || u.tipo == SENSE_AC_MIX) {
    if (u.fileiraChave[0] && farol_fileira_usuario_remover)
      rev = farol_fileira_usuario_remover(u.fileiraChave);
    if (!rev) {
      pthread_mutex_lock(&trava);
      sincronizarSessaoSemTrava(pNow, gNow);
      if (!undoAtual.ativa && respAtual.geracao == u.geracao && nv_perfil_sessao_atual(gNow)) {
        undoAtual = u;
        copiarTxt(respAtual.fala, sizeof respAtual.fala, txtLoc(FT_SENSE_FALHA_GRAVAR));
      }
      pthread_mutex_unlock(&trava);
      return 0;
    }
    if (u.tipo == SENSE_AC_MIX) {
      pthread_mutex_lock(&trava);
      sincronizarSessaoSemTrava(pNow, gNow);
      if (mixAtivo && !strcmp(mixChaveFixada, u.fileiraChave)) {
        mixFixado = 0;
        mixChaveFixada[0] = 0;
        copiarTxt(mixStatusMsg, sizeof mixStatusMsg, txtLoc(FT_SENSE_OV_DESFEITO));
        geracaoAtual++;
        preencherPaginaMix(&mixRes, 0, mixStatusMsg, paginaAtual, mixReshuffled, &respAtual);
        respAtual.geracao = geracaoAtual;
        respAtual.temUndo = 1;
        respAtual.undoDisponivel = 0;
        respAtual.undoDesfeito = 1;
        estadoAtual = SENSE_EST_PRONTO;
      }
      pthread_mutex_unlock(&trava);
    }
  } else if (u.tipo == SENSE_AC_MUDAR_AJUSTE) {
    if (u.ajMotor) rev = ajustes_sense_mudar && ajustes_sense_mudar(u.ajOp, u.ajPara, u.ajDe, 1);   // mudado a mao depois: nao desfaz
    else if (u.ajOp == AJ_RAPIDO_COR) {
      if (u.ajPrevTema >= 0) {
        if (ajustes_rapido_cor_retrato && ajustes_rapido_cor_restaurar)
          rev = ajustes_rapido_cor_restaurar(u.ajPrevTema);
        else if (ajustes_rapido_cor_definir)
          rev = ajustes_rapido_cor_definir(u.ajPrevTema);
      }
    } else if (u.ajPassosAplicados > 0 && ajustes_rapido_passo) {
      for (int k = 0; k < u.ajPassosAplicados; k++)
        ajustes_rapido_passo(u.ajOp, -1);
      rev = 1;
    }
  } else if (u.tipo == SENSE_AC_SOFA || u.tipo == SENSE_AC_FAMILIA) {
    uint64_t pSess = perfis_sessao_geracao ? perfis_sessao_geracao() : gNow;
    if (sensesofa_definir && sensesofa_definir(pSess, u.sofaPrevMask, u.sofaPrevFam)) {
      if (farol_gosto_atualizado) farol_gosto_atualizado();
      rev = 1;
    }
  } else if (u.tipo == SENSE_AC_REGRAS) {
    uint64_t pSess = perfis_sessao_geracao ? perfis_sessao_geracao() : gNow;
    if (senseregras_revisao && senseregras_gravar &&
        senseregras_revisao() == u.regrasRevDepois) {
      if (senseregras_gravar(u.perfil, pSess, &u.regrasPrev)) {
        if (farol_gosto_atualizado) farol_gosto_atualizado();
        rev = 1;
      }
    } else {
      pthread_mutex_lock(&trava);
      if (respAtual.geracao == u.geracao) respAtual.undoDisponivel = 0;
      pthread_mutex_unlock(&trava);
    }
  }

  if (rev && u.tipo == SENSE_AC_SOFA && u.sofaPrevMask) {
    /* s9twd: desfazer o encerramento devolve a sessao inteira a cena */
    SenseResposta de;
    memset(&de, 0, sizeof de);
    if (sofaMontarSessao(u.sofaPrevMask, 1, &de)) {
      pthread_mutex_lock(&trava);
      sincronizarSessaoSemTrava(pNow, gNow);
      if (respAtual.geracao == u.geracao) {
        de.geracao = respAtual.geracao;
        de.undoDesfeito = 1;
        respAtual = de;
      }
      pthread_mutex_unlock(&trava);
      registrarContextoTitulos(&de);
      return rev;
    }
  }
  if (rev) {
    pthread_mutex_lock(&trava);
    respAtual.undoDesfeito = 1;
    respAtual.undoDisponivel = 0;
    if (u.tipo == SENSE_AC_CRIAR_LISTA && respAtual.geracao == u.geracao)
      copiarTxt(respAtual.fala, sizeof respAtual.fala, txtLoc(SENSE_LISTA_DESFEITA));
    if (respAtual.peca.tipo == PCT_FILEIRA && respAtual.geracao == u.geracao) {
      PecaResposta *p = &respAtual.peca;
      p->nBot = 0; p->chave[0] = p->apoio[0] = 0;
      copiarTxt(p->linha, sizeof p->linha, i18n("A fileira saiu da Home"));
      pecaBotao(p, PCA_FILEIRA, i18n("Criar de novo"), "aj_rows-3");
      copiarTxt(respAtual.fala, sizeof respAtual.fala, p->linha);
    }
    for (int i = 0; i < respAtual.nBlocos; i++) {
      if (respAtual.blocos[i].tipo == SENSE_B_ACAO) {
        respAtual.blocos[i].acaoDesfeita = 1;
        copiarTxt(respAtual.blocos[i].acaoResumo, sizeof respAtual.blocos[i].acaoResumo,
                  i18n("Alteração revertida nesta TV."));
      }
    }
    pthread_mutex_unlock(&trava);
  }
  return rev;
}

// -------------------------------------------------- worker HTTP + lifecycle --
static int jobCancelado(SenseJob *j) {
  int sim, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  int byokInvalido = 0;
  if (j->byokProvedor != SENSE_BYOK_SERVIDOR) {
    int cons = (farolconsent_estado && farolconsent_estado() == FAROL_CONSENT_SIM) ? 1 : 0;
    if (!cons || !sensebyok_provedor || sensebyok_provedor() != j->byokProvedor ||
        !sensebyok_revisao || sensebyok_revisao() != j->byokRev)
      byokInvalido = 1;
  }
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  sim = byokInvalido || j->cancelar || j->gen != geracaoAtual ||
        j->perfilId != sessaoPerfilAtual || j->sessao != sessaoGenAtual;
  pthread_mutex_unlock(&trava);
  return sim;
}

static int jobParar(void *u) {
  SenseJob *j = (SenseJob *)u;
  return jobCancelado(j) || agoraMs() >= j->fimMs;
}

static void limparJob(SenseJob *j) {
  if (!j) return;
  if (j->corpo) { byokZerarMem(j->corpo, j->nCorpo); free(j->corpo); }
  byokZerarMem(j->aut, sizeof j->aut);
  byokZerarMem(j->via, sizeof j->via);
  byokZerarMem(j->perfil, sizeof j->perfil);
  byokZerarMem(j->byokRestricoes, sizeof j->byokRestricoes);
  byokZerarMem(j->byokCands, sizeof j->byokCands);
  free(j);
}

static void aplicarAvisoFallbackByok(SenseResposta *r) {
  const char *msg = txtLoc(FT_SENSE_BYOK_RESPOSTA_LOCAL);
  if (!r || !msg || !msg[0]) return;
  if (!r->fala[0]) copiarTxt(r->fala, sizeof r->fala, msg);
  if (r->nBlocos < SENSE_BLOCOS_MAX) {
    SenseBloco *bl = &r->blocos[r->nBlocos++];
    memset(bl, 0, sizeof *bl);
    bl->tipo = SENSE_B_TEXTO;
    copiarTxt(bl->corpo, sizeof bl->corpo, msg);
  } else {
    copiarTxt(r->fala, sizeof r->fala, msg);
  }
}

static int converterByokResposta(const SenseJob *j, const SenseByokRespostaOut *out,
                                 SenseResposta *parsed) {
  if (!j || !out || !parsed) return 0;
  memset(parsed, 0, sizeof *parsed);
  parsed->usouServidor = 1;
  copiarTxt(parsed->intencao, sizeof parsed->intencao, "byok");
  copiarTxt(parsed->fala, sizeof parsed->fala, out->fala);

  for (int i = 0; i < out->nBlocos && parsed->nBlocos < SENSE_BLOCOS_MAX; i++) {
    const SenseByokBlocoOut *sb = &out->blocos[i];
    SenseBloco *db = &parsed->blocos[parsed->nBlocos];
    memset(db, 0, sizeof *db);
    if (!strcmp(sb->tipo, "texto")) {
      db->tipo = SENSE_B_TEXTO;
      copiarTxt(db->cabecalho, sizeof db->cabecalho, sb->titulo);
      copiarTxt(db->corpo, sizeof db->corpo, sb->corpo);
    } else if (!strcmp(sb->tipo, "titulos")) {
      db->tipo = SENSE_B_TITULOS;
      copiarTxt(db->cabecalho, sizeof db->cabecalho, sb->titulo);
      copiarTxt(db->corpo, sizeof db->corpo, sb->corpo);
      for (int r = 0; r < sb->nRefs && db->nTitulos < SENSE_TITULOS_MAX; r++) {
        int idx = sb->refs[r];
        if (idx >= 0 && idx < j->byokCandN)
          db->titulos[db->nTitulos++] = j->byokTitulos[idx];
      }
      if (db->nTitulos == 0) continue;
    } else if (!strcmp(sb->tipo, "comparar")) {
      db->tipo = SENSE_B_COMPARAR;
      copiarTxt(db->cabecalho, sizeof db->cabecalho, sb->titulo);
      copiarTxt(db->corpo, sizeof db->corpo, sb->corpo);
      for (int r = 0; r < sb->nRefs && db->nTitulos < SENSE_TITULOS_MAX; r++) {
        int idx = sb->refs[r];
        if (idx >= 0 && idx < j->byokCandN)
          db->titulos[db->nTitulos++] = j->byokTitulos[idx];
      }
      if (db->nTitulos < 2) continue;
    } else if (!strcmp(sb->tipo, "ficha")) {
      int idx = sb->nRefs > 0 ? sb->refs[0] : -1;
      if (idx < 0 || idx >= j->byokCandN) continue;
      db->tipo = SENSE_B_FICHA;
      copiarTxt(db->cabecalho, sizeof db->cabecalho,
                sb->titulo[0] ? sb->titulo : j->byokTitulos[idx].titulo);
      copiarTxt(db->corpo, sizeof db->corpo, sb->corpo);
      db->titulos[0] = j->byokTitulos[idx];
      db->nTitulos = 1;
    } else {
      continue;
    }
    parsed->nBlocos++;
  }
  for (int i = 0; i < out->nSugestoes && parsed->nSugestoes < SENSE_SUGESTOES_MAX; i++) {
    copiarTxt(parsed->sugestoes[parsed->nSugestoes++],
              sizeof parsed->sugestoes[0], out->sugestoes[i]);
  }
  return parsed->nBlocos > 0;
}

static int coletarCandidatosByok(const SenseResposta *preLocal, SenseByokCandidato *cands,
                                 SenseTitulo *tits, int max) {
  int n = 0;
  if (!cands || !tits || max <= 0) return 0;
  memset(cands, 0, sizeof *cands * (size_t)max);
  memset(tits, 0, sizeof *tits * (size_t)max);

  if (preLocal) {
    for (int b = 0; b < preLocal->nBlocos && n < max; b++) {
      const SenseBloco *bl = &preLocal->blocos[b];
      for (int t = 0; t < bl->nTitulos && n < max; t++) {
        const SenseTitulo *st = &bl->titulos[t];
        int dup = 0;
        SenseTitulo copia = *st;
        if (!st->imdb[0] || !st->titulo[0]) continue;
        if (st->catIndice >= 0 && cat_copiar_item) {
          CatItem ci;
          if (!cat_copiar_item(st->catIndice, &ci) || !itemSeguroParaPerfil(&ci))
            continue;
          preencherSenseTituloDeCat(st->catIndice, &ci, st->motivo, &copia);
        }
        for (int k = 0; k < n; k++) {
          if (!strcmp(tits[k].imdb, copia.imdb)) { dup = 1; break; }
        }
        if (dup) continue;
        snprintf(cands[n].ref, sizeof cands[n].ref, "r%u", (unsigned)(n % 100));
        copiarTxt(cands[n].imdb, sizeof cands[n].imdb, copia.imdb);
        copiarTxt(cands[n].tipo, sizeof cands[n].tipo, copia.tipo[0] ? copia.tipo : "movie");
        copiarTxt(cands[n].titulo, sizeof cands[n].titulo, copia.titulo);
        copiarTxt(cands[n].ano, sizeof cands[n].ano, copia.ano);
        copiarTxt(cands[n].nota, sizeof cands[n].nota, copia.nota);
        cands[n].catIndice = copia.catIndice;
        tits[n] = copia;
        n++;
      }
    }
  }

  if (cat_n && cat_copiar_item) {
    int total = cat_n();
    if (total > 240) total = 240;
    for (int i = 0; i < total && n < max; i++) {
      CatItem ci;
      int dup = 0;
      if (!cat_copiar_item(i, &ci) || !itemSeguroParaPerfil(&ci)) continue;
      for (int k = 0; k < n; k++) {
        if (!strcmp(tits[k].imdb, ci.imdb)) { dup = 1; break; }
      }
      if (dup) continue;
      preencherSenseTituloDeCat(i, &ci, ci.genero, &tits[n]);
      snprintf(cands[n].ref, sizeof cands[n].ref, "r%u", (unsigned)(n % 100));
      copiarTxt(cands[n].imdb, sizeof cands[n].imdb, tits[n].imdb);
      copiarTxt(cands[n].tipo, sizeof cands[n].tipo, tits[n].tipo[0] ? tits[n].tipo : "movie");
      copiarTxt(cands[n].titulo, sizeof cands[n].titulo, tits[n].titulo);
      copiarTxt(cands[n].ano, sizeof cands[n].ano, tits[n].ano);
      copiarTxt(cands[n].nota, sizeof cands[n].nota, tits[n].nota);
      cands[n].catIndice = i;
      n++;
    }
  }
  return n;
}

static void executarByokWorker(SenseJob *j, int *canceladoOut, int *okServOut,
                               SenseResposta *parsedOut) {
  char chave[SENSE_BYOK_CHAVE_MAX + 1];
  uint64_t rev = 0;
  SenseByokReq *req = NULL;
  RedePedido rReq;
  RedeResposta rRes;
  long long rest;

  *canceladoOut = 0;
  *okServOut = 0;
  memset(parsedOut, 0, sizeof *parsedOut);
  if (jobCancelado(j)) { *canceladoOut = 1; return; }
  if (!j->consentiu || j->infantil) return;
  if (!sensebyok_copiar_chave_interna || !sensebyok_montar_envelope ||
      !sensebyok_limpar_req || !sensebyok_extrair_texto_provedor ||
      !sensebyok_validar_resposta)
    return;

  memset(chave, 0, sizeof chave);
  if (!sensebyok_copiar_chave_interna(j->byokProvedor, chave, sizeof chave, &rev) ||
      rev != j->byokRev) {
    byokZerarMem(chave, sizeof chave);
    return;
  }

  req = (SenseByokReq *)calloc(1, sizeof *req);
  if (!req) {
    byokZerarMem(chave, sizeof chave);
    return;
  }
  if (!sensebyok_montar_envelope(j->byokProvedor, chave, j->frase, j->idioma,
                                 j->byokRestricoes, j->byokCands, j->byokCandN, req)) {
    byokZerarMem(chave, sizeof chave);
    sensebyok_limpar_req(req);
    free(req);
    return;
  }
  byokZerarMem(chave, sizeof chave);

  rest = j->fimMs - agoraMs();
  if (rest <= 200) {
    sensebyok_limpar_req(req);
    free(req);
    return;
  }

  memset(&rReq, 0, sizeof rReq);
  memset(&rRes, 0, sizeof rRes);
  rReq.metodo = "POST";
  rReq.url = req->url;
  rReq.cabecalhos = req->cabPtrs;
  rReq.corpo = req->corpo;
  rReq.n_corpo = req->nCorpo;
  rReq.prazo_ms = (unsigned)rest;
  rReq.max_bytes = SENSE_HTTP_MAX;
  rReq.max_cabecalhos = 8192;
  rReq.seguir = 0;
  rReq.tls_pessoal = 0;
  rReq.parar = jobParar;
  rReq.parar_usuario = j;

  rede_pedir(&rReq, &rRes);
  sensebyok_limpar_req(req);
  free(req);

  if (jobCancelado(j)) {
    *canceladoOut = 1;
  } else if (rRes.erro == REDE_OK && rRes.status == 200 &&
             rRes.corpo && rRes.n_corpo > 0 && rRes.n_corpo <= SENSE_HTTP_MAX) {
    char *txtOut = (char *)calloc(1, 8192);
    SenseByokRespostaOut *byokOut = (SenseByokRespostaOut *)calloc(1, sizeof *byokOut);
    if (txtOut && byokOut &&
        sensebyok_extrair_texto_provedor(j->byokProvedor, rRes.corpo, rRes.n_corpo, txtOut, 8192) &&
        sensebyok_validar_resposta(txtOut, j->byokCands, j->byokCandN, byokOut) &&
        converterByokResposta(j, byokOut, parsedOut)) {
      *okServOut = 1;
    }
    if (txtOut) { byokZerarMem(txtOut, 8192); free(txtOut); }
    if (byokOut) { byokZerarMem(byokOut, sizeof *byokOut); free(byokOut); }
  }
  if (rRes.corpo && rRes.n_corpo) byokZerarMem(rRes.corpo, rRes.n_corpo);
  rede_resposta_limpar(&rRes);
}

static void pecaPublicar(SenseResposta *r);
static int jobResta(void *u) {
  SenseJob *j = (SenseJob *)u;
  long long r = jobCancelado(j) ? 0 : j->fimMs - agoraMs();
  return r > 0 ? (int)r : 0;
}
extern int roteiro_sense_lento_ms(void) __attribute__((weak));
static int pecaResponder(SenseJob *j, SenseResposta *out) {
  int falhas = 0, ok;
  PecaAmbiente a = { j->pecaHoje, j->pecaPais, jobResta, j, &falhas };
  RedePararEstado prev;
  if (!j->temPeca || !sensepeca_responder) return 0;
  prev = rede_parar_trocar(jobParar, j);
  ok = sensepeca_responder(&j->peca, &a, &out->peca);
  rede_parar_trocar(prev.parar, prev.usuario);
  if (!ok && falhas && !j->peca.fraco && !jobCancelado(j) && sensepeca_sem_rede) {
    sensepeca_sem_rede(&j->peca, rede_saude_offline && rede_saude_offline(), &out->peca);
    ok = 1;
  }
  /* roteiro "lento N": segura Pensando, como nas respostas locais */
  for (int ms = ok && roteiro_sense_lento_ms ? roteiro_sense_lento_ms() : 0; ms > 0 && !jobCancelado(j); ms -= 50) usleep(50000);
  if (ok) pecaPublicar(out);
  return ok;
}

// O servidor so entende a frase ("quer", nomes); data, elenco, papel e nota saem do TMDB, daqui.
static int pecaDoServidor(SenseJob *j, const char *b, size_t n) {
  static const struct { const char *s; int v; } Q[] = {
    { "data", PQ_DATA }, { "situacao", PQ_SITUACAO }, { "elenco", PQ_ELENCO }, { "papel", PQ_PAPEL }, { "equipe", PQ_EQUIPE },
    { "filmes", PQ_FILMES }, { "fileira", PQ_FILEIRA }, { "melhor_episodio", PQ_MELHOR_EP }, { "falta", PQ_FALTA },
    { "ordem", PQ_ORDEM }, { "onde", PQ_ONDE }, { "pessoa", PQ_PESSOA } };
  char t[24] = "";
  const char *p, *f = b + n;
  PecaPedido q;
  if (!sensepeca_responder || !j->pecaHoje[0]) return 0;
  js_texto_raiz_em(b, f, "intencao", t, sizeof t);
  if (strcmp(t, "peca") || !(p = js_valor_raiz_em(b, f, "pergunta")) || *p != '{') return 0;
  f = js_fim(p);
  memset(&q, 0, sizeof q);
  t[0] = 0; js_texto_raiz_em(p, f, "quer", t, sizeof t);
  for (size_t i = 0; i < sizeof Q / sizeof *Q; i++) if (!strcmp(t, Q[i].s)) q.quer = Q[i].v;
  js_texto_raiz_em(p, f, "obra", q.obra, sizeof q.obra);
  js_texto_raiz_em(p, f, "pessoa", q.pessoa, sizeof q.pessoa);
  js_texto_raiz_em(p, f, "pessoa2", q.pessoa2, sizeof q.pessoa2);
  js_texto_raiz_em(p, f, "papel", q.papel, sizeof q.papel);
  t[0] = 0; js_texto_raiz_em(p, f, "tipo", t, sizeof t);
  q.midia = !strcmp(t, "filme") ? PMID_FILME : !strcmp(t, "serie") ? PMID_SERIE : PMID_TUDO;
  t[0] = 0; js_texto_raiz_em(p, f, "ordenar", t, sizeof t);
  q.ordem = !strcmp(t, "recente") ? PORD_RECENTE : !strcmp(t, "antigo") ? PORD_ANTIGO : PORD_NOTA;
  t[0] = 0; js_texto_raiz_em(p, f, "equipe", t, sizeof t);
  q.equipe = !strcmp(t, "roteiro") ? PEQ_ROTEIRO : !strcmp(t, "musica") ? PEQ_MUSICA : !strcmp(t, "criacao") ? PEQ_CRIACAO : PEQ_DIRECAO;
  q.fato = q.quer == PQ_PESSOA ? PFATO_QUEM : 0;
  if (!q.quer || !(q.quer == PQ_FILMES || q.quer == PQ_FILEIRA || q.quer == PQ_PESSOA ? q.pessoa[0] : q.obra[0])) return 0;
  copiarTxt(q.frase, sizeof q.frase, j->frase);
  j->peca = q;
  j->temPeca = 1;
  j->fimMs += SENSE_PECA_MS;   // a IA ja gastou parte do prazo; a busca do dado tem o seu
  return 1;
}

static void *executarAssistente(void *u) {
  SenseJob *j = (SenseJob *)u;
  const char *cab[5];
  int nc = 0, http = 0, cancelado = 0, okServ = 0, tentouServidor = 0, prazoEsgotado = 0, okPeca = 0;
  char *respCorpo = NULL;
  size_t respLen = 0;
  SenseResposta parsed;
  memset(&parsed, 0, sizeof parsed);

  if (jobCancelado(j)) cancelado = 1;

  if (!cancelado) okPeca = okServ = pecaResponder(j, &parsed);

  if (okPeca) {
    /* respondido */
  } else if (!cancelado && j->byokProvedor != SENSE_BYOK_SERVIDOR) {
    executarByokWorker(j, &cancelado, &okServ, &parsed);
  } else {
    if (!cancelado && j->url[0] && j->consentiu && !j->infantil) {
      char aut[NV_AUT_TAM] = "", via[128] = "", prof[64] = "";
      int temAuth = 0;
      if (recomenda_cabecalhos) {
        RedePararEstado prev = rede_parar_trocar(jobParar, j);
        temAuth = recomenda_cabecalhos(cab, aut, sizeof aut, via, sizeof via, prof, sizeof prof);
        rede_parar_trocar(prev.parar, prev.usuario);
      }
      if (!jobCancelado(j) && temAuth) {
        long long rest = j->fimMs - agoraMs();
        if (rest > 200) {
          if (aut[0]) cab[nc++] = aut;
          if (via[0]) cab[nc++] = via;
          if (prof[0]) cab[nc++] = prof;
          cab[nc++] = "Content-Type: application/json";
          cab[nc] = NULL;

          RedePedido req;
          RedeResposta res;
          memset(&req, 0, sizeof req);
          memset(&res, 0, sizeof res);
          req.metodo = "POST";
          req.url = j->url;
          req.cabecalhos = cab;
          req.corpo = j->corpo;
          req.n_corpo = j->nCorpo;
          req.prazo_ms = (unsigned)rest;
          req.max_bytes = SENSE_HTTP_MAX;
          req.max_cabecalhos = 8192;
          req.parar = jobParar;
          req.parar_usuario = j;

          tentouServidor = 1;
          rede_pedir(&req, &res);
          prazoEsgotado = res.erro == REDE_PRAZO;
          http = res.status;
          if (!jobCancelado(j) && res.erro == REDE_OK && http == 200 && res.corpo && res.n_corpo > 0) {
            respCorpo = res.corpo;
            respLen = res.n_corpo;
            res.corpo = NULL;
          }
          rede_resposta_limpar(&res);
        }
      }
    }

    if (!cancelado && respCorpo && pecaDoServidor(j, respCorpo, respLen)) {
      free(respCorpo);
      respCorpo = NULL;
      okPeca = okServ = pecaResponder(j, &parsed);
    }
    if (!cancelado && respCorpo && senseacao_parsear_resposta(respCorpo, respLen, &parsed)) {
      char origem[16] = "";
      js_texto_raiz_em(respCorpo, respCorpo + respLen, "origem", origem, sizeof origem);
      // Para o fallback, use o ajuste da TV quando ela já reconheceu a frase.
      int aceitar = strcmp(origem, "local") != 0;
      if (!aceitar && strcmp(j->preLocal.intencao, "mudar_ajuste")) {
        aceitar = 1;
        int temAjuste = 0;
        for (int i = 0; i < parsed.nBlocos; i++) {
          const SenseBloco *bl = &parsed.blocos[i];
          if (bl->acaoTipo != SENSE_AC_MUDAR_AJUSTE) continue;
          temAjuste = 1;
          if (!bl->acaoChave[0] || !ajustes_rapido_op || ajustes_rapido_op(bl->acaoChave) < 0) {
            aceitar = 0;
            break;
          }
        }
        if (!temAjuste && !strcmp(parsed.intencao, "mudar_ajuste")) aceitar = 0;
      }
      if (aceitar) {
        parsed.usouServidor = 1;
        okServ = 1;
      }
    }
    free(respCorpo);

    if (!cancelado && http == 401 && trakt_http_recusada) trakt_http_recusada();
  }

  if (j->byokProvedor != SENSE_BYOK_SERVIDOR && !cancelado && !okServ)
    aplicarAvisoFallbackByok(&j->preLocal);
  if (!cancelado && jobCancelado(j)) cancelado = 1;

  {
    int pNow = perfis_ativo ? perfis_ativo() : 0;
    uint64_t gNow = nv_perfil_sessao_ler();
    pthread_mutex_lock(&trava);
    sincronizarSessaoSemTrava(pNow, gNow);
    if (jobAtual == j) jobAtual = NULL;
    if (j->gen == geracaoAtual && !j->cancelar && !cancelado &&
        j->perfilId == sessaoPerfilAtual && j->sessao == sessaoGenAtual) {
      respAtual = okServ ? parsed : j->preLocal;
      respAtual.geracao = j->gen;
      if (j->byokProvedor != SENSE_BYOK_SERVIDOR && okServ && !okPeca) {
        byokRespAtiva = 1;
        byokRespGen = j->gen;
        byokRespCatRev = j->byokCatRev;
        byokRespFallback = j->preLocal;
      } else {
        limparByokRespSemTrava();
      }
      int semResultado = !strcmp(j->preLocal.intencao, "buscar") &&
                         j->preLocal.nBlocos == 1 &&
                         j->preLocal.blocos[0].tipo == SENSE_B_TEXTO;
      estadoAtual = tentouServidor && !okServ && semResultado
        ? SENSE_EST_ERRO : SENSE_EST_PRONTO;
      if (estadoAtual == SENSE_EST_ERRO) {
        memset(&respAtual, 0, sizeof respAtual);
        respAtual.geracao = j->gen;
        if (prazoEsgotado) copiarTxt(respAtual.intencao, sizeof respAtual.intencao, "prazo_servidor");
      }
    }
    pthread_mutex_unlock(&trava);
  }

  limparJob(j);
  return NULL;
}

static size_t jsonEscapar(const char *s, char *dst, size_t cap) {
  size_t w = 0;
  if (!dst || cap < 3) return 0;
  dst[w++] = '"';
  if (s) {
    for (size_t i = 0; s[i] && w + 8 < cap; i++) {
      unsigned char c = (unsigned char)s[i];
      if (c == '"' || c == '\\') { dst[w++] = '\\'; dst[w++] = (char)c; }
      else if (c < 0x20) { dst[w++] = ' '; }
      else dst[w++] = (char)c;
    }
  }
  dst[w++] = '"';
  dst[w] = 0;
  return w;
}

void senseacao_iniciar(void) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  estadoAtual = SENSE_EST_LIVRE;
  memset(&respAtual, 0, sizeof respAtual);
  memset(&undoAtual, 0, sizeof undoAtual);
  nLastTitulos = 0;
  memset(lastTitulos, 0, sizeof lastTitulos);
  navPendente[0] = 0;
  acaoExecutadaGen = 0;
  saudeCacheN = 0;
  saudeCacheRev = 0;
  saudeModo = 0;
  paginaAtual = 0;
  paginaTotal = 0;
  e5Ativo = 0;
  e5PoolN = 0;
  e5SelN = 0;
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  limparTvSemTrava();
  sessaoPerfilAtual = pNow;
  sessaoGenAtual = gNow;
  pthread_mutex_unlock(&trava);
}

void senseacao_encerrar(void) {
  pthread_t t;
  int juntar = 0;

  pthread_mutex_lock(&trava);
  geracaoAtual++;
  if (jobAtual) jobAtual->cancelar = 1;
  estadoAtual = SENSE_EST_LIVRE;
  e5Ativo = 0;
  e5PoolN = 0;
  e5SelN = 0;
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  limparTvSemTrava();
  juntar = fioVivo;
  t = fioAtual;
  fioVivo = 0;
  pthread_mutex_unlock(&trava);

  if (juntar) pthread_join(t, NULL);
}

void senseacao_cancelar(void) {
  pthread_mutex_lock(&trava);
  geracaoAtual++;
  if (jobAtual) jobAtual->cancelar = 1;
  estadoAtual = SENSE_EST_LIVRE;
  e5Ativo = 0;
  e5PoolN = 0;
  e5SelN = 0;
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  limparTvSemTrava();
  pthread_mutex_unlock(&trava);
}

void senseacao_limpar(void) {
  senseacao_cancelar();
  pthread_mutex_lock(&trava);
  memset(&respAtual, 0, sizeof respAtual);
  navPendente[0] = 0;
  saudeCacheN = 0;
  saudeCacheRev = 0;
  saudeModo = 0;
  paginaAtual = 0;
  paginaTotal = 0;
  e5Ativo = 0;
  e5PoolN = 0;
  e5SelN = 0;
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  limparTvSemTrava();
  pthread_mutex_unlock(&trava);
}

static const char *srGeneroChaveSegura(int g) {
  if (senseregras_genero_chave) return senseregras_genero_chave(g);
  switch (g) {
    case SR_GEN_ACAO:         return "acao";
    case SR_GEN_AVENTURA:     return "aventura";
    case SR_GEN_ANIMACAO:     return "animacao";
    case SR_GEN_ANIME:        return "anime";
    case SR_GEN_COMEDIA:      return "comedia";
    case SR_GEN_CRIME:        return "crime";
    case SR_GEN_DOCUMENTARIO: return "documentario";
    case SR_GEN_DRAMA:        return "drama";
    case SR_GEN_FAMILIA:      return "familia";
    case SR_GEN_FANTASIA:     return "fantasia";
    case SR_GEN_FICCAO:       return "ficcao";
    case SR_GEN_ROMANCE:      return "romance";
    case SR_GEN_SUSPENSE:     return "suspense";
    case SR_GEN_TERROR:       return "terror";
    default:                  return "";
  }
}

static void escreverRestricoesJson(char *dst, size_t cap, int inf) {
  SensePoliticaSnap snap;
  SenseRegras rg;
  int semTerror, semAnime, prefDub, maxMin = 0, maxTemp = 0;
  const char *tipoStr = "qualquer", *audioStr = "qualquer";
  char exclArr[128] = "[", prefArr[64] = "[";
  int nExcl = 0, nPref = 0;
  const char *exclLista[4];

  if (!dst || !cap) return;
  memset(&snap, 0, sizeof snap);
  if (sensepolitica_atual) {
    sensepolitica_atual(&snap);
    rg = snap.pol.regras;
  } else {
    memset(&rg, 0, sizeof rg);
    if (senseregras_ler && perfis_ativo) {
      int p = perfis_ativo();
      if (p > 0) senseregras_ler(p, &rg);
    }
    snap.pol.infantil = inf ? 1 : 0;
  }

  semTerror = (snap.pol.infantil || snap.pol.familia ||
               (rg.flags & SR_F_SEM_TERROR) ||
               (rg.livre.ativa && rg.livre.polaridade == SR_POL_EXCLUIR &&
                rg.livre.genero == SR_GEN_TERROR)) ? 1 : 0;
  semAnime = ((rg.flags & SR_F_SEM_ANIME) ||
              (rg.livre.ativa && rg.livre.polaridade == SR_POL_EXCLUIR &&
               rg.livre.genero == SR_GEN_ANIME)) ? 1 : 0;
  prefDub = ((rg.flags & SR_F_PREFIRO_DUBLADO) ||
             (rg.livre.ativa && rg.livre.audio == SR_AUDIO_DUBLADO)) ? 1 : 0;

  if (rg.flags & SR_F_FILME_ATE_105) maxMin = 105;
  if (rg.livre.ativa && rg.livre.maxMinutos >= 15 && rg.livre.maxMinutos <= 300) {
    if (maxMin == 0 || (int)rg.livre.maxMinutos < maxMin) maxMin = (int)rg.livre.maxMinutos;
  }
  if (rg.flags & SR_F_SEM_SERIES_LONGAS) maxTemp = 3;
  if (rg.livre.ativa && rg.livre.maxTemporadas >= 1 && rg.livre.maxTemporadas <= 20) {
    if (maxTemp == 0 || (int)rg.livre.maxTemporadas < maxTemp) maxTemp = (int)rg.livre.maxTemporadas;
  }

  if (rg.livre.ativa) {
    if (rg.livre.tipo == SR_TIPO_FILME) tipoStr = "filme";
    else if (rg.livre.tipo == SR_TIPO_SERIE) tipoStr = "serie";
    if (rg.livre.audio == SR_AUDIO_ORIGINAL) audioStr = "original";
    else if (prefDub) audioStr = "dublado";
  } else if (prefDub) {
    audioStr = "dublado";
  }

  if (semTerror) exclLista[nExcl++] = "terror";
  if (semAnime) exclLista[nExcl++] = "anime";
  if (rg.livre.ativa && rg.livre.polaridade == SR_POL_EXCLUIR && rg.livre.genero != SR_GEN_NENHUM) {
    const char *gk = srGeneroChaveSegura(rg.livre.genero);
    int dup = 0;
    for (int i = 0; i < nExcl; i++) if (!strcmp(exclLista[i], gk)) { dup = 1; break; }
    if (gk[0] && !dup && nExcl < 4) exclLista[nExcl++] = gk;
  }
  for (int i = 0; i < nExcl; i++) {
    size_t l = strlen(exclArr);
    snprintf(exclArr + l, sizeof exclArr - l, "%s\"%s\"", i > 0 ? "," : "", exclLista[i]);
  }
  snprintf(exclArr + strlen(exclArr), sizeof exclArr - strlen(exclArr), "]");

  if (rg.livre.ativa && rg.livre.polaridade != SR_POL_EXCLUIR &&
      rg.livre.genero != SR_GEN_NENHUM) {
    const char *gk = srGeneroChaveSegura(rg.livre.genero);
    if (gk[0]) {
      snprintf(prefArr + 1, sizeof prefArr - 2, "\"%s\"", gk);
      nPref = 1;
    }
  }
  (void)nPref;
  snprintf(prefArr + strlen(prefArr), sizeof prefArr - strlen(prefArr), "]");

  snprintf(dst, cap,
           "{\"sem_terror\":%s,\"sem_anime\":%s,\"prefiro_dublado\":%s,"
           "\"max_minutos\":%d,\"max_temporadas\":%d,"
           "\"tipo\":\"%s\",\"audio\":\"%s\","
           "\"excluir_generos\":%s,\"preferir_generos\":%s}",
           semTerror ? "true" : "false",
           semAnime ? "true" : "false",
           prefDub ? "true" : "false",
           maxMin, maxTemp, tipoStr, audioStr, exclArr, prefArr);
}

static uint64_t lentoGen;
static long long lentoFim;
extern int roteiro_sense_falha(void) __attribute__((weak));
uint64_t senseacao_pedir_local(SensePedidoLocal pedido) {
  SenseSaudeLinha tmp[SENSE_SAUDE_CACHE_MAX];
  SenseTitulo poolTmp[SENSE_E5_POOL_MAX];
  struct { int indice; char nome[64]; int estado; int elegivel; } tmpSlots[SENSE_SOFA_MAX];
  unsigned tmpMask = 0;
  int tmpSlotN = 0, ehSofa = 0, ehFam = 0, famAlvo = 1, sofaEncerrado = 0;
  int ehRegra = 0, regraExecOk = 0, ehTv = 0, ehMix = 0;
  unsigned prevMask = 0;
  int prevFam = 0;
  SenseRegras prevRegras;
  uint64_t revDepoisRegras = 0;
  SenseTvMatriz tmpTv;
  SenseMixResultado tmpMix;
  unsigned mixSeed = 0;
  SenseMixTipo mixTipoPed = SENSE_MIX_COMEDIA;
  SenseResposta resp;
  unsigned rev = 0;
  int n = 0, nPool = 0, modo = 0, ehE5 = 0;
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler(), gen;
  uint64_t pSess = perfis_sessao_geracao ? perfis_sessao_geracao() : gNow;

  if (pedido.tipo == SENSE_PED_NENHUM) return 0;
  memset(&resp, 0, sizeof resp);
  memset(&prevRegras, 0, sizeof prevRegras);
  memset(&tmpTv, 0, sizeof tmpTv);

  if (pedido.tipo == SENSE_PED_SAUDE || pedido.tipo == SENSE_PED_SAUDE_DEBRID) {
    modo = (pedido.tipo == SENSE_PED_SAUDE_DEBRID) ? 2 : 1;
    n = coletarLinhasSaude(modo, tmp, SENSE_SAUDE_CACHE_MAX, &rev);
    preencherPaginaSaude(tmp, n, modo, 0, &resp);
  } else if (pedido.tipo == SENSE_PED_AVALIAR_TV) {
    ehTv = 1;
    construirRespostaAvaliarTv(&resp, &tmpTv);
  } else if (pedido.tipo == SENSE_PED_ESCOLHA5) {
    ehE5 = 1;
    construirRespostaEscolha5(&resp, poolTmp, &nPool);
  } else if (pedido.tipo == SENSE_PED_SOFA) {
    if (pedido.arg < 0) {
      SenseSofa prev;
      if (sensesofa_obter && sensesofa_obter(&prev)) {
        prevMask = prev.participantes;
        prevFam = prev.familia;
      }
      if (!sensesofa_definir || !sensesofa_definir(pSess, 0, 0)) return 0;
      if (farol_gosto_atualizado) farol_gosto_atualizado();
      sofaEncerrado = 1;
      memset(&resp, 0, sizeof resp);
      copiarTxt(resp.intencao, sizeof resp.intencao, "sofa");
      copiarTxt(resp.fala, sizeof resp.fala, txtLoc("Sessão encerrada"));
      resp.nBlocos = 1;
      resp.blocos[0].tipo = SENSE_B_ACAO;
      resp.blocos[0].acaoTipo = SENSE_AC_SOFA;
      resp.blocos[0].acaoExecutada = 1;
      copiarTxt(resp.blocos[0].cabecalho, sizeof resp.blocos[0].cabecalho,
                txtLoc(FT_SENSE_SOFA_QUEM));
      /* G6MdXo: o que muda, quem nao recebeu nada e ate quando da para voltar */
      { char nomes[SENSE_SOFA_MAX][64], quem[200];
        int no = sofaNomes(prevMask, 0, nomes, SENSE_SOFA_MAX);
        SenseBloco *be = &resp.blocos[0];
        sofaJuntarNomes(nomes, no, quem, sizeof quem);
        if (no > 3) copiarTxt(be->acaoResumo, sizeof be->acaoResumo, txtLoc("As sugestões voltaram a ser só suas. Os outros perfis não receberam nada."));
        else if (no > 1) snprintf(be->acaoResumo, sizeof be->acaoResumo, txtLoc("As sugestões voltaram a ser só suas. %s não receberam nada."), quem);
        else if (no == 1) snprintf(be->acaoResumo, sizeof be->acaoResumo, txtLoc("As sugestões voltaram a ser só suas. %s não recebeu nada."), quem);
        else copiarTxt(be->acaoResumo, sizeof be->acaoResumo, txtLoc("As sugestões voltaram a ser só suas."));
        copiarTxt(be->corpo, sizeof be->corpo, txtLoc("Você pode desfazer até o próximo pedido."));
        adicionarFato(be, "pill:desfazer", txtLoc("Desfazer"));
        adicionarFato(be, "pill:fechar", txtLoc("Fechar")); }
      resp.temUndo = 1;
      resp.undoDisponivel = 1;
      copiarTxt(resp.undoResumo, sizeof resp.undoResumo, resp.blocos[0].acaoResumo);
    } else {
      ehSofa = 1;
      sofaColetarSlots(&tmpMask, &resp, &tmpSlotN, tmpSlots);
    }
  } else if (pedido.tipo == SENSE_PED_FAMILIA) {
    SenseSofa prev;
    if (sensesofa_obter && sensesofa_obter(&prev)) {
      prevMask = prev.participantes;
      prevFam = prev.familia;
    }
    famAlvo = (pedido.arg < 0) ? 0 : 1;
    if (!sensesofa_definir || !sensesofa_definir(pSess, prevMask, famAlvo)) return 0;
    if (farol_gosto_atualizado) farol_gosto_atualizado();
    ehFam = 1;
    preencherRespostaFamilia(famAlvo, &resp);
  } else if (pedido.tipo == SENSE_PED_REGRAS) {
    ehRegra = 1;
    regraExecOk = aplicarOuVisualizarRegra(&pedido, 1, &resp, &prevRegras, &revDepoisRegras);
  } else if (pedido.tipo == SENSE_PED_MIX) {
    ehMix = 1;
    mixTipoPed = (pedido.arg >= 0 && pedido.arg < SENSE_MIX_N)
               ? (SenseMixTipo)pedido.arg : SENSE_MIX_COMEDIA;
    pthread_mutex_lock(&trava);
    mixSeed = mixProximaSemente();
    pthread_mutex_unlock(&trava);
    executarSorteioMix(mixTipoPed, mixSeed, &tmpMix);
    preencherPaginaMix(&tmpMix, 0, "", 0, 0, &resp);
  } else {
    return 0;
  }

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  geracaoAtual++;
  if (jobAtual) jobAtual->cancelar = 1;
  gen = geracaoAtual;
  e5Ativo = 0;
  e5PoolN = 0;
  e5SelN = 0;
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  limparTvSemTrava();
  if (ehSofa) {
    sofaSlotN = tmpSlotN;
    if (tmpSlotN > 0) memcpy(sofaSlots, tmpSlots, sizeof sofaSlots[0] * (size_t)tmpSlotN);
    sofaDraftMask = tmpMask;
    sofaUiAtivo = 1;
  }
  if (ehFam || sofaEncerrado) {
    memset(&undoAtual, 0, sizeof undoAtual);
    undoAtual.ativa = 1;
    undoAtual.geracao = gen;
    undoAtual.tipo = ehFam ? SENSE_AC_FAMILIA : SENSE_AC_SOFA;
    undoAtual.perfil = pNow;
    undoAtual.sessao = gNow;
    undoAtual.sofaPrevMask = prevMask;
    undoAtual.sofaPrevFam = prevFam;
  } else if (ehRegra) {
    memset(&undoAtual, 0, sizeof undoAtual);
    if (regraExecOk) {
      undoAtual.ativa = 1;
      undoAtual.geracao = gen;
      undoAtual.tipo = SENSE_AC_REGRAS;
      undoAtual.perfil = pNow;
      undoAtual.sessao = gNow;
      undoAtual.regrasPrev = prevRegras;
      undoAtual.regrasRevDepois = revDepoisRegras;
    }
  }
  if (modo != 0) {
    if (n > 0) memcpy(saudeCache, tmp, sizeof tmp[0] * (size_t)n);
    saudeCacheN = n;
    saudeCacheRev = rev;
    saudeModo = modo;
    paginaAtual = 0;
    paginaTotal = n > 0 ? (n + SENSE_SAUDE_POR_PAGINA - 1) / SENSE_SAUDE_POR_PAGINA : 1;
  } else if (ehE5 && nPool >= SENSE_E5_ALVO) {
    saudeCacheN = 0;
    saudeCacheRev = 0;
    saudeModo = 0;
    memcpy(e5Pool, poolTmp, sizeof poolTmp[0] * (size_t)nPool);
    e5PoolN = nPool;
    e5Ativo = 1;
    paginaAtual = 0;
    paginaTotal = (nPool + SENSE_E5_POR_PAGINA - 1) / SENSE_E5_POR_PAGINA;
    if (e5RascN > 0 && e5RascPerfil == (perfis_ativo ? perfis_ativo() : 0) && e5RascSessao == nv_perfil_sessao_ler()) {
      int r, i;
      e5SelN = 0;
      for (r = 0; r < e5RascN && e5SelN < SENSE_E5_ALVO; r++)
        for (i = 0; i < e5PoolN; i++)
          if (e5ChaveIgual(e5Pool[i].tipo, e5Pool[i].imdb, e5Rasc[r].tipo, e5Rasc[r].imdb)) {
            copiarTxt(e5Sel[e5SelN].tipo, sizeof e5Sel[0].tipo, e5Pool[i].tipo);
            copiarTxt(e5Sel[e5SelN].imdb, sizeof e5Sel[0].imdb, e5Pool[i].imdb);
            e5SelN++;
            break;
          }
      e5PreencherPagina(e5Pool, e5PoolN, 0, e5SelN, &resp);
    }
  } else if (ehTv) {
    saudeCacheN = 0;
    saudeCacheRev = 0;
    saudeModo = 0;
    tvMatriz = tmpTv;
    tvAtivo = 1;
    tvAplicado = 0;
    tvStatusMsg[0] = 0;
    paginaAtual = 0;
    paginaTotal = tmpTv.nLinhas > 0
      ? (tmpTv.nLinhas + SENSE_TV_POR_PAGINA - 1) / SENSE_TV_POR_PAGINA
      : 1;
  } else if (ehMix) {
    saudeCacheN = 0;
    saudeCacheRev = 0;
    saudeModo = 0;
    mixAtivo = 1;
    mixTipoAtual = mixTipoPed;
    mixSemente = mixSeed;
    mixFixado = 0;
    mixReshuffled = 0;
    mixChaveFixada[0] = 0;
    mixStatusMsg[0] = 0;
    mixRes = tmpMix;
    paginaAtual = 0;
    paginaTotal = tmpMix.n > SENSE_MIX_POR_PAGINA ? 2 : 1;
  } else {
    saudeCacheN = 0;
    saudeCacheRev = 0;
    saudeModo = 0;
    paginaAtual = 0;
    paginaTotal = 0;
  }
  respAtual = resp;
  respAtual.geracao = gen;
  estadoAtual = SENSE_EST_PRONTO;
  acaoExecutadaGen = (ehSofa || ehFam || sofaEncerrado || ehRegra || ehTv || ehMix) ? 1 : 0;
  pthread_mutex_unlock(&trava);
  if (ehFam) registrarContextoTitulos(&resp);
  return gen;
}

// JANELA DE TEMPO DA SESSAO (SENSE.md 5, D8-13): so de uma frase explicita
// ("tenho 35 minutos", "got 2 hours", "meia hora"). Fica presa ao perfil e a
// sessao de origem; trocar de perfil ou de sessao a invalida.
static int janelaS = 0, janelaPerfil = -1;
static uint64_t janelaSessao;
static int janelaDeFrase(const char *norm) {
  const char *p;
  if (strstr(norm, "meia hora") || strstr(norm, "half an hour")) return 1800;
  for (p = norm; *p; p++) {
    if (*p >= '0' && *p <= '9' && (p == norm || p[-1] < '0' || p[-1] > '9')) {
      int n = 0;
      const char *q = p;
      while (*q >= '0' && *q <= '9' && n < 1000) n = n * 10 + (*q++ - '0');
      while (*q == ' ') q++;
      if (n > 0 && n <= 600 && (!strncmp(q, "min", 3))) return n * 60;
      if (n > 0 && n <= 10 && (!strncmp(q, "h", 1) || !strncmp(q, "hora", 4) || !strncmp(q, "hour", 4))) return n * 3600;
    }
  }
  return 0;
}
int senseacao_janela_segundos(void) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  if (janelaS <= 0) return 0;
  if (pNow != janelaPerfil || nv_perfil_sessao_ler() != janelaSessao) { janelaS = 0; return 0; }
  return janelaS;
}
void senseacao_janela_definir(int segundos) {
  janelaS = segundos > 0 ? segundos : 0;
  janelaPerfil = perfis_ativo ? perfis_ativo() : 0;
  janelaSessao = nv_perfil_sessao_ler();
}

// ---- as entregas de um pedido -----------------------------------------------------
// Pedido novo: outra geracao, o anterior cancelado e nenhum fluxo aberto.
static uint64_t novaGeracaoSemTrava(void) {
  geracaoAtual++;
  if (jobAtual) jobAtual->cancelar = 1;
  acaoExecutadaGen = 0;
  saudeModo = 0;
  saudeCacheN = 0;
  e5Ativo = 0;
  e5PoolN = 0;
  e5SelN = 0;
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  limparTvSemTrava();
  paginaAtual = 0;
  paginaTotal = 0;
  return geracaoAtual;
}
// Resposta pronta, sem fio. `lento` = aceita a espera do roteiro de captura.
static uint64_t entregarLocal(const SenseResposta *r, int pNow, uint64_t gNow, int lento) {
  uint64_t gen;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  gen = novaGeracaoSemTrava();
  respAtual = *r;
  respAtual.geracao = gen;
  estadoAtual = SENSE_EST_PRONTO;
  /* roteiro `lento N`: a resposta local fica N ms em Pensando para o
     roteiro provar a ilha (I1/I2); fora do roteiro e sempre 0 */
  { int ms = lento && roteiro_sense_lento_ms ? roteiro_sense_lento_ms() : 0;
    if (ms > 0) { estadoAtual = SENSE_EST_PENSANDO; lentoGen = gen; lentoFim = agoraMs() + ms; } }
  pthread_mutex_unlock(&trava);
  return gen;
}
// O fio de um pedido. Dono de `j`; sem fio, a resposta local entra na hora.
static uint64_t dispararJob(SenseJob *j, int pNow, uint64_t gNow) {
  pthread_t oldT;
  pthread_attr_t attr;
  int joinOld = 0, attrOk;
  uint64_t gen;
  j->perfilId = pNow;
  j->sessao = gNow;
  j->prazoMs = SENSE_PRAZO_MS;
  j->fimMs = agoraMs() + (long long)j->prazoMs;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  gen = j->gen = novaGeracaoSemTrava();
  jobAtual = j;
  estadoAtual = SENSE_EST_PENSANDO;
  if (fioVivo) { oldT = fioAtual; joinOld = 1; fioVivo = 0; }
  pthread_mutex_unlock(&trava);

  if (joinOld) pthread_join(oldT, NULL);

  attrOk = pthread_attr_init(&attr) == 0;
  if (attrOk) pthread_attr_setstacksize(&attr, 512u * 1024u);
  if (pthread_create(&fioAtual, attrOk ? &attr : NULL, executarAssistente, j) != 0) {
    if (attrOk) pthread_attr_destroy(&attr);
    if (j->byokProvedor != SENSE_BYOK_SERVIDOR) aplicarAvisoFallbackByok(&j->preLocal);
    pthread_mutex_lock(&trava);
    sincronizarSessaoSemTrava(pNow, gNow);
    if (jobAtual == j) jobAtual = NULL;
    if (gen == geracaoAtual) {
      respAtual = j->preLocal;
      respAtual.geracao = gen;
      estadoAtual = SENSE_EST_PRONTO;
    }
    pthread_mutex_unlock(&trava);
    limparJob(j);
    return gen;
  }
  if (attrOk) pthread_attr_destroy(&attr);

  pthread_mutex_lock(&trava);
  fioVivo = 1;
  pthread_mutex_unlock(&trava);
  return gen;
}

// ---- series, pessoas e sagas (sensepeca) -------------------------------------------
static void pecaHoje(char *d, size_t n) {
  time_t t = agoraSec();
  struct tm h;
  if (agenda_hoje) { copiarTxt(d, n, agenda_hoje()); return; }
  d[0] = 0;
  if (localtime_r(&t, &h)) strftime(d, n, "%Y-%m-%d", &h);
}
static void pecaTitulo(const PecaItem *i, SenseTitulo *t) {
  memset(t, 0, sizeof *t);
  t->catIndice = -1;
  if (i->imdb[0]) copiarTxt(t->imdb, sizeof t->imdb, i->imdb);
  else snprintf(t->imdb, sizeof t->imdb, "tmdb:%ld", i->tmdb);
  copiarTxt(t->tipo, sizeof t->tipo, i->tipo == PI_SERIE ? "series" : "movie");
  copiarTxt(t->titulo, sizeof t->titulo, i->nome);
  if (i->ano) snprintf(t->ano, sizeof t->ano, "%d", i->ano);
  copiarTxt(t->poster, sizeof t->poster, i->img);
  copiarTxt(t->backdrop, sizeof t->backdrop, i->fundo);
}
// Os blocos comuns da mesma resposta: a camada em tela cheia e a leitura em voz alta usam estes,
// e os titulos ficam como o assunto da conversa.
static void pecaPublicar(SenseResposta *r) {
  PecaResposta *p = &r->peca;
  SenseBloco *b = &r->blocos[0];
  copiarTxt(r->intencao, sizeof r->intencao, "peca");
  copiarTxt(r->fala, sizeof r->fala, p->linha);
  r->nBlocos = 1;
  b->tipo = SENSE_B_TEXTO;
  copiarTxt(b->cabecalho, sizeof b->cabecalho, p->linha);
  copiarTxt(b->corpo, sizeof b->corpo, p->apoio);
  for (int i = 0; i < p->nItens && b->nTitulos < SENSE_TITULOS_MAX; i++)
    if (p->item[i].tipo == PI_FILME || p->item[i].tipo == PI_SERIE) pecaTitulo(&p->item[i], &b->titulos[b->nTitulos++]);
  if (b->nTitulos) b->tipo = SENSE_B_TITULOS;
  if (p->tipo != PCT_FILEIRA) return;
  b = &r->blocos[r->nBlocos++];
  b->tipo = SENSE_B_ACAO;
  b->acaoTipo = SENSE_AC_CRIAR_FILEIRA;
  copiarTxt(b->acaoAlvo, sizeof b->acaoAlvo, p->fileira);
}
static void pecaBotao(PecaResposta *p, int acao, const char *rot, const char *icone) {
  if (p->nBot >= 3) return;
  p->bot[p->nBot].acao = acao;
  copiarTxt(p->bot[p->nBot].rot, sizeof p->bot[0].rot, rot);
  p->bot[p->nBot++].icone = icone;
}
// O que a frase da fileira diz depois da tentativa (fio principal).
static void pecaFileiraFeita(SenseResposta *r, const char *chave) {
  PecaResposta *p = &r->peca;
  if (p->tipo != PCT_FILEIRA) return;
  p->nBot = 0;
  p->apoio[0] = 0;
  copiarTxt(p->chave, sizeof p->chave, chave ? chave : "");
  if (chave) {
    copiarTxt(p->linha, sizeof p->linha, i18n("Fileira criada na Home"));
    pecaBotao(p, PCA_DESFAZER, i18n("Desfazer"), "aj_undo-2");
    pecaBotao(p, PCA_LUGAR, i18n("Mudar lugar"), "aj_move-vertical");
    pecaBotao(p, PCA_RENOMEAR, i18n("Renomear"), "aj_pencil");
  } else {
    copiarTxt(p->linha, sizeof p->linha, i18n("Não deu para criar a fileira"));
    copiarTxt(p->apoio, sizeof p->apoio, i18n("Os títulos continuam aqui. Tente de novo."));
    pecaBotao(p, PCA_FILEIRA, i18n("Tentar de novo"), "aj_rotate-cw");
  }
  copiarTxt(r->fala, sizeof r->fala, p->linha);
}
static const PecaPedido *pecaForcada;   // so durante senseacao_pedir_peca, no fio principal
static int pecaDaFrase(const char *limpa, PecaPedido *out) {
  PecaPedido antes;
  int tem = 0;
  if (pecaForcada) { *out = *pecaForcada; return 1; }
  if (!sensepeca_entender || !sensepeca_responder) return 0;
  memset(&antes, 0, sizeof antes);
  pthread_mutex_lock(&trava);
  if (respAtual.peca.tipo) { antes = respAtual.peca.pedido; tem = 1; }
  else if (!strcmp(respAtual.intencao, "obra") && respAtual.nBlocos && respAtual.blocos[0].nTitulos) {
    // Da ficha de uma obra, "e quem faz?" continua sobre ela.
    antes.quer = PQ_TITULO;
    copiarTxt(antes.obra, sizeof antes.obra, respAtual.blocos[0].titulos[0].titulo);
    tem = 1;
  }
  pthread_mutex_unlock(&trava);
  return sensepeca_entender(limpa, tem ? &antes : NULL, out);
}
// "Quando sai o proximo de X?": quando a agenda desta TV ja sabe, nada sai daqui.
static int pecaDaAgenda(const PecaPedido *p, const char *hoje, PecaResposta *out) {
  static const char *const ST[] = { "", "Returning Series", "In Production", "Ended", "Canceled" };
  SenseTitulo v[8];
  char a[160], b[256];
  int n;
  if ((p->quer != PQ_DATA && p->quer != PQ_SITUACAO) || !agenda_registro || !sensepeca_data_local) return 0;
  dobrarAscii(p->obra, a, sizeof a);
  n = buscarNoCatalogo(p->obra, 8, 0, 1, 0, v);
  for (int i = 0; i < n; i++) {
    const AgItem *ag;
    PecaLocal l;
    dobrarAscii(v[i].titulo, b, sizeof b);
    if (strcmp(a, b) || !(ag = agenda_registro(v[i].imdb))) continue;
    memset(&l, 0, sizeof l);
    l.imdb = v[i].imdb; l.titulo = v[i].titulo; l.poster = v[i].poster;
    l.fundo = v[i].backdrop[0] ? v[i].backdrop : ag->fundo;
    l.status = ag->situacao >= 0 && ag->situacao <= AG_CANCELADA ? ST[ag->situacao] : "";
    l.dataProx = ag->dataProx; l.dataUlt = ag->dataUlt; l.t = ag->temporada; l.e = ag->episodio;
    return sensepeca_data_local(p, &l, hoje, out);
  }
  return 0;
}

static void pecaNoJob(SenseJob *j, int tem, const PecaPedido *p, const char *hoje, const char *pais) {
  if (!(j->temPeca = tem)) return;
  j->peca = *p;
  copiarTxt(j->pecaHoje, sizeof j->pecaHoje, hoje);
  copiarTxt(j->pecaPais, sizeof j->pecaPais, pais);
}

int senseacao_peca_pensando(PecaPedido *out) {
  int sim = 0;
  pthread_mutex_lock(&trava);
  if (estadoAtual == SENSE_EST_PENSANDO && jobAtual && jobAtual->temPeca && !jobAtual->cancelar) sim = 1;
  else if (estadoAtual == SENSE_EST_PRONTO && respAtual.peca.tipo) sim = 2;
  if (sim && out) *out = sim == 1 ? jobAtual->peca : respAtual.peca.pedido;
  pthread_mutex_unlock(&trava);
  return sim;
}

uint64_t senseacao_pedir_peca(const PecaPedido *p) {
  uint64_t g;
  if (!p || !p->frase[0] || !sensepeca_responder) return 0;
  pecaForcada = p;
  g = senseacao_pedir(p->frase);
  pecaForcada = NULL;
  return g;
}

uint64_t senseacao_repor_peca(const PecaResposta *p) {
  SenseResposta r;
  if (!p || !p->tipo) return 0;
  memset(&r, 0, sizeof r);
  r.peca = *p;
  pecaPublicar(&r);
  return entregarLocal(&r, perfis_ativo ? perfis_ativo() : 0, nv_perfil_sessao_ler(), 0);
}

uint64_t senseacao_pedir(const char *frase) {
  char limpa[SENSE_FRASE_MAX], norm[SENSE_FRASE_MAX];
  SensePedidoLocal pedLoc;
  int off, inf, seg, cons, sofa, pNow;
  uint64_t gNow;
  SenseByokProvedor byokProv;
  char baseUrl[440] = "", escFrase[520], escIdioma[32], escTela[48], escRestricoes[512];
  char corpoJson[1536];
  SenseResposta preLocal;
  PecaPedido peca;
  int temPeca;
  char hoje[12] = "", pais[8] = "BR";

  limparTextoSimples(frase, limpa, sizeof limpa);
  if (!limpa[0]) return 0;

  dobrarAscii(limpa, norm, sizeof norm);
  { int j = segundosAteDaFrase(norm);
    if (!j) j = janelaDeFrase(norm);
    if (j) senseacao_janela_definir(j); }   /* a hora fora da janela tambem encerra a anterior */
  pthread_mutex_lock(&trava);
  temRespAnterior = estadoAtual == SENSE_EST_PRONTO && respAtual.nBlocos > 0;
  if (temRespAnterior) {
    respAnterior = respAtual;
    respAntPerfil = perfis_ativo ? perfis_ativo() : 0;
    respAntSessao = nv_perfil_sessao_ler();
  }
  pthread_mutex_unlock(&trava);
  if (!pecaForcada && classificarPedidoLocal(limpa, norm, &pedLoc))
    return senseacao_pedir_local(pedLoc);

  temPeca = pecaDaFrase(limpa, &peca);
  pNow = perfis_ativo ? perfis_ativo() : 0;
  gNow = nv_perfil_sessao_ler();
  senseacao_resolver_local(limpa, &preLocal);

  off = (testeRedeOff >= 0) ? testeRedeOff : (rede_saude_offline ? rede_saude_offline() : 0);
  inf = (perfil_infantil_ativo && perfil_infantil_ativo()) ? 1 : 0;
  seg = (seguro_perfil_ativo && seguro_perfil_ativo()) ? 1 : 0;
  sofa = (sensesofa_ativo && sensesofa_ativo()) ? 1 : 0;
  cons = (farolconsent_estado && farolconsent_estado() == FAROL_CONSENT_SIM) ? 1 : 0;
  byokProv = sensebyok_provedor ? sensebyok_provedor() : SENSE_BYOK_SERVIDOR;
  // A selecao guiada (O7) e sempre local: nem servidor nem BYOK a respondem.
  // O mesmo para o que so a TV sabe: a obra do catalogo com o ponto salvo, os
  // parecidos com ela, a hora local e as leituras do player.
  int soLocal = !strcmp(preLocal.intencao, "escolha_guiada") || !strcmp(preLocal.intencao, "obra") ||
                !strcmp(preLocal.intencao, "parecidos") || !strcmp(preLocal.intencao, "janela") ||
                !strcmp(preLocal.intencao, "ajustes_tv") || !strcmp(preLocal.intencao, "ajustes_problema") ||
                (!strcmp(preLocal.intencao, "mudar_ajuste") && (preLocal.blocos[0].tipo == SENSE_B_TEXTO || !strcmp(preLocal.blocos[0].acaoChave, SENSE_CHAVE_MOTOR))) ||
                preLocal.blocos[0].tipo == SENSE_B_DIAG;

  // SERIES, PESSOAS E SAGAS: dado publico do TMDB, o mesmo que o Spotlight consulta, por isso nao
  // depende do consentimento do Sense. O perfil infantil e o seguro ficam no caminho local. A frase
  // que tambem pode ser outra coisa (`fraco`) cede a vez ao que so a TV sabe.
  if (inf || seg || (temPeca && peca.fraco && soLocal)) temPeca = 0;
  if (temPeca) {
    SenseResposta r;
    memset(&r, 0, sizeof r);
    pecaHoje(hoje, sizeof hoje);
    if (ondever_pais) ondever_pais(pais, sizeof pais);
    if (pecaDaAgenda(&peca, hoje, &r.peca)) { pecaPublicar(&r); return entregarLocal(&r, pNow, gNow, 1); }
    if (off && !peca.fraco && sensepeca_sem_rede) {
      sensepeca_sem_rede(&peca, 1, &r.peca);
      pecaPublicar(&r);
      return entregarLocal(&r, pNow, gNow, 1);
    }
    if (off) temPeca = 0;
  }

  const char *idi = (ajustes_tmdb_idioma && ajustes_tmdb_idioma()) ? ajustes_tmdb_idioma() : "pt-BR";
  const char *tel = (app_tela_nome && app_tela_nome()) ? app_tela_nome() : "home";

  if (byokProv != SENSE_BYOK_SERVIDOR || soLocal) {
    int temChave = (!soLocal && sensebyok_tem_chave && sensebyok_tem_chave(byokProv)) ? 1 : 0;
    unsigned caps = rede_pedido_capacidades ? rede_pedido_capacidades() : REDE_CAP_CORPO;
    int podeByok = !off && cons && !inf && !seg && !sofa && temChave &&
                   (caps & REDE_CAP_CORPO) && sensebyok_montar_envelope &&
                   sensebyok_copiar_chave_interna;
    if (!podeByok && !temPeca) {
      if (cons && !inf && !seg && !sofa && !soLocal)
        aplicarAvisoFallbackByok(&preLocal);
      return entregarLocal(&preLocal, pNow, gNow, 0);
    }

    SenseJob *j = calloc(1, sizeof *j);
    if (!j) return 0;
    copiarTxt(j->frase, sizeof j->frase, limpa);
    copiarTxt(j->idioma, sizeof j->idioma, idi);
    copiarTxt(j->tela, sizeof j->tela, tel);
    j->infantil = inf;
    j->consentiu = cons;
    j->preLocal = preLocal;
    pecaNoJob(j, temPeca, &peca, hoje, pais);
    if (podeByok) {
      escreverRestricoesJson(j->byokRestricoes, sizeof j->byokRestricoes, inf);
      j->byokProvedor = byokProv;
      j->byokRev = sensebyok_revisao ? sensebyok_revisao() : 0;
      j->byokCatRev = cat_revisao ? cat_revisao() : 0;
      j->byokCandN = coletarCandidatosByok(&preLocal, j->byokCands, j->byokTitulos, SENSE_BYOK_CAND_MAX);
    }
    return dispararJob(j, pNow, gNow);
  }

  if (!off && cons && !inf && !seg && !sofa && nv_rec_url_copiar) {
    nv_rec_url_copiar(baseUrl, sizeof baseUrl);
    size_t nb = strlen(baseUrl);
    while (nb > 0 && baseUrl[nb - 1] == '/') baseUrl[--nb] = 0;
  }

  // Sem rede / sem consentimento / infantil: entrega na hora sem spawn de fio
  if (!baseUrl[0]) {
    SenseJob *j = temPeca ? calloc(1, sizeof *j) : NULL;
    if (!j) return entregarLocal(&preLocal, pNow, gNow, 1);
    copiarTxt(j->frase, sizeof j->frase, limpa);
    j->preLocal = preLocal;
    pecaNoJob(j, 1, &peca, hoje, pais);
    return dispararJob(j, pNow, gNow);
  }

  jsonEscapar(limpa, escFrase, sizeof escFrase);
  jsonEscapar(idi, escIdioma, sizeof escIdioma);
  jsonEscapar(tel, escTela, sizeof escTela);
  escreverRestricoesJson(escRestricoes, sizeof escRestricoes, inf);
  int cw = snprintf(corpoJson, sizeof corpoJson,
                    "{\"frase\":%s,\"idioma\":%s,\"tela\":%s,\"infantil\":%s,\"privado\":%s,\"consentiu\":%s,\"sofa\":%s,\"restricoes\":%s}",
                    escFrase, escIdioma, escTela,
                    inf ? "true" : "false", seg ? "true" : "false", cons ? "true" : "false",
                    sofa ? "true" : "false", escRestricoes);
  if (cw <= 0 || (size_t)cw >= sizeof corpoJson) return 0;

  SenseJob *j = calloc(1, sizeof *j);
  if (!j) return 0;
  j->corpo = malloc((size_t)cw + 1);
  if (!j->corpo) { free(j); return 0; }
  memcpy(j->corpo, corpoJson, (size_t)cw + 1);
  j->nCorpo = (size_t)cw;
  copiarTxt(j->frase, sizeof j->frase, limpa);
  // pecas=1: esta versao sabe buscar o dado; o servidor pode responder so com o que foi perguntado.
  snprintf(j->url, sizeof j->url, "%s/v1/farol/assistente%s", baseUrl, sensepeca_responder ? "?pecas=1" : "");
  j->infantil = inf;
  j->consentiu = cons;
  j->preLocal = preLocal;
  pecaNoJob(j, temPeca, &peca, hoje, pais);
  if (!temPeca) {
    pecaHoje(j->pecaHoje, sizeof j->pecaHoje);
    copiarTxt(j->pecaPais, sizeof j->pecaPais, "BR");
    if (ondever_pais) ondever_pais(j->pecaPais, sizeof j->pecaPais);
  }
  return dispararJob(j, pNow, gNow);
}

int senseacao_pagina_atual(void) {
  int p, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  p = paginaAtual;
  pthread_mutex_unlock(&trava);
  return p;
}

int senseacao_pagina_total(void) {
  int t, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  t = paginaTotal;
  pthread_mutex_unlock(&trava);
  return t;
}

int senseacao_pagina_mover(int delta) {
  int mudou = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if ((saudeModo != 0 || e5Ativo || tvAtivo || mixAtivo) && paginaTotal > 1) {
    int novo = paginaAtual + delta;
    if (novo < 0) novo = 0;
    if (novo >= paginaTotal) novo = paginaTotal - 1;
    if (novo != paginaAtual) {
      paginaAtual = novo;
      geracaoAtual++;
      if (e5Ativo) e5PreencherPagina(e5Pool, e5PoolN, paginaAtual, e5SelN, &respAtual);
      else if (tvAtivo) preencherPaginaTv(&tvMatriz, tvAplicado, tvStatusMsg, paginaAtual, &respAtual);
      else if (mixAtivo) {
        // o aviso de fixado/desfeito e da acao, nao da pagina — virar a
        // pagina deixa a area limpa como nas pranchas (xL4PF).
        mixStatusMsg[0] = 0;
        preencherPaginaMix(&mixRes, mixFixado, mixStatusMsg, paginaAtual, mixReshuffled, &respAtual);
      }
      else preencherPaginaSaude(saudeCache, saudeCacheN, saudeModo, paginaAtual, &respAtual);
      respAtual.geracao = geracaoAtual;
      estadoAtual = SENSE_EST_PRONTO;
      acaoExecutadaGen = 1;
      mudou = 1;
    }
  }
  pthread_mutex_unlock(&trava);
  return mudou;
}

int senseacao_escolha5_ativo(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = e5Ativo;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_escolha5_contagem(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = e5Ativo ? e5SelN : 0;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_escolha5_selecionado(const char *tipo, const char *imdb) {
  int achou = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  if (!imdb || !imdb[0]) return 0;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (e5Ativo) {
    for (int i = 0; i < e5SelN; i++) {
      if (e5ChaveIgual(e5Sel[i].tipo, e5Sel[i].imdb, tipo, imdb)) {
        achou = 1;
        break;
      }
    }
  }
  pthread_mutex_unlock(&trava);
  return achou;
}

int senseacao_escolha5_alternar(const char *tipo, const char *imdb) {
  int ok = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  if (!imdb || !imdb[0]) return 0;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (e5Ativo) {
    int posSel = -1, inPool = 0;
    for (int i = 0; i < e5SelN; i++) {
      if (e5ChaveIgual(e5Sel[i].tipo, e5Sel[i].imdb, tipo, imdb)) {
        posSel = i;
        break;
      }
    }
    if (posSel >= 0) {
      for (int k = posSel; k + 1 < e5SelN; k++) e5Sel[k] = e5Sel[k + 1];
      e5SelN--;
      ok = 1;
    } else if (e5SelN < SENSE_E5_ALVO) {
      for (int i = 0; i < e5PoolN; i++) {
        if (e5ChaveIgual(e5Pool[i].tipo, e5Pool[i].imdb, tipo, imdb)) {
          copiarTxt(e5Sel[e5SelN].tipo, sizeof e5Sel[0].tipo, e5Pool[i].tipo);
          copiarTxt(e5Sel[e5SelN].imdb, sizeof e5Sel[0].imdb, e5Pool[i].imdb);
          e5SelN++;
          inPool = 1;
          break;
        }
      }
      ok = inPool;
    }
    if (ok) {
      geracaoAtual++;
      e5PreencherPagina(e5Pool, e5PoolN, paginaAtual, e5SelN, &respAtual);
      respAtual.geracao = geracaoAtual;
      estadoAtual = SENSE_EST_PRONTO;
      acaoExecutadaGen = 1;
    }
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

void senseacao_escolha5_descartar(void) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  e5Ativo = 0;
  e5PoolN = 0;
  e5SelN = 0;
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  paginaAtual = 0;
  paginaTotal = 0;
  memset(&respAtual, 0, sizeof respAtual);
  estadoAtual = SENSE_EST_LIVRE;
  geracaoAtual++;
  pthread_mutex_unlock(&trava);
}

int senseacao_voltar_resposta(void) {
  int ok = 0;
  pthread_mutex_lock(&trava);
  if (temRespAnterior && respAntPerfil == (perfis_ativo ? perfis_ativo() : 0) &&
      respAntSessao == nv_perfil_sessao_ler()) {
    geracaoAtual++;
    respAtual = respAnterior;
    respAtual.geracao = geracaoAtual;
    estadoAtual = SENSE_EST_PRONTO;
    temRespAnterior = 0;
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}
void senseacao_escolha5_guardar(void) {
  pthread_mutex_lock(&trava);
  if (e5Ativo) {
    int i;
    for (i = 0; i < e5SelN; i++) {
      copiarTxt(e5Rasc[i].tipo, sizeof e5Rasc[0].tipo, e5Sel[i].tipo);
      copiarTxt(e5Rasc[i].imdb, sizeof e5Rasc[0].imdb, e5Sel[i].imdb);
    }
    e5RascN = e5SelN;
    e5RascPerfil = perfis_ativo ? perfis_ativo() : 0;
    e5RascSessao = nv_perfil_sessao_ler();
  }
  pthread_mutex_unlock(&trava);
}
int senseacao_escolha5_concluir(void) {
  e5RascN = 0;   /* concluir encerra o rascunho */
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  int pEfetivo = (pNow >= 1 && pNow <= 8) ? pNow : 1;
  uint64_t gNow = nv_perfil_sessao_ler();
  struct { char tipo[8]; char imdb[64]; } selCopy[SENSE_E5_ALVO];
  CatItem itens5[SENSE_E5_ALVO];
  int achou5 = 0, totCat;
  SenseResposta resp;

  if (!e5PermitidoPerfil() || !farolsinal_calibrar_cinco || !cat_n || !cat_item)
    return 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!e5Ativo || e5SelN != SENSE_E5_ALVO) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  memcpy(selCopy, e5Sel, sizeof selCopy);
  pthread_mutex_unlock(&trava);

  totCat = cat_n();
  memset(itens5, 0, sizeof itens5);
  for (int k = 0; k < SENSE_E5_ALVO; k++) {
    int okItem = 0;
    for (int i = 0; i < totCat; i++) {
      const CatItem *ci = cat_item(i);
      if (!ci || !e5ChaveIgual(selCopy[k].tipo, selCopy[k].imdb, ci->tipo, ci->imdb))
        continue;
      if (!e5ItemValido(ci)) continue;
      if (cat_copiar_item) {
        if (!cat_copiar_item(i, &itens5[k])) continue;
      } else {
        itens5[k] = *ci;
      }
      okItem = 1;
      break;
    }
    if (!okItem) break;
    for (int j = 0; j < k; j++) {
      if (e5ChaveIgual(itens5[j].tipo, itens5[j].imdb,
                       itens5[k].tipo, itens5[k].imdb)) {
        okItem = 0;
        break;
      }
    }
    if (!okItem) break;
    achou5++;
  }
  if (achou5 != SENSE_E5_ALVO) return 0;
  if (!nv_perfil_sessao_atual(gNow)) return 0;

  if (!farolsinal_calibrar_cinco(pEfetivo, gNow, itens5, SENSE_E5_ALVO))
    return 0;
  if (!nv_perfil_sessao_atual(gNow)) return 0;

  memset(&resp, 0, sizeof resp);
  copiarTxt(resp.intencao, sizeof resp.intencao, "calibrar");
  copiarTxt(resp.fala, sizeof resp.fala, txtLoc(FT_SENSE_ESCOLHA5_PRONTO));
  resp.nBlocos = 1;
  resp.blocos[0].tipo = SENSE_B_ACAO;
  resp.blocos[0].acaoTipo = SENSE_AC_CALIBRAR_CINCO;
  resp.blocos[0].acaoExecutada = 1;
  copiarTxt(resp.blocos[0].cabecalho, sizeof resp.blocos[0].cabecalho,
            txtLoc(FT_SENSE_ESCOLHA5_TITULO));
  copiarTxt(resp.blocos[0].acaoResumo, sizeof resp.blocos[0].acaoResumo,
            txtLoc(FT_SENSE_ESCOLHA5_PRONTO));

  // Monta bloco imediato de recomendacoes ja calibradas pelo gosto novo.
  {
    SenseTitulo recs[SENSE_TITULOS_MAX];
    int nr = 0;
    if (farolsinal_modelo && farolgosto_peso && farolficha_ler_item &&
        farolacha_listar_rev && farolacha_item) {
      FarolGosto mod;
      if (farolsinal_modelo(&mod)) {
        uint16_t dia = farolsinal_dia_atual ? farolsinal_dia_atual() : 1;
        FarolAchado pool[SENSE_E5_POOL_MAX];
        unsigned rev = 0;
        int na = farolacha_listar_rev(FA_SURPRESA, 0, pool, SENSE_E5_POOL_MAX,
                                      (unsigned)pEfetivo + 6178277u, &rev);
        int candIdx[SENSE_E5_POOL_MAX], candScore[SENSE_E5_POOL_MAX], nc = 0;
        for (int i = 0; i < na; i++) {
          const CatItem *ci = farolacha_item(&pool[i], rev);
          FarolFicha f;
          int32_t sc = 0;
          int jaSeed = 0;
          if (!ci || !itemSeguroParaPerfil(ci) || !farolficha_ler_item(ci, &f))
            continue;
          for (int k = 0; k < SENSE_E5_ALVO; k++) {
            if (e5ChaveIgual(itens5[k].tipo, itens5[k].imdb, ci->tipo, ci->imdb)) {
              jaSeed = 1;
              break;
            }
          }
          if (jaSeed) continue;
          for (int j = 0; j < f.nGenero && j < FAROL_FICHA_GEN; j++)
            sc += farolgosto_peso(&mod, FG_DIM_GENERO, f.genero[j], dia);
          for (int j = 0; j < f.nPessoa && j < FAROL_FICHA_PESSOA; j++)
            sc += farolgosto_peso(&mod, FG_DIM_PESSOA, f.pessoa[j], dia);
          for (int j = 0; j < f.nTema && j < FAROL_FICHA_TEMA; j++)
            sc += farolgosto_peso(&mod, FG_DIM_TEMA, f.tema[j], dia);
          candIdx[nc] = pool[i].indice;
          candScore[nc] = sc;
          nc++;
        }
        for (int a = 0; a < nc; a++) {
          for (int b = a + 1; b < nc; b++) {
            if (candScore[b] > candScore[a]) {
              int ti = candIdx[a], ts = candScore[a];
              candIdx[a] = candIdx[b]; candScore[a] = candScore[b];
              candIdx[b] = ti; candScore[b] = ts;
            }
          }
        }
        for (int k = 0; k < nc && nr < SENSE_TITULOS_MAX; k++) {
          const CatItem *ci = cat_item(candIdx[k]);
          char mot[120];
          if (!ci) continue;
          if (ci->nota > 0 && ci->genero[0])
            snprintf(mot, sizeof mot, "%d%% · %.96s", ci->nota, ci->genero);
          else if (ci->genero[0])
            copiarTxt(mot, sizeof mot, ci->genero);
          else
            copiarTxt(mot, sizeof mot, ci->meta);
          preencherSenseTituloDeCat(candIdx[k], ci, mot, &recs[nr++]);
        }
      }
    }
    if (nr == 0 && farolacha_listar_rev && farolacha_item) {
      FarolAchado ach[SENSE_TITULOS_MAX];
      unsigned rev = 0;
      int na = farolacha_listar_rev(FA_SURPRESA, FAROL_ACHA_CURTO_PADRAO,
                                    ach, SENSE_TITULOS_MAX,
                                    (unsigned)pEfetivo + 6178277u, &rev);
      for (int i = 0; i < na && nr < SENSE_TITULOS_MAX; i++) {
        const CatItem *ci = farolacha_item(&ach[i], rev);
        char mot[120];
        if (!ci || !itemSeguroParaPerfil(ci)) continue;
        if (ci->nota > 0 && ci->genero[0])
          snprintf(mot, sizeof mot, "%d%% · %.96s", ci->nota, ci->genero);
        else if (ci->genero[0])
          copiarTxt(mot, sizeof mot, ci->genero);
        else
          copiarTxt(mot, sizeof mot, ci->meta);
        preencherSenseTituloDeCat(ach[i].indice, ci, mot, &recs[nr++]);
      }
    }
    if (nr == 0) nr = e5ColetarPool(recs, SENSE_TITULOS_MAX);
    if (nr > 0) {
      SenseBloco *bt = &resp.blocos[resp.nBlocos++];
      bt->tipo = SENSE_B_TITULOS;
      copiarTxt(bt->cabecalho, sizeof bt->cabecalho, txtLoc(FT_SENSE_PARA_AGORA));
      bt->nTitulos = nr;
      for (int i = 0; i < nr; i++) bt->titulos[i] = recs[i];
    }
  }

  {
    int pCur = perfis_ativo ? perfis_ativo() : 0;
    uint64_t gCur = nv_perfil_sessao_ler();
    pthread_mutex_lock(&trava);
    sincronizarSessaoSemTrava(pCur, gCur);
    if (pCur == pNow && gCur == gNow && e5Ativo) {
      e5Ativo = 0;
      e5PoolN = 0;
      e5SelN = 0;
      paginaAtual = 0;
      paginaTotal = 0;
      geracaoAtual++;
      respAtual = resp;
      respAtual.geracao = geracaoAtual;
      estadoAtual = SENSE_EST_PRONTO;
      acaoExecutadaGen = 1;
    }
    pthread_mutex_unlock(&trava);
  }
  registrarContextoTitulos(&resp);
  return 1;
}

int senseacao_sofa_ativo(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = sofaUiAtivo;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_sofa_slot_n(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = sofaUiAtivo ? sofaSlotN : 0;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_sofa_slot(int pos, int *indiceOut, char *nomeOut,
                        size_t cap, int *estadoOut, int *selOut) {
  int ok = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  if (indiceOut) *indiceOut = 0;
  if (nomeOut && cap) nomeOut[0] = 0;
  if (estadoOut) *estadoOut = SOFA_PART_LIVRE;
  if (selOut) *selOut = 0;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (sofaUiAtivo && pos >= 0 && pos < sofaSlotN) {
    if (indiceOut) *indiceOut = sofaSlots[pos].indice;
    if (nomeOut && cap) copiarTxt(nomeOut, cap, sofaSlots[pos].nome);
    if (estadoOut) *estadoOut = sofaSlots[pos].estado;
    if (selOut) {
      int idx = sofaSlots[pos].indice;
      *selOut = (sofaSlots[pos].elegivel && idx >= 1 && idx <= SENSE_SOFA_MAX &&
                 (sofaDraftMask & (1u << (idx - 1)))) ? 1 : 0;
    }
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int senseacao_sofa_selecionado(int indice) {
  int r = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  if (indice < 1 || indice > SENSE_SOFA_MAX) return 0;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (sofaUiAtivo) {
    for (int i = 0; i < sofaSlotN; i++) {
      if (sofaSlots[i].indice == indice && sofaSlots[i].elegivel &&
          (sofaDraftMask & (1u << (indice - 1)))) {
        r = 1;
        break;
      }
    }
  }
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_sofa_contagem(void) {
  int r = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (sofaUiAtivo) {
    for (int i = 0; i < sofaSlotN; i++) {
      int idx = sofaSlots[i].indice;
      if (sofaSlots[i].elegivel && idx >= 1 && idx <= SENSE_SOFA_MAX &&
          (sofaDraftMask & (1u << (idx - 1))))
        r++;
    }
  }
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_sofa_alternar(int indice) {
  int ok = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  if (indice < 1 || indice > SENSE_SOFA_MAX) return 0;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (sofaUiAtivo) {
    for (int i = 0; i < sofaSlotN; i++) {
      if (sofaSlots[i].indice == indice && sofaSlots[i].elegivel) {
        sofaDraftMask ^= (1u << (indice - 1));
        geracaoAtual++;
        montarRespostaSofaDeSlots(sofaDraftMask, &respAtual);
        respAtual.geracao = geracaoAtual;
        estadoAtual = SENSE_EST_PRONTO;
        acaoExecutadaGen = 1;
        ok = 1;
        break;
      }
    }
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int senseacao_sofa_combinar(void) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  uint64_t pSess = perfis_sessao_geracao ? perfis_sessao_geracao() : gNow;
  unsigned mask = 0, prevMask = 0;
  int prevFam = 0, cnt = 0;
  SenseSofa prev;
  SenseResposta resp;
  char exp[128];

  if (!sensesofa_definir) return 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (sofaUiAtivo) {
    for (int i = 0; i < sofaSlotN; i++) {
      int idx = sofaSlots[i].indice;
      if (sofaSlots[i].elegivel && idx >= 1 && idx <= SENSE_SOFA_MAX &&
          (sofaDraftMask & (1u << (idx - 1)))) {
        mask |= (1u << (idx - 1));
        cnt++;
      }
    }
  }
  pthread_mutex_unlock(&trava);
  if (cnt < 2) return 0;

  if (sensesofa_obter && sensesofa_obter(&prev)) {
    prevMask = prev.participantes;
    prevFam = prev.familia;
  }
  if (!sensesofa_definir(pSess, mask, prevFam)) return 0;
  if (farol_gosto_atualizado) farol_gosto_atualizado();

  memset(&resp, 0, sizeof resp);
  copiarTxt(resp.intencao, sizeof resp.intencao, "sofa");
  exp[0] = 0;
  if (sensesofa_explicacao && sensesofa_explicacao(exp, sizeof exp) && exp[0])
    copiarTxt(resp.fala, sizeof resp.fala, exp);
  else if (sensesofa_carregando && sensesofa_carregando())
    copiarTxt(resp.fala, sizeof resp.fala, txtLoc(FT_SENSE_SOFA_COMBINAR));
  else
    copiarTxt(resp.fala, sizeof resp.fala, txtLoc(FT_SENSE_SOFA_SEM_GOSTO));

  sofaDesde = testeRelogioFn ? (time_t)testeRelogioFn() : time(NULL);
  sofaDesdePerfil = pNow;
  { char resumo[160];
    copiarTxt(resumo, sizeof resumo, resp.fala);
    if (!sofaMontarSessao(mask, 0, &resp)) {   /* sem catalogo: so a explicacao */
      resp.nBlocos = 1;
      resp.blocos[0].tipo = SENSE_B_ACAO;
      resp.blocos[0].acaoTipo = SENSE_AC_SOFA;
      resp.blocos[0].acaoExecutada = 1;
      copiarTxt(resp.blocos[0].cabecalho, sizeof resp.blocos[0].cabecalho,
                txtLoc(FT_SENSE_SOFA_QUEM));
      copiarTxt(resp.blocos[0].acaoResumo, sizeof resp.blocos[0].acaoResumo, resp.fala);
    }
    resp.temUndo = 1;
    resp.undoDisponivel = 1;
    copiarTxt(resp.undoResumo, sizeof resp.undoResumo, resumo); }

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  geracaoAtual++;
  memset(&undoAtual, 0, sizeof undoAtual);
  undoAtual.ativa = 1;
  undoAtual.geracao = geracaoAtual;
  undoAtual.tipo = SENSE_AC_SOFA;
  undoAtual.perfil = pNow;
  undoAtual.sessao = gNow;
  undoAtual.sofaPrevMask = prevMask;
  undoAtual.sofaPrevFam = prevFam;
  respAtual = resp;
  respAtual.geracao = geracaoAtual;
  estadoAtual = SENSE_EST_PRONTO;
  acaoExecutadaGen = 1;
  pthread_mutex_unlock(&trava);
  registrarContextoTitulos(&resp);
  return 1;
}

int senseacao_sofa_encerrar(void) {
  return senseacao_pedir_local((SensePedidoLocal){ .tipo = SENSE_PED_SOFA, .arg = -1 }) != 0;
}

void senseacao_sofa_descartar(void) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  sofaUiAtivo = 0;
  sofaSlotN = 0;
  sofaDraftMask = 0;
  memset(&respAtual, 0, sizeof respAtual);
  estadoAtual = SENSE_EST_LIVRE;
  geracaoAtual++;
  pthread_mutex_unlock(&trava);
}

static const char *tvOpRotulo(AjSenseOp op) {
  if (ajustes_sense_op_rotulo) {
    const char *r = ajustes_sense_op_rotulo(op);
    if (r && r[0]) return txtLoc(r);
  }
  if (op == AJ_SENSE_OP_FONTE_HDR) return txtLoc(FT_SENSE_TV_HDR_DV);
  if (op == AJ_SENSE_OP_FONTE_PRIORIDADE) return txtLoc("A escolha automática prioriza");
  return "";
}

static const char *tvOpValor(AjSenseOp op, int idx) {
  if (ajustes_sense_op_valor_nome) {
    const char *v = ajustes_sense_op_valor_nome(op, idx);
    if (v && v[0]) return txtLoc(v);
  }
  if (op == AJ_SENSE_OP_FONTE_HDR) {
    static const char *const V_HDR[3] = { "Preferir", "Indiferente", "Evitar" };
    return (idx >= 0 && idx < 3) ? txtLoc(V_HDR[idx]) : "";
  }
  if (op == AJ_SENSE_OP_FONTE_PRIORIDADE) {
    static const char *const V_PRIO[4] = { "Equilíbrio", "Qualidade máxima", "Começar rápido", "Do addon" };
    return (idx >= 0 && idx < 4) ? txtLoc(V_PRIO[idx]) : "";
  }
  return "";
}

int senseacao_tv_ativo(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = tvAtivo;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_tv_aplicado(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = (tvAtivo && tvAplicado) ? 1 : 0;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_tv_proposta_n(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = tvAtivo ? tvMatriz.pacote.n : 0;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_tv_proposta_linha(int pos, char *dst, size_t cap) {
  AjSenseMudanca m;
  int ok = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  if (!dst || !cap) return 0;
  dst[0] = 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (tvAtivo && pos >= 0 && pos < tvMatriz.pacote.n && pos < AJ_SENSE_PACOTE_MAX) {
    m = tvMatriz.pacote.itens[pos];
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  if (!ok) return 0;

  snprintf(dst, cap, txtLoc(FT_SENSE_TV_MUDANCA),
           tvOpRotulo(m.op), tvOpValor(m.op, m.antes), tvOpValor(m.op, m.depois));
  return 1;
}

int senseacao_tv_linha_n(void) {
  int r = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (tvAtivo) {
    int total = tvMatriz.nLinhas;
    int ini = paginaAtual * SENSE_TV_POR_PAGINA;
    int fim = ini + SENSE_TV_POR_PAGINA;
    if (fim > total) fim = total;
    if (fim > ini) r = fim - ini;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_tv_linha(int pos, char *nomeOut, size_t nomeCap,
                       char *resOut, size_t resCap,
                       char *valOut, size_t valCap,
                       char *justOut, size_t justCap,
                       int *estadoOut) {
  SenseTvLinha ln;
  int ok = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();

  if (nomeOut && nomeCap) nomeOut[0] = 0;
  if (resOut && resCap) resOut[0] = 0;
  if (valOut && valCap) valOut[0] = 0;
  if (justOut && justCap) justOut[0] = 0;
  if (estadoOut) *estadoOut = 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (tvAtivo && pos >= 0 && pos < SENSE_TV_POR_PAGINA) {
    int idx = paginaAtual * SENSE_TV_POR_PAGINA + pos;
    if (idx >= 0 && idx < tvMatriz.nLinhas) {
      ln = tvMatriz.linhas[idx];
      ok = 1;
    }
  }
  pthread_mutex_unlock(&trava);
  if (!ok) return 0;

  if (nomeOut && nomeCap) copiarTxt(nomeOut, nomeCap, ln.nome);
  if (resOut && resCap) copiarTxt(resOut, resCap, ln.resultado);
  if (valOut && valCap) copiarTxt(valOut, valCap, ln.valor);
  if (justOut && justCap) copiarTxt(justOut, justCap, ln.justificativa);
  if (estadoOut) *estadoOut = (int)ln.estado;
  return 1;
}

int senseacao_tv_aplicar(void) {
  AjSensePacote pac;
  uint64_t genIni = 0;
  int pode = 0, r = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (tvAtivo && !tvAplicado && tvMatriz.pacote.n > 0) {
    pac = tvMatriz.pacote;
    genIni = geracaoAtual;
    pode = 1;
  }
  pthread_mutex_unlock(&trava);
  if (!pode || !ajustes_sense_aplicar) return 0;

  r = ajustes_sense_aplicar(&pac);

  pNow = perfis_ativo ? perfis_ativo() : 0;
  gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!tvAtivo || geracaoAtual != genIni ||
      sessaoPerfilAtual != pNow || sessaoGenAtual != gNow) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  if (r == 1) {
    tvAplicado = 1;
    copiarTxt(tvStatusMsg, sizeof tvStatusMsg, txtLoc(FT_SENSE_OV_CONCLUIDO));
  } else if (r == -1) {
    tvAplicado = 0;
    copiarTxt(tvStatusMsg, sizeof tvStatusMsg, txtLoc(FT_SENSE_TV_CONFLITO));
  } else {
    tvAplicado = 0;
    copiarTxt(tvStatusMsg, sizeof tvStatusMsg, txtLoc(FT_SENSE_OV_BLOQUEADO));
  }
  geracaoAtual++;
  preencherPaginaTv(&tvMatriz, tvAplicado, tvStatusMsg, paginaAtual, &respAtual);
  respAtual.geracao = geracaoAtual;
  estadoAtual = SENSE_EST_PRONTO;
  acaoExecutadaGen = 1;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_tv_desfazer_tudo(void) {
  AjSensePacote pac;
  uint64_t genIni = 0;
  int pode = 0, r = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (tvAtivo && tvAplicado && tvMatriz.pacote.n > 0) {
    pac = tvMatriz.pacote;
    genIni = geracaoAtual;
    pode = 1;
  }
  pthread_mutex_unlock(&trava);
  if (!pode || !ajustes_sense_desfazer) return 0;

  r = ajustes_sense_desfazer(&pac);

  pNow = perfis_ativo ? perfis_ativo() : 0;
  gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!tvAtivo || geracaoAtual != genIni ||
      sessaoPerfilAtual != pNow || sessaoGenAtual != gNow) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  if (r == 1) {
    tvAplicado = 0;
    copiarTxt(tvStatusMsg, sizeof tvStatusMsg, txtLoc(FT_SENSE_OV_DESFEITO));
  } else if (r == -1) {
    copiarTxt(tvStatusMsg, sizeof tvStatusMsg, txtLoc(FT_SENSE_TV_CONFLITO));
  } else {
    // Falha de escrita/fechamento/rename preserva undo ativo para nova tentativa.
    tvAplicado = 1;
    copiarTxt(tvStatusMsg, sizeof tvStatusMsg, txtLoc(FT_SENSE_FALHA_GRAVAR));
  }
  geracaoAtual++;
  preencherPaginaTv(&tvMatriz, tvAplicado, tvStatusMsg, paginaAtual, &respAtual);
  respAtual.geracao = geracaoAtual;
  estadoAtual = SENSE_EST_PRONTO;
  acaoExecutadaGen = 1;
  pthread_mutex_unlock(&trava);
  return r;
}

void senseacao_tv_descartar(void) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  limparTvSemTrava();
  memset(&respAtual, 0, sizeof respAtual);
  estadoAtual = SENSE_EST_LIVRE;
  geracaoAtual++;
  pthread_mutex_unlock(&trava);
}

int senseacao_mix_ativo(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = mixAtivo;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_mix_tipo(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = (int)mixTipoAtual;
  pthread_mutex_unlock(&trava);
  return r;
}

int senseacao_mix_fixado(void) {
  int r, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  r = mixAtivo ? mixFixado : 0;
  pthread_mutex_unlock(&trava);
  return r;
}

static int mixRedesenharLocked(SenseMixTipo tipo) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  unsigned seed;
  SenseMixResultado tmp;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!mixAtivo) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  seed = mixProximaSemente();
  pthread_mutex_unlock(&trava);

  executarSorteioMix(tipo, seed, &tmp);

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!mixAtivo || sessaoPerfilAtual != pNow || sessaoGenAtual != gNow) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  mixTipoAtual = tipo;
  mixSemente = seed;
  mixFixado = 0;
  mixReshuffled = 1;
  mixChaveFixada[0] = 0;
  mixStatusMsg[0] = 0;
  mixRes = tmp;
  paginaAtual = 0;
  paginaTotal = tmp.n > SENSE_MIX_POR_PAGINA ? 2 : 1;
  geracaoAtual++;
  preencherPaginaMix(&mixRes, 0, "", 0, mixReshuffled, &respAtual);
  respAtual.geracao = geracaoAtual;
  estadoAtual = SENSE_EST_PRONTO;
  acaoExecutadaGen = 1;
  pthread_mutex_unlock(&trava);
  return 1;
}

int senseacao_mix_sortear_outro(void) {
  int t = senseacao_mix_tipo();
  if (t < 0 || t >= SENSE_MIX_N) t = SENSE_MIX_COMEDIA;
  return mixRedesenharLocked((SenseMixTipo)t);
}

int senseacao_mix_trocar_tipo(int mixTipo) {
  if (mixTipo < 0 || mixTipo >= SENSE_MIX_N) mixTipo = SENSE_MIX_COMEDIA;
  return mixRedesenharLocked((SenseMixTipo)mixTipo);
}

int senseacao_mix_fixar_home(void) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  SenseMixResultado localRes;
  SensePoliticaSnap snap;
  FarolUsrItem usr[FAROL_USR_FIL_ITENS];
  char chave[64] = "";
  const char *titMix, *tagMix;
  int ni, st, ja = 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!mixAtivo) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  if (blocoTravadoParaMutacao(SENSE_AC_MIX)) {
    copiarTxt(mixStatusMsg, sizeof mixStatusMsg, txtLoc(FT_SENSE_OV_BLOQUEADO));
    geracaoAtual++;
    preencherPaginaMix(&mixRes, mixFixado, mixStatusMsg, paginaAtual, mixReshuffled, &respAtual);
    respAtual.geracao = geracaoAtual;
    estadoAtual = SENSE_EST_PRONTO;
    pthread_mutex_unlock(&trava);
    return 0;
  }
  localRes = mixRes;
  pthread_mutex_unlock(&trava);

  memset(&snap, 0, sizeof snap);
  if (sensepolitica_atual) sensepolitica_atual(&snap);
  if (sensemix_revalidar_resultado) sensemix_revalidar_resultado(&localRes, &snap.pol);

  if (localRes.n <= 0 || !sensemix_para_usr_itens || !farol_fileira_usuario_criar_estrito) {
    pthread_mutex_lock(&trava);
    sincronizarSessaoSemTrava(pNow, gNow);
    if (mixAtivo && sessaoPerfilAtual == pNow && sessaoGenAtual == gNow) {
      mixRes = localRes;
      paginaTotal = localRes.n > SENSE_MIX_POR_PAGINA ? 2 : 1;
      if (paginaAtual >= paginaTotal) paginaAtual = paginaTotal - 1;
      copiarTxt(mixStatusMsg, sizeof mixStatusMsg, txtLoc(FT_SENSE_DADOS_MUDARAM));
      geracaoAtual++;
      preencherPaginaMix(&mixRes, mixFixado, mixStatusMsg, paginaAtual, mixReshuffled, &respAtual);
      respAtual.geracao = geracaoAtual;
      estadoAtual = SENSE_EST_PRONTO;
    }
    pthread_mutex_unlock(&trava);
    return 0;
  }

  ni = sensemix_para_usr_itens(&localRes, usr, FAROL_USR_FIL_ITENS);
  titMix = sensemix_titulo_pt ? txtLoc(sensemix_titulo_pt(localRes.tipo))
                              : txtLoc(FT_SENSE_MIX_TITULO);
  tagMix = sensemix_tag_fileira ? sensemix_tag_fileira(localRes.tipo)
                                : "sense_usr_mix";
  st = (ni > 0) ? farol_fileira_usuario_criar_estrito(titMix, tagMix, usr, ni,
                                                      chave, sizeof chave, &ja)
                : FAROL_USR_INVALIDO;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!mixAtivo || sessaoPerfilAtual != pNow || sessaoGenAtual != gNow) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  mixRes = localRes;
  paginaTotal = localRes.n > SENSE_MIX_POR_PAGINA ? 2 : 1;
  if (paginaAtual >= paginaTotal) paginaAtual = paginaTotal - 1;
  if (st == FAROL_USR_OK) {
    mixFixado = 1;
    copiarTxt(mixChaveFixada, sizeof mixChaveFixada, chave);
    if (home_fm1_iniciar) home_fm1_iniciar(chave);   /* F-M1 na Home */
    copiarTxt(mixStatusMsg, sizeof mixStatusMsg, txtLoc(FT_SENSE_MIX_FIXADO));
    geracaoAtual++;
    memset(&undoAtual, 0, sizeof undoAtual);
    undoAtual.ativa = 1;
    undoAtual.geracao = geracaoAtual;
    undoAtual.tipo = SENSE_AC_MIX;
    undoAtual.perfil = pNow;
    undoAtual.sessao = gNow;
    copiarTxt(undoAtual.fileiraChave, sizeof undoAtual.fileiraChave, chave);
    preencherPaginaMix(&mixRes, 1, mixStatusMsg, paginaAtual, mixReshuffled, &respAtual);
    respAtual.geracao = geracaoAtual;
    estadoAtual = SENSE_EST_PRONTO;
    pthread_mutex_unlock(&trava);
    return 1;
  }
  if (st == FAROL_USR_CHEIA)
    copiarTxt(mixStatusMsg, sizeof mixStatusMsg, txtLoc(FT_SENSE_MIX_HOME_CHEIA));
  else if (st == FAROL_USR_FALHA_GRAVAR)
    copiarTxt(mixStatusMsg, sizeof mixStatusMsg, txtLoc(FT_SENSE_FALHA_GRAVAR));
  else
    copiarTxt(mixStatusMsg, sizeof mixStatusMsg, txtLoc(FT_SENSE_OV_BLOQUEADO));
  geracaoAtual++;
  preencherPaginaMix(&mixRes, mixFixado, mixStatusMsg, paginaAtual, mixReshuffled, &respAtual);
  respAtual.geracao = geracaoAtual;
  estadoAtual = SENSE_EST_PRONTO;
  pthread_mutex_unlock(&trava);
  return 0;
}

int senseacao_mix_desfazer_fixar(void) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  char chave[64] = "";
  int rem = 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!mixAtivo || !mixFixado || !mixChaveFixada[0]) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  copiarTxt(chave, sizeof chave, mixChaveFixada);
  pthread_mutex_unlock(&trava);

  if (farol_fileira_usuario_remover)
    rem = farol_fileira_usuario_remover(chave);
  if (!rem) return 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (mixAtivo && !strcmp(mixChaveFixada, chave)) {
    mixFixado = 0;
    mixChaveFixada[0] = 0;
    if (undoAtual.ativa && undoAtual.tipo == SENSE_AC_MIX &&
        !strcmp(undoAtual.fileiraChave, chave))
      undoAtual.ativa = 0;
    copiarTxt(mixStatusMsg, sizeof mixStatusMsg, txtLoc(FT_SENSE_OV_DESFEITO));
    geracaoAtual++;
    preencherPaginaMix(&mixRes, 0, mixStatusMsg, paginaAtual, mixReshuffled, &respAtual);
    respAtual.geracao = geracaoAtual;
    respAtual.temUndo = 1;
    respAtual.undoDisponivel = 0;
    respAtual.undoDesfeito = 1;
    estadoAtual = SENSE_EST_PRONTO;
  }
  pthread_mutex_unlock(&trava);
  return 1;
}

int senseacao_mix_revalidar_titulo(int slotIdx, int *catIdxOut,
                                   int *tempOut, int *epOut) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  SenseMixTipo tipo = SENSE_MIX_COMEDIA;
  SenseMixItem slot;
  SensePoliticaSnap snap;
  int absIdx, idxVivo = -1, ok = 0;

  if (catIdxOut) *catIdxOut = -1;
  if (tempOut) *tempOut = 0;
  if (epOut) *epOut = 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (!mixAtivo || slotIdx < 0) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  absIdx = paginaAtual * SENSE_MIX_POR_PAGINA + slotIdx;
  if (absIdx < 0 || absIdx >= mixRes.n) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  tipo = mixTipoAtual;
  slot = mixRes.itens[absIdx];
  pthread_mutex_unlock(&trava);

  memset(&snap, 0, sizeof snap);
  if (sensepolitica_atual) sensepolitica_atual(&snap);
  if (sensemix_revalidar_item)
    ok = sensemix_revalidar_item(tipo, &slot, &snap.pol, &idxVivo);
  if (ok && idxVivo >= 0) {
    if (catIdxOut) *catIdxOut = idxVivo;
    if (tempOut) *tempOut = slot.temEp ? slot.temporada : 0;
    if (epOut) *epOut = slot.temEp ? slot.episodio : 0;
    return 1;
  }

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (mixAtivo && sessaoPerfilAtual == pNow && sessaoGenAtual == gNow) {
    copiarTxt(mixStatusMsg, sizeof mixStatusMsg, txtLoc(FT_SENSE_DADOS_MUDARAM));
    geracaoAtual++;
    preencherPaginaMix(&mixRes, mixFixado, mixStatusMsg, paginaAtual, mixReshuffled, &respAtual);
    respAtual.geracao = geracaoAtual;
    estadoAtual = SENSE_EST_PRONTO;
  }
  pthread_mutex_unlock(&trava);
  return 0;
}

void senseacao_mix_descartar(void) {
  int pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  limparMixSemTrava();
  memset(&respAtual, 0, sizeof respAtual);
  estadoAtual = SENSE_EST_LIVRE;
  geracaoAtual++;
  pthread_mutex_unlock(&trava);
}

int senseacao_retomar_addon(const char *chave) {
  int modo = 0, ok = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  if (!chave || !chave[0] || !sensesaude_retomar_addon) return 0;

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  modo = saudeModo;
  pthread_mutex_unlock(&trava);

  ok = sensesaude_retomar_addon(chave);
  if (ok && modo != 0) {
    SenseSaudeLinha tmp[SENSE_SAUDE_CACHE_MAX];
    unsigned rev = 0;
    int n = coletarLinhasSaude(modo, tmp, SENSE_SAUDE_CACHE_MAX, &rev);
    pthread_mutex_lock(&trava);
    sincronizarSessaoSemTrava(pNow, gNow);
    if (saudeModo == modo && sessaoPerfilAtual == pNow && sessaoGenAtual == gNow) {
      int totalPags = n > 0 ? (n + SENSE_SAUDE_POR_PAGINA - 1) / SENSE_SAUDE_POR_PAGINA : 1;
      if (n > 0) memcpy(saudeCache, tmp, sizeof tmp[0] * (size_t)n);
      saudeCacheN = n;
      saudeCacheRev = rev;
      paginaTotal = totalPags;
      if (paginaAtual >= paginaTotal) paginaAtual = paginaTotal - 1;
      if (paginaAtual < 0) paginaAtual = 0;
      geracaoAtual++;
      preencherPaginaSaude(saudeCache, saudeCacheN, saudeModo, paginaAtual, &respAtual);
      respAtual.geracao = geracaoAtual;
      estadoAtual = SENSE_EST_PRONTO;
      acaoExecutadaGen = 1;
    }
    pthread_mutex_unlock(&trava);
  }
  return ok;
}

/* D8-06/09: depois do Desfazer da Saude a lista do painel se refaz. */
void senseacao_saude_atualizar(void) {
  int modo, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  SenseSaudeLinha tmp[SENSE_SAUDE_CACHE_MAX];
  unsigned rev = 0;
  int n;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  modo = saudeModo;
  pthread_mutex_unlock(&trava);
  if (modo == 0) return;
  n = coletarLinhasSaude(modo, tmp, SENSE_SAUDE_CACHE_MAX, &rev);
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (saudeModo == modo && sessaoPerfilAtual == pNow && sessaoGenAtual == gNow) {
    int totalPags = n > 0 ? (n + SENSE_SAUDE_POR_PAGINA - 1) / SENSE_SAUDE_POR_PAGINA : 1;
    if (n > 0) memcpy(saudeCache, tmp, sizeof tmp[0] * (size_t)n);
    saudeCacheN = n;
    saudeCacheRev = rev;
    paginaTotal = totalPags;
    if (paginaAtual >= paginaTotal) paginaAtual = paginaTotal - 1;
    if (paginaAtual < 0) paginaAtual = 0;
    geracaoAtual++;
    preencherPaginaSaude(saudeCache, saudeCacheN, saudeModo, paginaAtual, &respAtual);
    respAtual.geracao = geracaoAtual;
    estadoAtual = SENSE_EST_PRONTO;
  }
  pthread_mutex_unlock(&trava);
}

static void filtrarBlocosPorPolitica(SenseResposta *r) {
  if (!r || !cat_indice_por_imdb || !cat_copiar_item) return;
  for (int b = 0; b < r->nBlocos; b++) {
    SenseBloco *bl = &r->blocos[b];
    if (bl->nTitulos <= 0) continue;
    int w = 0;
    for (int i = 0; i < bl->nTitulos; i++) {
      SenseTitulo *st = &bl->titulos[i];
      CatItem ci;
      int achou = st->imdb[0] ? copiarTituloConfirmado(st, &ci)
                              : st->catIndice >= 0 && cat_copiar_item(st->catIndice, &ci);
      if (achou && !itemSeguroParaPerfil(&ci)) continue;
      if (w != i) bl->titulos[w] = *st;
      w++;
    }
    bl->nTitulos = w;
  }
}

static int revalidarByokNoCatalogo(SenseResposta *r, unsigned revEsperada) {
  int revMudou = (cat_revisao && revEsperada && cat_revisao() != revEsperada);
  int temCat = (cat_copiar_por_id != NULL) || (cat_indice_por_imdb && cat_copiar_item);
  int perdeuRef = 0, wB = 0;
  if (!r || !temCat) return !revMudou;

  for (int b = 0; b < r->nBlocos; b++) {
    SenseBloco *bl = &r->blocos[b];
    if (bl->tipo == SENSE_B_TITULOS || bl->tipo == SENSE_B_COMPARAR || bl->tipo == SENSE_B_FICHA) {
      int wT = 0;
      for (int i = 0; i < bl->nTitulos; i++) {
        SenseTitulo *st = &bl->titulos[i];
        CatItem ci;
        int idx = -1, achou = 0;
        if (cat_copiar_por_id && st->imdb[0]) {
          achou = cat_copiar_por_id(st->imdb, st->tipo, &ci);
          if (achou && cat_indice_por_imdb) idx = cat_indice_por_imdb(st->imdb);
        } else if (cat_indice_por_imdb && cat_copiar_item && st->imdb[0]) {
          idx = cat_indice_por_imdb(st->imdb);
          if (idx >= 0) achou = cat_copiar_item(idx, &ci);
        }
        if (!achou || !itemSeguroParaPerfil(&ci)) {
          perdeuRef = 1;
          continue;
        }
        preencherSenseTituloDeCat(idx >= 0 ? idx : st->catIndice, &ci, st->motivo, &bl->titulos[wT++]);
      }
      bl->nTitulos = wT;
      if ((bl->tipo == SENSE_B_FICHA && bl->nTitulos < 1) ||
          (bl->tipo == SENSE_B_TITULOS && bl->nTitulos < 1) ||
          (bl->tipo == SENSE_B_COMPARAR && bl->nTitulos < 2)) {
        perdeuRef = 1;
        continue;
      }
    }
    if (wB != b) r->blocos[wB] = *bl;
    wB++;
  }
  r->nBlocos = wB;
  if (revMudou && perdeuRef) return 0;
  return r->nBlocos > 0;
}

// O2-01 no palco: a resposta sobre UMA obra e capa + frase + texto. A ficha (do
// motor local, do servidor ou do BYOK) empresta a capa e os fatos viram a linha
// final do texto; a fileira "Abrir agora" de um titulo so vira a pilula Abrir.
static void fichaComoResposta(SenseResposta *r) {
  SenseBloco *b = &r->blocos[0], *f;
  int ja = b->tipo == SENSE_B_TEXTO && r->nBlocos == 2 && r->blocos[1].tipo == SENSE_B_FICHA;
  char linha[320] = "", sg[80];
  size_t u;
  if (r->nBlocos < 1) return;
  f = ja ? &r->blocos[1] : b;
  if (f->tipo != SENSE_B_FICHA || f->nTitulos != 1 || !f->titulos[0].poster[0]) return;
  if (!ja && r->nBlocos > 1 && !(r->nBlocos == 2 && r->blocos[1].tipo == SENSE_B_TITULOS && r->blocos[1].nTitulos == 1 &&
                                !strcmp(r->blocos[1].titulos[0].imdb, f->titulos[0].imdb))) return;
  for (int k = 0; k < f->nFatos; k++) {
    u = strlen(linha);
    if (u + strlen(f->fatos[k][1]) + 8 < sizeof linha) snprintf(linha + u, sizeof linha - u, "%s%s", u ? "   ·   " : "", f->fatos[k][1]);
  }
  if (ja) { b->titulos[0] = f->titulos[0]; b->nTitulos = 1; }
  else b->tipo = SENSE_B_TEXTO;
  u = strlen(b->corpo);
  if (linha[0]) snprintf(b->corpo + u, sizeof b->corpo - u, "%s%s", u ? "\n" : "", linha);
  b->nFatos = 0;
  r->nBlocos = 1;
  atalhoAbrir(b->titulos[0].titulo, sg, sizeof sg);
  if (r->nSugestoes > 1) r->nSugestoes = 1;   /* ECIpi: duas pilulas, uma fileira */
  memmove(r->sugestoes[1], r->sugestoes[0], sizeof r->sugestoes[0] * (size_t)r->nSugestoes);
  copiarTxt(r->sugestoes[0], sizeof r->sugestoes[0], sg);
  r->nSugestoes++;
}

static SenseEstado lerEstado(SenseResposta *out, int overlay) {
  SenseEstado st;
  SenseResposta tmp;
  int executar = 0, pNow = perfis_ativo ? perfis_ativo() : 0;
  uint64_t gNow = nv_perfil_sessao_ler();
  int ehByokSrv = 0;
  unsigned byokRev = 0;
  SenseResposta byokFb;
  memset(&byokFb, 0, sizeof byokFb);

  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(pNow, gNow);
  if (lentoGen && estadoAtual == SENSE_EST_PENSANDO && lentoGen == geracaoAtual && agoraMs() >= lentoFim) {
    /* roteiro "falha": a rede e o motor local falharam (I2-01/O1-06) */
    if (roteiro_sense_falha && roteiro_sense_falha()) {
      memset(&respAtual, 0, sizeof respAtual);
      respAtual.geracao = geracaoAtual;
      estadoAtual = SENSE_EST_ERRO;
    } else estadoAtual = SENSE_EST_PRONTO;
    lentoGen = 0; }
  st = estadoAtual;
  if (st == SENSE_EST_PRONTO) {
    if (undoAtual.ativa && undoAtual.tipo == SENSE_AC_REGRAS &&
        senseregras_revisao && senseregras_revisao() != undoAtual.regrasRevDepois) {
      undoAtual.ativa = 0;
      respAtual.undoDisponivel = 0;
    }
    tmp = respAtual;
    if (!acaoExecutadaGen) {
      acaoExecutadaGen = 1;
      executar = 1;
      if (byokRespAtiva && byokRespGen == tmp.geracao) {
        ehByokSrv = 1;
        byokRev = byokRespCatRev;
        byokFb = byokRespFallback;
      }
    }
  }
  if (overlay && st == SENSE_EST_ERRO) tmp = respAtual;
  pthread_mutex_unlock(&trava);

  if (executar) {
    if (ehByokSrv && !revalidarByokNoCatalogo(&tmp, byokRev)) {
      uint64_t savedGen = tmp.geracao;
      tmp = byokFb;
      tmp.geracao = savedGen;
      aplicarAvisoFallbackByok(&tmp);
    }
    filtrarBlocosPorPolitica(&tmp);
    int confirmaLista = 0;
    for (int i = 0; overlay && i < tmp.nBlocos; i++) {
      SenseBloco *bl = &tmp.blocos[i];
      if (bl->tipo != SENSE_B_ACAO) continue;
      if (bl->acaoTipo != SENSE_AC_CRIAR_LISTA || bl->acaoExecutada || bl->acaoDesfeita) break;
      confirmaLista = !blocoTravadoParaMutacao(bl->acaoTipo);
      if (confirmaLista && !bl->nTitulos) {
        for (int b = 0; b < tmp.nBlocos && bl->nTitulos < SENSE_TITULOS_MAX; b++) {
          if (tmp.blocos[b].tipo != SENSE_B_TITULOS) continue;
          for (int t = 0; t < tmp.blocos[b].nTitulos && bl->nTitulos < SENSE_TITULOS_MAX; t++)
            bl->titulos[bl->nTitulos++] = tmp.blocos[b].titulos[t];
        }
      }
      if (confirmaLista) {
        snprintf(tmp.fala, sizeof tmp.fala, txtLoc(SENSE_LISTA_PERGUNTA),
                 bl->acaoAlvo[0] ? bl->acaoAlvo : "Sense");
      }
      break;
    }
    if (!confirmaLista) senseacao_executar_acao(&tmp);
    for (int i = 0; !confirmaLista && i < tmp.nBlocos; i++) {
      const SenseBloco *bl = &tmp.blocos[i];
      if (bl->tipo != SENSE_B_ACAO) continue;
      if (!bl->acaoExecutada && !bl->acaoBloqueada && !bl->acaoDesfeita &&
          bl->acaoTipo != SENSE_AC_NENHUMA &&
          bl->acaoTipo != SENSE_AC_RETOMAR_ADDON && bl->acaoTipo != SENSE_AC_AVALIAR_TV &&
          bl->acaoTipo != SENSE_AC_REGRAS)
        copiarTxt(tmp.fala, sizeof tmp.fala, i18n("Não foi possível agora. Tente novamente."));
      if (!bl->acaoExecutada) pecaFileiraFeita(&tmp, NULL);
      break;
    }
    registrarContextoTitulos(&tmp);
    pNow = perfis_ativo ? perfis_ativo() : 0;
    gNow = nv_perfil_sessao_ler();
    pthread_mutex_lock(&trava);
    sincronizarSessaoSemTrava(pNow, gNow);
    if (estadoAtual == SENSE_EST_PRONTO && respAtual.geracao == tmp.geracao &&
        sessaoPerfilAtual == pNow && sessaoGenAtual == gNow) {
      respAtual = tmp;
    } else {
      st = estadoAtual;
      tmp = respAtual;
    }
    pthread_mutex_unlock(&trava);
  }

  if (out) {
    if (overlay && st == SENSE_EST_ERRO && !strcmp(tmp.intencao, "prazo_servidor")) {
      tmp.nBlocos = 1;
      snprintf(tmp.blocos[0].corpo, sizeof tmp.blocos[0].corpo,
               "%s %s", txtLoc(SENSE_OVERLAY_PRAZO), txtLoc(SENSE_OVERLAY_FALHOU));
    }
    if (st == SENSE_EST_PRONTO || (overlay && st == SENSE_EST_ERRO)) {
      *out = tmp;
      if (overlay) fichaComoResposta(out);
    }
    else memset(out, 0, sizeof *out);
  }
  return st;
}

SenseEstado senseacao_estado(SenseResposta *out) { return lerEstado(out, 0); }

SenseEstado senseacao_overlay_estado(SenseResposta *out) { return lerEstado(out, 1); }

// Chamadas pelo overlay no fio principal, assim como o executor e o undo.
static SenseBloco *listaDaGeracao(uint64_t geracao) {
  if (estadoAtual != SENSE_EST_PRONTO || respAtual.geracao != geracao) return NULL;
  for (int b = 0; b < respAtual.nBlocos; b++) {
    SenseBloco *bl = &respAtual.blocos[b];
    if (bl->tipo == SENSE_B_ACAO)
      return bl->acaoTipo == SENSE_AC_CRIAR_LISTA ? bl : NULL;
  }
  return NULL;
}

int senseacao_overlay_lista(uint64_t geracao, int criar) {
  int perfil = perfis_ativo ? perfis_ativo() : 0;
  uint64_t sessao = nv_perfil_sessao_ler();
  SenseResposta pendente;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(perfil, sessao);
  SenseBloco *lista = listaDaGeracao(geracao);
  int pode = lista && !lista->acaoExecutada && !lista->acaoDesfeita && !lista->acaoBloqueada;
  if (pode) {
    if (criar) pendente = respAtual;
    else {
      lista->acaoDesfeita = 1;
      copiarTxt(respAtual.fala, sizeof respAtual.fala, txtLoc(SENSE_LISTA_DESFEITA));
    }
  }
  pthread_mutex_unlock(&trava);
  if (!pode || !criar) return pode;

  filtrarBlocosPorPolitica(&pendente);
  int ok = senseacao_executar_acao(&pendente);
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(perfil, sessao);
  lista = listaDaGeracao(geracao);
  if (lista) {
    respAtual = pendente;
    if (ok || lista->acaoBloqueada)
      copiarTxt(respAtual.fala, sizeof respAtual.fala, lista->acaoResumo);
    else {
      memset(&respAtual, 0, sizeof respAtual);
      respAtual.geracao = geracao;
      estadoAtual = SENSE_EST_ERRO;
    }
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

// O8-04: a gravacao falhou e a pessoa pediu de novo. Volta a mesma resposta, com
// os mesmos titulos, para senseacao_overlay_lista tentar outra vez.
void senseacao_overlay_refazer(const SenseResposta *r) {
  int perfil = perfis_ativo ? perfis_ativo() : 0;
  uint64_t sessao = nv_perfil_sessao_ler();
  if (!r) return;
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(perfil, sessao);
  if (respAtual.geracao == r->geracao) { respAtual = *r; estadoAtual = SENSE_EST_PRONTO; }
  pthread_mutex_unlock(&trava);
}

int senseacao_overlay_resultados(uint64_t geracao) {
  int perfil = perfis_ativo ? perfis_ativo() : 0;
  uint64_t sessao = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  sincronizarSessaoSemTrava(perfil, sessao);
  SenseBloco *lista = listaDaGeracao(geracao);
  int ok = lista && lista->acaoDesfeita;
  if (ok) {
    int temResultados = 0;
    for (int b = 0; b < respAtual.nBlocos; b++)
      if (respAtual.blocos[b].tipo == SENSE_B_TITULOS && respAtual.blocos[b].nTitulos > 0)
        temResultados = 1;
    if (temResultados || !lista->nTitulos) {
      int i = (int)(lista - respAtual.blocos);
      respAtual.nBlocos--;
      memmove(lista, lista + 1, (size_t)(respAtual.nBlocos - i) * sizeof *lista);
    } else {
      lista->tipo = SENSE_B_TITULOS;
      copiarTxt(lista->cabecalho, sizeof lista->cabecalho, txtLoc("Sugestões no seu catálogo"));
    }
    copiarTxt(respAtual.fala, sizeof respAtual.fala, txtLoc("Sugestões no seu catálogo"));
    respAtual.temUndo = respAtual.undoDisponivel = respAtual.undoDesfeito = 0;
    respAtual.undoResumo[0] = 0;
    if (!respAtual.nBlocos) estadoAtual = SENSE_EST_LIVRE;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int senseacao_consumir_navegacao(char *destinoOut, size_t cap) {
  int ok = 0;
  if (destinoOut && cap) destinoOut[0] = 0;
  pthread_mutex_lock(&trava);
  if (navPendente[0]) {
    if (destinoOut && cap) copiarTxt(destinoOut, cap, navPendente);
    navPendente[0] = 0;
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int senseacao_titulos_ctx(SenseTitulo *out, int max) {
  int n = 0;
  if (!out || max < 1) return 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < nLastTitulos && n < max; i++) out[n++] = lastTitulos[i];
  pthread_mutex_unlock(&trava);
  return n;
}

void senseacao_teste_rede_desligada(int off) { testeRedeOff = off; }
void senseacao_teste_relogio(long long (*fn)(void)) { testeRelogioFn = fn; }

#ifdef NV_SHOT_HOOKS
// As capturas do Pensando (nX81D) precisam da fala/legenda do job mesmo com
// senseacao_estado() esvaziando `out` fora do PRONTO — contrato de producao
// intocado: este gancho so existe em builds de captura.
void senseacao_shot_resp(SenseResposta *out) {
  if (!out) return;
  pthread_mutex_lock(&trava);
  *out = respAtual;
  pthread_mutex_unlock(&trava);
}
void senseacao_shot_definir_estado(SenseEstado estado, const SenseResposta *resp) {
  pthread_mutex_lock(&trava);
  if (jobAtual) jobAtual->cancelar = 1;
  estadoAtual = estado;
  if (resp) respAtual = *resp;
  else memset(&respAtual, 0, sizeof respAtual);
  geracaoAtual = respAtual.geracao;
  sessaoPerfilAtual = perfis_ativo ? perfis_ativo() : 0;
  sessaoGenAtual = nv_perfil_sessao_ler();
  acaoExecutadaGen = (estado == SENSE_EST_PRONTO);
  pthread_mutex_unlock(&trava);
}
#endif
