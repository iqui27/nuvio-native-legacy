// Session transport fixtures retain one profile generation and no logo assets.
#include "stub_perfisessao.h"
void perfis_invalidar_sessao(void) {}
void dados_sincronizar_logo(void) {}
// Mach-O: weak_import indefinido falha o link estatico neste toolchain; os
// dublês fracos abaixo satisfazem as importacoes opcionais de sessao.c sem
// esvaziar a prova — o que esta sob teste e a corrida do estado da sessao,
// nao a invalidacao de caches de autorizacao nem o sinal de cancelamento.
__attribute__((weak)) int rede_deve_parar(void) { return 0; }
__attribute__((weak)) void farol_fileiras_usuario_esquecer(void) {}
void trava_invalidar_autorizacoes(void) {}
