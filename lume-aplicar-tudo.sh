#!/usr/bin/env bash
# Aplica TODO o trabalho da Lume no teu fork, na ordem certa.
#
# Uso (na pasta onde descarregaste os 3 ficheiros abaixo):
#   git clone https://github.com/ShangEnjoyer/nuvio-native-legacy.git
#   cd nuvio-native-legacy
#   bash ../lume-aplicar-tudo.sh      # (ou o caminho onde guardaste)
#   git push
#
# Ficheiros necessarios ao lado deste script (5):
#   lume-completo.mbox  lume-fase9-detalhe-marca.patch  lume-fase10-marca-testes.patch  lume-fase11-calendario.patch  lume-fase8-limpeza.sh
set -euo pipefail
AQUI="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
for f in lume-completo.mbox lume-fase9-detalhe-marca.patch lume-fase10-marca-testes.patch lume-fase11-calendario.patch lume-fase8-limpeza.sh; do
  [ -f "$AQUI/$f" ] || { echo "falta $f ao lado deste script ($AQUI)"; exit 1; }
done
git rev-parse --show-toplevel >/dev/null 2>&1 || { echo "corre isto dentro do clone do teu fork"; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "ha alteracoes por gravar; faz commit ou stash primeiro"; exit 1; }
git config user.email >/dev/null 2>&1 || git config user.email "lume@local"
git config user.name  >/dev/null 2>&1 || git config user.name  "Lume"
git am --quiet "$AQUI/lume-completo.mbox"            # fases 1 a 7 (logo, extras, legibilidade, APK)
git am --quiet "$AQUI/lume-fase9-detalhe-marca.patch" # detalhe + nome Lume nos textos
git am --quiet "$AQUI/lume-fase10-marca-testes.patch" # marca em ingles + testes
git am --quiet "$AQUI/lume-fase11-calendario.patch"   # calendario: texto maior + capas
bash "$AQUI/lume-fase8-limpeza.sh"                    # limpeza (Samsung/LG, evidencias...)
echo
echo "Feito. Agora: git push   e depois, no GitHub: Actions -> Build APK Android (Lume) -> Run workflow"
