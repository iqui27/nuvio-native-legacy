// NUVIO SENSE — snapshot unificado de saude por add-on e provedor debrid.
// Sem logs e sem armazenamento especifico de compilador.
#include "sensesaude.h"
#include "addons.h"
#include "addonstats.h"
#include "debrid.h"
#include "farolacao_addon.h"

#include <stdio.h>
#include <string.h>

_Static_assert(SENSE_SAUDE_CHAVE_N == ADDONSTATS_CHAVE_N, "tamanho de chave de saude divergente");

extern __attribute__((weak)) unsigned addons_versao(void);
extern __attribute__((weak)) int addons_perfil_da_lista(void);
extern __attribute__((weak)) int perfis_ativo_addons(void);
extern __attribute__((weak)) int addons_saude_copiar(AddonSaudeRef *out, int max, unsigned versao, int perfil);
extern __attribute__((weak)) int addonstats_resumo(const char *chave, unsigned limiteMs, AddonStatsResumo *out);
extern __attribute__((weak)) int farolacao_addon_isolado(const char *chave, int *restamS);
extern __attribute__((weak)) int farolacao_addon_desfazer(const char *chave);
extern __attribute__((weak)) int debrid_saude_copiar(int servico, DebridSaude *out);
extern __attribute__((weak)) int debrid_saude_lento(const DebridSaude *s, unsigned limiteMs);
extern __attribute__((weak)) const char *debrid_servico_nome(int q);
extern __attribute__((weak)) const char *debrid_servico_id(int q);
extern __attribute__((weak)) int ajustes_fonte_prazo_ms(void);
extern __attribute__((weak)) int rede_saude_offline(void);
extern __attribute__((weak)) unsigned rede_saude_seq(void);

static unsigned hashMix(unsigned h, unsigned v) {
  h ^= v;
  h *= 16777619u;
  return h;
}

static unsigned hashStr(unsigned h, const char *s) {
  if (!s) return h;
  for (; *s; s++) h = hashMix(h, (unsigned)(unsigned char)*s);
  return h;
}

static const char *debridNomePadrao(int q) {
  if (q == DEBRID_RD) return "Real-Debrid";
  if (q == DEBRID_TB) return "TorBox";
  if (q == DEBRID_PM) return "Premiumize";
  if (q == DEBRID_AD) return "AllDebrid";
  return "";
}

static const char *debridIdPadrao(int q) {
  if (q == DEBRID_RD) return "realdebrid";
  if (q == DEBRID_TB) return "torbox";
  if (q == DEBRID_PM) return "premiumize";
  if (q == DEBRID_AD) return "alldebrid";
  return "";
}

unsigned sensesaude_prazo_ref_ms(void) {
  int p = ajustes_fonte_prazo_ms ? ajustes_fonte_prazo_ms() : 0;
  return p > 0 ? (unsigned)p : 5000u;
}

#ifdef NV_SHOT_HOOKS
static const SenseSaudeLinha *shotSaude; static int shotSaudeN = -1;
void sensesaude_shot_linhas(const SenseSaudeLinha *l, int n) { shotSaude = l; shotSaudeN = n; }
#endif

int sensesaude_listar(SenseSaudeLinha *out, int max, unsigned *revisao) {
#ifdef NV_SHOT_HOOKS
  if (shotSaudeN >= 0) {
    int n = shotSaudeN < max ? shotSaudeN : max;
    for (int i = 0; out && i < n; i++) out[i] = shotSaude[i];
    if (revisao) *revisao = 0x5a5au + (unsigned)n;
    return n;
  }
#endif
  AddonSaudeRef refs[ADDONS_MAX];
  int nRefs = 0, total = 0;
  unsigned limiteMs = sensesaude_prazo_ref_ms();
  int offline = rede_saude_offline ? (rede_saude_offline() != 0) : 0;
  unsigned netSeq = rede_saude_seq ? rede_saude_seq() : 0u;
  unsigned ver = addons_versao ? addons_versao() : 0u;
  int pLista = addons_perfil_da_lista ? addons_perfil_da_lista() : 0;
  unsigned rev = 2166136261u;

  if (addons_saude_copiar) {
    for (int tent = 0; tent < 2; tent++) {
      int pAtivo = perfis_ativo_addons ? perfis_ativo_addons() : pLista;
      if (pLista < 0 || (pLista > 0 && perfis_ativo_addons && pLista != pAtivo)) {
        nRefs = 0;
        break;
      }
      int r = addons_saude_copiar(refs, ADDONS_MAX, ver, pLista);
      if (r >= 0) {
        nRefs = r;
        break;
      }
      ver = addons_versao ? addons_versao() : ver;
      pLista = addons_perfil_da_lista ? addons_perfil_da_lista() : 0;
      nRefs = 0;
    }
  }

  rev = hashMix(rev, limiteMs);
  rev = hashMix(rev, (unsigned)offline);
  rev = hashMix(rev, netSeq);
  rev = hashMix(rev, ver);
  rev = hashMix(rev, (unsigned)pLista);

  for (int i = 0; i < nRefs; i++) {
    SenseSaudeLinha ln;
    AddonStatsResumo st;
    int restam = 0;
    int quar = 0;

    memset(&ln, 0, sizeof ln);
    memset(&st, 0, sizeof st);
    ln.origem = SENSE_SAUDE_ADDON;
    ln.servicoDebrid = -1;
    snprintf(ln.chave, sizeof ln.chave, "%s", refs[i].chave);
    snprintf(ln.nome, sizeof ln.nome, "%s", refs[i].nome[0] ? refs[i].nome : refs[i].chave);

    if (addonstats_resumo && refs[i].chave[0])
      addonstats_resumo(refs[i].chave, limiteMs, &st);
    if (farolacao_addon_isolado && refs[i].chave[0])
      quar = farolacao_addon_isolado(refs[i].chave, &restam) != 0;

    ln.medianaMs = st.medianaMs;
    ln.amostras = st.amostras;
    ln.respostas = st.respostas;
    ln.quarentena = quar;
    ln.restamS = (quar && restam > 0) ? (unsigned)restam : 0u;

    if (!refs[i].ativo) {
      ln.estado = SENSE_SAUDE_DESLIGADO;
    } else if (offline) {
      ln.estado = SENSE_SAUDE_OFFLINE;   /* D8-19: a medida velha nao fala do servico agora */
    } else if (st.amostras == 0) {
      ln.estado = SENSE_SAUDE_SEM_MEDIDA;
    } else if (st.mudasSeguidas >= ADDONSTATS_MUDO_IGNORA) {
      ln.estado = SENSE_SAUDE_FORA;
    } else if (st.lento) {
      ln.estado = SENSE_SAUDE_LENTO;
    } else if (st.respostas > 0) {
      ln.estado = SENSE_SAUDE_OK;
    } else {
      ln.estado = SENSE_SAUDE_FORA;
    }

    rev = hashStr(rev, ln.chave);
    rev = hashMix(rev, (unsigned)ln.estado);
    rev = hashMix(rev, ln.medianaMs);
    rev = hashMix(rev, (unsigned)ln.amostras);
    rev = hashMix(rev, (unsigned)ln.quarentena);
    rev = hashMix(rev, ln.quarentena ? ((ln.restamS + 59u) / 60u) : 0u);

    if (out && total < max) out[total] = ln;
    total++;
  }

  for (int q = 0; q < DEBRID_N; q++) {
    SenseSaudeLinha ln;
    DebridSaude ds;
    const char *nm = debrid_servico_nome ? debrid_servico_nome(q) : debridNomePadrao(q);
    const char *id = debrid_servico_id ? debrid_servico_id(q) : debridIdPadrao(q);

    memset(&ln, 0, sizeof ln);
    memset(&ds, 0, sizeof ds);
    if (debrid_saude_copiar) debrid_saude_copiar(q, &ds);
    else ds.servico = q;

    ln.origem = SENSE_SAUDE_DEBRID;
    ln.servicoDebrid = q;
    snprintf(ln.chave, sizeof ln.chave, "%s", (id && id[0]) ? id : debridIdPadrao(q));
    snprintf(ln.nome, sizeof ln.nome, "%s", (nm && nm[0]) ? nm : debridNomePadrao(q));
    ln.medianaMs = ds.medianaMs;
    ln.amostras = ds.amostras;
    ln.respostas = ds.respostas;
    ln.quarentena = 0;
    ln.restamS = 0u;

    if (!ds.configurado) {
      ln.estado = SENSE_SAUDE_NAO_CONFIGURADO;
    } else if (offline) {
      ln.estado = SENSE_SAUDE_OFFLINE;
    } else if (ds.contaRecusada || ds.semPlano || ds.falhasSeguidas >= 2) {
      ln.estado = SENSE_SAUDE_FORA;
    } else if (ds.amostras == 0) {
      ln.estado = SENSE_SAUDE_SEM_MEDIDA;
    } else if (debrid_saude_lento && debrid_saude_lento(&ds, limiteMs)) {
      ln.estado = SENSE_SAUDE_LENTO;
    } else if (ds.respostas > 0) {
      ln.estado = SENSE_SAUDE_OK;
    } else {
      ln.estado = SENSE_SAUDE_FORA;
    }

    rev = hashStr(rev, ln.chave);
    rev = hashMix(rev, (unsigned)ln.estado);
    rev = hashMix(rev, ln.medianaMs);
    rev = hashMix(rev, (unsigned)ln.amostras);

    if (out && total < max) out[total] = ln;
    total++;
  }

  if (revisao) *revisao = rev;
  return total;
}

int sensesaude_retomar_addon(const char *chave) {
  if (!chave || !chave[0] || !farolacao_addon_desfazer) return 0;
  return farolacao_addon_desfazer(chave) != 0;
}
