'use strict';
// Dados locais do estudo. A busca, o cache, os serviços e a sala não usam rede.
const sources=[
  ['Torrentio','4K Dolby Vision','18,4 GB','Dolby Atmos'],['Torrentio','4K HDR10','54,1 GB','Atmos 7.1'],
  ['Comet','4K HDR10','14,9 GB','Dolby Digital Plus'],['Comet','1080p WEB-DL','4,6 GB','Atmos 5.1'],
  ['Torrentio','1080p HDR','11,2 GB','5.1'],['Torrentio','1080p WEBRip','1,8 GB','Estéreo'],
  ['Debrid','1080p SDR','1,9 GB','5.1'],['Comet','720p WEB-DL','1,2 GB','Estéreo'],
  ['Torrentio','720p SDR','890 MB','Estéreo'],['Comet','4K DV · Perfil 7','21,2 GB','TrueHD'],
  ['Torrentio','4K DV · Perfil 7','31,6 GB','TrueHD']
];
const sourceDefaults={
  hideDV:true,cached:false,dubbed:false,only4k:false,mp4:false,farol:true,
  sourceText:0,fullText:false,badgesBelow:false,byAddon:false,keepCloud:false,copy:0
};
const providers=['Todas','Torrentio','Comet','Debrid','Onde assistir'];
const sourceModes=['Nuvio','Add-on','Logo do título'];
const sourceStates=['ready','loading','more','empty','error','p2p'];
const watchStates=['ready','loading','empty','error'];
const streamRate=k=>[43,126,35,11,26,4,5,3,2,51,73][k];
const cached=k=>![1,5,8,9].includes(k);
const qualityOf=k=>sources[k][1].split(' ')[0];
const streamLanguage=k=>[2,5,7].includes(k)?'Português':'Inglês';
const fileStem=()=>s.film?'Arrival.2016':'Severance.S'+pad(s.season)+'E'+pad(s.ep);
const fileName=k=>fileStem()+'.'+(qualityOf(k)==='4K'?'2160p':qualityOf(k))+
  (k===0?'.DV':k===1?'.HDR10':'')+(k===1?'.Remux':'.WEB-DL')+'.mkv';
const normalized=(name,values)=>values.includes(name)?name:values[0];
const cycle=(values,current)=>values[(values.indexOf(current)+1)%values.length];
const services=[['Apple TV+','Incluído na assinatura','Abrir app'],['Max','Ver na loja','Loja'],['Globoplay','Ver planos','Ver planos'],['Apple TV Channels','Assinatura à parte','Ver oferta']];
function availableSources(){
  return sources.map((_,k)=>k).filter(k=>
    (!setting.hideDV||k<9)&&(!setting.cached||cached(k))&&(!setting.dubbed||streamLanguage(k)==='Português')&&
    (!setting.only4k||qualityOf(k)==='4K')&&!setting.mp4);
}
const sourceStatus=k=>{
  if(s.cases)return ['Em reprodução','Acima da conexão','Sem cache','Última escolha','Falhou há 12 min','42 pares','Fonte do áudio','Verificando…','Disponível'][k]||'Perfil incompatível';
  if(s.sourceError&&k===setting.source)return 'Tentativa encerrada';
  if(!s.before&&k===setting.source)return 'Em reprodução'+(k===0?' · Melhor para esta TV':'');
  if(setting.external&&setting.audioSource===k)return 'Fonte do áudio';
  return ['Melhor para esta TV','Acima da conexão','','Última escolha','','42 pares','','','', 'Incompatível nesta TV','Incompatível nesta TV'][k];
};
function sourceEntry(k){
  const [provider,quality,weight,codec]=sources[k],status=sourceStatus(k);
  const compact=setting.sourceText===1,full=compact&&setting.fullText;
  const logo=setting.sourceText===2&&!s.film;
  const badges=`<span class="streamBadges"><b>${qualityOf(k)}</b><b>${k===1?'REMUX':'WEB-DL'}</b><b>${codec}</b><small>${streamLanguage(k)} · CC 3</small></span>`;
  const mark=`<small class="signal ${k===1||k>8?'warn':''}">${status}</small>`;
  const heading=logo?img('logo','sourceLogo'):compact?provider+' · '+quality:quality;
  const addon=`${fileName(k)}\n${streamLanguage(k)} · ${codec}\n${cached(k)?'Em cache':'Sem cache'} · ${weight}`;
  const body=`<div class="streamBody">${mark}${!setting.badgesBelow?badges:''}
    <strong>${heading}</strong>${setting.badgesBelow?badges:''}
    <span class="filename">${compact?addon:fileName(k)}</span></div>
    <span class="streamOrigin"><strong>${weight}</strong><small>${cached(k)?'● ':'○ '}${provider}</small>
    <small>${streamRate(k)} de 80 Mb/s</small></span>`;
  return item('src'+k,`<span class="brief"><span><b>${heading}</b>
    <small>${provider} · ${streamLanguage(k)} · ${codec}</small></span>
    <span><b>${weight}</b>${mark}</span></span><span class="expanded">${body}</span>`,
    'stream'+(compact?' addon':'')+(full?' fullText':'')+(setting.badgesBelow?' below':''));
}
function streamList(list){
  const key=k=>setting.byAddon?sources[k][0]:qualityOf(k);
  return [...new Set(list.map(key))].map(name=>{
    const group=list.filter(k=>key(k)===name);
    return `<div class="streamGroup"><b>${name}</b><small>${group.length} ${group.length===1?'fonte':'fontes'}</small></div>`+
      group.map(sourceEntry).join('');
  }).join('');
}
function chooseFilter(n){
  setting.filter=n;s.id='filter'+n;
  if(n===4)s.watch='ready';
  render();
}
function watchList(){
  const rule=note('TMDB e JustWatch · Ofertas simuladas para esta região.');
  switch(s.watch){
    case 'loading':return waiting('Buscando onde assistir…','Aguarde alguns segundos.')+rule;
    case 'empty':return feedback('Nenhum serviço na região','A lista de serviços está vazia.','watchRetry','Atualizar')+rule;
    case 'error':return feedback('Não foi possível consultar','O serviço não respondeu.','watchRetry','Tentar de novo')+rule;
    default:return services.map(([title,hint,action],k)=>item('service'+k,
      `<span class="copy"><b>${title}</b><small>${hint}</small></span><small>${action}</small>${i('aj_external-link',22)}`,'settingOption')).join('')+rule;
  }
}
function sourceRows(){
  const unavailable=['loading','error','p2p','empty'].includes(s.sourceState);
  let list=unavailable?[]:availableSources();
  if(s.sourceState==='more')list=list.filter(k=>k<5);
  const counts=providers.map((p,j)=>!j?list.length:j===4?s.watch==='ready'?services.length:0:list.filter(k=>sources[k][0]===p).length);
  const filters=tabs('filter',providers.map((p,j)=>p+' '+counts[j]),setting.filter);
  const amount=sources.length-availableSources().length;
  const action=(id,icon,label,active=false)=>item(id,i(icon,25)+'<span>'+label+'</span>',active?'on':'');
  const bar=`<div class="sourceTools gridRow">${action('filters','aj_sliders-horizontal','Filtros',setting.only4k||setting.mp4||setting.cached||setting.dubbed)}
    ${action('hidden','aj_eye-off',amount+' ocultas') }${action('addonPanel','aj_settings-2','AIOStreams')}
    ${action('refresh','aj_refresh-cw','Atualizar')}</div>`;
  let body='';
  if(setting.filter===4)body=watchList();
  else if(s.sourceState==='loading')body=waiting('Buscando fontes…','Consultando Torrentio, Comet e Debrid.');
  else if(s.sourceState==='error')body=feedback('Nenhuma fonte disponível','A consulta falhou. Sua posição foi mantida.','refreshList','Tentar novamente');
  else if(s.sourceState==='p2p')body=feedback('Só há fontes P2P','Revise a disponibilidade de fontes nos ajustes.','p2pSettings','Abrir ajustes');
  else {
    const group=list.filter(k=>!setting.filter||sources[k][0]===providers[setting.filter]);
    if(!group.length)body=feedback('Nenhuma fonte passa pelos filtros',
      s.sourceState==='empty'?'O filtro Somente MP4 ocultou 9 fontes.':'Altere seus filtros ou o provedor.','clearFilters','Mostrar todas');
    else body=streamList(group);
  }
  const pending=s.sourceState==='more'?'Buscando mais no Comet…':s.before?'Escolha uma fonte para começar':'Segure OK para ver as opções';
  const aux=setting.filter===4?'Disponibilidade por região':pending;
  return roomStrip()+filters+bar+`<div class="sourceWindow">${body}</div>
    <div class="streamFoot"><span>${aux}</span><span>${s.farol&&setting.farol?'Farol ocultou 2 fontes':setting.cached?'Em cache':setting.byAddon?'Ordem do add-on':sourceModes[setting.sourceText]}</span></div>`;
}
function showState(state,watch=false){
  if(watch){
    s.watch=normalized(state,watchStates);
    setting.filter=4;s.id='filter4';
  }else{
    setting.filter=0;s.sourceState=normalized(state,sourceStates);
    s.id=({error:'refreshList',empty:'clearFilters',p2p:'p2pSettings',loading:'refresh'})[s.sourceState]||'src'+setting.source;
  }
  s.pendingSource=['loading','more'].includes(state)?{watch,until:clock()+(state==='loading'?1850:2800)}:null;
  render();
}
function openSource(k,why=false){
  s.detail=k;
  go(why?'why':'source','useSource');
}
function sourceOptions(){
  return row('useSource','pl_play-f','Reproduzir esta fonte',s.before?'Do começo':time(s.t),false)+
    row('useAudio','pl_audio-lines','Usar apenas o áudio','Mantém a imagem',false)+
    row('files','aj_folder-open','Arquivos da fonte',s.film?'1':String(titles.length))+
    row('copies','aj_copy','Escolher outra cópia','3')+
    row('why','aj_circle-help','Por que esta fonte?')+
    row('textMode','aj_type','Texto das fontes',sourceModes[setting.sourceText],false)+
    (setting.sourceText===1?row('fullText','aj_text','Texto do add-on',setting.fullText?'Sempre completo':'Resumido',false):'');
}
function sourceFiles(){
  const sets=s.film?[[series()],['Bastidores'],['Trailer','Entrevista']]:[titles,['Especial da temporada'],['Bastidores','Trailer']];
  return tabs('fileTab',[s.film?'Filme':'Episódios '+titles.length,'Especiais 1','Extras 2'],s.fileTab)+
    sets[s.fileTab].map((name,k)=>item('asset'+k,`<small>${k+1}</small><span class="name">${name}</span>
      ${!s.fileTab&&(k+1===s.ep||s.film)?sound:''}<small>${s.fileTab?(k?'216':'680')+' MB':s.film?sources[s.detail][2]:['4,6','4,1','4,3','4,4','4,2','4,5','4,8','4,3','4,7'][k]+' GB'}</small>`)).join('')+
    toggle('keepCloud','aj_cloud','Manter na minha nuvem',setting.keepCloud);
}
function sourceCopy(){
  return [fileName(s.detail),fileName(s.detail).replace('.mkv','.v2.mkv'),s.film?'Arrival.2016.1080p.WEB-DL':'Severance.S01.COMPLETE.2160p.WEB-DL']
    .map((label,k)=>item('copy'+k,`<span class="copy"><b>${label}</b><small>${[setting.copy===0?'Cópia atual · Mesmo grupo':'Mesmo grupo','Mesmo tamanho',s.film?'Outra versão':'Temporada 1 · 9 arquivos'][k]}</small></span>
      <small>${k===2?'17,9 GB':sources[s.detail][2]}</small>${k===setting.copy?check:''}`,'settingOption copyFile')).join('');
}
function reason(){
  const [provider,quality,,codec]=sources[s.detail],mb=streamRate(s.detail);
  const reason=mb>80?'Acima da sua conexão. Pode pausar para carregar.':
    s.detail>8?'Perfil Dolby Vision incompatível com esta TV.':s.detail===0?'Melhor equilíbrio entre imagem e som nesta TV.':'Ordenada por resolução, formato e tamanho.';
  return facts([['Por que está aqui',reason],['Sua conexão',`Precisa de ${mb} Mb/s. Você tem 80 Mb/s.`],
    ['Vídeo',quality],['Áudio',streamLanguage(s.detail)+' · '+codec],['Legendas','Inglês e português'],['Arquivo',fileName(s.detail)]])+
    row('useSource','pl_play-f','Reproduzir esta fonte',provider,false);
}
function sourcePage(layer){
  const detail=sources[s.detail]||sources[setting.source],subject=detail[1]+' · '+detail[2];
  switch(layer){
    case 'fontes':return sheet('Fontes',sourceRows(),(s.film?series():'T'+s.season+' E'+s.ep)+' · '+(s.before?'Escolher fonte':endAt(setting.speed)));
    case 'source':return sheet('Esta fonte',sourceOptions(),subject);
    case 'why':return sheet('Por que esta fonte?',reason(),subject);
    case 'files':return sheet('Arquivos',sourceFiles(),subject);
    case 'copies':return sheet('Escolher cópia',sourceCopy(),subject);
    case 'filters':return sheet('Filtros',
      toggle('only4k','aj_monitor','Somente 4K',setting.only4k)+toggle('cached','aj_cloud-check','Em cache',setting.cached)+
      toggle('dubbed','aj_languages','Dublado em português',setting.dubbed)+toggle('mp4','aj_film','Somente MP4',setting.mp4)+
      row('hidden','aj_eye-off','Fontes ocultas',String(sources.length-availableSources().length))+
      row('addonPanel','aj_sliders-horizontal','Ordem e texto das fontes')+
      row('clearFilters','pl_rotate-ccw','Limpar filtros','',false),availableSources().length+' visíveis');
    case 'hidden':return sheet('Fontes ocultas',note('Esta TV oculta '+(sources.length-availableSources().length)+' fontes. Desative um filtro para rever a lista.')+
      toggle('hideDV','aj_tv','Ocultar Dolby Vision perfil 7',setting.hideDV)+toggle('mp4','aj_film','Somente MP4',setting.mp4)+
      toggle('cached','aj_cloud-check','Somente em cache',setting.cached)+toggle('dubbed','aj_languages','Somente dubladas',setting.dubbed)+
      toggle('only4k','aj_monitor','Somente 4K',setting.only4k)+toggle('farol','aj_shield','Proteção do Farol',setting.farol)+
      row('return','pl_chevron-left','Voltar à lista',availableSources().length+' disponíveis',false));
    case 'addonPanel':return sheet('AIOStreams',
      row('textMode','aj_type','Texto das fontes',sourceModes[setting.sourceText],false)+
      (setting.sourceText===1?toggle('fullText','aj_text','Sempre mostrar texto completo',setting.fullText):'')+
      row('badgesBelow','aj_align-center','Selos',setting.badgesBelow?'Embaixo':'Em cima',false)+
      row('byAddon','aj_list-ordered','Ordenar por',setting.byAddon?'Add-on':'Qualidade',false)+
      toggle('cases','aj_list-checks','Exemplos de estados da linha',s.cases)+
      row('return','pl_chevron-left','Ver fontes','',false),'Apresentação');
    case 'p2pSettings':return sheet('Disponibilidade',note('Esta simulação só encontrou fontes P2P.')+
      row('publicSearch','aj_refresh-cw','Buscar outras fontes','',false)+row('return','pl_chevron-left','Voltar','',false));
    case 'offer':return sheet(services[s.offer][0],facts([['Oferta de exemplo',services[s.offer][1]],['Destino',services[s.offer][2]]])+
      note('Na TV, essa ação abre o serviço. Esta prévia fica offline.')+row('return','pl_chevron-left','Voltar aos serviços','',false));
  }
}

function changeSourceMode(id,d=1){
  switch(id){
    case 'textMode':setting.sourceText=(setting.sourceText+d+3)%3;break;
    case 'fullText':setting.sourceText=1;setting.fullText=!setting.fullText;break;
    case 'cases':s.cases=!s.cases;break;
    case 'hideDV':case 'cached':case 'dubbed':case 'mp4':case 'only4k':
      if(s.sourceState==='empty')s.sourceState='ready';
      setting[id]=!setting[id];break;
    case 'keepCloud':case 'byAddon':case 'badgesBelow':case 'farol':
      setting[id]=!setting[id];break;
    default:return false;
  }
  render();return true;
}
function playDetail(){
  if(s.before)s.t=0;
  s.before=false;
  selectSource(s.detail);
}
function activateSource(id){
  if(changeSourceMode(id))return true;
  const part=/^(filter|fileTab|copy|asset|service|src)(\d+)$/.exec(id);
  if(part){
    const k=Number(part[2]);
    switch(part[1]){
      case 'filter':chooseFilter(k);break;
      case 'fileTab':s.fileTab=k;render();break;
      case 'copy':setting.copy=k;playDetail();say('Cópia '+(k+1)+' · '+time(s.t));break;
      case 'asset':
        if(s.fileTab){
          const title=$('page').querySelector('[data-do="'+id+'"] .name').textContent;
          s.previewAsset=title;go('assetPreview','return');
        }else{
          if(!s.film&&s.ep!==k+1){s.ep=k+1;s.t=0;s.marked=[];}
          playDetail();
        }
        break;
      case 'service':s.offer=k;go('offer','return');break;
      case 'src':s.detail=k;playDetail();break;
    }
    return true;
  }
  switch(id){
    case 'why':go('why','useSource');break;
    case 'files':s.fileTab=0;go('files','asset'+(s.film?0:s.ep-1));break;
    case 'copies':go('copies','copy'+setting.copy);break;
    case 'useSource':playDetail();break;
    case 'useAudio':
      chooseAudio(s.detail);
      if(s.sourceError){back();say('Áudio escolhido · Escolha a imagem');}
      else {base('limpo','');say('Áudio de '+sources[s.detail][0]+' · Imagem mantida');}
      break;
    case 'hidden':go('hidden','hideDV');break;
    case 'filters':go('filters','only4k');break;
    case 'addonPanel':go('addonPanel','textMode');break;
    case 'p2pSettings':go('p2pSettings','publicSearch');break;
    case 'publicSearch':back();showState('loading');break;
    case 'watchRetry':showState('loading',true);break;
    case 'refresh':case 'refreshList':showState('loading',setting.filter===4);break;
    case 'clearFilters':
      Object.assign(setting,{only4k:false,mp4:false,cached:false,dubbed:false,filter:0});
      if(s.layer!=='fontes')back();
      showState('ready');break;
    default:return false;
  }
  return true;
}
function sourceKey(key){
  if(s.layer!=='fontes')return false;
  if(key!=='w'&&/^[tdboesc]$/.test(key)&&setting.filter===4){setting.filter=0;s.id='src'+setting.source;}
  switch(key){
    case 'i':if(s.id.startsWith('src'))openSource(Number(s.id.slice(3)),true);break;
    case 't':return changeSourceMode('textMode');
    case 'd':return changeSourceMode('fullText');
    case 'b':return changeSourceMode('badgesBelow');
    case 'o':return changeSourceMode('byAddon');
    case 'c':return changeSourceMode('cases');
    case 's':setRoom(cycle([0,2,3,1,4,5,6],s.room));render();break;
    case 'e':showState(cycle(sourceStates,s.sourceState));break;
    case 'w':showState(setting.filter===4?cycle(watchStates,s.watch):'ready',true);break;
    default:return false;
  }
  return true;
}
