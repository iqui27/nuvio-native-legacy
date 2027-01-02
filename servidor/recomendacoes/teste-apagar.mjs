// POST /v1/pessoa/apagar contra o WORKER INTEIRO, com TODAS as migracoes num
// SQLite em memoria e sem rede. Node 22+:
//   node --test servidor/recomendacoes/teste-apagar.mjs
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync, readdirSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import worker from "./src/index.js";

const MIGRACOES = ["schema.sql", ...readdirSync(new URL(".", import.meta.url)).filter((f) => /^migracao-.*\.sql$/.test(f)).sort()];

function cenario(t) {
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => sqlite.close());
  for (const m of MIGRACOES)
    for (const cmd of readFileSync(new URL(m, import.meta.url), "utf8").split(/;\s*\n/)) {
      const c = cmd.replace(/^\s*--.*$/gm, "").trim();
      if (!c) continue;
      try { sqlite.exec(c); } catch (e) { if (!/duplicate column|incomplete input|syntax error/.test(e.message)) throw e; }
    }
  const stmt = (sql, v) => ({
    first: async () => sqlite.prepare(sql).get(...v) ?? null,
    all: async () => ({ results: sqlite.prepare(sql).all(...v) }),
    run: async () => { const r = sqlite.prepare(sql).run(...v); return { meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } }; },
    _exec: () => sqlite.prepare(sql).run(...v),
  });
  const DB = {
    prepare: (sql) => ({ ...stmt(sql, []), bind: (...v) => stmt(sql, v) }),
    async batch(l) { sqlite.exec("BEGIN"); try { for (const s of l) s._exec(); sqlite.exec("COMMIT"); } catch (e) { sqlite.exec("ROLLBACK"); throw e; } return []; },
  };
  for (const [via, tok, id] of [["nuvio", "tok-a", "nuvio:aaa"], ["nuvio", "tok-b", "nuvio:bbb"], ["trakt", "tt-p", "trakt:pedro"]])
    sqlite.prepare("INSERT INTO sessao (hash, id, nome, expira) VALUES (?, ?, '', 9999999999)")
      .run(createHash("sha256").update(`${via}:${tok}`).digest("hex"), id);
  const env = { DB, SUPABASE_URL: "https://sb.test", SUPABASE_ANON_KEY: "x", TRAKT_CLIENT_ID: "tc" };
  const api = async (via, tok, metodo, rota, corpo, perfil) => {
    const headers = { authorization: `Bearer ${tok}`, "x-nuvio-auth": via };
    if (perfil) headers["x-nuvio-perfil"] = String(perfil);
    const r = await worker.fetch(new Request("https://w.test" + rota,
      { method: metodo, headers, body: metodo === "POST" ? JSON.stringify(corpo ?? {}) : undefined }), env);
    const txt = await r.text();
    try { return { status: r.status, body: JSON.parse(txt) }; } catch { return { status: r.status, body: txt }; }
  };
  return { sqlite, api };
}

const C = "nuvio:aaa:3", IRMAO = "nuvio:aaa:2", AMIGO = "nuvio:bbb";

// Preenche TODA tabela que guarda id de pessoa: linhas de C, e as mesmas do irmao.
function semear(sqlite) {
  const colunas = { contato: ["a", "b"], pedido: ["de", "para"], bloqueio: ["quem", "alvo"], rec: ["de", "para"] };
  const usadas = [];
  for (const { name } of sqlite.prepare("SELECT name FROM sqlite_master WHERE type = 'table' AND name NOT LIKE 'sqlite_%'").all()) {
    if (/^(ia_|trava|sessao|registro|filmografia|companion|sala$|grupo|enquete$|farol|fusao|identidade)/.test(name)) continue;
    const info = sqlite.prepare(`PRAGMA table_info(${name})`).all();
    const dono = colunas[name] || info.filter((c) => ["pessoa", "dono", "para"].includes(c.name)).map((c) => c.name).slice(0, 1);
    if (!dono.length) continue;
    usadas.push([name, dono[0]]);
    for (const eu of [C, IRMAO]) {
      const linha = {};
      for (const c of info) {
        if (c.pk && c.type === "INTEGER" && c.name === "id") continue;
        linha[c.name] = c.type === "INTEGER" ? 1 : c.name === "imdb" ? "tt1" : `${name}-${eu}`;
      }
      linha[dono[0]] = eu; if (dono[1]) linha[dono[1]] = AMIGO;
      if (name === "pedido") linha.estado = 0;
      const k = Object.keys(linha);
      sqlite.prepare(`INSERT OR REPLACE INTO ${name} (${k}) VALUES (${k.map(() => "?")})`).run(...k.map((x) => linha[x]));
    }
  }
  return usadas;
}

test("apaga tudo do perfil removido e nada do irmao", async (t) => {
  const { sqlite, api } = cenario(t);
  for (const p of [2, 3]) await api("nuvio", "tok-a", "POST", "/v1/eu", { nome: "P" + p }, p);
  await api("nuvio", "tok-b", "POST", "/v1/eu", { nome: "Bruno" });
  const codigo = sqlite.prepare("SELECT codigo FROM pessoa WHERE id = ?").get(C).codigo;
  const tabelas = semear(sqlite);
  assert.ok(tabelas.length >= 18, "o semeador cobre as tabelas de pessoa: " + tabelas.map((x) => x[0]));
  sqlite.prepare("INSERT INTO identidade (provedor, sujeito, pessoa, metodo, verificado, visivel, nome, criado, verificado_em) VALUES ('trakt','clara',?,'t',1,1,'',1,1)").run(C);
  sqlite.prepare("INSERT INTO fusao (de, para, criado) VALUES ('trakt:clara', ?, 1)").run(C);
  sqlite.prepare("INSERT INTO bloqueio (quem, alvo, criado) VALUES (?, ?, 1)").run(AMIGO, C);
  for (const [cel, dono, escopo] of [["c3", "3", "perfil"], ["c2", "2", "perfil"], ["casa", "3", "casa"]])
    sqlite.prepare("INSERT INTO companion_dispositivo (tv_id, cel_id, conta, nome, escopo, perfil_dono, segredo_hash, estado, criado, visto_em) VALUES ('tv', ?, 'nuvio:aaa', 'x', ?, ?, 'h', 'ativo', 1, 1)").run(cel, escopo, dono);
  sqlite.exec("INSERT INTO companion_dispositivo (tv_id, cel_id, conta, nome, escopo, perfil_dono, segredo_hash, criado, visto_em) VALUES ('tv', 'pend', 'nuvio:aaa', 'x', 'casa', '3', 'h', 1, 1)");
  sqlite.exec("INSERT INTO companion_codigo (codigo, tv_id, conta, nome_tv, perfil_dono, expira, criado) VALUES ('123456','tv','nuvio:aaa','sala','3',300,1),('654321','tv2','nuvio:aaa','sala','2',300,1)");
  sqlite.exec("INSERT INTO companion_tv (tv_id, conta, nome_tv, perfil_principal, criado, atualizado) VALUES " +
    "('tv','nuvio:aaa','sala',3,1,1),('tv2','nuvio:aaa','sala',2,1,1),('tv3','nuvio:bbb','sala',3,1,1)");

  const r = await api("nuvio", "tok-a", "POST", "/v1/pessoa/apagar", {}, 3);
  assert.deepEqual([r.status, r.body.ok, r.body.perfil], [200, 1, 3]);

  for (const [tab, col] of tabelas) {
    assert.equal(sqlite.prepare(`SELECT COUNT(*) n FROM ${tab} WHERE ${col} = ?`).get(C).n, 0, tab + " ainda tem o removido");
    assert.equal(sqlite.prepare(`SELECT COUNT(*) n FROM ${tab} WHERE ${col} = ?`).get(IRMAO).n, 1, tab + " perdeu o irmao");
  }
  assert.equal(sqlite.prepare("SELECT COUNT(*) n FROM identidade").get().n, 0);
  assert.equal(sqlite.prepare("SELECT COUNT(*) n FROM fusao").get().n, 0);
  assert.equal(sqlite.prepare("SELECT COUNT(*) n FROM bloqueio WHERE quem = ? AND alvo = ?").get(AMIGO, C).n, 1, "bloqueio de outra pessoa fica");
  assert.deepEqual(sqlite.prepare("SELECT cel_id FROM companion_dispositivo WHERE revogado = 0 ORDER BY 1").all().map((x) => x.cel_id), ["c2", "casa"]);
  assert.equal(sqlite.prepare("SELECT perfil_dono FROM companion_dispositivo WHERE cel_id='casa'").get().perfil_dono, "0");
  assert.deepEqual(sqlite.prepare("SELECT codigo FROM companion_codigo").all().map((x) => x.codigo), ["654321"]);
  assert.deepEqual(sqlite.prepare("SELECT perfil_principal FROM companion_tv ORDER BY tv_id").all().map((x) => x.perfil_principal), [null, 2, 3]);

  // O perfil novo na mesma vaga nasce vazio e com outro codigo.
  await api("nuvio", "tok-a", "POST", "/v1/eu", { nome: "Nina" }, 3);
  const nova = sqlite.prepare("SELECT nome, codigo, alcance, descobrivel FROM pessoa WHERE id = ?").get(C);
  assert.equal(nova.nome, "Nina"); assert.notEqual(nova.codigo, codigo);
  assert.equal(nova.descobrivel, 0);
  assert.deepEqual((await api("nuvio", "tok-a", "GET", "/v1/contatos", null, 3)).body.contatos, []);
  // O mesmo pedido continua compativel antes da migracao 030.
  sqlite.exec("ALTER TABLE companion_tv DROP COLUMN perfil_principal");
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/pessoa/apagar", {}, 4)).status, 200);
});

test("principal, Trakt e sem login nunca apagam", async (t) => {
  const { sqlite, api } = cenario(t);
  await api("nuvio", "tok-a", "POST", "/v1/eu", { nome: "Ana" });
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/pessoa/apagar", {})).status, 400);
  assert.equal((await api("trakt", "tt-p", "POST", "/v1/pessoa/apagar", {}, 3)).status, 400);
  const falso = globalThis.fetch; globalThis.fetch = async () => new Response("", { status: 401 });
  try { assert.equal((await api("nuvio", "nao-existe", "POST", "/v1/pessoa/apagar", {}, 3)).status, 401); }
  finally { globalThis.fetch = falso; }
  assert.equal((await api("nuvio", "tok-a", "GET", "/v1/pessoa/apagar", null, 3)).status, 405);
  assert.equal(sqlite.prepare("SELECT COUNT(*) n FROM pessoa WHERE id = 'nuvio:aaa'").get().n, 1);
});

test("trava: com dois acaba, com tres continua com outro dono e avisa as TVs", async (t) => {
  const { sqlite, api } = cenario(t);
  for (const p of [0, 2, 3]) await api("nuvio", "tok-a", "POST", "/v1/eu", { nome: "P" + p }, p || undefined);
  const nova = async (serie, membros) => (await api("nuvio", "tok-a", "POST", "/v1/trava", { serie, modo: 1, membros }, 3)).body.trava.id;
  const par = await nova("tt1", [IRMAO]), trio = await nova("tt2", [IRMAO, "nuvio:aaa"]);
  const rev = (p) => sqlite.prepare("SELECT rev FROM trava_rev WHERE pessoa = ?").get(p)?.rev || 0;
  const antes = rev(IRMAO);
  assert.equal((await api("nuvio", "tok-a", "POST", "/v1/pessoa/apagar", {}, 3)).status, 200);
  assert.equal(sqlite.prepare("SELECT COUNT(*) n FROM trava WHERE id = ?").get(par).n, 0);
  assert.equal(sqlite.prepare("SELECT COUNT(*) n FROM trava_membro WHERE trava = ?").get(par).n, 0);
  const tr = sqlite.prepare("SELECT criador FROM trava WHERE id = ?").get(trio);
  assert.ok(tr && tr.criador !== C && tr.criador);
  assert.equal(sqlite.prepare("SELECT COUNT(*) n FROM trava_membro WHERE trava = ?").get(trio).n, 2);
  assert.ok(rev(IRMAO) > antes);
});
