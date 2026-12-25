// Gera src/ajustes_pecas_dados.inc a partir das pecas do prototipo (Fluxo 08, rodada 2).
//   node --expose-internals tools/ajustes-pecas/gerar.mjs [--check]
//
// Cada PECA.x e uma funcao JS que devolve formas em 320x200. Aqui ela e avaliada
// com os valores dos ajustes em aberto (v, x, foco e fase): o que e constante some,
// o resto vira C comum, uma chamada por forma. Edite os .js, nunca o .inc.
import { createRequire } from 'module';
import fs from 'fs';
import path from 'path';
const acorn = createRequire(import.meta.url)('internal/deps/acorn/acorn/dist/acorn');
const DIR = import.meta.dirname, OUT = path.join(DIR, '../../src/ajustes_pecas_dados.inc');
class Sym { constructor(c, t = 'n') { this.c = c; this.t = t; } }              // expressao C: n numero, b condicao
class Str { constructor(p) { this.p = p; } }                                   // texto aberto: pedacos
class Raw { constructor(c) { this.c = c; } }                                   // texto do valor, x(op)
class Cond { constructor(c, a, b) { this.c = c; this.a = a; this.b = b; } }
class Fn { constructor(n, env) { this.n = n; this.env = env; } }
class Tab { constructor(o, k) { this.o = o; this.k = k; } }                    // mapa constante com chave aberta
const nat = f => Object.assign(f, { nat: 1 });
const num = v => { let s = String(Math.round(v * 1e4) / 1e4); if (!/[.e]/.test(s)) s += '.0'; return s.replace(/^(-?)0\./, '$10.') + 'f'; };
const isN = v => typeof v == 'number' || typeof v == 'boolean' || (v instanceof Sym) || (v instanceof Cond && isN(v.a) && isN(v.b));
const isS = v => typeof v == 'string' || v instanceof Str || v instanceof Raw || v instanceof Tab || (v instanceof Cond && isS(v.a) && isS(v.b));
const aberto = v => v instanceof Sym || v instanceof Str || v instanceof Raw || v instanceof Cond || v instanceof Tab;
let temps, cache;
const N = v => typeof v == 'number' ? num(v) : typeof v == 'boolean' ? (v ? '1.0f' : '0.0f') : v instanceof Sym ? (v.t == 'b' ? `(float)(${v.c})` : v.c) : v instanceof Cond ? `(${v.c} ? ${N(v.a)} : ${N(v.b)})` : erro('numero', v);
const T = v => typeof v == 'number' ? (v ? '1' : '0') : v instanceof Sym ? (v.t == 'b' ? v.c : `${v.c} != 0.0f`) : v instanceof Raw ? `${v.c}[0]` : v instanceof Cond ? `(${v.c} ? ${B(v.a)} : ${B(v.b)})` : erro('condicao', v);
const B = v => aberto(v) ? `(${T(v)})` : v && !(Array.isArray(v) && 0) ? '1' : '0';
const erro = (o, v) => { throw new Error(`${o}: ${JSON.stringify(v)?.slice(0, 200)} ${v?.constructor?.name}`); };
const cond = (c, a, b) => a === b || b === undefined ? a : a === undefined ? b : new Cond(c, a, b);   // undefined: ramo que a mesma condicao ja exclui
const cs = s => JSON.stringify(s);
const truthy = v => aberto(v) ? null : !!v;
const fixar = v => {   // expressao comprida usada varias vezes vira variavel
  if (!(v instanceof Sym || (v instanceof Cond && isN(v)))) return v;
  const t = v instanceof Sym ? v.t : 'n', c = v instanceof Sym ? v.c : N(v);
  if (c.length < 14 || /^t\d+$/.test(c)) return v;
  const k = t + c;
  if (!cache.has(k)) { const n = 't' + temps.length; temps.push(`  ${t == 'b' ? 'int' : 'float'} ${n} = ${c};`); cache.set(k, new Sym(n, t)); }
  return cache.get(k);
};
const juntar = (a, b) => { const p = []; for (const q of [a, b]) for (const w of q instanceof Str ? q.p : [q]) { const u = typeof w == 'number' ? String(w) : w; if (typeof u == 'string' && typeof p[p.length - 1] == 'string') p[p.length - 1] += u; else if (u !== '') p.push(u); } return p.length == 1 && typeof p[0] == 'string' ? p[0] : new Str(p); };
const dist = (v, f) => v instanceof Cond ? cond(v.c, dist(v.a, f), dist(v.b, f)) : f(v);
const chama = (f, args) => {
  if (f?.nat) return f(...args);
  if (!(f instanceof Fn)) erro('nao e funcao', f);
  const env = Object.create(f.env);
  f.n.params.forEach((p, i) => { env[p.name] = args[i]; });
  if (f.n.body.type != 'BlockStatement') return ev(f.n.body, env);
  return bloco(f.n.body.body, env);
};
const bloco = (ss, env) => {
  for (const s of ss) {
    if (s.type == 'VariableDeclaration') for (const d of s.declarations) env[d.id.name] = fixar(ev(d.init, env));
    else if (s.type == 'ReturnStatement') return ev(s.argument, env);
    else if (s.type == 'ExpressionStatement') ev(s.expression, env);
    else erro('comando', s.type);
  }
};
const mapa = (arr, f) => {
  const um = (e, i) => e instanceof Cond && !isN(e) && !isS(e) ? cond(e.c, um(e.a, i), um(e.b, i)) : e === PULA ? [] : chama(f, [e, i]);
  return arr.map(um);
};
const PULA = { pula: 1 };
const OPS = { '+': (a, b) => a + b, '-': (a, b) => a - b, '*': (a, b) => a * b, '/': (a, b) => a / b, '%': (a, b) => a % b, '<': (a, b) => a < b, '>': (a, b) => a > b, '<=': (a, b) => a <= b, '>=': (a, b) => a >= b, '==': (a, b) => a == b, '!=': (a, b) => a != b };
const bin = (o, a, b) => {
  if (!aberto(a) && !aberto(b)) return OPS[o](a, b);
  if (o == '+' && (isS(a) || isS(b))) return juntar(a, b);
  if (o == '==' || o == '!=') {
    if (b == null && (isN(a) || isS(a))) return o == '!=';   // um valor aberto nunca falta
    if (a instanceof Raw && typeof b == 'string') return new Sym(`${o == '!=' ? '!' : ''}pcIgual(${a.c}, ${cs(b)})`, 'b');
    if (a instanceof Cond && !isN(a)) return dist(a, q => bin(o, q, b));
  }
  if (!isN(a) || !isN(b)) erro('conta ' + o, aberto(a) ? a : b);
  if (o == '*' && (a === 0 || b === 0)) return 0;
  if ((o == '*' && a === 1) || (o == '+' && a === 0)) return b;
  if ((o == '*' && b === 1) || ((o == '+' || o == '-') && b === 0)) return a;
  if (o == '%') return new Sym(`fmodf(${N(a)}, ${N(b)})`);
  if (/[<>=]/.test(o)) return new Sym(`${N(a)} ${o} ${N(b)}`, 'b');
  return new Sym(`(${N(a)} ${o} ${N(b)})`);
};
const membro = (o, k) => {
  if (o instanceof Cond) return dist(o, q => membro(q, k));
  if (k === 'length' && isS(o) && aberto(o)) return new Sym(`pcLetras(${S(o)})`);
  if (k instanceof Raw) return new Tab(o, k);
  if (aberto(k)) {
    if (!Array.isArray(o)) erro('indice', k);
    if (o.every(isN)) return new Sym(o.some(aberto) ? `(const float[]){ ${o.map(N).join(', ')} }[pcI(${N(k)}, ${o.length})]` : `((const float[]){ ${o.map(N).join(', ')} })[pcI(${N(k)}, ${o.length})]`);
    const i = fixar(k); let r = o[o.length - 1];
    for (let j = o.length - 2; j >= 0; j--) r = cond(`${N(i)} < ${num(j + 0.5)}`, o[j], r);
    return r;
  }
  if (o === undefined || o === null) erro('membro de nada', k);
  return o[k];
};
const metodo = (o, m, args) => {
  if (o instanceof Cond) return cond(o.c, metodo(o.a, m, args), metodo(o.b, m, args));
  if (m == 'map') return mapa(o, args[0]);
  if (m == 'concat') return [].concat(o, ...args);
  if (m == 'test') {
    if (!aberto(args[0])) return o.test(args[0]);
    const alt = o.source.split('|').flatMap(s => /\[(..)\]/.test(s) ? [...RegExp.$1].map(c => s.replace(/\[..\]/, c)) : [s]);
    return new Sym(`(${alt.map(a => `pcTem(${args[0].c}, ${cs(a)})`).join(' || ')})`, 'b');
  }
  if (m == 'replace' && o instanceof Raw) return new Raw(`pcSem(${o.c.replace(/^pcR/, 'pcX')}, ${cs(args[0])})`);
  if (Array.isArray(o) || typeof o == 'string') return o[m](...args);
  erro('metodo ' + m, o);
};
const ev = (n, env) => {
  switch (n.type) {
    case 'Literal': return n.regex ? new RegExp(n.regex.pattern, n.regex.flags) : n.value;
    case 'Identifier': if (n.name == 'undefined') return undefined; if (!(n.name in env)) erro('nome', n.name); return env[n.name];
    case 'ArrowFunctionExpression': return new Fn(n, env);
    case 'ArrayExpression': return n.elements.flatMap(e => e.type == 'SpreadElement' ? ev(e.argument, env) : [ev(e, env)]);
    case 'ObjectExpression': return Object.fromEntries(n.properties.map(p => [p.key.name ?? p.key.value, ev(p.value, env)]));
    case 'TemplateLiteral': return n.quasis.reduce((r, q, i) => { r = juntar(r, q.value.cooked); return i < n.expressions.length ? juntar(r, ev(n.expressions[i], env)) : r; }, '');
    case 'UnaryExpression': { const a = ev(n.argument, env); if (n.operator == '-') return aberto(a) ? new Sym(`(-${N(a)})`) : -a; if (n.operator == '!') return aberto(a) ? new Sym(`!(${T(a)})`, 'b') : !a; erro('unario', n.operator); }
    // falls through
    case 'BinaryExpression': return bin(n.operator, ev(n.left, env), ev(n.right, env));
    case 'LogicalExpression': {
      const a = ev(n.left, env), t = truthy(a);
      if (n.operator == '&&') { if (t !== null) return t ? ev(n.right, env) : a; const b = ev(n.right, env); return isN(b) ? new Sym(`(${T(a)} && ${B(b)})`, 'b') : cond(T(a), b, false); }
      if (t !== null) return t ? a : ev(n.right, env);
      const b = ev(n.right, env);
      if (a instanceof Cond && !isN(a)) return dist(a, q => truthy(q) === null ? ou(q, b) : q || b);
      return ou(a, b);
    }
    case 'ConditionalExpression': { const t = ev(n.test, env), k = truthy(t); if (k !== null) return ev(k ? n.consequent : n.alternate, env); return cond(T(fixar(t)), ev(n.consequent, env), ev(n.alternate, env)); }
    case 'MemberExpression': return membro(ev(n.object, env), n.computed ? ev(n.property, env) : n.property.name);
    case 'AssignmentExpression': { let e = env; while (e && !Object.hasOwn(e, n.left.name)) e = Object.getPrototypeOf(e); const v = ev(n.right, env); return e[n.left.name] = n.operator == '=' ? v : bin(n.operator[0], e[n.left.name], v); }
    case 'CallExpression': {
      const args = n.arguments.flatMap(a => a.type == 'SpreadElement' ? ev(a.argument, env) : [ev(a, env)]);
      if (n.callee.type == 'MemberExpression' && !n.callee.computed && !['Math', 'Object', 'Array'].includes(n.callee.object.name)) return metodo(ev(n.callee.object, env), n.callee.property.name, args);
      return chama(ev(n.callee, env), args);
    }
    default: erro('no', n.type);
  }
};
const ou = (a, b) => isN(a) && isN(b) ? new Sym(`pcOuN(${N(a)}, ${N(b)})`) : a instanceof Tab ? Object.assign(new Tab(a.o, a.k), { senao: b }) : a instanceof Raw && typeof b == 'string' ? Object.assign(new Raw(a.c), { senao: b }) : erro('ou', a);
// --- texto: cada pedaco constante com letras passa por i18n(), sem as bordas ---
// Nomes, siglas e enderecos de exemplo: iguais em todo idioma.
const PROPRIOS = new Set(["4K · Dolby Vision", "4K · TrueHD 7.1", "DUAL 1080p", "EN 1080p", "ES 4K", "FHD", "HBO", "HD", "HLS (.m3u8)", "MULTI 4K", "PT-BR 1080p", "TS (.ts)", "The Batman", "TV 1", "TV 1 HD", "TV 1 FHD", "TV 1 4K", "TV 2 FHD", "TV 3 4K", "We", "YouTube", "go", "214 MB", "256 › 128 › 64 MB", "4K · DUAL", "4K · EN", "4K · PT-BR", "60 FPS", "64 MB · 42 s", "DV", "Dois FHD", "EN 2.0", "EN 5.1", "ES 2.0", "HDR10+", "MP4 Dolby Vision", "PT 2.0", "PT 5.1", "RAM", "Um HD", "We have", "back.", "to go", "English", "21:20", "ES", "FR", "EN", "P2P", "0 ms", "12 dp", "126 dp", "18 GB", "2 GB", "62 GB", "8 GB", "4K Dolby Vision", "4K Remux", "4K TrueHD 7.1", "4K WEB-DL", "4K · 24 fps", "8K AV1", "480p · 300 MB", "9:20 PM", "AD", "PM", "RD", "TB", "AIOMetadata", "Aa", "Andor", "Atmos", "DD+", "DUAL", "PT-BR", "Duna.2.1080p.", "Duna.2.2160p.", "Duna.2.2160p.HDR.x265", "Duna.2.720p.WEBRip", "Ebert", "HDR10", "IMDb 8,5", "IMDb 8,5 · RT 92%", "IMDb 9,1", "Inter", "Legendary", "Lttrbxd", "MAC", "MAL", "Meta", "Meta ★", "NAS", "RT", "RT 92%", "TMDB 8,2", "TMDB 8,9", "TrueHD", "TrueHD 7.1", "Téo", "WEB-DL", "Warner Bros.", "We have to go back.", "http://servidor:porta", "http://…/guia.xml", "http://…/lista.m3u", "https://…", "portal.exemplo.tv:8080", "duna", "DUAL|PT-BR", "[RD+] Duna 2 | WEB 2160p", "BR| Um HD", "BR| Dois FHD", "BR| Três 4K", "BR| Quatro HD"]);
let fixo = 0;   // nos desenhos dos valores tudo e sigla, marca ou um "ola" na propria lingua
const lit = s => { if (fixo || PROPRIOS.has(s)) return cs(s); if (!/[A-Za-zÀ-ú]{2}/.test(s)) return cs(s); const m = s.match(/^([^A-Za-zÀ-ú0-9\[\\(+-]*)(.*?)([\s:·]*)$/s); if (PROPRIOS.has(m[2])) return cs(s); return m[1] || m[3] ? `pcJ(3, ${cs(m[1])}, i18n(${cs(m[2])}), ${cs(m[3])})` : `i18n(${cs(s)})`; };
const S = v => typeof v == 'number' ? cs(String(v)) : typeof v == 'string' ? lit(v) : v instanceof Raw ? (v.senao ? `pcOuS(${v.c.replace(/^pcR/, 'pcX')}, ${lit(v.senao)})` : v.c.replace(/^pcR/, 'pcX')) : v instanceof Cond ? `(${v.c} ? ${S(v.a)} : ${S(v.b)})` : v instanceof Str ? `pcJ(${v.p.length}, ${v.p.map(S).join(', ')})` : erro('texto', v);
// Toda cor sai por token: 0xRRGGBBAA >> 8.
const TOK = {};
for (const [, n, h] of fs.readFileSync(path.join(DIR, '../../src/nv_tokens.h'), 'utf8').matchAll(/#define (NV_C_\w+)\s+0x([0-9A-F]{6})FFu/g)) if (n != "NV_C_AJ_FOCO_ESC_TINTA") TOK[h] ??= n;   // o mesmo claro de $glass-fg: o nome antigo fica
const cor = v => typeof v == 'string' ? `PC_C(${(TOK[v.slice(1).toUpperCase()] ?? erro('cor sem token', v))})` : v instanceof Cond ? `(${v.c} ? ${cor(v.a)} : ${cor(v.b)})` : v instanceof Tab ? `pcCor${v.o === G.CORLEG ? 'Leg' : ''}(${v.k.c}, ${cor(v.senao ?? '#F3F2EF')})` : erro('cor', v);
const caminho = v => { if (typeof v == 'string') return cs(v); if (v instanceof Cond) return `(${v.c} ? ${caminho(v.a)} : ${caminho(v.b)})`; let f = '', a = []; for (const p of v.p) if (typeof p == 'string') f += p; else { f += '%g'; a.push(`(double)${N(p)}`); } return `pcD(${cs(f)}, ${a.join(', ')})`; };
const nome = v => typeof v == 'string' ? cs('aj_' + v) : `(${v.c} ? ${nome(v.a)} : ${nome(v.b)})`;
const op = id => /^TRI_/.test(id) ? `PC_${id}` : `AJ_${id}`;
const opac = v => typeof v == 'number' && v <= 0;
const forma = (f, i, o) => {
  const n = k => N(f[k]), L = s => o.push(i + s);
  if (f.k == 'z') return L(`pcZ(${n('x')}, ${n('y')}, ${n('w')}, ${n('h')}, ${n('r')});`);
  if (opac(f.o) && !f.b || (f.b && opac(f.o) && opac(f.bo))) return;
  if (f.k == 'r') { if (!opac(f.o)) L(`pcRet(${n('x')}, ${n('y')}, ${n('w')}, ${n('h')}, ${n('r')}, ${cor(f.c)}, ${n('o')});`); if (f.b) L(`pcBorda(${n('x')}, ${n('y')}, ${n('w')}, ${n('h')}, ${n('r')}, ${cor(f.b)}, ${n('bw')}, ${n('bo')});`); }
  else if (f.k == 'c') L(`pcDisco(${n('x')}, ${n('y')}, ${n('r')}, ${cor(f.c)}, ${n('o')});`);
  else if (f.k == 'd') L(`pcDegrade(${n('x')}, ${n('y')}, ${n('w')}, ${n('h')}, ${n('r')}, ${cor(f.c)});`);
  else if (f.k == 'm') L(`pcLogo(${n('x')}, ${n('y')}, ${n('z')}, ${f.n}, ${n('o')});`);
  else if (f.k == 'l') L(`pcLuz(${n('x')}, ${n('y')}, ${n('r')}, ${cor(f.c)}, ${n('o')});`);
  else if (f.k == 'o') L(`pcAnel(${n('x')}, ${n('y')}, ${n('r')}, ${cor(f.c)}, ${n('w')}, ${n('o')});`);
  else if (f.k == 'p') L(`pcTraco(${caminho(f.d)}, ${cor(f.c)}, ${n('w')}, ${n('o')});`);
  else if (f.k == 'f') L(`pcArea(${caminho(f.d)}, ${cor(f.c)}, ${n('o')});`);
  else if (f.k == 'i') L(`pcArte(${n('x')}, ${n('y')}, ${n('w')}, ${n('h')}, ${n('r')}, ${typeof f.n == 'number' ? f.n : `(int)${N(f.n)}`}, ${n('o')}, ${f.fit ? 1 : 0});`);
  else if (f.k == 'g') L(`pcIcone(${nome(f.n)}, ${n('x')}, ${n('y')}, ${n('z')}, ${cor(f.c)}, ${n('o')});`);
  else if (f.k == 't') { if (f.s === '') return; const b = f.b, bs = typeof b == 'number' ? String(b) : `(int)${N(b)}`; L(`pcTexto(${n('x')}, ${n('y')}, ${n('w')}, ${S(f.s)}, ${n('z')}, ${cor(f.c)}, ${n('o')}, ${bs}, ${{ left: 0, center: 1, right: 2 }[f.a]}, ${f.f && f.f !== 'Inter' ? (typeof f.f == 'string' ? cs(f.f) : (f.f.k ?? f.f).c) : 'NULL'});`); }
  else erro('forma', f);
};
const sai = (v, i, o) => {
  if (Array.isArray(v)) v.forEach(e => sai(e, i, o));
  else if (v instanceof Cond) {
    const a = [], b = []; sai(v.a, i + '  ', a); sai(v.b, i + '  ', b);
    if (!a.length && !b.length) return;
    if (!a.length) o.push(`${i}if (!(${v.c})) {`, ...b, `${i}}`);
    else o.push(`${i}if (${v.c}) {`, ...a, ...(b.length ? [`${i}} else {`, ...b] : []), `${i}}`);
  } else if (v && v.k) forma(v, i, o);
};
// --- ambiente ---
const m1 = (js, c) => nat((...a) => a.some(aberto) ? new Sym(`${c}(${a.map(N).join(', ')})`) : js(...a));
const G = {
  Math: { sin: m1(Math.sin, 'sinf'), cos: m1(Math.cos, 'cosf'), abs: m1(Math.abs, 'fabsf'), floor: m1(Math.floor, 'floorf'), exp: m1(Math.exp, 'expf'), round: m1(Math.round, 'roundf'), PI: Math.PI,
    max: nat((...a) => a.some(aberto) ? a.reduce((p, q) => new Sym(`fmaxf(${N(p)}, ${N(q)})`)) : Math.max(...a)), min: nat((...a) => a.some(aberto) ? a.reduce((p, q) => new Sym(`fminf(${N(p)}, ${N(q)})`)) : Math.min(...a)) },
  Object: { assign: nat((a, ...b) => Object.assign(a, ...b.map(q => q instanceof Cond ? q.a : q))) }, Array,
  parseInt: nat(a => aberto(a) ? new Sym(`pcInt(${a.c})`) : parseInt(a)),
  String: nat(a => aberto(a) ? a : String(a)),
};
const base = fs.readFileSync(path.join(DIR, '0-base.js'), 'utf8'), arqs = fs.readdirSync(DIR).filter(f => /^([1-6]|9)-.*\.js$/.test(f)).sort();
const top = src => { for (const s of acorn.parse(src, { ecmaVersion: 'latest' }).body) { if (s.type == 'VariableDeclaration') for (const d of s.declarations) G[d.id.name] = ev(d.init, G); else if (s.type == 'ExpressionStatement') { const e = s.expression; if (e.type == 'CallExpression') { ev(e, G); continue; } const l = e.type == 'AssignmentExpression' ? [e] : e.expressions; for (const q of l) G.PECA[q.left.property.name] = ev(q.right, G); } else if (s.type == 'FunctionDeclaration'); else erro('topo', s.type); } };
temps = []; cache = new Map();
top(base);
Object.assign(G, {
  COR: { nome: 'COR' }, CORLEG: { nome: 'CORLEG' },
  mi: m1((a, b, t) => a + (b - a) * t, 'pcMi'), cl: m1(x => Math.min(1, Math.max(0, x)), 'pcCl'), sen: nat((p, d) => new Sym(`pcSen(${N(p)}, ${N(d ?? 0)})`)),
  R: nat((x, y, w, h, r, c, o) => ({ k: 'r', x, y, w: G.Math.max(0, w), h: G.Math.max(0, h), r, c, o: o ?? 1 })),
  T: nat((x, y, w, s, z, c, o, b, a) => ({ k: 't', x, y, w, s: aberto(s) ? s : String(s), z, c, o: o ?? 1, b: b || 500, a: a || 'left' })),
  pw: nat(s => aberto(s) ? new Sym(`pcPw(${S(s)})`) : s.length * 5 + 16),
  seq: nat(n => n instanceof Cond ? dist(n, q => G.seq(q)) : Array.from({ length: n }, (_, i) => i)),
  letraOpcao: nat((id, v) => v),
});
for (const a of arqs) top(fs.readFileSync(path.join(DIR, a), 'utf8'));
const VAL = JSON.parse(fs.readFileSync(path.join(DIR, 'valores.json'), 'utf8'));   // as funcoes que existem
// Os emblemas (64 x 40) dos cartoes e da lista de menus: so constantes.
const emb7 = fs.readFileSync(path.join(DIR, '7-emblemas.js'), 'utf8').replace(/^EMB\..*$/m, '').replace(/^const emblema=.*$/m, '');
top(emb7);
const v = nat(id => VAL[id] ? new Sym(`pcV(${op(id)})`) : 1), x = nat(id => VAL[id] ? new Raw(`pcR(${op(id)})`) : '');
const z = nat((id, a, b, c, d, r) => { const l = [].concat(id).filter(i => VAL[i]); return l.length ? cond(`pcFoco(${l.length}, ${l.map(op).join(', ')})`, [{ k: 'z', x: a, y: b, w: c, h: d, r: r || 6 }], []) : []; });
const out = ['// GERADO por tools/ajustes-pecas/gerar.mjs. Nao editar a mao: mude os .js de la.', '// As pecas do inspetor (Fluxo 08, rodada 2): uma por menu, em 320 x 200.'], nomes = Object.keys(G.PECA), vivas = [];
for (const n of nomes) {
  temps = []; cache = new Map();
  const o = [];
  try { sai(chama(G.PECA[n], [v, x, z, new Sym('pcFase')]), '  ', o); } catch (e) { e.message = `${n}: ${e.message}`; throw e; }
  for (let i = temps.length - 1; i >= 0; i--) { const t = `t${i}`, usa = new RegExp(`\\b${t}\\b`); if (![...temps.slice(i + 1), ...o].some(l => usa.test(l))) temps.splice(i, 1); }
  const corpo = [...temps, ...o].join('\n');
  if (/pcFase|pcSen\(/.test(corpo)) vivas.push(n);
  out.push(`static void pc_${n}(void) {`, corpo, '}');
}
out.push('static const struct { const char *nome; void (*pintar)(void); int viva; } PECAS[] = {', ...nomes.map(n => `  { "${n}", pc_${n}, ${vivas.includes(n) ? 1 : 0} },`), '};', '');
out.push('// A cena propria de uma opcao: vale no lugar da peca do menu quando ela esta em foco.', 'static const struct { short op, peca; } CENAS[] = {', ...nomes.map((n, i) => n.startsWith('c_') && VAL[n.slice(2)] ? `  { ${op(n.slice(2))}, ${i + 1} },` : '').filter(Boolean), '};');
// Uma familia so: fora o claro, o escuro e os cinzas, toda cor vira a de destaque.
const NEUTRAS = new Set(['#F3F2EF', '#0B0C0E', '#101116', '#A6ABB2', '#5C6270', '#26272E']);
const grande = f => f.k == 'r' && f.w * f.h > 330;   // um bloco grande na cor de destaque pesa: vira claro
const umaCor = f => Array.isArray(f) ? f.map(umaCor) : !f?.k || f.k == 'l' ? f : { ...f, ...(typeof f.c == 'string' && !NEUTRAS.has(f.c) ? grande(f) ? { c: '#F3F2EF', o: f.o * .62 } : { c: '#D93FB5' } : {}), ...(typeof f.b == 'string' && !NEUTRAS.has(f.b) ? { b: '#D93FB5' } : {}) };
for (const n of Object.keys(G.EMB)) {
  temps = []; cache = new Map();
  const o = [];
  { const f = chama(G.EMB[n], []); sai(G.EMB_COR.includes(n) ? f : umaCor(f), '  ', o); }
  out.push(`static void em_${n}(void) {`, ...o, '}');
}
// O desenho de cada valor das escolhas (10-valores.js): corpos iguais viram um so.
top(fs.readFileSync(path.join(DIR, '10-valores.js'), 'utf8'));
fixo = 1;
const corpos = new Map(), valLin = [], emNomes = [...Object.keys(G.EMB).map(n => [n, n]), ['leg1b', 'leg1']];
for (const o of Object.keys(G.VALEM)) for (const val of Object.keys(G.VALEM[o])) {
  temps = []; cache = new Map();
  const c = [];
  try { const f = chama(G.VALEM[o][val], []); sai(G.COR_PROPRIA.includes(o) ? f : umaCor(f), '  ', c); } catch (e) { e.message = `${o} ${val}: ${e.message}`; throw e; }
  const t = c.join('\n');
  for (const [, ic] of t.matchAll(/pcIcone\("(aj_[^"]+)"/g)) if (!fs.existsSync(path.join(DIR, '../../deploy/app/art/icones', ic + '.png'))) erro('icone que nao existe', ic);
  if (!corpos.has(t)) { const n = `v${corpos.size}`; corpos.set(t, n); out.push(`static void em_${n}(void) {`, t, '}'); emNomes.push([n, n]); }
  valLin.push(`  { ${o == '*' ? -1 : op(o)}, ${emNomes.findIndex(q => q[0] == corpos.get(t)) + 1}, ${cs(val)} },`);
}
out.push('static const struct { const char *nome; void (*pintar)(void); } EMBLEMAS[] = {', ...emNomes.map(([n, f]) => `  { "${n}", em_${f} },`), '};', '');
out.push('// op, emblema, valor em portugues; -1 vale para qualquer opcao.', 'static const struct { short op, em; const char *valor; } VALORES_EM[] = {', ...valLin, '};', '');
// Escolha sem desenho para algum valor: avisa. As medidas tem instrumento.
const MEDIDA = /^(FONTE_PRAZO|LINK_PRAZO|MANTER_PRAZO|P2P_PRAZO_META|LIVETV_ESPERA|ESMAECER|EXT_AUDIO_PASSO|TAM_MAX|TAM_MIN|CACHE_SEEK|BUFFER|TEX_MB|P2P_LIMITE|LEG1_OPACIDADE|LEG2_OPACIDADE|VIDRO_OPAC|BRILHO_PLAYER|TAMANHO_UI|ESCALA_TEXTO|LEG2_TAMANHO|TAMANHO_AJUSTES|LEG._POSICAO|BUFFER_\w+_CONNECTIONS|HERO_LISTA|ITENS_FILEIRA|URL_LISTA|\w*COR|\w*COR_BORDA|TEMA|LEG_CONTORNO_COR|LOGO_APP|ICONE_APP|CAPITULOS|LEG._FONTE|FONTE_UI|TRI_\w+|IPTV_\w+)$/;
for (const k in VAL) if (VAL[k].t == 'E' && !MEDIDA.test(k)) for (const q of VAL[k].v) if (!(G.VALEM[k]?.[q] || G.VALEM['*'][q])) console.error(`sem desenho: ${k} · ${q}`);
const txt = out.join('\n');
if (process.argv.includes('--check')) { if (fs.readFileSync(OUT, 'utf8') != txt) { console.error('ajustes_pecas_dados.inc DESATUALIZADO: rode tools/ajustes-pecas/gerar.mjs'); process.exit(1); } console.log('ajustes_pecas_dados.inc em dia'); }
else { fs.writeFileSync(OUT, txt); console.log(`${nomes.length} pecas, ${txt.split('\n').length} linhas, ${(txt.length / 1024) | 0} KB, vivas: ${vivas.join(' ')}`); }
