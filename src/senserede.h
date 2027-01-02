#ifndef NUVIO_SENSEREDE_H
#define NUVIO_SENSEREDE_H

typedef struct {
  int mbps[24], pausas[24];
  int paradas;
  int primeiroMs;
} SenseRede;

// No fio principal. Barras do passado ao presente, 5 s cada. Mbps inteiros
// arredondados; zero também representa falta de observação. Pausas por barra
// e no total. primeiroMs é o deslocamento da primeira parada desde o início
// da janela de 120 s, ou -1 sem parada.
void sense_rede_ler(SenseRede *out);

// Coleta periódica no fio principal (farolsinal_passo).
void sense_rede_passo(void);

#endif
