// O30: o video do pendrive pelo app inteiro, com o video simulado. Ponto por arquivo
// so nesta TV, nada do nome/caminho/id para fora, e a retirada durante o filme.
#include "../src/app.c"
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>

static char usb[] = "/tmp/nuvio-pv-usb.XXXXXX";
static VideoSimulacao sim;

static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    Uint32 agora = SDL_GetTicks();
    player_atualizar(0.05f, agora);
    usbPasso(agora);
    SDL_Delay(10);
  }
}
static void video(double pos, int tocando, int falhou) {
  sim.aceita = 1; sim.pronto = !falhou; sim.tocando = tocando; sim.falhou = falhou;
  sim.pos = pos; sim.duracao = 3000.0;
  video_simular(&sim);
}
// Tempo de verdade assistido: sem ele o player nao grava progresso nenhum.
static void assistir(double de, int n) {
  for (int i = 0; i < n; i++) { video(de + i * 0.012, 1, 0); quadros(1); }
}
static void listar(void) {
  int e = USBV_LENDO;
  usbvideos_ler();
  for (int i = 0; i < 2000 && (e = usbvideos_estado()) == USBV_LENDO; i++) SDL_Delay(5);
  assert(e == USBV_PRONTA && usbvideos_n() == 1);
}
static void tocar(char *id, size_t n) {
  video(0.0, 1, 0);
  listar();
  assert(usbvideos_tocar(0));
  guiaVodEntrada();
  assert(player_aberto() && player_arquivo_usb());
  const CatItem *c = cat_item(player_indice());
  assert(c && usbvideos_e_id(c->imdb) && !strcmp(c->titulo, "Filme Secreto"));
  snprintf(id, n, "%s", c->imdb);
}
static void ok(SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  player_evento(&e);
}

int main(void) {
  char dir[] = "/tmp/nuvio-pv.XXXXXX", arq[600], id[24], id2[24];
  double pos = 0, dur = 0;
  setvbuf(stdout, NULL, _IONBF, 0);
  assert(mkdtemp(dir) && mkdtemp(usb));
  setenv("NUVIO_DADOS", dir, 1); setenv("NUVIO_USB_MEDIA", usb, 1);
  snprintf(arq, sizeof arq, "%s/Filme.Secreto.2021.mkv", usb);
  { FILE *f = fopen(arq, "w"); assert(f); for (int i = 0; i < 4096; i++) fputc('x', f); fclose(f); }
  dados_iniciar(dir); player_dir(dir); ajustes_dir(dir);
  sim.ativaAoTocar = 0;

  tocar(id, sizeof id);
  assert(!strcmp(video_url_atual(), arq));                       // Samsung/desktop: caminho puro
  { CatItem it; int t, e; assert(!player_ultimo_titulo(&it, &t, &e)); }   // nem ilha, nem Sense
  assistir(590.0, 900); video(600.0, 1, 0); quadros(40);
  { double p, d; assert(player_ponto_local(&p, &d) && p == 600.0 && d == 3000.0); }
  player_encerrar(); usbPasso(SDL_GetTicks());
  assert(usbvideos_ponto_ler(id, &pos, &dur) && pos == 600.0 && dur == 3000.0);
  puts("PASS: o ponto fica gravado por arquivo");

  tocar(id2, sizeof id2);
  assert(!strcmp(id, id2));
  // Continua do ponto com o comportamento de sempre: a pergunta P8 e o OK busca.
  sim.buscaMove = 1; video(0.0, 1, 0); quadros(100);
  { double p, d; assert(!player_ponto_local(&p, &d)); }          // pergunta no ar
  ok(SDLK_RETURN); quadros(20);
  assert(video_pos() == 600.0);
  puts("PASS: reabrir o mesmo arquivo continua do ponto");
  video(700.0, 1, 0); quadros(40);
  // A retirada durante o filme: para, guarda o ponto, nenhuma outra fonte.
  assert(!unlink(arq));
  for (int i = 0; i < 300 && !player_pendrive_fora(); i++) quadros(1);
  assert(player_pendrive_fora() && !player_fonte_falhou() && player_aberto());
  assert(usbvideos_ponto_ler(id, &pos, &dur) && pos == 700.0);
  video(0.0, 0, 1); quadros(200);
  assert(!player_fonte_falhou() && usbvideos_ponto_ler(id, &pos, &dur) && pos == 700.0);
  puts("PASS: retirado no filme: para, guarda o ponto, sem cartao de erro");
  usbvideos_fechar();
  ok(SDLK_RETURN); usbPasso(SDL_GetTicks());
  assert(player_quer_sair() && usbvideos_estado() != USBV_FECHADA);   // voltou a lista
  puts("PASS: OK em Voltar a lista sai do player e rele a lista");
  player_encerrar(); usbPasso(SDL_GetTicks()); usbvideos_fechar();

  // Reconectado depois de sair com Voltar: a retirada anterior nao vale mais.
  { FILE *f = fopen(arq, "w"); assert(f); fputs("zz", f); fclose(f); }
  tocar(id2, sizeof id2);
  video(0.0, 1, 0); quadros(100);
  assert(!unlink(arq));
  for (int i = 0; i < 300 && !player_pendrive_fora(); i++) quadros(1);
  assert(player_pendrive_fora());
  usbvideos_fechar();
  ok(SDLK_ESCAPE); usbPasso(SDL_GetTicks());
  assert(player_quer_sair() && usbvideos_estado() == USBV_FECHADA);
  player_encerrar(); usbPasso(SDL_GetTicks());

  // Com o arquivo no lugar, o que nao toca e o erro de sempre, nao a retirada.
  { FILE *f = fopen(arq, "w"); assert(f); fputs("y", f); fclose(f); }
  tocar(id2, sizeof id2);
  assert(strcmp(id, id2));
  sim.buscaMove = 1; video(0.0, 1, 0); quadros(100);
  { double p, d; assert(video_pos() == 0.0 && (player_ponto_local(&p, &d) ? p < 1.0 : 1)); }   // outro arquivo nao herda
  video(0.0, 0, 1);
  for (int i = 0; i < 300 && !player_fonte_falhou(); i++) quadros(1);
  assert(player_fonte_falhou() && !player_pendrive_fora() && stream_atual() < 0);
  puts("PASS: arquivo que nao toca mostra o erro do player");
  player_encerrar(); usbPasso(SDL_GetTicks());

  usbvideos_ponto_gravar(id, 2990.0, 3000.0, 90);                  // concluido: o ponto sai
  assert(!usbvideos_ponto_ler(id, &pos, &dur));
  { char cmd[900];
    usbvideos_ponto_gravar(id, 900.0, 3000.0, 90);
    // Fora do usb-pontos.txt (so ids), nada em disco fala do arquivo.
    snprintf(cmd, sizeof cmd, "! grep -rIiE 'secreto|usb:|%s' '%s' --exclude=usb-pontos.txt", strrchr(usb, '/') + 1, dir);
    assert(!system(cmd));
    snprintf(cmd, sizeof cmd, "! grep -qiE 'secreto|%s' '%s/usb-pontos.txt'", strrchr(usb, '/') + 1, dir);
    assert(!system(cmd));
  }
  puts("PASS: nada do arquivo no disco alem do ponto por id");
  usbvideos_esquecer();
  assert(!usbvideos_ponto_ler(id, &pos, &dur));
  { char cmd[700]; snprintf(cmd, sizeof cmd, "rm -rf '%s' '%s'", usb, dir); assert(!system(cmd)); }
  puts("pendrive_videos: PASS");
  return 0;
}
