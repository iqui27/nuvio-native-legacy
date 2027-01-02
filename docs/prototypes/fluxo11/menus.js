'use strict';
// Estruturas comuns às folhas do estudo. Cada ação usa o mesmo id para OK e para o ponteiro.
const sheet=(title,body,subject='')=>({title,body,subject});
const tabs=(prefix,values,current)=>`<div class="listtabs gridRow">${values.map((label,k)=>
  item(prefix+k,label,k===current?'active':'')).join('')}</div>`;
const facts=entries=>`<dl class="facts">${entries.map(([name,value])=>`<div><dt>${name}</dt><dd>${value}</dd></div>`).join('')}</dl>`;
const waiting=(title,hint)=>`<div class="waiting" role="status"><i></i><b>${title}</b><small>${hint}</small></div>`;
const feedback=(title,hint,id,label)=>`<div class="waiting"><b>${title}</b><small>${hint}</small></div>`+card(id,'aj_refresh-cw',label);
const guestCast=[
  ['Tramell Tillman','Milchick'],['Christopher Walken','Burt'],
  ['Dichen Lachman','Ms. Casey'],['Jen Tullock','Devon'],['Michael Chernus','Ricken'],['Adam Jepsen','Convidado']
];
const performers=()=>actors.concat(guestCast);
const characters=['Mark Scout','Helly R.','Irving B.','Dylan G.','Harmony Cobel','Seth Milchick','Burt G.'];
const extraTitles=['Hello, Ms. Cobel','Goodbye, Mrs. Selvig','Who Is Alive?','Woe’s Hollow','Trojan’s Horse','Attila','Chikhai Bardo','Sweet Vitriol','The After Hours','Cold Harbor'];
const seasonTitles=n=>n===2?extraTitles:titles;
const synopsis=(ep,season=s.season)=>season===1?summaries[ep-1]:`Temporada 2 · Episódio ${ep} de ${extraTitles.length}`;
const friends=[['Bia','Assistiu com você ontem'],['Rafa','Online'],['Lia','Online'],['Teo','Visto hoje']];
const reactions=['Risos','Susto','Amei','Palmas','Como assim?','Pausa rápida','Volta um pouco','Legendas?','Já volto'];
const rooms=[
  ['Fora da sala',[]],['Só você',['Assistindo']],['3 TVs',['Assistindo','Assistindo','Assistindo']],
  ['5 TVs',['Assistindo','Assistindo','Assistindo','Assistindo','Ausente']],
  ['Você escolhe',['Escolhendo','Entrando','Entrando']],['Bia escolhe',['Entrando','Escolhendo','Entrando']],
  ['Sem fonte nesta TV',['Sem fonte','Pausada','Pausada']],['Rafa desconectou',['Aguardando','Pronta','Desconectado']],
  ['Só você · Antes de tocar',['Escolhendo']],['5 TVs · Antes de tocar',['Escolhendo','Entrando','Entrando','Entrando','Ausente']]
];
const colorKeys=['Vermelha','Verde','Amarela','Azul'];
const commands=['Estatísticas na tela','Proporção','Legendas e áudio','Mais controles','Selecionar fonte','Cenas marcadas','Áudio','Temporizador'];
const keyColors=['#fc6862','#6dcf85','#ffce61','#66a6ff'];
const shortcutDefault=[0,1,2,3];
function initialMenu(){
  return {season:1,displaySeason:1,room:0,sceneAction:0,language:0,sourceState:'ready',watch:'ready',
    fileTab:0,cases:false,before:false,invited:[],rating:'',sent:{},indexTab:0,miniTitle:'',detail:0};
}
function roomStrip(){
  if(!s.room)return '';
  const [name,states]=rooms[s.room];
  return item('room',states.map((status,k)=>{
    const person=k?friends[k-1][0]:'Você';
    return `<span><em>${k?person[0]:'A'}</em><b>${person}</b><small>${status}</small></span>`;
  }).join('')+`<span class="sr">${name}</span>`,'roomStrip');
}
function roomButtons(){
  return `<div class="roomButtons gridRow">${row('invite','aj_user-plus','Convidar','',false)}
    ${s.room===7?row('without','pl_play-f','Começar sem Rafa','',false):row('room','pl_users',rooms[s.room][0],'',false)}
    ${row('react','aj_smile-plus','Reagir','',false)}</div>`;
}
function roomPage(){
  return roomStrip()+duo(card('invite','aj_user-plus','Convidar',s.invited.length?s.invited.length+' na simulação':''),
    card('react','aj_smile-plus','Reagir',s.reaction||''))+
    (s.room===7?row('without','pl_play-f','Começar sem Rafa','',false):'')+
    (s.room?row('roomSources','pl_layers','Escolher fonte',rooms[s.room][0]):'')+
    subhead('Cenários da sala')+pick('roomMode',rooms.map(r=>r[0]),s.room);
}
function contactChoices(send){
  return friends.map(([name,status],k)=>{
    const done=send?s.sent[s.sceneTime]===name:s.invited.includes(k);
    return item((send?'sendTo':'inviteTo')+k,`<em class="avatar">${name[0]}</em><span class="copy">
      <b>${name}</b><small>${done?send?'Envio simulado':'Convite simulado':status}</small></span>${done?check:i(send?'aj_send':'aj_user-plus')}`,'contact settingOption');
  }).join('')+note('Simulação local. Ninguém recebe mensagens.');
}
function options(){
  const pics=`<span class="faces">${actors.map((a,k)=>portrait(k)).join('')}</span>`;
  const current=Math.round(s.t),saved=s.marked.includes(current);
  return (s.room?roomButtons():'')+
    hero('ratio',photo(art(s.film?'film':'hero')),'Proporção',ratios[setting.ratio],
      ['Exibe a imagem inteira','Preenche a tela','Ocupa toda a largura','Aproxima de leve','Aproxima a cena','Máxima aproximação','Usa toda a altura','Usa toda a largura'][setting.ratio],
      ratios.length,setting.ratio)+
    duo(card('restart','pl_rotate-ccw','Assistir do início','Agora '+time(s.t),s.t<2),card('lost','aj_clock','O que eu perdi?','Até '+time(s.t),s.t<60))+
    (s.film?'':row('cast','pl_users','Neste episódio',pics))+
    subhead('Cenas marcadas · '+s.marked.length)+
    `<div class="bookmarkBar gridRow">${item('mark',photo(cap(chapter()),i(saved?'pl_bookmark-f':'aj_bookmark-plus'))+
      '<span>'+(saved?'Remover':'Marcar')+'</span>','bookmark')}
      ${s.marked.slice(0,2).map((t,k)=>item('saved'+k,photo(cap(k+1))+'<span>'+time(t)+'</span>','bookmark')).join('')}
      ${item('marks',photo(cap(4),String(s.marked.length))+'<span>Ver todas</span>','bookmark')}</div>`+
    toggle('stats','aj_activity','Estatísticas na tela',setting.stats)+
    row('info','pl_info','Reprodução',sources[setting.source][1])+
    row('more','aj_sliders-horizontal','Mais controles','Imagem, som e atalhos')+
    (!s.room?row('room','pl_users','Assistir juntos','Criar sala'):'');
}
function playbackInfo(){
  const [provider,quality,weight]=sources[setting.source],mb=streamRate(setting.source);
  const graph=Array.from({length:52},(_,n)=>`<i style="height:${Math.round(22+Math.abs(28*Math.sin(n*.7)+36*Math.cos(n*.16)+14*Math.sin(n*8)))}%"></i>`).join('');
  return `<div class="bitrate"><span class="copy"><small>Taxa de vídeo</small><strong>${mb} Mb/s</strong>
    <small>Últimos 60 segundos</small></span><div class="graph">${graph}</div></div>
    <div class="dataPair"><span>Reserva<strong>48 s</strong></span><span>Quadros perdidos<strong>0</strong></span></div>`+
    facts([['Modo','Reprodução direta'],['Fonte',provider+' · '+(setting.source===1?'Remux':'WEB-DL')+' · '+weight],
      ['Resolução',({'4K':'3840 × 2160','1080p':'1920 × 1080','720p':'1280 × 720'})[qualityOf(setting.source)]+' · 23,976 fps'],
      ['Vídeo','HEVC · '+quality],['Áudio',audio[setting.sound]+' · '+formats[setting.sound]+(setting.external?' · Externo':'')],
      ['Legenda',subs[setting.sub]+(setting.sub?' · '+trackSummary():'')],['Contêiner','MKV']])+
    toggle('stats','aj_activity','Estatísticas na tela',setting.stats);
}
function castGrid(){
  return `<div class="castGrid gridRow" data-cols="4">${performers().slice(0,7).map(([name,part],j)=>
    item('person'+j,`${portrait(j)}<b>${part}</b><small>${name}</small>`,'person')).join('')}
    ${item('fullCast',`<span class="initials">${i('pl_users',47)}</span><b>Elenco completo</b><small>Participações</small>`,'person')}</div>`;
}
function castList(){
  return performers().map(([name,role],k)=>(k===0?subhead('Principal · 7'):k===7?subhead('Participações · 4'):'')+
    item('person'+k,`${portrait(k)}<span class="copy"><small>${characters[k]||role}</small><b>${name}</b>
    <small>${k<7?'Elenco principal':'Participação'}</small></span>`,'castMember')).join('');
}
function castPerson(){
  const [name,part]=performers()[s.person];
  const other=s.person===0?['Party Down','Step Brothers','Big Little Lies','Walter Mitty']:['Severance · Temporada 1','Severance · Temporada 2'];
  return `<div class="personTop">${portrait(s.person)}<span class="copy"><small>Interpretado por</small><strong>${name}</strong>
      <small>${part} · ${episode()}</small></span></div>`+
    subhead('Também em')+other.map((title,k)=>row('work'+k,'pl_film',title)).join('')+
    row('profile','aj_user-round','Ver perfil completo');
}
function markerLine(times){
  const max=Math.max(1,s.t,...times);
  return `<div class="markerLine">${times.map(t=>`<i style="left:${100*t/max}%"></i>`).join('')}</div>`;
}
function recapTimes(){
  return [135,408,771].map((v,k)=>Math.floor(Math.min(s.recapEnd||s.t,1122)*v/1122));
}
function recap(){
  const moments=s.film?[
    ['A visita','Louise recebe uma proposta de trabalho.'],['O encontro','A equipe se reúne para estudar um sinal.'],['Os símbolos','Louise reconhece uma sequência.']
  ]:[['O livro de Ricken','Mark encontra um exemplar de The You You Are.'],['Helly quer sair','Helly procura uma forma de ir embora.'],['Irving e Burt','Irving reencontra Burt no corredor.']];
  return markerLine(recapTimes())+moments.map(([name,detail],k)=>
    item('moment'+k,`${photo(cap(k))}<span class="copy"><small>${time(recapTimes()[k])} · ${chapterNames[k]}</small>
      <b>${name}</b><small>${detail}</small></span><small>${time(recapTimes()[k])}</small>`,'story')).join('')+
    row('resume','pl_play-f','Continuar',time(s.t),false)+note('Resumo simulado · Até '+time(s.recapEnd||s.t)+'.');
}
const sceneActions=[['pl_play-f','Ir à cena'],['aj_send','Enviar'],['aj_bookmark-x','Remover']];
function bookmarks(){
  const rows=s.marked.map((t,k)=>{
    const title=chapterNames[Math.max(0,cuts.findLastIndex(c=>c<=t))];
    return `<div class="story savedStory">${item('saved'+k,photo(cap(k+1))+
      `<span class="copy"><small>${title}</small><b>${time(t)}</b></span><small>${title}</small>`,'sceneItem')}
      <div class="sceneTools">${sceneActions.map(([icon,name],j)=>`<button data-do="sceneOp${3*k+j}" aria-label="${name}">${i(icon,22)}<span>${name}</span></button>`).join('')}</div></div>`;
  }).join('');
  return (rows?markerLine(s.marked)+rows:note('Nenhuma cena marcada. Salve o momento atual para voltar a ele.'))+
    row('mark','aj_bookmark-plus',s.marked.includes(Math.round(s.t))?'Remover este momento':'Marcar este momento',time(s.t),false)+
    (rows?note('Use os lados para ir à cena, enviar ou remover.'):'');
}
function sceneCommand(k,op){
  const t=s.marked[k];
  if(op===0)return playAt(t);
  if(op===1){s.sceneTime=t;return go('sendScene','sendTo0');}
  s.marked.splice(k,1);
  s.id=s.marked.length?'saved'+Math.min(k,s.marked.length-1):'mark';
  s.sceneAction=0;render();say('Marca removida · '+time(t));
}
function shortcuts(){
  return colorKeys.map((name,k)=>item('shortcut'+k,`<i class="chip" style="background:${keyColors[k]}"></i>
    <span class="name">${name}</span><small>${commands[setting.shortcuts[k]]}</small>${chevron}`)).join('')+
    row('resetKeys','pl_rotate-ccw','Restaurar padrão','',false)+note('Teste as teclas coloridas com F1, F2, F3 e F4.');
}
function feedbackPage(){
  return `<div class="ratings gridRow">${['Gostei','Razoável','Não gostei'].map((v,k)=>
    item('vote'+k,i(['aj_thumbs-up','aj_smile','aj_thumbs-down'][k],51)+'<b>'+v+'</b>')).join('')}</div>`+
    row('stars','aj_star','Avaliar com estrelas','☆ ☆ ☆ ☆ ☆')+
    row('noRating','aj_x','Agora não','',false);
}
function menuPage(layer){
  const head=controlPage(layer)||sourcePage(layer);
  if(head)return head;
  switch(layer){
    case 'menus':return sheet('Menus do player',studyIndex(),'Fluxo 11');
    case 'episodios':return sheet('Episódios',tabs('season',['Temporada 1','Temporada 2'],s.displaySeason-1)+episodeRows(),series());
    case 'opcoes':return sheet('Opções',options(),s.room?rooms[s.room][0]:episode());
    case 'info':return sheet('Reprodução',playbackInfo(),'Dados simulados');
    case 'cast':return sheet('Neste episódio',castGrid(),episode());
    case 'fullCast':return sheet('Elenco completo',castList(),episode());
    case 'person':return sheet(characters[s.person]||performers()[s.person][1],castPerson(),series());
    case 'profile':return sheet(performers()[s.person][0],`<div class="personTop">${portrait(s.person)}
      <span class="copy"><b>${characters[s.person]||performers()[s.person][1]}</b><small>${series()}</small>
      <small>${s.person<7?'Elenco principal':'Participação'}</small></span></div>`+row('return','pl_chevron-left','Voltar ao personagem','',false));
    case 'assetPreview':return sheet(s.previewAsset,`<div class="assetStill" style="background-image:url('${cap(s.assetIndex||1)}')"></div>`+
      note('Prévia local · O ponto em '+series()+' continua em '+time(s.t)+'.')+row('return','pl_chevron-left','Voltar','',false));
    case 'perdi':return sheet('O que eu perdi?',recap(),episode());
    case 'marcas':return sheet('Cenas marcadas',bookmarks(),s.marked.length+' '+(s.marked.length===1?'cena':'cenas'));
    case 'sendScene':return sheet('Enviar cena',contactChoices(true),time(s.sceneTime));
    case 'invite':return sheet('Convidar',contactChoices(false),'Sala');
    case 'react':return sheet('Reagir',`<div class="reactionGrid gridRow" data-cols="3">${reactions.map((r,k)=>item('reactTo'+k,
      i(['aj_smile','aj_circle-alert','aj_heart','aj_thumbs-up','aj_circle-help','aj_pause','aj_rewind','pl_captions','aj_clock'][k],39)+'<b>'+r+'</b>')).join('')}</div>`+note('As reações aparecem apenas nesta prévia.'));
    case 'room':return sheet('Assistir juntos',roomPage(),rooms[s.room][0]);
    case 'shortcuts':return sheet('Atalhos',shortcuts(),'Teclas coloridas');
    case 'keyChoice':return sheet('Tecla '+colorKeys[s.colorKey].toLowerCase(),pick('command',commands,setting.shortcuts[s.colorKey]));
    case 'rate':return sheet(s.film?'Gostou do filme?':'Gostou deste episódio?',feedbackPage(),s.film?series():'T'+s.season+' E'+s.ep);
    case 'stars':return sheet('Sua avaliação',`<div class="starRow gridRow">${[1,2,3,4,5].map(n=>item('star'+n,
      `<span aria-label="${n} de 5">${n<=Number(s.id.slice(4))?'★':'☆'}</span>`)).join('')}</div>`+note('OK confirma · Voltar cancela'));
    case 'sleep':return sheet('Pegou no sono?',hero('rewindSleep',photo(cap(0)),series(),episode(),'Última ação do controle às 00:34',0,0,false)+
      row('rewindPoint','aj_rewind','Voltar a 00:34','',false)+row('awake','aj_eye','Estava acordado','',false)+note('Só você pode ver este aviso.'));
    case 'mini':return sheet('Em pausa',hero('unminimize',photo(cap(1)),series(),time(s.t)+' de '+time(s.duration),episode(),0,0,false)+
      `<div class="roomButtons gridRow">${row('resume','pl_play-f','Retomar','',false)}${row('miniDetail','pl_info','Detalhes','',false)}${row('dismiss','aj_x','Dispensar','',false)}</div>`,'Continue sem recarregar');
    case 'dolby':return sheet('Dolby Vision',facts([['Lendo o arquivo','Dolby Vision · Perfil 8'],['Som','TrueHD adaptado para EAC3'],['Fonte','Aberta']])+
      waiting('Preparando a imagem…','Dolby Vision')+row('hdr','aj_image','Reproduzir em HDR10','',false),'Iniciando');
  }
}

function rateEpisode(rating){
  s.rating=rating;
  if(s.layer==='stars')s.back.pop();
  back();
  if(rating)say('Avaliação local · '+rating);
}
function activateMenu(id){
  if(activateControl(id)||activateSource(id))return true;
  const part=/^(season|ep|saved|sceneOp|person|work|moment|sendTo|inviteTo|reactTo|vote|star|roomMode|shortcut|command|group|example)(\d+)$/.exec(id);
  if(part){
    const k=Number(part[2]);
    switch(part[1]){
      case 'group':s.indexTab=k;s.id='group'+k;render();break;
      case 'example':launchExample(k);break;
      case 'season':s.displaySeason=k+1;render();break;
      case 'ep':
        if(s.season===s.displaySeason&&s.ep===k)back();
        else {s.season=s.displaySeason;playEpisode(k);}
        break;
      case 'saved':
        if(s.layer==='marcas')sceneCommand(k,s.sceneAction);
        else playAt(s.marked[k]);
        break;
      case 'sceneOp':s.id='saved'+Math.floor(k/3);s.sceneAction=k%3;sceneCommand(Math.floor(k/3),k%3);break;
      case 'person':
        s.person=k;
        if(s.layer==='pausa')go('cast','person'+k);
        else go('person','work0');
        break;
      case 'work':s.assetIndex=k;s.previewAsset=$('page').querySelector('[data-do="'+id+'"] .name').textContent;go('assetPreview','return');break;
      case 'moment':playAt(recapTimes()[k]);break;
      case 'sendTo':s.sent[s.sceneTime]=friends[k][0];back();say('Envio simulado para '+friends[k][0]);break;
      case 'inviteTo':
        if(s.invited.includes(k))s.invited=s.invited.filter(n=>n!==k);
        else s.invited.push(k);
        if(!s.room)s.room=1;
        render();say(s.invited.includes(k)?'Convite simulado · '+friends[k][0]:'Convite desfeito');break;
      case 'reactTo':s.reaction=reactions[k];back();say('Na sala · '+s.reaction);break;
      case 'vote':rateEpisode(['Gostei','Razoável','Não gostei'][k]);break;
      case 'star':rateEpisode(k+' de 5');break;
      case 'roomMode':setRoom(k);back();break;
      case 'shortcut':s.colorKey=k;go('keyChoice','command'+setting.shortcuts[k]);break;
      case 'command':setting.shortcuts[s.colorKey]=k;back();break;
    }
    return true;
  }
  switch(id){
    case 'room':go('room','roomMode'+s.room);break;
    case 'invite':go('invite','inviteTo0');break;
    case 'react':go('react','reactTo0');break;
    case 'without':setRoom(2);s.playing=true;render();say('Reprodução retomada sem Rafa');break;
    case 'roomSources':go('fontes','src'+setting.source);break;
    case 'profile':go('profile','return');break;
    case 'fullCast':go('fullCast','person0');break;
    case 'shortcuts':go('shortcuts','shortcut0');break;
    case 'resetKeys':setting.shortcuts=shortcutDefault.slice();render();say('Atalhos restaurados');break;
    case 'lost':s.playing=false;s.recapEnd=s.t;go('perdi','moment0');break;
    case 'rate':go('rate','vote0');break;
    case 'stars':go('stars','star3');break;
    case 'noRating':back();break;
    case 'rewindSleep':case 'rewindPoint':playAt(34);break;
    case 'awake':case 'unminimize':playAt(s.t);break;
    case 'miniDetail':go('info','stats');break;
    case 'dismiss':base('sair','continue');break;
    case 'hdr':setting.dv=false;playAt(s.t);break;
    case 'returnIndex':back();break;
    default:return false;
  }
  return true;
}
function setRoom(k){
  s.room=k;s.before=[4,5,8,9].includes(k);
  s.playing=![4,5,6,7,8,9].includes(k);
}
function runShortcut(k){
  if(s.failure||s.sourceError)return;
  switch(setting.shortcuts[k]){
    case 0:setting.stats=!setting.stats;render();say('Estatísticas · '+yesNo(setting.stats));break;
    case 1:go('proporcao','');break;
    case 2:openQuick('legendas');break;
    case 3:go('mais','quality');break;
    case 4:openQuick('fontes');break;
    case 5:go('marcas',s.marked.length?'saved0':'mark');break;
    case 6:openQuick('audio');break;
    case 7:go('timer','timer'+setting.timer/15);break;
  }
}
function menuTick(now){
  if(s.layer==='sync'&&s.syncing&&now>=s.syncing){
    s.syncing=0;setting.sync=true;setting.subDelay=0;render();say('Legenda sincronizada');
  }
  if(s.layer==='searchSubs'&&s.search==='loading'&&now>=s.searchEnd){
    s.search='ready';s.id='result0';render();
  }
  if(s.layer==='fontes'&&s.pendingSource&&now>=s.pendingSource.until){
    const wasWatch=s.pendingSource.watch;
    s.pendingSource=null;
    if(wasWatch)s.watch='ready';else s.sourceState='ready';
    if(s.id==='refresh'||s.id==='filter4')s.id=setting.filter===4?'service0':'src'+setting.source;
    render();
  }
  if(s.layer==='dolby'&&s.dolbyEnd&&now>=s.dolbyEnd){setting.dv=true;playAt(s.t);}
}
function beforeMenuBack(){
  if(s.layer==='sync')s.syncing=0;
  if(s.layer==='searchSubs')s.search='ready';
  if(s.layer==='fontes'){s.pendingSource=null;s.sourceState='ready';s.watch='ready';}
}
function focusMenu(id){
  if(s.layer==='choice'&&/^option\d+$/.test(id))s.trial=Number(id.slice(6));
  if(s.layer==='marcas'&&/^saved\d+$/.test(id)){
    if(s.id!==id)s.sceneAction=0;
  }
}
// A navegação segue as colunas visíveis e pula as células desativadas.
function menuRows(buttons){
  const rows=[],parents=new Set();
  for(const el of buttons){
    const parent=el.closest('.gridRow');
    if(!parent){rows.push([el.dataset.do]);continue;}
    if(parents.has(parent))continue;
    parents.add(parent);
    const all=[...parent.querySelectorAll('button[data-do]')];
    const columns=Number(parent.dataset.cols)||all.length||1;
    for(let j=0;j<all.length;j+=columns){
      const row=all.slice(j,j+columns).map(button=>button.disabled?'':button.dataset.do);
      if(row.some(Boolean))rows.push(row);
    }
  }
  return rows;
}
function navigateMenu(horizontal,d){
  if(s.layer==='regua'&&(horizontal||s.field==='position')){
    s.id='apply';changeValue('apply',horizontal?d:-d);return;
  }
  const buttons=visibleActions().filter(b=>!(/^(minus|plus|place\d+|sceneOp\d+)$/.test(b.dataset.do)));
  if(!buttons.length)return;
  const rows=menuRows(buttons);
  const line=rows.findIndex(list=>list.includes(s.id)),current=rows[line];
  if(!current){choose(buttons[0].dataset.do);return;}
  if(horizontal){
    if(s.layer==='marcas'&&s.id.startsWith('saved')){
      s.sceneAction=limit(s.sceneAction+d,0,2);renderFocus();return;
    }
    if(s.layer==='choice'&&current.length===1){
      moveAction(buttons.map(b=>b.dataset.do),d);return;
    }
    if(s.id==='read1'||s.id==='read2'){
      s.variant=Number(!s.variant);s.variantOf=Number(s.id.slice(4));render();return;
    }
    if(current.length>1){
      const ids=current.filter(Boolean),id=ids[limit(ids.indexOf(s.id)+d,0,ids.length-1)];
      if(id===s.id)return;
      choose(id);
      if(/^(filter|season|lang|fileTab|group)\d+$/.test(id))activateMenu(id);
      return;
    }
    if(!changeSourceMode(s.id,d))changeValue(s.id,d);
    return;
  }
  const next=rows[line+d];
  if(!next)return;
  const selected=next.find(k=>/^filter\d+$/.test(k)&&k==='filter'+setting.filter||
    /^season\d+$/.test(k)&&k==='season'+(s.displaySeason-1)||
    /^group\d+$/.test(k)&&k==='group'+s.indexTab||
    /^fileTab\d+$/.test(k)&&k==='fileTab'+s.fileTab||
    /^lang\d+$/.test(k)&&k==='lang'+s.language);
  const column=current.indexOf(s.id);
  const target=next.length===current.length?column:Math.floor(column*next.length/current.length);
  const nearest=next.filter(Boolean).sort((a,b)=>Math.abs(next.indexOf(a)-target)-Math.abs(next.indexOf(b)-target))[0];
  choose(selected||nearest);
}

// Ao mover o foco, mantenha a mesma foto no DOM durante toda a mudança de tamanho.
function focusStory(focused){
  const match=/^(?:moment|saved)(\d+)$/.exec(s.id);
  const index=match?Number(match[1]):-1;
  $('page').querySelectorAll('.markerLine i').forEach((mark,k)=>mark.classList.toggle('on',k===index));
  if(s.layer!=='marcas')return;
  $('page').querySelectorAll('.savedStory').forEach((row,k)=>{
    const active=k===index;
    row.classList.toggle('open',active);
    row.querySelectorAll('.sceneTools button').forEach((button,j)=>{
      button.classList.toggle('on',active&&j===s.sceneAction);
      button.inert=!active;
    });
  });
  if(index>=0&&focused){
    const action=sceneActions[s.sceneAction][1];
    focused.setAttribute('aria-label',time(s.marked[index])+' · '+action);
  }
}
// A combinação automática segue o estudo Folhas vivas do Fluxo 11.
function sheetVariant(){
  if(s.layer==='menus')return 'cresce';
  if(s.studyMotion&&s.studyMotion!=='auto')return s.studyMotion;
  if(s.layer==='allSubs')return 'roda';
  if(s.layer==='choice'&&!['color','outline'].includes(s.field))return 'desdobra';
  return 'cresce';
}
// A linha muda de tamanho no lugar. A faixa inteira acompanha a seleção do controle.
let wheelAnimation;
function centerWheel(focused,parent){
  const rail=focused.closest('.wheelRail');
  const before=parent.scrollTop;
  const center=focused.offsetTop+focused.offsetHeight/2;
  const offset=wheelAnimation?.effect?.target===rail?parseFloat(getComputedStyle(rail).translate.split(' ')[1])||0:0;
  wheelAnimation?.cancel();
  parent.scrollTop=center-parent.clientHeight*.42;
  parent.style.setProperty('--fadeTop',parent.scrollTop>80?'9%':'0%');
  parent.style.setProperty('--fadeBottom',parent.scrollHeight-parent.clientHeight-parent.scrollTop>80?'90%':'100%');
  const distance=parent.scrollTop-before+offset;
  if(!pref.reduced&&distance&&rail.dataset.ready){
    wheelAnimation=rail.animate([{translate:'0 '+distance+'px'},{translate:'0 0'}],
      {duration:230,easing:'cubic-bezier(.19,.76,.22,1)'});
  }
  rail.dataset.ready='true';
}
// Só a troca de folha anima a entrada. Navegar pela lista não reinicia a cascata.
let menuAnimations=[];
function transitionSheet(changed,oldHeight){
  if(!changed&&!pref.reduced)return;
  if(pref.reduced)wheelAnimation?.cancel();
  for(const a of menuAnimations)a.cancel();
  menuAnimations=[];
  if(pref.reduced||!$('panel').classList.contains('open')||params.has('still'))return;
  const easing='cubic-bezier(.22,.74,.21,1)';
  const panel=$('panel');
  if(oldHeight&&oldHeight!==panel.offsetHeight){
    menuAnimations.push(panel.animate([{height:oldHeight+'px'},{height:panel.offsetHeight+'px'}],{duration:265,easing}));
  }
  const stack=$('page').querySelector('.stack');
  const rows=[...(stack.querySelector('.wheelRail')||stack).children];
  const active=Math.max(0,rows.findIndex(el=>el.matches('.chosen')||el.querySelector('.chosen')));
  const variant=tv.dataset.motion;
  for(const [index,line] of rows.entries()){
    const side=index<active?-1:1;
    const wait=Math.min(Math.abs(index-active),6);
    const delay=wait*(variant==='desdobra'?36:22);
    const start=variant==='desdobra'?{transformOrigin:side>0?'center top':'center bottom',
      transform:`perspective(1150px) rotateX(${-72*side}deg)`}:
      variant==='roda'?{translate:'0 '+(side*30)+'px',transform:`perspective(900px) rotateX(${side*36}deg) scale(.9)`}:
        {translate:'0 '+(14+wait*4)+'px'};
    menuAnimations.push(line.animate([{opacity:.42,...start},{}],
      {duration:variant==='cresce'?235:315,delay,easing,fill:'backwards'}));
  }
}
