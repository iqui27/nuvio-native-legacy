// Desempate local só entre cópias equivalentes de VOD. A lista original,
// os pontos, a qualidade e as regras da pessoa continuam sendo a referência.
#ifndef NV_PLAYHISTORICO_H
#define NV_PLAYHISTORICO_H
#include <stdint.h>
struct Stream;

// Só Android tem observador de troca de rede em redemarca.c. Em uma build
// de bancada, NV_ANDROID sozinho não significa que a ponte JNI foi ligada.
// Os outros alvos preservam a ordem original sem depender de símbolos fracos.
#if !defined(NV_PLAYHISTORICO_DESLIGADO) && (defined(__ANDROID__) || defined(NV_PLAYHISTORICO_TESTE))
#define NV_PLAYHISTORICO_ATIVO 1

// No fio do player, uma observação por abertura. Passar NULL cancela a
// anterior. A posição do seek, o trailer e a pré-carga não são amostras.
void playhistorico_abrir(const struct Stream *s, const char *url);
void playhistorico_quadro(unsigned ms);
// 1 = imagem confirmada e 30 s de reprodução estável. 0 = falha técnica
// confirmada. Não chamar em pausa, cancelamento, saída ou troca voluntária.
void playhistorico_resultado(int estavel);

// Sob a trava da lista, antes de montar a fila automática. 'preferida' é a
// posição em ordem[], não o índice da lista. Nunca altera a própria lista.
void playhistorico_ordenar(const struct Stream *lista, int *ordem, int n,
                          int preferida, const long *pontos, const signed char *grupo,
                          const unsigned char *acima, const unsigned char *excluida);
// Retira da matriz de empates da IA os pares já decididos por observações.
// O bit j de pares[i] representa a posição j na fila curta (até 32 fontes).
void playhistorico_restringir(const struct Stream *lista, const int *fila, int n, uint32_t *pares);
unsigned playhistorico_revisao(void);
#else
static inline void playhistorico_abrir(const struct Stream *s, const char *url) {
  (void)s; (void)url;
}
static inline void playhistorico_quadro(unsigned ms) { (void)ms; }
static inline void playhistorico_resultado(int estavel) { (void)estavel; }
static inline unsigned playhistorico_revisao(void) { return 0; }
#endif
#endif
