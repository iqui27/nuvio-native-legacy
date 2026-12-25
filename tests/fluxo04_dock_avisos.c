// A central de avisos com os itens das pranchas D1-12 e D5-05 a D5-08, para
// tests/fluxo04_dock_shot.c. Entra no lugar de avisos.o.
#define recomenda_item d_rec_item
#define agenda_registro d_ag_registro
#define agenda_lembrete d_ag_lembrete
#include "../src/avisos.c"

static void semear(int tipo, const char *id, const char *tit, const char *txt, const char *alvo) {
  Aviso *a = &itens[n++];
  memset(a, 0, sizeof *a);
  a->tipo = tipo; a->visto = 1;
  snprintf(a->id, sizeof a->id, "%s", id);
  snprintf(a->titulo, sizeof a->titulo, "%s", tit);
  snprintf(a->texto, sizeof a->texto, "%s", txt);
  snprintf(a->alvo, sizeof a->alvo, "%s", alvo);
}
void avisos_shot_semear(int cena) {
  n = 0;
  if (cena == 0) return;   /* aba vazia */
  if (cena == 1) {
    snprintf(crashQuando, sizeof crashQuando, "14 de dezembro às 10:14");
    semear(AV_CRASH, "crash", "O app fechou inesperadamente",
        "O Nuvio parou em 14 de dezembro às 10:14. Envie o registro da sessão para ajudar a identificar a causa.", "");
  } else {
    if (cena == 3) semear(AV_AGENDA, "ag1", "Andor \xc2\xb7 T2 E5 estreia na sexta-feira", "Agenda \xc2\xb7 Lembrete para sexta às 22:00", "tt9253284");
    else semear(AV_AGENDA, "ag1", "Novo episódio de Andor", "T2 E4 \xc2\xb7 Disponível hoje", "tt9253284");
    semear(AV_REC, "rec1", "Ana quer assistir com você", "Vidas Passadas \xc2\xb7 Hoje às 21:00", "tt13238346");
    semear(AV_CANAL, "can1", "Torrentio voltou a funcionar", "Saiu da quarentena às 21:34", "");
    semear(AV_UPDATE, "upd", "Atualização 2.1 pronta", "Será instalada quando você fechar o app", "2.1");
  }
}
