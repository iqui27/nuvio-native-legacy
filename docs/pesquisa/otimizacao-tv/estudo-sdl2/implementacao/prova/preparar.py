"""Monta a copia de laboratorio a partir de uma revisao do repositorio.
Uso: python3 preparar.py <repo> <revisao> <destino novo>
Troca pacote, manifesto e ponto de entrada. O resto do codigo fica identico.
"""
from pathlib import Path
import re, subprocess, sys

repo, rev, dest = Path(sys.argv[1]).resolve(), sys.argv[2], Path(sys.argv[3]).resolve()
aqui = Path(__file__).resolve().parent
dest.mkdir(mode=0o700)
tar = subprocess.Popen(['git', '-C', str(repo), 'archive', rev, 'src', 'android', 'tools', 'deploy/app', 'assets', 'rust'],
                       stdout=subprocess.PIPE)
subprocess.run(['tar', 'xf', '-', '-C', str(dest)], stdin=tar.stdout, check=True)
assert tar.wait() == 0

def trocar(arq, pares):
    p = dest / arq
    s = p.read_text()
    for a, b in pares:
        assert s.count(a) == 1, (arq, a, s.count(a))
        s = s.replace(a, b)
    p.write_text(s)

(dest / 'src/provaqa.c').write_text((aqui / 'provaqa.c').read_text())
trocar('android/app/src/main/cpp/CMakeLists.txt', [
    ('EXCLUDE REGEX "/(video_tizen|video_tpk|tpk)\\\\.c$")',
     'EXCLUDE REGEX "/(video_tizen|video_tpk|tpk|main|home)\\\\.c$")')])
# Unico acrescimo ao codigo do produto: focar uma linha de Ajustes pelo rotulo.
with (dest / 'src/ajustes.c').open('a') as f:
    f.write('''
int prova_ajuste_focar(const char *rotulo) {
  montarTela();
  for (int i = 0; i < AJ_N_TELA; i++) {
    int op = TELA[i].op;
    if (TELA[i].tipo != IT_OPC || op < 0 || op >= AJ_N || !OPCOES[op].rotulo || strcmp(OPCOES[op].rotulo, rotulo)) continue;
    focarOpcao(op);
    scrollY = velY = 0.0f;
    return 1;
  }
  return 0;
}
''')
trocar('android/app/build.gradle.kts', [
    ('applicationId = "space.nuvio.nativelegacy"', 'applicationId = "space.nuvio.nativelegacy.provasdl"'),
    ('versionName = versao\n', 'versionName = "$versao-provasdl-campo"\n'),
    ('manifestPlaceholders["rotulo"] = "@string/app_name"', 'manifestPlaceholders["rotulo"] = "Nuvio Ensaio SDR"')])

m = dest / 'android/app/src/main/AndroidManifest.xml'
s = re.sub(r'<!--.*?-->', '', m.read_text(), flags=re.S)
s = s.replace('xmlns:android="http://schemas.android.com/apk/res/android"',
              'xmlns:android="http://schemas.android.com/apk/res/android" xmlns:tools="http://schemas.android.com/tools"', 1)
for perm in ('android.permission.INTERNET', 'android.permission.RECORD_AUDIO', 'android.permission.REQUEST_INSTALL_PACKAGES',
             'com.android.providers.tv.permission.READ_EPG_DATA', 'com.android.providers.tv.permission.WRITE_EPG_DATA'):
    a = f'<uses-permission android:name="{perm}" />'
    assert s.count(a) == 1, perm
    s = s.replace(a, a.replace(' />', ' tools:node="remove" />'))
s, n = re.subn(r'<activity-alias\b.*?</activity-alias>', '', s, flags=re.S)
assert n, 'sem aliases do launcher'
i, j = s.index('<activity\n'), s.index('</activity>')
s = s[:i] + re.sub(r'<intent-filter>.*?</intent-filter>', '', s[i:j], flags=re.S) + s[j:]
s = re.sub(r'<service\b[^>]*?/>', '', s, flags=re.S)
s = s.replace('android:usesCleartextTraffic="true"', 'android:usesCleartextTraffic="false"')
m.write_text(s)
print('copia pronta', dest, subprocess.check_output(['git', '-C', str(repo), 'rev-parse', rev], text=True).strip())
