import { filmesDosCreditos, ESSENCIAIS, classe, rotaCaca, conquistasDe } from "./src/conquista.js";
import worker from "./src/index.js";
import { createHash } from "node:crypto";
import { DatabaseSync } from "node:sqlite";
import { readFileSync } from "node:fs";
import assert from "node:assert/strict";

const c = { crew: [{id:1,title:"A",job:"Director",release_date:"2010-01-01",genre_ids:[18]},{id:1,title:"A",job:"Writer",release_date:"2010-01-01"},{id:2,title:"F",job:"Director",release_date:"2999-01-01"},{id:3,title:"T",job:"Director",release_date:"2005-01-01",genre_ids:[10770]}],
  cast: [{id:9,title:"Doc",character:"Himself",release_date:"2001-01-01"},{id:8,title:"X",character:"Bob",release_date:"2001-01-01"}] };
const d = filmesDosCreditos(c, "dir", 20261006);
assert.deepEqual(d.map(f=>f.tmdb), [3,1]); assert.equal(d[0].classe, 3);
assert.deepEqual(filmesDosCreditos(c,"ator",20261006).map(f=>f.tmdb),[8]);
// Musica e fotografia: so o cargo pedido, longas, os mais votados, em ordem de lancamento.
{
  const crew = [];
  for (let i = 1; i <= ESSENCIAIS + 5; i++)
    crew.push({id:i,title:`M${i}`,job:i%2?"Original Music Composer":"Music",release_date:`20${String(i).padStart(2,"0")}-01-01`,genre_ids:[18],vote_count:i*10});
  crew.push({id:90,title:"Doc",job:"Music",release_date:"2020-01-01",genre_ids:[99],vote_count:9999},
            {id:91,title:"Foto",job:"Director of Photography",release_date:"2019-01-01",genre_ids:[18],vote_count:1},
            {id:92,title:"Consultor",job:"Music Consultant",release_date:"2019-01-01",genre_ids:[18],vote_count:9999});
  const m = filmesDosCreditos({crew}, "mus", 20301231);
  assert.equal(m.length, ESSENCIAIS); assert.equal(m[0].tmdb, 6); assert.equal(m.at(-1).tmdb, ESSENCIAIS + 5);
  assert.deepEqual(filmesDosCreditos({crew}, "fot", 20301231).map(f=>f.tmdb), [91]);
  assert.deepEqual(filmesDosCreditos({crew:[{id:7,title:"b",job:"Music",release_date:"2001-01-01"},{id:5,title:"a",job:"Music",release_date:"2002-01-01"}]}, "mus", 20301231).map(f=>f.tmdb), [7,5]);
}
assert.equal(classe([99],0),1); assert.equal(classe([18],30),2);
// Import the actual entry point: duplicate imports must fail module loading.
assert.equal(typeof worker.fetch, "function");

function wrapDb(sqlite) {
  const stmt = (sql, values) => {
    const s = sqlite.prepare(sql);
    const isSelect = /^\s*(SELECT|WITH)\b/i.test(sql);
    return {
      first: async () => s.get(...values) ?? null,
      all: async () => ({ results: s.all(...values) }),
      run: async () => {
        const r = s.run(...values);
        return { meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } };
      },
      _exec() {
        if (isSelect) return { results: s.all(...values) };
        const r = s.run(...values);
        return { meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } };
      },
    };
  };
  return {
    prepare: (sql) => ({ ...stmt(sql, []), bind: (...v) => stmt(sql, v) }),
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
}

// 1. Banco minimo pre-011 / pre-025 (sem diario, contato, bloqueio, resenha, titulo_meta)
{
  const db = new DatabaseSync(":memory:");
  try {
    db.exec(readFileSync(new URL("migracao-013-conquista.sql", import.meta.url), "utf8"));
    db.exec("CREATE TABLE pessoa (id TEXT PRIMARY KEY, alcance INTEGER); INSERT INTO pessoa VALUES ('A', 1)");
    const env = { DB: wrapDb(db) };
    const h = { agora: () => 100, limpar: (s, n) => String(s || "").slice(0, n),
      json: (b) => Response.json(b), erro: (e, status) => Response.json({ erro: e }, { status }) };
    const body = { chave: "dir:42", nivel: 4, visivel: 1, nome: "Completed Hunt", vistos: 2, total: 2 };
    const post = (visivel) => rotaCaca("/v1/conquista", "POST", env, { id: "A" },
      { ...body, visivel }, new URL("https://worker.test/v1/conquista"), h);
    assert.equal((await post(1)).status, 200);
    assert.equal((await conquistasDe(env, "A")).length, 1);
    // Only me after completion: update server visibility without another unlock.
    assert.equal((await post(0)).status, 200);
    assert.equal(db.prepare("SELECT visivel FROM conquista").get().visivel, 0);
    assert.equal((await conquistasDe(env, "A")).length, 0);
    assert.equal(db.prepare("SELECT nivel, quando FROM conquista").get().nivel, 4);

    // GET /v1/conquistas em banco minimo pre-011/pre-025 nao falha
    const resMin = await rotaCaca("/v1/conquistas", "GET", env, { id: "A" }, {},
      new URL("https://worker.test/v1/conquistas"), h);
    assert.equal(resMin.status, 200);
    const jMin = await resMin.json();
    assert.equal(jMin.minhas.length, 1);
    assert.deepEqual(jMin.raridade, {});
    assert.deepEqual(jMin.amigosNaTrilha, {});
    assert.equal(jMin.mapa.ok, 0);
    assert.equal(jMin.mapa.decadas.length, 11);
    assert.deepEqual(jMin.mapa.decadas, new Array(11).fill(0));
    assert.equal(jMin.comunidade, 0);
  } finally {
    db.close();
  }
}

// 2. Worker completo: GET /v1/conquistas (raridade >= 10, amigosNaTrilha, privacidade, mapa, comunidade)
{
  const sqlite = new DatabaseSync(":memory:");
  try {
    const MIGRACOES = [
      "schema.sql", "migracao-001-avatar-nota.sql", "migracao-002-descobrivel.sql",
      "migracao-003-registro.sql", "migracao-004-triagem.sql", "migracao-005-amigos.sql",
      "migracao-006-social.sql", "migracao-007-resposta.sql", "migracao-008-identidade.sql",
      "migracao-009-enquete.sql", "migracao-011-diario.sql", "migracao-013-conquista.sql",
      "migracao-025-jornadas-social.sql",
    ];
    for (const m of MIGRACOES) {
      for (const cmd of readFileSync(new URL(m, import.meta.url), "utf8").split(/;\s*\n/)) {
        const sql = cmd.replace(/^\s*--.*$/gm, "").trim();
        if (!sql) continue;
        try { sqlite.exec(sql); } catch (e) { if (!/duplicate column/.test(String(e.message))) throw e; }
      }
    }
    const env = { DB: wrapDb(sqlite), SUPABASE_URL: "https://sb.test", SUPABASE_ANON_KEY: "anon", TRAKT_CLIENT_ID: "tc" };
    const sessao = (tok, id, nome) => sqlite.prepare(
      "INSERT INTO sessao (hash, id, nome, expira) VALUES (?, ?, ?, 9999999999)"
    ).run(createHash("sha256").update(`nuvio:${tok}`).digest("hex"), id, nome);
    const pessoa = (id, nome, alcance) => sqlite.prepare(
      "INSERT INTO pessoa (id, nome, codigo, avatar, criado, visto, alcance) VALUES (?, ?, ?, '', 100, 100, ?)"
    ).run(id, nome, id.slice(-6), alcance);
    const amigoMutuo = (a, b) => {
      sqlite.prepare("INSERT INTO contato (a, b, criado, via) VALUES (?, ?, 100, 'codigo')").run(a, b);
      sqlite.prepare("INSERT INTO contato (a, b, criado, via) VALUES (?, ?, 100, 'codigo')").run(b, a);
    };

    sessao("tok-a", "nuvio:aaa", "Henrique");
    pessoa("nuvio:aaa", "Henrique", 1);

    const api = async (tok, path, method = "GET", body) => {
      const r = await worker.fetch(new Request("https://w.test" + path, {
        method,
        headers: {
          authorization: `Bearer ${tok}`,
          "x-nuvio-auth": "nuvio",
          ...(body ? { "content-type": "application/json" } : {}),
        },
        body: body ? JSON.stringify(body) : undefined,
      }), env);
      return { s: r.status, j: await r.json() };
    };

    // #1473: inclui os sete vencedores honorarios, mesmo quando a lista crescer.
    const internacional = await api("tok-a", "/v1/trilha?id=oscar-filme-internacional");
    assert.equal(internacional.s, 200);
    const filmes = internacional.j.filmes;
    assert.ok(filmes.length >= 78);
    assert.equal(new Set(filmes.map(f => f.tmdb)).size, filmes.length);
    assert.equal(new Set(filmes.map(f => f.imdb)).size, filmes.length);
    for (const titulo of ["Shoeshine", "Monsieur Vincent", "Bicycle Thieves", "Rashomon",
                          "Forbidden Games", "Gate of Hell", "Samurai I: Musashi Miyamoto"]) {
      assert.ok(filmes.some(f => f.titulo === titulo), titulo);
    }
    const melhor = await api("tok-a", "/v1/trilha?id=oscar-melhor-filme");
    assert.equal(melhor.s, 200);
    assert.equal(melhor.j.filmes.find(f => f.tmdb === 13)?.titulo, "Forrest Gump");

    // Sem diario e < 10 perfis: raridade = {}, mapa.ok = 0
    await api("tok-a", "/v1/conquista", "POST", {
      chave: "trilha:oscar-melhor-filme", nivel: 2, visivel: 1, nome: "Oscar", vistos: 48, total: 96,
    });
    // Cria 8 amigos adicionais (total 9 perfis em conquista -> ainda < 10!)
    for (let i = 1; i <= 8; i++) {
      const id = `nuvio:u0${i}`;
      pessoa(id, `Amigo ${i}`, i === 7 ? 0 : 1); // u07 tem alcance=0
      sqlite.prepare(
        "INSERT INTO conquista (pessoa, chave, nivel, quando, visivel, nome, vistos, total) VALUES (?, ?, ?, ?, ?, 'Oscar', 10, 96)"
      ).run(id, "trilha:oscar-melhor-filme", (i % 5) + 1, 200 + i, i === 8 ? 0 : 1); // u08 tem visivel=0
      if (i <= 6) amigoMutuo("nuvio:aaa", id);
    }
    // u07 (alcance=0) e u08 (visivel=0) tambem sao mutuos, mas devem ficar ocultos
    amigoMutuo("nuvio:aaa", "nuvio:u07");
    amigoMutuo("nuvio:aaa", "nuvio:u08");
    // u06 eh bloqueado -> deve ficar oculto
    sqlite.prepare("INSERT INTO bloqueio (quem, alvo, criado) VALUES ('nuvio:aaa', 'nuvio:u06', 100)").run();

    let r = await api("tok-a", "/v1/conquistas?chaves=trilha:oscar-melhor-filme");
    assert.equal(r.s, 200);
    assert.equal(r.j.minhas.length, 1);
    assert.deepEqual(r.j.raridade, {}, "com 9 perfis nao inventa raridade");
    const trilhaAmigos = r.j.amigosNaTrilha["trilha:oscar-melhor-filme"];
    assert.equal(trilhaAmigos.length, 5, "exclui u06 bloqueado, u07 alcance=0 e u08 visivel=0");
    assert.ok(!trilhaAmigos.some((x) => ["nuvio:u06", "nuvio:u07", "nuvio:u08"].includes(x.id)));

    // 10o perfil entra -> raridade passa a ser calculada
    pessoa("nuvio:u09", "Amigo 9", 1);
    sqlite.prepare(
      "INSERT INTO conquista (pessoa, chave, nivel, quando, visivel, nome, vistos, total) VALUES ('nuvio:u09', 'dir:525', 3, 300, 1, 'Nolan', 6, 12)"
    ).run();
    // Mais 2 amigos mutuos em trilha:oscar para testar limite de 6 por chave
    pessoa("nuvio:u10", "Amigo 10", 1);
    amigoMutuo("nuvio:aaa", "nuvio:u10");
    sqlite.prepare(
      "INSERT INTO conquista (pessoa, chave, nivel, quando, visivel, nome, vistos, total) VALUES ('nuvio:u10', 'trilha:oscar-melhor-filme', 5, 310, 1, 'Oscar', 96, 96)"
    ).run();
    pessoa("nuvio:u11", "Amigo 11", 1);
    amigoMutuo("nuvio:aaa", "nuvio:u11");
    sqlite.prepare(
      "INSERT INTO conquista (pessoa, chave, nivel, quando, visivel, nome, vistos, total) VALUES ('nuvio:u11', 'trilha:oscar-melhor-filme', 4, 311, 1, 'Oscar', 96, 96)"
    ).run();
    // Contato unilateral (nao mutuo) nao aparece
    pessoa("nuvio:u12", "Unilateral", 1);
    sqlite.prepare("INSERT INTO contato (a, b, criado, via) VALUES ('nuvio:aaa', 'nuvio:u12', 100, 'codigo')").run();
    sqlite.prepare(
      "INSERT INTO conquista (pessoa, chave, nivel, quando, visivel, nome, vistos, total) VALUES ('nuvio:u12', 'dir:525', 2, 312, 1, 'Nolan', 3, 12)"
    ).run();

    // Agora ha 13 perfis distintos (nuvio:aaa + u01..u12), 11 com trilha:oscar-melhor-filme, 2 com dir:525
    r = await api("tok-a", "/v1/conquistas?chaves=trilha:oscar-melhor-filme,dir:525");
    assert.equal(r.s, 200);
    assert.equal(r.j.raridade["trilha:oscar-melhor-filme"], Math.round((11 * 1000) / 13));
    assert.equal(r.j.raridade["dir:525"], Math.round((2 * 1000) / 13));
    assert.equal(r.j.amigosNaTrilha["trilha:oscar-melhor-filme"].length, 6, "teto de 6 amigos por trilha");
    assert.equal(r.j.amigosNaTrilha["dir:525"], undefined, "contato unilateral nao aparece");

    // Diario sem metadados de ano/pais/idioma -> mapa.ok = 0
    sqlite.prepare(
      "INSERT INTO diario (pessoa, chave, quando, ano, titulo, atualizado) VALUES ('nuvio:aaa', 'tt0000001', 1000, 0, 'SemAno', 1000)"
    ).run();
    r = await api("tok-a", "/v1/conquistas");
    assert.equal(r.j.mapa.ok, 0);

    // Diario + titulo_meta preenchidos -> mapa.ok = 1 com 11 decadas, paises, idiomas e dedupe de episodios
    sqlite.prepare(
      "INSERT INTO diario (pessoa, chave, quando, ano, titulo, atualizado) VALUES " +
      "('nuvio:aaa', 'tt0018578', 1001, 1927, 'Wings', 1001)," +
      "('nuvio:aaa', 'tt0133093', 1002, 1999, 'Matrix', 1002)," +
      "('nuvio:aaa', 'tt15398776_s1e1', 1003, 0, 'Ep1', 1003)," +
      "('nuvio:aaa', 'tt15398776_s1e2', 1004, 0, 'Ep2', 1004)," +
      "('nuvio:aaa', 'tt9999999', 1005, 2005, 'Parcial', 1005)"
    ).run();
    sqlite.prepare("UPDATE diario SET flags = 256 WHERE pessoa = 'nuvio:aaa' AND chave = 'tt9999999'").run();
    sqlite.prepare(
      "INSERT INTO titulo_meta (imdb, ano, paises, idiomas, generos, atualizado) VALUES " +
      "('tt0018578', 1927, 'US', 'en', 'Drama', 100)," +
      "('tt0133093', 1999, 'US,AU', 'en', 'Ficcao', 100)," +
      "('tt15398776', 2023, 'US,GB', 'en,de', 'Drama', 100)"
    ).run();
    // Resenha visivel com spoiler = 1 aumenta `comunidade`
    sqlite.prepare(
      "INSERT INTO resenha (pessoa, imdb, midia, nota10, tags, texto, spoiler, visivel, criado, atualizado) " +
      "VALUES ('nuvio:aaa', 'tt0133093', 'movie', 10, 1, 'Incrivel', 1, 1, 100, 100)"
    ).run();

    r = await api("tok-a", "/v1/conquistas");
    assert.equal(r.s, 200);
    assert.equal(r.j.mapa.ok, 1);
    assert.equal(r.j.mapa.decadas.length, 11);
    assert.equal(r.j.mapa.decadas[0], 1, "1920s: Wings");
    assert.equal(r.j.mapa.decadas[7], 1, "1990s: Matrix");
    assert.equal(r.j.mapa.decadas[8], 0, "2000s: parcial ignorado");
    assert.equal(r.j.mapa.decadas[10], 1, "2020s: tt15398776 dedupado entre episodios");
    assert.deepEqual(r.j.mapa.paises, ["US", "AU", "GB"]);
    assert.deepEqual(r.j.mapa.idiomas, ["en", "de"]);
    assert.equal(r.j.comunidade, 1);

    // Pre-025 (sem titulo_meta / sem resenha): continua respondendo 200 usando diario.ano
    sqlite.exec("DROP TABLE titulo_meta; DROP TABLE resenha;");
    r = await api("tok-a", "/v1/conquistas");
    assert.equal(r.s, 200);
    assert.equal(r.j.mapa.ok, 1);
    assert.equal(r.j.mapa.decadas[0], 1);
    assert.equal(r.j.mapa.decadas[7], 1);
    assert.equal(r.j.comunidade, 0);
  } finally {
    sqlite.close();
  }
}

console.log("conquista.js: parser, Worker load, GET /v1/conquistas and server privacy ok");
