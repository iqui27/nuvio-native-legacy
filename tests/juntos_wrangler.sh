#!/bin/bash
# A seleção da ferramenta não pode baixar nada ou iniciar um servidor.
set -euo pipefail
cd "$(dirname "$0")/.."
source tests/servidor_local.sh
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-wrangler.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
unset NUVIO_WRANGLER NUVIO_WRANGLER_VERSION
export NUVIO_NPX_CACHE="$tmp/sem-cache"
base="$tmp/servidor/juntos"
bin="$base/node_modules/.bin/wrangler"
mkdir -p "$base/node_modules/.bin" "$base/node_modules/wrangler"
printf '#!/bin/sh\nexit 1\n' > "$bin"
chmod +x "$bin"
fixar() {
  printf '{"packages":{"node_modules/wrangler":{"version":"%s"}}}\n' "$1" > "$base/package-lock.json"
  printf '{"version":"%s"}\n' "$2" > "$base/node_modules/wrangler/package.json"
}

fixar 4.147.0 4.147.0
test "$(nv_juntos_wrangler_bin)" = "$bin"
if nv_wrangler_bin; then exit 1; fi  # os demais testes mantêm o padrão
if NUVIO_WRANGLER="$tmp/ausente" nv_juntos_wrangler_bin; then exit 1; fi
if NUVIO_WRANGLER_VERSION=4.149.0 nv_juntos_wrangler_bin; then exit 1; fi
fixar 4.149.0 4.147.0
if nv_juntos_wrangler_bin; then exit 1; fi
fixar 4.148.0 4.148.0
if nv_juntos_wrangler_bin; then exit 1; fi
fixar 4.147.0 4.149.0
test "$(nv_juntos_wrangler_bin)" = "$bin"
printf 'PASS: Wrangler do Juntos, lockfile, versão padrão e configuração explícita\n'
