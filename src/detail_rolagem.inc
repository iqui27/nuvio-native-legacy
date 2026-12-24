// TV title document. Coordinates are local to the section in recalcularLayout.
#define ROL_TXT(p) txt_papel(NV_TXT_##p##_SIZE, NV_TXT_##p##_WEIGHT)
#define ROL_X 120.0f
#define ROL_W 1680.0f
#define ROL_PASSO 460.0f
#define ROL_LOGO_W 300.0f

static const char *rolagemRotulo(int r) {
  switch (r) {
    case SEC_EPISODIOS: return i18n("Episódios");
    case SEC_PROGTEMP: return i18n("Progresso");
    case SEC_NOTAS: return i18n("Avaliação do título");
    case SEC_ABAS_INFO: return i18n("Sobre");
    case SEC_ELENCO: return i18n("Elenco");
    case SEC_TRAILERS: return i18n("Trailers");
    case SEC_MUSICAS: return i18n("Músicas");
    case SEC_COMENTARIOS: return i18n("Comentários");
    case SEC_FRASES: return i18n("Frases");
    case SEC_DETALHES: return i18n("Detalhes");
    case SEC_AUD_ARCO: return i18n("Números da temporada");
    default: { const char *s = cabecalhoDe(r); return s ? i18n(s) : ""; }
  }
}

static void rolagemAbrirAba(void) {
  int r = rolagemSecaoDaAba(foco.coluna);
  if (!secaoPresente(r)) {
    rolagemAba = r;
    return;
  }
  rolagemAba = -1;
  foco.colunaLembrada[SEC_ABAS_INFO] = foco.coluna;
  foco.fileira = r;
  foco.coluna = (int)anim_clamp(foco.colunaLembrada[r], 0, secaoColunas(r) - 1);
}

static int rolagemCarregando(int r) {
  switch (r) {
    case SEC_EPISODIOS: return desc_episodios_carregando(idx);
    case SEC_NOTAS: case SEC_ELENCO: case SEC_TRAILERS: case SEC_COMENTARIOS:
      return extras_carregando();
    case SEC_FRASES: return seriefrases_carregando();
    case SEC_MUSICAS: return musEstadoAtual(NULL) == MUS_CARREGANDO;
    default: return 0;
  }
}

static void rolagemCor(GfxRect r, float raio, unsigned cor, float a) {
  gfx_cor(r, fminf(.5f, raio / r.h), GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}

static void rolagemTexto(TxtEstilo estilo, const char *s, unsigned cor,
                         float x, float y, float w, int centro, float a) {
  TxtLinha l = txt_linha_corta_bruta(estilo, s, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(l, x + (centro ? (w - l.w) * .5f : 0), y, a * GFX_TOK_A(cor));
}

static void rolagemBloco(TxtEstilo estilo, const char *s, unsigned cor,
                         GfxRect caixa, float entrelinha, int linhas, float a) {
  txt_bloco_corta_bruto(estilo, s, GFX_TOK_BYTES(cor), caixa.x, caixa.y, caixa.w,
                       entrelinha, a * GFX_TOK_A(cor), linhas);
}

static float rolagemPilula(const char *s, float x, float y, float h, int escolhida,
                           int focada, int secao, int c, float a) {
  TxtEstilo estilo = ROL_TXT(BODY_L_STRONG);
  static const char pilulaVivo;
  float f = secao < 0 ? 0 : foco_vivo(&pilulaVivo, secao*1000+c, focada);
  float e = secao < 0 ? escolhida : foco_vivo(&pilulaVivo, -1-secao*1000-c, escolhida);
  unsigned tinta = tintaviva(NV_C_GLASS_FG, NV_C_GLASS_FG, f);
  TxtLinha l = linhaTinta(estilo, s, tinta, 0);
  float w = l.w + NV_SP_BLOCKS;
  GfxRect r = {x,y,w,h};
  if (secao >= 0 && !rolagemTransitando()) ponteiro_alvo(x,y,w,h,ponteiroDetalhe,NULL,secao,c);
  // Pilula solta da trilha: cresce no lugar e afunda no OK, sem andar de lado.
  GfxTransforma t = gfx_item_ini(r, secao < 0 ? 1 : foco_vivo_escala(&pilulaVivo, secao*1000+c, focada, NV_FOCUS_SCALE));
  if (e < 1) rolagemCor(r, NV_R_PILL, NV_C_GLASS_SEG, a*(1-e));
  if (e > 0) rolagemCor(r, NV_R_PILL, NV_C_GLASS_SEG_ON, a*e);
  if (f > 0) {
    float cr,cg,cb;
    ajustes_acento(&cr,&cg,&cb);
    brilhofoco(r,r.h/2,12,NV_BLUR_SURFACE,a*f);
    gfx_cor(r,.5f,cr,cg,cb,a*f);
  }
  linhaPintar(l, tinta, x + (w-l.w)*.5f, y + (h-l.h)*.5f, a*anim_mistura(.72f,1,fmaxf(f,e)));
  gfx_transforma_por(t);
  return w + NV_SP_ICON_LABEL;
}

static float rolagemDicas(float x, float y, const char *setas, const char *ok, float a) {
  x += dethero_dica(x,y,NULL,DETHERO_SETAS_LADO,setas,a) + NV_SP_BLOCKS;
  x += dethero_dica(x,y,"OK",DETHERO_TECLA_TEXTO,ok,a) + NV_SP_BLOCKS;
  return x + dethero_dica(x,y,i18n("Voltar"),DETHERO_TECLA_TEXTO,i18n("Voltar ao topo"),a);
}

static void rolagemPosicao(int c, int n, float y, float a) {
  int inicio = c > 16 ? c - 16 : 0, fim = n < inicio + 18 ? n : inicio + 18;
  float x = NV_TELA_W*.5f - ((fim-inicio)*17 + 20)*.5f;
  for (int i=inicio; i<fim; i++) {
    static const char posVivo;
    float f = foco_vivo(&posVivo,n*1000+i,i == c), w = 7+19*f;   // a soma das larguras nao muda
    rolagemCor((GfxRect){x,y,w,7},NV_R_PILL,NV_C_GLASS_FG_32,a*(1-f));
    if (f>0) rolagemCor((GfxRect){x,y,w,7},NV_R_PILL,NV_C_GLASS_FG,a*f);
    x += w + NV_SP_FLOW00_CAPTION;
  }
}

// Orbita: na troca de temporada a tira que sai le os episodios dela por aqui
// (os indices guardados no ultimo quadro em que foi a atual); a ficha que sai, por orbitaEpAbs.
#define ORBITA_VAO 9
typedef struct { int abs[ORBITA_VAO], base, n; float centro; } OrbitaTira;
static const OrbitaTira *orbitaTiraDe;
static int orbitaEpAbs = -1;
static const CatEp *rolagemEp(int c) {
  if (orbitaEpAbs >= 0) return cat_episodio(idx, orbitaEpAbs);
  if (orbitaTiraDe) {
    int k = c - orbitaTiraDe->base;
    return k >= 0 && k < ORBITA_VAO && orbitaTiraDe->abs[k] >= 0 ? cat_episodio(idx, orbitaTiraDe->abs[k]) : NULL;
  }
  return cat_episodio(idx, epAbsoluto(c));
}
static int rolagemEpAtual(const CatItem *ci, const CatEp *ep) {
  return ep && ci && ci->progresso > 0 && ep->temporada == ci->temporada && ep->episodio == ci->episodio;
}
static void rolagemIdEp(char *dst, size_t n, const CatEp *ep) {
  snprintf(dst, n, i18n("T%d E%d"), ep->temporada, ep->episodio);
}

static void rolagemDataEp(const CatEp *ep,char *data,size_t n) {
  if (ep->dataIso[0]) desc_data_extenso(ep->dataIso,data,n);
  else snprintf(data,n,"%s",ep->data);
}

// Desenha a linha de metadados do episodio com a nota na preferencia do usuario:
// IMDb (pilula), TMDB ou reserva Trakt de extras — nunca vaza fonte desligada.
static void rolagemDesenhaMetaEp(const CatEp *ep, const char *meta,
                                 float x, float y, float maxW, int centro, float a) {
  int temImdb = ep && ep->notaImdb > 0 && ajustes_nota_episodio(EX_IMDB);
  int temTmdb = !temImdb && ep && ep->nota > 0 && ajustes_nota_episodio(EX_TMDB);
  int fonteRes = -1;
  int notaRes = (!temImdb && !temTmdb) ? notaEpVisivelFonte(ep, &fonteRes) : 0;
  int temTxtNota = temTmdb || notaRes > 0;
  char notaTxt[40] = "", notaSuf[48] = "";
  float notaW = 0.0f;
  TxtEstilo est = ROL_TXT(BODY_L);
  if (temImdb) notaW = badge_imdb_largura(ep->notaImdb);
  else if (temTxtNota) {
    char valor[24]; badge_nota_texto(valor, sizeof valor, temTmdb ? ep->nota : notaRes);
    // O rotulo segue a fonte EFETIVA da reserva: a tabela do extras mistura
    // Trakt com TMDB, e tudo saia como "Trakt" mesmo quando a nota era TMDB.
    snprintf(notaTxt, sizeof notaTxt, "%s %s", (temTmdb || fonteRes == EX_TMDB) ? "TMDB" : "Trakt", valor);
    snprintf(notaSuf, sizeof notaSuf, "· %s", notaTxt);
    notaW = txt_largura(est, notaSuf);
  }
  if ((temImdb || temTxtNota) && meta && meta[0]) {
    float gap = temImdb ? 14.0f : (float)txt_largura(est, " ");
    float metaMax = maxW - notaW - gap;
    if (metaMax < 40.0f) metaMax = 40.0f;
    TxtLinha ml = txt_linha_corta_bruta(est, meta, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, metaMax);
    float total = ml.w + gap + notaW;
    float xs = centro ? x + (maxW - total) * 0.5f : x;
    txt_desenhar_alpha(ml, xs, y, a * GFX_TOK_A(NV_C_GLASS_FG_88));
    if (temImdb) {
      badge_imdb(xs + ml.w + gap, y + (ml.h - BADGE_H) * 0.5f, ep->notaImdb, 0, a);
    } else {
      TxtLinha nl = txt_linha_bruta(est, notaSuf, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
      txt_desenhar_alpha(nl, xs + ml.w + gap, y, a * GFX_TOK_A(NV_C_GLASS_FG_88));
    }
  } else if (temImdb) {
    float xs = centro ? x + (maxW - notaW) * 0.5f : x;
    badge_imdb(xs, y, ep->notaImdb, 0, a);
  } else if (temTxtNota) {
    rolagemTexto(est, notaTxt, NV_C_GLASS_FG_88, x, y, maxW, centro, a);
  } else if (meta && meta[0]) {
    rolagemTexto(est, meta, NV_C_GLASS_FG_88, x, y, maxW, centro, a);
  }
}

// Faixa visivel da trilha de pilulas: da margem do documento ate o bloco de
// dicas a direita (o mesmo corte de 210 que a fileira ja usava).
#define ROL_TEMP_DIR ((float)NV_TELA_W - 210)
#define ROL_TEMP_NMAX 128

// Deslocamento que deixa a pilula [x0,x1] inteira na faixa [ROL_X,ROL_TEMP_DIR].
// Conteudo mais estreito que a faixa nunca desloca: a primeira pilula ja nasce
// na margem.
static float rolagemTempDeslPara(float x0, float x1, float dest) {
  if (x1 - dest > ROL_TEMP_DIR) dest = x1 - ROL_TEMP_DIR;
  if (x0 - dest < ROL_X) dest = x0 - ROL_X;
  return dest < 0 ? 0 : dest;
}

static void rolagemTemporadas(float y, float a) {
  const TgDados *d = tgraf_dados(idx);
  int n = nTemporadasReais();
  if (n > ROL_TEMP_NMAX) n = ROL_TEMP_NMAX;
  static char rot[ROL_TEMP_NMAX][96];
  float larg[ROL_TEMP_NMAX], pos[ROL_TEMP_NMAX];
  TxtEstilo estilo = ROL_TXT(BODY_L_STRONG);
  float x = ROL_X;
  int nTrilha = n;
  if (ehSerie() && nTemporadasReais()) nTrilha = n + 1;  // posicao n: a coluna trailing
  for (int c = 0; c < nTrilha; c++) {
    if (c == n) {
      // Lembrete da proxima temporada ou interruptor de spoilers, na coluna
      // que o input (detail.c) e o rotuloTemporada ja tratavam sem alcancar.
      rotuloTemporada(colTemp(n), rot[c], sizeof rot[c]);
    } else {
      int numero = temporadaEm(c), k = tgraf_coluna(d, numero);
      snprintf(rot[c], sizeof rot[c], i18n("Temporada %d"), numero);
      size_t len = strlen(rot[c]);
      if (k >= 0 && d->sabe) snprintf(rot[c]+len, sizeof rot[c]-len, " · %d/%d", d->t[k].vistos, d->t[k].total);
    }
    TxtLinha l = txt_linha_bruta(estilo, rot[c], GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    larg[c] = l.w + NV_SP_BLOCKS;
    pos[c] = x;
    x += larg[c] + NV_SP_ICON_LABEL;
  }
  // A trilha segue a pilula focada (ou a lembrada) em vez de cortar as
  // temporadas que passam da primeira tela — sem alvo nem desenho elas eram
  // inalcançaveis pelo controle em series longas.
  int alvoCol = nivel && foco.fileira == SEC_TEMPORADAS ? foco.coluna : foco.colunaLembrada[SEC_TEMPORADAS];
  int alvo = posTemp(alvoCol);
  if (alvo < 0) alvo = 0;
  if (alvo >= nTrilha) alvo = nTrilha - 1;
  float dest = rolagemTempDesl;
  if (n > 0) dest = rolagemTempDeslPara(pos[alvo], pos[alvo] + larg[alvo], dest);
  // Movimento reduzido: a trilha salta para o lugar em vez de deslizar, a
  // mesma politica das molas de foco e secao. No resto anda na mola da rolagem,
  // no relogio do quadro: por fracao fixa ela corria o dobro numa TV a 60 fps.
  static float vel;
  static unsigned quadro;
  if (anim_politica_reduzida || anim_dt_quadro <= 0 || anim_quadro_id - quadro > FOCO_VIVO_VAO) { rolagemTempDesl = dest; vel = 0; }
  else if (quadro != anim_quadro_id) rolagemTempDesl = anim_mola2(&vel, rolagemTempDesl, dest, anim_dt_quadro, NV_MOLA2_SCROLL);
  quadro = anim_quadro_id;
  GfxRecorteAnt recorte = gfx_recorte_dentro(ROL_X, y - 4, ROL_TEMP_DIR - ROL_X, 56 + 8);
  for (int c = 0; c < nTrilha; c++) {
    float px = pos[c] - rolagemTempDesl;
    int coluna = colTemp(c);
    if (px + larg[c] < ROL_X - 60 || px > ROL_TEMP_DIR + 60) continue;
    int visivel = px + larg[c] > ROL_X + 20 && px < ROL_TEMP_DIR - 20;
    rolagemPilula(rot[c], px, y, 56, c == temporada,
                  nivel && focus_indice(&foco, SEC_TEMPORADAS, coluna),
                  visivel ? SEC_TEMPORADAS : -1, coluna, a);
  }
  gfx_recorte_voltar(recorte);
}

static float rolagemSubida(void) {
  if (!rolagemTransitando()) return 0;
  return 267 * (rolagemEntrada <= .65f ? rolagemEntrada/.65f : (1-rolagemEntrada)/.35f);
}

static void rolagemVeus(float s, int veusFixos) {
  float sobe = rolagemSubida();
  if (!veusFixos) {
    if (sobe > 0) gfx_transformar(0,0,1,0,-sobe);
    dethero_veus(s);
    if (sobe > 0) gfx_sem_transformar();
  }
  if (rolagemPouso < 1) {
    float op = gfx_opacidade_grupo;
    gfx_opacidade_grupo = op * (1-rolagemPouso);
    static const float paradas[] = {0,.19f,.43f,.83f};
    static const unsigned cores[] = {NV_C_FLOW00_HERO_SCRIM_OPEN,NV_C_FLOW00_HERO_SCRIM_65,NV_C_FLOW00_HERO_SCRIM_95,NV_C_BG_NEUTRAL};
    gfx_degrade((GfxRect){0,360-sobe,NV_TELA_W,NV_TELA_H-360+sobe},0,0,4,paradas,cores);
    gfx_opacidade_grupo = op;
  }
  if (rolagemPouso > 0 && pg > .005f) {
    rolagemCor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_FLOW00_HERO_SCRIM_65,s*pg*rolagemPouso);
  }
}

static void rolagemLogo(float a) {
  const char *url = logoDe(idx);
  GLuint tex = url ? tex_obter_logo_larg(url,ROL_LOGO_W) : 0;
  if (tex) {
    float asp = tex_aspecto(url);
    float w = fminf(ROL_LOGO_W,96*asp);
    if (asp > 0) gfx_logo((GfxRect){ROL_X,48,w,w/asp},tex,a);
  } else {
    int numeros = nivel && foco.fileira==SEC_NOTAS && secaoN(SEC_NUMEROS)>0 && rolagemColunaNumeros(foco.coluna)>=0;
    rolagemTexto(ROL_TXT(DISPLAY),tituloDe(idx),NV_C_GLASS_FG,ROL_X,48,numeros ? ROL_LOGO_W : 720,0,a);
  }
}

// Chip da barra de abas: a pilula do acento acende no lugar e o peso do rotulo
// cruza por cima dele, no mesmo `f`.
static void rolagemAbaChip(int c, GfxRect chip, float f, float a) {
  const char *s=rolagemRotulo(rolagemSecaoDaAba(c));
  unsigned tinta=tintaviva(NV_C_GLASS_FG_62,NV_C_GLASS_FG,f);
  if (f>0) {
    float cr,cg,cb; ajustes_acento(&cr,&cg,&cb);
    brilhofoco(chip,chip.h/2,12,NV_BLUR_SURFACE,a*f);
    gfx_cor(chip,.5f,cr,cg,cb,a*f);
  }
  FOCO_PASSOS(p,f) {
    TxtLinha l=linhaTinta(p ? txt_papel(NV_TXT_LABEL_SIZE,NV_TXT_LABEL_S_WEIGHT) : ROL_TXT(LABEL),s,tinta,chip.w-12);
    linhaPintar(l,tinta,chip.x+(chip.w-l.w)/2,chip.y+(chip.h-l.h)/2,a*focoPassoA(p,f));
  }
}

static void rolagemAbas(float y, float a) {
  const int n=N_ABAS_ROLAGEM-!ehSerie();
  float largura[N_ABAS_ROLAGEM], total=12+(n-1)*NV_SP_ICON_LABEL;
  // B-03/B-04 (nGLkT): a ilha "Mais opções" sobe por cima da página — a barra
  // de abas sai de cena enquanto ela está visível (abertura, aberta e saída),
  // como nas pranchas; o mesmo portão do botão More do hero (maisOculto).
  if (detmais_cobre()) return;
  for (int c=0; c<n; c++) {
    largura[c]=txt_largura(ROL_TXT(LABEL),rolagemRotulo(rolagemSecaoDaAba(c)))+2*NV_SP_BLOCKS;
    total+=largura[c];
  }
  float escala=fminf(1,ROL_W/total);
  rolagemCor((GfxRect){ROL_X,y,total*escala,68},NV_R_PILL,NV_C_GLASS_SEG,a);
  float x=ROL_X+6;
  for (int c=0;c<n;c++) {
    GfxRect chip={x,y+6,largura[c]*escala,56};
    const int focado=nivel && !rolagemTransitando() && focus_indice(&foco,SEC_ABAS_INFO,c);
    if (!rolagemTransitando()) ponteiro_alvo(chip.x,chip.y,chip.w,chip.h,ponteiroDetalhe,NULL,SEC_ABAS_INFO,c);
    // Abas coladas numa barra: acendem no lugar e so afundam no OK.
    GfxTransforma t=gfx_item_ini(chip,foco_vivo_escala(&foco,SEC_ABAS_INFO*1000+c,focado,1));
    rolagemAbaChip(c,chip,foco_vivo(&foco,SEC_ABAS_INFO*1000+c,focado),a);
    gfx_transforma_por(t);
    x+=chip.w+NV_SP_ICON_LABEL;
  }
}

static void rolagemVazio(int r, const CatItem *ci, float y, float a) {
  const char *titulo, *texto, *icone;
  switch (r) {
    case SEC_EPISODIOS:
      titulo = i18n("Nenhum episódio listado para %s");
      texto = i18n("Os episódios aparecem quando o TMDB ou um dos seus add-ons os lista."); icone = "aj_tv"; break;
    case SEC_NOTAS:
      titulo = i18n("Ainda não há notas para %s");
      texto = i18n("As notas aparecem quando IMDb, TMDB ou Trakt as publicam. Você pode avaliar o episódio de hoje pelo topo."); icone = "aj_star"; break;
    case SEC_ELENCO:
      titulo = i18n("Nenhum elenco listado para %s");
      texto = i18n("O elenco aparece quando o TMDB ou um dos seus add-ons o lista."); icone = "aj_users"; break;
    case SEC_TRAILERS:
      titulo = i18n("Ainda não há trailers para %s");
      texto = i18n("Os trailers aparecem quando o TMDB ou o YouTube lista um para este título."); icone = "aj_clapperboard"; break;
    case SEC_COMENTARIOS:
      titulo = i18n("Ainda não há comentários sobre %s");
      texto = i18n("As avaliações do Trakt e de amigos aparecem aqui. Seja o primeiro a avaliar um episódio pelo topo."); icone = "aj_message-square"; break;
    case SEC_FRASES:
      titulo = i18n("Ainda não há frases de %s");
      texto = i18n("As frases aparecem quando a comunidade salva uma fala de um episódio."); icone = "aj_quote"; break;
    default:
      // B-05 (EPUjR): a manchete vazia de Músicas usa a mesma chave do palco
      // (D-05/palcoVazio): "No music listed for MobLand yet".
      titulo = i18n("Ainda não há músicas listadas para %s");
      texto = i18n("As faixas aparecem quando o TMDB ou um dos seus addons as lista."); icone = "aj_music"; break;
  }
  float cx = NV_TELA_W*.5f;
  GfxRect selo = {cx-42,y+600,84,84};
  rolagemCor(selo,NV_R_PILL,NV_C_GLASS_CHIP,a);
  gfx_icone((GfxRect){cx-20,y+622,40,40},icone,GFX_TOK_RGB(NV_C_GLASS_FG_66),a);
  char s[300];
  int carregando=rolagemCarregando(r);
  if (carregando) snprintf(s,sizeof s,"%s",i18n("Carregando…"));
  else snprintf(s,sizeof s,titulo,ci->titulo);
  rolagemTexto(ROL_TXT(TITLE),s,NV_C_GLASS_FG,cx-440,y+696,880,1,a);
  if (!carregando) txt_bloco_centro_bruto(ROL_TXT(BODY),texto,GFX_TOK_BYTES(NV_C_GLASS_FG_66),
                                          cx-400,y+752,800,27,a*GFX_TOK_A(NV_C_GLASS_FG_66),2);
}

static void rolagemSobre(const CatItem *ci, float y, float a) {
  GfxRect caixa = {ROL_X,y+340,1100,330};
  rolagemCor(caixa,NV_R_CONTAINER,NV_C_GLASS_TINTA,a);
  gfx_anel(caixa,NV_R_CONTAINER/caixa.h,1,GFX_TOK_RGB(NV_C_GLASS_FG_32),.4f*a);
  rolagemTexto(ROL_TXT(TITLE),ci->titulo,NV_C_GLASS_FG,caixa.x+40,caixa.y+36,1020,0,a);
  char meta[320], elenco[540] = "", periodo[24], criador[192];
  extras_ficha_creditos(ci->imdb,criador,sizeof criador,periodo,sizeof periodo);
  if (!periodo[0] && strlen(ci->meta)>=4 && strspn(ci->meta,"0123456789")==4) {
    size_t faixa = ci->meta[4]=='-' && strspn(ci->meta+5,"0123456789")==4 ? 9 :
                   !strncmp(ci->meta+4,"–",3) && strspn(ci->meta+7,"0123456789")==4 ? 11 : 4;
    snprintf(periodo,sizeof periodo,"%.*s",(int)faixa,ci->meta);
  }
  epMeta(meta,sizeof meta,ci->genero,ehSerie() ? periodo : ci->meta,NULL);
  if (ehSerie() && ci->nTemporadas>0) {
    char contagem[128], temporadas[72];
    int episodios=cat_n_episodios(idx);
    snprintf(temporadas,sizeof temporadas,ci->nTemporadas==1 ? i18n("Temporada %d") : i18n("%d temporadas"),ci->nTemporadas);
    if (episodios>0 && !ci->epsParciais)
      snprintf(contagem,sizeof contagem,i18n("%d temporadas · %d episódios"),ci->nTemporadas,episodios);
    else snprintf(contagem,sizeof contagem,"%s",temporadas);
    size_t usado=strlen(meta);
    snprintf(meta+usado,sizeof meta-usado,"%s%s",usado ? " · " : "",contagem);
  }
  rolagemTexto(ROL_TXT(BODY),meta,NV_C_GLASS_FG_88,caixa.x+40,caixa.y+82,1020,0,a);
  size_t usado = 0;
  for (int i=0; i<ci->nElenco && usado<sizeof elenco-1; i++) {
    snprintf(elenco+usado,sizeof elenco-usado,"%s%s",i ? ", " : "",ci->elenco[i].nome);
    usado = strlen(elenco);
  }
  static MusAlbum mus;
  const char *rotulos[] = { "Criado por", "Direção", "Elenco principal", "Música de" };
  const char *valores[] = { criador, ci->direcao, elenco, musEstadoAtual(&mus) == MUS_PRONTO ? mus.artista : "" };
  float linha = caixa.y+134;
  for (int i=0; i<4; i++) if (valores[i][0]) {
    rolagemTexto(ROL_TXT(BODY),i18n(rotulos[i]),NV_C_GLASS_FG_66,caixa.x+40,linha,186,0,a);
    rolagemTexto(ROL_TXT(BODY),valores[i],NV_C_GLASS_FG,caixa.x+230,linha,840,0,a);
    linha += 42;
  }
  char abrir[100];
  snprintf(abrir,sizeof abrir,i18n("Abrir %s"),rolagemRotulo(rolagemSecaoDaAba(foco.colunaLembrada[SEC_ABAS_INFO])));
  if (nivel && foco.fileira==SEC_ABAS_INFO)
    snprintf(abrir,sizeof abrir,i18n("Abrir %s"),rolagemRotulo(rolagemSecaoDaAba(foco.coluna)));
  rolagemDicas(ROL_X,y+700,i18n("Trocar de página"),abrir,a);
}

static void rolagemCartao(GfxRect r, const char *url, float f, float a) {
  GLuint tex = url && url[0] ? tex_obter(url) : 0;
  if (tex && f > .01f) {
    GfxRect halo = {r.x-80,r.y-44,r.w+160,r.h+88};
    // Quantiza apenas a textura do brilho, mantendo a escala do cartão contínua.
    int vaga = gfx_brilho_gerar(tex,tex_aspecto(url),roundf(halo.w/32)*32,roundf(halo.h/32)*32,NV_BLUR_SURFACE);
    if (vaga) gfx_brilho_desenhar(vaga,halo,NV_BLUR_SURFACE,.3f*f*a);
  }
  if (f > .01f) m6_sombra(r,NV_R_CARD,f,a);
  if (tex) gfx_arte_cover(r,tex,tex_aspecto(url),NV_R_CARD,0,a);
  else rolagemCor(r,NV_R_CARD,NV_C_GLASS_TINTA,a);
  if (f > .01f) gfx_anel(r,NV_R_CARD/r.h,1,GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS),f*a*GFX_TOK_A(NV_C_GLASS_ROW_FOCUS));
}

static GfxRect rolagemRect(int r, float docY, float distancia, float f) {
  float d = fabsf(distancia), w=419, h=236, y=380, passo=463;
  switch (r) {
    case SEC_EPISODIOS: y+= d < 1 ? d*47 : 47+(d-1)*70; break;
    case SEC_TRAILERS: case SEC_NOTAS:
      passo=572; w=419+221*fmaxf(0,1-d); h=w*9/16;
      if (d<1) h-=18*(1-d);
      y=330+(d<1 ? 50*d : 50+70*(d-1)); break;
    case SEC_ELENCO:
      passo=336; w=330-90*fminf(d,1)-60*fminf(fmaxf(0,d-1),1); h=w*4/3;
      y=266+64*d; break;
    case SEC_MUSICAS:
      passo=340; w=360-100*fminf(d,1)-60*fminf(fmaxf(0,d-1),1); h=w;
      y=250+60*d; break;
    case SEC_COMENTARIOS:
      passo=630; w=680-260*fminf(d,1); h=340-80*fminf(d,1);
      y=320+60*d; break;
    case SEC_FRASES:
      passo=624; w=800-420*fminf(d,1); h=320;
      y=280+175*fminf(d,1); break;
  }
  return detalheEscala((GfxRect){NV_TELA_W*.5f+distancia*passo-w*.5f,docY+y,w,h},f,NV_FOCUS_SCALE-1);
}

static int rolagemMostraRotulo(GfxRect r) {
  return r.x >= NV_SP_TV_SAFE && r.x+r.w <= NV_TELA_W-NV_SP_TV_SAFE && r.y+r.h <= NV_TELA_H-NV_SP_TV_SAFE;
}

static const char *rolagemEpNome(const CatEp *ep) {
  return ep && ep->nome[0] && !epOculto(ep) ? ep->nome : i18n("Episódio");
}

static void rolagemAlbum(int secao,int coluna) {
  (void)secao; (void)coluna;
  musAbrir();
}

static void rolagemControleMusica(int faixa,int d) {
  const CatItem *ci=cat_item(idx);
  static MusAlbum album;
  if (!ci || musEstadoAtual(&album)!=MUS_PRONTO) return;
  int c=faixa+d;
  if (d==2) {
    MusPrevia ordem={0};
    Uint32 agora=SDL_GetTicks();
    c=mus_previa_iniciar(&ordem,&album,-1,1,agora,agora,0);
    if (ordem.n<2) return;
    if (c==faixa) c=ordem.ordem[1];
  }
  if (c<0 || c>=album.n) return;
  ponteiroDetalhe(SEC_MUSICAS,c);
  if (album.faixa[c].previa[0]) (void)musicaui_previa_faixa(&album,ci->imdb,musTemp(),c);
  else if (c!=faixa) musicaui_previa_sair();
}

static void rolagemTempo(char *s, size_t n, int segundos) {
  snprintf(s,n,"%d:%02d",segundos/60,segundos%60);
}

static void rolagemDisco(float x,float y,float a) {
  GfxRect disco={x,y,24,24};
  gfx_anel(disco,.5f,2,GFX_TOK_RGB(NV_C_GLASS_FG),a);
  rolagemCor((GfxRect){x+9,y+9,6,6},NV_R_PILL,NV_C_GLASS_FG,a);
}

static const char *rolagemReacaoRotulo(int acao) {
  switch (acao) {
    case DETHERO_NOTA_AMEI: return i18n("Amei o episódio");
    case DETHERO_NOTA_CURTI: return i18n("Curti o episódio");
    case DETHERO_NOTA_NAO: return i18n("Não é para mim");
    default: return i18n("Lembrete");
  }
}

static void rolagemChaveReacao(char chave[96],const CatItem *ci,const CatEp *ep) {
  chave[0]=0;
  if (!ci || !ci->imdb[0] || !ep) return;
  char id[64];
  idbase_copiar(ci->imdb,id,sizeof id);
  snprintf(chave,96,"%s:%d:%d",id,ep->temporada,ep->episodio);
}

static char rolagemReacaoEpisodio[96];

static int rolagemArmarReacao(int c,int acao) {
  const CatItem *ci=cat_item(idx);
  if (!ci || !idbase_mesmo(ci->imdb,idxImdb)) return 0;
  rolagemChaveReacao(rolagemReacaoEpisodio,ci,rolagemEp(c));
  if (!rolagemReacaoEpisodio[0]) return 0;
  rolagemReacao=acao>=0 ? acao : dethero_nota_item(reacao_nota(rolagemReacaoEpisodio));
  return 1;
}

static int rolagemReacaoValida(int c) {
  if (!aberto || saindo || !nivel || foco.fileira!=SEC_NOTAS || foco.coluna!=c) return 0;
  char chave[96];
  rolagemChaveReacao(chave,cat_item(idx),rolagemEp(c));
  return chave[0] && !strcmp(chave,rolagemReacaoEpisodio);
}

static void rolagemReacaoFocar(int c,int acao) {
  if (rolagemTransitando()) return;
  ponteiroDetalhe(SEC_NOTAS,c);
  if (nivel && foco.fileira==SEC_NOTAS && foco.coluna==c) rolagemArmarReacao(c,acao);
}

static void rolagemReacaoAtivar(int c,int acao) {
  if (rolagemTransitando() || acao!=rolagemReacao || !rolagemReacaoValida(c)) return;
  if (acao==DETHERO_NOTA_SINO) {
    char id[64];
    idbase_copiar(rolagemReacaoEpisodio,id,sizeof id);
    agenda_alternar_lembrete(id);
  } else if (acao>=0 && acao<DETHERO_NOTA_SINO)
    reacao_nota_definir(rolagemReacaoEpisodio,dethero_nota_valor(acao));
}

static void rolagemReacoes(const CatItem *ci,const CatEp *ep,int c,int acaoFocada,float y,float a) {
  static const char *const icones[]={"aj_heart","aj_thumbs-up","aj_thumbs-down","aj_bell"};
  float w[DETHERO_NOTA_N], total=0;
  char chave[96];
  rolagemChaveReacao(chave,ci,ep);
  const int nota=reacao_nota(chave);
  const int voto=nota>0 ? dethero_nota_item(nota) : -1;
  const float gap=NV_SP_BLOCKS*.5f;
  for (int i=0;i<DETHERO_NOTA_N;i++) {
    const char *s=i==DETHERO_NOTA_SINO ? "" : rolagemReacaoRotulo(i);
    w[i]=i==DETHERO_NOTA_SINO ? 62 : dethero_pilula((GfxRect){0},icones[i],s,0,0);
    total+=w[i]+gap;
  }
  float x=(NV_TELA_W-total+gap)*.5f;
  // Linha curta de botoes soltos (movfoco.h). Como nas reacoes do outro estilo, o
  // acento e do foco; a nota dada fica no fio de 2 px, e um nao se le como o outro.
  static const char reaVivo;
  static unsigned quadro;
  if (quadro!=anim_quadro_id || anim_dt_quadro<=0) movfoco_passo(&orbReaMov,acaoFocada,focoApertado(&reaVivo,acaoFocada),anim_dt_quadro);
  quadro=anim_quadro_id;
  for (int i=0;i<DETHERO_NOTA_N;i++) {
    const char *s=i==DETHERO_NOTA_SINO ? "" : rolagemReacaoRotulo(i);
    int marcado=i==voto || (i==DETHERO_NOTA_SINO && agenda_lembrete(ci->imdb));
    const float f=foco_vivo(&reaVivo,i,i==acaoFocada), mk=foco_vivo(&reaVivo,100+i,marcado);
    GfxRect alvo={x,y,w[i],62};
    if (!rolagemTransitando()) ponteiro_alvo(x,y,w[i],alvo.h,rolagemReacaoFocar,rolagemReacaoAtivar,c,i);
    GfxTransforma t=movfoco_ini(alvo,movfoco_pose(&orbReaMov,i,i==DETHERO_NOTA_SINO ? MOVF_CIRCULO : MOVF_BOTAO));
    if (i==DETHERO_NOTA_SINO) {
      float cr,cg,cb; ajustes_acento(&cr,&cg,&cb);
      unsigned tinta=tintaviva(NV_C_GLASS_FG_66,NV_C_GLASS_FG,f);
      rolagemCor(alvo,NV_R_PILL,NV_C_GLASS_CHIP,a*(1-f));
      if (f>0) gfx_cor(alvo,.5f,cr,cg,cb,a*f);
      movfoco_icone((GfxRect){x+19,y+19,24,24},icones[i],GFX_TOK_RGB(tinta),
                    a*anim_mistura(GFX_TOK_A(tinta),1,mk),orbReaMov.k[i],movfoco_giro(icones[i]));
    } else dethero_pilula(alvo,icones[i],s,f,a);
    if (mk>0) gfx_anel(alvo,.5f,2,GFX_TOK_RGB(NV_C_GLASS_FG_88),a*mk);
    if (f>0 && ajustes_vidro_contorno()) gfx_anel_fora(alvo,.5f,3,3,GFX_TOK_RGB(NV_C_GLASS_FG),a*f);
    movfoco_fim(t);
    x+=w[i]+gap;
  }
}

static int rolagemMediaNotas(int n, int *pico) {
  int soma=0, total=0, maior=0;
  *pico=-1;
  for (int i=0;i<n;i++) {
    int nota=rolagemNota(i);
    if (nota<=0) continue;
    soma+=nota;
    total++;
    if (nota>maior) { maior=nota; *pico=i; }
  }
  return total ? (soma+total/2)/total : 0;
}

static void rolagemResumoNotas(float y, float a, int n) {
  int pico, media=rolagemMediaNotas(n,&pico);
  const CatEp *melhor=pico>=0 ? rolagemEp(pico) : NULL;
  if (!melhor) return;
  char s[192], nota[32], notaPico[32];
  badge_nota_texto(nota,sizeof nota,media);
  badge_nota_texto(notaPico,sizeof notaPico,rolagemNota(pico));
  snprintf(s,sizeof s,i18n("Média da temporada %s · E%d tem a maior nota (%s)"),nota,melhor->episodio,notaPico);
  rolagemTexto(ROL_TXT(BODY),s,NV_C_GLASS_FG_66,ROL_X,y,ROL_W,1,a);
}

static void rolagemNotaPrincipal(GfxRect box, const CatItem *ci, const CatEp *ep, int nota, float a) {
  char s[128], chave[96], valor[24];
  rolagemChaveReacao(chave,ci,ep);
  int pessoal=reacao_nota(chave);
  if (ci->imdb[0]) {
    epMeta(s,sizeof s,i18n("Você"),pessoal ? rolagemReacaoRotulo(dethero_nota_item(pessoal)) : i18n("Sem nota pessoal"),NULL);
    float w=fminf(box.w*.72f,txt_largura(ROL_TXT(CAPTION_STRONG),s)+58);
    float x=box.x+box.w-w-22, y=box.y+20;
    rolagemCor((GfxRect){x,y,w,34},NV_R_BADGE,NV_C_FLOW00_MEDIA_LABEL_SCRIM,a);
    gfx_icone((GfxRect){x+10,y+8,18,18},"aj_star",GFX_TOK_RGB(NV_C_GLASS_FG),a);
    rolagemTexto(ROL_TXT(CAPTION_STRONG),s,NV_C_GLASS_FG,x+35,y+7,w-44,0,a);
  }
  if (nota<=0) return;
  badge_nota_texto(valor,sizeof valor,nota);
  float x=box.x+31, y=box.y+box.h-126;
  rolagemCor((GfxRect){box.x,box.y+box.h-136,box.w,136},NV_R_CARD,NV_C_FLOW00_MEDIA_LABEL_SCRIM,a);
  rolagemTexto(ROL_TXT(HERO),valor,NV_C_GLASS_FG,x,y,155,0,a);
  float w=txt_largura(ROL_TXT(HERO),valor);
  rolagemTexto(ROL_TXT(LABEL_S),"/ 10",NV_C_GLASS_FG_66,x+w+12,y+32,70,0,a);
  if (ep->notaImdb>0 && ajustes_nota_episodio(EX_IMDB)) badge_imdb(x,box.y+box.h-56,ep->notaImdb,0,a);
}

static int rolagemRetratoDaFrase(const CatItem *ci,int i,GfxRect r,float a) {
  const char *quem=seriefrases_quem(i);
  for (int ator=0;quem[0] && ator<ci->nElenco;ator++) if (!strcmp(quem,ci->elenco[ator].papel)) {
    const char *foto=ci->elenco[ator].foto;
    GLuint retrato=foto[0] ? tex_obter(foto) : 0;
    if (retrato) gfx_arte_cover(r,retrato,tex_aspecto(foto),r.h*.5f,0,a);
    return retrato!=0;
  }
  return 0;
}

static MusAlbum orbitaMus;
static void orbitaTira(int r, const CatItem *ci, float y, int n, int c, float centro, float a) {
  const int focoReacao = r==SEC_NOTAS && rolagemReacao>=0 && rolagemReacaoValida(c), sai = orbitaTiraDe != NULL;
  char meta[256], titulo[300];
  for (int lado=2; lado>=0; lado--) for (int i=(int)centro-3; i<=(int)centro+3; i++) {
    // A ordem, a opacidade e o tamanho saem da distancia ao centro: o cartao que
    // perde o foco recua junto com a tira, e nada troca no quadro da tecla.
    const float dist = fabsf(i-centro);
    if (i<0 || i>=n || lado != (i == (int)floorf(centro+.5f) ? 0 : dist > 1.5f ? 2 : 1)) continue;
    float f = i<N_ITENS && !sai ? animFoco[r][i] : 0;   // a luz; o tamanho e animTam
    const float aCartao = a*(dist < 1 ? 1-.24f*dist : .76f-.29f*fminf(dist-1,1));
    float alpha = aCartao;
    GfxRect box = rolagemRect(r,y,i-centro,i<N_ITENS && !sai ? animTam[r][i] : 0);
    if (box.x+box.w<0 || box.x>NV_TELA_W || box.y+box.h<0 || box.y>NV_TELA_H) continue;
    const CatEp *ep = r == SEC_EPISODIOS || r == SEC_NOTAS ? rolagemEp(i) : NULL;
    const char *url = "", *nome = "", *sub = "";
    if (ep) { url = epOculto(ep) ? "" : ep->thumb; nome = rolagemEpNome(ep); }
    if (r == SEC_ELENCO && i < ci->nElenco) {
      url = ci->elenco[i].foto; nome = ci->elenco[i].nome; sub = ci->elenco[i].papel;
    } else if (r == SEC_TRAILERS) {
      url = extras_trailer_miniatura(i); nome = extras_trailer_nome(i);
    } else if (r == SEC_MUSICAS && i < orbitaMus.n) {
      url = orbitaMus.faixa[i].arte[0] ? orbitaMus.faixa[i].arte : orbitaMus.capa;
      nome = orbitaMus.faixa[i].titulo; sub = orbitaMus.faixa[i].artista;
    }
    static const char rotuloVivo;
    if (!sai && !rolagemTransitando() && box.x >= 0 && box.x+box.w <= NV_TELA_W)
      ponteiro_alvo(box.x,box.y,box.w,box.h,ponteiroDetalhe,NULL,r,i);
    // OK apertado: o cartao inteiro afunda, com o rotulo.
    const GfxTransforma antes = gfx_item_ini(box,sai || focoReacao ? 1 : detAfunda(r,i));
    // Com o foco na fileira de reacoes a luz do cartao apaga; o tamanho fica.
    if (r != SEC_FRASES) rolagemCartao(box,url,sai ? 0 : f*(1-foco_vivo(&rotuloVivo,900000+r,focoReacao)),alpha);
    if (!sai && i == c && r == SEC_EPISODIOS) {
      menuOrigem=box; menuOrigemCol=i; menuOrigemA=a; menuOrigemF=f;
    }
    if (i == c && r == SEC_MUSICAS) musicaOrigem = box;
    if (!rolagemMostraRotulo(box) || (!rolagemTransitando() && fabsf(i-centro)>1.7f && r!=SEC_ELENCO && r!=SEC_MUSICAS)) {
      gfx_transforma_por(antes);
      continue;
    }
    // O rotulo do cartao do centro e o dos vizinhos sao dois desenhos: cruzam.
    const float fRotulo = sai ? (float)(i == c) : foco_vivo(&rotuloVivo,r*1000+i,i == c);
    FOCO_PASSOS(cen,fRotulo) {
    alpha = aCartao*focoPassoA(cen,fRotulo);
    if (r == SEC_COMENTARIOS) {
      if (i >= nCartoesCom()) {
        rolagemTexto(ROL_TXT(TITLE),i18n("Ver todos"),NV_C_GLASS_FG,box.x,box.y+85,box.w,1,alpha);
        continue;
      }
      const char *usuario=extras_comentario_usuario(i);
      char inicial[12]; elencoMonograma(usuario,inicial,sizeof inicial);
      GfxRect avatar={box.x+38,box.y+31,44,44};
      rolagemCor(avatar,NV_R_PILL,NV_C_GLASS_SEG_ON,alpha);
      rolagemTexto(ROL_TXT(CAPTION_STRONG),inicial,NV_C_GLASS_FG,avatar.x,avatar.y+11,avatar.w,1,alpha);
      rolagemTexto(ROL_TXT(LABEL),usuario,NV_C_GLASS_FG,box.x+94,box.y+32,box.w-195,0,alpha);
      char data[64]; desc_data_extenso(extras_comentario_data(0,i),data,sizeof data);
      rolagemTexto(ROL_TXT(CAPTION),data,NV_C_GLASS_FG_66,box.x+94,box.y+58,box.w-195,0,alpha);
      const int protegido=extras_comentario_spoiler(0,i);
      int nota = extras_comentario_nota(i);
      if (nota>0 && !protegido) {
        snprintf(meta,sizeof meta,"%d/10",nota);
        gfx_icone((GfxRect){box.x+box.w-115,box.y+34,22,22},"aj_star",GFX_TOK_RGB(NV_C_ACCENT),alpha);
        rolagemTexto(ROL_TXT(CAPTION_STRONG),meta,NV_C_GLASS_FG_88,box.x+box.w-91,box.y+35,67,1,alpha);
      }
      if (protegido) {
        GfxRect protegido={box.x+38,box.y+101,box.w-76,102};
        rolagemCor(protegido,NV_R_CARD,NV_C_GLASS_CHIP,alpha);
        gfx_icone((GfxRect){protegido.x+14,protegido.y+15,22,22},"aj_lock",GFX_TOK_RGB(NV_C_GLASS_FG_88),alpha);
        rolagemTexto(ROL_TXT(CAPTION_STRONG),i18n("Contém spoiler"),NV_C_GLASS_FG,protegido.x+46,protegido.y+16,protegido.w-58,0,alpha);
        rolagemTexto(ROL_TXT(CAPTION),i18n("O texto contém detalhes da história."),NV_C_GLASS_FG_66,protegido.x+14,protegido.y+54,protegido.w-28,0,alpha);
      } else {
        rolagemBloco(cen ? ROL_TXT(TITLE) : ROL_TXT(BODY_L),extras_comentario_texto(i),NV_C_GLASS_FG,
                     (GfxRect){box.x+44,box.y+108,box.w-88,0},36,cen ? 4 : 3,alpha);
        snprintf(meta,sizeof meta,i18n("%d curtidas"),extras_comentario_curtidas(i));
        gfx_icone((GfxRect){box.x+42,box.y+box.h-47,18,18},"aj_thumbs-up",GFX_TOK_RGB(NV_C_GLASS_FG_62),alpha);
        rolagemTexto(ROL_TXT(CAPTION),meta,NV_C_GLASS_FG_62,box.x+68,box.y+box.h-47,box.w-110,0,alpha);
      }
    } else if (r == SEC_FRASES) {
      snprintf(titulo,sizeof titulo,"“%s”",seriefrases_texto(i));
      float ladoFoto=cen ? 96 : 48;
      float x=cen ? box.x+(box.w-ladoFoto)*.5f : box.x+20;
      int retrato=rolagemRetratoDaFrase(ci,i,(GfxRect){x,box.y,ladoFoto,ladoFoto},alpha);
      quoteCredit(i,meta,sizeof meta);
      if (cen) {
        txt_bloco_centro_bruto(ROL_TXT(DISPLAY),titulo,GFX_TOK_BYTES(NV_C_GLASS_FG),
                              box.x+20,box.y+130,box.w-40,50,alpha,3);
        rolagemTexto(ROL_TXT(BODY),meta,NV_C_GLASS_FG_66,box.x,box.y+282,box.w,1,alpha);
      } else {
        float in=20+(retrato ? 60 : 0);
        rolagemTexto(ROL_TXT(CAPTION_STRONG),meta,NV_C_GLASS_FG_66,box.x+in,box.y+8,box.w-in-10,0,alpha);
        rolagemBloco(ROL_TXT(BODY_L),titulo,NV_C_GLASS_FG,
                     (GfxRect){box.x+20,box.y+56,box.w-40,0},29,3,alpha);
      }
    } else if (r == SEC_ELENCO || r == SEC_MUSICAS) {
      if (cen) {
        if ((r == SEC_MUSICAS && musicaui_previa_em_curso(ci->imdb,musTemp(),i))) {
          const float margem = NV_SP_FLOW00_COMPACT, pad = NV_SP_BUTTONS;
          const float ico = NV_SP_ITEMS, gap = NV_SP_IN_BADGE;
          TxtLinha selo = txt_linha_corta_bruta(ROL_TXT(CAPTION_STRONG), i18n("Tocando"),
                                               GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                               box.w - 2 * (margem + pad) - ico - gap);
          float x = box.x + margem, ySelo = box.y + margem;
          GfxRect fundo = {x, ySelo, 2 * pad + ico + gap + selo.w, NV_SP_FLOW00_INSET};
          float cr, cg, cb;
          ajustes_acento(&cr, &cg, &cb);
          rolagemCor(fundo, NV_R_BADGE, NV_C_FLOW00_MEDIA_LABEL_SCRIM, alpha);
          gfx_icone((GfxRect){x + pad, ySelo + (fundo.h - ico) * .5f, ico, ico}, "aj_audio-lines", cr, cg, cb, alpha);
          txt_desenhar_alpha(selo, x + pad + ico + gap, ySelo + (fundo.h - selo.h) * .5f, alpha);
        }
        continue;
      }
      if (r==SEC_MUSICAS) {
        char tempo[20]="";
        if (orbitaMus.faixa[i].dur>0) rolagemTempo(tempo,sizeof tempo,orbitaMus.faixa[i].dur);
        snprintf(titulo,sizeof titulo,"%d · %s",orbitaMus.faixa[i].n>0 ? orbitaMus.faixa[i].n : i+1,nome);
        epMeta(meta,sizeof meta,sub,tempo,NULL);
        nome=titulo; sub=meta;
      }
      rolagemTexto(ROL_TXT(CAPTION_STRONG),nome,NV_C_GLASS_FG,box.x,box.y+box.h+8,box.w,1,alpha);
      rolagemTexto(ROL_TXT(CAPTION),sub,NV_C_GLASS_FG_66,box.x,box.y+box.h+32,box.w,1,alpha);
    } else {
      if (r==SEC_NOTAS && cen && ep) {
        rolagemNotaPrincipal(box,ci,ep,rolagemNota(i),alpha);
        continue;
      }
      if (r==SEC_TRAILERS && cen) {
        float cx=box.x+box.w*.5f, cy=box.y+box.h*.5f;
        rolagemCor((GfxRect){cx-27,cy-27,54,54},NV_R_PILL,NV_C_GLASS_ISLAND,alpha);
        gfx_rect((GfxRect){cx-14,cy-14,28,28},0,GFX_PLAY,0,0,0,0,GFX_TOK_RGB(NV_C_GLASS_FG),alpha);
        continue;
      }
      GfxRect rodape = {box.x,box.y+box.h-58,box.w,58};
      int semArte = ep && !epOculto(ep) && !ep->thumb[0];
      // E-07 (EPUjR): sem arte o cartao nao leva o rodape escuro nem o brilho —
      // o vidro liso ja separa o cartao do fundo.
      if (!semArte) rolagemCor(rodape,NV_R_CARD,NV_C_FLOW00_MEDIA_LABEL_SCRIM,alpha);
      if (ep) snprintf(titulo,sizeof titulo,i18n("E%d · %s"),ep->episodio,nome);
      else snprintf(titulo,sizeof titulo,"%s",nome);
      rolagemTexto(ROL_TXT(BODY_L_STRONG),titulo,NV_C_GLASS_FG,rodape.x+16,rodape.y+18,rodape.w-32,0,alpha);
      if (ep) {
        int nota = r == SEC_NOTAS ? rolagemNota(i) : 0;
        int atual = rolagemEpAtual(ci,ep);
        int visto = vistoep_estado(ci->imdb,ep->temporada,ep->episodio) == 1;
        meta[0] = 0;
        if (nota) snprintf(meta,sizeof meta,"★ %.1f",nota/10.f);
        else if (atual && ci->restanteMin>0) snprintf(meta,sizeof meta,i18n("Faltam %d min"),ci->restanteMin);
        else if (visto) snprintf(meta,sizeof meta,"%s",i18n("Assistido"));
        else snprintf(meta,sizeof meta,"%s",ep->duracao);
        if (meta[0]) {
          // E-07: "No artwork · 48m" — o prefixo avisa por que o cartao esta vazio.
          if (semArte && !visto && !atual && !nota) {
            char rotuloSemArte[96];
            snprintf(rotuloSemArte,sizeof rotuloSemArte,"%s · %s",i18n("Sem arte"),meta);
            snprintf(meta,sizeof meta,"%s",rotuloSemArte);
          }
          TxtLinha l = txt_linha_bruta(ROL_TXT(CAPTION_STRONG),meta,GFX_TOK_BYTES(NV_C_GLASS_FG),255);
          float x=box.x+box.w-l.w-25;
          rolagemCor((GfxRect){x-8,box.y+12,l.w+16,31},NV_R_BADGE,NV_C_FLOW00_MEDIA_LABEL_SCRIM,alpha);
          txt_desenhar_alpha(l,x,box.y+17,alpha);
        }
        if (r == SEC_EPISODIOS && (visto || atual)) {
          GfxRect barra = {box.x+14,box.y+box.h-9,box.w-28,3};
          rolagemCor(barra,NV_R_PILL,NV_C_GLASS_FG_32,a);
          barra.w *= visto ? 1 : anim_clamp(ci->progresso/100.f,0,1);
          rolagemCor(barra,NV_R_PILL,NV_C_GLASS_FG,a);
        }
      }
    }
    }
    gfx_transforma_por(antes);
  }
}
// O texto embaixo da tira. `fixo`: a forca do que nao muda de um item ao outro; `sobe`:
// px que o texto do item novo ainda tem de subir (o que e fixo nao anda).
static void orbitaFicha(int r, const CatItem *ci, float y, int n, int c, float a, float fixo, float sobe) {
  const float yf = y;
  y += sobe;
  int tocando = r == SEC_MUSICAS && musicaui_previa_em_curso(ci->imdb,musTemp(),c);
  int focoReacao = r==SEC_NOTAS && rolagemReacao>=0 && rolagemReacaoValida(c);
  char meta[256], id[96];
  float cx = NV_TELA_W*.5f-480, ficha = y+730;
  const char *nome = "", *sub = "", *corpo = "";
  meta[0]=0;
  if (r == SEC_EPISODIOS || r == SEC_NOTAS) {
    const CatEp *ep = rolagemEp(c);
    if (!ep) return;
    rolagemIdEp(id,sizeof id,ep);
    if (r == SEC_EPISODIOS) {
      ficha = y+680; nome = rolagemEpNome(ep); corpo = epOculto(ep) ? "" : ep->sinopse;
      // E-01..E-07: o kicker e "S2 · E2 · UP NEXT" / "S1 · E1 · WATCHED" /
      // "S2 · E7 · SEASON FINALE", em caixa alta e cor de acento.
      { int vistoEp = ci && vistoep_estado(ci->imdb,ep->temporada,ep->episodio)==1;
        int ultimoEp = 0;
        { const CatEp *ultimo = rolagemEp(n-1);
          int finalTemporada = temporadaEm(nTemporadasReais()-1);
          ultimoEp = ultimo == ep && ep->temporada == finalTemporada; }
        const char *status = vistoEp ? "Assistido" : rolagemEpAtual(ci,ep) ? "A seguir" :
                             ultimoEp ? "Final da temporada" : "";
        char composta[96];
        if (status[0]) snprintf(composta,sizeof composta,i18n("T%d · E%d · %s"),ep->temporada,ep->episodio,i18n(status));
        else snprintf(composta,sizeof composta,"%s",id);
        idioma_maiusc_em(ajustes_idioma(),id,sizeof id,composta);
      }
      char resto[48]="", data[64];
      if (rolagemEpAtual(ci,ep) && ci->restanteMin>0) snprintf(resto,sizeof resto,i18n("Faltam %d min"),ci->restanteMin);
      rolagemDataEp(ep,data,sizeof data);
      epMeta(meta,sizeof meta,ep->duracao,data,resto);
      // O IMDb sai da linha de texto: vira a pilula amarela da marca
      // (badge_imdb) centralizada junto do resto da meta, como nas pranchas.
      sub=meta;
    } else {
      char atual[114], caps[220], parte[56]="";
      if (rolagemEpAtual(ci,ep) && ci->restanteMin>0) snprintf(parte,sizeof parte,i18n("Faltam %d min"),ci->restanteMin);
      epMeta(atual,sizeof atual,id,rolagemEpAtual(ci,ep) ? i18n("Você está aqui") : NULL,parte);
      idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,atual);
      { static CbTxt vivo; cbTextoVivo(&vivo,ROL_TXT(LABEL_S),caps,NV_C_ACCENT,cx+480,y+720,960,2,a); }
      rolagemTexto(ROL_TXT(DISPLAY),i18n("Como foi o episódio de hoje?"),NV_C_GLASS_FG,cx,y+752,960,1,a);
      rolagemReacoes(ci,ep,c,focoReacao ? rolagemReacao : -1,y+810,a);
      rolagemResumoNotas(y+881,a,n);
      if (y+998<NV_TELA_H-NV_SP_TV_SAFE) rolagemPosicao(c,n,y+990,a);
      return;
    }
    rolagemTexto(ROL_TXT(LABEL_S),id,NV_C_ACCENT,cx,ficha,960,1,a);
    ficha += 34;
  } else if (r == SEC_ELENCO && c < ci->nElenco) {
    ficha=y+770;
    nome = ci->elenco[c].nome;
    if (ci->elenco[c].papel[0]) snprintf(meta,sizeof meta,i18n("No papel de %s"),ci->elenco[c].papel);
    sub=meta;
    rolagemTexto(ROL_TXT(CAPTION_STRONG),i18n("CRÉDITO DE ELENCO"),NV_C_ACCENT,cx,y+734,960,1,a);
    pessoa_bio_resumo(ci->elenco[c].tmdb,&bioElenco);
    if (bioElenco.texto[0]) txt_bloco_centro_bruto(ROL_TXT(BODY),bioElenco.texto,GFX_TOK_BYTES(NV_C_GLASS_FG_66),
                                            cx+110,y+860,740,25,a*GFX_TOK_A(NV_C_GLASS_FG_66),2);
    float dica=dethero_dica(0,0,"OK",DETHERO_TECLA_TEXTO,i18n("Filmografia completa"),0);
    dethero_dica((NV_TELA_W-dica)*.5f,yf+923,"OK",DETHERO_TECLA_TEXTO,i18n("Filmografia completa"),fixo);
  } else if (r == SEC_TRAILERS) {
    int oficial, temporadaVideo;
    int tipo=extras_trailer_metadados(c,&oficial,&temporadaVideo);
    const char *classe=tipo==EX_VIDEO_TEASER ? i18n("Teaser") :
                       oficial ? i18n("Trailer oficial") : i18n("Trailer");
    char caps[96], temp[72]="";
    idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,classe);
    rolagemTexto(ROL_TXT(LABEL_S),caps,NV_C_ACCENT,cx,y+728,960,1,a);
    if (temporadaVideo>0) snprintf(temp,sizeof temp,i18n("Temporada %d"),temporadaVideo);
    const char *rede="";
    for (int i=0;i<extras_n_estudios();i++) if (extras_estudio_rede(i)) { rede=extras_estudio_nome(i); break; }
    epMeta(meta,sizeof meta,temp,rede,NULL);
    ficha=y+764;
    nome=extras_trailer_nome(c); sub=meta;
    float dica=dethero_dica(0,0,"OK",DETHERO_TECLA_TEXTO,i18n("Abrir com som"),0);
    dethero_dica((NV_TELA_W-dica)*.5f,yf+884,"OK",DETHERO_TECLA_TEXTO,i18n("Abrir com som"),fixo);
  } else if (r == SEC_MUSICAS && c < orbitaMus.n) {
    ficha = y+650;
    char faixa[120], caps[160], duracao[32]="";
    snprintf(faixa,sizeof faixa,i18n("%s · faixa %d de %d"),i18n(tocando ? "Tocando" : "Músicas"),c+1,n);
    idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,faixa);
    rolagemTexto(ROL_TXT(LABEL_S),caps,NV_C_ACCENT,cx,ficha,960,1,a);
    ficha += 36;
    nome=orbitaMus.faixa[c].titulo;
    if (orbitaMus.faixa[c].dur>0) rolagemTempo(duracao,sizeof duracao,orbitaMus.faixa[c].dur);
    epMeta(meta,sizeof meta,orbitaMus.faixa[c].artista,duracao,NULL);
    sub=meta;
    if (tocando) {
      double real=video_duracao();
      double janela=real>0 ? fmin(30,real) : 30;
      double pos=anim_clamp((float)video_pos(),0,(float)janela);
      GfxRect barra={cx+164,y+780,632,4};
      rolagemCor(barra,NV_R_PILL,NV_C_GLASS_FG_32,a);
      if (pos>0) { barra.w *= (float)(pos/janela); rolagemCor(barra,NV_R_PILL,NV_C_ACCENT,a); }
      char mmss[24], limite[24], previa[100];
      rolagemTempo(mmss,sizeof mmss,(int)pos);
      rolagemTempo(limite,sizeof limite,(int)janela);
      snprintf(previa,sizeof previa,"%s · %s",i18n("Prévia"),limite);
      rolagemTexto(ROL_TXT(CAPTION),mmss,NV_C_GLASS_FG_88,cx+86,y+771,68,1,a);
      rolagemTexto(ROL_TXT(CAPTION),previa,NV_C_GLASS_FG_66,cx+807,y+771,190,0,a);
    }
    // Daqui para baixo e a mesa de controles: a mesma de uma faixa a outra.
    if (fixo > 0) {
    const char *album=i18n("Abrir álbum");
    float aw=txt_largura(ROL_TXT(BODY_L_STRONG),album)+3*NV_SP_BLOCKS;
    int possiveis=0;
    for (int i=0;i<orbitaMus.n;i++) possiveis+=orbitaMus.faixa[i].previa[0]!=0;
    int previa=musicaui_previa_disponivel();
    int shuffle=possiveis>1 && previa;
    const char *aleatoria=i18n("Prévia aleatória");
    float sw=shuffle ? txt_largura(ROL_TXT(BODY_L_STRONG),aleatoria)+80 : 0;
    float ax=(NV_TELA_W-aw-3*67-(shuffle ? sw+12 : 0))*.5f;
    const char *const ico[]={"pl_chevron-left",tocando ? "aj_pause" : "aj_play","aj_skip-forward"};
    for (int i=0;i<3;i++) {
      GfxRect botao={ax,yf+814,55,55};
      int ativo=i==0 ? c>0 : i==2 ? c+1<n : orbitaMus.faixa[c].previa[0] && previa;
      float ia=fixo*(ativo ? 1 : .33f);
      rolagemCor(botao,NV_R_PILL,NV_C_GLASS_CHIP,fixo);
      gfx_icone((GfxRect){ax+(i==0 ? 20 : 15),yf+829,25,25},ico[i],GFX_TOK_RGB(NV_C_GLASS_FG),ia);
      if (i==0) rolagemCor((GfxRect){ax+17,yf+832,3,19},NV_R_PILL,NV_C_GLASS_FG,ia);
      if (ativo && !rolagemTransitando()) ponteiro_alvo(ax,yf+814,55,55,NULL,rolagemControleMusica,c,i-1);
      ax+=67;
    }
    rolagemCor((GfxRect){ax,yf+814,aw,55},NV_R_PILL,NV_C_GLASS_CHIP,fixo);
    rolagemDisco(ax+20,yf+830,fixo);
    rolagemTexto(ROL_TXT(BODY_L_STRONG),album,NV_C_GLASS_FG,ax+56,yf+829,aw-67,0,fixo);
    if (!rolagemTransitando()) ponteiro_alvo(ax,yf+814,aw,55,NULL,rolagemAlbum,0,0);
    if (shuffle) {
      ax+=aw+12;
      rolagemCor((GfxRect){ax,yf+814,sw,55},NV_R_PILL,NV_C_GLASS_CHIP,fixo);
      gfx_icone((GfxRect){ax+20,yf+829,25,25},"aj_shuffle",GFX_TOK_RGB(NV_C_GLASS_FG),fixo);
      rolagemTexto(ROL_TXT(BODY_L_STRONG),aleatoria,NV_C_GLASS_FG,ax+56,yf+829,sw-67,0,fixo);
      if (!rolagemTransitando()) ponteiro_alvo(ax,yf+814,sw,55,NULL,rolagemControleMusica,c,2);
    }
    }
  } else if (r == SEC_COMENTARIOS) {
    const int total=nCartoesCom();
    int sum=0, rated=0;
    for (int i=0;i<total;i++) {
      const int nota=extras_comentario_nota(i);
      if (nota>0) { sum+=nota; rated++; }
    }
    char comunidade[180], contagem[80], media[72]="", caps[200];
    snprintf(contagem,sizeof contagem,i18n("%d comentários"),total);
    if (rated) {
      char pontos[28]; badge_nota_texto(pontos,sizeof pontos,(sum*10+rated/2)/rated);
      snprintf(media,sizeof media,i18n("Média %s"),pontos);
    }
    epMeta(comunidade,sizeof comunidade,i18n("Comunidade"),contagem,media);
    idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,comunidade);
    rolagemTexto(ROL_TXT(LABEL_S),caps,NV_C_ACCENT,cx,y+722,960,1,a);
    ficha=y+755;
    nome=i18n("Mais úteis primeiro");
    const char *ler=i18n("Ler comentário"), *todos=i18n("Ver todos");
    int leitura=c<total && !extras_comentario_spoiler(0,c);
    float w=leitura ? dethero_pilula((GfxRect){0},"aj_message-square",ler,0,0) : 0;
    float wt=dethero_pilula((GfxRect){0},"aj_list",todos,0,0);
    float gap=w ? NV_SP_BLOCKS*.5f : 0, x=(NV_TELA_W-w-wt-gap)*.5f;
    if (w>0) {
      dethero_pilula((GfxRect){x,y+826,w,58},"aj_message-square",ler,0,a);
      if (!rolagemTransitando()) ponteiro_alvo(x,y+826,w,58,ponteiroDetalhe,NULL,SEC_COMENTARIOS,c);
    }
    x+=w+gap;
    dethero_pilula((GfxRect){x,y+826,wt,58},"aj_list",todos,0,a);
    if (!rolagemTransitando()) ponteiro_alvo(x,y+826,wt,58,ponteiroDetalhe,NULL,SEC_COMENTARIOS,n-1);
  } else if (r == SEC_FRASES) {
    const char *ler=i18n("Ler frase");
    float w=dethero_pilula((GfxRect){0},"aj_quote",ler,0,0);
    GfxRect botao={(NV_TELA_W-w)*.5f,y+720,w,60};
    dethero_pilula(botao,"aj_quote",ler,0,a);
    if (!rolagemTransitando()) ponteiro_alvo(botao.x,botao.y,botao.w,botao.h,ponteiroDetalhe,NULL,SEC_FRASES,c);
    rolagemTexto(ROL_TXT(CAPTION),i18n("Wikiquote"),NV_C_GLASS_FG_62,cx,y+795,960,1,a);
  }
  rolagemTexto(ROL_TXT(DISPLAY),nome,NV_C_GLASS_FG,cx,ficha,960,1,a);
  if (r == SEC_EPISODIOS) rolagemDesenhaMetaEp(rolagemEp(c), sub, cx, ficha + 53.0f, 960.0f, 1, a);
  else rolagemTexto(ROL_TXT(BODY_L), sub, NV_C_GLASS_FG_88, cx, ficha + 53.0f, 960.0f, 1, a);
  if (corpo[0]) txt_bloco_centro_bruto(ROL_TXT(BODY),corpo,GFX_TOK_BYTES(NV_C_GLASS_FG_66),
                                      cx+115,ficha+87,730,27,a*GFX_TOK_A(NV_C_GLASS_FG_66),2);
  if (yf+998<NV_TELA_H-NV_SP_TV_SAFE) {
    if (r==SEC_COMENTARIOS || r==SEC_FRASES) {
      int total=r==SEC_COMENTARIOS ? nCartoesCom() : n;
      // C-01..C-05: com o leitor aberto a contagem da orbita duplicava a
      // paginacao do proprio leitor na base — some enquanto o modal vive.
      if (c<total && !sinopse_aberta()) {
        snprintf(meta,sizeof meta,i18n("%d de %d"),c+1,total);
        static CbTxt vivo;
        cbTextoVivo(&vivo,ROL_TXT(CAPTION),meta,NV_C_GLASS_FG_62,cx+480,yf+990,960,2,a);
      }
    } else rolagemPosicao(c,n,yf+(r == SEC_EPISODIOS ? 900 : 990),fixo);
  }
}

static void rolagemOrbit(int r, const CatItem *ci, float y, float a) {
  const int n = r == SEC_NOTAS ? rolagemNotasBase() : secaoN(r);
  int c = nivel && foco.fileira == r ? foco.coluna : foco.colunaLembrada[r];
  c = (int)anim_clamp(c,0,n-1);
  float centro = anim_clamp(scrollSec[r]/ROL_PASSO,0,n-1);
  if (r == SEC_MUSICAS && musEstadoAtual(&orbitaMus) != MUS_PRONTO) return;
  if (r == SEC_EPISODIOS) {
    // Outra temporada: a tira velha sai enquanto a nova entra, para o mesmo lado (M-19).
    static OrbitaTira viva, velha;
    static int dono = -1, temp = -1, dir;
    static float t = 1.0f;
    static unsigned visto;
    const int alvo = temporadaEm(temporada);
    if (dono != idx || anim_quadro_id - visto > FOCO_VIVO_VAO) { dono = idx; temp = alvo; t = 1.0f; }
    if (temp != alvo) {
      if (t >= 0.22f) { velha = viva; t = 0.0f; }   // com a tecla presa a mesma velha termina de sair
      dir = alvo > temp ? 1 : -1; temp = alvo;
    }
    if (visto != anim_quadro_id) t = cbRampa(t, 1.0f, anim_dt_quadro, 500.0f);
    visto = anim_quadro_id;
    // O gesto lateral e o mesmo; a curva e a de chegar do app, que encosta sem degrau.
    const float q = anim_politica_reduzida || t >= 1.0f ? t : anim_chegar(t*0.5f), dx = anim_politica_reduzida ? 0.0f : dir*140.0f;
    const GfxTransforma antes = gfx_transforma_ler();
    if (t < 1.0f) {
      orbitaTiraDe = &velha;
      gfx_transformar_sobre(0,0,1,-dx*q,0);
      orbitaTira(r,ci,y,velha.n,(int)(velha.centro+.5f),velha.centro,a*(1-q));
      orbitaTiraDe = NULL;
      gfx_transforma_por(antes);
      gfx_transformar_sobre(0,0,1,dx*(1-q),0);
    }
    orbitaTira(r,ci,y,n,c,centro,a*q);
    gfx_transforma_por(antes);
    viva.base = (int)centro-3; viva.n = n; viva.centro = centro;
    for (int k=0;k<ORBITA_VAO;k++) viva.abs[k] = epAbsoluto(viva.base+k);
  } else orbitaTira(r,ci,y,n,c,centro,a);
  if (rolagemTransitando() || y+685 > NV_TELA_H-NV_SP_TV_SAFE) return;
  a *= rolagemPouso * anim_clamp((NV_TELA_H-NV_SP_TV_SAFE-y-685)/90, 0, 1);   // rolando, acende ao entrar na area segura
  // A ficha troca no lugar: a do item anterior sai, a do novo entra subindo.
  static CbTroca troca = CB_TROCA_PRONTA;
  static int sec = -1, item, abs, deItem, deAbs;
  static unsigned visto;
  const int novoAbs = r == SEC_EPISODIOS ? epAbsoluto(c) : -1;
  if (r != SEC_EPISODIOS && r != SEC_ELENCO && r != SEC_TRAILERS && r != SEC_MUSICAS) { orbitaFicha(r,ci,y,n,c,a,a,0); return; }
  if (sec != r || anim_dt_quadro <= 0.0f || anim_quadro_id - visto > FOCO_VIVO_VAO) troca = (CbTroca)CB_TROCA_PRONTA;
  else if (item != c || abs != novoAbs) { if (cbTrocaVai(&troca)) { deItem = item; deAbs = abs; } }
  if (visto != anim_quadro_id) cbTrocaPasso(&troca,anim_dt_quadro);
  visto = anim_quadro_id; sec = r; item = c; abs = novoAbs;
  if (troca.sai > 0.002f && deItem < n) {
    orbitaEpAbs = deAbs;
    orbitaFicha(r,ci,y,n,deItem,a*troca.sai,0,0);
    orbitaEpAbs = -1;
  }
  orbitaFicha(r,ci,y,n,c,a*troca.ent,a,cbTrocaDy(troca.ent));
}

static GfxRect rolagemTrilhaCaixa(float x, float y, const char *valor) {
  float w = anim_clamp(txt_largura(ROL_TXT(BODY_L_STRONG),valor)+28,216,440);
  return (GfxRect){anim_clamp(x,ROL_X,ROL_X+ROL_W-w),y,w,68};
}
static void rolagemTrilhaLegenda(GfxRect caixa, const char *rotulo, const char *valor,
                                unsigned cor, float a) {
  float x=caixa.x, y=caixa.y, w=caixa.w;
  rolagemCor(caixa,NV_R_CARD,NV_C_EO_CARD,a);
  gfx_anel(caixa,NV_R_CARD/caixa.h,1,GFX_TOK_RGB(NV_C_EO_GLASS_STROKE),
           GFX_TOK_A(NV_C_EO_GLASS_STROKE)*a);
  rolagemTexto(ROL_TXT(CAPTION_STRONG),rotulo,cor,x+14,y+10,w-28,0,a);
  rolagemTexto(ROL_TXT(BODY_L_STRONG),valor,NV_C_EO_TEXT,x+14,y+33,w-28,0,a);
}

static void rolagemTrilha(float y, float a, const CatItem *ci) {
  int n = secaoN(SEC_PROGTEMP);
  if (n<=0) return;
  int c = foco.fileira==SEC_PROGTEMP ? foco.coluna : foco.colunaLembrada[SEC_PROGTEMP];
  c = (int)anim_clamp(c,0,n-1);
  int inicio = c >= 10 ? c-8 : 0, fim = n < inicio+10 ? n : inicio+10;
  const float topo = y+372, base = y+920, relevo = 396;
  const float passo = (ROL_W-160)/fmaxf(1,fim-inicio-1);
  int notas[N_ITENS]={0}, vale=-1, pico=-1;
  int temporadaNumero=temporadaEm(temporada), total=cat_n_episodios(idx);
  for (int j=0, i=0; j<total && i<n; j++) {
    const CatEp *ep=cat_episodio(idx,j);
    if (!ep || (ci->nTemporadas>0 && ep->temporada!=temporadaNumero)) continue;
    int nota=notaEpVisivel(ep);
    notas[i]=nota;
    if (nota>0) {
      if (vale<0 || nota<notas[vale]) vale=i;
      if (pico<0 || nota>notas[pico]) pico=i;
    }
    i++;
  }
  int amplitude = pico>=0 ? notas[pico]-notas[vale] : 0;
  float altura[10];
  for (int i=inicio; i<fim; i++)
    altura[i-inicio] = topo+relevo-(amplitude && notas[i]>0 ? relevo*(notas[i]-notas[vale])/amplitude : 0);

  char s[220], subtitulo[192], dicaNavegar[96], dicaTocar[96];
  snprintf(s,sizeof s,i18n("Você está no ponto %d de %d."),c+1,n);
  static CbTxt vivoPonto, vivoFalta;
  static const char trilhaVivo;
  cbTextoVivo(&vivoPonto,ROL_TXT(DISPLAY),s,NV_C_GLASS_FG,ROL_X,y+196,ROL_W*.5f,0,a);
  snprintf(subtitulo,sizeof subtitulo,i18n("Faltam %d pontos na trilha"),n-c-1);
  const CatEp *cume=pico>=0 ? rolagemEp(pico) : NULL;
  if (amplitude && cume) {
    char melhor[64];
    snprintf(melhor,sizeof melhor,i18n("Pico em E%d · %.1f"),cume->episodio,notas[pico]/10.f);
    epMeta(s,sizeof s,subtitulo,melhor,NULL);
    snprintf(subtitulo,sizeof subtitulo,"%s",s);
  }
  cbTextoVivo(&vivoFalta,ROL_TXT(BODY),subtitulo,NV_C_GLASS_FG_66,ROL_X,y+252,ROL_W,0,a);
  snprintf(dicaNavegar,sizeof dicaNavegar,"%s",i18n("Percorrer a trilha"));
  snprintf(dicaTocar,sizeof dicaTocar,"%s",i18n("Reproduzir episódio"));
  float dx=rolagemDicas(0,0,dicaNavegar,dicaTocar,0);
  rolagemDicas(fmaxf(ROL_X,ROL_X+ROL_W-dx),y+222,dicaNavegar,dicaTocar,a);

  for (int i=inicio+1; i<fim; i++) {
    if (notas[i]<=0 || notas[i-1]<=0) continue;
    float x=ROL_X+80+(i-inicio-1)*passo;
    float esq=altura[i-inicio-1], dir=altura[i-inicio];
    float h=base-topo;
    unsigned cor=i<=c ? NV_C_ACCENT_BLOOM : NV_C_EO_GLASS;
    gfx_rect((GfxRect){x,topo,passo,h},0,GFX_AREA_GRAFICO,0,(esq-topo)/h,(dir-topo)/h,0,
             GFX_TOK_RGB(cor),GFX_TOK_A(cor)*a);
    h=fmaxf(1,fabsf(dir-esq));
    cor=i<=c ? NV_C_EO_ACCENT : NV_C_EO_TRAIL_AHEAD;
    gfx_rect((GfxRect){x,fminf(dir,esq),passo,h},0,GFX_LINHA,(i<=c ? 3 : 2)/h,dir<esq,0,0,
             GFX_TOK_RGB(cor),GFX_TOK_A(cor)*a);
  }
  for (int i=inicio; i<fim; i++) {
    const CatEp *ep=rolagemEp(i);
    if (!ep) continue;
    // Cada ponto acende e apaga no lugar dele; a mola do foco abre o alvo.
    const int focado=i==c && secaoAlvo(SEC_PROGTEMP);
    const float f=foco_vivo(&trilhaVivo,i,focado), t=foco_vivo_forma(&trilhaVivo,i,focado);
    float x=ROL_X+80+(i-inicio)*passo, z=altura[i-inicio];
    if (f>0) {
      const float rh=34*anim_mistura(.6f,1,t), rm=16*anim_mistura(.6f,1,t);
      GfxRect halo={x-rh,z-rh,2*rh,2*rh};
      rolagemCor(halo,NV_R_PILL,NV_C_EO_ACCENT_GLOW,a*f);
      gfx_anel(halo,.5f,2,GFX_TOK_RGB(NV_C_EO_ACCENT),a*f);
      rolagemCor((GfxRect){x-rm,z-rm,2*rm,2*rm},NV_R_PILL,NV_C_EO_ACCENT,a*f);
    }
    float raio=anim_mistura(6,11,t);
    GfxRect ponto={x-raio,z-raio,2*raio,2*raio};
    if (f<1) rolagemCor(ponto,NV_R_PILL,notas[i]>0 ? NV_C_EO_ACCENT : NV_C_EO_TEXT_DIM,a);
    if (f>0) rolagemCor(ponto,NV_R_PILL,NV_C_EO_TEXT,a*f);
    snprintf(s,sizeof s,"E%d",ep->episodio);
    rolagemTexto(ROL_TXT(CAPTION_STRONG),s,i<=c ? NV_C_EO_TEXT : NV_C_EO_TEXT_66,x-45,y+940,90,1,a);
    if (!rolagemTransitando()) ponteiro_alvo(x-32,z-32,64,64,ponteiroDetalhe,NULL,SEC_PROGTEMP,i);
  }
  GfxRect destaque={0};
  // O cartao do ponto em foco: o que perdeu o foco apaga onde estava.
  for (int j=inicio; j<fim; j++) {
    const float fj=foco_vivo(&trilhaVivo,j,j==c && secaoAlvo(SEC_PROGTEMP));
    const CatEp *ep=fj>.01f ? rolagemEp(j) : NULL;
    if (!ep) continue;
    float x=ROL_X+80+(j-inicio)*passo, z=altura[j-inicio];
    char valor[200];
    snprintf(s,sizeof s,"E%d",ep->episodio);
    snprintf(valor,sizeof valor,"%s",rolagemEpNome(ep));
    if (rolagemEpAtual(ci,ep)) {
      snprintf(s,sizeof s,"%s · E%d · %d%%",i18n("Você"),ep->episodio,ci->progresso);
      if (ci->restanteMin>0) {
        char tempo[32];
        snprintf(tempo,sizeof tempo,i18n("Faltam %d min"),ci->restanteMin);
        snprintf(valor,sizeof valor,i18n("%s · %s"),tempo,rolagemEpNome(ep));
      }
    }
    GfxRect caixa=rolagemTrilhaCaixa(x<ROL_X+ROL_W-410 ? x+44 : x-424,z-34,valor);
    if (j==c) destaque=caixa;
    rolagemTrilhaLegenda(caixa,s,valor,NV_C_EO_ACCENT,a*fj);
  }
  if (amplitude>0) {
    const int extremos[]={pico,vale};
    for (int e=0; e<2; e++) {
      int i=extremos[e];
      const CatEp *ep=i>=inicio && i<fim ? rolagemEp(i) : NULL;
      if (!ep) continue;
      float x=ROL_X+80+(i-inicio)*passo, z=altura[i-inicio];
      char valor[160], rotulo[80];
      const CatEp *seguinte=i+1<n ? rolagemEp(i+1) : NULL;
      const CatEp *depois=i+2<n ? rolagemEp(i+2) : NULL;
      if (e) {
        snprintf(rotulo,sizeof rotulo,"%s · E%d · %.1f",i18n("Vale"),ep->episodio,notas[i]/10.f);
        if (seguinte && depois && notas[i+1]>notas[i] && notas[i+2]>notas[i+1])
          snprintf(valor,sizeof valor,i18n("A temporada volta a subir em E%d e E%d"),seguinte->episodio,depois->episodio);
        else snprintf(valor,sizeof valor,"%s",i18n("Menor nota da temporada"));
      } else {
        snprintf(rotulo,sizeof rotulo,"%s · E%d",i18n("Cume"),ep->episodio);
        snprintf(valor,sizeof valor,"%.1f · %s",notas[i]/10.f,i18n("Maior nota da temporada"));
      }
      idioma_maiusc_em(ajustes_idioma(),s,sizeof s,rotulo);
      GfxRect caixa=rolagemTrilhaCaixa(x-(e ? 110 : 230),z+(e ? 24 : -90),valor);
      // Coberto pelo cartao do foco (ou e o proprio ponto): cede o lugar apagando.
      const int coberto=(i == c && secaoAlvo(SEC_PROGTEMP)) ||
        (destaque.w>0 && caixa.x<destaque.x+destaque.w && destaque.x<caixa.x+caixa.w &&
         caixa.y<destaque.y+destaque.h && destaque.y<caixa.y+caixa.h);
      const float livre=1-foco_vivo(&trilhaVivo,-1-e,coberto);
      if (livre<=.002f) continue;
      rolagemTrilhaLegenda(caixa,s,valor,e ? NV_C_EO_TEXT_66 : NV_C_EO_ACCENT,a*livre);
    }
  }
}

static void rolagemProgresso(float y, float a, const CatItem *ci) {
  if (ajustes_detalhe_progresso_trilha()) { rolagemTrilha(y,a,ci); return; }
  const TgDados *d=tgraf_dados(idx);
  float cx=ROL_X+40, w=ROL_W-80;
  GfxRect painel={ROL_X,y+236,ROL_W,298};
  rolagemCor(painel,NV_R_CONTAINER,NV_C_GLASS_TINTA,a);
  gfx_anel(painel,NV_R_CONTAINER/painel.h,1,GFX_TOK_RGB(NV_C_GLASS_FG_32),.4f*a);
  rolagemTexto(ROL_TXT(TITLE),i18n("Seu progresso"),NV_C_GLASS_FG,cx,y+273,w,0,a);
  char s[240];
  if (d->sabe && d->total) {
    snprintf(s,sizeof s,i18n("%d%% assistido"),(int)lround(100.0*d->vistos/d->total));
    rolagemTexto(ROL_TXT(LABEL),s,NV_C_ACCENT,cx+w-180,y+274,180,1,a);
  }
  int t=temporadaEm(temporada), csel=foco.fileira==SEC_PROGTEMP ? foco.coluna : foco.colunaLembrada[SEC_PROGTEMP];
  int ativos=secaoN(SEC_PROGTEMP);
  int mostrado = csel >= 10 ? csel-8 : 0;
  const CatEp *selecionado=rolagemEp(csel), *atual=NULL;
  int emAndamento=d->sabe && ci->progresso>0 && ci->progresso<ajustes_cw_concluido() &&
                    vistoep_estado(ci->imdb,ci->temporada,ci->episodio)!=1;
  if (emAndamento) {
    int i=epCatalogoTempEp(ci->temporada,ci->episodio);
    atual=i>=0 ? cat_episodio(idx,i) : NULL;
    if (!atual) emAndamento=0;
  }
  for (int l=0; l<2; l++) {
    int k=tgraf_coluna(d,t)+l-1;
    if (l==0 && k<0) continue;
    const TgTemp *temp=k>=0 && k<d->n ? &d->t[k] : NULL;
    int n=l ? ativos : temp ? temp->total : 0, inicio=l ? mostrado : 0;
    if (n<=inicio) continue;
    float ty=y+326+l*74, x=cx+50, cw=(w-128)/fminf(n-inicio,10);
    snprintf(s,sizeof s,i18n("T%d"),l ? t : temp->numero);
    rolagemTexto(ROL_TXT(LABEL_S),s,NV_C_GLASS_FG,cx,ty+17,44,0,a);
    for (int i=inicio; i<n && i<inicio+10; i++) {
      const CatEp *ep=l ? rolagemEp(i) : NULL;
      int numero=ep ? ep->episodio : i+1;
      int visto=vistoep_estado(ci->imdb,l ? t : temp->numero,numero)==1;
      static const char celVivo;
      const int focado=l && i==csel && secaoAlvo(SEC_PROGTEMP);
      const float f=l ? foco_vivo(&celVivo,i,focado) : 0;
      GfxRect cel={x,ty,cw-9,53};
      if (l && !rolagemTransitando()) ponteiro_alvo(cel.x,cel.y,cel.w,cel.h,ponteiroDetalhe,NULL,SEC_PROGTEMP,i);
      // Celulas coladas: acendem no lugar e so afundam no OK.
      GfxTransforma t0=gfx_item_ini(cel,l ? foco_vivo_escala(&celVivo,i,focado,1) : 1);
      if (f<1) rolagemCor(cel,NV_R_CARD,visto ? NV_C_GLASS_FG_32 : NV_C_GLASS_CHIP,a*(1-f*f));
      if (f>0) rolagemCor(cel,NV_R_CARD,NV_C_ACCENT,a*f);
      FOCO_PASSOS(p,f) {
        if (p && rolagemEpAtual(ci,ep) && ci->restanteMin>0) snprintf(s,sizeof s,i18n("E%d · faltam %d min"),numero,ci->restanteMin);
        else snprintf(s,sizeof s,"%d",numero);
        rolagemTexto(ROL_TXT(CAPTION_STRONG),s,NV_C_GLASS_FG,cel.x+3,ty+17,cel.w-6,1,a*focoPassoA(p,f));
      }
      gfx_transforma_por(t0);
      x+=cw;
    }
    if (temp && d->sabe) {
      snprintf(s,sizeof s,"%d/%d",temp->vistos,temp->total);
      rolagemTexto(ROL_TXT(LABEL_S),s,NV_C_GLASS_FG_88,cx+w-71,ty+17,71,1,a);
    }
  }
  rolagemCor((GfxRect){ROL_X,y+560,ROL_W,120},NV_R_CONTAINER,NV_C_GLASS_TINTA,a);
  rolagemTexto(ROL_TXT(CAPTION_STRONG),i18n("A seguir"),NV_C_GLASS_FG_62,cx,y+599,130,0,a);
  for (int i=0; i<4 && csel+i+1<ativos; i++) {
    const CatEp *ep = rolagemEp(csel+i+1);
    if (!ep) continue;
    snprintf(s,sizeof s,i18n("E%d · %s"),ep->episodio,rolagemEpNome(ep));
    rolagemTexto(ROL_TXT(LABEL),s,NV_C_GLASS_FG,cx+125+i*354,y+593,320,0,a);
    char data[64]; rolagemDataEp(ep,data,sizeof data);
    epMeta(s,sizeof s,data,ep->duracao,NULL);
    rolagemTexto(ROL_TXT(CAPTION),s,NV_C_GLASS_FG_66,cx+125+i*354,y+625,320,0,a);
  }
  if (d->sabe) {
    float lx=cx;
    char vistos[75], agora[138]="", restantes[80];
    snprintf(vistos,sizeof vistos,"%s %d",i18n("Assistidos"),d->vistos);
    if (atual) {
      char id[32]; rolagemIdEp(id,sizeof id,atual);
      epMeta(agora,sizeof agora,i18n("Agora"),id,rolagemEpNome(atual));
    }
    snprintf(restantes,sizeof restantes,"%s %d",i18n("Restantes"),d->total>d->vistos+emAndamento ? d->total-d->vistos-emAndamento : 0);
    const char *legenda[]={vistos,agora,restantes};
    const unsigned cores[]={NV_C_GLASS_FG_32,NV_C_ACCENT,NV_C_GLASS_CHIP};
    for (int i=0;i<3;i++) if (legenda[i][0]) {
      float lw=fminf(520,txt_largura(ROL_TXT(CAPTION),legenda[i]));
      rolagemCor((GfxRect){lx,y+483,14,14},NV_R_PILL,cores[i],a);
      rolagemTexto(ROL_TXT(CAPTION),legenda[i],NV_C_GLASS_FG_88,lx+22,y+478,lw+1,0,a);
      lx+=lw+22+NV_SP_BLOCKS;
    }
  }
  char alvo[48]="", tocar[128];
  if (selecionado) rolagemIdEp(alvo,sizeof alvo,selecionado);
  snprintf(tocar,sizeof tocar,i18n("Reproduzir %s"),alvo);
  rolagemDicas(ROL_X,y+820,i18n("Percorrer episódios"),tocar,a);
}

#ifdef NV_SHOT_HOOKS
static float numerosFim;
float detail_shot_numeros_fim(void) { return numerosFim; }
#endif

static float rolagemAcessoNotas(const char *chave, float y, int c, float a) {
  const char *s = i18n(chave);
  float w = txt_largura(ROL_TXT(BODY_L_STRONG),s) + NV_SP_BLOCKS;
  float x = ROL_X+ROL_W-w;
  rolagemPilula(s,x,y,56,0,0,-1,0,a);
  if (!rolagemTransitando())
    ponteiro_alvo(x,y,w,56,ponteiroDetalhe,ponteiroDetalhe,SEC_NOTAS,c);
  return w;
}

static void rolagemNumeros(float y, int sel, int notas, float a) {
  float topo = y + NV_SP_TV_SAFE + NV_SP_BLOCKS;
  GfxRecorteAnt recorte = gfx_recorte_dentro(ROL_X,NV_SP_TV_SAFE,ROL_W,NV_TELA_H-2*NV_SP_TV_SAFE);
  float retorno = notas > 0 ? rolagemAcessoNotas("Avaliações",topo + NV_SP_BLOCKS,notas-1,a) : 0;
  SaBloco b = dadosNumeros(sel);
  b.cabX = ROL_X + ROL_LOGO_W + NV_SP_BLOCKS;
  b.cabW = ROL_X + ROL_W - b.cabX - retorno - NV_SP_BLOCKS;
  serieaud_bloco(ROL_X,topo,&b,a);
  gfx_recorte_voltar(recorte);
#ifdef NV_SHOT_HOOKS
  numerosFim = topo + serieaud_bloco_altura();
#endif
}

// ==================== PALCO (Fluxo 02, Lote 5 · ksVSz/XETVw) ====================
// O estilo Stage troca a rolagem por uma seção por vez em tela cheia: migalha
// no topo, cabeçalho da seção, o episódio focado como protagonista com os
// vizinhos ao lado, a temporada anterior como prateleira e o seletor de
// seções na base. Coordenadas de spec-nodes.json (D-02/D-05).

static void palcoMigalha(const CatItem *ci, const char *secao, float a) {
  char s[320];
  snprintf(s, sizeof s, "‹ · %s · %s", ci ? ci->titulo : "", secao);
  TxtLinha l = txt_linha_corta_bruta(ROL_TXT(CAPTION_STRONG), s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 640);
  rolagemCor((GfxRect){48, 34, l.w + 2 * NV_SP_BLOCKS, 52}, NV_R_PILL, NV_C_GLASS_SEG, a);
  txt_desenhar_alpha(l, 48 + NV_SP_BLOCKS, 34 + (52 - l.h) * .5f, a);
}

static void palcoSecoes(int atual, float a) {
  // O seletor de seções da base (x120 y968): "↑ Sections" + chips das abas,
  // a seção em cena no peso forte e as demais apagadas. Os chips são os
  // mesmos alvos da barra de abas — no palco a navegação continua sendo a
  // fileira SEC_ABAS_INFO, a pele é que muda.
  float x = ROL_X, y = 968.0f;
  gfx_icone((GfxRect){x, y + 16, 20, 20}, "aj_arrow-up", GFX_TOK_RGB(NV_C_GLASS_FG_62), a);
  x += 28;
  TxtLinha ls = txt_linha_bruta(ROL_TXT(CAPTION_STRONG), i18n("Seções"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(ls, x, y + 8, a);
  x += ls.w + NV_SP_BLOCKS;
  const int n = N_ABAS_ROLAGEM - !ehSerie();
  for (int c = 0; c < n; c++) {
    int sec = rolagemSecaoDaAba(c);
    const char *rotulo = rolagemRotulo(sec);
    int aqui = sec == atual;
    TxtEstilo estilo = aqui ? ROL_TXT(CAPTION_STRONG) : ROL_TXT(CAPTION);
    unsigned cor = aqui ? NV_C_GLASS_FG : NV_C_GLASS_FG_38;
    rolagemTexto(estilo, rotulo, cor, x, y + 8, 300, 0, a);
    float w = txt_largura(estilo, rotulo);
    if (!rolagemTransitando())
      ponteiro_alvo(x - 6, y, w + 12, 52, ponteiroDetalhe, NULL, SEC_ABAS_INFO, c);
    x += w + NV_SP_BLOCKS;
  }
}

static const char *palcoStatusEp(const CatItem *ci, const CatEp *ep, int n, int c) {
  if (!ep || !ci) return "";
  if (vistoep_estado(ci->imdb, ep->temporada, ep->episodio) == 1) return i18n("Assistido");
  if (rolagemEpAtual(ci, ep)) return i18n("Em andamento");
  if (c == n - 1 && ep->temporada == temporadaEm(nTemporadasReais() - 1)) return i18n("Final da temporada");
  return "";
}

static void palcoEpisodios(const CatItem *ci, float a) {
  int n = epVisiveis();
  if (!ci || n <= 0) return;
  int c = nivel && foco.fileira == SEC_EPISODIOS ? foco.coluna : foco.colunaLembrada[SEC_EPISODIOS];
  c = (int)anim_clamp(c, 0, n - 1);
  const CatEp *ep = rolagemEp(c);
  if (!ep) return;

  palcoMigalha(ci, i18n("Episódios"), a);

  // Cabeçalho da temporada em cena + posição à direita.
  char rotuloTemp[96], pos[32];
  snprintf(rotuloTemp, sizeof rotuloTemp, i18n("Temporada %d"), ep->temporada);
  rolagemTexto(ROL_TXT(TITLE), rotuloTemp, NV_C_GLASS_FG, ROL_X, 128, 900, 0, a);
  snprintf(pos, sizeof pos, "%d / %d", c + 1, n);
  rolagemTexto(ROL_TXT(BODY_L), pos, NV_C_GLASS_FG_66, ROL_X + ROL_W - 200, 128, 200, 0, a);

  // O brilho da arte do episódio em cena, difuso no fundo neutro (a elipse
  // 1418×498 do spec) — reusa o bloom do cartão orbit.
  { GLuint tex = epOculto(ep) ? 0 : (ep->thumb[0] ? tex_obter(ep->thumb) : 0);
    if (tex) {
      GfxRect halo = {335 - 90, 137 - 50, 1418 + 180, 498 + 100};
      int vaga = gfx_brilho_gerar(tex, tex_aspecto(ep->thumb), roundf(halo.w / 32) * 32, roundf(halo.h / 32) * 32, NV_BLUR_SURFACE);
      if (vaga) gfx_brilho_desenhar(vaga, halo, NV_BLUR_SURFACE, .22f * a);
    } }

  // O CARTÃO PROTAGONISTA 1080×400 em x504 y186: arte 711×400 à esquerda e a
  // ficha à direita, vidro $glass-tinta no todo.
  GfxRect cartao = {504, 186, 1080, 400};
  m6_sombra(cartao, NV_R_CONTAINER, 1, a);
  rolagemCor(cartao, NV_R_CONTAINER, NV_C_GLASS_TINTA, a);
  gfx_anel(cartao, NV_R_CONTAINER / cartao.h, 1, GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS), GFX_TOK_A(NV_C_GLASS_ROW_FOCUS) * a);
  { GLuint tex = epOculto(ep) ? 0 : (ep->thumb[0] ? tex_obter(ep->thumb) : 0);
    GfxRecorteAnt clip = gfx_recorte_dentro(cartao.x, cartao.y, cartao.w, cartao.h);
    if (tex) gfx_arte_cover((GfxRect){cartao.x, cartao.y, 711, 400}, tex, tex_aspecto(ep->thumb), 0, 0, a);
    else rolagemCor((GfxRect){cartao.x, cartao.y, 711, 400}, 0, NV_C_GLASS_CHIP, a);
    gfx_recorte_voltar(clip); }

  // A ficha dentro do cartão: kicker de acento, título, meta com a pilha do
  // IMDb, sinopse, barra de progresso e a dica OK.
  float fx = cartao.x + 711 + 32, fy = cartao.y + 36, fw = cartao.w - 711 - 64;
  { char kicker[128], caps[160];
    const char *status = palcoStatusEp(ci, ep, n, c);
    if (status[0]) snprintf(kicker, sizeof kicker, i18n("T%d · E%d · %s"), ep->temporada, ep->episodio, status);
    else rolagemIdEp(kicker, sizeof kicker, ep);
    idioma_maiusc_em(ajustes_idioma(), caps, sizeof caps, kicker);
    rolagemTexto(ROL_TXT(LABEL_S), caps, NV_C_ACCENT, fx, fy, fw, 0, a);
    fy += 34; }
  rolagemTexto(txt_papel(NV_TXT_DISPLAY_SIZE, NV_TXT_DISPLAY_WEIGHT), rolagemEpNome(ep), NV_C_GLASS_FG, fx, fy, fw, 0, a);
  fy += 66;
  { char data[64], meta[192];
    rolagemDataEp(ep, data, sizeof data);
    epMeta(meta, sizeof meta, ep->duracao, data, NULL);
    rolagemDesenhaMetaEp(ep, meta, fx, fy, fw, 0, a);
    fy += 44; }
  if (!epOculto(ep) && ep->sinopse[0]) {
    rolagemBloco(ROL_TXT(BODY), ep->sinopse, NV_C_GLASS_FG_66, (GfxRect){fx, fy, fw, 0}, 27, 4, a);
    fy += 118;
  } else fy += 74;
  // Progresso + "22m left" + a dica OK Resume para o episódio em andamento.
  if (rolagemEpAtual(ci, ep) && ci->progresso > 0) {
    GfxRect barra = {fx, cartao.y + cartao.h - 92, fw - 60, 4};
    rolagemCor(barra, NV_R_PILL, NV_C_GLASS_FG_32, a);
    barra.w *= anim_clamp(ci->progresso / 100.f, 0, 1);
    rolagemCor(barra, NV_R_PILL, NV_C_GLASS_FG, a);
    char resto[48] = "";
    if (ci->restanteMin > 0) snprintf(resto, sizeof resto, i18n("Faltam %d min"), ci->restanteMin);
    rolagemTexto(ROL_TXT(CAPTION), resto, NV_C_GLASS_FG_66, fx, cartao.y + cartao.h - 76, fw, 0, a);
    dethero_dica(fx + 110, cartao.y + cartao.h - 86, "OK", DETHERO_TECLA_TEXTO, i18n("Retomar"), a);
  }
  if (!rolagemTransitando()) {
    ponteiro_alvo(cartao.x, cartao.y, cartao.w, cartao.h, ponteiroDetalhe, NULL, SEC_EPISODIOS, c);
    menuOrigem = cartao; menuOrigemCol = c; menuOrigemA = a; menuOrigemF = 0;
  }

  // OS VIZINHOS da temporada em cena: cartões pequenos 360×203 abaixo da linha
  // do protagonista, o anterior à esquerda e o próximo à direita.
  for (int lado = -1; lado <= 1; lado += 2) {
    int i = c + lado;
    if (i < 0 || i >= n) continue;
    const CatEp *viz = rolagemEp(i);
    if (!viz) continue;
    GfxRect box = {lado < 0 ? 120.0f : 1608.0f, 284, 360, 203};
    GLuint tex = epOculto(viz) ? 0 : (viz->thumb[0] ? tex_obter(viz->thumb) : 0);
    rolagemCartao(box, epOculto(viz) ? "" : viz->thumb, 0, a * .8f);
    if (tex) {
      // Título sobre o véu do rodapé, como o cartão grande da prateleira.
      rolagemCor((GfxRect){box.x, box.y + box.h - 58, box.w, 58}, NV_R_CARD, NV_C_FLOW00_MEDIA_LABEL_SCRIM, a * .8f);
      char nome[160];
      snprintf(nome, sizeof nome, i18n("E%d · %s"), viz->episodio, rolagemEpNome(viz));
      rolagemTexto(ROL_TXT(BODY_L_STRONG), nome, NV_C_GLASS_FG, box.x + 16, box.y + box.h - 40, box.w - 32, 0, a * .8f);
    }
    if (!rolagemTransitando())
      ponteiro_alvo(box.x, box.y, box.w, box.h, ponteiroDetalhe, NULL, SEC_EPISODIOS, i);
  }

  // A PRATELEIRA da temporada anterior (x120 y664 em diante): 5 cartões de
  // 360×203 com o título completo, contexto de onde a pessoa veio.
  int anterior = temporada - 1;
  if (anterior >= 0 && anterior < nTemporadasReais()) {
    int numAnt = temporadaEm(anterior);
    int vistos = 0, total = 0, idxEp = 0;
    const CatEp *shelf[5] = {0};
    int totalCat = cat_n_episodios(idx);
    for (int j = 0; j < totalCat; j++) {
      const CatEp *e = cat_episodio(idx, j);
      if (!e || e->temporada != numAnt) continue;
      total++;
      if (vistoep_estado(ci->imdb, e->temporada, e->episodio) == 1) vistos++;
      if (idxEp < 5) shelf[idxEp] = e;
      idxEp++;
    }
    char cab[128];
    snprintf(cab, sizeof cab, i18n("Temporada %d"), numAnt);
    if (vistos >= total && total > 0) {
      size_t len = strlen(cab);
      snprintf(cab + len, sizeof cab - len, " · %s", i18n("Assistido"));
    }
    rolagemTexto(ROL_TXT(TITLE), cab, NV_C_GLASS_FG, ROL_X, 664, 1100, 0, a);
    char posS[32];
    snprintf(posS, sizeof posS, "%d / %d", vistos, total);
    rolagemTexto(ROL_TXT(BODY_L), posS, NV_C_GLASS_FG_66, ROL_X + ROL_W - 200, 664, 200, 0, a);
    for (int i = 0; i < 5 && shelf[i]; i++) {
      GfxRect box = {120.0f + i * 384.0f, 718, 360, 203};
      const CatEp *e = shelf[i];
      rolagemCartao(box, epOculto(e) ? "" : e->thumb, 0, a * .9f);
      rolagemCor((GfxRect){box.x, box.y + box.h - 58, box.w, 58}, NV_R_CARD, NV_C_FLOW00_MEDIA_LABEL_SCRIM, a * .9f);
      char nome[200];
      snprintf(nome, sizeof nome, i18n("T%d · E%d · %s"), e->temporada, e->episodio, rolagemEpNome(e));
      rolagemTexto(ROL_TXT(CAPTION_STRONG), nome, NV_C_GLASS_FG, box.x + 14, box.y + box.h - 44, box.w - 28, 0, a * .9f);
    }
  }
  palcoSecoes(SEC_EPISODIOS, a);
}

static void palcoVazio(int r, const CatItem *ci, float a) {
  // XETVw: a seção vazia no palco é um painel emoldurado — ícone, título e a
  // explicação — com o cabeçalho "Músicas de <título>" e a contagem à direita.
  if (!ci) return;
  const char *icone = "aj_music";
  char vazio[300], explica[300], cab[300], contagem[64];
  switch (r) {
    case SEC_EPISODIOS: icone = "aj_tv";
      snprintf(vazio, sizeof vazio, i18n("Nenhum episódio listado para %s"), ci->titulo);
      snprintf(explica, sizeof explica, "%s", i18n("Os episódios aparecem quando o TMDB ou um dos seus add-ons os lista."));
      break;
    case SEC_NOTAS: icone = "aj_star";
      snprintf(vazio, sizeof vazio, i18n("Ainda não há notas para %s"), ci->titulo);
      snprintf(explica, sizeof explica, "%s", i18n("As notas aparecem quando IMDb, TMDB ou Trakt as publicam. Você pode avaliar o episódio de hoje pelo topo."));
      break;
    case SEC_ELENCO: icone = "aj_users";
      snprintf(vazio, sizeof vazio, i18n("Nenhum elenco listado para %s"), ci->titulo);
      snprintf(explica, sizeof explica, "%s", i18n("O elenco aparece quando o TMDB ou um dos seus add-ons o lista."));
      break;
    case SEC_TRAILERS: icone = "aj_clapperboard";
      snprintf(vazio, sizeof vazio, i18n("Ainda não há trailers para %s"), ci->titulo);
      snprintf(explica, sizeof explica, "%s", i18n("Os trailers aparecem quando o TMDB ou o YouTube lista um para este título."));
      break;
    case SEC_COMENTARIOS: icone = "aj_message-square";
      snprintf(vazio, sizeof vazio, i18n("Ainda não há comentários sobre %s"), ci->titulo);
      snprintf(explica, sizeof explica, "%s", i18n("As avaliações do Trakt e de amigos aparecem aqui. Seja o primeiro a avaliar um episódio pelo topo."));
      break;
    case SEC_FRASES: icone = "aj_quote";
      snprintf(vazio, sizeof vazio, i18n("Ainda não há frases de %s"), ci->titulo);
      snprintf(explica, sizeof explica, "%s", i18n("As frases aparecem quando a comunidade salva uma fala de um episódio."));
      break;
    default: icone = "aj_music";
      snprintf(vazio, sizeof vazio, i18n("Ainda não há músicas listadas para %s"), ci->titulo);
      snprintf(explica, sizeof explica, "%s", i18n("As faixas aparecem quando o TMDB ou um dos seus addons as lista."));
      break;
  }
  const char *rotulo = rolagemRotulo(r);
  palcoMigalha(ci, r == SEC_MUSICAS ? i18n("Músicas") : rotulo, a);
  if (r == SEC_MUSICAS) snprintf(cab, sizeof cab, i18n("Músicas de %s"), ci->titulo);
  else snprintf(cab, sizeof cab, "%s", rotulo);
  rolagemTexto(ROL_TXT(TITLE), cab, NV_C_GLASS_FG, ROL_X, 128, 1200, 0, a);
  if (r == SEC_MUSICAS) {
    snprintf(contagem, sizeof contagem, i18n("%d álbuns"), 0);
    rolagemTexto(ROL_TXT(BODY_L), contagem, NV_C_GLASS_FG_66, ROL_X + ROL_W - 200, 128, 200, 0, a);
  }
  // O painel emoldurado x120 y200 w1680 h408.
  GfxRect painel = {ROL_X, 200, ROL_W, 408};
  rolagemCor(painel, NV_R_CONTAINER, NV_C_GLASS_TINTA, a);
  gfx_anel(painel, NV_R_CONTAINER / painel.h, 1, GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS), GFX_TOK_A(NV_C_GLASS_ROW_FOCUS) * a * .7f);
  float px = painel.x + 56, py = painel.y + 62;
  rolagemCor((GfxRect){px, py, 84, 84}, NV_R_PILL, NV_C_GLASS_CHIP, a);
  gfx_icone((GfxRect){px + 22, py + 22, 40, 40}, icone, GFX_TOK_RGB(NV_C_GLASS_FG_66), a);
  int carregando = rolagemCarregando(r);
  rolagemTexto(ROL_TXT(TITLE), carregando ? i18n("Carregando…") : vazio, NV_C_GLASS_FG, px, py + 118, painel.w - 112, 0, a);
  if (!carregando)
    rolagemTexto(ROL_TXT(BODY), explica, NV_C_GLASS_FG_66, px, py + 172, painel.w - 112, 0, a);
  dethero_dica(px, py + 244, i18n("Voltar"), DETHERO_TECLA_TEXTO, i18n("Título"), a);
  palcoSecoes(r, a);
}

// ==================== VITRINE (Fluxo 02, Lote 5 · pWA1G/L3G4Tb/eMZh8) ========
// O Showcase troca os chips de texto por cartões ricos com prévia (S-01) e
// abre cada seção como um espalhamento em tela cheia (S-02): migalha, pílulas
// de seções centradas no topo, a ficha à esquerda, a arte grande à direita e
// a tira de episódios da temporada na base.

static const char *vitrineIcone(int sec) {
  // pWA1G: clapperboard em Episodes, star DOURADA em Rating, users em Cast,
  // play em Trailers, message-square em Comments, quote em Quotes e
  // audio-lines de ACENTO em Music.
  switch (sec) {
    case SEC_EPISODIOS: return "aj_clapperboard";
    case SEC_NOTAS: return "aj_star";
    case SEC_ELENCO: return "aj_users";
    case SEC_TRAILERS: return "aj_play";
    case SEC_COMENTARIOS: return "aj_message-square";
    case SEC_FRASES: return "aj_quote";
    default: return "aj_audio-lines";
  }
}

static unsigned vitrineIconeCor(int sec) {
  if (sec == SEC_NOTAS) return NV_C_GOLD;
  if (sec == SEC_MUSICAS) return NV_C_ACCENT;
  return NV_C_GLASS_FG;
}

static const char *vitrinePreviaArte(int sec, const CatItem *ci) {
  if (!ci) return "";
  switch (sec) {
    case SEC_EPISODIOS: {
      int n = epVisiveis();
      if (n > 0) {
        const CatEp *ep = rolagemEp(0);
        if (ep && !epOculto(ep) && ep->thumb[0]) return ep->thumb;
      }
      return "";
    }
    case SEC_ELENCO:
      return ci->nElenco > 0 ? ci->elenco[0].foto : "";
    case SEC_TRAILERS:
      return extras_n_trailers() > 0 ? extras_trailer_miniatura(0) : "";
    case SEC_FRASES: {
      // A fala de quem abre a lista, quando o elenco tem o retrato.
      if (seriefrases_n() > 0 && ci->nElenco > 0) return ci->elenco[0].foto;
      return "";
    }
    default: return "";
  }
}

static void vitrineCartoes(float a) {
  // S-01/S-03: os 7 cartões ricos x96 y819 h147, passo de 248. O rótulo fica
  // na base do cartão; a prévia é arte, número, trecho ou contagem conforme
  // a seção — o chip de texto puro era o que separava a vitrine das Tabs.
  const CatItem *ci = cat_item(idx);
  const int n = N_ABAS_ROLAGEM - !ehSerie();
  // Ancorada na base da tela (1080 - 261 = y819 a 100%): a 130% a tela
  // virtual mede ~1477x831 e a fileira continua dentro dela. Quando a fileira
  // passa da largura, ela rola so o bastante para o cartao em foco caber com a
  // mesma margem direita da prancha (1920 - 1810 = 110); a 100% nao rola.
  float piso = dethero_piso() + 32.0f;
  float y = NV_TELA_H - 261.0f, passo = 248.0f, dx = 0.0f;
  if (y < piso) y = piso;
  if (y + 147.0f > NV_TELA_H - 16.0f) y = NV_TELA_H - 147.0f - 16.0f;
  { int cf = nivel && foco.fileira == SEC_ABAS_INFO ? foco.coluna : 0;
    float fim = 96.0f + cf * passo + 226.0f + 110.0f;
    float alvoDx = fim > NV_TELA_W ? fim - NV_TELA_W : 0.0f;
    // Foco vindo do ponteiro NAO desloca a fileira: o cartao hoverado esta,
    // por definicao, sob o cursor — mover a fileira troca o alvo do clique.
    // Fora da vitrine ou com foco de remoto, o acompanhamento e o de sempre.
    if (!(nivel && foco.fileira == SEC_ABAS_INFO && vitrinePtrFoco)) vitrineDx = alvoDx;
    dx = vitrineDx; }
  // S-03 (eMZh8): com o More visivel os cartoes seguem no quadro, mas a ilha
  // e quem recebe o ponteiro — o mesmo portao da barra de chips das Tabs.
  int alvos = !rolagemTransitando() && !detmais_cobre();
  for (int c = 0; c < n; c++) {
    int sec = rolagemSecaoDaAba(c);
    float x = 96.0f + c * passo - dx;
    GfxRect card = {x, y, 226, 147};
    float f = foco_vivo(&foco, SEC_ABAS_INFO * 1000 + c, nivel && !rolagemTransitando() && focus_indice(&foco, SEC_ABAS_INFO, c));
    brilhofoco(card, NV_R_CARD, 12, NV_BLUR_SURFACE, a * f);
    rolagemCor(card, NV_R_CARD, NV_C_GLASS_TINTA, a);
    if (f > 0) {
      float cr, cg, cb;
      ajustes_acento(&cr, &cg, &cb);
      gfx_cor(card, fminf(.5f, (float)NV_R_CARD / card.h), cr, cg, cb, a * f * .35f);
    }
    const char *arte = vitrinePreviaArte(sec, ci);
    GLuint tex = arte[0] ? tex_obter(arte) : 0;
    if (tex) {
      // pWA1G: a arte cobre o cartao inteiro em cover, escurecida para o
      // icone e o rotulo lerem — nao uma faixa lateral.
      GfxRecorteAnt clip = gfx_recorte_dentro(card.x, card.y, card.w, card.h);
      gfx_arte_cover(card, tex, tex_aspecto(arte), 0, 0, a);
      gfx_cor(card, NV_R_CARD, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a * .45f);
      gfx_recorte_voltar(clip);
    }
    // Music e o unico grande (42 x 42 em x16 y19); os demais 26 em x16 y18.
    if (sec == SEC_MUSICAS)
      gfx_icone((GfxRect){card.x + 16, card.y + 19, 42, 42}, vitrineIcone(sec), GFX_TOK_RGB(vitrineIconeCor(sec)), a);
    else
      gfx_icone((GfxRect){card.x + 16, card.y + 18, 26, 26}, vitrineIcone(sec), GFX_TOK_RGB(vitrineIconeCor(sec)), a);
    // O conteúdo rico de cada cartão, medido no spec (pWA1G).
    if (sec == SEC_NOTAS) {
      // "Nota do episódio": a nota do proximo a ver (o episodio em andamento
      // da ficha), grande — nao a da obra.
      float notaEp = 0.0f;
      { int n = epVisiveis();
        for (int i = 0; i < n && !notaEp; i++) {
          const CatEp *ep = rolagemEp(i);
          int bruta = notaEpVisivel(ep);
          if (ep && !epOculto(ep) && bruta > 0 && rolagemEpAtual(ci, ep)) notaEp = bruta / 10.0f;
        }
        for (int i = 0; i < n && !notaEp; i++) {
          const CatEp *ep = rolagemEp(i);
          int bruta = notaEpVisivel(ep);
          if (ep && !epOculto(ep) && bruta > 0) notaEp = bruta / 10.0f;
        }
        if (!n && !notaEp && ci && ci->nota > 0 &&
            (ajustes_nota_titulo(EX_IMDB) || ajustes_nota_titulo(EX_TMDB) ||
             ajustes_nota_titulo(EX_TRAKT)))
          notaEp = ci->nota / 10.0f; }
      if (notaEp > 0.0f) {
        char nota[16];
        snprintf(nota, sizeof nota, "%.1f", notaEp);
        rolagemTexto(TXT_TITULO3, nota, NV_C_GLASS_FG, card.x + 56, card.y + 10, 120, 0, a);
      }
    } else if (sec == SEC_COMENTARIOS && nCartoesCom() > 0) {
      // A prévia cita o primeiro comentário SEM spoiler — o cartão é vitrine,
      // nunca um vazamento (mesma regra do blur de episódios).
      int com = 0, totalCom = nCartoesCom();
      while (com < totalCom && extras_comentario_spoiler(0, com)) com++;
      if (com < totalCom) {
        char trecho[120];
        snprintf(trecho, sizeof trecho, "“%.88s…", extras_comentario_texto(com));
        rolagemBloco(ROL_TXT(CAPTION), trecho, NV_C_GLASS_FG_66, (GfxRect){card.x + 16, card.y + 50, card.w - 32, 0}, 20, 3, a);
      }
    } else if (sec == SEC_MUSICAS) {
      int nFaixas = secaoN(SEC_MUSICAS);
      if (nFaixas > 0) {
        char faixas[48];
        snprintf(faixas, sizeof faixas, i18n("%d faixas"), nFaixas);
        rolagemTexto(ROL_TXT(CAPTION), faixas, NV_C_GLASS_FG_66, card.x + 71, card.y + 29, card.w - 87, 0, a);
      }
    }
    rolagemTexto(ROL_TXT(BODY_L_STRONG), rolagemRotulo(sec), NV_C_GLASS_FG, card.x + 16, card.y + card.h - 36, card.w - 32, 0, a);
    if (alvos && card.x + card.w > 0.0f && card.x < NV_TELA_W) {
      float px0 = card.x < 0.0f ? 0.0f : card.x;
      float px1 = card.x + card.w > NV_TELA_W ? NV_TELA_W : card.x + card.w;
      if (px1 > px0)
        ponteiro_alvo(px0, card.y, px1 - px0, card.h, ponteiroDetalhe, NULL, SEC_ABAS_INFO, c);
    }
  }
}

static void vitrinePilulas(int atual, float a) {
  // As pílulas de seções centradas no topo do espalhamento (x497 y120 h56):
  // a em cena preenchida, as demais em vidro — navegação de SEC_ABAS_INFO.
  const int n = N_ABAS_ROLAGEM - !ehSerie();
  float largura[N_ABAS_ROLAGEM], total = 12 + (n - 1) * NV_SP_ICON_LABEL;
  for (int c = 0; c < n; c++) {
    largura[c] = txt_largura(ROL_TXT(LABEL), rolagemRotulo(rolagemSecaoDaAba(c))) + 2 * NV_SP_BLOCKS;
    total += largura[c];
  }
  float x = (NV_TELA_W - total) * .5f, y = 120.0f;
  rolagemCor((GfxRect){x, y, total, 56}, NV_R_PILL, NV_C_GLASS_SEG, a);
  x += 6;
  for (int c = 0; c < n; c++) {
    int sec = rolagemSecaoDaAba(c);
    GfxRect chip = {x, y + 4, largura[c], 48};
    if (sec == atual) {
      rolagemCor(chip, NV_R_PILL, NV_C_GLASS_SEG_ON, a);
      gfx_anel(chip, .5f, 1, GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS), GFX_TOK_A(NV_C_GLASS_ROW_FOCUS) * a * 2);
    }
    TxtLinha l = txt_linha_corta_bruta(ROL_TXT(LABEL), rolagemRotulo(sec), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, chip.w - 12);
    txt_desenhar_alpha(l, chip.x + (chip.w - l.w) / 2, chip.y + (chip.h - l.h) / 2,
                       a * (sec == atual ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_62)));
    if (!rolagemTransitando())
      ponteiro_alvo(chip.x, chip.y, chip.w, chip.h, ponteiroDetalhe, NULL, SEC_ABAS_INFO, c);
    x += chip.w + NV_SP_ICON_LABEL;
  }
}

static void vitrineEpisodios(const CatItem *ci, float a) {
  // L3G4Tb: o episódio a seguir abre em espalhamento — ficha à esquerda
  // (kicker, título grande, meta, sinopse), arte grande à direita com o véu
  // do restante e a barra de progresso, e a tira da temporada na base com o
  // foco no próximo a ver (anel de vidro + sombra, nunca o anel de acento).
  int n = epVisiveis();
  if (!ci || n <= 0) return;
  int c = nivel && foco.fileira == SEC_EPISODIOS ? foco.coluna : foco.colunaLembrada[SEC_EPISODIOS];
  c = (int)anim_clamp(c, 0, n - 1);
  const CatEp *ep = rolagemEp(c);
  if (!ep) return;

  palcoMigalha(ci, i18n("Episódios"), a);
  vitrinePilulas(SEC_EPISODIOS, a);

  // A arte grande 1024×426 em x800 y208, com o restante no véu e a barra.
  GfxRect arte = {800, 208, 1024, 426};
  { GLuint tex = epOculto(ep) ? 0 : (ep->thumb[0] ? tex_obter(ep->thumb) : 0);
    if (tex) {
      m6_sombra(arte, NV_R_CONTAINER, 1, a);
      gfx_arte_cover(arte, tex, tex_aspecto(ep->thumb), NV_R_CONTAINER, 0, a);
    } else rolagemCor(arte, NV_R_CONTAINER, NV_C_GLASS_CHIP, a); }
  if (rolagemEpAtual(ci, ep) && ci->restanteMin > 0) {
    char resto[48];
    snprintf(resto, sizeof resto, i18n("Faltam %d min"), ci->restanteMin);
    rolagemCor((GfxRect){arte.x, arte.y + arte.h - 78, arte.w, 78}, 0, NV_C_FLOW00_MEDIA_LABEL_SCRIM, a);
    rolagemTexto(ROL_TXT(BODY_L), resto, NV_C_GLASS_FG, arte.x + 32, arte.y + arte.h - 56, arte.w - 64, 0, a);
    GfxRect barra = {arte.x + 32, arte.y + arte.h - 22, arte.w - 64, 5};
    rolagemCor(barra, NV_R_PILL, NV_C_GLASS_FG_32, a);
    barra.w *= anim_clamp(ci->progresso / 100.f, 0, 1);
    rolagemCor(barra, NV_R_PILL, NV_C_ACCENT, a);
  }

  // A ficha à esquerda (x96 y259 w640).
  float fx = 96.0f, fy = 259.0f;
  { char kicker[160], caps[192];
    snprintf(kicker, sizeof kicker, i18n("Temporada %d / Episódio %d"), ep->temporada, ep->episodio);
    idioma_maiusc_em(ajustes_idioma(), caps, sizeof caps, kicker);
    rolagemTexto(ROL_TXT(LABEL_S), caps, NV_C_GLASS_FG_88, fx, fy, 640, 0, a);
    fy += 40; }
  rolagemTexto(TXT_TITULO1, rolagemEpNome(ep), NV_C_GLASS_FG, fx, fy, 640, 0, a);
  fy += 96;
  { char data[64], meta[224], resto[48] = "";
    rolagemDataEp(ep, data, sizeof data);
    if (rolagemEpAtual(ci, ep) && ci->restanteMin > 0)
      snprintf(resto, sizeof resto, i18n("Faltam %d min"), ci->restanteMin);
    epMeta(meta, sizeof meta, ep->duracao, data, resto);
    rolagemDesenhaMetaEp(ep, meta, fx, fy, 620.0f, 0, a);
    fy += 46; }
  if (!epOculto(ep) && ep->sinopse[0])
    rolagemBloco(ROL_TXT(BODY), ep->sinopse, NV_C_GLASS_FG_66, (GfxRect){fx, fy, 600, 0}, 27, 4, a);

  // A tira da temporada na base (y711, cartões 414×226, passo 438): até 4 à
  // vista centrados no foco; rótulo "Season N" acima.
  char temp[64];
  snprintf(temp, sizeof temp, i18n("Temporada %d"), ep->temporada);
  rolagemTexto(ROL_TXT(TITLE), temp, NV_C_GLASS_FG, 96, 656, 700, 0, a);
  int inicio = c - 1;
  if (inicio < 0) inicio = 0;
  if (inicio + 4 > n) inicio = n - 4;
  if (inicio < 0) inicio = 0;
  // A tira corre de baixo do foco; o cartao que passa da borda se apaga.
  static struct { float y, v; unsigned q; } tira;
  if (anim_politica_reduzida || anim_dt_quadro <= 0 || anim_quadro_id - tira.q > FOCO_VIVO_VAO) { tira.y = inicio; tira.v = 0; }
  else if (tira.q != anim_quadro_id) tira.y = anim_mola2(&tira.v, tira.y, (float)inicio, anim_dt_quadro, NV_MOLA2_SCROLL);
  tira.q = anim_quadro_id;
  const float aTira = a;
  for (int i = (int)tira.y; i < (int)tira.y + 5 && i < n; i++) {
    const CatEp *e = rolagemEp(i);
    if (!e) continue;
    float k = i - tira.y, x = 96.0f + k * 438.0f, f = foco_vivo(&tira, i, i == c);
    GfxRect box = {x, 711, 414, 226};
    a = aTira * (1 - anim_clamp(fmaxf(-k, k - 3) * 1.6f, 0, 1));
    if (a <= .002f) continue;
    if (f > 0) m6_sombra(box, NV_R_CARD, 1, a * f);
    if (i == c) { menuOrigem = box; menuOrigemCol = i; menuOrigemA = a; menuOrigemF = 0; }
    rolagemCartao(box, epOculto(e) ? "" : e->thumb, 0, a);
    // L3G4Tb: o foco aqui é o anel de vidro de 1 px com sombra — o anel de
    // acento da órbita é o que o spec proíbe nesta tira.
    if (f > 0) gfx_anel(box, NV_R_CARD / box.h, 1.5f, GFX_TOK_RGB(NV_C_GLASS_ROW_FOCUS), 4.0f * a * f * GFX_TOK_A(NV_C_GLASS_ROW_FOCUS));
    char nome[200];
    snprintf(nome, sizeof nome, i18n("E%d · %s"), e->episodio, rolagemEpNome(e));
    if (vistoep_estado(ci->imdb, e->temporada, e->episodio) == 1) {
      size_t len = strlen(nome);
      snprintf(nome + len, sizeof nome - len, " · %s", i18n("Assistido"));
    }
    rolagemCor((GfxRect){box.x, box.y + box.h - 52, box.w, 52}, NV_R_CARD, NV_C_FLOW00_MEDIA_LABEL_SCRIM, a);
    rolagemTexto(ROL_TXT(CAPTION_STRONG), nome, NV_C_GLASS_FG, box.x + 14, box.y + box.h - 38, box.w - 28, 0, a);
    if (!rolagemTransitando())
      ponteiro_alvo(box.x, box.y, box.w, box.h, ponteiroDetalhe, NULL, SEC_EPISODIOS, i);
  }
  a = aTira;

  // As dicas da base (y1000): seções, episódios, OK e a temporada seguinte.
  float x = NV_TELA_W * .5f - 420.0f, y = 1000.0f;
  x += dethero_dica(x, y, "▲", DETHERO_TECLA_TEXTO, i18n("Seções"), a) + NV_SP_BLOCKS;
  x += dethero_dica(x, y, NULL, DETHERO_SETAS_LADO, i18n("Episódios"), a) + NV_SP_BLOCKS;
  x += dethero_dica(x, y, "OK", DETHERO_TECLA_TEXTO, rolagemEpAtual(ci, ep) ? i18n("Retomar") : i18n("Reproduzir"), a) + NV_SP_BLOCKS;
  if (temporada - 1 >= 0) {
    char anteriorS[64];
    snprintf(anteriorS, sizeof anteriorS, i18n("Temporada %d"), temporadaEm(temporada - 1));
    dethero_dica(x, y, "▼", DETHERO_TECLA_TEXTO, anteriorS, a);
  }
}

static int desenhaRolagem_(int r, float a);
// A seta que bateu no fim faz a secao em cena ceder (so ela, para os lados) e a
// pagina ceder na vertical.
static int desenhaRolagem(int r, float a) {
  const GfxTransforma antes = gfx_transforma_ler();
  const float dx = nivel && r == foco.fileira ? orbBordaX.x : 0;
  if (dx != 0 || orbBordaY.x != 0) gfx_transformar_sobre(0, 0, 1, dx, orbBordaY.x);
  int feito = desenhaRolagem_(r, a);
  gfx_transforma_por(antes);
  return feito;
}
static int desenhaRolagem_(int r, float a) {
  const CatItem *ci = cat_item(idx);
  if (!ci || r==SEC_TEMPORADAS) return 1;
  // PALCO (D-02/D-05): uma seção por tela cheia. A em cena é a do foco; as
  // demais nem existem no quadro. Episodes vira o protagonista com vizinhos
  // e prateleira; uma aba vazia abre o painel emoldurado — nunca a barra de
  // abas no topo, que é pele das Tabs.
  // O fundo do palco e da vitrine é o $bg-neutral com o brilho difuso da
  // arte — a foto legível por trás (o resto do véu de 65%) era o que
  // separava a captura da prancha em todos os D/S.
  if ((estiloPalco() || estiloVitrine()) && nivel >= 1 && r == SEC_EPISODIOS)
    gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), .82f * a);
  if (estiloPalco()) {
    // A seção em cena é a do foco — ou a da aba aberta, ou a do chip em que a
    // pessoa está na linha de seções. Tudo o mais sai do quadro.
    int alvoSec = palcoSecaoEmCena();
    if (alvoSec >= 0) {
      if (alvoSec == SEC_EPISODIOS && secaoPresente(SEC_EPISODIOS)) {
        if (r == SEC_EPISODIOS) { palcoEpisodios(ci, a); return 1; }
        return 1;
      }
      if (!secaoPresente(alvoSec)) {
        if (r == SEC_ABAS_INFO) palcoVazio(alvoSec, ci, a);
        return 1;
      }
      // Seção com conteúdo que não é Episodes: o desenho genérico da órbita
      // vale como base — mas só para a seção em cena, nunca empilhada.
      if (r != alvoSec) return 1;
      // Com o foco no seletor, ele segue na base do palco (a seção em cena
      // no peso forte), como em Episodes e no palco vazio.
      if (foco.fileira == SEC_ABAS_INFO) palcoSecoes(alvoSec, a);
    }
  }
  float y=topoSec[r]-scrollY;
  if (anim_politica_reduzida) a*=pg;
  int n = r == SEC_NOTAS ? rolagemNotasBase() : secaoN(r);
  // VITRINE (L3G4Tb): Episodes abre o espalhamento em tela cheia — ficha,
  // arte grande e a tira da temporada. Só a seção do foco existe no quadro.
  if (estiloVitrine() && nivel >= 1 && foco.fileira == SEC_EPISODIOS &&
      rolagemAba < 0 && secaoPresente(SEC_EPISODIOS)) {
    if (r == SEC_EPISODIOS) vitrineEpisodios(ci, a);
    return 1;
  }
  if (r==SEC_ABAS_INFO && rolagemAba>=0) {
    int destino=rolagemSecaoDaAba(foco.coluna);
    rolagemAbas(y+140,a);
    if (!secaoPresente(destino)) rolagemVazio(destino,ci,y,a);
    else rolagemTexto(ROL_TXT(TITLE),rolagemRotulo(destino),NV_C_GLASS_FG,ROL_X,y+690,ROL_W,1,a);
    return 1;
  }
  if (!secaoPresente(r)) return 1;
  char s[240], caps[240];
  const int *ordem=ordemSecoes();
  for (int o=0, passou=0; o<N_ORDEM; o++) {
    if (ordem[o]==r) { passou=1; continue; }
    if (passou && secaoPresente(ordem[o]) && y+1015<=NV_TELA_H-NV_SP_TV_SAFE) {
      // No palco com o foco no seletor de secoes, a base e dele: a dica de
      // proxima secao sairia por cima dos chips.
      int seletorPalco=estiloPalco() && nivel && foco.fileira==SEC_ABAS_INFO;
      if (!seletorPalco && (r!=SEC_PROGTEMP || !ajustes_detalhe_progresso_trilha())) {
        const char *prox=r==SEC_PROGTEMP && ordem[o]==SEC_NOTAS ? i18n("Avaliações") : rolagemRotulo(ordem[o]);
        snprintf(s,sizeof s,i18n("↓ A seguir · %s"),prox);
        rolagemTexto(ROL_TXT(CAPTION_STRONG),s,NV_C_GLASS_FG_62,ROL_X,y+992,ROL_W,0,a);
      }
      break;
    }
  }
  if (r==SEC_NOTAS && secaoN(SEC_NUMEROS) > 0) {
    int col=nivel && foco.fileira==r ? foco.coluna : foco.colunaLembrada[r];
    if (col>=n) {
      rolagemNumeros(y,col-n,n,a);
      return 1;
    }
    const char *numeros=i18n("Números da temporada");
    float tw=fminf(600,txt_largura(ROL_TXT(CAPTION_STRONG),numeros)+2);
    if (y+1015<=NV_TELA_H-NV_SP_TV_SAFE && y+978>=NV_SP_TV_SAFE) {
      float x=ROL_X+ROL_W-tw;
      rolagemTexto(ROL_TXT(CAPTION_STRONG),numeros,NV_C_GLASS_FG_66,x,y+992,tw,0,a);
      if (!rolagemTransitando())
        ponteiro_alvo(x-NV_SP_BLOCKS,y+978,tw+NV_SP_BLOCKS,48,ponteiroDetalhe,ponteiroDetalhe,SEC_NOTAS,n);
    }
  }
  if (r==SEC_ABAS_INFO) snprintf(s,sizeof s,i18n("Sobre %s"),ci->titulo);
  else if (r==SEC_NOTAS && rolagemTemNotasEp() && secaoN(SEC_EPISODIOS)) {
    int pico, media=rolagemMediaNotas(n,&pico);
    char temp[64]; snprintf(temp,sizeof temp,i18n("Temporada %d"),temporadaEm(temporada));
    if (media) {
      char nota[32], resumo[100];
      badge_nota_texto(nota,sizeof nota,media);
      snprintf(resumo,sizeof resumo,i18n("%s · média %s"),temp,nota);
      epMeta(s,sizeof s,i18n("Avaliações"),resumo,NULL);
    } else epMeta(s,sizeof s,i18n("Avaliações"),temp,NULL);
  } else if (r==SEC_NOTAS) snprintf(s,sizeof s,"%s",i18n("Avaliações"));
  else if (r==SEC_PROGTEMP) {
    const TgDados *d=tgraf_dados(idx);
    if (ajustes_detalhe_progresso_trilha()) {
      char temp[64]; snprintf(temp,sizeof temp,i18n("Temporada %d"),temporadaEm(temporada));
      snprintf(s,sizeof s,"%s · %s · %s",rolagemRotulo(r),temp,i18n("Trilha"));
    } else if (d->sabe) {
      char vistos[100]; snprintf(vistos,sizeof vistos,i18n("%d de %d assistidos"),d->vistos,d->total);
      epMeta(s,sizeof s,rolagemRotulo(r),vistos,NULL);
    }
    else snprintf(s,sizeof s,"%s",rolagemRotulo(r));
  } else if (r==SEC_COMENTARIOS) {
    char total[92]; snprintf(total,sizeof total,i18n("%d comentários"),nCartoesCom());
    epMeta(s,sizeof s,rolagemRotulo(r),total,NULL);
  } else if (r==SEC_MUSICAS) {
    char total[92]; snprintf(total,sizeof total,i18n("%d faixas"),n);
    epMeta(s,sizeof s,rolagemRotulo(r),total,NULL);
  } else if (n>1) snprintf(s,sizeof s,"%s · %d",rolagemRotulo(r),n);
  else snprintf(s,sizeof s,"%s",rolagemRotulo(r));
  idioma_maiusc_em(ajustes_idioma(),caps,sizeof caps,s);
  rolagemTexto(ROL_TXT(CAPTION_STRONG),caps,NV_C_GLASS_FG_66,ROL_X,y+150,ROL_W,0,a);
#ifdef NV_TOUCH_UI
  if (n>1 && r!=SEC_ABAS_INFO && r!=SEC_PROGTEMP) {
    float top=fmaxf(0,y+246), bottom=fminf(NV_TELA_H,y+720);
    toquerol_vincular(&toqueSec[r],(GfxRect){0,top,NV_TELA_W,fmaxf(0,bottom-top)},gfx_escala(),
                     0,(n-1)*ROL_PASSO,0,&scrollSec[r]);
  }
#endif
  switch (r) {
    case SEC_ABAS_INFO: rolagemAbas(y+224,a); rolagemSobre(ci,y,a); return 1;
    case SEC_EPISODIOS: rolagemTemporadas(y+224,a); break;
    case SEC_PROGTEMP: rolagemProgresso(y,a,ci); return 1;
    case SEC_NOTAS:
      if (!rolagemTemNotasEp() || !secaoN(SEC_EPISODIOS)) {
        desenhaNotasTiles(NV_DETP_X,y+236,a);
        for (int i=0;i<n;i++) ponteiro_alvo(NV_DETP_X+notaX(i),y+236+notaY(i),notaLargura(i),notaAlturaCel(i),ponteiroDetalhe,NULL,r,i);
        return 1;
      }
      break;
    case SEC_ELENCO: case SEC_TRAILERS: case SEC_MUSICAS: case SEC_COMENTARIOS: case SEC_FRASES: break;
    default: {
      // Other data-bearing C sections keep their existing content and actions.
      return 0;
    }
  }
  rolagemOrbit(r,ci,y,a);
  return 1;
}

#ifdef NV_SHOT_HOOKS
int detail_shot_aba_vazia(void) {
  if (!aberto || saindo || rolagemAba<0 || !nivel || foco.fileira!=SEC_ABAS_INFO) return 0;
  int r=rolagemSecaoDaAba(foco.coluna);
  return secaoPresente(r) ? 0 : rolagemCarregando(r) ? -1 : 1;
}

static void rolagemMedirFoco(char *dst, size_t n) {
  int r=foco.fileira, c=foco.coluna;
  const CatItem *ci=cat_item(idx);
  if (r==SEC_ABAS_INFO) snprintf(dst,n,"%s",rolagemRotulo(rolagemSecaoDaAba(c)));
  else if (r==SEC_NOTAS && rolagemReacao>=0 && rolagemReacaoValida(c)) snprintf(dst,n,"%s",rolagemReacaoRotulo(rolagemReacao));
  else if (r==SEC_NOTAS && rolagemColunaNumeros(c)>=0) {
    SaBloco b=dadosNumeros(rolagemColunaNumeros(c));
    char ep[32]; snprintf(ep,sizeof ep,i18n("T%d E%d"),b.temporada,b.selEp);
    snprintf(dst,n,"%s · %s",rolagemRotulo(SEC_NUMEROS),ep);
  } else if (r==SEC_EPISODIOS || r==SEC_PROGTEMP || (r==SEC_NOTAS && rolagemTemNotasEp())) {
    const CatEp *ep=rolagemEp(c);
    if (ep) rolagemIdEp(dst,n,ep);
  } else if (r==SEC_TEMPORADAS) {
    // A pilula da temporada (E-01/E-05): "Season 2" no locale da captura. A
    // coluna 0 e o aleatorio da temporada; as demais contam pela pilula.
    if (c > 0 && c <= nTemporadasReais()) snprintf(dst,n,i18n("Temporada %d"),temporadaEm(posTemp(c)));
    else snprintf(dst,n,"%s",rolagemRotulo(r));
  } else if (r==SEC_ELENCO && ci && c<ci->nElenco) snprintf(dst,n,"%s",ci->elenco[c].nome);
  else if (r==SEC_TRAILERS) snprintf(dst,n,"%s",extras_trailer_nome(c));
  else if (r==SEC_COMENTARIOS && c<nCartoesCom()) snprintf(dst,n,"%s",extras_comentario_usuario(c));
  else if (r==SEC_FRASES) snprintf(dst,n,"%s",seriefrases_quem(c));
  else if (r==SEC_MUSICAS) {
    static MusAlbum mus;
    if (musEstadoAtual(&mus)==MUS_PRONTO && c<mus.n) snprintf(dst,n,"%s",mus.faixa[c].titulo);
  } else snprintf(dst,n,"%s",rolagemRotulo(r));
}
#endif
