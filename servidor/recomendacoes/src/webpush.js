// Web Push sem dependencias externas (apenas Web Crypto dos Cloudflare Workers):
//   - RFC 8292 (VAPID): JWT ES256 (`Authorization: vapid t=<jwt>, k=<pub>`)
//   - RFC 8291 + RFC 8188 (`Content-Encoding: aes128gcm`): ECDH P-256 efemero,
//     HKDF-SHA-256 e AES-128-GCM.
//
// FORMATO RECOMENDADO DAS CHAVES VAPID (funciona direto sem libs):
//   - `VAPID_PUBLICA`: 65 bytes raw uncompressed point `0x04 || x(32) || y(32)` em base64url
//     (87 chars) — tambem aceita JWK JSON serializado.
//   - `VAPID_PRIVADA`: 32 bytes raw escalar `d` em base64url (43 chars) — tambem aceita
//     PKCS8 (DER base64url/base64/PEM) ou JWK JSON serializado.
//   - `VAPID_CONTATO`: URI `mailto:...` ou `https://...` para a claim `sub` do JWT.

const enc = new TextEncoder();
const INFO_WEBPUSH_PREFIX = enc.encode("WebPush: info\0");
const INFO_CEK = enc.encode("Content-Encoding: aes128gcm\0");
const INFO_NONCE = enc.encode("Content-Encoding: nonce\0");
const RS_PADRAO = 4096;
const PAYLOAD_MAX = 3993; // 4096 - 86 (cabecalho RFC 8188) - 1 (delim 0x02) - 16 (tag GCM)
const VAPID_EXP_MAX_S = 12 * 3600;
const PUSH_PRAZO_MS = 10000;

export function b64url(bytes) {
  const u8 = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  let bin = "";
  for (let i = 0; i < u8.length; i++) bin += String.fromCharCode(u8[i]);
  return btoa(bin).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
}

export function deB64url(str) {
  if (typeof str !== "string" || !str || !/^[A-Za-z0-9_-]+=*$/.test(str)) {
    throw new Error("base64url invalido");
  }
  const semPad = str.replace(/=+$/, "");
  if (semPad.length % 4 === 1) throw new Error("base64url invalido");
  const b64 = semPad.replace(/-/g, "+").replace(/_/g, "/");
  const bin = atob(b64 + "===".slice((b64.length + 3) % 4));
  const out = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
  return out;
}

function concatBytes(...partes) {
  let total = 0;
  for (const p of partes) total += p.byteLength;
  const out = new Uint8Array(total);
  let off = 0;
  for (const p of partes) {
    const u8 = p instanceof Uint8Array ? p : new Uint8Array(p);
    out.set(u8, off);
    off += u8.byteLength;
  }
  return out;
}

function ipv4Reservado(h) {
  const m = /^(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})$/.exec(h);
  if (!m) return false;
  const [a, b] = [Number(m[1]), Number(m[2])];
  return a === 0 || a === 10 || a === 127 || a >= 224 ||
    (a === 100 && b >= 64 && b <= 127) ||   // CGNAT
    (a === 169 && b === 254) ||             // link-local / metadata
    (a === 172 && b >= 16 && b <= 31) ||
    (a === 192 && b === 168) ||
    (a === 192 && b === 0) ||
    (a === 198 && (b === 18 || b === 19));
}

// Endpoint Web Push deve ser https:// publico, sem credenciais, localhost,
// intranet ou faixa privada/loopback/link-local.
export function endpointPushValido(texto) {
  if (typeof texto !== "string" || !texto || texto.length > 2048) return null;
  let u;
  try { u = new URL(texto); } catch { return null; }
  if (u.protocol !== "https:") return null;
  if (u.username || u.password) return null;
  const h = u.hostname.toLowerCase();
  if (!h || h.startsWith("[") || h.includes(":")) return null;
  if (!h.includes(".")) return null;
  if (/\.(localhost|local|internal|lan|home\.arpa|intranet|corp)$/.test(h)) return null;
  if (ipv4Reservado(h)) return null;
  return u;
}

// Aceita base64url raw (65 bytes 0x04||x||y) ou string JWK P-256.
export function parseVapidPublica(pub) {
  if (typeof pub !== "string" || !pub.trim()) throw new Error("VAPID_PUBLICA ausente");
  const s = pub.trim();
  if (s.startsWith("{")) {
    const jwk = JSON.parse(s);
    if (jwk?.kty !== "EC" || jwk?.crv !== "P-256") throw new Error("JWK VAPID publica invalida");
    const x = deB64url(jwk.x);
    const y = deB64url(jwk.y);
    if (x.length !== 32 || y.length !== 32) throw new Error("Coordenadas P-256 invalidas");
    const raw65 = concatBytes(new Uint8Array([0x04]), x, y);
    return {
      raw65,
      b64u: b64url(raw65),
      jwk: { kty: "EC", crv: "P-256", x: b64url(x), y: b64url(y), ext: true },
    };
  }
  const raw65 = deB64url(s);
  if (raw65.length !== 65 || raw65[0] !== 0x04) throw new Error("VAPID_PUBLICA deve ter 65 bytes (0x04||x||y)");
  const x = raw65.slice(1, 33);
  const y = raw65.slice(33, 65);
  return {
    raw65,
    b64u: b64url(raw65),
    jwk: { kty: "EC", crv: "P-256", x: b64url(x), y: b64url(y), ext: true },
  };
}

export async function importarChavePublicaVapid(pub, usos = ["verify"]) {
  const { jwk } = parseVapidPublica(pub);
  return crypto.subtle.importKey("jwk", jwk, { name: "ECDSA", namedCurve: "P-256" }, true, usos);
}

// Aceita base64url scalar raw (32 bytes d), JWK JSON ou PKCS8 (base64url/base64/PEM).
export async function importarChavePrivadaVapid(priv, pub) {
  if (typeof priv !== "string" || !priv.trim()) throw new Error("VAPID_PRIVADA ausente");
  const s = priv.trim();
  if (s.startsWith("{")) {
    const jwk = JSON.parse(s);
    if (jwk?.kty !== "EC" || jwk?.crv !== "P-256" || typeof jwk?.d !== "string") {
      throw new Error("JWK VAPID privada invalida");
    }
    const p = (!jwk.x || !jwk.y) && pub ? parseVapidPublica(pub).jwk : jwk;
    return crypto.subtle.importKey(
      "jwk",
      { kty: "EC", crv: "P-256", x: p.x, y: p.y, d: jwk.d, ext: true },
      { name: "ECDSA", namedCurve: "P-256" },
      false,
      ["sign"]
    );
  }
  if (s.includes("-----BEGIN")) {
    const b64 = s.replace(/-----[^-]+-----|\s+/g, "");
    const der = Uint8Array.from(atob(b64), (c) => c.charCodeAt(0));
    return crypto.subtle.importKey("pkcs8", der, { name: "ECDSA", namedCurve: "P-256" }, false, ["sign"]);
  }
  const bytes = deB64url(s);
  if (bytes.length === 32) {
    const { jwk } = parseVapidPublica(pub);
    return crypto.subtle.importKey(
      "jwk",
      { kty: "EC", crv: "P-256", x: jwk.x, y: jwk.y, d: b64url(bytes), ext: true },
      { name: "ECDSA", namedCurve: "P-256" },
      false,
      ["sign"]
    );
  }
  return crypto.subtle.importKey("pkcs8", bytes, { name: "ECDSA", namedCurve: "P-256" }, false, ["sign"]);
}

// Exporta par de chaves VAPID no formato raw base64url (65 bytes pub / 32 bytes priv).
export async function exportarParVapidRaw(keyPair) {
  const pubRaw = new Uint8Array(await crypto.subtle.exportKey("raw", keyPair.publicKey));
  const jwkPriv = await crypto.subtle.exportKey("jwk", keyPair.privateKey);
  return {
    publica: b64url(pubRaw),
    privada: b64url(deB64url(jwkPriv.d)),
  };
}

// RFC 8292: assina JWT ES256 (exp <= 12h) para Authorization: vapid t=..., k=...
export async function assinarVapidJwt(aud, sub, pubB64u, privB64u, agoraS = Math.floor(Date.now() / 1000)) {
  const u = endpointPushValido(aud);
  if (!u) throw new Error("aud VAPID invalido");
  if (typeof sub !== "string" || !/^(mailto:[^\s]+@[^\s]+|https:\/\/[^\s]+)$/i.test(sub.trim())) {
    throw new Error("sub VAPID invalido");
  }
  const t = Math.floor(Number.isFinite(agoraS) ? agoraS : Date.now() / 1000);
  const exp = t + VAPID_EXP_MAX_S;
  const header = b64url(enc.encode(JSON.stringify({ typ: "JWT", alg: "ES256" })));
  const payload = b64url(enc.encode(JSON.stringify({ aud: u.origin, exp, sub: sub.trim() })));
  const corpo = `${header}.${payload}`;
  const chave = await importarChavePrivadaVapid(privB64u, pubB64u);
  const sig = new Uint8Array(await crypto.subtle.sign({ name: "ECDSA", hash: "SHA-256" }, chave, enc.encode(corpo)));
  return `${corpo}.${b64url(sig)}`;
}

async function derivarCekNonce(sharedSecret, authSecret, uaPub, asPub, salt) {
  const keyInfo = concatBytes(INFO_WEBPUSH_PREFIX, uaPub, asPub);
  const sharedHkdf = await crypto.subtle.importKey("raw", sharedSecret, "HKDF", false, ["deriveBits"]);
  const ikm = await crypto.subtle.deriveBits(
    { name: "HKDF", hash: "SHA-256", salt: authSecret, info: keyInfo },
    sharedHkdf,
    256
  );
  const ikmHkdf = await crypto.subtle.importKey("raw", ikm, "HKDF", false, ["deriveBits"]);
  const cekBytes = await crypto.subtle.deriveBits(
    { name: "HKDF", hash: "SHA-256", salt, info: INFO_CEK },
    ikmHkdf,
    128
  );
  const nonceBytes = await crypto.subtle.deriveBits(
    { name: "HKDF", hash: "SHA-256", salt, info: INFO_NONCE },
    ikmHkdf,
    96
  );
  return { cekBytes, nonceBytes };
}

// RFC 8291 + RFC 8188 (aes128gcm).
export async function criptografarWebPush(p256dhB64u, authB64u, payloadBytes) {
  const uaPub = deB64url(p256dhB64u);
  if (uaPub.length !== 65 || uaPub[0] !== 0x04) throw new Error("p256dh invalido");
  const authSecret = deB64url(authB64u);
  if (authSecret.length !== 16) throw new Error("auth invalido");
  const payload = typeof payloadBytes === "string"
    ? enc.encode(payloadBytes)
    : (payloadBytes instanceof Uint8Array ? payloadBytes : new Uint8Array(payloadBytes));
  if (payload.byteLength > PAYLOAD_MAX) throw new Error("payload Web Push grande demais");

  const uaKey = await crypto.subtle.importKey("raw", uaPub, { name: "ECDH", namedCurve: "P-256" }, false, []);
  const asKP = await crypto.subtle.generateKey({ name: "ECDH", namedCurve: "P-256" }, true, ["deriveBits"]);
  const asPub = new Uint8Array(await crypto.subtle.exportKey("raw", asKP.publicKey));

  const sharedSecret = await crypto.subtle.deriveBits({ name: "ECDH", public: uaKey }, asKP.privateKey, 256);
  const salt = crypto.getRandomValues(new Uint8Array(16));
  const { cekBytes, nonceBytes } = await derivarCekNonce(sharedSecret, authSecret, uaPub, asPub, salt);

  const padded = concatBytes(payload, new Uint8Array([0x02]));
  const aesKey = await crypto.subtle.importKey("raw", cekBytes, { name: "AES-GCM" }, false, ["encrypt"]);
  const ciphertext = new Uint8Array(
    await crypto.subtle.encrypt({ name: "AES-GCM", iv: nonceBytes, tagLength: 128 }, aesKey, padded)
  );

  const rsBuf = new Uint8Array(5);
  new DataView(rsBuf.buffer).setUint32(0, RS_PADRAO, false);
  rsBuf[4] = asPub.length; // idlen = 65

  return concatBytes(salt, rsBuf, asPub, ciphertext);
}

// Helper de teste para provar ida e volta RFC 8291 com a chave privada ECDH do browser.
export async function descriptografarWebPushParaTeste(uaPrivateKey, uaPubB64u, authB64u, bodyBytes) {
  const body = bodyBytes instanceof Uint8Array ? bodyBytes : new Uint8Array(bodyBytes);
  if (body.length < 22) throw new Error("corpo aes128gcm curto");
  const salt = body.slice(0, 16);
  const rs = new DataView(body.buffer, body.byteOffset + 16, 4).getUint32(0, false);
  const idlen = body[20];
  if (idlen !== 65 || body.length < 21 + idlen + 17 || rs < 18) throw new Error("cabecalho aes128gcm invalido");
  const asPub = body.slice(21, 21 + idlen);
  const ciphertext = body.slice(21 + idlen);

  const uaPub = deB64url(uaPubB64u);
  const authSecret = deB64url(authB64u);
  const asKey = await crypto.subtle.importKey("raw", asPub, { name: "ECDH", namedCurve: "P-256" }, false, []);
  const sharedSecret = await crypto.subtle.deriveBits({ name: "ECDH", public: asKey }, uaPrivateKey, 256);
  const { cekBytes, nonceBytes } = await derivarCekNonce(sharedSecret, authSecret, uaPub, asPub, salt);

  const aesKey = await crypto.subtle.importKey("raw", cekBytes, { name: "AES-GCM" }, false, ["decrypt"]);
  const padded = new Uint8Array(
    await crypto.subtle.decrypt({ name: "AES-GCM", iv: nonceBytes, tagLength: 128 }, aesKey, ciphertext)
  );
  let fim = padded.length;
  while (fim > 0 && padded[fim - 1] === 0x00) fim--;
  if (fim === 0 || padded[fim - 1] !== 0x02) throw new Error("delimitador 0x02 ausente");
  return padded.slice(0, fim - 1);
}

export async function enviarWebPush(sub, payloadJson, env, agoraS = Math.floor(Date.now() / 1000), { ttl = 60, urgency = "high", topic = "" } = {}) {
  const u = endpointPushValido(sub?.endpoint);
  if (!u) return { status: 0, ok: false, apagar: false, erro: "endpoint invalido" };
  if (!env?.VAPID_PUBLICA || !env?.VAPID_PRIVADA || !env?.VAPID_CONTATO) {
    return { status: 0, ok: false, apagar: false, erro: "sem vapid" };
  }
  let pub, jwt, corpo;
  try {
    pub = parseVapidPublica(env.VAPID_PUBLICA);
    jwt = await assinarVapidJwt(u.origin, env.VAPID_CONTATO, pub.b64u, env.VAPID_PRIVADA, agoraS);
    const texto = typeof payloadJson === "string" ? payloadJson : JSON.stringify(payloadJson);
    corpo = await criptografarWebPush(sub.p256dh, sub.auth, enc.encode(texto));
  } catch {
    return { status: 0, ok: false, apagar: false, erro: "criptografia" };
  }

  const ctl = new AbortController();
  const relogio = setTimeout(() => ctl.abort(), PUSH_PRAZO_MS);
  try {
    const r = await fetch(u.toString(), {
      method: "POST",
      redirect: "manual",
      signal: ctl.signal,
      headers: {
        authorization: `vapid t=${jwt}, k=${pub.b64u}`,
        "content-encoding": "aes128gcm",
        "content-type": "application/octet-stream",
        ttl: String(ttl),
        urgency,
        ...(topic ? { topic } : {}),   // o aviso novo toma o lugar do que ainda nao chegou
      },
      body: corpo,
    });
    return { status: r.status, ok: r.ok, apagar: r.status === 404 || r.status === 410 };
  } catch {
    return { status: 0, ok: false, apagar: false, erro: "rede" };
  } finally {
    clearTimeout(relogio);
  }
}
