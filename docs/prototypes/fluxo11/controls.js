'use strict';
// Prévia do Fluxo 11. Os desenhos usam o valor do ajuste, inclusive antes de confirmar.
const initialStyle = {
  size:120, font:0, color:0, bold:false, spacing:5, opacity:100, edge:1,
  outline:5, background:0, shade:65, position:4, styled:true
};
const controlDefaults = {
  ...initialStyle, night:0, volume:100, sync:true, external:false, audioSource:3,
  subFile:0, online:null, android:false, quality:0, trailer:true, saver:2
};
const fontNames = ['Inter','Arial','Georgia','Monoespaçada'];
const fontFamilies = ['Inter, Arial, sans-serif','Arial, sans-serif','Georgia, serif','monospace'];
// As seis cores do texto e a ordem da borda seguem video.h.
const colors = [
  ['Branco','#ffffff'],['Amarelo','#ffde30'],['Verde','#40e070'],
  ['Azul','#4e9cff'],['Vermelho','#ff5050'],['Preto','#121212']
];
const ink=(field,k)=>field==='outline'&&k===5?'#000000':colors[k][1];
const edges = ['Sem borda','Contorno','Sombra','Relevo'];
const backdrops = ['Nenhum','Preto','Cinza','Azul-escuro'];
const qualities = ['Automática','4K','1080p','720p'];
const nightSettings=()=>setting.android?['Desligado','Leve','Forte']:['Desligado','Ligado'];
const yesNo = v => v?'Ligado':'Desligado';
const percent = n => n+'%';
const controlChoices = {
  font:['Fonte da legenda',fontNames,['A fonte do Nuvio','Simples e neutra','Serifada, como em um livro','Largura fixa']],
  edge:['Borda',edges],
  color:['Cor da legenda',colors.map(c=>c[0])],
  outline:['Cor da borda',colors.map(c=>c[0])],
  background:['Fundo',backdrops],
  night:['Modo noite',null,['Som original','Suaviza os picos de volume','Destaca as vozes']],
  quality:['Qualidade máxima',qualities,['Até 4K','3 fontes','4 fontes','2 fontes']],
  accent:['Cor do foco',['Da arte','Rosa','Branco']]
};
const adjustControls = {
  volume:['Volume',0,200,10,percent,100],
  spacing:['Espaçamento',0,40,1,n=>n+' px',5],
  opacity:['Opacidade',5,100,5,percent,100],
  shade:['Opacidade do fundo',0,100,5,percent,65],
  position:['Posição',1,8,1,n=>n+' de 8',4],
  saver:['Protetor de tela',0,15,1,n=>n?n+' min':'Desligado',2]
};
const styleField = name => Object.hasOwn(initialStyle,name)||name==='subDelay';
const previewValue = name => s.field===name&&['regua','choice'].includes(s.layer)?s.trial:setting[name];
const instrument = (id,value=0) => {
  const rect=(x,y,w,h,r=2,opacity=1,fill='currentColor')=>
    `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" opacity="${opacity}" fill="${fill}"/>`;
  const dot=(x,y,r,o=1)=>`<circle cx="${x}" cy="${y}" r="${r}" fill="currentColor" opacity="${o}"/>`;
  const line=(d,w=2,o=1)=>`<path d="${d}" stroke="currentColor" stroke-width="${w}" fill="none" stroke-linecap="round" opacity="${o}"/>`;
  const wave=(y,ratio=1,offset=0)=>[14,31,18,42,23,38,13,28,10].map((h,k)=>{
    const height=h*ratio;
    return rect(9+k*8+offset,y-height/2,4,height,2,.65+k%2*.35);
  }).join('');
  const picture=(body='')=>`<span class="miniPicture" style="background-image:url('${cap(1)}')">${body}</span>`;
  const svg=body=>`<svg viewBox="0 0 86 56" aria-hidden="true">${body}</svg>`;
  switch(id){
    case 'subDelay':return svg(wave(17,.65)+rect(19+limit(value/60,-15,15),36,48,14,5)+
      rect(25+limit(value/60,-15,15),42,36,2,1,1,'var(--slot)'));
    case 'audioDelay':return svg([0,1,2].map(n=>rect(9+24*n,3,20,16,4,.48+n*.16)).join('')+
      wave(38,.65,limit(value/100,-9,9)));
    case 'sync':return svg([0,1,2].map(k=>dot(15+k*28,value?24:12+10*k,8)+rect(5+k*28,40,20,4)).join(''));
    case 'second':return picture((value?'<u></u>':'')+'<u></u>');
    case 'speed':{
      const a=(value-2.5)*.76;
      return svg(line('M20 44a25 25 0 1 1 46 0',6,.25)+line('M20 44a25 25 0 0 1 21-35',6)+
        line(`M43 34L${43+18*Math.sin(a)} ${34-18*Math.cos(a)}`,4)+dot(43,34,4));
    }
    case 'night':return svg(wave(28,1-value*.26)+[6+6*value,50-6*value].map(y=>rect(2,y,82,2,1,.48)).join(''));
    case 'volume':return svg(Array.from({length:10},(_,k)=>rect(5+k*8,43-k*4,5,8+k*4,2,k<value/20?1:.21)).join(''));
    case 'external':return svg(wave(28,.84)+line('M2 43C27 46 24 7 82 9',4,value?1:.24));
    case 'dv':return svg(Array.from({length:9},(_,k)=>rect(5+9*k,44-k*(value?4.6:1.6),5,8+k*(value?4.6:1.6),2,.4+k*.075)).join(''));
    case 'atmos':return svg(line('M10 43a33 33 0 0 1 66 0Q43 56 10 43Z',2,.45)+rect(35,39,16,8,4)+
      [[12,41],[20,20],[43,10],[66,20],[74,41]].map(([x,y],k)=>dot(x,y,5,value||!k||k===4?1:.25)).join(''));
    case 'quality':return svg([0,1,2,3].map(k=>rect(6,4+10*k,74-14*k,48-10*k,5,k===value?.88:.2)).join(''));
    case 'trailer':return picture(value?i('pl_play-f',23):i('pl_pause-f',20));
    case 'saver':return picture('21:20');
    case 'accent':return picture(`<span style="background:var(--silk)"></span>`);
    default:return '';
  }
};

const duo = (...values)=>`<div class="two gridRow">${values.join('')}</div>`;
const tile = (id,title,shown,detail='',figure=instrument(id,setting[id]),disabled=false)=>
  item(id,`<span class="copy"><small>${title}</small><strong>${shown}</strong>${detail?`<small>${detail}</small>`:''}</span>
    <span class="figure">${figure}</span>`,'tile',disabled);
const lag = t => !t?'Em sincronia':Math.abs(t/1000).toString().replace('.',',')+' s '+(t>0?'depois':'antes');
const endAt = k => {
  const end=1280+Math.round((s.duration-s.t)/60/rates[k]);
  return 'Termina às '+pad(Math.floor(end/60)%24)+':'+pad(end%60);
};
function subtitlesPage(){
  const example=[setting.sub,setting.second].filter(Boolean).map(k=>lines[k]).join('<br>');
  return hero('sub',photo(cap(1),example),'Legenda principal',subs[setting.sub],
      setting.sub?trackSummary():'',subs.length,setting.sub)+
    tile('subDelay','Atraso da legenda',labelTime(setting.subDelay),lag(setting.subDelay))+
    duo(tile('sync','Sincronia automática',setting.sync?'Sincronizada':'Desligada',setting.sync?'Com a voz':'Ajuste manual'),
        tile('second','Segunda legenda',subs[setting.second]))+
    row('searchSubs','aj_search','Buscar legendas online')+
    row('allSubs','pl_list','Todas as legendas',String(subFiles.length))+
    row('style','aj_type','Estilo das legendas',setting.size+'% · '+fontNames[setting.font])+
    row('toAudio','pl_audio-lines','Áudio',audio[setting.sound]+' · '+(setting.external?'Outra versão':formats[setting.sound]));
}
function audioPage(){
  const external=setting.external;
  return hero('sound',speakers(),'Faixa de áudio',audio[setting.sound],
      formats[setting.sound]+(external?' · Externo':''),audio.length,setting.sound)+
    duo(tile('speed','Velocidade',speed(),endAt(setting.speed)),
        tile('night','Modo noite',nightSettings()[setting.night],!setting.android&&setting.night?'Faixa estéreo':controlChoices.night[2][setting.night]))+
    tile('audioDelay','Atraso do áudio',labelTime(setting.audioDelay),lag(setting.audioDelay))+
    duo(tile('external','Outra versão',external?'Ligada':'Desligada',external?'Imagem mantida':'Som do vídeo'),
        tile('volume','Volume',percent(setting.volume),setting.android?(setting.volume>100?'Reforço':'Android TV'):'No controle da TV',
          instrument('volume',setting.volume),!setting.android))+
    row('audioSources','aj_headphones','Fonte do áudio',external?sources[setting.audioSource][1]:'Próprio vídeo')+
    row('toSubs','pl_captions','Legendas',subs[setting.sub]);
}
function moreControls(){
  const stream=sources[setting.source];
  return `<div class="nowPlaying">${photo(cap(1))}<span class="copy"><small>Em reprodução</small>
    <strong>${series()}</strong><small>${stream[1]} · ${stream[3]}</small><small>${streamRate(setting.source)} Mb/s agora</small></span></div>`+
    duo(tile('quality','Qualidade máxima',qualities[setting.quality],controlChoices.quality[2][setting.quality]),
        tile('dv','Dolby Vision',yesNo(setting.dv),setting.dv?'Realces completos':'Em HDR10'))+
    duo(tile('atmos','Dolby Atmos',yesNo(setting.atmos),setting.atmos?'Som em altura':'Som surround'),
        tile('trailer','Trailer automático',yesNo(setting.trailer),setting.trailer?'Toca no foco':'Somente a capa'))+
    duo(tile('accent','Cor do foco',controlChoices.accent[1][pref.accent],'',instrument('accent',pref.accent)),
        tile('saver','Protetor de tela',setting.saver?setting.saver+' min':'Desligado','Sem vídeo'))+
    row('moreSources','pl_layers','Fontes',availableSources().length+' disponíveis')+
    row('shortcuts','aj_keyboard','Editar atalhos')+
    row('timer','aj_timer','Temporizador',setting.timer?setting.timer+' min':'Desligado')+
    (s.film?'':toggle('auto','pl_skip-forward','Próximo episódio automático',setting.auto))+
    row('setup','aj_settings-2','Botões do player',pref.left?'Esquerda':'Direita')+
    row('room','pl_users','Assistir juntos',rooms[s.room][0])+
    note('Ana · Wi-Fi · Nuvio TV');
}
function sampleStyle(preview=true){
  const get=name=>preview?previewValue(name):setting[name];
  const edge=ink('outline',get('outline')),fill=ink('color',get('color'));
  const background=['transparent','#000000','#45464b','#111c28'][get('background')];
  const alpha=Math.round(get('shade')*2.55).toString(16).padStart(2,'0');
  return `font-family:${fontFamilies[get('font')]};font-size:${Math.round(get('size')*.41)}px;
    font-weight:${get('bold')?780:540};line-height:1.22;letter-spacing:${(get('spacing')-5)*.7}px;
    background:${get('background')?background+alpha:background};color:${fill};opacity:${get('opacity')/100};
    text-shadow:${['none','0 2px 4px '+edge,'2px 3px 6px '+edge,'2px 2px '+edge+', -1px -1px #fff8'][get('edge')]};
    -webkit-text-stroke:${get('edge')===1?'2.8px '+edge:'0'};paint-order:stroke fill`;
}
function textSample(){
  const adjusting=s.layer==='regua'||s.layer==='choice',pos=previewValue('position'),positionMode=adjusting&&s.field==='position';
  const size=previewValue('size'),delay=adjusting&&s.field==='subDelay';
  // Preserve o tamanho e a altura escolhidos. Encurte só a frase de exemplo se faltar espaço.
  const compact=size>200&&pos>4;
  const value=delay?(compact?['','Amanhã.','Tomorrow.','Mañana.','Demain.'][setting.sub||1]:lines[setting.sub||1]):
    compact?'A sua legenda':'É assim que a sua<br>legenda vai ficar';
  const marker=positionMode?`<span class="positionScale">${[8,7,6,5,4,3,2,1].map(n=>
    `<button data-do="place${n}" aria-label="Posição ${n}" class="${pos===n?'at':''}"></button>`).join('')}</span>`:'';
  $('subtitle').style.bottom=(35+(pos-1)*44)+'px';
  $('subtitle').style.setProperty('--lineBottom',$('subtitle').style.bottom);
  return marker+`<span class="sampleLine" style="${sampleStyle()}">${value}</span>`;
}
function stylePage(){
  const chip=(k,opacity=1)=>`<i class="chip" style="background:${colors[k][1]};opacity:${opacity}"></i>`;
  const accent=(id,name,v,glyph,disabled=false)=>tile(id,name,v,'',glyph,disabled);
  const preview=`<span class="letter" style="font-family:${fontFamilies[setting.font]}">Ag</span>`;
  const changed=Object.keys(initialStyle).some(k=>setting[k]!==initialStyle[k])||setting.subDelay!==0;
  return `<div class="styleGrid gridRow" data-cols="4">`+
    accent('size','Tamanho',percent(setting.size),`<span class="sizeType" style="font-size:${22+setting.size*.128}px">A</span>`)+
    accent('font','Fonte da legenda',fontNames[setting.font],preview)+
    accent('bold','Negrito',yesNo(setting.bold),`<b style="font-weight:${setting.bold?850:420}">B</b>`)+
    accent('spacing','Espaçamento',setting.spacing+' px',`<span class="spacing" style="letter-spacing:${setting.spacing*.75}px">AAA</span>`)+
    accent('color','Cor',colors[setting.color][0],chip(setting.color)+chip(1))+
    accent('opacity','Opacidade',percent(setting.opacity),`<span class="checker">${chip(setting.color,setting.opacity/100)}</span>`)+
    accent('edge','Borda',edges[setting.edge],`<span class="edge">Aa</span>`)+
    accent('outline','Cor da borda',colors[setting.outline][0],chip(setting.outline)+chip(4),!setting.edge)+
    accent('background','Fundo',backdrops[setting.background],instrument('second',1))+
    accent('shade','Opacidade do fundo',setting.background?percent(setting.shade):'Sem fundo',instrument('second',1),!setting.background)+
    accent('position','Posição',setting.position+' de 8',`<span class="miniPicture" style="background-image:url('${cap(1)}')"><u style="bottom:${setting.position*9}%"></u></span>`)+
    accent('subDelay','Atraso',labelTime(setting.subDelay),instrument('subDelay',setting.subDelay))+'</div>'+
    duo(tile('styled','Estilo ASS',setting.styled?'Como o autor desenhou':'Usar meu estilo','',instrument('second',setting.styled)),
        tile('resetStyle',changed?'Ajustes alterados':'Nada alterado','Restaurar padrão','',i('pl_rotate-ccw')));
}
// Paleta do estudo. Os seis tons diretos também ficam disponíveis na primeira linha.
// Mesma escala HSL de etvTom em faixas_estilo_tv.inc.
for(const [k,level] of [0,85,73,60,46,30].entries()){
  for(let j=0;j<12;j++){
    const hex=k===0?[0,1,2].map(()=>Math.round((11-j)*255/11)): [0,8,4].map(n=>{
      const phase=(n+j)%12,l=level/100;
      const saturation=[0,.86,.86,.88,.90,.86][k];
      return Math.round(255*(l-saturation*Math.min(l,1-l)*Math.max(-1,Math.min(phase-3,9-phase,1))));
    });
    const color='#'+hex.map(x=>x.toString(16).padStart(2,'0')).join('');
    colors.push([color.toUpperCase(),color]);
  }
}
function paletteIds(){
  const presets=s.field==='outline'?[5,0,1,2,3,4]:[0,1,2,3,4,5];
  return [...presets,...Array.from({length:72},(_,k)=>k+6)];
}
function choicePage(){
  const [name,options,hints]=controlChoices[s.field];
  const values=s.field==='night'?nightSettings():options;
  const palette=['color','outline'].includes(s.field);
  const selected=s.field==='accent'?pref.accent:setting[s.field];
  const cancel=note('OK confirma · Voltar cancela');
  if(palette){
    const list=paletteIds();
    const swatch=k=>item('option'+k,`<span style="background:${ink(s.field,k)}" aria-label="${colors[k][0]}"></span>`,'swatch');
    return {title:name,subject:ink(s.field,s.trial).toUpperCase(),
      body:`<div class="presets gridRow" data-cols="6">${list.slice(0,6).map(swatch).join('')}</div>
        <div class="palette gridRow" data-cols="12">${list.slice(6).map(swatch).join('')}</div>`+cancel};
  }
  return {title:name,subject:styleField(s.field)?'Estilo das legendas':s.field==='night'?'Áudio':'Mais controles',
    body:values.map((value,k)=>{
      const style=s.field==='font'?'font-family:'+fontFamilies[k]:'';
      const badge=s.field==='quality'?`<span class="figure">${instrument('quality',k)}</span>`:'';
      return item('option'+k,badge+`<span class="copy"><b style="${style}">${value}</b>${hints?`<small>${hints[k]}</small>`:''}</span>${k===selected?check:''}`,'choice settingOption');
    }).join('')+cancel};
}

const subFiles=[
  [1,'Brasil','SRT · OpenSubtitles'],[1,'Brasil · SDH','SRT · OpenSubtitles'],[1,'Portugal','SRT · SubDL'],
  [1,'Forçada','PGS · No arquivo'],[1,'Estilizada','ASS · No arquivo'],
  [2,'Principal','SRT · OpenSubtitles'],[2,'SDH','SRT · OpenSubtitles'],[2,'Forçada','PGS · No arquivo'],
  [2,'Estilizada','ASS · No arquivo'],[2,'Alternativa','SRT · SubDL'],[2,'Comentários','SRT · No arquivo'],
  [3,'Latinoamérica','SRT · OpenSubtitles'],[3,'España','SRT · No arquivo'],[4,'Français','SRT · No arquivo']
];
const trackSummary = ()=>setting.online?setting.online[1]:subFiles[setting.subFile]?.[2]||'No arquivo';
function subChoice(id,lang,name,detail,current){
  return item(id,`<span class="brief"><b>${name}</b><small>${detail}</small>${current?check:''}</span>
    <span class="expanded"><small>${subs[lang]} · ${detail}${current?' · Em uso':''}</small>
    <b>${name}</b><span>${lines[lang]}</span></span>`,'subChoice');
}
const searchLanguages=[1,2,3];
function searchView(){
  let list=tabs('lang',['Português','English','Español'],s.language);
  if(s.search==='loading')return list+waiting('Buscando legendas…','Comparando com a fonte em uso.');
  if(s.search==='error')return list+feedback('A busca demorou demais','A legenda em uso foi mantida.','repeatSearch','Tentar novamente');
  if(s.search==='empty')return list+feedback('Nenhuma legenda neste idioma','Escolha outro idioma ou busque de novo.','repeatSearch','Buscar de novo');
  const lang=searchLanguages[s.language];
  return list+searchResults().map(([name,hint],k)=>subChoice('result'+k,lang,name,hint,
      setting.online?.[0]===name&&setting.sub===lang)).join('')+
    row('repeatSearch','aj_refresh-cw','Atualizar resultados')+note('Busca simulada com resultados locais.');
}
const searchResults=()=>[[fileName(setting.source).replace(/\.mkv$/,''),'Combina com a fonte'],
    ['1080p.WEB-DL','Mesmo grupo'],['WEBRip','Pode precisar de ajuste'],['HDTV','Outra edição']];
function subtitleFiles(){
  return [1,2,3,4].map(lang=>subhead(subs[lang].replace(' (BR)','')+' · '+subFiles.filter(t=>t[0]===lang).length)+
    subFiles.map(([l,name,desc],k)=>l===lang?subChoice('file'+k,l,name,desc,!setting.online&&setting.sub===lang&&setting.subFile===k):'').join('')).join('');
}
function soundSources(){
  return row('originalAudio','aj_headphones','Som do vídeo',!setting.external?'Em uso':sources[setting.source][0],false)+
    [3,4,1,2,0].map(k=>{
      const [label,res,weight,codec]=sources[k],selected=setting.external&&k===setting.audioSource;
      return item('soundSource'+k,`<span class="brief"><b>${res}</b><small>${label} · ${audio[externalTrack(k)]}</small>${selected?check:''}</span>
        <span class="expanded"><small>${audio[externalTrack(k)]} · ${label}${selected?' · Em uso':''}</small>
        <b>${res} · WEB-DL</b><small>${codec} · ${weight} · ${selected?lag(setting.audioDelay):'Somente áudio'}</small></span>`,'subChoice');
    }).join('')+row('audioDelay','aj_clock','Ajustar sincronia',labelTime(setting.audioDelay));
}
const externalTrack=k=>[0,0,1,0,1,1,0,2,0][k]||0;
function chooseAudio(k){
  if(!setting.external)setting.originalTrack=setting.sound;
  setting.external=true;
  setting.audioSource=k;
  setting.sound=externalTrack(k);
  setting.audioDelay=0;
}
function controlPage(layer){
  switch(layer){
    case 'legendas':return sheet('Legendas',subtitlesPage(),episode());
    case 'audio':return sheet('Áudio',audioPage(),episode());
    case 'mais':return sheet('Mais controles',moreControls(),episode());
    case 'estilo':return sheet('Estilo das legendas',stylePage(),'Teste no vídeo abaixo');
    case 'choice':return choicePage();
    case 'allSubs':return sheet('Todas as legendas',subtitleFiles(),String(subFiles.length));
    case 'searchSubs':return sheet('Buscar legendas',searchView(),episode());
    case 'audioSources':return sheet('Fonte do áudio',soundSources(),'A imagem fica igual');
    case 'sync':return sheet('Sincronia automática',
      (s.syncing?waiting('Ouvindo as vozes…','Comparando a legenda com o áudio.'):
        `<div class="syncView">${instrument('sync',setting.sync)}<strong>${setting.sync?'Sincronizada com a voz':'Ajuste manual'}</strong>
         <small>${subs[setting.sub]} · ${lag(setting.subDelay)}</small></div>`)+
      toggle('autoSync','aj_audio-waveform','Sincronizar com a voz',setting.sync)+
      row('scan','aj_refresh-cw','Sincronizar agora','',false)+row('subDelay','aj_clock','Atraso manual',labelTime(setting.subDelay)));
    case 'regua':return sheet(rulerConfig[s.field][0],ruler(),s.field==='position'?s.trial+' de 8':
      styleField(s.field)&&s.field!=='subDelay'?'Estilo das legendas':s.field==='saver'?'Mais controles':s.field==='subDelay'?'Legendas':'Áudio');
  }
}
function activateControl(id){
  if(Object.hasOwn(controlChoices,id)&&s.layer!=='ajustes'){
    s.field=id;s.trial=id==='accent'?pref.accent:setting[id];go('choice','option'+s.trial);
    return true;
  }
  const part=/^(option|file|lang|result|soundSource|place)(\d+)$/.exec(id);
  if(part){
    const k=Number(part[2]);
    switch(part[1]){
      case 'place':s.trial=k;s.id='apply';render();break;
      case 'option':
        if(s.field==='accent')pref.accent=k;
        else setting[s.field]=k;
        back();break;
      case 'file':case 'result':{
        const online=part[1]==='result';
        setting.online=online?searchResults()[k]:null;
        setting.sub=online?searchLanguages[s.language]:subFiles[k][0];
        setting.subFile=online?subFiles.findIndex(a=>a[0]===setting.sub):k;
        setting.variant=+subFiles[setting.subFile][1].includes('SDH');
        if(setting.second===setting.sub)setting.second=0;
        back();say('Legenda · '+subs[setting.sub]);break;
      }
      case 'lang':s.language=k;startSearch();break;
      case 'soundSource':chooseAudio(k);back();say('Som trocado · Imagem mantida');break;
    }
    return true;
  }
  switch(id){
    case 'bold':case 'styled':case 'trailer':setting[id]=!setting[id];render();break;
    case 'resetStyle':Object.assign(setting,initialStyle,{subDelay:0});render();say('Estilo restaurado');break;
    case 'allSubs':go('allSubs','file'+Math.max(0,setting.subFile));break;
    case 'searchSubs':s.language=Math.max(0,searchLanguages.indexOf(setting.sub));go('searchSubs','lang'+s.language);startSearch();break;
    case 'repeatSearch':startSearch();break;
    case 'sync':go('sync','autoSync');break;
    case 'autoSync':
      setting.sync=!setting.sync;s.syncing=0;
      if(setting.sync)setting.subDelay=0;
      render();break;
    case 'scan':s.syncing=clock()+1400;render();break;
    case 'originalAudio':case 'external':
      if(setting.external){setting.external=false;setting.sound=setting.originalTrack??0;setting.audioDelay=0;}
      else if(id==='external'){go('audioSources','soundSource'+setting.audioSource);break;}
      if(id==='originalAudio')back();else render();
      break;
    case 'audioSources':go('audioSources','soundSource'+setting.audioSource);break;
    case 'moreSources':go('fontes','src'+setting.source);break;
    case 'apply':if(s.field==='subDelay')setting.sync=false;return false;
    default:return false;
  }
  return true;
}
function startSearch(){
  s.search='loading';s.searchEnd=clock()+880;s.id='lang'+s.language;render();
}
