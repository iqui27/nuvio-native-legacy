// Suite completa da Onda 1 do Painel Administrativo de IA (Node 24, node:test, node:sqlite).
// Cobre: auth fail-closed (503/401/403/200), telemetria nao-bloqueante tolerante a
// falha de D1, allowlist/privacidade, p50/p95, fallback automatico, motor de custos
// (cache $0, confirmed/estimated/unavailable sem 0 falso, vigencia, projecao, alertas),
// metrica Farol "Escolheu e assistiu por 10 min", cofre write-only por referencia,
// auditoria sanitizada, invariantes imutaveis, consentimento e seed sintetico.
//
//   node --test servidor/recomendacoes/teste-ia-admin.mjs

import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { DatabaseSync } from "node:sqlite";
import test from "node:test";

import worker from "./src/index.js";
import { limitar } from "./src/amigos.js";
import { emitirCookieSessaoAdmin } from "./src/admin-auth.js";
import { semearDadosSinteticos } from "./src/admin-seed.js";
import { sanitizarResumoAuditoria } from "./src/ia-auditoria.js";
import { MemoryVaultAdapter, mascararSegredo } from "./src/ia-cofre.js";
import { executarLlm, resetarLimitesTaxaParaTeste } from "./src/ia-cliente.js";
import { inicializarAmbienteConfig, resolverConfigRuntime } from "./src/ia-config.js";
import { calcularCustoEvento } from "./src/ia-custos.js";
import {
  DEFINICAO_METRICA_FAROL,
  FAROL_MIN_MS_REAIS,
  FAROL_MIN_SEGUNDOS_REAIS,
  LACUNA_PRODUCAO_PADRAO,
  ORIGENS_RECOMENDACAO_HOME_VALIDAS,
  agregarSessoesSinteticasParaTeste,
  calcularMsReaisAssistidos,
  calcularSegundosReaisAssistidos,
  ehEscolhaRecomendacaoNovaHome,
  gravarAgregadoFarolAutorizado,
} from "./src/ia-farol-metricas.js";
import { rotaFarolAssistente } from "./src/farol-assistente.js";
import { rotaFarolBusca } from "./src/farol-busca.js";
import { rotaIaFontes, rotaIaLegenda, rotaIaTraduzir } from "./src/ia-operacoes.js";
import {
  calcularPercentil,
  gravarTelemetriaDireta,
  sanitizarEventoTelemetria,
} from "./src/ia-telemetria.js";

const MIGRACOES = [
  "schema.sql",
  "migracao-003-registro.sql",
  "migracao-005-amigos.sql",
  "migracao-006-social.sql",
  "migracao-008-identidade.sql",
  "migracao-010-juntos.sql",
  "migracao-011-diario.sql",
  "migracao-018-farol.sql",
  "migracao-019-farol-janela.sql",
  "migracao-027-ia-traducao-cache.sql",
  "migracao-028-ia-admin.sql",
];

function criarBanco(t, { falharInsercaoTelemetria = false } = {}) {
  const sqlite = new DatabaseSync(":memory:");
  t.after(() => sqlite.close());
  for (const m of MIGRACOES) {
    for (const cmd of readFileSync(new URL(m, import.meta.url), "utf8").split(/;\s*\n/)) {
      const c = cmd.replace(/^\s*--.*$/gm, "").trim();
      if (!c) continue;
      try { sqlite.exec(c); } catch (e) { if (!/duplicate column/.test(String(e.message))) throw e; }
    }
  }

  let falhasTelemetriaDisparadas = 0;
  const stmt = (sql, valores) => {
    const ehInsertTel = falharInsercaoTelemetria && /INSERT INTO ia_telemetria/i.test(sql);
    const st = ehInsertTel ? null : sqlite.prepare(sql);
    return {
      first: async () => {
        if (ehInsertTel) { falhasTelemetriaDisparadas++; throw new Error("D1 indisponivel simulado"); }
        return st.get(...valores) ?? null;
      },
      all: async () => {
        if (ehInsertTel) { falhasTelemetriaDisparadas++; throw new Error("D1 indisponivel simulado"); }
        return { results: st.all(...valores) };
      },
      run: async () => {
        if (ehInsertTel) { falhasTelemetriaDisparadas++; throw new Error("D1 indisponivel simulado"); }
        const r = st.run(...valores);
        return { meta: { changes: Number(r.changes), last_row_id: Number(r.lastInsertRowid) } };
      },
      _exec: () => {
        if (ehInsertTel) { falhasTelemetriaDisparadas++; throw new Error("D1 indisponivel simulado"); }
        return st.run(...valores);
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
      try { for (const s of lista) s._exec(); sqlite.exec("COMMIT"); }
      catch (e) { sqlite.exec("ROLLBACK"); throw e; }
      return [];
    },
  };

  // Sessao valida da TV para provar que token de TV NUNCA autentica no /admin/api/*.
  sqlite.prepare("INSERT INTO sessao (hash, id, nome, expira) VALUES (?, ?, ?, 9999999999)")
    .run(createHash("sha256").update("nuvio:tok-tv-valido").digest("hex"), "nuvio:conta-tv-1", "TV Sala");

  return { sqlite, DB, getFalhasTelemetria: () => falhasTelemetriaDisparadas };
}

function criarCtx() {
  const pendencias = [];
  return {
    ctx: {
      waitUntil(p) { pendencias.push(Promise.resolve(p)); },
    },
    async flush() {
      await Promise.allSettled(pendencias);
    },
    get count() { return pendencias.length; },
  };
}

function helpers(agoraRef, ctx = null) {
  return {
    json: (d, s = 200) => new Response(JSON.stringify(d), { status: s, headers: { "content-type": "application/json" } }),
    erro: (m, s) => new Response(JSON.stringify({ erro: m }), { status: s, headers: { "content-type": "application/json" } }),
    agora: () => agoraRef.t,
    limparTexto: (s) => String(s || ""),
    limpar: (s, n) => String(s || "").slice(0, n),
    ctx,
  };
}

function envBase(DB, extra = {}) {
  return {
    DB,
    ADMIN_API_TOKEN: ["adm", "token", "sintetico", "super", "seguro", "2026"].join("-"),
    ADMIN_VIEWER_TOKEN: "viewer-token-sintetico-somente-leitura",
    DIAG_TOKEN: "diag-token-separado",
    LOGLINK_TOKEN: "loglink-token-separado",
    FAROL_SAL: "sal-teste-admin",
    TMDB_KEY: "tmdb-chave-sintetica",
    FAROL_LLM_KEY: ["sk", "sintetica", "legada", "0000001111"].join("-"),
    ADMIN_AMBIENTE: "dev",
    VAULT_ADAPTER: new MemoryVaultAdapter(),
    ...extra,
  };
}

async function reqAdmin(env, caminho, { method = "GET", headers = {}, body = undefined, ctx = undefined } = {}) {
  const init = { method, headers: { ...headers } };
  if (body !== undefined) {
    init.body = typeof body === "string" ? body : JSON.stringify(body);
    if (!init.headers["content-type"]) init.headers["content-type"] = "application/json";
  }
  const req = new Request(`https://admin.nuvio.test${caminho}`, init);
  return worker.fetch(req, env, ctx);
}

// ============================================================================
// 1. AUTH ADMIN FAIL-CLOSED, RBAC E HEADERS DE SEGURANCA
// ============================================================================

test("auth fail-closed: 503 sem ADMIN_API_TOKEN e 503 em colisao com DIAG_TOKEN ou LOGLINK_TOKEN", async (t) => {
  const { DB } = criarBanco(t);

  // Sem ADMIN_API_TOKEN -> 503
  const rSemToken = await reqAdmin({ DB }, "/admin/api/visao-geral");
  assert.equal(rSemToken.status, 503);
  assert.equal(rSemToken.headers.get("access-control-allow-origin"), null);
  assert.equal(rSemToken.headers.get("cache-control"), "no-store");
  assert.equal(rSemToken.headers.get("x-frame-options"), "DENY");
  assert.equal(rSemToken.headers.get("x-content-type-options"), "nosniff");

  // Colisao com DIAG_TOKEN -> 503
  const rColDiag = await reqAdmin(
    { DB, ADMIN_API_TOKEN: "mesmo-segredo", DIAG_TOKEN: "mesmo-segredo" },
    "/admin/api/visao-geral",
    { headers: { authorization: "Bearer mesmo-segredo" } }
  );
  assert.equal(rColDiag.status, 503);

  // Colisao com LOGLINK_TOKEN -> 503
  const rColLog = await reqAdmin(
    { DB, ADMIN_API_TOKEN: "mesmo-loglink", LOGLINK_TOKEN: "mesmo-loglink" },
    "/admin/api/visao-geral",
    { headers: { authorization: "Bearer mesmo-loglink" } }
  );
  assert.equal(rColLog.status, 503);

  // OPTIONS em /admin/api/* NUNCA devolve CORS *
  const rOpt = await reqAdmin(envBase(DB), "/admin/api/visao-geral", { method: "OPTIONS" });
  assert.equal(rOpt.status, 204);
  assert.equal(rOpt.headers.get("access-control-allow-origin"), null);
});

test("auth: 401 sem credencial, token errado ou token de TV; 403 para viewer/tv; 200 Bearer e Cookie HMAC", async (t) => {
  const { DB } = criarBanco(t);
  const env = envBase(DB);

  // 401 sem credencial
  assert.equal((await reqAdmin(env, "/admin/api/visao-geral")).status, 401);

  // 401 token errado
  assert.equal(
    (await reqAdmin(env, "/admin/api/visao-geral", { headers: { authorization: "Bearer errado" } })).status,
    401
  );

  // 401 token valido da TV (existe na tabela sessao, mas quemE() nunca vale para admin!)
  assert.equal(
    (await reqAdmin(env, "/admin/api/visao-geral", { headers: { authorization: "Bearer tok-tv-valido" } })).status,
    401
  );

  // 403 role viewer tentando mutacao PUT/POST/DELETE (GET permitido)
  const rViewerGet = await reqAdmin(env, "/admin/api/visao-geral", {
    headers: { authorization: `Bearer ${env.ADMIN_VIEWER_TOKEN}` },
  });
  assert.equal(rViewerGet.status, 200);
  const rViewerMut = await reqAdmin(env, "/admin/api/orcamento", {
    method: "PUT",
    headers: { authorization: `Bearer ${env.ADMIN_VIEWER_TOKEN}` },
    body: { ambiente: "dev", orcamento_mensal_brl: 99 },
  });
  assert.equal(rViewerMut.status, 403);

  // 403 cookie assinado com role "tv" rejeitado ate em GET
  const cookieTv = await emitirCookieSessaoAdmin(env, { ator: "tv-sala", role: "tv" });
  const rRoleTv = await reqAdmin(env, "/admin/api/visao-geral", {
    headers: { cookie: `nuvio_admin_sess=${cookieTv.valor}` },
  });
  assert.equal(rRoleTv.status, 403);

  // 200 com Bearer admin
  const rBearer = await reqAdmin(env, "/admin/api/auth/me", {
    headers: { authorization: `Bearer ${env.ADMIN_API_TOKEN}` },
  });
  assert.equal(rBearer.status, 200);
  const meBearer = await rBearer.json();
  assert.equal(meBearer.autenticado, true);
  assert.equal(meBearer.role, "admin");

  // Login via POST /admin/api/sessao emite cookie HMAC HttpOnly; SameSite=Strict
  const rLogin = await reqAdmin(env, "/admin/api/sessao", {
    method: "POST",
    body: { token: env.ADMIN_API_TOKEN, ator: "henrique" },
  });
  assert.equal(rLogin.status, 200);
  const setCookie = rLogin.headers.get("set-cookie") || "";
  assert.ok(setCookie.includes("nuvio_admin_sess="));
  assert.ok(setCookie.includes("HttpOnly"));
  assert.ok(setCookie.includes("SameSite=Strict"));
  assert.ok(setCookie.includes("Secure"));

  const parCookie = setCookie.split(";")[0];
  const rMeCookie = await reqAdmin(env, "/admin/api/sessao", {
    headers: { cookie: parCookie },
  });
  assert.equal(rMeCookie.status, 200);
  const meCookie = await rMeCookie.json();
  assert.equal(meCookie.ator, "henrique");
  assert.equal(meCookie.role, "admin");

  // Cookie adulterado -> 401
  const rAdulterado = await reqAdmin(env, "/admin/api/sessao", {
    headers: { cookie: parCookie + "x" },
  });
  assert.equal(rAdulterado.status, 401);

  // Logout limpa cookie
  const rLogout = await reqAdmin(env, "/admin/api/sessao", { method: "DELETE" });
  assert.equal(rLogout.status, 200);
  assert.ok((rLogout.headers.get("set-cookie") || "").includes("Max-Age=0"));
});

// ============================================================================
// 2. TELEMETRIA NAO-BLOQUEANTE, PRIVACIDADE, 5 RECURSOS E p50/p95
// ============================================================================

test("telemetria nao-bloqueante: play/resposta segue 200 mesmo quando escrita no D1 falha", async (t) => {
  const { DB, getFalhasTelemetria } = criarBanco(t, { falharInsercaoTelemetria: true });
  const env = envBase(DB);
  const ctxBox = criarCtx();
  const h = helpers({ t: 1796000000 }, ctxBox.ctx);

  const fetchLlm = async () => ({
    ok: true,
    json: async () => ({
      choices: [{ message: { content: JSON.stringify({ ordem: ["f1"], confianca: 0.9, motivos: { f1: "ok" } }) } }],
      usage: { prompt_tokens: 150, completion_tokens: 40 },
    }),
  });

  const pedido = {
    conjunto: "c-resiliencia",
    titulo: "Filme Privado Canario",
    tipo: "filme",
    capacidades: { resolucao_max: 2160, hdr: true, codecs_hw: ["h265"] },
    rede: { vazao_mbps: 50, estavel: true },
    candidatas: [{ id: "f1", nome: "Release.2160p.H265", resolucao: 2160, codec: "h265", bitrate_mbps: 20 }],
  };

  const r = await rotaIaFontes(env, { id: "nuvio:conta-1:1" }, pedido, h, limitar, fetchLlm);
  assert.equal(r.status, 200, "falha de D1 na telemetria nunca pode derrubar a rota da TV");
  const d = await r.json();
  assert.deepEqual(d.ordem, ["f1"]);
  assert.ok(ctxBox.count >= 1, "telemetria foi agendada em ctx.waitUntil");
  await ctxBox.flush(); // nao lanca unhandledRejection
  assert.ok(getFalhasTelemetria() >= 1, "a excecao simulada no D1 de telemetria foi exercitada e absorvida");
});

test("telemetria allowlist descarta falas, prompt, historico, URLs e credenciais; calcula p50/p95 e todos os recursos", async (t) => {
  const { sqlite, DB } = criarBanco(t);
  const env = envBase(DB);
  const agora = Math.floor(Date.now() / 1000);

  // Testa sanitizacao direta com campos proibidos.
  const san = sanitizarEventoTelemetria({
    ts: agora,
    ambiente: "dev",
    recurso: "traducao",
    provedor: "https://evil.test/key",
    modelo: ["sk", "vazou1234567890"].join("-"),
    status: "erro",
    erro_codigo: "mensagem livre contendo fala secreta",
    latencia_ms: 250,
    frase: "frase-canario-proibida",
    prompt: "prompt-canario-proibido",
    resposta: "resposta-canario-proibida",
    historico: ["tt0111161"],
    url_midia: "https://cdn.privado.test/video.m3u8?token=xyz",
    titulo: "Titulo Assistido Secreto",
    token: "Bearer super-secreto",
    chave: ["sk", "proj", "secretissimo123456"].join("-"),
  }, env);

  const sanJson = JSON.stringify(san);
  assert.ok(!sanJson.includes("canario"));
  assert.ok(!sanJson.includes("cdn.privado"));
  assert.ok(!sanJson.includes("Titulo Assistido"));
  assert.ok(!sanJson.includes("super-secreto"));
  assert.ok(!sanJson.includes("sk-"));
  assert.equal(san.provedor, "nenhum");
  assert.equal(san.modelo, "desconhecido");
  assert.equal(san.erro_codigo, "desconhecido");

  // Insere 20 eventos deterministicos com latencias 100..2000ms (passo 100) distribuidos nos 5 recursos.
  const recursos = ["farol_busca", "farol_assistente", "selecao_fontes", "escolha_legendas", "traducao"];
  const inicioDiaUtc = Math.floor(agora / 86400) * 86400;
  const passoSeg = Math.max(1, Math.min(60, Math.floor(Math.max(0, agora - inicioDiaUtc) / 22)));
  for (let i = 1; i <= 20; i++) {
    await gravarTelemetriaDireta(env, {
      ts: Math.max(inicioDiaUtc, agora - (21 - i) * passoSeg),
      ambiente: "dev",
      recurso: recursos[(i - 1) % 5],
      provedor: "openai",
      modelo: "gpt-4o-mini",
      status: i === 20 ? "erro" : "ok",
      erro_codigo: i === 20 ? "http_429" : null,
      latencia_ms: i * 100,
      cache_hit: i === 5 ? 1 : 0,
      input_tokens: i === 5 ? null : 1000,
      output_tokens: i === 5 ? null : 200,
      frase: "NUNCA_GRAVAR_ESTA_FRASE",
      url_midia: "https://midia.privada/x.mkv",
    });
  }

  // Varre a tabela ia_telemetria inteira para garantir 0 vazamento.
  const dump = JSON.stringify(sqlite.prepare("SELECT * FROM ia_telemetria").all());
  assert.ok(!dump.includes("NUNCA_GRAVAR_ESTA_FRASE"));
  assert.ok(!dump.includes("midia.privada"));

  // Verifica p50/p95 exatos: 20 amostras [100..2000] -> p50 = 1000, p95 = 1900.
  assert.equal(calcularPercentil([100, 200, 300, 400, 500], 50), 300);

  const r = await reqAdmin(env, "/admin/api/visao-geral?ambiente=dev&periodo=hoje", {
    headers: { authorization: `Bearer ${env.ADMIN_API_TOKEN}` },
  });
  assert.equal(r.status, 200);
  const d = await r.json();
  assert.equal(d.kpis.chamadas_totais, 20);
  assert.equal(d.kpis.sucessos, 19);
  assert.equal(d.kpis.erros, 1);
  assert.equal(d.kpis.latencia_p50_ms, 1000);
  assert.equal(d.kpis.latencia_p95_ms, 1900);
  assert.equal(d.kpis.cache_hits, 1);
  assert.equal(d.kpis.taxa_cache_pct, 5);
  assert.equal(d.recursos.length, 7);
  assert.deepEqual(d.recursos.map((x) => x.recurso), ["farol_busca", "farol_assistente", "farol_compor", "farol_escolha", "selecao_fontes", "escolha_legendas", "traducao"]);
  for (const rec of d.recursos) assert.equal(rec.chamadas, recursos.includes(rec.recurso) ? 4 : 0);

  // Filtro por recurso especifico.
  const rFilt = await reqAdmin(env, "/admin/api/visao-geral?ambiente=dev&periodo=7d&recurso=traducao", {
    headers: { authorization: `Bearer ${env.ADMIN_API_TOKEN}` },
  });
  assert.equal(rFilt.status, 200);
  const dFilt = await rFilt.json();
  assert.equal(dFilt.kpis.chamadas_totais, 4);
  assert.equal(dFilt.filtros_ativos.recurso, "traducao");

  // Retencao de 90 dias no scheduled() remove eventos velhos e preserva recentes.
  await gravarTelemetriaDireta(env, {
    ts: agora - 100 * 86400,
    ambiente: "dev",
    recurso: "farol_busca",
    provedor: "openai",
    modelo: "gpt-4o-mini",
    status: "ok",
    latencia_ms: 100,
  });
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM ia_telemetria").get().n, 21);
  await worker.scheduled({}, env);
  assert.equal(sqlite.prepare("SELECT COUNT(*) AS n FROM ia_telemetria").get().n, 20);
});

// ============================================================================
// 3. FALHA DE PROVEDOR + FALLBACK AUTOMATICO
// ============================================================================

test("falha de provedor + fallback automatico: registra erro no primario e fallback_used=1 no secundario", async (t) => {
  const { sqlite, DB } = criarBanco(t);
  const vault = new MemoryVaultAdapter();
  const env = envBase(DB, { VAULT_ADAPTER: vault, ADMIN_AMBIENTE: "dev" });
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };

  // Cadastra chaves write-only no cofre para primario (openai) e fallback (anthropic).
  await reqAdmin(env, "/admin/api/chaves", {
    method: "POST",
    headers: authHeader,
    body: { ref_id: "vault://dev/openai/primary", valor: ["sk", "primario", "sintetico", "11112222"].join("-") },
  });
  await reqAdmin(env, "/admin/api/chaves", {
    method: "POST",
    headers: authHeader,
    body: { ref_id: "vault://dev/anthropic/fallback", valor: ["sk", "ant", "fallback", "sintetico", "33334444"].join("-") },
  });

  // Configura farol_busca em dev com primario openai e fallback anthropic.
  const rCfg = await reqAdmin(env, "/admin/api/config/farol_busca", {
    method: "PUT",
    headers: authHeader,
    body: {
      ambiente: "dev",
      habilitado: true,
      provedor_primario: "openai",
      modelo_primario: "gpt-4o-mini",
      segredo_ref: "vault://dev/openai/primary",
      provedor_fallback: "anthropic",
      modelo_fallback: "claude-haiku-4-5-20251001",
      segredo_fallback_ref: "vault://dev/anthropic/fallback",
      timeout_ms: 3000,
    },
  });
  assert.equal(rCfg.status, 200);

  const { ctx, flush } = criarCtx();
  const h = helpers({ t: Math.floor(Date.now() / 1000) }, ctx);
  const chamadas = [];

  const fetchSimulado = async (url) => {
    const u = new URL(String(url));
    chamadas.push(u.hostname);
    if (u.hostname === "api.openai.com") {
      return new Response("erro servidor openai", { status: 503 });
    }
    if (u.hostname === "api.anthropic.com") {
      return Response.json({
        content: [{
          type: "text",
          text: JSON.stringify({ generos: ["suspense"], duracao_max: 100, decada: 1990, parecido_com: null, tipo: "filme" }),
        }],
        usage: { input_tokens: 320, output_tokens: 85 },
      });
    }
    if (u.hostname === "api.themoviedb.org") {
      if (u.pathname.endsWith("/external_ids")) return Response.json({ id: 10, imdb_id: "tt0100010" });
      return Response.json({ results: [{ id: 10, title: "Filme Teste", genre_ids: [53], release_date: "1995-05-01" }] });
    }
    return new Response("nao esperado", { status: 404 });
  };

  const rBusca = await rotaFarolBusca(env, { id: "nuvio:conta-fb:1" }, { frase: "suspense curto anos 90" }, h, limitar, fetchSimulado);
  assert.equal(rBusca.status, 200);
  const corpo = await rBusca.json();
  assert.equal(corpo.origem, "llm");
  assert.deepEqual(corpo.filtro.generos, ["suspense"]);
  assert.ok(chamadas.includes("api.openai.com"));
  assert.ok(chamadas.includes("api.anthropic.com"));

  await flush();
  const rows = sqlite.prepare("SELECT provedor, modelo, status, erro_codigo, fallback_used, input_tokens, output_tokens FROM ia_telemetria ORDER BY id ASC").all();
  assert.equal(rows.length, 2);
  assert.equal(rows[0].provedor, "openai");
  assert.equal(rows[0].status, "erro");
  assert.equal(rows[0].erro_codigo, "http_5xx");
  assert.equal(rows[0].fallback_used, 0);

  assert.equal(rows[1].provedor, "anthropic");
  assert.equal(rows[1].status, "fallback");
  assert.equal(rows[1].erro_codigo, null);
  assert.equal(rows[1].fallback_used, 1);
  assert.equal(rows[1].input_tokens, 320);
  assert.equal(rows[1].output_tokens, 85);

  // Timeout no provedor primario -> status="timeout", erro_codigo="timeout" + fallback automatico.
  const ctxBox2 = criarCtx();
  const h2 = helpers({ t: Math.floor(Date.now() / 1000) + 10 }, ctxBox2.ctx);
  const fetchTimeout = async (url) => {
    const u = new URL(String(url));
    if (u.hostname === "api.openai.com") {
      const e = new Error("The operation was aborted due to timeout");
      e.name = "TimeoutError";
      throw e;
    }
    if (u.hostname === "api.anthropic.com") {
      return Response.json({
        content: [{ type: "text", text: JSON.stringify({ generos: ["comedia"], duracao_max: null, decada: null, parecido_com: null, tipo: "filme" }) }],
        usage: { input_tokens: 120, output_tokens: 45 },
      });
    }
    if (u.hostname === "api.themoviedb.org") {
      if (u.pathname.endsWith("/external_ids")) return Response.json({ id: 11, imdb_id: "tt0100011" });
      return Response.json({ results: [{ id: 11, title: "Comedia Teste", genre_ids: [35], release_date: "2020-01-01" }] });
    }
    return new Response("nao esperado", { status: 404 });
  };
  const rTimeout = await rotaFarolBusca(env, { id: "nuvio:conta-fb:1" }, { frase: "comedia leve" }, h2, limitar, fetchTimeout);
  assert.equal(rTimeout.status, 200);
  await ctxBox2.flush();
  const rows2 = sqlite.prepare("SELECT provedor, status, erro_codigo, fallback_used FROM ia_telemetria ORDER BY id ASC").all();
  assert.equal(rows2.length, 4);
  assert.equal(rows2[2].provedor, "openai");
  assert.equal(rows2[2].status, "timeout");
  assert.equal(rows2[2].erro_codigo, "timeout");
  assert.equal(rows2[3].provedor, "anthropic");
  assert.equal(rows2[3].status, "fallback");
  assert.equal(rows2[3].fallback_used, 1);
});

// ============================================================================
// 4. MOTOR DE CUSTOS, TARIFAS COM VIGENCIA, CACHE $0, UNAVAILABLE E ALERTAS
// ============================================================================

test("custos: cache_hit=1 custa $0 e 0 chamadas pagas; confirmed vs estimated vs unavailable (nunca 0 falso); alertas", async (t) => {
  const { DB } = criarBanco(t);
  const env = envBase(DB);
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };
  const agora = Math.floor(Date.now() / 1000);

  // Teste puro de calcularCustoEvento:
  const cCache = calcularCustoEvento({ provedor: "openai", modelo: "gpt-4o-mini", cache_hit: 1, input_tokens: 999999, output_tokens: 999999 }, {
    id: 1, moeda: "USD", cambio_brl: 5.8, unit_type: "tokens", tarifa_entrada: 10, tarifa_saida: 20, confianca: "confirmed",
  });
  assert.equal(cCache.cost_status, "confirmed");
  assert.equal(cCache.cost_usd, 0);
  assert.equal(cCache.cost_brl, 0);
  assert.equal(cCache.chamadas_pagas, 0);

  const cSemTarifa = calcularCustoEvento({ provedor: "openai", modelo: "desconhecido", cache_hit: 0, input_tokens: 500, output_tokens: 100 }, null);
  assert.equal(cSemTarifa.cost_status, "unavailable");
  assert.equal(cSemTarifa.cost_usd, null);
  assert.equal(cSemTarifa.cost_brl, null);

  const cSemTokens = calcularCustoEvento({ provedor: "openai", modelo: "gpt-4o-mini", cache_hit: 0, input_tokens: null, output_tokens: null }, {
    id: 1, moeda: "USD", cambio_brl: 5.8, unit_type: "tokens", tarifa_entrada: 0.15, tarifa_saida: 0.6, confianca: "confirmed",
  });
  assert.equal(cSemTokens.cost_status, "unavailable");
  assert.equal(cSemTokens.cost_brl, null);

  // Cria tarifa antiga encerrada + tarifa vigente confirmada + tarifa estimada.
  const rT1 = await reqAdmin(env, "/admin/api/tarifas", {
    method: "POST",
    headers: authHeader,
    body: {
      provedor: "openai", modelo: "gpt-4o-mini", moeda: "USD", cambio_brl: 5.0,
      unit_type: "tokens", tarifa_entrada: 1.0, tarifa_saida: 2.0, confianca: "confirmed",
      vigencia_inicio: agora - 86400 * 60, vigencia_fim: agora - 86400 * 10,
    },
  });
  assert.equal(rT1.status, 201);

  const rT2 = await reqAdmin(env, "/admin/api/tarifas", {
    method: "POST",
    headers: authHeader,
    body: {
      provedor: "openai", modelo: "gpt-4o-mini", moeda: "USD", cambio_brl: 5.0,
      unit_type: "tokens", tarifa_entrada: 2.0, tarifa_saida: 4.0, confianca: "confirmed",
      vigencia_inicio: agora - 86400 * 10,
    },
  });
  assert.equal(rT2.status, 201);

  const rT3 = await reqAdmin(env, "/admin/api/tarifas", {
    method: "POST",
    headers: authHeader,
    body: {
      provedor: "gemini", modelo: "gemini-2.5-flash", moeda: "USD", cambio_brl: 5.0,
      unit_type: "tokens", tarifa_entrada: 1.0, tarifa_saida: 1.0, confianca: "estimated",
      vigencia_inicio: agora - 86400 * 10,
    },
  });
  assert.equal(rT3.status, 201);

  // Evento historico dentro da vigencia da tarifa antiga (1.0 in / 2.0 out) usa a tarifa antiga!
  await gravarTelemetriaDireta(env, {
    ts: agora - 86400 * 30, ambiente: "dev", recurso: "farol_busca",
    provedor: "openai", modelo: "gpt-4o-mini", status: "ok",
    input_tokens: 1_000_000, output_tokens: 0,
  });
  const histRow = env.DB.prepare("SELECT cost_usd, cost_brl, cost_status FROM ia_telemetria WHERE ambiente = ?").bind("dev");
  const hist = await histRow.first();
  assert.equal(hist.cost_status, "confirmed");
  assert.equal(hist.cost_usd, 1); // tarifa antiga ($1/1M), nao a nova ($2/1M)!
  assert.equal(hist.cost_brl, 5);

  // Ambiente PROD com apenas 1 evento sem tarifa -> cost_brl DEVE ser null (unavailable), NUNCA 0!
  await gravarTelemetriaDireta(env, {
    ts: agora - 60,
    ambiente: "prod",
    recurso: "farol_busca",
    provedor: "openai",
    modelo: "modelo-sem-tarifa",
    status: "ok",
    input_tokens: 5000,
    output_tokens: 1000,
  });
  const rCustosProd = await reqAdmin(env, "/admin/api/custos?ambiente=prod", { headers: authHeader });
  assert.equal(rCustosProd.status, 200);
  const cProd = await rCustosProd.json();
  assert.equal(cProd.mes.cost_status, "unavailable");
  assert.equal(cProd.mes.custo_conhecido_brl, null);
  assert.equal(cProd.mes.custo_conhecido_usd, null);
  assert.equal(cProd.mes.eventos_indisponiveis, 1);
  assert.equal(cProd.mes.parcial, true);
  assert.equal(cProd.projecao.valor_brl, null);
  assert.equal(cProd.projecao.projecao_parcial, true);
  assert.equal(cProd.alertas.geral, "indisponivel");

  // Ambiente STAGING: 1 confirmed (R$ 10,00) + 1 estimated (R$ 5,00) + 2 cache_hits (R$ 0) + 1 unavailable.
  // Confirmed: (500k * 2 + 250k * 4) / 1e6 = 2.0 USD * 5.0 = R$ 10,00.
  await gravarTelemetriaDireta(env, {
    ts: agora - 120, ambiente: "staging", recurso: "farol_busca",
    provedor: "openai", modelo: "gpt-4o-mini", status: "ok",
    input_tokens: 500000, output_tokens: 250000,
  });
  // Estimated: (500k * 1 + 500k * 1) / 1e6 = 1.0 USD * 5.0 = R$ 5,00.
  await gravarTelemetriaDireta(env, {
    ts: agora - 90, ambiente: "staging", recurso: "farol_assistente",
    provedor: "gemini", modelo: "gemini-2.5-flash", status: "ok",
    input_tokens: 500000, output_tokens: 500000,
  });
  // 2 cache hits -> 0 chamadas pagas e R$ 0 marginal!
  await gravarTelemetriaDireta(env, {
    ts: agora - 60, ambiente: "staging", recurso: "traducao",
    provedor: "openai", modelo: "gpt-4o-mini", status: "ok", cache_hit: 1,
  });
  await gravarTelemetriaDireta(env, {
    ts: agora - 50, ambiente: "staging", recurso: "traducao",
    provedor: "openai", modelo: "gpt-4o-mini", status: "ok", cache_hit: 1,
  });
  // 1 unavailable (sem tarifa) -> marca parcial: true!
  await gravarTelemetriaDireta(env, {
    ts: agora - 40, ambiente: "staging", recurso: "selecao_fontes",
    provedor: "cloudflare", modelo: "sem-tarifa", status: "ok",
    input_tokens: 1000, output_tokens: 500,
  });

  // 1) Orcamento R$ 100/mes e R$ 100/dia -> gasto R$ 15 -> alerta "ok"
  await reqAdmin(env, "/admin/api/orcamento", {
    method: "PUT",
    headers: authHeader,
    body: { ambiente: "staging", orcamento_mensal_brl: 100, orcamento_diario_brl: 100, alerta_aviso_pct: 80, alerta_critico_pct: 100 },
  });
  let cStg = await (await reqAdmin(env, "/admin/api/custos?ambiente=staging", { headers: authHeader })).json();
  assert.equal(cStg.mes.custo_confirmado_brl, 10);
  assert.equal(cStg.mes.custo_estimado_brl, 5);
  assert.equal(cStg.mes.custo_conhecido_brl, 15);
  assert.equal(cStg.mes.chamadas_totais, 5);
  assert.equal(cStg.mes.chamadas_pagas, 3);
  assert.equal(cStg.mes.chamadas_cache, 2);
  assert.equal(cStg.mes.eventos_indisponiveis, 1);
  assert.equal(cStg.mes.parcial, true);
  assert.equal(cStg.projecao.projecao_parcial, true);
  assert.equal(cStg.alertas.geral, "ok");
  assert.equal(cStg.por_recurso.length, 7);

  // 2) Orcamento R$ 18/mes e R$ 18/dia -> gasto R$ 15 (83.33%) -> alerta "aviso"
  await reqAdmin(env, "/admin/api/orcamento", {
    method: "PUT",
    headers: authHeader,
    body: { ambiente: "staging", orcamento_mensal_brl: 18, orcamento_diario_brl: 18, alerta_aviso_pct: 80, alerta_critico_pct: 100 },
  });
  cStg = await (await reqAdmin(env, "/admin/api/custos?ambiente=staging", { headers: authHeader })).json();
  assert.equal(cStg.alertas.mensal.status, "aviso");
  assert.equal(cStg.alertas.geral, "aviso");

  // 3) Orcamento R$ 12/mes -> gasto R$ 15 (125%) -> alerta "critico"
  await reqAdmin(env, "/admin/api/orcamento", {
    method: "PUT",
    headers: authHeader,
    body: { ambiente: "staging", orcamento_mensal_brl: 12, orcamento_diario_brl: 12, alerta_aviso_pct: 80, alerta_critico_pct: 100 },
  });
  cStg = await (await reqAdmin(env, "/admin/api/custos?ambiente=staging", { headers: authHeader })).json();
  assert.equal(cStg.alertas.mensal.status, "critico");
  assert.equal(cStg.alertas.geral, "critico");
});

test("traducao: cache hit na rota real /v1/ia/traduzir gera telemetria com cache_hit=1 e custo $0", async (t) => {
  const { sqlite, DB } = criarBanco(t);
  const env = envBase(DB, { ADMIN_AMBIENTE: "dev" });
  const { ctx, flush } = criarCtx();
  const h = helpers({ t: Math.floor(Date.now() / 1000) }, ctx);

  // Habilita traducao explicitamente neste teste (invariante: traducao nasce desligada por padrao!).
  const rHabTrad = await reqAdmin(env, "/admin/api/config/traducao", {
    method: "PUT",
    headers: { authorization: `Bearer ${env.ADMIN_API_TOKEN}` },
    body: { ambiente: "dev", habilitado: true },
  });
  assert.equal(rHabTrad.status, 200);

  await reqAdmin(env, "/admin/api/tarifas", {
    method: "POST",
    headers: { authorization: `Bearer ${env.ADMIN_API_TOKEN}` },
    body: {
      provedor: "openai", modelo: "gpt-4o-mini", moeda: "USD", cambio_brl: 5.8,
      unit_type: "tokens", tarifa_entrada: 0.15, tarifa_saida: 0.6, confianca: "confirmed",
      vigencia_inicio: 1,
    },
  });

  const fetchLlm = async () => ({
    ok: true,
    json: async () => ({
      choices: [{ message: { content: JSON.stringify({ falas: { b1: "Ola mundo!" } }) } }],
      usage: { prompt_tokens: 1000, completion_tokens: 500 },
    }),
  });

  const pedido = {
    conjunto: "tr-cache-test",
    idioma_origem: "en",
    idioma_alvo: "pt-BR",
    titulo: "Exemplo",
    edicao_id: "ed1",
    impressao_arquivo: "aabbccddeeff0011",
    consentiu: true,
    blocos: [{ id: "b1", texto: "Hello world!" }],
  };

  // 1a chamada: miss -> LLM pago
  const r1 = await rotaIaTraduzir(env, { id: "nuvio:c:1" }, pedido, h, limitar, fetchLlm);
  assert.equal(r1.status, 200);
  assert.equal((await r1.json()).cache, 0);

  // 2a chamada: hit -> cache ($0 marginal)
  const r2 = await rotaIaTraduzir(env, { id: "nuvio:c:1" }, pedido, h, limitar, fetchLlm);
  assert.equal(r2.status, 200);
  assert.equal((await r2.json()).cache, 1);

  await flush();
  const linhas = sqlite.prepare("SELECT cache_hit, cost_status, cost_usd, cost_brl FROM ia_telemetria WHERE recurso = 'traducao' ORDER BY id ASC").all();
  assert.equal(linhas.length, 2);
  assert.equal(linhas[0].cache_hit, 0);
  assert.equal(linhas[0].cost_status, "confirmed");
  assert.ok(linhas[0].cost_brl > 0);
  assert.equal(linhas[1].cache_hit, 1);
  assert.equal(linhas[1].cost_status, "confirmed");
  assert.equal(linhas[1].cost_usd, 0);
  assert.equal(linhas[1].cost_brl, 0);
});

// ============================================================================
// 5. METRICA FAROL: "ESCOLHEU E ASSISTIU POR 10 MIN"
// ============================================================================

test("metrica Farol 10 min: rigor de 599.9s vs 600.0s em segmentos e tempo bruto, buffering/espera, origem explicita, dedup 1x/visita e unavailable sem 0%", async (t) => {
  const { DB } = criarBanco(t);
  const env = envBase(DB);
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };
  const hojeIso = new Date().toISOString().slice(0, 10);

  const recHome = (extra) => ({
    origem: "home_recomendacao",
    recomendacao_nova: true,
    ...extra,
  });

  const converteUnica = (rep) => {
    const res = agregarSessoesSinteticasParaTeste([
      {
        dia: hojeIso,
        versao_recomendador: "farol-v2.1",
        elegivel_home: true,
        visita_id: "check-unica",
        reproducoes: [rep],
      },
    ]);
    assert.equal(res.length, 1);
    assert.equal(res[0].visitas_elegiveis, 1);
    return res[0].visitas_sucesso_10min === 1;
  };

  // =========================================================================
  // 1) CAMINHO 1 (SEGMENTOS / INTERVALOS): ZERO arredondamento 599.9 -> 600
  // =========================================================================
  assert.equal(FAROL_MIN_SEGUNDOS_REAIS, 600);
  assert.equal(FAROL_MIN_MS_REAIS, 600_000);

  // 599.9s reais em segmentos -> NAO converte!
  const seg599_9 = recHome({
    segmentos: [{ tipo: "play", segundos: 599.9 }],
  });
  assert.equal(calcularMsReaisAssistidos(seg599_9), 599_900);
  assert.equal(calcularSegundosReaisAssistidos(seg599_9), 599.9);
  assert.equal(converteUnica(seg599_9), false);

  // 599.999s e 599.9999s reais em segmentos -> NAO convertem (nunca arredonda para cima)!
  assert.equal(converteUnica(recHome({ segmentos: [{ tipo: "play", segundos: 599.999 }] })), false);
  assert.equal(converteUnica(recHome({ segmentos: [{ tipo: "play", segundos: 599.9999 }] })), false);

  // 600.0s reais em segmentos -> CONVERTE!
  const seg600_0 = recHome({
    segmentos: [{ tipo: "play", segundos: 600.0 }],
  });
  assert.equal(calcularMsReaisAssistidos(seg600_0), 600_000);
  assert.equal(calcularSegundosReaisAssistidos(seg600_0), 600);
  assert.equal(converteUnica(seg600_0), true);

  // Somas fracionarias com risco de erro de ponto flutuante binario (0.1 + 0.2):
  assert.equal(
    calcularSegundosReaisAssistidos(recHome({
      segmentos: [
        { tipo: "play", segundos: 0.1 },
        { tipo: "play", segundos: 0.2 },
        { tipo: "assistido", segundos: 599.6 },
      ],
    })),
    599.9
  );
  assert.equal(
    converteUnica(recHome({
      segmentos: [
        { tipo: "play", segundos: 0.1 },
        { tipo: "play", segundos: 0.2 },
        { tipo: "assistido", segundos: 599.6 },
      ],
    })),
    false
  );
  assert.equal(
    converteUnica(recHome({
      segmentos: [
        { tipo: "play", segundos: 0.1 },
        { tipo: "play", segundos: 0.2 },
        { tipo: "assistido", segundos: 599.7 },
      ],
    })),
    true
  );

  // Mistura de segmentos com pausa, buffering, espera, carregamento, salto/seek, autoplay, retomada
  // e flags booleanas de exclusao: 900s brutos com 100s pausa + 80s buffering + 60s espera + 60.1s salto
  // = 599.9s reais -> NAO converte; ajustando para 600.0s reais -> CONVERTE!
  const misturaSegmentosNaoConverte = recHome({
    segmentos: [
      { tipo: "play", segundos: 300.0 },
      { tipo: "pausa", segundos: 100 },
      { tipo: "buffering", segundos: 80 },
      { tipo: "espera", segundos: 60 },
      { tipo: "salto", segundos: 60.1 },
      { tipo: "seek", segundos: 45 },
      { tipo: "carregamento", segundos: 25 },
      { tipo: "autoplay", segundos: 300 },
      { tipo: "retomada", segundos: 300 },
      { tipo: "play", segundos: 120, real: false },
      { tipo: "play", segundos: 120, autoplay: true },
      { tipo: "play", segundos: 120, retomada: true },
      { tipo: "play", segundos: 120, pausado: true },
      { tipo: "play", segundos: 120, buffering: true },
      { tipo: "play", segundos: 120, espera: true },
      { tipo: "play", segundos: 120, salto: true },
      { tipo: "assistido", segundos: 299.9 },
    ],
  });
  assert.equal(calcularSegundosReaisAssistidos(misturaSegmentosNaoConverte), 599.9);
  assert.equal(converteUnica(misturaSegmentosNaoConverte), false);

  const misturaSegmentosConverte = recHome({
    segmentos: [
      ...misturaSegmentosNaoConverte.segmentos.slice(0, -1),
      { tipo: "assistido", segundos: 300.0 },
    ],
  });
  assert.equal(calcularSegundosReaisAssistidos(misturaSegmentosConverte), 600);
  assert.equal(converteUnica(misturaSegmentosConverte), true);

  // Intervalos (inicio_s / fim_s): 600.0 - 0.1 = 599.9 -> NAO converte; 600.1 - 0.1 = 600.0 -> CONVERTE!
  assert.equal(
    converteUnica(recHome({ intervalos: [{ tipo: "play", inicio_s: 0.1, fim_s: 600.0 }] })),
    false
  );
  assert.equal(
    converteUnica(recHome({ intervalos: [{ tipo: "play", inicio_s: 0.1, fim_s: 600.1 }] })),
    true
  );

  // =========================================================================
  // 2) CAMINHO 2 (TEMPO BRUTO): ZERO arredondamento + desconto buffering/espera
  // =========================================================================
  // 599.9s efetivos -> NAO converte; 600.0s efetivos -> CONVERTE!
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_assistido_real_seg: 599.9 })), 599.9);
  assert.equal(converteUnica(recHome({ tempo_assistido_real_seg: 599.9 })), false);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_assistido_real_seg: 600.0 })), 600);
  assert.equal(converteUnica(recHome({ tempo_assistido_real_seg: 600.0 })), true);

  // Desconto explicito de buffering e espera (e carregamento):
  // 650s bruto - 50.1s buffering = 599.9s -> NAO converte!
  const brutoBuff599_9 = recHome({ tempo_total_s: 650, buffering_s: 50.1 });
  assert.equal(calcularSegundosReaisAssistidos(brutoBuff599_9), 599.9);
  assert.equal(converteUnica(brutoBuff599_9), false);

  // 650s bruto - 50.0s espera = 600.0s -> CONVERTE!
  const brutoEsp600_0 = recHome({ tempo_total_s: 650, espera_s: 50.0 });
  assert.equal(calcularSegundosReaisAssistidos(brutoEsp600_0), 600);
  assert.equal(converteUnica(brutoEsp600_0), true);

  // Aliases de buffering/espera/carregamento funcionam e NAO sofrem dupla contagem:
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 650, tempo_buffering_s: 50.1 })), 599.9);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 650, tempo_espera_s: 50.1 })), 599.9);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 650, carregamento_s: 50.1 })), 599.9);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 650, tempo_carregamento_s: 50.1 })), 599.9);
  assert.equal(
    calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 650, buffering_s: 50, tempo_buffering_s: 50 })),
    600
  );
  assert.equal(
    calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 650, espera_s: 50, tempo_espera_s: 50 })),
    600
  );

  // Desconto de pausas, saltos/seek, autoplay e retomadas (incluindo aliases):
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_seg: 720, tempo_pausa_seg: 240 })), 480);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 720, pausado_s: 120.1 })), 599.9);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_seg: 900, tempo_salto_seg: 360 })), 540);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 700, saltos_s: 100.1 })), 599.9);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 700, tempo_saltos_s: 100.1 })), 599.9);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 700, autoplay_s: 100.1 })), 599.9);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 700, tempo_autoplay_s: 100.1 })), 599.9);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 700, retomada_s: 100.1 })), 599.9);
  assert.equal(calcularSegundosReaisAssistidos(recHome({ tempo_total_s: 700, tempo_retomada_s: 100.1 })), 599.9);

  // Combinado bruto: 900s - 100s pausa - 80s buffering - 60s espera - 30s salto - 20s autoplay - 10.1s retomada = 599.9s -> NAO converte
  const brutoCombinadoNao = recHome({
    tempo_total_s: 900,
    pausa_s: 100,
    buffering_s: 80,
    espera_s: 60,
    salto_s: 30,
    autoplay_s: 20,
    retomada_s: 10.1,
  });
  assert.equal(calcularSegundosReaisAssistidos(brutoCombinadoNao), 599.9);
  assert.equal(converteUnica(brutoCombinadoNao), false);

  const brutoCombinadoSim = { ...brutoCombinadoNao, retomada_s: 10.0 };
  assert.equal(calcularSegundosReaisAssistidos(brutoCombinadoSim), 600);
  assert.equal(converteUnica(brutoCombinadoSim), true);

  // =========================================================================
  // 3) EVIDENCIA EXPLICITA DE ORIGEM E RECOMENDACAO NOVA NA HOME
  // =========================================================================
  assert.ok(ORIGENS_RECOMENDACAO_HOME_VALIDAS.includes("home_recomendacao"));
  assert.ok(ORIGENS_RECOMENDACAO_HOME_VALIDAS.includes("recomendacao_home"));
  assert.ok(ORIGENS_RECOMENDACAO_HOME_VALIDAS.includes("farol_home"));

  // Origem ausente / undefined / null / "" mesmo com 700s reais -> NAO converte!
  for (const repSemOrigem of [
    { recomendacao_nova: true, tempo_assistido_real_seg: 700 },
    { origem: undefined, recomendacao_nova: true, tempo_assistido_real_seg: 700 },
    { origem: null, recomendacao_nova: true, tempo_assistido_real_seg: 700 },
    { origem: "", recomendacao_nova: true, tempo_assistido_real_seg: 700 },
    { origem: "   ", recomendacao_nova: true, tempo_assistido_real_seg: 700 },
    { eh_recomendacao_home: true, recomendacao_nova: true, tempo_assistido_real_seg: 700 },
  ]) {
    assert.equal(ehEscolhaRecomendacaoNovaHome(repSemOrigem), false);
    assert.equal(calcularSegundosReaisAssistidos(repSemOrigem), 0);
    assert.equal(converteUnica(repSemOrigem), false);
  }

  // Origem fora da Home ("busca", "continuar_assistindo", "biblioteca", "detalhe", "retomada", "autoplay", "home") -> NAO converte!
  for (const origemInvalida of [
    "busca",
    "continuar_assistindo",
    "biblioteca",
    "detalhe",
    "retomada",
    "autoplay",
    "home",
  ]) {
    const repInvalida = { origem: origemInvalida, recomendacao_nova: true, tempo_assistido_real_seg: 700 };
    assert.equal(ehEscolhaRecomendacaoNovaHome(repInvalida), false, `origem ${origemInvalida} deve ser rejeitada`);
    assert.equal(calcularSegundosReaisAssistidos(repInvalida), 0);
    assert.equal(converteUnica(repInvalida), false);
  }

  // eh_retomada: true ou autoplay: true mesmo com origem "home_recomendacao" e 700s -> NAO converte!
  for (const repExcluida of [
    { origem: "home_recomendacao", recomendacao_nova: true, eh_retomada: true, tempo_assistido_real_seg: 700 },
    { origem: "home_recomendacao", recomendacao_nova: true, retomada: true, tempo_assistido_real_seg: 700 },
    { origem: "home_recomendacao", recomendacao_nova: true, autoplay: true, tempo_assistido_real_seg: 700 },
    { origem: "home_recomendacao", recomendacao_nova: true, eh_autoplay: true, tempo_assistido_real_seg: 700 },
    // Sem evidencia explicita de recomendacao nova (nem recomendacao_nova: true nem eh_retomada: false):
    { origem: "home_recomendacao", tempo_assistido_real_seg: 700 },
    // recomendacao_nova: false explicito mesmo com eh_retomada: false:
    { origem: "home_recomendacao", recomendacao_nova: false, eh_retomada: false, tempo_assistido_real_seg: 700 },
  ]) {
    assert.equal(ehEscolhaRecomendacaoNovaHome(repExcluida), false);
    assert.equal(calcularSegundosReaisAssistidos(repExcluida), 0);
    assert.equal(converteUnica(repExcluida), false);
  }

  // Origens validas + evidencia explicita de recomendacao nova + 600.0s reais -> CONVERTE!
  for (const repValida of [
    { origem: "home_recomendacao", recomendacao_nova: true, tempo_assistido_real_seg: 600.0 },
    { origem: "recomendacao_home", eh_retomada: false, tempo_assistido_real_seg: 600.0 },
    { origem: "farol_home", recomendacao_nova: true, segmentos: [{ tipo: "play", segundos: 600.0 }] },
  ]) {
    assert.equal(ehEscolhaRecomendacaoNovaHome(repValida), true);
    assert.equal(calcularSegundosReaisAssistidos(repValida), 600);
    assert.equal(converteUnica(repValida), true);
  }

  // =========================================================================
  // 4) DEDUP 1x POR VISITA, PRIVACIDADE, COMPARATIVO E UNAVAILABLE SEM 0%
  // =========================================================================
  const agregados = agregarSessoesSinteticasParaTeste([
    // Visita v1: assistiu 3 titulos recomendados >= 10 min -> conta NO MAXIMO 1x!
    {
      dia: hojeIso,
      versao_recomendador: "farol-v2.1",
      elegivel_home: true,
      visita_id: "v1",
      user_id: "nao-pode-sair",
      reproducoes: [
        recHome({ tempo_assistido_real_seg: 900 }),
        recHome({ tempo_assistido_real_seg: 1200 }),
        recHome({ tempo_assistido_real_seg: 650 }),
      ],
    },
    // Reenvio duplicado da mesma visita v1 -> continua contando 1 visita e 1 sucesso!
    {
      dia: hojeIso,
      versao_recomendador: "farol-v2.1",
      elegivel_home: true,
      visita_id: "v1",
      reproducoes: [recHome({ tempo_assistido_real_seg: 800 })],
    },
    // Visita v2: 12 min com 4 min pausados (8 min reais) + 650s com 50.1s buffering (599.9s)
    // + 20 min autoplay + 30 min retomada + 700s sem origem -> 0 sucesso!
    {
      dia: hojeIso,
      versao_recomendador: "farol-v2.1",
      elegivel_home: true,
      visita_id: "v2",
      reproducoes: [
        recHome({ tempo_total_seg: 720, tempo_pausa_seg: 240 }),
        recHome({ tempo_total_s: 650, buffering_s: 50.1 }),
        recHome({ eh_autoplay: true, tempo_assistido_real_seg: 1200 }),
        recHome({ eh_retomada: true, tempo_assistido_real_seg: 1800 }),
        { recomendacao_nova: true, tempo_assistido_real_seg: 700 },
      ],
    },
    // Visita v3: NAO elegivel a Home -> ignorada completamente!
    {
      dia: hojeIso,
      versao_recomendador: "farol-v2.1",
      elegivel_home: false,
      visita_id: "v3",
      reproducoes: [recHome({ tempo_assistido_real_seg: 1800 })],
    },
    // Versao base farol-v2.0: 4 visitas elegiveis, 1 sucesso (25%).
    { dia: hojeIso, versao_recomendador: "farol-v2.0", elegivel_home: true, visita_id: "b1", reproducoes: [recHome({ tempo_assistido_real_seg: 600 })] },
    { dia: hojeIso, versao_recomendador: "farol-v2.0", elegivel_home: true, visita_id: "b2", reproducoes: [recHome({ tempo_assistido_real_seg: 599.9 })] },
    { dia: hojeIso, versao_recomendador: "farol-v2.0", elegivel_home: true, visita_id: "b3", reproducoes: [{ origem: "busca", recomendacao_nova: true, tempo_assistido_real_seg: 900 }] },
    { dia: hojeIso, versao_recomendador: "farol-v2.0", elegivel_home: true, visita_id: "b4", reproducoes: [recHome({ tempo_total_seg: 900, tempo_salto_seg: 400 })] },
  ]);

  assert.equal(agregados.length, 2);
  const v20 = agregados.find((a) => a.versao_recomendador === "farol-v2.0");
  const v21 = agregados.find((a) => a.versao_recomendador === "farol-v2.1");
  assert.equal(v20.visitas_elegiveis, 4);
  assert.equal(v20.visitas_sucesso_10min, 1);
  assert.equal(v20.taxa_pct, 25);
  assert.equal(v21.visitas_elegiveis, 2);
  assert.equal(v21.visitas_sucesso_10min, 1);
  assert.equal(v21.taxa_pct, 50);

  // Definicao e lacuna mencionam explicitamente buffering/espera e origem explicita na Home (com acentuacao pt-BR):
  assert.ok(DEFINICAO_METRICA_FAROL.exclui.includes("buffering_espera"));
  assert.ok(DEFINICAO_METRICA_FAROL.exclui.includes("origem_ausente_ou_fora_da_home"));
  assert.ok(DEFINICAO_METRICA_FAROL.conta_somente.includes("origem explícita de recomendação nova na Home"));
  assert.ok(LACUNA_PRODUCAO_PADRAO.resumo.includes("Ainda não existem"));
  assert.ok(LACUNA_PRODUCAO_PADRAO.resumo.includes("produção"));
  assert.ok(LACUNA_PRODUCAO_PADRAO.resumo.includes("buffering/espera"));
  assert.ok(LACUNA_PRODUCAO_PADRAO.resumo.includes("origem explícita de recomendação nova na Home"));
  assert.ok(LACUNA_PRODUCAO_PADRAO.garantias.some((g) => g.includes("histórico individual é armazenado")));
  assert.ok(LACUNA_PRODUCAO_PADRAO.garantias.some((g) => g.includes("599,9s não converte")));
  assert.ok(LACUNA_PRODUCAO_PADRAO.garantias.some((g) => g.includes("alteração")));

  // Ausencia total de dado individual na saida e bloqueio na gravacao:
  const aggStr = JSON.stringify(agregados);
  assert.ok(!aggStr.includes("user_id") && !aggStr.includes("visita_id") && !aggStr.includes("nao-pode-sair"));

  const rProibido = await gravarAgregadoFarolAutorizado(env, {
    ambiente: "staging",
    dia: hojeIso,
    versao_recomendador: "farol-v2.1",
    visitas_elegiveis: 10,
    visitas_sucesso_10min: 5,
    autorizado: 1,
    user_id: "proibido",
  });
  assert.equal(rProibido.ok, false);

  // Sem dados autorizados em prod -> unavailable, taxa_pct: null, NUNCA 0%!
  // Mesmo gravando linha com autorizado=0, ela nao pode aparecer como dado disponivel.
  await gravarAgregadoFarolAutorizado(env, {
    ambiente: "prod",
    dia: hojeIso,
    versao_recomendador: "farol-v2.1",
    visitas_elegiveis: 50,
    visitas_sucesso_10min: 20,
    autorizado: 0,
  });
  const rProdVazio = await reqAdmin(env, "/admin/api/farol/metricas?ambiente=prod", { headers: authHeader });
  assert.equal(rProdVazio.status, 200);
  const dProd = await rProdVazio.json();
  assert.equal(dProd.status, "unavailable");
  assert.equal(dProd.taxa_pct, null);
  assert.equal(dProd.visitas_elegiveis, null);
  assert.equal(dProd.visitas_sucesso_10min, null);
  assert.equal(dProd.coleta_ativa, false);
  assert.ok(dProd.lacuna && dProd.lacuna.resumo.length > 10);
  assert.ok(dProd.definicao.exclui.includes("buffering_espera"));

  // Com agregados autorizados em staging -> available + comparativo v2.0 vs v2.1 (+25 p.p.):
  for (const ag of agregados) {
    const g = await gravarAgregadoFarolAutorizado(env, {
      ambiente: "staging",
      ...ag,
      autorizado: 1,
      origem_agregado: "sintetico",
    });
    assert.equal(g.ok, true);
  }
  const rStg = await reqAdmin(env, "/admin/api/farol/metricas?ambiente=staging&periodo=7d", { headers: authHeader });
  assert.equal(rStg.status, 200);
  const dStg = await rStg.json();
  assert.equal(dStg.status, "available");
  assert.equal(dStg.coleta_ativa, false);
  assert.equal(dStg.visitas_elegiveis, 6);
  assert.equal(dStg.visitas_sucesso_10min, 2);
  assert.equal(dStg.por_versao.length, 2);
  assert.equal(dStg.comparacao.versao_base, "farol-v2.0");
  assert.equal(dStg.comparacao.versao_atual, "farol-v2.1");
  assert.equal(dStg.comparacao.delta_pp, 25);
});

// ============================================================================
// 6. COFRE DE SEGREDOS WRITE-ONLY + AUDITORIA SANITIZADA
// ============================================================================

test("cofre de segredos: cadastro/rotacao/revogacao write-only jamais vazam o segredo em HTTP, DB ou auditoria", async (t) => {
  const { sqlite, DB } = criarBanco(t);
  const env = envBase(DB);
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };
  const segredoInicial = ["sk", "canario", "segredo", "inicial", "9988776655aabb"].join("-");
  const segredoRotacionado = ["sk", "canario", "segredo", "novo", "1122334455ccdd"].join("-");

  assert.equal(mascararSegredo(segredoInicial), "sk-...aabb");

  // 1. Cadastro write-only (POST /admin/api/chaves)
  const rCad = await reqAdmin(env, "/admin/api/chaves", {
    method: "POST",
    headers: authHeader,
    body: {
      ref_id: "vault://dev/openai/primary",
      rotulo: "Chave OpenAI Dev",
      valor: segredoInicial,
    },
  });
  assert.equal(rCad.status, 201);
  const txtCad = await rCad.text();
  assert.ok(!txtCad.includes(segredoInicial), "resposta POST nunca pode conter o segredo bruto");
  const dCad = JSON.parse(txtCad);
  assert.equal(dCad.chave.identificacao_mascarada, "sk-...aabb");
  assert.equal(dCad.chave.estado, "ativa");
  assert.equal(dCad.chave.slot, "primary");

  // 2. Rotacao write-only (PUT /admin/api/chaves/:ref/rotacionar)
  const refEnc = encodeURIComponent("vault://dev/openai/primary");
  const rRot = await reqAdmin(env, `/admin/api/chaves/${refEnc}/rotacionar`, {
    method: "PUT",
    headers: authHeader,
    body: { valor: segredoRotacionado },
  });
  assert.equal(rRot.status, 200);
  const txtRot = await rRot.text();
  assert.ok(!txtRot.includes(segredoInicial));
  assert.ok(!txtRot.includes(segredoRotacionado));
  const dRot = JSON.parse(txtRot);
  assert.equal(dRot.chave.versao, 2);
  assert.equal(dRot.chave.identificacao_mascarada, "sk-...ccdd");

  // 3. Listagem (GET /admin/api/chaves e GET /admin/api/segredos)
  const txtList = await (await reqAdmin(env, "/admin/api/chaves?ambiente=dev", { headers: authHeader })).text();
  assert.ok(!txtList.includes(segredoInicial));
  assert.ok(!txtList.includes(segredoRotacionado));

  // 4. Revogacao (DELETE /admin/api/chaves/:ref)
  const rDel = await reqAdmin(env, `/admin/api/chaves/${refEnc}`, {
    method: "DELETE",
    headers: authHeader,
  });
  assert.equal(rDel.status, 200);
  const dDel = await rDel.json();
  assert.equal(dDel.chave.estado, "revogada");

  // 5. Auditoria e todas as tabelas D1: ZERO ocorrencia dos segredos brutos!
  const txtAud = await (await reqAdmin(env, "/admin/api/auditoria?ambiente=dev", { headers: authHeader })).text();
  assert.ok(!txtAud.includes(segredoInicial));
  assert.ok(!txtAud.includes(segredoRotacionado));
  const aud = JSON.parse(txtAud);
  assert.ok(aud.itens.some((i) => i.acao === "cadastrar_segredo"));
  assert.ok(aud.itens.some((i) => i.acao === "rotacionar_segredo"));
  assert.ok(aud.itens.some((i) => i.acao === "revogar_segredo"));

  for (const { name } of sqlite.prepare("SELECT name FROM sqlite_schema WHERE type = 'table' AND name NOT LIKE 'sqlite_%'").all()) {
    const dump = JSON.stringify(sqlite.prepare(`SELECT * FROM "${name}"`).all());
    assert.ok(!dump.includes(segredoInicial), `segredo inicial vazou em ${name}`);
    assert.ok(!dump.includes(segredoRotacionado), `segredo rotacionado vazou em ${name}`);
  }

  // Redator recursivo da auditoria mascara chaves e padroes suspeitos.
  const redigido = sanitizarResumoAuditoria({
    apiKey: "segredo123",
    token: "abc",
    prompt: "fala privada",
    url_midia: "https://media.test/x.m3u8",
    nota: `erro com ${["sk", "proj", "abcd1234567890"].join("-")} e ${"AIza" + "SyD123456789012345"} e Bearer tokenlongo12345`,
    segredo_ref: "vault://dev/openai/primary",
    identificacao_mascarada: "sk-...ccdd",
  });
  assert.equal(redigido.apiKey, "[REDACTED]");
  assert.equal(redigido.token, "[REDACTED]");
  assert.equal(redigido.prompt, "[REDACTED]");
  assert.equal(redigido.url_midia, "[REDACTED]");
  assert.ok(!redigido.nota.includes("abcd1234567890"));
  assert.ok(!redigido.nota.includes("SyD12345"));
  assert.ok(!redigido.nota.includes("tokenlongo12345"));
  assert.equal(redigido.segredo_ref, "vault://dev/openai/primary");
  assert.equal(redigido.identificacao_mascarada, "sk-...ccdd");
});


// ============================================================================
// 6B. REGRESSOES DEVIN REVIEW R3: CONFIG INICIAL, COFRE, FALLBACK E SESSAO
// ============================================================================

test("[Review R3] primeiro save preserva provedor/modelo legado e fallback nao reusa chave primaria em outro provedor", async (t) => {
  const { sqlite, DB } = criarBanco(t);
  const env = envBase(DB, {
    ADMIN_AMBIENTE: "dev",
    FAROL_LLM_PROVEDOR: "anthropic",
    FAROL_LLM_MODELO: "claude-regressao-1",
  });
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };

  const rCfg = await reqAdmin(env, "/admin/api/config/farol_busca", {
    method: "PUT",
    headers: authHeader,
    body: {
      ambiente: "dev",
      timeout_ms: 5200,
      provedor_fallback: "gemini",
      modelo_fallback: "gemini-regressao-1",
    },
  });
  assert.equal(rCfg.status, 200);

  const rows = sqlite.prepare(
    "SELECT recurso, provedor_primario, modelo_primario FROM ia_admin_config WHERE ambiente = 'dev'"
  ).all();
  assert.equal(rows.length, 7);
  for (const row of rows) {
    assert.equal(row.provedor_primario, "anthropic", `${row.recurso} nao pode virar OpenAI por padrao`);
    assert.equal(row.modelo_primario, "claude-regressao-1", `${row.recurso} deve preservar o modelo legado`);
  }

  const semChaveFb = await resolverConfigRuntime(env, "farol_busca");
  assert.equal(semChaveFb.ok, true);
  assert.equal(semChaveFb.provedor, "anthropic");
  assert.equal(semChaveFb.fallback, null, "fallback gemini sem chave dedicada nao pode herdar a chave anthropic primaria");

  env.FAROL_LLM_FALLBACK_KEY = ["fallback", "gemini", "dedicado"].join("-");
  const comChaveFb = await resolverConfigRuntime(env, "farol_busca");
  assert.equal(comChaveFb.ok, true);
  assert.equal(comChaveFb.fallback?.provedor, "gemini");
  assert.equal(comChaveFb.fallback?.chave, env.FAROL_LLM_FALLBACK_KEY);
});

test("[Review R3] cofre rejeita duplicado/binding fora de IA e nao confirma rotacao Cloudflare sem persistencia", async (t) => {
  const { sqlite, DB } = criarBanco(t);
  const vault = new MemoryVaultAdapter();
  const env = envBase(DB, { VAULT_ADAPTER: vault });
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };
  const ref = "vault://dev/openai/primary";
  const valorInicial = ["valor", "inicial", "cofre"].join("-");

  const rCad = await reqAdmin(env, "/admin/api/chaves", {
    method: "POST",
    headers: authHeader,
    body: { ref_id: ref, valor: valorInicial },
  });
  assert.equal(rCad.status, 201);

  const rDup = await reqAdmin(env, "/admin/api/chaves", {
    method: "POST",
    headers: authHeader,
    body: { ref_id: ref },
  });
  assert.equal(rDup.status, 409);
  assert.equal(await vault.ler(ref), valorInicial, "cadastro duplicado nao pode sobrescrever o cofre");
  const metaDup = sqlite.prepare("SELECT estado, versao FROM ia_segredo_ref WHERE ref_id = ?").get(ref);
  assert.equal(metaDup.estado, "ativa");
  assert.equal(metaDup.versao, 1);

  const rTmdb = await reqAdmin(env, "/admin/api/chaves", {
    method: "POST",
    headers: authHeader,
    body: { ref_id: "vault://dev/openai/tmdb-indevido", binding_env: "TMDB_KEY" },
  });
  assert.equal(rTmdb.status, 400);
  assert.equal((await rTmdb.json()).erro, "binding_env invalido, reservado ou fora do escopo de IA");

  const valorAntigoCf = ["valor", "antigo", "cloudflare"].join("-");
  const valorNovoCf = ["valor", "novo", "cloudflare"].join("-");
  const refCf = "vault://dev/openai/cloudflare";
  sqlite.prepare(
    "INSERT INTO ia_segredo_ref (ref_id, ambiente, provedor, slot, rotulo, estado, identificacao_mascarada, binding_env, versao, atualizado_em, atualizado_por, rotacionado_em) " +
    "VALUES (?, 'dev', 'openai', 'cloudflare', 'Cloudflare teste', 'ativa', ?, 'IA_DEV_OPENAI_KEY', 1, 1, 'teste', NULL)"
  ).run(refCf, mascararSegredo(valorAntigoCf));

  const envCf = envBase(DB, {
    VAULT_ADAPTER: undefined,
    IA_DEV_OPENAI_KEY: valorAntigoCf,
  });
  const authCf = { authorization: `Bearer ${envCf.ADMIN_API_TOKEN}` };
  const refCfEnc = encodeURIComponent(refCf);

  const rRotCedo = await reqAdmin(envCf, `/admin/api/chaves/${refCfEnc}/rotacionar`, {
    method: "PUT",
    headers: authCf,
    body: { valor: valorNovoCf },
  });
  assert.equal(rRotCedo.status, 409);
  assert.equal((await rRotCedo.json()).erro, "rotacao_nao_persistida");
  const metaCedo = sqlite.prepare("SELECT versao, estado, identificacao_mascarada FROM ia_segredo_ref WHERE ref_id = ?").get(refCf);
  assert.equal(metaCedo.versao, 1);
  assert.equal(metaCedo.estado, "ativa");
  assert.equal(metaCedo.identificacao_mascarada, mascararSegredo(valorAntigoCf));

  envCf.IA_DEV_OPENAI_KEY = valorNovoCf;
  const rRotOk = await reqAdmin(envCf, `/admin/api/chaves/${refCfEnc}/rotacionar`, {
    method: "PUT",
    headers: authCf,
    body: { valor: valorNovoCf },
  });
  assert.equal(rRotOk.status, 200);
  const metaOk = sqlite.prepare("SELECT versao, estado, identificacao_mascarada FROM ia_segredo_ref WHERE ref_id = ?").get(refCf);
  assert.equal(metaOk.versao, 2);
  assert.equal(metaOk.estado, "ativa");
  assert.equal(metaOk.identificacao_mascarada, mascararSegredo(valorNovoCf));
});

test("[Review R3] troca de token invalida cookies daquela role mesmo com segredo de cookie dedicado", async (t) => {
  const { DB } = criarBanco(t);
  const env = envBase(DB, {
    ADMIN_COOKIE_SECRET: ["cookie", "secret", "teste"].join("-"),
  });

  const login = async (token, ator) => reqAdmin(env, "/admin/api/sessao", {
    method: "POST",
    body: { token, ator },
  });
  const cookieDe = async (resp) => (resp.headers.get("set-cookie") || "").split(";")[0];

  const rLoginAdmin = await login(env.ADMIN_API_TOKEN, "admin-inicial");
  assert.equal(rLoginAdmin.status, 200);
  const cookieAdmin = await cookieDe(rLoginAdmin);
  const rLoginViewer = await login(env.ADMIN_VIEWER_TOKEN, "viewer-inicial");
  assert.equal(rLoginViewer.status, 200);
  const cookieViewer = await cookieDe(rLoginViewer);

  env.ADMIN_API_TOKEN = ["novo", "token", "admin"].join("-");
  assert.equal((await reqAdmin(env, "/admin/api/sessao", { headers: { cookie: cookieAdmin } })).status, 401);
  assert.equal((await reqAdmin(env, "/admin/api/sessao", { headers: { cookie: cookieViewer } })).status, 200);

  env.ADMIN_VIEWER_TOKEN = ["novo", "token", "viewer"].join("-");
  assert.equal((await reqAdmin(env, "/admin/api/sessao", { headers: { cookie: cookieViewer } })).status, 401);

  const envSemViewer = envBase(DB);
  delete envSemViewer.ADMIN_VIEWER_TOKEN;
  delete envSemViewer.ADMIN_COOKIE_SECRET;
  const forjado = await emitirCookieSessaoAdmin(envSemViewer, { role: "viewer", ator: "forjado" });
  assert.equal(
    (await reqAdmin(envSemViewer, "/admin/api/sessao", { headers: { cookie: `nuvio_admin_sess=${forjado.valor}` } })).status,
    401,
    "sem token viewer nem segredo dedicado, cookie viewer com chave publica nao pode ser aceito"
  );
});

// ============================================================================
// 7. INVARIANTES IMUTAVEIS, TRADUCAO DESLIGADA POR PADRAO E CONSENTIMENTO
// ============================================================================

test("invariantes: traducao nasce desligada; tentar desativar invariantes retorna 400; consentiu=false bloqueado", async (t) => {
  const { DB } = criarBanco(t);
  const env = envBase(DB, { ADMIN_AMBIENTE: "staging" });
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };

  // 1. Ambiente novo -> traducao inicia desligada (habilitado=false, ativo=false)
  const rCfg = await reqAdmin(env, "/admin/api/config?ambiente=staging", { headers: authHeader });
  assert.equal(rCfg.status, 200);
  const dCfg = await rCfg.json();
  const trad = dCfg.recursos.find((r) => r.recurso === "traducao");
  assert.equal(trad.habilitado, false);
  assert.equal(trad.ativo, false);
  assert.equal(dCfg.invariantes.exigir_consentimento_perfil, true);
  assert.equal(dCfg.invariantes.preservar_escolha_manual, true);
  assert.equal(dCfg.invariantes.reproducao_sem_esperar_ia, true);
  assert.equal(dCfg.invariantes.coleta_conteudo_proibida, true);

  // Ao inicializar ambiente no D1, rotaIaTraduzir respeita traducao desligada (503) ate habilitar!
  await inicializarAmbienteConfig(env, "staging");
  const h = helpers({ t: 1796000000 });
  const pedidoTrad = {
    conjunto: "tr-desligada",
    idioma_origem: "en",
    idioma_alvo: "pt-BR",
    consentiu: true,
    blocos: [{ id: "b1", texto: "Hello" }],
  };
  const rTradDesligada = await rotaIaTraduzir(env, { id: "nuvio:c:1" }, pedidoTrad, h, limitar, async () => {
    throw new Error("nao deveria chamar LLM com traducao desligada");
  });
  assert.equal(rTradDesligada.status, 503);

  // 2. Tentativas de desativar qualquer invariante via PUT /admin/api/config -> 400!
  for (const tentativa of [
    { ambiente: "staging", recurso: "farol_busca", exigir_consentimento_perfil: false },
    { ambiente: "staging", recurso: "farol_busca", preservar_escolha_manual: false },
    { ambiente: "staging", recurso: "farol_busca", reproducao_sem_esperar_ia: false },
    { ambiente: "staging", recurso: "farol_busca", coleta_conteudo_proibida: false },
    { ambiente: "staging", recurso: "farol_busca", invariantes: { consentimento_perfil_obrigatorio: false } },
    { ambiente: "staging", recurso: "farol_busca", invariantes: { reproducao_nunca_espera_ia: false } },
  ]) {
    const rInv = await reqAdmin(env, "/admin/api/config", {
      method: "PUT",
      headers: authHeader,
      body: tentativa,
    });
    assert.equal(rInv.status, 400, JSON.stringify(tentativa));
    const erroInv = await rInv.json();
    assert.equal(erroInv.erro, "invariante_imutavel");
  }

  // Tentativa de enviar segredo bruto na config -> 400!
  const rSegBruto = await reqAdmin(env, "/admin/api/config/farol_busca", {
    method: "PUT",
    headers: authHeader,
    body: { ambiente: "staging", apiKey: ["sk", "nao", "pode"].join("-") },
  });
  assert.equal(rSegBruto.status, 400);

  // 3. consentiu === false bloqueado em selecao_fontes, escolha_legendas e traducao!
  const semConsentFontes = {
    conjunto: "f-cons",
    tipo: "filme",
    consentiu: false,
    capacidades: { resolucao_max: 2160 },
    rede: { vazao_mbps: 30, estavel: true },
    candidatas: [{ id: "f1", nome: "Filme.2160p" }],
  };
  const rF = await rotaIaFontes(env, { id: "nuvio:c:1" }, semConsentFontes, h, limitar, async () => {
    throw new Error("nao deveria chamar LLM sem consentimento");
  });
  assert.equal(rF.status, 400);

  const semConsentLeg = {
    conjunto: "l-cons",
    tipo: "filme",
    idioma_alvo: "pt-BR",
    consentiu: false,
    candidatas: [{ id: "l1", idioma: "pt-BR", versao: "WEB" }],
  };
  const rL = await rotaIaLegenda(env, { id: "nuvio:c:1" }, semConsentLeg, h, limitar, async () => {
    throw new Error("nao deveria chamar LLM sem consentimento");
  });
  assert.equal(rL.status, 400);

  const rT = await rotaIaTraduzir(env, { id: "nuvio:c:1" }, { ...pedidoTrad, consentiu: false }, h, limitar, async () => {
    throw new Error("nao deveria chamar LLM sem consentimento");
  });
  assert.equal(rT.status, 400);
});

// ============================================================================
// 8. SEED SINTETICO DETERMINISTICO (DEV, STAGING, PROD)
// ============================================================================

test("seed sintetico: popula dev (aviso >=80%), staging (ok), prod (unavailable + Farol unavailable)", async (t) => {
  const { DB } = criarBanco(t);
  const env = envBase(DB);
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };
  const agora = Math.floor(Date.now() / 1000);

  await semearDadosSinteticos(env, { agora, limparAntes: true });

  // DEV: custos em alerta "aviso" (>=80%), com parcial (modelo sem tarifa) e cache_hit ($0)
  const cDev = await (await reqAdmin(env, "/admin/api/custos?ambiente=dev", { headers: authHeader })).json();
  assert.equal(cDev.alertas.geral, "aviso");
  assert.ok(cDev.mes.chamadas_cache >= 2);
  assert.ok(cDev.mes.eventos_indisponiveis >= 1);
  assert.equal(cDev.mes.parcial, true);

  // STAGING: custos em alerta "ok"
  const cStg = await (await reqAdmin(env, "/admin/api/custos?ambiente=staging", { headers: authHeader })).json();
  assert.equal(cStg.alertas.geral, "ok");

  // PROD: sem gasto real -> unavailable (nunca 0 falso!)
  const cProd = await (await reqAdmin(env, "/admin/api/custos?ambiente=prod", { headers: authHeader })).json();
  assert.equal(cProd.mes.cost_status, "unavailable");
  assert.equal(cProd.mes.custo_conhecido_brl, null);
  assert.equal(cProd.alertas.geral, "indisponivel");

  // Farol 10 min: staging e dev com comparativo farol-v2.0 vs farol-v2.1; prod vazio (unavailable!)
  const fStg = await (await reqAdmin(env, "/admin/api/farol/metricas?ambiente=staging&periodo=30d", { headers: authHeader })).json();
  assert.equal(fStg.status, "available");
  assert.equal(fStg.coleta_ativa, false);
  assert.equal(fStg.por_versao.length, 2);
  assert.ok(fStg.comparacao.delta_pp > 0);

  const fProd = await (await reqAdmin(env, "/admin/api/farol/metricas?ambiente=prod&periodo=30d", { headers: authHeader })).json();
  assert.equal(fProd.status, "unavailable");
  assert.equal(fProd.taxa_pct, null);
  assert.equal(fProd.visitas_elegiveis, null);
  assert.ok(fProd.lacuna && fProd.lacuna.garantias.length >= 3);

  // Chaves mascaradas presentes sem segredos brutos; traducao desligada por padrao em prod
  const chaves = await (await reqAdmin(env, "/admin/api/chaves", { headers: authHeader })).json();
  assert.ok(chaves.chaves.length >= 5);
  const cfgProd = await (await reqAdmin(env, "/admin/api/config?ambiente=prod", { headers: authHeader })).json();
  assert.equal(cfgProd.recursos.find((r) => r.recurso === "traducao").habilitado, false);

  // Auditoria inicial presente
  const aud = await (await reqAdmin(env, "/admin/api/auditoria", { headers: authHeader })).json();
  assert.ok(aud.itens.length >= 3);
});

test("farol_assistente: emite telemetria nao-bloqueante para LLM (tokens) e para queda local ($0)", async (t) => {
  const { sqlite, DB } = criarBanco(t);
  const env = envBase(DB, { ADMIN_AMBIENTE: "dev", TMDB_KEY: "" });
  const ctxBox = criarCtx();
  const h = helpers({ t: Math.floor(Date.now() / 1000) }, ctxBox.ctx);

  const fetchLlm = async () => ({
    ok: true,
    json: async () => ({
      choices: [{
        message: {
          content: JSON.stringify({
            intencao: "responder_nuvio",
            titulo: "Vai Tocar",
            subtitulo: "Guia",
            blocos: [{ tipo: "texto", titulo: "Vai Tocar", corpo: "Ponto verde indica fonte pronta.", tags: ["Vai Tocar"] }],
            sugestoes: ["Abrir diagnostico"],
          }),
        },
      }],
      usage: { prompt_tokens: 210, completion_tokens: 95 },
    }),
  });

  // 1) Com consentimento -> chama LLM e registra tokens
  const rLlm = await rotaFarolAssistente(
    env,
    { id: "nuvio:conta-as:1" },
    { frase: "como funciona o vai tocar?", idioma: "pt-BR", consentiu: true },
    h,
    limitar,
    fetchLlm
  );
  assert.equal(rLlm.status, 200);
  assert.equal((await rLlm.json()).origem, "llm");

  // 2) Sem consentimento -> queda local deterministica com custo $0 (provedor="local")
  const rLocal = await rotaFarolAssistente(
    env,
    { id: "nuvio:conta-as:1" },
    { frase: "desligar dolby vision", idioma: "pt-BR", consentiu: false },
    h,
    limitar,
    fetchLlm
  );
  assert.equal(rLocal.status, 200);
  assert.equal((await rLocal.json()).origem, "local");

  await ctxBox.flush();
  const rows = sqlite.prepare(
    "SELECT recurso, provedor, modelo, status, input_tokens, output_tokens, cost_status, cost_brl FROM ia_telemetria ORDER BY id ASC"
  ).all();
  assert.equal(rows.length, 2);
  assert.equal(rows[0].recurso, "farol_assistente");
  assert.equal(rows[0].provedor, "openai");
  assert.equal(rows[0].input_tokens, 210);
  assert.equal(rows[0].output_tokens, 95);
  assert.equal(rows[1].recurso, "farol_assistente");
  assert.equal(rows[1].provedor, "local");
  assert.equal(rows[1].cost_status, "confirmed");
  assert.equal(rows[1].cost_brl, 0);
});

// ============================================================================
// 9. REGRESSOES DA REVISAO CODEX R2 (6 ACHADOS + RIGOR FAIL-CLOSED / RATE LIMIT)
// ============================================================================

test("[Codex P1] falha operacional de leitura no D1 em ia_admin_config e fail-closed (NUNCA reabilita via FAROL_LLM_KEY)", async (t) => {
  const { DB } = criarBanco(t);
  const envOk = envBase(DB, { ADMIN_AMBIENTE: "prod", FAROL_LLM_KEY: ["sk", "legada", "ativa", "9999"].join("-") });

  // 1) Ambiente sem linhas no D1 (inicializado=false, sem erro de banco):
  // - farol_busca usa legado FAROL_LLM_KEY
  // - traducao PERMANECE desligada ate liberacao explicita!
  const legBusca = await resolverConfigRuntime(envOk, "farol_busca");
  assert.equal(legBusca.ok, true);
  assert.equal(legBusca.modo, "legado");
  assert.equal(legBusca.habilitado, true);

  const legTrad = await resolverConfigRuntime(envOk, "traducao");
  assert.equal(legTrad.ok, false);
  assert.equal(legTrad.habilitado, false);
  assert.equal(legTrad.erro_codigo, "desligado");

  // 2) Erro operacional no D1 ao consultar ia_admin_config (com FAROL_LLM_KEY presente!):
  // DEVE falhar fechado (ok: false, habilitado: false, motivo: "erro_config_d1") para TODOS os recursos!
  const dbFalhandoConfig = {
    prepare(sql) {
      if (/ia_admin_config/i.test(sql)) {
        const errFn = async () => { throw new Error("D1_ERROR: service unavailable"); };
        return {
          bind: () => ({ first: errFn, all: errFn, run: errFn }),
          first: errFn,
          all: errFn,
          run: errFn,
        };
      }
      return DB.prepare(sql);
    },
    batch: (l) => DB.batch(l),
  };
  const envErroD1 = envBase(dbFalhandoConfig, {
    ADMIN_AMBIENTE: "prod",
    FAROL_LLM_KEY: ["sk", "legada", "jamais", "pode", "reabilitar"].join("-"),
  });

  for (const rec of ["farol_busca", "farol_assistente", "selecao_fontes", "escolha_legendas", "traducao"]) {
    const r = await resolverConfigRuntime(envErroD1, rec);
    assert.equal(r.ok, false, `recurso ${rec} deve falhar fechado em erro D1`);
    assert.equal(r.habilitado, false, `recurso ${rec} deve ter habilitado=false em erro D1`);
    assert.equal(r.motivo, "erro_config_d1");
    assert.equal(r.erro_codigo, "erro_config_d1");
  }

  // Confirma que a rota real de traducao e de selecao_fontes bloqueia o LLM sem chamar fetch!
  let fetchChamado = 0;
  const fetchProibido = async () => { fetchChamado++; throw new Error("fetch LLM jamais pode ser chamado em erro D1"); };
  const h = helpers({ t: 1796005000 });
  const rTrad = await rotaIaTraduzir(envErroD1, { id: "nuvio:c:1" }, {
    conjunto: "tr-erro-d1",
    idioma_origem: "en",
    idioma_alvo: "pt-BR",
    consentiu: true,
    blocos: [{ id: "b1", texto: "Hello" }],
  }, h, limitar, fetchProibido);
  assert.equal(rTrad.status, 503);

  const rBusca = await rotaFarolBusca(envErroD1, { id: "nuvio:c:1" }, { frase: "suspense" }, h, limitar, fetchProibido);
  assert.equal(rBusca.status, 503);
  assert.equal(fetchChamado, 0);
});

test("[Codex P2] invalidacao imediata do cache de runtime ao salvar configuracao (sem esperar TTL 15s)", async (t) => {
  const { DB } = criarBanco(t);
  const env = envBase(DB, { ADMIN_AMBIENTE: "dev" });
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };

  // Inicializa e garante farol_busca ativo -> popula cache runtime sob chave "dev:farol_busca".
  await inicializarAmbienteConfig(env, "dev");
  const antes = await resolverConfigRuntime(env, "farol_busca");
  assert.equal(antes.ok, true);
  assert.equal(antes.habilitado, true);

  // Salva habilitado: false pelo endpoint admin.
  const rOff = await reqAdmin(env, "/admin/api/config/farol_busca", {
    method: "PUT",
    headers: authHeader,
    body: { ambiente: "dev", habilitado: false },
  });
  assert.equal(rOff.status, 200);

  // Na linha seguinte (0ms de espera): cache DEVE estar invalidado e retornar habilitado: false / ok: false!
  const depoisOff = await resolverConfigRuntime(env, "farol_busca");
  assert.equal(depoisOff.ok, false);
  assert.equal(depoisOff.habilitado, false);
  assert.equal(depoisOff.erro_codigo, "desligado");

  // Reabilita imediatamente -> tambem reflete na linha seguinte!
  const rOn = await reqAdmin(env, "/admin/api/config/farol_busca", {
    method: "PUT",
    headers: authHeader,
    body: { ambiente: "dev", habilitado: true },
  });
  assert.equal(rOn.status, 200);
  const depoisOn = await resolverConfigRuntime(env, "farol_busca");
  assert.equal(depoisOn.ok, true);
  assert.equal(depoisOn.habilitado, true);
});

test("[Codex P2] POST /admin/api/tarifas rejeita ausentes/null/vazios (400) e aceita 0 numerico explicito (201)", async (t) => {
  const { DB } = criarBanco(t);
  const env = envBase(DB);
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };

  // Todos os payloads sem tarifa explicita devem retornar 400 (NUNCA virar 0 via Number(null/""/false)!).
  const invalidos = [
    { provedor: "openai", modelo: "gpt-sem-tarifa" },
    { provedor: "openai", modelo: "gpt-null", tarifa_entrada: null, tarifa_saida: null },
    { provedor: "openai", modelo: "gpt-vazio", tarifa_entrada: "", tarifa_saida: "" },
    { provedor: "openai", modelo: "gpt-parcial", tarifa_entrada: 0.15 },
    { provedor: "openai", modelo: "gpt-bool", tarifa_entrada: false, tarifa_saida: false },
    { provedor: "openai", modelo: "gpt-negativo", tarifa_entrada: -0.1, tarifa_saida: 0.5 },
    { provedor: "deepl", modelo: "deepl-sem-unid", unit_type: "chars" },
    { provedor: "deepl", modelo: "deepl-null", unit_type: "chars", tarifa_unidade: null },
    { provedor: "deepl", modelo: "deepl-vazio", unit_type: "chars", tarifa_unidade: "" },
    { provedor: "cloudflare", modelo: "req-sem-unid", unit_type: "requests", tarifa_unidade: null },
  ];
  for (const corpo of invalidos) {
    const r = await reqAdmin(env, "/admin/api/tarifas", {
      method: "POST",
      headers: authHeader,
      body: corpo,
    });
    assert.equal(r.status, 400, `esperava 400 para ${JSON.stringify(corpo)}`);
  }

  // Zero numerico explicito (provedor gratuito confirmado) -> 201!
  const rZeroTok = await reqAdmin(env, "/admin/api/tarifas", {
    method: "POST",
    headers: authHeader,
    body: {
      provedor: "openai",
      modelo: "modelo-gratuito-tokens",
      unit_type: "tokens",
      tarifa_entrada: 0,
      tarifa_saida: 0,
      confianca: "confirmed",
    },
  });
  assert.equal(rZeroTok.status, 201);
  const dZeroTok = await rZeroTok.json();
  assert.equal(dZeroTok.tarifa.tarifa_entrada, 0);
  assert.equal(dZeroTok.tarifa.tarifa_saida, 0);

  const rZeroUnid = await reqAdmin(env, "/admin/api/tarifas", {
    method: "POST",
    headers: authHeader,
    body: {
      provedor: "deepl",
      modelo: "deepl-free-v2",
      unit_type: "chars",
      tarifa_unidade: 0,
      confianca: "confirmed",
    },
  });
  assert.equal(rZeroUnid.status, 201);
  const dZeroUnid = await rZeroUnid.json();
  assert.equal(dZeroUnid.tarifa.tarifa_unidade, 0);
});

test("[Codex P2] D1 indisponivel em GET /admin/api/custos e /admin/api/visao-geral retorna unavailable/null e alerta indisponivel", async (t) => {
  const { DB } = criarBanco(t);
  const dbComErroTelemetria = {
    prepare(sql) {
      if (/ia_telemetria/i.test(sql)) {
        const errFn = async () => { throw new Error("D1_ERROR: database unavailable"); };
        return {
          bind: () => ({ first: errFn, all: errFn, run: errFn }),
          first: errFn,
          all: errFn,
          run: errFn,
        };
      }
      return DB.prepare(sql);
    },
    batch: (l) => DB.batch(l),
  };
  const env = envBase(dbComErroTelemetria);
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };

  // GET /admin/api/custos -> unavailable, banco_indisponivel=true, custos null e alertas "indisponivel" (JAMAIS $0 ok!)
  const rCustos = await reqAdmin(env, "/admin/api/custos?ambiente=dev", { headers: authHeader });
  assert.equal(rCustos.status, 200);
  const c = await rCustos.json();
  assert.equal(c.status, "unavailable");
  assert.equal(c.banco_indisponivel, true);
  assert.equal(c.hoje.cost_status, "unavailable");
  assert.equal(c.hoje.custo_conhecido_brl, null);
  assert.equal(c.hoje.custo_conhecido_usd, null);
  assert.equal(c.hoje.chamadas_pagas, null);
  assert.equal(c.mes.cost_status, "unavailable");
  assert.equal(c.mes.custo_conhecido_brl, null);
  assert.equal(c.mes.custo_conhecido_usd, null);
  assert.equal(c.mes.chamadas_pagas, null);
  assert.equal(c.projecao.status, "unavailable");
  assert.equal(c.projecao.valor_brl, null);
  assert.equal(c.projecao.valor_usd, null);
  assert.equal(c.projecao.custo_projetado_brl, null);
  assert.equal(c.projecao.custo_projetado_usd, null);
  assert.equal(c.projecao.parcial, true);
  assert.equal(c.alertas.geral, "indisponivel");
  assert.equal(c.alertas.diario, "indisponivel");
  assert.equal(c.alertas.mensal, "indisponivel");
  assert.equal(c.alertas.projecao, "indisponivel");

  // GET /admin/api/visao-geral -> unavailable, banco_indisponivel=true, KPIs null (JAMAIS 0 falso!)
  const rVisao = await reqAdmin(env, "/admin/api/visao-geral?ambiente=dev", { headers: authHeader });
  assert.equal(rVisao.status, 200);
  const v = await rVisao.json();
  assert.equal(v.status, "unavailable");
  assert.equal(v.banco_indisponivel, true);
  assert.equal(v.kpis.chamadas_totais, null);
  assert.equal(v.kpis.chamadas_pagas, null);
  assert.equal(v.kpis.sucessos, null);
  assert.equal(v.kpis.erros, null);
  assert.equal(v.kpis.custo_conhecido_brl, null);
  assert.ok(typeof v.mensagem === "string" && v.mensagem.length > 10);
});

test("[Codex P2] Farol 10 min consolida intervalos sobrepostos (sweep-line), subtrai buffering sobreposto e dedupa id/seq", () => {
  const recHome = (extra) => ({
    origem: "home_recomendacao",
    recomendacao_nova: true,
    ...extra,
  });
  const converte = (rep) => {
    const res = agregarSessoesSinteticasParaTeste([{
      dia: "2026-12-15",
      versao_recomendador: "farol-v2.1",
      elegivel_home: true,
      visita_id: "v-overlap",
      reproducoes: [rep],
    }]);
    return res[0].visitas_sucesso_10min === 1;
  };

  // 1) Dois registros identicos [0, 300] + [0, 300] => 300 s (NAO converte!)
  const dup = recHome({
    segmentos: [
      { tipo: "play", inicio: 0, fim: 300 },
      { tipo: "play", inicio: 0, fim: 300 },
    ],
  });
  assert.equal(calcularSegundosReaisAssistidos(dup), 300);
  assert.equal(converte(dup), false);

  // 2) Sobreposicao parcial [0, 400] + [200, 600] => 600 s (CONVERTE!)
  const parcial600 = recHome({
    intervalos: [
      { tipo: "play", inicio: 0, fim: 400 },
      { tipo: "play", inicio: 200, fim: 600 },
    ],
  });
  assert.equal(calcularSegundosReaisAssistidos(parcial600), 600);
  assert.equal(converte(parcial600), true);

  // 3) Sobreposicao parcial [0, 400] + [200, 599.9] => 599.9 s (NAO converte!)
  const parcial599_9 = recHome({
    intervalos: [
      { tipo: "play", start: 0, end: 400 },
      { tipo: "play", start: 200, end: 599.9 },
    ],
  });
  assert.equal(calcularSegundosReaisAssistidos(parcial599_9), 599.9);
  assert.equal(converte(parcial599_9), false);

  // 4) Intervalo [0, 650] com buffering sobreposto [100, 150.1] => 599.9 s (NAO converte!)
  const comBuffNao = recHome({
    segmentos: [
      { tipo: "play", inicio_s: 0, fim_s: 650 },
      { tipo: "buffering", inicio_s: 100, fim_s: 150.1 },
    ],
  });
  assert.equal(calcularSegundosReaisAssistidos(comBuffNao), 599.9);
  assert.equal(converte(comBuffNao), false);

  // 5) Intervalo [0, 650] com buffering sobreposto [100, 150.0] => 600 s (CONVERTE!)
  const comBuffSim = recHome({
    segmentos: [
      { tipo: "play", inicio_s: 0, fim_s: 650 },
      { tipo: "buffering", inicio_s: 100, fim_s: 150.0 },
    ],
  });
  assert.equal(calcularSegundosReaisAssistidos(comBuffSim), 600);
  assert.equal(converte(comBuffSim), true);

  // 6) Segmentos somente com duracao_s rejeitam duplicatas com mesmo id/seq!
  const dupId = recHome({
    segmentos: [
      { id: "seg-1", tipo: "play", duracao_s: 350 },
      { id: "seg-1", tipo: "play", duracao_s: 350 },
      { seq: 2, tipo: "play", duracao_s: 200 },
      { seq: 2, tipo: "play", duracao_s: 200 },
    ],
  });
  assert.equal(calcularSegundosReaisAssistidos(dupId), 550);
  assert.equal(converte(dupId), false);
});

test("[Codex P2] fiscalizacao efetiva de limite_rpm e limite_tpm em primario e fallback (cache hits nao consomem)", async (t) => {
  resetarLimitesTaxaParaTeste();
  t.after(() => resetarLimitesTaxaParaTeste());

  const { sqlite, DB } = criarBanco(t);
  const vault = new MemoryVaultAdapter();
  const env = envBase(DB, { VAULT_ADAPTER: vault, ADMIN_AMBIENTE: "dev" });
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };

  // 1) Configura limite_rpm: 2 em farol_busca e confirma exposicao no resolvedor!
  const rRpmCfg = await reqAdmin(env, "/admin/api/config/farol_busca", {
    method: "PUT",
    headers: authHeader,
    body: {
      ambiente: "dev",
      habilitado: true,
      provedor_primario: "openai",
      modelo_primario: "gpt-4o-mini",
      limite_rpm: 2,
      limite_tpm: 100000,
    },
  });
  assert.equal(rRpmCfg.status, 200);
  const cfgRpm = await resolverConfigRuntime(env, "farol_busca");
  assert.equal(cfgRpm.ok, true);
  assert.equal(cfgRpm.limite_rpm, 2);
  assert.equal(cfgRpm.limite_tpm, 100000);

  let chamadasFetchRpm = 0;
  const fetchRpm = async () => {
    chamadasFetchRpm++;
    return Response.json({
      choices: [{ message: { content: JSON.stringify({ ok: true }) } }],
      usage: { prompt_tokens: 10, completion_tokens: 5 },
    });
  };
  const ctxBox1 = criarCtx();
  const agoraFix = () => 1796100000;

  const r1 = await executarLlm({ env, ctx: ctxBox1.ctx, cfg: cfgRpm, recurso: "farol_busca", sistema: "s", usuario: "u1", agora: agoraFix, fetchFn: fetchRpm });
  const r2 = await executarLlm({ env, ctx: ctxBox1.ctx, cfg: cfgRpm, recurso: "farol_busca", sistema: "s", usuario: "u2", agora: agoraFix, fetchFn: fetchRpm });
  const r3 = await executarLlm({ env, ctx: ctxBox1.ctx, cfg: cfgRpm, recurso: "farol_busca", sistema: "s", usuario: "u3", agora: agoraFix, fetchFn: fetchRpm });

  assert.equal(r1.ok, true);
  assert.equal(r2.ok, true);
  assert.equal(r3.ok, false);
  assert.equal(r3.status, 429);
  assert.equal(r3.erro_codigo, "limite_rpm_excedido");
  assert.equal(r3.esperaS, 60);
  assert.equal(chamadasFetchRpm, 2, "3a chamada bloqueada por RPM nao pode atingir o fetch do provedor");

  await ctxBox1.flush();
  const rowRpmBlock = sqlite.prepare(
    "SELECT status, erro_codigo, cost_status, cost_brl FROM ia_telemetria WHERE erro_codigo = 'limite_rpm_excedido'"
  ).get();
  assert.ok(rowRpmBlock, "bloqueio de RPM deve registrar telemetria");
  assert.equal(rowRpmBlock.status, "erro");
  assert.equal(rowRpmBlock.cost_status, "confirmed");
  assert.equal(rowRpmBlock.cost_brl, 0);

  // 2) Configura limite_tpm: 100 com primario + fallback em selecao_fontes:
  // Primario retorna resposta invalida consumindo 110 tokens -> fallback DEVE ser bloqueado com limite_tpm_excedido!
  await reqAdmin(env, "/admin/api/chaves", {
    method: "POST",
    headers: authHeader,
    body: { ref_id: "vault://dev/anthropic/fb-tpm", valor: ["sk", "ant", "tpm", "sintetico", "5555"].join("-") },
  });
  const rTpmCfg = await reqAdmin(env, "/admin/api/config/selecao_fontes", {
    method: "PUT",
    headers: authHeader,
    body: {
      ambiente: "dev",
      habilitado: true,
      provedor_primario: "openai",
      modelo_primario: "gpt-4o-mini",
      provedor_fallback: "anthropic",
      modelo_fallback: "claude-haiku-4-5-20251001",
      segredo_fallback_ref: "vault://dev/anthropic/fb-tpm",
      limite_rpm: 20,
      limite_tpm: 100,
    },
  });
  assert.equal(rTpmCfg.status, 200);
  const cfgTpm = await resolverConfigRuntime(env, "selecao_fontes");
  assert.equal(cfgTpm.ok, true);
  assert.equal(cfgTpm.limite_tpm, 100);
  assert.ok(cfgTpm.fallback);

  const hostsChamados = [];
  const fetchTpm = async (url) => {
    const host = new URL(String(url)).hostname;
    hostsChamados.push(host);
    return Response.json({
      choices: [{ message: { content: "{invalido" } }],
      usage: { prompt_tokens: 70, completion_tokens: 40 }, // 110 tokens >= 100!
    });
  };
  const ctxBox2 = criarCtx();
  const rTpm1 = await executarLlm({
    env,
    ctx: ctxBox2.ctx,
    cfg: cfgTpm,
    recurso: "selecao_fontes",
    sistema: "s",
    usuario: "u",
    validar: () => ({ ok: false, status: 422 }),
    agora: agoraFix,
    fetchFn: fetchTpm,
  });
  assert.equal(rTpm1.ok, false);
  assert.equal(rTpm1.status, 429);
  assert.equal(rTpm1.erro_codigo, "limite_tpm_excedido");
  assert.equal(rTpm1.esperaS, 60);
  assert.equal(rTpm1.fallback_used, true);
  assert.deepEqual(hostsChamados, ["api.openai.com"], "fallback bloqueado por TPM nao pode chamar api.anthropic.com");

  // Proxima chamada tambem e bloqueada antes do primario sem atingir fetch!
  const rTpm2 = await executarLlm({
    env,
    ctx: ctxBox2.ctx,
    cfg: cfgTpm,
    recurso: "selecao_fontes",
    sistema: "s",
    usuario: "u2",
    agora: agoraFix,
    fetchFn: fetchTpm,
  });
  assert.equal(rTpm2.ok, false);
  assert.equal(rTpm2.erro_codigo, "limite_tpm_excedido");
  assert.equal(rTpm2.esperaS, 60);
  assert.deepEqual(hostsChamados, ["api.openai.com"]);

  await ctxBox2.flush();
  const rowsTpmBlock = sqlite.prepare(
    "SELECT status, erro_codigo, cost_status, cost_brl, fallback_used FROM ia_telemetria WHERE erro_codigo = 'limite_tpm_excedido' ORDER BY id ASC"
  ).all();
  assert.equal(rowsTpmBlock.length, 2);
  assert.equal(rowsTpmBlock[0].fallback_used, 1);
  assert.equal(rowsTpmBlock[0].cost_status, "confirmed");
  assert.equal(rowsTpmBlock[0].cost_brl, 0);
  assert.equal(rowsTpmBlock[1].fallback_used, 0);

  // 3) Cache hit em traducao NAO consome RPM/TPM (mesmo com limite_rpm: 1)!
  await reqAdmin(env, "/admin/api/config/traducao", {
    method: "PUT",
    headers: authHeader,
    body: { ambiente: "dev", habilitado: true, limite_rpm: 1, limite_tpm: 100000 },
  });
  const ctxBox3 = criarCtx();
  const hTrad = helpers({ t: 1796100000 }, ctxBox3.ctx);
  let tradFetchCalls = 0;
  const fetchTrad = async () => {
    tradFetchCalls++;
    return Response.json({
      choices: [{ message: { content: JSON.stringify({ falas: { b1: "Oi" } }) } }],
      usage: { prompt_tokens: 20, completion_tokens: 10 },
    });
  };
  const pedTrad = {
    conjunto: "tr-rpm-cache",
    idioma_origem: "en",
    idioma_alvo: "pt-BR",
    consentiu: true,
    blocos: [{ id: "b1", texto: "Hi" }],
  };
  const rt1 = await rotaIaTraduzir(env, { id: "nuvio:c:1" }, pedTrad, hTrad, limitar, fetchTrad);
  assert.equal(rt1.status, 200);
  assert.equal((await rt1.json()).cache, 0);
  // 2a chamada identica bate no cache -> 200 mesmo com limite_rpm=1 ja esgotado!
  const rt2 = await rotaIaTraduzir(env, { id: "nuvio:c:1" }, pedTrad, hTrad, limitar, fetchTrad);
  assert.equal(rt2.status, 200);
  assert.equal((await rt2.json()).cache, 1);
  // 3a chamada diferente (miss) -> bloqueada por limite_rpm_excedido (429) sem chamar fetch!
  const rt3 = await rotaIaTraduzir(env, { id: "nuvio:c:1" }, { ...pedTrad, conjunto: "tr-rpm-miss", blocos: [{ id: "b1", texto: "Bye" }] }, hTrad, limitar, fetchTrad);
  assert.equal(rt3.status, 429);
  assert.equal(rt3.headers.get("Retry-After"), "60");
  assert.equal(tradFetchCalls, 1);


  // A primeira chamada sai da janela antes da segunda. O RPM volta aos 60s,
  // mas os 15 tokens da segunda ainda ocupam a cota de 15 até os 77s.
  const ctxDupla = criarCtx();
  resetarLimitesTaxaParaTeste();
  const dupla = (s, limite_tpm) => executarLlm({
    env, ctx: ctxDupla.ctx, cfg: { ...cfgRpm, limite_tpm }, recurso: "farol_busca",
    sistema: "s", usuario: "janela", agora: () => agoraFix() + s, fetchFn: fetchRpm,
  });
  assert.equal((await dupla(0, 100)).ok, true);
  assert.equal((await dupla(17, 100)).ok, true);
  assert.equal((await dupla(25, 15)).esperaS, 52);
  assert.equal((await dupla(60, 15)).esperaS, 17);
  assert.equal((await dupla(77, 15)).ok, true);
  await ctxDupla.flush();
});

test("banco fora do ar: config, chaves, tarifas e auditoria avisam em vez de devolver padrao ou lista vazia, e nada e gravado", async (t) => {
  const { DB, sqlite } = criarBanco(t);
  const env = envBase(DB);
  const authHeader = { authorization: `Bearer ${env.ADMIN_API_TOKEN}` };
  const put = (caminho, corpo, alvo = env) => reqAdmin(alvo, caminho, {
    method: "PUT", headers: { ...authHeader, "content-type": "application/json" }, body: JSON.stringify(corpo),
  });
  assert.equal((await put("/admin/api/config/farol_busca", { ambiente: "dev", timeout_ms: 7777, limite_rpm: 11 })).status, 200);

  // So a leitura falha: a escrita funcionaria, que e o caso em que padroes apagariam valores reais.
  const envFora = envBase({
    prepare(sql) {
      if (!/^\s*SELECT/i.test(sql)) return DB.prepare(sql);
      const falhar = async () => { throw new Error("D1_ERROR: database unavailable"); };
      const st = { first: falhar, all: falhar, run: falhar };
      return { ...st, bind: () => st };
    },
    batch: (l) => DB.batch(l),
  });

  for (const [rota, campo] of [
    ["/admin/api/config?ambiente=dev", "recursos"],
    ["/admin/api/segredos?ambiente=dev", "segredos"],
    ["/admin/api/tarifas", "tarifas"],
    ["/admin/api/auditoria", "itens"],
  ]) {
    const resp = await reqAdmin(envFora, rota, { headers: authHeader });
    assert.equal(resp.status, 200, rota);
    const dados = await resp.json();
    assert.equal(dados.banco_indisponivel, true, rota);
    assert.equal(dados.status, "unavailable", rota);
    assert.deepEqual(dados[campo], [], rota);
  }

  for (const [rota, corpo] of [
    ["/admin/api/config/farol_busca", { ambiente: "dev", limite_rpm: 22 }],
    ["/admin/api/orcamento", { ambiente: "dev", orcamento_mensal_brl: 99 }],
  ]) {
    const resp = await put(rota, corpo, envFora);
    assert.equal(resp.status, 503, rota);
    assert.equal((await resp.json()).erro, "banco_indisponivel", rota);
  }
  const linha = sqlite.prepare("SELECT timeout_ms, limite_rpm FROM ia_admin_config WHERE ambiente='dev' AND recurso='farol_busca'").get();
  assert.deepEqual({ ...linha }, { timeout_ms: 7777, limite_rpm: 11 }, "Edicao parcial sem leitura nao pode gravar padroes por cima");

  // Banco saudavel continua respondendo sem o aviso.
  const ok = await (await reqAdmin(env, "/admin/api/config?ambiente=dev", { headers: authHeader })).json();
  assert.equal(ok.banco_indisponivel, false);
  assert.equal(ok.recursos.length, 7);
});

test("telemetria: modelo da Workers AI mantem o nome; e-mail e segredo continuam fora", () => {
  const modelo = (m) => sanitizarEventoTelemetria({ recurso: "farol_busca", provedor: "cloudflare", modelo: m }).modelo;
  assert.equal(modelo("@cf/meta/llama-3.1-8b-instruct"), "@cf/meta/llama-3.1-8b-instruct");
  assert.equal(modelo("@hf/mistral/mistral-7b"), "@hf/mistral/mistral-7b");
  for (const ruim of ["pessoa@exemplo.com", "@cf/pessoa@exemplo.com", "@outro/modelo", "@cf/sk-abc123", "https://x.y/z"]) {
    assert.equal(modelo(ruim), "desconhecido", ruim);
  }
});
