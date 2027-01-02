#!/bin/bash
# As paginas que o celular abre no Guia (editor de canais e cadastro da fonte) tem
# script valido em TODOS os idiomas? Ver tests/paginas_celular_js.c. Precisa de node.
#
#   bash tests/paginas_celular_js.sh
set -eu
cd "$(dirname "$0")/.."
command -v node >/dev/null 2>&1 || { echo "paginas_celular_js: sem node, pulado"; exit 0; }
D=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-paginas-js.XXXXXX")
trap 'rm -rf "$D"' EXIT
# As duas funcoes que montam pagina saem DO CODIGO, nao de uma copia aqui.
{ sed -n '/^static size_t gv_json_esc(char \*dst,size_t cap,const char \*src){/,/^}/p' src/guiav5ui.c
  sed -n '/^static void phone(void){/,/^}/p' src/guiav5ui.c
  sed -n '/^static void gv_edremoto_sessao(int novo){/,/^}/p' src/guiav5_dvr_comp.inc
} > "$D/paginas.inc"
cc -std=gnu11 -O1 -w -Isrc -I"$D" $(pkg-config --cflags sdl2 2>/dev/null || echo "-I/opt/homebrew/include -I/opt/homebrew/include/SDL2") \
  tests/paginas_celular_js.c src/idioma.c -o "$D/paginas"
"$D/paginas" "$D"
node - "$D" <<'JS'
const fs = require('fs'), d = process.argv[2];
let paginas = 0, falhas = 0;
for (const f of fs.readdirSync(d).filter(x => x.endsWith('.html')).sort()) {
  const h = fs.readFileSync(d + '/' + f, 'utf8'), erro = m => { falhas++; console.log(`FALHOU: ${f}: ${m}`); };
  paginas++;
  if (!h.endsWith('</html>')) erro('pagina cortada');
  const js = [...h.matchAll(/<script>([\s\S]*?)<\/script>/g)];
  if (js.length !== 1) erro(`${js.length} scripts`);
  for (const [, s] of js) try { new Function(s); } catch (e) { erro(e.message); }
  // Um apostrofo solto num atributo deixa resto de texto colado na aspa que fecha.
  for (const m of h.slice(0, h.indexOf('<script>')).matchAll(/ (?:placeholder|value)='[^']*'(.)/g))
    if (!/[\s>]/.test(m[1])) erro('atributo partido: ' + m[0]);
}
if (!paginas) { falhas++; console.log('FALHOU: nenhuma pagina montada'); }
if (falhas) process.exit(1);
console.log(`paginas_celular_js: ${paginas} paginas ok`);
JS
