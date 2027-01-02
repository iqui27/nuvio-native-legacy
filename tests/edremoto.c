#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#include "edremoto.h"
#include "parear.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef __APPLE__
#include <unistd.h>  /* mkdtemp */
#endif

static time_t gAgora = 1700000000;
static time_t mockAgora(void) { return gAgora; }

int main(void) {
  char tmpTemplate[] = "/tmp/nuvio-edremoto-XXXXXX";
  char *tmp = mkdtemp(tmpTemplate);
  char c1[32] = "", c2[32] = "", limpo[128] = "";
  time_t exp1 = 0, exp2 = 0;

  assert(tmp != NULL);
  setenv("NUVIO_DADOS", tmp, 1);

  edremoto_reiniciar_estado();
  edremoto_definir_agora(mockAgora);
  assert(edremoto_ativo() == 0);

  // 1. 48h XXXX-XXXX code generation & expiring previous code
  assert(edremoto_gerar_codigo(c1, sizeof c1, &exp1) == 1);
  assert(strlen(c1) == 9 && c1[4] == '-');
  assert(parear_edremoto_codigo_valido(c1) == 1);
  assert(exp1 == gAgora + 48 * 3600);
  assert(edremoto_ativo() == 1);

  // Generating a second code invalidates c1 immediately
  assert(edremoto_gerar_codigo(c2, sizeof c2, &exp2) == 1);
  assert(strcmp(c1, c2) != 0);
  assert(edremoto_resgatar_codigo(c1) == 0);
  assert(edremoto_resgatar_codigo(c2) == 1);
  // One-time token: second redemption fails
  assert(edremoto_resgatar_codigo(c2) == 0);

  // Expiry after 48h TTL
  gAgora = exp2;
  assert(edremoto_ativo() == 0);
  assert(edremoto_aplicar_lote("{\"ordem\":[\"ch1\"]}", 1) == 0);
  puts("ok   48h XXXX-XXXX code generation, one-time redeem, and expiry");

  // 2. Make-beautiful normalization rules
  assert(edremoto_embelezar_nome("BR | ESPN BRASIL [4K FHD]", limpo, sizeof limpo) == 1);
  assert(!strcmp(limpo, "ESPN Brasil"));
  assert(edremoto_embelezar_nome("[PT] TELECINE ACTION (FHD)", limpo, sizeof limpo) == 1);
  assert(!strcmp(limpo, "Telecine Action"));
  assert(edremoto_embelezar_nome("HBO HD", limpo, sizeof limpo) == 1);
  assert(!strcmp(limpo, "HBO"));
  puts("ok   Make-beautiful channel name cleanup");

  // 3. Staged Commit mode (autoCommit = 0)
  gAgora = 1700001000;
  assert(edremoto_gerar_codigo(c1, sizeof c1, &exp1) == 1);
  assert(edremoto_ativo() == 1);

  {
    const char *lote =
      "{"
      "  \"embelezar\": true,"
      "  \"edicoes\": ["
      "    {\"id\":\"ch1\", \"nome\":\"BR | ESPN BRASIL [4K]\", \"logo\":\"https://cdn.example/espn.png\"},"
      "    {\"id\":\"ch2\", \"nome\":\"[PT] HBO HD\", \"logo\":\"https://cdn.example/hbo.png\"},"
      "    {\"id\":\"ch3\", \"nome\":\"TNT [HEVC]\"}"
      "  ],"
      "  \"ordem\": [\"ch3\", \"ch1\", \"ch2\"],"
      "  \"ocultar\": [\"ch2\"]"
      "}";
    EdremotoCanalEdicao ed;
    char ids[8][96];
    // Wrong code rejected cleanly
    assert(edremoto_aplicar_lote("{\"codigo\":\"AAAA-AAAA\",\"ocultar\":[\"ch1\"]}", 1) == 0);

    // Stage without autoCommit -> pending edits exist, committed state untouched
    assert(edremoto_aplicar_lote(lote, 0) == 1);
    assert(edremoto_pendentes() > 0);
    assert(edremoto_obter_edicao("ch1", &ed) == 0);

    // Commit applies all changes and writes to disk
    assert(edremoto_commit() == 1);
    assert(edremoto_pendentes() == 0);
    assert(edremoto_obter_edicao("ch1", &ed) == 1);
    assert(!strcmp(ed.nome, "ESPN Brasil"));
    assert(!strcmp(ed.logo, "https://cdn.example/espn.png"));
    assert(ed.oculto == 0);

    assert(edremoto_obter_edicao("ch2", &ed) == 1);
    assert(!strcmp(ed.nome, "HBO"));
    assert(ed.oculto == 1);

    assert(edremoto_obter_edicao("ch3", &ed) == 1);
    assert(!strcmp(ed.nome, "TNT"));

    assert(edremoto_ordem(ids, 8) == 3);
    assert(!strcmp(ids[0], "ch3") && !strcmp(ids[1], "ch1") && !strcmp(ids[2], "ch2"));
    puts("ok   Staged Commit mode reorder/hide/rename/logo/beautify");
  }

  // 4. Discard staged edit does not clobber committed state
  {
    EdremotoCanalEdicao ed;
    assert(edremoto_aplicar_lote("{\"edicoes\":[{\"id\":\"ch1\",\"nome\":\"NaoSalvo\"}]}", 0) == 1);
    assert(edremoto_pendentes() > 0);
    assert(edremoto_descartar() == 1);
    assert(edremoto_pendentes() == 0);
    assert(edremoto_obter_edicao("ch1", &ed) == 1);
    assert(!strcmp(ed.nome, "ESPN Brasil"));
    puts("ok   Uncommitted staged edits discarded cleanly");
  }

  // 5. Auto-commit mode + persistence across reload + session termination
  {
    char loteAuto[512];
    EdremotoCanalEdicao ed;
    snprintf(loteAuto, sizeof loteAuto,
             "{\"codigo\":\"%s\",\"mostrar\":[\"ch2\"],\"edicoes\":[{\"id\":\"ch3\",\"nome\":\"TNT Brasil\"}]}",
             c1);
    assert(edremoto_aplicar_lote(loteAuto, 1) == 1);
    assert(edremoto_pendentes() == 0);
    assert(edremoto_aplicar_lote("{\"edicoes\":[{\"id\":\"ch1\",\"nome\":\"Pendente\"}]}", 0) == 1);
    int pendentesAntes = edremoto_pendentes();
    assert(pendentesAntes > 0);

    edremoto_encerrar();
    assert(edremoto_ativo() == 0);
    assert(edremoto_pendentes() == pendentesAntes);
    assert(edremoto_obter_pendencia("ch1", &ed) == 1 && !strcmp(ed.nome, "Pendente"));
    assert(edremoto_resgatar_codigo(c1) == 0);

    // Simulate restart: reload from disk
    edremoto_reiniciar_estado();
    edremoto_definir_agora(mockAgora);
    assert(edremoto_ativo() == 0);
    assert(edremoto_obter_edicao("ch2", &ed) == 1 && ed.oculto == 0);
    assert(edremoto_obter_edicao("ch3", &ed) == 1 && !strcmp(ed.nome, "TNT Brasil"));
    puts("ok   Auto-commit mode persists across restart and encerrar() locks code");
  }

  // 6. Renomear ou ocultar nao tira o canal do lugar; so a ordem explicita conta
  {
    char ids[8][96];
    assert(edremoto_aplicar_lote("{\"edits\":[{\"id\":\"solto\",\"nome\":\"Solto\"}]}", 1) == 0);   // sem sessao
    char cod[16]; time_t exp = 0;
    assert(edremoto_gerar_codigo(cod, sizeof cod, &exp) == 1);
    assert(edremoto_aplicar_lote("{\"edits\":[{\"id\":\"solto\",\"nome\":\"Solto\"}]}", 1) == 1);
    assert(edremoto_ordem(ids, 8) == 3);
    assert(edremoto_aplicar_lote("{\"ordem\":[\"solto\"]}", 1) == 1);
    assert(edremoto_ordem(ids, 8) == 4 && !strcmp(ids[0], "solto") && !strcmp(ids[1], "ch3"));
    edremoto_encerrar();
    puts("ok   Rename and hide keep the channel in place");
  }

  printf("edremoto: PASS\n");
  return 0;
}
