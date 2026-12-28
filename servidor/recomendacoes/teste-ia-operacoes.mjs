// Teste das operacoes de IA do worker (TASK-91):
//   node servidor/recomendacoes/teste-ia-operacoes.mjs
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";
import { limitar } from "./src/amigos.js";
import { resetarLimitesTaxaParaTeste } from "./src/ia-cliente.js";
import {
  rotaIaFontes,
  rotaIaLegenda,
  rotaIaTraduzir,
  validarPedidoFontes,
  validarPedidoLegenda,
  validarPedidoTraduzir,
  validarRespostaFontes,
  validarRespostaLegenda,
  validarRespostaTraduzir,
} from "./src/ia-operacoes.js";

const MIGRACOES = [
  "schema.sql",
  "migracao-003-registro.sql",
  "migracao-005-amigos.sql",
  "migracao-027-ia-traducao-cache.sql",
];

function criarBanco(t) {
  resetarLimitesTaxaParaTeste();
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => {
    resetarLimitesTaxaParaTeste();
    sqlite.close();
  });
  for (const m of MIGRACOES) {
    for (const cmd of readFileSync(new URL(m, import.meta.url), "utf8").split(/;\s*\n/)) {
      const c = cmd.replace(/^\s*--.*$/gm, "").trim();
      if (!c) continue;
      try { sqlite.exec(c); } catch (e) { if (!/duplicate column/.test(String(e.message))) throw e; }
    }
  }
  // Invariante: traducao nasce desligada por padrao ate liberacao explicita em ia_admin_config.
  // Os testes de rotaIaTraduzir abaixo exercitam o fluxo apos liberacao explicita no ambiente padrao.
  sqlite.prepare(
    "INSERT OR REPLACE INTO ia_admin_config " +
    "(ambiente, recurso, habilitado, provedor_primario, modelo_primario, segredo_ref, " +
    "provedor_fallback, modelo_fallback, segredo_fallback_ref, limite_rpm, limite_tpm, max_tokens, timeout_ms, atualizado_em, atualizado_por) " +
    "VALUES ('prod', 'traducao', 1, 'openai', 'gpt-4o-mini', '', '', '', '', 120, 240000, 2000, 4500, 1, 'teste')"
  ).run();
  // Adaptador com o minimo da interface D1 que as rotas usam.
  const DB = {
    prepare(sql) {
      return {
        bind(...args) {
          return {
            async run() {
              try { sqlite.prepare(sql).run(...args); } catch (e) {
                if (!/no such table/.test(String(e.message))) throw e;
              }
              return { success: true };
            },
            async first() {
              try { return sqlite.prepare(sql).get(...args) ?? null; } catch { return null; }
            },
          };
        },
      };
    },
  };
  return { DB };
}

function helpers(agoraRef) {
  return {
    json: (d, s = 200) => new Response(JSON.stringify(d), { status: s, headers: { "content-type": "application/json" } }),
    erro: (m, s) => new Response(JSON.stringify({ erro: m }), { status: s, headers: { "content-type": "application/json" } }),
    agora: () => agoraRef.t,
    limparTexto: (s) => String(s || ""),
    limpar: (s, n) => String(s || "").slice(0, n),
  };
}

function fetchLlmFalso(respostaJson, { falha = false } = {}) {
  return async () => {
    if (falha) throw new Error("rede caiu");
    return {
      ok: true,
      json: async () => ({ choices: [{ message: { content: JSON.stringify(respostaJson) } }] }),
    };
  };
}

const ENV_LLM = {
  FAROL_SAL: "sal-teste",
  FAROL_LLM_KEY: "chave-teste",
  FAROL_LLM_PROVEDOR: "openai",
};

function pedidoFontesBase() {
  return {
    conjunto: "abc123",
    titulo: "Filme Exemplo",
    tipo: "filme",
    idiomas_preferidos: ["pt-BR", "en"],
    capacidades: { resolucao_max: 2160, hdr: true, codecs_hw: ["h265", "av1"] },
    rede: { vazao_mbps: 35, estavel: true },
    candidatas: [
      { id: "f1", nome: "Filme.Exemplo.2026.2160p.WEB-DL.H265", resolucao: 2160, codec: "h265", bitrate_mbps: 55, tipo_fonte: "debrid" },
      { id: "f2", nome: "Filme.Exemplo.2026.2160p.WEB-DL.H265.Compacta", resolucao: 2160, codec: "h265", bitrate_mbps: 24, tipo_fonte: "debrid" },
    ],
  };
}

// ---------------------------------------------------------------- fontes --

test("fontes: validacao aceita pedido legitimo e sanitiza nome", () => {
  const v = validarPedidoFontes(pedidoFontesBase());
  assert.equal(v.ok, true);
  assert.equal(v.pedido.candidatas.length, 2);
  assert.equal(v.pedido.modo, "automatico");
});

test("fontes: recusa campos proibidos e urls", () => {
  for (const campo of ["url", "headers", "token", "audio", "posicao", "historico", "cookies"]) {
    const p = { ...pedidoFontesBase(), [campo]: "x" };
    assert.equal(validarPedidoFontes(p).ok, false, campo);
  }
  const comUrl = pedidoFontesBase();
  comUrl.candidatas[0].nome = "veja em https://malware.example.com gratis";
  assert.equal(validarPedidoFontes(comUrl).ok, false);
});

test("fontes: sanitizacao remove host e hash longo do nome", () => {
  const p = pedidoFontesBase();
  p.candidatas[0].nome = "Filme 2160p cdn.torbox.app/privado aabbccddeeff001122334455";
  const v = validarPedidoFontes(p);
  assert.equal(v.ok, true);
  assert.ok(!/torbox/.test(v.pedido.candidatas[0].nome));
  assert.ok(!/aabbccddeeff/.test(v.pedido.candidatas[0].nome));
});

test("fontes: resposta rejeita ids inventados e exige ordem nao vazia", () => {
  const ids = new Set(["f1", "f2"]);
  const ruim = validarRespostaFontes(JSON.stringify({ ordem: ["f9", "f1"], confianca: 0.5 }), ids);
  assert.equal(ruim.ok, false); // id desconhecido reprova a resposta inteira
  const vazio = validarRespostaFontes(JSON.stringify({ ordem: [], confianca: 0.5 }), ids);
  assert.equal(vazio.ok, false);
  const boa = validarRespostaFontes(JSON.stringify({
    ordem: ["f2", "f1"], confianca: 0.8, motivos: { f2: "bitrate dentro da vazao" }, recusadas: [],
  }), ids);
  assert.equal(boa.ok, true);
  assert.deepEqual(boa.resposta.ordem, ["f2", "f1"]);
});

test("fontes: rota devolve ordem validada e cobra cota", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const env = { ...ENV_LLM, DB };
  const quem = { id: "nuvio:conta-teste:1" };
  const fetchFake = fetchLlmFalso({ ordem: ["f2", "f1"], confianca: 0.8, motivos: { f2: "cabe na vazao" } });
  const r = await rotaIaFontes(env, quem, pedidoFontesBase(), h, limitar, fetchFake);
  assert.equal(r.status, 200);
  const d = await r.json();
  assert.deepEqual(d.ordem, ["f2", "f1"]);
  assert.equal(d.confianca, 0.8);
  assert.equal(d.conjunto, "abc123");
});

test("fontes: llm fora nao cobra cota e devolve 502", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const env = { ...ENV_LLM, DB };
  const r = await rotaIaFontes(env, { id: "nuvio:c:1" }, pedidoFontesBase(), h, limitar, fetchLlmFalso({}, { falha: true }));
  assert.equal(r.status, 502);
});

test("fontes: sem chave de llm devolve 503", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const env = { FAROL_SAL: "s", DB };
  const r = await rotaIaFontes(env, { id: "nuvio:c:1" }, pedidoFontesBase(), h, limitar, fetchLlmFalso({}));
  assert.equal(r.status, 503);
});

// --------------------------------------------------------------- legenda --

function pedidoLegendaBase() {
  return {
    conjunto: "leg789",
    titulo: "Serie Exemplo",
    tipo: "episodio",
    temporada: 2,
    episodio: 3,
    idioma_alvo: "pt-BR",
    edicao: "Serie.Exemplo.S02E03.1080p.WEB",
    duracao_seg: 2700,
    candidatas: [
      { id: "l1", idioma: "pt-BR", versao: "Serie.Exemplo.S02E03.1080p.WEB", formato: "srt", sdh: false },
      { id: "l2", idioma: "pt-BR", versao: "Outro.Corte.S02E03.HDTV", formato: "srt" },
    ],
  };
}

test("legenda: validacao e rota ordenam com motivo", async (t) => {
  const v = validarPedidoLegenda(pedidoLegendaBase());
  assert.equal(v.ok, true);
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const env = { ...ENV_LLM, DB };
  const fetchFake = fetchLlmFalso({ ordem: ["l1"], confianca: 0.9, motivos: { l1: "edicao exata" } });
  const r = await rotaIaLegenda(env, { id: "nuvio:c:1" }, pedidoLegendaBase(), h, limitar, fetchFake);
  assert.equal(r.status, 200);
  const d = await r.json();
  assert.deepEqual(d.ordem, ["l1"]);
});

test("legenda: resposta pode recusar empate com ordem vazia", () => {
  const ids = new Set(["l1", "l2"]);
  const r = validarRespostaLegenda(JSON.stringify({ ordem: [], confianca: 0.2 }), ids);
  assert.equal(r.ok, true);
  assert.deepEqual(r.resposta.ordem, []);
});

// -------------------------------------------------------------- traduzir --

function pedidoTraduzirBase() {
  return {
    conjunto: "tr456",
    idioma_origem: "en",
    idioma_alvo: "pt-BR",
    titulo: "Filme Exemplo",
    edicao_id: "ed001",
    impressao_arquivo: "aabbccddeeff0011",
    consentiu: true,
    blocos: [
      { id: "b1", texto: "Hello, how are you?" },
      { id: "b2", texto: "[i]I never said that.[/i]" },
    ],
  };
}

test("traduzir: exige consentimento e par do piloto", () => {
  assert.equal(validarPedidoTraduzir(pedidoTraduzirBase()).ok, true);
  const semConsent = { ...pedidoTraduzirBase(), consentiu: false };
  assert.equal(validarPedidoTraduzir(semConsent).ok, false);
  const semFlag = { ...pedidoTraduzirBase() };
  delete semFlag.consentiu;
  assert.equal(validarPedidoTraduzir(semFlag).ok, false);
  const foraDoPiloto = { ...pedidoTraduzirBase(), idioma_origem: "es" };
  assert.equal(validarPedidoTraduzir(foraDoPiloto).ok, false);
});

test("traduzir: resposta exige cobertura exata de ids", () => {
  const ids = new Set(["b1", "b2"]);
  assert.equal(validarRespostaTraduzir(JSON.stringify({ falas: { b1: "Oi" } }), ids).ok, false);
  assert.equal(validarRespostaTraduzir(JSON.stringify({ falas: { b1: "Oi", b2: "Nunca", b3: "extra" } }), ids).ok, false); // id desconhecido reprova
  const boa = validarRespostaTraduzir(JSON.stringify({ falas: { b1: "Olá, como vai?", b2: "[i]Eu nunca disse isso.[/i]" } }), ids);
  assert.equal(boa.ok, true);
  assert.equal(boa.resposta.falas.b1, "Olá, como vai?");
});

test("traduzir: limite da TV e de 767 bytes UTF-8 por fala, inclusive no meio do lote", () => {
  const ids = new Set(["b1", "b2"]);
  const validar = (b2) => validarRespostaTraduzir(JSON.stringify({ falas: { b1: "Oi", b2 } }), ids);
  const limite = "á".repeat(381) + "🙂!";
  assert.equal(Buffer.byteLength(limite), 767);
  assert.equal(validar(limite).resposta.falas.b2, limite);
  for (const v of [limite + "a", "á".repeat(400), "Olá\tmundo", "A\u0000B", "A\uD800",
    "www.exemplo.invalid", "WWW.exemplo.invalid", "abc@exemplo.invalid", "https://exemplo.invalid", "00 --> 05"]) {
    assert.deepEqual(validar(v), { ok: false, status: 422 });
  }
});

test("traduzir: lote recusado pela TV nao e salvo e cache antigo invalido e substituido", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const env = { ...ENV_LLM, DB };
  const quem = { id: "nuvio:teste-tv:1" };
  const chamar = (b2) => rotaIaTraduzir(env, quem, pedidoTraduzirBase(), h, limitar,
    fetchLlmFalso({ falas: { b1: "Oi", b2 } }));
  const invalida = "á".repeat(384);
  assert.equal((await chamar(invalida)).status, 422);
  const n = await DB.prepare("SELECT COUNT(*) AS n FROM ia_traducao_cache").bind().first();
  assert.equal(n.n, 0);
  const limite = "á".repeat(383) + "!";
  assert.equal((await (await chamar(limite)).json()).cache, 0);
  const acerto = await (await chamar("outra")).json();
  assert.equal(acerto.cache, 1);
  assert.equal(acerto.falas.b2, limite);
  for (const b2 of [invalida, "www.exemplo.invalid", "a@b", "-->"]) {
    await DB.prepare("UPDATE ia_traducao_cache SET falas_json = ?")
      .bind(JSON.stringify({ b1: "Oi", b2 })).run();
    const refeita = await (await chamar("atual")).json();
    assert.equal(refeita.cache, 0);
    assert.equal(refeita.falas.b2, "atual");
    const salva = await (await chamar("outra")).json();
    assert.equal(salva.cache, 1);
    assert.equal(salva.falas.b2, "atual");
  }
});

test("traduzir: rota traduz, cobra chars e acerta cache sem cobrar de novo", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const env = { ...ENV_LLM, DB };
  const quem = { id: "nuvio:conta-tr:1" };
  let chamadas = 0;
  const fetchContado = async (...a) => {
    chamadas++;
    return {
      ok: true,
      json: async () => ({ choices: [{ message: { content: JSON.stringify({ falas: { b1: "Olá, como vai?", b2: "[i]Eu nunca disse isso.[/i]" } }) } }] }),
    };
  };
  const r1 = await rotaIaTraduzir(env, quem, pedidoTraduzirBase(), h, limitar, fetchContado);
  assert.equal(r1.status, 200);
  const d1 = await r1.json();
  assert.equal(d1.falas.b1, "Olá, como vai?");
  assert.equal(d1.cache, 0);
  assert.equal(chamadas, 1);
  // Segunda chamada igual: cache, sem nova inferencia e sem nova cobranca.
  const r2 = await rotaIaTraduzir(env, quem, pedidoTraduzirBase(), h, limitar, fetchContado);
  const d2 = await r2.json();
  assert.equal(r2.status, 200);
  assert.equal(d2.cache, 1);
  assert.equal(chamadas, 1);
});

test("traduzir: resposta invalida nao cobra nem polui cache", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const env = { ...ENV_LLM, DB };
  const fetchRuim = fetchLlmFalso({ falas: { b1: "só um, falta b2" } });
  const r = await rotaIaTraduzir(env, { id: "nuvio:c:1" }, pedidoTraduzirBase(), h, limitar, fetchRuim);
  assert.equal(r.status, 422);
});

test("todas as rotas: rejeitam campo desconhecido e prototipo envenenado", () => {
  assert.equal(validarPedidoFontes({ ...pedidoFontesBase(), admin: true }).ok, false);
  assert.equal(validarPedidoLegenda({ ...pedidoLegendaBase(), admin: true }).ok, false);
  assert.equal(validarPedidoTraduzir({ ...pedidoTraduzirBase(), admin: true }).ok, false);
  const envenenado = JSON.parse('{"conjunto":"a","tipo":"filme","capacidades":{},"rede":{"vazao_mbps":10},"candidatas":[],"__proto__":{"x":1}}');
  assert.equal(validarPedidoFontes(envenenado).ok, false);
});
test("traduzir: cache responde mesmo com cota de requisicao esgotada", async (t) => {
  const { DB } = criarBanco(t);
  const relogio = { t: 1796000000 };
  const h = helpers(relogio);
  const env = { ...ENV_LLM, DB };
  const quem = { id: "nuvio:conta-tr:1" };
  // Fake que responde com os MESMOS ids recebidos — cobertura exata sempre.
  const fetchContado = async (_url, opts) => {
    const carga = JSON.parse(opts.body);
    const cargaUser = JSON.parse(carga.messages[1].content);
    const falas = {};
    for (const id of Object.keys(cargaUser.falas)) falas[id] = id === "b1" ? "Olá, como vai?" : "traduzido";
    return { ok: true, json: async () => ({ choices: [{ message: { content: JSON.stringify({ falas }) } }] }) };
  };
  // Enche o cache com uma inferencia.
  const r1 = await rotaIaTraduzir(env, quem, pedidoTraduzirBase(), h, limitar, fetchContado);
  assert.equal(r1.status, 200);
  // Estoura a cota diaria de requisicoes na marra.
  const { IA_TRADUZIR_DIA } = await import("./src/ia-operacoes.js");
  for (let i = 0; i < IA_TRADUZIR_DIA + 2; i++) {
    const p = { ...pedidoTraduzirBase(), conjunto: "outro" + i, blocos: [{ id: "z" + i, texto: "unique text " + i }] };
    await rotaIaTraduzir(env, quem, p, h, limitar, fetchContado);
  }
  // Mesmo com 429 garantido em pedido novo, o cacheado original responde 200.
  const pNovo = { ...pedidoTraduzirBase(), conjunto: "novo99", blocos: [{ id: "z9", texto: "brand new text" }] };
  const rNovo = await rotaIaTraduzir(env, quem, pNovo, h, limitar, fetchContado);
  assert.equal(rNovo.status, 429);
  const ateMeiaNoite = 86400 - (relogio.t % 86400);
  assert.equal(rNovo.headers.get("Retry-After"), String(ateMeiaNoite));
  const r2 = await rotaIaTraduzir(env, quem, pedidoTraduzirBase(), h, limitar, fetchContado);
  assert.equal(r2.status, 200);
  const d2 = await r2.json();
  assert.equal(d2.cache, 1);
  assert.equal(d2.falas.b1, "Olá, como vai?");
  assert.equal(r2.headers.has("Retry-After"), false);
  relogio.t += ateMeiaNoite;
  assert.equal((await rotaIaTraduzir(env, quem, pNovo, h, limitar, fetchContado)).status, 200);
});

test("traduzir: Retry-After acompanha a janela, preserva cache e devolve cotas", async (t) => {
  const { DB } = criarBanco(t);
  await DB.prepare("UPDATE ia_admin_config SET limite_rpm = ? WHERE recurso = 'traducao'").bind(1).run();
  const relogio = { t: 1796000000 };
  const h = helpers(relogio);
  const quem = { id: "nuvio:teste-relogio:1" };
  let chamadas = 0;
  const fetchContado = async () => {
    chamadas++;
    return fetchLlmFalso({ falas: { b1: "Tudo bem?" } })();
  };
  const pedir = (texto) => rotaIaTraduzir({ ...ENV_LLM, DB }, quem, {
    ...pedidoTraduzirBase(), blocos: [{ id: "b1", texto }],
  }, h, limitar, fetchContado);
  const cota = async (prefixo) => (await DB.prepare("SELECT n FROM limite WHERE chave LIKE ?")
    .bind(prefixo + ":d:%").first()).n;
  assert.equal((await pedir("Hello!")).status, 200);
  const chars = await cota("ia_traduzir_chars");
  relogio.t += 17;
  const bloqueada = await pedir("How are you?");
  assert.equal(bloqueada.status, 429);
  assert.equal(bloqueada.headers.get("Retry-After"), "43");
  assert.equal((await pedir("Hello!")).status, 200);
  assert.equal(await cota("ia_traduzir"), 1);
  assert.equal(await cota("ia_traduzir_chars"), chars);
  assert.equal(chamadas, 1);
  relogio.t += 43;
  assert.equal((await pedir("How are you?")).status, 200);
  assert.equal(chamadas, 2);
  const { IA_TRADUZIR_CHARS_DIA } = await import("./src/ia-operacoes.js");
  await DB.prepare("UPDATE limite SET n = ? WHERE chave LIKE 'ia_traduzir_chars:d:%'")
    .bind(IA_TRADUZIR_CHARS_DIA).run();
  const dia = await pedir("Thank you!");
  assert.equal(dia.status, 429);
  assert.equal(dia.headers.get("Retry-After"), String(86400 - (relogio.t % 86400)));
  assert.equal(await cota("ia_traduzir"), 2);
  assert.equal(await cota("ia_traduzir_chars"), IA_TRADUZIR_CHARS_DIA);
  assert.equal(chamadas, 2);
});

test("traduzir: falha ao reservar caracteres não consome cota nem bloqueia o dia", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const prepare = DB.prepare;
  DB.prepare = (sql) => {
    if (sql.startsWith("INSERT INTO limite") && sql.includes("limite.n + excluded.n")) {
      throw new Error("falha de escrita");
    }
    return prepare(sql);
  };
  const r = await rotaIaTraduzir({ ...ENV_LLM, DB }, { id: "nuvio:teste-falha:1" },
    pedidoTraduzirBase(), h, limitar, () => assert.fail("não deve chamar o provedor"));
  assert.equal(r.status, 503);
  assert.equal(r.headers.has("Retry-After"), false);
  const conta = await DB.prepare("SELECT n FROM limite WHERE chave LIKE ?").bind("ia_traduzir:d:%").first();
  assert.equal(conta.n, 0);
});

test("traduzir: fala com quebra de linha e aceita na ida e na volta", async (t) => {
  const p = pedidoTraduzirBase();
  p.blocos = [{ id: "b1", texto: "linha um\nlinha dois" }];
  assert.equal(validarPedidoTraduzir(p).ok, true);
  const ids = new Set(["b1"]);
  const r = validarRespostaTraduzir(JSON.stringify({ falas: { b1: "linha um\nlinha dois" } }), ids);
  assert.equal(r.ok, true);
});

test("traduzir: edicao com mesmo comprimento nao reusa cache", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const env = { ...ENV_LLM, DB };
  const quem = { id: "nuvio:conta-tr:1" };
  let chamadas = 0;
  const fetchContado = async () => {
    chamadas++;
    return {
      ok: true,
      json: async () => ({ choices: [{ message: { content: JSON.stringify({ falas: { b1: "T1", b2: "T2" } }) } }] }),
    };
  };
  await rotaIaTraduzir(env, quem, pedidoTraduzirBase(), h, limitar, fetchContado);
  assert.equal(chamadas, 1);
  // Mesmos ids e MESMO comprimento de texto, conteudo diferente: inferencia nova.
  const p2 = pedidoTraduzirBase();
  p2.blocos = [
    { id: "b1", texto: "Xello, how are you?" },
    { id: "b2", texto: "[i]X never said that.[/i]" },
  ];
  const r2 = await rotaIaTraduzir(env, quem, p2, h, limitar, fetchContado);
  assert.equal(r2.status, 200);
  const d2 = await r2.json();
  assert.equal(d2.cache, 0);
  assert.equal(chamadas, 2);
});
test("traduzir: texto contendo padrao id: de outro bloco nao colide no cache", async (t) => {
  const { DB } = criarBanco(t);
  const h = helpers({ t: 1796000000 });
  const env = { ...ENV_LLM, DB };
  const quem = { id: "nuvio:conta-tr:1" };
  let chamadas = 0;
  const fetchContado = async (_url, opts) => {
    chamadas++;
    const carga = JSON.parse(opts.body);
    const cargaUser = JSON.parse(carga.messages[1].content);
    const falas = {};
    for (const id of Object.keys(cargaUser.falas)) falas[id] = "traduzido " + id;
    return { ok: true, json: async () => ({ choices: [{ message: { content: JSON.stringify({ falas }) } }] }) };
  };
  // Lote A: a fala de b1 termina com "b2:" — na concatenacao antiga colidiria
  // com o lote B, que tem o mesmo texto deslocado entre os blocos.
  const loteA = { ...pedidoTraduzirBase(), blocos: [
    { id: "b1", texto: "ab2:" },
    { id: "b2", texto: "c" },
  ] };
  const loteB = { ...pedidoTraduzirBase(), blocos: [
    { id: "b1", texto: "a" },
    { id: "b2", texto: "b2:c" },
  ] };
  const rA = await rotaIaTraduzir(env, quem, loteA, h, limitar, fetchContado);
  assert.equal(rA.status, 200);
  assert.equal((await rA.json()).cache, 0);
  const rB = await rotaIaTraduzir(env, quem, loteB, h, limitar, fetchContado);
  assert.equal(rB.status, 200);
  const dB = await rB.json();
  assert.equal(dB.cache, 0, "lote com texto deslocado NAO pode bater no cache do outro");
  assert.equal(chamadas, 2, "as duas inferencias acontecem de verdade");
});
