// AS PECAS DESENHADAS DO GUIA DAS NOVIDADES E DAS DICAS DO CONTROLE.
//
// As pranchas V02 e D01 a D03 mostram a mesma linguagem no palco da direita: uma
// arte escurecida e, por cima, uma parte do app em tamanho real (a pilula do
// relogio, o painel de alertas, Salvos). As pecas moram aqui para o guia e as
// dicas desenharem a MESMA coisa. Nada chama home.c, salvospainel.c nem
// central.c: aqueles modulos sao o estado global da tela de verdade.
//
// Tudo e medido no palco de 1094x692 das pranchas, com origem em (ox, oy).
#ifndef NV_GUIAPECAS_H
#define NV_GUIAPECAS_H
#include "gfx.h"

#define GPC_PALCO_W 1094.0f
#define GPC_PALCO_H 692.0f
#define GPC_NCENAS  11

void  gpc_dir(const char *dirArte);
const char *gpc_arte(const char *rel);
// Artes pedidas neste quadro e ainda nao prontas: quem congela a cena zera antes
// de desenhar e so congela com 0.
extern int gpc_faltas;
void  gpc_img(const char *rel, GfxRect r, float raioPx, float a);
float gpc_marca(const char *rel, float x, float y, float maxW, float maxH, float a);

// Vidro ou Solido, conforme Ajustes. `gpc_material` 0/1 forca um deles dentro da
// cena que mostra os dois lado a lado; -1 volta ao de Ajustes.
extern int gpc_material;
int   gpc_vidro(void);
void  gpc_painel(GfxRect r, float raioPx, float a);
void  gpc_cartao(GfxRect r, float raioPx, float a);

// O guia e as dicas sao telas de leitura: no Vidro, este veu fecha a superficie
// ate o quase opaco das pranchas, sem o foco da Home brilhando atras do texto.
void  gpc_fundo_tela(float a);

// O painel de Salvos das dicas (D01 a D03), 488x540.
void  gpc_salvos(float x, float y, float a);
// A lista de alertas que nasce da pilula (V02), 379x423, e a pilula em si.
void  gpc_ilha(float x, float y, float w, float a);
void  gpc_alertas(float x, float y, float a);
// As outras tres dicas, no mesmo molde.
void  gpc_spotlight(float x, float y, float a);
void  gpc_atalhos(float x, float y, float a);
void  gpc_acoes(float x, float y, float a);

// Hora e rosto do perfil no topo direito das duas telas.
void  gpc_relogio(float xDir, float cy, float a);

// A cena do capitulo c (0..GPC_NCENAS-1), no palco com origem em 0,0.
void  gpc_cena(int c);
#endif
