// Dados de um quadro da primeira abertura. Vida útil até o fim do desenho.
#ifndef NV_ESTREIA21_MODELO_H
#define NV_ESTREIA21_MODELO_H
#include <SDL2/SDL.h>
#include "gfx.h"

enum { E21_NOVA, E21_CONECTADA, E21_MIGRANDO, E21_COMPARAR, E21_AJUSTES, E21_PENDENTE, E21_BIBLIOTECA };
enum { E21_NORMAL, E21_OK, E21_AGUARDA, E21_ALERTA, E21_NEUTRO };
enum { E21_ANTERIOR, E21_NOVO, E21_QR, E21_CELULAR };
#define E21_DURACAO 9600u
static inline Uint32 e21_instante(int etapa) {
  static const Uint32 etapas[] = {2980, 3760, 4460, 5160, 5870, 6580, 7320, 8080};
  return etapa < 0 ? 0 : etapa < 8 ? etapas[etapa] : E21_DURACAO;
}
#define E21_BOTOES 8  // foco 0..7 nas linhas, 8..11 nos botões, -1 fora
typedef struct {
  const char *rotulo, *valor, *icone;
  int estado;
} E21Linha;
typedef struct {
  const char *rotulo, *icone;
  int largura;
} E21Botao;
typedef struct {
  int tela, atualizacao, foco, focoAnterior, reduzido;
  int nLinhas, nBotoes, etapa, pausado, manual;
  float progresso; // 0..1, 9,6s ou etapa/8 no manual. etapa é o nº de linhas concluídas.
  Uint32 agora, tempoTela, tempoFoco;
  const char *titulo, *apoio, *nota, *nome, *erro, *selo;
  E21Linha linhas[8];
  E21Botao botoes[4];
  const char *codigo, *exemploLegenda, *exemploAudio;
  int editado, conectado, pareado, solido, discreto, infantil, previaPerfil;
  int qr, geracao, semPrevia;
  void (*focar)(int indice, int geracao), (*ativar)(int indice, int geracao);
  const char *statusQR;
  // Imagem sem moldura. tipo E21_ANTERIOR, E21_NOVO, E21_QR ou E21_CELULAR.
  // expressao 0 normal, 1 sorriso, 2 piscada, 3 prévia inicial sem edição.
  void (*imagem)(int tipo, GfxRect r, float opacidade, int expressao);
} E21Quadro;
#endif
