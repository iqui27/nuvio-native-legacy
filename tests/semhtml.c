// semhtml_tirar_tags: tags HTML cruas saem do texto do comentario (R-10,
// GuoSM); comparacoes e emoticons com "<" ficam, e o ">" dentro de um valor
// entre aspas nao fecha a tag.
#include "semhtml.h"
#include <stdio.h>
#include <string.h>

static int falhas;
static void conf(const char *entrada, const char *esperado) {
  char s[256];
  snprintf(s, sizeof s, "%s", entrada);
  semhtml_tirar_tags(s);
  if (strcmp(s, esperado)) { printf("  FALHOU: <%s> -> <%s>, esperado <%s>\n", entrada, s, esperado); falhas++; }
  else printf("  ok: <%s>\n", entrada);
}

int main(void) {
  conf("<b>\"Every great magic trick consists of three parts or acts.\"</b>",
       "\"Every great magic trick consists of three parts or acts.\"");
  conf("Great <i>film</i>.<br/>Ten out of ten", "Great film.\nTen out of ten");
  conf("<p>One</p><p>Two</p>", "One\nTwo");
  conf("<a href=\"https://x\">link</a> here", "link here");
  conf("a < b and c > d", "a < b and c > d");
  conf("I <3 it", "I <3 it");
  conf("<<not a tag>>", "<<not a tag>>");
  conf("broken <b open\ntag", "broken <b open\ntag");
  conf("Movies <books on most days, but this one > the book.",
       "Movies <books on most days, but this one > the book.");
  conf("I liked <b on most days, but this one > the book", "I liked <b on most days, but this one > the book");
  conf("<a title=\"A > B\">Review</a>", "Review");
  conf("<a title='A > B' href=https://x.y/z>Review</a> ok", "Review ok");
  conf("<span class=\"x\" data-v=\"1\">ok</span><br />fim", "ok\nfim");
  conf("<a title=\"sem fim>Review", "<a title=\"sem fim>Review");
  conf("x <i>y</i > z", "x y z");
  conf("<b lang = 'pt'>texto</b>", "texto");
  conf("<a title = \"A > B\">Review</a>", "Review");
  conf("<a\thref\t=\thttps://x.y/z>ok</a>", "ok");
  conf("<b lang= 'pt' id =\"k\">texto</b>", "texto");
  conf("a<b e c>d", "a<b e c>d");
  conf("Movies <b on most days > the book.", "Movies <b on most days > the book.");
  conf("<b lang =>x", "<b lang =>x");
  conf("", "");
  semhtml_tirar_tags(NULL);
  printf("semhtml: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
