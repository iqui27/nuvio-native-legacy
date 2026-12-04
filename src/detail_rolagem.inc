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
  TxtLinha l = txt_linha_bruta(estilo, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float w = l.w + NV_SP_BLOCKS;
  GfxRect r = {x,y,w,h};
  rolagemCor(r, NV_R_PILL, escolhida ? NV_C_GLASS_SEG_ON : NV_C_GLASS_SEG, a);
  if (focada) {
    float cr,cg,cb;
    ajustes_acento(&cr,&cg,&cb);
    gfx_cor(r,.5f,cr,cg,cb,a);
  }
  txt_desenhar_alpha(l, x + (w-l.w)*.5f, y + (h-l.h)*.5f, a*(focada || escolhida ? 1 : .72f));
  if (secao >= 0 && !rolagemTransitando()) ponteiro_alvo(x,y,w,h,ponteiroDetalhe,NULL,secao,c);
  return w + NV_SP_ICON_LABEL;
}

static void rolagemPosicao(int c, int n, float y, float a) {
  int inicio = c > 16 ? c - 16 : 0, fim = n < inicio + 18 ? n : inicio + 18;
  float x = NV_TELA_W*.5f - ((fim-inicio)*17 + 20)*.5f;
  for (int i=inicio; i<fim; i++) {
    float w = i == c ? 26 : 7;
    rolagemCor((GfxRect){x,y,w,7},NV_R_PILL,i == c ? NV_C_GLASS_FG : NV_C_GLASS_FG_32,a);
    x += w + NV_SP_FLOW00_CAPTION;
  }
}

static const CatEp *rolagemEp(int c) { return cat_episodio(idx, epAbsoluto(c)); }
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

static void rolagemTemporadas(float y, float a) {
  const TgDados *d = tgraf_dados(idx);
  float x = ROL_X;
  for (int c=0; c<nTemporadasReais() && x < NV_TELA_W-210; c++) {
    char s[96];
    int numero = temporadaEm(c), k = tgraf_coluna(d, numero), coluna = colTemp(c);
    snprintf(s, sizeof s, i18n("Temporada %d"), numero);
    size_t len = strlen(s);
    if (k >= 0 && d->sabe) snprintf(s+len, sizeof s-len, " · %d/%d", d->t[k].vistos, d->t[k].total);
    x += rolagemPilula(s, x, y, 56, c == temporada,
                      nivel && focus_indice(&foco, SEC_TEMPORADAS, coluna), SEC_TEMPORADAS, coluna, a);
  }
}

static float rolagemSubida(void) {
  if (!rolagemTransitando()) return 0;
  return 267 * (rolagemEntrada <= .65f ? rolagemEntrada/.65f : (1-rolagemEntrada)/.35f);
}

static void rolagemVeus(float s) {
  float sobe = rolagemSubida();
  if (sobe > 0) gfx_transformar(0,0,1,0,-sobe);
  dethero_veus(s);
  if (sobe > 0) gfx_sem_transformar();
  if (rolagemTransitando()) {
    static const float paradas[] = {0,.19f,.43f,.83f};
    static const unsigned cores[] = {NV_C_FLOW00_HERO_SCRIM_OPEN,NV_C_FLOW00_HERO_SCRIM_65,NV_C_FLOW00_HERO_SCRIM_95,NV_C_BG_NEUTRAL};
    gfx_degrade((GfxRect){0,360-sobe,NV_TELA_W,NV_TELA_H-360+sobe},0,0,4,paradas,cores);
  } else if (pg > .005f) {
    rolagemCor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_FLOW00_HERO_SCRIM_65,s*pg);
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

static void rolagemAbas(float y, float a) {
  const int n=N_ABAS_ROLAGEM-!ehSerie();
  float largura[N_ABAS_ROLAGEM], total=12+(n-1)*NV_SP_ICON_LABEL;
  for (int c=0; c<n; c++) {
    largura[c]=txt_largura(ROL_TXT(LABEL),rolagemRotulo(rolagemSecaoDaAba(c)))+2*NV_SP_BLOCKS;
    total+=largura[c];
  }
  float escala=fminf(1,ROL_W/total);
  rolagemCor((GfxRect){ROL_X,y,total*escala,68},NV_R_PILL,NV_C_GLASS_SEG,a);
  float x=ROL_X+6;
  for (int c=0;c<n;c++) {
    int f=nivel && !rolagemTransitando() && focus_indice(&foco,SEC_ABAS_INFO,c);
    GfxRect chip={x,y+6,largura[c]*escala,56};
    if (f) {
      float cr,cg,cb; ajustes_acento(&cr,&cg,&cb);
      gfx_sombra_caixa(chip,chip.h/2,0,12,NV_BLUR_SURFACE,NV_C_ACCENT_GLOW);
      gfx_cor(chip,.5f,cr,cg,cb,a);
    }
    TxtEstilo estilo=f ? txt_papel(NV_TXT_LABEL_SIZE,NV_TXT_LABEL_S_WEIGHT) : ROL_TXT(LABEL);
    const char *s=rolagemRotulo(rolagemSecaoDaAba(c));
    TxtLinha l=txt_linha_corta_bruta(estilo,s,GFX_TOK_BYTES(NV_C_GLASS_FG),255,chip.w-12);
    txt_desenhar_alpha(l,chip.x+(chip.w-l.w)/2,chip.y+(chip.h-l.h)/2,a*(f ? 1 : GFX_TOK_A(NV_C_GLASS_FG_62)));
    if (!rolagemTransitando()) ponteiro_alvo(chip.x,chip.y,chip.w,chip.h,ponteiroDetalhe,NULL,SEC_ABAS_INFO,c);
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
      titulo = i18n("Ainda não há músicas para %s"); texto = ""; icone = "aj_music"; break;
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
  GfxRect caixa = {ROL_X,y+340,1100,310};
  rolagemCor(caixa,NV_R_CONTAINER,NV_C_GLASS_TINTA,a);
  rolagemTexto(ROL_TXT(TITLE),ci->titulo,NV_C_GLASS_FG,caixa.x+40,caixa.y+36,1020,0,a);
  char meta[320], elenco[540] = "";
  if (ehSerie()) snprintf(meta,sizeof meta,i18n("%s · %d temporadas · %d episódios"),
                           ci->genero,ci->nTemporadas,cat_n_episodios(idx));
  else snprintf(meta,sizeof meta,"%s · %s",ci->genero,ci->meta);
  rolagemTexto(ROL_TXT(BODY),meta,NV_C_GLASS_FG_88,caixa.x+40,caixa.y+82,1020,0,a);
  size_t usado = 0;
  for (int i=0; i<ci->nElenco && usado<sizeof elenco-1; i++) {
    snprintf(elenco+usado,sizeof elenco-usado,"%s%s",i ? ", " : "",ci->elenco[i].nome);
    usado = strlen(elenco);
  }
  static MusAlbum mus;
  const char *rotulos[] = { "Direção", "Elenco", "Música de" };
  const char *valores[] = { ci->direcao, elenco, musEstadoAtual(&mus) == MUS_PRONTO ? mus.artista : "" };
  float linha = caixa.y+134;
  for (int i=0; i<3; i++) if (valores[i][0]) {
    rolagemTexto(ROL_TXT(BODY),i18n(rotulos[i]),NV_C_GLASS_FG_66,caixa.x+40,linha,186,0,a);
    rolagemTexto(ROL_TXT(BODY),valores[i],NV_C_GLASS_FG,caixa.x+230,linha,840,0,a);
    linha += 42;
  }
  float x = ROL_X;
  x += dethero_dica(x,y+700,"",DETHERO_SETAS_LADO,i18n("Navegar"),a);
  x += dethero_dica(x,y+700,"OK",DETHERO_TECLA_TEXTO,i18n("Abrir"),a);
  dethero_dica(x,y+700,i18n("Voltar"),DETHERO_TECLA_TEXTO,i18n("Voltar ao topo"),a);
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
      passo=555; w=419+221*fmaxf(0,1-d); h=w*9/16;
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
  if (c<0 || c>=album.n) return;
  ponteiroDetalhe(SEC_MUSICAS,c);
  (void)musicaui_previa_faixa(&album,ci->imdb,musTemp(),c);
}

static void rolagemReacaoFocar(int c,int acao) {
  (void)acao;
  ponteiroDetalhe(SEC_NOTAS,c);
}

static void rolagemReacaoAtivar(int c,int acao) {
  if (!aberto || saindo || !nivel || foco.fileira!=SEC_NOTAS || foco.coluna!=c) return;
  const CatItem *ci=cat_item(idx);
  const CatEp *ep=rolagemEp(c);
  if (!ci || !ci->imdb[0] || !ep) return;
  if (acao==DETHERO_NOTA_SINO) agenda_alternar_lembrete(ci->imdb);
  else if (acao>=0 && acao<DETHERO_NOTA_SINO) {
    char chave[96];
    snprintf(chave,sizeof chave,"%s:%d:%d",ci->imdb,ep->temporada,ep->episodio);
    reacao_nota_definir(chave,dethero_nota_valor(acao));
  }
}

static void rolagemReacoes(const CatItem *ci,const CatEp *ep,int c,float y,float a) {
  static const char *const nomes[]={"Amei","Curti","Não é para mim"};
  static const char *const icones[]={"aj_heart","aj_thumbs-up","aj_thumbs-down","aj_bell"};
  float w[DETHERO_NOTA_N], total=0;
  char chave[96];
  snprintf(chave,sizeof chave,"%s:%d:%d",ci->imdb,ep->temporada,ep->episodio);
  const int nota=reacao_nota(chave);
  for (int i=0;i<DETHERO_NOTA_N;i++) {
    const char *s=i==DETHERO_NOTA_SINO ? "" : i18n(nomes[i]);
    w[i]=i==DETHERO_NOTA_SINO ? 62 : dethero_pilula((GfxRect){0},icones[i],s,0,0);
    total+=w[i]+NV_SP_ICON_LABEL;
  }
  float x=(NV_TELA_W-total+NV_SP_ICON_LABEL)*.5f;
  for (int i=0;i<DETHERO_NOTA_N;i++) {
    const char *s=i==DETHERO_NOTA_SINO ? "" : i18n(nomes[i]);
    int marcado=i==DETHERO_NOTA_SINO ? agenda_lembrete(ci->imdb) : nota>0 && dethero_nota_item(nota)==i;
    GfxRect alvo={x,y,w[i],62};
    if (i==DETHERO_NOTA_SINO) {
      rolagemCor(alvo,NV_R_PILL,NV_C_GLASS_CHIP,a);
      gfx_icone((GfxRect){x+19,y+19,24,24},icones[i],GFX_TOK_RGB(NV_C_GLASS_FG),a*(marcado ? 1 : .65f));
    } else dethero_pilula(alvo,icones[i],s,marcado ? 1 : 0,a);
    ponteiro_alvo(x,y,w[i],alvo.h,rolagemReacaoFocar,rolagemReacaoAtivar,c,i);
    x+=w[i]+NV_SP_ICON_LABEL;
  }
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

static void rolagemOrbit(int r, const CatItem *ci, float y, float a) {
  static MusAlbum mus;
  const int n = r == SEC_NOTAS ? rolagemNotasBase() : secaoN(r);
  int c = nivel && foco.fileira == r ? foco.coluna : foco.colunaLembrada[r];
  c = (int)anim_clamp(c,0,n-1);
  float centro = anim_clamp(scrollSec[r]/ROL_PASSO,0,n-1);
  if (r == SEC_MUSICAS && musEstadoAtual(&mus) != MUS_PRONTO) return;
  int tocando = r == SEC_MUSICAS && musicaui_previa_em_curso(ci->imdb,musTemp(),c);
  char meta[256], id[24], titulo[300];
  for (int lado=2; lado>=0; lado--) for (int i=(int)centro-3; i<=(int)centro+3; i++) {
    if (i<0 || i>=n || (i == c ? lado != 0 : lado != (fabsf(i-centro) > 1.5f ? 2 : 1))) continue;
    float f = i == c && secaoAlvo(r) ? animFoco[r][i] : 0;
    float alpha = a*(lado == 2 ? .47f : lado == 1 ? .76f : 1);
    GfxRect box = rolagemRect(r,y,i-centro,f);
    if (box.x+box.w<0 || box.x>NV_TELA_W || box.y+box.h<0 || box.y>NV_TELA_H) continue;
    const CatEp *ep = r == SEC_EPISODIOS || r == SEC_NOTAS ? rolagemEp(i) : NULL;
    const char *url = "", *nome = "", *sub = "";
    if (ep) { url = epOculto(ep) ? "" : ep->thumb; nome = rolagemEpNome(ep); }
    if (r == SEC_ELENCO && i < ci->nElenco) {
      url = ci->elenco[i].foto; nome = ci->elenco[i].nome; sub = ci->elenco[i].papel;
    } else if (r == SEC_TRAILERS) {
      url = extras_trailer_miniatura(i); nome = extras_trailer_nome(i);
    } else if (r == SEC_MUSICAS && i < mus.n) {
      url = mus.faixa[i].arte[0] ? mus.faixa[i].arte : mus.capa;
      nome = mus.faixa[i].titulo; sub = mus.faixa[i].artista;
    }
    if (r != SEC_FRASES) rolagemCartao(box,url,f,alpha);
    if (!rolagemTransitando() && box.x >= 0 && box.x+box.w <= NV_TELA_W)
      ponteiro_alvo(box.x,box.y,box.w,box.h,ponteiroDetalhe,NULL,r,i);
    if (i == c && r == SEC_EPISODIOS) {
      menuOrigem=box; menuOrigemCol=i; menuOrigemA=a; menuOrigemF=f;
    }
    if (i == c && r == SEC_MUSICAS) musicaOrigem = box;
    if (!rolagemMostraRotulo(box) || (!rolagemTransitando() && fabsf(i-centro)>1.7f && r!=SEC_ELENCO && r!=SEC_MUSICAS)) continue;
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
      int nota = extras_comentario_nota(i);
      if (nota>0) {
        snprintf(meta,sizeof meta,"%d/10",nota);
        rolagemTexto(ROL_TXT(CAPTION_STRONG),meta,NV_C_GLASS_FG_88,box.x+box.w-105,box.y+35,73,1,alpha);
      }
      if (comOculto(i)) {
        GfxRect protegido={box.x+38,box.y+101,box.w-76,102};
        rolagemCor(protegido,NV_R_CARD,NV_C_GLASS_CHIP,alpha);
        gfx_icone((GfxRect){protegido.x+14,protegido.y+15,22,22},"aj_lock",GFX_TOK_RGB(NV_C_GLASS_FG_88),alpha);
        rolagemTexto(ROL_TXT(CAPTION_STRONG),i18n("Contém spoiler"),NV_C_GLASS_FG,protegido.x+46,protegido.y+16,protegido.w-58,0,alpha);
        rolagemTexto(ROL_TXT(CAPTION),i18n("OK para ler"),NV_C_GLASS_FG_66,protegido.x+14,protegido.y+54,protegido.w-28,0,alpha);
      } else rolagemBloco(i == c ? ROL_TXT(TITLE) : ROL_TXT(BODY_L),extras_comentario_texto(i),NV_C_GLASS_FG,
                          (GfxRect){box.x+44,box.y+108,box.w-88,0},36,i == c ? 4 : 3,alpha);
      snprintf(meta,sizeof meta,i18n("%d curtidas"),extras_comentario_curtidas(i));
      rolagemTexto(ROL_TXT(CAPTION),meta,NV_C_GLASS_FG_62,box.x+44,box.y+box.h-47,box.w-88,0,alpha);
    } else if (r == SEC_FRASES) {
      snprintf(titulo,sizeof titulo,"“%s”",seriefrases_texto(i));
      float ladoFoto=i==c ? 96 : 48;
      float x=i==c ? box.x+(box.w-ladoFoto)*.5f : box.x+20;
      int retrato=rolagemRetratoDaFrase(ci,i,(GfxRect){x,box.y,ladoFoto,ladoFoto},alpha);
      quoteCredit(i,meta,sizeof meta);
      if (i==c) {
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
      if (i == c) {
        if (tocando) rolagemPilula(i18n("Tocando"),box.x+15,box.y+14,36,0,1,-1,0,a);
        continue;
      }
      rolagemTexto(ROL_TXT(CAPTION_STRONG),nome,NV_C_GLASS_FG,box.x,box.y+box.h+8,box.w,1,alpha);
      rolagemTexto(ROL_TXT(CAPTION),sub,NV_C_GLASS_FG_66,box.x,box.y+box.h+32,box.w,1,alpha);
    } else {
      GfxRect rodape = {box.x,box.y+box.h-58,box.w,58};
      rolagemCor(rodape,NV_R_CARD,NV_C_FLOW00_MEDIA_LABEL_SCRIM,alpha);
      if (r==SEC_NOTAS && i==c && ep && rolagemNota(i)) {
        int nota=rolagemNota(i);
        snprintf(meta,sizeof meta,"%.1f / 10",nota/10.f);
        rolagemTexto(ROL_TXT(HERO),meta,NV_C_GLASS_FG,box.x+32,box.y+box.h-116,box.w-64,0,alpha);
        if (ep->notaImdb) rolagemTexto(ROL_TXT(CAPTION_STRONG),"IMDb",NV_C_STATUS_YELLOW,box.x+38,box.y+box.h-47,150,0,alpha);
        continue;
      }
      if (r==SEC_TRAILERS && i==c) {
        float cx=box.x+box.w*.5f, cy=box.y+box.h*.5f;
        rolagemCor((GfxRect){cx-32,cy-32,64,64},NV_R_PILL,NV_C_GLASS_ISLAND,alpha);
        gfx_rect((GfxRect){cx-14,cy-14,28,28},0,GFX_PLAY,0,0,0,0,GFX_TOK_RGB(NV_C_GLASS_FG),alpha);
      }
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
  if (rolagemTransitando() || y+685 > NV_TELA_H-NV_SP_TV_SAFE) return;
  float cx = NV_TELA_W*.5f-480, ficha = y+730;
  const char *nome = "", *sub = "", *corpo = "";
  meta[0]=0;
  if (r == SEC_EPISODIOS || r == SEC_NOTAS) {
    const CatEp *ep = rolagemEp(c);
    if (!ep) return;
    rolagemIdEp(id,sizeof id,ep);
    if (r == SEC_EPISODIOS) {
      ficha = y+680; nome = rolagemEpNome(ep); corpo = epOculto(ep) ? "" : ep->sinopse;
      if (rolagemEpAtual(ci,ep)) {
        size_t len=strlen(id);
        snprintf(id+len,sizeof id-len," · %s",i18n("Em andamento"));
      }
      char resto[48]="", data[64];
      if (rolagemEpAtual(ci,ep) && ci->restanteMin>0) snprintf(resto,sizeof resto,i18n("Faltam %d min"),ci->restanteMin);
      rolagemDataEp(ep,data,sizeof data);
      epMeta(meta,sizeof meta,ep->duracao,data,resto);
      if (ep->notaImdb>0) {
        char nota[32]; badge_nota_texto(nota,sizeof nota,ep->notaImdb);
        size_t len=strlen(meta);
        snprintf(meta+len,sizeof meta-len,"%sIMDb %s",len ? " · " : "",nota);
      }
      sub=meta;
    } else {
      nome = i18n("Como foi o episódio de hoje?");
      sub = "";
      rolagemReacoes(ci,ep,c,y+814,a);
    }
    rolagemTexto(ROL_TXT(LABEL_S),id,NV_C_ACCENT,cx,ficha,960,1,a);
    ficha += 34;
  } else if (r == SEC_ELENCO && c < ci->nElenco) {
    nome = ci->elenco[c].nome; sub=ci->elenco[c].papel;
    corpo=i18n("OK para abrir a filmografia");
  } else if (r == SEC_TRAILERS) {
    nome=extras_trailer_nome(c); sub=i18n("OK abre no player, com som");
  } else if (r == SEC_MUSICAS && c < mus.n) {
    ficha = y+650;
    snprintf(meta,sizeof meta,i18n("%s · faixa %d de %d"),i18n(tocando ? "Tocando" : "Músicas"),c+1,n);
    rolagemTexto(ROL_TXT(LABEL_S),meta,NV_C_ACCENT,cx,ficha,960,1,a);
    ficha += 36;
    nome=mus.faixa[c].titulo; sub=mus.faixa[c].artista;
    float p = tocando ? anim_clamp((float)(video_pos()/30),0,1) : 0;
    GfxRect barra={cx+120,y+792,720,4};
    rolagemCor(barra,NV_R_PILL,NV_C_GLASS_FG_32,a);
    if (p>0) { barra.w *= p; rolagemCor(barra,NV_R_PILL,NV_C_ACCENT,a); }
    if (tocando) {
      int tempo=(int)fmax(0,video_pos());
      char mmss[32]; snprintf(mmss,sizeof mmss,"%d:%02d",tempo/60,tempo%60);
      rolagemTexto(ROL_TXT(CAPTION),mmss,NV_C_GLASS_FG_88,cx+48,y+784,65,1,a);
      rolagemTexto(ROL_TXT(CAPTION),"0:30",NV_C_GLASS_FG_66,cx+847,y+784,65,1,a);
    }
    const char *album=i18n("Abrir álbum");
    float aw=txt_largura(ROL_TXT(BODY_L_STRONG),album)+NV_SP_BLOCKS;
    float ax=NV_TELA_W*.5f-(aw+3*64)*.5f;
    const char *const ico[]={"aj_chevron-left",tocando ? "aj_pause" : "aj_play","aj_skip-forward"};
    for (int i=0;i<3;i++) {
      GfxRect botao={ax,y+821,55,55};
      int ativo=i==0 ? c>0 : i==2 ? c+1<n : mus.faixa[c].previa[0]!=0;
      rolagemCor(botao,NV_R_PILL,NV_C_GLASS_CHIP,a);
      gfx_icone((GfxRect){ax+15,y+836,25,25},ico[i],GFX_TOK_RGB(NV_C_GLASS_FG),a*(ativo ? 1 : .33f));
      if (ativo) ponteiro_alvo(ax,y+821,55,55,NULL,rolagemControleMusica,c,i-1);
      ax+=64;
    }
    rolagemPilula(album,ax,y+821,55,0,0,-1,0,a);
    ponteiro_alvo(ax,y+821,aw,55,NULL,rolagemAlbum,0,0);
  } else if (r == SEC_COMENTARIOS) {
    nome=i18n("Mais úteis primeiro");
    const char *ler=i18n("Ler comentário"), *todos=i18n("Ver todos");
    float w=txt_largura(ROL_TXT(BODY_L_STRONG),ler)+NV_SP_BLOCKS+NV_SP_ICON_LABEL;
    float total=w+txt_largura(ROL_TXT(BODY_L_STRONG),todos)+NV_SP_BLOCKS;
    float x=(NV_TELA_W-total)*.5f;
    rolagemPilula(ler,x,y+828,54,0,0,SEC_COMENTARIOS,c,a);
    rolagemPilula(todos,x+w,y+828,54,0,0,SEC_COMENTARIOS,n-1,a);
  } else if (r == SEC_FRASES) {
    const char *ler=i18n("Ler frase");
    float w=txt_largura(ROL_TXT(BODY_L_STRONG),ler)+NV_SP_BLOCKS;
    rolagemPilula(ler,(NV_TELA_W-w)*.5f,y+720,60,0,0,SEC_FRASES,c,a);
  }
  rolagemTexto(ROL_TXT(DISPLAY),nome,NV_C_GLASS_FG,cx,ficha,960,1,a);
  rolagemTexto(ROL_TXT(BODY_L),sub,NV_C_GLASS_FG_88,cx,ficha+53,960,1,a);
  if (corpo[0]) txt_bloco_centro_bruto(ROL_TXT(BODY),corpo,GFX_TOK_BYTES(NV_C_GLASS_FG_66),
                                      cx+115,ficha+87,730,27,a*GFX_TOK_A(NV_C_GLASS_FG_66),2);
  if (y+998<NV_TELA_H-NV_SP_TV_SAFE) {
    if (r==SEC_COMENTARIOS || r==SEC_FRASES) {
      int total=r==SEC_COMENTARIOS ? nCartoesCom() : n;
      if (c<total) {
        snprintf(meta,sizeof meta,i18n("%d de %d"),c+1,total);
        rolagemTexto(ROL_TXT(CAPTION),meta,NV_C_GLASS_FG_62,cx,y+990,960,1,a);
      }
    } else rolagemPosicao(c,n,y+(r == SEC_EPISODIOS ? 900 : 990),a);
  }
}

static GfxRect rolagemTrilhaCaixa(float x, float y, const char *valor) {
  float w = anim_clamp(txt_largura(ROL_TXT(BODY_L_STRONG),valor)+28,216,380);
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
    int nota=ep->notaImdb>0 ? ep->notaImdb : ep->nota;
    if (nota<=0) {
      int fonte=notasExtraTemp(ep->temporada);
      for (int k=0; fonte>=0 && k<extras_n_eps(fonte); k++) {
        if (extras_ep_numero(fonte,k)!=ep->episodio) continue;
        nota=extras_ep_nota(fonte,k);
        break;
      }
    }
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

  char s[200];
  snprintf(s,sizeof s,i18n("Você está no ponto %d de %d."),c+1,n);
  rolagemTexto(ROL_TXT(DISPLAY),s,NV_C_GLASS_FG,ROL_X,y+196,ROL_W,0,a);
  snprintf(s,sizeof s,i18n("%d episódios à frente"),n-c-1);
  rolagemTexto(ROL_TXT(BODY),s,NV_C_GLASS_FG_66,ROL_X,y+252,ROL_W,0,a);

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
    int f=i==c && secaoAlvo(SEC_PROGTEMP);
    float x=ROL_X+80+(i-inicio)*passo, z=altura[i-inicio];
    if (f) {
      GfxRect halo={x-34,z-34,68,68};
      rolagemCor(halo,NV_R_PILL,NV_C_EO_ACCENT_GLOW,a);
      gfx_anel(halo,.5f,2,GFX_TOK_RGB(NV_C_EO_ACCENT),a);
      rolagemCor((GfxRect){x-16,z-16,32,32},NV_R_PILL,NV_C_EO_ACCENT,a);
    }
    float raio=f ? 11 : 6;
    rolagemCor((GfxRect){x-raio,z-raio,2*raio,2*raio},NV_R_PILL,
               f ? NV_C_EO_TEXT : notas[i]>0 ? NV_C_EO_ACCENT : NV_C_EO_TEXT_DIM,a);
    snprintf(s,sizeof s,"E%d",ep->episodio);
    rolagemTexto(ROL_TXT(CAPTION_STRONG),s,i<=c ? NV_C_EO_TEXT : NV_C_EO_TEXT_66,x-45,y+940,90,1,a);
    if (!rolagemTransitando()) ponteiro_alvo(x-32,z-32,64,64,ponteiroDetalhe,NULL,SEC_PROGTEMP,i);
  }
  GfxRect destaque={0};
  const CatEp *ep=rolagemEp(c);
  if (ep && secaoAlvo(SEC_PROGTEMP)) {
    float x=ROL_X+80+(c-inicio)*passo, z=altura[c-inicio];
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
    destaque=rolagemTrilhaCaixa(x<ROL_X+ROL_W-410 ? x+44 : x-424,z-34,valor);
    rolagemTrilhaLegenda(destaque,s,valor,NV_C_EO_ACCENT,a);
  }
  if (amplitude>0) {
    const int extremos[]={pico,vale};
    for (int e=0; e<2; e++) {
      int i=extremos[e];
      const CatEp *ep=i>=inicio && i<fim ? rolagemEp(i) : NULL;
      if (!ep || (i == c && secaoAlvo(SEC_PROGTEMP))) continue;
      float x=ROL_X+80+(i-inicio)*passo, z=altura[i-inicio];
      char nota[24];
      snprintf(s,sizeof s,"%s · E%d",i18n(e ? "Baixa" : "Pico"),ep->episodio);
      snprintf(nota,sizeof nota,"%.1f",notas[i]/10.f);
      GfxRect caixa=rolagemTrilhaCaixa(x-(e ? 110 : 230),z+(e ? 24 : -90),nota);
      if (destaque.w>0 && caixa.x<destaque.x+destaque.w && destaque.x<caixa.x+caixa.w &&
          caixa.y<destaque.y+destaque.h && destaque.y<caixa.y+caixa.h) continue;
      rolagemTrilhaLegenda(caixa,s,nota,e ? NV_C_EO_TEXT_66 : NV_C_EO_ACCENT,a);
    }
  }
}

static void rolagemProgresso(float y, float a, const CatItem *ci) {
  if (ajustes_detalhe_progresso_trilha()) { rolagemTrilha(y,a,ci); return; }
  const TgDados *d=tgraf_dados(idx);
  float cx=ROL_X+40, w=ROL_W-80;
  rolagemCor((GfxRect){ROL_X,y+236,ROL_W,288},NV_R_CONTAINER,NV_C_GLASS_TINTA,a);
  rolagemTexto(ROL_TXT(TITLE),i18n("Seu progresso"),NV_C_GLASS_FG,cx,y+273,w,0,a);
  char s[240];
  if (d->sabe && d->total) {
    snprintf(s,sizeof s,i18n("%d%% assistido"),(int)lround(100.0*d->vistos/d->total));
    rolagemTexto(ROL_TXT(LABEL),s,NV_C_ACCENT,cx+w-180,y+274,180,1,a);
  }
  int t=temporadaEm(temporada), csel=foco.fileira==SEC_PROGTEMP ? foco.coluna : foco.colunaLembrada[SEC_PROGTEMP];
  int ativos=secaoN(SEC_PROGTEMP);
  int mostrado = csel >= 10 ? csel-8 : 0;
  const CatEp *atual=rolagemEp(csel);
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
      int f=l && i==csel && secaoAlvo(SEC_PROGTEMP);
      GfxRect cel={x,ty,cw-9,53};
      rolagemCor(cel,NV_R_CARD,f ? NV_C_ACCENT : visto ? NV_C_GLASS_FG_32 : NV_C_GLASS_CHIP,a);
      if (f && rolagemEpAtual(ci,ep) && ci->restanteMin>0) snprintf(s,sizeof s,i18n("E%d · faltam %d min"),numero,ci->restanteMin);
      else snprintf(s,sizeof s,"%d",numero);
      rolagemTexto(ROL_TXT(CAPTION_STRONG),s,NV_C_GLASS_FG,cel.x+3,ty+17,cel.w-6,1,a);
      if (l && !rolagemTransitando()) ponteiro_alvo(cel.x,cel.y,cel.w,cel.h,ponteiroDetalhe,NULL,SEC_PROGTEMP,i);
      x+=cw;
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
  if (atual) {
    char id[32]; rolagemIdEp(id,sizeof id,atual);
    snprintf(s,sizeof s,"%s · %s",id,rolagemEpNome(atual));
    rolagemTexto(ROL_TXT(CAPTION),s,NV_C_ACCENT,cx,y+482,w,0,a);
  }
  float x=ROL_X;
  x+=dethero_dica(x,y+820,"",DETHERO_SETAS_LADO,i18n("Navegar"),a);
  x+=dethero_dica(x,y+820,"OK",DETHERO_TECLA_TEXTO,i18n("Reproduzir"),a);
  dethero_dica(x,y+820,i18n("Voltar"),DETHERO_TECLA_TEXTO,i18n("Voltar ao topo"),a);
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

static int desenhaRolagem(int r, float a) {
  const CatItem *ci = cat_item(idx);
  if (!ci || r==SEC_TEMPORADAS) return 1;
  float y=topoSec[r]-scrollY;
  if (anim_politica_reduzida) a*=pg;
  int n = r == SEC_NOTAS ? rolagemNotasBase() : secaoN(r);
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
      snprintf(s,sizeof s,i18n("↓ A seguir · %s"),rolagemRotulo(ordem[o]));
      rolagemTexto(ROL_TXT(CAPTION_STRONG),s,NV_C_GLASS_FG_62,ROL_X,y+992,ROL_W,0,a);
      break;
    }
  }
  if (r==SEC_NOTAS && secaoN(SEC_NUMEROS) > 0) {
    int col=nivel && foco.fileira==r ? foco.coluna : foco.colunaLembrada[r];
    if (col>=n) {
      rolagemNumeros(y,col-n,n,a);
      return 1;
    }
    rolagemAcessoNotas("Números da temporada",y+128,n,a);
  }
  if (r==SEC_ABAS_INFO) snprintf(s,sizeof s,i18n("Sobre %s"),ci->titulo);
  else if (r==SEC_NOTAS && rolagemTemNotasEp() && secaoN(SEC_EPISODIOS)) {
    int soma=0, notas=0;
    for (int i=0;i<n;i++) {
      int nota=rolagemNota(i);
      if (nota>0) { soma+=nota; notas++; }
    }
    char temp[64]; snprintf(temp,sizeof temp,i18n("Temporada %d"),temporadaEm(temporada));
    if (notas) snprintf(s,sizeof s,"%s · %s · %.1f",i18n("Avaliações"),temp,soma/(10.f*notas));
    else snprintf(s,sizeof s,"%s · %s",i18n("Avaliações"),temp);
  } else if (r==SEC_NOTAS) snprintf(s,sizeof s,"%s",i18n("Avaliações"));
  else if (r==SEC_PROGTEMP) {
    const TgDados *d=tgraf_dados(idx);
    if (ajustes_detalhe_progresso_trilha()) {
      char temp[64]; snprintf(temp,sizeof temp,i18n("Temporada %d"),temporadaEm(temporada));
      snprintf(s,sizeof s,"%s · %s · %s",rolagemRotulo(r),temp,i18n("Trilha"));
    } else if (d->sabe) snprintf(s,sizeof s,"%s · %d/%d",rolagemRotulo(r),d->vistos,d->total);
    else snprintf(s,sizeof s,"%s",rolagemRotulo(r));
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
  else if (r==SEC_NOTAS && rolagemColunaNumeros(c)>=0) {
    SaBloco b=dadosNumeros(rolagemColunaNumeros(c));
    char ep[32]; snprintf(ep,sizeof ep,i18n("T%d E%d"),b.temporada,b.selEp);
    snprintf(dst,n,"%s · %s",rolagemRotulo(SEC_NUMEROS),ep);
  } else if (r==SEC_EPISODIOS || r==SEC_PROGTEMP || (r==SEC_NOTAS && rolagemTemNotasEp())) {
    const CatEp *ep=rolagemEp(c);
    if (ep) rolagemIdEp(dst,n,ep);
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
