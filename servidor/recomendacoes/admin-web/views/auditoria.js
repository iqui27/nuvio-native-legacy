// Aba 4 · Auditoria (trilha cronologica append-only sanitizada).
// O resumo_diff e interpretado para humanos: apenas campos alterados
// (antes → depois), versoes, mascaras e [REDACTED] — nunca JSON bruto.

import {
  ACOES_OPERACAO_CHAVE,
  apiAdmin,
  cabecalhoPagina,
  el,
  fmtDataCurta,
  fmtDataHora,
  fmtInt,
  icone,
  limparNo,
  ROTULOS_ACAO_AUDITORIA,
  rotuloAcao,
  rotuloProvedor,
} from "../api.js";

const REDACTED = "[REDACTED]";

const NF_BRL = new Intl.NumberFormat("pt-BR", { style: "currency", currency: "BRL", minimumFractionDigits: 2, maximumFractionDigits: 4 });
const NF_NUM = new Intl.NumberFormat("pt-BR", { maximumFractionDigits: 4 });

const ROTULO_ESTADO = { ativa: "Ativa", pendente: "Pendente", revogada: "Revogada", expirada: "Expirada", ausente: "Ausente" };
const ROTULO_MOTIVO = {
  credencial_invalida: "Credencial inválida",
  credencial_ausente: "Credencial ausente",
  token_tv_recusado: "Token da TV recusado",
  diag_token_recusado: "DIAG_TOKEN recusado",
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
  segredo_ref: ["Referência", texto],
  provedor_fallback: ["Provedor fallback", provedor],
  modelo_fallback: ["Modelo fallback", texto],
  segredo_fallback_ref: ["Referência fallback", texto],
  limite_rpm: ["RPM", numero],
  limite_tpm: ["TPM", numero],
  max_tokens: ["Máx. tokens", numero],
  timeout_ms: ["Timeout", sufixo(" ms")],
  estado: ["Estado", (v) => ROTULO_ESTADO[v] || String(v)],
  versao: ["Versão", (v) => `v${v}`],
  identificacao_mascarada: ["Máscara", String],
  binding_env: ["Binding", texto],
  provedor: ["Provedor", provedor],
  slot: ["Slot", String],
  moeda: ["Moeda", String],
  unit_type: ["Unidade", String],
  confianca: ["Confiança", (v) => (v === "confirmed" ? "Confirmada" : v === "estimated" ? "Estimada" : String(v))],
  tarifa_entrada: ["Entrada", numero],
  tarifa_saida: ["Saída", numero],
  tarifa_unidade: ["Unidade", numero],
  vigencia_inicio: ["Vigência", (v) => fmtDataCurta(v)],
  status: ["HTTP", String],
  role: ["Perfil", String],
};

function rotuloCampo(chave) {
  return CAMPOS[chave]?.[0] || String(chave).replace(/_/g, " ");
}

function formatarValor(chave, valor) {
  if (valor === REDACTED) return REDACTED;
  if (valor === null || valor === undefined) return "—";
  if (typeof valor === "object") {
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
  if (valor === REDACTED) return el("span", { class: "tag tag-redacted" }, REDACTED);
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
      return linha([itemTexto(`Sessão iniciada${diff.role ? ` (${diff.role})` : ""}`)]);

    case "login_negado":
      return linha([
        itemTexto(ROTULO_MOTIVO[diff.motivo] || "Acesso recusado"),
        diff.status ? itemValor("HTTP", String(diff.status)) : null,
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
        diff.identificacao_mascarada ? itemValor("máscara", el("span", { class: "change-new mono" }, diff.identificacao_mascarada)) : null,
        itemValor("segredo", REDACTED),
      ]);

    case "cadastrar_segredo":
      return linha([
        diff.estado ? itemValor("Estado", formatarValor("estado", diff.estado)) : null,
        diff.versao !== undefined ? itemValor("Versão", `v${diff.versao}`) : null,
        diff.identificacao_mascarada ? itemValor("máscara", el("span", { class: "change-new mono" }, diff.identificacao_mascarada)) : null,
        diff.binding_env ? itemValor("binding", el("span", { class: "change-new mono" }, diff.binding_env)) : null,
        itemValor("segredo", REDACTED),
      ]);

    case "criar_tarifa": {
      const simbolo = diff.moeda === "BRL" ? "R$" : "US$";
      const preco = (v) => `${simbolo} ${numero(v)}`;
      const ehTokens = diff.unit_type === "tokens";
      return linha([
        itemTexto(`${provedor(diff.provedor)} · ${diff.modelo || "—"}`),
        ehTokens && diff.tarifa_entrada !== null && diff.tarifa_entrada !== undefined ? itemValor("Entrada", `${preco(diff.tarifa_entrada)} /1M`) : null,
        ehTokens && diff.tarifa_saida !== null && diff.tarifa_saida !== undefined ? itemValor("Saída", `${preco(diff.tarifa_saida)} /1M`) : null,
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
      if (ehChave) mud.push(itemValor("segredo", REDACTED));
      return linha(mud.length ? mud : [el("span", { class: "change-item change-key" }, "Sem alterações efetivas")]);
    }
    const unico = depois || antes || {};
    const itens = itensChaveValor(unico);
    if (ehChave) itens.push(itemValor("segredo", REDACTED));
    return el("div", { class: "change" },
      el("span", { class: "change-item change-key" }, depois ? "Definido" : "Removido"),
      linha(itens)
    );
  }

  const itens = itensChaveValor(diff, ["ref_id", "rotacionado_em"]);
  if (ehChave) itens.push(itemValor("segredo", REDACTED));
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

  async function carregar() {
    const res = await apiAdmin.listarAuditoria({
      ambiente: filtros.ambiente,
      acao: filtros.acao,
      limite: filtros.limite,
    });
    itens = res?.itens || [];
    renderizar();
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
      [["dev", "Dev"], ["staging", "Staging"], ["prod", "Prod"], ["global", "Global"]].map(([v, r]) =>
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
      onClick: async () => {
        try {
          await carregar();
          ctx.notificar("ok", "Trilha de auditoria atualizada.");
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    }, icone("atualizar", 14), "Atualizar");

    container.appendChild(cabecalhoPagina({
      titulo: "Auditoria",
      subtitulo: `Trilha append-only sanitizada · ${fmtInt(itens.length)} ${itens.length === 1 ? "registro" : "registros"}`,
      acoes: [selAmb, selAcao, btnAtualizar],
    }));

    container.appendChild(el("section", { class: "panel", dataset: { testid: "tabela-auditoria" } },
      el("div", { class: "table-wrap" },
        el("table", { class: "table" },
          el("thead", null,
            el("tr", null,
              el("th", null, "Data / hora"),
              el("th", null, "Operador"),
              el("th", null, "Ambiente"),
              el("th", null, "Evento"),
              el("th", null, "Alvo"),
              el("th", null, "Alteração")
            )
          ),
          el("tbody", null,
            itens.length === 0
              ? el("tr", { class: "empty-row" }, el("td", { colspan: "6" }, "Nenhum evento para os filtros atuais."))
              : itens.map((item) => el("tr", { dataset: { auditoriaAcao: item.acao } },
                  el("td", { class: "nowrap soft tabular" }, fmtDataHora(item.ts)),
                  el("td", { class: "nowrap" }, item.ator),
                  el("td", { class: "soft" }, item.ambiente),
                  el("td", null,
                    el("div", { class: "audit-event" },
                      el("span", { class: `dot dot-${tomAcao(item.acao)}`, "aria-hidden": "true" }),
                      el("div", null,
                        el("span", { class: "audit-event-label" }, rotuloAcao(item.acao)),
                        el("span", { class: "cell-sub mono" }, item.acao)
                      )
                    )
                  ),
                  el("td", null, el("span", { class: "audit-target", title: item.alvo || "" }, item.alvo || "—")),
                  el("td", { class: "audit-change" }, formatarAlteracao(item))
                ))
          )
        )
      )
    ));
  }

  await carregar();
}
