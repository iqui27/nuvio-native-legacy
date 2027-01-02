// Seed sintetico e deterministico para o Painel Administrativo (dev, staging, prod).
// Gera exclusivamente dados ficticios sem segredos reais, sem coleta real em
// producao e respeitando todas as invariantes (traducao desligada por padrao,
// prod sem agregados Farol -> status "unavailable", nunca 0% falso!).

import { registrarAuditoria } from "./ia-auditoria.js";
import { inicializarAmbienteConfig, invalidarCacheConfig } from "./ia-config.js";
import { criarTarifa, salvarOrcamento } from "./ia-custos.js";
import { gravarAgregadoFarolAutorizado } from "./ia-farol-metricas.js";
import { gravarTelemetriaDireta } from "./ia-telemetria.js";

function diaUtcDeslocado(agora, diasAtras) {
  const d = new Date((agora - diasAtras * 86400) * 1000);
  const y = d.getUTCFullYear();
  const m = String(d.getUTCMonth() + 1).padStart(2, "0");
  const day = String(d.getUTCDate()).padStart(2, "0");
  return `${y}-${m}-${day}`;
}

export async function semearDadosSinteticos(env, {
  agora = Math.floor(Date.now() / 1000),
  limparAntes = false,
} = {}) {
  if (!env?.DB) throw new Error("DB obrigatorio para semear dados sinteticos");

  if (limparAntes) {
    for (const tab of [
      "ia_telemetria",
      "ia_tarifa",
      "ia_orcamento",
      "ia_admin_config",
      "ia_segredo_ref",
      "ia_auditoria",
      "ia_farol_visita_agregado",
    ]) {
      await env.DB.prepare(`DELETE FROM ${tab}`).bind().run();
    }
    invalidarCacheConfig(env);
  }

  const inicioVigencia = agora - 60 * 86400;

  // 1. Tarifas versionadas (confirmed + estimated; sem tarifa para modelo piloto -> unavailable).
  await criarTarifa(env, {
    provedor: "openai",
    modelo: "gpt-4o-mini",
    moeda: "USD",
    cambio_brl: 5.8,
    unit_type: "tokens",
    tarifa_entrada: 0.15,
    tarifa_saida: 0.6,
    confianca: "confirmed",
    vigencia_inicio: inicioVigencia,
    nota: "Tarifa oficial sintetica de referencia",
  }, "seed", agora - 30 * 86400);

  await criarTarifa(env, {
    provedor: "anthropic",
    modelo: "claude-haiku-4-5-20251001",
    moeda: "USD",
    cambio_brl: 5.8,
    unit_type: "tokens",
    tarifa_entrada: 0.8,
    tarifa_saida: 4.0,
    confianca: "confirmed",
    vigencia_inicio: inicioVigencia,
    nota: "Tarifa fallback Anthropic sintetica",
  }, "seed", agora - 30 * 86400);

  await criarTarifa(env, {
    provedor: "gemini",
    modelo: "gemini-2.5-flash",
    moeda: "USD",
    cambio_brl: 5.8,
    unit_type: "tokens",
    tarifa_entrada: 0.15,
    tarifa_saida: 0.6,
    confianca: "estimated",
    vigencia_inicio: inicioVigencia,
    nota: "Tarifa estimada Gemini sintetica",
  }, "seed", agora - 15 * 86400);

  // 2. Configuracoes dos 3 ambientes (traducao inicia DESLIGADA = 0 em todos!).
  for (const amb of ["dev", "staging", "prod"]) {
    await inicializarAmbienteConfig(env, amb, "seed", agora - 10 * 86400);
  }
  await env.DB.prepare(
    "UPDATE ia_admin_config SET segredo_ref = ?, provedor_fallback = ?, modelo_fallback = ?, segredo_fallback_ref = ? " +
    "WHERE ambiente = 'dev' AND recurso = 'farol_busca'"
  ).bind(
    "vault://dev/openai/primary",
    "anthropic",
    "claude-haiku-4-5-20251001",
    "vault://dev/anthropic/fallback"
  ).run();
  await env.DB.prepare(
    "UPDATE ia_admin_config SET provedor_primario = 'gemini', modelo_primario = 'gemini-2.5-flash', segredo_ref = ? " +
    "WHERE ambiente = 'staging' AND recurso = 'farol_assistente'"
  ).bind("vault://staging/gemini/primary").run();
  invalidarCacheConfig(env);

  // 3. Referencias de chaves mascaradas nos 5 estados (ZERO segredos reais!).
  const refsSinteticas = [
    ["vault://dev/openai/primary", "dev", "openai", "primary", "OpenAI Dev Primária", "ativa", "sk-...7a9f", "IA_DEV_OPENAI_KEY", 2, agora - 3600],
    ["vault://dev/anthropic/fallback", "dev", "anthropic", "fallback", "Anthropic Dev Fallback", "ativa", "sk-ant-...3c1d", "IA_DEV_ANTHROPIC_KEY", 1, null],
    ["vault://dev/openai/legacy", "dev", "openai", "legacy", "OpenAI Dev Antiga", "revogada", "sk-...001a", "", 1, null],
    ["vault://staging/gemini/primary", "staging", "gemini", "primary", "Gemini Staging Primária", "pendente", "AIza...9e2b", "IA_STG_GEMINI_KEY", 1, null],
    ["vault://staging/anthropic/old", "staging", "anthropic", "old", "Anthropic Staging Expirada", "expirada", "sk-ant-...881f", "", 1, null],
    ["vault://prod/openai/primary", "prod", "openai", "primary", "OpenAI Prod Primária", "ausente", "", "FAROL_LLM_KEY", 1, null],
  ];
  for (const [ref, amb, prov, slot, rotulo, estado, masc, binding, ver, rotEm] of refsSinteticas) {
    await env.DB.prepare(
      "INSERT OR REPLACE INTO ia_segredo_ref " +
      "(ref_id, ambiente, provedor, slot, rotulo, estado, identificacao_mascarada, binding_env, versao, atualizado_em, atualizado_por, rotacionado_em) " +
      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
    ).bind(ref, amb, prov, slot, rotulo, estado, masc, binding, ver, agora - 1800, "seed", rotEm).run();
  }

  const dt = new Date(agora * 1000);
  const inicioMes = Math.floor(Date.UTC(dt.getUTCFullYear(), dt.getUTCMonth(), 1, 0, 0, 0) / 1000);
  const inicioHoje = Math.floor(Date.UTC(dt.getUTCFullYear(), dt.getUTCMonth(), dt.getUTCDate(), 0, 0, 0) / 1000);
  const tsHoje = (segAtras) => Math.max(inicioHoje + 30, agora - segAtras);
  const tsMes = (segAtras) => Math.max(inicioMes + 60, agora - segAtras);

  // 4. Eventos de telemetria sinteticos nos recursos.
  // DEV: varios eventos com custos confirmed/estimated/unavailable, cache_hit ($0),
  // fallback e erros (http_429, http_5xx, timeout), totalizando ~R$ 8,11 no mes
  // contra orcamento mensal de R$ 10,00 (81.1%) -> alerta "aviso" (>=80% e <100%).
  const eventosDev = [
    // farol_busca (ok + erro 5xx + fallback + timeout)
    { ts: tsHoje(1800), ambiente: "dev", recurso: "farol_busca", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 420, cache_hit: 0, fallback_used: 0, input_tokens: 180000, output_tokens: 45000 },
    { ts: tsHoje(3600), ambiente: "dev", recurso: "farol_busca", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 510, cache_hit: 0, fallback_used: 0, input_tokens: 210000, output_tokens: 55000 },
    { ts: tsHoje(5400), ambiente: "dev", recurso: "farol_busca", provedor: "openai", modelo: "gpt-4o-mini", status: "erro", erro_codigo: "http_5xx", latencia_ms: 980, cache_hit: 0, fallback_used: 0, input_tokens: null, output_tokens: null },
    { ts: tsHoje(5395), ambiente: "dev", recurso: "farol_busca", provedor: "anthropic", modelo: "claude-haiku-4-5-20251001", status: "fallback", latencia_ms: 690, cache_hit: 0, fallback_used: 1, input_tokens: 140000, output_tokens: 42000 },
    { ts: tsHoje(7200), ambiente: "dev", recurso: "farol_busca", provedor: "openai", modelo: "gpt-4o-mini", status: "timeout", erro_codigo: "timeout", latencia_ms: 4500, cache_hit: 0, fallback_used: 0, input_tokens: null, output_tokens: null },

    // farol_assistente (ok + estimated gemini + local fallback sem custo)
    { ts: tsHoje(2400), ambiente: "dev", recurso: "farol_assistente", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 610, cache_hit: 0, fallback_used: 0, input_tokens: 280000, output_tokens: 120000 },
    { ts: tsHoje(4200), ambiente: "dev", recurso: "farol_assistente", provedor: "gemini", modelo: "gemini-2.5-flash", status: "ok", latencia_ms: 540, cache_hit: 0, fallback_used: 0, input_tokens: 240000, output_tokens: 95000 },
    { ts: tsHoje(6000), ambiente: "dev", recurso: "farol_assistente", provedor: "local", modelo: "regras-locais", status: "ok", latencia_ms: 14, cache_hit: 0, fallback_used: 0, input_tokens: null, output_tokens: null, unit_type: "none" },

    // farol_compor (cena da Home) + farol_escolha (escolha guiada)
    { ts: tsHoje(1000), ambiente: "dev", recurso: "farol_compor", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 730, cache_hit: 0, fallback_used: 0, input_tokens: 42000, output_tokens: 9000 },
    { ts: tsHoje(1100), ambiente: "dev", recurso: "farol_compor", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 6, cache_hit: 1, fallback_used: 0, input_tokens: null, output_tokens: null, billable_units: 0, unit_type: "none" },
    { ts: tsHoje(2000), ambiente: "dev", recurso: "farol_escolha", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 540, cache_hit: 0, fallback_used: 0, input_tokens: 18000, output_tokens: 3000 },

    // selecao_fontes (ok + erro 429 + modelo sem tarifa -> unavailable!)
    { ts: tsHoje(1200), ambiente: "dev", recurso: "selecao_fontes", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 360, cache_hit: 0, fallback_used: 0, input_tokens: 300000, output_tokens: 80000 },
    { ts: tsHoje(3000), ambiente: "dev", recurso: "selecao_fontes", provedor: "openai", modelo: "gpt-4o-mini", status: "erro", erro_codigo: "http_429", latencia_ms: 210, cache_hit: 0, fallback_used: 0, input_tokens: null, output_tokens: null },
    { ts: tsHoje(4800), ambiente: "dev", recurso: "selecao_fontes", provedor: "cloudflare", modelo: "@cf/meta/llama-3.1-8b-instruct", status: "ok", latencia_ms: 480, cache_hit: 0, fallback_used: 0, input_tokens: 5000, output_tokens: 1200 },

    // escolha_legendas (ok)
    { ts: tsHoje(1500), ambiente: "dev", recurso: "escolha_legendas", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 310, cache_hit: 0, fallback_used: 0, input_tokens: 190000, output_tokens: 60000 },
    { ts: tsMes(86400), ambiente: "dev", recurso: "escolha_legendas", provedor: "anthropic", modelo: "claude-haiku-4-5-20251001", status: "ok", latencia_ms: 520, cache_hit: 0, fallback_used: 0, input_tokens: 220000, output_tokens: 85000 },

    // traducao (cache_hit = 1 -> $0 marginal + 1 execucao piloto anterior)
    { ts: tsHoje(900), ambiente: "dev", recurso: "traducao", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 18, cache_hit: 1, fallback_used: 0, input_tokens: null, output_tokens: null, billable_units: 0, unit_type: "none" },
    { ts: tsHoje(950), ambiente: "dev", recurso: "traducao", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 22, cache_hit: 1, fallback_used: 0, input_tokens: null, output_tokens: null, billable_units: 0, unit_type: "none" },
    { ts: tsMes(90000), ambiente: "dev", recurso: "traducao", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 890, cache_hit: 0, fallback_used: 0, input_tokens: 160000, output_tokens: 160000, billable_units: 4200, unit_type: "tokens" },
  ];

  // STAGING: custo moderado (~R$ 1,25) contra orcamento mensal de R$ 80,00 -> alerta "ok".
  const eventosStaging = [
    { ts: tsHoje(1500), ambiente: "staging", recurso: "farol_busca", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 390, cache_hit: 0, fallback_used: 0, input_tokens: 90000, output_tokens: 25000 },
    { ts: tsHoje(3000), ambiente: "staging", recurso: "farol_assistente", provedor: "gemini", modelo: "gemini-2.5-flash", status: "ok", latencia_ms: 490, cache_hit: 0, fallback_used: 0, input_tokens: 110000, output_tokens: 45000 },
    { ts: tsHoje(4500), ambiente: "staging", recurso: "selecao_fontes", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 340, cache_hit: 0, fallback_used: 0, input_tokens: 80000, output_tokens: 20000 },
    { ts: tsHoje(6000), ambiente: "staging", recurso: "escolha_legendas", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 290, cache_hit: 0, fallback_used: 0, input_tokens: 60000, output_tokens: 18000 },
    { ts: tsHoje(7500), ambiente: "staging", recurso: "traducao", provedor: "openai", modelo: "gpt-4o-mini", status: "ok", latencia_ms: 15, cache_hit: 1, fallback_used: 0, input_tokens: null, output_tokens: null, unit_type: "none" },
  ];

  // PROD: sem gasto real apurado (apenas evento sem tarifa/usage -> unavailable, NUNCA 0 falso!).
  const eventosProd = [
    { ts: tsHoje(7200), ambiente: "prod", recurso: "farol_busca", provedor: "openai", modelo: "gpt-modelo-sem-tarifa", status: "ok", latencia_ms: 410, cache_hit: 0, fallback_used: 0, input_tokens: null, output_tokens: null },
  ];

  for (const ev of [...eventosDev, ...eventosStaging, ...eventosProd]) {
    await gravarTelemetriaDireta(env, ev);
  }

  // 5. Orcamentos: dev em "aviso" (>=80%), staging em "ok", prod em "indisponivel" (sem gasto real).
  await salvarOrcamento(env, {
    ambiente: "dev",
    orcamento_mensal_brl: 10.0,
    orcamento_diario_brl: 5.0,
    alerta_aviso_pct: 80,
    alerta_critico_pct: 100,
    moeda_exibicao: "BRL",
  }, "seed", agora - 3600);

  await salvarOrcamento(env, {
    ambiente: "staging",
    orcamento_mensal_brl: 80.0,
    orcamento_diario_brl: 15.0,
    alerta_aviso_pct: 80,
    alerta_critico_pct: 100,
    moeda_exibicao: "BRL",
  }, "seed", agora - 3600);

  await salvarOrcamento(env, {
    ambiente: "prod",
    orcamento_mensal_brl: 250.0,
    orcamento_diario_brl: 20.0,
    alerta_aviso_pct: 80,
    alerta_critico_pct: 100,
    moeda_exibicao: "BRL",
  }, "seed", agora - 3600);

  // 6. Metrica Farol "Escolheu e assistiu por 10 min":
  // - dev e staging: agregados sinteticos autorizados comparando farol-v2.0 vs farol-v2.1
  // - prod: VAZIO de proposito (0 linhas -> status "unavailable" + lacuna, NUNCA 0%!)
  const serieFarolStaging = [
    { diasAtras: 5, v20: [120, 46], v21: [125, 58] },
    { diasAtras: 4, v20: [115, 44], v21: [130, 62] },
    { diasAtras: 3, v20: [130, 51], v21: [128, 61] },
    { diasAtras: 2, v20: [118, 46], v21: [122, 59] },
    { diasAtras: 1, v20: [117, 47], v21: [125, 61] },
  ];
  for (const item of serieFarolStaging) {
    const dia = diaUtcDeslocado(agora, item.diasAtras);
    await gravarAgregadoFarolAutorizado(env, {
      ambiente: "staging",
      dia,
      versao_recomendador: "farol-v2.0",
      visitas_elegiveis: item.v20[0],
      visitas_sucesso_10min: item.v20[1],
      autorizado: 1,
      origem_agregado: "sintetico",
    }, agora - 1200);
    await gravarAgregadoFarolAutorizado(env, {
      ambiente: "staging",
      dia,
      versao_recomendador: "farol-v2.1",
      visitas_elegiveis: item.v21[0],
      visitas_sucesso_10min: item.v21[1],
      autorizado: 1,
      origem_agregado: "sintetico",
    }, agora - 1200);

    await gravarAgregadoFarolAutorizado(env, {
      ambiente: "dev",
      dia,
      versao_recomendador: "farol-v2.0",
      visitas_elegiveis: Math.round(item.v20[0] * 0.5),
      visitas_sucesso_10min: Math.round(item.v20[1] * 0.5),
      autorizado: 1,
      origem_agregado: "sintetico",
    }, agora - 1200);
    await gravarAgregadoFarolAutorizado(env, {
      ambiente: "dev",
      dia,
      versao_recomendador: "farol-v2.1",
      visitas_elegiveis: Math.round(item.v21[0] * 0.5),
      visitas_sucesso_10min: Math.round(item.v21[1] * 0.5),
      autorizado: 1,
      origem_agregado: "sintetico",
    }, agora - 1200);
  }

  // 7. Entradas iniciais de auditoria sanitizadas (sem nenhum segredo bruto).
  await registrarAuditoria(env, {
    ts: agora - 7200,
    ator: "operador-dev",
    ambiente: "dev",
    acao: "rotacionar_segredo",
    alvo: "vault://dev/openai/primary",
    resumo_diff: {
      ref_id: "vault://dev/openai/primary",
      versao: 2,
      estado: "ativa",
      identificacao_mascarada: "sk-...7a9f",
    },
  });
  await registrarAuditoria(env, {
    ts: agora - 5400,
    ator: "operador-dev",
    ambiente: "dev",
    acao: "atualizar_config",
    alvo: "dev:farol_busca",
    resumo_diff: {
      depois: {
        provedor_primario: "openai",
        modelo_primario: "gpt-4o-mini",
        provedor_fallback: "anthropic",
        modelo_fallback: "claude-haiku-4-5-20251001",
      },
    },
  });
  await registrarAuditoria(env, {
    ts: agora - 3600,
    ator: "anonimo",
    ambiente: "global",
    acao: "login_negado",
    alvo: "/admin/api/auth/login",
    resumo_diff: { motivo: "credencial_invalida", status: 401 },
  });

  return { ok: true, agora };
}

// Dados ficticios das abas "TVs" e "Uso do app". As tabelas sao do app inteiro
// e so existem no banco local do painel; producao nunca passa por aqui.
export async function semearOperacaoSintetica(env, { agora = Math.floor(Date.now() / 1000) } = {}) {
  const por = (sql, linhas) => env.DB.batch(linhas.map((l) => env.DB.prepare(sql).bind(...l)));
  const DIA = 86400, HORA = 3600, hoje = Math.floor(agora / DIA);
  for (const t of ["registro", "farol_registro", "farol_conhecido", "triagem", "vaitocar", "enquete", "enquete_opcao",
    "enquete_voto", "enquete_optout", "sala", "convite", "grupo_rodada", "pessoa", "contato", "rec", "diario_rev", "resenha",
    "companion_tv", "companion_dispositivo", "companion_push", "ident_hora", "limite"]) {
    await env.DB.prepare(`DELETE FROM ${t}`).bind().run();
  }

  // Reproducao: a semana atual falha mais que a anterior, puxada por HEVC/DV em MKV.
  const tocar = [
    ["webos", "OLED55C9PSA", "05.30.25", "mkv", "hevc", "eac3", "dv", 1, "tocou", 210, 260],
    ["webos", "OLED55C9PSA", "05.30.25", "mkv", "hevc", "truehd", "dv", 1, "decoder", 64, 12],
    ["webos", "OLED55C9PSA", "05.30.25", "mkv", "hevc", "dts", "dv", 1, "sem_audio", 31, 9],
    ["tizen", "QN55Q80AAG", "7.0", "mp4", "h264", "aac", "sdr", 0, "tocou", 180, 170],
    ["tizen", "QN55Q80AAG", "7.0", "hls", "h264", "aac", "sdr", 0, "prazo", 22, 8],
    ["android", "TCL-55C825", "11", "mkv", "hevc", "eac3", "hdr10", 0, "tocou", 340, 330],
    ["android", "TCL-55C825", "11", "mkv", "av1", "opus", "hdr10", 0, "nao_abriu", 17, 6],
    ["android", "?", "?", "ts", "h264", "aac", "sdr", 1, "travou", 9, 5],
  ];
  await por("INSERT INTO vaitocar (dia, plataforma, modelo, firmware, container, video, audio, hdr, mbps, altura, resultado, trocou, n) " +
    "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 20, 2160, ?, ?, ?)",
    tocar.flatMap(([p, m, f, c, v, a, h, troca, r, n, antes]) => [
      [hoje - 2, p, m, f, c, v, a, h, r, troca, n], [hoje - 9, p, m, f, c, v, a, h, r, troca, antes]]));

  const reg = (pessoa, versao, plataforma, tipo, atras) => [pessoa, versao, plataforma, `28/12 10:00${tipo}`, "registro de exemplo", agora - atras];
  await por("INSERT INTO registro (pessoa, versao, plataforma, quando, texto, criado) VALUES (?, ?, ?, ?, ?, ?)", [
    ...Array.from({ length: 14 }, (_, i) => reg(`nuvio:ex${i}:1`, "2.0.8", ["webos", "tizen_tpk", "android"][i % 3], " (auto)", HORA * (i + 1))),
    ...Array.from({ length: 5 }, (_, i) => reg(`nuvio:ey${i}:1`, "2.1.0", ["webos", "android"][i % 2], " (auto)", HORA * (i + 2))),
    ...Array.from({ length: 3 }, (_, i) => reg(`nuvio:ez${i}:1`, "2.0.6", "tizen_wgt", " (auto)", HORA * (i + 5))),
    ...Array.from({ length: 6 }, (_, i) => reg("arranque:tcl", "2.1.0", "android", "", DIA * (i % 3) + HORA)),
    reg("nuvio:ex1:1", "2.0.8", "tizen_tpk", "", 2 * HORA),
    reg("nuvio:ey0:1", "2.1.0", "webos", "", 30 * HORA),
  ]);

  await por("INSERT INTO farol_registro (id, criado, janela, pessoa_h, versao, plataforma, so_maior, codigo, fp, fingerprint, vezes, json) " +
    "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, '', ?, '{}')",
    [["ums_204", "webos", 4, "2.1.0"], ["ums_204", "webos", 4, "2.1.0"], ["ums_204", "webos", 5, "2.0.8"], ["m3_4003", "android", 11, "2.1.0"],
      ["m3_4003", "android", 11, "2.1.0"], ["tpk_http", "tizen_tpk", 7, "2.0.8"]].map(([cod, plat, so, ver], i) =>
      [(1 << 29) + 1 + i, agora - (i + 1) * 5 * HORA, hoje, `h${i}`, ver, plat, so, cod, `fp${i}`, i + 1]));
  await por("INSERT INTO farol_conhecido (codigo, plataforma, so_maior, estado, versao, nota_pt, nota_en) VALUES (?, ?, NULL, ?, ?, ?, ?)", [
    ["tpk_http", "tizen_tpk", "corrigido", "2.1.0", "Atualize o Nuvio para voltar a tocar.", "Update Nuvio to play again."],
  ]);
  await por("INSERT INTO triagem (criado, ultimo_log, padrao, versao, plataforma, ocorrencias, pessoas, issue, estado) VALUES (?, 1, ?, ?, ?, ?, ?, ?, ?)", [
    [agora - 8 * HORA, "áudio some ao trocar de fonte", "2.1.0", "webos", 41, 12, 1391, "regrediu"],
    [agora - 8 * HORA, "legenda atrasada depois de pular", "2.1.0", "android", 18, 7, null, "novo"],
    [agora - 8 * HORA, "arte da Home demora a aparecer", "2.0.8", "tizen_tpk", 33, 9, 676, "conhecido"],
    [agora - 8 * HORA, "login pede para entrar de novo", "2.0.6", "tizen_wgt", 4, 3, 1102, "corrigido-em-2.0.8"],
  ]);

  await por("INSERT INTO pessoa (id, nome, criado, visto) VALUES (?, 'Exemplo', ?, ?)",
    Array.from({ length: 48 }, (_, i) => [`nuvio:ex${i}:1`, agora - (i + 1) * 1.5 * DIA, agora - Math.floor(i * i * 0.012 * DIA)]).map(([a, b, c]) => [a, Math.floor(b), Math.max(Math.floor(b), c)]));
  await por("INSERT INTO contato (a, b, criado) VALUES (?, ?, ?)", [["nuvio:ex1:1", "nuvio:ex2:1", agora], ["nuvio:ex2:1", "nuvio:ex1:1", agora], ["nuvio:ex3:1", "nuvio:ex1:1", agora]]);
  await por("INSERT INTO rec (de, para, criado, imdb, aberto) VALUES ('nuvio:ex1:1', 'nuvio:ex2:1', ?, ?, ?)",
    Array.from({ length: 9 }, (_, i) => [agora - i * 12 * HORA, `tt000000${i}`, i % 3 === 0 ? 0 : 1]));
  await por("INSERT INTO diario_rev (pessoa, rev) VALUES (?, 3)", Array.from({ length: 11 }, (_, i) => [`nuvio:ex${i}:1`]));
  await por("INSERT INTO resenha (pessoa, imdb, criado, atualizado) VALUES (?, 'tt0000001', ?, ?)",
    Array.from({ length: 7 }, (_, i) => [`nuvio:ex${i}:1`, agora - i * 2 * DIA, agora]));
  await por("INSERT INTO companion_tv (tv_id, conta, nome_tv, criado, atualizado) VALUES (?, ?, 'TV de exemplo', ?, ?)",
    Array.from({ length: 6 }, (_, i) => [`tv${i}`, `c${i}`, agora - i * 3 * DIA, agora]));
  await por("INSERT INTO companion_dispositivo (tv_id, cel_id, conta, nome, segredo_hash, estado, criado, visto_em) VALUES (?, ?, ?, 'Celular de exemplo', '', ?, ?, ?)",
    Array.from({ length: 8 }, (_, i) => [`tv${i % 6}`, `cel${i}`, `c${i % 6}`, i === 7 ? "pendente" : "ativo", agora - i * DIA, agora - i * 2 * DIA]));
  await por("INSERT INTO companion_push (tv_id, cel_id, endpoint, p256dh, auth, atualizado) VALUES (?, ?, 'https://push.invalid', '', '', ?)",
    [["tv0", "cel0", agora], ["tv1", "cel1", agora], ["tv2", "cel2", agora]]);
  await por("INSERT INTO sala (id, codigo, anfitriao, ep, criado, expira) VALUES (?, ?, 'nuvio:ex1:1', 'tt0000001', ?, ?)",
    [["s1", "AAAAA1", agora - HORA, agora + HORA], ["s2", "AAAAA2", agora - HORA, agora + 2 * HORA]]);
  await por("INSERT INTO convite (sala, para, de, criado, estado) VALUES (?, ?, 'nuvio:ex1:1', ?, ?)",
    [["s1", "nuvio:ex2:1", agora, 1], ["s1", "nuvio:ex3:1", agora, 0], ["s2", "nuvio:ex4:1", agora, 2]]);
  await por("INSERT INTO grupo_rodada (id, codigo, anfitriao, conta, criado, expira) VALUES ('g1', 'BBBBB1', 'nuvio:ex1:1', 'c1', ?, ?)", [[agora, agora + HORA]]);

  await por("INSERT INTO enquete (id, pergunta, inicio, fim, ativa) VALUES (?, ?, ?, ?, ?)", [
    ["ex-som", "Qual ajuste de som faz mais falta?", agora - 3 * DIA, agora + 4 * DIA, 1],
    ["ex-home", "O que você quer ver primeiro na Home?", agora - 30 * DIA, agora - 23 * DIA, 1],
  ]);
  await por("INSERT INTO enquete_opcao (enquete, idx, texto) VALUES (?, ?, ?)", [
    ["ex-som", 1, "Equalizador"], ["ex-som", 2, "Atraso do áudio"], ["ex-som", 3, "Volume por perfil"],
    ["ex-home", 1, "Continuar assistindo"], ["ex-home", 2, "Novidades"],
  ]);
  await por("INSERT INTO enquete_voto (enquete, pessoa, opcao, criado) VALUES (?, ?, ?, ?)", [
    ...Array.from({ length: 21 }, (_, i) => ["ex-som", `nuvio:ex${i}:1`, i % 5 === 0 ? 3 : (i % 2) + 1, agora - DIA]),
    ...Array.from({ length: 30 }, (_, i) => ["ex-home", `nuvio:ex${i}:1`, i % 4 === 0 ? 2 : 1, agora - 25 * DIA]),
  ]);
  await por("INSERT INTO enquete_optout (pessoa, criado) VALUES (?, ?)", [["nuvio:ex40:1", agora]]);

  const h = Math.floor(agora / HORA) * HORA;
  await por("INSERT INTO ident_hora (hora, verif, recusa, local, assinatura) VALUES (?, ?, ?, ?, ?)",
    Array.from({ length: 20 }, (_, i) => [h - i * HORA, 30, 2, 4, 55]));
  await por("INSERT INTO limite (chave, janela, n, expira) VALUES (?, ?, ?, ?)", [
    ["farol_busca:dia", hoje, 3120, agora + DIA], ["farol_assist:dia", hoje, 870, agora + DIA], ["farol_llm:dia", hoje, 16900, agora + DIA],
    ["ia_legenda:dia", hoje, 240, agora + DIA], ["farol:dia", hoje, 61, agora + DIA], ["vaitocar:global", Math.floor(agora / HORA), 410, agora + HORA],
  ]);
  return { ok: true };
}
