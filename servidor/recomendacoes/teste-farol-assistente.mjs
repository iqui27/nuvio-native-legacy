// Teste dirigido do endpoint POST /v1/farol/assistente (Onda 2 Nuvio Sense).
//   node servidor/recomendacoes/teste-farol-assistente.mjs
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import worker from "./src/index.js";
import { limitar } from "./src/amigos.js";
import {
  FAROL_ASSISTENTE_DIA,
  FAROL_ASSISTENTE_FRASE_MAX,
  responderLocalAssistente,
  rotaFarolAssistente,
  validarPedidoAssistente,
  validarRespostaAssistente,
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
    .run(createHash("sha256").update("nuvio:tok-assist-a").digest("hex"), "nuvio:conta-assist-a", "");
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

test("validacao de privacidade e rejeicao de entradas invalidas", () => {
  assert.equal(validarPedidoAssistente(null).ok, false);
  assert.equal(validarPedidoAssistente({ frase: "" }).ok, false);
  assert.equal(validarPedidoAssistente({ frase: "http://evil.com" }).ok, false);
  assert.equal(validarPedidoAssistente({ frase: "a".repeat(FAROL_ASSISTENTE_FRASE_MAX + 1) }).ok, false);
  assert.equal(validarPedidoAssistente({ frase: "ola", extra: 1 }).ok, false);

  const pPriv = validarPedidoAssistente({
    frase: "cria uma lista",
    privado: 1,
    generos: ["terror"],
    historico: ["tt0111161"],
    listas: ["Minha Lista"],
  });
  assert.equal(pPriv.ok, true);
  assert.deepEqual(pPriv.pedido.generos, []);
  assert.deepEqual(pPriv.pedido.historico, []);
  assert.deepEqual(pPriv.pedido.listas, []);

  const semConsentimento = validarPedidoAssistente({
    frase: "sugere filmes", historico: ["tt0111161"], generos: ["terror"], listas: ["Minha lista"],
    titulo_atual: { titulo: "Filme privado" },
  });
  assert.equal(semConsentimento.pedido.consentiu, false);
  assert.deepEqual(semConsentimento.pedido.historico, []);
  assert.deepEqual(semConsentimento.pedido.generos, []);
  assert.deepEqual(semConsentimento.pedido.listas, []);
  assert.equal(semConsentimento.pedido.tituloAtual, null);

  const pKids = validarPedidoAssistente({
    frase: "ajuste",
    consentiu: 1,
    generos: ["ficcao"],
  }, true);
  assert.equal(pKids.ok, true);
  assert.equal(pKids.pedido.infantil, true);
  assert.deepEqual(pKids.pedido.generos, []);
  assert.equal(validarRespostaAssistente({
    intencao: "mudar_ajuste",
    titulo: "X",
    blocos: [{ tipo: "acao", subtipo: "ajuste", nome: "DV" }],
  }, true).ok, false);
});

test("todas intencoes via LLM mockado e enriquecimento TMDB", async (t) => {
  const { DB } = criarBanco(t);
  const env = {
    DB,
    FAROL_SAL: "sal-assist-teste",
    TMDB_KEY: "tmdb-fake",
    FAROL_LLM_PROVEDOR: "openai",
    FAROL_LLM_KEY: "llm-fake",
  };
  const h = helpers({ t: 1795000000 });
  const quem = { id: "nuvio:conta-assist-a:1" };

  const cenarios = [
    { frase: "como funciona o vai tocar?", intencao: "responder_nuvio", bloco: { tipo: "texto", titulo: "Vai Tocar", corpo: "Ponto verde indica cache.", tags: ["Vai Tocar"] } },
    { frase: "fale sobre Inception", intencao: "responder_titulo", bloco: { tipo: "ficha", consulta: "Inception", titulo: "Inception", ano: 2010, kind: "movie", sinopse: "Sonhos." } },
    { frase: "filmes curtos de ficcao", intencao: "buscar", bloco: { tipo: "titulos", titulo: "Curto", motivo: "Ficcao", consultas: ["Arrival"] } },
    { frase: "comparar Duna e Blade Runner", intencao: "comparar", bloco: { tipo: "comparar", titulo: "Comparacao", veredito: "Duna tem ritmo epico.", consultas: ["Dune", "Blade Runner 2049"] } },
    { frase: "cria uma lista Terror 80", intencao: "criar_lista", bloco: { tipo: "acao", subtipo: "lista", nome: "Terror 80", consultas: ["Aliens"] } },
    { frase: "cria um lembrete assistir Duna as 21h", intencao: "criar_lembrete", bloco: { tipo: "acao", subtipo: "lembrete", nome: "Assistir Duna", assunto: "Duna", horario: "21h" } },
    { frase: "cria uma fileira de acao na home", intencao: "criar_fileira", bloco: { tipo: "acao", subtipo: "fileira", nome: "Acao na Home", consultas: ["John Wick"] } },
    { frase: "desliga o dolby vision", intencao: "mudar_ajuste", bloco: { tipo: "acao", subtipo: "ajuste", nome: "Dolby Vision", chave_ajuste: "dolbyVision", valor: "desligar" } },
    { frase: "video nao abre", intencao: "diagnosticar", bloco: { tipo: "acao", subtipo: "diagnostico", nome: "Diagnosticar" } },
  ];

  for (const c of cenarios) {
    const fetchMock = async (url) => {
      const u = String(url);
      if (u.includes("openai.com")) {
        return Response.json({
          choices: [{
            message: {
              content: JSON.stringify({
                intencao: c.intencao,
                titulo: c.bloco.titulo || c.bloco.nome || "Sense",
                subtitulo: "Ok",
                blocos: [c.bloco],
                sugestoes: ["Outro pedido"],
              }),
            },
          }],
        });
      }
      if (u.includes("/search/multi")) {
        return Response.json({
          results: [{ id: 27205, media_type: "movie", title: "Inception", release_date: "2010-07-16", vote_average: 8.4, poster_path: "/x.jpg", genre_ids: [878] }],
        });
      }
      if (u.includes("/external_ids")) return Response.json({ imdb_id: "tt1375666" });
      return new Response("not found", { status: 404 });
    };

    const r = await rotaFarolAssistente(env, quem, { frase: c.frase, consentiu: true }, h, limitar, fetchMock);
    assert.equal(r.status, 200);
    const body = await r.json();
    assert.equal(body.ok, 1);
    assert.equal(body.origem, "llm");
    assert.equal(body.intencao, c.intencao);
    assert.equal(body.blocos[0].tipo, c.bloco.tipo);
    if (c.bloco.consultas) assert.equal(body.blocos[0].itens[0].imdb, "tt1375666");
  }
});

test("fallback de ajustes respeita o verbo, o destino e o idioma", () => {
  const relogio = responderLocalAssistente({ frase: "ligar o relógio", idioma: "pt-BR" });
  assert.ok(!relogio.blocos.some((b) => b.chave_ajuste === "dolbyVision"));
  const desconhecido = responderLocalAssistente({ frase: "ligar o brilho", idioma: "pt-BR" });
  assert.ok(!desconhecido.blocos.some((b) => b.subtipo === "ajuste"));
  const dv = responderLocalAssistente({ frase: "desligar Dolby Vision", idioma: "en-US" });
  assert.equal(dv.blocos[0].chave_ajuste, "dolbyVision");
  assert.equal(dv.blocos[0].valor, "desligar");
  assert.equal(dv.titulo, "Settings");
});

test("fallback de ajustes usa traduções regionais e os aliases da r2", () => {
  for (const [idioma, titulo, subtitulo] of [
    ["de-DE", "Einstellungen", "Einstellungen öffnen"],
    ["fr-CA", "Réglages", "Ouvrir les réglages"],
    ["ja", "設定", "設定を開く"],
    ["zh-TW", "設定", "開啟設定"],
    ["zh-Hant", "設定", "開啟設定"],
    ["pt-PT", "Definições", "Abrir as definições"],
    ["nb-NO", "Innstillinger", "Åpne innstillinger"],
  ]) {
    const resposta = responderLocalAssistente({ frase: "Disable Dolby Vision", idioma });
    assert.deepEqual([resposta.titulo, resposta.subtitulo], [titulo, subtitulo], idioma);
  }
});

test("fallback: a chave de ajuda precisa comecar uma palavra", () => {
  for (const frase of ["quero um filme de terror", "someone like you", "um filme classico"]) {
    assert.equal(responderLocalAssistente({ frase, idioma: "pt-BR" }).intencao, "buscar", frase);
  }
  assert.equal(responderLocalAssistente({ frase: "como funciona o Vai Tocar?", idioma: "pt-BR" }).intencao, "responder_nuvio");
});

test("fallback da Central de Controle localiza título, bloco, subtítulo e sugestões", () => {
  const central = responderLocalAssistente({ frase: "Control Center", idioma: "en" });
  assert.equal(central.intencao, "abrir_central");
  assert.equal(central.titulo, "Control Center");
  assert.equal(central.subtitulo, "Quick playback and display shortcuts.");
  assert.equal(central.blocos[0].nome, "Control Center");
  assert.deepEqual(central.sugestoes, ["Disable Dolby Vision", "How does Ready to Play work?"]);
});

test("fallback localiza todas as intenções e usa inglês para outros idiomas", () => {
  const casos = [
    ["Cria uma lista de ação", "criar_lista", 'List "ação"', 'Lista "ação"'],
    ["Lembrete às 21h", "criar_lembrete", "Reminder scheduled", "Recordatorio programado"],
    ["Fileira de comédia", "criar_fileira", 'Row "comédia"', 'Fila "comédia"'],
    ["Tela preta", "diagnosticar", "Sense diagnostics", "Diagnóstico de Sense"],
    ["Como funciona o Vai Tocar?", "responder_nuvio", "Ready to Play and source quality", "Listo para reproducir y calidad de las fuentes"],
    ["Fale sobre Duna", "responder_titulo", "Duna", "Duna"],
    ["Filmes curtos", "buscar", "Sense picks", "Selección de Sense"],
    ["Desligar Dolby Vision", "mudar_ajuste", "Settings", "Ajustes"],
  ];
  for (const [frase, intencao, en, es] of casos) {
    const ingles = responderLocalAssistente({ frase, idioma: "xx-XX" });
    const espanhol = responderLocalAssistente({ frase, idioma: "es-MX" });
    assert.equal(ingles.intencao, intencao);
    assert.equal(espanhol.intencao, intencao);
    assert.equal(ingles.titulo, en);
    assert.equal(espanhol.titulo, es);
    assert.notEqual(ingles.subtitulo, espanhol.subtitulo);
    if (intencao !== "mudar_ajuste") {
      if (intencao !== "criar_lembrete") assert.notDeepEqual(ingles.blocos, espanhol.blocos);
      assert.notDeepEqual(ingles.sugestoes, espanhol.sugestoes);
    }
  }
});

test("queda local deterministica em JSON invalido do LLM e cota 429", async (t) => {
  const { DB } = criarBanco(t);
  const env = { DB, FAROL_SAL: "sal-assist-teste", FAROL_LLM_KEY: "llm-fake" };
  const h = helpers({ t: 1795000100 });
  const quem = { id: "nuvio:conta-assist-a:1" };

  const fetchQuebrado = async () => Response.json({ choices: [{ message: { content: "{invalido" } }] });
  const r1 = await rotaFarolAssistente(env, quem, { frase: "cria uma lista SciFi", consentiu: true }, h, limitar, fetchQuebrado);
  assert.equal(r1.status, 200);
  const b1 = await r1.json();
  assert.equal(b1.origem, "local");
  assert.equal(b1.llm_status, 422);
  assert.equal(b1.intencao, "criar_lista");

  const localQa = responderLocalAssistente({ frase: "como funciona o vai tocar?", idioma: "pt-BR" });
  assert.equal(localQa.intencao, "responder_nuvio");
  assert.equal(localQa.blocos[0].tipo, "texto");

  // Esgota as cotas restantes e confirma 429.
  for (let i = 1; i < FAROL_ASSISTENTE_DIA; i++) {
    const r = await rotaFarolAssistente(env, quem, { frase: "oi" }, h, limitar, fetchQuebrado);
    assert.equal(r.status, 200);
  }
  const rLimit = await rotaFarolAssistente(env, quem, { frase: "oi" }, h, limitar, fetchQuebrado);
  assert.equal(rLimit.status, 429);

  // Confirma rota exposta no worker index.js (sem token -> 401; JSON > limite -> 413).
  const rUnauth = await worker.fetch(new Request("https://x.test/v1/farol/assistente", { method: "POST", body: "{}" }), env);
  assert.equal(rUnauth.status, 401);
  const rBig = await worker.fetch(new Request("https://x.test/v1/farol/assistente", {
    method: "POST",
    headers: { authorization: "Bearer tok-assist-a", "x-nuvio-auth": "nuvio", "content-type": "application/json" },
    body: JSON.stringify({ frase: "x".repeat(13000) }),
  }), env);
  assert.equal(rBig.status, 413);
});

test("restricoes estruturadas, bloqueio de chaves aninhadas e sofa/privacidade (Onda 3 Lote D)", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1795000500 });
  const quem = { id: "nuvio:conta-assist-a:1" };

  // 1. Onda 2 sem restricoes continua valido.
  const vCompat = validarPedidoAssistente({ frase: "filmes curtos", idioma: "pt-BR" });
  assert.equal(vCompat.ok, true);
  assert.equal(vCompat.pedido.restricoes, null);
  assert.equal(vCompat.pedido.sofa, false);

  // 2. Restricoes validas e rejeicao estrita de chaves/tipos/limites/prototipos.
  const vOk = validarPedidoAssistente({
    frase: "sugere algo leve",
    sofa: false,
    restricoes: {
      sem_terror: true,
      sem_anime: true,
      prefiro_dublado: true,
      max_minutos: 105,
      max_temporadas: 3,
      tipo: "filme",
      audio: "dublado",
      excluir_generos: ["terror", "anime"],
      preferir_generos: ["comedia"],
    },
  });
  assert.equal(vOk.ok, true);
  assert.equal(vOk.pedido.restricoes.max_minutos, 105);
  assert.deepEqual(vOk.pedido.restricoes.preferir_generos, ["comedia"]);

  const invalidos = [
    { frase: "oi", restricoes: [] },
    { frase: "oi", restricoes: { desconhecido: true } },
    { frase: "oi", restricoes: { sem_terror: 1 } },
    { frase: "oi", restricoes: { max_minutos: 10 } },
    { frase: "oi", restricoes: { max_minutos: 301 } },
    { frase: "oi", restricoes: { max_temporadas: 21 } },
    { frase: "oi", restricoes: { tipo: "anime" } },
    { frase: "oi", restricoes: { audio: "atmos" } },
    { frase: "oi", restricoes: { excluir_generos: ["horror"] } },
    JSON.parse('{"frase":"oi","restricoes":{"__proto__":{}}}'),
    JSON.parse('{"frase":"oi","restricoes":{"constructor":"x"}}'),
    JSON.parse('{"frase":"oi","restricoes":{"prototype":1}}'),
  ];
  for (const inv of invalidos) {
    assert.equal(validarPedidoAssistente(inv).ok, false);
    const rBad = await rotaFarolAssistente({ DB, FAROL_SAL: "sal-assist-teste" }, quem, inv, h, limitar);
    assert.equal(rBad.status, 400);
  }

  // 3. Sofa, infantil, privado e sem consentimento ficam locais (0 chamadas ao LLM) e limpam dados pessoais.
  const vSofa = validarPedidoAssistente({
    frase: "filmes para todos",
    sofa: true,
    consentiu: true,
    generos: ["drama"],
    historico: ["tt0111161"],
    listas: ["Salvos"],
  });
  assert.equal(vSofa.ok, true);
  assert.equal(vSofa.pedido.sofa, true);
  assert.deepEqual(vSofa.pedido.generos, []);
  assert.deepEqual(vSofa.pedido.historico, []);
  assert.deepEqual(vSofa.pedido.listas, []);

  let llmCalls = 0;
  const envLocalCheck = {
    DB,
    FAROL_SAL: "sal-assist-teste",
    TMDB_KEY: "tmdb-fake",
    FAROL_LLM_PROVEDOR: "openai",
    FAROL_LLM_KEY: "llm-fake",
  };
  for (const corpo of [
    { frase: "sugere filmes", sofa: true },
    { frase: "sugere filmes", infantil: true },
    { frase: "sugere filmes", privado: true },
    { frase: "sugere filmes", consentiu: false },
  ]) {
    const rLoc = await rotaFarolAssistente(envLocalCheck, quem, corpo, h, limitar, async (u) => {
      if (String(u).includes("openai.com")) llmCalls++;
      return Response.json({ results: [] });
    });
    assert.equal(rLoc.status, 200);
    const bLoc = await rLoc.json();
    assert.equal(bLoc.origem, "local");
    assert.equal(bLoc.llm_status, 200);
  }
  assert.equal(llmCalls, 0);

  // 4. LLM recebe restricoes no payload e enriquecimento TMDB respeita sem_anime != animacao, sem_terror e limites.
  let cargaEnviada = null;
  const fetchRestrito = async (url, init) => {
    const u = String(url);
    if (u.includes("openai.com")) {
      const bodyObj = JSON.parse(init.body);
      cargaEnviada = JSON.parse(bodyObj.messages[1].content);
      return Response.json({
        choices: [{
          message: {
            content: JSON.stringify({
              intencao: "buscar",
              titulo: "Selecao filtrada",
              subtitulo: "Respeita suas regras",
              blocos: [{
                tipo: "titulos",
                titulo: "Sugestoes",
                motivo: "Sem terror e sem anime",
                consultas: ["Familia"],
              }],
            }),
          },
        }],
      });
    }
    if (u.includes("/search/multi")) {
      return Response.json({
        results: [
          { id: 101, media_type: "movie", title: "Filme Terror", genre_ids: [27], release_date: "2020-01-01", vote_average: 7.5 },
          { id: 102, media_type: "movie", title: "Anime Japones", genre_ids: [16], original_language: "ja", origin_country: ["JP"], release_date: "2021-01-01", vote_average: 8.1 },
          { id: 103, media_type: "movie", title: "Filme Longo", genre_ids: [35], runtime: 140, release_date: "2022-01-01", vote_average: 7.0 },
          { id: 104, media_type: "movie", title: "Animacao Pixar", genre_ids: [16, 10751], original_language: "en", origin_country: ["US"], runtime: 95, release_date: "2023-05-05", vote_average: 8.6 },
        ],
      });
    }
    if (u.includes("/movie/104/external_ids")) return Response.json({ imdb_id: "tt1040104" });
    return new Response("not found", { status: 404 });
  };

  const rFilt = await rotaFarolAssistente(envLocalCheck, quem, {
    frase: "sugere animacao curta",
    consentiu: true,
    restricoes: {
      sem_terror: true,
      sem_anime: true,
      max_minutos: 105,
      tipo: "filme",
      excluir_generos: ["terror", "anime"],
      preferir_generos: ["comedia"],
    },
  }, h, limitar, fetchRestrito);
  assert.equal(rFilt.status, 200);
  const bFilt = await rFilt.json();
  assert.equal(bFilt.origem, "llm");
  assert.equal(cargaEnviada.restricoes.sem_terror, true);
  assert.equal(cargaEnviada.restricoes.sem_anime, true);
  assert.equal(cargaEnviada.restricoes.max_minutos, 105);
  assert.equal(bFilt.blocos[0].itens.length, 1);
  assert.equal(bFilt.blocos[0].itens[0].imdb, "tt1040104");
  assert.equal(bFilt.blocos[0].itens[0].titulo, "Animacao Pixar");
});

test("series e pessoas: a IA devolve so o que foi perguntado e os nomes", () => {
  const ok = validarRespostaAssistente({
    intencao: "peca", titulo: "Sai em 9 de julho", blocos: [{ tipo: "texto", corpo: "inventado" }],
    pergunta: { quer: "data", obra: "Silo", nota: 9.9, data: "2027-07-09", tipo: "serie" },
  }, false, true);
  assert.equal(ok.ok, true);
  assert.deepEqual(ok.dados.blocos, []);
  assert.equal(ok.dados.titulo, "");
  assert.deepEqual(ok.dados.pergunta, {
    quer: "data", obra: "Silo", pessoa: "", pessoa2: "", papel: "", tipo: "serie", ordenar: "nota", equipe: "direcao",
  });
  // Quem nao pediu (?pecas=1) continua com o formato de antes.
  assert.equal(validarRespostaAssistente({ intencao: "peca", pergunta: { quer: "data", obra: "Silo" } }).ok, false);
  for (const pergunta of [null, [], { quer: "x", obra: "Silo" }, { quer: "data" }, { quer: "filmes", obra: "Silo" }, { quer: "elenco", obra: "http://x.y" }])
    assert.equal(validarRespostaAssistente({ intencao: "peca", pergunta }, false, true).ok, false);
  assert.equal(validarRespostaAssistente({ intencao: "peca", pergunta: { quer: "papel", obra: "Silo" } }, false, true).dados.pergunta.quer, "elenco");
});

test("ficha: data, elenco e nota escritos pela IA nao passam", () => {
  const r = validarRespostaAssistente({
    intencao: "responder_titulo",
    blocos: [{ tipo: "ficha", consulta: "Silo", fatos: [
      { k: "Estreia", v: "2027" }, { k: "Elenco", v: "Fulano" }, { k: "Nota", v: "9,9" }, { k: "Clima", v: "Tenso" }] }],
  });
  assert.deepEqual(r.dados.blocos[0].fatos, [{ k: "Clima", v: "Tenso" }]);
});
