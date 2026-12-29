// Guia do Fluxo 00. A apresentação e os testes usam somente estado local.
// Um lugar guarda a posição do filme e o foco para a volta da demonstração.
#include "ritmo21_palco.h"
#include "ritmo21_destaques.inc"
#include "novidades21_audio.inc"

enum { RT_MAX_PILHA = 6, RT_MS_CENA = 12000, RT_NIVEL = 79,
       RT_ABERTURA = 6, RT_RESUMO = 6 };
typedef struct {
  R21Quadro q, pilha[RT_MAX_PILHA];
  int nivel, perfil, reducaoSistema, manualAntes, topoAntes, direto;
  int tocava, estadoSom, perdeuSom, inicioSom;
  uint64_t identidade;
  double relogio, atrasoSom;
  float tempoClick, fracao;
  int click, proximoIcone;
} Ritmo21;
static Ritmo21 rt;
static int rtMudo; // Só para esta execução. Não grava nas preferências do perfil.
#if defined(NV_SHOT_HOOKS) || defined(NV_N21_SO_CONTROLE)
#if defined(NV_SHOT_HOOKS)
static int rtSemComandos;
void novidades21_teste_sem_comandos(int sim) { rtSemComandos=!!sim; }
#endif
static int rtCompacto;
void novidades21_teste_compacto(int sim) { rtCompacto = !!sim; }
#endif

static int rtNaTela(void) { return guia.local.tela == RITMO; }
static int rtDoFilme(void) { return rt.q.tela == RT_FILME; }
static int rtReproduz(void) {
  return rtNaTela() && rtDoFilme() && !rt.q.pausado && !rt.q.manual && !rt.q.ilha;
}
static int rtPos(int cap) {
  for (int i=0; i<rt.q.n; ++i) if (rt.q.ordem[i] == cap) return i;
  return -1;
}
static int rtEhCapa(int id) { return id >= RT_CENA && id < RT_CENA+8; }
static int rtEhPeca(int id) { return id >= RT_DESTAQUE && id < RT_DESTAQUE+52; }
static int rtTemDemoDuplo(void) { return rt.q.cap == 7; }
static int rtDoIndice(void) {
  return rt.nivel && rt.pilha[rt.nivel-1].tela == RT_INDICE;
}
// Na capa, Ver novidades abre a edição de 54 s. Capítulos e leitura
// manual preservam os 12 s de cada exemplo, sem a viagem de abertura.
static int rtDuracaoRapida(const R21Quadro *q) {
  return RT_ABERTURA+q->n*RT_RESUMO;
}
static int rtIntroducao(const R21Quadro *q) {
  return q->rapido && q->tempo<RT_ABERTURA;
}
// O último meio segundo pertence à música, mas o mural já recebe comandos.
// Use o tempo do Companion para incluir também a edição sem TV ao vivo.
static int rtMuralPronto(const R21Quadro *q) {
  return q->tela==RT_FILME && q->rapido && q->cap==7 && !q->pausado &&
         !q->ilha && q->tempoCap>=10.90f;
}
static double rtInstante(const R21Quadro *q,double cena) {
  return q->rapido?RT_ABERTURA+cena*(RT_RESUMO/12.0):cena;
}
static void rtPosicionar(double t) {
  R21Quadro *q=&rt.q;
  rt.relogio=fmin(fmax(0,t),q->duracao-.001);
  q->tempo=(float)rt.relogio;
  double cena=q->rapido?fmax(0,(rt.relogio-RT_ABERTURA)*(12.0/RT_RESUMO)):rt.relogio;
  q->pos=(int)(cena/12);
  q->cap=q->ordem[q->pos];
  q->tempoCap=(float)(cena-12.0*q->pos);
  q->passo=(int)(q->tempoCap/4);
  q->tempoPasso=q->tempoCap-4*q->passo;
}
static void rtDetalharRitmo(void) {
  R21Quadro *q=&rt.q;
  if (!q->rapido) return;
  q->rapido=0;
  q->duracao=q->n*12;
  rtPosicionar(12*q->pos+q->tempoCap);
}
static int rtMs(void) {
  // Sem TV ao vivo, o relógio da faixa pula Esportes e mantém a
  // mesma nota de entrada da Biblioteca nas duas edições.
  if (rt.q.rapido)
    return (int)(1000*(rt.relogio+(rt.q.cap-rt.q.pos)*RT_RESUMO)+.0001);
  return rt.q.cap*RT_MS_CENA+(int)(1000*rt.q.tempoCap);
}
// O ritmo real do dispositivo de áudio pode diferir do relógio da janela.
// Corrige a animação gradualmente, sem alterar a afinação da faixa. Sem
// saída ou com o driver parado, o guia continua pelo relógio normal.
static double rtIntervalo(double dt,int cursor) {
  if (cursor<0 || dt>.25) { rt.atrasoSom=0; return dt; }
  double erro=(cursor-rtMs())*.001-dt;
  if (fabs(erro)>.32) {
    // Não corrija um salto em andamento. Se o atraso persistir (por
    // exemplo, depois de um travamento), solicite uma retomada com rampa.
    rt.atrasoSom+=dt;
    if (rt.atrasoSom>.32) {
      rt.atrasoSom=0;
      n21som_saltar(rtMs()+(int)(dt*1000));
    }
    return dt;
  }
  rt.atrasoSom=0;
  // Absorve também o atraso de um driver simulado sob carga. O limite
  // impede que uma amostra antiga faça a imagem parar ou andar para trás.
  return dt*(1+fmax(-.125,fmin(.125,3*erro)));
}
static void rtMusica(int salto) {
  R21Quadro *q=&rt.q;
  int tocar=rtReproduz() && !q->semSom;
  if (!tocar || !rt.tocava || salto) rt.atrasoSom=0;
  if (!tocar) {
    if (!rt.tocava) return;
    if (rtDoFilme() && !q->semSom && !q->manual) n21som_pausar(1);
    else n21som_parar();
    rt.tocava=0;
    return;
  }
  if (!rt.tocava || salto) {
    // Um salto cancela a rampa do capítulo anterior. Tocar reaproveita
    // a saída ou a reabre se a música terminou antes do último quadro.
    rt.inicioSom=rtMs();
    n21som_faixa(dirArte,rt.inicioSom,RT_NIVEL,q->rapido);
    rt.tocava=1;
    rt.estadoSom=1;
  }
}
static void rtSilenciar(void) {
  if (rt.perdeuSom) { rt.perdeuSom=rt.tocava=0; rtMudo=0; }
  else rtMudo=!rtMudo;
  rt.q.semSom=rtMudo;
  if (rtMudo) { n21som_parar(); rt.tocava=0; }
  else rtMusica(1);
}
static void rtSoltarSom(void) { n21som_parar(); rt.tocava=rt.estadoSom=0; }
void novidades21_liberar(void) {
  novidades21_fechar();
  n21som_liberar();
  rtMudo=0;
}
static void rtComecar(void) {
  rt=(Ritmo21){0};
#if defined(NV_SHOT_HOOKS) || defined(NV_N21_SO_CONTROLE)
  if (rtCompacto) return;
#endif
  // A versão compacta mantém as superfícies verticais e os filtros infantis.
  int compacto=guia.infantil;
#ifdef NV_TOUCH_UI
  compacto=1;
#endif
  if (compacto) return;
  R21Quadro *q=&rt.q;
  guia.local.tela=RITMO;
  q->tela=RT_CAPA; q->foco=RT_PLAY; q->anterior=-1;
  q->tempoFoco=rt.tempoClick=1;
  q->novo=guia.nova; q->capa=q->novo?RT_PLATEIA:RT_LUZ;
  q->manual=q->reduzido=rt.reducaoSistema=guia.manual;
  q->semSom=rtMudo; q->temTv=guia.vivo;
  rt.perfil=perfis_ativo();
#ifndef NV_N21_SO_CONTROLE
  rt.identidade=perfis_identidade_geracao();
  q->opaco=!ajustes_vidro();
#endif
  q->pausado=1; q->brilho=1; q->luz=2;
  for (int i=0;i<8;i++) if (i!=1 || q->temTv) q->ordem[q->n++]=i;
  q->duracao=q->n*12;
  q->numDestaques=rtDestaques(q->temTv,q->mural);
  q->extras=guia.nItens;
  rtPosicionar(0);
}
static void rtFocar(int id) {
  R21Quadro *q=&rt.q;
  if (id==q->foco || id<0) return;
  if (rtEhCapa(id)) {
    int pos=rtPos(id-RT_CENA);
    if (pos<0) return;
    if (pos!=q->pos) rtPosicionar(pos*12);
  }
  if (rtEhPeca(id)) {
    if (rtmPosicao(q,id-RT_DESTAQUE)<0) return;
    q->tempoTela=fmaxf(q->tempoTela,2.3f);
  }
  q->anterior=q->foco;
  q->foco=id; q->tempoFoco=0;
}
static void rtParar(void) {
  if (!rtDoFilme() || rt.q.pausado) return;
  rt.q.pausado=1;
  rt.q.painel=1;
  rtFocar(RT_PAUSA);
  rtMusica(0);
  invalidarAlvos();
}
static void rtLugar(int tela,int id,int lembrar) {
  R21Quadro *q=&rt.q;
  int continua=tela==RT_MURAL && rtMuralPronto(q);
  // O golpe final ainda ressoa quando o mural recebe o foco. A faixa
  // termina sozinha. Fechar, silenciar ou abrir outra cena a encerra.
  if (continua && rt.tocava) rt.tocava=rt.estadoSom=0;
  else rtSoltarSom();
  if (!continua) rtParar();
  if (lembrar && tela!=q->tela) {
    int i=0;
    while (i<rt.nivel && rt.pilha[i].tela!=tela) ++i;
    if (i<rt.nivel && !(tela==RT_FILME && q->tela==RT_INDICE)) rt.nivel=i;
    else if (rt.nivel<RT_MAX_PILHA) rt.pilha[rt.nivel++]=*q;
  }
  rtDetalharRitmo();
  q->tela=tela; q->foco=id; q->anterior=-1;
  q->tempoTela=q->tempoIlha=0; q->tempoFoco=1;
  q->pausado=1; q->painel=q->ilha=q->avulso=0;
  rt.click=-1;
  // Um toque pode começar no último quadro e terminar depois do áudio.
  if (!continua) invalidarAlvos();
}
static void rtVoltarLugar(void) {
  R21Quadro *q=&rt.q;
  if (!rt.nivel) { novidades21_fechar(); return; }
  rtSoltarSom();
  const R21Quadro atual=*q;
  *q=rt.pilha[--rt.nivel];
  q->visto=atual.visto;
  q->manual=atual.manual; q->reduzido=atual.reduzido; q->opaco=atual.opaco;
  q->contraste=atual.contraste; q->semSom=atual.semSom;
  q->tempoTela=fmaxf(3,q->tempoTela); q->tempoFoco=1; q->anterior=-1;
  q->ilha=0; q->tempoIlha=1;
  rtPosicionar(q->tempo);
  if (q->manual) rtDetalharRitmo();
  if (rtDoFilme()) {
    q->pausado=q->painel=1; q->foco=RT_PAUSA; rt.direto=q->cap;
  }
  invalidarAlvos();
}
static void rtIrCapa(void) {
  rt.nivel=0; rt.topoAntes=RT_PLAY;
  rtLugar(RT_CAPA,RT_PLAY,0);
  rtPosicionar(0);
}
static void rtFimAvulso(int completo);
static void rtIrIndice(void) {
  if (rt.q.tela==RT_FILME && rt.q.avulso && rtDoIndice()) { rtFimAvulso(0); return; }
  if (rt.q.tela==RT_INDICE || (rt.q.tela==RT_DEMO && rtDoIndice())) {
    rtVoltarLugar(); return;
  }
  int pos=rt.q.tela==RT_MURAL?0:rt.q.pos;
  rtLugar(RT_INDICE,RT_CENA+rt.q.ordem[pos],1);
  rtPosicionar(pos*12);
}
static void rtIrMural(int fim) {
  if (rt.q.tela==RT_MURAL) return;
  int revelado=fim && rt.q.rapido && rt.q.cap==7;
  if (fim) rt.nivel=0;
  rtLugar(RT_MURAL,RT_EXPLORAR,!fim);
  if (revelado) rt.q.tempoTela=3;
}
static void rtAssumirMural(void) {
  if (!rtMuralPronto(&rt.q)) return;
  rt.q.visto|=1<<rt.q.cap;
  rtIrMural(1);
}
static void rtIrDemo(void) {
  R21Quadro *q=&rt.q;
  rtLugar(RT_DEMO,RT_ACAO,1);
  rt.fracao=0; q->tempoDemo=1; q->valor=q->valorAnterior=q->voltou=0;
  q->luz=2; q->brilho=q->tocando=1; q->segundosDemo=3859;
}
static void rtIrDetalhe(int pos) {
  R21Quadro *q=&rt.q;
  pos=(pos+q->numDestaques)%q->numDestaques;
  if (q->tela!=RT_DETALHE) rtLugar(RT_DETALHE,RT_VOLTAR,1);
  q->destaque=q->mural[pos];
  q->tempoTela=0;
  if (rt.nivel && rt.pilha[rt.nivel-1].tela==RT_MURAL)
    rt.pilha[rt.nivel-1].foco=RT_DESTAQUE+q->destaque;
  invalidarAlvos();
}

static void rtFimAvulso(int completo) {
  int pos=rt.q.pos,cap=rt.q.cap;
  if (completo) rt.q.visto|=1<<cap;
  if (rtDoIndice()) rtVoltarLugar();
  else rtLugar(RT_INDICE,RT_CENA+cap,0);
  rtPosicionar(pos*12);
  rt.q.foco=RT_CENA+cap; rt.q.anterior=-1;
}
static void rtRodar(int pos,int avulso,int lembrar,int desdeInicio) {
  R21Quadro *q=&rt.q;
  if (pos<0 || pos>=q->n) return;
  int abertura=desdeInicio && !avulso && !q->manual && pos==0;
  int rapido=abertura || (!avulso && !q->manual && q->rapido);
  if (!avulso) rt.nivel=0;
  if (q->tela!=RT_FILME) rtLugar(RT_FILME,RT_PAUSA,lembrar);
  q->rapido=rapido;
  q->duracao=rapido?rtDuracaoRapida(q):q->n*12;
  rtPosicionar(abertura?0:rtInstante(q,12*pos+(q->manual?3.21:0)));
  rt.direto=q->cap;
  q->foco=RT_PAUSA; q->anterior=-1;
  q->pausado=q->painel=q->manual; q->avulso=avulso; q->ilha=0;
  rtMusica(1);
  invalidarAlvos();
}
static void rtSaltar(int delta) {
  int pos=rtIntroducao(&rt.q)&&delta>0?0:rt.q.pos+delta;
  if (pos>=0 && pos<rt.q.n) rtRodar(pos,rt.q.avulso,0,0);
  else if (pos<0 && rt.q.rapido && !rtIntroducao(&rt.q)) rtRodar(0,0,0,1);
  else if (rt.q.avulso) rtFimAvulso(0);
  else if (pos<0) rtIrCapa();
  else rtIrMural(1);
}
static void rtPasso(int passo,int ilha) {
  R21Quadro *q=&rt.q;
  rtParar();
  if (passo>=3*q->n) { rtIrMural(1); return; }
  if (passo<0) { rtIrCapa(); return; }
  rtPosicionar(rtInstante(q,passo*4+3.21));
  q->ilha=ilha?2:0;
  rtFocar(ilha?RT_PASSO+q->passo:RT_PAUSA);
  invalidarAlvos();
}
static void rtReproduzir(void) {
  R21Quadro *q=&rt.q;
  if (!q->pausado) { rtParar(); return; }
  if (q->manual) {
    if (q->ilha) { q->ilha=0; rtFocar(RT_PAUSA); invalidarAlvos(); return; }
    if (q->passo==2) {
      if (q->avulso) { rtFimAvulso(1); return; }
      q->visto|=1<<q->cap;
    }
    rtPasso(3*q->pos+q->passo+1,0);
    return;
  }
  if (q->ilha==2) rtPosicionar(rtInstante(q,12*q->pos+4*q->passo));
  q->ilha=q->painel=q->pausado=0;
  rtFocar(RT_PAUSA); rt.direto=q->cap;
  rtMusica(1); invalidarAlvos();
}
static void rtFecharIlha(void) {
  R21Quadro *q=&rt.q;
  int id=q->ilha==1?rt.topoAntes:RT_PAUSA;
  q->ilha=0; q->tempoIlha=0;
  rtFocar(id); invalidarAlvos();
}
static void rtAcessibilidade(void) {
  R21Quadro *q=&rt.q;
  if (q->ilha) { rtFecharIlha(); return; }
  rtParar(); rtSoltarSom();
  rt.topoAntes=q->foco;
  q->ilha=1; q->tempoIlha=0;
  rtFocar(RT_OPCAO); invalidarAlvos();
}
static void rtReducao(int reduzir) {
  R21Quadro *q=&rt.q;
  if (!q->reduzido && reduzir) rt.manualAntes=q->manual;
  q->reduzido=!!reduzir;
  q->manual=q->reduzido||rt.manualAntes;
  rtParar();
  if (q->manual) { rtSoltarSom(); rtDetalharRitmo(); }
}
static void rtTestar(int id,int delta) {
  R21Quadro *q=&rt.q;
  static const int n[]={2,2,3,3,5,5,2,2};
  q->tempoDemo=0;
  if (id==RT_ACAO+1 && q->cap==5) q->luz=(q->luz+delta+4)%4;
  else if (id==RT_ACAO+2 && q->cap==5) q->brilho=(q->brilho+delta+4)%4;
  else if (id==RT_ACAO+1 && rtTemDemoDuplo()) {
    q->segundosDemo+=q->voltou?10:-10; q->voltou=!q->voltou;
  }
  else {
    int k=n[q->cap];
    q->valorAnterior=q->valor;
    q->valor=(q->valor+delta+k)%k;
    if (q->cap>=6) q->tocando=!q->valor;
  }
}
static void rtSair(void) {
  R21Quadro *q=&rt.q;
  if (q->ilha) { rtFecharIlha(); return; }
  if (q->tela==RT_FILME && q->avulso) { rtFimAvulso(0); return; }
  if (q->tela==RT_MURAL && rtEhPeca(q->foco)) { rtFocar(RT_EXPLORAR); return; }
  if (q->tela==RT_CAPA && rtEhCapa(q->foco)) { rtFocar(RT_PLAY); return; }
  rtVoltarLugar();
}

// A ordem é a mesma das ações visíveis. O teclado e o ponteiro não têm
// destinos extras. Direita e esquerda no filme aberto pulam capítulos.
static int rtAcoes(int *v) {
  const R21Quadro *q=&rt.q;
  int n=0;
  if (q->ilha==1) {
    for (int i=0;i<4;i++) v[n++]=RT_OPCAO+i;
    v[n++]=RT_VOLTAR;
  } else if (q->ilha==2) {
    for (int i=0;i<3;i++) v[n++]=RT_PASSO+i;
  } else switch (q->tela) {
    case RT_CAPA:
      v[n++]=RT_PLAY; v[n++]=RT_CAPITULOS; v[n++]=RT_SAIR; break;
    case RT_INDICE:
      v[n++]=RT_TESTAR; v[n++]=RT_EXPLORAR; v[n++]=RT_VOLTAR; v[n++]=RT_SAIR; break;
    case RT_FILME:
      if (q->pausado) v[n++]=RT_ANT;
      v[n++]=RT_PAUSA;
      if (q->pausado) {
        v[n++]=RT_PROX; v[n++]=RT_TESTAR; v[n++]=RT_CAPITULOS;
      }
      v[n++]=RT_SAIR;
      break;
    case RT_DEMO:
      v[n++]=RT_ACAO;
      if (q->cap==5 || rtTemDemoDuplo()) v[n++]=RT_ACAO+1;
      if (q->cap==5) v[n++]=RT_ACAO+2;
      v[n++]=RT_VOLTAR;
      if (!rtDoIndice()) v[n++]=RT_CAPITULOS;
      break;
    case RT_MURAL:
      v[n++]=RT_EXPLORAR; v[n++]=RT_CAPITULOS; v[n++]=RT_EXTRAS; v[n++]=RT_SAIR;
      break;
    case RT_DETALHE:
      v[n++]=RT_VOLTAR; v[n++]=RT_ANT; v[n++]=RT_PROX;
      break;
  }
  return n;
}
static void rtConfirmar(int id) {
  R21Quadro *q=&rt.q;
  rt.tempoClick=0; rt.click=id;
  if (q->ilha==1) {
    if (id==RT_OPCAO && !rt.reducaoSistema) rtReducao(!q->reduzido);
    else if (id==RT_OPCAO+1 && !q->reduzido) {
      q->manual=!q->manual;
      if (q->manual) rtDetalharRitmo();
    }
    else if (id==RT_OPCAO+2) q->contraste=!q->contraste;
    else if (id==RT_OPCAO+3) rtSilenciar();
    else if (id==RT_VOLTAR || id==RT_RELOGIO) rtFecharIlha();
    return;
  }
  if (q->ilha==2) {
    if (id>=RT_PASSO && id<RT_PASSO+3) {
      if (q->passo==id-RT_PASSO) rtReproduzir();
      else rtPasso(q->pos*3+id-RT_PASSO,1);
    } else rtFecharIlha();
    return;
  }
  if (rtEhCapa(id)) {
    int pos=rtPos(id-RT_CENA);
    if (pos>=0) rtRodar(pos,1,1,0);
    return;
  }
  if (q->tela==RT_MURAL && rtEhPeca(id)) {
    int pos=rtmPosicao(q,id-RT_DESTAQUE);
    if (pos>=0) rtIrDetalhe(pos);
    return;
  }
  if (q->tela==RT_DEMO && id>=RT_ACAO && id<=RT_ACAO+2) { rtTestar(id,1); return; }
  switch (id) {
    case RT_RELOGIO: rtAcessibilidade(); break;
    case RT_SOM: rtSilenciar(); break;
    case RT_PLAY: rtRodar(0,0,0,1); break;
    case RT_CAPITULOS: rtIrIndice(); break;
    case RT_SAIR: novidades21_fechar(); break;
    case RT_VOLTAR: rtSair(); break;
    case RT_PAUSA: rtReproduzir(); break;
    case RT_PASSO: rtPasso(3*q->pos+q->passo,1); break;
    case RT_TESTAR: rtIrDemo(); break;
    case RT_EXPLORAR:
      if (q->tela==RT_MURAL) rtFocar(RT_DESTAQUE+q->mural[0]);
      else rtIrMural(0);
      break;
    case RT_EXTRAS: todos(guia.itens[0]); break;
    case RT_ANT: case RT_PROX: {
      int d=id==RT_PROX?1:-1;
      if (q->tela==RT_DETALHE) rtIrDetalhe(rtmPosicao(q,q->destaque)+d);
      else rtSaltar(d);
      break;
    }
  }
}
static void rtSequencia(int *v,int n,int d,int circular) {
  if (!n) return;
  int i=0;
  while (i<n && v[i]!=rt.q.foco) ++i;
  if (i==n) { rtFocar(v[0]); return; }
  i+=d;
  if (circular) i=(i+n)%n;
  if (i>=0 && i<n) rtFocar(v[i]);
}
static void rtDirecao(int dx,int dy) {
  R21Quadro *q=&rt.q;
  int v[8],n=rtAcoes(v),id=q->foco,d=dx?dx:dy;
  if (q->ilha==1) { rtSequencia(v,n,d,0); return; }
  if (q->ilha==2) {
    if (dx) {
      int pos=q->pos+dx;
      if (pos>=0 && pos<q->n) rtPasso(3*pos+q->passo,1);
    } else if (q->passo+dy<0 || q->passo+dy>=3) rtFecharIlha();
    else rtPasso(q->pos*3+q->passo+dy,1);
    return;
  }
  if (id==RT_SOM || id==RT_RELOGIO) {
    if (dx<0 && id==RT_RELOGIO) rtFocar(RT_SOM);
    else if (dx>0 && id==RT_SOM && !rtDoFilme()) rtFocar(RT_RELOGIO);
    else if (dy>0 || dx) {
      if (q->tela==RT_INDICE) rtFocar(RT_CENA+q->cap);
      else if (rtDoFilme()) rtFocar(RT_PAUSA);
      else rtFocar(rt.topoAntes>=RT_PLAY && rt.topoAntes<=RT_SAIR?rt.topoAntes:RT_PLAY);
    }
    return;
  }
  if (q->tela==RT_INDICE || q->tela==RT_CAPA) {
    if (rtEhCapa(id)) {
      if (dx) rtFocar(RT_CENA+q->ordem[(q->pos+q->n+dx)%q->n]);
      if (q->tela==RT_CAPA) { if (dy<0) rtFocar(RT_PLAY); return; }
      if (dy<0) rtFocar(RT_RELOGIO);
      if (dy>0) rtFocar(RT_TESTAR);
    } else if (dy<0 && q->tela==RT_INDICE) rtFocar(RT_CENA+q->cap);
    else if (dy<0) { rt.topoAntes=id; rtFocar(RT_RELOGIO); }
    else if (q->tela==RT_CAPA && q->capa==RT_CARTAZ && dy>0) rtFocar(RT_CENA+q->ordem[0]);
    else if (dx) rtSequencia(v,n,dx,1);
    return;
  }
  if (rtDoFilme()) {
    if (dx && !q->pausado) rtSaltar(dx);
    else if (dx>0 && id==RT_SAIR) rtFocar(RT_SOM);
    else if (dx) rtSequencia(v,n,dx,1);
    else if (dy<0) rtPasso(3*q->pos+q->passo,1);
    else { rtParar(); rtFocar(RT_TESTAR); }
    return;
  }
  if (q->tela==RT_MURAL && (rtEhPeca(id) || dy<0)) {
    rtFocar(rtVizinho(q,id,dx,dy)); return;
  }
  if (q->tela==RT_DEMO && q->cap==5 && dx) {
    if (id>=RT_ACAO && id<RT_ACAO+3) rtTestar(id,dx);
    else if (!rtDoIndice()) rtFocar(id==RT_VOLTAR?RT_CAPITULOS:RT_VOLTAR);
    return;
  }
  if (q->tela==RT_MURAL && dy) return;
  rtSequencia(v,n,d,1);
}
static void rtAtalho(SDL_Keycode k) {
  R21Quadro *q=&rt.q;
  if (k==SDLK_s) { rtSilenciar(); return; }
  if (k==SDLK_a) { rtAcessibilidade(); return; }
  if (k==SDLK_r && !rt.reducaoSistema) { rtReducao(!q->reduzido); return; }
  if (k==SDLK_t) { q->opaco=!q->opaco; return; }
  if (q->ilha) return;
  if (k>=SDLK_1 && k<=SDLK_8) {
    int pos=(int)(k-SDLK_1);
    if (pos<q->n) rtRodar(pos,1,!rtDoFilme(),0);
  } else if (k==SDLK_0) rtIrCapa();
  else if (k==SDLK_v && q->tela==RT_CAPA) {
    q->capa=(q->capa+3)%4; rtIrCapa();
  } else if (k==SDLK_c) rtIrIndice();
  else if (k==SDLK_m) rtIrMural(0);
  else if (k==SDLK_e && (q->tela==RT_INDICE || rtDoFilme())) rtIrDemo();
  else if (rtDoFilme()) {
    if (k==SDLK_AUDIOPLAY || k==SDLK_SPACE) rtReproduzir();
    else if (k==SDLK_PAUSE) rtParar();
    else if (k==SDLK_AUDIOSTOP) rtSair();
    else if (k==SDLK_AUDIONEXT || k==SDLK_PAGEDOWN) rtSaltar(1);
    else if (k==SDLK_AUDIOPREV || k==SDLK_PAGEUP) rtSaltar(-1);
  }
}
static void rtEvento(const SDL_Event *e) {
  if (okgesto_perdeu_foco(e)) {
    guia.teclas=(OkGesto){0}; guia.retida=0;
    rtParar(); rtSoltarSom(); invalidarAlvos();
    return;
  }
  if (e->type!=SDL_KEYDOWN && e->type!=SDL_KEYUP) return;
  SDL_Keycode k=e->key.keysym.sym;
  int dx=(k==SDLK_RIGHT)-(k==SDLK_LEFT),dy=(k==SDLK_DOWN)-(k==SDLK_UP);
  if (dx||dy) {
    if (e->type==SDL_KEYUP) {
      if (guia.retida==k) guia.retida=0;
      return;
    }
    if ((e->key.repeat || guia.retida==k) &&
        (rtReproduz() || guia.agora-guia.repeticao<125)) return;
    guia.retida=k; guia.repeticao=guia.agora;
    rtAssumirMural();
    rtDirecao(dx,dy); return;
  }
  int id=okgesto_id(e);
  if (!id) {
    if (nv_tecla_voltar(e)) id=1100;
    else if ((k>=SDLK_0 && k<=SDLK_8) || k==SDLK_s || k==SDLK_a || k==SDLK_c ||
             k==SDLK_m || k==SDLK_e || k==SDLK_v || k==SDLK_r || k==SDLK_t ||
             k==SDLK_PAGEUP || k==SDLK_PAGEDOWN || k==SDLK_AUDIOPLAY || k==SDLK_PAUSE ||
             k==SDLK_AUDIONEXT || k==SDLK_AUDIOPREV || k==SDLK_AUDIOSTOP || k==SDLK_SELECT)
      id=k<1000?1200+k:(int)k;
    else return;
  }
  if (okgesto_filtrar_id(&guia.teclas,e,id,RITMO,RITMO) ||
      e->type!=SDL_KEYDOWN || e->key.repeat) return;
  if (nv_tecla_voltar(e) || okgesto_tecla_ok(k) || k==SDLK_SELECT ||
      k==SDLK_c || k==SDLK_m || k==SDLK_a) rtAssumirMural();
  if (nv_tecla_voltar(e)) rtSair();
  else if (okgesto_tecla_ok(k) || k==SDLK_SELECT) {
    if (k==SDLK_SPACE && rtDoFilme() && !rt.q.ilha) rtReproduzir();
    else rtConfirmar(rt.q.foco);
  } else rtAtalho(k);
}

static void rtAtualizar(float dt) {
  R21Quadro *q=&rt.q;
  int sistema=ajustes_animacoes_reduzidas();
  if (rt.reducaoSistema!=sistema) {
    rt.reducaoSistema=sistema;
    rtReducao(sistema);
  }
  if (rt.tocava) {
    int estado=n21som_estado();
    if (estado==2 && rt.estadoSom==1 && rtMs()-rt.inicioSom>60) n21som_saltar(rtMs());
    if (estado<0) { rt.perdeuSom=q->semSom=1; rt.tocava=0; }
    rt.estadoSom=estado;
  }
  if (!isfinite(dt) || dt<=0) return;
  rt.tempoClick+=dt;
  q->t+=dt; q->tempoTela+=dt; q->tempoFoco+=dt;
  if (q->ilha) { q->tempoIlha+=dt; return; }
  if (q->tela==RT_INDICE && !q->reduzido) {
    q->tempoCap=fminf(q->tempoCap+dt,12);
  }
  if (q->tela==RT_DEMO) {
    q->tempoDemo+=dt;
    if (q->cap>=6 && q->tocando && !q->reduzido) {
      rt.fracao+=dt;
      int s=(int)fminf(rt.fracao,3600);
      q->segundosDemo+=s;
      rt.fracao-=s;
      if (q->segundosDemo>=7200) { q->segundosDemo=7200; q->tocando=0; q->valor=1; }
    }
  }
  if (!rtReproduz()) return;
  double ate=rt.relogio+rtIntervalo(dt,rt.tocava?n21som_cursor():-1);
  if (ate+.00001 >= rtInstante(q,(q->pos+1)*12)) {
    q->visto|=1<<q->cap;
    if (q->avulso) { rtFimAvulso(1); return; }
    if (ate+.00001>=q->duracao) { rtIrMural(1); return; }
    int antiga=q->cap;
    rtPosicionar(ate+.00001);
    rtMusica(q->cap!=antiga+1);
    return;
  }
  int pronto=rtMuralPronto(q);
  rtPosicionar(ate);
  if (!pronto && rtMuralPronto(q)) invalidarAlvos();
  if (q->avulso && rt.tocava && q->tempoCap>11.55f)
    n21som_nivel((int)(RT_NIVEL*(12-q->tempoCap)/.45f));
}
