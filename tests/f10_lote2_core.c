#include "juntosmotor.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int registrar(void *u, const char *json) {
  snprintf(u, 512, "%s", json);
  return 0;
}

int main(void) {
  static JsMotor m;
  JsPlayer player = {0};
  JsMsg msg;
  char envio[512] = "";
  jsm_iniciar(&m, "a", "linux", "2.1", 'A', &player, registrar, envio);
  const char *sala = "{\"t\":\"sala\",\"seq\":1,\"controleEm\":24000,"
    "\"rel\":{\"estado\":\"esperando\",\"esperando\":[\"r\"],\"prazo\":12000},"
    "\"membros\":[{\"id\":\"a\",\"anf\":true,\"on\":true},{\"id\":\"r\",\"on\":true},"
    "{\"id\":\"b\",\"infantil\":true}]}";
  assert(jsp_ler(sala, &msg, &m.sala) == JSM_SALA);
  assert(m.sala.rel.estado == JSE_ESPERANDO && m.sala.nEsperando == 1);
  assert(!strcmp(m.sala.esperando[0], "r") && m.sala.prazo == 12000);
  assert(m.sala.controleEm == 24000 && m.sala.m[2].infantil && !m.sala.m[0].infantil);
  m.temSala = 1;
  assert(jsm_moderar(&m, "r", 0) < 0 && jsm_moderar(&m, "r", 1) < 0 && !envio[0]);
  m.conectado = 1;
  assert(!jsm_moderar(&m, "a", 1) && !jsm_moderar(&m, "b", 0));
  assert(!jsm_moderar(&m, "ausente", 0) && !envio[0]);
  assert(jsm_moderar(&m, "r", 0) == 1 && !strcmp(envio, "{\"t\":\"anfitriao\",\"quem\":\"r\"}"));
  assert(jsm_moderar(&m, "r", 1) == 1 && !strcmp(envio, "{\"t\":\"remover\",\"quem\":\"r\"}"));
  assert(m.sala.n == 3 && jsm_sou_anfitriao(&m)); // só o snapshot confirma
  assert(jsp_moderar(envio, 5, "r", 1) <= 0);
  m.sala.m[0].anf = 0;
  assert(!jsm_moderar(&m, "r", 1) && !jsm_moderar(&m, "r", 0));
  jsm_receber(&m, "{\"t\":\"membro\",\"id\":\"r\",\"infantil\":true}", 12);
  assert(jsm_membro(&m, "r")->infantil);
  puts("F10 L2: moderacao, espera, transferencia e perfil infantil OK");
  return 0;
}
