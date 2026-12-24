#!/usr/bin/env python3
"""Check Android downmix is a separate, opt-in preference from DTS output."""
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
src = (ROOT / "src/ajustes.c").read_text()


def function(name):
    match = re.search(r"^(?:static )?int " + name + r"\([^)]*\) \{", src, re.M)
    assert match, name
    return src[match.start():src.index("\n}\n", match.end()) + 3]


assert re.search(r"AJ_KIT_HOME_REMOVER,\n\s*//[^\n]*append-only\.\n\s*AJ_ANDROID_ESTEREO,", src), "downmix append-only depois de AJ_KIT_HOME_REMOVER; enums novos entram DEPOIS dele, nao antes de AJ_N"
assert '"androidStereoDownmixLocal"' in src
assert 'ESC("Downmix estéreo Android", V_LIGA, 2)' in src
assert 'AJ_ANDROID_ESTEREO' in (ROOT / "src/ajustes_ux_tela.inc").read_text()
assert '#if defined(NV_ANDROID) || defined(AJUSTES_TESTE)' in (ROOT / "src/ajustes_ux_tela.inc").read_text()
assert '#if !defined(NV_ANDROID) && !defined(AJUSTES_TESTE)\n  if (op == AJ_ANDROID_ESTEREO) return 1;' in src

# The existing DTS option and its platform values/key remain independent.
dts_values = re.search(
    r'#ifdef NV_TPK\nstatic const char \*V_DTS_SAIDA\[\] = \{([^}]*)\};\n#define N_DTS_SAIDA 3\n#else\n(?://[^\n]*\n)?'
    r'static const char \*V_DTS_SAIDA\[\] = \{([^}]*)\};\n#define N_DTS_SAIDA 4',
    src,
)
assert dts_values and dts_values.group(2).strip() == '"Original", "Estéreo (AAC)", "5.1 (Dolby Digital)", "Desligado"'
assert re.search(r'ESC\("DTS convertido em",\s*V_DTS_SAIDA,\s*N_DTS_SAIDA\)', src)
assert '"dtsLgLocal"' in src and '"dtsTpkLocal"' in src

# Night mode must see the original multichannel PCM before the stereo matrix;
# otherwise its centre-dialogue boost is lost when both options are enabled.
player = (ROOT / "android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt").read_text()
assert 'arrayOf(r.noite, stereoDownmixProcessor(), r.proc)' in player

enum_start = src.index("typedef enum {")
enum_end = src.index("} OpcaoId;", enum_start) + len("} OpcaoId;")
enum = src[enum_start:enum_end]
defaults = ROOT / "src/ajustes_ux_padrao.inc"
default_tokens = set(re.findall(r"\b[A-Z][A-Z0-9_]*\b", defaults.read_text()))
default_macros = "\n".join(
    f"#define {token} 0"
    for token in sorted(default_tokens)
    if token not in {"NV_ANDROID", "NV_TPK"} and not token.startswith("AJ_")
)

test_c = r'''
#include <stdio.h>
#define NV_ANDROID 1
#define AJ_TEMA_DINAMICA 0
''' + default_macros + "\n" + enum + f'''
static int valor[AJ_N] = {{
#include "{defaults}"
}};
static int lig(int op) {{ return valor[op] == 0; }}
''' + function("ajustes_android_estereo") + r'''
int main(void) {
  if (valor[AJ_ANDROID_ESTEREO] != 1 || ajustes_android_estereo()) return 1;
  for (int dts = 0; dts <= 1; dts++) {
    valor[AJ_DTS_AC3] = dts;
    if (ajustes_android_estereo()) return 2;
    valor[AJ_ANDROID_ESTEREO] = 0;
    if (!ajustes_android_estereo() || valor[AJ_DTS_AC3] != dts) return 3;
    valor[AJ_ANDROID_ESTEREO] = 1;
  }
  puts("Android downmix is off by default; DTS values 0/1 are preserved; independent opt-in enables it");
  return 0;
}
'''

with tempfile.TemporaryDirectory() as directory:
    source = Path(directory) / "test.c"
    binary = Path(directory) / "test"
    source.write_text(test_c)
    subprocess.run(["cc", "-Wall", "-Werror", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)

print("ajustes_dts_android: passed")
