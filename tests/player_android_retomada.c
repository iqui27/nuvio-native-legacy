// Fluxo real do player; so o pipeline e falso. Nao abre janela, rede ou TV.
#define NV_ANDROID 1
#include "player.h"
#include "catalogo.h"
#include "perfis.h"
#include "progresso.h"
#include "linguas.h"
#include "dados.h"
#include "ajustes.h"
#include <stdlib.h>
#include <assert.h>
int video_quadro_visto(void) { return video_pronto(); }
int extplayer_tentar(const char *url, const char *title, int anime, void (*internal)(const char *), void (*exit_player)(void)) {
  (void)url; (void)title; (void)anime; (void)internal; (void)exit_player; return 0;
}
#include <math.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>

static int cargas, buscas, ativo, pronto, tocando, ack, pausaAck;
static double posicao, duracao = 1800, inicio, inicioPct;
static char fonte[4096];
static const char *textoErro = "";
static unsigned bufferando;
unsigned video_bufferando_ms(void) { return bufferando; }
const char *video_erro_texto(void) { return textoErro; }
static FILE *saida;
static int saidaAntes;
static char registro[65536];
static void capturar(void) {
  fflush(stdout);
  saida = tmpfile(); saidaAntes = dup(1);
  assert(saida && saidaAntes >= 0 && dup2(fileno(saida), 1) == 1);
}
static void recolher(void) {
  fflush(stdout);
  assert(dup2(saidaAntes, 1) == 1); close(saidaAntes);
  rewind(saida);
  registro[fread(registro, 1, sizeof registro - 1, saida)] = 0;
  fclose(saida);
}
extern int historicoQuadros, historicoResultados, historicoSoltas, salaPreparando;
void medicao_avancar(double segundos), medicao_parar(void);
static int contar(const char *trecho) {
  int n = 0;
  for (const char *p = registro; (p = strstr(p, trecho)); p += strlen(trecho)) n++;
  return n;
}
// 2.0.3 (TCL, Grand Tour): retomada vinda da conta (Trakt) so tem percentual.
// O pipeline recebe o percentual NA ABERTURA e aplica com a duracao do
// container, antes do primeiro quadro — nunca um seek depois do "pronto".
int video_tocar_retomada(const char *url, double pos, double pct) {
  cargas++; inicio = pos; inicioPct = pct; posicao = pos; ativo = tocando = 1; pronto = 0; ack = 0;
  snprintf(fonte, sizeof fonte, "%s", url); return 1;
}
int video_tocar_posicao(const char *url, double pos) { return video_tocar_retomada(url, pos, 0); }
int video_tocar(const char *url) { return video_tocar_posicao(url, 0); }
int video_retomada_inicial_estado(void) { return ack; }
void video_parar(void) { ativo = pronto = tocando = 0; fonte[0] = 0; }
void video_pausar(int p) { tocando = !p; pausaAck = p; }
void video_buscar(double pos) { buscas++; posicao = pos; }
int video_pausa_confirmada(void) { return pausaAck && ativo && pronto && !tocando; }
int video_tocando(void) { return tocando; }
int video_pronto(void) { return pronto; }
int video_superficie_estavel(void) { return 1; }
int video_ativo(void) { return ativo; }
int video_falhou(void) { return 0; }
int video_conflito_recurso(void) { return 0; }
double video_pos(void) { return posicao; }
double video_duracao(void) { return duracao; }
const char *video_url_atual(void) { return fonte; }

static void quadro(void) { player_atualizar(.016f, SDL_GetTicks()); }
static void abrir(const char *id, const char *tipo, int pct, int t, int e) {
  CatItem c = {0};
  // Cada saida grava progresso e o fio do "Continuar assistindo" refaz a
  // fileira, trocando o item do indice 0 (ver o comentario la embaixo). Com
  // mais registros salvos a troca demora mais: deixa assentar sempre.
  SDL_Delay(300);
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  snprintf(c.titulo, sizeof c.titulo, "Fixture");
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  c.progresso = pct; c.temporada = t; c.episodio = e;
  // De proposito: meta anuncia duracao diferente da gravada. Nao pode ser
  // usada para preparar uma posicao que a pessoa nunca salvou.
  snprintf(c.meta, sizeof c.meta, "2026 · 240 min");
  cat_definir(&c, 1);
  player_abrir(0, NULL); player_definir_episodio(t, e);
}
static void fonteAbrir(void) { player_definir_fonte("https://example.invalid/fixture.mp4"); }
int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("");
  perfis_definir_ativo(1); ling_local_legenda("none");
  assert(prog_gravar_local("fixture-filme", 0, 0, 612.345, 1800, -1));
  abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
  assert(cargas == 1 && fabs(inicio - 612.345) < .0001 && inicioPct == 0 && buscas == 0);
  pronto = 1; quadro(); assert(buscas == 0); // ack ainda em voo
  ack = 1; quadro(); quadro(); assert(buscas == 0);
  puts("ok posicao salva chega no prepare, sem segundo seek ou uso de meta");

  // Reter e opt-in (05/10, "Manter o video pronto ao sair"): de fabrica a
  // sessao fica pausada SO ate o voo da saida pousar (o quadro parado e o
  // fundo do dissolve) e o pipeline e solto logo depois — nada de 2 min.
  player_preparar_retencao(); assert(player_suspender());
  assert(player_retido() && player_retido_so_voo() && ativo);
  player_validar_retido(SDL_GetTicks() + 100); assert(player_retido() && ativo);
  player_validar_retido(SDL_GetTicks() + 5000);
  assert(!player_retido() && !ativo && !fonte[0]);
  puts("ok sem o ajuste: retida so durante o voo, solta depois do pouso");
  abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
  pronto = 1; ack = 1; quadro(); quadro();
  { char cam[600]; const char *d = getenv("NUVIO_DADOS"); FILE *f;
    assert(d && *d);
    snprintf(cam, sizeof cam, "%s/ajustes.txt", d);
    f = fopen(cam, "w"); assert(f); fputs("manterVideoLocal 0\n", f); fclose(f);
    ajustes_dir(d); }
  player_preparar_retencao(); assert(player_suspender());
  assert(!player_retido_so_voo());
  player_validar_retido(SDL_GetTicks() + 5000); assert(player_retido());
  int n = cargas;
  assert(player_retomar_retido("fixture-filme", 0, 0)); quadro();
  assert(cargas == n && buscas == 0);
  player_descartar_retido(); player_encerrar();
  puts("ok sessao retida nao recarrega nem busca");

  abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
  pronto = 1; ack = -1; quadro(); quadro();
  assert(buscas == 1 && fabs(posicao - 612.345) < .0001); player_encerrar();
  puts("ok preparacao recusada recua a um seek exato em segundos");

  n = buscas;
  // O fio de "Continuar assistindo" (catalogo.c) refaz a fileira sozinho depois
  // de cada gravacao de progresso e troca o item do indice 0 pelo do registro
  // salvo (fixture-filme, 34%): se a troca cair entre abrir() e fonteAbrir() a
  // fixture sem registro herda a posicao dele. Deixa o fio assentar antes.
  SDL_Delay(300);
  abrir("fixture-percentual", "movie", 34, 0, 0); fonteAbrir();
  assert(inicio == 0 && fabs(inicioPct - 34) < .0001);
  pronto = 1; quadro(); assert(buscas == n);       // ack em voo: nada de seek
  // O Media3 aplicou o percentual sobre a duracao do container.
  ack = 1; posicao = duracao * inicioPct / 100.0;
  quadro(); quadro(); assert(buscas == n); player_encerrar();
  puts("ok percentual sozinho vai na abertura, sem seek depois do pronto");

  SDL_Delay(300);   // o mesmo fio do "Continuar assistindo" (ver acima)
  abrir("fixture-conta", "movie", 34, 0, 0); fonteAbrir();
  assert(fabs(inicioPct - 34) < .0001);
  pronto = 1; ack = -1; quadro(); quadro();
  assert(buscas == n + 1 && fabs(posicao - 612) < .01); player_encerrar();
  puts("ok percentual recusado na abertura recua ao seek com a duracao real");

  abrir("fixture-filme", "movie", 34, 0, 0); player_do_inicio();
  player_definir_episodio(0, 0); fonteAbrir(); assert(inicio == 0 && inicioPct == 0);
  n = buscas; pronto = 1; quadro(); assert(buscas == n); player_encerrar();
  puts("ok assistir do inicio persiste na definicao tardia do episodio");

  abrir("fixture-filme", "channel", 34, 0, 0); fonteAbrir();
  assert(inicio == 0 && inicioPct == 0); n = buscas; pronto = 1; quadro();
  assert(buscas == n); player_encerrar(); puts("ok ao vivo nao busca");

  player_pedir_posicao("fixture-capitulo", 0, 0, 432.25);
  abrir("fixture-capitulo", "movie", 0, 0, 0); fonteAbrir();
  assert(fabs(inicio - 432.25) < .0001 && inicioPct == 0);
  pronto = 1; ack = 1; quadro(); quadro(); player_encerrar();
  puts("ok capitulo escolhido chega na abertura imediata");

  player_pedir_posicao("fixture-capitulo-troca", 0, 0, 432.25);
  abrir("fixture-capitulo-troca", "movie", 0, 0, 0); fonteAbrir();
  assert(fabs(inicio - 432.25) < .0001);
  pronto = 1; ack = 1; posicao = 500.0; quadro(); quadro();
  player_voltar_a_esperar(); posicao = 0;
  player_definir_episodio(0, 0);   // metadado tardio na mesma sessao nao repete o capitulo
  player_definir_fonte("https://example.invalid/capitulo-next.mp4");
  assert(inicio == 0 && inicioPct == 0);
  pronto = 1; ack = 1; quadro(); quadro(); player_encerrar();
  puts("ok capitulo consumido nao volta na troca de fonte");

  player_pedir_posicao("fixture-capitulo-cancela", 0, 0, 432.25);
  abrir("fixture-capitulo-cancela", "movie", 0, 0, 0);
  player_encerrar();   // cancelado antes da fonte assentar: o ponto morre com a abertura
  abrir("fixture-capitulo-cancela", "movie", 0, 0, 0); fonteAbrir();
  assert(inicio == 0 && inicioPct == 0); player_encerrar();
  puts("ok capitulo cancelado nao reaparece na abertura posterior");

  player_pedir_posicao("fixture-capitulo-alvo", 0, 0, 432.25);
  abrir("fixture-capitulo-desvio", "movie", 0, 0, 0); player_encerrar();
  abrir("fixture-capitulo-alvo", "movie", 0, 0, 0); fonteAbrir();
  assert(inicio == 0 && inicioPct == 0); player_encerrar();
  puts("ok capitulo pedido vale so para a proxima abertura");

  assert(prog_gravar_local("fixture-serie", 2, 4, 612.345, 1800, -1));
  abrir("fixture-serie", "series", 34, 2, 4);
  player_definir_episodio(2, 5); fonteAbrir(); assert(inicio == 0 && inicioPct == 0);
  n = buscas; pronto = 1; quadro(); assert(buscas == n); player_encerrar();
  // Sair do E5 salva um registro novo dele. Recoloca o E4 como o episodio
  // atual antes de verificar sua retomada (mesmo contrato do catalogo real).
  assert(prog_gravar_local("fixture-serie", 2, 4, 612.345, 1800, -1));
  abrir("fixture-serie", "series", 34, 2, 4); fonteAbrir();
  assert(fabs(inicio - 612.345) < .0001); pronto = 1; ack = 1; quadro(); player_encerrar();
  puts("ok episodio salvo nao vaza para o seguinte");

  // Troca de fonte do MESMO titulo usa o instante atual, nao o antigo ponto
  // salvo. Mesmo "Assistir do comeco" deve preservar o que ja foi assistido.
  abrir("fixture-filme", "movie", 34, 0, 0); player_do_inicio(); fonteAbrir();
  assert(inicio == 0 && inicioPct == 0);
  pronto = 1; ack = 1; posicao = 471.625; quadro();
  player_definir_retomada_fonte(posicao); // antes de video_parar zerar o backend
  player_voltar_a_esperar(); posicao = 0;
  player_definir_episodio(0, 0); // metadado tardio nao perde o instante da troca
  n = buscas;
  player_definir_fonte("https://example.invalid/next-source.mp4");
  assert(fabs(inicio - 471.625) < .0001 && inicioPct == 0);
  pronto = 1; quadro(); assert(buscas == n); // aguarda ack do prepare
  assert(player_retomada_fonte_pendente() == 471.625);
  ack = 1; quadro(); quadro(); assert(buscas == n);
  assert(player_retomada_fonte_pendente() < 0.0);
  // A abertura seguinte recusou o prepare: um seek absoluto, sem percentual
  // arredondado e sem substituir o instante por zero da fonte que falhou.
  player_voltar_a_esperar(); posicao = 0;
  player_definir_retomada_fonte(NAN);
  player_definir_retomada_fonte(INFINITY);
  player_definir_retomada_fonte(-1);
  player_definir_fonte("https://example.invalid/third-source.mp4");
  assert(fabs(inicio - 471.625) < .0001 && inicioPct == 0);
  pronto = 1; ack = -1; quadro(); quadro();
  assert(buscas == n + 1 && fabs(posicao - 471.625) < .0001);
  player_encerrar();
  puts("ok failover preserva segundos atuais antes de parar e recua uma vez se prepare recusar");

  abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir();
  pronto = 1; ack = 1; quadro();
  posicao = 0; // a pessoa voltou ao inicio, nao um zero de backend em erro
  player_definir_retomada_fonte(posicao);
  player_voltar_a_esperar(); player_definir_episodio(0, 0);
  n = buscas;
  player_definir_fonte("https://example.invalid/seek-back-zero.mp4");
  assert(inicio == 0 && inicioPct == 0); // o antigo percentual nao reaparece
  pronto = 1; ack = -1; quadro(); quadro();
  assert(buscas == n && posicao == 0); // ja aberta em 0: um seek carregaria duas vezes
  player_encerrar();
  puts("ok failover preserva inicio valido sem reintroduzir percentual antigo");

  // A fonte que assumiu e mais curta que o instante: o host abre alem do fim e
  // o app volta uma vez ao comeco.
  abrir("fixture-filme", "movie", 34, 0, 0);
  player_definir_retomada_fonte(5000); fonteAbrir();
  assert(fabs(inicio - 5000) < .0001);
  n = buscas; pronto = 1; ack = 1; quadro(); quadro(); quadro();
  assert(buscas == n + 1 && posicao == 0);
  player_encerrar();
  puts("ok instante de troca alem do fim volta ao comeco uma vez");

  abrir("fixture-filme", "channel", 34, 0, 0);
  player_definir_retomada_fonte(471.625); fonteAbrir();
  assert(inicio == 0 && inicioPct == 0); player_encerrar();
  abrir("fixture-serie", "series", 34, 2, 4);
  player_definir_retomada_fonte(471.625);
  player_definir_episodio(2, 5); fonteAbrir();
  assert(inicio == 0 && inicioPct == 0); player_encerrar();
  puts("ok instante de troca nao vaza para canal nem episodio novo");

  perfis_definir_ativo(2);
  abrir("fixture-filme", "movie", 34, 0, 0); fonteAbrir(); assert(inicio == 0);
  player_encerrar();
  perfis_definir_ativo(1);

  // MEDICAO DO PLAY. Erro com endereco no texto: so a categoria, uma vez.
  capturar();
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_ASSISTIR, 0, 0);
  abrir("fixture-medida", "movie", 0, 0, 0); fonteAbrir();
  textoErro = "falhou https://host.invalid/segredo?token=abc";
  player_inicio_falha(); player_inicio_falha();
  player_erro_fonte(); player_limpar_erro_fonte(); player_limpar_erro_fonte();
  player_ciclo_evento(SDL_APP_LOWMEMORY);
  player_ciclo_evento(SDL_APP_WILLENTERBACKGROUND);
  player_ciclo_evento(SDL_APP_DIDENTERBACKGROUND);
  player_inicio_folha(); player_inicio_motivo(PM_PESSOA);
  player_encerrar(); textoErro = "";
  recolher();
  assert(contar("evento=alvo_android ") == 1 && contar("evento=esperas_ativas ") == 1);
  assert(contar("evento=erro ") == 1 && contar("evento=erro_") == 2);   // a classe e o desfeito
  assert(contar("evento=erro_desfeito ") == 1 && contar("evento=fundo ") == 1);
  assert(contar("evento=folha ") == 1 && contar("evento=troca_pessoa ") == 1);
  assert(contar("evento=saida_outra ") == 1 && contar("evento=fim_sem_quadro ") == 1);
  for (char *p = strtok(registro, "\n"); p; p = strtok(NULL, "\n"))
    if (strstr(p, "[play-qoe]")) assert(!strstr(p, "host.invalid") && !strstr(p, "segredo"));

  // Cada saida uma vez, antes do fim, sem vazar para o pedido seguinte.
  capturar();
  abrir("fixture-medida", "movie", 0, 0, 0); player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_ASSISTIR, 0, 0);
  abrir("fixture-medida", "movie", 0, 0, 0);
  player_inicio_saida(PS_VOLTAR); player_inicio_saida(PS_FIM); player_encerrar();
  recolher();
  assert(contar("evento=saida_voltar ") == 1 && !contar("evento=saida_fim "));
  assert(strstr(registro, "evento=saida_voltar") < strstr(strstr(registro, "evento=saida_voltar"), "evento=fim_"));

  // Uma conclusao por intencao: cancelado, sala, biblioteca e reabertura falha.
  capturar();
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_EPISODIO, 0, 0);
  player_inicio_cancelar(); player_inicio_cancelar();
  recolher();
  assert(contar("evento=pedido ") == 1 && contar("evento=episodio ") == 1);
  assert(contar("evento=cancelado ") == 1 && contar("evento=fim_") == 1);
  capturar();
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_SALA, 0, 0);
  abrir("fixture-medida", "movie", 0, 0, 0);
  player_inicio_manter(); player_encerrar();
  abrir("fixture-medida", "movie", 0, 0, 0); fonteAbrir(); player_encerrar();
  recolher();
  assert(contar("evento=pedido ") == 1 && contar("evento=pela_sala ") == 1);
  assert(contar("evento=carga ") <= 2 && contar("evento=fim_") == 1);
  capturar();
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_BIBLIOTECA, 0, 0);
  abrir("fixture-medida", "movie", 0, 0, 0);
  player_inicio_manter();
  abrir("fixture-medida", "movie", 0, 0, 0);
  player_inicio_manter(); player_encerrar(); player_inicio_soltar();
  recolher();
  assert(contar("evento=pedido ") == 1 && contar("evento=fim_") == 1);
  puts("ok medicao: classe sem texto, desfeito, fundo, saida e uma conclusao por pedido");

  // O historico do Play segue como antes: a carga que errou e voltou aparece no
  // registro, mas nao vira amostra. A carga limpa vira.
  for (int errou = 1; errou >= 0; errou--) {
    historicoQuadros = historicoResultados = 0;
    capturar();
    player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_ASSISTIR, 0, 0);
    abrir(errou ? "fixture-errou" : "fixture-limpa", "movie", 0, 0, 0); fonteAbrir();
    if (errou) { player_erro_fonte(); player_limpar_erro_fonte(); }
    pronto = 1; ack = 1; quadro(); quadro(); medicao_avancar(31);
    player_encerrar();
    recolher();
    assert(contar("evento=erro_desfeito ") == errou);
    assert(contar("evento=quadro ") == 1 && contar("evento=estavel ") == 1);
    assert(historicoQuadros == !errou && historicoResultados == !errou);
  }
  // A sala que troca depois de estavel abre outro pedido, como antes, e ele
  // tambem diz o alvo.
  capturar();
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_SALA, 0, 0);
  abrir("fixture-sala", "movie", 0, 0, 0); fonteAbrir();
  pronto = 1; ack = 1; quadro(); quadro(); medicao_avancar(31);
  player_inicio_manter(); player_encerrar();
  abrir("fixture-sala", "movie", 0, 0, 0); fonteAbrir(); player_encerrar();
  recolher();
  assert(contar("evento=pedido ") == 2 && contar("evento=alvo_android ") == 2);
  assert(contar("evento=fim ") == 1 && contar("evento=fim_sem_quadro ") == 1);
  puts("ok medicao: historico igual, sala estavel e alvo em todo pedido");

  // PRIMEIRO MINUTO. "estavel" no 30o segundo, nem antes nem depois, com o
  // mesmo aviso ao historico; o erro tardio nao avalia nada de novo.
  historicoResultados = 0;
  capturar();
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_ASSISTIR, 0, 0);
  abrir("fixture-minuto", "movie", 0, 0, 0); fonteAbrir();
  pronto = 1; ack = 1; quadro(); quadro();
  medicao_avancar(29); assert(!historicoResultados);
  medicao_avancar(1); assert(historicoResultados == 1);
  medicao_avancar(14); player_inicio_falha(); player_inicio_falha();
  medicao_avancar(30); player_inicio_falha();
  assert(historicoResultados == 1);
  player_encerrar();
  recolher();
  assert(contar("evento=estavel ") == 1 && contar("evento=minuto ") == 1);
  assert(contar("evento=erro_tardio ") == 1 && !contar("evento=erro "));
  assert(contar("evento=fim ") == 1);
  // Duas trocas antes dos 30 s: o minuto chega primeiro e nao pode calar o
  // "estavel" da terceira carga, que sai como sempre saiu.
  historicoResultados = 0;
  capturar();
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_ASSISTIR, 0, 0);
  abrir("fixture-trocas", "movie", 0, 0, 0); fonteAbrir();
  pronto = 1; ack = 1; quadro(); quadro(); medicao_avancar(29);
  for (int i = 0; i < 2; i++) {
    player_definir_retomada_fonte(60); player_voltar_a_esperar();
    player_definir_fonte(i ? "https://example.invalid/e.mp4" : "https://example.invalid/d.mp4");
    pronto = 1; ack = 1; quadro(); quadro(); quadro();
    medicao_avancar(29);
  }
  assert(!historicoResultados);
  medicao_avancar(1); assert(historicoResultados == 1);
  player_encerrar();
  recolher();
  assert(contar("evento=minuto ") == 1 && contar("evento=estavel ") == 1);
  assert(strstr(registro, "evento=minuto ") < strstr(registro, "evento=estavel "));
  // Salto e troca por rede lenta depois de estavel: nem trava nem erro.
  capturar();
  player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_ASSISTIR, 0, 0);
  abrir("fixture-salto", "movie", 0, 0, 0); fonteAbrir();
  pronto = 1; ack = 1; quadro(); quadro(); medicao_avancar(31);
  player_juntos_buscar(300); medicao_parar();
  medicao_avancar(1); medicao_parar(); medicao_avancar(1);
  player_inicio_motivo(PM_LENTA); player_inicio_falha();
  player_encerrar();
  recolher();
  assert(contar("evento=estavel ") == 1 && !contar("evento=parada "));
  assert(contar("evento=trava ") == 1 && contar("evento=destrava ") == 1);
  assert(!contar("evento=erro_tardio "));
  puts("ok medicao: primeiro minuto sem mexer no historico");

  // Diferenca de duracao: A, B que nao abre, C. Uma linha, de A para C.
  capturar();
  abrir("fixture-duracao", "movie", 0, 0, 0); duracao = 7000; fonteAbrir();
  pronto = 1; ack = 1; quadro(); quadro();
  player_definir_retomada_fonte(600); player_voltar_a_esperar();
  player_definir_fonte("https://example.invalid/b.mp4");          // nunca fica pronta
  quadro();
  player_definir_retomada_fonte(600); player_voltar_a_esperar();
  duracao = 7280; player_definir_fonte("https://example.invalid/c.mp4");
  pronto = 1; ack = 1; quadro(); quadro(); quadro();
  recolher();
  assert(contar("[fonte] retomada ") == 1);
  assert(strstr(registro, "[fonte] retomada ponto=600 dur_antes=7000 dur_nova=7280 dif="));
  // A mesma fonte reaberta e o quadro antes de outra fonte nao sao diferenca.
  capturar();
  player_definir_retomada_fonte(700); quadro(); quadro();
  player_inicio_motivo(PM_INTERNET); player_voltar_a_esperar();
  player_definir_fonte("https://example.invalid/c.mp4");
  pronto = 1; ack = 1; quadro(); quadro();
  recolher();
  assert(!contar("[fonte] retomada "));
  // O reparo do som reabre o mesmo indice: tambem nao e diferenca.
  capturar();
  player_definir_retomada_fonte(700); quadro();
  player_inicio_motivo(PM_REPARO); player_voltar_a_esperar();
  player_definir_fonte("https://example.invalid/c.mp4");
  pronto = 1; ack = 1; quadro(); quadro();
  recolher();
  assert(!contar("[fonte] retomada "));
  // Episodio novo nao herda a duracao.
  player_encerrar();
  capturar();
  abrir("fixture-serie-dur", "series", 0, 1, 1); duracao = 3000; fonteAbrir();
  pronto = 1; ack = 1; quadro(); quadro();
  player_definir_retomada_fonte(600); player_voltar_a_esperar();
  player_definir_fonte("https://example.invalid/b.mp4");          // nunca fica pronta
  player_definir_episodio(1, 2); duracao = 3200;
  player_definir_retomada_fonte(10); player_definir_fonte("https://example.invalid/d.mp4");
  pronto = 1; ack = 1; quadro(); quadro();
  recolher();
  assert(!contar("[fonte] retomada "));
  player_encerrar(); duracao = 1800;
  puts("ok uma linha de diferenca de duracao por troca, sem herdar de outro episodio");

  // VIDEO CURTO. O avanco nao soma abaixo de 120 s: a parada sai, "trava" nao
  // (ficaria sem "destrava"). As duas deteccoes: buffer e 8 s parado.
  for (int oito = 0; oito < 2; oito++)
    for (int curto = 0; curto < 2; curto++) {
      duracao = curto ? 90 : 1800;
      capturar();
      player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_ASSISTIR, 0, 0);
      abrir("fixture-curto", "movie", 0, 0, 0); fonteAbrir();
      posicao = 10; pronto = 1; ack = 1; quadro(); quadro();
      if (oito) { SDL_Delay(8200); quadro(); }
      else { bufferando = 300; quadro(); bufferando = 0; }
      player_encerrar();
      recolher();
      assert(contar("evento=quadro ") == 1 && contar("evento=parada ") == 1);
      assert(contar("evento=trava ") == !curto);
    }
  duracao = 1800;
  puts("ok medicao: video curto marca a parada sem trava aberta");

  // Fundo ou sala antes do quadro soltam a amostra do historico; depois do
  // quadro confirmado nada muda. Pouca memoria nao e sair do app.
  for (int sala = 0; sala < 2; sala++)
    for (int comQuadro = 0; comQuadro < 2; comQuadro++) {
      player_inicio_pedido(SDL_GetTicks(), PLR_INICIO_ASSISTIR, 0, 0);
      abrir("fixture-espera", "movie", 0, 0, 0); fonteAbrir();
      if (comQuadro) { pronto = 1; ack = 1; quadro(); quadro(); }
      historicoSoltas = 0;
      if (sala) { salaPreparando = 1; player_juntos_pausar(1); salaPreparando = 0; }
      else {
        player_ciclo_evento(SDL_APP_LOWMEMORY); assert(!historicoSoltas);
        player_ciclo_evento(SDL_APP_WILLENTERBACKGROUND);
      }
      assert(historicoSoltas == !comQuadro);
      player_encerrar();
    }
  puts("ok medicao: fundo e sala sem quadro soltam a amostra do historico");
  SDL_Quit();
  puts("player Android retomada: PASS (prepare, fallback, retido, live, episodio e perfil)");
}
