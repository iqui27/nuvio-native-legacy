// Autenticacao Fail-Closed do Painel Administrativo (/admin/api/*).
// - Sem ADMIN_API_TOKEN configurado -> 503 (fail-closed).
// - Colisao com DIAG_TOKEN ou LOGLINK_TOKEN -> 503 (isolamento obrigatorio).
// - Nunca aceita tokens de sessao da TV (quemE() nunca e chamado aqui).
// - Comparacao em tempo constante (SHA-256 + XOR) e cookie HMAC-SHA256
//   HttpOnly; SameSite=Strict.
// - Sem credencial valida -> 401; role sem permissao (ex.: viewer em mutacao
//   ou role tv) -> 403.

const COOKIE_NOME = "nuvio_admin_sess";
const SESSAO_TTL_SEG = 8 * 3600; // 8 horas
const ENC = new TextEncoder();
const DEC = new TextDecoder();

export const HEADERS_SEGURANCA_ADMIN = Object.freeze({
  "cache-control": "no-store",
  pragma: "no-cache",
  "x-content-type-options": "nosniff",
  "x-frame-options": "DENY",
  "referrer-policy": "no-referrer",
  "content-security-policy": "default-src 'self'",
  "cross-origin-resource-policy": "same-origin",
});

export function respostaJsonAdmin(dados, status = 200, headersExtra = {}) {
  return new Response(JSON.stringify(dados), {
    status,
    headers: {
      "content-type": "application/json; charset=utf-8",
      ...HEADERS_SEGURANCA_ADMIN,
      ...headersExtra,
    },
  });
}

function bytesParaBase64Url(bytes) {
  let bin = "";
  for (let i = 0; i < bytes.length; i++) bin += String.fromCharCode(bytes[i]);
  return btoa(bin).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
}

function base64UrlParaBytes(str) {
  const b64 = String(str || "").replace(/-/g, "+").replace(/_/g, "/");
  const pad = b64 + "===".slice((b64.length + 3) % 4);
  const bin = atob(pad);
  const out = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
  return out;
}

// Comparacao em tempo constante independente de comprimento via SHA-256 + XOR.
export async function igualTempoConstante(a, b) {
  if (typeof a !== "string" || typeof b !== "string") return false;
  const [da, db] = await Promise.all([
    crypto.subtle.digest("SHA-256", ENC.encode(a)),
    crypto.subtle.digest("SHA-256", ENC.encode(b)),
  ]);
  const ba = new Uint8Array(da);
  const bb = new Uint8Array(db);
  let diff = 0;
  for (let i = 0; i < ba.length; i++) diff |= ba[i] ^ bb[i];
  return diff === 0;
}

export async function verificarConfiguracaoAuthAdmin(env) {
  const adminToken = typeof env?.ADMIN_API_TOKEN === "string" ? env.ADMIN_API_TOKEN.trim() : "";
  if (!adminToken) {
    return {
      ok: false,
      status: 503,
      erro: "painel_admin_nao_configurado",
      detalhe: "ADMIN_API_TOKEN ausente: painel administrativo bloqueado (fail-closed).",
    };
  }
  const diagToken = typeof env?.DIAG_TOKEN === "string" ? env.DIAG_TOKEN.trim() : "";
  if (diagToken && await igualTempoConstante(adminToken, diagToken)) {
    return {
      ok: false,
      status: 503,
      erro: "admin_token_colisao_diag",
      detalhe: "ADMIN_API_TOKEN nao pode reutilizar DIAG_TOKEN.",
    };
  }
  const loglinkToken = typeof env?.LOGLINK_TOKEN === "string" ? env.LOGLINK_TOKEN.trim() : "";
  if (loglinkToken && await igualTempoConstante(adminToken, loglinkToken)) {
    return {
      ok: false,
      status: 503,
      erro: "admin_token_colisao_loglink",
      detalhe: "ADMIN_API_TOKEN nao pode reutilizar LOGLINK_TOKEN.",
    };
  }
  const viewerToken = typeof env?.ADMIN_VIEWER_TOKEN === "string" ? env.ADMIN_VIEWER_TOKEN.trim() : "";
  if (viewerToken) {
    if (
      (diagToken && await igualTempoConstante(viewerToken, diagToken)) ||
      (loglinkToken && await igualTempoConstante(viewerToken, loglinkToken))
    ) {
      return {
        ok: false,
        status: 503,
        erro: "admin_viewer_token_colisao",
        detalhe: "ADMIN_VIEWER_TOKEN nao pode reutilizar credenciais operacionais.",
      };
    }
  }
  return { ok: true, adminToken, viewerToken };
}

function segredoCookie(env, role = "admin") {
  const dedicado = typeof env?.ADMIN_COOKIE_SECRET === "string" ? env.ADMIN_COOKIE_SECRET.trim() : "";
  const base = dedicado || "nuvio-admin-cookie-v1";
  const credencial = role === "viewer"
    ? String(env?.ADMIN_VIEWER_TOKEN || "").trim()
    : String(env?.ADMIN_API_TOKEN || "").trim();
  return `${base}:${role}:${credencial}`;
}

async function assinarHmac(segredo, texto) {
  const chave = await crypto.subtle.importKey(
    "raw",
    ENC.encode(segredo),
    { name: "HMAC", hash: "SHA-256" },
    false,
    ["sign"]
  );
  const sig = await crypto.subtle.sign("HMAC", chave, ENC.encode(texto));
  return bytesParaBase64Url(new Uint8Array(sig));
}

export async function emitirCookieSessaoAdmin(env, {
  ator = "admin",
  role = "admin",
  agora = Math.floor(Date.now() / 1000),
  secure = false,
} = {}) {
  const atorLimpo = String(ator || "admin").replace(/[^\w.@ -]/g, "").trim().slice(0, 48) || "admin";
  const expira_em = agora + SESSAO_TTL_SEG;
  const payload = { ator: atorLimpo, role, iat: agora, exp: expira_em };
  const corpoB64 = bytesParaBase64Url(ENC.encode(JSON.stringify(payload)));
  const assinatura = await assinarHmac(segredoCookie(env, role), corpoB64);
  const valor = `${corpoB64}.${assinatura}`;
  const flags = [
    `${COOKIE_NOME}=${valor}`,
    "HttpOnly",
    "SameSite=Strict",
    "Path=/admin",
    `Max-Age=${SESSAO_TTL_SEG}`,
  ];
  if (secure) flags.push("Secure");
  return {
    valor,
    header: flags.join("; "),
    expira_em,
    ator: atorLimpo,
    role,
  };
}

export function headerLimparCookieAdmin(secure = false) {
  const flags = [
    `${COOKIE_NOME}=`,
    "HttpOnly",
    "SameSite=Strict",
    "Path=/admin",
    "Max-Age=0",
  ];
  if (secure) flags.push("Secure");
  return flags.join("; ");
}

function lerCookiePorNome(cookieHeader, nome) {
  if (!cookieHeader || typeof cookieHeader !== "string") return "";
  const partes = cookieHeader.split(";");
  for (const p of partes) {
    const idx = p.indexOf("=");
    if (idx <= 0) continue;
    const k = p.slice(0, idx).trim();
    if (k === nome) return p.slice(idx + 1).trim();
  }
  return "";
}

async function validarCookieSessao(env, cookieVal, agora) {
  if (!cookieVal || !cookieVal.includes(".")) return null;
  const idx = cookieVal.lastIndexOf(".");
  const corpoB64 = cookieVal.slice(0, idx);
  const assinatura = cookieVal.slice(idx + 1);
  if (!corpoB64 || !assinatura) return null;

  let payload;
  try {
    payload = JSON.parse(DEC.decode(base64UrlParaBytes(corpoB64)));
  } catch {
    return null;
  }
  if (!payload || typeof payload !== "object") return null;
  if (!Number.isInteger(payload.exp) || payload.exp <= agora) return null;
  if (typeof payload.role !== "string" || !["admin", "viewer", "tv"].includes(payload.role)) return null;
  const viewerToken = typeof env?.ADMIN_VIEWER_TOKEN === "string" ? env.ADMIN_VIEWER_TOKEN.trim() : "";
  const cookieDedicado = typeof env?.ADMIN_COOKIE_SECRET === "string" ? env.ADMIN_COOKIE_SECRET.trim() : "";
  if (payload.role === "viewer" && !viewerToken && !cookieDedicado) return null;

  const esperada = await assinarHmac(segredoCookie(env, payload.role), corpoB64);
  if (!(await igualTempoConstante(assinatura, esperada))) return null;

  return {
    ator: String(payload.ator || "admin").slice(0, 48),
    role: payload.role,
    expira_em: payload.exp,
    via: "cookie",
  };
}

export async function autenticarTokenDireto(env, token, atorOpcional = "") {
  const cfg = await verificarConfiguracaoAuthAdmin(env);
  if (!cfg.ok) return cfg;

  const limpo = typeof token === "string" ? token.trim() : "";
  if (!limpo) return { ok: false, status: 401, erro: "nao_autenticado" };

  if (await igualTempoConstante(limpo, cfg.adminToken)) {
    const ator = String(atorOpcional || "admin").replace(/[^\w.@ -]/g, "").trim().slice(0, 48) || "admin";
    return { ok: true, ator, role: "admin", via: "token" };
  }
  if (cfg.viewerToken && await igualTempoConstante(limpo, cfg.viewerToken)) {
    const ator = String(atorOpcional || "viewer").replace(/[^\w.@ -]/g, "").trim().slice(0, 48) || "viewer";
    return { ok: true, ator, role: "viewer", via: "token" };
  }
  return { ok: false, status: 401, erro: "credencial_invalida" };
}

export async function verificarAuthAdmin(req, env, {
  exigirAdmin = false,
  agora = Math.floor(Date.now() / 1000),
} = {}) {
  const cfg = await verificarConfiguracaoAuthAdmin(env);
  if (!cfg.ok) return cfg;

  let principal = null;

  // 1. Authorization: Bearer <token> (ignora tokens de sessao da TV).
  const aut = req.headers.get("authorization") || "";
  if (aut.startsWith("Bearer ")) {
    const token = aut.slice(7).trim();
    const resTok = await autenticarTokenDireto(env, token, req.headers.get("x-admin-ator") || "");
    if (!resTok.ok) return resTok;
    principal = resTok;
  }

  // 2. Cookie HMAC HttpOnly `nuvio_admin_sess`.
  if (!principal) {
    const cookieVal = lerCookiePorNome(req.headers.get("cookie") || "", COOKIE_NOME);
    if (cookieVal) {
      const sess = await validarCookieSessao(env, cookieVal, agora);
      if (sess) principal = sess;
    }
  }

  if (!principal) {
    return { ok: false, status: 401, erro: "nao_autenticado" };
  }

  // Role `tv` nunca tem acesso ao painel administrativo.
  if (principal.role === "tv") {
    return { ok: false, status: 403, erro: "acesso_negado_role" };
  }

  // Mutacoes exigem role "admin" estritamente.
  const metodo = String(req.method || "GET").toUpperCase();
  const ehMutacao = metodo !== "GET" && metodo !== "HEAD";
  if ((exigirAdmin || ehMutacao) && principal.role !== "admin") {
    return {
      ok: false,
      status: 403,
      erro: "permissao_insuficiente",
      detalhe: "Esta operacao exige perfil administrador (role admin).",
    };
  }

  return { ok: true, ...principal };
}
