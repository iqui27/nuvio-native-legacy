// Nuvio Companion + Web Push (RFC 8291 + RFC 8292) contra o WORKER INTEIRO
// (src/index.js -> fetch/scheduled) com SQLite em memoria e Web Crypto real.
//   node --test servidor/recomendacoes/teste-companion.mjs
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import worker from "./src/index.js";
import { conferirCompanion, conferirRevogacaoCompanion } from "../juntos/src/bilhete.js";
import { TvLogica } from "../juntos/src/tvlogica.js";
import {
  assinarVapidJwt,
  b64url,
  criptografarWebPush,
  deB64url,
  descriptografarWebPushParaTeste,
  endpointPushValido,
  enviarWebPush,
  exportarParVapidRaw,
  importarChavePublicaVapid,
} from "./src/webpush.js";

const MIGRACOES = [
  "schema.sql",
  "migracao-001-avatar-nota.sql",
  "migracao-002-descobrivel.sql",
  "migracao-003-registro.sql",
  "migracao-004-triagem.sql",
  "migracao-005-amigos.sql",
  "migracao-006-social.sql",
  "migracao-007-resposta.sql",
  "migracao-008-identidade.sql",
  "migracao-009-enquete.sql",
  "migracao-010-juntos.sql",
  "migracao-011-diario.sql",
  "migracao-022-vaitocar.sql",
  "migracao-023-diario-sync.sql",
  "migracao-024-companion.sql",
  "migracao-025-jornadas-social.sql",
  "migracao-026-grupo.sql",
  "migracao-029-companion-avisos.sql",
  "migracao-030-companion-pareamento.sql",
  "migracao-031-companion-lista-tvs.sql",
];

const SEGREDO = "segredo-companion-teste";
const TV_A = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
const TV_B = "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";

function banco(t, semCompanion = false) {
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => sqlite.close());
  for (const m of MIGRACOES) {
    if (semCompanion && /-companion/.test(m)) continue;
    for (const cmd of readFileSync(new URL(m, import.meta.url), "utf8").split(/;\s*\n/)) {
      const c = cmd.replace(/^\s*--.*$/gm, "").trim();
      if (!c) continue;
      try { sqlite.exec(c); } catch (e) { if (!/duplicate column/.test(String(e.message))) throw e; }
    }
  }
  if (semCompanion) {
    sqlite.exec("DROP TABLE IF EXISTS companion_push; DROP TABLE IF EXISTS companion_dispositivo; DROP TABLE IF EXISTS companion_codigo; DROP TABLE IF EXISTS companion_tv;");
  }
  const stmt = (sql, valores) => {
    const st = sqlite.prepare(sql);
    const isSelect = /^\s*(SELECT|WITH)\b/i.test(sql);
    return {
      first: async () => st.get(...valores) ?? null,
      all: async () => ({ results: st.all(...valores) }),
      run: async () => {
        const r = st.run(...valores);
        return { meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } };
      },
      _exec() {
        if (isSelect) return { results: st.all(...valores) };
        if (/\bRETURNING\b/i.test(sql)) {
          const results = st.all(...valores);
          return { results, meta: { changes: results.length } };
        }
        const r = st.run(...valores);
        return { meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } };
      },
    };
  };
  const DB = {
    prepare(sql) {
      const base = stmt(sql, []);
      return { ...base, bind: (...v) => stmt(sql, v) };
    },
    async batch(lista) {
      sqlite.exec("BEGIN");
      try {
        const res = lista.map((s) => s._exec());
        sqlite.exec("COMMIT");
        return res;
      } catch (e) {
        sqlite.exec("ROLLBACK");
        throw e;
      }
    },
  };
  const sessao = (token, id, nome) => sqlite.prepare(
    "INSERT INTO sessao (hash, id, nome, expira) VALUES (?, ?, ?, 9999999999)"
  ).run(createHash("sha256").update(`nuvio:${token}`).digest("hex"), id, nome);
  sessao("tok-a", "nuvio:aaa", "Henrique");
  sessao("tok-b", "nuvio:bbb", "Gustavo");
  return { sqlite, DB };
}

async function verificarBilheteHmac(bilhete, segredo = SEGREDO) {
  const [corpo, sigB64] = bilhete.split(".");
  assert.ok(corpo && sigB64);
  const key = await crypto.subtle.importKey(
    "raw",
    new TextEncoder().encode(segredo),
    { name: "HMAC", hash: "SHA-256" },
    false,
    ["verify"]
  );
  const ok = await crypto.subtle.verify("HMAC", key, deB64url(sigB64), new TextEncoder().encode(corpo));
  assert.equal(ok, true, "HMAC do bilhete deve conferir");
  return JSON.parse(new TextDecoder().decode(deB64url(corpo)));
}

async function gerarChavesTeste() {
  const vapidKP = await crypto.subtle.generateKey({ name: "ECDSA", namedCurve: "P-256" }, true, ["sign", "verify"]);
  const raw = await exportarParVapidRaw(vapidKP);
  const pkcs8Der = new Uint8Array(await crypto.subtle.exportKey("pkcs8", vapidKP.privateKey));
  const jwkPriv = await crypto.subtle.exportKey("jwk", vapidKP.privateKey);
  const uaKP = await crypto.subtle.generateKey({ name: "ECDH", namedCurve: "P-256" }, true, ["deriveBits"]);
  const uaPubRaw = new Uint8Array(await crypto.subtle.exportKey("raw", uaKP.publicKey));
  const auth = crypto.getRandomValues(new Uint8Array(16));
  return {
    vapidKP,
    vapidPublica: raw.publica,
    vapidPrivada: raw.privada,
    vapidPrivadaPkcs8: b64url(pkcs8Der),
    vapidPrivadaJwk: JSON.stringify(jwkPriv),
    uaKP,
    p256dh: b64url(uaPubRaw),
    auth: b64url(auth),
  };
}

function cenario(t, extra = {}) {
  const { sqlite, DB } = banco(t, extra.semCompanion);
  const env = {
    DB,
    SUPABASE_URL: "https://sb.test",
    SUPABASE_ANON_KEY: "anon",
    TRAKT_CLIENT_ID: "tc",
    SALA_SEGREDO: SEGREDO,
    JUNTOS_URL: "https://juntos.test",
    ...(extra.env || {}),
  };
  const apiTv = async (token, metodo, rota, corpo, perfil) => {
    const headers = { authorization: `Bearer ${token}`, "x-nuvio-auth": "nuvio" };
    if (perfil) headers["x-nuvio-perfil"] = String(perfil);
    const res = await worker.fetch(new Request("https://w.test" + rota, {
      method: metodo,
      headers,
      body: metodo === "POST" ? JSON.stringify(corpo ?? {}) : undefined,
    }), env);
    const txt = await res.text();
    let body = null;
    try { body = txt ? JSON.parse(txt) : null; } catch { body = txt; }
    return { status: res.status, body, headers: res.headers };
  };
  const apiPub = async (rota, corpo, ip = "10.20.30.40", metodo = "POST", rawBody = undefined) => {
    const res = await worker.fetch(new Request("https://w.test" + rota, {
      method: metodo,
      headers: { "cf-connecting-ip": ip, "content-type": "application/json" },
      body: metodo === "POST" ? (rawBody !== undefined ? rawBody : JSON.stringify(corpo ?? {})) : undefined,
    }), env);
    const txt = await res.text();
    let body = null;
    try { body = txt ? JSON.parse(txt) : null; } catch { body = txt; }
    return { status: res.status, body, txt, headers: res.headers };
  };
  return { sqlite, env, apiTv, apiPub };
}

test("Web Push RFC 8291 (aes128gcm) + RFC 8292 (VAPID ES256) ida e volta real", async (t) => {
  const ch = await gerarChavesTeste();
  assert.equal(deB64url(ch.vapidPublica).length, 65);
  assert.equal(deB64url(ch.vapidPublica)[0], 0x04);
  assert.equal(deB64url(ch.vapidPrivada).length, 32);

  // 1. Assinar e verificar JWT ES256 (RFC 8292) nos tres formatos de chave privada.
  const agoraS = Math.floor(Date.now() / 1000);
  const pubKey = await importarChavePublicaVapid(ch.vapidPublica);
  for (const priv of [ch.vapidPrivada, ch.vapidPrivadaJwk, ch.vapidPrivadaPkcs8]) {
    const jwt = await assinarVapidJwt("https://push.exemplo.com/v1/abc", "mailto:contato@nuvio.app", ch.vapidPublica, priv, agoraS);
    const partes = jwt.split(".");
    assert.equal(partes.length, 3);
    const hdr = JSON.parse(new TextDecoder().decode(deB64url(partes[0])));
    const claims = JSON.parse(new TextDecoder().decode(deB64url(partes[1])));
    assert.equal(hdr.alg, "ES256");
    assert.equal(hdr.typ, "JWT");
    assert.equal(claims.aud, "https://push.exemplo.com");
    assert.equal(claims.sub, "mailto:contato@nuvio.app");
    assert.ok(claims.exp > agoraS && claims.exp - agoraS <= 12 * 3600);
    const okSig = await crypto.subtle.verify(
      { name: "ECDSA", hash: "SHA-256" },
      pubKey,
      deB64url(partes[2]),
      new TextEncoder().encode(`${partes[0]}.${partes[1]}`)
    );
    assert.equal(okSig, true, "assinatura ES256 do VAPID JWT deve verificar com a chave publica");
  }

  // 2. Criptografia RFC 8291 + cabecalho RFC 8188 + descriptografia com chave privada UA.
  const payload = JSON.stringify({ title: "TV da Sala", body: "Toque para digitar a busca na TV", motivo: "chamar_busca" });
  const cifrado = await criptografarWebPush(ch.p256dh, ch.auth, new TextEncoder().encode(payload));
  assert.equal(new DataView(cifrado.buffer, cifrado.byteOffset + 16, 4).getUint32(0, false), 4096);
  assert.equal(cifrado[20], 65);
  assert.equal(cifrado[21], 0x04);
  const aberto = await descriptografarWebPushParaTeste(ch.uaKP.privateKey, ch.p256dh, ch.auth, cifrado);
  assert.equal(new TextDecoder().decode(aberto), payload);

  // 3. Validacao de endpoint SSRF e envio HTTP com headers RFC 8291/8292 + status 410.
  for (const ruim of [
    "http://fcm.googleapis.com/fcm/send/1",
    "https://localhost/push",
    "https://127.0.0.1/push",
    "https://10.0.0.1/push",
    "https://192.168.1.50/push",
    "https://169.254.169.254/latest",
    "https://[::1]/push",
    "https://user:pass@fcm.googleapis.com/send/1",
  ]) {
    assert.equal(endpointPushValido(ruim), null, "endpoint inseguro recusado: " + ruim);
  }
  assert.ok(endpointPushValido("https://fcm.googleapis.com/fcm/send/abc123"));

  const origFetch = globalThis.fetch;
  let capturado = null;
  let respostaStatus = 201;
  globalThis.fetch = async (url, init) => {
    capturado = { url, init };
    return new Response("", { status: respostaStatus });
  };
  t.after(() => { globalThis.fetch = origFetch; });

  const envPush = {
    VAPID_PUBLICA: ch.vapidPublica,
    VAPID_PRIVADA: ch.vapidPrivada,
    VAPID_CONTATO: "mailto:contato@nuvio.app",
  };
  const r201 = await enviarWebPush(
    { endpoint: "https://web.push.apple.com/sub/123", p256dh: ch.p256dh, auth: ch.auth },
    { title: "TV", body: "Chamando" },
    envPush,
    agoraS
  );
  assert.deepEqual(r201, { status: 201, ok: true, apagar: false });
  assert.equal(capturado.init.headers["content-encoding"], "aes128gcm");
  assert.equal(capturado.init.headers.ttl, "60");
  assert.equal(capturado.init.headers.urgency, "high");
  assert.match(capturado.init.headers.authorization, /^vapid t=[^,]+, k=[A-Za-z0-9_-]+$/);
  const decHttp = await descriptografarWebPushParaTeste(ch.uaKP.privateKey, ch.p256dh, ch.auth, capturado.init.body);
  assert.deepEqual(JSON.parse(new TextDecoder().decode(decHttp)), { title: "TV", body: "Chamando" });

  respostaStatus = 410;
  const r410 = await enviarWebPush(
    { endpoint: "https://web.push.apple.com/sub/123", p256dh: ch.p256dh, auth: ch.auth },
    { title: "TV", body: "Chamando" },
    envPush,
    agoraS
  );
  assert.deepEqual(r410, { status: 410, ok: false, apagar: true });

  respostaStatus = 404;
  const r404 = await enviarWebPush(
    { endpoint: "https://web.push.apple.com/sub/123", p256dh: ch.p256dh, auth: ch.auth },
    { title: "TV", body: "Chamando" },
    envPush,
    agoraS
  );
  assert.deepEqual(r404, { status: 404, ok: false, apagar: true });
});

test("503 limpo sem SALA_SEGREDO, sem JUNTOS_URL ou sem migracao 024", async (t) => {
  const semSeg = cenario(t, { env: { SALA_SEGREDO: "" } });
  assert.equal((await semSeg.apiTv("tok-a", "POST", "/v1/companion/tv/sessao", { tvId: TV_A })).status, 503);
  assert.equal((await semSeg.apiPub("/v1/companion/parear/resgatar", { codigo: "123456" })).status, 503);

  const semUrl = cenario(t, { env: { JUNTOS_URL: "" } });
  assert.equal((await semUrl.apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", { tvId: TV_A })).status, 503);

  const semTab = cenario(t, { semCompanion: true });
  assert.equal((await semTab.apiTv("tok-a", "POST", "/v1/companion/tv/sessao", { tvId: TV_A })).status, 503);
  assert.equal((await semTab.apiPub("/v1/companion/celular/sessao", { tvId: TV_A, celId: TV_B, celSegredo: "x" })).status, 503);
});

test("fluxo completo: tv/sessao -> parear/iniciar -> resgatar (uso unico) -> confirmar -> reconectar -> escopo -> revogar", async (t) => {
  const ch = await gerarChavesTeste();
  const { sqlite, apiTv, apiPub } = cenario(t, { env: { VAPID_PUBLICA: ch.vapidPublica } });

  // 1. TV abre sessao e ganha bilhete tipo=tv (exp <= 300s).
  const sTv = await apiTv("tok-a", "POST", "/v1/companion/tv/sessao", {
    tvId: TV_A, nomeTv: "TV da Sala", perfil: 2, perfilNome: "Henrique", inf: 0, geracao: 3,
  });
  assert.equal(sTv.status, 200);
  assert.equal(sTv.body.ok, 1);
  assert.equal(sTv.body.ws, "wss://juntos.test/tv/ws");
  assert.equal(sTv.body.web, "https://juntos.test/c");
  assert.deepEqual(sTv.body.dispositivos, []);
  const bTv = await verificarBilheteHmac(sTv.body.bilhete);
  assert.equal(bTv.tipo, "tv");
  assert.equal(bTv.tvId, TV_A);
  assert.equal(bTv.conta, "nuvio:aaa");
  assert.equal(bTv.geracao, 3);
  assert.equal(bTv.perfil, 2);

  // Outra conta nao pode sequestrar o mesmo tvId.
  assert.equal((await apiTv("tok-b", "POST", "/v1/companion/tv/sessao", { tvId: TV_A, nomeTv: "Invasor" })).status, 403);

  // 2. Perfil infantil nao inicia pareamento.
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", {
    tvId: TV_A, nomeTv: "TV da Sala", perfil: 2, escopo: "perfil", infantil: 1,
  })).status, 403);

  // 3. Inicia pareamento com escopo "perfil".
  const ini = await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", {
    tvId: TV_A, nomeTv: "TV da Sala", perfil: 2, perfilNome: "Henrique", escopo: "perfil", infantil: 0,
  });
  assert.equal(ini.status, 200);
  assert.match(ini.body.codigo, /^\d{6}$/);
  assert.equal(ini.body.pagina, "https://juntos.test/c");
  assert.equal(ini.body.url, `https://juntos.test/c/${ini.body.codigo}`);

  // 4. Celular resgata codigo (aceitando espaco no meio) e codigo vira uso unico.
  const codComEspaco = ini.body.codigo.slice(0, 3) + " " + ini.body.codigo.slice(3);
  const [r1, r2] = await Promise.all([
    apiPub("/v1/companion/parear/resgatar", { codigo: codComEspaco, nomeCel: "Pixel 9" }, "1.1.1.1"),
    apiPub("/v1/companion/parear/resgatar", { codigo: ini.body.codigo, nomeCel: "Outro" }, "2.2.2.2"),
  ]);
  const ganhador = [r1, r2].find((x) => x.status === 200);
  const perdedor = [r1, r2].find((x) => x.status !== 200);
  assert.ok(ganhador, "exatamente um resgate vence");
  assert.equal(perdedor.status, 404, "segundo resgate simultaneo falha 404");
  assert.equal(ganhador.body.estado, "pendente");
  assert.equal(ganhador.body.escopo, "perfil");
  assert.equal(ganhador.body.perfilDono, 2);
  assert.equal(ganhador.body.vapidPublica, ch.vapidPublica);
  const bPend = await verificarBilheteHmac(ganhador.body.bilhete);
  assert.equal(bPend.tipo, "cel");
  assert.equal(bPend.pendente, 1);
  assert.equal(bPend.escopo, "perfil");
  assert.equal(bPend.perfilDono, 2);

  const { celId, celSegredo } = ganhador.body;
  // Segredo nunca e salvo em texto puro no banco.
  const rowDev = sqlite.prepare("SELECT * FROM companion_dispositivo WHERE cel_id = ?").get(celId);
  assert.notEqual(rowDev.segredo_hash, celSegredo);

  // Enquanto pendente, /celular/sessao devolve estado pendente e /push/assinar recusa.
  const sesPend = await apiPub("/v1/companion/celular/sessao", { tvId: TV_A, celId, celSegredo });
  assert.equal(sesPend.status, 200);
  assert.equal(sesPend.body.estado, "pendente");
  assert.equal((await apiPub("/v1/companion/push/assinar", {
    tvId: TV_A, celId, celSegredo,
    endpoint: "https://fcm.googleapis.com/fcm/send/1", p256dh: ch.p256dh, auth: ch.auth,
  })).status, 403);

  // 5. Outra conta nao confirma; TV da conta confirma.
  assert.equal((await apiTv("tok-b", "POST", "/v1/companion/parear/confirmar", { tvId: TV_A, celId, aceitar: 1 })).status, 403);
  const conf = await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar", { tvId: TV_A, celId, aceitar: 1 });
  assert.equal(conf.status, 200);
  assert.equal(conf.body.estado, "ativo");
  assert.equal((await verificarBilheteHmac(conf.body.bilhete)).pendente, 0);

  // 6. Reconectar sem QR via /celular/sessao preserva escopo e perfilDono e entrega bilhete ativo.
  const sesAtiva = await apiPub("/v1/companion/celular/sessao", { tvId: TV_A, celId, celSegredo });
  assert.equal(sesAtiva.status, 200);
  assert.equal(sesAtiva.body.estado, "ativo");
  assert.equal(sesAtiva.body.escopo, "perfil");
  assert.equal(sesAtiva.body.perfilDono, 2);
  assert.equal((await verificarBilheteHmac(sesAtiva.body.bilhete)).pendente, 0);

  // 7. Lista de dispositivos nao expoe segredo_hash nem endpoint.
  const lista = await apiTv("tok-a", "GET", `/v1/companion/dispositivos?tvId=${TV_A}`);
  assert.equal(lista.status, 200);
  assert.equal(lista.body.dispositivos.length, 1);
  assert.equal(lista.body.dispositivos[0].celId, celId);
  assert.equal(lista.body.dispositivos[0].pushAtivo, 0);
  assert.equal(lista.body.dispositivos[0].segredo_hash, undefined);
  assert.equal(lista.body.dispositivos[0].endpoint, undefined);

  // 8. Recusar um segundo pareamento bloqueia reconexao (403).
  const ini2 = await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", { tvId: TV_A, escopo: "casa" });
  const resg2 = await apiPub("/v1/companion/parear/resgatar", { codigo: ini2.body.codigo, nomeCel: "Intruso" });
  assert.equal(resg2.body.escopo, "casa");
  const recusa = await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar", {
    tvId: TV_A, celId: resg2.body.celId, aceitar: 0,
  });
  assert.equal(recusa.status, 200);
  assert.equal(recusa.body.estado, "revogado");
  assert.equal((await apiPub("/v1/companion/celular/sessao", {
    tvId: TV_A, celId: resg2.body.celId, celSegredo: resg2.body.celSegredo,
  })).status, 403);

  // Mudar quem usa: valida a entrada, muda a lista e volta para um perfil so.
  const escopo = (corpo, tok = "tok-a") => apiTv(tok, "POST", "/v1/companion/dispositivos/escopo", { tvId: TV_A, celId, ...corpo });
  assert.equal((await escopo({ escopo: "todos" })).status, 400);
  assert.equal((await escopo({ escopo: "perfil" })).status, 400);
  assert.notEqual((await escopo({ escopo: "casa" }, "tok-b")).status, 200);
  assert.equal((await escopo({ escopo: "casa" })).body.escopo, "casa");
  assert.equal((await apiTv("tok-a", "GET", `/v1/companion/dispositivos?tvId=${TV_A}`)).body.dispositivos[0].escopo, "casa");
  assert.equal((await escopo({ escopo: "perfil", perfil: 2 })).body.perfilDono, 2);
  assert.equal((await escopo({ celId: resg2.body.celId, escopo: "casa" })).status, 404);

  // 9. Revogacao do dispositivo ativo bloqueia reconexao e remove da lista.
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/dispositivos/revogar", { tvId: TV_A, celId })).status, 200);
  assert.equal((await apiPub("/v1/companion/celular/sessao", { tvId: TV_A, celId, celSegredo })).status, 403);
  assert.equal((await apiTv("tok-a", "GET", `/v1/companion/dispositivos?tvId=${TV_A}`)).body.dispositivos.length, 0);
});

test("assinar push (validacoes SSRF/chaves), chamar push (allowlist, sem vazar PIN/query, semVapid, limpeza 410) e limpeza scheduled", async (t) => {
  t.mock.method(Date, "now", () => 1_760_000_040_000);
  const ch = await gerarChavesTeste();
  const { sqlite, env, apiTv, apiPub } = cenario(t);

  await apiTv("tok-a", "POST", "/v1/companion/tv/sessao", { tvId: TV_A, nomeTv: "Sala", perfil: 1, perfilNome: "Henrique" });
  const ini = await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", { tvId: TV_A, escopo: "casa" });
  const resg = await apiPub("/v1/companion/parear/resgatar", { codigo: ini.body.codigo, nomeCel: "iPhone" });
  const { celId, celSegredo } = resg.body;
  await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar", { tvId: TV_A, celId, aceitar: 1 });

  // Rejeicoes em /push/assinar: HTTP, localhost, IP privado, p256dh/auth invalidos.
  for (const bad of [
    { endpoint: "http://fcm.googleapis.com/send/1", p256dh: ch.p256dh, auth: ch.auth },
    { endpoint: "https://localhost/send/1", p256dh: ch.p256dh, auth: ch.auth },
    { endpoint: "https://192.168.0.5/send/1", p256dh: ch.p256dh, auth: ch.auth },
    { endpoint: "https://127.0.0.1/send/1", p256dh: ch.p256dh, auth: ch.auth },
    { endpoint: "https://fcm.googleapis.com/send/1", p256dh: b64url(new Uint8Array(64)), auth: ch.auth },
    { endpoint: "https://fcm.googleapis.com/send/1", p256dh: b64url(new Uint8Array(65).fill(0x02)), auth: ch.auth },
    { endpoint: "https://fcm.googleapis.com/send/1", p256dh: ch.p256dh, auth: b64url(new Uint8Array(15)) },
  ]) {
    const r = await apiPub("/v1/companion/push/assinar", { tvId: TV_A, celId, celSegredo, ...bad });
    assert.equal(r.status, 400);
  }

  // Assinatura valida.
  assert.equal((await apiPub("/v1/companion/push/assinar", {
    tvId: TV_A, celId, celSegredo,
    endpoint: "https://fcm.googleapis.com/fcm/send/sub-ok", p256dh: ch.p256dh, auth: ch.auth,
  })).status, 200);
  const lista1 = await apiTv("tok-a", "GET", `/v1/companion/dispositivos?tvId=${TV_A}`);
  assert.equal(lista1.body.dispositivos[0].pushAtivo, 1);
  assert.equal(lista1.body.dispositivos[0].endpoint, undefined);

  // Sem VAPID configurado: 200 { ok: 1, enviados: 0, semVapid: 1 }.
  const semV = await apiTv("tok-a", "POST", "/v1/companion/push/chamar", {
    tvId: TV_A, motivo: "chamar_busca",
  });
  assert.deepEqual(semV.body, { ok: 1, enviados: 0, semVapid: 1 });

  // Configura VAPID e intercepta fetch.
  env.VAPID_PUBLICA = ch.vapidPublica;
  env.VAPID_PRIVADA = ch.vapidPrivada;
  env.VAPID_CONTATO = "mailto:contato@nuvio.app";

  // Allowlist estrita de motivo.
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/push/chamar", {
    tvId: TV_A, motivo: "digite_pin_agora",
  })).status, 400);

  const origFetch = globalThis.fetch;
  let pushStatus = 201;
  let ultimoPushBody = null;
  globalThis.fetch = async (_url, init) => {
    ultimoPushBody = init.body;
    return new Response("", { status: pushStatus });
  };
  t.after(() => { globalThis.fetch = origFetch; });

  // Envia com campos sensiveis no request e prova que nunca vazam na notificacao.
  const chOk = await apiTv("tok-a", "POST", "/v1/companion/push/chamar", {
    tvId: TV_A,
    celId,
    motivo: "chamar_busca",
    perfilNome: "Henrique",
    query: "busca-secreta-123",
    pin: "9876",
    senha: "minha-senha-secreta",
  });
  assert.deepEqual(chOk.body, { ok: 1, enviados: 1, removidos: 0 });
  const dec = JSON.parse(new TextDecoder().decode(
    await descriptografarWebPushParaTeste(ch.uaKP.privateKey, ch.p256dh, ch.auth, ultimoPushBody)
  ));
  assert.equal(dec.motivo, "chamar_busca");
  assert.equal(dec.url, "/c");
  const txtDec = JSON.stringify(dec);
  assert.ok(!txtDec.includes("busca-secreta-123") && !txtDec.includes("9876") && !txtDec.includes("minha-senha-secreta"));

  // Titulo e perfil so em `detalhe`; o texto padrao e discreto.
  await apiTv("tok-a", "POST", "/v1/companion/push/chamar", {
    tvId: TV_A, celId, motivo: "convite_sala", perfilNome: "Henrique", titulo: "Duna",
  });
  const sala = JSON.parse(new TextDecoder().decode(
    await descriptografarWebPushParaTeste(ch.uaKP.privateKey, ch.p256dh, ch.auth, ultimoPushBody)
  ));
  assert.deepEqual([sala.title, sala.body], ["TV", "Convite para assistir junto na TV"]);
  assert.deepEqual(sala.detalhe, { title: "TV (Henrique)", body: "Convite para assistir junto: Duna" });

  const chamadaGrupo = await apiTv("tok-a", "POST", "/v1/companion/push/chamar", {
    tvId: TV_A, celId, motivo: "chamar_grupo",
  });
  assert.equal(chamadaGrupo.body.enviados, 1);
  const conviteGrupo = JSON.parse(new TextDecoder().decode(
    await descriptografarWebPushParaTeste(ch.uaKP.privateKey, ch.p256dh, ch.auth, ultimoPushBody)
  ));
  assert.equal(conviteGrupo.motivo, "chamar_grupo");
  assert.equal(conviteGrupo.url, "/c#votacao");

  // HTTP 410 remove assinatura automaticamente de companion_push.
  pushStatus = 410;
  const ch410 = await apiTv("tok-a", "POST", "/v1/companion/push/chamar", {
    tvId: TV_A, motivo: "convite_sala", titulo: "Duna",
  });
  assert.deepEqual(ch410.body, { ok: 1, enviados: 0, removidos: 1 });
  const lista2 = await apiTv("tok-a", "GET", `/v1/companion/dispositivos?tvId=${TV_A}`);
  assert.equal(lista2.body.dispositivos[0].pushAtivo, 0);

  // Rate limit 10/min por conta em push/chamar (4 ja foram usados acima, +6 ok, 11o -> 429).
  for (let i = 0; i < 6; i++) {
    assert.equal((await apiTv("tok-a", "POST", "/v1/companion/push/chamar", { tvId: TV_A, motivo: "chamar_central" })).status, 200);
  }
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/push/chamar", { tvId: TV_A, motivo: "chamar_central" })).status, 429);

  // Limpeza scheduled(): apaga codigos expirados e dispositivos revogados > 30 dias.
  const agoraS = Math.floor(Date.now() / 1000);
  sqlite.prepare("INSERT INTO companion_codigo (codigo, tv_id, conta, nome_tv, expira, criado) VALUES ('999999', ?, 'nuvio:aaa', 'Sala', ?, ?)")
    .run(TV_A, agoraS - 10, agoraS - 400);
  sqlite.prepare("INSERT INTO companion_dispositivo (tv_id, cel_id, conta, nome, segredo_hash, estado, criado, visto_em, revogado) VALUES (?, ?, 'nuvio:aaa', 'Velho', 'h', 'revogado', ?, ?, 1)")
    .run(TV_A, "cccccccccccccccccccccccccccccccc", agoraS - 40 * 86400, agoraS - 35 * 86400);
  sqlite.prepare("INSERT INTO companion_dispositivo (tv_id, cel_id, conta, nome, segredo_hash, estado, criado, visto_em, revogado) VALUES (?, ?, 'nuvio:aaa', 'Recente', 'h', 'revogado', ?, ?, 1)")
    .run(TV_A, "dddddddddddddddddddddddddddddddd", agoraS - 5 * 86400, agoraS - 5 * 86400);
  await worker.scheduled({}, env);
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM companion_codigo WHERE codigo = '999999'").get().n, 0);
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM companion_dispositivo WHERE cel_id = 'cccccccccccccccccccccccccccccccc'").get().n, 0);
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM companion_dispositivo WHERE cel_id = 'dddddddddddddddddddddddddddddddd'").get().n, 1);
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM companion_dispositivo WHERE cel_id = ?").get(celId).n, 1);
});

test("push respeita perfil, exceto, validade por motivo e desconexao pelo celular", async (t) => {
  t.mock.method(Date, "now", () => 1_760_000_040_000);
  const ch = await gerarChavesTeste();
  const { env, apiTv, apiPub } = cenario(t);
  Object.assign(env, { VAPID_PUBLICA: ch.vapidPublica, VAPID_PRIVADA: ch.vapidPrivada, VAPID_CONTATO: "mailto:contato@nuvio.app" });
  const cels = {};
  for (const [nome, perfil, escopo] of [["p1", 1, "perfil"], ["p2", 2, "perfil"], ["casa", 1, "casa"]]) {
    await apiTv("tok-a", "POST", "/v1/companion/tv/sessao", { tvId: TV_A, nomeTv: "Sala", perfil }, perfil);
    const ini = await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", { tvId: TV_A, escopo, perfilDono: perfil }, perfil);
    const { celId, celSegredo } = (await apiPub("/v1/companion/parear/resgatar", { codigo: ini.body.codigo, nomeCel: nome })).body;
    await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar", { tvId: TV_A, celId, aceitar: 1 }, perfil);
    assert.equal((await apiPub("/v1/companion/push/assinar", {
      tvId: TV_A, celId, celSegredo, endpoint: `https://fcm.googleapis.com/fcm/send/${nome}`, p256dh: ch.p256dh, auth: ch.auth,
    })).status, 200);
    cels[nome] = { tvId: TV_A, celId, celSegredo };
  }
  const origFetch = globalThis.fetch;
  t.after(() => { globalThis.fetch = origFetch; });
  let foi = [];
  globalThis.fetch = async (u, init) => {
    foi.push([String(u).split("/").pop(), init.headers.ttl, init.headers.urgency]);
    return new Response("", { status: 201 });
  };
  const chamar = async (corpo) => {
    foi = [];
    const r = await apiTv("tok-a", "POST", "/v1/companion/push/chamar", { tvId: TV_A, ...corpo }, 1);
    assert.equal(r.status, 200);
    return foi.map((x) => x[0]).sort();
  };
  assert.deepEqual(await chamar({ motivo: "convite_sala", titulo: "Duna" }), ["casa", "p1"]);
  assert.deepEqual(foi[0].slice(1), ["600", "high"]);
  assert.deepEqual(await chamar({ motivo: "convite_sala", celId: cels.p2.celId }), []);
  // Resenha nasce desligada; ligada, chega no maximo uma por dia.
  assert.deepEqual(await chamar({ motivo: "chamar_resenha" }), []);
  const pref = (nome, corpo) => apiPub("/v1/companion/push/preferencias", { ...cels[nome], ...corpo });
  assert.deepEqual((await pref("casa", {})).body, { ok: 1, tipos: { texto: 1, convites: 1, votacao: 1, resenha: 0 }, silencio: null });
  for (const n of ["p1", "casa"]) assert.equal((await pref(n, { tipos: { resenha: 1, inventado: 1 } })).body.tipos.resenha, 1);
  assert.deepEqual(await chamar({ motivo: "chamar_resenha", exceto: cels.p1.celId }), ["casa"]);
  assert.deepEqual(foi[0].slice(1), ["43200", "normal"]);

  assert.deepEqual(await chamar({ motivo: "chamar_diario" }), ["p1"]);
  // Tipo desligado e horario de silencio (agora sao 08:54 UTC, 05:54 em Sao Paulo).
  await pref("p1", { tipos: { texto: 0 } });
  assert.deepEqual(await chamar({ motivo: "chamar_busca" }), ["casa"]);
  await pref("casa", { silencio: { ini: 23 * 60, fim: 8 * 60 }, fuso: "America/Sao_Paulo" });
  assert.deepEqual(await chamar({ motivo: "convite_sala" }), ["p1"]);
  await pref("casa", { silencio: { ini: 23 * 60, fim: 5 * 60 } });
  assert.deepEqual(await chamar({ motivo: "convite_sala" }), ["casa", "p1"]);
  assert.equal((await pref("casa", { silencio: { ini: 1, fim: 1 } })).status, 400);
  assert.equal((await pref("casa", { silencio: { ini: -1, fim: 9000 } })).status, 400);
  assert.equal((await apiPub("/v1/companion/push/preferencias", { ...cels.casa, celSegredo: "x" })).status, 403);
  // Falha passageira: repete uma vez. Aviso de teste vai so para quem pediu.
  const bom = globalThis.fetch;
  let n = 0;
  globalThis.fetch = async (u, init) => (n++ ? bom(u, init) : new Response("", { status: 503 }));
  foi = [];
  assert.equal((await apiPub("/v1/companion/push/teste", cels.casa)).status, 200);
  assert.deepEqual([n, foi[0][0]], [2, "casa"]);
  globalThis.fetch = bom;

  assert.equal((await apiPub("/v1/companion/celular/desconectar", { ...cels.p1, celSegredo: "errado" })).status, 403);
  assert.equal((await apiPub("/v1/companion/celular/desconectar", cels.p1)).status, 200);
  assert.equal((await apiPub("/v1/companion/celular/sessao", cels.p1)).status, 403);
  assert.deepEqual(await chamar({ motivo: "convite_sala" }), ["casa"]);
  assert.equal((await apiPub("/v1/companion/push/cancelar", cels.casa)).status, 200);
  assert.deepEqual(await chamar({ motivo: "convite_sala" }), []);
  assert.equal((await pref("casa", {})).status, 404);
});

test("limites de taxa: iniciar 20/h por conta e resgatar 15/10min por IP; codigo expirado -> 404", async (t) => {
  t.mock.method(Date, "now", () => 1_760_000_040_000);
  const { sqlite, apiTv, apiPub } = cenario(t);
  for (let i = 0; i < 20; i++) {
    const r = await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", { tvId: TV_A, escopo: "casa" });
    assert.equal(r.status, 200);
  }
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", { tvId: TV_A, escopo: "casa" })).status, 429);

  // Codigo expirado no banco retorna 404 ao resgatar.
  sqlite.exec("UPDATE companion_codigo SET expira = 1");
  const ultimoCod = sqlite.prepare("SELECT codigo FROM companion_codigo LIMIT 1").get().codigo;
  assert.equal((await apiPub("/v1/companion/parear/resgatar", { codigo: ultimoCod, nomeCel: "Cel" }, "7.7.7.7")).status, 404);

  // Rate limit 15/10min por IP em /parear/resgatar.
  for (let i = 0; i < 15; i++) {
    assert.equal((await apiPub("/v1/companion/parear/resgatar", { codigo: "000000" }, "8.8.8.8")).status, 404);
  }
  assert.equal((await apiPub("/v1/companion/parear/resgatar", { codigo: "000000" }, "8.8.8.8")).status, 429);
});

async function parearEConfirmar(apiTv, apiPub, token, tvId, { escopo = "perfil", perfil = 1, nomeCel = "Pixel" } = {}) {
  await apiTv(token, "POST", "/v1/companion/tv/sessao", { tvId, nomeTv: "Sala", perfil, perfilNome: "Pessoa" });
  const ini = await apiTv(token, "POST", "/v1/companion/parear/iniciar", { tvId, escopo, perfil });
  const resg = await apiPub("/v1/companion/parear/resgatar", { codigo: ini.body.codigo, nomeCel });
  const { celId, celSegredo } = resg.body;
  await apiTv(token, "POST", "/v1/companion/parear/confirmar", { tvId, celId, aceitar: 1 });
  return { tvId, celId, celSegredo };
}

test("Companion Onda 5: auth/estado/metodo, escopo perfil vs casa e teto estrito de 3 tags em resenha", async (t) => {
  const { sqlite, apiTv, apiPub } = cenario(t);

  // Dispositivo pendente nao acessa nenhuma das 6 rotas moveis.
  const iniPend = await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", { tvId: TV_A, escopo: "perfil", perfil: 2 });
  const resgPend = await apiPub("/v1/companion/parear/resgatar", { codigo: iniPend.body.codigo, nomeCel: "Pend" });
  const credsPend = { tvId: TV_A, celId: resgPend.body.celId, celSegredo: resgPend.body.celSegredo };

  for (const [rota, corpo] of [
    ["/v1/companion/celular/resenha", { imdb: "tt0133093", nota10: 8 }],
    ["/v1/companion/celular/resenha/obter", { imdb: "tt0133093" }],
    ["/v1/companion/celular/letterboxd/importar", { linhas: [] }],
    ["/v1/companion/celular/letterboxd/exportar", {}],
    ["/v1/companion/celular/letterboxd/link", { imdb: "tt0133093", url: "https://boxd.it/abc" }],
    ["/v1/companion/celular/diario/resumo", {}],
  ]) {
    assert.equal((await apiPub(rota, corpo, "1.1.1.1", "GET")).status, 405, `GET ${rota} -> 405`);
    assert.equal((await apiPub(rota, { ...credsPend, ...corpo })).status, 403, `pendente ${rota} -> 403`);
    assert.equal((await apiPub(rota, { tvId: TV_A, celId: TV_B, celSegredo: "errado", ...corpo })).status, 403);
  }

  // Confirma dispositivo escopo="perfil" dono=2.
  await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar", { tvId: TV_A, celId: credsPend.celId, aceitar: 1 });
  // Mesmo se TV mudar para perfil 3 ou celular mandar perfil: 3, escopo="perfil" fixa perfilDono=2.
  await apiTv("tok-a", "POST", "/v1/companion/tv/sessao", { tvId: TV_A, nomeTv: "Sala", perfil: 3 });

  // Validacoes de resenha + rejeicao estrita > 3 tags (popcount > 3 -> 400).
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...credsPend, imdb: "ruim" })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...credsPend, imdb: "tt0133093", midia: "audio" })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...credsPend, imdb: "tt0133093", nota10: 11 })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...credsPend, imdb: "tt0133093", spoiler: 2 })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...credsPend, imdb: "tt0133093", visivel: 2 })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...credsPend, imdb: "tt0133093", amei: 2 })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...credsPend, imdb: "tt0133093", tags: 4096 })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...credsPend, imdb: "tt0133093", tags: 0b1111 })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/resenha", {
    ...credsPend, imdb: "tt0133093", tags: (1 << 0) | (1 << 4) | (1 << 8) | (1 << 11),
  })).status, 400);

  // Exatamente 3 tags e texto <= 500 passam e gravam em nuvio:aaa:2.
  const okRes = await apiPub("/v1/companion/celular/resenha", {
    ...credsPend,
    perfil: 3,
    imdb: "tt0133093",
    midia: "movie",
    nota10: 9,
    tags: (1 << 0) | (1 << 5) | (1 << 11),
    texto: "  Texto\tcom\n" + "a".repeat(600),
    spoiler: 1,
    visivel: 1,
    amei: 1,
  });
  assert.equal(okRes.status, 200);
  assert.equal(okRes.body.ok, 1);
  assert.equal(okRes.body.resenha.pessoaId, "nuvio:aaa:2");
  assert.equal(okRes.body.resenha.amei, 1);
  assert.equal(okRes.body.resenha.spoiler, 1);
  assert.equal(okRes.body.resenha.visivel, 1);
  assert.equal(okRes.body.resenha.texto.length, 500);
  assert.ok(!/[\t\n]/.test(okRes.body.resenha.texto));

  // Amigo mutuo ve a resenha do perfil 2; perfil 3 nao tem nada.
  sqlite.prepare("UPDATE pessoa SET alcance = 1 WHERE id = 'nuvio:aaa:2'").run();
  sqlite.prepare("INSERT OR IGNORE INTO pessoa (id, nome, codigo, avatar, criado, visto, alcance) VALUES ('nuvio:aaa:2', 'Perfil 2', 'p2code', '', 1, 1, 1)").run();
  sqlite.prepare("INSERT OR IGNORE INTO pessoa (id, nome, codigo, avatar, criado, visto, alcance) VALUES ('nuvio:bbb', 'Gustavo', 'bcode1', '', 1, 1, 1)").run();
  sqlite.prepare("INSERT INTO contato (a, b, criado, via) VALUES ('nuvio:bbb', 'nuvio:aaa:2', 1, 'codigo'), ('nuvio:aaa:2', 'nuvio:bbb', 1, 'codigo')").run();
  const verAmigo = await apiTv("tok-b", "GET", "/v1/resenhas?imdb=tt0133093");
  assert.equal(verAmigo.body.itens.length, 1);
  assert.equal(verAmigo.body.itens[0].pessoaId, "nuvio:aaa:2");

  // /resenha/obter retorna resenha com amei e linkLb vazio (antes de ligar link).
  const obt2 = await apiPub("/v1/companion/celular/resenha/obter", { ...credsPend, perfil: 3, imdb: "tt0133093" });
  assert.equal(obt2.status, 200);
  assert.equal(obt2.body.resenha.pessoaId, "nuvio:aaa:2");
  assert.equal(obt2.body.resenha.amei, 1);
  assert.equal(obt2.body.linkLb, "");

  // Dispositivo com escopo="casa": segue perfil_ativo da TV e perfil informado quando valido.
  const credsCasa = await parearEConfirmar(apiTv, apiPub, "tok-a", TV_B, { escopo: "casa", perfil: 0, nomeCel: "Casa" });
  // TV com perfil=0 -> fallback para perfilDono || 1 => nuvio:aaa:1.
  const rCasa1 = await apiPub("/v1/companion/celular/resenha", {
    ...credsCasa, imdb: "tt0816692", nota10: 10, amei: 0,
  });
  assert.equal(rCasa1.body.resenha.pessoaId, "nuvio:aaa:1");

  // TV muda perfil ativo para 4 -> escopo casa segue perfil 4; perfil invalido no corpo cai no ativo (4).
  await apiTv("tok-a", "POST", "/v1/companion/tv/sessao", { tvId: TV_B, nomeTv: "Sala", perfil: 4 });
  const rCasa4 = await apiPub("/v1/companion/celular/resenha", {
    ...credsCasa, perfil: 99, imdb: "tt0816692", nota10: 8, amei: 1,
  });
  assert.equal(rCasa4.body.resenha.pessoaId, "nuvio:aaa:4");

  // Perfil explicito valido (3) no escopo casa vai para perfil 3.
  const rCasa3 = await apiPub("/v1/companion/celular/resenha", {
    ...credsCasa, perfil: 3, imdb: "tt0816692", nota10: 7, visivel: 0,
  });
  assert.equal(rCasa3.body.resenha.pessoaId, "nuvio:aaa:3");
  assert.equal((await apiPub("/v1/companion/celular/resenha/obter", { ...credsCasa, perfil: 3, imdb: "tt0133093" })).body.resenha, null);

  // Revogacao corta imediatamente acesso as rotas moveis.
  await apiTv("tok-a", "POST", "/v1/companion/dispositivos/revogar", { tvId: TV_A, celId: credsPend.celId });
  assert.equal((await apiPub("/v1/companion/celular/resenha/obter", { ...credsPend, imdb: "tt0133093" })).status, 403);
});

test("Companion Onda 5: Letterboxd importar, exportar CSV RFC 4180, linkReviewOk, diario/resumo e 413 DIARIO_CORPO_MAX_LB", async (t) => {
  const { sqlite, apiTv, apiPub } = cenario(t);
  const creds = await parearEConfirmar(apiTv, apiPub, "tok-a", TV_A, { escopo: "perfil", perfil: 2 });

  // 1. Diario comeca desligado.
  const res0 = await apiPub("/v1/companion/celular/diario/resumo", creds);
  assert.equal(res0.status, 200);
  assert.deepEqual(res0.body, { ok: 1, cofreLigado: 0, totalTitulos: 0 });

  // 2. Importar com cofre desligado sem ligarCofre === 1 retorna 409 e nao liga cofre.
  const linhas = [
    { titulo: "Matrix", ano: 1999, data: "2026-02-20", nota10: 9, rever: 1, tags: "visual, acting", imdb: "tt0133093" },
    { titulo: 'Filme "Com", Virgula', ano: 2020, data: "2026-02-21", nota10: 8, rever: 0, tags: "ending", tmdb: 550, link: "https://boxd.it/ab12" },
    { titulo: "Sem ID Pendente", ano: 2015, data: "2026-02-22", nota10: 7, rever: 0, tags: "" },
  ];
  assert.equal((await apiPub("/v1/companion/celular/letterboxd/importar", { ...creds, linhas })).status, 409);
  assert.equal((await apiPub("/v1/companion/celular/letterboxd/importar", { ...creds, linhas, ligarCofre: 1, confirmado: false })).status, 409);
  assert.equal((await apiPub("/v1/companion/celular/diario/resumo", creds)).body.cofreLigado, 0);

  // Linha invalida nao liga o cofre mesmo com ligarCofre: 1.
  assert.equal((await apiPub("/v1/companion/celular/letterboxd/importar", {
    ...creds, ligarCofre: 1, linhas: [{ titulo: "Ruim", ano: 2020, data: "2026-99-99" }],
  })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/diario/resumo", creds)).body.cofreLigado, 0);

  // Teto DIARIO_CORPO_MAX_LB (128 KB) barrado com 413 (sem Content-Length e com header).
  const corpoGrande = JSON.stringify({ ...creds, ligarCofre: 1, linhas: [], lixo: "X".repeat(129 * 1024) });
  assert.equal((await apiPub("/v1/companion/celular/letterboxd/importar", null, "10.20.30.40", "POST", corpoGrande)).status, 413);

  // 3. Importar com confirmacao explicita ligarCofre: 1 liga o cofre e grava diario + pendentes.
  const imp = await apiPub("/v1/companion/celular/letterboxd/importar", { ...creds, linhas, ligarCofre: 1 });
  assert.equal(imp.status, 200);
  assert.deepEqual(imp.body, { ok: 1, casadas: 2, pendentes: 1, totalTitulos: 2 });
  assert.deepEqual((await apiPub("/v1/companion/celular/diario/resumo", creds)).body, {
    ok: 1, cofreLigado: 1, totalTitulos: 2,
  });

  // 4. Salvar resenha com amei=1 atualiza DIARIO_F_CORACAO (bit 4) no diario quando existe entrada.
  await apiPub("/v1/companion/celular/resenha", {
    ...creds, imdb: "tt0133093", nota10: 10, texto: "Obra-prima!", amei: 1,
  });
  const flagsAposAmei = sqlite.prepare("SELECT flags FROM diario WHERE pessoa = 'nuvio:aaa:2' AND chave = 'tt0133093'").get().flags;
  assert.equal(flagsAposAmei & 4, 4);

  // 5. letterboxd/link valida linkReviewOk e grava em diario, aparecendo em resenha/obter.
  for (const ruim of [
    "http://letterboxd.com/ana/film/matrix/",
    "https://evil.com/ana/film/matrix/",
    "https://letterboxd.com/ana/film/matrix/?utm=1",
    "https://boxd.it/",
    "javascript:alert(1)",
  ]) {
    assert.equal((await apiPub("/v1/companion/celular/letterboxd/link", {
      ...creds, imdb: "tt0133093", url: ruim,
    })).status, 400);
  }
  assert.equal((await apiPub("/v1/companion/celular/letterboxd/link", {
    ...creds, imdb: "tt9999999", url: "https://letterboxd.com/ana/film/matrix/",
  })).status, 404);

  const linkOk = await apiPub("/v1/companion/celular/letterboxd/link", {
    ...creds, imdb: "tt0133093", url: "https://letterboxd.com/ana/film/the-matrix/",
  });
  assert.equal(linkOk.status, 200);
  assert.equal(linkOk.body.ok, 1);

  const obt = await apiPub("/v1/companion/celular/resenha/obter", { ...creds, imdb: "tt0133093" });
  assert.equal(obt.status, 200);
  assert.equal(obt.body.linkLb, "https://letterboxd.com/ana/film/the-matrix/");
  assert.equal(obt.body.resenha.amei, 1);

  // 6. Exportar CSV RFC 4180 com cabecalho oficial + escape + review.
  const exp = await apiPub("/v1/companion/celular/letterboxd/exportar", creds);
  assert.equal(exp.status, 200);
  assert.match(exp.headers.get("content-type"), /^text\/csv/);
  const linhasCsv = exp.txt.split("\r\n");
  assert.equal(linhasCsv[0], "Title,Year,imdbID,tmdbID,WatchedDate,Rating10,Rewatch,Tags,Review");
  assert.ok(exp.txt.includes('Matrix,1999,tt0133093,,2026-02-20,9,true,"visual, acting",Obra-prima!'));
  assert.ok(exp.txt.includes('"Filme ""Com"", Virgula",2020,,550,2026-02-21,8,false,ending,'));
  assert.equal((await apiPub("/v1/companion/celular/letterboxd/exportar", { ...creds, parte: 0 })).status, 400);
  assert.equal((await apiPub("/v1/companion/celular/letterboxd/exportar", { ...creds, parte: 2 })).status, 404);

  // 7. Rate limits nas novas rotas.
  const jan = Math.floor(Math.floor(Date.now() / 1000) / 3600);
  sqlite.prepare("INSERT OR REPLACE INTO limite (chave, janela, n, expira) VALUES (?, ?, 60, ?)")
    .run("res:nuvio:aaa:2", jan, (jan + 1) * 3600);
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...creds, imdb: "tt0133093", nota10: 8 })).status, 429);

  sqlite.prepare("INSERT OR REPLACE INTO limite (chave, janela, n, expira) VALUES (?, ?, 20, ?)")
    .run("comp-lb-imp:nuvio:aaa:2", jan, (jan + 1) * 3600);
  assert.equal((await apiPub("/v1/companion/celular/letterboxd/importar", { ...creds, linhas: [] })).status, 429);
});

test("Companion Onda 5: 503 limpo sem tabelas resenha/diario", async (t) => {
  const { sqlite, apiTv, apiPub } = cenario(t);
  const creds = await parearEConfirmar(apiTv, apiPub, "tok-a", TV_A, { escopo: "perfil", perfil: 1 });
  sqlite.exec("DROP TABLE IF EXISTS resenha; DROP TABLE IF EXISTS diario; DROP TABLE IF EXISTS diario_cofre; DROP TABLE IF EXISTS diario_lb_pendente;");
  assert.equal((await apiPub("/v1/companion/celular/resenha", { ...creds, imdb: "tt0133093", nota10: 8 })).status, 503);
  assert.equal((await apiPub("/v1/companion/celular/resenha/obter", { ...creds, imdb: "tt0133093" })).status, 503);
  assert.equal((await apiPub("/v1/companion/celular/diario/resumo", creds)).status, 503);
  assert.equal((await apiPub("/v1/companion/celular/letterboxd/exportar", creds)).status, 503);
});

function fluxoPareamento(t) {
  const c = cenario(t);
  const tv = (rota, dados = {}, token = "tok-a") =>
    c.apiTv(token, "POST", "/v1/companion/" + rota, { tvId: TV_A, ...dados });
  const iniciar = (opcoes = {}) => tv("parear/iniciar", { perfil: 2, escopo: "casa", ...opcoes });
  const resgatar = (codigo) => c.apiPub("/v1/companion/parear/resgatar", { codigo });
  const sessao = (cred) => c.apiPub("/v1/companion/celular/sessao", cred);
  const confirmar = (celId, aceitar = 1) => tv("parear/confirmar", { celId, aceitar });
  const pedir = async (opcoes = {}) => {
    const ini = await iniciar(opcoes);
    assert.equal(ini.status, 200);
    const { codigo, expira } = ini.body;
    const res = await resgatar(codigo);
    assert.equal(res.status, 200);
    const { tvId, celId, celSegredo } = res.body;
    return { cred: { tvId, celId, celSegredo }, codigo, expira, res: res.body };
  };
  return { ...c, tv, iniciar, resgatar, sessao, confirmar, pedir };
}

test("pareamento: resgatar no ultimo segundo e renovar bilhete nunca estende o prazo de cinco minutos", async (t) => {
  let agora = 1_800_000_000;
  t.mock.method(Date, "now", () => agora * 1000);
  const { sqlite, env, iniciar, resgatar, sessao, confirmar, pedir, apiTv } = fluxoPareamento(t);
  for (const parReqId of [0, -1, 1.2, 0x100000000, "42"]) {
    assert.equal((await iniciar({ parReqId })).status, 400);
  }
  const parReqId = 0xffffffff;
  const { codigo, expira } = (await iniciar({ parReqId })).body;
  assert.equal(expira, agora + 300);
  agora += 299;
  const res = (await resgatar(codigo)).body;
  const cred = { tvId: TV_A, celId: res.celId, celSegredo: res.celSegredo };
  for (const r of [res, (await sessao(cred)).body]) {
    assert.deepEqual([r.estado, r.expira, r.parReqId, r.perfilDono], ["pendente", expira, parReqId, 2]);
    const b = await verificarBilheteHmac(r.bilhete);
    assert.deepEqual([b.exp, b.expira, b.parReqId, b.pendente], [expira, expira, parReqId, 1]);
    assert.equal(b.codigo, undefined);
    assert.ok(await conferirCompanion(SEGREDO, r.bilhete, expira - 1));
    assert.equal(await conferirCompanion(SEGREDO, r.bilhete, expira), null, "Juntos nao aceita no limite");
  }
  agora++;
  assert.equal((await confirmar(res.celId)).status, 404, "aceite no instante de expirar");
  assert.equal((await sessao(cred)).status, 403);
  assert.equal(sqlite.prepare("SELECT estado FROM companion_dispositivo WHERE cel_id=?").get(res.celId).estado, "revogado");

  // Tambem expira sem tentar confirmar, pelo celular, pela lista ou pela limpeza.
  for (const caminho of ["sessao", "lista", "scheduled"]) {
    const p = await pedir();
    agora = p.expira;
    if (caminho === "sessao") assert.equal((await sessao(p.cred)).status, 403);
    if (caminho === "lista") {
      const lista = await apiTv("tok-a", "GET", "/v1/companion/dispositivos?tvId=" + TV_A);
      assert.deepEqual(lista.body.dispositivos, []);
    }
    if (caminho === "scheduled") await worker.scheduled({}, env);
    assert.equal(sqlite.prepare("SELECT count(*) AS n FROM companion_dispositivo WHERE revogado=0").get().n, 0, caminho);
  }
  assert.equal(sqlite.prepare("SELECT count(*) AS n FROM companion_codigo").get().n, 0);
});

test("renovar, cancelar, recusar, revogar e sair nao deixam um pedido solto nem afetam outro celular", async (t) => {
  t.mock.method(Date, "now", () => 1_800_000_000_000);
  const { sqlite, tv, apiPub, iniciar, pedir, resgatar, confirmar, sessao } = fluxoPareamento(t);
  const cancelar = (codigo, token) => tv("parear/cancelar", { codigo }, token);
  const antigo = (await iniciar()).body.codigo;
  assert.equal((await cancelar(antigo, "tok-b")).status, 403);
  assert.equal((await cancelar("123")).status, 400);
  assert.equal((await cancelar(antigo)).status, 200);
  assert.equal((await resgatar(antigo)).status, 404);

  const a = await pedir({ parReqId: 1 });
  const b = await pedir({ parReqId: 2 });
  assert.notEqual(a.codigo, b.codigo);
  assert.equal(a.expira, b.expira);
  assert.equal((await resgatar(a.codigo)).status, 404);
  assert.equal((await sessao(a.cred)).status, 403);
  assert.equal((await confirmar(a.cred.celId)).status, 404);
  await cancelar(a.codigo);
  assert.equal((await sessao(b.cred)).body.parReqId, 2);
  assert.equal((await tv("parear/confirmar", { celId: b.cred.celId, codigo: a.codigo, aceitar: 1 })).status, 404);
  assert.equal((await tv("parear/confirmar", { celId: b.cred.celId, codigo: b.codigo, aceitar: 1 })).body.estado, "ativo");
  assert.equal((await confirmar(b.cred.celId, 0)).status, 404, "recusa tardia");
  await cancelar(b.codigo);

  for (const acao of ["cancelar", "recusar", "revogar", "sair"]) {
    const { cred, codigo } = await pedir();
    if (acao === "cancelar") {
      assert.equal((await cancelar(codigo, "tok-b")).status, 403);
      assert.equal((await cancelar(codigo)).status, 200);
      assert.equal((await cancelar(codigo)).status, 200);
    }
    if (acao === "recusar") assert.equal((await confirmar(cred.celId, 0)).body.estado, "revogado");
    if (acao === "revogar") assert.equal((await tv("dispositivos/revogar", { celId: cred.celId })).status, 200);
    if (acao === "sair") assert.equal((await apiPub("/v1/companion/celular/desconectar", cred)).status, 200);
    assert.equal((await resgatar(codigo)).status, 404, acao);
    assert.equal((await confirmar(cred.celId)).status, 404, acao);
    assert.equal((await sessao(cred)).status, 403, acao);
    assert.equal(sqlite.prepare("SELECT count(*) AS n FROM companion_codigo").get().n, 0);
    assert.equal((await sessao(b.cred)).body.estado, "ativo");
  }
  assert.equal(sqlite.prepare("SELECT count(*) AS n FROM companion_dispositivo WHERE revogado=0").get().n, 1);
});

test("troca de perfil cancela QR e pendencia, reconectar com o mesmo adulto conserva ambos", async (t) => {
  const { tv, iniciar, pedir, resgatar, confirmar, sessao, apiTv } = fluxoPareamento(t);
  const qr = (await iniciar()).body.codigo;
  await tv("tv/sessao", { perfil: 3 });
  assert.equal((await resgatar(qr)).status, 404);
  const p = await pedir();
  assert.equal((await tv("tv/sessao", { perfil: 2 })).body.dispositivos[0].celId, p.cred.celId);
  assert.equal((await sessao(p.cred)).body.estado, "pendente");
  await tv("tv/sessao", { perfil: 3 });
  await tv("tv/sessao", { perfil: 2 });
  assert.equal((await confirmar(p.cred.celId)).status, 404);
  const atrasado = await pedir();
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar", {
    tvId: TV_A, celId: atrasado.cred.celId, aceitar: 1,
  }, 3)).status, 404, "perfil no cabecalho mudou antes da sessao da TV");
  assert.equal((await sessao(atrasado.cred)).status, 403);
  const q = await pedir();
  await tv("tv/sessao", { perfil: 2, inf: 1 });
  assert.equal((await sessao(q.cred)).status, 403);
  assert.equal((await iniciar()).status, 403);
  assert.equal((await iniciar({ perfil: 1, inf: 1 })).status, 403);
  assert.equal((await iniciar({ perfil: 1, infantil: true })).status, 403);
  assert.equal((await confirmar(q.cred.celId)).status, 404);
});

test("Diario na TV infantil: resumo, resenhas, importacao, link e CSV pertencem somente ao adulto", async (t) => {
  const { sqlite, apiPub, tv, pedir, confirmar, sessao } = fluxoPareamento(t);
  const { cred, res } = await pedir({ perfil: 4, perfilPrincipal: 4 });
  assert.equal(res.perfilDono, 4);
  assert.equal((await confirmar(cred.celId)).status, 200);
  assert.equal((await sessao(cred)).body.perfilDono, 4);
  const rota = (nome, dados = {}) => apiPub("/v1/companion/celular/" + nome, { ...cred, ...dados });
  const resumo = (dados = {}) => rota("diario/resumo", { diarioDono: 1, ...dados });
  assert.deepEqual((await resumo()).body, { ok: 1, cofreLigado: 0, totalTitulos: 0, titulos: [] });

  // O cofre do principal (indice 4) e o da conta, sem sufixo. Dar aos demais
  // valores bem distintos para detectar qualquer uso do perfil errado.
  const inserir = sqlite.prepare("INSERT INTO diario (pessoa, chave, quando, titulo, flags, atualizado) VALUES (?, ?, ?, ?, ?, 1)");
  for (const [id, titulo] of [["nuvio:aaa", "Adulto"], ["nuvio:aaa:3", "Crianca"], ["nuvio:aaa:4", "Outro"]]) {
    sqlite.prepare("INSERT INTO diario_cofre VALUES (?, 1, 1)").run(id);
    inserir.run(id, "tt100", 1000, titulo, 0);
  }
  inserir.run("nuvio:aaa", "tt200_s1e1", 900, "Episodio inicial", 0);
  inserir.run("nuvio:aaa", "tt200_s2e1", 1100, "A serie", 0);
  inserir.run("nuvio:aaa", "tt300", 1200, "Parcial", 256);
  inserir.run("nuvio:aaa", "tmdb:456", 1300, "Sem IMDb", 0);
  const esperado = { ok: 1, cofreLigado: 1, totalTitulos: 3, titulos: [
    { imdb: "tt200", titulo: "A serie", midia: "series" },
    { imdb: "tt100", titulo: "Adulto", midia: "movie" },
  ] };

  // A troca ja chegou pelo WebSocket, mas D1 ainda pensa que a TV esta em outro adulto.
  await tv("tv/sessao", { perfil: 3, perfilPrincipal: 4 });
  sqlite.exec("INSERT INTO sala_infantil VALUES ('nuvio:aaa:3', 1)");
  assert.equal((await rota("diario/resumo", { incluirTitulos: 1, perfil: 3 })).status, 403);
  assert.equal((await rota("letterboxd/exportar", { perfil: 3 })).status, 403);
  assert.equal((await rota("diario/resumo", { diarioDono: "1" })).status, 400);
  await tv("tv/sessao", { perfil: 2, perfilPrincipal: 4 });
  assert.deepEqual((await rota("diario/resumo", { incluirTitulos: 1, perfil: 2 })).body.titulos, []);
  assert.equal((await rota("diario/resumo", { incluirTitulos: 1, perfil: 4 })).status, 409);
  assert.deepEqual((await resumo()).body, esperado);
  assert.deepEqual((await resumo({ perfil: 3, perfilAtivo: 3 })).body, esperado);
  await tv("tv/sessao", { perfil: 3, perfilPrincipal: 4, inf: 1 });
  assert.equal((await rota("diario/resumo", { incluirTitulos: 1, perfil: 3 })).status, 409);
  assert.deepEqual((await resumo()).body, esperado);
  assert.equal((await rota("diario/resumo")).status, 409);
  assert.equal((await tv("dispositivos/escopo", { celId: cred.celId, escopo: "perfil", perfil: 3 })).status, 403);

  const gravou = await rota("resenha", { diarioDono: 1, imdb: "tt100", nota10: 8, texto: "do adulto" });
  assert.equal(gravou.body.resenha.pessoaId, "nuvio:aaa");
  const url = "https://boxd.it/abc";
  assert.equal((await rota("letterboxd/link", { diarioDono: 1, imdb: "tt100", url })).status, 200);
  const obtida = await rota("resenha/obter", { diarioDono: 1, imdb: "tt100" });
  assert.equal(obtida.body.resenha.texto, "do adulto");
  assert.equal(obtida.body.linkLb, url);
  const linhas = [{ titulo: "Importacao", ano: 2020, data: "2025-03-10", imdb: "tt400", nota10: 7 }];
  assert.equal((await rota("letterboxd/importar", { diarioDono: 1, linhas })).status, 200);
  const csv = await rota("letterboxd/exportar", { perfil: 3, diarioDono: 1 });
  assert.equal(csv.status, 200);
  assert.match(csv.txt, /Adulto/);
  assert.match(csv.txt, /Importacao/);
  assert.doesNotMatch(csv.txt, /Crianca|Outro/);
  assert.equal(sqlite.prepare("SELECT count(*) AS n FROM diario WHERE pessoa='nuvio:aaa:3' AND link=''").get().n, 1);
  assert.equal(sqlite.prepare("SELECT count(*) AS n FROM resenha WHERE pessoa='nuvio:aaa:3'").get().n, 0);

  // Perfil antes adulto agora marcado infantil: bloquear inclusive o proprio dono.
  await tv("tv/sessao", { perfil: 4, inf: 1 });
  assert.equal((await resumo()).status, 403);
  assert.equal((await rota("letterboxd/exportar", { diarioDono: 1 })).status, 403);
});

test("Diario do principal e do adicional usam a mesma identidade que a TV e preservam o adulto ao compartilhar", async (t) => {
  const { sqlite, tv, apiPub, pedir, confirmar, sessao } = fluxoPareamento(t);
  for (const [perfil, principal, pessoa] of [[1, 1, "nuvio:aaa"], [1, 4, "nuvio:aaa:1"], [2, 4, "nuvio:aaa:2"]]) {
    const { cred } = await pedir({ escopo: "perfil", perfil, perfilPrincipal: principal });
    assert.equal((await confirmar(cred.celId)).status, 200);
    const casa = await tv("dispositivos/escopo", { celId: cred.celId, escopo: "casa", perfil: 3 });
    assert.equal(casa.body.perfilDono, perfil);
    assert.equal((await sessao(cred)).body.perfilDono, perfil);
    const r = await apiPub("/v1/companion/celular/resenha", { ...cred, diarioDono: 1, imdb: "tt42", nota10: 9 });
    assert.equal(r.body.resenha.pessoaId, pessoa);
  }
  assert.equal(sqlite.prepare("SELECT count(*) AS n FROM resenha WHERE imdb='tt42'").get().n, 3);
});

test("Diario: 40 titulos unicos mais recentes, sem historico parcial nem episodios repetidos", async (t) => {
  const { sqlite, apiPub, pedir, confirmar } = fluxoPareamento(t);
  const { cred } = await pedir({ perfil: 2, perfilPrincipal: 1 });
  assert.equal((await confirmar(cred.celId)).status, 200);
  sqlite.exec("INSERT INTO diario_cofre VALUES ('nuvio:aaa:2', 1, 1)");
  const inserir = sqlite.prepare("INSERT INTO diario (pessoa, chave, quando, atualizado) VALUES ('nuvio:aaa:2', ?, ?, 1)");
  for (let i = 1; i <= 60; i++) inserir.run("tt" + i, 1000 + i);
  for (let i = 1; i <= 45; i++) inserir.run("tt60_s2e" + i, 2000 + i);
  const { body } = await apiPub("/v1/companion/celular/diario/resumo", { ...cred, diarioDono: 1 });
  assert.equal(body.totalTitulos, 60);
  assert.deepEqual(body.titulos.map((x) => x.imdb), Array.from({ length: 40 }, (_, i) => "tt" + (60 - i)));
  assert.deepEqual(body.titulos[0], { imdb: "tt60", titulo: "tt60", midia: "series" });
});

test("migracao 030: TV antiga mantem controle e escopo adulto, sem inferir dono de casa nem aceitar pedido orfao", async (t) => {
  const { sqlite, apiPub, tv, pedir, confirmar, sessao } = fluxoPareamento(t);
  const a = await pedir({ perfil: 0 });
  assert.equal((await confirmar(a.cred.celId)).status, 200);
  const b = await pedir({ perfil: 2 });
  // Banco vindo da 029: o QR ja resgatado nao existe mais, e nao ha como
  // reconstruir o prazo. A migracao nao toca as credenciais dos ativos.
  sqlite.exec("DELETE FROM companion_codigo; ALTER TABLE companion_codigo DROP COLUMN cel_id;" +
    "ALTER TABLE companion_codigo DROP COLUMN par_req_id; ALTER TABLE companion_tv DROP COLUMN perfil_principal;");
  assert.equal((await tv("tv/sessao", { perfil: 2 })).status, 503);
  sqlite.exec(readFileSync(new URL("migracao-030-companion-pareamento.sql", import.meta.url), "utf8"));
  assert.equal((await confirmar(b.cred.celId)).status, 404);
  assert.equal((await sessao(b.cred)).status, 403);
  const ativa = await sessao(a.cred);
  assert.deepEqual([ativa.body.estado, ativa.body.perfilDono], ["ativo", 0]);
  const resumo = (dados) => apiPub("/v1/companion/celular/diario/resumo", { ...a.cred, ...dados });
  assert.equal((await resumo({ perfil: 2 })).status, 200);
  assert.equal((await resumo({ diarioDono: 1, perfil: 2 })).status, 403);
  await tv("tv/sessao", { perfil: 3, inf: 1, perfilPrincipal: 1 });
  for (const rota of ["resenha", "resenha/obter", "letterboxd/importar", "letterboxd/exportar", "letterboxd/link", "diario/resumo"]) {
    assert.equal((await apiPub("/v1/companion/celular/" + rota, { ...a.cred, diarioDono: 1 })).status, 403, rota);
    assert.equal((await apiPub("/v1/companion/celular/" + rota, { ...a.cred, perfil: 3 })).status, 409, rota);
  }
  assert.equal((await sessao(a.cred)).body.estado, "ativo");
});

test("decisoes simultaneas: o QR cancelado nao deixa pendente e o celular aceito nao perde a sessao", async (t) => {
  const { env, sqlite, tv, iniciar, resgatar, pedir, sessao, confirmar } = fluxoPareamento(t);
  const batch = env.DB.batch.bind(env.DB);
  let antes;
  t.mock.method(env.DB, "batch", async (lote) => {
    const intercalar = antes;
    antes = null;
    if (intercalar) await intercalar();
    return batch(lote);
  });
  const { codigo } = (await iniciar()).body;
  antes = async () => assert.equal((await tv("parear/cancelar", { codigo })).status, 200);
  assert.equal((await resgatar(codigo)).status, 404);
  assert.equal(sqlite.prepare("SELECT count(*) AS n FROM companion_dispositivo").get().n, 0);

  const p = await pedir();
  antes = async () => assert.equal((await confirmar(p.cred.celId)).status, 200);
  const ligada = await sessao(p.cred);
  assert.equal(ligada.body.estado, "ativo");
  assert.equal(ligada.body.expira, undefined);
  assert.equal((await verificarBilheteHmac(ligada.body.bilhete)).pendente, 0);

  const q = await pedir();
  antes = async () => assert.equal((await tv("parear/cancelar", { codigo: q.codigo })).status, 200);
  assert.equal((await sessao(q.cred)).status, 403);
  assert.equal((await confirmar(q.cred.celId)).status, 404);
  assert.equal((await sessao(p.cred)).body.estado, "ativo");
});

test("limite de 20 celulares: o resgate recusado descarta a reserva e nao altera os ativos", async (t) => {
  const { sqlite, iniciar, resgatar } = fluxoPareamento(t);
  const ativo = sqlite.prepare("INSERT INTO companion_dispositivo " +
    "(tv_id, cel_id, conta, nome, segredo_hash, estado, criado, visto_em) VALUES (?, ?, 'nuvio:aaa', 'Ativo', 'h', 'ativo', 1, 1)");
  for (let i = 0; i < 20; i++) ativo.run(TV_A, i.toString(16).padStart(32, "0"));
  const { codigo } = (await iniciar()).body;
  assert.equal((await resgatar(codigo)).status, 429);
  assert.equal((await resgatar(codigo)).status, 404);
  assert.equal(sqlite.prepare("SELECT count(*) AS n FROM companion_codigo").get().n, 0);
  assert.equal(sqlite.prepare("SELECT count(*) AS n FROM companion_dispositivo WHERE revogado=0 AND estado='ativo'").get().n, 20);
});

test("Diario 2.1: na volta do infantil aguarda D1 e repete no adulto escolhido, nunca no dono do celular", async (t) => {
  const { sqlite, tv, apiPub, pedir, confirmar } = fluxoPareamento(t);
  const { cred } = await pedir({ perfil: 1, perfilPrincipal: 1 });
  await confirmar(cred.celId);
  const rota = (nome, dados) => apiPub("/v1/companion/celular/" + nome, { ...cred, ...dados });
  const imagem = { diarioDono: 0, perfil: 2 };
  const avaliacao = { ...imagem, imdb: "tt123", nota10: 9, texto: "do segundo adulto" };
  const linhas = [{ titulo: "Teste", ano: 2020, data: "2025-03-10", imdb: "tt400", nota10: 7 }];
  for (const estado of [{ perfil: 3, inf: 1 }, { perfil: 1, inf: 0 }]) {
    await tv("tv/sessao", { ...estado, perfilPrincipal: 1 });
    for (const [caminho, dados] of [
      ["resenha", avaliacao], ["resenha/obter", { ...imagem, imdb: "tt123" }],
      ["diario/resumo", { ...imagem, incluirTitulos: 1 }],
      ["letterboxd/importar", { ...imagem, linhas, ligarCofre: 1 }],
      ["letterboxd/exportar", imagem],
      ["letterboxd/link", { ...imagem, imdb: "tt123", url: "https://boxd.it/abc" }],
      ["resenha", { perfil: 2, imdb: "tt123", nota10: 7 }],
    ]) {
      const r = await rota(caminho, dados);
      assert.equal(r.status, 409, caminho);
      assert.deepEqual(r.body, { codigo: "perfil_em_transicao", erro: "perfil_em_transicao", retryAfterMs: 500 });
      assert.equal(r.headers.get("cache-control"), "no-store");
    }
    for (const tabela of ["resenha", "diario", "diario_cofre"]) {
      assert.equal(sqlite.prepare("SELECT count(*) AS n FROM " + tabela).get().n, 0, tabela);
    }
  }
  await tv("tv/sessao", { perfil: 2, perfilPrincipal: 1, inf: 0 });
  const gravou = await rota("resenha", avaliacao);
  assert.equal(gravou.status, 200);
  assert.equal(gravou.body.resenha.pessoaId, "nuvio:aaa:2");
  assert.equal((await rota("resenha/obter", { diarioDono: 1, imdb: "tt123" })).body.resenha, null);
  assert.equal((await rota("diario/resumo", { diarioDono: 0 })).status, 400);
  assert.equal((await rota("letterboxd/importar", { ...imagem, linhas })).body.erro, "cofre", "409 de consentimento continua distinto");

  // O perfil exclusivo do aparelho tambem e autoritativo na volta de uma troca.
  await tv("dispositivos/escopo", { celId: cred.celId, escopo: "perfil", perfil: 1 });
  assert.equal((await rota("resenha", avaliacao)).status, 403);
  assert.equal((await rota("resenha/obter", { diarioDono: 1, imdb: "tt123" })).body.resenha, null);
});

test("Diario com TV antiga: a PWA 2.1 pode seguir o adulto do WebSocket sem inventar um dono", async (t) => {
  const { tv, apiPub, pedir, confirmar } = fluxoPareamento(t);
  const { cred } = await pedir({ perfil: 0 });
  await confirmar(cred.celId);
  await tv("tv/sessao", { perfil: 2 });
  const r = await apiPub("/v1/companion/celular/resenha", { ...cred, diarioDono: 0, perfil: 4, imdb: "tt100", nota10: 8 });
  assert.equal(r.body.resenha.pessoaId, "nuvio:aaa:4");
  assert.equal((await apiPub("/v1/companion/celular/diario/resumo", { ...cred, diarioDono: 1 })).status, 403);
});

test("desvincular e revogar fecham a aba anterior no Juntos com prova exclusiva e sem segredo do celular", async (t) => {
  const agora = 1_800_000_000;
  t.mock.method(Date, "now", () => agora * 1000);
  const { env, sqlite, apiPub, tv, pedir, confirmar, sessao } = fluxoPareamento(t);
  const interno = [];
  const motor = new TvLogica();
  env.JUNTOS = { fetch: async (req) => {
    const c = await conferirRevogacaoCompanion(SEGREDO, req);
    if (!c) return new Response(null, { status: 401 });
    const out = { envios: [], fechar: [] };
    motor.revogarCel(c.celId, out);
    const estado = sqlite.prepare("SELECT estado FROM companion_dispositivo WHERE cel_id = ?").get(c.celId).estado;
    interno.push({ req, c, out, estado });
    return new Response(null, { status: 204 });
  } };
  const a = await pedir();
  await confirmar(a.cred.celId);
  const bilhete = (await sessao(a.cred)).body.bilhete;
  const ativo = await conferirCompanion(SEGREDO, bilhete);
  assert.ok(motor.conectar(ativo).ok);
  const segundaAba = motor.conectar(ativo);
  assert.equal(segundaAba.fechar[0].motivo, "substituido");
  assert.equal(interno.length, 0);

  const sair = await apiPub("/v1/companion/celular/desconectar", a.cred);
  assert.deepEqual(sair.body, { ok: 1 });
  assert.equal(interno.length, 1);
  assert.equal(interno[0].out.fechar[0].para, "cel:" + a.cred.celId);
  assert.equal(interno[0].out.fechar[0].codigo, 4403);
  assert.equal(motor.conectar(ativo).motivo, "revogado", "bilhete emitido antes da troca nao volta");

  const b = await pedir();
  await confirmar(b.cred.celId);
  assert.equal((await tv("dispositivos/revogar", { celId: b.cred.celId }, "tok-b")).status, 403);
  assert.equal(interno.length, 1);
  await tv("dispositivos/revogar", { celId: b.cred.celId });
  const p = await pedir();
  await tv("parear/cancelar", { codigo: p.codigo });
  await tv("parear/cancelar", { codigo: p.codigo });
  const q = await pedir();
  await confirmar(q.cred.celId, 0);
  const r = await pedir();
  const s = await pedir();
  await tv("tv/sessao", { perfil: 3, inf: 1 });
  assert.deepEqual(interno.map(({ c }) => c.celId), [a, b, p, q, r, s].map((v) => v.cred.celId));
  for (const { req, c, estado } of interno) {
    assert.equal(estado, "revogado", "a transacao D1 terminou antes do aviso");
    assert.equal(req.url, "https://juntos.local/interno/companion/revogar");
    assert.equal(req.method, "POST");
    assert.equal(req.redirect, "manual");
    assert.equal(req.body, null);
    assert.deepEqual(Object.keys(c).sort(), ["celId", "conta", "exp", "n", "tipo", "tvId", "v"]);
    assert.deepEqual([c.tipo, c.tvId, c.conta, c.exp], ["revogar_companion", TV_A, "nuvio:aaa", agora + 30]);
    assert.equal(await conferirRevogacaoCompanion(SEGREDO, req, agora + 30), null);
    assert.equal(await conferirCompanion(SEGREDO, req.headers.get("authorization").slice(7)), null);
  }
});

test("revogacao D1 sobrevive a falta, 503 e excecao do binding sem recorrer a fetch publico", async (t) => {
  const { env, apiPub, pedir, confirmar, sessao } = fluxoPareamento(t);
  const avisos = [], publico = [];
  t.mock.method(globalThis, "fetch", async (...args) => { publico.push(args); throw new Error("rede publica"); });
  t.mock.method(console, "warn", (...args) => avisos.push(args.join(" ")));
  for (const juntos of [undefined, { fetch: async () => new Response(null, { status: 503 }) },
    { fetch: async (r) => { throw new Error(r.headers.get("authorization")); } }]) {
    env.JUNTOS = juntos;
    const { cred } = await pedir();
    await confirmar(cred.celId);
    assert.equal((await apiPub("/v1/companion/celular/desconectar", cred)).status, 200);
    assert.equal((await sessao(cred)).status, 403);
  }
  assert.equal(publico.length, 0);
  assert.equal(avisos.length, 2);
  assert.doesNotMatch(avisos.join(" "), /Bearer|nuvio:aaa|[0-9a-f]{32}/);
});

for (const principal of [1, 4]) {
  test("resenhas do principal " + principal + ": atualizar uma TV preserva a outra, a versao canonica e o perfil adicional", async (t) => {
    const { sqlite, tv, apiTv, apiPub, pedir, confirmar } = fluxoPareamento(t);
    const conta = "nuvio:aaa", legado = conta + ":" + principal;
    const adicional = principal === 1 ? 4 : 1;
    const { cred } = await pedir({ perfil: principal });
    await confirmar(cred.celId);
    const outra = await parearEConfirmar(apiTv, apiPub, "tok-a", TV_B, { escopo: "casa", perfil: principal });
    sqlite.exec("UPDATE companion_dispositivo SET perfil_dono = '0' WHERE escopo = 'casa'");
    const ler = async (c, imdb, perfil = principal) =>
      (await apiPub("/v1/companion/celular/resenha/obter", { ...c, perfil, imdb })).body.resenha;
    const gravar = async (c, imdb, texto) =>
      (await apiPub("/v1/companion/celular/resenha", { ...c, perfil: principal, imdb, texto, nota10: 9, amei: 1 })).body.resenha;
    const minha = async (imdb) => (await apiTv("tok-a", "GET", "/v1/resenhas?imdb=" + imdb)).body.minha;
    const apagar = async (imdb) => (await apiTv("tok-a", "DELETE", "/v1/resenha?imdb=" + imdb)).body.n;

    assert.equal((await gravar(cred, "tt100", "Primeira versao")).pessoaId, legado);
    await gravar(outra, "tt101", "Versao em conflito");
    await gravar(cred, "tt102", "Texto retirado");
    assert.equal(await minha("tt100"), null, "sem prova nao infere nem mesmo o indice 1");
    await apiTv("tok-a", "POST", "/v1/resenha", { imdb: "tt101", nota10: 8, texto: "Versao atual", visivel: 0 });
    await apiTv("tok-a", "POST", "/v1/resenha", { imdb: "tt102", nota10: 0, texto: "", amei: 0 });
    await apiTv("tok-a", "POST", "/v1/resenha", { imdb: "tt103", texto: "Do perfil adicional" }, adicional);
    await apiTv("tok-a", "POST", "/v1/resenha", { imdb: "tt100", texto: "Nao apagar" }, adicional);
    sqlite.prepare("UPDATE resenha SET atualizado = 9999999999 WHERE pessoa = ?").run(legado);
    await tv("tv/sessao", { perfil: principal, perfilPrincipal: principal });

    for (const c of [cred, outra]) {
      const recuperada = await ler(c, "tt100");
      assert.equal(recuperada.pessoaId, conta);
      assert.equal(recuperada.texto, "Primeira versao");
      assert.equal(recuperada.amei, 1);
      assert.equal((await ler(c, "tt101")).texto, "Versao atual", "versao canonica vence mesmo se a legada e posterior");
      assert.equal((await ler(c, "tt101")).visivel, 0);
      const apagada = await ler(c, "tt102");
      assert.deepEqual([apagada.texto, apagada.nota10, apagada.amei], ["", 0, 0]);
      assert.equal(await ler(c, "tt103"), null);
    }
    assert.equal((await minha("tt100")).texto, "Primeira versao");
    assert.equal(sqlite.prepare("SELECT count(*) AS n FROM resenha WHERE pessoa=? AND imdb='tt100'").get(conta).n, 0,
      "a leitura privada nao republica a resenha pela conta");
    assert.equal((await apiPub("/v1/companion/celular/resenha/obter", { ...cred, diarioDono: 1, imdb: "tt100" })).status, 403,
      "descobrir o principal nao inventa um dono para o pareamento antigo");

    // O CSV usa as mesmas prioridades, sem transferir consentimento de cofre.
    await apiTv("tok-a", "POST", "/v1/diario/cofre", { ligado: 1 });
    const inserir = sqlite.prepare("INSERT INTO diario (pessoa, chave, quando, titulo, atualizado) VALUES (?, ?, 1000, ?, 1)");
    for (const imdb of ["tt100", "tt101", "tt102", "tt103"]) inserir.run(conta, imdb, "Filme " + imdb);
    const csv = await apiPub("/v1/companion/celular/letterboxd/exportar", { ...cred, perfil: principal });
    assert.match(csv.txt, /Primeira versao/);
    assert.match(csv.txt, /Versao atual/);
    assert.doesNotMatch(csv.txt, /Texto retirado|Versao em conflito|Do perfil adicional/);
    assert.equal(sqlite.prepare("SELECT count(*) AS n FROM diario_cofre WHERE pessoa = ?").get(legado).n, 0);

    // Segunda TV ainda antiga grava para o principal comprovado. A primeira
    // volta a uma sessao sem perfilPrincipal e mantem a mesma resenha.
    assert.equal((await gravar(outra, "tt100", "Editada na segunda TV")).pessoaId, conta);
    await tv("tv/sessao", { perfil: principal });
    assert.equal((await ler(cred, "tt100")).texto, "Editada na segunda TV");
    await gravar(cred, "tt100", "Editada na primeira TV");
    assert.equal((await ler(outra, "tt100")).texto, "Editada na primeira TV");
    await tv("tv/sessao", { tvId: TV_B, perfil: principal, perfilPrincipal: principal });
    assert.equal((await minha("tt100")).texto, "Editada na primeira TV");
    assert.equal(await apagar("tt100"), 1);
    assert.equal(await apagar("tt100"), 0);
    assert.equal(await ler(cred, "tt100"), null, "a versao legada nao ressurge apos exclusao");
    await tv("tv/sessao", { perfil: adicional, perfilPrincipal: principal });
    assert.equal((await ler(cred, "tt100", adicional)).texto, "Nao apagar");
    assert.equal((await ler(cred, "tt103", adicional)).texto, "Do perfil adicional");
  });
}

test("resenhas antigas: indicacoes conflitantes ou infantis nao autorizam acesso a outro indice", async (t) => {
  const { sqlite, tv, apiTv, apiPub, pedir, confirmar } = fluxoPareamento(t);
  const { cred } = await pedir({ perfil: 4, perfilPrincipal: 4 });
  await confirmar(cred.celId);
  const ler = async () => (await apiPub("/v1/companion/celular/resenha/obter", { ...cred, perfil: 4, imdb: "tt777" })).body.resenha;
  const apagar = async () => (await apiTv("tok-a", "DELETE", "/v1/resenha?imdb=tt777")).body.n;
  for (const perfil of [1, 4]) {
    await apiTv("tok-a", "POST", "/v1/resenha", { imdb: "tt777", texto: "Registro " + perfil }, perfil);
  }
  await tv("tv/sessao", { tvId: TV_B, perfil: 1, perfilPrincipal: 1 });
  assert.equal(await ler(), null);
  assert.equal(await apagar(), 0);
  await tv("tv/sessao", { tvId: TV_B, perfil: 1, perfilPrincipal: 4 });
  assert.equal((await ler()).texto, "Registro 4");
  sqlite.exec("INSERT INTO sala_infantil VALUES ('nuvio:aaa:4', 1)");
  assert.equal((await apiPub("/v1/companion/celular/resenha/obter", { ...cred, perfil: 4, imdb: "tt777" })).status, 403);
  assert.equal(await apagar(), 0);
  assert.equal(sqlite.prepare("SELECT count(*) AS n FROM resenha WHERE imdb='tt777'").get().n, 2);
});

test("Companion multi-TV: lista e vincula somente TVs da mesma conta, com aprovacao no destino", async (t) => {
  const TV_C = "cccccccccccccccccccccccccccccccc";
  const { apiTv, apiPub } = cenario(t);
  const abrirTv = async (tvId, nomeTv, token = "tok-a") => {
    const s = await apiTv(token, "POST", "/v1/companion/tv/sessao", {
      tvId, nomeTv, perfil: 1, perfilNome: "Henrique", inf: 0, geracao: 1,
    });
    assert.equal(s.status, 200);
    return s;
  };
  const abrirCodigo = async (tvId, nomeTv, token = "tok-a", escopo = "casa") => {
    await abrirTv(tvId, nomeTv, token);
    const r = await apiTv(token, "POST", "/v1/companion/parear/iniciar", {
      tvId, nomeTv, perfil: 1, perfilNome: "Henrique", escopo, infantil: 0,
    });
    assert.equal(r.status, 200);
    return r.body.codigo;
  };

  const codigoA = await abrirCodigo(TV_A, "Sala");
  const resgate = await apiPub("/v1/companion/parear/resgatar", { codigo: codigoA, nomeCel: "Pixel" }, "1.1.1.1");
  assert.equal(resgate.status, 200);
  const celA = { tvId: TV_A, celId: resgate.body.celId, celSegredo: resgate.body.celSegredo };
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar", {
    tvId: TV_A, celId: celA.celId, aceitar: 1,
  })).status, 200);

  const codigoB = await abrirCodigo(TV_B, "Quarto");
  const lista = await apiPub("/v1/companion/celular/tvs", celA, "1.1.1.1");
  assert.equal(lista.status, 200);
  assert.deepEqual(lista.body.tvs.map((x) => x.tvId).sort(), [TV_A, TV_B].sort());
  assert.equal(lista.body.tvs.find((x) => x.tvId === TV_B).pareamentoAberto, 1);
  assert.equal(JSON.stringify(lista.body).includes("nuvio:aaa"), false);

  const vinc = await apiPub("/v1/companion/celular/tvs/vincular", {
    ...celA, alvoTvId: TV_B, codigo: codigoB, nomeCel: "Pixel",
  }, "1.1.1.1");
  assert.equal(vinc.status, 200);
  assert.equal(vinc.body.estado, "pendente");
  assert.equal(vinc.body.tvId, TV_B);
  assert.deepEqual(vinc.body.recursos, ["tvs_conta_v1"]);
  assert.equal(JSON.stringify(vinc.body).includes("nuvio:aaa"), false);
  // O codigo e de uso unico: repetir o mesmo vinculo nao cria outro celular.
  assert.equal((await apiPub("/v1/companion/celular/tvs/vincular", {
    ...celA, alvoTvId: TV_B, codigo: codigoB, nomeCel: "Outro",
  }, "1.1.1.1")).status, 404);
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar", {
    tvId: TV_B, celId: vinc.body.celId, aceitar: 1,
  })).status, 200);
  const sessaoB = await apiPub("/v1/companion/celular/sessao", {
    tvId: TV_B, celId: vinc.body.celId, celSegredo: vinc.body.celSegredo,
  });
  assert.equal(sessaoB.status, 200);
  assert.equal(sessaoB.body.estado, "ativo");
  assert.deepEqual(sessaoB.body.recursos, ["tvs_conta_v1"]);

  // Outra conta pode ter TV e QR proprios, mas eles nao aparecem nem podem ser
  // alvo de um vinculo iniciado pela primeira conta.
  const codigoC = await abrirCodigo(TV_C, "Casa vizinha", "tok-b");
  const lista2 = await apiPub("/v1/companion/celular/tvs", celA, "1.1.1.1");
  assert.deepEqual(lista2.body.tvs.map((x) => x.tvId).sort(), [TV_A, TV_B].sort());
  assert.equal((await apiPub("/v1/companion/celular/tvs/vincular", {
    ...celA, alvoTvId: TV_C, codigo: codigoC, nomeCel: "Invasor",
  }, "1.1.1.1")).status, 404);

  // A prova revogada deixa de listar e de vincular imediatamente.
  assert.equal((await apiPub("/v1/companion/celular/desconectar", celA)).status, 200);
  assert.equal((await apiPub("/v1/companion/celular/tvs", celA)).status, 403);
  assert.equal((await apiPub("/v1/companion/celular/tvs/vincular", {
    ...celA, alvoTvId: TV_B, codigo: codigoB, nomeCel: "Pixel",
  })).status, 403);
});

test("Companion multi-TV: convidado com escopo perfil nao ve nem vincula TVs da conta", async (t) => {
  const { apiTv, apiPub } = cenario(t);
  const abrirCodigo = async (tvId, nomeTv) => {
    assert.equal((await apiTv("tok-a", "POST", "/v1/companion/tv/sessao", {
      tvId, nomeTv, perfil: 1, perfilNome: "Henrique", inf: 0, geracao: 1,
    })).status, 200);
    const r = await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", {
      tvId, nomeTv, perfil: 1, perfilNome: "Henrique", escopo: "perfil", infantil: 0,
    });
    assert.equal(r.status, 200);
    return r.body.codigo;
  };
  const resgate = await apiPub("/v1/companion/parear/resgatar", {
    codigo: await abrirCodigo(TV_A, "Sala"), nomeCel: "Visita",
  });
  assert.equal(resgate.status, 200);
  assert.equal(resgate.body.recursos, undefined);
  const cel = { tvId: TV_A, celId: resgate.body.celId, celSegredo: resgate.body.celSegredo };
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar", {
    tvId: TV_A, celId: cel.celId, aceitar: 1,
  })).status, 200);
  const sessao = await apiPub("/v1/companion/celular/sessao", cel);
  assert.equal(sessao.status, 200);
  assert.equal(sessao.body.recursos, undefined);

  const codigoB = await abrirCodigo(TV_B, "Quarto");
  const lista = await apiPub("/v1/companion/celular/tvs", cel);
  assert.equal(lista.status, 403);
  assert.equal(lista.body.tvs, undefined);
  assert.equal((await apiPub("/v1/companion/celular/tvs/vincular", {
    ...cel, alvoTvId: TV_B, codigo: codigoB, nomeCel: "Visita",
  })).status, 403);
});

const CONTA_TVS = "/v1/companion/conta/tvs";
const CONTA_VINCULAR = CONTA_TVS + "/vincular";

test("Companion conta: remover uma de 13 TVs iguais respeita a conta, a última atualização e o novo pareamento", async (t) => {
  const { apiTv, apiPub, sqlite } = cenario(t);
  const rota = CONTA_TVS + "/remover";
  const registrar = (tvId) => apiTv("tok-a", "POST", "/v1/companion/tv/sessao",
    { tvId, perfil: 1, nomeTv: "Nuvio TV", perfilNome: "Ana" });
  const listar = async () => (await apiTv("tok-a", "POST", CONTA_TVS, {})).body.tvs;
  for (let i = 1; i <= 13; i++) assert.equal((await registrar(i.toString(16).padStart(32, "0"))).status, 200);
  const antes = await listar();
  assert.equal(antes.length, 13);
  const { tvId, atualizado } = antes[6];
  const pedido = { tvId, atualizado, conta: "nuvio:aaa" };
  assert.equal((await apiPub(rota, pedido)).status, 401);
  assert.equal((await apiTv("tok-b", "POST", rota, pedido)).status, 409);
  assert.equal((await apiTv("tok-a", "POST", rota, { tvId })).status, 400);
  assert.equal((await apiTv("tok-a", "POST", rota, { tvId, atualizado: atualizado - 1 })).status, 409);
  assert.equal((await listar()).length, 13);
  const r = await apiTv("tok-a", "POST", rota, pedido);
  assert.equal(r.status, 200);
  assert.deepEqual(r.body, { ok: 1 });
  assert.equal(r.headers.get("cache-control"), "no-store");
  assert.equal((await apiTv("tok-a", "POST", rota, pedido)).status, 409);
  assert.equal((await registrar(tvId)).status, 200);
  assert.deepEqual((await listar()).map(t => t.tvId).sort(), antes.filter(t => t.tvId !== tvId).map(t => t.tvId).sort());
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", { tvId, perfil: 1 })).status, 200);
  assert.equal((await listar()).length, 13);
  assert.equal(sqlite.prepare("SELECT count(*) n FROM companion_dispositivo").get().n, 0);
});

test("Companion conta: sem celular pareado, inventario vem do token e nao cria perfil social", async (t) => {
  const { apiTv, apiPub, sqlite, env } = cenario(t);
  const ler = (token, extra = {}) => apiTv(token, "POST", CONTA_TVS, extra, 7);
  assert.equal((await apiPub(CONTA_TVS, { conta: "nuvio:aaa" })).status, 401);
  assert.equal((await apiPub(CONTA_VINCULAR, {})).status, 401);
  assert.equal((await ler("invalido")).status, 401);
  assert.equal((await apiTv("tok-a", "GET", CONTA_TVS)).status, 405);
  assert.equal((await ler("tok-a", { texto: "x".repeat(1024) })).status, 413);
  assert.equal((await ler("tok-a", [])).status, 400);
  const vazia = await ler("tok-a");
  assert.equal(vazia.status, 200);
  assert.deepEqual(vazia.body.tvs, []);
  assert.equal(sqlite.prepare("SELECT count(*) n FROM pessoa").get().n, 0);
  for (const [token, tvId, nomeTv] of [["tok-a", TV_A, "Sala"], ["tok-b", TV_B, "Quarto"]]) {
    assert.equal((await apiTv(token, "POST", "/v1/companion/tv/sessao", {
      tvId, nomeTv, perfil: 2, perfilNome: "Ana", inf: 0,
    }, 2)).status, 200);
  }
  const lista = await ler("tok-a", { conta: "nuvio:bbb", tvId: TV_B, perfil: 2 });
  assert.equal(lista.status, 200);
  assert.equal(lista.headers.get("cache-control"), "no-store");
  assert.deepEqual(lista.body.tvs.map(tv => tv.tvId), [TV_A]);
  assert.equal(lista.body.tvs[0].perfilNome, "Ana");
  assert.doesNotMatch(JSON.stringify(lista.body), /nuvio:|codigo|segredo|bilhete|Quarto|tok-a/i);
  assert.deepEqual((await ler("tok-b")).body.tvs.map(tv => tv.tvId), [TV_B]);
  assert.equal((await apiPub("/v1/companion/celular/tvs", { conta: "nuvio:aaa" })).status, 403);
  // Nem um Trakt ligado ao perfil, nem o token temporario do QR sao login de conta.
  for (const via of ["trakt", "nuvio"]) {
    const valor = via === "trakt" ? "trakt-teste" : "semalg." + b64url(new TextEncoder().encode(JSON.stringify({ is_anonymous: true }))) + ".teste";
    sqlite.prepare("INSERT INTO sessao (hash, id, nome, expira) VALUES (?, ?, '', 9999999999)")
      .run(createHash("sha256").update(via + ":" + valor).digest("hex"), "nuvio:aaa");
    const r = await worker.fetch(new Request("https://w.test" + CONTA_TVS, {
      method: "POST", headers: { authorization: "Bearer " + valor, "x-nuvio-auth": via }, body: "{}",
    }), env);
    assert.equal(r.status, 401);
  }
});

test("Companion conta: primeiro vinculo exige codigo de uso unico, mesma conta e aprovacao da TV", async (t) => {
  const { apiTv, apiPub, sqlite } = cenario(t);
  const iniciar = (tvId, token = "tok-a") => apiTv(token, "POST", "/v1/companion/parear/iniciar",
    { tvId, nomeTv: "Sala", perfil: 2, escopo: "perfil", parReqId: 19 }, 2);
  const vincular = (alvoTvId, codigo, token = "tok-a") => apiTv(token, "POST", CONTA_VINCULAR,
    { alvoTvId, codigo, conta: "nuvio:bbb", escopo: "casa", nomeCel: "Companion" });
  const a = (await iniciar(TV_A)).body, b = (await iniciar(TV_B, "tok-b")).body;
  assert.equal((await vincular(TV_B, b.codigo)).status, 404);
  assert.equal((await vincular(TV_A, a.codigo, "tok-b")).status, 404);
  assert.equal((await vincular(TV_A, b.codigo)).status, 404);
  assert.equal((await vincular(TV_A, "12")).status, 400);
  assert.equal((await vincular("invalido", a.codigo)).status, 400);
  assert.equal(sqlite.prepare("SELECT count(*) n FROM companion_dispositivo").get().n, 0);
  const pendente = await vincular(TV_A, a.codigo);
  assert.equal(pendente.status, 200);
  assert.equal(pendente.headers.get("cache-control"), "no-store");
  assert.equal(pendente.body.estado, "pendente");
  assert.equal(pendente.body.escopo, "perfil");
  assert.equal(pendente.body.perfilDono, 2);
  assert.equal(pendente.body.parReqId, 19);
  assert.equal((await verificarBilheteHmac(pendente.body.bilhete)).pendente, 1);
  assert.equal((await vincular(TV_A, a.codigo)).status, 404);
  const { celId, celSegredo } = pendente.body;
  const sessao = () => apiPub("/v1/companion/celular/sessao", { tvId: TV_A, celId, celSegredo });
  assert.equal((await sessao()).body.estado, "pendente");
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/parear/confirmar",
    { tvId: TV_A, celId, aceitar: 1, parReqId: 19 }, 2)).status, 200);
  assert.equal((await sessao()).body.estado, "ativo");
  assert.equal((await vincular(TV_B, b.codigo, "tok-b")).status, 200);
});

test("Companion conta: infantil, codigo vencido, limites e indisponibilidade do servidor", async (t) => {
  const { apiTv, sqlite } = cenario(t);
  const a = (await apiTv("tok-a", "POST", "/v1/companion/parear/iniciar", {
    tvId: TV_A, perfil: 1, nomeTv: "Sala", escopo: "casa",
  })).body;
  const vincular = () => apiTv("tok-a", "POST", CONTA_VINCULAR, { alvoTvId: TV_A, codigo: a.codigo });
  sqlite.prepare("UPDATE companion_codigo SET expira=1").run();
  assert.equal((await vincular()).status, 404);
  await apiTv("tok-a", "POST", "/v1/companion/tv/sessao", { tvId: TV_A, perfil: 3, inf: 1 });
  const lista = await apiTv("tok-a", "POST", CONTA_TVS);
  assert.equal(lista.body.tvs[0].podeVincular, 0);
  assert.equal((await vincular()).status, 409);
  for (let i = 0; i < 8; i++) assert.equal((await vincular()).status, 409);
  assert.equal((await vincular()).status, 429);
  assert.equal(sqlite.prepare("SELECT count(*) n FROM companion_dispositivo").get().n, 0);
  const sem = cenario(t, { semCompanion: true });
  assert.equal((await sem.apiTv("tok-a", "POST", CONTA_TVS)).status, 503);
});

test("Companion conta: valida a sessão assinada da conta Nuvio sem criar perfil social", async t => {
  const url = "https://sb.test/companion/jwks";
  const { sqlite, apiTv } = cenario(t, { env: { NUVIO_JWKS_URL: url } });
  for (const arq of ["migracao-015-ident-hora.sql", "migracao-016-jwks.sql"])
    sqlite.exec(readFileSync(new URL(arq, import.meta.url), "utf8"));
  const agora = Math.floor(Date.now() / 1000);
  const par = await crypto.subtle.generateKey({ name: "ECDSA", namedCurve: "P-256" }, false, ["sign", "verify"]);
  const publica = await crypto.subtle.exportKey("jwk", par.publicKey);
  const kid = "companion-local";
  sqlite.prepare("INSERT INTO nuvio_jwks(url,chaves,expira,rebusca) VALUES (?,?,?,?)")
    .run(url, JSON.stringify([{ ...publica, kid, alg: "ES256" }]), agora + 3600, agora + 3600);
  sqlite.prepare("INSERT INTO nuvio_conta(sub,ultima_verificacao,nome,revogado) VALUES ('aaa',?,'',0)").run(agora);
  const cod = dados => b64url(new TextEncoder().encode(JSON.stringify(dados)));
  const assinar = async extra => {
    const corpo = cod({ kid, alg: "ES256" }) + "." + cod({ sub:"aaa", iat:agora, exp:agora + 600,
      role:"authenticated", is_anonymous:false, ...extra });
    const assinatura = await crypto.subtle.sign({ name:"ECDSA", hash:"SHA-256" }, par.privateKey, new TextEncoder().encode(corpo));
    return corpo + "." + b64url(new Uint8Array(assinatura));
  };
  assert.equal((await apiTv("tok-a", "POST", "/v1/companion/tv/sessao", { tvId:TV_A, perfil:1 })).status, 200);
  const antes = sqlite.prepare("SELECT count(*) n FROM pessoa").get().n;
  const ler = async extra => apiTv(await assinar(extra), "POST", CONTA_TVS, {}, 3);
  const lista = await ler({});
  assert.equal(lista.status, 200);
  assert.deepEqual(lista.body.tvs.map(v => v.tvId), [TV_A]);
  assert.equal((await ler({ is_anonymous:true })).status, 401);
  assert.equal((await ler({ exp:agora - 1 })).status, 401);
  sqlite.prepare("UPDATE nuvio_conta SET revogado=? WHERE sub='aaa'").run(agora);
  assert.equal((await ler({})).status, 401);
  assert.equal(sqlite.prepare("SELECT count(*) n FROM pessoa").get().n, antes);
});
