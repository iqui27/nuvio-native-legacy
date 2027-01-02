// xmltv_desentidade nunca emite UTF-8 invalido: surrogates (0xD800-0xDFFF)
// nao tem codificacao UTF-8 legal e sao descartados como os astrais, em vez
// de virar 3 bytes invalidos no nome do canal/programa (TASK-219).
#include "../src/xmltv.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// validador estrito minimo: rejeita surrogate, overlong e > U+10FFFF
static int utf8Valido(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  while (*p) {
    if (*p < 0x80) { p++; continue; }
    if (*p < 0xC2) return 0;
    if (*p < 0xE0) {
      if ((p[1] & 0xC0) != 0x80) return 0;
      p += 2; continue;
    }
    if (*p < 0xF0) {
      if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80) return 0;
      if (*p == 0xE0 && p[1] < 0xA0) return 0;               // overlong
      if (*p == 0xED && p[1] >= 0xA0) return 0;              // surrogate
      p += 3; continue;
    }
    if (*p < 0xF5) {
      if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80 || (p[3] & 0xC0) != 0x80) return 0;
      if (*p == 0xF0 && p[1] < 0x90) return 0;
      if (*p == 0xF4 && p[1] >= 0x90) return 0;
      p += 4; continue;
    }
    return 0;
  }
  return 1;
}

static void caso(const char *in) {
  char b[128];
  snprintf(b, sizeof b, "%s", in);
  xmltv_desentidade(b);
  assert(utf8Valido(b));
}

int main(void) {
  // surrogates em decimal e hex viram U+FFFD — valido, e nao colapsa o id
  // malformado no id de outro canal (devin review #1262)
  caso("&#xD800;"); caso("&#xDFFF;"); caso("&#xDBFF;"); caso("&#xDC00;");
  caso("&#55296;"); caso("&#57343;");
  caso("a&#xD800;b&#xDFFF;c");
  {
    char b[64];
    snprintf(b, sizeof b, "abc&#xD800;");
    xmltv_desentidade(b);
    assert(!strcmp(b, "abc\xEF\xBF\xBD"));   // U+FFFD, nunca "abc" colapsado
  }
  // entidades validas continuam decodificando
  {
    char b[64];
    snprintf(b, sizeof b, "&#x41;&amp;&#2048;x");
    xmltv_desentidade(b);
    assert(!strcmp(b, "A&\xE0\xA0\x80x"));
  }
  // astral continua descartado (in-place, lossy mas valido)
  caso("&#x10000;"); caso("&#x10FFFF;");
  // malformadas nao travam nem corrompem
  caso("&#;"); caso("&#x;"); caso("&amp"); caso("&"); caso("&#xD800");
  // texto comum passa intacto
  {
    char b[64];
    snprintf(b, sizeof b, "Jornal Nacional \xC3\xA9 20h");
    xmltv_desentidade(b);
    assert(!strcmp(b, "Jornal Nacional \xC3\xA9 20h"));
  }
  puts("xmltv_entidade: PASS (surrogate vira U+FFFD, validas intactas, UTF-8 sempre valido)");
  return 0;
}
