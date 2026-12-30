/* As duas suites exercitam a folha de Fontes sem abrir o OSD novo da TV.
 * O desenho do OSD compartilha o mesmo corpo de funcao e precisa ligar. */
#ifndef F10_STREAMS_STUB_H
#define F10_STREAMS_STUB_H

int ajustes_player_foco, gfx_sobre_claro;
int player_osd_novo(void) { return 0; }
void player_pedir_ajustes_fonte(void) {}

void plrui_foco_lista(GfxRect r, float raio, float a) {}
void plrui_linha_foco_aro(GfxRect r, float raio, float a) {}
PlruiSobre plrui_sobre_ini(int on) {
  PlruiSobre anterior = { gfx_sobre_claro, gfx_opacidade_grupo };
  gfx_sobre_claro = on ? ajustes_player_foco : 0;
  return anterior;
}
void plrui_sobre_fim(PlruiSobre *anterior) {
  gfx_sobre_claro = anterior->tinta;
  gfx_opacidade_grupo = anterior->opac;
}

void ftv_item_ini(GfxRect r, float f) {}
void ftv_item_fim(void) {}
void ftv_cartao(GfxRect r, float raio, float f, float cresce, float a) {}
void ftv_linha(GfxRect r, float raio, float f, float a) {}
void ftv_foco(FtvMola *m, int on, float dt) { m->x = on ? 1.f : 0.f; }
int ftv_tinta(float f) { return 243; }
float ftv_texto(TxtEstilo e, const char *s, float x, float y, float max, int al,
                float f, float forca, float a) { return 0; }
void ftv_icone(const char *ic, float x, float y, float tam, float f, float forca, float a) {}
float ftv_viva_luz(GfxRect r, float f, float a) { return f; }
void ftv_viva_textos(float f, float *curto, float *completo) { *curto = 1 - f; *completo = f; }
#endif
