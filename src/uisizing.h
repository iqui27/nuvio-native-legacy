// Shared physical-panel heuristic. Resolution alone does not reveal TV size.
#ifndef NV_UISIZING_H
#define NV_UISIZING_H
#include <math.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

// Append only: the first four indexes are already saved in ajustes.txt.
#define UI_SIZE_AUTO 8
static inline float ui_size_inches(float inches) {
  if (!isfinite(inches) || inches < 20 || inches > 120) return 1.0f;
  return inches <= 43 ? 1.15f : 1.0f;
}
static inline float ui_size_choice(int choice, float automatic) {
  static const float factors[] = {1.0f, 1.2f, 1.3f, 1.5f, .8f, .85f, .9f, 1.15f};
  if (choice == UI_SIZE_AUTO) return automatic;
  return choice >= 0 && choice < UI_SIZE_AUTO ? factors[choice] : 1.0f;
}
// Recognize the size prefix of TV model names (OLED83C4, UN85CU..., 50NANO...).
// ponytail: model inference is a heuristic; unknown model formats stay at 100%.
static inline float ui_size_model(const char *model) {
  if (!model) return 0;
  for (const char *p = model; *p && *p != '|' && *p != ' '; p++) {
    if (!isdigit((unsigned char)*p)) continue;
    char *end;
    long inches = strtol(p, &end, 10);
    if (end - p == 2 && inches >= 20 && inches <= 98) return (float)inches;
    p = end - 1;
  }
  return 0;
}
static inline float ui_size_diagonal(int width, int height, float xdpi, float ydpi) {
  if (width <= 0 || height <= 0 || !isfinite(xdpi) || !isfinite(ydpi) || xdpi <= 0 || ydpi <= 0) return 0;
  float inches = hypotf(width / xdpi, height / ydpi);
  return isfinite(inches) && inches >= 20 && inches <= 120 ? inches : 0;
}
// Escala que devolve o mesmo angulo de visao de 55" a 2,5 m (20 px = 17,4
// minutos de arco), em degraus. Nunca encolhe; dado fora da faixa = 1,0.
static inline float ui_size_recomendada(float inches, float metros) {
  if (!isfinite(inches) || !isfinite(metros) || inches < 20 || inches > 120 ||
      metros < 1.0f || metros > 6.0f) return 1.0f;
  float k = (metros / 2.5f) * (55.0f / inches);
  return k < 1.075f ? 1.0f : k < 1.225f ? 1.15f : 1.3f;
}
// DEGRAU DE TEXTO (TV pequena ou longe): o desenho NAO e ampliado; so o corpo da letra
// troca de medida, sempre inteira. Cartao, botao e fio seguem no pixel de 100%.
// O texto pequeno e o que perde leitura com a distancia: ate 30 px cresce `k`
// inteiro; dai em diante o ganho em px diminui e some em 80 (titulo ja se le de
// longe). Corpo abaixo de 14 e miniatura desenhada, nao leitura: fica.
static inline float ui_size_degrau(float corpo, float k) {
  float mais;
  if (!(k > 1.0f) || corpo < 14.0f || corpo >= 80.0f) return corpo;
  if (k > 1.3f) k = 1.3f;
  mais = corpo * (k - 1.0f);
  if (corpo > 30.0f) mais = 30.0f * (k - 1.0f) * (80.0f - corpo) / 50.0f;
  return floorf(corpo + mais + 0.5f);
}
static inline float ui_size_text(float body, float scale) {
  // Piso de leitura de 18 px. Corpo que ja nasce menor (selo) fica no tamanho de 100%, nunca cresce.
  return scale < 1 && body * scale < 18 ? fminf(body, 18) / scale : body;
}
#endif
