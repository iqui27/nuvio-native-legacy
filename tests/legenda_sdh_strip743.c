// #743: strip real do texto SDH quando "Evitar legendas SDH" esta ligado.
// A bancada cobre remocao e falsos positivos sem rede nem SDL.
#include "legenda.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void ialegtrad_alimentar(const char *c, const char *i, double d) { (void)c; (void)i; (void)d; }
char *rede_baixar(const char *url, int segundos) { (void)url; (void)segundos; return NULL; }
char *rede_baixar_bin(const char *url, int segundos, long *n) { (void)url; (void)segundos; (void)n; return NULL; }
const char *i18n(const char *s) { return s; }

static int evitar;
int ajustes_legenda_evitar_sdh(void) { return evitar; }

static int falhas;
static void ok(int cond, const char *rotulo) {
  printf("%s %s\n", cond ? "ok  " : "FALHA", rotulo);
  if (!cond) falhas++;
}

static LegendaCue *extrai(const char *texto, int *n) {
  static char corpo[2048];
  LegendaCue *v = NULL;
  snprintf(corpo, sizeof corpo, "1\n00:00:01,000 --> 00:00:04,000\n%s\n\n", texto);
  *n = legenda_extrair_srt(corpo, &v);
  return v;
}

static void casoSrt(const char *rotulo, const char *entrada, const char *saida) {
  int n = 0;
  LegendaCue *v = extrai(entrada, &n);
  char desc[512];
  if (saida) {
    snprintf(desc, sizeof desc, "%s", rotulo);
    ok(n == 1 && !strcmp(v[0].texto, saida), desc);
    if (!(n == 1 && !strcmp(v[0].texto, saida)))
      fprintf(stderr, "  esperava [%s], veio n=%d [%s]\n", saida, n, n ? v[0].texto : "");
  } else {
    ok(n == 0, rotulo);
    if (n) fprintf(stderr, "  esperava bloco descartado, veio [%s]\n", v[0].texto);
  }
  free(v);
}

int main(void) {
  int n = 0;
  LegendaCue *v;

  evitar = 0;
  casoSrt("desligado preserva SDH", "JOHN: Hello.\n[SCENE NOISE]", "JOHN: Hello.\n[SCENE NOISE]");

  evitar = 1;
  casoSrt("rotulo de falante maiusculo", "JOHN: Hello.", "Hello.");
  casoSrt("rotulo de falante nome proprio", "Mary: Hello.", "Hello.");
  casoSrt("rotulo com duas palavras", "MRS. SMITH: Hello.", "Hello.");
  casoSrt("dois falantes preservam hifens", "- JOHN: Hi.\n- MARY: Bye.", "- Hi.\n- Bye.");
  casoSrt("hifen solto sai", "- JOHN: Hi.", "Hi.");
  casoSrt("marcador closed caption", ">> JOHN: Hello.", "Hello.");
  casoSrt("efeito em colchetes some", "[SCENE NOISE]", NULL);
  casoSrt("efeito em parenteses maiusculo some", "(DOOR SLAMS)", NULL);
  casoSrt("efeito minusculo conhecido", "(door creaks) Hello?", "Hello?");
  casoSrt("modo conhecido", "(whispering) Hello?", "Hello?");
  casoSrt("inline em colchetes", "Hello [footsteps] world.", "Hello world.");
  casoSrt("colchete quebrado em duas linhas", "Hello [scene\nnoise] world.", "Hello world.");
  casoSrt("parentese sonoro quebrado", "Hello (door\nslams) world.", "Hello world.");
  casoSrt("parentese comum quebrado preserva", "I told you (last week\nthey left) already.", "I told you (last week\nthey left) already.");
  casoSrt("fala que menciona porta preserva", "(I left the door\nopen yesterday) Then we talked.", "(I left the door\nopen yesterday) Then we talked.");
  casoSrt("colchete aberto nao engole fala", "Hello [broken\nworld [SCENE]", "Hello [broken\nworld");
  casoSrt("som com dois qualificadores", "Then (the front door slams) loudly.", "Then loudly.");
  casoSrt("dialogo com som na segunda pessoa", "(we heard thunder) before sleeping.", "(we heard thunder) before sleeping.");
  casoSrt("anotacao sonora aninhada", "(music playing (faintly)) Hello.", "Hello.");
  casoSrt("fala externa com efeito aninhado", "(Wait (door slams) for me.)", "(Wait for me.)");
  casoSrt("acao em terceira pessoa", "(She sighs) Then spoke.", "Then spoke.");
  casoSrt("fala possessiva menciona telefone", "(Her old phone is in the drawer)", "(Her old phone is in the drawer)");
  casoSrt("grito de dialogo preserva", "(I (door slams) KNOW!)", "(I KNOW!)");
  casoSrt("pergunta com riso preserva", "(You laugh?) Now?", "(You laugh?) Now?");
  casoSrt("imperativo com aplauso preserva", "(Stop clapping.) Please.", "(Stop clapping.) Please.");
  casoSrt("grito SDH continua saindo", "(SCREAMING) Help!", "Help!");
  casoSrt("aplauso como clapping sai", "(AUDIENCE CLAPPING) Nice.", "Nice.");
  casoSrt("efeito em maiusculas continua saindo", "(GLASS SHATTERING) Run.", "Run.");
  casoSrt("notas saem e a letra fica", "♪ La la la ♪", "La la la");
  casoSrt("linha so de notas cai", "♪ ♫ ♪", NULL);
  casoSrt("parentese de dialogo preserva", "I told you (last week) to leave.", "I told you (last week) to leave.");
  casoSrt("sic nao e efeito", "I read it [sic].", "I read it [sic].");
  casoSrt("nota de discurso nao e falante", "Note: the doors open at seven.", "Note: the doors open at seven.");
  casoSrt("hora nao e falante", "12:34 is when it happened.", "12:34 is when it happened.");
  casoSrt("inicial solta nao e falante", "A: maybe not a speaker.", "A: maybe not a speaker.");
  casoSrt("discurso comum nao e falante", "Well: that is not a caption.", "Well: that is not a caption.");
  casoSrt("parentese comum preserva", "The (borrowed) book is mine.", "The (borrowed) book is mine.");
  casoSrt("sigla em parenteses preserva", "He works for the (FBI) now.", "He works for the (FBI) now.");
  casoSrt("grito maiusculo de uma palavra", "(SCREAMING) Help!", "Help!");

  /* O documento que vai ao libass preserva tags/posicao e recebe o mesmo strip. */
  { static const char assDoc[] =
      "[Script Info]\nPlayResX: 1920\n"
      "[V4+ Styles]\nFormat: Name\nStyle: Default\n"
      "[Events]\nFormat: Start, End, Style, Text\n"
      "Dialogue: 0:00:01.00,0:00:04.00,Default,{\\pos(100,50)}JOHN: Hello.\\NHow are you?\n"
      "Dialogue: 0:00:04.00,0:00:05.00,Default,[DOG BARKING]\n"
      "Dialogue: 0:00:05.00,0:00:06.00,Default,\\u266a La la \\u266a\n"
      "Dialogue: 0:00:06.00,0:00:07.00,Default,{\\p1}m 0 0 l 10 10{\\p0}\n";
    char *doc = legenda_limpar_sdh_ass_documento(assDoc);
    ok(doc && strstr(doc, "{\\pos(100,50)}Hello.\\NHow are you?"), "documento ASS limpa e preserva posicao/\\N");
    ok(doc && !strstr(doc, "JOHN: Hello"), "documento ASS remove rotulo");
    ok(doc && !strstr(doc, "DOG BARKING"), "documento ASS remove evento so de efeito");
    ok(doc && strstr(doc, "La la"), "documento ASS preserva letra de musica");
    ok(doc && strstr(doc, "{\\p1}m 0 0 l 10 10{\\p0}"), "documento ASS preserva desenho vetorial");
    free(doc);
  }

  /* Regressao de memoria: sem \n final cabe no buffer, e um byte 0x01 do
   * arquivo nao vira a sequencia de duas letras \N. */
  { static const char semFim[] =
      "[Script Info]\n[Events]\nFormat: Start, End, Style, Text\n"
      "Dialogue: 0:00:01.00,0:00:04.00,Default,Hello";
    char *doc = legenda_limpar_sdh_ass_documento(semFim);
    ok(doc && strlen(doc) <= strlen(semFim) + 1 && strstr(doc, "Hello\n"), "ASS sem quebra final nao estoura");
    free(doc);
  }
  { static const char controle[] =
      "[Script Info]\n[Events]\nFormat: Start, End, Style, Text\n"
      "Dialogue: 0:00:01.00,0:00:04.00,Default,A\x01" "B\n";
    char *doc = legenda_limpar_sdh_ass_documento(controle);
    ok(doc && strchr(doc, '\x01') && !strstr(doc, "A\\NB"), "byte de controle ASS nao expande");
    free(doc);
  }

  /* No documento ASS, \N e quebra de verdade dentro da anotacao. */
  { static const char assQuebrado[] =
      "[Script Info]\n[Events]\nFormat: Start, End, Style, Text\n"
      "Dialogue: 0:00:01.00,0:00:04.00,Default,Hello [SCENE\\NNOISE] world\n";
    char *doc = legenda_limpar_sdh_ass_documento(assQuebrado);
    ok(doc && strstr(doc, "Hello world") && !strstr(doc, "SCENE") && !strstr(doc, "NOISE"),
       "ASS remove anotacao quebrada por \\N");
    free(doc);
  }

  /* Espaco do dialogo ao redor de uma tag de estilo nao some. */
  { static const char estiloEsp[] =
      "[Script Info]\n[Events]\nFormat: Start, End, Style, Text\n"
      "Dialogue: 0:00:01.00,0:00:04.00,Default,Hello {\\i1}world{\\i0} again\n";
    char *doc = legenda_limpar_sdh_ass_documento(estiloEsp);
    ok(doc && strstr(doc, "Hello {\\i1}world{\\i0} again"), "ASS preserva espaco ao redor de estilo");
    free(doc);
  }

  /* Espacos finais de metadados nao podem virar NUL no meio do documento. */
  { static const char espacos[] =
      "[Script Info]\n[Events]\nFormat: Start, End, Style, Text   \n"
      "Dialogue: 0:00:01.00,0:00:04.00,Default,Hello\n";
    char *doc = legenda_limpar_sdh_ass_documento(espacos);
    ok(doc && strstr(doc, "Format: Start") && strstr(doc, "Dialogue:") && strstr(doc, "Hello"),
       "ASS com espacos finais preserva falas");
    free(doc);
  }

  /* O mesmo filtro vale para o texto simples extraido de Dialogue ASS. */
  { static const char ass[] =
      "[Script Info]\nPlayResX: 1920\nPlayResY: 1080\n"
      "[V4+ Styles]\nFormat: Name, PrimaryColour, Bold, Italic, Alignment\n"
      "Style: Default,&H00FFFFFF,0,0,2\n"
      "[Events]\nFormat: Start, End, Style, Text\n"
      "Dialogue: 0:00:01.00,0:00:04.00,Default,JOHN: Hello.\\N[SCENE NOISE]\n";
    n = legenda_extrair_ass(ass, &v);
    ok(n == 1 && !strcmp(v[0].texto, "Hello."), "ASS Dialogue tem strip");
    if (!(n == 1 && !strcmp(v[0].texto, "Hello.")) && n)
      fprintf(stderr, "  ASS veio [%s]\n", v[0].texto);
    free(v);
  }

  if (falhas) { fprintf(stderr, "legenda_sdh_strip743: %d falha(s)\n", falhas); return 1; }
  printf("legenda_sdh_strip743: ok\n");
  return 0;
}
