// Medidas da coleção Studio em 1920 x 1080. No retrato a prévia e as ações de
// teste vão acima da grade, sem tirar a confirmação da área segura do toque.
#include "sdlcompat.h"

typedef struct {
  GfxRect painel, rosto;
  float x, y, escala, rodape, meio, topo, esq, dir, botaoH;
  float xR, xP;   // origem do que acompanha o rosto e do que acompanha o painel
  int retrato;
} LayoutStudio3D;

static LayoutStudio3D layoutStudio3D(void) {
  LayoutStudio3D l = {0};
  float w = NV_TELA_W-nv_inset_e-nv_inset_d, h = NV_TELA_H-nv_inset_t-nv_inset_b;
  l.retrato = w < 1280 || w < h;
  l.escala = fminf(1,fminf(w/1920,h/1080));
  l.x = nv_inset_e+(w-1920*l.escala)*.5f;
  l.y = nv_inset_t+(h-1080*l.escala)*.5f;
  if (!l.retrato) {
    float e = l.escala;
    l.xR = l.xP = l.x;
    l.rodape = l.y+920*e;
    l.topo = l.y+56*e;
    l.botaoH = 56*e;
    l.esq = l.x+96*e;
    l.dir = l.x+1824*e;
    if (gfx_escala_tela_txt() != 1) {
      // Interface menor: cabecalho, pe e lados ficam no mesmo pixel da tela real.
      float wr = NV_LAYOUT_REAL_W-nv_inset_e-nv_inset_d, hr = NV_LAYOUT_REAL_H-nv_inset_t-nv_inset_b;
      float er = fminf(1,fminf(wr/1920,hr/1080));
      float xr = nv_inset_e+(wr-1920*er)*.5f, yr = nv_inset_t+(hr-1080*er)*.5f;
      l.xR = ANC(xr+450*er)-450*e;
      l.xP = ANC(xr+1789*er)-1789*e;
      l.y = ANC(yr+540*er)-540*e;
      l.topo = ANC(yr+56*er);
      l.rodape = ANC(yr+976*er)-56*e;
      l.esq = ANC(xr+96*er);
      l.dir = ANC(xr+1824*er);
    }
    l.meio = l.rodape;
    l.painel = (GfxRect){l.xP+907*e,l.y+185*e,882*e,674*e};
    l.rosto = (GfxRect){l.xR+133*e,l.y+166*e,634*e,634*e};
  } else {
    float largura = fminf(1000,w*.91f), cx = nv_inset_e+w*.5f;
    l.esq = cx-largura*.5f;
    l.dir = cx+largura*.5f;
    int curto = h < 1320;
    l.topo = nv_inset_t+(curto ? 16 : 30);
    l.botaoH = curto ? 54 : 72;
    l.rodape = nv_inset_t+h-l.botaoH-(curto ? 20 : 40);
    float disponivel = l.rodape-l.topo-222;
    float painelH = curto ? fmaxf(450,h*.49f) : fminf(1040,fmaxf(558,disponivel*.57f));
    l.painel = (GfxRect){l.esq,l.rodape-(curto ? 18 : 42)-painelH,largura,painelH};
    l.meio = l.painel.y-l.botaoH-(curto ? 20 : 32);
    float area = l.meio-l.topo-l.botaoH-55;
    float lado = fmaxf(1,fminf(largura*.78f,area-(curto ? 4 : 20)));
    l.rosto = (GfxRect){cx-lado*.5f,l.topo+l.botaoH+(area-lado)*.5f,lado,lado};
  }
  return l;
}

static GfxRect painel3D(LayoutStudio3D l, float x, float y, float w, float h) {
  float sx = l.painel.w/882, sy = l.painel.h/674;
  return (GfxRect){l.painel.x+x*sx,l.painel.y+(y-185)*sy,w*sx,h*sy};
}

static void alvo3D(GfxRect r, int lin, int col) {
  if (gfx_transformado() || !ativo3D(lin,col) || s3.dialogo != (lin == S3_DIALOGO)) return;
  // O próprio ponteiro sintetiza OK. Assim o modo de rascunho recebe o
  // mesmo retorno de sucesso com o dedo, o mouse ou o controle remoto.
  float w = fmaxf(48,r.w), h = fmaxf(48,r.h);
  ponteiro_alvo(r.x+(r.w-w)*.5f,r.y+(r.h-h)*.5f,w,h,focar3D,NULL,lin,col);
}

static void texto3D(GfxRect r, TxtEstilo estilo, const char *txt, unsigned cor, float alfa, int alinhar) {
  if (r.w < 1 || !txt || !txt[0]) return;
  TxtLinha t = txt_linha_corta_bruta(estilo,txt,GFX_TOK_BYTES(cor),255,r.w);
  txt_desenhar_alpha(t,r.x+(r.w-t.w)*(alinhar+1)*.5f,r.y+(r.h-t.h)*.5f,alfa);
}

static void arte3D(GfxRect caixa, GLuint tex, float aspecto, float alfa) {
  if (!tex || aspecto <= 0 || alfa <= 0) return;
  float w = fminf(caixa.w,caixa.h*aspecto), h = w/aspecto;
  GfxRect r = {caixa.x+(caixa.w-w)*.5f,caixa.y+(caixa.h-h)*.5f,w,h};
  float ant = gfx_tex_aspect_atual;
  gfx_tex_aspect_atual = aspecto;
  gfx_rect(r,tex,GFX_ARTE,0,0,0,0,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),alfa);
  gfx_tex_aspect_atual = ant;
}

static void pintarFundo3D(int id, LayoutStudio3D l) {
  static const int veus[] = {0,1,2,0,0,3,2,1,1,0,1,2,2,1,0,3};
  static const unsigned cores[] = {
    NV_C_AV_SKIN_2,NV_C_AC_CARMESIM,NV_C_AC_OCEANO,NV_C_AC_ROSA,
    NV_C_AC_OCEANO,NV_C_AC_VIOLETA,NV_C_AV_SKIN_2,NV_C_AC_OCEANO,
    NV_C_AC_OURO_ROSE,NV_C_AC_ROSA,NV_C_AC_JADE,NV_C_AV_SKIN_2,
    NV_C_AC_CARMESIM,NV_C_AC_AZUL_ARTICO,NV_C_AC_JADE,NV_C_AC_VIOLETA
  };
  _Static_assert(SDL_arraysize(veus) == AVATAR_3D_ROSTOS && SDL_arraysize(cores) == AVATAR_3D_ROSTOS,
                 "Cada rosto precisa de um fundo");
  GfxRect tela = {0,0,NV_TELA_W,NV_TELA_H};
  gfx_cor(tela,0,GFX_TOK_RGB(NV_C_BG),1);
  if (gfx_efeitos_minimos()) return;
  if (s3.fundo != veus[id] || s3.veu.ctx != gfx_ctx_geracao()) {
    s3.fundo = veus[id];
    criarImagem3D(&s3.veu,avatar_kit_miniatura_3d(AVATAR_3D_VEU,s3.fundo));
  }
  if (s3.veu.tex) gfx_arte_cover(tela,s3.veu.tex,s3.veu.aspecto,0,0,.91f);
  const float curva[] = {0,1};
  const unsigned halo[] = {corComAlfa(cores[id],.25f),corComAlfa(cores[id],0)};
  gfx_degrade_radial(tela,(l.rosto.x+.5f*l.rosto.w)/tela.w,(l.rosto.y+.5f*l.rosto.h)/tela.h,
                      l.retrato ? .64f : .346f,l.retrato ? .31f : .54f,2,curva,halo);
  const unsigned sombra[] = {corComAlfa(NV_C_AV_STUDIO_VEIL,0),corComAlfa(NV_C_AV_STUDIO_VEIL,.26f),
                             corComAlfa(NV_C_AV_STUDIO_VEIL,.8f),corComAlfa(NV_C_AV_STUDIO_VEIL,.98f)};
  const float paradas[] = {.27f,.49f,.77f,1};
  if (l.retrato) gfx_degrade(tela,0,0,4,paradas,sombra);
  else {
    const float alturas[] = {0,.25f,.77f,1};
    const unsigned bordas[] = {corComAlfa(NV_C_BG,.16f),corComAlfa(NV_C_BG,0),
                               corComAlfa(NV_C_BG,0),corComAlfa(NV_C_BG,.46f)};
    gfx_degrade_par(tela,0,4,paradas,sombra,4,alturas,bordas);
  }
}

// Na TV o véu, o halo e os degradês são estáticos até trocar de rosto.
// Um único alvo na resolução original evita recompor essas camadas por quadro.
static void fundoReal3D(int id, LayoutStudio3D l) {
  GfxRect tela = {0,0,NV_TELA_W,NV_TELA_H};
  if (l.retrato || tela.w != NV_TELA_BASE_W || tela.h != NV_TELA_BASE_H ||
      gfx_efeitos_minimos() || gfx_mini_ativo() || gfx_snap_ativo() || !avatar_studio_cobre_tela()) {
    pintarFundo3D(id,l);
    return;
  }
  unsigned ctx = gfx_ctx_geracao();
  if (s3.fundoCtx != ctx) {
    s3.fundoPronto = (GfxMini){0};
    s3.fundoCtx = ctx;
    s3.fundoFalhou = 0;
  }
  if (!s3.fundoPronto.fbo || s3.fundoId != id ||
      memcmp(&s3.fundoRosto,&l.rosto,sizeof l.rosto)) {
    if (s3.fundoFalhou || !gfx_mini_alvo(&s3.fundoPronto,tela.w,tela.h)) {
      s3.fundoFalhou = 1;
      pintarFundo3D(id,l);
      return;
    }
    gfx_mini_comecar(&s3.fundoPronto,0,0,1);
    pintarFundo3D(id,l);
    gfx_mini_terminar();
    s3.fundoId = id;
    s3.fundoRosto = l.rosto;
  }
  gfx_mini_desenhar(&s3.fundoPronto,tela,0,1);
}
// O fundo cobre a tela em qualquer tamanho de interface: sai em px reais e segue guardado.
static void fundoStudio3D(int id, LayoutStudio3D l) {
  float k = gfx_escala();
  l.rosto.x *= k; l.rosto.y *= k; l.rosto.w *= k; l.rosto.h *= k;
  ESCALA_REAL_INI();
  fundoReal3D(id,l);
  ESCALA_REAL_FIM();
}

static void botaoStudio3D(GfxRect base, int lin, int col, const char *label, const char *icone, int sel) {
  int ativo = ativo3D(lin,col);
  float f = s3.foco[lin][col], a = ativo ? 1 : .35f;
  int claro = ativo && f > .42f;
  float m = semMovimento3D() ? 0 : f;
  GfxRect r = escalarRect(base,1+.043f*m,-2.5f*m);
  unsigned cor = NV_C_AV_STUDIO_FG;
  if (claro) {
    float ar, ag, ab;
    ajustes_acento(&ar,&ag,&ab);
    gfx_cor(r,.5f,ar,ag,ab,1);
    cor = (ajustes_tinta_sobre_acento()<<8) | 255u;
  } else if (lin != S3_ABA || sel) {
    gfx_cor(r,.5f,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),a*(sel ? .155f : .09f));
    if (lin != S3_ABA)
      gfx_anel(r,.5f,1,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),a*.08f);
  } else a *= .72f;
  TxtEstilo estilo = lin == S3_ABA ? TXT_G20B : TXT_CB_22B;
  float ico = icone ? (label ? 21 : 26) : 0, gap = ico && label ? 9 : 0;
  if (label && icone && txt_largura(estilo,label)+gap+ico+22 > r.w) ico = gap = 0;
  float w = label ? fminf(r.w-16-ico-gap,txt_largura(estilo,label)+1) : 0;
  float x = r.x+(r.w-ico-gap-w)*.5f;
  if (ico) gfx_icone((GfxRect){x,r.y+(r.h-ico)*.5f,ico,ico},icone,GFX_TOK_RGB(cor),a);
  if (label) texto3D((GfxRect){x+ico+gap,r.y,w,r.h},estilo,label,cor,a,0);
  if (ativo) alvo3D(base,lin,col);
}

static void amostra3D(GfxRect r, int linha, int col, unsigned cor, int sel) {
  float f = s3.foco[linha][col];
  alvo3D(r,linha,col);
  float escala = semMovimento3D() ? 1 : 1+.115f*f;
  r = escalarRect(r,escala,0);
  unsigned tinta = cor ? avatar_studio_cor_check(cor) : NV_C_TEXT_PRIMARY;
  if (cor) {
    gfx_cor(r,.5f,GFX_TOK_RGB(cor),1);
    if (!gfx_efeitos_leves()) {
      const float pos[] = {0,.28f,.76f,1};
      const unsigned luz[] = {corComAlfa(NV_C_TEXT_PRIMARY,.16f),corComAlfa(NV_C_TEXT_PRIMARY,0),
                              corComAlfa(NV_C_BG,0),corComAlfa(NV_C_BG,.15f)};
      gfx_degrade(r,r.h*.5f,0,4,pos,luz);
    }
    gfx_anel(r,.5f,1.5f,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),.28f);
  } else {
    const float p[] = {0,.5f,1};
    const unsigned cores[] = {NV_C_AC_OURO_ROSE,NV_C_AC_ROSA,NV_C_AC_AZUL_ARTICO};
    gfx_degrade(r,r.h*.5f,0,3,p,cores);
    gfx_cor(escalarRect(r,.77f,0),.5f,GFX_TOK_RGB(NV_C_P8_MANAGE_INK),1);
  }
  if (f > .03f)
    gfx_anel_fora(r,.5f,3,3,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),f);
  if (sel || !cor)
    gfx_icone(escalarRect(r,.47f,0),sel ? "aj_check" : "aj_sparkle",GFX_TOK_RGB(tinta),1);
}

// Mesma cadência de rig.js. A piscada usa o quadro de olhos e boca do
// próprio corte. A mandíbula chega ao sorriso primeiro e repousa por último.
static float pulso3D(float t, float a, float b, float c, float d) {
  return anim_suave((t-a)/(b-a))*(1-anim_suave((t-c)/(d-c)));
}

static void rostoStudio3D(LayoutStudio3D l, NvLook3D v) {
  static const char *const nomes[] = {
    "Ana","Henrique","Jose","Bia","Caio","Lia","Clara","Ren","Davi","Helena","Iara","Rui","Mika","Noa","Malik","Yuna"
  };
  _Static_assert(SDL_arraysize(nomes) == AVATAR_3D_ROSTOS,"Cada rosto precisa de um nome");
  GfxRect r = l.rosto;
  float t = (s3.agora-s3.inicio)*.001f*ritmo3D[v.speed];
  float sorriso = 0, piscada = 0, giro = 0, virada = 0;
  int palpebras = v.gesture == 3 ? AVATAR_3D_PISCADA : AVATAR_3D_ACENO;
  if (semMovimento3D()) {
    if (s3.quadroFixo) {
      sorriso = v.gesture != 1;
      piscada = v.gesture == 3 || v.gesture == 1;
    }
  } else if (t < 1.26f) {
    float entra = 1-anim_suave(t/.27f);
    float baixa = pulso3D(t,.012f,.163f,.191f,.436f);
    float sobe = pulso3D(t,.176f,.436f,.479f,.92f);
    float olha = pulso3D(t,.055f,.405f,.55f,1.07f);
    float solta = pulso3D(t,.621f,.861f,.884f,1.181f);
    float dir = v.id%2 ? -1 : 1;
    float inclinacao = v.gesture == 2 ? -.118f : v.gesture == 1 ? .046f : .083f;
    // No GFX o eixo Y cresce para baixo. A pose escolhida já faz parte do
    // quadro salvo. Somente a inclinação transitória gira junto dos acessórios.
    giro = -dir*(inclinacao*olha-.024f*baixa-.016f*solta);
    virada = dir*(.089f*olha-.042f*baixa-.013f*solta);
    float acena = v.gesture == 1 ? pulso3D(t,.288f,.534f,.573f,.907f) : 0;
    float riso = v.gesture == 2 ? sinf((t-.18f)*16)*pulso3D(t,.18f,.405f,.571f,1.07f) : 0;
    if (v.gesture != 1) sorriso = pulso3D(t,.18f,.306f,.697f,.89f);
    if (v.gesture == 1) piscada = pulso3D(t,.332f,.424f,.465f,.596f);
    if (v.gesture == 2) piscada = pulso3D(t,.095f,.166f,.189f,.29f);
    if (v.gesture == 3) piscada = pulso3D(t,.29f,.367f,.557f,.662f);
    float k = l.rosto.w/512;
    r = escalarRect(r,1-.033f*entra+.014f*sobe-.022f*acena+.009f*riso,
                    k*(8*entra+4.7f*baixa-5.1f*sobe+8*acena-2.4f*riso));
    r.x += dir*2.3f*k*olha;
  }
  GLuint base = avatar_studio_previa_3d(v,AVATAR_3D_REPOUSO);
  float cx = r.x+r.w*.5f, cy = r.y+r.h*.54f;
  if (giro) gfx_girar(giro,cx,cy);
  if (virada) gfx_virar(virada,cx,cy,r.w*2.2f);
  if (sorriso < .999f) arte3D(r,base,1,1);
  if (sorriso > .001f && piscada < .999f) {
    GLuint tex = avatar_studio_previa_3d(v,AVATAR_3D_SORRISO);
    arte3D(r,tex ? tex : base,1,sorriso);
  }
  if (piscada > .001f) {
    GLuint tex = avatar_studio_previa_3d(v,palpebras);
    arte3D(r,tex ? tex : base,1,piscada);
  }
  if (virada) gfx_sem_virar();
  if (giro) gfx_sem_girar();

  char rotulo[256];
  const char *detalhe = s3.comparar ? i18n("Original") :
                        !igual3D(s3.atual,v) ? i18n("Prévia") : "";
  snprintf(rotulo,sizeof rotulo,"%s%s%s",nomes[v.id],detalhe[0] ? " · " : "",detalhe);
  GfxRect legenda = {l.rosto.x-30,l.rosto.y+l.rosto.h+(l.retrato ? 0 : 8),l.rosto.w+60,50};
  if (s3.erro || !base) {
    texto3D(legenda,TXT_CB_22B,s3.erro ? i18n("Não foi possível salvar o avatar.") :
            i18n("Indisponível"),NV_C_PRESSURE_CRIT,1,0);
  } else texto3D(legenda,l.retrato ? TXT_G30B : TXT_CB_38B,rotulo,NV_C_TEXT_PRIMARY,1,0);
}

static void prepararMini3D(int i, int *orcamento) {
  ImagemStudio3D *img = &s3.mini[i];
  if (img->tentou && img->ctx == gfx_ctx_geracao()) return;
  int aba = s3.aba;
  if (aba == S3_ROSTO || aba == S3_OCULOS || aba == S3_BRINCO) {
    int tipo = aba == S3_ROSTO ? AVATAR_3D_MINI_ROSTO :
               aba == S3_OCULOS ? AVATAR_3D_MINI_OCULOS : AVATAR_3D_MINI_BRINCO;
    criarImagem3D(img,avatar_kit_miniatura_3d(tipo,i));
    return;
  }
  // Só uma composição dinâmica por quadro, apenas na aba visível.
  if (!*orcamento) return;
  *orcamento = 0;
  NvLook3D look = opcao3D(S3_GRADE,i);
  int expr = 0;
  if (aba == S3_REACAO) {
    expr = i == 3 ? AVATAR_3D_PISCADA : i == 1 ? AVATAR_3D_ACENO : AVATAR_3D_SORRISO;
    look.pose = i == 2 ? 2 : i == 1 ? 0 : 1;
  }
  SDL_Surface *s = avatar_kit_compor_3d(NULL,look,expr);
  SDL_Surface *mini = s ? nv_superficie(0,192,192,32,s->format->format) : NULL;
  if (mini) {
    SDL_SetSurfaceBlendMode(s,SDL_BLENDMODE_NONE);
    if (SDL_BlitScaled(s,NULL,mini,NULL) != 0) { SDL_FreeSurface(mini); mini = NULL; }
  }
  SDL_FreeSurface(s);
  criarImagem3D(img,mini);
}

static void gradeStudio3D(LayoutStudio3D l) {
  static const float y[] = {265,265,316,316,316};
  static const float alt[] = {137,198,87,124,231};
  static const float esp[] = {14,18,12,14,20};
  int aba = s3.aba, n = quantidade3D(S3_GRADE), cols = colunasGrade3D();
  int paginada = gradePaginada3D();
  float gap = aba == S3_REACAO ? 20 : aba == S3_OCULOS ? 15 : 18;
  float larg = (882-gap*(cols-1))/cols;
  float yGrade = y[aba], altGrade = alt[aba], espGrade = esp[aba];
  if (paginada) {
    if (aba == S3_ROSTO) { yGrade = 286; altGrade = 190; espGrade = 24; }
    else if (aba == S3_OCULOS) { yGrade = 326; altGrade = 132; espGrade = 20; }
    else { yGrade = 316; altGrade = 168; espGrade = 20; }
  }
  int orcamento = 1;
  if (aba >= S3_OCULOS) {
    const char *titulo = aba == S3_OCULOS ? i18n("Óculos") :
                         aba == S3_BRINCO ? i18n("Brincos") : i18n("Reação");
    texto3D(painel3D(l,0,258,640,44),TXT_CB_26B,titulo,NV_C_TEXT_PRIMARY,1,-1);
  }
  int paginas = paginasGrade3D(n);
  if (paginas > 1) {
    char numero[64];
    snprintf(numero,sizeof numero,i18n("%d de %d"),s3.pagina[aba]+1,paginas);
    texto3D(painel3D(l,682,258,200,44),TXT_CB_22B,numero,NV_C_AV_STUDIO_FG,.86f,1);
  }
  int inicio = inicioPaginaGrade3D(), fim = fimPaginaGrade3D(n), visiveis = fim-inicio;
  for (int i = inicio; i < fim; i++) {
    int local = i-inicio;
    int coluna = local%cols + margemGrade3D(local,visiveis,cols);
    GfxRect base = painel3D(l,coluna*(larg+gap),yGrade+(local/cols)*(altGrade+espGrade),larg,altGrade);
    alvo3D(base,S3_GRADE,i);
    float f = s3.foco[S3_GRADE][i];
    int sel = i == selecionado3D(S3_GRADE), claro = f > .45f;
    float m = semMovimento3D() ? 0 : f;
    GfxRect r = escalarRect(base,1+.055f*m,-2.5f*m);
    float raio = fminf(26,r.h*.24f);
    if (claro) {
      const float pos[] = {0,1};
      const unsigned cores[] = {NV_C_TEXT_PRIMARY,NV_C_P8_MANAGE_FOCUS_B};
      if (!gfx_efeitos_minimos())
        gfx_sombra_caixa(r,raio,0,9,22,NV_C_FLOW00_SHADOW);
      gfx_degrade(r,raio,0,2,pos,cores);
    } else if (sel || aba != S3_ROSTO) {
      gfx_cor(r,raio/fminf(r.w,r.h),GFX_TOK_RGB(NV_C_TEXT_PRIMARY),sel ? .155f : .067f);
    }
    unsigned tinta = claro ? NV_C_P8_MANAGE_INK : NV_C_AV_STUDIO_FG;
    if (!i && (aba == S3_OCULOS || aba == S3_BRINCO)) {
      gfx_icone((GfxRect){r.x+r.w*.5f-16,r.y+r.h*.5f-31,32,32},"aj_circle-slash",GFX_TOK_RGB(tinta),1);
      texto3D((GfxRect){r.x,r.y+r.h*.5f+5,r.w,30},TXT_G20B,i18n("Nenhum"),tinta,1,0);
    } else {
      if (!sel || aba != S3_ROSTO) prepararMini3D(i,&orcamento);
      ImagemStudio3D *img = &s3.mini[i];
      float pad = aba == S3_OCULOS ? .13f : aba == S3_BRINCO ? .16f : .045f;
      GfxRect caixa = {r.x+pad*r.w,r.y+pad*r.h,r.w*(1-2*pad),r.h*(1-2*pad)};
      if (aba == S3_REACAO) {
        const char *nomes[] = {i18n("Sorriso"),i18n("Aceno"),i18n("Risada"),i18n("Piscada")};
        caixa.h = r.h*.71f;
        texto3D((GfxRect){r.x,r.y+r.h*.77f,r.w,r.h*.17f},TXT_CB_22B,nomes[i],tinta,1,0);
      }
      if (sel && aba == S3_ROSTO)
        arte3D(caixa,avatar_studio_previa_3d(s3.atual,0),1,1);
      else if (img->tex) arte3D(caixa,img->tex,img->aspecto,1);
    }
    if (sel) {
      float d = fminf(28,r.h*.22f);
      GfxRect tick = {r.x+r.w-d-15,r.y+r.h-d-14,d,d};
      gfx_cor(tick,.5f,GFX_TOK_RGB(tinta),1);
      unsigned cor = claro ? NV_C_TEXT_PRIMARY : NV_C_P8_MANAGE_INK;
      gfx_icone(escalarRect(tick,.65f,0),"aj_check",GFX_TOK_RGB(cor),1);
    }
  }
}

static void opcoesStudio3D(LayoutStudio3D l) {
  const char *lados[] = {i18n("Ambos"),i18n("Esquerda"),i18n("Direita")};
  const char *poses[] = {i18n("Esquerda"),i18n("De frente"),i18n("Direita")};
  const char *ritmos[] = {i18n("Lento"),i18n("Normal"),i18n("Rápido")};
  for (int lin = S3_OPCAO; lin <= S3_EXTRA; lin++) {
    int n = quantidade3D(lin), escolhido = selecionado3D(lin);
    if (!n) continue;
    if (s3.aba == S3_ROSTO || s3.aba == S3_CABELO || s3.aba == S3_OCULOS) {
      int rosto = s3.aba == S3_ROSTO, lente = s3.aba == S3_OCULOS;
      int tecido = avatar_kit_tecido_3d(s3.atual), iris = lin == S3_EXTRA;
      int paleta = rosto ? (iris ? 3 : 0) : (tecido ? 2 : 1);
      const char *label = rosto ? (iris ? i18n("Cor dos olhos") : i18n("Tom de pele")) :
                          lente ? i18n("Lentes") : tecido ? i18n("Cor do tecido") : i18n("Cor do cabelo");
      float y = rosto ? (iris ? 803 : 722) : 782;
      float x = rosto ? (iris ? 440 : 288) : 4;
      float passo = rosto ? 76 : (882-64)/(float)(n-1);
      GfxRect rotulo = rosto ? painel3D(l,6,y,x-28,56) : painel3D(l,0,y-65,882,44);
      texto3D(rotulo,TXT_CB_26B,label,NV_C_TEXT_PRIMARY,1,-1);
      const unsigned vidros[] = {0,NV_C_AC_GRAFITE,NV_C_AC_OURO_ROSE,NV_C_AC_OCEANO,NV_C_AC_ROSA};
      for (int i = 0; i < n; i++) {
        GfxRect r = painel3D(l,x+i*passo,y,56,56);
        float lado = fminf(r.w,r.h);
        r.x += (r.w-lado)*.5f;
        r.y += (r.h-lado)*.5f;
        r.w = r.h = lado;
        amostra3D(r,lin,i,lente ? vidros[i] : avatar_kit_paleta_3d(paleta,i),i == escolhido);
      }
    } else {
      int brinco = s3.aba == S3_BRINCO, ritmo = lin == S3_EXTRA;
      const char **itens = brinco ? lados : ritmo ? ritmos : poses;
      float y = brinco ? 806 : ritmo ? 778 : 640;
      texto3D(painel3D(l,0,y-60,882,44),TXT_CB_26B,ritmo ? i18n("Velocidade") : i18n("Posição"),
              NV_C_TEXT_PRIMARY,1,-1);
      for (int i = 0; i < n; i++)
        botaoStudio3D(painel3D(l,296*i,y,290,44),lin,i,itens[i],i == escolhido ? "aj_check" : NULL,i == escolhido);
    }
  }
}

static void comandosStudio3D(LayoutStudio3D l) {
  float h = l.botaoH;
  float lado = l.retrato ? h-2 : 64*l.escala, centroY = l.topo+h*.5f;
  logoapp_marca((GfxRect){l.esq,centroY-lado*.5f,lado,lado},1);
  float sep = l.esq+lado+24;
  gfx_cor((GfxRect){sep,centroY-18,2,36},0,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),.2f);
  float voltar = fminf((l.dir-l.esq)*.22f,176);
  float inicioVoltar = l.dir-voltar-(movimentoReduzido3D() ? 0 : h+12);
  char titulo[256];
  snprintf(titulo,sizeof titulo,"%s%s%s",i18n("Seu avatar"),nomePerfil[0] ? " · " : "",nomePerfil);
  texto3D((GfxRect){sep+26,l.topo,inicioVoltar-sep-47,h},TXT_PA_MARCA,titulo,NV_C_TEXT_PRIMARY,1,-1);
  botaoStudio3D((GfxRect){inicioVoltar,l.topo,voltar,h},S3_TOPO,0,i18n("Voltar"),"aj_arrow-left",0);
  if (!movimentoReduzido3D())
    botaoStudio3D((GfxRect){l.dir-h,l.topo,h,h},S3_TOPO,1,NULL,s3.pausar ? "aj_play" : "aj_pause",0);

  const char *abas[] = {i18n("Rosto"),i18n("Cabelo"),i18n("Óculos"),i18n("Brincos"),i18n("Reação")};
  for (int i = 0; i < S3_ABAS; i++) {
    int sel = s3.aba == i;
    botaoStudio3D(painel3D(l,177.6f*i,185,171.6f,44),S3_ABA,i,abas[i],sel ? "aj_check" : NULL,sel);
  }

  const char *acoes[] = {i18n("Ver reação"),i18n("Sortear"),i18n("Comparar"),
                         i18n("Desfazer"),i18n("Cancelar"),s3.rascunho ? i18n("Concluir") : i18n("Usar avatar")};
  const char *icones[] = {"aj_rotate-ccw","aj_shuffle","aj_columns-2","aj_undo-2",NULL,"aj_check"};
  const float x[] = {154,361,532,907,1391,1571}, w[] = {195,159,214,176,168,218};
  for (int i = 0; i < S3_ACOES; i++) {
    GfxRect r;
    if (l.retrato) {
      float col = (l.dir-l.esq-28)/3;
      r = (GfxRect){l.esq+(i%3)*(col+14),i < 3 ? l.meio : l.rodape,col,h};
    } else {
      r = (GfxRect){(i < 3 ? l.xR : l.xP)+x[i]*l.escala,l.rodape,w[i]*l.escala,h};
    }
    botaoStudio3D(r,S3_ACAO,i,acoes[i],icones[i],i == S3_COMPARAR && s3.comparar);
  }
}

static void dialogoStudio3D(void) {
  ponteiro_camada();
  ponteiro_alvo(0,0,NV_TELA_W,NV_TELA_H,NULL,NULL,0,0);
  gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,GFX_TOK_RGB(NV_C_FLOW00_SHADOW),.73f);
  float w = fminf(770,NV_TELA_W*.87f);
  GfxRect r = {(NV_TELA_W-w)*.5f,(NV_TELA_H-256)*.5f,w,256};
  gfx_cor(r,.14f,GFX_TOK_RGB(NV_C_AV_STUDIO_VEIL),1);
  gfx_anel(r,.14f,1.5f,GFX_TOK_RGB(NV_C_TEXT_PRIMARY),.13f);
  texto3D((GfxRect){r.x+28,r.y+42,w-56,60},TXT_PA_MARCA,i18n("Descartar alterações?"),NV_C_TEXT_PRIMARY,1,0);
  float largura = (w-96)*.5f;
  botaoStudio3D((GfxRect){r.x+40,r.y+144,largura,70},S3_DIALOGO,0,i18n("Continuar editando"),NULL,0);
  botaoStudio3D((GfxRect){r.x+56+largura,r.y+144,largura,70},S3_DIALOGO,1,i18n("Descartar"),NULL,0);
}

static void desenharStudio3D(void) {
  LayoutStudio3D l = layoutStudio3D();
  NvLook3D look = visual3D();
  ponteiro_camada();
  ponteiro_alvo(0,0,NV_TELA_W,NV_TELA_H,NULL,NULL,0,0);
  fundoStudio3D(look.id,l);
  rostoStudio3D(l,look);
  gradeStudio3D(l);
  opcoesStudio3D(l);
  comandosStudio3D(l);
  if (s3.dialogo) dialogoStudio3D();
}
