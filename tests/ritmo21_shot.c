// Prova do guia que o adulto recebe no Fluxo 00. O roteiro usa somente a API
// pública. Reaproveita a janela e o carregamento isolado da edição compacta.
#define main executarGuiaCompacto
#include "novidades21_shot.c"
#undef main
#include "avatar_store.h"
#include "perfis.h"
#include <time.h>

static void abrirRitmo(int nova) {
  if (nova) novidades21_abrir_nova(agora);
  else novidades21_abrir(agora);
}
static void nomear(const char *prefixo,int i,int j,float tempoCena) {
  char nome[64];
  snprintf(nome,sizeof nome,"%s%d-%d",prefixo,i+1,j);
  cena(nome,tempoCena);
}
// A imagem não muda enquanto o relógio da cena avança. O cabeçalho mostra a
// hora do aparelho: se o minuto virar entre os dois quadros, compare outra vez.
static void provarParado(float segundos) {
  for (int i=0;i<6;i++) {
    time_t minuto=time(NULL)/60;
    assentar();
    uint32_t antes=assinatura();
    avancar(segundos); quadro();
    int igual=antes==assinatura();
    if (time(NULL)/60!=minuto) continue;
    assert(igual);
    return;
  }
  assert(!"O minuto virou em todas as tentativas");
}
static void provarToque(void) {
  abrirRitmo(0); avancar(1.4f); quadro();
  PonteiroAlvo play=alvo(210,720);
  tocar(210,720); avancar(1.75f); quadro();
  PonteiroAlvo pausa=alvo(190,980);
  assert(pausa.a!=play.a);
  tocar(190,980); avancar(.62f); quadro();
  PonteiroAlvo passos=alvo(1690,981);
  tocar(1690,981); avancar(.53f); quadro();
  PonteiroAlvo fora=alvo(230,668);
  assert(fora.a!=passos.a);
  tocar(230,668); avancar(.4f); quadro();
  assert(alvo(1690,981).a==passos.a);
  // Uma ação atrasada da capa anterior não pode reiniciar o filme.
  play.ativar(play.a,play.b); avancar(.38f); quadro();
  assert(alvo(1690,981).a==passos.a);
  novidades21_fechar();
}
// A primeira e a última peça, além dos quatro controles, devem estar
// disponíveis antes da onda. tex_aspecto só consulta o cache, sem pedir a arte.
static void provarPreCargaMural(void) {
  static const char *const caminhos[] = {
    "deploy/app/art/icones/aj_messages-square.png", "deploy/app/art/icones/aj_activity.png",
    "deploy/app/art/icones/aj_grid-2x2.png", "deploy/app/art/icones/aj_list.png",
    "deploy/app/art/icones/aj_layers.png", "deploy/app/art/icones/aj_check.png"
  };
  abrirRitmo(0); ok();
  // No capítulo do Companion, percorra os lotes de quatro peças a cada 200 ms.
  avancar(48.55f);
  for (int i=0;i<15;i++) {
    if (i) avancar(.20f);
    quadro();
  }
  // A leitura é assíncrona. Mantenha o tempo da cena parado em 51,35 s.
  Uint32 inicio=SDL_GetTicks();
  for (;;) {
    const char *ausente=NULL;
    for (size_t i=0;i<sizeof caminhos/sizeof *caminhos;i++) {
      if (tex_aspecto(caminhos[i])<=0) { ausente=caminhos[i]; break; }
    }
    if (!ausente) break;
    // O prazo só limita uma falha real. Com GL por software e a máquina
    // ocupada, a primeira leitura passa de 4 s.
    if (SDL_GetTicks()-inicio>60000u) {
      fprintf(stderr,"Mural sem pré-carga de %s\n",ausente);
      abort();
    }
    SDL_Delay(8);
    quadro();
  }
  novidades21_fechar();
}
// No instante do fim só muda a origem dos comandos. A imagem já está pronta.
static void provarMuralFinal(void) {
  for (int novo=0;novo<2;novo++) {
    ajustar(IDIOMA_PT,0,!novo);
    abrirRitmo(novo); ok(); avancar(novo?46.24f:52.24f);
    if (!novo) {
      salvar("final-marca");
      cena("final-onda",.48f);
      cena("final-botoes",.38f);
      avancar(.46f);
    } else avancar(1.32f);
    salvar(novo?"final-sete":"final-oito");
    uint32_t ultima=assinatura();
    PonteiroAlvo primeira=alvo(172,110);
    if (!novo) {
      avancar(.48f);
      salvar("final-interativo");
      assert(assinatura()==ultima);
      PonteiroAlvo atual=alvo(172,110);
      assert(primeira.a==atual.a && primeira.b==atual.b);
    }
    primeira.ativar(primeira.a,primeira.b);
    cena(novo?"toque-antes-do-fim":"toque-apos-fim",.86f);
    PonteiroAlvo voltar=alvo(884,864);
    assert(voltar.a!=primeira.a);
    sair(); quadro();
    assert(alvo(172,110).a==primeira.a);
    novidades21_fechar();
  }
  ajustar(IDIOMA_PT,0,1);
}
static void provarIdiomas(void) {
  static const struct {int idioma; const char *codigo;} idiomas[]={
    {IDIOMA_EN,"en"},{IDIOMA_DE,"de"},{IDIOMA_PTPT,"ptpt"},{IDIOMA_ES,"es"},
    {IDIOMA_JA,"ja"},{IDIOMA_AR,"ar"},{IDIOMA_EL,"el"},{IDIOMA_UK,"uk"}
  };
  for (unsigned i=0;i<SDL_arraysize(idiomas);i++) {
    const char *codigo=idiomas[i].codigo;
    ajustar(idiomas[i].idioma,0,1);
    abrirRitmo(1); nomear(codigo,0,0,2.64f);
    tecla(SDLK_a); nomear(codigo,0,1,.91f); sair();
    tecla(SDLK_c); direita(); nomear(codigo,1,0,1.92f);
    abrirRitmo(1); ok(); nomear(codigo,0,2,1.34f);
    nomear(codigo,0,3,8.11f);
    avancar(6.28f); tecla(SDLK_UP); nomear(codigo,1,1,.8f);
    sair(); tecla(SDLK_m); nomear(codigo,2,0,3.61f);
    novidades21_fechar();
  }
}
static void provarGuia(void) {
  int breve=getenv("N21_RESUMO")!=NULL;
  abrirRitmo(0);
  cena("luz",2.78f);
  if (!breve) {
    tecla(SDLK_v); cena("simbolo",2.68f);
    tecla(SDLK_v); cena("cartaz",2.68f);
    tecla(SDLK_DOWN); cena("cartaz-escolha",.5f);
  }
  abrirRitmo(1); cena("plateia",2.82f);
  abrirRitmo(0); tecla(SDLK_UP); tecla(SDLK_LEFT); ok();
  cena("sem-som",2.72f);
  ok(); direita(); ok(); cena("acesso",.76f);
  sair(); descer();
  if (getenv("N21_LUZ")) {
    abrirRitmo(0); tecla(SDLK_1); cena("c1-1",2.7f);
    tecla(SDLK_UP); cena("passos",.66f);
    abrirRitmo(0); tecla(SDLK_m); cena("mural",3.4f);
    novidades21_fechar();
    return;
  }
  abrirRitmo(0); direita(); ok(); cena("indice",2.86f);
  if (!breve) {
    for (int i=1;i<8;i++) { direita(); nomear("i",i,0,3.74f); }
    ok(); avancar(12.05f); cena("indice-visto",1.68f);
  }
  // As teclas numéricas continuam abrindo a edição completa de cada cena.
  abrirRitmo(0);
  for (int i=0;i<8;i++) {
    tecla(SDLK_1+i);
    for (int j=1;j<=3;j++) {
      float t=j==1 ? 3.36f:4.f;
      if (!breve || j==2) nomear("c",i,j,t); else avancar(t);
    }
  }
  // A edição curta começa na saudação e termina por conta própria no mural.
  abrirRitmo(0); ok();
  cena("aurora-nome",1.58f);
  ok(); cena("aurora-pausa",.68f);
  provarParado(.55f);
  ok(); cena("aurora-marca",2.90f);
  avancar(1.52f);
  for (int i=0;i<8;i++) {
    if (!breve) nomear("aurora-",i,1,1.43f); else avancar(1.43f);
    nomear("aurora-",i,2,2.96f);
    avancar(1.61f);
  }
  cena("mural",3.4f); ok(); cena("mural-escolha",.51f);
  ok(); cena("detalhe",.82f);
  sair(); sair(); direita(); direita(); ok(); cena("mais-exemplos",.73f);
  sair(); cena("mural-volta",.4f);
  abrirRitmo(0); ok(); avancar(8.7f);
  ok(); cena("pausa",.71f);
  provarParado(2.0f);
  tecla(SDLK_UP); cena("passos",.7f); sair();
  for (int i=0;i<8;i++) {
    abrirRitmo(0); tecla(SDLK_c);
    for (int j=0;j<i;j++) direita();
    descer(); ok(); nomear("d",i,0,.8f);
    ok(); nomear("d",i,1,.93f);
    if (!breve && i==7) { direita(); ok(); nomear("d",i,2,.5f); }
    sair();
  }
  novidades21_fechar();
  ajustar(IDIOMA_PT,1,0);
  abrirRitmo(0); cena("sete",.5f);
  ok(); ok(); ok(); ok(); cena("manual",.46f);
  novidades21_fechar();
}
// Temas abertos por "Mais exemplos", na letra e no palco do passeio.
static void provarTemas(void) {
  static const struct {int idioma; const char *codigo;} idiomas[]={
    {IDIOMA_PT,"temas"},{IDIOMA_DE,"temas-de"},{IDIOMA_AR,"temas-ar"}
  };
  for (unsigned i=0;i<SDL_arraysize(idiomas);i++) {
    const char *codigo=idiomas[i].codigo;
    ajustar(idiomas[i].idioma,0,1);
    abrirRitmo(0); tecla(SDLK_m); avancar(3.4f);
    direita(); direita(); ok(); nomear(codigo,0,0,.73f);
    PonteiroAlvo experimentar=alvo(1080,968);
    tecla(SDLK_LEFT); direita(); ok(); nomear(codigo,0,1,.73f);
    tecla(SDLK_LEFT); tecla(SDLK_LEFT); ok();
    direita(); nomear(codigo,0,2,.73f);
    assert(alvo(1080,968).a==experimentar.a);
    ok();
    for (int tema=0;tema<12;tema++) {
      nomear(codigo,tema+1,0,.9f);
      if (!i || tema==2) { ok(); nomear(codigo,tema+1,1,.9f); }
      if (tema<11) { direita(); ok(); }
    }
    novidades21_fechar();
  }
  ajustar(IDIOMA_PT,0,1);
}
int main(int argc,char **argv) {
  const char *dir=getenv("NUVIO_DADOS");
  if (!dir || !*dir || argc!=2) return 2;
  destino=argv[1];
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(),dir));
  const char *nomes[]={"Lia"};
  perfis_teste_definir(nomes,NULL,1,1);
  ajustar(IDIOMA_PT,0,1);
  shot=fluxo00_shot_iniciar("guia21");
  gfx_icones_dir("deploy/app/art");
  novidades21_dir("deploy/app/art");
  avatar_kit_dir("deploy/app/art");
  avatar_store_definir_dir_teste(dir);
  avatar_store_definir_conta_teste("prova-ritmo-21");
  assert(avatar_store_salvar_3d(1,avatar_kit_exemplo_3d(5))==0);
  ponteiro_iniciar();
  ponteiro_teste_relogio(tempo);
  ponteiro_teste_janela(SHOT_W,SHOT_H);
  ponteiro_teste_toque(1);
  abrirRitmo(0); ok(); avancar(.38f);
  perfis_invalidar_token(); avancar(.06f);
  assert(novidades21_aberto());
  perfis_invalidar_sessao(); avancar(.06f);
  assert(!novidades21_aberto());
  if (getenv("N21_TEMAS")) provarTemas();
  else {
    provarToque();
    provarPreCargaMural();
    provarMuralFinal();
    if (getenv("N21_IDIOMAS")) provarIdiomas();
    else { provarGuia(); provarTemas(); }
  }
  novidades21_liberar();
  avatar_store_liberar();
  fluxo00_shot_encerrar(shot);
  puts("ritmo21_shot ok");
  return 0;
}
