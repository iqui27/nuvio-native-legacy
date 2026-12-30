// Run the real auto-next completion consumer without SDL, network or a TV.
#include <assert.h>
#include <stdio.h>
#include <string.h>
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
static void desfazerAntecipada(const char *s) { antAberta = -1; }
static void video_definir_dv(int v) {}
static void video_definir_cabecalhos(const char *s) {}
static void video_definir_mp4(int v) {}
static int stream_e_mp4(const Stream *s) { return 1; }
static const char *player_id_canal(void) { return ""; }
static int ajustes_fonte_primeira(void) { return 0; }
static int addons_busca_parcial(void) { return 0; }
// A validade real da sessão e a publicação de cabeçalhos têm cobertura em
// fontesmortas_orcamento. Aqui controlamos o veredito no último passo do Next.
static int temRespostaVOD, fonteRespostaOrigem, sessaoAtual, validarChamadas;
static int validarOrigemVOD(int origem) {
  validarChamadas++;
  return origem == sessaoAtual;
}
static void marco(const char *s) {}
static int debrid_recusa(char *s, unsigned n) { return 0; }
static int player_aberto(void) { return 1; }
static int player_mini_ativo(void) { return 0; }
static int player_quer_sair(void) { return 0; }
static int stream_n(void) { return 3; }
static void stream_definir_atual(int i) {}
static void stream_definir_atual_automatico(int i) {}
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
static void fontefalha_marcar_aberta(int s) {}
static int fontefalha_tentativas(int s) { return 1; }
static int fontefalha_teto(int s) { return 3; }
static unsigned SDL_GetTicks(void) { return 100; }
static void player_definir_tentativa(int n, int max) {}
static int stream_atual(void) { return 1; }
static int stream_proxima_vod(int i) { return -1; }
static int pedirProximaFonteVOD(int i, int motivo) { return 0; }
static Uint32 inicioPrazoFonte(void) { return SDL_GetTicks(); }
static int abrirFolhaManualSeNextFalhou(int manual) { assert(!manual); return 0; }
static int stream_regra_bloqueou(void) { return 0; }
static void limparFonteVOD(void) { fonteVODAutomatica = 0; }
static void nomeParaFolha(void) {}
static void stream_folha_abrir(void) { sheet++; }
static const char *erroSemFonte(void) { message++; return dicaEsperada; }
static int juntos_precarregando(void) { return 0; }
#include "consumer.c"
int main(void) {
  // Mesmo em caso de falha, uma consulta vencida não abre a seleção nem
  // substitui o contexto do episódio que está em primeiro plano.
  contexto = player_linha_episodio();
  temRespostaVOD = 1; fonteRespostaOrigem = 1; sessaoAtual = 2;
  for (int i = 0; i < 2; i++) {
    aguardandoFonte = 2; fonteEscolhida = i ? -1 : 2;
    consume();
    assert(!aguardandoFonte && !opened && !sheet && !message);
    assert(!fonteVODTentativas && contexto == player_linha_episodio());
  }
  assert(validarChamadas == 2);
  fonteRespostaOrigem = sessaoAtual;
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
  puts("PASS auto-next: resolved candidate starts; exhausted candidates open Sources with a message");
}
