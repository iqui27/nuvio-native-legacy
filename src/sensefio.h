// O FIO DE LUZ na fileira do Sense: com o foco parado num titulo, um caminho so sai do que a
// pessoa viu, contorna quem liga os titulos e desce ate o cartaz, que se acende. Ao andar para
// o lado a linha nao se desfaz: o que esta nela troca e uma luz a percorre.
#ifndef NV_SENSEFIO_H
#define NV_SENSEFIO_H
#include "farolfio.h"
#include "gfx.h"
#define SENSEFIO_ESPERA_MS 600u   // o primeiro; aceso, o seguinte vem em SENSEFIO_TROCA_MS
#define SENSEFIO_TROCA_MS  70u
void  sensefio_mostrar(const FarolFio *f, const char *frase, const CatItem *ci);
void  sensefio_apagar(void);
int   sensefio_aceso(void);
float sensefio_op(void);            // 0..1: quanto a cena de cima ja deu lugar a ele
void  sensefio_passo(float dt);
// `alvo` = o cartaz em foco; `queda` = em quantos px o escurecido se dissolve abaixo dele.
void  sensefio_desenhar(GfxRect alvo, float queda);
float sensefio_chegou(void);        // 0..1, some: o cartaz se acendendo
#endif
