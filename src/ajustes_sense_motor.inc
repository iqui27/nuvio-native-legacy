// PERGUNTE AO SENSE, o que ele entende. Tudo nesta TV: a frase nao sai daqui e nao vai para
// o registro. Uma frase vira (1) uma medida da TV, (2) um problema com os ajustes que o
// resolvem, ou (3) um ajuste, que muda na hora quando o pedido e claro e sempre volta em
// Desfazer. Duvida nunca muda nada: mostra as opcoes.
enum { SE_NADA = 0, SE_AJUSTE, SE_LISTA, SE_TV };
enum { SV_NADA = 0, SV_LIGAR, SV_DESLIGAR, SV_MAIS, SV_MENOS, SV_ONDE };
enum { SC_4K = 0, SC_HDR, SC_DV, SC_HEVC, SC_AV1, SC_TRUEHD, SC_DTS, SC_DTSHD, SC_N, SC_TODAS = SC_N };
enum { SE_OPS = 5 };
typedef struct {
  int tipo, op, antes, depois, feito;   // feito: 1 mudou, 2 ja estava assim, 3 nao pode mudar por aqui
  int cap, ops[SE_OPS], n, receita;
} SeResp;
static SeResp seR;
static int seSeco;   // so entender: seAgir diz o que faria e nao muda nada
static int seLivre(void) { return !edPerfil && !SEGURO && !perfil_infantil_ativo() && !perfil_ajustes_travados(perfis_ativo()); }

static const struct { const char *nome, *pal; int op; } SE_CAPS[SC_N] = {
  { "4K", "4k uhd ultra_hd 2160p", AJ_QUALIDADE }, { "HDR", "hdr hdr10", AJ_FONTE_HDR }, { "Dolby Vision", "dolby_vision dv", AJ_FONTE_HDR },
  { "HEVC", "hevc h265 x265 h_265", AJ_QUALIDADE }, { "AV1", "av1", AJ_QUALIDADE }, { "Dolby TrueHD", "truehd true_hd atmos", AJ_ATMOS },
  { "DTS", "dts", AJ_DTS_AC3 }, { "DTS-HD", "dts_hd dtshd dts_x", AJ_DTS_AC3 },
};
// Um problema dito do jeito que se fala: `a` e `b` precisam aparecer (b vazio = so a).
static const struct { const char *a, *b, *tit, *txt; int ops[SE_OPS]; } SE_RECEITAS[] = {
  { "trav* engasg* buffer* stutter* congel* picot* entrecort* freez* corta* para_toda_hora", "", "Quando o vídeo trava",
    "Quase sempre a fonte é pesada demais para a internet do momento. Baixe o teto e o Nuvio escolhe fontes mais leves.", { AJ_TAM_MAX, AJ_QUALIDADE, AJ_FONTE_PRIORIDADE, AJ_FONTE_REPOR, AJ_VELOCIDADE } },
  { "voz* dialogo* fala* dialogue* voice* voces", "baix* ouc* ouvir* escut* entend* clar* melhor hear low quiet oigo bajo* alt* aument*", "Vozes mais claras",
    "O modo noite sobe as falas e segura as explosões. Se ainda faltar, normalize o volume.", { AJ_MODO_NOITE, AJ_AUDIO_NORMALIZAR, AJ_DTS_AC3, -1, -1 } },
  { "legenda* subtitle* subtitulo*", "atras* adiant* fora sincron* dessincr* sync delay* cedo tarde", "Legenda fora do tempo",
    "Deixe o Nuvio acertar pelo áudio. Para um ajuste fino, mude o atraso.", { AJ_LEG_SYNC_AUTO, AJ_LEG1_ATRASO, AJ_LEG_FORCADA, -1, -1 } },
  { "legenda* subtitle* subtitulo*", "ler leio enxerg* pequen* miud* grande maior read small bigger leer", "Legenda fácil de ler",
    "Aumente a letra e ponha um fundo ou contorno para ela não sumir na cena.", { AJ_LEG1_TAMANHO, AJ_LEG1_FUNDO, AJ_LEG1_BORDA, AJ_LEG1_COR, AJ_LEG1_POSICAO } },
  { "letra* texto* fonte* text letters", "pequen* miud* maior aument* enxerg* small bigger ler", "Textos maiores no app",
    "Mude o tamanho dos textos ou da interface inteira.", { AJ_ESCALA_TEXTO, AJ_TAMANHO_UI, AJ_TAMANHO_AJUSTES, -1, -1 } },
  { "franquia dados_moveis economiz* gastar consumo internet_limitada data_usage save_data ahorrar", "", "Gastar menos internet",
    "Um teto de tamanho e de resolução é o que mais economiza. Trailers automáticos também pesam.", { AJ_TAM_MAX, AJ_QUALIDADE, AJ_HERO_TRAILER, AJ_DET_TRAILER_AUTO, AJ_CASA_AJUDAR } },
  { "lent* devagar slow* pesad* arrast*", "tv menu* app interface nuvio tela* remote", "Deixar o app mais leve",
    "Menos efeitos e menos animação aliviam TVs mais simples.", { AJ_GPU_EFEITOS, AJ_ANIM, AJ_VIDRO, AJ_NAV_RAPIDA, AJ_QUALIDADE_IMG } },
  { "sem_som sem_audio no_sound sin_sonido mudo nao_tem_som nao_sai_som", "", "Quando não sai som",
    "Algumas TVs não tocam DTS. O Nuvio pode converter para um formato que a sua aceita.", { AJ_DTS_AC3, AJ_DV_AUDIO, AJ_AUDIO_PASSTHROUGH, AJ_AUD_LINGUA, AJ_AUDIO_OFFSET } },
  { "ofusc* ofuscando claro_demais brilho_alto too_bright", "", "Menos brilho à noite",
    "Baixe o brilho dos controles e escolha um fundo escuro.", { AJ_BRILHO_PLAYER, AJ_HDR_UI, AJ_ESMAECER, AJ_FUNDO, -1 } },
};
static const struct { const char *pt; int tipo, k; } SE_SUG[] = {   // por numero: valem em qualquer idioma
  { "O que esta TV aguenta?", SE_TV, SC_TODAS }, { "Minha TV toca Dolby Vision?", SE_TV, SC_DV }, { "O vídeo está travando", SE_LISTA, 0 },
  { "Quero ouvir melhor as vozes", SE_LISTA, 1 }, { "Minha legenda está atrasada", SE_LISTA, 2 }, { "Quero gastar menos internet", SE_LISTA, 5 }, { "O app está lento", SE_LISTA, 6 },
};
enum { SE_NSUG = (int)(sizeof SE_SUG / sizeof *SE_SUG), SE_NREC = (int)(sizeof SE_RECEITAS / sizeof *SE_RECEITAS) };

// Alguma palavra do padrao esta na frase? "lig*" = comeca com; "_" = espaco.
static int seCasa(const char *pal, size_t n, const char *pad, size_t m) {
  int pref = m && pad[m - 1] == '*';
  if (pref) m--;
  return pref ? n >= m && !memcmp(pal, pad, m) : n == m && !memcmp(pal, pad, m);
}
static int seTem(const char *f, const char *pads) {
  const char *p = pads;
  while (*p) {
    size_t m = strcspn(p, " ");
    if (memchr(p, '_', m)) {
      char b[64];
      size_t i;
      for (i = 0; i < m && i + 1 < sizeof b; i++) b[i] = p[i] == '_' ? ' ' : p[i];
      b[i] = 0;
      { const char *q = f; while ((q = strstr(q, b)) != NULL) { if ((q == f || q[-1] == ' ') && (!q[i] || q[i] == ' ')) return 1; q++; } }
    } else {
      const char *w = f;
      while (*w) { size_t n = strcspn(w, " "); if (seCasa(w, n, p, m)) return 1; w += n; if (*w) w++; }
    }
    p += m; if (*p) p++;
  }
  return 0;
}
#define SE_P_LIGAR    "lig* ativ* activ* habilit* enable turn_on encend* prend* mostr* show quero use usar"
#define SE_P_DESLIGAR "deslig* desativ* desactiv* disable turn_off tir* remov* esconde* ocult* hide apag* sem without sin nao_quero para_de stop"
#define SE_P_MAIS     "aument* maior* mais bigger larger increase sub* cresc* agrand* sobe more"
#define SE_P_MENOS    "diminu* menor* menos reduz* smaller decrease baix* abaix* less"
#define SE_P_ONDE     "onde where donde como how o_que_e what_is que_es explic* explain para_que"
#define SE_P_DUVIDA   "sera tem suport* support* toca roda aceita funciona consegue compat* capaz can does aguenta reproduz play plays puede"
#define SE_P_TVTODA   "capacidade* capacidad* o_que_minha_tv o_que_esta_tv o_que_a_tv avali* specs capabilities hardware memoria processador"
#define SE_P_PARADA   "quem qual quais quando quanto quantos who which when o a os as um uma de do da dos das em no na nos nas para pra pro por que com e ou eu me meu minha meus minhas esse essa este esta isso the an of in on to for my is are it this and or i want please favor gostaria queria pode posso voce sense nuvio tv televisao aqui agora muito ajuste ajustes opcao opcoes configuracao el la los las mi un una y en coloc* poe por deix* mud* troc* set make change pon cambi*"
static int seVerbo(const char *f) {
  if (seTem(f, SE_P_DESLIGAR)) return SV_DESLIGAR;
  if (seTem(f, SE_P_ONDE)) return SV_ONDE;
  if (seTem(f, SE_P_MAIS)) return SV_MAIS;
  if (seTem(f, SE_P_MENOS)) return SV_MENOS;
  return seTem(f, SE_P_LIGAR) ? SV_LIGAR : SV_NADA;
}
// 0 nada; 1 mesma raiz; 2 a palavra exata.
static int seRaiz(const char *a, size_t n, const char *b, size_t m) {
  size_t c = 0, menor = n < m ? n : m;
  while (c < menor && a[c] == b[c]) c++;
  if (c == n && c == m) return 2;
  return c >= 4 && c + 1 >= menor && (n > m ? n - m : m - n) <= 3 ? 1 : 0;
}
static int seAcha(const char *texto, const char *w, size_t n) {
  const char *p = texto;
  int r = 0;
  while (*p) { size_t m = strcspn(p, " "); int k = seRaiz(w, n, p, m); if (k > r) r = k; p += m; if (*p) p++; }
  return r;
}
typedef struct { short op; float pt; int tit; } SeCand;   // tit: palavras achadas no nome
static int seNoIdioma(int op) {
  int i;
  for (i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) return visivelSemMaisDep(i, 1) && !foraDestaPlataforma(op);
  return 0;
}
static int seDesligado(const char *s) { return !strcmp(s, "Desligado") || !strcmp(s, "Desligada") || !strcmp(s, "Não") || !strcmp(s, "Nenhum") || !strcmp(s, "Nenhuma") || !strcmp(s, "Ocultar") || !strcmp(s, "Reduzidas") || !strcmp(s, "Mínimos"); }
static int seLigaDesliga(int op) {
  int k;
  if (ehInterruptor(op)) return 1;
  for (k = 0; OPCOES[op].tipo == OP_ESCOLHA && OPCOES[op].valores && k < OPCOES[op].n; k++) if (OPCOES[op].valores[k] && seDesligado(OPCOES[op].valores[k])) return 1;
  return 0;
}
// As melhores opcoes para as palavras da frase; `cobre` = quanto da frase a primeira explica.
static int seProcurar(const char *f, int verbo, SeCand *out, int max, float *cobre) {
  const char *w[12];
  size_t nw[12];
  float peso[12], soma = 0;
  static char nome[AJ_N][200], alias[AJ_N][420];
  static short ops[AJ_N];
  static char visto[AJ_N];
  int i, j, k, n = 0, nops = 0, total = 0;
  const char *p;
  for (p = f; *p && n < 12; ) {
    size_t m = strcspn(p, " ");
    char um[64];
    snprintf(um, sizeof um, "%.*s", (int)(m < 63 ? m : 63), p);
    if (m > 1 && !seTem(um, SE_P_PARADA) && !seTem(um, SE_P_LIGAR) && !seTem(um, SE_P_DESLIGAR) && !seTem(um, SE_P_MAIS) && !seTem(um, SE_P_MENOS) && !seTem(um, SE_P_ONDE) && !seTem(um, SE_P_DUVIDA)) { w[n] = p; nw[n++] = m; }
    p += m; if (*p) p++;
  }
  *cobre = 0;
  if (!n) return 0;
  memset(visto, 0, sizeof visto);
  for (i = 0; i < AJ_N_TELA; i++) {
    int op = TELA[i].op;
    char b[1536];
    if (TELA[i].tipo != IT_OPC || op < 0 || op >= AJ_N || visto[op] || !visivelSemMaisDep(i, 1) || foraDestaPlataforma(op)) continue;
    visto[op] = 1; ops[nops++] = (short)op;
    snprintf(b, sizeof b, "%s %s", rotuloOpcao(op), i18n(rotuloOpcao(op))); uxNormalizar(b, nome[op], sizeof nome[op]);
    snprintf(b, sizeof b, "%s ", uxSinonimos(op));
    if (OPCOES[op].tipo == OP_ESCOLHA && OPCOES[op].valores && OPCOES[op].valores != V_LIGA)
      for (k = 0; k < OPCOES[op].n && k < 8; k++) if (OPCOES[op].valores[k]) { size_t u = strlen(b); snprintf(b + u, sizeof b - u, "%s ", OPCOES[op].valores[k]); }
    uxNormalizar(b, alias[op], sizeof alias[op]);
  }
  for (j = 0; j < n; j++) {   // palavra rara vale mais
    int df = 0;
    for (i = 0; i < nops; i++) df += seAcha(nome[ops[i]], w[j], nw[j]) > 0 || seAcha(alias[ops[i]], w[j], nw[j]) > 0;
    peso[j] = df ? 1.0f + logf((float)nops / (float)df) : 4.5f;   // palavra que nenhum ajuste conhece pesa contra
    soma += peso[j];
  }
  for (i = 0; i < nops; i++) {
    int op = ops[i], tit = 0, palavras = 1;
    float s = 0;
    char ajuda[900] = "";
    for (p = i18n(rotuloOpcao(op)); *p; p++) palavras += *p == ' ';
    for (j = 0; j < n; j++) {
      int a = seAcha(nome[op], w[j], nw[j]), b = a ? 0 : seAcha(alias[op], w[j], nw[j]);
      if (a) { s += peso[j] * (a > 1 ? 12.0f : 10.0f); tit++; }
      else if (b) s += peso[j] * (b > 1 ? 6.5f : 5.0f);
      else {
        if (!ajuda[0] && uxTemPadrao(op)) uxNormalizar(i18n(ajudaOpcao(op)), ajuda, sizeof ajuda);
        if (ajuda[0] && nw[j] > 3 && seAcha(ajuda, w[j], nw[j])) s += peso[j] * 2.0f;
      }
    }
    if (s <= 0) continue;
    s *= 1.0f + 0.60f * (float)tit / (float)palavras;   // o nome curto que casa inteiro passa na frente
    if (op == AJ_QUALIDADE || op == AJ_LEG_LINGUA || op == AJ_AUD_LINGUA || op == AJ_TEMA || op == AJ_HOME_LAYOUT || op == AJ_ANIM) s *= 1.12f;   // dito sem mais nada, e destes que se fala
    if (verbo == SV_LIGAR || verbo == SV_DESLIGAR) s *= seLigaDesliga(op) ? 1.25f : OPCOES[op].tipo == OP_NUMERO || OPCOES[op].tipo == OP_ACAO ? 0.80f : 1;   // liga e desliga pedem o que liga e desliga
    for (k = total < max ? total++ : max; k > 0 && out[k - 1].pt < s; k--) if (k < max) out[k] = out[k - 1];
    if (k < max) out[k] = (SeCand){ (short)op, s, tit };
  }
  if (total) *cobre = out[0].pt / (soma * 12.0f);
  return total;
}
static int seMutavel(int op) {   // o que uma frase pode mudar sozinha
  switch (op) {
    case AJ_PERFIL_INFANTIL: case AJ_PERFIL_PESQ: case AJ_PROVEDORES_ESCOPO: case AJ_FIL_LIMITE: case AJ_ITENS_FILEIRA: case AJ_DIARIO_NUVEM: case AJ_XTREAM_CONEXOES:
    case AJ_IPTV_ATIVA: case AJ_IPTV_CONTA: case AJ_P2P_LIGADO: case AJ_RESOLUCAO: case AJ_LAYOUT_AJUSTES: case AJ_INTERFACE_MODO: case AJ_IDIOMA:
    case AJ_SYNC: case AJ_FAROL: case AJ_FAROL_RECOMENDAR: case AJ_FAROL_LLM_SO_ESTA_TV: case AJ_SENSE_BYOK_PROVEDOR: case AJ_ENVIO_AUTO: case AJ_SOCIAL: case AJ_HIST_CONTA: case AJ_LOG_REDE: case AJ_PERFIL_LIVETV: case AJ_TEX_MB:
    case AJ_REMEMBER_PROFILE: case AJ_AJUSTES_DO_PRINCIPAL: case AJ_ADDONS_PRINCIPAL: case AJ_VAITOCAR:   // perfis e envio de registros
    case AJ_P2P_LIMITE: case AJ_P2P_DESTINO: case AJ_P2P_PRAZO_META: case AJ_CASA_USAR: case AJ_CASA_AJUDAR: return 0;   // P2P, tambem o da casa
  }
  return op >= 0 && (OPCOES[op].tipo == OP_ESCOLHA || OPCOES[op].tipo == OP_NUMERO) && (uxTemPadrao(op) || ajLegendaPrincipal(op)) &&
    ajOpcaoDisponivel(op) && !inativa(op) && !uxDepOculta(op) && !pfBloqueado() && seLivre();
}
static int seValorDito(const char *f, int op) {   // o valor escrito na frase, ou -1
  int k, n = rpN(op), melhor = -1;
  size_t tam = 0;
  char b[160], v[160];
  if (OPCOES[op].tipo == OP_NUMERO) {
    const char *p = f;
    while (*p && !(*p >= '0' && *p <= '9')) p++;
    if (!*p) return -1;
    k = atoi(p);
    if (k < OPCOES[op].min || k > OPCOES[op].max) return -1;
    return k;
  }
  if (ehInterruptor(op)) return -1;
  for (k = 0; k < n; k++) {
    int j;
    for (j = 0; j < 2; j++) {
      if (j) uxValorTexto(op, rpValor(op, k), b, sizeof b); else snprintf(b, sizeof b, "%s", rpCru(op, rpValor(op, k), v, sizeof v));
      if (strchr(b, '(') > b) *strchr(b, '(') = 0;   // "12 horas (AM/PM)"
      uxNormalizar(b, v, sizeof v);
      if (strlen(v) > tam && strlen(v) > 1 && uxContem(f, v)) { tam = strlen(v); melhor = rpValor(op, k); }
    }
  }
  return melhor;
}
static int seNovoValor(const char *f, int op, int verbo) {   // -1 = a frase nao diz para onde
  int dito = seValorDito(f, op), k, n;
  char b[160];
  const Opcao *o = &OPCOES[op];
  if (verbo == SV_ONDE) return -1;
  if (dito >= 0) return dito;
  if (ehInterruptor(op)) return verbo == SV_LIGAR || verbo == SV_MAIS ? 0 : verbo == SV_DESLIGAR || verbo == SV_MENOS ? 1 : -1;
  if (o->tipo == OP_NUMERO && (verbo == SV_MAIS || verbo == SV_MENOS)) {
    int ps = o->passo > 0 ? o->passo : 1, d = (o->max - o->min) / 10 / ps * ps;
    if (d < ps) d = ps;
    return limita(op, uxValorAtual(op) + (verbo == SV_MAIS ? d : -d));
  }
  if (o->tipo != OP_ESCOLHA) return -1;
  n = rpN(op);
  if ((verbo == SV_MAIS || verbo == SV_MENOS) && insTipo(op)) {
    for (k = 0; k < n && rpValor(op, k) != uxValorAtual(op); k++) { }
    k += verbo == SV_MAIS ? 1 : -1;
    return k >= 0 && k < n ? rpValor(op, k) : -1;
  }
  if (verbo == SV_DESLIGAR) { for (k = 0; k < n; k++) if (seDesligado(rpCru(op, rpValor(op, k), b, sizeof b))) return rpValor(op, k); return -1; }
  if (verbo == SV_LIGAR) {   // liga o primeiro modo; quem ja esta ligado fica
    int off = -1;
    for (k = 0; k < n; k++) if (seDesligado(rpCru(op, rpValor(op, k), b, sizeof b))) off = k;
    if (off < 0) return -1;
    if (uxValorAtual(op) != rpValor(op, off)) return uxValorAtual(op);
    return rpValor(op, off ? 0 : 1);
  }
  return -1;
}
// O nome fora da pagina dele: "Tamanho" sozinho nao diz do que.
static const char *seNome(int op) {
  static char b[4][200];
  static int q;
  char *s = b[q++ & 3];
  if (ajLegendaPrincipal(op)) snprintf(s, 200, "%s · %s", i18n("Legenda"), i18n(rotuloOpcao(op)));
  else if (ajLegendaSecundaria(op)) snprintf(s, 200, "%s · %s", i18n("Segunda legenda"), i18n(rotuloOpcao(op)));
  else snprintf(s, 200, "%s", i18n(rotuloOpcao(op)));
  return s;
}
static void seAgir(int op, int novo) {   // o pedido claro
  int antes = uxValorAtual(op);
  seR.antes = antes; seR.depois = novo;
  if (novo == antes) { seR.feito = 2; return; }
  if (!seMutavel(op) || uxRiscoFinal(op, novo)) { seR.feito = 3; return; }
  if (seSeco) return;
  if (!definirValorDireto(op, novo)) { seR.feito = 3; return; }
  seR.feito = 1; seR.depois = uxValorAtual(op); ajSensePediu[op] = seR.depois + 1; ajSenseGen++;
}
static int seDesfazer(void) {
  if (pfBloqueado() || seR.feito != 1 || uxValorAtual(seR.op) != seR.depois || !definirValorDireto(seR.op, seR.antes)) return 0;
  ajSensePediu[seR.op] = 0; seR.feito = 0; ajSenseGen++;
  return 1;
}
static void seReceita(int k) {
  int i;
  memset(&seR, 0, sizeof seR);
  seR.tipo = SE_LISTA; seR.receita = k + 1; seR.op = -1;
  for (i = 0; i < SE_OPS; i++) if (SE_RECEITAS[k].ops[i] >= 0 && seNoIdioma(SE_RECEITAS[k].ops[i])) seR.ops[seR.n++] = SE_RECEITAS[k].ops[i];
}
static void seTv(int cap) {
  memset(&seR, 0, sizeof seR);
  seR.tipo = SE_TV; seR.cap = cap; seR.op = -1;
  if (cap < SC_N) { if (seNoIdioma(SE_CAPS[cap].op)) seR.ops[seR.n++] = SE_CAPS[cap].op; }
  else { static const int o[3] = { AJ_QUALIDADE, AJ_FONTE_HDR, AJ_VELOCIDADE }; int i; for (i = 0; i < 3; i++) if (seNoIdioma(o[i])) seR.ops[seR.n++] = o[i]; }
}
static void seEntender(const char *frase) {
  char f[256];
  SeCand c[SE_OPS];
  float cobre;
  int i, n, verbo, novo;
  uxNormalizar(frase, f, sizeof f);
  memset(&seR, 0, sizeof seR); seR.op = -1;
  if (!f[0]) return;
  verbo = seVerbo(f);
  if (seTem(f, SE_P_TVTODA) && verbo != SV_DESLIGAR) { seTv(SC_TODAS); return; }
  if (seTem(f, SE_P_DUVIDA) || (strchr(frase, '?') && verbo == SV_NADA))
    for (i = SC_N - 1; i >= 0; i--) if (seTem(f, SE_CAPS[i].pal)) { seTv(i); return; }
  for (i = 0; i < SE_NREC; i++) if (seTem(f, SE_RECEITAS[i].a) && (!SE_RECEITAS[i].b[0] || seTem(f, SE_RECEITAS[i].b))) {
    if ((i == 3 || i == 4) && verbo == SV_MAIS && !seTem(f, "pequen* miud* small") && seNoIdioma(SE_RECEITAS[i].ops[0])) {   // "legenda maior" e um pedido, nao uma queixa
      seR.tipo = SE_AJUSTE; seR.op = SE_RECEITAS[i].ops[0]; novo = seNovoValor(f, seR.op, verbo);
      if (novo >= 0) seAgir(seR.op, novo);
      return;
    }
    seReceita(i); if (seR.n) return;
  }
  n = seProcurar(f, verbo, c, SE_OPS, &cobre);
  if (!n || cobre < 0.30f) {   // nada que explique a frase: no maximo os parecidos
    seR.tipo = SE_NADA;
    for (i = 0; i < n && i < 3 && c[i].tit; i++) seR.ops[seR.n++] = c[i].op;
    return;
  }
  // Dois candidatos quase iguais: pergunta, sem mudar nada.
  if (n > 1 && c[1].pt > 0.965f * c[0].pt && !(seValorDito(f, c[0].op) >= 0 && seValorDito(f, c[1].op) < 0)) {
    seR.tipo = SE_LISTA;
    for (i = 0; i < n && c[i].pt > 0.70f * c[0].pt; i++) seR.ops[seR.n++] = c[i].op;
    return;
  }
  seR.tipo = SE_AJUSTE; seR.op = c[0].op;
  novo = strchr(frase, '?') && verbo != SV_DESLIGAR && verbo != SV_MAIS && verbo != SV_MENOS ? -1 : seNovoValor(f, seR.op, verbo);
  if (novo >= 0 && cobre >= 0.45f) seAgir(seR.op, novo);
}
