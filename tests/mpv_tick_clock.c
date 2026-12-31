#include <SDL2/SDL.h>
// Only the two SDL_GetTicks calls that date and check the held frame are
// replaced. Loading, rendering, GL samples and SDL_GetTicks64 remain real.
static Uint32 controlledTicks;
void tick_set(Uint32 tick) { controlledTicks=tick; }
#define SDL_GetTicks() controlledTicks
#include "../src/video_mpv.c"
