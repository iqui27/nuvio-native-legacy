// Cliente LLM unificado (OpenAI, Anthropic, Gemini) com captura de usage
// real, medicao de latencia, AbortSignal.timeout configuravel, fallback
// automatico opcional e emissao nao-bloqueante de telemetria.

import { registrarTelemetria } from "./ia-telemetria.js";

const UA = "nuvio-recomendacoes/1 (+https://github.com/iqui27/nuvio-native-legacy)";
const PRAZO_PADRAO_MS = 4500;

function montarRequisicaoProvedor(alvo, {
  sistema,
  usuario,
  temperature = 0,
  maxTokens = 700,
  jsonMode = true,
}) {
  let headers;
  let body;

  if (alvo.provedor === "openai") {
    headers = {
      authorization: `Bearer ${alvo.chave}`,
      "content-type": "application/json",
      "user-agent": UA,
    };
    body = JSON.stringify({
      model: alvo.modelo,
      temperature,
      max_tokens: maxTokens,
      ...(jsonMode ? { response_format: { type: "json_object" } } : {}),
      messages: [
        { role: "system", content: sistema },
        { role: "user", content: usuario },
      ],
    });
  } else if (alvo.provedor === "anthropic") {
    headers = {
      "x-api-key": alvo.chave,
      "anthropic-version": "2023-06-01",
      "content-type": "application/json",
      "user-agent": UA,
    };
    body = JSON.stringify({
      model: alvo.modelo,
      max_tokens: maxTokens,
      temperature,
      system: sistema,
      messages: [{ role: "user", content: usuario }],
    });
  } else {
    headers = {
      "x-goog-api-key": alvo.chave,
      "content-type": "application/json",
      "user-agent": UA,
    };
    body = JSON.stringify({
      systemInstruction: { parts: [{ text: sistema }] },
      contents: [{ role: "user", parts: [{ text: usuario }] }],
      generationConfig: {
        temperature,
        maxOutputTokens: maxTokens,
        ...(jsonMode ? { responseMimeType: "application/json" } : {}),
      },
    });
  }

  return { headers, body };
}

export function extrairTextoRespostaLlm(provedor, d) {
  if (provedor === "openai") return d?.choices?.[0]?.message?.content;
  if (provedor === "anthropic") {
    return d?.content?.find?.((b) => b?.type === "text")?.text ?? d?.content?.[0]?.text;
  }
  return d?.candidates?.[0]?.content?.parts?.[0]?.text;
}

export function extrairUsoTokensLlm(provedor, d) {
  let inTok = null;
  let outTok = null;
  if (provedor === "openai") {
    const p = d?.usage?.prompt_tokens;
    const c = d?.usage?.completion_tokens;
    if (Number.isFinite(p) && p >= 0) inTok = Math.round(p);
    if (Number.isFinite(c) && c >= 0) outTok = Math.round(c);
  } else if (provedor === "anthropic") {
    const p = d?.usage?.input_tokens;
    const c = d?.usage?.output_tokens;
    if (Number.isFinite(p) && p >= 0) inTok = Math.round(p);
    if (Number.isFinite(c) && c >= 0) outTok = Math.round(c);
  } else {
    const p = d?.usageMetadata?.promptTokenCount;
    const c = d?.usageMetadata?.candidatesTokenCount;
    if (Number.isFinite(p) && p >= 0) inTok = Math.round(p);
    if (Number.isFinite(c) && c >= 0) outTok = Math.round(c);
  }
  return { input_tokens: inTok, output_tokens: outTok };
}

function classificarErroHttp(status) {
  if (status === 429) return "http_429";
  if (status >= 500) return "http_5xx";
  if (status >= 400) return "http_4xx";
  return "rede";
}

function ehErroTimeout(err) {
  const nome = String(err?.name || "");
  const msg = String(err?.message || "");
  return nome === "TimeoutError" || nome === "AbortError" || /timeout|timed out|aborted/i.test(msg);
}

async function tentarAlvoLlm(alvo, opcoes, fetchFn) {
  const { headers, body } = montarRequisicaoProvedor(alvo, opcoes);
  const timeoutMs = Number.isInteger(opcoes.timeoutMs) && opcoes.timeoutMs >= 500
    ? opcoes.timeoutMs
    : PRAZO_PADRAO_MS;
  const inicioMs = Date.now();

  let r;
  try {
    r = await fetchFn(alvo.url, {
      method: "POST",
      headers,
      body,
      signal: AbortSignal.timeout(timeoutMs),
    });
  } catch (err) {
    const latencia_ms = Math.max(0, Date.now() - inicioMs);
    const timeout = ehErroTimeout(err);
    return {
      ok: false,
      status: 502,
      telemetriaStatus: timeout ? "timeout" : "erro",
      erro_codigo: timeout ? "timeout" : "rede",
      latencia_ms,
      input_tokens: null,
      output_tokens: null,
    };
  }

  const latencia_ms = Math.max(0, Date.now() - inicioMs);
  if (!r?.ok) {
    return {
      ok: false,
      status: 502,
      telemetriaStatus: "erro",
      erro_codigo: classificarErroHttp(Number(r?.status || 0)),
      latencia_ms,
      input_tokens: null,
      output_tokens: null,
    };
  }

  let d;
  try {
    d = await r.json();
  } catch {
    return {
      ok: false,
      status: 422,
      telemetriaStatus: "erro",
      erro_codigo: "schema_invalido",
      latencia_ms,
      input_tokens: null,
      output_tokens: null,
    };
  }

  const uso = extrairUsoTokensLlm(alvo.provedor, d);
  const texto = extrairTextoRespostaLlm(alvo.provedor, d);
  if (typeof texto !== "string") {
    return {
      ok: false,
      status: 422,
      telemetriaStatus: "erro",
      erro_codigo: "schema_invalido",
      latencia_ms,
      ...uso,
    };
  }

  return {
    ok: true,
    status: 200,
    texto,
    latencia_ms,
    ...uso,
  };
}

// Executa chamada no provedor primario e, se falhar e houver fallback configurado,
// executa 1 tentativa no provedor/modelo de fallback, emitindo telemetria
// nao-bloqueante para cada tentativa.
export async function executarLlm({
  env,
  ctx = null,
  cfg,
  recurso,
  sistema,
  usuario,
  temperature = 0,
  maxTokens,
  jsonMode = true,
  billableUnits = null,
  unitType = "tokens",
  validar = null,
  agora = () => Math.floor(Date.now() / 1000),
  fetchFn = globalThis.fetch,
}) {
  const maxTok = Number.isInteger(maxTokens) ? maxTokens : (cfg.max_tokens || 700);
  const timeoutMs = Number.isInteger(cfg.timeout_ms) ? cfg.timeout_ms : PRAZO_PADRAO_MS;
  const opcoes = { sistema, usuario, temperature, maxTokens: maxTok, jsonMode, timeoutMs };

  const primaria = await tentarAlvoLlm(cfg, opcoes, fetchFn);
  let validadoPrim = null;
  let primariaOk = primaria.ok;
  let primariaErroCodigo = primaria.erro_codigo || null;
  let primariaTelStatus = primaria.telemetriaStatus || "ok";
  let primariaHttpStatus = primaria.status;

  if (primariaOk && typeof validar === "function") {
    validadoPrim = validar(primaria.texto);
    if (!validadoPrim?.ok) {
      primariaOk = false;
      primariaErroCodigo = "schema_invalido";
      primariaTelStatus = "erro";
      primariaHttpStatus = validadoPrim?.status || 422;
    }
  }

  const unidadesPrim = billableUnits !== null && billableUnits !== undefined
    ? billableUnits
    : (primaria.input_tokens != null && primaria.output_tokens != null
      ? primaria.input_tokens + primaria.output_tokens
      : null);

  if (primariaOk) {
    registrarTelemetria(env, ctx, {
      ts: agora(),
      ambiente: cfg.ambiente,
      recurso,
      provedor: cfg.provedor,
      modelo: cfg.modelo,
      status: "ok",
      erro_codigo: null,
      latencia_ms: primaria.latencia_ms,
      cache_hit: 0,
      fallback_used: 0,
      input_tokens: primaria.input_tokens,
      output_tokens: primaria.output_tokens,
      billable_units: unidadesPrim,
      unit_type: unitType,
    });
    return {
      ok: true,
      status: 200,
      texto: primaria.texto,
      validado: validadoPrim,
      provedor: cfg.provedor,
      modelo: cfg.modelo,
      fallback_used: false,
      latencia_ms: primaria.latencia_ms,
      input_tokens: primaria.input_tokens,
      output_tokens: primaria.output_tokens,
    };
  }

  // Registra o erro do provedor primario sem bloquear.
  registrarTelemetria(env, ctx, {
    ts: agora(),
    ambiente: cfg.ambiente,
    recurso,
    provedor: cfg.provedor,
    modelo: cfg.modelo,
    status: primariaTelStatus,
    erro_codigo: primariaErroCodigo,
    latencia_ms: primaria.latencia_ms,
    cache_hit: 0,
    fallback_used: 0,
    input_tokens: primaria.input_tokens,
    output_tokens: primaria.output_tokens,
    billable_units: unidadesPrim,
    unit_type: unitType,
  });

  // Se houver fallback configurado, faz 1 tentativa automatica.
  if (cfg.fallback) {
    const fb = await tentarAlvoLlm(cfg.fallback, opcoes, fetchFn);
    let validadoFb = null;
    let fbOk = fb.ok;
    let fbErroCodigo = fb.erro_codigo || null;
    let fbTelStatus = fb.telemetriaStatus || "fallback";
    let fbHttpStatus = fb.status;

    if (fbOk && typeof validar === "function") {
      validadoFb = validar(fb.texto);
      if (!validadoFb?.ok) {
        fbOk = false;
        fbErroCodigo = "schema_invalido";
        fbTelStatus = "erro";
        fbHttpStatus = validadoFb?.status || 422;
      }
    }

    const unidadesFb = billableUnits !== null && billableUnits !== undefined
      ? billableUnits
      : (fb.input_tokens != null && fb.output_tokens != null
        ? fb.input_tokens + fb.output_tokens
        : null);

    registrarTelemetria(env, ctx, {
      ts: agora(),
      ambiente: cfg.ambiente,
      recurso,
      provedor: cfg.fallback.provedor,
      modelo: cfg.fallback.modelo,
      status: fbOk ? "fallback" : fbTelStatus,
      erro_codigo: fbOk ? null : fbErroCodigo,
      latencia_ms: fb.latencia_ms,
      cache_hit: 0,
      fallback_used: 1,
      input_tokens: fb.input_tokens,
      output_tokens: fb.output_tokens,
      billable_units: unidadesFb,
      unit_type: unitType,
    });

    if (fbOk) {
      return {
        ok: true,
        status: 200,
        texto: fb.texto,
        validado: validadoFb,
        provedor: cfg.fallback.provedor,
        modelo: cfg.fallback.modelo,
        fallback_used: true,
        latencia_ms: fb.latencia_ms,
        input_tokens: fb.input_tokens,
        output_tokens: fb.output_tokens,
      };
    }

    return {
      ok: false,
      status: fbHttpStatus,
      erro_codigo: fbErroCodigo,
      fallback_used: true,
    };
  }

  return {
    ok: false,
    status: primariaHttpStatus,
    erro_codigo: primariaErroCodigo,
    fallback_used: false,
  };
}
