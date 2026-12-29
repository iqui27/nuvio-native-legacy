// Entrada real com permissões simuladas. Não abre perfis nem saída SDL.
// O controle compacto mantém sua própria suíte em novidades21.c.
#define main testeGuiaCompacto
#include "novidades21.c"
#undef main

static void abrir21(int nova,int temTv,int manual) {
  reduzido=manual; infantil=0; tv=temTv; mostrarGuia=1;
  if (nova) novidades21_abrir_nova(1200); else novidades21_abrir(1200);
  assert(rtNaTela() && rt.q.tela==RT_CAPA && rt.q.n==(temTv?8:7));
  assert(rt.q.capa==(nova?RT_PLATEIA:RT_LUZ) && !rt.tocava);
}
static void rtEstado(int tela,int foco) {
  if (!rtNaTela() || rt.q.tela!=tela || rt.q.foco!=foco)
    fprintf(stderr,"esperava %d / %d. Recebi %d / %d / %d.\n",tela,foco,guia.local.tela,rt.q.tela,rt.q.foco);
  assert(rtNaTela() && rt.q.tela==tela && rt.q.foco==foco);
}
static void executar(int n,SDL_Keycode key) { for(int i=0;i<n;i++) tecla(key); }
static void caminhos(void) {
  infantil=1; novidades21_abrir(900); esta(CAPA,VER); assert(!rtNaTela());
  infantil=0; mostrarGuia=0; tv=1; novidades21_abrir(1001);
  assert(!rt.q.temTv && rt.q.n==7 && rtPos(1)==-1);
  // Antes da escolha de perfil, o último perfil usado não filtra nem fecha o filme.
  infantil=1; mostrarGuia=1; tv=0; novidades21_abrir_antes(1100);
  assert(rtNaTela() && rt.q.temTv && rt.q.capa==RT_LUZ && !rt.q.novo);
  infantil=0; passo(.1f); infantil=1; passo(.1f);
  assert(rtNaTela() && guia.antes);
  novidades21_fechar(); assert(!guia.antes);
  abrir21(0,1,0);
  evento(SDL_KEYDOWN,SDLK_RETURN,0);
  evento(SDL_KEYDOWN,SDLK_RETURN,0);
  evento(SDL_KEYDOWN,SDLK_RETURN,1);
  evento(SDL_KEYUP,SDLK_RETURN,0);
  assert(rtReproduz() && rt.tocava);
  passo(1.375f); ok();
  assert(!rt.tocava && rt.q.pausado);
  float t=rt.q.tempo;
  passo(2); tecla(SDLK_e); ok();
  rtEstado(RT_DEMO,RT_ACAO); assert(rt.q.valor==1 && !rt.tocava);
  sair(); rtEstado(RT_FILME,RT_PAUSA); assert(rt.q.tempo==t);
  ok(); passo(1.625f); assert(rtMs()==3000);
  tecla(SDLK_UP); rtEstado(RT_FILME,RT_PASSO); assert(rt.q.ilha==2 && !rt.tocava);
  descer(); rtEstado(RT_FILME,RT_PASSO+1);
  ok(); assert(rtMs()==8000 && rtReproduz()); passo(3.5f); ok();
  t=rt.q.tempo;
  tecla(SDLK_c); dir();
  rtEstado(RT_INDICE,RT_CENA+1);
  ok(); passo(3); sair(); rtEstado(RT_INDICE,RT_CENA+1); assert(!rt.q.visto);
  ok(); passo(12); rtEstado(RT_INDICE,RT_CENA+1); assert(rt.q.visto==2);
  sair(); rtEstado(RT_FILME,RT_PAUSA); assert(rt.q.pausado && rt.q.tempo==t);
  ok();
  SDL_Event e={.type=SDL_WINDOWEVENT}; e.window.event=SDL_WINDOWEVENT_FOCUS_LOST;
  novidades21_evento(&e); passo(14);
  assert(rt.q.pausado && rt.q.tempo==t && !rt.tocava);
  ok(); tecla(SDLK_s); assert(!rt.tocava && rt.q.semSom); sair();
  assert(!novidades21_aberto());
  abrir21(1,0,0); assert(rt.q.semSom);
  tecla(SDLK_UP); tecla(SDLK_LEFT); rtEstado(RT_CAPA,RT_SOM); ok();
  assert(!rt.q.semSom && !rt.tocava);
  descer(); ok(); assert(rt.tocava);
  passo(12.125f); assert(rt.q.cap==2 && rtMs()==18125);
  tecla(SDLK_1); passo(11.99f); assert(n21somGanhoTeste<4);
  dir(); assert(rt.q.cap==2 && rtReproduz() && n21somGanhoTeste==RT_NIVEL);
  assert(rt.inicioSom==24000);
  passo(11.98f); assert(n21somGanhoTeste<5);
  tecla(SDLK_LEFT); assert(rt.q.cap==0 && rtMs()==0 && n21somGanhoTeste==RT_NIVEL);
  sair();
}
static void indiceRitmo(void) {
  for (int m=0;m<=1;m++) for (int tvLigada=0;tvLigada<=1;tvLigada++) {
    abrir21(1,tvLigada,m); dir(); ok();
    for (int i=0;i<rt.q.n;i++) {
      int cap=rt.q.ordem[i];
      rtEstado(RT_INDICE,RT_CENA+cap);
      descer(); ok(); rtEstado(RT_DEMO,RT_ACAO);
      int n[]={2,2,3,3,5,5,2,2};
      executar(n[cap],SDLK_RETURN); assert(rt.q.valor==0);
      if (cap==5) {
        dir(); assert(rt.q.valor==1); descer(); tecla(SDLK_LEFT); assert(rt.q.luz==1);
        descer(); dir(); assert(rt.q.brilho==2);
      }
      if (cap==7) {
        dir(); ok(); assert(rt.q.segundosDemo==3849);
        ok(); assert(rt.q.segundosDemo==3859);
      }
      sair(); rtEstado(RT_INDICE,RT_TESTAR); tecla(SDLK_UP);
      rtEstado(RT_INDICE,RT_CENA+cap); ok();
      assert(rt.q.avulso && rt.q.cap==cap);
      if (m) { passo(90); assert(!rt.tocava && rt.q.passo==0); executar(3,SDLK_RETURN); }
      else passo(12);
      rtEstado(RT_INDICE,RT_CENA+cap); assert(rt.q.visto&(1<<cap));
      dir();
    }
    sair(); rtEstado(RT_CAPA,RT_CAPITULOS);
    sair(); assert(!novidades21_aberto());
  }
}
static void mural(void) {
  for (int i=0;i<2;i++) {
    abrir21(0,i,0); ok();
    int duracao=i?54:48;
    assert(rt.q.rapido && rt.q.duracao==duracao);
    // Simula a UI limitada a 50 ms mesmo num painel que entrega 15 fps.
    for (int j=1;j<=duracao*15;j++) {
      novidades21_atualizar(.05f,1200+(Uint32)(j*1000/15));
      if (j<duracao*15) assert(rtReproduz() && fabs(rt.q.tempo-j/15.0)<.0015);
    }
    rtEstado(RT_MURAL,RT_EXPLORAR); assert(!rt.tocava && rt.q.tempoTela>=2.3f);
    ok(); ok(); rtEstado(RT_DETALHE,RT_VOLTAR);
    dir(); ok(); assert(rt.q.destaque==rt.q.mural[rt.q.numDestaques-1]);
    dir(); ok(); assert(rt.q.destaque==rt.q.mural[0]);
    int total=rt.q.numDestaques;
    for (int j=0;j<total;j++) { assert(rt.q.destaque==rt.q.mural[j]); ok(); }
    sair(); rtEstado(RT_MURAL,RT_DESTAQUE+rt.q.mural[0]);
    sair(); dir(); dir(); rtEstado(RT_MURAL,RT_EXTRAS); ok();
    assert(guia.local.tela==INDICE);
    sair(); rtEstado(RT_MURAL,RT_EXTRAS); sair(); assert(!novidades21_aberto());
  }
}
static void fimContinuo(void) {
  for (int vivo=0;vivo<=1;vivo++) {
    for (int nova=0;nova<=1;nova++) {
      for (int caminho=0;caminho<3;caminho++) {
        abrir21(nova,vivo,0); ok();
        for (int i=0;i<rt.q.n;i++) passo(6);
        assert(rt.q.cap==7 && rtReproduz());
        passo(5.38f);
        assert(!rtMuralPronto(&rt.q));
        int anterior=geracao;
        passo(.12f);
        assert(rtMuralPronto(&rt.q) && geracao!=anterior);
        int ultimo=geracao;
        if (!caminho) {
          passo(.51f);
          rtEstado(RT_MURAL,RT_EXPLORAR);
          assert(ultimo==geracao && rt.q.tempoTela>=2.3f);
          ok();
        } else if (caminho==1) {
          ok(); // O primeiro OK já seleciona a peça, sem pausar o filme.
        } else {
          dir(); rtEstado(RT_MURAL,RT_CAPITULOS);
          tecla(SDLK_LEFT); ok();
        }
        assert(!rt.tocava && rt.q.visto==(vivo?255:253));
        rtEstado(RT_MURAL,RT_DESTAQUE+rt.q.mural[0]);
        ok(); rtEstado(RT_DETALHE,RT_VOLTAR);
        sair(); rtEstado(RT_MURAL,RT_DESTAQUE+rt.q.mural[0]);
        novidades21_fechar();
      }
    }
    abrir21(0,vivo,0); tecla(SDLK_m);
    rtEstado(RT_MURAL,RT_EXPLORAR);
    assert(rt.q.tempoTela<.01f);
    novidades21_fechar();
  }
}
static void acessibilidade(void) {
  abrir21(1,1,0);
  tecla(SDLK_UP); ok(); rtEstado(RT_CAPA,RT_OPCAO); ok();
  assert(rt.q.reduzido && rt.q.manual);
  descer(); ok(); assert(rt.q.manual);
  descer(); ok(); assert(rt.q.contraste);
  descer(); ok(); assert(rt.q.semSom);
  ok(); sair(); descer(); ok();
  assert(rt.q.manual && !rt.tocava); executar(24,SDLK_RETURN);
  rtEstado(RT_MURAL,RT_EXPLORAR); assert(rt.q.visto==255);
  abrir21(0,0,1); tecla(SDLK_r);
  assert(rt.q.reduzido); ok(); executar(21,SDLK_RETURN);
  rtEstado(RT_MURAL,RT_EXPLORAR); assert(rt.q.visto==253);
  abrir21(0,1,0); ok(); passo(4); reduzido=1; passo(.1f);
  assert(!rt.tocava && rt.q.manual);
  infantil=1; passo(.05f); assert(!novidades21_aberto()); infantil=0;
}
static void invariantes(void) {
  if (!novidades21_aberto()) { assert(!rt.tocava); return; }
  if (!rtNaTela()) { assert(!rt.tocava); verificar(); return; }
  const R21Quadro *q=&rt.q;
  assert(q->n==7 || q->n==8);
  assert(q->tempo>=0 && q->tempo<q->duracao && q->tempoCap>=0 && q->tempoCap<=12);
  assert(rt.nivel>=0 && rt.nivel<=RT_MAX_PILHA && q->pos>=0 && q->pos<q->n);
  assert(q->passo>=0 && q->passo<3 && q->cap==q->ordem[q->pos]);
  assert(q->temTv || q->cap!=1);
  assert(!rt.tocava || (rtReproduz() && !q->semSom && !q->reduzido));
  assert(!q->reduzido || q->manual);
  assert(!q->rapido || (!q->manual && !q->avulso && q->tela==RT_FILME));
  assert(q->duracao==(q->rapido?rtDuracaoRapida(q):q->n*12));
  if (q->tela==RT_DETALHE) assert(rtmPosicao(q,q->destaque)>=0);
  int v[8],n=rtAcoes(v);
  for (int i=0;i<n;i++) if (v[i]==q->foco) return;
  if (!q->ilha) {
    if (q->tela==RT_MURAL && rtEhPeca(q->foco)) { assert(rtmPosicao(q,q->foco-RT_DESTAQUE)>=0); return; }
    if (q->tela==RT_CAPA || q->tela==RT_INDICE) {
      if (q->foco==RT_SOM || q->foco==RT_RELOGIO || (rtEhCapa(q->foco) && q->cap==q->foco-RT_CENA)) return;
    }
    if (q->tela==RT_FILME && q->foco==RT_SOM) return;
  }
  fprintf(stderr,"Foco inválido %d na tela %d com ilha %d e capítulo %d\n",q->foco,q->tela,q->ilha,q->cap);
  assert(0);
}
static void relogioMusical(void) {
  // Um dispositivo pode entregar menos ou mais amostras que o esperado.
  // Percorre os oito capítulos, com quadros a 15, 30 e 60 fps.
  static const int fps[]={15,30,60};
  for (int f=0;f<3;f++) for (int taxa=90;taxa<=110;taxa+=2) {
    abrir21(0,1,0);
    if (taxa%4) ok(); else tecla(SDLK_1);
    const double dt=1./fps[f];
    for (int i=1;;i++) {
      // Simula a posição publicada em blocos de 512 amostras a 48 kHz.
      int cursor=(int)((int)(dt*i*taxa/100*48000/512)*512/48.);
      if (cursor>=rt.q.duracao*1000-100) break;
      double avanco=rtIntervalo(dt,cursor);
      assert(avanco>=.875*dt && avanco<=1.125*dt);
      rtPosicionar(rt.relogio+avanco);
      assert(abs(rtMs()-cursor)<50);
    }
    assert(rtIntervalo(dt,-1)==dt);
    assert(rtIntervalo(.5,100)==.5);
    for(int i=0;i<50;++i) assert(rtIntervalo(dt,1300)==dt);
    novidades21_fechar();
  }
}

static void aurora(void) {
  for (int tvLivre=0;tvLivre<2;tvLivre++) {
    abrir21(1,tvLivre,0); ok();
    assert(rtIntroducao(&rt.q) && rtMs()==0);
    passo(2.125f); ok(); passo(4);
    assert(rtMs()==2125 && rt.q.pausado && rtIntroducao(&rt.q));
    tecla(SDLK_c); ok();
    assert(!rt.q.rapido && rt.q.avulso && rtMs()==0);
    sair(); sair(); ok();
    assert(rtIntroducao(&rt.q) && rtMs()==2125);
    dir(); assert(rt.q.cap==0 && rtMs()==6000 && !rtIntroducao(&rt.q));
    tecla(SDLK_LEFT); assert(rtIntroducao(&rt.q) && rtMs()==0);
    dir(); assert(rt.q.cap==0 && rtMs()==6000);
    for (int i=0;i<rt.q.n;i++) {
      if (i) dir();
      int cap=i+(!tvLivre && i>0);
      assert(rt.q.cap==cap && rtMs()==(cap+1)*6000);
      passo(2.2f); assert(rt.q.passo==1);
      passo(2); assert(rt.q.passo==2);
    }
    passo(2); rtEstado(RT_MURAL,RT_EXPLORAR); assert(!rt.tocava);
    abrir21(0,tvLivre,0);ok();passo(1.2f);
    tecla(SDLK_r);assert(rt.q.manual && !rt.q.rapido && rtMs()==0);
    executar(rt.q.n*3,SDLK_RETURN);rtEstado(RT_MURAL,RT_EXPLORAR);
    abrir21(0,tvLivre,0);ok();passo(10.8f);
    assert(rt.q.passo==2 && rt.q.rapido);
    tecla(SDLK_a);descer();ok();sair();
    assert(rt.q.manual && !rt.q.rapido && rt.q.passo==2);
    novidades21_fechar();
  }
}

static void aleatorio(void) {
  const SDL_Keycode k[]={SDLK_RIGHT,SDLK_LEFT,SDLK_UP,SDLK_DOWN,SDLK_RETURN,SDLK_RETURN,SDLK_RETURN,
    SDLK_ESCAPE,SDLK_RETURN,SDLK_e,SDLK_a,SDLK_c,SDLK_m,SDLK_s,SDLK_ESCAPE,SDLK_r,SDLK_t,SDLK_v,
    SDLK_BACKSPACE,SDLK_SPACE,SDLK_0,SDLK_SELECT,SDLK_AUDIOPLAY,SDLK_6,SDLK_RIGHT,SDLK_8,SDLK_ESCAPE};
  uint32_t r=1119;
  for (int i=0;i<120000;i++) {
    r=r*1664525u+1013904223u;
    if (!novidades21_aberto()) abrir21(r&1,!!(r&2),!(r&12));
    tecla(k[(r>>12)%SDL_arraysize(k)]);
    if (r%131==0) reduzido=!reduzido;
    passo(r%101==0?13.3f:.11f); invariantes();
  }
}
int main(void) {
  caminhos(); indiceRitmo(); mural(); fimContinuo(); acessibilidade(); aurora(); relogioMusical(); aleatorio();
  novidades21_liberar();
  puts("ritmo21: 8/7 capítulos, 24/21 passos, 15 fps, demonstrações, mural, áudio, 120.000 comandos OK");
  return 0;
}
