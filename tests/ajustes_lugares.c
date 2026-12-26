// Armazenamento: o que a pagina mostra, e nada sai no primeiro OK.
#define NV_TESTE_TECLADOCEL 1
#include "../src/ajustes.c"
#include <assert.h>
#include <unistd.h>
static int item(const PsPagina *p, int op) { for (int i = 0; i < 20 && p->it[i].t; i++) if (p->it[i].op == op) return i; return -1; }
int main(void) {
  const PsPagina *p;
  char b[80];
  char dir[] = "/tmp/nuvio-aj-lug.XXXXXX";
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0); unsetenv("NUVIO_LUG");
  dados_iniciar(dir); player_dir(dir); ajustes_dir(dir); layout_modo_definir(0); ajustes_iniciar(); montarTela();
  assert(!strcmp(CHAVE[AJ_ARMAZENAMENTO], "-armazenamento") && AJ_ARMAZENAMENTO == AJ_CEL_CONECTAR + 1 && psItemDe(AJ_ARMAZENAMENTO) >= 0);
  assert(!strcmp(TELA[triDono(psItemDe(AJ_P2P_DESTINO))].peca, "armazenamento"));   // mudaram de casa com a mesma chave
  valor[AJ_IDIOMA] = 0;
  LK.modo = 0; p = lgPagina();                       // ainda medindo: nada para apagar
  assert(!LG.viu && !strcmp(lgResumo(), i18n("Medindo…")) && !strcmp(p->it[item(p, LG_FILMES)].b, "Medindo…"));
  psLink = LG_FILMES; assert(lgEvento(SDLK_RETURN) && lgEvento(SDLK_RETURN) && !LK.apagou);
  LK.modo = -1; p = lgPagina();
  assert(LG.viu && item(p, AJ_ARMAZENAMENTO) >= 0 && item(p, LG_USB) >= 0);
  assert(!strcmp(lgTam(8ull << 30, b, sizeof b), "8 GB") && strstr(lgTam((1ull << 30) + (103ull << 20), b, sizeof b), "1") && !strcmp(lgTam(620ull << 20, b, sizeof b), "620 MB"));
  assert(!strcmp(lgTam((10ull << 30) - 1, b, sizeof b), "10 GB") && !strcmp(lgTam(2ull << 40, b, sizeof b), "2 TB"));
  psLink = LG_FILMES; assert(lgLugar() == LUGAR_USB);                    // la esta o cache
  LK.tocando = 1; lgEvento(SDLK_RETURN); lgEvento(SDLK_RETURN); assert(!LG.armado && !LK.apagou);   // com video, nao
  LK.tocando = 0; assert(lgEvento(SDLK_RETURN) && LG.armado == LG_FILMES && !LK.apagou);
  assert(!lgEvento(SDLK_DOWN) && !LG.armado);                            // seta cancela e anda
  lgEvento(SDLK_RETURN); assert(lgEvento(SDLK_ESCAPE) && !LG.armado);    // Voltar cancela e fica
  assert(!lgEvento(SDLK_ESCAPE));
  lgEvento(SDLK_RETURN); psLink = LG_IMAGENS; lgEvento(SDLK_RETURN);     // armar um nao confirma o outro
  assert(!LK.apagou && LG.armado == LG_IMAGENS);
  lgEvento(SDLK_RETURN); assert(LK.apagou == LUGAR_IMAGENS); lgLer(); assert(!LG.l[LUGAR_TV].imagens && lgFilmes());
  psLink = LG_FILMES; lgEvento(SDLK_RETURN); lgEvento(SDLK_RETURN); lgLer();
  assert(LK.apagou == (LUGAR_FILMES | LUGAR_IMAGENS) && !lgFilmes());
  assert(LG.l[LUGAR_USB].gravacoes && LG.l[LUGAR_USB].pausa);
  lgEvento(SDLK_RETURN); assert(!LG.armado);                             // vazio: nada a confirmar
  psLink = 0; focoOp = AJ_ARMAZENAMENTO; assert(!lgEvento(SDLK_RETURN) && lgLugar() == LUGAR_TV);
  { uint64_t s = 0; for (int i = 0; i < 4; i++) s += lgParte(&LG.l[LUGAR_USB], i); assert(s == LG.l[LUGAR_USB].total - LG.l[LUGAR_USB].livre); }
  puts("ajustes_lugares: PASS");
  return 0;
}
