// ABERTURA CINEMA (#205, pedido do dono 11/10): o titulo continua na tela do
// Play ate o primeiro quadro, com episodio, etapa e provedor em linhas curtas.
// A arte recua (desfoca e escurece), o logo fica no meio, e o video entra por
// crossfade. A tela Detalhada (o cartao da ilha) segue existindo: e o ajuste
// "Tela de abertura do video" e, na Cinema, Para cima/Para baixo a mostra.
// So a regra mora aqui (sem GL): o desenho e de player.c.
#ifndef NV_ABRECINE_H
#define NV_ABRECINE_H
#include <SDL2/SDL.h>
#include "nv_tokens.h"

// Depois disto, UMA linha curta e tranquila ("So mais um instante...") aparece sob o logo.
#define ABRECINE_DEMORA_MS      8000u
// Fade da linha de demora e da abertura/saida em movimento reduzido (120 ms).
#define ABRECINE_DEMORA_FADE_MS ((Uint32)NV_MOTION_FADE_REDUCED_MS)
// Teto da espera pelo quadro real depois de o player dar a fonte por aberta:
// fonte so de audio, ou host que nao anda a posicao, nao ficam na arte.
#define ABRECINE_SEGURA_MS      4000u

// Geometria oficial M10 / F11-17 (Centro A3) e F11-18 (Canto B3) em 1920x1080.
#define ABRECINE_A3_LOGO_W      560.0f
#define ABRECINE_A3_LOGO_H      172.0f
#define ABRECINE_A3_ANEL_D       56.0f
#define ABRECINE_A3_ANEL_Y      756.0f
#define ABRECINE_B3_LOGO_ESC    0.744f
#define ABRECINE_B3_X            96.0f
#define ABRECINE_B3_ANEL_D       44.0f
#define ABRECINE_B3_ANEL_Y      940.0f
#define ABRECINE_B3_EP_X        160.0f
// Angulo estacionario (em graus) do arco de carregamento em movimento reduzido.
#define ABRECINE_ANEL_REDUZ_DEG 110.0f

typedef struct {
  int viva;        // o quadro anterior estava abrindo
  int detalhada;   // esta abertura mostra o cartao detalhado
  Uint32 desde;    // inicio desta abertura
  Uint32 fim;      // quando o player deu a fonte por aberta
  float veu;       // 1 = a tela cinema cobre; cai a 0 (crossfade) so com imagem real
  float foco;      // 0 = a arte nitida do detalhe, 1 = recuada (desfocada e escura)
  int calado;      // 1 = sem OSD desde a abertura ate a primeira tecla (inclusive DV pausado)
} AbreCine;

typedef struct {
  float logoX;     // centro no A3 (canto=0), borda esquerda x96 no B3 (canto=1)
  float logoMaxW;
  float logoMaxH;
  float anelX;     // centro X do anel no A3; borda esquerda x96 no B3
  float logoBase;  // limite inferior da marca, independente do aspecto
  float epY;       // topo da linha do episodio
  float anelY;     // topo do anel (centro menos raio no A3)
  float anelD;     // diametro (56 no A3; 44 no B3)
  float epX;       // centro X no A3; borda esquerda x160 no B3
} AbreCineGeom;

// Por quadro. abrindo = o player espera a fonte/o primeiro quadro; imagem = o
// primeiro quadro real ja aparece (no .tpk, o furo so abre com a posicao
// andando); detalhadaPadrao = o ajuste. Uma abertura nova recomeca do zero.
void abrecine_passo(AbreCine *a, int abrindo, int imagem, int detalhadaPadrao,
                    Uint32 agora, float dt, int reduzidas);
// 1 = desenhar a tela cinema neste quadro (e esconder o cartao da ilha).
int abrecine_cinema(const AbreCine *a);
int abrecine_demorando(const AbreCine *a, Uint32 agora);
// Alfa 0..1 de "So mais um instante...": 0 antes de 8000 ms, fade linear 120 ms apos.
float abrecine_demora_alfa(const AbreCine *a, Uint32 agora);
// Inicio normalizado (0..1) do arco de espera: gira a 1,2 s/volta no normal,
// parado em 110 graus no movimento reduzido.
float abrecine_anel_inicio(float tempoSeg, int reduzidas);
// Geometria canonica A3 (canto=0) e B3 (canto=1).
void abrecine_geometria(int canto, int dv, float telaW, AbreCineGeom *out);
// O OSD do player fica fora desde a abertura (o filme entra suave, sem controles)
// ate a PESSOA apertar uma tecla com a fonte ja aberta; tecla durante a abertura
// nao conta. 1 = manter os controles escondidos neste quadro.
int abrecine_osd_calado(const AbreCine *a);
void abrecine_acordou(AbreCine *a, int carregando);
// Tecla durante a abertura: Para cima/Para baixo na cinema vira detalhada.
// 1 = consumiu a tecla.
int abrecine_tecla(AbreCine *a, SDL_Keycode k);
// A etapa mostrada sob o trilho: a URL ainda vem do addon, ou ja chegou e o
// video enche o buffer. O desenho usa VideoStats.bufferPct quando informado.
typedef enum { ABRECINE_RESOLVENDO, ABRECINE_CARREGANDO } AbreCineEtapa;
AbreCineEtapa abrecine_etapa(int esperandoFonte);
#endif
