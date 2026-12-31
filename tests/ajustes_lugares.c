// Armazenamento: o que a pagina mostra, e nada sai no primeiro OK.
#define NV_TESTE_TECLADOCEL 1
#include "../src/ajustes.c"
#include <assert.h>
#include <unistd.h>
static int item(const PsPagina *p, int op) { for (int i = 0; i < 20 && p->it[i].t; i++) if (p->it[i].op == op) return i; return -1; }
static void aguardarVideos(void) {
  for (int i = 0; i < 400 && atomic_load(&lgVideos.lendo); i++) SDL_Delay(5);
  assert(!atomic_load(&lgVideos.lendo));
}

static void testarVideos(const char *dir) {
  char arq[600], resumo[120];
  char usb[] = "/tmp/nuvio-aj-usb.XXXXXX";
  unsetenv("NUVIO_USB_MEDIA");
  assert(setenv("NUVIO_USB_BASES", "/nao/existe/nuvio-usb-bases", 1) == 0);
  triIniciar();
  psLink = 0;
  focarOpcao(AJ_ARMAZENAMENTO);
  assert(psQuer() && psEvento(SDLK_DOWN) && psLink == LG_USB);
  assert(psEvento(SDLK_RETURN) && !lgVideos.aberta);
  assert(mkdtemp(usb));
  assert(setenv("NUVIO_USB_BASES", usb, 1) == 0);
  assert(psEvento(SDLK_RETURN) && lgVideos.aberta);
  aguardarVideos();
  assert(lgVideos.ok && !strcmp(lgVideos.raiz, usb));
  assert(psEvento(SDLK_ESCAPE) && !lgVideos.aberta);
  unsetenv("NUVIO_USB_BASES");
  assert(setenv("NUVIO_USB_MEDIA", dir, 1) == 0);
  lgLugares();
  assert(!lgVideos.aberta && !atomic_load(&lgVideos.lendo));
  assert(psEvento(SDLK_RETURN) && lgVideos.aberta);
  aguardarVideos();
  assert(lgVideos.ok && !lgVideosResumo(resumo, sizeof resumo));
  for (int i = 0; i <= LG_VIDEOS_MAX; i++) {
    snprintf(arq, sizeof arq, "%s/Serie.S01E%02d.mkv", dir, i + 1);
    FILE *f = fopen(arq, "w");
    assert(f);
    fclose(f);
  }
  assert(psEvento(SDLK_RETURN));
  aguardarVideos();
  assert(lgVideosResumo(resumo, sizeof resumo) == LG_VIDEOS_MAX);
  assert(lgVideos.parcial & USBMEDIA_TRUNC_CAPACIDADE);
  assert(!strcmp(lgVideos.nomes[0].titulo, "Serie") && lgVideos.nomes[0].temporada == 1);
  assert(psEvento(SDLK_ESCAPE) && !lgVideos.aberta);
  assert(setenv("NUVIO_USB_MEDIA", "/nao/existe/nuvio-usb", 1) == 0);
  assert(psEvento(SDLK_RETURN));
  aguardarVideos();
  assert(!lgVideos.ok && !lgVideosResumo(resumo, sizeof resumo));
  psLink = 0;
  lgAtualizar(0, 1);
  assert(!lgVideos.aberta);
  unsetenv("NUVIO_USB_MEDIA");
}

int main(void) {
  const PsPagina *p;
  char b[80];
  char dir[] = "/tmp/nuvio-aj-lug.XXXXXX";
  char ajustes[600];
  FILE *aj;
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0); unsetenv("NUVIO_LUG");
  snprintf(ajustes, sizeof ajustes, "%s/ajustes.txt", dir);
  aj = fopen(ajustes, "w");
  assert(aj);
  fclose(aj);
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
  testarVideos(dir);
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
  psLink = LG_SALVA; lgEvento(SDLK_RETURN); assert(!LG.armado && !lgTocarPediu && !lgApagou);   // OK toca (aqui o arquivo nao existe)
  { FILE *f; char arq[600]; char id[96], tit[160], q[600]; snprintf(arq, sizeof arq, "%s/g.ts", dir); f = fopen(arq, "w"); fclose(f);
    snprintf(lgGr[0].arquivoLocal, sizeof lgGr[0].arquivoLocal, "%s", arq); lgEvento(SDLK_RETURN);
    assert(ajustes_pediu_gravacao(id, sizeof id, tit, sizeof tit, q, sizeof q) && !strcmp(q, arq) && !strcmp(tit, "Severance") && !ajustes_pediu_gravacao(id, sizeof id, tit, sizeof tit, q, sizeof q)); }
  assert(lgEvento(SDLK_RIGHT) && LG.armado == LG_SALVA && lgEvento(SDLK_LEFT) && !LG.armado && !lgApagou);
  lgEvento(SDLK_RIGHT); lgEvento(SDLK_RETURN); assert(lgApagou == 1);
  // NAS: procurar, escolher, listar e usar uma pasta.
  p = lgRede(); assert(item(p, LG_PROC) >= 0 && item(p, LG_NAS) < 0);
  psLink = LG_PROC; lgEvento(SDLK_RETURN); for (int i = 0; i < 200 && !LR.achou; i++) { SDL_Delay(5); lrPasso(); }
  p = lgRede(); assert(LR.n == 2 && item(p, LG_NAS - 1) >= 0);
  psLink = LG_NAS - 1; lgEvento(SDLK_RETURN); assert(psLink == LG_NAS - 1);             // sem WebDAV: nada muda
  psLink = LG_NAS; lgEvento(SDLK_RETURN);
  { char h[160] = ""; ajDvrSmbInfo(h, sizeof h, NULL, 0, NULL, 0, NULL); assert(!strcmp(h, "https://192.168.0.20:5006") && !valor[AJ_DVR_SMB_ATIVO] && focoOp == AJ_DVR_SMB_USER); }
  psLink = LG_PASTAS; lgEvento(SDLK_RETURN); for (int i = 0; i < 200 && !LR.listou; i++) { SDL_Delay(5); lrPasso(); }
  p = lgRede(); assert(LR.np == 2 && item(p, LG_CRIAR) >= 0 && item(p, LG_PASTA - 1) >= 0);
  psLink = LG_PASTA; lgEvento(SDLK_RETURN);
  { char h[160] = "", c[128] = ""; ajDvrSmbInfo(h, sizeof h, c, sizeof c, NULL, 0, NULL); assert(!strcmp(c, "Filmes/Nuvio") && focoOp == AJ_DVR_SMB_TESTAR); }
  { int v = valor[AJ_DVR_SMB_ATIVO]; focarOpcao(AJ_DVR_SMB_HOST); assert(psQuer()); psLink = 1000 + AJ_DVR_SMB_ATIVO; assert(psEvento(SDLK_RETURN) && valor[AJ_DVR_SMB_ATIVO] == !v && psLink == 1000 + AJ_DVR_SMB_ATIVO); lgEvento(SDLK_RETURN); assert(valor[AJ_DVR_SMB_ATIVO] == v); }
  // Fora de casa: OK conecta, cancela enquanto espera e, conectado, so o segundo OK sai.
  setenv("NUVIO_LUG_TN", "0", 1); assert(!ajOpcaoDisponivel(AJ_TAILNET)); setenv("NUVIO_LUG_TN", "1", 1); assert(ajOpcaoDisponivel(AJ_TAILNET));
  psLink = 0; focoOp = AJ_TAILNET; p = tnPagina(); assert(item(p, AJ_TAILNET) >= 0); tnOk(); assert(tnLigou == 1);
  setenv("NUVIO_LUG_TN", "3", 1); p = tnPagina(); assert(!strcmp(p->it[item(p, AJ_TAILNET)].a, "Cancelar")); tnOk(); assert(tnDesistiu == 1 && tnLigou == 1);
  setenv("NUVIO_LUG_TN", "4", 1); p = tnPagina(); assert(item(p, LG_TN_PAR - 2) >= 0);
  tnOk(); assert(!tnSaiu && LG.armado == LG_TN); lgEvento(SDLK_LEFT); assert(!LG.armado);
  tnOk(); tnOk(); assert(tnSaiu == 1); unsetenv("NUVIO_LUG_TN");
  // Acertar: o video parou em 2530 e a cena dele aparece em 2550: 20 s mais cedo. De novo na mesma: nada a mover.
  assert(item(lgAcertar(), LG_FOTO) < 0); setenv("NUVIO_LUG_FOTO", "1", 1); p = lgAcertar(); assert(item(p, LG_FOTO - 6) >= 0);
  psLink = LG_FOTO - 5; lgEvento(SDLK_RETURN); assert(lgMoveu == -20000);
  lgEvento(SDLK_RETURN); assert(lgMoveu == 0); psLink = LG_FOTO; lgEvento(SDLK_RETURN); assert(lgMoveu == 50000);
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
