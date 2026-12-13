#ifndef NV_MEMLOG_H
#define NV_MEMLOG_H
#include <stddef.h>

/* Process and TV memory snapshot for the RAM overlay (Linux /proc only;
 * -1 fields when unavailable). Read at most once a second by the caller. */
typedef struct { long rss_kib, peak_kib, available_kib, total_kib; } MemlogInfo;
void memlog_ler(MemlogInfo *);
// So nos pontos de log, nunca por quadro. Sem /proc valido, sufixo vazio.
void memlog_amostra(char *sufixo, size_t tamanho);
void memlog_evento(const char *evento);
int memlog_pouca_memoria(void);
int memlog_android_fraco(void);   // Android com RAM total <= 3 GiB (box Onn); 0 fora
long memlog_livre_mb(void);   // MemAvailable em MiB; -1 = desconhecido
long memlog_total_mb(void);   // MemTotal in MiB; -1 = unknown
// Abaixo disto o webOS fecha o app ("liberar memoria"); e o limiar do aviso.
#define MEMLOG_PISO_MB 150
void memlog_devolver(void);    // malloc_trim: heap livre de volta ao sistema
// #415: reabrir o pipeline depois de um erro com a TV abaixo do piso e o OOM
// que fecha o app. Abaixo do piso chama `aliviar` e le de novo. 1 = pode abrir
// (memoria desconhecida conta como pode).
int memlog_pode_reabrir(long (*livre)(void), void (*aliviar)(void));

// #415: o aviso de MemAvailable baixo roda `cb` em vez de so malloc_trim —
// app.c registra aliviarMemoria (texturas + mkvass + texto + libass + heap).
void memlog_quando_aviso(void (*cb)(void));
// O MESMO alivio do aviso, sob demanda (Farol #16): o callback registrado em
// memlog_quando_aviso ou, sem ele, so devolver o heap. Fio principal.
void memlog_aliviar(void);
#endif
