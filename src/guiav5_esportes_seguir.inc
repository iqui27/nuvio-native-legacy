/* Team picker stays separate from the event/detail renderer. */
static int gs_team_ids[ESP_MAX_TIMES],gs_team_n;
static EspEvento gs_team_event(int i){
  EspEvento e={0};const EspLiga *l=esportes_catalogo_liga(gs_league);
  const EspParticipante *t=esportes_time(i);
  if(l&&t&&esportes_modalidade(gs_sport)){
    snprintf(e.modalidade,sizeof e.modalidade,"%s",esportes_modalidade(gs_sport)->id);
    snprintf(e.ligaId,sizeof e.ligaId,"%s",l->id);e.nParticipantes=1;e.participantes[0]=*t;
  }
  return e;
}
static void gs_team_collect(void){
  gs_team_n=0;
  for(int i=0;i<esportes_times_n();i++)if(gs_contains(esportes_time(i)->nome))gs_team_ids[gs_team_n++]=i;
}
