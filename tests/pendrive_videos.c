// O30: o video do pendrive pelo app inteiro, com o video simulado. Ponto por arquivo
// so nesta TV, nada do nome/caminho/id para fora, e a retirada durante o filme.
#include "../src/video.h"
// Espia o que o app diz ao video antes de abrir (no coto as duas funcoes sao mudas).
static int espiaDv = -1, espiaMp4 = -1;
#define video_definir_dv(v)  (espiaDv = (v), video_definir_dv(v))
#define video_definir_mp4(v) (espiaMp4 = (v), video_definir_mp4(v))
// O texto de erro que a sonda-depois-da-recusa le (no coto ele e vazio).
static const char *espiaErro = "";
#define video_erro_texto() (espiaErro)
#include "../src/app.c"
#undef video_erro_texto
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdatomic.h>
#include "../src/capmkv.h"
#include "../src/mkv.h"
#include "../src/mkvass.h"
#include "../src/seekprobe.h"
#include "../src/tbburn.h"

static char usb[] = "/tmp/nuvio-pv-usb.XXXXXX";
static VideoSimulacao sim;

// Toda sonda de rede sai num fio proprio: fio criado = pedido que ia sair.
static atomic_int fios;
int __real_pthread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *u) {
  atomic_fetch_add(&fios, 1);
  return __real_pthread_create(t, a, f, u);
}
// O que o player entrega a sincronia de legenda (que busca referencia pela rede).
static int nPassos, passosComEndereco;
void __real_legsync_passo(const char *, double, double, int, unsigned);
void __wrap_legsync_passo(const char *url, double pos, double folga, int sensivel, unsigned agora) {
  nPassos++;
  if (url && url[0]) passosComEndereco++;
  __real_legsync_passo(url, pos, folga, sensivel, agora);
}
static int escolherNada(const char *const *i, int n, const void *c) { (void)i; (void)n; (void)c; return -1; }
static void sCap(const char *u) { capmkv_iniciar(u); }
static void sPre(const char *u) { mkvass_prebuscar(u, (MkvassEscolher)escolherNada, 0.0); mkvass_parar(); }
static void sAss(const char *u) { mkvass_iniciar(u, 3); mkvass_parar(); }
static void sOrd(const char *u) { mkvass_iniciar_ordinal(u, 0); mkvass_parar(); }
static void sSeek(const char *u) { seekprobe_iniciar(u, ""); }
static void sTbb(const char *u) { tbburn_pedir(u, 0, 0); }
static void sTbbRe(const char *u) { tbburn_readicionar(u, 0, 0); }
static void sRecusa(const char *u) { video_tocar(u); espiaErro = "ConnectionFailed"; sondarAposRecusa(); espiaErro = ""; }
// Cada sonda com o arquivo (caminho puro e file://) nao sai; com http sai (o controle).
static void sondas(void) {
  static const struct { const char *nome; void (*f)(const char *); } S[] = {
    { "capmkv", sCap }, { "mkvass_prebuscar", sPre }, { "mkvass_iniciar", sAss }, { "mkvass_ordinal", sOrd },
    { "seekprobe", sSeek }, { "tbburn_pedir", sTbb }, { "tbburn_readicionar", sTbbRe }, { "recusa", sRecusa } };
  char cam[700], uri[800], seg[800];
  snprintf(cam, sizeof cam, "%s/Filme.Secreto.2021.mkv", usb);
  snprintf(uri, sizeof uri, "file://%s", cam);
  for (unsigned i = 0; i < sizeof S / sizeof *S; i++) {
    char http[64];
    int antes = atomic_load(&fios);
    S[i].f(cam); S[i].f(uri);
    printf("sonda %s: %d pedido(s) com o arquivo\n", S[i].nome, atomic_load(&fios) - antes);
    assert(atomic_load(&fios) == antes);
    snprintf(http, sizeof http, "http://127.0.0.1:9/c%u.mkv", i);
    antes = atomic_load(&fios);
    S[i].f(http);
    assert(atomic_load(&fios) > antes);
    SDL_Delay(100);
  }
  assert(!strcmp(rede_url_publica(cam, seg, sizeof seg), "/..."));
  assert(!strcmp(rede_url_publica(uri, seg, sizeof seg), "file:///..."));
  assert(!strcmp(rede_url_publica("http://h.invalid/a/b", seg, sizeof seg), "http://h.invalid/..."));
  // A sonda de MKV direta (a do .tpk) com caminho: a rede recusa, como sempre recusou
  // para os arquivos do proprio app, e o registro dela nao leva o nome.
  { MkvFaixa fx[4]; assert(mkv_faixas(cam, fx, 4) == 0 && mkv_faixas(uri, fx, 4) == 0); }
  fflush(stdout);
  puts("PASS: nenhuma sonda de rede recebe o arquivo");
}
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
// O vigia com o relogio na mao: um exame, e o resultado adotado sem comecar outro.
static int exame(const char *c, uint32_t t) {
  usbvideos_sumiu(c, t); SDL_Delay(80);
  return usbvideos_sumiu(c, t + 1);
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
  // Uma fonte de addon com Dolby Vision em MP4 foi a ultima a tocar.
  { Stream s; memset(&s, 0, sizeof s);
    snprintf(s.url, sizeof s.url, "http://127.0.0.1/a.mp4"); s.dolbyVision = 1; s.mp4 = 1;
    stream_definir_lista(&s, 1); stream_definir_atual(0); assert(stream_atual() == 0);
    video_definir_dv(1); video_definir_mp4(1); }
  guiaVodEntrada();
  assert(espiaDv == 0 && espiaMp4 == 0 && stream_atual() < 0);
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
  // "Salvar" do celular no arquivo que esta tocando: recusado (o de catalogo salva).
  { CatItem o = {0};
    snprintf(o.imdb, sizeof o.imdb, "tt0000009"); snprintf(o.tipo, sizeof o.tipo, "movie");
    assert(salvos_definir(&o, 1) == 1);   // quem ja tem lista nao ouve a pergunta: grava direto
    salvarAlternarIndice(player_indice());
    assert(!salvos_tem(id) && salvos_n() == 1);
    snprintf(o.imdb, sizeof o.imdb, "tt0000008");
    salvarAlternarIndice(cat_acrescentar(&o));
    assert(salvos_tem("tt0000008") && salvos_n() == 2); }
  puts("PASS: o arquivo do pendrive nao entra na biblioteca");
  assistir(590.0, 900); video(600.0, 1, 0); quadros(40);
  assert(nPassos > 0 && passosComEndereco == 0);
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

  // Retirado com a pergunta de retomada no ar: a ilha promete o ponto do disco.
  { FILE *f = fopen(arq, "w"); assert(f); for (int i = 0; i < 4096; i++) fputc('x', f); fclose(f); }
  tocar(id2, sizeof id2);
  usbvideos_ponto_gravar(id2, 1122.0, 3000.0, 90);
  player_encerrar(); usbPasso(SDL_GetTicks());
  tocar(id2, sizeof id2);
  sim.buscaMove = 1; video(0.0, 1, 0); quadros(100);
  { double p, d; assert(!player_ponto_local(&p, &d)); }
  assert(!unlink(arq));
  for (int i = 0; i < 300 && !player_pendrive_fora(); i++) quadros(1);
  assert(player_pendrive_fora() && player_pendrive_ponto() == 1122.0);
  assert(usbvideos_ponto_ler(id2, &pos, &dur) && pos == 1122.0);
  puts("PASS: retirado com a pergunta no ar mostra o ponto salvo");
  player_encerrar(); usbPasso(SDL_GetTicks());
  // Sem ponto nenhum nao ha o que prometer.
  usbvideos_esquecer();
  { FILE *f = fopen(arq, "w"); assert(f); fputs("w", f); fclose(f); }
  tocar(id2, sizeof id2);
  video(0.0, 1, 0); quadros(20);
  assert(!unlink(arq));
  for (int i = 0; i < 300 && !player_pendrive_fora(); i++) quadros(1);
  assert(player_pendrive_fora() && player_pendrive_ponto() == 0.0);
  puts("PASS: sem ponto nao promete continuar");
  player_encerrar(); usbPasso(SDL_GetTicks());

  // O catalogo remonta durante o filme: o player repoe o item, sem o id no log.
  { FILE *f = fopen(arq, "w"); assert(f); fputs("q", f); fclose(f); }
  tocar(id2, sizeof id2);
  { static CatItem v[2];
    v[1] = *cat_item(player_indice());
    snprintf(v[0].imdb, sizeof v[0].imdb, "tt0000001"); snprintf(v[0].tipo, sizeof v[0].tipo, "movie");
    cat_definir_tudo(v, 1, NULL, 0); quadros(5);                  // saiu do catalogo
    assert(cat_n() == 2 && usbvideos_e_id(cat_item(player_indice())->imdb));
    cat_definir_tudo(&v[1], 1, NULL, 0); quadros(5);              // mudou de lugar
    assert(usbvideos_e_id(cat_item(player_indice())->imdb)); }
  player_encerrar(); usbPasso(SDL_GetTicks());
  usbvideos_esquecer();
  { FILE *f = fopen(arq, "w"); assert(f); for (int i = 0; i < 4096; i++) fputc('x', f); fclose(f); }
  sondas();

  // O vigia: arquivo sem permissao nao e retirada; uma falha so tambem nao.
  { char longe[640]; uint32_t t = 1000;
    snprintf(longe, sizeof longe, "%s.fora", arq);
    usbvideos_fechar(); listar(); assert(usbvideos_tocar(0));
    { char a[24], b[200], c[USBMEDIA_CAMINHO]; assert(usbvideos_pediu(a, sizeof a, b, sizeof b, c, sizeof c)); }
    if (geteuid()) {
      assert(!chmod(arq, 0));
      usbvideos_vigiar_de_novo();
      for (int i = 0; i < 4; i++, t += 800) assert(!exame(arq, t));
      assert(!chmod(arq, 0644));
    }
    usbvideos_vigiar_de_novo();
    assert(!exame(arq, t += 800));
    assert(!rename(arq, longe));
    assert(!exame(arq, t += 800));                 // 1a falha
    assert(!rename(longe, arq));
    assert(!exame(arq, t += 800));                 // voltou: zera a conta
    assert(!rename(arq, longe));
    assert(!exame(arq, t += 800));
    assert(exame(arq, t += 800));                  // 2a seguida
    assert(!rename(longe, arq));
    // O volume inteiro fora: um exame basta.
    snprintf(longe, sizeof longe, "%s.fora", usb);
    usbvideos_vigiar_de_novo();
    assert(!exame(arq, t += 800));
    assert(!rename(usb, longe));
    assert(exame(arq, t += 800));
    assert(!rename(longe, usb));
  }
  puts("PASS: so volume fora ou duas falhas de disco seguidas sao retirada");
  { char cmd[700]; snprintf(cmd, sizeof cmd, "rm -rf '%s' '%s'", usb, dir); assert(!system(cmd)); }
  puts("pendrive_videos: PASS");
  return 0;
}
