// Run the real auto-next completion consumer without SDL, network or a TV.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/playmotivo.h"
static int folhasPlay;
static void player_inicio_folha(void) { folhasPlay++; }
// Os tons do aviso: o trecho extraido usa os de player.h, que nao cabe aqui.
enum { PLR_TOM_INFO = 0, PLR_TOM_LIMITE, PLR_TOM_NOVO, PLR_TOM_FALHA, PLR_TOM_FEITO };
typedef unsigned Uint32;
typedef struct { char *url, *rotulo, *cabecalhos; int dolbyVision; } Stream;
static Stream next = {"https://example.invalid/next.mp4", "next", "", 0};
static int aguardandoFonte, fonteEscolhida, antAberta = -1, fonteFalha;
static int fonteVODAutomatica, fonteVODTentativas, fonteVODDesde, autoEsperaN;
static int folhaParaTocar, canalFonteIdx, canalFonteDesde, opened, sheet, message;
static int fonteNextManualIdx = -1, stalkerRenovando, canalTentativas;
static Uint32 fonteManualDesde;
static const char *dicaEsperada, *contexto;
static const char *episodio = "T2:E4 · O encontro";
static const char *player_linha_episodio(void) { return episodio; }
#define VOD_FONTE_MAX_TENTATIVAS 3
static const Stream *stream_item(int i) { return i == 2 ? &next : NULL; }
static int fa_ja_tocando(int a, int b) { return a >= 0 && a == b; }
static int desfeitas;
static void desfazerAntecipada(const char *s) { desfeitas++; antAberta = -1; }
static void video_definir_dv(int v) {}
static void video_definir_cabecalhos(const char *s) {}
static void video_definir_mp4(int v) {}
static int stream_e_mp4(const Stream *s) { return 1; }
static const char *player_id_canal(void) { return ""; }
static int primeira;
static int ajustes_fonte_primeira(void) { return primeira; }
static int addons_busca_parcial(void) { return 0; }
// A validade real da sessão e a publicação de cabeçalhos têm cobertura em
// fontesmortas_orcamento. Aqui controlamos o veredito no último passo do Next.
typedef struct { int perfil; unsigned lista; } OrigemPedidoFonte;
static OrigemPedidoFonte fonteRespostaOrigem = {0, 3}, fonteParcialOrigem;
static int fonteParcial;
static int temRespostaVOD, sessaoAtual, validarChamadas;
static int atual = 1;
static int nv_perfil_sessao_atual(int perfil) { return perfil == sessaoAtual; }
static int nv_perfil_fonte_atual(int perfil) { return nv_perfil_sessao_atual(perfil); }
static unsigned stream_lista_geracao(void) { return 3; }
static OrigemPedidoFonte origemPedidoFonte(void) {
  return (OrigemPedidoFonte){sessaoAtual, stream_lista_geracao()};
}
static int validarOrigemVOD(OrigemPedidoFonte origem) {
  validarChamadas++;
  return nv_perfil_sessao_atual(origem.perfil) && origem.lista == stream_lista_geracao();
}
static void marco(const char *s) {}
static int debrid_recusa(char *s, unsigned n) { return 0; }
static int player_aberto(void) { return 1; }
static int player_mini_ativo(void) { return 0; }
static int player_quer_sair(void) { return 0; }
static int stream_n(void) { return 3; }
static int definidos, automaticos;
static void stream_definir_atual(int i) { definidos++; }
static void stream_definir_atual_automatico(int i) { automaticos++; }
// So resta outro corte: a decisao real esta em fontefalha_playback.
enum { OUTRO_CORTE_PERGUNTAR = 0, OUTRO_CORTE_AUTOMATICO, OUTRO_CORTE_MANUAL };
static unsigned fonteCurtaPedido = 1, fontePedidoGeracao = 2;
static int cabeCorte, corteAjuste, corteAvisos, perguntas, motivoPergunta, definidosNaConsulta;
static int cabeOutroCorte(void) { definidosNaConsulta = definidos; return cabeCorte; }
static int esperaCorte;
static int esperarOutroCorte(void) { if (esperaCorte) aguardandoFonte = 1; return esperaCorte; }
static int resolverOutroCorte(int motivo) { perguntas++; motivoPergunta = motivo; return 1; }
static int ajustes_outro_corte(void) { return corteAjuste; }
static int stream_troca_de_corte(int origem, int destino) { return cabeCorte; }
static void avisarOutroCorte(void) { corteAvisos++; }
static void player_inicio_conferencia(int pendente) {}
static const char *urlCanal(const Stream *s, char *dst, unsigned n) { return s->url; }
#define NV_MEDIA_URL_MAX 4096
static void player_definir_fonte(const char *s) { assert(s == next.url); opened++; }
static void definirFonteVOD(const char *s) { player_definir_fonte(s); }
static int debrid_sem_plano_novo(void) { return 0; }
static const char *debrid_sem_plano_frase(int v) { return ""; }
static const char *i18n(const char *s) { return s; }
static void player_toast_ex(const char *s, unsigned ms, const char *icon, int v) {}
static void stream_folha_contexto(const char *s) { assert(s); contexto = s; message++; }
static const char *aviso;
static void stream_folha_aviso(const char *s) { assert(s); aviso = s; }
static void fontefalha_marcar_aberta(int s) {}
static int fontefalha_tentativas(int s) { return 1; }
static int fontefalha_teto(int s) { return 3; }
static unsigned SDL_GetTicks(void) { return 100; }
static void player_definir_tentativa(int n, int max) {}
static int stream_atual(void) { return atual; }
static int stream_proxima_vod(int i) { return primeira ? 2 : -1; }
static int fonteEsgotadaMotivo, escaladas, motivoEscalado;
// Como o real: um pedido novo zera a causa guardada.
static int pedirProximaFonteVOD(int i, int motivo) {
  fonteEsgotadaMotivo = 0;
  return primeira;
}
static void senseEscalarErroVOD(int motivo) { escaladas++; motivoEscalado = motivo; }
static Uint32 inicioPrazoFonte(void) { return SDL_GetTicks(); }
static int abrirFolhaManualSeNextFalhou(int manual) { assert(!manual); return 0; }
static int regraBloqueou;
static int stream_regra_bloqueou(void) { return regraBloqueou; }
static void limparFonteVOD(void) { fonteVODAutomatica = 0; fonteEsgotadaMotivo = 0; }
static void nomeParaFolha(void) {}
static void stream_folha_abrir(void) { sheet++; }
static const char *erroSemFonte(void) { message++; return dicaEsperada; }
static int juntos_precarregando(void) { return 0; }
#include "consumer.c"
int main(void) {
  // Mesmo em caso de falha, uma consulta vencida não abre a seleção nem
  // substitui o contexto do episódio que está em primeiro plano.
  contexto = player_linha_episodio();
  temRespostaVOD = 1; fonteRespostaOrigem.perfil = 1; sessaoAtual = 2;
  for (int i = 0; i < 2; i++) {
    aguardandoFonte = 2; fonteEscolhida = i ? -1 : 2;
    consume();
    assert(!aguardandoFonte && !opened && !sheet && !message);
    assert(!fonteVODTentativas && contexto == player_linha_episodio());
  }
  assert(validarChamadas == 2);
  fonteRespostaOrigem.perfil = sessaoAtual;
  aguardandoFonte = 2; fonteEscolhida = 2; fonteVODTentativas = 2;
  consume();
  assert(opened == 1 && !aguardandoFonte && fonteVODAutomatica);
  assert(fonteVODTentativas == 3);
  assert(validarChamadas == 3);
  temRespostaVOD = 0;
  contexto = NULL;
  aguardandoFonte = 2; fonteEscolhida = -1;
  consume();
  assert(contexto && *contexto && validarChamadas == 3);
  assert(!aguardandoFonte && !fonteVODAutomatica);
  assert(sheet == 1 && folhaParaTocar && message && strstr(contexto, "recarregar"));
  dicaEsperada = "Tente novamente mais tarde";
  aguardandoFonte = 2; fonteEscolhida = -1;
  consume();
  assert(sheet == 2 && !strcmp(contexto, episodio) && opened == 1);
  // Em filme sem episódio a folha usa o título. A dica do erro fica no cartão.
  episodio = "";
  dicaEsperada = "Confira a conta ou a chave em Ajustes › Fontes e addons.";
  aguardandoFonte = 2; fonteEscolhida = -1;
  consume();
  assert(sheet == 3 && !contexto[0] && opened == 1);

  // Fila esgotada por uma falha real: a causa dela vence os palpites de
  // erroSemFonte, e o cartao abre uma vez so (quem abre a folha e o Sense).
  int mensagens = message;
  fonteEsgotadaMotivo = 2; aguardandoFonte = 2; fonteEscolhida = -1;
  consume();
  assert(escaladas == 1 && motivoEscalado == 2 && !fonteEsgotadaMotivo);
  assert(message == mensagens && sheet == 3 && !aguardandoFonte);
  // Sem causa guardada (pedido manual), segue como antes.
  aguardandoFonte = 2; fonteEscolhida = -1;
  consume();
  assert(escaladas == 1 && message > mensagens && sheet == 4);
  // "Primeira da lista" confere a seguinte: a causa acompanha o failover.
  primeira = 1; fonteVODTentativas = 0;
  fonteEsgotadaMotivo = 1; aguardandoFonte = 2; fonteEscolhida = -1;
  consume();
  assert(fonteEsgotadaMotivo == 1 && escaladas == 1 && sheet == 4);
  // A seguinte tocou: a causa velha nao chega a uma falha posterior.
  fonteEsgotadaMotivo = 1; aguardandoFonte = 2; fonteEscolhida = 2;
  consume();
  assert(!fonteEsgotadaMotivo && escaladas == 1 && opened == 2);
  opened = 1;
  primeira = 0; fonteVODTentativas = 0;
  puts("PASS auto-next: resolved candidate starts; exhausted candidates open Sources with a message");

  // As regras barraram a lista cheia (O27-7): folha com a frase, sem cartao.
  regraBloqueou = 1; folhaParaTocar = 0; fonteVODAutomatica = 1;
  int cartoes = message, folhas = sheet;
  aguardandoFonte = 2; fonteEscolhida = -1;
  consume();
  assert(sheet == folhas + 1 && folhaParaTocar && !fonteVODAutomatica && !aguardandoFonte);
  assert(message == cartoes && escaladas == 1);
  assert(aviso && !strcmp(aviso, "Suas regras de reprodução automática não aceitaram nenhuma fonte. Escolha uma."));
  regraBloqueou = 0; folhaParaTocar = 0;
  puts("PASS regras barram tudo: folha com a frase, sem cartao");

  // So resta outro corte: a pergunta vem antes das regras e do cartao, com o
  // indice da fonte que falhou ainda no lugar. Na primeira escolha nada falhou.
  regraBloqueou = 1; cabeCorte = 1; folhaParaTocar = 0;
  for (int curta = 0; curta < 2; curta++) {
    cartoes = message; folhas = sheet; perguntas = 0;
    int d = definidos;
    fonteVODAutomatica = !curta; fonteCurtaPedido = curta ? fontePedidoGeracao : 1;
    fonteEsgotadaMotivo = 2; aguardandoFonte = 2; fonteEscolhida = -1;
    consume();
    assert(perguntas == 1 && motivoPergunta == 2 && definidosNaConsulta == d && definidos == d);
    assert(sheet == folhas && message == cartoes && escaladas == 1 && !folhaParaTocar && !aguardandoFonte);
  }
  // Com add-ons por responder ela espera: sem pergunta, folha nem cartao.
  { int d = definidos;
    esperaCorte = fonteVODAutomatica = 1; perguntas = 0; aguardandoFonte = 2; fonteEscolhida = -1;
    consume();
    assert(aguardandoFonte == 1 && fonteVODAutomatica && definidos == d && !perguntas && sheet == folhas && message == cartoes);
    esperaCorte = aguardandoFonte = 0; }
  fonteCurtaPedido = 1; fonteVODAutomatica = 0; perguntas = fonteEsgotadaMotivo = 0;
  aguardandoFonte = 2; fonteEscolhida = -1;
  consume();
  assert(!perguntas && sheet == folhas + 1);
  regraBloqueou = folhaParaTocar = 0;
  // No automatico a troca de corte e dita na entrega.
  int abertas = opened;
  for (int a = OUTRO_CORTE_PERGUNTAR; a <= OUTRO_CORTE_AUTOMATICO; a++) {
    corteAjuste = a; fonteVODAutomatica = 1; aguardandoFonte = 2; fonteEscolhida = 2;
    consume();
    assert(corteAvisos == (a == OUTRO_CORTE_AUTOMATICO));
  }
  opened = abertas; cabeCorte = corteAjuste = 0;
  puts("PASS so resta outro corte: pergunta antes das regras, aviso na entrega");

  // Candidata ja aberta e pedido de outro dono: a abertura e desfeita antes de
  // sair, sem cobrar outra tentativa nem abrir a folha.
  int antes = message, folhasAntes = sheet;
  temRespostaVOD = 1; sessaoAtual++;
  antAberta = fonteEscolhida = aguardandoFonte = 2;
  fonteVODTentativas = 1;
  consume();
  assert(!aguardandoFonte && antAberta == -1 && desfeitas == 1);
  assert(opened == 1 && sheet == folhasAntes && message == antes && validarChamadas == 4);
  assert(fonteVODTentativas == 1);
  puts("PASS antecipada desfeita na troca de identidade");
}
