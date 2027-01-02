// Configuracao de IA por ambiente (dev | staging | prod) e por recurso.
// Preserva invariantes imutaveis da TV: traducao nasce desligada por padrao,
// consentimento de perfil obrigatorio, escolha manual prevalece e reproducao
// nunca espera IA. Mantem retrocompatibilidade total com env.FAROL_LLM* quando
// `ia_admin_config` ainda nao foi inicializada no D1.

import { parseSegredoRef, resolverSegredoRuntime } from "./ia-cofre.js";
import { ErroBancoIndisponivel, MENSAGEM_BANCO_INDISPONIVEL } from "./ia-erros.js";

export const AMBIENTES_VALIDOS = Object.freeze(["dev", "staging", "prod"]);
const AMBIENTES_SET = new Set(AMBIENTES_VALIDOS);

export const RECURSOS_IA = Object.freeze([
  "farol_busca",
  "farol_assistente",
  "farol_compor",
  "farol_escolha",
  "selecao_fontes",
  "escolha_legendas",
  "traducao",
]);
// Entraram no painel depois dos outros. Enquanto nao houver linha gravada para eles,
// seguem o servidor (FAROL_LLM*) como sempre, mesmo com o ambiente ja inicializado.
const RECURSOS_SEM_LINHA_SEGUEM_SERVIDOR = new Set(["farol_compor", "farol_escolha"]);
const RECURSOS_SET = new Set(RECURSOS_IA);

export const PROVEDORES_SUPORTADOS = Object.freeze([
  "openai",
  "anthropic",
  "gemini",
  "cloudflare",
  "deepl",
  "local",
]);
const PROVEDORES_SET = new Set(PROVEDORES_SUPORTADOS);

export const PROVEDORES_LLM_EXEC = Object.freeze(["openai", "anthropic", "gemini"]);
const PROVEDORES_LLM_SET = new Set(PROVEDORES_LLM_EXEC);

export const MODELO_PADRAO_PROVEDOR = Object.freeze({
  openai: "gpt-4o-mini",
  anthropic: "claude-haiku-4-5-20251001",
  gemini: "gemini-2.5-flash",
  cloudflare: "@cf/meta/llama-3.1-8b-instruct",
  deepl: "deepl-free-v2",
  local: "regras-locais",
});

export const INVARIANTES_IMUTAVEIS = Object.freeze({
  traducao_desligada_padrao: true,
  consentimento_perfil_obrigatorio: true,
  exigir_consentimento_perfil: true,
  escolha_manual_prevalece: true,
  preservar_escolha_manual: true,
  reproducao_nunca_espera_ia: true,
  reproducao_sem_esperar_ia: true,
  coleta_conteudo_proibida: true,
});

export const INVARIANTES_LISTA = Object.freeze([
  Object.freeze({
    chave: "traducao_desligada_padrao",
    titulo: "Tradução desligada por padrão",
    descricao: "Todo ambiente novo inicia com o recurso de tradução desativado até liberação explícita.",
    valor: true,
    imutavel: true,
  }),
  Object.freeze({
    chave: "exigir_consentimento_perfil",
    titulo: "Consentimento explícito do perfil",
    descricao: "Nenhuma operação de IA usa contexto pessoal ou traduz falas quando o perfil recusa consentimento.",
    valor: true,
    imutavel: true,
  }),
  Object.freeze({
    chave: "preservar_escolha_manual",
    titulo: "Escolha manual prevalece",
    descricao: "Decisões manuais de fonte, legenda e título na TV nunca são sobrescritas pela IA.",
    valor: true,
    imutavel: true,
  }),
  Object.freeze({
    chave: "reproducao_sem_esperar_ia",
    titulo: "Reprodução nunca espera IA",
    descricao: "Falhas de IA, timeouts ou erros de telemetria nunca atrasam nem bloqueiam o Play.",
    valor: true,
    imutavel: true,
  }),
  Object.freeze({
    chave: "coleta_conteudo_proibida",
    titulo: "Nada de conteúdo ou dado pessoal",
    descricao: "Falas, prompts, respostas, histórico, URLs de mídia e títulos assistidos nunca entram em telemetria.",
    valor: true,
    imutavel: true,
  }),
]);

const CHAVES_SEGREDO_BRUTO_PROIBIDAS = new Set([
  "chave", "api_key", "apikey", "secret", "segredo", "token", "valor", "password", "senha",
]);

export const CONFIG_PADRAO_RECURSO = Object.freeze({
  farol_busca: Object.freeze({
    habilitado: true,
    provedor_primario: "openai",
    modelo_primario: "gpt-4o-mini",
    limite_rpm: 60,
    limite_tpm: 120000,
    max_tokens: 256,
    timeout_ms: 4500,
  }),
  farol_assistente: Object.freeze({
    habilitado: true,
    provedor_primario: "openai",
    modelo_primario: "gpt-4o-mini",
    limite_rpm: 60,
    limite_tpm: 180000,
    max_tokens: 700,
    timeout_ms: 4500,
  }),
  // Limites folgados: estas rotas nao tinham teto por minuto antes de entrar no painel.
  farol_compor: Object.freeze({
    habilitado: true,
    provedor_primario: "openai",
    modelo_primario: "gpt-4o-mini",
    limite_rpm: 600,
    limite_tpm: 2400000,
    max_tokens: 1024,
    timeout_ms: 5000,
  }),
  farol_escolha: Object.freeze({
    habilitado: true,
    provedor_primario: "openai",
    modelo_primario: "gpt-4o-mini",
    limite_rpm: 600,
    limite_tpm: 1200000,
    max_tokens: 256,
    timeout_ms: 5000,
  }),
  selecao_fontes: Object.freeze({
    habilitado: true,
    provedor_primario: "openai",
    modelo_primario: "gpt-4o-mini",
    limite_rpm: 120,
    limite_tpm: 240000,
    max_tokens: 1200,
    timeout_ms: 4500,
  }),
  escolha_legendas: Object.freeze({
    habilitado: true,
    provedor_primario: "openai",
    modelo_primario: "gpt-4o-mini",
    limite_rpm: 120,
    limite_tpm: 180000,
    max_tokens: 800,
    timeout_ms: 4500,
  }),
  traducao: Object.freeze({
    habilitado: false, // Invariante: traducao nasce DESLIGADA por padrao!
    provedor_primario: "openai",
    modelo_primario: "gpt-4o-mini",
    limite_rpm: 40,
    limite_tpm: 240000,
    max_tokens: 2000,
    timeout_ms: 4500,
  }),
});

const CACHE_TTL_MS = 15000;
const cachePorDb = new WeakMap();

export function normalizarAmbiente(amb, padrao = "prod") {
  const s = typeof amb === "string" ? amb.trim().toLowerCase() : "";
  return AMBIENTES_SET.has(s) ? s : padrao;
}

export function ambienteRuntime(env) {
  return normalizarAmbiente(env?.ADMIN_AMBIENTE, "prod");
}

export function recursoValido(recurso) {
  return typeof recurso === "string" && RECURSOS_SET.has(recurso);
}

function ehErroTabelaAusente(err) {
  const msg = String(err?.message || err || "");
  return /no such table\b/i.test(msg);
}

export function invalidarCacheConfig(env, ambiente = null, _recurso = null) {
  if (!env?.DB) return;
  const mapa = cachePorDb.get(env.DB);
  if (!mapa) return;
  if (!ambiente) {
    mapa.clear();
    return;
  }
  const amb = normalizarAmbiente(ambiente, String(ambiente).trim().toLowerCase());
  const prefixo = `${amb}:`;
  for (const chave of [...mapa.keys()]) {
    if (chave === amb || chave.startsWith(prefixo)) {
      mapa.delete(chave);
    }
  }
}

function defaultRowPara(ambiente, recurso) {
  const d = CONFIG_PADRAO_RECURSO[recurso];
  return {
    ambiente,
    recurso,
    habilitado: Boolean(d.habilitado),
    ativo: Boolean(d.habilitado),
    provedor_primario: d.provedor_primario,
    modelo_primario: d.modelo_primario,
    segredo_ref: "",
    provedor_fallback: "",
    modelo_fallback: "",
    segredo_fallback_ref: "",
    limite_rpm: d.limite_rpm,
    limite_tpm: d.limite_tpm,
    max_tokens: d.max_tokens,
    timeout_ms: d.timeout_ms,
    atualizado_em: 0,
    atualizado_por: "padrao",
  };
}

function provedorModeloInicialPara(env, recurso) {
  const d = CONFIG_PADRAO_RECURSO[recurso];
  const pBruto = String(env?.FAROL_LLM_PROVEDOR || "").trim().toLowerCase();
  const pLegado = pBruto === "google" ? "gemini" : pBruto === "openai-compatible" ? "openai" : pBruto;
  const provedor = PROVEDORES_LLM_SET.has(pLegado) ? pLegado : d.provedor_primario;
  const modeloEnv = String(env?.FAROL_LLM_MODELO || "").trim();
  const modelo = /^[A-Za-z0-9._:/-]{1,96}$/.test(modeloEnv)
    ? modeloEnv
    : (PROVEDORES_LLM_SET.has(pLegado) ? MODELO_PADRAO_PROVEDOR[provedor] : d.modelo_primario);
  return { provedor, modelo };
}

function defaultRowEfetivoPara(env, ambiente, recurso) {
  const base = defaultRowPara(ambiente, recurso);
  const inicial = provedorModeloInicialPara(env, recurso);
  return {
    ...base,
    provedor_primario: inicial.provedor,
    modelo_primario: inicial.modelo,
  };
}

function normalizarRowDb(row, ambiente, recurso) {
  const base = defaultRowPara(ambiente, recurso);
  if (!row) return base;
  const hab = Boolean(Number(row.habilitado));
  return {
    ambiente: row.ambiente || ambiente,
    recurso: row.recurso || recurso,
    habilitado: hab,
    ativo: hab,
    provedor_primario: row.provedor_primario || base.provedor_primario,
    modelo_primario: row.modelo_primario || base.modelo_primario,
    segredo_ref: row.segredo_ref || "",
    provedor_fallback: row.provedor_fallback || "",
    modelo_fallback: row.modelo_fallback || "",
    segredo_fallback_ref: row.segredo_fallback_ref || "",
    limite_rpm: Number(row.limite_rpm) || base.limite_rpm,
    limite_tpm: Number(row.limite_tpm) || base.limite_tpm,
    max_tokens: Number(row.max_tokens) || base.max_tokens,
    timeout_ms: Number(row.timeout_ms) || base.timeout_ms,
    atualizado_em: Number(row.atualizado_em) || 0,
    atualizado_por: row.atualizado_por || "sistema",
  };
}

export async function inicializarAmbienteConfig(env, ambiente, ator = "sistema", ts = Math.floor(Date.now() / 1000)) {
  const amb = normalizarAmbiente(ambiente);
  if (!env?.DB) return [];
  for (const recurso of RECURSOS_IA) {
    const d = defaultRowEfetivoPara(env, amb, recurso);
    await env.DB.prepare(
      "INSERT OR IGNORE INTO ia_admin_config " +
      "(ambiente, recurso, habilitado, provedor_primario, modelo_primario, segredo_ref, " +
      "provedor_fallback, modelo_fallback, segredo_fallback_ref, limite_rpm, limite_tpm, max_tokens, timeout_ms, atualizado_em, atualizado_por) " +
      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
    ).bind(
      amb, recurso, d.habilitado ? 1 : 0, d.provedor_primario, d.modelo_primario, "",
      "", "", "", d.limite_rpm, d.limite_tpm, d.max_tokens, d.timeout_ms, ts, ator
    ).run();
  }
  invalidarCacheConfig(env, amb);
  return obterConfigAmbiente(env, amb);
}

export async function obterConfigAmbiente(env, ambiente) {
  const amb = normalizarAmbiente(ambiente);
  const mapaPorRecurso = new Map();
  let linhasPersistidas = 0;
  let bancoIndisponivel = !env?.DB;

  if (env?.DB) {
    try {
      const res = await env.DB.prepare(
        "SELECT ambiente, recurso, habilitado, provedor_primario, modelo_primario, segredo_ref, " +
        "provedor_fallback, modelo_fallback, segredo_fallback_ref, limite_rpm, limite_tpm, max_tokens, timeout_ms, atualizado_em, atualizado_por " +
        "FROM ia_admin_config WHERE ambiente = ?"
      ).bind(amb).all();
      for (const row of (res?.results || [])) {
        if (RECURSOS_SET.has(row.recurso)) {
          mapaPorRecurso.set(row.recurso, normalizarRowDb(row, amb, row.recurso));
          linhasPersistidas++;
        }
      }
    } catch {
      bancoIndisponivel = true;
    }
  }

  // Sem leitura do banco, os padroes NAO sao o que esta valendo: devolve lista
  // vazia e avisa, em vez de apresentar padrao como se fosse configuracao real.
  const recursos = bancoIndisponivel
    ? []
    : RECURSOS_IA.map((rec) => mapaPorRecurso.get(rec) || defaultRowEfetivoPara(env, amb, rec));
  return {
    ambiente: amb,
    status: bancoIndisponivel ? "unavailable" : "available",
    banco_indisponivel: bancoIndisponivel,
    ...(bancoIndisponivel ? { mensagem: MENSAGEM_BANCO_INDISPONIVEL } : {}),
    inicializado: linhasPersistidas > 0,
    recursos,
    invariantes: { ...INVARIANTES_IMUTAVEIS },
    invariantes_lista: INVARIANTES_LISTA,
    provedores_suportados: PROVEDORES_SUPORTADOS,
  };
}

export function detectarTentativaViolarInvariantes(payload) {
  if (!payload || typeof payload !== "object") return [];
  const violadas = [];
  for (const chave of Object.keys(INVARIANTES_IMUTAVEIS)) {
    if (Object.hasOwn(payload, chave) && payload[chave] !== true) {
      violadas.push(chave);
    }
  }
  for (const sub of ["invariantes", "politicas", "regras"]) {
    const obj = payload[sub];
    if (obj && typeof obj === "object" && !Array.isArray(obj)) {
      for (const [k, v] of Object.entries(obj)) {
        if (Object.hasOwn(INVARIANTES_IMUTAVEIS, k)) {
          if (v !== true) violadas.push(k);
        } else if (v === false || v === 0 || v === "false") {
          violadas.push(k);
        }
      }
    }
  }
  return [...new Set(violadas)];
}

export async function atualizarConfigRecurso(env, recurso, payload, ator = "admin", ts = Math.floor(Date.now() / 1000)) {
  if (!payload || typeof payload !== "object" || Array.isArray(payload)) {
    return { ok: false, status: 400, erro: "corpo invalido" };
  }

  const violadas = detectarTentativaViolarInvariantes(payload);
  if (violadas.length) {
    return {
      ok: false,
      status: 400,
      erro: "invariante_imutavel",
      detalhe: "As invariantes de privacidade e reproducao da TV sao somente-leitura e nao podem ser desativadas.",
      invariantes_bloqueadas: violadas,
    };
  }

  for (const k of Object.keys(payload)) {
    if (CHAVES_SEGREDO_BRUTO_PROIBIDAS.has(k.toLowerCase())) {
      return {
        ok: false,
        status: 400,
        erro: "segredo_bruto_proibido",
        detalhe: "Informe apenas referencias do cofre (vault://...), nunca chaves ou segredos brutos.",
      };
    }
  }

  const rec = recurso || payload.recurso;
  if (!recursoValido(rec)) {
    return { ok: false, status: 400, erro: "recurso invalido" };
  }

  if (payload.ambiente !== undefined && !AMBIENTES_SET.has(String(payload.ambiente).trim().toLowerCase())) {
    return { ok: false, status: 400, erro: "ambiente invalido" };
  }
  const amb = normalizarAmbiente(payload.ambiente, "dev");

  // Le estado atual (ou padrao) para permitir PATCH/PUT parcial ou completo.
  let atualRow = null;
  try {
    atualRow = await env.DB.prepare(
      "SELECT * FROM ia_admin_config WHERE ambiente = ? AND recurso = ?"
    ).bind(amb, rec).first();
  } catch (err) {
    // Nunca completa uma edicao parcial com padroes: isso apagaria os valores reais.
    throw new ErroBancoIndisponivel(err);
  }
  const atual = atualRow ? normalizarRowDb(atualRow, amb, rec) : defaultRowEfetivoPara(env, amb, rec);

  let habilitado = atual.habilitado;
  if (payload.habilitado !== undefined) {
    if (typeof payload.habilitado !== "boolean" && payload.habilitado !== 0 && payload.habilitado !== 1) {
      return { ok: false, status: 400, erro: "habilitado invalido" };
    }
    habilitado = Boolean(payload.habilitado);
  } else if (payload.ativo !== undefined) {
    if (typeof payload.ativo !== "boolean" && payload.ativo !== 0 && payload.ativo !== 1) {
      return { ok: false, status: 400, erro: "ativo invalido" };
    }
    habilitado = Boolean(payload.ativo);
  }

  const provedor_primario = payload.provedor_primario !== undefined
    ? String(payload.provedor_primario).trim().toLowerCase()
    : atual.provedor_primario;
  if (!PROVEDORES_SET.has(provedor_primario)) {
    return { ok: false, status: 400, erro: "provedor_primario invalido" };
  }

  const modelo_primario = payload.modelo_primario !== undefined
    ? String(payload.modelo_primario).trim()
    : atual.modelo_primario;
  if (!/^[A-Za-z0-9._:@/-]{1,96}$/.test(modelo_primario)) {
    return { ok: false, status: 400, erro: "modelo_primario invalido" };
  }

  const segredo_ref = payload.segredo_ref !== undefined
    ? String(payload.segredo_ref || "").trim()
    : atual.segredo_ref;
  if (segredo_ref) {
    const p = parseSegredoRef(segredo_ref);
    if (!p.ok) return { ok: false, status: 400, erro: "segredo_ref invalido" };
  }

  const provedor_fallback = payload.provedor_fallback !== undefined
    ? String(payload.provedor_fallback || "").trim().toLowerCase()
    : atual.provedor_fallback;
  if (provedor_fallback && !PROVEDORES_SET.has(provedor_fallback)) {
    return { ok: false, status: 400, erro: "provedor_fallback invalido" };
  }

  const modelo_fallback = payload.modelo_fallback !== undefined
    ? String(payload.modelo_fallback || "").trim()
    : atual.modelo_fallback;
  if (modelo_fallback && !/^[A-Za-z0-9._:@/-]{1,96}$/.test(modelo_fallback)) {
    return { ok: false, status: 400, erro: "modelo_fallback invalido" };
  }

  const segredo_fallback_ref = payload.segredo_fallback_ref !== undefined
    ? String(payload.segredo_fallback_ref || "").trim()
    : atual.segredo_fallback_ref;
  if (segredo_fallback_ref) {
    const p = parseSegredoRef(segredo_fallback_ref);
    if (!p.ok) return { ok: false, status: 400, erro: "segredo_fallback_ref invalido" };
  }

  const limite_rpm = payload.limite_rpm !== undefined ? Number(payload.limite_rpm) : atual.limite_rpm;
  if (!Number.isInteger(limite_rpm) || limite_rpm < 1 || limite_rpm > 100000) {
    return { ok: false, status: 400, erro: "limite_rpm invalido" };
  }

  const limite_tpm = payload.limite_tpm !== undefined ? Number(payload.limite_tpm) : atual.limite_tpm;
  if (!Number.isInteger(limite_tpm) || limite_tpm < 1 || limite_tpm > 100000000) {
    return { ok: false, status: 400, erro: "limite_tpm invalido" };
  }

  const max_tokens = payload.max_tokens !== undefined ? Number(payload.max_tokens) : atual.max_tokens;
  if (!Number.isInteger(max_tokens) || max_tokens < 32 || max_tokens > 32000) {
    return { ok: false, status: 400, erro: "max_tokens invalido" };
  }

  const timeout_ms = payload.timeout_ms !== undefined ? Number(payload.timeout_ms) : atual.timeout_ms;
  if (!Number.isInteger(timeout_ms) || timeout_ms < 500 || timeout_ms > 30000) {
    return { ok: false, status: 400, erro: "timeout_ms invalido" };
  }

  // Ao persistir a primeira alteracao em um ambiente, garante que os demais
  // recursos (em especial `traducao` desligada por padrao!) tambem existam.
  for (const rPadrao of RECURSOS_IA) {
    if (rPadrao === rec) continue;
    const d = defaultRowEfetivoPara(env, amb, rPadrao);
    await env.DB.prepare(
      "INSERT OR IGNORE INTO ia_admin_config " +
      "(ambiente, recurso, habilitado, provedor_primario, modelo_primario, segredo_ref, " +
      "provedor_fallback, modelo_fallback, segredo_fallback_ref, limite_rpm, limite_tpm, max_tokens, timeout_ms, atualizado_em, atualizado_por) " +
      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
    ).bind(
      amb, rPadrao, d.habilitado ? 1 : 0, d.provedor_primario, d.modelo_primario, "",
      "", "", "", d.limite_rpm, d.limite_tpm, d.max_tokens, d.timeout_ms, ts, "padrao"
    ).run();
  }

  await env.DB.prepare(
    "INSERT INTO ia_admin_config " +
    "(ambiente, recurso, habilitado, provedor_primario, modelo_primario, segredo_ref, " +
    "provedor_fallback, modelo_fallback, segredo_fallback_ref, limite_rpm, limite_tpm, max_tokens, timeout_ms, atualizado_em, atualizado_por) " +
    "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) " +
    "ON CONFLICT(ambiente, recurso) DO UPDATE SET " +
    "habilitado = excluded.habilitado, provedor_primario = excluded.provedor_primario, modelo_primario = excluded.modelo_primario, " +
    "segredo_ref = excluded.segredo_ref, provedor_fallback = excluded.provedor_fallback, modelo_fallback = excluded.modelo_fallback, " +
    "segredo_fallback_ref = excluded.segredo_fallback_ref, limite_rpm = excluded.limite_rpm, limite_tpm = excluded.limite_tpm, " +
    "max_tokens = excluded.max_tokens, timeout_ms = excluded.timeout_ms, atualizado_em = excluded.atualizado_em, atualizado_por = excluded.atualizado_por"
  ).bind(
    amb, rec, habilitado ? 1 : 0, provedor_primario, modelo_primario, segredo_ref,
    provedor_fallback, modelo_fallback, segredo_fallback_ref, limite_rpm, limite_tpm, max_tokens, timeout_ms, ts, ator
  ).run();

  invalidarCacheConfig(env, amb);

  const novo = {
    ambiente: amb,
    recurso: rec,
    habilitado,
    ativo: habilitado,
    provedor_primario,
    modelo_primario,
    segredo_ref,
    provedor_fallback,
    modelo_fallback,
    segredo_fallback_ref,
    limite_rpm,
    limite_tpm,
    max_tokens,
    timeout_ms,
    atualizado_em: ts,
    atualizado_por: ator,
  };

  return { ok: true, status: 200, config: novo, anterior: atual };
}

function urlPadraoProvedor(provedor, modelo, urlCustom) {
  if (urlCustom) {
    try {
      const u = new URL(String(urlCustom).trim());
      if (!u.username && !u.password) {
        if (u.protocol === "https:") return u.toString();
        if (u.protocol === "http:" && (u.hostname === "127.0.0.1" || u.hostname === "localhost")) {
          return u.toString();
        }
      }
      return null;
    } catch {
      return null;
    }
  }
  if (provedor === "openai") return "https://api.openai.com/v1/chat/completions";
  if (provedor === "anthropic") return "https://api.anthropic.com/v1/messages";
  if (provedor === "gemini") {
    return `https://generativelanguage.googleapis.com/v1beta/models/${encodeURIComponent(modelo)}:generateContent`;
  }
  return null;
}

function llmLigadoEnv(env) {
  if (env?.FAROL_LLM === undefined || env?.FAROL_LLM === null || env?.FAROL_LLM === "") return true;
  const v = String(env.FAROL_LLM).trim().toLowerCase();
  return v !== "0" && v !== "false" && v !== "off" && v !== "nao" && v !== "desligado";
}

function configurarLegadoEnv(env) {
  if (!llmLigadoEnv(env)) return { ok: false, erro: "farol llm desligado", erro_codigo: "desligado" };
  const chave = typeof env?.FAROL_LLM_KEY === "string" ? env.FAROL_LLM_KEY.trim() : "";
  if (!chave) return { ok: false, erro: "sem chave do llm", erro_codigo: "sem_chave" };
  const pBruto = String(env?.FAROL_LLM_PROVEDOR || "openai").trim().toLowerCase();
  const provedor = pBruto === "google" ? "gemini" : pBruto === "openai-compatible" ? "openai" : pBruto;
  if (!PROVEDORES_LLM_SET.has(provedor)) return { ok: false, erro: "provedor llm invalido", erro_codigo: "sem_chave" };
  const modelo = String(env?.FAROL_LLM_MODELO || MODELO_PADRAO_PROVEDOR[provedor]).trim();
  if (!/^[A-Za-z0-9._:/-]{1,96}$/.test(modelo)) return { ok: false, erro: "modelo llm invalido", erro_codigo: "sem_chave" };
  const url = urlPadraoProvedor(provedor, modelo, env?.FAROL_LLM_URL);
  if (!url) return { ok: false, erro: "url llm invalida", erro_codigo: "sem_chave" };
  return { ok: true, provedor, modelo, url, chave };
}

// Resolve a configuracao efetiva de runtime para um dos recursos de IA.
// Compativel com DBs sem migracao 028 ou sem linhas em `ia_admin_config`
// (degrada transparentemente para env.FAROL_LLM*).
export async function resolverConfigRuntime(env, recurso) {
  const amb = ambienteRuntime(env);
  if (!recursoValido(recurso)) {
    return { ok: false, ambiente: amb, recurso, erro: "recurso invalido", erro_codigo: "desligado" };
  }

  let row = null;
  let ambienteInicializado = false;
  if (env?.DB) {
    let mapa = cachePorDb.get(env.DB);
    if (!mapa) {
      mapa = new Map();
      cachePorDb.set(env.DB, mapa);
    }
    const chaveCache = `${amb}:${recurso}`;
    const agoraMs = Date.now();
    const hit = mapa.get(chaveCache);
    if (hit && hit.expira > agoraMs) {
      row = hit.row;
      ambienteInicializado = hit.ambienteInicializado;
    } else {
      try {
        row = await env.DB.prepare(
          "SELECT ambiente, recurso, habilitado, provedor_primario, modelo_primario, segredo_ref, " +
          "provedor_fallback, modelo_fallback, segredo_fallback_ref, limite_rpm, limite_tpm, max_tokens, timeout_ms " +
          "FROM ia_admin_config WHERE ambiente = ? AND recurso = ?"
        ).bind(amb, recurso).first();
        if (row) {
          ambienteInicializado = true;
        } else {
          const existe = await env.DB.prepare(
            "SELECT 1 AS ok FROM ia_admin_config WHERE ambiente = ? LIMIT 1"
          ).bind(amb).first();
          ambienteInicializado = Boolean(existe?.ok);
        }
      } catch (err) {
        if (ehErroTabelaAusente(err)) {
          // Ambiente comprovadamente sem migracao 028 -> modo legado retrocompativel.
          row = null;
          ambienteInicializado = false;
        } else {
          // Erro operacional de leitura do D1 -> FAIL-CLOSED para IA!
          // Jamais reabilita via FAROL_LLM_KEY; a reproducao da TV segue sem esperar IA.
          return {
            ok: false,
            modo: "erro_d1",
            ambiente: amb,
            recurso,
            habilitado: false,
            motivo: "erro_config_d1",
            erro: "erro ao ler configuracao de ia no D1",
            erro_codigo: "erro_config_d1",
          };
        }
      }
      mapa.set(chaveCache, { row, ambienteInicializado, expira: agoraMs + CACHE_TTL_MS });
    }
  }

  // Modo legado: ambiente comprovadamente sem tabela/linhas no D1 -> usa FAROL_LLM*,
  // EXCETO `traducao`, que permanece desligada por padrao ate liberacao explicita!
  if (!ambienteInicializado || (!row && RECURSOS_SEM_LINHA_SEGUEM_SERVIDOR.has(recurso))) {
    if (recurso === "traducao") {
      return {
        ok: false,
        modo: "legado",
        ambiente: amb,
        recurso,
        habilitado: false,
        erro: "traducao desligada",
        erro_codigo: "desligado",
      };
    }
    const leg = configurarLegadoEnv(env);
    if (!leg.ok) {
      return {
        ok: false,
        modo: "legado",
        ambiente: amb,
        recurso,
        habilitado: false,
        erro: leg.erro,
        erro_codigo: leg.erro_codigo,
      };
    }
    const padrao = CONFIG_PADRAO_RECURSO[recurso];
    // Sem linha gravada, estas rotas seguem sem teto por minuto, como sempre foi.
    const semTeto = RECURSOS_SEM_LINHA_SEGUEM_SERVIDOR.has(recurso);
    return {
      ok: true,
      modo: "legado",
      ambiente: amb,
      recurso,
      habilitado: true,
      provedor: leg.provedor,
      modelo: leg.modelo,
      url: leg.url,
      chave: leg.chave,
      fallback: null,
      limite_rpm: semTeto ? 0 : padrao.limite_rpm,
      limite_tpm: semTeto ? 0 : padrao.limite_tpm,
      max_tokens: padrao.max_tokens,
      timeout_ms: padrao.timeout_ms,
    };
  }

  const cfg = normalizarRowDb(row, amb, recurso);
  if (!llmLigadoEnv(env) || !cfg.habilitado) {
    return {
      ok: false,
      modo: "admin",
      ambiente: amb,
      recurso,
      habilitado: false,
      provedor: cfg.provedor_primario,
      modelo: cfg.modelo_primario,
      erro: recurso === "traducao" ? "traducao desligada" : "recurso desligado",
      erro_codigo: "desligado",
    };
  }

  if (!PROVEDORES_LLM_SET.has(cfg.provedor_primario)) {
    return {
      ok: false,
      modo: "admin",
      ambiente: amb,
      recurso,
      habilitado: true,
      provedor: cfg.provedor_primario,
      modelo: cfg.modelo_primario,
      erro: "provedor nao suportado para execucao",
      erro_codigo: "sem_chave",
    };
  }

  const chavePrimaria = cfg.segredo_ref
    ? await resolverSegredoRuntime(env, cfg.segredo_ref)
    : (typeof env?.FAROL_LLM_KEY === "string" ? env.FAROL_LLM_KEY.trim() : "");

  if (!chavePrimaria) {
    return {
      ok: false,
      modo: "admin",
      ambiente: amb,
      recurso,
      habilitado: true,
      provedor: cfg.provedor_primario,
      modelo: cfg.modelo_primario,
      erro: "sem chave do llm",
      erro_codigo: "sem_chave",
    };
  }

  const urlPrimaria = urlPadraoProvedor(cfg.provedor_primario, cfg.modelo_primario, env?.FAROL_LLM_URL);
  if (!urlPrimaria) {
    return {
      ok: false,
      modo: "admin",
      ambiente: amb,
      recurso,
      erro: "url llm invalida",
      erro_codigo: "sem_chave",
    };
  }

  let fallback = null;
  if (cfg.provedor_fallback && PROVEDORES_LLM_SET.has(cfg.provedor_fallback)) {
    const modeloFb = cfg.modelo_fallback || MODELO_PADRAO_PROVEDOR[cfg.provedor_fallback];
    const chaveFb = cfg.segredo_fallback_ref
      ? await resolverSegredoRuntime(env, cfg.segredo_fallback_ref)
      : (typeof env?.FAROL_LLM_FALLBACK_KEY === "string" && env.FAROL_LLM_FALLBACK_KEY.trim()
        ? env.FAROL_LLM_FALLBACK_KEY.trim()
        : (cfg.provedor_fallback === cfg.provedor_primario ? chavePrimaria : ""));
    const urlFb = urlPadraoProvedor(cfg.provedor_fallback, modeloFb, env?.FAROL_LLM_FALLBACK_URL);
    if (chaveFb && urlFb) {
      fallback = {
        provedor: cfg.provedor_fallback,
        modelo: modeloFb,
        url: urlFb,
        chave: chaveFb,
      };
    }
  }

  return {
    ok: true,
    modo: "admin",
    ambiente: amb,
    recurso,
    habilitado: true,
    provedor: cfg.provedor_primario,
    modelo: cfg.modelo_primario,
    url: urlPrimaria,
    chave: chavePrimaria,
    fallback,
    limite_rpm: cfg.limite_rpm,
    limite_tpm: cfg.limite_tpm,
    max_tokens: cfg.max_tokens,
    timeout_ms: cfg.timeout_ms,
  };
}
