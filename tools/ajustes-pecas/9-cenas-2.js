// Legendas: a frase de verdade, com o estilo do valor em foco.
const FR='We have to go back.';
const quadroL=(d)=>[R(37,17,246,142,10,'#2B2D34'),I(40,20,240,136,8,0),d];
const contor=(x,y,w,z,c,e)=>[[-e,0],[e,0],[0,-e],[0,e]].map(a=>T(x+a[0],y+a[1],w,FR,z,c,1,700,'center'));
const frase=(y,c,o,z)=>T(40,y,240,FR,z||17,c||'#FFFFFF',o==null?1:o,700,'center');
const legO=(k,y)=>[frase(y,'#FFFFFF',k)];
const lingua=(s,ico,cod,d)=>[R(24,28,272,56,14,L,.09),g(ico,40,43,26),T(80,45,200,s,19,L,1,700),d];
const faixas=(a)=>[T(24,104,272,'No arquivo',10.500,L,.55,600),[['PT-BR',1],['EN',0],['ES',0]].map((q,i)=>[R(24+i*94,122,84,34,9,L,.07),T(24+i*94,131,84,q[0],12,L,.8,600,'center')])];
const bord=(q,c,y)=>[q<.5?[]:q<1.5?contor(40,y,240,17,c,1.500):T(42.500,y+2.500,240,FR,17,'#0B0C0E',.9,700,'center'),frase(y)];
Object.assign(PECA,{
 c_LEG_ESTILO_LIGADO:(v)=>ab(v('LEG_ESTILO_LIGADO'),(X,o)=>[tvz(X,o),T(X+16,84,100,'Aa',11,L,o,500,'center')],(X,o)=>[tvz(X,o),R(X+44,78,44,17,4,K,o*.7),T(X+16,80,100,'Aa',13,'#FFDE30',o,700,'center')],'Simples','Com estilo'),
 c_LEG1_OPACIDADE:(v,x)=>[quadroL(legO(parseInt(x('LEG1_OPACIDADE'))/100,122)),T(40,168,240,x('LEG1_OPACIDADE'),14,L,1,700,'center')],
 c_LEG2_OPACIDADE:(v,x)=>[quadroL([frase(126),frase(32,'#FFFFFF',v('LEG2_OPACIDADE')<.5?1:parseInt(x('LEG2_OPACIDADE'))/100,13)]),T(40,168,240,x('LEG2_OPACIDADE'),14,L,1,700,'center')],
 c_LEG1_FUNDO_OPAC:(v,x)=>[quadroL([R(62,116,196,28,6,K,v('LEG1_FUNDO_OPAC')),frase(121)]),T(40,168,240,x('LEG1_FUNDO_OPAC'),14,L,1,700,'center')],
 c_LEG1_BORDA:(v,x)=>[quadroL(bord(v('LEG1_BORDA'),K,120)),T(40,168,240,x('LEG1_BORDA'),14,L,1,700,'center')],
 c_LEG2_BORDA:(v,x)=>[quadroL([frase(126,'#FFFFFF',.55),bord(v('LEG2_BORDA')-1,K,32)]),T(40,168,240,x('LEG2_BORDA'),14,L,1,700,'center')],
 c_LEG1_COR_BORDA:(v,x)=>[quadroL([contor(40,120,240,17,CORLEG[x('LEG1_COR_BORDA')]||'#121212',1.700),frase(120)]),C(134,176,6,CORLEG[x('LEG1_COR_BORDA')]||'#121212'),T(146,169,120,x('LEG1_COR_BORDA'),14,L,1,700)],
 c_LEG2_COR_BORDA:(v,x)=>[quadroL([frase(126,'#FFFFFF',.55),contor(40,32,240,17,CORLEG[x('LEG2_COR_BORDA')]||'#121212',1.700),frase(32)]),T(40,168,240,x('LEG2_COR_BORDA'),14,L,1,700,'center')],
 c_LEG_CONTORNO_COR:(v,x)=>[quadroL([contor(40,120,240,17,CORLEG[x('LEG_CONTORNO_COR')]||'#121212',1.700),frase(120)]),T(40,168,240,x('LEG_CONTORNO_COR'),14,L,1,700,'center')],
 c_LEG1_ESPACO:(v,x)=>[quadroL([frase(128),frase(108-v('LEG1_ESPACO')*22)]),T(40,168,240,x('LEG1_ESPACO'),14,L,1,700,'center')],
 c_LEG2_POS:(v)=>ab(v('LEG2_POS')>.5,(X,o)=>[tvz(X,o),R(X+36,45,60,6,3,'#FFDE30',o),R(X+28,86,76,7,3,L,o)],(X,o)=>[tvz(X,o),R(X+36,75,60,6,3,'#FFDE30',o),R(X+28,86,76,7,3,L,o)],'No topo','Junto da principal'),
 c_LEG2_POSICAO:(v,x)=>[quadroL([frase(134,'#FFFFFF',.5,13),frase(28+Math.max(0,v('LEG2_POSICAO')-1)*11,'#FFDE30',1,13)]),T(40,168,240,x('LEG2_POSICAO'),14,L,1,700,'center')],
 c_LEG_ASS_PESO:(v,x)=>[quadroL(v('LEG_ASS_PESO')<1.5?[T(48,30,130,'We have',15,AM,1,700),T(140,62,130,'to go',19,MAG,1,700),T(70,122,200,'back.',22,AZ,v('LEG_ASS_PESO')<.5?.8:1,700)]:frase(126)),T(40,168,240,x('LEG_ASS_PESO'),14,L,1,700,'center')],
 c_LEG_MOSTRAR:(v)=>ab(v('LEG_MOSTRAR')>.5,(X,o)=>rol(X,o,['PT-BR','EN']),(X,o)=>rol(X,o,['PT-BR','EN','ES','FR']),'Só meus idiomas','Todas'),
 c_LEG_SYNC_AUTO:(v)=>ab(v('LEG_SYNC_AUTO'),(X,o)=>[ondaX(X+14,54,18,o),R(X+34,84,40,11,4,L,o),R(X+84,84,34,11,4,L,o)],(X,o)=>[ondaX(X+14,54,18,o),R(X+16,84,40,11,4,VE,o),R(X+66,84,34,11,4,VE,o)]),
 c_LEG_SYNC_AUDIO:(v)=>ab(v('LEG_SYNC_AUDIO'),(X,o)=>[icg(X,o,'captions'),pe1(X,o,'Só o tempo do arquivo')],(X,o)=>[ondaX(X+14,52,18,o),g('captions',X+53,72,26,o),pe1(X,o,'Ouve a fala')]),
 c_LEG_SYNC_AUDIO_MOVEL:(v)=>ab(v('LEG_SYNC_AUDIO_MOVEL'),(X,o)=>[icg(X,o,'wifi'),pe1(X,o,'Só no Wi-Fi ou cabo')],(X,o)=>[g('wifi',X+24,52,34,o),g('smartphone',X+74,52,34,o),pe1(X,o,'Até 150 MB')]),
 c_LEG_QUEIMAR:(v)=>ab(v('LEG_QUEIMAR'),(X,o)=>[tvz(X,o),R(X+30,106,72,10,4,L,o)],(X,o)=>[tvz(X,o),R(X+30,84,72,10,4,AM,o),pe1(X,o,'Dentro da imagem')]),
 c_AUD_LINGUA:(v,x)=>lingua(x('AUD_LINGUA'),'audio-lines','',faixas(0)),
 c_LEG_LINGUA:(v,x)=>lingua(x('LEG_LINGUA'),'captions','',[I(24,98,272,72,9,0),R(90,148,140,13,4,K,.6),R(100,152,120,5,2.500,L)]),
 c_LEG_LINGUA2:(v,x)=>lingua(x('LEG_LINGUA2'),'captions','',[I(24,98,272,72,9,0),R(110,104,100,12,4,K,.6),R(120,107.500,80,5,2.500,'#FFDE30'),R(100,155,120,5,2.500,L,.6)]),
});
