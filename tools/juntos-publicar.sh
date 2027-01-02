#!/bin/bash
# Publica o nuvio-juntos (salas do Watch Together, servidor/juntos) e confere no ar.
#
# SO ESTE SCRIPT PUBLICA O nuvio-juntos, e so de dentro desta arvore: ele
# confere que o wrangler.toml usado e o de servidor/juntos (nome, Durable
# Object, sem [assets]) antes de qualquer deploy — a mesma licao do
# vidaa-publicar.sh e da queda da VIDAA de 06/10.
#
# Primeira vez (ou troca de segredo): o MESMO valor nos dois Workers.
#   tools/juntos-publicar.sh --segredo     # pede o valor, grava nos dois
# Login Nuvio do Companion (opcional, depois das rotas de conta na API):
#   NUVIO_PROPERTIES=/caminho/local.properties tools/juntos-publicar.sh --validar-conta
#   NUVIO_PROPERTIES=/caminho/local.properties tools/juntos-publicar.sh --conta
# --validar-conta e local. --conta publica apenas o binding do nuvio-juntos.
# Depois:
#   tools/juntos-publicar.sh               # testa, publica e confere /saude
#
# ORDEM no primeiro lancamento: migracao-010 no D1 -> segredo nos dois ->
# este script -> deploy do nuvio-recomendacoes A PARTIR DE master.
set -euo pipefail
cd "$(dirname "$0")/.."

DIR=servidor/juntos
URL="${NUVIO_JUNTOS_URL:-https://nuvio-juntos.henriquef29.workers.dev}"
W="$DIR/node_modules/.bin/wrangler"

grep -q '^name = "nuvio-juntos"$' "$DIR/wrangler.toml" || { echo "juntos-publicar.sh: $DIR/wrangler.toml nao e o do nuvio-juntos" >&2; exit 1; }
grep -q 'class_name = "Sala"' "$DIR/wrangler.toml" || { echo "juntos-publicar.sh: falta o Durable Object Sala" >&2; exit 1; }
if grep -qE '^\[assets\]|^\[\[services\]\]' "$DIR/wrangler.toml"; then
  echo "juntos-publicar.sh: [assets] ou [[services]] no nuvio-juntos — recusado" >&2; exit 1
fi
case "${1:-}" in
  ""|--segredo|--conta|--validar-conta) ;;
  *) echo "juntos-publicar.sh: opcao desconhecida" >&2; exit 2 ;;
esac
[ "${1:-}" = "--validar-conta" ] || [ -x "$W" ] || (cd "$DIR" && npm install --no-audit --no-fund)

if [ "${1:-}" = "--conta" ] || [ "${1:-}" = "--validar-conta" ]; then
  # A chave e publicada no HTML. Validar antes de enviar e passar somente
  # esse campo pela entrada padrao, nunca por argumento ou arquivo gerado.
  node --input-type=module - "$1" "$W" "$DIR/wrangler.toml" <<'NODE'
import { readFileSync } from "node:fs";
import { spawnSync } from "node:child_process";
import { ORIGEM_NUVIO, chavePublicaNuvio } from "./servidor/juntos/src/companion-conta.js";
const [, , modo, wrangler, config] = process.argv;
let linhas;
try { linhas = readFileSync(process.env.NUVIO_PROPERTIES || "local.properties", "utf8").split(/\r?\n/); }
catch { console.error("Informe NUVIO_PROPERTIES com o local.properties do app."); process.exit(1); }
const valor = k => linhas.find(l => l.startsWith(k + "="))?.slice(k.length + 1).trim();
const chave = chavePublicaNuvio(valor("NUVIO_SUPABASE_ANON_KEY"));
if (!chave || valor("NUVIO_SUPABASE_URL")?.replace(/\/+$/, "") !== ORIGEM_NUVIO ||
    valor("TV_LOGIN_WEB_BASE_URL")?.replace(/\/+$/, "") !== "https://nuvio.tv/tv-login") {
  console.error("Verifique a origem, o login oficial e a chave publica de cliente Nuvio.");
  process.exit(1);
}
if (modo === "--validar-conta") console.log("Login Nuvio validado localmente. Nenhuma alteracao remota.");
else {
  const r = spawnSync(wrangler, ["secret", "put", "NUVIO_LOGIN_PUBLIC_KEY", "--config", config],
    { input: chave, stdio: ["pipe", "inherit", "inherit"] });
  process.exit(r.status ?? 1);
}
NODE
  exit 0
fi

if [ "${1:-}" = "--segredo" ]; then
  read -r -s -p "SALA_SEGREDO (o mesmo nos dois Workers): " S; echo
  [ ${#S} -ge 32 ] || { echo "juntos-publicar.sh: use 32+ caracteres (ex.: openssl rand -hex 32)" >&2; exit 1; }
  printf '%s' "$S" | "$W" secret put SALA_SEGREDO --config "$DIR/wrangler.toml"
  printf '%s' "$S" | "$W" secret put SALA_SEGREDO --config servidor/recomendacoes/wrangler.toml
  echo "segredo gravado nos dois; agora rode sem --segredo para publicar."
  exit 0
fi

(cd "$DIR" && for t in teste-*.mjs; do node --test "$t" || exit 1; done)
"$W" deploy --config "$DIR/wrangler.toml" --var "COMMIT:$(git rev-parse --short=12 HEAD)"

curl -fsS "$URL/saude" | grep -q '"ok":1' || { echo "juntos-publicar.sh: ERRO — $URL/saude nao responde" >&2; exit 1; }
# A pagina do Companion e o service worker tambem precisam estar no ar.
for r in c c/manifest.webmanifest c/sw.js; do
  curl -fsS -o /dev/null "$URL/$r" || { echo "juntos-publicar.sh: ERRO — $URL/$r nao responde" >&2; exit 1; }
done
echo "juntos-publicar.sh: nuvio-juntos no ar em $URL"
