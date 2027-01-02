// Rotas de produção de Grupo, Celulares e celebração de episódio.
// Só as fronteiras de UI, conta, catálogo e gravação são substituídas.
#include <assert.h>
#include <sched.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef uint32_t Uint32;
typedef int32_t Sint32;
typedef uint64_t NvPerfilSessao;
typedef enum { TELA_HOME, TELA_PERFIL, TELA_LOGIN, TELA_ESCOLHA_PERFIL, TELA_SOCIAL, TELA_BUSCA } Tela;
typedef struct { int type, voltar; } SDL_Event;
enum { SDL_KEYDOWN = 1, SDL_KEYUP };
static Tela tela;
static NvPerfilSessao perfil = 7;
static int login = 1, escolhido = 1, conta = 1, infantil, pin, avisos;
static int grupo, noModal, painel, deSalvos, deJuntos, fechou, passou;
static int perguntar = 1, resposta, cancelou, modal, transicao, daTrava;
static int celular, bloqueio, doPerfil, saindo, globais, locais, passos, desenhos, saidas;
static int pronto, iniciou, saiu, limpou, tocando, canal, titulo, tAtual, eAtual;
static float pos, dur;
static int login_concluido(void) { return login; }
static int perfilsel_concluido(void) { return escolhido; }
static int perfil_infantil_ativo(void) { return infantil; }
static int travaui_pin_ativo(void) { return pin; }
static int sessao_logada(void) { return conta; }
static NvPerfilSessao nv_perfil_sessao_ler(void) { return perfil; }
static int nv_perfil_sessao_atual(NvPerfilSessao s) { return perfil == s; }
static int nv_tecla_voltar(const SDL_Event *e) { return e->voltar; }
static int spainel_aberto(void) { return painel; }
static void spainel_fechar(void) { painel = 0; }
static void spainel_voltar_grupo(void) { ++deSalvos; painel = 1; }
static void juntosui_voltar_grupo(void) { ++deJuntos; }
static int spainel_consentir_grupo(void) { return perguntar; }
static int spainel_resposta_grupo(void) { int r = resposta; resposta = 0; return r; }
static void spainel_cancelar_consentimento_grupo(void) { cancelou++; resposta = 0; }
static int travaui_aberta(void) { return modal; }
static int travaui_transicao_ativa(void) { return transicao; }
static void travaui_evento(const SDL_Event *e) { assert(e); daTrava++; }
static void grupoui_abrir(void) { grupo = 1; }
static int grupoui_aberta(void) { return grupo; }
static int grupoui_visivel(void) { return grupo; }
static void grupoui_fechar_imediato(void) { fechou++; grupo = 0; }
static int grupoui_evento_sdl(const SDL_Event *e) {
  if (e->type == SDL_KEYDOWN && e->voltar) {
    if (noModal) noModal = 0;
    else grupo = 0;
  }
  return 1;
}
static int perfil_celulares_abertos(void) { return doPerfil; }
static int companionui_bloqueio(void) { return bloqueio; }
static int companionui_aberta(void) { return celular; }
static int companionui_folha_fechando(void) { return saindo; }
static void companionui_fechar_imediato(void) { saindo = celular = bloqueio = 0; }
static void companionui_evento(const SDL_Event *e) { assert(e); globais++; }
static void perfil_evento(const SDL_Event *e) { assert(e); locais++; }
static void companionui_desenhar(Uint32 agora) { assert(agora); desenhos++; }
static void companionui_desenhar_folha_saida(void) { saidas++; }
static void companionui_atualizar(float dt, Uint32 agora) { assert(dt > 0 && agora); passos++; }
static void companion_atualizar(Uint32 agora) { assert(agora); }
static int digitarConectou, digitarChamou;
static int companionui_digitar_conectou(void) { int c = digitarConectou; digitarConectou = 0; return c; }
static int digitarcel_chamar(void) { digitarChamou++; return 1; }
static void busca_celular_novo(void) {}
static void spot_celular_novo(void) {}
#define ilha_avisar(...) (++avisos)
enum { CELB_SPOT = 1, CELB_BUSCA };
static int avisoIlha, avisoFolha, spot, tecladoSpot, tecladoBusca, visitaDono, visitas;
static const char *visitaTitulo;
static int ilhasinais_pediu_digitar(void) { int b = avisoIlha; avisoIlha = 0; return b; }
static int companionui_digitar_visita(void) { int v = avisoFolha; avisoFolha = 0; return v; }
static int spot_aberto(void) { return spot; }
static void spot_teclado_da_tv(void) { tecladoSpot++; }
static void busca_teclado_da_tv(void) { tecladoBusca++; }
static void digitarcel_visita(int dono, const char *t) { visitas++; visitaDono = dono; visitaTitulo = t; }
#define CAMADA_SE(x) ((void)(x))

typedef struct { const char *tipo, *imdb; } CatItem;
typedef struct { int gravado; } CqdLocal;
static int oculto, pagina, registro, detalhe, trilha, emblemaDaTrilha;
static int homePronta, recuperou, emCaca;
static unsigned abertura = 18;
static int player_visivel(void) { return tocando && !oculto; }
static int player_aberto(void) { return tocando; }
static int player_tem_video(void) { return tocando; }
static int player_eh_canal(void) { return canal; }
static void player_episodio_atual(int *t, int *e) { *t = tAtual; *e = eAtual; }
static unsigned player_reproducao_seq(void) { return abertura; }
static int player_ultimo_titulo(CatItem *ci, int *t, int *e) {
  assert(titulo >= 0);
  *ci = (CatItem){"series", "id-de-teste"};
  player_episodio_atual(t, e);
  return 1;
}
static int player_concluiu_assistido(void) { return dur > 1 && pos >= dur * .95; }
static int suspensa;
static int ilha_janela_suspensa(void) { return suspensa; }
static int registro_aberto(void) { return registro; }
static int conquistas_aberto(void) { return pagina; }
static int detail_aberto(void) { return detalhe; }
static int desc_titulo_buscando(void) { return 0; }
static int trilhas_aberta(void) { return trilha; }
static int pessoas, pedido, retornos;
static int pessoas_aberto(void) { return pessoas; }
static void pessoas_fechar_imediato(void) { pedido = pessoas = 0; }
static int pessoas_pediu_amigo(char *id, size_t n) {
  if (!pedido) return 0;
  pessoas = pedido = 0;
  snprintf(id, n, "contato-27");
  return 1;
}
static int pessoas_voltar_amigo(void) { retornos++; return pessoas = 1; }
static void spainel_voltar_titulo(void) { painel = 1; }
static int perfis_ativo(void) { return 0; }
static void amigoperfil_abrir(const char *id) { assert(!strcmp(id, "contato-27")); }
static struct { int profile; Tela origem; } routeHistory[32];
static int routeCount;
static void abrirTelaFilha(Tela nova) {
  routeHistory[routeCount++].origem = tela;
  tela = nova;
}
static void voltarTela(void) { assert(routeCount > 0); tela = routeHistory[--routeCount].origem; }
static int recenviar_aberto(void) { return 0; }
static int recomenda_aberta(void) { return 0; }
static int musicaui_visivel(void) { return 0; }
static int caca_aviso_recente(const char *s, unsigned ms) { assert(!s && ms == 1500); return emCaca; }
static int conquistas_aviso_aberto(void) { return 0; }
static void conquistas_aviso_recuperar(void) { ++recuperou; }
static CqdLocal *cqd_local_fotografar(const char *id) {
  assert(!id);
  iniciou++;
  return calloc(1, sizeof(CqdLocal));
}
static void cqd_local_atualizar(CqdLocal *d) { d->gravado = 1; }
static int cqd_local_ativo(const CqdLocal *d) { assert(d->gravado); return 1; }
static void conquistas_aviso_armar_pronto(void) { pronto++; }
static void conquistas_aviso_player_saiu(void) { saiu++; }
static void conquistas_aviso_fechar(void) { limpou++; }

static void celebracaoSaiuDoPlayer(void);
#include "rotas.inc"

static void testarGrupo(void) {
  // A extração termina em celebracaoCoberta, antes das rotinas de teclado.
  const SDL_Event back = {SDL_KEYDOWN, 1}, soltar = {SDL_KEYUP, 1};
  painel = 1;
  infantil = 1;
  abrirGrupoDe(GRUPO_SALVOS);
  assert(!grupo && painel && avisos == 1);
  infantil = 0;
  abrirGrupoDe(GRUPO_SALVOS);
  assert(grupo && !painel && grupoNaSessaoAtual());
  assert(!grupoAceitaComando("outra", "sala") && !grupoAceitaComando("", ""));
  assert(grupoAceitaComando("SALA", "sala") && grupoAceitaComando("", "sala"));
  noModal = 1;
  evento(&back);
  evento(&soltar);
  assert(grupo && !painel && !noModal && deSalvos == 0);
  evento(&back);
  assert(!grupo && painel && deSalvos == 1);
  voltarGrupo();
  assert(deSalvos == 1);
  abrirGrupoDe(GRUPO_JUNTOS);
  evento(&back);
  assert(!grupo && deJuntos == 1);
  abrirGrupoDe(GRUPO_JUNTOS);
  perfil++;
  evento(&back);
  assert(fechou == 1 && !grupo && deJuntos == 1 && !passou);
  abrirGrupoDe(GRUPO_JUNTOS);
  pin = 1;
  digitarConectou = 1;   // pareou pela folha da Busca: o celular e chamado uma vez
  companionPasso(.016f, 100);
  assert(digitarChamou == 1);
  pin = 0;
  assert(!grupo && fechou == 2);
  abrirGrupoDe(GRUPO_SALVOS);
  tela = TELA_PERFIL;
  voltarGrupo();
  assert(!painel && deSalvos == 1);
  fecharGrupo();
  assert(!grupoAceitaComando("SALA", "sala"));
  perguntar = 0;
  abrirGrupoDe(GRUPO_JUNTOS);
  continuarGrupo();
  assert(!grupo && voltaGrupo.consentindo);
  resposta = -1;
  continuarGrupo();
  assert(!grupo && !voltaGrupo.consentindo && deJuntos == 2);
  abrirGrupoDe(GRUPO_JUNTOS);
  resposta = 1;
  perfil++;
  continuarGrupo();
  assert(!grupo && cancelou == 1 && !resposta && deJuntos == 2);
  abrirGrupoDe(GRUPO_JUNTOS);
  resposta = 1;
  continuarGrupo();
  assert(grupo && !voltaGrupo.consentindo);
  fecharGrupo();
  assert(!eventoTrava(&back));
  modal = 1;
  assert(eventoTrava(&back) && daTrava == 1);
  modal = 0;
  transicao = 1;
  assert(eventoTrava(&back) && daTrava == 2);
  transicao = 0;
  assert(!eventoTrava(&back));
}

static void testarCelulares(void) {
  const SDL_Event ok = {SDL_KEYDOWN, 0};
  tela = TELA_PERFIL;
  infantil = bloqueio = celular = 1;
  evento(&ok);
  assert(celular && globais == 1 && !locais);
  pin = 1;
  evento(&ok);
  assert(!celular && globais == 1 && !passou);
  pin = 0;
  celular = 1;
  evento(&ok);
  assert(!celular && globais == 1);
  infantil = 0;
  int antes = passos;
  celular = doPerfil = 1;
  evento(&ok);
  companionPasso(.016f, 120);
  desenhar(120);
  assert(locais == 1 && passos == antes && !desenhos);
  doPerfil = 0;
  evento(&ok);
  companionPasso(.016f, 140);
  desenhar(140);
  assert(globais == 2 && passos == antes + 1 && desenhos == 1);
  celular = 0;
  saindo = doPerfil = 1;
  desenhar(160);
  assert(saidas == 1 && desenhos == 1);
  conta = 0;
  companionPasso(.016f, 180);
  assert(!saindo);
  conta = 1;
  for (int caso = 0; caso < 4; caso++) {
    tela = caso == 0 ? TELA_LOGIN : caso == 1 ? TELA_ESCOLHA_PERFIL : TELA_PERFIL;
    login = caso != 2;
    escolhido = caso != 3;
    celular = 1;
    evento(&ok);
    assert(!celular && locais == 1);
  }
  login = escolhido = 1;
  doPerfil = 0;
  strcpy(amigoDoPainel, "amigo-teste");
  sessaoDoPainel = perfil;
  celular = grupo = socialDoPerfil = 1;
  encerrarSocialDoPerfil();
  assert(!grupo && !celular && !*amigoDoPainel && !socialDoPerfil && limpou == 1);
}

static void terminarTarefa(void) {
  assert(atomic_load(&celTarefa));
  // A tarefa real publica 2 após a gravação. A UI respeita esse marco.
  while (atomic_load(&celTarefa) == 1) sched_yield();
  celebracaoNoPlayer();
  assert(!atomic_load(&celTarefa) && !celTarefaDados);
}

static void testarEpisodio(void) {
  dur = 100;
  pos = 96;
  tocando = 1;
  tAtual = eAtual = 1;
  celebracaoNoPlayer();
  terminarTarefa();
  celebracaoNoPlayer();
  assert(pronto == 1 && iniciou == 1);
  // O catálogo e a posição mudam, mas a sessão de reprodução é a mesma.
  int antes = saiu;
  pos = 5;
  celebracaoNoPlayer();
  titulo++;
  pos = 99;
  celebracaoNoPlayer();
  oculto = 1;
  celebracaoNoPlayer();
  oculto = 0;
  celebracaoNoPlayer();
  assert(pronto == 1 && iniciou == 1 && saiu == antes);
  // Troca com o mesmo índice de catálogo. O novo episódio já tem retomada.
  pos = 22;
  eAtual++;
  int anterior = saiu;
  celebracaoNoPlayer();
  assert(saiu == anterior + 1 && pronto == 1);
  pos = 95;
  celebracaoNoPlayer();
  eAtual++;
  pos = 20;
  terminarTarefa();
  assert(iniciou == 2 && pronto == 1);
  // O mesmo slot de perfil agora pertence a outra sessão.
  pos = 99;
  celebracaoNoPlayer();
  perfil++;
  pos = 20;
  terminarTarefa();
  assert(iniciou == 3 && pronto == 1);
  // A saída ou o início de outro player não podem herdar ganho nem aviso.
  pos = 99;
  celebracaoNoPlayer();
  celebracaoSaiuDoPlayer();
  tocando = 0;
  terminarTarefa();
  assert(pronto == 1 && iniciou == 4);
  tocando = canal = 1;
  celebracaoNoPlayer();
  assert(iniciou == 4);
  canal = 0;
  abertura++;
  celebracaoNoPlayer();
  oculto = 1;
  while (atomic_load(&celTarefa) == 1) sched_yield();
  celebracaoNoPlayer();
  assert(atomic_load(&celTarefa) == 2 && pronto == 1);
  oculto = 0;
  terminarTarefa();
  assert(iniciou == 5 && pronto == 2);
  abertura++;
  celebracaoNoPlayer();
  terminarTarefa();
  assert(iniciou == 6 && pronto == 3);
}

static void testarSuperficies(void) {
  tela = TELA_HOME;
  login = escolhido = conta = tocando = pagina = 1;
  assert(!celebracaoCoberta());   // Jornadas ficou sob o filme
  suspensa = 1;
  assert(celebracaoCoberta());    // Mesmo sem avançar o player, a janela perdeu o foco.
  suspensa = 0;
  assert(!celebracaoCoberta());
  registro = 1;
  assert(celebracaoCoberta());
  registro = tocando = 0;
  assert(celebracaoCoberta());    // ponto de retorno para Jornadas
  pagina = 0;
  assert(!celebracaoCoberta());
  celebracaoNoDestino(0);
  homePronta = emCaca = 1;
  celebracaoNoDestino(0);
  assert(recuperou == 0);
  emCaca = 0;
  celebracaoNoDestino(0);
  celebracaoNoDestino(1);
  celebracaoNoDestino(0);
  assert(recuperou == 1);
  tela = TELA_PERFIL;
  celebracaoNoDestino(0);
  celebracaoNoDestino(0);
  assert(recuperou == 2);
  perfil++;
  celebracaoNoDestino(0);
  assert(recuperou == 3);
}

static void testarPessoas(void) {
  tela = TELA_PERFIL;
  pessoas = pedido = painel = 1;
  assert(abrirAmigoDePessoas() && !abrirAmigoDePessoas());
  assert(tela == TELA_SOCIAL && amigoDePessoas && !pessoas && !painel);
  voltarAmigoDePessoas();
  assert(tela == TELA_PERFIL && pessoas && painel && retornos == 1);
  painel = 0;
  pedido = 1;
  assert(abrirAmigoDePessoas());
  voltarAmigoDePessoas();
  assert(tela == TELA_PERFIL && pessoas && !painel && retornos == 2);
  pedido = painel = 1;
  assert(abrirAmigoDePessoas());
  perfil++; // um novo dono no mesmo slot nunca retoma a ficha ou busca anterior
  voltarAmigoDePessoas();
  assert(!pessoas && !painel && retornos == 2);
  infantil = pedido = pessoas = 1;
  assert(abrirAmigoDePessoas());
  assert(!pessoas && tela == TELA_PERFIL);
}

static void testarVisita(void) {
  for (int folha = 0; folha < 2; folha++) {   // o botao da ilha e o da folha
    int antes = visitas;
    tela = TELA_HOME; spot = 1;
    if (folha) avisoFolha = 1; else avisoIlha = 3;
    rotaDigitar();
    assert(visitas == antes + 1 && visitaDono == CELB_SPOT && !strcmp(visitaTitulo, "Buscar"));
    tela = TELA_BUSCA; spot = 0;
    if (folha) avisoFolha = 1; else avisoIlha = 3;
    rotaDigitar();
    assert(visitas == antes + 2 && visitaDono == CELB_BUSCA && !strcmp(visitaTitulo, "Buscar filmes e séries"));
    tela = TELA_HOME;
    if (folha) avisoFolha = 1; else avisoIlha = 3;
    rotaDigitar();
    assert(visitas == antes + 2);
  }
  rotaDigitar();
  assert(visitas == 4 && !tecladoSpot && !tecladoBusca);
}

int main(void) {
  testarVisita();
  testarGrupo();
  testarCelulares();
  testarEpisodio();
  testarSuperficies();
  testarPessoas();
  puts("f07_rotas_sociais: Grupo, Celulares, Perfil e troca de episódio OK");
  return 0;
}
