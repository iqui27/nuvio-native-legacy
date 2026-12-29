// As telas são alcançadas só pela API pública. Cenário local sem sessão, com
// perfis de exemplo e relógio de quadro injetado. O mesmo FBO verifica que
// a apresentação se move e que a imagem para de fato em pausa.
#include "fluxo00_shot_common.h"
#include "novidades21.h"
#include "ajustes.h"
#include "dados.h"
#include "idiomacod.h"
#include "layout.h"
#include <stdint.h>

void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo);
static const char *destino;
static Fluxo00Shot shot;
static Uint32 agora = 6000;
static Uint32 tempo(void) { return agora; }
static void avancar(float segundos) {
  agora += (Uint32)(segundos*1000);
  novidades21_atualizar(segundos,agora);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.key.keysym.sym = k;
  e.type = SDL_KEYDOWN;
  novidades21_evento(&e);
  e.type = SDL_KEYUP;
  novidades21_evento(&e);
}
static void ok(void) { tecla(SDLK_RETURN); }
static void sair(void) { tecla(SDLK_ESCAPE); }
static void direita(void) { tecla(SDLK_RIGHT); }
static void descer(void) { tecla(SDLK_DOWN); }
static void quadro(void) {
  assert(novidades21_aberto());
  fluxo00_shot_quadro(shot,agora);
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) glViewport(0,0,540,SHOT_H);
#endif
  novidades21_desenhar(agora);
  ponteiro_desenhar();
}
// Repete o quadro até acabarem as texturas e os textos pendentes.
static void assentar(void) {
  int prontos=0;
  for (int i=0;i<240 && prontos<3;i++) {
    int pendentes, faltaram = txt_pendentes;
    quadro();
    tex_estatisticas(NULL,&pendentes,NULL,NULL,NULL);
    prontos = pendentes || faltaram!=txt_pendentes ? 0 : prontos+1;
    // gfx_icone acende os glifos novos por 120 ms de SDL_GetTicks().
    // Deixe esse relógio terminar antes de comparar a imagem em pausa.
    if (prontos==2) SDL_Delay(125);
    if (pendentes) SDL_Delay(8);
  }
  assert(prontos==3);
}
static void salvar(const char *nome) {
  char arq[800];
  snprintf(arq,sizeof arq,"%s/%s.png",destino,nome);
  assentar();
  fluxo00_shot_png(shot,arq);
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) {
    SDL_Surface *fbo = IMG_Load(arq);
    SDL_Surface *recorte = SDL_CreateRGBSurfaceWithFormat(0,540,SHOT_H,32,SDL_PIXELFORMAT_RGBA32);
    assert(fbo && recorte);
    assert(!SDL_BlitSurface(fbo,NULL,recorte,NULL));
    assert(!IMG_SavePNG(recorte,arq));
    SDL_FreeSurface(recorte);
    SDL_FreeSurface(fbo);
  }
#endif
  printf("novidades21 %s\n",nome);
  fflush(stdout);
}
static void cena(const char *nome, float t) { avancar(t); salvar(nome); }
static uint32_t assinatura(void) {
  size_t n = SHOT_W*SHOT_H*4;
  unsigned char *pixels = malloc(n);
  assert(pixels);
  glReadPixels(0,0,SHOT_W,SHOT_H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
  assert(glGetError()==GL_NO_ERROR);
  uint32_t hash = 2166136261u;
  for (size_t i=0;i<n;i+=13) hash = (hash ^ pixels[i])*16777619u;
  free(pixels);
  return hash;
}
static void ajustar(int idioma, int manual, int tv) {
  char dados[150];
  snprintf(dados,sizeof dados,"idioma %d\nperformanceAutoVersaoLocal 1\nanimacoes %d\nmenuGuiaLocal %d\n",idioma,manual,!tv);
  assert(dados_gravar("ajustes.txt",dados));
  ajustes_dir(dados_dir());
  assert(ajustes_idioma()==idioma && ajustes_animacoes_reduzidas()==manual && ajustes_menu_guia()==tv);
}
static PonteiroAlvo alvo(float x, float y) {
  const PonteiroAlvo *v;
  int j = ponteiro_teste_hit(x,y);
  int n = ponteiro_teste_lista(&v);
  assert(j>=0 && j<n && v[j].ativar);
  return v[j];
}
static void tocar(float x, float y) {
  SDL_Event e = {0};
  e.tfinger.fingerId = 1;
  e.tfinger.x = x/NV_TELA_W;
  e.tfinger.y = y/NV_TELA_H;
  e.type = SDL_FINGERDOWN;
  assert(ponteiro_evento(&e,novidades21_evento));
  e.type = SDL_FINGERUP;
  assert(ponteiro_evento(&e,novidades21_evento));
}
static void filme(void) {
  novidades21_abrir(agora);
  cena("00-capa",1.35f);
  PonteiroAlvo adiar = alvo(677,840);
  tocar(232,840);
  adiar.ativar(adiar.a,adiar.b);
  cena("01-abertura",.75f);
  uint32_t movimento = assinatura();
  cena("02-abertura",3.45f);
  assert(assinatura()!=movimento);
  cena("03-sala",3.1f);
  cena("04-sala",5.0f);
  tocar(1177,559);
  cena("05-pausa",.75f);
  uint32_t pausa = assinatura();
  avancar(3);
  quadro();
  assert(assinatura()==pausa);
  tocar(816,1002);
  cena("06-experimentar",1);
  for (int i=0;i<3;i++) ok();
  cena("07-prontos",1);
  sair();
  ok();
  cena("08-multiview",8);
  cena("09-diario",8);
  cena("10-conquistas",8);
  cena("11-biblioteca",8);
  cena("12-ajustes",8);
  cena("13-encerramento",5);
  avancar(3);
  cena("14-fim",1);
  ok();
  assert(!novidades21_aberto());
}
static void capitulos(void) {
  novidades21_abrir(agora);
  direita(); ok();
  descer(); descer(); descer();
  cena("15-capitulos",1);
  direita(); direita(); direita(); ok();
  cena("16-destaques",1);
  tecla(SDLK_LEFT); direita(); ok();
  cena("17-mais",1);
  PonteiroAlvo ultima = alvo(506,837);
  tecla(SDLK_LEFT); direita(); ok();
  // A sexta linha da aba anterior já não existe e não pode ser ativada.
  ultima.ativar(ultima.a,ultima.b);
  cena("18-correcoes",1);
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT); ok();
  ok();
  int quantos[] = {4,3,3,3,2,2,2,2,2,2,2,2};
  for (int i=0;i<12;i++) {
    for (int p=0;p<quantos[i];p++) {
      char nome[32];
      snprintf(nome,sizeof nome,"tema-%02d-%d",i,p);
      if (p) ok();
      cena(nome,.82f);
    }
    direita(); ok();
  }
  novidades21_fechar();
}
static void variantes(void) {
  novidades21_abrir_nova(agora);
  cena("19-nova",1.35f);
  novidades21_fechar();
  ajustar(IDIOMA_PT,0,0);
  novidades21_abrir(agora);
  cena("20-sem-tv",1.35f);
  novidades21_fechar();
  ajustar(IDIOMA_PT,1,1);
  novidades21_abrir(agora);
  salvar("21-manual");
  ok(); ok();
  salvar("22-passo");
  uint32_t pausa = assinatura();
  avancar(17);
  quadro();
  assert(assinatura()==pausa);
  novidades21_fechar();
  ajustar(IDIOMA_EN,0,1);
  novidades21_abrir(agora);
  cena("23-en",1.35f);
  direita(); ok();
  cena("24-en",1.0f);
  novidades21_fechar();
}
static void idiomas(void) {
  int idiomas[] = {IDIOMA_DE,IDIOMA_RU,IDIOMA_AR,IDIOMA_ZHCN};
  for (size_t j=0;j<sizeof idiomas/sizeof *idiomas;j++) {
    char base[50];
    ajustar(idiomas[j],0,1);
    gfx_escala_txt_definir(1.25f);
    novidades21_abrir(agora);
    snprintf(base,sizeof base,"%s-capa",idioma_iso(idiomas[j]));
    cena(base,1.35f);
    direita(); ok(); descer(); descer(); descer(); descer();
    snprintf(base,sizeof base,"%s-capitulos",idioma_iso(idiomas[j]));
    cena(base,1);
    direita(); direita(); direita(); ok();
    snprintf(base,sizeof base,"%s-mais",idioma_iso(idiomas[j]));
    cena(base,1);
    descer(); descer(); ok();
    snprintf(base,sizeof base,"%s-perfil",idioma_iso(idiomas[j]));
    cena(base,1);
    novidades21_fechar();
  }
}
#ifdef NV_TOUCH_UI
static void retrato(void) {
  ajustes_definir_perfil_livetv(1,1);
  ajustar(IDIOMA_PT,0,1);
  novidades21_abrir(agora);
  avancar(1.35f); quadro();
  layout_modo_definir(1);
  layout_tela_definir(1080,2160);
  layout_insets_definir(0,.06f,0,.04f);
  gfx_tamanho_alvo(540,SHOT_H);
  ponteiro_teste_janela(540,SHOT_H);
  cena("vertical-1-capa",.1f);
  assert(alvo(255,1970).a==0);
  tocar(255,1970);
  cena("vertical-2-filme",11.4f);
  tocar(515,802);
  cena("vertical-3-pausa",.5f);
  tocar(764,1850);
  cena("vertical-4-exemplo",.8f);
  tocar(285,1803);
  cena("vertical-5-sala",.9f);
  tocar(248,1926);
  cena("vertical-6-indice",.9f);
  tocar(572,1976);
  cena("vertical-7-capitulos",.9f);
  novidades21_fechar();
  novidades21_abrir(agora);
  ok(); avancar(60);
  cena("vertical-8-fim",1.1f);
  tocar(200,1786);
  assert(!novidades21_aberto());
}
#endif
int main(int argc, char **argv) {
  novidades21_teste_compacto(1); // Mesmas provas da interface compacta.
  const char *dir = getenv("NUVIO_DADOS");
  if (!dir || !*dir || argc!=2) return 2;
  destino = argv[1];
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(),dir));
  const char *nomes[] = {"Henrique"};
  perfis_teste_definir(nomes,NULL,1,1);
  ajustar(IDIOMA_PT,0,1);
  shot = fluxo00_shot_iniciar("novidades21");
  gfx_icones_dir("deploy/app/art");
  novidades21_dir("deploy/app/art");
  ponteiro_iniciar();
  ponteiro_teste_relogio(tempo);
  ponteiro_teste_janela(SHOT_W,SHOT_H);
  ponteiro_teste_toque(1);
#ifdef NV_TOUCH_UI
  if (getenv("N21_RETRATO")) retrato();
  else
#endif
  if (getenv("N21_IDIOMAS")) idiomas();
  else {
    filme();
    if (!getenv("N21_RESUMO")) capitulos();
    variantes();
  }
  fluxo00_shot_encerrar(shot);
  puts("novidades21_shot ok");
  return 0;
}
