// Auditoria imutavel (append-only) do painel administrativo de IA.
// Redige recursivamente chaves sensiveis, segredos, credenciais e conteudo de
// usuario antes de qualquer gravacao no D1.

import { ErroBancoIndisponivel } from "./ia-erros.js";

const CHAVES_SEGURAS_META = new Set([
  "ref_id",
  "segredo_ref",
  "segredo_fallback_ref",
  "identificacao_mascarada",
  "binding_env",
  "ambiente",
  "recurso",
  "provedor",
  "provedor_primario",
  "provedor_fallback",
  "modelo",
  "modelo_primario",
  "modelo_fallback",
  "slot",
  "rotulo",
  "estado",
  "versao",
  "habilitado",
  "ativo",
  "limite_rpm",
  "limite_tpm",
  "max_tokens",
  "timeout_ms",
  "moeda",
  "moeda_exibicao",
  "cambio_brl",
  "unit_type",
  "tipo_unidade",
  "tarifa_entrada",
  "tarifa_saida",
  "tarifa_unidade",
  "confianca",
  "fonte_tarifa",
  "vigencia_inicio",
  "vigencia_fim",
  "nota",
  "orcamento_mensal_brl",
  "orcamento_diario_brl",
  "limite_mensal",
  "limite_diario",
  "alerta_aviso_pct",
  "alerta_critico_pct",
  "antes",
  "depois",
  "campos_alterados",
  "motivo",
  "role",
  "rotacionado_em",
  "atualizado_em",
  "atualizado_por",
  "status",
  "erro_codigo",
]);

const CHAVES_SENSIVEIS_RE = /(secret|segredo|apikey|api_key|chave|token|password|senha|authorization|cookie|credential|credencial|prompt|fala|falas|frase|resposta|url_midia|historico|titulo_assistido|private_key|bearer|^valor$|^raw$|^url$|^urls$)/i;

const PADROES_SEGREDO_TEXTO = [
  /\bsk-(?:proj-|ant-|live-|test-)?[A-Za-z0-9_-]{8,}\b/g,
  /\bAIza[A-Za-z0-9_-]{12,}\b/g,
  /\bBearer\s+[A-Za-z0-9._~+/=-]{8,}/gi,
  /\beyJ[A-Za-z0-9_-]{10,}\.[A-Za-z0-9_-]{10,}\.[A-Za-z0-9_-]{8,}\b/g,
  /\bghp_[A-Za-z0-9]{12,}\b/g,
  /\bxox[baprs]-[A-Za-z0-9-]{10,}\b/g,
  /\bAKIA[0-9A-Z]{16}\b/g,
  /\b(?:https?|rtsp|rtmp):\/\/\S+/gi,
];

const PROFUNDIDADE_MAX = 6;
const TEXTO_MAX = 300;
const ARRAY_MAX = 40;

export function sanitizarTextoSensivel(str) {
  let s = String(str == null ? "" : str);
  for (const re of PADROES_SEGREDO_TEXTO) {
    s = s.replace(re, "[REDACTED]");
  }
  return s.replace(/[\u0000-\u001f\u007f]/g, " ").trim().slice(0, TEXTO_MAX);
}

function chaveEhSensivel(k) {
  const lower = String(k || "").toLowerCase();
  if (CHAVES_SEGURAS_META.has(lower)) return false;
  return CHAVES_SENSIVEIS_RE.test(lower);
}

export function sanitizarResumoAuditoria(entrada, profundidade = 0) {
  if (profundidade > PROFUNDIDADE_MAX) return "[TRUNCATED]";
  if (entrada === null || entrada === undefined) return null;
  if (typeof entrada === "boolean" || typeof entrada === "number") {
    return Number.isNaN(entrada) ? null : entrada;
  }
  if (typeof entrada === "string") {
    return sanitizarTextoSensivel(entrada);
  }
  if (Array.isArray(entrada)) {
    return entrada.slice(0, ARRAY_MAX).map((item) => sanitizarResumoAuditoria(item, profundidade + 1));
  }
  if (typeof entrada === "object") {
    const out = {};
    for (const k of Object.keys(entrada)) {
      if (k === "__proto__" || k === "constructor" || k === "prototype") continue;
      if (chaveEhSensivel(k)) {
        out[k] = "[REDACTED]";
      } else {
        out[k] = sanitizarResumoAuditoria(entrada[k], profundidade + 1);
      }
    }
    return out;
  }
  return null;
}

export async function registrarAuditoria(env, {
  ts = Math.floor(Date.now() / 1000),
  ator = "sistema",
  ambiente = "prod",
  acao = "acao",
  alvo = "-",
  resumo_diff = {},
} = {}) {
  if (!env?.DB) return false;
  const atorLimpo = sanitizarTextoSensivel(ator).slice(0, 64) || "sistema";
  const ambLimpo = ["dev", "staging", "prod", "global"].includes(ambiente) ? ambiente : "prod";
  const acaoLimpa = sanitizarTextoSensivel(acao).slice(0, 64) || "acao";
  const alvoLimpo = sanitizarTextoSensivel(alvo).slice(0, 128) || "-";
  const resumoSanitizado = sanitizarResumoAuditoria(resumo_diff);
  const resumoJson = JSON.stringify(resumoSanitizado ?? {});

  try {
    await env.DB.prepare(
      "INSERT INTO ia_auditoria (ts, ator, ambiente, acao, alvo, resumo_diff_json) VALUES (?, ?, ?, ?, ?, ?)"
    ).bind(Math.floor(ts), atorLimpo, ambLimpo, acaoLimpa, alvoLimpo, resumoJson).run();
    return true;
  } catch {
    return false;
  }
}

export async function listarAuditoria(env, { ambiente = "", acao = "", limite = 100, estrito = false } = {}) {
  const lim = Math.min(200, Math.max(1, Number.isInteger(Number(limite)) ? Number(limite) : 100));
  const condicoes = [];
  const binds = [];

  if (ambiente && ["dev", "staging", "prod", "global"].includes(ambiente)) {
    condicoes.push("ambiente = ?");
    binds.push(ambiente);
  }
  if (acao && typeof acao === "string") {
    condicoes.push("acao = ?");
    binds.push(acao.trim().slice(0, 64));
  }

  const where = condicoes.length ? "WHERE " + condicoes.join(" AND ") : "";
  const sql = `SELECT id, ts, ator, ambiente, acao, alvo, resumo_diff_json FROM ia_auditoria ${where} ORDER BY ts DESC, id DESC LIMIT ?`;
  binds.push(lim);

  try {
    const res = await env.DB.prepare(sql).bind(...binds).all();
    const linhas = res?.results || [];
    return linhas.map((row) => {
      let parsed = {};
      try { parsed = JSON.parse(row.resumo_diff_json || "{}"); } catch { parsed = {}; }
      return {
        id: row.id,
        ts: row.ts,
        criado_em: row.ts,
        ator: row.ator,
        ambiente: row.ambiente,
        acao: row.acao,
        alvo: row.alvo,
        resumo_diff: sanitizarResumoAuditoria(parsed),
      };
    });
  } catch (err) {
    if (estrito) throw new ErroBancoIndisponivel(err);
    return [];
  }
}
