#ifndef NV_FLUXO07_VISUAL_H
#define NV_FLUXO07_VISUAL_H

#include "fluxo00_shot_common.h"
#include "fluxo07_shot_texturas.h"

// O executável recebe um diretório de dados privado por teste. A tela é
// desenhada pelo app. O relógio do cenário só anda quando o teste o avança.
Fluxo00Shot f07v_start(const char *title);
void f07v_time(int hora, int minuto);
void f07v_mode(int vidro, const char *locale, int reduzido);
void f07v_begin(Fluxo00Shot s, Uint32 agora);
int f07v_ready(const char *cena);
void f07v_save(Fluxo00Shot s, const char *out, int vidro, const char *file,
               const char *focus, int ms);
void f07v_save_layer(Fluxo00Shot s, const char *out, int vidro, const char *file,
                     const char *focus, int ms);
void f07v_video(Fluxo00Shot s, const char *out, const char *slug,
                int ms, const char *input, const char *focus);
void f07v_video_end(void);
void f07v_end(Fluxo00Shot s);

#endif
