// Recursos do aparelho. Roda no mesmo script da interface, depois de JS_FUNCOES.
export const JS_CELULAR = String.raw`
const CEL_TEXTOS = {
  pt: { acesa: "Manter a tela acesa", quando: "Durante o controle e a votação", voz: "Buscar por voz", ouvindo: "Ouvindo…", parar: "Cancelar escuta",
    semMic: "Microfone bloqueado. Libere o acesso no navegador ou use o teclado.", semFala: "Não entendi. Tente falar de novo ou use o teclado.",
    link: "Colar link de filme", filme: "Enviar filme para a TV", entrada: "Link ou título", semTitulo: "Não encontrei o título nesse link. Digite o nome do filme.",
    destino: "Enviar para {tv}", perfil: "Perfil {nome}", sites: "IMDb, Letterboxd ou TMDB" },
  en: { acesa: "Keep screen awake", quando: "While controlling the TV or voting", voz: "Search by voice", ouvindo: "Listening…", parar: "Stop listening",
    semMic: "Microphone blocked. Allow access in your browser or use the keyboard.", semFala: "I didn’t catch that. Try again or use the keyboard.",
    link: "Paste movie link", filme: "Send movie to TV", entrada: "Link or title", semTitulo: "No title found in that link. Type the movie name.",
    destino: "Send to {tv}", perfil: "Profile {nome}", sites: "IMDb, Letterboxd or TMDB" },
  es: { acesa: "Mantener la pantalla activa", quando: "Al controlar la TV o votar", voz: "Buscar por voz", ouvindo: "Escuchando…", parar: "Dejar de escuchar",
    semMic: "Micrófono bloqueado. Permite el acceso en el navegador o usa el teclado.", semFala: "No te entendí. Inténtalo de nuevo o usa el teclado.",
    link: "Pegar enlace de película", filme: "Enviar película a la TV", entrada: "Enlace o título", semTitulo: "No encontré el título en ese enlace. Escribe el nombre de la película.",
    destino: "Enviar a {tv}", perfil: "Perfil {nome}", sites: "IMDb, Letterboxd o TMDB" },
};
const C = CEL_TEXTOS[lang] || CEL_TEXTOS.en;
const nOnline = () => nAtivo() && st.wsStatus === "online" && st.snap.tvOnline !== 0 && !!st.snap.estado && !st.snap.estado.campoId;
const nOutro = () => st.snap?.focoTeclado?.celId && st.snap.focoTeclado.celId !== st.cred?.celId;

// No Safari a primeira tentativa pode preceder a interacao exigida pelo sistema.
const CHAVE_ACESA = "nuvio_tela_acesa_v1";
let nAcesa = true, nTrava = null;
try { nAcesa = localStorage.getItem(CHAVE_ACESA) !== "0"; } catch {}
function nOpcaoTela() {
  if (!navigator.wakeLock?.request) return "";
  return '<label class="li">' + ph("device-mobile") + '<div><b>' + esc(C.acesa) + '</b><small>' + esc(C.quando) + '</small></div><input type="checkbox" class="sw" id="nAcesa"' + (nAcesa ? " checked" : "") + '></label>';
}
function nSoltarTela() {
  const anterior = nTrava;
  nTrava = null;
  anterior?.tela?.release().catch(() => {});
}
async function nManterTela(k, aposToque = false) {
  const controle = nOnline() && (k === "player" || k === "inicio" || k.startsWith("titulo-") || k === "buscar" || k === "buscar-fora");
  const votando = st.grupo.wsStatus === "online" && ["votar", "votei", "empate"].includes(k);
  if (!nAcesa || document.visibilityState !== "visible" || !navigator.wakeLock?.request || !(controle || votando)) return nSoltarTela();
  if (nTrava) return;
  const pedido = nTrava = {};
  const semToque = !aposToque && !navigator.userActivation?.hasBeenActive;
  try {
    const tela = await navigator.wakeLock.request("screen");
    if (nTrava !== pedido) { await tela.release(); return; }
    pedido.tela = tela;
    tela.addEventListener("release", () => { pedido.tela = null; });
  } catch (e) {
    if (semToque && e.name === "NotAllowedError") pedido.tentar = k;
  }
}
function nTentarTela(ev) {
  if (!ev.isTrusted || !nTrava?.tentar) return;
  const k = nTrava.tentar;
  nTrava = null;
  nManterTela(k, true);
}
document.addEventListener("click", nTentarTela, true);
document.addEventListener("keydown", nTentarTela, true);

// Apenas o resultado final da busca pode ir para a TV, nunca o audio.
const nReconhecedor = () => window.SpeechRecognition || window.webkitSpeechRecognition;
let nVoz = null, nTelaVoz = "", nErroVoz = "";
function nVozParar() {
  const mic = nVoz;
  nVoz = null;
  try { mic?.abort(); } catch {}
}
function nPodeOuvir() {
  return document.visibilityState === "visible" && nOnline() && !nOutro() && nAba() === "buscar" && !nFolha && !st.chamado && !st.instalar && !st.ajAvisos;
}
function nVozIniciar() {
  nErroVoz = "";
  if (nVoz) { nVozParar(); render(); return; }
  if (!nReconhecedor() || !nPodeOuvir()) return;
  let mic;
  const falhou = (negado) => { nVozParar(); nErroVoz = negado ? C.semMic : C.semFala; render(); };
  try {
    const Reconhecedor = nReconhecedor();
    mic = nVoz = new Reconhecedor();
    mic.lang = navigator.language || document.documentElement.lang;
    mic.continuous = mic.interimResults = false;
    nTelaVoz = nTelaTv();
    mic.onresult = (ev) => {
      if (nVoz !== mic || !nPodeOuvir() || nTelaTv() !== nTelaVoz) return;
      const resultado = ev.results[ev.resultIndex || 0];
      if (!resultado?.isFinal) return;
      const q = nTituloBusca(resultado[0]?.transcript);
      if (!q) return falhou(false);
      nVozParar();
      if (nTelaVoz === "busca") nBuscarTexto(q);
      else nMostrarFilme({ titulo: q, imdb: "" });
      render();
    };
    mic.onerror = (ev) => { if (nVoz === mic) falhou(["not-allowed", "service-not-allowed", "audio-capture"].includes(ev.error)); };
    mic.onend = () => { if (nVoz === mic) falhou(false); };
    mic.start();
    render();
  } catch (e) { falhou(e.name === "NotAllowedError"); }
}
function nMicrofone(compacto) {
  if (!nReconhecedor() || !nOnline() || nOutro()) return "";
  const icone = '<svg width="22" height="22" aria-hidden="true" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round"><rect x="8" y="2" width="8" height="13" rx="4"/><path d="M5 11a7 7 0 0 0 14 0M12 18v4M9 22h6"/></svg>';
  const rot = nVoz ? C.parar : C.voz;
  return '<button class="' + (compacto ? 'r pq' : 'b') + ' microfone" ' + nFaz("voz") + ' aria-pressed="' + !!nVoz + '" aria-label="' + esc(rot) + '">' + (nVoz ? ph("x") : icone) + (compacto ? "" : esc(rot)) + '</button>';
}
const nSituacaoVoz = () => '<small class="escuta" role="status">' + (nVoz ? '<i></i>' + esc(C.ouvindo) : esc(nErroVoz)) + '</small>';
function nBuscarTexto(q) {
  if (!nOnline() || nOutro()) return false;
  clearTimeout(textoTimer);
  const ok = nTelaTv() === "busca" ? enviarWs({ t: "texto", geracao: st.snap.geracao, q }) : nCmd("abrir_busca", { valor: q });
  if (ok) st.textoLocal = q;
  else dizer(T.offlineTitulo);
  return ok;
}

// Nunca navega ate o link, nem repassa a URL para a TV.
const nTituloBusca = (s) => String(s || "").replace(/[\u0000-\u001f\u007f\u202a-\u202e\u2066-\u2069]/g, " ").replace(/\s+/g, " ").trim().slice(0, 120);
function nLerFilme(texto, nome) {
  const link = String(texto || "").match(/(?:https?:\/\/|nuvio-legacy:\/\/)[^\s<>"']+/i)?.[0];
  let imdb = "", slug = "";
  if (link) try {
    const u = new URL(link), host = u.hostname.replace(/^(www|m)\./, ""), p = u.pathname;
    if (!u.username && !u.password && !u.port) {
      if (u.protocol === "nuvio-legacy:") {
        if (/^(play|meta)$/.test(host)) imdb = p.match(/^\/(?:movie|series)\/(tt\d{7,12})(?:\/|$)/)?.[1] || "";
      } else if (host === "imdb.com") imdb = p.match(/^\/(?:[a-z]{2}(?:-[a-z]{2})?\/)?title\/(tt\d{7,12})(?:\/|$)/i)?.[1]?.toLowerCase() || "";
      else if (host === "letterboxd.com") slug = p.match(/^\/film\/([^/]+)/)?.[1] || "";
      else if (host === "themoviedb.org") slug = p.match(/^\/(?:movie|tv)\/\d+-([^/]+)/)?.[1] || "";
    }
    slug = decodeURIComponent(slug).replace(/-/g, " ");
  } catch { slug = ""; }
  const limpo = (s) => /:\/\/|^www\.|^(?:javascript|data|mailto|file|blob):/i.test(s || "") ? "" : nTituloBusca(s).replace(/\s*[-|–—•]\s*(?:IMDb|Letterboxd|The Movie Database.*)$/i, "").replace(/\s*\(\d{4}\)$/, "").trim();
  return { imdb, titulo: limpo(nome) || limpo(slug) || (!link ? limpo(texto) : "") };
}
let nFilme = null, nRecebido = null, nAtalho = "";
function nMostrarFilme(f) {
  nVozParar(); clearTimeout(textoTimer);
  nFilme = { ...f, entrada: f.imdb || f.titulo, erro: f.imdb || f.titulo || f.manual ? "" : C.semTitulo };
  nFolha = "filme";
}
function nVerFilme() {
  const f = nFilme, s = st.snap, tv = s.nomeTv || st.cred.nomeTv || T.tvPadrao;
  const foco = !f.imdb && nOutro();
  return nFolhaHtml("filme", C.filme, '<div class="ch"><h2>' + esc(fmt(C.destino, { tv })) + '</h2>' + (s.perfilNome ? '<p>' + esc(fmt(C.perfil, { nome: s.perfilNome })) + '</p>' : '') + '</div>' +
    (f.imdb ? nBl(nLin("play-circle", f.titulo || "IMDb", f.imdb)) : nCampo(C.entrada, '<input id="nLink" autocomplete="off" maxlength="2048" placeholder="' + esc(C.sites) + '" value="' + esc(f.entrada) + '">')) +
    (f.erro ? nErro(f.erro) : "") + (nTelaTv() === "player" ? '<small>' + esc(N.buscaPara) + '</small>' : '') +
    (foco ? nBot(T.assumirTeclado, nAct("assumir-foco"), "cla", "keyboard") : nBot(f.imdb ? T.assistirNaTv : T.buscarTitulo, nFaz("enviarFilme"), "pri", f.imdb ? "play" : "magnifying-glass")) + nBot(T.cancelar, nFaz("fecha")));
}
function nEnviarFilme() {
  const f = nFilme;
  if (!f || nFolha !== "filme" || !nOnline() || st.chamado) return;
  if (!f.imdb) {
    const lido = nLerFilme(f.entrada);
    if (!lido.titulo || lido.imdb || /:\/\//.test(f.entrada)) { nMostrarFilme(lido); render(); return; }
    f.titulo = lido.titulo;
  }
  if (f.imdb ? nCmd("assistir", { imdb: f.imdb }) : nBuscarTexto(f.titulo)) {
    st.tab = "controle"; nSub = f.imdb ? "agora" : "buscar";
    nFecha();
  }
}
function nEntrada() {
  if (st.codigoUrl || MODO_INICIAL === "grupo") return;
  const hash = location.hash || "";
  const aba = hash.match(/^#atalho=(agora|buscar|juntos|diario)$/)?.[1];
  if (!aba && !hash.startsWith("#filme=")) return;
  history.replaceState(null, "", location.pathname + location.search);
  nVozParar(); nParaCam(); nFilme = null; nFolha = "";
  nAtalho = aba || "buscar";
  nRecebido = null;
  if (!aba) {
    let dados = [];
    try { dados = JSON.parse(decodeURIComponent(hash.slice(7))); } catch {}
    const [url, texto, titulo] = Array.isArray(dados) ? dados.slice(0, 3).map((s) => typeof s === "string" ? s.slice(0, 2048) : "") : [];
    nRecebido = nLerFilme(url || texto, titulo || (url ? texto : ""));
  }
  if (nAtalho === "juntos") {
    nAtalho = ""; nSelecionarAba("juntos");
    if (st.grupo.bilhete && st.grupo.wsStatus === "idle") conectarGrupoWs();
  }
  render();
}
function nAplicarEntrada() {
  if (!nAtalho || !st.snap?.estado || st.snap.status === "pendente") return;
  if (!nAtivo()) { nAtalho = ""; nRecebido = null; return; }
  if (!nOnline()) return;
  const aba = nAtalho;
  nAtalho = "";
  nSelecionarAba(aba);
  if (nRecebido) { nMostrarFilme(nRecebido); nRecebido = null; }
}
function nLimparCelular() {
  nVozParar(); nErroVoz = ""; nFilme = null;
  // A resposta provisoria do pareamento ainda nao tem perfil nem estado da TV.
  if (st.snap?.estado || !st.snap) { nAtalho = ""; nRecebido = null; }
  nSoltarTela();
}
function nPausarCelular() {
  nSoltarTela(); nVozParar();
}
document.addEventListener("visibilitychange", () => {
  if (document.visibilityState !== "visible") nPausarCelular();
  render();
});
window.addEventListener?.("pagehide", nPausarCelular);
window.addEventListener?.("pageshow", () => render());
window.addEventListener?.("hashchange", nEntrada);
document.addEventListener("paste", (ev) => {
  if (!["query", "nLink"].includes(ev.target.id) || !nOnline()) return;
  const texto = ev.clipboardData?.getData("text/plain");
  if (!/(https?|nuvio-legacy):\/\//i.test(texto)) return;
  ev.preventDefault(); clearTimeout(textoTimer);
  nMostrarFilme(nLerFilme(texto)); render();
});
nEntrada();
nMede();
`;
