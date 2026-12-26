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
  assert(!strcmp(CHAVE[AJ_ARMAZENAMENTO], "-armazenamento") && AJ_ARMAZENAMENTO == AJ_CEL_CONECTAR + 1 && AJ_COPIA_TRAZER == AJ_ARMAZENAMENTO + 4 && psItemDe(AJ_ARMAZENAMENTO) >= 0);
  assert(!strcmp(TELA[triDono(psItemDe(AJ_P2P_DESTINO))].peca, "armusos"));   // mudaram de casa com a mesma chave
  valor[AJ_IDIOMA] = 0;
  LK.modo = 0; lgLer(); p = lgLiberar();                       // ainda medindo: nada para apagar
  assert(!LG.viu && !strcmp(lgResumo(), i18n("Medindo…")) && !strcmp(p->it[item(p, LG_FILMES)].b, "Medindo…"));
  psLink = LG_FILMES; assert(lgEvento(SDLK_RETURN) && lgEvento(SDLK_RETURN) && !LK.apagou);
  LK.modo = -1; lgLer(); p = lgLiberar();
  assert(LG.viu && item(lgLugares(), AJ_ARMAZENAMENTO) >= 0 && item(lgLugares(), LG_USB) >= 0);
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
  // Gravacoes: cancelar e apagar so no segundo OK, e so do mesmo item.
  setenv("NUVIO_LUG_GRAV", "1", 1); SDL_Delay(1050); p = lgGravacoes();
  assert(lgAgN == 2 && lgGrN == 3 && !strcmp(lgGr[0].titulo, "Severance") && item(p, LG_AGENDA) >= 0 && item(p, LG_SALVA - 2) >= 0);
  psLink = LG_AGENDA; lgEvento(SDLK_RETURN); assert(LG.armado == LG_AGENDA && !lgCancelou);
  snprintf(lgAg[0].canalId, sizeof lgAg[0].canalId, "outro"); lgEvento(SDLK_RETURN); assert(!lgCancelou);   // a lista andou: pergunta de novo
  lgEvento(SDLK_RETURN); assert(lgCancelou == 1);
  psLink = LG_SALVA; lgEvento(SDLK_RETURN); assert(!lgEvento(SDLK_DOWN) && !lgApagou); lgEvento(SDLK_RETURN); lgEvento(SDLK_RETURN); assert(lgApagou == 1);
  // A copia: ida e volta, sem senha nem chave, e lixo nao muda nada.
  { char *t = lgCopiaTexto();
    int op = AJ_QUALIDADE, v = valor[op];
    assert(t && ajustePortavel(op) && strstr(t, CHAVE[op]) && !strstr(t, "debrid") && !strstr(t, "Cred") && !strstr(t, "token"));
    valor[op] = !v; assert(lgCopiaAplicar(t) == 1 && valor[op] == v); free(t); }
  { char x[] = "outra coisa\n"; assert(lgCopiaAplicar(x) == -1); }
  { char x[200]; int v = valor[AJ_QUALIDADE]; snprintf(x, sizeof x, "NUVIO-AJUSTES 1\n%s 9999\nnaoExiste 1\nlinha torta\n", CHAVE[AJ_QUALIDADE]); assert(!lgCopiaAplicar(x) && valor[AJ_QUALIDADE] == v); }
  puts("ajustes_lugares: PASS");
  return 0;
}
