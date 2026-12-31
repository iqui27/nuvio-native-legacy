// AJUSTES NA TV: O ESQUELETO DAS PRANCHAS DO FLUXO 08 (22/12/2026).
//
//   raiz     menu de 400, os cinco atalhos no alto e a vitrine da secao;
//   pagina   trilho de 104 so com icones, o caminho em texto simples, UMA ilha
//            de lista (760) cujo conteudo troca a cada nivel e o inspetor (912).
//
// So a TV deitada (triBladeLayout) passa por aqui: retrato, celular e desktop
// seguem em ajustes_tri_desenho.inc. "Lista" (prancha L4TDnS) e a mesma tela com
// a ilha de lista ate a direita: a linha em foco abre com a explicacao, e o
// inspetor so entra quando ha o que editar (pgLarg). O estado continua em
// ajustes_tri.inc; este arquivo monta a lista UMA vez por mudanca (pgMontar),
// guarda o resultado e so desenha.
#include "focovivo.h"
#include "ajustes_tri_previa.inc"

enum { PG_MAX = 96, PG_P_ALVOS = 24 };
typedef struct {
  short item, op;            // item de TELA (-1 = linha parental); op (-1 = topico/mais)
  unsigned char pag, chev, trava, sense, marca;   // marca: ajSenseMarcaValor
  signed char liga;          // -1 nao e interruptor
  float y, h, ext;           // ext: quanto a linha em foco cresce (a explicacao da "Lista", o rotulo em duas linhas)
  const char *ic;
  char rot[128], val[96], sub[96], cab[64];   // cab: o titulo do grupo que comeca nela
} PgLin;
typedef struct {
  int sec, sub, util, grupo, est21;
  int n, foco;
  char tit[128], leg[128];
  PgLin l[PG_MAX];
} PgVista;
typedef struct {
  int chave;                 // de quem e (item ou op); muda = troca de cena
  int est21, tipo, nDesc, avisoTom;
  char tit[200], desc[5][300], aviso[240];
  char r1[40], v1[160], r2[40], v2[160], dica[64], dica2[120];
  int nota, nNota;           // 1 = valor posto pelo Sense, 2 = mudado depois dele
  char notaTx[2][300], vp[96];   // a faixa; o padrao, que so ela traz
  PvEst e;
  unsigned pv;
} PgInsp;

static PgVista pgV, pgAnt;
static PgInsp pgI, pgIAnt;
static int pgSujo = 1, pgQuadros;
static unsigned pgVistaChave;
static PvEst pgPvE; static unsigned pgPvChave; static int pgPvQuer, pgPvOp, pgPvPg;   // a previa pedida e a assada
#define PG_RED_MS ((float)NV_MOTION_FADE_REDUCED_MS)   // movimento reduzido
#define PG_SAI_MS ((float)NV_MOTION_FADE_REDUCED_MS)   // a lista sai antes de o menu abrir
static int pgDest;                       // 0 raiz, 1 pagina
// Tudo o que muda entre a raiz e a pagina (menu, ilhas, conteudo) le pgP: uma
// mola so, que inverte no meio sem parar. PG_W assenta em $motion-settings-depth-ms.
#define PG_W (5.2f / TRI_SETTINGS_DEPTH_SEC)
static float pgP, pgPV;                  // raiz -> pagina e a velocidade
static float pgListaA;                   // o conteudo da pagina
static float pgTroca = 1, pgInT = 1;     // troca de nivel / do texto do inspetor (0..1 em 220 ms)
static float pgAntA, pgAntRol; static int pgAntDir;   // a lista que sai: de onde parte, a rolagem dela e o sentido
static float pgRol, pgRolV; static int pgRolSolta = 1; // a lista rola; solta = o proximo quadro ja nasce no lugar
static int pgResto; static float pgRestoA;             // "Mais N abaixo": o que esta escrito e quanto aparece
static float pgFocoT = 1; static int pgSegura, pgPend; // desde a ultima troca de foco; tecla segurada; texto por fazer
static float pgDim = 1, pgIAntA = 1;                   // o corpo do inspetor enquanto a tecla esta presa; de onde a saida parte
static float pgRaizT = 1, pgRaizFT = 1, pgRaizDim = 1; // a vitrine: troca, tempo desde o foco, apagado com a tecla presa
static int pgRaizSec = -1, pgRaizSegura, pgRaizViu = -1;
static float pgLargT = 1, pgLargV;       // "Lista": 1 = ilha ate a direita, 0 = 760 e o inspetor
static float pgEdT;                      // editor (0..1 linear): a geometria
static float pgEdA, pgInA = 1;           // o editor acende, o texto do inspetor apaga (e o contrario ao fechar)
static int pgEdOp = -1, pgEdPend;        // o editor que fecha ainda desenhado
static int pgPnTipoNada(void);
static int pgAt, pgNAt;                  // atalhos da raiz
typedef struct { short item; float x, y, w; char rot[96]; } PgAtalho;
static PgAtalho pgAts[PG_P_ALVOS], pgAtsAnt[PG_P_ALVOS]; static int pgNAtAnt, pgSecAnt;
static int pgParGrupo = -1;              // Controle parental: -1 = as duas entradas
static int pgParVolta;

#define PG_C(t) (((t) >> 24) & 255u) / 255.0f, (((t) >> 16) & 255u) / 255.0f, (((t) >> 8) & 255u) / 255.0f
#define PG_MUDO 179, 191, 210
#define PG_TX   245, 247, 251
#define PG_FG   243, 242, 239
#define PG_AVISO 242, 201, 76     // o aviso em ambar (sem token)
#define PG_ESC  16, 28, 40        // NV_C_FOCUS_ROW_INK
#define PG_ESC2 64, 82, 103       // NV_C_FOCUS_ROW_DETAIL

static float pgDx(void) {
  float s = ajustes_tamanho_ajustes(), x = ajustes_rail_largura_fixa() > 0.0f ? fmaxf(48.0f, ajustes_conteudo_x()) : 48.0f;
  return s > 0 ? (x - 48.0f) / s : x - 48.0f;
}
static GfxRect pgR(float x, float y, float w, float h) {
  return (GfxRect){ pgDx() + triU(x), triU(y), triU(w), triU(h) };
}
static int spAtiva;                      // Gerenciar add-ons e Plugins: sempre lista e inspetor (ajustes_subpag.inc)
static int pgLista(void) { return !spAtiva && ajustes_layout_lista(); }
static int pgLargAlvo(void) { return pgLista() && !triUtil && !(uxEditor == 1 && uxOp >= 0 && !(ajEmLinha(uxOp) && ajTipo(uxOp) == AJL_TOG)) && pgPnTipoNada(); }
static float pgLarg(void) { return !pgLista() ? 0 : pgLargT; }
static float pgInspA(void) { float k = pgLarg(); return k <= 0 ? 1 : k > 0.25f ? 0 : 1 - k * 4; }   // so quando a lista ja saiu da frente
static GfxRect pgListaIlha(void) {
  GfxRect r = r2Ativo() && !spAtiva ? pgR(160, 120, 776, 880) : pgR(176, 120, 760, 880);   // o trilho das colunas tem 88
  float k = pgLarg();
  if (k > 0) r.w += (fminf(r.x + triU(1696), triXFim()) - r.x - r.w) * k;
  return r;
}
static GfxRect pgInspIlha(void) {
  GfxRect r = pgR(960, 120, 912, 880);
  float fim = triXFim();
  if (r.x + r.w > fim) r.w = fim - r.x;
  return r;
}
// ENTRE A RAIZ E A PAGINA as ilhas nao somem: a vitrine vira o inspetor (na "Lista",
// vira a propria lista) e a lista abre no vao entre o menu e ela.
static GfxRect pgMenuR(void);
static GfxRect pgMisturaR(GfxRect a, GfxRect b, float p) {
  return (GfxRect){ anim_mistura(a.x, b.x, p), anim_mistura(a.y, b.y, p), anim_mistura(a.w, b.w, p), anim_mistura(a.h, b.h, p) };
}
static GfxRect pgVitrineR(void) {
  GfxRect r = pgR(472, 120, 1400, 520);
  float fim = triXFim();
  if (r.x + r.w > fim) r.w = fim - r.x;
  return r;
}
static GfxRect pgInspAgora(void) { return pgP >= 1 || pgLarg() > 0.5f ? pgInspIlha() : pgMisturaR(pgVitrineR(), pgInspIlha(), pgP); }
static GfxRect pgListaAgora(void) {
  GfxRect f = pgListaIlha(), m, v;
  if (pgP >= 1) return f;
  if (pgLarg() > 0.5f) return pgMisturaR(pgVitrineR(), f, pgP);
  m = pgMenuR(); v = pgInspAgora();
  f.x = m.x + m.w + triU(24); f.w = fmaxf(0, v.x - triU(24) - f.x);
  return f;
}
// O inspetor em que o editor, as acoes e a previa desenham (margem de 36). Nas
// colunas a margem e 28: o mesmo desenho num retangulo 8 maior de cada lado.
static GfxRect pgInspBase(void) {
  GfxRect r;
  float d = triU(8.0f);
  if (spAtiva || !r2Vale()) return pgInspIlha();
  r = triInspR();
  return (GfxRect){ r.x - d, r.y, r.w + 2.0f * d, r.h };
}
static float pgPvEsc(void) {   // com a barra lateral fixa o inspetor encolhe
  GfxRect r = pgInspBase();
  return triClamp((r.w - triU(72.0f)) / PV_W, 0.2f, 1.0f);
}
// O foco neutro das pranchas ($glass-row-focus; #2B2D34 no Solido), sem sombra.
// Quem escolheu o foco na cor do app continua com ele.
static void pgFocoNeutro(GfxRect r, float raio, float a) {
  if (gfx_foco_placa(r, raio / r.h, 1, a)) return;
  if (ajVid()) gfx_cor(r, raio / r.h, 1, 1, 1, (NV_C_GLASS_ROW_FOCUS & 255u) / 255.0f * a);
  else gfx_cor(r, raio / r.h, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), a);
}
static float pgSuave(float x) { x = triClamp(x, 0, 1); return x * x * (3 - 2 * x); }
static float pgProf(void) { return pgP; }
// As rotas utilitarias que usam a lista e o inspetor desta tela.
static int pgUtilPagina(void) { return triUtil == TRI_U_PARENTAL || triUtil == TRI_U_DIAG; }

// --- TEXTO -----------------------------------------------------------------------------
static int pgPt(void) { int i = ajustes_idioma(); return i == IDIOMA_PT || i == IDIOMA_PTPT; }
// Texto novo da prancha enquanto a traducao nao chega: nas outras linguas o
// texto antigo, ja traduzido, no lugar do portugues.
static const char *pgTexto(const char *novo, const char *velho) {
  const char *t = i18n(novo);
  return pgPt() || t != novo || !velho ? t : i18n(velho);
}
// A linha e rasterizada UMA vez, em branco, e a cor entra no desenho: a tinta
// que acompanha o foco nao cria textura nova.
static float pgTx(TxtEstilo e, const char *s, float x, float yc, int r, int g, int b, float maxW, float a) {
  TxtLinha t;
  if (!s || !s[0] || a <= 0.004f) return 0;
  t = maxW > 0 ? txt_linha_corta_bruta(e, s, 255, 255, 255, 255, maxW) : txt_linha_bruta(e, s, 255, 255, 255, 255);
  txt_desenhar_tom(t, x, yc - t.h * 0.5f, r / 255.0f, g / 255.0f, b / 255.0f, a);
  return t.w;
}
static float pgTxD(TxtEstilo e, const char *s, float xd, float yc, int r, int g, int b, float maxW, float a) {
  TxtLinha t;
  if (!s || !s[0] || a <= 0.004f) return 0;
  t = maxW > 0 ? txt_linha_corta_bruta(e, s, 255, 255, 255, 255, maxW) : txt_linha_bruta(e, s, 255, 255, 255, 255);
  txt_desenhar_tom(t, xd - t.w, yc - t.h * 0.5f, r / 255.0f, g / 255.0f, b / 255.0f, a);
  return t.w;
}
// A tinta sobre a placa clara ou de acento: vira enquanto a placa passa do meio,
// para o texto nunca ficar da cor dela. A janela e curta: com a tecla segurada as linhas
// passam quadros a meio tom, e na de 0.3 a 0.7 o texto sumia nelas.
static float pgTinta(float f) { return pgSuave((f - 0.42f) / 0.16f); }
typedef struct { int r, g, b; } PgCor;
#define PG_COR(...) ((PgCor){ __VA_ARGS__ })
#define PG_RGB(c) (c).r, (c).g, (c).b
static PgCor pgMist(PgCor a, PgCor b, float t) {
  return (PgCor){ (int)anim_mistura((float)a.r, (float)b.r, t), (int)anim_mistura((float)a.g, (float)b.g, t), (int)anim_mistura((float)a.b, (float)b.b, t) };
}
// Quem e cada lista para foco_vivo.
enum { PGD_MENU, PGD_COR, PGD_CHIP, PGD_CAM, PGD_AT, PGD_ED, PGD_PN, PGD_CHEV, PGD_N };
static char pgDono[PGD_N];
// Dois textos no mesmo lugar: o velho sai em 80 ms, o novo entra em 160.
static float pgSaiT(float t) { return triClamp(1 - t / (ajustes_animacoes_reduzidas() ? 0.6f : 80.0f / NV_MOTION_SETTINGS_SCENE_MS), 0, 1); }
static float pgEntraT(float t) {
  int red = ajustes_animacoes_reduzidas();
  float q = red ? 0.45f : 66.0f / NV_MOTION_SETTINGS_SCENE_MS, u = triClamp((t - q) / (1 - q), 0, 1);
  return red ? u : u * (2 - u);
}
// O titulo do que esta em foco: troca na hora, e com a tecla presa so acompanha.
typedef struct { char cur[200], ant[200]; float t, antA; int est, antEst; } PgTit;   // est: em que desenho (e altura) cada um foi posto
static PgTit pgTitI, pgTitR = { .t = 1 };
static void pgTitPor(PgTit *q, const char *s, int est, int segura) {
  if (!strcmp(q->cur, s) && q->est == est) return;
  if (!segura && q->cur[0]) { q->antA = pgEntraT(q->t); snprintf(q->ant, sizeof q->ant, "%s", q->cur); q->antEst = q->est; q->t = 0; }
  else if (segura) q->ant[0] = 0;
  snprintf(q->cur, sizeof q->cur, "%s", s); q->est = est;
}
static float pgTitA(const PgTit *q, int antes) { return antes ? (q->t < 1 && q->ant[0] ? q->antA * pgSaiT(q->t) : 0) : q->t >= 1 ? 1 : pgEntraT(q->t); }
static void pgTitDes(const PgTit *q, TxtEstilo e, float x, float yc, int r, int g, int b, float w) {
  pgTx(e, q->ant, x, yc, r, g, b, w, pgTitA(q, 1));
  pgTx(e, q->cur, x, yc, r, g, b, w, pgTitA(q, 0));
}
// O nome da cor em foco na paleta (triPaletaBlade): troca como o titulo do inspetor. Devolve a altura.
static PgTit pgTitP = { .t = 1 };
static float pgPaletaNome(const char *s, float x, float y, float w) {
  TxtLinha t;
  pgTitPor(&pgTitP, s, 0, pgTitP.t < 1);
  if (pgTitA(&pgTitP, 1) > 0.004f) txt_desenhar_alpha(ajTxtC(TXT_V2_LN_B, pgTitP.ant, w), x, y, pgTitA(&pgTitP, 1));
  t = ajTxtC(TXT_V2_LN_B, s, w);
  txt_desenhar_alpha(t, x, y, pgTitA(&pgTitP, 0));
  return t.h;
}
static void pgIcCor(const char *n, float cx, float cy, float lado, int r, int g, int b, float a) {
  if (n && a > 0.004f) gfx_icone((GfxRect){ cx - lado * 0.5f, cy - lado * 0.5f, lado, lado }, n, r / 255.0f, g / 255.0f, b / 255.0f, a);
}
// Quebra uma vez, na montagem: por quadro so se desenham as linhas prontas.
static int pgQuebrar(TxtEstilo e, const char *s, float larg, char l[][300], int max) {
  int n = 0;
  size_t u = 0;
  char tenta[300];
  if (!s || !s[0] || max < 1) return 0;
  l[0][0] = 0;
  while (*s) {
    size_t t = txt_token_tam(s), k;
    int esp, dura = 0;
    const char *f = s + t;
    if (!t) break;
    esp = u > 0 && s[-1] == ' ';
    k = (size_t)snprintf(tenta, sizeof tenta, "%s%s%.*s", l[n], esp ? " " : "", (int)t, s);
    if (k >= sizeof tenta || (u > 0 && txt_largura_familia(e, tenta, txt_fonte_interface()) > larg)) {
      if (n + 1 >= max) {   // nao cabe: reticencias na ultima
        size_t q = strlen(l[n]);
        if (q + 4 < sizeof l[0]) memcpy(l[n] + q, "…", 4);
        return n + 1;
      }
      n++;
      snprintf(l[n], sizeof l[0], "%.*s", (int)t, s);
    } else memcpy(l[n], tenta, k + 1);
    u = strlen(l[n]);
    while (*f == ' ' || *f == '\n') { if (*f == '\n') dura = 1; f++; }
    if (dura && *f) { if (n + 1 >= max) break; l[++n][0] = 0; u = 0; }
    s = f;
  }
  return n + 1;
}

// --- AS PAGINAS ------------------------------------------------------------------------
static unsigned char pgDe[AJ_N], pgCena[AJ_N];   // a pagina em que a opcao mora; a prancha em que ela esta em foco
static const char *pgIcOp[AJ_N];
static void pgTabela(void) {
  static int pronta;
  size_t i;
  if (pronta) return;
  pronta = 1;
  for (i = 0; i < sizeof PG_OP / sizeof *PG_OP; i++)
    if (PG_OP[i].op >= 0 && PG_OP[i].op < AJ_N) { pgDe[PG_OP[i].op] = PG_OP[i].pg; pgIcOp[PG_OP[i].op] = PG_OP[i].ic; }
  for (i = PG_N_PAGINAS - 1; i > 0; i--) if (PG_PAGINA[i].op >= 0 && PG_PAGINA[i].op < AJ_N) pgCena[PG_PAGINA[i].op] = (unsigned char)i;
}
static const char *pgIcone(int op) {
  pgTabela();
  if (op >= 0 && op < AJ_N && pgIcOp[op]) return pgIcOp[op];
  return ajVisualIcone(op);
}
// No nivel 1 as linhas soltas de Esta TV e Sobre usam o icone do atlas (V5yQ0, L6aDu).
static const char *pgIconeN1(int op) {
  switch (op) {
    case AJ_RESOLUCAO: return "aj_monitor";
    case AJ_AMPLIAR_UI: return "aj_maximize";
    case AJ_AMPLIACAO_ALGO: return "aj_monitor-cog";
    case AJ_DIAGNOSTICO: return "aj_activity";
    case AJ_VELOCIDADE: return "aj_gauge";
    case AJ_CALIBRAR: case AJ_LUZ_FUNDO: return "aj_sun";
    case AJ_TEXTO_BRILHO: return "aj_type";
    case AJ_ESPACO: return "aj_images";
    case AJ_LIMPAR_CACHE: return "aj_trash-2";
    case AJ_GUIA: return "aj_book-open";
    case AJ_NOVIDADES20: return "aj_sparkles";
    case AJ_DICASCONTROLE: return "aj_gamepad-2";
    case AJ_APOIAR: return "aj_heart";
    case AJ_AVISO_LEGAL: return "aj_scale";
    default: return NULL;
  }
}
#ifdef AJUSTES_TESTE
static const char *pgPlatTeste;
#endif
static const char *pgPlataforma(void) {
#ifdef AJUSTES_TESTE
  if (pgPlatTeste) return pgPlatTeste;
#endif
#if defined(NV_TPK)
  return "Samsung .tpk";
#elif defined(NV_ANDROID)
  return "Android TV";
#elif defined(NV_WEBOS)
  return "webOS";
#elif defined(__EMSCRIPTEN__)
  return "Samsung .wgt";
#else
  return NULL;
#endif
}
static void pgLegenda(int pg, int sec, char *b, size_t n) {
  const char *l = pg > 0 && pg < PG_N_PAGINAS ? PG_PAGINA[pg].legenda : NULL, *s = i18n(TELA[secIni[sec]].titulo), *p = pgPlataforma();
  if (l && l[0] == '*') {
    const char *pro = pg == 28 ? "Pro" : pg == 27 ? pgTexto("sem Pro", "") : "";   // 027 e 028: com e sem o TorBox Pro
    if (p && pro[0]) snprintf(b, n, "%s · %s", p, pro);
    else if (p && l[1]) snprintf(b, n, "%s · %s", p, pgTexto("conversão", ""));
    else snprintf(b, n, "%s", p ? p : s);
  } else snprintf(b, n, "%s", l && l[0] ? pgTexto(l, TELA[secIni[sec]].titulo) : s);
}
// A prancha da linha em foco: a mesma pagina muda de cena com o valor.
static int pgPranchaDe(int op, int v) {
  int pg;
  pgTabela();
  pg = op >= 0 && op < AJ_N ? (pgCena[op] ? pgCena[op] : pgDe[op]) : 0;
  if (op == AJ_IPTV_ACOES) return 40;   // a cena das contas; a da remocao e so do pedido de remover
  if (op == AJ_PAGINA_ESTILO) return v == 1 ? 71 : 74;
  if (op == AJ_DET_PROG_TRILHA) return v == 1 ? 76 : 75;
  if (op == AJ_LEG_QUEIMAR) return inativa(op) ? 27 : 28;
  if (op == AJ_LEG_SYNC_AUDIO_MOVEL) return v == 0 ? 30 : 29;
  return pg;
}

// A frase da prancha que descreve UM valor so serve com ele: com outro, o texto
// curto e geral da opcao no lugar de uma frase falsa.
static int pgDescServe(int op, int v) {
  switch (op) {
    case AJ_FONTE_PRIORIDADE: case AJ_DESCANSO_ESTILO: return v == 0;   // Equilíbrio; Vitrine
    case AJ_COR_PLAYER_AMARELA: return v == 4;   // Faixas de áudio e legenda
    case AJ_COR_GUIA_AZUL: return v == 1;        // Favoritar canal
    default: return 1;
  }
}

// --- OS TOPICOS DO NIVEL 1 -----------------------------------------------------------
enum { PGE_NADA = -1, PGE_ADDONS = -2, PGE_DEBRID = -3, PGE_SERVIDORES = -4, PGE_CONTAS = -5, PGE_FILEIRAS = -6,
       PGE_NOTAS = -7, PGE_PERFIL = -8, PGE_VINCULOS = -9, PGE_SERVIDOR = -10, PGE_MEMORIA = -11, PGE_APP = -12 };
static const struct PgTop {
  const char *tit, *ic, *desc;
  short tipo, op;            // cena do atlas (0 = a da primeira pagina); a opcao que resume o topico
  const char *on, *off, *longo;
} PG_TOP[] = {
  { "Imagem e som", "aj_monitor-play", "Resolução, HDR, Dolby Vision e o som que a TV ou o receiver recebe.", 0, AJ_QUALIDADE },
  { "Escolha da fonte", "aj_list-ordered", "Como o Nuvio escolhe a fonte de cada filme e episódio.", 0, AJ_FONTE_PRIORIDADE },
  { "Painel e informações", "aj_panel-bottom", "O que aparece quando você pausa e as informações que o player mostra.", PV_A_PAUSA, AJ_PAUSA_OVERLAY, NULL, NULL, "Painel ao pausar ligado" },
  { "Botões do player", "aj_panel-bottom", "Posição dos botões e das informações.", 0, AJ_PLR_BOTOES_LADO },
  { "Capítulos e pulos", "aj_list-video", "Pular abertura e créditos, capítulos e a barra de tempo.", 0, PGE_NADA },
  { "Abertura e fim da reprodução", "aj_circle-play", "O que acontece quando o vídeo começa, termina ou o episódio acaba.", 0, AJ_ABERTURA_ESTILO },
  { "Teclas coloridas no player", "aj_sliders-horizontal", "O que cada tecla colorida do controle faz durante o vídeo.", 0, PGE_NADA },
  { "Miniatura ao avançar", "aj_images", "As cenas que aparecem enquanto você percorre a barra de tempo.", 0, AJ_SEEKR_LIGADO },
  { "Som e vídeo desta TV", "aj_audio-lines", "Conversões, memória e reprodução que dependem deste aparelho.", 0, PGE_NADA },
  { "P2P", "aj_share-2", "Reprodução P2P, armazenamento e ajuda entre as TVs da casa.", 0, AJ_P2P_LIGADO },
  { "Idiomas", "aj_languages", "O idioma da interface, do áudio, das legendas e dos dados dos títulos.", 0, AJ_IDIOMA },
  { "Legenda principal", "aj_captions", "Tamanho, fonte, cor, fundo e posição da legenda principal no player.", PV_A_LEGENDA, AJ_LEG_ESTILO_LIGADO, "Estilo próprio" },
  { "Segunda legenda", "aj_message-square-text", "Outra legenda ao mesmo tempo, com tamanho, cor e posição próprios.", 0, AJ_LEG_LINGUA2 },
  { "Addons", "aj_puzzle", "Liga ou desliga os add-ons neste perfil. A lista de instalados vem da conta Nuvio.", PV_A_ADDONS, PGE_ADDONS },
  { "Falha na reprodução", "aj_shuffle", "O que o Nuvio tenta quando uma fonte não abre.", 0, AJ_FALHA_ADDONS, "Trocar de add-on" },
  { "Debrid", "aj_cloud", "Os serviços de debrid usados para abrir as fontes.", 0, PGE_DEBRID },
  { "Servidores pessoais", "aj_server", "Jellyfin, Emby e Plex na sua Biblioteca.", 0, PGE_SERVIDORES },
  { "Contas de TV ao vivo", "aj_tv-minimal-play", "Provedores Xtream, M3U e Stalker que alimentam o Guia de TV.", PV_A_GUIA, PGE_CONTAS },
  { "Fontes e programação", "aj_list-video", "De onde vêm os canais, os horários e as categorias do guia.", 0, AJ_GUIA_FONTE },
  { "Exibição do guia", "aj_layout-list", "Como os canais aparecem, a prévia e o que abre primeiro.", 0, AJ_GUIA_ORDEM },
  { "Esportes", "aj_trophy", "Placar, spoilers e sintonia automática dos jogos.", 0, AJ_ESPORTES_SEM_SPOILER, "Sem spoilers" },
  { "Teclas coloridas no guia", "aj_sliders-horizontal", "O que cada tecla colorida do controle faz no guia.", 0, AJ_COR_GUIA_VERMELHA },
  { "Gravação e DVR", "aj_hard-drive", "A pasta da rede onde ficam as gravações.", 0, AJ_DVR_SMB_ATIVO },
  { "Se o canal não abre", "aj_stethoscope", "Diagnóstico e ajustes para quando um canal falha.", 0, PGE_NADA },
  { "Estilo", "aj_layout-dashboard", "O layout da tela inicial, o destaque e o fundo.", 0, AJ_HOME_LAYOUT },
  { "Cartões", "aj_sparkles", "O acabamento e a forma dos cartões da Home.", 0, AJ_CARTAO_ACAB },
  { "Fileiras", "aj_rows-3", "Quais fileiras aparecem na Home, em que ordem e com que aparência.", PV_A_FILEIRAS, PGE_FILEIRAS },
  { "Coleções", "aj_library", "Como as coleções aparecem e as que você montou na Home.", 0, AJ_COLECAO_EXIBICAO },
  { "Continuar assistindo", "aj_history", "O que volta para a fileira, em que ordem e com que cartão.", 0, AJ_CW_ESTILO },
  { "Barra lateral", "aj_panel-left", "Onde fica o menu e o que ele mostra.", 0, AJ_RAIL, "Recolhida", "Aberta" },
  { "Escolha de perfil", "aj_users", "O fundo e o tamanho da tela de perfis.", 0, AJ_PS_FUNDO },
  { "Cores e vidro", "aj_palette", "Cor de destaque, tom da arte, fundo e o material da interface.", PV_A_CORES, AJ_TEMA },
  { "Logo e abertura", "aj_sparkles", "O logo do app e a animação de abertura.", 0, AJ_LOGO_APP },
  { "Texto e tamanho", "aj_type", "A fonte da interface e o espaço entre as linhas.", 0, AJ_FONTE_UI },
  { "Movimento e relógio", "aj_timer", "As animações do app e o relógio no alto da tela.", 0, AJ_ANIM },
  { "Tela de descanso", "aj_moon", "O que aparece quando a TV fica parada.", 0, AJ_ESMAECER },
  { "Página do título", "aj_layout-template", "O estilo da página e como os episódios mostram o progresso.", 0, AJ_PAGINA_ESTILO },
  { "O que aparece", "aj_layout-template", "O que a página mostra no alto, as datas e o elenco.", 0, AJ_DET_TOPO },
  { "Notas", "aj_star", "Quais notas aparecem na página do título e na ficha dos episódios.", PV_A_NOTAS, PGE_NOTAS },
  { "Dados do título", "aj_database", "De onde vêm a sinopse, o elenco, as datas e os trailers.", 0, AJ_TMDB_LIGADO, "TMDB" },
  { "Cartaz em foco", "aj_maximize", "Como o cartaz reage ao foco: expansão, atraso e menu de contexto.", PV_A_CARTAZ, AJ_EXPANDIR, "Expandir" },
  { "Forma", "aj_square", "O tamanho, os cantos e a profundidade dos cartazes.", 0, AJ_RAIO_DP },
  { "De onde vem a arte", "aj_image", "Quem fornece os cartazes, os fundos e os logos.", 0, AJ_HERO_FUNDO },
  { "Trailers", "aj_film", "Onde os trailers tocam sozinhos e quanto esperam.", 0, AJ_HERO_TRAILER, "No destaque" },
  { "Som e imagem", "aj_volume-2", "O som, a fonte e o logo dos trailers.", 0, AJ_HERO_TRAILER_SOM, "Com som", "Sem som" },
  { "Perfil", "aj_user-round", "O perfil em uso, a sincronização e o acesso à conta.", 0, PGE_PERFIL },
  { "Trakt e Simkl", "aj_link", "Vínculo com Trakt e Simkl, de onde vem a biblioteca e o histórico.", PV_A_PERFIS, PGE_VINCULOS },
  { "Servidor Nuvio", "aj_cloud", "O servidor que guarda a conta e os ajustes do perfil.", 0, PGE_SERVIDOR },
  { "Notificações", "aj_bell", "Os avisos que o app mostra enquanto você usa a TV.", 0, AJ_ENQUETES, "Enquetes ligadas" },
  { "Conquistas", "aj_award", "As conquistas do perfil e os avisos delas.", 0, AJ_CONQ_LIGADO, "Ligadas", "Desligadas" },
  { "Sessão", "aj_smartphone", "Assistir junto e o controle pelo celular.", 0, PGE_NADA, NULL, NULL, "Pelo celular" },
  { "Memória", "aj_images", "Quanto da memória da TV as imagens podem usar.", 0, PGE_MEMORIA },
  { "Sense", "aj_farol", "Avisos do Sense, recomendações nesta TV, o que ele aprendeu e o provedor de IA.", PV_A_SENSE, AJ_SENSE_BYOK_PROVEDOR },
  { "App", "aj_info", "A versão instalada e as atualizações.", 0, PGE_APP },
  { "Registro", "aj_file-text", "O registro do app e o que vai para o suporte.", 0, AJ_ENVIO_AUTO, "Envio automático ligado", "Envio automático desligado" },
};
static const struct PgTop *pgTop(int item) {
  size_t i;
  if (paiDoItem[item] >= 0) return NULL;   // grupo: o nome dele nao e o de um topico
  for (i = 0; i < sizeof PG_TOP / sizeof *PG_TOP; i++) if (!strcmp(TELA[item].titulo, PG_TOP[i].tit)) return &PG_TOP[i];
  return NULL;
}
static void pgJuntar(char *b, size_t n, const char *s) {
  size_t u = strlen(b);
  if (s && s[0] && u + 4 < n) snprintf(b + u, n - u, "%s%s", u ? ", " : "", s);
}
static int pgNotasLigadas(char *nomes, size_t n) {
  int op, k = 0;
  if (nomes) nomes[0] = 0;
  for (op = AJ_NT_IMDB; op <= AJ_NT_SCORE; op++)
    if (ajOpcaoDisponivel(op) && ehInterruptor(op) && lig(op)) { if (nomes && k < 4) pgJuntar(nomes, n, i18n(rotuloOpcao(op))); k++; }
  return k;
}
// O que o topico diz dele: curto na lista, `longo` no inspetor.
static void pgTopicoValor(int item, char *b, size_t n, int longo) {
  const struct PgTop *t = pgTop(item);
  int op = t ? t->op : PGE_NADA, k;
  b[0] = 0;
  if (!t) return;
  switch (op) {
    case PGE_NADA: if (t->longo) snprintf(b, n, "%s", pgTexto(t->longo, "")); break;
    case PGE_ADDONS:
      if (!lig(AJ_ADDONS_LIGADO)) { snprintf(b, n, "%s", i18n("Desligado")); break; }
      k = addons_n();
      snprintf(b, n, pgTexto(longo ? "%d add-ons ligados" : "%d add-ons", "%d addons"), k); break;
    case PGE_DEBRID: {
      static const int d[4] = { AJ_DEBRID_RD, AJ_DEBRID_TB, AJ_DEBRID_PM, AJ_DEBRID_AD };
      if (!lig(AJ_DEBRID_LIGADO)) { snprintf(b, n, "%s", i18n("Desligado")); break; }
      for (k = 0; k < 4; k++) if (debrid_origem(DEB_SERV[debIdx(d[k])]) > 0) pgJuntar(b, n, i18n(rotuloOpcao(d[k])));
      if (!b[0]) snprintf(b, n, "%s", i18n("Nenhum ativo"));
      break; }
    case PGE_SERVIDORES:
      if (!lig(AJ_JF_LIGADO)) { snprintf(b, n, "%s", i18n("Desligado")); break; }
      if (jellyfin_conectado()) pgJuntar(b, n, "Jellyfin");
      if (emby_conectado()) pgJuntar(b, n, "Emby");
      if (plex_conectado()) pgJuntar(b, n, "Plex");
      if (!b[0]) snprintf(b, n, "%s", i18n("Nenhum servidor conectado"));
      break;
    case PGE_CONTAS: {
      int tot = ajIptvQuantos(IPTV_XTREAM) + ajIptvQuantos(IPTV_M3U) + ajIptvQuantos(IPTV_STALKER);
      if (!tot) snprintf(b, n, "%s", i18n("Nenhuma"));
      else if (longo) snprintf(b, n, pgTexto(tot == 1 ? "%d conta" : "%d contas", "%d contas"), tot);
      else snprintf(b, n, "%s", ajIptvNome(0));
      break; }
    case PGE_FILEIRAS: snprintf(b, n, longo ? pgTexto("%d fileiras na Home", "%d na Home") : i18n("%d na Home"), fil_n_na_home()); break;
    case PGE_NOTAS: {
      char nomes[160];
      k = pgNotasLigadas(nomes, sizeof nomes);
      if (longo && k) snprintf(b, n, "%s", nomes);
      else if (k) snprintf(b, n, pgTexto("%d notas", "%d"), k);
      else snprintf(b, n, "%s", i18n("Desligado"));
      break; }
    case PGE_PERFIL: { const ContaPerfil *p = perfis_item_ativo(); snprintf(b, n, "%s", p && p->nome[0] ? p->nome : ""); break; }
    case PGE_VINCULOS:
      if (ajEstadoLigado(AJ_TRAKT)) snprintf(b, n, "%s", pgTexto("Trakt conectado", "Conectado"));
      else if (ajEstadoLigado(AJ_SIMKL)) snprintf(b, n, "%s", pgTexto("Simkl conectado", "Conectado"));
      else snprintf(b, n, "%s", i18n("Não conectado"));
      break;
    case PGE_SERVIDOR: snprintf(b, n, "%s", i18n(perfis_item_ativo() ? "Conectado" : "Não conectado")); break;
    case PGE_MEMORIA: {
      long u, m;
      ajMemUso(&u, &m);
      snprintf(b, n, i18n("%d de %d MB"), (int)(u / 1048576), (int)(m / 1048576)); break; }
    case PGE_APP: snprintf(b, n, i18n("Versão %s"), AJ_VERSAO); break;
    default:
      if (!ajOpcaoDisponivel(op)) break;
      if (ehInterruptor(op)) {
        int on = uxValorAtual(op) == 0;
        const char *s = on ? (longo && t->longo ? t->longo : t->on) : t->off, *v = on ? "Ligado" : "Desligado";
        snprintf(b, n, "%s", s ? pgTexto(s, v) : i18n(v));
      } else {
        if (t->on && uxValorAtual(op) == 0 && !t->off) snprintf(b, n, "%s", pgTexto(t->on, ""));
        if (!b[0] || !pgPt()) uxValorTexto(op, uxValorAtual(op), b, n);
      }
      if (longo && op == AJ_TEMA) {
        size_t u = strlen(b);
        char v[96];
        uxValorTexto(AJ_VIDRO, uxValorAtual(AJ_VIDRO), v, sizeof v);
        snprintf(b + u, n - u, " · %s", v);
      }
      if (longo && op == AJ_EXPANDIR && uxValorAtual(op) == 0) {
        char v[96];
        uxValorTexto(AJ_EXPANDIR_ATRASO, uxValorAtual(AJ_EXPANDIR_ATRASO), v, sizeof v);
        if (v[0] >= '0' && v[0] <= '9') { char f[160]; snprintf(f, sizeof f, pgTexto("Expandir após %s", "Ligado"), v); snprintf(b, n, "%s", f); }
      }
  }
}
// O que a pessoa mudou no topico (fato "Mudou"): o primeiro ajuste fora do padrao.
static int pgMudou(int item, char *b, size_t n) {
  int i, k = 0;
  b[0] = 0;
  for (i = item + 1; i < secFim(secDoItem[item]) && TELA[i].tipo == IT_OPC; i++)
    if (visivel(i) && uxDiferente(TELA[i].op)) { if (!k++) snprintf(b, n, "%s", i18n(rotuloOpcao(TELA[i].op))); }
  if (k > 1) { size_t u = strlen(b); snprintf(b + u, n - u, " · +%d", k - 1); }
  return k;
}
static int pgPrimeiraOp(int item) {
  int i;
  if (TELA[item].tipo == IT_SUB)   // o primeiro grupo com algo nesta TV
    for (i = item + 1; i < secFim(secDoItem[item]) && paiDoItem[i] == item; i++) if (TELA[i].tipo == IT_ROT && visivel(i)) return pgPrimeiraOp(i);
  for (i = item + 1; i < secFim(secDoItem[item]) && TELA[i].tipo == IT_OPC; i++) if (visivel(i)) return TELA[i].op;
  return TELA[item + 1].tipo == IT_OPC ? TELA[item + 1].op : -1;
}

// O nome da linha nas pranchas 2.1 quando difere do catalogo.
static const char *pgRotulo(int op) {
  const char *n = NULL;
  switch (op) {
    case AJ_OPENSEEK_AJ_M30: n = "Antecipar 30 segundos"; break;
    case AJ_OPENSEEK_AJ_M5: n = "Antecipar 5 segundos"; break;
    case AJ_OPENSEEK_AJ_M1: n = "Antecipar 1 segundo"; break;
    case AJ_OPENSEEK_AJ_P1: n = "Atrasar 1 segundo"; break;
    case AJ_OPENSEEK_AJ_P5: n = "Atrasar 5 segundos"; break;
    case AJ_OPENSEEK_AJ_P30: n = "Atrasar 30 segundos"; break;
    case AJ_ANDROID_ESTEREO: n = "Converter para estéreo"; break;
    case AJ_EXT_AUDIO_COPIAS: n = "Ocultar faixas duplicadas"; break;
    case AJ_EXT_AUDIO_ORDEM: n = "Ordenar como os add-ons"; break;
    case AJ_SYNC: n = "Sincronização"; break;
    case AJ_LEG_QUEIMAR: n = "Incorporar legendas ASS pelo TorBox"; break;
    case AJ_VIDRO: n = "Interface de vidro"; break;
    case AJ_IPTV_ACOES: return uxEditor && uxOp == op ? i18n(rotuloOpcao(op)) : pgTexto("Ações da conta", "Conta de TV ao vivo");
    case AJ_IPTV_EXCLUIR: n = "Confirmar remoção"; break;
    case AJ_ATUALIZAR: n = "Atualizar o aplicativo"; break;
    default: return i18n(rotuloOpcao(op));
  }
  return pgTexto(n, rotuloOpcao(op));
}
// --- MONTAR A LISTA ----------------------------------------------------------------------
// Valores que as pranchas 2.1 dizem mais curto: so a lista e o "Agora"; o
// editor continua com o texto inteiro.
static void pgCurto(char *b, size_t n) {
  static const char *const V[][2] = {
    { "Voltar para a home (minimizar na ilha)", "Início e ilha" }, { "Faixas de áudio e legenda", "Áudio e legendas" },
    { "Compartilhada neste aparelho", "Nesta TV" }, { "Como na linha do título", "Igual ao título" }, { "Nuvio Sense (falar)", "Nuvio Sense" },
  };
  size_t i;
  if (!pgPt()) return;
  for (i = 0; i < sizeof V / sizeof *V; i++) if (!strcmp(b, i18n(V[i][0]))) { snprintf(b, n, "%s", i18n(V[i][1])); return; }
}
static void pgValorDe(int op, char *b, size_t n) {
  b[0] = 0;
  if ((op == AJ_TRAKT || op == AJ_SIMKL) && pgVincConectado(op)) { snprintf(b, n, "%s", i18n("Conectado")); return; }   // "Sair da conta" e a acao, nao o estado
  switch (ajTipo(op)) {
    case AJL_TOG: break;
    case AJL_ACAO: { const char *s = ajEstadoAcao(op); snprintf(b, n, "%s", s && s[0] && strcmp(s, " ") ? s : ""); break; }
    case AJL_LER: { const char *s = textoLeitura(op); snprintf(b, n, "%s", s ? s : ""); break; }
    default: uxValorTexto(op, uxValorAtual(op), b, n);
  }
  pgCurto(b, n);
}
static void pgLinhaOp(PgLin *l, int item) {
  int op = TELA[item].op, tp = ajTipo(op);
  memset(l, 0, sizeof *l);
  l->item = (short)item; l->op = (short)op; l->ic = pgIcone(op);
  l->liga = tp == AJL_TOG ? uxValorAtual(op) == 0 : -1;
  l->marca = (unsigned char)ajSenseMarcaValor(op);
  snprintf(l->rot, sizeof l->rot, "%s", pgRotulo(op));
  pgValorDe(op, l->val, sizeof l->val);
  l->chev = tp == AJL_ACAO;
  if (l->chev && triBladeLayout() && op == debFolhaOp && debFolhaOp) {   // com as acoes abertas a linha diz o estado
    if (celb_embutido(CELB_ADDON)) snprintf(l->val, sizeof l->val, "%s", i18n("Aguardando o celular"));
    l->chev = 0;
  }
  if (l->chev && !((op == AJ_TRAKT || op == AJ_SIMKL) && pgVincConectado(op))) l->val[0] = 0;   // a acao mostra so a seta; o estado dela fica no inspetor
  if (inativa(op)) {
    l->trava = 1; l->chev = 0;
    if (uxRequisito(op) < 0 || op == AJ_VIDRO_CONTORNO) { l->liga = -1; snprintf(l->val, sizeof l->val, "%s", i18n("Indisponível")); }
  }
}
static void pgLinhaTopico(PgLin *l, int i) {
  const struct PgTop *t = pgTop(i);
  char nb[240];
  memset(l, 0, sizeof *l);
  l->item = (short)i; l->op = -1; l->liga = -1; l->chev = 1;
  l->ic = TELA[i].icone ? TELA[i].icone : t ? t->ic : "aj_sliders-horizontal";
  l->sense = t && t->tipo == PV_A_SENSE;
  if (t && !strcmp(t->tit, "Addons")) snprintf(l->rot, sizeof l->rot, "%s", pgTexto("Add-ons", "Addons"));
  else snprintf(l->rot, sizeof l->rot, "%s", triMenuNome(i, nb, sizeof nb));
  pgTopicoValor(i, l->val, sizeof l->val, 0);
}
static void pgLinhaMais(PgLin *l, int i) {
  memset(l, 0, sizeof *l);
  l->item = (short)i; l->op = -1; l->liga = -1; l->chev = maisAberto[secAtual] ? 2 : 1;
  l->ic = "aj_settings-2";
  snprintf(l->rot, sizeof l->rot, "%s", i18n("Mais opções"));
}
static int pgFocoLinha(const PgLin *l) {
  if (pgV.util == TRI_U_DIAG) return l->op == -60 - triLinha;
  if (pgV.util == TRI_U_PARENTAL) return pgParGrupo < 0 ? l->op == -20 - pgParVolta : l->op == -40 - triLinha;
  return l->item == focoItem;
}
static int pgParDe(int i) { return i < TRI_P_PERFIL ? 0 : 1; }
// A lista e UMA coluna que rola. O alto e o passo sao os da pagina 1 da prancha;
// as outras paginas dela seguem embaixo, cada uma com a legenda como cabecalho.
#define PG_LER     460.0f   // a linha em foco sobe ate aqui e a lista passa por baixo
#define PG_BASE    868.0f   // o fim da lista encosta aqui
#define PG_BASE_M  812.0f   // o mesmo com "Mais N abaixo"
static void pgEmpilhar(PgVista *v) {
  int i, n0 = 0;
  float y = v->est21 ? 130.0f : 94.0f, passo = 66.0f, w = triU(760.0f - 32.0f);
  while (n0 < v->n && n0 < 11 && v->l[n0].pag == v->l[0].pag) n0++;
  if (v->est21) passo = n0 <= 8 ? 73.0f : v->n > n0 && n0 > 10 ? 65.0f : 66.0f;
  for (i = 0; i < v->n; i++) {
    PgLin *l = &v->l[i];
    l->h = 64.0f;
    if (v->util == TRI_U_DIAG && l->sub[0]) l->h = 84.0f;
    else if (!l->sub[0] && !pgPt()) {   // o rotulo que nao cabe ao lado do valor vai em duas linhas (WQQ2v)
      float cauda = l->liga >= 0 ? 72.0f : l->val[0] ? fminf(240.0f, (float)txt_largura_familia(v->est21 ? TXT_VOD_20M : TXT_VOD_22M, l->val, txt_fonte_interface())) + 24.0f : 0;
      if (l->chev) cauda += 38.0f;
      if (l->trava && l->liga < 0) cauda += 34.0f;
      if ((float)txt_largura_familia(TXT_VOD_22B, l->rot, txt_fonte_interface()) > w - 82.0f - cauda) l->h = 88.0f;
    }
    if (pgLista() && l->h > 84.0f) l->h = 64.0f;   // na ilha larga o rotulo cabe
    if (l->cab[0]) y += 42.0f;
    l->y = y;
    y += l->h + passo - 64.0f;
  }
}
// Quanto cada linha esta aberta. Segue a linha, nao a posicao: a lista e remontada
// a cada tecla e a que fecha continua de onde estava.
typedef struct { int k; float v, vel, ext, off, offV, a; } PgAbre;   // off: de onde a linha vem quando outras entram ("Mais opções"); a: a que acabou de entrar
static PgAbre pgAb[PG_MAX];
static float pgY[PG_MAX], pgH[PG_MAX];
static int pgChaveLin(const PgLin *l) { return l->item >= 0 ? l->item + 1 : l->op; }
static PgVista pgVelha;      // a ultima montagem da pagina que ainda esta na tela: a tecla tambem monta
static PgVista pgSaem;       // as linhas que um ajuste escondeu apagam onde estavam
static float pgSaemT = 1;
static void pgAbrirSeguir(void) {
  static PgAbre velho[PG_MAX];
  static float yv[PG_MAX];
  int i, j;
  for (i = 0; i < pgV.n && pgAb[i].k == pgChaveLin(&pgV.l[i]); i++) ;
  if (i == pgV.n && (i == PG_MAX || !pgAb[i].k)) return;
  memcpy(velho, pgAb, sizeof velho); memcpy(yv, pgY, sizeof yv);
  memset(pgAb, 0, sizeof pgAb);
  for (i = 0; i < pgV.n; i++) {
    int k = pgChaveLin(&pgV.l[i]);
    for (j = 0; j < PG_MAX && velho[j].k; j++) if (velho[j].k == k) { pgAb[i] = velho[j]; pgAb[i].off = yv[j] - pgV.l[i].y; break; }
    pgAb[i].k = k;
  }
  if (pgRolSolta || ajustes_animacoes_reduzidas()) { pgSaem.n = 0; return; }
  for (pgSaem.n = 0, pgSaem.est21 = pgVelha.est21, j = 0; j < pgVelha.n && pgChaveLin(&pgVelha.l[j]) == velho[j].k; j++) {
    PgLin *l;
    for (i = 0; i < pgV.n && pgAb[i].k != velho[j].k; i++) ;
    if (i < pgV.n || velho[j].a < 0.5f) continue;
    l = &pgSaem.l[pgSaem.n++]; *l = pgVelha.l[j];
    l->y = yv[j] - pgRol + pgAntRol; l->ext = 0;
    pgSaemT = 0;
  }
}
static float pgAbreAlvo(void) { return pgV.n ? pgV.l[pgV.foco].ext * (pgLista() ? pgLarg() : 1) : 0; }
static float pgFimLinha(int i, float ext) { return pgV.l[i].y + pgV.l[i].h + (i >= pgV.foco ? ext : 0); }
// Onde a rolagem para: a linha em foco na altura de leitura e uma linha inteira na base.
static float pgRolAlvo(void) {
  float ext = pgAbreAlvo(), max, quer;
  int i;
  if (!pgV.n) return 0;
  max = fmaxf(0, pgFimLinha(pgV.n - 1, ext) - PG_BASE);
  quer = pgV.l[pgV.foco].y - PG_LER;
  if (max <= 0 || quer <= 0) return 0;
  for (i = pgV.foco; i < pgV.n; i++) { float r = pgFimLinha(i, ext) - PG_BASE_M; if (r >= quer) return fminf(r, max); }
  return max;
}
static void pgRolar(float dt) {
  float soma = 0, alvo, ext = pgAbreAlvo(), y;
  int i, red = ajustes_animacoes_reduzidas(), resto = 0;
  pgSaemT = fminf(1, pgSaemT + dt * 1000.0f / (float)NV_MOTION_SETTINGS_SCENE_MS);
  pgAbrirSeguir();
  for (i = 0; i < pgV.n; i++) {
    PgAbre *b = &pgAb[i];
    float quer = i == pgV.foco && ext > 0 ? 1.0f : 0.0f;
    if (quer > 0) b->ext = pgV.l[i].ext;
    if (pgRolSolta || red) { b->v = quer; b->vel = 0; }
    else if (b->v != quer) { b->v = anim_mola2(&b->vel, b->v, quer, dt, NV_MOLA2_SCROLL); if (fabsf(b->v - quer) < 0.002f) { b->v = quer; b->vel = 0; } }
    if (pgRolSolta || red) { b->off = b->offV = 0; b->a = 1; }
    else {
      if (b->off != 0) { b->off = anim_mola2(&b->offV, b->off, 0, dt, NV_MOLA2_SCROLL); if (fabsf(b->off) < 0.05f) b->off = b->offV = 0; }
      b->a = fminf(1, b->a + dt * 1000.0f / 160.0f);
    }
    pgY[i] = pgV.l[i].y + soma + b->off;
    pgH[i] = pgV.l[i].h + b->ext * b->v * (pgLista() ? pgLarg() : 1);
    soma += pgH[i] - pgV.l[i].h;
  }
  alvo = pgRolAlvo();
  if (pgRolSolta || red) { pgRol = alvo; pgRolV = 0; }
  else if (pgRol != alvo) {
    pgRol = anim_mola2(&pgRolV, pgRol, alvo, dt, NV_MOLA2_SCROLL);
    if (fabsf(pgRol - alvo) < 0.05f) { pgRol = alvo; pgRolV = 0; }
    if (pgV.n) {   // tecla presa: a lista atrasa, mas o foco nunca sai da janela
      y = pgV.l[pgV.foco].y;
      pgRol = triClamp(pgRol, fminf(alvo, y + 64.0f - PG_BASE_M), fmaxf(alvo, y - 94.0f));
    }
  }
  for (i = 0; i < pgV.n; i++) resto += pgFimLinha(i, ext) - alvo > 870.0f - (alvo < fmaxf(0, pgFimLinha(pgV.n - 1, ext) - PG_BASE) ? 24.0f : 0);
  if (!pgSegura || pgRolSolta) pgResto = resto ? resto : pgResto;   // o numero espera a tecla soltar
  pgRestoA = pgRolSolta || red ? (float)(resto > 0) : triClamp(pgRestoA + (resto > 0 ? dt : -dt) * 1000.0f / 160.0f, 0, 1);
  pgRolSolta = 0;
}
static const char *pgIconeParental(int i, const char *ic) {   // os das pranchas IpV4e e f5mqg
  switch (i) {
    case TRI_P_PERFIL: return "aj_user-round";
    case TRI_P_TEMPO: return "aj_timer";
    case TRI_P_IDADE: return "aj_circle-check";
    case TRI_P_FILMES: return "aj_film";
    default: return ic;
  }
}
static void pgDiagMontar(PgVista *v);
// A legenda de cada pagina da prancha vira o cabecalho do grupo, quando muda.
static void pgGrupos(PgVista *v) {
  char leg[128], ant[128];
  int i;
  snprintf(ant, sizeof ant, "%s", v->leg);
  for (i = 1; i < v->n; i++) {
    int pg = v->l[i].pag;
    if (pg == v->l[i - 1].pag) continue;
    if (pg == 200) snprintf(leg, sizeof leg, "%s", i18n("Mais opções"));
    else pgLegenda(pg == 29 ? pgPranchaDe(AJ_LEG_SYNC_AUDIO_MOVEL, uxValorAtual(AJ_LEG_SYNC_AUDIO_MOVEL)) : pg, v->sec, leg, sizeof leg);
    if (!strcmp(leg, ant)) continue;
    snprintf(v->l[i].cab, sizeof v->l[i].cab, "%.*s", (int)sizeof v->l[i].cab - 1, leg);
    snprintf(ant, sizeof ant, "%s", leg);
  }
}
static unsigned pgChaveVista(void) {
  char b[80];
  snprintf(b, sizeof b, "%d.%d.%d.%d.%d", secAtual, triSubmenu, triUtil, pgParGrupo, pgV.est21);
  return pvMistura(2166136261u, b);
}
static unsigned pgVMont;
// Nas colunas a lista e de ajustes_r2.inc: daqui saem so o inspetor e a previa,
// de uma vista de UMA linha (a do foco; na raiz, o primeiro submenu da secao).
static void pgMontarR2(void) {
  PgLin *l = &pgV.l[0];
  int i = focoItem, sec = secAtual;
  if (pgVistaChave && pgVMont == pgVistaChave) pgVelha = pgV;
  pgTabela();
  pgV.n = 1; pgV.foco = 0; pgV.est21 = 0; pgV.util = 0; pgV.sec = sec; pgV.sub = triSubmenu; pgV.grupo = -1; pgV.leg[0] = 0;
  if (!r2Nivel()) {
    for (i = secIni[sec] + 1; i < secFim(sec) && !((TELA[i].tipo == IT_ROT || TELA[i].tipo == IT_SUB) && triMostrar(i) && visivel(i)); i++) ;
    if (triParental(triSecFoco)) i = -1;
  }
  if (i < 0 || i >= secFim(sec)) {
    memset(l, 0, sizeof *l);
    l->item = -1; l->op = -21; l->liga = -1; l->ic = "aj_shield";
    snprintf(l->rot, sizeof l->rot, "%s", i18n("Controle parental"));
  } else if (TELA[i].tipo == IT_OPC) pgLinhaOp(l, i);
  else if (TELA[i].tipo == IT_MAIS) pgLinhaMais(l, i);
  else pgLinhaTopico(l, i);
  pgVMont = 1;
}
static void pgMontar(void) {
  PgVista *v = &pgV;
  int i, sec = secAtual, k;
  if (r2Vale()) { pgMontarR2(); return; }
  if (pgVistaChave && pgVMont == pgVistaChave) pgVelha = pgV;
  pgTabela();
  v->n = 0; v->util = triUtil; v->sec = sec; v->sub = triSubmenu; v->grupo = pgParGrupo; v->leg[0] = 0; v->est21 = 0;
  if (triUtil == TRI_U_DIAG) { pgDiagMontar(v); pgEmpilhar(v); }
  else if (triUtil == TRI_U_PARENTAL) {
    v->est21 = pgParGrupo >= 0;
    if (pgParGrupo < 0) {
      for (k = 0; k < 2; k++) {
        PgLin *l = &v->l[v->n++];
        memset(l, 0, sizeof *l);
        l->item = -1; l->op = (short)(-20 - k); l->liga = -1; l->chev = 1;
        l->ic = k ? "aj_timer" : "aj_shield";
        snprintf(l->rot, sizeof l->rot, "%s", k ? i18n("Limites") : pgTexto("Perfil infantil e PIN", "Perfil infantil"));
        if (!k) snprintf(l->val, sizeof l->val, "%s", i18n(admin_perfil_pin_definido(perfis_ativo()) ? "PIN definido" : "Sem PIN"));
        else {
          int alvo = ajPenParentProfile();
          const ContaPerfil *p = perfis_item(alvo);
          char id[64];
          ajPenParentText(PR_IDADE, perfil_regra(alvo, PR_IDADE), id, sizeof id);
          snprintf(l->val, sizeof l->val, "%s%s%s", p && p->nome[0] ? p->nome : "", p && p->nome[0] ? " · " : "", id);
        }
      }
      snprintf(v->tit, sizeof v->tit, "%s", i18n("Controle parental"));
    } else {
      for (i = 0; i < TRI_P_N; i++) {
        PgLin *l;
        char ap[120];
        int lg;
        int morto = i == TRI_P_REMOVER_PIN && !triParentalVisivel(i);   // sem PIN: a linha fica, apagada (IpV4e)
        if ((!triParentalVisivel(i) && !morto) || pgParDe(i) != pgParGrupo) continue;
        l = &v->l[v->n++];
        memset(l, 0, sizeof *l);
        l->item = -1; l->op = (short)(-40 - i);
        triParentalLinha(i, l->rot, sizeof l->rot, ap, sizeof ap, l->val, sizeof l->val, &l->ic, &lg);
        if (i == TRI_P_TRAVAR || (i == TRI_P_REMOVER_PIN && !morto)) snprintf(l->sub, sizeof l->sub, "%s", ap);
        else if (morto) snprintf(l->sub, sizeof l->sub, "%s", pgTexto("Sem PIN definido", "Sem PIN"));
        if (i == TRI_P_PERFIL && !l->val[0]) snprintf(l->val, sizeof l->val, "%s", i18n("Perfil em uso"));
        l->ic = pgIconeParental(i, l->ic);
        l->liga = (signed char)lg; l->chev = lg < 0 && !l->val[0] && !morto; l->trava = morto;
      }
      snprintf(v->tit, sizeof v->tit, "%s", pgParGrupo ? i18n("Limites") : pgTexto("Perfil infantil e PIN", "Perfil infantil"));
      snprintf(v->leg, sizeof v->leg, "%s", i18n("Controle parental"));
    }
    pgEmpilhar(v);
  } else if (triSubmenu >= 0) {
    int pgs[PG_MAX];
    v->est21 = 1;
    for (i = triSubmenu + 1; i < secFim(sec) && TELA[i].tipo == IT_OPC && v->n < PG_MAX; i++) {
      int pg, j;
      if (!visivel(i)) continue;
      pg = pgDe[TELA[i].op] ? pgDe[TELA[i].op] : (v->n ? pgs[v->n - 1] : 0);
      if (pg == 30) pg = 29;
      for (j = v->n; j > 0 && pgs[j - 1] > pg; j--) { v->l[j] = v->l[j - 1]; pgs[j] = pgs[j - 1]; }
      pgLinhaOp(&v->l[j], i); v->l[j].pag = (unsigned char)pg; pgs[j] = pg; v->n++;
    }
    if (!strcmp(TELA[triSubmenu].titulo, "Addons")) snprintf(v->tit, sizeof v->tit, "%s", pgTexto("Add-ons", "Addons"));
    else { char nb[240]; snprintf(v->tit, sizeof v->tit, "%s", triMenuNome(triSubmenu, nb, sizeof nb)); }
    v->foco = 0;
    for (i = 0; i < v->n; i++) if (pgFocoLinha(&v->l[i])) v->foco = i;
    if (v->n) {
      int alto = pgs[v->foco] == pgs[0], f = alto ? v->foco : 0, op = v->l[f].op, pg = op == AJ_PAGINA_ESTILO || op == AJ_DET_PROG_TRILHA || op == AJ_LEG_QUEIMAR ? pgPranchaDe(op, uxValorAtual(op)) : pgs[f] == 29 ? pgPranchaDe(AJ_LEG_SYNC_AUDIO_MOVEL, uxValorAtual(AJ_LEG_SYNC_AUDIO_MOVEL)) : pgCena[op] && pgDe[op] == 71 ? pgCena[op] : pgs[f];
      pgLegenda(pg, sec, v->leg, sizeof v->leg);
      pgGrupos(v);
    }
    pgEmpilhar(v);
  } else {
    int soltas = 0, avanc = lig(AJ_AVANCADAS) || maisAberto[sec], pgFoco = 0, mais = -1;
    for (i = secIni[sec] + 1; i < secFim(sec); i++) if (TELA[i].tipo == IT_OPC && triMostrar(i) && visivel(i)) soltas++;
    v->est21 = soltas > 2 && avanc && sec >= 8;   // Esta TV e Sobre: as paginas 096 a 099
    for (i = secIni[sec] + 1; i < secFim(sec) && v->n < PG_MAX; i++) {
      PgLin *l = &v->l[v->n];
      if (!focavel(i)) continue;
      if (TELA[i].tipo == IT_MAIS) { mais = i; continue; }
      if (triTopico(i)) { pgLinhaTopico(l, i); l->pag = 200; }
      else { pgLinhaOp(l, i); l->pag = pgDe[TELA[i].op]; if (!v->est21) { const char *ic = pgIconeN1(TELA[i].op); l->chev = 1; if (ic) l->ic = ic; } }
      v->n++;
    }
    if (mais >= 0 && v->n < PG_MAX) { pgLinhaMais(&v->l[v->n], mais); v->l[v->n].pag = v->n ? v->l[v->n - 1].pag : 0; v->n++; }
    if (v->est21) {   // soltas por prancha, os topicos por ultimo
      int a, b;
      for (a = 1; a < v->n; a++) for (b = a; b > 0 && v->l[b - 1].pag > v->l[b].pag; b--) { PgLin t = v->l[b]; v->l[b] = v->l[b - 1]; v->l[b - 1] = t; }
    }
    for (i = 0; i < v->n; i++) if (pgFocoLinha(&v->l[i])) v->foco = i;
    if (v->n) pgFoco = v->l[0].pag;
    if (v->est21) { if (pgFoco == 200) snprintf(v->leg, sizeof v->leg, "%s", i18n("Mais opções")); else pgLegenda(pgFoco == 29 ? pgPranchaDe(AJ_LEG_SYNC_AUDIO_MOVEL, uxValorAtual(AJ_LEG_SYNC_AUDIO_MOVEL)) : pgFoco, sec, v->leg, sizeof v->leg); pgGrupos(v); }   // 029 e 030: a mesma pagina, conforme a rede movel
    pgEmpilhar(v);
    if (!v->est21 && sec == 0 && mais >= 0 && v->n > 1 && v->l[v->n - 1].item == mais && !maisAberto[sec] && v->n <= 10) v->l[v->n - 1].y += 41.0f;
    if (sec == 2) snprintf(v->tit, sizeof v->tit, "%s", pgTexto("Fontes e add-ons", TELA[secIni[sec]].titulo));
    else snprintf(v->tit, sizeof v->tit, "%s", i18n(TELA[secIni[sec]].titulo));
  }
  if (pgLista() && !v->util) {   // uma lista corrida, foco neutro
    v->est21 = 0; v->leg[0] = 0;
    for (i = 0; i < v->n; i++) v->l[i].cab[0] = 0;
    pgEmpilhar(v);
  }
  v->foco = 0;
  for (i = 0; i < v->n; i++) if (pgFocoLinha(&v->l[i])) v->foco = i;
  if (v->n && !pgLista() && v->est21) {   // o rotulo comprido em foco abre em duas linhas
    PgLin *f = &v->l[v->foco];
    float larg = 728.0f - 62.0f - 20.0f - (f->liga >= 0 ? 72.0f : f->val[0] ? fminf(240.0f, (float)txt_largura(TXT_VOD_20M, f->val)) + 24.0f : 0) - (f->chev ? 36.0f : 0);
    if (!f->sub[0] && f->h < 70.0f && txt_largura(TXT_VOD_22B, f->rot) > triU(larg)) f->ext = 28.0f;
  }
  pgVMont = pgChaveVista();
}
// O vizinho na ordem da tela (as paginas reordenam o catalogo).
static int pgMover(int dir) {
  int i;
  pgMontar(); pgSujo = 1;
  for (i = 0; i < pgV.n; i++) if (pgV.l[i].item == focoItem) break;
  if (i >= pgV.n) return 0;
  i += dir;
  if (i < 0 || i >= pgV.n) return 0;
  focar(pgV.l[i].item);
  return 1;
}
static void pgFocarPrimeira(void) {
  pgMontar(); pgSujo = 1;
  if (pgV.n && pgV.l[0].item >= 0) focar(pgV.l[0].item);
}

// --- O INSPETOR ------------------------------------------------------------------------
#include "ajustes_pecas.inc"
// Na rodada 2 a previa e a peca do menu, com a parte da funcao em foco contornada.
static void pgPecaPor(PvEst *e, int item, int op) {
  int menu = -1, p = pcDoItem(item, &menu);
  if (!p) return;
  { int i; for (i = 0; op >= 0 && i < (int)(sizeof CENAS / sizeof *CENAS); i++) if (CENAS[i].op == op) { p = CENAS[i].peca; break; } }
  e->peca = (short)p; e->menu = (short)menu; e->opFoco = (short)op;
  if (r2Vale() && e->H > 300.0f) e->H = PV_HP;
}
static void pgPrevia(PvEst *e, int op, int v, float H) {
  int pg = pgPranchaDe(op, v);
  memset(e, 0, sizeof *e);
  e->pg = pg; e->op = op; e->H = H;
  e->tipo = pg > 0 && pg < PG_N_PAGINAS ? PG_PAGINA[pg].tipo : PV_NADA;
  e->fora = pg > 0 && PG_PAGINA[pg].op != op;
  e->liga = ajTipo(op) == AJL_TOG ? v == 0 : -1;
  if (ajTipo(op) == AJL_ESC || ajTipo(op) == AJL_NUM) uxValorTexto(op, v, e->val, sizeof e->val);
  else if (ajTipo(op) != AJL_TOG) pgValorDe(op, e->val, sizeof e->val);
  snprintf(e->rot, sizeof e->rot, "%s", pgRotulo(op));
  // Os dois ajustes dos cartoes se mostram juntos: a escolha em prova e a gravada do outro.
  if (e->tipo == PV_CARTOES) { e->acab = op == AJ_CARTAO_ACAB ? v : ajustes_cartao_acab(); e->forma = op == AJ_CARTAO_FORMA ? v : ajustes_fil_forma(); }
  // Fluxo 11: a mesma previa do player serve nas colunas e na lista.
  if (r2Ativo() || op == AJ_PLR_BOTOES_LADO || op == AJ_PLR_INFO_POS) {
    for (int i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) { pgPecaPor(e, i, op); break; }
  }
}
// "Vale para" com as palavras das pranchas: as chaves de sempre, para traduzir.
static const char *pgEscopo(const char *e) {
  if (!e) return "";
  if (!strcmp(e, "Conta/perfil")) return pgTexto("Este perfil, na conta", e);
  if (!strcmp(e, "Todos os perfis desta TV")) return pgTexto("Esta TV, todos os perfis", e);
  return i18n(e);
}
static void pgFatosL1(PgInsp *q, const char *agora, const char *escopo) {
  snprintf(q->r1, sizeof q->r1, "%s", i18n("Agora"));
  snprintf(q->v1, sizeof q->v1, "%s", agora[0] ? agora : i18n("Abrir"));
  if (escopo && escopo[0]) { snprintf(q->r2, sizeof q->r2, "%s", i18n("Vale para")); snprintf(q->v2, sizeof q->v2, "%s", pgEscopo(escopo)); }
}
static float pgExtDe(const PgInsp *q) { return 67.0f + 29.4f * (q->nDesc > 1 ? 1 : 0) + (q->aviso[0] ? 39.0f : 0); }
static int pgMesmaDesc(const PgInsp *q, const PgInsp *o);
static void pgMontarInsp(void) {
  PgInsp *q = &pgI;
  const PgLin *l = pgV.n ? &pgV.l[pgV.foco] : NULL;
  int est21 = pgV.est21, chave0 = q->chave;
  float w = PV_W * pgPvEsc();
  const char *desc = "";
  char b[512];
  PgInsp novo;
  if (!l) return;
  b[0] = 0;
  memset(&novo, 0, sizeof novo);
  novo.est21 = est21; novo.e.liga = -1;
  novo.chave = l->item >= 0 ? l->item + 1 : l->op;
  snprintf(novo.tit, sizeof novo.tit, "%s", l->rot);
  if (l->op <= -60) {   // Diagnostico e otimizacao
    int i = -60 - l->op;
    desc = i == 1 ? pgTexto("Testa add-ons, artes e fontes desta TV e aplica o candidato só se ajudar; senão restaura o perfil anterior. Não altera assistidos, histórico, progresso nem scrobbling.", ajudaOpcao(AJ_DIAGNOSTICO))
                  : i == 2 ? i18n(uxResumo(AJ_VELOCIDADE)) : "";
    if (i == 2) pgPrevia(&novo.e, AJ_VELOCIDADE, 0, PV_HN1); else { novo.e.tipo = PV_A_DIAGNOSTICO; novo.e.H = PV_HN1; }
    pgFatosL1(&novo, i == 1 ? pgTexto("Não iniciado", "") : l->val, "Todos os perfis desta TV");
  } else if (l->item < 0) {
    if (l->op <= -40) {   // as linhas do controle parental
      triParentalTexto(-40 - l->op, b, sizeof b); desc = b;
      { const char *n = l->op == -40 - TRI_P_PIN && admin_perfil_pin_definido(perfis_ativo()) ? pgTexto("PIN definido. A troca de perfil e o acesso sem administrador passam a pedir o código.", "")
                      : l->op == -40 - TRI_P_PIN ? pgTexto("Um código de 4 dígitos protege a troca de perfil e o acesso sem administrador. Digitado duas vezes.", "")
                      : l->op == -40 - TRI_P_PERFIL ? pgTexto("Os limites desta página valem para o perfil escolhido aqui. Cada perfil tem os próprios limites.", "") : "";
        if (n[0]) desc = n; }
      novo.e.tipo = PV_A_PERFIS; novo.e.op = -3; novo.e.H = PV_H21;
      snprintf(novo.r1, sizeof novo.r1, "%s", i18n("Agora"));
      snprintf(novo.v1, sizeof novo.v1, "%s", l->liga >= 0 ? i18n(l->liga ? "Ligado" : "Desligado") : l->val[0] ? l->val : i18n("Abrir"));
      snprintf(novo.dica, sizeof novo.dica, "%s", pgTexto(l->liga > 0 ? "OK para desligar" : l->liga == 0 ? "OK para ligar" : "OK para escolher", "Confirmar"));
    } else {
      int g = -20 - l->op;
      desc = g ? pgTexto("Tempo de tela, classificação, busca e compras deste perfil. Pede o PIN de administrador.", "PIN e limites por perfil")
               : pgTexto("Perfil infantil, ajustes travados e o PIN do perfil. Pede o PIN de administrador.", "PIN e limites por perfil");
      novo.e.tipo = g ? PG_PAGINA[95].tipo : PV_A_PERFIS; novo.e.pg = g ? 95 : 0; novo.e.op = g ? AJ_PERFIL_INFANTIL : -3; novo.e.H = PV_HN1;
      pgFatosL1(&novo, l->val, "Só este perfil, nesta TV");
    }
  } else if (l->op < 0 && TELA[l->item].tipo == IT_MAIS) {
    int k = maisContar(pgV.sec, b, sizeof b), i, op = -1;
    char f[64];
    desc = b;
    for (i = secIni[pgV.sec]; i < secFim(pgV.sec) && op < 0; i++) if (TELA[i].tipo == IT_OPC && uxAvancada(TELA[i].op) && pgDe[TELA[i].op]) op = TELA[i].op;
    if (op >= 0) pgPrevia(&novo.e, op, uxValorAtual(op), est21 ? PV_H21 : PV_HN1);
    snprintf(f, sizeof f, i18n("%d opções"), k);
    if (est21) { snprintf(novo.r1, sizeof novo.r1, "%s", i18n("Agora")); snprintf(novo.v1, sizeof novo.v1, "%s", f); snprintf(novo.dica, sizeof novo.dica, "%s", pgTexto("OK para recolher", "Fechar")); }
    else pgFatosL1(&novo, f, NULL);
  } else if (l->op < 0) {   // um topico
    const struct PgTop *t = pgTop(l->item);
    char cheio[400], agora[160], mudou[160];
    int op = pgPrimeiraOp(l->item);
    cheio[0] = 0;
    if (t) {
      if (!pgPt() && i18n(t->desc) == t->desc) { triTopicoResumo(l->item, NULL, 0, cheio, sizeof cheio); desc = cheio; }
      else desc = i18n(t->desc);
    }
    if ((!t || r2Vale()) && TELA[l->item].sub) desc = i18n(TELA[l->item].sub);
    pgTopicoValor(l->item, agora, sizeof agora, 1);
    if (t && t->tipo) { novo.e.tipo = t->tipo; novo.e.H = est21 ? PV_H21 : PV_HN1; snprintf(novo.e.val, sizeof novo.e.val, "%s", agora); }
    else if (op >= 0) pgPrevia(&novo.e, op, uxValorAtual(op), est21 ? PV_H21 : PV_HN1);
    if (est21) {
      snprintf(novo.r1, sizeof novo.r1, "%s", i18n("Agora"));
      snprintf(novo.v1, sizeof novo.v1, "%s", agora[0] ? agora : i18n("Abrir"));
      snprintf(novo.dica, sizeof novo.dica, "%s", pgTexto("OK para abrir", "Abrir"));
    } else {
      pgFatosL1(&novo, agora, op >= 0 ? uxEscopo(op) : NULL);
      if (pgV.sec == 0 && pgMudou(l->item, mudou, sizeof mudou)) {
        snprintf(novo.r2, sizeof novo.r2, "%s", pgTexto("Mudou", "Padrão"));
        if (pgPt() || i18n("Mudou") != (const char *)"Mudou") snprintf(novo.v2, sizeof novo.v2, "%s", mudou);
      }
    }
  } else {   // uma opcao
    int op = l->op, v = uxValorAtual(op), pg = pgPranchaDe(op, v), tp = ajTipo(op), ina = inativa(op), req = ina ? uxRequisito(op) : -1;
    const char *vis = NULL;
    if (tp == AJL_ACAO) pgValorDe(op, b, sizeof b);
    desc = pg > 0 && PG_PAGINA[pg].op == op && PG_PAGINA[pg].desc ? (pgDescServe(op, v) ? pgTexto(PG_PAGINA[pg].desc, ajudaOpcao(op)) : i18n(beneficioProprio(op))) : i18n(uxResumo(op));
    if (op == AJ_FONTE_HDR) desc = pgTexto("Preferir, ignorar ou evitar fontes com HDR e Dolby Vision. Só vale para a escolha automática.", desc);
    if (!est21 && op == AJ_DIAGNOSTICO) snprintf(b, sizeof b, "%s", pgTexto("Não iniciado", ""));   // o mesmo da pagina dele
    if (!est21 && op == AJ_DIAGNOSTICO) desc = pgTexto("Testa add-ons, artes e fontes desta TV e ajusta o desempenho. O relatório é enviado ao suporte.", ajudaOpcao(op));   // f8lK6
    if (!est21 && op == AJ_DIAGNOSTICO) { novo.e.tipo = PV_A_DIAGNOSTICO; novo.e.H = PV_HN1; }
    else pgPrevia(&novo.e, op, v, est21 ? PV_H21 : PV_HN1);
    if (ina) {
      ajAvisoTexto(op, novo.aviso, sizeof novo.aviso);
      novo.avisoTom = req >= 0;
      if (op == AJ_VIDRO_CONTORNO) {
        snprintf(novo.aviso, sizeof novo.aviso, "%s", pgTexto("O contorno do vidro só fica disponível com vidro", "Indisponível"));
        { char vd[96];   // lRxKt: diz tambem onde esta a chave, com os nomes da propria lista
          const char *f = pgTexto("%s. %s está em %s.", "");
          uxValorTexto(AJ_VIDRO, uxValorAtual(AJ_VIDRO), vd, sizeof vd);
          if (f[0]) { char t[96]; snprintf(t, sizeof t, "%s", novo.aviso); snprintf(novo.aviso, sizeof novo.aviso, f, t, pgRotulo(AJ_VIDRO), vd); } }
        desc = pgTexto("Traço sutil opcional na borda dos painéis, controles e linhas em foco. Cartazes nunca recebem contorno.", ajudaOpcao(op));
        snprintf(novo.v1, sizeof novo.v1, "%s%s", i18n(v == 0 ? "Ligado" : "Desligado"), pgTexto(" · valor salvo", ""));
      }
      if (req < 0) { snprintf(novo.v1, sizeof novo.v1, "%s", op == AJ_LEG_QUEIMAR ? pgTexto("Requer TorBox Pro", "Indisponível") : i18n("Indisponível")); novo.aviso[0] = 0; }
    }
    if (op == AJ_DVR_SMB_TESTAR && dvrSmbTesteMsg[0]) {   // ZmtQ6: o resultado do teste fica no inspetor
      snprintf(novo.aviso, sizeof novo.aviso, "%s", dvrSmbTesteMsg);
      novo.avisoTom = dvrSmbTesteOk ? 2 : 0;
      snprintf(novo.v1, sizeof novo.v1, "%s", dvrSmbTesteOk ? pgTexto("Acessível", "Testar") : i18n("falhou"));
    }
    snprintf(novo.r1, sizeof novo.r1, "%s", i18n("Agora"));
    if (!novo.v1[0]) snprintf(novo.v1, sizeof novo.v1, "%s", tp == AJL_TOG ? i18n(v == 0 ? "Ligado" : "Desligado") : l->val[0] ? l->val : b);
    if (!novo.v1[0]) snprintf(novo.v1, sizeof novo.v1, "%s", i18n("Abrir"));
    if (!est21) {
      char agora[sizeof novo.v1];
      snprintf(agora, sizeof agora, "%s", novo.v1);
      pgFatosL1(&novo, agora, op == AJ_DIAGNOSTICO ? "Todos os perfis desta TV" : uxEscopo(op));
      if (tp == AJL_ACAO && !l->val[0] && !b[0]) {   // a acao sem estado so diz para quem vale
        snprintf(novo.r1, sizeof novo.r1, "%s", novo.r2); memcpy(novo.v1, novo.v2, sizeof novo.v1 < sizeof novo.v2 ? sizeof novo.v1 : sizeof novo.v2);
        novo.v1[sizeof novo.v1 - 1] = 0; novo.r2[0] = novo.v2[0] = 0;
      }
    }
    vis = tp == AJL_TOG ? (v == 0 ? "OK para desligar" : "OK para ligar") : tp == AJL_ACAO ? "OK para abrir" : tp == AJL_LER ? NULL : "OK para escolher";
    novo.nota = ajSenseMarcaValor(op);   // D0oiIl e d4lGIw: de onde veio o valor
    if (novo.nota) {
      char f[300], hm[16] = "";
      struct tm tmv;
      if (novo.nota == 1) {
        if (localtime_r(&ajSenseMarca[op].quando, &tmv)) strftime(hm, sizeof hm, "%H:%M", &tmv);
        snprintf(f, sizeof f, i18n("O Sense mudou este valor em «Avaliar TV», hoje às %s."), hm);
      } else snprintf(f, sizeof f, "%s", i18n("Você mudou este valor depois do Sense. «Desfazer tudo» não volta este ajuste."));
      novo.nNota = pgQuebrar(TXT_VOD_20M, f, fminf(740.0f, w - 60.0f), novo.notaTx, 2);
      if (uxTemPadrao(op)) uxValorTexto(op, uxValorPadrao(op), novo.vp, sizeof novo.vp);
    }
    if ((pgLista() || r2Vale()) && !novo.vp[0] && uxTemPadrao(op)) uxValorTexto(op, uxValorPadrao(op), novo.vp, sizeof novo.vp);
    if (ina) vis = req >= 0 ? "OK para ver o que falta" : NULL;
    if (vis) snprintf(novo.dica, sizeof novo.dica, "%s", pgTexto(vis, tp == AJL_ACAO ? "Abrir" : "Confirmar"));
    if (triSegElegivel(op) && !ina) snprintf(novo.dica2, sizeof novo.dica2, "%s", pgTexto("Segure OK para desconectar", ""));
    if (!pgPt() && novo.dica2[0] && i18n("Segure OK para desconectar")[0] == 'S') novo.dica2[0] = 0;
  }
  if (pgLista() && !pgV.util) novo.nDesc = pgQuebrar(TXT_VOD_21R, desc, triU(1380), novo.desc, 2);
  else novo.nDesc = pgQuebrar(est21 ? TXT_VOD_23M : TXT_VOD_21R, desc, est21 ? fminf(824.0f, w) : fminf(780.0f, w), novo.desc, novo.nota ? 2 : novo.aviso[0] ? 4 : est21 ? 5 : pgV.util == TRI_U_DIAG ? 3 : r2Vale() ? 4 : 2);
  novo.e.rot[sizeof novo.e.rot - 1] = 0;
  if (r2Ativo() && novo.e.H > 0) {   // menus, "Mais N opções", Controle parental e Diagnostico
    static const short PAR[TRI_P_N] = { [TRI_P_INFANTIL] = PC_TRI_INFANTIL, [TRI_P_TRAVAR] = PC_TRI_TRAVA, [TRI_P_PIN] = PC_TRI_PIN, [TRI_P_REMOVER_PIN] = PC_TRI_PIN_REM, [TRI_P_PERFIL] = PC_TRI_ALVO,
      [TRI_P_TEMPO] = PC_TRI_TEMPO, [TRI_P_IDADE] = PC_TRI_CLASSE, [TRI_P_BUSCA] = PC_TRI_BUSCA, [TRI_P_COMPRAS] = PC_TRI_COMPRAS, [TRI_P_FILMES] = PC_TRI_FILMES };
    int i = -40 - l->op;
    if (l->item >= 0 && TELA[l->item].tipo != IT_MAIS && TELA[l->item].tipo != IT_OPC) pgPecaPor(&novo.e, l->item, -1);
    else if (l->item >= 0 && TELA[l->item].tipo == IT_MAIS) novo.e.opFoco = -1;
    else if (l->item < 0 && l->op > -60) {
      novo.e.peca = (short)pcParental(l->op == -20 || (i >= 0 && i < TRI_P_PERFIL)); novo.e.menu = -1;
      novo.e.opFoco = i >= 0 && i < TRI_P_N ? PAR[i] : -1;
      if (r2Vale()) novo.e.H = PV_HP;
    }
  }
  novo.pv = pvChaveDe(&novo.e);
  // O mesmo item com outro texto (um ajuste ligado) tambem funde; o que ficou igual nao pisca,
  // e a leitura que muda sozinha (progresso) troca direto.
  if (chave0 != novo.chave || q->est21 != novo.est21 ||
      (!pgLista() && l->op >= 0 && ajTipo(l->op) != AJL_LER && ajTipo(l->op) != AJL_ACAO && (!pgMesmaDesc(q, &novo) || strcmp(q->v1, novo.v1) || strcmp(q->dica, novo.dica)))) {
    pgIAntA = (pgInT >= 1 ? 1 : pgEntraT(pgInT)) * pgDim;
    pgIAnt = *q; pgInT = 0; pgDim = 1;
  }
  *q = novo;
  if (pgLista() && !pgV.util) pgV.l[pgV.foco].ext = pgExtDe(q);
}

// --- FUNDO -------------------------------------------------------------------------------
static void pgIlhaMat(GfxRect r, float raio, float a) { if (a > 0.004f) ajIlha(r, triU(raio), a, 0); }

// --- O MENU / TRILHO ---------------------------------------------------------------------
static const float PG_MENU_Y[12] = { 263, 319, 375, 431, 522, 578, 634, 690, 781, 837, 893, 949 };
static const float PG_TRILHO_Y[12] = { 268, 324, 380, 436, 516, 572, 628, 684, 764, 820, 876, 932 };
static const char *pgSecNome(int j) {
  if (j == nSecoes) return i18n("Controle parental");
  if (j == 2) return pgTexto("Fontes e add-ons", TELA[secIni[2]].titulo);
  return i18n(TELA[secIni[j]].titulo);
}
static float pgSecY(int j, float p) {
  int k = j < 12 ? j : 11;
  return PG_MENU_Y[k] + (PG_TRILHO_Y[k] - PG_MENU_Y[k]) * p;
}
static float pgNomes(void) { return 1.0f - pgSuave(pgP / 0.5f); }   // o conteudo da raiz
static GfxRect pgMenuR(void) { if (r2Ativo()) { GfxRect c[4]; r2Colunas(1, c); return c[0]; } return pgR(48, 120, 400.0f - 296.0f * pgProf(), 880); }
static GfxRect pgSecLinha(int j) {
  float p = pgProf(), y = pgSecY(j, p);
  return pgR(64, y - 28, 368.0f - 296.0f * p, 56);
}
static void pgMenu(float g0) {
  float p = pgProf(), nomes = pgNomes(), dx = pgDx();
  int j, corrente = triUtil == TRI_U_PARENTAL || (pgDest == 0 && triParental(triSecFoco)) ? nSecoes : pgDest ? secAtual : triSecFoco;
  int naRaiz = pgDest == 0, livre = triNavPonteiroLivre();
  gfx_opacidade_grupo = g0;
  if (r2Ativo()) { r2Secoes(pgMenuR(), 1); return; }
  if (nomes > 0.01f) {
    pgTx(TXT_VOD_40B, i18n("Ajustes"), dx + triU(80), triU(170), PG_FG, triU(330), nomes);
    for (j = 0; j < 3; j++) pgTx(TXT_VOD_16M, i18n(triGrupoNome(j)), dx + triU(80), triU(j == 0 ? 220 : j == 1 ? 479 : 738), PG_FG, triU(330), 0.66f * nomes);
  }
  if (p > 0.4f) pgIcCor("aj_sliders-horizontal", dx + triU(100), triU(188), 26, PG_FG, 0.66f * pgSuave((p - 0.4f) / 0.6f));
  for (j = 0; j <= nSecoes && j < 12; j++) {
    GfxRect r = pgSecLinha(j);
    int cor = j == corrente;
    float f = foco_vivo(pgDono + PGD_MENU, j, naRaiz && !ajFolhaVisivel() && !registro_legal_aberto() && triIlha == TRI_SECOES && j == triSecFoco), fc = foco_vivo(pgDono + PGD_COR, j, cor);
    const char *ic = j == nSecoes ? "aj_shield" : TELA[secIni[j]].icone;
    float yc = r.y + r.h * 0.5f;
    if (f > 0.004f) pgFocoNeutro(r, triU(16), f);
    pgIcCor(ic, dx + triU(92 + 8 * p), yc, 26, PG_FG, 0.66f + 0.34f * fmaxf(f, fc * p));
    if (nomes > 0.01f) pgTx(cor && naRaiz && triIlha == TRI_ATALHOS ? TXT_VOD_22B : TXT_VOD_22M, pgSecNome(j), dx + triU(118), yc, PG_FG, triU(300), nomes * (0.88f + 0.12f * fmaxf(f, fc)));
    if (livre && !triUtil) ponteiro_alvo(r.x, r.y, r.w, r.h, triPontSecao, triPontSecaoAbrir, j, 0);
  }
}

// --- O ALTO: OS ATALHOS E O CAMINHO ------------------------------------------------------
// Ate onde o alto pode ir: 20 px antes da ilha como ela esta desenhada agora (o
// filme guardado, o medidor e o aviso alargam a pilula para a esquerda). O modal
// da ilha cobre a tela por cima e nao aperta a fila: fica valendo a ultima.
static float pgAltoFim(void) {
  static float ultimo;
  float tela = NV_LAYOUT_REAL_W - 48.0f, e = gfx_escala_ui(), x, y, w, h;
  if (!ajustes_relogio_ligado() || !ilha_rect(&x, &y, &w, &h) || x * e <= NV_LAYOUT_REAL_W * 0.5f) ultimo = tela;
  else if (h <= 90.0f) ultimo = fminf(tela, x * e - 20.0f);
  else if (ultimo <= 0 || ultimo > tela) ultimo = tela;
  return triPx(ultimo);
}
#define PG_CHIP_PAD   22.0f
#define PG_CHIP_PAD_M 12.0f   // o respiro minimo da pilula quando a ilha cresce
#define PG_CHIP_VAO   4.0f
// Os cinco atalhos em `livre`: primeiro cede o respiro das pilulas; se ainda nao
// couber, os rotulos sao cortados na ordem de PG_CHIP_CEDE, menos o que tem o foco
// (f); o "Avançado · Ligado" e o ultimo, porque diz um estado. `fixo` e o
// icone e a contagem, que nunca saem. Devolve o respiro; teto e a largura maxima de
// cada rotulo.
static const int PG_CHIP_CEDE[TRI_C_N] = { TRI_C_DIF, TRI_C_TOUR, TRI_C_BUSCA, TRI_C_PRESETS, TRI_C_AV };
static float pgChipsCaber(const float *rot, const float *fixo, const float *f, int n, float livre, float *teto) {
  float soma = PG_CHIP_VAO * (n - 1), pad;
  int i, k;
  for (i = 0; i < n; i++) { soma += rot[i] + fixo[i]; teto[i] = rot[i]; }
  pad = triClamp((livre - soma - PG_CHIP_PAD) / (2.0f * n - 1.0f), PG_CHIP_PAD_M, PG_CHIP_PAD);
  soma += PG_CHIP_PAD + (2.0f * n - 1.0f) * pad;   // o 1.o respiro nao cede: o icone fica na coluna
  if (soma <= livre + 0.5f) return pad;
  // Um rotulo cede quase tudo antes do seguinte: melhor um cortado que tres.
  for (soma -= livre, k = 0; k < 2 * n && soma > 0.5f; k++) {
    float d;
    i = PG_CHIP_CEDE[k % n];
    d = fminf(soma, fmaxf(0, teto[i] - (k < n ? 128.0f : 72.0f)) * (1.0f - f[i]));
    teto[i] -= d; soma -= d;
  }
  return pad;
}
// O rotulo cortado letra a letra: por palavra ("Diferentes do…") sobrava um buraco
// antes da contagem. Guarda o ultimo corte de cada atalho; so mede quando muda.
static const char *pgChipCorte(int i, TxtEstilo e, const char *s, float larg) {
  static struct { char de[96], out[100]; float larg; TxtEstilo e; } c[TRI_C_N];
  size_t n = strlen(s);
  if (c[i].out[0] && c[i].larg == larg && c[i].e == e && !strcmp(c[i].de, s)) return c[i].out;
  snprintf(c[i].de, sizeof c[i].de, "%s", s); c[i].larg = larg; c[i].e = e;
  do {
    do n--; while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80);
    while (n > 0 && s[n - 1] == ' ') n--;
    snprintf(c[i].out, sizeof c[i].out, "%.*s…", (int)n, s);
  } while (n > 1 && (float)txt_largura_familia(e, c[i].out, txt_fonte_interface()) > larg);
  return c[i].out;
}
static void pgChips(float g0, float a) {
  static const char *const icones[] = { "aj_search", "aj_sliders-horizontal", "aj_wand-sparkles", "aj_rotate-ccw", "aj_sparkles" };
  static const char *const rot[] = { "Buscar ajuste", "Avançado", "Predefinições", "Diferentes do padrão", "O que o Nuvio faz?" };
  static char t[TRI_C_N][96];
  char cont[TRI_C_N][16];
  float x = pgDx() + triU(452), ar, ag, ab, f[TRI_C_N], wt[TRI_C_N], fixo[TRI_C_N], teto[TRI_C_N], pad;
  int i, r8, g8, b8, tinta = ajTinta();
  static int difs;
  if (a <= 0.01f) return;
  if (pgQuadros % 30 == 1 || pgSujo) difs = uxContarDiferencas();
  ajustes_acento(&ar, &ag, &ab);
  ajAcento8(&r8, &g8, &b8);
  gfx_opacidade_grupo = g0 * a;
  for (i = 0; i < TRI_C_N; i++) {
    int av = i == TRI_C_AV && lig(AJ_AVANCADAS);
    f[i] = foco_vivo(pgDono + PGD_CHIP, i, triIlha == TRI_CHIPS && !triUtil && i == triChip && !ilha_relogio_focado());
    snprintf(t[i], sizeof t[i], "%s", i18n(rot[i]));
    if (av) snprintf(t[i], sizeof t[i], "%s · %s", i18n(rot[i]), i18n("Ligado"));
    cont[i][0] = 0;
    if (i == TRI_C_DIF && difs) snprintf(cont[i], sizeof cont[i], " · %d", difs);
    // o negrito alarga a pilula: ela cresce com o foco e as vizinhas acompanham
    wt[i] = anim_mistura((float)txt_largura_familia(TXT_VOD_22M, t[i], txt_fonte_interface()), (float)txt_largura_familia(TXT_VOD_22B, t[i], txt_fonte_interface()), f[i]);
    fixo[i] = (i == TRI_C_BUSCA ? 34.0f : 0) + (cont[i][0] ? 4.0f + (float)txt_largura_familia(TXT_VOD_22M, cont[i], txt_fonte_interface()) : 0);
  }
  pad = pgChipsCaber(wt, fixo, f, TRI_C_N, pgAltoFim() - x, teto);
  x += PG_CHIP_PAD - pad;   // a pilula aperta por fora: a lupa nao sai da coluna do conteudo
  for (i = 0; i < TRI_C_N; i++) {
    float w = 2.0f * pad + fixo[i] + teto[i], tx = i == TRI_C_BUSCA ? 34.0f : 0, tt = pgTinta(f[i]);
    // o corte anda de 8 em 8: a ilha crescendo nao faz uma textura por quadro
    float corte = teto[i] < wt[i] - 0.5f ? fmaxf(8.0f, floorf(teto[i] / 8.0f) * 8.0f) : 0;
    PgCor base = i == TRI_C_AV && lig(AJ_AVANCADAS) ? PG_COR(r8, g8, b8) : PG_COR(PG_FG), esc = { tinta, tinta, tinta };
    GfxRect r = { x, triU(35), w, triU(56) };
    if (f[i] > 0.004f) ajPilulaAcento(r, r.h * 0.5f, f[i]);
    if (i == TRI_C_BUSCA) pgIcCor(icones[i], x + pad + 12, r.y + r.h * 0.5f, 24, PG_RGB(pgMist(PG_COR(PG_FG), esc, tt)), 1);
    TxtEstilo est = f[i] > 0.5f ? TXT_VOD_22B : TXT_VOD_22M;
    pgTx(est, corte > 0 ? pgChipCorte(i, est, t[i], corte) : t[i], x + pad + tx, r.y + r.h * 0.5f, PG_RGB(pgMist(base, esc, tt)), 0, 1);
    if (cont[i][0]) pgTx(TXT_VOD_22M, cont[i], x + pad + 4.0f + tx + teto[i], r.y + r.h * 0.5f, PG_RGB(pgMist(PG_COR(PG_FG), esc, tt)), 0, 0.66f + 0.04f * tt);
    if (a > 0.9f && triNavPonteiroLivre()) ponteiro_alvo(r.x, r.y, r.w, r.h, triPontChip, NULL, i, 0);
    x += w + PG_CHIP_VAO;
  }
}
static void pgCaminho(float g0, float a) {
  static char cur[4][128], ant[4][128];
  static int nc, na, claro0;
  static float t = 1, antA;
  const char *p[4];
  int n = 0, i, claro = pgV.est21, k, igual;
  float x = pgDx() + triU(r2Ativo() ? 160 : 212), y = triU(r2Ativo() ? 58 : 63), fim = fminf(triPx(NV_LAYOUT_REAL_W - 260.0f), pgAltoFim()), xc = x, sai, entra;
  if (a <= 0.01f) { nc = 0; return; }
  p[n++] = i18n("Ajustes");
  if (pgV.util == TRI_U_PARENTAL) {
    p[n++] = i18n("Controle parental");
    if (pgV.grupo >= 0) p[n++] = pgV.tit;
  } else if (pgV.util == TRI_U_DIAG) { p[n++] = pgSecNome(secAtual); p[n++] = pgV.tit; }
  else {
    p[n++] = pgSecNome(pgV.sec);
    if (pgV.sub >= 0) p[n++] = pgV.tit;
  }
  for (igual = n == nc, i = 0; igual && i < n; i++) igual = !strcmp(p[i], cur[i]);
  if (!igual) {   // so o trecho que mudou troca
    antA = nc ? pgEntraT(t) : 0; t = nc ? 0 : 1; na = nc; claro0 = claro;
    memcpy(ant, cur, sizeof ant);
    for (nc = n, i = 0; i < n; i++) snprintf(cur[i], sizeof cur[i], "%s", p[i]);
  } else if (t < 1) t = anim_dt_quadro > 0 ? fminf(1, t + anim_dt_quadro * 1000.0f / NV_MOTION_SETTINGS_SCENE_MS) : 1;
  sai = antA * pgSaiT(t); entra = t >= 1 ? 1 : pgEntraT(t);
  gfx_opacidade_grupo = g0 * a;
  for (k = 0; k < na && k < n && !strcmp(ant[k], cur[k]); k++) ;
  for (i = 0; i < n; i++) {
    float f = foco_vivo(pgDono + PGD_CAM, i, i == n - 1), e = i < k ? 1 : entra, w;
    if (i == k) xc = x;
    if (i && i <= k) { float v = i < k ? 1 : na > k && t < 1 ? fmaxf(entra, sai) : entra; pgIcCor("aj_chevron-right", x - 22, y, 20, PG_MUDO, (claro ? 1 : 0.9f) * v); }
    else if (i) pgIcCor("aj_chevron-right", x - 22, y, 20, PG_MUDO, (claro ? 1 : 0.9f) * e);
    w = pgTx(TXT_VOD_22M, cur[i], x, y, PG_RGB(pgMist(claro ? PG_COR(PG_MUDO) : PG_COR(PG_FG), PG_COR(PG_FG), f)), i == n - 1 ? floorf((fim - x) / 8.0f) * 8.0f : 420, (claro ? 1 : 0.66f + 0.34f * f) * e);
    if (e <= 0.004f) w = (float)txt_largura_familia(TXT_VOD_22M, cur[i], txt_fonte_interface());
    x += w + 44.0f;
  }
  if (n == k) xc = x;
  if (t < 1 && sai > 0.004f) for (i = k, x = xc; i < na; i++) {
    int ult = i == na - 1;
    if (i > k || n == k) pgIcCor("aj_chevron-right", x - 22, y, 20, PG_MUDO, (claro0 ? 1 : 0.9f) * sai);
    x += pgTx(TXT_VOD_22M, ant[i], x, y, PG_FG, ult ? floorf((fim - x) / 8.0f) * 8.0f : 420, (ult ? 1 : 0.66f) * sai) + 44.0f;
  }
  if (a > 0.9f && triSubmenu >= 0 && !triUtil && triNavPonteiroLivre())
    ponteiro_alvo(pgDx() + triU(212), triU(35), triU(420), triU(56), NULL, triPontSubVoltar, 0, 0);
}

// --- AS LINHAS ---------------------------------------------------------------------------
// O interruptor das pranchas: trilho verde ligado, cinza desligado, o icone da
// opcao dentro do botao branco. Ligado #27AF74, desligado #505865; sobre a linha
// branca #16835B e #798293.
static void pgInterruptor(const PgLin *l, float xd, float yc, float b, float a) {   // b: 1 = sobre a linha branca
  float on = l->op >= 0 ? anim_clamp(aj2PilulaOn(l->op, l->liga), 0, 1) : l->liga ? 1.0f : 0.0f;
  float cr = 39 - 17 * b, cg = 175 - 44 * b, cb = 116 - 25 * b, dr = 80 + 41 * b, dg = 88 + 42 * b, db = 101 + 46 * b;
  GfxRect r = { xd - 56, yc - 16, 56, 32 };
  if (l->trava) on = 0;
  gfx_cor(r, 0.5f, (dr + (cr - dr) * on) / 255, (dg + (cg - dg) * on) / 255, (db + (cb - db) * on) / 255, a);
  gfx_cor((GfxRect){ r.x + 3 + 24 * on, yc - 13, 26, 26 }, 0.5f, 1, 1, 1, a);
  pgIcCor(l->trava ? "aj_lock" : l->ic, r.x + 16 + 24 * on, yc, 16, (int)(80 + (22 - 80) * on), (int)(88 + (131 - 88) * on), (int)(101 + (91 - 101) * on), a);
}
static void pgSenseIc(float cx, float cy, float lado, float a) {   // a marca sai pronta de uma miniatura
  if (!pvGota.fbo) {
    float esc = gfx_px_por_unidade() * 2, g0 = gfx_opacidade_grupo;
    if (!gfx_mini_alvo(&pvGota, (int)ceilf(26 * esc), (int)ceilf(26 * esc))) return;
    gfx_opacidade_grupo = 1;
    gfx_mini_comecar(&pvGota, 0, 0, esc); pvIcSense(0, 0, 26, 1); gfx_mini_terminar();
    gfx_opacidade_grupo = g0;
  }
  gfx_mini_desenhar(&pvGota, (GfxRect){ cx - lado * 0.5f, cy - lado * 0.5f, lado, lado }, 0, a);
}
// Onde a linha i esta agora, com a rolagem e as que abrem e fecham.
static GfxRect pgLinhaR(const PgVista *v, int i, GfxRect ilha, float dy) {
  const PgLin *l = &v->l[i];
  float y = v == &pgV ? pgY[i] - pgRol : l->y - pgAntRol, h = v == &pgV ? pgH[i] : l->h + l->ext;
  return (GfxRect){ ilha.x + triU(16), ilha.y + triU(y) + dy, ilha.w - triU(32), triU(h) };
}
// A borda da janela: a linha entra e sai apagando, sem corte.
static float pgBorda(float y, float h, float resto) {
  return triClamp((y - 56.0f) / 30.0f, 0, 1) * triClamp((904.0f - 60.0f * resto - y - h) / 30.0f, 0, 1);
}
// O aviso do inspetor: em ambar com o elo; o que deu certo vai em cinza com o visto.
static void pgAviso(const PgInsp *q, float x, float yc, float w, float a) {
  if (q->avisoTom == 2) { pgIcCor("aj_check", x + 11, yc, 22, PG_MUDO, a); pgTx(TXT_VOD_18M, q->aviso, x + 34, yc, PG_MUDO, w - 34, a); }
  else { pgIcCor("aj_link", x + 11, yc, 22, PG_AVISO, a); pgTx(TXT_VOD_18M, q->aviso, x + 34, yc, PG_AVISO, w - 34, a); }
}
// A explicacao embutida na linha em foco (L4TDnS): texto, Agora, Padrao, Vale para.
static void pgLinhaExp(GfxRect r, const PgInsp *q, float a) {
  float x = r.x + triU(20), y = r.y + triU(66), fim = r.x + r.w - triU(20);
  int i;
  if (a <= 0.01f) return;
  for (i = 0; i < q->nDesc; i++) { pgTx(TXT_VOD_21R, q->desc[i], x, y, PG_FG, fim - x, 0.88f * a); y += triU(29.4f); }
  y += triU(6.6f);
  if (!q->nDesc) y += triU(29.4f);
  if (q->aviso[0]) { pgAviso(q, x, y, fim - x, a); y += triU(39); }
  { const char *f[3][2] = { { q->r1, q->v1 }, { i18n("Padrão"), q->vp }, { q->r2, q->v2 } };
    for (i = 0; i < 3; i++) if (f[i][1][0] && x < fim) {
      x += pgTx(TXT_VOD_16M, f[i][0], x, y, PG_FG, 200, 0.66f * a) + 9.0f;
      x += pgTx(TXT_VOD_22M, f[i][1], x, y, PG_FG, fim - x, a) + 24.0f;
    } }
}
// 1 = a linha em foco e branca (nivel de edicao); 0 = neutra.
static int pgFocoBranco(int est21) { return est21 && ajustes_foco_branco(); }
static void pgLinha(const PgVista *v, int i, GfxRect ilha, float dy, float a, float f, int forte) {
  static const PgCor FG = { PG_FG }, TX = { PG_TX }, MUDO = { PG_MUDO }, ESC = { PG_ESC }, ESC2 = { PG_ESC2 };
  const PgLin *l = &v->l[i];
  GfxRect r = pgLinhaR(v, i, ilha, dy);
  int branca = pgFocoBranco(v->est21), c21 = v->est21, dois = !pgLista() && l->h < 70.0f, k = pgChaveLin(l);
  float ab = v == &pgV ? pgAb[i].v : l->ext > 0 ? 1 : 0, tt = branca ? pgTinta(f * gfx_opacidade_grupo) : 0;   // a placa que ainda acende com a lista tambem nao engole o texto
  float yc = r.y + (pgLista() ? anim_mistura(triU(l->h) * 0.5f, triU(28.5f), ab) : r.h * 0.5f), xd = r.x + r.w - triU(20), x = r.x + triU(62), al = l->trava ? 0.55f + 0.17f * f : 1.0f, maxW;
  if (f > 0.004f) {
    if (branca) gfx_cor(r, triU(16) / r.h, PG_C(NV_C_FOCUS_ROW_BG), a * f);
    else pgFocoNeutro(r, triU(16), a * f);
  }
  if (ab > 0.4f && pgLista()) {
    float e = a * pgLarg() * triClamp((ab - 0.4f) / 0.5f, 0, 1);
    if (k == pgI.chave) pgLinhaExp(r, &pgI, e * (pgInT >= 1 ? 1 : pgEntraT(pgInT)));
    else if (k == pgIAnt.chave) pgLinhaExp(r, &pgIAnt, e * pgIAntA * pgSaiT(pgInT));
  }
  if (l->sense) pgSenseIc(r.x + triU(33), yc, 26, a * al);
  else pgIcCor(l->ic, r.x + triU(33), yc, 26, PG_RGB(pgMist(FG, ESC, tt)), a * al * anim_mistura(c21 ? 0.92f : 0.88f, 1, f));
  if (l->chev) {   // a de "Mais opções" vira fundindo
    float up = v == &pgV && l->ic && !strcmp(l->ic, "aj_settings-2") ? foco_vivo(pgDono + PGD_CHEV, k, l->chev == 2) : l->chev == 2;
    int j;
    for (j = 0; j < 2; j++) {
      const char *ch = j ? "aj_chevron-up" : "aj_chevron-right";
      float ac = a * (j ? up : 1 - up);
      if (ac <= 0.004f) continue;
      if (c21) pgIcCor(ch, xd - 12, yc, 24, PG_RGB(pgMist(MUDO, ESC2, tt)), ac);
      else pgIcCor(ch, xd - 11, yc, 22, PG_FG, ac * 0.66f);
    }
    xd -= c21 ? 36 : 38;
  }
  if (l->liga >= 0) { pgInterruptor(l, xd, yc, tt, a); xd -= 56 + 16; }
  else {
    if (l->trava) { pgIcCor("aj_lock", xd - 11, yc, 22, PG_RGB(pgMist(MUDO, ESC2, tt)), a); xd -= 34; }
    if (l->val[0]) {
      TxtEstilo e = c21 ? TXT_VOD_20M : TXT_VOD_22M;
      float mw = fmaxf(120.0f, xd - x - (float)txt_largura_familia(TXT_VOD_22M, l->rot, txt_fonte_interface()) - 24.0f);
      if (c21) xd -= pgTxD(e, l->val, xd, yc, PG_RGB(pgMist(MUDO, ESC2, tt)), mw, a * anim_mistura(al, 1, tt)) + 20;
      else xd -= pgTxD(e, l->val, xd, yc, PG_FG, mw, a * al * 0.66f) + 20;
      if (l->marca == 1) { pgSenseIc(xd + 4, yc, 18, a); xd -= 22; }
      else if (l->marca == 2) { gfx_cor((GfxRect){ xd + 3, yc - 4, 8, 8 }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_BCC5D3FF), a); xd -= 18; }
    }
  }
  maxW = xd - x;
  { TxtEstilo e = forte || (f > 0.5f && c21) ? TXT_VOD_22B : TXT_VOD_22M;
    if (l->sub[0]) {
      pgTx(e, l->rot, x, yc - 12, PG_RGB(pgMist(TX, ESC, tt)), maxW, a * al);
      pgTx(TXT_VOD_16M, l->sub, x, yc + 15, PG_RGB(pgMist(MUDO, ESC2, tt)), maxW, a * al);
    } else {
      float um = l->h > 70.0f ? 0 : dois ? 1 - triClamp((ab - 0.25f) / 0.2f, 0, 1) : 1, dd = l->h > 70.0f ? 1 : dois ? triClamp((ab - 0.35f) / 0.25f, 0, 1) : 0;
      if (um > 0.01f) pgTx(e, l->rot, x, yc, PG_RGB(pgMist(FG, ESC, tt)), maxW, a * al * um);
      if (dd > 0.01f) {   // dois tons prontos; a troca cai no meio da placa
        if (tt > 0.5f) txt_bloco_corta_bruto(TXT_VOD_22B, l->rot, PG_ESC, x, yc - 29, maxW, 29, a * al * dd, 2);
        else txt_bloco_corta_bruto(TXT_VOD_22B, l->rot, PG_TX, x, yc - 29, maxW, 29, a * al * dd, 2);
      }
    } }
}
static int pgHistFoco = -1;   // Diagnostico: a acao em foco no que o Sense mudou
static int pgPnFocado(void);
static void pgPontPar(int i, int b) {
  (void)b;
  if (!triUtil || uxEditor) return;
  triIlha = TRI_LISTA; focoIndice = 0; pgSujo = 1;
  if (i <= -60) { triLinha = -60 - i; pgHistFoco = -1; }
  else if (i <= -40) triLinha = -40 - i; else pgParVolta = -20 - i;
}
static int pgAntResto; static float pgAntRestoA;
static void pgListaCorpo(const PgVista *v, float g0, float a, GfxRect ilha, float dy, int viva) {
  int i, esta = v == &pgV, ed = pgPnFocado() || (uxEditor && uxOp >= 0), folha = ajFolhaVisivel() || registro_legal_aberto() || ilha_relogio_focado();
  float rol = esta ? pgRol : pgAntRol, rA = esta ? pgRestoA : pgAntRestoA;
  int resto = esta ? pgResto : pgAntResto;
  if (a <= 0.01f) return;
  gfx_opacidade_grupo = g0 * a;
  if (v->est21) {
    pgTx(txt_largura_familia(TXT_VOD_38B, v->tit, txt_fonte_interface()) > triU(470) ? TXT_VOD_34B : TXT_VOD_38B, v->tit, ilha.x + triU(36), ilha.y + triU(52) + dy, PG_TX, ilha.w - triU(72), 1);
    pgTx(TXT_VOD_20M, v->leg, ilha.x + triU(36), ilha.y + triU(100 - rol) + dy, PG_MUDO, ilha.w - triU(72), triClamp(1 - rol / 24.0f, 0, 1));
  } else pgTx(TXT_VOD_40B, v->tit, ilha.x + triU(36), ilha.y + triU(52) + dy, PG_FG, ilha.w - triU(72), 1);
  for (i = 0; i < v->n; i++) {
    const PgLin *l = &v->l[i];
    int foco = i == v->foco && (!esta || (viva && triIlha == TRI_LISTA && !focoIndice)), fora = esta && foco && (folha || ed);
    // Fora da tela tambem: quem saiu volta apagado, e nao no meio do caminho.
    float f = esta ? foco_vivo(&pgV, pgChaveLin(l), foco && !fora) : (float)foco, y, h, b;
    GfxRect r = pgLinhaR(v, i, ilha, dy);
    y = (r.y - dy - ilha.y) / triU(1); h = r.h / triU(1);
    b = pgBorda(y, h, rA);
    if (l->cab[0]) { float c = pgBorda(y - 42.0f, 42.0f, rA) * (esta ? pgAb[i].a : 1); gfx_opacidade_grupo = g0 * a; pgTx(TXT_VOD_16M, l->cab, ilha.x + triU(36), r.y - triU(18.0f), PG_FG, ilha.w - triU(72), 0.66f * c); }
    if (esta) b *= pgAb[i].a;
    if (b <= 0.004f) continue;
    gfx_opacidade_grupo = g0 * a * b;
    pgLinha(v, i, ilha, dy, 1, f, fora);   // o editor (ou a folha) e o dono do foco: a linha fica em negrito, sem placa
    if (b < 0.9f) continue;
    if (viva && ajPontLista && l->item >= 0) ponteiro_alvo(r.x, r.y, r.w, r.h, ajPonteiroItem, NULL, l->item, 0);
    else if (viva && ajPontUtil && l->item < 0) ponteiro_alvo(r.x, r.y, r.w, r.h, pgPontPar, NULL, l->op, 0);
  }
  if (esta && pgSaemT < 1) for (i = 0; i < pgSaem.n; i++) {
    GfxRect r = pgLinhaR(&pgSaem, i, ilha, dy);
    gfx_opacidade_grupo = g0 * a * pgSaiT(pgSaemT) * pgBorda((r.y - ilha.y) / triU(1), r.h / triU(1), rA);
    if (gfx_opacidade_grupo <= 0.004f) continue;
    pgLinha(&pgSaem, i, ilha, dy, 1, 0, 0);
    if (pgSaem.l[i].cab[0]) pgTx(TXT_VOD_16M, pgSaem.l[i].cab, ilha.x + triU(36), r.y - triU(18.0f), PG_FG, ilha.w - triU(72), 0.66f);
  }
  if (resto && rA > 0.004f) {
    char b[96];
    float y = ilha.y + triU(836);
    gfx_opacidade_grupo = g0 * a * rA;
    snprintf(b, sizeof b, pgTexto(resto == 1 ? "Mais %d opção abaixo" : "Mais %d opções abaixo", "%d opções"), resto);
    pgIcCor("aj_chevrons-down", ilha.x + triU(49), y, 24, PG_MUDO, 1);
    pgTx(TXT_VOD_20M, b, ilha.x + triU(78), y, PG_MUDO, 0, 1);
  }
}

// So o que o inspetor registrar recebe o ponteiro; fora dele, um anteparo (uma
// camada sem alvo ali faria o clique valer OK e gravar o rascunho).
static void pgCamada(void) {
  ponteiro_camada();
  ponteiro_alvo(0, 0, (float)NV_TELA_W, (float)NV_TELA_H, NULL, NULL, 0, 0);
}
#include "ajustes_tri_painel.inc"
// --- O INSPETOR (desenho) -------------------------------------------------------------------
static float pgInspFatosY(const PgInsp *q) { return 622 + 29.4f * (q->nDesc > 1 ? q->nDesc - 1 : 0); }
static int pgMesmaDesc(const PgInsp *q, const PgInsp *o) {
  int i;
  if (q->nDesc != o->nDesc) return 0;
  for (i = 0; i < q->nDesc; i++) if (strcmp(q->desc[i], o->desc[i])) return 0;
  return 1;
}
// O corpo do inspetor (o titulo e pgTitI). `o` e a outra cena da troca: o que as
// duas dizem igual e desenhado uma vez, inteiro, pela que entra; so o que muda
// acende e apaga. k = quanto do que muda; sai = esta e a que vai embora.
static void pgInspTexto(const PgInsp *q, const PgInsp *o, GfxRect m, float g0, float a, float k, float dy, int sai) {
  float x = m.x + triU(36), w = m.w - triU(72), y;
  int i, mesmoY, mudou = o && o->est21 != q->est21;
#define PG_FIXO(igual) (o && (igual) ? (sai ? 0 : 1) : k)
#define PG_ROT(igual)  (mudou || (o && !(igual)) ? k : sai ? 0 : 1)   // rotulos: nem com a tecla presa apagam
  if (a <= 0.01f || (sai && k <= 0.01f)) return;
  if (mudou) o = NULL;
  gfx_opacidade_grupo = g0 * a;
  if (q->est21) {
    float d = PG_FIXO(pgMesmaDesc(q, o)), dv = PG_FIXO(!strcmp(q->v1, o->v1) && !strcmp(q->r1, o->r1)), dd = PG_FIXO(!strcmp(q->dica, o->dica)), fixo = PG_ROT(1), dp = PG_FIXO(!strcmp(q->vp, o->vp));
    for (i = 0; i < q->nDesc; i++) pgTx(TXT_VOD_23M, q->desc[i], x, m.y + triU(541 + 29.4f * i) + dy * (1 - d), 223, 226, 235, 0, d);
    if (q->aviso[0]) {
      float ya = m.y + triU(541 + 29.4f * q->nDesc + 14) + dy;
      pgAviso(q, x, ya, w, k);
    }
    if (q->nNota) {   // a faixa de origem, com a marca do Sense ou da pessoa
      GfxRect f = { x, m.y + triU(602) + dy, w, triU(q->nNota > 1 ? 80 : 56) };
      float yf = f.y + f.h * 0.5f;
      ajNeutro(f, triU(16), 0.06f, AJ_CHIP_SOL, k);
      if (q->nota == 1) pgSenseIc(x + 26, yf, 22, k); else pgIcCor("aj_user-round", x + 26, yf, 22, PG_FG, 0.88f * k);
      for (i = 0; i < q->nNota; i++) pgTx(TXT_VOD_20M, q->notaTx[i], x + 50, yf + 29.0f * (i - (q->nNota - 1) * 0.5f), PG_FG, w - 70, 0.88f * k);
    }
    gfx_cor((GfxRect){ x, m.y + triU(698), w, 1 }, 0, 1, 1, 1, 0.125f * fixo);
    y = m.y + triU(740);
    if (q->vp[0]) { float l = (float)txt_largura_familia(TXT_VOD_20M, i18n("Padrão"), txt_fonte_interface()); pgTx(TXT_VOD_20M, i18n("Padrão"), x + triU(500), y, PG_MUDO, triU(130), dp); pgTx(TXT_VOD_23M, q->vp, x + triU(500) + fmaxf(l + 20, triU(120)), y - 1, PG_TX, w - triU(630), dp); }
    pgTx(TXT_VOD_20M, q->r1, x, y, PG_MUDO, triU(200), PG_ROT(!strcmp(q->r1, o->r1)));
    pgTx(TXT_VOD_23M, q->v1, x + triU(210), y - 1, PG_TX, w - triU(210), dv);
    y = m.y + triU(803);
    pgTx(TXT_VOD_20M, pgTexto("Controle remoto", "Controle"), x, y, PG_MUDO, triU(204), fixo);
    if (q->dica[0]) {
      float dv2 = PG_ROT(o->dica[0] != 0);
      pgIcCor("aj_circle-check", x + triU(222), y + 1, 24, PG_MUDO, dv2);
      pgTx(TXT_VOD_21M, q->dica, x + triU(248), y - 1, PG_TX, triU(350), dd);
      pgIcCor("aj_undo-2", x + triU(626), y, 24, PG_MUDO, dv2);
      pgTx(TXT_VOD_21M, i18n("Voltar"), x + triU(652), y - 1, PG_TX, w - triU(652), dv2);
    } else {
      pgIcCor("aj_undo-2", x + triU(222), y, 24, PG_MUDO, dd);
      pgTx(TXT_VOD_21M, i18n("Voltar"), x + triU(248), y - 1, PG_TX, triU(350), dd);
    }
    if (q->dica2[0]) pgTx(TXT_VOD_18M, q->dica2, x + triU(248), y + triU(35), PG_MUDO, w - triU(248), k);
    return;
  }
  { float d = PG_FIXO(pgMesmaDesc(q, o));
    for (i = 0; i < q->nDesc; i++) pgTx(TXT_VOD_21R, q->desc[i], x, m.y + triU(571 + 29.4f * i) + dy * (1 - d), PG_FG, 0, 0.88f * d); }
  mesmoY = o && pgInspFatosY(q) == pgInspFatosY(o) && !q->aviso[0] && !o->aviso[0];
  y = m.y + triU(pgInspFatosY(q)) + (mesmoY ? 0 : dy);
  if (q->aviso[0]) { pgAviso(q, x, y, w, k); y += triU(39); }
  pgTx(TXT_VOD_16M, q->r1, x, y, PG_FG, triU(140), 0.66f * PG_FIXO(mesmoY && !strcmp(q->r1, o->r1)));
  pgTx(TXT_VOD_22M, q->v1, x + triU(148), y, PG_FG, w - triU(148), PG_FIXO(mesmoY && !strcmp(q->v1, o->v1)));
  if (q->v2[0]) {
    y += triU(39);
    pgTx(TXT_VOD_16M, q->r2, x, y, PG_FG, triU(140), 0.66f * PG_FIXO(mesmoY && o->v2[0] && !strcmp(q->r2, o->r2)));
    pgTx(TXT_VOD_22M, q->v2, x + triU(148), y, PG_FG, w - triU(148), PG_FIXO(mesmoY && !strcmp(q->v2, o->v2)));
  }
#undef PG_FIXO
#undef PG_ROT
}
// A PREVIA: duas cenas. A nova e assada fora da tela e entra por cima da velha,
// que so sai depois de coberta.
static int pgPvC, pgPvTem;               // qual das duas esta na tela; se ha alguma
static float pgQuadroH = PV_HN1, pgQuadroV;   // a altura do quadro, que muda entre o nivel 1 e a pagina
static float pgPvK = 1, pgPvMs = 200, pgPvEspera;   // a entrada dela; quanto a pedida espera a arte
#define PG_CEDE 1.15f   // enquanto o quadro muda de altura a cena cede ate isto, sem tarja
static void pgPvCena(int i, GfxRect r, float raio, float a) {
  float H = pvCena[i].H > 0 ? pvCena[i].H : PV_H21, e = fminf(r.w / PV_W, PG_CEDE * r.h / H), h = fminf(r.h, H * e * PG_CEDE);
  pvEsc = e;
  pvMostrar(&pvCena[i], r.x + (r.w - PV_W * e) * 0.5f, r.y + (r.h - h) * 0.5f, h / e, raio / e, a);
  pvEsc = 1;
}
static int pgPvCobre(int i, GfxRect r) { float k = pvCena[i].H > 0 ? r.h / r.w * PV_W / pvCena[i].H : 0; return k > 1 / PG_CEDE - 0.004f && k < PG_CEDE + 0.004f; }
// Reduzido: o quadro nao desliza de altura, entao cada cena fica na altura dela e
// uma funde na outra. A velha posta de uma vez na altura nova encolhia num corte.
static void pgPvFundir(GfxRect m, float a) {
  float e = pgPvEsc();
  int j;
  if (!pgPvTem) return;
  for (j = 0; j < 2; j++) {
    int i = j ? pgPvC : 1 - pgPvC;
    float H = pvCena[i].H > 0 ? pvCena[i].H : PV_H21, k = j ? pgSuave(pgPvK / 0.7f) : pgPvTem > 1 ? 1 - pgSuave((pgPvK - 0.3f) / 0.7f) : 0;
    if (k > 0.004f) pgPvCena(i, (GfxRect){ m.x + triU(36), m.y + triU(28), PV_W * e, H * e }, (H > PV_H21 || H == 300.0f ? 20.0f : 24.0f) * e, a * k);
  }
}
static int r2CascDir;   // ajustes_r2.inc: o sentido da ultima tecla
static void pgPvMostrarEm(GfxRect r, float raio, float a) {
  float k = pgPvTem ? pgSuave(pgPvK) : 0, sai = 1 - k;
  int cobre = pgPvTem && pgPvCobre(pgPvC, r);
  if (!cobre && k < 1) {   // tamanhos diferentes: a velha so sai com a nova ja acesa
    // A mesma peca noutra altura e quase o mesmo desenho: troca num trecho curto, sem o escrito dobrado.
    int mesma = pvCena[0].tipo && pvCena[0].tipo == pvCena[1].tipo;
    k = pgSuave(mesma ? (pgPvK - 0.3f) / 0.3f : pgPvK / 0.7f); sai = 1 - pgSuave(mesma ? (pgPvK - 0.45f) / 0.3f : (pgPvK - 0.3f) / 0.7f);
  }
  if (!cobre || (k < 1 && !pvCena[1 - pgPvC].pronta)) gfx_cor(r, raio / r.h, 1, 1, 1, 0.05f * a);
  // Colunas, outro assunto: a nova sobe para o lugar e cobre a velha depressa. Uma
  // fusao lenta de dois desenhos diferentes le como defeito.
  if (cobre && r2Vale() && k < 1 && pgPvTem > 1 && pvCena[0].tipo != pvCena[1].tipo && !ajustes_animacoes_reduzidas()) {
    float e = anim_saida(pgPvK), kk = pgSuave(pgPvK / 0.42f);
    GfxRecorteAnt ra = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    pgPvCena(1 - pgPvC, r, raio, a * (1 - pgSuave(pgPvK / 0.3f)));
    pgPvCena(pgPvC, (GfxRect){ r.x, r.y + 26.0f * (1 - e) * (float)r2CascDir, r.w, r.h }, raio, a * kk);
    gfx_recorte_voltar(ra);
    return;
  }
  if (pgPvK < 1 && pgPvTem > 1) pgPvCena(1 - pgPvC, r, raio, a * (cobre && a >= 0.999f ? 1 : sai));
  if (pgPvTem) pgPvCena(pgPvC, r, raio, a * k);
}
static int pgEdPalco(int op) {
  if (op == AJ_CARTAO_FORMA) return 1;   // oito formas: a lista rola embaixo da cena
  return op >= 0 && nOpcoesLista(op) <= 4 && op != AJ_ICONE_APP && op != AJ_LOGO_APP && !(op == AJ_GUIA_CATEGORIAS && uxNCategorias > 0) &&
         !ajPaleta(op) && op != AJ_FIL_LIMITE && op != AJ_P2P_DESTINO && op != AJ_INTERFACE_MODO && OPCOES[op].tipo != OP_NUMERO;
}
// O quadro da previa fica na tela quando o editor ou as acoes o usam: so muda de
// altura. Sem uso, apaga com o texto do inspetor.
static void pgPreviaDes(GfxRect m, float g0, float a) {
  float e = pgPvEsc(), H = pgQuadroH, H2 = pgEdOp >= 0 ? (pgEdPalco(pgEdOp) ? 300.0f : 0) : pgPn.tipo ? pgPn.H : H;
  if (H2 > 0) { float f = 1 - pgEdT; H = anim_mistura(H, H2, 1 - f * f * f); } else a *= pgInA;   // o quadro sai da frente antes de o texto do editor acender
  if (a <= 0.01f) return;
  gfx_opacidade_grupo = g0;
  if (ajustes_animacoes_reduzidas() && pgPvTem) { pgPvFundir(m, a); return; }
  pgPvMostrarEm((GfxRect){ m.x + triU(36), m.y + triU(28), PV_W * e, H * e }, (H > PV_H21 || H2 == 300.0f ? 20.0f : 24.0f) * e, a);
}
// --- O EDITOR NO INSPETOR -----------------------------------------------------------------
static void pgFatosEd(GfxRect m, int op, int pend, float y) {
  char b[160];
  float x = m.x + triU(36);
  const char *rot[3] = { "Agora", "Padrão", "Vale para" };
  int i;
  for (i = 0; i < 3; i++) {
    b[0] = 0;
    if (i == 0) uxValorTexto(op, uxEditor == 1 && uxOp == op ? uxOriginal : uxValorAtual(op), b, sizeof b);
    else if (i == 1) { if (ajPadraoVisual(op) < 0) continue; uxValorTexto(op, ajPadraoVisual(op), b, sizeof b); }
    else snprintf(b, sizeof b, "%s", pgEscopo(uxEscopoValor(op, pend)));
    pgTx(TXT_VOD_16M, i18n(rot[i]), x, y, PG_FG, triU(140), 0.66f);
    pgTx(TXT_VOD_22M, b, x + triU(148), y, PG_FG, m.w - triU(220), 1);
    y += triU(39);
  }
}
static void pgRestaurar(GfxRect m, int op, float yc) {
  float x = m.x + triU(36), w;
  GfxRect r;
  if (!uxTemPadrao(op)) return;
  { float f = foco_vivo(pgDono + PGD_ED, -1, uxRodape), tt = pgTinta(f);
    PgCor c = pgMist(PG_COR(PG_FG), PG_COR(ajTinta(), ajTinta(), ajTinta()), tt);
    w = 20 + 24 + 12 + anim_mistura((float)txt_largura(TXT_VOD_22M, "Restaurar padrão"), (float)txt_largura(TXT_VOD_22B, "Restaurar padrão"), f) + 22;
    r = (GfxRect){ x, yc - triU(28), w, triU(56) };
    if (ajPontEditor) ponteiro_alvo(r.x, r.y, r.w, r.h, ajPontEdRodape, NULL, 0, 0);
    if (f > 0.004f) ajPilulaAcento(r, r.h * 0.5f, f);
    pgIcCor("aj_rotate-ccw", x + 32, yc, 24, PG_RGB(c), 0.88f + 0.12f * tt);
    pgTx(f > 0.5f ? TXT_VOD_22B : TXT_VOD_22M, i18n("Restaurar padrão"), x + 56, yc, PG_RGB(c), 0, 0.88f + 0.12f * tt); }
}
static int pgOpcaoFora(int op, int v) {
  return (op == AJ_TEX_MB && texAcima(v)) || (op == AJ_SALVOS_DEST && !ajustes_fonte_oferecida(v, trakt_ativo(), simkl_ativo()));
}
// A linha de apoio das opcoes do material (prancha kYCoi); '!' = aviso em ambar.
static const char *pgSubOpcao(int op, int v) {
  static char b[160];
  const char *t;
  if (op != AJ_VIDRO || !ajVidroTvModo()) return NULL;
  t = v == 1 ? "O contorno do vidro só fica disponível com vidro" : "Vidro ou sólido, conforme a TV aguenta";
  t = pgTexto(t, "");
  if (!t[0]) return NULL;
  snprintf(b, sizeof b, "%s%s", v == 1 ? "!" : "", t);
  return b;
}
static void pgEditorEscolha(GfxRect m, int op, int pend, float g0, float a) {
  int n = nOpcoesLista(op), idx = ajOpcoesListaIdx(op, pend), i, ini, vis, salvo = uxEditor == 1 && uxOp == op ? uxOriginal : uxValorAtual(op);
  int cat = op == AJ_GUIA_CATEGORIAS && uxNCategorias > 0;
  int palco = pgEdPalco(op), sub = cat || (palco && pgSubOpcao(op, ajOpcoesListaVal(op, 0)) != NULL);
  static float rol, rolV; static int rolOp = -1; static unsigned rolQ;   // a lista rola com o foco no meio
  float x = m.x + triU(36), w = m.w - triU(72), y, base = m.y + triU(uxTemPadrao(op) ? 646 : 700), passo = triU(58), y0, alvo;
  char b[200];
  if (palco) {   // escolha curta: a cena (pgPreviaDes) muda com o valor pendente
    y = m.y + triU(68.0f + 300.0f * pgPvEsc());   // abaixo da cena, que encolhe com o inspetor
    pgTx(TXT_VOD_28B, pgRotulo(op), x, y, PG_FG, w, 1);
    y += triU(26);
    if (n <= 4) { const char *aj = efeitoOpcao(op);
      int pg = pgPranchaDe(op, pend);
      if (!aj || !aj[0]) aj = pg > 0 && PG_PAGINA[pg].op == op && PG_PAGINA[pg].desc ? (pgDescServe(op, pend) ? pgTexto(PG_PAGINA[pg].desc, ajudaOpcao(op)) : beneficioProprio(op)) : ajudaOpcao(op);
      y += txt_bloco_corta(TXT_VOD_21R, aj, PG_FG, x, y, fminf(w, 780), 29.4f, 0.88f, 2) + triU(18); } else y += triU(14);
  } else {
    y = m.y + triU(46);
    pgTx(TXT_VOD_28B, pgRotulo(op), x, y, PG_FG, w, 1);
    if (cat) snprintf(b, sizeof b, "%s: %d", i18n("Categorias"), uxNCategorias);
    else snprintf(b, sizeof b, i18n("%d de %d"), idx + 1, n);
    pgTx(TXT_VOD_16M, b, x, y + triU(33), PG_FG, w, 0.66f);
    y = m.y + triU(110);
  }
  if (sub) passo = triU(94);
  vis = (int)((base - y) / passo + 0.02f);
  if (vis < 2) vis = 2;
  if (vis > n) vis = n;
  ini = idx - vis / 2;
  if (ini + vis > n) ini = n - vis;
  if (ini < 0) ini = 0;
  alvo = ini * passo;
  if (rolOp != op || anim_quadro_id - rolQ > FOCO_VIVO_VAO || anim_dt_quadro <= 0) { rol = alvo; rolV = 0; rolOp = op; }
  else if (rolQ != anim_quadro_id) { rol = anim_mola2(&rolV, rol, alvo, anim_dt_quadro, NV_MOLA2_SCROLL); if (fabsf(rol - alvo) < 0.05f) { rol = alvo; rolV = 0; } }
  rolQ = anim_quadro_id;
  y0 = y;
  for (i = 0; i < n; i++) {
    int v = ajOpcoesListaVal(op, i), fora = pgOpcaoFora(op, v);
    float f = foco_vivo(pgDono + PGD_ED, op * 4096 + v, !uxRodape && v == pend), borda;
    y = y0 + i * passo - rol;
    borda = triClamp(1 + (y - y0) / (passo * 0.6f), 0, 1) * triClamp(1 + (y0 + (vis - 1) * passo - y) / (passo * 0.6f), 0, 1);
    if (borda <= 0.004f) continue;
    gfx_opacidade_grupo = g0 * borda;
    {
    GfxRect r = { m.x + triU(36), y, m.w - triU(72), sub ? triU(90) : triU(56) };
    const char *sb = cat ? uxCategorias[v].conta : sub ? pgSubOpcao(op, v) : NULL;
    float tx = r.x + triU(20), dir = r.x + r.w - triU(20), yc = y + r.h * 0.5f, al = fora ? 0.38f : 0.88f + 0.12f * f;
    uxValorTexto(op, v, b, sizeof b);
    if (op == AJ_TEX_MB && fora && OPCOES[op].valores) snprintf(b, sizeof b, "%s", i18n(OPCOES[op].valores[v]));
    if (f > 0.004f) pgFocoNeutro(r, triU(16), a * f);
    if (ajPontEditor && borda > 0.9f) ponteiro_alvo(r.x, r.y, r.w, r.h, fora ? NULL : ajPontEdValor, cat || op == AJ_IPTV_CONTA || ajIptvMenu(op) ? ajIptvToqueEscolher : NULL, v, 0);
    if (op == AJ_ICONE_APP) { iconeapp_desenhar(v, (GfxRect){ tx, yc - 22, 44, 44 }, 1, 0.7f + 0.3f * f); tx += 58; }
    if (op == AJ_LOGO_APP) { logoapp_miniatura(v, (GfxRect){ tx, yc - 22, 44, 44 }, 1, 0.7f + 0.3f * f); tx += 58; }
    if (cat) {   // a categoria escondida leva o visto
      GfxRect cx = { dir - 26, yc - 13, 26, 26 };
      gfx_anel_fora(cx, 0.18f, 0, 2, 0.65f, 0.67f, 0.72f, 0.75f * a);
      if (uxCategorias[v].oculta) { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab); gfx_cor(cx, 0.18f, ar, ag, ab, 1); ajIconeT("aj_check", cx.x, cx.y, 26, 1); }
      dir -= 46;
    } else if (v == salvo) { pgIcCor("aj_check", dir - 12, yc, 24, PG_FG, 1); dir -= 36; }
    if (sb) {
      pgTx(v == salvo && !cat ? TXT_VOD_22B : TXT_VOD_22M, b, tx, y + triU(31), PG_FG, dir - tx - 8, 1);
      if (sb[0] == '!') pgTx(TXT_VOD_21R, sb + 1, tx, y + triU(60), PG_AVISO, dir - tx - 8, 1); else pgTx(TXT_VOD_21R, sb, tx, y + triU(60), PG_FG, dir - tx - 8, 0.88f);
    } else pgTx(v == salvo ? TXT_VOD_22B : TXT_VOD_22M, b, tx, yc, PG_FG, dir - tx - 8, al);
    }
  }
  gfx_opacidade_grupo = g0;
  pgIcCor("aj_chevron-up", m.x + m.w - triU(48), m.y + triU(79), 22, PG_MUDO, triClamp(rol / passo, 0, 1));
  pgIcCor("aj_chevron-down", m.x + m.w - triU(48), y0 + vis * passo + 6, 22, PG_MUDO, triClamp(((n - vis) * passo - rol) / passo, 0, 1));
  if (cat) { if (ajPontEditor) ajToqueBotoes(m.x + m.w - triU(36), m.y + triU(700), 1.0f); return; }
  pgRestaurar(m, op, m.y + triU(682));
  pgFatosEd(m, op, pend, m.y + triU(748));
}
// O numero na mesma moldura da escolha: titulo, frase, cartao, padrao e fatos.
static void pgEditorNumero(GfxRect m, int op, int pend) {
  float x = m.x + triU(36), w = m.w - triU(72), y = m.y + triU(46);
  const char *ef = efeitoOpcao(op);
  pgTx(TXT_VOD_28B, pgRotulo(op), x, y, PG_FG, w, 1);
  y += triU(26);
  y += txt_bloco_corta(TXT_VOD_21R, ef && ef[0] ? ef : ajudaOpcao(op), PG_FG, x, y, fminf(w, 780), 29.4f, 0.88f, 4) + triU(24);
  triNumeroCartao(x, y, w);
  pgRestaurar(m, op, m.y + triU(682));
  pgFatosEd(m, op, pend, m.y + triU(748));
}
static void pgEditor(GfxRect m, float g0, float a) {
  int ue = uxEditor, uo = uxOp, up = uxPendente, pe = ajPontEditor, op = pgEdOp, sf = ajPalcoSemFundo;
  if (op < 0 || a <= 0.01f) return;
  gfx_opacidade_grupo = g0 * a;
  if (!(uxEditor == 1 && uxOp == op)) { uxEditor = 1; uxOp = op; uxPendente = pgEdPend; ajPontEditor = 0; }
  else pgCamada();
  ajPalcoSemFundo = 1;
  if (ajPaleta(op)) triPaletaBlade(m);
  else if (op == AJ_FIL_LIMITE || op == AJ_P2P_DESTINO || op == AJ_INTERFACE_MODO) aj2DesenharEditor();   // levam painel proprio (fileiras, pendrive)
  else if (OPCOES[op].tipo == OP_NUMERO) pgEditorNumero(m, op, uxPendente);
  else pgEditorEscolha(m, op, uxPendente, g0 * a, 1);
  ajPalcoSemFundo = sf;
  uxEditor = ue; uxOp = uo; uxPendente = up; ajPontEditor = pe;
}
static void pgInspetor(float g0, float a, float tx) {   // tx: os escritos, que esperam os da raiz sair
  GfxRect m = pgInspIlha();
  float sai = pgSaiT(pgInT) * pgIAntA, entra = pgInT >= 1 ? 1 : pgEntraT(pgInT), dy = ajustes_animacoes_reduzidas() ? 0 : 8.0f;
  if (a <= 0.01f) return;
  // A escolha de um limite ocupa o painel inteiro: a previa sai enquanto ela esta aberta.
  pgPreviaDes(m, g0, ajPenParentEditor >= 0 || (pgEdOp < 0 && !pgPn.tipo) ? a * (1 - pgEdA) : a);
  if (pgInA > 0.01f) {
    int troca = pgInT < 1 && pgIAnt.nDesc + pgIAnt.v1[0] > 0;
    float ai = tx * pgInA;
    if (troca) pgInspTexto(&pgIAnt, &pgI, m, g0, ai, sai, 0, 1);
    pgInspTexto(&pgI, troca ? &pgIAnt : NULL, m, g0, ai, entra * pgDim, dy * (1 - entra), 0);
    gfx_opacidade_grupo = g0 * ai;
    { int j;
      for (j = 0; j < 2; j++) {
        const char *t = j ? pgTitI.cur : pgTitI.ant;
        if (j ? pgTitI.est : pgTitI.antEst) pgTx(TXT_VOD_31B, t, m.x + triU(36), m.y + triU(491), PG_TX, m.w - triU(72), pgTitA(&pgTitI, !j));
        else pgTx(TXT_VOD_28B, t, m.x + triU(36), m.y + triU(529), PG_FG, m.w - triU(72), pgTitA(&pgTitI, !j));
      } }
  }
  if (ajPenParentEditor >= 0) { gfx_opacidade_grupo = g0 * a * pgEdA; pgCamada(); triParentalEscolha(m); }
  else if (pgEdOp >= 0) pgEditor(m, g0 * a, pgEdA);
  else if (pgPn.tipo) pgPnDesenhar(m, g0, a * pgEdA);
}

// --- A RAIZ: A VITRINE DA SECAO ------------------------------------------------------------
typedef struct { const char *nome; short tipo, pg, op; } PgCartao;
static const PgCartao PG_RAIZ[12][3] = {
  { { "720p", PV_A_TELA, 0, -10 }, { "1080p", PV_A_TELA, 0, -11 }, { "4K", PV_A_TELA, 0, -12 } },
  { { "Idiomas", 0, 25 }, { "Segunda legenda", 0, 33 }, { "Legenda principal", PV_A_LEGENDA } },
  { { "Falha na reprodução", 0, 36 }, { "Servidores pessoais", 0, 38 }, { "Add-ons", PV_A_ADDONS } },
  { { "Esportes", 0, 48 }, { "Fontes e programação", 0, 45 }, { "Exibição do guia", PV_A_GUIA } },
  { { "Barra lateral", 0, 60 }, { "Estilo", 0, 52 }, { "Fileiras", PV_A_FILEIRAS } },
  { { "Movimento e relógio", 0, 69 }, { "Tela de descanso", 0, 70 }, { "Cores e vidro", PV_A_CORES } },
  { { "Dados do título", 0, 82 }, { "O que aparece", 0, 78 }, { "Notas", PV_A_NOTAS } },
  { { "Trailers", 0, 88 }, { "De onde vem a arte", 0, 86 }, { "Cartaz em foco", PV_A_CARTAZ } },
  { { "Notificações", 0, 93 }, { "Trakt e Simkl", 0, 91 }, { "Perfil", PV_A_PERFIS } },
  { { "Memória", 0, 98 }, { "Resolução", 0, 96 }, { "Diagnóstico", PV_A_DIAGNOSTICO } },
  { { "Guia de uso", 0, 99 }, { "App", 0, 102 }, { "Sense", PV_A_SENSE } },
  { { "PIN", 0, 95 }, { "Limites", 0, 94 }, { "Perfil infantil", PV_A_PERFIS, 0, -3 } },
};
static const float PG_TV[3][4] = { { 52, 218, 268, 150 }, { 384, 154, 380, 214 }, { 828, 76, 520, 292 } };
// As tres telas da secao: dois jogos, e o novo entra por cima do velho quando os
// tres estao prontos.
static PvCena pgRz[2][3];
static int pgRzC, pgRzSec[2] = { -1, -1 };
static float pgRzK = 1;
static int pgRzEst(int s, int k, PvEst *e, unsigned *ch) {   // 1 = o jogo na tela ja serve
  const PgCartao *c = &PG_RAIZ[s < 12 ? s : 11][k];
  memset(e, 0, sizeof *e);
  e->pg = c->pg; e->tipo = c->tipo ? c->tipo : PG_PAGINA[c->pg].tipo; e->op = c->op ? c->op : c->pg ? PG_PAGINA[c->pg].op : 0;
  e->liga = c->pg && e->op >= 0 && ajTipo(e->op) == AJL_TOG ? 1 : -1; e->H = PV_HN1;
  *ch = pvChaveDe(e);
  return pgRz[pgRzC][k].pronta && pgRz[pgRzC][k].chave == *ch && !pgRz[pgRzC][k].faltas;
}
static void pgRaizPreparar(void) {   // no maximo uma miniatura por quadro
  int k, s = pgRaizSec > nSecoes ? 0 : pgRaizSec, x = 1 - pgRzC, certo = pgRzSec[pgRzC] == pgRaizSec, faltas = 0;
  PvEst e;
  unsigned ch;
  if (s < 0 || pgRzK < 1) return;
  if (pgRaizSec != triSecFoco) return;   // so depois de o foco assentar
  for (k = 0; k < 3; k++) certo &= pgRzEst(s, k, &e, &ch);
  if (certo) return;
  for (k = 0; k < 3; k++) {
    PvCena *c = &pgRz[x][k];
    pgRzEst(s, k, &e, &ch);
    if (c->pronta && c->chave == ch && !(c->faltas && c->idade > 0.05f)) { faltas += c->faltas; continue; }
    pvSemSelo = 1;
    pvPrepararEsc(c, &e, ch, PG_TV[k][2] / PV_W);
    pvSemSelo = 0;
    if (k < 2 || c->faltas) return;
  }
  if (faltas && (pgRzSec[pgRzC] == pgRaizSec || pgRaizFT < 0.7f)) return;   // a arte que chega tarde troca de uma vez, tambem por cima
  pgRzSec[x] = pgRaizSec; pgRzC = x; pgRzK = 0;
}
static void pgAtalhosMontar(void) {
  int i, s = triSecFoco, lin = 0;
  float x = 472, y = 792;
  pgNAt = 0;
  if (triParental(s)) {
    for (i = 0; i < 2; i++) {
      pgAts[pgNAt].item = (short)(-20 - i);
      snprintf(pgAts[pgNAt].rot, sizeof pgAts[0].rot, "%s", i ? i18n("Limites") : pgTexto("Perfil infantil e PIN", "Perfil infantil"));
      pgNAt++;
    }
  } else {
    int sm = triSubmenu;
    triSubmenu = -1;
    for (i = secIni[s] + 1; i < secFim(s) && pgNAt < PG_P_ALVOS; i++) {
      if (!focavel(i) || TELA[i].tipo == IT_MAIS) continue;
      pgAts[pgNAt].item = (short)i;
      if (triTopico(i) && !strcmp(TELA[i].titulo, "Addons")) snprintf(pgAts[pgNAt].rot, sizeof pgAts[0].rot, "%s", pgTexto("Add-ons", "Addons"));
      else snprintf(pgAts[pgNAt].rot, sizeof pgAts[0].rot, "%s", i18n(triTopico(i) ? TELA[i].titulo : rotuloOpcao(TELA[i].op)));
      pgNAt++;
    }
    triSubmenu = sm;
  }
  { int naLin = 0;
    const float u = triU(1.0f);   // x e px da prancha; w e largura de letra, na camada
    for (i = 0; i < pgNAt; i++) {
      float w = 56.0f + (float)txt_largura_familia(TXT_VOD_22M, pgAts[i].rot, txt_fonte_interface());
      if (naLin && (x + w / u > 1872 || (lin == 0 && naLin >= 4))) { x = 472; y += 60; lin++; naLin = 0; }
      if (lin > 2) { pgNAt = i; break; }
      pgAts[i].x = x; pgAts[i].y = y; pgAts[i].w = w; x += w / u + 4; naLin++;
    } }
  if (pgAt >= pgNAt) pgAt = pgNAt ? pgNAt - 1 : 0;
}
static void pgAtAbrir(int i) {
  int it;
  if (i < 0 || i >= pgNAt) return;
  it = pgAts[i].item;
  triEntrar(triSecFoco);
  if (it <= -20) { pgParVolta = -20 - it; pgParGrupo = -20 - it; triLinha = pgParGrupo ? TRI_P_PERFIL : 0; return; }
  if (triTopico(it)) { focar(it); triSubEntrar(it); } else focar(it);
}
// A secao em foco passa a ser a montada; a de antes fica para apagar.
static float pgRaizAntA;
static void pgRaizTrocar(void) {
  if (pgRaizSec == triSecFoco) return;
  memcpy(pgAtsAnt, pgAts, sizeof pgAtsAnt); pgNAtAnt = pgRaizSec < 0 ? 0 : pgNAt; pgSecAnt = pgRaizSec;
  pgRaizAntA = pgRaizDim * (pgRaizT >= 1 ? 1 : pgEntraT(pgRaizT));
  pgRaizT = pgRaizSec < 0 ? 1 : 0; pgRaizDim = 1;
  pgRaizSec = triSecFoco;
  if (triIlha != TRI_ATALHOS) pgAt = 0;
  pgAtalhosMontar();
}
static void pgRaizTexto(int s, float dy, float a) {
  const char *aj = triParental(s) ? pgTexto("PIN, perfil infantil e limites de cada perfil.", "PIN e limites por perfil") : i18n(SECAO_AJUDA[s]);
  float x = pgDx() + triU(472), larg = triXFim() - x;
  char b[400];
  snprintf(b, sizeof b, "%s", aj);
  if (lig(AJ_AVANCADAS)) {   // a frase inteira ou nada: nunca com reticencias
    size_t u = strlen(b);
    snprintf(b + u, sizeof b - u, " %s", pgTexto("Com Avançado ligado, as opções técnicas aparecem em todas as seções.", ""));
    if (txt_largura_familia(TXT_VOD_21R, b, txt_fonte_interface()) > larg) b[u] = 0;
  }
  pgTx(TXT_VOD_21R, b, x, triU(743) + dy, PG_FG, larg, 0.88f * a);
}
static void pgPontAt(int i, int b) { (void)b; if (uxEditor || i < 0 || i >= pgNAt) return; triIlha = TRI_ATALHOS; focoIndice = 1; pgAt = i; }
static void pgRaizTelas(int j, GfxRect m, float g, float a, float ap) {   // ap: as pilulas com o nome
  float e = m.w / triU(1400);
  int k, s = pgRzSec[j];
  for (k = 0; k < 3; k++) {
    const float *q = PG_TV[k];
    GfxRect r = { m.x + triU(q[0]) * e, m.y + triU(q[1]), triU(q[2]) * e, triU(q[3]) * e };
    const char *nome = PG_RAIZ[triParental(s) || s > 11 ? 11 : s][k].nome;
    const char *rt = s == 0 ? nome : pgTexto(nome, NULL);
    TxtEstilo es = k == 2 && s == 0 ? TXT_VOD_22B : TXT_VOD_22M;
    float w = 44.0f + (float)txt_largura_familia(es, rt, txt_fonte_interface());
    GfxRect c = { r.x + (r.w - w) * 0.5f, m.y + triU(382), w, triU(40) };
    gfx_opacidade_grupo = g * a;
    gfx_mini_desenhar(&pgRz[j][k].mini, r, 14, 1);
    gfx_opacidade_grupo = g * ap;
    ajNeutro(c, c.h * 0.5f, 0.12f, AJ_CHIP_SOL, 1);
    pgTx(es, rt, c.x + 22, c.y + c.h * 0.5f, PG_FG, 0, 1);
  }
}
static void pgRaiz(float g0, float a, float at) {   // at: as telas, que so saem com a pagina ja por cima
  float dx = pgDx(), t = pgRaizT >= 1 ? 1 : pgEntraT(pgRaizT), sai = pgRaizAntA * pgSaiT(pgRaizT), kz = pgSuave(pgRzK), dy = ajustes_animacoes_reduzidas() ? 0 : 8 * (1 - t);
  GfxRect m = pgVitrineR(), v = pgLarg() > 0.5f ? pgListaAgora() : pgInspAgora();   // as telas ficam; a ilha e que anda por cima delas
  GfxRecorteAnt ant = { 0 };
  int k, clip = pgP > 0;
  if (at <= 0.01f) return;
  gfx_opacidade_grupo = g0 * at;
  if (clip) ant = gfx_recorte_dentro(v.x, v.y, v.w, v.h);
  for (k = 0; k < 3; k++) {
    float e = m.w / triU(1400);
    const float *q = PG_TV[k];
    GfxRect r = { m.x + triU(q[0]) * e, m.y + triU(q[1]), triU(q[2]) * e, triU(q[3]) * e };
    gfx_sombra_sob((GfxRect){ r.x - 30, r.y - 18, r.w + 60, r.h + 60 }, 1.0f, 0.0f, 0.5f, 0, 0, 0, 0.5f, r, 14, 1);
    if (pgRzSec[pgRzC] < 0 || (kz < 1 && pgRzSec[1 - pgRzC] < 0)) gfx_cor(r, 14 / r.h, GFX_TOK_RGB(NV_C_HOME21_C_14161A), 1);
  }
  if (kz < 1 && pgRzSec[1 - pgRzC] >= 0) {
    int igual = pgRzSec[0] == pgRzSec[1];
    pgRaizTelas(1 - pgRzC, m, g0 * at, at >= 0.999f ? 1 : 1 - kz, igual ? 0 : pgSaiT(pgRzK));
    pgRaizTelas(pgRzC, m, g0 * at, kz, igual ? 1 : pgEntraT(pgRzK));
  } else if (pgRzSec[pgRzC] >= 0) pgRaizTelas(pgRzC, m, g0 * at, kz, kz);
  if (clip) gfx_recorte_voltar(ant);
  if (a <= 0.01f) return;
  gfx_opacidade_grupo = g0 * a;
  pgTitDes(&pgTitR, TXT_VOD_40B, dx + triU(472), triU(696), PG_FG, triXFim() - dx - triU(472));
  if (sai > 0.01f && pgSecAnt >= 0 && pgRaizT < 1) {
    pgRaizTexto(pgSecAnt, 0, sai);
    for (k = 0; k < pgNAtAnt; k++) pgTx(TXT_VOD_22M, pgAtsAnt[k].rot, dx + triU(pgAtsAnt[k].x) + 28, triU(pgAtsAnt[k].y) + triU(28), PG_FG, 0, 0.88f * sai);
  }
  if (pgRaizSec < 0) return;
  gfx_opacidade_grupo = g0 * a * t * pgRaizDim;
  pgRaizTexto(pgRaizSec, dy, 1);
  for (k = 0; k < pgNAt; k++) {
    float f = foco_vivo(pgDono + PGD_AT, pgAts[k].item, triIlha == TRI_ATALHOS && k == pgAt), tt = pgTinta(f);
    GfxRect r = { dx + triU(pgAts[k].x), triU(pgAts[k].y) + dy, pgAts[k].w, triU(56) };
    TxtEstilo e = f > 0.5f ? TXT_VOD_22B : TXT_VOD_22M;
    if (f > 0.004f) ajPilulaAcento(r, r.h * 0.5f, f);
    pgTx(e, pgAts[k].rot, r.x + (r.w - (float)txt_largura_familia(e, pgAts[k].rot, txt_fonte_interface())) * 0.5f, r.y + r.h * 0.5f, PG_RGB(pgMist(PG_COR(PG_FG), PG_COR(ajTinta(), ajTinta(), ajTinta()), tt)), 0, 0.88f + 0.12f * f);
    if (a > 0.9f && triNavPonteiroLivre()) ponteiro_alvo(r.x, r.y, r.w, r.h, pgPontAt, NULL, k, 0);
  }
}
static int pgTemAtalhos(void) { if (pgRaizSec != triSecFoco) pgRaizTrocar(); else if (!pgNAt) pgAtalhosMontar(); return pgNAt > 0; }
static int pgAtalhosEvento(SDL_Keycode k) {
  int i, melhor = -1;
  float cx, d = 1e9f;
  if (!pgNAt) { triIlha = TRI_SECOES; return 1; }
  if (uxVoltar(k)) { triIlha = TRI_SECOES; return 1; }
  if (uxOk(k)) { pgAtAbrir(pgAt); return 1; }
  if (k == SDLK_RIGHT) { if (pgAt + 1 < pgNAt && pgAts[pgAt + 1].y == pgAts[pgAt].y) pgAt++; return 1; }
  if (k == SDLK_LEFT) { if (pgAt > 0 && pgAts[pgAt - 1].y == pgAts[pgAt].y) pgAt--; else triIlha = TRI_SECOES; return 1; }
  if (k != SDLK_UP && k != SDLK_DOWN) return 1;
  cx = pgAts[pgAt].x + pgAts[pgAt].w * 0.5f / triU(1.0f);
  for (i = 0; i < pgNAt; i++) {
    float dy = pgAts[i].y - pgAts[pgAt].y, e = fabsf(pgAts[i].x + pgAts[i].w * 0.5f / triU(1.0f) - cx);
    if ((k == SDLK_DOWN ? dy > 1 && dy < 61 : dy < -1 && dy > -61) && e < d) { d = e; melhor = i; }
  }
  if (melhor >= 0) pgAt = melhor;
  else if (k == SDLK_UP) triIlha = TRI_CHIPS;
  return 1;
}

// --- A BASE ASSADA ---------------------------------------------------------------------------
// O Frost, o menu e as ilhas paradas nao mudam de um quadro para o outro, e
// eram quase todo o preenchimento da tela. Depois de dois quadros iguais o
// resultado vira UMA textura opaca; enquanto nada muda, o quadro comeca nela.
static GLuint pgBaseTex;
static int pgBaseW, pgBaseH, pgBasePronta;
static unsigned pgBaseChave, pgBaseVista;
static int pgBaseQuem;   // 0 as paginas, 1 o Guia de uso, 2 a grade "O que o Nuvio faz?"
static unsigned pgBaseConta(void) {
  char b[220];
  float ar, ag, ab;
  GLint vp[4] = { 0 };
  ajustes_acento(&ar, &ag, &ab);
  glGetIntegerv(GL_VIEWPORT, vp);
  snprintf(b, sizeof b, "%d.%d.%.2f.%d.%d.%d.%d.%d.%u.%.0f.%.0f.%.0f.%.0f.%.3f.%d.%d.%d", pgBaseQuem, pgDest, pgLarg(), ajVid(), ajustes_vidro_contorno(), vp[2], vp[3], (int)ajustes_home_layout(),
           gfx_ctx_geracao(), ar * 255, ag * 255, ab * 255, pgDx(), ajustes_tamanho_ajustes(), fundo_modo(), ajustes_vidro_fosco(), ajustes_fundo_acento());
  return pvMistura(2166136261u, b);
}
static int pgBaseServe(void) {
  int parado = (!pgLista() || (pgLargT == (float)pgLargAlvo() && pgLargV == 0)) && pgP == (float)pgDest && pgListaA == (float)pgDest && gfx_opacidade_grupo >= 0.999f && !gfx_transformado() && !gfx_mini_ativo();
  return parado;
}
static void pgBaseLiberar(void) {
  if (pgBaseTex) glDeleteTextures(1, &pgBaseTex);
  pgBaseTex = 0; pgBasePronta = 0; pgBaseVista = 0;
}
// 1 = a base ja esta na tela.
static int pgBaseUsar(void) {
  unsigned c;
  if (!pgBaseServe()) { pgBaseVista = 0; return 0; }
  c = pgBaseConta();
  if (pgBasePronta && c == pgBaseChave) {
    glDisable(GL_BLEND);
    gfx_rect((GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, pgBaseTex, GFX_COPIA, 0, 0, 1, 0, 1, 1, 1, 1);
    glEnable(GL_BLEND);
    return 1;
  }
  return 0;
}
static void pgBaseGuardar(void) {
  GLint vp[4] = { 0 };
  unsigned c;
  if (!pgBaseServe()) return;
  c = pgBaseConta();
  if (c != pgBaseVista) { pgBaseVista = c; pgBasePronta = 0; return; }   // o segundo quadro igual
  glGetIntegerv(GL_VIEWPORT, vp);
  if (vp[2] < 16 || vp[2] > 2560 || vp[3] > 1440) return;
  gfx_ambiente_descarregar();
  if (!pgBaseTex) glGenTextures(1, &pgBaseTex);
  glBindTexture(GL_TEXTURE_2D, pgBaseTex);
  if (pgBaseW != vp[2] || pgBaseH != vp[3] || !pgBasePronta) {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, vp[2], vp[3], 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    pgBaseW = vp[2]; pgBaseH = vp[3];
  }
  glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, vp[0], vp[1], vp[2], vp[3]);
  gfx_tex_esquecer(0);
  pgBaseChave = c; pgBasePronta = 1;
}

// O guia e o tour cobrem a pagina: as ilhas fundem por todo o caminho; o texto de
// baixo sai no comeco e o de cima entra depois, sem um escrito sobre o outro.
static float pgSobreA(float a) { return pgSuave((a - 0.2f) / 0.8f); }

// --- A TELA ------------------------------------------------------------------------------------
static void pgIlhas(float a) {
  float ia = pgP >= 1 ? pgInspA() : pgLarg() > 0.5f ? 0.0f : 1.0f;
  GfxRect lista = pgListaAgora();
  pgIlhaMat(pgMenuR(), 36, a);
  pgIlhaMat(pgInspAgora(), 36, ia * a);
  if (lista.w > triU(8)) pgIlhaMat(lista, fminf(36, lista.w / triU(2)), a * (pgP >= 1 || pgLarg() > 0.5f ? 1 : triClamp(pgP * 5, 0, 1)));
}
static void pgConteudo(void) {
  float gt = gfx_opacidade_grupo, g0 = gt * (1 - pgSuave(fmaxf(guiaVis, tourVis) / 0.6f)), nomes = pgNomes(), la = pgListaA, k = pgTroca >= 1 ? 1 : pgEntraT(pgTroca), so = pgLarg() > 0.5f;
  int red = ajustes_animacoes_reduzidas(), voo = pgP > 0 && pgP < 1;
  // Chips e caminho, texto da raiz e do inspetor: no mesmo lugar, um depois do outro.
  float fora = red ? nomes : 1 - pgSuave(pgP / 0.34f), dentro = red ? la : pgSuave((pgP - 0.28f) / 0.4f);
  GfxRect lista = pgListaAgora(), insp = pgInspAgora(), fim = pgListaIlha();
  pgMenu(g0);
  pgChips(g0, fora);
  if (pgP < 0.7f) pgRaiz(g0, fora, 1 - pgSuave((pgP - 0.2f) / 0.5f));
  pgCaminho(g0, dentro);
  if (la > 0.01f) {
    GfxRecorteAnt ant = { 0 };
    float ny = red ? 0 : (float)NV_MOTION_ENTER_DY * (1 - k) * pgAntDir;
    if (voo) ant = gfx_recorte_dentro(lista.x, lista.y, lista.w, lista.h);
    fim.x = lista.x;   // o conteudo anda com a borda esquerda da ilha
    if (pgTroca < 1 && pgAnt.n) pgListaCorpo(&pgAnt, g0, la * pgAntA * pgSaiT(pgTroca), fim, 0, 0);
    pgListaCorpo(&pgV, g0, la * k, fim, ny, pgDest);
    if (voo) { gfx_recorte_voltar(ant); ant = gfx_recorte_dentro(insp.x, insp.y, insp.w, insp.h); }
    { float ia = pgP >= 1 ? pgInspA() : so ? 0.0f : 1.0f; pgInspetor(g0, la * ia, dentro * ia); }
    if (voo) gfx_recorte_voltar(ant);
  }
  gfx_opacidade_grupo = gt;
}
static void pgDesenhar(void) {
  pgBaseQuem = 0;
  if (ajustes_animacoes_reduzidas() && pgListaA > 0 && pgListaA < 1) {   // reduzido: a raiz e a pagina paradas, uma fundindo na outra
    float x = pgListaA, p = pgP, g = gfx_opacidade_grupo;
    ajFundo();
    pgP = pgListaA = 0; pgIlhas(1 - x);
    pgP = pgListaA = 1; pgIlhas(x);
    pgP = pgListaA = 0; gfx_opacidade_grupo = g * pgSaiT(x); if (gfx_opacidade_grupo > 0.004f) pgConteudo();
    pgP = pgListaA = 1; gfx_opacidade_grupo = g * triClamp((x - 0.25f) / 0.75f, 0, 1); if (gfx_opacidade_grupo > 0.004f) pgConteudo();
    gfx_opacidade_grupo = g; pgP = p; pgListaA = x;
    return;
  }
  if (!pgBaseUsar()) { ajFundo(); pgIlhas(1); pgBaseGuardar(); }
  pgConteudo();
}

// --- O TEMPO ---------------------------------------------------------------------------------
static void pgLiberar(void) {
  int k;
  pgBaseLiberar();
  emLiberar();
  pvLiberar();
  for (k = 0; k < 6; k++) { PvCena *c = &pgRz[k / 3][k % 3]; gfx_mini_liberar(&c->mini); memset(c, 0, sizeof *c); }
  pgRzSec[0] = pgRzSec[1] = -1; pgRzK = 1; pgPvTem = 0;
}
static void pgIniciar(void) {
  pgDest = triProfundidade() > 0 || r2Vale(); pgP = pgListaA = (float)pgDest; pgPV = 0;
  pgTroca = pgInT = 1; pgPvTem = 0; pgPvK = 1; pgEdT = pgEdA = 0; pgInA = 1; pgEdOp = -1; pgSujo = 1; pgRaizSec = pgRaizViu = -1; pgAt = 0; pgParGrupo = -1; pgParVolta = 0;
  pgRolSolta = 1; pgSegura = pgPend = pgRaizSegura = 0; pgDim = pgRaizDim = pgRaizT = pgFocoT = pgRaizFT = 1; pgTitI.cur[0] = pgTitR.cur[0] = 0; pgTitI.t = pgTitR.t = 1; pgIAnt.v1[0] = 0; pgIAnt.nDesc = 0;
  pgFilaN = 0; pgOcupado = 0; pgI.chave = 0; pgI.tit[0] = pgIAnt.tit[0] = 0; pgV.n = pgAnt.n = 0; pgVistaChave = 0;
}
static float pgRampa(float v, float alvo, float dt, float ms) {
  float d = dt * 1000.0f / ms;
  return v < alvo ? fminf(alvo, v + d) : fmaxf(alvo, v - d);
}
// A tecla presa: a troca chega antes de a anterior completar isto. Enquanto dura,
// so o foco e o titulo respondem; o resto espera o foco parar.
#define PG_SEGURA_S 0.20f
static float pgEspera(int segura) { return r2Vale() ? 0.140f : segura ? 0.16f : 0.03f; }   // solta, dois quadros: a linha acende antes de o texto ser montado, e titulo e corpo trocam juntos
static float pgMola(float *v, float x, float alvo, float dt, float w) {
  x = anim_mola2(v, x, alvo, dt, w);
  if (fabsf(x - alvo) < 0.003f && fabsf(*v) < 0.06f) { x = alvo; *v = 0; }
  return x;
}
static void pgLugarInsp(void) { pgPend = 0; pgSegura = 0; pgMontarInsp(); }
static int r2EsperaAgora(void), r2Nivel(void);
static void pgAtualizar(float dt) {
  int pgSujo0 = pgSujo, red = ajustes_animacoes_reduzidas(), dest = r2Vale() || triProfundidade() > 0 || (uxEditor == 1 && uxOp >= 0 && triIlha == TRI_LISTA);
  pgQuadros++;
  dt = fmaxf(0, dt);
  if (triUtil != TRI_U_PARENTAL) pgParGrupo = -1;
  if (dest != pgDest) { pgDest = dest; pgSujo = 1; if (pgListaA <= 0.01f) { pgTroca = 1; pgPvTem = 0; } }
  if (red) { pgP = (float)pgDest; pgPV = 0; pgListaA = pgRampa(pgListaA, pgP, dt, PG_RED_MS); }
  else { if (pgP != (float)pgDest) pgP = pgMola(&pgPV, pgP, (float)pgDest, dt, PG_W); pgListaA = pgSuave((pgP - 0.12f) / 0.5f); }
  pgFocoT += dt; pgRaizFT += dt;
  if (r2Vale()) { pgP = pgListaA = 1; pgPV = 0; }   // as colunas tem a propria entrada
  // A pagina.
  if (pgDest && (r2Vale() || !triUtil || pgUtilPagina())) {
    if (pgSujo || pgQuadros % 12 == 0) {
      static int kViu;
      unsigned c0 = pgVistaChave, c;
      int i, k;
      pgMontar();
      c = pgVMont;
      k = pgV.n ? pgChaveLin(&pgV.l[pgV.foco]) : 0;
      if (c != c0) {
        if (c0 && pgListaA > 0.01f && pgVelha.n) {
          pgAntA = pgTroca >= 1 ? 1 : pgEntraT(pgTroca); pgAntDir = pgVelha.sub >= 0 && pgV.sub < 0 ? -1 : 1;
          pgAnt = pgVelha; pgTroca = 0;
          for (i = 0; i < pgVelha.n; i++) { pgAnt.l[i].y = pgY[i]; pgAnt.l[i].ext = pgH[i] - pgVelha.l[i].h; }
          pgAntRol = pgRol; pgAntResto = pgResto; pgAntRestoA = pgRestoA;
        }
        pgVistaChave = pgVMont; pgRolSolta = 1; pgPend = 0; pgSegura = 0; pgFocoT = c0 ? 0 : 1;
        if (r2Vale() && c0 && !r2Nivel() && r2EsperaAgora()) pgPend = 1;   // a raiz: o Inspetor troca junto com a coluna do meio
      } else if (k != kViu) { pgSegura = !red && !r2Vale() && pgFocoT < PG_SEGURA_S; pgFocoT = 0; pgPend = 1; }
      kViu = k;
      if (pgV.n) pgTitPor(&pgTitI, pgV.l[pgV.foco].rot, pgV.est21, pgSegura);
      if (!pgPend || !pgI.chave || red) pgLugarInsp();
    }
    if (pgPend && (pgFocoT >= pgEspera(pgSegura) || uxEditor)) pgLugarInsp();
    pgRolar(dt);
  } else if (!pgDest && pgP <= 0) pgVistaChave = 0;
  // A raiz.
  if (!pgDest || pgP < 0.6f) {
    if (triSecFoco != pgRaizViu) {
      pgRaizSegura = !red && pgRaizViu >= 0 && pgRaizFT < PG_SEGURA_S;
      pgTitPor(&pgTitR, pgSecNome(triSecFoco), 0, pgRaizSegura);
      pgRaizFT = pgRaizViu < 0 ? 1 : 0; pgRaizViu = triSecFoco;
    }
    if (pgRaizSec != triSecFoco) { if (pgRaizSec < 0 || red || pgRaizFT >= pgEspera(pgRaizSegura)) { pgRaizSegura = 0; pgRaizTrocar(); } }
    else if (pgSujo || pgQuadros % 30 == 0) pgAtalhosMontar();
  }
  pgDim = triClamp(pgDim + (pgPend && pgSegura ? -dt : dt) * 1000.0f / 160.0f, 0.4f, 1);
  pgRaizDim = triClamp(pgRaizDim + (pgRaizSec != triSecFoco && pgRaizSegura ? -dt : dt) * 1000.0f / 160.0f, 0.4f, 1);
  pgSujo = 0;
  { float passo = dt * 1000.0f / (red ? PG_RED_MS : (float)NV_MOTION_SETTINGS_SCENE_MS);
    pgRaizT = fminf(1, pgRaizT + passo); pgTitI.t = fminf(1, pgTitI.t + passo); pgTitR.t = fminf(1, pgTitR.t + passo); pgTitP.t = fminf(1, pgTitP.t + passo); }
  pgTroca = fminf(1, pgTroca + dt * 1000.0f / (red ? PG_RED_MS : (float)NV_MOTION_SETTINGS_SCENE_MS));
  pgInT = fminf(1, pgInT + dt * 1000.0f / (red ? PG_RED_MS : (float)NV_MOTION_SETTINGS_SCENE_MS));
  // O editor no lugar do inspetor: um texto apaga em 80 ms, o outro acende em 160.
  { int ed = uxEditor == 1 && uxOp >= 0 && !r2PopupAberto() && !(ajEmLinha(uxOp) && ajTipo(uxOp) == AJL_TOG);
    if (ed) { pgEdOp = uxOp; pgEdPend = uxPendente; }
    if (pgPnOn != (pgPnTipo() != PN_NADA) || pgSujo0 || pgQuadros % 12 == 0) pgPnMontar();
    if (pgPnOn || ajPenParentEditor >= 0) ed = 1;
    else if (pgPn.tipo && pgEdT <= 0 && pgEdA <= 0 && pgInA >= 1) pgPn.tipo = PN_NADA;
    pgEdT = red ? (float)ed : pgRampa(pgEdT, (float)ed, dt, ed ? (float)NV_MOTION_SETTINGS_DEPTH_MS : (float)NV_MOTION_SETTINGS_SCENE_MS);
    { float um = red ? 0.75f : 1;   // reduzido: a mesma ordem, em 60 e 120 ms
      if (ed || pgEdA <= 0.35f) pgInA = pgRampa(pgInA, (float)!ed, dt, um * (ed ? 80.0f : 160.0f));
      if (!ed || pgInA <= 0.35f) pgEdA = pgRampa(pgEdA, (float)ed, dt, um * (ed ? 160.0f : 80.0f)); }
    if (!ed && pgEdT <= 0 && pgEdA <= 0 && pgInA >= 1) pgEdOp = -1;
    if (!pgDest || red) { pgLargT = (float)pgLargAlvo(); pgLargV = 0; }
    else if (pgLargT != (float)pgLargAlvo()) pgLargT = pgMola(&pgLargV, pgLargT, (float)pgLargAlvo(), dt, PG_W); }
  { float h = pgI.e.peca && r2Vale() ? PV_HP : pgI.est21 ? PV_H21 : PV_HN1;
    if (red || dt <= 0 || pgListaA <= 0.01f) { pgQuadroH = h; pgQuadroV = 0; }
    else if (pgQuadroH != h) { pgQuadroH = anim_mola2(&pgQuadroV, pgQuadroH, h, dt, PG_W); if (fabsf(pgQuadroH - h) < 0.2f && fabsf(pgQuadroV) < 4) { pgQuadroH = h; pgQuadroV = 0; } } }
  // A previa pedida.
  { PvEst e = pgI.e;
    unsigned ch = pgI.pv;
    int i;
    if (r2PopupAberto()) { pgPrevia(&e, uxOp, uxPendente, PV_HN1); ch = pvChaveDe(&e); }
    if (uxEditor == 1 && uxOp >= 0 && uxOp == pgEdOp && (nOpcoesLista(uxOp) <= 4 || uxOp == AJ_CARTAO_FORMA) && OPCOES[uxOp].tipo == OP_ESCOLHA) {
      pgPrevia(&e, uxOp, uxPendente, 300.0f);
      if (uxOp == AJ_VIDRO) { e.tipo = PV_A_MATERIAL; e.pg = 0; e.liga = uxPendente == 1; }
      ch = pvChaveDe(&e);
    }
    if (pgPnOn && pgPn.H > 0) {   // a previa das acoes no inspetor
      if (pgPn.cena) { memset(&e, 0, sizeof e); e.tipo = pgPn.cena; e.liga = -1; }
      e.H = pgPn.H; ch = pvChaveDe(&e);
    }
    pgPvQuer = pgLarg() < 1 && pgDest && (r2Vale() || !triUtil || pgUtilPagina()) && e.H > 0;
    pgPvEspera = ch == pgPvChave ? pgPvEspera + dt : 0;
    pgPvE = e; pgPvChave = ch;
    pgPvK = fminf(1, pgPvK + dt * 1000.0f / (red ? PG_RED_MS : pgPvMs));
    pgRzK = fminf(1, pgRzK + dt * 1000.0f / (red ? PG_RED_MS : 200.0f));
    for (i = 0; i < 2; i++) pvCena[i].idade += dt;
    for (i = 0; i < 6; i++) pgRz[i / 3][i % 3].idade += dt;
    pvRelogio += dt; }
  // A fila de uma tecla durante a entrada (M2).
  { float al = pgDest ? pgListaA : pgNomes(), min = red ? 0.5f : 0.8f;
    pgOcupado = al < min || (uxEditor == 1 && pgEdOp == uxOp && pgEdA < min); }
}
// As miniaturas nascem fora da tela, antes do primeiro retangulo do quadro.
static void pgPreparar(void) {
  emPreparar();
  if (pgPvQuer && (pgPvK >= 1 || !pgPvTem)) {
    PvCena *cur = &pvCena[pgPvC], *x = &pvCena[1 - pgPvC];
    int igual = pgPvTem && cur->pronta && cur->chave == pgPvChave;
    if (!(igual && !cur->faltas) && !pgPend && pvPreparar(x, &pgPvE, pgPvChave) &&
        (!x->faltas || (!igual && pgPvEspera > 0.6f))) {   // a arte que chega tarde tambem entra por cima
      pgPvMs = pgPvTem && pgPvOp == pgPvE.op && pgPvPg == pgPvE.pg ? 140.0f : 200.0f;
      pgPvOp = pgPvE.op; pgPvPg = pgPvE.pg;
      pgPvC = 1 - pgPvC; pgPvTem = pgPvTem ? 2 : 1; pgPvK = 0;
    }
  }
  if (!pgDest) pgRaizPreparar();
  // As pecas vivas: a mesma miniatura repintada a cada dois quadros; oito voltas sem
  // tecla e param na fase 0,3.
  { static float feito = -1;
    float t = fminf(pgFocoT, 8.3f * 2.4f), f = ajustes_animacoes_reduzidas() || gfx_efeitos_leves() ? 0.3f : fmodf(t, 2.4f) / 2.4f;
    PvCena *c = &pvCena[pgPvC];
    if (pgPvTem && c->pronta && c->peca && PECAS[c->peca - 1].viva && c->chave == pgPvChave && pgPvK >= 1 && !c->faltas && fabsf(f - feito) > 0.001f && (pgQuadros & 1)) {
      pcFase = feito = f; c->pronta = 0; pvPreparar(c, &pgPvE, pgPvChave);
    } else if (!c->peca || !PECAS[c->peca - 1].viva) { pcFase = 0.3f; feito = -1; } }
}
static int pgTeclaReter(const SDL_Event *e) {
  SDL_Keycode k;
  if (!triBladeLayout() || pgEntregando || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return 0;
  k = e->key.keysym.sym;
  if (e->type == SDL_KEYUP) {
    if (pgFilaN == 1 && pgFila[0].key.keysym.sym == k) { pgFila[pgFilaN++] = *e; return 1; }
    return 0;
  }
  pgSujo = 1;
  if (!pgOcupado || ajModalAberto() || guiaAberto || tourAberto) { pgFilaN = 0; return 0; }
  if (uxVoltar(k)) { pgFilaN = 0; return 0; }
  if (e->key.repeat) return uxOk(k);   // a repeticao do OK que abriu nao vale
  if (!uxOk(k) && k != SDLK_UP && k != SDLK_DOWN && k != SDLK_LEFT && k != SDLK_RIGHT) return 0;
  if (pgFilaN) { SDL_Event v = pgFila[0], u = pgFila[1]; int n = pgFilaN; pgFilaN = 0; pgEntregando = 1; ajustes_evento(&v); if (n > 1) ajustes_evento(&u); pgEntregando = 0; }
  pgFila[0] = *e; pgFilaN = 1;
  return 1;
}
static void pgEntregar(void) {
  int i, n = pgFilaN;
  SDL_Event f[2];
  if (!n || pgOcupado) return;
  f[0] = pgFila[0]; f[1] = pgFila[1];
  pgFilaN = 0; pgEntregando = 1;
  for (i = 0; i < n; i++) ajustes_evento(&f[i]);
  pgEntregando = 0;
}
#include "ajustes_subpag.inc"
