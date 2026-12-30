#!/usr/bin/env bash
# Testa a fronteira de proveniência pela CLI, sem baixar pacotes.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
commit=$(git rev-parse --verify 'refs/tags/v2.1.0^{commit}')

check_report() {
    local sha=$1 expected=$2
    printf '{"version":"2.1.0","dirty":false,"ensaio":false,"commit":"%s"}\n' "$sha" > "$tmp/verification.json"
    if python3 -I tools/kit-21.py "$tmp/samsung" --montar "$tmp" "$tmp/kit" > "$tmp/log" 2>&1; then
        echo "Montagem inesperada com Samsung ausente" >&2
        exit 1
    fi
    grep -Fq "$expected" "$tmp/log" || { cat "$tmp/log" >&2; exit 1; }
    test ! -e "$tmp/kit"
}

check_report "364c95f2a8ac2564ad346c55d92503c2e6aecac0" "commit LG/Android deve corresponder"
check_report "$(git rev-parse 'refs/tags/v2.1.0')" 'commit LG/Android deve corresponder'
check_report "${commit:0:12}" 'commit LG/Android deve corresponder'
check_report '' 'commit LG/Android deve corresponder'
# Só o SHA completo da tag deve avançar até a cópia do primeiro anexo.
check_report "$commit" "$tmp/samsung/"
