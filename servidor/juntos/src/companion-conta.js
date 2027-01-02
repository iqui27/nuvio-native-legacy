// Conta do proprio Companion. O Worker so entrega a configuracao PUBLICA
// do cliente. Nenhuma credencial do servidor e usada como alternativa.
export const ORIGEM_NUVIO = "https://api.nuvio.tv";
export function chavePublicaNuvio(valor) {
  if (typeof valor !== "string" || valor.length > 2048) return "";
  if (/^sb_publishable_[A-Za-z0-9_-]{20,}$/.test(valor)) return valor;
  if (!/^[\w-]+\.[\w-]+\.[\w-]+$/.test(valor)) return "";
  // O app nativo tambem suporta a antiga chave publica de projeto (role anon).
  try {
    const p = JSON.parse(atob(valor.split(".")[1].replace(/-/g, "+").replace(/_/g, "/")));
    return p.role === "anon" && !p.sub && !p.session_id ? valor : "";
  } catch { return ""; }
}

export const JS_CONTA = String.raw`
const NUVIO_WEB = "https://nuvio.tv/tv-login";
const A = {
  entrar: nLocal("Entrar com Nuvio", "Sign in with Nuvio", "Entrar con Nuvio"),
  conta: nLocal("Conta Nuvio", "Nuvio account", "Cuenta Nuvio"),
  sincronizar: nLocal("Veja suas TVs e os perfis dos seus apps.", "See your TVs and profiles from your apps.", "Ve tus TVs y los perfiles de tus apps."),
  iniciar: nLocal("Preparando o acesso…", "Preparing sign-in…", "Preparando el acceso…"),
  abrir: nLocal("Abrir Nuvio", "Open Nuvio", "Abrir Nuvio"),
  voltar: nLocal("Confirme no site do Nuvio e volte aqui.", "Confirm on the Nuvio website and come back here.", "Confirma en el sitio de Nuvio y vuelve aquí."),
  outro: nLocal("Ou leia o QR em outro aparelho", "Or scan the QR on another device", "O escanea el QR en otro dispositivo"),
  aguarda: nLocal("Aguardando sua confirmação…", "Waiting for your confirmation…", "Esperando tu confirmación…"),
  escaneado: nLocal("QR lido. Confirme no outro aparelho.", "QR scanned. Confirm on the other device.", "QR escaneado. Confirma en el otro dispositivo."),
  expirou: nLocal("O acesso expirou. Inicie de novo.", "Sign-in expired. Start again.", "El acceso caducó. Vuelve a empezar."),
  recusado: nLocal("Acesso cancelado. Tente de novo para entrar.", "Sign-in cancelled. Try again to sign in.", "Acceso cancelado. Inténtalo de nuevo para entrar."),
  falhou: nLocal("Não foi possível entrar no Nuvio. Tente de novo.", "Could not sign in to Nuvio. Try again.", "No se pudo entrar en Nuvio. Inténtalo de nuevo."),
  reconectando: nLocal("Sem resposta do Nuvio. Tentando de novo…", "No response from Nuvio. Retrying…", "Nuvio no responde. Volviendo a intentar…"),
  perfis: nLocal("Perfis dos seus apps", "Profiles from your apps", "Perfiles de tus apps"),
  perfisErro: nLocal("Não foi possível atualizar os perfis.", "Could not refresh profiles.", "No se pudieron actualizar los perfiles."),
  conectar: nLocal("Escolha uma TV e confirme a conexão nela.", "Choose a TV and confirm the connection on it.", "Elige una TV y confirma la conexión en ella."),
  semTv: nLocal("Abra o Nuvio na TV com esta conta para que ela apareça aqui.", "Open Nuvio on your TV with this account to see it here.", "Abre Nuvio en la TV con esta cuenta para que aparezca aquí."),
  sair: nLocal("Sair da conta Nuvio", "Sign out of Nuvio", "Salir de la cuenta Nuvio"),
  sairSub: nLocal("A saída vale só para este Companion. As TVs já pareadas continuam salvas.", "Sign out of this Companion only. Your paired TVs stay saved.", "Sales solo de este Companion. Las TVs vinculadas se conservan."),
  temporaria: nLocal("Neste navegador, você terá que entrar de novo ao reabrir.", "You’ll need to sign in again when you reopen this browser.", "Tendrás que volver a entrar al abrir este navegador."),
  saiuLocal: nLocal("Você saiu neste aparelho. O Nuvio não confirmou a saída online.", "Signed out here. Nuvio did not confirm online sign-out.", "Saliste en este dispositivo. Nuvio no confirmó la salida en línea."),
  renovar: nLocal("Entre de novo para sincronizar.", "Sign in again to sync.", "Vuelve a entrar para sincronizar."),
};
let nConta = null, nLogin = null, nCanalConta, nFilaConta = Promise.resolve();
let nPerfisConta = new Map(), nPerfilPrincipal = 0, nErroPerfis = false, nOcultarConta = false;
const N_SAIU = "nuvio_companion_saiu";
try { nOcultarConta = localStorage.getItem(N_SAIU) === "1"; } catch {}

// Banco exclusivo desta origem. Fora do cofre de pareamentos, do cache de
// push, da passagem Safari/PWA e dos dados enviados por WebSocket.
function nBancoConta(valor) {
  return new Promise((resolve, reject) => {
    const abrir = indexedDB.open("nuvio_companion_conta", 1);
    abrir.onupgradeneeded = () => abrir.result.createObjectStore("sessao");
    abrir.onerror = abrir.onblocked = () => reject(new Error("storage"));
    abrir.onsuccess = () => {
      const db = abrir.result;
      const tx = db.transaction("sessao", valor === undefined ? "readonly" : "readwrite");
      const store = tx.objectStore("sessao");
      const req = valor === undefined ? store.get("atual") : valor ? store.put(valor, "atual") : store.delete("atual");
      tx.oncomplete = () => { db.close(); resolve(req.result || null); };
      tx.onabort = () => { db.close(); reject(new Error("storage")); };
    };
  });
}

// Serializa a rotacao inclusive entre abas. Rele o disco sob a trava antes
// de gastar um refresh token que outra aba pode ter acabado de trocar.
function nTravaConta(fn) {
  const executar = () => navigator.locks?.request ? navigator.locks.request("nuvio-conta", fn) : fn();
  const r = nFilaConta.then(executar);
  nFilaConta = r.catch(() => {});
  return r;
}
function nDefinirConta(s, avisar = false) {
  const outra = s?.chave !== nConta?.chave;
  if (outra) nLimparAcentoConta();
  nConta = s;
  if (outra) {
    nPerfisConta = new Map(); nPerfilPrincipal = 0; nErroPerfis = false;
    nTvsUi.remocaoConta = null;
    if (nFolha === "tv-remover-conta") nFolha = "";
    nTvsUi.conta = { chave: "", lista: null, carregando: false, erro: "", sub: "", em: 0 };
    nOcultarConta = !s;
    try {
      if (s) localStorage.removeItem(N_SAIU);
      else localStorage.setItem(N_SAIU, "1");
    } catch {}
    if (nTvsUi.ocupado === "vincular") nCancelarVincularTv();
    if (nFolha === "tvs-add" || nFolha === "nuvio") nFecha();
    if (s) { nRestaurarAcento(s); nPrepararTvs(); }
  }
  if (avisar && !s?.temporaria) nCanalConta?.postMessage("mudou");
  if (outra) render();
}
async function nRestaurarConta() {
  if (!NUVIO_PUBLICA || nConta?.temporaria) return;
  const antes = nConta;
  try {
    let s = await nBancoConta();
    if (antes !== nConta || nLogin) return;
    try { if (localStorage.getItem(N_SAIU) === "1") s = null; } catch {}
    if (s && (!s.chave || !s.sub || !s.acesso || !s.renovar || !Number.isFinite(s.expira))) return;
    nDefinirConta(s || null);
  } catch {}
}
function nSessaoConta(dados, atual) {
  const s = dados?.session || dados?.data?.session || dados;
  if (typeof s?.access_token !== "string" || typeof s.refresh_token !== "string" ||
      !s.refresh_token || s.refresh_token.length > 4096 || s.access_token.length > 16384) return null;
  try {
    // Somente validade e continuidade local. O servidor verifica a identidade.
    const parte = s.access_token.split(".")[1].replace(/-/g, "+").replace(/_/g, "/");
    const jwt = JSON.parse(new TextDecoder().decode(nDe64(parte)));
    if (typeof jwt.sub !== "string" || !jwt.sub || jwt.is_anonymous || s.user?.is_anonymous ||
        (atual && atual.sub !== jwt.sub) || !Number.isFinite(jwt.exp) || jwt.exp * 1000 <= Date.now()) return null;
    return { chave: atual?.chave || crypto.randomUUID(), sub: jwt.sub, expira: jwt.exp * 1000,
      acesso: s.access_token, renovar: s.refresh_token, temporaria: !!atual?.temporaria };
  } catch { return null; }
}
async function nPostConta(url, corpo, headers, login) {
  const pedido = new AbortController();
  if (login) login.pedido = pedido;
  const prazo = setTimeout(() => pedido.abort(), 12000);
  try {
    const r = await fetch(url, { method: "POST", credentials: "omit", redirect: "error", cache: "no-store",
      referrerPolicy: "no-referrer", headers: { "content-type": "application/json", ...headers },
      body: JSON.stringify(corpo), signal: pedido.signal });
    const dados = await r.json().catch(() => null);
    return { ok: r.ok, status: r.status, dados };
  } catch { return { ok: false, status: 0 }; }
  finally { clearTimeout(prazo); if (login) login.pedido = null; }
}
function nNuvio(rota, dados, acesso, login) {
  const headers = { apikey: NUVIO_PUBLICA };
  if (acesso) headers.authorization = "Bearer " + acesso;
  else if (!NUVIO_PUBLICA.startsWith("sb_publishable_")) headers.authorization = "Bearer " + NUVIO_PUBLICA;
  return nPostConta(NUVIO_API + rota, dados, headers, login);
}
async function nSalvarConta(s) {
  if (!s.temporaria) {
    try { await nBancoConta(s); }
    catch { s.temporaria = true; }
  }
}
async function nEsquecerConta(s, manual = false) {
  if (nConta?.chave !== s.chave) return null;
  if (!s.temporaria) {
    // Sob a mesma trava da renovacao. Uma aba em segundo plano pode ter
    // perdido a mensagem de uma troca de conta em outra janela.
    const disco = await nBancoConta().catch(() => s);
    if (disco?.chave !== s.chave || (!manual && disco.acesso !== s.acesso)) {
      nDefinirConta(disco || null);
      return null;
    }
    s = disco;
    await nBancoConta(null).catch(() => {});
  }
  nDefinirConta(null, true);
  return s;
}
async function nRenovarConta(s) {
  return nTravaConta(async () => {
    if (s.chave !== nConta?.chave) return null;
    if (nConta.acesso !== s.acesso) return nConta;
    if (!s.temporaria) {
      const disco = await nBancoConta().catch(() => s);
      if (disco?.chave !== s.chave || disco.acesso !== s.acesso) {
        nDefinirConta(disco);
        return disco?.chave === s.chave ? disco : null;
      }
    }
    const r = await nNuvio("/auth/v1/token?grant_type=refresh_token", { refresh_token: s.renovar });
    if (nConta?.chave !== s.chave) return null;
    const nova = r.ok && nSessaoConta(r.dados, s);
    if (!nova) {
      if ([400, 401, 403].includes(r.status) || r.ok) {
        if (await nEsquecerConta(s)) dizer(A.renovar);
      }
      return null;
    }
    await nSalvarConta(nova);
    nDefinirConta(nova, true);
    return nova;
  });
}
async function nComConta(s, enviar) {
  const falha = { ok: false, status: 0 };
  if (!s || !NUVIO_PUBLICA || s.chave !== nConta?.chave) return falha;
  if (s.expira < Date.now() + 60000) s = await nRenovarConta(s);
  if (!s || s.chave !== nConta?.chave) return falha;
  let r = await enviar(s.acesso);
  if (r.status === 401 && s.chave === nConta?.chave) {
    s = await nRenovarConta(s);
    if (!s || s.chave !== nConta?.chave) return falha;
    r = await enviar(s.acesso);
    if (r.status === 401 && s === nConta) {
      if (await nTravaConta(() => nEsquecerConta(s))) dizer(A.renovar);
    }
  }
  return r;
}
function nApiTvsConta(s, acao, dados = {}) {
  const sufixo = acao === "remover" ? "/remover" : acao === "vincular" ? "/vincular" : "";
  return nComConta(s, (acesso) => nPostConta(API_BASE + "/v1/companion/conta/tvs" + sufixo,
    dados, { authorization: "Bearer " + acesso, "x-nuvio-auth": "nuvio" }));
}
// Como perfis.c, usar primeiro a imagem enviada e depois o avatar oficial.
// O catalogo e publico, comum aos perfis, e nao precisa da sessao da pessoa.
const nCatalogoAvatares = new Map();
let nPedidoAvatares;
function nUrlAvatar(valor) {
  if (!posterOk(valor) || valor.length > 2048) return "";
  try {
    const u = new URL(valor);
    return !u.username && !u.password && !u.hash ? u.href : "";
  } catch { return ""; }
}
async function nCarregarAvatares(perfis) {
  if (nCatalogoAvatares.size || ![...perfis.values()].some(p => !p.foto && p.avatar)) return;
  if (!nPedidoAvatares) {
    nPedidoAvatares = nNuvio("/rest/v1/rpc/get_avatar_catalog", {}).then(r => {
      if (!r.ok || !Array.isArray(r.dados)) return;
      for (const a of r.dados.slice(0, 128)) {
        if (typeof a?.id !== "string" || typeof a.storage_path !== "string" || a.storage_path.length > 256 ||
            !/^(?:[a-z0-9_-]+\/)*[a-z0-9_-]+\.(png|webp|jpe?g|gif)$/i.test(a.storage_path)) continue;
        nCatalogoAvatares.set(a.id, NUVIO_API + "/storage/v1/object/public/avatars/" + a.storage_path);
      }
    }).finally(() => { nPedidoAvatares = null; });
  }
  await nPedidoAvatares;
  if (perfis === nPerfisConta && nCatalogoAvatares.size) render();
}
function nErroAvatar(img) {
  const p = nPerfisConta.get(Number(img.dataset.avatarPerfil));
  if (!p || (p.foto || nCatalogoAvatares.get(p.avatar)) !== img.getAttribute("src")) return;
  p.foto = p.avatar = "";
  render();
}
function nAvatarConta(p) {
  if (!p) return ph("users-three");
  const url = p.foto || nCatalogoAvatares.get(p.avatar);
  let estilo = "";
  if (p.cor) {
    const [r,g,b] = p.cor.slice(1).match(/../g).map(v => nLinear(parseInt(v,16)/255));
    const tinta = .2126*r + .7152*g + .0722*b > .179 ? "#000" : "#fff";
    estilo = ' style="background:' + p.cor + ';color:' + tinta + '"';
  }
  const dentro = url ? '<img data-avatar-perfil="' + p.i + '" alt="" crossorigin="anonymous" referrerpolicy="no-referrer" src="' + esc(url) + '">' :
    esc(Array.from(p.nome)[0].toLocaleUpperCase(lang));
  return '<span class="pes nAvatar" aria-hidden="true"' + estilo + '>' + dentro + '</span>';
}
const nTvDaConta = () => !!nConta && nAtivo() && nTvsUi.conta.lista?.some(t => t.tvId === st.cred.tvId);
const nPerfilConta = () => nTvDaConta() ? Number(st.snap.perfil) || st.cred.perfilDono || nPerfilPrincipal : nPerfilPrincipal;
async function nLerPerfisConta(s, pedido, manual) {
  // Mesma leitura dos apps nativos. Nao escreve na conta, nao persiste o
  // retorno bruto e nunca seleciona um perfil no lugar da TV.
  const r = await nComConta(s, acesso => nNuvio("/rest/v1/rpc/sync_pull_profiles", {}, acesso));
  if (s.chave !== nConta?.chave || pedido !== nTvsUi.conta) return;
  nErroPerfis = !r.ok || !Array.isArray(r.dados);
  if (!nErroPerfis) {
    const perfis = new Map();
    let principal = 0;
    nCorInicial = null;
    for (const p of r.dados.slice(0, 32)) {
      const i = Number(p?.profile_index) || Number(p?.id);
      const nome = typeof p?.name === "string" ? p.name.trim().slice(0, 64) : "";
      if (!Number.isInteger(i) || i < 1 || i > 32) continue;
      if (p.is_primary === true) principal = i;
      perfis.set(i, { i, nome: nome || fmt(N.perfilTv, { n:i }), foto:nUrlAvatar(p.avatar_url),
        avatar: typeof p.avatar_id === "string" ? p.avatar_id.slice(0,64) : "",
        cor: typeof p.avatar_color_hex === "string" && /^#[0-9a-f]{6}$/i.test(p.avatar_color_hex) ? p.avatar_color_hex : "",
        historico: !p.pin_enabled && !p.pin_hash && !p.is_kids && !p.is_kids_profile });
    }
    nPerfilPrincipal = principal || (perfis.has(1) ? 1 : perfis.keys().next().value || 0);
    nPerfisConta = perfis;
    nCarregarAvatares(perfis);
    // A lista leve de TVs atualiza mais vezes que o blob de ajustes.
    nPintarAcento(manual || !nCorConta || Date.now() - nCorConta.verificado >= 120000);
  }
  render();
}
async function nSairConta() {
  const s = nConta;
  if (!s) return;
  const removida = await nTravaConta(() => nEsquecerConta(s, true));
  if (!removida) return;
  // Nunca usar o logout global, que tambem encerraria as sessoes nas TVs.
  const r = await nNuvio("/auth/v1/logout?scope=local", {}, removida.acesso);
  if (!r.ok && !nConta) dizer(A.saiuLocal);
}

// Cada tentativa tem seu nonce, codigo e prazo. Nada disso vai para disco.
// Ao fechar a folha, respostas que ainda estiverem em voo perdem a validade.
function nCancelarLogin() {
  if (!nLogin) return;
  clearTimeout(nLogin.timer);
  nLogin.pedido?.abort();
  nLogin = null;
}
function nFalhaLogin(p, erro) {
  if (nLogin !== p) return;
  nCancelarLogin();
  nLogin = { erro };
  render();
}
function nLoginVivo(p) {
  if (!p || p !== nLogin || p.erro) return false;
  if (p.expira && p.expira <= Date.now()) { nFalhaLogin(p, A.expirou); return false; }
  return true;
}
function nAgendarLogin(p) {
  if (!nLoginVivo(p) || !p.codigo || document.visibilityState === "hidden") return;
  clearTimeout(p.timer);
  p.timer = setTimeout(() => nConsultarLogin(p), Math.min(p.expira - Date.now(), p.intervalo * (p.falhas + 1)));
}
async function nGerarQrConta(p) {
  try {
    if (!window.nuvioQr) await nScript("/c/l/qr-conta.js");
    if (nLoginVivo(p)) { p.qr = window.nuvioQr(p.url); render(); }
  } catch {} // O botao continua abrindo a pagina oficial mesmo sem o gerador.
}
async function nEntrarConta() {
  if (!NUVIO_PUBLICA || nConta || st.pareando) return;
  nCancelarLogin();
  nFolha = "nuvio";
  const p = nLogin = { falhas: 0, estado: A.iniciar };
  render();
  try {
    p.nonce = crypto.randomUUID();
    let r = await nNuvio("/auth/v1/signup", { data: { tv_client: "companion" } }, "", p);
    if (!nLoginVivo(p)) return;
    if ([400, 403, 422].includes(r.status)) {
      r = await nNuvio("/auth/v1/token?grant_type=anonymous", {}, "", p);
      if (!nLoginVivo(p)) return;
    }
    p.anonimo = r.dados?.access_token || r.dados?.session?.access_token;
    if (!r.ok || !p.anonimo) return nFalhaLogin(p, r.status === 429 ? T.muitasTentativas : A.falhou);
    const inicio = { p_device_nonce: p.nonce, p_redirect_base_url: NUVIO_WEB };
    const rota = "/rest/v1/rpc/start_tv_login_session";
    r = await nNuvio(rota, { ...inicio, p_device_name: "Nuvio Companion" }, p.anonimo, p);
    if (!nLoginVivo(p)) return;
    if (!r.ok && ["PGRST202", "42883"].includes(r.dados?.code)) {
      r = await nNuvio(rota, inicio, p.anonimo, p);
      if (!nLoginVivo(p)) return;
    }
    const d = Array.isArray(r.dados) ? r.dados[0] : r.dados;
    if (!r.ok || typeof d?.code !== "string" || !/^[0-9a-f]{32}$/i.test(d.code))
      return nFalhaLogin(p, r.status === 429 ? T.muitasTentativas : A.falhou);
    const url = NUVIO_WEB + "?code=" + d.code;
    if (d.web_url && d.web_url !== url) return nFalhaLogin(p, A.falhou);
    const duracao = Number(d.expires_in_seconds), intervalo = Number(d.poll_interval_seconds);
    p.expira = Date.now() + (duracao >= 1 && duracao <= 600 ? duracao : 600) * 1000;
    p.intervalo = (intervalo >= 1 && intervalo <= 60 ? intervalo : 3) * 1000;
    p.codigo = d.code; p.url = url; p.estado = A.aguarda;
    render();
    nAgendarLogin(p);
    nGerarQrConta(p);
  } catch { nFalhaLogin(p, A.falhou); }
}
async function nConsultarLogin(p) {
  if (!nLoginVivo(p) || !p.codigo || p.ocupado || document.visibilityState === "hidden") return;
  clearTimeout(p.timer);
  p.ocupado = true;
  try {
    const r = await nNuvio("/rest/v1/rpc/poll_tv_login_session",
      { p_device_nonce: p.nonce, p_code: p.codigo }, p.anonimo, p);
    if (!nLoginVivo(p)) return;
    const estado = (Array.isArray(r.dados) ? r.dados[0] : r.dados)?.status;
    if (!r.ok || !estado) return nTentarLogin(p, r);
    if (estado === "expired") return nFalhaLogin(p, A.expirou);
    if (["cancelled", "canceled", "rejected", "denied"].includes(estado)) return nFalhaLogin(p, A.recusado);
    if (estado === "scanned" || estado === "pending") {
      const texto = estado === "scanned" ? A.escaneado : A.aguarda;
      p.falhas = 0;
      if (p.estado !== texto) { p.estado = texto; render(); }
      return;
    }
    // Como em sessao.c, a troca e quem confirma a autorizacao. O servidor
    // ja publicou mais de um nome para o estado de aprovacao.
    const troca = await nNuvio("/functions/v1/tv-logins-exchange",
      { code: p.codigo, device_nonce: p.nonce }, p.anonimo, p);
    if (!nLoginVivo(p)) return;
    if (!troca.ok) return nTentarLogin(p, troca);
    const s = nSessaoConta(troca.dados);
    if (!s) return nFalhaLogin(p, A.falhou);
    await nTravaConta(async () => {
      if (!nLoginVivo(p)) return;
      await nSalvarConta(s);
      if (!nLoginVivo(p)) {
        if (!s.temporaria) await nBancoConta(null);
        return;
      }
      nCancelarLogin();
      nGuia.entrada = ""; st.codigoForm = ""; st.erroParear = "";
      nDefinirConta(s, true);
    });
  } catch { nFalhaLogin(p, A.falhou); }
  finally {
    p.ocupado = false;
    nAgendarLogin(p);
  }
}
function nTentarLogin(p, r) {
  if (r.status === 429) return nFalhaLogin(p, T.muitasTentativas);
  if ((r.status >= 400 && r.status < 500) || ++p.falhas > 3) return nFalhaLogin(p, A.falhou);
  p.estado = A.reconectando;
  render();
}

function nBotaoEntrar(principal = false) {
  return NUVIO_PUBLICA && !nConta ? nBot(A.entrar, nFaz("entrarNuvio"), principal ? "pri" : "", "lock-key") : "";
}
function nLinhaConta() {
  if (!NUVIO_PUBLICA) return "";
  if (!nConta) return nBl(nLin("lock-key", A.entrar, A.sincronizar, nFaz("entrarNuvio")));
  const detalhe = nConta.temporaria ? A.temporaria : nErroPerfis ? A.perfisErro :
    [...nPerfisConta.values()].map(p => p.nome).join(" · ");
  const avatar = nAvatarConta(nPerfisConta.get(nPerfilConta()) || nPerfisConta.get(nPerfilPrincipal));
  return '<div class="nLinhaConta">' + nBl(nLinha(avatar, A.conta, detalhe, nFaz("folha", "nuvio"))) + '</div>';
}
function nFolhaConta() {
  const fechar = nBot(T.cancelar, nFaz("fecha"));
  const cab = (t, d) => '<div class="ch"><h2>' + esc(t) + '</h2><p>' + esc(d) + '</p></div>';
  if (nConta) {
    const perfis = [...nPerfisConta.values()].map(p => nLinha(nAvatarConta(p), p.nome));
    return nFolhaHtml("nuvio", A.conta, cab(A.conta, A.sairSub) +
      (perfis.length ? nSecao(A.perfis, "", nBl(...perfis)) : "") +
      (nErroPerfis ? nErro(A.perfisErro) : "") +
      nFim(nBot(A.sair, nFaz("sairNuvio"), "per", "sign-out"), nBot(T.pronto, nFaz("fecha"))));
  }
  const p = nLogin;
  if (!p) return "";
  const link = p.url ? '<a class="b pri" href="' + esc(p.url) + '" target="_blank" rel="noopener noreferrer" referrerpolicy="no-referrer">' +
    ph("arrow-square-out") + esc(A.abrir) + '</a>' : "";
  const qr = p.qr ? '<div class="nQrConta"><small>' + esc(A.outro) + '</small><div aria-hidden="true">' + p.qr + '</div></div>' : "";
  return nFolhaHtml("nuvio", A.entrar, cab(A.entrar, A.voltar) +
    (p.erro ? nErro(p.erro) + nBot(N.tentarNovamente, nFaz("entrarNuvio"), "pri", "arrow-clockwise") :
      link + qr + '<small class="meio" role="status">' + esc(p.estado) + '</small>') + fechar);
}
function nInicioConta() {
  nPrepararTvs();
  const ajuda = nTvsUi.conta.lista?.length === 0 ? A.semTv : A.conectar;
  return { k: "minhas-tvs", esq: nCena("Companion") + nCh(N.tvsTitulo, ajuda) + nLinhaConta(),
    html: nTvsContaHtml(false) + nFim(nBot(N.lerQr, nFaz("qr"), "pri", "qr-code"),
      nBot(N.digitarCodigo, nFaz("guia", "codigo"), "", "keyboard"), nBot(G.grupo, nAct("tab-grupo"))) };
}
function nSincronizarConta() {
  if (document.visibilityState === "hidden") { if (nLogin) clearTimeout(nLogin.timer); return; }
  if (nLogin) { nConsultarLogin(nLogin); return; }
  if (nConta) nCarregaTvsConta(true);
}
function nIniciarConta() {
  if (!NUVIO_PUBLICA) return;
  try {
    nCanalConta = new BroadcastChannel("nuvio-conta");
    nCanalConta.onmessage = () => nRestaurarConta();
  } catch {}
  nRestaurarConta();
  document.addEventListener("visibilitychange", nSincronizarConta);
  window.addEventListener?.("online", nSincronizarConta);
  setInterval(() => {
    if (nConta && !nLogin && document.visibilityState === "visible" && !nFolha &&
        ((!st.cred && st.tab === "controle") || nAba() === "tv" || Date.now() - nTvsUi.conta.em >= 120000)) nPrepararTvs();
  }, 30000);
}
`;
