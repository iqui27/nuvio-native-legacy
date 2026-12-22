// Android TV must keep the calendar and episode panel inside 1920x1080.
#include "../src/agendaui.c"
#include <assert.h>

float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_ui_base(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
static float rail = 144.0f;
float ajustes_rail_largura_fixa(void) { return rail; }
int agenda_n(void) { return 0; }
const AgItem *agenda_lista(int i) { (void)i; return NULL; }
int agenda_dias(const char *data) { (void)data; return -1; }

// Drag a scrollable Agenda list: only Mobile may capture it (TV drag = arrows).
static void agendaArrasto(int mobile) {
  PonteiroRolagem e = { PONT_ROL_INICIO, 1, 0.0f, 0.0f, 500.0f, 500.0f };
  layout_modo_definir(mobile);
  ctxAberto = 0; scrollY = 0.0f; toqueAgAtiva = NULL; toquerol_limpar(&toqueAgenda);
  toquerol_vincular(&toqueAgenda, (GfxRect){0, 0, 1920, 1080}, 1.0f, 0.0f, 400.0f, 1, &scrollY);
  int captura = toqueAgendaRolar(&e);
  e.fase = PONT_ROL_MOVER; e.delta = -200.0f;
  toqueAgendaRolar(&e);
  if (mobile) assert(captura == 1 && scrollY == 200.0f && toqueAgenda.livre);
  else assert(captura == 0 && scrollY == 0.0f && !toqueAgenda.livre && !toqueAgAtiva);
}

// The TV pages (boards AG-01 and AG-03): every surface inside the 1920x1080
// screen, side by side, and the 42 days inside the calendar without touching.
static void agendaTv(float larguraRail) {
  rail = larguraRail;
  assert(!agColunaUnica() && agEscala() == 1.0f);
  TvArea A = tvArea();
  GfxRect grade = tvGradeIlha(&A), dia = tvDiaIlha(&A), lista = tvListaIlha(&A);
  float base = TV_Y + A.h;
  printf("TV (rail %.0f): calendar %.0f..%.0f, day panel %.0f..%.0f, bottom %.0f\n", rail,
         grade.x, grade.x + grade.w, dia.x, dia.x + dia.w, base);
  fflush(stdout);
  assert(grade.x == rail + 80.0f && base == 1080.0f - 56.0f);
  assert(dia.x >= grade.x + grade.w && dia.w > 0);
  assert(lista.x >= A.x + 700.0f * A.k && 394.0f * A.k > 0);
  assert(fabsf(dia.x + dia.w - 1840.0f) < 0.5f && fabsf(lista.x + lista.w - 1840.0f) < 0.5f);
  for (int c = 0; c < 42; c++) {
    GfxRect r = tvCelulaR(grade, c);
    assert(r.x >= grade.x && r.x + r.w <= grade.x + grade.w);
    assert(r.y >= grade.y && r.y + r.h <= grade.y + grade.h);
    if (c % 7) assert(r.x > tvCelulaR(grade, c - 1).x + r.w);
    if (c >= 7) assert(r.y > tvCelulaR(grade, c - 7).y + r.h);
  }
}

int main(void) {
  agendaArrasto(0);
  agendaArrasto(1);
  layout_tela_definir(1920, 1080);
  layout_modo_definir(0);
  agendaTv(0.0f);     // the boards
  agendaTv(144.0f);   // the sidebar pinned open

  // Same aspect ratio in Mobile retains the stacked, scrollable calendar.
  layout_modo_definir(1);
  AgMes m = agMesMedir();
  AgC1 l = c1();
  assert(m.painel.y > m.gradeY + 6 * m.celH + 5 * m.espacY);
  assert(m.painel.x == m.x && l.pnX == l.x0 && l.pnW == m.gradeW);
  layout_tela_definir(1080, 2400);
  m = agMesMedir();
  assert(m.painel.y > m.gradeY + 6 * m.celH + 5 * m.espacY);
  escForcada = 1.0f;
  assert(!agColunaUnica()); // Social panel retains its own geometry.
  puts("PASS: Agenda TV fits 1080; Mobile calendar remains stacked");
  return 0;
}
