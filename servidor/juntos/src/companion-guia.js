// Fluxo 12 — do primeiro QR até o controle, sem pedir acesso antes do toque.
export const JS_GUIA = String.raw`
// O guia guarda somente as dicas já mostradas neste aparelho. Nenhum perfil,
// filme, código ou dado da sessão vai para o histórico de apresentação.
const N_GUIA_CHAVE = "nuvio_guia_21";
const nGuia = { entrada: "", dica: "", pagina: "", visto: {}, manual: false };
try { nGuia.visto = JSON.parse(localStorage.getItem(N_GUIA_CHAVE) || "{}") || {}; } catch {}
function nMarcar(k) {
  nGuia.visto[k] = true;
  try { localStorage.setItem(N_GUIA_CHAVE, JSON.stringify(nGuia.visto)); } catch {}
}
const G = {
  oi: nLocal("Seu celular vira o controle da TV", "Your phone is your TV remote", "Tu teléfono es el control de la TV"),
  oiSub: nLocal("Pause, digite para buscar e vote com quem está no sofá.", "Pause, type to search and vote with everyone on the couch.", "Pausa, escribe para buscar y vota con quienes están en el sofá."),
  conectar: nLocal("Conectar à TV", "Connect to TV", "Conectar a la TV"),
  grupo: nLocal("Só quero votar em grupo", "Just join a vote", "Solo quiero votar en grupo"),
  menu: nLocal("Perfil e Stats", "Profile and Stats", "Perfil y estadísticas"),
  celulares: nLocal("Celulares", "Phones", "Teléfonos"),
  onde: nLocal("Abra Celulares na TV", "Open Phones on TV", "Abre Teléfonos en la TV"),
  ondeSub: nLocal("Com o controle da TV, siga estes passos.", "Follow these steps using your TV remote.", "Sigue estos pasos con el control de la TV."),
  digitar: nLocal("Digitar os seis números", "Enter the six digits", "Escribir los seis números"),
  codigo: nLocal("Digite os seis números", "Enter the six digits", "Escribe los seis números"),
  codigoSub: nLocal("Eles aparecem na TV, junto do QR.", "They’re next to the QR code on TV.", "Aparecen en la TV, junto al QR."),
  camera: nLocal("Tentar a câmera de novo", "Try the camera again", "Volver a probar la cámara"),
  mirar: nLocal("Aponte para o QR da TV", "Point at the QR code on TV", "Apunta al QR de la TV"),
  depois: nLocal("Depois, confirme com o controle.", "Then confirm with the remote.", "Después, confirma con el control."),
  aceite: nLocal("Agora responda na TV", "Now respond on TV", "Ahora responde en la TV"),
  aceiteSub: nLocal("Escolha Permitir com o controle. A conexão só começa depois disso.", "Choose Allow with the remote. The connection starts only after you confirm.", "Elige Permitir con el control. La conexión solo empieza cuando confirmas."),
  permitir: nLocal("Permitir", "Allow", "Permitir"),
  prazo: nLocal("Tempo para responder na TV", "Time to respond on TV", "Tiempo para responder en la TV"),
  nova: nLocal("Conectar à nova TV", "Connect to the new TV", "Conectar a la nueva TV"),
  novaSub: nLocal("A TV atual continua salva depois de adicionar a nova.", "Your current TV stays saved after you add the new one.", "Tu TV actual seguirá guardada después de añadir la nueva."),
  atual: nLocal("Conectada agora", "Connected now", "Conectada ahora"),
  lido: nLocal("Código da nova TV", "New TV code", "Código de la nueva TV"),
  ajuda: nLocal("Como usar", "How to use", "Cómo se usa"),
  rever: nLocal("Rever o guia da primeira vez", "Replay the welcome guide", "Volver a ver la guía"),
  olhar: nLocal("Toque e olhe para a TV", "Tap and look at the TV", "Toca y mira la TV"),
  olharSub: nLocal("A busca abre lá na mesma hora.", "Search will open on the TV.", "La búsqueda se abre allí al instante."),
  escrever: nLocal("Escreva aqui, aparece lá", "Type here, see it there", "Escribe aquí y aparece allí"),
  escreverSub: nLocal("Experimente buscar um filme ou uma série.", "Try looking up a movie or series.", "Prueba a buscar una película o serie."),
  arrastar: nLocal("Arraste para escolher a cena", "Drag to pick a scene", "Arrastra para elegir la escena"),
  arrastarSub: nLocal("A TV só muda quando você solta.", "Playback moves only when you let go.", "La TV cambia de escena cuando sueltas."),
  uma: nLocal("Aparece uma vez", "Shown once", "Solo una vez"),
  pular: nLocal("Pular guia", "Skip guide", "Saltar guía"),
  pronto: nLocal("Você já sabe o principal", "You know the basics", "Ya sabes lo esencial"),
  sub: nLocal("O resto está nas abas.", "The rest is in the tabs.", "El resto está en las pestañas."),
  fim: nLocal("Começar a usar", "Get started", "Empezar"),
  entendi: nLocal("Entendi", "Got it", "Entendido"),
  avisos: nLocal("Ativar notificações?", "Enable notifications?", "¿Activar notificaciones?"),
  avisosSub: nLocal("Com os avisos, um toque abre a tela certa no celular.", "With notifications, one tap opens the right screen on your phone.", "Con los avisos, un toque abre la pantalla correcta en tu teléfono."),
  porExemplo: nLocal("Uma busca ou um convite para assistir junto", "A search or an invitation to watch together", "Una búsqueda o una invitación para ver algo juntos"),
};
function nVoltaTopo(at, rot = N.voltar) {
  return '<div class="voltaTopo">' + nTecla("caret-left", rot, at, "pq") + '</div>';
}
function nCena(rotulo = T.tvPadrao) {
  return '<div class="apresenta" aria-hidden="true"><div class="paisagem"><b>Nuvio</b></div>' +
    '<div class="miniFone"><div><i></i>' + esc(rotulo) + '</div><span></span><em></em><strong>' +
    ph("arrow-counter-clockwise") + '<b>' + ph("pause", 1) + '</b>' + ph("arrow-clockwise") + '</strong></div></div>';
}
function nPrimeira() {
  if (nConta && !st.pareando && !st.codigoForm && !st.erroParear && !["onde", "codigo"].includes(nGuia.entrada))
    return nInicioConta();
  if (st.pareando || st.erroParear || st.codigoForm || nGuia.entrada === "codigo" ||
    (!nGuia.entrada && nGuia.visto.abriu)) return nVerParear();
  if (nGuia.entrada === "onde") {
    const passo = (i, texto, sub) => '<div class="li"><span class="ordem">' + i + '</span><div><b>' + esc(texto) + '</b><small>' + esc(sub) + '</small></div></div>';
    return { k: "onde", esq: nVoltaTopo(nFaz("guia", "oi")) +
      '<div class="menuGuia" aria-hidden="true"><b>' + esc(G.menu) + '</b><i></i><div>' + ph("device-mobile") + esc(G.celulares) + ph("caret-right") + '</div><i></i></div>' +
      nCh(G.onde, G.ondeSub), html: nBl(
        passo(1, G.menu, nLocal("No menu da TV", "In the TV menu", "En el menú de la TV")),
        passo(2, G.celulares, nLocal("A lista de aparelhos conectados", "Your connected devices", "Tus dispositivos conectados")),
        passo(3, nLocal("Conectar celular", "Connect phone", "Conectar teléfono"), nLocal("Aparecem um QR e seis números", "A QR code and six digits appear", "Aparecen un QR y seis números"))) +
      nFim(nBot(N.lerQr, nFaz("qr"), "pri", "qr-code"), nBot(G.digitar, nFaz("guia", "codigo"), "", "keyboard")) };
  }
  return { k: "boas-vindas", esq: nCena() + nCh(G.oi, G.oiSub), html:
    nFim(nBotaoEntrar(true), nBot(G.conectar, nFaz("guia", "onde"), NUVIO_PUBLICA ? "" : "pri", "television-simple"),
      nBot(G.grupo, nAct("tab-grupo"))) };
}
function nTrocar() {
  const nome = st.cred.nomeTv || T.tvPadrao;
  return { k: "trocar", semAbas: true, esq: nCh(T.substituirTitle, G.novaSub), html:
    nBl(nLin("television-simple", nome, G.atual)) + '<div class="trocar-seta" aria-hidden="true">' + ph("caret-right") + '</div>' +
    nBl(nLin("qr-code", fmtCod(st.codigoUrl), G.lido)) + nErro(st.erroParear) +
    nFim(st.erroParear ? nBot(G.digitar, nFaz("qrManual"), "pri", "keyboard") :
      nBot(st.pareando ? T.confirmandoTitulo : G.nova, nAct("usar-novo-codigo") + (st.pareando ? " disabled" : ""), "pri"),
      st.erroParear ? nBot(N.lerQr, nFaz("qr"), "", "qr-code") : "",
      nBot(T.voltarTvAtual, nAct("manter-tv")), st.erroParear ? "" : nBot(T.desconectarTv, nFaz("removerTv", st.cred.tvId), "per", "sign-out")) };
}
function nPendente(s) {
  const tela = nTvLisa("pendente", '<div class="painel"><b>' + esc(N.perg) + '</b><small>' +
    esc(st.cred.nomeCel || st.nomeForm) + '</small><div><span class="on">' + esc(T.agoraNao) + '</span><span>' +
    esc(G.permitir) + '</span></div></div>');
  const prazo = s.expira || st.cred.expira;
  const tempo = prazo ? '<div class="tempoPar"><b id="restaPar" role="timer"></b><progress id="barraPar" max="300"></progress><small>' +
    esc(G.prazo) + '</small></div>' : "";
  const titulo = tvAnterior ? fmt(nLocal("Responda na {n}", "Confirm on {n}", "Confirma en {n}"), { n: st.cred.nomeTv || T.tvPadrao }) : G.aceite;
  const espera = nLocal("Continua conectada até você confirmar na nova TV.", "Still connected until you confirm on the new TV.", "Sigue conectada hasta que confirmes en la otra TV.");
  return nGuarda("pendente", "television-simple", titulo, G.aceiteSub, tempo +
    (tvAnterior ? nBl(nLin("television-simple", tvAnterior.nomeTv || T.tvPadrao, espera)) : "") +
    (st.wsStatus === "offline" ? nErro(T.offlineTitulo) + nBot(T.tentarAgora, nAct("reconectar")) : "") +
    nFim(nBot(T.cancelar, nAct("desconectar"))), tela);
}
function nTempoPar() {
  const prazo = st.snap?.expira || st.cred?.expira, resto = $("restaPar");
  if (!resto || !prazo) return;
  const s = Math.min(300, Math.max(0, Math.ceil(prazo - Date.now() / 1000)));
  resto.textContent = Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0");
  $("barraPar").value = s;
}
setInterval(nTempoPar, 1000);

// A escolha vale para esta instalacao, mesmo que o guia seja repetido ou a
// pessoa mude de TV. Nenhum pedido do sistema acontece durante a abertura.
const N_AVISOS_INICIO = "nuvio_avisos_inicio_v1";
let nAvisosInicio = "";
try { nAvisosInicio = localStorage.getItem(N_AVISOS_INICIO) || ""; } catch {}
function nGuardarAvisosInicio(escolha) {
  nAvisosInicio = escolha;
  try { localStorage.setItem(N_AVISOS_INICIO, escolha); } catch {}
}
function nPerguntarAvisos() {
  if ((nAvisosInicio && !(nAvisosInicio === "instalar" && instalado())) ||
      st.chamado || st.instalar || st.pareando || st.codigoUrl || st.codigoForm || st.erroParear ||
      nFolha || nPag || st.tab !== "controle" || nEstado().campoId || nGuia.entrada || nGuia.manual) return false;
  if (st.cred && (!nAtivo() || !st.vapidPublica || st.ajAvisos || nSub !== "agora" ||
      ["busy", "ok", "denied"].includes(st.pushEstado))) return false;
  if (typeof Notification !== "undefined" && Notification.permission !== "default") return false;
  return EH_IOS && !instalado() || pushSuportado();
}
function nOfertaAvisos() {
  const precisa = EH_IOS && !instalado();
  const ativar = nLocal("Ativar notificações", "Enable notifications", "Activar notificaciones");
  const aviso = nLocal("No iPhone, adicione o Companion à Tela de Início e abra pelo ícone para ativar as notificações.",
    "On iPhone, add Companion to your Home Screen and open it from there to enable notifications.",
    "En el iPhone, añade Companion a la pantalla de inicio y ábrelo desde el icono para activar las notificaciones.");
  return { k: "boas-noticias", semAbas: true, esq: (!st.cred ? nCena() : "") + nCh(G.avisos, G.avisosSub),
    html: nBl(nLin("bell-ringing", T.avTitulo, G.porExemplo)) + (precisa ? '<small>' + esc(aviso) + '</small>' : "") +
    nFim(nBot(precisa ? T.instalarApp : ativar, nFaz("guia", "ativar"), "pri", precisa ? "export" : "bell"),
      nBot(T.agoraNao, nFaz("guia", "fechar"))) };
}
async function nAtivarPrimeirosAvisos() {
  if (EH_IOS && !instalado()) {
    nGuardarAvisosInicio("instalar"); st.instalar = true;
    return;
  }
  if (nAtivo() && st.vapidPublica) return ativarAvisos();
  // Ainda sem pareamento: solicitar no toque e aguardar a chave da primeira
  // TV aprovada. O navegador nao deve pedir permissao novamente ao vincular.
  if (!pushSuportado()) return;
  try {
    const permissao = await Notification.requestPermission();
    if (permissao === "granted") {
      nGuardarAvisosInicio("aguardaTV");
      if (nAtivo() && st.vapidPublica) nCompletarPrimeirosAvisos();
    }
  } catch { dizer(T.avisosErro); }
}
function nCompletarPrimeirosAvisos() {
  if (nAvisosInicio !== "aguardaTV" || !nAtivo() || !st.vapidPublica ||
      !pushSuportado() || Notification.permission !== "granted") return false;
  nGuardarAvisosInicio("aceitou");
  ativarAvisos();
  return true;
}
function nGuiaPendente() {
  return !!(nGuia.pagina || nGuia.dica || (!nGuia.visto.fim && (!nGuia.visto.olhar || !nGuia.visto.escrever)));
}
function nGuiaVisivel() {
  return nAtivo() && st.snap.tvOnline !== 0 && st.wsStatus === "online" && !st.chamado && !nFolha && !nPag &&
    !st.instalar && !st.ajAvisos && !st.codigoUrl && !nEstado().campoId && st.tab === "controle";
}
function nAcompanharGuia() {
  const t = nTelaTv(), e = nEstado();
  if (!nGuiaVisivel()) {
    nGuia.dica = "";
    if (!nAtivo() || st.tab !== "controle" || st.chamado || st.codigoUrl) nGuia.pagina = "";
    return;
  }
  if (nGuia.pagina && (nGuia.origem !== t || nSub !== "agora")) nGuia.pagina = "";
  if (nGuia.pagina) return;
  const inicio = t === "home" && nSub === "agora";
  const busca = t === "busca" && nSub === "buscar" && (!st.snap.focoTeclado?.celId || st.snap.focoTeclado.celId === st.cred.celId);
  const toca = t === "player" && nSub === "agora" && e.dur > 0;
  const dica = inicio ? "olhar" : busca && nGuia.visto.olhar ? "escrever" : toca ? "arrastar" : "";
  if (nGuia.dica !== dica) nGuia.dica = "";
  if (!dica || nGuia.visto[dica] || (dica !== "arrastar" && nGuia.visto.fim)) return;
  nGuia.dica = dica;
  nMarcar(dica);
}
function nDica(k) {
  if (nGuia.dica !== k) return "";
  const abrir = k === "olhar", barra = k === "arrastar", i = abrir ? 1 : 2;
  const rotulo = barra ? G.uma : fmt(N.de, { a: i, b: 2 });
  return '<aside class="balaoGuia" role="status"><strong>' + esc(G[k]) + '</strong><p>' +
    esc(k === "escrever" && nReconhecedor() && nPodeOuvir() ? nLocal("Você também pode tocar no microfone e dizer o título.", "You can also tap the microphone and say the title.", "También puedes tocar el micrófono y decir el título.") : G[k + "Sub"]) + '</p><div><span>' + esc(rotulo) + '</span><button ' +
    nFaz("guia", abrir ? "pular" : barra ? "vi" : "pronto") + '>' + esc(abrir ? G.pular : G.entendi) + '</button></div></aside>';
}
function nVerGuia() {
  if (!nGuiaVisivel()) return null;
  if (nGuia.pagina === "pronto") {
    const rotulos = [
      nLocal("Pausar, pular, legendas e áudio", "Pause, skip, subtitles and audio", "Pausa, saltos, subtítulos y audio"),
      nLocal("Digitar, falar ou colar um link", "Type, speak or paste a link", "Escribe, habla o pega un enlace"),
      nLocal("Votar em grupo e entrar em salas", "Vote and join rooms", "Vota en grupo y entra en salas"),
      nLocal("Nota e resenha do que você viu", "Rate and review what you watched", "Puntúa y reseña lo que viste"),
      nLocal("Canais, fontes, avisos e ajuda", "Channels, sources, notifications and help", "Canales, fuentes, avisos y ayuda"),
    ];
    return { k: "aprendi", semAbas: true, esq: nCh(G.pronto, G.sub), html:
      nBl(...N_ABAS.map(([id, icone], i) => nLin(icone, N[id], rotulos[i], nFaz("atalhoGuia", id)))) +
      '<small>' + esc(nLocal("Para rever este guia, abra TV e toque em Como usar.", "To replay this guide, open TV and tap How to use.", "Para repetir la guía, abre TV y toca Cómo se usa.")) + '</small>' +
      nFim(nBot(G.fim, nFaz("guia", "fim"), "pri")) };
  }
  return null;
}
function nFimGuia() {
  nGuia.dica = ""; nGuia.pagina = "";
  nMarcar("olhar"); nMarcar("escrever"); nMarcar("fim");
}
function nAvancar(p) {
  if (p === "oi" || p === "onde" || p === "codigo") {
    st.erroParear = ""; st.codigoForm = ""; nGuia.entrada = p;
    if (p === "onde" || p === "codigo") nMarcar("abriu");
  } else if (p === "rever") {
    nIr("agora");
    nGuia.dica = ""; nGuia.manual = true;
    nGuia.visto = { abriu: true };
    if (nTelaTv() !== "home" && nTelaTv() !== "busca") { nGuia.origem = nTelaTv(); nGuia.pagina = "pronto"; }
    if (nTelaTv() === "busca") { nMarcar("olhar"); nSub = "buscar"; }
  } else if (p === "vi") nGuia.dica = "";
  else if (p === "pular") { nFimGuia(); instalarVisto = true; }
  else if (p === "pronto") {
    nGuia.dica = ""; nGuia.pagina = "pronto"; nGuia.origem = nTelaTv(); nSub = "agora";
  } else if (p === "fim") {
    nFimGuia();
    nGuia.manual = false;
  } else if (p === "ativar" || p === "fechar") {
    nGuia.pagina = ""; instalarVisto = true;
    nGuardarAvisosInicio(p === "ativar" ? "aceitou" : "adiou");
    if (p === "ativar") nAtivarPrimeirosAvisos();
  }
  render();
  if (p === "codigo") $("codInput")?.focus();
}
function nInstalacao() {
  const direto = !DENTRO_DE_APP && !EH_IOS && !!conviteInstalar;
  const menu = nLocal("Abra o menu do navegador", "Open your browser menu", "Abre el menú del navegador");
  const alternativa = nLocal("Procure Instalar ou Adicionar à tela inicial", "Look for Install or Add to Home Screen", "Busca Instalar o Añadir a pantalla de inicio");
  const manual = DENTRO_DE_APP || direto ? [] : EH_IOS ? T.instIos : EH_ANDROID ? T.instAndroid : [menu, alternativa];
  const ics = EH_IOS ? ["export", "plus-square", "check-circle"] : ["dots-three-vertical", "device-mobile"];
  const rotulo = DENTRO_DE_APP ? T.instDentroTitulo : direto ? nLocal("Instale o Nuvio", "Install Nuvio", "Instala Nuvio") : T.instTitulo;
  const sub = DENTRO_DE_APP ? (EH_IOS ? nLocal("Copie o link e abra no Safari.", "Copy the link and open it in Safari.", "Copia el enlace y ábrelo en Safari.") :
    EH_ANDROID ? nLocal("Copie o link e abra no Chrome.", "Copy the link and open it in Chrome.", "Copia el enlace y ábrelo en Chrome.") : T.instDentroSub) :
    nLocal("Depois, abra pelo ícone para voltar à sua TV.", "Then tap the icon to get back to your TV.", "Después, toca el icono para volver a tu TV.");
  const opcoes = EH_IOS ? [
    nLocal("Se precisar, abra o menu •••", "Open ••• if needed", "Abre ••• si hace falta"),
    nLocal("Se não aparecer, toque em Ver mais", "Scroll down if needed", "Si no aparece, toca Ver más"),
    nLocal("Mantenha Abrir como App ativado", "Keep Open as Web App on", "Deja activado Abrir como app web"),
  ] : [];
  const botoes = DENTRO_DE_APP ? nBot(T.instCopiar, nAct("instalar-copiar"), "pri", "copy") :
    direto ? nBot(T.instBtn, nAct("instalar-ja"), "pri", "download-simple") : "";
  return nFolhaHtml("instalar", rotulo, '<div class="casa" aria-hidden="true"><i></i><i></i><span><img src="/c/icone-192.png" alt=""></span><i></i></div>' +
    '<div class="ch meio"><h2>' + esc(rotulo) + '</h2><p>' + esc(sub) + '</p></div>' +
    (manual.length ? '<ol class="inst">' + manual.map((p, i) => '<li style="--passo:' + i + '">' + ph(ics[i]) +
      '<div><b>' + esc(i === 0 && EH_IOS ? nLocal("Toque em Compartilhar", "Tap Share", "Toca Compartir") : p) +
      '</b>' + (opcoes[i] ? '<small>' + esc(opcoes[i]) + '</small>' : "") + '</div></li>').join("") + '</ol>' : "") +
    nFim(botoes, nBot(manual.length ? G.entendi : T.agoraNao, nAct("instalar-fechar"), manual.length ? "pri" : "")));
}
`;
