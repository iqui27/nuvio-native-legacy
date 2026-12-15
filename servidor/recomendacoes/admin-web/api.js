// Cliente HTTP + formatadores pt-BR + construtores DOM seguros (zero innerHTML).
// Regra inviolavel: fmtValorOuIndisponivel() JAMAIS exibe 0, 0% ou R$ 0,00
// quando o valor e null/undefined/NaN (sempre exibe "Indisponível").

const SVG_NS = "http://www.w3.org/2000/svg";

const NF_INT = new Intl.NumberFormat("pt-BR", { maximumFractionDigits: 0 });
const NF_DEC_2 = new Intl.NumberFormat("pt-BR", { minimumFractionDigits: 2, maximumFractionDigits: 2 });
const NF_BRL_2 = new Intl.NumberFormat("pt-BR", { style: "currency", currency: "BRL", minimumFractionDigits: 2, maximumFractionDigits: 2 });
const NF_BRL_4 = new Intl.NumberFormat("pt-BR", { style: "currency", currency: "BRL", minimumFractionDigits: 4, maximumFractionDigits: 4 });
const NF_USD_2 = new Intl.NumberFormat("pt-BR", { style: "currency", currency: "USD", minimumFractionDigits: 2, maximumFractionDigits: 2 });
const NF_USD_4 = new Intl.NumberFormat("pt-BR", { style: "currency", currency: "USD", minimumFractionDigits: 4, maximumFractionDigits: 4 });
const DT_COMPLETA = new Intl.DateTimeFormat("pt-BR", {
  day: "2-digit",
  month: "2-digit",
  year: "numeric",
  hour: "2-digit",
  minute: "2-digit",
  second: "2-digit",
});
const DT_DATA = new Intl.DateTimeFormat("pt-BR", {
  day: "2-digit",
  month: "2-digit",
  year: "numeric",
});

export const ROTULOS_RECURSO = Object.freeze({
  farol_busca: "Busca do Farol",
  farol_assistente: "Assistente do Farol",
  selecao_fontes: "Seleção de fontes",
  escolha_legendas: "Escolha de legendas",
  traducao: "Tradução",
});

export const ORDEM_RECURSOS = Object.freeze([
  "farol_busca",
  "farol_assistente",
  "selecao_fontes",
  "escolha_legendas",
  "traducao",
]);

export const ROTULOS_PROVEDOR = Object.freeze({
  openai: "OpenAI",
  anthropic: "Anthropic",
  gemini: "Google Gemini",
  cloudflare: "Cloudflare AI",
  deepl: "DeepL",
  local: "Local (regras)",
  nenhum: "Nenhum",
});

export const ROTULOS_AMBIENTE = Object.freeze({
  dev: "Desenvolvimento (dev)",
  staging: "Homologação (staging)",
  prod: "Produção (prod)",
  global: "Global",
});

export const ROTULOS_ACAO_AUDITORIA = Object.freeze({
  login_admin: "Login administrativo",
  login_negado: "Acesso negado (login)",
  atualizar_config: "Configuração atualizada",
  atualizar_orcamento: "Orçamento atualizado",
  criar_tarifa: "Tarifa cadastrada",
  cadastrar_segredo: "Referência de chave cadastrada",
  rotacionar_segredo: "Chave rotacionada",
  alterar_estado_segredo: "Estado de chave alterado",
  revogar_segredo: "Chave revogada",
});

export const ACOES_OPERACAO_CHAVE = new Set([
  "cadastrar_segredo",
  "rotacionar_segredo",
  "alterar_estado_segredo",
  "revogar_segredo",
]);

export const ROTULOS_ERRO_TELEMETRIA = Object.freeze({
  http_429: "Limite HTTP 429",
  http_5xx: "Erro HTTP 5xx",
  http_4xx: "Erro HTTP 4xx",
  timeout: "Timeout",
  schema_invalido: "Schema inválido",
  rede: "Falha de rede",
  desligado: "Recurso desligado",
  sem_chave: "Sem chave configurada",
  cota_excedida: "Cota excedida",
  limite_rpm_excedido: "Limite RPM excedido",
  limite_tpm_excedido: "Limite TPM excedido",
  erro_config_d1: "Erro de configuração D1",
  sem_consentimento: "Sem consentimento",
  desconhecido: "Desconhecido",
});

export function rotuloRecurso(chave) {
  return ROTULOS_RECURSO[chave] || String(chave || "—");
}

export function rotuloProvedor(chave) {
  return ROTULOS_PROVEDOR[chave] || String(chave || "—");
}

export function rotuloAcao(chave) {
  return ROTULOS_ACAO_AUDITORIA[chave] || String(chave || "—");
}

export function rotuloErro(chave) {
  return ROTULOS_ERRO_TELEMETRIA[chave] || String(chave || "desconhecido");
}

// Helper obrigatorio: NUNCA exibe 0, 0% ou R$ 0,00 quando o valor e null/ausente.
export function fmtValorOuIndisponivel(valor, formatador = (v) => String(v)) {
  if (valor === null || valor === undefined || valor === "") {
    return "Indisponível";
  }
  const num = Number(valor);
  if (Number.isNaN(num)) {
    return "Indisponível";
  }
  return formatador(num);
}

export function fmtMoedaBrl(valor) {
  return fmtValorOuIndisponivel(valor, (n) => {
    if (n === 0) return NF_BRL_2.format(0);
    if (Math.abs(n) < 1) return NF_BRL_4.format(n);
    return NF_BRL_2.format(n);
  });
}

export function fmtMoedaUsd(valor) {
  return fmtValorOuIndisponivel(valor, (n) => {
    if (n === 0) return NF_USD_2.format(0);
    if (Math.abs(n) < 1) return NF_USD_4.format(n);
    return NF_USD_2.format(n);
  });
}

export function fmtPct(valor) {
  return fmtValorOuIndisponivel(valor, (n) => `${NF_DEC_2.format(n)}%`);
}

export function fmtDeltaPp(valor) {
  return fmtValorOuIndisponivel(valor, (n) => {
    const sinal = n > 0 ? "+" : "";
    return `${sinal}${NF_DEC_2.format(n)} p.p.`;
  });
}

export function fmtInt(valor) {
  return fmtValorOuIndisponivel(valor, (n) => NF_INT.format(Math.round(n)));
}

export function fmtMs(valor) {
  return fmtValorOuIndisponivel(valor, (n) => `${NF_INT.format(Math.round(n))} ms`);
}

export function fmtDataHora(tsSec) {
  const n = Number(tsSec);
  if (!Number.isFinite(n) || n <= 0) return "—";
  return DT_COMPLETA.format(new Date(n * 1000));
}

export function fmtDataCurta(tsSec) {
  const n = Number(tsSec);
  if (!Number.isFinite(n) || n <= 0) return "—";
  return DT_DATA.format(new Date(n * 1000));
}

export function fmtDiaIso(diaStr) {
  if (typeof diaStr !== "string" || !/^\d{4}-\d{2}-\d{2}$/.test(diaStr)) {
    return diaStr || "—";
  }
  const [y, m, d] = diaStr.split("-");
  return `${d}/${m}/${y}`;
}

export function fmtStatusCusto(status) {
  switch (status) {
    case "confirmed": return { rotulo: "Confirmado", classe: "badge-ok" };
    case "estimated": return { rotulo: "Estimado", classe: "badge-warn" };
    case "partial": return { rotulo: "Parcial (há indisponíveis)", classe: "badge-warn" };
    case "unavailable": return { rotulo: "Indisponível", classe: "badge-unavail" };
    default: return { rotulo: "Indisponível", classe: "badge-unavail" };
  }
}

export function fmtStatusAlerta(status) {
  switch (status) {
    case "ok": return { rotulo: "Dentro do orçamento (OK)", classe: "badge-ok" };
    case "aviso": return { rotulo: "Aviso (≥ 80%)", classe: "badge-warn" };
    case "critico": return { rotulo: "Crítico (≥ 100%)", classe: "badge-danger" };
    case "indisponivel": return { rotulo: "Indisponível", classe: "badge-unavail" };
    default: return { rotulo: "Indisponível", classe: "badge-unavail" };
  }
}

export function fmtEstadoSegredo(estado) {
  switch (estado) {
    case "ativa": return { rotulo: "Ativa", classe: "badge-ok" };
    case "pendente": return { rotulo: "Pendente", classe: "badge-warn" };
    case "revogada": return { rotulo: "Revogada", classe: "badge-danger" };
    case "expirada": return { rotulo: "Expirada", classe: "badge-danger" };
    case "ausente": return { rotulo: "Ausente", classe: "badge-unavail" };
    default: return { rotulo: String(estado || "Pendente"), classe: "badge-muted" };
  }
}

// ---------- Construtores DOM seguros (ZERO innerHTML em toda a UI) ----------

export function limparNo(node) {
  while (node.firstChild) node.removeChild(node.firstChild);
}

export function el(tag, attrs = null, ...filhos) {
  const node = document.createElement(tag);
  if (attrs && typeof attrs === "object") {
    for (const [k, v] of Object.entries(attrs)) {
      if (v === undefined || v === null || v === false) continue;
      if (k === "class" || k === "className") {
        node.className = String(v);
      } else if (k === "text") {
        node.textContent = String(v);
      } else if (k === "dataset" && typeof v === "object") {
        for (const [dk, dv] of Object.entries(v)) {
          if (dv !== undefined && dv !== null) node.dataset[dk] = String(dv);
        }
      } else if (k.startsWith("on") && typeof v === "function") {
        node.addEventListener(k.slice(2).toLowerCase(), v);
      } else if (k === "checked" || k === "disabled" || k === "selected" || k === "readOnly" || k === "required") {
        node[k] = Boolean(v);
      } else if (k === "value") {
        node.value = String(v);
      } else {
        node.setAttribute(k, String(v));
      }
    }
  }
  const anexar = (item) => {
    if (item === null || item === undefined || item === false) return;
    if (Array.isArray(item)) {
      for (const sub of item) anexar(sub);
    } else if (item instanceof Node) {
      node.appendChild(item);
    } else {
      node.appendChild(document.createTextNode(String(item)));
    }
  };
  for (const f of filhos) anexar(f);
  return node;
}

export function svgEl(tag, attrs = null, ...filhos) {
  const node = document.createElementNS(SVG_NS, tag);
  if (attrs && typeof attrs === "object") {
    for (const [k, v] of Object.entries(attrs)) {
      if (v === undefined || v === null || v === false) continue;
      if (k === "text") {
        node.textContent = String(v);
      } else {
        node.setAttribute(k, String(v));
      }
    }
  }
  for (const f of filhos) {
    if (f === null || f === undefined || f === false) continue;
    if (Array.isArray(f)) {
      for (const sub of f) {
        if (sub instanceof Node) node.appendChild(sub);
      }
    } else if (f instanceof Node) {
      node.appendChild(f);
    } else {
      node.appendChild(document.createTextNode(String(f)));
    }
  }
  return node;
}

// ---------- Cliente HTTP da API Admin ----------

let onNaoAutenticadoCb = null;

export function definirCallbackNaoAutenticado(cb) {
  onNaoAutenticadoCb = typeof cb === "function" ? cb : null;
}

export class ErroApiAdmin extends Error {
  constructor(mensagem, { status = 0, codigo = "", detalhe = "", dados = null } = {}) {
    super(mensagem);
    this.name = "ErroApiAdmin";
    this.status = status;
    this.codigo = codigo;
    this.detalhe = detalhe;
    this.dados = dados;
  }
}

function mensagemErroLegivel(status, codigo, detalhe) {
  if (status === 503) {
    return detalhe || "Painel administrativo indisponível (503 fail-closed): verifique ADMIN_API_TOKEN.";
  }
  if (status === 403) {
    return detalhe || "Ação bloqueada (403): esta operação exige perfil administrador (role admin).";
  }
  if (status === 401) {
    if (codigo === "credencial_invalida") return "Token administrativo inválido ou recusado (401).";
    return "Sessão ausente ou expirada (401). Faça login novamente.";
  }
  if (detalhe) return detalhe;
  if (codigo) return `Erro na API (${status}): ${codigo}`;
  return `Falha ao comunicar com o servidor (${status || "rede"}).`;
}

export async function reqAdmin(caminho, {
  method = "GET",
  body = undefined,
  dispararLogoutEm401 = true,
} = {}) {
  const headers = { accept: "application/json" };
  let corpoStr = undefined;
  if (body !== undefined) {
    headers["content-type"] = "application/json";
    corpoStr = JSON.stringify(body);
  }

  let resp;
  try {
    resp = await fetch(caminho, {
      method,
      credentials: "same-origin",
      cache: "no-store",
      headers,
      body: corpoStr,
    });
  } catch {
    throw new ErroApiAdmin("Não foi possível alcançar a API do painel local.", {
      status: 0,
      codigo: "erro_rede",
    });
  }

  let dados = null;
  try {
    const texto = await resp.text();
    if (texto.trim()) dados = JSON.parse(texto);
  } catch {
    dados = null;
  }

  if (!resp.ok) {
    const codigo = typeof dados?.erro === "string" ? dados.erro : "";
    const detalhe = typeof dados?.detalhe === "string" ? dados.detalhe : "";
    if (resp.status === 401 && dispararLogoutEm401 && onNaoAutenticadoCb) {
      onNaoAutenticadoCb();
    }
    throw new ErroApiAdmin(mensagemErroLegivel(resp.status, codigo, detalhe), {
      status: resp.status,
      codigo,
      detalhe,
      dados,
    });
  }

  return dados;
}

function queryString(params) {
  const qs = new URLSearchParams();
  for (const [k, v] of Object.entries(params || {})) {
    if (v !== undefined && v !== null && String(v).trim() !== "") {
      qs.set(k, String(v).trim());
    }
  }
  const s = qs.toString();
  return s ? `?${s}` : "";
}

export async function obterMetaLocal() {
  try {
    const resp = await fetch("/admin/meta-local.json", {
      credentials: "same-origin",
      cache: "no-store",
    });
    if (!resp.ok) return null;
    return await resp.json();
  } catch {
    return null;
  }
}

export const apiAdmin = Object.freeze({
  obterSessao: () => reqAdmin("/admin/api/auth/me", { dispararLogoutEm401: false }),
  fazerLogin: ({ token, ator }) => reqAdmin("/admin/api/auth/login", {
    method: "POST",
    body: { token, ator },
    dispararLogoutEm401: false,
  }),
  fazerLogout: () => reqAdmin("/admin/api/auth/logout", {
    method: "POST",
    body: {},
    dispararLogoutEm401: false,
  }),
  obterVisaoGeral: (params) => reqAdmin(`/admin/api/visao-geral${queryString(params)}`),
  obterMetricasFarol: (params) => reqAdmin(`/admin/api/farol/metricas${queryString(params)}`),
  obterCustos: (ambiente) => reqAdmin(`/admin/api/custos${queryString({ ambiente })}`),
  salvarOrcamento: (payload) => reqAdmin("/admin/api/orcamento", { method: "PUT", body: payload }),
  criarTarifa: (payload) => reqAdmin("/admin/api/tarifas", { method: "POST", body: payload }),
  obterConfig: (ambiente) => reqAdmin(`/admin/api/config${queryString({ ambiente })}`),
  atualizarConfigRecurso: (recurso, payload) => reqAdmin(
    `/admin/api/config/${encodeURIComponent(recurso)}`,
    { method: "PUT", body: payload }
  ),
  listarSegredos: (ambiente = "") => reqAdmin(`/admin/api/segredos${queryString({ ambiente })}`),
  cadastrarSegredo: (payload) => reqAdmin("/admin/api/segredos", { method: "POST", body: payload }),
  rotacionarSegredo: (payload) => reqAdmin("/admin/api/segredos/rotacionar", { method: "POST", body: payload }),
  alterarEstadoSegredo: (payload) => reqAdmin("/admin/api/segredos/estado", { method: "POST", body: payload }),
  revogarSegredo: (refId) => reqAdmin(`/admin/api/segredos/${encodeURIComponent(refId)}`, { method: "DELETE" }),
  listarAuditoria: (params) => reqAdmin(`/admin/api/auditoria${queryString(params)}`),
});
