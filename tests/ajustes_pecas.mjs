// Amostras para tests/ajustes_pecas.sh: roda as pecas do prototipo com valores
// sorteados (sempre os mesmos) e escreve um cabecalho C com valores e formas.
import fs from 'fs';
const D = import.meta.dirname + '/../tools/ajustes-pecas/', V = JSON.parse(fs.readFileSync(D + 'valores.json'));
const js = fs.readdirSync(D).filter(f => /^\d-.*\.js$/.test(f)).sort().map(f => fs.readFileSync(D + f, 'utf8')).join('\n');
const { PECA, peca } = new Function(js + ';return {PECA, peca}')();
let s = 7; const ac = n => (s = (s * 1103515245 + 12345) & 0x7fffffff, (s >> 8) % n);
const ids = Object.keys(V), nomes = Object.keys(PECA), q = x => JSON.stringify(x), f = x => (Number.isFinite(x) ? x : 0).toFixed(3) + 'f';
const out = [`enum { ${ids.map(i => 'AJ_' + i).join(', ')} };`.replace(/AJ_TRI_/g, 'PC_TRI_')], jogos = 6;
const vs = [], xs = [], casos = [], formas = [], focos = [...js.matchAll(/z\(\[?'([A-Z0-9_]+)'/g)].map(m => m[1]).filter(i => V[i]);
for (let j = 0; j < jogos; j++) {
  const ops = ids.map(id => { const o = V[id]; if (o.t == 'L') { const on = ac(2); return { id, t: 'L', on, val: o.val || '' }; } if (o.t == 'E') { const i = ac(o.v.length); return { id, t: 'E', i, val: o.v[i] }; } if (o.t == 'N') return { id, t: 'N', q: ac(11) / 10, val: o.val || '' }; return { id, t: o.t, val: o.val || '' }; });
  vs.push(ops.map(o => o.t == 'L' ? o.on : o.t == 'E' ? o.i : o.t == 'N' ? o.q : 0)); xs.push(ops.map(o => o.val));
  for (const n of nomes) for (const foco of [null, focos[ac(focos.length)], ...(j < 2 ? focos.filter((_, i) => i % 9 == j && js.includes(focos[i])) : [])].slice(0, 12)) {
    const ph = ac(10) / 10, de = formas.length;
    for (const g of peca(n, ops, foco, ph)) {
      if (g.k == 'r') { if (g.b && g.c == '#F3F2EF' && g.bw == 1.8 && g.b == '#D93FB5') { formas.push(['z', g.x, g.y, g.w, g.h, g.r, 0, 0, '', 0]); continue; } if (g.o > .004) formas.push(['r', g.x, g.y, g.w, g.h, g.r, g.o, 0, '', g.c]); if (g.b && g.bo > .004) formas.push(['b', g.x, g.y, g.w, g.h, g.r, g.bo, g.bw, '', g.b]); }
      else if (!(g.o > .004) || (g.k == 't' && g.s === '')) continue;
      else if (g.k == 'c' || g.k == 'o') formas.push([g.k, g.x, g.y, g.r, 0, 0, g.o, g.w || 0, '', g.c]);
      else if (g.k == 'p' || g.k == 'f') formas.push([g.k, 0, 0, 0, 0, 0, g.o, g.w || 0, g.d, g.c]);
      else if (g.k == 'i') formas.push(['i', g.x, g.y, g.w, g.h, g.r, g.o, g.n, '', 0]);
      else if (g.k == 'd') formas.push(['d', g.x, g.y, g.w, g.h, g.r, g.o, 0, '', g.c]);
      else if (g.k == 'm') formas.push(['m', g.x, g.y, g.z, 0, 0, g.o, g.n, '', 0]);
      else if (g.k == 'g') formas.push(['g', g.x, g.y, g.z, 0, 0, g.o, 0, 'aj_' + g.n, g.c]);
      else formas.push(['t', g.x, g.y, g.w, g.z, g.b, g.o, 'lcr'.indexOf(g.a[0]), g.s, g.c]);
    }
    casos.push(`{ ${j}, ${nomes.indexOf(n)}, ${foco ? (/^TRI_/.test(foco) ? 'PC_' : 'AJ_') + foco : -1}, ${f(ph)}, ${de}, ${formas.length - de} }`);
  }
}
const cor = c => c ? '0x' + String(c).slice(1) + 'u' : '0u';
out.push(`static const float TV[${jogos}][${ids.length}] = { ${vs.map(a => `{ ${a.map(f).join(', ')} }`).join(',\n')} };`, `static const char *const TX[${jogos}][${ids.length}] = { ${xs.map(a => `{ ${a.map(q).join(', ')} }`).join(',\n')} };`,
  `static const struct { int jogo, peca, foco; float fase; int de, n; } CASOS[] = {\n${casos.join(',\n')} };`, `static const TForma FORMAS[] = {\n${formas.map(g => `{ '${g[0]}', { ${g.slice(1, 8).map(f).join(', ')} }, ${q(String(g[8]))}, ${cor(g[9])} }`).join(',\n')} };`,
  `static const char *const NOMES[] = { ${nomes.map(q).join(', ')} };`);
const { COR, CORLEG } = new Function(js + ';return {COR, CORLEG}')();
for (const [n, t] of [['CORES', COR], ['CORESLEG', CORLEG]]) out.push(`static const struct { const char *n; unsigned c; } ${n}[] = { ${Object.entries(t).map(([k, c]) => `{ ${q(k)}, ${cor(c)} }`).join(', ')} };`);
fs.writeFileSync(process.argv[2], out.join('\n') + '\n');
