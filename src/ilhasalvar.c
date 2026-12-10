// Salvar na ilha — ver ilhasalvar.h.
#include "ilhasalvar.h"
#include "sessao.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "ajustes.h"
#include "atividade.h"
#include "dados.h"
#include "descoberta.h"
#include "idioma.h"
#include "salvos.h"
#include "simkl.h"
#include "trakt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARQ_PERGUNTADO "salvar-perguntado.txt"
#define ARQ_PENDENTE   "salvar-pendente.txt"
#define ARQ_ANTIGO     "salvos-intro.txt"   // o explicador de salvosintro.c
#define CHAVE_ONDE     "salvar:onde"
#define PENDENTE_MAX   16

extern int trakt_watchlist_tipo(const char *imdb, const char *tipo, int adicionar);
extern int trakt_operacao_estado(int tipo);

typedef struct {
  int perfil;
  char id[24];
  char tipo[8];
} PendenteItem;

typedef struct {
  char id[24];
  char tipo[8];
  int destino;
} RemotoItem;

static int perguntaAberta;
static Uint32 perguntaDesde;
static int opcao[3];            // AJ_SALVOS_* de cada botao, na ordem em que saem
static int nOpcao;
static CatItem pendente;
static int pendenteEntrar;
static RemotoItem filaRemota[PENDENTE_MAX];
static int nFilaRemota;
static int remotaTentativas;
static int remotaEspera;
static Uint32 remotaDesdeMs;

int ilhasalvar_pergunta_aberta(void) { return perguntaAberta; }

static void limparEstadoPergunta(void) {
  perguntaAberta = pendenteEntrar = nOpcao = 0;
  perguntaDesde = 0;
  nFilaRemota = remotaTentativas = remotaEspera = 0;
  remotaDesdeMs = 0;
  memset(opcao, 0, sizeof opcao); memset(&pendente, 0, sizeof pendente);
  memset(filaRemota, 0, sizeof filaRemota);
}

static const char *tipoDeItem(const CatItem *ci) {
  if (!ci) return "movie";
  return (!strcmp(ci->tipo, "series") || strchr(ci->imdb, ':')) ? "series" : "movie";
}

static int pendenteLer(PendenteItem *out, int cap) {
  char *b = dados_ler(ARQ_PENDENTE);
  int n = 0;
  if (!b) return 0;
  for (char *lin = b, *prox; lin && *lin; lin = prox) {
    char *fim = strchr(lin, '\n');
    prox = fim ? fim + 1 : NULL;
    if (fim) *fim = 0;
    size_t k = strlen(lin);
    if (k > 0 && lin[k - 1] == '\r') lin[k - 1] = 0;
    if (!lin[0]) continue;
    char *t1 = strchr(lin, '\t');
    if (!t1) continue; // ignora marcador legado "1"
    *t1++ = 0;
    char *endp = NULL;
    long p = strtol(lin, &endp, 10);
    if (!lin[0] || !endp || *endp != 0 || p < 1 || p > 1024) continue;
    char *t2 = strchr(t1, '\t');
    const char *rawTipo = "movie";
    if (t2) {
      *t2++ = 0;
      if (!strcmp(t2, "series")) rawTipo = "series";
    }
    char idLimpo[24];
    salvos_id_titulo(t1, idLimpo, sizeof idLimpo);
    if (!idLimpo[0]) continue;
    int dup = -1;
    for (int i = 0; i < n; i++) {
      if (out[i].perfil == (int)p && salvos_mesmo_titulo(out[i].id, idLimpo)) {
        dup = i;
        break;
      }
    }
    if (dup >= 0) {
      snprintf(out[dup].tipo, sizeof out[dup].tipo, "%s", rawTipo);
      continue;
    }
    if (n >= cap) continue;
    memset(&out[n], 0, sizeof out[n]);
    out[n].perfil = (int)p;
    snprintf(out[n].id, sizeof out[n].id, "%s", idLimpo);
    snprintf(out[n].tipo, sizeof out[n].tipo, "%s", rawTipo);
    n++;
  }
  free(b);
  return n;
}

static void pendenteGravar(const PendenteItem *itens, int n) {
  if (n <= 0) {
    dados_apagar(ARQ_PENDENTE);
    return;
  }
  char buf[PENDENTE_MAX * 64 + 16];
  size_t us = 0;
  for (int i = 0; i < n && us + 48 < sizeof buf; i++) {
    int k = snprintf(buf + us, sizeof buf - us, "%d\t%s\t%s\n",
                     itens[i].perfil, itens[i].id, itens[i].tipo);
    if (k > 0 && (size_t)k < sizeof buf - us) us += (size_t)k;
  }
  buf[us] = 0;
  dados_gravar(ARQ_PENDENTE, buf);
}

static void pendenteRegistrar(const CatItem *ci) {
  PendenteItem itens[PENDENTE_MAX];
  int n, perfil = salvos_perfil_atual() >= 1 ? salvos_perfil_atual() : 1;
  char id[24];
  const char *tipo;
  if (!ci || !ci->imdb[0] || !dados_dir()[0]) return;
  salvos_id_titulo(ci->imdb, id, sizeof id);
  if (!id[0]) return;
  tipo = tipoDeItem(ci);
  n = pendenteLer(itens, PENDENTE_MAX);
  for (int i = 0; i < n; i++) {
    if (itens[i].perfil == perfil && salvos_mesmo_titulo(itens[i].id, id)) {
      snprintf(itens[i].tipo, sizeof itens[i].tipo, "%s", tipo);
      pendenteGravar(itens, n);
      return;
    }
  }
  if (n >= PENDENTE_MAX) {
    memmove(&itens[0], &itens[1], sizeof itens[0] * (size_t)(PENDENTE_MAX - 1));
    n = PENDENTE_MAX - 1;
  }
  memset(&itens[n], 0, sizeof itens[n]);
  itens[n].perfil = perfil;
  snprintf(itens[n].id, sizeof itens[n].id, "%s", id);
  snprintf(itens[n].tipo, sizeof itens[n].tipo, "%s", tipo);
  n++;
  pendenteGravar(itens, n);
}

static void pendenteRemover(const CatItem *ci) {
  PendenteItem itens[PENDENTE_MAX];
  int n, novoN = 0, perfil = salvos_perfil_atual() >= 1 ? salvos_perfil_atual() : 1;
  if (!ci || !ci->imdb[0] || !dados_dir()[0]) return;
  n = pendenteLer(itens, PENDENTE_MAX);
  for (int i = 0; i < n; i++) {
    if (itens[i].perfil == perfil && salvos_mesmo_titulo(itens[i].id, ci->imdb)) continue;
    itens[novoN++] = itens[i];
  }
  if (novoN != n) pendenteGravar(itens, novoN);
}

static void removerCabecaRemota(void) {
  if (nFilaRemota <= 0) return;
  if (nFilaRemota > 1)
    memmove(&filaRemota[0], &filaRemota[1], sizeof filaRemota[0] * (size_t)(nFilaRemota - 1));
  nFilaRemota--;
  remotaTentativas = 0;
}

static void enfileirarRemoto(const char *id, const char *tipo, int destino) {
  char idLimpo[24];
  const char *tp = tipo && !strcmp(tipo, "series") ? "series" : "movie";
  if (!id || !id[0]) return;
  salvos_id_titulo(id, idLimpo, sizeof idLimpo);
  if (!idLimpo[0]) return;
  for (int i = 0; i < nFilaRemota; i++) {
    if (filaRemota[i].destino == destino && salvos_mesmo_titulo(filaRemota[i].id, idLimpo)) {
      snprintf(filaRemota[i].tipo, sizeof filaRemota[i].tipo, "%s", tp);
      return;
    }
  }
  if (nFilaRemota >= PENDENTE_MAX) {
    removerCabecaRemota();
    remotaEspera = 0;
  }
  memset(&filaRemota[nFilaRemota], 0, sizeof filaRemota[nFilaRemota]);
  snprintf(filaRemota[nFilaRemota].id, sizeof filaRemota[nFilaRemota].id, "%s", idLimpo);
  snprintf(filaRemota[nFilaRemota].tipo, sizeof filaRemota[nFilaRemota].tipo, "%s", tp);
  filaRemota[nFilaRemota].destino = destino;
  nFilaRemota++;
}

static void removerFilaRemota(const char *imdb) {
  int cabecaMudou = 0, novoN = 0;
  if (!imdb || !imdb[0] || nFilaRemota <= 0) return;
  for (int i = 0; i < nFilaRemota; i++) {
    if (salvos_mesmo_titulo(filaRemota[i].id, imdb)) {
      if (i == 0) cabecaMudou = 1;
      continue;
    }
    filaRemota[novoN++] = filaRemota[i];
  }
  nFilaRemota = novoN;
  if (cabecaMudou || nFilaRemota == 0) {
    remotaTentativas = 0;
    remotaEspera = 0;
    remotaDesdeMs = 0;
  }
}

static void marcarCatalogoItem(const char *imdb, int entrar, int destino) {
  if (!imdb || !imdb[0]) return;
  cat_definir_na_lista_imdb(imdb, entrar);
  if (entrar) {
    if (destino == AJ_SALVOS_TRAKT && trakt_ativo()) cat_marcar_fonte_imdb(imdb, CAT_FONTE_TRAKT);
    else if (destino == AJ_SALVOS_SIMKL && simkl_ativo()) cat_marcar_fonte_imdb(imdb, CAT_FONTE_SIMKL);
  }
}

static void drenarFilaRemota(Uint32 agora) {
  if (nFilaRemota <= 0) return;
  if (remotaEspera && (Uint32)(agora - remotaDesdeMs) < 100u) return;
  remotaEspera = 0;
  while (nFilaRemota > 0) {
    const RemotoItem *r = &filaRemota[0];
    int ok = 0;
    if (r->destino == AJ_SALVOS_TRAKT) {
      if (!trakt_ativo()) { removerCabecaRemota(); continue; }
      if (trakt_operacao_estado(1) == 1) break;
      ok = trakt_watchlist_tipo(r->id, r->tipo, 1);
    } else if (r->destino == AJ_SALVOS_SIMKL) {
      if (!simkl_ativo()) { removerCabecaRemota(); continue; }
      if (simkl_lista_estado() == SMK_OP_PENDENTE) break;
      ok = simkl_lista_tipo(r->id, r->tipo, 1);
    } else {
      removerCabecaRemota();
      continue;
    }
    if (ok) {
      removerCabecaRemota();
      continue;
    }
    if (++remotaTentativas >= 100) {
      removerCabecaRemota();
      continue;
    }
    remotaEspera = 1;
    remotaDesdeMs = agora;
    break;
  }
}

void ilhasalvar_abrir_sessao(void) {
  limparEstadoPergunta();
}

static void cancelarPendente(void) {
  limparEstadoPergunta();
  ilha_retirar(CHAVE_ONDE);
}

static int jaFoiPerguntado(void) {
  char *s = dados_ler(ARQ_PERGUNTADO);
  if (s) { free(s); return 1; }
  s = dados_ler(ARQ_PENDENTE);
  if (s) { free(s); return 0; }   // pergunta aberta antes de sair: vence salvos-intro.txt e salvos_n() > 0
  s = dados_ler(ARQ_ANTIGO);
  if (s) { free(s); return 1; }
  return salvos_n() > 0;          // quem ja tem lista usa o "+" faz tempo
}

const char *ilhasalvar_destino(void) {
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT) return i18n("Watchlist do Trakt");
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL) return i18n("Plan to Watch do Simkl");
  return i18n("Lista do Nuvio");
}

typedef struct { CatItem ci; int entrou; } SalvarCtx;

static void gravarLista(const CatItem *ci, int entrar) {
  if (!entrar) removerFilaRemota(ci->imdb);
  salvos_definir(ci, entrar);
  atividade_salvo(ci, entrar);
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT) trakt_watchlist_tipo(ci->imdb, ci->tipo, entrar);
  else if (ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL) simkl_lista_tipo(ci->imdb, ci->tipo, entrar);
  cat_definir_na_lista_imdb(ci->imdb, entrar);
  if (entrar) {
    if (ajustes_salvos_no_trakt() && trakt_ativo()) cat_marcar_fonte_imdb(ci->imdb, CAT_FONTE_TRAKT);
    else if (ajustes_salvos_no_simkl() && simkl_ativo()) cat_marcar_fonte_imdb(ci->imdb, CAT_FONTE_SIMKL);
  }
  desc_remontar_fileiras();
}

// DESFAZER do salvar/remover: o inverso exato, pelo mesmo caminho de gravacao.
static void desfazerSalvar(const void *p) {
  const SalvarCtx *c = p;
  gravarLista(&c->ci, !c->entrou);
}

void ilhasalvar_aviso(const CatItem *ci, int entrou) {
  char txt[200];
  static SalvarCtx c;
  IlhaAcao a;
  if (!ci) return;
  if (entrou) snprintf(txt, sizeof txt, i18n("Salvo em %s"), ilhasalvar_destino());
  else snprintf(txt, sizeof txt, "%s", i18n("Removido da lista"));
  c.ci = *ci; c.entrou = entrou;
  memset(&a, 0, sizeof a);
  a.icone = "aj_bookmark"; a.frase = txt; a.titulo = ci->titulo;
  a.onde = "";   // a frase ja diz onde
  a.thumb = ci->poster; a.arte = ci->backdrop; a.tipo = entrou ? ILHA_ACENTO : ILHA_INFO; a.voar = entrou;
  a.desfazer = desfazerSalvar; a.ctx = &c; a.ctxN = sizeof c;
  ilhaacao_feita(&a);
}

void ilhasalvar_executar(const CatItem *ci, int entrar) {
  if (!ci || !ci->imdb[0]) return;
  gravarLista(ci, entrar);
  ilhasalvar_aviso(ci, entrar);
}

static void concluir(int escolha /* AJ_SALVOS_* ou -1 = manter o padrao */) {
  PendenteItem itens[PENDENTE_MAX];
  int nItens = pendenteLer(itens, PENDENTE_MAX);
  int perfil = salvos_perfil_atual() >= 1 ? salvos_perfil_atual() : 1;
  int destino, pendNaFila = 0;
  char pendId[24] = {0};

  perguntaAberta = 0;
  if (escolha == AJ_SALVOS_LOCAL || escolha == AJ_SALVOS_TRAKT || escolha == AJ_SALVOS_SIMKL)
    ajustes_definir_salvos_destino(escolha);
  destino = ajustes_fonte_biblioteca();
  dados_gravar(ARQ_PERGUNTADO, "1\n");
  dados_apagar(ARQ_PENDENTE);
  printf("[ilhasalvar] pergunta respondida: destino %d\n", escolha);

  if (pendente.imdb[0]) salvos_id_titulo(pendente.imdb, pendId, sizeof pendId);

  for (int i = 0; i < nItens; i++) {
    if (itens[i].perfil != perfil) continue;
    int ehPend = pendId[0] && salvos_mesmo_titulo(itens[i].id, pendId);
    if (ehPend) {
      pendNaFila = 1;
      if (!pendenteEntrar) continue;
    } else if (!salvos_tem(itens[i].id)) {
      continue;
    }
    if (destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL)
      enfileirarRemoto(itens[i].id, itens[i].tipo, destino);
    marcarCatalogoItem(itens[i].id, 1, destino);
  }

  if (pendente.imdb[0]) {
    salvos_definir(&pendente, pendenteEntrar);
    atividade_salvo(&pendente, pendenteEntrar);
    if (pendenteEntrar) {
      if (!pendNaFila && (destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL))
        enfileirarRemoto(pendId, tipoDeItem(&pendente), destino);
      marcarCatalogoItem(pendente.imdb, 1, destino);
    } else {
      marcarCatalogoItem(pendente.imdb, 0, destino);
    }
    desc_remontar_fileiras();
    ilhasalvar_aviso(&pendente, pendenteEntrar);
    memset(&pendente, 0, sizeof pendente);
    pendenteEntrar = 0;
  } else if (nItens > 0) {
    desc_remontar_fileiras();
  }
  drenarFilaRemota(SDL_GetTicks());
}

int ilhasalvar_perguntar(const CatItem *ci, int entrar) {
  static IlhaModal m;
  IlhaAvisoEx e;
  int i;
  if (!ci || !ci->imdb[0]) return 0;
  if (!entrar) {
    pendenteRemover(ci);
    removerFilaRemota(ci->imdb);
    if (perguntaAberta && salvos_mesmo_titulo(ci->imdb, pendente.imdb))
      cancelarPendente();
    return 0;
  }
  if (perguntaAberta) {
    if (dados_dir()[0]) {
      pendenteRegistrar(ci);
      salvos_definir(ci, entrar);
    }
    return 1;
  }
  if (jaFoiPerguntado()) return 0;
  // Sem pasta de dados nao ha como gravar a marca: perguntaria a cada "+".
  if (!dados_dir()[0]) return 0;
  nOpcao = 0;
  opcao[nOpcao++] = AJ_SALVOS_LOCAL;
  if (trakt_ativo()) opcao[nOpcao++] = AJ_SALVOS_TRAKT;
  if (simkl_ativo()) opcao[nOpcao++] = AJ_SALVOS_SIMKL;
  memset(&m, 0, sizeof m);
  snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Primeira vez na lista"));
  snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Onde o + salva?"));
  // Com conta, a Lista do Nuvio tambem vai para o perfil (contapend.c).
  if (sessao_logada())
    snprintf(m.texto, sizeof m.texto, "%s", nOpcao > 1
             ? i18n("A Lista do Nuvio fica nesta TV e no seu perfil da conta. O Trakt e o Simkl guardam também nas contas deles. Dá para mudar em Ajustes.")
             : i18n("O título fica na Lista do Nuvio, nesta TV e no seu perfil da conta."));
  else
  snprintf(m.texto, sizeof m.texto, "%s", nOpcao > 1
           ? i18n("A Lista do Nuvio fica só nesta TV. O Trakt e o Simkl guardam na sua conta, e a lista desta TV também é gravada. Dá para mudar em Ajustes.")
           : i18n("O título fica na Lista do Nuvio, nesta TV. Conecte o Trakt ou o Simkl em Ajustes para guardar também na sua conta."));
  snprintf(m.icone, sizeof m.icone, "aj_bookmark");
  m.tipo = ILHA_ACENTO;
  m.nBotoes = nOpcao > 1 ? nOpcao : 1;
  for (i = 0; i < nOpcao; i++) {
    const char *r = opcao[i] == AJ_SALVOS_LOCAL ? (nOpcao > 1 ? i18n("Lista do Nuvio") : i18n("Salvar na Lista do Nuvio"))
                  : opcao[i] == AJ_SALVOS_TRAKT ? i18n("Trakt") : i18n("Simkl");
    snprintf(m.botao[i], sizeof m.botao[i], "%s", r);
  }
  snprintf(m.rodape, sizeof m.rodape, "%s", i18n("Voltar mantém o padrão."));
  memset(&e, 0, sizeof e);
  e.chave = CHAVE_ONDE; e.tipo = ILHA_ACENTO; e.icone = "aj_bookmark";
  e.texto = i18n("Onde o + salva?"); e.ms = 60000u; e.modal = &m; e.abrir = 1;
  ilha_avisar_ex(&e);
  pendente = *ci;
  pendenteEntrar = entrar;
  perguntaAberta = 1;
  perguntaDesde = SDL_GetTicks();
  // A LISTA LOCAL RECEBE O TITULO JA. Na TV a pergunta espera o OK na pilula
  // (os modais so abrem com OK) e pode ficar ate 60 s sem resposta: sair do
  // app nesse meio perdia o "+". Toda resposta grava a lista local (gravarLista),
  // entao isto nao antecipa escolha nenhuma — o destino remoto e a animacao
  // seguem para a resposta, e a regravacao local dela nao duplica (salvos.c).
  pendenteRegistrar(ci);
  salvos_definir(ci, entrar);
  printf("[ilhasalvar] primeira vez: pergunta na ilha (%d opcoes)\n", nOpcao);
  return 1;
}

void ilhasalvar_acao(const char *chave, int botao) {
  if (!chave || strcmp(chave, CHAVE_ONDE) || !perguntaAberta) return;
  // Com uma opcao so o botao confirma o padrao: nao troca o que esta em Ajustes
  // (o padrao e o Trakt, que sem conta cai na lista local e segue valendo
  // quando ela for ligada).
  concluir(nOpcao > 1 && botao >= 1 && botao <= nOpcao ? opcao[botao - 1] : -1);
}

void ilhasalvar_passo(Uint32 agora) {
  // VOLTAR: o modal recolheu sem entregar botao. Mantem o padrao e salva.
  if (perguntaAberta && agora - perguntaDesde > 600u && !ilha_tem(CHAVE_ONDE) &&
      !ilha_modal_aberto() && !ilha_modal_visivel())
    concluir(-1);
  drenarFilaRemota(agora);
}
