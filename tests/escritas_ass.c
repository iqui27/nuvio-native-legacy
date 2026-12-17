// Hebrew and Arabic runs in authored ASS (owner 25/11/2026): libass has no
// glyph fallback over in-memory fonts, so each run names its face (see
// assrender_marcar_escrita). Pure text check; no libass needed.
#include "../src/assrender.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SHALOM "\xd7\xa9\xd7\x9c\xd7\x95\xd7\x9d"
#define OLAM   "\xd7\xa2\xd7\x95\xd7\x9c\xd7\x9d"
#define MARHABA "\xd9\x85\xd8\xb1\xd8\xad\xd8\xa8\xd8\xa7"

static char *heb(const char *t) { return assrender_marcar_escrita(t, assrender_eh_hebraico, "{\\fnH}", "{\\fn}"); }
static char *ara(const char *t) { return assrender_marcar_escrita(t, assrender_eh_arabe, "{\\fnA}", "{\\fn}"); }

static int tem(const char *familia, void *u) { (void)u; return !strcmp(familia, "Adobe Arabic"); }
static const char *semestilo(const char *nome, void *u) { (void)nome; (void)u; return NULL; }
static const char *estiloalt(const char *nome, void *u) { (void)u; return !strcmp(nome, "Alt") ? "Adobe Arabic" : NULL; }

int main(void) {
  char *m;
  assert(!heb("Hello world") && !ara("Hello world"));
  assert(!heb(MARHABA) && !ara(SHALOM));
  m = heb(SHALOM " " OLAM "!"); assert(m && !strcmp(m, "{\\fnH}" SHALOM " " OLAM "{\\fn}!")); free(m);
  m = heb("Hi " SHALOM " there"); assert(m && !strcmp(m, "Hi {\\fnH}" SHALOM "{\\fn} there")); free(m);
  m = heb("{\\i1}" SHALOM "\\N" OLAM); assert(m && !strcmp(m, "{\\i1}{\\fnH}" SHALOM "{\\fn}\\N{\\fnH}" OLAM "{\\fn}")); free(m);
  m = heb("{\\fn" SHALOM "}x"); assert(!m || !strcmp(m, "{\\fn" SHALOM "}x")); free(m);   // inside braces: untouched
  m = ara(MARHABA "  " MARHABA); assert(m && !strcmp(m, "{\\fnA}" MARHABA "  " MARHABA "{\\fn}")); free(m);
  m = ara("\xd8"); assert(!m);                  // truncated UTF-8 is left alone
  /* Arabic under a font that is not loaded (community report 03/12/2026):
   * only "Adobe Arabic" is loaded here. */
  assert(!assrender_arabe_sem_fonte(MARHABA, "Adobe Arabic", NULL, NULL, tem, NULL));       // the style's font is here
  assert(assrender_arabe_sem_fonte(MARHABA, "Arial", NULL, NULL, tem, NULL));               // style font missing -> Inter
  assert(!assrender_arabe_sem_fonte("Hello", "Arial", NULL, NULL, tem, NULL));              // no Arabic, nothing to do
  assert(assrender_arabe_sem_fonte(MARHABA, NULL, NULL, NULL, tem, NULL));                  // unknown style
  assert(!assrender_arabe_sem_fonte("{\\fnAdobe Arabic}" MARHABA, "Arial", NULL, NULL, tem, NULL));        // \fn to a loaded font
  assert(assrender_arabe_sem_fonte("{\\fnArial\\b1}" MARHABA, "Adobe Arabic", NULL, NULL, tem, NULL));    // \fn to a missing one
  assert(assrender_arabe_sem_fonte("{\\fnAdobe Arabic}x{\\fn}" MARHABA, "Arial", NULL, NULL, tem, NULL)); // \fn alone = the style's
  assert(assrender_arabe_sem_fonte("{\\fnAdobe Arabic}x{\\r}" MARHABA, "Arial", NULL, NULL, tem, NULL));  // \r = the style's
  assert(!assrender_arabe_sem_fonte("{\\rAlt}" MARHABA, "Arial", estiloalt, NULL, tem, NULL));             // \rAlt resolves Alt
  assert(!assrender_arabe_sem_fonte("{\\rAlt}" MARHABA, "Adobe Arabic", semestilo, NULL, tem, NULL));       // unknown \rAlt = the event style
  assert(assrender_arabe_sem_fonte("{\\rAlt}" MARHABA, "Arial", semestilo, NULL, tem, NULL));              // same fallback, missing line font
  assert(!assrender_arabe_sem_fonte("{\\rAlt }" MARHABA, "Arial", estiloalt, NULL, tem, NULL));            // trailing blanks ignored
  assert(!assrender_arabe_sem_fonte("{\\fade(1,2)\\fs20}" MARHABA, "Adobe Arabic", NULL, NULL, tem, NULL)); // \fade/\fs are not \fn
  assert(!assrender_arabe_sem_fonte("{\\fn" MARHABA, "Adobe Arabic", NULL, NULL, tem, NULL));            // unclosed block: ignored
  /* Undo: a line decided again after the fonts change comes back as written. */
  { const char *orig = "{\\i1}" MARHABA " x " MARHABA;
    char *mk = assrender_marcar_escrita(orig, assrender_eh_arabe, "{\\fnA}", "{\\fn}"), *un;
    assert(mk && strcmp(mk, orig));
    un = assrender_desmarcar_escrita(mk, "{\\fnA}", "{\\fn}");
    assert(un && !strcmp(un, orig));
    free(mk); free(un);
    assert(!assrender_desmarcar_escrita(orig, "{\\fnA}", "{\\fn}")); }
  puts("escritas_ass: Hebrew/Arabic runs marked ok");
  return 0;
}
