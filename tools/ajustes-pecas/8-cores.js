const COR={Branco:'#F4F2EE',Carmesim:'#D53B45',Oceano:'#1276CE',Violeta:'#9B54C8',Esmeralda:'#218649','Âmbar':'#B85A09',Rosa:'#C93C87',Dourado:'#F2CD64',Jade:'#83E5BC','Ouro rosé':'#F1BDAB','Azul ártico':'#88E0F6',Grafite:'#A6ABB2',Champagne:'#E6D3B5','Sálvia':'#B2D5B8',Lavanda:'#C7BBF0',Vinho:'#AA5E68','Petróleo':'#038191','Índigo':'#6468D9'};
const CORLEG={Branco:'#FFFFFF',Amarelo:'#FFDE30',Verde:'#40E070',Azul:'#4E9CFF',Vermelho:'#FF5050',Preto:'#121212',Cinza:'#A6ABB2'};
const LETRA=['Inter','Montserrat','Roboto','Atkinson Hyperlegible Next'];
const corOpcao=(id,v)=>/^LEG.*COR/.test(id)?CORLEG[v]||'':/^(TEMA|FUNDO_DIN_COR)$/.test(id)?COR[v]||'':null;
const letraOpcao=(id,v)=>/FONTE$|^FONTE_UI$/.test(id)&&LETRA.indexOf(v)>0?v:null;
// Amostras que nao sao uma cor so: imagem (numero da arte), degrade ou icone.
const DISCO={'Da arte':0,Imersiva:7,Textura:8,'Textura sutil':12,Gradiente:'grad','Igual à principal':'igual'};
const claro=h=>{const n=parseInt(h.slice(1),16);return (n>>16)*.299+(n>>8&255)*.587+(n&255)*.114>150};
// Popup da escolha: sai da linha em foco. Tres formas: paleta de cores, teclado de valores curtos e lista (1, 2 ou 3 colunas).
// y = topo da linha na TV; a borda direita fica fixa ao lado da previa.
const popup=(y,o)=>{const n=o.v.length,tp=corOpcao(o.id,o.v[0])!=null?'cor':n>4&&o.v.filter(v=>/\d/.test(v)).length>n*.6&&o.v.every(v=>v.length<=10)?'num':'lista',cor=tp=='cor',num=tp=='num';
 const c=cor?(n==7?7:6):num?([5,6,9].indexOf(n)>=0?3:4):n<=7?1:n<=14?2:3,h=cor?92:num?68:c==3?56:62,gx=cor?0:8,gy=cor?0:num?8:4,l=Math.ceil(n/c),w=tp!='lista'?628:[0,628,840,1008][c],px=cor?28:16,top=num?98:88,H=top+l*h+(l-1)*gy+(cor?20:18);
 return {top,tp,c,h,w,H,gx,gy,px,x:1172-w,y:Math.max(36,Math.min(y-12,1044-H)),cw:(w-2*px-(c-1)*gx)/c}};
const lugar=(q,i)=>[q.px+(i%q.c)*(q.cw+q.gx),q.top+Math.floor(i/q.c)*(q.h+q.gy)];
