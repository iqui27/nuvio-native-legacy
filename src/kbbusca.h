// O TECLADO DA BUSCA E DO SPOTLIGHT: alfabetos, troca de pagina e a fileira de
// baixo. As duas telas desenham a propria grade (o foco e a escala sao
// diferentes), mas as teclas, a ordem e as medidas saem daqui, para uma nao
// ganhar uma letra que a outra nao tem.
#ifndef NV_KBBUSCA_H
#define NV_KBBUSCA_H
#include <string.h>
#include "descoberta.h"
#include "teclado.h"

// Medidas da TV, em px finais de 1920x1080 (lote 2, 24/12/2026).
#define KBB_TECLA   72.0f
#define KBB_VAO      8.0f
#define KBB_LARG   472.0f   // 6 teclas e 5 vaos
#define KBB_PAD     16.0f   // ar da ilha: raio 36 por fora, 20 na tecla
#define KBB_COLS_MAX 7

static const char LAYOUT_CIRILICO[] =
  "\xd0\xb0" "\xd0\xb1" "\xd0\xb2" "\xd0\xb3" "\xd2\x91" "\xd0\xb4"   /* а б в г ґ д */
  "\xd0\xb5" "\xd1\x94" "\xd0\xb6" "\xd0\xb7" "\xd0\xb8" "\xd1\x96"   /* е є ж з и і */
  "\xd1\x97" "\xd0\xb9" "\xd0\xba" "\xd0\xbb" "\xd0\xbc" "\xd0\xbd"   /* ї й к л м н */
  "\xd0\xbe" "\xd0\xbf" "\xd1\x80" "\xd1\x81" "\xd1\x82" "\xd1\x83"   /* о п р с т у */
  "\xd1\x84" "\xd1\x85" "\xd1\x86" "\xd1\x87" "\xd1\x88" "\xd1\x89"   /* ф х ц ч ш щ */
  "\xd1\x8c" "\xd1\x8e" "\xd1\x8f" "\xd1\x8b" "\xd1\x8d" "\xd1\x8a"   /* ь ю я ы э ъ */
  "\xd1\x91";                                                              /* ё */
// ا ب ت ث ج ح خ د ذ ر ز س ش ص ض ط ظ ع غ ف ق ك ل م ن ه و ي + variantes usadas em titulos.
static const char LAYOUT_ARABE[] =
  "\xd8\xa7\xd8\xa8\xd8\xaa\xd8\xab\xd8\xac\xd8\xad\xd8\xae\xd8\xaf\xd8\xb0\xd8\xb1\xd8\xb2\xd8\xb3"
  "\xd8\xb4\xd8\xb5\xd8\xb6\xd8\xb7\xd8\xb8\xd8\xb9\xd8\xba\xd9\x81\xd9\x82\xd9\x83\xd9\x84\xd9\x85"
  "\xd9\x86\xd9\x87\xd9\x88\xd9\x8a\xd8\xa2\xd8\xa3\xd8\xa5\xd8\xa4\xd8\xa6\xd8\xa1\xd8\xa9\xd9\x89";
enum { KB_LAYOUT_LATINO = 0, KB_LAYOUT_ARABE, KB_LAYOUT_CIRILICO };
// Pagina de acentos e sinais (tecla ?!#): os acentos que o catalogo usa em
// titulos ("Amélie") e a pontuacao de "WALL·E" e "Spider-Man: ...". Digitar
// o acento entra em UTF-8; buscanorm dobra para a base na hora de casar.
static const char SIMBOLOS[] =
  "\xc3\xa1\xc3\xa0\xc3\xa2\xc3\xa3\xc3\xa9\xc3\xaa\xc3\xad\xc3\xb3\xc3\xb4\xc3\xb5\xc3\xba\xc3\xa7\xc3\xb1\xc3\xbc"
  ".,:;'\"!?-_&()/@#+=*\xc2\xb7";

// O idioma dos metadados usa cirilico? (ru, uk, be, bg, sr, mk)
static inline int kbb_cirilico(void) {
  const char *l = desc_tmdb_idioma();
  return l && (!strncmp(l, "ru", 2) || !strncmp(l, "uk", 2) || !strncmp(l, "be", 2) ||
               !strncmp(l, "bg", 2) || !strncmp(l, "sr", 2) || !strncmp(l, "mk", 2));
}

static inline int kbb_proximo(int layoutKb) {
  int cirPrimeiro = kbb_cirilico();
  if (layoutKb == KB_LAYOUT_LATINO) return cirPrimeiro ? KB_LAYOUT_CIRILICO : KB_LAYOUT_ARABE;
  if (layoutKb == KB_LAYOUT_CIRILICO) return cirPrimeiro ? KB_LAYOUT_ARABE : KB_LAYOUT_LATINO;
  return cirPrimeiro ? KB_LAYOUT_LATINO : KB_LAYOUT_CIRILICO;
}
static inline const char *kbb_texto(int layout) {
  return layout == KB_LAYOUT_ARABE ? LAYOUT_ARABE : layout == KB_LAYOUT_CIRILICO ? LAYOUT_CIRILICO : teclado_alfabeto();
}
static inline const char *kbb_rotulo(int layout) {
  return layout == KB_LAYOUT_ARABE ? "\xd8\xa7\xd8\xa8\xd8\xaa" : layout == KB_LAYOUT_CIRILICO ? "\xd0\x90\xd0\x91\xd0\x92" : "ABC";
}

// Colunas da grade na TV: o cirilico tem 37 letras e em 6 colunas abria uma
// setima fileira; em 7 colunas a ilha fica do mesmo tamanho.
static inline int kbb_colunas(int layout, int sinais) {
  return layout == KB_LAYOUT_CIRILICO && !sinais ? 7 : 6;
}
static inline float kbb_tecla_w(int cols) {
  return (KBB_LARG - (float)(cols - 1) * KBB_VAO) / (float)cols;
}
// Fileira de baixo na TV: espaco, apagar, limpar, sinais, alfabeto (e o teclado
// do sistema, no Android). `limparTxt` = largura da palavra "limpar" no idioma:
// a tecla dela cresce e quem cede e o espaco. Escreve x e w da tecla `c` de `n`.
static inline void kbb_acao(int n, int c, float limparTxt, float *x, float *w) {
  float limpar = limparTxt + 28.0f, px = 0.0f, larg = KBB_TECLA;
  if (limpar < 104.0f) limpar = 104.0f;
  if (limpar > 152.0f) limpar = 152.0f;
  if (n >= 6) limpar = KBB_TECLA;   // nao sobra espaco: a tecla mostra o icone
  for (int i = 0; i <= c; i++) {
    larg = i == 0 ? KBB_LARG - (float)(n - 1) * KBB_VAO - (float)(n - 2) * KBB_TECLA - limpar
         : i == 2 ? limpar : KBB_TECLA;
    if (i < c) px += larg + KBB_VAO;
  }
  *x = px; *w = larg;
}
#endif
