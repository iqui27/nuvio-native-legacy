// Aparencia, titulo, perfil, esta TV e Sense.
const painel=(X,o,k)=>[I(X+8,28,116,100,8,2,o),R(X+22,48,88,56,9,k==1?L:'#2B2D34',k==1?o*.24:o*.96),R(X+34,62,54,6,3,L,o),R(X+34,76,38,5,2.500,L,o*.6)];
const nitido=(k,s)=>[I(24,22,272,118,10,0),R(160,22,1.500,118,0,L,.8),seq(3).map(i=>R(172+i*40,120,32,6*k,3,L,.3+.2*k)),roda(s)];
Object.assign(PECA,{
 c_ARTE_TOM:v=>ab(v('ARTE_TOM')>.5,(X,o)=>[I(X+12,30,108,62,7,2,o),R(X+12,102,108,16,8,MAG,o)],(X,o)=>[I(X+12,30,108,62,7,2,o),R(X+12,102,108,16,8,'#F1BDAB',o)],'Vívido','Claro'),
 c_COR_LOGO:v=>ab(v('COR_LOGO'),(X,o)=>[I(X+12,28,108,58,7,0,o),R(X+30,98,72,18,9,'#A6ABB2',o)],(X,o)=>[I(X+22,34,88,46,2,12,o,1),R(X+30,98,72,18,9,AM,o)],'Da arte','Do logo'),
 c_FUNDO:(v,x)=>[telaG([escolheE(v('FUNDO'),[I(40,18,240,136,8,2),[I(40,18,240,136,8,2,.5),seq(4).map(i=>R(40,18,240,136,8,'#2B2D34',.12))],[C(98,72,50,MAG,.16),C(222,100,50,AZ,.14)]]),R(60,44,96,84,10,K,.55),[0,1,2].map(i=>R(72,60+i*20,[60,48,54][i],6,3,L,i?.5:1))]),roda(x('FUNDO'))],
 c_FUNDO_ACENTO:(v,x)=>{const a=COR[x('TEMA')]||MAG,tl=(X,o,c,k)=>[R(X+12,32,108,72,8,K,o),R(X+12,32,108,72,8,c,o*k),R(X+18,40,24,56,5,K,o*.5),R(X+46,40,34,56,5,K,o*.5),R(X+84,40,30,56,5,K,o*.5),R(X+50,46,26,7,3.500,a,o),[0,1,2].map(i=>R(X+50,59+i*10,[22,18,24][i],4,2,L,o*.5)),R(X+88,46,22,16,3,a,o*.6)];return ab(v('FUNDO_ACENTO'),(X,o)=>tl(X,o,'#4A1C3E',1),(X,o)=>tl(X,o,a,.42))},
 c_FOCO_ESTILO:v=>{const ls=(X,o,d)=>[0,1,2].map(i=>{const m=i==1,z=m&&d?1.3:1,c=m&&!d?K:L,y=[44.500,72,100.500][i],q=o*(m?1:d?.32:.5);return [m&&!d?R(X+12,60,108,24,7,L,o):[],R(X+22-3*z,y-3*z,6*z,6*z,3*z,c,q),R(X+34,y-3*z,[52,62,44][i]*(m&&d?1.150:1),6*z,3*z,c,q)]});return ab(v('FOCO_ESTILO')>.5,(X,o)=>ls(X,o,0),(X,o)=>ls(X,o,1),'Claro','Discreto')},
 c_VIDRO:(v,x)=>tresT(v('VIDRO'),['Ligado','Desligado','Automático'],(k,X,o)=>k>1.500?g('wand-sparkles',X+28,62,36,o):[I(X+6,34,80,90,7,2,o),R(X+16,54,60,48,8,k<.5?L:'#2B2D34',k<.5?o*.26:o),R(X+26,68,36,5,2.500,L,o),R(X+26,80,24,4,2,L,o*.6)]),
 c_VIDRO_FOSCO:(v,x)=>tresT(v('VIDRO_FOSCO'),['Desligado','Ligado','Automático'],(k,X,o)=>k>1.500?g('wand-sparkles',X+28,62,36,o):[I(X+6,34,80,90,7,2,o),R(X+16,54,60,48,8,L,o*(k<.5?.14:.5)),R(X+26,68,36,5,2.500,k<.5?L:K,o)]),
 c_VIDRO_QUALIDADE:(v,x)=>tresT(v('VIDRO_QUALIDADE'),['Automática','Desempenho','Alta'],(k,X,o)=>[g(['wand-sparkles','zap','gem'][k],X+28,58,36,o)]),
 c_SUAVIZAR_DEGRADES:(v,x)=>[v('SUAVIZAR_DEGRADES')>1.5?seq(5).map(i=>R(28+i*52.800,28,53,106,0,AZ,.1+.2*i)):{k:'d',x:28,y:28,w:264,h:106,r:12,c:AZ,o:1},roda(x('SUAVIZAR_DEGRADES'))],
 c_TAMANHO_UI:(v,x)=>tamanhoS(pcTam(parseInt(x('TAMANHO_UI'))),x('TAMANHO_UI')),
 c_TAMANHO_AJUSTES:(v,x)=>tamanhoS(pcTam(parseInt(x('TAMANHO_AJUSTES'))),x('TAMANHO_AJUSTES')),
 c_LAYOUT_AJUSTES:v=>ab(v('LAYOUT_AJUSTES')>.5,(X,o)=>[R(X+10,32,20,92,5,L,o*.14),R(X+34,32,42,92,5,L,o*.14),R(X+80,32,42,92,5,L,o*.14),R(X+84,37,34,26,4,AZ,o*.8),[0,1,2,3].map(i=>R(X+39,42+i*16,30,5,2.500,L,o*(i?.4:1)))],(X,o)=>[0,1,2,3,4].map(i=>[R(X+18,32+i*19,96,15,4,L,o*(i==1?.3:.1)),R(X+26,37+i*19,[50,64,40,58,46][i],5,2.500,L,o*(i==1?1:.5))]),'Painel','Lista'),
 // Fluxo reúne Sobre e Elenco na mesma tela. Vitrine os separa.
 c_PAGINA_ESTILO:(v,x)=>[telaG(escolheE(x('PAGINA_ESTILO')=='Fluxo'?1:0,[
   [R(54,34,70,104,8,L,.08),I(58,38,62,82,6,1),R(138,42,110,10,4,L),[0,1,2].map(i=>R(138,62+i*12,[124,110,80][i],4,2,L,.5)),R(138,108,60,16,8,L)],
   [R(56,32,68,9,4,L),seq(3).map(i=>R(56,52+i*10,[200,184,148][i],4,2,L,.55)),
    R(56,93,54,8,4,L),seq(5).map(i=>[C(72+i*43,124,14,L,i?.45:1),C(72+i*43,121,4,K,.7),R(65+i*43,127,14,6,3,K,.7)])]
 ])),roda(x('PAGINA_ESTILO'))],
 c_DET_PROG_TRILHA:v=>ab(v('DET_PROG_TRILHA')>.5,(X,o)=>[0,1,2].map(i=>[R(X+16,44+i*24,100,8,4,L,o*.15),R(X+16,44+i*24,[100,62,0][i],8,4,MAG,o)]),(X,o)=>[P(`M${X+24} 74H${X+108}`,L,2.400,o*.3),P(`M${X+24} 74H${X+66}`,MAG,2.400,o),[0,1,2,3].map(i=>i<3?C(X+24+i*21,74,i<2.5?7:7,i<2.5?MAG:L,o):O(X+24+i*28,74,6,L,2,o*.5))],'Barras','Trilha'),
 c_LOGO_APP:v=>ab(v('LOGO_APP')>.5,(X,o)=>({k:'m',x:X+36,y:38,z:60,n:0,o}),(X,o)=>({k:'m',x:X+36,y:38,z:60,n:1,o}),'Novo','Clássico'),
 c_TECLADO_ANDROID:(v,x)=>tresT(v('TECLADO_ANDROID'),['Automático','Do app','Do Android'],(k,X,o)=>k<.5?g('wand-sparkles',X+28,62,36,o):seq(12).map(i=>R(X+10+(i%4)*19,46+Math.floor(i/4)*22,k<1.500?16:18,k<1.500?18:14,k<1.500?6:2,L,o*(i==5?1:.22)))),
 c_DET_META_EXT:v=>ab(v('DET_META_EXT'),(X,o)=>[tvz(X,o*.6),T(X+16,108,100,'Catálogo do Nuvio',9,L,o,600,'center')],(X,o)=>[tvz(X,o*.6),g('puzzle',X+55,58,22,o),T(X+16,108,100,'AIOMetadata',9,L,o,600,'center')]),
 c_HERO_ARTE_DIF:v=>ab(v('HERO_ARTE_DIF'),(X,o)=>[I(X+10,32,34,50,5,4,o),I(X+50,32,72,50,6,4,o),pe1(X,o,'A mesma arte')],(X,o)=>[I(X+10,32,34,50,5,4,o),I(X+50,32,72,50,6,8,o),pe1(X,o,'Outra arte')]),
 c_HERO_FUNDO:(v,x)=>[I(24,20,272,116,10,[0,8,2,7,0,8,2,7][v('HERO_FUNDO')]),R(24,96,272,40,0,K,.55),g('image',36,106,20),T(64,109,220,x('HERO_FUNDO'),12,L,1,700)],
 c_TRAILER_ZOOM_TPK:v=>ab(v('TRAILER_ZOOM_TPK'),(X,o)=>[R(X+14,38,104,64,6,K,o),I(X+16,49,100,42,2,0,o)],(X,o)=>[R(X+14,38,104,64,6,K,o),I(X+16,40,100,60,4,0,o)]),
 c_TRAILER_ASPECTO:(v,x)=>[R(60,26,200,112,8,K),B(60,26,200,112,8,L,2,.35),I(60,26+[8,5,0,18][v('TRAILER_ASPECTO')],200,112-2*[8,5,0,18][v('TRAILER_ASPECTO')],4,2),roda(x('TRAILER_ASPECTO'))],
 c_FOCO_TRAILER:(v,x)=>tresT(v('FOCO_TRAILER'),['Desligado','Tela cheia','No card'],(k,X,o)=>[k<.5?I(X+26,42,40,60,6,3,o):k<1.500?[I(X+6,42,80,60,6,7,o),F(`M${X+40} 63L${X+54} 72L${X+40} 81Z`,L,o)]:[I(X+6,54,24,36,4,3,o*.5),I(X+34,50,52,44,5,7,o),F(`M${X+55} 65L${X+66} 72L${X+55} 79Z`,L,o)]]),
 c_PERFIL_PESQ:v=>ab(v('PERFIL_PESQ'),(X,o)=>[g('search',X+18,44,20,o),R(X+44,46,74,16,8,L,o*.1),T(X+10,82,112,'Ninguém encontrado',9,L,o*.8,600,'center')],(X,o)=>[g('search',X+18,38,20,o),R(X+44,40,74,16,8,L,o*.1),R(X+14,70,104,34,8,L,o*.14),C(X+32,87,10,'#7C5CFF',o),T(X+48,81,66,'Marina',11,L,o,700)]),
 c_LOGIN_CODIGO:v=>ab(v('LOGIN_CODIGO'),(X,o)=>[icg(X,o,'qr-code',L,52)],(X,o)=>[g('qr-code',X+12,50,42,o),T(X+60,56,66,'420',17,L,o,700,'center'),T(X+60,76,66,'056',17,L,o,700,'center')]),
 c_GPU_EFEITOS:(v,x)=>[telaG([I(40,18,240,136,8,2,[.8,1,.6,.3][v('GPU_EFEITOS')]),v('GPU_EFEITOS')<1.500?[C(160,86,64,AZ,.18),R(86,48,148,82,14,K,.35)]:[],R(90,46,140,80,14,v('GPU_EFEITOS')>2.500?'#2B2D34':L,v('GPU_EFEITOS')>2.500?1:.24),R(108,64,80,9,4,L),R(108,84,60,6,3,L,.6),R(108,102,44,13,6.500,L)]),roda(x('GPU_EFEITOS'))],
 c_AMPLIAR_UI:(v,x)=>tresT(v('AMPLIAR_UI'),['Pela TV','Pelo app (4K)','Automático'],(k,X,o)=>k>1.500?g('wand-sparkles',X+28,62,36,o):[B(X+20,60,28,18,3,L,1.600,o*.6),seta(X+52,69,X+62,o),g(k<.5?'tv':'maximize-2',X+62,58,22,o)]),
 c_AMPLIACAO_ALGO:(v,x)=>nitido([.7,.7,1,1,.6,.2][v('AMPLIACAO_ALGO')],x('AMPLIACAO_ALGO')),
 c_AMPLIACAO_NITIDEZ:(v,x)=>nitido(.2+.8*v('AMPLIACAO_NITIDEZ'),x('AMPLIACAO_NITIDEZ')),
 c_QUALIDADE_IMG:(v,x)=>tresT(v('QUALIDADE_IMG'),['Baixa','Padrão','Alta'],(k,X,o)=>[I(X+6,36,80,60,6,0,o*[.55,.8,1][k]),k<.5?seq(20).map(i=>R(X+6+(i%5)*16,36+Math.floor(i/5)*15,16,15,0,L,(i*7%5)*.05*o)):[],seq(3).map(i=>R(X+28+i*14,106,10,6,2,L,o*(i<=k?1:.2)))]),
 c_NAV_RAPIDA:v=>ab(v('NAV_RAPIDA'),(X,o)=>[filaX(X,o,[0,8,2]),B(X+10,74,34,42,5,L,2,o),seta(X+50,40,X+76,o)],(X,o)=>[filaX(X,o,[0,8,2]),B(X+88,74,34,42,5,L,2,o),seta(X+32,40,X+58,o),seta(X+64,40,X+90,o)]),
 c_TV_HOME:v=>ab(v('TV_HOME'),(X,o)=>[tvz(X,o*.4),[0,1,2].map(i=>R(X+22+i*31,74,27,18,3,L,o*.2))],(X,o)=>[tvz(X,o*.4),T(X+22,60,80,'Nuvio',9,L,o,700),[0,8,2].map((n,i)=>I(X+22+i*31,74,27,18,3,n,o))]),
 c_FAROL_AVISOS:v=>ab(v('FAROL_AVISOS')>.5,(X,o)=>[g('sparkles',X+48,50,36,o),pe1(X,o,'Só quando eu abrir')],(X,o)=>[tvz(X,o*.5),R(X+40,46,72,18,9,'#2B2D34',o),C(X+51,55,4,'#9B8CFF',o),R(X+60,52.500,42,5,2.500,L,o)],'Só quando eu abrir','Ligado'),
 c_SENSE_SEGURAR_ILHA:v=>ab(v('SENSE_SEGURAR_ILHA')>.5,(X,o)=>pares(X,o,'chevron-up','mic'),(X,o)=>pares(X,o,'chevron-up','sliders-horizontal'),'Falar com o Sense','Central de controle'),
 c_MEDIDOR:(v,x)=>[quadroL([R(196,26,[0,46,62,78][v('MEDIDOR')],[0,18,34,58][v('MEDIDOR')],5,K,.8),v('MEDIDOR')?T(200,30,60,'60 FPS',10,VE,1,700):[],v('MEDIDOR')>1.500?T(200,45,60,'214 MB',9,L,1,600):[],v('MEDIDOR')>2.500?P('M202 78L214 68L226 74L240 64L264 70',AZ,1.800):[]]),T(40,168,240,x('MEDIDOR'),14,L,1,700,'center')],
});
const pcTam=n=>n>=50?n/100:1;
