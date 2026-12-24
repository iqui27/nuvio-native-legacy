// O desenho de cada VALOR das escolhas (64x40), ao lado do nome dele na lista aberta.
// A chave e o texto em portugues; '*' vale para qualquer opcao. Tempo, tamanho, escala e
// outras medidas nao moram aqui: tem instrumento proprio (ajustes_r2_instrumento.inc).
const LV='#9B8CFF',VD='#218649',VG='#ED1C24',AZF='#1276CE',OU='#F5C518',LJ='#F0905A',PT_='#101116',CZ='#5C6270',RX='#9B54C8',TL='#00A88F';
const fu=(c,o)=>R(0,0,64,40,0,c,o==null?.62:o),gi=(n,o,c)=>g(n,19,7,26,o==null?1:o,c||L);
const iC=(n,c)=>()=>[fu(c),gi(n)],i0=(n,o)=>()=>[gi(n,o)];
const cT=(s,z,c)=>T(2,20-z*.605,60,s,z,c||L,1,700,'center');
const tx=(s,c,z,k)=>()=>[fu(c,.8),cT(s,z||(s.length<=3?17:s.length<=4?15:s.length<=5?13:10.500),k)];
const ofd=()=>[gi('ban',.5)],lgd=()=>[fu(VE),C(32,20,11,VE),l2('M26.500 20.500L30.500 24.500L38 16',1,K,2.800)];
const qm=(s,n,c)=>()=>[fu(c||AZ,.22),T(2,4,60,s,16,L,1,700,'center'),seq(4).map(i=>R(12+i*10.500,28,8.500,5,2,i<n?(c||AZ):L,i<n?1:.2))];
const scr=(d,c)=>()=>[c?fu(c,.2):[],R(9,4,46,32,4,L,.16),d];
const fr=(x,y,w,h,c,o)=>R(x,y,w,h,2,c||L,o==null?.9:o);
const bh=l=>()=>l.map((c,i)=>R(0,i*40/l.length,64,40/l.length+.3,0,c,.95)),bv=l=>()=>l.map((c,i)=>R(i*64/l.length,0,64/l.length+.3,40,0,c,.95));
const BR=L;
const rep=n=>[fu(AZ,.22),seq(3).map(i=>R(7+i*8,8+i*0,6,24,2,i<n?AZ:L,i<n?1:.2)),g('refresh-cw',36,9,22)];
const lsv=k=>[seq(3).map(i=>R(12,6+i*10,40,8,3,i==k?MAG:L,i==k?1:.25))];
const pac=s=>[fu(LJ),g('package',9,9,22),T(36,9,18,s,18,L,1,700,'center')];
const borr=()=>[R(0,0,64,40,0,CZ,.3),C(16,14,16,MAG,.3),C(16,14,10,MAG,.3),C(46,24,18,AZ,.3),C(46,24,11,AZ,.3),C(34,38,12,AM,.25)];
const asp=(w,h)=>[R(32-w/2,20-h/2,w,h,2,AZ,.75),B(12,6,40,28,3,L,2,.9)];
const tecP=c=>({'Desligada':()=>[C(32,20,9,c,.3),l2('M22 30L42 10',.9)],'Estatísticas ao vivo':iC('chart-column',c),'Proporção de tela':iC('proportions',c),'Mini guia de canais':iC('layout-list',c),'Faixas de áudio e legenda':iC('captions',c),'Central de controle':iC('sliders-horizontal',c)});
const tecG=c=>({'Desligada':()=>[C(32,20,9,c,.3),l2('M22 30L42 10',.9)],'Favoritar canal':iC('star',c),'Aba Esportes':iC('volleyball',c),'Multiview':iC('grid-2x2',c),'Recarregar guia':iC('refresh-cw',c),'Diagnóstico da Live TV':iC('stethoscope',c)});
const som51={'Original':iC('audio-waveform',CZ),'5.1 (Dolby Digital)':()=>[fu(AZ,.2),pt(26,15,12,8,.9),R(8,5,7,10,2,AZ),R(49,5,7,10,2,AZ),R(8,25,7,10,2,AZ,.6),R(49,25,7,10,2,AZ,.6),R(28,5,8,5,2,AZ),R(27,28,10,7,2,LJ)],'Estéreo (AAC)':()=>[fu(VE,.2),pt(26,15,12,9,.9),R(9,8,9,24,3,VE),R(46,8,9,24,3,VE)]};
const plx={'Interno':iC('tv-minimal-play',AZ),'Externo':iC('external-link',VE),'Perguntar sempre':iC('circle-help',AM)};
const cap=o=>[R(0,0,64,40,0,'#A6ABB2',.55),R(8,13,48,15,4,K,o),T(8,14.500,48,'Aa',11,L,1,700,'center')];
const bor={'Nenhuma':()=>[R(0,0,64,40,0,'#A6ABB2',.55),cT('Aa',19)],'Contorno':()=>[R(0,0,64,40,0,'#A6ABB2',.55),[[-1.600,0],[1.600,0],[0,-1.600],[0,1.600]].map(d=>T(2+d[0],8.500+d[1],60,'Aa',19,K,1,700,'center')),cT('Aa',19)],'Sombra':()=>[R(0,0,64,40,0,'#A6ABB2',.55),T(4.500,11,60,'Aa',19,K,.75,700,'center'),cT('Aa',19)]};
const grd=n=>[seq(n).map(j=>seq(5).map(i=>R(8+i*10,5+j*8,8,6,1.500,(i+j)%4==1?AZ:L,(i+j)%4==1?1:.4)))];
const cal=n=>[R(8,5,48,30,4,L,.14),R(8,5,48,6,3,VM,.9),seq(7).map(i=>R(11+i*6.200,17,4.800,10,1.500,i<n?AZ:L,i<n?1:.25))];
const car3=y=>seq(4).map(i=>R(12+i*10.500,y,8.500,y>20?8:7,1.500,L,.5));
const her=h=>[R(9,4,46,h,3,MAG,.85),seq(4).map(i=>R(9+i*12,6+h,10,Math.max(3,30-h),2,L,.35))];
const trk=()=>[fu(VG,.85),C(32,20,11,L),l2('M26.500 20.500L30.500 24.500L38 16',1,VG,2.800)],smk=()=>[R(0,0,64,40,0,PT_),cT('S',24)];
const imd=()=>[R(0,0,64,40,0,OU),cT('IMDb',15,K)],tmd=()=>[R(0,0,64,40,0,'#01B4E4',.9),cT('TMDB',14)];
const bol=r=>[C(14,20,r,'#7C5CFF'),C(32,20,r,TL),C(50,20,r,LJ)].map(c=>c);
const vid={'Ligado':()=>[C(18,14,12,MAG,.8),C(46,26,12,AZ,.8),R(12,9,40,22,6,L,.4)],'Desligado':()=>[R(12,9,40,22,6,CZ,.9)]};
const esp=d=>seq(3).map(i=>R(12,18-d+i*d,40,3.600,1.800,L,i==1?1:.6));
const pix=n=>seq(n/2>4?4:n/2>2?3:2).map(j=>seq(n>8?7:n>4?5:3).map(i=>R(8+i*48/(n>8?7:n>4?5:3),4+j*32/(n>8?4:n>4?3:2),48/(n>8?7:n>4?5:3)-1.500,32/(n>8?4:n>4?3:2)-1.500,1,[AZ,LV,MAG,AM][(i+j)%4],.9)));
const VALEM={
 '*':{'Automático':iC('wand-sparkles',LV),'Automática':iC('wand-sparkles',LV),'Desligado':ofd,'Desligada':ofd,'Não':ofd,'Nenhum':ofd,'Nenhuma':ofd,'Ocultar':iC('eye-off',CZ),'Mostrar':iC('eye',VE),'Ligado':lgd,
  'Igual à principal':iC('equal',CZ),'Da conta':iC('circle-user',AZ),'Todas':iC('globe',AZ),'Da interface':iC('tv',AZ),'Original':iC('film',CZ),'Original do título':iC('film',CZ),'Do add-on':iC('puzzle',VE),
  'Cancelar':iC('x',CZ),'Remover':iC('trash-2',VM),'Editar':iC('pencil-line',AZ),
  '4K':qm('4K',4,LV),'4K (experimental)':qm('4K',4,LV),'1080p':qm('1080',3),'720p':qm('720',2),'720p (leve)':qm('720',2),'480p':qm('480',1,LJ),'SD':qm('SD',1,LJ),
  'Português':tx('Olá',VD),'Português (Brasil)':tx('Olá',VD),'Português (Portugal)':tx('Olá',VG),'Inglês':tx('Hello',AZF),'English':tx('Hello',AZF),
  'Espanhol':tx('Hola','#B85A09'),'Español':tx('Hola','#B85A09'),'Espanhol (Espanha)':tx('Hola','#B85A09'),'Espanhol (Latinoamérica)':tx('Hola',TL),'Espanhol (América Latina)':tx('Hola',TL),
  'Alemão':tx('Hallo',CZ),'Deutsch':tx('Hallo',CZ),'Árabe':tx('مرحبا',VD),'العربية':tx('مرحبا',VD),'Chinês':tx('你好',VG),'中文':tx('你好',VG),'简体中文':tx('你好',VG),'繁體中文':tx('您好',AZF),
  'Dinamarquês':tx('Hej',VG),'Dansk':tx('Hej',VG),'Coreano':tx('안녕',AZF),'한국어':tx('안녕',AZF),'Francês':tx('Salut',AZF),'Français':tx('Salut',AZF),'Grego':tx('Γεια',AZF),'Ελληνικά':tx('Γεια',AZF),
  'Hebraico':tx('שלום',AZF),'Holandês':tx('Hoi','#B85A09'),'Nederlands':tx('Hoi','#B85A09'),'Hindi':tx('Hindi','#B85A09'),'Húngaro':tx('Szia',VD),'Magyar':tx('Szia',VD),
  'Indonésio':tx('Halo',VG),'Bahasa Indonesia':tx('Halo',VG),'Italiano':tx('Ciao',VD),'Japonês':tx('やあ',VG),'日本語':tx('やあ',VG),'Norueguês':tx('Hei',VG),'Norsk':tx('Hei',VG),
  'Polonês':tx('Cześć',VG),'Polski':tx('Cześć',VG),'Romeno':tx('Bună',AZF),'Română':tx('Bună',AZF),'Russo':tx('Привет',AZF),'Русский':tx('Привет',AZF),'Sueco':tx('Hej',AZF),'Svenska':tx('Hej',AZF),
  'Tailandês':tx('Thai',RX),'Tcheco':tx('Ahoj',AZF),'Čeština':tx('Ahoj',AZF),'Turco':tx('Selam',VG),'Türkçe':tx('Selam',VG),'Ucraniano':tx('Привіт',AZF),'Українська':tx('Привіт',AZF),
  'Vietnamita':tx('Chào',VG),'Tiếng Việt':tx('Chào',VG),'Finlandês':tx('Moi',AZF),'Croata':tx('Bok',VG),'Sérvio':tx('Zdravo',AZF),'Srpski':tx('Zdravo',AZF),'Bósnio':tx('Zdravo',VD),'Bosanski':tx('Zdravo',VD),
  'Slovenčina':tx('Ahoj',VG),'Slovenščina':tx('Živjo',TL),'Lietuvių':tx('Labas','#B85A09'),'Български':tx('Здрасти',VD,9.500),'Català':tx('Hola',VG)},
 FONTE_HDR:{'Preferir':()=>[fu(AM),T(3,13,32,'HDR',12.500,L,1,700,'center'),g('thumbs-up',38,9,20,1,VE)],'Indiferente':()=>[T(3,13,32,'HDR',12.500,L,.7,700,'center'),g('equal',38,10,20,.7)],'Evitar':()=>[fu(VM,.22),T(3,13,32,'HDR',12.500,L,.5,700,'center'),g('thumbs-down',38,11,20,1,VM)]},
 FONTE_PRIORIDADE:{'Equilíbrio':iC('scale',AZ),'Qualidade máxima':iC('gem',LV),'Começar rápido':iC('zap',AM)},
 FONTE_REPOR:{'1 fonte':()=>rep(1),'2 fontes':()=>rep(2),'3 fontes':()=>rep(3)},
 FOLHA_CLASSICA:{'Nova (ilha)':scr([fr(30,7,22,26,AZ),R(33,11,14,2.400,1,K,.6),R(33,16,16,2.400,1,K,.4),R(33,21,12,2.400,1,K,.4)]),'Classica Nuvio':scr([fr(12,8,40,5),fr(12,16,40,5,L,.5),fr(12,24,40,5,L,.3)])},
 FONTE_CARGA_BRILHO:{'Padrão':iC('sun-dim',CZ),'Mais claro':iC('sun',AM)},
 FONTE_ESCOPO:{'Todas as fontes':()=>[fu(AZ),g('puzzle',9,9,22),g('plug',34,9,22)],'Só add-ons instalados':iC('puzzle',VE),'Só plugins ligados':iC('plug',LV)},
 FONTE_ORDEM_USO:{'Para desempatar':iC('scale',AZ),'Ordem estrita':iC('list-ordered',LV)},
 FONTE_AUTO:{'Melhor fonte':iC('trophy',AM),'Primeira da lista':()=>lsv(0)},
 FONTE_REGEX:{'Exigir':iC('lock',AM),'Preferir':iC('thumbs-up',VE)},
 FONTE_REGEX_MODELO:{'Personalizado':iC('pencil-line',CZ),'Multi-áudio (MULTI)':iC('languages',AZ),'Áudio duplo (DUAL)':()=>[fu(LV),R(8,7,26,17,5,L,.95),R(30,16,26,17,5,LV,1),T(8,9,26,'A',10,K,1,700,'center'),T(30,18,26,'B',10,L,1,700,'center')],'4K e Remux':qm('4K',4,LV)},
 FONTE_OCULTAR_DV:{'Ligado':iC('eye-off',VM),'Desligado':iC('eye',VE)},FONTE_OCULTAR_AUDIO:{'Ligado':iC('eye-off',VM),'Desligado':iC('eye',VE)},FONTE_OCULTAR_VIDEO:{'Ligado':iC('eye-off',VM),'Desligado':iC('eye',VE)},
 FONTE_TEXTO:{'Do Nuvio':iC('sparkles',MAG),'Logo do título':iC('clapperboard',AZ)},
 FONTE_ORDEM_ADDON:{'Por qualidade':iC('arrow-down-wide-narrow',LV)},
 SOURCE_BADGE_POSITION:{'No topo':scr([R(14,9,10,5,2,AM),R(26,9,10,5,2,AZ),fr(14,19,34,4),fr(14,27,24,3,L,.4)]),'Embaixo':scr([fr(14,9,34,4),fr(14,16,24,3,L,.4),R(14,25,10,5,2,AM),R(26,25,10,5,2,AZ)])},
 SELOS_PACOTE:{'Do Nuvio':iC('badge-check',MAG),'Pacote 1':()=>pac('1'),'Pacote 2':()=>pac('2'),'Pacote 3':()=>pac('3')},
 ESTAT_TAMANHO:{'Lembrar o último':iC('rotate-ccw-clock',CZ),'Completo':scr(fr(30,7,22,26,AZ)),'Compacto':scr(fr(32,7,20,15,AZ)),'Mínimo':scr(fr(38,7,14,6,AZ))},
 ESTAT_LADO:{'Direita':scr(fr(34,7,18,26,AZ)),'Esquerda':scr(fr(12,7,18,26,AZ))},
 PLR_FORMATO:{'Texto':()=>[T(2,13,60,'4K HDR',12,L,.8,500,'center')],'Pílula':()=>[R(7,11,50,18,9,L,.2),T(7,14,50,'4K HDR',10.500,L,1,700,'center')],'Marcas':()=>[cT('4K',19)],'Selos':()=>[R(8,10,22,20,5,AM),R(34,10,22,20,5,LV),T(8,14,22,'4K',10,K,1,700,'center'),T(34,14,22,'5.1',10,K,1,700,'center')]},
 PLR_FORMATO_POS:{'Embaixo do título':scr([fr(13,19,24,5),R(13,27,9,4,1.500,AM),R(24,27,9,4,1.500,AZ)]),'Original':scr([fr(13,27,24,5),R(35,8,8,4,1.500,AM),R(45,8,7,4,1.500,AZ)])},
 TELA_ABERTURA:{'Cinema':iC('popcorn',VM),'Detalhada':iC('list',AZ)},
 ABERTURA_FUNDO:{'Arte':iC('image',MAG),'Arte borrada':()=>borr()},
 ABERTURA_ESTILO:{'Centro':scr(fr(23,16,18,8,MAG)),'Canto':scr(fr(13,25,18,8,MAG))},
 SAIDA_PLAYER:{'Voltar para a home (minimizar na ilha)':()=>[fu(AZ),g('house',10,9,22),R(38,8,19,11,5.500,L,.95),F('M45.500 10.500L50.500 13.500L45.500 16.500Z',K)],'Voltar para a página do título':iC('clapperboard',MAG)},
 PROPORCAO_PADRAO:{'Último usado':iC('rotate-ccw-clock',CZ),'Original':()=>asp(40,17),'Recortar':iC('crop',AZ),'Esticar':iC('maximize-2',LJ),'Zoom leve':()=>asp(42,24),'Zoom cinema':()=>asp(48,30),'Zoom ultra':()=>asp(56,36),'Ajustar altura':iC('unfold-vertical',AZ),'Ajustar largura':iC('unfold-horizontal',AZ)},
 TRAILER_ASPECTO:{'Original':()=>asp(40,17),'Zoom leve':()=>asp(42,24),'Zoom cinema':()=>asp(48,30),'Zoom ultra':()=>asp(56,36)},
 HDR_UI:{},
 COR_PLAYER_VERMELHA:tecP(VM),COR_PLAYER_VERDE:tecP(VE),COR_PLAYER_AMARELA:tecP(AM),COR_PLAYER_AZUL:tecP(AZ),
 COR_GUIA_VERMELHA:tecG(VM),COR_GUIA_VERDE:tecG(VE),COR_GUIA_AMARELA:tecG(AM),COR_GUIA_AZUL:tecG(AZ),
 PREVIA_PROVEDOR:{'Seekr.tv':iC('cloud',AZ),'OpenSeek (servidor próprio)':iC('server',VE),'No aparelho (teste)':iC('tv',LV)},
 DTS_AC3:som51,DV_AUDIO:som51,
 MODO_NOITE:{'Leve':()=>[fu(AZF,.3),gi('moon',.65)],'Forte':()=>[fu(LV,.5),gi('moon',1,AM)]},
 EXT_AUDIO_CACHE:{'Mostrar apagadas':iC('eye',CZ)},EXT_AUDIO_MODO:{'Arquivo inteiro':iC('file-video',AZ),'Só áudio':iC('file-audio',VE)},
 PLAYER_EXTERNO:plx,PLAYER_ANIME:plx,
 LEG_MOSTRAR:{'Só meus idiomas':iC('user-round-check',AZ),'Todas':iC('globe',VE)},
 LEG_ASS_PESO:{'Sempre completo':()=>[fu(LV,.25),T(6,4,20,'A',17,AM,1,700,'center'),T(24,13,18,'B',17,MAG,1,700,'center'),T(41,6,18,'C',17,AZ,1,700,'center')],'Texto simples':()=>[cT('ABC',15)]},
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
  'TR · Türkiye':()=>[R(0,0,64,40,0,VG),C(27,20,10,BR),C(30.500,20,8,VG),C(41,20,3,BR)],'GR · Ελλάδα':()=>[seq(9).map(i=>R(0,i*4.500,64,4.600,0,i%2?BR:AZF)),R(0,0,24,22.500,0,AZF),P('M12 0V22.500M0 11.200H24',BR,4.500)],
  'HU · Magyarország':bh([VG,BR,VD]),'BG · България':bh([BR,VD,VG]),'RS · Srbija':()=>[bh([VG,AZF,BR])(),C(22,19,5.500,BR),C(22,19,4,VG)],'HR · Hrvatska':()=>[bh([VG,BR,AZF])(),R(26,12,12,14,2,VG),R(26,12,6,7,0,BR),R(32,19,6,7,0,BR)],
  'NL · Nederland':bh([VG,BR,AZF]),'AL · Shqipëri':()=>[R(0,0,64,40,0,VG),F('M32 8L36 15L46 13L38 22L36 33L32 28L28 33L26 22L18 13L28 15Z',PT_)],'CZ · Česko':()=>[bh([BR,VG])(),F('M0 0L30 20L0 40Z',AZF)],
  'SE · Sverige':()=>[R(0,0,64,40,0,AZF),R(18,0,8,40,0,OU),R(0,16,64,8,0,OU)],'CL · Chile':()=>[bh([BR,VG])(),R(0,0,22,20,0,AZF),C(11,10,4,BR)],'CO · Colombia':()=>[R(0,0,64,20,0,OU),R(0,20,64,10,0,AZF),R(0,30,64,10,0,VG)],'PE · Perú':bv([VG,BR,VG])},
 GUIA_PREVIA_DESTACAR:{'Ao destacar':iC('mouse-pointer',AZ),'Ao selecionar':iC('mouse-pointer-click',VE)},
 GUIA_ORDEM:{'Categoria':iC('folders',AM),'Conta':iC('circle-user',AZ)},
 GUIA_DIAS:{'Um dia':()=>cal(1),'Três dias':()=>cal(3),'7 dias':()=>cal(7)},
 TELA_INICIAL:{'Home':iC('house',AZ),'Guia ao vivo':()=>grd(2)},
 LIVETV_FORMATO:{'HLS (.m3u8)':()=>[fu(AZ,.2),T(2,5,60,'HLS',14,L,1,700,'center'),seq(5).map(i=>R(9+i*9.500,27,8,5,1.500,AZ))],'TS (.ts)':()=>[fu(VE,.2),T(2,5,60,'TS',14,L,1,700,'center'),R(9,27,46,5,2,VE)]},
 LIVETV_MODO:{'A (padrão)':tx('A',AZF),'B (sem seleção de faixa)':tx('B',TL),'C (payload de live)':tx('C',RX)},
 HOME_LAYOUT:{'Moderna':scr([fr(9,4,46,18,MAG,.75),car3(25)]),'Padrão':scr([car3(8),car3(18),car3(28)]),'Dinâmica':scr([fr(9,4,46,32,LV,.75),R(14,22,20,4,2,L),R(14,29,10,3.500,1.700,L,.6)])},
 FUNDO_DIN:{'Cinza':()=>[R(0,0,64,40,0,CZ,.8)],'Cor':()=>[R(0,0,64,40,0,AZF,.9)],'Imersivo':()=>[R(0,0,64,40,0,PT_),C(14,12,15,MAG,.6),C(48,10,16,AZ,.6),C(34,34,15,AM,.5)],'Cinza escuro':()=>[R(0,0,64,40,0,PT_)]},
 HERO_TAMANHO:{'Normal':()=>her(13),'Grande':()=>her(20),'Muito grande':()=>her(28)},
 HERO_SINOPSE_TAM:{'Normal':()=>[cT('Aa',14)],'Grande':()=>[cT('Aa',24)]},
 HERO_TRANSICAO:{'Deslizar':()=>[fr(6,9,24,22,L,.4),fr(34,9,24,22,AZ),l2('M20 35H42M38.500 32L42 35L38.500 38',.8,L,1.600)],'Esmaecer':()=>[fr(12,8,26,24,L,.35),fr(26,8,26,24,AZ,.6)]},
 TITULO_FIL:{'Clássico':()=>[R(8,7,22,4,2,L),car3(16)],'Ilha':()=>[R(8,5,26,8,4,L,.95),R(12,8,14,2.400,1,K),car3(17)],'Editorial':()=>[R(8,4,40,8,2,L),car3(16)],'Acento':()=>[R(8,5,3,8,1.500,MAG),R(14,7,22,4,2,L),car3(17)]},
 PALCO_FUNDO:{'Cortina':iC('drama',VM),'Como está':iC('equal',CZ),'Só arte':iC('image',MAG),'Preto':()=>[R(0,0,64,40,0,PT_)],'Aura':()=>[C(32,20,17,LV,.25),C(32,20,11,LV,.5),C(32,20,5,L)],'Tríptico':()=>[fr(6,6,15,28,AZ),fr(24.500,6,15,28,MAG),fr(43,6,15,28,AM)],'Monumento':()=>[fu(AM,.3),R(27,4,10,28,2,L),R(20,32,24,4,1.500,L)]},
 ABAS_ESTILO:{'Chips':()=>[R(6,15,18,10,5,L),R(27,15,13,10,5,L,.3),R(43,15,15,10,5,L,.3)],'Menu suspenso':()=>[R(12,6,40,9,3,L),R(12,18,40,16,3,L,.25),l2('M44 9.500L46.500 12L49 9.500',1,K,1.500)],'Barra central':()=>[R(12,14,40,12,6,L,.25),R(15,16.500,14,7,3.500,L)],'Páginas':()=>[fr(14,6,36,20,L,.35),C(25,32,2.200,L,.4),C(32,32,2.800,L),C(39,32,2.200,L,.4)],'Menu no topo':scr([R(13,7,12,4,2,L),R(28,7,9,4,2,L,.4),R(40,7,11,4,2,L,.4),fr(13,15,38,17,L,.2)])},
 AMIGOS_ESTILO:{'Em alta entre amigos':iC('flame',LJ),'Diário por dia':iC('calendar-days',AZ),'Diário por amigo':iC('users-round',LV)},
 NOTAS_HOME:{'Mostrar':iC('star',AM),'Ocultar':iC('star-off',CZ)},
 SELO_VISTO:{'Ícone':()=>[fr(20,4,24,32,L,.25),C(41,9,7,VE),l2('M38 9.200L40.400 11.500L44.200 7',1,K,1.800)],'Escrito':()=>[fr(14,4,36,32,L,.25),R(14,26,36,10,2,VE),R(21,29.500,22,3,1.500,K,.7)]},
 COLECAO_EXIBICAO:{'Grade':()=>grd(4),'Linha do tempo':()=>[l2('M6 20H58',.4),C(14,20,4,L),C(32,20,5,MAG),C(50,20,4,L,.6)],'Ranking':()=>[pt(9,18,14,16,.6),R(25,8,14,26,2.500,AM),pt(41,23,14,11,.4)],'Saga':()=>[seq(4).map(i=>fr(8+i*13,8+i*2,11,18,i?L:MAG,1-i*.2)),l2('M9 36H54',.5)],'Décadas':iC('calendar-range',LJ),'Mural':()=>[fr(7,5,22,30,AZ),fr(32,5,25,13,MAG),fr(32,21,11,14,AM),fr(46,21,11,14,VE)],'Vitrine':()=>[fr(6,11,11,18,L,.3),fr(20,5,24,30,MAG),fr(47,11,11,18,L,.3)],'Fluxo de capas':()=>[fr(5,10,9,20,L,.25),fr(12,8,10,24,L,.45),fr(20,4,24,32,AZ),fr(42,8,10,24,L,.45),fr(50,10,9,20,L,.25)]},
 CW_OK:{'Retomar':iC('play',VE),'Abrir página':iC('clapperboard',AZ)},
 CW_ESTILO:{'Card':()=>[fr(8,7,28,18,AZ),R(8,29,28,3,1.500,L,.3),R(8,29,16,3,1.500,MAG),fr(41,7,17,18,L,.25)],'Largo':()=>[fr(6,10,52,20,L,.2),fr(6,10,22,20,AZ),R(32,15,20,3,1.500,L),R(32,22,14,3,1.500,MAG)],'Pôster':()=>[fr(10,4,20,28,AZ),R(10,34,20,2.600,1.300,MAG),fr(34,4,20,28,L,.25)]},
 CW_ORDEM:{'Padrão':iC('rotate-ccw-clock',AZ),'Estilo streaming':iC('clapperboard',VG),'Separar futuros':iC('calendar-clock',LV)},
 CW_FONTE:{'Todas as fontes':iC('layers',AZ),'Conta Nuvio':iC('cloud',MAG),'Trakt':trk,'Simkl':smk},
 MENU_TOPO:{'Na lateral':scr([fr(11,6,7,28),fr(21,8,31,24,L,.2)]),'No topo':scr([fr(15,7,34,5),fr(12,15,40,18,L,.2)])},
 RAIL:{'Recolhida':scr([fr(11,6,6,28),fr(20,8,32,24,L,.2)]),'Fixa':scr([fr(11,6,17,28),fr(31,8,21,24,L,.2)])},
 MIC_BUSCA:{'Ligado':iC('mic',VE),'Desligado':iC('mic-off',CZ)},
 PS_FUNDO:{'Filmes':iC('film',MAG),'Listras':()=>[seq(6).map(i=>R(i*11,0,6,40,0,i%2?AZ:LV,.7))],'Arte do perfil':iC('user-round',TL),'Luz':iC('lightbulb',AM),'Projetor':iC('spotlight',LV)},
 PS_TAMANHO:{'Pequeno':()=>bol(5),'Médio':()=>bol(8),'Grande':()=>bol(11)},
 EP_TAMANHO:{'Pequeno':()=>[fr(22,14,20,12,AZ)],'Médio':()=>[fr(16,10,32,20,AZ)],'Grande':()=>[fr(9,5,46,30,AZ)]},
 ARTE_TOM:{'Vívido':()=>[C(18,20,9,MAG),C(32,20,9,AZ),C(46,20,9,AM)],'Claro':()=>[C(18,20,9,'#F1BDAB'),C(32,20,9,'#8FB8FF'),C(46,20,9,'#B8D995')]},
 FUNDO:{'Arte':iC('image',MAG),'Arte borrada':()=>borr(),'Frost':()=>[R(0,0,64,40,0,CZ,.45),C(12,8,18,'#8FB8FF',.35),R(14,8,36,24,6,L,.22)]},
 VIDRO:vid,VIDRO_FOSCO:vid,
 SUAVIZAR_DEGRADES:{'Forte':()=>[seq(16).map(i=>R(i*4,0,4.200,40,0,AZ,.06+i*.055))],'Desligado':()=>[seq(4).map(i=>R(i*16,0,16.200,40,0,AZ,.1+i*.25))]},
 VIDRO_QUALIDADE:{'Desempenho':iC('gauge',VE),'Alta':iC('gem',LV)},
 DET_ESPACO:{'Compacto':()=>esp(6),'Normal':()=>esp(9),'Confortável':()=>esp(12)},
 LAYOUT_AJUSTES:{'Painel':()=>[fr(6,6,9,28,L,.4),fr(18,6,17,28),fr(38,6,20,28,AZ)],'Lista':()=>lsv(1)},
 RELOGIO_12H:{'24 horas':()=>[cT('21:20',16)],'12 horas (AM/PM)':()=>[T(2,5,60,'9:20',16,L,1,700,'center'),T(2,25,60,'PM',9,AZ,1,700,'center')]},
 ANIM:{'Completas':()=>[fu(MAG,.25),C(12,20,6,L,.15),C(22,20,7,L,.35),C(42,20,10,L)],'Reduzidas':()=>[C(32,20,10,L,.8)]},
 PAGINA_ESTILO:{'Órbita':()=>[O(32,20,15,L,1.600,.35),C(32,20,6,MAG),C(46,14,3.500,L),C(19,28,3,L,.6)],'Abas':()=>[R(8,8,14,6,3,L),R(25,8,14,6,3,L,.3),R(42,8,14,6,3,L,.3),fr(8,18,48,16,L,.25)],'Palco':()=>[fr(8,5,48,22,MAG,.8),fr(18,31,28,4)],'Vitrine':()=>[fr(6,11,11,18,L,.3),fr(20,5,24,30,AZ),fr(47,11,11,18,L,.3)]},
 DET_PROG_TRILHA:{'Barras':()=>[seq(3).map(i=>[R(10,9+i*9,44,4,2,L,.25),R(10,9+i*9,[44,30,12][i],4,2,MAG)])],'Trilha':()=>[l2('M8 20H56',.35),seq(5).map(i=>C(10+i*11,20,3.800,i<3?MAG:L,i<3?1:.4))]},
 ABERTURA:{'Padrão':iC('sparkles',MAG),'Só esmaece':iC('blend',AZ),'Direto':iC('zap',AM)},
 DESCANSO_ESTILO:{'Vitrine':iC('images',MAG),'Relógio':iC('clock',AZ),'Só escurecer':iC('moon',CZ)},
 DESCANSO_FONTE:{'Catálogo':iC('library',AZ),'Minha lista e Continuar':iC('bookmark',MAG)},
 INTERFACE_MODO:{'TV':iC('tv',AZ),'Mobile':iC('smartphone',VE)},TECLADO_ANDROID:{'Do app':iC('keyboard',AZ),'Do Android':iC('bot',VE)},
 DET_TOPO:{'Versão pronta':iC('sparkles',MAG),'Pessoal':iC('user-round',AZ),'As duas':()=>[fu(LV),g('sparkles',9,9,22),g('user-round',34,9,22)]},
 NT_EP:{'Como na linha do título':iC('equal',CZ),'IMDb':imd,'TMDB':tmd,'IMDb + TMDB':()=>[R(0,0,64,20,0,OU),R(0,20,64,20,0,'#01B4E4'),T(2,3.500,60,'IMDb',11,K,1,700,'center'),T(2,23.500,60,'TMDB',11,L,1,700,'center')]},
 HERO_FUNDO:{'Catálogo / Cinemeta':iC('library',AZ),'IMDb / Metahub':imd,'TMDB':tmd,'Trakt':trk,'Apple TV':iC('tv-minimal-play',CZ),'fanart.tv':iC('palette',TL),'Anime (Kitsu / AniList)':iC('cherry',MAG)},
 POSTER_PROV:{'SpatialPosters':iC('layers',AZ),'RPDB':iC('star',AM),'Posters+':iC('plus',VE),'Modelo próprio':iC('link',LV)},
 FOCO_TRAILER:{'Tela cheia':iC('maximize',MAG),'No card':()=>[fr(6,11,11,18,L,.25),fr(20,6,30,28,AZ),F('M31 14L41 20L31 26Z',L),fr(53,11,8,18,L,.25)]},
 TRAILER_QUAL:{'Máxima':qm('4K+',4,LV)},
 TRAILER_FONTE:{'Apple TV':iC('tv-minimal-play',CZ),'IMDb':imd,'Trailerio':iC('clapperboard',MAG)},
 SALVOS_DEST:{'Lista do Nuvio':iC('bookmark',MAG),'Watchlist do Trakt':trk,'Plan to Watch do Simkl':smk},
 GPU_EFEITOS:{'Completos':iC('sparkles',MAG),'Leves':iC('feather',AZ),'Mínimos':iC('gauge',VE)},
 AMPLIAR_UI:{'Pela TV':iC('tv',AZ),'Pelo app (4K)':iC('scaling',LV)},
 AMPLIACAO_ALGO:{'SGSR':iC('zoom-in',AZ),'SGSR nítido':iC('sparkle',AZ),'FSR 1 (EASU+RCAS)':iC('cpu',VM),'Lanczos':iC('waves',TL),'Bilinear':iC('grid-2x2',CZ)},
 QUALIDADE_IMG:{'Baixa':()=>pix(4),'Padrão':()=>pix(8),'Alta':()=>pix(16)},
 P2P_DESTINO:{'Interno':iC('hard-drive',AZ),'Pendrive USB':iC('usb',VE)},
 MEDIDOR:{'Mínimo':scr(fr(40,7,12,5,VE)),'Menor':scr(fr(33,7,19,10,VE)),'Grande':scr(fr(26,7,26,18,VE))},
 FAROL_AVISOS:{'Só quando eu abrir':iC('bell-off',CZ),'Ligado':iC('bell-ring',AM)},
 SENSE_SEGURAR_ILHA:{'Nuvio Sense (falar)':iC('mic',LV),'Central de controle':iC('sliders-horizontal',AZ)},
 SENSE_BYOK_PROVEDOR:{'Servidor Nuvio':iC('cloud',MAG),'Gemini':iC('sparkle',AZ),'OpenAI':iC('hexagon',VE),'Claude':iC('sun-medium',LJ),'Groq':iC('zap',VM)},
};
