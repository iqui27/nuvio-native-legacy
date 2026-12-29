// Aurora · fundo de seda em meia resolução, pontos em perspectiva e marca de vidro.
// O programa só nasce quando o Fluxo 00 o usa. O descarte acompanha o contexto GL.
#include "gfx_aurora.h"

static const char *AU_SEDA_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 vUv;\n"
  "uniform vec4 A, B, C;\n"
  "uniform float alpha;\n"
  "float gauss(float x) { return exp2(-x*x); }\n"
  "float haze(float x) { return 1.0/(1.0+x*x); }\n"
  "float hash(vec2 p) {\n"
  "  vec3 v=fract(p.xyx*vec3(.1031,.1030,.0973));\n"
  "  v+=dot(v,v.yzx+33.33);\n"
  "  return fract((v.x+v.y)*v.z);\n"
  "}\n"
  "float noise(vec2 p) {\n"
  "  vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);\n"
  "  return mix(mix(hash(i),hash(i+vec2(1.,0.)),f.x),\n"
  "             mix(hash(i+vec2(0.,1.)),hash(i+1.),f.x),f.y);\n"
  "}\n"
  "vec3 gauze(float x,float y,float bias,float fold,float height,vec3 base,vec3 edge) {\n"
  "  float q=x+bias;\n"
  "  float h=height*(.48+.41*sin(4.7*q+fold)+.18*cos(8.3*q-fold));\n"
  "  float d=y + h + .035*sin(7.*q+fold);\n"
  "  float w=.06+.052*cos(4.*q+.55*fold);\n"
  "  float wide=haze(d/(w+.095));\n"
  "  float petal=gauss(d/(.009+w+.02*sin(3.6*q)));\n"
  "  float rim=gauss((d-.01)/(.002+.16*w));\n"
  "  float thread=gauss((d-.013)/(.0016+.024*w));\n"
  "  float bands=.5+.5*cos(d*85.+1.8*sin(4.*q+fold));\n"
  "  float stria=gauss(d/(.041+w))*bands;\n"
  "  return (.34*wide+.23*petal+.040*stria)*base + (.23*rim+.20*thread)*edge;\n"
  "}\n"
  "void main(){\n"
  "  float t=A.x,z=A.y;\n"
  "  vec2 p=mat2(A.z,-A.w,A.w,A.z)*((vUv-B.xy)*vec2(1.7777778,1.));\n"
  "  float x=p.x,y=p.y,r=length(p);\n"
  "  float breathe=.56*sin(1.3*t)+.31*z;\n"
  "  float ph=.31*t+.175*z;\n"
  "  vec2 n=p*vec2(2.9,5.8)+vec2(-.23*ph,.08*ph);\n"
  "  float cloud=noise(n)*.66+noise(n*2.4+.365*ph)*.24+noise(n*5.3-.29*ph)*.1;\n"
  "  float mist=.71+.64*(cloud-.42);\n"
  "  float hot=clamp(.42+.60*x+.25*sin(2.7*x+.84*ph)+.28*C.x,0.,1.);\n"
  "  vec3 blue=vec3(.055,.32,.94);\n"
  "  vec3 violet=mix(vec3(.37,.071,.72),vec3(.75,.088,.44),.36+.31*C.x);\n"
  "  vec3 rose=vec3(.99,.32,.26);\n"
  "  vec3 cold=mix(vec3(.056,.68,1.),blue,smoothstep(-1.,.12,x));\n"
  "  vec3 c=mix(cold,violet,hot);\n"
  "  vec3 light=mix(vec3(.25,.81,1.),vec3(.98,.49,.94),hot);\n"
  "  vec3 dawn=mix(violet,rose,clamp(.96*hot+.22*C.x,0.,1.));\n"
  "  vec3 col=vec3(.007,.009,.035);\n"
  "  col+=.105*vec3(.41,.3,.84)*gauss((y-.12*x+.17*cloud)*1.96)*mist;\n"
  "  col+=.28*c*gauss((y+.38*x-.06)*2.5)*mist;\n"
  "  col+=.11*dawn*gauss(length((p-vec2(.25,.04))*vec2(2.45,3.6)))*mist;\n"
  "  // Onda larga ao fundo, com o contorno de uma segunda superfície na frente.\n"
  "  float shape=.78+.55*r;\n"
  "  float a=y+.29*x+.063*sin(4.9*x-.69*ph)+.041*sin(8.3*x+ph);\n"
  "  float b=y+.24*x-.061*cos(4.4*x+1.16*ph)-.145*sin(2.*x-breathe);\n"
  "  float g=y-.24*x+.11*sin(4.5*x-.83*ph)+.18*cos(1.8*x+.3*ph);\n"
  "  float hand=clamp(.58+.39*sin(5.3*x+ph)+.04*breathe,0.,1.);\n"
  "  vec3 flows=gauze(x,a,.11*ph,ph,.10*shape,c,light)*(.42+.51*hand);\n"
  "  flows+=gauze(x,b,-.17*ph,-1.3*ph,-.105*shape,mix(cold,dawn,hot),light)*(.77-.45*hand);\n"
  "  flows+=gauze(x,g,.08*ph,1.02*ph,.067*shape,mix(blue,dawn,hot),light)*(.22+.31*hot);\n"
  "  col+=B.z*flows*mist;\n"
  "  float core=.035+.04*B.w;\n"
  "  col+=B.w*(vec3(.18,.36,.91)*haze(r/.24)+vec3(.52,.56,1.)*gauss(r/core));\n"
  "  col+=light*(B.w*.7)*gauss(p.y/(.00095+.004*B.w))*gauss(x/.47);\n"
  "  col+=B.w*vec3(.93,.85,.75)*gauss(r/.016);\n"
  "  col=1.-exp2(-1.44*col);\n"
  "  vec2 k=vUv-.5;\n"
  "  col*=clamp(1.05-.99*dot(k,k),.28,1.);\n"
  "  col+=.009*(hash(floor(vUv*vec2(1152.,648.)))-.5);\n"
  "  gl_FragColor=vec4(col,alpha);\n"
  "}\n";

static const char *AU_PONTOS_VS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "attribute vec2 aPos;\n"
  "attribute vec2 aUv;\n"
  "attribute vec4 aTint;\n"
  "uniform vec2 uTela;\n"
  "varying vec4 color;\n"
  "varying vec2 uv;\n"
  "void main(){\n"
  "  uv=aUv;\n"
  "  color=aTint;\n"
  "  gl_Position=vec4(aPos.x/uTela.x*2.-1.,1.-aPos.y/uTela.y*2.,0.,1.);\n"
  "}\n";

static const char *AU_PONTOS_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 uv;\n"
  "varying vec4 color;\n"
  "void main(){\n"
  "  float q=dot(uv,uv);\n"
  "  float halo=exp2(-q*4.5)*.22;\n"
  "  float spine=exp2(-q*32.);\n"
  "  float w=halo+spine;\n"
  "  gl_FragColor=vec4(mix(color.rgb,vec3(1.),.31*spine),w*color.a);\n"
  "}\n";

static const char *AU_MARCA_FS =
  NV_GLSL_PREFIXO
  "#ifdef GL_ES\nprecision highp float;\n#endif\n"
  "varying vec2 vUv;\n"
  "uniform vec4 A, B;\n"
  "uniform float alpha;\n"
  "float v2(vec2 a){return dot(a,a);}\n"
  "float bean(vec2 p) {\n"
  "  // Contorno da marca do Nuvio. As duas metades compartilham a lateral.\n"
  "  p.y=abs(p.y);\n"
  "  vec2 v=p-vec2(-.345,.456),s=vec2(.767,-.456);\n"
  "  float d=v2(v-s*clamp(dot(v,s)/v2(s),0.,1.));\n"
  "  float e=v2(vec2(v.x,max(v.y,0.)));\n"
  "  float side=max(-v.x,dot(v,vec2(-s.y,s.x)));\n"
  "  return sqrt(min(d,e))*sign(side)-.242;\n"
  "}\n"
  "float sq(float x){ return exp2(-x*x); }\n"
  "vec3 material(vec2 p,float d){\n"
  "  vec3 cold=vec3(.025,.67,1.),deep=vec3(.10,.32,.985),violet=vec3(.54,.094,1.);\n"
  "  vec3 face=mix(cold,deep,smoothstep(-.79,.09,p.x+.46*p.y));\n"
  "  face=mix(face,violet,smoothstep(-.30,.6,p.x-.21*p.y));\n"
  "  float b=clamp(1.+d/.11,0.,1.);\n"
  "  vec2 grad=vec2(bean(p+vec2(.004,0.))-d,bean(p+vec2(0.,.004))-d);\n"
  "  vec2 normal=grad*inversesqrt(dot(grad,grad)+.0000001);\n"
  "  float f=dot(normal,vec2(-.62,-.78));\n"
  "  float h=1.-smoothstep(-.5,-.13,p.y+.36*p.x-.095*sin(4.5*p.x));\n"
  "  face*=.88+.11*cos(3.4*p.x-p.y)+.15*b;\n"
  "  face+=h*vec3(.22,.17,.29);\n"
  "  face=mix(face,face*vec3(.25,.24,.64),b*b*(.6-.36*f));\n"
  "  face+=vec3(.33,.66,1.)*sq((d+.025)*44.)*max(0.,f);\n"
  "  face+=vec3(.67,.81,1.)*sq((d+.005)*195.)*(.35+.6*abs(f));\n"
  "  float bend=bean((p-vec2(.044,.027))*1.077);\n"
  "  face+=vec3(.19,.22,.29)*sq((bend+.048)*16.)*h;\n"
  "  face+=vec3(.18,.22,.33)*sq((p.x+p.y*.66-B.x)*5.)*(.25+.86*b);\n"
  "  return face;\n"
  "}\n"
  "void main(){\n"
  "  vec2 w=(vUv-.5)*2.;\n"
  "  vec2 q=mat2(A.z,-A.w,A.w,A.z)*w;\n"
  "  float cs=A.x,sn=A.y;\n"
  "  float thick=.105;\n"
  "  float persp=max(.64,1.-q.x*.22*sn);\n"
  "  float bx=sn*thick;\n"
  "  vec2 p=vec2((q.x-bx)/max(.025,cs),q.y)*persp;\n"
  "  float d=bean(p);\n"
  "  vec2 side=vec2((q.x+bx)/max(.025,cs),q.y)*persp;\n"
  "  float f=bean(side);\n"
  "  // A espessura do vidro cobre a projeção entre as duas faces.\n"
  "  float xcl=clamp(-.345,min(p.x,side.x),max(p.x,side.x));\n"
  "  float hull=min(min(d,f),bean(vec2(xcl,p.y)));\n"
  "  float aa=B.y/max(.20,cs);\n"
  "  vec3 tint=mix(vec3(.055,.075,.51),vec3(.22,.8,1.),.5+.45*sin(6.*q.y-1.7));\n"
  "  vec3 edge=tint*(.64+.23*cos(7.4*q.y+1.8)+.035*cos(24.*q.y))+.26*sq((hull+.009)*112.);\n"
  "  vec3 face=material(p,d);\n"
  "  float front=1.-smoothstep(-aa,aa,d);\n"
  "  vec3 outColor=mix(edge,face,front);\n"
  "  gl_FragColor=vec4(outColor,alpha*(1.-smoothstep(-aa,aa,hull)));\n"
  "}\n";

enum { AU_SEDA, AU_PONTOS, AU_MARCA, AU_PROGRAMAS };
typedef struct {
  GLuint id;
  GLint tela, a, b, c, alfa;
  int falha;
} AuPrograma;
static AuPrograma auProg[AU_PROGRAMAS];
static GLuint auVbo;
static GfxMini auFundo;
static GfxAurora auUltimoCeu;
static int auTemCeu;
static void auroraLiberar(void) {
  for (int i=0;i<AU_PROGRAMAS;i++) if (auProg[i].id) glDeleteProgram(auProg[i].id);
  memset(auProg,0,sizeof auProg);
  if (auVbo) glDeleteBuffers(1,&auVbo);
  auVbo=0;
  gfx_mini_liberar(&auFundo);
  auTemCeu=0;
}
static int auMontar(int tipo) {
  AuPrograma *p=&auProg[tipo];
  if (p->id) return 1;
  if (p->falha) return 0;
  GLuint vs=compila(GL_VERTEX_SHADER,tipo==AU_PONTOS?AU_PONTOS_VS:FLUXO_VS);
  GLuint fs=compila(GL_FRAGMENT_SHADER,tipo==AU_SEDA?AU_SEDA_FS:tipo==AU_MARCA?AU_MARCA_FS:AU_PONTOS_FS);
  GLuint id=glCreateProgram();
  if (id && vs && fs) {
    glAttachShader(id,vs); glAttachShader(id,fs);
    glBindAttribLocation(id,0,"aPos"); glBindAttribLocation(id,1,"aUv");
    if (tipo==AU_PONTOS) glBindAttribLocation(id,2,"aTint");
    linkOcorreu=1;
    glLinkProgram(id);
  }
  if (vs) glDeleteShader(vs);
  if (fs) glDeleteShader(fs);
  GLint ok=0;
  if (id) glGetProgramiv(id,GL_LINK_STATUS,&ok);
  if (ok && !auVbo) glGenBuffers(1,&auVbo);
  if (!ok || !auVbo) {
    if (id) {
      char log[512]={0};
      glGetProgramInfoLog(id,sizeof log,NULL,log);
      fprintf(stderr,"Aurora GL %d • %s\n",tipo,log);
      glDeleteProgram(id);
    }
    p->falha=1;
    return 0;
  }
  p->id=id; p->tela=glGetUniformLocation(id,"uTela");
  p->alfa=glGetUniformLocation(id,"alpha");
  p->a=glGetUniformLocation(id,"A"); p->b=glGetUniformLocation(id,"B");
  p->c=glGetUniformLocation(id,"C");
  return 1;
}
static void auIniciar(int tipo) {
  if (dinPendente) dinDescarregar();
  if (ambPendente) gfx_ambiente_descarregar();
  glUseProgram(auProg[tipo].id); progAtual=-1;
  ++gfx_n_rect; ++gfx_n_prog;
  glUniform2f(auProg[tipo].tela,uTelaW,uTelaH);
  glBindBuffer(GL_ARRAY_BUFFER,auVbo);
  glEnableVertexAttribArray(1);
  GLsizei passo=(GLsizei)((tipo==AU_PONTOS?8:4)*sizeof(GLfloat));
  glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,passo,(const void *)0);
  glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,passo,(const void *)(2*sizeof(GLfloat)));
}
static void auFim(void) {
  glDisableVertexAttribArray(1);
  glBindBuffer(GL_ARRAY_BUFFER,quadVbo);
  glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,(const void *)0);
  ambIntacta=0;
}
static GfxRect auTela(GfxRect r) {
  GFX_TR_RECT(r.x,r.y,r.w,r.h);
  if (escAtiva!=1) { r.x*=escAtiva; r.y*=escAtiva; r.w*=escAtiva; r.h*=escAtiva; }
  return r;
}
static void auRetangulo(GfxRect r,int tipo,float alfa) {
  float x=r.x,y=r.y,u=x+r.w,v=y+r.h;
  const GLfloat vert[16]={x,y,0,0,u,y,1,0,x,v,0,1,u,v,1,1};
  glUniform1f(auProg[tipo].alfa,alfa);
  glBufferData(GL_ARRAY_BUFFER,sizeof vert,vert,GL_STREAM_DRAW);
  glDrawArrays(GL_TRIANGLE_STRIP,0,4);
  auFim();
}
int gfx_aurora_marca(GfxRect r,float giro,float rolar,float brilho,float alfa) {
  if (alfa<=.001f || r.w<1 || r.h<1 || gfx_opacidade_grupo<=0) return 1;
  if (!auMontar(AU_MARCA)) return 0;
  r=auTela(r);
  auIniciar(AU_MARCA);
  glUniform4f(auProg[AU_MARCA].a,cosf(giro),sinf(giro),cosf(rolar),sinf(rolar));
  glUniform4f(auProg[AU_MARCA].b,brilho,2.f/fmaxf(1,r.h),0,0);
  auRetangulo(r,AU_MARCA,alfa*gfx_opacidade_grupo);
  return 1;
}
int gfx_aurora(GfxRect r,const GfxAurora *p,float alfa) {
  if (alfa<=.001f || r.w<1 || r.h<1 || gfx_opacidade_grupo<=0) return 1;
  if (!auMontar(AU_SEDA)) return 0;
  int larg=gfx_efeitos_minimos()?512:960,alt=larg*9/16;
  // Na pausa e nos quadros repetidos da capa, basta compor a textura
  // anterior. O relevo das estrelas continua separado do fundo.
  if (!auFundo.fbo || auFundo.w!=larg || auFundo.h!=alt) auTemCeu=0;
  int mini=!gfx_mini_ativo() && gfx_mini_alvo(&auFundo,larg,alt);
  if (mini && auTemCeu && memcmp(&auUltimoCeu,p,sizeof *p)==0) {
    gfx_mini_desenhar(&auFundo,r,0,alfa);
    return 1;
  }
  GfxRect plano=r;
  if (mini) {
    gfx_mini_comecar(&auFundo,0,0,1);
    plano=(GfxRect){0,0,(float)larg,(float)alt};
  }
  auIniciar(AU_SEDA);
  glUniform4f(auProg[AU_SEDA].a,p->t,p->viagem,cosf(p->giro),sinf(p->giro));
  glUniform4f(auProg[AU_SEDA].b,p->x,p->y,p->intensidade,p->luz);
  glUniform4f(auProg[AU_SEDA].c,p->acento,0,0,0);
  auRetangulo(auTela(plano),AU_SEDA,mini?1:alfa*gfx_opacidade_grupo);
  if (mini) {
    gfx_mini_terminar();
    auUltimoCeu=*p; auTemCeu=1;
    gfx_mini_desenhar(&auFundo,r,0,alfa);
  }
  return 1;
}

// Um cilindro de estrelas em coordenadas do mundo. A projeção de cada centro
// em dois instantes dá direção e comprimento do rastro, inclusive em uma pausa.
enum { AU_N = 2400, AU_LOTE = 384 };
typedef struct { float x,y,z,raio,forca,fase; unsigned char cor; } AuEstrela;
static AuEstrela auCeu[AU_N];
static unsigned auSemente=17;
static float auAmostra(void) {
  auSemente=auSemente*1664525u+1013904223u;
  return (float)(auSemente>>8)*(1.f/16777216.f);
}
static void auGerar(void) {
  if (auCeu[0].raio>0) return;
  for (int i=0;i<AU_N;i++) {
    float theta=6.2831853f*auAmostra(),rho=5.25f*sqrtf(auAmostra());
    AuEstrela *s=auCeu+i;
    s->x=cosf(theta)*rho; s->y=sinf(theta)*rho*.61f;
    if (i%5==0) s->y=-.26f*s->x+s->y*.31f;
    s->z=auAmostra()*8; s->fase=auAmostra()*6.2831853f;
    float brilho=auAmostra(); brilho*=brilho*brilho;
    s->raio=.55f+1.55f*brilho;
    s->forca=.28f+.69f*brilho; s->cor=(unsigned char)(auAmostra()*5);
  }
}
static GLfloat auLote[AU_LOTE*6*8];
static void auEnviar(int n) {
  glBufferData(GL_ARRAY_BUFFER,(GLsizeiptr)(n*6*8*sizeof(GLfloat)),auLote,GL_STREAM_DRAW);
  glDrawArrays(GL_TRIANGLES,0,n*6);
}
void gfx_aurora_estrelas(GfxRect r,const GfxAurora *p,float alfa) {
  static const float cores[5][3]={
    {.33f,.67f,1},{.74f,.81f,1},{.95f,.96f,1},{.63f,.47f,1},{1,.72f,.83f}
  };
  alfa*=p->estrelas*gfx_opacidade_grupo;
  if (alfa<=.001f || r.w<1 || r.h<1 || !auMontar(AU_PONTOS)) return;
  auGerar();
  r=auTela(r);
  float vx=r.x+p->x*r.w,vy=r.y+p->y*r.h;
  float cs=cosf(p->giro),sn=sinf(p->giro),base=r.h/1080.f;
  int n=0,fim=gfx_efeitos_minimos()?720:AU_N;
  auIniciar(AU_PONTOS);
  glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE,GL_ZERO,GL_ONE);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2,4,GL_FLOAT,GL_FALSE,8*(GLsizei)sizeof(GLfloat),(const void *)(4*sizeof(GLfloat)));
  for (int i=0;i<fim;i++) {
    AuEstrela s=auCeu[i];
    float z=s.z-p->viagem;
    z+=8.f*ceilf((.03f-z)*.125f);
    float zoom=r.h/z;
    float dx=(cs*s.x-sn*s.y)*zoom,dy=(sn*s.x+cs*s.y)*zoom;
    float cx=vx+dx,cy=vy+dy;
    float inv=1/fmaxf(1,sqrtf(dx*dx+dy*dy));
    float aura=base*s.raio*(1.7f+6.8f/(z+1.1f));
    float along=aura+fminf(.30f*r.w,p->velocidade*.021f*zoom/(inv*r.h));
    if (cx+along<r.x || cy+along<r.y || cx-along>r.x+r.w || cy-along>r.y+r.h) continue;
    float k=(.82f+.18f*cosf(s.fase+2.3f*p->t))*fminf(1,8.03f-z)*fminf(1,z*1.5f);
    float op=alfa*s.forca*k*fminf(1,(1.55f+3.8f/z)*.46f);
    if (op<.012f) continue;
    const float *rgb=cores[s.cor];
    dx*=inv; dy*=inv;
    GLfloat *v=auLote+n*48;
    static const float uv[12]={-1,-1,1,-1,-1,1,1,-1,1,1,-1,1};
    for (int j=0;j<6;j++) {
      float a=uv[j*2],b=uv[j*2+1];
      *v++=cx+dx*a*along-dy*b*aura;
      *v++=cy+dy*a*along+dx*b*aura;
      *v++=a; *v++=b;
      *v++=rgb[0]; *v++=rgb[1]; *v++=rgb[2]; *v++=op;
    }
    if (++n==AU_LOTE) { auEnviar(n); n=0; }
  }
  if (n) auEnviar(n);
  glDisableVertexAttribArray(2);
  glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
  auFim();
}
