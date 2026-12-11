// Teste dedicado de privacidade e restricoes do endpoint /v1/farol/assistente (Onda 3).
//   node servidor/recomendacoes/teste-farol-assistente-restricoes.mjs
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import { limitar } from "./src/amigos.js";
import {
  rotaFarolAssistente,
  validarPedidoAssistente,
} from "./src/farol-assistente.js";

const MIGRACOES = [
  "schema.sql",
  "migracao-003-registro.sql",
  "migracao-005-amigos.sql",
  "migracao-008-identidade.sql",
  "migracao-010-juntos.sql",
  "migracao-011-diario.sql",
  "migracao-018-farol.sql",
  "migracao-019-farol-janela.sql",
];

function criarBanco(t) {
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => sqlite.close());
  for (const m of MIGRACOES) {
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
      run: async () => {
        const r = st.run(...valores);
        return { meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } };
      },
      _exec: () => st.run(...valores),
    };
  };
  const DB = {
    prepare(sql) { const base = stmt(sql, []); return { ...base, bind: (...v) => stmt(sql, v) }; },
    async batch(lista) {
      sqlite.exec("BEGIN");
      try { for (const s of lista) s._exec(); sqlite.exec("COMMIT"); }
      catch (e) { sqlite.exec("ROLLBACK"); throw e; }
      return [];
    },
  };
  sqlite.prepare("INSERT INTO sessao (hash, id, nome, expira) VALUES (?, ?, ?, 9999999999)")
    .run(createHash("sha256").update("nuvio:tok-restr").digest("hex"), "nuvio:conta-restr", "");
  return { sqlite, DB };
}

function helpers(agoraRef) {
  const CORS = { "access-control-allow-origin": "*" };
  return {
    json: (d, s = 200) => new Response(JSON.stringify(d), { status: s, headers: { "content-type": "application/json", ...CORS } }),
    erro: (m, s) => new Response(JSON.stringify({ erro: m }), { status: s, headers: { "content-type": "application/json", ...CORS } }),
    agora: () => agoraRef.t,
    limparTexto: (s) => String(s || ""),
    limpar: (s, n) => String(s || "").slice(0, n),
  };
}

test("compatibilidade legada, limites exatos, campo aninhado e __proto__", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const quem = { id: "nuvio:conta-restr:1" };
  const env = { DB, FAROL_SAL: "sal-restr" };

  // Pedido legado Onda 2 sem restricoes/sofa segue aceito.
  const leg = validarPedidoAssistente({ frase: "filmes curtos", idioma: "pt-BR" });
  assert.equal(leg.ok, true);
  assert.equal(leg.pedido.sofa, false);
  assert.equal(leg.pedido.restricoes, null);

  // Limites aceitos exatamente nos extremos e 0 (desligado).
  for (const mins of [0, 15, 300]) {
    assert.equal(validarPedidoAssistente({ frase: "ok", restricoes: { max_minutos: mins } }).ok, true);
  }
  for (const temps of [0, 1, 20]) {
    assert.equal(validarPedidoAssistente({ frase: "ok", restricoes: { max_temporadas: temps } }).ok, true);
  }

  // Fronteiras invalidas, tipos incorretos, campos desconhecidos e prototipos.
  const invalidos = [
    { frase: "ok", extra_raiz: true },
    { frase: "ok", restricoes: { max_minutos: 14 } },
    { frase: "ok", restricoes: { max_minutos: 301 } },
    { frase: "ok", restricoes: { max_minutos: 90.5 } },
    { frase: "ok", restricoes: { max_temporadas: -1 } },
    { frase: "ok", restricoes: { max_temporadas: 21 } },
    { frase: "ok", restricoes: { tipo: "documentario" } },
    { frase: "ok", restricoes: { audio: "legendado" } },
    { frase: "ok", restricoes: { campo_desconhecido: { aninhado: 1 } } },
    { frase: "ok", restricoes: { excluir_generos: new Array(15).fill("drama") } },
    JSON.parse('{"frase":"ok","titulo_atual":{"titulo":"X","__proto__":{"poll":1}}}'),
    JSON.parse('{"frase":"ok","__proto__":{"poll":1}}'),
    JSON.parse('{"frase":"ok","restricoes":{"__proto__":{}}}'),
    JSON.parse('{"frase":"ok","restricoes":{"constructor":"x"}}'),
    JSON.parse('{"frase":"ok","restricoes":{"prototype":1}}'),
  ];
  for (const inv of invalidos) {
    assert.equal(validarPedidoAssistente(inv).ok, false);
    const resp = await rotaFarolAssistente(env, quem, inv, h, limitar);
    assert.equal(resp.status, 400);
  }
});

test("consentimento, infantil, privado, sofa e ausencia de PII na carga capturada", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796001000 });
  const quem = { id: "nuvio:conta-restr:1" };
  const piiSentinels = [
    "SENTINELA_PERFIL_JOAO",
    "SENTINELA_HIST_TT999",
    "SENTINELA_LISTA_SECRETA",
    "https://secret.example/token=abc",
  ];
  const env = {
    DB,
    FAROL_SAL: "sal-restr",
    TMDB_KEY: "tmdb-restr-key",
    FAROL_LLM_PROVEDOR: "anthropic",
    FAROL_LLM_KEY: "claude-restr-key",
  };

  const capturas = [];
  const fetchSpy = async (url, init = {}) => {
    capturas.push({ url: String(url), headers: init.headers || {}, body: String(init.body || "") });
    if (String(url).includes("/search/multi")) {
      return Response.json({
        results: [
          { id: 501, media_type: "movie", title: "Filme Livre", adult: false, genre_ids: [35], release_date: "2020-01-01", vote_average: 7.4 },
          { id: 502, media_type: "movie", title: "Terror Proibido", adult: false, genre_ids: [27], release_date: "2021-01-01", vote_average: 7.2 },
          { id: 503, media_type: "movie", title: "Adulto Marcado", adult: true, genre_ids: [35], release_date: "2021-01-01", vote_average: 7.9 },
        ],
      });
    }
    if (String(url).includes("/external_ids")) return Response.json({ imdb_id: "tt5010501" });
    return new Response("not found", { status: 404 });
  };

  for (const flags of [
    {},
    { consentiu: false },
    { infantil: true },
    { privado: true },
    { sofa: true },
  ]) {
    capturas.length = 0;
    const r = await rotaFarolAssistente(env, quem, {
      frase: "sugere comedia leve",
      generos: [piiSentinels[0], "https://evil.example/leak"],
      historico: [piiSentinels[1]],
      listas: [piiSentinels[2]],
      ...flags,
    }, h, limitar, fetchSpy);
    assert.equal(r.status, 200);
    const body = await r.json();
    assert.equal(body.origem, "local");
    for (const c of capturas) {
      assert.equal(c.url.includes("anthropic.com"), false, "nao chama LLM fora das condicoes permitidas");
      const blob = `${c.url}\n${JSON.stringify(c.headers)}\n${c.body}`;
      for (const s of piiSentinels) {
        assert.equal(blob.includes(s), false, `sentinela PII vazou na captura: ${s}`);
      }
    }
  }
});

test("filtragem pos-enriquecimento TMDB respeita max_temporadas, tipo e excluir_generos", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796002000 });
  const quem = { id: "nuvio:conta-restr:1" };
  const env = {
    DB,
    FAROL_SAL: "sal-restr",
    TMDB_KEY: "tmdb-restr-key",
    FAROL_LLM_PROVEDOR: "gemini",
    FAROL_LLM_KEY: "gem-restr-key",
  };

  const fetchMock = async (url) => {
    const u = String(url);
    if (u.includes("generativelanguage.googleapis.com")) {
      return Response.json({
        candidates: [{
          content: {
            parts: [{
              text: JSON.stringify({
                intencao: "buscar",
                titulo: "Series curtas",
                subtitulo: "Ate 3 temporadas",
                blocos: [{
                  tipo: "titulos",
                  titulo: "Series curtas",
                  motivo: "Sem terror nem drama longo",
                  consultas: ["Series curtas"],
                }],
              }),
            }],
          },
        }],
      });
    }
    if (u.includes("/search/multi")) {
      return Response.json({
        results: [
          { id: 201, media_type: "movie", title: "Filme Errado", genre_ids: [35], release_date: "2020-01-01", vote_average: 8.0 },
          { id: 202, media_type: "tv", name: "Serie Longa 8T", genre_ids: [35], number_of_seasons: 8, first_air_date: "2015-01-01", vote_average: 8.5 },
          { id: 203, media_type: "tv", name: "Serie Terror 2T", genre_ids: [27], number_of_seasons: 2, first_air_date: "2022-01-01", vote_average: 7.5 },
          { id: 204, media_type: "tv", name: "Anime JP 2T", genre_ids: [16], original_language: "ja", origin_country: ["JP"], number_of_seasons: 2, first_air_date: "2021-01-01", vote_average: 8.8 },
          { id: 205, media_type: "tv", name: "Serie Curta Comedia", genre_ids: [35, 16], original_language: "en", origin_country: ["US"], number_of_seasons: 3, first_air_date: "2023-02-02", vote_average: 8.4 },
        ],
      });
    }
    if (u.includes("/tv/205/external_ids")) return Response.json({ imdb_id: "tt2050205" });
    return new Response("not found", { status: 404 });
  };

  const resp = await rotaFarolAssistente(env, quem, {
    frase: "series curtas de comedia",
    consentiu: 1,
    restricoes: {
      tipo: "serie",
      sem_terror: true,
      sem_anime: true,
      max_temporadas: 3,
      excluir_generos: ["terror", "anime"],
    },
  }, h, limitar, fetchMock);
  assert.equal(resp.status, 200);
  const body = await resp.json();
  assert.equal(body.origem, "llm");
  assert.equal(body.blocos[0].itens.length, 1);
  assert.equal(body.blocos[0].itens[0].imdb, "tt2050205");
  assert.equal(body.blocos[0].itens[0].titulo, "Serie Curta Comedia");
});
