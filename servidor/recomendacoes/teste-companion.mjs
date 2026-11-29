// Nuvio Companion + Web Push (RFC 8291 + RFC 8292) contra o WORKER INTEIRO
// (src/index.js -> fetch/scheduled) com SQLite em memoria e Web Crypto real.
//   node --test servidor/recomendacoes/teste-companion.mjs
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import worker from "./src/index.js";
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
  "migracao-024-companion.sql",
];

const SEGREDO = "segredo-companion-teste";
const TV_A = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
const TV_B = "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";

function banco(t, semCompanion = false) {
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => sqlite.close());
  for (const m of MIGRACOES) {
    if (semCompanion && m === "migracao-024-companion.sql") continue;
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
    return {
      first: async () => st.get(...valores) ?? null,
      all: async () => ({ results: st.all(...valores) }),
      run: async () => {
        const r = st.run(...valores);
        return { meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } };
      },
      _exec: () => st.run(...valores),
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
        for (const s of lista) s._exec();
        sqlite.exec("COMMIT");
      } catch (e) {
        sqlite.exec("ROLLBACK");
        throw e;
      }
      return [];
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
  const apiPub = async (rota, corpo, ip = "10.20.30.40", metodo = "POST") => {
    const res = await worker.fetch(new Request("https://w.test" + rota, {
      method: metodo,
      headers: { "cf-connecting-ip": ip, "content-type": "application/json" },
      body: metodo === "POST" ? JSON.stringify(corpo ?? {}) : undefined,
    }), env);
    const txt = await res.text();
    let body = null;
    try { body = txt ? JSON.parse(txt) : null; } catch { body = txt; }
    return { status: res.status, body, headers: res.headers };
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
  const txtDec = JSON.stringify(dec);
  assert.ok(!txtDec.includes("busca-secreta-123") && !txtDec.includes("9876") && !txtDec.includes("minha-senha-secreta"));

  // HTTP 410 remove assinatura automaticamente de companion_push.
  pushStatus = 410;
  const ch410 = await apiTv("tok-a", "POST", "/v1/companion/push/chamar", {
    tvId: TV_A, motivo: "convite_sala", titulo: "Duna",
  });
  assert.deepEqual(ch410.body, { ok: 1, enviados: 0, removidos: 1 });
  const lista2 = await apiTv("tok-a", "GET", `/v1/companion/dispositivos?tvId=${TV_A}`);
  assert.equal(lista2.body.dispositivos[0].pushAtivo, 0);

  // Rate limit 10/min por conta em push/chamar (2 ja foram usados acima, +8 ok, 11o -> 429).
  for (let i = 0; i < 8; i++) {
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
