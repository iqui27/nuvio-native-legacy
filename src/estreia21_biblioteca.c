#include "estreia21_biblioteca.h"
#include "ajustes.h"
#include "comecar.h"
#include "descoberta.h"
#include "idioma.h"
#include "perfilinfantil.h"
#include "sessao.h"
#include "simkl.h"
#include "simklauth.h"
#include "sync.h"
#include "trakt.h"
#include "traktauth.h"
#include <stdio.h>

#if defined(AJUSTES_TESTE) && defined(NV_SHOT_HOOKS)
static int estadoTeste;
void e21_biblioteca_estado_teste(int estado) { estadoTeste = estado; }
#endif

// O fio pode anunciar PRONTO antes da aplicação ou após recorrer ao cache.
// Só a volta já aplicada ao perfil atual pode confirmar a sincronização.
static int conta(void) {
  if (!sessao_logada()) return E21_NEUTRO;
#if defined(AJUSTES_TESTE) && defined(NV_SHOT_HOOKS)
  if (estadoTeste) return estadoTeste;
#endif
  SyncEstado e = sync_estado();
  if (e == SYNC_FALHOU) return E21_ALERTA;
  if (e != SYNC_PRONTO || !sync_perfil_pronto()) return E21_AGUARDA;
  return sync_servidor_fora() || sync_historico_pendente() ? E21_ALERTA : E21_OK;
}

static int expirou(void) {
  return traktauth_estado() == TRA_INVALIDO || trakt_sessao_e_morta();
}

// A descoberta atualiza vistos do Trakt em qualquer fonte. O Simkl só
// participa da retomada quando a fonte selecionada o inclui.
static int falhou(int servico) {
  if (servico == COMECAR_TRAKT) return trakt_ativo() && trakt_continuar_falhou();
  int fonte = ajustes_cw_fonte();
  return (fonte == AJ_CWF_AMBAS || fonte == AJ_CWF_SIMKL ||
          (fonte == AJ_CWF_TRAKT && !trakt_ativo())) && simkl_ativo() && simkl_continuar_falhou();
}

int e21_biblioteca_estado(void) {
  int e = conta();
  if (e != E21_OK || !comecar_servico_permitido()) return e;
  if (expirou()) return E21_ALERTA;
  if (falhou(COMECAR_TRAKT) || falhou(COMECAR_SIMKL)) return desc_montando() ? E21_AGUARDA : E21_ALERTA;
  return E21_OK;
}

E21Linha e21_biblioteca_resumo(int atualizacao, int local, int curto) {
  static char texto[320];
  int e = e21_biblioteca_estado();
  const char *valor;
  if (e == E21_NEUTRO) valor = i18n("Adicionar um catálogo ou conectar um serviço");
  else if (e == E21_AGUARDA) valor = i18n("Sincronizando…");
  else if (local && e == E21_ALERTA) valor = i18n(curto ? "Só nesta TV" : "Progresso salvo só nesta TV");
  else if (e == E21_ALERTA) valor = i18n("Sincronização pendente");
  else {
    int permite = comecar_servico_permitido();
    int t = permite && trakt_ativo(), s = permite && simkl_ativo();
    const char *historico = t && s ? "Trakt · Simkl" : t ? "Trakt" : s ? "Simkl" : NULL;
    if (curto) valor = historico ? historico : i18n(ajustes_hist_conta() ? "Listas e progresso" : "Só nesta TV");
    else {
      const char *fonte = atualizacao ? i18n("Listas e progresso mantidos") : i18n("Conta Nuvio");
      if (!historico && (!atualizacao || !ajustes_hist_conta())) historico = i18n("Nesta TV");
      snprintf(texto, sizeof texto, "%s%s%s", fonte, historico ? "   ·   " : "", historico ? historico : "");
      valor = texto;
    }
  }
  return (E21Linha){i18n(atualizacao ? "Biblioteca e histórico" : "Catálogo e histórico"),
                    valor, "aj_library", e == E21_NEUTRO || (!atualizacao && e == E21_OK) ? E21_NORMAL : e};
}

void e21_biblioteca_linhas(E21Quadro *q) {
  if (!q) return;
  const char *pendente = i18n("Sincronização pendente");
  int e = conta();
  E21Linha *l = q->linhas;
  q->nLinhas = 5;
  l[0] = (E21Linha){i18n("Conta Nuvio"), e == E21_OK ? i18n("Seus perfis e listas nesta TV") :
      e == E21_AGUARDA ? i18n("Sincronizando…") : e == E21_ALERTA ? pendente :
      i18n("Entre para sincronizar sua lista"), "aj_cloud", e == E21_NEUTRO ? E21_NORMAL : e};
  l[1] = (E21Linha){i18n("Conta Stremio"), i18n("Trazer biblioteca e add-ons"), "aj_library", E21_NORMAL};
  l[2] = (E21Linha){"AIOManager", i18n("Trazer uma configuração existente"), "aj_layers", E21_NORMAL};
  l[3] = (E21Linha){"Trakt", i18n("Conectar o histórico"), "aj_history", E21_NORMAL};
  l[4] = (E21Linha){"Simkl", i18n("Conectar o histórico"), "aj_list-checks", E21_NORMAL};
  if (e == E21_NEUTRO) return;
  if (!comecar_servico_permitido()) {
    const char *motivo = i18n(perfil_infantil_ativo() ? "Disponível apenas em perfis adultos" : "Bloqueado");
    for (int i = 1; i < 5; i++) { l[i].valor = motivo; l[i].estado = E21_NEUTRO; }
    return;
  }
  // Importações pontuais não constituem vínculos permanentes.
  for (int i = 1; i <= 2; i++) {
    const char *resultado = comecar_importado(i);
    if (resultado) l[i].valor = resultado;
  }
  TraEstado tra = traktauth_estado();
  SmkEstado smk = simklauth_estado();
  for (int i = 3; i <= 4; i++) {
    int t = i == COMECAR_TRAKT;
    if (t ? tra == TRA_PEDINDO || tra == TRA_AGUARDANDO : smk == SMK_PEDINDO || smk == SMK_AGUARDANDO) {
      l[i].valor = i18n("Aguardando a autorização…");
      l[i].estado = E21_AGUARDA;
    } else if (t && expirou()) {
      l[i].valor = i18n("A sessão do Trakt expirou");
      l[i].estado = E21_ALERTA;
    } else if (t ? trakt_ativo() : simkl_ativo()) {
      int erro = falhou(i);
      l[i].estado = erro ? (desc_montando() ? E21_AGUARDA : E21_ALERTA) : E21_OK;
      l[i].valor = !erro ? i18n("Histórico conectado") :
                   l[i].estado == E21_AGUARDA ? i18n("Sincronizando…") : pendente;
    } else if (t ? tra == TRA_ERRO : smk == SMK_ERRO) {
      l[i].valor = i18n("Não foi possível conectar");
      l[i].estado = E21_ALERTA;
    }
  }
}

int e21_biblioteca_abrir(int linha) {
  return comecar_abrir_servico(linha);
}

void e21_biblioteca_tentar(void) {
  int e = conta();
  if (e == E21_ALERTA) { sync_iniciar(); return; }
  if (e != E21_OK) return;
  if (!comecar_servico_permitido()) return;
  if (expirou()) e21_biblioteca_abrir(COMECAR_TRAKT);
  else if ((falhou(COMECAR_TRAKT) || falhou(COMECAR_SIMKL)) && !desc_montando()) desc_refazer_continuar();
}
