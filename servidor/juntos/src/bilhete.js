// BILHETE DA SALA (Watch Together). Quem emite e o nuvio-recomendacoes, que
// conhece a pessoa (quemE, amigos, bloqueios); quem confere e o nuvio-juntos,
// que nao tem banco nenhum. Os dois so dividem o segredo SALA_SEGREDO.
//
// POR QUE BILHETE E NAO CABECALHO: o cliente websocket da TV (discordws.c) nao
// manda cabecalho proprio, e o WebSocket do navegador (.wgt, celular) tambem
// nao. Entao a identidade vai na URL, assinada e curta.
//
// Formato: base64url(JSON) "." base64url(HMAC-SHA256(segredo, parte1)).
// Campos: v, sala, pessoa, nome, av, papel (anfitriao|convidado), cfg? (so o
// do anfitriao), pend? (entrada por codigo esperando aceite), inf? (perfil
// infantil), exp (s), n (nonce).
//
// Este arquivo e importado pelos DOIS Workers (servidor/recomendacoes importa
// daqui): um formato so, sem copia que diverge em silencio.

export const BILHETE_V = 1;
const enc = new TextEncoder();

function b64url(bytes) {
  let s = "";
  for (const b of bytes) s += String.fromCharCode(b);
  return btoa(s).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
}
function deB64url(s) {
  const t = s.replace(/-/g, "+").replace(/_/g, "/");
  const bin = atob(t + "===".slice((t.length + 3) % 4));
  const out = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
  return out;
}

async function chave(segredo) {
  return crypto.subtle.importKey("raw", enc.encode(segredo), { name: "HMAC", hash: "SHA-256" }, false,
    ["sign", "verify"]);
}

export function nonce() {
  return b64url(crypto.getRandomValues(new Uint8Array(12)));
}

const HEX32 = /^[0-9a-f]{32}$/;

async function verificarHmac(segredos, bilhete) {
  if (typeof bilhete !== "string" || bilhete.length > 4096) return null;
  const ponto = bilhete.indexOf(".");
  if (ponto < 1 || ponto === bilhete.length - 1 || bilhete.indexOf(".", ponto + 1) !== -1) return null;
  const corpo = bilhete.slice(0, ponto);
  let sig;
  try { sig = deB64url(bilhete.slice(ponto + 1)); } catch { return null; }
  const lista = Array.isArray(segredos) ? segredos : [segredos];
  let ok = false;
  for (const s of lista) {
    if (!s) continue;
    if (await crypto.subtle.verify("HMAC", await chave(s), sig, enc.encode(corpo))) { ok = true; break; }
  }
  if (!ok) return null;
  let c;
  try { c = JSON.parse(new TextDecoder().decode(deB64url(corpo))); } catch { return null; }
  if (!c || typeof c !== "object" || Array.isArray(c)) return null;
  if (c.v !== BILHETE_V) return null;
  return c;
}

export async function assinar(segredo, carga) {
  if (!segredo) throw new Error("sem segredo");
  const corpo = b64url(enc.encode(JSON.stringify({ v: BILHETE_V, ...carga })));
  const sig = new Uint8Array(await crypto.subtle.sign("HMAC", await chave(segredo), enc.encode(corpo)));
  return corpo + "." + b64url(sig);
}

// A carga se a assinatura bate com um dos segredos e nao venceu; senao null.
// `segredos`: o atual e (opcional) o anterior, para trocar sem derrubar ninguem.
export async function conferir(segredos, bilhete, agoraS) {
  const c = await verificarHmac(segredos, bilhete);
  if (!c) return null;
  // O campo `v` existe para trocar o formato sem derrubar TVs: aceita o atual
  // e o anterior quando houver um.
  if (typeof c.sala !== "string" || !HEX32.test(c.sala)) return null;
  if (typeof c.pessoa !== "string" || !c.pessoa) return null;
  // O celular nao usa bilhete: entra pelo codigo curto do QR (logica.js).
  if (!["anfitriao", "convidado"].includes(c.papel)) return null;
  if (!Number.isFinite(c.exp) || c.exp < agoraS) return null;
  return c;
}

// Bilhete do Nuvio Companion (mesmo formato e segredo SALA_SEGREDO).
//   tipo === "tv":  exige tvId (32 hex), conta, geracao (>= 1), exp;
//                   opcionais: nomeTv, perfil, perfilNome, inf (0|1)
//   tipo === "cel": exige tvId (32 hex), celId, conta, escopo ("perfil"|"casa"), exp;
//                   opcionais: perfilDono, nome, pendente (0|1), expira, parReqId
export async function assinarCompanion(segredo, carga) {
  return assinar(segredo, carga);
}

const optTexto = (v, max) => v === undefined || (typeof v === "string" && v.length <= max);
const optPerfil = (v) => v === undefined || (typeof v === "string" && v.length <= 32) || (Number.isInteger(v) && v >= 0);
const optBit = (v) => v === undefined || v === 0 || v === 1;

export async function conferirCompanion(segredos, bilhete, agoraS = Math.floor(Date.now() / 1000)) {
  const c = await verificarHmac(segredos, bilhete);
  if (!c) return null;
  if (typeof c.tvId !== "string" || !HEX32.test(c.tvId)) return null;
  if (typeof c.conta !== "string" || !c.conta || c.conta.length > 128) return null;
  if (!Number.isFinite(c.exp) || c.exp < agoraS) return null;
  if (c.tipo === "tv") {
    if (!Number.isInteger(c.geracao) || c.geracao < 1) return null;
    if (!optTexto(c.nomeTv, 64) || !optPerfil(c.perfil) || !optTexto(c.perfilNome, 64) || !optBit(c.inf)) {
      return null;
    }
    return c;
  }
  if (c.tipo === "cel") {
    if (typeof c.celId !== "string" || !c.celId || c.celId.length > 64) return null;
    if (c.escopo !== "perfil" && c.escopo !== "casa") return null;
    if (!optPerfil(c.perfilDono) || !optTexto(c.nome, 64) || !optBit(c.pendente)) return null;
    if (c.expira !== undefined && (!Number.isSafeInteger(c.expira) || c.expira <= agoraS)) return null;
    if (c.parReqId !== undefined && (!Number.isInteger(c.parReqId) || c.parReqId <= 0 || c.parReqId > 0xffffffff)) return null;
    return c;
  }
  return null;
}

// Canal de serviço. Uma revogação não dá direito a abrir um WebSocket.
export async function conferirRevogacaoCompanion(segredos, req, agoraS = Math.floor(Date.now() / 1000)) {
  if (req.method !== "POST") return null;
  const auth = req.headers.get("authorization") || "";
  if (!auth.startsWith("Bearer ") || auth.length > 4096) return null;
  const c = await verificarHmac(segredos, auth.slice(7));
  if (!c || c.tipo !== "revogar_companion" || !Number.isSafeInteger(c.exp) || c.exp <= agoraS) return null;
  if (typeof c.tvId !== "string" || !HEX32.test(c.tvId) || typeof c.celId !== "string" || !HEX32.test(c.celId)) return null;
  if (typeof c.conta !== "string" || !c.conta || c.conta.length > 128) return null;
  return c;
}

// Bilhete de votacao em grupo (mesmo formato e segredo SALA_SEGREDO).
//   tipo === "grupo": exige grupoId (32 hex), codigo (6 digitos), pessoa, nome,
//                     papel ("anfitriao"|"convidado"), exp; opcionais: inf, n, cfg.
export async function assinarGrupo(segredo, carga) {
  return assinar(segredo, carga);
}

export async function conferirGrupo(segredos, bilhete, agoraS = Math.floor(Date.now() / 1000)) {
  const c = await verificarHmac(segredos, bilhete);
  if (!c) return null;
  if (c.tipo !== "grupo") return null;
  if (typeof c.grupoId !== "string" || !HEX32.test(c.grupoId)) return null;
  if (typeof c.codigo !== "string" || !/^\d{6}$/.test(c.codigo)) return null;
  if (typeof c.pessoa !== "string" || !c.pessoa || c.pessoa.length > 128) return null;
  if (typeof c.nome !== "string" || c.nome.length > 64) return null;
  if (c.papel !== "anfitriao" && c.papel !== "convidado") return null;
  if (!Number.isFinite(c.exp) || c.exp < agoraS) return null;
  if (!optBit(c.inf) || !optTexto(c.n, 64)) return null;
  if (c.cfg !== undefined && (typeof c.cfg !== "object" || c.cfg === null || Array.isArray(c.cfg))) return null;
  return c;
}
