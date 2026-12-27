#ifndef NV_LUGARES_H
#define NV_LUGARES_H
#include <stdint.h>
#include <stddef.h>
// Onde o app guarda arquivos e quanto cada coisa ocupa (Ajustes › Esta TV ›
// Armazenamento). Medir e apagar correm num fio proprio: quem desenha so le.
enum { LUGAR_TV = 0, LUGAR_USB, LUGAR_N };
enum { LUGAR_FILMES = 1, LUGAR_IMAGENS = 2 };
typedef struct {
  int existe;                                        // o pendrive pode nao estar
  uint64_t total, livre, gravacoes, pausa, filmes, imagens;   // bytes; o resto do usado e de outros
} Lugar;
// Pede uma medida se a ultima tem mais de 15 s (ou ja, com `ja`). Nao bloqueia.
void lugares_medir(int ja);
// 1 quando `o` traz uma medida; 0 enquanto a primeira nao terminou.
int lugares_ler(Lugar o[LUGAR_N]);
// Apaga LUGAR_FILMES e/ou LUGAR_IMAGENS e mede de novo. So o que o app baixa outra
// vez. 0 se ja ha uma limpeza em curso. Quem chama garante que nada esta tocando.
int lugares_limpar(int quais);
int lugares_limpando(void);
// Grava, le e apaga 32 MB no pendrive (so com o player fechado). O resultado vem em
// lugares_velocidade: 0 sem teste, 1 testando, 2 pronto, 3 nao deu.
int lugares_testar(void);
int lugares_velocidade(int *gravaMbps, int *leMbps);
// Uma copia dos ajustes em <pendrive>/Nuvio/Copias, uma por semana, guarda as 4 ultimas.
// `texto` e copiado. lugares_copia_ler devolve a mais nova (free) e a data dela.
void lugares_copiar(const char *texto, int ja);
char *lugares_copia_ler(char *data, size_t n);
int lugares_copia_data(char *data, size_t n);   // a da ultima medida, sem tocar no disco
// Todo quadro, no fio principal. `autoLimpar` = apagar o cache de filmes quando sobrar
// menos de 10%. Devolve 1 quando um pendrive entrou, -1 quando saiu.
int lugares_passo(uint32_t agora, int autoLimpar, int ocupado);
#endif
