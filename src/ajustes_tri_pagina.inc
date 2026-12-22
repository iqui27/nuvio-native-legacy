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
#include "ajustes_tri_previa.inc"

enum { PG_MAX = 96, PG_P_ALVOS = 24 };
typedef struct {
  short item, op;            // item de TELA (-1 = linha parental); op (-1 = topico/mais)
  unsigned char pag, chev, trava, sense, bold, marca;   // marca: ajSenseMarcaValor
  signed char liga;          // -1 nao e interruptor
  float y, h, ext;           // ext: quanto a linha em foco cresce na "Lista"
  const char *ic;
  char rot[128], val[96], sub[96], cab[64];   // cab: o titulo do grupo que comeca nela
} PgLin;
typedef struct {
  int sec, sub, util, grupo, est21;
  int n, nPag, pag, foco, resto;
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
static float pgP, pgPDe, pgPT = 1;       // raiz -> pagina
static float pgListaA;                   // ilhas da pagina
static float pgTroca = 1, pgInT = 1;     // troca de nivel / de linha (0..1 em 220 ms)
static float pgPvA, pgPvEspera;          // a previa; e quanto ela espera a arte
static float pgRaizT = 1;                // troca da secao em foco na raiz
static int pgRaizSec = -1, pgRaizPronta;
static float pgLargT = 1;                // "Lista": 1 = ilha ate a direita, 0 = 760 e o inspetor (linear)
static int pgExpAnt = -1; static float pgExtAnt;   // a linha que perdeu o foco, fechando
static float pgEdT;                      // editor (0..1 linear em 320 ms)
static int pgEdOp = -1, pgEdPend;        // o editor que fecha ainda desenhado
static int pgPnTipoNada(void);
static GfxRect pgTr; static int pgTrOn, pgTrZona = -1;   // o rastro do foco
static int pgAt, pgNAt;                  // atalhos da raiz
static struct { short item; float x, y, w; char rot[96]; } pgAts[PG_P_ALVOS];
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
static float pgLarg(void) { return !pgLista() ? 0 : pgLargT >= 1 ? 1 : pgLargT <= 0 ? 0 : pgLargAlvo() ? 1 - exp2f(-10.0f * pgLargT) : exp2f(-10.0f * (1 - pgLargT)); }
static float pgInspA(void) { float k = pgLarg(); return k <= 0 ? 1 : k > 0.25f ? 0 : 1 - k * 4; }   // so quando a lista ja saiu da frente
static GfxRect pgListaIlha(void) {
  GfxRect r = pgR(176, 120, 760, 880);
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
static float pgPvEsc(void) {   // com a barra lateral fixa o inspetor encolhe
  GfxRect r = pgInspIlha();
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
static float pgTx(TxtEstilo e, const char *s, float x, float yc, int r, int g, int b, float maxW, float a) {
  TxtLinha t;
  if (!s || !s[0] || a <= 0.004f) return 0;
  t = maxW > 0 ? txt_linha_corta_bruta(e, s, r, g, b, 255, maxW) : txt_linha_bruta(e, s, r, g, b, 255);
  txt_desenhar_alpha(t, x, yc - t.h * 0.5f, a);
  return t.w;
}
static float pgTxD(TxtEstilo e, const char *s, float xd, float yc, int r, int g, int b, float maxW, float a) {
  TxtLinha t;
  if (!s || !s[0] || a <= 0.004f) return 0;
  t = maxW > 0 ? txt_linha_corta_bruta(e, s, r, g, b, 255, maxW) : txt_linha_bruta(e, s, r, g, b, 255);
  txt_desenhar_alpha(t, xd - t.w, yc - t.h * 0.5f, a);
  return t.w;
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
  memset(l, 0, sizeof *l);
  l->item = (short)i; l->op = -1; l->liga = -1; l->chev = 1;
  l->ic = t ? t->ic : "aj_sliders-horizontal";
  l->sense = t && t->tipo == PV_A_SENSE;
  if (t && !strcmp(t->tit, "Addons")) snprintf(l->rot, sizeof l->rot, "%s", pgTexto("Add-ons", "Addons"));
  else snprintf(l->rot, sizeof l->rot, "%s", i18n(TELA[i].titulo));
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
// Espalha as linhas em paginas e da a cada uma a posicao dela.
static void pgPaginar(PgVista *v) {
  int i, p = -1, na = 0, max = pgLista() ? 9 : 11, tot[PG_MAX] = { 0 }, ini[PG_MAX] = { 0 };
  for (i = 0; i < v->n; i++) {
    int quebra = i == 0 || (v->est21 && v->l[i].pag != v->l[i - 1].pag) || na >= max;
    if (quebra) { p++; na = 0; ini[p] = i; }
    v->l[i].h = (float)p;   // provisorio: a pagina corrente
    na++; tot[p]++;
  }
  v->nPag = p + 1;
  { float y = 0, passo = 66.0f, w = triU(760.0f - 32.0f);
    for (i = 0; i < v->n; i++) {
      PgLin *l = &v->l[i];
      int q = (int)l->h;
      if (ini[q] == i) {
        y = v->est21 ? 130.0f : 94.0f;
        passo = v->est21 ? (tot[q] <= 8 ? 73.0f : v->nPag > 1 && tot[q] > 10 ? 65.0f : 66.0f) : 66.0f;
      }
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
      l->y = y; l->pag = (unsigned char)q;
      y += l->h + passo - 64.0f;
    } }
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
static void pgMontar(void) {
  PgVista *v = &pgV;
  int i, sec = secAtual, k;
  pgTabela();
  v->n = 0; v->util = triUtil; v->sec = sec; v->sub = triSubmenu; v->grupo = pgParGrupo; v->leg[0] = 0; v->est21 = 0;
  if (triUtil == TRI_U_DIAG) { pgDiagMontar(v); pgPaginar(v); }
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
    pgPaginar(v);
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
    pgPaginar(v);
    if (!strcmp(TELA[triSubmenu].titulo, "Addons")) snprintf(v->tit, sizeof v->tit, "%s", pgTexto("Add-ons", "Addons"));
    else snprintf(v->tit, sizeof v->tit, "%s", i18n(TELA[triSubmenu].titulo));
    v->foco = 0;
    for (i = 0; i < v->n; i++) if (pgFocoLinha(&v->l[i])) v->foco = i;
    if (v->n) {
      int op = v->l[v->foco].op, pg = op == AJ_PAGINA_ESTILO || op == AJ_DET_PROG_TRILHA || op == AJ_LEG_QUEIMAR ? pgPranchaDe(op, uxValorAtual(op)) : pgs[v->foco] == 29 ? pgPranchaDe(AJ_LEG_SYNC_AUDIO_MOVEL, uxValorAtual(AJ_LEG_SYNC_AUDIO_MOVEL)) : pgCena[op] && pgDe[op] == 71 ? pgCena[op] : pgs[v->foco];
      pgLegenda(pg, sec, v->leg, sizeof v->leg);
    }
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
    for (i = 0; i < v->n; i++) if (pgFocoLinha(&v->l[i])) { v->foco = i; pgFoco = v->l[i].pag; }
    if (v->est21) { if (pgFoco == 200) snprintf(v->leg, sizeof v->leg, "%s", i18n("Mais opções")); else pgLegenda(pgFoco == 29 ? pgPranchaDe(AJ_LEG_SYNC_AUDIO_MOVEL, uxValorAtual(AJ_LEG_SYNC_AUDIO_MOVEL)) : pgFoco, sec, v->leg, sizeof v->leg); }   // 029 e 030: a mesma pagina, conforme a rede movel
    pgPaginar(v);
    if (!v->est21 && sec == 0 && mais >= 0 && v->n > 1 && v->l[v->n - 1].item == mais && !maisAberto[sec] && v->n <= 10) v->l[v->n - 1].y += 41.0f;
    if (sec == 2) snprintf(v->tit, sizeof v->tit, "%s", pgTexto("Fontes e add-ons", TELA[secIni[sec]].titulo));
    else snprintf(v->tit, sizeof v->tit, "%s", i18n(TELA[secIni[sec]].titulo));
  }
  if (pgLista() && !v->util) {   // sem paginas por prancha: uma lista corrida, foco neutro
    v->est21 = 0; v->leg[0] = 0; pgPaginar(v);
  }
  v->foco = 0;
  for (i = 0; i < v->n; i++) if (pgFocoLinha(&v->l[i])) v->foco = i;
  v->pag = v->n ? v->l[v->foco].pag : 0;
  v->resto = 0;
  for (i = 0; i < v->n; i++) if (v->l[i].pag > v->pag) v->resto++;
  // O rotulo comprido em foco abre em duas linhas quando ha espaco embaixo.
  if (v->n && !pgLista()) {
    PgLin *f = &v->l[v->foco];
    int ult = v->foco;
    float larg = 728.0f - 62.0f - 20.0f - (f->liga >= 0 ? 72.0f : f->val[0] ? fminf(240.0f, (float)txt_largura(TXT_VOD_20M, f->val)) + 24.0f : 0) - (f->chev ? 36.0f : 0);
    while (ult + 1 < v->n && v->l[ult + 1].pag == v->pag) ult++;
    if (v->est21 && !f->sub[0] && txt_largura(TXT_VOD_22B, f->rot) > triU(larg) && v->l[ult].y + 64.0f + 28.0f <= (v->resto ? 800.0f : 868.0f)) {
      f->h = 92.0f;
      for (i = v->foco + 1; i <= ult; i++) v->l[i].y += 28.0f;
    }
  }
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
    if (pgLista() && !novo.vp[0] && uxTemPadrao(op)) uxValorTexto(op, uxValorPadrao(op), novo.vp, sizeof novo.vp);
    if (ina) vis = req >= 0 ? "OK para ver o que falta" : NULL;
    if (vis) snprintf(novo.dica, sizeof novo.dica, "%s", pgTexto(vis, tp == AJL_ACAO ? "Abrir" : "Confirmar"));
    if (triSegElegivel(op) && !ina) snprintf(novo.dica2, sizeof novo.dica2, "%s", pgTexto("Segure OK para desconectar", ""));
    if (!pgPt() && novo.dica2[0] && i18n("Segure OK para desconectar")[0] == 'S') novo.dica2[0] = 0;
  }
  if (pgLista() && !pgV.util) novo.nDesc = pgQuebrar(TXT_VOD_21R, desc, triU(1380), novo.desc, 2);
  else novo.nDesc = pgQuebrar(est21 ? TXT_VOD_23M : TXT_VOD_21R, desc, est21 ? fminf(824.0f, w) : fminf(780.0f, w), novo.desc, novo.nota ? 2 : novo.aviso[0] ? 4 : est21 ? 5 : pgV.util == TRI_U_DIAG ? 3 : 2);
  novo.e.rot[sizeof novo.e.rot - 1] = 0;
  novo.pv = pvChaveDe(&novo.e);
  if (chave0 != novo.chave || q->est21 != novo.est21) {
    pgIAnt = *q; pgInT = 0; pgExpAnt = -1; pgExtAnt = 0;
    if (pgLista()) for (int i = 0; i < pgV.n; i++) if ((pgV.l[i].item >= 0 ? pgV.l[i].item + 1 : pgV.l[i].op) == chave0) { pgExpAnt = i; pgExtAnt = pgExtDe(&pgIAnt); }
  }
  *q = novo;
  pgV.l[pgV.foco].ext = pgLista() && !pgV.util ? pgExtDe(q) : 0;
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
static GfxRect pgMenuR(void) { return pgR(48, 120, 400.0f - 296.0f * pgProf(), 880); }
static GfxRect pgSecLinha(int j) {
  float p = pgProf(), y = pgSecY(j, p);
  return pgR(64, y - 28, 368.0f - 296.0f * p, 56);
}
static void pgRastro(int zona, GfxRect r, float raio, float a) {
  float d = fmaxf(fabsf(pgTr.x - r.x), fabsf(pgTr.y - r.y));
  if (zona != pgTrZona || ajustes_animacoes_reduzidas() || (pgLargT > 0 && pgLargT < 1)) { pgTr = r; pgTrZona = zona; pgTrOn = 0; return; }
  pgTrOn = 1;
  if (d > 8.0f) gfx_anel(pgTr, raio / fmaxf(1.0f, pgTr.h), 2.0f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.38f * a);
}
static void pgMenu(float g0) {
  float p = pgProf(), nomes = 1.0f - pgSuave(p / 0.6f), dx = pgDx();
  int j, corrente = triUtil == TRI_U_PARENTAL || (pgDest == 0 && triParental(triSecFoco)) ? nSecoes : pgDest ? secAtual : triSecFoco;
  int naRaiz = pgDest == 0, livre = triNavPonteiroLivre();
  gfx_opacidade_grupo = g0;
  if (nomes > 0.01f) {
    pgTx(TXT_VOD_40B, i18n("Ajustes"), dx + triU(80), triU(170), PG_FG, triU(330), nomes);
    for (j = 0; j < 3; j++) pgTx(TXT_VOD_16M, i18n(triGrupoNome(j)), dx + triU(80), triU(j == 0 ? 220 : j == 1 ? 479 : 738), PG_FG, triU(330), 0.66f * nomes);
  }
  if (p > 0.4f) pgIcCor("aj_sliders-horizontal", dx + triU(100), triU(188), 26, PG_FG, 0.66f * pgSuave((p - 0.4f) / 0.6f));
  for (j = 0; j <= nSecoes && j < 12; j++) {
    GfxRect r = pgSecLinha(j);
    int foco = naRaiz && !ajFolhaVisivel() && !registro_legal_aberto() && triIlha == TRI_SECOES && j == triSecFoco, cor = j == corrente;
    const char *ic = j == nSecoes ? "aj_shield" : TELA[secIni[j]].icone;
    float yc = r.y + r.h * 0.5f;
    if (naRaiz && triIlha == TRI_SECOES && foco) { pgRastro(1, r, triU(16), g0); gfx_opacidade_grupo = g0; pgFocoNeutro(r, triU(16), 1); }
    pgIcCor(ic, dx + triU(92 + 8 * p), yc, 26, PG_FG, foco || (cor && !naRaiz) ? 1.0f : 0.66f);
    if (nomes > 0.01f) pgTx(cor && naRaiz && triIlha == TRI_ATALHOS ? TXT_VOD_22B : TXT_VOD_22M, pgSecNome(j), dx + triU(118), yc, PG_FG, triU(300), nomes * (foco || cor ? 1.0f : 0.88f));
    if (livre && !triUtil) ponteiro_alvo(r.x, r.y, r.w, r.h, triPontSecao, triPontSecaoAbrir, j, 0);
  }
}

// --- O ALTO: OS ATALHOS E O CAMINHO ------------------------------------------------------
static void pgChips(float g0, float a) {
  static const char *const icones[] = { "aj_search", "aj_sliders-horizontal", "aj_wand-sparkles", "aj_rotate-ccw", "aj_sparkles" };
  static const char *const rot[] = { "Buscar ajuste", "Avançado", "Predefinições", "Diferentes do padrão", "O que o Nuvio faz?" };
  static char t[TRI_C_N][96];
  float x = pgDx() + triU(452), ar, ag, ab;
  int i, r8, g8, b8, tinta = ajTinta();
  static int difs;
  if (a <= 0.01f) return;
  if (pgQuadros % 30 == 1 || pgSujo) difs = uxContarDiferencas();
  ajustes_acento(&ar, &ag, &ab);
  ajAcento8(&r8, &g8, &b8);
  gfx_opacidade_grupo = g0 * a;
  for (i = 0; i < TRI_C_N; i++) {
    int foco = triIlha == TRI_CHIPS && !triUtil && i == triChip, av = i == TRI_C_AV && lig(AJ_AVANCADAS);
    float w, tx, wt;
    char cont[16] = "";
    GfxRect r;
    snprintf(t[i], sizeof t[i], "%s", i18n(rot[i]));
    if (av) snprintf(t[i], sizeof t[i], "%s · %s", i18n(rot[i]), i18n("Ligado"));
    if (i == TRI_C_DIF && difs) snprintf(cont, sizeof cont, " · %d", difs);
    tx = i == TRI_C_BUSCA ? 34.0f : 0;
    wt = (float)txt_largura_familia(foco ? TXT_VOD_22B : TXT_VOD_22M, t[i], txt_fonte_interface());
    w = 44.0f + tx + wt + (cont[0] ? 4.0f + (float)txt_largura_familia(TXT_VOD_22M, cont, txt_fonte_interface()) : 0);
    r = (GfxRect){ x, triU(35), w, triU(56) };
    if (foco) { ajPilulaAcento(r, r.h * 0.5f, 1); }
    if (i == TRI_C_BUSCA) pgIcCor(icones[i], x + 22 + 12, r.y + r.h * 0.5f, 24, foco ? tinta : 243, foco ? tinta : 242, foco ? tinta : 239, 1);
    if (foco) pgTx(TXT_VOD_22B, t[i], x + 22 + tx, r.y + r.h * 0.5f, tinta, tinta, tinta, 0, 1);
    else if (av) pgTx(TXT_VOD_22M, t[i], x + 22 + tx, r.y + r.h * 0.5f, r8, g8, b8, 0, 1);
    else pgTx(TXT_VOD_22M, t[i], x + 22 + tx, r.y + r.h * 0.5f, PG_FG, 0, 1);
    if (cont[0]) { if (foco) pgTx(TXT_VOD_22M, cont, x + 26 + tx + wt, r.y + r.h * 0.5f, tinta, tinta, tinta, 0, 0.7f); else pgTx(TXT_VOD_22M, cont, x + 26 + tx + wt, r.y + r.h * 0.5f, PG_FG, 0, 0.66f); }
    if (a > 0.9f && triNavPonteiroLivre()) ponteiro_alvo(r.x, r.y, r.w, r.h, triPontChip, NULL, i, 0);
    x += w + 4.0f;
  }
}
static void pgCaminho(float g0, float a) {
  const char *p[4];
  int n = 0, i, claro = pgV.est21;
  float x = pgDx() + triU(212), y = triU(63), fim = triPx(NV_LAYOUT_REAL_W - 260.0f);
  if (a <= 0.01f) return;
  p[n++] = i18n("Ajustes");
  if (pgV.util == TRI_U_PARENTAL) {
    p[n++] = i18n("Controle parental");
    if (pgV.grupo >= 0) p[n++] = pgV.tit;
  } else if (pgV.util == TRI_U_DIAG) { p[n++] = pgSecNome(secAtual); p[n++] = pgV.tit; }
  else {
    p[n++] = pgSecNome(pgV.sec);
    if (pgV.sub >= 0) p[n++] = pgV.tit;
  }
  gfx_opacidade_grupo = g0 * a;
  for (i = 0; i < n; i++) {
    int ult = i == n - 1;
    float w = ult ? pgTx(TXT_VOD_22M, p[i], x, y, PG_FG, fim - x, 1) : claro ? pgTx(TXT_VOD_22M, p[i], x, y, PG_MUDO, 420, 1) : pgTx(TXT_VOD_22M, p[i], x, y, PG_FG, 420, 0.66f);
    x += w + 12.0f;
    if (!ult) { pgIcCor("aj_chevron-right", x + 10, y, 20, PG_MUDO, claro ? 1 : 0.9f); x += 32.0f; }
  }
  if (a > 0.9f && triSubmenu >= 0 && !triUtil && triNavPonteiroLivre())
    ponteiro_alvo(pgDx() + triU(212), triU(35), triU(420), triU(56), NULL, triPontSubVoltar, 0, 0);
}

// --- AS LINHAS ---------------------------------------------------------------------------
// O interruptor das pranchas: trilho verde ligado, cinza desligado, o icone da
// opcao dentro do botao branco. Ligado #27AF74, desligado #505865; sobre a linha
// branca #16835B e #798293.
static void pgInterruptor(const PgLin *l, float xd, float yc, int branca, float a) {
  float on = l->op >= 0 ? anim_clamp(aj2PilulaOn(l->op, l->liga), 0, 1) : l->liga ? 1.0f : 0.0f;
  float cr = branca ? 22 : 39, cg = branca ? 131 : 175, cb = branca ? 91 : 116, dr = branca ? 121 : 80, dg = branca ? 130 : 88, db = branca ? 147 : 101;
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
// Onde a linha i esta agora: na "Lista" a do foco abre e a anterior fecha.
static GfxRect pgLinhaR(const PgVista *v, int i, GfxRect ilha, float dy) {
  const PgLin *l = &v->l[i];
  float y = l->y, h = l->h, k = pgLarg();
  if (k > 0 && v == &pgV) {
    float t = ajustes_animacoes_reduzidas() ? 1 : pgSuave(pgInT), e = v->l[v->foco].ext * t * k, f = pgExtAnt * (1 - t) * k;
    int ant = pgExpAnt >= 0 && pgExpAnt < v->n && pgExpAnt != v->foco && v->l[pgExpAnt].pag == v->pag ? pgExpAnt : -1;
    if (i == v->foco) h += e; else if (i > v->foco) y += e;
    if (ant >= 0) { if (i == ant) h += f; else if (i > ant) y += f; }
  }
  return (GfxRect){ ilha.x + triU(16), ilha.y + triU(y) + dy, ilha.w - triU(32), triU(h) };
}
// O aviso do inspetor: em ambar com o elo; o que deu certo vai em cinza com o visto.
static void pgAviso(const PgInsp *q, float x, float yc, float w, float a) {
  if (q->avisoTom == 2) { pgIcCor("aj_check", x + 11, yc, 22, PG_MUDO, a); pgTx(TXT_VOD_18M, q->aviso, x + 34, yc, PG_MUDO, w - 34, a); }
  else { pgIcCor("aj_link", x + 11, yc, 22, PG_AVISO, a); pgTx(TXT_VOD_18M, q->aviso, x + 34, yc, PG_AVISO, w - 34, a); }
}
// A explicacao embutida na linha em foco (L4TDnS): texto, Agora, Padrao, Vale para.
static void pgLinhaExp(GfxRect r, float a) {
  const PgInsp *q = &pgI;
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
static int pgFocoBranco(int est21) { return est21 && !ajustes_foco_acento(); }
static void pgLinha(const PgVista *v, int i, GfxRect ilha, float dy, float a, int foco, int apag) {
  const PgLin *l = &v->l[i];
  GfxRect r = pgLinhaR(v, i, ilha, dy);
  int abre = r.h > triU(l->h) + 0.5f;
  float yc = r.y + (abre ? triU(l->h) * 0.5f + (triU(28.5f) - triU(l->h) * 0.5f) * (l->ext > 0 && foco ? pgSuave(pgInT) : 0) : r.h * 0.5f), xd = r.x + r.w - triU(20), x = r.x + triU(62), al = l->trava ? (foco ? 0.72f : 0.55f) : 1.0f, maxW;
  int branca = foco && pgFocoBranco(v->est21), c21 = v->est21;
  if (apag) al *= 0.88f;
  if (foco) {
    if (branca) gfx_cor(r, triU(16) / r.h, PG_C(NV_C_FOCUS_ROW_BG), a);
    else pgFocoNeutro(r, triU(16), a);
    if (abre) pgLinhaExp(r, a * pgLarg() * triClamp(pgInT * 2 - 1, 0, 1));
  }
  if (l->sense) pgSenseIc(r.x + triU(33), yc, 26, a * al);
  else if (branca) pgIcCor(l->ic, r.x + triU(33), yc, 26, PG_ESC, a * al);
  else pgIcCor(l->ic, r.x + triU(33), yc, 26, PG_FG, a * al * (foco ? 1.0f : c21 ? 0.92f : 0.88f));
  if (l->chev) {
    const char *ch = l->chev == 2 ? "aj_chevron-up" : "aj_chevron-right";
    if (branca) pgIcCor(ch, xd - 12, yc, 24, PG_ESC2, a);
    else if (c21) pgIcCor(ch, xd - 12, yc, 24, PG_MUDO, a);
    else pgIcCor(ch, xd - 11, yc, 22, PG_FG, a * 0.66f);
    xd -= c21 ? 36 : 38;
  }
  if (l->liga >= 0) { pgInterruptor(l, xd, yc, branca, a); xd -= 56 + 16; }
  else {
    if (l->trava) { if (branca) pgIcCor("aj_lock", xd - 11, yc, 22, PG_ESC2, a); else pgIcCor("aj_lock", xd - 11, yc, 22, PG_MUDO, a); xd -= 34; }
    if (l->val[0]) {
      TxtEstilo e = c21 ? TXT_VOD_20M : TXT_VOD_22M;
      float mw = fmaxf(120.0f, xd - x - (float)txt_largura_familia(TXT_VOD_22M, l->rot, txt_fonte_interface()) - 24.0f);
      if (branca) xd -= pgTxD(e, l->val, xd, yc, PG_ESC2, mw, a) + 20;
      else if (c21) xd -= pgTxD(e, l->val, xd, yc, PG_MUDO, mw, a * al) + 20;
      else xd -= pgTxD(e, l->val, xd, yc, PG_FG, mw, a * al * 0.66f) + 20;
      if (l->marca == 1) { pgSenseIc(xd + 4, yc, 18, a); xd -= 22; }
      else if (l->marca == 2) { gfx_cor((GfxRect){ xd + 3, yc - 4, 8, 8 }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_BCC5D3FF), a); xd -= 18; }
    }
  }
  maxW = xd - x;
  if (l->sub[0]) {
    if (branca) { pgTx(TXT_VOD_22B, l->rot, x, yc - 12, PG_ESC, maxW, a * al); pgTx(TXT_VOD_16M, l->sub, x, yc + 15, PG_ESC2, maxW, a * al); }
    else { pgTx(TXT_VOD_22M, l->rot, x, yc - 12, PG_TX, maxW, a * al); pgTx(TXT_VOD_16M, l->sub, x, yc + 15, PG_MUDO, maxW, a * al); }
  } else if (l->h > 70.0f) {
    if (branca) txt_bloco_corta_bruto(TXT_VOD_22B, l->rot, PG_ESC, x, yc - 29, maxW, 29, a * al, 2);
    else txt_bloco_corta_bruto(TXT_VOD_22B, l->rot, PG_TX, x, yc - 29, maxW, 29, a * al, 2);
  } else if (branca) pgTx(TXT_VOD_22B, l->rot, x, yc, PG_ESC, maxW, a * al);
  else pgTx((foco && c21) || l->bold ? TXT_VOD_22B : TXT_VOD_22M, l->rot, x, yc, PG_FG, maxW, a * al);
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
static void pgListaCorpo(const PgVista *v, float g0, float a, float dy, int viva) {
  GfxRect ilha = pgListaIlha();
  int i, ed = pgEdOp >= 0 || pgPnFocado() || (uxEditor && uxOp >= 0);
  if (a <= 0.01f) return;
  gfx_opacidade_grupo = g0 * a;
  if (v->est21) {
    pgTx(txt_largura_familia(TXT_VOD_38B, v->tit, txt_fonte_interface()) > triU(470) ? TXT_VOD_34B : TXT_VOD_38B, v->tit, ilha.x + triU(36), ilha.y + triU(52) + dy, PG_TX, ilha.w - triU(72), 1);
    pgTx(TXT_VOD_20M, v->leg, ilha.x + triU(36), ilha.y + triU(100) + dy, PG_MUDO, ilha.w - triU(72), 1);
  } else pgTx(TXT_VOD_40B, v->tit, ilha.x + triU(36), ilha.y + triU(52) + dy, PG_FG, ilha.w - triU(72), 1);
  for (i = 0; i < v->n; i++) {
    const PgLin *l = &v->l[i];
    int foco = i == v->foco && viva && triIlha == TRI_LISTA && !focoIndice, folha = ajFolhaVisivel() || registro_legal_aberto();
    GfxRect r;
    if (l->pag != v->pag) continue;
    if (l->cab[0]) pgTx(TXT_VOD_16M, l->cab, ilha.x + triU(36), ilha.y + triU(l->y - 18.0f) + dy, PG_FG, ilha.w - triU(72), 0.66f);
    r = pgLinhaR(v, i, ilha, dy);
    if (foco && !folha && !(ed && pgEdT > 0.6f)) { pgRastro(3 + v->pag * 4 + (v->sub + 2) * 64, r, triU(16), 1); }
    if (foco && (folha || (ed && pgEdT > 0.6f))) {   // o editor (ou a folha) e o dono do foco: a linha fica em negrito, sem placa
      PgVista *m = (PgVista *)v;
      m->l[i].bold = 1;
      pgLinha(v, i, ilha, dy, 1, 0, 0);
      m->l[i].bold = 0;
    } else pgLinha(v, i, ilha, dy, 1, foco, 0);
    if (viva && ajPontLista && l->item >= 0) ponteiro_alvo(r.x, r.y, r.w, r.h, ajPonteiroItem, NULL, l->item, 0);
    else if (viva && ajPontUtil && l->item < 0) ponteiro_alvo(r.x, r.y, r.w, r.h, pgPontPar, NULL, l->op, 0);
  }
  if (v->resto) {
    char b[96];
    TxtLinha t;
    float y = ilha.y + triU(836);
    snprintf(b, sizeof b, pgTexto(v->resto == 1 ? "Mais %d opção abaixo" : "Mais %d opções abaixo", "%d opções"), v->resto);
    t = txt_linha_bruta(TXT_VOD_20M, b, PG_MUDO, 255);
    pgIcCor("aj_chevrons-down", ilha.x + triU(49), y, 24, PG_MUDO, 1);
    txt_desenhar_alpha(t, ilha.x + triU(78), y - t.h * 0.5f, 1);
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
static void pgInspTexto(const PgInsp *q, GfxRect m, float g0, float a, float dy) {
  float x = m.x + triU(36), w = m.w - triU(72), y;
  int i;
  if (a <= 0.01f) return;
  gfx_opacidade_grupo = g0 * a;
  if (q->est21) {
    pgTx(TXT_VOD_31B, q->tit, x, m.y + triU(491) + dy, PG_TX, w, 1);
    for (i = 0; i < q->nDesc; i++) pgTx(TXT_VOD_23M, q->desc[i], x, m.y + triU(541 + 29.4f * i) + dy, 223, 226, 235, 0, 1);
    if (q->aviso[0]) {
      float ya = m.y + triU(541 + 29.4f * q->nDesc + 14) + dy;
      pgAviso(q, x, ya, w, 1);
    }
    if (q->nNota) {   // a faixa de origem, com a marca do Sense ou da pessoa
      GfxRect f = { x, m.y + triU(602) + dy, w, triU(q->nNota > 1 ? 80 : 56) };
      float yf = f.y + f.h * 0.5f;
      ajNeutro(f, triU(16), 0.06f, AJ_CHIP_SOL, 1);
      if (q->nota == 1) pgSenseIc(x + 26, yf, 22, 1); else pgIcCor("aj_user-round", x + 26, yf, 22, PG_FG, 0.88f);
      for (i = 0; i < q->nNota; i++) pgTx(TXT_VOD_20M, q->notaTx[i], x + 50, yf + 29.0f * (i - (q->nNota - 1) * 0.5f), PG_FG, w - 70, 0.88f);
    }
    gfx_cor((GfxRect){ x, m.y + triU(698), w, 1 }, 0, 1, 1, 1, 0.125f);
    y = m.y + triU(740);
    if (q->vp[0]) { float l = pgTx(TXT_VOD_20M, i18n("Padrão"), x + triU(500), y, PG_MUDO, triU(130), 1); pgTx(TXT_VOD_23M, q->vp, x + triU(500) + fmaxf(l + 20, triU(120)), y - 1, PG_TX, w - triU(630), 1); }
    pgTx(TXT_VOD_20M, q->r1, x, y, PG_MUDO, triU(200), 1);
    pgTx(TXT_VOD_23M, q->v1, x + triU(210), y - 1, PG_TX, w - triU(210), 1);
    y = m.y + triU(803);
    pgTx(TXT_VOD_20M, pgTexto("Controle remoto", "Controle"), x, y, PG_MUDO, triU(204), 1);
    if (q->dica[0]) {
      pgIcCor("aj_circle-check", x + triU(222), y + 1, 24, PG_MUDO, 1);
      pgTx(TXT_VOD_21M, q->dica, x + triU(248), y - 1, PG_TX, triU(350), 1);
      pgIcCor("aj_undo-2", x + triU(626), y, 24, PG_MUDO, 1);
      pgTx(TXT_VOD_21M, i18n("Voltar"), x + triU(652), y - 1, PG_TX, w - triU(652), 1);
    } else {
      pgIcCor("aj_undo-2", x + triU(222), y, 24, PG_MUDO, 1);
      pgTx(TXT_VOD_21M, i18n("Voltar"), x + triU(248), y - 1, PG_TX, triU(350), 1);
    }
    if (q->dica2[0]) pgTx(TXT_VOD_18M, q->dica2, x + triU(248), y + triU(35), PG_MUDO, w - triU(248), 1);
    return;
  }
  pgTx(TXT_VOD_28B, q->tit, x, m.y + triU(529) + dy, PG_FG, w, 1);
  for (i = 0; i < q->nDesc; i++) pgTx(TXT_VOD_21R, q->desc[i], x, m.y + triU(571 + 29.4f * i) + dy, PG_FG, 0, 0.88f);
  y = m.y + triU(622 + 29.4f * (q->nDesc > 1 ? q->nDesc - 1 : 0)) + dy;
  if (q->aviso[0]) { pgAviso(q, x, y, w, 1); y += triU(39); }
  pgTx(TXT_VOD_16M, q->r1, x, y, PG_FG, triU(140), 0.66f);
  pgTx(TXT_VOD_22M, q->v1, x + triU(148), y, PG_FG, w - triU(148), 1);
  if (q->v2[0]) { y += triU(39); pgTx(TXT_VOD_16M, q->r2, x, y, PG_FG, triU(140), 0.66f); pgTx(TXT_VOD_22M, q->v2, x + triU(148), y, PG_FG, w - triU(148), 1); }
}
static void pgPreviaDes(GfxRect m, float g0, float a) {
  float e = pgPvEsc(), H = pvCena[0].H > 0 ? pvCena[0].H : PV_H21, raio = pvCena[0].H > PV_H21 ? 20.0f : 24.0f;
  GfxRect r = { m.x + triU(36), m.y + triU(28), PV_W * e, H * e };
  if (a <= 0.01f) return;
  gfx_opacidade_grupo = g0 * a;
  if (pgPvA < 0.999f) gfx_cor(r, raio * e / r.h, 1, 1, 1, 0.05f);
  pvEsc = e;
  pvMostrar(&pvCena[0], r.x, r.y, H, raio, pgPvA);
  pvEsc = 1;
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
  w = 20 + 24 + 12 + (float)txt_largura(uxRodape ? TXT_VOD_22B : TXT_VOD_22M, "Restaurar padrão") + 22;
  r = (GfxRect){ x, yc - triU(28), w, triU(56) };
  if (ajPontEditor) ponteiro_alvo(r.x, r.y, r.w, r.h, ajPontEdRodape, NULL, 0, 0);
  if (uxRodape) { int t = ajTinta(); ajPilulaAcento(r, r.h * 0.5f, 1);
    pgIcCor("aj_rotate-ccw", x + 32, yc, 24, t, t, t, 1); pgTx(TXT_VOD_22B, i18n("Restaurar padrão"), x + 56, yc, t, t, t, 0, 1);
  } else { pgIcCor("aj_rotate-ccw", x + 32, yc, 24, PG_FG, 0.88f); pgTx(TXT_VOD_22M, i18n("Restaurar padrão"), x + 56, yc, PG_FG, 0, 0.88f); }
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
  int palco = n <= 4 && op != AJ_ICONE_APP && op != AJ_LOGO_APP && !cat, sub = cat || (palco && pgSubOpcao(op, ajOpcoesListaVal(op, 0)) != NULL);
  float x = m.x + triU(36), w = m.w - triU(72), y, base = m.y + triU(uxTemPadrao(op) ? 646 : 700), passo = triU(58);
  char b[200];
  if (palco) {   // escolha curta: a cena muda com o valor pendente
    float e = pgPvEsc(), k = 300.0f / (pvCena[0].H > 0 ? pvCena[0].H : PV_H21);
    GfxRect r = { x, m.y + triU(28), PV_W * e, 300 * e };
    gfx_cor(r, 20 * e / r.h, 1, 1, 1, 0.05f);
    pvEsc = e * k;
    pvMostrar(&pvCena[0], r.x + (r.w - PV_W * pvEsc) * 0.5f, r.y, pvCena[0].H, 20.0f / k, pgPvA);
    pvEsc = 1;
    y = m.y + triU(368);
    pgTx(TXT_VOD_28B, pgRotulo(op), x, y, PG_FG, w, 1);
    y += triU(26);
    { const char *aj = efeitoOpcao(op);
      int pg = pgPranchaDe(op, pend);
      if (!aj || !aj[0]) aj = pg > 0 && PG_PAGINA[pg].op == op && PG_PAGINA[pg].desc ? (pgDescServe(op, pend) ? pgTexto(PG_PAGINA[pg].desc, ajudaOpcao(op)) : beneficioProprio(op)) : ajudaOpcao(op);
      y += txt_bloco_corta(TXT_VOD_21R, aj, PG_FG, x, y, fminf(w, 780), 29.4f, 0.88f, 2) + triU(18); }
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
  for (i = ini; i < n && i < ini + vis; i++) {
    int v = ajOpcoesListaVal(op, i), foco = !uxRodape && v == pend, fora = pgOpcaoFora(op, v);
    GfxRect r = { m.x + triU(36), y, m.w - triU(72), sub ? triU(90) : triU(56) };
    const char *sb = cat ? uxCategorias[v].conta : sub ? pgSubOpcao(op, v) : NULL;
    float tx = r.x + triU(20), dir = r.x + r.w - triU(20), yc = y + r.h * 0.5f, al = fora ? 0.38f : foco ? 1.0f : 0.88f;
    uxValorTexto(op, v, b, sizeof b);
    if (op == AJ_TEX_MB && fora && OPCOES[op].valores) snprintf(b, sizeof b, "%s", i18n(OPCOES[op].valores[v]));
    if (foco) pgFocoNeutro(r, triU(16), a);
    if (ajPontEditor) ponteiro_alvo(r.x, r.y, r.w, r.h, fora ? NULL : ajPontEdValor, cat || op == AJ_IPTV_CONTA || ajIptvMenu(op) ? ajIptvToqueEscolher : NULL, v, 0);
    if (op == AJ_ICONE_APP) { iconeapp_desenhar(v, (GfxRect){ tx, yc - 22, 44, 44 }, 1, foco ? 1 : 0.7f); tx += 58; }
    if (op == AJ_LOGO_APP) { logoapp_miniatura(v, (GfxRect){ tx, yc - 22, 44, 44 }, 1, foco ? 1 : 0.7f); tx += 58; }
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
    y += passo;
  }
  if (ini > 0) pgIcCor("aj_chevron-up", m.x + m.w - triU(48), m.y + triU(79), 22, PG_MUDO, 1);
  if (ini + vis < n) pgIcCor("aj_chevron-down", m.x + m.w - triU(48), y + 6, 22, PG_MUDO, 1);
  if (cat) { if (ajPontEditor) ajToqueBotoes(m.x + m.w - triU(36), m.y + triU(700), 1.0f); return; }
  pgRestaurar(m, op, m.y + triU(682));
  pgFatosEd(m, op, pend, m.y + triU(748));
  (void)g0;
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
static void pgInspetor(float g0, float a) {
  GfxRect m = pgInspIlha();
  float t = pgSuave(pgInT), g = 1.0f - exp2f(-10.0f * pgEdT), ae = pgEdT >= 1 ? 1 : triClamp((g - 0.6f) / 0.4f, 0, 1), an = 1.0f - triClamp(g / 0.6f, 0, 1);
  if (pgEdT <= 0) { ae = 0; an = 1; }
  if (a <= 0.01f) return;
  if (ajPenParentEditor >= 0) { gfx_opacidade_grupo = g0 * a; pgCamada(); triParentalEscolha(m); return; }
  if (an > 0.01f) {
    if (!(pgPn.tipo && pgPn.H == pvCena[0].H)) pgPreviaDes(m, g0, a * an);
    if (pgInT < 0.5f && pgIAnt.tit[0] && !ajustes_animacoes_reduzidas()) pgInspTexto(&pgIAnt, m, g0, a * an * (1 - 2 * pgInT), 0);
    pgInspTexto(&pgI, m, g0, a * an * t, 8.0f * (1 - t));
  }
  if (pgEdOp >= 0) pgEditor(m, g0 * a, ae);
  else if (pgPn.tipo) pgPnDesenhar(m, g0, a * ae);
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
static PvCena pgRz[3];
static int pgRaizPrep;   // quantos dos tres ja estao prontos para a secao em foco
static int pgRaizPreparar(void) {
  int k, s = triSecFoco > nSecoes ? 0 : triSecFoco;
  for (k = 0; k < 3; k++) {
    const PgCartao *c = &PG_RAIZ[s < 12 ? s : 11][k];
    PvEst e;
    unsigned ch;
    memset(&e, 0, sizeof e);
    e.pg = c->pg; e.tipo = c->tipo ? c->tipo : PG_PAGINA[c->pg].tipo; e.op = c->op ? c->op : c->pg ? PG_PAGINA[c->pg].op : 0;
    e.liga = c->pg && e.op >= 0 && ajTipo(e.op) == AJL_TOG ? 1 : -1; e.H = PV_HN1;
    ch = pvChaveDe(&e);
    if (pgRz[k].pronta && pgRz[k].chave == ch && !(pgRz[k].faltas && pgRz[k].idade > 0.05f)) continue;
    pvSemSelo = 1;
    pvPrepararEsc(&pgRz[k], &e, ch, PG_TV[k][2] / PV_W);
    pvSemSelo = 0;
    pgRaizPrep = k + 1;
    return k == 2;
  }
  pgRaizPrep = 3;
  return 1;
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
    for (i = 0; i < pgNAt; i++) {
      float w = 56.0f + (float)txt_largura_familia(TXT_VOD_22M, pgAts[i].rot, txt_fonte_interface());
      if (naLin && (x + w > 1872 || (lin == 0 && naLin >= 4))) { x = 472; y += 60; lin++; naLin = 0; }
      if (lin > 2) { pgNAt = i; break; }
      pgAts[i].x = x; pgAts[i].y = y; pgAts[i].w = w; x += w + 4; naLin++;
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
static void pgPontAt(int i, int b) { (void)b; if (uxEditor || i < 0 || i >= pgNAt) return; triIlha = TRI_ATALHOS; focoIndice = 1; pgAt = i; }
static void pgRaiz(float g0, float a) {
  float dx = pgDx(), t = pgSuave(pgRaizT), fim = triXFim();
  GfxRect m = pgR(472, 120, 1400, 520);
  int k, s = triSecFoco;
  if (a <= 0.01f) return;
  if (m.x + m.w > fim) m.w = fim - m.x;
  gfx_opacidade_grupo = g0 * a;
  { float e = m.w / triU(1400);
    for (k = 0; k < 3; k++) {
      const float *q = PG_TV[k];
      GfxRect r = { m.x + triU(q[0]) * e, m.y + triU(q[1]), triU(q[2]) * e, triU(q[3]) * e };
      const char *nome = triParental(s) || s < 12 ? PG_RAIZ[triParental(s) ? 11 : s][k].nome : "";
      const char *rt = s == 0 ? nome : pgTexto(nome, NULL);
      TxtEstilo es = k == 2 && s == 0 ? TXT_VOD_22B : TXT_VOD_22M;
      float w = 44.0f + (float)txt_largura_familia(es, rt, txt_fonte_interface()), yy = m.y + triU(382);
      GfxRect c = { r.x + (r.w - w) * 0.5f, yy, w, triU(40) };
      gfx_opacidade_grupo = g0 * a;
      gfx_sombra_sob((GfxRect){ r.x - 30, r.y - 18, r.w + 60, r.h + 60 }, 1.0f, 0.0f, 0.5f, 0, 0, 0, 0.5f, r, 14, 1);
      if (pgRaizPrep <= k || t < 1) gfx_cor(r, 14 / r.h, GFX_TOK_RGB(NV_C_HOME21_C_14161A), 1);
      if (pgRaizPrep > k) { gfx_opacidade_grupo = g0 * a * t; gfx_mini_desenhar(&pgRz[k].mini, r, 14, 1); }
      gfx_opacidade_grupo = g0 * a * (s ? t : 1);
      ajNeutro(c, c.h * 0.5f, 0.12f, AJ_CHIP_SOL, 1);
      pgTx(es, rt, c.x + 22, c.y + c.h * 0.5f, PG_FG, 0, 1);
    } }
  gfx_opacidade_grupo = g0 * a * t;
  { float dy = 8 * (1 - t);
    const char *aj = triParental(s) ? pgTexto("PIN, perfil infantil e limites de cada perfil.", "PIN e limites por perfil") : i18n(SECAO_AJUDA[s]);
    char b[400];
    pgTx(TXT_VOD_40B, pgSecNome(s), dx + triU(472), triU(696) + dy, PG_FG, fim - dx - triU(472), 1);
    snprintf(b, sizeof b, "%s", aj);
    if (lig(AJ_AVANCADAS)) {   // a frase inteira ou nada: nunca com reticencias
      size_t u = strlen(b);
      snprintf(b + u, sizeof b - u, " %s", pgTexto("Com Avançado ligado, as opções técnicas aparecem em todas as seções.", ""));
      if (txt_largura_familia(TXT_VOD_21R, b, txt_fonte_interface()) > fim - dx - triU(472)) b[u] = 0;
    }
    pgTx(TXT_VOD_21R, b, dx + triU(472), triU(743) + dy, PG_FG, fim - dx - triU(472), 0.88f); }
  for (k = 0; k < pgNAt; k++) {
    int f = triIlha == TRI_ATALHOS && k == pgAt, t8 = ajTinta();
    GfxRect r = { dx + triU(pgAts[k].x), triU(pgAts[k].y), pgAts[k].w, triU(56) };
    if (f) { pgRastro(2, r, r.h * 0.5f, 1); ajPilulaAcento(r, r.h * 0.5f, 1); }
    if (f) { TxtLinha l = txt_linha_bruta(TXT_VOD_22B, pgAts[k].rot, t8, t8, t8, 255); txt_desenhar_alpha(l, r.x + (r.w - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f, 1); }
    else pgTx(TXT_VOD_22M, pgAts[k].rot, r.x + 28, r.y + r.h * 0.5f, PG_FG, 0, 0.88f);
    if (a > 0.9f && triNavPonteiroLivre()) ponteiro_alvo(r.x, r.y, r.w, r.h, pgPontAt, NULL, k, 0);
  }
}
static int pgTemAtalhos(void) { if (!pgNAt || pgRaizSec != triSecFoco) { pgAt = 0; pgAtalhosMontar(); pgRaizSec = -1; } return pgNAt > 0; }
static int pgAtalhosEvento(SDL_Keycode k) {
  int i, melhor = -1;
  float cx, d = 1e9f;
  if (!pgNAt) { triIlha = TRI_SECOES; return 1; }
  if (uxVoltar(k)) { triIlha = TRI_SECOES; return 1; }
  if (uxOk(k)) { pgAtAbrir(pgAt); return 1; }
  if (k == SDLK_RIGHT) { if (pgAt + 1 < pgNAt && pgAts[pgAt + 1].y == pgAts[pgAt].y) pgAt++; return 1; }
  if (k == SDLK_LEFT) { if (pgAt > 0 && pgAts[pgAt - 1].y == pgAts[pgAt].y) pgAt--; else triIlha = TRI_SECOES; return 1; }
  if (k != SDLK_UP && k != SDLK_DOWN) return 1;
  cx = pgAts[pgAt].x + pgAts[pgAt].w * 0.5f;
  for (i = 0; i < pgNAt; i++) {
    float dy = pgAts[i].y - pgAts[pgAt].y, e = fabsf(pgAts[i].x + pgAts[i].w * 0.5f - cx);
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
  snprintf(b, sizeof b, "%d.%d.%.2f.%d.%d.%d.%d.%d.%u.%.0f.%.0f.%.0f.%.0f.%.3f.%d.%d", pgBaseQuem, pgDest, pgLarg(), ajVid(), ajustes_vidro_contorno(), vp[2], vp[3], (int)ajustes_home_layout(),
           gfx_ctx_geracao(), ar * 255, ag * 255, ab * 255, pgDx(), ajustes_tamanho_ajustes(), fundo_modo(), ajustes_vidro_fosco());
  return pvMistura(2166136261u, b);
}
static int pgBaseServe(void) {
  int parado = (!pgLista() || pgLargT == (float)pgLargAlvo()) && pgP == (float)pgDest && pgListaA == (float)pgDest && gfx_opacidade_grupo >= 0.999f && !gfx_transformado() && !gfx_mini_ativo();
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

// --- A TELA ------------------------------------------------------------------------------------
static void pgDesenhar(int modal) {
  float g0 = gfx_opacidade_grupo, p = pgProf(), nomes = 1.0f - pgSuave(p / 0.6f), la = pgListaA, k = triClamp(pgTroca * 2, 0, 1), t = pgSuave(pgTroca);
  int red = ajustes_animacoes_reduzidas(), lista = pgDest || la > 0.01f;
  pgBaseQuem = 0;
  if (!pgBaseUsar()) {
    ajFundo();
    pgIlhaMat(pgMenuR(), 36, 1);
    if (nomes > 0.01f) { GfxRect m = pgR(472, 120, 1400, 520); if (m.x + m.w > triXFim()) m.w = triXFim() - m.x; pgIlhaMat(m, 36, nomes); }
    if (la > 0.01f) { pgIlhaMat(pgListaIlha(), 36, la); pgIlhaMat(pgInspIlha(), 36, la * pgInspA()); }
    pgBaseGuardar();
  }
  pgMenu(g0);
  pgChips(g0, nomes);
  if (nomes > 0.01f) pgRaiz(g0, nomes);
  pgCaminho(g0, la);
  if (lista) {
    float sobe = red ? 0 : 24.0f * (1 - anim_suave(la));
    if (k < 1 && pgAnt.n && !red) pgListaCorpo(&pgAnt, g0, la * (1 - k), 0, 0);
    pgListaCorpo(&pgV, g0, la * t, sobe + (red ? 0 : 24.0f * (1 - t)), pgDest);
    pgInspetor(g0, la * pgInspA());
  }
  gfx_opacidade_grupo = g0;
  (void)modal;
}

// --- O TEMPO ---------------------------------------------------------------------------------
static unsigned pgChaveVista(void) {
  char b[96];
  snprintf(b, sizeof b, "%d.%d.%d.%d.%d.%d", secAtual, triSubmenu, triUtil, pgParGrupo, pgV.pag, pgV.est21);
  return pvMistura(2166136261u, b);
}
static void pgLiberar(void) {
  int k;
  pgBaseLiberar();
  pvLiberar();
  for (k = 0; k < 3; k++) { gfx_mini_liberar(&pgRz[k].mini); memset(&pgRz[k], 0, sizeof pgRz[k]); }
  pgRaizPrep = 0;
}
static void pgIniciar(void) {
  pgDest = triProfundidade() > 0; pgP = pgPDe = (float)pgDest; pgPT = 1; pgListaA = (float)pgDest;
  pgTroca = pgInT = 1; pgPvA = 0; pgEdT = 0; pgEdOp = -1; pgTrZona = -1; pgSujo = 1; pgRaizSec = -1; pgAt = 0; pgParGrupo = -1; pgParVolta = 0;
  pgFilaN = 0; pgOcupado = 0; pgI.chave = 0; pgI.tit[0] = pgIAnt.tit[0] = 0; pgV.n = pgAnt.n = 0; pgVistaChave = 0;
}
static float pgRampa(float v, float alvo, float dt, float ms) {
  float d = dt * 1000.0f / ms;
  return v < alvo ? fminf(alvo, v + d) : fmaxf(alvo, v - d);
}
static void pgAtualizar(float dt) {
  int pgSujo0 = pgSujo, red = ajustes_animacoes_reduzidas(), dest = triProfundidade() > 0 || (uxEditor == 1 && uxOp >= 0 && triIlha == TRI_LISTA), novoSec;
  pgQuadros++;
  dt = fmaxf(0, dt);
  if (triUtil != TRI_U_PARENTAL) pgParGrupo = -1;
  if (dest != pgDest) {
    pgDest = dest; pgSujo = 1; pgPDe = pgP; pgPT = dest ? 0 : -PG_SAI_MS / (float)NV_MOTION_SETTINGS_DEPTH_MS;   // a volta espera a lista sair
    if (red) { pgP = (float)dest; pgPT = 1; }
    pgTrZona = -1; pgTroca = 1;
  }
  if (pgPT < 1) {
    pgPT = fminf(1, pgPT + dt / TRI_SETTINGS_DEPTH_SEC);
    pgP = pgPT >= 1 ? (float)pgDest : pgPT <= 0 ? pgPDe : pgPDe + ((float)pgDest - pgPDe) * (1 - exp2f(-10.0f * pgPT));
  }
  if (pgDest) { if (red || pgP >= 0.919f) pgListaA = pgRampa(pgListaA, 1, dt, red ? PG_RED_MS : NV_MOTION_SETTINGS_DEPTH_MS / 2.0f); }
  else pgListaA = pgRampa(pgListaA, 0, dt, PG_SAI_MS);
  // Rastro do foco.
  if (pgTrOn && !guiaAberto) {   // no guia quem leva o rastro e o proprio guia
    float e = 1 - expf(-25.0f * dt);
    GfxRect alvo = { 0 };
    int ok = 0;
    if (!pgDest && triIlha == TRI_SECOES) { alvo = pgSecLinha(triSecFoco); ok = 1; }
    else if (!pgDest && triIlha == TRI_ATALHOS && pgAt < pgNAt) { alvo = (GfxRect){ pgDx() + triU(pgAts[pgAt].x), triU(pgAts[pgAt].y), pgAts[pgAt].w, triU(56) }; ok = 1; }
    else if (pgDest && pgV.n) { alvo = pgLinhaR(&pgV, pgV.foco, pgListaIlha(), 0); ok = 1; }
    if (ok) { pgTr.x += (alvo.x - pgTr.x) * e; pgTr.y += (alvo.y - pgTr.y) * e; pgTr.w += (alvo.w - pgTr.w) * e; pgTr.h += (alvo.h - pgTr.h) * e; }
  }
  // A pagina.
  if (pgDest && (!triUtil || pgUtilPagina())) {
    if (pgSujo || pgQuadros % 12 == 0) {
      static PgVista velha;
      unsigned c0 = pgVistaChave, c;
      velha = pgV;
      pgMontar();
      c = pgChaveVista();
      if (c != c0) {
        if (c0 && pgListaA > 0.5f && velha.n) { pgAnt = velha; pgTroca = 0; pgTrZona = -1; }
        pgVistaChave = c;
      }
      pgMontarInsp();
    }
  } else if (!pgDest) pgVistaChave = 0;
  // A raiz.
  if (!pgDest || pgP < 0.6f) {
    novoSec = triSecFoco;
    if (novoSec != pgRaizSec) { pgRaizSec = novoSec; pgRaizT = red ? 1 : 0; pgRaizPrep = 0; pgAt = triIlha == TRI_ATALHOS ? pgAt : 0; pgAtalhosMontar(); }
    else if (pgSujo || pgQuadros % 30 == 0) pgAtalhosMontar();
  }
  pgRaizT = fminf(1, pgRaizT + dt / (NV_MOTION_SETTINGS_SCENE_MS / 1000.0f));
  pgSujo = 0;
  pgTroca = fminf(1, pgTroca + dt * 1000.0f / (red ? PG_RED_MS : (float)NV_MOTION_SETTINGS_SCENE_MS));
  pgInT = fminf(1, pgInT + dt * 1000.0f / (red ? PG_RED_MS : (float)NV_MOTION_SETTINGS_SCENE_MS));
  // O editor no lugar do inspetor.
  { int ed = uxEditor == 1 && uxOp >= 0 && !(ajEmLinha(uxOp) && ajTipo(uxOp) == AJL_TOG);
    if (ed) { pgEdOp = uxOp; pgEdPend = uxPendente; }
    if (pgPnOn != (pgPnTipo() != PN_NADA) || pgSujo0 || pgQuadros % 12 == 0) pgPnMontar();
    if (pgPnOn) ed = 1;
    else if (pgPn.tipo && pgEdT <= 0) pgPn.tipo = PN_NADA;
    pgEdT = red ? pgRampa(pgEdT, (float)ed, dt, PG_RED_MS) : pgRampa(pgEdT, (float)ed, dt, (float)NV_MOTION_SETTINGS_DEPTH_MS);
    if (!ed && pgEdT <= 0) pgEdOp = -1;
    pgLargT = !pgDest ? (float)pgLargAlvo() : pgRampa(pgLargT, (float)pgLargAlvo(), dt, red ? PG_RED_MS : (float)NV_MOTION_SETTINGS_DEPTH_MS); }
  // A previa: a velha sai em 110 ms, a nova e assada fora da tela e entra em 110 ms.
  { PvEst e = pgI.e;
    unsigned ch = pgI.pv;
    int i;
    if (uxEditor == 1 && uxOp >= 0 && uxOp == pgEdOp && nOpcoesLista(uxOp) <= 4 && OPCOES[uxOp].tipo == OP_ESCOLHA) {
      pgPrevia(&e, uxOp, uxPendente, 300.0f);
      if (uxOp == AJ_VIDRO) { e.tipo = PV_A_MATERIAL; e.pg = 0; e.liga = uxPendente == 1; }
      ch = pvChaveDe(&e);
    }
    if (pgPnOn && pgPn.H > 0) {   // a previa das acoes no inspetor
      if (pgPn.cena) { memset(&e, 0, sizeof e); e.tipo = pgPn.cena; e.liga = -1; }
      e.H = pgPn.H; ch = pvChaveDe(&e);
    }
    pgPvQuer = pgLarg() < 1 && pgDest && (!triUtil || pgUtilPagina()) && e.H > 0;
    pgPvE = e; pgPvChave = ch;
    if (pgPvQuer) {
      int igual = pvCena[0].pronta && pvCena[0].chave == ch, mesma = pvCena[0].pronta && pgPvOp == e.op && pgPvPg == e.pg;
      pgPvEspera = igual && pvCena[0].faltas ? pgPvEspera + dt : 0;
      if ((igual && (!pvCena[0].faltas || pgPvEspera > 0.6f || pgPvA > 0.5f)) || (mesma && pgPvA > 0.9f)) pgPvA = red ? 1 : pgRampa(pgPvA, 1, dt, 110.0f);
      else pgPvA = red ? 0 : pgRampa(pgPvA, 0, dt, 110.0f);
    }
    for (i = 0; i < 2; i++) pvCena[i].idade += dt;
    for (i = 0; i < 3; i++) pgRz[i].idade += dt;
    pvRelogio += dt; }
  // A fila de uma tecla durante a entrada (M2).
  { float al = pgDest ? pgListaA : 1.0f - pgSuave(pgP / 0.6f), min = red ? 0.5f : 0.8f;
    float g = 1.0f - exp2f(-10.0f * pgEdT);
    int abrindo = uxEditor == 1 && pgEdOp == uxOp && triClamp((g - 0.6f) / 0.4f, 0, 1) < min && pgEdT < 1;
    pgOcupado = al < min || abrindo; }
}
// As miniaturas nascem fora da tela, antes do primeiro retangulo do quadro.
static void pgPreparar(void) {
  if (pgPvQuer) {
    int igual = pvCena[0].pronta && pvCena[0].chave == pgPvChave, mesma = pvCena[0].pronta && pgPvOp == pgPvE.op && pgPvPg == pgPvE.pg;
    if ((igual && pvCena[0].faltas) || (!igual && (mesma || pgPvA <= 0.001f))) {
      if (pvPreparar(&pvCena[0], &pgPvE, pgPvChave)) { pgPvOp = pgPvE.op; pgPvPg = pgPvE.pg; if (ajustes_animacoes_reduzidas()) pgPvA = 1; }
    }
  }
  if (!pgDest) pgRaizPreparar();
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
