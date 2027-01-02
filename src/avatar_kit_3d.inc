// Coleção Studio 3D, versão nativa de catalog.js e materials.js.
// As texturas são os renders estilizados da coleção, com três expressões por
// corte. A animação troca de expressão em vez de distorcer uma fotografia.
static const char *const folhas3D[AVATAR_3D_ROSTOS] = {
  "ana","rafa","leo","bia","caio","lia","clara","ren","davi","helena","iara","rui","mika","noa","malik","yuna"
};

static const NvLook3D exemplos3D[AVATAR_3D_ROSTOS] = {
  { 0,0,0,0,0,0,0,0,0,3,1,1 }, { 1,0,3,0,0,1,0,1,0,3,1,2 },
  { 2,0,0,0,0,2,1,0,0,3,1,1 }, { 3,0,0,0,0,0,0,3,0,2,1,1 },
  { 4,0,3,0,0,8,0,0,0,0,1,1 }, { 5,0,0,0,0,0,0,4,0,1,1,2 },
  { 6,0,3,0,0,0,0,6,0,0,1,2 }, { 7,0,3,0,0,5,0,0,0,2,1,1 },
  { 8,0,1,0,0,7,0,0,0,0,1,0 }, { 9,0,3,0,0,3,0,2,0,3,1,1 },
  {10,0,3,0,0,0,0,5,0,0,1,2 }, {11,0,0,0,0,4,0,1,1,2,1,0 },
  {12,0,0,0,0, 0,0,7,0,3,1,1 }, {13,0,0,0,0,12,0,9,0,2,1,1 },
  {14,0,0,0,0,13,0,1,1,0,1,1 }, {15,0,0,0,0,11,0,8,0,1,1,1 }
};

NvLook3D avatar_kit_exemplo_3d(int id) {
  return exemplos3D[(unsigned)id < AVATAR_3D_ROSTOS ? id : 0];
}

NvLook3D avatar_kit_padrao_3d(int indicePerfil) {
  return avatar_kit_exemplo_3d(indicePerfil > 0 ? indicePerfil - 1 : 0);
}

NvLook3D avatar_kit_adaptar_3d(int indicePerfil, NvLook anterior) {
  NvLook3D base = avatar_kit_padrao_3d(indicePerfil);
  if (!avatar_kit_valido(anterior)) return base;
  // O v1 tem um único rosto. O slot dá variedade entre os perfis. Quando
  // esse rosto não dispõe do corte, usa outro da coleção que o ofereça.
  // Linhas em ordem de v1: ondulado, cachos, longo, touca e sem cabelo.
  typedef struct { Uint8 id, corte; } Variante;
  static const Variante estilos[AVATAR_KIT_CUT_N][AVATAR_3D_ROSTOS] = {
    {{0,0},{1,0},{2,0},{3,3},{4,0},{5,1},{6,0},{7,0},{8,2},{9,0},{10,2},{11,1},{12,2},{13,0},{14,1},{15,2}},
    {{0,1},{2,1},{2,0},{3,2},{11,0},{5,1},{6,1},{2,3},{8,1},{9,2},{3,2},{11,0},{12,0},{13,2},{14,2},{15,2}},
    {{0,0},{6,0},{2,2},{3,1},{10,3},{5,3},{6,0},{7,1},{9,1},{9,1},{10,3},{2,2},{12,2},{13,3},{14,0},{15,0}},
    {{1,3},{1,3},{11,3},{9,3},{7,3},{9,3},{1,3},{7,3},{8,3},{9,3},{9,3},{11,3},{12,3},{6,3},{8,3},{15,3}},
    {{1,1},{1,1},{8,0},{4,2},{4,2},{1,1},{8,0},{1,1},{8,0},{8,0},{4,2},{4,2},{14,3},{1,1},{14,3},{4,2}}
  };
  // Tons aproximados do material correspondente. Os fones do v1 não têm
  // equivalente na coleção. A armação redonda e a expressão são preservadas.
  static const int pele[] = {1,3,4,5,6,2,3,5,6};
  static const int cabelo[] = {1,2,4,5,7,1,7,6,4};
  static const int tecido[] = {7,6,2,5,4,5,4,7,6};
  static const int gesto[] = {0,3,2};
  Variante estilo = estilos[anterior.cut][base.id];
  NvLook3D v = {0};
  v.id = estilo.id;
  v.cut = estilo.corte;
  v.skin = pele[anterior.skin];
  v.tint = anterior.cut == AV_SEM_CABELO ? 0 :
           anterior.cut == AV_TOUCA ? tecido[anterior.accent] : cabelo[anterior.hair];
  v.frame = anterior.gear & 2 ? 2 : 0;
  v.gesture = gesto[anterior.face];
  v.speed = v.pose = 1;
  return v;
}

int avatar_kit_sem_cabelo_3d(NvLook3D v) {
  return (v.id == 1 && v.cut == 1) || (v.id == 4 && v.cut == 2) || (v.id == 8 && v.cut == 0) ||
         (v.id == 14 && v.cut == 3);
}

int avatar_kit_tecido_3d(NvLook3D v) {
  return v.cut == 3 && (v.id == 1 || v.id == 6 || v.id == 7 ||
                        v.id == 8 || v.id == 9 || v.id == 11 ||
                        v.id == 12 || v.id == 15);
}

int avatar_kit_valido_3d(NvLook3D v) {
  return (unsigned)v.id < AVATAR_3D_ROSTOS && (unsigned)v.cut < AVATAR_3D_CORTES &&
         (unsigned)v.skin < AVATAR_3D_TONS && (unsigned)v.tint < AVATAR_3D_TONS &&
         (unsigned)v.iris < AVATAR_3D_IRIS && (unsigned)v.frame < AVATAR_3D_OCULOS &&
         (unsigned)v.lens < AVATAR_3D_LENTES && (unsigned)v.jewel < AVATAR_3D_BRINCOS &&
         (unsigned)v.side < 3 && (unsigned)v.gesture < AVATAR_3D_REACOES &&
         (unsigned)v.speed < 3 && (unsigned)v.pose < 3 &&
         (!v.tint || !avatar_kit_sem_cabelo_3d(v)) &&
         (!v.lens || (v.frame && v.frame != 10)) && (!v.side || v.jewel);
}

typedef struct {
  float cx, cy, largura, pupilas, boca, topo, escala, angulo;
  float ex, ey, dx, dy;
  int delta[4]; // alinhamento do nariz e das pupilas no sorriso e na piscada
} Pontos3D;

static const Pontos3D pontos3D[] = {
#include "avatar_pontos_3d.inc"
  // Pontos medidos nas folhas adicionais, independentes do gerador do kit original.
  // Mika: cachos, coques trançados, torções e turbante.
  {266,259,253,120,103,242,.962,0,129,334,399,334,{0,0,0,0}},
  {266,259,253,120,103,242,.962,0,129,334,399,334,{0,0,0,0}},
  {266,259,253,121,103,242,.962,0,129,334,399,334,{0,0,0,0}},
  {266,259,253,121,103,238,.962,0,129,334,399,334,{0,0,0,0}},
  // Noa: ondas, pixie, coque solto e tranças.
  {265,260,245,114,102,241,.962,0,139,331,392,331,{0,0,0,0}},
  {265,260,245,114,102,241,.962,0,136,331,392,331,{0,0,0,0}},
  {263,289,245,113,102,244,.962,0,144,360,389,360,{-2,0,-1,0}},
  {264,260,245,114,102,248,.962,0,136,332,393,332,{-1,0,-1,0}},
  // Malik: coque de locs, ondas curtas, afro e sem cabelo.
  {259,257,254,104,111,248,.946,0,119,337,393,337,{0,0,0,0}},
  {259,247,254,104,111,248,.946,0,119,327,393,327,{0,0,0,0}},
  {259,257,254,105,111,248,.946,0,119,337,393,337,{0,0,0,1}},
  {259,247,254,105,111,248,.946,0,119,327,393,327,{0,0,0,1}},
  // Yuna: liso, franja com coque, pixie e touca.
  {260,260,245,113,104,244,.962,0,130,332,390,332,{0,0,0,0}},
  {260,292,245,113,104,246,.962,0,115,361,402,361,{0,0,0,0}},
  {260,260,245,113,104,244,.962,0,132,335,393,335,{0,0,0,0}},
  {260,292,245,113,104,246,.962,0,131,368,390,368,{0,0,0,0}}
};
_Static_assert(SDL_arraysize(pontos3D) == AVATAR_3D_ROSTOS * AVATAR_3D_CORTES,
               "Cada corte precisa de pontos de encaixe");

// Valores RGB do próprio material. Índice 0 mantém a cor pintada no render.
static const Uint8 paletas3D[4][AVATAR_3D_TONS][3] = {
  { {0},{255,216,188},{247,194,158},{229,163,118},{201,129,83},{153,91,63},{107,58,44},{72,38,32} },
  { {0},{39,36,51},{103,52,34},{180,87,50},{178,131,76},{176,171,179},{156,48,87},{70,48,99} },
  { {0},{29,28,38},{206,58,44},{172,89,33},{215,165,64},{40,111,100},{35,90,152},{139,57,129} },
  { {0},{85,52,39},{189,120,55},{99,128,98},{81,123,158},{146,153,159} }
};

unsigned avatar_kit_paleta_3d(int paleta, int indice) {
  if ((unsigned)paleta >= 4 || indice <= 0 ||
      indice >= (paleta == 3 ? AVATAR_3D_IRIS : AVATAR_3D_TONS)) return 0;
  const Uint8 *p = paletas3D[paleta][indice];
  return ((unsigned)p[0]<<24) | ((unsigned)p[1]<<16) | ((unsigned)p[2]<<8) | 255u;
}

static SDL_Surface *imagemPequena3D(const char *dir, int tipo, int indice) {
  static const char *const veus[] = {"veil-henrique","veil-jose","veil-add","veil-manage"};
  if (tipo == AVATAR_3D_VEU)
    return (unsigned)indice < 4 ? carregarArte3D(dir, veus[indice]) : NULL;
  static const char *const nomes[] = {"rosto","oculos","brinco"};
  static const int limites[] = {AVATAR_3D_ROSTOS,AVATAR_3D_OCULOS,AVATAR_3D_BRINCOS};
  if ((unsigned)tipo >= 3 || indice < (tipo != AVATAR_3D_MINI_ROSTO) ||
      indice >= limites[tipo]) return NULL;
  char nome[32];
  snprintf(nome, sizeof nome, "%s-%d", nomes[tipo], indice);
  return carregarArte3D(dir, nome);
}

SDL_Surface *avatar_kit_miniatura_3d(int tipo, int indice) {
  return imagemPequena3D(avatar_kit_dir_atual(), tipo, indice);
}

static struct {
  char dir[1024];
  SDL_Surface *folha, *oculos, *brinco;
  int chave, armacao, lente, joia;
} acervo3D;

static void liberarCache3D(void) {
  SDL_FreeSurface(acervo3D.folha);
  SDL_FreeSurface(acervo3D.oculos);
  SDL_FreeSurface(acervo3D.brinco);
  memset(&acervo3D, 0, sizeof acervo3D);
}

static inline float suave3D(float de, float ate, float x) {
  if (x <= de) return 0;
  if (x >= ate) return 1;
  float t = (x-de)/(ate-de);
  return t*t*(3-2*t);
}

static inline Uint8 misturar3D(Uint8 a, float b, float k) {
  return (Uint8)(a+(b-a)*k+.5f);
}

static inline Uint8 *pixel3D(SDL_Surface *s, int x, int y) {
  return (Uint8 *)s->pixels + (size_t)y * (size_t)s->pitch + 4*x;
}

// O aceno fecha os dois olhos sem abrir a boca. Como em eyelid() no rig
// original, a pálpebra direita da piscada também fornece a esquerda por
// reflexo no eixo do rosto. As armações entram depois, sem reflexo duplicado.
static void palpebras3D(SDL_Surface *s, const Pontos3D *p, int row, int id) {
  float raio = p->pupilas*.353f;
  float inclinacao = tanf(p->angulo/.53f)*p->pupilas*.5f;
  for (int lado = -1; lado <= 1; lado += 2) {
    float cx = p->cx+lado*p->pupilas*.5f, cy = p->cy+lado*inclinacao;
    for (int y = (int)cy-39; y <= cy+39; y++) {
      int sy = (int)lroundf(y+(1-lado)*inclinacao)-p->delta[3];
      if ((unsigned)y >= 512 || (unsigned)sy >= 512) continue;
      float m = 1-suave3D(25,39,fabsf(y-cy));
      // O reflexo da pálpebra não deve copiar a pinta da Yuna para a outra bochecha.
      if (id == 15 && lado < 0) m *= 1-suave3D(17,23,y-cy);
      for (int x = (int)cx-64; x <= cx+64; x++) {
        int sx = (int)lroundf(p->cx+p->pupilas*.5f+lado*(x-cx))-p->delta[2];
        if ((unsigned)x >= 512 || (unsigned)sx >= 512) continue;
        const Uint8 *origem = pixel3D(acervo3D.folha,512+sx,512*row+sy);
        float f = m*(1-suave3D(raio+3,raio+17,fabsf(x-cx)))*origem[3]/255;
        Uint8 *destino = pixel3D(s,x,y);
        for (int c = 0; c < 3; c++) destino[c] = misturar3D(destino[c],origem[c],f);
      }
    }
  }
}

// A separação entre cabelo e pele depende do corte. O lado da testa,
// as orelhas e áreas de barba não devem mudar junto com os fios.
static float mascaraCabelo3D(NvLook3D v, const Pontos3D *p, float x, float y,
                             const Uint8 *q, float lum) {
  const float ax = fabsf(x-p->cx), dy = y-p->cy;
  const float r = q[0], g = q[1], b = q[2], matiz = (r-b)/(r+5), rubor = (r-g)/(r+5);
  const int id = v.id;
  if (avatar_kit_tecido_3d(v)) {
    if (dy > 35 || (dy > -33 && ax < p->largura*.30f)) return 0;
    if (id == 8 || id == 11) {
      float lim = id == 8 ? 90+.0029f*ax*ax : 135+.00315f*ax*ax;
      float tecido = id == 8
        ? (1-suave3D(.32f,.435f,rubor))*suave3D(.12f,.22f,matiz)
        : suave3D(.60f,.735f,matiz)*suave3D(.14f,.23f,(g-b)/(r+3));
      return fmaxf(1-suave3D(lim-14,lim+3,y), tecido*(1-suave3D(lim+5,lim+24,y))) *
             (1-suave3D(-17,16,dy));
    }
    if (id == 9) return suave3D(.24f,.45f,rubor)*suave3D(-.015f,.049f,(b-g)/(r+2));
    if (id == 1) return suave3D(.48f,.68f,rubor);
    return suave3D(1,22,b-r);
  }
  if (avatar_kit_sem_cabelo_3d(v)) return 0;
  int grisalho = id == 8 || id == 9;
  float topo = 1-(grisalho ? suave3D(-80,-62,dy) : suave3D(-90,-57,dy));
  float contorno = fmaxf(suave3D(.366f,.464f,ax/p->largura),topo);
  if (id == 15) {
    // A franja da Yuna contorna a sobrancelha. Os reflexos na testa têm
    // pouco contraste de cor, mas são muito mais claros que os fios.
    float limite = v.cut == 1 || (v.cut == 2 && x > p->cx) ? 106 :
                   fminf(113,60+1.07f*(dy+60));
    if (v.cut == 0 && dy > 84) limite = 108-.54f*(dy-84);
    float lateral = suave3D(limite-6,limite+3,ax);
    float franja = 1-suave3D(-63,-55,dy);
    contorno = fmaxf(franja,lateral);
  }
  if (id == 13) {
    // A mecha turquesa da Noa passa na frente da sobrancelha. As pontas
    // do corte ondulado avançam por trás do queixo.
    if (x < p->cx && dy < 0 && g > r) return suave3D(0,9,g-r);
    if (v.cut == 0 && dy > 84) {
      float queixo = 108-.54f*(dy-84);
      contorno = fmaxf(contorno,suave3D(queixo-5,queixo+10,ax));
    }
  }
  if (contorno <= 0) return 0;
  float cor;
  if (id == 6 || id == 13) {
    float orelha = fminf(hypotf((x-p->ex+9)/28,(y-p->ey+29)/50),
                         hypotf((x-p->dx-9)/28,(y-p->dy+29)/50));
    cor = suave3D(.34f,.49f,rubor)*suave3D(.72f,1.02f,orelha);
    if (id == 13 && dy > 84) cor *= suave3D(.40f,.52f,rubor);
  } else if (grisalho) cor = 1-suave3D(.145f,.27f,matiz);
  else if (id == 15) cor = 1-suave3D(56,104,lum);
  else if (id == 11 && !v.cut) cor = fmaxf(1-suave3D(-160,-115,dy),1-suave3D(99,151,lum));
  else if (id == 11 || id == 1) cor = 1-suave3D(88,143,lum);
  else cor = fmaxf(1-suave3D(.27f,.45f,matiz),1-suave3D(40,74,lum));
  int curto = id == 1 || id == 4 || id == 7 || id == 8 || id == 11 || id == 14 ||
              (id == 2 && v.cut != 3) || (id == 10 && v.cut == 2);
  if (dy > 0 && dy < 108 && ax < p->largura*.64f && matiz > .44f && id != 6 && id != 13)
    cor *= 1-suave3D(.42f,.53f,matiz);
  return contorno*cor*(1-(curto ? suave3D(-21,24,dy) : suave3D(198,237,dy)));
}

// Curvas por canal calculadas uma vez por peça. Mantêm o volume e os
// reflexos da iluminação original, inclusive nos extremos da paleta.
static void colorir3D(SDL_Surface *s, NvLook3D v, int expressao, const Pontos3D *p, int aceno) {
  static const Uint8 peleBase[][3] = {
    {201,130,83},{244,181,139},{159,103,73},{185,110,70},{221,155,111},{230,153,106},
    {244,161,118},{211,133,79},{154,90,58},{240,164,124},{198,115,74},{196,117,61},
    {161,91,57},{243,165,124},{131,78,53},{237,176,145}
  };
  // A luz da segunda folha muda um pouco. Medir as bochechas por folha
  // mantém o tom escolhido ao trocar de penteado, sem alterar o tom original.
  static const Uint8 peleExtra[][3] = {
    {183,109,74},{244,165,126},{142,85,59},{240,179,149}
  };
  const Uint8 *referencia = v.id >= 12 && v.cut >= 2 ? peleExtra[v.id-12] : peleBase[v.id];
  static const Uint8 lumaBase[][4] = {
    {39,39,39,39},{52,0,50,77},{33,31,35,34},{34,35,36,34},{40,33,0,38},{35,40,35,34},
    {104,104,105,113},{37,34,35,53},{0,194,174,95},{199,212,196,65},{36,35,36,36},{74,53,51,154},
    {32,33,38,46},{62,63,73,74},{29,32,32,0},{36,34,38,169}
  };
  _Static_assert(SDL_arraysize(peleBase) == AVATAR_3D_ROSTOS && SDL_arraysize(lumaBase) == AVATAR_3D_ROSTOS &&
                 SDL_arraysize(peleExtra) == AVATAR_3D_ROSTOS-12,
                 "Cada rosto precisa de cores de referência");
  const int tecido = avatar_kit_tecido_3d(v);
  const float forca = tecido ? .985f : (v.id == 8 || v.id == 9) ? .93f :
                      (v.id == 6 || v.id == 13) ? .9f : .79f;
  float realceLabios = fminf(1,.32f+paletas3D[0][v.skin][0]/(float)referencia[0]);
  float fios[3][256], pele[3][256];
  for (int c = 0; c < 3; c++) {
    if (v.skin) {
      float de = referencia[c], para = paletas3D[0][v.skin][c];
      float k = .95f*powf(para/de,.58f), expo = fminf(1.5f,fmaxf(.69f,k*de/para));
      for (int i = 0; i < 256; i++) {
        pele[c][i] = i < de ? para*powf(i/de,expo) :
          para+(255-para)*(1-powf((255-i)/(255-de),k*(255-de)/fmaxf(12,255-para)));
        // Um canal já saturado no render não deve virar um ponto vermelho
        // isolado no nariz ou nas bochechas quando se reduz a luminosidade.
        if (i > de && para < de) pele[c][i] = fminf(pele[c][i],para+1.3f*k*(i-de));
      }
    }
    if (v.tint) {
      float de = lumaBase[v.id][v.cut], para = paletas3D[tecido ? 2 : 1][v.tint][c];
      for (int i = 0; i < 256; i++)
        fios[c][i] = i <= de ? powf(i/de,.96f)*para : para+(253-para)*powf((i-de)/(260-de),.93f);
    }
  }

  for (int y = 0; y < s->h; y++) {
    Uint8 *q = pixel3D(s,0,y);
    float dy = y-p->cy;
    for (int x = 0; x < s->w; x++, q += 4) {
      if (q[3] < 10) { q[3] = 0; continue; }
      if (q[3] > 224) q[3] = 255;
      else if (q[3] < 32) q[3] = (Uint8)(q[3]*suave3D(7,32,q[3]));
      if (!v.tint && !v.skin && !v.iris) continue;
      float ax = fabsf(x-p->cx);
      int lum = (267*q[0]+610*q[1]+123*q[2])/1000;
      float m = v.tint || v.skin ? mascaraCabelo3D(v,p,x,y,q,lum) : 0;
      if (v.skin) {
        float calor = suave3D(.08f,.3f,(q[0]-q[2])/(q[0]+1.0f));
        float crom = (q[1]-q[2])/fmaxf(1,q[0]);
        float proteger = m;
        if (v.id == 6 && tecido) {
          NvLook3D ruivo = v;
          ruivo.cut = 2;
          proteger = fmaxf(m,mascaraCabelo3D(ruivo,p,x,y,q,lum));
        }
        float f = calor*suave3D(19,54,lum)*(1-proteger)*(1-suave3D(.12f,.3f,-crom));
        if (f > 0) {
          if (!aceno && (expressao != AVATAR_3D_PISCADA || x < p->cx) && fabsf(dy) < 31) {
            float olho = 1-suave3D(.71f,1.14f,hypotf((ax-p->pupilas*.5f)/48,dy/27));
            float esclera = v.id >= 12 ? suave3D(.035f,.11f,crom) : suave3D(.06f,.188f,crom);
            f *= 1-olho*(1-esclera)*.945f;
          }
          if (dy > 10 && ax < 106) {
            float d = (dy-p->boca-(expressao?13:0))/(expressao?68:44);
            float boca = 1-suave3D(.65f,1.12f,hypotf(ax/94,d));
            float peleLabial = suave3D(.013f,.148f,crom);
            if (v.id == 12 || v.id == 14) peleLabial = suave3D(.108f,.194f,crom);
            f *= 1-boca*(1-peleLabial)*realceLabios;
          }
          if (v.id == 4 || v.id == 11 || v.id == 14)
            f *= 1-suave3D(37,63,dy)*(1-suave3D(36,88,lum));
          for (int c = 0; c < 3; c++) q[c] = misturar3D(q[c],pele[c][q[c]],f);
        }
      }
      if (v.iris && ax < 93 && ax > 26 && fabsf(dy) < 27 &&
          (expressao != AVATAR_3D_PISCADA || x < p->cx)) {
        float rad = hypotf(ax-p->pupilas*.5f,dy)/(p->pupilas*(v.id == 5 ? .18f : .163f));
        float f = suave3D(.32f,.57f,rad)*(1-suave3D(.84f,1.02f,rad))*
                  (1-suave3D(11,17,fabsf(dy)))*(1-suave3D(96,165,lum))*.92f;
        if (f > 0) {
          float luz = powf(lum/54.0f,.58f);
          for (int c = 0; c < 3; c++)
            q[c] = misturar3D(q[c],fminf(239,paletas3D[3][v.iris][c]*luz),f);
        }
      }
      if (v.tint && m > .001f)
        for (int c = 0; c < 3; c++) q[c] = misturar3D(q[c],fios[c][lum],m*forca);
    }
  }
}

// Interpolação com alfa pré-multiplicado para não puxar a cor do fundo
// transparente das folhas para as bordas do cabelo ou das armações.
static void aplicarPeca3D(SDL_Surface *dst, SDL_Surface *src, float cx, float cy,
                          float escala, float angulo, int espelho, int sombra) {
  float c = cosf(angulo), s = sinf(angulo);
  float w = src->w*escala*.5f, h = src->h*escala*.5f;
  float rx = fabsf(c)*w+fabsf(s)*h, ry = fabsf(c)*h+fabsf(s)*w;
  int x0 = (int)fmaxf(0,cx-rx), x1 = (int)fminf(dst->w,cx+rx+1);
  int y0 = (int)fmaxf(0,cy-ry), y1 = (int)fminf(dst->h,cy+ry+1);
  c /= escala;
  s /= escala;
  for (int y = y0; y < y1; y++) {
    Uint8 *q = pixel3D(dst,x0,y);
    for (int x = x0; x < x1; x++, q += 4) {
      float a = ((x-cx)*c+(y-cy)*s)*(espelho?-1:1)+src->w*.5f;
      float b = (y-cy)*c-(x-cx)*s+src->h*.5f;
      if (a < 0 || a >= src->w-1 || b < 0 || b >= src->h-1) continue;
      int i = (int)a, j = (int)b;
      a -= i; b -= j;
      const Uint8 *p = pixel3D(src,i,j), *r = p+src->pitch;
      float aa = p[3]*(1-a)*(1-b), ab = p[7]*a*(1-b), ba = r[3]*(1-a)*b, bb = r[7]*a*b;
      float alfa = aa+ab+ba+bb;
      if (alfa < .5f) continue;
      if (sombra) {
        for (int k = 0; k < 3; k++) q[k] = (Uint8)(q[k]*(1-.24f*alfa/255));
        continue;
      }
      float fundo = q[3]*(1-alfa/255);
      for (int k = 0; k < 3; k++)
        q[k] = (Uint8)((p[k]*aa+p[k+4]*ab+r[k]*ba+r[k+4]*bb+q[k]*fundo)/(alfa+fundo)+.5f);
      q[3] = (Uint8)(alfa+fundo+.5f);
    }
  }
}

// Preenche só o interior fechado de cada aro. Se uma borda semitransparente
// vazar, diminui o limite de transparência antes de tentar outra vez.
static int colorirLentes3D(SDL_Surface *s, int tom) {
  static const Uint8 grad[][3][4] = {
    {{255,255,255,23},{236,236,255,0},{243,236,236,6}},
    {{10,17,39,217},{38,37,54,140},{56,57,79,99}},
    {{163,40,86,187},{197,75,55,138},{239,162,80,81}},
    {{9,58,125,203},{30,133,152,125},{83,212,213,63}},
    {{122,41,90,185},{205,64,117,125},{246,126,175,68}}
  };
  const int w = s->w, h = s->h, n = w*h;
  Uint8 *mapa = malloc((size_t)n);
  int *fila = malloc((size_t)n*sizeof *fila);
  int ok = 0;
  if (!mapa || !fila) goto fim;
  const int limites[] = {170,105,60,30};
  for (int passo = 0; passo < 4; passo++) {
    memset(mapa,0,(size_t)n);
    fila[0] = h/2*w+w/4; fila[1] = h/2*w+(3*w)/4;
    mapa[fila[0]] = mapa[fila[1]] = 1;
    int tam = 2, vazou = 0;
    for (int i = 0; i < tam; i++) {
      int at = fila[i], x = at%w, y = at/w;
      if (x == 0 || x == w-1 || y == 0 || y == h-1) { vazou = 1; break; }
      int viz[] = {at-1,at+1,at-w,at+w};
      for (int k = 0; k < 4; k++) {
        int v = viz[k];
        if (!mapa[v] && pixel3D(s,v%w,v/w)[3] < limites[passo]) {
          mapa[v] = 1;
          fila[tam++] = v;
        }
      }
    }
    if (vazou || tam < n*.18f) continue;
    for (int i = 0; i < tam; i++) {
      int x = fila[i]%w, y = fila[i]/w;
      float t = y/(float)h, f = t < .55f ? t/.55f : (t-.55f)/.45f;
      const Uint8 *cor = grad[tom][t < .55f ? 0 : 1];
      const Uint8 *fimCor = grad[tom][t < .55f ? 1 : 2];
      Uint8 *q = pixel3D(s,x,y);
      float op = misturar3D(cor[3],fimCor[3],f)*(1-q[3]/255.0f);
      if (op <= 0) continue;
      for (int k = 0; k < 3; k++)
        q[k] = misturar3D(q[k],misturar3D(cor[k],fimCor[k],f),op/(op+q[3]));
      q[3] = (Uint8)(q[3]+op+.5f);
    }
    ok = 1;
    break;
  }
fim:
  free(mapa);
  free(fila);
  return ok;
}

static int acessorios3D(SDL_Surface *s, NvLook3D v, const Pontos3D *p) {
  if (v.frame) {
    static const float ajuste[] = {0,1.105f,1.075f,1.119f,1.046f,1.07f,1.116f,1.1f,
                                   1.088f,1.128f,1.1f,1.08f,1.04f,1.08f,1.04f,1.08f};
    static const int ponte[] = {0,9,9,7,8,8,12,11,7,6,6,7,4,7,8,6};
    _Static_assert(SDL_arraysize(ajuste) == AVATAR_3D_OCULOS && SDL_arraysize(ponte) == AVATAR_3D_OCULOS,
                   "Cada armação precisa de escala e altura");
    if (acervo3D.armacao != v.frame || acervo3D.lente != v.lens) {
      SDL_Surface *a = imagemPequena3D(acervo3D.dir,AVATAR_3D_MINI_OCULOS,v.frame);
      if (!a || a->w != 404 || a->h < 64 || a->h > 240 ||
          (v.frame != 10 && !colorirLentes3D(a,v.lens))) {
        SDL_FreeSurface(a);
        return 0;
      }
      SDL_FreeSurface(acervo3D.oculos);
      acervo3D.oculos = a;
      acervo3D.armacao = v.frame;
      acervo3D.lente = v.lens;
    }
    float escala = (p->largura*1.035f*.65f+p->pupilas*2.31f*.35f)*ajuste[v.frame]/acervo3D.oculos->w;
    float y = p->cy+ponte[v.frame];
    aplicarPeca3D(s,acervo3D.oculos,p->cx,y+3,escala,p->angulo,0,1);
    aplicarPeca3D(s,acervo3D.oculos,p->cx,y,escala,p->angulo,0,0);
  }
  if (v.jewel) {
    static const int alturas[] = {0,16,18,43,58,36,55,56,40,59,36,23,25,20,53,54},
                       ajuste[] = {0,8,9,6,6,6,6,5,5,6,10,10,12,10,6,6};
    _Static_assert(SDL_arraysize(alturas) == AVATAR_3D_BRINCOS && SDL_arraysize(ajuste) == AVATAR_3D_BRINCOS,
                   "Cada brinco precisa de altura e encaixe");
    if (acervo3D.joia != v.jewel) {
      SDL_Surface *a = imagemPequena3D(acervo3D.dir,AVATAR_3D_MINI_BRINCO,v.jewel);
      if (!a || a->h != 176 || a->w < 32 || a->w > 230) {
        SDL_FreeSurface(a);
        return 0;
      }
      SDL_FreeSurface(acervo3D.brinco);
      acervo3D.brinco = a;
      acervo3D.joia = v.jewel;
    }
    float h = alturas[v.jewel];
    for (int i = 0; i < 2; i++) {
      if (v.side && v.side != 1+i) continue;
      float x = i ? p->dx : p->ex, y = (i ? p->dy : p->ey)-ajuste[v.jewel]+h*.5f;
      aplicarPeca3D(s,acervo3D.brinco,x,y+2,h/acervo3D.brinco->h,0,i,1);
      aplicarPeca3D(s,acervo3D.brinco,x,y,h/acervo3D.brinco->h,0,i,0);
    }
  }
  return 1;
}

SDL_Surface *avatar_kit_compor_3d(const char *dirArte, NvLook3D v, int expressao) {
  const char *dir = dirArte ? dirArte : avatar_kit_dir_atual();
  if (!dir[0] || strlen(dir) >= sizeof acervo3D.dir ||
      !avatar_kit_valido_3d(v) || (unsigned)expressao >= AVATAR_3D_QUADROS) return NULL;
  int aceno = expressao == AVATAR_3D_ACENO;
  if (aceno) expressao = AVATAR_3D_REPOUSO;
  if (strcmp(dir,acervo3D.dir)) {
    liberarCache3D();
    snprintf(acervo3D.dir,sizeof acervo3D.dir,"%s",dir);
  }
  int chave = v.id*2 + v.cut/2;
  if (!acervo3D.folha || acervo3D.chave != chave) {
    char nome[32];
    snprintf(nome,sizeof nome,"%s%s",folhas3D[v.id],v.cut > 1 ? "x" : "");
    SDL_FreeSurface(acervo3D.folha);
    acervo3D.folha = carregarArte3D(dir,nome);
    if (!acervo3D.folha || acervo3D.folha->w != 1536 || acervo3D.folha->h != 1024) {
      liberarCache3D();
      return NULL;
    }
    acervo3D.chave = chave;
  }
  const Pontos3D *p = &pontos3D[v.id*AVATAR_3D_CORTES+v.cut];
  int dx = expressao ? p->delta[expressao*2-2] : 0, dy = expressao ? p->delta[expressao*2-1] : 0;
  SDL_Surface *rosto = criarTelaLimpa();
  if (!rosto) return NULL;
  int col = expressao ? expressao-1 : 2, row = v.cut%2;
  int x0 = dx < 0 ? -dx : 0, x1 = dx > 0 ? 512-dx : 512;
  for (int y = 0; y < 512; y++) {
    if (y+dy < 0 || y+dy >= 512) continue;
    memcpy(pixel3D(rosto,x0+dx,y+dy),pixel3D(acervo3D.folha,512*col+x0,512*row+y),
           (size_t)(x1-x0)*4);
  }
  if (aceno) {
    palpebras3D(rosto,p,row,v.id);
    v.iris = 0; // os olhos estão fechados
  }
  colorir3D(rosto,v,expressao,p,aceno);
  SDL_Surface *out = acessorios3D(rosto,v,p) ? criarTelaLimpa() : NULL;
  if (out) {
    float a = (v.pose-1)*.066f;
    float x = 256-p->cx, y = 256-p->topo;
    float cx = 256 + (x*cosf(a)-y*sinf(a))*p->escala;
    float cy = 256 + (x*sinf(a)+y*cosf(a))*p->escala;
    aplicarPeca3D(out,rosto,cx,cy,p->escala,a,0,0);
  }
  SDL_FreeSurface(rosto);
  return out;
}
