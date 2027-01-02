// Acentos do Companion. A tabela e as preferencias seguem TEMA_ACENTO,
// W_TEMA e ajustes_sync.inc. O teste compara as 18 entradas com ajustes.c.
export const JS_ACENTO = String.raw`
const N_TEMAS_WEB = ["WHITE","CRIMSON","OCEAN","VIOLET","EMERALD","AMBER",
  "ROSE","GOLD","JADE","ROSE_GOLD","ARCTIC_BLUE","GRAPHITE"];
const N_CORES_FIXAS = [
  ["f4f2ee"], ["d53b45","feb5b1"], ["1276ce","a5cffe"], ["9b54c8","e0b8fe"],
  ["218649","92e0a7"], ["b85a09","ffb88e"], ["c93c87","feafd1"], ["f2cd64"],
  ["83e5bc"], ["f1bdab"], ["88e0f6"], ["a6abb2"], null, null, null, null,
  ["e6d3b5"], ["b2d5b8"], ["c7bbf0"], ["aa5e68","fdb4bc"], ["038191","89d9e8"], ["6468d9","bec6fe"],
];
function nAcentoFixo(tema) {
  const par = N_CORES_FIXAS[tema];
  if (!par) return null;
  return { acento: par[0], acentoTinta: par[1] ? "ffffff" : "0b0c0e", acentoMarca: par[1] || par[0] };
}
function nTemaConta(blob) {
  const c = blob?.c_settings_v1?.values?.c_selected_theme;
  // Os modos exclusivos do nativo nao apagam a ultima escolha do web.
  if (Number.isInteger(c) && c >= 12 && c < 24) return c;
  const w = blob?.features?.theme_settings?.selected_theme ?? blob?.selected_theme;
  const i = N_TEMAS_WEB.indexOf(w?.value ?? w);
  return i >= 0 ? i : Number.isInteger(c) && c >= 0 && c < 12 ? c : -1;
}

// Sem uma TV publicando a paleta, aplica a receita de corviva.c a uma
// miniatura local. O matiz vencedor e ajustado em OKLCH com o mesmo limite
// de contraste do botao da TV. Nenhum pixel ou historico vai para o Worker.
const nLinear = v => v <= .04045 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4;
const nHexCor = rgb => rgb.map(v => Math.round(v * 255).toString(16).padStart(2, "0")).join("");
function nMatiz([r,g,b]) {
  const l = Math.cbrt(.4122214708*r + .5363325363*g + .0514459929*b);
  const m = Math.cbrt(.2119034982*r + .6806995451*g + .1073969566*b);
  const s = Math.cbrt(.0883024619*r + .2817188376*g + .6299787005*b);
  const x = 1.9779984951*l - 2.428592205*m + .4505937099*s;
  const y = .0259040371*l + .7827717662*m - .808675766*s;
  return [Math.atan2(y,x), Math.hypot(x,y)];
}
function nLch(L, C, h) {
  for (let passo = 0; passo <= 60; passo++, C *= .96) {
    if (passo === 60) C = 0;
    const x = C * Math.cos(h), y = C * Math.sin(h);
    const l = (L + .3963377774*x + .2158037573*y) ** 3;
    const m = (L - .1055613458*x - .0638541728*y) ** 3;
    const s = (L - .0894841775*x - 1.291485548*y) ** 3;
    const rgb = [4.0767416621*l - 3.3077115913*m + .2309699292*s,
      -1.2684380046*l + 2.6097574011*m - .3413193965*s, -.0041960863*l - .7034186147*m + 1.707614701*s];
    if (rgb.every(v => v >= -.001 && v <= 1.001)) return rgb.map(v =>
      Math.min(1, Math.max(0, v <= .0031308 ? 12.92*v : 1.055*v**(1/2.4)-.055)));
  }
}
function nCorPixels(px) {
  const grupos = Array.from({length:24}, () => [0,0,0,0]);
  let total = 0, comCor = 0;
  for (let i=0; i<px.length; i+=4) {
    if (px[i+3] < 200) continue;
    total++;
    const r=px[i]/255, g=px[i+1]/255, b=px[i+2]/255;
    const v=Math.max(r,g,b), c=v-Math.min(r,g,b);
    if (v < .14 || c < .10) continue;
    comCor++;
    const hue = ((v===r ? (g-b)/c : v===g ? 2+(b-r)/c : 4+(r-g)/c) + 6) % 6;
    let w = Math.max(.005, c*c*(1-1.1*Math.abs(v-.62)));
    if (hue*60 >= 8 && hue*60 <= 42 && c/v >= .18 && c/v <= .64 && v >= .3) w *= .12;
    const a = grupos[Math.floor(hue*4)];
    a[0]+=w; a[1]+=r*w; a[2]+=g*w; a[3]+=b*w;
  }
  if (total < 8 || comCor < total*.04) return null;
  const media = grupos.map((a,i) => a.map((x,k) =>
    x + .5*(grupos[(i+23)%24][k]+grupos[(i+1)%24][k]))).reduce((a,b) => a[0]>=b[0] ? a : b);
  const [h,c] = nMatiz(media.slice(1).map(x => nLinear(x/media[0])));
  if (c < .04) return nAcentoFixo(0);
  const claro = h*180/Math.PI >= 70 && h*180/Math.PI <= 115;
  const C = Math.min(claro ? .16 : .24, Math.max(.08, c*1.15));
  let L = claro ? .86 : .78, rgb = nLch(L,C,h);
  while (!claro && L > .3) {
    const [r,g,b] = rgb.map(nLinear);
    if (1.05/(.2126*r+.7152*g+.0722*b+.05) >= 4.6) break;
    rgb = nLch(L-=.004,C,h);
  }
  const [matiz,croma] = nMatiz(rgb.map(nLinear));
  return { acento:nHexCor(rgb), acentoTinta:claro ? "0b0c0e" : "ffffff",
    acentoMarca:nHexCor(claro ? rgb : nLch(.84, Math.min(.14,croma*.85), matiz)) };
}
async function nCorArte(id, logo, atual) {
  if (!nImdb(id) || typeof Image === "undefined") return null;
  for (const tipo of logo ? ["logo","background","poster"] : ["background","poster"]) {
    if (!atual()) return null;
    const img = new Image();
    img.crossOrigin = "anonymous"; img.referrerPolicy = "no-referrer";
    const timer = setTimeout(() => img.removeAttribute("src"), 7000);
    try {
      img.src = nMeta(tipo, id);
      await img.decode();
      if (!atual()) return null;
      const canvas = document.createElement("canvas");
      canvas.width = 192; canvas.height = 108;
      const ctx = canvas.getContext("2d", {willReadFrequently:true});
      ctx.drawImage(img, 0, 0, 192, 108);
      const cor = nCorPixels(ctx.getImageData(0, 0, 192, 108).data);
      if (cor) return cor;
    } catch {} finally { clearTimeout(timer); }
  }
  return null;
}

const N_COR = "nuvio_companion_acento_v1";
let nCorConta = null, nCorInicial = null;
function nLimparAcentoConta() {
  if (nConta && lerJsonStorage(N_COR)?.chave === nConta.chave) {
    try { localStorage.removeItem(N_COR); } catch {}
  }
  nCorConta = nCorInicial = null;
}
function nRestaurarAcento(s) {
  const salvo = lerJsonStorage(N_COR);
  if (s?.chave && salvo?.chave === s.chave && salvo.principal === true && Number.isInteger(salvo.tema)) {
    nCorInicial = salvo.tema === 15 ? salvo.filme : nAcentoFixo(salvo.tema);
  }
}
function nSalvarCor(c) {
  if (nCorConta !== c || nConta?.temporaria || nConta?.chave !== c.chave) return;
  // Nao reter historico, IDs de filmes, nomes de perfis ou o blob de ajustes.
  const { chave, perfil, tema, filme, em } = c;
  const principal = perfil === nPerfilPrincipal;
  try { localStorage.setItem(N_COR, JSON.stringify({ chave, perfil, tema, filme, em, principal })); } catch {}
}
function nDataCor(valor) {
  const num = Number(valor);
  const ms = Number.isFinite(num) ? (num > 1e12 ? num : num*1000) : Date.parse(valor);
  return Number.isFinite(ms) && ms > 0 && ms < Date.now()+300000 ? ms : 0;
}
async function nUltimaArte(c, s, pedido) {
  // A lista de perfis, por si so, nao confirma a ausencia de PIN (perfis.c).
  const atual = () => c === nCorConta && pedido === c.pedido && !c.tocando && !c.artePendente;
  const travas = await nComConta(s, acesso => nNuvio("/rest/v1/rpc/sync_pull_profile_locks", {}, acesso));
  if (!atual() || !travas.ok || !Array.isArray(travas.dados)) return;
  const trava = travas.dados.filter(p => Number(p?.profile_id || p?.profile_index) === c.perfil);
  if (trava.length !== 1 || trava[0].pin_enabled !== false) return;
  // Somente em Imersiva sem reproducao. Um filme terminado pode ja ter
  // saido de Continuar assistindo, por isso considerar tambem os vistos.
  const ler = (nome, opcoes) => nComConta(s, acesso => nNuvio("/rest/v1/rpc/sync_pull_" + nome,
    { p_profile_id:c.perfil, ...opcoes }, acesso));
  const [progresso, vistos] = await Promise.all([
    ler("watch_progress"), ler("watched_items", { p_page:1, p_page_size:20 }),
  ]);
  if (!atual()) return;
  let ultimo = null;
  for (const r of [progresso, vistos]) {
    if (!r.ok || !Array.isArray(r.dados)) continue;
    for (const p of r.dados) {
      if (r === progresso && !(Number(p?.position_ms ?? p?.position) > 0)) continue;
      const id = /^(tt\d{1,12})(?::\d+:\d+)?$/.exec(p?.content_id)?.[1];
      const em = nDataCor(r === vistos ? p?.watched_at : p?.updated_at ?? p?.last_watched ?? p?.last_watched_at);
      if (id && em > (ultimo?.em || 0)) ultimo = { id, em };
    }
  }
  if (!ultimo || (c.filme && (ultimo.em <= c.em || ultimo.id === c.ultimoId))) return;
  const cor = await nCorArte(ultimo.id, c.logo, atual);
  if (!cor || !atual() || c.em >= ultimo.em) return;
  c.filme = cor; c.em = ultimo.em; c.ultimoId = ultimo.id;
  nSalvarCor(c); nPintarAcento();
}
async function nLerTemaConta(c, s) {
  const pedido = ++c.pedido;
  c.verificado = Date.now();
  const r = await nComConta(s, acesso => nNuvio("/rest/v1/rpc/sync_pull_profile_settings_blob",
    { p_profile_id:c.perfil, p_platform:"tv" }, acesso));
  if (c !== nCorConta || pedido !== c.pedido || !r.ok || !Array.isArray(r.dados)) return;
  const blob = r.dados[0]?.settings_json;
  const tema = nTemaConta(blob), logo = blob?.c_settings_v1?.values?.c_corDaLogoLocal === 1;
  if (c.tema !== tema || c.logo !== logo) {
    c.tema = tema; c.logo = logo;
    if (tema !== 15) { c.em = 0; c.filme = c.artePendente = null; c.ultimoId = c.tocando = ""; }
    nSalvarCor(c);
  }
  nPintarAcento();
  if (tema === 15 && !c.tocando && nPerfisConta.get(c.perfil)?.historico) nUltimaArte(c, s, pedido);
}
function nGuardarCorFilme(c, cor, em) {
  c.filme = { acento:cor.acento, acentoTinta:cor.acentoTinta, acentoMarca:cor.acentoMarca };
  c.em = em;
  nSalvarCor(c);
}
function nAcentoFilme(c, tv) {
  const e = nEstado(), id = nTelaTv() === "player" && nImdb(e.imdb) && (e.tocando || e.pos > 0) ? e.imdb : "";
  const anterior = c.tocando, novo = id !== anterior;
  c.tocando = id;
  if (!id && anterior && c.ultimoId === anterior && c.filme) { c.em = Date.now(); nSalvarCor(c); }
  if (id && e.acentoImersivo === 1 && corValida(e)) {
    c.artePendente = null;
    c.ultimoId = id;
    if (novo || c.filme?.acento !== e.acento || c.filme?.acentoTinta !== e.acentoTinta ||
        c.filme?.acentoMarca !== e.acentoMarca) nGuardarCorFilme(c, e, Date.now());
  } else if (id && novo) {
    // Em TVs antigas o acento pode ser fixo ou de outra ficha. Ao fechar
    // o player a arte continua valendo ate o proximo filme ou cor da TV.
    const pedido = c.artePendente = {};
    const atual = () => c === nCorConta && c.artePendente === pedido;
    nCorArte(id, c.logo, atual).then(cor => {
      if (!atual()) return;
      c.artePendente = null;
      if (!cor) return;
      c.ultimoId = id;
      nGuardarCorFilme(c, cor, Date.now());
      pintarAcento(c.filme);
    });
  } else if (!id && !c.filme && !c.artePendente && tv?.acentoImersivo && corValida(tv)) {
    nGuardarCorFilme(c, tv, c.em);
  }
  return c.filme;
}
function nPintarAcento(atualizar = false) {
  const ativo = nAtivo(), perfilTv = ativo ? Number(st.snap.perfil) || 1 : 0;
  const restrita = ["restrito","pausado_perfil"].includes(st.snap?.status);
  const tv = restrita || (perfilTv && st.cred.acentoPerfil && st.cred.acentoPerfil !== perfilTv) ? null : st.cred;
  const perfil = nPerfilConta();
  if (!nConta || (ativo && !nTvDaConta()) || restrita || !nPerfisConta.has(perfil)) {
    nCorConta = null;
    pintarAcento(!st.cred && nConta ? nCorInicial : tv);
    return;
  }
  if (nCorConta?.perfil !== perfil) {
    const salvo = lerJsonStorage(N_COR);
    const cache = salvo?.chave === nConta.chave && salvo.perfil === perfil ? salvo : null;
    nCorConta = { chave:nConta.chave, perfil, tema:Number.isInteger(cache?.tema) ? cache.tema : -1,
      pedido:0, filme:corValida(cache?.filme) ? cache.filme : null, em:Number(cache?.em) || 0, tocando:"" };
    atualizar = true;
  }
  const c = nCorConta;
  if (atualizar) nLerTemaConta(c, nConta);
  const cor = c.tema === 15 ? nAcentoFilme(c, tv) : nAcentoFixo(c.tema) || tv;
  pintarAcento(cor);
}
`;
