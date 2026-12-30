const assert = require('node:assert/strict');
const { spawnSync } = require('node:child_process');
const { createHash } = require('node:crypto');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const vm = require('node:vm');
const { test } = require('node:test');

const shell = fs.readFileSync(path.join(__dirname, 'vidaa-shell.html'), 'utf8');
function bloco(inicio, fim) {
  const posicao = shell.indexOf(inicio);
  const limite = shell.indexOf(fim, posicao);
  assert.ok(posicao >= 0 && limite > posicao);
  return shell.slice(posicao, limite);
}

test('abertura usa as cores e medidas do núcleo de TV', () => {
  const tokens = fs.readFileSync(path.join(__dirname, '../src/nv_tokens.h'), 'utf8');
  for (const nome of ['bg', 'glass-fg', 'glass-solid', 'amber', 'sp-tv-safe', 'r-panel']) {
    const chave = nome.toUpperCase().replaceAll('-', '_');
    const medida = /^(sp|r)-/.test(nome);
    const macro = medida ? `NV_${chave}` : `NV_C_${chave}`;
    const valor = tokens.match(new RegExp(`#define\\s+${macro}\\s+(\\w+)`))[1];
    const css = medida ? `${valor}px` : `#${valor.slice(2, 8).toLowerCase()}`;
    assert.ok(shell.includes(`--nv-${nome}: ${css};`), macro);
  }
});

test('MT isolado permanece em MT e somente a pasta de entrada admite fallback', () => {
  const fonte = bloco('var nvRedirecionandoSt', '// DIAGNOSTICO');
  function navegar(modo, pasta, isolado, memoria = true) {
    const destinos = [];
    const contexto = {
      NV_MODO: modo, self: { crossOriginIsolated: isolado }, SharedArrayBuffer: memoria ? SharedArrayBuffer : undefined,
      localStorage: { setItem() { throw new Error('sem acesso'); } },
      location: { pathname: pasta, search: '?a=1', hash: '#perfil', replace: url => destinos.push(url) },
      document: { getElementById: () => ({}) }
    };
    vm.runInNewContext(fonte, contexto);
    return [contexto.nvRedirecionandoSt, destinos];
  }
  assert.deepEqual(navegar('mt', '/tv/2/mt/', true), [false, []]);
  assert.deepEqual(navegar('mt', '/tv/2/mt/', true, false), [true, ['/tv/2/st/?a=1#perfil']]);
  assert.deepEqual(navegar('mt', '/tv/2/mt/', false), [true, ['/tv/2/st/?a=1#perfil']]);
  assert.deepEqual(navegar('mt', '/tv/2/mt/index.html', false), [true, ['/tv/2/st/index.html?a=1#perfil']]);
  assert.deepEqual(navegar('mt', '/tv/mt/2/st/', false), [true, []]);
  assert.deepEqual(navegar('st', '/tv/2/st/', false), [false, []]);
});

test('ST libera o mutex durante SDL_CondWaitTimeout e volta por prazo ou sinal', contexto => {
  if (spawnSync('emcc', ['--version']).error?.code === 'ENOENT') {
    return contexto.skip('ative o emsdk para testar as fibras');
  }
  const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'vidaa-fio-'));
  contexto.after(() => fs.rmSync(temp, { recursive: true, force: true }));
  const arquivo = path.join(temp, 'espera.js');
  const drivers = ['tizen.sh', 'vidaa-build.sh'].map(nome => fs.readFileSync(path.join(__dirname, nome), 'utf8'));
  const flags = new Set(drivers.join('\n').match(/-Wl,--wrap=\w+/g));
  const compilacao = spawnSync('emcc', [
    'tools/vidaa-espera.c', 'src/fio1.c', '-Isrc', '-DNV_UM_FIO=1', '-DNV_VIDAA=1',
    '-sUSE_SDL=2', '-sASYNCIFY', '-sASYNCIFY_STACK_SIZE=131072', '-sEXIT_RUNTIME=1',
    ...flags, '-o', arquivo
  ], { cwd: path.dirname(__dirname), encoding: 'utf8' });
  assert.equal(compilacao.status, 0, compilacao.stderr);
  const execucao = spawnSync(process.execPath, [arquivo], { encoding: 'utf8', timeout: 15000 });
  assert.equal(execucao.status, 0, execucao.stderr || execucao.error?.message);
});

test('setas e OK passam pelo SDL, Voltar e transporte geram um único gesto', () => {
  const ouvintes = {};
  const eventos = [];
  const janela = { addEventListener: (tipo, tratar) => { ouvintes[tipo] = tratar; } };
  const canvas = { dispatchEvent: evento => {
    eventos.push([evento.type, evento.keyCode]);
    ouvintes[evento.type](evento);
  } };
  vm.runInNewContext(bloco('var VIDAA_TECLAS', '// PAINEL DE LOG'), {
    window: janela, document: { getElementById: () => canvas },
    KeyboardEvent: class {
      constructor(type, opcoes) { Object.assign(this, opcoes, { type, isTrusted: false }); }
    }
  });
  function pressionar(codigo, esperado, nativa = false) {
    eventos.length = 0;
    for (const [type, repeat] of [['keydown', false], ['keydown', true], ['keyup', false]]) {
      let bloqueado = false, cancelado = false;
      ouvintes[type]({ type, repeat, keyCode: codigo, isTrusted: true,
        preventDefault() { cancelado = true; },
        stopImmediatePropagation() { bloqueado = true; }
      });
      assert.equal(bloqueado && cancelado, !nativa);
    }
    assert.deepEqual(eventos, esperado ? [['keydown', esperado], ['keyup', esperado]] : []);
  }
  for (const codigo of [13, 37, 38, 39, 40]) pressionar(codigo, null, true);
  for (const codigo of [8, 461]) pressionar(codigo, 27);
  for (const codigo of [19, 415, 179, 10252, 413, 417, 412]) pressionar(codigo);
  janela.nvPlayerAberto = true;
  janela.__nvav = { v: { paused: false } };
  pressionar(415);
  pressionar(19, 19);
  janela.__nvav.v.paused = true;
  pressionar(19);
  pressionar(415, 19);
  for (const codigo of [179, 10252]) pressionar(codigo, 19);
  pressionar(413, 27);
});

for (const streaming of [true, false]) {
  test(`reconstitui WASM na ordem do manifesto, streaming=${streaming}`, async () => {
    const modulo = {};
    const arquivos = ['index.wasm', 'index_1.wasm', 'index_2.wasm'];
    const partes = [[0, 97], [115, 109, 1], [0, 0, 0]];
    const fonte = bloco('var partesWasm', 'Module.arguments').replace('@NV_WASM_FILES@', arquivos.join(','));
    vm.runInNewContext(fonte, {
      Module: modulo, WebAssembly, Response, Blob, ReadableStream: streaming ? ReadableStream : undefined,
      fetch: async nome => {
        assert.equal(nome, arquivos.shift());
        return new Response(Uint8Array.from(partes.shift()));
      }
    });
    const resultado = await new Promise(resolve => modulo.instantiateWasm({}, (instancia, compilado) => {
      resolve([instancia, compilado]);
    }));
    assert.ok(resultado[0] instanceof WebAssembly.Instance);
    assert.ok(resultado[1] instanceof WebAssembly.Module);
    assert.equal(arquivos.length, 0);
  });
}

test('site preserva os bytes do módulo e recusa pacote incompleto ou adulterado', contexto => {
  const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'vidaa-site-'));
  contexto.after(() => fs.rmSync(temp, { recursive: true, force: true }));
  const raiz = path.join(temp, 'mt');
  const destino = path.join(temp, 'site');
  fs.mkdirSync(raiz);
  fs.mkdirSync(destino);
  const gravar = (nome, conteudo) => fs.writeFileSync(path.join(raiz, nome), conteudo);
  const montar = () => spawnSync('python3', [path.join(__dirname, 'vidaa-wasm.py'), raiz, destino], { encoding: 'utf8' });
  const conteudo = Buffer.alloc(25 * 1024 * 1024 + 1, 123);
  const soma = createHash('sha256').update(conteudo).digest('hex');
  gravar('index.wasm', conteudo);
  gravar('.nuvio-build-stamp', `format=1\nwasm-sha256=${soma}\n`);
  gravar('index.html', 'var NV_MODO="st";@NV_WASM_FILES@');
  gravar('index.js', 'instantiateWasm index_1.data');
  for (const arquivo of ['index.data', 'fontes.js', 'fontes.data', 'decodificador.js', 'hls.min.js', 'marca.png'])
    gravar(arquivo, 'teste');
  assert.match(montar().stderr, /modo do HTML/);
  gravar('index.html', 'var NV_MODO="mt";@NV_WASM_FILES@');
  assert.match(montar().stderr, /index_1\.data/);
  gravar('index_1.data', 'parte');
  const sucesso = montar();
  assert.equal(sucesso.status, 0, sucesso.stderr);
  const lista = fs.readFileSync(path.join(destino, 'index.html'), 'utf8').split(';')[1].split(',');
  assert.deepEqual(lista, ['index.wasm', 'index_1.wasm']);
  const resultado = createHash('sha256');
  for (const arquivo of lista) {
    const parte = fs.readFileSync(path.join(destino, arquivo));
    assert.ok(parte.length <= 25 * 1024 * 1024);
    resultado.update(parte);
  }
  assert.equal(resultado.digest('hex'), soma);
  gravar('index.wasm', 'alterado');
  assert.notEqual(montar().status, 0);
  assert.equal(fs.statSync(path.join(destino, 'index.wasm')).size, 24 * 1024 * 1024);
});
