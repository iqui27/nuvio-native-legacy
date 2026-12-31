#include "posplay.h"
#include "travaui.h"
#include "intro.h"
#include "capmkv.h"
#include "proximo.h"
#include "fontecache.h"
#include "proximopreparo.h"
#include "perfisessao.h"
#include "jfid.h"
#include "idioma.h"
#include "idiomacod.h"
#include "catalogo.h"
#include "extras.h"
#include "posterprov.h"
#include "gfx.h"
#include "text.h"
#include "sinopse.h"
#include "tex_cache.h"
#include "layout.h"
#include "teclavoltar.h"
#include "anim.h"
#include "focovivo.h"
#include "ajustes.h"
#include "vistoep.h"
#include "detail.h"
#include "descoberta.h"
#include "video.h"
#include "vistoep.h"
#include "player.h"
#include "plrui.h"
#include "plracao.h"
#include "plrbotao.h"
#include "plrcurva.h"
#include "modal21.h"
#include "plrilha.h"
#include "velocidade.h"
#define NV_ESCALA_TELA   // o arquivo inteiro mede pela tela virtual (escala.h)
#include "escala.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#include "juntos.h"
#include "recomenda.h"
#include <stdio.h>

#define JUNTOS_PROXIMO_S 15
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>

// Contagem configuravel, 5 s de fabrica, desligada por padrao (#256).
// O web abre o painel de filme aos 90%; aqui, desde a 2.0.3, sem marcador e um
// tempo FIXO antes do fim (intro_fim_estimado_filme, intro.h).
// #470: a contagem comeca quando o cartao sobe, ainda durante os creditos.
// Guardas do #115 ("More like this aparece cedo demais — no comeco do
// filme"). Ver posplay_regra_filme.
#define PP_FILME_METADE   0.5     // nunca antes da metade da duracao
#define PP_DUR_ESTAVEL_S  8.0     // duracao parada ha tanto tempo, no minimo
// "Fim real" do arquivo para a cena pos-creditos: o pipeline para a uma fracao
// de segundo da duracao (video_pos nao chega exatamente nela), entao um >=
// exato nunca voltaria a abrir o cartao.
#define PP_FIM_TOL_S      1.5
// Ao voltar de "Ficar nos creditos", sempre ha tempo para mudar de ideia.
#define PP_RETORNO_MS     2000u

// Cartazes dos relacionados, no tamanho da grade de "Ver tudo".
#define PP_CARD_W  212.0f
#define PP_CARD_H  318.0f
#define PP_GAP      24.0f
#define PP_MAX       8    // quantos cartazes cabem na ilha de 1728 (182 + 30)
#define PP_PAD      32.0f
#define PP_ROTULO_H 44.0f
// Cartao do proximo episodio, no molde do de episodios.c (thumb 184x130),
// ampliado para a distancia de quem esta deitado no sofa.
#define PP_EP_W     980.0f
#define PP_EP_H     260.0f
#define PP_EP_PAD    18.0f
#define PP_EP_THUMB_W 320.0f
#define PP_EP_RAIO    24.0f
// PASSO entre linhas, nao vao: txt_bloco poe a linha i em y + i*leading.
#define PP_LD_SIN     28.0f

static int    visivel, serie, idx = -1, foco;
#ifdef NV_TOUCH_UI
static ToqueRolagem toquePP;
static float scrollPP;
static int toquePPRolar(const PonteiroRolagem *e) {
  return visivel && !serie && telefoneui_ativo() ? toquerol_evento(&toquePP, e) : 0;
}
#endif
// O titulo de `idx` (#190). O catalogo e refeito com o player aberto e a mesma
// posicao passa a ser de outro titulo: sem o id, o cartao A seguir mostrava o
// episodio de outra serie. Ver fixarTitulo.
static char   idTitulo[64];
// DURACAO ESTAVEL. O player passa o que tiver: a duracao do metadado, a
// reserva de 114 min e, assim que o pipeline responde, a dele — e no primeiro
// instante o pipeline pode informar uma duracao pequena e provisoria (o
// arquivo ainda chegando — hipotese do conserto de 10/09, nao medida aqui).
// Com uma duracao de 30 s, a metade e o fim do filme chegam aos 15 s, e a
// regra de 2 min da serie vale na hora. Decidir so depois de a duracao ficar
// PARADA por PP_DUR_ESTAVEL_S tira esse instante do jogo sem atrasar o fim de
// verdade.
static double durVista;
static double durEstavel;

// DISPENSADO GRUDA. Sem isto o Voltar fechava o painel e o quadro seguinte o
// reabria na hora, porque a condicao de aparecer (passar de 90% do filme)
// continua verdadeira ate o fim — foi o "nao da pra sair, quebra tudo" que o
// dono viu. So volta a valer quando a reproducao SAI da zona, ou quando o
// player abre outro titulo.
static int    dispensado;
static float  anim;
static PlrCurvaAnim curva;
static float  btnFocoA[2];
static float  escurecerFator = 1.0f;
static int    pausadoAval;
static Uint32 ultimoAgoraPP;
static Uint32 fecharRestaMs;
static Uint32 fecharEm;              // 0 = sem contagem
static Uint32 saldoCreditosMs;       // suspenso pelo foco, independente da avaliacao
static int    pedT, pedE, pedTitulo = -1;
static int    pedAutomatico, automaticoEntregue, recuou, aguardaBusca;
static int    proxT, proxE;          // proximo episodio, quando ha
static char   proxNome[120];
// Temporada0 e especial; quem distingue ausencia e o numero do episodio.
static int temProximo(void) { return serie && proxT >= 0 && proxE > 0; }
static int temPedidoEpisodio(void) { return pedT >= 0 && pedE > 0; }
static char   preEpisodio[64], preAlvo[64];
static int    preTentou;
static int    preVideoTentou, preVideoRenovou;
static FontecacheEscopo preEscopo;

static void cancelarPreparo(int apagar) {
  fontecache_cancelar_proximo();
  if (apagar && preAlvo[0])
    fontecache_vod_apagar(preAlvo, "series", "", &preEscopo);
}
// CENA POS-CREDITOS (TMDB 179430/179431 em CatItem.posCreditos). `aguardaCena`:
// ha cena e o arquivo ainda nao acabou — o cartao fica no ar mas NAO age (nem
// contagem, nem troca de titulo). `cenaPendente`: a pessoa escolheu continuar;
// o cartao volta inteiro no fim real. So a acao da UI espera: visto/progresso
// seguem no limiar de creditos (player.c, concluiuAgora).
static int    cenaPendente, cenaNoFim, aguardaCena;
// Cena pos-creditos dos TRECHOS (intro_cena_pos), por quadro; so para o log de mudanca.
static int    cenaIntro;
// Fim da cena (intro_cena_pos): antes do fim do arquivo quando uma previa
// marcada vem depois ("ED - Part C - Next time"); o cartao sobe ali.
static double cenaFim;

// SDL_GetTicks pode virar durante os creditos. Os prazos sao de ate 60 s.
static Uint32 restaContagem(Uint32 agora) {
  return fecharEm && (Sint32)(fecharEm - agora) > 0 ? fecharEm - agora : 0u;
}

static Uint32 prazoContagem(Uint32 agora, Uint32 saldo) {
  Uint32 prazo = agora + saldo;
  return prazo ? prazo : 1u;   // 0 quer dizer "sem contagem"
}

static void zerarContagem(void) {
  fecharEm = fecharRestaMs = saldoCreditosMs = 0;
}

static void pausarPorFoco(int pausar) {
  if (pausar && fecharEm) {
    Uint32 saldo = restaContagem(ultimoAgoraPP);
    saldoCreditosMs = saldo < PP_RETORNO_MS ? PP_RETORNO_MS : saldo;
    fecharEm = 0;
  } else if (!pausar && saldoCreditosMs) {
    fecharEm = prazoContagem(ultimoAgoraPP, saldoCreditosMs);
    saldoCreditosMs = 0;
  }
}

int posplay_visivel(void) { return visivel; }
// Give the card time at EOF, including a full configured autoplay countdown.
int posplay_aguarda_escolha(double eofSeg) {
  if (temPedidoEpisodio()) return 1;
  int emSala = juntos_no_player();
  if (emSala && !juntos_pode_controlar() && !dispensado)
    return eofSeg < (double)JUNTOS_PROXIMO_S + 2.0;
  if (dispensado && !visivel) return 0;
  double limite = 10.0;
  if (visivel && fecharEm) {
    int cont = emSala ? JUNTOS_PROXIMO_S : ajustes_proximo_contagem();
    // Quem voltou a Proximo no fim dos 10 s ainda ve o saldo inteiro.
    // Com foco em Ficar, fecharEm e zero e o EOF continua limitado a 10 s.
    if (serie && !emSala && layout_tv_ativo()) limite += cont + 1.0;
    else if (cont + 1.0 > limite) limite = cont + 1.0;
  }
  return eofSeg < limite;
}
// Decisao 10/12 (M9): tanto P5b (proximo episodio) quanto M9 (Mais como este)
// sao 100% overlay sobre o video em tela cheia 1920x1080 — zero recuo HW.
int posplay_sobre_video(void) { return visivel; }
int posplay_quer_play_pause(void) { return 1; }
int posplay_pausado_por_avaliacao(void) { return pausadoAval; }
void posplay_definir_escurecer(float fator) { escurecerFator = anim_clamp(fator, 0.0f, 1.0f); }
void posplay_pausar_por_avaliacao(int ativo) {
  int nv = ativo ? 1 : 0;
  if (nv == pausadoAval) return;
  pausadoAval = nv;
  if (pausadoAval) {
    escurecerFator = 0.55f;
    fecharRestaMs = restaContagem(ultimoAgoraPP);
  } else {
    escurecerFator = 1.0f;
    if (fecharRestaMs) {
      fecharEm = prazoContagem(ultimoAgoraPP, fecharRestaMs);
      fecharRestaMs = 0;
    }
  }
}

// SAIR DA TELA PRESERVANDO A ESCOLHA, e a diferenca com posplay_fechar e o
// issue #14 inteiro.
//
// posplay_fechar zera pedT/pedE/pedTitulo, e isso e certo no caso dele: o
// player abriu outro titulo e o pedido do anterior nao vale mais. Mas os
// tratadores de tecla ARMAVAM o pedido e chamavam posplay_fechar na linha
// seguinte, que apagava o pedido recem-armado. posplay_pediu_episodio nunca
// devolvia nada, e o OK do cartao de proximo episodio NUNCA funcionou, em
// nenhuma plataforma. A correcao de id do v1.0.10 (app.c, o `strcspn` no
// `ci->imdb` composto) fica a jusante deste portao: codigo certo que nunca
// rodava, o que explica o relato de que "o fix do 1.0.10 nao resolveu".
//
// `dispensado` vem junto e nao e detalhe. Sem ele a condicao de aparecer
// (janelaSerie) continua verdadeira e o painel volta no quadro seguinte —
// no video do relato o cartao nem sequer some depois do OK, que era este
// segundo defeito somado ao primeiro.
static void esconder(void) {
  automaticoEntregue = 0;
  cancelarPreparo(!temPedidoEpisodio());
  // O pedido Next consome no roteador antes de encerrar o player. Back/Down
  // descartam; uma escolha explicita de Next conserva o mesmo worker/token.
  if (!temPedidoEpisodio()) proximopreparo_cancelar();
  visivel = 0; zerarContagem(); dispensado = 1;   // o foco fica onde esta enquanto sai; abrir o zera
  pausadoAval = 0; escurecerFator = 1.0f;
}

void posplay_fechar(void) {
  // Uma lista JA completa continua disponivel ao buscarParaPlayer do proximo.
  // O fio em voo e cancelado sem esperar HTTP na UI; nunca publica depois daqui.
  cancelarPreparo(0);
  proximopreparo_cancelar();
  preTentou = 0; preEpisodio[0] = preAlvo[0] = 0;
  preVideoTentou = preVideoRenovou = 0;
  visivel = 0; zerarContagem(); foco = 0;
  pausadoAval = 0; escurecerFator = 1.0f;
  btnFocoA[0] = 1.0f; btnFocoA[1] = 0.0f;
  cenaPendente = cenaNoFim = aguardaCena = 0;
  durVista = 0.0; durEstavel = 0.0;   // titulo novo: a duracao comeca de novo
  pedT = pedE = 0; pedTitulo = -1;
  pedAutomatico = automaticoEntregue = recuou = aguardaBusca = 0;
  dispensado = 0;   // titulo novo: a dispensa do anterior nao vale mais
#ifdef NV_TOUCH_UI
  scrollPP = 0; memset(&toquePP, 0, sizeof toquePP);
#endif
}

// Outra coisa tomou a tela (a pergunta do outro corte, a folha de Fontes sem
// video): o cartao sai na hora, para a contagem e solta o pedido. Diferente de
// posplay_fechar, conserva o "Voltar" ja dado neste titulo. Zera o desenho
// aqui porque, recolhido, posplay_atualizar nao roda e ele ficaria parado.
void posplay_recolher(void) {
  if (temPedidoEpisodio()) dispensado = 0;   // o pedido nao foi atendido
  cancelarPreparo(0);
  proximopreparo_cancelar();
  preTentou = preVideoTentou = preVideoRenovou = 0;
  pedT = pedE = 0; pedTitulo = -1;
  pedAutomatico = automaticoEntregue = 0;
  visivel = 0; zerarContagem(); foco = 0;
  pausadoAval = 0; escurecerFator = 1.0f;
  anim = 0.0f; curva = (PlrCurvaAnim){0};
}
int posplay_na_tela(void) { return visivel || anim > 0.0f; }

static void cancelarAutomatico(void) {
  zerarContagem();
  if (pedAutomatico) {
    pedT = pedE = 0;
    pedAutomatico = 0;
    if (temProximo()) {
      visivel = 1;
      dispensado = 0;
    }
  }
}

// Busca explicita revoga tambem um Next que o roteador ja estava aguardando.
// O pulo automatico de creditos usa so aguardar_busca e conserva o buffer.
void posplay_busca_usuario(void) {
  cancelarAutomatico();
  if (automaticoEntregue && temProximo()) {
    visivel = 1;
    dispensado = 0;
  }
  automaticoEntregue = 0;
  cancelarPreparo(0);
  proximopreparo_cancelar();
  preTentou = preVideoTentou = preVideoRenovou = 0;
  aguardaBusca = 1;
}

void posplay_troca_manual(void) {
  cancelarPreparo(0);
  pedT = pedE = 0;
  pedAutomatico = automaticoEntregue = 0;
  visivel = 0; zerarContagem(); foco = 0; dispensado = 1;
  // Nao chamar proximopreparo_cancelar: consumir/adotar vem antes de fechar
  // o player. Um pedido de Anterior cancela o alvo diferente no roteador.
}

// Recuar e pedir para ficar neste episodio. O cartao continua servindo ao OK,
// mas a contagem nao volta enquanto a pessoa ainda esta na mesma janela.
void posplay_recuar(void) {
  cancelarAutomatico();
  cancelarPreparo(0);
  proximopreparo_cancelar();
  recuou = 1;
}

// A posicao da barra pode mostrar o destino antes de o seek chegar ao motor.
// Enquanto o player espera progresso real, Next continua sendo uma escolha.
void posplay_aguardar_busca(int aguardar) {
  aguardaBusca = aguardar != 0;
  if (aguardaBusca) cancelarAutomatico();
}

int posplay_pediu_episodio(int *t, int *e) {
  if (!temPedidoEpisodio()) return 0;
  if (t) *t = pedT;
  if (e) *e = pedE;
  pedT = pedE = 0;
  automaticoEntregue = pedAutomatico;
  pedAutomatico = 0;
  return 1;
}
int posplay_pediu_titulo(void) { int v = pedTitulo; pedTitulo = -1; return v; }

// Abertura A PEDIDO, pelo botao do player. Existe porque dispensar passou a
// grudar: sem uma porta de volta, quem apertasse Voltar uma vez nao veria mais
// os relacionados naquele filme. Limpa a dispensa de proposito — o pedido
// explicito vale mais que a recusa anterior.
// O indice que o player manda e o CORRENTE (idxAtual); guarda-se junto o id,
// para o desenho conferir (cat_indice_vivo) se uma troca de bloco caiu entre
// a atualizacao e ele.
static void fixarTitulo(int idxCatalogo) {
  const CatItem *ci = cat_item(idxCatalogo);
  idx = idxCatalogo;
  snprintf(idTitulo, sizeof idTitulo, "%s", ci ? ci->imdb : "");
}

int posplay_indice(void) { return cat_indice_vivo(idx, idTitulo); }

int posplay_abrir_relacionados(int idxCatalogo) {
  if (extras_n_relacionados() <= 0) return 0;
  fixarTitulo(idxCatalogo);
  serie = 0;
  foco = 0;
  zerarContagem();
  dispensado = 0;
  visivel = 1;
  return 1;
}

// O episodio SEGUINTE ao que esta tocando, na lista unica (ja ordenada por
// temporada e episodio). Devolve 0 quando o que toca e o ultimo.
// 2.0.3: a regra e prox_indice_seguinte, a MESMA de player_proximo_episodio
// (que abre a janela). Era "o indice seguinte ao do episodio tocando": com o
// episodio repetido na lista oferecia ele mesmo, e com o episodio fora da lista
// nao oferecia nada enquanto a janela ja estava aberta (e a legenda, subida).
static int acharProximo(int idxItem, int t, int e) {
  int n, i;
  const CatEp *base = cat_episodios(idxItem, &n), *px;
  if (!base) return 0;
  i = prox_indice_seguinte(base, n, t, e);
  px = i >= 0 ? base + i : NULL;
  if (!px) return 0;
  proxT = px->temporada; proxE = px->episodio;
  snprintf(proxNome, sizeof proxNome, "%s", px->nome);
  return 1;
}

// So o gatilho e novo: identidade pelo catalogo, janela pelo player, consulta
// e fio pelo fontecache. Tudo que le catalogo/conta/perfil fica no fio da UI.
static void prepararProximo(int ehSerie, double resta) {
  FontecacheEscopo escopo;
  const CatEp *base, *px;
  const CatItem *ci = cat_item(idx);
  long long quando;
  int t = 0, e = 0, n, proximo;
  proximopreparo_passo(preEpisodio);
  if (!ehSerie || !ci || jfid_e(ci->imdb)) {
    proximopreparo_cancelar(); return;
  }
  int video = ajustes_fonte_precarregar() && !ajustes_fonte_manual();
  // passo ja descartou o trabalho nativo desativado. Nao invalidar outra
  // vez um Next que acabou de migrar para a busca normal por troca de rede.
  if (!ajustes_fonte_preparar() && !video) {
    if (preTentou || preVideoTentou) cancelarPreparo(1);
    return;
  }
  int iniciou = preTentou || preVideoTentou;
  if (iniciou) addons_capturar_escopo(&escopo);
  if (iniciou &&
      (escopo.geracao != preEscopo.geracao || escopo.addons != preEscopo.addons ||
       escopo.perfil != preEscopo.perfil || !nv_perfil_fonte_mesma(escopo.sessao, preEscopo.sessao) ||
       strcmp(escopo.conta, preEscopo.conta))) {
    cancelarPreparo(1);
    proximopreparo_cancelar();
    return;
  }
  // Uma renovacao, 10 s antes do cartao ou da contagem final. A contagem
  // pode terminar muito antes do fim do arquivo quando ha creditos longos.
  // O video ganha um minuto antes da janela para consultar os scrapers e
  // carregar amostras; o preparo antigo de metadados conserva os seus 10 s.
  if (dispensado || recuou || aguardaBusca || durEstavel < PP_DUR_ESTAVEL_S) return;
  if (!video && preTentou && fecharEm && ajustes_proximo_auto())
    resta = fmin(resta, restaContagem(ultimoAgoraPP) / 1000.0);
  // A lista vale 30 s. Com contagem longa, aguardar os 10 s finais para
  // que a unica renovacao tambem cubra a entrega ao roteador.
  int pertoDoFim = iniciou && resta <= (video ? ajustes_proximo_contagem() + 10.0 : 10.0);
  if ((video && preVideoRenovou) || (!video && (preTentou == 2 || (preTentou && !pertoDoFim)))) return;
  double janela = video && (!preVideoTentou || pertoDoFim) ? 60.0 : 10.0;
  if (!player_janela_proximo(janela)) return;
#ifdef NV_ANDROID
  // Adiar sem marcar como tentado. O mesmo episodio pode recuperar a
  // margem antes dos creditos, sem precisar de mais um toque.
  if (!proximopreparo_tem_margem()) return;
#endif
  if (!iniciou) addons_capturar_escopo(&escopo);
  player_episodio_atual(&t, &e);
  if (t < 0 || e <= 0) return;
  base = cat_episodios(idx, &n);
  proximo = prox_indice_seguinte(base, n, t, e);
  px = proximo >= 0 ? base + proximo : NULL;
  if (!px) return;
  quando = prox_episodio_data_ms(px);
  // Desconhecido nao prova que ja estreou: nao gasta rede especulativa.
  if (quando == PROX_SEM_DATA || quando > (long long)time(NULL) * 1000) return;
  if (!cat_id_stream(idx, px->temporada, px->episodio, preAlvo, sizeof preAlvo) ||
      jfid_e(preAlvo)) return;
  preEscopo = escopo;
  if (video) {
    // O novo toggle nao depende de preparar as fontes na pagina de titulo.
    // Usa lista/resolvedor proprios, sem substituir streams do episodio atual.
    if (!preVideoTentou) {
      preVideoTentou = 1;
      proximopreparo_agendar(idx, px->temporada, px->episodio,
                             preEpisodio, preAlvo, &preEscopo);
    } else {
      if (proximopreparo_renovar(preEpisodio, preAlvo)) preVideoRenovou = 1;
    }
    return;
  }
  if (preTentou) {
    Stream *l = NULL;
    Uint32 idade = 0;
    int n;
    int acerto = fontecache_vod_pegar(preAlvo, "series", "", &preEscopo, &l, &n, &idade);
    free(l);
    if (acerto == FC_ACERTO && idade + fmax(resta, 0.0) * 1000 < FONTECACHE_VOD_VALIDADE_MS) {
      preTentou = 2;
      return;
    }
  }
  if (fontecache_precarregar_proximo(preAlvo, &preEscopo)) preTentou++;
}

// Marcador de creditos que o FILME aceita. Ver posplay_regra_filme.
// 2.0.3: a parte final do FILME e a de intro_creditos_janela_filme (12%,
// 5-15 min), a mesma do botao de pular creditos; era o ultimo quarto.
static int credAceito(double durSeg, double cred) {
  return cred > 1.0 && cred < durSeg &&
         (durSeg - cred <= intro_creditos_janela_filme(durSeg) || intro_creditos_aceito(cred));
}

// A REGRA DO FILME, sem estado (o teste chama direto).
//
// #115, Owlphibia29: "More like this aparece cedo demais — no comeco do
// filme". A estimativa sem marcador ja nao subia no segundo zero (teto de
// metade da janela, 10/09), mas o MARCADOR passava sem conferencia nenhuma:
// `posSeg >= creditos` bastava. E os dois marcadores podem apontar para o
// comeco do filme:
//   - capitulo do Matroska: mkv_creditos_nomeados casava o PRIMEIRO nome com
//     "credit", e "Opening Credits" aos 90 s e capitulo comum em remux;
//   - TheIntroDB: dado de terceiro, e intro_creditos_seg devolvia o PRIMEIRO
//     trecho de creditos (um filme pode ter o de abertura e o final).
// Com qualquer um dos dois, o painel subia aos 90 s de filme. O cartao de
// proximo episodio tinha sanidade para isso desde o #34 (credJanela, no
// player.c); o de filme nunca teve.
//
// Agora, em ordem:
//   1. NUNCA ANTES DA METADE da duracao — vale para marcador e estimativa.
//   2. Marcador so vale no ULTIMO QUARTO (mesma regra que video_creditos ja
//      usa para o capitulo sem nome). Fora disso e recusado e cai na
//      estimativa, em vez de calar o painel para sempre.
//   3. Marcador aceito manda, e so ele (antes dele, a estimativa nao sobe).
//   4. Sem marcador, a estimativa proporcional de sempre.
int posplay_regra_filme(double posSeg, double durSeg, double creditosSeg) {
  double janela, resta;
  if (durSeg <= 1.0) return 0;
  if (posSeg < durSeg * PP_FILME_METADE) return 0;
  if (credAceito(durSeg, creditosSeg)) return posSeg >= creditosSeg;
  // FILME SEM MARCADOR (MP4 nao tem capitulo; o TheIntroDB nao tem todo
  // filme): tempo FIXO antes do fim, intro_fim_estimado_filme — 3 min, 90 s
  // em filme de menos de 1 h, nada abaixo de 10 min. Decisao do dono em
  // 07/10/2026: nada de porcentagem (era 4,5% da duracao, entre 150 e 330 s).
  janela = intro_fim_estimado_filme(durSeg);
  if (janela <= 0.0) return 0;
  resta = durSeg - posSeg;
  return resta > 0.0 && resta <= janela;
}

// A CONTAGEM DO PROXIMO EPISODIO, sem estado (o teste chama direto). Devolve o
// novo `fecharEm` (0 = sem contagem). Regra (#470):
//   - autoplay desligado: nunca conta, o cartao espera a pessoa;
//   - ja contando: mantem o instante (cancelar e esconder o cartao, que zera);
//   - cartao apareceu: arma contagemSeg agora, limitada ao que resta.
// `restaReal` e o que falta do episodio em segundos de relogio.
Uint32 posplay_contagem(Uint32 agora, Uint32 fecharEm, double restaReal, int autoplay, int contagemSeg) {
  if (!autoplay) return 0;
  if (fecharEm) return fecharEm;
  if (contagemSeg < 1) contagemSeg = 1;
  if (contagemSeg > 60) contagemSeg = 60;
  if (restaReal <= (double)contagemSeg) {
    if (restaReal < 0.0) restaReal = 0.0;
    return prazoContagem(agora, (Uint32)(restaReal * 1000.0));
  }
  return prazoContagem(agora, (Uint32)contagemSeg * 1000u);
}

void posplay_atualizar(float dt, Uint32 agora, double posSeg, double durSeg,
                       int ehSerie, int idxCatalogo, int janelaSerie) {
  int deveAparecer = 0;
  // DUAS FONTES DE MARCADOR, nesta ordem e por este motivo: o capitulo do
  // Matroska vem do PROPRIO arquivo que esta tocando, entao ele descreve esta
  // copia; o TheIntroDB descreve o LANCAMENTO, e uma copia com abertura
  // diferente ou com anuncio na frente sai deslocada. Quando o arquivo diz,
  // ele ganha.
  //
  // O segundo cobre o caso que antes so tinha estimativa: filme em MP4, que nao
  // tem capitulo nenhum para ler.
  // Capitulo que se chama creditos > fontes (IntroDB, casadas com capitulo) >
  // "ultimo capitulo" (palpite sobre capitulos sem nome, 2.0.3).
  double creditosSeg = video_creditos_nomeado();
  if (creditosSeg <= 1.0) creditosSeg = intro_creditos_seg();
  if (creditosSeg <= 1.0) creditosSeg = video_creditos();
  ultimoAgoraPP = agora;
  { int red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
    // M8: o cartao entra em 320 ms expo-out e sai em 180 ms ease-in.
    anim = passoCurvaAnim(&curva, anim, visivel, PLR_CURVA_ABRE_MS, PLR_CURVA_FECHA_MS, dt, red);
    for (int bi = 0; bi < 2; bi++) {
      if (!visivel && anim > 0.0f) break;   // saindo, o botao vai como estava
      float ba = (visivel && !pausadoAval && foco == bi) ? 1.0f : 0.0f;
      btnFocoA[bi] = red ? ba : anim_mola(btnFocoA[bi], ba, dt,
                                          ba > btnFocoA[bi] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    } }
  // A CADA QUADRO, e nao so na abertura do painel (#190): com o cartao no ar o
  // `idx` guardado envelhecia junto com o catalogo.
  { char episodio[64] = "";
    int t = 0, e = 0;
    player_episodio_atual(&t, &e);
    if (ehSerie && t >= 0 && e > 0)
      cat_id_stream(idxCatalogo, t, e, episodio, sizeof episodio);
    if (preEpisodio[0] && strcmp(preEpisodio, episodio)) {
      cancelarPreparo(1);
      posplay_fechar();
    }
    snprintf(preEpisodio, sizeof preEpisodio, "%s", episodio);
  }
  fixarTitulo(idxCatalogo);
  if (durSeg - durVista > 2.0 || durVista - durSeg > 2.0) {
    durVista = durSeg;
    durEstavel = 0.0;
  } else {
    durEstavel += dt;
  }
  prepararProximo(ehSerie, vel_tempo_real(durSeg - posSeg, player_velocidade_efetiva()));
  if (durSeg <= 1.0) return;

  if (ehSerie && !janelaSerie && !aguardaBusca && recuou) {
    recuou = 0;
    preVideoTentou = preVideoRenovou = 0;
  }

  // CENA DEPOIS DOS CREDITOS (feat/mkv-chapter-segments, D12/D13): com cena
  // marcada ou deduzida pelos trechos (intro_cena_pos), nem o cartao do proximo
  // episodio nem o "Mais como este" sobem nos creditos ou na cena — so quando o
  // arquivo acaba (PP_FIM_TOL_S antes do fim, para o EOF achar o cartao no ar).
  { double ci0 = 0, cf0 = 0; int cex = 0;
    int cena = intro_cena_pos(durSeg, &ci0, &cf0, &cex);
    cenaFim = cena ? cf0 : 0.0;
    if (cena != cenaIntro) {
      cenaIntro = cena;
      if (cena) printf("[posplay] cena pos-creditos %.0f-%.0fs (%s): cartao so no fim do arquivo\n",
                       ci0, cf0, cex ? "marcada" : "deduzida");
      else printf("[posplay] sem cena pos-creditos: cartao pela regra de sempre\n");
      fflush(stdout);
    } }

  if (cenaIntro) {
    // Depois da cena: no fim do arquivo, ou ja na previa que a segue.
    int depois = durSeg - posSeg <= PP_FIM_TOL_S ||
                 (cenaFim > 1.0 && cenaFim < durSeg - PP_FIM_TOL_S && posSeg >= cenaFim);
    deveAparecer = durEstavel >= PP_DUR_ESTAVEL_S && depois && (!ehSerie || janelaSerie);
  } else if (ehSerie) {
    // A JANELA quem decide e o player: ele e o unico que sabe se os creditos
    // comecaram (intro_ativo/INTRO_CREDITOS) alem dos dois minutos finais. Era
    // a mesma condicao que a caixa antiga de "Próximo episódio" usava, e passar
    // a usa-la aqui foi o que permitiu apagar aquela caixa — havia DUAS
    // interfaces de proximo episodio na mesma tela, uma feia e uma nova.
    //
    // A contagem comeca com o cartao se autoplay estiver ligado.
    deveAparecer = janelaSerie && durEstavel >= PP_DUR_ESTAVEL_S;
  } else {
    // FILME: a regra inteira mora em posplay_regra_filme, logo acima, que o
    // teste chama sem player nem rede. Aqui entra so a DURACAO ESTAVEL — ver
    // durEstavel. Um cat_item so: entre duas chamadas a troca do catalogo pode
    // publicar n = 0 e a segunda dar NULL.
    const CatItem *ciPos = cat_item(idx);
    deveAparecer = durEstavel >= PP_DUR_ESTAVEL_S &&
                   (posplay_regra_filme(posSeg, durSeg, creditosSeg) ||
                    (ciPos && ciPos->posCreditos && durSeg - posSeg <= PP_FIM_TOL_S));
  }

  // Saiu da zona (o dono voltou o filme): a dispensa perde a validade e o
  // painel pode subir de novo quando ele chegar ao fim outra vez.
  if (!deveAparecer) dispensado = 0;
  { const CatItem *ci = cat_item(idx);
    int antes = aguardaCena;
    cenaNoFim = ci && ci->posCreditos && durSeg - posSeg <= PP_FIM_TOL_S;
    aguardaCena = ci && ci->posCreditos && !cenaNoFim;
    // Durante a cena a acao da direita e Proximo. Nao herdar Ficar ao terminar.
    if (visivel && serie && antes != aguardaCena && layout_tv_ativo()) foco = 0;
    if (cenaNoFim && cenaPendente) { cenaPendente = 0; dispensado = 0; }
  }

  if (deveAparecer && !visivel && !dispensado) {
    if (!ehSerie)
      printf("[posplay] relacionados em %.0fs de %.0fs (%s)\n", posSeg, durSeg,
             credAceito(durSeg, creditosSeg) ? "marcador de creditos"
             : creditosSeg > 1.0 ? "estimativa, marcador recusado"
             : "estimativa, sem marcador");
    serie = ehSerie;
    foco = 0;
    proxT = proxE = 0; proxNome[0] = 0;
    if (serie) {
      int t = 0, e = 0;
      const CatItem *ci = cat_item(idx);
      // QUAL EPISODIO ESTA TOCANDO: pergunta ao PLAYER, e nao ao item do
      // catalogo.
      //
      // MEDIDO NA TV, e so por isso encontrado: tocando Silo T2E8, o painel
      // ofereceu T2E7 e o log confirmou ("automatico (verificado): Silo S02
      // E07"). O item ainda apontava para T2E6 — foi por ele que a serie
      // entrou, pela fileira "Continuar assistindo" — e nada o move quando a
      // reproducao comeca pelo botao da pagina de titulo. "O proximo de E6" e
      // E7, e era literalmente isso que o codigo pedia.
      //
      // epT/epE do player sao a unica fonte que acompanha a reproducao de
      // verdade: player_definir_episodio os escreve em todo caminho que abre
      // um episodio. O item continua valendo de reserva para o caso de o
      // player nao ter episodio nenhum (idx trocado, dado incompleto).
      player_episodio_atual(&t, &e);
      if (!(t >= 0 && e > 0) && ci) { t = ci->temporada; e = ci->episodio; }
      // TRAVA DE SERIE: o proximo esta alem do limite (quem esta a frente
      // espera os outros)? O cartao nao oferece; na volta do player a ilha
      // diz "Voce alcancou Jerry. O T1E5 espera por voces." (travaui.c).
      if (t >= 0 && e > 0 && acharProximo(idx, t, e) && ci &&
          travaui_proximo_segura(ci->imdb, idx, proxT, proxE)) {
        printf("[posplay] proximo T%dE%d segurado pela trava de serie\n", proxT, proxE);
        proxT = proxE = 0;
        dispensado = 1;          // uma vez por chegada a zona, nao por quadro
      } else
      if (t >= 0 && e > 0 && acharProximo(idx, t, e)) {
        zerarContagem();         // arma neste quadro, depois de abrir o cartao
        visivel = 1;
      }
      // Sem proximo episodio (fim da serie): nao aparece nada. Mostrar um
      // painel vazio no ultimo episodio seria pior que nao mostrar.
    } else if (extras_n_relacionados() > 0) {
      zerarContagem();           // filme nao tem contagem: o dono escolhe
      visivel = 1;
    }
  }

  int emSala = juntos_no_player();
  // Arma ao abrir o cartao. Desligado, espera OK.
  // Recuo, busca pendente e Folha P5c aberta suspendem a contagem regressiva.
  if (pausadoAval) {
    if (!fecharRestaMs) fecharRestaMs = restaContagem(agora);
    if (fecharRestaMs) fecharEm = prazoContagem(agora, fecharRestaMs);
  } else if (visivel && serie && janelaSerie && !recuou && !aguardaBusca) {
    // #202: a 1,5x os segundos do arquivo passam mais depressa que os do relogio.
    double resta = vel_tempo_real(durSeg - posSeg, player_velocidade_efetiva());
    if (aguardaCena) zerarContagem();
    else if (emSala) {
      // A sala usa o relogio comum. O foco local nao altera a barreira.
      saldoCreditosMs = 0;
      fecharEm = juntos_pode_controlar() ? posplay_contagem(agora, fecharEm, resta, 1, JUNTOS_PROXIMO_S) : 0;
    } else if (!ajustes_proximo_auto()) zerarContagem();
    else {
      if (!saldoCreditosMs)
        fecharEm = posplay_contagem(agora, fecharEm, resta, 1, ajustes_proximo_contagem());
      pausarPorFoco(foco == 1 && layout_tv_ativo());
    }
  }

  // A contagem so vale para o proximo episodio (e fica congelada sob P5c).
  if (visivel && !pausadoAval && fecharEm && !restaContagem(agora)) {
    if (!emSala || juntos_pode_controlar()) {
      pedT = proxT; pedE = proxE;
      pedAutomatico = 1;
      esconder();
    } else fecharEm = 0;
  }
}

static int ehTeclaPlayPause(SDL_Keycode k) {
  return k == SDLK_SPACE || k == SDLK_PAUSE || k == SDLK_AUDIOPLAY || k == SDLK_p;
}

// Tecla e ponteiro registram a escolha antes do proximo quadro. Assim ate
// uma seta recebida no ultimo instante ganha do disparo automatico.
static void focarProximoBtn(int i) {
  if (!visivel || !serie || aguardaCena || pausadoAval || i < 0 || i > 1 || foco == i) return;
  foco = i;
  if (layout_tv_ativo() && !juntos_no_player()) pausarPorFoco(i == 1);
}

int posplay_evento(const SDL_Event *e) {
  int k;
  if (!visivel || pausadoAval || e->type != SDL_KEYDOWN) return 0;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toquerol_limpar(&toquePP);
#endif
  k = e->key.keysym.sym;
  // M8: Play/Pause/Espaco segue sempre para o player pausar/retomar o video.
  if (ehTeclaPlayPause(k)) return 0;
  if (e->key.repeat && layout_tv_ativo() &&
      (k == SDLK_RETURN || k == SDLK_KP_ENTER)) return 1;
  if (nv_tecla_voltar(e)) {
    if (layout_tv_ativo() && e->key.repeat) return 1;
    // Dispensar CANCELA a contagem e deixa o video terminar em paz. E GRUDA:
    // fechar sem marcar fazia o painel voltar no quadro seguinte. E esconder,
    // e nao posplay_fechar, justamente porque a marca tem de sobreviver — o
    // par "fechar; marcar de novo" que estava aqui era o mesmo tropeco que
    // apagava o pedido do OK logo abaixo.
    esconder();
    return 1;
  }
  // BAIXO tira o painel do caminho E devolve os controles. Pedido do dono: com
  // o painel no ar ele quer poder descer para a barra de tempo sem perder a
  // reproducao. Voltar apenas dispensa; BAIXO dispensa e mostra o player.
  if (k == SDLK_DOWN) {
    esconder();
    return 2;
  }
  if (serie && (!aguardaCena || temProximo()) && (k == SDLK_RIGHT || k == SDLK_LEFT)) {
    int alvo = k == SDLK_RIGHT;
    if (foco == alvo) return layout_tv_ativo();  // na ponta, nao buscar no video
    if (aguardaCena) foco = alvo;
    else focarProximoBtn(alvo);
    return 1;
  }
  // Cena pos-creditos (serie ou filme): OK = continuar assistindo, sem trocar
  // de titulo. O cartao inteiro volta no fim real do arquivo.
  // Serie com proximo: um segundo botao leva ao proximo episodio na mao.
  if (aguardaCena) {
    int temProx = temProximo();
    if (layout_tv_ativo() && (k == SDLK_LEFT || k == SDLK_RIGHT)) return 1;
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (temProx && foco == 1 && juntos_no_player() && !juntos_pode_controlar()) {
        juntos_ao_proximo("");
        return 1;
      }
      if (temProx && foco == 1) { player_aprender_creditos(); pedT = proxT; pedE = proxE; }
      else cenaPendente = 1;
      esconder(); return 1;
    }
    return 0;
  }
  if (serie) {
    // F11-27 (P5b): 2 botoes focaveis (<-/->): 0 = Proximo episodio, 1 = Ficar nos creditos.
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (foco == 1) { esconder(); return 1; }
      if (juntos_no_player() && !juntos_pode_controlar()) {
        juntos_ao_proximo("");
        return 1;
      }
      player_aprender_creditos(); pedT = proxT; pedE = proxE; pedAutomatico = 0; esconder(); return 1;
    }
    return 0;
  }
  { int n = extras_n_relacionados();
    if (n > PP_MAX) n = PP_MAX;
    if (k == SDLK_RIGHT && foco + 1 < n) { foco++; return 1; }
    if (k == SDLK_LEFT  && foco > 0)     { foco--; return 1; }
    if (layout_tv_ativo() && (k == SDLK_LEFT || k == SDLK_RIGHT)) return 1;
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      const char *id = extras_relacionado_imdb(foco);
      int alvo = id[0] ? cat_indice_por_imdb(id) : -1;
      if (alvo >= 0) { pedTitulo = alvo; esconder(); }
      // NAO ESTA NO CATALOGO LOCAL, que e o caso NORMAL: o relacionado vem do
      // Trakt/TMDB. Mesmo caminho do detalhe (detail.c, desc_pedir_titulo_semente):
      // "tmdb:<n>" (recomendacao do TMDB, sem imdb) abre pelo id do TMDB —
      // desc_pedir_titulo cortava no ':' e buscava o id "tmdb", o OK morria mudo.
      else if (!strncmp(id, "tmdb:", 5))
        { desc_pedir_titulo_semente("", atol(id + 5), "movie", extras_relacionado_titulo(foco),
                                    extras_relacionado_ano(foco), extras_relacionado_poster(foco));
          esconder(); }
      else if (id[0])
        { desc_pedir_titulo_semente(id, 0, "movie", extras_relacionado_titulo(foco),
                                    extras_relacionado_ano(foco), extras_relacionado_poster(foco));
          esconder(); }
      return 1;
    } }
  return 0;
}

// #177: a mesma regra da lista de episodios (#133). O proximo episodio e, por
// definicao, o que a pessoa ainda nao viu: fica desfocado enquanto o ajuste
// estiver ligado, salvo se o mapa afirma que ja foi visto (reassistindo).
int posplay_desfocar_thumb(int idxCatalogo, int temporada, int episodio) {
  const CatItem *ci;
  if (!ajustes_desfocar_nao_assistidos()) return 0;
  ci = cat_item(idxCatalogo);
  return !(ci && vistoep_estado(ci->imdb, temporada, episodio) == 1);
}

// P5b (z4a9K1): anel de 24 px, raio interno de 86%, a partir das 12 h.
static void anelContagem(float cx, float cy, float frac, float a) {
  GfxRect r = { cx - 12.0f, cy - 12.0f, 24.0f, 24.0f };
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  gfx_anel(r, 0.5f, 1.68f, 1, 1, 1, 0.16f * a);
  if (frac > 0.0f) gfx_arco(r, 1.68f, 1.0f - frac, frac, ar, ag, ab, a);
}

// Mesma ancora da folha. Ao ampliar a UI, a imagem cede espaco primeiro.
static GfxRect cartaoP5b(float largura, float altura) {
  float margem = MODAL21_FOLHA_MARGEM;
  float w = fminf(1120.0f, largura - 2.0f * margem);
  return (GfxRect){ largura - margem - w, fmaxf(16.0f, altura - 76.0f - 379.0f), w, 379.0f };
}

// GLASS UI (mockup de 03/10, "proximo" e "mais-como-este"): UMA ILHA. No filme
// o video recua para o topo (player.c) e a ilha fica embaixo dele; na serie o
// video segue em tela cheia e a ilha vai por cima (posplay_sobre_video, #249). Na serie, o
// cartao do proximo episodio sem o retangulo de acento que fingia contorno:
// still grande com "T1E4 · 56 min", "A seguir em 8 s" com o anel da
// contagem, nome, data e duracao, sinopse e "Comecar agora" (o que o OK faz);
// as dicas de Baixo/Voltar vao DENTRO da ilha (caiam em y~1046, overscan).
// No filme, os relacionados na margem de 96 (era 64), o cartaz focado sobe
// com escala e sombra (saiu o anel de 4 px) e o nome dele vai ao cabecalho.
// PONTEIRO (#99). O painel fica por cima dos controles do player (que param de
// registrar com ele no ar): um ANTEPARO na tela inteira absorve o clique no
// vazio — sem ele a camada do player ficaria sem alvos e qualquer clique
// viraria OK, comecando o proximo episodio sem querer. Hover segue o mesmo
// foco das setas, inclusive a pausa de Ficar. So o clique confirma.
static void ponteiroComecar(int a, int b) { (void)a; (void)b; }
static void ponteiroProximoBtn(int i, int b) { (void)b; focarProximoBtn(i); }
static void ponteiroCena(int i, int b) { (void)b; if (visivel && !pausadoAval && aguardaCena && temProximo()) foco = i; }
static void ponteiroCartaz(int i, int b) {
  int n = extras_n_relacionados();
  (void)b;
  if (n > PP_MAX) n = PP_MAX;
  if (!visivel || serie || i < 0 || i >= n || foco == i) return;
  foco = i;
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toquePP);
#endif
}
int posplay_teste_foco(void) { return foco; }

static void materialCartaoP5b(GfxRect r, float a) {
  float raioPx = (float)NV_R_ISLAND;
  float raio = raioPx / (r.h > 1.0f ? r.h : 1.0f);
  if (ajustes_vidro()) {
    plrui_material_video(r, raioPx, a);
  } else {
    gfx_sombra_sob((GfxRect){ r.x - 16.0f, r.y - 4.0f, r.w + 32.0f, r.h + 30.0f }, 1.0f, 0, 0.5f,
                   0, 0, 0, 0.45f * a, r, raioPx, a);
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_SOLID_SHEET_BG), a);
  }
}

// P5b da TV reserva o maior peso. O outro botao e seu alvo de ponteiro
// ficam no mesmo lugar durante toda a transicao de foco.
static float posplayBotaoP5b(float x, float y, const char *rotulo, const char *icone,
                              float foco, float a, float limite) {
  int tv = serie && layout_tv_ativo();
  float f = anim_clamp(foco, 0.0f, 1.0f);
  float w0 = fminf(limite, (float)txt_largura(TXT_CB_22B, rotulo) + 80.0f); // 22+22+10+texto+26
  float w1 = w0;
  float w = w0;
  GfxRect r = { x, y, w, PLR_ACAO_H };
  TxtLinha l0 = txt_linha_corta(TXT_CB_22B, rotulo, 255, 255, 255, 255, w0 - 54.0f);
  TxtLinha l1 = l0;
  float textoW = (float)l0.w;
  float tx = x + (w - textoW - 32.0f) * 0.5f;
  if (tv) {
    unsigned tinta = plr_botao_acetinado(r, f, a);
    gfx_icone((GfxRect){ tx, y + 17.0f, 22.0f, 22.0f }, icone, GFX_TOK_RGB(tinta), a);
    plrTextoMorfa(l0, l1, f, tx + 32.0f, y + 28.0f, GFX_TOK_RGB(tinta), a);
    return w;
  }
  float cr = plrTokMistura(NV_C_GLASS_FG, NV_C_GLASS_BG, f, 0), cg = plrTokMistura(NV_C_GLASS_FG, NV_C_GLASS_BG, f, 1),
        cb = plrTokMistura(NV_C_GLASS_FG, NV_C_GLASS_BG, f, 2);
  if (f > 0.005f) {
    gfx_rect((GfxRect){ r.x - 14.0f, r.y - 4.0f, r.w + 28.0f, r.h + 22.0f }, 0, GFX_SOMBRA,
             1.0f, 0.0f, 0.0f, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW), 0.50f * a * f);
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_AC_GRAFITE), a * f);
  }
  if (f < 0.995f) {
    float ra = a * (1.0f - f);
    gfx_anel(r, 0.5f, (float)NV_BORDER_FLOW00_HAIRLINE,
             GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * ra);
  }
  gfx_icone((GfxRect){ tx, y + 17.0f, 22.0f, 22.0f }, icone, cr, cg, cb, a);
  plrTextoMorfa(l0, l1, f, tx + 32.0f, y + 28.0f, cr, cg, cb, a);
  return w;
}

// "25 de fevereiro de 2022" -> "Fev 2022" (F11-27). O episodio so guarda a data
// por extenso no idioma da interface, entao o mes sai por comparacao com a
// propria desc_data_extenso; data que nao casa fica como veio. Uma conta por
// episodio, nao por quadro.
static const char *dataMesAno(const char *data) {
  static char ultima[40], curta[40];
  static int ultIdioma = -1;
  char ano[5] = "", iso[16], ext[40], mes[24];
  int nums[4], n = 0, m, i, idi = ajustes_idioma();
  const char *q;
  if (!data || !data[0]) return "";
  if (idi == ultIdioma && !strcmp(data, ultima)) return curta;
  ultIdioma = idi;
  snprintf(ultima, sizeof ultima, "%s", data);
  snprintf(curta, sizeof curta, "%s", data);
  for (q = data; *q; ) {
    size_t k = strspn(q, "0123456789");
    if (k == 4 && !ano[0]) { memcpy(ano, q, 4); ano[4] = 0; }
    else if (k && k <= 2 && n < 4) nums[n++] = atoi(q);
    q += k ? k : 1;
  }
  for (i = 0; ano[0] && i < n; i++) for (m = 1; m <= 12; m++) {
    snprintf(iso, sizeof iso, "%s-%02d-%02d", ano, m, nums[i]);
    desc_data_extenso(iso, ext, sizeof ext);
    if (strcmp(ext, data)) continue;
    { const char *mc = idioma_mes_curto(idi, m - 1);
      char ini[8] = "", mai[12] = "";
      size_t b = 1;
      while ((mc[b] & 0xC0) == 0x80 && b < 4) b++;
      memcpy(ini, mc, b); ini[b] = 0;
      idioma_maiusc_em(idi, mai, sizeof mai, ini);
      snprintf(mes, sizeof mes, "%s%s", mai, mc + b); }
    idioma_mes_ano(idi, mes, atoi(ano), curta, sizeof curta);
    return curta;
  }
  return curta;
}

// Na TV o anel so acompanha um prazo em curso. Texto e arco usam o
// mesmo relogio. O convidado sem controle espera pelo anfitriao.
static int cabecalhoP5b(char *cab, size_t n, Uint32 restaMs, int emSala, int podeCtrl, const JsMotor *jm) {
  if (aguardaCena) snprintf(cab, n, "%s", i18n("Cena pós-créditos"));
  else if (pausadoAval || saldoCreditosMs) snprintf(cab, n, "%s", i18n("A seguir · pausado"));
  else if (emSala && !podeCtrl) {
    const char *anfNome = "";
    if (jm && jm->temSala) {
      for (int j = 0; j < jm->sala.n; j++) if (jm->sala.m[j].anf) { anfNome = jm->sala.m[j].nome; break; }
    }
    snprintf(cab, n, i18n("Aguardando %s"), anfNome[0] ? anfNome : i18n("o anfitrião"));
  } else if (restaMs) {
    int segundos = (int)((restaMs + 999u) / 1000u);
    snprintf(cab, n, i18n(emSala ? "Próximo juntos em %d s" : "A seguir em %d s"), segundos);
    return 1;
  } else snprintf(cab, n, "%s", i18n("A seguir"));
  return !layout_tv_ativo();
}

static void posplay_desenharCorpo_(Uint32 agora, float baseY);
// Camada ampliada (escala.h): o corpo desenha na tela virtual.
void posplay_desenhar(Uint32 agora, float baseY) {
  ESCALA_INI();
  posplay_desenharCorpo_(agora, baseY);
  ESCALA_FIM();
}
static void posplay_desenharCorpo_(Uint32 agora, float baseY) {
  int red = anim_politica_reduzida || ajustes_animacoes_reduzidas();
  float a = anim, x = NV_ILHA_MARGEM_D;   // a margem do player (PLR_MARGEM)
  // A posicao acelera na saida; o veu e os cartoes apagam por igual, senao quase
  // tudo sumia nos dois ultimos quadros.
  if (!visivel && !red && curva.de > 0.0f) a = curva.de * (1.0f - curva.u);
  float cardA = a * escurecerFator;
  (void)baseY;
  if (a < 0.01f) return;
  if (visivel && !pausadoAval) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);   // anteparo
  { int i = cat_indice_vivo(idx, idTitulo);
    if (i < 0) return;
    idx = i; }

  // FILME COM CENA POS-CREDITOS: uma ilha so com o botao, sobre o video cheio.
  if (!serie && aguardaCena) {
    float sobe = red ? 0.0f : (1.0f - anim) * 20.0f;
    float cx = NV_TELA_W - NV_ILHA_MARGEM_D - 1180.0f;
    if (cx < 40.0f) cx = (NV_TELA_W - 1180.0f) * 0.5f;
    GfxRect ilha = { cx, NV_TELA_H - 252.0f + sobe, 1180.0f, 140.0f };
    float by = ilha.y + 40.0f, bw;
    plrVeuBase(NV_TELA_W, NV_TELA_H, 400.0f, 0.0f, 0.45f, 0.55f * cardA, 0.62f * cardA);
    materialCartaoP5b(ilha, cardA);
    bw = posplayBotaoP5b(ilha.x + 28.0f, by, "Cena pós-créditos — continuar assistindo", "pl_play-f", 1.0f, cardA, ilha.w - 56.0f);
    if (visivel && !pausadoAval && a > 0.99f && a < 1.01f)
      ponteiro_alvo(ilha.x + 28.0f, by, bw, 60.0f, ponteiroComecar, NULL, 0, 0);
    return;
  }

  if (serie) {
    const CatItem *ci = cat_item(idx);
    const CatEp *px = NULL;
    int i, n = cat_n_episodios(idx);
    float sobe = red ? 0.0f : (1.0f - anim) * 20.0f;
    GfxRect ilha = cartaoP5b(NV_TELA_W, NV_TELA_H), tr;
    float thumbW = fminf(448.0f, ilha.w - 672.0f);
    if (thumbW < 160.0f) thumbW = 0.0f;
    ilha.y += sobe;
    Uint32 restaMs = pausadoAval ? fecharRestaMs : restaContagem(agora);
    char cab[64], num[64], dur[32], titEp[200];
    for (i = 0; i < n; i++) {
      const CatEp *e = cat_episodio(idx, i);
      if (e && e->temporada == proxT && e->episodio == proxE) { px = e; break; }
    }
    // O VIDEO SEGUE EM TELA CHEIA atras do cartao (R8): veu de 560 px na base.
    plrVeuBase(NV_TELA_W, NV_TELA_H, 560.0f, 0.0f, 0.45f, 0.55f * cardA, 0.62f * cardA);
    materialCartaoP5b(ilha, cardA);
    tr = (GfxRect){ ilha.x + 48.0f, ilha.y + 48.0f, thumbW, thumbW * 9.0f / 16.0f };
    if (thumbW > 0.0f) {
      const char *arte = (px && px->thumb[0]) ? px->thumb : (ci ? ci->backdrop : "");
      GLuint t = arte[0] ? tex_obter_larg(arte, tr.w) : 0;
      gfx_cor(tr, (float)NV_R_CARD / tr.h, GFX_TOK_RGB(NV_C_GLASS_SOLID), cardA);
      // DESFOCAR NAO ASSISTIDOS (#177): o proximo e o que a pessoa nao viu.
      if (t && posplay_desfocar_thumb(idx, proxT, proxE))
        t = gfx_desfocado(t, arte);
      // Sem copia desfocada pronta, gfx_desfocado devolve 0 e fica o fundo.
      // A textura retornada ja esta desfocada: nunca a envie de novo ao cache.
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(arte);
        gfx_rect(tr, t, GFX_CARD, 0, 0, 0, (float)NV_R_CARD / tr.h, 0, 0, 0, cardA);
        gfx_tex_aspect_atual = 0.0f;
      } }
    dur[0] = 0;
    if (px) desc_duracao_txt(px->duracao, dur, sizeof dur);
    snprintf(num, sizeof num, layout_tv_ativo() ? i18n("T%d E%d") : "T%d:E%d", proxT, proxE);
    { float tx = tr.x + tr.w + (tr.w > 0.0f ? 32.0f : 0.0f), tw = ilha.x + ilha.w - 48.0f - tx, ty = tr.y;
      float by = ilha.y + ilha.h - 48.0f - 60.0f;
      float botoesW = ilha.x + ilha.w - 16.0f - tx;
      float limite = (botoesW - 12.0f) * 0.5f;
      float secundario = cardA * plrui_apoio(GFX_TOK_A(NV_C_GLASS_FG_66));
      int emSala = juntos_no_player(), podeCtrl = !emSala || juntos_pode_controlar();
      const JsMotor *jm = emSala ? juntos_motor() : NULL;
      int temMembros = emSala && jm && jm->temSala && jm->sala.n > 0;
      int anel = cabecalhoP5b(cab, sizeof cab, restaMs, emSala, podeCtrl, jm);
      float recuo = anel ? 34.0f : 0.0f;
      if (anel) {
        int denom = emSala ? JUNTOS_PROXIMO_S : ajustes_proximo_contagem();
        float anelFrac = 1.0f;
        if (red) anelFrac = 110.0f / 360.0f;
        else if (restaMs && denom > 0) anelFrac = anim_clamp((float)restaMs / ((float)denom * 1000.0f), 0.0f, 1.0f);
        anelContagem(tx + 12.0f, ty + 12.0f, anelFrac, cardA);
      }
      { TxtLinha lc = txt_linha_corta(TXT_PAPEL_CAPTION, cab, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw - recuo);
        txt_desenhar_alpha(lc, tx + recuo, ty + (24.0f - (float)lc.h) * 0.5f, secundario); }
      ty += 24.0f + 12.0f;
      if (px && px->nome[0]) snprintf(titEp, sizeof titEp, "%s \xc2\xb7 %s", num, px->nome);
      else snprintf(titEp, sizeof titEp, "%s", num);
      ty += txt_bloco_corta_bruto(TXT_PAPEL_TITLE, titEp, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                  tx, ty, tw, 34.0f, cardA, 2) + 12.0f;
      if (px && (px->data[0] || dur[0])) {
        char est[96];
        snprintf(est, sizeof est, "%s%s%s", dur, dur[0] && px->data[0] ? " \xc2\xb7 " : "", dataMesAno(px->data));
        TxtLinha l = txt_linha_corta(TXT_PAPEL_CAPTION, est, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, tw);
        txt_desenhar_alpha(l, tx, ty + (19.0f - (float)l.h) * 0.5f, secundario);
        ty += 19.0f + 12.0f;
      }
      if (px && px->sinopse[0]) {
        int grande = ajustes_sinopse_tamanho();
        float lead = grande ? 35.0f : 28.0f;
        // Reservar a linha dos participantes e as acoes mesmo com titulo de duas linhas.
        float livre = by - (temMembros ? 46.0f : 10.0f) - ty;
        int linhas = livre >= lead * 2.0f ? 2 : livre >= lead ? 1 : 0;
        if (linhas) sinopse_bloco_corta(grande ? TXT_SINOPSE_26 : TXT_PAPEL_BODY, px->sinopse,
                                        GFX_TOK_BYTES(NV_C_GLASS_FG), tx, ty, tw, lead, secundario, linhas);
      }
      {
        if (temMembros) {
          float my = by - 38.0f, mx = tx;
          int nm = jm->sala.n < 5 ? jm->sala.n : 5, ativos = 0, prontos = 0;
          for (int j = 0; j < nm; j++) {
            const JsMembro *p = &jm->sala.m[j];
            int pronto = p->on && (!strcmp(p->st, "pronto") || !strcmp(p->st, "tocando"));
            if (p->on) { ativos++; if (pronto) prontos++; }
            rec_avatar((GfxRect){ mx, my, 26.0f, 26.0f }, p->av, p->nome, p->id, (p->on ? 1.0f : 0.45f) * cardA);
            gfx_cor((GfxRect){ mx + 18.0f, my + 18.0f, 8.0f, 8.0f }, 0.5f,
                    !p->on ? 0.5f : pronto ? GFX_TOK_R(NV_C_PRESSURE_OK) : GFX_TOK_R(NV_C_PRESSURE_WARN),
                    !p->on ? 0.5f : pronto ? GFX_TOK_G(NV_C_PRESSURE_OK) : GFX_TOK_G(NV_C_PRESSURE_WARN),
                    !p->on ? 0.5f : pronto ? GFX_TOK_B(NV_C_PRESSURE_OK) : GFX_TOK_B(NV_C_PRESSURE_WARN), cardA);
            mx += 32.0f;
          }
          { char mst[64];
            snprintf(mst, sizeof mst, i18n("%d de %d na sala"), ativos ? prontos : nm, ativos ? ativos : nm);
            TxtLinha ml = txt_linha_corta(TXT_MINI, mst, GFX_TOK_BYTES(NV_C_GLASS_FG), 190, tw - (mx - tx) - 8.0f);
            txt_desenhar_alpha(ml, mx + 6.0f, my + (26.0f - (float)ml.h) * 0.5f, cardA);
          }
        }
        if (aguardaCena && temProximo()) {   // continuar | proximo episodio, foco no OK
          float b0 = posplayBotaoP5b(tx, by, "Continuar assistindo", "pl_play-f", pausadoAval ? 0.0f : btnFocoA[0], cardA, limite);
          float b1 = posplayBotaoP5b(tx + b0 + 12.0f, by, podeCtrl ? "Próximo episódio" : "Aguardando anfitrião", "pl_skip-forward", pausadoAval ? 0.0f : btnFocoA[1], cardA, limite);
          if (visivel && !pausadoAval && a > 0.99f && a < 1.01f) {
            ponteiro_alvo(tx, by, b0, 60.0f, ponteiroCena, NULL, 0, 0);
            ponteiro_alvo(tx + b0 + 12.0f, by, b1, 60.0f, ponteiroCena, NULL, 1, 0);
          }
          return;
        }
        if (aguardaCena) {
          float bw = posplayBotaoP5b(tx, by, "Cena pós-créditos — continuar assistindo", "pl_play-f", 1.0f, cardA, botoesW);
          if (visivel && !pausadoAval && a > 0.99f && a < 1.01f)
            ponteiro_alvo(tx, by, bw, 60.0f, ponteiroComecar, NULL, 0, 0);
          return;
        }
        // F11-27: 2 botoes TpX3G focaveis (<-/->), sem dica Voltar.
        { float b0 = posplayBotaoP5b(tx, by,
                                     podeCtrl ? "Próximo episódio" : "Aguardando anfitrião",
                                     "pl_skip-forward", pausadoAval ? 0.0f : btnFocoA[0], cardA, limite);
          float b1 = posplayBotaoP5b(tx + b0 + 12.0f, by,
                                     "Ficar nos créditos", "pl_list-end",
                                     pausadoAval ? 0.0f : btnFocoA[1], cardA, limite);
          if (visivel && !pausadoAval && a > 0.99f && a < 1.01f) {
            ponteiro_alvo(tx, by, b0, 60.0f, ponteiroProximoBtn, NULL, 0, 0);
            ponteiro_alvo(tx + b0 + 12.0f, by, b1, 60.0f, ponteiroProximoBtn, NULL, 1, 0);
          } } } }
    return;
  }

  // M9 (Decisao 10/12): Mais como este — SOMENTE OVERLAY sobre video 1920x1080 intacto!
  // Entrada 320 ms expo-out (y+40->0), reduzido fade 120 ms (dy=0, sem escala),
  // veu de leitura ($veu-tela-vidro 30% / $veu-tela-solido 42% + base) e cartoes 1.06x sem aro.
  { int n = extras_n_relacionados(), i;
    float sobe = red ? 0.0f : (1.0f - anim) * 40.0f;
    float extra = telefoneui_ativo() ? 40.0f : 0.0f;
    unsigned veuTok = ajustes_vidro() ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO;
    GfxRect ilha = { x, NV_TELA_H - 444.0f - extra + sobe, NV_TELA_W - 2.0f * x, 444.0f + extra - 40.0f };
    float y = ilha.y + 26.0f, cx;
    if (n > PP_MAX) n = PP_MAX;
    gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, GFX_TOK_A(veuTok) * a);
    plrVeuBase(NV_TELA_W, NV_TELA_H, 520.0f, 0.0f, 0.45f, 0.55f * a, 0.85f * a);
    { float kx = ilha.x + 34.0f, yc = y + 15.0f;
      plrui_sombra_texto(kx, yc - 15.0f, 420.0f, 30.0f, a);
      float kickerW = plrui_kicker("Mais como este", kx, yc - 9.0f, GFX_TOK_BYTES(NV_C_GLASS_FG), a * 0.66f);
      if (telefoneui_ativo()) yc += 34.0f;
      else kx += kickerW + 16.0f;
      if (foco < n && kickerW > 0.0f) {
        float nomeW = 700.0f;
        static PlrTroca troca;
        float ta[2], kx0 = kx;
        plrTroca(&troca, foco, &ta[0], &ta[1]);
        for (int q = 0; q < 2; q++) {   // o nome que sai e o que entra
          int qual = q ? foco : troca.antes;
          if (qual < 0 || qual >= n || ta[q] <= 0.0f) continue;
          TxtLinha ano = txt_linha(TXT_G18R, extras_relacionado_ano(qual), GFX_TOK_BYTES(NV_C_GLASS_FG), 158);
          if (telefoneui_ativo()) nomeW = ilha.w - 68.0f - (ano.w ? ano.w + 16.0f : 0.0f);
          TxtLinha t = txt_linha_corta(TXT_ILHA_SECAO, extras_relacionado_titulo(qual), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, nomeW);
          kx = kx0;
          txt_desenhar_alpha(t, kx, yc - (float)t.h * 0.5f, a * ta[q]);
          kx += (float)t.w + 16.0f;
          if (extras_relacionado_ano(qual)[0]) txt_desenhar_alpha(ano, kx, yc - (float)ano.h * 0.5f + 2.0f, a * ta[q]);
        }
      } }
    y += 30.0f + 22.0f + extra;
    cx = ilha.x + 34.0f;
#ifdef NV_TOUCH_UI
    if (telefoneui_ativo()) {
      float vista = ilha.w - 54.0f, max = fmaxf(0, n * 212.0f - 22.0f - vista);
      toquerol_vincular(&toquePP, (GfxRect){cx, y - 20, vista, 313}, gfx_escala(), 0, max, 0, &scrollPP);
      if (!toquerol_livre(&toquePP)) {
        float esq = foco * 212.0f, dir = esq + 190;
        if (esq < scrollPP) scrollPP = esq;
        if (dir > scrollPP + vista) scrollPP = dir - vista;
        scrollPP = toquerol_clamp(scrollPP, 0, max);
      }
      if (visivel && a > .99f) ponteiro_rolagem(toquePPRolar);
      cx -= scrollPP;
    }
#endif
    gfx_recorte(ilha.x, ilha.y - 40.0f, ilha.w, ilha.h + 40.0f);
    for (i = 0; i < n; i++) {
      const char *po = posterprov_card(extras_relacionado_imdb(i), 0, "movie",
                                      extras_relacionado_poster(i));
      GLuint t = po[0] ? tex_obter_larg(po, 420.0f) : 0;
      float f = foco_vivo(&foco, i, i == foco);   // o cartaz sobe e desce no lugar
      float k = red ? 1.0f : anim_mistura(1.0f, 1.08f, f);
      float baseW = telefoneui_ativo() ? 182.0f : 384.0f;
      float baseH = telefoneui_ativo() ? 273.0f : 216.0f;
      float gapC = telefoneui_ativo() ? 30.0f : 28.0f;
      float w = baseW * k, h = baseH * k;
      GfxRect r = { cx + (baseW - w) * 0.5f, y + baseH - h, w, h };
      if (!telefoneui_ativo() && cx + baseW > ilha.x + ilha.w - 20.0f) break;
      if (visivel && a > 0.99f && a < 1.01f) {
        float ax = cx, aw = baseW + gapC;
        if (telefoneui_ativo()) {
          float right = fminf(ax + aw, ilha.x + ilha.w - 20.0f);
          ax = fmaxf(ax, ilha.x + 34.0f); aw = right - ax;
        }
        if (aw > 0.0f) ponteiro_alvo(ax, y - 20.0f, aw, baseH + 40.0f, ponteiroCartaz, NULL, i, 0);
      }
      if (f > 0.002f) gfx_rect((GfxRect){ r.x - 20.0f, r.y + 18.0f, r.w + 40.0f, r.h + 40.0f }, 0, GFX_SOMBRA,
                        1.0f, 0, 0, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_SHADOW), GFX_TOK_A(NV_C_FLOW00_SHADOW) * a * f);
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(po);
        gfx_rect(r, t, GFX_CARD, 0, 0, 0, (float)NV_R_CARD / r.h, 0, 0, 0, a * anim_mistura(0.82f, 1.0f, f));
        gfx_tex_aspect_atual = 0.0f;
      } else gfx_cor(r, (float)NV_R_CARD / r.h, GFX_TOK_RGB(NV_C_GLASS_SOLID), a);
      cx += baseW + gapC;
    }
    gfx_sem_recorte(); }
}

// O TOPO do que o painel ocupa, para quem empilha acima dele (o cartao de
// reacao, reacao.h). As contas sao as de posplay_desenhar, sem a mola.
float posplay_topo(float baseY) {
  if (anim < 0.01f) return baseY;
  return serie ? cartaoP5b(NV_TELA_W, NV_TELA_H).y - 16.0f : aguardaCena ? NV_TELA_H - 252.0f - 16.0f : NV_TELA_H - 444.0f - (telefoneui_ativo() ? 40.0f : 0.0f) - 16.0f;
}

#ifdef NV_SHOT_HOOKS
// Capturas: o cartao de proximo episodio (serie) ou os relacionados (filme)
// no ar, sem esperar o fim do titulo. `fecha` = o instante da contagem.
void posplay_shot(int idxCatalogo, int ehSerie, int t, int e, Uint32 fecha) {
  fixarTitulo(idxCatalogo);
  zerarContagem();
  btnFocoA[0] = 1.0f; btnFocoA[1] = 0.0f;
  visivel = 1; anim = 1.0f; serie = ehSerie; foco = 0; dispensado = 0;
  proxT = t; proxE = e; fecharEm = fecha;
}
#endif
