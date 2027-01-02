// A PAGINA DO CELULAR do Assistir Juntos (plano 5.8; visual de 25/12/2026).
//
// Uma pagina so, HTML + JS inline, sem framework, sem build e sem nada de fora
// (a CSP de index.js nao deixa carregar nada alem de imagens). Abre pelo QR:
//   https://<nuvio-juntos>/j/<sala: 32 hex><codigo: 8>
// ENDERECO CURTO DE PROPOSITO: o qr.c das TVs codifica ate ~134 bytes, e um
// bilhete assinado nao cabe. O codigo de 8 caracteres e emitido pelo proprio
// Durable Object a pedido da TV (mensagem "celular"), vale 10 min e UMA vez;
// no primeiro uso a sala devolve uma chave de sessao, guardada no
// sessionStorage desta aba, para reconectar sem o QR.
//
// A MESMA LINGUAGEM DA TV: a arte do titulo ao fundo, a cor do botao tirada
// dela pela conta do acetinado (src/acetinado.h), os rostos recortados
// (src/avrecorte.c), os emojis Fluent. Tudo isso e enfeite: sem permissao de
// ler a imagem, fica o branco, o circulo e a inicial.
//
// Faz: antes do filme, quem esta pronto e Comecar; durante, a posicao ao vivo,
// pausar e pular (ou "Pedir pausa" para quem nao controla); sempre, a conversa,
// as reacoes, as frases prontas e o sinal de escrevendo (nunca o texto).
//
// Textos: pt, en e es pelo idioma do navegador.
import { EMOJIS } from "./celular-emojis.js";

export const TEXTOS = {
  pt: {
    voltar: "Voltar ao controle", titulo: "Assistir juntos", tp: "T", conectando: "Conectando…", caiu: "Sem conexão. Tentando de novo…",
    fim: "A sessão terminou", fimSub: "Até a próxima.",
    invalido: "Este QR já foi usado ou venceu", invalidoSub: "Abra o convite na TV e leia o novo código.",
    cheia: "A sala está cheia", cheiaSub: "Peça para alguém sair e leia o QR de novo.",
    com: "Com {n}", e: "e", so: "Só você por enquanto", voce: "você", anfitriao: "anfitrião",
    st: { entrando: "Entrando", procurando: "Procurando fonte", carregando: "Carregando", pronto: "Pronto",
      tocando: "Assistindo", pausado: "Pausado", semfonte: "Sem fonte", erro: "Erro", ausente: "Fora" },
    estado: { lobby: "Esperando começar", tocando: "Tocando", pausado: "Pausado", esperando: "Esperando alguém", fim: "Fim" },
    play: "Continuar", pausa: "Pausar", comecar: "Começar juntos", comecarJa: "Começar agora",
    voltar10: "Voltar 10 segundos", avancar10: "Avançar 10 segundos",
    pedirPausa: "Pedir pausa", soAnf: "Só {n} controla nesta sala", pedido: "Pedido enviado",
    espera: "{n} começa quando todos estiverem prontos.",
    reacoes: "Reações", frases: "Respostas prontas", conversa: "Conversa", chat: "Mensagem", enviar: "Enviar",
    vazio: "Escreva algo. Aparece na TV na hora.", chatOff: "Neste perfil, só reações e respostas prontas.",
    rapido: "Calma, um de cada vez",
    fr: { pausa_rapidinho: "Pausa rapidinho", volta_um_pouco: "Volta um pouco", legenda: "Legenda?", ja_volto: "Já volto",
      que_cena: "Que cena!", volta_10s: "Volta 10 s?" },
    reac: { risada: "Risada", susto: "Susto", coracao: "Amei", palmas: "Palmas", hein: "Hã?",
      fogo: "Fogo", festa: "Festa", curtir: "Curtir" },
    aviso: { entrou: "{n} entrou", voltou: "{n} voltou", ausente: "{n} saiu por um momento", saiu: "{n} saiu",
      anfitriao: "Agora {n} controla", esperando: "Esperando {n}", seguindo: "{n} continua carregando. A sala segue." },
    acao: { pausa: "{n} pausou", play: "{n} continuou", seek: "{n} mudou o ponto", proximo: "{n} foi para o próximo episódio",
      comecar: "{n} começou" },
  },
  en: {
    voltar: "Back to remote", titulo: "Watch together", tp: "S", conectando: "Connecting…", caiu: "No connection. Trying again…",
    fim: "The session ended", fimSub: "See you next time.",
    invalido: "This QR code was already used or expired", invalidoSub: "Open the invite on the TV and scan the new code.",
    cheia: "The room is full", cheiaSub: "Ask someone to leave, then scan the QR code again.",
    com: "With {n}", e: "and", so: "Just you for now", voce: "you", anfitriao: "host",
    st: { entrando: "Joining", procurando: "Finding a source", carregando: "Loading", pronto: "Ready",
      tocando: "Watching", pausado: "Paused", semfonte: "No source", erro: "Error", ausente: "Away" },
    estado: { lobby: "Waiting to start", tocando: "Playing", pausado: "Paused", esperando: "Waiting for someone", fim: "Ended" },
    play: "Resume", pausa: "Pause", comecar: "Start together", comecarJa: "Start now",
    voltar10: "Back 10 seconds", avancar10: "Forward 10 seconds",
    pedirPausa: "Ask to pause", soAnf: "Only {n} controls this room", pedido: "Request sent",
    espera: "{n} starts when everyone is ready.",
    reacoes: "Reactions", frases: "Quick replies", conversa: "Conversation", chat: "Message", enviar: "Send",
    vazio: "Write something. It shows on the TV right away.", chatOff: "This profile can only react and use quick replies.",
    rapido: "Easy, one at a time",
    fr: { pausa_rapidinho: "Quick pause", volta_um_pouco: "Go back a bit", legenda: "Subtitles?", ja_volto: "Be right back",
      que_cena: "What a scene!", volta_10s: "Back 10 s?" },
    reac: { risada: "Laugh", susto: "Scared", coracao: "Love", palmas: "Clap", hein: "Huh?",
      fogo: "Fire", festa: "Party", curtir: "Like" },
    aviso: { entrou: "{n} joined", voltou: "{n} is back", ausente: "{n} stepped away", saiu: "{n} left",
      anfitriao: "{n} is in control now", esperando: "Waiting for {n}", seguindo: "{n} is still loading. The room goes on." },
    acao: { pausa: "{n} paused", play: "{n} resumed", seek: "{n} changed the position", proximo: "{n} moved to the next episode",
      comecar: "{n} started" },
  },
  es: {
    voltar: "Volver al control", titulo: "Ver juntos", tp: "T", conectando: "Conectando…", caiu: "Sin conexión. Reintentando…",
    fim: "La sesión terminó", fimSub: "Hasta la próxima.",
    invalido: "Este QR ya se usó o venció", invalidoSub: "Abre la invitación en la TV y escanea el código nuevo.",
    cheia: "La sala está llena", cheiaSub: "Pide que alguien salga y escanea el QR otra vez.",
    com: "Con {n}", e: "y", so: "Solo tú por ahora", voce: "tú", anfitriao: "anfitrión",
    st: { entrando: "Entrando", procurando: "Buscando fuente", carregando: "Cargando", pronto: "Listo",
      tocando: "Viendo", pausado: "En pausa", semfonte: "Sin fuente", erro: "Error", ausente: "Fuera" },
    estado: { lobby: "Esperando para empezar", tocando: "Reproduciendo", pausado: "En pausa", esperando: "Esperando a alguien", fim: "Fin" },
    play: "Continuar", pausa: "Pausar", comecar: "Empezar juntos", comecarJa: "Empezar ahora",
    voltar10: "Retroceder 10 segundos", avancar10: "Avanzar 10 segundos",
    pedirPausa: "Pedir pausa", soAnf: "Solo {n} controla esta sala", pedido: "Pedido enviado",
    espera: "{n} empieza cuando todos estén listos.",
    reacoes: "Reacciones", frases: "Respuestas rápidas", conversa: "Conversación", chat: "Mensaje", enviar: "Enviar",
    vazio: "Escribe algo. Aparece en la TV al instante.", chatOff: "Este perfil solo puede reaccionar y usar respuestas rápidas.",
    rapido: "Calma, de a uno",
    fr: { pausa_rapidinho: "Pausa rapidito", volta_um_pouco: "Vuelve un poco", legenda: "¿Subtítulos?", ja_volto: "Ya vuelvo",
      que_cena: "¡Qué escena!", volta_10s: "¿Volver 10 s?" },
    reac: { risada: "Risa", susto: "Susto", coracao: "Me encanta", palmas: "Aplausos", hein: "¿Eh?",
      fogo: "Fuego", festa: "Fiesta", curtir: "Me gusta" },
    aviso: { entrou: "{n} entró", voltou: "{n} volvió", ausente: "{n} salió un momento", saiu: "{n} salió",
      anfitriao: "Ahora controla {n}", esperando: "Esperando a {n}", seguindo: "{n} sigue cargando. La sala continúa." },
    acao: { pausa: "{n} pausó", play: "{n} siguió", seek: "{n} cambió el punto", proximo: "{n} pasó al siguiente episodio",
      comecar: "{n} empezó" },
  },
};

const ORDEM_REAC = ["coracao", "risada", "susto", "fogo", "festa", "curtir"];
const ORDEM_FR = ["que_cena", "ja_volto", "pausa_rapidinho", "volta_10s", "legenda"];
const svg = (d, s = 24) => `<svg viewBox="0 0 24 24" width="${s}" height="${s}" aria-hidden="true">${d}</svg>`;
const IC = {
  play: '<path class="c" d="M7 4.8v14.4a1 1 0 0 0 1.5.86l12-7.2a1 1 0 0 0 0-1.72l-12-7.2A1 1 0 0 0 7 4.8Z"/>',
  pausa: '<rect class="c" x="6" y="4.5" width="4.4" height="15" rx="1.4"/><rect class="c" x="13.6" y="4.5" width="4.4" height="15" rx="1.4"/>',
  volta: '<path d="M3 12a9 9 0 1 0 9-9 9.75 9.75 0 0 0-6.74 2.74L3 8"/><path d="M3 3v5h5"/>',
  avanca: '<path d="M21 12a9 9 0 1 1-9-9c2.52 0 4.93 1 6.74 2.74L21 8"/><path d="M21 3v5h-5"/>',
  envia: '<path d="M12 19V5"/><path d="m5.5 11.5 6.5-6.5 6.5 6.5"/>',
  mao: '<path d="M18 11V6a2 2 0 0 0-4 0v5"/><path d="M14 10V4a2 2 0 0 0-4 0v6"/><path d="M10 10.5V6a2 2 0 0 0-4 0v8"/><path d="M18 8a2 2 0 1 1 4 0v6a8 8 0 0 1-8 8h-2c-2.8 0-4.5-.86-6-2.34l-3.6-3.6a2 2 0 0 1 2.83-2.82L7 15"/>',
  ok: '<path d="M20 6 9 17l-5-5"/>',
  qr: '<rect width="5" height="5" x="3" y="3" rx="1"/><rect width="5" height="5" x="16" y="3" rx="1"/><rect width="5" height="5" x="3" y="16" rx="1"/><path d="M21 16h-3a2 2 0 0 0-2 2v3"/><path d="M21 21v.01"/><path d="M12 7v3a2 2 0 0 1-2 2H7"/><path d="M3 12h.01"/><path d="M12 3h.01"/><path d="M12 16v.01"/><path d="M16 12h1"/><path d="M21 12v.01"/><path d="M12 21v-1"/>',
};

export function paginaCelular() {
  return `<!doctype html>
<html lang="pt">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover, interactive-widget=resizes-content">
<meta name="referrer" content="no-referrer">
<meta name="theme-color" content="#080809">
<meta name="color-scheme" content="dark">
<title>Nuvio · Watch Together</title>
<style>
:root{--texto:#f3f2ef;--fraco:rgba(243,242,239,.66);--vidro:rgba(255,255,255,.08);--fio:rgba(255,255,255,.1);
--cima:#f7f6f3;--baixo:#eae9e5;--tinta:#15161a;--ok:#4cc38a;--me:max(20px,env(safe-area-inset-left));--md:max(20px,env(safe-area-inset-right));--mola:cubic-bezier(.2,1.25,.35,1);--sai:cubic-bezier(.2,.8,.2,1)}
*{box-sizing:border-box;margin:0;-webkit-tap-highlight-color:transparent}
html,body{height:100%;background:#080809;overscroll-behavior:none}
body{color:var(--texto);font:16px/1.35 -apple-system,BlinkMacSystemFont,"SF Pro Text",Inter,Roboto,"Segoe UI",sans-serif;-webkit-font-smoothing:antialiased;overflow:hidden}
button,input{font:inherit;color:inherit;border:0;background:none;padding:0;border-radius:0;appearance:none;-webkit-appearance:none;outline:0}
button{cursor:pointer;touch-action:manipulation;user-select:none;-webkit-user-select:none}
:focus-visible{outline:2px solid #fff;outline-offset:3px}
#txt:focus-visible{outline:0}
[hidden]{display:none!important}
svg{display:block;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}svg .c{fill:currentColor;stroke:none}
#fundo{position:fixed;inset:-60px;background:#080809;overflow:hidden}
#fundo i{position:absolute;inset:0;background-size:cover;background-position:50% 20%;filter:blur(42px) saturate(125%);opacity:0;transition:opacity 1.2s var(--sai);transform:scale(1.15)}
#fundo i.on{opacity:.62}
#fundo:after{content:"";position:absolute;inset:0;background:linear-gradient(rgba(8,8,9,.38),rgba(8,8,9,.8) 46%,#080809 86%)}
#app{position:fixed;left:0;right:0;top:0;height:var(--alto,100dvh);display:flex;flex-direction:column;
padding:max(14px,env(safe-area-inset-top)) 0 0}
header{display:flex;align-items:center;gap:14px;padding:6px var(--md) 0 var(--me);flex:none}
#poster{width:50px;height:74px;border-radius:10px;background:var(--vidro) center/cover;box-shadow:0 8px 22px rgba(0,0,0,.45);flex:none;transition:width .35s var(--sai),height .35s var(--sai)}
#cab{min-width:0;flex:1}
#nome{font-size:21px;line-height:26px;font-weight:650;letter-spacing:-.2px;display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;overflow:hidden;overflow-wrap:anywhere}
#com{color:var(--fraco);font-size:15px;line-height:20px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-top:2px}
#pilha{display:flex;flex:none;padding-left:9px}#pilha>*{margin-left:-9px}
.rosto{position:relative;display:grid;place-items:center;flex:none;width:var(--l,34px);height:var(--l,34px);border-radius:50%;font-weight:650;font-size:calc(var(--l,34px)*.42);background:var(--cr,#4a4f5a);overflow:hidden;transition:filter .5s,opacity .5s}
.rosto.rec{background:none;border-radius:0;overflow:visible}.rosto img,.rosto canvas{width:100%;height:100%;object-fit:cover;display:block}.rosto.rec canvas{object-fit:contain}
#aviso{position:absolute;left:50%;top:calc(max(14px,env(safe-area-inset-top)) + 88px);transform:translate(-50%,-10px) scale(.96);opacity:0;z-index:5;pointer-events:none;white-space:nowrap;max-width:88vw;overflow:hidden;text-overflow:ellipsis;
background:rgba(22,24,29,.94);border:1px solid var(--fio);border-radius:99px;padding:10px 18px;font-size:15px;font-weight:550;box-shadow:0 12px 34px rgba(0,0,0,.5);transition:opacity .2s,transform .35s var(--mola)}
#aviso.on{opacity:1;transform:translate(-50%,0)}
/* controles */
#painel{flex:none;padding:18px var(--md) 0 var(--me)}
.cheio{position:relative;width:100%;max-width:520px;margin:0 auto;height:58px;border-radius:29px;display:flex;align-items:center;justify-content:center;gap:10px;font-size:18px;font-weight:650;color:var(--tinta);
background:linear-gradient(var(--cima),var(--baixo)) padding-box,linear-gradient(rgba(255,255,255,.3),rgba(255,255,255,.05) 55%,rgba(255,255,255,.03)) border-box,linear-gradient(var(--cima),var(--baixo)) border-box;border:1px solid transparent;
box-shadow:0 2px 5px rgba(0,0,0,.35),0 14px 32px rgba(0,0,0,.4);transition:transform .28s var(--mola),color .5s}
.cheio:active,.circ:active,.chip:active,.reac button:active,#enviar:active{transform:scale(.94);transition-duration:.09s}
#gente{display:flex;justify-content:center;gap:6px;margin-bottom:20px}
.p{flex:1 1 0;min-width:0;max-width:112px;text-align:center;--l:60px}.p .rosto{margin:0 auto 7px}.p.falta .rosto{filter:brightness(.42) saturate(.6)}.p.fora .rosto{opacity:.35}
.p b{display:block;font-weight:620;font-size:15px;line-height:20px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.p small{display:block;font-size:13px;line-height:17px;color:var(--fraco);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.selo{position:absolute;right:-3px;bottom:-2px;width:21px;height:21px;border-radius:50%;background:var(--ok);color:#06281a;display:grid;place-items:center;transform:scale(0);transition:transform .4s var(--mola)}.selo svg{width:13px;height:13px;stroke-width:3.4}
.p.pronto .selo{transform:none}.ro{position:relative;width:60px;margin:0 auto}
#espera{color:var(--fraco);text-align:center;font-size:15px;padding:4px 0 2px;margin:0 auto}
#toca{display:flex;align-items:center;gap:14px}
#tempo{flex:1;min-width:0}#pos{display:block;font-size:30px;line-height:34px;font-weight:620;letter-spacing:-.6px;font-variant-numeric:tabular-nums}#est{display:block;font-size:14px;line-height:19px;color:var(--fraco);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.circ{width:52px;height:52px;border-radius:50%;display:grid;place-items:center;background:var(--vidro);box-shadow:inset 0 1px rgba(255,255,255,.12);transition:transform .28s var(--mola);flex:none;position:relative}
.circ b{position:absolute;font-size:10px;font-weight:700;top:21px}.circ.g{width:64px;height:64px;color:var(--tinta);background:linear-gradient(var(--cima),var(--baixo));box-shadow:inset 0 1px rgba(255,255,255,.3),0 12px 28px rgba(0,0,0,.4)}
#pedir{width:auto;height:48px;padding:0 20px;border-radius:24px;background:var(--vidro);box-shadow:inset 0 1px rgba(255,255,255,.12);display:flex;align-items:center;gap:9px;font-weight:600;transition:transform .28s var(--mola)}#pedir:active{transform:scale(.95)}#pedir svg{width:20px;height:20px}
/* conversa */
#conv{position:relative;flex:1;min-height:0;margin-top:14px}
#mensagens{list-style:none;padding:26px var(--md) 14px var(--me);height:100%;overflow-y:auto;overscroll-behavior:contain;display:flex;flex-direction:column;gap:11px;-webkit-mask:linear-gradient(transparent,#000 34px);mask:linear-gradient(transparent,#000 34px);scrollbar-width:none}
#mensagens::-webkit-scrollbar{display:none}#mensagens>:first-child{margin-top:auto}
#mensagens li{display:flex;gap:10px;align-items:flex-start;--l:30px;max-width:88%;animation:chega .42s var(--sai) both}
#mensagens li.eu{align-self:flex-end;flex-direction:row-reverse;animation-name:vai}
#mensagens li.junto{margin-top:-5px}#mensagens li.junto .rosto{visibility:hidden}
.b{min-width:0}.b em{display:block;font-style:normal;font-size:13px;line-height:17px;color:var(--fraco);margin-bottom:1px}.b p{font-size:17px;line-height:23px;font-weight:560;overflow-wrap:anywhere}
.eu .b{background:rgba(255,255,255,.12);border-radius:20px 20px 6px 20px;padding:8px 14px 9px}.junto .b em{display:none}
#mensagens li.ev{align-self:center;max-width:100%;color:var(--fraco);font-size:14px;line-height:19px;text-align:center}
#mensagens li.re{align-items:center;--l:28px}.re img{width:34px;height:34px;animation:pula .6s var(--mola) both}.re .rs{display:flex}.re .rs .rosto+.rosto{margin-left:-8px}
#mensagens #pontos{align-items:center}#pontos i{width:7px;height:7px;border-radius:50%;background:#fff;opacity:.4;animation:ponto 1.1s infinite}#pontos i:nth-of-type(2){animation-delay:.14s}#pontos i:nth-of-type(3){animation-delay:.28s}#pontos u{display:flex;gap:5px;text-decoration:none}
#vazio{position:absolute;left:32px;right:32px;bottom:24px;text-align:center;color:var(--fraco);font-size:16px;transition:opacity .25s}
/* doca */
#doca{flex:none;padding:6px 0 max(14px,env(safe-area-inset-bottom));position:relative}
.reac{display:flex;justify-content:space-between;padding:0 calc(var(--md) - 8px) 0 calc(var(--me) - 8px);max-width:520px;width:100%;margin:0 auto}
.reac button{flex:1 1 0;min-width:0;max-width:64px;height:54px;border-radius:50%;display:grid;place-items:center;transition:transform .3s var(--mola)}.reac img{width:33px;height:33px;pointer-events:none}
.chips{display:flex;gap:8px;overflow-x:auto;padding:6px var(--md) 12px var(--me);scrollbar-width:none}.chips::-webkit-scrollbar{display:none}
.chip{flex:none;height:40px;padding:0 16px;border-radius:20px;background:var(--vidro);font-size:15px;font-weight:570;white-space:nowrap;transition:transform .28s var(--mola)}
#form{display:flex;gap:0;margin:0 calc(var(--md) - 4px) 0 calc(var(--me) - 4px);height:50px;border-radius:25px;background:rgba(255,255,255,.1);box-shadow:inset 0 0 0 1px var(--fio);align-items:center;padding:0 5px 0 20px;transition:background .2s}#form:focus-within{background:rgba(255,255,255,.14)}
#txt{flex:1;min-width:0;height:100%;font-size:17px}#txt::placeholder{color:var(--fraco)}
#enviar{width:40px;height:40px;border-radius:50%;display:grid;place-items:center;color:var(--tinta);background:linear-gradient(var(--cima),var(--baixo));transform:scale(0);opacity:0;transition:transform .3s var(--mola),opacity .15s}.tem #enviar{transform:none;opacity:1}
#chatOff{color:var(--fraco);font-size:14px;text-align:center;padding:0 24px 4px}
.voa{position:fixed;z-index:9;width:44px;height:44px;margin:-22px;pointer-events:none;animation:voa .95s var(--sai) forwards}
/* teclado aberto: a conversa ganha o espaco */
.escrevendo #poster{width:32px;height:47px}.escrevendo #painel,.escrevendo .chips{display:none}.escrevendo #nome{-webkit-line-clamp:1}.escrevendo #doca{padding-bottom:10px}
/* fim */
#fim{position:fixed;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:8px;text-align:center;padding:40px;animation:chega .5s var(--sai) both}
#fim span{width:84px;height:84px;border-radius:50%;background:var(--vidro);display:grid;place-items:center;margin-bottom:14px}#fim h1{font-size:25px;line-height:31px;font-weight:650;letter-spacing:-.3px;max-width:15em}#fim p{color:var(--fraco);max-width:24em}
.pre #painel,.pre #conv,.pre #doca,.pre header{opacity:0}#painel,#conv,#doca,header{transition:opacity .4s}
@keyframes chega{from{opacity:0;transform:translateY(14px)}}@keyframes vai{from{opacity:0;transform:translateY(20px) scale(.92)}}@keyframes pula{from{transform:scale(.2)}}
@keyframes ponto{0%,60%,100%{transform:none;opacity:.4}30%{transform:translateY(-5px);opacity:1}}@keyframes voa{15%{transform:translateY(-26px) scale(1.5)}to{transform:translateY(-190px) scale(1.05);opacity:0}}
/* baixo e largo: o iPhone Duo fechado (466 x 678) e telefones pequenos */
@media (max-height:760px){#poster{width:42px;height:62px}header{padding-top:0}#painel{padding-top:13px}.p{--l:46px}.ro{width:46px}.p .rosto{margin-bottom:4px}.p small{font-size:12px;line-height:15px}.selo{width:18px;height:18px}#gente{margin-bottom:13px}
.cheio{height:50px;border-radius:25px;font-size:17px}.circ.g{width:58px;height:58px}.circ{width:48px;height:48px}.circ b{top:19px}#conv{margin-top:6px}.reac button{width:48px;height:46px}.reac img{width:30px;height:30px}.chips{padding-top:4px;padding-bottom:9px}.chip{height:36px;border-radius:18px;font-size:14px}#form{height:46px}#txt{font-size:16px}#enviar{width:36px;height:36px}#doca{padding-bottom:max(10px,env(safe-area-inset-bottom))}}
/* largo e deitado: o Duo aberto (951 x 669), telefone deitado, tablet. Duas
   metades exatas, com a dobra no meio e nada para tocar em cima dela: a
   esquerda, o filme e quem esta; a direita, a conversa. */
@media (min-width:700px) and (orientation:landscape),(min-width:500px) and (max-height:420px) and (orientation:landscape){
#app{display:grid;grid-template-columns:50% 50%;grid-template-rows:auto 1fr auto auto;padding:0;--dobra:30px}
#app:before{content:"";grid-area:1/2/5/3;background:linear-gradient(90deg,rgba(8,8,9,0),rgba(8,8,9,.42) 34%)}
header{grid-area:1/1/2/2;padding:max(26px,env(safe-area-inset-top)) var(--dobra) 0 max(30px,env(safe-area-inset-left));gap:20px;align-items:flex-end}
#poster{width:104px;height:154px;border-radius:14px}#nome{font-size:32px;line-height:37px;letter-spacing:-.6px;-webkit-line-clamp:3}#com{font-size:17px;line-height:23px;white-space:normal;margin-top:5px}#pilha{--l:44px;align-self:flex-end}
#painel{grid-area:2/1/3/2;align-self:center;padding:16px var(--dobra) 16px max(30px,env(safe-area-inset-left));min-height:0}
#gente{justify-content:flex-start;gap:4px;margin-bottom:24px}.p{--l:76px;max-width:118px}.ro{width:76px}.p b{font-size:16px}.p small{font-size:14px;line-height:18px}.selo{width:24px;height:24px}
.cheio{height:62px;border-radius:31px;font-size:19px;max-width:none}#espera{text-align:left;font-size:17px}
#toca{flex-wrap:wrap;gap:22px 16px}#tempo{flex:0 0 100%}#pos{font-size:64px;line-height:68px;letter-spacing:-2px}#est{font-size:18px;line-height:24px;margin-top:4px}.circ{width:62px;height:62px}.circ b{top:25px;font-size:11px}.circ.g{width:80px;height:80px}#pedir{height:56px;border-radius:28px;padding:0 24px;font-size:17px}
#conv{grid-area:1/2/3/3;margin:0}#mensagens{padding:max(28px,env(safe-area-inset-top)) max(26px,env(safe-area-inset-right)) 14px var(--dobra)}
#doca{display:contents}
.reac{grid-area:3/1/5/2;align-self:end;max-width:none;padding:0 calc(var(--dobra) - 10px) max(20px,env(safe-area-inset-bottom)) calc(max(30px,env(safe-area-inset-left)) - 10px)}.reac button{width:60px;height:58px}.reac img{width:37px;height:37px}
.chips{grid-area:3/2/4/3;padding:6px max(26px,env(safe-area-inset-right)) 12px var(--dobra)}
#form,#chatOff{grid-area:4/2/5/3;margin:0 max(24px,env(safe-area-inset-right)) max(20px,env(safe-area-inset-bottom)) var(--dobra)}#form{height:52px}#chatOff{text-align:left;padding:0}
#aviso{left:25%;top:22px}#vazio{left:var(--dobra);right:26px;bottom:26px}
.escrevendo #painel{display:block}.escrevendo .chips{display:flex}.escrevendo #poster{width:104px;height:154px}.escrevendo #nome{-webkit-line-clamp:3}}
/* deitado e baixo: telefone comum deitado, ou o Duo aberto com o teclado */
@media (min-width:700px) and (orientation:landscape) and (max-height:540px),(min-width:500px) and (max-height:420px) and (orientation:landscape){
#poster{width:56px;height:83px}.escrevendo #poster{width:56px;height:83px}header{padding-top:max(16px,env(safe-area-inset-top));align-items:center;gap:16px}#nome,.escrevendo #nome{font-size:22px;line-height:27px;-webkit-line-clamp:2}#com{font-size:15px;line-height:20px;margin-top:2px}
#painel{padding-top:10px;padding-bottom:8px}.p{--l:44px}.ro{width:44px}.p small{font-size:12px;line-height:15px}#gente{margin-bottom:12px}.cheio{height:48px;font-size:17px}#toca{flex-wrap:nowrap}#tempo{flex:1}#pos{font-size:32px;line-height:36px;letter-spacing:-.6px}#est{font-size:14px;margin:0}.circ{width:48px;height:48px}.circ b{top:19px}.circ.g{width:60px;height:60px}
.reac{padding-bottom:max(12px,env(safe-area-inset-bottom))}.reac button{width:50px;height:46px}.reac img{width:31px;height:31px}#form,#chatOff{margin-bottom:max(12px,env(safe-area-inset-bottom))}#form{height:46px}.chips{padding-bottom:9px}}
@media (min-width:500px) and (orientation:landscape) and (max-height:350px){#poster,.escrevendo #poster{width:36px;height:53px}header{padding-top:max(10px,env(safe-area-inset-top));gap:12px}#nome,.escrevendo #nome{font-size:19px;line-height:23px;-webkit-line-clamp:1}.p{--l:38px}.ro{width:38px}.p b{font-size:14px;line-height:18px}.selo{width:16px;height:16px}#gente{margin-bottom:8px}#painel{padding-top:6px;padding-bottom:4px}.cheio{height:44px}#app{--dobra:18px}.reac button{height:42px}.escrevendo #painel,.escrevendo .chips{display:none}}
@media (min-width:500px) and (orientation:landscape) and (max-height:305px){.p small,.p b{display:none}}
/* pouca largura: "1:41:05" ao lado dos tres botoes */
@media (max-width:699px) and (orientation:landscape) and (max-height:420px){#pilha{display:none}#toca{gap:8px}#pos{font-size:22px;line-height:28px;letter-spacing:-.4px}#est{font-size:13px}.circ{width:40px;height:40px}.circ svg{width:26px;height:26px}.circ b{top:15px;font-size:9px}.circ.g{width:48px;height:48px}#pedir{height:42px;padding:0 16px;font-size:15px}}
@media (max-width:350px){#toca{gap:8px}#pos{font-size:23px;line-height:29px;letter-spacing:-.4px}}
/* o Duo aberto em pe (669 x 951) e tablets em pe: uma coluna, com folego */
@media (min-width:600px) and (min-height:761px) and (orientation:portrait){:root{--me:max(40px,env(safe-area-inset-left));--md:max(40px,env(safe-area-inset-right))}#poster{width:84px;height:124px;border-radius:13px}#nome{font-size:29px;line-height:34px;letter-spacing:-.5px}#com{font-size:17px;line-height:23px}#pilha{--l:46px}
.p{--l:80px;max-width:136px}.ro{width:80px}.p b{font-size:17px}.p small{font-size:14px;line-height:18px}.cheio{height:62px;border-radius:31px;font-size:19px;max-width:none}#pos{font-size:48px;line-height:52px;letter-spacing:-1.2px}#est{font-size:17px;line-height:23px}.circ{width:62px;height:62px}.circ b{top:25px;font-size:11px}.circ.g{width:78px;height:78px}
.b p{font-size:19px;line-height:26px}.b em{font-size:14px}.reac button{width:64px;height:62px}.reac img{width:40px;height:40px}.reac{max-width:560px}#form{height:54px;border-radius:27px}.chip{height:44px;border-radius:22px;font-size:16px}}
/* dobrado como um laptop: o filme em cima, a conversa e os toques embaixo */
@media (vertical-viewport-segments:2){#app{display:grid;grid-template-rows:env(viewport-segment-height 0 0,50%) env(viewport-segment-height 0 1,50%);align-content:space-between;padding:0}header{grid-area:1/1;align-self:start;padding-top:28px}#painel{grid-area:1/1;align-self:end;padding-bottom:28px}#conv{grid-area:2/1;margin-bottom:178px}#doca{grid-area:2/1;align-self:end}}
@media (prefers-reduced-motion:reduce){*,*:before,*:after{animation-duration:.01ms!important;transition-duration:.01ms!important}.voa{display:none}}
#controle,#voltarFim{display:flex;align-items:center;justify-content:center;min-height:44px;min-width:44px;flex:none;color:var(--texto);background:var(--vidro);border-radius:99px;text-decoration:none}
#voltarFim{padding:0 22px;margin-top:20px;gap:8px}
#controle:focus-visible,#voltarFim:focus-visible{outline:2px solid currentColor}
@media(max-width:380px){header{gap:10px}header #pilha{display:none}}
</style>
</head>
<body class="pre">
<div id="fundo"><i id="arte"></i></div>
<div id="app">
  <header>
    <a id="controle" href="/c" aria-label="Voltar ao controle">${svg('<path d="m15 5-7 7 7 7"/>', 22)}</a>
    <div id="poster"></div>
    <div id="cab"><h1 id="nome"></h1><p id="com"></p></div>
    <div id="pilha" aria-hidden="true"></div>
  </header>
  <p id="aviso" role="status"></p>
  <section id="painel">
    <div id="lobby" hidden>
      <div id="gente"></div>
      <button id="comecar" class="cheio" type="button"></button>
      <p id="espera" hidden></p>
    </div>
    <div id="toca" hidden>
      <div id="tempo"><span id="pos">0:00</span><span id="est"></span></div>
      <button class="circ" id="menos" data-pulo="-10" type="button">${svg(IC.volta, 30)}<b>10</b></button>
      <button class="circ g" id="tocar" type="button"></button>
      <button class="circ" id="mais" data-pulo="10" type="button">${svg(IC.avanca, 30)}<b>10</b></button>
      <button id="pedir" type="button" hidden></button>
    </div>
  </section>
  <section id="conv"><ul id="mensagens" aria-live="polite"></ul><p id="vazio"></p></section>
  <footer id="doca">
    <div class="reac" id="reacoes" role="group"></div>
    <div class="chips" id="frases" role="group"></div>
    <form id="form" autocomplete="off" hidden><input id="txt" maxlength="200" enterkeyhint="send" autocapitalize="sentences"><button id="enviar" type="submit">${svg(IC.envia, 22)}</button></form>
    <p id="chatOff" hidden></p>
  </footer>
</div>
<div id="fim" hidden><span></span><h1></h1><p></p><a id="voltarFim" href="/c">Voltar ao controle</a></div>
<script>
"use strict";
const TEXTOS = ${JSON.stringify(TEXTOS)};
const EMOJIS = ${JSON.stringify(EMOJIS)};
const ICONE = ${JSON.stringify({ play: svg(IC.play, 28), pausa: svg(IC.pausa, 28), play2: svg(IC.play, 22), mao: svg(IC.mao), ok: svg(IC.ok), qr: svg(IC.qr, 36) })};
const lang = (navigator.language || "en").slice(0, 2);
const T = TEXTOS[lang] || TEXTOS.en;
document.documentElement.lang = TEXTOS[lang] ? lang : "en";
document.title = "Nuvio · " + T.titulo;
const $ = (id) => document.getElementById(id);
$("controle").setAttribute("aria-label", T.voltar);
$("voltarFim").textContent = T.voltar;
const cap = (s) => (s ? s.charAt(0).toUpperCase() + s.slice(1) : s);
const fmt = (s, n) => cap(s.replace(/\\{n\\}/g, n));
const el = (tag, cls, txt) => { const e = document.createElement(tag); if (cls) e.className = cls; if (txt !== undefined) e.textContent = txt; return e; };
let ws = null, sala = null, eu = "", offset = 0, melhorRtt = 1e9, tentativa = 0, acabou = false;

// /j/<sala 32 hex><codigo 8>: o codigo e de uso unico; depois, a chave de sessao.
const m0 = location.pathname.match(/^\\/j\\/([0-9a-f]{32})([0-9A-Z]{8})\\/?$/);
const salaId = m0 ? m0[1] : "";
const codigo = m0 ? m0[2] : "";
const guardada = (() => { try { return JSON.parse(sessionStorage.getItem("juntos") || "null"); } catch { return null; } })();
let chave = guardada && guardada.s === salaId && guardada.c === codigo && /^[0-9a-f]{36}$/.test(guardada.k) ? guardada.k : "";

let avisoT = 0;
function aviso(t, some) {
  clearTimeout(avisoT);
  if (t) $("aviso").textContent = t; else if (!some) $("aviso").textContent = "";
  $("aviso").className = t ? "on" : "";
  if (t && some) avisoT = setTimeout(() => { $("aviso").className = ""; }, some);
}
function encerrar(k) {
  acabou = true;
  aviso(T[k]);
  $("aviso").className = "";
  if (chave) try { sessionStorage.removeItem("juntos"); } catch {}
  const f = $("fim").children;
  if (f && f.length === 3) { f[0].innerHTML = k === "fim" ? ICONE.ok : ICONE.qr; f[1].textContent = T[k]; f[2].textContent = T[k + "Sub"]; }
  $("fim").hidden = false; $("app").hidden = true;
}

// --- a arte e a cor do botao -------------------------------------------------
// A conta do acetinado (src/acetinado.h da TV): fica o matiz, o brilho vai para
// um degrau fixo. Sem CORS no poster, o botao fica branco.
const lin = (c) => (c <= 0.04045 ? c / 12.92 : ((c + 0.055) / 1.055) ** 2.4);
const gam = (c) => { c = Math.min(1, Math.max(0, c)); return c <= 0.0031308 ? 12.92 * c : 1.055 * c ** (1 / 2.4) - 0.055; };
function oklab(r, g, b) {
  r = lin(r); g = lin(g); b = lin(b);
  const l = Math.cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b), m = Math.cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b), s = Math.cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
  return [0.2104542553 * l + 0.793617785 * m - 0.0040720468 * s, 1.9779984951 * l - 2.428592205 * m + 0.4505937099 * s, 0.0259040371 * l + 0.7827717662 * m - 0.808675766 * s];
}
function corDe(L, C, h) {
  for (; ; C -= 0.004) {
    const a = Math.max(0, C) * Math.cos(h), b = Math.max(0, C) * Math.sin(h);
    const l = (L + 0.3963377774 * a + 0.2158037573 * b) ** 3, m = (L - 0.1055613458 * a - 0.0638541728 * b) ** 3, s = (L - 0.0894841775 * a - 1.291485548 * b) ** 3;
    const v = [4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s, -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s, -0.0041960863 * l - 0.7034186147 * m + 1.707614701 * s];
    if (C <= 0 || v.every((x) => x > -0.002 && x < 1.002)) return "rgb(" + v.map((x) => Math.round(gam(x) * 255)).join(",") + ")";
  }
}
function pintar(img) {
  try {
    const c = document.createElement("canvas"); c.width = 40; c.height = 60;
    const g = c.getContext("2d", { willReadFrequently: true }); g.drawImage(img, 0, 0, 40, 60);
    const d = g.getImageData(0, 0, 40, 60).data, bal = new Array(24).fill(0), som = bal.map(() => [0, 0, 0]);
    for (let i = 0; i < d.length; i += 4) {
      const [L, a, b] = oklab(d[i] / 255, d[i + 1] / 255, d[i + 2] / 255), C = Math.hypot(a, b);
      if (C < 0.045 || L < 0.22 || L > 0.95) continue;
      const k = Math.floor(((Math.atan2(b, a) / Math.PI + 1) / 2) * 23.999), p = C * C;
      bal[k] += p; som[k][0] += L * p; som[k][1] += a * p; som[k][2] += b * p;
    }
    const k = bal.indexOf(Math.max(...bal));
    if (bal[k] < 0.12) return;
    const [L, a, b] = som[k].map((x) => x / bal[k]), h = Math.atan2(b, a), C = Math.hypot(a, b), claro = L > 0.68;
    const l0 = claro ? 0.86 : 0.52, c0 = claro ? Math.min(C * 0.78, 0.095) : Math.min(C * 0.86, 0.15), r = document.documentElement.style;
    r.setProperty("--cima", corDe(l0 + 0.018, c0, h)); r.setProperty("--baixo", corDe(l0 - 0.022, c0, h)); r.setProperty("--tinta", claro ? "#15161a" : "#fff");
  } catch {}
}
let posterDe = "";
function poster(u) {
  if (!/^https:\\/\\//.test(u || "")) u = "";
  if (u === posterDe) return;
  posterDe = u;
  // Outro titulo: a cor volta ao branco ate a arte nova dizer a dela.
  for (const v of ["--cima", "--baixo", "--tinta"]) if (document.documentElement.style.removeProperty) document.documentElement.style.removeProperty(v);
  if (!u) { $("poster").style.backgroundImage = ""; $("arte").className = ""; return; }
  const usa = (cors) => {
    const img = new Image(); if (cors) img.crossOrigin = "anonymous"; img.referrerPolicy = "no-referrer";
    img.onload = () => { if (u !== posterDe) return; const v = "url(" + JSON.stringify(u) + ")"; $("poster").style.backgroundImage = v; $("arte").style.backgroundImage = v; $("arte").className = "on"; if (cors) pintar(img); };
    img.onerror = () => { if (cors) usa(false); };
    img.src = u;
  };
  usa(true);
}

// --- rostos: sem fundo e sem contorno, como na TV (src/avrecorte.c) ----------
const recortes = new Map();
function recortar(img) {
  const N = 144, c = document.createElement("canvas"); c.width = c.height = N;
  const g = c.getContext("2d", { willReadFrequently: true }); g.drawImage(img, 0, 0, N, N);
  const im = g.getImageData(0, 0, N, N), d = im.data, dist = (i, m) => Math.hypot(d[i * 4] - m[0], d[i * 4 + 1] - m[1], d[i * 4 + 2] - m[2]);
  let transp = 0; for (let i = 3; i < d.length; i += 4) transp += d[i] < 250;
  if (transp < N * N / 50) {
    const borda = []; for (let x = 0; x < N; x++) borda.push(x); for (let y = 0; y < N * 0.6; y++) borda.push(y * N, y * N + N - 1);
    let m = [0, 1, 2].map((k) => borda.reduce((s, i) => s + d[i * 4 + k], 0) / borda.length);
    if (borda.reduce((s, i) => s + dist(i, m), 0) / borda.length > 16) return null;      // foto: fica no circulo
    const fora = new Uint8Array(N * N);
    const cresce = (sem, lim) => { const f = sem.filter((i) => !fora[i] && dist(i, m) < lim + 6); f.forEach((i) => (fora[i] = 1)); while (f.length) { const i = f.pop(), x = i % N, y = (i / N) | 0; for (const [q, w] of [[x + 1, y], [x - 1, y], [x, y + 1], [x, y - 1]]) { if (q < 0 || w < 0 || q >= N || w >= N) continue; const j = w * N + q; if (!fora[j] && dist(j, m) < lim) { fora[j] = 1; f.push(j); } } } };
    for (let y = 0; y < N; y++) borda.push(y * N, y * N + N - 1);
    cresce(borda, 34);
    // um circulo de cor dentro do fundo (os bichos): sai tambem
    let x0 = N, x1 = 0, y0 = N; for (let i = 0; i < N * N; i++) if (!fora[i]) { const x = i % N, y = (i / N) | 0; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; }
    const R = (x1 - x0 + 1) / 2, cx = (x0 + x1) / 2, cy = y0 + R, arco = [];
    if (R > N / 4) {
      for (let k = 0; k < 180; k++) { const a = (k * Math.PI) / 180, i = Math.round(cy - Math.sin(a) * R * 0.94) * N + Math.round(cx + Math.cos(a) * R * 0.94), o = Math.round(cy - Math.sin(a) * R * 1.07) * N + Math.round(cx + Math.cos(a) * R * 1.07); if (!fora[i] && (o < 0 || o >= N * N || fora[o])) arco.push(i); }
      if (arco.length > 165) { const m2 = [0, 1, 2].map((k) => arco.reduce((s, i) => s + d[i * 4 + k], 0) / arco.length);
        if (arco.reduce((s, i) => s + dist(i, m2), 0) / arco.length < 14) { m = m2; for (let i = 0; i < N * N; i++) fora[i] = Math.hypot((i % N) - cx, ((i / N) | 0) - cy) > R - 1.5 ? 1 : 0; cresce(arco, 40); } }
    }
    for (let i = 0; i < N * N; i++) {
      if (fora[i]) { d[i * 4 + 3] = 0; continue; }
      const x = i % N, y = (i / N) | 0; let v = 0; for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) { const q = x + a, w = y + b; if (q >= 0 && w >= 0 && q < N && w < N) v |= fora[w * N + q]; }
      if (v) { const a = Math.min(1, Math.max(0, (dist(i, m) - 22) / 84)); if (a > 0.02) for (let k = 0; k < 3; k++) d[i * 4 + k] = (d[i * 4 + k] - (1 - a) * m[k]) / a; d[i * 4 + 3] = a * 255; }
    }
    g.putImageData(im, 0, 0);
  }
  let x0 = N, x1 = 0, y0 = N, y1 = 0, base = 0; for (let i = 0; i < N * N; i++) if (d[i * 4 + 3] > 24) { const x = i % N, y = (i / N) | 0; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
  const L = x1 - x0 + 1; let A = y1 - y0 + 1; for (let x = x0; x <= x1; x++) base += d[((y1 - 2) * N + x) * 4 + 3] > 24;
  if (y1 >= N - 2 && A > L && base > L * 0.8) A = L;      // busto: fica o rosto
  const S = Math.max(L, A), o = document.createElement("canvas"); o.width = o.height = S; o.getContext("2d").drawImage(c, x0, y0, L, A, (S - L) / 2, S - A, L, A);
  return o;
}
const CORES = ["#c96a4a", "#4f9a63", "#3a76d6", "#8a5fc4", "#c78a2e", "#2f9a98"];
function rosto(p) {
  const r = el("span", "rosto"); let h = 0; for (const ch of String(p.id || "")) h = (h * 31 + ch.charCodeAt(0)) >>> 0;
  if (r.style && r.style.setProperty) r.style.setProperty("--cr", CORES[h % 6]);
  r.textContent = (p.nome || "?").slice(0, 1).toUpperCase();
  if (!p.av || !/^https:\\/\\//.test(p.av)) return r;
  const poe = (e) => { r.textContent = ""; if (e.canvas) { const c = document.createElement("canvas"); c.width = e.canvas.width; c.height = e.canvas.height; c.getContext("2d").drawImage(e.canvas, 0, 0); r.className += " rec"; r.appendChild(c); } else { const i = document.createElement("img"); i.alt = ""; i.referrerPolicy = "no-referrer"; i.src = p.av; r.appendChild(i); } };
  let e = recortes.get(p.av);
  if (e && e.pronto) { poe(e); return r; }
  if (!e) {
    e = { espera: [] }; recortes.set(p.av, e);
    const usa = (cors) => { const i = new Image(); if (cors) i.crossOrigin = "anonymous"; i.referrerPolicy = "no-referrer"; i.onload = () => { try { if (cors) e.canvas = recortar(i); } catch {} e.pronto = 1; e.espera.forEach((f) => f(e)); }; i.onerror = () => { if (cors) usa(false); }; i.src = p.av; };
    usa(true);
  }
  e.espera.push(poe);
  return r;
}

// --- ligacao -------------------------------------------------------------------
function conectar() {
  if (acabou) return;
  if (!codigo) { encerrar("invalido"); return; }
  const qs = "s=" + salaId + (chave ? "&k=" + chave : "&c=" + codigo);
  if (!tentativa) aviso(T.conectando);
  ws = new WebSocket((location.protocol === "https:" ? "wss://" : "ws://") + location.host + "/ws?" + qs);
  ws.onmessage = (e) => { let m; try { m = JSON.parse(e.data); } catch { return; } receber(m); };
  ws.onclose = (e) => {
    if (acabou) return;
    if (e.code === 4401 || e.code === 4403 || e.code === 4001) { encerrar("invalido"); return; }
    if (e.code === 4409) { encerrar("cheia"); return; }
    if (e.code === 4410) { encerrar("fim"); return; }
    aviso(T.caiu);
    tentativa++;
    setTimeout(conectar, Math.min(30000, 1000 * 2 ** Math.min(tentativa, 5)));
  };
}
function mandar(m) { if (ws && ws.readyState === 1) { ws.send(JSON.stringify(m)); return true; } return false; }
function ping() { mandar({ t: "ping", c: performance.now() }); }
setInterval(ping, 30000);

const membro = (id) => sala && sala.membros.find((x) => x.id === id);
function nome(id) { const p = membro(id); return p ? (id === eu ? T.voce : p.nome) : ""; }
function souAnf() { const p = membro(eu); return !!(p && p.anf); }
function posAlvo() {
  if (!sala) return 0;
  const r = sala.rel, agoraS = performance.now() + offset;
  return r.estado === "tocando" ? Math.max(r.pos0, r.pos0 + (agoraS - r.t0) / 1000) : r.pos0;
}
function relogio(s) {
  s = Math.max(0, Math.floor(s));
  const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), x = String(s % 60).padStart(2, "0");
  return h ? h + ":" + String(m).padStart(2, "0") + ":" + x : m + ":" + x;
}

// --- conversa --------------------------------------------------------------------
let ultimo = { de: "", t: 0 };
function por(li) {
  const u = $("mensagens"), perto = u.scrollHeight - u.scrollTop - u.clientHeight < 140;
  u.appendChild(li);
  while (u.children.length > 80) u.firstChild.remove();
  if (perto || li.className.includes("eu")) u.scrollTop = u.scrollHeight;
  $("vazio").style.opacity = 0;
}
function linha(texto, de) {
  if (!de) { ultimo = { de: "", t: 0 }; por(el("li", "ev", texto)); return; }
  const p = membro(de) || { id: de, nome: "?" }, junto = ultimo.de === de && Date.now() - ultimo.t < 90000, li = el("li", (de === eu ? "eu" : "") + (junto ? " junto" : ""));
  const b = el("div", "b");
  if (de !== eu) { li.append(rosto(p)); b.append(el("em", "", p.nome)); }
  b.append(el("p", "", texto)); li.append(b);
  ultimo = { de, t: Date.now() };
  parou(de);
  por(li);
}
let reacU = null;
function reagiu(k, de) {
  const p = membro(de) || { id: de, nome: "?" };
  if (!EMOJIS[k]) return;
  if (reacU && reacU.k === k && Date.now() - reacU.t < 6000 && reacU.li === $("mensagens").lastChild) {      // iguais se juntam
    reacU.t = Date.now(); if (!reacU.de.includes(de)) { reacU.de.push(de); reacU.rs.append(rosto(p)); } return;
  }
  const li = el("li", "re" + (de === eu ? " eu" : "")), rs = el("span", "rs"), i = el("img"); i.alt = T.reac[k]; i.src = EMOJIS[k];
  rs.append(rosto(p)); li.append(rs, i); ultimo = { de: "", t: 0 };
  por(li); reacU = { k, t: Date.now(), de: [de], li, rs };
}
let ultChat = 0;
function chat(c) {
  if (c.id <= ultChat) return;
  ultChat = c.id;
  linha(c.txt, c.de);
}
const escrevem = new Map();
function parou(de) { if (escrevem.has(de)) { clearTimeout(escrevem.get(de)); escrevem.delete(de); pontos(); } }
function digita(de) { if (de === eu) return; clearTimeout(escrevem.get(de)); escrevem.set(de, setTimeout(() => parou(de), 4000)); pontos(); }
let pontosLi = null;
function pontos() {
  if (pontosLi) { pontosLi.remove(); pontosLi = null; }
  if (!escrevem.size) return;
  pontosLi = el("li"); pontosLi.id = "pontos";
  for (const id of escrevem.keys()) pontosLi.append(rosto(membro(id) || { id, nome: "?" }));
  const u = el("u"); u.append(el("i"), el("i"), el("i")); pontosLi.append(u);
  por(pontosLi);
}

function receber(m) {
  switch (m.t) {
    case "pong": {
      const rtt = performance.now() - m.c;
      if (rtt < melhorRtt * 1.5) { offset = m.s - (m.c + rtt / 2); melhorRtt = Math.min(melhorRtt, rtt); }
      break;
    }
    case "sessao":
      eu = m.id;
      chave = m.k;
      try { sessionStorage.setItem("juntos", JSON.stringify({ s: salaId, k: chave, c: codigo })); } catch {}
      tentativa = 0; melhorRtt = 1e9; aviso("");
      for (let i = 0; i < 6; i++) setTimeout(ping, i * 200);
      $("form").hidden = !m.chat; $("chatOff").hidden = !!m.chat;
      break;
    case "historico": for (const c of m.itens) chat(c); break;
    case "sala": sala = m; desenhar(); break;
    case "membro":
      if (sala) { const i = sala.membros.findIndex((x) => x.id === m.id); if (i >= 0) { sala.membros[i] = { ...sala.membros[i], ...m }; desenhar(); } }
      break;
    case "chat": chat(m); break;
    case "digitando": digita(m.de); break;
    case "reacao": reagiu(m.k, m.de); break;
    case "frase": linha(T.fr[m.k] || "", m.de); break;
    case "aviso": if (T.aviso[m.k]) linha(fmt(T.aviso[m.k], nome(m.quem) || m.nome || ""), ""); break;
    case "recusado":
      if (m.k === "so_anfitriao") aviso(fmt(T.soAnf, nome(m.anf) || T.anfitriao), 2600);
      else if (m.k === "rapido") aviso(T.rapido, 2000);
      break;
    case "fim": encerrar("fim"); break;
    case "erro": if (m.k === "fim") encerrar("fim"); break;
  }
}

const lista = (n) => (n.length < 2 ? n.join("") : n.slice(0, -1).join(", ") + " " + T.e + " " + n[n.length - 1]);
let ultSeq = 0, genteDe = "", pilhaDe = "", tocarDe = "";
function desenhar() {
  const r = sala.rel, lobby = r.estado === "lobby", outros = sala.membros.filter((p) => p.id !== eu);
  const ep = String(r.ep || sala.cfg.ep || "").split(":");
  document.body.className = document.body.className.replace("pre", "");
  $("nome").textContent = sala.cfg.titulo || T.titulo;
  $("com").textContent = [ep.length === 3 ? T.tp + ep[1] + ":E" + ep[2] : "", outros.length ? fmt(T.com, lista(outros.map((p) => p.nome))) : T.so].filter(Boolean).join(" · ");
  poster(sala.cfg.poster);
  if (ultSeq && sala.seq !== ultSeq && r.op && T.acao[r.op] && r.autor && r.autor !== "sala") linha(fmt(T.acao[r.op], nome(r.autor)), "");
  ultSeq = sala.seq;
  const travado = sala.controle === "anfitriao" && !souAnf(), prontos = sala.membros.every((p) => !p.on || p.st === "pronto" || p.st === "tocando");
  $("lobby").hidden = !lobby; $("toca").hidden = lobby;
  // Comecar e so do anfitriao (logica.js); os outros veem de quem depende.
  $("comecar").hidden = !souAnf(); $("espera").hidden = souAnf();
  if (lobby) {
    $("comecar").innerHTML = ICONE.play2 + "<span></span>";
    if ($("comecar").lastChild) $("comecar").lastChild.textContent = prontos ? T.comecar : T.comecarJa;
    const anf = sala.membros.find((p) => p.anf); $("espera").textContent = fmt(T.espera, anf ? anf.nome : T.anfitriao);
  }
  const g = JSON.stringify(sala.membros.map((p) => [p.id, p.nome, p.av]));
  if (g !== genteDe) {      // refaz so quando muda quem esta; o estado troca no lugar
    genteDe = g; $("gente").textContent = "";
    for (const p of sala.membros) { const d = el("div", "p"), ro = el("div", "ro"), s = el("span", "selo"); s.innerHTML = ICONE.ok; ro.append(rosto(p), s); d.append(ro, el("b", "", cap(p.id === eu ? T.voce : p.nome)), el("small")); $("gente").appendChild(d); }
  }
  sala.membros.forEach((p, i) => { const d = $("gente").children[i]; if (!d || !d.lastChild) return; const ok = p.st === "pronto" || p.st === "tocando";
    d.className = "p" + (!p.on ? " fora" : ok ? " pronto" : " falta"); d.lastChild.textContent = !p.on ? T.st.ausente : (T.st[p.st] || p.st) + (p.st === "carregando" && p.pct ? " " + p.pct + "%" : ""); });
  const pl = lobby ? "" : JSON.stringify(outros.map((p) => [p.id, p.av, p.on]));
  if (pl !== pilhaDe) { pilhaDe = pl; $("pilha").textContent = ""; if (!lobby) for (const p of outros.slice(0, 4)) $("pilha").appendChild(rosto(p)); }
  $("est").textContent = T.estado[r.estado] || "";
  const tc = r.estado === "tocando" ? "pausa" : "play";
  if (tc !== tocarDe) { tocarDe = tc; $("tocar").innerHTML = ICONE[tc]; $("tocar").setAttribute("aria-label", T[tc]); }
  for (const id of ["tocar", "menos", "mais"]) $(id).hidden = travado;
  $("pedir").hidden = !travado || (r.estado !== "tocando" && r.estado !== "esperando");
  $("pos").textContent = relogio(posAlvo());
}
setInterval(() => { if (sala) $("pos").textContent = relogio(posAlvo()); }, 250);

// --- toques ------------------------------------------------------------------------
const treme = (ms) => { try { if (navigator.vibrate) navigator.vibrate(ms); } catch {} };
$("comecar").onclick = () => { if (sala && mandar({ t: "cmd", op: "comecar", seqBase: sala.seq })) treme(14); };
$("tocar").onclick = () => { if (sala && mandar({ t: "cmd", op: sala.rel.estado === "tocando" ? "pausa" : "play", pos: posAlvo(), seqBase: sala.seq })) treme(10); };
for (const [id, s] of [["menos", -10], ["mais", 10]])
  $(id).onclick = () => { if (sala && mandar({ t: "cmd", op: "seek", pos: Math.max(0, posAlvo() + s), seqBase: sala.seq })) treme(8); };
$("pedir").onclick = () => { if (mandar({ t: "pedir", k: "pausa" })) { aviso(T.pedido, 2200); treme(10); } };
$("form").onsubmit = (e) => {
  e.preventDefault();
  const t = $("txt").value.trim();
  if (!t || !mandar({ t: "chat", txt: t.slice(0, 200) })) return;
  $("txt").value = ""; $("form").className = ""; treme(8);
};
let ultDig = 0;
$("txt").oninput = () => {
  const tem = !!$("txt").value.trim(); $("form").className = tem ? "tem" : "";
  if (tem && Date.now() - ultDig > 1800) { ultDig = Date.now(); mandar({ t: "digitando" }); }
};
$("txt").onfocus = () => { document.body.className += " escrevendo"; setTimeout(() => { $("mensagens").scrollTop = 1e9; }, 260); };
$("txt").onblur = () => { document.body.className = document.body.className.replace(/ ?escrevendo/g, ""); };
(function montar() {
  for (const [id, t] of [["menos", T.voltar10], ["mais", T.avancar10], ["reacoes", T.reacoes], ["frases", T.frases], ["mensagens", T.conversa], ["enviar", T.enviar], ["txt", T.chat]]) $(id).setAttribute("aria-label", t);
  $("txt").placeholder = T.chat; $("chatOff").textContent = T.chatOff; $("vazio").textContent = T.vazio;
  $("pedir").innerHTML = ICONE.mao + "<span></span>"; if ($("pedir").lastChild) $("pedir").lastChild.textContent = T.pedirPausa;
  for (const k of ${JSON.stringify(ORDEM_REAC)}) {
    const b = el("button"), i = el("img"); b.type = "button"; b.setAttribute("aria-label", T.reac[k]); i.alt = ""; i.src = EMOJIS[k]; b.appendChild(i);
    b.onclick = () => {
      if (!mandar({ t: "reacao", k })) return;
      const c = b.getBoundingClientRect(), v = el("img", "voa"); v.src = EMOJIS[k]; v.alt = ""; v.style.left = c.left + c.width / 2 + "px"; v.style.top = c.top + c.height / 2 + "px";
      v.onanimationend = () => v.remove(); document.body.appendChild(v); treme(12);
    };
    $("reacoes").appendChild(b);
  }
  for (const k of ${JSON.stringify(ORDEM_FR)}) {
    const b = el("button", "chip", T.fr[k]); b.type = "button"; b.onclick = () => { if (mandar({ t: "frase", k })) treme(8); }; $("frases").appendChild(b);
  }
  // Abrir, fechar ou girar muda o tamanho, nao a leitura: quem estava na ultima
  // mensagem continua nela, e o texto por enviar fica onde estava.
  if (typeof ResizeObserver !== "undefined") {
    const u = $("mensagens"); let preso = true;
    u.addEventListener("scroll", () => { preso = u.scrollHeight - u.scrollTop - u.clientHeight < 60; }, { passive: true });
    new ResizeObserver(() => { if (preso) u.scrollTop = u.scrollHeight; }).observe(u);
  }
  // iPhone: o teclado nao muda a altura da pagina; a parte visivel, sim.
  const vv = typeof visualViewport === "undefined" ? null : visualViewport;
  if (vv) { const a = () => { document.documentElement.style.setProperty("--alto", vv.height + "px"); $("app").style.transform = vv.offsetTop ? "translateY(" + vv.offsetTop + "px)" : ""; }; vv.addEventListener("resize", a); vv.addEventListener("scroll", a); a(); }
})();
conectar();
</script>
</body>
</html>`;
}
