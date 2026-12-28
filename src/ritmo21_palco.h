// Ritmo 21 · Contrato do desenho nativo. Medidas do Pencil em 1920 × 1080,
// posições de texto pelo topo, tempo em segundos e ângulos em graus.
#ifndef NV_RITMO21_PALCO_H
#define NV_RITMO21_PALCO_H
#include <SDL2/SDL.h>
#include "idioma.h"
#include "gfx.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define RT_RGB(r,g,b) (((unsigned)(r)<<24)|((unsigned)(g)<<16)|((unsigned)(b)<<8)|255u)
#define RT_ROSA_CARTAZ RT_RGB(142,65,86)
#define RT_TEXTO RT_RGB(246,246,248)
#define RT_BRANCO RT_RGB(255,255,255)
#define RT_SUAVE RT_RGB(211,212,219)
#define RT_META RT_RGB(181,182,193)
#define RT_FUNDO RT_RGB(8,8,9)
#define RT_TINTA RT_RGB(16,16,20)
#define RT_VIDRO RT_RGB(22,22,28)
#define RT_PRETO RT_RGB(0,0,0)

enum { RT_LUZ, RT_PLATEIA, RT_CARTAZ, RT_SIMBOLO };
enum { RT_CAPA=1, RT_INDICE, RT_FILME, RT_DEMO, RT_MURAL, RT_DETALHE };
enum { RT_PLAY=0, RT_CAPITULOS=1, RT_SAIR=2, RT_RELOGIO=3, RT_SOM=4,
       RT_TESTAR=5, RT_VOLTAR=6, RT_EXPLORAR=7, RT_EXTRAS=8, RT_PAUSA=9,
       RT_PASSO=10, RT_ANT=13, RT_PROX=14, RT_CENA=16, RT_ACAO=24,
       RT_DESTAQUE=32, RT_OPCAO=90, RT_BARRA=95 };
typedef struct {
 int tela, foco, anterior, novo, capa, cap, passo, manual, reduzido, contraste, opaco, semSom;
 int rapido, avulso, pausado, painel, ilha, visto, n, ordem[8], pos, destaque, numDestaques, mural[52];
 int valor, valorAnterior, voltou, luz, brilho, tocando, segundosDemo, temTv, extras;
 float t, tempoFoco, tempoTela, tempoDemo, tempoPasso, tempoCap, tempo, duracao, tempoIlha;
 unsigned cor;
 const char *nome;
} R21Quadro;
// tempo é o relógio da apresentação. tempoCap sempre usa a escala de
// 12 segundos do estudo. No modo rápido, cada segundo reproduz dois.
// cap = 0..7 fixo. pos é a posição em ordem[0..n). tempoCap = 0..12.
// passo = 0..2. visto é uma máscara por cap. destaque é o índice de cadastro.
// valor = valor atual do teste. RT_ACAO + 0..3 são os botões da demonstração.
// Cores em RRGGBBAA. O texto passado às primitivas já vem traduzido.
#ifndef NV_N21_SO_CONTROLE
static float rtLim(float k);
static float rtEase(float k);
static float rtRampa(float t,float inicio,float fim);
static unsigned rtAlfa(unsigned cor,float a);
static unsigned rtMistura(unsigned a,unsigned b,float k);
static void rtCaixa(float x,float y,float w,float h,float raio,unsigned cor);
static void rtContorno(float x,float y,float w,float h,float raio,float esp,unsigned cor);
static void rtLuz(float cx,float cy,float w,float h,unsigned cor);
static void rtSombra(float x,float y,float w,float h,float raio,float intensidade);
static void rtDegrade(float x,float y,float w,float h,float raio,int horizontal,unsigned a,unsigned b);
static void rtFoto(const char *arquivo,float x,float y,float w,float h,float raio,float alfa);
static void rtConter(const char *arquivo,float x,float y,float w,float h,float alfa);
static void rtIcone(const char *id,float x,float y,float tamanho,unsigned cor);
static void rtMarca(float x,float y,float lado,float alfa);
static void rtTexto(float x,float y,float w,float tamanho,int peso,unsigned cor,const char *texto);
static void rtCentro(float x,float y,float w,float tamanho,int peso,unsigned cor,const char *texto);
static void rtParagrafo(float x,float y,float w,float tamanho,int peso,unsigned cor,const char *texto,int linhas,int centro);
static float rtLargura(const char *texto,float tamanho,int peso);
static void rtGrupo(float x,float y,float escala,float alfa);
static void rtFimGrupo(void);
static void rtClipe(float x,float y,float w,float h);
static void rtFimClipe(void);
static void rtAlvo(int id,float x,float y,float w,float h);
static float rtFoco(const R21Quadro *q,int id);
static void rtBotao(const R21Quadro *q,int id,float x,float y,float w,float h,const char *icone,const char *texto,unsigned cor);
static const char *rtNome(int cap);
static const char *rtCurto(int cap);
static const char *rtIconeCap(int cap);
static unsigned rtCor(int cap);
static void rtMini(int cap,float x,float y,float w,float h,float raio,float a);
static void rtCabecalho(const R21Quadro *q);
static void rtCapa(const R21Quadro *q);
static void rtIndice(const R21Quadro *q);
static void rtCena0(const R21Quadro *q);
static void rtCena1(const R21Quadro *q);
static void rtCena2(const R21Quadro *q);
static void rtCena3(const R21Quadro *q);
static void rtCena4(const R21Quadro *q);
static void rtCena5(const R21Quadro *q);
static void rtCena6(const R21Quadro *q);
static void rtCena7(const R21Quadro *q);
static void rtDemo(const R21Quadro *q);
static void rtMural(const R21Quadro *q);
static void rtDetalhe(const R21Quadro *q);
#endif
#endif
