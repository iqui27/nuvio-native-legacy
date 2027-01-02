#!/bin/bash
# Legendas 2.1 sem rede. Confronta as requisicoes do motor com o Worker real.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ialegenda-player.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -DNV_TESTE_PUBLICACAO_LEGENDA -DNV_TESTE_CACHE_TRAD
       -fdata-sections -ffunction-sections -pthread -Isrc)
case "$(uname -s)" in
 Darwin) prefix=/opt/homebrew; flags+=(-Wl,-dead_strip) ;;
 *) prefix=/usr; flags+=(-Wl,--gc-sections) ;;
esac
sdl=$(pkg-config --variable=prefix sdl2 2>/dev/null || sdl2-config --prefix 2>/dev/null || echo "$prefix")
flags+=(-I"$sdl/include" -I"$sdl/include/SDL2")
case "${SANITIZE:-0}" in
 1) flags+=(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer) ;;
 thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer) ;;
esac
"${CC:-cc}" "${flags[@]}" tests/ialegenda_player.c \
  src/{farolconsent,nvbackend,ialegenda,ialegtrad,ialegtrad_arquivos,ialegtrad_base,ialegtrad_lote,legendasui,legenda,legenda2,linguas,js,assrender,assperf,asspeso,assfios,watchstate,aiojson}.c \
  -o "$work/test" -lm
NUVIO_DADOS="$work" PASTA_TRAD="$work" "$work/test" "$work/pedidos.jsonl"
node --input-type=module - "$work/pedidos.jsonl" <<'JS'
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { validarPedidoTraduzir, validarPedidoLegenda, IA_TRADUZIR_CORPO_MAX,
         IA_LEGENDA_CORPO_MAX } from './servidor/recomendacoes/src/ia-operacoes.js';
const corpos = readFileSync(process.argv[2], 'utf8').trim().split('\n');
const tipos = new Set();
for (const corpo of corpos) {
  const p = JSON.parse(corpo);
  const trad = !!p.blocos;
  assert.ok(Buffer.byteLength(corpo) <= (trad ? IA_TRADUZIR_CORPO_MAX : IA_LEGENDA_CORPO_MAX));
  const r = trad ? validarPedidoTraduzir(p) : validarPedidoLegenda(p);
  assert.equal(r.ok, true, r.erro);
  tipos.add(p.tipo ?? 'traduzir');
  if (trad) {
    assert.equal(p.conjunto, 'tv-srt-v1');
    assert.equal(p.idioma_origem, 'en');
    assert.equal(p.idioma_alvo, 'pt-BR');
  } else {
    assert.match(p.candidatas[0].versao, /WEB-DL/);
    assert.equal(p.candidatas[1].versao, undefined);
  }
}
assert.deepEqual(tipos, new Set(['traduzir', 'filme', 'episodio']));
console.log('PASS: Worker aceitou', corpos.length, 'pedidos nativos com dados artificiais');
JS
