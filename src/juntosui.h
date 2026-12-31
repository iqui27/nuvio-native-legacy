// WATCH TOGETHER — a interface (plano, secao 5), no Glass UI do app.
//
//  - FOLHA "Assistir juntos" (pagina do titulo): quem vai assistir (amigos),
//    "So eu controlo", Abrir sala, Entrar com codigo.
//  - CONVITE: aviso na ilha do relogio com o rosto de quem chamou, que cresce
//    no modal Entrar / Agora nao / Nao receber convites de X.
//  - CARTAO DA SALA: quem esta e em que estado (de verdade, reportado por cada
//    TV), a fonte de cada um, o codigo, Comecar, o QR do celular e Sair.
//  - NO PLAYER: os rostos de quem esta junto no canto quando o OSD sobe, os
//    avisos da sala ("Rafa pausou", "Esperando Fabi"), as reacoes que chegam
//    (rosto + icone) e a regua de reacoes ao SEGURAR OK com o OSD escondido.
//    VOLTAR pergunta "Sair da sessao?".
//
// FIO PRINCIPAL. juntos.c chama as funcoes de evento; app.c chama as de tela.
#ifndef NV_JUNTOSUI_H
#define NV_JUNTOSUI_H
#include <SDL2/SDL.h>
#include "juntosmotor.h"

typedef struct {
  char id[40], ep[64], titulo[160], poster[512];
  char deId[96], deNome[64], deAv[256];
  JsImpressao imp;
} JuntosConvite;

// --- de juntos.c -----------------------------------------------------------------------
void juntosui_convite(const JuntosConvite *c);
void juntosui_convites_limpar(void);
void juntosui_convite_falhou(const char *id);
void juntosui_convite_confirmado(const char *id);
void juntosui_evento(const JsEvento *e);
void juntosui_erro(const char *k);
void juntosui_sala_abriu(void);
void juntosui_sala_fechou(void);
void juntosui_sala_descartada(void);
void juntosui_fonte_diferente(int veredito, int pal);
void juntosui_perguntar_sair(void);
void juntosui_acao(const char *chave, int botao);

// --- de app.c ---------------------------------------------------------------------------
// O botao "Assistir juntos" do detalhe: abre a folha para este titulo/episodio.
void juntosui_abrir_folha(int indiceCatalogo, int temporada, int episodio);
void juntosui_abrir_folha_amigos(int idxCat, int t, int e, const char (*amigos)[96], int nAmigos);
void juntosui_abrir_convidar_player(void);
const char *juntosui_segurando(void);   // o nome de quem faz a sala esperar; NULL = ninguem
// Entrada direta sem titulo (ex.: MENU_JUNTOS): abre apenas a entrada por codigo de 6 digitos.
void juntosui_abrir_codigo(void);
// S-37 ocupa a tela sob a Ilha. A entrada de código a partir da folha
// do título ou da sala continua dentro do respectivo modal.
int  juntosui_codigo_tela(void);
void juntosui_voltar_grupo(void);
int  juntosui_evento_sdl(const SDL_Event *e);   // 1 = consumiu
void juntosui_atualizar(Uint32 agora);
void juntosui_arte(const char *dirArte);
int  juntosui_digitando(void);
void juntosui_veu_falas(void);
void juntosui_desenhar(Uint32 agora);
int  juntosui_cobre_tela(void);                  // Settled opaque lobby hides page/player draws.
int  juntosui_cobre_ilha(void);                  // 1 quando o lobby ou aviso T39 ocupa a cápsula do relógio.
int  juntosui_aberta(void);                      // alguma camada nossa com foco
// Desenha relogio + avatar padrao da ilha (TEvQG) quando shared sheets (Fontes) precisam compor no header.
void juntosui_desenhar_relogio(float rightEdge, float y, float a);
// Hooks fortes Fluxo 10 (streams.c L-13 M1d e player.c/plrilha.c/app.c P-01..P-23).
float  f10_streams_sala_bloco_h(void);
void   f10_streams_sala_bloco_desenhar(float x, float y, float w, float a);
void   f10_streams_sala_retornar_foco(void);
int    juntosui_abrir_regua_player(void);
void   juntosui_cancelar_pressao_foco(void);
double juntosui_anel_carga_player(uint64_t agoraMs, double *alphaOut);
int    juntosui_suprime_plrilha_player(void);
// F11-31 (P12): resumo da sala para a unica Ilha ixXfD do player (V/R/B + "Sala · N")
// e linha meta do OSD ("Sala sincronizada · anfitriao: ..."), substituindo a 2a pilula solta.
typedef struct {
  int ativo;
  int nMembros;
  int nVisiveis;
  char iniciais[5][8];
  char avatares[5][256];
  char nomes[5][64];
  char ids[5][96];
  int online[5];
  int carregando[5];
  unsigned cores[5];
  int souAnfitriao;
  char anfitriao[64];
  char rotuloSala[32];
} JuntosIlhaResumo;
int  juntosui_ilha_resumo(JuntosIlhaResumo *out);
// "Sair da sessao" confirmado com o player aberto: 1 uma vez, e o app fecha o
// player pelo caminho normal do VOLTAR.
int  juntosui_pediu_fechar_player(void);
// "Abrir sala" na folha: 1 uma vez, e o app reproduz o titulo como o
// Reproduzir do detalhe (a sala nasce quando a fonte tocar).
int  juntosui_pediu_reproduzir(void);
int  juntosui_escolhendo_filme(void);             // Browse without player presentation/input.
int  juntosui_voltar_filme(void);                 // Restore lobby when browsing exits.
int  juntosui_pediu_escolher_filme(void);          // "Escolher um filme" no cinema: abrir a busca
int  juntosui_pediu_fontes(void);                 // Local source picker, consumed by app.c.
int  juntosui_pediu_escolher_grupo(void);         // "Escolher em grupo" from CAMADA_CODIGO.

#ifdef NV_SHOT_HOOKS
void juntosui_shot_osd(int sim);
float juntosui_shot_cinema(void);
const char *juntosui_shot_ilha(void);
void juntosui_shot_player(int sim);
void juntosui_shot_folha(int idx, const char *const *nomes, int n);
void juntosui_shot_amigo(int i, const char *id, const char *avatar);
void juntosui_shot_bolhas(void);
void juntosui_shot_amigos(const char *const *nomes, int n);
int juntosui_shot_lista_n(void);
float juntosui_shot_conv_scroll(void);
int juntosui_shot_conversa_n(void);
void juntosui_shot_camada(int c, int f);
float juntosui_shot_entrada(void);
float juntosui_shot_foco(int i);
int juntosui_shot_foco_atual(void);
int juntosui_shot_camada_atual(void);
void juntosui_shot_arte(const char *caminho);
void juntosui_shot_contagem(int n);
void juntosui_shot_reset(void);
uint64_t juntosui_shot_relogio(void);   /* relogio interno da sala, em ms */
void juntosui_shot_hora(const char *hhmm);
void juntosui_shot_perfil(const char *inicial);
void juntosui_shot_tmdb(const char *nota);
void juntosui_shot_meta(const char *logoCaminho, const char *metaLinha);
void juntosui_shot_arte_fundo(int ligado);
void juntosui_shot_t28(int modo);
void juntosui_shot_t38(int modo);
void juntosui_shot_qr_estado(int modo, const char *nomeCelular);
void juntosui_shot_t39(int ativo, float progresso);
void juntosui_shot_ajustes(int focoLinha);
void juntosui_shot_pergunta_entrar(int focoBtn);
void juntosui_shot_cinema_frame(const char *caminho);
void juntosui_shot_membro_disp(int idx, const char *disp);
int juntosui_shot_arte_fundo_atual(void);
int juntosui_shot_t28b_ativo(void);
int juntosui_shot_conv_modo_atual(void);
int juntosui_shot_foco_conv_atual(void);
int juntosui_shot_ilha_aviso_tipo(void);
void juntosui_shot_abrir_painel(int modoQueda);
void juntosui_shot_abrir_regua(int focoItem);
void juntosui_shot_pausa_pedida(const char *quemId, const char *quemNome);
void juntosui_shot_anel_pressao(int ativo, Uint32 decorridoMs);
void juntosui_shot_ilha_aviso(int tipo, const char *rostoNome, const char *texto, int prazoS);
void juntosui_shot_trava_abrir(void);
#endif

#endif
