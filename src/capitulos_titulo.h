// OS CAPITULOS DE UM TITULO, guardados para a pagina dele (Pagina corrida).
//
// O player le os capitulos do arquivo (capmkv.h) e, onde as miniaturas sao
// feitas no aparelho (miniatura.c), tem uma foto de cada um. Isso morria com a
// reproducao. Aqui fica em disco, por titulo e episodio: a tela Progresso mostra
// onde a pessoa parou, com o nome e a cena do capitulo, sem abrir o arquivo.
//
// Arquivos: cap-<id>-<t>x<e>.txt, cap-<id>-<t>x<e>-<i>.jpg e cap-indice.txt
// (os CAPTIT_MAX_TITULOS mais recentes; o resto e apagado).
#ifndef NV_CAPITULOS_TITULO_H
#define NV_CAPITULOS_TITULO_H
#include <stddef.h>
#include "mkv.h"

#define CAPTIT_MAX_TITULOS 40

// Grava a lista (t/e = 0 no filme). Menos de dois capitulos nao grava.
void captit_salvar(const char *imdb, int t, int e, double durSeg, const MkvCap *caps, int n);
// Devolve quantos capitulos (0 = nada guardado) e, em *durSeg, a duracao.
int  captit_ler(const char *imdb, int t, int e, double *durSeg, MkvCap *caps, int max);
// A foto do capitulo `i`. captit_imagem devolve 1 e o caminho se ela existe.
void captit_imagem_salvar(const char *imdb, int t, int e, int i, const unsigned char *jpg, int n);
int  captit_imagem(const char *imdb, int t, int e, int i, char *caminho, size_t tam);
// O capitulo que esta tocando em `posSeg` (0 antes do primeiro).
int  captit_em(const MkvCap *caps, int n, double posSeg);
#endif
