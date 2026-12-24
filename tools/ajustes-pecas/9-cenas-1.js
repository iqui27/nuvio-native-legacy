// Uma cena por opcao que a peca do menu nao mostrava mudar. PECA.c_<OPCAO> vale quando
// essa opcao esta em foco. Duas formas: os dois estados lado a lado, com o atual aceso
// (ab), ou o resultado do valor em foco. Tempo e sempre um relogio.
const mt=(X,on,rot,d)=>[R(X,20,132,116,12,L,on?.1:.04),on?B(X,20,132,116,12,L,1.6,.8):[],d(X,on?1:.4),T(X,147,132,rot,11.5,L,on?1:.5,on?700:500,'center'),on?C(X+66,172,2.6,VE):[]];
const ab=(q,a,b,ra,rb)=>[mt(20,!q,ra||'Desligado',a),mt(168,q,rb||'Ligado',b)];
const tvz=(X,o,n)=>[R(X+14,38,104,64,7,'#2B2D34',o),I(X+16,40,100,60,5,n||0,o)];
const lnh=(X,y,o,k,s)=>[R(X+10,y,112,18,5,L,o*k),T(X+18,y+3.6,96,s,9.5,L,o,600)];
const rol=(X,o,l)=>l.map((s,i)=>lnh(X,32+i*22,o,i?.07:.28,s));
const icg=(X,o,n,c,z)=>g(n,X+66-(z||40)/2,70-(z||40)/2,z||40,o,c);
const pe1=(X,o,s)=>T(X+6,111,120,s,9.5,L,o*.8,500,'center');
const ondaX=(x,y,n,o,c)=>seq(n).map(i=>{const a=4+Math.abs(Math.sin(i*1.9))*15;return R(x+i*6,y-a/2,3,a,1.5,c||AZ,o)});
// --- relogio: mostrador, arco do intervalo e ponteiro
const relo=(x,y,r,f,c)=>{const a=f*6.2832,ex=x+(r-8)*Math.sin(a),ey=y-(r-8)*Math.cos(a);return [C(x,y,r,L,.05),O(x,y,r,L,2.4,.3),seq(12).map(i=>C(x+(r-7)*Math.sin(i*.5236),y-(r-7)*Math.cos(i*.5236),i%3?.9:1.7,L,.55)),F(`M${x} ${y}L${x} ${y-r+8}A${r-8} ${r-8} 0 ${f>.5?1:0} 1 ${ex} ${ey}Z`,c||AZ,.38),P(`M${x} ${y}L${x} ${y-r+13}`,L,2.4,.45),P(`M${x} ${y}L${ex} ${ey}`,L,2.8),C(x,y,4,c||AZ),R(x-5,y-r-9,10,6,2,L,.4)]};
const tempoD=(s,f,d,c)=>[relo(84,86,50,f,c),T(14,147,140,s,17,L,1,700,'center'),d];
const itens=(l,f)=>l.map((s,i)=>{const e=f>(i+.5)/4;return [R(166,36+i*30,136,24,7,L,e?.14:.05),T(178,42.500+i*30,90,s,10.500,L,e?1:.45,600),e?ok(288,48+i*30):O(288,48+i*30,6,L,1.500,.35)]});
Object.assign(PECA,{
 c_FONTE_PRAZO:(v,x)=>tempoD(x('FONTE_PRAZO'),[0,.12,.2,.32,.5,.75,.999][v('FONTE_PRAZO')],itens(['AIOStreams','Cinemeta','AIOMetadata','Nuvio'],[.05,.2,.4,.6,.8,.95,1][v('FONTE_PRAZO')])),
 c_LINK_PRAZO:(v,x)=>tempoD(x('LINK_PRAZO'),[.04,.08,.12,.25,.5,.999,.999,.999,.999][v('LINK_PRAZO')],[I(166,40,136,76,8,2),g('link',224,122,20,1,VE),T(166,147,136,'Mesmo link',11.5,L,.8,600,'center')]),
 c_MANTER_PRAZO:(v,x)=>tempoD(x('MANTER_PRAZO'),[.04,.1,.18,.5,.999][v('MANTER_PRAZO')],[I(166,40,136,76,8,0),C(234,78,17,K,.55),F('M229 69L243 78L229 87Z',L),T(166,147,136,'Vídeo pronto',11.5,L,.8,600,'center')]),
 c_P2P_PRAZO_META:(v,x)=>tempoD(x('P2P_PRAZO_META'),[.25,.5,.75,.999][v('P2P_PRAZO_META')],[C(234,80,14,MAG),[[190,48],[280,52],[186,112],[284,110]].map(a=>[P(`M234 80L${a[0]} ${a[1]}`,L,1.500,.35),C(a[0],a[1],8,L,.75)]),T(166,147,136,'P2P',11.5,L,.8,600,'center')]),
 c_LIVETV_ESPERA:(v,x)=>tempoD(x('LIVETV_ESPERA'),[.3,.42,.75][v('LIVETV_ESPERA')],[R(166,42,136,78,8,'#2B2D34'),O(234,81,15,L,3,.25),P('M234 66A15 15 0 0 1 249 81',L,3),T(166,147,136,'Abrindo o canal',11.5,L,.8,600,'center')]),
 c_PROXIMO_CONTAGEM:(v,x)=>tempoD(x('PROXIMO_CONTAGEM'),pcFr(v('PROXIMO_CONTAGEM')),[I(166,40,136,76,8,8),R(172,96,124,15,5,K,.6),T(178,98.500,112,'Próximo episódio',9.500,L,1,700),T(166,147,136,'Episódio 2',11.5,L,.8,600,'center')],MAG),
 c_HERO_TRAILER_ESPERA:(v,x)=>tempoD(x('HERO_TRAILER_ESPERA'),pcFr(v('HERO_TRAILER_ESPERA')),[I(166,40,136,76,8,2),C(234,78,17,K,.55),F('M229 69L243 78L229 87Z',L),T(166,147,136,'Trailer',11.5,L,.8,600,'center')]),
 c_EXPANDIR_ATRASO:(v,x)=>tempoD(x('EXPANDIR_ATRASO'),pcFr(v('EXPANDIR_ATRASO')),[I(166,46,42,63,6,1),seta(214,78,226,.8),I(232,50,72,56,6,0)]),
 c_ESMAECER:(v,x)=>tempoD(x('ESMAECER'),[0,.08,.16,.3,.6,.999][v('ESMAECER')],[R(163,39,142,82,8,'#2B2D34'),I(166,42,136,76,6,2,v('ESMAECER')?.28:1),v('ESMAECER')?g('moon',222,68,24):[],T(166,147,136,v('ESMAECER')?'Tela de descanso':'Sempre acesa',11.5,L,.8,600,'center')]),
 c_RELOGIO_12H:(v)=>{const q=v('RELOGIO_12H')>.5;return ab(q,(X,o)=>[relo(X+66,60,28,.31),T(X,100,132,'21:20',19,L,o,700,'center')],(X,o)=>[relo(X+66,60,28,.31),T(X,100,132,'9:20 PM',19,L,o,700,'center')],'24 horas','12 horas')},
 // --- atrasos: duas trilhas, a de baixo anda
 c_AUDIO_OFFSET:(v,x)=>trilhas(v('AUDIO_OFFSET'),x('AUDIO_OFFSET'),'Imagem','Som'),
 c_LEG1_ATRASO:(v,x)=>trilhas(v('LEG1_ATRASO'),x('LEG1_ATRASO'),'Fala','Legenda'),
 c_LEG2_ATRASO:(v,x)=>trilhas(v('LEG2_ATRASO'),x('LEG2_ATRASO'),'Fala','Segunda legenda'),
 c_SEEKR_AJUSTE:(v,x)=>trilhas(v('SEEKR_AJUSTE'),x('SEEKR_AJUSTE'),'Vídeo','Miniatura'),
});
const pcFr=q=>Math.min(.999,Math.max(.03,q*.95+.03));
const trilhas=(q,s,a,b)=>{const d=(q-.5)*90;return [t(24,34,a,11,.7,600),t(24,136,b,11,.7,600),R(24,54,272,24,7,L,.07),R(24,106,272,24,7,L,.07),[60,130,214].map((x,i)=>[R(x,58,[44,56,40][i],16,5,AZ),R(x+d,110,[44,56,40][i],16,5,MAG),P(`M${x} 78L${x+d} 106`,L,1.400,.35)]),T(24,156,272,s,18,L,1,700,'center')]};
