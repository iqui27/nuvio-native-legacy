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
  farol_compor: "Cena da Home",
  farol_escolha: "Escolha guiada",
  selecao_fontes: "Seleção de fontes",
  escolha_legendas: "Escolha de legendas",
  traducao: "Tradução",
});

export const ORDEM_RECURSOS = Object.freeze([
  "farol_busca",
  "farol_assistente",
  "farol_compor",
  "farol_escolha",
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
  dev: "Desenvolvimento",
  staging: "Homologação",
  prod: "Produção",
  global: "Todos",
});

export const ROTULOS_ACAO_AUDITORIA = Object.freeze({
  login_admin: "Entrada no painel",
  login_negado: "Entrada recusada",
  atualizar_config: "Configuração alterada",
  atualizar_orcamento: "Orçamento alterado",
  criar_tarifa: "Tarifa cadastrada",
  cadastrar_segredo: "Chave cadastrada",
  rotacionar_segredo: "Chave trocada",
  alterar_estado_segredo: "Situação da chave alterada",
  revogar_segredo: "Chave revogada",
  criar_correcao: "Correção cadastrada",
  remover_correcao: "Correção removida",
  criar_enquete: "Enquete publicada",
  encerrar_enquete: "Enquete encerrada",
});

export const ACOES_OPERACAO_CHAVE = new Set([
  "cadastrar_segredo",
  "rotacionar_segredo",
  "alterar_estado_segredo",
  "revogar_segredo",
]);

export const ROTULOS_ERRO_TELEMETRIA = Object.freeze({
  http_429: "Provedor limitou as chamadas",
  http_5xx: "Provedor fora do ar",
  http_4xx: "Provedor recusou o pedido",
  timeout: "Tempo esgotado",
  schema_invalido: "Resposta em formato errado",
  rede: "Falha de rede",
  desligado: "Recurso desligado",
  sem_chave: "Sem chave configurada",
  cota_excedida: "Cota do provedor esgotada",
  limite_rpm_excedido: "Limite de chamadas por minuto",
  limite_tpm_excedido: "Limite de tokens por minuto",
  erro_config_d1: "Configuração não pôde ser lida",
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

const DT_HORA = new Intl.DateTimeFormat("pt-BR", { day: "2-digit", month: "2-digit", hour: "2-digit", minute: "2-digit" });

// Dia e hora sem ano nem segundos, para colunas estreitas.
export function fmtDiaHora(tsSec) {
  const n = Number(tsSec);
  if (!Number.isFinite(n) || n <= 0) return "—";
  return DT_HORA.format(new Date(n * 1000));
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
    case "expirada": return { rotulo: "Vencida", classe: "badge-danger" };
    case "ausente": return { rotulo: "Sem valor", classe: "badge-unavail" };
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

// Validacoes do servidor traduzidas para quem esta preenchendo o campo.
const ERROS_DE_CAMPO = Object.freeze([
  ["timeout_ms", "Tempo limite inválido. Use de 500 a 30.000 ms."],
  ["limite_rpm", "Chamadas por minuto inválidas. Use de 1 a 100.000."],
  ["limite_tpm", "Tokens por minuto inválidos. Use de 1 a 100.000.000."],
  ["max_tokens", "Máximo de tokens inválido. Use de 32 a 32.000."],
  ["modelo_primario", "Informe o modelo sem espaços."],
  ["modelo_fallback", "Modelo de reserva inválido. Informe sem espaços."],
  ["segredo_fallback_ref", "A chave de reserva precisa ter o formato vault://ambiente/provedor/nome."],
  ["segredo_ref", "A chave precisa ter o formato vault://ambiente/provedor/nome."],
  ["orcamento_mensal_brl", "Limite mensal inválido. Use um valor maior que zero."],
  ["orcamento_diario_brl", "Limite diário inválido. Use um valor maior que zero."],
  ["alerta_critico_pct", "O nível crítico precisa ser igual ou maior que o de aviso."],
  ["alerta_aviso_pct", "Nível de aviso inválido. Use de 1% a 200%."],
  ["cambio_brl", "Câmbio inválido. Use um valor entre 0 e 100."],
  ["tarifa_", "Informe os preços da tarifa."],
  ["codigo_erro_invalido", "Esse código de erro não existe no app. Exemplos: ums_204, m3_4003, tpk_http."],
  ["codigo_invalido", "O código tem 6 letras e números, como aparece na TV."],
  ["codigo_nao_encontrado", "Nenhum registro com esse código. Os automáticos somem em 4 dias e os demais em 30."],
  ["so_maior_invalido", "Versão do sistema inválida. Use só o número principal, de 0 a 99."],
  ["versao_correcao_invalida", "Informe a versão com a correção, como 2.1.0."],
  ["nota_incompleta", "Escreva o aviso em português e em inglês. O contorno precisa dos dois."],
  ["nota_longa", "Aviso longo demais. Use até 200 caracteres."],
  ["correcao_ja_existe", "Já existe uma correção para esse erro nessa plataforma. Remova a antiga antes."],
  ["correcao_nao_encontrada", "Essa correção já foi removida."],
  ["pergunta_invalida", "Escreva a pergunta com até 159 caracteres. Acentos contam em dobro."],
  ["opcoes_quantidade", "A enquete precisa de 2 ou 3 respostas."],
  ["opcao_longa", "Resposta longa demais. Use até 63 caracteres. Acentos contam em dobro."],
  ["opcoes_repetidas", "As respostas precisam ser diferentes entre si."],
  ["prazo_invalido", "Use um prazo de 1 a 60 dias."],
  ["enquete_nao_aberta", "Essa enquete já estava encerrada."],
  ["segredo_ja_existe", "Já existe uma chave com esse nome. Use “Trocar” na chave existente."],
]);

function mensagemErroLegivel(status, codigo, detalhe) {
  if (status === 503) {
    return detalhe || "O painel está fora do ar: falta configurar o acesso no servidor.";
  }
  if (status === 403) return "Seu acesso é só de leitura. Entre com o token de administrador para alterar.";
  if (status === 401) {
    return codigo === "credencial_invalida" ? "Token inválido." : "Sua sessão terminou. Entre de novo.";
  }
  const campo = ERROS_DE_CAMPO.find(([trecho]) => String(codigo).includes(trecho));
  if (campo) return campo[1];
  if (status >= 500) return "O servidor falhou ao responder. Tente de novo em instantes.";
  if (detalhe) return detalhe;
  if (codigo) return `O servidor não aceitou: ${codigo.replace(/_/g, " ")}.`;
  return "Não foi possível falar com o servidor.";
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
    throw new ErroApiAdmin("Sem conexão com o servidor do painel.", {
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
  obterAlertas: () => reqAdmin("/admin/api/operacao/alertas"),
  obterTvs: (periodo) => reqAdmin(`/admin/api/tvs${queryString({ periodo })}`),
  consultarCodigo: (codigo) => reqAdmin(`/admin/api/tvs/codigo/${encodeURIComponent(codigo)}`),
  criarCorrecao: (payload) => reqAdmin("/admin/api/tvs/conhecidos", { method: "POST", body: payload }),
  removerCorrecao: (id) => reqAdmin(`/admin/api/tvs/conhecidos/${encodeURIComponent(id)}`, { method: "DELETE" }),
  obterUso: () => reqAdmin("/admin/api/uso"),
  criarEnquete: (payload) => reqAdmin("/admin/api/uso/enquetes", { method: "POST", body: payload }),
  encerrarEnquete: (id) => reqAdmin(`/admin/api/uso/enquetes/${encodeURIComponent(id)}/encerrar`, { method: "POST", body: {} }),
  listarAuditoria: (params) => reqAdmin(`/admin/api/auditoria${queryString(params)}`),
});

// ---------- Formatadores compactos (mesma regra: null => "Indisponível") ----------

const NF_DEC_1 = new Intl.NumberFormat("pt-BR", { minimumFractionDigits: 0, maximumFractionDigits: 1 });

export function fmtPctCompacto(valor) {
  return fmtValorOuIndisponivel(valor, (n) => `${NF_DEC_1.format(n)}%`);
}

// 2 casas para valores >= R$ 0,01; 4 casas para valores positivos menores
// (evita exibir R$ 0,00 quando existe custo real muito pequeno).
export function fmtMoedaBrlCompacta(valor) {
  return fmtValorOuIndisponivel(valor, (n) => {
    if (n !== 0 && Math.abs(n) < 0.01) return NF_BRL_4.format(n);
    return NF_BRL_2.format(n);
  });
}

export function plural(n, singular, pluralForma) {
  const num = Number(n);
  return `${fmtInt(num)} ${Math.abs(num) === 1 ? singular : pluralForma}`;
}

export const ROTULOS_PLATAFORMA = Object.freeze({
  webos: "LG webOS",
  tizen: "Samsung Tizen",
  tizen_wgt: "Samsung (.wgt)",
  tizen_tpk: "Samsung (.tpk)",
  android: "Android TV",
  linux: "Linux",
  macos: "macOS",
  outro: "Outra",
  outra: "Outra",
});

export function rotuloPlataforma(chave) {
  return ROTULOS_PLATAFORMA[chave] || String(chave || "Não informada");
}

export const NOME_COTA = Object.freeze({
  busca: "Busca do Farol",
  assistente: "Assistente do Farol",
  home: "Cena da Home e escolha guiada",
  fontes: "Seleção de fontes",
  legendas: "Escolha de legendas",
  traducao: "Tradução",
  erros: "Envio de erros de reprodução",
  reproducao: "Registro de reproduções",
});
export const NOME_SERVICO = Object.freeze({ juntos: "Assistir Juntos e Companion", tv: "Site da TV" });

export function taxaRecusa(login) {
  const total = login.verificados + login.recusados;
  return total > 0 ? (login.recusados / total) * 100 : null;
}

// Bloco das abas do app inteiro que nao pode ser lido. null = pode mostrar.
export function motivoIndisponivel(bloco) {
  if (bloco?.status === "ok") return null;
  return bloco?.status === "sem_tabela"
    ? "Indisponível: falta aplicar uma migração no banco."
    : "Indisponível: o banco não respondeu.";
}

export function ehIndisponivel(valor) {
  return valor === null || valor === undefined || valor === "" || Number.isNaN(Number(valor));
}

// ---------- Primitivas visuais ----------

const ICONES = Object.freeze({
  visao: ["M3.5 3.5h7v7h-7z", "M13.5 3.5h7v4h-7z", "M13.5 10.5h7v10h-7z", "M3.5 13.5h7v7h-7z"],
  custos: ["M12 3.5a8.5 8.5 0 1 0 0 17 8.5 8.5 0 0 0 0-17z", "M14.8 9.2c-.5-.9-1.5-1.4-2.8-1.4-1.6 0-2.8.8-2.8 2s1.2 1.6 2.8 1.9 2.8.8 2.8 2-1.2 2-2.8 2c-1.3 0-2.3-.5-2.8-1.4", "M12 6.3v1.5", "M12 16.2v1.5"],
  chave: ["M8.5 11a4.5 4.5 0 1 0 0 9 4.5 4.5 0 0 0 0-9z", "M11.7 12.3 20 4", "M16.5 7.5l2.5 2.5", "M14.5 9.5l2 2"],
  auditoria: ["M9 6h11", "M9 12h11", "M9 18h11", "M4.5 6h.01", "M4.5 12h.01", "M4.5 18h.01"],
  tv: ["M3.5 5.5h17v11h-17z", "M8.5 20h7"],
  uso: ["M9 4.5a3.5 3.5 0 1 0 0 7 3.5 3.5 0 0 0 0-7z", "M2.8 19.5a6.2 6.2 0 0 1 12.4 0", "M15.5 4.9a3.5 3.5 0 0 1 0 6.2", "M17.5 14.2a6.2 6.2 0 0 1 3.7 5.3"],
  sair: ["M14 4h4.5a1.5 1.5 0 0 1 1.5 1.5v13a1.5 1.5 0 0 1-1.5 1.5H14", "M10 16l4-4-4-4", "M14 12H4"],
  atualizar: ["M20 11a8 8 0 0 0-14.6-4.5L4 8", "M4 4v4h4", "M4 13a8 8 0 0 0 14.6 4.5L20 16", "M20 20v-4h-4"],
  check: ["M5 12.5l4.5 4.5L19 7.5"],
  mais: ["M12 5v14", "M5 12h14"],
});

export function icone(nome, tam = 16, strokeWidth = 1.6) {
  const paths = ICONES[nome] || [];
  return svgEl("svg", {
    width: tam,
    height: tam,
    viewBox: "0 0 24 24",
    fill: "none",
    stroke: "currentColor",
    "stroke-width": String(strokeWidth),
    "stroke-linecap": "round",
    "stroke-linejoin": "round",
    "aria-hidden": "true",
  }, paths.map((d) => svgEl("path", { d })));
}

export function marcaNuvio() {
  return el("img", { class: "marca", src: "/admin/marca.svg", alt: "", width: 28, height: 31 });
}

// tom: ok | warn | danger | accent | muted
export function statusPonto(tom, texto, attrs = {}) {
  const { class: classeExtra, ...resto } = attrs || {};
  return el("span", { class: `status${classeExtra ? ` ${classeExtra}` : ""}`, ...resto },
    el("span", { class: `dot dot-${tom || "muted"}`, "aria-hidden": "true" }),
    texto
  );
}

export function tomStatusCusto(status) {
  switch (status) {
    case "confirmed": return "ok";
    case "estimated": return "warn";
    case "partial": return "warn";
    default: return "muted";
  }
}

export function tomStatusAlerta(status) {
  switch (status) {
    case "ok": return "ok";
    case "aviso": return "warn";
    case "critico": return "danger";
    default: return "muted";
  }
}

export function tomEstadoSegredo(estado) {
  switch (estado) {
    case "ativa": return "ok";
    case "pendente": return "warn";
    case "revogada":
    case "expirada": return "danger";
    default: return "muted";
  }
}

// Selo do ambiente ao lado do titulo. Producao tem cor propria em todo o painel.
export function seloAmbiente(ambiente) {
  return el("span", { class: `selo-amb${ambiente === "prod" ? " prod" : ""}`, dataset: { testid: "selo-ambiente" } },
    ROTULOS_AMBIENTE[ambiente] || ambiente);
}

// `geral`: secao com dados do app inteiro, que nao mudam com o ambiente.
export function cabecalhoPagina({ titulo, subtitulo, ambiente = "", geral = false, acoes = null }) {
  return el("header", { class: "page-head" },
    el("div", null,
      el("div", { class: "page-title-row" },
        el("h1", { class: "page-title", tabindex: "-1" }, titulo),
        geral ? el("span", { class: "selo-amb", dataset: { testid: "selo-ambiente" } }, "App inteiro") : ambiente ? seloAmbiente(ambiente) : null
      ),
      subtitulo ? el("p", { class: "page-sub" }, subtitulo) : null
    ),
    acoes ? el("div", { class: "page-actions" }, acoes) : null
  );
}

// Aviso de dado que nao pode ser lido, sempre com um jeito de tentar de novo.
export function avisoIndisponivel({ testid, texto, aoTentar }) {
  const btn = el("button", {
    type: "button",
    class: "btn btn-sm",
    dataset: { testid: "btn-tentar-de-novo" },
    onClick: async () => {
      btn.disabled = true;
      try { await aoTentar(); } finally { btn.disabled = false; }
    },
  }, icone("atualizar", 14), "Tentar de novo");
  return el("div", { class: "notice", role: "status", dataset: { testid } },
    el("span", { class: "dot dot-warn", "aria-hidden": "true" }),
    el("span", { class: "notice-text" }, texto),
    btn
  );
}

// Tabela que vira ficha por linha quando nao cabe: copia o titulo de cada coluna
// para a celula e mantem os papeis de tabela, que o CSS de ficha apagaria.
export function tabelaAdaptavel(tabela) {
  const titulos = Array.from(tabela.querySelectorAll("thead th")).map((th) => {
    th.setAttribute("role", "columnheader");
    return th.textContent;
  });
  tabela.setAttribute("role", "table");
  tabela.classList.add("adaptavel");
  for (const grupo of tabela.querySelectorAll("thead, tbody")) grupo.setAttribute("role", "rowgroup");
  for (const tr of tabela.querySelectorAll("tr")) tr.setAttribute("role", "row");
  for (const tr of tabela.querySelectorAll("tbody tr")) {
    Array.from(tr.children).forEach((td, i) => {
      td.setAttribute("role", "cell");
      if (titulos[i] && !td.hasAttribute("colspan")) td.dataset.rotulo = titulos[i];
    });
  }
  return el("div", { class: "table-wrap" }, tabela);
}

// Redesenha sem perder o foco do teclado nem a posicao do cursor no campo.
export function redesenharComFoco(container, desenhar) {
  const ativo = document.activeElement;
  const dentro = ativo && ativo !== container && container.contains(ativo);
  let seletor = "";
  let selecao = null;
  if (dentro) {
    if (ativo.id) seletor = `#${CSS.escape(ativo.id)}`;
    else if (ativo.dataset.testid) seletor = `[data-testid="${CSS.escape(ativo.dataset.testid)}"]`;
    else if (ativo.dataset.foco) seletor = `[data-foco="${CSS.escape(ativo.dataset.foco)}"]`;
    try {
      if (ativo.selectionStart !== null && ativo.selectionStart !== undefined) {
        selecao = [ativo.selectionStart, ativo.selectionEnd];
      }
    } catch { /* campo numerico nao tem selecao */ }
  }
  desenhar();
  if (!dentro) return;
  const novo = seletor ? container.querySelector(seletor) : null;
  const alvo = novo && !novo.disabled ? novo : container.querySelector("h1");
  if (!alvo) return;
  alvo.focus({ preventScroll: true });
  if (selecao && alvo === novo) {
    try { alvo.setSelectionRange(selecao[0], selecao[1]); } catch { /* idem */ }
  }
}

export function cabecalhoSecao({ titulo, subtitulo, acoes = null }) {
  return el("div", { class: "section-head" },
    el("div", null,
      el("h2", { class: "section-title" }, titulo),
      subtitulo ? el("p", { class: "section-sub" }, subtitulo) : null
    ),
    acoes ? el("div", { class: "section-actions" }, acoes) : null
  );
}

export function cabecalhoPainel({ titulo, subtitulo, direita = null }) {
  return el("div", { class: "panel-head" },
    el("div", null,
      el("h2", { class: "panel-title" }, titulo),
      subtitulo ? el("p", { class: "panel-sub" }, subtitulo) : null
    ),
    direita
  );
}

// Modal <dialog> persistente: o elemento permanece no <body> apos fechar
// (inputs password ja limpos), e o conteudo e reconstruido a cada abertura.
export function abrirModal(id, {
  titulo, subtitulo = "", corpo = [], dica = "", botaoPrimario = null, aoEnviar,
  largo = false, attrsForm = {}, rotuloCancelar = "Cancelar", focoNoCancelar = false,
}) {
  let dialog = document.getElementById(id);
  if (!dialog) {
    dialog = el("dialog", { id, class: "modal", "aria-labelledby": `${id}-titulo` });
    dialog.addEventListener("click", (ev) => {
      if (ev.target === dialog) dialog.close();
    });
    document.body.appendChild(dialog);
  }
  dialog.className = largo ? "modal modal-wide" : "modal";
  limparNo(dialog);

  const btnCancelar = el("button", {
    type: "button", class: "btn", dataset: { testid: "btn-cancelar-modal" }, onClick: () => dialog.close(),
  }, rotuloCancelar);

  const form = el("form", {
    class: "modal-form",
    method: "dialog",
    ...attrsForm,
    onSubmit: async (ev) => {
      ev.preventDefault();
      if (typeof aoEnviar === "function") await aoEnviar(ev);
    },
  },
    el("div", { class: "modal-head" },
      el("h2", { class: "modal-title", id: `${id}-titulo` }, titulo),
      subtitulo ? el("p", { class: "modal-sub" }, subtitulo) : null
    ),
    el("div", { class: "modal-body" }, corpo),
    el("div", { class: "modal-foot" },
      dica ? el("span", { class: "field-hint" }, dica) : null,
      btnCancelar,
      botaoPrimario
    )
  );
  dialog.appendChild(form);
  if (!dialog.open) dialog.showModal();
  const primeiro = focoNoCancelar
    ? btnCancelar
    : form.querySelector("input:not([type=hidden]):not(:disabled), select:not(:disabled)");
  if (primeiro) primeiro.focus();
  return dialog;
}

// Pergunta antes de uma acao que tira algo do ar ou joga trabalho fora.
// Esc, clique fora e "Cancelar" respondem nao; o foco comeca no caminho seguro.
export function confirmar({ titulo, corpo = [], acao, rotuloCancelar = "Cancelar", ambiente = "", perigo = true }) {
  return new Promise((resolve) => {
    let resposta = false;
    const dialog = abrirModal("modal-confirmar", {
      titulo,
      corpo: [ambiente ? el("div", null, seloAmbiente(ambiente)) : null, corpo],
      rotuloCancelar,
      focoNoCancelar: true,
      attrsForm: { dataset: { testid: "form-confirmar" } },
      botaoPrimario: el("button", { type: "submit", class: `btn ${perigo ? "btn-danger" : "btn-primary"}`, dataset: { testid: "btn-confirmar" } }, acao),
      aoEnviar: () => {
        resposta = true;
        dialog.close();
      },
    });
    dialog.addEventListener("close", () => resolve(resposta), { once: true });
  });
}
