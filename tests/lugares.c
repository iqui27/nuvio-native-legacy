// Armazenamento: mede e apaga em pastas de verdade, numa pasta temporaria. So sai o que o
// app baixa de novo; gravacoes, pausa e arquivos da pessoa ficam.
#include "lugares.h"
#include "nvtmp.h"
#include "../src/directcache.c"
#include <SDL2/SDL.h>
#include <assert.h>
static char base[600], usb[700], tv[700], dvr[760];
static int temUsb = 1, parou, sobra, imgs;
const char *dados_dir(void) { return tv; }
const char *dvr_pasta(void) { return dvr; }
long tex_cache_disco_bytes(void) { return imgs ? 0 : 3 << 20; }
long cachearte_nativo_limpar(long *b) { (void)b; imgs++; return 1; }
int p2pmotor_ativo(void) { return 0; }
void p2pmotor_parar(void) { parou++; }
void p2pmotor_limpar_sobra(void) { sobra++; }
int p2pmotor_usb_volume(char *o, size_t n) { if (!temUsb) return 0; snprintf(o, n, "%s", usb); return 1; }
int p2pmotor_usb_presente(void) { return temUsb; }
void p2pmotor_usb_info(P2pmUsbInfo *o) { memset(o, 0, sizeof *o); }
int ajustes_direct_cache_usb(void) { return 1; }
unsigned ajustes_p2p_limite_mb(void) { return 0; }
int rede_baixar_stream(void) { return 0; }
int rede_baixar_fluxo(const char *u, int s, const char *const *c, int (*cb)(const char *, size_t, void *), void *d,
                      long long m, int *st, long long *b) { (void)u; (void)s; (void)c; (void)cb; (void)d; (void)m; (void)st; (void)b; return 0; }
void rede_parar_quando(int (*p)(void *), void *u) { (void)p; (void)u; }
static void cria(const char *d, const char *sub, const char *nome, int kb) {
  char p[1000], z[1024] = { 1 };
  FILE *f;
  snprintf(p, sizeof p, "mkdir -p '%s/%s'", d, sub); assert(!system(p));
  snprintf(p, sizeof p, "%s/%s/%s", d, sub, nome); f = fopen(p, "wb"); assert(f);
  for (int i = 0; i < kb; i++) assert(fwrite(z, 1, sizeof z, f) == sizeof z);
  fclose(f);
}
static int tem(const char *d, const char *r) { char p[1000]; snprintf(p, sizeof p, "%s/%s", d, r); return access(p, F_OK) == 0; }
static int perto(uint64_t v, int kb) { return v >= (uint64_t)kb * 1024 && v < (uint64_t)(kb + 64) * 1024; }
static void espera(Lugar *o) { SDL_Delay(30); for (int i = 0; i < 400 && (!lugares_ler(o) || lugares_limpando()); i++) SDL_Delay(10); SDL_Delay(60); assert(lugares_ler(o) && !lugares_limpando()); }
int main(void) {
  Lugar o[LUGAR_N];
  char c[700];
  snprintf(base, sizeof base, "%s/nuvio-lugares-%d", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp", (int)getpid());
  snprintf(usb, sizeof usb, "%s/usb", base); snprintf(tv, sizeof tv, "%s/tv", base); snprintf(dvr, sizeof dvr, "%s/dvr", tv);
  cria(usb, "wa", "123456", 256); cria(usb, "wa", "777", 128); cria(usb, "wa", "9-1.part", 64); cria(usb, "wa", "foto.jpg", 32);
  cria(usb, "nuvio-timeshift", "ts-1.ts", 512); cria(usb, "Nuvio/Gravacoes", "jogo.ts", 1024); cria(usb, "Fotos", "ferias.jpg", 300);
  cria(usb, "p2p", "da-pessoa.bin", 200);          // sem a marca: nao e nosso
  cria(tv, "p2p", "peca", 100); cria(tv, "dvr", "novela.ts", 400);
  assert(!lugares_ler(o));
  lugares_medir(0); espera(o);
  assert(o[LUGAR_TV].existe && o[LUGAR_TV].total > o[LUGAR_TV].livre && o[LUGAR_USB].existe);
  assert(perto(o[LUGAR_TV].filmes, 100) && perto(o[LUGAR_TV].gravacoes, 400) && o[LUGAR_TV].imagens == 3 << 20);
  assert(perto(o[LUGAR_USB].filmes, 480) && perto(o[LUGAR_USB].pausa, 512) && perto(o[LUGAR_USB].gravacoes, 1024));
  cria(usb, "p2p", ".nuvio", 0); lugares_medir(1); espera(o);
  assert(perto(o[LUGAR_USB].filmes, 680));          // com a marca, conta
  snprintf(jobServindo, sizeof jobServindo, "777"); // o player le este agora
  assert(!lugares_limpar(0) && lugares_limpar(LUGAR_FILMES) && !lugares_limpar(LUGAR_IMAGENS)); espera(o);
  assert(parou == 1 && sobra == 1 && !imgs);
  assert(!tem(usb, "wa/123456") && !tem(usb, "wa/9-1.part"));
  assert(tem(usb, "wa/777") && tem(usb, "wa/foto.jpg") && tem(usb, "nuvio-timeshift/ts-1.ts") && tem(usb, "Nuvio/Gravacoes/jogo.ts") && tem(usb, "Fotos/ferias.jpg") && tem(tv, "dvr/novela.ts"));
  assert(lugares_limpar(LUGAR_IMAGENS)); espera(o); assert(imgs == 1 && !o[LUGAR_TV].imagens && parou == 1);
  // velocidade: mede e nao deixa rastro
  { int g, l, i; assert(!lugares_velocidade(&g, &l) && lugares_testar());
    for (i = 0; i < 2000 && lugares_velocidade(&g, &l) == 1; i++) SDL_Delay(10);
    assert(lugares_velocidade(&g, &l) == 2 && g > 0 && l > 0 && !tem(usb, ".nuvio-teste.tmp")); }
  // copia: uma por semana, as quatro mais novas; arquivo de outro nome fica
  { char d[16], *t;
    cria(usb, "Nuvio/Copias", "ajustes-2026-01-01.txt", 1); cria(usb, "Nuvio/Copias", "ajustes-2026-01-08.txt", 1); cria(usb, "Nuvio/Copias", "ajustes-2026-01-15.txt", 1);
    cria(usb, "Nuvio/Copias", "ajustes-2026-01-22.txt", 1); cria(usb, "Nuvio/Copias", "minhas-notas.txt", 1);
    assert(!lugares_copia_data(d, sizeof d));
    lugares_copiar("ola\n", 0); espera(o);
    t = lugares_copia_ler(d, sizeof d); assert(t && !strcmp(t, "ola\n") && strcmp(d, "2026-01-22") > 0); free(t);
    assert(lugares_copia_data(d, sizeof d) && !tem(usb, "Nuvio/Copias/ajustes-2026-01-01.txt") && tem(usb, "Nuvio/Copias/ajustes-2026-01-08.txt") && tem(usb, "Nuvio/Copias/minhas-notas.txt"));
    lugares_copiar("de novo\n", 0); espera(o); t = lugares_copia_ler(d, sizeof d); assert(!strcmp(t, "ola\n")); free(t);   // ainda nao fez uma semana
    lugares_copiar("ja\n", 1); espera(o); t = lugares_copia_ler(d, sizeof d); assert(!strcmp(t, "ja\n")); free(t); }
  temUsb = 0; lugares_medir(1); espera(o); assert(!o[LUGAR_USB].existe && !o[LUGAR_USB].filmes);   // tirou o pendrive
  snprintf(c, sizeof c, "rm -rf '%s'", base); assert(!system(c));
  puts("lugares: PASS");
  return 0;
}
