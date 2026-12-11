// Resenhas de amigos (migracao 025, src/resenha.js, src/social.js) contra o
// WORKER INTEIRO (src/index.js) com SQLite em memoria.
//   node servidor/recomendacoes/teste-resenha.mjs
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import worker from "./src/index.js";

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
  "migracao-013-conquista.sql",
  "migracao-025-jornadas-social.sql",
];

function criarBanco(t, sem025 = false) {
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => sqlite.close());
  for (const m of MIGRACOES) {
    if (sem025 && m === "migracao-025-jornadas-social.sql") continue;
    for (const cmd of readFileSync(new URL(m, import.meta.url), "utf8").split(/;\s*\n/)) {
      const sql = cmd.replace(/^\s*--.*$/gm, "").trim();
      if (!sql) continue;
      try { sqlite.exec(sql); } catch (e) { if (!/duplicate column/.test(String(e.message))) throw e; }
    }
  }
  if (sem025) {
    sqlite.exec("DROP TABLE IF EXISTS resenha; DROP TABLE IF EXISTS titulo_meta;");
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
  const env = { DB, SUPABASE_URL: "https://sb.test", SUPABASE_ANON_KEY: "anon", TRAKT_CLIENT_ID: "tc" };
  const sessao = (tok, id, nome) => sqlite.prepare(
    "INSERT INTO sessao (hash, id, nome, expira) VALUES (?, ?, ?, 9999999999)"
  ).run(createHash("sha256").update(`nuvio:${tok}`).digest("hex"), id, nome);
  sessao("tok-a", "nuvio:aaa", "Henrique");
  sessao("tok-b", "nuvio:bbb", "Gustavo");
  sessao("tok-c", "nuvio:ccc", "Carolina");
  sessao("tok-d", "nuvio:ddd", "Daniel");

  const pessoa = (id, nome, alcance) => sqlite.prepare(
    "INSERT INTO pessoa (id, nome, codigo, avatar, criado, visto, alcance) VALUES (?, ?, ?, '', 100, 100, ?)"
  ).run(id, nome, id.slice(-6), alcance);
  pessoa("nuvio:aaa", "Henrique", 1);
  pessoa("nuvio:bbb", "Gustavo", 1);
  pessoa("nuvio:ccc", "Carolina", 1);
  pessoa("nuvio:ddd", "Daniel", 1);

  const mutuo = (a, b) => {
    sqlite.prepare("INSERT INTO contato (a, b, criado, via) VALUES (?, ?, 100, 'codigo')").run(a, b);
    sqlite.prepare("INSERT INTO contato (a, b, criado, via) VALUES (?, ?, 100, 'codigo')").run(b, a);
  };
  mutuo("nuvio:aaa", "nuvio:bbb");
  mutuo("nuvio:aaa", "nuvio:ccc");
  // Daniel eh contato unilateral de Henrique (nao mutuo)
  sqlite.prepare("INSERT INTO contato (a, b, criado, via) VALUES ('nuvio:aaa', 'nuvio:ddd', 100, 'codigo')").run();

  const api = async (tok, metodo, path, corpo) => {
    const r = await worker.fetch(new Request("https://w.test" + path, {
      method: metodo,
      headers: {
        ...(tok ? { authorization: `Bearer ${tok}`, "x-nuvio-auth": "nuvio" } : {}),
        ...(corpo !== undefined ? { "content-type": "application/json" } : {}),
      },
      body: corpo !== undefined ? JSON.stringify(corpo) : undefined,
    }), env);
    const txt = await r.text();
    let j = null;
    try { j = JSON.parse(txt); } catch {}
    return { s: r.status, j };
  };

  return { sqlite, api };
}

test("POST/GET/DELETE /v1/resenha: validacao, upsert, spoiler e sanitizacao", async (t) => {
  const { api } = criarBanco(t);

  assert.equal((await api(null, "GET", "/v1/resenhas?imdb=tt0133093")).s, 401);
  assert.equal((await api("tok-a", "POST", "/v1/resenha", { imdb: "bad" })).s, 400);
  assert.equal((await api("tok-a", "POST", "/v1/resenha", { imdb: "tt123", midia: "podcast" })).s, 400);
  assert.equal((await api("tok-a", "POST", "/v1/resenha", { imdb: "tt123", nota10: 11 })).s, 400);
  assert.equal((await api("tok-a", "POST", "/v1/resenha", { imdb: "tt123", tags: 4096 })).s, 400);
  assert.equal((await api("tok-a", "POST", "/v1/resenha", { imdb: "tt123", spoiler: 2 })).s, 400);
  assert.equal((await api("tok-a", "POST", "/v1/resenha", { imdb: "tt123", visivel: -1 })).s, 400);
  assert.equal((await api("tok-a", "GET", "/v1/resenhas")).s, 400);

  const textoGrande = "  Obra\tprima!\n" + "x".repeat(600);
  const p1 = await api("tok-b", "POST", "/v1/resenha", {
    imdb: "tt0133093",
    midia: "movie",
    nota10: 9,
    tags: 5,
    texto: textoGrande,
    spoiler: 1,
    visivel: 1,
  });
  assert.equal(p1.s, 200);
  assert.equal(p1.j.ok, 1);
  assert.equal(p1.j.texto.length, 500);
  assert.ok(!/[\t\n]/.test(p1.j.texto));
  assert.equal(p1.j.spoiler, 1);

  // Henrique ve a resenha de Gustavo
  let g = await api("tok-a", "GET", "/v1/resenhas?imdb=tt0133093");
  assert.equal(g.s, 200);
  assert.equal(g.j.minha, null);
  assert.equal(g.j.itens.length, 1);
  assert.deepEqual(Object.keys(g.j.itens[0]).sort(), [
    "atualizado", "imdb", "midia", "nota10", "pessoaAvatar", "pessoaId", "pessoaNome", "spoiler", "tags", "texto",
  ]);
  assert.equal(g.j.itens[0].pessoaId, "nuvio:bbb");
  assert.equal(g.j.itens[0].pessoaNome, "Gustavo");
  assert.equal(g.j.itens[0].nota10, 9);
  assert.equal(g.j.itens[0].tags, 5);
  assert.equal(g.j.itens[0].spoiler, 1);

  // Gustavo atualiza (upsert) deixando visivel: 0 -> some para Henrique, mas continua em `minha`
  const p2 = await api("tok-b", "POST", "/v1/resenha", {
    imdb: "tt0133093",
    midia: "movie",
    nota10: 10,
    tags: 1,
    texto: "Privada",
    spoiler: 0,
    visivel: 0,
  });
  assert.equal(p2.s, 200);
  g = await api("tok-a", "GET", "/v1/resenhas?imdb=tt0133093");
  assert.equal(g.j.itens.length, 0, "visivel=0 nao aparece para amigos");

  const gMinha = await api("tok-b", "GET", "/v1/resenhas?imdb=tt0133093");
  assert.equal(gMinha.j.minha.nota10, 10);
  assert.equal(gMinha.j.minha.texto, "Privada");
  assert.equal(gMinha.j.minha.visivel, 0);

  // Henrique tambem escreve e apaga via DELETE
  await api("tok-a", "POST", "/v1/resenha", { imdb: "tt0133093", nota10: 8, texto: "Boa" });
  const del = await api("tok-a", "DELETE", "/v1/resenha?imdb=tt0133093");
  assert.equal(del.s, 200);
  assert.equal(del.j.ok, 1);
  assert.equal((await api("tok-a", "GET", "/v1/resenhas?imdb=tt0133093")).j.minha, null);
  assert.equal((await api("tok-b", "GET", "/v1/resenhas?imdb=tt0133093")).j.minha.nota10, 10, "delete nao apaga do amigo");
});

test("isolamento por alcance=0, nao-amigo, bloqueado e limite de taxa", async (t) => {
  const { sqlite, api } = criarBanco(t);

  await api("tok-b", "POST", "/v1/resenha", { imdb: "tt1111111", nota10: 8, texto: "Gustavo ok", visivel: 1 });
  await api("tok-c", "POST", "/v1/resenha", { imdb: "tt1111111", nota10: 7, texto: "Carol ok", visivel: 1 });
  await api("tok-d", "POST", "/v1/resenha", { imdb: "tt1111111", nota10: 6, texto: "Daniel nao mutuo", visivel: 1 });

  // Daniel (nao mutuo) nao aparece em ?imdb e da 404 em ?amigo
  let r = await api("tok-a", "GET", "/v1/resenhas?imdb=tt1111111");
  assert.equal(r.j.itens.length, 2);
  assert.ok(!r.j.itens.some((x) => x.pessoaId === "nuvio:ddd"));
  assert.equal((await api("tok-a", "GET", "/v1/resenhas?amigo=nuvio:ddd")).s, 404);
  assert.equal((await api("tok-a", "GET", "/v1/resenhas?amigo=nuvio:aaa")).s, 404);

  // Gustavo bloqueia Henrique -> some de ?imdb e ?amigo da 404
  sqlite.prepare("INSERT INTO bloqueio (quem, alvo, criado) VALUES ('nuvio:bbb', 'nuvio:aaa', 100)").run();
  r = await api("tok-a", "GET", "/v1/resenhas?imdb=tt1111111");
  assert.deepEqual(r.j.itens.map((x) => x.pessoaId), ["nuvio:ccc"]);
  assert.equal((await api("tok-a", "GET", "/v1/resenhas?amigo=nuvio:bbb")).s, 404);

  // Carolina desliga alcance para 0 -> zera resenha.visivel e ?amigo retorna 200 []
  const alc = await api("tok-c", "POST", "/v1/alcance", { nivel: 0 });
  assert.equal(alc.s, 200);
  const visDb = sqlite.prepare("SELECT visivel FROM resenha WHERE pessoa = 'nuvio:ccc' AND imdb = 'tt1111111'").get();
  assert.equal(visDb.visivel, 0);

  r = await api("tok-a", "GET", "/v1/resenhas?imdb=tt1111111");
  assert.equal(r.j.itens.length, 0);
  const porAmigo = await api("tok-a", "GET", "/v1/resenhas?amigo=nuvio:ccc");
  assert.equal(porAmigo.s, 200);
  assert.deepEqual(porAmigo.j.itens, []);

  // Mesmo se Carolina ligar alcance = 1 de novo, a resenha que virou visivel=0 segue oculta
  await api("tok-c", "POST", "/v1/alcance", { nivel: 1 });
  assert.equal((await api("tok-a", "GET", "/v1/resenhas?amigo=nuvio:ccc")).j.itens.length, 0);

  // Rate limit 60/h em POST /v1/resenha
  const tNow = Math.floor(Date.now() / 1000);
  const jan = Math.floor(tNow / 3600);
  sqlite.prepare("INSERT INTO limite (chave, janela, n, expira) VALUES (?, ?, 60, ?)")
    .run("res:nuvio:aaa", jan, (jan + 1) * 3600);
  const lim = await api("tok-a", "POST", "/v1/resenha", { imdb: "tt2222222", nota10: 9 });
  assert.equal(lim.s, 429);
});

test("rotaAmigo retorna conquistas + resenhas + gosto.generos e respeita privacidade", async (t) => {
  const { sqlite, api } = criarBanco(t);

  await api("tok-b", "POST", "/v1/conquista", {
    chave: "dir:525", nivel: 3, visivel: 1, nome: "Christopher Nolan", vistos: 6, total: 12,
  });
  await api("tok-b", "POST", "/v1/conquista", {
    chave: "dir:100", nivel: 1, visivel: 0, nome: "Secreta", vistos: 1, total: 10,
  });
  await api("tok-b", "POST", "/v1/resenha", {
    imdb: "tt15398776", midia: "movie", nota10: 10, tags: 3, texto: "Oppenheimer tenso!", spoiler: 1, visivel: 1,
  });
  await api("tok-b", "POST", "/v1/resenha", {
    imdb: "tt0816692", midia: "movie", nota10: 9, tags: 0, texto: "Oculta", spoiler: 0, visivel: 0,
  });

  // Eventos em comum + reacao para popular gosto + generos de titulo_meta
  await api("tok-a", "POST", "/v1/atividade", { ev: "reacao", imdb: "tt15398776", midia: "movie", reacao: 1 });
  await api("tok-b", "POST", "/v1/atividade", { ev: "reacao", imdb: "tt15398776", midia: "movie", reacao: 1 });
  await api("tok-a", "POST", "/v1/atividade", { ev: "fim", imdb: "tt15398776", midia: "movie", pct: 100 });
  await api("tok-b", "POST", "/v1/atividade", { ev: "fim", imdb: "tt15398776", midia: "movie", pct: 100 });
  await api("tok-a", "POST", "/v1/atividade", { ev: "fim", imdb: "tt0816692", midia: "movie", pct: 100 });
  await api("tok-b", "POST", "/v1/atividade", { ev: "fim", imdb: "tt0816692", midia: "movie", pct: 100 });

  sqlite.prepare(
    "INSERT INTO titulo_meta (imdb, ano, paises, idiomas, generos, atualizado) VALUES " +
    "('tt15398776', 2023, 'US,GB', 'en', 'Drama,Historia', 100)," +
    "('tt0816692', 2014, 'US', 'en', 'Ficcao,Drama', 100)"
  ).run();

  let amigo = await api("tok-a", "GET", "/v1/amigo?id=nuvio:bbb");
  assert.equal(amigo.s, 200);
  assert.equal(amigo.j.compartilha, 1);
  assert.equal(amigo.j.conquistas.length, 1);
  assert.equal(amigo.j.conquistas[0].chave, "dir:525");
  assert.equal(amigo.j.resenhas.length, 1);
  assert.equal(amigo.j.resenhas[0].imdb, "tt15398776");
  assert.equal(amigo.j.resenhas[0].spoiler, 1);
  assert.equal(amigo.j.resenhas[0].texto, "Oppenheimer tenso!");
  assert.equal(amigo.j.gosto.comum.filmes, 2);
  assert.deepEqual(amigo.j.gosto.generos, ["Drama", "Ficcao"]);

  // Gustavo desliga alcance -> compartilha=0 e tudo some
  await api("tok-b", "POST", "/v1/alcance", { nivel: 0 });
  amigo = await api("tok-a", "GET", "/v1/amigo?id=nuvio:bbb");
  assert.equal(amigo.s, 200);
  assert.equal(amigo.j.compartilha, 0);
  assert.equal(amigo.j.gosto, null);
  assert.equal(amigo.j.conquistas, undefined);
  assert.equal(amigo.j.resenhas, undefined);
});

test("compatibilidade pre-025 (sem resenha nem titulo_meta)", async (t) => {
  const { api } = criarBanco(t, true);

  assert.equal((await api("tok-b", "POST", "/v1/alcance", { nivel: 0 })).s, 200);
  await api("tok-b", "POST", "/v1/alcance", { nivel: 1 });
  const amigo = await api("tok-a", "GET", "/v1/amigo?id=nuvio:bbb");
  assert.equal(amigo.s, 200);
  assert.deepEqual(amigo.j.resenhas, []);
  assert.equal(amigo.j.gosto.generos, null);

  assert.equal((await api("tok-a", "GET", "/v1/resenhas?imdb=tt0133093")).s, 503);
  assert.equal((await api("tok-a", "POST", "/v1/resenha", { imdb: "tt0133093", nota10: 8 })).s, 503);
});
