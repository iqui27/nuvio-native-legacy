// Prova a mascara do log na tela (mascarar, estatica em registro.c) contra
// vazamento de credenciais: userinfo (`usuario:senha@`), query com segredo e
// casos sem segredo que devem continuar legiveis. Inclui a TU real e chama a
// funcao estatica diretamente; as secoes nao referenciadas sao cortadas pelo
// linker (-ffunction-sections + gc), entao o harness nao precisa das
// dependencias de SDL/gfx do modulo inteiro.
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void mascarar(char *s);
#define main main_nao_usado
#include "../src/registro.c"
#undef main

static void caso(const char *entrada, const char *naoPode, const char *temQue) {
  char buf[1024];
  snprintf(buf, sizeof buf, "%s", entrada);
  mascarar(buf);
  if (naoPode) assert(!strstr(buf, naoPode));
  if (temQue) assert(strstr(buf, temQue) != NULL);
}

int main(void) {
  // userinfo: credencial classica de painel IPTV na autoridade da URL
  caso("[video] falhou http://usuario:senha123@iptv.example.com:8080/live/123.m3u8",
       "senha123", "http://iptv.example.com:8080/");
  caso("[video] falhou http://usuario:senha123@iptv.example.com:8080/live/123.m3u8",
       "usuario:senha123", NULL);
  // userinfo sem senha tambem e identificador pessoal
  caso("[net] http://meuusuario@host.example/x/y", "meuusuario@", "http://host.example/");
  // query com credencial ja era mascarada e tem de continuar
  caso("[xt] http://painel.example:8080/get.php?username=abc&password=segredo",
       "segredo", "http://painel.example:8080/");
  // url limpa mantem esquema+host e so perde o caminho
  caso("[aio] http://cdn.example.com/posters/tt123.jpg ok", "tt123", "http://cdn.example.com/");
  // texto sem url passa intacto
  { char b[64]; snprintf(b, sizeof b, "%s", "[core] tudo certo"); mascarar(b);
    assert(!strcmp(b, "[core] tudo certo")); }
  // duas urls na mesma linha
  { char b[512];
    snprintf(b, sizeof b, "[x] http://u:p@a.example/seg1 e http://u:p@b.example/seg2");
    mascarar(b);
    assert(!strstr(b, "seg1") && !strstr(b, "u:p")); }
  printf("registro_mascara: userinfo/query mascarados, host preservado PASS\n");
  return 0;
}
