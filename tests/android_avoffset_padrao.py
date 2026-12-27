"""The Android audio delay ships ON by default, and one switch turns it off.

The Kotlin constant, the C define and tools/android.sh must agree: with one on
and the other off the row shows and does nothing, or the renderer shifts frames
nobody asked for. No Gradle, NDK or device here: the shell line is executed and
the two Gradle expressions and the CMake default are read from the files.
"""
from pathlib import Path
import os
import re
import subprocess

root = Path(__file__).resolve().parent.parent
gradle = (root / 'android/app/build.gradle.kts').read_text()
cmake = (root / 'android/app/src/main/cpp/CMakeLists.txt').read_text()
shell = (root / 'tools/android.sh').read_text()
fonte = (root / 'src/video_android.c').read_text()

exprs = re.findall(
    r'if \(\(findProperty\("nuvio\.audioDelayExperiment"\) as String\?\) == "(\w+)"\) "(\w+)" else "(\w+)"', gradle)
assert len(exprs) == 2, exprs


def valor(expr, prop):
    igual, sim, nao = expr
    return {'true': True, 'ON': True, 'false': False, 'OFF': False}[sim if prop == igual else nao]


for prop, esperado in ((None, True), ('1', True), ('0', False)):
    assert [valor(e, prop) for e in exprs] == [esperado] * 2, (prop, exprs)

assert re.search(r'set\(NV_ANDROID_AUDIO_DELAY_EXPERIMENT ON CACHE BOOL', cmake)
assert re.search(r'if\(NV_ANDROID_AUDIO_DELAY_EXPERIMENT\)\s+target_compile_definitions\(main PRIVATE '
                 r'NV_ANDROID_AUDIO_DELAY_EXPERIMENT=1\)', cmake)
# Turned off, CMake defines nothing: the core must then be inert.
assert re.search(r'#ifndef NV_ANDROID_AUDIO_DELAY_EXPERIMENT\n#define NV_ANDROID_AUDIO_DELAY_EXPERIMENT 0\n', fonte)

linhas = '\n'.join(l for l in shell.splitlines()
                   if 'audioDelayExperiment' in l and not l.lstrip().startswith('#'))
assert linhas.count('audioDelayExperiment') == 1, linhas
for var, prop in ((None, '1'), ('1', '1'), ('0', '0')):
    env = {k: v for k, v in os.environ.items() if k != 'NV_ANDROID_AUDIO_DELAY_EXPERIMENT'}
    if var is not None:
        env['NV_ANDROID_AUDIO_DELAY_EXPERIMENT'] = var
    saida = subprocess.run(['bash', '-c', 'GR=(); ' + linhas + '\nprintf "%s\\n" "${GR[@]}"'],
                           env=env, check=True, capture_output=True, text=True).stdout.strip()
    assert saida == '-Pnuvio.audioDelayExperiment=' + prop, (var, saida)

# The AudioTrack alone says whether the delay is available. AudioSyncTap reports
# "no format" for big-endian PCM, which Media3 plays through a normal PCM track:
# its status in this call would hide the row. JNI binds by name only, so the two
# sides must also carry the same arguments.
player = (root / 'android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt').read_text()
tipos = {'Int': 'jint', 'Boolean': 'jboolean'}
kt = re.search(r'external fun nativeAudioSaidaModo\(([^)]*)\)', player).group(1)
c = re.search(r'NvPlayer_nativeAudioSaidaModo\(JNIEnv \*env, jclass cls,([^)]*)\)', fonte).group(1)
kt = [(tipos[t], n) for n, t in re.findall(r'(\w+): (\w+)', kt)]
assert kt == re.findall(r'(\w+) (\w+)', c), (kt, c)
assert [n for _, n in kt] == ['geracao', 'pcmSaida', 'offload', 'tunneling'], kt
chamadas = re.findall(r'(?<!fun )nativeAudioSaidaModo\((.*?)\)\n', player, re.S)
assert len(chamadas) == 2 and not any('audioFormato' in x for x in chamadas), chamadas

# The offset is Android only: no other build may receive the switch.
for outro in ('src/video_tpk.c', 'src/video_mpv.c', 'src/video.c', 'src/faixas.c'):
    assert 'NV_ANDROID_AUDIO_DELAY_EXPERIMENT' not in (root / outro).read_text(), outro

print('android_avoffset_padrao: PASS')
