// Aba 2 · Custos e Orcamento.
// Distingue Confirmado, Estimado e Indisponivel (NUNCA R$ 0,00 falso), mostra
// quanto veio do cache e permite editar orcamento e cadastrar tarifas.

import {
  abrirModal,
  apiAdmin,
  avisoIndisponivel,
  cabecalhoPagina,
  cabecalhoPainel,
  ehIndisponivel,
  el,
  fmtDataCurta,
  fmtDataHora,
  fmtInt,
  fmtMoedaBrlCompacta,
  fmtMoedaUsd,
  fmtPctCompacto,
  icone,
  limparNo,
  plural,
  redesenharComFoco,
  ROTULOS_AMBIENTE,
  rotuloProvedor,
  rotuloRecurso,
  statusPonto,
  tabelaAdaptavel,
  tomStatusAlerta,
  tomStatusCusto,
} from "../api.js";
import { criarBarraOrcamento, criarMiniBarra } from "../charts.js";
import { mostrarBloco } from "./precisa.js";

const ROTULO_STATUS_CUSTO = {
  confirmed: "Confirmado",
  estimated: "Estimado",
  partial: "Parcial",
  unavailable: "Indisponível",
};

const ROTULO_ALERTA = {
  ok: "Dentro do orçamento",
  aviso: "Aviso",
  critico: "Crítico",
  indisponivel: "Indisponível",
};

function rotuloStatusCusto(s) {
  return ROTULO_STATUS_CUSTO[s] || "Indisponível";
}

function metrica({ rotulo, valor, rodape, rodape2 = null, status = null, testid, testidValor }) {
  return el("div", { class: "metric", dataset: { testid } },
    el("div", { class: "metric-label" }, el("span", null, rotulo), status),
    valor === null
      ? el("div", { class: "metric-value is-unavail", dataset: { testid: testidValor } }, "Indisponível")
      : el("div", { class: "metric-value", dataset: { testid: testidValor } }, valor),
    el("div", { class: "metric-foot" }, rodape),
    rodape2 ? el("div", { class: "metric-foot" }, rodape2) : null
  );
}

function rodapeBreakdown(bloco) {
  const partes = [
    ["confirmado", fmtMoedaBrlCompacta(bloco.custo_confirmado_brl)],
    ["estimado", fmtMoedaBrlCompacta(bloco.custo_estimado_brl)],
  ];
  const nos = [];
  partes.forEach(([k, v], i) => {
    if (i > 0) nos.push(", ");
    nos.push(el("b", null, v), ` ${k}`);
  });
  return nos;
}

function metricaCusto(rotulo, bloco, testid, bancoIndisp) {
  const indisp = bancoIndisp || bloco?.cost_status === "unavailable" || ehIndisponivel(bloco?.custo_conhecido_brl);
  return metrica({
    rotulo,
    testid,
    testidValor: `${testid}-valor`,
    valor: indisp ? null : fmtMoedaBrlCompacta(bloco.custo_conhecido_brl),
    status: bancoIndisp ? null : statusPonto(tomStatusCusto(bloco?.cost_status), rotuloStatusCusto(bloco?.cost_status), { class: "status-sm" }),
    rodape: indisp
      ? (bancoIndisp
          ? "—"
          : `${plural(bloco?.eventos_indisponiveis, "chamada", "chamadas")} sem custo apurado`)
      : rodapeBreakdown(bloco),
    rodape2: !indisp && Number(bloco?.eventos_indisponiveis) > 0
      ? statusPonto("warn", `${plural(bloco.eventos_indisponiveis, "chamada", "chamadas")} sem custo apurado`)
      : (!indisp ? `${plural(bloco?.chamadas_pagas, "chamada paga", "chamadas pagas")} de ${fmtInt(bloco?.chamadas_totais)}` : null),
  });
}

function renderMetricas(dados, bancoIndisp) {
  const proj = dados.projecao || {};
  const projIndisp = bancoIndisp || proj.status === "unavailable" || ehIndisponivel(proj.valor_brl);
  const mes = dados.mes || {};
  const cacheIndisp = bancoIndisp || ehIndisponivel(mes.chamadas_cache) || ehIndisponivel(mes.chamadas_totais);
  const totalMes = Number(mes.chamadas_totais) || 0;

  return el("section", { class: "metric-strip cols-4 cost-strip" },
    metricaCusto("Hoje", dados.hoje, "custo-hoje", bancoIndisp),
    metricaCusto("Mês atual", mes, "custo-mes", bancoIndisp),
    metrica({
      rotulo: "Projeção mensal",
      testid: "custo-projecao",
      testidValor: "custo-projecao-valor",
      valor: projIndisp ? null : fmtMoedaBrlCompacta(proj.valor_brl),
      status: bancoIndisp ? null : statusPonto(tomStatusCusto(proj.status), rotuloStatusCusto(proj.status), { class: "status-sm" }),
      rodape: projIndisp
        ? (bancoIndisp ? "—" : "Falta custo apurado para projetar")
        : [`Dia ${fmtInt(proj.dias_decorridos)} de ${fmtInt(proj.dias_no_mes)}, `, el("b", null, fmtMoedaUsd(proj.valor_usd))],
      rodape2: projIndisp ? null : (proj.parcial ? "Não conta chamadas sem custo" : "Mantido o ritmo do mês"),
    }),
    metrica({
      rotulo: "Respostas do cache",
      testid: "custo-cache-card",
      testidValor: "custo-cache-valor",
      valor: cacheIndisp ? null : fmtInt(mes.chamadas_cache),
      rodape: cacheIndisp
        ? "—"
        : totalMes === 0
          ? "Nenhuma chamada no mês"
          : `${fmtPctCompacto((Number(mes.chamadas_cache) / totalMes) * 100)} das ${fmtInt(totalMes)} chamadas do mês`,
      rodape2: cacheIndisp ? null : "Não geram cobrança",
    })
  );
}

function renderOrcamento(dados, ctx, ehViewer, recarregar, bancoIndisp, rascunho) {
  const orc = dados.orcamento || {};
  const geral = dados.alertas?.geral || "indisponivel";
  const normAlerta = (a) => (typeof a === "string"
    ? { status: a, pct: null, gasto_brl: null, limite_brl: null }
    : (a || { status: "indisponivel" }));

  const itens = [
    ["Mensal", normAlerta(dados.alertas?.mensal), "alerta-mensal"],
    ["Diário", normAlerta(dados.alertas?.diario), "alerta-diario"],
    ["Projeção do mês", normAlerta(dados.alertas?.projecao), "alerta-projecao"],
  ];

  const blocos = itens.map(([nome, a, testid]) => {
    const pctIndisp = ehIndisponivel(a.pct);
    const status = a.status || "indisponivel";
    return el("div", { class: "budget-item", dataset: { testid, status } },
      el("div", { class: "budget-top" },
        el("span", { class: "budget-name" }, nome),
        el("span", { class: `budget-pct${pctIndisp ? " is-unavail" : ""}` }, pctIndisp ? "Indisponível" : fmtPctCompacto(a.pct))
      ),
      el("div", { class: "budget-amount" },
        bancoIndisp ? "—" : ehIndisponivel(a.gasto_brl)
          ? `Limite de ${fmtMoedaBrlCompacta(a.limite_brl)}`
          : `${fmtMoedaBrlCompacta(a.gasto_brl)} de ${fmtMoedaBrlCompacta(a.limite_brl)}`
      ),
      el("div", { class: "budget-rail" },
        criarBarraOrcamento({
          pct: a.pct,
          avisoPct: orc.alerta_aviso_pct ?? 80,
          criticoPct: orc.alerta_critico_pct ?? 100,
          status,
        })
      ),
      el("div", { class: "budget-status" },
        statusPonto(tomStatusAlerta(status), ROTULO_ALERTA[status] || "Indisponível", { class: "status-sm" })
      )
    );
  });

  const campo = (id, rotulo, valor, { prefixo = "", sufixo = "", step = "0.01", min = "0.01", max = null } = {}) => el("div", { class: "field" },
    el("label", { for: id }, rotulo),
    el("div", { class: "input-affix" },
      prefixo ? el("span", { class: "affix pre" }, prefixo) : null,
      el("input", {
        class: `input tabular${prefixo ? " has-pre" : ""}${sufixo ? " has-post" : ""}`,
        id,
        type: "number",
        step,
        min,
        max,
        value: String(rascunho[id] ?? valor),
        disabled: ehViewer,
        onInput: (e) => {
          if (e.target.value === String(valor)) delete rascunho[id];
          else rascunho[id] = e.target.value;
        },
      }),
      sufixo ? el("span", { class: "affix post" }, sufixo) : null
    )
  );

  const form = el("form", {
    class: "budget-form",
    dataset: { testid: "form-orcamento" },
    onSubmit: async (e) => {
      e.preventDefault();
      if (ehViewer) {
        ctx.notificar("warn", "Seu acesso é só de leitura.");
        return;
      }
      const v = (id) => Number(form.querySelector(`#${id}`).value);
      try {
        await apiAdmin.salvarOrcamento({
          ambiente: ctx.ambiente,
          orcamento_mensal_brl: v("orc-mensal"),
          orcamento_diario_brl: v("orc-diario"),
          alerta_aviso_pct: Math.round(v("orc-aviso")),
          alerta_critico_pct: Math.round(v("orc-critico")),
        });
        for (const id of Object.keys(rascunho)) delete rascunho[id];
        await recarregar();
        ctx.notificar("ok", `Orçamento de ${ROTULOS_AMBIENTE[ctx.ambiente]} salvo.`);
      } catch (err) {
        ctx.notificar("danger", err.message);
      }
    },
  },
    campo("orc-mensal", "Limite mensal", orc.orcamento_mensal_brl ?? 150, { prefixo: "R$" }),
    campo("orc-diario", "Limite diário", orc.orcamento_diario_brl ?? 10, { prefixo: "R$" }),
    campo("orc-aviso", "Aviso em", orc.alerta_aviso_pct ?? 80, { sufixo: "%", step: "1", min: "1", max: "200" }),
    campo("orc-critico", "Crítico em", orc.alerta_critico_pct ?? 100, { sufixo: "%", step: "1", min: "1", max: "500" }),
    el("span", { class: "field-hint" },
      ehViewer
        ? "Só leitura"
        : orc.atualizado_em
          ? `Alterado por ${orc.atualizado_por || "sistema"} em ${fmtDataHora(orc.atualizado_em)}`
          : "Valores iniciais, ainda não ajustados"
    ),
    el("button", {
      type: "submit",
      class: "btn btn-primary",
      disabled: ehViewer,
      dataset: { testid: "btn-salvar-orcamento" },
    }, "Salvar orçamento")
  );

  return el("section", { class: "panel", dataset: { testid: "card-orcamento" } },
    cabecalhoPainel({
      titulo: "Orçamento e alertas",
      subtitulo: bancoIndisp ? "" : `Avisa em ${fmtInt(orc.alerta_aviso_pct ?? 80)}% e fica crítico em ${fmtInt(orc.alerta_critico_pct ?? 100)}% do limite`,
      direita: statusPonto(tomStatusAlerta(geral), ROTULO_ALERTA[geral] || "Indisponível", {
        dataset: { testid: "alerta-orcamento-geral", status: geral },
      }),
    }),
    el("div", { class: "budget-grid" }, blocos),
    bancoIndisp
      ? el("p", { class: "panel-foot" }, "Os limites voltam a ser editáveis quando o banco de dados responder.")
      : form
  );
}

function celulaCusto(valor) {
  return ehIndisponivel(valor)
    ? el("span", { class: "cell-unavail" }, "Indisponível")
    : fmtMoedaBrlCompacta(valor);
}

function renderPorRecurso(porRecurso) {
  const max = Math.max(0, ...porRecurso.map((r) => Number(r.mes?.custo_conhecido_brl) || 0));
  return el("section", { class: "panel" },
    cabecalhoPainel({ titulo: "Por recurso", subtitulo: "Custo conhecido no mês" }),
    tabelaAdaptavel(
      el("table", { class: "table table-compact" },
        el("thead", null,
          el("tr", null,
            el("th", null, "Recurso"),
            el("th", null, ""),
            el("th", { class: "num" }, "Mês"),
            el("th", null, "Situação")
          )
        ),
        el("tbody", null,
          porRecurso.map((r) => {
            const m = r.mes || {};
            const valor = m.custo_conhecido_brl;
            const frac = max > 0 && !ehIndisponivel(valor) ? Number(valor) / max : 0;
            return el("tr", null,
              el("td", null, el("span", { class: "cell-main" }, rotuloRecurso(r.recurso))),
              el("td", null, criarMiniBarra(frac)),
              el("td", { class: "num" }, celulaCusto(valor)),
              el("td", null, statusPonto(tomStatusCusto(m.cost_status), rotuloStatusCusto(m.cost_status), { class: "status-sm" }))
            );
          })
        )
      )
    )
  );
}

function renderPorProvedor(porProvedor, bancoIndisp) {
  return el("section", { class: "panel" },
    cabecalhoPainel({ titulo: "Por provedor", subtitulo: "Modelo sem tarifa aparece como Indisponível" }),
    porProvedor.length === 0
      ? el("div", { class: "chart-empty" }, bancoIndisp ? "Indisponível" : "Nenhuma chamada neste mês.")
      : tabelaAdaptavel(
          el("table", { class: "table table-compact" },
            el("thead", null,
              el("tr", null,
                el("th", null, "Provedor"),
                el("th", { class: "num" }, "Pagas / cache"),
                el("th", { class: "num" }, "Mês"),
                el("th", null, "Situação")
              )
            ),
            el("tbody", null,
              porProvedor.map((p) => {
                const m = p.mes || {};
                return el("tr", null,
                  el("td", null,
                    el("span", { class: "cell-main" }, rotuloProvedor(p.provedor)),
                    el("span", { class: "cell-sub mono quebra" }, (p.modelos || []).join(", ") || "—")
                  ),
                  el("td", { class: "num" }, `${fmtInt(m.chamadas_pagas)} / ${fmtInt(m.chamadas_cache)}`),
                  el("td", { class: "num" }, celulaCusto(m.custo_conhecido_brl)),
                  el("td", null, statusPonto(tomStatusCusto(m.cost_status), rotuloStatusCusto(m.cost_status), { class: "status-sm" }))
                );
              })
            )
          )
        )
  );
}

function abrirModalTarifa(ctx, ehViewer, recarregar, modelo = null) {
  const tProv = el("input", { class: "input", id: "tarifa-prov", value: modelo?.provedor || "openai", required: true });
  const tMod = el("input", { class: "input mono", id: "tarifa-mod", value: modelo?.modelo || "", placeholder: "gpt-4.1-mini", required: true });
  const tMoeda = el("select", { class: "select", id: "tarifa-moeda" },
    el("option", { value: "USD", selected: true }, "USD"),
    el("option", { value: "BRL" }, "BRL")
  );
  const tCambio = el("input", { class: "input num tabular", id: "tarifa-cambio", type: "number", step: "0.01", value: "5.80" });
  const tUnidadeTipo = el("select", { class: "select", id: "tarifa-unit-type" },
    el("option", { value: "tokens", selected: true }, "Tokens (por milhão)"),
    el("option", { value: "chars" }, "Caracteres (por milhão)"),
    el("option", { value: "requests" }, "Chamadas (por mil)")
  );
  const tEntrada = el("input", { class: "input num tabular", id: "tarifa-entrada", type: "number", step: "0.001", placeholder: "0,00" });
  const tSaida = el("input", { class: "input num tabular", id: "tarifa-saida", type: "number", step: "0.001", placeholder: "0,00" });
  const tUnidadeVal = el("input", { class: "input num tabular", id: "tarifa-unidade", type: "number", step: "0.001", placeholder: "—" });
  const tConfianca = el("select", { class: "select", id: "tarifa-confianca" },
    el("option", { value: "confirmed", selected: true }, "Confirmado"),
    el("option", { value: "estimated" }, "Estimado")
  );
  const tNota = el("input", { class: "input", id: "tarifa-nota", placeholder: "Opcional" });

  const camposTokens = el("div", { class: "field-row" },
    el("div", { class: "field" }, el("label", { for: "tarifa-entrada" }, "Entrada (por milhão)"), tEntrada),
    el("div", { class: "field" }, el("label", { for: "tarifa-saida" }, "Saída (por milhão)"), tSaida)
  );
  const campoUnidade = el("div", { class: "field", hidden: true },
    el("label", { for: "tarifa-unidade" }, "Preço por unidade"), tUnidadeVal
  );
  tUnidadeTipo.addEventListener("change", () => {
    const ehTokens = tUnidadeTipo.value === "tokens";
    camposTokens.hidden = !ehTokens;
    campoUnidade.hidden = ehTokens;
  });

  const dialog = abrirModal("modal-tarifa", {
    titulo: "Nova tarifa",
    subtitulo: "Vale a partir de agora. As tarifas anteriores continuam no histórico.",
    largo: true,
    attrsForm: { dataset: { testid: "form-tarifa" } },
    corpo: [
      el("div", { class: "field-row" },
        el("div", { class: "field" }, el("label", { for: "tarifa-prov" }, "Provedor"), tProv),
        el("div", { class: "field" }, el("label", { for: "tarifa-mod" }, "Modelo"), tMod)
      ),
      el("div", { class: "field-row cols-3" },
        el("div", { class: "field" }, el("label", { for: "tarifa-unit-type" }, "Unidade"), tUnidadeTipo),
        el("div", { class: "field" }, el("label", { for: "tarifa-moeda" }, "Moeda"), tMoeda),
        el("div", { class: "field" }, el("label", { for: "tarifa-cambio" }, "Reais por dólar"), tCambio)
      ),
      camposTokens,
      campoUnidade,
      el("div", { class: "field-row" },
        el("div", { class: "field" }, el("label", { for: "tarifa-confianca" }, "Preço"), tConfianca),
        el("div", { class: "field" }, el("label", { for: "tarifa-nota" }, "Nota"), tNota)
      ),
    ],
    botaoPrimario: el("button", { type: "submit", class: "btn btn-primary", disabled: ehViewer, dataset: { testid: "btn-confirmar-tarifa" } }, "Cadastrar tarifa"),
    aoEnviar: async () => {
      if (ehViewer) {
        ctx.notificar("warn", "Seu acesso é só de leitura.");
        return;
      }
      const num = (inp) => {
        const raw = String(inp.value ?? "").trim();
        return raw === "" ? null : Number(raw);
      };
      const unitType = tUnidadeTipo.value;
      try {
        await apiAdmin.criarTarifa({
          provedor: tProv.value.trim().toLowerCase(),
          modelo: tMod.value.trim(),
          moeda: tMoeda.value,
          cambio_brl: num(tCambio),
          unit_type: unitType,
          ...(unitType === "tokens"
            ? { tarifa_entrada: num(tEntrada), tarifa_saida: num(tSaida) }
            : { tarifa_unidade: num(tUnidadeVal) }),
          confianca: tConfianca.value,
          nota: tNota.value.trim(),
        });
        dialog.close();
        await recarregar();
        ctx.notificar("ok", "Tarifa cadastrada. Ela vale para as próximas chamadas.");
      } catch (err) {
        ctx.notificar("danger", err.message);
      }
    },
  });
}

function renderTarifas(tarifas, ctx, ehViewer, recarregar, bancoIndisp) {
  const fmtPreco = (v, moeda) => {
    if (ehIndisponivel(v)) return "—";
    const n = Number(v);
    return `${moeda === "BRL" ? "R$" : "US$"} ${n.toLocaleString("pt-BR", { minimumFractionDigits: 2, maximumFractionDigits: 4 })}`;
  };
  return el("section", { class: "panel", dataset: { testid: "tabela-tarifas" } },
    cabecalhoPainel({
      titulo: "Tarifas",
      subtitulo: bancoIndisp ? "" : `${plural(tarifas.length, "tarifa usada", "tarifas usadas")} para calcular o custo`,
      direita: el("button", {
        type: "button",
        class: "btn btn-sm",
        disabled: ehViewer || bancoIndisp,
        dataset: { testid: "btn-nova-tarifa" },
        onClick: () => abrirModalTarifa(ctx, ehViewer, recarregar),
      }, icone("mais", 14), "Nova tarifa"),
    }),
    tabelaAdaptavel(
      el("table", { class: "table" },
        el("thead", null,
          el("tr", null,
            el("th", null, "Provedor e modelo"),
            el("th", null, "Unidade"),
            el("th", { class: "num" }, "Entrada"),
            el("th", { class: "num" }, "Saída"),
            el("th", { class: "num" }, "Câmbio"),
            el("th", null, "Preço"),
            el("th", null, "Vigência"),
            el("th", null, "Nota")
          )
        ),
        el("tbody", null,
          tarifas.length === 0
            ? el("tr", { class: "empty-row" }, el("td", { colspan: "8" }, bancoIndisp ? "Indisponível" : "Nenhuma tarifa cadastrada. Sem tarifa, o custo do modelo fica Indisponível."))
            : tarifas.map((t) => {
                const ehTokens = t.unit_type === "tokens";
                return el("tr", null,
                  el("td", null,
                    el("span", { class: "cell-main" }, rotuloProvedor(t.provedor)),
                    el("span", { class: "cell-sub mono" }, t.modelo)
                  ),
                  el("td", { class: "soft" }, ehTokens ? "Milhão de tokens" : t.unit_type === "chars" ? "Milhão de caracteres" : "Mil chamadas"),
                  el("td", { class: "num" }, ehTokens ? fmtPreco(t.tarifa_entrada, t.moeda) : fmtPreco(t.tarifa_unidade, t.moeda)),
                  el("td", { class: "num" }, ehTokens ? fmtPreco(t.tarifa_saida, t.moeda) : el("span", { class: "cell-dim" }, "—")),
                  el("td", { class: "num soft" }, t.moeda === "BRL" ? "—" : `× ${Number(t.cambio_brl).toLocaleString("pt-BR", { minimumFractionDigits: 2 })}`),
                  el("td", null, statusPonto(t.confianca === "confirmed" ? "ok" : "warn", t.confianca === "confirmed" ? "Confirmado" : "Estimado", { class: "status-sm" })),
                  el("td", { class: "nowrap soft tabular" },
                    t.vigencia_fim
                      ? `${fmtDataCurta(t.vigencia_inicio)} a ${fmtDataCurta(t.vigencia_fim)}`
                      : `Desde ${fmtDataCurta(t.vigencia_inicio)}`
                  ),
                  el("td", { class: "muted" }, t.nota || "—")
                );
              })
        )
      )
    )
  );
}

export async function montarCustos(container, ctx) {
  let dados = null;
  // Campos do orcamento editados e ainda nao salvos: sobrevivem a "Atualizar".
  const rascunho = {};
  ctx.definirPendencias(() => (Object.keys(rascunho).length > 0 ? ["Orçamento e alertas"] : []));

  async function carregar() {
    dados = await apiAdmin.obterCustos(ctx.ambiente);
    redesenharComFoco(container, renderizar);
  }

  const recarregar = async () => {
    try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
  };

  function renderizar() {
    limparNo(container);
    const ehViewer = ctx.sessao?.role !== "admin";
    const bancoIndisp = Boolean(dados?.banco_indisponivel);

    container.appendChild(cabecalhoPagina({
      titulo: "Custos e Orçamento",
      ambiente: ctx.ambiente,
      subtitulo: "Valores em reais",
      acoes: el("button", {
        type: "button",
        class: "btn",
        dataset: { foco: "atualizar" },
        onClick: async () => {
          try {
            await carregar();
            ctx.notificar("ok", "Custos atualizados.");
          } catch (err) {
            ctx.notificar("danger", err.message);
          }
        },
      }, icone("atualizar", 14), "Atualizar"),
    }));

    if (bancoIndisp) {
      container.appendChild(avisoIndisponivel({
        testid: "banner-custos-indisponivel",
        texto: "O banco de dados não respondeu. Custos, limites e tarifas estão indisponíveis, não zerados.",
        aoTentar: recarregar,
      }));
    }

    container.appendChild(renderMetricas(dados, bancoIndisp));
    container.appendChild(renderOrcamento(dados, ctx, ehViewer, carregar, bancoIndisp, rascunho));
    container.appendChild(el("div", { class: "grid-2" },
      renderPorRecurso(dados.por_recurso || []),
      renderPorProvedor(dados.por_provedor || [], bancoIndisp)
    ));
    container.appendChild(renderTarifas(dados.tarifas || [], ctx, ehViewer, carregar, bancoIndisp));
  }

  await carregar();

  container.addEventListener("pagina-visivel", () => {
    if (ctx.entrada?.mostrar) mostrarBloco(container, ctx.entrada.mostrar);
    if (ctx.entrada?.novaTarifa && !dados.banco_indisponivel) {
      mostrarBloco(container, "tabela-tarifas");
      abrirModalTarifa(ctx, ctx.sessao?.role !== "admin", carregar, ctx.entrada.novaTarifa);
    }
  }, { once: true });
}
