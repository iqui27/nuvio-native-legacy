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
  await p.locator('nav [data-view="movimento"]').click();
  await p.waitForFunction(()=>document.querySelector('iframe').style.transform==='none');
  await key(enter,'k');
  for (const f of frames) await f.locator('#tv[data-layer="allSubs"][data-motion="cresce"]').waitFor({timeout:3000});
  await p.waitForFunction(()=>document.querySelector('iframe').style.transform!=='none');
  await key(back);
  await p.waitForFunction(()=>document.querySelector('iframe').style.transform==='none');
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

test('Índice abre cada percurso com estado e foco válidos nos dois materiais', async t => {
  const {p, read, key, state} = await demo(t, 'menus', {manual:true,motion:'reduce'});
  await p.goto(local('menus.html'));
  await state('menus','example0');
  await key(up,right,down,enter);
  await state('legList','read1');
  await key(back);
  await state('menus','example0');
  assert.equal(await read(()=>s.indexTab),1);
  const result=await read(()=>{
    const entries=[],errors=[];
    for(const solid of [false,true]){
      pref.solid=solid;
      for(const [index,[group,rows]] of studies.entries()){
        for(const [pos,[name]] of rows.entries()){
          Object.assign(setting,controlDefaults,sourceDefaults);
          scenario('menus');s.indexTab=index;choose('example'+pos);activate();
          const title=isSheet()?$('page').querySelector('header b')?.textContent:s.layer;
          const scope=isSheet()?$('page'):tv;
          if(!title||title==='Player'||scope.textContent.includes('undefined'))errors.push([name,title]);
          const free=['limpo','proporcao'].includes(s.layer);
          const choices=tv.querySelectorAll('.chosen');
          if(!free&&(choices.length!==1||choices[0]?.dataset.do!==s.id))errors.push([name,'foco',choices.length,s.id]);
          const focus=choices[0]?.getBoundingClientRect();
          if(focus&&(focus.left<-.5||focus.top<-.5||focus.right>innerWidth+.5||focus.bottom>tv.getBoundingClientRect().bottom+.5))
            errors.push([name,'corte',s.id]);
          if(isSheet()){
            const ids=[...scope.querySelectorAll('button[data-do]:not(:disabled)')].map(b=>b.dataset.do);
            if(new Set(ids).size!==ids.length)errors.push([name,'ação ambígua']);
          }
          entries.push([group,name,s.layer,title]);
          back();
          if(s.layer!=='menus'||s.indexTab!==index||s.id!=='example'+pos||s.failure||s.sourceError)
            errors.push([name,'retorno',s.layer,s.indexTab,s.id]);
        }
      }
    }
    return {entries,errors};
  });
  assert.deepEqual(result.errors,[]);
  assert.equal(result.entries.length,192);
});

test('Atalhos originais das doze folhas e dos momentos do Pencil', async t=>{
  const {key,state,p}=await demo(t,'menus',{extra:'&estudo=folhas',motion:'reduce'});
  for(const [k,layer] of Object.entries({'1':'opcoes','2':'legendas','3':'audio','4':'estilo','5':'fontes','6':'episodios',
    '7':'mais','8':'cast','9':'perdi','0':'marcas','-':'info',h:'rate'})){
    await key(k);await state(layer);
  }
  await p.goto(local('index.html')+'?tv&view=retomar&estudo=momentos');
  for(const [k,layer] of Object.entries({r:'retomar',z:'sleep',x:'falha',j:'mini',n:'creditos',y:'dolby',p:'pular',l:'capitulos'})){
    await key(k);await state(layer);
  }
});
test('Estilo horizontal mostra a legenda, preserva a escolha e respeita oito alturas',async t=>{
  const {key,state,read,p}=await demo(t,'estilo',{manual:true,motion:'reduce'});
  assert.equal(await read(()=>$('panel').offsetWidth),1824);
  await key(enter,right,right,back);
  assert.equal(await read(()=>setting.size),120);
  await key(enter,right,enter,right,enter,down,down);
  await state('choice','option2');
  assert.equal(await read(()=>setting.font),0);
  assert.match(await read(()=>$('subtitle').innerHTML),/Georgia/);
  await key(enter);
  assert.deepEqual(await read(()=>[setting.size,setting.font]),[125,2]);
  await p.locator('[data-do="color"]').click();
  assert.equal(await p.locator('.palette .swatch').count(),72);
  await key(right,enter);
  assert.equal(await read(()=>setting.color),1);
  await p.locator('[data-do="position"]').click();
  await key(up,up,up,up,up,enter);
  assert.equal(await read(()=>setting.position),8);
  await key(enter,down,back);
  assert.equal(await read(()=>setting.position),8);
  await p.locator('[data-do="background"]').click();
  await key(down,enter);
  await p.locator('[data-do="shade"]').click();
  await key(left,enter);
  assert.equal(await read(()=>setting.shade),60);
  await p.locator('[data-do="resetStyle"]').click();
  assert.equal(await read(()=>Object.keys(initialStyle).every(k=>setting[k]===initialStyle[k])),true);
});
test('Legendas preserva sincronia cancelada, permite segunda faixa, busca e troca de idioma',async t=>{
  const {key,state,read,p,tick}=await demo(t,'legendas',{manual:true,motion:'reduce'});
  await key(down,enter,right,enter,down,enter);
  await state('sync','autoSync');
  assert.deepEqual(await read(()=>[setting.subDelay,setting.sync]),[50,false]);
  await key(down,enter,back);await tick(1500);
  assert.deepEqual(await read(()=>[setting.subDelay,setting.sync]),[50,false]);
  await key(enter,down,enter);await tick(1500);
  assert.deepEqual(await read(()=>[setting.subDelay,setting.sync]),[0,true]);
  await key(back,right,enter,down,down,enter);
  assert.equal(await read(()=>setting.second),2);
  await key(down,enter);await state('searchSubs','lang0');
  await key(right);await tick(950);await state('searchSubs','result0');
  await key(down,enter);await state('legendas','searchSubs');
  assert.deepEqual(await read(()=>[setting.sub,setting.second,setting.online[0]]),[2,0,'1080p.WEB-DL']);
  await key(down,enter);
  assert.equal(await p.locator('.subChoice').count(),14);
  await key(down,enter);
  assert.deepEqual(await read(()=>[setting.sub,setting.variant,setting.online]),[2,1,null]);
});
test('Busca sem resultados e falha de serviço permitem recuperação local',async t=>{
  for(const view of ['buscaVazia','buscaErro']){
    const {key,state,tick,read}=await demo(t,view,{manual:true,motion:'reduce'});
    await state('searchSubs','repeatSearch');
    await key(enter);await tick(900);
    await state('searchSubs','result0');
    await key(back);await state('legendas','searchSubs');
    assert.equal(await read(()=>setting.online),null);
  }
});
test('Outra versão conserva a imagem. Volume usa a plataforma e modo noite tem prévia',async t=>{
  const {key,state,read,p}=await demo(t,'audio',{manual:true,motion:'reduce'});
  assert.equal(await p.locator('[data-do=volume]').isDisabled(),true);
  await key(down,right,enter,down,back);
  assert.equal(await read(()=>setting.night),0);
  await key(enter,down,enter,down,down,enter);
  await state('audioSources','soundSource3');
  await key(down,enter);
  assert.deepEqual(await read(()=>[setting.external,setting.source,setting.audioSource,s.t,setting.night]),[true,0,4,1122,1]);
  await key(enter);
  assert.equal(await read(()=>setting.external),false);
  await key('a',right,enter,right,enter);
  assert.equal(await read(()=>setting.volume),110);
});
test('Fontes distingue OK curto, OK longo, explicação e áudio sem trocar o quadro',async t=>{
  const {p,key,tick,state,read}=await demo(t,'fontes',{manual:true,motion:'reduce'});
  await key(down,'i');await state('why','useSource');
  assert.match(await p.locator('.facts').innerText(),/126 Mb/);
  await key(back);await state('fontes','src1');
  await p.keyboard.down(enter);await tick(580);await p.keyboard.up(enter);
  await state('source','useSource');
  await key(down,down,enter);await state('files','asset3');
  await key(up,up,up,up,right);await state('files','fileTab1');
  await key(down,enter);await state('assetPreview','return');
  await key(back,back,down,enter);await state('copies','copy0');
  await key(back,up,up,enter);
  await state('limpo');
  assert.deepEqual(await read(()=>[setting.source,setting.audioSource,setting.external]),[0,1,true]);
  await key('2',down,enter);await state('limpo');
  assert.equal(await read(()=>setting.source),1);
});
test('Fontes rola, muda texto, selos e ordem, trata filtros e quatro estados de oferta',async t=>{
  const {p,key,read,state,tick}=await demo(t,'fontes',{manual:true,motion:'reduce'});
  await key(...Array(8).fill(down));await state('fontes','src8');
  assert((await read(()=>document.querySelector('.sourceWindow').scrollTop))>0);
  await key('t','d','b','o','c');await state('fontes','src8');
  assert.deepEqual(await read(()=>[setting.fullText,setting.badgesBelow,setting.byAddon,s.cases]),[true,true,true,true]);
  await p.locator('[data-do=hidden]').click();
  await key(enter,back);
  assert.equal(await p.locator('.stream').count(),11);
  await key('w');assert.equal(await p.locator('[data-do^=service]').count(),4);
  await key('w');await tick(2000);
  assert.equal(await read(()=>s.watch),'ready');
  await key('w','w');assert.equal(await read(()=>s.watch),'empty');
  await key('w');assert.equal(await read(()=>s.watch),'error');
  await p.locator('[data-do=watchRetry]').click();await tick(2000);
  assert.equal(await read(()=>s.watch),'ready');
  await key('e','e','e');await state('fontes','clearFilters');
  await key(enter);await state('fontes','src0');
});

test('Cenas separa enviar, remover e rever a mesma marca no controle e no ponteiro',async t=>{
  const {key,read,state,p}=await demo(t,'marcas',{manual:true,motion:'reduce'});
  await key(down,right,enter);await state('sendScene','sendTo0');
  assert.equal(await read(()=>s.sceneTime),408);
  await key(down,enter);await state('marcas','saved1');
  assert.equal(await read(()=>s.sent[408]),'Rafa');
  await key(right,enter);
  assert.deepEqual(await read(()=>s.marked),[771,135]);
  await p.locator('.savedStory.open [aria-label=Enviar]').click();
  await state('sendScene','sendTo0');assert.equal(await read(()=>s.sceneTime),135);
  await key(back);
  await p.locator('.savedStory.open [aria-label=Remover]').click();
  assert.deepEqual(await read(()=>s.marked),[771]);
  await key(enter);await state('barra','track');
  assert.equal(await read(()=>s.t),771);
});
test('Ponteiro abre ações com clique longo e não escolhe nada ao soltar',async t=>{
  const {p,state,tick,read,key}=await demo(t,'fontes',{manual:true,motion:'reduce'});
  const first=p.locator('[data-do=src0]');
  await first.hover();
  await p.mouse.down();await tick(650);await p.mouse.up();
  await state('source','useSource');
  await key(back);await state('fontes','src0');
  await p.locator('[data-do=src1]').click({button:'right'});
  await state('source','useSource');
  assert.equal(await read(()=>s.detail),1);
  await key(back);await p.locator('[data-do=src1]').click();
  await state('limpo');assert.equal(await read(()=>setting.source),1);
});
test('Foco volta à pessoa, ao elenco completo e à grade do episódio',async t=>{
  const {key,state,read}=await demo(t,'elenco',{manual:true,motion:'reduce'});
  await key(down,right,right,right,enter);await state('fullCast','person0');
  await key(...Array(8).fill(down),enter);await state('person','work0');
  assert.equal(await read(()=>s.person),8);
  await key(up,down,down,enter);await state('profile','return');
  await key(back,back);await state('fullCast','person8');
  await key(back);await state('cast','fullCast');
  await key(back);await state('opcoes','cast');
});
test('Ajustes de qualidade e atalhos coloridos usam OK e Voltar',async t=>{
  const {p,key,read,state}=await demo(t,'mais',{manual:true,motion:'reduce'});
  await state('mais','quality');
  await key(enter,down,down,back);
  assert.equal(await read(()=>setting.quality),0);
  await key(enter,down,down,enter);
  assert.equal(await read(()=>setting.quality),2);
  await p.locator('[data-do=shortcuts]').click();
  await key(enter,...Array(6).fill(down),enter);
  await state('shortcuts','shortcut0');
  await key('F1');await state('audio','sound');
  await key('v');await state('menus');
});
test('Avaliar congela a contagem dos créditos e permite fechar sem escolher',async t=>{
  const {key,tick,read,state}=await demo(t,'creditos',{manual:true,motion:'reduce'});
  await tick(6900);await key(right,right,enter);
  await state('rate','vote0');
  const seconds=await read(()=>s.remaining);
  await key(down,enter,right,enter);
  await state('creditos','rate');
  await tick(4000);
  assert.deepEqual(await read(()=>[s.rating,s.remaining]),['4 de 5',seconds]);
  await key(enter,back,left,left);
  assert.equal(await read(()=>s.remaining),2);
  await tick(2050);await state('barra','track');
  assert.equal(await read(()=>s.ep),5);
});
test('Temporadas, reações e convites ficam na simulação',async t=>{
  const {key,read,state,p}=await demo(t,'episodios',{manual:true,motion:'reduce'});
  await key(up,up,up,up,right,down,down,enter);
  assert.deepEqual(await read(()=>[s.season,s.ep,s.t]),[2,2,0]);
  await key('1');await p.locator('[data-do=room]').click();
  await p.locator('[data-do=roomMode2]').click();
  await state('opcoes','room');
  await p.locator('[data-do=invite]').click();await key(enter,back);
  assert.deepEqual(await read(()=>s.invited),[0]);
  await p.locator('[data-do=react]').click();await key(right,enter);
  assert.equal(await read(()=>s.reaction),'Susto');
});
test('Fontes, estilo e áudio ficam no quadro em vários tamanhos de tela',async t=>{
  const {p,read}=await demo(t,'menus',{motion:'reduce',manual:true});
  for(const [width,height] of [[1920,1080],[1280,720],[844,390],[390,844]]){
    await p.setViewportSize({width,height});
    await p.evaluate(()=>resize());
    const issues=await read(()=>{
      const bad=[];
      for(const view of ['menus','movimento','roda-lista','desdobra-escolha','cresce-regua','estilo','cor','legendas','audio','mais','episodios','elenco','sala5','addon','onde','info','creditos','avaliar','sono']){
        scenario(view);
        const pane=onBar()?$('osd'):isSheet()?$('panel'):$('credits');
        const r=pane.getBoundingClientRect(),t=tv.getBoundingClientRect();
        if(r.left<t.left-.6||r.right>t.right+.6||r.top<t.top-.6||r.bottom>t.bottom+.6)bad.push([view,'painel']);
        for(const b of pane.querySelectorAll('.chosen,.actrow .pill,.person b,.name,.copy strong,.studyEntry strong')){
          if(b.scrollWidth>b.clientWidth+3&&b.clientWidth>0)bad.push([view,b.textContent.slice(0,40),'corte']);
        }
      }
      return bad;
    });
    assert.deepEqual(issues,[],width+' × '+height+' '+JSON.stringify(issues));
  }
});

test('Os dois atalhos entre Legendas e Áudio devolvem o foco à linha de origem',async t=>{
  const {p,key,state}=await demo(t,'legendas',{motion:'reduce'});
  await p.locator('[data-do=toAudio]').click();
  await state('audio','sound');
  await key(enter,down,back,back);
  await state('legendas','toAudio');
  await key(enter);
  await p.locator('[data-do=toSubs]').click();
  await state('legendas','toAudio');
  await key(back,right,enter);
  await state('audio','sound');
  await p.locator('[data-do=toSubs]').click();
  await state('legendas','sub');
  await key(enter,down,back,back);
  await state('audio','toSubs');
  await key(back);
  await state('atalhos','audio');
});

test('A amostra cabe embaixo do painel a 300% nas oito alturas e nas quatro fontes',async t=>{
  const {read}=await demo(t,'estilo',{motion:'reduce',manual:true});
  const errors=await read(()=>{
    const problems=[];
    for(let font=0;font<fontNames.length;font++){
      for(let position=1;position<=8;position++){
        for(const id of ['estilo','font','position','size','color','subDelay']){
          Object.assign(setting,{font,position,spacing:10,size:300,background:1});
          scenario('estilo');
          if(id!=='estilo')activate(id);
          const line=$('subtitle').querySelector('.sampleLine').getBoundingClientRect();
          const panel=$('panel').getBoundingClientRect();
          if(line.top<panel.bottom&&line.right>panel.left||line.bottom>1080||line.left<0||line.right>1920)
            problems.push([font,position,id,line.top,panel.bottom,line.left,line.right]);
        }
      }
    }
    return problems;
  });
  assert.deepEqual(errors,[]);
});

test('A segunda legenda mostra as duas frases e recusa repetir o mesmo idioma',async t=>{
  const {p,key,state,read}=await demo(t,'legendas',{motion:'reduce'});
  await p.locator('[data-do=second]').click();
  await key(down,enter);
  await state('second','second1');
  assert.equal(await read(()=>setting.second),0);
  await key(down,enter);
  await state('legendas','second');
  const sample=await p.locator('[data-do=sub] .photo').innerText();
  assert.match(sample,/Amanhã/);
  assert.match(sample,/Tomorrow/);
});

test('Movimento compara três aberturas no mesmo ajuste e respeita movimento reduzido',async t=>{
  const {key,state,read}=await demo(t,'movimento');
  const data=()=>read(()=>[tv.dataset.motion,s.studyMotion,s.id]);
  await key(enter);
  assert.deepEqual(await data(),['roda','auto','file0']);
  await key(down,down);
  for(const variant of ['cresce','desdobra','roda']){
    await key('k');
    assert.deepEqual(await data(),[variant,variant,'file2']);
  }
  assert.equal(await read(()=>setting.subFile),0);
  await key('m',...Array(11).fill(down));
  await state('allSubs','file13');
  assert.equal(await read(()=>document.getAnimations().filter(a=>a.playState==='running'&&a.effect?.target?.closest('#panel')).length),0);
  assert.equal(await read(()=>{
    const selected=$('page').querySelector('.chosen').getBoundingClientRect(),area=$('page').querySelector('.stack').getBoundingClientRect();
    return selected.top>=area.top&&selected.bottom<=area.bottom+1;
  }),true);
  await key(back);
  await state('menus','example0');
  await key('m',right,enter);
  assert.deepEqual(await data(),['desdobra','auto','option0']);
  await key(back,right,enter);
  assert.deepEqual(await data(),['cresce','auto','apply']);
  await key(back);
  await state('menus','example2');
});

test('Cenas e resumo mantêm as fotos durante a expansão sem perder a ação',async t=>{
  const {p,key,state,read}=await demo(t,'marcas');
  for(const [view,sel,choice] of [['marcas','.savedStory .photo','saved1'],['resumo','.story .photo','moment1']]){
    await p.evaluate(v=>scenario(v),view);
    const first=await p.locator(sel).first().elementHandle();
    await key(down);
    await state(view==='marcas'?'marcas':'perdi',choice);
    assert.equal(await first.evaluate(el=>el.isConnected),true);
    assert.equal(await read(()=>$('page').querySelector('.markerLine i:nth-child(2)').classList.contains('on')),true);
    if(view==='marcas'){
      await key(right);
      assert.equal(await p.locator('.savedStory.open .sceneTools button.on').getAttribute('aria-label'),'Enviar');
      await key(enter,back);
      await state('marcas','saved1');
    }
  }
});
