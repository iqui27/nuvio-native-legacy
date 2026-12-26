// O JOGO QUE O CANAL ESTA PASSANDO (Fluxo 05, E-25, E-27, E-28, E-30 a E-32): a folha
// que nasce da capsula do relogio com Lances, Numeros, Tabela e Outros. O video segue
// inteiro e com som. Consulta a ESPN de 30 em 30 s so com a folha aberta; achar o jogo
// do canal usa a agenda ja guardada e a grade. Incluido por canallista.c.
#define JG_X     1260.0f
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
  if (modo == M_JOGO || (Uint32)(agora - jgDesde) < 5000u) return;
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
      if (!jgTentou++) esportes_pedir_eventos(jgModalidade(m), &l, 0);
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
  if (!e || e->estado != 1 || e->nParticipantes != 2 || !strcmp(e->id, jgEv.id)) return 0;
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
static int jgItens(void) {
  if (jgVazia()) return 1;
  return jgAba == JA_LANCES ? jgNIdx + jgFiltra() + (jgRevendo >= 0) : jgAba == JA_OUTROS ? jgNOutros : 0;
}
static void jgPassoAberta(Uint32 agora) {
  esportes_passo();
  jgPedir(agora, 0);
  if (jgRev != esportes_revisao()) { jgRev = esportes_revisao(); jgCada(jgIgual, NULL); jgCada(jgJunta, NULL); if (jgCursor < 0) jgCursor = 0; }
  jgCanais(); jgLances();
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

// --- teclas ------------------------------------------------------------------------------
static void jgIrAba(int a) { if (a >= 0 && a < JA_N && a != jgAba) { jgAba = a; jgTopo = 0; jgFoco = -1; } }
static void jgAoVivo(void) { player_canal_rever(0); jgRevendo = -1; }
static void jgOk(void) {
  if (jgFoco < 0) { if (jgItens()) jgFoco = 0; return; }
  if (jgVazia()) { if (jgOculto() && jgAba < JA_TABELA) jgMostra = 1; else jgPedir(SDL_GetTicks(), 1); jgFoco = -1; return; }
  if (jgAba == JA_OUTROS) {
    int c = jgOutroCanal[jgFoco];
    if (c < 0) { player_toast(i18n("Nenhum canal seu está passando este jogo"), 2600); return; }
    if (guia_lista_item(c, &pedido.item)) pedir(CL_P_FICAR, 1);
    canallista_fechar(); return;
  }
  if (jgAba != JA_LANCES) return;
  if (jgFoco == jgNIdx && jgFiltra()) { jgSoGols = !jgSoGols; jgLances(); jgFoco = jgNIdx; jgTopo = 0; return; }
  if (jgFoco >= jgNIdx) { jgAoVivo(); jgFoco = -1; return; }
  { const EspLance *l = esportes_lance(jgIdx[jgFoco]);
    int atras = l->hora ? (int)(time(NULL) - l->hora) + 20 - JG_LUGAR : 0;
    if (atras > 0 && player_canal_rever(atras)) jgRevendo = jgIdx[jgFoco];
    else player_toast(i18n("Esta TV não guardou este trecho do canal"), 2600); }
}
static int jgTecla(SDL_Keycode k, int repete) {
  int n = jgItens();
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (jgFoco >= 0 && jgAba == JA_LANCES && !jgVazia() && jgFoco >= jgNIdx) { if (jgFoco + d >= jgNIdx && jgFoco + d < n) jgFoco += d; }
    else jgIrAba(jgAba + d);
    return 1;
  }
  if (k == SDLK_DOWN) { if (jgFoco >= jgNIdx && jgAba == JA_LANCES && !jgVazia()) return 1; if (jgFoco + 1 < n) jgFoco++; return 1; }
  if (k == SDLK_UP) { if (jgAba == JA_LANCES && !jgVazia() && jgFoco > jgNIdx) jgFoco = jgNIdx; if (jgFoco >= 0) jgFoco--; return 1; }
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
    default: return 212.0f + 112.0f * (float)(jgNOutros > 6 ? 6 : jgNOutros) + 14.0f;
  }
}
static void jgEscudo(const EspParticipante *p, float x, float y, float l, float a) {
  GLuint t = p->logo[0] ? tex_obter_larg(p->logo, l) : 0;
  if (t) gfx_arte_cover((GfxRect){ x, y, l, l }, t, 1.0f, 0.0f, 0, a);
  else { TxtLinha s = txt_linha_corta_bruta(txt_papel_vod(17, 600), p->sigla[0] ? p->sigla : p->nome, 255, 255, 255, 255, l); txt_desenhar_alpha(s, x + (l - (float)s.w) * 0.5f, y + (l - (float)s.h) * 0.5f, a * 0.9f); }
}
static void jgFocarAba(int i, int b) { (void)b; if (modo == M_JOGO) { jgIrAba(i); jgFoco = -1; } }
static void jgFocarItem(int i, int b) { (void)b; if (modo == M_JOGO && i < jgItens()) jgFoco = i; }
static void jgClicar(int i, int b) { jgFocarItem(i, b); if (modo == M_JOGO) jgOk(); }
static float jgBotao(int i, float x, float y, const char *ic, const char *rot, float a) {
  float f = jgFoco == i ? 1.0f : 0.0f, w = 40.0f + 30.0f + (float)txt_largura(txt_papel_vod(20, f > 0.5f ? 700 : 600), rot), t = f > 0.5f ? tinta() : 0.95f;
  GfxRect r = { x, y, w, 52.0f };
  fundoLinha(r, 26.0f, 0.10f, f, a);
  gfx_icone((GfxRect){ x + 20.0f, y + 16.0f, 20.0f, 20.0f }, ic, t, t, t, a);
  txFoco(txt_papel_vod(20, f > 0.5f ? 700 : 600), rot, f, 0.95f, x + 50.0f, y + 13.0f, w, a);
  ponteiro_alvo(x, y, w, 52.0f, jgFocarItem, jgClicar, i, 0);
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
static void jogoDesenhar(float a) {
  static float alt; static int altAba = -1;
  static const char *const R[JA_N] = { "Lances", "Números", "Tabela", "Outros" };
  float e = anim_saida(a), h = jgAltura(), hc;
  char t[220]; int i;
  const EspParticipante *A = &jgEv.participantes[0], *B = &jgEv.participantes[1];
  // Trocar de aba muda so a altura, na mesma folha.
  if (altAba < 0 || a < 0.05f || ajustes_animacoes_reduzidas()) alt = h; else alt += (h - alt) * 0.18f;
  altAba = jgAba;
  hc = anim_mistura(REL_H, alt, e);
  { float w = anim_mistura(REL_W, 640.0f, e); GfxRect r = { 1872.0f - w, 31.0f, w, hc };
    folha(r, 1.0f - (1.0f - e) * (1.0f - e)); gfx_recorte(r.x, r.y, r.w, r.h); }
  if (jgEv.estado == 0 || jgOculto()) snprintf(t, sizeof t, "%s \xc3\x97 %s", jgNome(A), jgNome(B));
  else snprintf(t, sizeof t, "%s %s \xe2\x80\x93 %s %s", jgNome(A), A->pontos[0] ? A->pontos : "0", B->pontos[0] ? B->pontos : "0", jgNome(B));
  cabecalhoDir(t, e);
  { float x = JG_X;
    for (i = 0; i < JA_N; i++) {
      float f = jgAba == i && jgFoco < 0 ? 1.0f : 0.0f; const char *r = i18n(R[i]);
      float w = 40.0f + (float)txt_largura(txt_papel_vod(20, 700), r); GfxRect q = { x, 117.0f, w, 48.0f };
      fundoLinha(q, 24.0f, jgAba == i ? 0.20f : 0.08f, f, e);
      { TxtLinha l = txt_linha(txt_papel_vod(20, f > 0.5f ? 700 : 600), r, 255, 255, 255, 255); float k = f > 0.5f ? tinta() : 0.95f;
        txt_desenhar_tom(l, x + (w - (float)l.w) * 0.5f, 117.0f + (48.0f - (float)l.h) * 0.5f, k, k, k, e * (jgAba == i ? 1.0f : 0.88f)); }
      ponteiro_alvo(q.x, q.y, q.w, q.h, NULL, jgFocarAba, i, 0);
      x += w + 8.0f;
    } }
  if (jgVazia()) { jgMensagem(e); gfx_sem_recorte(); return; }
  if (jgAba == JA_NUMEROS) {
    int n = jgNNum; unsigned ca = jgCor(A, 0x3D6BFFFFu), cb = jgCor(B, 0xF25C5CFFu);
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
    int n = jgNTab, gols = !strcmp(jgEv.modalidade, "soccer"), top = 0, v = n > 9 ? 9 : n, meu = 0;
    for (i = 0; i < n; i++) { const EspClassif *c = esportes_classificacao_item(jgTab[i]); if (!strcmp(c->id, A->id) || !strcmp(c->id, B->id)) { meu = i; break; } }
    top = meu > 4 ? meu - 4 : 0; if (top > n - v) top = n - v;
    tx(txt_papel_vod(17, 600), jgEv.liga, NV_C_GLASS_FG_88, JG_X + 92.0f, 190.0f, 300.0f, e);
    { static const char *const C[2][3] = { { "J", "V", "D" }, { "J", "SG", "Pts" } }; const float cx[3] = { 1700.0f, 1764.0f, 1828.0f };
      for (i = 0; i < 3; i++) { TxtLinha l = txt_linha(txt_papel_vod(17, 600), i18n(C[gols][i]), 255, 255, 255, 255); txt_desenhar_alpha(l, cx[i] - (float)l.w, 190.0f, e * 0.88f); }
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
        for (int k = 0; k < 3; k++) { TxtLinha l = txt_linha(txt_papel_vod(k == 2 ? 21 : 20, k == 2 ? 700 : 500), num[k], 255, 255, 255, 255); txt_desenhar_alpha(l, cx[k] - (float)l.w, y + (62.0f - (float)l.h) * 0.5f, e * (k == 2 ? 1.0f : 0.88f)); }
      } }
  } else if (jgAba == JA_OUTROS) {
    int v = jgNOutros > 6 ? 6 : jgNOutros;
    if (jgFoco >= 0) { if (jgFoco < jgTopo) jgTopo = jgFoco; if (jgFoco >= jgTopo + v) jgTopo = jgFoco - v + 1; }
    tx(txt_papel_vod(17, 600), i18n("Outros jogos agora"), NV_C_GLASS_FG_66, JG_X, 181.0f, JG_W, e);
    for (i = 0; i < v; i++) {
      int k = jgTopo + i; const EspEvento *g = &jgOutro[k]; float y = 212.0f + 112.0f * (float)i, f = jgFoco == k ? 1.0f : 0.0f; GuiaListaCanal c;
      fundoLinha((GfxRect){ JG_X, y, JG_W, 104.0f }, 20.0f, 0.05f, f, e);
      jgEscudo(&g->participantes[0], JG_X + 20.0f, y + 30.0f, 44.0f, e);
      if (jgOculto()) snprintf(t, sizeof t, "\xc3\x97"); else snprintf(t, sizeof t, "%s \xe2\x80\x93 %s", g->participantes[0].pontos, g->participantes[1].pontos);
      { TxtLinha l = txt_linha(txt_papel_vod(24, 700), t, 255, 255, 255, 255); float z = f > 0.5f ? tinta() : 0.95f, larg = fmaxf(76.0f, (float)l.w);
        txt_desenhar_tom(l, JG_X + 74.0f + (larg - (float)l.w) * 0.5f, y + (104.0f - (float)l.h) * 0.5f, z, z, z, e);
        jgEscudo(&g->participantes[1], JG_X + 84.0f + larg, y + 30.0f, 44.0f, e);
        snprintf(t, sizeof t, "%s \xc3\x97 %s", jgNome(&g->participantes[0]), jgNome(&g->participantes[1]));
        txFoco(txt_papel_vod(21, 700), t, f, 0.98f, JG_X + 148.0f + larg, y + 26.0f, JG_W - 168.0f - larg, e);
        snprintf(t, sizeof t, "%s, %s", g->detalhe[0] ? g->detalhe : i18n("Ao vivo"), jgOutroCanal[k] >= 0 && guia_lista_canal(jgOutroCanal[k], &c) ? c.nome : jgCursor < 0 ? i18n("sem canal seu") : i18n("procurando o canal"));
        txFoco(txt_papel_vod(18, 500), t, f, 0.88f, JG_X + 148.0f + larg, y + 56.0f, JG_W - 168.0f - larg, e); }
      ponteiro_alvo(JG_X, y, JG_W, 104.0f, jgFocarItem, jgClicar, k, 0);
    }
  } else {
    int v = jgNIdx > 7 ? 7 : jgNIdx; float y = 185.0f;
    if (jgFoco >= 0 && jgFoco < jgNIdx) { if (jgFoco < jgTopo) jgTopo = jgFoco; if (jgFoco >= jgTopo + v) jgTopo = jgFoco - v + 1; }
    if (jgTopo > jgNIdx - v) jgTopo = jgNIdx - v;
    for (i = 0; i < v; i++, y += 72.0f) {
      int k = jgTopo + i; const EspLance *l = esportes_lance(jgIdx[k]); float f = jgFoco == k ? 1.0f : 0.0f, z = f > 0.5f ? tinta() : 0.95f;
      fundoLinha((GfxRect){ JG_X, y, JG_W, 64.0f }, 16.0f, 0.0f, f, e);
      gfx_cor((GfxRect){ JG_X + 12.0f, y + 10.0f, 44.0f, 44.0f }, 13.0f / 44.0f, f > 0.5f ? z : 1, f > 0.5f ? z : 1, f > 0.5f ? z : 1, (f > 0.5f ? 1.0f : 0.08f) * e);
      { float q = f > 0.5f ? 1.0f - z : 1.0f; gfx_icone((GfxRect){ JG_X + 23.0f, y + 21.0f, 22.0f, 22.0f }, jgIcone(l), q, q, q, e); }
      snprintf(t, sizeof t, "%s%s%s", l->tempo, l->tempo[0] ? "  " : "", l->titulo);
      txFoco(txt_papel_vod(21, f > 0.5f ? 700 : 600), t, f, 0.98f, JG_X + 72.0f, y + 9.0f, JG_W - 90.0f, e);
      txFoco(txt_papel_vod(17, 500), jgRevendo == jgIdx[k] ? i18n("Revendo") : l->texto, f, 0.88f, JG_X + 72.0f, y + 36.0f, JG_W - 90.0f, e);
      ponteiro_alvo(JG_X, y, JG_W, 64.0f, jgFocarItem, jgClicar, k, 0);
    }
    if (!v) { tx(txt_papel_vod(21, 500), i18n("Nenhum gol até agora"), NV_C_GLASS_FG_88, JG_X, y + 18.0f, JG_W, e); y += 72.0f; }
    { float x = JG_X; int q = jgFiltra(); if (q) x += jgBotao(jgNIdx, x, y + 14.0f, jgSoGols ? "aj_list" : "aj_circle-dot", jgSoGols ? i18n("Todos os lances") : i18n("Só gols"), e);
      if (jgRevendo >= 0) jgBotao(jgNIdx + q, x, y + 14.0f, "aj_radio", i18n("Voltar ao vivo"), e); }
  }
  gfx_sem_recorte();
}
