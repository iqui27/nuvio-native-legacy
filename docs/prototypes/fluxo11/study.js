'use strict';
// Mapa navegável do Fluxo 11. As entradas abrem as mesmas folhas que os botões do player.
const motionNames={auto:'Automática',cresce:'Cresce',desdobra:'Desdobra',roda:'Roda'};
const movementOptions=[
  ['lista','Lista de legendas','aj_languages'],
  ['escolha','Qualidade máxima','aj_monitor'],
  ['regua','Velocidade','aj_fast-forward']
];
const studies=[
  ['Folhas',[
    ['opcoes','Opções','Proporção, resumo e cenas','pl_revela-sliders'],
    ['legendas','Legendas','Sincronia e segunda legenda','pl_captions'],
    ['audio','Áudio','Faixa e outra versão','pl_audio-lines'],
    ['estilo','Estilo da legenda','Amostra sobre o vídeo','aj_type'],
    ['fontes','Fontes','Lista e filtros','pl_layers'],
    ['episodios','Episódios','Duas temporadas','pl_list-video'],
    ['mais','Mais controles','Imagem, som e atalhos','aj_settings-2'],
    ['elenco','Neste episódio','Elenco e personagens','pl_users'],
    ['resumo','O que eu perdi?','Resumo até a cena atual','aj_rewind'],
    ['marcas','Cenas marcadas','Rever, enviar ou remover','pl_bookmark'],
    ['info','Reprodução','Taxa, reserva e formatos','aj_activity'],
    ['avaliar','Como foi?','Avaliar nos créditos','aj_star']
  ]],
  ['Legendas',[
    ['versoes','Idiomas','Variações e SDH','aj_languages'],['sincronia','Sincronia','Automática e manual','aj_audio-waveform'],
    ['segunda','Segunda legenda','Dois idiomas','pl_captions'],['todas','Todas as legendas','14 faixas de exemplo','pl_list'],
    ['procurar','Busca online','Idioma e compatibilidade','aj_search'],['buscaVazia','Busca sem resultado','Mudar idioma','aj_search-x'],
    ['buscaErro','Erro de busca','Tentar novamente','aj_refresh-cw'],['estilo','Estilo','Todos os controles','aj_type'],
    ['tamanho','Tamanho','50% a 300%','aj_expand'],['tipo','Fonte','Amostras de tipografia','aj_type'],
    ['cor','Cor','Tons e predefinições','aj_palette'],['posicao','Posição','Oito alturas','aj_arrow-up-down']
  ]],
  ['Som e imagem',[
    ['faixas','Faixas de áudio','Som do vídeo','aj_headphones'],['outra','Outra versão','Trocar apenas o áudio','aj_audio-lines'],
    ['atraso','Atraso do áudio','Ajuste fino','aj_clock'],['regua','Velocidade','Horário de término','aj_fast-forward'],
    ['noite','Modo noite','LG e Samsung','aj_moon'],['volume','Volume','Android TV e reforço','aj_volume-2'],
    ['proporcao','Proporção','Imagem na Ilha','aj_expand'],['qualidade','Qualidade máxima','Automática, 4K, HD','aj_monitor'],
    ['atalhosCor','Teclas coloridas','Personalizar o controle','aj_keyboard'],['desligados','Recursos desligados','Dolby e trailer','aj_power'],
    ['ajustes','Botões do player','Lado, foco e movimento','aj_sliders-horizontal'],['timer','Temporizador','15 a 60 minutos','aj_timer']
  ]],
  ['Fontes',[
    ['fontes','Lista de fontes','OK toca · Segure para mais','pl_layers'],['detalhes','Esta fonte','Ações da versão','aj_ellipsis'],
    ['arquivos','Arquivos','Episódios, especiais e extras','aj_folder-open'],['copias','Cópias','Mesma versão, outro arquivo','aj_copy'],
    ['porque','Por que esta fonte?','Conexão e compatibilidade','aj_circle-help'],['ocultas','Fontes ocultas','Compatibilidade e Farol','aj_eye-off'],
    ['onde','Onde assistir','Serviços de exemplo','aj_external-link'],['painel','AIOStreams','Ordem e apresentação','aj_sliders-horizontal'],
    ['addon','Texto do add-on','Resumido ou completo','aj_text'],['logo','Logo do título','Identidade na linha','aj_image'],
    ['ordem','Ordem do add-on','Agrupar por provedor','aj_list-ordered'],['casos','Estados da linha','Avisos, cache e áudio','aj_list-checks']
  ]],
  ['Estados',[
    ['carregando','Buscando fontes','Espera e retorno','aj_search'],['chegando','Chegando mais','Atualização parcial','aj_refresh-cw'],
    ['vazio','Filtro vazio','Limpar filtros','aj_list-filter'],['erro','Erro de fonte','Tentar novamente','aj_circle-alert'],
    ['p2p','Somente P2P','Ajustes de disponibilidade','aj_radio'],['cache','Em cache','Filtro ativo','aj_cloud-check'],
    ['ondeBusca','Onde assistir','Consultando serviços','aj_search'],['ondeErro','Onde assistir','Serviço indisponível','aj_circle-alert'],
    ['ondeVazio','Onde assistir','Sem oferta na região','aj_search-x'],['antes','Antes de tocar','Sem fonte em uso','aj_circle-play'],
    ['farol','Farol','Duas fontes ocultas','aj_shield'],['semCenas','Sem marcações','Opções em estado vazio','aj_bookmark-x']
  ]],
  ['Sala',[
    ['sala','Assistir juntos','Escolher o cenário','pl_users'],['sala1','Só você','Sala aberta','aj_user-round'],
    ['sala3','Três TVs','Reprodução em grupo','aj_tv'],['sala5','Cinco TVs','Uma pessoa ausente','aj_tv'],
    ['anfitriao','Anfitrião','Escolher a primeira fonte','aj_circle-play'],['convidado','Convidado','Aguardar a escolha','aj_clock'],
    ['semFonte','Uma TV sem fonte','Restabelecer a sessão','aj_refresh-cw'],['caiu','Rafa desconectou','Começar sem Rafa','aj_cloud-off'],
    ['convidar','Convidar','Contatos simulados','aj_user-plus'],['reagir','Reagir','Mensagens rápidas','aj_smile'],
    ['antes1','Só você','Antes de tocar','aj_user-round'],['antes5','Cinco TVs','Antes de tocar','aj_tv']
  ]],
  ['Momentos',[
    ['retomar','Retomar','Ponto salvo ou início','pl_play-f'],['sono','Pegou no sono?','Última ação do controle','aj_moon'],
    ['mini','Minimizado','Retomar pela Ilha','aj_picture-in-picture'],['dolby','Dolby Vision','Preparar imagem ou HDR10','aj_monitor'],
    ['inicio','Pular abertura','Capítulos e retorno','pl_skip-forward'],['pausa','Pausa','Ambiente, Sense e elenco','aj_pause'],
    ['creditos','A seguir','Contagem e créditos','pl_list-end'],['enviar','Enviar cena','Compartilhamento local','aj_send'],
    ['elencoTodo','Elenco completo','Participações e perfil','pl_users'],['rapida','Troca silenciosa','650 ms','aj_refresh-cw'],
    ['retomando','Retomada na Ilha','Aviso após 900 ms','aj_clock'],['falhou','Tentativas esgotadas','Tentar, escolher ou Sense','aj_sparkles']
  ]],
  ['Movimento',Object.entries(motionNames).flatMap(([key,name])=>
    movementOptions.map(([test,detail,icon])=>[key+'-'+test,name,detail,icon]))]
];
const studyShortcuts=['marcas','opcoes','legendas','audio','estilo','fontes','episodios','mais','elenco','resumo'];
const entryKeys=['1','2','3','4','5','6','7','8','9','0','−','H'];
const hasExample=name=>studies.some(([,rows])=>rows.some(([view])=>view===name));
function studyIndex(){
  const group=studies[s.indexTab];
  return tabs('group',studies.map(g=>g[0]),s.indexTab)+
    `<div class="studyGrid gridRow" data-cols="3">${group[1].map(([,title,detail,icon],k)=>item('example'+k,
      i(icon,36)+`<span class="copy"><strong>${title}</strong><small>${detail}</small></span>${s.indexTab===0?`<kbd>${entryKeys[k]}</kbd>`:chevron}`,'studyEntry')).join('')}</div>`+
    `<div class="studyHelp"><span>Setas para navegar · OK abre · Voltar retorna</span><span>V · Índice　 G · ${pref.solid?'Sólido':'Vidro'}　 M · ${pref.reduced?'Movimento reduzido':'Movimento normal'}</span></div>`;
}
function launchExample(k){
  const index=s.indexTab,view=studies[index][1][k][0];
  scenario(view);
  s.indexTab=index;
  s.back=[{layer:'menus',id:'example'+k}];
  s.indexTarget=k;
}
function returnToIndex(){
  const {indexTab,indexTarget}=s;
  s=initial();
  s.indexTab=indexTab;
  s.indexTarget=indexTarget;
  base('atalhos','legendas');go('menus','example'+(indexTarget??0));
}
function menuIndex(){
  if(s.layer==='menus')return back();
  if(s.indexTarget!==undefined||s.failure||s.sourceError)return returnToIndex();
  go('menus','example0');
}
function sampleView(view){
  const open=(layer,id)=>{base('atalhos','opcoes');go(layer,id);};
  const follow=(main,...actions)=>{
    openQuick(main);
    for(const id of actions){s.id=id;activate(id);}
  };
  const sample=/^(auto|cresce|desdobra|roda)-(lista|escolha|regua)$/.exec(view);
  if(sample){
    s.studyMotion=sample[1];
    if(sample[2]==='lista')follow('legendas','allSubs');
    else if(sample[2]==='escolha')follow('opcoes','more','quality');
    else follow('audio','speed');
    return true;
  }
  const fixture={carregando:'loading',chegando:'more',vazio:'empty',erro:'error',p2p:'p2p'};
  const watch={onde:'ready',ondeBusca:'loading',ondeVazio:'empty',ondeErro:'error'};
  const roomViews=['','sala1','sala3','sala5','anfitriao','convidado','semFonte','caiu','antes1','antes5'];
  if(Object.hasOwn(fixture,view)||Object.hasOwn(watch,view)){
    openQuick('fontes');
    if(view==='vazio')setting.mp4=true;
    showState(fixture[view]||watch[view],Object.hasOwn(watch,view));
    return true;
  }
  if(roomViews.includes(view)&&view){
    setRoom(roomViews.indexOf(view));
    openQuick(view==='caiu'?'opcoes':'fontes');
    if(view==='caiu')choose('without');
    return true;
  }
  if(['detalhes','arquivos','copias','porque'].includes(view)){
    openQuick('fontes');choose(view==='porque'?'src1':'src0');
    openSource(view==='porque'?1:0,view==='porque');
    if(view==='arquivos'||view==='copias'){s.id=view==='arquivos'?'files':'copies';activate();}
    return true;
  }
  switch(view){
    case 'movimento':case 'menus':
      if(view==='movimento')s.indexTab=studies.length-1;
      base('atalhos','legendas');go('menus','example0');break;
    case 'sincronia':follow('legendas','sync');break;
    case 'segunda':follow('legendas','second');break;
    case 'todas':follow('legendas','allSubs');break;
    case 'procurar':case 'buscaVazia':case 'buscaErro':
      openQuick('legendas');s.id='searchSubs';s.search=({buscaVazia:'empty',buscaErro:'error'})[view]||'ready';
      go('searchSubs',s.search==='ready'?'result0':'repeatSearch');break;
    case 'tamanho':case 'tipo':case 'cor':case 'posicao':
      follow('legendas','style',({tamanho:'size',tipo:'font',cor:'color',posicao:'position'})[view]);break;
    case 'outra':follow('audio','audioSources');break;
    case 'volume':setting.android=true;follow('audio','volume');break;
    case 'noite':setting.android=false;setting.night=Math.min(1,setting.night);follow('audio','night');break;
    case 'atraso':follow('audio','audioDelay');break;
    case 'qualidade':follow('opcoes','more','quality');break;
    case 'atalhosCor':follow('opcoes','more','shortcuts');break;
    case 'timer':follow('opcoes','more','timer');break;
    case 'desligados':Object.assign(setting,{dv:false,atmos:false,trailer:false,quality:2});follow('opcoes','more');break;
    case 'ocultas':follow('fontes','hidden');break;
    case 'painel':follow('fontes','addonPanel');break;
    case 'farol':case 'ordem':case 'casos':case 'cache':case 'antes':case 'logo':case 'addon':
      s.farol=view==='farol';s.cases=view==='casos';s.before=view==='antes';if(s.before)s.playing=false;
      Object.assign(setting,{sourceText:view==='logo'?2:view==='addon'?1:0,byAddon:view==='ordem',cached:view==='cache'});
      openQuick('fontes');break;
    case 'sala':setRoom(2);open('room','roomMode2');break;
    case 'convidar':case 'reagir':setRoom(2);follow('opcoes',view==='convidar'?'invite':'react');break;
    case 'resumo':follow('opcoes','lost');break;
    case 'info':follow('opcoes','info');break;
    case 'elencoTodo':follow('opcoes','cast','fullCast');break;
    case 'semCenas':s.marked=[];openQuick('opcoes');break;
    case 'enviar':case 'marcas':
      s.marked=[771,408,135];follow('opcoes','marks');
      if(view==='enviar'){s.sceneAction=1;sceneCommand(0,1);}
      break;
    case 'avaliar':
      s.t=s.duration-27;base('creditos','rate');go('rate','vote0');break;
    case 'mini':s.playing=false;open('mini','resume');break;
    case 'sono':s.playing=false;open('sleep','rewindPoint');break;
    case 'dolby':s.playing=false;s.dolbyEnd=clock()+4200;open('dolby','hdr');break;
    default:return false;
  }
  return true;
}
function studyKey(key){
  if(key==='v'){menuIndex();return true;}
  if(key==='k'&&s.studyMotion&&s.layer!=='menus'){
    s.studyMotion=cycle(Object.keys(motionNames),s.studyMotion);
    render();transitionSheet(true,0);
    say(motionNames[s.studyMotion]+(pref.reduced?' · Movimento reduzido':''));
    return true;
  }
  if(key==='q'){pref.discreet=!pref.discreet;render();say(pref.discreet?'Foco discreto':'Foco claro');return true;}
  if(key==='s'&&s.layer==='opcoes'){setRoom(cycle([0,2,7],s.room));render();return true;}
  if(key==='a'&&(s.layer==='audio'||params.has('estudo'))){
    if(s.layer!=='audio')scenario('audio');
    setting.android=!setting.android;setting.night=Math.min(setting.night,nightSettings().length-1);render();say(setting.android?'Android TV':'LG e Samsung');return true;
  }
  if(/^f[1-4]$/.test(key)){runShortcut(Number(key[1])-1);return true;}
  if((params.get('estudo')==='fontes'||params.get('estudo')==='folhas')&&/^[tdboewsc]$/.test(key)&&s.layer!=='fontes')scenario('fontes');
  if(sourceKey(key))return true;
  const study=params.get('estudo');
  if(study==='momentos'||study==='folhas'||study==='fontes'){
    const view=({r:'retomar',z:'sono',x:'falhou',j:'mini',n:'creditos',y:'dolby',p:'inicio',l:'capitulos'})[key];
    if(view){scenario(view);return true;}
  }
  if(s.layer==='menus'||study==='folhas'||study==='fontes'||study==='momentos'){
    const view=/^[0-9]$/.test(key)?studyShortcuts[Number(key)]:key==='-'?'info':key==='h'?'avaliar':'';
    if(view){
      if(s.layer==='menus'){s.indexTab=0;launchExample(studies[0][1].findIndex(e=>e[0]===view));}
      else scenario(view);
      return true;
    }
  }
  return false;
}
