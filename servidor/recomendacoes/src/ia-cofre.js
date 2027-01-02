// Cofre de segredos por referencia (vault://<ambiente>/<provedor>/<slot>).
// Nunca persiste valores brutos de segredos em D1, logs ou respostas HTTP.
// Adapters plugaveis: CloudflareEnvSecretAdapter (producao/Workers),
// MemoryVaultAdapter (testes) e contrato base para EncryptedFileVaultAdapter (local).

import { ErroBancoIndisponivel } from "./ia-erros.js";

const REF_RE = /^vault:\/\/(dev|staging|prod)\/([a-z0-9_-]{2,24})\/([a-z0-9_-]{2,32})$/;
const BINDING_ENV_RE = /^[A-Z][A-Z0-9_]{1,63}$/;

// Bindings internos do worker que NUNCA podem ser usados como chave de provedor IA.
const BINDINGS_RESERVADOS = new Set([
  "ADMIN_API_TOKEN",
  "ADMIN_VIEWER_TOKEN",
  "ADMIN_COOKIE_SECRET",
  "DIAG_TOKEN",
  "LOGLINK_TOKEN",
  "SALA_SEGREDO",
  "FAROL_SAL",
  "SUPABASE_URL",
  "SUPABASE_ANON_KEY",
  "VAPID_PRIVADA",
  "TRAKT_CLIENT_ID",
  "APPLE_MUSIC_P8",
]);

export const ESTADOS_SEGREDO = Object.freeze([
  "ativa",
  "pendente",
  "revogada",
  "expirada",
  "ausente",
]);

const ESTADOS_SET = new Set(ESTADOS_SEGREDO);

const BINDINGS_IA_LEGADO_EXATOS = new Set([
  "FAROL_LLM_KEY",
  "FAROL_LLM_CHAVE",
  "FAROL_LLM_FALLBACK_KEY",
]);

function bindingPertenceAoEscopoIa(binding) {
  return binding.startsWith("IA_") || BINDINGS_IA_LEGADO_EXATOS.has(binding);
}

export function normalizarSegredoRef(entrada) {
  if (typeof entrada !== "string") return "";
  let s = entrada.trim();
  try { s = decodeURIComponent(s); } catch { /* mantem original */ }
  s = s.trim();
  if (s && !s.startsWith("vault://") && /^(dev|staging|prod)\/[a-z0-9_-]{2,24}\/[a-z0-9_-]{2,32}$/.test(s)) {
    s = "vault://" + s;
  }
  return s;
}

export function parseSegredoRef(refId) {
  const norm = normalizarSegredoRef(refId);
  const m = REF_RE.exec(norm);
  if (!m) {
    return {
      ok: false,
      erro: "referencia invalida: use o formato vault://<ambiente>/<provedor>/<slot>",
    };
  }
  return {
    ok: true,
    ref_id: norm,
    ambiente: m[1],
    provedor: m[2],
    slot: m[3],
  };
}

export function mascararSegredo(valor) {
  if (typeof valor !== "string") return "";
  const limpo = valor.trim();
  if (!limpo) return "";
  if (limpo.length < 8) return "***";
  const ultimos4 = limpo.slice(-4);
  for (const prefixo of ["sk-ant-", "sk-proj-", "sk-", "AIza", "nv_"]) {
    if (limpo.startsWith(prefixo) && limpo.length >= prefixo.length + 6) {
      return `${prefixo}...${ultimos4}`;
    }
  }
  if (limpo.length >= 10) {
    return `${limpo.slice(0, 2)}...${ultimos4}`;
  }
  return `***${ultimos4}`;
}

export function validarBindingEnv(bindingEnv) {
  if (bindingEnv === undefined || bindingEnv === null || bindingEnv === "") {
    return { ok: true, binding_env: "" };
  }
  if (typeof bindingEnv !== "string") return { ok: false, erro: "binding_env invalido" };
  const limpo = bindingEnv.trim();
  if (!BINDING_ENV_RE.test(limpo) || BINDINGS_RESERVADOS.has(limpo) || !bindingPertenceAoEscopoIa(limpo)) {
    return { ok: false, erro: "binding_env invalido, reservado ou fora do escopo de IA" };
  }
  return { ok: true, binding_env: limpo };
}

// Contrato base para adapters plugaveis (incluindo EncryptedFileVaultAdapter da Onda 2).
export class VaultAdapterBase {
  constructor(nome, podeEscrever = false) {
    this.nome = nome;
    this.podeEscrever = Boolean(podeEscrever);
  }
  async ler(_refId, _meta) { return null; }
  async gravar(_refId, _valor, _meta) {
    return { ok: false, erro: "adapter somente leitura" };
  }
  async remover(_refId, _meta) { return { ok: true }; }
  async existe(refId, meta) {
    const v = await this.ler(refId, meta);
    return typeof v === "string" && v.length > 0;
  }
}

// Adapter padrao de Cloudflare Workers: resolve referencias exclusivamente via
// bindings de Cloudflare Secrets em `env` (nunca persiste valor bruto em D1/KV).
export class CloudflareEnvSecretAdapter extends VaultAdapterBase {
  #env;
  constructor(env) {
    super("cloudflare-env", false);
    this.#env = env || {};
  }
  async ler(refId, meta = {}) {
    const binding = meta?.binding_env || "";
    if (binding && BINDING_ENV_RE.test(binding) && !BINDINGS_RESERVADOS.has(binding) && bindingPertenceAoEscopoIa(binding)) {
      const val = this.#env?.[binding];
      if (typeof val === "string" && val.trim()) return val.trim();
    }
    const parsed = parseSegredoRef(refId);
    if (parsed.ok) {
      const autoKey = `IA_SECRET_${parsed.ambiente}_${parsed.provedor}_${parsed.slot}`
        .toUpperCase()
        .replace(/[^A-Z0-9_]/g, "_");
      if (!BINDINGS_RESERVADOS.has(autoKey)) {
        const val = this.#env?.[autoKey];
        if (typeof val === "string" && val.trim()) return val.trim();
      }
    }
    return null;
  }
  async gravar(_refId, valor, _meta = {}) {
    // Write-only em modo Cloudflare: retorna apenas identificacao mascarada e descarta o valor.
    return {
      ok: true,
      persistido_no_cofre: false,
      identificacao_mascarada: mascararSegredo(valor),
    };
  }
  async remover(_refId, _meta = {}) {
    return { ok: true };
  }
}

// Adapter em memoria para testes automatizados (campo privado impede vazamento via JSON/Object.keys).
export class MemoryVaultAdapter extends VaultAdapterBase {
  #segredos = new Map();
  constructor(iniciais = {}) {
    super("memory-vault", true);
    if (iniciais && typeof iniciais === "object") {
      for (const [k, v] of Object.entries(iniciais)) {
        if (typeof v === "string" && v.trim()) this.#segredos.set(k, v.trim());
      }
    }
  }
  async ler(refId) {
    return this.#segredos.get(refId) ?? null;
  }
  async gravar(refId, valor) {
    const limpo = typeof valor === "string" ? valor.trim() : "";
    if (!limpo) return { ok: false, erro: "segredo vazio" };
    this.#segredos.set(refId, limpo);
    return {
      ok: true,
      persistido_no_cofre: true,
      identificacao_mascarada: mascararSegredo(limpo),
    };
  }
  async remover(refId) {
    this.#segredos.delete(refId);
    return { ok: true };
  }
  toJSON() {
    return { adapter: this.nome, total_refs: this.#segredos.size };
  }
}

export function obterCofreAdapter(env) {
  if (env?.VAULT_ADAPTER && typeof env.VAULT_ADAPTER.ler === "function") {
    return env.VAULT_ADAPTER;
  }
  if (env?.__VAULT_ADAPTER__ && typeof env.__VAULT_ADAPTER__.ler === "function") {
    return env.__VAULT_ADAPTER__;
  }
  return new CloudflareEnvSecretAdapter(env);
}

function sanitizarMetaSaida(row) {
  if (!row) return null;
  const parsed = parseSegredoRef(row.ref_id);
  return {
    ref_id: row.ref_id,
    ambiente: row.ambiente,
    provedor: row.provedor,
    slot: row.slot || (parsed.ok ? parsed.slot : "primary"),
    rotulo: row.rotulo || "",
    estado: ESTADOS_SET.has(row.estado) ? row.estado : "pendente",
    identificacao_mascarada: row.identificacao_mascarada || "",
    binding_env: row.binding_env || "",
    versao: Number(row.versao) || 1,
    atualizado_em: Number(row.atualizado_em) || 0,
    atualizado_por: row.atualizado_por || "sistema",
    rotacionado_em: row.rotacionado_em != null ? Number(row.rotacionado_em) : null,
  };
}

// `estrito`: propaga ErroBancoIndisponivel em vez de devolver lista vazia, para
// o painel nunca mostrar "nenhuma chave" quando na verdade nao conseguiu ler.
export async function listarSegredos(env, { ambiente = "", estrito = false } = {}) {
  if (!env?.DB) {
    if (estrito) throw new ErroBancoIndisponivel();
    return [];
  }
  const conds = [];
  const binds = [];
  if (ambiente && ["dev", "staging", "prod"].includes(ambiente)) {
    conds.push("ambiente = ?");
    binds.push(ambiente);
  }
  const where = conds.length ? "WHERE " + conds.join(" AND ") : "";
  try {
    const res = await env.DB.prepare(
      `SELECT ref_id, ambiente, provedor, slot, rotulo, estado, identificacao_mascarada, binding_env, versao, atualizado_em, atualizado_por, rotacionado_em ` +
      `FROM ia_segredo_ref ${where} ORDER BY ambiente ASC, provedor ASC, slot ASC`
    ).bind(...binds).all();
    return (res?.results || []).map(sanitizarMetaSaida);
  } catch (err) {
    if (estrito) throw new ErroBancoIndisponivel(err);
    return [];
  }
}

export async function buscarSegredoMeta(env, refId, { estrito = false } = {}) {
  if (!env?.DB) {
    if (estrito) throw new ErroBancoIndisponivel();
    return null;
  }
  const norm = normalizarSegredoRef(refId);
  try {
    const row = await env.DB.prepare(
      "SELECT ref_id, ambiente, provedor, slot, rotulo, estado, identificacao_mascarada, binding_env, versao, atualizado_em, atualizado_por, rotacionado_em " +
      "FROM ia_segredo_ref WHERE ref_id = ?"
    ).bind(norm).first();
    return sanitizarMetaSaida(row);
  } catch (err) {
    if (estrito) throw new ErroBancoIndisponivel(err);
    return null;
  }
}

export async function cadastrarSegredo(env, payload, ator = "admin", ts = Math.floor(Date.now() / 1000)) {
  if (!payload || typeof payload !== "object" || Array.isArray(payload)) {
    return { ok: false, status: 400, erro: "corpo invalido" };
  }
  let refBruta = payload.ref_id;
  if (!refBruta && payload.ambiente && payload.provedor && payload.slot) {
    refBruta = `vault://${String(payload.ambiente).trim()}/${String(payload.provedor).trim()}/${String(payload.slot).trim()}`;
  }
  const parsed = parseSegredoRef(refBruta);
  if (!parsed.ok) return { ok: false, status: 400, erro: parsed.erro };

  if (payload.ambiente && payload.ambiente !== parsed.ambiente) {
    return { ok: false, status: 400, erro: "ambiente divergente da referencia vault://" };
  }
  if (payload.provedor && payload.provedor !== parsed.provedor) {
    return { ok: false, status: 400, erro: "provedor divergente da referencia vault://" };
  }

  const valBinding = validarBindingEnv(payload.binding_env);
  if (!valBinding.ok) return { ok: false, status: 400, erro: valBinding.erro };

  const rotulo = String(payload.rotulo || `${parsed.provedor} (${parsed.slot})`)
    .replace(/[\u0000-\u001f\u007f]/g, " ")
    .trim()
    .slice(0, 80);

  const existente = await buscarSegredoMeta(env, parsed.ref_id, { estrito: true });
  if (existente) {
    return {
      ok: false,
      status: 409,
      erro: "segredo_ja_existe",
      detalhe: "A referencia ja existe; use a rota de rotacao para trocar valor, binding ou metadados sem quebrar recursos vinculados.",
    };
  }

  const valorBruto = typeof payload.valor === "string" ? payload.valor.trim()
    : typeof payload.segredo === "string" ? payload.segredo.trim()
    : typeof payload.chave === "string" ? payload.chave.trim()
    : "";

  const adapter = obterCofreAdapter(env);
  let mascara = "";
  let estadoPadrao = "pendente";

  if (valorBruto) {
    const gr = await adapter.gravar(parsed.ref_id, valorBruto, {
      ambiente: parsed.ambiente,
      provedor: parsed.provedor,
      slot: parsed.slot,
      binding_env: valBinding.binding_env,
    });
    if (!gr.ok) return { ok: false, status: 400, erro: gr.erro || "falha ao gravar no cofre" };
    mascara = gr.identificacao_mascarada || mascararSegredo(valorBruto);
    if (gr.persistido_no_cofre) {
      estadoPadrao = "ativa";
    } else if (valBinding.binding_env && typeof env?.[valBinding.binding_env] === "string" && env[valBinding.binding_env].trim()) {
      estadoPadrao = "ativa";
    } else {
      // Valor descartado em modo Cloudflare sem cofre local: aguarda `wrangler secret put`.
      estadoPadrao = "pendente";
    }
  } else if (valBinding.binding_env) {
    const existente = await adapter.ler(parsed.ref_id, { binding_env: valBinding.binding_env });
    if (existente) {
      mascara = mascararSegredo(existente);
      estadoPadrao = "ativa";
    } else {
      estadoPadrao = "ausente";
    }
  }

  let estado = estadoPadrao;
  if (payload.estado !== undefined) {
    if (!ESTADOS_SET.has(payload.estado)) return { ok: false, status: 400, erro: "estado invalido" };
    estado = payload.estado;
  }

  const versao = 1;

  try {
    await env.DB.prepare(
      "INSERT INTO ia_segredo_ref (ref_id, ambiente, provedor, slot, rotulo, estado, identificacao_mascarada, binding_env, versao, atualizado_em, atualizado_por, rotacionado_em) " +
      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
    ).bind(
      parsed.ref_id,
      parsed.ambiente,
      parsed.provedor,
      parsed.slot,
      rotulo,
      estado,
      mascara,
      valBinding.binding_env,
      versao,
      ts,
      ator,
      null
    ).run();
  } catch (err) {
    if (/constraint|unique/i.test(String(err?.message || err))) {
      return {
        ok: false,
        status: 409,
        erro: "segredo_ja_existe",
        detalhe: "A referencia ja existe; use a rota de rotacao para trocar valor, binding ou metadados sem quebrar recursos vinculados.",
      };
    }
    throw err;
  }

  const salvo = await buscarSegredoMeta(env, parsed.ref_id);
  return { ok: true, status: 201, segredo: salvo };
}

export async function rotacionarSegredo(env, refId, payload = {}, ator = "admin", ts = Math.floor(Date.now() / 1000)) {
  const parsed = parseSegredoRef(refId || payload?.ref_id);
  if (!parsed.ok) return { ok: false, status: 400, erro: parsed.erro };

  const existente = await buscarSegredoMeta(env, parsed.ref_id, { estrito: true });
  if (!existente) return { ok: false, status: 404, erro: "referencia de segredo nao encontrada" };

  const valBinding = payload?.binding_env !== undefined
    ? validarBindingEnv(payload.binding_env)
    : { ok: true, binding_env: existente.binding_env };
  if (!valBinding.ok) return { ok: false, status: 400, erro: valBinding.erro };

  const valorBruto = typeof payload?.valor === "string" ? payload.valor.trim()
    : typeof payload?.segredo === "string" ? payload.segredo.trim()
    : typeof payload?.chave === "string" ? payload.chave.trim()
    : "";

  if (!valorBruto && !valBinding.binding_env) {
    return { ok: false, status: 400, erro: "informe novo valor write-only ou binding_env para rotacionar" };
  }

  const adapter = obterCofreAdapter(env);
  let mascara = existente.identificacao_mascarada;
  let novoEstado = existente.estado;

  if (valorBruto) {
    const gr = await adapter.gravar(parsed.ref_id, valorBruto, {
      ambiente: parsed.ambiente,
      provedor: parsed.provedor,
      slot: parsed.slot,
      binding_env: valBinding.binding_env,
    });
    if (!gr.ok) return { ok: false, status: 400, erro: gr.erro || "falha ao rotacionar no cofre" };
    mascara = gr.identificacao_mascarada || mascararSegredo(valorBruto);
    if (gr.persistido_no_cofre) {
      novoEstado = "ativa";
    } else {
      const resolvido = valBinding.binding_env
        ? await adapter.ler(parsed.ref_id, { binding_env: valBinding.binding_env })
        : null;
      if (!resolvido || resolvido !== valorBruto) {
        return {
          ok: false,
          status: 409,
          erro: "rotacao_nao_persistida",
          detalhe: "O adapter de Cloudflare Secrets e somente-leitura; aplique o novo valor com wrangler secret put antes de confirmar a rotacao.",
        };
      }
      novoEstado = "ativa";
    }
  } else if (valBinding.binding_env) {
    const resolvido = await adapter.ler(parsed.ref_id, { binding_env: valBinding.binding_env });
    if (resolvido) {
      mascara = mascararSegredo(resolvido);
      novoEstado = "ativa";
    } else {
      novoEstado = "pendente";
    }
  }

  const novaVersao = existente.versao + 1;
  await env.DB.prepare(
    "UPDATE ia_segredo_ref SET estado = ?, identificacao_mascarada = ?, binding_env = ?, versao = ?, atualizado_em = ?, atualizado_por = ?, rotacionado_em = ? WHERE ref_id = ?"
  ).bind(novoEstado, mascara, valBinding.binding_env, novaVersao, ts, ator, ts, parsed.ref_id).run();

  const salvo = await buscarSegredoMeta(env, parsed.ref_id);
  return { ok: true, status: 200, segredo: salvo, versao_anterior: existente.versao };
}

export async function alterarEstadoSegredo(env, refId, novoEstado, ator = "admin", ts = Math.floor(Date.now() / 1000)) {
  const parsed = parseSegredoRef(refId);
  if (!parsed.ok) return { ok: false, status: 400, erro: parsed.erro };
  if (!ESTADOS_SET.has(novoEstado)) return { ok: false, status: 400, erro: "estado invalido" };

  const existente = await buscarSegredoMeta(env, parsed.ref_id, { estrito: true });
  if (!existente) return { ok: false, status: 404, erro: "referencia de segredo nao encontrada" };

  if (novoEstado === "revogada") {
    const adapter = obterCofreAdapter(env);
    try { await adapter.remover(parsed.ref_id, existente); } catch {}
  }

  await env.DB.prepare(
    "UPDATE ia_segredo_ref SET estado = ?, atualizado_em = ?, atualizado_por = ? WHERE ref_id = ?"
  ).bind(novoEstado, ts, ator, parsed.ref_id).run();

  const salvo = await buscarSegredoMeta(env, parsed.ref_id);
  return { ok: true, status: 200, segredo: salvo, estado_anterior: existente.estado };
}

export async function revogarSegredo(env, refId, ator = "admin", ts = Math.floor(Date.now() / 1000)) {
  return alterarEstadoSegredo(env, refId, "revogada", ator, ts);
}

// Uso interno exclusivo do worker (nunca expor em resposta HTTP ou auditoria).
export async function resolverSegredoRuntime(env, refId) {
  if (!refId || typeof refId !== "string") return null;
  const parsed = parseSegredoRef(refId);
  if (!parsed.ok) return null;

  const adapter = obterCofreAdapter(env);
  let meta = null;
  if (env?.DB) {
    try {
      meta = await env.DB.prepare(
        "SELECT ref_id, estado, binding_env FROM ia_segredo_ref WHERE ref_id = ?"
      ).bind(parsed.ref_id).first();
    } catch {
      meta = null;
    }
  }
  if (meta && meta.estado !== "ativa") return null;
  try {
    const valor = await adapter.ler(parsed.ref_id, meta || {});
    return typeof valor === "string" && valor.trim() ? valor.trim() : null;
  } catch {
    return null;
  }
}
