// A régua "Atraso do áudio" do player com a saída do Android (O29-1).
// Compilada com -DNV_ANDROID; ver tests/atraso_saida_shot.sh.
#define NV_VIDEO_AUDIO_ATRASO_STUB_EXTERN
#include "../src/faixas.c"
#include "text.h"
#include "tex_cache.h"
#include "plrilha.h"
#include "atraso_saida_shot.h"

static int atrasoReal;
int video_audio_atraso_suportado(void) { return 1; }
int video_audio_atraso_obter(void) { return atrasoReal; }
void video_audio_atraso_definir(int ms) { atrasoReal = ms; }
static uint64_t faixaAtiva = 77;
uint64_t video_audio_atraso_faixa(void) { return faixaAtiva; }

static Uint32 relogio = 100000;
static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    relogio += 16;
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    player_atualizar(1.f / 60, relogio);
    faixas_atualizar(1.f / 60, relogio);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, 1920, 1080);
    glClearColor(.35f, .33f, .31f, 1); glClear(GL_COLOR_BUFFER_BIT);
    player_desenhar(relogio);
    faixas_desenhar(relogio);
    plrilha_desenhar(relogio);   // a folha cresce da ilha, como em app.c
    SDL_Delay(1);
  }
}
static void tecla(SDL_Keycode k) {
  SDL_Event ev; memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = k; faixas_evento(&ev);
  ev.type = SDL_KEYUP; faixas_evento(&ev);
  quadros(3);
}
static void regua(void) {
  faixas_abrir_em(0); quadros(30);
  assert(hub.pag == HB_AUDIO);
  hub.foco = HI_AATRASO; tecla(SDLK_RETURN); quadros(60);
  assert(hub.regua == HI_AATRASO);
}

int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : "/tmp";
  abrirGl();
  dados_iniciar(getenv("NUVIO_DADOS"));
  { char caminho[700]; FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
    f = fopen(caminho, "w"); assert(f); fprintf(f, "idioma 0\nselected_theme 2\n"); fclose(f);
    ajustes_dir(getenv("NUVIO_DADOS")); }
  ajustes_iniciar();
  { CatItem c; memset(&c, 0, sizeof c);
    snprintf(c.tipo, sizeof c.tipo, "movie");
    snprintf(c.imdb, sizeof c.imdb, "tt123");
    snprintf(c.titulo, sizeof c.titulo, "Fallout");
    snprintf(c.backdrop, sizeof c.backdrop, "deploy/app/art/19.jpg");
    cat_definir(&c, 1); }
  player_abrir(0, NULL);
  player_erro_fonte(); player_limpar_erro_fonte();
  faixas_reiniciar();
  quadros(20);

  // Saída não informada: a régua de sempre.
  regua(); salvar(dir, "O29-1-regua-sem-saida");
  tecla(SDLK_RETURN); tecla(SDLK_ESCAPE);

  // Soundbar com +100 ms guardados: o estado aprovado.
  som_rota_definir(29); som_atraso_definir(SOM_SOUNDBAR, 100);
  regua(); salvar(dir, "O29-1-regua");
  tecla(SDLK_DOWN); tecla(SDLK_LEFT); quadros(40); salvar(dir, "O29-1-regua-so-este-video");
  // O fone entra com a régua aberta.
  som_rota_definir(8); quadros(60); salvar(dir, "O29-1-regua-troca-fone");
  tecla(SDLK_RETURN); tecla(SDLK_ESCAPE);
  som_rota_definir(2); regua(); salvar(dir, "O29-1-regua-tv");
  tecla(SDLK_ESCAPE); quadros(60); salvar(dir, "O29-1-folha");

  // Régua aberta antes de a faixa ser reconhecida: o Voltar ainda desfaz o
  // "Só este vídeo". Reconhecida no quadro, no passo e no próprio Voltar.
  som_rota_definir(29);
  for (int caso = 0; caso < 3; caso++) {
    faixaAtiva = 900 + caso;   // o que já está guardado para a faixa
    quadros(5);
    aplicarAtrasoAudio(200);
    faixaAtiva = 0;
    atrasoTemporario = 100;
    quadros(5);
    assert(atrasoTitMs == 100);
    regua();   // com atraso no título, abre em "Só este vídeo"
    assert(!somEscopo && !hub.atrasoChaveAntes);
    // Pedido feito ainda sem faixa: o Voltar também o desfaz.
    tecla(SDLK_RIGHT);
    assert(atrasoTemporario == 150);
    faixaAtiva = 900 + caso;
    if (caso == 0) { quadros(5); assert(atrasoTitMs == 200); tecla(SDLK_RIGHT); }
    // Sem quadro entre a faixa chegar e a tecla.
    if (caso == 1) {
      SDL_Event ev; memset(&ev, 0, sizeof ev);
      ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_RIGHT; faixas_evento(&ev);
    }
    if (caso < 2) { quadros(5); assert(atrasoTitMs == 250); }
    { SDL_Event ev; memset(&ev, 0, sizeof ev);
      ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_ESCAPE; faixas_evento(&ev); }
    quadros(5);
    assert(atrasoTitMs == 200 && atrasoTemporario == 100);
    assert(atrasoIndice() >= 0 && atrasos[atrasoIndice()].ms == 200);
    tecla(SDLK_ESCAPE); quadros(30);
  }
  puts("atraso_saida_shot_player: ok");
  return 0;
}
