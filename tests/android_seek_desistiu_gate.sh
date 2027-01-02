#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
kt=android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt
c=src/video_android.c
grep -q 'EV_SEEK_DESISTIU = 13' "$kt"
grep -q 'EV_SEEK_DESISTIU = 13' "$c"
grep -A14 'source ignores Range, not seekable' "$kt" | grep -q 'ev(EV_SEEK_DESISTIU, geracaoNative'
grep -q 'avisarRetomadaSemRange(p: ExoPlayer' "$kt"
grep -A12 'avisarRetomadaSemRange(p: ExoPlayer' "$kt" | grep -q 'confirmarRetomada(geracaoNative, false)'
grep -q 'aplicarFracao(p); avisarRetomadaSemRange(p, minha); return' "$kt"
grep -A2 'Player.STATE_READY ->' "$kt" | grep -q 'avisarRetomadaSemRange(p, minha)'
grep -A5 'case EV_SEEK_DESISTIU' "$c" | grep -q 'seekDesistiu = 1'
grep -q 'video_seek_desistiu(void) { return seekDesistiu; }' "$c"
grep -q 'seekGeracao != fonteAcaoGeracao' src/player.c
grep -q 'recusou = recusou || vooDesistiu' src/player.c
grep -q 'vooDesistiu = 1' src/player.c
grep -q 'seekProtegido = 1' src/player.c
grep -A6 'if (recusou && !seekProtegido)' src/player.c | grep -q 'recomecoPedido = 1'
grep -A6 'if (recusou && !seekProtegido)' src/player.c | grep -q 'recomecoArmar()'
grep -B5 'Não foi possível pular para esse ponto' src/player.c | grep -q 'seekAvisado = 1'
echo "android_seek_desistiu_gate: PASS"
