// Motor de custos, tarifas versionadas com vigencia, economia de cache ($0),
// distincao explicita confirmed / estimated / unavailable (nunca 0 falso!) e
// controle de orcamentos com alertas (ok | aviso | critico | indisponivel).

import { normalizarAmbiente, RECURSOS_IA } from "./ia-config.js";
import { ErroBancoIndisponivel } from "./ia-erros.js";

const CAMBIO_PADRAO_BRL = 5.8;
const UNIT_TYPES = new Set(["tokens", "chars", "requests"]);
const MOEDAS = new Set(["USD", "BRL"]);

function arredondar(n, casas = 6) {
  if (!Number.isFinite(n)) return null;
  const f = 10 ** casas;
  return Math.round(n * f) / f;
}

// Valida tarifa explicita ANTES de converter com Number(...).
// Evita Number(null) === 0, Number("") === 0 e Number(false) === 0.
// Preserva 0 apenas quando enviado explicitamente como numero 0.
function parseTarifaExplicita(valor) {
  if (valor === undefined || valor === null || typeof valor === "boolean") return null;
  if (typeof valor === "number") {
    return Number.isFinite(valor) && valor >= 0 ? valor : null;
  }
  if (typeof valor === "string") {
    const s = valor.trim();
    if (!s) return null;
    const n = Number(s);
    return Number.isFinite(n) && n > 0 ? n : null;
  }
  return null;
}

function blocoCustosIndisponivel() {
  return {
    chamadas_totais: null,
    chamadas_pagas: null,
    chamadas_cache: null,
    eventos_confirmados: null,
    eventos_estimados: null,
    eventos_indisponiveis: null,
    indisponiveis: null,
    tem_custo_indisponivel: true,
    parcial: true,
    cost_status: "unavailable",
    custo_confirmado_usd: null,
    custo_confirmado_brl: null,
    custo_estimado_usd: null,
    custo_estimado_brl: null,
    custo_conhecido_usd: null,
    custo_conhecido_brl: null,
    custo_cache_brl: null,
    tokens_entrada: null,
    tokens_saida: null,
  };
}

export function normalizarConfiancaTarifa(entrada) {
  const s = String(entrada || "confirmed").trim().toLowerCase();
  if (s === "confirmed" || s === "confirmada") return "confirmed";
  if (s === "estimated" || s === "estimada") return "estimated";
  return null;
}

export async function buscarTarifaVigente(env, provedor, modelo, ts = Math.floor(Date.now() / 1000)) {
  if (!env?.DB || !provedor || !modelo) return null;
  try {
    const row = await env.DB.prepare(
      "SELECT id, provedor, modelo, moeda, cambio_brl, unit_type, tarifa_entrada, tarifa_saida, tarifa_unidade, " +
      "confianca, vigencia_inicio, vigencia_fim, nota " +
      "FROM ia_tarifa " +
      "WHERE provedor = ? AND modelo = ? AND vigencia_inicio <= ? AND (vigencia_fim IS NULL OR ? < vigencia_fim) " +
      "ORDER BY vigencia_inicio DESC, id DESC LIMIT 1"
    ).bind(provedor, modelo, Math.floor(ts), Math.floor(ts)).first();
    return row || null;
  } catch {
    return null;
  }
}

// Regra inviolavel:
// - cache_hit === 1 (ou provedor local/nenhum) -> 0 chamadas pagas e custo marginal 0 (confirmed).
// - sem tarifa vigente OU contagem real ausente -> cost_status = "unavailable", cost_usd = null, cost_brl = null (NUNCA 0 falso!).
export function calcularCustoEvento(evento, tarifa) {
  const cacheHit = evento?.cache_hit === true || Number(evento?.cache_hit) === 1;
  const provedor = String(evento?.provedor || "").toLowerCase();
  if (cacheHit || provedor === "local" || provedor === "nenhum") {
    return {
      cost_status: "confirmed",
      cost_usd: 0,
      cost_brl: 0,
      tarifa_id: null,
      chamadas_pagas: 0,
    };
  }

  if (!tarifa) {
    return {
      cost_status: "unavailable",
      cost_usd: null,
      cost_brl: null,
      tarifa_id: null,
      chamadas_pagas: 1,
    };
  }

  const unitType = tarifa.unit_type || "tokens";
  let custoNaMoeda = null;

  if (unitType === "tokens") {
    const inTok = evento?.input_tokens;
    const outTok = evento?.output_tokens;
    const tIn = tarifa.tarifa_entrada;
    const tOut = tarifa.tarifa_saida;
    if (
      inTok !== null && inTok !== undefined && Number.isFinite(Number(inTok)) && Number(inTok) >= 0 &&
      outTok !== null && outTok !== undefined && Number.isFinite(Number(outTok)) && Number(outTok) >= 0 &&
      tIn !== null && tIn !== undefined && Number.isFinite(Number(tIn)) && Number(tIn) >= 0 &&
      tOut !== null && tOut !== undefined && Number.isFinite(Number(tOut)) && Number(tOut) >= 0
    ) {
      custoNaMoeda = (Number(inTok) * Number(tIn) + Number(outTok) * Number(tOut)) / 1_000_000;
    }
  } else if (unitType === "chars") {
    const units = evento?.billable_units;
    const tUn = tarifa.tarifa_unidade;
    if (
      units !== null && units !== undefined && Number.isFinite(Number(units)) && Number(units) >= 0 &&
      tUn !== null && tUn !== undefined && Number.isFinite(Number(tUn)) && Number(tUn) >= 0
    ) {
      custoNaMoeda = (Number(units) * Number(tUn)) / 1_000_000;
    }
  } else if (unitType === "requests") {
    const units = evento?.billable_units ?? 1;
    const tUn = tarifa.tarifa_unidade;
    if (
      Number.isFinite(Number(units)) && Number(units) >= 0 &&
      tUn !== null && tUn !== undefined && Number.isFinite(Number(tUn)) && Number(tUn) >= 0
    ) {
      custoNaMoeda = (Number(units) * Number(tUn)) / 1_000;
    }
  }

  if (custoNaMoeda === null || !Number.isFinite(custoNaMoeda)) {
    return {
      cost_status: "unavailable",
      cost_usd: null,
      cost_brl: null,
      tarifa_id: tarifa.id ?? null,
      chamadas_pagas: 1,
    };
  }

  const cambio = Number.isFinite(Number(tarifa.cambio_brl)) && Number(tarifa.cambio_brl) > 0
    ? Number(tarifa.cambio_brl)
    : CAMBIO_PADRAO_BRL;
  const moeda = tarifa.moeda === "BRL" ? "BRL" : "USD";
  const costUsd = moeda === "USD" ? custoNaMoeda : custoNaMoeda / cambio;
  const costBrl = moeda === "BRL" ? custoNaMoeda : custoNaMoeda * cambio;
  const costStatus = tarifa.confianca === "estimated" ? "estimated" : "confirmed";

  return {
    cost_status: costStatus,
    cost_usd: arredondar(costUsd, 8),
    cost_brl: arredondar(costBrl, 8),
    tarifa_id: tarifa.id ?? null,
    chamadas_pagas: 1,
  };
}

function acumularBlocoCustos(linhas) {
  let chamadasTotais = 0;
  let chamadasPagas = 0;
  let chamadasCache = 0;
  let eventosConfirmados = 0;
  let eventosEstimados = 0;
  let eventosIndisponiveis = 0;
  let pagosComCusto = 0;
  let confirmadoUsd = 0;
  let confirmadoBrl = 0;
  let estimadoUsd = 0;
  let estimadoBrl = 0;
  let tokensEntrada = 0;
  let tokensSaida = 0;

  for (const r of linhas) {
    chamadasTotais++;
    const cacheHit = Number(r.cache_hit) === 1;
    const prov = String(r.provedor || "").toLowerCase();
    const semCobranca = cacheHit || prov === "local" || prov === "nenhum";
    if (cacheHit) chamadasCache++;
    if (!semCobranca) chamadasPagas++;

    if (r.input_tokens != null && Number.isFinite(Number(r.input_tokens))) tokensEntrada += Number(r.input_tokens);
    if (r.output_tokens != null && Number.isFinite(Number(r.output_tokens))) tokensSaida += Number(r.output_tokens);

    if (semCobranca) {
      // Cache hit ou local tem custo marginal 0 confirmado e 0 chamadas pagas.
      eventosConfirmados++;
      continue;
    }

    const st = r.cost_status;
    const usd = r.cost_usd != null ? Number(r.cost_usd) : null;
    const brl = r.cost_brl != null ? Number(r.cost_brl) : null;

    if (st === "confirmed" && usd !== null && brl !== null && Number.isFinite(usd) && Number.isFinite(brl)) {
      eventosConfirmados++;
      pagosComCusto++;
      confirmadoUsd += usd;
      confirmadoBrl += brl;
    } else if (st === "estimated" && usd !== null && brl !== null && Number.isFinite(usd) && Number.isFinite(brl)) {
      eventosEstimados++;
      pagosComCusto++;
      estimadoUsd += usd;
      estimadoBrl += brl;
    } else {
      eventosIndisponiveis++;
    }
  }

  const temIndisponiveis = eventosIndisponiveis > 0;
  const totalmenteIndisponivel = temIndisponiveis && pagosComCusto === 0;

  const custoConfirmadoUsd = totalmenteIndisponivel ? null : arredondar(confirmadoUsd, 6);
  const custoConfirmadoBrl = totalmenteIndisponivel ? null : arredondar(confirmadoBrl, 4);
  const custoEstimadoUsd = totalmenteIndisponivel ? null : arredondar(estimadoUsd, 6);
  const custoEstimadoBrl = totalmenteIndisponivel ? null : arredondar(estimadoBrl, 4);
  const custoConhecidoUsd = totalmenteIndisponivel ? null : arredondar(confirmadoUsd + estimadoUsd, 6);
  const custoConhecidoBrl = totalmenteIndisponivel ? null : arredondar(confirmadoBrl + estimadoBrl, 4);

  const costStatusResumo = totalmenteIndisponivel
    ? "unavailable"
    : temIndisponiveis
      ? "partial"
      : eventosEstimados > 0
        ? "estimated"
        : "confirmed";

  return {
    chamadas_totais: chamadasTotais,
    chamadas_pagas: chamadasPagas,
    chamadas_cache: chamadasCache,
    eventos_confirmados: eventosConfirmados,
    eventos_estimados: eventosEstimados,
    eventos_indisponiveis: eventosIndisponiveis,
    indisponiveis: eventosIndisponiveis,
    tem_custo_indisponivel: temIndisponiveis,
    parcial: temIndisponiveis,
    cost_status: costStatusResumo,
    custo_confirmado_usd: custoConfirmadoUsd,
    custo_confirmado_brl: custoConfirmadoBrl,
    custo_estimado_usd: custoEstimadoUsd,
    custo_estimado_brl: custoEstimadoBrl,
    custo_conhecido_usd: custoConhecidoUsd,
    custo_conhecido_brl: custoConhecidoBrl,
    custo_cache_brl: 0,
    tokens_entrada: tokensEntrada,
    tokens_saida: tokensSaida,
  };
}

export function avaliarNivelAlerta(gastoBrl, limiteBrl, avisoPct, criticoPct, parcial) {
  if (gastoBrl === null || gastoBrl === undefined || !Number.isFinite(Number(limiteBrl)) || Number(limiteBrl) <= 0) {
    return {
      status: "indisponivel",
      pct: null,
      gasto_brl: gastoBrl ?? null,
      limite_brl: Number.isFinite(Number(limiteBrl)) ? Number(limiteBrl) : null,
      parcial: Boolean(parcial || gastoBrl === null),
    };
  }
  const pct = arredondar((Number(gastoBrl) / Number(limiteBrl)) * 100, 2);
  let status = "ok";
  if (pct >= criticoPct) status = "critico";
  else if (pct >= avisoPct) status = "aviso";
  return {
    status,
    pct,
    gasto_brl: arredondar(Number(gastoBrl), 4),
    limite_brl: arredondar(Number(limiteBrl), 4),
    parcial: Boolean(parcial),
  };
}

function maiorSeveridade(lista) {
  const ordem = { critico: 3, aviso: 2, indisponivel: 1, ok: 0 };
  let melhor = "ok";
  for (const st of lista) {
    if ((ordem[st] ?? 0) > (ordem[melhor] ?? 0)) melhor = st;
  }
  return melhor;
}

export async function obterOrcamento(env, ambiente, { estrito = false } = {}) {
  const amb = normalizarAmbiente(ambiente);
  const padrao = {
    ambiente: amb,
    orcamento_mensal_brl: 150.0,
    orcamento_diario_brl: 10.0,
    limite_mensal: 150.0,
    limite_diario: 10.0,
    alerta_aviso_pct: 80,
    alerta_critico_pct: 100,
    moeda_exibicao: "BRL",
    atualizado_em: 0,
    atualizado_por: "padrao",
  };
  if (!env?.DB) {
    if (estrito) throw new ErroBancoIndisponivel();
    return padrao;
  }
  try {
    const row = await env.DB.prepare(
      "SELECT ambiente, orcamento_mensal_brl, orcamento_diario_brl, alerta_aviso_pct, alerta_critico_pct, moeda_exibicao, atualizado_em, atualizado_por " +
      "FROM ia_orcamento WHERE ambiente = ?"
    ).bind(amb).first();
    if (!row) return padrao;
    return {
      ambiente: row.ambiente,
      orcamento_mensal_brl: Number(row.orcamento_mensal_brl),
      orcamento_diario_brl: Number(row.orcamento_diario_brl),
      limite_mensal: Number(row.orcamento_mensal_brl),
      limite_diario: Number(row.orcamento_diario_brl),
      alerta_aviso_pct: Number(row.alerta_aviso_pct),
      alerta_critico_pct: Number(row.alerta_critico_pct),
      moeda_exibicao: row.moeda_exibicao || "BRL",
      atualizado_em: Number(row.atualizado_em) || 0,
      atualizado_por: row.atualizado_por || "sistema",
    };
  } catch (err) {
    if (estrito) throw new ErroBancoIndisponivel(err);
    return padrao;
  }
}

export async function salvarOrcamento(env, payload, ator = "admin", ts = Math.floor(Date.now() / 1000)) {
  if (!payload || typeof payload !== "object" || Array.isArray(payload)) {
    return { ok: false, status: 400, erro: "corpo invalido" };
  }
  const amb = normalizarAmbiente(payload.ambiente, "");
  if (!amb) return { ok: false, status: 400, erro: "ambiente invalido" };

  const atual = await obterOrcamento(env, amb, { estrito: true });
  const mensal = payload.orcamento_mensal_brl !== undefined
    ? Number(payload.orcamento_mensal_brl)
    : payload.limite_mensal !== undefined
      ? Number(payload.limite_mensal)
      : atual.orcamento_mensal_brl;
  const diario = payload.orcamento_diario_brl !== undefined
    ? Number(payload.orcamento_diario_brl)
    : payload.limite_diario !== undefined
      ? Number(payload.limite_diario)
      : atual.orcamento_diario_brl;
  const aviso = payload.alerta_aviso_pct !== undefined
    ? Number(payload.alerta_aviso_pct)
    : atual.alerta_aviso_pct;
  const critico = payload.alerta_critico_pct !== undefined
    ? Number(payload.alerta_critico_pct)
    : atual.alerta_critico_pct;
  const moeda = payload.moeda_exibicao !== undefined
    ? String(payload.moeda_exibicao).trim().toUpperCase()
    : payload.moeda !== undefined
      ? String(payload.moeda).trim().toUpperCase()
      : atual.moeda_exibicao;

  if (!Number.isFinite(mensal) || mensal <= 0 || mensal > 1_000_000) {
    return { ok: false, status: 400, erro: "orcamento_mensal_brl invalido" };
  }
  if (!Number.isFinite(diario) || diario <= 0 || diario > 1_000_000) {
    return { ok: false, status: 400, erro: "orcamento_diario_brl invalido" };
  }
  if (!Number.isInteger(aviso) || aviso < 1 || aviso > 200) {
    return { ok: false, status: 400, erro: "alerta_aviso_pct invalido" };
  }
  if (!Number.isInteger(critico) || critico < aviso || critico > 500) {
    return { ok: false, status: 400, erro: "alerta_critico_pct invalido (deve ser >= alerta_aviso_pct)" };
  }
  if (!MOEDAS.has(moeda)) {
    return { ok: false, status: 400, erro: "moeda_exibicao invalida" };
  }

  await env.DB.prepare(
    "INSERT INTO ia_orcamento (ambiente, orcamento_mensal_brl, orcamento_diario_brl, alerta_aviso_pct, alerta_critico_pct, moeda_exibicao, atualizado_em, atualizado_por) " +
    "VALUES (?, ?, ?, ?, ?, ?, ?, ?) " +
    "ON CONFLICT(ambiente) DO UPDATE SET " +
    "orcamento_mensal_brl = excluded.orcamento_mensal_brl, orcamento_diario_brl = excluded.orcamento_diario_brl, " +
    "alerta_aviso_pct = excluded.alerta_aviso_pct, alerta_critico_pct = excluded.alerta_critico_pct, " +
    "moeda_exibicao = excluded.moeda_exibicao, atualizado_em = excluded.atualizado_em, atualizado_por = excluded.atualizado_por"
  ).bind(amb, mensal, diario, aviso, critico, moeda, ts, ator).run();

  const salvo = await obterOrcamento(env, amb);
  return { ok: true, status: 200, orcamento: salvo, anterior: atual };
}

export async function listarTarifas(env, { estrito = false } = {}) {
  if (!env?.DB) {
    if (estrito) throw new ErroBancoIndisponivel();
    return [];
  }
  try {
    const res = await env.DB.prepare(
      "SELECT id, provedor, modelo, moeda, cambio_brl, unit_type, tarifa_entrada, tarifa_saida, tarifa_unidade, " +
      "confianca, vigencia_inicio, vigencia_fim, nota, criado_em, atualizado_em, atualizado_por " +
      "FROM ia_tarifa ORDER BY provedor ASC, modelo ASC, vigencia_inicio DESC, id DESC"
    ).bind().all();
    return (res?.results || []).map((t) => ({
      ...t,
      tarifa_entrada_1m: t.tarifa_entrada,
      tarifa_saida_1m: t.tarifa_saida,
      tipo_unidade: t.unit_type,
      fonte_tarifa: t.confianca === "estimated" ? "estimada" : "confirmada",
    }));
  } catch (err) {
    if (estrito) throw new ErroBancoIndisponivel(err);
    return [];
  }
}

export async function criarTarifa(env, payload, ator = "admin", ts = Math.floor(Date.now() / 1000)) {
  if (!payload || typeof payload !== "object" || Array.isArray(payload)) {
    return { ok: false, status: 400, erro: "corpo invalido" };
  }
  const provedor = String(payload.provedor || "").trim().toLowerCase();
  const modelo = String(payload.modelo || "").trim();
  if (!/^[a-z0-9_-]{2,24}$/.test(provedor)) return { ok: false, status: 400, erro: "provedor invalido" };
  if (!/^[A-Za-z0-9._:@/-]{1,96}$/.test(modelo)) return { ok: false, status: 400, erro: "modelo invalido" };

  const moeda = String(payload.moeda || "USD").trim().toUpperCase();
  if (!MOEDAS.has(moeda)) return { ok: false, status: 400, erro: "moeda invalida" };

  const cambioBruto = payload.cambio_brl;
  let cambio = CAMBIO_PADRAO_BRL;
  if (cambioBruto !== undefined) {
    if (cambioBruto === null || cambioBruto === "" || typeof cambioBruto === "boolean") {
      return { ok: false, status: 400, erro: "cambio_brl invalido" };
    }
    cambio = Number(cambioBruto);
  }
  if (!Number.isFinite(cambio) || cambio <= 0 || cambio > 100) {
    return { ok: false, status: 400, erro: "cambio_brl invalido" };
  }

  const unitType = String(payload.unit_type || payload.tipo_unidade || "tokens").trim().toLowerCase();
  if (!UNIT_TYPES.has(unitType)) return { ok: false, status: 400, erro: "unit_type invalido" };

  const confianca = normalizarConfiancaTarifa(payload.confianca ?? payload.fonte_tarifa ?? "confirmed");
  if (!confianca) return { ok: false, status: 400, erro: "confianca invalida" };

  const tEntradaBruto = Object.hasOwn(payload, "tarifa_entrada")
    ? payload.tarifa_entrada
    : payload.tarifa_entrada_1m;
  const tSaidaBruto = Object.hasOwn(payload, "tarifa_saida")
    ? payload.tarifa_saida
    : payload.tarifa_saida_1m;
  const tUnidadeBruto = payload.tarifa_unidade;

  let tEntrada = null;
  let tSaida = null;
  let tUnidade = null;

  if (unitType === "tokens") {
    tEntrada = parseTarifaExplicita(tEntradaBruto);
    tSaida = parseTarifaExplicita(tSaidaBruto);
    if (tEntrada === null || tSaida === null) {
      return {
        ok: false,
        status: 400,
        erro: "tarifa_entrada e tarifa_saida sao obrigatorias e devem ser numeros >= 0 para unit_type=tokens",
      };
    }
  } else {
    tUnidade = parseTarifaExplicita(tUnidadeBruto);
    if (tUnidade === null) {
      return {
        ok: false,
        status: 400,
        erro: "tarifa_unidade e obrigatoria e deve ser numero >= 0 para unit_type=chars|requests",
      };
    }
  }

  const vigInicio = payload.vigencia_inicio !== undefined && payload.vigencia_inicio !== null && payload.vigencia_inicio !== ""
    ? (typeof payload.vigencia_inicio === "boolean" ? NaN : Number(payload.vigencia_inicio))
    : ts;
  if (!Number.isInteger(vigInicio) || vigInicio < 0) {
    return { ok: false, status: 400, erro: "vigencia_inicio invalida" };
  }
  const vigFim = payload.vigencia_fim !== undefined && payload.vigencia_fim !== null && payload.vigencia_fim !== ""
    ? Number(payload.vigencia_fim)
    : null;
  if (vigFim !== null && (!Number.isInteger(vigFim) || vigFim <= vigInicio)) {
    return { ok: false, status: 400, erro: "vigencia_fim invalida" };
  }

  const nota = String(payload.nota || "").replace(/[\u0000-\u001f\u007f]/g, " ").trim().slice(0, 160);

  const r = await env.DB.prepare(
    "INSERT INTO ia_tarifa (provedor, modelo, moeda, cambio_brl, unit_type, tarifa_entrada, tarifa_saida, tarifa_unidade, confianca, vigencia_inicio, vigencia_fim, nota, criado_em, atualizado_em, atualizado_por) " +
    "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
  ).bind(
    provedor, modelo, moeda, cambio, unitType, tEntrada, tSaida, tUnidade, confianca, vigInicio, vigFim, nota, ts, ts, ator
  ).run();

  const id = r?.meta?.last_row_id ?? null;
  const tarifa = {
    id,
    provedor,
    modelo,
    moeda,
    cambio_brl: cambio,
    unit_type: unitType,
    tipo_unidade: unitType,
    tarifa_entrada: tEntrada,
    tarifa_entrada_1m: tEntrada,
    tarifa_saida: tSaida,
    tarifa_saida_1m: tSaida,
    tarifa_unidade: tUnidade,
    confianca,
    fonte_tarifa: confianca === "estimated" ? "estimada" : "confirmada",
    vigencia_inicio: vigInicio,
    vigencia_fim: vigFim,
    nota,
    criado_em: ts,
    atualizado_em: ts,
    atualizado_por: ator,
  };
  return { ok: true, status: 201, tarifa };
}

export async function obterResumoCustos(env, { ambiente = "prod", agora = Math.floor(Date.now() / 1000) } = {}) {
  const amb = normalizarAmbiente(ambiente);
  const dt = new Date(agora * 1000);
  const ano = dt.getUTCFullYear();
  const mesIdx = dt.getUTCMonth();
  const diaMes = dt.getUTCDate();

  const inicioHoje = Math.floor(Date.UTC(ano, mesIdx, diaMes, 0, 0, 0) / 1000);
  const inicioMes = Math.floor(Date.UTC(ano, mesIdx, 1, 0, 0, 0) / 1000);
  const diasNoMes = new Date(Date.UTC(ano, mesIdx + 1, 0)).getUTCDate();
  const diasDecorridos = Math.max(1, diaMes);

  let linhasMes = [];
  let orcamento = null;
  let tarifas = [];
  let bancoIndisponivel = !env?.DB;
  if (env?.DB) {
    try {
      const res = await env.DB.prepare(
        "SELECT ts, recurso, provedor, modelo, cache_hit, input_tokens, output_tokens, billable_units, unit_type, cost_status, cost_usd, cost_brl " +
        "FROM ia_telemetria WHERE ambiente = ? AND ts >= ? AND ts <= ?"
      ).bind(amb, inicioMes, agora).all();
      linhasMes = res?.results || [];
      // Orcamento e tarifas tambem precisam ser lidos de verdade: o limite padrao
      // mostrado como real faria o alerta de orcamento mentir.
      [orcamento, tarifas] = await Promise.all([
        obterOrcamento(env, amb, { estrito: true }),
        listarTarifas(env, { estrito: true }),
      ]);
    } catch {
      bancoIndisponivel = true;
    }
  }

  // Falha de leitura do D1: JAMAIS degrada para $0 confirmed + alerta ok!
  if (bancoIndisponivel) {
    return {
      ambiente: amb,
      status: "unavailable",
      banco_indisponivel: true,
      mensagem: "Banco de dados (D1) indisponível; não é possível apurar custos ou alertas no momento.",
      referencia_ts: agora,
      hoje: blocoCustosIndisponivel(),
      mes: blocoCustosIndisponivel(),
      projecao: {
        valor_brl: null,
        valor_usd: null,
        custo_projetado_brl: null,
        custo_projetado_usd: null,
        dias_decorridos: diasDecorridos,
        dias_no_mes: diasNoMes,
        parcial: true,
        projecao_parcial: true,
        status: "unavailable",
      },
      orcamento: null,
      alertas: {
        geral: "indisponivel",
        diario: "indisponivel",
        mensal: "indisponivel",
        projecao: "indisponivel",
      },
      por_recurso: RECURSOS_IA.map((recurso) => ({
        recurso,
        hoje: blocoCustosIndisponivel(),
        mes: blocoCustosIndisponivel(),
      })),
      por_provedor: [],
      tarifas: [],
    };
  }

  const linhasHoje = linhasMes.filter((r) => Number(r.ts) >= inicioHoje);
  const hoje = acumularBlocoCustos(linhasHoje);
  const mes = acumularBlocoCustos(linhasMes);

  // Quebra obrigatoria pelos 5 recursos (sempre presentes, mesmo com 0 chamadas).
  const porRecurso = RECURSOS_IA.map((recurso) => {
    const doRecursoMes = linhasMes.filter((r) => r.recurso === recurso);
    const doRecursoHoje = linhasHoje.filter((r) => r.recurso === recurso);
    return {
      recurso,
      hoje: acumularBlocoCustos(doRecursoHoje),
      mes: acumularBlocoCustos(doRecursoMes),
    };
  });

  // Quebra por provedor.
  const mapaProvedor = new Map();
  for (const r of linhasMes) {
    const p = r.provedor || "desconhecido";
    if (!mapaProvedor.has(p)) mapaProvedor.set(p, { hoje: [], mes: [], modelos: new Set() });
    const entry = mapaProvedor.get(p);
    entry.mes.push(r);
    if (Number(r.ts) >= inicioHoje) entry.hoje.push(r);
    if (r.modelo) entry.modelos.add(r.modelo);
  }
  const porProvedor = [...mapaProvedor.entries()]
    .sort((a, b) => a[0].localeCompare(b[0]))
    .map(([provedor, dados]) => ({
      provedor,
      modelos: [...dados.modelos].sort(),
      hoje: acumularBlocoCustos(dados.hoje),
      mes: acumularBlocoCustos(dados.mes),
    }));

  let projecao;
  if (mes.custo_conhecido_brl === null) {
    projecao = {
      valor_brl: null,
      valor_usd: null,
      custo_projetado_brl: null,
      custo_projetado_usd: null,
      dias_decorridos: diasDecorridos,
      dias_no_mes: diasNoMes,
      parcial: true,
      projecao_parcial: true,
      status: "unavailable",
    };
  } else {
    const fator = diasNoMes / diasDecorridos;
    const projBrl = arredondar(mes.custo_conhecido_brl * fator, 4);
    const projUsd = arredondar(mes.custo_conhecido_usd * fator, 6);
    projecao = {
      valor_brl: projBrl,
      valor_usd: projUsd,
      custo_projetado_brl: projBrl,
      custo_projetado_usd: projUsd,
      dias_decorridos: diasDecorridos,
      dias_no_mes: diasNoMes,
      parcial: mes.parcial,
      projecao_parcial: mes.parcial,
      status: mes.parcial ? "partial" : (mes.eventos_estimados > 0 ? "estimated" : "confirmed"),
    };
  }

  const alertaDiario = avaliarNivelAlerta(
    hoje.custo_conhecido_brl,
    orcamento.orcamento_diario_brl,
    orcamento.alerta_aviso_pct,
    orcamento.alerta_critico_pct,
    hoje.parcial
  );
  const alertaMensal = avaliarNivelAlerta(
    mes.custo_conhecido_brl,
    orcamento.orcamento_mensal_brl,
    orcamento.alerta_aviso_pct,
    orcamento.alerta_critico_pct,
    mes.parcial
  );
  const alertaProjecao = avaliarNivelAlerta(
    projecao.valor_brl,
    orcamento.orcamento_mensal_brl,
    orcamento.alerta_aviso_pct,
    orcamento.alerta_critico_pct,
    projecao.parcial
  );

  return {
    ambiente: amb,
    status: mes.cost_status === "unavailable" ? "unavailable" : "available",
    banco_indisponivel: false,
    referencia_ts: agora,
    hoje,
    mes,
    projecao,
    orcamento,
    alertas: {
      geral: maiorSeveridade([alertaDiario.status, alertaMensal.status]),
      diario: alertaDiario,
      mensal: alertaMensal,
      projecao: alertaProjecao,
    },
    por_recurso: porRecurso,
    por_provedor: porProvedor,
    tarifas,
  };
}
