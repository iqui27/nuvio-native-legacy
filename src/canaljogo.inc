// O JOGO QUE O CANAL ESTA PASSANDO (Fluxo 05, E-25, E-27, E-28, E-30 a E-32): a folha
// que nasce da capsula do relogio com Lances, Numeros, Tabela e Outros. O video segue
// inteiro e com som. Consulta a ESPN de 30 em 30 s so com a folha aberta; achar o jogo
// do canal usa a agenda ja guardada e a grade. Incluido por canallista.c.
#define JG_X     (1260.0f + CL_DX)   // colada na direita da tela virtual
#define JG_W     584.0f
#define JG_LUGAR 30          // o canal costuma chegar uns 30 s depois do estadio
#define JG_OUTROS 24
enum { JA_LANCES, JA_NUMEROS, JA_TABELA, JA_OUTROS, JA_N };
static EspEvento jgEv; static int jgTem, jgMod, jgEvLiga;
static char jgCanal[80]; static Uint32 jgProcurou, jgDesde, jgPediu; static int jgTentou;
static int jgAba, jgFoco = -1, jgTopo, jgSoGols, jgMostra, jgRevendo = -1;   // foco -1 = nas abas
static EspEvento jgOutro[JG_OUTROS]; static int jgOutroCanal[JG_OUTROS], jgNOutros, jgCursor; static unsigned jgRev;
static int jgIdx[ESP_MAX_LANCES], jgNIdx;

static double jgValor(const char *s);
static int jgFiltra(void);
static void jgEscudo(const EspParticipante *p, float x, float y, float l, float a);
static void jgEscudoTom(const EspParticipante *p, float x, float y, float l, float a, float tom);
static int jgOculto(void) { return ajustes_esportes_sem_spoiler() && !jgMostra; }
static int jgModalidade(const char *id) {
  for (int i = 0; i < esportes_modalidades_n(); i++) if (!strcmp(esportes_modalidade(i)->id, id)) return i;
  return -1;
}
static EspLiga jgLiga(void) {
  EspLiga l; memset(&l, 0, sizeof l);
  snprintf(l.id, sizeof l.id, "%s", jgEv.ligaId); snprintf(l.nome, sizeof l.nome, "%s", jgEv.liga);
  return l;
}
static const char *jgNome(const EspParticipante *p) { return p->curto[0] ? p->curto : p->nome; }

// --- achar -------------------------------------------------------------------------------
// Passa por todo jogo ja carregado: seguidos, ligas da agenda e a liga do jogo aberto.
static int jgCada(int (*f)(const EspEvento *, void *), void *u) {
  int i, k;
  for (i = 0; i < esportes_favoritos_n(); i++) if (f(esportes_favoritos_evento(i), u)) return 1;
  for (i = 0; i < esportes_catalogo_n(); i++)
    for (k = 0; k < esportes_catalogo_eventos_n(i); k++) if (f(esportes_catalogo_evento(i, k), u)) return 1;
  for (i = 0; i < esportes_eventos_n(); i++) if (f(esportes_evento(i), u)) return 1;
  return 0;
}
typedef struct { EpgProg p; } JgBusca;
static int jgCasa(const EspEvento *e, void *u) {
  JgBusca *b = u;
  if (!e || e->nParticipantes != 2 || !esportes_corresponde(e, b->p.titulo, b->p.ini, b->p.fim)) return 0;
  jgEv = *e; return 1;
}
static int jgIgual(const EspEvento *e, void *u) {
  (void)u;
  if (!e || strcmp(e->id, jgEv.id) || strcmp(e->ligaId, jgEv.ligaId) || e->obtido < jgEv.obtido) return 0;
  jgEv = *e; return 0;                      // segue: fica o mais novo
}
static void jgAchou(void) {
  jgMod = jgModalidade(jgEv.modalidade); jgTem = jgMod >= 0; jgMostra = 0; jgRevendo = -1;
  if (jgTem) { printf("[jogo] canal casado com um jogo (%s)\n", jgEv.ligaId); fflush(stdout); }
}
// Poucas ligas, as que a pessoa mais ve: a agenda guarda 16.
static int jgPedirAgenda(void) {
  static const char *const L[] = { "bra.1", "eng.1", "esp.1", "ita.1", "uefa.champions", "conmebol.libertadores", "bra.copa_do_brazil", "nba", "nfl", "nhl", "mlb" };
  int k, i;
  if (esportes_catalogo_n() < 1) { esportes_catalogo_iniciar(-1, 0); return 1; }
  for (k = 0; k < (int)(sizeof L / sizeof *L); k++)
    for (i = 0; i < esportes_catalogo_n(); i++) {
      const EspLiga *l = esportes_catalogo_liga(i);
      if (l && !strcmp(l->id, L[k])) { esportes_catalogo_pedir(i); break; }
    }
  return esportes_catalogo_buscando() || esportes_catalogo_carregando();
}
static void jgPasso(Uint32 agora) {
  const char *id = idNoAr();
  if (strncmp(jgCanal, id, sizeof jgCanal - 1)) {
    snprintf(jgCanal, sizeof jgCanal, "%s", id);
    jgTem = 0; jgDesde = agora; jgProcurou = 0; jgTentou = 0; jgRevendo = -1;
  }
  if (modo == M_JOGO || modo == M_JUNTOS || (Uint32)(agora - jgDesde) < 5000u) return;
  if (jgTem) {                               // o jogo acabou: o botao sai
    if (time(NULL) > jgEv.inicio + 4 * 3600) jgTem = 0;
    return;
  }
  if (jgProcurou && (Uint32)(agora - jgProcurou) < (jgTentou < 20 ? 1000u : 180000u)) return;
  jgProcurou = agora ? agora : 1;
  esportes_abrir_sessao(); esportes_passo();
#ifdef NV_DESKTOP_MPV
  { const char *t = getenv("NUVIO_JOGO");    // prova: "basketball/nba" abre o primeiro jogo da liga
    if (t && *t) {
      char m[40]; const char *b = strchr(t, '/'); EspLiga l; memset(&l, 0, sizeof l);
      snprintf(m, sizeof m, "%.*s", b ? (int)(b - t) : 0, t); snprintf(l.id, sizeof l.id, "%s", b ? b + 1 : "");
      if (jgTentou++ % 6 == 0) esportes_pedir_eventos(jgModalidade(m), &l, 0);
      if (esportes_eventos_n()) { jgEv = *esportes_evento(0); jgAchou(); }
      return;
    } }
#endif
  { JgBusca b;
    if (!guia_programa_agora(id, time(NULL), &b.p) || !b.p.titulo) { jgTentou = 20; return; }
    if (jgCada(jgCasa, &b)) { jgAchou(); return; }
    // So consulta a agenda quando o canal ou o titulo falam de jogo.
    if (!guia_canal_esporte(player_titulo_canal(), "") && !strstr(b.p.titulo, " x ") && !strstr(b.p.titulo, " vs")) { jgTentou = 20; return; }
    jgTentou = jgPedirAgenda() ? jgTentou + 1 : 20; }
}
int canallista_tem_jogo(void) { return jgTem && !strncmp(jgCanal, idNoAr(), sizeof jgCanal - 1); }

// --- dados -------------------------------------------------------------------------------
static void jgPedir(Uint32 agora, int ja) {
  EspLiga l = jgLiga();
  if (!ja && jgPediu && (Uint32)(agora - jgPediu) < 30000u) return;
  jgPediu = agora ? agora : 1;
  esportes_pedir_estatisticas(jgMod, &l, jgEv.id);
  esportes_pedir_classificacao(jgMod, &l);
  esportes_pedir_eventos(jgMod, &l, 1);
}
static int jgJunta(const EspEvento *e, void *u) {
  int i; (void)u;
  int vale = e && e->estado == 1;
#ifdef NV_DESKTOP_MPV
  if (e && e->estado == 2 && getenv("NUVIO_OUTROS")) vale = 1;   // prova sem jogo ao vivo
#endif
  if (!vale || e->nParticipantes != 2 || !strcmp(e->id, jgEv.id)) return 0;
  for (i = 0; i < jgNOutros; i++) if (!strcmp(jgOutro[i].id, e->id)) { int c = jgOutroCanal[i]; if (e->obtido > jgOutro[i].obtido) jgOutro[i] = *e; jgOutroCanal[i] = c; return 0; }
  if (jgNOutros < JG_OUTROS) { jgOutroCanal[jgNOutros] = -1; jgOutro[jgNOutros++] = *e; }
  return 0;
}
// Em qual canal da pessoa cada jogo passa: uma fatia da grade por quadro.
static void jgCanais(void) {
  int fim = jgCursor + 150, i;
  GuiaListaCanal c; EpgProg p; time_t t = time(NULL);
  if (jgCursor < 0) return;
  for (i = jgCursor; i < fim; i++) {
    if (!guia_lista_canal(i, &c)) { jgCursor = -1; return; }
    if (c.bloqueado || !guia_programa_agora(c.id, t, &p) || !p.titulo) continue;
    for (int k = 0; k < jgNOutros; k++) if (jgOutroCanal[k] < 0 && esportes_corresponde(&jgOutro[k], p.titulo, p.ini, p.fim)) jgOutroCanal[k] = i;
  }
  jgCursor = fim;
}
static void jgLances(void) {
  jgNIdx = 0;
  for (int i = esportes_lances_n() - 1; i >= 0; i--) if (!jgSoGols || esportes_lance(i)->gol) jgIdx[jgNIdx++] = i;
}
static int jgVazia(void) {                    // 1 = so ha a mensagem, com um botao
  if ((jgAba == JA_LANCES || jgAba == JA_NUMEROS) && jgOculto()) return 1;
  return jgAba == JA_LANCES ? !esportes_lances_n() : jgAba == JA_NUMEROS ? !esportes_estatisticas_n()
       : jgAba == JA_TABELA ? !esportes_classificacao_n() : !jgNOutros;
}
static int jgFiltra(void) {                  // "So gols" so onde ha lance que nao e gol
  if (jgSoGols) return 1;
  for (int i = 0; i < esportes_lances_n(); i++) if (!esportes_lance(i)->gol) return 1;
  return 0;
}
// As linhas da aba; os botoes vem depois delas.
static int jgBase(void) { return jgAba == JA_OUTROS ? jgNOutros : jgNIdx; }
static int jgBotoes(void) { return !jgVazia() && (jgAba == JA_LANCES || jgAba == JA_OUTROS); }
static int jtQuantos(void);
static int jgItens(void) {
  if (jgVazia()) return 1;
  return jgAba == JA_LANCES ? jgNIdx + jgFiltra() + (jgRevendo >= 0) : jgAba == JA_OUTROS ? jgNOutros + (jtQuantos() > 1) + 1 : 0;
}
static void jgPassoAberta(Uint32 agora) {
  esportes_passo();
  jgPedir(agora, 0);
  if (jgRev != esportes_revisao()) {
    int antes = jgNOutros;
    jgRev = esportes_revisao(); jgCada(jgIgual, NULL); jgCada(jgJunta, NULL); if (jgCursor < 0) jgCursor = 0;
    if (jgAba == JA_OUTROS && antes && jgFoco >= antes) jgFoco += jgNOutros - antes;   // o foco continua no botao
  }
  jgCanais(); jgLances();
#ifdef NV_DESKTOP_MPV
  if (getenv("NUVIO_JOGO") && getenv("NUVIO_OUTROS")) for (int i = 0; i < jgNOutros; i++) if (jgOutroCanal[i] < 0) jgOutroCanal[i] = i + 1;
#endif
  if (jgFoco >= jgItens()) jgFoco = jgItens() - 1;
}
int canallista_jogo(void) {
  if (!canallista_tem_jogo() || !revisar()) return 0;
  guardarOrigem();
  jgAba = jgOculto() ? JA_OUTROS : JA_NUMEROS; jgFoco = -1; jgTopo = 0; jgNOutros = 0; jgCursor = 0; jgRev = 0;
  jgPedir(SDL_GetTicks(), 1); jgLances();
  modoIr(M_JOGO);
  return 1;
}

// Os numeros que contam a partida, na ordem e com o nome das pranchas; o resto da lista
// da ESPN (30 e tantos) so entra quando o esporte nao tem nenhum destes.
typedef struct { const char *rot; char casa[24], fora[24]; double a, b; } JgNum;
static JgNum jgNum[9]; static int jgNNum;
static void jgNumeros(void) {
  static const struct { const char *nome, *rot; int pct; } Q[] = {
    { "possessionPct", "Posse de bola", 1 }, { "totalShots", "Finalizações", 0 }, { "shotsOnTarget", "No gol", 0 }, { "wonCorners", "Escanteios", 0 },
    { "foulsCommitted", "Faltas", 0 }, { "passPct", "Passes certos", 2 }, { "yellowCards", "Cartões amarelos", 0 }, { "offsides", "Impedimentos", 0 },
    { "fieldGoalPct", "Arremessos certos", 1 }, { "threePointFieldGoalPct", "Bolas de três", 1 }, { "freeThrowPct", "Lances livres", 1 }, { "totalRebounds", "Rebotes", 0 },
    { "assists", "Assistências", 0 }, { "steals", "Roubos de bola", 0 }, { "blocks", "Tocos", 0 }, { "totalTurnovers", "Erros", 0 }, { "fouls", "Faltas", 0 },
    { "totalYards", "Jardas", 0 }, { "netPassingYards", "Jardas no passe", 0 }, { "rushingYards", "Jardas corridas", 0 }, { "firstDowns", "Primeiras descidas", 0 }, { "turnovers", "Bolas perdidas", 0 }, { "possessionTime", "Tempo com a bola", 0 },
  };
  int n = esportes_estatisticas_n(), q, i, jaTem = 0;
  jgNNum = 0;
  for (q = 0; q < (int)(sizeof Q / sizeof *Q) && jgNNum < 9; q++)
    for (i = 0; i < n; i++) {
      const EspEstatistica *s = esportes_estatistica_item(i); JgNum *o = &jgNum[jgNNum];
      if (strcmp(s->nome, Q[q].nome)) continue;
      if (!strcmp(s->nome, "turnovers") && jaTem) break;
      if (!strcmp(s->nome, "totalTurnovers")) jaTem = 1;
      o->rot = i18n(Q[q].rot); o->a = jgValor(s->casa); o->b = jgValor(s->fora);
      if (Q[q].pct) {
        // A ESPN arredonda o acerto de passe para 0.8: a conta sai do total.
        if (Q[q].pct == 2) for (int k = 0, m; k < n; k++) for (m = 0; m < n; m++)
          if (!strcmp(esportes_estatistica_item(k)->nome, "accuratePasses") && !strcmp(esportes_estatistica_item(m)->nome, "totalPasses")) {
            double ta = jgValor(esportes_estatistica_item(m)->casa), tb = jgValor(esportes_estatistica_item(m)->fora);
            if (ta > 0) o->a = 100 * jgValor(esportes_estatistica_item(k)->casa) / ta;
            if (tb > 0) o->b = 100 * jgValor(esportes_estatistica_item(k)->fora) / tb;
          }
        snprintf(o->casa, sizeof o->casa, "%.0f%%", o->a); snprintf(o->fora, sizeof o->fora, "%.0f%%", o->b);
      } else { snprintf(o->casa, sizeof o->casa, "%s", s->casa); snprintf(o->fora, sizeof o->fora, "%s", s->fora); }
      jgNNum++; break;
    }
  if (!jgNNum) for (i = 0; i < n && i < 9; i++) {
    const EspEstatistica *s = esportes_estatistica_item(i); JgNum *o = &jgNum[jgNNum++];
    o->rot = s->rotulo; o->a = jgValor(s->casa); o->b = jgValor(s->fora);
    snprintf(o->casa, sizeof o->casa, "%s", s->casa); snprintf(o->fora, sizeof o->fora, "%s", s->fora);
  }
}

// --- na linha do programa (E-23, E-24, E-32) ----------------------------------------------
static AoVivoEpg jgEpg;                       // a faixa que o OSD esta mostrando
static time_t jgHora(const EspLance *l) {     // quando o lance passou NESTE canal: 20 s antes, para ver a jogada
  time_t t = l->hora ? l->hora - 20 + JG_LUGAR : 0;
#ifdef NV_DESKTOP_MPV
  // Prova com um jogo ja encerrado: os lances vao para dentro do programa no ar.
  if (t && getenv("NUVIO_JOGO") && jgEpg.agoraFim > jgEpg.agoraIni) {
    time_t p = esportes_lance(0)->hora, u = esportes_lance(esportes_lances_n() - 1)->hora, agora = time(NULL);
    if (u > p && (p < jgEpg.agoraIni || u > agora)) t = jgEpg.agoraIni + 60 + (time_t)((double)(l->hora - p) / (double)(u - p) * (double)(agora - jgEpg.agoraIni - 90));
  }
#endif
  return t;
}
static const char *jgIcone(const EspLance *l);
int canallista_jogo_osd(const AoVivoEpg *epg, AoVivoJogo *j) {
  const EspParticipante *A = &jgEv.participantes[0], *B = &jgEv.participantes[1];
  Uint32 agora = SDL_GetTicks(); int i, n = esportes_lances_n(), janela = player_canal_janela_s();
  double dur; time_t t = time(NULL);
  if (!canallista_tem_jogo() || !epg->temAgora || epg->agoraFim <= epg->agoraIni) return 0;
  jgEpg = *epg; dur = (double)(epg->agoraFim - epg->agoraIni);
  if (modo != M_JOGO) { esportes_passo(); jgPedir(agora, 0); if (jgRev != esportes_revisao()) { jgRev = esportes_revisao(); jgCada(jgIgual, NULL); } }
  memset(j, 0, sizeof *j);
  snprintf(j->casa, sizeof j->casa, "%s", jgNome(A)); snprintf(j->fora, sizeof j->fora, "%s", jgNome(B));
  j->escudoCasa = A->logo; j->escudoFora = B->logo; j->siglaCasa = A->sigla; j->siglaFora = B->sigla;
  j->oculto = jgOculto(); j->revendo = canallista_jogo_revendo(); j->foco = -1;
  if (j->oculto || jgEv.estado == 0) snprintf(j->placar, sizeof j->placar, "\xc3\x97");
  else snprintf(j->placar, sizeof j->placar, "%s \xe2\x80\x93 %s", A->pontos[0] ? A->pontos : "0", B->pontos[0] ? B->pontos : "0");
  if (j->revendo) {
    snprintf(j->momento, sizeof j->momento, i18n("Revendo os %s"), esportes_lance(jgRevendo)->tempo);
    snprintf(j->onde, sizeof j->onde, i18n("%d min atrás do ao vivo"), (player_canal_atraso_s() + 30) / 60);
  } else {
    if (jgEv.estado == 1 && jgEv.detalhe[0]) snprintf(j->momento, sizeof j->momento, i18n("Ao vivo, %s"), jgEv.detalhe);
    else snprintf(j->momento, sizeof j->momento, "%s", jgEv.detalhe[0] ? jgEv.detalhe : i18n("Ao vivo"));
    snprintf(j->onde, sizeof j->onde, "%s%s%s", player_titulo_canal(), jgEv.liga[0] ? ", " : "", jgEv.liga);
  }
  // Marcas: gols sempre; o resto cede o lugar quando encosta no vizinho. Com o placar
  // oculto ficam so comeco e intervalos. Esporte de cesta a toda hora nao marca nada.
  if (!jgFiltra() && n > 14) return 1;
  for (i = 0; i < n; i++) {
    const EspLance *l = esportes_lance(i); time_t h = jgHora(l); float f; int k = j->n - 1;
    int pausa = !l->gol && !strstr(l->tipo, "card") && !strstr(l->tipo, "substitution");
    if (!h || h < epg->agoraIni || h > t || (j->oculto && !pausa)) continue;
    f = (float)((double)(h - epg->agoraIni) / dur);
    if (k >= 0 && (f - j->l[k].frac) * (1728.0f + CL_DX) < 36.0f) { if (!l->gol || j->l[k].gol) continue; j->n--; }
    if (j->n == AV_JOGO_LANCES) { memmove(j->l, j->l + 1, sizeof j->l[0] * (AV_JOGO_LANCES - 1)); j->n--; }
    k = j->n++;
    j->l[k].frac = f; j->l[k].icone = jgIcone(l); j->l[k].titulo = l->titulo; j->l[k].gol = l->gol; j->l[k].idx = i;
    j->l[k].cartao = strstr(l->tipo, "red") ? 2 : strstr(l->tipo, "card") ? 1 : 0;
    j->l[k].apagado = t - h > janela;
    snprintf(j->l[k].tempo, sizeof j->l[k].tempo, "%s", l->tempo);
  }
  return 1;
}
int canallista_jogo_revendo(void) { return jgRevendo >= 0 && jgRevendo < esportes_lances_n(); }
void canallista_jogo_ao_vivo(void) { jgRevendo = -1; }
int canallista_jogo_rever(int idx) {
  const EspLance *l = idx >= 0 ? esportes_lance(idx) : NULL;
  if (idx < 0) { jgMostra = 1; return 1; }
  if (l && l->hora && player_canal_rever((int)(time(NULL) - jgHora(l)))) { jgRevendo = idx; return 1; }
  player_toast_ex(i18n("Esta TV não guardou este trecho do canal"), 2600, "aj_history", PLR_TOM_LIMITE);
  return 0;
}

// --- gol em outro jogo (E-29) --------------------------------------------------------------
// So futebol e hoquei, so de quem a pessoa segue, e nunca do jogo que ela ja ve. O aviso
// espera o mesmo atraso do canal, para nao chegar antes da imagem a quem trocar.
#define JG_AVISO_MS 8000u
static struct { char id[100]; int a, b; } jgPlacar[32]; static int jgNPlacar;
static struct { EspEvento ev; int quem, canal, cursor; Uint32 em, desde; float a; int saindo; float de; } jgGol;
static int jgGolVe(const EspEvento *e, void *u) {
  int i, a, b; (void)u;
  if (!e || e->nParticipantes != 2 || (strcmp(e->modalidade, "soccer") && strcmp(e->modalidade, "hockey"))) return 0;
  a = atoi(e->participantes[0].pontos); b = atoi(e->participantes[1].pontos);
  for (i = 0; i < jgNPlacar; i++) if (!strcmp(jgPlacar[i].id, e->id)) break;
  if (i < jgNPlacar) {
    int subiu = a > jgPlacar[i].a ? 0 : b > jgPlacar[i].b ? 1 : -1;
    if (subiu >= 0 && e->estado == 1 && !jgGol.em && !jgGol.desde && !(canallista_tem_jogo() && !strcmp(e->id, jgEv.id)) &&
        (esportes_favorito(e, 0) || esportes_favorito(e, 1) || esportes_segue_evento(e))) {
      memset(&jgGol, 0, sizeof jgGol); jgGol.ev = *e; jgGol.quem = subiu; jgGol.canal = -1; jgGol.em = (SDL_GetTicks() + JG_LUGAR * 1000u) | 1u;
    }
    if (e->estado == 1) { jgPlacar[i].a = a; jgPlacar[i].b = b; }
  } else if (e->estado == 1 && jgNPlacar < 32) { snprintf(jgPlacar[i].id, sizeof jgPlacar[i].id, "%s", e->id); jgPlacar[i].a = a; jgPlacar[i].b = b; jgNPlacar++; }
  return 0;
}
// O QUE FAZER NO GOL DOS OUTROS (M-12): por perfil.
enum { JT_AVISAR, JT_TROCAR, JT_NADA };
static int jtGolLido = -1, jtGolV;
static int jtGol(void) {
  if (jtGolLido != perfis_ativo()) {
    char a[32], *t; jtGolLido = perfis_ativo(); snprintf(a, sizeof a, "jogo-gol-p%d.txt", jtGolLido);
    t = dados_ler(a); jtGolV = t ? atoi(t) : 0; free(t);
    if (jtGolV < 0 || jtGolV > JT_NADA) jtGolV = 0;
  }
  return jtGolV;
}
static void jtGolDefinir(int v) {
  char a[32], b[8]; jtGol(); snprintf(a, sizeof a, "jogo-gol-p%d.txt", jtGolLido); snprintf(b, sizeof b, "%d", v);
  if (dados_gravar(a, b)) jtGolV = v; else player_toast_ex(i18n("Não foi possível salvar"), 2600, "aj_circle-alert", PLR_TOM_FALHA);
}
static int jgTrocaSozinho(void) { return jtGol() == JT_TROCAR && canallista_tem_jogo() && jgGol.canal >= 0; }
static int jgGolOk(void);
static void jgGolPasso(float dt, Uint32 agora) {
  static unsigned rev; int livre = player_canal_limpo() && !modo;
  if (ajustes_esportes_sem_spoiler() || jtGol() == JT_NADA) { memset(&jgGol, 0, sizeof jgGol); return; }
  if (rev != esportes_revisao()) { rev = esportes_revisao(); for (int i = 0; i < esportes_favoritos_n(); i++) jgGolVe(esportes_favoritos_evento(i), NULL); }
#ifdef NV_DESKTOP_MPV
  { static int feito;                        // prova: o jogo do canal vira "gol em outro jogo"
    if (!feito && getenv("NUVIO_GOL") && jgTem) { feito = 1; memset(&jgGol, 0, sizeof jgGol); jgGol.ev = jgEv; jgGol.canal = -1; jgGol.em = (agora + 9000u) | 1u; } }
#endif
  if (jgGol.em && !jgGol.desde) {
    // Enquanto espera, acha em que canal passa.
    EpgProg p; GuiaListaCanal c; time_t t = time(NULL);
    for (int k = 0; k < 150 && jgGol.canal < 0 && jgGol.cursor >= 0; k++, jgGol.cursor++) {
      if (!guia_lista_canal(jgGol.cursor, &c)) { jgGol.cursor = -1; break; }
      if (!c.bloqueado && guia_programa_agora(c.id, t, &p) && p.titulo && esportes_corresponde(&jgGol.ev, p.titulo, p.ini, p.fim)) jgGol.canal = jgGol.cursor;
    }
    if ((Sint32)(agora - jgGol.em) >= 0 && livre) jgGol.desde = agora | 1u;
    else if ((Sint32)(agora - jgGol.em) > 60000) jgGol.em = 0;      // um minuto depois ja nao e noticia
  }
  if (jgGol.desde) {
    int fora = (Uint32)(agora - jgGol.desde) > JG_AVISO_MS || !livre;
    // Saindo, parte de onde a entrada parou; se voltar no meio, entra do comeco,
    // como as outras folhas.
    if (fora && !jgGol.saindo) jgGol.de = jgGol.a;
    else if (!fora && jgGol.saindo) jgGol.a = 0.0f;
    jgGol.a = ajustes_animacoes_reduzidas() ? !fora : anim_rampa(jgGol.a, fora ? 0.0f : 1.0f, dt, fora ? msSaida(jgGol.de) : 320.0f);
    jgGol.saindo = fora;
    // TROCAR SOZINHO: so vendo outro jogo, 2 s depois do aviso, e no maximo uma vez por
    // minuto, para nao abrir conexao atras de conexao no provedor.
    { static Uint32 trocou;
      if (!fora && jgTrocaSozinho() && (Uint32)(agora - jgGol.desde) >= 2000u && (!trocou || (Uint32)(agora - trocou) > 60000u) && jgGolOk()) { trocou = agora | 1u; return; } }
    if (fora && jgGol.a <= 0.0f) memset(&jgGol, 0, sizeof jgGol);
  }
}
// OK vale para o aviso so depois de 600 ms: quem ja ia apertar OK nao troca de canal sem querer.
static int jgGolOk(void) {
  if (!jgGol.desde || jgGol.canal < 0 || (Uint32)(SDL_GetTicks() - jgGol.desde) < 600u || jgGol.a < 0.5f) return 0;
  guardarOrigem();
  if (guia_lista_item(jgGol.canal, &pedido.item)) pedir(CL_P_FICAR, 1);
  memset(&jgGol, 0, sizeof jgGol);
  return 1;
}
static float tinta(void);
static void jgGolDesenhar(void) {
  float a = jgGol.a, e = anim_saida(a), g = folhaCurva(a), w = anim_mistura(REL_W, 640.0f, g), h = anim_mistura(REL_H, 112.0f, g), x = 1872.0f + CL_DX - w, resta, dir;
  const EspParticipante *q = &jgGol.ev.participantes[jgGol.quem], *o = &jgGol.ev.participantes[!jgGol.quem];
  char t[260]; GuiaListaCanal c; int temCanal = jgGol.canal >= 0 && guia_lista_canal(jgGol.canal, &c);
  GfxRect r = { x, 31.0f, w, h };
  folha(r, fminf(1.0f, a * 3.0f)); gfx_recorte(r.x, r.y, r.w, r.h);
  int escala = folhaEscalar(r);
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * folhaEntra(a);
  jgEscudo(q, 1256.0f + CL_DX, 57.0f, 60.0f, e);
  dir = 1848.0f + CL_DX;
  if (temCanal) {
    TxtLinha k = txt_linha_bruta(txt_papel_vod(20, 700), "OK", 255, 255, 255, 255), v = txt_linha(txt_papel_vod(20, 600), i18n(jgTrocaSozinho() ? "Trocando…" : "Ver"), 255, 255, 255, 255);
    float bw = 48.0f + (float)k.w + (float)v.w; GfxRect b = { dir - bw, 61.0f, bw, 52.0f };
    gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F4F5F7FF), e);
    txt_desenhar_tom(k, b.x + 20.0f, 87.0f - (float)k.h * 0.5f, 0.045f, 0.045f, 0.045f, e); txt_desenhar_tom(v, b.x + 28.0f + (float)k.w, 87.0f - (float)v.h * 0.5f, 0.045f, 0.045f, 0.045f, e);
    dir = b.x - 18.0f;
  }
  snprintf(t, sizeof t, i18n("Gol: %s, %s – %s"), jgNome(q), jgGol.ev.participantes[0].pontos, jgGol.ev.participantes[1].pontos);
  tx(txt_papel_vod(24, 700), t, NV_C_TEXT_PRIMARY, 1334.0f + CL_DX, 55.0f, dir - 1334.0f - CL_DX, e);
  snprintf(t, sizeof t, i18n("%s contra %s"), jgGol.ev.detalhe, jgNome(o));
  if (temCanal) { size_t n = strlen(t); snprintf(t + n, sizeof t - n, ", %s", c.nome); }
  /* A ESPN nem sempre manda o detalhe do lance: sem ele a linha comecava num espaco. */
  tx(txt_papel_vod(20, 500), t + strspn(t, " "), NV_C_GLASS_FG_88, 1334.0f + CL_DX, 88.0f, dir - 1334.0f - CL_DX, e);
  resta = 1.0f - fminf(1.0f, (float)(Uint32)(SDL_GetTicks() - jgGol.desde) / (float)JG_AVISO_MS);
  gfx_cor((GfxRect){ 1268.0f + CL_DX, 135.0f, 568.0f, 2.0f }, 0.5f, 1, 1, 1, 0.12f * e);
  gfx_cor((GfxRect){ 1268.0f + CL_DX, 135.0f, 568.0f * resta, 2.0f }, 0.5f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), e);
  if (escala) gfx_sem_transformar();
  gfx_sem_recorte();
  gfx_opacidade_grupo = og;
}

// --- varios jogos juntos (M-11 e M-12) ------------------------------------------------------
static int jtFoco, jtSoAviso;                 // jtSoAviso: aberto por "Quando sair gol"
static CanalListaJuntos jtPedido;
// Os outros jogos que passam em canal da pessoa: seguidos primeiro, depois o mais adiantado.
static int jtOrdem(int *o) {
  int n = 0, i, j;
  for (i = 0; i < jgNOutros; i++) if (jgOutroCanal[i] >= 0) o[n++] = i;
  for (i = 1; i < n; i++) for (j = i; j > 0; j--) {
    const EspEvento *a = &jgOutro[o[j - 1]], *b = &jgOutro[o[j]]; int sa = !!esportes_segue_evento(a), sb = !!esportes_segue_evento(b), t;
    if (sb > sa || (sb == sa && b->inicio < a->inicio)) { t = o[j]; o[j] = o[j - 1]; o[j - 1] = t; } else break;
  }
  return n;
}
static int jtQuantos(void) { int o[JG_OUTROS], n = 1 + jtOrdem(o); return n > CL_JUNTOS ? CL_JUNTOS : n; }
static int jtLimite(const char *id) {         // transmissoes que a conta deste canal aceita; 0 = nao se sabe
  char u[NV_MEDIA_URL_MAX], ua[256], ref[512];
  if (xtream_canal_limitado(id)) return 1;
  return guia_m3u_canal(id, u, sizeof u, ua, sizeof ua, ref, sizeof ref) ? liveturbo_limite(u) : 0;
}
static int jtCabem(void) { int tv = video_mv_max() + 1, conta = jtLimite(player_id_canal()); return conta && conta < tv ? conta : tv; }
static void jtAbrir(void) {
  int o[JG_OUTROS], n = jtOrdem(o), i, max = jtCabem();
  GuiaListaCanal c;
  if (max < 2) { jtFoco = jtGol(); jtSoAviso = 0; modo = M_JUNTOS; return; }
  memset(&jtPedido, 0, sizeof jtPedido);
  snprintf(jtPedido.id[0], sizeof jtPedido.id[0], "%s", player_id_canal()); jtPedido.ev[0] = jgEv; jtPedido.n = 1;
  for (i = 0; i < n && jtPedido.n < CL_JUNTOS && jtPedido.n < max; i++)
    if (guia_lista_canal(jgOutroCanal[o[i]], &c)) { snprintf(jtPedido.id[jtPedido.n], sizeof jtPedido.id[0], "%s", c.id); jtPedido.ev[jtPedido.n++] = jgOutro[o[i]]; }
  canallista_fechar();
}
int canallista_pediu_juntos(CanalListaJuntos *j) { if (jtPedido.n < 2) return 0; *j = jtPedido; jtPedido.n = 0; return 1; }
static void jtOk(void) { if (jtFoco < 3) jtGolDefinir(jtFoco); else canallista_fechar(); }
static int jtTecla(SDL_Keycode k, int repete) {
  if (k == SDLK_UP) { if (jtFoco > 0) jtFoco--; return 1; }
  if (k == SDLK_DOWN) { if (jtFoco < 3) jtFoco++; return 1; }
  if (ehVoltar(k)) { if (!repete) modo = M_JOGO; return 1; }
  return k == SDLK_LEFT || k == SDLK_RIGHT;
}

// --- teclas ------------------------------------------------------------------------------
static void jgIrAba(int a) { if (a >= 0 && a < JA_N && a != jgAba) { jgAba = a; jgTopo = 0; jgFoco = -1; } }
static void jgAoVivo(void) { player_canal_rever(0); jgRevendo = -1; }
static void jgOk(void) {
  if (jgFoco < 0) { if (jgItens()) jgFoco = 0; return; }
  if (jgVazia()) { if (jgOculto() && jgAba < JA_TABELA) jgMostra = 1; else jgPedir(SDL_GetTicks(), 1); jgFoco = -1; return; }
  if (jgAba == JA_OUTROS && jgFoco >= jgNOutros) {
    if (jgFoco == jgNOutros && jtQuantos() > 1) jtAbrir(); else { jtFoco = jtGol(); jtSoAviso = 1; modo = M_JUNTOS; }
    return;
  }
  if (jgAba == JA_OUTROS) {
    int c = jgOutroCanal[jgFoco];
    if (c < 0) { player_toast_ex(i18n("Nenhum canal seu está passando este jogo"), 2600, "aj_tv", PLR_TOM_LIMITE); return; }
    if (guia_lista_item(c, &pedido.item)) pedir(CL_P_FICAR, 1);
    canallista_fechar(); return;
  }
  if (jgAba != JA_LANCES) return;
  if (jgFoco == jgNIdx && jgFiltra()) { jgSoGols = !jgSoGols; jgLances(); jgFoco = jgNIdx; jgTopo = 0; return; }
  if (jgFoco >= jgNIdx) { jgAoVivo(); jgFoco = -1; return; }
  { const EspLance *l = esportes_lance(jgIdx[jgFoco]);
    int atras = l->hora ? (int)(time(NULL) - l->hora) + 20 - JG_LUGAR : 0;
    if (atras > 0 && player_canal_rever(atras)) jgRevendo = jgIdx[jgFoco];
    else player_toast_ex(i18n("Esta TV não guardou este trecho do canal"), 2600, "aj_history", PLR_TOM_LIMITE); }
}
static int jgTecla(SDL_Keycode k, int repete) {
  int n = jgItens();
  if (modo == M_JUNTOS) return jtTecla(k, repete);
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (jgFoco >= 0 && jgBotoes() && jgFoco >= jgBase()) { if (jgFoco + d >= jgBase() && jgFoco + d < n) jgFoco += d; }
    else jgIrAba(jgAba + d);
    return 1;
  }
  if (k == SDLK_DOWN) { if (jgBotoes() && jgFoco >= jgBase()) return 1; if (jgFoco + 1 < n) jgFoco++; return 1; }
  if (k == SDLK_UP) { if (jgBotoes() && jgFoco > jgBase()) jgFoco = jgBase(); if (jgFoco >= 0) jgFoco--; return 1; }
  if (ehVoltar(k)) { if (!repete) { if (jgRevendo >= 0) jgAoVivo(); else canallista_fechar(); } return 1; }
  return 0;
}

// --- desenho -----------------------------------------------------------------------------
// A chave do time (grupo ou conferencia), pela posicao.
static int jgTab[ESP_MAX_CLASSIF], jgNTab;
static int jgPos(const void *a, const void *b) {
  const EspClassif *x = esportes_classificacao_item(*(const int *)a), *y = esportes_classificacao_item(*(const int *)b);
  return x->pos != y->pos ? (x->pos ? x->pos : 999) - (y->pos ? y->pos : 999) : *(const int *)a - *(const int *)b;
}
static void jgOrdenar(void) {
  int n = esportes_classificacao_n(), i, meu = -1;
  for (i = 0; i < n && meu < 0; i++) if (!strcmp(esportes_classificacao_item(i)->id, jgEv.participantes[0].id)) meu = i;
  jgNTab = 0;
  for (i = 0; i < n && jgNTab < ESP_MAX_CLASSIF; i++) if (meu < 0 || !strcmp(esportes_classificacao_item(i)->grupo, esportes_classificacao_item(meu)->grupo)) jgTab[jgNTab++] = i;
  qsort(jgTab, (size_t)jgNTab, sizeof *jgTab, jgPos);
}
static float jgAltura(void) {
  if (jgVazia()) return 318.0f;
  switch (jgAba) {
    case JA_LANCES: return 185.0f + 72.0f * (float)(jgNIdx < 7 ? jgNIdx ? jgNIdx : 1 : 7) + (jgFiltra() || jgRevendo >= 0 ? 62.0f : -16.0f);
    case JA_NUMEROS: jgNumeros(); return 182.0f + 77.0f * (float)jgNNum + 6.0f;
    case JA_TABELA: jgOrdenar(); return 224.0f + 70.0f * (float)(jgNTab > 9 ? 9 : jgNTab) - 18.0f;
    default: return 212.0f + 112.0f * (float)(jgNOutros > 5 ? 5 : jgNOutros) + 57.0f;
  }
}
// `tom` e o cinza da sigla de quem nao tem escudo: na linha em foco ela escurece junto.
static void jgEscudoTom(const EspParticipante *p, float x, float y, float l, float a, float tom) {
  GLuint t = p->logo[0] ? tex_obter_larg(p->logo, l) : 0;
  if (t) gfx_logo((GfxRect){ x, y, l, l }, t, a);
  else { TxtLinha s = txt_linha_corta_bruta(txt_papel_vod(17, 600), p->sigla[0] ? p->sigla : p->nome, 255, 255, 255, 255, l); txt_desenhar_tom(s, x + (l - (float)s.w) * 0.5f, y + (l - (float)s.h) * 0.5f, tom, tom, tom, a * 0.9f); }
}
static void jgEscudo(const EspParticipante *p, float x, float y, float l, float a) { jgEscudoTom(p, x, y, l, a, 1.0f); }
static void jgFocarAba(int i, int b) { (void)b; if (modo == M_JOGO) { jgIrAba(i); jgFoco = -1; } }
static void jgFocarItem(int i, int b) { (void)b; if (modo == M_JOGO && i < jgItens()) jgFoco = i; }
static void jgClicar(int i, int b) { jgFocarItem(i, b); if (modo == M_JOGO) jgOk(); }
// O foco acende no lugar (foco_vivo); cada aba tem o seu conjunto de itens.
static char donoJgItem[JA_N], donoJgAba, donoJgSel, donoJt;
static int jgSemAlvo;   // o que sai nao recebe ponteiro nem mexe no foco
static unsigned jgFicam; static float jgFicamA;   // lances que ficam no mesmo lugar nao piscam
static void jgAlvo(float x, float y, float w, float h, int i) { if (!jgSemAlvo) ponteiro_alvo(x, y, w, h, jgFocarItem, jgClicar, i, 0); }
// No que sai, o foco fica como estava e apaga junto com o resto.
static float jgFocoItem(int i) { return jgSemAlvo ? (float)(jgFoco == i) : foco_vivo(&donoJgItem[jgAba], i, jgFoco == i); }
static float jgBotao(int i, float x, float y, const char *ic, const char *rot, float a) {
  float f = jgFocoItem(i), t = tomFoco(f);
  float w = 40.0f + 30.0f + (float)txt_largura(txt_papel_vod(20, 700), rot);   // a largura nao muda com o foco
  GfxRect r = { x, y, w, 52.0f };
  fundoLinha(r, 26.0f, 0.10f, f, a);
  gfx_icone((GfxRect){ x + 20.0f, y + 16.0f, 20.0f, 20.0f }, ic, t, t, t, a);
  txFoco(txt_papel_vod(20, f > 0.5f ? 700 : 600), rot, f, 0.95f, x + 50.0f, y + 13.0f, w, a);
  jgAlvo(x, y, w, 52.0f, i);
  return w + 10.0f;
}
static double jgValor(const char *s) { double v = 0; for (; *s && !(*s >= '0' && *s <= '9'); s++); v = strtod(s, NULL); return v; }
static unsigned jgCor(const EspParticipante *p, unsigned padrao) {
  unsigned v = 0; const char *s = p->cor;
  if (*s == '#') s++;
  if (strlen(s) != 6 || sscanf(s, "%x", &v) != 1) return padrao;
  // Uma cor escura some na folha escura: fica a de reserva.
  if (((v >> 16) & 255) * 0.30 + ((v >> 8) & 255) * 0.59 + (v & 255) * 0.11 < 70) return padrao;
  return v << 8 | 255u;
}
static const char *jgIcone(const EspLance *l) {
  if (l->gol) return "aj_circle-dot";
  if (strstr(l->tipo, "card")) return "aj_square";
  if (strstr(l->tipo, "substitution")) return "aj_arrow-left-right";
  if (strstr(l->tipo, "half") || strstr(l->tipo, "end")) return "aj_pause";
  return "aj_play";
}
static void jgMensagem(float a) {
  int oculto = jgAba < JA_TABELA && jgOculto();
  int busca = !oculto && (jgAba == JA_TABELA ? esportes_classificacao_carregando() : jgAba == JA_OUTROS ? esportes_carregando() : esportes_estatisticas_carregando());
  const char *t = oculto ? "O placar está oculto" : busca ? "Buscando…" : jgAba == JA_LANCES ? "Os lances ainda não chegaram" : jgAba == JA_NUMEROS ? "Os números ainda não chegaram" :
                  jgAba == JA_TABELA ? "Sem tabela para este campeonato" : "Nenhum outro jogo agora";
  const char *d = oculto ? "Você escolheu não ver resultados. OK mostra só neste jogo." : jgAba >= JA_TABELA ? "A TV confere de novo a cada 30 segundos." :
                  "Costumam aparecer alguns minutos depois do início. A TV confere de novo a cada 30 segundos.";
  tx(txt_papel_vod(24, 700), i18n(t), NV_C_TEXT_PRIMARY, JG_X, 187.0f, JG_W, a);
  { float y = 226.0f; const char *s = i18n(d); char l1[160]; int corte = 0;   // duas linhas
    for (int i = 0; s[i] && i < 158; i++) if (s[i] == ' ') { snprintf(l1, sizeof l1, "%.*s", i, s); if (txt_largura(txt_papel_vod(18, 500), l1) < (int)JG_W) corte = i; else break; }
    if (txt_largura(txt_papel_vod(18, 500), s) < (int)JG_W) corte = (int)strlen(s);
    snprintf(l1, sizeof l1, "%.*s", corte, s);
    tx(txt_papel_vod(18, 500), l1, NV_C_GLASS_FG_88, JG_X, y, JG_W, a);
    if (s[corte]) tx(txt_papel_vod(18, 500), s + corte + 1, NV_C_GLASS_FG_88, JG_X, y + 25.0f, JG_W, a); }
  jgBotao(0, JG_X, 278.0f - 8.0f, oculto ? "aj_eye" : "aj_rotate-cw", oculto ? i18n("Mostrar neste jogo") : i18n("Tentar de novo"), a);
}
static void jgCorpo(float e) {
  char t[260]; int i;
  const EspParticipante *A = &jgEv.participantes[0], *B = &jgEv.participantes[1];
  if (jgVazia()) { jgMensagem(e); return; }
  if (jgAba == JA_NUMEROS) {
    int n = jgNNum; unsigned ca = jgCor(A, NV_C_SENSE_BLUE), cb = jgCor(B, NV_C_PRESSURE_CRIT);
    if (ca == cb) cb = 0xF25C5CFFu;
    for (i = 0; i < n && i < 9; i++) {
      const JgNum *s = &jgNum[i]; float y = 185.0f + 77.0f * (float)i, w; double va = s->a, vb = s->b;
      TxtLinha l = txt_linha(txt_papel_vod(24, 700), s->fora, 255, 255, 255, 255), m = txt_linha_corta_bruta(txt_papel_vod(20, 500), s->rot, 255, 255, 255, 255, 380.0f);
      tx(txt_papel_vod(24, 700), s->casa, NV_C_TEXT_PRIMARY, JG_X, y, 120.0f, e);
      txt_desenhar_alpha(l, JG_X + JG_W - (float)l.w, y, e);
      txt_desenhar_alpha(m, JG_X + (JG_W - (float)m.w) * 0.5f, y + 3.0f, e * 0.88f);
      w = va + vb > 0 ? (JG_W - 6.0f) * (float)(va / (va + vb)) : (JG_W - 6.0f) * 0.5f;
      w = fmaxf(8.0f, fminf(w, JG_W - 14.0f));
      gfx_cor((GfxRect){ JG_X, y + 38.0f, w, 8.0f }, 0.5f, COR(ca) * e);
      gfx_cor((GfxRect){ JG_X + w + 6.0f, y + 38.0f, JG_W - 6.0f - w, 8.0f }, 0.5f, COR(cb) * e);
    }
  } else if (jgAba == JA_TABELA) {
    int n = jgNTab, gols = !strcmp(jgEv.modalidade, "soccer"), top = 0, v = n > 9 ? 9 : n, meu = 0, nums = jgOculto() ? 0 : 3;   // placar oculto: so posicao e clube
    for (i = 0; i < n; i++) { const EspClassif *c = esportes_classificacao_item(jgTab[i]); if (!strcmp(c->id, A->id) || !strcmp(c->id, B->id)) { meu = i; break; } }
    top = meu > 4 ? meu - 4 : 0; if (top > n - v) top = n - v;
    tx(txt_papel_vod(17, 600), jgEv.liga, NV_C_GLASS_FG_88, JG_X + 92.0f, 190.0f, 300.0f, e);
    { static const char *const C[2][3] = { { "J", "V", "D" }, { "J", "SG", "Pts" } }; const float cx[3] = { 1700.0f + CL_DX, 1764.0f + CL_DX, 1828.0f + CL_DX };
      for (i = 0; i < nums; i++) { TxtLinha l = txt_linha_bruta(txt_papel_vod(17, 600), i18n(C[gols][i]), 255, 255, 255, 255); txt_desenhar_alpha(l, cx[i] - (float)l.w, 190.0f, e * 0.88f); }
      for (i = 0; i < v; i++) {
        const EspClassif *c = esportes_classificacao_item(jgTab[top + i]); float y = 224.0f + 70.0f * (float)i; char num[3][16]; EspParticipante p;
        if (!strcmp(c->id, A->id) || !strcmp(c->id, B->id)) gfx_cor((GfxRect){ JG_X, y, JG_W, 62.0f }, 16.0f / 62.0f, 1, 1, 1, 0.12f * e);
        snprintf(t, sizeof t, "%d", c->pos > 0 ? c->pos : top + i + 1);
        tx(txt_papel_vod(20, 600), t, NV_C_GLASS_FG_88, JG_X + 14.0f, y + 18.0f, 40.0f, e);
        memset(&p, 0, sizeof p); snprintf(p.logo, sizeof p.logo, "%s", c->logo); snprintf(p.sigla, sizeof p.sigla, "%s", c->sigla);
        jgEscudo(&p, JG_X + 48.0f, y + 14.0f, 34.0f, e);
        tx(txt_papel_vod(21, 700), c->curto[0] ? c->curto : c->nome, NV_C_TEXT_PRIMARY, JG_X + 92.0f, y + 17.0f, 300.0f, e);
        snprintf(num[0], 16, "%d", c->jogos);
        if (!gols) { snprintf(num[1], 16, "%d", c->vitorias); snprintf(num[2], 16, "%d", c->derrotas); }
        else { snprintf(num[1], 16, "%s%d", c->saldo > 0 ? "+" : c->saldo < 0 ? "\xe2\x88\x92" : "", abs(c->saldo)); snprintf(num[2], 16, "%d", c->pontos); }
        for (int k = 0; k < nums; k++) { TxtLinha l = txt_linha(txt_papel_vod(k == 2 ? 21 : 20, k == 2 ? 700 : 500), num[k], 255, 255, 255, 255); txt_desenhar_alpha(l, cx[k] - (float)l.w, y + (62.0f - (float)l.h) * 0.5f, e * (k == 2 ? 1.0f : 0.88f)); }
      } }
  } else if (jgAba == JA_OUTROS) {
    int v = jgNOutros > 5 ? 5 : jgNOutros, juntos = jtQuantos();
    if (jgFoco >= 0 && jgFoco < jgNOutros) { if (jgFoco < jgTopo) jgTopo = jgFoco; if (jgFoco >= jgTopo + v) jgTopo = jgFoco - v + 1; }
    tx(txt_papel_vod(17, 600), i18n("Outros jogos agora"), NV_C_GLASS_FG_66, JG_X, 181.0f, JG_W, e);
    for (i = 0; i < v; i++) {
      int k = jgTopo + i; const EspEvento *g = &jgOutro[k]; float y = 212.0f + 112.0f * (float)i, f = jgFocoItem(k); GuiaListaCanal c;
      fundoLinha((GfxRect){ JG_X, y, JG_W, 104.0f }, 20.0f, 0.05f, f, e);
      jgEscudoTom(&g->participantes[0], JG_X + 20.0f, y + 30.0f, 44.0f, e, tomFoco(f));
      if (jgOculto()) snprintf(t, sizeof t, "\xc3\x97"); else snprintf(t, sizeof t, "%s \xe2\x80\x93 %s", g->participantes[0].pontos, g->participantes[1].pontos);
      { TxtLinha l = txt_linha(txt_papel_vod(24, 700), t, 255, 255, 255, 255); float z = tomFoco(f), larg = fmaxf(76.0f, (float)l.w);
        txt_desenhar_tom(l, JG_X + 74.0f + (larg - (float)l.w) * 0.5f, y + (104.0f - (float)l.h) * 0.5f, z, z, z, e);
        jgEscudoTom(&g->participantes[1], JG_X + 84.0f + larg, y + 30.0f, 44.0f, e, z);
        snprintf(t, sizeof t, "%s \xc3\x97 %s", jgNome(&g->participantes[0]), jgNome(&g->participantes[1]));
        txFoco(txt_papel_vod(21, 700), t, f, 0.98f, JG_X + 148.0f + larg, y + 26.0f, JG_W - 168.0f - larg, e);
        snprintf(t, sizeof t, "%s, %s", g->detalhe[0] ? g->detalhe : i18n("Ao vivo"), jgOutroCanal[k] >= 0 && guia_lista_canal(jgOutroCanal[k], &c) ? c.nome : jgCursor < 0 ? i18n("sem canal seu") : i18n("procurando o canal"));
        txFoco(txt_papel_vod(18, 500), t, f, 0.88f, JG_X + 148.0f + larg, y + 56.0f, JG_W - 168.0f - larg, e); }
      jgAlvo(JG_X, y, JG_W, 104.0f, k);
    }
    { float x = JG_X, y = 212.0f + 112.0f * (float)v + 8.0f; int b = jgNOutros;
      if (juntos > 1) { snprintf(t, sizeof t, i18n("Ver os %d juntos"), juntos); x += jgBotao(b++, x, y, "aj_layout-grid", t, e); }
      jgBotao(b, x, y, "aj_bell", i18n("Quando sair gol"), e); }
  } else {
    int v = jgNIdx > 7 ? 7 : jgNIdx; float y = 185.0f;
    if (jgFoco >= 0 && jgFoco < jgNIdx) { if (jgFoco < jgTopo) jgTopo = jgFoco; if (jgFoco >= jgTopo + v) jgTopo = jgFoco - v + 1; }
    if (jgTopo > jgNIdx - v) jgTopo = jgNIdx - v;
    for (i = 0; i < v; i++, y += 72.0f) {
      int k = jgTopo + i, fica = jgFicam >> i & 1u; const EspLance *l = esportes_lance(jgIdx[k]); float f = jgFocoItem(k), v2 = viraTinta(f), g = gfx_opacidade_grupo;
      if (fica && jgSemAlvo) continue;
      if (fica) gfx_opacidade_grupo = jgFicamA;
      fundoLinha((GfxRect){ JG_X, y, JG_W, 64.0f }, 16.0f, 0.0f, f, e);
      { float c1 = anim_mistura(1.0f, tinta(), v2); gfx_cor((GfxRect){ JG_X + 12.0f, y + 10.0f, 44.0f, 44.0f }, 13.0f / 44.0f, c1, c1, c1, anim_mistura(0.08f, 1.0f, v2) * e); }
      { float q = anim_mistura(1.0f, 1.0f - tinta(), v2); gfx_icone((GfxRect){ JG_X + 23.0f, y + 21.0f, 22.0f, 22.0f }, jgIcone(l), q, q, q, e); }
      snprintf(t, sizeof t, "%s%s%s", l->tempo, l->tempo[0] ? "  " : "", l->titulo);
      txFoco(txt_papel_vod(21, f > 0.5f ? 700 : 600), t, f, 0.98f, JG_X + 72.0f, y + 9.0f, JG_W - 90.0f, e);
      txFoco(txt_papel_vod(17, 500), jgRevendo == jgIdx[k] ? i18n("Revendo") : l->texto, f, 0.88f, JG_X + 72.0f, y + 36.0f, JG_W - 90.0f, e);
      jgAlvo(JG_X, y, JG_W, 64.0f, k);
      gfx_opacidade_grupo = g;
    }
    if (!v) { tx(txt_papel_vod(21, 500), i18n("Nenhum gol até agora"), NV_C_GLASS_FG_88, JG_X, y + 18.0f, JG_W, e); y += 72.0f; }
    { float x = JG_X; int q = jgFiltra(); if (q) x += jgBotao(jgNIdx, x, y + 14.0f, jgSoGols ? "aj_list" : "aj_circle-dot", jgSoGols ? i18n("Todos os lances") : i18n("Só gols"), e);
      if (jgRevendo >= 0) jgBotao(jgNIdx + q, x, y + 14.0f, "aj_radio", i18n("Voltar ao vivo"), e); }
  }
}
// Painel do jogo e varios juntos sao a mesma folha: trocar de um para o outro muda
// a altura, o conteudo funde e a vitrine escurece a tela aos poucos.
static float jgAlt; static int jgAltAba = -1;
// O que a folha mostra (aba, filtro e placar) e o que acabou de sair.
typedef struct { int aba, foco, soGols, mostra, topo, n, idx[ESP_MAX_LANCES]; } JgVista;
static JgVista jgVisto = { .aba = -1 }, jgAntes;
static float jgAbaMs = 1000.0f;   // tempo desde a troca de conteudo
static void jgVistaPegar(JgVista *v) {
  v->aba = jgAba; v->foco = jgFoco; v->soGols = jgSoGols; v->mostra = jgMostra; v->topo = jgTopo; v->n = jgNIdx;
  memcpy(v->idx, jgIdx, sizeof v->idx);
}
static void jgVistaPor(const JgVista *v) {
  jgAba = v->aba; jgFoco = v->foco; jgSoGols = v->soGols; jgMostra = v->mostra; jgTopo = v->topo; jgNIdx = v->n;
  memcpy(jgIdx, v->idx, sizeof jgIdx);
}
static float jtK, jtTrocaMs = 1000.0f;   // 0 painel, 1 varios juntos; tempo desde a troca
static float jogoAltura(float a) {
  float h = (modo ? modo : saiModo) == M_JUNTOS ? 455.0f : jgAltura();
  // Trocar de aba (ou para os jogos juntos) muda so a altura, na mesma folha.
  // Crescendo, ela sai na hora; encolhendo, o texto antigo apaga antes de a
  // caixa chegar nele.
  if (jgAltAba < 0 || a < 0.05f || ajustes_animacoes_reduzidas()) jgAlt = h;
  else if (h >= jgAlt || (jgAbaMs >= 60.0f && jtTrocaMs >= 60.0f)) jgAlt += (h - jgAlt) * anim_fracao_quadro(h > jgAlt ? 0.25f : 0.18f);
  jgAltAba = jgAba;
  return jgAlt;
}
static int jogoFolha(float a, float alto) {
  float e = anim_saida(a);
  GfxRect r = folhaDireita(folhaCurva(a), alto);
  folha(r, deCapsula() || paraCapsula() ? 1.0f : 1.0f - (1.0f - e) * (1.0f - e)); gfx_recorte(r.x, r.y, r.w, r.h);
  return folhaEscalar(r);
}
static void jogoConteudo(float a, float k) {
  static const char *const R[JA_N] = { "Lances", "Números", "Tabela", "Outros" };
  float e = anim_saida(a);
  char t[220]; int i;
  const EspParticipante *A = &jgEv.participantes[0], *B = &jgEv.participantes[1];
  if (jgEv.estado == 0 || jgOculto()) snprintf(t, sizeof t, "%s \xc3\x97 %s", jgNome(A), jgNome(B));
  else snprintf(t, sizeof t, "%s %s \xe2\x80\x93 %s %s", jgNome(A), A->pontos[0] ? A->pontos : "0", B->pontos[0] ? B->pontos : "0", jgNome(B));
  // Nome comprido nao cabe ao lado da hora: ficam as siglas, e o placar inteiro.
  if (txt_largura(txt_papel_vod(28, 700), t) > 410 && A->sigla[0] && B->sigla[0]) {
    if (jgEv.estado == 0 || jgOculto()) snprintf(t, sizeof t, "%s \xc3\x97 %s", A->sigla, B->sigla);
    else snprintf(t, sizeof t, "%s %s \xe2\x80\x93 %s %s", A->sigla, A->pontos[0] ? A->pontos : "0", B->pontos[0] ? B->pontos : "0", B->sigla);
  }
  float og = gfx_opacidade_grupo, ke = folhaEntra(a) * k;
  cabecalhoDir(t, e, ke);
  gfx_opacidade_grupo = og * ke;
  { float x = JG_X;
    for (i = 0; i < JA_N; i++) {
      float f = foco_vivo(&donoJgAba, i, jgAba == i && jgFoco < 0), s = foco_vivo(&donoJgSel, i, jgAba == i); const char *r = i18n(R[i]);
      float w = 40.0f + (float)txt_largura(txt_papel_vod(20, 700), r); GfxRect q = { x, 117.0f, w, 48.0f };
      fundoLinha(q, 24.0f, anim_mistura(0.08f, 0.20f, s), f, e);
      { TxtLinha l = txt_linha(txt_papel_vod(20, f > 0.5f ? 700 : 600), r, 255, 255, 255, 255); float k = tomFoco(f);
        txt_desenhar_tom(l, x + (w - (float)l.w) * 0.5f, 117.0f + (48.0f - (float)l.h) * 0.5f, k, k, k, e * anim_mistura(0.88f, 1.0f, s)); }
      ponteiro_alvo(q.x, q.y, q.w, q.h, NULL, jgFocarAba, i, 0);
      x += w + 8.0f;
    } }
  // Trocar de aba ou de filtro: o antigo sai em 80 ms e o novo entra em 160
  // (MOVIMENTO 5), enquanto a folha muda de altura.
  { float sai = anim_clamp(1.0f - jgAbaMs / 80.0f, 0.0f, 1.0f), entra = anim_suave((jgAbaMs - 40.0f) / 110.0f);
    jgFicam = 0; jgFicamA = og * ke;
    if (entra < 1.0f && jgAntes.aba == JA_LANCES && jgAba == JA_LANCES && !jgOculto())
      for (i = 0; i < 7 && jgTopo + i < jgNIdx && jgAntes.topo + i < jgAntes.n; i++)
        if (jgAntes.idx[jgAntes.topo + i] == jgIdx[jgTopo + i]) jgFicam |= 1u << i;
    if (sai > 0.0f) {
      static JgVista agora;
      jgVistaPegar(&agora); jgVistaPor(&jgAntes); jgSemAlvo = 1;
      gfx_opacidade_grupo = og * ke * sai;
      jgCorpo(e);
      jgVistaPor(&agora); jgSemAlvo = 0;
    }
    gfx_opacidade_grupo = og * ke * entra;
    jgCorpo(e); jgFicam = 0; }
  gfx_opacidade_grupo = og;
}
static void jtFocar(int i, int b) { (void)b; if (modo == M_JUNTOS) jtFoco = i; }
static void jtClicar(int i, int b) { jtFocar(i, b); if (modo == M_JUNTOS) jtOk(); }
static void juntosVitrine(float e) {
  int o[JG_OUTROS], n = jtOrdem(o), k; char t[260];
  gfx_cor((GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, 0.0f, GFX_TOK_RGB(NV_C_HOME21_C_080B12A6), 0.86f * e);
  // Vitrine: os jogos, qual esta na tela e em quais a TV fica de olho.
  // O cartao tem a altura das linhas e encosta no titulo: com um jogo so ele
  // nao sobra vazio.
  int linhas = n + 1 > 4 ? 4 : n + 1;
  float h = 73.0f + 128.0f * (float)linhas, topo = 735.0f - h;
  gfx_cor((GfxRect){ 96.0f, topo, 1040.0f, h }, 28.0f / h, COR(NV_C_HOME21_C_131417) * e);
  for (k = 0; k < linhas; k++) {
    const EspEvento *g = k ? &jgOutro[o[k - 1]] : &jgEv; float y = topo + 45.0f + 128.0f * (float)k; GuiaListaCanal c; const char *s; TxtLinha l;
    gfx_cor((GfxRect){ 136.0f, y, 960.0f, 112.0f }, 22.0f / 112.0f, 1, 1, 1, 0.05f * e);
    jgEscudo(&g->participantes[0], 164.0f, y + 28.0f, 56.0f, e); jgEscudo(&g->participantes[1], 232.0f, y + 28.0f, 56.0f, e);
    if (jgOculto()) snprintf(t, sizeof t, "%s \xc3\x97 %s", jgNome(&g->participantes[0]), jgNome(&g->participantes[1]));
    else snprintf(t, sizeof t, "%s %s \xe2\x80\x93 %s %s", jgNome(&g->participantes[0]), g->participantes[0].pontos, g->participantes[1].pontos, jgNome(&g->participantes[1]));
    tx(txt_papel_vod(24, 700), t, NV_C_TEXT_PRIMARY, 312.0f, y + 24.0f, 540.0f, e);
    const char *nc = !k ? player_titulo_canal() : guia_lista_canal(jgOutroCanal[o[k - 1]], &c) ? c.nome : "";
    snprintf(t, sizeof t, "%s%s%s", g->detalhe[0] ? g->detalhe : i18n("Ao vivo"), nc[0] ? ", " : "", nc);   // sem canal, sem virgula solta
    tx(txt_papel_vod(21, 500), t, NV_C_GLASS_FG_88, 312.0f, y + 58.0f, 540.0f, e);
    s = i18n(!k ? "Na tela" : jtGol() == JT_NADA ? "Sem aviso" : "De olho"); l = txt_linha(txt_papel_vod(21, 600), s, 255, 255, 255, 255);
    txt_desenhar_alpha(l, 1068.0f - (float)l.w, y + (112.0f - (float)l.h) * 0.5f, e * 0.9f);
    gfx_icone((GfxRect){ 1032.0f - (float)l.w, y + 44.0f, 24.0f, 24.0f }, !k ? "aj_tv" : jtGol() == JT_NADA ? "aj_bell-off" : "aj_bell", COR(k && jtGol() != JT_NADA ? NV_C_BLUE : NV_C_GLASS_FG) * e);
  }
  { int conta = jtLimite(player_id_canal());
    const char *tit = jtSoAviso ? "Gol nos outros jogos" : conta == 1 ? "Sua conta permite uma transmissão" : "Esta TV mostra um jogo por vez";
    tx(txt_papel_vod(40, 700), i18n(tit), NV_C_TEXT_PRIMARY, 96.0f, 773.0f, 1040.0f, e);
    tx(txt_papel_vod(24, 400), i18n(jtFoco == JT_TROCAR ? "Quando um time seu marcar, a TV troca 2 segundos depois do aviso. Segurar OK volta." : "Fique em um e deixe a TV avisar, ou trocar, quando sair gol nos outros."), NV_C_GLASS_FG_88, 96.0f, 829.0f, 1080.0f, e); }
}
static void juntosConteudo(float a, float k) {
  static const struct { const char *ic, *t, *d; } L[3] = {
    { "aj_bell", "Só avisar", "Aviso de 8 segundos" }, { "aj_shuffle", "Trocar sozinho no gol", "Só dos times que você segue" }, { "aj_bell-off", "Não fazer nada", "Nenhum aviso de gol" } };
  float e = anim_saida(a); int i; char t[260];
  float og = gfx_opacidade_grupo, ke = folhaEntra(a) * k;
  cabecalhoDir(i18n("Jogos ao vivo"), e, ke);
  gfx_opacidade_grupo = og * ke;
  tx(txt_papel_vod(17, 600), i18n("Quando sair gol nos outros"), NV_C_GLASS_FG_66, JG_X, 118.0f, JG_W, e);
  for (i = 0; i < 3; i++) {
    float y = 147.0f + 72.0f * (float)i, f = foco_vivo(&donoJt, i, jtFoco == i), v2 = viraTinta(f), z = tomFoco(f), q = anim_mistura(1.0f, 1.0f - tinta(), v2), c1 = anim_mistura(1.0f, tinta(), v2);
    fundoLinha((GfxRect){ JG_X, y, JG_W, 64.0f }, 16.0f, 0.0f, f, e);
    gfx_cor((GfxRect){ JG_X + 12.0f, y + 10.0f, 44.0f, 44.0f }, 13.0f / 44.0f, c1, c1, c1, anim_mistura(0.08f, 1.0f, v2) * e);
    gfx_icone((GfxRect){ JG_X + 23.0f, y + 21.0f, 22.0f, 22.0f }, L[i].ic, q, q, q, e);
    txFoco(txt_papel_vod(21, f > 0.5f ? 700 : 600), i18n(L[i].t), f, 0.98f, JG_X + 72.0f, y + 9.0f, JG_W - 130.0f, e);
    txFoco(txt_papel_vod(17, 500), i18n(L[i].d), f, 0.88f, JG_X + 72.0f, y + 36.0f, JG_W - 130.0f, e);
    if (jtGol() == i) gfx_icone((GfxRect){ JG_X + JG_W - 44.0f, y + 20.0f, 24.0f, 24.0f }, "aj_check", z, z, z, e);
    ponteiro_alvo(JG_X, y, JG_W, 64.0f, jtFocar, jtClicar, i, 0);
  }
  snprintf(t, sizeof t, i18n("Assistir %s"), jgNome(&jgEv.participantes[0]));
  { float f = foco_vivo(&donoJt, 3, jtFoco == 3), w = 70.0f + (float)txt_largura(txt_papel_vod(20, 700), t), z = tomFoco(f); GfxRect r = { JG_X, 373.0f, w, 52.0f };
    fundoLinha(r, 26.0f, 0.10f, f, e); gfx_icone((GfxRect){ r.x + 20.0f, r.y + 16.0f, 20.0f, 20.0f }, "aj_tv", z, z, z, e);
    txFoco(txt_papel_vod(20, f > 0.5f ? 700 : 600), t, f, 0.95f, r.x + 50.0f, r.y + 13.0f, w, e); ponteiro_alvo(r.x, r.y, r.w, r.h, jtFocar, jtClicar, 3, 0); }
  gfx_opacidade_grupo = og;
}
static void jgPassoFolha(float dt) {
  static int antes;
  int red = ajustes_animacoes_reduzidas();
  float alvo = modo == M_JUNTOS ? 1.0f : 0.0f;
  if (antes != M_JOGO && antes != M_JUNTOS) { jtK = alvo; jtTrocaMs = 1000.0f; jgVisto.aba = -1; }
  else if (antes != modo) jtTrocaMs = 0.0f;
  antes = modo;
  if (modo != M_JOGO && modo != M_JUNTOS) return;
  if (jgVisto.aba < 0 || red) jgAbaMs = 1000.0f;
  else if (jgAba != jgVisto.aba || jgSoGols != jgVisto.soGols || jgMostra != jgVisto.mostra) {   // em sequencia rapida o novo aparece na hora
    jgAntes = jgVisto; jgAbaMs = jgAbaMs < 220.0f ? fmaxf(jgAbaMs, 80.0f) : 0.0f;
  }
  jgVistaPegar(&jgVisto);
  jgAbaMs += dt * 1000.0f;
  jtK = red ? alvo : anim_rampa(jtK, alvo, dt, alvo > jtK ? 200.0f : 140.0f);   // a vitrine; sai mais depressa
  jtTrocaMs += dt * 1000.0f;
}
static void jogoOuJuntosDesenhar(float a) {
  int red = ajustes_animacoes_reduzidas(), junto = (modo ? modo : saiModo) == M_JUNTOS;
  float k = anim_suave(jtK), e = anim_saida(a), alto = jogoAltura(a);
  // Na troca o antigo sai em 80 ms e o novo entra em 160; fechando, fica o que estava.
  float sai = !modo || red ? 0.0f : anim_clamp(1.0f - jtTrocaMs / 80.0f, 0.0f, 1.0f);
  float entra = !modo || red ? 1.0f : anim_suave((jtTrocaMs - 40.0f) / 110.0f);
  if (k > 0.0f) juntosVitrine(e * k);
  int escala = jogoFolha(a, alto);
  cabHoraCheia = deCapsula() || paraCapsula();
  // O ativo desenha por ultimo: e dele o ponteiro.
  if (sai > 0.0f) { if (junto) jogoConteudo(a, sai); else juntosConteudo(a, sai); }
  if (junto) juntosConteudo(a, entra); else jogoConteudo(a, entra);
  cabHoraCheia = 0;
  if (escala) gfx_sem_transformar();
  gfx_sem_recorte();
}
