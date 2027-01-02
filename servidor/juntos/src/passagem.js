// Passagem do pareamento do Safari para o app instalado no iPhone.
// O iOS copia so os cookies ao adicionar a Tela de Inicio: o app nasceria sem o
// localStorage, isto e, despareado. A credencial vai num cookie cifrado que so este
// Worker abre (HttpOnly, 7 dias) e e apagado na primeira leitura.
const NOME = "nv_passagem";
const TTL_S = 7 * 86400;
const MAX_CREDENCIAIS = 20;
const MAX_CORPO = 32768;
const FATIA_COOKIE = 2800;
const MAX_COOKIES = 6;
const enc = new TextEncoder();
const b64u = (b) => btoa(String.fromCharCode(...b)).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
const deB64u = (s) => Uint8Array.from(atob(s.replace(/-/g, "+").replace(/_/g, "/")), (c) => c.charCodeAt(0));

async function chave(segredo) {
  const h = await crypto.subtle.digest("SHA-256", enc.encode("nuvio-passagem:" + segredo));
  return crypto.subtle.importKey("raw", h, "AES-GCM", false, ["encrypt", "decrypt"]);
}

const cookie = (nome, valor, ttl) => `${nome}=${valor}; Max-Age=${ttl}; Path=/c; Secure; HttpOnly; SameSite=Strict`;
const resposta = (corpo, status, ck) => {
  const headers = new Headers({ "cache-control": "no-store" });
  for (const v of (Array.isArray(ck) ? ck : ck ? [ck] : [])) headers.append("set-cookie", v);
  return Response.json(corpo, { status, headers });
};
const nomesCookies = () => [NOME, ...Array.from({ length: MAX_COOKIES - 1 }, (_, i) => `${NOME}_${i + 1}`)];
const limparCookies = () => nomesCookies().map((nome) => cookie(nome, "", 0));

function credValida(c) {
  return !!c && /^[0-9a-f]{32}$/.test(c.tvId) && /^[0-9a-f]{32}$/.test(c.celId) &&
    typeof c.celSegredo === "string" && c.celSegredo.length > 0 && c.celSegredo.length <= 256;
}

function credLimpa(c) {
  const txt = (s) => (typeof s === "string" ? s.slice(0, 64) : "");
  const o = { tvId: c.tvId, celId: c.celId, celSegredo: c.celSegredo, nomeTv: txt(c.nomeTv), nomeCel: txt(c.nomeCel) };
  if (Number.isInteger(c.perfilDono) && c.perfilDono >= 0 && c.perfilDono <= 32) o.perfilDono = c.perfilDono;
  if (Number.isFinite(c.expira)) o.expira = c.expira;
  for (const k of ["acento", "acentoTinta", "acentoMarca"]) {
    if (typeof c[k] === "string" && /^[0-9a-f]{6}$/.test(c[k])) o[k] = c[k];
  }
  return o;
}

function juntarCookie(header) {
  const partes = new Map();
  for (const pedaco of String(header || "").split(";")) {
    const i = pedaco.indexOf("=");
    if (i < 0) continue;
    partes.set(pedaco.slice(0, i).trim(), pedaco.slice(i + 1).trim());
  }
  let valor = partes.get(NOME) || "";
  for (let i = 1; i < MAX_COOKIES; i++) {
    const p = partes.get(`${NOME}_${i}`);
    if (!p) break;
    valor += p;
  }
  return valor;
}

function fatiarCookie(valor, ttl) {
  if (valor.length > FATIA_COOKIE * MAX_COOKIES) return null;
  // As fatias que sobram vencem: uma gravacao mais longa anterior deixaria
  // pedacos que juntarCookie colaria ao valor novo.
  return nomesCookies().map((nome, n) => {
    const parte = valor.slice(n * FATIA_COOKIE, (n + 1) * FATIA_COOKIE);
    return cookie(nome, parte, parte ? ttl : 0);
  });
}

export async function respostaPassagem(req, url, env, agoraS = Math.floor(Date.now() / 1000)) {
  if (url.pathname !== "/c/passagem" && url.pathname !== "/c/passagem/abrir") return null;
  if (req.method !== "POST") return resposta({ erro: "metodo" }, 405);
  if (req.headers.get("origin") !== url.origin) return resposta({ erro: "origem" }, 403);
  if (!env.SALA_SEGREDO) return resposta({ erro: "indisponivel" }, 503);

  if (url.pathname === "/c/passagem/abrir") {
    const cru = juntarCookie(req.headers.get("cookie"));
    let cred = null;
    let credenciais = [];
    let ativa = "";
    if (cru) {
      for (const seg of [env.SALA_SEGREDO, env.SALA_SEGREDO_ANTIGO].filter(Boolean)) {
        try {
          const b = deB64u(cru);
          const claro = await crypto.subtle.decrypt({ name: "AES-GCM", iv: b.slice(0, 12) }, await chave(seg), b.slice(12));
          const d = JSON.parse(new TextDecoder().decode(claro));
          if (!Number.isFinite(d.exp) || d.exp <= agoraS) continue;
          const entrada = Array.isArray(d.credenciais) ? d.credenciais : (credValida(d.cred) ? [d.cred] : []);
          const vistos = new Set();
          for (const c of entrada.slice(0, MAX_CREDENCIAIS)) {
            if (!credValida(c) || vistos.has(c.tvId)) continue;
            vistos.add(c.tvId);
            credenciais.push(credLimpa(c));
          }
          if (!credenciais.length) continue;
          ativa = credenciais.some((c) => c.tvId === d.ativa) ? d.ativa : credenciais[0].tvId;
          cred = credenciais.find((c) => c.tvId === ativa) || credenciais[0];
          break;
        } catch {}
      }
    }
    return resposta({ ok: 1, cred, credenciais, ativa }, 200, limparCookies());
  }

  const texto = await req.text();
  if (texto.length > MAX_CORPO) return resposta({ erro: "grande" }, 413);
  let corpo = null;
  try { corpo = JSON.parse(texto); } catch {}
  const bruto = Array.isArray(corpo?.credenciais) ? corpo.credenciais : (corpo?.cred ? [corpo.cred] : []);
  if (!bruto.length) return resposta({ ok: 1 }, 200, limparCookies());
  if (bruto.length > MAX_CREDENCIAIS) return resposta({ erro: "credenciais" }, 400);
  const credenciais = [];
  const vistos = new Set();
  for (const c of bruto) {
    if (!credValida(c) || vistos.has(c.tvId)) return resposta({ erro: "credencial" }, 400);
    vistos.add(c.tvId);
    credenciais.push(credLimpa(c));
  }
  const ativa = credenciais.some((c) => c.tvId === corpo.ativa) ? corpo.ativa : credenciais[0].tvId;
  const iv = crypto.getRandomValues(new Uint8Array(12));
  const cif = new Uint8Array(await crypto.subtle.encrypt(
    { name: "AES-GCM", iv }, await chave(env.SALA_SEGREDO), enc.encode(JSON.stringify({ credenciais, ativa, exp: agoraS + TTL_S }))));
  const cookies = fatiarCookie(b64u(new Uint8Array([...iv, ...cif])), TTL_S);
  if (!cookies) return resposta({ erro: "grande" }, 413);
  return resposta({ ok: 1 }, 200, cookies);
}
