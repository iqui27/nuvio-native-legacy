'use strict';
// Demonstração isolada. Nenhum evento daqui grava preferências no player.
const $ = id => document.getElementById(id);
const params = new URLSearchParams(location.search);
const tv = $('tv');
const media = window.midia || {};
const assets = '../../../deploy/app/art/';
const icones = 'pl_revela-sliders pl_revela-sliders-f pl_revela-layers pl_revela-layers-f pl_revela-episodes pl_revela-episodes-f pl_revela-captions pl_revela-captions-f pl_revela-audio pl_revela-audio-f pl_revela-next pl_revela-next-f pl_chevron-down pl_chevron-left pl_chevron-right pl_check pl_captions pl_audio-lines pl_skip-forward pl_play-f pl_pause-f pl_rotate-ccw pl_list pl_list-video pl_bookmark pl_bookmark-f pl_info pl_film pl_users pl_layers aj_clock aj_headphones aj_sliders-horizontal aj_timer aj_activity aj_list-filter aj_expand aj_image aj_bookmark-plus aj_sparkles aj_settings-2 aj_type aj_refresh-cw aj_eye aj_user-round aj_move-horizontal aj_circle-play pl_list-end';
const pictures = {
  hero:'guia20/severance-hero.jpg', film:'guia20/arrival-hero.jpg', logo:'guia20/severance-logo.png',
  credit:'guia20/severance-hero.jpg', dv:'badges/v-dv.webp', atmos:'badges/a-atmos.webp'
};
const art = key => media[key] || (/^cap[1-6]$/.test(key) && media.hero) ||
  assets + (pictures[key] || `icones/${key}.png`);
const cap = n => art(`cap${(Math.abs(n) % 6) + 1}`);
const i = (name,size=28) => `<i class="icon" aria-hidden="true" style="--mask:url('${art(name)}');--size:${size}px"></i>`;
const img = (key,cls='') => `<img alt="" class="${cls}" src="${art(key)}">`;
const chevron = i('pl_chevron-right',21);
const sign = dir => i('pl_chevron-'+(dir<0?'left':'right'),22);
const check = i('pl_check',25);
const dots = (n,value) => `<span class="dots">${Array.from({length:n},(_,k)=>`<i class="${value===k?'on':''}"></i>`).join('')}</span>`;
const sound = '<span class="audioLines"><i></i><i></i><i></i></span>';
const clock = () => performance.now();
const limit = (n,lo,hi) => Math.max(lo,Math.min(hi,n));
const pad = n => (''+n).padStart(2,'0');
function time(n) {
  n = Math.max(0,Math.floor(n));
  return `${n>=3600 ? Math.floor(n/3600)+':':''}${n>=3600?pad(Math.floor(n/60)%60):Math.floor(n/60)}:${pad(n%60)}`;
}
const labelTime = n => !n?'0 s':`${n>0?'+':'−'}${(Math.abs(n)/1000).toFixed(2).replace(/0$/,'').replace('.',',')} s`;
const titles = ['Good News About Hell','Half Loop','In Perpetuity','The You You Are','The Grim Barbarity of Optics and Design','Hide and Seek','Defiant Jazz',"What’s for Dinner?",'The We We Are'];
const summaries = [
  'Mark recebe uma nova colega. Para Helly, o primeiro dia traz mais perguntas do que respostas.',
  'A equipe se prepara para uma visita. Mark recebe um convite inesperado.',
  'Uma visita pelo prédio leva a equipe a conhecer um pouco mais da história da Lumon.',
  'Mark descobre mais sobre Petey. Helly decide ir além, enquanto Irving recebe uma visita inesperada.',
  'Mark e Helly exploram os corredores da Lumon. Irving tenta entender o que aconteceu na sala de descanso.',
  'Um encontro inesperado põe à prova os limites entre os departamentos.',
  'A equipe toma uma decisão importante durante uma celebração no escritório.',
  'Mark tenta unir as peças do que viu. Os colegas preparam uma surpresa.',
  'Os colegas de Mark têm a oportunidade de conhecer uma parte desconhecida de suas vidas.'
];
const actors = [['Adam Scott','Mark'],['Britt Lower','Helly'],['John Turturro','Irving'],['Zach Cherry','Dylan'],['Patricia Arquette','Cobel']];
const audio = ['Inglês','Português (BR)','Espanhol','Inglês · Comentários'];
const formats = ['Dolby Atmos','Dolby Digital Plus · 5.1','Dolby Digital Plus · 5.1','AAC · Estéreo'];
const subs = ['Desligada','Português (BR)','Inglês','Espanhol','Francês'];
const lines = ['','Amanhã é um novo dia.','Tomorrow is a new day.','Mañana es otro día.','Demain est un autre jour.'];
const ratios = ['Original','Recortar','Esticar','Zoom leve','Zoom cinema','Zoom ultra','Ajustar à altura','Ajustar à largura'];
const rates = [0.5,0.75,1,1.1,1.25,1.5,1.75,2];
const sources = [
  ['Aurora','4K Dolby Vision','18,0 GB','Dolby Atmos'],['Órbita','4K HDR10','9,0 GB','Dolby Digital Plus'],
  ['Horizonte','4K HDR10','6,0 GB','Dolby Digital Plus'],['Aurora','1080p HDR','4,5 GB','5.1'],['Órbita','1080p SDR','3,6 GB','Estéreo']
];
const cuts = [0,191,754,1266,2001,2577,3271];
const chapterNames = ['Prólogo','O elevador','Refinamento de macrodados','Bem-estar','A sala de descanso','No corredor','Créditos'];
const labels = {opcoes:'Opções',fontes:'Fontes',episodios:'Episódios',relacionados:'Relacionados',legendas:'Legendas',audio:'Áudio',proximo:'Próximo episódio'};
const icons = {opcoes:'sliders',fontes:'layers',episodios:'episodes',relacionados:'episodes',legendas:'captions',audio:'audio',proximo:'next'};
const pref = {
  left:params.get('lado')==='esquerda',above:params.get('info')==='acima',solid:params.has('solido'),
  reduced:params.has('reduzido') || matchMedia('(prefers-reduced-motion: reduce)').matches,
  accent:params.get('cor')==='rosa'?1:params.get('cor')==='branco'?2:0,discreet:params.has('discreto')
};
const setting = {sub:1,sound:0,variant:0,second:0,subDelay:0,audioDelay:0,speed:2,size:120,font:0,color:0,shadow:true,
  ratio:0,source:0,stats:false,timer:0,dv:true,atmos:true,filter:0,external:false,only4k:false,auto:true};
let s;
function initial(film=false) {
  return {layer:'barra',id:'track',back:[],film,ep:4,t:1122,duration:film?6960:3430,playing:true,active:false,
    last:clock(),tick:clock(),marked:[],failure:null,remaining:8,noticeUntil:0,
    chapter:2,trial:0,oldTime:0,autoShown:false,sourceError:false};
}
const series = () => s.film?'A Chegada':'Severance';
const episode = (ep=s.ep) => s.film?'2016 · Ficção científica':`T1 E${ep} · ${titles[ep-1]}`;
const chapter = () => Math.max(0,cuts.findLastIndex(c=>c<=s.t));
const rowIds = () => s.film?['opcoes','fontes','relacionados','legendas','audio']:['opcoes','fontes','episodios','legendas','audio','proximo'];
const physical = () => pref.left ? rowIds().reverse():rowIds();
const speed = () => `${String(rates[setting.speed]).replace('.',',')}×`;
const still = () => !s.active;
const canSkip = () => s.t>=20 && s.t<96 && !s.film;
const hasNext = () => !s.film && s.ep<titles.length;
const onBar = () => ['barra','atalhos','capitulos','busca','pular'].includes(s.layer);
const isSheet = () => !onBar() && !['limpo','pausa','creditos','quadro','ambiente','proporcao','sair'].includes(s.layer);
const show = (el,on) => { $(el).classList.toggle('show',Boolean(on)); $(el).inert=!on; };
function html(el,value) {
  const node = $(el);
  if (node.previousHTML !== value) { node.innerHTML=value; node.previousHTML=value; }
}
function resize() {
  const m = $('demo').getBoundingClientRect();
  tv.style.transform=`scale(${Math.min(m.width/1920,m.height/1080)})`;
}
function say(message) {
  s.noticeUntil=clock()+1800;
  $('notice').textContent=message;
  $('accessible').textContent=message;
  show('notice',true);
}
function go(layer,id='',remember=true) {
  if (remember) s.back.push({layer:s.layer,id:s.id});
  s.layer=layer; s.id=id; s.last=clock(); s.noticeUntil=0;
  if (layer==='proporcao') s.trial=setting.ratio;
  if (layer==='capitulos') s.chapter=chapter();
  if (layer==='legList') s.variant=s.variantOf===setting.sub?setting.variant:0;
  if (layer==='fontes') setting.filter=0;
  if (layer==='creditos') {s.remaining=8;s.autoShown=true;}
  if (layer==='pausa') s.playing=false;
  render();
}
function base(layer,id) {
  s.back=[];
  go(layer,id,false);
}
function back() {
  if (s.layer==='busca') s.t=s.oldTime;
  if (s.layer==='creditos') return base('limpo','');
  if (s.layer==='pausa') return base('barra','track');
  if (s.layer==='limpo') {s.failure=null;return go('sair','continue');}
  if (s.layer==='sair') return s.sourceError?base('falha','retry'):base('limpo','');
  if (s.layer==='falha') return base('sair','retry');
  if (s.layer==='atalhos'||s.layer==='barra') return base('limpo','');
  if (s.layer==='pular') return base('barra','track');
  const from=s.back.pop();
  if (from) {s.layer=from.layer;s.id=from.id;s.last=clock();s.noticeUntil=0;render();}
  else base('barra','track');
}
function choose(id) {
  if(s.layer==='legList'&&id!==s.id&&id.startsWith('read')){
    s.variantOf=Number(id.slice(4));
    s.variant=s.variantOf===setting.sub?setting.variant:0;
  }
  if (s.layer==='creditos' && s.id==='stay' && id==='next') s.remaining=Math.max(2,s.remaining);
  s.id=id;
  render();
}
function playAt(t,keep=false) {
  s.t=limit(t,0,s.duration);s.autoShown=false;
  if (!keep) s.playing=true;
  base('barra','track');
}
function togglePlayback() {
  s.playing=!s.playing;
  base('barra','track');
}
function playEpisode(ep) {
  if(ep<1||ep>titles.length) return;
  s.ep=ep;s.marked=[];s.failure=null;s.sourceError=false;
  playAt(0);
}
function information(id) {
  switch(id) {
    case 'legendas':return subs[setting.sub]+(setting.sub && setting.variant?' · SDH':'');
    case 'audio':return audio[setting.sound]+' · '+formats[setting.sound];
    case 'proximo':return hasNext()?titles[s.ep]:'Fim da temporada';
    case 'episodios':return `T1 · ${s.ep} de ${titles.length}`;
    case 'relacionados':return 'Mais para assistir';
    case 'fontes':return `${sources[setting.source][1]} · ${sources[setting.source][0]}`;
    case 'opcoes':return `${speed()} · ${ratios[setting.ratio]}`;
    default:return '';
  }
}
let previousFocus='';
function renderRail() {
  const all=rowIds(), quick=['legendas','audio',s.film?'relacionados':'proximo'];
  const full=s.layer==='atalhos', seeking=['busca','capitulos'].includes(s.layer);
  $('brand').style.display=seeking?'none':'';
  $('buttons').style.display=seeking?'none':'';
  html('brand',`${s.film?'<b>A Chegada</b>':img('logo')}<p>${episode()}</p>`);
  $('track').classList.toggle('on',!full);
  $('chapterLabel').hidden=full||s.film||seeking||s.layer==='pular';
  if(!$('chapterLabel').hidden) html('chapterLabel',`Capítulo ${chapter()+1}<b>${chapterNames[chapter()]}</b>`);
  html('chapters',s.film?'':cuts.slice(1).map(v=>`<span style="left:${v/s.duration*100}%"></span>`).join(''));
  const disc=(k,index)=>{
    const icon='pl_revela-'+icons[k],isExtra= !quick.includes(k);
    return `<button data-do="${k}" aria-label="${labels[k]}" class="disc ${isExtra?'extra':''} ${k==='proximo'&&!hasNext()?'inactive':''}" style="--delay:${Math.max(0,all.length-4-index)*34}ms"><span class="icon line" style="--mask:url('${art(icon)}')"></span><span class="icon filled" style="--mask:url('${art(icon+'-f')}')"></span></button>`;
  };
  html('buttons',`<button id="expand" data-do="expand" aria-label="Mostrar todos os atalhos">${i('pl_chevron-down',30)}</button>`+all.map(disc).join(''));
  $('buttons').classList.toggle('full',full);
  for (const d of $('buttons').querySelectorAll('.extra')) d.inert=!full;
  $('expand').inert=full;
  const next=s.id==='proximo'&&hasNext();
  const text=full?`<div><span>${labels[s.id]}${next?' · T1 E'+(s.ep+1):''}</span><b>${information(s.id)}</b></div>`:'';
  html('readout',text+(next&&!pref.above?img('cap'+(s.ep%6+1)):''));
  $('readout').className=[pref.left&&!pref.above?'left':'',pref.above?'above':'',next?'long':''].join(' ');
  $('readout').style.setProperty('--edge',(64+(all.length-1)*92+72+34)+'px');
  if (full && s.id!==previousFocus) {
    void $('readout').offsetWidth;
    $('readout').classList.add('play');
  }
  previousFocus=full?s.id:'';
  if (seeking) {
    const list=s.layer==='capitulos'?cuts.map((n,index)=>({n,index})).filter(o=>Math.abs(o.index-s.chapter)<3):
      [-1,0,1].map(m=>({n:limit(s.t+m*10,0,s.duration),index:chapter()+m}));
    html('seek',list.map(({n,index})=>{
      const chapterMode=s.layer==='capitulos',action=chapterMode?'cap'+index:'seek'+n;
      return `<button data-do="${action}" class="preview"><img alt="" src="${cap(index)}"><span>${time(n)}${chapterMode?' · '+chapterNames[index]:''}</span></button>`;
    }).join(''));
  } else html('seek','');
}
// As folhas usam a mesma anatomia. A marca pertence ao valor em uso.
function item(id,body,cls='',disabled=false) {
  return `<button class="item ${cls}" data-do="${id}" ${disabled?'disabled':''}>${body}</button>`;
}
const row = (id,icon,title,value='',arrow=true) =>
  item(id,`${icon?i(icon):''}<span class="name">${title}</span>${value!==''?`<small>${value}</small>`:''}${arrow?chevron:''}`);
const toggle = (id,icon,title,on) => row(id,icon,title,`<span class="switch ${on?'on':''}" role="switch" aria-checked="${on}" aria-label="${title}"></span>`,false);
const pick = (name,values,current) => values.map((v,index)=>
  row(name+index,index===current?'pl_check':null,v,index===current?'Em uso':'',false)).join('');
const note = t=>`<p class="footnote">${t}</p>`;
const subhead = t=>`<p class="subhead">${t}</p>`;
const small = (id,label,value,badge='',disabled=false)=>item(id,
  `<div class="copy"><small>${label}</small><strong>${value}</strong></div>${badge}`,'card',disabled);
const card = (id,icon,label,value='',disabled=false)=>item(id,i(icon)+
  `<div class="copy"><strong>${label}</strong>${value?`<small>${value}</small>`:''}</div>`,'card',disabled);
const bars = () => `<span class="meter">${[13,24,34,22,37,52,26,18,38,30,12].map(h=>`<i style="height:${h}px"></i>`).join('')}</span>`;
const photo = (url,txt='')=>`<div class="photo" style="background-image:linear-gradient(transparent 50%,#0006),url('${url}')">${txt}</div>`;
const hero = (id,artwork,caption,selected,detail,n,v,canCycle=true)=>
  item(id,artwork+`<div class="copy"><small>${caption}</small><strong>${selected}</strong>
    ${detail?`<small>${detail}</small>`:''}
    ${id==='sub'?'<small>'+(n-1)+' idiomas</small>':id==='sound'?'<small>'+n+' faixas</small>':dots(n,v)}</div>
    <span class="arrows">${canCycle?sign(-1)+sign(1):i('pl_chevron-down',24)}</span>`,'card hero');
const tag = () => setting.variant?'SDH':'Embutida';
function speakers(){
  const places=[[13,16],[80,16],[8,47],[86,47],[18,77],[76,77],[39,84],[56,84]];
  return '<div class="photo speaker"><b></b>'+places.map(([x,y],k)=>
    `<i class="${k<[8,6,6,2][setting.sound]?'lit':''}" style="--x:${x}%;--y:${y}%;--d:${k*-80}ms"></i>`).join('')+'</div>';
}
function languages(audioList){
  const values=audioList?audio:subs;
  const current=audioList?setting.sound:setting.sub;
  return values.map((v,k)=>{
    const variant=k===s.variantOf?s.variant:k===current?setting.variant:0;
    const description=audioList?formats[k]:k===0?'':k<=2?`Embutida · ${variant?'SDH':'SRT'}`:'Embutida · SRT';
    return item((audioList?'listen':'read')+k,`<span class="copy"><b>${v}</b><small>${description}</small></span>`+
      (k===current&&(audioList||variant===setting.variant)?`<small>Em uso</small>${check}`:'')+
      (!audioList&&k===s.variantOf&&k>0&&k<3?sign(-1)+`<small>${variant+1} de 2</small>`+sign(1):''),'card choice');
  }).join('');
}
function episodeRows() {
  return titles.map((title,k)=>{
    const cue=k+1===s.ep;
    const meta=cue?`${time(s.t)} / ${time(s.duration)}`:k+1<s.ep?'Assistido':'57 min';
    return item('ep'+(k+1),`<img alt="" src="${cap(k)}">
      <span class="short"><small>${k+1}</small><b>${title}</b>${cue?sound:k+1<s.ep?check:''}</span>
      <span class="more"><small>E${k+1} · ${meta}</small><b>${title}</b><small>${summaries[k]}</small></span>`,'episode');
  }).join('');
}
function sourceRows() {
  const providers=['Todas','Aurora','Órbita','Horizonte'];
  const tabs=providers.map((p,n)=>item('filter'+n,p,setting.filter===n?'active':'')).join('');
  const list=sources.map(([provider,quality,gb,soundLabel],k)=>{
    if ((setting.filter && provider!==providers[setting.filter]) || (setting.only4k&&k>=3)) return '';
    const selected=k===setting.source;
    const status=selected?(s.sourceError?'Tentativa encerrada':'Reproduzindo agora'):(k===1?'Boa para esta TV':'Disponível');
    return item('src'+k,`<span class="short"><b>${quality}</b><small>${provider} · ${soundLabel}</small></span>
      <span class="short">${gb}</span><div class="more">
      <small>${selected&&!s.sourceError?sound:''}${status}</small>
      <div><strong>${quality}</strong><strong>${gb}</strong></div>
      <div><span class="marks">${k===0?img('atmos'):soundLabel}</span><small>${provider}</small></div>
      <small>${series()} ${s.film?'':`· T1 E${s.ep} `}· ${k<2?'WEB-DL':'HEVC'}</small></div>`,'source');
  }).join('');
  return `<div class="listtabs">${tabs}</div>`+toggle('only4k','aj_list-filter','Somente 4K',setting.only4k)+
    list+note('OK escolhe a fonte. Segure OK ou pressione I para ver os detalhes.');
}
function options() {
  return hero('ratio',photo(art(s.film?'film':'hero')),'Proporção',ratios[setting.ratio],'',ratios.length,setting.ratio)+
    `<div class="two">${card('restart','pl_rotate-ccw','Assistir do começo','Agora '+time(s.t),s.t<2)}
     ${card('lost','aj_clock','O que eu perdi?','Últimos minutos',s.t<60)}</div>`+
    (s.film?'':card('cast','pl_users','Neste episódio','Elenco e personagens'))+
    subhead(`Cenas marcadas · ${s.marked.length}`)+
    `<div class="two">${card('mark','pl_bookmark','Salvar',time(s.t))}${card('marks','pl_list-video','Cenas',s.marked.length?time(s.marked.at(-1)):'Nenhuma cena marcada',!s.marked.length)}</div>`+
    toggle('stats','aj_activity','Estatísticas na tela',setting.stats)+
    row('info','pl_info','Informações de reprodução')+
    row('more','aj_sliders-horizontal','Mais controles','Dolby Vision, Atmos, temporizador');
}
const rulerConfig = {
  audioDelay:['Atraso do áudio',-5000,5000,50,labelTime,0],
  subDelay:['Atraso das legendas',-5000,5000,50,labelTime,0],
  speed:['Velocidade',0,rates.length-1,1,v=>String(rates[v]).replace('.',',')+'×',2],
  size:['Tamanho das legendas',60,200,5,v=>v+'%',120]
};
function ruler(){
  const [label,lo,hi,step,format]=rulerConfig[s.field];
  const ruler=Array.from({length:43},(_,j)=>{
    const value=s.trial+(j-21)*step;
    return `<i style="--h:${value<lo||value>hi?0:value%(step*5)===0?42:22}px" class="${j===21?'active':''}"></i>`;
  }).join('');
  return `<div class="ruler"><div><button data-do="minus" aria-label="Diminuir">${sign(-1)}</button><strong>${format(s.trial)}</strong><button data-do="plus" aria-label="Aumentar">${sign(1)}</button></div><section>${ruler}</section>
    <small>${label} · ${format(lo)} a ${format(hi)}</small></div>`+
    row('apply','pl_check','Aplicar',format(s.trial),false)+row('zero','pl_rotate-ccw','Restaurar padrão','',false)+note('Use os lados para ajustar. Voltar cancela.');
}
function portrait(j){
  return media['ator'+j]?img('ator'+j):`<span class="initials">${actors[j][0].split(' ').map(part=>part[0]).join('')}</span>`;
}
function people(){
  return actors.map(([name,part],j)=>item('person'+j,
    `${portrait(j)}<b>${part}</b><small>${name}</small>`,'person')).join('');
}
function textSample(){
  const style=`font-size:${Math.round((s.field==='size'&&s.layer==='regua'?s.trial:setting.size)*.35)}px;
    color:${['white','#ffde78','#a2e5ff'][setting.color]};
    font-family:${['Inter, sans-serif','Georgia, serif','monospace'][setting.font]};
    text-shadow:${setting.shadow?'0 2px 4px #000,0 0 12px #000':'none'}`;
  return `<span style="${style}">${lines[setting.sub||1]}</span>`;
}
function moreControls(){
  return toggle('dv','aj_image','Dolby Vision',setting.dv)+toggle('atmos','aj_headphones','Dolby Atmos',setting.atmos)+
    row('timer','aj_timer','Temporizador',setting.timer?setting.timer+' min':'Desligado')+
    toggle('auto','pl_skip-forward','Próximo episódio automático',setting.auto)+
    row('setup','aj_settings-2','Botões do player',pref.left?'Esquerda':'Direita');
}
function preferences(){
  return row('side','aj_move-horizontal','Botões',pref.left?'Esquerda':'Direita',false)+
    row('above','aj_image','Informações',pref.above?'Acima':'Ao lado',false)+
    row('accent','aj_sparkles','Cor do foco',['Da arte','Rosa','Branco'][pref.accent],false)+
    row('surface','pl_layers','Material',pref.solid?'Sólido':'Vidro',false)+
    row('discreet','aj_eye','Foco nos menus',pref.discreet?'Discreto':'Claro',false)+
    row('reduced','aj_activity','Reduzir movimento',pref.reduced?'Ligado':'Desligado',false)+
    card('show','aj_circle-play','Ver no player')+note('A prévia guarda seus ajustes até você recarregar a página.');
}
function playbackInfo(){
  const source=sources[setting.source];
  return `<div class="stat"><small>Taxa do vídeo · último minuto</small><strong>28,6 Mb/s</strong>
    <svg viewBox="0 0 640 90" aria-hidden="true"><path fill="#94b6ce22" stroke="#b5cede" stroke-width="3" d="M0 90V65L26 44L50 56L100 22L140 35L170 18L210 27L260 11L295 47L340 60L386 21L420 35L473 16L505 36L550 22L590 32L640 12V90"/></svg></div>
    <div class="two">${small('buffer','Reserva','18,4 s','',true)}${small('drops','Quadros perdidos','0','',true)}</div>`+
    card('quality','pl_layers',source[1],source[0]+' · '+source[2],true)+
    card('trackDetails','pl_audio-lines',audio[setting.sound],formats[setting.sound],true)+
    toggle('stats','aj_activity','Estatísticas na tela',setting.stats);
}
function pages(){
  const p=s.layer;
  const pair=(title,body,subject='')=>({title,subject,body});
  switch(p) {
    case 'retomar':return pair('Continuar assistindo?',
      hero('continue',photo(art('hero')),series(),time(s.t)+' de '+time(s.duration),episode(),0,0,false)+
      card('restart','pl_rotate-ccw','Assistir do começo'));
    case 'legendas':return pair('Legendas',
      hero('sub',photo(art(s.film?'film':'hero'),lines[setting.sub]),'Legendas',subs[setting.sub],
        setting.sub?tag():'',subs.length,setting.sub,false)+
      small('subDelay','Atraso',labelTime(setting.subDelay),bars())+
      small('second','Segunda legenda',subs[setting.second],'<span class="sample"><i></i></span>')+
      row('allSubs','pl_list','Todas as legendas','6')+
      row('style','aj_type','Estilo das legendas',`${setting.size}% · ${['Inter','Serifada','Monoespaçada'][setting.font]}`)+
      row('toAudio','pl_audio-lines','Áudio',audio[setting.sound]));
    case 'audio':return pair('Áudio',
      hero('sound',speakers(),'Áudio',audio[setting.sound],formats[setting.sound],audio.length,setting.sound,false)+
      small('speed','Velocidade',speed(),bars())+
      (params.has('atraso')?small('audioDelay','Atraso do áudio',labelTime(setting.audioDelay),bars()):'')+
      (params.has('externo')?row('audioList','pl_list','Faixas de áudio',String(audio.length)):'')+
      row('toSubs','pl_captions','Legendas',subs[setting.sub]));
    case 'legList':return pair('Legendas',languages(false)+note('OK aplica. Voltar mantém a seleção. Os lados trocam a versão do idioma.'));
    case 'audioList':return pair('Áudio',languages(true)+note('OK aplica. Voltar mantém o áudio em uso.'));
    case 'allSubs':return pair('Todas as legendas',pick('file',['Desligada','Português · SRT','Português · SDH','Inglês · SRT','Inglês · SDH','Espanhol','Francês'],setting.sub<3?setting.sub*2-(setting.sub?1:0)+setting.variant:setting.sub+2));
    case 'second':return pair('Segunda legenda',pick('second',subs,setting.second));
    case 'estilo':return pair('Estilo das legendas',
      `<div class="sampleText" style="background-image:url('${cap(2)}')">${textSample()}</div>`+
      row('size','aj_type','Tamanho',setting.size+'%')+row('font','aj_type','Fonte',['Inter','Serifada','Monoespaçada'][setting.font])+
      row('color','aj_image','Cor',['Branca','Amarela','Azul'][setting.color])+
      toggle('shadow','aj_eye','Sombra',setting.shadow)+row('resetStyle','pl_rotate-ccw','Restaurar padrão','',false));
    case 'regua':return pair(rulerConfig[s.field][0],ruler());
    case 'fontes':return pair('Fontes',sourceRows(),`${series()}${s.film?'':` · T1 E${s.ep}`}`);
    case 'source': {
      const [provider,label,weight,audioName]=sources[s.detail];
      return pair('Detalhes da fonte',`<div class="stat"><small>${provider} · ${weight}</small><strong>${label}</strong><p>${audioName} · HEVC</p></div>`+
        card('useSource','pl_play-f','Usar esta fonte','Retomar em '+time(s.t))+
        row('return','pl_chevron-left','Voltar à lista','',false));
    }
    case 'episodios':return pair('Episódios',`<div class="listtabs"><div class="item active">Temporada 1</div></div>`+episodeRows(),series());
    case 'relacionados':return pair('Relacionados',card('switchTitle','pl_film','Severance','Continuar com T1 E4'),series());
    case 'opcoes':return pair('Opções',options(),episode());
    case 'mais':return pair('Mais controles',moreControls());
    case 'ajustes':return pair('Botões do player',preferences(),'Prévia');
    case 'info':return pair('Reprodução',playbackInfo(),'Dados simulados');
    case 'timer':return pair('Temporizador',pick('timer',['Desligado','15 min','30 min','45 min','60 min'],setting.timer/15));
    case 'falha':return pair('Reprodução interrompida',
      `<div class="stat"><p>Não foi possível retomar ${series()}.</p><small>Seu ponto está salvo em ${time(s.t)}.</small></div>`+
      card('retry','aj_refresh-cw','Tentar novamente')+
      row('manual','pl_layers','Escolher fonte',`${sources.length} opções`)+row('sense','aj_sparkles','Nuvio Sense'));
    case 'perdi':return pair('O que eu perdi?',[
      [-150,'Um encontro','O grupo encontra uma pista no corredor.'],[-75,'Uma decisão','Helly muda de ideia sobre o plano.'],[-15,'A conversa','Os colegas decidem o próximo passo.']
    ].map(([offset,name,detail],k)=>item('moment'+k,photo(cap(k))+`<div class="copy"><small>${time(s.t+offset)}</small><strong>${name}</strong><small>${detail}</small></div>`,'card hero')).join('')+
      row('resume','pl_play-f','Retomar',time(s.t),false));
    case 'marcas':return pair('Cenas marcadas',s.marked.map((t,k)=>card('saved'+k,'pl_bookmark-f',time(t),chapterNames[Math.max(0,cuts.findLastIndex(c=>c<=t))])).join('')+
      row('mark','aj_bookmark-plus','Marcar esta cena',time(s.t),false));
    case 'cast':return pair('Neste episódio',`<div class="castGrid">${people()}</div>`,episode());
    case 'person':return pair(actors[s.person][0],`<div class="sampleText portrait">${portrait(s.person)}</div>`+
      card('return','pl_chevron-left',actors[s.person][1],'Voltar ao elenco'));
    case 'comment':return pair('Comentário',`<div class="stat"><small>marcus.l · 10/10</small><p>Voltei duas vezes para rever a cena no corredor. A expressão de Irving diz tudo.</p></div>`+row('return','pl_chevron-left','Voltar à pausa','',false));
    case 'sense':return pair('Nuvio Sense',
      `<div class="stat"><small>${series()} · ${time(s.t)}</small><p>${s.sourceError?'As tentativas automáticas terminaram. Uma versão mais leve pode ajudar.':'Escolha onde quer continuar.'}</p></div>`+
      (s.sourceError?card('lighter','pl_play-f','Tentar em 1080p','Manter o ponto salvo'):card('replay','pl_rotate-ccw','Rever os últimos 30 segundos'))+
      row('return','pl_chevron-left','Voltar','',false),'Prévia');
    case 'ajuda':return pair('Como testar',
      [['Setas','Mover o foco'],['OK ou Enter','Confirmar · na barra, pausar'],['Esc ou Voltar','Recuar uma camada'],['Para baixo','Revelar os botões'],['Para cima','Barra, abertura ou capítulos'],['1 a 6','Abrir as ações da fileira'],['R ou F','Recuperar ou esgotar fontes'],['P ou M','Ajustes ou reduzir movimento'],['Barra de espaço','Pausar ou retomar']].map(([k,v])=>row('tip',null,k,v,false).replace('<button ','<button disabled ')).join('')+
      card('return','pl_chevron-left','Voltar')+note('Simulação sem rede. Tempos, faixas, fontes e respostas são exemplos.'));
    default:return pair('Player',row('return','pl_chevron-left','Voltar'));
  }
}
function pill(id,icon,title){
  return `<button class="pill" data-do="${id}">${i(icon,21)}${title}</button>`;
}
function pauseView(){
  return `<div class="body"><div>${s.film?'<h1>A Chegada</h1>':img('logo','title')}
    <div class="meta"><strong>${episode()}</strong>${s.film?'':'2022'} <b class="imdb">IMDb</b>${s.film?'7,9':'8,6'}</div>
    <p>${s.film?'Uma linguista tenta estabelecer contato com visitantes misteriosos.':summaries[s.ep-1]}</p>
    ${item('sense',i('aj_sparkles')+'<b>Nuvio Sense</b><small>Pergunte ou peça uma ação</small>','sense')}</div>
    <div>${item('comment','Voltei duas vezes para rever a cena no corredor. A expressão de Irving diz tudo.<small>10/10　marcus.l · 254 curtidas</small>','review')}
      ${s.film?'':`<div class="people">${people()}</div>`}</div></div>
    <div class="line">${time(s.t)}<b><i style="width:${s.t/s.duration*100}%"></i></b>−${time(s.duration-s.t)}</div>
    <div class="actrow">${pill('resume','pl_play-f','Retomar')}${s.t>=60?pill('lost','aj_sparkles','O que eu perdi?'):''}
    ${pill('mark',s.marked.includes(Math.round(s.t))?'pl_bookmark-f':'pl_bookmark',s.marked.includes(Math.round(s.t))?'Cena marcada':'Marcar cena')}
    ${s.marked.length?pill('marks','pl_list','Cenas ('+s.marked.length+')'):''}
    ${pill('ambient','aj_image','Ambiente')}</div>`;
}
function creditsView(){
  const ep=hasNext(),showCount=ep&&setting.auto&&s.id!=='stay';
  return `<img alt="" src="${ep?cap(s.ep):art(s.film?'hero':'film')}"><div class="copy">
    <div class="count">${showCount?'<i class="ring"></i><span id="seconds"></span>':ep&&setting.auto?'A seguir · pausado':ep?'A seguir':'Relacionado'}</div>
    <h2>${ep?episode(s.ep+1):s.film?'Severance':'A Chegada'}</h2>
    <p>${ep?summaries[s.ep]:s.film?'2022 · Drama':'2016 · Ficção científica'}</p>
    <div class="actrow">${pill('next','pl_skip-forward',ep?'Próximo episódio':'Assistir')}${pill('stay','pl_list-end','Ficar nos créditos')}</div></div>`;
}
function visibleActions(){
  const section = isSheet()||s.layer==='sair' ? 'page':s.layer==='pausa'?'pause':s.layer==='creditos'?'credits':'buttons';
  return [...$(section).querySelectorAll('button[data-do]:not(:disabled)')].filter(b=>!b.inert);
}
function renderFocus(){
  const layer=s.layer;
  const section = isSheet()||layer==='sair'?'page':layer==='pausa'?'pause':layer==='creditos'?'credits':layer==='pular'||layer==='ambiente'?'skip':'osd';
  const buttons=[...$(section).querySelectorAll('[data-do]:not(:disabled)')];
  let focused=buttons.find(b=>b.dataset.do===s.id);
  if(!focused && section==='page') {
    focused=buttons.find(b=>!['minus','plus'].includes(b.dataset.do));
    if(focused) s.id=focused.dataset.do;
  }
  if(layer==='limpo'&&!s.failure&&canSkip()) focused=$('skip').firstElementChild;
  tv.querySelectorAll('.chosen').forEach(b=>{
    if(b!==focused) {b.classList.remove('chosen');b.removeAttribute('aria-current');}
  });
  if(focused) {
    focused.classList.add('chosen');focused.setAttribute('aria-current','true');
    const activeLabel=focused.getAttribute('aria-label')||focused.textContent;
    const live=activeLabel+(s.layer==='atalhos'?' '+information(s.id):'');
    if($('accessible').textContent!==live) $('accessible').textContent=live;
    const parent=focused.closest('.stack');
    if(parent) {
      const ensure=()=>{
        if(!focused.isConnected||!focused.classList.contains('chosen'))return;
        const rect=focused.getBoundingClientRect(),limit=parent.getBoundingClientRect(),scale=tv.getBoundingClientRect().width/1920;
        if(rect.bottom>limit.bottom) parent.scrollTop+=Math.ceil((rect.bottom-limit.bottom)/scale)+6;
        if(rect.top<limit.top) parent.scrollTop-=Math.ceil((limit.top-rect.top)/scale)+6;
      };
      ensure();
      if(!pref.reduced && (s.layer==='episodios'||s.layer==='fontes')) setTimeout(ensure,246);
    }
  }
  for(const el of tv.querySelectorAll('button')) el.tabIndex=-1;
}
function island(){
  const layer=s.layer,aspect=layer==='proporcao',recover=s.failure?.shown&&!isSheet()&&['limpo','barra'].includes(layer);
  const clockOn=layer==='pausa'||onBar()||isSheet()||aspect||recover;
  const end=Math.round((s.duration-s.t)/60/rates[setting.speed])+1280;
  const endText=`Termina às ${pad(Math.floor(end/60)%24)}:${pad(end%60)}`;
  const status = recover?'<i class="pulse"></i>Retomando…':aspect?
    `<button data-do="prevRatio" aria-label="Proporção anterior">${sign(-1)}</button><strong>${ratios[s.trial]}</strong><button data-do="nextRatio" aria-label="Próxima proporção">${sign(1)}</button><small>OK escolhe · Voltar cancela</small>${dots(ratios.length,s.trial)}`:
    isSheet()?'':`${s.playing?'':'<strong>'+i('pl_pause-f',18)+'Pausado</strong>'}<span class="end">${endText}</span><u></u>`;
  $('island').className=[recover?'recovering':'',aspect?'aspect':'',isSheet()?'open':''].join(' ');
  html('island',`${status}<time>21:20</time><em>A</em>`);
  show('island',clockOn);
}
function render(){
  const layer=s.layer,osd=onBar(),panel=isSheet()||layer==='sair';
  tv.className=[pref.reduced?'reduced':'',pref.left?'left':'',pref.solid?'solid':'',pref.discreet?'discreet':'',['','pink','pearl'][pref.accent]].join(' ');
  tv.dataset.layer=layer;tv.dataset.choice=s.id;
  const scene=s.film?'film':layer==='creditos'||s.t>=s.duration-40?'credit':'hero';
  if($('scene').dataset.key!==scene){
    $('scene').style.backgroundImage=`url('${art(scene)}')`;$('scene').dataset.key=scene;
  }
  const ratio=layer==='proporcao'?s.trial:setting.ratio;
  $('scene').style.transform=['none','scale(1.08)','scaleX(1.2)','scale(1.15)','scale(1.34)','scale(1.55)','scaleY(1.08)','scaleX(1.08)'][ratio];
  $('scene').style.filter=layer==='ambiente'?'brightness(.46)':'';
  show('shade',osd||layer==='pausa'||layer==='creditos');
  show('osd',osd);show('details',osd&&!['capitulos','busca'].includes(layer));
  html('details',`<span>4K</span>${setting.dv?img('dv'):''}${setting.atmos?img('atmos'):''}`);
  show('pause',layer==='pausa'); show('credits',layer==='creditos');show('notice',clock()<s.noticeUntil);
  show('veil',panel);$('veil').classList.toggle('light',['fontes','episodios','regua','estilo'].includes(layer));
  $('panel').classList.toggle('open',panel);$('panel').inert=!panel;
  show('skip',layer==='ambiente'||!s.failure&&canSkip()&&['limpo','barra','pular','atalhos'].includes(layer));
  $('skip').classList.toggle('raised',osd);
  html('skip',layer==='ambiente'?pill('frame','aj_eye','Ver quadro'):pill('pular','pl_skip-forward','Pular abertura'));
  if(osd)renderRail();
  if(layer==='pausa')html('pause',pauseView());
  if(layer==='creditos')html('credits',creditsView());
  if(panel){
    const menu=layer==='sair'?{title:'Sair do player',body:s.sourceError?
      card('retry','pl_play-f','Tentar novamente')+row('restartDemo','pl_rotate-ccw','Reiniciar o estudo','',false):
      card('continue','pl_play-f','Continuar assistindo')+row('restartDemo','pl_rotate-ccw','Reiniciar o estudo','',false)}:pages();
    html('page',`<header><b>${menu.title}</b><span>${menu.subject||''}</span></header><div class="stack">${menu.body}</div>`);
  }
  html('subtitle',(layer==='regua'&&['size','subDelay'].includes(s.field))||layer==='estilo'?textSample():'');
  show('stats',setting.stats&&!panel);
  html('stats',`3840 × 2160 · 23,98 fps<br>${sources[setting.source][1]} · ${formats[setting.sound]}<br>28,6 Mb/s · ${speed()}`);
  island();renderFocus();syncTime();
  tv.dataset.choice=s.id;
  document.querySelectorAll('[data-view]').forEach(b=>b.classList.toggle('on',b.dataset.view===s.layer));
}
function syncTime(){
  $('elapsed').textContent=time(s.t);
  $('leftTime').textContent='−'+time(Math.ceil((s.duration-s.t)/rates[setting.speed]));
  $('track').style.setProperty('--pos',(100*s.t/s.duration)+'%');
  $('track').style.setProperty('--buffer',limit((s.t+454)/s.duration*100,0,100)+'%');
  if($('seconds')){
    $('seconds').textContent=`A seguir em ${Math.ceil(s.remaining)} s`;
    $('credits').style.setProperty('--pc',s.remaining/8*100+'%');
  }
}
function recover(type){
  if(s.layer==='creditos')s.t=1122;
  const t=clock();
  s.failure={type,started:t,shown:false};
  s.sourceError=false;
  s.active=true;s.tick=t;
  base('limpo','');
}
function tick(now) {
  const delta=Math.max(0,(now-s.tick)/1000);s.tick=now;
  if(still())return;
  if(now>=s.noticeUntil) show('notice',false);
  if(s.failure) {
    const {type,started,shown}=s.failure,elapsed=now-started;
    if(elapsed>={rapida:650,retomando:3450,falha:5500}[type]){
      s.failure=null;
      if(type==='falha'){
        s.sourceError=true; base('falha','retry');
      } else {
        setting.source=(setting.source+1)%sources.length;
        render();
      }
    } else if(!shown && elapsed>=900) { s.failure.shown=true;island(); }
    return;
  }
  if (s.sourceError) return;
  const idle=now-s.last;
  if(s.layer==='creditos' && setting.auto && hasNext() && s.id!=='stay' && s.playing){
    s.remaining=Math.max(0,s.remaining-delta);
    if(s.remaining===0)return playEpisode(s.ep+1);
  }
  if(s.layer==='proporcao' && idle>=4000)return back();
  if(s.layer==='busca'&&idle>1100) return playAt(s.t,true);
  const before=canSkip();
  if(s.playing&&!['busca','capitulos','sair','ajuda','ajustes'].includes(s.layer)){
    s.t=Math.min(s.duration,s.t+delta*rates[setting.speed]);
    if(s.t===s.duration){s.playing=false;return base('sair','continue');}
    if(s.t>s.duration-30&&!s.autoShown&&!isSheet())return base('creditos','next');
  }
  if(before!==canSkip()){
    if(s.layer==='pular')return base('barra','track');
    render();
  }
  if (['barra','atalhos'].includes(s.layer) && idle>=4000){
    return s.playing?base('limpo',''):base('pausa','resume');
  }
  if(s.timerEnds && now>=s.timerEnds){
    s.timerEnds=0;setting.timer=0;s.playing=false;return base('pausa','resume');
  }
  syncTime();
}
function selectSource(n) {
  setting.source=n;
  s.failure=null;s.sourceError=false;s.active=true;s.playing=true;s.last=clock();
  base('limpo','');
}
function openQuick(id){
  if (!rowIds().includes(id)) return;
  if (id==='proximo') {
    if (hasNext()&&!s.failure) playEpisode(s.ep+1);
    return;
  }
  if(s.layer!=='atalhos')base('atalhos',id);
  s.id=id;
  go(id,({legendas:'sub',audio:'sound',opcoes:'ratio',fontes:'src'+setting.source,episodios:'ep'+s.ep,relacionados:'switchTitle'})[id]);
}
function previewFile(field,dir=0) {
  const isAudio=field==='sound',current=setting[field],n=(isAudio?audio:subs).length;
  const target=limit(current+dir,0,n-1);
  s.variantOf=target;
  go(isAudio?'audioList':'legList',(isAudio?'listen':'read')+target);
}
function changeValue(id,d=1){
  switch(id){
    case 'sub':case 'sound':previewFile(id,d);return;
    case 'ratio':go('proporcao','');changeValue('aspect',d);return;
    case 'aspect':s.trial=(s.trial+d+ratios.length)%ratios.length;break;
    case 'apply': {
      const [,lo,hi,step]=rulerConfig[s.field];
      s.trial=limit(s.trial+step*d,lo,hi);
      break;
    }
    case 'side':pref.left=!pref.left;break;
    case 'above':pref.above=!pref.above;break;
    case 'accent':pref.accent=(pref.accent+d+3)%3;break;
    case 'surface':pref.solid=!pref.solid;break;
    case 'reduced':pref.reduced=!pref.reduced;break;
    case 'discreet':pref.discreet=!pref.discreet;break;
    case 'font':case 'color':setting[id]=(setting[id]+d+3)%3;break;
    case 'stats':case 'auto':case 'atmos':case 'dv':case 'shadow':case 'only4k':
      setting[id]=!setting[id];break;
    default:return false;
  }
  render();return true;
}
function activate(id=s.id) {
  if(s.failure && !isSheet() && s.layer!=='atalhos')return;
  if(s.layer==='proporcao'){
    if(id==='prevRatio'||id==='nextRatio')return changeValue('aspect',id==='prevRatio'?-1:1);
    setting.ratio=s.trial;return back();
  }
  if(s.layer==='busca')return playAt(s.t,true);
  if(s.layer==='limpo'||s.layer==='barra') {
    if(id==='pular'||(canSkip()&&s.layer==='limpo'))return playAt(96,true);
    if(id==='expand')return base('atalhos','legendas');
    if(id==='chapterLabel')return go('capitulos','cap'+chapter());
    return togglePlayback();
  }
  if (s.layer==='atalhos'&&id!=='pular')return openQuick(id);
  if (s.layer==='pular'||id==='pular')return playAt(96,true);
  if (s.layer==='capitulos')return playAt(cuts[s.chapter],true);
  if (['quadro','ambiente'].includes(s.layer))return back();
  if (s.layer==='sair'&&id==='continue')return s.t>=s.duration?playAt(0):back();
  if (rulerConfig[id]){
    s.field=id;s.trial=setting[id];
    return go('regua','apply');
  }
  if (id==='apply') {setting[s.field]=s.trial;return back();}
  if (id==='zero') {s.trial=rulerConfig[s.field][5];s.id='apply';return render();}
  if (id==='minus'||id==='plus')return changeValue('apply',id==='minus'?-1:1);
  if(id==='ratio')return go('proporcao','');
  if(id==='sub'||id==='sound'||id==='audioList')return previewFile(id==='sub'?'sub':'sound');
  if(id==='toAudio'||id==='toSubs') {
    // Um atalho entre folhas não cria um ciclo de Voltar.
    const origin=s.back.at(-1);
    if(origin?.layer===(id==='toAudio'?'audio':'legendas'))return back();
    return id==='toAudio'?go('audio','sound'):go('legendas','sub');
  }
  const match=/^(listen|read|file|ep|saved|src|filter|second|moment|timer|person)(\d+)$/.exec(id);
  if(match){
    const k=Number(match[2]);
    switch(match[1]){
      case 'read':setting.sub=k;setting.variant=(k>0&&k<3)?s.variant:0;return back();
      case 'listen':setting.sound=k;return back();
      case 'file':setting.sub=[0,1,1,2,2,3,4][k];setting.variant=k===2||k===4?1:0;return back();
      case 'second':setting.second=k;return back();
      case 'ep':return k===s.ep?back():playEpisode(k);
      case 'saved':return playAt(s.marked[k]);
      case 'src':return selectSource(k);
      case 'filter':setting.filter=k;return render();
      case 'moment':return playAt(s.t+[-150,-75,-15][k]);
      case 'timer':setting.timer=k*15;s.timerEnds=k?clock()+k*900000:0;return back();
      case 'person': {
        s.person=k;
        return s.layer==='pausa'?go('cast','person'+k):go('person','return');
      }
    }
  }
  switch(id) {
    case 'continue':return s.layer==='retomar'?playAt(s.t):back();
    case 'return':return back();
    case 'mark': {
      const t=Math.round(s.t),pos=s.marked.indexOf(t);
      if(pos<0)s.marked.push(t);else s.marked.splice(pos,1);
      say(pos===-1?'Cena marcada · '+time(t):'Marca removida');
      return render();
    }
    case 'marks':return go('marcas',s.marked.length?'saved0':'mark');
    case 'style':return go('estilo','size');
    case 'resetStyle':Object.assign(setting,{size:120,font:0,color:0,shadow:true});return render();
    case 'allSubs':return go('allSubs','file'+(setting.sub>2?setting.sub+2:setting.sub?setting.sub*2-1+setting.variant:0));
    case 'second':return go('second','second'+setting.second);
    case 'setup':return go('ajustes','side');
    case 'more':return go('mais','dv');
    case 'info':return go('info','stats');
    case 'timer':return go('timer','timer'+setting.timer/15);
    case 'cast':return go('cast','person0');
    case 'comment':return go('comment','return');
    case 'lost':s.playing=false;return go('perdi','moment0');
    case 'ambient':return go('ambiente','frame');
    case 'show':return base('atalhos','legendas');
    case 'restart':return playAt(0);
    case 'replay':return playAt(s.t-30);
    case 'resume':s.playing=true;return base('limpo','');
    case 'next':return hasNext()?playEpisode(s.ep+1):scenario(s.film?'barra':'filme');
    case 'stay':s.autoShown=true;return base('limpo','');
    case 'manual':return go('fontes','src'+setting.source);
    case 'sense':return go('sense',s.sourceError?'lighter':'replay');
    case 'retry':return recover('retomando');
    case 'lighter':return selectSource(3);
    case 'useSource':return selectSource(s.detail);
    case 'switchTitle':case 'restartDemo':return scenario('barra');
    default:return changeValue(id);
  }
}
function moveAction(list,dir) {
  if(!list.length)return;
  const index=list.indexOf(s.id);
  choose(list[limit(index+dir,0,list.length-1)]);
}
function movePause(d,horizontal) {
  const people=actors.map((_,k)=>'person'+k);
  const row=[...$('pause').querySelectorAll('.actrow button')].map(b=>b.dataset.do);
  if(horizontal){
    if(row.includes(s.id))return moveAction(row,d);
    if(people.includes(s.id)||s.id==='sense')return moveAction(s.film?['sense']:['sense',...people],d);
    return;
  }
  if(row.includes(s.id)){
    if(d>0)return base('barra','track');
    s.lastPause=s.id;
    return choose((row.indexOf(s.id)>2&&!s.film)?'person0':'sense');
  }
  if(s.id==='comment')return choose(d>0?(s.film?'sense':s.lastActor||'person0'):'comment');
  if(d>0)return choose(s.lastPause||'resume');
  if(people.includes(s.id))s.lastActor=s.id;
  choose('comment');
}
function startSeek(d) {
  if(s.layer!=='busca') {s.oldTime=s.t;s.back=[{layer:'barra',id:'track'}];}
  s.t=limit(s.t+d*10,0,s.duration);
  s.layer='busca';s.id='seek'+s.t;
  render();
}
function arrow(key) {
  const horizontal=['ArrowLeft','ArrowRight'].includes(key);
  const d=key==='ArrowDown'||key==='ArrowRight'?1:-1;
  const layer=s.layer;
  if(s.failure && !isSheet() && layer!=='atalhos' && (horizontal||layer==='barra'&&d<0))return;
  if(layer==='proporcao'){if(horizontal)changeValue('aspect',d);return;}
  if(['ambiente','quadro'].includes(layer))return back();
  if(layer==='limpo') {
    if(horizontal)return startSeek(d);
    return d<0?base('barra','track'):base('atalhos','legendas');
  }
  if(layer==='barra'||layer==='busca') {
    if(horizontal)return startSeek(d);
    if(d>0){
      if(layer==='busca')s.autoShown=false;
      return base('atalhos','legendas');
    }
    if(canSkip()&&layer==='barra')return go('pular','pular');
    return s.film?base('limpo',''):go('capitulos','cap'+chapter());
  }
  if(layer==='pular') {
    if(horizontal)return;
    return d<0?go('capitulos','cap'+chapter()):back();
  }
  if(layer==='capitulos') {
    if(!horizontal)return d>0?back():base('limpo','');
    s.chapter=limit(s.chapter+d,0,cuts.length-1);
    return choose('cap'+s.chapter);
  }
  if(layer==='atalhos') {
    if(horizontal)return moveAction(physical(),d);
    return d<0?base('barra','track'):base('limpo','');
  }
  if(layer==='pausa')return movePause(d,horizontal);
  if(layer==='cast'){
    const k=Number(s.id.slice(6));
    if(horizontal&&((k%4===0&&d<0)||(k%4===3&&d>0)||k+d>=actors.length))return;
    if(!horizontal&&(k+4*d<0||Math.floor((k+4*d)/4)>Math.floor((actors.length-1)/4)))return;
    return choose('person'+Math.min(actors.length-1,k+(horizontal?1:4)*d));
  }
  if(layer==='creditos') {
    if(horizontal)return moveAction(['next','stay'],d);
    if(d>0)return base('barra','track');
    return;
  }
  const buttons=visibleActions().filter(b=>!['minus','plus'].includes(b.dataset.do));
  const ids=buttons.map(b=>b.dataset.do);
  const tabs=ids.filter(k=>k.startsWith('filter'));
  if(horizontal) {
    if(layer==='regua'){s.id='apply';return changeValue('apply',d);}
    if(s.id.startsWith('read') && ['read1','read2'].includes(s.id)){
      s.variant=Number(!s.variant);s.variantOf=Number(s.id.slice(4));return render();
    }
    if(layer==='fontes' && tabs.includes(s.id)){
      moveAction(tabs,d);setting.filter=Number(s.id.slice(6));return render();
    }
    const selected=buttons.find(b=>b.dataset.do===s.id);
    if(selected?.parentElement.classList.contains('two')){
      const siblings=[...selected.parentElement.querySelectorAll('button:not(:disabled)')];
      return moveAction(siblings.map(b=>b.dataset.do),d);
    }
    return changeValue(s.id,d);
  }
  let lines=ids;
  if(layer==='fontes') lines=['filter'+setting.filter,...ids.filter(k=>!tabs.includes(k))];
  if(layer==='opcoes'){
    const right=s.id==='lost'||s.id==='marks';
    lines=ids.filter(k=>!((k==='lost'||k==='marks')&&!right)&&!(right&&((k==='restart'&&ids.includes('lost'))||(k==='mark'&&ids.includes('marks')))));
  }
  moveAction(lines,d);
}
// Teclas numéricas, menu de cenários e links do Pencil chegam às mesmas ações.
function scenario(view){
  if(['rapida','retomando','falha'].includes(view)) {
    if(!s)s=initial();
    s.playing=true;
    return recover(view);
  }
  s=initial(view==='filme');
  setting.filter=0;
  switch(view){
    case 'inicio':s.t=25;return base('pular','pular');
    case 'filme':case 'atalhos':return base('atalhos','legendas');
    case 'fim':s.ep=9;return base('atalhos','proximo');
    case 'pausa':return base('pausa','resume');
    case 'creditos':s.active=!params.has('still');s.t=s.duration-27;return base('creditos','next');
    case 'capitulos':base('barra','track');return go('capitulos','cap'+chapter());
    case 'estilo':openQuick('legendas');s.id='style';return go('estilo','size');
    case 'proporcao':openQuick('opcoes');return go('proporcao','');
    case 'ajustes':base('atalhos','legendas');return go('ajustes','side');
    case 'regua':openQuick('audio');s.id=params.has('atraso')?'audioDelay':'speed';return activate();
    case 'versoes':openQuick('legendas');return activate();
    case 'faixas':openQuick('audio');return activate();
    case 'retomar':s.playing=false;return base('retomar','continue');
    case 'mais':openQuick('opcoes');s.id='more';return go('mais','dv');
    case 'elenco':openQuick('opcoes');s.id='cast';return go('cast','person0');
    case 'falhou':s.sourceError=true;return base('falha','retry');
    case 'legendas':case 'audio':case 'episodios':case 'fontes':case 'opcoes':return openQuick(view);
    default:return base('barra','track');
  }
}
function touch(){
  if(!s.active) s.tick=clock();
  s.last=clock();s.active=true;
}
function holdSource(){
  if(s.layer!=='fontes'||!s.id.startsWith('src'))return;
  s.detail=Number(s.id.slice(3));
  go('source','useSource');
}
let held=null;
function cancelHold(){if(held)clearTimeout(held.timeout);held=null;}
function keydown(event) {
  if(event.altKey||event.metaKey||event.ctrlKey||event.key==='Tab')return;
  if(event.target.closest('#lab')&&['Enter',' ','ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(event.key))return;
  const key=event.key;
  const enter=['Enter','Accept','OK','Select'].includes(key),backKey=['Escape','Backspace','Delete','BrowserBack','GoBack'].includes(key)||[461,10009].includes(event.keyCode);
  const arrows=key.startsWith('Arrow');
  const other=/^[1-6mMpPrRfFiIgG? ]$/.test(key)||key==='MediaPlayPause';
  if(!arrows&&!enter&&!backKey&&!other)return;
  event.preventDefault();
  if(event.repeat&&!arrows)return;
  touch();
  if(backKey){cancelHold();return back();}
  if(enter){
    if(s.layer==='fontes'&&s.id.startsWith('src')){
      if(!held)held={id:s.id,timeout:setTimeout(()=>{held=null;holdSource();},540)};
      return;
    }
    return activate();
  }
  cancelHold();
  if(arrows)return arrow(key);
  if(key===' '||key==='MediaPlayPause'){
    if(s.failure||s.sourceError)return;
    if(isSheet()) {s.playing=!s.playing;return render();}
    return togglePlayback();
  }
  if(/^[1-6]$/.test(key)) {
    const id=['opcoes','fontes',s.film?'relacionados':'episodios','legendas','audio','proximo'][Number(key)-1];
    if(!s.sourceError)openQuick(id);
    return;
  }
  switch(key.toLowerCase()){
    case 'p':return s.layer==='ajustes'?back():go('ajustes','side');
    case 'g':pref.solid=!pref.solid;render();return say(pref.solid?'Sólido':'Vidro');
    case 'm':pref.reduced=!pref.reduced;render();return say(pref.reduced?'Movimento reduzido':'Movimento normal');
    case 'r':return recover('retomando');
    case 'f':return recover('falha');
    case 'i':return holdSource();
    case '?':return s.layer==='ajuda'?back():go('ajuda','return');
  }
}
document.addEventListener('keydown',keydown);
document.addEventListener('keyup',event=>{
  if(held&&['Enter','Accept','OK','Select'].includes(event.key)){
    const target=held.id;cancelHold();
    if(s.layer==='fontes'&&s.id===target)activate();
  }
});
window.addEventListener('blur',cancelHold);
tv.addEventListener('pointermove',event=>{
  if(event.pointerType!=='mouse'||!event.movementX&&!event.movementY)return;
  if(s.layer==='limpo'&&!s.failure&&!s.sourceError&&!canSkip()){touch();base('barra','track');return;}
  const btn=event.target.closest('button[data-do]:not(:disabled)');
  if(!btn||btn.closest('[inert]'))return;
  const id=btn.dataset.do;
  if(id===s.id||['expand','track','chapterLabel','pular','plus','minus','nextRatio','prevRatio'].includes(id)||s.failure)return;
  touch();
  if(btn.closest('#buttons'))return base('atalhos',id);
  if(btn.closest('#seek'))return;
  choose(id);
});
tv.addEventListener('click',event=>{
  let btn=event.target.closest('button[data-do]:not(:disabled)');
  tv.focus({preventScroll:true});
  touch();
  if(btn&&!btn.closest('[inert]')){
    const id=btn.dataset.do;
    if(btn.closest('#buttons')){
      if(id==='expand')return base('atalhos','legendas');
      return openQuick(id);
    }
    if(id==='track'&&!s.failure){
      const rect=btn.getBoundingClientRect();
      return playAt((event.clientX-rect.left)/rect.width*s.duration,true);
    }
    if(btn.closest('#seek'))return playAt(id.startsWith('cap')?cuts[Number(id.slice(3))]:Number(id.slice(4)),true);
    if(s.layer==='legList'&&id!==s.id)choose(id);
    if(!['minus','plus','prevRatio','nextRatio','chapterLabel'].includes(id))s.id=id;
    return activate(id);
  }
  if(event.target.closest('#panel'))return;
  if(isSheet()||['proporcao','quadro','ambiente','sair'].includes(s.layer))return back();
  if(!s.failure)togglePlayback();
});
function toolbar(action) {
  action();tv.focus({preventScroll:true});
}
$('scenario').addEventListener('change',event=>{
  const view=event.target.value;event.target.value='';
  if(view)toolbar(()=>scenario(view));
});
$('scenes').addEventListener('click',event=>{
  const button=event.target.closest('[data-view]');
  if(button)toolbar(()=>scenario(button.dataset.view));
});
$('prefs').innerHTML=i('aj_settings-2');
$('prefs').onclick=()=>toolbar(()=>s.layer==='ajustes'?back():go('ajustes','side'));
$('tips').onclick=()=>toolbar(()=>s.layer==='ajuda'?back():go('ajuda','return'));
$('full').innerHTML=i('aj_expand');
$('full').onclick=async()=>{
  try {
    await document.documentElement.requestFullscreen();
  } catch {document.body.classList.toggle('embed');}
  resize();tv.focus({preventScroll:true});
};
document.addEventListener('fullscreenchange',()=>{
  document.body.classList.toggle('embed',Boolean(document.fullscreenElement)||params.has('tv'));
  resize();
});
document.body.classList.toggle('embed',params.has('tv'));
for(let k=1;k<=6;k++)pictures['cap'+k]=pictures.hero;
window.addEventListener('resize',resize);
resize();
scenario(params.get('view')||'atalhos');
if(params.has('compare')&&window.parent!==window) {
  // Os dois quadros locais só aceitam ações do comparador que os abriu.
  window.addEventListener('message',event=>{
    if(event.source!==window.parent||(location.protocol!=='file:'&&event.origin!==location.origin))return;
    const message=event.data;
    if(message?.type==='material'&&typeof message.solid==='boolean'){
      pref.solid=message.solid;
      return render();
    }
    if(message?.type==='view'&&['mais','opcoes','fontes','audio','legendas','estilo','elenco','episodios'].includes(message.view)){
      cancelHold();
      return scenario(message.view);
    }
    if(!['keydown','keyup'].includes(message?.type)||!['ArrowUp','ArrowDown','ArrowLeft','ArrowRight','Enter','Backspace','Escape','m','i'].includes(message.key))return;
    tv.dispatchEvent(new KeyboardEvent(message.type,{key:message.key,repeat:message.repeat===true,bubbles:true,cancelable:true}));
  });
} else tv.focus({preventScroll:true});
setInterval(()=>tick(clock()),50);
