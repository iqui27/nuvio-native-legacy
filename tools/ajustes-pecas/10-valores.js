// O desenho de cada VALOR das escolhas (64x40), ao lado do nome dele na lista aberta.
// A chave e o texto em portugues; '*' vale para qualquer opcao. Tempo, tamanho, escala e
// outras medidas nao moram aqui: tem instrumento proprio (ajustes_r2_instrumento.inc).
// REGRA: placa grafite (a mesma dos menus) e UM simbolo branco no centro, sem fundo colorido.
// O que precisa de destaque usa a cor de destaque do app, e so ela: gerar.mjs troca qualquer
// outra cor. Fogem disso COR_PROPRIA (bandeira, marca, amostra de cor) e as marcas soltas.
const LV='#9B8CFF',VD='#218649',VG='#ED1C24',AZF='#1276CE',OU='#F5C518',LJ='#F0905A',PT_='#101116',CZ='#5C6270',RX='#9B54C8',TL='#00A88F';
const fu=()=>[],gi=(n,o,c)=>g(n,20,8,24,o==null?1:o,c||L);
const iC=(n,c)=>()=>[fu(c),gi(n)],i0=(n,o)=>()=>[gi(n,o)];
const cT=(s,z,c)=>T(2,20-z*.605,60,s,z,c||L,1,700,'center');
const PAST={'#218649':VE,'#ED1C24':VM,'#1276CE':AZ,'#B85A09':LJ,'#9B54C8':LV};
const tx=(s,c,z,k)=>()=>[fu(PAST[c]||c),cT(s,z||(s.length<=5?14.500:s.length<=6?12:10.500),k)];
const tf=(s,c)=>()=>[fu(PAST[c]||c),[-.35,0,.35].map(d=>T(2+d,10.500,60,s,16,L,1,700,'center'))];
const le=(s,c)=>()=>[fu(PAST[c]||c),cT(s,19)];
// Uma letra grande no centro; coreano e hindi sao desenhados, a TV pode nao ter a fonte.
const lg=(s)=>()=>[cT(s,23)];
const kor=()=>[P('M20 10H32C32 20 28 27 20 31',L,3),P('M41 8V33M41 20H47',L,3)];
const hin=()=>[P('M20 8.500H46M41 8.500V33M22 13.500C31 11 32 19.500 26 20C35 20 33 32.500 21 28.500M31 20H41',L,2.800)];
const luz=(x,y,r,c,o)=>({k:'l',x,y,r,c,o:o==null?1:o});
const tel=(c,b)=>()=>[R(0,0,64,40,0,b||'#A6ABB2',b?1:.45),R(8,5,48,30,4,c),R(13,21,20,4,2,L),R(13,28,12,3,1.500,L,.5)];
const est=(x,y,z,c)=>F(`M${x} ${y-z}L${x+z*.225} ${y-z*.309}L${x+z*.951} ${y-z*.309}L${x+z*.363} ${y+z*.118}L${x+z*.588} ${y+z*.809}L${x} ${y+z*.382}L${x-z*.588} ${y+z*.809}L${x-z*.363} ${y+z*.118}L${x-z*.951} ${y-z*.309}L${x-z*.225} ${y-z*.309}Z`,c);
const ofd=()=>[gi('ban',.5)],lgd=iC('check',VE);
const qm=(s,n,c)=>()=>[fu(c||AZ),T(2,4.500,60,s,16,L,1,700,'center'),seq(4).map(i=>R(15+i*9,28,7,4,2,L,i<n?1:.32))];
const scr=(d)=>()=>[R(9,4,46,32,4,L,.16),d];
const fr=(x,y,w,h,c,o)=>R(x,y,w,h,2,c||L,o==null?.9:o);
const bh=l=>()=>l.map((c,i)=>R(0,i*40/l.length,64,40/l.length+.3,0,c,.95)),bv=l=>()=>l.map((c,i)=>R(i*64/l.length,0,64/l.length+.3,40,0,c,.95));
const BR=L;
const rep=n=>[fu(AZ),seq(3).map(i=>R(19+i*9.500,9,7,22,2.500,L,i<n?1:.32))];
const lsv=k=>[seq(3).map(i=>R(12,6+i*10,40,8,3,i==k?MAG:L,i==k?1:.25))];
const pac=s=>[fu(LJ),cT(s,19)];
const borr=()=>[R(0,0,64,40,0,PT_),luz(12,10,34,MAG,.95),luz(52,14,34,AZ,.95),luz(32,42,30,AM,.75)];
const asp=(w,h)=>[R(32-w/2,20-h/2,w,h,2,AZ,.75),B(12,6,40,28,3,L,2,.9)];
const tecP=c=>({'Desligada':ofd,'Estatísticas ao vivo':iC('chart-column',c),'Proporção de tela':iC('proportions',c),'Mini guia de canais':iC('layout-list',c),'Faixas de áudio e legenda':iC('captions',c),'Central de controle':iC('sliders-horizontal',c)});
const tecG=c=>({'Desligada':ofd,'Favoritar canal':iC('star',c),'Aba Esportes':iC('volleyball',c),'Multiview':iC('grid-2x2',c),'Recarregar guia':iC('refresh-cw',c),'Diagnóstico da Live TV':iC('stethoscope',c)});
const som51={'Original':iC('audio-waveform',CZ),'5.1 (Dolby Digital)':()=>[fu(AZ),R(26,16,12,8,2,L),R(9,6,6,9,2,L),R(49,6,6,9,2,L),R(9,25,6,9,2,L,.6),R(49,25,6,9,2,L,.6),R(28,6,8,4,2,L),R(27,30,10,4,2,L,.6)],'Estéreo (AAC)':()=>[fu(VE),R(26,16,12,8,2,L),R(10,9,8,22,3,L),R(46,9,8,22,3,L)]};
const plx={'Interno':iC('tv-minimal-play',AZ),'Externo':iC('external-link',VE),'Perguntar sempre':iC('circle-help',AM)};
const cap=o=>[R(0,0,64,40,0,'#A6ABB2',.55),R(8,13,48,15,4,K,o),T(8,13.700,48,'Aa',11,L,1,700,'center')];
const bor={'Nenhuma':()=>[R(0,0,64,40,0,'#A6ABB2',.55),cT('Aa',19)],'Contorno':()=>[R(0,0,64,40,0,'#A6ABB2',.55),[[-1.600,0],[1.600,0],[0,-1.600],[0,1.600]].map(d=>T(2+d[0],8.500+d[1],60,'Aa',19,K,1,700,'center')),cT('Aa',19)],'Sombra':()=>[R(0,0,64,40,0,'#A6ABB2',.55),T(4.500,11,60,'Aa',19,K,.75,700,'center'),cT('Aa',19)]};
const grd=n=>[seq(4).map(j=>seq(5).map(i=>R(8+i*10,5+j*8,8,6,1.500,j<n&&(i+j)%4==1?AZ:L,j<n?((i+j)%4==1?1:.42):.1)))];
const cal=n=>[R(8,5,48,30,4,L,.14),R(8,5,48,6,3,L,.45),seq(7).map(i=>R(11+i*6.200,17,4.800,10,1.500,i<n?AZ:L,i<n?1:.25))];
const car3=y=>seq(4).map(i=>R(12+i*10.500,y,8.500,y>20?8:7,1.500,L,.5));
const tit=d=>()=>[d,seq(4).map(i=>R(9+i*12,18,10,16,2,L,.42))];
const her=h=>[R(9,4,46,h,3,MAG,.85),seq(4).map(i=>R(9+i*12,6+h,10,Math.max(3,30-h),2,L,.35))];
const trk=()=>[R(0,0,64,40,0,VG,.85),C(32,20,11,L),l2('M26.500 20.500L30.500 24.500L38 16',1,VG,2.800)],smk=()=>[R(0,0,64,40,0,PT_),cT('S',24)];
const imd=()=>[R(0,0,64,40,0,OU),cT('IMDb',15,K)],tmd=()=>[R(0,0,64,40,0,'#01B4E4',.9),cT('TMDB',14)];
const bol=r=>[C(32-r*2.150,20,r,L,.45),C(32,20,r,L),C(32+r*2.150,20,r,L,.45)];
const vid={'Ligado':()=>[R(0,0,64,40,0,PT_),luz(14,10,34,MAG,1),luz(50,30,34,AZ,1),R(12,9,40,22,6,L,.3)],'Desligado':()=>[R(12,9,40,22,6,CZ)]};
const esp=d=>seq(3).map(i=>R(12,18-d+i*d,40,3.600,1.800,L,i==1?1:.6));
const pix=n=>seq(n/2>4?4:n/2>2?3:2).map(j=>seq(n>8?7:n>4?5:3).map(i=>R(8+i*48/(n>8?7:n>4?5:3),4+j*32/(n>8?4:n>4?3:2),48/(n>8?7:n>4?5:3)-1.500,32/(n>8?4:n>4?3:2)-1.500,1,L,[.25,.5,.85,.4][(i*3+j)%4])));
const luzF=o=>[R(0,0,64,40,0,PT_),luz(44,10,40,MAG,o),R(10,22,20,4,2,L),R(10,29,12,3,1.500,L,.5)],txtB=o=>[T(2,8.500,60,'Aa',19,L,o,700,'center')];
const VALEM={
 '*':{'Automático':iC('wand-sparkles',LV),'Automática':iC('wand-sparkles',LV),'Desligado':ofd,'Desligada':ofd,'Não':ofd,'Nenhum':ofd,'Nenhuma':ofd,'Ocultar':iC('eye-off',CZ),'Mostrar':iC('eye',VE),'Ligado':lgd,
  'Igual à principal':iC('equal',CZ),'Da conta':iC('circle-user',AZ),'Todas':iC('globe',AZ),'Da interface':iC('tv',AZ),'Original':iC('film',CZ),'Original do título':iC('film',CZ),'Do add-on':iC('puzzle',VE),
  'Cancelar':iC('x',CZ),'Remover':iC('trash-2',VM),'Editar':iC('pencil-line',AZ),
  '4K':qm('4K',4,LV),'4K (experimental)':qm('4K',4,LV),'1080p':qm('1080',3),'720p':qm('720',2),'720p (leve)':qm('720',2),'480p':qm('480',1,LJ),'SD':qm('SD',1,LJ),
  'Português':lg('Ã'),'Português (Brasil)':lg('Ã'),'Português (Portugal)':lg('Ç'),'Inglês':lg('En'),'English':lg('En'),
  'Espanhol':lg('Ñ'),'Español':lg('Ñ'),'Espanhol (Espanha)':lg('Ñ'),'Espanhol (Latinoamérica)':lg('¿'),'Espanhol (América Latina)':lg('¿'),
  'Alemão':lg('ß'),'Deutsch':lg('ß'),'Árabe':lg('ع'),'العربية':lg('ع'),'Chinês':lg('文'),'中文':lg('文'),'简体中文':lg('简'),'繁體中文':lg('繁'),
  'Dinamarquês':lg('Ø'),'Dansk':lg('Ø'),'Coreano':kor,'한국어':kor,'Francês':lg('É'),'Français':lg('É'),'Grego':lg('Ω'),'Ελληνικά':lg('Ω'),
  'Hebraico':lg('א'),'Holandês':lg('ij'),'Nederlands':lg('ij'),'Hindi':hin,'Húngaro':lg('Ő'),'Magyar':lg('Ő'),
  'Indonésio':lg('Id'),'Bahasa Indonesia':lg('Id'),'Italiano':lg('È'),'Japonês':lg('あ'),'日本語':lg('あ'),'Norueguês':lg('Å'),'Norsk':lg('Å'),
  'Polonês':lg('Ł'),'Polski':lg('Ł'),'Romeno':lg('Ț'),'Română':lg('Ț'),'Russo':lg('Я'),'Русский':lg('Я'),'Sueco':lg('Ö'),'Svenska':lg('Ö'),
  'Tailandês':lg('ก'),'Tcheco':lg('Ř'),'Čeština':lg('Ř'),'Turco':lg('Ğ'),'Türkçe':lg('Ğ'),'Ucraniano':lg('Ї'),'Українська':lg('Ї'),
  'Vietnamita':lg('Ư'),'Tiếng Việt':lg('Ư'),'Finlandês':lg('Ä'),'Croata':lg('Đ'),'Sérvio':lg('Ђ'),'Srpski':lg('Ђ'),'Bósnio':lg('Ć'),'Bosanski':lg('Ć'),
  'Slovenčina':lg('Ľ'),'Slovenščina':lg('Č'),'Lietuvių':lg('Ė'),'Български':lg('Ъ'),'Català':lg('L·L')},
 FONTE_HDR:{'Preferir':iC('thumbs-up',VE),'Indiferente':iC('equal',CZ),'Evitar':iC('thumbs-down',VM)},
 FONTE_PRIORIDADE:{'Equilíbrio':iC('scale',AZ),'Qualidade máxima':iC('gem',LV),'Começar rápido':iC('zap',AM)},
 FONTE_REPOR:{'1 fonte':()=>rep(1),'2 fontes':()=>rep(2),'3 fontes':()=>rep(3)},
 FOLHA_CLASSICA:{'Nova (ilha)':scr([fr(30,7,22,26,AZ),R(33,11,14,2.400,1,K,.6),R(33,16,16,2.400,1,K,.4),R(33,21,12,2.400,1,K,.4)]),'Classica Nuvio':scr([fr(12,8,40,5),fr(12,16,40,5,L,.5),fr(12,24,40,5,L,.3)])},
 FONTE_CARGA_BRILHO:{'Padrão':iC('sun-dim',CZ),'Mais claro':iC('sun',AM)},
 FONTE_ESCOPO:{'Todas as fontes':iC('layers',AZ),'Só add-ons instalados':iC('puzzle',VE),'Só plugins ligados':iC('plug',LV)},
 FONTE_ORDEM_USO:{'Para desempatar':iC('scale',AZ),'Ordem estrita':iC('list-ordered',LV)},
 FONTE_AUTO:{'Melhor fonte':iC('trophy',AM),'Primeira da lista':()=>lsv(0)},
 FONTE_REGEX:{'Exigir':iC('lock',AM),'Preferir':iC('thumbs-up',VE)},
 FONTE_REGEX_MODELO:{'Personalizado':iC('pencil-line',CZ),'Multi-áudio (MULTI)':iC('languages',AZ),'Áudio duplo (DUAL)':iC('audio-lines',LV),'4K e Remux':qm('4K',4,LV)},
 FONTE_OCULTAR_DV:{'Ligado':iC('eye-off',VM),'Desligado':iC('eye',VE)},FONTE_OCULTAR_AUDIO:{'Ligado':iC('eye-off',VM),'Desligado':iC('eye',VE)},FONTE_OCULTAR_VIDEO:{'Ligado':iC('eye-off',VM),'Desligado':iC('eye',VE)},
 FONTE_TEXTO:{'Do Nuvio':iC('sparkles',MAG),'Logo do título':iC('clapperboard',AZ),'Do add-on completo':iC('layout-list',VE)},
 FONTE_ORDEM_ADDON:{'Por qualidade':iC('arrow-down-wide-narrow',LV)},
 SOURCE_BADGE_POSITION:{'No topo':scr([R(14,9,10,5,2,AM),R(26,9,10,5,2,AZ),fr(14,19,34,4),fr(14,27,24,3,L,.4)]),'Embaixo':scr([fr(14,9,34,4),fr(14,16,24,3,L,.4),R(14,25,10,5,2,AM),R(26,25,10,5,2,AZ)])},
 SELOS_PACOTE:{'Do Nuvio':iC('badge-check',MAG),'Pacote 1':()=>pac('1'),'Pacote 2':()=>pac('2'),'Pacote 3':()=>pac('3')},
 ESTAT_TAMANHO:{'Lembrar o último':iC('rotate-ccw-clock',CZ),'Completo':scr(fr(30,7,22,26,AZ)),'Compacto':scr(fr(32,7,20,15,AZ)),'Mínimo':scr(fr(38,7,14,6,AZ))},
 ESTAT_LADO:{'Direita':scr(fr(34,7,18,26,AZ)),'Esquerda':scr(fr(12,7,18,26,AZ))},
 PLR_FORMATO:{'Texto':()=>[T(2,13,60,'4K HDR',12,L,.8,500,'center')],'Pílula':()=>[R(7,11,50,18,9,L,.2),T(7,14,50,'4K HDR',10.500,L,1,700,'center')],'Marcas':()=>[cT('4K',19)],'Selos':()=>[R(8,10,22,20,5,L),R(34,10,22,20,5,L),T(8,14,22,'4K',10,K,1,700,'center'),T(34,14,22,'5.1',10,K,1,700,'center')]},
 PLR_FORMATO_POS:{'Embaixo do título':scr([fr(13,19,24,5),R(13,27,9,4,1.500,AM),R(24,27,9,4,1.500,AZ)]),'Original':scr([fr(13,27,24,5),R(35,8,8,4,1.500,AM),R(45,8,7,4,1.500,AZ)])},
 TELA_ABERTURA:{'Cinema':iC('popcorn',VM),'Detalhada':iC('list',AZ)},
 ABERTURA_FUNDO:{'Arte':iC('image',MAG),'Arte borrada':()=>borr()},
 ABERTURA_ESTILO:{'Centro':scr(fr(23,16,18,8,MAG)),'Canto':scr(fr(13,25,18,8,MAG))},
 SAIDA_PLAYER:{'Voltar para a home (minimizar na ilha)':iC('house',AZ),'Voltar para a página do título':iC('clapperboard',MAG)},
 PROPORCAO_PADRAO:{'Último usado':iC('rotate-ccw-clock',CZ),'Original':()=>asp(40,17),'Recortar':iC('crop',AZ),'Esticar':iC('maximize-2',LJ),'Zoom leve':()=>asp(42,24),'Zoom cinema':()=>asp(48,30),'Zoom ultra':()=>asp(56,36),'Ajustar altura':iC('unfold-vertical',AZ),'Ajustar largura':iC('unfold-horizontal',AZ)},
 TRAILER_ASPECTO:{'Original':()=>asp(40,17),'Zoom leve':()=>asp(42,24),'Zoom cinema':()=>asp(48,30),'Zoom ultra':()=>asp(56,36)},
 HDR_UI:{},
 COR_PLAYER_VERMELHA:tecP(VM),COR_PLAYER_VERDE:tecP(VE),COR_PLAYER_AMARELA:tecP(AM),COR_PLAYER_AZUL:tecP(AZ),
 COR_GUIA_VERMELHA:tecG(VM),COR_GUIA_VERDE:tecG(VE),COR_GUIA_AMARELA:tecG(AM),COR_GUIA_AZUL:tecG(AZ),
 PREVIA_PROVEDOR:{'Seekr.tv':iC('cloud',AZ),'OpenSeek (servidor próprio)':iC('server',VE),'No aparelho (teste)':iC('tv',LV)},
 DTS_AC3:som51,DV_AUDIO:som51,
 MODO_NOITE:{'Leve':iC('moon',CZ),'Forte':iC('moon',LV)},
 EXT_AUDIO_CACHE:{'Mostrar apagadas':iC('eye',CZ)},EXT_AUDIO_MODO:{'Arquivo inteiro':iC('file-video',AZ),'Só áudio':iC('file-audio',VE)},
 PLAYER_EXTERNO:plx,PLAYER_ANIME:plx,
 LEG_MOSTRAR:{'Só meus idiomas':iC('user-round-check',AZ),'Todas':iC('globe',VE)},
 LEG_ASS_PESO:{'Sempre completo':()=>[fu(LV),T(7,5,18,'A',16,L,1,700,'center'),T(23,14,18,'B',16,L,.75,700,'center'),T(39,5,18,'C',16,L,1,700,'center')],'Texto simples':()=>[fu(CZ),cT('ABC',16)]},
 LEG1_FUNDO:{'Nenhum':()=>cap(0),'Preto':()=>cap(1)},
 LEG2_FUNDO:{'Nenhum':()=>cap(0),'Escuro 25%':()=>cap(.25),'Escuro 50%':()=>cap(.5),'Escuro 75%':()=>cap(.75),'Escuro 100%':()=>cap(1)},
 LEG1_BORDA:bor,LEG2_BORDA:bor,
 LEG2_NEGRITO:{'Ligado':iC('bold',AZ),'Desligado':iC('type',CZ)},
 LEG2_POS:{'No topo':scr([R(18,8,28,4.500,2,AM),fr(16,28,32,4.500)]),'Junto da principal':scr([R(18,20,28,4.500,2,AM),fr(16,28,32,4.500)])},
 BUSCA_NUVIO:{'Primeiro':()=>lsv(0),'Por último':()=>lsv(2)},
 PROVEDORES_ESCOPO:{'Compartilhada neste aparelho':iC('users',AZ),'Separada para este perfil':iC('user-round',LV)},
 GUIA_FONTE:{'Todas as fontes':iC('layers',AZ),'Xtream':iC('radio-tower',AZ),'M3U':iC('list-music',LJ),'Stalker':iC('satellite-dish',LV),'Add-ons':iC('puzzle',VE)},
 EPG_MEMORIA:{'Pouca memória':()=>grd(1),'Grade completa':()=>grd(4)},
 EPG_PAIS:{'RO · România':bv([AZF,OU,VG]),'BR · Brasil':()=>[R(0,0,64,40,0,VD),F('M32 4L58 20L32 36L6 20Z',OU),C(32,20,8,AZF)],'PT · Portugal':()=>[R(0,0,26,40,0,VD),R(26,0,38,40,0,VG),C(26,20,7,OU)],
  'ES · España':()=>[R(0,0,64,40,0,VG),R(0,10,64,20,0,OU)],'MX · México':()=>[R(0,0,21.500,40,0,VD),R(21.500,0,21,40,0,BR),R(42.500,0,21.500,40,0,VG),C(32,20,4.500,'#B85A09')],'AR · Argentina':()=>[bh(['#8FB8FF',BR,'#8FB8FF'])(),C(32,20,4.500,OU)],
  'IT · Italia':bv([VD,BR,VG]),'FR · France':bv([AZF,BR,VG]),'DE · Deutschland':bh([PT_,VG,OU]),'UK · United Kingdom':()=>[R(0,0,64,40,0,AZF),P('M0 0L64 40M64 0L0 40',BR,6),P('M0 0L64 40M64 0L0 40',VG,2.400),P('M32 0V40M0 20H64',BR,11),P('M32 0V40M0 20H64',VG,6)],
  'TR · Türkiye':()=>[R(0,0,64,40,0,VG),C(27,20,10,BR),C(30.500,20,8,VG),est(41.500,20,4.600,BR)],'GR · Ελλάδα':()=>[seq(9).map(i=>R(0,i*4.500,64,4.600,0,i%2?BR:AZF)),R(0,0,24,22.500,0,AZF),R(9.800,0,4.500,22.500,0,BR),R(0,9,24,4.500,0,BR)],
  'HU · Magyarország':bh([VG,BR,VD]),'BG · България':bh([BR,VD,VG]),'RS · Srbija':()=>[bh([VG,AZF,BR])(),C(22,19,5.500,BR),C(22,19,4,VG)],'HR · Hrvatska':()=>[bh([VG,BR,AZF])(),R(25,11,14,14,1.500,VG),F('M25 18H39V22C39 26.500 35.500 28.500 32 29.500C28.500 28.500 25 26.500 25 22Z',VG),seq(3).map(j=>seq(3).map(i=>(i+j)%2?R(26+i*4,12+j*4.300,4,4.300,0,BR):[]))],
  'NL · Nederland':bh([VG,BR,AZF]),'AL · Shqipëri':()=>[R(0,0,64,40,0,VG),F('M32 13L33 9.500L36 7.500L39.500 9.500L36.700 11.200L36.500 14.500L45.500 10L47 14.500L44 15.500L46 19.500L42.700 20L43.500 24L38.500 22.800L36.300 26L39 29.500L35.200 29L35 33L32 31L29 33L28.800 29L25 29.500L27.700 26L25.500 22.800L20.500 24L21.300 20L18 19.500L20 15.500L17 14.500L18.500 10L27.500 14.500L27.300 11.200L24.500 9.500L28 7.500L31 9.500Z',PT_)],'CZ · Česko':()=>[bh([BR,VG])(),F('M0 0L30 20L0 40Z',AZF)],
  'SE · Sverige':()=>[R(0,0,64,40,0,AZF),R(18,0,8,40,0,OU),R(0,16,64,8,0,OU)],'CL · Chile':()=>[bh([BR,VG])(),R(0,0,22,20,0,AZF),est(11,10.500,5.500,BR)],'CO · Colombia':()=>[R(0,0,64,20,0,OU),R(0,20,64,10,0,AZF),R(0,30,64,10,0,VG)],'PE · Perú':bv([VG,BR,VG])},
 GUIA_PREVIA_DESTACAR:{'Ao destacar':iC('mouse-pointer',AZ),'Ao selecionar':iC('mouse-pointer-click',VE)},
 GUIA_ORDEM:{'Categoria':iC('folders',AM),'Conta':iC('circle-user',AZ)},
 GUIA_DIAS:{'Um dia':()=>cal(1),'Três dias':()=>cal(3),'7 dias':()=>cal(7)},
 TELA_INICIAL:{'Home':iC('house',AZ),'Guia ao vivo':iC('list-video',LV)},
 LIVETV_FORMATO:{'HLS (.m3u8)':le('HLS',AZF),'TS (.ts)':le('TS',TL)},
 LIVETV_MODO:{'A (padrão)':le('A',AZF),'B (sem seleção de faixa)':le('B',TL),'C (payload de live)':le('C',RX)},
 HOME_LAYOUT:{'Moderna':scr([fr(9,4,46,18,MAG,.75),car3(25)]),'Padrão':scr(seq(3).map(j=>seq(4).map(i=>R(12.500+i*10,7+j*9.300,8.500,7.500,1.500,L,.5)))),'Dinâmica':scr([fr(9,4,46,32,LV,.75),R(14,22,20,4,2,L),R(14,29,10,3.500,1.700,L,.6)])},
 FUNDO_DIN:{'Cinza':tel(CZ,PT_),'Cor':tel(AZF),'Imersivo':()=>[borr(),R(13,21,20,4,2,L),R(13,28,12,3,1.500,L,.5)],'Cinza escuro':tel('#26272E'),'Brilho':()=>[R(0,0,64,40,0,PT_),luz(42,34,32,MAG,.8),R(13,21,20,4,2,L),R(13,28,12,3,1.500,L,.5)]},
 HERO_TAMANHO:{'Normal':()=>her(13),'Grande':()=>her(20),'Muito grande':()=>her(28)},
 HERO_SINOPSE_TAM:{'Normal':()=>[cT('Aa',14)],'Grande':()=>[cT('Aa',24)]},
 HERO_TRANSICAO:{'Deslizar':()=>[fr(4,8,18,24,L,.3),fr(42,8,18,24,L,.95),l2('M26 20H38M34 16L38 20L34 24',1,L,2.200)],'Esmaecer':()=>[fr(12,8,26,24,L,.35),fr(26,8,26,24,L,.6)]},
 TITULO_FIL:{'Clássico':tit(R(9,8,22,4,2,L)),'Ilha':tit([R(9,5,26,9,4.500,L),R(14,8.300,14,2.400,1,K)]),'Editorial':tit(R(9,5,40,8,2,L)),'Acento':tit([R(9,5.500,3,9,1.500,MAG),R(15,8,22,4,2,L)])},
 PALCO_FUNDO:{'Cortina':iC('drama',VM),'Como está':iC('equal',CZ),'Só arte':iC('image',MAG),'Preto':tel(K),'Aura':()=>[R(0,0,64,40,0,PT_),luz(32,20,30,LV,1),C(32,20,5,L)],'Tríptico':()=>[fr(6,6,15,28,AZ),fr(24.500,6,15,28,L,.55),fr(43,6,15,28,L,.28)],'Monumento':()=>[fu(AM),F('M32 7L44 14.500H20Z',L),seq(3).map(i=>R(23+i*7,17,4,11,1,L)),R(20,30,24,3.500,1,L)]},
 ABAS_ESTILO:{'Chips':()=>[R(6,15,18,10,5,L),R(27,15,13,10,5,L,.3),R(43,15,15,10,5,L,.3)],'Menu suspenso':()=>[R(12,6,40,9,3,L),R(12,18,40,16,3,L,.25),l2('M44 9.500L46.500 12L49 9.500',1,K,1.500)],'Barra central':()=>[R(12,14,40,12,6,L,.25),R(15,16.500,14,7,3.500,L)],'Páginas':()=>[fr(14,6,36,20,L,.35),C(25,32,2.200,L,.4),C(32,32,2.800,L),C(39,32,2.200,L,.4)],'Menu no topo':scr([R(13,7,12,4,2,L),R(28,7,9,4,2,L,.4),R(40,7,11,4,2,L,.4),fr(13,15,38,17,L,.2)])},
 AMIGOS_ESTILO:{'Em alta entre amigos':iC('flame',LJ),'Diário por dia':iC('calendar-days',AZ),'Diário por amigo':iC('users-round',LV)},
 NOTAS_HOME:{'Mostrar':iC('star',AM),'Ocultar':iC('star-off',CZ)},
 SELO_VISTO:{'Ícone':()=>[fr(20,4,24,32,L,.25),C(41,9,7,VE),l2('M38 9.200L40.400 11.500L44.200 7',1,K,1.800)],'Escrito':()=>[fr(14,4,36,32,L,.25),R(14,26,36,10,2,VE),R(21,29.500,22,3,1.500,K,.7)]},
 COLECAO_EXIBICAO:{'Grade':()=>grd(4),'Linha do tempo':()=>[l2('M6 20H58',.4),C(14,20,4,L),C(32,20,5,MAG),C(50,20,4,L,.6)],'Ranking':()=>[pt(9,18,14,16,.6),R(25,8,14,26,2.500,AM),pt(41,23,14,11,.4)],'Saga':()=>[seq(4).map(i=>fr(8+i*13,8+i*2,11,18,i?L:MAG,1-i*.2)),l2('M9 36H54',.5)],'Décadas':iC('calendar-range',LJ),'Mural':()=>[fr(7,5,22,30,MAG),fr(32,5,25,13,L,.8),fr(32,21,11,14,L,.5),fr(46,21,11,14,L,.3)],'Vitrine':()=>[fr(6,11,11,18,L,.3),fr(20,5,24,30,MAG),fr(47,11,11,18,L,.3)],'Fluxo de capas':()=>[fr(5,10,9,20,L,.25),fr(12,8,10,24,L,.45),fr(20,4,24,32,AZ),fr(42,8,10,24,L,.45),fr(50,10,9,20,L,.25)]},
 CW_OK:{'Retomar':iC('play',VE),'Abrir página':iC('clapperboard',AZ)},
 CW_ESTILO:{'Card':()=>[fr(8,7,28,18,AZ),R(8,29,28,3,1.500,L,.3),R(8,29,16,3,1.500,MAG),fr(41,7,17,18,L,.25)],'Largo':()=>[fr(6,10,52,20,L,.2),fr(6,10,22,20,AZ),R(32,15,20,3,1.500,L),R(32,22,14,3,1.500,MAG)],'Pôster':()=>[fr(10,4,20,28,AZ),R(10,34,20,2.600,1.300,MAG),fr(34,4,20,28,L,.25)]},
 CW_ORDEM:{'Padrão':iC('rotate-ccw-clock',AZ),'Estilo streaming':iC('clapperboard',VM),'Separar futuros':iC('calendar-clock',LV)},
 CW_FONTE:{'Todas as fontes':iC('layers',AZ),'Conta Nuvio':iC('cloud',MAG),'Trakt':trk,'Simkl':smk},
 MENU_TOPO:{'Na lateral':scr([fr(11,6,7,28),fr(21,8,31,24,L,.2)]),'No topo':scr([fr(15,7,34,5),fr(12,15,40,18,L,.2)])},
 RAIL:{'Recolhida':scr([fr(11,6,6,28),fr(20,8,32,24,L,.2)]),'Fixa':scr([fr(11,6,17,28),fr(31,8,21,24,L,.2)])},
 MIC_BUSCA:{'Ligado':iC('mic',VE),'Desligado':iC('mic-off',CZ)},
 PS_FUNDO:{'Filmes':iC('film',MAG),'Listras':()=>[seq(6).map(i=>R(i*11,0,6,40,0,L,i%2?.4:.16))],'Arte do perfil':iC('user-round',TL),'Luz':iC('lightbulb',AM),'Projetor':iC('spotlight',LV)},
 PS_TAMANHO:{'Pequeno':()=>bol(4.500),'Médio':()=>bol(6.500),'Grande':()=>bol(9)},
 EP_TAMANHO:{'Pequeno':()=>[fr(22,14,20,12,AZ)],'Médio':()=>[fr(16,10,32,20,AZ)],'Grande':()=>[fr(9,5,46,30,AZ)]},
 ARTE_TOM:{'Vívido':()=>[C(13.500,20,8,MAG),C(32,20,8,AZ),C(50.500,20,8,AM)],'Claro':()=>[C(13.500,20,8,'#F1BDAB'),C(32,20,8,'#8FB8FF'),C(50.500,20,8,'#B8D995')]},
 FUNDO:{'Arte':iC('image',MAG),'Arte borrada':()=>borr(),'Frost':()=>[R(0,0,64,40,0,PT_),luz(10,6,46,'#8FB8FF',.9),R(13,8,38,24,6,L,.24)]},
 VIDRO:vid,VIDRO_FOSCO:vid,
 FOCO_ESTILO:{'Claro':()=>[R(9,11,46,18,6,L),R(16,18,24,4,2,K)],'Discreto':()=>[R(18,6,28,4,2,L,.32),R(11,16.500,42,7,3.500,L),R(18,30,28,4,2,L,.32)]},
 SUAVIZAR_DEGRADES:{'Forte':()=>[[luz(64,20,74,AZ,1)]],'Desligado':()=>[seq(4).map(i=>R(i*16,0,16.200,40,0,AZ,.1+i*.25))]},
 VIDRO_QUALIDADE:{'Desempenho':iC('gauge',VE),'Alta':iC('gem',LV)},
 DET_ESPACO:{'Compacto':()=>esp(6),'Normal':()=>esp(9),'Confortável':()=>esp(12)},
 LAYOUT_AJUSTES:{'Painel':()=>[fr(6,6,9,28,L,.4),fr(18,6,17,28),fr(38,6,20,28,AZ)],'Lista':()=>lsv(1)},
 RELOGIO_12H:{'24 horas':()=>[cT('21:20',16)],'12 horas (AM/PM)':()=>[T(2,5,60,'9:20',16,L,1,700,'center'),T(2,25,60,'PM',9,AZ,1,700,'center')]},
 RELOGIO_PESO:{'Normal':()=>[T(2,10.320,60,'21:20',16,L,1,500,'center')],'Negrito':()=>[cT('21:20',16)]},
 ANIM:{'Completas':()=>[fu(MAG),C(16,20,8,L,.18),C(26,20,8,L,.38),C(42,20,8,L)],'Reduzidas':()=>[fu(CZ),C(32,20,9,L)]},
 PAGINA_ESTILO:{'Fluxo':()=>[fr(9,5,18,4),fr(9,12,46,2,L,.65),fr(9,17,36,2,L,.65),seq(4).map(i=>C(14+i*12,29,5,L,i?.65:1))],'Abas':()=>[R(8,8,14,6,3,L),R(25,8,14,6,3,L,.3),R(42,8,14,6,3,L,.3),fr(8,18,48,16,L,.25)],'Palco':()=>[fr(8,5,48,22,MAG,.8),fr(18,31,28,4)],'Vitrine':()=>[fr(6,11,11,18,L,.3),fr(20,5,24,30,AZ),fr(47,11,11,18,L,.3)]},
 DET_PROG_TRILHA:{'Barras':()=>[seq(3).map(i=>[R(10,9+i*9,44,4,2,L,.25),R(10,9+i*9,[44,30,12][i],4,2,MAG)])],'Trilha':()=>[l2('M8 20H56',.35),seq(5).map(i=>C(10+i*11,20,3.800,i<3?MAG:L,i<3?1:.4))]},
 ABERTURA:{'Padrão':iC('sparkles',MAG),'Só esmaece':iC('blend',AZ),'Direto':iC('zap',AM)},
 DESCANSO_ESTILO:{'Vitrine':iC('images',MAG),'Relógio':iC('clock',AZ),'Só escurecer':iC('moon',CZ)},
 DESCANSO_FONTE:{'Escolhas do Sense':iC('sparkles',MAG),'Catálogo':iC('library',AZ),'Minha lista e Continuar':iC('bookmark',MAG)},
 INTERFACE_MODO:{'TV':iC('tv',AZ),'Mobile':iC('smartphone',VE)},TECLADO_ANDROID:{'Do app':iC('keyboard',AZ),'Do Android':iC('bot',VE)},
 DET_TOPO:{'Versão pronta':iC('sparkles',MAG),'Pessoal':iC('user-round',AZ),'As duas':iC('layers',LV)},
 NT_EP:{'Como na linha do título':iC('equal',CZ),'IMDb':imd,'TMDB':tmd,'IMDb + TMDB':()=>[R(0,0,64,20,0,OU),R(0,20,64,20,0,'#01B4E4'),T(2,3.500,60,'IMDb',11,K,1,700,'center'),T(2,23.500,60,'TMDB',11,L,1,700,'center')]},
 HERO_FUNDO:{'Catálogo / Cinemeta':iC('library',AZ),'IMDb / Metahub':imd,'TMDB':tmd,'Trakt':trk,'Apple TV':iC('tv-minimal-play',CZ),'fanart.tv':iC('palette',TL),'Anime (Kitsu / AniList)':iC('cherry',MAG)},
 POSTER_PROV:{'SpatialPosters':iC('layers',AZ),'RPDB':iC('star',AM),'Posters+':iC('plus',VE),'Modelo próprio':iC('link',LV)},
 FOCO_TRAILER:{'Tela cheia':iC('maximize',MAG),'No card':()=>[fr(6,11,11,18,L,.25),fr(20,6,30,28,AZ),F('M31 14L41 20L31 26Z',L),fr(53,11,8,18,L,.25)]},
 TRAILER_QUAL:{'Máxima':qm('4K+',4,LV)},
 TRAILER_FONTE:{'Apple TV':iC('tv-minimal-play',CZ),'IMDb':imd,'Trailerio':iC('clapperboard',MAG)},
 SALVOS_DEST:{'Lista do Nuvio':iC('bookmark',MAG),'Watchlist do Trakt':trk,'Plan to Watch do Simkl':smk},
 CARTAO_ACAB:{'Padrão':()=>[fr(21,5,22,30,L,.6)],'Cristal':()=>[fr(21,5,22,30,L,.3),B(21,5,22,30,3,L,2)],'Projeção':()=>[fr(12,31,40,6,MAG),fr(21,3,22,27,L,.3),B(21,3,22,27,3,L,2)]},
 LUZ_FUNDO:{'Mínimo':()=>luzF(.18),'Mais suave':()=>luzF(.42),'Normal':()=>luzF(.7),'Forte':()=>luzF(1)},
 TEXTO_BRILHO:{'Mais suave':()=>txtB(.4),'Normal':()=>txtB(.62),'Mais claro':()=>txtB(.82),'Máximo':()=>txtB(1)},
 GPU_EFEITOS:{'Completos':iC('sparkles',MAG),'Leves':iC('feather',AZ),'Mínimos':iC('gauge',VE)},
 AMPLIAR_UI:{'Pela TV':iC('tv',AZ),'Pelo app (4K)':iC('scaling',LV)},
 AMPLIACAO_ALGO:{'SGSR':iC('zoom-in',AZ),'SGSR nítido':iC('sparkle',AZ),'FSR 1 (EASU+RCAS)':iC('cpu',VM),'Lanczos':iC('waves',TL),'Bilinear':iC('grid-2x2',CZ)},
 QUALIDADE_IMG:{'Baixa':()=>pix(4),'Padrão':()=>pix(8),'Alta':()=>pix(16)},
 GRAV_LUGAR:{'Pendrive, se houver':iC('usb',VE),'Esta TV':iC('tv',AZ)},
 COPIA_AJUSTES:{'No pendrive':iC('usb',VE),'Não copiar':iC('ban',L)},
 P2P_DESTINO:{'Interno':iC('hard-drive',AZ),'Pendrive USB':iC('usb',VE)},
 MEDIDOR:{'Mínimo':scr(fr(40,7,12,5,VE)),'Menor':scr(fr(33,7,19,10,VE)),'Grande':scr(fr(26,7,26,18,VE))},
 FAROL_AVISOS:{'Só quando eu abrir':iC('bell-off',CZ),'Ligado':iC('bell-ring',AM)},
 SENSE_SEGURAR_ILHA:{'Nuvio Sense (falar)':iC('mic',LV),'Central de controle':iC('sliders-horizontal',AZ)},
 SENSE_BYOK_PROVEDOR:{'Servidor Nuvio':iC('cloud',MAG),'Gemini':iC('sparkle',AZ),'OpenAI':iC('hexagon',VE),'Claude':iC('sun-medium',LJ),'Groq':iC('zap',VM)},
 PLR_BOTOES_LADO:{'Direita':scr([fr(13,18,38,2),seq(3).map(i=>C(37+i*6,26,2.4,i?L:MAG))]),
                  'Esquerda':scr([fr(13,18,38,2),seq(3).map(i=>C(15+i*6,26,2.4,i==2?MAG:L))])},
 PLR_INFO_POS:{'Ao lado':scr([fr(13,18,38,2),fr(15,24,15,4,MAG),seq(3).map(i=>C(37+i*6,26,2.4,L))]),
               'Acima':scr([fr(13,18,38,2),fr(35,11,15,4,MAG),seq(3).map(i=>C(37+i*6,26,2.4,L))])},
 OUTRO_CORTE:{'Perguntar':iC('circle-help',AM),'Manual':iC('hand',CZ)},
BUSCA_CELULAR:{'Perguntar':iC('circle-help',AM),'Sempre':iC('smartphone',VE),'Nunca':iC('ban',CZ)},
 // A Automática já usa a varinha de '*'. As demais seguem a prévia pvCartoes.
 CARTAO_FORMA:{
   'Pôsteres':()=>seq(3).map(i=>fr(5+i*19,8,16,24,L,i==1?1:.5)),
   'Rico':()=>seq(2).map(i=>[fr(12+i*22,8,18,14,L,i ? .5 : 1),
                              R(12+i*22,24,11,3,1.5,L,i ? .5 : 1),R(12+i*22,30,16,2,1,L,i ? .5 : .75)]),
   'Pôster grande':()=>[fr(20,4,24,32,L,1),R(23,18,12,4,2,K,.9),R(23,25,18,2,1,K,.8),R(23,29,14,2,1,K,.8)],
   'Paisagem média':()=>[fr(6,13.25,24,13.5,L,1),fr(34,13.25,24,13.5,L,.5)],
   'Faixa com título':()=>[fr(8,6.5,48,27,L,.9),R(12,25,28,4,2,K,.9)],
   'Destaque 4:3':()=>[fr(14,6.5,36,27,L,.9),C(41,13,2.5,K,.8),F('M18 30L28 17L35 25L39 21L46 30Z',K,.8)],
   'Palco':()=>[fr(5,14,8,12,L,.5),fr(16,11,32,18,L,1),fr(51,14,8,12,L,.5)],
 },
};
// Aqui a cor e a informacao: fica como esta.
const COR_PROPRIA='EPG_PAIS FUNDO_DIN ARTE_TOM FUNDO VIDRO VIDRO_FOSCO SUAVIZAR_DEGRADES NT_EP HERO_FUNDO TRAILER_FONTE CW_FONTE SALVOS_DEST'.split(' ');
