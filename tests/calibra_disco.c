// Exercita o assistente real por controle remoto. Uma segunda execucao em
// processo limpo confere a persistencia sem depender do cache desta sessao.
#include "ajustes.h"
#include "calibra.h"
#include "dados.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern void ajustes_teste_sense_falha_etapa(int etapa);
static Uint32 hora;
Uint32 SDLCALL calibra_teste_hora(void) { return hora; }
// Dublês so para o assistente e o gravador (ver calibra_disco.sh).
static int fileiras, persistente = 1, descargas;
int calibra_teste_fileiras(void) { return fileiras; }
int calibra_teste_persistente(void) { return persistente; }
void calibra_teste_descarga(void) { descargas++; }

static void tecla(SDL_Keycode k, int repetir) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.repeat = repetir;
  calibra_evento(&e);
}
static void nivel(int n) {
  for (int i = 0; i < 5; i++) tecla(SDLK_LEFT, 0);
  for (int i = 0; i < n; i++) tecla(SDLK_RIGHT, 0);
  tecla(SDLK_RETURN, 0);
}
static void checar(int luz, int texto) {
  assert(ajustes_luz_fundo() == luz && ajustes_texto_brilho() == texto);
}
static void comparar(const char *nome, const char *esperado) {
  DadosLerEstado estado;
  char *s = dados_ler_estado(nome, &estado);
  if (esperado) assert(estado == DADOS_LER_OK && s && !strcmp(s, esperado));
  else assert(!s && estado == DADOS_LER_AUSENTE);
  free(s);
}
static void escrever(const char *nome, const char *s) {
  FILE *f = fopen(nome, "wb");
  assert(f && fputs(s, f) >= 0 && !fclose(f));
}

// Simula queda durante ou logo apos a troca dos destinos. O diario decide
// se o reinicio deve repor a dupla anterior ou manter a nova.
static void interromper(int confirmado, const char *antes, const char *marca) {
  escrever("ajustes.txt.kit-bak", antes);
  if (marca) escrever(DADOS_CALIBRACAO ".kit-bak", marca);
  if (!confirmado) {
    assert(!rename(DADOS_CALIBRACAO, DADOS_CALIBRACAO ".tmp"));
  }
  escrever(confirmado ? ".dados-lote.done" : ".dados-lote.pend",
           marca ? "1 ajustes.txt\n1 calibracao.txt\n" : "1 ajustes.txt\n0 calibracao.txt\n");
}

enum { CANCELAR, SALVAR, TMP_NEGADO, MARCA_NEGADA, FLUSH, FECHAR, TROCAR, LOTE_NEGADO,
       INTERROMPER, CONFIRMADO };

static void preparar(const char *dir, const char *marca) {
  assert(!chdir(dir));
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  assert(dados_gravar("ajustes.txt", "homeLayoutLocal 2\nfundoDinamicaLocal 4\nluzFundoLocal 0\ntextoBrilhoLocal 3\n"));
  if (marca) assert(dados_gravar(DADOS_CALIBRACAO, marca));
}
// Home limpa por mais de 1,5 s. E o que abre o assistente pela primeira vez.
static void homeParada(void) {
  fileiras = 1;
  hora = 5000;
  calibra_decidir(1);
  hora += 1600;
  calibra_decidir(1);
}

// "nova": sem marca, abre. "diario": o lote interrompido esta truncado e a
// marca valida nao pode ser lida. Isso nao e primeira execucao.
static void casoDiario(const char *dir, int truncado) {
  static const char marca[] = "v=1 gravou=1 luz=0 texto=3\n";
  static const char diario[] = "1 ajustes.txt\n1 calibracao.tx";
  preparar(dir, truncado ? marca : NULL);
  ajustes_dir(dir);
  checar(0, 3);
  if (truncado) escrever(".dados-lote.pend", diario);
  homeParada();
  assert(calibra_aberta() == !truncado);
  if (!truncado) return;
  // Pelos Ajustes ela abre, com os niveis em vigor e nao com a sugestao.
  calibra_abrir();
  assert(calibra_aberta());
  checar(0, 3);
  assert(!ajustes_calibra_gravar(1, 1));
  checar(0, 3);
  // O diario e os dois arquivos continuam como estavam, para a recuperacao.
  char b[80] = "";
  FILE *f = fopen(".dados-lote.pend", "rb");
  assert(f && fread(b, 1, sizeof b - 1, f) == strlen(diario) && !strcmp(b, diario) && !fclose(f));
  assert(!remove(".dados-lote.pend"));
  comparar(DADOS_CALIBRACAO, marca);
  assert(ajustes_calibra_gravar(1, 1));
  checar(1, 1);
}

// Tizen Web com o IndexedDB bloqueado: a escolha vale na sessao e o assistente
// fecha. Repetir nunca daria certo, porque a montagem so acontece ao abrir.
static void casoPersistencia(const char *dir) {
  preparar(dir, NULL);
  ajustes_dir(dir);
  hora = 5000;
  calibra_abrir();
  hora += 500;
  const int temLuz = ajustes_home_layout() == HOME_LAYOUT_DINAMICA && ajustes_fundo_din() == 4;
  if (temLuz) nivel(1);
  nivel(1);
  persistente = 0;
  tecla(SDLK_RETURN, 0);
  assert(!calibra_aberta());
  checar(temLuz ? 1 : 0, 1);
  persistente = 1;
}

// Nenhuma pasta aceita escrita: main.c aponta os ajustes para a pasta da arte.
static void casoSemPasta(const char *dir) {
  char arte[1200];
  snprintf(arte, sizeof arte, "%s/arte", dir);
  assert(!mkdir(arte, 0755) && !dados_dir()[0]);
  persistente = 0;
  ajustes_dir(arte);
  assert(ajustes_calibra_gravar(1, 2));
  checar(1, 2);
  // Com a pasta de dados noutro lugar, a recusa de antes continua.
  persistente = 1;
  assert(!ajustes_calibra_gravar(3, 0));
  checar(1, 2);
}

static void sinal(int fd) { assert(write(fd, "x", 1) == 1); }
static void espera(int fd) { char c; assert(read(fd, &c, 1) == 1); }
static void filhoOk(pid_t pid) {
  int st;
  assert(waitpid(pid, &st, 0) == pid && WIFEXITED(st) && !WEXITSTATUS(st));
}

#define TMP_CAL "calibracao-ajustes.tmp"
static int ida[2], volta[2];
static int outraInstancia(void *contexto) {
  (void)contexto;
  escrever(TMP_CAL, "da outra instancia\n");
  sinal(ida[1]);
  espera(volta[0]);
  comparar(TMP_CAL, "da outra instancia\n");
  return !remove(TMP_CAL);
}
// A outra instancia esta no meio da gravacao dela, com a trava do lote.
static void casoTrava(const char *dir) {
  preparar(dir, NULL);
  assert(!pipe(ida) && !pipe(volta));
  pid_t pid = fork();
  assert(pid >= 0);
  if (!pid) _exit(dados_lote_executar(outraInstancia, NULL) ? 0 : 1);
  espera(ida[0]);
  ajustes_dir(dir);
  int gravou = ajustes_calibra_gravar(1, 2);
  sinal(volta[1]);
  filhoOk(pid);
  assert(!gravou);
  assert(ajustes_calibra_gravar(1, 2));
  checar(1, 2);
}

static int numero(const char *s, const char *chave) {
  const char *p = strstr(s, chave);
  assert(p);
  return atoi(p + strlen(chave));
}
static int parInteiro(void *contexto) {
  (void)contexto;
  char *a = dados_ler("ajustes.txt"), *m = dados_ler(DADOS_CALIBRACAO);
  assert(a && m);
  int ok = numero(a, "luzFundoLocal ") == numero(m, "luz=") &&
           numero(a, "textoBrilhoLocal ") == numero(m, "texto=");
  free(a);
  free(m);
  return ok;
}
static int gravarMuitas(const char *dir, int luz, int texto) {
  int n = 0;
  ajustes_dir(dir);
  for (int i = 0; i < 40; i++) {
    if (!ajustes_calibra_gravar(luz, texto)) continue;   // a outra estava com a trava
    n++;
    assert(dados_lote_executar(parInteiro, NULL));
  }
  return n;
}
static void casoCorrida(const char *dir) {
  preparar(dir, NULL);
  pid_t pid = fork();
  assert(pid >= 0);
  if (!pid) _exit(gravarMuitas(dir, 0, 3) ? 0 : 1);
  assert(gravarMuitas(dir, 3, 0));
  filhoOk(pid);
  assert(dados_lote_executar(parInteiro, NULL));
  assert(access(TMP_CAL, F_OK));
}

static int caso(const char *nome, const char *dir) {
  if (!strcmp(nome, "nova")) casoDiario(dir, 0);
  else if (!strcmp(nome, "diario")) casoDiario(dir, 1);
  else if (!strcmp(nome, "persistencia")) casoPersistencia(dir);
  else if (!strcmp(nome, "sempasta")) casoSemPasta(dir);
  else if (!strcmp(nome, "trava")) casoTrava(dir);
  else if (!strcmp(nome, "corrida")) casoCorrida(dir);
  else return 2;
  printf("CAL %s ok\n", nome);
  return 0;
}

int main(int argc, char **argv) {
  if (argc == 2) {
    const char *d = getenv("NUVIO_DADOS");
    assert(d && strstr(d, "/nuvio-calibra.") && strstr(d, "/dados-"));
    return caso(argv[1], d);
  }
  assert(argc == 8);
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && strstr(dir, "/nuvio-calibra.") && strstr(dir, "/dados-"));
  int oled = atoi(argv[1]), rota = atoi(argv[2]), vista = atoi(argv[3]);
  int acao = atoi(argv[4]), luz = atoi(argv[5]), texto = atoi(argv[6]), reler = atoi(argv[7]);
  int temLuz = rota == 0, salvar = acao != CANCELAR && acao != MARCA_NEGADA && acao != FLUSH;
  int aplicado = salvar && acao != INTERROMPER;
  const char *anterior = vista ? "v=1 gravou=1 luz=0 texto=3\n" : NULL;
  assert(calibra_modelo_oled("OLED65C9") && !calibra_modelo_oled(NULL));
  assert(!calibra_modelo_oled("Neo QLED") && !calibra_modelo_oled("Mini LED"));
  assert(!calibra_modelo_oled("65OLED") && !calibra_modelo_oled("oled"));
  assert(calibra_modelo_oled(getenv("NUVIO_TV_MODEL")) == oled);
  assert(!chdir(dir));
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  if (!reler) {
    char b[256];
    snprintf(b, sizeof b, "homeLayoutLocal %d\nfundoDinamicaLocal %d\nluzFundoLocal 0\ntextoBrilhoLocal 3\ncwRetomarAutoLocal 1\n",
             rota == 2 ? HOME_LAYOUT_MODERNA : HOME_LAYOUT_DINAMICA, rota == 1 ? 1 : 4);
    assert(dados_gravar("ajustes.txt", b));
    if (vista) assert(dados_gravar(DADOS_CALIBRACAO, anterior));
  }
  ajustes_dir(dir);
  assert(ajustes_cw_retomar_auto());
  assert((ajustes_home_layout() == HOME_LAYOUT_DINAMICA && ajustes_fundo_din() == 4) == temLuz);
  if (!temLuz) luz = 0;
  char marca[80];
  snprintf(marca, sizeof marca, "v=1 gravou=%d luz=%d texto=%d\n", salvar, luz, texto);
  if (reler) {
    checar(aplicado ? luz : 0, aplicado ? texto : 3);
    comparar(DADOS_CALIBRACAO, acao == INTERROMPER ? anterior : marca);
    assert(access("ajustes.tmp", F_OK) && access("calibracao-ajustes.tmp", F_OK) &&
           access("ajustes.txt.tmp", F_OK) &&
           access(DADOS_CALIBRACAO ".tmp", F_OK) && access(".dados-lote.pend", F_OK) &&
           access(".dados-lote.done", F_OK) && access("ajustes.txt.kit-bak", F_OK) &&
           access(DADOS_CALIBRACAO ".kit-bak", F_OK));
    calibra_abrir();
    if (acao != INTERROMPER || vista) checar(aplicado ? luz : 0, aplicado ? texto : 3);
    puts("CAL releitura ok");
    return 0;
  }

  char *antes = dados_ler("ajustes.txt");
  assert(antes && *antes);
  checar(0, 3);
  hora = 0xffffff40u;
  calibra_abrir();
  assert(calibra_aberta());
  checar(vista || !temLuz ? 0 : (oled ? 1 : 2), vista ? 3 : (oled ? 2 : 1));
  hora += 399;
  tecla(SDLK_ESCAPE, 0);
  assert(calibra_aberta());
  hora++;
  tecla(SDLK_ESCAPE, 1);
  tecla(SDLK_RETURN, 1);
  assert(calibra_aberta());
  if (temLuz) nivel(luz);
  nivel(texto);
  checar(luz, texto);
  tecla(SDLK_RIGHT, 0);
  tecla(SDLK_RETURN, 0); // Refazer nao grava.
  comparar("ajustes.txt", antes);
  comparar(DADOS_CALIBRACAO, anterior);
  tecla(SDLK_RETURN, 0);
  if (temLuz) tecla(SDLK_RETURN, 0);

  if (acao >= TMP_NEGADO && acao <= LOTE_NEGADO) {
    const char *bloqueio = acao == TMP_NEGADO ? "calibracao-ajustes.tmp" :
                           acao == MARCA_NEGADA ? DADOS_CALIBRACAO ".tmp" :
                           acao == LOTE_NEGADO ? "ajustes.txt.tmp" : NULL;
    if (bloqueio) assert(!mkdir(bloqueio, 0700));
    else ajustes_teste_sense_falha_etapa(acao - FLUSH + 1);
    tecla(SDLK_RETURN, 0);
    assert(calibra_aberta());
    checar(0, 3);
    if (bloqueio) assert(!rmdir(bloqueio));
    ajustes_teste_sense_falha_etapa(0);
    tecla(SDLK_RETURN, 1); // Segurar OK nao confirma a nova tentativa.
    assert(calibra_aberta());
    checar(0, 3);
    comparar("ajustes.txt", antes);
    comparar(DADOS_CALIBRACAO, anterior);
    if (acao == LOTE_NEGADO) {
      tecla(SDLK_RIGHT, 0);
      tecla(SDLK_RETURN, 0);
      checar(luz, texto);
      tecla(SDLK_RETURN, 0);
      if (temLuz) tecla(SDLK_RETURN, 0);
    }
  }
  if (salvar) {
    escrever("ajustes.tmp", "outra gravacao\n");
    tecla(SDLK_RETURN, 0);
    comparar("ajustes.tmp", "outra gravacao\n");
    assert(!remove("ajustes.tmp"));
  }
  else {
    tecla(SDLK_AC_BACK, 0);
    checar(luz, texto);
    if (temLuz) tecla(SDLK_BACKSPACE, 0);
    tecla(SDLK_ESCAPE, 0);
  }
  assert(!calibra_aberta());
  checar(salvar ? luz : 0, salvar ? texto : 3);
  comparar(DADOS_CALIBRACAO, marca);
  if (!salvar) comparar("ajustes.txt", antes);
  if (acao == INTERROMPER || acao == CONFIRMADO) interromper(acao == CONFIRMADO, antes, anterior);
  free(antes);
  puts("CAL fluxo ok");
  return 0;
}
