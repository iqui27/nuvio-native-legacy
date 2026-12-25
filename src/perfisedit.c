// Gerenciar perfis — ver perfisedit.h para o porquê do modal.
// Fluxo 07 · G-08 a G-13: grade «Gerenciar perfis», ações do perfil, cor 4×4,
// confirmação com foco inicial em Manter e o formulário «Adicionar perfil».
#include "perfisedit.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "perfilregras.h"
#include "juntosui.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "anim.h"
#include "layout.h"
#include "idioma.h"
#include "ajustes.h"
#include "ponteiro.h"
#include "sessao.h"
#include <ctype.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include <stdlib.h>
#include "perfis_ui.h"
#include "fluxo00_ui.h"
#include "modal21.h"
#include "avatar_store.h"
#include "avatar_studio.h"
#include "movimento.h"
#include "movfoco.h"
#include "relogiocap.h"

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
#define PEX_WEAK __attribute__((weak_import))
#define PEX_TEM(fn) ((fn) != NULL)
#elif defined(__GNUC__) || defined(__clang__)
#define PEX_WEAK __attribute__((weak))
#define PEX_TEM(fn) ((fn) != NULL)
#else
#define PEX_WEAK
#define PEX_TEM(fn) 1
#endif

#if defined(__GNUC__) || defined(__clang__)
extern void   avatar_studio_abrir(int perfilIndice, const char *nomePerfil, Uint32 agora) PEX_WEAK;
extern int    avatar_studio_aberto(void) PEX_WEAK;
extern void   avatar_studio_fechar(void) PEX_WEAK;
extern int    avatar_studio_evento(const SDL_Event *e) PEX_WEAK;
extern void   avatar_studio_atualizar(float dt, Uint32 agora) PEX_WEAK;
extern void   avatar_studio_desenhar(Uint32 agora) PEX_WEAK;
extern GLuint avatar_store_textura(int indice) PEX_WEAK;
extern void   avatar_store_apagar_perfil(int indice) PEX_WEAK;
extern int    tex_opaca(const char *caminho) PEX_WEAK;
#endif

// A paleta e os valores gravados na conta sao os mesmos do app oficial.
static const unsigned CORES[] = {
  NV_C_PROFILE_PICKER_1, NV_C_PROFILE_PICKER_2, NV_C_PROFILE_PICKER_3, NV_C_PROFILE_PICKER_4,
  NV_C_PROFILE_PICKER_5, NV_C_PROFILE_PICKER_6, NV_C_PROFILE_PICKER_7, NV_C_PROFILE_PICKER_8,
  NV_C_PROFILE_PICKER_9, NV_C_PROFILE_PICKER_10, NV_C_PROFILE_PICKER_11, NV_C_PROFILE_PICKER_12,
  NV_C_PROFILE_PICKER_13, NV_C_PROFILE_PICKER_14, NV_C_PROFILE_PICKER_15, NV_C_PROFILE_PICKER_16,
};

#define PEX_PAD        NV_SP_TV_SAFE
#define PEX_CAB        NV_SP_FLOW00_IME   // avatar do cabeçalho das folhas
#define PEX_ICONE      NV_TXT_SECTION_SIZE

// G-08: a mesma geometria do seletor (perfilsel.c PS_TITULO_Y/PS_FILA_Y/PS_AV_*).
#define PEX_GRADE_TITULO_Y   236.0f
#define PEX_GRADE_FILA_Y     468.0f
#define PEX_GRADE_AV         184.0f
#define PEX_GRADE_AV_CHEIO   168.0f
#define PEX_GRADE_GAP         92.0f
#define PEX_GRADE_GAP_CHEIO   36.0f

// G-09
#define PEX_F00_W      820.0f
#define PEX_F00_H       80.0f
#define PEX_F00_TOPO   (NV_SP_FLOW00_PANEL + 34.0f + NV_SP_BLOCKS)
#define PEX_F00_COR     60.0f
#define PEX_F00_COR_FOCO 72.0f
#define PEX_F00_COR_SUB  49.0f   // «Novo perfil · próximo: salvar» e o vão
#define PEX_F00_CONF_H  212.0f
#define PEX_F00_CONF_LH  36.0f
#define PEX_F00_CONF_BTN 64.0f
#define PEX_F00_ERRO_H  391.0f
#define PEX_ACAO_W     640.0f
#define PEX_ACAO_Y     300.0f
#define PEX_ACAO_H      72.0f
#define PEX_ACAO_GAP   NV_SP_ICON_LABEL
#define PEX_ACAO_PONTO NV_SP_FLOW00_ROW

// G-11
#define PEX_COR_W      760.0f
#define PEX_COR_CELULA 112.0f
#define PEX_COR_DISCO   84.0f
#define PEX_COR_CRESCE  12.0f

// G-12
#define PEX_CONF_W     760.0f
#define PEX_CONF_Y     320.0f
#define PEX_CONF_LH     28.0f

// G-13
#define PEX_NOVO_W        880.0f
#define PEX_NOVO_H        608.0f
#define PEX_NOVO_Y        200.0f
#define PEX_NOVO_AV        96.0f
#define PEX_NOVO_AV_Y     106.0f
#define PEX_NOVO_COR_Y    226.0f   // centro da legenda «Cor»
#define PEX_NOVO_GRADE_Y  269.0f
#define PEX_NOVO_CELULA    72.0f
#define PEX_NOVO_DISCO     56.0f
#define PEX_NOVO_PASSO     84.0f
#define PEX_NOVO_KIDS_Y   465.0f   // centro da linha «Perfil infantil»
#define PEX_NOVO_BOTAO_Y  504.0f
#define PEX_INTERRUPTOR_W  52.0f   // largura de ajustes_ui_interruptor

// G-10: o teclado compacto do nome, 10×3 caracteres e a fileira de ações.
#define PEX_TEC_W         1080.0f
#define PEX_TEC_Y          120.0f
#define PEX_TEC_H          590.0f
#define PEX_TEC_CAMPO_Y    136.0f
#define PEX_TEC_CAMPO_PAD   24.0f
#define PEX_TEC_GRADE_Y    224.0f
#define PEX_TEC_ACOES_Y    470.0f
#define PEX_TEC_TECLA_W     88.0f
#define PEX_TEC_TECLA_H     72.0f
#define PEX_TEC_PASSO_X     98.0f
#define PEX_TEC_PASSO_Y     82.0f
#define PEX_TEC_VAO         10.0f
#define PEX_TEC_CURSOR_W     2.0f
#define PEX_TEC_CURSOR_H    28.0f
#define PEX_TEC_CURSOR_DX    6.0f

enum { PEX_COR_TOTAL = 16, PEX_NOME_MAX = 24, PEX_COR_COLS = 4, PEX_NOVO_COLS = 8 };
// Focos do teclado G-10: 30 caracteres e depois Espaço, Apagar, Maiúsculas, Pronto.
enum { PEX_TEC_COLS = 10, PEX_TEC_CARACTERES = 30, PEX_TEC_ESPACO = PEX_TEC_CARACTERES,
       PEX_TEC_APAGAR, PEX_TEC_CAPS, PEX_TEC_PRONTO, PEX_TEC_TOTAL };
static const char *const TEC_GLIFOS[PEX_TEC_CARACTERES] = {
  "a", "b", "c", "d", "e", "f", "g", "h", "i", "j",
  "k", "l", "m", "n", "o", "p", "q", "r", "s", "t",
  "u", "v", "w", "x", "y", "z", "ç", "á", "é", "ã",
};
static const char *const TEC_ACENTOS_MAIUSC[] = { "Ç", "Á", "É", "Ã" };
static const char *const TEC_ACOES[] = { "Espaço", "Apagar", "Maiúsculas", "Pronto" };
static const float TEC_ACOES_W[] = { 376.0f, 186.0f, 186.0f, 186.0f };
static const int TEC_ACOES_COL[] = { 0, 4, 6, 8 };
enum { PEX_RENOMEAR = 0, PEX_PERSONALIZAR_AVATAR = 1, PEX_MUDAR_COR = 2, PEX_REMOVER = 3 };
// Focos do formulário G-13: nome, as 16 cores, Perfil infantil, Adicionar.
enum { PEX_NV_NOME = 0, PEX_NV_COR0 = 1, PEX_NV_KIDS = PEX_NV_COR0 + PEX_COR_TOTAL, PEX_NV_ADD };
// A cor inicial do perfil novo (a laranja da prancha G-13).
enum { PEX_COR_NOVA_PADRAO = 3 };
typedef enum { PEX_LISTA, PEX_ACAO, PEX_COR, PEX_CONFIRMA, PEX_SALVANDO, PEX_ERRO, PEX_NOVO, PEX_AVATAR } PEXEstado;

static PEXEstado est;
static int aberto, foco;
static int alvo;             // identidade da conta, -1 para um novo perfil
static int focoLista, focoChave, direto, ponteiroGradeSuspenso, fluxo00;
enum { PEX_CHAVE_ADICIONAR = -2 };
static char nomeNovo[64];
static int tecladoPara, corNova, novoInfantil;
static int tecFoco, tecCaps, tecColAntes, tecCompleto;
static float anim, veuP, animInfantil, animFocoCor[PEX_COR_TOTAL], animFocoLista[CONTA_PERFIL_MAX + 1];
static float nivelP, nivelV;
static float folhaP, folhaV;       // o tamanho da folha ao abrir: 0,96 a 1
static AnimBorda bordaX, bordaY;   // seta alem do ultimo item
static MovFoco confirmaMov;
static int nivelSentido, desenhaAntigo, semDesfoque, saidaSemPainel;
static struct { PEXEstado est; int foco, alvo, cor; } nivelAtual, nivelAnterior;

typedef struct {
  PerfisPush lista[CONTA_PERFIL_MAX];
  int n, apagar;
  unsigned geracao;
  uint64_t identidade, sessaoLeitura;
  char usuario[80], jwt[3000];
} PexTarefa;
static _Atomic int pexResultado;
static _Atomic unsigned pexGeracao;
static uint64_t pexIdentidade;
static int pexNovoIndice, pexCriacaoPendente, pexReservaInfantil, pexApagarIndice;
static Uint32 pexUltimoAgora;
static pthread_mutex_t pexTrava = PTHREAD_MUTEX_INITIALIZER;
#ifdef AJUSTES_TESTE
static int pexAdiarTeste;
static _Atomic int pexFiosEmVoo;
#endif

static int podeAdicionar(void) { return perfis_n() < CONTA_PERFIL_MAX && perfis_indice_livre() > 0; }
static int podeRemover(void) { return perfis_n() > 1; }
static int nAcoes(void) { return podeRemover() ? 4 : 3; }

static int posDaChave(int chave) {
  for (int i = 0; i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    if (p && p->indice == chave) return i;
  }
  return -1;
}

static const ContaPerfil *perfilAlvo(void) {
  int i = posDaChave(alvo);
  return i < 0 ? NULL : perfis_item(i);
}

static int corSelecionada(void) {
  const ContaPerfil *p = perfilAlvo();
  if (!p || !p->corHex[0]) return 0;
  unsigned rgb;
  if (p->corHex[0] != '#' || sscanf(p->corHex + 1, "%6x", &rgb) != 1) return -1;
  for (int i = 0; i < PEX_COR_TOTAL; i++)
    if (rgb == CORES[i] >> 8) return i;
  return -1;
}

static int nomeValido(const char *nome) { return nome && nome[strspn(nome, " \t\r\n")]; }

static void invalidar(void) {
  pthread_mutex_lock(&pexTrava);
  atomic_fetch_add(&pexGeracao, 1);
  atomic_store(&pexResultado, 0);
  pexIdentidade = 0;
  pthread_mutex_unlock(&pexTrava);
}

static void abrirNome(const char *nome) {
  tecladoPara = 1;
  tecFoco = tecCaps = tecColAntes = 0;
  teclado_perfis_abrir(nome && nome[0] ? nome : NULL, PEX_NOME_MAX, alvo < 0);
  // O modo Android abre diretamente no campo do IME.
  tecCompleto = fluxo00 || teclado_foco_campo() != 0;
}

// O foco da grade segue o perfil (profile_index), não a posição: um push que
// reordena ou remove perfis não leva o foco para outra pessoa.
static void focarPosicao(int i) {
  const ContaPerfil *p = perfis_item(i);
  foco = focoLista = i < 0 ? 0 : i;
  focoChave = p ? p->indice : -1;
  if (!p && fluxo00 && i == perfis_n() && podeAdicionar()) focoChave = PEX_CHAVE_ADICIONAR;
}

static void sincronizarLista(void) {
  int n = perfis_n(), i = posDaChave(focoChave);
  if (fluxo00 && focoChave == PEX_CHAVE_ADICIONAR && podeAdicionar()) i = n;
  if (i >= 0) { foco = focoLista = i; return; }
  i = focoLista >= n ? n - 1 : focoLista;
  focarPosicao(i < 0 ? 0 : i);
}

// Uma camada que entra sem a anterior por trás (o teclado estava na frente).
static void nivelReentrar(int sentido) {
  nivelAtual.est = nivelAnterior.est = est;
  nivelAtual.foco = foco; nivelAtual.alvo = alvo; nivelAtual.cor = corNova;
  nivelP = nivelV = 0;
  nivelSentido = sentido;
}

// No Fluxo 00 o perfil novo é nome, cor e salvar: PEX_NOVO é o passo da cor e
// o teclado abre antes dele. Nas outras telas segue o formulário G-13.
static void abrirNovo(void) {
  est = PEX_NOVO;
  alvo = -1;
  nomeNovo[0] = 0;
  corNova = PEX_COR_NOVA_PADRAO;
  novoInfantil = 0;
  animInfantil = 0;
  foco = PEX_NV_NOME;
  if (!fluxo00) return;
  corNova = 0;
  foco = PEX_NV_COR0;
  abrirNome(nomeNovo);
}

void perfisedit_sem_desfoque(int sem) { semDesfoque = sem; }

void perfisedit_abrir(int opcoes) {
  int adicionar = opcoes & PERFISEDIT_ADICIONAR;
  fluxo00 = (opcoes & PERFISEDIT_FLUXO00) != 0;
  invalidar();
  aberto = 1;
  ponteiroGradeSuspenso = 0;
  alvo = -1;
  tecladoPara = 0;
  anim = veuP = folhaP = folhaV = 0;
  nivelP = 1; nivelV = 0;
  corNova = 0;
  nomeNovo[0] = 0;
  pexNovoIndice = pexCriacaoPendente = pexReservaInfantil = pexApagarIndice = 0;
  memset(animFocoCor, 0, sizeof animFocoCor);
  memset(animFocoLista, 0, sizeof animFocoLista);
  est = PEX_LISTA;
  focoChave = -1;
  focarPosicao(0);
  direto = adicionar && podeAdicionar();
  int gradeTv = !fluxo00 && !adicionar && perfis_n() < CONTA_PERFIL_MAX;
#ifdef NV_TOUCH_UI
  gradeTv = gradeTv && layout_tv_ativo();
#endif
  if (direto) abrirNovo();
  else if (gradeTv) {
    // O seletor faz o dip ou o deslizamento. Um segundo fade atenuaria o foco.
    anim = 1;
    if (focoChave > 0 && focoChave <= CONTA_PERFIL_MAX) animFocoLista[focoChave] = 1;
  }
  nivelAtual.est = nivelAnterior.est = est;
}

int perfisedit_aberto(void) { return aberto; }
int perfisedit_veu(void) {
  if (!aberto) return PERFISEDIT_VEU_GERENCIAR;
  if (est == PEX_NOVO) return PERFISEDIT_VEU_ADICIONAR;
  return alvo > 0 && (est == PEX_ACAO || est == PEX_COR || est == PEX_AVATAR) ? alvo : PERFISEDIT_VEU_GERENCIAR;
}
int perfisedit_em_studio(void) { return aberto && est == PEX_AVATAR; }
int perfisedit_foco(void) { return foco; }
int perfisedit_na_grade(void) { return aberto && est == PEX_LISTA && !tecladoPara; }
void perfisedit_suspender_ponteiro_grade(int suspender) { ponteiroGradeSuspenso = suspender; }

void perfisedit_fechar(void) {
  if (!aberto) return;
  invalidar();
  aberto = 0;
  saidaSemPainel = tecladoPara;
  if (PEX_TEM(avatar_studio_fechar)) avatar_studio_fechar();
  if (tecladoPara) teclado_fechar_imediato();
  tecladoPara = 0;
}

static void voltarLista(void) {
  est = PEX_LISTA;
  alvo = -1;
  sincronizarLista();
}

static void *fioTarefa(void *u) {
  PexTarefa *t = u;
  int ok;
  if (t->sessaoLeitura)
    ok = perfis_reler_edicao(t->sessaoLeitura, t->usuario, t->jwt,
                             &pexGeracao, t->geracao, &pexTrava) > 0;
  else
    ok = perfis_editar_sessao(t->identidade, t->usuario, t->jwt, t->lista, t->n, t->apagar,
                              &pexGeracao, t->geracao, &pexTrava);
  pthread_mutex_lock(&pexTrava);
  if (t->geracao == atomic_load(&pexGeracao)) {
    if (perfis_identidade_atual(t->identidade) && !strcmp(t->usuario, sessao_usuario()))
      atomic_store(&pexResultado, ok ? 1 : -1);
    else
      atomic_store(&pexResultado, -2);
  }
  pthread_mutex_unlock(&pexTrava);
  memset(t->jwt, 0, sizeof t->jwt);
  free(t);
#ifdef AJUSTES_TESTE
  atomic_fetch_sub(&pexFiosEmVoo, 1);
#endif
  return NULL;
}

static void falhaAntesDoEnvio(void) {
  est = PEX_ERRO;
  if (pexCriacaoPendente) return;
  if (pexReservaInfantil && perfis_sessao_travar(perfis_sessao_geracao())) {
    if (perfis_identidade_atual(pexIdentidade) && posDaChave(pexNovoIndice) < 0)
      perfil_infantil_definir(pexNovoIndice, 0);
    perfis_sessao_destravar();
  }
  pexReservaInfantil = 0;
  pexIdentidade = 0;
}

static void iniciarTarefa(PexTarefa *t) {
  invalidar();
  est = PEX_SALVANDO;
  pexIdentidade = t->identidade;
#ifdef AJUSTES_TESTE
  if (pexAdiarTeste) { free(t); return; }
#endif
  t->geracao = atomic_load(&pexGeracao);
  pthread_t fio;
  if (sessao_identidade_local_copiar(t->usuario, sizeof t->usuario, t->jwt, sizeof t->jwt)) {
#ifdef AJUSTES_TESTE
    atomic_fetch_add(&pexFiosEmVoo, 1);
#endif
    if (pthread_create(&fio, NULL, fioTarefa, t) == 0) {
      pthread_detach(fio);
      return;
    }
#ifdef AJUSTES_TESTE
    atomic_fetch_sub(&pexFiosEmVoo, 1);
#endif
  }
  memset(t->jwt, 0, sizeof t->jwt);
  free(t);
  falhaAntesDoEnvio();
}

static int vagaDaLista(const PerfisPush *lista, int n) {
  for (int indice = 1; indice <= CONTA_PERFIL_MAX; indice++) {
    int i = 0;
    while (i < n && lista[i].indice != indice) i++;
    if (i == n) return indice;
  }
  return 0;
}

static void salvar(const char *nome, const char *cor, int remover) {
  PexTarefa *t = calloc(1, sizeof *t);
  pexNovoIndice = pexCriacaoPendente = pexReservaInfantil = 0;
  pexApagarIndice = remover ? alvo : 0;
  if (!t || !perfis_sessao_travar(perfis_sessao_geracao())) {
    free(t);
    est = PEX_ERRO;
    return;
  }
  t->identidade = perfis_identidade_geracao();
  if (remover) t->apagar = alvo;
  else t->n = perfis_push_atuais(t->lista, CONTA_PERFIL_MAX);
  int slot = 0;
  if (!remover && alvo < 0) {
    // Reserve a proteção na vaga livre antes do envio. Mesmo se a leitura
    // falhar ou o editor fechar, o próximo sync já encontrará a marca local.
    // A vaga livre pode ter sido de um perfil removido: regras, tempo do dia
    // e avatar local ficam por índice, e o perfil novo não herda nenhum dos
    // três. A limpeza é feita só aqui, na atribuição da vaga; reconciliar a
    // criação depois (OK no erro) apenas relê a lista e nunca mexe neles.
    slot = t->n;
    if (slot < CONTA_PERFIL_MAX) pexNovoIndice = vagaDaLista(t->lista, t->n);
    pexReservaInfantil = pexNovoIndice && novoInfantil && !perfil_infantil(pexNovoIndice);
    if (!pexNovoIndice || !perfil_regras_reiniciar(pexNovoIndice) ||
        (pexReservaInfantil && !perfil_infantil_definir(pexNovoIndice, 1))) {
      perfis_sessao_destravar();
      free(t);
      est = PEX_ERRO;
      return;
    }
    if (PEX_TEM(avatar_store_apagar_perfil)) avatar_store_apagar_perfil(pexNovoIndice);
    t->lista[slot].indice = pexNovoIndice;
    t->n++;
  }
  perfis_sessao_destravar();

  if (!remover) {
    if (alvo >= 0) {
      while (slot < t->n && t->lista[slot].indice != alvo) slot++;
      if (slot >= t->n) { free(t); est = PEX_ERRO; return; }
    }
    if (nome) snprintf(t->lista[slot].nome, sizeof t->lista[slot].nome, "%s", nome);
    if (cor) snprintf(t->lista[slot].corHex, sizeof t->lista[slot].corHex, "%s", cor);
  }
  iniciarTarefa(t);
}

static void concluirEdicao(int repetir) {
  int novo = pexNovoIndice;
  if (novo > 0) {
    // Um push aceito pode deixar a lista anterior em memória se a leitura falhou.
    pexCriacaoPendente = 1;
    pexReservaInfantil = 0;
    uint64_t sessao = perfis_sessao_geracao();
    if (!perfis_sessao_travar(sessao)) { est = PEX_ERRO; return; }
    if (!perfis_identidade_atual(pexIdentidade)) {
      perfis_sessao_destravar();
      perfisedit_fechar();
      return;
    }
    const ContaPerfil *p = perfis_item(posDaChave(novo));
    char cor[8];
    snprintf(cor, sizeof cor, "#%06X", CORES[corNova] >> 8);
    int confirmado = p && !strcmp(p->nome, nomeNovo) && !strcasecmp(p->corHex, cor);
    int salvo = confirmado && perfil_infantil_definir(novo, novoInfantil);
    perfis_sessao_destravar();
    if (!salvo) {
      est = PEX_ERRO;
      if (repetir && !confirmado) {
        PexTarefa *t = calloc(1, sizeof *t);
        if (!t) return;
        t->identidade = pexIdentidade;
        t->sessaoLeitura = sessao;
        iniciarTarefa(t);
      }
      return;
    }
  }
  pexIdentidade = 0;
  if (pexApagarIndice > 0) {
    if (PEX_TEM(avatar_store_apagar_perfil)) avatar_store_apagar_perfil(pexApagarIndice);
    pexApagarIndice = 0;
  }
  pexNovoIndice = pexCriacaoPendente = 0;
  if (!perfis_item_ativo() && perfis_n() > 0) {
    if (perfis_acao(0) == PERFIL_ACAO_ENTRAR) perfis_definir_ativo(perfis_item(0)->indice);
    else perfis_exigir_escolha();
  }
  if (novo > 0 && direto) { perfisedit_fechar(); return; }
  if (novo > 0) focoChave = novo;
  direto = 0;
  voltarLista();
}

static void aplicarNome(int r, const char *nome) {
  int valido = r == TECLADO_PRONTO && nomeValido(nome);
  if (fluxo00) {
    if (est == PEX_NOVO) {
      if (valido) snprintf(nomeNovo, sizeof nomeNovo, "%s", nome);
      else if (direto) { perfisedit_fechar(); return; }
      else voltarLista();
    } else if (valido && alvo >= 0) salvar(nome, NULL, 0);
    nivelReentrar(valido ? 1 : -1);
    return;
  }
  // Back do teclado volta à camada que o abriu, com o foco no mesmo lugar.
  if (est == PEX_NOVO) {
    if (valido) snprintf(nomeNovo, sizeof nomeNovo, "%s", nome);
    foco = PEX_NV_NOME;
    return;
  }
  if (valido && alvo >= 0) salvar(nome, NULL, 0);
}

static void atenderTeclado(void) {
  if (!tecladoPara || teclado_aberto()) return;
  tecladoPara = 0;
  int r = teclado_resultado();
  aplicarNome(r, teclado_texto());
}

// G-10 na TV: a grade compacta é desenhada e navegada aqui; o teclado.c segue
// dono do texto, do IME, da digitação física e do celular. Fora do caminho da
// TV (desktop, telefone) o teclado.c continua inteiro.
static int tecCompacto(void) {
  return tecladoPara && !tecCompleto && teclado_fluxo00_ativo();
}

static void abrirTecladoCompleto(int i, int b) {
  (void)i;
  (void)b;
  if (tecCompacto()) tecCompleto = 1;
}

static void tecDigitar(const char *s) {
  SDL_Event t = { .type = SDL_TEXTINPUT };
  snprintf(t.text.text, sizeof t.text.text, "%s", s);
  teclado_evento(&t);
}

// Com o campo vazio o teclado.c lê o BACKSPACE como cancelar: aqui ele só apaga.
static void tecApagar(void) {
  if (!teclado_texto()[0]) return;
  SDL_Event k = { .type = SDL_KEYDOWN };
  k.key.keysym.sym = SDLK_BACKSPACE;
  k.key.keysym.scancode = SDL_SCANCODE_BACKSPACE;
  teclado_evento(&k);
}

static void tecFechar(int r) {
  char nome[TECLADO_MAX + 1];
  snprintf(nome, sizeof nome, "%s", teclado_texto());
  teclado_fechar_imediato();
  tecladoPara = 0;
  aplicarNome(r, nome);
}

static void tecGlifo(int i, char *s, size_t cap) {
  if (!tecCaps) { snprintf(s, cap, "%s", TEC_GLIFOS[i]); return; }
  if (i >= 26) { snprintf(s, cap, "%s", TEC_ACENTOS_MAIUSC[i - 26]); return; }
  snprintf(s, cap, "%c", toupper((unsigned char)TEC_GLIFOS[i][0]));
}

static void tecAtivar(int i) {
  if (i < PEX_TEC_CARACTERES) {
    char s[8];
    tecGlifo(i, s, sizeof s);
    tecDigitar(s);
    tecCaps = 0;
  } else if (i == PEX_TEC_ESPACO) tecDigitar(" ");
  else if (i == PEX_TEC_APAGAR) tecApagar();
  else if (i == PEX_TEC_CAPS) tecCaps = !tecCaps;
  else if (i == PEX_TEC_PRONTO) tecFechar(TECLADO_PRONTO);
}

static int tecAcaoDaColuna(int c) {
  int i = PEX_TEC_PRONTO;
  while (i > PEX_TEC_ESPACO && TEC_ACOES_COL[i - PEX_TEC_ESPACO] > c) i--;
  return i;
}

// A seta sem destino: quem tem o foco cede e volta, em vez de nao responder.
static void baterNoFim(SDL_Keycode k, int lado, int cima) {
  if (lado && (k == SDLK_LEFT || k == SDLK_RIGHT)) anim_borda_bater(&bordaX, k == SDLK_LEFT ? -1.0f : 1.0f);
  if (cima && (k == SDLK_UP || k == SDLK_DOWN)) anim_borda_bater(&bordaY, k == SDLK_UP ? -1.0f : 1.0f);
}
static void tecMover(SDL_Keycode k) {
  const int antes = tecFoco;
  int caractere = tecFoco < PEX_TEC_CARACTERES, col = tecFoco % PEX_TEC_COLS;
  if (k == SDLK_LEFT && (caractere ? col > 0 : tecFoco > PEX_TEC_ESPACO)) tecFoco--;
  if (k == SDLK_RIGHT && (caractere ? col < PEX_TEC_COLS - 1 : tecFoco < PEX_TEC_PRONTO)) tecFoco++;
  if (k == SDLK_UP) {
    if (caractere) { if (tecFoco >= PEX_TEC_COLS) tecFoco -= PEX_TEC_COLS; }
    else {
      int c = tecAcaoDaColuna(tecColAntes) == tecFoco ? tecColAntes : TEC_ACOES_COL[tecFoco - PEX_TEC_ESPACO];
      tecFoco = PEX_TEC_CARACTERES - PEX_TEC_COLS + c;
    }
  }
  if (k == SDLK_DOWN && caractere) {
    if (tecFoco + PEX_TEC_COLS < PEX_TEC_CARACTERES) tecFoco += PEX_TEC_COLS;
    else { tecColAntes = col; tecFoco = tecAcaoDaColuna(col); }
  }
  if (tecFoco == antes) baterNoFim(k, 1, 1);
}

static void tecEvento(const SDL_Event *e) {
  if (e->type != SDL_KEYDOWN) { teclado_evento(e); return; }
  SDL_Keycode k = e->key.keysym.sym;
  // Subir da primeira fileira dá acesso ao campo, modos de entrada e símbolos.
  if (k == SDLK_UP && tecFoco < PEX_TEC_COLS) {
    abrirTecladoCompleto(0, 0);
    teclado_evento(e);
    return;
  }
  if (k == SDLK_BACKSPACE || k == SDLK_DELETE) { tecApagar(); return; }
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) tecFechar(TECLADO_CANCELOU); return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (!e->key.repeat || tecFoco == PEX_TEC_APAGAR) tecAtivar(tecFoco);
    return;
  }
  tecMover(k);
}

static void tecFocar(int i, int b) {
  (void)b;
  if (tecCompacto() && i >= 0 && i < PEX_TEC_TOTAL) tecFoco = i;
}
static void tecTocar(int i, int b) {
  if (!tecCompacto() || i < 0 || i >= PEX_TEC_TOTAL) return;
  tecFocar(i, b);
  tecAtivar(i);
}

static void executarNovo(void) {
  if (fluxo00) corNova = foco - PEX_NV_COR0;
  if (foco == PEX_NV_NOME) abrirNome(nomeNovo);
  else if (!fluxo00 && foco >= PEX_NV_COR0 && foco < PEX_NV_COR0 + PEX_COR_TOTAL) corNova = foco - PEX_NV_COR0;
  else if (foco == PEX_NV_KIDS) novoInfantil = !novoInfantil;
  else if (fluxo00 || foco == PEX_NV_ADD) {
    if (!nomeValido(nomeNovo)) { foco = PEX_NV_NOME; abrirNome(nomeNovo); return; }
    char cor[8];
    snprintf(cor, sizeof cor, "#%06X", CORES[corNova] >> 8);
    salvar(nomeNovo, cor, 0);
  }
}

static int livre(PEXEstado camada) { return aberto && est == camada && !tecladoPara; }

static void resolverLista(int chave, int ativar) {
  if (!livre(PEX_LISTA) || !perfis_sessao_travar(perfis_sessao_geracao())) return;
  int pos = posDaChave(chave);
  if (fluxo00 && chave == PEX_CHAVE_ADICIONAR && podeAdicionar()) {
    focarPosicao(perfis_n());
    if (ativar) abrirNovo();
  } else if (pos < 0) sincronizarLista();
  else {
    focarPosicao(pos);
    if (ativar) {
      alvo = chave;
      foco = PEX_RENOMEAR;
      est = PEX_ACAO;
    }
  }
  perfis_sessao_destravar();
}
// Um UP ou hover ainda pode usar a lista publicada antes do Back, no mesmo
// ciclo de eventos. A grade que está saindo já não aceita esses callbacks.
static void focarLista(int i, int b) {
  (void)i;
  if (!ponteiroGradeSuspenso) resolverLista(b, 0);
}
static void ativarLista(int i, int b) {
  (void)i;
  if (!ponteiroGradeSuspenso) resolverLista(b, 1);
}
static void focarAcao(int i, int b) {
  (void)b;
  if (livre(PEX_ACAO) && i >= 0 && i < nAcoes()) foco = i;
}
static void focarCor(int i, int b) {
  (void)b;
  if (livre(PEX_COR) && i >= 0 && i < PEX_COR_TOTAL) foco = i;
}
static void focarConfirma(int i, int b) {
  (void)b;
  if (livre(PEX_CONFIRMA) && i >= 0 && i < 2) foco = i;
}
static void focarNovo(int i, int b) {
  (void)b;
  if (!livre(PEX_NOVO) || i < PEX_NV_NOME || i > PEX_NV_ADD) return;
  if (!fluxo00 || (i >= PEX_NV_COR0 && i < PEX_NV_KIDS)) foco = i;
}
static void ativarNovo(int i, int b) {
  if (!livre(PEX_NOVO) || i < PEX_NV_NOME || i > PEX_NV_ADD) return;
  focarNovo(i, b);
  executarNovo();
}

// Back por camada: cor e confirmação voltam às ações (no item que as abriu),
// ações voltam à grade (no mesmo perfil), a grade fecha. O formulário de novo
// perfil fecha quando veio direto do «+» do seletor.
static void voltar(void) {
  switch (est) {
    case PEX_COR: est = PEX_ACAO; foco = PEX_MUDAR_COR; break;
    case PEX_AVATAR:
      if (PEX_TEM(avatar_studio_fechar)) avatar_studio_fechar();
      est = PEX_ACAO; foco = PEX_PERSONALIZAR_AVATAR; break;
    case PEX_CONFIRMA: est = PEX_ACAO; foco = PEX_REMOVER; break;
    case PEX_ERRO:
      if (pexCriacaoPendente) {
        pexNovoIndice = pexCriacaoPendente = 0;
        pexIdentidade = 0;
        if (direto) perfisedit_fechar();
        else voltarLista();
      } else if (alvo < 0 && nomeValido(nomeNovo)) {
        est = PEX_NOVO;
        foco = fluxo00 ? PEX_NV_COR0 + corNova : PEX_NV_ADD;
      } else voltarLista();
      break;
    case PEX_ACAO: voltarLista(); break;
    case PEX_NOVO:
      if (fluxo00) abrirNome(nomeNovo);
      else if (direto) perfisedit_fechar();
      else voltarLista();
      break;
    case PEX_LISTA: perfisedit_fechar(); break;
    case PEX_SALVANDO: break;
  }
}

static void ativarConfirma(int i, int b) {
  (void)b;
  if (!aberto || est != PEX_CONFIRMA || (i != 0 && i != 1)) return;
  foco = i;
  if (i && perfilAlvo() && podeRemover()) salvar(NULL, NULL, 1);
  else voltar();
}

// Setas na grade 8×2, sem sair dela. Devolve a cor em foco.
static int moverCor(int i, int cols, SDL_Keycode k) {
  const int antes = i;
  if (k == SDLK_LEFT && i % cols > 0) i--;
  if (k == SDLK_RIGHT && i % cols < cols - 1) i++;
  if (k == SDLK_UP && i >= cols) i -= cols;
  if (k == SDLK_DOWN && i + cols < PEX_COR_TOTAL) i += cols;
  if (i == antes) baterNoFim(k, 1, 1);
  return i;
}

static void eventoNovo(SDL_Keycode k, int ok) {
  if (fluxo00) {
    foco = PEX_NV_COR0 + moverCor(foco - PEX_NV_COR0, PEX_NOVO_COLS, k);
    if (ok) executarNovo();
    return;
  }
  if (foco == PEX_NV_NOME) {
    if (k == SDLK_DOWN) foco = PEX_NV_COR0 + corNova % PEX_NOVO_COLS;
  } else if (foco >= PEX_NV_COR0 && foco < PEX_NV_KIDS) {
    int i = foco - PEX_NV_COR0, col = i % PEX_NOVO_COLS, lin = i / PEX_NOVO_COLS;
    if (k == SDLK_LEFT && col > 0) foco--;
    if (k == SDLK_RIGHT && col < PEX_NOVO_COLS - 1) foco++;
    if (k == SDLK_UP) foco = lin ? foco - PEX_NOVO_COLS : PEX_NV_NOME;
    if (k == SDLK_DOWN) foco = lin ? PEX_NV_KIDS : foco + PEX_NOVO_COLS;
  } else if (foco == PEX_NV_KIDS) {
    if (k == SDLK_UP) foco = PEX_NV_COR0 + PEX_NOVO_COLS + corNova % PEX_NOVO_COLS;
    if (k == SDLK_DOWN) foco = PEX_NV_ADD;
  } else if (foco == PEX_NV_ADD) {
    if (k == SDLK_UP) foco = PEX_NV_KIDS;
  }
  if (ok) executarNovo();
}

void perfisedit_evento(const SDL_Event *e) {
  if (!aberto) return;
  if (est == PEX_AVATAR) {
    int r = PEX_TEM(avatar_studio_evento) ? avatar_studio_evento(e) : -1;
    if (r == 1 || r == -1) {
      est = PEX_ACAO;
      foco = PEX_PERSONALIZAR_AVATAR;
    }
    return;
  }
  if (tecCompacto()) { tecEvento(e); return; }
  if (tecladoPara) { if (teclado_aberto()) teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN || est == PEX_SALVANDO) return;
  SDL_Keycode k = e->key.keysym.sym;
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  int back = nv_tecla_voltar(e);
  if (e->key.repeat && (ok || back || est == PEX_CONFIRMA)) return;
  if (back) { voltar(); return; }

  switch (est) {
    case PEX_LISTA:
      // O OK pertence ao perfil do último quadro, mesmo se ele acabou de sair.
      if (ok) { resolverLista(focoChave, 1); break; }
      sincronizarLista();
      { int antes = foco;
      if ((k == SDLK_LEFT || (fluxo00 && k == SDLK_UP)) && foco > 0) focarPosicao(foco - 1);
      if ((k == SDLK_RIGHT || (fluxo00 && k == SDLK_DOWN)) &&
          foco + 1 < perfis_n() + (fluxo00 && podeAdicionar())) focarPosicao(foco + 1);
      if (foco == antes) baterNoFim(k, !fluxo00, fluxo00); }
      break;
    case PEX_ACAO:
      { int antes = foco;
      if (k == SDLK_UP && foco > 0) foco--;
      if (k == SDLK_DOWN && foco + 1 < nAcoes()) foco++;
      if (foco == antes) baterNoFim(k, 0, 1); }
      if (ok) {
        const ContaPerfil *p = perfilAlvo();
        if (!p) { voltarLista(); break; }
        if (foco == PEX_RENOMEAR) abrirNome(p->nome);
        else if (foco == PEX_PERSONALIZAR_AVATAR) {
          est = PEX_AVATAR;
          if (PEX_TEM(avatar_studio_abrir)) avatar_studio_abrir(p->indice, p->nome, pexUltimoAgora);
        } else if (foco == PEX_MUDAR_COR) {
          int selecionada = corSelecionada();
          foco = selecionada < 0 ? 0 : selecionada;
          est = PEX_COR;
        } else if (podeRemover()) { est = PEX_CONFIRMA; foco = 0; }
      }
      break;
    case PEX_COR: {
      foco = moverCor(foco, fluxo00 ? PEX_NOVO_COLS : PEX_COR_COLS, k);
      if (ok && perfilAlvo()) {
        char cor[8];
        snprintf(cor, sizeof cor, "#%06X", CORES[foco] >> 8);
        salvar(NULL, cor, 0);
      }
      break;
    }
    case PEX_CONFIRMA:
      if (k == SDLK_LEFT) { if (!foco) movfoco_borda(&confirmaMov, -1); foco = 0; }
      if (k == SDLK_RIGHT) { if (foco) movfoco_borda(&confirmaMov, 1); foco = 1; }
      if (ok) {
        if (foco && perfilAlvo() && podeRemover()) salvar(NULL, NULL, 1);
        else voltar();
      }
      break;
    case PEX_NOVO: eventoNovo(k, ok); break;
    case PEX_ERRO:
      if (ok && pexCriacaoPendente) concluirEdicao(1);
      else if (ok) voltar();
      break;
    case PEX_SALVANDO:
    case PEX_AVATAR: break;
  }
}

static float aproximar(float atual, float destino, float dt, float rigidez, float passo, int reduzida) {
  if (!reduzida) return anim_mola(atual, destino, dt, rigidez);
  return atual < destino ? fminf(destino, atual + passo) : fmaxf(destino, atual - passo);
}

void perfisedit_atualizar(float dt, Uint32 agora) {
  pexUltimoAgora = agora;
  if (!aberto) return;
  if (est == PEX_AVATAR) {
    if (PEX_TEM(avatar_studio_atualizar)) avatar_studio_atualizar(dt, agora);
    if (PEX_TEM(avatar_studio_aberto) && !avatar_studio_aberto()) {
      est = PEX_ACAO;
      foco = PEX_PERSONALIZAR_AVATAR;
    } else {
      nivelAtual.est = PEX_AVATAR;
      nivelAnterior.est = PEX_AVATAR;
      nivelP = 1.0f;
      nivelV = 0.0f;
      return;
    }
  }
  if (tecladoPara && teclado_aberto()) teclado_atualizar(dt, agora);
  atenderTeclado();
  if (!aberto) return;
  if (est == PEX_LISTA && perfis_sessao_travar(perfis_sessao_geracao())) {
    sincronizarLista();
    perfis_sessao_destravar();
  }
  int reduzida = ajustes_animacoes_reduzidas();
  if (nivelAtual.est != est) {
    nivelAnterior = nivelAtual;
    nivelSentido = est > nivelAtual.est ? 1 : -1;
    nivelP = nivelV = 0;
    bordaX = bordaY = (AnimBorda){ 0 };
  }
  nivelAtual.est = est;
  nivelAtual.foco = foco; nivelAtual.alvo = alvo; nivelAtual.cor = corNova;
  float fade = fmaxf(0, dt) * 1000 / NV_MOTION_FADE_REDUCED_MS;
  nivelP = reduzida ? fminf(1, nivelP + fade) : mov_mola_assenta(&nivelV, nivelP, 1, dt, MOV_FOLHA);
  folhaP = reduzida ? 1 : mov_mola_assenta(&folhaV, folhaP, 1, dt, MOV_FOLHA);
  anim_borda_passo(&bordaX, dt, reduzida);
  anim_borda_passo(&bordaY, dt, reduzida);
  anim = reduzida ? fminf(1, anim + fade) : anim_mola(anim, 1, dt, NV_MOTION_VEIL_K);
  veuP = aproximar(veuP, est != PEX_LISTA, dt, NV_MOTION_VEIL_K, fade, reduzida);
  animInfantil = aproximar(animInfantil, novoInfantil, dt, NV_MOTION_FOCUS_K, fade, reduzida);
  int realce = est == PEX_LISTA ? focoChave : alvo;
  for (int i = 1; i <= CONTA_PERFIL_MAX; i++) {
    float destino = i == realce ? 1 : 0;
    animFocoLista[i] = anim_reduzida(anim_mola(animFocoLista[i], destino, dt, NV_MOTION_FOCUS_K), destino, reduzida);
  }
  for (int i = 0; i < PEX_COR_TOTAL; i++) {
    float destino = (est == PEX_COR && foco == i) || (est == PEX_NOVO && foco == PEX_NV_COR0 + i) ? 1 : 0;
    animFocoCor[i] = anim_reduzida(anim_mola(animFocoCor[i], destino, dt, NV_MOTION_FOCUS_K), destino, reduzida);
  }
  if (est != PEX_SALVANDO) return;
  if (pexIdentidade && !perfis_identidade_atual(pexIdentidade)) {
    perfisedit_fechar();
    return;
  }
  int resultado = atomic_exchange(&pexResultado, 0);
  if (resultado == -2) { perfisedit_fechar(); return; }
  if (resultado < 0) {
    // Sem resposta, a criação pode já ter sido aplicada. Mantenha a proteção
    // da vaga e reconcilie por leitura no OK, sem reenviar a lista.
    if (pexNovoIndice > 0) pexCriacaoPendente = 1;
    else pexIdentidade = 0;
    pexApagarIndice = 0;
    est = PEX_ERRO;
    return;
  }
  if (resultado) concluirEdicao(0);
}

#ifdef AJUSTES_TESTE
void perfisedit_teste_adiar(int ligado) { pexAdiarTeste = ligado; }
void perfisedit_teste_resultado(int resultado) { atomic_store(&pexResultado, resultado); }
int perfisedit_teste_camada(void) { return est; }
#endif

// --- DESENHO -----------------------------------------------------------------

static unsigned superficieFoco(void) { return ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON; }
static unsigned superficieRepouso(void) { return ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY; }

// Clareia uma cor escura demais para o fundo, preservando o matiz (o mesmo piso do seletor).
static void corLegivel(float *r, float *g, float *b) {
  float lum = 0.2126f * *r + 0.7152f * *g + 0.0722f * *b;
  if (lum >= 0.16f) return;
  float k = lum > 0.001f ? fminf(0.16f / lum, 6.0f) : 0.0f;
  *r = anim_clamp(*r * k + 0.10f, 0.0f, 1.0f);
  *g = anim_clamp(*g * k + 0.10f, 0.0f, 1.0f);
  *b = anim_clamp(*b * k + 0.10f, 0.0f, 1.0f);
}

static void corDoPerfil(const ContaPerfil *p, float *r, float *g, float *b) {
  unsigned v;
  if (p && p->corHex[0] == '#' && strlen(p->corHex) >= 7 && sscanf(p->corHex + 1, "%6x", &v) == 1) {
    *r = ((v >> 16) & 255) / 255.0f; *g = ((v >> 8) & 255) / 255.0f; *b = (v & 255) / 255.0f;
  } else {
    *r = GFX_TOK_R(NV_C_AVATAR_VIOLET); *g = GFX_TOK_G(NV_C_AVATAR_VIOLET); *b = GFX_TOK_B(NV_C_AVATAR_VIOLET);
  }
  corLegivel(r, g, b);
}

static void corDaPaleta(int i, float *r, float *g, float *b) {
  unsigned v = CORES[i < 0 || i >= PEX_COR_TOTAL ? 0 : i] >> 8;
  *r = ((v >> 16) & 255) / 255.0f; *g = ((v >> 8) & 255) / 255.0f; *b = (v & 255) / 255.0f;
}

static void inicialDe(const char *nome, char *ini, size_t cap) {
  size_t bytes = 1;
  ini[0] = 0;
  if (!nome || !nome[0]) return;
  while (bytes < cap - 1 && (nome[bytes] & 0xc0) == 0x80) bytes++;
  snprintf(ini, cap, "%.*s", (int)bytes, nome);
  if (bytes == 1) ini[0] = (char)toupper((unsigned char)ini[0]);
}

static void disco(GfxRect r, float cr, float cg, float cb, const char *nome, TxtEstilo estilo, float a) {
  char ini[8];
  // O mesmo avatar do seletor: degradê vertical da cor do perfil e o fio suave.
  unsigned cor = (unsigned)(255 * cr) << 24 | (unsigned)(255 * cg) << 16 | (unsigned)(255 * cb) << 8;
  const float pos[] = { 0, 1 };
  const unsigned cores[] = { cor | (unsigned)(242 * a), cor | (unsigned)(140 * a) };
  gfx_degrade(r, r.h * 0.5f, 0, 2, pos, cores);
  gfx_anel(r, 0.5f, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGBA(NV_C_STROKE_SOFT) * a);
  inicialDe(nome, ini, sizeof ini);
  if (ini[0]) perfis_ui_texto(txt_linha_bruta(estilo, ini, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255), r, a);
}

// Avatar de 64 + título da folha, alinhados ao centro do avatar. Devolve a base.
static float cabecalho(GfxRect painel, int perfilIndice, float cr, float cg, float cb,
                       const char *nome, const char *titulo, float a) {
  GfxRect av = { painel.x + PEX_PAD, painel.y + PEX_PAD, PEX_CAB, PEX_CAB };
  GLuint avLocal = (perfilIndice > 0 && PEX_TEM(avatar_store_textura))
    ? avatar_store_textura(perfilIndice) : 0;
  if (avLocal) {
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect(av, avLocal, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f,
             GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
  } else {
    disco(av, cr, cg, cb, nome, F00_TXT(BODY_L), a);
  }
  float tx = av.x + av.w + NV_SP_ITEMS;
  TxtLinha t = txt_linha_corta_bruta(F00_TXT(TITLE), titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                    painel.x + painel.w - PEX_PAD - tx);
  txt_desenhar_alpha(t, tx, av.y + (av.h - t.h) * 0.5f, a);
  return av.y + av.h;
}

static void tituloPainel(GfxRect painel, const char *titulo, float a) {
  TxtLinha t = txt_linha_corta_bruta(F00_TXT(TITLE), titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                    painel.w - 2 * PEX_PAD);
  float pad = fluxo00 ? NV_SP_FLOW00_PANEL : PEX_PAD;
  txt_desenhar_alpha(t, painel.x + pad, painel.y + pad, a);
}

// U6cIa e JigtT compartilham a coluna de ações. Em contas cheias reduzimos
// apenas os intervalos para manter o rodapé dentro da área segura da TV.
static float intervaloTV(int n) { return n > 6 ? NV_SP_ITEMS : NV_SP_BLOCKS; }

static float alturaListaTV(int n) {
  return PEX_F00_TOPO + n * PEX_F00_H + (n - 1) * intervaloTV(n) +
         NV_SP_BLOCKS + NV_TXT_BODY_SIZE + NV_SP_FLOW00_PANEL;
}

static char focoItem;   // dono dos focos da coluna; a lista e as ações têm chaves diferentes
static float focoItemTV(int chave, int ativo) {
  // A camada que sai já não tem foco vivo: guarda o realce que tinha.
  return desenhaAntigo ? ativo : foco_vivo(&focoItem, chave + (est == PEX_LISTA ? 0 : 100 * est), ativo);
}

// Linha larga nao cresce: acende, afunda no OK e cede quando a seta passa do fim.
// Aberta antes de itemTV; quem abre devolve com gfx_transforma_por.
static GfxTransforma itemIniTV(GfxRect painel, int i, int n, int chave, int ativo) {
  if (desenhaAntigo) return gfx_transforma_ler();
  GfxRect r = { painel.x + NV_SP_FLOW00_PANEL, painel.y + PEX_F00_TOPO + i * (PEX_F00_H + intervaloTV(n)),
                painel.w - 2 * NV_SP_FLOW00_PANEL, PEX_F00_H };
  GfxTransforma t = gfx_item_ini(r, foco_vivo_toque(&focoItem, chave + (est == PEX_LISTA ? 0 : 100 * est), ativo));
  if (ativo && (bordaX.x != 0 || bordaY.x != 0)) gfx_transformar_sobre(0, 0, 1, bordaX.x, bordaY.x);
  return t;
}

static GfxRect itemTV(GfxRect painel, int i, int n, float f, float a) {
  GfxRect r = { painel.x + NV_SP_FLOW00_PANEL, painel.y + PEX_F00_TOPO + i * (PEX_F00_H + intervaloTV(n)),
                painel.w - 2 * NV_SP_FLOW00_PANEL, PEX_F00_H };
  if (f < 1.0f) perfis_ui_cor(r, NV_R_TILE, superficieRepouso(), a);
  if (f > 0.004f) { fluxo00_elevar(r, NV_R_TILE, a * f); fluxo00_papel(r, NV_R_TILE, a * f); }
  return r;
}

// A caixa do ícone de uma linha: 48x48 com o glifo de 24 no centro.
static void caixaIconeTV(GfxRect r, const char *icone, unsigned tinta, float f, float a) {
  // Sobre o papel, o branco do chip some: a caixa e o glifo passam à tinta.
  if (f > 0.004f) gfx_cor(r, NV_R_COMPACT / r.h, GFX_TOK_RGB(NV_C_P8_MANAGE_INK), GFX_TOK_A(NV_C_GLASS_CHIP) * a * f);
  if (f < 1.0f) perfis_ui_cor(r, NV_R_COMPACT, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1.0f - f));
  perfis_ui_icone((GfxRect){ r.x + 12, r.y + 12, 24, 24 }, icone, tinta, a);
}

static void dicaTV(GfxRect painel, const char *acao, float a) {
  perfis_ui_hint(painel.x + NV_SP_FLOW00_PANEL, painel.y + painel.h - NV_SP_FLOW00_PANEL - NV_TXT_BODY_SIZE,
                 "Voltar", acao, 0, a);
}

static void listaTV(const ContaPerfil *lista, int n, int adicionar, float a) {
  int total = n + adicionar;
  if (!total) return;
  float h = alturaListaTV(total);
  GfxRect painel = { (NV_TELA_W - PEX_F00_W) * 0.5f, (NV_TELA_H - h) * 0.5f, PEX_F00_W, h };
  tituloPainel(painel, i18n("Gerenciar perfis"), a);
  for (int i = 0; i < total; i++) {
    const ContaPerfil *p = i < n ? &lista[i] : NULL;
    int chave = p ? p->indice : PEX_CHAVE_ADICIONAR;
    float f = focoItemTV(chave, chave == focoChave);
    unsigned tinta = perfis_ui_meio(NV_C_GLASS_FG_88, NV_C_P8_MANAGE_INK, f);
    GfxTransforma tr = itemIniTV(painel, i, total, chave, chave == focoChave);
    GfxRect r = itemTV(painel, i, total, f, a);
    GfxRect av = { r.x + NV_SP_FLOW00_COMPACT, r.y + NV_SP_ITEMS, 48, 48 };
    if (p) {
      GLuint foto = PEX_TEM(avatar_store_textura) ? avatar_store_textura(chave) : 0;
      int opaca = 0;
      if (!foto && p->avatarUrl[0]) {
        foto = tex_obter_larg_qualquer(p->avatarUrl, av.w);
        opaca = foto && PEX_TEM(tex_opaca) && tex_opaca(p->avatarUrl);
      }
      if (foto) perfis_ui_foto(av, foto, opaca ? tex_aspecto(p->avatarUrl) : 0, opaca, a);
      else {
        float cr, cg, cb;
        corDoPerfil(p, &cr, &cg, &cb);
        disco(av, cr, cg, cb, p->nome, F00_TXT(BODY_L), a);
      }
    } else {
      caixaIconeTV(av, "aj_plus", perfis_ui_meio(NV_C_GLASS_FG, NV_C_P8_MANAGE_INK, f), f, a);
    }
    float x = av.x + av.w + NV_SP_ITEMS;
    int pin = p && perfis_acesso_protegido(p);
    int kids = p && perfil_infantil(chave);
    float reserva = (pin ? perfis_ui_largura_pin(0) + NV_SP_ITEMS : 0) + (kids ? PEX_ICONE + NV_SP_ITEMS : 0);
    TxtLinha t = txt_linha_corta_bruta(F00_TXT(ROW), p ? p->nome : i18n("Adicionar perfil"), 255, 255, 255, 255,
                                       r.x + r.w - NV_SP_BLOCKS - x - reserva);
    perfis_ui_tom(t, x, r.y + (r.h - t.h) * 0.5f, tinta, a);
    x += t.w + NV_SP_ITEMS;
    if (kids) {
      perfis_ui_icone((GfxRect){ x, r.y + (r.h - PEX_ICONE) * 0.5f, PEX_ICONE, PEX_ICONE }, "aj_baby", tinta, a);
      x += PEX_ICONE + NV_SP_ITEMS;
    }
    if (pin) {
      if (f > 0.004f) perfis_ui_icone((GfxRect){ x, r.y + (r.h - PEX_ICONE) * 0.5f, PEX_ICONE, PEX_ICONE }, "aj_lock", tinta, a * f);
      if (f < 1.0f) perfis_ui_selo_pin(x, r.y + r.h * 0.5f, 1, 0, a * (1.0f - f));
    }
    gfx_transforma_por(tr);
    if (!desenhaAntigo && !gfx_transformado())
      ponteiro_alvo(r.x, r.y, r.w, r.h, focarLista, ativarLista, i, chave);
  }
  dicaTV(painel, "Fechar", a);
}

// G-08: a fileira do seletor em modo de gestão. Cada avatar leva o lápis; o
// perfil infantil leva o selo. Atrás das folhas ela fica sob o véu, sem aro.
PerfisGrade perfisedit_grade(int n) {
  float d = n == CONTA_PERFIL_MAX ? PEX_GRADE_AV_CHEIO : PEX_GRADE_AV;
  float gap = n == CONTA_PERFIL_MAX ? PEX_GRADE_GAP_CHEIO : PEX_GRADE_GAP;
  float util = NV_TELA_W - 2 * NV_SP_TV_SAFE;
  if (n > 0 && n * d + (n - 1) * gap > util) {
    gap = NV_SP_FLOW00_ROW;
    d = fminf(d, (util - (n - 1) * gap) / n);
  }
  float x = (NV_TELA_W - (n * d + (n - 1) * gap)) * 0.5f;
  return (PerfisGrade){ x, d, gap, 1, 1, 1, 0, PEX_GRADE_FILA_Y, NULL };
}

static float mistura(float a, float b, float q) { return a + (b - a) * q; }

static float canal(unsigned a, unsigned b, int bits, float q) {
  return mistura((a >> bits) & 255, (b >> bits) & 255, q) / 255;
}

// O nome vai do corpo, da cor e do centro da fila aos da grade. O selo de PIN
// acompanha o nome até a coluna ficar só com ele.
static void nomeEmTransito(const ContaPerfil *p, const PerfisFila *fila, TxtLinha grade, float limiteGrade,
                           TxtEstilo estiloGrade, float opGrade, int focado, float cx, float y) {
  float q = fila->progresso, alfa = focado ? 1 : fila->alfa;
  int comPin = perfis_acesso_protegido(p);
  float reserva = comPin ? perfis_ui_largura_pin(0) + NV_SP_IN_BADGE : 0, limite = fila->limite - reserva;
  TxtEstilo estilo = focado ? fila->estiloFoco : fila->estilo;
  unsigned cor = focado ? fila->corFoco : fila->cor;
  TxtLinha nome = txt_linha_corta_bruta(estilo, p->nome, GFX_TOK_BYTES(cor), 255, limite);
  float op = alfa * mistura(GFX_TOK_A(cor), opGrade, q);
  reserva *= 1 - q;
  float w = mistura(nome.w, grade.w, q), h = mistura(nome.h, grade.h, q);
  float x = cx - (w + reserva) * 0.5f;
  if (q <= 0) txt_desenhar_alpha(nome, x, y, op); // mesmo pixel do repouso
  else if (txt_largura(estilo, p->nome) <= limite && txt_largura(estiloGrade, p->nome) <= limiteGrade) {
    // Uma só rasterização, a maior, encolhe até a caixa do destino. Duas camadas
    // engrossariam as bordas das letras.
    TxtLinha branco = txt_linha_bruta(estilo, p->nome, 255, 255, 255, 255);
    txt_desenhar_rect(branco, (GfxRect){ x, y, w, h }, canal(cor, NV_C_GLASS_FG, 24, q),
                      canal(cor, NV_C_GLASS_FG, 16, q), canal(cor, NV_C_GLASS_FG, 8, q), op);
  } else {
    // Nome longo: cada corpo corta em outra letra. Os dois partem da mesma borda
    // e do mesmo tamanho, então o começo coincide e só o final cede.
    int corpoFila, corpoGrade;
    txt_estilo_medidas(estilo, &corpoFila, NULL);
    txt_estilo_medidas(estiloGrade, &corpoGrade, NULL);
    float k = (float)corpoGrade / corpoFila, escala = mistura(1, k, q);
    txt_desenhar_rect(grade, (GfxRect){ x, y, grade.w * escala / k, h }, 1, 1, 1, op * fminf(1, 2 * q));
    txt_desenhar_rect(nome, (GfxRect){ x, y, nome.w * escala, h }, 1, 1, 1, op * fminf(1, 2 - 2 * q));
  }
  if (comPin) perfis_ui_selo_pin(x + w + NV_SP_IN_BADGE, y + h * 0.5f, 1, 0, fila->pin);
}

static void desenharGrade(float alfa, int ativa, const PerfisGrade *transicao) {
  // A publicação pode ocorrer entre atualizar e desenhar. O aro e os alvos
  // de toque precisam representar a mesma lista que o OK vai resolver.
  ContaPerfil lista[CONTA_PERFIL_MAX];
  if (!perfis_sessao_travar(perfis_sessao_geracao())) return;
  if (ativa) sincronizarLista();
  int n = perfis_n();
  for (int i = 0; i < n; i++) lista[i] = *perfis_item(i);
  int adicionar = fluxo00 && podeAdicionar();
  perfis_sessao_destravar();
  if (fluxo00) {
    listaTV(lista, n, adicionar, alfa);
    return;
  }
  if (n <= 0) return;
  const PerfisGrade repouso = perfisedit_grade(n), grade = transicao ? *transicao : repouso;
  const PerfisFila *fila = grade.fila && grade.fila->progresso < 1 ? grade.fila : NULL;
  int gestaoTv = layout_tv_ativo() && n < CONTA_PERFIL_MAX && (ativa || transicao);
  if (grade.titulo > 0) {
    TxtLinha titulo = txt_linha_corta_bruta(F00_TXT(DISPLAY), i18n("Gerenciar perfis"),
                                           GFX_TOK_BYTES(NV_C_GLASS_FG), 255, NV_TELA_W - 4 * NV_SP_TV_SAFE);
    txt_desenhar_alpha(titulo, (NV_TELA_W - titulo.w) * 0.5f, PEX_GRADE_TITULO_Y, alfa * grade.titulo);
  }
  float d = grade.diametro, gap = grade.vao, x0 = grade.x + d * 0.5f;
  for (int i = 0; i < n; i++) {
    const ContaPerfil *p = &lista[i];
    float f = p->indice > 0 && p->indice <= CONTA_PERFIL_MAX ? animFocoLista[p->indice]
                                                            : (p->indice == focoChave);
    int focado = ativa && p->indice == focoChave;
    if (transicao) f = focado;
    float anel = focado ? f : 0;
    float a = alfa * (focado ? 1 : grade.fileira);
    if (a <= 0) continue;
    float escala = gestaoTv ? NV_SP_ITEMS / PEX_GRADE_AV : NV_FOCUS_SCALE - 1;
    float lado = d * (1 + escala * f), raio = lado * 0.5f;
    float px = x0 + i * (d + gap), py = grade.y;
    GfxRect av = { px - raio, py - raio, lado, lado };
    float cr, cg, cb;
    corDoPerfil(p, &cr, &cg, &cb);
    if (anel > 0.01f) perfis_ui_brilho(av, raio, NV_SP_COLUMNS, NV_SP_FLOW00_CAPTION, anel * a);
    {
      GLuint avLocal = PEX_TEM(avatar_store_textura) ? avatar_store_textura(p->indice) : 0;
      // Só reutilizar foto já residente. O seletor continua dono do pedido.
      float aspecto = !avLocal && p->avatarUrl[0] ? tex_aspecto(p->avatarUrl) : 0;
      GLuint foto = aspecto > 0 ? tex_obter_larg_qualquer(p->avatarUrl, d) : 0;
      if (avLocal) {
        gfx_tex_aspect_atual = 0.0f;
        gfx_rect(av, avLocal, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f,
                 GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
      } else if (foto) {
        // A fila mostra o PNG recortado, sem o fundo opaco do card. O card entra
        // por baixo na primeira metade e o recorte sai na segunda, sem piscar.
        float baixo = fila ? a * fminf(1, 2 * fila->progresso) : a;
        float cima = fila ? a * fminf(1, 2 - 2 * fila->progresso) : 0;
        gfx_tex_aspect_atual = aspecto;
        gfx_card_forcar_cover_atual = 1;
        if (baixo > 0) gfx_rect(av, foto, GFX_CARD, 0, 0, 0, raio / av.h, 0, 0, 0, baixo);
        gfx_card_forcar_cover_atual = 0;
        if (cima > 0) gfx_rect(av, foto, GFX_ARTE, 0, 0, 0, 0, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), cima);
        gfx_tex_aspect_atual = 0;
      } else {
        disco(av, cr, cg, cb, p->nome, TXT_PAPEL_FLOW00_INITIAL, a);
      }
    }
    if (anel > 0.01f && ajustes_vidro_contorno())
      gfx_anel_fora(av, 0.5f, gestaoTv ? NV_BORDER_FLOW00_PHOTO : NV_BORDER_FLOW00_EMPHASIS,
                    NV_BORDER_FLOW00_EMPHASIS, GFX_TOK_RGB(NV_C_GLASS_FG), anel * a);
    if (grade.selos > 0) {
      float escalaSelo = grade.reduzida ? 1 : 0.6f + 0.4f * grade.selos;
      float selo = NV_SP_TV_SAFE * escalaSelo, lapis = NV_TXT_LABEL_SIZE * escalaSelo;
      float op = a * grade.selos;
      // Em T11 o pivô do lápis começa uma margem acima e à esquerda,
      // assentando no arco junto com o título. Reduzido usa o pivô final.
      float recuo = grade.reduzida ? 0 : fminf(NV_SP_ITEMS, NV_SP_TV_SAFE * (1 - grade.titulo));
      GfxRect s = { px + raio * 0.65f - recuo - selo * 0.5f, py - raio * 0.70f - recuo - selo * 0.5f, selo, selo };
      perfis_ui_cor(s, selo * 0.5f, NV_C_GLASS_BG, op * 0.8f);
      perfis_ui_icone((GfxRect){ s.x + (selo - lapis) * 0.5f, s.y + (selo - lapis) * 0.5f, lapis, lapis },
                      "aj_pencil", NV_C_GLASS_FG, op);
    }
    if (perfil_infantil(p->indice)) {
      TxtLinha k = txt_linha_bruta(F00_TXT(MIN), i18n("Infantil"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      float kw = k.w + 2 * NV_SP_FLOW00_CAPTION, kh = k.h + 2 * NV_SP_IN_BADGE;
      GfxRect c = { av.x + av.w - kw, py + raio * 0.53f, kw, kh };
      float q = fila ? fila->progresso : 1;
      float op = !fila ? a : focado ? 1 : fila->alfa;
      c = (GfxRect){ mistura(av.x + lado * 0.7f, c.x, q), mistura(av.y + lado * 0.75f, c.y, q),
                     mistura(k.w + NV_SP_FLOW00_COMPACT, kw, q), mistura(32, kh, q) };
      gfx_cor(c, NV_R_BADGE / c.h, canal(NV_C_GLASS_SOLID, NV_C_GLASS_BG, 24, q),
              canal(NV_C_GLASS_SOLID, NV_C_GLASS_BG, 16, q), canal(NV_C_GLASS_SOLID, NV_C_GLASS_BG, 8, q),
              op * mistura(1, 0.8f, q));
      perfis_ui_texto(k, c, op);
    }
    TxtEstilo estilo = gestaoTv ? (focado ? TXT_PAPEL_BODY_L_STRONG : TXT_PAPEL_BODY_L)
                                : (anel > 0.5f ? TXT_PAPEL_ROW_FOCUS : TXT_PAPEL_ROW);
    // Em T11 o corte do nome é o do destino. A coluna ainda está mudando.
    float limite = (fila ? repouso.diametro + repouso.vao : d + gap) - NV_SP_IN_BADGE;
    TxtLinha nome = txt_linha_corta_bruta(estilo, p->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, limite);
    float ny = py + d * 0.5f + (gestaoTv ? NV_SP_FLOW00_INSET : NV_SP_BLOCKS);
    float op = gestaoTv ? (focado ? 1 : GFX_TOK_A(NV_C_GLASS_FG_88)) : 0.66f + 0.34f * anel;
    if (fila) nomeEmTransito(p, fila, nome, limite, estilo, op, focado, px, ny);
    else txt_desenhar_alpha(nome, px - nome.w * 0.5f, ny, a * op);
    if (ativa && !ponteiroGradeSuspenso && !desenhaAntigo && !gfx_transformado())
      ponteiro_alvo(av.x, av.y, av.w, ny + nome.h - av.y, focarLista, ativarLista, i, p->indice);
  }
}

// G-09: Renomear, Personalizar avatar, Cor (com amostra) e Remover por ultimo.
static void desenharAcoes(GfxRect painel, float a) {
  static const char *const rotulos[] = { "Renomear", "Personalizar avatar", "Cor", "Remover" };
  static const char *const icones[] = { "aj_pencil", "aj_sparkles", "aj_palette", "aj_trash-2" };
  const ContaPerfil *p = perfilAlvo();
  float cr, cg, cb;
  corDoPerfil(p, &cr, &cg, &cb);
  float y = 0;
  if (fluxo00) {
    tituloPainel(painel, p ? p->nome : "", a);
    dicaTV(painel, "Voltar à lista", a);
  } else y = cabecalho(painel, p ? p->indice : 0, cr, cg, cb, p ? p->nome : "", p ? p->nome : "", a) + NV_SP_BLOCKS;
  int linhas = nAcoes();
  for (int i = 0; i < linhas; i++) {
    GfxRect r = { painel.x + PEX_PAD, y + i * (PEX_ACAO_H + PEX_ACAO_GAP), painel.w - 2 * PEX_PAD, PEX_ACAO_H };
    int focada = i == foco, remover = i == PEX_REMOVER;
    float f = fluxo00 ? focoItemTV(i, focada) : focada;
    GfxTransforma tr = fluxo00 ? itemIniTV(painel, i, linhas, i, focada) : gfx_transforma_ler();
    if (fluxo00) r = itemTV(painel, i, linhas, f, a);
    else if (focada) perfis_ui_cor(r, NV_R_TILE, superficieFoco(), a);
    unsigned tinta = fluxo00 ? perfis_ui_meio(NV_C_GLASS_FG_88, NV_C_P8_MANAGE_INK, f) :
                     remover ? NV_C_STATUS_RED : focada ? NV_C_GLASS_FG : NV_C_GLASS_FG_88;
    float ix = r.x + (fluxo00 ? NV_SP_FLOW00_COMPACT : NV_SP_BLOCKS), lado = fluxo00 ? 48 : PEX_ICONE;
    GfxRect caixa = { ix, r.y + (r.h - lado) * 0.5f, lado, lado };
    if (fluxo00) caixaIconeTV(caixa, icones[i], remover ? NV_C_STATUS_RED : perfis_ui_meio(NV_C_GLASS_FG, NV_C_P8_MANAGE_INK, f), f, a);
    else perfis_ui_icone(caixa, icones[i], tinta, a);
    float tx = ix + lado + NV_SP_ITEMS;
    float direita = i == PEX_MUDAR_COR ? PEX_ACAO_PONTO + 2 * NV_SP_BLOCKS : NV_SP_BLOCKS;
    TxtEstilo estilo = fluxo00 ? F00_TXT(ROW)
                               : txt_papel(NV_TXT_ROW_SIZE, focada ? NV_TXT_ROW_FOCUS_WEIGHT : NV_TXT_ROW_WEIGHT);
    TxtLinha t = txt_linha_corta_bruta(estilo, i18n(rotulos[i]), 255, 255, 255, 255,
                                      r.x + r.w - direita - tx);
    perfis_ui_tom(t, tx, r.y + (r.h - t.h) * 0.5f, tinta, a);
    if (!fluxo00 && i == PEX_MUDAR_COR)
      gfx_cor((GfxRect){ r.x + r.w - NV_SP_BLOCKS - PEX_ACAO_PONTO, r.y + (r.h - PEX_ACAO_PONTO) * 0.5f,
                         PEX_ACAO_PONTO, PEX_ACAO_PONTO }, 0.5f, cr, cg, cb, a);
    gfx_transforma_por(tr);
    if (!desenhaAntigo && !gfx_transformado()) ponteiro_alvo(r.x, r.y, r.w, r.h, focarAcao, NULL, i, 0);
  }
}

// Uma amostra da paleta: superfície de foco atrás, disco que cresce, ✓ na escolhida.
static void amostraCor(GfxRect celula, float disco0, float cresce, int i, int marcada, float a) {
  float f = animFocoCor[i];
  if (f > 0.01f) perfis_ui_cor(celula, celula.h * 0.5f, superficieFoco(), a * f);
  float lado = disco0 + cresce * f;
  GfxRect c = { celula.x + (celula.w - lado) * 0.5f, celula.y + (celula.h - lado) * 0.5f, lado, lado };
  perfis_ui_cor(c, lado * 0.5f, CORES[i], a);
  if (marcada) {
    const float glifo = PEX_ICONE;
    perfis_ui_icone((GfxRect){ c.x + (lado - glifo) * 0.5f, c.y + (lado - glifo) * 0.5f, glifo, glifo },
                    "aj_check", NV_C_GLASS_FG, a);
  }
}

// Grade 8×2 do Fluxo 00: a amostra em foco cresce de 60 para 72, sobe com a
// luz da própria cor e afasta as vizinhas da fileira. O ✓ é a escolhida.
static void gradeCorTV(float x, float y, int marcada, int base,
                       void (*focar)(int, int), void (*ativar)(int, int), float a) {
  for (int lin = 0; lin < PEX_COR_TOTAL / PEX_NOVO_COLS; lin++) {
    float cx = x, some = 0;
    for (int c = 0; c < PEX_NOVO_COLS; c++) {
      int i = lin * PEX_NOVO_COLS + c;
      float f = animFocoCor[i], lado = PEX_F00_COR + (PEX_F00_COR_FOCO - PEX_F00_COR) * f;
      if (!desenhaAntigo && !gfx_transformado()) ponteiro_alvo(cx, y, lado, lado, focar, ativar, base + i, 0);
      // O vizinho cede pela luz; a propria amostra tem a mola do foco e afunda no OK.
      const int emFoco = !desenhaAntigo && foco == base + i;
      const float slot = lado;
      if (!desenhaAntigo)
        lado = (PEX_F00_COR + (PEX_F00_COR_FOCO - PEX_F00_COR) * foco_vivo_forma(animFocoCor, i, emFoco)) *
               foco_vivo_toque(animFocoCor, i, emFoco);
      GfxRect r = { cx + (slot - lado) * 0.5f + (emFoco ? bordaX.x : 0), y + (slot - lado) * 0.5f + (emFoco ? bordaY.x : 0),
                    lado, lado };
      float raio = NV_R_TILE + 3 * f;
      if (f > 0.01f) {
        fluxo00_sombra(r, raio, 9, 20, NV_C_FLOW00_SHADOW, 0x48 / 92.0f * a * f);
        // O brilho é a própria cor clareada, com o canal dominante no máximo,
        // a 0x90. A mancha do shader sai com metade da força da sombra da
        // prancha na borda, daí o dobro.
        unsigned claro = 0xFFu, maiorCanal = 0;
        for (int k = 8; k < 32; k += 8) maiorCanal = SDL_max(maiorCanal, (CORES[i] >> k) & 255u);
        for (int k = 8; k < 32; k += 8) {
          unsigned v = (CORES[i] >> k) & 255u;
          claro |= (v == maiorCanal ? 255u : v + (255u - v) * 45u / 100u) << k;
        }
        fluxo00_sombra(r, raio, 3, 24, claro, 2 * 144.0f / 255.0f * a * f);
      }
      perfis_ui_cor(r, raio, CORES[i], a);
      if (i == marcada) {
        GfxRect selo = { r.x + (lado - 30) * 0.5f, r.y + (lado - 30) * 0.5f, 30, 30 };
        perfis_ui_cor(selo, 15, NV_C_FLOW00_MEDIA_LABEL_SCRIM, a);
        perfis_ui_icone((GfxRect){ selo.x + 5, selo.y + 5, 20, 20 }, "aj_check", NV_C_TEXT_PRIMARY, a);
      }
      cx += slot + NV_SP_ITEMS;
      some += f;
    }
    // Soma dos focos, e não o maior: na troca dentro da fileira um desce
    // enquanto o outro sobe, e a fileira de baixo ficaria indo e voltando.
    y += PEX_F00_COR + (PEX_F00_COR_FOCO - PEX_F00_COR) * anim_clamp(some, 0, 1) + NV_SP_ITEMS;
  }
}

// G-11: «Cor de Ana», 16 cores em 4×4; o avatar do cabeçalho prova a cor focada.
static void desenharCores(GfxRect painel, float a) {
  if (fluxo00) {
    tituloPainel(painel, i18n("Cor"), a);
    gradeCorTV(painel.x + NV_SP_FLOW00_PANEL, painel.y + PEX_F00_TOPO, corSelecionada(), 0, focarCor, NULL, a);
    dicaTV(painel, "Voltar", a);
    return;
  }
  const ContaPerfil *p = perfilAlvo();
  char tit[128];
  snprintf(tit, sizeof tit, i18n("Cor de %s"), p ? p->nome : "");
  float cr, cg, cb;
  corDaPaleta(foco, &cr, &cg, &cb);
  float x = painel.x + PEX_PAD;
  float y = cabecalho(painel, 0, cr, cg, cb, p ? p->nome : "", tit, a) + NV_SP_BLOCKS;
  int selecionada = corSelecionada();
  for (int i = 0; i < PEX_COR_TOTAL; i++) {
    GfxRect r = { x + (i % PEX_COR_COLS) * (PEX_COR_CELULA + NV_SP_ITEMS),
                  y + (i / PEX_COR_COLS) * (PEX_COR_CELULA + NV_SP_ITEMS), PEX_COR_CELULA, PEX_COR_CELULA };
    amostraCor(r, PEX_COR_DISCO, PEX_COR_CRESCE, i, i == selecionada, a);
    if (!desenhaAntigo && !gfx_transformado()) ponteiro_alvo(r.x, r.y, r.w, r.h, focarCor, NULL, i, 0);
  }
}

// Fluxo 00: a pergunta diz o que se perde e o foco nasce em Cancelar.
static void desenharConfirmaTV(GfxRect painel, float a) {
  const ContaPerfil *p = perfilAlvo();
  char titulo[192];
  snprintf(titulo, sizeof titulo, i18n("Remover %s? O progresso dele sai da conta."), p ? p->nome : "");
  float x = painel.x + NV_SP_FLOW00_PANEL, w = painel.w - 2 * NV_SP_FLOW00_PANEL;
  txt_bloco_bruto(F00_TXT(TITLE), titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), x, painel.y + NV_SP_FLOW00_PANEL, w,
                  PEX_F00_CONF_LH, a, 2);
  const char *rotulos[] = { i18n("Cancelar"), i18n("Remover") };
  float bw = (w - NV_SP_BUTTONS) * 0.5f;
  if (!desenhaAntigo) {
    movfoco_passo(&confirmaMov, foco, 0, anim_dt_quadro);
    confirmaMov.toqueEsc = foco_vivo_toque(&confirmaMov, foco, 1);
  }
  for (int i = 0; i < 2; i++) {
    GfxRect b = { x + i * (bw + NV_SP_BUTTONS), painel.y + painel.h - NV_SP_FLOW00_PANEL - PEX_F00_CONF_BTN,
                  bw, PEX_F00_CONF_BTN };
    float f = focoItemTV(i, foco == i);
    GfxTransforma tr = movfoco_ini(b, movfoco_pose_faixa(&confirmaMov, i, MOVF_BOTAO, 0, 1));
    if (f < 1.0f) perfis_ui_cor(b, b.h * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
    if (f > 0.004f) { fluxo00_luz(b, a * f); fluxo00_papel(b, b.h * 0.5f, a * f); }
    unsigned tinta = i ? NV_C_STATUS_RED : perfis_ui_meio(NV_C_GLASS_FG_88, NV_C_P8_MANAGE_INK, f);
    TxtLinha leve = txt_linha_corta_bruta(fluxo00_txt(NV_TXT_LABEL_SIZE, NV_TXT_LABEL_WEIGHT), rotulos[i],
                                          255, 255, 255, 255, bw - 2 * NV_SP_ITEMS);
    TxtLinha forte = txt_linha_corta_bruta(fluxo00_txt(NV_TXT_LABEL_SIZE, NV_TXT_SECTION_WEIGHT), rotulos[i],
                                           255, 255, 255, 255, bw - 2 * NV_SP_ITEMS);
    perfis_ui_peso(leve, b.x + (b.w - leve.w) * 0.5f, forte, b.x + (b.w - forte.w) * 0.5f,
                   b.y + (b.h - leve.h) * 0.5f, tinta, f, a);
    movfoco_fim(tr);
    if (!desenhaAntigo && !gfx_transformado())
      ponteiro_alvo(b.x, b.y, b.w, b.h, focarConfirma, ativarConfirma, i, 0);
  }
}

// G-12: «Remover Clara?», foco inicial em Manter.
static void desenharConfirma(GfxRect painel, float a) {
  const ContaPerfil *p = perfilAlvo();
  const char *nome = p ? p->nome : "";
  char tit[128], rotulo[128];
  snprintf(tit, sizeof tit, i18n("Remover %s?"), nome);
  snprintf(rotulo, sizeof rotulo, i18n("Remover %s"), nome);
  float cr, cg, cb;
  corDoPerfil(p, &cr, &cg, &cb);
  float x = painel.x + PEX_PAD, w = painel.w - 2 * PEX_PAD;
  float y = cabecalho(painel, p ? p->indice : 0, cr, cg, cb, nome, tit, a) + NV_SP_BLOCKS;
  txt_bloco_corta(TXT_PAPEL_BODY,
                  i18n("O progresso dela sai da conta: Continuar, Diário e Salvos deste perfil."),
                  GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w - NV_SP_BLOCKS, PEX_CONF_LH,
                  a * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  float by = y + 2 * PEX_CONF_LH + NV_SP_BLOCKS;
  const char *r0 = i18n("Manter");
  GfxRect b0 = { x, by, modal21_botao_largura(r0, NULL), MODAL21_BOTAO_H };
  GfxRect b1 = { b0.x + b0.w + MODAL21_BOTAO_GAP, by, modal21_botao_largura(rotulo, "aj_trash-2"), MODAL21_BOTAO_H };
  if (b1.x + b1.w > x + w) b1.w = x + w - b1.x;
  modal21_botao(b0, r0, NULL, foco == 0, MODAL21_BTN_NORMAL, a);
  if (foco != 1) perfis_ui_cor(b1, b1.h * 0.5f, NV_C_STATUS_RED_TINT, a);
  modal21_botao(b1, rotulo, "aj_trash-2", foco == 1, MODAL21_BTN_PERIGO, a);
  if (!desenhaAntigo && !gfx_transformado()) {
    ponteiro_alvo(b0.x, b0.y, b0.w, b0.h, focarConfirma, ativarConfirma, 0, 0);
    ponteiro_alvo(b1.x, b1.y, b1.w, b1.h, focarConfirma, ativarConfirma, 1, 0);
  }
}

// G-13: nome, 16 cores em 8×2, Perfil infantil e Adicionar, num só painel.
static void desenharNovo(GfxRect painel, float a) {
  if (fluxo00) {
    float px = painel.x + NV_SP_FLOW00_PANEL, py = painel.y + PEX_F00_TOPO;
    tituloPainel(painel, i18n("Cor"), a);
    TxtLinha sub = txt_linha_corta_bruta(F00_TXT(BODY), i18n("Novo perfil · próximo: salvar"),
                                         GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, painel.w - 2 * NV_SP_FLOW00_PANEL);
    txt_desenhar_alpha(sub, px, py, a * GFX_TOK_A(NV_C_GLASS_FG_66));
    gradeCorTV(px, py + PEX_F00_COR_SUB, corNova, PEX_NV_COR0, focarNovo, ativarNovo, a);
    dicaTV(painel, "Voltar", a);
    return;
  }
  int alvos = !desenhaAntigo && !gfx_transformado();
  float x = painel.x + PEX_PAD, direita = painel.x + painel.w - PEX_PAD;
  tituloPainel(painel, i18n("Adicionar perfil"), a);

  float cr, cg, cb;
  corDaPaleta(corNova, &cr, &cg, &cb);
  GfxRect av = { x, painel.y + PEX_NOVO_AV_Y, PEX_NOVO_AV, PEX_NOVO_AV };
  disco(av, cr, cg, cb, nomeValido(nomeNovo) ? nomeNovo : i18n("Novo perfil"), F00_TXT(BODY_L), a);

  float fx = av.x + av.w + NV_SP_FLOW00_COMPACT;
  GfxRect campo = { fx, av.y + (av.h - PEX_CAB) * 0.5f, direita - fx, PEX_CAB };
  perfis_ui_cor(campo, campo.h * 0.5f, foco == PEX_NV_NOME ? superficieFoco() : superficieRepouso(), a);
  int vazio = !nomeNovo[0];
  unsigned tinta = vazio ? NV_C_GLASS_FG_66 : NV_C_GLASS_FG;
  TxtLinha t = txt_linha_corta_bruta(F00_TXT(BODY_L), vazio ? i18n("Nome do perfil") : nomeNovo,
                                    GFX_TOK_BYTES(tinta), 255, campo.w - 2 * NV_SP_BLOCKS);
  txt_desenhar_alpha(t, campo.x + NV_SP_BLOCKS, campo.y + (campo.h - t.h) * 0.5f, a * GFX_TOK_A(tinta));
  if (alvos) ponteiro_alvo(campo.x, campo.y, campo.w, campo.h, focarNovo, ativarNovo, PEX_NV_NOME, 0);

  TxtLinha leg = txt_linha_bruta(F00_TXT(CAPTION), i18n("Cor"), GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
  txt_desenhar_alpha(leg, x, painel.y + PEX_NOVO_COR_Y - leg.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  for (int i = 0; i < PEX_COR_TOTAL; i++) {
    GfxRect r = { x + (i % PEX_NOVO_COLS) * PEX_NOVO_PASSO,
                  painel.y + PEX_NOVO_GRADE_Y + (i / PEX_NOVO_COLS) * PEX_NOVO_PASSO,
                  PEX_NOVO_CELULA, PEX_NOVO_CELULA };
    amostraCor(r, PEX_NOVO_DISCO, PEX_NOVO_CELULA - PEX_NOVO_DISCO - NV_SP_IN_BADGE, i, i == corNova, a);
    if (alvos) ponteiro_alvo(r.x, r.y, r.w, r.h, focarNovo, ativarNovo, PEX_NV_COR0 + i, 0);
  }

  float ky = painel.y + PEX_NOVO_KIDS_Y;
  TxtLinha kl = txt_linha_bruta(F00_TXT(BODY_L), i18n("Perfil infantil"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float lx = x + PEX_ICONE + NV_SP_ITEMS, xDir = lx + kl.w + NV_SP_ITEMS + PEX_INTERRUPTOR_W;
  GfxRect linha = { x - NV_SP_ITEMS, ky - MODAL21_BOTAO_H * 0.5f, xDir - x + 2 * NV_SP_ITEMS, MODAL21_BOTAO_H };
  if (foco == PEX_NV_KIDS) perfis_ui_cor(linha, linha.h * 0.5f, superficieFoco(), a);
  perfis_ui_icone((GfxRect){ x, ky - PEX_ICONE * 0.5f, PEX_ICONE, PEX_ICONE }, "aj_baby", NV_C_GLASS_FG, a);
  txt_desenhar_alpha(kl, lx, ky - kl.h * 0.5f, a);
  ajustes_ui_interruptor(xDir, ky, animInfantil, a);
  if (alvos) ponteiro_alvo(linha.x, linha.y, linha.w, linha.h, focarNovo, ativarNovo, PEX_NV_KIDS, 0);

  const char *rot = i18n("Adicionar");
  GfxRect b = { x, painel.y + PEX_NOVO_BOTAO_Y, modal21_botao_largura(rot, "aj_plus"), MODAL21_BOTAO_H };
  if (foco != PEX_NV_ADD)
    perfis_ui_cor(b, b.h * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  modal21_botao(b, rot, "aj_plus", foco == PEX_NV_ADD, MODAL21_BTN_NORMAL, a);
  if (alvos) ponteiro_alvo(b.x, b.y, b.w, b.h, focarNovo, ativarNovo, PEX_NV_ADD, 0);
}

// G-10: avatar e título, o campo com o cursor e a grade 10×3 + Espaço, Apagar,
// Maiúsculas e Pronto. Foco papel/tinta (D31): a tecla focada é cheia no acento.
static void tecTecla(GfxRect r, const char *rotulo, int i, int ligada, float a) {
  static char focoTec;
  float f = foco_vivo(&focoTec, i, i == tecFoco);
  unsigned tinta = NV_C_GLASS_FG;
  if (!gfx_transformado()) ponteiro_alvo(r.x, r.y, r.w, r.h, tecFocar, tecTocar, i, 0);
  GfxTransforma tr = gfx_item_ini(r, foco_vivo_escala(&focoTec, i, i == tecFoco, NV_FOCUS_SCALE));
  if (i == tecFoco && (bordaX.x != 0 || bordaY.x != 0)) gfx_transformar_sobre(0, 0, 1, bordaX.x, bordaY.x);
  if (f < 1.0f) perfis_ui_cor(r, r.h * 0.5f, ligada ? superficieFoco() : superficieRepouso(), a);
  if (f > 0.004f) {
    float ar, ag, ab;
    unsigned t8 = (unsigned)(255 * ajustes_acento_tinta(&ar, &ag, &ab));
    gfx_cor(r, 0.5f, ar, ag, ab, a * f);
    tinta = perfis_ui_meio(NV_C_GLASS_FG, t8 << 24 | t8 << 16 | t8 << 8 | 255u, f);
  }
  TxtLinha leve = txt_linha_corta_bruta(txt_papel(NV_TXT_ROW_SIZE, NV_TXT_ROW_WEIGHT), rotulo,
                                        255, 255, 255, 255, r.w - NV_SP_ITEMS);
  TxtLinha forte = txt_linha_corta_bruta(txt_papel(NV_TXT_ROW_SIZE, NV_TXT_ROW_FOCUS_WEIGHT), rotulo,
                                         255, 255, 255, 255, r.w - NV_SP_ITEMS);
  perfis_ui_peso(leve, r.x + (r.w - leve.w) * 0.5f, forte, r.x + (r.w - forte.w) * 0.5f,
                 r.y + (r.h - leve.h) * 0.5f, tinta, f, a);
  gfx_transforma_por(tr);
}

static void desenharTeclado(float a) {
  GfxRect painel = { (NV_TELA_W - PEX_TEC_W) * 0.5f, PEX_TEC_Y, PEX_TEC_W, PEX_TEC_H };
  // No sólido só o miolo opaco do painel assentado pode ocultar o véu.
  int recortar = gfx_opt_a4_ativo() && !ajustes_vidro() && a >= 0.9995f &&
                 gfx_opacidade_grupo >= 0.9995f && gfx_osd_mult >= 0.999f &&
                 gfx_hdr_ui >= 0.999f && !gfx_transformado();
  if (recortar) {
    float margem = NV_R_ISLAND + 3.0f, escala = gfx_escala();
    GfxRect miolo = { (painel.x + margem) * escala, (painel.y + margem) * escala,
                      (painel.w - 2 * margem) * escala, (painel.h - 2 * margem) * escala };
    gfx_furo_definir(&miolo);
  }
  unsigned veu = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
  perfis_ui_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, veu, a * veuP);
  if (recortar) gfx_furo_limpar();
  perfis_ui_painel(painel, a);
  float cr, cg, cb;
  const char *nome, *titulo;
  int cabIndice = 0;
  if (est == PEX_NOVO) {
    corDaPaleta(corNova, &cr, &cg, &cb);
    nome = nomeValido(nomeNovo) ? nomeNovo : i18n("Novo perfil");
    titulo = i18n("Adicionar perfil");
  } else {
    const ContaPerfil *p = perfilAlvo();
    corDoPerfil(p, &cr, &cg, &cb);
    cabIndice = p ? p->indice : 0;
    nome = p ? p->nome : "";
    titulo = i18n("Renomear");
  }
  cabecalho(painel, cabIndice, cr, cg, cb, nome, titulo, a);

  float x = painel.x + PEX_PAD;
  GfxRect campo = { x, painel.y + PEX_TEC_CAMPO_Y, painel.w - 2 * PEX_PAD, PEX_CAB };
  perfis_ui_cor(campo, campo.h * 0.5f, superficieRepouso(), a);
  GfxRect icone = { campo.x + campo.w - PEX_TEC_CAMPO_PAD - PEX_ICONE,
                    campo.y + (campo.h - PEX_ICONE) * 0.5f, PEX_ICONE, PEX_ICONE };
  perfis_ui_icone(icone, "aj_keyboard", NV_C_GLASS_FG_66, a);
  if (!gfx_transformado())
    ponteiro_alvo(campo.x, campo.y, campo.w, campo.h, NULL, abrirTecladoCompleto, 0, 0);
  float tw = campo.w - 3 * PEX_TEC_CAMPO_PAD - PEX_ICONE - PEX_TEC_CURSOR_DX - PEX_TEC_CURSOR_W;
  TxtLinha t = txt_linha_corta_bruta(F00_TXT(BODY_L), teclado_texto(), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw);
  float tx = campo.x + PEX_TEC_CAMPO_PAD;
  if (teclado_texto()[0]) txt_desenhar_alpha(t, tx, campo.y + (campo.h - t.h) * 0.5f, a);
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  float cx = tx + (teclado_texto()[0] ? t.w + PEX_TEC_CURSOR_DX : 0);
  gfx_cor((GfxRect){ cx, campo.y + (campo.h - PEX_TEC_CURSOR_H) * 0.5f, PEX_TEC_CURSOR_W, PEX_TEC_CURSOR_H },
          0, ar, ag, ab, a);

  for (int i = 0; i < PEX_TEC_CARACTERES; i++) {
    char s[8];
    tecGlifo(i, s, sizeof s);
    GfxRect r = { x + (i % PEX_TEC_COLS) * PEX_TEC_PASSO_X,
                  painel.y + PEX_TEC_GRADE_Y + (i / PEX_TEC_COLS) * PEX_TEC_PASSO_Y,
                  PEX_TEC_TECLA_W, PEX_TEC_TECLA_H };
    tecTecla(r, s, i, 0, a);
  }
  float bx = x;
  for (int i = PEX_TEC_ESPACO; i < PEX_TEC_TOTAL; i++) {
    float w = TEC_ACOES_W[i - PEX_TEC_ESPACO];
    GfxRect r = { bx, painel.y + PEX_TEC_ACOES_Y, w, PEX_TEC_TECLA_H };
    tecTecla(r, i18n(TEC_ACOES[i - PEX_TEC_ESPACO]), i, i == PEX_TEC_CAPS && tecCaps, a);
    bx += w + PEX_TEC_VAO;
  }
}

static void desenharEspera(GfxRect painel, Uint32 agora, float a) {
  int erro = est == PEX_ERRO;
  tituloPainel(painel, i18n("Gerenciar perfis"), a);
  float cx = painel.x + painel.w * 0.5f;
  const float lado = NV_SP_FLOW00_PANEL;
  if (erro) perfis_ui_icone((GfxRect){ cx - lado * 0.5f, painel.y + 158.5f, lado, lado },
                             "aj_wifi-off", NV_C_STATUS_RED, a);
  else perfis_ui_spinner(cx, painel.y + 180.5f, lado, agora, ajustes_animacoes_reduzidas(), a);
  unsigned cor = erro ? NV_C_STATUS_RED : NV_C_GLASS_FG_88;
  const char *mensagem = i18n("Salvando...");
  if (erro) mensagem = pexCriacaoPendente ? i18n("OK para tentar de novo · Voltar para fechar")
                                        : i18n(fluxo00 ? "Sem conexão. Suas alterações não foram salvas."
                                                       : "Não foi possível salvar");
  TxtLinha t = txt_linha_corta_bruta(F00_TXT(BODY_L_STRONG), mensagem,
      GFX_TOK_BYTES(cor), 255, painel.w - 2 * PEX_PAD);
  txt_desenhar_alpha(t, cx - t.w * 0.5f, painel.y + 218.0f, a * GFX_TOK_A(cor));
  if (fluxo00 && erro && !pexCriacaoPendente) {
    const char *acao = alvo < 0 && nomeValido(nomeNovo) ? "Voltar" : "Voltar à lista";
    float y = painel.y + painel.h - NV_SP_FLOW00_PANEL - NV_TXT_BODY_SIZE;
    float x = perfis_ui_hint(painel.x + NV_SP_FLOW00_PANEL, y, "OK", acao, 0, a);
    perfis_ui_hint(x + NV_SP_ITEMS, y, "Voltar", acao, 0, a);
  }
}

static GfxRect painelDe(PEXEstado e) {
  float w = PEX_ACAO_W, y = -1, h = 0;
  switch (e) {
    case PEX_ACAO: {
      int linhas = nAcoes();
      y = PEX_ACAO_Y;
      h = 2 * PEX_PAD + PEX_CAB + NV_SP_BLOCKS + linhas * PEX_ACAO_H + (linhas - 1) * PEX_ACAO_GAP;
      break;
    }
    case PEX_COR:
      w = PEX_COR_W;
      h = 2 * PEX_PAD + PEX_CAB + NV_SP_BLOCKS + 4 * PEX_COR_CELULA + 3 * NV_SP_ITEMS;
      break;
    case PEX_CONFIRMA:
      w = PEX_CONF_W; y = PEX_CONF_Y;
      h = 2 * PEX_PAD + PEX_CAB + 2 * NV_SP_BLOCKS + 2 * PEX_CONF_LH + MODAL21_BOTAO_H;
      break;
    case PEX_NOVO:
      w = PEX_NOVO_W; h = PEX_NOVO_H;
      y = fmaxf(PEX_NOVO_Y, NV_SP_TV_SAFE + nv_inset_t + MODAL21_BOTAO_H + NV_SP_ITEMS);
      break;
    case PEX_SALVANDO:
    case PEX_ERRO: h = 346; break;
    case PEX_LISTA:
    case PEX_AVATAR: break;
  }
  if (fluxo00) {
    w = PEX_F00_W;
    y = -1;
    if (e == PEX_LISTA) h = alturaListaTV(perfis_n() + podeAdicionar());
    if (e == PEX_CONFIRMA) h = PEX_F00_CONF_H;
    if (e == PEX_ACAO) h = alturaListaTV(nAcoes());
    if (e == PEX_COR || e == PEX_NOVO)
      h = PEX_F00_TOPO + PEX_F00_COR + PEX_F00_COR_FOCO + NV_SP_ITEMS + (e == PEX_NOVO ? PEX_F00_COR_SUB : 0) +
          NV_SP_BLOCKS + NV_TXT_BODY_SIZE + NV_SP_FLOW00_PANEL;
    if (e == PEX_ERRO) h = PEX_F00_ERRO_H;
  }
  if (y < 0) y = (NV_TELA_H - h) * 0.5f;
  return (GfxRect){ (NV_TELA_W - w) * 0.5f, y, w, h };
}

static void desenharNivel(Uint32 agora, float a) {
  if (est == PEX_LISTA) {
    if (fluxo00 && a > 0.003f) desenharGrade(a, !desenhaAntigo, NULL);
    return;
  }
  GfxRect painel = painelDe(est);
  if (!fluxo00) perfis_ui_painel(painel, a);
  switch (est) {
    case PEX_ACAO: desenharAcoes(painel, a); break;
    case PEX_COR: desenharCores(painel, a); break;
    case PEX_CONFIRMA: if (fluxo00) desenharConfirmaTV(painel, a); else desenharConfirma(painel, a); break;
    case PEX_NOVO: desenharNovo(painel, a); break;
    case PEX_SALVANDO:
    case PEX_ERRO: desenharEspera(painel, agora, a); break;
    case PEX_LISTA:
    case PEX_AVATAR: break;
  }
}

static void desenharRelogio(void) {
  if (!fluxo00 && est != PEX_LISTA && layout_tv_ativo() && ajustes_relogio_ligado())
    juntosui_desenhar_relogio(1872.0f - REL_PAD, REL_YC - 20.0f, anim);
}

// Sem teclado físico (iOS esconde o Voltar nativo no seletor) cada camada do
// editor precisa de uma saída por toque: a mesma `voltar` do Back do controle.
// Só no layout mobile com toque (perfis_ui_voltar_toque_ativo): na TV, inclusive
// Android TV, nada é desenhado nem registrado.
static void voltarToque(int a, int b) {
  (void)a; (void)b;
  if (aberto && !tecladoPara && est != PEX_SALVANDO) voltar();
}

static void desenharVoltarToque(float a) {
  if (!perfis_ui_voltar_toque_ativo() || gfx_transformado()) return;
  const char *rotulo = i18n("Voltar");
  GfxRect r = { NV_SP_TV_SAFE + nv_inset_e, NV_SP_TV_SAFE + nv_inset_t,
                modal21_botao_largura(rotulo, "aj_arrow-left"), MODAL21_BOTAO_H };
  perfis_ui_cor(r, r.h * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  modal21_botao(r, rotulo, "aj_arrow-left", 0, MODAL21_BTN_NORMAL, a);
  ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, voltarToque, 0, 0);
}

void perfisedit_desenhar_grade(const PerfisGrade *grade) {
  desenharGrade(1, perfisedit_na_grade(), grade);
}

void perfisedit_desenhar(Uint32 agora) {
  if (!aberto || anim < 0.004f) return;
  if (est == PEX_AVATAR) {
    if (PEX_TEM(avatar_studio_desenhar)) avatar_studio_desenhar(agora);
    return;
  }
  int tecAberto = teclado_aberto();
  if (tecCompacto()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
    desenharTeclado(anim);
    desenharRelogio();
    return;
  }
  if (tecAberto && teclado_fluxo00_ativo()) {
    teclado_perfis_veu(fluxo00 ? anim : 0, !semDesfoque);
    teclado_desenhar(agora);
    return;
  }
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
  if (!fluxo00) desenharGrade(anim, est == PEX_LISTA && !tecAberto, NULL);
  if (fluxo00) {
    perfis_ui_veu_fluxo00(anim, !semDesfoque);
  } else if (veuP > 0.004f) {
    unsigned vtok = ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    perfis_ui_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, vtok, anim * veuP);
  }
  int red = ajustes_animacoes_reduzidas();
  float old = red ? 1 - nivelP : fmaxf(0, 1 - 2.5f * nivelP);
  float op = red ? nivelP : anim_clamp((nivelP - 0.25f) / 0.75f, 0, 1);
  int temAntigo = old > 0.001f && nivelAnterior.est != est;
  float dx = red ? 0 : nivelSentido * NV_MOTION_SIDE_DX * (1 - nivelP);
  // Fluxo 00: o painel é UM só e muda de tamanho de uma camada para a outra. Antes o
  // velho apagava até quase nada e o novo acendia depois, com um buraco no meio.
  // Ao abrir, a folha inteira cresce de 0,96; os alvos do ponteiro voltam quando assenta.
  const GfxTransforma trFolha = gfx_transforma_ler();
  if (fluxo00 && !red && fabsf(folhaP - 1) > 0.02f)   // abaixo disso e menos de meio ponto; o ponteiro ja volta
    gfx_transformar_sobre(NV_TELA_W * 0.5f, NV_TELA_H * 0.5f, mistura(NV_MOTION_SHEET_SCALE, 1, folhaP), 0, 0);
  if (fluxo00) {
    GfxRect de = painelDe(nivelAnterior.est), para = painelDe(est);
    float q = red || nivelAnterior.est == PEX_AVATAR ? 1 : nivelP;
    perfis_ui_modal_fluxo00((GfxRect){ mistura(de.x, para.x, q), mistura(de.y, para.y, q),
                                       mistura(de.w, para.w, q), mistura(de.h, para.h, q) }, anim);
  }
  if (temAntigo) {
    PEXEstado e = est;
    int f = foco, d = alvo, c = corNova;
    est = nivelAnterior.est; foco = nivelAnterior.foco;
    alvo = nivelAnterior.alvo; corNova = nivelAnterior.cor;
    desenhaAntigo = 1;
    desenharNivel(agora, anim * old);
    desenhaAntigo = 0;
    est = e; foco = f; alvo = d; corNova = c;
  }
  if (fabsf(dx) > 0.05f) gfx_transformar_sobre(0, 0, 1, dx, 0);
  desenharNivel(agora, anim * op);
  gfx_transforma_por(trFolha);
  if (!tecAberto && est != PEX_SALVANDO) desenharVoltarToque(anim);
  desenharRelogio();
  if (tecAberto) teclado_desenhar(agora);
}

// O painel que acabou de fechar, sem alvos nem foco, enquanto o véu se desfaz.
void perfisedit_desenhar_saida(Uint32 agora, float a) {
  if (aberto || saidaSemPainel || !fluxo00 || a < 0.004f || est == PEX_AVATAR) return;
  const GfxTransforma tr = gfx_transforma_ler();
  if (!ajustes_animacoes_reduzidas())
    gfx_transformar_sobre(NV_TELA_W * 0.5f, NV_TELA_H * 0.5f, mistura(NV_MOTION_SHEET_SCALE, 1, a), 0, 0);
  perfis_ui_modal_fluxo00(painelDe(est), a);
  desenhaAntigo = 1;
  desenharNivel(agora, a);
  desenhaAntigo = 0;
  gfx_transforma_por(tr);
}

#ifdef AJUSTES_TESTE
int perfisedit_teste_tecla(void);
int perfisedit_teste_tecla(void) { return tecCompacto() ? tecFoco : -1; }
void perfisedit_teste_motion(float *a, float *np, int *dir) {
  if (a) *a = anim;
  if (np) *np = nivelP;
  if (dir) *dir = nivelSentido;
}
#endif
