// Visual do Companion em /c e /g. Mantem /c/novo para instalacoes anteriores.
// Roda dentro do <script> de companion.js: sem crase nem interpolacao aqui.
export const JS_NOVO = String.raw`
const N_ICONES = {"arrow-clockwise":"e036","arrow-counter-clockwise":"e038","arrow-line-up":"e066","arrow-square-out":"e5de","arrow-u-up-left":"e08a","balloon":"e76c","bell":"e0ce","bell-ringing":"e5e8","bookmark-simple":"e0ea","broadcast":"e0f2","cards":"e0f8","caret-left":"e138","caret-right":"e13a","check":"e182","check-circle":"e184","circle":"e18a","circle-notch":"eb44","closed-captioning":"e1a4","copy":"e1ca","device-mobile":"e1e0","dots-six-vertical":"eae2","dots-three-vertical":"e208","download-simple":"e20c","export":"eaf0","eye":"e220","eye-slash":"e224","heart":"e2a8","keyboard":"e2d8","list-dashes":"e2f4","lock-key":"e2fe","magnifying-glass":"e30c","music-notes":"e340","notebook":"e34e","paper-plane-right":"e396","pause":"e39e","play":"e3d0","play-circle":"e3d2","plugs-connected":"eb5a","plus-square":"ed4a","power":"e3da","qr-code":"e3e6","receipt":"e3ec","sign-out":"e42a","speaker-high":"e44a","squares-four":"e464","stack":"e466","star":"e46a","television-simple":"eae6","terminal-window":"eae8","users-three":"e68e","wifi-high":"e4ea","wifi-slash":"e4f2","x":"e4f6"};
// Marca oficial Nuvio (servidor/recomendacoes/admin-web/marca.svg), com os ids
// prefixados para nao colidir com outros SVG da pagina.
const N_MARCA = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="652 186 400 440" aria-hidden="true" focusable="false"><defs>' +
  '<linearGradient id="nmgT" gradientUnits="userSpaceOnUse" x1="760" y1="130" x2="1000" y2="380"><stop offset="0" stop-color="#12F2FF"/><stop offset="1" stop-color="#1B9BFF"/></linearGradient>' +
  '<linearGradient id="nmgR" gradientUnits="userSpaceOnUse" x1="880" y1="330" x2="1010" y2="560"><stop offset="0" stop-color="#8A3BFF"/><stop offset="1" stop-color="#E24DFF"/></linearGradient>' +
  '<linearGradient id="nmgL" gradientUnits="userSpaceOnUse" x1="662" y1="240" x2="740" y2="540"><stop offset="0" stop-color="#1E7BFF"/><stop offset="1" stop-color="#5B33F2"/></linearGradient>' +
  '<linearGradient id="nmgB" gradientUnits="userSpaceOnUse" x1="680" y1="520" x2="760" y2="640"><stop offset="0" stop-color="#4B2BE0"/><stop offset="1" stop-color="#7A3BFF"/></linearGradient>' +
  '<mask id="nmgM" maskUnits="userSpaceOnUse" x="500" y="0" width="800" height="800"><path d="M662.00 264.96 A76.00 76.00 0 0 1 778.22 200.47 L1007.59 343.51 A76.00 76.00 0 0 1 1007.59 472.49 L778.22 615.53 A76.00 76.00 0 0 1 662.00 551.04 Z" fill="#fff"/><path d="M757.41 346.65 A24.00 24.00 0 0 1 793.67 325.79 L897.81 387.68 A24.00 24.00 0 0 1 898.09 428.78 L795.13 491.86 A24.00 24.00 0 0 1 758.60 471.62 Z" fill="#000"/></mask></defs>' +
  '<g mask="url(#nmgM)"><polygon points="600,100 1200,100 1020,326 928,404 762,312 650,214" fill="url(#nmgT)"/><polygon points="928,404 1020,326 1200,326 1200,760 777,760 777,512" fill="url(#nmgR)"/><polygon points="650,214 762,312 932,406 777,512 650,563 560,563 560,214" fill="url(#nmgL)"/><polygon points="650,563 777,512 777,760 560,760 560,563" fill="url(#nmgB)"/></g>' +
  '<path d="M795.00 377.86 A9.00 9.00 0 0 1 808.62 370.13 L859.07 400.27 A9.00 9.00 0 0 1 859.07 415.73 L808.62 445.87 A9.00 9.00 0 0 1 795.00 438.14 Z" fill="#fff"/></svg>';
// ==== Visual do Companion. Redefine so o desenho: conexao, pareamento, votos,
// avisos e resenha continuam nas funcoes de companion.js.
const N_TEXTOS = {
  pt: { agora: "Agora", buscar: "Buscar", juntos: "Juntos", diario: "Diário", tv: "TV", principal: "Principal", voltar: "Voltar",
    aberto: "Aberto na TV agora.", faltam: "Faltam {t}", tvEm: "TV em {t}", posicao: "Posição do vídeo", faixas: "Legendas e áudio",
    atras: "Voltar 10 segundos", frente: "Avançar 10 segundos", resenhar: "Escrever resenha", continuar: "Continuar {n}", continuarSub: "Abre na TV de onde parou",
    buscaSub: "A busca abre na TV e você digita por aqui.", buscaPara: "Isso fecha o vídeo que está na TV.", tema: "Aparência clara",
    ligados: "Ligados", desligados: "Desligados", perg: "Permitir esta conexão?", sim: "Permitir", nao: "Recusar", de: "{a} de {b}",
    lbSub: "Trazer, levar e ligar resenhas", perfil: "Este celular controla o perfil {n}", sairTit: "Desconectar da {n}?", sairSub: "Para controlar de novo, será preciso um código novo da TV.",
    outraTv: "Trocar ou desconectar TV", votarCod: "Entrar na votação", avisosSub: "A TV chama você com o celular bloqueado", instSub: "Abre em tela cheia e recebe avisos",
    amei: "Amei", superV: "Super-voto", digitos: "Dígitos do código", aoVivo: "Ao vivo", tvLigada: "A TV está ligada?", tvLigadaSub: "O Nuvio precisa estar aberto nela", net: "O celular está na internet?", netSub: "Wi-Fi ou dados móveis, tanto faz" },
  en: { agora: "Now", buscar: "Search", juntos: "Together", diario: "Diary", tv: "TV", principal: "Main", voltar: "Back",
    aberto: "Open on your TV now.", faltam: "{t} left", tvEm: "TV at {t}", posicao: "Video position", faixas: "Subtitles and audio",
    atras: "Back 10 seconds", frente: "Forward 10 seconds", resenhar: "Write a review", continuar: "Resume {n}", continuarSub: "Opens on TV where you stopped",
    buscaSub: "Search opens on the TV and you type here.", buscaPara: "This closes the video on the TV.", tema: "Light appearance",
    ligados: "On", desligados: "Off", perg: "Allow this connection?", sim: "Allow", nao: "Decline", de: "{a} of {b}",
    lbSub: "Import, export and link reviews", perfil: "This phone controls the {n} profile", sairTit: "Disconnect from {n}?", sairSub: "To control it again you will need a new code from the TV.",
    outraTv: "Switch or disconnect TV", votarCod: "Join a vote", avisosSub: "Your TV can call you while the phone is locked", instSub: "Opens full screen and gets notifications",
    amei: "Loved it", superV: "Super vote", digitos: "Code digits", aoVivo: "Live", tvLigada: "Is the TV on?", tvLigadaSub: "Nuvio must be open on it", net: "Is the phone online?", netSub: "Wi-Fi or mobile data both work" },
  es: { agora: "Ahora", buscar: "Buscar", juntos: "Juntos", diario: "Diario", tv: "TV", principal: "Principal", voltar: "Volver",
    aberto: "Abierto en la TV ahora.", faltam: "Faltan {t}", tvEm: "TV en {t}", posicao: "Posición del video", faixas: "Subtítulos y audio",
    atras: "Retroceder 10 segundos", frente: "Avanzar 10 segundos", resenhar: "Escribir reseña", continuar: "Continuar {n}", continuarSub: "Se abre en la TV donde quedó",
    buscaSub: "La búsqueda se abre en la TV y escribes aquí.", buscaPara: "Esto cierra el video de la TV.", tema: "Apariencia clara",
    ligados: "Activados", desligados: "Desactivados", perg: "¿Permitir esta conexión?", sim: "Permitir", nao: "Rechazar", de: "{a} de {b}",
    lbSub: "Traer, llevar y enlazar reseñas", perfil: "Este teléfono controla el perfil {n}", sairTit: "¿Desconectar de {n}?", sairSub: "Para controlarla de nuevo necesitarás otro código de la TV.",
    outraTv: "Cambiar o desconectar TV", votarCod: "Entrar a la votación", avisosSub: "La TV te llama con el teléfono bloqueado", instSub: "Se abre a pantalla completa y recibe avisos",
    amei: "Me encantó", superV: "Supervoto", digitos: "Dígitos del código", aoVivo: "En vivo", tvLigada: "¿La TV está encendida?", tvLigadaSub: "Nuvio debe estar abierto en ella", net: "¿El teléfono tiene internet?", netSub: "Sirve Wi-Fi o datos móviles" },
};
const N = N_TEXTOS[lang] || N_TEXTOS.en;
const nq = (s, r) => (r || document).querySelector(s);

// ---- Pecas ------------------------------------------------------------------
const ph = (n, cheio, k) => '<i class="i ' + (cheio ? "f " : "") + (k || "") + '" aria-hidden="true">&#x' + N_ICONES[n] + ';</i>';
const nAct = (a) => 'type="button" data-act="' + a + '"';
const nFaz = (f, v) => 'type="button" data-n="' + f + '"' + (v === undefined ? "" : ' data-v="' + esc(v) + '"');
const nBot = (rot, at, tipo, icone, f) => '<button class="b ' + (tipo || "") + '" ' + at + '>' + (icone ? ph(icone, f) : "") + esc(rot) + '</button>';
const nTecla = (icone, rot, at, k, f) => '<button class="r ' + (k || "") + '" ' + at + ' aria-label="' + esc(rot) + '">' + ph(icone, f) + '</button>';
const nLinha = (inicio, t, d, at, fim) => {
  const tag = at ? "button" : "div";
  return '<' + tag + ' class="li" ' + (at || "") + '>' + inicio + '<div><b>' + esc(t) + '</b>' + (d ? '<small>' + esc(d) + '</small>' : "") + '</div>' +
    (fim || "") + (at && !fim ? ph("caret-right", 0, "seta") : "") + '</' + tag + '>';
};
const nLin = (icone, ...args) => nLinha(ph(icone), ...args);
const nBl = (...x) => { const h = x.join(""); return h ? '<div class="bl">' + h + '</div>' : ""; };
const nCh = (t, d) => '<div class="ch"><h1>' + esc(t) + '</h1>' + (d ? '<p>' + esc(d) + '</p>' : "") + '</div>';
const nSecao = (t, d, html, acao) => '<section class="nSecao"><div class="nSecaoTopo"><h2>' + esc(t) + '</h2>' +
  (d ? '<span>' + esc(d) + '</span>' : '') + (acao || '') + '</div>' + html + '</section>';
const nFim = (...x) => '<div class="fim">' + x.join("") + '</div>';
const nCampo = (rot, dentro) => '<label class="campo"><small>' + esc(rot) + '</small>' + dentro + '</label>';
const nPes = (nome, i, s) => '<span class="pes p' + ((i % 4) + 1) + ' ' + (s || "") + '">' + esc((String(nome || "?").trim()[0] || "?").toUpperCase()) + '</span>';
const nErro = (t) => '<p class="erro" role="alert">' + esc(t) + '</p>';
const nCapa = (c, k) => posterOk(c.poster) ? '<img class="' + (k || "") + '" src="' + esc(c.poster) + '" alt="' + esc(c.titulo) + '">'
  : '<span class="vazia ' + (k || "") + '">' + esc(c.titulo) + '</span>';
function nDigs(id, val, rot, bloqueado = false) {
  const d = String(val || "").replace(/\D/g, "").slice(0, 6);
  let h = "";
  for (let i = 0; i < 6; i++) h += '<span class="' + (i === d.length ? "f" : "") + '">' + (d[i] ? '<b>' + d[i] + '</b>' : "") + '</span>';
  return '<div class="digs">' + h + '<input id="' + id + '"' + (bloqueado ? " readonly" : "") + ' inputmode="numeric" autocomplete="one-time-code" maxlength="7" aria-label="' + esc(rot) + '" value="' + esc(fmtCod(d)) + '"></div>';
}

// ---- Arte do titulo ---------------------------------------------------------
const nSemLogo = new Set(), nLogoEscuro = new Set();
const nImdb = (v) => (/^tt\d{1,12}$/.test(v || "") ? v : "");
const nMeta = (tipo, id) => "https://images.metahub.space/" + tipo + "/medium/" + id + "/img";
// Duas camadas: sem fundo no catalogo, aparece o cartaz que a TV mandou.
const nFundo = (e) => [nImdb(e.imdb) && nMeta("background", e.imdb), posterOk(e.poster) && e.poster].filter(Boolean).map((u) => "url('" + u + "')").join(",");
function nTvArte(e, extra) {
  const id = nImdb(e.imdb), logo = id && !nSemLogo.has(id);
  return '<div id="tv-' + esc(id || "t") + '"><div class="arte" style="' + esc("background-image:" + (nFundo(e) || "none")) + '"></div><div class="tvc">' + (extra || "") +
    (logo ? '<img class="logo" data-logo="' + id + '" crossorigin="anonymous"' + (nLogoEscuro.has(id) ? ' style="filter:brightness(0) invert(1)"' : "") + ' src="' + nMeta("logo", id) + '" alt="' + esc(e.titulo) + '">' : '<h2>' + esc(e.titulo || T.naTvAgora) + '</h2>') + '</div></div>';
}
const nTvLisa = (id, x, meio) => '<div id="tv-' + id + '" style="background:#1F2127"><div class="tvc ' + (meio === false ? "" : "m") + '">' + x + '</div></div>';
document.addEventListener("error", (ev) => {
  if (ev.target?.dataset?.avatarPerfil) return nErroAvatar(ev.target);
  const id = ev.target?.dataset?.logo;
  if (id && !nSemLogo.has(id)) { nSemLogo.add(id); render(); }
}, true);

// Logo escuro some na arte: vira branco. Mede pelos pontos visiveis da imagem.
document.addEventListener("load", (ev) => {
  const im = ev.target;
  if (!im?.dataset?.logo || nLogoEscuro.has(im.dataset.logo)) return;
  try {
    const c = document.createElement("canvas"), x = c.getContext("2d");
    c.width = 48; c.height = 24; x.drawImage(im, 0, 0, 48, 24);
    const d = x.getImageData(0, 0, 48, 24).data;
    let luz = 0, n = 0;
    for (let i = 0; i < d.length; i += 4) if (d[i + 3] > 90) { luz += 0.3 * d[i] + 0.6 * d[i + 1] + 0.1 * d[i + 2]; n++; }
    if (n && luz / n < 70) { nLogoEscuro.add(im.dataset.logo); render(); }
  } catch {}
}, true);

// ---- Estado so do desenho ---------------------------------------------------
let nSub = "agora", nFolha = "", nTelaAnt = "", nChamadoAnt = null, nUltimo = null;
let nPega = null, nDeve = false, nVoto = { id: "", snap: null }, nPose = "", nLuz = 0, nKVisual = -1, nAnimacaoLente = null;
// Estado so da central de TVs. A lista da conta fica separada por vinculo e
// e descartada em toda troca de sessao para nao misturar aparelhos.
let nTvsUi = { conta: { chave: "", lista: null, carregando: false, erro: "", sub: "", em: 0 },
  alvo: null, codigo: "", erro: "", ocupado: "", remover: "", mostrarCodigo: false, origem: "" };
const CHAVE_TEMA = "nuvio_tema_v1";
function nTema(claro) {
  const r = document.documentElement;
  if (!r.dataset) return;
  if (claro) r.dataset.tema = "claro"; else delete r.dataset.tema;
  nq('meta[name="theme-color"]')?.setAttribute("content", claro ? "#F3F2EF" : "#0B0C0E");
}
let nClaro = false;
try { nClaro = localStorage.getItem(CHAVE_TEMA) === "claro"; } catch {}
nTema(nClaro);

const nAtivo = () => !!(st.cred && st.snap && st.snap.status === "ativo");
const nEstado = () => (nAtivo() ? st.snap.estado || {} : {});
const nTelaTv = () => (nAtivo() ? st.snap.tela || nEstado().tela || "home" : "");
const nCmd = (op, x) => { const ok = nAtivo() && enviarWs({ t: "cmd", geracao: st.snap.geracao, op, ...x }); if (!ok) dizer(T.offlineTitulo); return ok; };

// ---- Agora ------------------------------------------------------------------
function nSala(e) {
  if (!e.salaId && !st.salaUrl) return "";
  const m = e.salaMax > 0 ? fmt(T.salaMembros, { a: e.salaMembros || 1, b: e.salaMax }) : T.salaSub;
  return '<div class="sala"><div class="d"><div><small>' + esc(T.assistirJuntos) + '</small><h2>' + esc(e.titulo || T.salaAberta) + '</h2><small>' + esc(m) + '</small></div>' +
    '<button class="b pri" ' + nAct("entrar-sala") + (st.pedindoSala ? " disabled" : "") + '>' + ph(st.pedindoSala ? "circle-notch" : "users-three", 0, st.pedindoSala ? "gira" : "") + esc(st.pedindoSala ? T.abrindoSala : T.entrarSala) + '</button></div></div>';
}
function nEspelho(e) {
  if (!e.grupoCod) return "";
  const match = e.grupoFase === "match" && e.grupoVencedor;
  return nBl(nLin("cards", match ? e.grupoVencedor : T.grupoEspelhoAtivo, fmtCod(e.grupoCod) + (e.grupoMembros ? ", " + e.grupoMembros + " " + T.grupoParticipantes.toLowerCase() : ""), nAct("ir-grupo-espelho"))) +
    (match ? nBot(T.grupoAbrirTv, nAct("g-abrir-tv-espelho"), "pri", "television-simple") : "");
}
function nFaixa(campo, valor, rot, atual) {
  const on = valor === atual;
  return '<button class="li ' + (on ? "sel" : "") + '" style="min-height:52px" ' + nFaz(campo, valor) + ' aria-pressed="' + on + '">' + ph(on ? "check-circle" : "circle", on) + '<div><b>' + esc(rot) + '</b></div></button>';
}
const nLocal = (pt, en, es) => lang === "pt" ? pt : lang === "es" ? es : en;
function nSegunda(e, compacta) {
  const manual = e.segundaLegenda === 1, traduzida = e.segundaLegenda === 2;
  if (!manual && !traduzida && compacta) return "";
  const nome = traduzida ? nLocal("Tradução para português", "Portuguese translation", "Traducción al portugués") :
    manual ? nLocal("Segunda legenda ativa", "Second subtitle on", "Segunda pista de subtítulos activa") :
    nLocal("Duas legendas na TV", "Two subtitles on TV", "Dos subtítulos en la TV");
  const detalhe = traduzida ? nLocal("A TV mostra a original e a tradução. Desative em Legendas na TV.", "The TV shows both tracks. Turn translation off in Subtitles on TV.", "La TV muestra ambas pistas. Desactiva la traducción en Subtítulos en la TV.") :
    manual ? nLocal("Troque a segunda faixa em Legendas na TV.", "Change the second track in Subtitles on TV.", "Cambia la segunda pista en Subtítulos en la TV.") :
    nLocal("Abra Legendas na TV para escolher uma segunda faixa ou autorizar a tradução do inglês.", "Open Subtitles on TV to choose a second track or allow translation from English.", "Abre Subtítulos en la TV para elegir otra pista o autorizar la traducción del inglés.");
  return compacta ? '<button class="dupla" ' + nFaz("folha", "faixas") + '>' + ph("closed-captioning", 1) + esc(nome) + ph("caret-right") + '</button>' :
    nBl(nLin("closed-captioning", nome, detalhe));
}
function nListas(e) {
  const leg = Array.isArray(e.legendas) ? e.legendas : [], aud = Array.isArray(e.audios) ? e.audios : [];
  const una = (l, a) => [...new Set([...l, a].filter(Boolean))];
  return '<small>' + esc(T.legendas) + '</small>' + nBl(...una(leg, e.legenda).map((x) => nFaixa("legenda", x, x, e.legenda)), nFaixa("legenda", "", T.desligadas, e.legenda || "")) +
    (e.segundaLegenda !== undefined ? nSegunda(e, false) : "") +
    (una(aud, e.audio).length ? '<small>' + esc(T.audio) + '</small>' + nBl(...una(aud, e.audio).map((x) => nFaixa("audio", x, x, e.audio))) : "");
}
function nControle(e) {
  const dur = Number(e.dur) || 0, pos = Number(st.posLocal) || 0;
  return '<div class="entre"><div style="min-width:0"><h2>' + esc(e.titulo || T.naTvAgora) + '</h2>' + (e.ep || !dur ? '<small style="margin-top:4px">' + esc(e.ep || N.aoVivo) + '</small>' : "") + '</div>' +
    (e.imdb ? nTecla("bookmark-simple", e.salvo ? T.salvo : T.salvar, 'type="button" data-cmd="salvar" aria-pressed="' + !!e.salvo + '"', "pq" + (e.salvo ? " on" : ""), e.salvo) : "") + '</div>' +
    (dur ? '<div><div class="scrub" id="nScrub" role="slider" tabindex="0" aria-label="' + esc(N.posicao) + '" aria-valuemin="0" aria-valuemax="' + dur + '" aria-valuenow="' + Math.round(pos) + '" aria-valuetext="' + fmtTempo(pos) + '">' +
      '<i id="progBar" style="width:' + Math.min(100, 100 * pos / dur) + '%"></i><em id="nBalao"></em></div>' +
      '<div class="tempos"><b id="progCur">' + fmtTempo(pos) + '</b><small id="nResta">' + esc(fmt(N.faltam, { t: fmtTempo(dur - pos) })) + '</small></div></div>' + nDica("arrastar") : "") +
    '<div class="lado meio" style="gap:28px">' + (dur ? nTecla("arrow-counter-clockwise", N.atras, 'type="button" data-cmd="seek_rel" data-delta="-10"') : "") +
    nTecla(e.tocando ? "pause" : "play", e.tocando ? T.pausar : T.continuar, 'type="button" data-cmd="' + (e.tocando ? "pausa" : "play") + '"', "g", 1) +
    (dur ? nTecla("arrow-clockwise", N.frente, 'type="button" data-cmd="seek_rel" data-delta="10"') : "") + '</div>';
}
const nLargo = () => nPose === "aberto" || nPose === "mesa";
function nVerPlayer(e) {
  const fx = (icone, rot, v) => '<button class="fx" ' + nFaz("folha", "faixas") + '>' + ph(icone) + '<div style="min-width:0"><small>' + esc(rot) + '</small>' + esc(v) + '</div></button>';
  return { k: "player", esq: nControle(e), html:
    (nLargo() ? nListas(e) : '<div class="lado">' + fx("closed-captioning", T.legendas, e.legenda || T.desligadas) + fx("speaker-high", T.audio, e.audio || T.original) + '</div>' + nSegunda(e, true)) +
    nSala(e) + (nImdb(e.imdb) ? nBot(N.resenhar, nAct("tab-resenha") + ' data-imdb="' + esc(nImdb(e.imdb)) + '"', "", "notebook") : "") + nEspelho(e) };
}
function nVerTitulo(e) {
  return { k: "titulo-" + (nImdb(e.imdb) || "x"), esq: nCh(e.titulo, N.aberto), html:
    nBot(T.assistirNaTv, 'type="button" data-cmd="assistir"', "pri", "play", 1) +
    nBot(e.salvo ? T.salvo.replace(/^\W+/, "") : T.salvar, 'type="button" data-cmd="salvar" aria-pressed="' + !!e.salvo + '"', "", "bookmark-simple", e.salvo) +
    (e.trava ? nBl(nLin("lock-key", T.travaAtiva, "")) : "") +
    nBl(nLin("notebook", N.resenhar, "", nAct("tab-resenha") + ' data-imdb="' + esc(nImdb(e.imdb)) + '"')) + nEspelho(e) + nSala(e) };
}
function nVerInicio(e) {
  const u = nUltimo && nUltimo.perfil === st.snap.perfil ? nUltimo : null;
  const quad = (icone, rot, at) => '<button class="quad" ' + at + '>' + ph(icone) + esc(rot) + '</button>';
  const avisos = !nGuiaPendente() && st.vapidPublica && st.pushEstado === "idle" ? nBl(nLin("bell-ringing", T.ativarAvisos, N.avisosSub, nAct("ativar-avisos"))) : "";
  const busca = nBot(T.abrirBusca, 'type="button" data-cmd="abrir_busca"', "pri", "magnifying-glass") + nDica("olhar");
  const juntoAosAtalhos = nPose === "aberto" && nGuia.dica === "olhar";
  return { k: "inicio", esq: nCh(T.homeTitulo, T.homeSub) + (juntoAosAtalhos ? "" : busca), html:
    (juntoAosAtalhos ? busca : "") + nSala(e) + nEspelho(e) + (u ? nBl(nLin("play-circle", fmt(N.continuar, { n: u.titulo }), N.continuarSub, nFaz("continuar"))) : "") +
    '<div class="lado">' + quad("cards", N.juntos, nFaz("aba", "juntos")) + quad("notebook", N.diario, nFaz("aba", "diario")) + '</div>' + avisos };
}

// ---- Buscar -----------------------------------------------------------------
function nVerBusca(s, e) {
  const link = nOnline() ? nBot(C.link, nFaz("filme"), "", "copy") : "";
  if (nTelaTv() !== "busca") return { k: "buscar-fora", esq: nCh(T.buscarTitulo, N.buscaSub), html:
    nBot(T.abrirBusca, 'type="button" data-cmd="abrir_busca"', "pri", "magnifying-glass") + (nTelaTv() === "player" ? '<small class="meio">' + esc(N.buscaPara) + '</small>' : "") + nMicrofone(false) + nSituacaoVoz() + link };
  const foco = s.focoTeclado, outro = foco && foco.celId && foco.celId !== st.cred.celId;
  const rec = (Array.isArray(e.recentes) ? e.recentes : []).slice(0, 8);
  return { k: "buscar", esq: '<div class="busca">' + ph("magnifying-glass") + '<input id="query" type="search" enterkeyhint="search" autocomplete="off" aria-label="' + esc(T.buscarTitulo) + '" placeholder="' + esc(T.buscarPlaceholder) + '" value="' + esc(st.textoLocal) + '"' + (outro ? " disabled" : "") + '>' + nMicrofone(true) + '</div>' + nDica("escrever") + nSituacaoVoz() +
      (outro ? '<div class="area"><div class="lado" style="gap:14px">' + nPes(foco.nome || T.celPadrao, 1) + '<b>' + esc(fmt(T.outroDigitando, { n: foco.nome || T.celPadrao })) + '</b></div>' + nBot(T.assumirTeclado, nAct("assumir-foco"), "cla", "keyboard") + '</div>' : ""),
    html: (outro || nGuia.dica === "escrever" ? "" : '<small>' + esc(T.buscarDica) + '</small>') + (rec.length ? '<h2>' + esc(T.buscasRapidas) + '</h2><div class="chips">' + rec.map((c) => '<button type="button" class="c" data-quick="' + esc(c) + '"' + (outro ? " disabled" : "") + '>' + esc(c) + '</button>').join("") + '</div>' : "") + link };
}

// ---- Juntos: votacao em grupo -----------------------------------------------
function nCartaAtual(gs) {
  const votos = gs.meusVotos || {}, g = st.grupo;
  const espera = nVoto.snap === gs && !g.aviso && g.wsStatus === "online" ? nVoto.id : "";
  return (gs.pilha || []).filter((c) => votos[c.id] === undefined && c.id !== espera);
}
const nMetaCarta = (c) => [c.ano, c.durLabel, ...(c.generos || []).slice(0, 2)].filter(Boolean).join(", ");
function nVerGrupo() {
  const g = st.grupo, gs = g.snap, e = nEstado();
  const sair = nBot(T.grupoSairRodada, nAct("g-sair"));
  if (g.bilhete && g.wsStatus !== "idle" && (g.wsStatus !== "online" || !gs)) {
    const outra = g.wsStatus === "substituido", fora = g.wsStatus === "offline";
    const titulo = outra ? T.outraAbaTitulo : fora ? T.offlineTitulo : T.grupoEntrando;
    const detalhe = outra ? nLocal("A votação está aberta em outra aba.", "Voting is open in another tab.", "La votación está abierta en otra pestaña.") :
      fora ? nLocal("Ao reconectar, seus votos confirmados continuam valendo.", "Your confirmed votes will be there when you reconnect.", "Al reconectar, tus votos confirmados seguirán contando.") : "";
    return { k: "votacao-conexao", esq: nCh(titulo, detalhe),
      html: nFim(outra || fora ? nBot(outra ? T.reconectarAqui : T.tentarAgora, nAct("g-retomar"), "pri", "arrow-clockwise") : "", sair) };
  }
  if (!gs || g.wsStatus === "idle" || g.wsStatus === "encerrada") return { k: "juntos", esq: nSala(e) + (e.grupoCod ? nBot(fmt(T.grupoEntrarDaTv, { c: fmtCod(e.grupoCod) }), nAct("grupo-entrar-tv"), "cla", "cards") : "") + nCh(T.grupoEntrarTitulo, T.grupoEntrarSub) + '<small>' + esc(T.grupoVisibilidade) + '</small>', html:
    '<form id="grupoForm" autocomplete="off">' + nDigs("gCodInput", g.codForm, T.grupoCodLabel) +
    nCampo(T.grupoSeuNome, '<input id="gNomeInput" maxlength="32" value="' + esc(g.nomeForm) + '">') + nErro(g.erro || g.aviso) +
    '<button id="entrarGrupo" type="submit" class="b pri"' + (g.conectando || g.codForm.replace(/\D/g, "").length !== 6 ? " disabled" : "") + '>' + esc(g.conectando ? T.grupoEntrando : T.grupoEntrarBtn) + '</button></form>' +
    (!st.cred ? nBot(T.irParearTv, nAct("ir-parear"), "", "television-simple") : "") };
  const pilha = gs.pilha || [], gente = gs.membros || [];
  const lugar = (m) => { const i = gente.findIndex((x) => x.id === m); return i < 0 ? 0 : i; };
  const aviso = g.aviso ? '<p class="erro" role="status">' + esc(g.aviso) + '</p>' : "";
  if (gs.fase === "montando") return { k: "montando", luz: pilha[0], esq: nCh(T.grupoMontandoTitulo, T.grupoMontandoSub) + '<small>' + esc(T.grupoVisibilidade) + '</small>' +
      nBl(...gente.map((m, i) => '<div class="li">' + nPes(m.nome, i) + '<div><b>' + esc(m.nome) + '</b></div></div>')), html:
      (pilha.length ? '<small>' + esc(fmt(T.grupoTitulosPilha, { n: pilha.length })) + '</small><div class="fila">' + pilha.slice(0, 12).map((c) => nCapa(c)).join("") + '</div>' : '<small>' + esc(T.grupoPilhaVazia) + '</small>') +
      '<form id="gSugerirForm" autocomplete="off"><div class="busca"><input id="gSugerirInput" maxlength="100" aria-label="' + esc(T.grupoSugerirLabel) + '" placeholder="' + esc(T.grupoSugerirPh) + '" value="' + esc(g.sugestaoTxt) + '">' +
      nTecla("paper-plane-right", T.grupoSugerirBtn, 'type="submit"', "pq", 1) + '</div></form>' + nFim(sair) };
  if (gs.fase === "votando") {
    const falta = nCartaAtual(gs), feitas = pilha.length - falta.length, usado = !!gs.meuSuperVotoUsado;
    const anda = '<div class="lado meio" style="flex-wrap:wrap;font-size:13px;color:var(--fg66)">' + gente.map((m, i) => nPes(m.nome, i, "s") + '<span>' + esc(fmt(N.de, { a: m.respondidas, b: m.total })) + '</span>').join("") + '</div>';
    const tecla = (icone, rot, at, k, f) => '<button class="votarBotao ' + (k || "") + '" ' + at + '><span>' + ph(icone, f) + '</span>' + esc(rot) + '</button>';
    const desfaz = tecla("arrow-u-up-left", T.grupoDesfazer, nAct("g-desfazer") + (feitas ? "" : " disabled"));
    if (!falta.length) return { k: "votei", luz: pilha[0], esq: nCh(T.grupoVotosEnviados, T.grupoAguardandoOutros), html:
      nBl(...gente.map((m, i) => '<div class="li">' + nPes(m.nome, i) + '<div><b>' + esc(m.nome) + '</b><small>' + esc(fmt(N.de, { a: m.respondidas, b: m.total })) + '</small></div>' + (m.pronto ? ph("check-circle", 1) : ph("circle-notch", 0, "gira")) + '</div>')) +
      nFim(nBot(T.grupoDesfazer, nAct("g-desfazer"), "", "arrow-u-up-left"), sair) };
    const vota = (v, icone, rot, k, f) => tecla(icone, rot, nAct("g-votar") + ' data-carta="' + esc(falta[0].id) + '" data-voto="' + v + '"' + (v === 2 && usado ? " disabled" : ""), k, f);
    return { k: "votar", luz: falta[0], depois: true,
      esq: '<div class="votarOpcoes">' + vota(0, "x", T.grupoPasso) + vota(2, "star", N.superV, "", 1) + vota(1, "heart", T.grupoTopo, "vt", 1) + desfaz + '</div>' + anda + '<small class="meio">' + esc(usado ? T.grupoSuperUsado : T.grupoSuperDica) + (feitas === 0 ? '<br>' + esc(T.grupoVisibilidade) : "") + '</small>' + (!st.cred ? sair : ''),
      html: '<div class="passos" role="img" aria-label="' + esc(fmt(T.grupoCartaDe, { a: feitas + 1, b: pilha.length })) + '">' + pilha.map((_, i) => '<i class="' + (i <= feitas ? "on" : "") + '"></i>').join("") + '</div>' + aviso +
        '<div class="pilha">' + falta.slice(0, 3).map((c, f) => '<article class="carta" id="c-' + esc(c.id) + '" style="' + esc((posterOk(c.poster) ? "background-image:url('" + c.poster + "');" : "background-color:#24262C;") +
          "transform:translateY(" + f * -12 + "px) scale(" + (1 - f * 0.05) + ") rotate(" + (f ? (f % 2 ? -4 : 4) : 0) + "deg);z-index:" + (3 - f) + (f > 1 ? ";opacity:.5" : "")) + '"' + (f ? ' aria-hidden="true"' : "") + '>' +
          '<span class="selo sim">' + esc(T.grupoTopo) + '</span><span class="selo nao">' + esc(T.grupoPasso) + '</span><h1>' + esc(c.titulo) + '</h1><small style="font-size:16px">' + esc(nMetaCarta(c)) + '</small></article>').join("") + '</div>' };
  }
  if (gs.fase === "desempate") {
    const d = gs.desempate || {}, meu = d.meuVoto || "", cont = d.votosContagem || {};
    return { k: "empate", luz: (d.candidatos || [])[0], esq: nCh(T.grupoEmpateTitulo, meu ? T.grupoVotadoEmpate : T.grupoEmpateSub), html:
      '<div class="finais ' + (meu ? "sorte" : "") + '">' + (d.candidatos || []).map((c) => '<div class="' + (meu === c.id ? "on" : "") + '">' + nCapa(c) + '<div><b style="font-size:17px">' + esc(c.titulo) + '</b><small>' + esc(fmt(T.grupoPontos, { n: cont[c.id] || 0 })) + '</small></div>' +
        '<button class="b ' + (meu === c.id ? "pri" : "") + '" ' + nAct("g-desempate") + ' data-carta="' + esc(c.id) + '" aria-pressed="' + (meu === c.id) + '">' + (meu === c.id ? ph("check") : "") + esc(T.grupoEscolherEste) + '</button></div>').join("") + '</div>' + nFim(sair) };
  }
  const v = gs.vencedor;
  if (!v) return { k: "ninguem", esq: nCh(T.grupoNinguemTopou, T.grupoNinguemSub), html: nFim(sair) };
  const alt = (gs.alternativas || []).map((a) => a.carta).filter(Boolean), rk = (gs.ranking || []).find((r) => r.cartaId === v.id);
  const leque = [[alt[0], -90, 30, -8, 0.55], [alt[1], 90, 44, 8, 0.55], [v, 0, 0, 0, 1]].filter((x) => x[0]).map((x, i) => {
    const t = ' style="transform:translate(' + x[1] + 'px,' + x[2] + 'px) rotate(' + x[3] + 'deg) scale(' + (x[4] < 1 ? 0.82 : 1) + ');opacity:' + x[4] + ';animation-delay:' + i * 90 + 'ms"';
    return nCapa(x[0]).replace(/^<(img|span)/, "<$1" + t);
  }).join("");
  const pode = nAtivo() && st.snap.tvOnline !== 0 && gs.fase === "match";
  return { k: "match", luz: v, esq: '<div class="meio" style="display:block"><h1 style="font-size:34px">' + esc(T.grupoMatchTitulo) + '</h1><p>' + esc([v.titulo, nMetaCarta(v)].filter(Boolean).join(", ")) + '</p></div>' +
      (rk && rk.votos ? '<div class="lado meio" style="gap:16px;flex-wrap:wrap">' + rk.votos.map((x) => '<div class="voto">' + nPes(x.nome, lugar(x.pessoa || x.pessoaId || x.id)) + '<bdi>' + esc(x.nome) + '</bdi><small>' + esc(x.valor === 2 ? T.grupoVotoSuper : T.grupoVotoTopo) + '</small></div>').join("") + '</div>' : ""), depois: true,
    html: '<div class="leque">' + leque + '</div>', pe: nFim(gs.fase === "sala" ? '<b class="meio">' + esc(T.grupoSalaPronta) + '</b>' : "", pode ? '<button class="b pri" ' + nAct("g-abrir-tv") + (g.abrindoTv ? " disabled" : "") + '>' + ph("users-three") + esc(g.abrindoTv ? T.grupoAbrindoTv : T.grupoAbrirTv) + '</button>' : "", sair) };
}

// ---- Diario -----------------------------------------------------------------
function nVerResenha() {
  const lb = nBl(nLin("export", "Letterboxd", N.lbSub, nAct("tab-letterboxd")));
  const titulos = titulosDisponiveisResenha();
  const imdb = st.resenha.imdbAtivo || (titulos[0] && titulos[0].imdb) || "";
  if (!diarioDisponivel() || !imdb) {
    const erro = st.lb.erroResumo;
    const acao = erro === T.diarioParear ? nBot(N.outra, nFaz("qr"), "pri", "qr-code") :
      erro ? nBot(T.tentarAgora, nFaz("diarioLer"), "pri", "arrow-clockwise") : "";
    const texto = !diarioDisponivel() ? T.resenhaPrecisaTv : erro || (st.lb.lendo ? T.diarioLendo : diarioDoDono() ? T.diarioVazio : T.resenhaSemTitulo);
    return { k: "diario-vazio", esq: nCh(T.diarioPessoal, texto), html: acao + (diarioDisponivel() && !erro ? lb : "") };
  }
  st.resenha.imdbAtivo = imdb;
  const x = titulos.find((y) => y.imdb === imdb) || { imdb, titulo: st.resenha.tituloAtivo || imdb, poster: st.resenha.posterAtivo };
  const d = rascunhoAtual(imdb), n = popcount12(d.tags), p = contarPalavras(d.texto);
  const est = Array(6).join(String.fromCharCode(parseInt(N_ICONES.star, 16)));
  const marca = (id, on, rot) => '<label class="c"><input type="checkbox" id="' + id + '"' + (on ? " checked" : "") + '>' + esc(rot) + '</label>';
  return { k: "diario-" + imdb, luz: x, esq: (diarioDoDono() ? nCh(T.diarioPessoal, T.infantilSub) : "") +
      '<div class="lado" style="gap:16px;align-items:flex-end">' + nCapa(x, "cart nCap") + '<div style="min-width:0;flex:1">' +
      '<select id="revTitle" class="tit" aria-label="' + esc(T.resenhaTituloLabel) + '">' + titulos.map((y) => '<option value="' + esc(y.imdb) + '"' + (y.imdb === imdb ? " selected" : "") + '>' + esc(y.titulo) + '</option>').join("") + '</select>' +
      '<div class="estrelas"><span aria-hidden="true">' + est + '</span><span aria-hidden="true" id="revStarFill" style="width:' + d.nota10 * 10 + '%">' + est + '</span>' +
      '<input type="range" id="revRating" min="0" max="10" step="1" value="' + d.nota10 + '" aria-label="' + esc(T.resenhaNotaLabel) + '" aria-valuetext="' + esc(fmtEstrelas(d.nota10)) + '"></div><small id="revScore">' + esc(fmtEstrelas(d.nota10)) + '</small></div></div>' +
      '<div class="chips escolhasDiario"><button class="c" ' + nAct("rev-love") + ' aria-pressed="' + !!d.amei + '">' + esc(N.amei) + '</button>' + marca("revSpoiler", d.spoiler, T.resenhaSpoiler) +
      '<label class="c privacidade"><span aria-hidden="true">' + esc(d.visivel ? T.resenhaAmigos : T.resenhaSoEu) + '</span>' +
      ph("caret-right") + '<select id="revVis" aria-label="' + esc(T.resenhaVisibilidade) + '"><option value="1"' + (d.visivel ? " selected" : "") + '>' + esc(T.resenhaAmigos) + '</option><option value="0"' + (d.visivel ? "" : " selected") + '>' + esc(T.resenhaSoEu) + '</option></select></label></div>', html:
      '<div class="area"><textarea id="revText" maxlength="500" aria-label="' + esc(T.resenhaTextoLabel) + '" placeholder="' + esc(T.resenhaPlaceholder) + '">' + esc(d.texto) + '</textarea><div class="entre"><small id="revTrakt">' +
      esc(fmt(p > 200 ? T.resenhaTraktPassou : p >= 5 ? T.resenhaTraktOk : T.resenhaTraktCurto, { n: p })) + '</small><small id="revCount">' + d.texto.length + '/500</small></div></div>' +
      (d.visivel ? "" : nBl(nLin("lock-key", nLocal("Só você pode ler esta resenha no Nuvio.", "Only you can read this review on Nuvio.", "Solo tú puedes leer esta reseña en Nuvio.")))) +
      '<div class="entre"><b style="font-size:17px">' + esc(T.resenhaOQueMarcou) + '</b><small>' + esc(fmt(N.de, { a: n, b: 3 })) + '</small></div><div class="chips">' +
      T.tags.map((r, i) => { const on = !!(d.tags & (1 << i)); return '<button class="c" ' + nAct("rev-tag") + ' data-bit="' + i + '" aria-pressed="' + on + '"' + (!on && n >= 3 ? " disabled" : "") + '>' + esc(r) + '</button>'; }).join("") + '</div>' +
      nErro(d.erro) + '<button class="b pri" ' + nAct("rev-save") + (d.salvando ? " disabled" : "") + '>' + ph(d.salvando ? "circle-notch" : "check", 0, d.salvando ? "gira" : "") + esc(d.salvando ? T.resenhaSalvando : d.salvo ? T.resenhaSalva.replace(" ✓", "") : T.resenhaSalvar) + '</button>' +
      nBot(T.resenhaLevarLb, nAct("rev-toggle-lb"), "", "arrow-square-out") + (st.resenha.mostrarLb ? '<div class="area"><p>' + esc(T.resenhaLbDica) + '</p><button class="b" ' + nAct("rev-copy") + (d.texto.trim() ? "" : " disabled") + '>' + ph("copy") + esc(T.resenhaCopiar) + '</button>' +
        '<a class="b" target="_blank" rel="noopener noreferrer" href="https://letterboxd.com/imdb/' + imdb + '/">' + esc(T.resenhaAbrirLb) + '</a>' + (st.resenha.copiaMsg ? '<small role="status">' + esc(st.resenha.copiaMsg) + '</small>' : "") + '</div>' : "") + lb };
}
function nVerLetterboxd() {
  const lb = st.lb, volta = nVoltaTopo(nAct("tab-resenha"));
  if (!diarioDisponivel()) return { k: "lb-vazio", esq: volta + nCh("Letterboxd", T.lbPrecisaTv), html: "" };
  const titulos = titulosDisponiveisResenha(), url = lb.linkUrl.trim(), vale = !!url && linkReviewOk(url);
  if (!lb.linkImdb) lb.linkImdb = (titulos[0] && titulos[0].imdb) || nImdb(nEstado().imdb);
  const sec = (t, d, x) => '<div class="area" style="gap:14px"><div><h2>' + esc(t) + '</h2>' + (d ? '<small style="margin-top:6px">' + esc(d) + '</small>' : "") + '</div>' + x + '</div>';
  return { k: "letterboxd", esq: volta + nCh("Letterboxd", lb.totalTitulos > 0 ? fmt(T.lbResumo, { n: lb.totalTitulos }) : ""), html:
    sec(T.lbTrazerTitulo, T.lbTrazerDesc, '<label class="b arquivo">' + ph("export") + esc(T.lbEscolherArqs) + '<input id="lbFiles" type="file" multiple accept=".csv,.zip"></label>' +
      (lb.msgImport ? '<p role="status" class="' + (lb.erroImport ? "erro" : "") + '">' + esc(lb.msgImport) + '</p>' : "") +
      (lb.pendentes && !lb.cofreLigado ? '<label class="entre">' + esc(T.lbLigarCofreCheck) + '<input type="checkbox" class="sw" id="lbCofre"' + (lb.ligarCofre ? " checked" : "") + '></label>' : "") +
      (lb.pendentes ? '<button class="b pri" ' + nAct("lb-confirmar") + (lb.importando ? " disabled" : "") + '>' + esc(lb.importando ? T.lbImportando : fmt(T.lbConfirmarImport, { n: lb.pendentes.length })) + '</button>' : "")) +
    sec(T.lbLevarTitulo, T.lbLevarDesc, '<button class="b" ' + nAct("lb-exportar") + (lb.baixando ? " disabled" : "") + '>' + ph("download-simple") + esc(lb.baixando ? T.lbBaixandoCsv : T.lbBaixarCsv) + '</button>' + (lb.msgExport ? '<small role="status">' + esc(lb.msgExport) + '</small>' : "")) +
    sec(T.lbLigarTitulo, "", (titulos.length ? nCampo(T.resenhaTituloLabel, '<select id="lbTitle" style="width:100%">' + titulos.map((y) => '<option value="' + esc(y.imdb) + '"' + (y.imdb === lb.linkImdb ? " selected" : "") + '>' + esc(y.titulo) + '</option>').join("") + '</select>') : "") +
      nCampo(T.lbUrlLabel, '<input id="lbUrl" type="url" placeholder="' + esc(T.lbUrlPh) + '" value="' + esc(lb.linkUrl) + '" aria-invalid="' + (!!url && !vale) + '">') + '<small id="lbUrlMsg" class="status-msg ' + (url && !vale ? "err" : "") + '">' + esc(url ? (vale ? T.lbUrlValida : T.lbUrlInvalida) : lb.msgLink) + '</small>' +
      '<button class="b" ' + nAct("lb-salvar-link") + (!vale || !lb.linkImdb || lb.salvandoLink ? " disabled" : "") + '>' + esc(T.lbSalvarLink) + '</button>') };
}

// ---- TV ---------------------------------------------------------------------
function nVerTv(s) {
  const p = st.pushEstado, semPush = !st.vapidPublica;
  const nome = s.nomeTv || st.cred.nomeTv || T.tvPadrao;
  const avisosTv = fmt(N.avisosDaTv, { n: nome });
  const av = !nAtivo() ? "" : semPush && p !== "ios_hint" ? nLin("bell", avisosTv, T.avisosFora) : p === "ok" ? nLin("bell", avisosTv, N.ligados, nAct("ajustar-avisos"))
    : p === "denied" ? nLin("bell", avisosTv, T.avisosBloqueados) : p === "ios_hint" ? nLin("bell", avisosTv, T.avisosIosDica, nAct("instalar"))
    : p === "busy" ? nLin("bell", avisosTv, T.ativandoAvisos) : nLin("bell-ringing", avisosTv, p === "erro" ? T.avisosErro : N.avisosSub, nAct("ativar-avisos"));
  const tvs = listarTvsLocais(), menu = nMenuTv();
  const guia = nAtivo() && s.tvOnline !== 0 && st.wsStatus === "online" ? nLin("play-circle", G.ajuda, G.rever, nFaz("guia", "rever")) : "";
  const suporte = nMenuSuporte();
  const locais = nSecao(N.nesteCelular, String(tvs.length), nTvsLocaisHtml() +
    nBot(N.adicionarTv, nFaz("adicionarTv"), "pri", "plus-square") +
    '<small class="nAjuda">' + esc(N.adicionarTvSub) + '</small>');
  const largo = nLargo();
  return { k: "tv", esq: nCh(N.tvsTitulo, tvs.length > 1 ? N.tvsSub : N.tvsSubUma) + (largo ? locais : ""), html:
    (largo ? "" : locais) +
    nLinhaConta() +
    (menu ? nSecao(fmt(N.menuDaTv, { n: nome }), N.tvAtivaAgora, menu) : "") +
    nTvsContaHtml(false) +
    nSecao(N.ajustes, "", nBl(av,
      EH_CELULAR && !instalado() ? nLin("device-mobile", T.instalarApp, N.instSub, nAct("instalar")) : "",
      '<label class="li">' + ph("squares-four") + '<div><b>' + esc(N.tema) + '</b></div><input type="checkbox" class="sw" id="nTema"' + (nClaro ? " checked" : "") + '></label>',
      nOpcaoTela())) +
    (guia || suporte ? nSecao(N.ajudaSuporte, "", nBl(guia, suporte)) : "") +
    nBot(fmt(N.removerTv, { n: nome }), nFaz("removerTv", st.cred.tvId), "per", "sign-out") };
}

// ---- Entrada e bloqueios ----------------------------------------------------
const nNomeAparelho = (id) => nCampo(T.nomeLabel,
  '<input id="' + id + '" maxlength="40" placeholder="' + esc(T.celPadrao) + '" value="' + esc(st.nomeForm) + '">');
function nVerParear() {
  return { k: "parear", esq: (st.pareando ? "" : nVoltaTopo(nFaz("guia", nConta ? "oi" : "onde"))) + nCh(G.codigo, G.codigoSub), html:
    '<form id="pairForm" autocomplete="off">' + nDigs("codInput", st.codigoForm, T.codLabel) +
    nNomeAparelho("nomeInput") + nErro(st.erroParear) +
    '<button id="pairBtn" type="submit" class="b pri"' + (st.pareando || st.codigoForm.replace(/\D/g, "").length !== 6 ? " disabled" : "") + '>' + ph(st.pareando ? "circle-notch" : "television-simple", 0, st.pareando ? "gira" : "") + esc(st.pareando ? T.confirmandoTitulo : T.conectarBtn) + '</button></form>' +
    '<small>' + esc(T.conectarDica) + '</small>' + nFim(nBot(N.lerQr, nFaz("qr"), "", "qr-code"), st.pareando ? "" : nBotaoEntrar(), nBot(N.votarCod, nAct("tab-grupo"), "", "cards")) };
}
const nTvIcone = (id, icone, x) => nTvLisa(id, '<span class="' + (x || "") + '">' + ph(icone, 1) + '</span>');
function nGuarda(k, icone, t, d, extra, tv) {
  // No Duo aberto/mesa o texto e as acoes vao para o painel principal; o
  // cartao da esquerda fica so com o simbolo do estado.
  return { k, tv: tv || nTvIcone(k, icone), warn: true, esq: "", html: nCh(t, d) + (extra || "") };
}
// O que cada situacao da conexao mostra; null = seguir para a tela normal.
function nBloqueio(s) {
  const tentar = nFim(nBot(T.tentarAgora, nAct("reconectar"), "pri", "arrow-clockwise"));
  if (st.wsStatus === "substituido") return nGuarda("outra-aba", "device-mobile", T.outraAbaTitulo, T.outraAbaSub, nFim(nBot(T.reconectarAqui, nAct("reconectar"), "pri")));
  if (s.status === "pendente") return nPendente(s);
  if (st.wsStatus === "offline") return nGuarda("offline", "wifi-slash", T.offlineTitulo, T.offlineSub, nBl(nLin("power", N.tvLigada, N.tvLigadaSub), nLin("wifi-high", N.net, N.netSub)) + tentar);
  if (s.status === "restrito") {
    const t = s.tela || (s.estado && s.estado.tela);
    if (t === "pin") return nGuarda("pin", "lock-key", T.pinTitulo, T.pinSub, "", nTvLisa("pin", ph("lock-key", 1) + '<div class="pinos">' + [0, 1, 2, 3].map((i) => '<i style="animation-delay:' + i * 350 + 'ms"></i>').join("") + '</div>'));
    if (t === "infantil") return nGuarda("infantil", "balloon", T.infantilTitulo, T.infantilSub, nFim(nBot(T.abrirDiario, nFaz("aba", "diario"), "pri", "notebook")));
    return nGuarda("escolha", "users-three", T.escolhaTitulo, T.escolhaSub);
  }
  if (s.status === "pausado_perfil") return nGuarda("outro-perfil", "users-three", T.pausadoPerfilTitulo, T.pausadoPerfilSub);
  if (s.tvOnline === 0) return nGuarda("tv-fora", "power", T.tvDesconectadaTitulo, T.tvDesconectadaSub);
  return null;
}

// ---- Folhas e chamado -------------------------------------------------------
const nFolhaHtml = (id, rot, x) => '<div class="cam" id="cam-' + id + '"><div class="veu" data-n="fecha"></div><div class="folha" id="folha-' + id + '" role="dialog" aria-modal="true" tabindex="-1" aria-label="' + esc(rot) + '">' + x + '</div></div>';
function nCamada(e) {
  if (st.chamado && nAtivo()) {
    const m = st.chamado.motivo, editor = m === "chamar_editor", aqui = editor && !!nChave(), local = !aqui && (editor || m === "chamar_grupo");
    const icone = { chamar_busca: "keyboard", convite_sala: "users-three", chamar_grupo: "cards", convite_grupo: "cards", chamar_resenha: "notebook", chamar_diario: "notebook", chamar_editor: "list-dashes" }[m] || "bell-ringing";
    const rot = aqui ? N.canais : local ? (editor ? T.editorLocal : T.votacaoLocal) : T.tvChamando;
    return '<div class="cam" id="cam-chamado"><div class="chamado" role="status"><div class="lado" style="gap:14px"><span class="selao">' + ph(icone, 1) + '</span><div><small>' + esc(st.snap.nomeTv || T.tvPadrao) + '</small><b style="font-size:17px">' + esc(rot) + '</b></div></div>' +
      (local ? '<form id="votacaoLocal"><label class="campo"><input id="enderecoLocal" required autocomplete="off" autocapitalize="none" spellcheck="false" aria-label="' + esc(rot) + '" placeholder="192.168.1.10:12345/abcdefgh"></label><button class="b pri" type="submit">' + esc(T.entrarSala) + '</button></form>' : "") +
      (aqui ? nBot(N.canais, nFaz("chamadoCanais"), "pri", "list-dashes") : "") + nBot(T.fecharAviso, nAct("fechar-chamado"), local || aqui ? "" : "cla") + '</div></div>';
  }
  if (st.instalar) return nInstalacao();
  if (st.ajAvisos && st.prefs) {
    const { tipos, silencio } = st.prefs;
    const nomeAvisos = fmt(N.avisosDaTv, { n: st.snap?.nomeTv || st.cred?.nomeTv || T.tvPadrao });
    const li = (k, icone, rot, on) => '<label class="li" style="min-height:54px">' + ph(icone) + '<div><b>' + esc(rot) + '</b></div><input type="checkbox" class="sw" data-pref="' + k + '"' + (on ? " checked" : "") + '></label>';
    const hora = (k, rot) => '<label class="lado">' + esc(rot) + '<input type="time" class="hora" data-pref="' + k + '" value="' + paraHora(silencio[k]) + '"></label>';
    return nFolhaHtml("avisos", nomeAvisos, '<h2>' + esc(nomeAvisos) + '</h2>' + nBl(li("texto", "keyboard", T.avTexto, tipos.texto), li("convites", "users-three", T.avConvites, tipos.convites), li("votacao", "cards", T.avVotacao, tipos.votacao), li("resenha", "notebook", T.avResenha, tipos.resenha)) +
      nBl(li("detalhes", "eye", T.avDetalhes, st.detalhes), li("silencio", "bell", T.avSilencio, silencio)) + (silencio ? '<div class="entre">' + hora("ini", T.avDas) + hora("fim", T.avAs) + '</div>' : "") +
      nBot(T.pronto, nAct("avisos-fechar"), "pri") + nBot(T.avTestar, nAct("avisos-teste"), "", "paper-plane-right") + nBot(T.avDesligar, nAct("avisos-desligar"), "per"));
  }
  if (nFolha === "filme" && nFilme && nOnline()) return nVerFilme();
  if (nFolha === "nuvio") return nFolhaConta();
  if (nFolha === "tv-remover-conta") return nVerRemoverTvConta();
  if (nFolha === "tvs-add") return nVerTvsAdicionar();
  if (nFolha === "qr") return nVerQr();
  if (nFolha === "canal") return nFolhaCanal();
  if (nFolha === "faixas" && nTelaTv() === "player") return nFolhaHtml("faixas", N.faixas,
    '<div class="entre"><h2>' + esc(N.faixas) + '</h2>' + nTecla("x", N.voltar, nFaz("fecha"), "pq") + '</div>' + nListas(e));
  if (nFolha === "sair" && st.cred) {
    const remocao = nVerRemoverTv();
    if (remocao) return remocao;
    // A TV escolhida pode ter saido em outra aba. Nao caia na confirmacao
    // generica da TV ativa, que removeria um vinculo diferente do pedido.
    if (nTvsUi.remover) { nTvsUi.remover = ""; nFolha = ""; return ""; }
    return nFolhaHtml("sair", T.desconectarTv, '<div class="ch"><h2>' + esc(fmt(N.sairTit, { n: st.cred.nomeTv || T.tvPadrao })) + '</h2><p>' + esc(N.sairSub) + '</p></div>' +
      nBot(T.desconectarTv, nAct("desconectar"), "per", "sign-out") + nBot(N.voltar, nFaz("fecha")));
  }
  return "";
}
function nFecha() {
  if (nFolha === "tv-remover-conta") {
    if (nTvsUi.remocaoConta?.enviando) return;
    nFolha = nTvsUi.remocaoConta?.volta || ""; nTvsUi.remocaoConta = null;
    render(); return;
  }
  if (st.chamado && nAtivo()) return;
  if (nTvsUi.ocupado === "vincular") return;
  if (st.instalar) { recusarInstalar(); return; }
  if (nFolha === "nuvio") nCancelarLogin();
  st.ajAvisos = false; nFolha = ""; nFilme = null; nParaCam();
  nTvsUi.alvo = null; nTvsUi.codigo = ""; nTvsUi.erro = ""; nTvsUi.remover = ""; nTvsUi.mostrarCodigo = false; nTvsUi.origem = "";
  render();
}

// ---- Montagem ---------------------------------------------------------------
const N_ABAS = [["agora", "play-circle"], ["buscar", "magnifying-glass"], ["juntos", "users-three"], ["diario", "notebook"], ["tv", "television-simple"]];
const nAba = () => (st.tab === "grupo" ? "juntos" : st.tab === "controle" ? nSub : "diario");
function nSelecionarAba(a) {
  nSairAio();
  nFolha = ""; nPag = ""; nVezPag++; nOutra = null; nOcupado = ""; nRuim = "";
  if (a === "juntos") {
    st.tab = "grupo";
    if (st.grupo.bilhete && st.grupo.wsStatus === "idle" && (!st.cred ||
        (nAtivo() && st.grupo.perfil === (st.snap.perfil || 1)))) conectarGrupoWs();
  }
  else if (a === "diario") {
    st.tab = "resenha";
    carregarResumoDiario();
    const l = titulosDisponiveisResenha(), id = st.resenha.imdbAtivo || (l[0] && l[0].imdb) || "";
    if (id) { st.resenha.imdbAtivo = id; if (st.resenha.carregadoImdb !== id) carregarResenhaServidor(id); }
  } else {
    st.tab = "controle"; nSub = a;
  }
}
function nIr(a) {
  nSelecionarAba(a);
  if (a === "buscar" && nTelaTv() === "home" && st.snap.tvOnline !== 0) nCmd("abrir_busca");
  render();
}
// O celular acompanha a TV: abre a busca com ela e volta quando ela sai.
function nSegue() {
  const t = nTelaTv(), e = nEstado();
  if (t && t !== nTelaAnt) {
    if (t === "busca" && nSub === "agora") nSub = "buscar";
    else if (nTelaAnt === "busca" && nSub === "buscar") nSub = "agora";
    if (nFolha === "faixas") nFolha = "";
    nTelaAnt = t;
  }
  if (st.chamado !== nChamadoAnt) {
    nChamadoAnt = st.chamado;
    if (st.chamado && st.tab === "controle") nSub = st.chamado.motivo === "chamar_busca" ? "buscar" : "agora";
  }
  if (t === "player" && nImdb(e.imdb)) nUltimo = { imdb: e.imdb, titulo: e.titulo, perfil: st.snap.perfil };
}
function nVista(s) {
  const e = nEstado();
  if (nTvsUi.ocupado === "vincular" && nTvsUi.alvo) return nVincularEspera();
  if (nPerguntarAvisos()) return nOfertaAvisos();
  if (!st.cred) return st.tab === "grupo" ? nVerGrupo() : nPrimeira();
  if (st.codigoUrl && !st.substituirConfirmado) return nTrocar();
  const guia = nVerGuia();
  if (guia) return guia;
  const fechada = s.status === "restrito" || s.status === "pausado_perfil";
  if (diarioDoDono(s) && st.tab === "resenha") return nVerResenha();
  if (diarioDoDono(s) && st.tab === "letterboxd") return nVerLetterboxd();
  if (nAba() === "tv" && s.status !== "pendente") {
    if (!nPag) { nPrepararAio(); nPrepararTvs(); }
    const pagina = nPag && (nBloqueio(s) || nPagina(e));
    if (!pagina) return nVerTv(s);
    return { ...pagina, esq: nVoltaTopo(nFaz("pag", "")) + pagina.esq };
  }
  if (st.tab === "grupo" && !fechada && s.status !== "pendente") return nVerGrupo();
  const b = nBloqueio(s);
  if (b) return b;
  if (!st.snap) return nGuarda("ligando", "television-simple", T.statusReconectando, "", "", nTvIcone("ligando", "television-simple", "pulsa"));
  if (st.tab === "resenha") return nVerResenha();
  if (st.tab === "letterboxd") return nVerLetterboxd();
  if (e.campoId && nChave()) return nVerCampo(e);
  if (nSub === "buscar") return nVerBusca(s, e);
  const t = nTelaTv();
  if (t === "player") return nVerPlayer(e);
  if ((t === "serie" || t === "detalhe") && e.titulo) return nVerTitulo(e);
  return nVerInicio(e);
}
function nTvDe(v) {
  if (v.tv) return v.tv;
  if (v.k === "aio") return "";
  if (!nAtivo() || nAba() === "tv" && !nLargo() || v.k === "trocar" || v.k === "aprendi") return "";
  if (v.k === "boas-noticias") return nTvLisa("guiado", ph("bell-ringing", 1));
  if (!nEstado().titulo && v.k === "inicio" && nGuia.dica === "olhar") return nTvLisa("guiado", '<h2>Nuvio</h2>', false);
  const e = nEstado(), t = nTelaTv();
  if (nAba() === "buscar" && t === "busca") return nTvLisa("busca", '<div class="tvbusca">' + ph("magnifying-glass") + '<span id="nEco">' + esc(st.textoLocal || T.buscarPlaceholder) + '</span></div>', false);
  if ((nAba() === "agora" || nLargo()) && e.titulo) return nTvArte(e);
  return nLargo() ? nTvIcone("inicio", "television-simple") : "";
}
function nAcende(x) {
  const ls = document.querySelectorAll("#luz i"), url = x ? nFundo(x) : "";
  if (ls.length !== 2 || (ls[nLuz].dataset.u || "") === url) return;
  ls[nLuz].classList.remove("on");
  nLuz ^= 1;
  ls[nLuz].style.backgroundImage = url; ls[nLuz].dataset.u = url; ls[nLuz].classList.toggle("on", !!url);
}
function render() {
  const app = $("app");
  if (!app) return;
  if (nPega) { nDeve = true; return; }
  nSegue();
  nPintarAcento();
  if (nLogin && nFolha !== "nuvio") nCancelarLogin();
  if (nOutra && (nPag !== "conta" || !nAtivo() || nAba() !== "tv")) {
    nOutra = null;
    if (nPag === "conta") nPag = "";
  }
  nAplicarEntrada();
  nAcompanharGuia();
  if (!nPodeOuvir() || (nVoz && nTelaVoz !== nTelaTv())) { nVozParar(); nErroVoz = ""; }
  if (nFilme && (!nOnline() || nFolha !== "filme")) { nFilme = null; if (nFolha === "filme") nFolha = ""; }
  const foco = document.activeElement, fId = foco?.id, fAct = foco?.dataset?.act, endereco = $("enderecoLocal")?.value;
  const lenteAntes = $("lente"), transformAntes = lenteAntes && typeof getComputedStyle === "function" ? getComputedStyle(lenteAntes).transform : "";
  const s = st.snap || { status: "", nomeTv: st.cred?.nomeTv };
  const v = nVista(s), tv = nTvDe(v), aba = nAba(), k = N_ABAS.findIndex((a) => a[0] === aba);
  nManterTela(v.k);
  const abas = !!st.cred && !v.semAbas && s.status !== "pendente", camada = nCamada(nEstado()), preso = camada && !st.chamado ? " inert" : "";
  const perfil = nTvDaConta() && !diarioDoDono(s) && nPerfisConta.get(nPerfilConta());
  const quem = String((!diarioDoDono(s) && (s.perfilNome || perfil?.nome || st.cred?.perfilNome)) || st.cred?.nomeCel || "N").trim() || "N", largo = nLargo();
  const avatar = perfil ? nAvatarConta(perfil) :
    '<span class="pes p1" aria-hidden="true">' + esc(Array.from(quem)[0].toUpperCase()) + '</span>';
  const corpo = (largo ? "" : v.depois ? v.html + v.esq : v.esq + v.html) + (largo ? v.html : "") + (v.pe || "");
  pintar(app, '<header id="topo" class="' + (st.cred ? "" : "fora") + '"' + (s.status === "pendente" || v.k === "trocar" ? " inert" : preso) + '><span id="nMarcaApp">' + N_MARCA + '<span><b>Nuvio</b><span class="nSubMarca">Companion</span></span></span>' +
    '<button id="eu" ' + nFaz("aba", "diario") + ' aria-label="' + esc(N.diario + ", " + quem) + '">' + avatar + '<span id="nNome">' + esc(quem) + '</span></button></header>' +
    '<section id="tv" class="' + (tv ? "" : "fora ") + (aba === "buscar" ? "baixa" : "") + '" aria-label="' + esc(T.naTvAgora) + '">' + tv + '</section>' +
    '<div id="esq"' + preso + '>' + (largo ? '<div class="padrao" id="e-' + esc(v.k) + '">' + v.esq + '</div>' : "") + '</div>' +
    '<main id="palco"' + preso + '><section class="v ' + (abas ? "" : "semaba") + '" id="v-' + esc(v.k) + '" data-id="' + esc(v.k) + '">' + corpo + '</section></main>' +
    '<nav id="abas" class="' + (abas ? "" : "fora") + '" aria-label="' + esc(N.principal) + '"' + preso + '><i id="lente" style="--k:' + Math.max(0, k) + '"></i>' +
    N_ABAS.map((a, i) => '<button ' + nFaz("aba", a[0]) + ' aria-label="' + esc(N[a[0]]) + '" title="' + esc(N[a[0]]) + '" class="' + (i === k ? "on" : "") + '"' + (i === k ? ' aria-current="page"' : "") + '>' + ph(a[1], i === k) + esc(N[a[0]]) + '</button>').join("") + '</nav>' +
    '<div id="camada">' + camada + '</div>');
  nSincronizaAba(abas, k, transformAntes);
  nTempoPar();
  if (endereco && $("enderecoLocal")) $("enderecoLocal").value = endereco;
  nAcende(v.luz || (nAba() === "agora" || nAba() === "buscar" || nAba() === "juntos" ? (nEstado().titulo ? nEstado() : null) : null));
  const folha = nq(".folha");
  if (folha && !folha.contains(document.activeElement)) folha.focus({ preventScroll: true });
  else if (!folha && document.activeElement === document.body) {
    if (fId && $(fId)) $(fId).focus({ preventScroll: true });
    else if (fAct) nq('[data-act="' + CSS.escape(fAct) + '"]')?.focus({ preventScroll: true });
  }
}
function nSincronizaAba(ativo, k, transformAntes) {
  if (!ativo || k < 0) { nKVisual = -1; return; }
  if (nKVisual >= 0 && k !== nKVisual) nAnimaAba(nKVisual, k, transformAntes);
  nKVisual = k;
}
function nAnimaAba(de, para, transformAntes, soltou = false) {
  const lente = $("lente");
  if (!lente?.animate || window.matchMedia?.("(prefers-reduced-motion: reduce)").matches) return;
  nAnimacaoLente?.cancel();
  // A mudanca de --k tambem dispara a transicao CSS. Cancela-la deixa a mola
  // do WAAPI conduzir o movimento inteiro, sem um segundo easing por cima.
  lente.getAnimations?.().forEach((a) => a.cancel());
  const vertical = ["fechado", "aberto"].includes(document.documentElement.dataset.duo || "");
  const dist = Math.abs(para - de), meio = de + (para - de) * .55, estica = 1 + Math.min(.18, dist * .045);
  const tf = (p, escala = 1) => vertical ? "translateY(" + p * 100 + "%) scaleY(" + escala + ")" : "translateX(" + p * 100 + "%) scaleX(" + escala + ")";
  const inicio = transformAntes && transformAntes !== "none" ? transformAntes : tf(de);
  const animacao = lente.animate([
    { transform: soltou ? inicio + " scale(1.30)" : inicio, filter: "brightness(1)" },
    { transform: tf(meio, estica) + (soltou ? " scale(.97)" : ""), filter: "brightness(1.1)", offset: .48 },
    { transform: tf(para), filter: "brightness(1)" }
  ], { duration: 360 + dist * 40, easing: "cubic-bezier(.2,.85,.25,1)" });
  nAnimacaoLente = animacao;
  animacao.addEventListener?.("finish", () => { if (nAnimacaoLente === animacao) nAnimacaoLente = null; }, { once: true });
}
function atualizarCabecalho() {
  const el = $("nTvStatusAtual");
  if (!el) return;
  const status = nStatusTvAtual(), perfil = nAtivo() ? st.snap?.perfilNome : "";
  el.textContent = status.detalhe + (perfil ? " · " + fmt(N.perfilTv, { n: perfil }) : "");
  const tag = $("nTvStatusTag");
  if (tag) { tag.textContent = status.rotulo; tag.className = "nTag " + status.cls; }
}

// ---- Toques e gestos --------------------------------------------------------
const nVibra = (n) => navigator.vibrate?.(n || 8);
document.addEventListener("input", (ev) => {
  const id = ev.target.id;
  if (id === "nLink" && nFilme) {
    nFilme.entrada = ev.target.value;
    if (nFilme.erro) { nFilme.erro = ""; render(); }
  }
  if (id === "query") {
    if ($("nEco")) $("nEco").textContent = ev.target.value || T.buscarPlaceholder;
    if (nVoz || nErroVoz) { nVozParar(); nErroVoz = ""; render(); }
  }
  if (id !== "codInput" && id !== "gCodInput" && id !== "nQrCod" && id !== "nContaCod" && id !== "nTvCod") return;
  const d = ev.target.value.replace(/\D/g, ""), c = ev.target.parentNode.querySelectorAll("span");
  c.forEach((x, i) => { if (x.textContent !== (d[i] || "")) x.innerHTML = d[i] ? "<b>" + d[i] + "</b>" : ""; x.className = i === d.length ? "f" : ""; });
});
document.addEventListener("change", (ev) => {
  if (ev.target.id === "nAcesa") {
    nAcesa = ev.target.checked;
    try { localStorage.setItem(CHAVE_ACESA, nAcesa ? "1" : "0"); } catch {}
    render(); return;
  }
  if (ev.target.id !== "nTema") return;
  nClaro = ev.target.checked;
  nTema(nClaro);
  try { localStorage.setItem(CHAVE_TEMA, nClaro ? "claro" : ""); } catch {}
});
document.addEventListener("keydown", (ev) => {
  if (ev.key === "Escape" && nPega?.tipo === "abas") { nCancelarAba(); return; }
  if (ev.key === "Escape") { nVozParar(); nFecha(); }
  if (ev.key === "Enter" && ev.target.id === "nQrCod" && nQr.cod.length === 6) nUsaCodigo(nQr.cod);
  if (ev.key === "Enter" && ev.target.id === "nTvCod" && nTvsUi.codigo.length === 6) nVincularTvCodigo();
  if (ev.key === "Enter" && ev.target.id === "nLink") nEnviarFilme();
  if (ev.key === "Enter" && ev.target.id === "query") ev.target.blur();
  if (ev.target.id === "nScrub" && (ev.key === "ArrowLeft" || ev.key === "ArrowRight")) { ev.preventDefault(); nBusca((Number(st.posLocal) || 0) + (ev.key === "ArrowLeft" ? -10 : 10)); }
});
document.addEventListener("click", (ev) => {
  const b = ev.target.closest?.("[data-n]");
  // O clique sintetico do fim do arrasto pode apontar para o botao inicial.
  // Um clique de teclado ou leitor de tela (detail 0) segue o caminho normal.
  if (nCliqueAba && ev.detail && ev.timeStamp - nCliqueAba < 550 && ev.target.closest?.("#abas")) {
    nCliqueAba = 0; ev.preventDefault(); return;
  }
  if (nVoz && ev.target.closest?.("[data-quick]")) { nVozParar(); render(); }
  if (ev.target.closest?.("button,label")) nVibra();
  if (!b || b.disabled) return;
  const f = b.dataset.n, v = b.dataset.v;
  if (f === "guia") nAvancar(v);
  else if (f === "atalhoGuia") { nFimGuia(); nIr(v); }
  else if (f === "voz") nVozIniciar();
  else if (f === "filme") { nMostrarFilme({ titulo: "", imdb: "", manual: true }); render(); $("nLink")?.focus(); }
  else if (f === "enviarFilme") nEnviarFilme();
  else if (f === "diarioLer") { carregarResumoDiario(); render(); }
  else if (f === "aba") nIr(v);
  else if (f === "fecha") nFecha();
  else if (f === "folha") { nFolha = v; render(); }
  else if (f === "continuar" && nUltimo) { if (nCmd("assistir", { imdb: nUltimo.imdb })) dizer(fmt(N.continuar, { n: nUltimo.titulo })); }
  else if ((f === "legenda" || f === "audio") && nCmd(f, { valor: v || "off" })) { st.snap.estado[f] = v; render(); }
  else nFuncao(f, v);
});
// A carta sai voando antes de o voto seguir; se o voto for recusado, ela volta.
document.addEventListener("click", (ev) => {
  const b = ev.target.closest?.('[data-act="g-votar"]'), c = nq(".pilha .carta");
  if (!b || b.disabled || !c || st.grupo.wsStatus !== "online" || window.matchMedia?.("(prefers-reduced-motion: reduce)").matches) return;
  const r = c.getBoundingClientRect(), x = c.cloneNode(true), voto = Number(b.dataset.voto), de = getComputedStyle(c).transform;
  x.removeAttribute("id"); x.classList.add("nVoa");
  Object.assign(x.style, { left: r.left + "px", top: r.top + "px", right: "auto", bottom: "auto", width: r.width + "px", height: r.height + "px", transform: "none", animation: "none" });
  document.body.append(x);
  const fim = voto === 2 ? "translateY(-900px) scale(.9)" : "translate(" + (voto ? 520 : -520) + "px,40px) rotate(" + (voto ? 28 : -28) + "deg)";
  x.animate([{ transform: de.includes("matrix") && nVoto.giro ? "rotate(" + nVoto.giro + "deg)" : "none", opacity: 1 }, { transform: fim, opacity: 0 }], { duration: 380, easing: "cubic-bezier(.3,0,.8,.6)" }).finished.finally(() => x.remove());
  nVibra(14);
  nVoto = { id: b.dataset.carta, snap: st.grupo.snap };
  setTimeout(render, 0);
}, true);

function nPinta() {
  const b = $("progBar"), dur = Number(nEstado().dur) || 0;
  if (!b || !dur) return;
  const p = Math.min(dur, Number(nPega && nPega.tipo === "scrub" ? nPega.pos : st.posLocal) || 0), t = fmtTempo(p), pct = 100 * p / dur + "%";
  b.style.width = pct;
  $("progCur").textContent = t; $("nResta").textContent = fmt(N.faltam, { t: fmtTempo(dur - p) });
  $("nBalao").textContent = t; $("nBalao").style.left = pct;
  $("nScrub").setAttribute("aria-valuenow", Math.round(p)); $("nScrub").setAttribute("aria-valuetext", t);
}
function nBusca(pos) {
  const e = nEstado();
  pos = Math.round(Math.max(0, Math.min(Number(e.dur) || 0, pos)));
  if (!nCmd("seek", { pos })) return;
  e.pos = pos; st.posLocal = pos; st.posBaseEm = Date.now();
  nPinta();
  dizer(fmt(N.tvEm, { t: fmtTempo(pos) }));
}
function nSolta() { nPega = null; if (nDeve) { nDeve = false; render(); } }

// A lente le apenas a tipografia das cinco abas. Nao captura a pagina nem
// os campos da TV. A faixa e o mapa de refracao sao calculados uma vez por
// gesto. Em movimento muda somente o deslocamento da faixa sob a lente.
function nLupaAba(p) {
  if (p.reduz || window.matchMedia?.("(prefers-reduced-transparency: reduce)").matches ||
      window.matchMedia?.("(forced-colors: active)").matches || !document.fonts?.check("22px Ph")) return null;
  const criar = (w, h) => {
    const c = document.createElement("canvas");
    c.width = w; c.height = h;
    return c;
  };
  const v = p.vertical, r = p.limites, d = Math.min(3, Math.max(2, Math.round(window.devicePixelRatio || 1)));
  const w = Math.round(v ? r.width + 18 : p.passo + 20), h = Math.round(v ? p.passo + 32 : r.height + 16);
  const largura = w*d, altura = h*d, margem = 12;
  const faixa = criar(Math.ceil((r.width + 2*margem)*d), Math.ceil((r.height + 2*margem)*d));
  const lente = criar(largura, altura);
  const f = faixa.getContext("2d", {willReadFrequently:true}), ctx = lente.getContext("2d");
  if (!f?.roundRect || !ctx) return null;
  f.scale(d, d); f.translate(margem, margem);
  const claro = document.documentElement.dataset.tema === "claro";
  const material = f.createLinearGradient(0, 0, v ? r.width : 0, v ? 0 : r.height);
  material.addColorStop(0, claro ? "#ffffff" : "#343437");
  material.addColorStop(.48, claro ? "#f9f9fb" : "#414144");
  material.addColorStop(1, claro ? "#eeeeef" : "#303034");
  f.fillStyle = material;
  f.roundRect(0, 0, r.width, r.height, Math.min(r.width, r.height)/2); f.fill();
  const acento = document.documentElement.style.getPropertyValue("--acento");
  f.fillStyle = acento ? getComputedStyle(p.barra).getPropertyValue("--marca").trim() : claro ? "#145bca" : "#619dff";
  f.textAlign = "center"; f.textBaseline = "middle";
  p.botoes.forEach((botao, i) => {
    const b = botao.getBoundingClientRect(), icone = botao.querySelector(".i");
    const x = b.left - r.left + b.width/2, y = b.top - r.top + b.height/2;
    f.font = (v ? "22px " : "23px ") + (icone.classList.contains("f") ? "PhF" : "Ph");
    f.fillText(icone.textContent, x, y - (v ? 0 : 9));
    if (!v) { f.font = "650 11px Inter,system-ui"; f.fillText(N[N_ABAS[i][0]], x, y + 13, b.width-3); }
  });
  const pixels = f.getImageData(0, 0, faixa.width, faixa.height).data;
  const saida = ctx.createImageData(largura, altura), rgba = saida.data;
  const mapa = new Int32Array(largura*altura), desvio = new Int32Array(mapa.length);
  const raio = Math.min(largura, altura)/2;
  for (let i = 0; i < mapa.length; i++) {
    const x = i % largura + .5 - largura/2, y = Math.floor(i/largura) + .5 - altura/2;
    const dx = Math.max(0, Math.abs(x) - largura/2 + raio);
    const dy = Math.max(0, Math.abs(y) - altura/2 + raio);
    const t = Math.min(1, Math.hypot(dx,dy)/raio), borda = Math.max(0, (t-.64)/.36) ** 2;
    // Centro ampliado, extremidades curvadas e cores separadas so no aro.
    const eixo = .85 + .11*t*t - (v ? .56 : .32)*borda, transversal = .89 + .25*t*t - .08*borda;
    mapa[i] = 4 * (Math.round(x*(v ? transversal : eixo)) + faixa.width * Math.round(y*(v ? eixo : transversal)));
    desvio[i] = 4 * (Math.round(x*.043*borda) + faixa.width * Math.round(y*.043*borda));
  }
  lente.style.width = w + "px"; lente.style.height = h + "px";
  lente.setAttribute("aria-hidden", "true");
  p.lente.appendChild(lente);
  p.lente.classList.add("amplia");
  return () => {
    const meio = p.inicio + p.pos * p.passo;
    const cx = Math.round((margem + (v ? r.width/2 : meio-r.left))*d);
    const cy = Math.round((margem + (v ? meio-r.top : r.height/2))*d);
    const centro = 4*(cy*faixa.width + cx);
    for (let i = 0, j = 0; i < mapa.length; i++, j+=4) {
      const a = centro + mapa[i], b = desvio[i];
      rgba[j] = pixels[a-b]; rgba[j+1] = pixels[a+1]; rgba[j+2] = pixels[a+b+2];
      rgba[j+3] = pixels[a+3];
    }
    ctx.putImageData(saida, 0, 0);
  };
}
let nCliqueAba = 0;
function nPegarAba(el, base) {
  const barra = el.closest("#abas"), lente = $("lente");
  if (!barra || !lente || barra.inert || barra.classList.contains("fora")) return null;
  const botoes = [...barra.querySelectorAll("button[data-n=aba]")];
  if (botoes.length !== N_ABAS.length) return null;
  // Medir os centros uma vez tambem cobre a altura adaptativa da lateral.
  const r = botoes[0].getBoundingClientRect(), b = botoes[1].getBoundingClientRect();
  const vertical = Math.abs(b.top - r.top) > Math.abs(b.left - r.left);
  const passo = vertical ? b.top - r.top : b.left - r.left;
  if (passo <= 0) return null;
  const p = { ...base, tipo:"abas", el, barra, lente, botoes, vertical, passo, alvo:-1,
    inicio: vertical ? r.top + r.height / 2 : r.left + r.width / 2, limites: barra.getBoundingClientRect(),
    reduz: !!window.matchMedia?.("(prefers-reduced-motion: reduce)").matches };
  p.espera = setTimeout(() => { if (nPega === p) nMoverAba(p, p.x, p.y); }, 145);
  return p;
}
function nMoverAba(p, x, y) {
  if (!p.arrasta) {
    clearTimeout(p.espera);
    p.arrasta = true;
    nAnimacaoLente?.cancel();
    p.lente.getAnimations?.().forEach(a => a.cancel());
    p.barra.classList.add("deslizando");
    try { p.pintar = nLupaAba(p); } catch { /* A lente CSS funciona sem canvas. */ }
  }
  const r = p.limites, margem = 18;
  const dentro = x >= r.left - margem && x <= r.right + margem && y >= r.top - margem && y <= r.bottom + margem;
  const pos = Math.max(0, Math.min(p.botoes.length - 1, ((p.vertical ? y : x) - p.inicio) / p.passo));
  const alvo = dentro ? Math.round(pos) : -1;
  if (alvo !== p.alvo) {
    p.botoes[p.alvo]?.classList.remove("previa");
    p.botoes[alvo]?.classList.add("previa");
    if (alvo >= 0 && p.alvo >= 0) nVibra(5);
    p.alvo = alvo;
  }
  // O vidro segue o dedo entre centros. A aba, o foco e os comandos da TV
  // so mudam ao soltar. Sair da barra devolve a lente a aba de origem.
  p.pos = !dentro ? Math.max(0, nKVisual) : p.reduz ? alvo : pos;
  const eixo = p.vertical ? "Y" : "X";
  p.lente.style.transform = "translate" + eixo + "(" + (100 * p.pos) + "%)";
  if (p.pintar && !p.quadro) p.quadro = requestAnimationFrame(() => {
    p.quadro = 0;
    if (nPega === p) p.pintar();
  });
}
function nLargarAba(p, ev) {
  clearTimeout(p.espera);
  const solta = ev?.type === "pointerup";
  if (!p.arrasta) return;
  if (solta) nMoverAba(p, ev.clientX, ev.clientY);
  nCliqueAba = ev?.timeStamp || performance.now();
  const alvo = solta && p.alvo >= 0 && !p.barra.inert && !st.chamado && !nFolha ? p.alvo : -1;
  const de = p.lente.style.transform;
  if (p.quadro) cancelAnimationFrame(p.quadro);
  if (p.pintar) {
    p.lente.classList.remove("amplia");
    p.lente.replaceChildren();
  }
  p.botoes[p.alvo]?.classList.remove("previa");
  p.lente.style.removeProperty("transform");
  p.barra.classList.remove("deslizando");
  const final = alvo < 0 ? nKVisual : alvo;
  if (alvo >= 0 && N_ABAS[alvo][0] !== nAba()) {
    nKVisual = alvo;
    nPega = null; nDeve = false;
    nIr(N_ABAS[alvo][0]);
  }
  if (final >= 0 && (p.pintar || Math.abs(p.pos - final) > .01)) nAnimaAba(p.pos, final, de, !!p.pintar);
}
function nCancelarAba() {
  if (nPega?.tipo !== "abas") return;
  nLargarAba(nPega, null); nSolta();
}
document.addEventListener("lostpointercapture", ev => {
  if (nPega?.tipo === "abas" && nPega.id === ev.pointerId) nCancelarAba();
});
document.addEventListener("contextmenu", ev => {
  if (ev.target.closest?.("#abas")) ev.preventDefault();
});
window.addEventListener?.("blur", nCancelarAba);
document.addEventListener("pointerdown", (ev) => {
  if (nPega || ev.button || ev.isPrimary === false) return;
  nCliqueAba = 0;
  const aba = ev.target.closest?.("#abas button[data-n=aba]");
  const s = ev.target.closest?.("#nScrub"), c = ev.target.closest?.(".pilha .carta:first-child"), f = ev.target.closest?.(".folha"), a = ev.target.closest?.(".alca");
  const base = { id: ev.pointerId, x: ev.clientX, y: ev.clientY, t: ev.timeStamp };
  if (aba) nPega = nPegarAba(aba, base);
  else if (s) { nPega = { ...base, tipo: "scrub", el: s, pos: st.posLocal }; s.classList.add("pega"); nMove(ev); }
  else if (c) nPega = { ...base, tipo: "carta", el: c };
  else if (a) { nPega = { ...base, tipo: "canal", el: a.parentNode }; a.parentNode.classList.add("leva"); }
  else if (f && f.scrollTop <= 0 && !ev.target.closest("button,input,label,select,a")) nPega = { ...base, tipo: "folha", el: f };
  if (nPega) try { nPega.el.setPointerCapture(ev.pointerId); } catch {}
});
function nMove(ev) {
  const p = nPega;
  if (!p || ev.pointerId !== p.id) return;
  const dx = ev.clientX - p.x, dy = ev.clientY - p.y;
  if (p.tipo === "abas") {
    if (p.arrasta || Math.hypot(dx, dy) >= 5) nMoverAba(p, ev.clientX, ev.clientY);
  } else if (p.tipo === "scrub") {
    const r = p.el.getBoundingClientRect();
    p.pos = Math.max(0, Math.min(1, (ev.clientX - r.left) / r.width)) * (Number(nEstado().dur) || 0);
    nPinta();
  } else if (p.tipo === "carta") {
    p.el.style.transform = "translate(" + dx + "px," + dy * 0.5 + "px) rotate(" + dx * 0.06 + "deg)";
    nq(".sim", p.el).style.opacity = Math.max(0, dx / 90); nq(".nao", p.el).style.opacity = Math.max(0, -dx / 90);
  } else if (p.tipo === "canal") nMoveCanal(p, ev);
  else if (p.tipo === "folha") {
    if (dy <= 0) return;
    p.el.style.animation = "none";
    p.el.style.transform = "translateY(" + dy + "px)";
  }
}
document.addEventListener("pointermove", nMove);
// A folha rola sozinha (touch-action:pan-y). Puxar para baixo do topo e' gesto
// nosso: sem isto o navegador fica com o toque e cancela o ponteiro.
document.addEventListener("touchmove", (ev) => {
  if (nPega?.tipo === "folha" && ev.cancelable && ev.touches[0]?.clientY > nPega.y) ev.preventDefault();
}, { passive: false });
function nLarga(ev) {
  const p = nPega;
  if (!p || ev.pointerId !== p.id) return;
  const dx = ev.clientX - p.x, dy = ev.clientY - p.y, vale = ev.type === "pointerup";
  if (p.tipo === "abas") nLargarAba(p, ev);
  else if (p.tipo === "scrub") {
    p.el.classList.remove("pega");
    nPega = null;
    if (vale) nBusca(p.pos); else nPinta();
  } else if (p.tipo === "carta") {
    const rapido = Math.abs(dx) / Math.max(1, ev.timeStamp - p.t) > 0.6 && Math.abs(dx) > 24;
    nPega = null;
    const b = vale && (Math.abs(dx) > 90 || rapido) && nq('[data-act="g-votar"][data-voto="' + (dx > 0 ? 1 : 0) + '"]');
    if (b) { nVoto.giro = dx * 0.06; b.click(); }
    else {
      p.el.animate([{ transform: p.el.style.transform }, { transform: "none" }], { duration: 450, easing: "cubic-bezier(.2,1.2,.3,1)" });
      p.el.style.transform = "none"; nq(".sim", p.el).style.opacity = 0; nq(".nao", p.el).style.opacity = 0;
    }
  } else if (p.tipo === "canal") nSoltaCanal(p);
  else {
    nPega = null;
    if (vale && dy > 90) nFecha();
    else { p.el.animate([{ transform: p.el.style.transform }, { transform: "none" }], { duration: 400, easing: "cubic-bezier(.2,1.2,.3,1)" }); p.el.style.transform = ""; }
  }
  nSolta();
}
document.addEventListener("pointerup", nLarga);
document.addEventListener("pointercancel", nLarga);

// iPhone Duo e telas largas: fechado, aberto e na mesa.
function nMede() {
  nCancelarAba();
  const w = window.innerWidth || 0, h = window.innerHeight || 0, a = document.activeElement;
  if (!w || (/^(INPUT|TEXTAREA)$/.test(a?.tagName || "") && w === nMede.w)) return;
  // O Safari do Duo pode ampliar o layout ate a borda por baixo da barra lateral.
  if (nMede.w !== w) document.documentElement.style?.setProperty("--janela", w + "px");
  nMede.w = w;
  // O PWA do Duo pode reportar ponteiro fine; ai os pontos de toque provam a
  // tela de toque. So em aparelho da Apple: notebook com toque nao e Duo.
  const toque = !!window.matchMedia?.("(pointer: coarse)").matches ||
    ((navigator.maxTouchPoints || 0) > 0 && /iPhone|iPad|Macintosh/.test(navigator.userAgent || ""));
  const p = !toque ? "" : w > h ? (w >= 600 && (h >= 480 || w >= 650 && h >= 300) ? "aberto" : "") : w >= 600 ? "mesa" : w >= 440 && w / h > 0.6 ? "fechado" : "";
  if (p === nPose) return;
  nPose = p;
  if (p) document.documentElement.dataset.duo = p; else delete document.documentElement.dataset.duo;
  render();
}
window.addEventListener?.("resize", nMede);
`;
