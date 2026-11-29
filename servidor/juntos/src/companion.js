// PWA Nuvio Companion (/c, /c/:codigo, /c/manifest.webmanifest, /c/sw.js).
// Autocontido (HTML + CSS + JS inline, zero CDN, zero framework), visual escuro
// fiel ao mockup aprovado, PT/EN/ES via navigator.language e zero jargao tecnico.

const TEXTOS = {
  pt: {
    tituloApp: "Nuvio Companion",
    tvPadrao: "TV da sala",
    celPadrao: "Celular",
    conectarTitulo: "Conectar a uma TV",
    conectarSub: "Digite os 6 números que aparecem na tela da TV.",
    codLabel: "Código de 6 dígitos",
    nomeLabel: "Nome deste aparelho",
    conectarBtn: "Conectar à TV",
    conectarDica: "Abra Configurações › Celulares na TV para ver o código e o QR.",
    codInvalido: "Digite os 6 números mostrados na TV.",
    codExpirado: "Código não encontrado ou vencido. Peça um novo na TV.",
    muitasTentativas: "Muitas tentativas. Espere alguns minutos.",
    erroServidor: "Não foi possível falar com a TV agora. Tente de novo.",
    confirmandoTitulo: "Confirmando na TV…",
    confirmandoSub: "Confirme esta conexão na tela da TV para continuar.",
    recusadoTv: "A TV recusou a conexão.",
    revogado: "Este aparelho foi desconectado da TV.",
    statusConectado: "Conectado",
    statusReconectando: "Reconectando…",
    statusPendente: "Aguardando TV",
    statusPausado: "Controle pausado",
    statusOffline: "Sem conexão",
    statusOutraAba: "Aberto em outra aba",
    tvDesconectadaTitulo: "TV desconectada",
    tvDesconectadaSub: "Quando a TV abrir o Nuvio, o controle aparece aqui.",
    offlineTitulo: "Conexão interrompida",
    offlineSub: "Ao reconectar, você volta ao que estiver na TV.",
    tentarAgora: "Tentar agora",
    outraAbaTitulo: "Aberto em outra janela",
    outraAbaSub: "O controle está ativo em outra aba deste aparelho.",
    reconectarAqui: "Usar esta janela",
    pinTitulo: "Tela de PIN",
    pinSub: "Por segurança, o PIN é digitado só no controle da TV.",
    infantilTitulo: "Perfil Infantil",
    infantilSub: "O celular fica em pausa enquanto uma criança usa a TV.",
    escolhaTitulo: "Escolha de perfil",
    escolhaSub: "Escolha um perfil na TV para continuar.",
    pausadoPerfilTitulo: "Controle em pausa",
    pausadoPerfilSub: "Outro perfil está usando a TV agora.",
    buscarTitulo: "Buscar na TV",
    buscarPlaceholder: "Títulos, pessoas",
    buscarDica: "O que você escrever aparece na TV.",
    outroDigitando: "{n} está digitando na TV.",
    assumirTeclado: "Assumir teclado",
    buscasRapidas: "Buscas rápidas",
    popularesNaTv: "Populares na TV",
    naTvAgora: "Na TV agora",
    pausar: "Pausar",
    continuar: "Continuar",
    voltar10: "−10 s",
    avancar10: "+10 s",
    legendas: "Legendas",
    audio: "Áudio",
    desligadas: "Desligadas",
    original: "Original",
    travaAtiva: "Sem passar na frente",
    assistirNaTv: "Assistir na TV",
    salvar: "Salvar",
    salvo: "✓ Salvo",
    assistirJuntos: "Assistir Juntos",
    salaAberta: "Sala aberta na TV",
    salaSub: "Entre direto pelo celular para conversar e acompanhar.",
    salaMembros: "{a} de {b} na sala",
    entrarSala: "Entrar na Sala",
    abrindoSala: "Abrindo sala…",
    homeTitulo: "Tudo pronto",
    homeSub: "Quando você abrir uma busca, um vídeo ou uma sala na TV, os controles aparecem aqui.",
    abrirBusca: "Abrir busca na TV",
    tvChamando: "A TV está chamando você.",
    fecharAviso: "Entendi",
    ativarAvisos: "Ativar avisos",
    ativandoAvisos: "Ativando…",
    avisosAtivos: "Avisos ativados ✓",
    avisosBloqueados: "Avisos bloqueados no navegador",
    avisosIosDica: "No iPhone, adicione à Tela de Início para receber avisos.",
    avisosErro: "Não foi possível ativar os avisos agora.",
    desconectarTv: "Desconectar esta TV",
    cancelar: "Cancelar",
    substituirTitle: "Conectar a outra TV?",
    substituirSub: "Este celular já está conectado a {n}. Quer trocar usando o código {c}?",
    usarNovoCodigo: "Conectar com novo código",
    voltarTvAtual: "Voltar para TV atual",
  },
  en: {
    tituloApp: "Nuvio Companion",
    tvPadrao: "Living room TV",
    celPadrao: "Phone",
    conectarTitulo: "Connect to a TV",
    conectarSub: "Type the 6 digits shown on your TV screen.",
    codLabel: "6-digit code",
    nomeLabel: "Device name",
    conectarBtn: "Connect to TV",
    conectarDica: "Open Settings › Phones on your TV to see the code and QR.",
    codInvalido: "Enter the 6 digits shown on your TV.",
    codExpirado: "Code not found or expired. Get a new one on the TV.",
    muitasTentativas: "Too many attempts. Wait a few minutes.",
    erroServidor: "Could not reach the TV right now. Try again.",
    confirmandoTitulo: "Confirming on TV…",
    confirmandoSub: "Confirm this connection on your TV screen to continue.",
    recusadoTv: "The TV declined the connection.",
    revogado: "This device was disconnected from the TV.",
    statusConectado: "Connected",
    statusReconectando: "Reconnecting…",
    statusPendente: "Waiting for TV",
    statusPausado: "Control paused",
    statusOffline: "Disconnected",
    statusOutraAba: "Open in another tab",
    tvDesconectadaTitulo: "TV disconnected",
    tvDesconectadaSub: "When Nuvio opens on the TV, controls will appear here.",
    offlineTitulo: "Connection lost",
    offlineSub: "When reconnected, you return to what is on the TV.",
    tentarAgora: "Try now",
    outraAbaTitulo: "Open in another window",
    outraAbaSub: "Control is active in another tab on this device.",
    reconectarAqui: "Use this window",
    pinTitulo: "PIN screen",
    pinSub: "For security, the PIN is only entered with the TV remote.",
    infantilTitulo: "Kids profile",
    infantilSub: "Phone control stays paused while a child uses the TV.",
    escolhaTitulo: "Choose a profile",
    escolhaSub: "Pick a profile on the TV to continue.",
    pausadoPerfilTitulo: "Control paused",
    pausadoPerfilSub: "Another profile is using the TV right now.",
    buscarTitulo: "Search on TV",
    buscarPlaceholder: "Titles, people",
    buscarDica: "What you type appears on the TV.",
    outroDigitando: "{n} is typing on the TV.",
    assumirTeclado: "Take over keyboard",
    buscasRapidas: "Quick searches",
    popularesNaTv: "Popular on TV",
    naTvAgora: "On TV now",
    pausar: "Pause",
    continuar: "Resume",
    voltar10: "−10 s",
    avancar10: "+10 s",
    legendas: "Subtitles",
    audio: "Audio",
    desligadas: "Off",
    original: "Original",
    travaAtiva: "No skipping ahead",
    assistirNaTv: "Watch on TV",
    salvar: "Save",
    salvo: "✓ Saved",
    assistirJuntos: "Watch Together",
    salaAberta: "Room open on TV",
    salaSub: "Join directly from your phone to chat and follow along.",
    salaMembros: "{a} of {b} in room",
    entrarSala: "Join Room",
    abrindoSala: "Opening room…",
    homeTitulo: "All set",
    homeSub: "When you open search, playback, or a room on the TV, controls appear here.",
    abrirBusca: "Open search on TV",
    tvChamando: "Your TV is calling you.",
    fecharAviso: "Got it",
    ativarAvisos: "Enable alerts",
    ativandoAvisos: "Enabling…",
    avisosAtivos: "Alerts enabled ✓",
    avisosBloqueados: "Alerts blocked in browser",
    avisosIosDica: "On iPhone, add to Home Screen to receive alerts.",
    avisosErro: "Could not enable alerts right now.",
    desconectarTv: "Disconnect this TV",
    cancelar: "Cancel",
    substituirTitle: "Connect to another TV?",
    substituirSub: "This phone is already connected to {n}. Switch using code {c}?",
    usarNovoCodigo: "Connect with new code",
    voltarTvAtual: "Back to current TV",
  },
  es: {
    tituloApp: "Nuvio Companion",
    tvPadrao: "TV de la sala",
    celPadrao: "Teléfono",
    conectarTitulo: "Conectar a una TV",
    conectarSub: "Escribe los 6 números que aparecen en la TV.",
    codLabel: "Código de 6 dígitos",
    nomeLabel: "Nombre de este dispositivo",
    conectarBtn: "Conectar a la TV",
    conectarDica: "Abre Ajustes › Teléfonos en la TV para ver el código y el QR.",
    codInvalido: "Escribe los 6 números mostrados en la TV.",
    codExpirado: "Código no encontrado o vencido. Pide uno nuevo en la TV.",
    muitasTentativas: "Demasiados intentos. Espera unos minutos.",
    erroServidor: "No se pudo conectar con la TV ahora. Inténtalo de nuevo.",
    confirmandoTitulo: "Confirmando en la TV…",
    confirmandoSub: "Confirma esta conexión en la pantalla de la TV para continuar.",
    recusadoTv: "La TV rechazó la conexión.",
    revogado: "Este dispositivo se desconectó de la TV.",
    statusConectado: "Conectado",
    statusReconectando: "Reconectando…",
    statusPendente: "Esperando a la TV",
    statusPausado: "Control en pausa",
    statusOffline: "Sin conexión",
    statusOutraAba: "Abierto en otra pestaña",
    tvDesconectadaTitulo: "TV desconectada",
    tvDesconectadaSub: "Cuando la TV abra Nuvio, el control aparecerá aquí.",
    offlineTitulo: "Conexión interrumpida",
    offlineSub: "Al reconectar, volverás a lo que esté en la TV.",
    tentarAgora: "Intentar ahora",
    outraAbaTitulo: "Abierto en otra ventana",
    outraAbaSub: "El control está activo en otra pestaña de este dispositivo.",
    reconectarAqui: "Usar esta ventana",
    pinTitulo: "Pantalla de PIN",
    pinSub: "Por seguridad, el PIN se ingresa solo con el control de la TV.",
    infantilTitulo: "Perfil Infantil",
    infantilSub: "El teléfono queda en pausa mientras un niño usa la TV.",
    escolhaTitulo: "Elegir perfil",
    escolhaSub: "Elige un perfil en la TV para continuar.",
    pausadoPerfilTitulo: "Control en pausa",
    pausadoPerfilSub: "Otro perfil está usando la TV ahora.",
    buscarTitulo: "Buscar en la TV",
    buscarPlaceholder: "Títulos, personas",
    buscarDica: "Lo que escribas aparece en la TV.",
    outroDigitando: "{n} está escribiendo en la TV.",
    assumirTeclado: "Tomar teclado",
    buscasRapidas: "Búsquedas rápidas",
    popularesNaTv: "Populares en la TV",
    naTvAgora: "En la TV ahora",
    pausar: "Pausar",
    continuar: "Continuar",
    voltar10: "−10 s",
    avancar10: "+10 s",
    legendas: "Subtítulos",
    audio: "Audio",
    desligadas: "Desactivados",
    original: "Original",
    travaAtiva: "Sin adelantarse",
    assistirNaTv: "Ver en la TV",
    salvar: "Guardar",
    salvo: "✓ Guardado",
    assistirJuntos: "Ver Juntos",
    salaAberta: "Sala abierta en la TV",
    salaSub: "Entra directo desde tu teléfono para chatear y acompañar.",
    salaMembros: "{a} de {b} en la sala",
    entrarSala: "Entrar a la Sala",
    abrindoSala: "Abriendo sala…",
    homeTitulo: "Todo listo",
    homeSub: "Cuando abras una búsqueda, un video o una sala en la TV, los controles aparecerán aquí.",
    abrirBusca: "Abrir búsqueda en la TV",
    tvChamando: "La TV te está llamando.",
    fecharAviso: "Entendido",
    ativarAvisos: "Activar avisos",
    ativandoAvisos: "Activando…",
    avisosAtivos: "Avisos activados ✓",
    avisosBloqueados: "Avisos bloqueados en el navegador",
    avisosIosDica: "En iPhone, añádelo a la pantalla de inicio para recibir avisos.",
    avisosErro: "No se pudieron activar los avisos ahora.",
    desconectarTv: "Desconectar esta TV",
    cancelar: "Cancelar",
    substituirTitle: "¿Conectar a otra TV?",
    substituirSub: "Este teléfono ya está conectado a {n}. ¿Cambiar usando el código {c}?",
    usarNovoCodigo: "Conectar con nuevo código",
    voltarTvAtual: "Volver a la TV actual",
  },
};

const ICONES_SVG = {
  search: "M16 16l5 5 M18 10a8 8 0 1 1-16 0 8 8 0 0 1 16 0",
  lock: "M5 10h14v10H5z M8 10V7a4 4 0 0 1 8 0v3",
  tv: "M2 4h20v13H2z M8 21h8 M12 17v4",
  people: "M3 20v-2a5 5 0 0 1 10 0v2 M11 7a3 3 0 1 1-6 0 3 3 0 0 1 6 0 M16 5a3 3 0 0 1 0 6 M17 14a4 4 0 0 1 4 4v2",
  play: "m7 4 13 8-13 8z",
  pause: "M8 5v14 M16 5v14",
  bell: "M4 17h16l-2-3V9a6 6 0 0 0-12 0v5z M10 20h4",
  wifi: "M2 8q10-9 20 0 M5 12q7-6 14 0 M9 16q3-3 6 0 M12 20h.01",
  phone: "M7 3h10v18H7z M11 17.8h2",
};

const ICONE_PWA_SVG =
  "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 512 512'>" +
  "<rect width='512' height='512' rx='112' fill='#141518'/>" +
  "<rect x='24' y='24' width='464' height='464' rx='96' fill='none' stroke='#ffd06c' stroke-opacity='.25' stroke-width='8'/>" +
  "<rect x='84' y='128' width='344' height='220' rx='24' fill='none' stroke='#f3f2ef' stroke-width='24'/>" +
  "<path d='M188 396h136M256 348v48' stroke='#f3f2ef' stroke-width='24' stroke-linecap='round'/>" +
  "<path d='M224 196l88 42-88 42z' fill='#ffd06c'/>" +
  "</svg>";

export function manifestCompanion() {
  const iconeUrl = "data:image/svg+xml," + encodeURIComponent(ICONE_PWA_SVG);
  return JSON.stringify(
    {
      name: "Nuvio Companion",
      short_name: "Nuvio",
      description: "Controle a busca, reprodução e salas da sua TV Nuvio.",
      start_url: "/c",
      scope: "/c",
      display: "standalone",
      background_color: "#0d0d0d",
      theme_color: "#141518",
      icons: [
        {
          src: iconeUrl,
          sizes: "192x192",
          type: "image/svg+xml",
          purpose: "any maskable",
        },
        {
          src: iconeUrl,
          sizes: "512x512",
          type: "image/svg+xml",
          purpose: "any maskable",
        },
      ],
    },
    null,
    2
  );
}

// Service Worker do Nuvio Companion (/c/sw.js).
// Regra obrigatoria Safari iOS: TODO evento "push" chama event.waitUntil(self.registration.showNotification(...)).
export function swCompanion() {
  return `"use strict";
const PADRAO_MSG = {
  pt: { titulo: "Nuvio", busca: "A TV está chamando para buscar.", central: "A TV está chamando você.", sala: "Convite para assistir juntos na TV.", trava: "Aviso de série na TV." },
  en: { titulo: "Nuvio", busca: "Your TV is calling to search.", central: "Your TV is calling you.", sala: "Invite to watch together on TV.", trava: "Series notice on TV." },
  es: { titulo: "Nuvio", busca: "La TV te llama para buscar.", central: "La TV te está llamando.", sala: "Invitación para ver juntos en la TV.", trava: "Aviso de serie en la TV." }
};

function textosSw() {
  const lang = ((self.navigator && self.navigator.language) || "en").slice(0, 2).toLowerCase();
  return PADRAO_MSG[lang] || PADRAO_MSG.en;
}

self.addEventListener("install", (event) => {
  event.waitUntil(self.skipWaiting());
});

self.addEventListener("activate", (event) => {
  event.waitUntil(self.clients.claim());
});

self.addEventListener("push", (event) => {
  const T = textosSw();
  let dados = {};
  if (event.data) {
    try { dados = event.data.json() || {}; }
    catch {
      try { dados = { body: event.data.text() }; } catch { dados = {}; }
    }
  }
  const titulo = typeof dados.title === "string" && dados.title ? dados.title
    : (typeof dados.titulo === "string" && dados.titulo ? dados.titulo
      : (typeof dados.nomeTv === "string" && dados.nomeTv ? dados.nomeTv : T.titulo));
  let corpo = typeof dados.body === "string" && dados.body ? dados.body : "";
  if (!corpo) {
    if (dados.motivo === "chamar_busca") corpo = T.busca;
    else if (dados.motivo === "convite_sala") corpo = T.sala;
    else if (dados.motivo === "convite_trava") corpo = T.trava;
    else corpo = T.central;
  }
  const url = typeof dados.url === "string" && dados.url.startsWith("/c") ? dados.url : "/c";
  const tag = typeof dados.tag === "string" && dados.tag ? dados.tag : "nuvio-companion";
  event.waitUntil(
    self.registration.showNotification(titulo, {
      body: corpo,
      tag,
      renotify: true,
      data: { url },
    })
  );
});

self.addEventListener("notificationclick", (event) => {
  event.notification.close();
  const raw = event.notification && event.notification.data && event.notification.data.url;
  const alvo = typeof raw === "string" && raw.startsWith("/c") ? raw : "/c";
  event.waitUntil(
    self.clients.matchAll({ type: "window", includeUncontrolled: true }).then((lista) => {
      for (const c of lista) {
        try {
          const u = new URL(c.url);
          if (u.pathname.startsWith("/c") && "focus" in c) return c.focus();
        } catch {}
      }
      if (self.clients.openWindow) return self.clients.openWindow(alvo);
    })
  );
});
`;
}

export function paginaCompanion({ codigo = "", apiBase = "" } = {}) {
  const codLimpo = String(codigo || "").replace(/\D/g, "").slice(0, 6);
  const apiLimpa = String(apiBase || "").replace(/\/+$/, "");
  const iconeUrl = "data:image/svg+xml," + encodeURIComponent(ICONE_PWA_SVG);

  return `<!doctype html>
<html lang="pt">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="referrer" content="no-referrer">
<meta name="robots" content="noindex">
<meta name="theme-color" content="#141518">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<link rel="manifest" href="/c/manifest.webmanifest">
<link rel="icon" href="${iconeUrl}">
<title>Nuvio Companion</title>
<style>
:root{
  --ink:#f3f2ef;--sub:#b8b9b9;--focus:#ffd06c;--surface:rgba(14,15,18,.91);
  --bg:#0d0d0d;--card:#141518;--ok:#89d6ab;--warn:#f2debc;--err:#f29b9b;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;padding:0;background:var(--bg);color:var(--ink);color-scheme:dark;
  font-family:Inter,-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
body{min-height:100dvh;display:flex;justify-content:center;
  padding:max(8px,env(safe-area-inset-top)) 10px max(12px,env(safe-area-inset-bottom))}
main{width:100%;max-width:410px;display:flex;flex-direction:column}
.phone{position:relative;flex:1;min-height:calc(100dvh - 24px);display:flex;flex-direction:column;
  overflow:hidden;border-radius:26px;background:var(--card);
  background-image:radial-gradient(ellipse at 10% 0,#292920,transparent 46%);
  box-shadow:inset 0 0 0 1px #ffffff16,0 12px 32px #0008;font-size:14px}
header{display:flex;gap:10px;align-items:center;justify-content:space-between;
  padding:16px 18px 13px;border-bottom:1px solid #ffffff12}
.place{display:flex;align-items:center;gap:7px;font-size:15px;font-weight:650;letter-spacing:-.02em}
.connection{display:flex;align-items:center;gap:6px;color:#bac3bc;margin-top:3px;font-size:11.5px}
.dot{display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--ok);flex:none}
.dot.warn{background:var(--focus)}
.dot.off{background:#6d6e72}
.avatar{display:grid;place-items:center;width:32px;height:32px;border-radius:50%;
  background:#594936;color:#ffdcac;font-weight:650;flex:none}
.phone-body{flex:1;display:flex;flex-direction:column;gap:16px;padding:20px 17px 18px}
.ey{font-size:10px;text-transform:uppercase;font-weight:650;letter-spacing:.09em;color:var(--sub)}
.mut{color:var(--sub);line-height:1.48}
.stack{display:grid;gap:10px}
.row{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.between{justify-content:space-between}
h1,h2,h3,p,figure{margin:0}
h2{font-size:clamp(22px,5vw,28px);font-weight:650;letter-spacing:-.04em;line-height:1.12}
h3{font-size:15px;font-weight:650;letter-spacing:-.02em}
p{font-size:13px;color:#babbb8;line-height:1.46}
button,input,select{font:inherit}
button,select{cursor:pointer}
button{touch-action:manipulation;color:inherit;border:0;background:#27282a;border-radius:999px;
  padding:.6em 1em;font-weight:600;line-height:1.2;min-height:40px;transition:transform .1s ease,background .12s ease}
button:hover:not(:disabled){background:#37383c}
button:active:not(:disabled){transform:translateY(1px)}
button.primary{background:var(--focus);color:#241b0c;min-height:44px}
button.primary:hover:not(:disabled){background:#ffd985}
button.ghost{background:transparent;box-shadow:inset 0 0 0 1px #ffffff24;color:#d8d7d3}
button.danger{background:#2c1d1e;color:#f3b4b4;box-shadow:inset 0 0 0 1px #ffffff16}
button:disabled,input:disabled{cursor:default;opacity:.52}
button:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--focus);outline-offset:2px}
select{color:inherit;border:0;background:#27282a;border-radius:999px;padding:.5em .95em;font-weight:600;min-height:38px}
.icon{width:1.22em;height:1.22em;vertical-align:-.22em;fill:none;stroke:currentColor;
  stroke-width:1.75;stroke-linecap:round;stroke-linejoin:round;flex:none}
button .icon{pointer-events:none}
.field{display:flex;align-items:center;gap:8px;padding:0 13px;border-radius:12px;
  background:#252628;box-shadow:inset 0 0 0 1px #ffffff27}
.field:focus-within{box-shadow:inset 0 0 0 2px #e7c47f}
.field input{width:100%;min-width:0;font-size:16px;color:#f7f5f1;border:0;padding:13px 0;background:transparent;outline:0}
.field input:focus-visible{outline:0}
.code-input{font-size:26px!important;font-weight:680;letter-spacing:.18em;text-align:center;font-variant-numeric:tabular-nums}
.suggest{display:flex;gap:6px;flex-wrap:wrap}
.suggest button{font-size:12.5px;min-height:36px}
.notice{border-radius:12px;background:#332e23;padding:12px;display:grid;gap:8px}
.notice button{justify-self:start}
.notice p{color:var(--warn)}
.call-banner{border-radius:14px;background:linear-gradient(135deg,#3f3218,#262118);
  box-shadow:inset 0 0 0 1px #ffd06c55;padding:12px 13px;display:flex;align-items:center;
  justify-content:space-between;gap:10px}
.call-banner b{font-size:13.5px;color:#fff4dc}
.call-banner button{min-height:34px;padding:.4em .85em;font-size:12px}
.erro{color:var(--err);font-size:13px;min-height:18px}
.security{width:46px;height:46px;border-radius:14px;display:grid;place-items:center;background:#2c2d2e;font-size:21px}
.hero{min-height:158px;border-radius:14px;display:flex;flex-direction:column;justify-content:flex-end;
  align-items:flex-start;gap:4px;padding:14px;
  background-image:linear-gradient(0deg,#090b0dea 0%,#090b0d33 95%),radial-gradient(circle at 75% 20%,#3d3221,#16171a);
  background-size:cover;background-position:center;box-shadow:inset 0 0 0 1px #ffffff16}
.hero h2{font-size:26px}
.hero p{color:#f1f0eb}
.transport{display:grid;grid-template-columns:1fr auto 1fr;gap:7px}
.transport button{font-size:13px;padding:.6em .8em}
.line{display:flex;justify-content:space-between;gap:8px;align-items:center;font-size:13px}
.progress{margin:5px 0;height:5px;background:#ffffff24;border-radius:5px;overflow:hidden}
.progress i{display:block;background:#e4c384;height:5px;transition:width .25s linear}
.time{font-variant-numeric:tabular-nums;color:#babbb8;font-size:11px}
.mini-posters{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px}
.mini-posters figure{min-width:0}
.cover{width:100%;aspect-ratio:2/3;display:grid;place-items:center;text-align:center;padding:6px;
  border-radius:6px;background:linear-gradient(155deg,#2a2b30,#18191d);color:#d7d6d1;font-size:11px;font-weight:600;
  background-size:cover;background-position:center;box-shadow:inset 0 0 0 1px #ffffff14}
.mini-posters figcaption{font-size:11px;text-overflow:ellipsis;overflow:hidden;white-space:nowrap;margin-top:4px;color:#c8c8c4}
.room-card{border-radius:14px;background:#1d1e22;box-shadow:inset 0 0 0 1px #ffffff1c;padding:14px;display:grid;gap:10px}
.footer-actions{margin-top:auto;padding-top:12px;border-top:1px solid #ffffff12;display:grid;gap:8px}
.push-row{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap}
.push-note{font-size:12px;color:var(--sub)}
.pulse{animation:pulse 1.6s ease-in-out infinite}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:.45}}
@media(max-width:460px){body{padding:0}.phone{border-radius:0;min-height:100dvh;box-shadow:none}}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{animation-duration:.01ms!important;transition-duration:.01ms!important}}
</style>
</head>
<body>
<main><article class="phone" id="app"></article></main>
<script>
"use strict";
const TEXTOS = ${JSON.stringify(TEXTOS)};
const ICONES = ${JSON.stringify(ICONES_SVG)};
const CODIGO_URL = ${JSON.stringify(codLimpo)};
const API_BASE = ${JSON.stringify(apiLimpa)};
const CHAVE_STORAGE = "nuvio_companion_v1";

const lang = (navigator.language || "en").slice(0, 2).toLowerCase();
const T = TEXTOS[lang] || TEXTOS.en;
document.documentElement.lang = TEXTOS[lang] ? lang : "en";

const $ = (id) => document.getElementById(id);
const esc = (v) => String(v ?? "").replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const posterOk = (v) => typeof v === "string" && /^https:\\/\\/[^\\s"'()<>\\\\]+$/.test(v);
const fmt = (s, vars) => String(s).replace(/\\{(\\w+)\\}/g, (_, k) => (vars && vars[k] != null ? String(vars[k]) : ""));
const ic = (name) => '<svg class="icon" aria-hidden="true" viewBox="0 0 24 24"><path d="' + (ICONES[name] || "") + '"/></svg>';
const fmtTempo = (seg) => {
  const n = Math.max(0, Math.floor(Number(seg) || 0));
  const h = Math.floor(n / 3600);
  const m = Math.floor((n % 3600) / 60);
  const s = String(n % 60).padStart(2, "0");
  return h ? h + ":" + String(m).padStart(2, "0") + ":" + s : m + ":" + s;
};
const nomePadraoCel = () => {
  const ua = navigator.userAgent || "";
  if (/iPhone/i.test(ua)) return "iPhone";
  if (/iPad/i.test(ua)) return "iPad";
  if (/Android/i.test(ua)) return "Android";
  return T.celPadrao;
};

function lerCredencial() {
  try {
    const raw = localStorage.getItem(CHAVE_STORAGE);
    if (!raw) return null;
    const o = JSON.parse(raw);
    if (o && o.tvId && o.celId && o.celSegredo) return o;
  } catch {}
  return null;
}
function salvarCredencial(cred) {
  try { localStorage.setItem(CHAVE_STORAGE, JSON.stringify(cred)); } catch {}
}
function limparCredencial() {
  try { localStorage.removeItem(CHAVE_STORAGE); } catch {}
}

const st = {
  cred: lerCredencial(),
  codigoUrl: CODIGO_URL,
  substituirConfirmado: false,
  codigoForm: CODIGO_URL ? (CODIGO_URL.slice(0, 3) + " " + CODIGO_URL.slice(3)) : "",
  nomeForm: nomePadraoCel(),
  erroParear: "",
  pareando: false,
  wsUrl: "",
  bilhete: "",
  vapidPublica: "",
  wsStatus: "idle", // idle | connecting | online | offline | substituido
  tentativa: 0,
  snap: null,
  textoLocal: "",
  posLocal: 0,
  posBaseEm: 0,
  chamado: null,
  salaUrl: "",
  salaSalaId: "",
  pedindoSala: false,
  pushEstado: "idle", // idle | busy | ok | denied | ios_hint | erro
  avisoErro: "",
};

let ws = null;
let reconTimer = 0;
let pollPendenteTimer = 0;
let textoTimer = 0;
let swReg = null;

function limparTimers() {
  clearTimeout(reconTimer); reconTimer = 0;
  clearTimeout(pollPendenteTimer); pollPendenteTimer = 0;
  clearTimeout(textoTimer); textoTimer = 0;
}

function fecharWs() {
  if (ws) {
    try { ws.onopen = ws.onmessage = ws.onclose = ws.onerror = null; ws.close(); } catch {}
    ws = null;
  }
}

function enviarWs(obj) {
  if (ws && ws.readyState === 1) {
    ws.send(JSON.stringify(obj));
    return true;
  }
  return false;
}

async function postApi(caminho, corpo) {
  const base = API_BASE || location.origin;
  const r = await fetch(base + caminho, {
    method: "POST",
    headers: { "content-type": "application/json" },
    body: JSON.stringify(corpo),
  });
  let dados = null;
  try { dados = await r.json(); } catch {}
  return { ok: r.ok, status: r.status, dados };
}

function erroApi(res, padrao) {
  if (res.status === 429) return T.muitasTentativas;
  if (res.status === 404 || res.status === 400) return T.codExpirado;
  if (res.status === 403) return T.revogado;
  return padrao;
}

async function resgatarCodigo() {
  const d = st.codigoForm.replace(/\\D/g, "");
  if (d.length !== 6) {
    st.erroParear = T.codInvalido;
    render();
    return;
  }
  st.pareando = true;
  st.erroParear = "";
  render();
  try {
    const nomeCel = (st.nomeForm || "").trim() || nomePadraoCel();
    const res = await postApi("/v1/companion/parear/resgatar", { codigo: d, nomeCel });
    if (!res.ok || !res.dados || !res.dados.tvId || !res.dados.celId || !res.dados.celSegredo) {
      st.erroParear = erroApi(res, T.erroServidor);
      st.pareando = false;
      render();
      return;
    }
    const d0 = res.dados;
    st.cred = { tvId: d0.tvId, celId: d0.celId, celSegredo: d0.celSegredo, nomeTv: d0.nomeTv || T.tvPadrao, nomeCel };
    salvarCredencial(st.cred);
    st.codigoUrl = "";
    st.substituirConfirmado = false;
    st.wsUrl = d0.ws || "";
    st.bilhete = d0.bilhete || "";
    st.vapidPublica = d0.vapidPublica || "";
    st.snap = { t: "estado", status: d0.estado || "pendente", tvId: d0.tvId, nomeTv: d0.nomeTv || T.tvPadrao, celId: d0.celId, geracao: 1 };
    st.pareando = false;
    conectarWs();
    agendarPollPendente();
  } catch {
    st.erroParear = T.erroServidor;
    st.pareando = false;
    render();
  }
}

async function renovarSessao() {
  if (!st.cred) return false;
  try {
    const res = await postApi("/v1/companion/celular/sessao", {
      tvId: st.cred.tvId,
      celId: st.cred.celId,
      celSegredo: st.cred.celSegredo,
    });
    if (res.status === 403 || res.status === 404) {
      desconectarLocal(T.revogado);
      return false;
    }
    if (!res.ok || !res.dados || !res.dados.bilhete) {
      st.wsStatus = "offline";
      render();
      return false;
    }
    const d = res.dados;
    st.cred.nomeTv = d.nomeTv || st.cred.nomeTv;
    salvarCredencial(st.cred);
    st.wsUrl = d.ws || st.wsUrl;
    st.bilhete = d.bilhete;
    st.vapidPublica = d.vapidPublica || st.vapidPublica;
    const virouAtivo = st.snap && st.snap.status === "pendente" && d.estado === "ativo";
    if (!st.snap || virouAtivo) {
      st.snap = { t: "estado", status: d.estado || "pendente", tvId: d.tvId, nomeTv: st.cred.nomeTv, celId: d.celId, geracao: 1 };
    }
    if (virouAtivo) conectarWs();
    return true;
  } catch {
    st.wsStatus = "offline";
    render();
    return false;
  }
}

function wsDestino() {
  if (st.wsUrl) {
    const sep = st.wsUrl.includes("?") ? "&" : "?";
    return st.wsUrl + sep + "b=" + encodeURIComponent(st.bilhete);
  }
  const proto = location.protocol === "https:" ? "wss://" : "ws://";
  return proto + location.host + "/tv/ws?b=" + encodeURIComponent(st.bilhete);
}

function agendarPollPendente() {
  clearTimeout(pollPendenteTimer);
  if (!st.cred || !st.snap || st.snap.status !== "pendente") return;
  pollPendenteTimer = setTimeout(async () => {
    if (!st.cred || !st.snap || st.snap.status !== "pendente") return;
    if (document.visibilityState === "visible") await renovarSessao();
    agendarPollPendente();
  }, 4000);
}

function agendarReconexao() {
  clearTimeout(reconTimer);
  if (!st.cred || st.wsStatus === "substituido") return;
  st.tentativa += 1;
  const base = Math.min(30000, 1000 * (2 ** Math.min(st.tentativa - 1, 5)));
  const jitter = base * (0.75 + Math.random() * 0.5);
  reconTimer = setTimeout(async () => {
    const ok = await renovarSessao();
    if (ok) conectarWs();
    else if (st.cred) agendarReconexao();
  }, Math.round(jitter));
}

function conectarWs() {
  if (!st.cred || !st.bilhete) return;
  clearTimeout(reconTimer);
  fecharWs();
  st.wsStatus = "connecting";
  render();
  try {
    ws = new WebSocket(wsDestino());
  } catch {
    st.wsStatus = "offline";
    render();
    agendarReconexao();
    return;
  }
  ws.onopen = () => {
    st.tentativa = 0;
    st.wsStatus = "online";
    enviarWs({ t: "visivel", v: document.visibilityState === "visible" ? 1 : 0 });
    render();
  };
  ws.onmessage = (ev) => {
    let m;
    try { m = JSON.parse(ev.data); } catch { return; }
    tratarMensagemWs(m);
  };
  ws.onclose = (ev) => {
    ws = null;
    if (!st.cred) return;
    if (ev.code === 4403) {
      const msg = st.snap && st.snap.status === "pendente" ? T.recusadoTv : T.revogado;
      desconectarLocal(msg);
      return;
    }
    if (ev.code === 4001) {
      st.wsStatus = "substituido";
      render();
      return;
    }
    st.wsStatus = "offline";
    render();
    agendarReconexao();
  };
}

function tratarMensagemWs(m) {
  if (!m || typeof m.t !== "string") return;
  if (m.t === "parear_aceito") {
    renovarSessao().catch(() => {});
    return;
  }
  if (m.t === "estado") {
    const prev = st.snap;
    const prevTela = prev ? (prev.tela || (prev.estado && prev.estado.tela)) : "";
    const nextTela = m.tela || (m.estado && m.estado.tela) || "";
    const prevGer = prev ? prev.geracao : 0;
    const prevStatus = prev ? prev.status : "";
    const prevFoco = prev && prev.focoTeclado ? prev.focoTeclado.celId : "";
    const nextFoco = m.focoTeclado ? m.focoTeclado.celId : "";

    st.snap = m;
    if (m.status !== "pendente") {
      clearTimeout(pollPendenteTimer);
      pollPendenteTimer = 0;
    } else {
      agendarPollPendente();
    }
    if (m.nomeTv && st.cred) {
      st.cred.nomeTv = m.nomeTv;
      salvarCredencial(st.cred);
    }
    if (m.status === "ativo" && m.estado) {
      st.posLocal = Number(m.estado.pos) || 0;
      st.posBaseEm = Date.now();
      if (m.estado.salaId && st.salaSalaId && m.estado.salaId !== st.salaSalaId) {
        st.salaUrl = "";
        st.salaSalaId = "";
        st.pedindoSala = false;
      }
      if (prevGer !== m.geracao || prevTela !== nextTela || document.activeElement?.id !== "query") {
        st.textoLocal = m.estado.consulta || "";
      }
      if (!swReg && st.vapidPublica) detectarPush();
    } else {
      st.textoLocal = "";
    }

    // Se o input de busca esta focado e continuamos elegiveis na busca com mesma geracao e mesmo dono do foco,
    // preserva o input intacto sem perder foco/cursor no celular.
    const inp = $("query");
    if (
      inp &&
      document.activeElement === inp &&
      m.status === "ativo" &&
      nextTela === "busca" &&
      prevStatus === "ativo" &&
      prevTela === "busca" &&
      prevGer === m.geracao &&
      prevFoco === nextFoco
    ) {
      atualizarCabecalho();
      return;
    }
    render();
    return;
  }
  if (m.t === "chamado") {
    st.chamado = m;
    render();
    if (m.motivo === "chamar_busca") $("query")?.focus();
    return;
  }
  if (m.t === "entrar_sala" && typeof m.url === "string" && m.url.startsWith("/j/")) {
    st.salaUrl = m.url;
    st.salaSalaId = m.salaId || "";
    const deviaAbrir = st.pedindoSala;
    st.pedindoSala = false;
    if (deviaAbrir) {
      location.href = m.url;
      return;
    }
    render();
    return;
  }
  if (m.t === "recusado") {
    if (m.motivo === "revogado" || m.motivo === "recusado_tv") {
      desconectarLocal(m.motivo === "recusado_tv" ? T.recusadoTv : T.revogado);
    }
  }
}

function desconectarLocal(motivo = "") {
  limparTimers();
  fecharWs();
  limparCredencial();
  st.cred = null;
  st.wsUrl = "";
  st.bilhete = "";
  st.snap = null;
  st.textoLocal = "";
  st.chamado = null;
  st.salaUrl = "";
  st.salaSalaId = "";
  st.pedindoSala = false;
  st.wsStatus = "idle";
  st.erroParear = motivo || "";
  render();
}

function urlB64ParaBytes(b64u) {
  const p = b64u.replace(/-/g, "+").replace(/_/g, "/");
  const bin = atob(p + "===".slice((p.length + 3) % 4));
  const out = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
  return out;
}
function bytesParaB64u(buf) {
  const bytes = new Uint8Array(buf);
  let s = "";
  for (const b of bytes) s += String.fromCharCode(b);
  return btoa(s).replace(/\\+/g, "-").replace(/\\//g, "_").replace(/=+$/, "");
}

function pushSuportado() {
  return "Notification" in window && "serviceWorker" in navigator && "PushManager" in window;
}

async function detectarPush() {
  if (!st.cred || !st.vapidPublica) return;
  if (!pushSuportado()) {
    if (/iPhone|iPad|iPod/i.test(navigator.userAgent || "") && navigator.standalone === false) {
      st.pushEstado = "ios_hint";
      render();
    }
    return;
  }
  try {
    swReg = await navigator.serviceWorker.register("/c/sw.js", { scope: "/c" });
    if (Notification.permission === "denied") {
      st.pushEstado = "denied";
      render();
      return;
    }
    const sub = await swReg.pushManager.getSubscription();
    if (sub) {
      await enviarAssinaturaPush(sub);
      st.pushEstado = "ok";
      render();
    }
  } catch {}
}

async function enviarAssinaturaPush(sub) {
  if (!st.cred || !sub) return false;
  const kP256 = sub.getKey("p256dh");
  const kAuth = sub.getKey("auth");
  if (!kP256 || !kAuth) return false;
  const res = await postApi("/v1/companion/push/assinar", {
    tvId: st.cred.tvId,
    celId: st.cred.celId,
    celSegredo: st.cred.celSegredo,
    endpoint: sub.endpoint,
    p256dh: bytesParaB64u(kP256),
    auth: bytesParaB64u(kAuth),
  });
  return res.ok;
}

async function ativarAvisos() {
  if (!st.cred || !st.vapidPublica) return;
  if (!pushSuportado()) {
    st.pushEstado = "ios_hint";
    render();
    return;
  }
  st.pushEstado = "busy";
  st.avisoErro = "";
  render();
  try {
    const reg = swReg || (await navigator.serviceWorker.register("/c/sw.js", { scope: "/c" }));
    swReg = reg;
    await navigator.serviceWorker.ready;
    const perm = await Notification.requestPermission();
    if (perm !== "granted") {
      st.pushEstado = perm === "denied" ? "denied" : "idle";
      render();
      return;
    }
    let sub = await reg.pushManager.getSubscription();
    if (!sub) {
      sub = await reg.pushManager.subscribe({
        userVisibleOnly: true,
        applicationServerKey: urlB64ParaBytes(st.vapidPublica),
      });
    }
    const ok = await enviarAssinaturaPush(sub);
    st.pushEstado = ok ? "ok" : "erro";
  } catch {
    st.pushEstado = "erro";
  }
  render();
}

function statusCabecalho() {
  const s = st.snap;
  if (!st.cred) return { cls: "off", txt: "" };
  if (st.wsStatus === "substituido") return { cls: "warn", txt: T.statusOutraAba };
  if (st.wsStatus === "offline" || st.wsStatus === "connecting") return { cls: "warn", txt: st.wsStatus === "connecting" ? T.statusReconectando : T.statusOffline };
  if (s && s.status === "pendente") return { cls: "warn", txt: T.statusPendente };
  if (s && (s.status === "restrito" || s.status === "pausado_perfil")) return { cls: "off", txt: T.statusPausado };
  if (s && s.tvOnline === 0) return { cls: "off", txt: T.tvDesconectadaTitulo };
  return { cls: "", txt: T.statusConectado };
}

function atualizarCabecalho() {
  const el = $("connLine");
  if (!el) return;
  const info = statusCabecalho();
  el.innerHTML = '<i class="dot ' + info.cls + '"></i>' + esc(info.txt);
}

function renderParear() {
  return '<div class="stack">' +
    '<span class="ey">Nuvio</span>' +
    '<h2>' + esc(T.conectarTitulo) + '</h2>' +
    '<p>' + esc(T.conectarSub) + '</p>' +
    '</div>' +
    '<form id="pairForm" class="stack" autocomplete="off">' +
    '<label class="stack"><span class="ey">' + esc(T.codLabel) + '</span>' +
    '<div class="field"><input id="codInput" class="code-input" inputmode="numeric" autocomplete="one-time-code" maxlength="7" placeholder="000 000" value="' + esc(st.codigoForm) + '"></div></label>' +
    '<label class="stack"><span class="ey">' + esc(T.nomeLabel) + '</span>' +
    '<div class="field">' + ic("phone") + '<input id="nomeInput" maxlength="40" placeholder="' + esc(T.celPadrao) + '" value="' + esc(st.nomeForm) + '"></div></label>' +
    '<button id="pairBtn" class="primary" type="submit" ' + (st.pareando ? "disabled" : "") + '>' + esc(st.pareando ? T.confirmandoTitulo : T.conectarBtn) + '</button>' +
    '</form>' +
    '<p class="erro" role="alert">' + esc(st.erroParear) + '</p>' +
    '<p class="mut">' + esc(T.conectarDica) + '</p>';
}

function renderTrocaCodigo() {
  return '<div class="security">' + ic("tv") + '</div>' +
    '<div class="stack">' +
    '<h2>' + esc(T.substituirTitle) + '</h2>' +
    '<p>' + esc(fmt(T.substituirSub, { n: st.cred.nomeTv || T.tvPadrao, c: st.codigoUrl })) + '</p>' +
    '</div>' +
    '<div class="stack">' +
    '<button class="primary" type="button" data-act="usar-novo-codigo">' + esc(T.usarNovoCodigo) + '</button>' +
    '<button class="ghost" type="button" data-act="manter-tv">' + esc(T.voltarTvAtual) + '</button>' +
    '</div>';
}

function renderGuarda(icone, titulo, sub, extra = "") {
  return '<div class="security">' + ic(icone) + '</div>' +
    '<div class="stack"><h2>' + esc(titulo) + '</h2><p>' + esc(sub) + '</p></div>' + extra;
}

function renderHero(e) {
  const hasPoster = posterOk(e.poster);
  const bg = hasPoster
    ? 'style="background-image:linear-gradient(0deg,#090b0dea 0%,#090b0d33 95%),url(&quot;' + esc(e.poster) + '&quot;)"'
    : "";
  return '<section class="hero" ' + bg + '>' +
    '<span class="ey">' + esc(T.naTvAgora) + '</span>' +
    '<h2>' + esc(e.titulo || st.cred?.nomeTv || T.tvPadrao) + '</h2>' +
    (e.ep ? '<p>' + esc(e.ep) + '</p>' : '') +
    '</section>';
}

function renderCardSala(e) {
  const temSala = !!(e && e.salaId);
  if (!temSala && !st.salaUrl) return "";
  const membrosTxt = e && e.salaMax > 0 ? fmt(T.salaMembros, { a: e.salaMembros || 1, b: e.salaMax }) : "";
  const btnTxt = st.pedindoSala ? T.abrindoSala : T.entrarSala;
  return '<section class="room-card">' +
    '<span class="ey">' + esc(T.assistirJuntos) + '</span>' +
    '<h3>' + esc((e && e.titulo) || T.salaAberta) + '</h3>' +
    '<p>' + esc(membrosTxt || T.salaSub) + '</p>' +
    '<button class="primary" type="button" data-act="entrar-sala" ' + (st.pedindoSala ? "disabled" : "") + '>' + esc(btnTxt) + '</button>' +
    '</section>';
}

function renderBusca(s, e) {
  const foco = s.focoTeclado;
  const bloqueado = !!(foco && foco.celId && foco.celId !== st.cred?.celId);
  const nomeOutro = foco && foco.nome ? foco.nome : T.celPadrao;
  const chips = (Array.isArray(e.recentes) && e.recentes.length ? e.recentes : ["Severance", "Fallout", "Matrix"]).slice(0, 6);
  const pops = Array.isArray(e.populares) ? e.populares.slice(0, 3) : [];

  return '<div class="stack"><span class="ey">' + esc(s.nomeTv || T.tvPadrao) + '</span><h2>' + esc(T.buscarTitulo) + '</h2></div>' +
    '<label class="field">' + ic("search") +
    '<input id="query" type="search" aria-label="' + esc(T.buscarPlaceholder) + '" autocomplete="off" placeholder="' + esc(T.buscarPlaceholder) + '" value="' + esc(st.textoLocal) + '" ' + (bloqueado ? "disabled" : "") + '>' +
    '</label>' +
    (bloqueado
      ? '<div class="notice"><p>' + esc(fmt(T.outroDigitando, { n: nomeOutro })) + '</p><button type="button" data-act="assumir-foco">' + esc(T.assumirTeclado) + '</button></div>'
      : '<p>' + esc(T.buscarDica) + '</p>') +
    '<div class="stack"><h3>' + esc(T.buscasRapidas) + '</h3><div class="suggest">' +
    chips.map((c) => '<button type="button" data-quick="' + esc(c) + '" ' + (bloqueado ? "disabled" : "") + '>' + esc(c) + '</button>').join("") +
    '</div></div>' +
    (pops.length
      ? '<div class="stack"><span class="ey">' + esc(T.popularesNaTv) + '</span><div class="mini-posters">' +
        pops.map((p) => {
          const okImg = posterOk(p.poster);
          const capa = okImg
            ? '<span class="cover" style="background-image:url(&quot;' + esc(p.poster) + '&quot;)"></span>'
            : '<span class="cover">' + esc(p.titulo) + '</span>';
          return '<figure>' + capa + '<figcaption>' + esc(p.titulo) + '</figcaption></figure>';
        }).join("") +
        '</div></div>'
      : '') +
    renderCardSala(e);
}

function renderPlayer(e) {
  const dur = Math.max(0, Number(e.dur) || 0);
  const pos = Math.min(dur || Infinity, Math.max(0, Number(st.posLocal) || 0));
  const pct = dur > 0 ? Math.min(100, Math.round((100 * pos) / dur)) : 0;
  const legOpts = Array.isArray(e.legendas) && e.legendas.length ? e.legendas : [e.legenda || T.desligadas, T.desligadas].filter((v, i, a) => v && a.indexOf(v) === i);
  const audOpts = Array.isArray(e.audios) && e.audios.length ? e.audios : [e.audio || T.original, T.original].filter((v, i, a) => v && a.indexOf(v) === i);

  return renderHero(e) +
    '<div><div class="progress"><i id="progBar" style="width:' + pct + '%"></i></div>' +
    '<div class="row between time"><span id="progCur">' + fmtTempo(pos) + '</span><span>' + (dur > 0 ? fmtTempo(dur) : "--:--") + '</span></div></div>' +
    '<div class="transport">' +
    '<button type="button" data-cmd="seek_rel" data-delta="-10">' + esc(T.voltar10) + '</button>' +
    '<button type="button" class="primary" data-cmd="' + (e.tocando ? "pausa" : "play") + '">' + ic(e.tocando ? "pause" : "play") + ' ' + esc(e.tocando ? T.pausar : T.continuar) + '</button>' +
    '<button type="button" data-cmd="seek_rel" data-delta="10">' + esc(T.avancar10) + '</button>' +
    '</div>' +
    '<label class="line">' + esc(T.legendas) + '<select id="selLegenda">' +
    legOpts.map((o) => '<option value="' + esc(o) + '" ' + (o === e.legenda ? "selected" : "") + '>' + esc(o) + '</option>').join("") +
    '</select></label>' +
    '<label class="line">' + esc(T.audio) + '<select id="selAudio">' +
    audOpts.map((o) => '<option value="' + esc(o) + '" ' + (o === e.audio ? "selected" : "") + '>' + esc(o) + '</option>').join("") +
    '</select></label>' +
    renderCardSala(e);
}

function renderSerie(e) {
  return renderHero(e) +
    (e.trava ? '<div class="row"><b>' + ic("lock") + ' ' + esc(T.travaAtiva) + '</b></div>' : '') +
    '<div class="row">' +
    '<button type="button" class="primary" data-cmd="assistir">' + ic("play") + ' ' + esc(T.assistirNaTv) + '</button>' +
    '<button type="button" data-cmd="salvar">' + esc(e.salvo ? T.salvo : T.salvar) + '</button>' +
    '</div>' +
    renderCardSala(e);
}

function renderHome(s, e) {
  return '<div class="stack"><span class="ey">' + esc(s.nomeTv || T.tvPadrao) + '</span>' +
    '<h2>' + esc(T.homeTitulo) + '</h2>' +
    '<p>' + esc(T.homeSub) + '</p></div>' +
    '<div class="row"><button type="button" class="primary" data-cmd="abrir_busca">' + ic("search") + ' ' + esc(T.abrirBusca) + '</button></div>' +
    renderCardSala(e);
}

function renderRodapeAcoes() {
  let pushBloco = "";
  if (st.vapidPublica && st.snap && st.snap.status === "ativo") {
    if (st.pushEstado === "ok") {
      pushBloco = '<span class="push-note">' + esc(T.avisosAtivos) + '</span>';
    } else if (st.pushEstado === "denied") {
      pushBloco = '<span class="push-note">' + esc(T.avisosBloqueados) + '</span>';
    } else if (st.pushEstado === "ios_hint") {
      pushBloco = '<span class="push-note">' + esc(T.avisosIosDica) + '</span>';
    } else {
      pushBloco = '<div class="push-row"><button type="button" class="ghost" data-act="ativar-avisos" ' +
        (st.pushEstado === "busy" ? "disabled" : "") + '>' + ic("bell") + ' ' +
        esc(st.pushEstado === "busy" ? T.ativandoAvisos : T.ativarAvisos) + '</button>' +
        (st.pushEstado === "erro" ? '<span class="push-note">' + esc(T.avisosErro) + '</span>' : '') +
        '</div>';
    }
  }
  return '<div class="footer-actions">' +
    pushBloco +
    '<button type="button" class="danger" data-act="desconectar">' + esc(st.snap && st.snap.status === "pendente" ? T.cancelar : T.desconectarTv) + '</button>' +
    '</div>';
}

function render() {
  const app = $("app");
  if (!app) return;
  const old = document.activeElement;
  const oldAct = old?.dataset?.act;
  const oldId = old?.id;

  if (!st.cred) {
    app.innerHTML = '<header><div><b class="place">' + ic("tv") + ' ' + esc(T.tituloApp) + '</b></div></header>' +
      '<div class="phone-body">' + renderParear() + '</div>';
    if (oldId && $(oldId)) $(oldId).focus({ preventScroll: true });
    return;
  }

  if (st.codigoUrl && !st.substituirConfirmado) {
    app.innerHTML = '<header><div><b class="place">' + ic("tv") + ' ' + esc(st.cred.nomeTv || T.tvPadrao) + '</b></div></header>' +
      '<div class="phone-body">' + renderTrocaCodigo() + '</div>';
    return;
  }

  const s = st.snap || { status: "pendente", nomeTv: st.cred.nomeTv };
  const nomeTv = s.nomeTv || st.cred.nomeTv || T.tvPadrao;
  const info = statusCabecalho();
  const inicial = ((s.perfilNome || st.cred.nomeCel || "N").trim().slice(0, 1) || "N").toUpperCase();
  const restrito = s.status === "restrito" || s.status === "pausado_perfil";

  let banner = "";
  if (st.chamado && s.status === "ativo") {
    banner = '<div class="call-banner" role="status"><b>' + ic("bell") + ' ' + esc(T.tvChamando) + '</b>' +
      '<button type="button" data-act="fechar-chamado">' + esc(T.fecharAviso) + '</button></div>';
  }

  let corpo = "";
  if (st.wsStatus === "substituido") {
    corpo = renderGuarda("phone", T.outraAbaTitulo, T.outraAbaSub, '<button type="button" class="primary" data-act="reconectar">' + esc(T.reconectarAqui) + '</button>');
  } else if (s.status === "pendente") {
    corpo = '<div class="security pulse">' + ic("tv") + '</div>' +
      '<div class="stack"><h2>' + esc(T.confirmandoTitulo) + '</h2><p>' + esc(T.confirmandoSub) + '</p></div>';
  } else if (s.status === "restrito") {
    const telaR = s.tela || (s.estado && s.estado.tela) || "escolha";
    if (telaR === "pin") corpo = renderGuarda("lock", T.pinTitulo, T.pinSub);
    else if (telaR === "infantil") corpo = renderGuarda("lock", T.infantilTitulo, T.infantilSub);
    else corpo = renderGuarda("people", T.escolhaTitulo, T.escolhaSub);
  } else if (s.status === "pausado_perfil") {
    corpo = renderGuarda("lock", T.pausadoPerfilTitulo, T.pausadoPerfilSub);
  } else if (st.wsStatus === "offline" && !s.estado) {
    corpo = renderGuarda("wifi", T.offlineTitulo, T.offlineSub, '<button type="button" class="primary" data-act="reconectar">' + esc(T.tentarAgora) + '</button>');
  } else if (s.tvOnline === 0) {
    corpo = renderGuarda("tv", T.tvDesconectadaTitulo, T.tvDesconectadaSub);
  } else if (st.wsStatus === "offline") {
    corpo = renderGuarda("wifi", T.offlineTitulo, T.offlineSub, '<button type="button" class="primary" data-act="reconectar">' + esc(T.tentarAgora) + '</button>');
  } else {
    const e = s.estado || {};
    const tela = s.tela || e.tela || "home";
    if (tela === "busca") corpo = renderBusca(s, e);
    else if (tela === "player") corpo = renderPlayer(e);
    else if (tela === "serie") corpo = renderSerie(e);
    else if (tela === "sala") corpo = renderCardSala(e) || renderHome(s, e);
    else corpo = renderHome(s, e);
  }

  app.innerHTML =
    '<header><div><b class="place">' + ic("tv") + ' ' + esc(nomeTv) + '</b>' +
    '<span class="connection" id="connLine"><i class="dot ' + info.cls + '"></i>' + esc(info.txt) + '</span></div>' +
    (restrito ? '' : '<span class="avatar" title="' + esc(s.perfilNome || st.cred.nomeCel || "") + '">' + esc(inicial) + '</span>') +
    '</header>' +
    '<div class="phone-body">' + banner + corpo + renderRodapeAcoes() + '</div>';

  if (oldAct) document.querySelector('[data-act="' + CSS.escape(oldAct) + '"]')?.focus({ preventScroll: true });
  else if (oldId && $(oldId)) $(oldId).focus({ preventScroll: true });
}

document.addEventListener("input", (ev) => {
  if (ev.target.id === "codInput") {
    const d = ev.target.value.replace(/\\D/g, "").slice(0, 6);
    st.codigoForm = d.length > 3 ? d.slice(0, 3) + " " + d.slice(3) : d;
    ev.target.value = st.codigoForm;
    st.erroParear = "";
    return;
  }
  if (ev.target.id === "nomeInput") {
    st.nomeForm = ev.target.value.slice(0, 40);
    return;
  }
  if (ev.target.id === "query") {
    st.textoLocal = ev.target.value;
    clearTimeout(textoTimer);
    textoTimer = setTimeout(() => {
      if (st.snap && st.snap.status === "ativo") {
        enviarWs({ t: "texto", geracao: st.snap.geracao, q: st.textoLocal });
      }
    }, 55);
  }
});

document.addEventListener("submit", (ev) => {
  if (ev.target.id === "pairForm") {
    ev.preventDefault();
    resgatarCodigo();
  }
});

document.addEventListener("change", (ev) => {
  if (!st.snap || st.snap.status !== "ativo") return;
  if (ev.target.id === "selLegenda") {
    enviarWs({ t: "cmd", geracao: st.snap.geracao, op: "legenda", valor: ev.target.value });
  } else if (ev.target.id === "selAudio") {
    enviarWs({ t: "cmd", geracao: st.snap.geracao, op: "audio", valor: ev.target.value });
  }
});

document.addEventListener("click", (ev) => {
  const b = ev.target.closest("button");
  if (!b || b.disabled) return;
  const act = b.dataset.act;
  if (act === "desconectar") { desconectarLocal(""); return; }
  if (act === "ativar-avisos") { ativarAvisos(); return; }
  if (act === "fechar-chamado") { st.chamado = null; render(); return; }
  if (act === "usar-novo-codigo") { desconectarLocal(""); st.codigoForm = CODIGO_URL.slice(0, 3) + " " + CODIGO_URL.slice(3); render(); return; }
  if (act === "manter-tv") {
    st.codigoUrl = "";
    st.substituirConfirmado = true;
    render();
    renovarSessao().then((ok) => {
      if (ok) {
        conectarWs();
        detectarPush();
        agendarPollPendente();
      } else if (st.cred) {
        agendarReconexao();
      }
    });
    return;
  }
  if (act === "reconectar") {
    st.tentativa = 0;
    renovarSessao().then((ok) => { if (ok) conectarWs(); });
    return;
  }
  if (!st.snap || st.snap.status !== "ativo") return;
  if (act === "assumir-foco") {
    enviarWs({ t: "assumir_foco", geracao: st.snap.geracao });
    return;
  }
  if (act === "entrar-sala") {
    if (st.salaUrl) { location.href = st.salaUrl; return; }
    const e = st.snap.estado || {};
    if (e.salaId) {
      st.pedindoSala = true;
      enviarWs({ t: "cmd", geracao: st.snap.geracao, op: "pedir_sala", salaId: e.salaId });
      render();
    }
    return;
  }
  if (b.dataset.quick !== undefined) {
    const q = b.dataset.quick;
    st.textoLocal = q;
    const inp = $("query");
    if (inp) inp.value = q;
    enviarWs({ t: "texto", geracao: st.snap.geracao, q });
    return;
  }
  if (b.dataset.cmd) {
    const op = b.dataset.cmd;
    const msg = { t: "cmd", geracao: st.snap.geracao, op };
    if (op === "seek_rel") msg.delta = Number(b.dataset.delta) || 0;
    if ((op === "assistir" || op === "salvar") && st.snap.estado?.imdb) msg.imdb = st.snap.estado.imdb;
    enviarWs(msg);
  }
});

document.addEventListener("visibilitychange", () => {
  if (!st.cred) return;
  if (ws && ws.readyState === 1) {
    enviarWs({ t: "visivel", v: document.visibilityState === "visible" ? 1 : 0 });
  } else if (document.visibilityState === "visible" && st.wsStatus === "offline") {
    renovarSessao().then((ok) => { if (ok) conectarWs(); });
  }
});

// Interpola localmente a barra de progresso enquanto o video toca, sem ticks WS.
setInterval(() => {
  if (!st.snap || st.snap.status !== "ativo" || !st.snap.estado) return;
  const e = st.snap.estado;
  if ((st.snap.tela || e.tela) !== "player" || !e.tocando) return;
  const dur = Number(e.dur) || 0;
  const decorrido = (Date.now() - st.posBaseEm) / 1000;
  st.posLocal = Math.min(dur || Infinity, Math.max(0, (Number(e.pos) || 0) + decorrido));
  const bar = $("progBar");
  const cur = $("progCur");
  if (bar && dur > 0) bar.style.width = Math.min(100, Math.round((100 * st.posLocal) / dur)) + "%";
  if (cur) cur.textContent = fmtTempo(st.posLocal);
}, 1000);

// Mantem socket vivo com ping automatico de custo zero no servidor.
setInterval(() => {
  if (ws && ws.readyState === 1) ws.send('{"t":"ping"}');
}, 30000);

(async function iniciar() {
  render();
  if (st.cred && (!st.codigoUrl || st.substituirConfirmado)) {
    const ok = await renovarSessao();
    if (ok) {
      conectarWs();
      detectarPush();
      agendarPollPendente();
    } else if (st.cred) {
      agendarReconexao();
    }
  }
})();
</script>
</body>
</html>`;
}

const SEM_CACHE = { "cache-control": "no-store" };
export const REC_PADRAO = "https://nuvio-recomendacoes.henriquef29.workers.dev";

export function normalizarApi(bruto, apenasLocal) {
  if (typeof bruto !== "string" || !bruto) return "";
  let u;
  try { u = new URL(bruto.trim()); } catch { return ""; }
  if (u.username || u.password || u.search || u.hash) return "";
  if (u.pathname && u.pathname !== "/") return "";
  const local = u.hostname === "localhost" || u.hostname === "127.0.0.1" || u.hostname === "[::1]";
  if (apenasLocal) {
    if (!local || (u.protocol !== "http:" && u.protocol !== "https:")) return "";
  } else {
    if (u.protocol !== "https:" && !(u.protocol === "http:" && local)) return "";
  }
  return u.origin;
}

export function respostaCompanion(req, url, env = {}) {
  const rota = url.pathname;
  if (req.method !== "GET") return null;

  if (rota === "/c/manifest.webmanifest") {
    return new Response(manifestCompanion(), {
      headers: {
        "content-type": "application/manifest+json; charset=utf-8",
        "cache-control": "public, max-age=3600",
        "x-content-type-options": "nosniff",
      },
    });
  }

  if (rota === "/c/sw.js") {
    return new Response(swCompanion(), {
      headers: {
        "content-type": "application/javascript; charset=utf-8",
        ...SEM_CACHE,
        "service-worker-allowed": "/c",
        "x-content-type-options": "nosniff",
      },
    });
  }

  const comp = rota.match(/^\/c(?:\/([0-9]{6}|[0-9]{3}-[0-9]{3}))?\/?$/);
  if (!comp) return null;

  const apiDefault = normalizarApi(env.REC_URL, false) || REC_PADRAO;
  const apiOverride = normalizarApi(url.searchParams.get("api"), true);
  const apiBase = apiOverride || apiDefault;
  const connectSrc = ["'self'", "wss:", "ws:", apiDefault];
  if (apiOverride && apiOverride !== apiDefault) connectSrc.push(apiOverride);
  const codigo = comp[1] ? comp[1].replace("-", "") : "";
  return new Response(paginaCompanion({ codigo, apiBase }), {
    headers: {
      "content-type": "text/html; charset=utf-8",
      ...SEM_CACHE,
      "referrer-policy": "no-referrer",
      "content-security-policy":
        "default-src 'none'; script-src 'self' 'unsafe-inline'; style-src 'unsafe-inline'; " +
        `connect-src ${connectSrc.join(" ")}; img-src https: data:; manifest-src 'self'; worker-src 'self'; ` +
        "base-uri 'none'; form-action 'none'; frame-ancestors 'none'",
      "x-content-type-options": "nosniff",
    },
  });
}
