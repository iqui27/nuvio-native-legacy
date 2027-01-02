// Trava de serie (migracao 012) contra o WORKER INTEIRO
// (src/index.js -> fetch), com SQLite real em memoria e sem rede: as sessoes sao
// semeadas como preparar-local.sh faz, e as verificacoes de token no Trakt, no
// Supabase e no Simkl sao respondidas por um fetch falso. Node 22+:
//   node --test servidor/recomendacoes/teste-trava.mjs
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import worker from "./src/index.js";

const MIGRACOES = ["schema.sql", "migracao-001-avatar-nota.sql", "migracao-002-descobrivel.sql",
  "migracao-003-registro.sql", "migracao-004-triagem.sql", "migracao-005-amigos.sql",
  "migracao-006-social.sql", "migracao-007-resposta.sql", "migracao-008-identidade.sql", "migracao-009-enquete.sql",
  "migracao-012-trava.sql"];

function banco(t) {
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => sqlite.close());
  for (const m of MIGRACOES) {
    // schema.sql ja cria colunas que 001/002 acrescentam: "duplicate column" e
    // esperado, exatamente como em preparar-local.sh. Comando a comando.
    for (const cmd of readFileSync(new URL(m, import.meta.url), "utf8").split(/;\s*\n/)) {
      const c = cmd.replace(/^\s*--.*$/gm, "").trim();
      if (!c) continue;
      try { sqlite.exec(c); } catch (e) { if (!/duplicate column/.test(String(e.message))) throw e; }
    }
  }
  const stmt = (sql, valores) => {
    const st = sqlite.prepare(sql);
    return {
      first: async () => st.get(...valores) ?? null,
      all: async () => ({ results: st.all(...valores) }),
      run: async () => { const r = st.run(...valores);
        return { meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } }; },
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
      try { for (const s of lista) s._exec(); sqlite.exec("COMMIT"); }
      catch (e) { sqlite.exec("ROLLBACK"); throw e; }
      return [];
    },
  };
  const sessao = (via, token, id, nome) => sqlite.prepare(
    "INSERT INTO sessao (hash, id, nome, expira) VALUES (?, ?, ?, 9999999999)"
  ).run(createHash("sha256").update(`${via}:${token}`).digest("hex"), id, nome);
  return { sqlite, DB, sessao };
}

// Os emissores de mentira. Trakt: token -> slug. Supabase: token -> sub e a
// lista de perfis. Simkl: token -> id da conta.
function emissores(t, { trakt = {}, nuvio = {}, perfis = {}, simkl = {}, perfisFalha = false } = {}) {
  const original = globalThis.fetch;
  globalThis.fetch = async (url, op = {}) => {
    const u = String(url);
    const tok = String(op.headers?.authorization || "").replace("Bearer ", "");
    if (u.startsWith("https://api.trakt.tv/users/settings")) {
      const slug = trakt[tok];
      return slug ? Response.json({ user: { ids: { slug }, name: slug.toUpperCase() } }) : new Response("", { status: 401 });
    }
    if (u === "https://sb.test/auth/v1/user") {
      const sub = nuvio[tok];
      return sub ? Response.json({ id: sub, user_metadata: {} }) : new Response("", { status: 401 });
    }
    if (u === "https://sb.test/rest/v1/rpc/sync_pull_profiles") {
      if (perfisFalha) return new Response("", { status: 500 });
      return Response.json((perfis[tok] || [1]).map((i) => ({ profile_index: i })));
    }
    if (u === "https://api.simkl.com/users/settings") {
      const id = simkl[tok];
      return id ? Response.json({ user: { name: "Simkl " + id }, account: { id } }) : new Response("", { status: 401 });
    }
    throw new Error("rede inesperada no teste: " + u);
  };
  t.after(() => { globalThis.fetch = original; });
}

function cliente(env) {
  // api(via, token, metodo, rota, corpo?, perfil?)
  return async (via, token, metodo, rota, corpo, perfil) => {
    const headers = { authorization: `Bearer ${token}`, "x-nuvio-auth": via };
    if (perfil) headers["x-nuvio-perfil"] = String(perfil);
    const req = new Request("https://w.test" + rota, {
      method: metodo, headers, body: metodo === "POST" ? JSON.stringify(corpo ?? {}) : undefined,
    });
    const res = await worker.fetch(req, env);
    const txt = await res.text();
    let body = null;
    try { body = txt ? JSON.parse(txt) : null; } catch { body = txt; }
    return { status: res.status, body };
  };
}

function cenario(t, opcoes) {
  const b = banco(t);
  emissores(t, opcoes);
  const env = { DB: b.DB, SUPABASE_URL: "https://sb.test", SUPABASE_ANON_KEY: "anon",
                TRAKT_CLIENT_ID: "tc", ...(opcoes?.env || {}) };
  b.sessao("nuvio", "tok-a", "nuvio:aaa", "");
  b.sessao("nuvio", "tok-b", "nuvio:bbb", "Gustavo");
  b.sessao("nuvio", "tok-c", "nuvio:ccc", "Carolina");
  b.sessao("nuvio", "tok-e", "nuvio:eee", "Elisa");
  b.sessao("trakt", "tt-p", "trakt:pedrinho", "Pedrinho");
  return { ...b, env, api: cliente(env) };
}



const A = "nuvio:aaa", A2 = "nuvio:aaa:2", A3 = "nuvio:aaa:3";

test("criar: so perfis da mesma conta, 2 a 8, e quem cria entra", async (t) => {
  const { api } = cenario(t);
  let r = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0001", modo: 1, membros: ["nuvio:bbb"] });
  assert.equal(r.status, 400, "amigo de outra conta fica para a Onda 4");
  r = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0001", modo: 1, membros: [] });
  assert.equal(r.status, 400, "sozinho nao e trava");
  r = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0001:1:2", modo: 1, membros: [A2] });
  assert.equal(r.status, 400, "serie com :T:E e recusada");
  r = await api("trakt", "tt-p", "POST", "/v1/trava", { serie: "tt0001", modo: 1, membros: [A2] });
  assert.equal(r.status, 403, "sem conta Nuvio nao ha perfis");
  r = await api("nuvio", "tok-a", "POST", "/v1/trava",
    { serie: "tt0001", titulo: "Severance", poster: "javascript:x", modo: 1, pin: 1, membros: [A2, A3, A2] });
  assert.equal(r.status, 200);
  assert.match(r.body.id, /^[0-9a-f]{32}$/);
  assert.equal(r.body.trava.poster, "", "poster so https");
  assert.deepEqual(r.body.trava.membros.map((m) => m.pessoa), [A, A2, A3]);
  assert.ok(r.body.trava.membros.every((m) => m.estado === 1 && m.t === 0 && m.e === 0));
});

test("GET /v1/travas: so membros veem; ETag e travaRev em /v1/rec andam juntos", async (t) => {
  const { api, env } = cenario(t);
  const c = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0001", modo: 1, membros: [A2] });
  const id = c.body.id;
  const a2 = await api("nuvio", "tok-a", "GET", "/v1/travas", null, 2);
  assert.equal(a2.body.travas.length, 1);
  assert.equal(a2.body.travas[0].id, id);
  const a3 = await api("nuvio", "tok-a", "GET", "/v1/travas", null, 3);
  assert.equal(a3.body.travas.length, 0, "perfil 3 nao e membro: nao ve a posicao de ninguem");
  const b = await api("nuvio", "tok-b", "GET", "/v1/travas");
  assert.equal(b.body.travas.length, 0, "outra conta nao ve nada");

  // ETag: 304 sem mudanca, 200 depois de um passo.
  const req = (etag) => worker.fetch(new Request("https://w.test/v1/travas", {
    headers: { authorization: "Bearer tok-a", "x-nuvio-auth": "nuvio", ...(etag ? { "if-none-match": etag } : {}) } }), env);
  const r1 = await req();
  const et = r1.headers.get("etag");
  assert.equal((await req(et)).status, 304);
  const rec0 = await api("nuvio", "tok-a", "GET", "/v1/rec");
  await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 1, e: 1 });
  assert.equal((await req(et)).status, 200, "passo invalida o 304");
  const rec1 = await api("nuvio", "tok-a", "GET", "/v1/rec");
  assert.ok(rec1.body.travaRev > rec0.body.travaRev, "/v1/rec traz a revisao nova");
  const rec2 = await api("nuvio", "tok-a", "GET", "/v1/rec", null, 2);
  assert.equal(rec2.body.travaRev, rec1.body.travaRev, "o outro membro tambem ve a revisao subir");
});

test("passo: so avanca, desfazer volta, Juntos marca outro perfil da conta, nunca de outra conta", async (t) => {
  const { api } = cenario(t);
  const { body: { id } } = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0001", modo: 0, membros: [A2] });
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 1, e: 3 })).body.mudou, 1);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 1, e: 2 })).body.mudou, 0);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 1, e: 2, desfazer: 1 })).body.mudou, 1);
  // Juntos: a TV do perfil principal anda o perfil 2 tambem.
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 1, e: 2, pessoa: A2 })).status, 200);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 1, e: 2, pessoa: A3 })).status, 404,
    "perfil da conta que nao e membro");
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 1, e: 2, pessoa: "nuvio:bbb" })).status, 403);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 0, e: 2 })).status, 400);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 0, e: 0 })).status, 400);
  // Desfazer pode voltar a "nao comecou".
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 0, e: 0, desfazer: 1, pessoa: A2 })).body.mudou, 1);
  await api("nuvio", "tok-a", "POST", "/v1/trava/passo", { id, t: 1, e: 2, pessoa: A2 });
  const l = await api("nuvio", "tok-a", "GET", "/v1/travas", null, 2);
  const pos = Object.fromEntries(l.body.travas[0].membros.map((m) => [m.pessoa, `${m.t}x${m.e}`]));
  assert.deepEqual(pos, { [A]: "1x2", [A2]: "1x2" });
  // Outra conta nao mexe numa trava que nao e dela.
  assert.equal((await api("nuvio", "tok-b", "POST", "/v1/trava/passo", { id, t: 5, e: 5 })).status, 404);
});

test("gestao: modo, pin, pausar, membros, sair e apagar", async (t) => {
  const { api } = cenario(t);
  const { body: { id } } = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0001", modo: 1, membros: [A2, A3] });
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/modo", { id, modo: 0 })).body.trava.modo, 0);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/pin", { id, pin: 1 })).body.trava.pin, 1);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/pausar", { id, pausada: 1 })).body.trava.pausada, 1);
  let r = await api("nuvio", "tok-a", "POST", "/v1/trava/membros", { id, membros: [A3] });
  assert.deepEqual(r.body.trava.membros.map((m) => m.pessoa), [A, A3]);
  assert.equal((await api("nuvio", "tok-a", "GET", "/v1/travas", null, 2)).body.travas.length, 0, "quem saiu nao ve mais");
  r = await api("nuvio", "tok-a", "POST", "/v1/trava/membros", { id, membros: [A2, A3] });
  assert.equal(r.body.trava.membros.length, 3, "voltar a entrar reativa");
  // Sair: o perfil 3 sai; sobram dois.
  r = await api("nuvio", "tok-a", "POST", "/v1/trava/sair", { id }, 3);
  assert.equal(r.status, 200);
  assert.equal((await api("nuvio", "tok-a", "GET", "/v1/travas", null, 3)).body.travas.length, 0);
  // Sair com dois: a trava acaba para todos.
  r = await api("nuvio", "tok-a", "POST", "/v1/trava/sair", { id }, 2);
  assert.equal(r.body.apagada, 1);
  assert.equal((await api("nuvio", "tok-a", "GET", "/v1/travas")).body.travas.length, 0);
  // Apagar.
  const n = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0002", modo: 1, membros: [A2] });
  assert.equal((await api("nuvio", "tok-b", "POST", "/v1/trava/apagar", { id: n.body.id })).status, 404);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/apagar", { id: n.body.id }, 2)).body.apagada, 1);
});

test("limites: 30 travas ativas por pessoa", async (t) => {
  const { api, sqlite } = cenario(t);
  for (let i = 0; i < 30; i++)
    sqlite.prepare("INSERT INTO trava_membro (trava, pessoa, estado) VALUES (?, ?, 1)").run("x" + i, A);
  const r = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0001", modo: 1, membros: [A2] });
  assert.equal(r.status, 429);
});

const B = "nuvio:bbb", C = "nuvio:ccc", E = "nuvio:eee", TP = "trakt:pedrinho";

function ligarAmigos(sqlite, a, b) {
  sqlite.prepare("INSERT OR IGNORE INTO contato (a, b, criado) VALUES (?, ?, 100)").run(a, b);
  sqlite.prepare("INSERT OR IGNORE INTO contato (a, b, criado) VALUES (?, ?, 100)").run(b, a);
}

test("amigos: convite (estado 0), nome/av, forca modo 1 e pin 0, bloqueio de modo 0, aceitar e recusar", async (t) => {
  const { api, sqlite } = cenario(t);
  // Registra nomes e avatares reais via POST /v1/eu (como a TV faz).
  await api("nuvio", "tok-a", "POST", "/v1/eu", { nome: "Henrique", avatar: "https://walter.trakt.tv/a.jpg" });
  await api("nuvio", "tok-b", "POST", "/v1/eu", { nome: "Gustavo", avatar: "https://walter.trakt.tv/b.jpg" });
  await api("nuvio", "tok-c", "POST", "/v1/eu", { nome: "Carolina", avatar: "https://walter.trakt.tv/c.jpg" });

  // Contato so num sentido ou bloqueado nao vale.
  sqlite.prepare("INSERT INTO contato (a, b, criado) VALUES (?, ?, 100)").run(A, E);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0001", modo: 1, membros: [E] })).status, 400);

  ligarAmigos(sqlite, A, C);
  sqlite.prepare("INSERT INTO bloqueio (quem, alvo, criado) VALUES (?, ?, 100)").run(C, A);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0001", modo: 1, membros: [C] })).status, 400);

  // Amigo confirmado: entra com estado 0, forca modo 1 e pin 0.
  ligarAmigos(sqlite, A, B);
  const c = await api("nuvio", "tok-a", "POST", "/v1/trava", {
    serie: "tt0001", titulo: "Severance", modo: 0, pin: 1, membros: [B],
  });
  assert.equal(c.status, 200);
  const id = c.body.id;
  assert.equal(c.body.trava.modo, 1);
  assert.equal(c.body.trava.pin, 0);
  const mB = c.body.trava.membros.find((m) => m.pessoa === B);
  assert.equal(mB.estado, 0);
  assert.equal(mB.nome, "Gustavo");
  assert.equal(mB.av, "https://walter.trakt.tv/b.jpg");

  // Rejeita mudar para modo 0 com amigo.
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/modo", { id, modo: 0 })).status, 400);
  // Tentar ligar pin com amigo mantem pin = 0.
  const pinR = await api("nuvio", "tok-a", "POST", "/v1/trava/pin", { id, pin: 1 });
  assert.equal(pinR.status, 200);
  assert.equal(pinR.body.trava.pin, 0);

  // B ve o convite em GET /v1/travas com nome/av do criador.
  const gB0 = await api("nuvio", "tok-b", "GET", "/v1/travas");
  assert.equal(gB0.body.travas.length, 1);
  assert.equal(gB0.body.travas[0].id, id);
  const mA = gB0.body.travas[0].membros.find((m) => m.pessoa === A);
  assert.equal(mA.nome, "Henrique");
  assert.equal(mA.av, "https://walter.trakt.tv/a.jpg");

  // Aceitar: estado 0 -> 1 e sobe travaRev.
  const recA0 = (await api("nuvio", "tok-a", "GET", "/v1/rec")).body.travaRev;
  const ac = await api("nuvio", "tok-b", "POST", "/v1/trava/aceitar", { id });
  assert.equal(ac.status, 200);
  assert.equal(ac.body.trava.membros.find((m) => m.pessoa === B).estado, 1);
  const recA1 = (await api("nuvio", "tok-a", "GET", "/v1/rec")).body.travaRev;
  assert.ok(recA1 > recA0);

  // Amigo aceito avanca o proprio passo, mas nao apaga trava de outro criador.
  assert.equal((await api("nuvio", "tok-b", "POST", "/v1/trava/passo", { id, t: 1, e: 2 })).body.mudou, 1);
  assert.equal((await api("nuvio", "tok-b", "POST", "/v1/trava/apagar", { id })).status, 403);

  // Recusar em trava de 2 apaga a trava e sobe travaRev.
  const c2 = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0002", modo: 1, membros: [B] });
  const id2 = c2.body.id;
  const recA2 = (await api("nuvio", "tok-a", "GET", "/v1/rec")).body.travaRev;
  const recu = await api("nuvio", "tok-b", "POST", "/v1/trava/recusar", { id: id2 });
  assert.equal(recu.status, 200);
  assert.equal(recu.body.apagada, 1);
  assert.ok((await api("nuvio", "tok-a", "GET", "/v1/rec")).body.travaRev > recA2);
  assert.equal((await api("nuvio", "tok-a", "GET", "/v1/travas")).body.travas.length, 1);

  // /trava/membros: com 3 pessoas (A, A2, B) forca modo 1 / pin 0; se B recusar, A e A2 ficam.
  const c3 = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0003", modo: 0, pin: 1, membros: [A2] });
  const id3 = c3.body.id;
  assert.equal(c3.body.trava.modo, 0);
  assert.equal(c3.body.trava.pin, 1);
  const addB = await api("nuvio", "tok-a", "POST", "/v1/trava/membros", { id: id3, membros: [A2, B] });
  assert.equal(addB.status, 200);
  assert.equal(addB.body.trava.modo, 1);
  assert.equal(addB.body.trava.pin, 0);
  assert.equal(addB.body.trava.membros.find((m) => m.pessoa === B).estado, 0);
  const recu3 = await api("nuvio", "tok-b", "POST", "/v1/trava/recusar", { id: id3 });
  assert.equal(recu3.status, 200);
  assert.equal(recu3.body.apagada, undefined);
  assert.deepEqual(recu3.body.trava.membros.map((m) => m.pessoa), [A, A2]);

  // Amigo Trakt confirmado pode aceitar e dar passo.
  ligarAmigos(sqlite, A, TP);
  const c4 = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0004", modo: 1, membros: [TP] });
  assert.equal(c4.status, 200);
  assert.equal((await api("trakt", "tt-p", "POST", "/v1/trava/aceitar", { id: c4.body.id })).status, 200);
  assert.equal((await api("trakt", "tt-p", "POST", "/v1/trava/passo", { id: c4.body.id, t: 1, e: 1 })).body.mudou, 1);
});

test("licenca entre amigos: pedir, bloquear auto-resposta, responder 1|0 e janela de 10 min", async (t) => {
  const { api, sqlite } = cenario(t);
  ligarAmigos(sqlite, A, B);
  const c = await api("nuvio", "tok-a", "POST", "/v1/trava", { serie: "tt0010", titulo: "Dark", modo: 1, membros: [B] });
  const id = c.body.id;
  await api("nuvio", "tok-b", "POST", "/v1/trava/aceitar", { id });

  // A pede licenca para T1E4.
  const recB0 = (await api("nuvio", "tok-b", "GET", "/v1/rec")).body.travaRev;
  const p = await api("nuvio", "tok-a", "POST", "/v1/trava/licenca", { id, t: 1, e: 4 });
  assert.equal(p.status, 200);
  assert.equal(p.body.licenca.ep, "T1E4");
  assert.equal(p.body.licenca.resposta, -1);
  assert.ok((await api("nuvio", "tok-b", "GET", "/v1/rec")).body.travaRev > recB0);

  // B ve em GET /v1/travas.
  const gB = await api("nuvio", "tok-b", "GET", "/v1/travas");
  assert.equal(gB.body.travas[0].licencas.length, 1);
  assert.equal(gB.body.travas[0].licencas[0].de, A);
  assert.equal(gB.body.travas[0].licencas[0].ep, "T1E4");
  assert.equal(gB.body.travas[0].licencas[0].resposta, -1);

  // A nao pode responder o proprio pedido; C nao-membro nao pode responder.
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/trava/licenca/responder", {
    id, de: A, ep: "T1E4", permitir: 1,
  })).status, 403);
  assert.equal((await api("nuvio", "tok-c", "POST", "/v1/trava/licenca/responder", {
    id, de: A, ep: "T1E4", permitir: 1,
  })).status, 404);

  // B permite T1E4 e nega T1E5.
  const recA0 = (await api("nuvio", "tok-a", "GET", "/v1/rec")).body.travaRev;
  const r1 = await api("nuvio", "tok-b", "POST", "/v1/trava/licenca/responder", {
    id, de: A, ep: "T1E4", permitir: 1,
  });
  assert.equal(r1.status, 200);
  assert.equal(r1.body.licenca.resposta, 1);
  assert.ok((await api("nuvio", "tok-a", "GET", "/v1/rec")).body.travaRev > recA0);

  await api("nuvio", "tok-a", "POST", "/v1/trava/licenca", { id, t: 1, e: 5 });
  const r0 = await api("nuvio", "tok-b", "POST", "/v1/trava/licenca/responder", {
    id, de: A, ep: "T1E5", permitir: 0,
  });
  assert.equal(r0.status, 200);
  assert.equal(r0.body.licenca.resposta, 0);

  // Janela: pedido pendente > 10 min nao sai, mas ja respondido antigo continua saindo.
  const antigo = Math.floor(Date.now() / 1000) - 700;
  sqlite.prepare("INSERT INTO trava_licenca (trava, de, ep, criado, resposta) VALUES (?, ?, ?, ?, -1)")
    .run(id, A, "T1E6", antigo);
  sqlite.prepare("INSERT INTO trava_licenca (trava, de, ep, criado, resposta) VALUES (?, ?, ?, ?, 0)")
    .run(id, A, "T1E3", antigo);

  const gA = await api("nuvio", "tok-a", "GET", "/v1/travas");
  const eps = gA.body.travas[0].licencas.map((x) => `${x.ep}:${x.resposta}`);
  assert.ok(eps.includes("T1E4:1"));
  assert.ok(eps.includes("T1E5:0"));
  assert.ok(eps.includes("T1E3:0"));
  assert.ok(!eps.includes("T1E6:-1"));
});
