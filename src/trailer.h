// TRAILER DENTRO DO APP. Pedido do dono, 20/09/2026, e o #82 do rawldon:
// "when I open a trailer it takes me into a browser view and I can't get
// back". Dois motores, uma interface:
//
//   Samsung  o app e uma pagina, e o player do YouTube existe como <iframe>
//            embed com a IFrame API — controlavel por postMessage e
//            posicionavel ATRAS do canvas. `fonte` e o id do YouTube.
//   LG       app nativo, sem web view. O trailer e o MP4 do IMDb
//            (trailerimdb.h) no plano de video da TV, o mesmo do player.
//            `fonte` e a URL do MP4.
//
// Nos dois o canvas abre um furo (gfx_furo, o mesmo do player) onde o video
// deve aparecer e o texto do app continua por cima.
//
// DOIS USOS:
//   autoplay   mudo, na area do fundo da pagina de titulo, depois de a
//              pagina assentar (ajuste "Trailer automático");
//   tela cheia pelo botao de trailer — OK pausa/continua, ESQ/DIR buscam
//              10 s (tocando ou pausado), Voltar fecha.
//              Com som so na LG; na Samsung sempre mudo (trailerfonte.h,
//              trailerfonte_com_som). Antes o botao abria o navegador da TV.
//
// DE QUAL FONTE (Apple, IMDb, YouTube) decide trailerfonte.h, pelo ajuste
// "Fonte do trailer"; aqui so se toca o que vier.
//
// No Mac nao ha nem pagina nem pipeline: trailer_suportado() e 0 e o botao
// continua abrindo o navegador (extras_trailer_abrir).
#ifndef NV_TRAILER_H
#define NV_TRAILER_H
#include <SDL2/SDL.h>
#include "gfx.h"
#include "trailerfonte.h"   // NV_TRAILERIO

int  trailer_suportado(void);
// Abre (ou reposiciona) o trailer `fonte` no retangulo `r` (coordenadas da
// tela 1920x1080). `som` 0 = mudo (autoplay; na Samsung e forcado a 0 sempre).
// `cheia` marca o modo de tela
// cheia com teclado proprio.
void trailer_abrir(const char *fonte, GfxRect r, int som, int cheia);
// Preview automatico da Home (hero mudo): nao segura o screensaver da TV.
void trailer_abrir_preview_home(const char *fonte, GfxRect r, int som, int cheia);
int  trailer_preview_home(void);
#ifdef NV_TRAILERIO
// Title page Trailer button through Trailerio (webOS, Android, native .tpk).
// `automatico` 1 (Automatic source): the platform's full-screen order of Apple
// TV and IMDb first, Trailerio last. 0: Trailerio only.
int trailer_abrir_trailerio(const char *id, const char *tipo, GfxRect r, int som, int automatico);
#endif
void trailer_rect(GfxRect r);
// O proximo trailer_abrir (e os trailer_rect dele) toca DENTRO DE UM CARTAZ da
// home (modo "No card"). So muda algo no .tpk: la o recorte de fonte vira um
// ROI maior que o destino, e no cartaz o ROI tem de ser o proprio retangulo
// (quem chama encaixa o quadro, LetterBox). trailer_fechar zera.
void trailer_no_cartao(int sim);
// O recorte da FONTE (sx,sy,sw,sh) que o plano de video recebe para um
// quadro vw x vh com o zoom `z` do ajuste, num destino dw x dh: o zoom e a
// tarja de sempre e depois o "cover" na proporcao do destino, pelo centro.
// Sem ele o plano esticava a fonte no destino (o banner 1920x528 do Padrao
// achatava o trailer pela metade). Pura conta: os testes chamam direto.
void trailer_recorte(int vw, int vh, float z, float dw, float dh,
                     int *sx, int *sy, int *sw, int *sh);
void trailer_fechar(void);
// Music page owns the shared media backend, including between previews.
void trailer_bloquear_musica(int sim);
int  trailer_aberto(void);
// Tests (desktop): fake native trailer. -1 off, 0 open but no image (stall), 1 playing.
void trailer_teste_falso(int tocando);
// Muda a cada fonte de trailer aberta: uma sessao principal anterior perdeu
// o pipeline, mesmo se o trailer ja terminou ou usou a mesma URL.
unsigned trailer_geracao(void);
int  trailer_cheia(void);
// 1 quando ha video de fato tocando: so ai a pagina abre o furo — antes
// disso mostrar um buraco preto seria pior que a arte.
int  trailer_tocando(void);
// #338: 1 enquanto um trailer toca DE VERDADE — e 0 na pausa da tela cheia
// nativa, onde trailer_tocando continua preso em 1 (o medidor de desempenho
// volta; ver trailer.c). O main alimenta desempenho_trailer com isto.
int  trailer_medidor_esconde(void);
// 1 quando o PLANO pode aparecer: quem desenha o furo (fundo, destaque, tela
// cheia) pergunta isto alem de trailer_tocando. No .tpk (#178) o recorte do
// zoom so e pedido ~800 ms depois de tocar; ate ele assentar o quadro inteiro
// com tarja estaria na tela, e a pessoa via "tarja 1 s, depois zoom". Ate la
// fica a arte (ou preto na tela cheia). Seguranca: 2 s depois de tocar mostra
// de qualquer jeito, nunca prende o trailer. Na LG e no .wgt e sempre 1.
int  trailer_mostra_video(void);
// 1 quando o ultimo elemento fechado pelo atualizador terminou por erro.
// Permite ao hero tentar a proxima fonte (Apple -> YouTube) uma unica vez,
// sem confundir fechamento voluntario com falha de rede.
int  trailer_falhou(void);
// 1, once, when the search started by trailer_abrir_trailerio ended with no
// source that plays: the page then opens the card's own YouTube trailer.
int  trailer_sem_fonte(void);
// Estado cru do elemento, so para LOG: -2 sem elemento, -1 criado, 1 tocando,
// 3 buffering, 0 fim, -3 erro (Samsung). Na LG devolve -9 (nao ha elemento).
int  trailer_estado(void);
// Retangulo atual, para quem desenha o furo.
GfxRect trailer_retangulo(void);
// QUEM ABRIU o trailer aberto, e de qual titulo (imdb). O destaque da home
// marca TRAILER_DONO_HOME logo depois de abrir; a pagina do titulo, quando
// ADOTA esse trailer (trailerfonte.h, NV_TRAILER_CONTINUA_DETALHE), passa
// para TRAILER_DONO_DETALHE — e a home deixa de fechar o que nao e mais dela.
// trailer_fechar zera. Sem marca (qualquer outro chamador) e NENHUM, como
// antes.
enum { TRAILER_DONO_NENHUM = 0, TRAILER_DONO_HOME = 1, TRAILER_DONO_DETALHE = 2 };
void        trailer_marcar_dono(int dono, const char *imdb);
int         trailer_dono(void);
const char *trailer_dono_imdb(void);
// Leva o trailer aberto (fora da tela cheia) para `r` com `som`, SEM trocar
// de fonte nem reabrir o player. 0 quando nao ha o que levar.
int  trailer_continuar(GfxRect r, int som);
// 1 com o trailer aberto e com som (o `som` efetivo do ultimo trailer_abrir).
int  trailer_com_som(void);
// Teclado do modo de tela cheia. 1 quando consumiu.
int  trailer_evento(const SDL_Event *e);
void trailer_atualizar(Uint32 agora);

// O trailer em tela cheia esta pausado (o OSD so aparece entao).
int  trailer_pausado(void);
// O OSD minimo do trailer em tela cheia, por cima do furo: pilula "Trailer ·
// titulo", barra fina, tempo e Continuar. So desenha com o trailer pausado.
void trailer_osd_desenhar(const char *titulo, float a);
// 1 quando a moldura da tela cheia aparece: em pausa e por 3 s depois de cada
// tecla (busca, pausar/continuar). A moldura do hero [spec] (ZnzeM,
// dethero_trailer_moldura) e o OSD legado perguntam isto.
int  trailer_osd_visivel(void);
// Posicao do trailer para a moldura: o alvo de uma busca ainda no ar (.tpk),
// senao video_pos(). ESQ/DIR seguidos somam a partir desse alvo.
double trailer_posicao(void);
// A fonte que a tela cheia toca DE FATO (TRF_*, -1 = nao se sabe), o nome que a
// fonte da ao video ("" = nenhum) e o cartao k quando a fonte e o video do
// cartao (-1 = nao e). trailer_definir_fonte: quem abriu pelo caminho direto.
int  trailer_fonte_tocando(char *nome, size_t n, int *k);
void trailer_definir_fonte(int fonte, const char *nome, int k);

// Optional local YouTube trailer resolver hook (e.g. Vetro trailer-resolver on
// port 8102). Registered once by main.c so standalone trailer.c tests do not
// have to link traileryt.c or extras.c.
typedef struct {
  int         (*disponivel)(void);
  const char *(*yt_id)(int k, int *preferido, const char **nome, int *carregando);
  void        (*pedir)(const char *ytId);
  const char *(*url)(const char *ytId, int *ehMp4);
  int         (*respondeu)(const char *ytId);
  void        (*falhou_url)(const char *url);
} TrailerYtLocal;
void trailer_definir_yt_local(const TrailerYtLocal *yt);
// Resolve and play YouTube trailer card `k` in fullscreen via the local
// resolver. Returns 1 if playback or async resolution started; 0 otherwise.
int  trailer_abrir_yt_local(int k, GfxRect r, int som);
#ifdef NV_SHOT_HOOKS
void trailer_shot_pausado(int sim);
#endif

#endif
