// Gravacao copiada por WebDAV, contra um servidor de verdade (dvr_dav.py): pede senha, cria a
// pasta, recebe, devolve e apaga. Uso: dvr_dav <pasta> <porta>
#include "dvr.h"
#include "dados.h"
#include <SDL2/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../src/dvr.c"
const char *i18n(const char *s) { return s; }
int ajustes_dvr_smb_ativo(void) { return 0; }
int ajustes_livetv_resolucao(void) { return 0; }
int ajustes_timeshift_local(void) { return 1; }
int main(int c, char **v) {
  char host[80], loc[600], out[600] = "", err[160] = "", msg[160] = "", dav[700];
  DvrSmbCfg g;
  FILE *f;
  (void)c;
  assert(getenv("NUVIO_DADOS")); dados_iniciar(getenv("NUVIO_DADOS"));   // nunca na pasta de quem roda o teste
  snprintf(host, sizeof host, "http://127.0.0.1:%s/", v[2]);
  assert(dvr_smb_configurar(host, "Meu NAS/Gravações", "marina", "certa"));
  DVR_TRAVA(); g = smbCfg; DVR_DESTRAVA();
  davUrl(&g, "a b.ts", out, sizeof out);
  assert(strstr(out, "/Meu%20NAS/Grava%C3%A7%C3%B5es/a%20b.ts") && !strstr(out, "//Meu"));
  assert(dvr_smb_testar(msg, sizeof msg)); puts(msg);
  snprintf(loc, sizeof loc, "%s/jogo 1.ts", v[1]); f = fopen(loc, "wb"); for (int i = 0; i < 3 << 20; i++) fputc(i * 7, f); fclose(f);
  assert(smbEnviarArquivo(&g, NULL, 0, loc, out, sizeof out, err, sizeof err) && strstr(out, "jogo%201.ts"));
  snprintf(dav, sizeof dav, "cmp '%s' '%s/dav/Meu NAS/Gravações/jogo 1.ts'", loc, v[1]); assert(!system(dav));
  assert(smbApagarArquivo(&g, NULL, 0, loc, loc, err, sizeof err));
  snprintf(dav, sizeof dav, "%s/dav/Meu NAS/Gravações/jogo 1.ts", v[1]); assert(access(dav, F_OK));
  snprintf(g.pass, sizeof g.pass, "errada"); assert(!smbEnviarArquivo(&g, NULL, 0, loc, out, sizeof out, err, sizeof err) && err[0]); puts(err);
  snprintf(g.host, sizeof g.host, "http://127.0.0.1:1"); err[0] = 0; assert(!smbEnviarArquivo(&g, NULL, 0, loc, out, sizeof out, err, sizeof err) && err[0]); puts(err);
  { DvrPasta p[8]; int n = dvr_rede_pastas(p, 8, err, sizeof err), tem = 0;   // so pastas, e sem as do proprio NAS
    for (int i = 0; i < n; i++) { puts(p[i].nome); tem += !strcmp(p[i].nome, "Meu NAS") || !strcmp(p[i].nome, "Filmes & Séries"); assert(p[i].nome[0] != '#' && strcmp(p[i].nome, "solto.txt")); }
    assert(n == 2 && tem == 2); }
  assert(davLocal("https://192.168.0.2:5006") && davLocal("http://nas/") && davLocal("https://100.101.2.3") && davLocal("https://nas.local:1"));
  assert(!davLocal("https://nas.exemplo.com") && !davLocal("https://8.8.8.8") && !davLocal("https://192.168.0.2.exemplo.com"));
  puts("dvr_dav: PASS");
  return 0;
}
