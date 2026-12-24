// Cada menu tem uma peca propria (320x200). v(id)=valor, x(id)=texto do valor, z(id,...)=contorno rosa na parte que a funcao em foco muda.
const L='#F3F2EF',K='#0B0C0E',MAG='#D93FB5',AZ='#5AA9F0',AM='#F5B93E',VE='#4CC38A',VM='#E5534B';
const mi=(a,b,t)=>a+(b-a)*t,cl=x=>x<0?0:x>1?1:x,sen=(p,d)=>Math.sin((p+(d||0))*Math.PI*2),n1=v=>Math.round(v*100)/100,seq=n=>Array.from({length:n},(_,i)=>i);
const R=(x,y,w,h,r,c,o)=>({k:'r',x,y,w:Math.max(0,w),h:Math.max(0,h),r,c,o:o==null?1:o});
const C=(x,y,r,c,o)=>({k:'c',x,y,r:Math.max(0,r),c,o:o==null?1:o}),O=(x,y,r,c,w,o)=>({k:'o',x,y,r,c,w,o:o==null?1:o});
const P=(d,c,w,o)=>({k:'p',d,c:c||L,w:w||2,o:o==null?1:o}),F=(d,c,o)=>({k:'f',d,c:c||L,o:o==null?1:o});
const T=(x,y,w,s,z,c,o,b,a)=>({k:'t',x,y,w,s:String(s),z,c,o:o==null?1:o,b:b||500,a:a||'left'});
const I=(x,y,w,h,r,n,o,fit)=>({k:'i',x,y,w,h,r,n,o:o==null?1:o,fit});
const g=(n,x,y,z,o,c)=>({k:'g',n,x,y,z,c:c||L,o:o==null?1:o});
const B=(x,y,w,h,r,c,bw,bo)=>({k:'r',x,y,w,h,r,c:L,o:0,b:c||L,bw:bw||1.2,bo:bo==null?1:bo});
const t=(x,y,s,z,o,b,w,a)=>T(x,y,w||170,s,z||9,L,o,b,a),p=(x,y,w,h,r,o)=>R(x,y,w,h,r,L,o),lin=(x,y,ws,o)=>ws.map((w,i)=>p(x,y+i*8,w,3.4,1.7,o));
const pw=s=>String(s).length*5+16,pl=(x,y,s,on,c)=>[on?C(x+4,y+8,2.800,c||VE):O(x+4,y+8,2.400,L,1.200,.5),T(x+12,y+3,pw(s)+20,s,9,L,on?1:.5,on?600:500)],
 tg=(x,y,s,o,c)=>T(x,y+3,pw(s)+20,s,9.500,c||L,o==null?1:o,700),fio=(x,y,w,o)=>R(x,y,w,.8,.4,L,o==null?.14:o);
const seta=(a,y,b,o)=>[P(`M${a} ${y}H${b}`,L,1.6,o),P(`M${b-4} ${y-4}L${b} ${y}L${b-4} ${y+4}`,L,1.6,o)];
const tv=(x,y,w,h,n,o)=>[R(x-3,y-3,w+6,h+6,7,'#2B2D34'),I(x,y,w,h,5,n||0,o)],pe=(x,y,w)=>p(x+w/2-w*.15,y,w*.3,3,1.5,.35);
const car=(x,y,w,h,o)=>h<=48?fio(x,y+h,w,o==null?.14:Math.min(.3,o*1.300)):R(x,y,w,h,6,L,(o==null?.08:o)*.42),ok=(x,y,o,c)=>[C(x,y,7,c||VE,o),P(`M${x-3} ${y}L${x-1} ${y+2.6}L${x+3.4} ${y-2.6}`,K,1.8,o)],nao=(x,y,o)=>[C(x,y,7,VM,o),P(`M${x-2.4} ${y-2.4}L${x+2.4} ${y+2.4}M${x+2.4} ${y-2.4}L${x-2.4} ${y+2.4}`,K,1.8,o)];
const tempo=(y,q,x0,w)=>[p(x0||24,y,w||272,4,2,.22),R(x0||24,y,(w||272)*q,4,2,MAG),C((x0||24)+(w||272)*q,y+2,5,L)];
const PECA={};
function peca(nome,ops,foco,ph){const m={};ops.forEach(o=>m[o.id]=o);
 const v=id=>{const o=m[id];return !o?1:o.t=='L'?(o.pc!=null?o.pc:o.on):o.t=='E'?o.i:o.t=='N'?o.q:0},x=id=>m[id]?m[id].val||'':'';
 const z=(id,a,b,c,d,r)=>(Array.isArray(id)?id.indexOf(foco)>=0:foco==id)?[B(a-3,b-3,c+6,d+6,(r||6)+3,MAG,1.8,.75+.25*sen(ph))]:[];
 return [PECA[nome](v,x,z,ph)].flat(9).filter(Boolean)}
