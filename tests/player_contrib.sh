#!/usr/bin/env bash
# As duas entradas do player compartilham a mesma decisao, sem fila real.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/player-contrib.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
sed -n '/^static int contribDialogo =/,/^static Uint32 contribDesde =/p; /^static void contribResponder(/,/^}/p; /^static void contribPonteiroAcao(int i, int b) {/,/^}/p' src/player.c > "$tmp/dialogo.inc"
sed -n '/^  if (contribDialogo && !ehCanal()) {$/,/^  }$/p' src/player.c > "$tmp/teclas.inc"
cat > "$tmp/teste.c" <<'C'
#include "intro.h"
#include <assert.h>
#include <stdint.h>
typedef uint32_t Uint32;
static Uint32 agora;
static int permitido = 1, vigente = 1, fila, tom;
enum { PLR_TOM_FEITO, PLR_TOM_INFO, PLR_TOM_FALHA };
#define i18n(s) (s)
#define player_toast_ex(msg,ms,icone,t) (tom=(t))
static Uint32 SDL_GetTicks(void) { return agora; }
static int ajustes_intro_envio(void) { return permitido; }
int intro_confirmar_aniskip(const IntroAlvoAni *alvo) {
  assert(alvo->skipId[0]);
  return vigente;
}
int intro_contrib_enviar(const IntroContribEnvio *p) {
  assert(p->iniMs==10000 && p->fimMs==100000);
  fila++;
  return 1;
}
static int votos, votoPerfil = -1, votoValor;
int perfis_ativo(void) { return 3; }
int intro_voto_aniskip_enviar(const IntroAlvoAni *alvo, int perfil, int voto) {
  assert(alvo && alvo->skipId[0]);
  votos++;
  votoPerfil = perfil;
  votoValor = voto;
  return 1;
}
#include "dialogo.inc"
enum { SDLK_LEFT, SDLK_UP, SDLK_RIGHT, SDLK_DOWN, SDLK_RETURN, SDLK_KP_ENTER,
       SDLK_SPACE, SDLK_ESCAPE, SDLK_AC_BACK, SDLK_BACKSPACE, SDLK_DELETE };
static int ehCanal(void) { return 0; }
static void tecla(int k, int repetir) {
  struct { struct { int repeat; } key; } evento = {{repetir}}, *e = &evento;
#include "teclas.inc"
}

int main(void) {
  contribPend.iniMs=10000;
  contribPend.fimMs=100000;
  contribAlvo.skipId[0]='a';
  contribDialogo=1;
  tecla(SDLK_LEFT,0);
  tecla(SDLK_RETURN,0);
  contribPonteiroAcao(0,0);
  assert(!contribDialogo && fila==1 && tom==PLR_TOM_FEITO);
  contribDialogo=1;
  vigente=0;
  contribPonteiroAcao(0,0);
  assert(!contribDialogo && fila==1 && tom==PLR_TOM_FALHA);
  contribDialogo=1;
  tecla(SDLK_KP_ENTER,0);
  assert(!contribDialogo && fila==1);
  vigente=1;
  contribDialogo=1;
  tecla(SDLK_RETURN,1);
  assert(!contribDialogo && fila==1);
  contribDialogo=1;
  tecla(SDLK_RIGHT,0);
  tecla(SDLK_SPACE,0);
  assert(!contribDialogo && fila==1);
  vigente=0;
  // Uma contribuicao de capitulo local nao depende de um alvo AniSkip.
  contribAlvo=(IntroAlvoAni){0};
  contribDialogo=1;
  contribPonteiroAcao(0,0);
  assert(fila==2 && tom==PLR_TOM_FEITO);
  contribDialogo=1;
  contribPonteiroAcao(1,0);
  assert(!contribDialogo && fila==2);
  contribDialogo=1;
  permitido=0;
  contribResponder(1);
  assert(fila==2);
  permitido=1;
  contribDialogo=1;
  agora=CONTRIB_PRAZO_MS+1;
  contribPonteiroAcao(0,0);
  assert(!contribDialogo && fila==2);

  // Modo correcao: a mesma confirmacao vai para a fila de voto, nunca para a
  // fila de novo marcador, com o perfil local que confirmou e voto negativo.
  agora=0;
  vigente=1;
  contribAlvo.skipId[0]='a';
  contribModo=CONTRIB_MODO_VOTO;
  contribDialogo=1;
  contribPonteiroAcao(0,0);
  assert(!contribDialogo && votos==1 && votoPerfil==3 && votoValor==INTRO_VOTO_NEGATIVO && fila==2);
  contribModo=CONTRIB_MODO_VOTO;
  contribDialogo=1;
  vigente=0;
  contribPonteiroAcao(0,0);
  assert(votos==1 && fila==2 && tom==PLR_TOM_FALHA);
  vigente=1;
  contribModo=CONTRIB_MODO_ENVIO;
}
C
cc -std=c11 -Wall -Wextra -Isrc "$tmp/teste.c" -o "$tmp/teste"
"$tmp/teste"
echo "PASS player_contrib"
