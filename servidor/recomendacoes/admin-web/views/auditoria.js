// Aba 4 · Auditoria (Trilha cronologica append-only sanitizada).
// Exibe [REDACTED] explicitamente para qualquer operacao de chave e campos redigidos.

import {
  ACOES_OPERACAO_CHAVE,
  apiAdmin,
  el,
  fmtDataHora,
  limparNo,
  ROTULOS_ACAO_AUDITORIA,
  rotuloAcao,
} from "../api.js";

function classeBadgeAcao(acao) {
  if (acao === "login_negado" || acao === "revogar_segredo") return "badge-danger";
  if (acao === "rotacionar_segredo" || acao === "cadastrar_segredo" || acao === "alterar_estado_segredo") return "badge-nuvio";
  if (acao === "atualizar_orcamento" || acao === "criar_tarifa") return "badge-warn";
  return "badge-ok";
}

function contemRedacted(obj) {
  if (!obj || typeof obj !== "object") return false;
  return JSON.stringify(obj).includes("[REDACTED]");
}

function renderDiffSanitizado(item) {
  const diff = item.resumo_diff && typeof item.resumo_diff === "object" ? item.resumo_diff : {};
  const ehOperacaoChave = ACOES_OPERACAO_CHAVE.has(item.acao);
  const temRedacted = ehOperacaoChave || contemRedacted(diff);

  const badges = [];
  if (ehOperacaoChave) {
    badges.push(el("span", { class: "badge badge-redacted" }, "valor: [REDACTED]"));
    if (diff.identificacao_mascarada) {
      badges.push(el("span", { class: "badge badge-muted mono" }, `máscara: ${diff.identificacao_mascarada}`));
    }
    if (diff.versao_anterior !== undefined && diff.versao !== undefined) {
      badges.push(el("span", { class: "badge badge-nuvio tabular" }, `v${diff.versao_anterior} → v${diff.versao}`));
    }
  } else if (temRedacted) {
    badges.push(el("span", { class: "badge badge-redacted" }, "[REDACTED]"));
  }

  const diffParaExibir = ehOperacaoChave
    ? { valor: "[REDACTED]", ...diff }
    : diff;

  const resumoCompacto = Object.entries(diffParaExibir)
    .map(([k, v]) => `${k}: ${typeof v === "object" && v !== null ? JSON.stringify(v) : String(v)}`)
    .join("  |  ");

  return el("div", { class: "diff-cell" },
    badges.length ? el("div", { class: "diff-badges" }, badges) : null,
    el("pre", { class: "diff-pre" }, resumoCompacto || "{}")
  );
}

export async function montarAuditoria(container, ctx) {
  const filtros = ctx.filtrosAuditoria || {
    ambiente: "",
    acao: "",
    limite: 100,
  };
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

  function renderizar() {
    limparNo(container);
    const wrap = el("div", { class: "section-gap" });

    const selAmb = el("select", {
      class: "select",
      id: "aud-ambiente",
      onChange: async (e) => {
        filtros.ambiente = e.target.value;
        try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
      },
    },
      el("option", { value: "", selected: !filtros.ambiente }, "Todos os ambientes"),
      ["dev", "staging", "prod", "global"].map((a) =>
        el("option", { value: a, selected: filtros.ambiente === a }, a)
      )
    );

    const selAcao = el("select", {
      class: "select",
      id: "aud-acao",
      onChange: async (e) => {
        filtros.acao = e.target.value;
        try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
      },
    },
      el("option", { value: "", selected: !filtros.acao }, "Todas as ações"),
      Object.entries(ROTULOS_ACAO_AUDITORIA).map(([cod, rot]) =>
        el("option", { value: cod, selected: filtros.acao === cod }, `${rot} (${cod})`)
      )
    );

    wrap.appendChild(el("div", { class: "filter-bar" },
      el("div", { class: "field" }, el("label", { for: "aud-ambiente" }, "Ambiente"), selAmb),
      el("div", { class: "field field-grow" }, el("label", { for: "aud-acao" }, "Ação"), selAcao),
      el("button", {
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
      }, "Atualizar")
    ));

    wrap.appendChild(el("section", { class: "card", dataset: { testid: "tabela-auditoria" } },
      el("div", { class: "card-header" },
        el("div", null,
          el("h2", { class: "card-title" }, "Trilha de Auditoria Sanitizada (Append-Only)"),
          el("p", { class: "card-subtitle" }, "Registro cronológico de logins, recusas, mudanças de orçamento, configurações e operações de cofre — com [REDACTED] em dados sensíveis.")
        ),
        el("span", { class: "badge badge-muted tabular" }, `${itens.length} registro(s)`)
      ),
      el("div", { class: "table-wrap" },
        el("table", { class: "data-table" },
          el("thead", null,
            el("tr", null,
              el("th", null, "Data / Hora"),
              el("th", null, "Ator (Quem)"),
              el("th", null, "Ambiente"),
              el("th", null, "Ação (O quê)"),
              el("th", null, "Alvo"),
              el("th", null, "Diff Sanitizado")
            )
          ),
          el("tbody", null,
            itens.length === 0
              ? el("tr", null, el("td", { colspan: "6", class: "text-muted" }, "Nenhum evento de auditoria encontrado para os filtros atuais."))
              : itens.map((item) =>
                  el("tr", { dataset: { auditoriaAcao: item.acao } },
                    el("td", { class: "tabular" }, fmtDataHora(item.ts)),
                    el("td", null, el("strong", null, item.ator)),
                    el("td", null, el("span", { class: "badge badge-muted mono" }, item.ambiente)),
                    el("td", null,
                      el("span", { class: `badge ${classeBadgeAcao(item.acao)}` }, rotuloAcao(item.acao)),
                      el("span", { class: "cell-sub mono" }, item.acao)
                    ),
                    el("td", { class: "mono" }, item.alvo),
                    el("td", null, renderDiffSanitizado(item))
                  )
                )
          )
        )
      )
    ));

    container.appendChild(wrap);
  }

  await carregar();
}
