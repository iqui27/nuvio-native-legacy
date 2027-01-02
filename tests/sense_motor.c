// O Sense completo com o motor de frases dos Ajustes, os dois de verdade. Sem janela, sem rede.
#include "../src/ajustes.c"
#include "senseacao.h"
#include <assert.h>
#include <unistd.h>
static int ruins, ANTES[AJ_N];
static SenseResposta R;
static void falha(const char *f, const char *por) { printf("FALHA \"%s\": %s (intencao=%s, 1o bloco=%d, %s)\n", f, por, R.intencao, R.nBlocos ? (int)R.blocos[0].tipo : -1, R.nBlocos ? R.blocos[0].cabecalho : ""); ruins++; }
static void ler(const char *f) {   // resolver nunca muda nada
  memcpy(ANTES, valor, sizeof valor);
  senseacao_resolver_local(f, &R);
  if (memcmp(ANTES, valor, sizeof valor)) { falha(f, "mudou um ajuste so de ler"); memcpy(valor, ANTES, sizeof valor); }
}
static void espera(const char *f, const char *intencao) { ler(f); if (strcmp(R.intencao, intencao)) falha(f, intencao); }
static void filme(const char *f) {   // nada disto e pedido de ajuste
  ler(f);
  if (!strncmp(R.intencao, "ajustes", 7) || !strcmp(R.intencao, "mudar_ajuste")) falha(f, "virou ajuste");
}
static int pronto(void) { for (int i = 0; i < 200; i++) { if (senseacao_estado(&R) == SENSE_EST_PRONTO) return 1; SDL_Delay(5); } return 0; }
static void muda(const char *f, int op, int de, int para) {
  if (!seNoIdioma(op)) return;
  valor[op] = de;
  if (!senseacao_pedir(f) || !pronto()) { falha(f, "sem resposta"); return; }
  if (uxValorAtual(op) != para || !R.temUndo || strcmp(R.blocos[0].acaoChave, "@motor")) { falha(f, "nao mudou"); return; }
  if (R.usouServidor) falha(f, "foi ao servidor");
  if (senseacao_desfazer() != 1 || uxValorAtual(op) != de || ajSensePediu[op]) falha(f, "nao desfez");
}
int main(void) {
  char dir[] = "/tmp/nuvio-sense-motor.XXXXXX";
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  dados_iniciar(dir); player_dir(dir); ajustes_dir(dir); ajustes_iniciar(); montarTela(); senseacao_iniciar();
  // Muda, com o Desfazer do cartao.
  muda("ligar o modo noite", AJ_MODO_NOITE, 0, 1);
  muda("desliga o modo noite por favor", AJ_MODO_NOITE, 1, 0);
  muda("turn on night mode", AJ_MODO_NOITE, 0, 1);
  muda("tela de descanso em 10 min", AJ_ESMAECER, 0, 5);
  muda("quero o foco discreto", AJ_FOCO_ESTILO, 0, 1);
  muda("desliga o próximo episódio automático", AJ_PROXIMO_AUTO, 0, 1);
  // Mudado a mao depois do pedido: Desfazer nao passa por cima.
  valor[AJ_MODO_NOITE] = 0; assert(senseacao_pedir("liga o modo noite") && pronto() && valor[AJ_MODO_NOITE] == 1);
  valor[AJ_MODO_NOITE] = 2; senseacao_desfazer(); assert(valor[AJ_MODO_NOITE] == 2); valor[AJ_MODO_NOITE] = 0;
  // Ja estava assim: conta, sem Desfazer.
  valor[AJ_MODO_NOITE] = 1; assert(senseacao_pedir("liga o modo noite") && pronto());
  if (R.temUndo || valor[AJ_MODO_NOITE] != 1 || R.blocos[0].tipo != SENSE_B_TEXTO) falha("liga o modo noite", "ja estava ligado");
  valor[AJ_MODO_NOITE] = 0;
  // Problema e capacidade da TV.
  espera("quero ouvir melhor as vozes", "ajustes_problema");
  espera("minha legenda está atrasada", "ajustes_problema");
  espera("minha tv toca dolby vision?", "ajustes_tv");
  espera("o que esta tv aguenta?", "ajustes_tv");
  // Conversa sobre filmes, listas e o resto seguem como eram.
  filme("quero um filme de ação"); filme("filmes de terror dos anos 80"); filme("quero ver Duna"); filme("séries curtas para hoje");
  filme("qual a nota de Interestelar"); filme("fala sobre o filme Matrix"); filme("quem dirige Oppenheimer"); filme("compara Duna e Matrix");
  filme("cria uma lista de ficção científica"); filme("me lembre às 21h de ver Duna"); filme("cria uma fileira de suspense na home");
  filme("um suspense curto"); filme("algo parecido com Dark"); filme("filme com noite no título"); filme("quero algo leve"); filme("filmes em 4k");
  filme("something funny for tonight"); filme("show me action movies"); filme("quiero ver una comedia"); filme("abrir a biblioteca");
  filme("o melhor filme de guerra"); filme("animação para crianças"); filme("documentário sobre música"); filme("filme sobre o som do silêncio");
  filme("show me series about cooking"); filme("mostra filmes com som de mar"); filme("quero filmes em português"); filme("filmes sem legenda"); filme("séries em inglês");
  filme("menos drama e mais comédia"); filme("more comedies please"); filme("mais terror"); filme("noite de cinema em família"); filme("hide and seek movie");
  filme("algo para relaxar"); filme("quero dormir vendo algo calmo"); filme("um clássico em preto e branco"); filme("aventura no espaço"); filme("tem algum filme do Nolan?");
  filme("quero uma maratona de séries"); filme("filmes com nota alta"); filme("algo rápido antes de dormir"); filme("mostrar trailers de Duna"); filme("mostra o elenco de Duna"); filme("show trailers"); filme("notas de Interestelar no IMDb"); filme("tocar Duna em 4K"); filme("continuar de onde parei"); filme("recomenda algo com carros");
  filme("mais antigo"); filme("mais curto"); filme("menos assustador"); filme("lembra daquele filme do navio?");
  filme("O vídeo está travando");   // o diagnostico do player sabe mais
  // O servidor nao fala com o motor.
  { static const char J[] = "{\"ok\":1,\"intencao\":\"mudar_ajuste\",\"blocos\":[{\"tipo\":\"acao\",\"subtipo\":\"ajuste\",\"chave_ajuste\":\"@motor\",\"valor\":\"1 0 1\"}]}";
    SenseResposta s; memcpy(ANTES, valor, sizeof valor);
    if (senseacao_parsear_resposta(J, sizeof J - 1, &s)) { assert(!s.blocos[0].acaoChave[0]); senseacao_executar_acao(&s); }
    assert(!memcmp(ANTES, valor, sizeof valor)); }
  if (ruins) { printf("sense_motor: %d falha(s)\n", ruins); return 1; }
  puts("sense_motor: PASS");
  return 0;
}
