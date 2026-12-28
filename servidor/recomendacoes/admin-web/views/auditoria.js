// Aba 4 · Auditoria (historico cronologico, so de acrescimo, sem segredos).
// O resumo_diff e interpretado para humanos: apenas campos alterados
// (antes → depois), versoes, mascaras e [REDACTED] — nunca JSON bruto.

import {
  ACOES_OPERACAO_CHAVE,
  apiAdmin,
  avisoIndisponivel,
  cabecalhoPagina,
  el,
  fmtDataCurta,
  fmtDataHora,
  icone,
  limparNo,
  plural,
  redesenharComFoco,
  ROTULOS_ACAO_AUDITORIA,
  rotuloAcao,
  rotuloPlataforma,
  rotuloProvedor,
  ROTULOS_AMBIENTE,
  ROTULOS_RECURSO,
  tabelaAdaptavel,
} from "../api.js";

const REDACTED = "[REDACTED]";

const NF_BRL = new Intl.NumberFormat("pt-BR", { style: "currency", currency: "BRL", minimumFractionDigits: 2, maximumFractionDigits: 4 });
const NF_NUM = new Intl.NumberFormat("pt-BR", { maximumFractionDigits: 4 });

const ROTULO_ESTADO = { ativa: "Ativa", pendente: "Pendente", revogada: "Revogada", expirada: "Vencida", ausente: "Sem valor", corrigido: "Corrigido", conhecido: "Conhecido", contorno: "Com contorno" };
const TEXTO_OCULTO = "chave oculta";
const ROTULO_MOTIVO = {
  credencial_invalida: "Token inválido",
  credencial_ausente: "Token não informado",
  token_tv_recusado: "Token da TV recusado",
  diag_token_recusado: "Token de diagnóstico recusado",
};

const moeda = (v) => NF_BRL.format(Number(v));
const numero = (v) => NF_NUM.format(Number(v));
const sufixo = (s) => (v) => `${numero(v)}${s}`;
const provedor = (v) => (v ? rotuloProvedor(v) : "nenhum");
const texto = (v) => (v === "" ? "vazio" : String(v));

// Campos conhecidos: rotulo humano + formatador do valor.
const CAMPOS = {
  orcamento_mensal_brl: ["Limite mensal", moeda],
  orcamento_diario_brl: ["Limite diário", moeda],
  alerta_aviso_pct: ["Aviso", sufixo("%")],
  alerta_critico_pct: ["Crítico", sufixo("%")],
  habilitado: ["Ativo", (v) => (v ? "sim" : "não")],
  provedor_primario: ["Provedor", provedor],
  modelo_primario: ["Modelo", texto],
  segredo_ref: ["Chave", texto],
  provedor_fallback: ["Provedor de reserva", provedor],
  modelo_fallback: ["Modelo de reserva", texto],
  segredo_fallback_ref: ["Chave de reserva", texto],
  limite_rpm: ["Chamadas/min", numero],
  limite_tpm: ["Tokens/min", numero],
  max_tokens: ["Máx. tokens", numero],
  timeout_ms: ["Tempo limite", sufixo(" ms")],
  estado: ["Situação", (v) => ROTULO_ESTADO[v] || String(v)],
  versao: ["Versão", (v) => `v${v}`],
  identificacao_mascarada: ["Final da chave", String],
  binding_env: ["Variável no servidor", texto],
  provedor: ["Provedor", provedor],
  slot: ["Nome", String],
  moeda: ["Moeda", String],
  unit_type: ["Unidade", String],
  confianca: ["Preço", (v) => (v === "confirmed" ? "Confirmado" : v === "estimated" ? "Estimado" : String(v))],
  tarifa_entrada: ["Entrada", numero],
  tarifa_saida: ["Saída", numero],
  tarifa_unidade: ["Unidade", numero],
  vigencia_inicio: ["Vigência", (v) => fmtDataCurta(v)],
  status: ["Código", String],
  role: ["Perfil", String],
  nota_pt: ["Aviso", String],
  nota_en: ["Aviso em inglês", String],
  pergunta: ["Pergunta", String],
  opcoes: ["Respostas", (v) => v.join(", ")],
  fim: ["Até", (v) => fmtDataCurta(v)],
};

function rotuloCampo(chave) {
  return CAMPOS[chave]?.[0] || String(chave).replace(/_/g, " ");
}

function formatarValor(chave, valor) {
  if (valor === REDACTED) return REDACTED;
  if (valor === null || valor === undefined) return "—";
  if (typeof valor === "object" && !Array.isArray(valor)) {
    return Object.entries(valor)
      .map(([k, v]) => `${rotuloCampo(k)} ${formatarValor(k, v)}`)
      .join(", ");
  }
  const fmt = CAMPOS[chave]?.[1];
  try {
    return fmt ? fmt(valor) : String(valor);
  } catch {
    return String(valor);
  }
}

function noValor(valor, classe) {
  if (valor === REDACTED) return el("span", { class: "tag" }, TEXTO_OCULTO);
  return el("span", { class: classe }, valor);
}

function itemMudanca(chave, antes, depois) {
  return el("span", { class: "change-item" },
    el("span", { class: "change-key" }, rotuloCampo(chave)),
    noValor(formatarValor(chave, antes), "change-old"),
    el("span", { class: "change-arrow", "aria-hidden": "true" }, "→"),
    noValor(formatarValor(chave, depois), "change-new")
  );
}

function itemValor(rotulo, valor, classeValor = "change-new") {
  return el("span", { class: "change-item" },
    rotulo ? el("span", { class: "change-key" }, rotulo) : null,
    valor instanceof Node ? valor : noValor(valor, classeValor)
  );
}

function itemTexto(txt) {
  return el("span", { class: "change-item" }, el("span", { class: "change-new" }, txt));
}

function linha(itens) {
  return el("div", { class: "change" }, itens.filter(Boolean));
}

function iguais(a, b) {
  return JSON.stringify(a ?? null) === JSON.stringify(b ?? null);
}

// Diff antes/depois: somente chaves com valor diferente.
function mudancasAntesDepois(antes = {}, depois = {}) {
  const chaves = Array.from(new Set([...Object.keys(antes || {}), ...Object.keys(depois || {})]));
  return chaves
    .filter((k) => !iguais(antes?.[k], depois?.[k]))
    .map((k) => itemMudanca(k, antes?.[k], depois?.[k]));
}

function itensChaveValor(obj, ignorar = []) {
  return Object.entries(obj || {})
    .filter(([k, v]) => !ignorar.includes(k) && v !== null && v !== undefined && v !== "")
    .map(([k, v]) => itemValor(rotuloCampo(k), formatarValor(k, v)));
}

export function formatarAlteracao(item) {
  const diff = item?.resumo_diff && typeof item.resumo_diff === "object" ? item.resumo_diff : {};
  const temAntesDepois = diff.antes !== undefined || diff.depois !== undefined;

  switch (item?.acao) {
    case "login_admin":
      return linha([itemTexto(diff.role === "viewer" ? "Entrou só para leitura" : "Entrou como administrador")]);

    case "login_negado":
      return linha([
        itemTexto(ROTULO_MOTIVO[diff.motivo] || "Acesso recusado"),
      ]);

    case "rotacionar_segredo":
      return linha([
        diff.versao_anterior !== undefined && diff.versao !== undefined
          ? el("span", { class: "change-item" },
              el("span", { class: "change-old" }, `v${diff.versao_anterior}`),
              el("span", { class: "change-arrow", "aria-hidden": "true" }, "→"),
              el("span", { class: "change-new" }, `v${diff.versao}`)
            )
          : diff.versao !== undefined ? itemValor("Versão", `v${diff.versao}`) : null,
        diff.identificacao_mascarada ? itemValor("Final", el("span", { class: "change-new mono" }, diff.identificacao_mascarada)) : null,
        itemValor("", REDACTED),
      ]);

    case "cadastrar_segredo":
      return linha([
        diff.estado ? itemValor("Situação", formatarValor("estado", diff.estado)) : null,
        diff.versao !== undefined ? itemValor("Versão", `v${diff.versao}`) : null,
        diff.identificacao_mascarada ? itemValor("Final", el("span", { class: "change-new mono" }, diff.identificacao_mascarada)) : null,
        diff.binding_env ? itemValor("Variável", el("span", { class: "change-new mono" }, diff.binding_env)) : null,
        itemValor("", REDACTED),
      ]);

    case "criar_tarifa": {
      const simbolo = diff.moeda === "BRL" ? "R$" : "US$";
      const preco = (v) => `${simbolo} ${numero(v)}`;
      const ehTokens = diff.unit_type === "tokens";
      return linha([
        itemTexto(`${provedor(diff.provedor)} · ${diff.modelo || "—"}`),
        ehTokens && diff.tarifa_entrada !== null && diff.tarifa_entrada !== undefined ? itemValor("Entrada", `${preco(diff.tarifa_entrada)} por milhão`) : null,
        ehTokens && diff.tarifa_saida !== null && diff.tarifa_saida !== undefined ? itemValor("Saída", `${preco(diff.tarifa_saida)} por milhão`) : null,
        !ehTokens && diff.tarifa_unidade !== null && diff.tarifa_unidade !== undefined ? itemValor("Unidade", preco(diff.tarifa_unidade)) : null,
        diff.confianca ? itemTexto(formatarValor("confianca", diff.confianca)) : null,
      ]);
    }

    default:
      break;
  }

  const ehChave = ACOES_OPERACAO_CHAVE.has(item?.acao);
  if (temAntesDepois) {
    const antes = diff.antes && typeof diff.antes === "object" ? diff.antes : null;
    const depois = diff.depois && typeof diff.depois === "object" ? diff.depois : null;
    if (antes && depois) {
      const mud = mudancasAntesDepois(antes, depois);
      if (ehChave) mud.push(itemValor("", REDACTED));
      return linha(mud.length ? mud : [el("span", { class: "change-item change-key" }, "Salvo sem mudar nada")]);
    }
    const unico = depois || antes || {};
    const itens = itensChaveValor(unico);
    if (ehChave) itens.push(itemValor("", REDACTED));
    return el("div", { class: "change" },
      el("span", { class: "change-item change-key" }, depois ? "Definido" : "Removido"),
      linha(itens)
    );
  }

  const itens = itensChaveValor(diff, ["ref_id", "rotacionado_em"]);
  if (ehChave) itens.push(itemValor("", REDACTED));
  return linha(itens.length ? itens : [el("span", { class: "change-item change-key" }, "—")]);
}

function tomAcao(acao) {
  if (acao === "login_negado" || acao === "revogar_segredo") return "danger";
  if (acao === "alterar_estado_segredo") return "warn";
  if (acao === "login_admin") return "ok";
  if (ACOES_OPERACAO_CHAVE.has(acao)) return "accent";
  return "muted";
}

export async function montarAuditoria(container, ctx) {
  const filtros = ctx.filtrosAuditoria || { ambiente: "", acao: "", limite: 100 };
  ctx.filtrosAuditoria = filtros;

  let itens = [];
  let bancoIndisp = false;

  // "dev:farol_busca" e "orcamento:dev" viram nome de gente; o resto fica como veio.
  const nomeDoAlvo = (alvo) => {
    const partes = String(alvo || "").split(":");
    const recurso = partes.length === 2 ? ROTULOS_RECURSO[partes[1]] : "";
    if (recurso) return recurso;
    if (partes[0] === "orcamento") return "Orçamento";
    if (partes[0] === "enquete") return "Enquete";
    if (partes[0] === "correcao") return `${partes[1]} · ${rotuloPlataforma(partes[2])}`;
    if (String(alvo).startsWith("/admin/api/auth")) return "Entrada do painel";
    return alvo || "—";
  };

  async function carregar() {
    const res = await apiAdmin.listarAuditoria({
      ambiente: filtros.ambiente,
      acao: filtros.acao,
      limite: filtros.limite,
    });
    itens = res?.itens || [];
    bancoIndisp = Boolean(res?.banco_indisponivel);
    redesenharComFoco(container, renderizar);
  }

  const recarregar = async () => {
    try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
  };

  function renderizar() {
    limparNo(container);

    const selAmb = el("select", {
      class: "select select-compact",
      id: "aud-ambiente",
      "aria-label": "Ambiente",
      onChange: async (e) => { filtros.ambiente = e.target.value; await recarregar(); },
    },
      el("option", { value: "", selected: !filtros.ambiente }, "Todos os ambientes"),
      ["prod", "staging", "dev"].map((v) => [v, ROTULOS_AMBIENTE[v]]).concat([["global", "Geral"]]).map(([v, r]) =>
        el("option", { value: v, selected: filtros.ambiente === v }, r)
      )
    );

    const selAcao = el("select", {
      class: "select select-compact",
      id: "aud-acao",
      "aria-label": "Ação",
      onChange: async (e) => { filtros.acao = e.target.value; await recarregar(); },
    },
      el("option", { value: "", selected: !filtros.acao }, "Todas as ações"),
      Object.entries(ROTULOS_ACAO_AUDITORIA).map(([cod, rot]) =>
        el("option", { value: cod, selected: filtros.acao === cod }, rot)
      )
    );

    const btnAtualizar = el("button", {
      type: "button",
      class: "btn",
      dataset: { foco: "atualizar" },
      onClick: async () => {
        try {
          await carregar();
          ctx.notificar("ok", "Auditoria atualizada.");
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    }, icone("atualizar", 14), "Atualizar");

    container.appendChild(cabecalhoPagina({
      titulo: "Auditoria",
      subtitulo: bancoIndisp
        ? "Quem mudou o quê neste painel"
        : `Quem mudou o quê neste painel. ${plural(itens.length, "registro", "registros")}.`,
      acoes: [selAmb, selAcao, btnAtualizar],
    }));

    if (bancoIndisp) {
      container.appendChild(avisoIndisponivel({
        testid: "banner-auditoria-indisponivel",
        texto: "O banco de dados não respondeu. Pode haver registros que não aparecem aqui.",
        aoTentar: recarregar,
      }));
    }

    container.appendChild(el("section", { class: "panel", dataset: { testid: "tabela-auditoria" } },
      tabelaAdaptavel(
        el("table", { class: "table" },
          el("thead", null,
            el("tr", null,
              el("th", null, "Quando"),
              el("th", null, "Quem"),
              el("th", null, "Ambiente"),
              el("th", null, "O que fez"),
              el("th", null, "Em quê"),
              el("th", null, "Mudança")
            )
          ),
          el("tbody", null,
            itens.length === 0
              ? el("tr", { class: "empty-row" }, el("td", { colspan: "6" }, bancoIndisp ? "Indisponível" : "Nenhum registro com estes filtros."))
              : itens.map((item) => el("tr", { dataset: { auditoriaAcao: item.acao } },
                  el("td", { class: "nowrap soft tabular" }, fmtDataHora(item.ts)),
                  el("td", { class: "nowrap" }, item.ator),
                  el("td", { class: "soft" }, item.ambiente === "global" ? "Geral" : ROTULOS_AMBIENTE[item.ambiente] || item.ambiente),
                  el("td", null,
                    el("div", { class: "audit-event" },
                      el("span", { class: `dot dot-${tomAcao(item.acao)}`, "aria-hidden": "true" }),
                      el("span", { class: "audit-event-label" }, rotuloAcao(item.acao))
                    )
                  ),
                  el("td", null, el("span", { class: "audit-target", title: item.alvo || "" }, nomeDoAlvo(item.alvo))),
                  el("td", { class: "audit-change" }, formatarAlteracao(item))
                ))
          )
        )
      )
    ));
  }

  await carregar();
}
