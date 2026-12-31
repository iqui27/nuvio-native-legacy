#include "canto_raio.h"
#include "../src/explorar.c"
void t_ex_cartaz(GfxRect r) { static MapaObra o; cartaz(&o, r, 0.0f, 1.0f); }
void t_ex_salvo(GfxRect r) { exsvCartaz(NULL, r, 0.0f, 1.0f); }
