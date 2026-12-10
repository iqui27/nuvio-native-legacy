// Escolher em Grupo (migracao 026, src/grupo.js) contra o WORKER INTEIRO
// (src/index.js -> fetch/scheduled) com SQLite em memoria e Web Crypto real.
//   node servidor/recomendacoes/teste-grupo.mjs
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import worker from "./src/index.js";
import { deB64url } from "./src/webpush.js";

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
  "migracao-024-companion.sql",
  "migracao-025-jornadas-social.sql",
  "migracao-026-grupo.sql",
];

const SEGREDO = "segredo-grupo-teste";
const TV_A = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
const TV_B = "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";

function banco(t, semGrupo = false) {
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => sqlite.close());
  for (const m of MIGRACOES) {
    if (semGrupo && m === "migracao-026-grupo.sql") continue;
    for (const cmd of readFileSync(new URL(m, import.meta.url), "utf8").split(/;\s*\n/)) {
      const c = cmd.replace(/^\s*--.*$/gm, "").trim();
      if (!c) continue;
      try { sqlite.exec(c); } catch (e) { if (!/duplicate column/.test(String(e.message))) throw e; }
    }
  }
  if (semGrupo) {
    sqlite.exec("DROP TABLE IF EXISTS grupo_rodada;");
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
  sessao("tok-c", "nuvio:ccc", "Carolina");
  sessao("tok-e", "nuvio:eee", "Estranho");
  return { sqlite, DB };
}

async function verificarBilheteGrupo(bilhete, segredo = SEGREDO) {
  assert.ok(typeof bilhete === "string" && bilhete.length <= 4096, "bilhete deve respeitar 4096 bytes");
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
  const carga = JSON.parse(new TextDecoder().decode(deB64url(corpo)));
  assert.equal(carga.v, 1);
  assert.equal(carga.tipo, "grupo");
  assert.match(carga.grupoId, /^[0-9a-f]{32}$/);
  assert.match(carga.codigo, /^\d{6}$/);
  return carga;
}

function cenario(t, extra = {}) {
  const { sqlite, DB } = banco(t, extra.semGrupo);
  const origFetch = globalThis.fetch;
  globalThis.fetch = async (u) => { throw new Error("rede inesperada: " + u); };
  t.after(() => { globalThis.fetch = origFetch; });
  const env = {
    DB,
    SUPABASE_URL: "https://sb.test",
    SUPABASE_ANON_KEY: "anon",
    TRAKT_CLIENT_ID: "tc",
    SALA_SEGREDO: SEGREDO,
    JUNTOS_URL: "https://juntos.test",
    ...(extra.env || {}),
  };
  const amigos = (x, y) => {
    for (const [a, b] of [[x, y], [y, x]]) {
      sqlite.prepare("INSERT OR IGNORE INTO contato (a, b, criado, via) VALUES (?, ?, 1, 'pedido')").run(a, b);
    }
  };
  const apiTv = async (token, metodo, rota, corpo, perfil) => {
    const headers = token ? { authorization: `Bearer ${token}`, "x-nuvio-auth": "nuvio" } : {};
    if (perfil) headers["x-nuvio-perfil"] = String(perfil);
    if (metodo === "POST") headers["content-type"] = "application/json";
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
  return { sqlite, env, amigos, apiTv, apiPub };
}

async function parearCelular(apiTv, apiPub, token, tvId, { escopo = "perfil", perfil = 1 } = {}) {
  await apiTv(token, "POST", "/v1/companion/tv/sessao", { tvId, nomeTv: "Sala", perfil, perfilNome: "Dono" });
  const ini = await apiTv(token, "POST", "/v1/companion/parear/iniciar", { tvId, escopo, perfil });
  const resg = await apiPub("/v1/companion/parear/resgatar", { codigo: ini.body.codigo, nomeCel: "Pixel" });
  await apiTv(token, "POST", "/v1/companion/parear/confirmar", { tvId, celId: resg.body.celId, aceitar: 1 });
  return { tvId, celId: resg.body.celId, celSegredo: resg.body.celSegredo };
}

test("503 limpo sem SALA_SEGREDO, sem JUNTOS_URL ou sem migracao 026", async (t) => {
  const semSeg = cenario(t, { env: { SALA_SEGREDO: "" } });
  assert.equal((await semSeg.apiTv("tok-a", "POST", "/v1/grupo", {})).status, 503);
  assert.equal((await semSeg.apiPub("/v1/grupo/celular/entrar", { codigo: "123456" })).status, 503);

  const semUrl = cenario(t, { env: { JUNTOS_URL: "" } });
  assert.equal((await semUrl.apiTv("tok-a", "POST", "/v1/grupo", {})).status, 503);
  assert.equal((await semUrl.apiPub("/v1/grupo/celular/entrar", { codigo: "123456" })).status, 503);

  const semTab = cenario(t, { semGrupo: true });
  assert.equal((await semTab.apiTv("tok-a", "POST", "/v1/grupo", {})).status, 503);
  assert.equal((await semTab.apiTv("tok-a", "POST", "/v1/grupo/entrar", { codigo: "123456" })).status, 503);
  assert.equal((await semTab.apiPub("/v1/grupo/celular/entrar", { codigo: "123456" })).status, 503);
});

test("POST /v1/grupo, /v1/grupo/entrar e /v1/grupo/fim: auth, bilhete, D1, bloqueio e teto de tamanho", async (t) => {
  const { sqlite, apiTv, amigos } = cenario(t);
  amigos("nuvio:aaa", "nuvio:bbb");
  amigos("nuvio:aaa", "nuvio:ccc");

  assert.equal((await apiTv(null, "POST", "/v1/grupo", {})).status, 401);
  assert.equal((await apiTv("tok-a", "GET", "/v1/grupo")).status, 405);
  assert.equal((await apiTv("tok-a", "GET", "/v1/grupo/entrar")).status, 405);
  assert.equal((await apiTv("tok-a", "GET", "/v1/grupo/fim")).status, 405);

  const pilhaGrande = Array.from({ length: 18 }, (_, i) => ({
    imdb: `tt10000${String(i).padStart(2, "0")}`,
    titulo: `Filme Longo Numero ${i} ` + "X".repeat(80),
    ano: 2020 + (i % 5),
    durLabel: "2h05",
    generos: "Drama, Ficcao",
    poster: i === 0 ? "javascript:alert(1)" : `https://image.tmdb.org/t/p/w500/p${i}.jpg`,
    motivo: "Na lista de Henrique e amigos " + "Y".repeat(60),
    notaStr: "8.4",
  }));

  const agoraS = Math.floor(Date.now() / 1000);
  const cr = await apiTv("tok-a", "POST", "/v1/grupo", {
    filtros: { tipo: "filmes", dur: "curto", climas: ["tensao", "leve"] },
    pilha: pilhaGrande,
  });
  assert.equal(cr.status, 200);
  assert.match(cr.body.id, /^[0-9a-f]{32}$/);
  assert.match(cr.body.codigo, /^\d{6}$/);
  assert.equal(cr.body.ws, "wss://juntos.test/grupo/ws");
  assert.equal(cr.body.web, `https://juntos.test/g/${cr.body.codigo}`);

  const row = sqlite.prepare("SELECT * FROM grupo_rodada WHERE id = ?").get(cr.body.id);
  assert.equal(row.anfitriao, "nuvio:aaa");
  assert.equal(row.conta, "nuvio:aaa");
  assert.equal(row.estado, "montando");
  assert.ok(row.expira >= agoraS + 4 * 3600 - 2 && row.expira <= agoraS + 4 * 3600 + 2);
  const pilhaSalva = JSON.parse(row.pilha_json);
  assert.equal(pilhaSalva.length, 18);
  assert.equal(pilhaSalva[0].poster, undefined, "poster nao-https descartado");

  const bAnf = await verificarBilheteGrupo(cr.body.bilhete);
  assert.equal(bAnf.papel, "anfitriao");
  assert.equal(bAnf.pessoa, "nuvio:aaa");
  assert.equal(bAnf.nome, "Henrique");
  assert.equal(bAnf.cfg.codigo, cr.body.codigo);
  assert.deepEqual(bAnf.cfg.filtros, { tipo: "filmes", dur: "curto", climas: ["tensao", "leve"] });
  assert.ok(bAnf.exp - agoraS <= 120 && bAnf.exp > agoraS);
  assert.ok(bAnf.n);

  // Reentrada do anfitriao por codigo com hifen/espaco e por id.
  const codFmt = cr.body.codigo.slice(0, 3) + "-" + cr.body.codigo.slice(3);
  const re = await apiTv("tok-a", "POST", "/v1/grupo/entrar", { codigo: codFmt });
  assert.equal(re.status, 200);
  assert.equal(re.body.ws, "wss://juntos.test/grupo/ws");
  assert.equal((await verificarBilheteGrupo(re.body.bilhete)).papel, "anfitriao");
  assert.equal(re.body.resumo.id, cr.body.id);

  // Amigo entra por codigo e por id -> convidado.
  const entB = await apiTv("tok-b", "POST", "/v1/grupo/entrar", { id: cr.body.id });
  assert.equal(entB.status, 200);
  assert.equal(entB.body.ws, "wss://juntos.test/grupo/ws");
  assert.equal((await verificarBilheteGrupo(entB.body.bilhete)).papel, "convidado");

  // Bloqueio nos dois sentidos parece "nao existe" (404).
  sqlite.prepare("INSERT INTO bloqueio (quem, alvo, criado) VALUES ('nuvio:ccc', 'nuvio:aaa', 1)").run();
  assert.equal((await apiTv("tok-c", "POST", "/v1/grupo/entrar", { codigo: cr.body.codigo })).status, 404);
  sqlite.prepare("INSERT INTO bloqueio (quem, alvo, criado) VALUES ('nuvio:aaa', 'nuvio:eee', 1)").run();
  assert.equal((await apiTv("tok-e", "POST", "/v1/grupo/entrar", { id: cr.body.id })).status, 404);

  // Fim: so o anfitriao apaga a rodada.
  assert.equal((await apiTv("tok-b", "POST", "/v1/grupo/fim", { id: cr.body.id })).status, 200);
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM grupo_rodada WHERE id = ?").get(cr.body.id).n, 1);
  assert.equal((await apiTv("tok-a", "POST", "/v1/grupo/fim", { id: cr.body.id })).status, 200);
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM grupo_rodada WHERE id = ?").get(cr.body.id).n, 0);
  assert.equal((await apiTv("tok-b", "POST", "/v1/grupo/entrar", { codigo: cr.body.codigo })).status, 404);
});

test("perfil infantil em /v1/grupo* e /v1/grupo/celular/entrar", async (t) => {
  const { apiTv, apiPub, amigos } = cenario(t);
  // Conta bbb: perfil 1 adulto (nuvio:bbb), perfil 2 infantil (nuvio:bbb:2).
  // aaa e amigo do adulto; eee e amigo SO do perfil infantil.
  amigos("nuvio:aaa", "nuvio:bbb");
  amigos("nuvio:aaa", "nuvio:bbb:2");
  amigos("nuvio:eee", "nuvio:bbb:2");

  const gA = (await apiTv("tok-a", "POST", "/v1/grupo", {})).body;
  const gE = (await apiTv("tok-e", "POST", "/v1/grupo", {})).body;

  // Crianca entra na rodada de quem a conta conhece (aaa), nao na de estranho (eee).
  const okChild = await apiTv("tok-b", "POST", "/v1/grupo/entrar", { codigo: gA.codigo, infantil: 1 }, 2);
  assert.equal(okChild.status, 200);
  assert.equal((await verificarBilheteGrupo(okChild.body.bilhete)).inf, 1);
  assert.equal((await apiTv("tok-b", "POST", "/v1/grupo/entrar", { codigo: gE.codigo, infantil: 1 }, 2)).status, 403);

  // Rodada criada por perfil infantil:
  const gKid = (await apiTv("tok-b", "POST", "/v1/grupo", { infantil: 1 }, 2)).body;
  assert.equal((await apiTv("tok-e", "POST", "/v1/grupo/entrar", { codigo: gKid.codigo })).status, 403);
  assert.equal((await apiTv("tok-a", "POST", "/v1/grupo/entrar", { codigo: gKid.codigo })).status, 200);
  // Convidado anonimo de QR nao entra na rodada infantil, mas Companion conhecido entra.
  assert.equal((await apiPub("/v1/grupo/celular/entrar", { codigo: gKid.codigo, nome: "Anon" })).status, 403);
  const celA = await parearCelular(apiTv, apiPub, "tok-a", TV_A, { escopo: "perfil", perfil: 1 });
  const celE = await parearCelular(apiTv, apiPub, "tok-e", TV_B, { escopo: "perfil", perfil: 1 });
  assert.equal((await apiPub("/v1/grupo/celular/entrar", { codigo: gKid.codigo, ...celE })).status, 403);
  const okCelA = await apiPub("/v1/grupo/celular/entrar", { codigo: gKid.codigo, ...celA });
  assert.equal(okCelA.status, 200);
  assert.equal(okCelA.body.pessoaId, "nuvio:aaa:1");
});

test("POST /v1/grupo/celular/entrar: convidado anonimo, Companion ativo/revogado/bloqueado, limpeza nome e exp=3600", async (t) => {
  const { sqlite, apiTv, apiPub } = cenario(t);
  const g = (await apiTv("tok-a", "POST", "/v1/grupo", {})).body;
  const agoraS = Math.floor(Date.now() / 1000);

  assert.equal((await apiPub("/v1/grupo/celular/entrar", {}, "1.1.1.1", "GET")).status, 405);
  assert.equal((await apiPub("/v1/grupo/celular/entrar", { codigo: "12ab" })).status, 400);
  assert.equal((await apiPub("/v1/grupo/celular/entrar", { codigo: "000000" })).status, 404);

  // Convidado anonimo com limpeza de nome (1..32 chars) e sessao aleatoria.
  const c1 = await apiPub("/v1/grupo/celular/entrar", {
    codigo: g.codigo.slice(0, 3) + " " + g.codigo.slice(3),
    nome: "  João\n  Pedro!! @#$  " + "Z".repeat(40),
  }, "1.2.3.4");
  assert.equal(c1.status, 200);
  assert.equal(c1.body.ok, 1);
  assert.equal(c1.body.id, g.id);
  assert.equal(c1.body.codigo, g.codigo);
  assert.match(c1.body.pessoaId, /^conv:[0-9a-f]{32}$/);
  assert.ok(c1.body.nome.length >= 1 && c1.body.nome.length <= 32);
  assert.ok(!/[\n!@#$]/.test(c1.body.nome));
  assert.equal(c1.body.ws, "wss://juntos.test/grupo/ws");
  assert.equal(c1.headers.get("cache-control"), "no-store");

  const b1 = await verificarBilheteGrupo(c1.body.bilhete);
  assert.equal(b1.papel, "convidado");
  assert.equal(b1.pessoa, c1.body.pessoaId);
  assert.equal(b1.nome, c1.body.nome);
  assert.ok(b1.exp - agoraS >= 3590 && b1.exp - agoraS <= 3610);

  // Segundo anonimo sem nome recebe nome padrao seguro e pessoaId distinto.
  const c2 = await apiPub("/v1/grupo/celular/entrar", { codigo: g.codigo, nome: "!!!" }, "1.2.3.5");
  assert.equal(c2.status, 200);
  assert.equal(c2.body.nome, "Convidado");
  assert.notEqual(c2.body.pessoaId, c1.body.pessoaId);

  // Companion autenticado usa conta/perfil real; pendente/revogado falha com 403.
  const ini = await apiTv("tok-b", "POST", "/v1/companion/parear/iniciar", { tvId: TV_B, escopo: "perfil", perfil: 2 });
  const resg = await apiPub("/v1/companion/parear/resgatar", { codigo: ini.body.codigo, nomeCel: "Galaxy" });
  const pendRes = await apiPub("/v1/grupo/celular/entrar", {
    codigo: g.codigo, tvId: TV_B, celId: resg.body.celId, celSegredo: resg.body.celSegredo,
  });
  assert.equal(pendRes.status, 403, "Companion pendente nao autentica");

  await apiTv("tok-b", "POST", "/v1/companion/parear/confirmar", { tvId: TV_B, celId: resg.body.celId, aceitar: 1 });
  const okComp = await apiPub("/v1/grupo/celular/entrar", {
    codigo: g.codigo, nome: "Gustavo Cel", tvId: TV_B, celId: resg.body.celId, celSegredo: resg.body.celSegredo,
  });
  assert.equal(okComp.status, 200);
  assert.equal(okComp.body.pessoaId, "nuvio:bbb:2");
  assert.equal(okComp.body.nome, "Gustavo Cel");
  const bComp = await verificarBilheteGrupo(okComp.body.bilhete);
  assert.equal(bComp.pessoa, "nuvio:bbb:2");
  assert.equal(bComp.papel, "convidado");

  // Bloqueado pelo anfitriao recebe 404.
  sqlite.prepare("INSERT INTO bloqueio (quem, alvo, criado) VALUES ('nuvio:aaa', 'nuvio:bbb:2', 1)").run();
  assert.equal((await apiPub("/v1/grupo/celular/entrar", {
    codigo: g.codigo, tvId: TV_B, celId: resg.body.celId, celSegredo: resg.body.celSegredo,
  })).status, 404);

  // Companion com escopo "casa" respeita perfil ativo informado e valida teto de corpo (413).
  const celCasa = await parearCelular(apiTv, apiPub, "tok-c", "cccccccccccccccccccccccccccccccc", { escopo: "casa", perfil: 0 });
  const okCasa = await apiPub("/v1/grupo/celular/entrar", {
    codigo: g.codigo, perfil: 3, ...celCasa,
  });
  assert.equal(okCasa.status, 200);
  assert.equal(okCasa.body.pessoaId, "nuvio:ccc:3");
  assert.equal((await apiPub("/v1/grupo/celular/entrar", { codigo: g.codigo, nome: "X".repeat(3000) })).status, 413);

  // Revogado recebe 403.
  await apiTv("tok-b", "POST", "/v1/companion/dispositivos/revogar", { tvId: TV_B, celId: resg.body.celId });
  assert.equal((await apiPub("/v1/grupo/celular/entrar", {
    codigo: g.codigo, tvId: TV_B, celId: resg.body.celId, celSegredo: resg.body.celSegredo,
  })).status, 403);
});

test("rate limits e limpeza scheduled em grupo_rodada", async (t) => {
  t.mock.method(Date, "now", () => 1_760_000_040_000);
  const { sqlite, env, apiTv, apiPub } = cenario(t);
  const g = (await apiTv("tok-a", "POST", "/v1/grupo", {})).body;

  // Rate limit por IP em /v1/grupo/celular/entrar (20/10min).
  for (let i = 0; i < 20; i++) {
    assert.equal((await apiPub("/v1/grupo/celular/entrar", { codigo: "999999" }, "9.9.9.9")).status, 404);
  }
  assert.equal((await apiPub("/v1/grupo/celular/entrar", { codigo: g.codigo }, "9.9.9.9")).status, 429);
  assert.equal((await apiPub("/v1/grupo/celular/entrar", { codigo: g.codigo }, "9.9.9.10")).status, 200);

  // Rate limit de codigo errado em /v1/grupo/entrar (10/h).
  for (let i = 0; i < 10; i++) {
    assert.equal((await apiTv("tok-b", "POST", "/v1/grupo/entrar", { codigo: "888888" })).status, 404);
  }
  assert.equal((await apiTv("tok-b", "POST", "/v1/grupo/entrar", { codigo: "888888" })).status, 429);
  assert.equal((await apiTv("tok-b", "POST", "/v1/grupo/entrar", { codigo: g.codigo })).status, 429);

  // Rate limit de criacao /v1/grupo (20/h: 1 ja criada + 19 -> 200, 21a -> 429).
  for (let i = 0; i < 19; i++) {
    assert.equal((await apiTv("tok-a", "POST", "/v1/grupo", {})).status, 200);
  }
  assert.equal((await apiTv("tok-a", "POST", "/v1/grupo", {})).status, 429);

  // Expirada nao entra (404) e scheduled() remove expiradas preservando vivas.
  const agoraS = Math.floor(Date.now() / 1000);
  sqlite.prepare(
    "INSERT INTO grupo_rodada (id, codigo, anfitriao, conta, criado, expira) VALUES (?, '111111', 'nuvio:aaa', 'nuvio:aaa', ?, ?)"
  ).run("cccccccccccccccccccccccccccccccc", agoraS - 20000, agoraS - 10);
  assert.equal((await apiPub("/v1/grupo/celular/entrar", { codigo: "111111" }, "3.3.3.3")).status, 404);

  await worker.scheduled({}, env);
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM grupo_rodada WHERE id = 'cccccccccccccccccccccccccccccccc'").get().n, 0);
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM grupo_rodada WHERE id = ?").get(g.id).n, 1);
});
