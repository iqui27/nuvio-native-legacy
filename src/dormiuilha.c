// PEGOU NO SONO NA ILHA: a pergunta e a retomada (dormiu.h, parte de tela).
//
// QUANDO: a pagina do titulo assentada num titulo com suspeita aberta no
// Diario. Uma vez por titulo por sessao do app (ignorar = pergunta de novo na
// proxima abertura do app, nunca em loop).
// O QUE: "Voce pegou no sono em <Titulo>?" com o ponto ("Voltar para ~1:12"),
// ja aberta no meio da tela na TV (F11-30).
// [Voltar] poe a retomada no ponto (progresso local + conta, o mesmo caminho
// do player) e confirma o sono. [Nao dormi] apaga a suspeita e ensina o limiar.
#include "dormiu.h"
#include "catalogo.h"
#include "detail.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "modal21.h"
#include "progresso.h"
#include "perfis.h"
#include <stdio.h>
#include <string.h>

#define PERGUNTADOS_MAX 32

static char perguntados[PERGUNTADOS_MAX][DIARIO_ID_MAX];
static int nPerg, idxVisto = -1, perfilVisto = -1;
static unsigned donoVisto;
static struct { int ativo, abrir; DiarioEntrada e; } aberta;

static void conferirIdentidade(void) {
  unsigned dono = diario_dono_geracao();
  int perfil = perfis_ativo();
  if (dono == donoVisto && perfil == perfilVisto) return;
  if (aberta.ativo) {
    char chave[48];
    snprintf(chave, sizeof chave, "dormiu:%s", aberta.e.id);
    ilha_modal_fechar(1);
    ilha_retirar(chave);
  }
  memset(&aberta, 0, sizeof aberta);
  nPerg = 0; idxVisto = -1;
  donoVisto = dono; perfilVisto = perfil;
}

static int jaPerguntou(const char *id) {
  int i;
  for (i = 0; i < nPerg; i++) if (!strcmp(perguntados[i], id)) return 1;
  return 0;
}

static void anotar(const char *id) {
  if (nPerg == PERGUNTADOS_MAX) { memmove(perguntados, perguntados + 1, sizeof perguntados[0] * (PERGUNTADOS_MAX - 1)); nPerg--; }
  snprintf(perguntados[nPerg++], sizeof perguntados[0], "%s", id);
}

void dormiu_perguntar(const char *titulo, const char *poster, const char *arte, const DiarioEntrada *e) {
  static IlhaModal m;     // a ilha copia; estatico so para nao pesar a pilha
  IlhaAvisoEx a;
  char chave[48], forte[200], texto[320], rot[16], ep[24];
  conferirIdentidade();
  if (!dormiu_ativo()) return;
  memset(&m, 0, sizeof m);
  memset(&a, 0, sizeof a);
  dormiu_rotulo(e->dormiuSeg, rot, sizeof rot);
  ep[0] = 0;
  if (e->temporada || e->episodio) {
    char te[20];
    snprintf(te, sizeof te, i18n("T%dE%d"), e->temporada, e->episodio);
    snprintf(ep, sizeof ep, "%s · ", te);
  }
  snprintf(chave, sizeof chave, "dormiu:%s", e->id);
  snprintf(texto, sizeof texto, i18n("Você pegou no sono em %s?"), ilha_forte(forte, sizeof forte, titulo));
  snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Pegou no sono"));
  // F11-30 (P11): alinhado ao mestre Pergunta W1WJJ (840 px, Solido NV_C_GLASS_SOLID, TpX3G 60 px).
  snprintf(m.titulo, sizeof m.titulo, i18n("Você pegou no sono em %s?"), titulo);
  snprintf(m.linha, sizeof m.linha, "%s", ep);
  if (m.linha[0]) m.linha[strlen(m.linha) - 4] = 0;   // tira o " · " do fim (4 bytes)
  snprintf(m.texto, sizeof m.texto, "%s%s %s. %s", ep,
           i18n("Você parou de mexer no controle por volta de"), rot,
           i18n("Voltar põe a retomada ali. Só você vê isto."));
  snprintf(m.arte, sizeof m.arte, "%s", arte && arte[0] ? arte : (poster ? poster : ""));
  m.cabecalho = 1;
  m.tipo = ILHA_ACENTO;
  m.nBotoes = 2;
  m.botaoEstilo[0] = MODAL21_BTN_FOCO_BRANCO;
  snprintf(m.botao[0], sizeof m.botao[0], "%s ~%s", i18n("Voltar para"), rot);
  snprintf(m.botaoIcone[0], sizeof m.botaoIcone[0], "aj_rotate-ccw");
  snprintf(m.botao[1], sizeof m.botao[1], "%s", i18n("Não dormi"));
  if (layout_tv_ativo()) {   // a cena com o ponto, a hora em que parou e dois botoes
    char te[16] = "";
    m.cabecalho = 0; m.midia = ILHA_MIDIA_CENA; m.texto[0] = 0;
    if (e->temporada || e->episodio) snprintf(te, sizeof te, i18n("T%dE%d"), e->temporada, e->episodio);
    snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Você pegou no sono?"));
    snprintf(m.cabIcone, sizeof m.cabIcone, "aj_moon");
    snprintf(m.titulo, sizeof m.titulo, "%s%s%s", titulo, te[0] ? " \xc2\xb7 " : "", te);
    snprintf(m.linha, sizeof m.linha, "%s %s.", i18n("Você parou de mexer no controle por volta de"), rot);
    snprintf(m.estado, sizeof m.estado, "%s", i18n("Voltar põe a retomada ali. Só você vê isto."));
    snprintf(m.botaoIcone[1], sizeof m.botaoIcone[1], "aj_x");
    m.progresso = e->durSeg > 1 ? (float)e->dormiuSeg / (float)e->durSeg : 0.0f;
  }
  a.chave = chave; a.tipo = ILHA_ACENTO; a.icone = "aj_moon";
  a.texto = texto; a.ms = 12000u; a.modal = &m; a.capa = poster;
  ilha_avisar_ex(&a);
  aberta.ativo = 1; aberta.e = *e;
  aberta.abrir = layout_tv_ativo();
}

// F11-30 (M11a): na TV a pergunta ja nasce aberta da ilha, sem pedir um OK na
// pilula. So na pagina do titulo assentada e quando o aviso e o da vez; se a
// pessoa saiu dali antes, ele fica na pilula como qualquer outro.
static void abrirPergunta(void) {
  char chave[48];
  if (!aberta.ativo || !aberta.abrir) return;
  snprintf(chave, sizeof chave, "dormiu:%s", aberta.e.id);
  if (!detail_aberto() || !detail_assentado() || !ilha_tem(chave)) { aberta.abrir = 0; return; }
  if (strcmp(ilha_aviso_vez(), chave) || !ilha_mostrou(chave)) return;
  aberta.abrir = 0;
  ilha_aviso_abrir();
}

void dormiu_passo(void) {
  const CatItem *ci;
  DiarioEntrada e;
  char id[DIARIO_ID_MAX];
  int idx;
  conferirIdentidade();
  if (!dormiu_ativo()) {
    if (aberta.ativo) {
      char chave[48];
      snprintf(chave, sizeof chave, "dormiu:%s", aberta.e.id);
      ilha_modal_fechar(1);
      ilha_retirar(chave);
      memset(&aberta, 0, sizeof aberta);
    }
    idxVisto = -1;
    return;
  }
  abrirPergunta();
  if (!detail_aberto() || !detail_assentado()) { idxVisto = -1; return; }
  idx = detail_indice();
  if (idx == idxVisto) return;            // um teste por titulo aberto
  idxVisto = idx;
  ci = cat_item(idx);
  if (!ci || !ci->imdb[0]) return;
  diario_separar_id(ci->imdb, id, sizeof id, NULL, NULL);
  if (jaPerguntou(id) || !dormiu_suspeita(id, &e) || e.dormiuSeg <= 0) return;
  anotar(id);
  dormiu_perguntar(ci->titulo, ci->poster, ci->backdrop, &e);
}

void dormiu_acao(const char *chave, int botao) {
  char rot[16], txt[160];
  DiarioEntrada e;
  conferirIdentidade();
  if (!aberta.ativo || strncmp(chave, "dormiu:", 7) || strcmp(chave + 7, aberta.e.id)) return;
  e = aberta.e;
  aberta.ativo = 0;
  if (botao == 1) {
    int idx = detail_aberto() ? detail_indice() : -1;
    const CatItem *ci = idx >= 0 ? cat_item(idx) : NULL;
    char base[DIARIO_ID_MAX];
    double dur = e.durSeg > 1 ? e.durSeg : 0;
    if (ci) diario_separar_id(ci->imdb, base, sizeof base, NULL, NULL);
    if (dur > 1) {
      if (ci && !strcmp(base, e.id)) cat_salvar_progresso_ep(idx, e.dormiuSeg, dur, e.temporada, e.episodio, 1);
      else prog_gravar_local(e.id, e.temporada, e.episodio, e.dormiuSeg, dur, 1);
    }
    dormiu_confirmar(&e);
    dormiu_rotulo(e.dormiuSeg, rot, sizeof rot);
    snprintf(txt, sizeof txt, i18n("Retomada em ~%s"), rot);
    ilha_avisar("dormiu-ok", ILHA_OK, "aj_rotate-ccw-clock", txt, 4000u, 0);
  } else if (botao == 2) {
    dormiu_negar(&e);
    ilha_avisar("dormiu-ok", ILHA_INFO, "aj_moon", i18n("Certo, sem marca de sono."), 3000u, 0);
  }
}
