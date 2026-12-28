// Telemetria nao-bloqueante de IA para os 5 recursos separados.
// Allowlist estrita de colunas, zero conteudo/PII, nunca bloqueia nem atrasa
// a TV ou o Play mesmo quando o D1 falha.

import { AMBIENTES_VALIDOS, ambienteRuntime, normalizarAmbiente, RECURSOS_IA } from "./ia-config.js";
import { buscarTarifaVigente, calcularCustoEvento } from "./ia-custos.js";

const RECURSOS_SET = new Set(RECURSOS_IA);
const AMBIENTES_SET = new Set(AMBIENTES_VALIDOS);
const STATUS_SET = new Set(["ok", "erro", "timeout", "fallback"]);
const UNIT_TYPES_SET = new Set(["tokens", "chars", "requests", "none"]);
const COST_STATUS_SET = new Set(["confirmed", "estimated", "unavailable"]);

export const ERROS_TELEMETRIA = Object.freeze([
  "http_429",
  "http_5xx",
  "http_4xx",
  "timeout",
  "schema_invalido",
  "rede",
  "desligado",
  "sem_chave",
  "cota_excedida",
  "limite_rpm_excedido",
  "limite_tpm_excedido",
  "erro_config_d1",
  "sem_consentimento",
  "desconhecido",
]);
const ERROS_SET = new Set(ERROS_TELEMETRIA);

const PROVEDOR_RE = /^[a-z0-9_-]{1,24}$/;
const MODELO_RE = /^[A-Za-z0-9._:@/-]{1,96}$/;
// Modelos da Workers AI começam com "@cf/" ou "@hf/"; só esse "@" inicial é permitido.
const PREFIXO_WORKERS_AI_RE = /^@(?:cf|hf)\//;
const SEGREDO_OU_PII_RE = /:\/\/|@|\bsk-|\bAIza|\bBearer\s+/i;

const RETENCAO_TELEMETRIA_SEG = 90 * 86400;

function arredondar(n, casas = 2) {
  if (!Number.isFinite(n)) return null;
  const f = 10 ** casas;
  return Math.round(n * f) / f;
}

function intNaoNegativoOuNull(v) {
  if (v === null || v === undefined || v === "") return null;
  const n = Number(v);
  if (!Number.isFinite(n) || n < 0) return null;
  return Math.round(n);
}

function numNaoNegativoOuNull(v) {
  if (v === null || v === undefined || v === "") return null;
  const n = Number(v);
  if (!Number.isFinite(n) || n < 0) return null;
  return n;
}

// Allowlist estrita: qualquer campo de fala, prompt, resposta, historico,
// titulo, URL de midia, token ou credencial e descartado incondicionalmente.
export function sanitizarEventoTelemetria(ev = {}, env = null) {
  const agora = Math.floor(Date.now() / 1000);
  const tsBruto = Number(ev?.ts ?? ev?.timestamp);
  const ts = Number.isInteger(tsBruto) && tsBruto > 0 ? tsBruto : agora;

  const ambBruto = typeof ev?.ambiente === "string" ? ev.ambiente.trim().toLowerCase() : "";
  const ambiente = AMBIENTES_SET.has(ambBruto) ? ambBruto : ambienteRuntime(env);

  const recBruto = typeof ev?.recurso === "string" ? ev.recurso.trim().toLowerCase() : "";
  const recurso = RECURSOS_SET.has(recBruto) ? recBruto : "farol_busca";

  let provedor = typeof ev?.provedor === "string" ? ev.provedor.trim().toLowerCase() : "nenhum";
  if (!PROVEDOR_RE.test(provedor) || SEGREDO_OU_PII_RE.test(provedor)) provedor = "nenhum";

  let modelo = typeof ev?.modelo === "string" ? ev.modelo.trim() : "desconhecido";
  if (!MODELO_RE.test(modelo) || SEGREDO_OU_PII_RE.test(modelo.replace(PREFIXO_WORKERS_AI_RE, ""))) modelo = "desconhecido";

  const stBruto = typeof ev?.status === "string" ? ev.status.trim().toLowerCase() : "ok";
  const status = STATUS_SET.has(stBruto) ? stBruto : "erro";

  let erro_codigo = null;
  if (status === "erro" || status === "timeout") {
    const ec = typeof ev?.erro_codigo === "string" ? ev.erro_codigo.trim().toLowerCase() : "";
    erro_codigo = ERROS_SET.has(ec) ? ec : (status === "timeout" ? "timeout" : "desconhecido");
  }

  const latBruta = Number(ev?.latencia_ms);
  const latencia_ms = Number.isFinite(latBruta) && latBruta >= 0
    ? Math.min(600_000, Math.round(latBruta))
    : 0;

  const cache_hit = ev?.cache_hit === true || Number(ev?.cache_hit) === 1 ? 1 : 0;
  const fallback_used =
    ev?.fallback_used === true || Number(ev?.fallback_used) === 1 ||
    ev?.fallback_usado === true || Number(ev?.fallback_usado) === 1 ||
    status === "fallback"
      ? 1
      : 0;

  const input_tokens = intNaoNegativoOuNull(ev?.input_tokens);
  const output_tokens = intNaoNegativoOuNull(ev?.output_tokens);
  const billable_units = intNaoNegativoOuNull(ev?.billable_units ?? ev?.unidades_faturaveis);

  const utBruto = String(ev?.unit_type ?? ev?.tipo_unidade ?? (cache_hit ? "none" : "tokens")).trim().toLowerCase();
  const unit_type = UNIT_TYPES_SET.has(utBruto) ? utBruto : "tokens";

  const csBruto = ev?.cost_status ?? ev?.custo_status;
  const cost_status = typeof csBruto === "string" && COST_STATUS_SET.has(csBruto.trim().toLowerCase())
    ? csBruto.trim().toLowerCase()
    : null;
  const cost_usd = numNaoNegativoOuNull(ev?.cost_usd ?? ev?.custo_usd);
  const cost_brl = numNaoNegativoOuNull(ev?.cost_brl ?? ev?.custo_brl);
  const tarifa_id = intNaoNegativoOuNull(ev?.tarifa_id);

  // Retorna exclusivamente as 18 colunas permitidas da tabela ia_telemetria.
  return {
    ts,
    ambiente,
    recurso,
    provedor,
    modelo,
    status,
    erro_codigo,
    latencia_ms,
    cache_hit,
    fallback_used,
    input_tokens,
    output_tokens,
    billable_units,
    unit_type,
    cost_status,
    cost_usd,
    cost_brl,
    tarifa_id,
  };
}

export function agendarTarefaNaoBloqueante(ctx, fn) {
  const promessaSegura = Promise.resolve()
    .then(() => fn())
    .catch(() => {});
  if (ctx && typeof ctx.waitUntil === "function") {
    try {
      ctx.waitUntil(promessaSegura);
      return promessaSegura;
    } catch {
      return promessaSegura;
    }
  }
  return promessaSegura;
}

export async function gravarTelemetriaDireta(env, eventoBruto) {
  if (!env?.DB) return false;
  try {
    const ev = sanitizarEventoTelemetria(eventoBruto, env);

    // Regra de custo inviolavel:
    // cache_hit=1 ou local/nenhum -> sempre 0 marginal confirmed;
    // caso contrario calcula com tarifa vigente (ou unavailable/null se ausente).
    let costStatus = ev.cost_status;
    let costUsd = ev.cost_usd;
    let costBrl = ev.cost_brl;
    let tarifaId = ev.tarifa_id;

    if (ev.cache_hit === 1 || ev.provedor === "local" || ev.provedor === "nenhum") {
      costStatus = "confirmed";
      costUsd = 0;
      costBrl = 0;
      tarifaId = null;
    } else if (!costStatus) {
      const tarifa = await buscarTarifaVigente(env, ev.provedor, ev.modelo, ev.ts);
      const calc = calcularCustoEvento(ev, tarifa);
      costStatus = calc.cost_status;
      costUsd = calc.cost_usd;
      costBrl = calc.cost_brl;
      tarifaId = calc.tarifa_id;
    } else if (costStatus === "unavailable") {
      costUsd = null;
      costBrl = null;
    }

    await env.DB.prepare(
      "INSERT INTO ia_telemetria " +
      "(ts, ambiente, recurso, provedor, modelo, status, erro_codigo, latencia_ms, cache_hit, fallback_used, " +
      "input_tokens, output_tokens, billable_units, unit_type, cost_status, cost_usd, cost_brl, tarifa_id) " +
      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
    ).bind(
      ev.ts,
      ev.ambiente,
      ev.recurso,
      ev.provedor,
      ev.modelo,
      ev.status,
      ev.erro_codigo,
      ev.latencia_ms,
      ev.cache_hit,
      ev.fallback_used,
      ev.input_tokens,
      ev.output_tokens,
      ev.billable_units,
      ev.unit_type,
      costStatus,
      costUsd,
      costBrl,
      tarifaId
    ).run();
    return true;
  } catch {
    // Nunca propaga falha de telemetria para a TV ou worker.
    return false;
  }
}

// Registra telemetria de forma estritamente nao-bloqueante via ctx.waitUntil ou
// promise desacoplada; jamais faz await no caminho critico do cliente.
export function registrarTelemetria(env, ctx, eventoBruto) {
  return agendarTarefaNaoBloqueante(ctx, () => gravarTelemetriaDireta(env, eventoBruto));
}

export async function limparTelemetriaAntiga(env, agora = Math.floor(Date.now() / 1000)) {
  if (!env?.DB) return 0;
  try {
    const limite = Math.floor(agora) - RETENCAO_TELEMETRIA_SEG;
    const r = await env.DB.prepare("DELETE FROM ia_telemetria WHERE ts < ?").bind(limite).run();
    return Number(r?.meta?.changes || 0);
  } catch {
    return 0;
  }
}

// Percentil discreto (nearest-rank). Retorna null quando nao ha amostras.
export function calcularPercentil(valoresOrdenados, percentil) {
  if (!Array.isArray(valoresOrdenados) || !valoresOrdenados.length) return null;
  const idx = Math.min(
    valoresOrdenados.length - 1,
    Math.max(0, Math.ceil((percentil / 100) * valoresOrdenados.length) - 1)
  );
  return Math.round(valoresOrdenados[idx]);
}

function parseDataOuTs(valor, fimDoDia = false) {
  if (valor === undefined || valor === null || valor === "") return null;
  const s = String(valor).trim();
  if (/^\d{9,12}$/.test(s)) return Number(s);
  if (/^\d{4}-\d{2}-\d{2}$/.test(s)) {
    const [y, m, d] = s.split("-").map(Number);
    const ms = fimDoDia
      ? Date.UTC(y, m - 1, d, 23, 59, 59)
      : Date.UTC(y, m - 1, d, 0, 0, 0);
    return Math.floor(ms / 1000);
  }
  const t = Date.parse(s);
  return Number.isFinite(t) ? Math.floor(t / 1000) : null;
}

export function resolverJanelaPeriodo({ periodo = "7d", de = "", ate = "", agora = Math.floor(Date.now() / 1000) } = {}) {
  const dt = new Date(agora * 1000);
  const ano = dt.getUTCFullYear();
  const mes = dt.getUTCMonth();
  const dia = dt.getUTCDate();

  const deCustom = parseDataOuTs(de, false);
  const ateCustom = parseDataOuTs(ate, true);
  if (deCustom !== null || ateCustom !== null) {
    const inicio = deCustom ?? (agora - 7 * 86400);
    const fim = ateCustom ?? agora;
    return {
      chave: "personalizado",
      inicio: Math.min(inicio, fim),
      fim: Math.max(inicio, fim),
    };
  }

  const p = String(periodo || "7d").trim().toLowerCase();
  if (p === "hoje") {
    return {
      chave: "hoje",
      inicio: Math.floor(Date.UTC(ano, mes, dia, 0, 0, 0) / 1000),
      fim: agora,
    };
  }
  if (p === "mes") {
    return {
      chave: "mes",
      inicio: Math.floor(Date.UTC(ano, mes, 1, 0, 0, 0) / 1000),
      fim: agora,
    };
  }
  if (p === "30d") {
    return {
      chave: "30d",
      inicio: agora - 30 * 86400,
      fim: agora,
    };
  }
  return {
    chave: "7d",
    inicio: agora - 7 * 86400,
    fim: agora,
  };
}

function resumirLinhasMetricas(linhas) {
  const total = linhas.length;
  let sucessos = 0;
  let erros = 0;
  let timeouts = 0;
  let cacheHits = 0;
  let fallbacks = 0;
  let chamadasPagas = 0;
  let tokensEntrada = 0;
  let tokensSaida = 0;
  let unidadesFaturaveis = 0;
  let custoConfirmadoBrl = 0;
  let custoEstimadoBrl = 0;
  let pagosComCusto = 0;
  let eventosIndisponiveis = 0;
  const latencias = [];

  for (const r of linhas) {
    const st = r.status;
    if (st === "ok" || st === "fallback") sucessos++;
    else {
      erros++;
      if (st === "timeout") timeouts++;
    }

    const isCache = Number(r.cache_hit) === 1;
    const isFallback = Number(r.fallback_used) === 1 || st === "fallback";
    if (isCache) cacheHits++;
    if (isFallback) fallbacks++;

    const prov = String(r.provedor || "").toLowerCase();
    const semCobranca = isCache || prov === "local" || prov === "nenhum";
    if (!semCobranca) chamadasPagas++;

    if (r.latencia_ms != null && Number.isFinite(Number(r.latencia_ms))) {
      latencias.push(Number(r.latencia_ms));
    }
    if (r.input_tokens != null && Number.isFinite(Number(r.input_tokens))) {
      tokensEntrada += Number(r.input_tokens);
    }
    if (r.output_tokens != null && Number.isFinite(Number(r.output_tokens))) {
      tokensSaida += Number(r.output_tokens);
    }
    if (r.billable_units != null && Number.isFinite(Number(r.billable_units))) {
      unidadesFaturaveis += Number(r.billable_units);
    }

    if (!semCobranca) {
      if (r.cost_status === "confirmed" && r.cost_brl != null) {
        pagosComCusto++;
        custoConfirmadoBrl += Number(r.cost_brl);
      } else if (r.cost_status === "estimated" && r.cost_brl != null) {
        pagosComCusto++;
        custoEstimadoBrl += Number(r.cost_brl);
      } else {
        eventosIndisponiveis++;
      }
    }
  }

  latencias.sort((a, b) => a - b);
  const mediaLat = latencias.length
    ? Math.round(latencias.reduce((acc, v) => acc + v, 0) / latencias.length)
    : null;

  const totalmenteIndisp = eventosIndisponiveis > 0 && pagosComCusto === 0;
  const custoConhecidoBrl = totalmenteIndisp ? null : arredondar(custoConfirmadoBrl + custoEstimadoBrl, 4);

  return {
    chamadas: total,
    chamadas_totais: total,
    chamadas_pagas: chamadasPagas,
    sucessos,
    taxa_sucesso_pct: total > 0 ? arredondar((sucessos / total) * 100, 2) : null,
    erros,
    timeouts,
    taxa_erro_pct: total > 0 ? arredondar((erros / total) * 100, 2) : null,
    latencia_p50_ms: calcularPercentil(latencias, 50),
    latencia_p95_ms: calcularPercentil(latencias, 95),
    latencia_media_ms: mediaLat,
    cache_hits: cacheHits,
    taxa_cache_pct: total > 0 ? arredondar((cacheHits / total) * 100, 2) : null,
    fallbacks,
    taxa_fallback_pct: total > 0 ? arredondar((fallbacks / total) * 100, 2) : null,
    tokens_entrada: tokensEntrada,
    tokens_saida: tokensSaida,
    tokens_totais: tokensEntrada + tokensSaida,
    unidades_faturaveis: unidadesFaturaveis,
    custo_conhecido_brl: custoConhecidoBrl,
    eventos_indisponiveis: eventosIndisponiveis,
    parcial: eventosIndisponiveis > 0,
  };
}

function resumoMetricasIndisponivel() {
  return {
    chamadas: null,
    chamadas_totais: null,
    chamadas_pagas: null,
    sucessos: null,
    taxa_sucesso_pct: null,
    erros: null,
    timeouts: null,
    taxa_erro_pct: null,
    latencia_p50_ms: null,
    latencia_p95_ms: null,
    latencia_media_ms: null,
    cache_hits: null,
    taxa_cache_pct: null,
    fallbacks: null,
    taxa_fallback_pct: null,
    tokens_entrada: null,
    tokens_saida: null,
    tokens_totais: null,
    unidades_faturaveis: null,
    custo_conhecido_brl: null,
    eventos_indisponiveis: null,
    parcial: true,
  };
}

function formatarBucketSerie(ts, porHora) {
  const d = new Date(ts * 1000);
  const yyyy = d.getUTCFullYear();
  const mm = String(d.getUTCMonth() + 1).padStart(2, "0");
  const dd = String(d.getUTCDate()).padStart(2, "0");
  if (!porHora) return `${yyyy}-${mm}-${dd}`;
  const hh = String(d.getUTCHours()).padStart(2, "0");
  return `${yyyy}-${mm}-${dd}T${hh}:00Z`;
}

export async function obterVisaoGeral(env, {
  ambiente = "prod",
  periodo = "7d",
  de = "",
  ate = "",
  recurso = "",
  provedor = "",
  modelo = "",
  agora = Math.floor(Date.now() / 1000),
} = {}) {
  const amb = normalizarAmbiente(ambiente);
  const janela = resolverJanelaPeriodo({ periodo, de, ate, agora });

  const conds = ["ambiente = ?", "ts >= ?", "ts <= ?"];
  const binds = [amb, janela.inicio, janela.fim];

  const filtroRecurso = recurso && RECURSOS_SET.has(recurso) ? recurso : "";
  const filtroProvedor = provedor && PROVEDOR_RE.test(provedor.toLowerCase()) ? provedor.toLowerCase() : "";
  const filtroModelo = modelo && MODELO_RE.test(modelo) ? modelo : "";

  if (filtroRecurso) { conds.push("recurso = ?"); binds.push(filtroRecurso); }
  if (filtroProvedor) { conds.push("provedor = ?"); binds.push(filtroProvedor); }
  if (filtroModelo) { conds.push("modelo = ?"); binds.push(filtroModelo); }

  let linhas = [];
  let provedoresDisp = [];
  let modelosDisp = [];
  let bancoIndisponivel = !env?.DB;

  if (env?.DB) {
    try {
      const res = await env.DB.prepare(
        "SELECT ts, recurso, provedor, modelo, status, erro_codigo, latencia_ms, cache_hit, fallback_used, " +
        "input_tokens, output_tokens, billable_units, unit_type, cost_status, cost_usd, cost_brl " +
        `FROM ia_telemetria WHERE ${conds.join(" AND ")} ORDER BY ts ASC`
      ).bind(...binds).all();
      linhas = res?.results || [];

      const dist = await env.DB.prepare(
        "SELECT DISTINCT provedor, modelo FROM ia_telemetria WHERE ambiente = ? ORDER BY provedor ASC, modelo ASC"
      ).bind(amb).all();
      const setP = new Set();
      const setM = new Set();
      for (const r of (dist?.results || [])) {
        if (r.provedor) setP.add(r.provedor);
        if (r.modelo) setM.add(r.modelo);
      }
      provedoresDisp = [...setP];
      modelosDisp = [...setM];
    } catch {
      bancoIndisponivel = true;
    }
  }

  // Falha operacional no D1: retorna status "unavailable" e KPIs null (JAMAIS 0 falso!).
  if (bancoIndisponivel) {
    return {
      ambiente: amb,
      status: "unavailable",
      banco_indisponivel: true,
      mensagem: "Banco de dados (D1) indisponível; métricas de telemetria não podem ser carregadas.",
      periodo: {
        chave: janela.chave,
        inicio: janela.inicio,
        fim: janela.fim,
      },
      filtros_ativos: {
        recurso: filtroRecurso || null,
        provedor: filtroProvedor || null,
        modelo: filtroModelo || null,
      },
      kpis: resumoMetricasIndisponivel(),
      recursos: RECURSOS_IA.map((rec) => ({ recurso: rec, ...resumoMetricasIndisponivel() })),
      provedores: [],
      erros: [],
      serie: [],
      filtros_disponiveis: {
        ambientes: AMBIENTES_VALIDOS,
        periodos: ["hoje", "7d", "30d", "mes"],
        recursos: RECURSOS_IA,
        provedores: [],
        modelos: [],
      },
    };
  }

  const kpis = resumirLinhasMetricas(linhas);

  // Sempre devolve os 5 recursos separados na ordem canonica.
  const recursos = RECURSOS_IA.map((rec) => {
    const sub = linhas.filter((l) => l.recurso === rec);
    return { recurso: rec, ...resumirLinhasMetricas(sub) };
  });

  // Quebra por provedor/modelo.
  const mapaPm = new Map();
  for (const l of linhas) {
    const k = `${l.provedor}::${l.modelo}`;
    if (!mapaPm.has(k)) mapaPm.set(k, { provedor: l.provedor, modelo: l.modelo, itens: [] });
    mapaPm.get(k).itens.push(l);
  }
  const provedores = [...mapaPm.values()]
    .sort((a, b) => b.itens.length - a.itens.length || a.provedor.localeCompare(b.provedor))
    .map((g) => ({
      provedor: g.provedor,
      modelo: g.modelo,
      ...resumirLinhasMetricas(g.itens),
    }));

  // Quebra de erros por erro_codigo sanitizado.
  const mapaErros = new Map();
  for (const l of linhas) {
    if (l.status === "erro" || l.status === "timeout") {
      const cod = l.erro_codigo || "desconhecido";
      mapaErros.set(cod, (mapaErros.get(cod) || 0) + 1);
    }
  }
  const erros = [...mapaErros.entries()]
    .sort((a, b) => b[1] - a[1] || a[0].localeCompare(b[0]))
    .map(([erro_codigo, quantidade]) => ({ erro_codigo, quantidade }));

  // Serie temporal (horaria para "hoje", diaria para demais periodos).
  const porHora = janela.chave === "hoje" || (janela.fim - janela.inicio) <= 86400;
  const mapaSerie = new Map();
  for (const l of linhas) {
    const bucket = formatarBucketSerie(Number(l.ts), porHora);
    if (!mapaSerie.has(bucket)) mapaSerie.set(bucket, []);
    mapaSerie.get(bucket).push(l);
  }
  const serie = [...mapaSerie.entries()]
    .sort((a, b) => a[0].localeCompare(b[0]))
    .map(([bucket, itens]) => {
      const r = resumirLinhasMetricas(itens);
      return {
        bucket,
        chamadas: r.chamadas,
        sucessos: r.sucessos,
        erros: r.erros,
        cache_hits: r.cache_hits,
        fallbacks: r.fallbacks,
        latencia_p50_ms: r.latencia_p50_ms,
        latencia_p95_ms: r.latencia_p95_ms,
      };
    });

  return {
    ambiente: amb,
    status: "available",
    banco_indisponivel: false,
    periodo: {
      chave: janela.chave,
      inicio: janela.inicio,
      fim: janela.fim,
    },
    filtros_ativos: {
      recurso: filtroRecurso || null,
      provedor: filtroProvedor || null,
      modelo: filtroModelo || null,
    },
    kpis,
    recursos,
    provedores,
    erros,
    serie,
    filtros_disponiveis: {
      ambientes: AMBIENTES_VALIDOS,
      periodos: ["hoje", "7d", "30d", "mes"],
      recursos: RECURSOS_IA,
      provedores: provedoresDisp,
      modelos: modelosDisp,
    },
  };
}
