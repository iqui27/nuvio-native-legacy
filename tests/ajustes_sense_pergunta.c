// Pergunte ao Sense nos Ajustes: frases de verdade, o que cada uma muda, o que nunca muda
// sozinha, Desfazer, e a pagina inteira pelo controle. Sem janela, sem rede.
#include "../src/ajustes.c"
#include <assert.h>
#include <unistd.h>
static int ruins;
static void key(SDL_Keycode k) { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; ajustes_evento(&e); }
static void anda(float s) { for (int i = 0; i < (int)(s * 60); i++) tourAtualizar(1.0f / 60.0f); }
static const char *tipo(int t) { static const char *const n[] = { "nada", "ajuste", "lista", "tv" }; return n[t]; }
static void diz(const char *f) {
  printf("FALHA \"%s\": %s op=%s feito=%d %d->%d cap=%d receita=%d n=%d", f, tipo(seR.tipo), seR.op >= 0 ? rotuloOpcao(seR.op) : "-", seR.feito, seR.antes, seR.depois, seR.cap, seR.receita, seR.n);
  for (int i = 0; i < seR.n; i++) printf(" [%s]", rotuloOpcao(seR.ops[i]));
  puts(""); ruins++;
}
static void ajuste(const char *f, int op, int antes, int depois) {   // antes -1 = nao muda nada
  if (!seNoIdioma(op)) return;   // nao existe nesta plataforma
  if (antes >= 0) valor[op] = antes;
  seEntender(f);
  if (seR.tipo != SE_AJUSTE || seR.op != op || (antes >= 0 ? seR.feito != 1 || uxValorAtual(op) != depois : seR.feito == 1)) { diz(f); return; }
  if (antes >= 0) { assert(ajSensePediu[op] == depois + 1 && !ajSenseMarcaValor(op)); assert(seDesfazer() && uxValorAtual(op) == antes && !ajSensePediu[op]); }
}
static void receita(const char *f, int k) { int v[AJ_N]; memcpy(v, valor, sizeof v); seEntender(f); if (seR.tipo != SE_LISTA || seR.receita != k + 1 || !seR.n || memcmp(v, valor, sizeof v)) diz(f); }
static void tv(const char *f, int cap) { seEntender(f); if (seR.tipo != SE_TV || seR.cap != cap) diz(f); }
static void nada(const char *f) { int v[AJ_N]; memcpy(v, valor, sizeof v); seEntender(f); if (seR.tipo != SE_NADA || memcmp(v, valor, sizeof v)) diz(f); }
// A trava do perfil: a pagina do Sense nao aparece nem obedece, venha de onde vier.
static void travar(int sim) { assert(perfil_infantil_definir(perfis_ativo(), sim) && perfil_ajustes_travar(perfis_ativo(), sim)); }
static void abreResposta(void) {   // deixa "Desfazer" em foco: um OK mudaria o ajuste
  travar(0); ajustes_iniciar(); tourAbrir(); tourVis = 1; valor[AJ_MODO_NOITE] = 0;
  sePerguntar("liga o modo noite"); anda(1);
  assert(tourAberto && seOn && seFT == SI_DESFAZER && valor[AJ_MODO_NOITE] == 1);
}
static void fechada(void) {
  assert(!tourAberto && !tourPend && tourVis == 0 && !seOn && !seDigita && !seFrase[0] && !seR.feito);
  assert(pfTela == PF_BLOQUEIO && valor[AJ_MODO_NOITE] == 1);
}
static void trava(void) {
  abreResposta(); travar(1); key(SDLK_RETURN); fechada();                             // a tecla antes do quadro
  abreResposta(); travar(1); ajustes_atualizar(1.0f / 60.0f, 0); fechada();           // a pagina ja aberta
  abreResposta(); ajustes_encerrar(); travar(1); ajustes_iniciar(); fechada();        // outra visita, outro perfil
  abreResposta(); travar(1); ajustes_abrir_no_gosto(); ajustes_iniciar(); fechada();  // um atalho por cima da pagina
  abreResposta(); travar(1); pfDesbloq = perfis_ativo(); assert(!pfBloqueado());      // aberto com o PIN, o PIN acaba na ida ao titulo
  ajustes_suspender(); ajustes_retomar(); key(SDLK_RETURN); fechada();
  abreResposta(); seDigitar(); assert(teclado_aberto()); travar(1); ajustes_atualizar(1.0f / 60.0f, 0); assert(!teclado_aberto()); fechada();
  abreResposta(); travar(1);                                                          // os controles, sem passar pela tecla
  seMexer(AJ_MODO_NOITE, 0); assert(!seDesfazer() && valor[AJ_MODO_NOITE] == 1);
  tourLigar(0); assert(!tourPend);
  pfVigiar(); pfDesbloq = perfis_ativo(); pfVigiar(); assert(!pfTela);                 // com o PIN volta a valer
  tourAbrir(); memset(&seR, 0, sizeof seR); seR.op = AJ_MODO_NOITE; seMexer(AJ_MODO_NOITE, 0); assert(valor[AJ_MODO_NOITE] == 0);
  travar(0); ajustes_iniciar(); tourAberto = 0; tourVis = 0; seReset(0);
}
// O Sense completo, aberto daqui, manda para os Ajustes: a pagina sai da frente do destino.
static void reabre(void) {
  abreResposta(); ajustes_iniciar();
  assert(!tourAberto && tourVis == 0 && !seOn && !seR.feito && !pfTela);
  abreResposta(); ajustes_abrir_no_gosto(); ajustes_iniciar();
  assert(!tourAberto && tourVis == 0 && focoOp == AJ_FAROL_RECOMENDAR && !pfTela);
  abreResposta(); seDigitar(); ajustes_iniciar(); assert(!seDigita && !teclado_aberto());   // o proximo texto (um PIN) nao e uma pergunta
  tourAbrir(); seR.tipo = SE_AJUSTE; seR.op = AJ_MODO_NOITE; seOn = 1; seIr(AJ_MODO_NOITE); assert(uxBuscaLocal == 4);
  ajustes_iniciar(); assert(!uxVeioBusca && !uxBuscaLocal);
}
int main(void) {
  char dir[] = "/tmp/nuvio-sense-aj.XXXXXX";
  int v[AJ_N];
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir); player_dir(dir); ajustes_dir(dir); ajustes_iniciar(); montarTela();
  for (int av = 0; av < 2; av++) {   // com e sem as opcoes avancadas a mostra
  valor[AJ_AVANCADAS] = !av; montarTela();
  // Ligar, desligar e valores.
  ajuste("liga o modo noite", AJ_MODO_NOITE, 0, 1);
  ajuste("Ativar modo noturno à noite", AJ_MODO_NOITE, 0, 1);
  ajuste("desliga o modo noite por favor", AJ_MODO_NOITE, 1, 0);
  ajuste("turn on night mode", AJ_MODO_NOITE, 0, 1);
  ajuste("activa el modo noche", AJ_MODO_NOITE, 0, 1);
  ajuste("qualidade 1080p", AJ_QUALIDADE, 1, 2);
  ajuste("maximum quality 1080p", AJ_QUALIDADE, 1, 2);
  ajuste("muda a qualidade máxima para 4K", AJ_QUALIDADE, 2, 1);
  { int a = uxValorAtual(AJ_LEG1_TAMANHO); seEntender("deixa a legenda maior"); assert(seR.op == AJ_LEG1_TAMANHO && seR.feito == 1 && uxValorAtual(AJ_LEG1_TAMANHO) > a && seDesfazer() && uxValorAtual(AJ_LEG1_TAMANHO) == a); }
  ajuste("tela de descanso em 10 min", AJ_ESMAECER, 0, 5);
  ajuste("desativa a tela de descanso", AJ_ESMAECER, 3, 0);
  ajuste("desliga as animações", AJ_ANIM, 0, 1);
  ajuste("quero o foco discreto", AJ_FOCO_ESTILO, 0, 1);
  ajuste("liga o fundo na cor de destaque", AJ_FUNDO_ACENTO, 1, 0);
  ajuste("relógio 12 horas", AJ_RELOGIO_12H, 0, 1);
  ajuste("desliga o próximo episódio automático", AJ_PROXIMO_AUTO, 0, 1);
  ajuste("ativa o próximo episódio automático", AJ_PROXIMO_AUTO, 1, 0);
  }
  // Perguntar nao muda.
  ajuste("o que é a tela de descanso?", AJ_ESMAECER, -1, 0);
  ajuste("onde fica o modo noite", AJ_MODO_NOITE, -1, 0);
  ajuste("como funciona o material da interface", AJ_VIDRO, -1, 0);
  // Problemas.
  receita("o vídeo está travando muito", 0); receita("fica engasgando", 0); receita("the video keeps buffering", 0);
  receita("não consigo ouvir as vozes", 1); receita("os diálogos estão muito baixos", 1);
  receita("a legenda está atrasada", 2); receita("legenda fora de sincronia", 2); receita("subtitles out of sync", 2);
  receita("a legenda está muito pequena", 3); receita("não enxergo a legenda", 3);
  receita("quero economizar dados", 5); receita("o aplicativo da tv está lento", 6); receita("não sai som", 7); receita("estou sem som", 7);
  // A TV.
  tv("minha tv toca dolby vision?", SC_DV); tv("essa tv suporta HDR", SC_HDR); tv("does my tv support av1?", SC_AV1); tv("aguenta 4k?", SC_4K);
  tv("a tv aceita dts-hd?", SC_DTSHD); tv("tem dolby atmos?", SC_TRUEHD); tv("quais as capacidades da minha tv", SC_TODAS); tv("quanto de memória tem", SC_TODAS);
  // Nao e ajuste.
  nada("quem dirigiu duna"); nada("me recomenda um filme de terror coreano"); nada("qual a capital da frança"); nada("asdf qwer"); nada("");
  // Privacidade, conta e perfis nunca mudam por frase.
  memcpy(v, valor, sizeof v);
  { static const char *const f[] = { "liga o perfil infantil", "desliga o perfil infantil", "torna meu perfil público", "liga o p2p", "desliga a sincronização", "troca o idioma do app para inglês", "ativa o envio automático de registros" };
    for (int i = 0; i < (int)(sizeof f / sizeof *f); i++) { seEntender(f[i]); if (seR.feito == 1 || memcmp(v, valor, sizeof v)) diz(f[i]); } }
  { static const char *const f[] = { "liga a personalização igual ao perfil principal", "desliga a personalização igual ao perfil principal", "liga os add-ons do perfil principal", "desliga os add-ons do perfil principal",
      "liga lembrar último perfil", "desliga lembrar último perfil" };
    for (int i = 0; i < (int)(sizeof f / sizeof *f); i++) { seEntender(f[i]); if (seR.feito == 1 || memcmp(v, valor, sizeof v)) diz(f[i]); } }
  // Cada opcao protegida, nos dois sentidos, sem depender do casamento da frase nem de estar ativa agora.
  { static const int ops[] = { AJ_REMEMBER_PROFILE, AJ_AJUSTES_DO_PRINCIPAL, AJ_ADDONS_PRINCIPAL, AJ_VAITOCAR, AJ_ENVIO_AUTO, AJ_CASA_USAR, AJ_CASA_AJUDAR, AJ_P2P_LIGADO, AJ_P2P_LIMITE, AJ_P2P_DESTINO, AJ_P2P_PRAZO_META, AJ_PERFIL_INFANTIL, AJ_PERFIL_PESQ, AJ_SYNC, AJ_IDIOMA, AJ_RESOLUCAO };
    for (int i = 0; i < (int)(sizeof ops / sizeof *ops); i++) for (int k = 0; k < 2; k++) {
      memset(&seR, 0, sizeof seR); seR.tipo = SE_AJUSTE; seR.op = ops[i]; seAgir(ops[i], uxValorAtual(ops[i]) + (k ? 1 : -1));
      if (seR.feito != 3 || memcmp(v, valor, sizeof v)) diz(rotuloOpcao(ops[i])); } }
  // Perfil travado: responde, nao muda.
  edPerfil = 1; valor[AJ_MODO_NOITE] = 0; seEntender("liga o modo noite"); assert(seR.op == AJ_MODO_NOITE && seR.feito == 3 && valor[AJ_MODO_NOITE] == 0); edPerfil = 0;
  if (ruins) { printf("%d frases erradas\n", ruins); return 1; }
  // A pagina: do botao a resposta, Desfazer, os valores, ir ao ajuste e voltar para ca.
  triIniciar(); triIlha = TRI_CHIPS; triChip = TRI_C_TOUR; key(SDLK_RETURN);
  assert(tourAberto && tourPerg && !seOn); anda(0.5f);
  key(SDLK_DOWN); assert(!tourPerg && tourFoco == 0); key(SDLK_UP); assert(tourPerg);
  key(SDLK_RETURN); assert(teclado_aberto() && seDigita && strchr(AF_ALFA_FRASE, ' '));
  // A frase vem do celular, com espacos e acentos, e vira resposta.
  valor[AJ_MODO_NOITE] = 0; assert(teclado_campo_receber(teclado_campo_id(), "liga o modo noturno à noite", 1));
  assert(!teclado_aberto() && afBuscaTeclado(teclado_resultado()) && seOn && !strcmp(seFrase, "liga o modo noturno à noite") && valor[AJ_MODO_NOITE] == 1);
  anda(1); key(SDLK_ESCAPE); assert(!seOn && tourPerg);
  valor[AJ_MODO_NOITE] = 0; sePerguntar("liga o modo noite"); anda(1);
  assert(seOn && valor[AJ_MODO_NOITE] == 1 && seN > 3 && seFT == SI_DESFAZER);
  for (int i = 0; i < seN; i++) {   // nada fora da pagina, nada em cima de nada
    GfxRect a = seIt[i].r;
    assert(a.x >= 0 && a.x + a.w <= SE_W + 2 * SE_FOLGA && a.y >= 0 && a.y + a.h <= SE_H);
    for (int j = 0; j < i; j++) { GfxRect b = seIt[j].r; assert(a.x + a.w <= b.x + 0.5f || b.x + b.w <= a.x + 0.5f || a.y + a.h <= b.y + 0.5f || b.y + b.h <= a.y + 0.5f); }
  }
  key(SDLK_RETURN); anda(0.2f); assert(valor[AJ_MODO_NOITE] == 0 && !seR.feito && seFT == SI_VALOR);
  key(SDLK_RIGHT); anda(0.1f); assert(seFT == SI_VALOR && seFP == 1 && valor[AJ_MODO_NOITE] == 0);   // mover so mostra
  key(SDLK_RETURN); anda(0.1f); assert(valor[AJ_MODO_NOITE] == 1);
  for (int i = 0; i < 12; i++) { key(SDLK_DOWN); anda(0.05f); } assert(seFT == SI_SUG);
  for (int i = 0; i < 12; i++) { key(SDLK_UP); anda(0.05f); } assert(tourPerg && seOn);
  // Todas as receitas e capacidades cabem na pagina.
  for (int i = 0; i < SE_NREC; i++) { seReceita(i); seMostrar(); anda(1); assert(seN && seIt[seN - 1].r.y + seIt[seN - 1].r.h <= SE_H); for (int j = 0; j < seN; j++) if (seIt[j].t == SI_LINHA) assert(seIt[j].r.y + seIt[j].r.h <= 752); }
  for (int i = 0; i <= SC_N; i++) { seTv(i); seMostrar(); anda(1); assert(seN); }
  // Todo ajuste cabe, com a escolha inteira.
  for (int op = 0; op < AJ_N; op++) if (seNoIdioma(op)) { memset(&seR, 0, sizeof seR); seR.tipo = SE_AJUSTE; seR.op = op; seR.feito = 1; seFrase[0] = 'x'; seMostrar(); anda(0.6f);
    for (int j = 0; j < seN; j++) if (seIt[j].t != SI_SUG && seIt[j].r.y + seIt[j].r.h > 756) { printf("nao cabe: %s (%.0f)\n", rotuloOpcao(op), seIt[j].r.y + seIt[j].r.h); ruins++; break; } }
  assert(!ruins);
  sePerguntar("onde fica o modo noite"); anda(1);
  for (int i = 0; i < seN; i++) if (seIt[i].t == SI_IR) { seFoco = i; seFT = SI_IR; seFP = 0; }
  valor[AJ_AVANCADAS] = 0;   // com as avancadas a mostra, cai na propria linha
  key(SDLK_RETURN); assert(!tourAberto); for (int i = 0; i < 60; i++) ajustes_atualizar(1.0f / 60.0f, 0);
  assert(focoOp == AJ_MODO_NOITE && uxVeioBusca);
  key(SDLK_ESCAPE); assert(tourAberto && seOn && seR.op == AJ_MODO_NOITE);
  key(SDLK_ESCAPE); assert(tourAberto && !seOn && tourPerg);
  key(SDLK_ESCAPE); assert(!tourAberto && triIlha == TRI_CHIPS && triChip == TRI_C_TOUR);
  { char b[140]; seReset(1); tourAberto = 1; sePerguntar("quem dirigiu duna"); anda(1);
    for (int i = 0; i < seN; i++) if (seIt[i].t == SI_IR) { seFT = SI_IR; seFP = 0; seFoco = i; }
    key(SDLK_RETURN); assert(ajustes_pediu_sense(b, sizeof b) && !strcmp(b, "quem dirigiu duna") && !ajustes_pediu_sense(b, sizeof b)); }
  trava(); reabre();
  puts("ajustes_sense_pergunta: PASS");
  return 0;
}
