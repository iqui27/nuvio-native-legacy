// ARQUIVO DO CANAL (catch-up): o provedor guarda alguns dias e entrega o trecho pelo
// endereco. Aqui so a parte pura: ler o que a lista declara e montar o endereco.
//
// O que o canal declara vira um texto curto, "<tipo><dias>|<modelo>", guardado com ele:
//   x  Xtream  /timeshift/usuario/senha/minutos/AAAA-MM-DD:HH-MM/id.ts
//   f  Flussonic  index-<inicio>-<duracao>.m3u8, archive-<inicio>-<duracao>.ts
//   s  shift   <ao vivo>?utc=<inicio>&lutc=<agora>
//   a  append  <ao vivo><modelo>
//   d  default <modelo>
#ifndef NV_CANALARQUIVO_H
#define NV_CANALARQUIVO_H
#include <limits.h>
#include <stddef.h>
#include <time.h>
#define CARQ_LOCAL INT_MIN   // fuso do painel desconhecido: vale o desta TV
// 1 = tem arquivo; `out` recebe o texto. `catchup` e o valor da lista M3U.
int carq_codificar(const char *catchup, const char *modelo, int dias, const char *url, char *out, size_t n);
int carq_dias(const char *cod);                 // 0 = sem arquivo
int carq_guarda(const char *cod, time_t ini, time_t agora);   // 1 = este instante ainda esta guardado
// O endereco do trecho [ini, fim). `ts` 1 = pede um arquivo TS so, melhor para guardar.
// `fusoS`: segundos a leste de UTC do relogio do painel, ou CARQ_LOCAL.
int carq_url(const char *cod, const char *aoVivo, time_t ini, time_t fim, time_t agora,
             int fusoS, int ts, char *out, size_t n);
#endif
