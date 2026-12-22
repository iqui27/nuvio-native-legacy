// Android TV must keep the calendar and episode panel inside 1920x1080.
#include "../src/agendaui.c"
#include <assert.h>

float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_ui_base(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
static float rail = 144.0f;
float ajustes_rail_largura_fixa(void) { return rail; }
static AgItem itens[3];
static int nItens;
static const char *depois[3];   // the order the next agenda_montar leaves
int agenda_n(void) { return nItens; }
const AgItem *agenda_lista(int i) { return i >= 0 && i < nItens ? &itens[i] : NULL; }
int agenda_montar(void) {
  for (nItens = 0; nItens < 3 && depois[nItens]; nItens++)
    snprintf(itens[nItens].imdb, sizeof itens[0].imdb, "%s", depois[nItens]);
  return nItens;
}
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

// A refresh can reorder the list while a sheet is open: focus and sheet follow
// the series, and the sheet closes when its series is gone.
static void remontagem(void) {
  depois[0] = "tt1"; depois[1] = "tt2"; depois[2] = "tt3";
  agenda_montar();
  foco = 1; ctxItem = 1; ctxAberto = 1;
  depois[0] = "tt3"; depois[1] = "tt1"; depois[2] = "tt2";
  remontar();
  assert(foco == 2 && ctxItem == 2 && ctxAberto == 1);
  depois[0] = "tt3"; depois[1] = "tt1"; depois[2] = NULL;
  remontar();
  assert(ctxAberto == 0);
  depois[0] = NULL;
  agenda_montar();
  foco = 0; ctxItem = -1;
}

int main(void) {
  remontagem();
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
