// Estilo do visual novo do Companion (/c/novo). Nasceu do prototipo companion3.
export const CSS_NOVO = String.raw`@font-face{font-family:Inter;src:url(/c/f/inter.woff2);font-weight:100 900;font-display:swap}
@font-face{font-family:Ph;src:url(/c/f/ph.woff2)}
@font-face{font-family:PhF;src:url(/c/f/phf.woff2)}
:root{--bg:#0B0C0E;--fg:#F3F2EF;--fg66:#F3F2EFA8;--fg45:#F3F2EF73;--chip:#FFFFFF14;--seg:#FFFFFF24;--barra:#17181CEB;--folha:#1F2127;--fio:#FFFFFF14;--acento:#C93C87;--acento-tinta:#fff;--acento-fraco:#C93C872E;--focus:#FEAFD1;--accent:var(--acento);--ink:var(--acento-tinta);--marca:var(--focus);--ok:#4CC38A;--warn:#E8B84A;--crit:#E5534B;--estrela:#F5C84C;--q:11,12,14;--mola:cubic-bezier(.2,1.2,.3,1);--sai:cubic-bezier(.4,0,1,1)}
@supports (transition-timing-function:linear(0,1)){:root{--mola:linear(0,.009,.035 2.1%,.141,.281 6.7%,.723 12.9%,.938 16.7%,1.017,1.077,1.121,1.149 24.3%,1.159,1.163,1.161,1.154 29.9%,1.129 32.8%,1.051 39.6%,1.017 43.1%,.991,.977 51%,.974 53.8%,.975 57.1%,.997 69.8%,1.003 76.9%,1.004 83.8%,1)}}
[data-tema=claro]{--bg:#F3F2EF;--fg:#0B0C0E;--fg66:#0B0C0EA8;--fg45:#0B0C0E80;--chip:#FFFFFFB8;--seg:#FFFFFF;--barra:#FFFFFFEB;--folha:#fff;--fio:#0B0C0E14;--acento-fraco:color-mix(in srgb,var(--acento) 14%,transparent);--ok:#1E7A4C;--warn:#8A5A00;--crit:#B42318;--estrela:#C98700;--q:243,242,239}
*{box-sizing:border-box;margin:0;-webkit-tap-highlight-color:transparent}
html,body{height:100%;background:var(--bg);overflow:hidden}
body{font:400 16px/1.4 Inter,system-ui,sans-serif;color:var(--fg);display:grid;place-items:center;user-select:none;-webkit-user-select:none}
button,input,textarea{font:inherit;color:inherit;border:0;background:none;padding:0;text-align:left}
input,textarea{outline:0;user-select:text;-webkit-user-select:text;caret-color:var(--marca)}
input::placeholder,textarea::placeholder{color:var(--fg66)}
button{cursor:pointer;touch-action:manipulation;transition:transform .5s var(--mola),background-color .2s,color .2s,opacity .2s}
button:active{transform:scale(.95);transition-duration:.08s}
:focus-visible{outline:2px solid var(--marca);outline-offset:3px}
h1{font-size:28px;line-height:1.15;letter-spacing:-.6px;text-wrap:balance}h2{font-size:22px;line-height:1.15}
small{font-size:13px;font-weight:500;color:var(--fg66);display:block}
.i{font:normal 24px/1 Ph;flex:none}.f{font-family:PhF}
#fone{position:relative;width:100%;max-width:430px;height:100%;max-height:932px;overflow:hidden;background:var(--bg);isolation:isolate;display:flex;flex-direction:column}
@media(min-width:480px){#fone{width:390px;height:min(844px,100%);border-radius:44px}}
#luz{position:absolute;inset:0;z-index:-1;overflow:hidden}
#luz i{position:absolute;left:-30%;right:-30%;top:-60px;height:600px;background-size:cover;background-position:center;filter:blur(70px) saturate(1.25);opacity:0;will-change:transform,opacity;transition:opacity .9s;animation:respira 9s ease-in-out infinite alternate}
#luz i.on{opacity:.85}
#luz:after{content:"";position:absolute;inset:0;background:linear-gradient(rgba(var(--q),.2),rgba(var(--q),.6) 45%,rgb(var(--q)) 80%)}
@keyframes respira{to{transform:scale(1.12) translateY(14px)}}
#topo{display:grid;grid-template-columns:minmax(0,1fr) auto;align-items:center;gap:8px;padding:4px 16px 12px;flex:none;height:56px}
#nMarcaApp{display:flex;align-items:center;gap:7px;min-width:0;padding-left:2px}
#nMarcaApp>svg{width:24px;height:27px;flex:none;filter:drop-shadow(0 3px 8px #0003)}
#nMarcaApp>span{display:grid;gap:1px;line-height:1;min-width:0}
#nMarcaApp b{font-size:16px;line-height:18px;letter-spacing:-.3px;white-space:nowrap}
#nMarcaApp .nSubMarca{font-size:8px;font-weight:700;line-height:11px;letter-spacing:1.15px;text-transform:uppercase;color:var(--fg66);white-space:nowrap}
.pes{width:44px;height:44px;border-radius:99px;display:grid;place-items:center;font-weight:700;color:#fff;flex:none}.pes.s{width:28px;height:28px;font-size:12px}#eu{width:40px;height:40px}
.p1{background:#7C5CFF}.p2{background:#E0565B}.p3{background:#00A88F}.p4{background:#F0A030}
#tv{position:relative;margin:0 16px 20px;height:201px;border-radius:20px;overflow:hidden;background:#050607;color:#F3F2EF;flex:none;box-shadow:0 24px 60px -20px #000A;transition:height .5s cubic-bezier(.2,.9,.25,1),margin .5s cubic-bezier(.2,.9,.25,1),opacity .3s,transform .55s var(--mola)}
#tv:after{content:"";position:absolute;inset:0;border-radius:inherit;box-shadow:inset 0 0 0 1px #FFFFFF1F;pointer-events:none}
#tv.fora{height:0;margin-bottom:0;opacity:0;transform:scale(.94)}
#tv>div{position:absolute;inset:0;animation:liga .6s both}#tv>div.sai{animation:apaga .3s both}
@keyframes liga{from{opacity:0;filter:brightness(2.2) blur(8px)}}@keyframes apaga{to{opacity:0}}@keyframes surge{from{opacity:0}}
.arte{position:absolute;inset:0;background-size:cover;background-position:center 30%;animation:deriva 18s ease-in-out infinite alternate}
@keyframes deriva{from{transform:scale(1.02)}to{transform:scale(1.1) translateX(-1.5%)}}
.arte:after{content:"";position:absolute;inset:0;background:linear-gradient(#0B0C0E00 35%,#0B0C0EE6)}
.apagada .arte:after{background:#0B0C0ECC}
.tvc{position:absolute;inset:0;padding:16px;display:flex;flex-direction:column;justify-content:flex-end;gap:8px}.tvc.m{justify-content:center;align-items:center;gap:12px}
.logo{height:38px;max-width:190px;object-fit:contain;object-position:left}
#palco{flex:1;min-height:0;position:relative}
.v{position:absolute;inset:-14px 0 0;padding:14px 16px 112px;overflow-y:auto;overscroll-behavior:contain;scrollbar-width:none;display:flex;flex-direction:column;gap:18px}.v::-webkit-scrollbar{display:none}.v{-webkit-mask:linear-gradient(#000 calc(100% - 110px),#0000 calc(100% - 40px));mask:linear-gradient(#000 calc(100% - 110px),#0000 calc(100% - 40px))}.v.semaba{padding-bottom:30px;-webkit-mask:none;mask:none}
.v>*{animation:sobe .62s var(--mola) both;animation-delay:calc(var(--n,0)*45ms);flex-shrink:0}
.v.sai{pointer-events:none;animation:vai .16s var(--sai) both}
@keyframes sobe{from{opacity:0;transform:translateY(26px) scale(.98)}}@keyframes vai{to{opacity:0;transform:translateY(-8px)}}
#abas{position:absolute;left:16px;right:16px;bottom:max(24px,env(safe-area-inset-bottom));height:62px;border-radius:99px;padding:5px;display:flex;background:var(--barra);backdrop-filter:blur(40px) saturate(1.4);-webkit-backdrop-filter:blur(40px) saturate(1.4);box-shadow:inset 0 0 0 1px var(--fio),0 8px 24px #0006;transition:transform .6s var(--mola),opacity .2s;z-index:3}
#abas.fora{transform:translateY(110px);opacity:0;pointer-events:none;visibility:hidden}
#abas button{flex:1;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;font-size:11px;font-weight:500;color:var(--fg66);position:relative}
#abas button.on{color:var(--fg);font-weight:700}#abas button.on .i{animation:bate .45s var(--mola)}#abas .i{font-size:23px}
#lente{transform:translateX(calc(var(--k,0)*100%));position:absolute;top:5px;bottom:5px;left:5px;width:calc((100% - 10px)/5);border-radius:99px;background:var(--seg);transition:transform .6s var(--mola)}
@keyframes bate{from{transform:scale(1.6);opacity:0}}
#camada{position:absolute;inset:0;z-index:5;pointer-events:none}
.veu{position:absolute;inset:0;background:#0008;pointer-events:auto;animation:surge .25s both}
.folha{position:absolute;left:8px;right:8px;bottom:8px;border-radius:36px;background:var(--folha);padding:12px 16px 20px;display:grid;gap:14px;pointer-events:auto;animation:folha .5s cubic-bezier(.2,.9,.25,1) both;touch-action:pan-y}
.folha:before{content:"";width:36px;height:5px;border-radius:9px;background:var(--fg45);justify-self:center}
@keyframes folha{from{transform:translateY(105%)}}
.fechando *{pointer-events:none}.fechando .veu{opacity:0;transition:opacity .2s}.fechando .folha{transform:translateY(110%)!important;transition:transform .22s var(--sai)}
.chamado{position:absolute;left:8px;right:8px;top:48px;border-radius:32px;background:var(--folha);padding:16px;display:grid;gap:16px;pointer-events:auto;box-shadow:0 16px 40px #000A;animation:ilha .75s var(--mola) both;transform-origin:22% 20px}
@keyframes ilha{from{transform:scale(.5,.22);border-radius:99px;opacity:.4}}
.fechando .chamado{transform:scale(.5,.2);opacity:0;transition:.2s var(--sai)}
.selao{width:52px;height:52px;border-radius:16px;background:var(--accent);color:var(--ink);display:grid;place-items:center;flex:none}.selao .i{font-size:28px;animation:toca 1.1s .4s both}
@keyframes toca{20%{transform:rotate(-14deg)}40%{transform:rotate(12deg)}60%{transform:rotate(-7deg)}80%{transform:rotate(4deg)}}
.aviso{position:absolute;left:0;right:0;bottom:104px;display:flex;justify-content:center;animation:msg .5s var(--mola) both}.aviso p{background:var(--fg);color:var(--bg);border-radius:99px;padding:12px 18px;font-weight:700;font-size:13px;display:flex;gap:8px;align-items:center}.aviso .i{font-size:18px}
#fone :is(.b,.r,.selao,.msg p,.scrub u,.selo){transition:background-color .45s,color .45s,transform .55s var(--mola)}
.fim{margin-top:auto;display:flex;flex-direction:column;gap:10px}
.lado{display:flex;gap:10px;align-items:center}.entre{display:flex;justify-content:space-between;align-items:center;gap:12px}.meio{justify-content:center;text-align:center}
.ch p{color:var(--fg66);margin-top:8px}
.b{width:100%;min-height:54px;height:auto;flex:none;border-radius:99px;display:flex;gap:10px;align-items:center;justify-content:center;font-weight:700;background:var(--chip);white-space:normal;text-align:center;padding:10px 18px}
.lado .b{flex:1 1 0;width:auto}.b.pri{background:var(--accent);color:var(--ink)}.b.cla{background:var(--fg);color:var(--bg)}.b.per{background:#EE4D4D1F;color:var(--crit)}.b[disabled]{opacity:.45}.b .i{font-size:20px}
.gira{animation:gira 1s linear infinite}@keyframes gira{to{transform:rotate(1turn)}}
.bl{background:var(--chip);border-radius:24px;overflow:hidden;padding:4px 0}
.li{display:flex;gap:14px;align-items:center;width:100%;min-height:64px;padding:10px 16px;position:relative}
.li+.li:before{content:"";position:absolute;top:0;right:0;left:54px;height:1px;background:var(--fio)}
.li>div{flex:1;min-width:0}.li b{font-weight:500;overflow-wrap:anywhere}.li em{font-style:normal;font-size:13px;font-weight:700}.li>.seta{font-size:16px;color:var(--fg45)}button.li:active{transform:none;background:var(--fio)}
.li.sel>.i{color:var(--marca)}
.nSecao{display:grid;gap:10px}
#v-tv{gap:13px}
:root:not([data-duo=aberto],[data-duo=mesa]) #v-tv{top:0;padding-top:0}
#v-tv .nSecao{gap:9px}
#v-tv .quad{height:80px}
#v-tv .bl:has(>.nTvAtiva:only-child){padding-block:0}
[data-duo=fechado] #v-tv{gap:10px}
[data-duo=fechado] #v-tv .quad{height:74px}
[data-duo=fechado] #v-tv .li{min-height:60px}
.nSecaoTopo{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:0 4px}
.nSecaoTopo h2{font-size:11px;line-height:1.3;letter-spacing:1.4px;font-weight:700;color:var(--fg66);text-transform:uppercase}
.nSecaoTopo span{font-size:12px;color:var(--fg66)}
.nAjuda{display:block;text-align:center;color:var(--fg66);margin-top:-2px}
.nTvAtiva{background:var(--acento-fraco)}
.nTvAtiva>.i{color:var(--marca)}
.nTag{flex:none;border-radius:99px;background:var(--seg);color:var(--fg66);padding:5px 9px;font-size:11px;font-weight:700;white-space:nowrap}
.nTag.ok{background:#4CC38A1F;color:var(--ok)}
.nTag.warn{background:#E8B84A1F;color:var(--warn)}
.nMini{height:44px;padding:0 13px;font-size:12px;line-height:1.15;box-shadow:inset 0 0 0 1px var(--fio)}
.nAtualiza{margin-right:-4px;color:var(--fg66)}
.nLinhaConta small{overflow-wrap:anywhere;display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;overflow:hidden}
.nAvatar{overflow:hidden;background:var(--accent);color:var(--ink);box-shadow:inset 0 0 0 1px var(--fio)}
.nAvatar img{display:block;width:100%;height:100%;object-fit:cover}
.nLinhaConta .nAvatar{width:40px;height:40px;font-size:16px}
#folha-nuvio .li:has(.nAvatar):before{left:74px}
.nTvEscolher{display:flex;flex:1;min-width:0;min-height:44px;align-items:center;text-align:left;gap:14px}
.nTvEscolher>div{flex:1;min-width:0}
.nTira{color:var(--fg45);background:transparent}
.nTira:hover{color:var(--crit)}
.nDivisor{display:flex;align-items:center;gap:10px;color:var(--fg66);font-size:10px;font-weight:700;letter-spacing:1px;text-transform:uppercase}
.nDivisor:before,.nDivisor:after{content:"";height:1px;background:var(--fio);flex:1}
.c{height:44px;padding:0 16px;border-radius:99px;background:var(--chip);font-size:13px;font-weight:700;white-space:nowrap;flex:none}.c.on{background:var(--fg);color:var(--bg)}
.chips{display:flex;gap:8px;flex-wrap:wrap}
.r{width:64px;height:64px;border-radius:99px;background:var(--chip);display:grid;place-items:center;flex:none}.r .i{font-size:28px}.r.g{width:88px;height:88px;background:var(--fg);color:var(--bg)}.r.g .i{font-size:40px}.r.pq{width:44px;height:44px}.r.pq .i{font-size:20px}.r.on{color:var(--marca)}
.r.md{width:52px;height:52px}.r.md .i{font-size:24px}.r.g.md{width:72px;height:72px}.r.g.md .i{font-size:34px}
.digs{display:grid;grid-template-columns:repeat(6,1fr);gap:10px;position:relative}.digs span{height:64px;border-radius:16px;background:var(--chip);display:grid;place-items:center;font-size:28px;font-weight:700}.digs span.f{box-shadow:inset 0 0 0 2px var(--marca)}.digs b{animation:bate .45s var(--mola)}.digs input{position:absolute;inset:0;opacity:0;width:100%}
.cod{font-size:34px;font-weight:700;letter-spacing:4px}
.metrica{font-size:56px;font-weight:700;letter-spacing:-2px;line-height:1.1;font-variant-numeric:tabular-nums}
.barra{height:6px;border-radius:9px;background:var(--seg);overflow:hidden;margin:12px 0}.barra i{display:block;height:100%;background:var(--fg);transform-origin:left}
.painel{background:#0E0F12DB;border-radius:16px;padding:16px;width:250px;font-size:13px;backdrop-filter:blur(20px);animation:cresce .7s var(--mola) both}.painel small{color:#F3F2EFA8}.painel div{display:flex;gap:8px;margin-top:12px}.painel span{padding:7px 12px;border-radius:99px;background:#FFFFFF14;font-size:11px;font-weight:700;transition:.25s}.painel .on{background:#F3F2EF;color:#0B0C0E}
@keyframes cresce{from{opacity:0;transform:scale(.8) translateY(20px)}}
.tvbusca{display:flex;gap:10px;align-items:center;background:#1F2127;border-radius:99px;padding:9px 14px;font-size:13px;font-weight:700;min-height:38px}.tvres{display:flex;gap:8px;height:110px}.tvres img{height:110px;border-radius:8px;animation:sobe .5s var(--mola) both}
.tvcampo{border-radius:99px;background:#FFFFFF24;box-shadow:inset 0 0 0 2px var(--marca);height:48px;padding:0 16px;display:flex;align-items:center;font-size:13px;font-weight:700;overflow:hidden;white-space:nowrap}
.pinos{display:flex;gap:14px}.pinos i{width:16px;height:16px;border-radius:9px;background:#FFFFFF24;animation:pino 3s infinite both}@keyframes pino{10%,85%{background:#F3F2EF;transform:scale(1.15)}}
.scrub{height:44px;border-radius:16px;background:var(--chip);position:relative;touch-action:none;cursor:ew-resize;transition:transform .5s var(--mola)}.scrub.pega{transform:scaleY(1.25)}
.scrub i{position:absolute;left:0;top:0;bottom:0;background:var(--seg);border-radius:16px 4px 4px 16px}.scrub u{position:absolute;top:0;bottom:0;width:4px;margin-left:-2px;border-radius:4px;background:var(--marca)}
.scrub em{position:absolute;bottom:52px;transform:translateX(-50%) scale(.6);opacity:0;background:var(--fg);color:var(--bg);font:700 17px/1 Inter;padding:9px 12px;border-radius:12px;transition:transform .4s var(--mola),opacity .15s;font-variant-numeric:tabular-nums;pointer-events:none}.scrub.pega em{transform:translateX(-50%) scale(1,.8);opacity:1}
.tempos{display:flex;justify-content:space-between;font-size:13px;margin-top:8px;font-variant-numeric:tabular-nums}
.fx{flex:1;height:60px;border-radius:20px;background:var(--chip);padding:0 16px;display:flex;gap:12px;align-items:center;font-weight:700}
.microfone[aria-pressed=true]{background:var(--accent);color:var(--ink)}.escuta:empty{display:none}.escuta{display:flex;gap:10px;align-items:center}.escuta i{width:10px;height:10px;border-radius:50%;background:var(--marca);animation:escuta 1.2s ease-in-out infinite alternate}@keyframes escuta{to{box-shadow:0 0 0 5px var(--acento-fraco);transform:scale(.8)}}
.busca{height:56px;border-radius:99px;background:var(--seg);display:flex;align-items:center;gap:12px;padding:0 6px 0 18px}.busca input{flex:1;min-width:0;height:100%;font-size:17px;font-weight:500}
.fila{display:flex;gap:10px;overflow-x:auto;margin:0 -16px;padding:0 16px;scrollbar-width:none}.fila>*{flex:none}.fila img,.cart{width:104px;aspect-ratio:2/3;object-fit:cover;border-radius:12px;display:block}
.escolhas{align-items:flex-end;height:264px}.escolhas img{width:116px;border-radius:16px;transition:width .6s var(--mola),opacity .3s;opacity:.6}.escolhas .on img{width:172px;opacity:1}
.quad{flex:1;height:88px;border-radius:20px;background:var(--chip);display:flex;flex-direction:column;align-items:center;justify-content:center;gap:8px;font-size:13px;font-weight:700}.quad .i{font-size:26px}
.sala{border-radius:24px;overflow:hidden;background:var(--chip)}.capa{height:190px;position:relative;overflow:hidden}.sala .d{padding:16px;display:grid;gap:14px}
.pilha{position:relative;flex:1 0 330px;max-height:462px;touch-action:none}
.carta{position:absolute;inset:0 19px;border-radius:28px;overflow:hidden;background-size:cover;background-position:center;display:flex;flex-direction:column;justify-content:flex-end;padding:20px;color:#F3F2EF;box-shadow:0 24px 50px #0009;cursor:grab}.carta:before{content:"";position:absolute;inset:0;background:linear-gradient(#0B0C0E00 45%,#0B0C0EE6)}.carta>*{position:relative}.carta small{color:#F3F2EFE0}
.selo{position:absolute!important;top:22px;font-weight:700;font-size:22px;padding:8px 16px;border-radius:99px;background:#F3F2EF;color:#0B0C0E;opacity:0}.sim{left:20px;background:var(--accent);color:var(--ink)}.nao{right:20px}.sup{left:20px;background:#F5C84C;color:#141000}
.passos{display:flex;gap:6px}.passos i{flex:1;height:4px;border-radius:4px;background:var(--fg45);transition:background .3s}.passos .on{background:var(--fg)}
.leque{position:relative;height:326px}.leque img{position:absolute;left:50%;top:4px;width:208px;margin-left:-104px;border-radius:24px;aspect-ratio:2/3;box-shadow:0 20px 60px #000B;animation:leque 1s var(--mola) both}@keyframes leque{from{transform:translateY(80px) scale(.5)}}
.voto{display:grid;justify-items:center;gap:4px;max-width:100%;min-width:80px;text-align:center}
.voto bdi{max-width:14ch;overflow-wrap:anywhere;font-weight:620;font-size:15px;line-height:1.2}
.finais{display:grid;grid-template-columns:1fr 1fr;gap:14px}.finais>div{display:grid;gap:10px}.finais img{width:100%;aspect-ratio:2/3;object-fit:cover;border-radius:24px;transition:box-shadow .2s,transform .5s var(--mola)}.finais .on img{box-shadow:0 0 0 4px var(--marca)}.finais .sorte img{transform:scale(.94)}
.chat{flex:1 1 0!important;min-height:80px;overflow:hidden;display:flex;flex-direction:column;justify-content:flex-end;gap:8px}.msg{display:flex;gap:8px;align-items:flex-end;animation:msg .55s var(--mola) both;transform-origin:left bottom}.msg p{background:var(--seg);border-radius:18px 18px 18px 6px;padding:9px 14px;user-select:text}.msg.eu{justify-content:flex-end;transform-origin:right bottom}.msg.eu p{background:var(--accent);color:var(--ink);border-radius:18px 18px 6px 18px}
@keyframes msg{from{opacity:0;transform:scale(.6) translateY(20px)}}
.voa{position:absolute;bottom:20px;font:normal 34px/1 PhF;color:#fff;pointer-events:none;animation:voa 1.9s cubic-bezier(.2,.7,.4,1) both}@keyframes voa{0%{opacity:0;transform:translateY(40px) scale(.3)}15%{opacity:1;transform:scale(1.25)}100%{opacity:0;transform:translate(var(--dx),-130px) rotate(var(--r)) scale(.9)}}
.estrelas{display:flex;touch-action:none}.estrelas button{padding:5px 6px 5px 0}.estrelas .i{font-size:34px;color:var(--fg45);display:block}.estrelas .on .i{color:var(--estrela);font-family:PhF;animation:bate .45s var(--mola)}
.area{background:var(--chip);border-radius:24px;padding:16px;display:flex;flex-direction:column;gap:8px}.area textarea{resize:none;height:76px;font-size:17px;font-weight:500}
.campo{display:block;background:var(--chip);border-radius:16px;padding:11px 16px}.campo input{width:100%;font-weight:500}.campo:focus-within{box-shadow:inset 0 0 0 2px var(--marca)}
.segm{position:relative;display:flex;background:var(--chip);border-radius:99px;padding:4px}.segm button{flex:1;height:44px;text-align:center;font-weight:700;color:var(--fg66);position:relative}.segm .on{color:var(--fg)}.segm i{position:absolute;top:4px;bottom:4px;left:4px;width:calc(50% - 4px);border-radius:99px;background:var(--seg);transition:transform .5s var(--mola)}.segm.dois i{transform:translateX(100%)}.segm.tres i{width:calc(33.333% - 3px)}.segm.tres.p2 i{transform:translateX(100%)}.segm.tres.p3 i{transform:translateX(200%)}
.sw{width:52px;height:32px;border-radius:99px;background:var(--seg);padding:3px;flex:none}.sw:after{content:"";display:block;width:26px;height:26px;border-radius:99px;background:#fff;transition:transform .45s var(--mola);box-shadow:0 1px 4px #0005}.sw.on{background:var(--ok)}.sw.on:after{transform:translateX(20px)}
.canal .r{background:none}.canal.oculto>div,.canal.oculto>.alca{opacity:.45}.alca{cursor:grab;color:var(--fg45);touch-action:none;padding:10px 4px;margin:-10px -4px}.canal.leva{z-index:3;background:var(--folha);border-radius:16px;box-shadow:0 12px 30px #0008}
.sev{width:8px;height:8px;border-radius:9px;flex:none}.reg .li{min-height:56px;padding:8px 16px;font-size:13px}.reg .li:before{left:16px}
.onda{display:flex;gap:6px;height:120px;align-items:center;justify-content:center}.onda i{width:8px;height:100%;border-radius:9px;background:var(--fg);transform:scaleY(.1);animation:onda .9s ease-in-out infinite alternate}@keyframes onda{to{transform:scaleY(var(--h))}}
.mini{width:112px;height:63px;border-radius:10px;object-fit:cover;flex:none}
@media(max-height:760px){#tv{height:150px}.leque{height:250px}.leque img{width:160px;margin-left:-80px}}
@media(prefers-reduced-motion:reduce){*,:before,:after{animation-duration:.12s!important;animation-delay:0s!important;animation-iteration-count:1!important;transition-duration:.12s!important}.v>*,.msg,.folha,.chamado,.painel,.leque img,.tvres img,.digs b{animation-name:surge!important}.voa{display:none}}
[data-tema=claro] :is(#lente,.sw:not(.on),.scrub i){background:#0B0C0E1F}[data-tema=claro] .segm{background:#0B0C0E14}
[data-tema=claro] :is(.area,.bl) .c:not(.on){background:#0B0C0E14}
[data-tema=claro] .folha .digs span{background:#0B0C0E14}
.casa{display:flex;justify-content:center;gap:16px;padding:6px 0 2px}.casa i,.casa span{width:58px;height:58px;border-radius:15px;background:var(--chip)}.casa span{box-shadow:0 0 0 2px var(--marca);background:none}.casa img{width:58px;height:58px;border-radius:15px;display:block;animation:pousa .7s .35s var(--mola) both}
@keyframes pousa{from{transform:translateY(-70px) scale(1.5);opacity:0}}
[data-tema=claro] .casa i{background:#0B0C0E14}
.folha .ch{display:block}.folha .ch p{margin-top:6px}
.inst{list-style:none;padding:0;display:grid}.inst li{display:flex;gap:14px;align-items:center;min-height:60px;padding:8px 4px;animation:sobe .5s var(--mola) both}.inst li+li{border-top:1px solid var(--fio)}.inst li:nth-child(1){animation-delay:.1s}.inst li:nth-child(2){animation-delay:.18s}.inst li:nth-child(3){animation-delay:.26s}.inst b{font-weight:700}
.perm{padding:16px;display:grid;grid-template-columns:auto 1fr;gap:14px;align-items:center}.perm .b{grid-column:1/-1}
@media(prefers-reduced-motion:reduce){*,*:before,*:after{animation-duration:.01ms!important;animation-iteration-count:1!important;animation-delay:0s!important;transition-duration:.01ms!important}}
#esq{display:none}
[data-duo]{--lat:max(84px,env(safe-area-inset-right))}
[data-duo] #fone{width:100%;max-width:none;height:100%;max-height:none;border-radius:0}
[data-duo] #topo{height:60px;padding:14px 20px 6px}
[data-duo] #tv{margin:0 20px 16px}
/* barra na lateral: a hora e a câmera ficam em cima, as abas embaixo, perto do polegar */
[data-duo=fechado] #fone{padding-right:var(--lat)}
[data-duo=fechado] #tv{height:clamp(150px,29vh,196px)}[data-duo=fechado] #tv.fora{height:0;margin-bottom:0}
[data-duo] :is(.v,.v.semaba){padding:14px 20px 20px;-webkit-mask:none;mask:none;gap:16px}
[data-duo] .fila{margin:0 -20px;padding:0 20px}
:is([data-duo=fechado],[data-duo=aberto]) #abas{left:auto;right:calc((var(--lat) - 52px)/2);bottom:max(20px,env(safe-area-inset-bottom));width:52px;height:auto;flex-direction:column;border-radius:26px;padding:4px}
:is([data-duo=fechado],[data-duo=aberto]) #abas button{flex:none;width:44px;height:46px;gap:0;font-size:0}:is([data-duo=fechado],[data-duo=aberto]) #abas button .i{font-size:22px}
:is([data-duo=fechado],[data-duo=aberto]) #lente{top:4px;left:4px;right:4px;width:auto;height:46px;bottom:auto;border-radius:23px;transform:translateY(calc(var(--k,0)*100%))}
:is([data-duo=fechado],[data-duo=aberto]) #abas.fora{transform:translateX(90px)}
[data-duo=fechado] .r:not(.pq,.md){width:58px;height:58px}[data-duo=fechado] .r.g:not(.md){width:76px;height:76px}
[data-duo=fechado] .leque{height:236px}[data-duo=fechado] .leque img{width:150px;margin-left:-75px}
[data-duo=fechado] .pilha{flex-basis:260px}[data-duo=fechado] .pilha .carta{inset:0 44px}
[data-duo=fechado] .finais img{aspect-ratio:1}
[data-duo=fechado] .folha{right:calc(var(--lat) + 8px);border-radius:32px;max-height:calc(100% - 16px);overflow-y:auto}
[data-duo=fechado] .chamado{right:calc(var(--lat) + 8px);top:10px}
[data-duo=fechado] .aviso{right:var(--lat);bottom:24px}

/* aberto: TV e controle de um lado da dobra, a tarefa do outro */
:is([data-duo=aberto],[data-duo=mesa]) :is(.so-largo){display:grid;gap:14px}
:is([data-duo=aberto],[data-duo=mesa]) .so-fino{display:none}
[data-duo=aberto] #fone{display:grid;grid-template:"topo palco" auto "tv palco" auto "esq palco" minmax(0,1fr)/50% minmax(0,1fr);padding-right:0}
[data-duo=aberto] #topo{grid-area:topo;padding-right:28px}
[data-duo=aberto] #tv{grid-area:tv;height:auto;aspect-ratio:16/9;max-height:46vh;margin:0 28px 20px 20px;border-radius:24px}
[data-duo=aberto] #palco{grid-area:palco;margin-right:var(--lat)}
[data-duo=aberto] :is(.v,.v.semaba){inset:0;padding:20px 12px 20px 28px}
[data-duo=aberto] .fila{margin:0 -12px 0 -28px;padding:0 12px 0 28px}
:is([data-duo=aberto],[data-duo=mesa]) :is(#esq,.padrao){display:flex;flex-direction:column;gap:18px;min-height:0}
[data-duo=aberto] #esq{grid-area:esq;padding:0 28px 20px 20px;overflow-y:auto;scrollbar-width:none}
#esq>*{animation:sobe .62s var(--mola) both;flex-shrink:0}
#esq .meio .r.g{margin:0 6px}
:is([data-duo=aberto],[data-duo=mesa]) #luz i{height:120%}
:is([data-duo=aberto],[data-duo=mesa]) #luz:after{background:linear-gradient(100deg,rgba(var(--q),.25),rgba(var(--q),.75) 50%,rgb(var(--q)) 88%)}
[data-duo=aberto] .tvres,[data-duo=aberto] .tvres img{height:150px}[data-duo=mesa] .tvres,[data-duo=mesa] .tvres img{height:210px}
:is([data-duo=aberto],[data-duo=mesa]) .logo{height:52px;max-width:250px}
[data-duo=aberto] .folha{left:calc(50% + 16px);right:calc(var(--lat) + 4px);bottom:12px;border-radius:32px;max-height:calc(100% - 24px);overflow-y:auto}
[data-duo=aberto] .chamado{right:calc(50% + 16px);left:12px;top:12px}
[data-duo=aberto] .aviso{left:0;right:50%;bottom:24px}

/* na mesa: a metade de cima mostra, a de baixo controla */
[data-duo=mesa] #fone{display:grid;grid-template:"topo topo" auto "tv tv" calc(50% - 114px) "esq palco" minmax(0,1fr)/1fr 1fr}
[data-duo=mesa] #topo{grid-area:topo;height:56px;padding:4px 20px 12px}
[data-duo=mesa] #tv{grid-area:tv;height:100%;margin:0 20px;border-radius:24px}
[data-duo=mesa] #esq{grid-area:esq;padding:42px 12px 110px 20px;overflow-y:auto}
[data-duo=mesa] #palco{grid-area:palco;margin-top:24px}
[data-duo=mesa] :is(.v,.v.semaba){inset:0;padding:18px 20px 110px 12px}
[data-duo=mesa] .fila{margin:0 -20px 0 -12px;padding:0 20px 0 12px}
[data-duo=mesa] #esq:has(>.padrao:empty){display:none}
[data-duo=mesa] #esq:has(>.padrao:empty)+#palco{grid-column:1/-1}
[data-duo=mesa] #abas{left:20px;right:20px}
[data-duo=mesa] .folha{left:20%;right:20%}[data-duo=mesa] .chamado{left:20%;right:20%}
[data-duo=mesa] .r:not(.pq,.md){width:56px;height:56px}[data-duo=mesa] .r.g:not(.md){width:76px;height:76px}[data-duo=mesa] .lado.meio{gap:16px!important}

/* simulador */

/* ajustes por tela */
[data-duo=fechado]:is([data-tela=parear],[data-tela=confirmar]) #tv{margin-top:20px}
[data-duo=fechado][data-tela=avisos] #tv{height:112px}[data-duo=fechado] [data-id=avisos]{gap:12px}[data-duo=fechado] [data-id=avisos] h1{font-size:24px}[data-duo=fechado] [data-id=avisos] .li{min-height:54px;padding:6px 16px}[data-duo=fechado] [data-id=avisos] .b{height:48px}
[data-duo=aberto] :is([data-id=parear],[data-id=confirmar])>:first-child{margin-top:auto}
:is([data-duo=aberto],[data-duo=mesa]) :is([data-id=buscar],[data-id=outro],[data-id=agora]) .fila{display:grid;grid-template-columns:repeat(3,1fr);margin:0;padding:0;overflow:visible}
:is([data-duo=aberto],[data-duo=mesa]) :is([data-id=buscar],[data-id=outro],[data-id=agora]) .fila img{width:100%}
[data-duo=aberto] .escolhas{height:234px}[data-duo=aberto] .escolhas .on img{width:152px}
[data-duo=mesa] .v{-webkit-mask:linear-gradient(#000 calc(100% - 110px),#0000 calc(100% - 60px));mask:linear-gradient(#000 calc(100% - 110px),#0000 calc(100% - 60px))}
[data-duo=mesa] .pilha{flex:1 1 0;min-height:260px}[data-duo=mesa] .pilha .carta{inset:0 30px}
[data-duo=mesa] .r.md{width:44px;height:44px}[data-duo=mesa] .r.g.md{width:60px;height:60px}[data-duo=mesa] .entre{gap:8px}
:is([data-duo=aberto],[data-duo=mesa]) [data-id=digitar] .area{flex:1;max-height:320px}:is([data-duo=aberto],[data-duo=mesa]) [data-id=digitar] textarea{flex:1}
[data-duo=fechado] .escolhas{height:198px}[data-duo=fechado] .escolhas img{width:88px}[data-duo=fechado] .escolhas .on img{width:128px}
[data-duo=fechado] :is([data-id=canais],[data-id=fonte]) .li{min-height:56px;padding:6px 16px}[data-duo=fechado] [data-id=fonte] .campo{padding:7px 16px}[data-duo=fechado] [data-id=fonte]{gap:12px}[data-duo=fechado] [data-id=fonte] .b{height:48px}
[data-duo=mesa] .leque{height:200px}[data-duo=mesa] .leque img{width:124px;margin-left:-62px}
.pes,.digs span{display:flex;align-items:center;justify-content:center}

/* app real */
[data-tema=claro]{--marca:color-mix(in srgb,var(--acento) 45%,#0B0C0E);color-scheme:light}
:root{color-scheme:dark}
html,body{height:100dvh}body{max-width:var(--janela,100%)}#app{display:contents}
#topo,[data-duo] #topo{height:auto;padding-top:calc(env(safe-area-inset-top) + 8px)}#topo.fora{visibility:hidden}
[data-duo] #tv.fora{display:none}#tv.baixa{height:112px}
.v>:nth-child(2){--n:1}.v>:nth-child(3){--n:2}.v>:nth-child(4){--n:3}.v>:nth-child(5){--n:4}.v>:nth-child(n+6){--n:5}
.v form{display:flex;flex-direction:column;gap:14px}
.pri{box-shadow:inset 0 0 0 1px var(--fio)}a.b{color:inherit;text-decoration:none}
label.li,label.c{cursor:pointer}
.nQrConta{display:grid;gap:10px;justify-items:center;text-align:center}
.nQrConta svg{display:block;width:min(180px,44vw,32dvh);height:auto;border-radius:12px;shape-rendering:crispEdges}
#folha-nuvio a.b.pri{color:var(--ink)}
.erro{color:var(--crit);font-size:14px;font-weight:500}.erro:empty{display:none}
input.sw{appearance:none;-webkit-appearance:none;cursor:pointer;transition:background .2s}input.sw:checked{background:var(--ok)!important}input.sw:checked:after{transform:translateX(20px)}
[data-tema=claro] input.sw:not(:checked){background:#0B0C0E33}
.scrub u{display:none}.scrub i:after{content:"";position:absolute;top:0;bottom:0;right:-2px;width:4px;border-radius:4px;background:var(--marca)}
.estrelas{position:relative;width:max-content;touch-action:pan-y;margin-top:6px}.estrelas span{font:34px/1.2 Ph;color:var(--fg45);letter-spacing:4px;white-space:nowrap}.estrelas span+span{position:absolute;left:0;top:0;overflow:hidden;font-family:PhF;color:var(--estrela);transition:width .25s var(--mola)}
.estrelas input{position:absolute;inset:-4px 0;width:100%;height:48px;opacity:0;cursor:pointer}.estrelas:has(:focus-visible){outline:2px solid var(--marca);outline-offset:4px;border-radius:8px}
.c:has(input){display:inline-flex;align-items:center;position:relative}.c input{position:absolute;inset:0;opacity:0}.c:has(:focus-visible){outline:2px solid var(--marca);outline-offset:3px}.c[disabled]{opacity:.45}
select{font:inherit;color:inherit;border:0;appearance:none;-webkit-appearance:none;background:none}select.c{background:var(--chip);font-size:13px;font-weight:700}select.tit{font-size:26px;font-weight:700;letter-spacing:-.6px;width:100%;line-height:1.2;text-overflow:ellipsis}select option{color:#0B0C0E;background:#fff}
.vazia{display:grid;place-items:center;text-align:center;padding:6px;font-size:11px;font-weight:700;background:var(--seg)}
.fila figure{width:104px;margin:0}.fila .vazia{width:104px;aspect-ratio:2/3;border-radius:12px}
.r[disabled]{opacity:.4}.r.vt{width:80px;height:80px;background:var(--accent);color:var(--ink)}
.carta{animation:nCarta .4s var(--mola)}@keyframes nCarta{from{opacity:.3}}.carta h1{overflow-wrap:anywhere}.nVoa{position:fixed;z-index:9;pointer-events:none;margin:0}
.leque .vazia{position:absolute;left:50%;top:4px;width:208px;margin-left:-104px;border-radius:24px;aspect-ratio:2/3;font-size:18px;animation:leque 1s var(--mola) both}
.folha{max-height:calc(100% - 24px);overflow-y:auto;scrollbar-width:none;padding-bottom:max(20px,env(safe-area-inset-bottom))}.folha:focus{outline:0}.folha>*{min-width:0}
.chamado{top:calc(env(safe-area-inset-top) + 8px)}.hora{color-scheme:inherit;font-weight:700;background:var(--chip);border-radius:12px;height:44px;padding:0 10px;width:136px;font-size:15px}
.arquivo{position:relative;overflow:hidden;cursor:pointer}.arquivo input{position:absolute;inset:0;opacity:0;cursor:pointer}
#recado{position:absolute;left:50%;bottom:calc(max(24px,env(safe-area-inset-bottom)) + 78px);transform:translate(-50%,20px) scale(.9);z-index:8;width:max-content;max-width:88%;background:var(--fg);color:var(--bg);border-radius:99px;padding:12px 18px;font-weight:700;font-size:13px;text-align:center;opacity:0;pointer-events:none;transition:transform .5s var(--mola),opacity .2s}#recado.on{opacity:1;transform:translate(-50%,0)}
.tvc.m>.i,.tvc.m>span>.i{font-size:44px}select.tit,.campo select{min-height:44px}
.pulsa{animation:pulsa 1.6s ease-in-out infinite}@keyframes pulsa{50%{opacity:.45}}
@media(max-height:700px){#tv{height:140px}.v{gap:14px}}
@media(max-width:350px){.estrelas span{font-size:28px}.v .lado.meio{gap:12px!important}.r.vt{width:68px;height:68px}.folha .entre{flex-wrap:wrap}.hora{width:112px;font-size:14px}.digs{gap:6px}.digs span{height:56px;font-size:22px;border-radius:12px}.li{gap:10px;padding-inline:12px}.nMini{padding:0 10px;font-size:11px}}
[data-duo=aberto] .folha .digs{gap:6px}
[data-duo=aberto] .folha .digs span{font-size:22px}
@media(max-width:350px) and (max-height:600px){#tv{height:104px}.r.g{width:68px;height:68px}}

/* funcoes da TV no celular */
:is(.campo,.busca,.area) :is(input,textarea):focus-visible{outline:0}:is(.busca,.area):has(:is(input,textarea):focus-visible){box-shadow:inset 0 0 0 2px var(--marca)}
.escolhasDiario{gap:6px}.escolhasDiario .c{padding:0 12px}.privacidade{position:relative;display:inline-flex;align-items:center;gap:6px;background:var(--seg);color:var(--fg);max-width:100%}
.privacidade span{overflow:hidden;text-overflow:ellipsis}.privacidade .i{font-size:13px;transform:rotate(90deg);color:var(--fg66)}
.privacidade select{position:absolute;inset:0;width:100%;height:100%;opacity:0;cursor:pointer}.privacidade:focus-within{outline:2px solid var(--marca);outline-offset:3px}
@media(max-width:360px){.escolhasDiario .c{padding:0 9px}}
@media(max-height:520px){
  #recado{bottom:12px}
  html[data-duo=aberto]{--lat:76px}
  [data-duo=aberto] #abas{bottom:max(8px,env(safe-area-inset-bottom))}
  [data-duo=aberto] #abas button,[data-duo=aberto] #lente{height:clamp(44px,13dvh,48px)}
  [data-duo=aberto] #tv{max-height:34dvh;aspect-ratio:auto;height:33dvh;margin:0 14px 12px max(16px,env(safe-area-inset-left))}
  [data-duo=aberto] #tv.fora{height:0;margin-bottom:0}
  [data-duo=aberto] #esq{padding:0 14px 16px max(16px,env(safe-area-inset-left))}
  [data-duo=aberto] :is(.v,.v.semaba){padding:14px 8px 16px 10px}
  [data-duo=aberto] .padrao{gap:12px}
  html:not([data-duo]) #tv{display:none}
  html:not([data-duo]) #fone{border-radius:0}
}
.nSuporte{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(146px,100%),1fr));gap:10px}
.nSuporte .b{padding:8px;font-size:15px;height:auto;min-height:54px;text-align:center}
.nRecibo .metrica{user-select:all;-webkit-user-select:all}
.nPreso .lado .b{padding-inline:12px}.nPreso .lado .b.pri{flex-grow:1.9}.nPreso .lado .b .i{flex:none}
.campos{display:grid;gap:10px}.campo input:disabled{opacity:.4}
.nEscreve{min-height:170px}.nEscreve :is(textarea,input){font-size:20px;font-weight:500;width:100%;height:92px;resize:none}.nEscreve input{height:48px;margin-bottom:auto}
.canal .nome{flex:1;min-width:0;min-height:44px}.canal .nome :is(b,small){display:block;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.alca{min-width:32px;min-height:44px;display:grid;place-items:center}.canal{position:relative}
.fim.nPreso{position:sticky;bottom:0;z-index:4;padding-top:28px;background:linear-gradient(#0000,var(--bg) 28px);box-shadow:0 60px var(--bg),0 120px var(--bg);margin-inline:-16px;padding-inline:16px}
.disco{width:112px;height:112px;object-fit:cover;border-radius:16px;flex:none}a.li{color:inherit;text-decoration:none}
.reg b{overflow-wrap:anywhere}.nRecibo{min-height:150px;justify-content:center;align-items:center}.nRecibo .metrica{font-size:44px;letter-spacing:4px}
.visor{border-radius:24px;overflow:hidden;background:#000;aspect-ratio:4/3;position:relative}.visor video{width:100%;height:100%;object-fit:cover;display:block}.visor:after{content:"";position:absolute;inset:14% 22%;border-radius:24px;box-shadow:0 0 0 3px #fff,0 0 0 999px #0006}
@media(max-width:350px){.nPreso .lado .b{padding-inline:10px;font-size:14px;gap:6px}.nPreso .lado .b .i{display:none}}
@media(max-height:700px){.visor{aspect-ratio:2/1}.visor:after{inset:8% 34%}}
/* Fluxo 12 — o destaque é do perfil. O visto, e não a cor, indica seleção. */
#topo #eu{width:auto;height:44px;flex:none;display:flex;align-items:center;gap:8px;min-width:0;border-radius:99px}
#topo #eu .pes{width:40px;height:40px;font-size:15px}
#nNome{max-width:92px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-size:14px;font-weight:600}
#topo.fora{height:max(env(safe-area-inset-top),12px);padding:0}
[data-duo] #topo{gap:10px}
@media(max-width:370px){#topo{gap:6px;padding-inline:12px}#nMarcaApp{gap:6px}#nMarcaApp>svg{width:22px;height:25px}#nMarcaApp b{font-size:14px}#nMarcaApp .nSubMarca{font-size:7px;letter-spacing:.9px}#topo #eu{gap:6px}#nNome{max-width:76px;font-size:13px}}
[data-tema=claro] #lente{background:#0B0C0E20}
.c.on,.c[aria-pressed=true],.c:has(input:checked),.b[aria-pressed=true]{background:var(--seg);color:var(--fg)}
[data-tema=claro] :is(.c.on,.c[aria-pressed=true],.c:has(input:checked),.b[aria-pressed=true]){background:#0B0C0E21;color:var(--fg)}
.c.on:before,.c[aria-pressed=true]:before,.c:has(input:checked):before{content:"";display:inline-block;margin-right:9px;width:10px;height:5px;border:solid currentColor;border-width:0 0 2px 2px;transform:translateY(-3px) rotate(-45deg)}
.b.pri{box-shadow:inset 0 1px 0 #FFFFFF2B,inset 0 -1px 0 #0002;background-image:linear-gradient(180deg,#FFFFFF16,transparent 24%,transparent 68%,#0000000D)}
.b.pri:disabled{opacity:.45}
.b:disabled:has(.gira),.b[aria-busy=true]{background:var(--seg);color:var(--fg);opacity:1}
.r[data-delta]{position:relative}
.r[data-delta] .i{font-size:40px}
.r[data-delta]:after{content:"10";position:absolute;top:50%;left:50%;transform:translate(-50%,-42%);font-size:12px;font-weight:800}
.voltaTopo{display:flex;flex:none;align-items:center;min-height:44px}
.dupla{display:flex;align-items:center;gap:10px;min-height:48px;padding:9px 15px;border-radius:18px;background:var(--chip);font-weight:600;font-size:15px}
.dupla .i:last-child{margin-left:auto;font-size:16px}
.dupla .i:first-child{color:var(--marca)}
[data-tema=claro] :is(.dupla .i:first-child,.li.sel>.i){color:var(--fg)}
.votarOpcoes{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));align-items:end;gap:4px}
.votarBotao{display:flex;flex-direction:column;align-items:center;justify-content:flex-end;gap:6px;min-height:88px;font-size:clamp(11px,3.1vw,13px);line-height:1.3;white-space:nowrap}
.votarBotao span{display:grid;place-items:center;width:min(60px,85%);aspect-ratio:1;border-radius:50%;background:var(--chip)}
.votarBotao .i{font-size:25px}
.votarBotao.vt span{width:min(76px,96%);background:var(--accent);color:var(--ink);box-shadow:inset 0 1px 0 #fff3}
.votarBotao.vt .i{font-size:33px}
.votarBotao[data-voto="2"] .i{color:var(--estrela)}
.votarBotao:active span{transform:scale(.93)}
.votarBotao:disabled{opacity:.44}
#v-votar .pilha{height:clamp(210px,43dvh,410px);margin-block:12px 4px}
#v-votar .carta{isolation:isolate}
#v-votar .carta:not([style*="background-image"]){background-image:radial-gradient(ellipse at 65% 15%,#657394,#212435 60%,#10131D)}
#v-votar .carta h1{overflow-wrap:anywhere}
#v-votar .carta h1,#v-votar .carta small{color:#fff}
#v-votar{gap:12px}
/* Um controle de verdade em miniatura, encenado sobre a mesma paisagem da TV. */
#fone:has(#v-boas-vindas,#v-minhas-tvs){background:radial-gradient(ellipse at 29% 4%,#235A774A,transparent 60%),var(--bg)}
#v-boas-vindas{gap:22px}
.apresenta{position:relative;width:100%;height:clamp(216px,51dvh,466px);display:grid;align-content:center;isolation:isolate}
.paisagem{position:relative;width:94%;aspect-ratio:16/9;background:center/cover url("/c/f/noite.webp"),#12334A;box-shadow:0 20px 36px -18px #000b,inset 0 0 0 1px #FFFFFF21;border-radius:16px;transform:translateY(-17%);display:flex;align-items:flex-end;padding:16px}
.paisagem:before{content:"";position:absolute;inset:0;border-radius:inherit;background:linear-gradient(12deg,#050816A3,transparent 55%);z-index:-1}
.paisagem b{font-size:clamp(24px,8vw,34px);line-height:1;font-weight:740;letter-spacing:-1.6px;color:white}
.miniFone{position:absolute;top:30%;right:5%;width:39%;aspect-ratio:.525;border-radius:32px;border:1.5px solid #FFFFFF5C;box-shadow:inset 0 1px 3px #fff3,0 15px 34px 1px #0009;background:linear-gradient(150deg,#2b3640,#12151B 78%);color:#fff;padding:5.7% 3% 0;display:flex;align-items:stretch;flex-direction:column;gap:6%;animation:levantar .9s .12s var(--mola) both}
.miniFone div{display:flex;align-items:center;gap:5px;align-self:flex-start;font-size:clamp(8px,2.4vw,11px);font-weight:570;padding:5px 9px;border-radius:18px;background:#0006;max-width:100%;white-space:nowrap;overflow:hidden}
.miniFone div>i{height:6px;width:6px;border-radius:50%;background:#70dcb3}
.miniFone>span{width:100%;aspect-ratio:16/9;border-radius:9px;background:center/cover url("/c/f/noite.webp"),#12334A}
.miniFone em{width:100%;height:7%;min-height:9px;border-radius:8px;background:#fff2;position:relative;overflow:hidden}
.miniFone em:before{content:"";position:absolute;inset:0 64% 0 0;background:#ffffff26;border-right:2px solid #feafd1;animation:avanca 2.4s .6s cubic-bezier(.23,.75,.25,1) both}
.miniFone strong{display:flex;align-items:center;justify-content:space-evenly}
.miniFone strong>.i,.miniFone strong b{display:grid;place-items:center;background:#FFFFFF18;border-radius:50%;width:25%;aspect-ratio:1;font-size:14px}
.miniFone strong b{width:36%;color:#151619;background:#F3F2EF}
.miniFone strong b .i{font-size:18px}
@keyframes levantar{from{opacity:0;transform:translate3d(0,30px,0) scale(.92)}}
@keyframes avanca{from{transform:translateX(-70%)}}
.menuGuia{padding:20px 16px;border-radius:21px;background:linear-gradient(128deg,#262932,#181920);color:#f3f2ef;display:grid;gap:14px;font-size:13px}
.menuGuia>i{width:30%;margin:0 0 0 14%;height:9px;border-radius:20px;background:#fff2}
.menuGuia>i:last-child{width:48%}
.menuGuia div{background:#fff;color:#181920;border-radius:13px;display:flex;align-items:center;gap:10px;padding:12px;font-weight:670;animation:levantar .52s .17s var(--mola) both}
.menuGuia .i{font-size:18px}
.menuGuia .i:last-child{margin-left:auto;font-size:14px}
.ordem{display:grid;place-items:center;flex:none;width:30px;height:30px;border-radius:50%;background:var(--chip);font-size:14px;font-weight:700}
.tempoPar{display:grid;gap:10px}
.tempoPar b{font-size:54px;font-weight:670;letter-spacing:-1.8px;font-variant-numeric:tabular-nums}
.tempoPar progress{appearance:none;display:block;border:0;width:100%;border-radius:4px;overflow:hidden;height:6px;background:var(--seg);accent-color:var(--fg)}
.tempoPar progress::-webkit-progress-bar{background:transparent}
.tempoPar progress::-webkit-progress-value{background:var(--fg);border-radius:4px}
.trocar-seta{display:grid;place-items:center;transform:rotate(90deg);align-self:center}
#tv-pendente,#tv-guiado{background:linear-gradient(#0B0C0E6B,#0B0C0E6B),center/cover url("/c/f/noite.webp")!important}
.balaoGuia{position:relative;display:grid;gap:4px;border-radius:24px;background:#F4F3F1;color:#121316;padding:16px 18px 4px;box-shadow:0 12px 28px #0003}
.balaoGuia:before{content:"";position:absolute;left:47%;top:-6px;width:15px;height:15px;border-radius:3px;background:inherit;transform:rotate(45deg)}
.balaoGuia p,.balaoGuia span{color:#46474c}
.balaoGuia div{display:flex;align-items:center;justify-content:space-between;gap:8px}
.balaoGuia span{font-size:13px}
.balaoGuia button{min-height:44px;min-width:44px;font-size:15px;font-weight:700}
[data-tema=claro] .balaoGuia{background:#17191e;color:#fff}
[data-tema=claro] .balaoGuia :is(p,span){color:#F3F2EFCE}
#folha-instalar .inst li{animation-delay:calc(var(--passo,0)*.14s)}
#folha-instalar .inst small{margin-top:3px;font-size:13px}
#folha-qr{max-height:calc(100% - 16px);overflow-y:auto}
#folha-faixas .entre{position:sticky;top:-12px;z-index:2;background:var(--folha);padding:4px 0}
#tv-guiado h2{font-size:34px;letter-spacing:-1.6px}
#tv-guiado .i{filter:drop-shadow(0 3px 8px #0006)}
#v-player{gap:15px}
#v-aprendi .li{min-height:62px}
#v-inicio:has(.balaoGuia) .quad{height:74px}
#folha-qr .voltaTopo{margin-top:-8px}
#folha-qr .visor{min-height:150px}
@media(max-height:730px){
  .menuGuia{padding:14px;gap:10px}.apresenta{height:clamp(202px,46dvh,335px);max-width:310px;align-self:center}
  .miniFone{width:36%;top:25%}#v-boas-vindas,#v-onde{gap:14px}
  #v-votar .pilha{height:clamp(180px,37dvh,295px)}
}
[data-duo=mesa] #fone:has(#tv.fora){grid-template-rows:auto 0 minmax(0,1fr)}
[data-duo=mesa] #fone:has(.semaba) :is(#esq,.semaba){padding-bottom:24px}
[data-duo=mesa] #fone:has(#tv.fora) #esq{padding-top:24px}
[data-duo=mesa] #fone:has(#v-boas-vindas,#v-minhas-tvs) #esq{margin-block:auto;max-height:100%}
:is([data-duo=aberto],[data-duo=mesa]) #v-boas-vindas .fim{margin-block:auto}
[data-duo=aberto] #v-minhas-tvs>.nSecao{margin-top:auto}
[data-duo=aberto] #v-minhas-tvs>.fim{margin-top:12px;margin-bottom:auto}
[data-duo=aberto] #fone:has(#v-boas-vindas,#v-minhas-tvs) #esq{margin-block:auto;max-height:100%;padding-top:16px}
:is([data-duo=aberto],[data-duo=mesa]) :is(#e-boas-vindas,#e-minhas-tvs) .apresenta{height:auto;aspect-ratio:1/1.07;max-width:min(378px,49dvh);min-width:min(100%,198px);align-self:center;flex-shrink:0}
:is([data-duo=aberto],[data-duo=mesa]) :is(#e-boas-vindas,#e-minhas-tvs) .miniFone{top:auto;bottom:3%}
#v-minhas-tvs .apresenta{display:none}
#v-boas-noticias .apresenta{height:clamp(160px,34dvh,320px);max-width:min(100%,34dvh,320px);align-self:center}
:is(#v-boas-noticias,#e-boas-noticias) .miniFone{top:auto;bottom:3%}
@media(max-height:740px){#v-boas-noticias .apresenta{height:26dvh;max-width:26dvh}}
@media(max-height:620px){#v-boas-noticias .apresenta{display:none}}
:is([data-duo=aberto],[data-duo=mesa]) #e-boas-noticias .apresenta{height:clamp(150px,36dvh,330px);max-width:min(36dvh,330px);align-self:center}
:is([data-duo=aberto],[data-duo=mesa]) :is(#e-boas-noticias,#e-aio){margin-block:auto}
:is([data-duo=aberto],[data-duo=mesa]) :is(#v-boas-noticias,#v-aio)>:first-child{margin-top:auto}
:is([data-duo=aberto],[data-duo=mesa]) :is(#v-boas-noticias,#v-aio)>.fim{margin-block:12px auto}
:root:not([data-duo]) #app:has(#v-aio)+#recado{bottom:calc(max(24px,env(safe-area-inset-bottom)) + 148px)}
@media(min-height:790px) {
  #v-minhas-tvs .apresenta{display:grid;align-self:center;width:178px;height:clamp(138px,21dvh,184px)}
  #v-minhas-tvs .miniFone{top:24%;border-radius:17px;padding:8px 5px}
  #v-minhas-tvs .miniFone div{font-size:7px;gap:3px;padding:3px 4px}
  #v-minhas-tvs .miniFone strong>.i,#v-minhas-tvs .miniFone strong b .i{font-size:9px}
}
@media(max-height:540px){
  .miniFone div{font-size:8px;gap:3px;padding:4px 3px}
  .miniFone strong>.i{font-size:11px}
  .miniFone strong b .i{font-size:14px}
  [data-duo=aberto] #v-inicio:has(.balaoGuia){gap:12px}
  [data-duo=aberto] .balaoGuia{padding:12px 16px 2px}
}
@media(max-height:650px) and (max-width:439px) {
  #app:has(#v-inicio .balaoGuia) #tv{height:96px;margin-bottom:12px}
  #v-inicio:has(.balaoGuia){gap:12px}
  #v-inicio:has(.balaoGuia) .ch p{display:none}
  .balaoGuia{padding:12px 16px 2px}
}
@media(max-height:540px){.apresenta{max-width:220px}.menuGuia{display:none}.miniFone{border-radius:18px}}
@media(prefers-reduced-motion:reduce){
  #fone *,#fone *:before,#fone *:after{animation:none!important;transition:none!important;scroll-behavior:auto!important}
}

/* Liquid Glass do chrome de navegacao, como na barra de abas do kit iOS 27.3. */
#abas{isolation:isolate;background:linear-gradient(180deg,color-mix(in srgb,var(--barra) 68%,transparent),color-mix(in srgb,var(--barra) 84%,transparent));-webkit-backdrop-filter:blur(28px) saturate(1.8);backdrop-filter:blur(28px) saturate(1.8);box-shadow:inset 0 1px 0 #FFFFFF38,inset 0 0 0 1px #FFFFFF1A,0 8px 24px #0006}
#abas:before{content:"";position:absolute;inset:0;border-radius:inherit;box-shadow:inset 0 1px 0 #FFFFFF24;pointer-events:none;z-index:2}
#abas,#abas button{touch-action:none;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
#abas button{z-index:1}
#abas.deslizando{background:linear-gradient(90deg,#303032eb,#3c3c3ef0 48%,#303032eb)}
[data-tema=claro] #abas.deslizando{background:linear-gradient(90deg,#ededefed,#fafafbf2 48%,#ededefed)}
#abas #lente{pointer-events:none;transition:transform .6s var(--mola),scale .32s var(--mola),filter .22s}
#abas.deslizando #lente{transition:scale .22s var(--mola),filter .16s;scale:1.16;filter:brightness(1.16)}
#abas.deslizando #lente.amplia{scale:1;filter:none;box-shadow:none;background:none;z-index:3;transition:none}
#lente.amplia canvas,#lente.amplia:after{position:absolute;top:50%;left:50%;translate:-50% -50%;border-radius:999px;animation:levantaLente .26s var(--mola) both}
#lente.amplia canvas{background:linear-gradient(90deg,#0a0a0c70,#1414181a 30% 70%,#0a0a0c70);box-shadow:0 0 0 1px #0009,0 3px 9px #0005}
#lente.amplia:after{content:"";width:calc(100% + 20px);height:calc(100% + 26px);box-shadow:inset 0 1px 2px #ffffff45,inset 0 -1px 2px #ffffff26,inset 1px 0 3px #ffd38724,inset -1px 0 3px #689aff45;background:radial-gradient(ellipse at 50% -5%,#ffffff16,transparent 45%),radial-gradient(ellipse at 50% 112%,#96dfff30,transparent 38%)}
:is([data-duo=aberto],[data-duo=fechado]) #lente.amplia:after{width:calc(100% + 26px);height:calc(100% + 32px)}
[data-tema=claro] #lente.amplia canvas{background:#ffffff66;box-shadow:0 0 0 1px #0002,0 4px 14px #0003}
@keyframes levantaLente{from{scale:.77;opacity:.5}to{scale:1;opacity:1}}
#abas.deslizando button{color:var(--fg);font-weight:500}
#abas.deslizando button.previa{color:var(--fg);font-weight:700}
#abas.deslizando button .i{animation:none;transform:none;transition:transform .2s var(--mola)}
#abas.deslizando button.previa .i{transform:scale(1.12)}
@media(prefers-reduced-motion:reduce){
  #abas.deslizando #lente,#abas.deslizando button.previa .i{scale:1;filter:none;transition:none}
  #abas.deslizando button.previa .i{transform:none}
}
#lente{background:linear-gradient(180deg,#FFFFFF38,#FFFFFF1A);box-shadow:inset 0 1px 0 #FFFFFF52,inset 0 0 0 1px #FFFFFF2E,0 2px 10px #0000001F;will-change:transform}
#abas button .i{transition:transform .4s var(--mola),color .2s}
#abas button.on .i{animation:iconeAba .5s var(--mola)}
#abas button:active .i{transform:scale(.88)}
@keyframes iconeAba{0%{transform:scale(.72);opacity:.45}62%{transform:scale(1.1)}100%{transform:scale(1)}}
[data-tema=claro] #abas{box-shadow:inset 0 1px 0 #FFFFFFE6,inset 0 0 0 1px #FFFFFF9E,0 8px 24px #00000014}
[data-tema=claro] #lente{background:linear-gradient(180deg,#FFFFFFD9,#FFFFFF8C);box-shadow:inset 0 1px 0 #FFFFFF,inset 0 0 0 1px #FFFFFFB8,0 2px 10px #0000000D}
@media(prefers-reduced-transparency:reduce){
  #abas{background:var(--barra);-webkit-backdrop-filter:none;backdrop-filter:none}
  #abas.deslizando,[data-tema=claro] #abas.deslizando{background:var(--barra)}
  #abas:before{display:none}
  #lente{background:var(--seg);box-shadow:none}
  #abas.deslizando #lente{background:var(--seg);scale:1;filter:none}
}
`;
