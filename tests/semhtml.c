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
  conf("<ol reversed><li>Best scene</li></ol>", "Best scene");
  conf("<OL REVERSED><li>Best scene</li></OL>", "Best scene");
  conf("<a href='x' download>link</a>", "link");
  conf("<a download href=\"x\">link</a>", "link");
  conf("<a  download\t href=\"x\" data-k = v >link</a>", "link");
  conf("<ol reversed >a</ol>", "a");
  conf("<ol reversed/>a", "a");
  conf("<hr noshade/>a", "a");
  conf("<hr NOSHADE>a", "a");
  conf("<div nowrap hidden>a</div>", "a");
  conf("<span itemscope>a</span>", "a");
  conf("<ol on most days>texto</ol>", "<ol on most days>texto");
  conf("<a on most days>texto</a>", "<a on most days>texto");
  conf("<ol reversed most days>texto</ol>", "<ol reversed most days>texto");
  conf("<b reversed>x</b>", "<b reversed>x");
  conf("<b download>x</b>", "<b download>x");
  conf("<ol reversed=>x", "<ol reversed=>x");
  conf("<ol reversed/ >x", "<ol reversed/ >x");
  conf("<ol reversed", "<ol reversed");
  conf("<ol reversed\n>x", "<ol reversed\n>x");
  conf("<ol reversed 'x'>x", "<ol reversed 'x'>x");
  conf("<a download href='x", "<a download href='x");
  conf("<a download\t\t  >l", "l");
  conf("<ol reversed", "<ol reversed");
  conf("<ol reversedx>a", "<ol reversedx>a");
  conf("<ol reversed\"x\">a", "<ol reversed\"x\">a");
  conf("2 < 3 and 5 > 4", "2 < 3 and 5 > 4");
  conf("2 < 3 e 5 > 4", "2 < 3 e 5 > 4");
  conf("<3", "<3");
  conf("x<y>z", "x<y>z");
  conf("a < b > c", "a < b > c");
  conf("", "");
  semhtml_tirar_tags(NULL);
  printf("semhtml: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
