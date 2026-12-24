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

  // 4. Eventos de telemetria sinteticos nos 5 recursos.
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
