// Unit & ASan/UBSan tests for Fluxo 06 B5 (Opaque Wide Keyboard F06):
// - Mode isolation (F06 vs legacy)
// - Exact geometry (campo 360,152 1200x84; painel 360,309/260 1200x605; 12 accents 60px; 5 actions 84px)
// - Initial focus on 'd'
// - Horizontal-center preservation on Up/Down across 12 accents, 10 QWERTY cols, 5 actions
// - Input lock (220 ms normal / 120 ms reduced) and Back closing only keyboard without leaking
// - Strict UTF-8 codepoint limit (<= 500 codepoints, <= 2000 bytes, never splits multibyte)
// - Honest validation (empty/spaces rejected when required, allowed when empty permitted)
#include "../src/teclado.c"
#include "dados.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Uint32 clkMs = 1000u;

static void tick(int frames, float dt) {
  for (int i = 0; i < frames; i++) {
    clkMs += (Uint32)(dt * 1000.0f + 0.5f);
    teclado_atualizar(dt, clkMs);
  }
}

static void keyDown(SDL_Keycode sym, int repeat) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  e.key.repeat = (Uint8)repeat;
  teclado_evento(&e);
}

static void textIn(const char *s) {
  SDL_Event e = {0};
  e.type = SDL_TEXTINPUT;
  snprintf(e.text.text, sizeof e.text.text, "%s", s);
  teclado_evento(&e);
}

static int utf8Valido(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  while (*p) {
    int tam = utf8Tam(p);
    if (tam < 1 || tam > 4) return 0;
    for (int i = 1; i < tam; i++)
      if ((p[i] & 0xC0u) != 0x80u) return 0;
    p += tam;
  }
  return 1;
}

static void testIsolamentoEGeometria(void) {
  // Legacy mode remains isolated from F06
  teclado_abrir_com("Título legado", "dica", 64, NULL, "abc");
  assert(teclado_aberto() == 1);
  assert(teclado_f06_ativo() == 0);
  keyDown(SDLK_ESCAPE, 0);
  assert(teclado_resultado() == TECLADO_CANCELOU);
  assert(teclado_aberto() == 0);
  assert(teclado_f06_ativo() == 0);

  // F06 with subtitle (B5-02 / B5-03 / B5-04)
  teclado_abrir_f06("Descrição", "Até 500 caracteres", 500, NULL, "");
  assert(teclado_aberto() == 1);
  assert(teclado_f06_ativo() == 1);
  assert(maxCharsN == 500);
  // Initial focus is 'd' (row 3, col 2)
  assert(fileira == 3 && coluna == 2);
  assert(strcmp(teF06TeclaTexto(fileira, coluna), "d") == 0);

  // Panel y=309 when subtitle present; total height 605 px
  assert(fabsf(teF06PainelY() - 309.0f) < 0.5f);

  // 12 accent keys of height 60 px, margins 32, gap 10
  assert(teF06Cols(0) == 12);
  GfxRect a0 = teF06TeclaRect(0, 0);
  GfxRect a11 = teF06TeclaRect(0, 11);
  assert(fabsf(a0.h - 60.0f) < 0.5f);
  assert(fabsf(a0.x - (360.0f + 32.0f)) < 0.5f);
  assert(fabsf(a0.y - (309.0f + 32.0f)) < 0.5f);
  assert(fabsf((a11.x + a11.w) - (360.0f + 1200.0f - 32.0f)) < 1.0f);

  // Numbers + 3 QWERTY rows: 10 columns, height 84 px
  for (int r = 1; r <= 4; r++) {
    assert(teF06Cols(r) == 10);
    GfxRect k0 = teF06TeclaRect(r, 0);
    GfxRect k9 = teF06TeclaRect(r, 9);
    assert(fabsf(k0.h - 84.0f) < 0.5f);
    assert(fabsf(k0.x - (360.0f + 32.0f)) < 0.5f);
    assert(fabsf((k9.x + k9.w) - (360.0f + 1200.0f - 32.0f)) < 1.0f);
  }

  // 5 actions of height 84 px with widths {162, 162, 448, 162, 162}
  assert(teF06Cols(5) == 5);
  const float expW[5] = { 162.0f, 162.0f, 448.0f, 162.0f, 162.0f };
  for (int i = 0; i < 5; i++) {
    GfxRect ac = teF06TeclaRect(5, i);
    assert(fabsf(ac.h - 84.0f) < 0.5f);
    assert(fabsf(ac.w - expW[i]) < 0.5f);
  }
  GfxRect ac4 = teF06TeclaRect(5, 4);
  assert(fabsf((ac4.x + ac4.w) - (360.0f + 1200.0f - 32.0f)) < 0.5f);
  // Bottom margin: ac4.y + ac4.h + 32 == 309 + 605
  assert(fabsf((ac4.y + ac4.h + 32.0f) - (309.0f + 605.0f)) < 0.5f);

  // Clamp maxCharsN to [1..500]
  teclado_limite_caracteres(999);
  assert(maxCharsN == 500);
  teclado_limite_caracteres(80);
  assert(maxCharsN == 80);

  // F06 without subtitle (B5-05 Rename): panel at y = 260
  teclado_abrir_f06("Renomear lista", "", 100, NULL, "Minha lista");
  assert(fabsf(teF06PainelY() - 260.0f) < 0.5f);
  keyDown(SDLK_ESCAPE, 0);
  tick(20, 0.016f);
  assert(teclado_resultado() == TECLADO_CANCELOU);
  assert(!teclado_aberto());
  puts("  [ok] F06 isolation, initial 'd' focus, and exact 1200x605 geometry");
}

static void testTravaEVoltar(void) {
  anim_politica_reduzida = 0;
  teclado_abrir_f06("Nova lista", "Privada por padrão", 100, NULL, "");
  assert(f06TravaAtiva == 1);

  // During 220 ms lock, navigation and OK are ignored
  keyDown(SDLK_RIGHT, 0);
  keyDown(SDLK_RETURN, 0);
  assert(fileira == 3 && coluna == 2);
  assert(teclado_texto()[0] == 0);

  // Advance 3 frames (48 ms, still locked), then Back reverses opening smoothly without leaking
  tick(3, 0.016f);
  assert(f06TravaAtiva == 1);
  keyDown(SDLK_ESCAPE, 0);
  assert(aberto == 0 && fechandoF06 == 1);
  assert(teclado_aberto() == 1);
  assert(teclado_resultado() == TECLADO_NADA);
  tick(15, 0.016f);
  assert(fechandoF06 == 0 && !teclado_aberto() && !teclado_f06_ativo());
  assert(teclado_resultado() == TECLADO_CANCELOU);
  assert(teclado_resultado() == TECLADO_NADA);

  // Reopen and wait > 220 ms -> lock releases
  teclado_abrir_f06("Nova lista", "Privada por padrão", 100, NULL, "");
  tick(5, 0.016f); // 80 ms: still locked
  assert(f06TravaAtiva == 1);
  tick(12, 0.016f); // +192 ms = 272 ms: unlocked
  assert(f06TravaAtiva == 0);

  // Typing 'd' works after lock releases
  keyDown(SDLK_RETURN, 0);
  assert(strcmp(teclado_texto(), "d") == 0);

  // Back after unlock cancels cleanly and does not leak
  keyDown(SDLK_AC_BACK, 0);
  assert(aberto == 0 && fechandoF06 == 1);
  tick(15, 0.016f);
  assert(!teclado_aberto());
  assert(teclado_resultado() == TECLADO_CANCELOU);

  // Reduced motion: lock releases after 120 ms
  anim_politica_reduzida = 1;
  teclado_abrir_f06("Nova lista", "Privada por padrão", 100, NULL, "");
  assert(f06TravaAtiva == 1);
  tick(4, 0.016f); // 64 ms: still locked
  assert(f06TravaAtiva == 1);
  tick(5, 0.016f); // +80 ms = 144 ms > 120 ms: unlocked
  assert(f06TravaAtiva == 0);
  keyDown(SDLK_ESCAPE, 0);
  tick(10, 0.016f);
  assert(!teclado_aberto());
  assert(teclado_resultado() == TECLADO_CANCELOU);
  anim_politica_reduzida = 0;
  puts("  [ok] 220 ms / 120 ms input lock and non-leaking Back");
}

static void testNavegacaoCentroHorizontal(void) {
  anim_politica_reduzida = 1;
  teclado_abrir_f06("Descrição", "Até 500 caracteres", 500, NULL, "");
  tick(10, 0.016f);
  assert(f06TravaAtiva == 0);
  assert(fileira == 3 && coluna == 2); // 'd'

  // Up through 'e' (2,2), '3' (1,2), into 12-key accent row (row 0)
  keyDown(SDLK_UP, 0);
  assert(fileira == 2 && coluna == 2 && strcmp(teF06TeclaTexto(fileira, coluna), "e") == 0);
  keyDown(SDLK_UP, 0);
  assert(fileira == 1 && coluna == 2 && strcmp(teF06TeclaTexto(fileira, coluna), "3") == 0);
  GfxRect r3 = teF06TeclaRect(1, 2);
  float cx3 = r3.x + r3.w * 0.5f;
  keyDown(SDLK_UP, 0);
  assert(fileira == 0);
  // Chosen accent column must have closest center to '3'
  int bestCol = 0;
  float bestD = 1e9f;
  for (int c = 0; c < 12; c++) {
    GfxRect rc = teF06TeclaRect(0, c);
    float d = fabsf((rc.x + rc.w * 0.5f) - cx3);
    if (d < bestD) { bestD = d; bestCol = c; }
  }
  assert(coluna == bestCol);
  // Type accented char from row 0
  keyDown(SDLK_RETURN, 0);
  assert(teContarChars(teclado_texto()) == 1);
  assert(utf8Valido(teclado_texto()));

  // Going back down preserves horizontal axis -> col 2
  keyDown(SDLK_DOWN, 0);
  assert(fileira == 1 && coluna == 2);

  // Move to rightmost accent key (row 0, col 11 = 'ç')
  keyDown(SDLK_UP, 0);
  for (int i = 0; i < 12; i++) keyDown(SDLK_RIGHT, 0);
  assert(fileira == 0 && coluna == 11 && strcmp(teF06TeclaTexto(0, 11), "ç") == 0);
  keyDown(SDLK_RETURN, 0);
  assert(strstr(teclado_texto(), "ç") != NULL);

  // Down from 'ç' traverses col 9 of numbers/QWERTY to action 4 (Concluir)
  keyDown(SDLK_DOWN, 0); assert(fileira == 1 && coluna == 9);
  keyDown(SDLK_DOWN, 0); assert(fileira == 2 && coluna == 9);
  keyDown(SDLK_DOWN, 0); assert(fileira == 3 && coluna == 9);
  keyDown(SDLK_DOWN, 0); assert(fileira == 4 && coluna == 9);
  keyDown(SDLK_DOWN, 0); assert(fileira == 5 && coluna == 4); // Done

  // Move left to space (col 2), up lands in middle of row 4, back down lands on space
  keyDown(SDLK_LEFT, 0); assert(fileira == 5 && coluna == 3); // delete
  keyDown(SDLK_LEFT, 0); assert(fileira == 5 && coluna == 2); // space
  keyDown(SDLK_UP, 0);
  assert(fileira == 4 && (coluna == 4 || coluna == 5));
  keyDown(SDLK_DOWN, 0);
  assert(fileira == 5 && coluna == 2);

  // Move left to ABC (col 0), toggle uppercase -> 'ç' becomes 'Ç'
  keyDown(SDLK_LEFT, 0); assert(fileira == 5 && coluna == 1); // &?!
  keyDown(SDLK_LEFT, 0); assert(fileira == 5 && coluna == 0); // ABC
  keyDown(SDLK_RETURN, 0);
  assert(caixa == 1);
  assert(strcmp(teF06TeclaTexto(0, 11), "Ç") == 0);
  assert(strcmp(teF06TeclaTexto(3, 2), "D") == 0);

  // Toggle symbols layer (&?!)
  keyDown(SDLK_RIGHT, 0);
  keyDown(SDLK_RETURN, 0);
  assert(camada == 1);
  assert(strcmp(teF06TeclaTexto(2, 0), "!") == 0);

  keyDown(SDLK_ESCAPE, 0);
  tick(10, 0.016f);
  anim_politica_reduzida = 0;
  puts("  [ok] Up/Down horizontal center preservation across 12 accents, QWERTY, and 5 actions");
}

static void testLimite500Utf8(void) {
  anim_politica_reduzida = 1;
  // 1. Initial value with 505 2-byte UTF-8 chars ("é") truncates cleanly to 500 codepoints
  char grande[1200];
  int off = 0;
  for (int i = 0; i < 505; i++) {
    grande[off++] = '\xC3';
    grande[off++] = '\xA9'; // 'é'
  }
  grande[off] = 0;
  teclado_abrir_f06("Descrição", "Até 500 caracteres", 500, NULL, grande);
  teclado_permitir_vazio(1);
  tick(10, 0.016f);
  assert(teContarChars(teclado_texto()) == 500);
  assert(strlen(teclado_texto()) == 1000u);
  assert(utf8Valido(teclado_texto()));

  // Trying to type 501st character via OK or SDL_TEXTINPUT is strictly rejected
  keyDown(SDLK_RETURN, 0);
  textIn("x");
  textIn("\xF0\x9F\x8E\xAC"); // 🎬
  assert(teContarChars(teclado_texto()) == 500);
  assert(strlen(teclado_texto()) == 1000u);
  assert(utf8Valido(teclado_texto()));

  // Delete action (row 5, col 3) deletes exactly one full 2-byte codepoint -> 499 codepoints, 998 bytes
  fileira = 5; coluna = 3;
  keyDown(SDLK_RETURN, 0);
  assert(teContarChars(teclado_texto()) == 499);
  assert(strlen(teclado_texto()) == 998u);
  assert(utf8Valido(teclado_texto()));

  // Now 1 4-byte emoji fits -> 500 codepoints, 1002 bytes, valid UTF-8
  textIn("\xF0\x9F\x8E\xAC");
  assert(teContarChars(teclado_texto()) == 500);
  assert(strlen(teclado_texto()) == 1002u);
  assert(utf8Valido(teclado_texto()));
  // Delete removes full 4-byte emoji -> 499 codepoints, 998 bytes
  fileira = 5; coluna = 3;
  keyDown(SDLK_RETURN, 0);
  assert(teContarChars(teclado_texto()) == 499);
  assert(strlen(teclado_texto()) == 998u);
  assert(utf8Valido(teclado_texto()));
  keyDown(SDLK_ESCAPE, 0);
  tick(10, 0.016f);

  // 2. 500 x 4-byte emoji = exactly 2000 bytes + '\0' fits, 501st rejected without overflow
  teclado_abrir_f06("Descrição", "Até 500 caracteres", 500, NULL, "");
  teclado_permitir_vazio(1);
  tick(10, 0.016f);
  for (int i = 0; i < 502; i++) textIn("\xF0\x9F\x8E\xAC");
  assert(teContarChars(teclado_texto()) == 500);
  assert(strlen(teclado_texto()) == 2000u);
  assert(utf8Valido(teclado_texto()));
  keyDown(SDLK_ESCAPE, 0);
  tick(10, 0.016f);
  anim_politica_reduzida = 0;
  puts("  [ok] strict 500 UTF-8 codepoints (accents + 4-byte emoji, <= 2000 B, no split)");
}

static void testValidacaoHonesta(void) {
  anim_politica_reduzida = 1;
  // Required name (Rename opened with existing text "Old"): clearing it must NOT submit
  teclado_abrir_f06("Renomear lista", "", 100, NULL, "Old");
  tick(10, 0.016f);
  assert(confirmarVazio == 0);
  fileira = 5; coluna = 3;
  for (int i = 0; i < 3; i++) keyDown(SDLK_RETURN, 0);
  assert(teclado_texto()[0] == 0);

  // Navigate to Done (row 5, col 4) and press OK -> must stay open!
  fileira = 5; coluna = 4;
  keyDown(SDLK_RETURN, 0);
  assert(teclado_aberto() == 1);
  assert(teclado_resultado() == TECLADO_NADA);

  // Whitespace-only must also be rejected for required field
  textIn("   ");
  assert(strcmp(teclado_texto(), "   ") == 0);
  fileira = 5; coluna = 4;
  keyDown(SDLK_RETURN, 0);
  assert(teclado_aberto() == 1);
  assert(teclado_resultado() == TECLADO_NADA);

  // Adding a real character allows Done to succeed
  textIn("Ok");
  fileira = 5; coluna = 4;
  keyDown(SDLK_RETURN, 0);
  tick(10, 0.016f);
  assert(!teclado_aberto());
  assert(teclado_resultado() == TECLADO_PRONTO);
  assert(strcmp(teclado_texto(), "   Ok") == 0);

  // Optional description/note (teclado_permitir_vazio(1)): clearing to "" MUST succeed!
  teclado_abrir_f06("Nota do título", "Só aparece nesta lista", 500, NULL, "Nota velha");
  teclado_permitir_vazio(1);
  tick(10, 0.016f);
  fileira = 5; coluna = 3;
  for (int i = 0; i < 12; i++) keyDown(SDLK_RETURN, 0);
  assert(teclado_texto()[0] == 0);
  fileira = 5; coluna = 4;
  keyDown(SDLK_RETURN, 0);
  tick(10, 0.016f);
  assert(!teclado_aberto());
  assert(teclado_resultado() == TECLADO_PRONTO);
  assert(teclado_texto()[0] == 0);

  anim_politica_reduzida = 0;
  puts("  [ok] honest validation (rejects empty/spaces on required, allows clearing optional)");
}

static void testUtf8EstritoRfc3629(void) {
  anim_politica_reduzida = 1;
  const char badOverlong3[] = { 'a', (char)0xE0, (char)0x80, (char)0x80, 'b', '\0' };
  const char badOverlong4[] = { 'c', (char)0xF0, (char)0x80, (char)0x80, (char)0x80, 'd', '\0' };
  const char badSurrLo[]    = { 'e', (char)0xED, (char)0xA0, (char)0x80, 'f', '\0' };
  const char badSurrHi[]    = { 'g', (char)0xED, (char)0xBF, (char)0xBF, 'h', '\0' };
  const char badAboveMax[]  = { 'i', (char)0xF4, (char)0x90, (char)0x80, (char)0x80, 'j', '\0' };

  // 1) Initial value containing overlong / surrogates / >U+10FFFF must NEVER preserve bad bytes!
  teclado_abrir_f06("Descrição", "Até 500 caracteres", 500, NULL, badSurrLo);
  tick(10, 0.016f);
  assert(strcmp(teclado_texto(), "ef") == 0);
  assert(utf8Valido(teclado_texto()));

  teclado_abrir_f06("Descrição", "Até 500 caracteres", 500, NULL, badOverlong3);
  tick(10, 0.016f);
  assert(strcmp(teclado_texto(), "ab") == 0);
  assert(utf8Valido(teclado_texto()));

  teclado_abrir_f06("Descrição", "Até 500 caracteres", 500, NULL, badAboveMax);
  tick(10, 0.016f);
  assert(strcmp(teclado_texto(), "ij") == 0);
  assert(utf8Valido(teclado_texto()));

  // 2) Live SDL_TEXTINPUT with invalid sequences strips bad bytes while keeping valid text
  teclado_abrir_f06("Descrição", "Até 500 caracteres", 500, NULL, "");
  tick(10, 0.016f);
  textIn(badOverlong3);
  textIn(badOverlong4);
  textIn(badSurrLo);
  textIn(badSurrHi);
  textIn(badAboveMax);
  assert(strcmp(teclado_texto(), "abcdefghij") == 0);
  assert(utf8Valido(teclado_texto()));

  // Pure invalid sequences insert 0 bytes
  const char pureBad1[] = { (char)0xE0, (char)0x80, (char)0x80, '\0' };
  const char pureBad2[] = { (char)0xED, (char)0xA0, (char)0x80, '\0' };
  const char pureBad3[] = { (char)0xED, (char)0xBF, (char)0xBF, '\0' };
  const char pureBad4[] = { (char)0xF0, (char)0x80, (char)0x80, (char)0x80, '\0' };
  const char pureBad5[] = { (char)0xF4, (char)0x90, (char)0x80, (char)0x80, '\0' };
  textIn(pureBad1);
  textIn(pureBad2);
  textIn(pureBad3);
  textIn(pureBad4);
  textIn(pureBad5);
  assert(strcmp(teclado_texto(), "abcdefghij") == 0);

  // Valid boundary codepoints U+D7FF, U+E000, U+10FFFF are accepted
  const char validBounds[] = {
    (char)0xED, (char)0x9F, (char)0xBF,
    (char)0xEE, (char)0x80, (char)0x80,
    (char)0xF4, (char)0x8F, (char)0xBF, (char)0xBF, '\0'
  };
  textIn(validBounds);
  assert(teContarChars(teclado_texto()) == 13);
  assert(utf8Valido(teclado_texto()));

  keyDown(SDLK_ESCAPE, 0);
  tick(10, 0.016f);
  anim_politica_reduzida = 0;
  puts("  [ok] strict RFC-3629 UTF-8 rejects overlong, surrogates, and > U+10FFFF");
}

int main(void) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);
  gfx_tamanho_alvo(1920, 1080);

  testIsolamentoEGeometria();
  testTravaEVoltar();
  testNavegacaoCentroHorizontal();
  testLimite500Utf8();
  testValidacaoHonesta();
  testUtf8EstritoRfc3629();

  puts("f06_b5_teclado: PASS");
  return 0;
}
