// O30 no Android: a permissao (so no OK, negada, parcial, infantil), a raiz que vem do
// StorageManager, a pasta Android fora, o file:// codificado e o aviso de retirada.
#include "../src/usbvideos.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// --- o lado Java e os vizinhos, de mentira ---
static char raiz[] = "/tmp/nuvio-pa.XXXXXX";
static int temVolume, perm, pedidos, pendente, recusaPedir;
int android_usb_raiz(char *out, size_t n) {
  out[0] = 0;
  if (!temVolume) return 0;
  snprintf(out, n, "%s", raiz);
  return 1;
}
// O motor P2P responde com a pasta do app no pendrive; a lista nao pode usa-la.
int p2pmotor_usb_volume(char *out, size_t n) {
  snprintf(out, n, "%s/Android/data/space.nuvio.nativelegacy/files", raiz);
  return 1;
}
int android_usb_permissao(void) { return perm; }
int android_usb_pedir(void) { if (recusaPedir) return 0; pedidos++; pendente = 1; return 1; }
int android_usb_pedindo(void) { return pendente; }
int perfis_ativo(void) { return 1; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *t) { (void)n; (void)t; return 1; }
void dados_apagar(const char *n) { (void)n; }

static void responder(int novo) { perm = novo; pendente = 0; }
static int ler(void) {
  usbvideos_ler();
  for (int i = 0; i < 500 && usbvideos_estado() == USBV_LENDO; i++) SDL_Delay(5);
  return usbvideos_estado();
}
static void criar(const char *rel) {
  char p[600];
  FILE *f;
  snprintf(p, sizeof p, "%s/%s", raiz, rel);
  for (char *b = p + strlen(raiz) + 1; (b = strchr(b, '/')); b++) { *b = 0; mkdir(p, 0755); *b = '/'; }
  assert((f = fopen(p, "wb")));
  fputs("x", f);
  fclose(f);
}
static int igual(const char *a, const char *b) { return a && !strcmp(a, b); }

static void permissao(void) {
  Uint32 t = 10000;
  // Nada pede sem OK: nem a linha, nem a leitura da lista.
  temVolume = 1; perm = 0;
  assert(!usbvideos_acesso_linha(t));
  assert(!pedidos);
  assert(usbvideos_acesso_passo() == USBA_NADA);
  // Perfil infantil nao pede.
  assert(usbvideos_acesso_ok(1) == USBA_NADA && !pedidos);
  // Sem volume removivel: como antes.
  temVolume = 0;
  assert(usbvideos_acesso_ok(0) == USBA_NADA && !pedidos);
  temVolume = 1;
  // O OK pede; negada, a linha diz e o app nao insiste sozinho.
  assert(usbvideos_acesso_ok(0) == USBA_ESPERAR && pedidos == 1);
  assert(usbvideos_acesso_passo() == USBA_ESPERAR);
  responder(0);
  assert(usbvideos_acesso_passo() == USBA_NADA);
  for (int i = 0; i < 5; i++) { t += 3000; assert(igual(usbvideos_acesso_linha(t), "Indisponível")); }
  assert(usbvideos_acesso_passo() == USBA_NADA && pedidos == 1);
  // Outro OK pede de novo; parcial: lista abre, a linha diz "Parcial".
  assert(usbvideos_acesso_ok(0) == USBA_ESPERAR && pedidos == 2);
  responder(2);
  assert(usbvideos_acesso_passo() == USBA_ABRIR);
  assert(igual(usbvideos_acesso_linha(t += 3000), "Parcial"));
  // Parcial: novo OK pede de novo; cancelar mantem a parcial e abre.
  assert(usbvideos_acesso_ok(0) == USBA_ESPERAR && pedidos == 3);
  responder(2);
  assert(usbvideos_acesso_passo() == USBA_ABRIR);
  assert(usbvideos_acesso_ok(0) == USBA_ESPERAR && pedidos == 4);
  responder(1);
  assert(usbvideos_acesso_passo() == USBA_ABRIR);
  assert(!usbvideos_acesso_linha(t += 3000));
  assert(usbvideos_acesso_ok(0) == USBA_ABRIR && pedidos == 4);
  // Sistema que nao deixa pedir: sem acesso nao abre, com parcial abre o que ha.
  recusaPedir = 1; perm = 0;
  assert(usbvideos_acesso_ok(0) == USBA_NADA);
  perm = 2;
  assert(usbvideos_acesso_ok(0) == USBA_ABRIR);
  recusaPedir = 0; perm = 1;
  // Volume fora: a linha volta ao texto de sempre.
  temVolume = 0;
  assert(!usbvideos_acesso_linha(t += 3000));
  temVolume = 1;
  puts("PASS: permissao so no OK; negada, parcial, infantil e sem volume");
}

static void lista(void) {
  static const char *const NOMES[] = { "Filme.Bom.2021.mkv", "Series/Nome.S01E02.mkv", "Clipes/android/Dentro.2019.mp4" };
  int achados = 0;
  for (int i = 0; i < 3; i++) criar(NOMES[i]);
  criar("Android/data/space.nuvio.nativelegacy/files/Meu.2020.mkv");
  criar("Android/data/outro.app/files/Do.App.2020.mkv");
  criar("ANDROID2/Fora.2018.mkv");   // so o nome exato
  assert(ler() == USBV_PRONTA && igual(usbvideos_raiz(), raiz));
  for (int i = 0; i < usbvideos_n(); i++) {
    const char *c = usbvideos_item(i)->caminho;
    assert(!strstr(c, "/Android/"));
    if (strstr(c, "/Clipes/android/")) achados++;
  }
  assert(usbvideos_n() == 4 && achados == 1);
  puts("PASS: raiz do StorageManager; pasta Android da raiz fora");
}

static void endereco(void) {
  char u[4096];
  usbvideos_url("/storage/AB-12/a b%c#d?e\xc3\xa9.mkv", 1, u, sizeof u);
  assert(igual(u, "file:///storage/AB-12/a%20b%25c%23d%3Fe%C3%A9.mkv"));
  usbvideos_url("/storage/AB-12/x.m3u8.mkv", 1, u, sizeof u);
  assert(igual(u, "file:///storage/AB-12/x.m3u8.mkv"));
  puts("PASS: file:// codificado");
}

static void retirada(void) {
  char cam[600], outro[600];
  assert(ler() == USBV_PRONTA);
  snprintf(cam, sizeof cam, "%s", usbvideos_item(0)->caminho);
  snprintf(outro, sizeof outro, "%s2", raiz);
  usbvideos_vigiar_de_novo();
  assert(!usbvideos_sumiu(cam, 100));
  usbvideos_retirado(outro);          // outro volume (ate com o mesmo comeco de nome)
  assert(!usbvideos_sumiu(cam, 100));
  snprintf(outro, sizeof outro, "%.*s", (int)strlen(raiz) - 1, raiz);
  usbvideos_retirado(outro);          // comeco do nome nao e o volume
  assert(!usbvideos_sumiu(cam, 100));
  usbvideos_retirado(raiz);
  // Na hora, com o arquivo ainda no lugar (o aviso vem antes da desmontagem).
  assert(!access(cam, R_OK) && usbvideos_sumiu(cam, 101) && usbvideos_sumiu(raiz, 101));
  usbvideos_retirado(NULL); usbvideos_retirado("");
  assert(ler() == USBV_PRONTA);       // recolocado: ler de novo limpa o aviso
  usbvideos_vigiar_de_novo();
  assert(!usbvideos_sumiu(cam, 2000) && usbvideos_n() == 4);
  puts("PASS: aviso de retirada vale na hora e so para o volume");
}

int main(void) {
  assert(mkdtemp(raiz));
  assert(!getenv("NUVIO_USB_MEDIA"));
  permissao();
  lista();
  endereco();
  retirada();
  usbvideos_fechar();
  puts("pendrive_android: OK");
  return 0;
}
