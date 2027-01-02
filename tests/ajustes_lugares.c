// Armazenamento: o que a pagina mostra, e nada sai no primeiro OK.
#define NV_TESTE_TECLADOCEL 1
#include "../src/ajustes.c"
#include <assert.h>
#include <unistd.h>
#include <sys/stat.h>
#include "../src/perfilinfantil.h"
static int item(const PsPagina *p, int op) { for (int i = 0; i < 20 && p->it[i].t; i++) if (p->it[i].op == op) return i; return -1; }
// O30: a lista de videos do pendrive no cartao do lado.
static void aguardarVideos(void) {
  int e = usbvideos_estado();
  for (int i = 0; i < 2000 && e == USBV_LENDO; i++) { SDL_Delay(5); e = usbvideos_estado(); }
  assert(e != USBV_LENDO);
}
static void criar(const char *dir, const char *rel) {
  char p[700];
  snprintf(p, sizeof p, "%s/%s", dir, rel);
  FILE *f = fopen(p, "w"); assert(f); fputs("x", f); fclose(f);
}
static void abrirLista(void) {
  assert(psLink == LG_USB && psEvento(SDLK_RETURN) && lgUsb.aberta && !lgUsb.dentro);
  aguardarVideos();
  lgAtualizar(0.016f, 1);
}

static void testarVideos(void) {
  char resumo[120], p[700], id[24], tit[200], cam[1100];
  char usb[] = "/tmp/nuvio-aj-usb.XXXXXX", outro[] = "/tmp/nuvio-aj-usb2.XXXXXX";
  unsetenv("NUVIO_USB_MEDIA");
  assert(setenv("NUVIO_USB_BASES", "/nao/existe/nuvio-usb-bases", 1) == 0);
  triIniciar();
  psLink = 0;
  focarOpcao(AJ_ARMAZENAMENTO);
  assert(psQuer() && psEvento(SDLK_DOWN) && psLink == LG_USB);
  abrirLista();                                             // sem pendrive
  assert(usbvideos_estado() == USBV_SEM_PENDRIVE && !lgUsb.dentro);
  assert(!lgVideosResumo(resumo, sizeof resumo) && !strcmp(resumo, i18n("Nenhum pendrive encontrado")));
  assert(psEvento(SDLK_ESCAPE) && !lgUsb.aberta);
  unsetenv("NUVIO_USB_BASES");
  assert(mkdtemp(usb));
  assert(setenv("NUVIO_USB_MEDIA", usb, 1) == 0);
  abrirLista();                                             // 0 videos: o foco fica na linha
  assert(usbvideos_n() == 0 && !lgUsb.dentro);
  assert(!lgVideosResumo(resumo, sizeof resumo) && !strcmp(resumo, i18n("Nenhum resultado")));
  // 1 video; as pastas do app e o link simbolico nao entram
  criar(usb, "Cidade.de.Deus.2002.mkv");
  { static const char *const NOSSAS[] = { "p2p", "wa", "Nuvio", "nuvio-timeshift", ".nuvio" };
    for (int i = 0; i < 5; i++) {
      snprintf(p, sizeof p, "%s/%s", usb, NOSSAS[i]); assert(!mkdir(p, 0700));
      snprintf(p, sizeof p, "%s/%s/Nosso.Filme.2020.mkv", usb, NOSSAS[i]);
      FILE *f = fopen(p, "w"); assert(f); fclose(f);
    } }
  snprintf(p, sizeof p, "%s/Cidade.de.Deus.2002.mkv", usb);
  { char l[700]; snprintf(l, sizeof l, "%s/Atalho.Filme.2019.mkv", usb); assert(!symlink(p, l)); }
  abrirLista();
  assert(usbvideos_n() == 1 && lgUsb.dentro && lgUsb.foco == 0);
  assert(!strcmp(usbvideos_item(0)->titulo, "Cidade de Deus") && usbvideos_item(0)->ano == 2002);
  assert(lgVideosResumo(resumo, sizeof resumo) == 1 && strstr(resumo, "1"));
  assert(psEvento(SDLK_DOWN) && lgUsb.foco == 0 && psEvento(SDLK_UP) && lgUsb.foco == 0);
  assert(psEvento(SDLK_LEFT) && !lgUsb.dentro && psLink == LG_USB);            // esquerda volta a linha
  abrirLista();
  assert(psEvento(SDLK_ESCAPE) && !lgUsb.dentro && psLink == LG_USB);          // Voltar tambem
  // 40 videos: sem o limite de 6, o foco anda e a lista rola
  for (int i = 1; i <= 39; i++) { snprintf(p, sizeof p, "Serie.S01E%02d.mkv", i); criar(usb, p); }
  abrirLista();
  assert(usbvideos_n() == 40 && lgUsb.dentro);
  assert(lgVideosResumo(resumo, sizeof resumo) == 40 && strstr(resumo, "40") && !strstr(resumo, i18n("Parcial")));
  assert(usbvideos_item(1)->temporada == 1 && usbvideos_item(1)->episodio == 1);
  for (int i = 0; i < 45; i++) assert(psEvento(SDLK_DOWN));
  assert(lgUsb.foco == 39);
  { GfxRect c = { 1228, 278, 604, 682 };
    lgVideosDes(c, c.y + 130.0f);
    assert(lgUsb.primeiro == 35);                          // cinco linhas a vista
    lgAtualizar(0.016f, 1);
    assert(lgUsb.rol == 35 * LG_USB_PASSO);
    for (int i = 0; i < 45; i++) assert(psEvento(SDLK_UP));
    lgVideosDes(c, c.y + 130.0f);
    assert(lgUsb.foco == 0 && lgUsb.primeiro == 0); }
  // OK toca: o pedido leva id, titulo e caminho
  assert(psEvento(SDLK_DOWN) && psEvento(SDLK_RETURN));
  assert(usbvideos_pediu(id, sizeof id, tit, sizeof tit, cam, sizeof cam));
  assert(usbvideos_e_id(id) && !strcmp(tit, "Serie \xc2\xb7 S01E01") && strstr(cam, "Serie.S01E01.mkv"));
  assert(!usbvideos_pediu(id, sizeof id, tit, sizeof tit, cam, sizeof cam));
  // mesmo arquivo noutro volume herda; de mesmo nome e outro tamanho, nao
  { UsbVideo a = { "/mnt/a/Filme.2020.mkv", "Filme", 2020, 0, 0, 10, 100 }, b = a, c = a;
    char ia[24], ib[24], ic[24];
    b.caminho = "/mnt/b/Filme.2020.mkv"; c = b; c.bytes = 11;
    usbvideos_id(&a, "/mnt/a", ia, sizeof ia); usbvideos_id(&b, "/mnt/b", ib, sizeof ib); usbvideos_id(&c, "/mnt/b", ic, sizeof ic);
    assert(!strcmp(ia, ib) && strcmp(ia, ic)); }
  // o endereco: caminho puro, ou file:// codificado
  usbvideos_url("/mnt/a/O Auto #1?.mkv", 0, p, sizeof p); assert(!strcmp(p, "/mnt/a/O Auto #1?.mkv"));
  usbvideos_url("/mnt/a/O Auto #1?.mkv", 1, p, sizeof p); assert(!strcmp(p, "file:///mnt/a/O%20Auto%20%231%3F.mkv"));
  // retirado com a lista aberta
  snprintf(p, sizeof p, "rm -rf '%s'", usb); assert(!system(p));
  for (int i = 0; i < 400 && lgUsb.aberta; i++) { SDL_Delay(10); lgAtualizar(0.016f, 1); }
  assert(!lgUsb.aberta && !lgUsb.dentro && psLink == LG_USB && usbvideos_estado() == USBV_FECHADA);
  { char b[120]; assert(!strcmp(lgPendrive(b, sizeof b), "Nenhum pendrive encontrado")); }
  // perfil infantil continua sem acesso
  assert(mkdtemp(outro)); criar(outro, "Filme.2020.mkv");
  assert(setenv("NUVIO_USB_MEDIA", outro, 1) == 0);
  assert(perfil_infantil_definir(perfis_ativo(), 1));
  assert(psEvento(SDLK_RETURN) && !lgUsb.aberta && usbvideos_estado() == USBV_FECHADA);
  assert(perfil_infantil_definir(perfis_ativo(), 0));
  // sair da linha solta a lista
  abrirLista(); assert(lgUsb.dentro);
  psLink = 0;
  lgAtualizar(0, 1);
  assert(!lgUsb.aberta);
  snprintf(p, sizeof p, "rm -rf '%s'", outro); assert(!system(p));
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
  testarVideos();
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
