#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags=(-DNV_MP4_BD_TEST)
if [[ ${SANITIZE:-0} == 1 ]]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [[ $(uname -s) == Darwin ]]; then
 cc ${flags[@]+"${flags[@]}"} -std=c11 -D_GNU_SOURCE -Wall -Wextra -Werror -Isrc \
  -D__real_clock_gettime=clock_gettime -c tests/dts_playback.c -o "$tmp/fixture.o"
 cc ${flags[@]+"${flags[@]}"} -std=c11 -D_GNU_SOURCE -DNV_DTS_WEBOS_RECOVERY -DDTS_PLAYBACK_TEST_HOOKS -Wall -Wextra -Werror -Isrc \
  -Dclock_gettime=__wrap_clock_gettime "$tmp/fixture.o" src/dts/dts_playback.c src/js.c src/linguas.c src/audioinfo.c -pthread -lm -o "$tmp/test"
else
 cc ${flags[@]+"${flags[@]}"} -std=c11 -D_GNU_SOURCE -DNV_DTS_WEBOS_RECOVERY -DDTS_PLAYBACK_TEST_HOOKS -Wall -Wextra -Werror -Isrc tests/dts_playback.c src/dts/dts_playback.c src/js.c src/linguas.c src/audioinfo.c -pthread -lm -Wl,--wrap=clock_gettime -o "$tmp/test"
fi
for scenario in mp4-hdr10-ac3 mp4-hdr10-eac3 url-limit url-limit-dv receiver-optin;do "$tmp/test" "$scenario";done
for scenario in latedv ext-quiet ext-match-stop ext-relieve ext-swap ext-reject ext-seamless refilldecoderace refillrecoverrace refillrecovery refillrace refillracepause refillraceaudio refill refillfull refilltimeout refillblocked refilleof refillpause refillseek refillaudio refillcancel resumeseek seekfallback seamlesschain seamlessformat seamlesscancel seamlesspaused seamlessseek seamlessaudio seamlessaudioat seamlessaudiofallback seamlessfallback seamlesslatest timestamp timestampbound timestampprogress timestampopenfail timestampcancel timestamppause timestampdv timestampseek timestampaudio preparefail pause resumeload backpressure delayedid cancel seek seeksegment pausedseek pacing ordinal filtered ambiguous nometadata audio audioerror eof eoferror pausedreload eofpause overflow subtitles subflood reordered core nocore volume cpu pausedcore controls stallpaced stallrecover stallbound stallnoclock stalltransient stallpause stallseek stallpausedseek stallrecovernoclock stallrecovercancel stallseeknoclock stallrecoverunloaded sustained; do
 "$tmp/test" "$scenario"
done
DV7_OFF=1 "$tmp/test" buffer
for scenario in dv-startup-no-dts hd-umbrella dv-subtype stallseekbudget stallprogressbudget stallrefillbudget stallinternalbudget; do
 "$tmp/test" "$scenario"
done
