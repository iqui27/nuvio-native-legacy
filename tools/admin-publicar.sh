#!/bin/bash
# Publica o site do painel administrativo (worker nuvio-admin, servidor/admin).
#
#   tools/admin-publicar.sh --ensaio   # monta, testa e simula; nao publica
#   tools/admin-publicar.sh            # publica e confere arquivo por arquivo
#
# So este script publica o nuvio-admin. O wrangler troca os assets inteiros a
# cada deploy, entao a conferencia vem ANTES (issue #135). Se o painel usa rota
# nova da API, publique o nuvio-recomendacoes primeiro.
set -euo pipefail
cd "$(dirname "$0")/.."

ORIGEM=servidor/recomendacoes/admin-web
SITE=build/admin-site
URL="${NUVIO_ADMIN_URL:-https://nuvio-admin.henriquef29.workers.dev}"
WRANGLER="wrangler@${NUVIO_WRANGLER_VERSAO:-4.177.0}"
falha() { echo "admin-publicar.sh: $*" >&2; exit 1; }

ENSAIO=0
case "${1:-}" in
  "") ;;
  --ensaio) ENSAIO=1 ;;
  *) falha "opcao desconhecida: $1" ;;
esac

grep -q '^name = "nuvio-admin"$' servidor/admin/wrangler.toml || falha "servidor/admin/wrangler.toml nao e o do nuvio-admin"

if [ "$ENSAIO" = 0 ]; then
  [ -z "$(git status --porcelain -- servidor tools/admin-publicar.sh)" ] || falha "ha mudanca sem commit em servidor/ — nada publicado"
  git fetch --quiet origin '+refs/heads/integracao/2.1:refs/remotes/origin/integracao/2.1'
  git merge-base --is-ancestor HEAD origin/integracao/2.1 || falha "este commit nao esta em origin/integracao/2.1 — nada publicado"
  [ -z "$(git diff --name-only HEAD origin/integracao/2.1 -- "$ORIGEM" servidor/admin)" ] || falha "ha painel mais novo em origin/integracao/2.1 — atualize antes"
fi

rm -rf "$SITE"
mkdir -p "$SITE/admin"
cp -R "$ORIGEM/." "$SITE/admin/"
find "$SITE" -name '.*' -type f -delete

# Todo arquivo citado pela pagina, pelos modulos e pelo CSS precisa existir.
node - "$SITE/admin" <<'JS'
const fs = require("node:fs"), path = require("node:path");
const raiz = process.argv[2], falta = [];
let citados = 0;
const conferir = (de, alvo) => { citados++; if (!fs.existsSync(alvo) || !fs.statSync(alvo).size) falta.push(`${de} -> ${alvo}`); };
const resolver = (de, ref) => ref.startsWith("/admin/") ? path.join(raiz, ref.slice(7)) : path.resolve(path.dirname(de), ref);
const andar = (d) => fs.readdirSync(d, { withFileTypes: true }).flatMap((e) => e.isDirectory() ? andar(path.join(d, e.name)) : [path.join(d, e.name)]);
conferir("site", path.join(raiz, "index.html"));
for (const f of andar(raiz)) {
  const re = f.endsWith(".js") ? /(?:from\s+|import\s*\(?\s*)["'](\.[^"']+|\/admin\/[^"']+)["']/g
    : f.endsWith(".css") ? /url\(\s*["']?((?!data:|#)[^"')]+)["']?\s*\)/g
    : f.endsWith(".html") ? /(?:src|href)="(\/admin\/[^"]+)"/g : null;
  if (!re) continue;
  for (const m of fs.readFileSync(f, "utf8").matchAll(re)) conferir(path.relative(raiz, f), resolver(f, m[1]));
}
if (falta.length || citados < 5) { console.error("site incompleto, nada publicado:\n" + (falta.join("\n") || "quase nenhum arquivo citado")); process.exit(1); }
console.log(`site montado: ${andar(raiz).length} arquivos, ${citados} citacoes conferidas`);
JS

node --test servidor/admin/teste-admin.mjs >/dev/null || falha "teste-admin.mjs falhou — nada publicado"

if [ "$ENSAIO" = 1 ]; then
  npx --yes "$WRANGLER" deploy --dry-run --config servidor/admin/wrangler.toml
  echo "admin-publicar.sh: ensaio ok, nada publicado"
  exit 0
fi

npx --yes "$WRANGLER" deploy --config servidor/admin/wrangler.toml --message "Painel admin $(git rev-parse --short=12 HEAD)"

conferir_no_ar() {
  local f rel
  while IFS= read -r f; do
    rel=${f#"$SITE"/}
    curl -fsS -m 20 "$URL/$rel" | cmp -s - "$f" || { echo "diferente ou ausente: /$rel" >&2; return 1; }
  done < <(find "$SITE/admin" -type f)
  curl -fsS -m 20 "$URL/admin" | cmp -s - "$SITE/admin/index.html" || return 1
  [ "$(curl -s -m 20 -o /dev/null -w '%{http_code}' "$URL/admin/api/auth/me")" = 401 ]
}
for tentativa in 1 2 3 4; do
  if conferir_no_ar; then echo "admin-publicar.sh: painel no ar em $URL/admin"; exit 0; fi
  sleep 5
done
falha "ERRO — o painel no ar nao confere. Para voltar: npx $WRANGLER rollback --name nuvio-admin"
