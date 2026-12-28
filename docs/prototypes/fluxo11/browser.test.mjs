// Execute sobre a pasta gerada por montar.py. Todos os casos abrem páginas offline.
import { test, before, after } from 'node:test';
import assert from 'node:assert/strict';
import { createRequire } from 'node:module';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
const { chromium } = createRequire(import.meta.url)(process.env.PLAYWRIGHT_PATH || 'playwright');
const root = process.env.FLUXO11_DIR;
assert(root, 'Defina FLUXO11_DIR com a pasta da prévia gerada.');
const local = name => pathToFileURL(resolve(root, name)).href;
const enter = 'Enter', up = 'ArrowUp', down = 'ArrowDown', left = 'ArrowLeft', right = 'ArrowRight', back = 'Escape';
let browser;

before(async () => {
  browser = await chromium.launch({
    executablePath: process.env.PLAYWRIGHT_EXECUTABLE_PATH || undefined,
    headless: true
  });
});
after(async () => browser?.close());

async function demo(t, view, options = {}) {
  const { width = 1920, height = 1080, motion = 'no-preference', extra = '', manual = false } = options;
  const context = await browser.newContext({offline: true, viewport: {width, height}, reducedMotion: motion});
  const p = await context.newPage();
  const errors = [];
  p.on('pageerror', err => errors.push(err.message));
  p.on('requestfailed', req => errors.push(req.url().slice(0, 100)));
  p.on('request', req => { if (/^https?:/.test(req.url())) errors.push('rede externa'); });
  t.after(async () => {
    await context.close();
    assert.deepEqual(errors, []);
  });
  if (manual) {
    await p.clock.install({time: new Date('2026-01-01T12:00:00Z')});
    await p.clock.pauseAt(new Date('2026-01-01T12:00:10Z'));
  }
  const url = view === 'dupla' ? local('focos.html') : local('index.html') + (view ? '?tv&view=' + view + extra : '');
  await p.goto(url);
  await p.evaluate(() => document.fonts.ready);
  const key = async (...keys) => { for (const k of keys) await p.keyboard.press(k); };
  const state = async (layer, id) => {
    const tv = p.locator('#tv');
    assert.equal(await tv.getAttribute('data-layer'), layer);
    if (id !== undefined) assert.equal(await tv.getAttribute('data-choice'), id);
  };
  const tick = ms => p.clock.runFor(ms);
  const read = fn => p.evaluate(fn);
  return {p, key, state, tick, read};
}

test('Revela, foco em Legendas, cancelamento e troca explícita de faixa', async t => {
  const {p, key, state, read} = await demo(t, 'barra', {motion:'reduce'});
  assert.equal(await p.locator('#buttons .disc:not([inert])').count(), 3);
  assert.equal(await p.locator('#buttons [data-do="pause"]').count(), 0);
  await key(down);
  await state('atalhos','legendas');
  assert.equal(await p.locator('#buttons .disc:not([inert])').count(), 6);
  await key(enter, right);
  await state('legList','read2');
  await key(right, back);
  await state('legendas','sub');
  assert.deepEqual(await read(() => [setting.sub, setting.variant]), [1,0]);
  await key(enter, down, right, enter);
  assert.deepEqual(await read(() => [setting.sub, setting.variant]), [2,1]);
  await key(back, right, enter, enter, down);
  await state('audioList','listen1');
  assert.equal(await read(() => setting.sound), 0);
  await key(enter, back);
  await state('atalhos','audio');
  assert.equal(await read(() => setting.sound), 1);
});

test('Opções, proporção, expiração, resumo e retorno ao botão de origem', async t => {
  const {key, state, tick, read} = await demo(t, 'opcoes', {manual:true});
  await key(enter, right);
  await state('proporcao');
  assert.deepEqual(await read(() => [s.trial, setting.ratio]), [1,0]);
  await tick(4050);
  await state('opcoes','ratio');
  assert.equal(await read(() => setting.ratio), 0);
  await key(right, enter);
  assert.equal(await read(() => setting.ratio), 1);
  await key(down, right, enter);
  await state('perdi');
  await key(back);
  await state('opcoes','lost');
  await key(back);
  await state('atalhos','opcoes');
  assert.equal(await read(() => s.playing), false);
});

test('Pausa, elenco, cena marcada e Ambiente mantêm o foco', async t => {
  const {key, state, tick} = await demo(t, 'barra', {manual:true});
  await key(enter);
  await tick(4050);
  await state('pausa','resume');
  await key(up, right, right, right, enter);
  await state('cast','person2');
  await key(enter, back, back);
  await state('pausa','person2');
  await key(down, right, right, enter);
  await state('pausa','mark');
  await key(right, enter);
  await state('marcas','saved0');
  await key(back, right, enter);
  await state('ambiente','frame');
  await key(enter);
  await state('pausa','ambient');
});

test('Busca cancelada, capítulo e episódio novo', async t => {
  const {key, state, read} = await demo(t, 'barra', {manual:true});
  await key(right, back);
  assert.equal(await read(() => s.t), 1122);
  await key(right, down);
  await state('atalhos','legendas');
  assert.equal(await read(() => s.t), 1132);
  await key(up);
  await key(up, right, enter);
  await state('barra','track');
  assert.equal(await read(() => s.t), 1266);
  await key('3', down, enter);
  assert.deepEqual(await read(() => [s.ep, s.t]), [5, 0]);
});

test('Filme, episódio final e abertura', async t => {
  const film = await demo(t, 'filme');
  await film.key(left, enter);
  await film.state('relacionados');
  assert.equal(await film.p.locator('#buttons [data-do="proximo"]').count(), 0);
  const last = await demo(t, 'fim');
  await last.key(enter);
  await last.state('atalhos','proximo');
  assert.equal(await last.read(() => s.ep), 9);
  const skip = await demo(t, 'inicio', {manual:true});
  await skip.key(enter);
  assert.equal(await skip.read(() => s.t), 96);
});

test('Créditos pausam em Ficar e retomam com pelo menos dois segundos', async t => {
  const {key, tick, state, read} = await demo(t, 'creditos', {manual:true});
  await tick(7100);
  await key(right);
  await state('creditos','stay');
  const balance = await read(() => s.remaining);
  await tick(3000);
  assert.equal(await read(() => s.remaining), balance);
  await key(left);
  assert.equal(await read(() => s.remaining), 2);
  await tick(2100);
  assert.equal(await read(() => s.ep), 5);
});

test('A Ilha respeita 900 ms e conserva a posição até a retomada', async t => {
  const {p, key, tick, read, state} = await demo(t, 'retomando', {manual:true});
  const visible = () => p.locator('#island.show.recovering').count();
  await tick(850);
  assert.equal(await visible(), 0);
  await key(left, enter, 'Space');
  await tick(100);
  assert.equal(await visible(), 1);
  assert.equal(await p.locator('#panel.open').count(), 0);
  await tick(2450);
  assert.equal(await read(() => s.t), 1122);
  await tick(150);
  await state('limpo');
  assert.equal(await visible(), 0);
  assert.deepEqual(await read(() => [setting.source,s.playing]), [1,true]);
  assert((await read(() => s.t)) > 1122);
});

test('Troca rápida silenciosa, falha esgotada e fonte manual', async t => {
  const {p, key, tick, read, state} = await demo(t, 'rapida', {manual:true});
  await tick(700);
  assert.equal(await p.locator('.recovering').count(),0);
  assert.equal(await read(() => setting.source),1);
  await key('f');
  const old = await read(() => s.t);
  await tick(5400);
  await state('limpo');
  await tick(150);
  await state('falha','retry');
  await key(down, enter, down);
  await p.keyboard.down(enter);
  await tick(560);
  await p.keyboard.up(enter);
  await state('source','useSource');
  await key(enter);
  await state('limpo');
  assert.deepEqual(await read(() => [s.t, s.playing, setting.source]),[old,true,2]);
});

test('Setas espelhadas, movimento reduzido e ponteiro', async t => {
  const {p, key, state} = await demo(t, 'atalhos', {width:1280,height:720,motion:'reduce'});
  await key('p',enter,down,enter,back);
  assert.equal(await p.locator('#tv.reduced.left #readout.above').count(),1);
  await key(left);
  await state('atalhos','audio');
  await p.locator('#buttons [data-do="legendas"]').click();
  await state('legendas','sub');
  await p.locator('[data-do="subDelay"]').click();
  await p.locator('[data-do="plus"]').click();
  await p.locator('[data-do="zero"]').click();
  await key(enter);
  await state('legendas','subDelay');
});

test('Comparador sincroniza as setas e o material, sem misturar os dois focos', async t => {
  const {p, key} = await demo(t, 'dupla', {width:1366,height:768});
  await key(down, 'g');
  const frames = p.frames().slice(1);
  assert.equal(frames.length, 2);
  for (const [i, f] of frames.entries()) {
    await f.locator('#tv.solid[data-choice="atmos"]').waitFor({timeout:3000});
    assert.equal(await f.locator('#tv.discreet').count(), i);
  }
  await p.locator('nav [data-view="legendas"]').click();
  await key(enter, down);
  for (const f of frames) await f.locator('#tv[data-choice="read2"]').waitFor({timeout:3000});
});

test('Cenários da prévia mantêm a tela inteira e devolvem as setas ao player', async t => {
  const {p, state, read, key} = await demo(t, '', {motion:'reduce'});
  for (const [width,height] of [[390,844],[844,390],[866,720],[1024,768],[1366,768],[1920,1080]]) {
    await p.setViewportSize({width,height});
    await p.evaluate(() => new Promise(done => requestAnimationFrame(() => requestAnimationFrame(() => done()))));
    const inside = await read(() => {
      const rect=id=>document.getElementById(id).getBoundingClientRect();
      const player=rect('tv');
      return ['tv','scenario','scenes','full'].every(id => {
        const r=rect(id);
        return r.width>0 && r.height>0 && r.left>=-.5 && r.top>=-.5 &&
          r.right<=innerWidth+.5 && r.bottom<=innerHeight+.5;
      }) && player.bottom<=rect('lab').top+.5 && Math.abs(player.width-player.height*16/9)<.1;
    });
    assert(inside, width + ' × ' + height);
  }
  for (const [view,layer] of Object.entries({
    fontes:'fontes', inicio:'pular', capitulos:'capitulos', episodios:'episodios', fim:'atalhos',
    filme:'atalhos', estilo:'estilo', proporcao:'proporcao', ajustes:'ajustes'
  })) {
    await p.selectOption('#scenario',view);
    await state(layer);
    assert.equal(await read(() => document.activeElement.id),'tv');
  }
  for (const view of ['barra','legendas','audio','opcoes','pausa','creditos','atalhos']) {
    await p.locator('#scenes [data-view="'+view+'"]').click();
    await state(view);
    assert.equal(await read(() => document.activeElement.id),'tv');
  }
  await key(right);
  await state('atalhos','audio');
});

test('Voltar durante uma troca cancela a espera e impede reabertura tardia', async t => {
  const {p, key, tick, read, state} = await demo(t, 'retomando', {manual:true});
  await tick(1100);
  await key(back);
  await state('sair','continue');
  await tick(5500);
  assert.deepEqual(await read(() => [s.failure,setting.source,s.t]), [null,0,1122]);
  assert.equal(await p.locator('#island.recovering').count(),0);
  await state('sair','continue');
});
