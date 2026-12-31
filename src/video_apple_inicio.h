// Apple-only controls for opening a VOD at its saved position.
#ifndef NV_VIDEO_APPLE_INICIO_H
#define NV_VIDEO_APPLE_INICIO_H

int video_tocar_retomada(const char *url, double segundos, double pct);
// 0 while positioning, 1 after AVPlayer confirmed it, -1 for the normal seek.
int video_retomada_inicial_estado(void);
// A frame available for display in this layer. ReadyToPlay alone is insufficient.
int video_apple_quadro_pronto(void);

#endif
