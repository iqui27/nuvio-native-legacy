// Vocabulario unico da medicao do Play: motivo de nova tentativa, fim da sessao
// e etapa do cartao. Listas fechadas: nunca texto livre no registro.
#ifndef NV_PLAYMOTIVO_H
#define NV_PLAYMOTIVO_H
#include <stdio.h>

// 1 a 4 sao o "motivo" do failover em app.c.
typedef enum { PM_NENHUM, PM_FALHA, PM_PRAZO, PM_TRAVOU, PM_LENTA, PM_PESSOA,
               PM_REPARO, PM_REPETE, PM_RECARGA, PM_INTERNET,
               // Qualidade adaptavel (qualadapt.h): o mesmo arquivo em outro endereco.
               PM_ADAPT_FALHA, PM_ADAPT_PREVENTIVA, PM_ADAPT_VOLTA } PlayMotivo;
typedef enum { PS_NENHUMA, PS_VOLTAR, PS_FIM, PS_PROXIMO, PS_EXTERNO,
               PS_DESISTIU, PS_SUSPENSA, PS_APP } PlaySaida;
typedef enum { PE_OFFLINE, PE_FILTRO, PE_PLANO, PE_CACHE, PE_P2P, PE_LIMITE,
               PE_RECUSA, PE_VAZIO, PE_SEM_RESPOSTA, PE_REGRAS, PE_TIMEOUT,
               PE_BUFFER, PE_PLAYER, PE_DESCONHECIDA } PlayEtapa;

static inline const char *playmotivo_evento(PlayMotivo m) {
  static const char *const N[] = { "sem_motivo", "troca_falha", "troca_prazo",
    "troca_travou", "troca_lenta", "troca_pessoa", "troca_reparo", "repete",
    "recarga", "troca_internet", "adaptavel_apos_falha", "adaptavel_preventiva",
    "adaptavel_volta" };
  return N[(unsigned)m < sizeof N / sizeof *N ? m : PM_NENHUM];
}
static inline const char *playsaida_evento(int s) {
  static const char *const N[] = { "saida_outra", "saida_voltar", "saida_fim",
    "saida_proximo", "saida_externo", "saida_desistiu", "saida_suspensa", "saida_app" };
  return N[(unsigned)s < sizeof N / sizeof *N ? s : PS_NENHUMA];
}
static inline void playetapa_log(PlayEtapa e, int total, int motivo) {
  static const char *const N[] = { "offline", "filtro", "plano", "cache", "p2p",
    "limite", "recusa", "vazio", "sem_resposta", "regras", "timeout", "buffer",
    "player", "desconhecida" };
  printf("[fonte] cartao etapa=%s total=%d motivo=%d\n",
         N[(unsigned)e < sizeof N / sizeof *N ? e : PE_DESCONHECIDA], total, motivo);
  fflush(stdout);
}
#endif
