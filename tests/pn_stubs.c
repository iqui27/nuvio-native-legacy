// O que src/padrao_nuvio.h e src/movfoco.h pedem ao desenho, para testes sem GL.
// Fraco: quem ja tem a propria versao continua com ela.
#include <string.h>
#include "gfx.h"
#include "text.h"
#include "corviva.h"
#define W __attribute__((weak))
W GfxTransforma gfx_transforma_ler(void) { GfxTransforma t; memset(&t, 0, sizeof t); return t; }
W int gfx_transformado(void) { return 0; }
W void gfx_girar(float r, float x, float y) { (void)r; (void)x; (void)y; }
W void gfx_sem_girar(void) {}
W void gfx_sombra_caixa(GfxRect r, float raio, float dx, float dy, float b, unsigned c) { (void)r; (void)raio; (void)dx; (void)dy; (void)b; (void)c; }
W int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 10 : 0; }
W TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) { TxtLinha l; (void)r; (void)g; (void)b; (void)a; memset(&l, 0, sizeof l); l.w = txt_largura(e, s); l.h = 22; return l; }
W void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; }
W void corviva_definir(const char *chave, int prioridade) { (void)chave; (void)prioridade; }
