// Aba 2 · Custos & Orcamento.
// Distingue explicitamente Confirmado, Estimado e Indisponivel (NUNCA R$ 0,00 falso!),
// destaca economia de cache ($0 marginal) e permite editar orcamento e tarifas vigentes.

import {
  apiAdmin,
  el,
  fmtDataCurta,
  fmtInt,
  fmtMoedaBrl,
  fmtMoedaUsd,
  fmtPct,
  fmtStatusAlerta,
  fmtStatusCusto,
  limparNo,
  rotuloProvedor,
  rotuloRecurso,
} from "../api.js";
import {
  criarBarraOrcamento,
  criarGraficoCustosPorRecurso,
} from "../charts.js";

function renderCardResumoCusto(titulo, bloco, testid, bancoIndisponivel = false) {
  const st = fmtStatusCusto(bloco?.cost_status);
  const indisp = bancoIndisponivel || bloco?.cost_status === "unavailable" || bloco?.custo_conhecido_brl === null;

  const valorPrincipal = indisp
    ? el("div", { class: "kpi-value-unavail", dataset: { testid: `${testid}-valor` } }, "Indisponível")
    : el("div", { class: "kpi-value kpi-value-lg tabular", dataset: { testid: `${testid}-valor` } },
        fmtMoedaBrl(bloco.custo_conhecido_brl)
      );

  const pills = [];
  if (indisp) {
    pills.push(el("span", { class: "badge badge-unavail" },
      bancoIndisponivel || bloco?.eventos_indisponiveis === null
        ? "Banco D1 indisponível"
        : `${fmtInt(bloco?.eventos_indisponiveis ?? 0)} evento(s) sem tarifa ou contagem`
    ));
  } else {
    pills.push(el("span", { class: "badge badge-ok tabular" },
      `Confirmado: ${fmtMoedaBrl(bloco.custo_confirmado_brl)}`
    ));
    pills.push(el("span", { class: "badge badge-warn tabular" },
      `Estimado: ${fmtMoedaBrl(bloco.custo_estimado_brl)}`
    ));
    if (bloco.parcial) {
      pills.push(el("span", { class: "badge badge-unavail tabular" },
        `+ ${fmtInt(bloco.eventos_indisponiveis)} indisponível(is)`
      ));
    }
  }

  return el("div", { class: "kpi-card", dataset: { testid } },
    el("div", { class: "kpi-label" },
      el("span", null, titulo),
      el("span", { class: `badge ${st.classe}` }, st.rotulo)
    ),
    valorPrincipal,
    el("div", { class: "kpi-meta tabular" },
      indisp
        ? el("span", null, bancoIndisponivel
            ? "Não foi possível consultar o banco D1."
            : "Nunca exibimos R$ 0,00 falso sem tarifa vigente.")
        : el("span", null, `${fmtMoedaUsd(bloco.custo_conhecido_usd)} · ${fmtInt(bloco.chamadas_pagas)} pagas / ${fmtInt(bloco.chamadas_totais)} totais`)
    ),
    el("div", { class: "cost-breakdown-pills" }, pills)
  );
}

function renderCardProjecao(projecao, bancoIndisponivel = false) {
  const st = fmtStatusCusto(projecao?.status);
  const indisp = bancoIndisponivel || projecao?.status === "unavailable" || projecao?.valor_brl === null;

  return el("div", { class: "kpi-card", dataset: { testid: "custo-projecao" } },
    el("div", { class: "kpi-label" },
      el("span", null, "Projeção Mensal"),
      el("span", { class: `badge ${st.classe}` }, st.rotulo)
    ),
    indisp
      ? el("div", { class: "kpi-value-unavail", dataset: { testid: "custo-projecao-valor" } }, "Indisponível")
      : el("div", { class: "kpi-value kpi-value-lg tabular", dataset: { testid: "custo-projecao-valor" } },
          fmtMoedaBrl(projecao.valor_brl)
        ),
    el("div", { class: "kpi-meta tabular" },
      el("span", null, `Dia ${fmtInt(projecao?.dias_decorridos)} de ${fmtInt(projecao?.dias_no_mes)}`),
      !indisp ? el("span", null, fmtMoedaUsd(projecao.valor_usd)) : null
    ),
    el("div", { class: "cost-breakdown-pills" },
      bancoIndisponivel
        ? el("span", { class: "badge badge-unavail" }, "Banco D1 indisponível")
        : projecao?.parcial
          ? el("span", { class: "badge badge-warn" }, "Projeção parcial (eventos sem tarifa)")
          : el("span", { class: "badge badge-muted" }, "Base linear do mês atual")
    )
  );
}

function renderCardEconomiaCache(mes, bancoIndisponivel = false) {
  if (bancoIndisponivel || mes?.chamadas_cache === null) {
    return el("div", { class: "kpi-card card-cache", dataset: { testid: "custo-cache-card" } },
      el("div", { class: "kpi-label" },
        el("span", null, "Economia de Cache"),
        el("span", { class: "badge badge-unavail" }, "Indisponível")
      ),
      el("div", { class: "kpi-value-unavail" }, "Indisponível"),
      el("div", { class: "kpi-meta tabular" },
        el("span", null, "Banco D1 indisponível para contabilizar hits de cache.")
      ),
      el("div", { class: "cost-breakdown-pills" },
        el("span", { class: "badge badge-unavail" }, "Sem dados no momento")
      )
    );
  }
  const hits = Number(mes?.chamadas_cache) || 0;
  return el("div", { class: "kpi-card card-cache", dataset: { testid: "custo-cache-card" } },
    el("div", { class: "kpi-label" },
      el("span", null, "Economia de Cache"),
      el("span", { class: "badge badge-info" }, "0 chamadas pagas")
    ),
    el("div", { class: "kpi-value kpi-value-lg tabular" }, fmtMoedaBrl(0)),
    el("div", { class: "kpi-meta tabular" },
      el("span", null, `${fmtInt(hits)} cache hit(s) no mês com custo marginal R$ 0,00`)
    ),
    el("div", { class: "cost-breakdown-pills" },
      el("span", { class: "badge badge-ok" }, "Confirmado · $0 marginal")
    )
  );
}

export async function montarCustos(container, ctx) {
  let dados = null;

  async function carregar() {
    dados = await apiAdmin.obterCustos(ctx.ambiente);
    renderizar();
  }

  function renderizar() {
    limparNo(container);
    const wrap = el("div", { class: "section-gap" });
    const ehViewer = ctx.sessao?.role !== "admin";
    const bancoIndisponivel = Boolean(dados?.banco_indisponivel);

    if (bancoIndisponivel) {
      wrap.appendChild(el("div", { class: "banner banner-warn", dataset: { testid: "banner-custos-indisponivel" } },
        dados.mensagem || "Banco de dados (D1) indisponível; custos e alertas exibidos como Indisponível."
      ));
    }

    // 1. Cards de resumo (Hoje, Mes Atual, Projecao, Economia de Cache)
    wrap.appendChild(el("section", { class: "kpi-grid-4" },
      renderCardResumoCusto("Hoje", dados.hoje, "custo-hoje", bancoIndisponivel),
      renderCardResumoCusto("Mês Atual", dados.mes, "custo-mes", bancoIndisponivel),
      renderCardProjecao(dados.projecao, bancoIndisponivel),
      renderCardEconomiaCache(dados.mes, bancoIndisponivel)
    ));

    // 2. Card de Orcamento & Alertas
    const alertaGeral = fmtStatusAlerta(dados.alertas?.geral);
    const orc = dados.orcamento || {};

    const inputMensal = el("input", {
      class: "input tabular",
      id: "orc-mensal",
      type: "number",
      step: "0.01",
      min: "0.01",
      value: String(orc.orcamento_mensal_brl ?? 150),
      disabled: ehViewer,
    });
    const inputDiario = el("input", {
      class: "input tabular",
      id: "orc-diario",
      type: "number",
      step: "0.01",
      min: "0.01",
      value: String(orc.orcamento_diario_brl ?? 10),
      disabled: ehViewer,
    });
    const inputAviso = el("input", {
      class: "input tabular",
      id: "orc-aviso",
      type: "number",
      step: "1",
      min: "1",
      max: "200",
      value: String(orc.alerta_aviso_pct ?? 80),
      disabled: ehViewer,
    });
    const inputCritico = el("input", {
      class: "input tabular",
      id: "orc-critico",
      type: "number",
      step: "1",
      min: "1",
      max: "500",
      value: String(orc.alerta_critico_pct ?? 100),
      disabled: ehViewer,
    });

    const formOrcamento = el("form", {
      dataset: { testid: "form-orcamento" },
      onSubmit: async (e) => {
        e.preventDefault();
        if (ehViewer) {
          ctx.notificar("warn", "Perfil somente-leitura (viewer): alterações de orçamento exigem role admin (403).");
          return;
        }
        try {
          await apiAdmin.salvarOrcamento({
            ambiente: ctx.ambiente,
            orcamento_mensal_brl: Number(inputMensal.value),
            orcamento_diario_brl: Number(inputDiario.value),
            alerta_aviso_pct: Math.round(Number(inputAviso.value)),
            alerta_critico_pct: Math.round(Number(inputCritico.value)),
          });
          await carregar();
          ctx.notificar("ok", `Orçamento do ambiente ${ctx.ambiente} salvo e auditado.`);
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    },
      el("div", { class: "form-grid-4" },
        el("div", { class: "field" }, el("label", { for: "orc-mensal" }, "Limite Mensal (BRL)"), inputMensal),
        el("div", { class: "field" }, el("label", { for: "orc-diario" }, "Limite Diário (BRL)"), inputDiario),
        el("div", { class: "field" }, el("label", { for: "orc-aviso" }, "Limiar Aviso (%)"), inputAviso),
        el("div", { class: "field" }, el("label", { for: "orc-critico" }, "Limiar Crítico (%)"), inputCritico)
      ),
      el("div", { class: "form-actions" },
        el("span", { class: "text-muted" },
          ehViewer
            ? "Modo somente-leitura (viewer): edição bloqueada; mutações diretas retornam HTTP 403."
            : `Última atualização por ${orc.atualizado_por || "sistema"}`
        ),
        el("button", {
          type: "submit",
          class: "btn btn-primary",
          disabled: ehViewer,
          dataset: { testid: "btn-salvar-orcamento" },
        }, "Salvar orçamento")
      )
    );

    const normAlerta = (a) => (typeof a === "string"
      ? { status: a, pct: null, gasto_brl: null, limite_brl: null, parcial: true }
      : (a || {}));
    const alertaMensal = normAlerta(dados.alertas?.mensal);
    const alertaDiario = normAlerta(dados.alertas?.diario);
    const stM = fmtStatusAlerta(alertaMensal.status);
    const stD = fmtStatusAlerta(alertaDiario.status);

    wrap.appendChild(el("section", { class: "card", dataset: { testid: "card-orcamento" } },
      el("div", { class: "card-header" },
        el("div", null,
          el("h2", { class: "card-title" }, `Orçamento & Alertas · ${ctx.ambiente}`),
          el("p", { class: "card-subtitle" }, "Limiares visuais em 80% (aviso) e 100% (crítico). Alertas nunca usam zero falso quando o custo está indisponível.")
        ),
        el("span", {
          class: `badge ${alertaGeral.classe}`,
          dataset: { testid: "alerta-orcamento-geral", status: dados.alertas?.geral || "indisponivel" },
        }, alertaGeral.rotulo)
      ),
      el("div", { class: "budget-gauges" },
        el("div", { class: "gauge-panel" },
          el("div", { class: "gauge-header" },
            el("span", null, "Consumo Mensal"),
            el("span", { class: `badge ${stM.classe}` }, stM.rotulo)
          ),
          criarBarraOrcamento({
            gastoBrl: alertaMensal.gasto_brl,
            limiteBrl: alertaMensal.limite_brl,
            avisoPct: orc.alerta_aviso_pct ?? 80,
            criticoPct: orc.alerta_critico_pct ?? 100,
            status: alertaMensal.status,
            pct: alertaMensal.pct,
          })
        ),
        el("div", { class: "gauge-panel" },
          el("div", { class: "gauge-header" },
            el("span", null, "Consumo Diário"),
            el("span", { class: `badge ${stD.classe}` }, stD.rotulo)
          ),
          criarBarraOrcamento({
            gastoBrl: alertaDiario.gasto_brl,
            limiteBrl: alertaDiario.limite_brl,
            avisoPct: orc.alerta_aviso_pct ?? 80,
            criticoPct: orc.alerta_critico_pct ?? 100,
            status: alertaDiario.status,
            pct: alertaDiario.pct,
          })
        )
      ),
      formOrcamento
    ));

    // 3. Quebra por Recurso (5) e por Provedor/Modelo
    const cardPorRecurso = el("section", { class: "card" },
      el("div", { class: "card-header" },
        el("div", null,
          el("h2", { class: "card-title" }, "Custos por Recurso (5 recursos)"),
          el("p", { class: "card-subtitle" }, "Distinção de Confirmado, Estimado, Cache ($0) e Indisponível no mês.")
        )
      ),
      criarGraficoCustosPorRecurso(dados.por_recurso || []),
      el("div", { class: "table-wrap mt-md" },
        el("table", { class: "data-table" },
          el("thead", null,
            el("tr", null,
              el("th", null, "Recurso"),
              el("th", { class: "num" }, "Hoje"),
              el("th", { class: "num" }, "Mês (Confirmado)"),
              el("th", { class: "num" }, "Mês (Estimado)"),
              el("th", { class: "num" }, "Cache"),
              el("th", { class: "num" }, "Status")
            )
          ),
          el("tbody", null,
            (dados.por_recurso || []).map((r) => {
              const m = r.mes || {};
              const h = r.hoje || {};
              const stR = fmtStatusCusto(m.cost_status);
              return el("tr", null,
                el("td", null, el("strong", null, rotuloRecurso(r.recurso))),
                el("td", { class: "num" }, h.custo_conhecido_brl === null ? "Indisponível" : fmtMoedaBrl(h.custo_conhecido_brl)),
                el("td", { class: "num" }, m.custo_confirmado_brl === null ? "Indisponível" : fmtMoedaBrl(m.custo_confirmado_brl)),
                el("td", { class: "num" }, m.custo_estimado_brl === null ? "Indisponível" : fmtMoedaBrl(m.custo_estimado_brl)),
                el("td", { class: "num" }, m.chamadas_cache === null ? "Indisponível" : fmtInt(m.chamadas_cache ?? 0)),
                el("td", { class: "num" }, el("span", { class: `badge ${stR.classe}` }, stR.rotulo))
              );
            })
          )
        )
      )
    );

    const cardPorProvedor = el("section", { class: "card" },
      el("div", { class: "card-header" },
        el("div", null,
          el("h2", { class: "card-title" }, "Custos por Provedor / Modelo"),
          el("p", { class: "card-subtitle" }, "Eventos sem tarifa vigente permanecem sinalizados como Indisponível.")
        )
      ),
      (dados.por_provedor || []).length === 0
        ? el("div", { class: "chart-empty" }, bancoIndisponivel
            ? "Indisponível — falha ao consultar o banco D1."
            : "Sem eventos de provedor no mês atual.")
        : el("div", { class: "table-wrap" },
            el("table", { class: "data-table" },
              el("thead", null,
                el("tr", null,
                  el("th", null, "Provedor"),
                  el("th", null, "Modelos"),
                  el("th", { class: "num" }, "Pagas / Cache"),
                  el("th", { class: "num" }, "Mês (BRL)"),
                  el("th", { class: "num" }, "Status")
                )
              ),
              el("tbody", null,
                (dados.por_provedor || []).map((p) => {
                  const m = p.mes || {};
                  const stP = fmtStatusCusto(m.cost_status);
                  return el("tr", null,
                    el("td", null, el("strong", null, rotuloProvedor(p.provedor))),
                    el("td", { class: "mono" }, (p.modelos || []).join(", ") || "—"),
                    el("td", { class: "num" }, `${fmtInt(m.chamadas_pagas)} / ${fmtInt(m.chamadas_cache)}`),
                    el("td", { class: "num" }, m.custo_conhecido_brl === null ? "Indisponível" : fmtMoedaBrl(m.custo_conhecido_brl)),
                    el("td", { class: "num" }, el("span", { class: `badge ${stP.classe}` }, stP.rotulo))
                  );
                })
              )
            )
          )
    );

    wrap.appendChild(el("div", { class: "grid-2-eq" }, cardPorRecurso, cardPorProvedor));

    // 4. Tabela de Tarifas & Vigencia + Formulario para cadastrar nova tarifa
    const tProv = el("input", { class: "input", id: "tarifa-prov", placeholder: "openai", value: "openai", disabled: ehViewer, required: true });
    const tMod = el("input", { class: "input", id: "tarifa-mod", placeholder: "gpt-4.1-mini", disabled: ehViewer, required: true });
    const tMoeda = el("select", { class: "select", id: "tarifa-moeda", disabled: ehViewer },
      el("option", { value: "USD", selected: true }, "USD"),
      el("option", { value: "BRL" }, "BRL")
    );
    const tCambio = el("input", { class: "input tabular", id: "tarifa-cambio", type: "number", step: "0.01", value: "5.80", disabled: ehViewer });
    const tUnidadeTipo = el("select", { class: "select", id: "tarifa-unit-type", disabled: ehViewer },
      el("option", { value: "tokens", selected: true }, "Tokens (/1M)"),
      el("option", { value: "chars" }, "Caracteres (/1M)"),
      el("option", { value: "requests" }, "Requisições (/1k)")
    );
    const tEntrada = el("input", { class: "input tabular", id: "tarifa-entrada", type: "number", step: "0.001", value: "0.15", disabled: ehViewer });
    const tSaida = el("input", { class: "input tabular", id: "tarifa-saida", type: "number", step: "0.001", value: "0.60", disabled: ehViewer });
    const tUnidadeVal = el("input", { class: "input tabular", id: "tarifa-unidade", type: "number", step: "0.001", placeholder: "Para chars/req", disabled: ehViewer });
    const tConfianca = el("select", { class: "select", id: "tarifa-confianca", disabled: ehViewer },
      el("option", { value: "confirmed", selected: true }, "Confirmada"),
      el("option", { value: "estimated" }, "Estimada")
    );
    const tNota = el("input", { class: "input", id: "tarifa-nota", placeholder: "Observação de vigência", disabled: ehViewer });

    const formTarifa = el("form", {
      class: "mt-md",
      dataset: { testid: "form-tarifa" },
      onSubmit: async (e) => {
        e.preventDefault();
        if (ehViewer) {
          ctx.notificar("warn", "Perfil somente-leitura (viewer): cadastro de tarifa exige role admin (403).");
          return;
        }
        try {
          const unitType = tUnidadeTipo.value;
          const parseNumInput = (inp) => {
            const raw = String(inp.value ?? "").trim();
            return raw === "" ? null : Number(raw);
          };
          await apiAdmin.criarTarifa({
            provedor: tProv.value.trim().toLowerCase(),
            modelo: tMod.value.trim(),
            moeda: tMoeda.value,
            cambio_brl: parseNumInput(tCambio),
            unit_type: unitType,
            ...(unitType === "tokens"
              ? { tarifa_entrada: parseNumInput(tEntrada), tarifa_saida: parseNumInput(tSaida) }
              : { tarifa_unidade: parseNumInput(tUnidadeVal) }),
            confianca: tConfianca.value,
            nota: tNota.value.trim(),
          });
          tMod.value = "";
          tNota.value = "";
          await carregar();
          ctx.notificar("ok", "Nova tarifa vigente cadastrada e registrada na auditoria.");
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    },
      el("h3", { class: "card-title" }, "Cadastrar nova tarifa vigente"),
      el("div", { class: "form-grid-5 mt-sm" },
        el("div", { class: "field" }, el("label", { for: "tarifa-prov" }, "Provedor"), tProv),
        el("div", { class: "field" }, el("label", { for: "tarifa-mod" }, "Modelo"), tMod),
        el("div", { class: "field" }, el("label", { for: "tarifa-moeda" }, "Moeda"), tMoeda),
        el("div", { class: "field" }, el("label", { for: "tarifa-cambio" }, "Câmbio BRL"), tCambio),
        el("div", { class: "field" }, el("label", { for: "tarifa-unit-type" }, "Unidade"), tUnidadeTipo)
      ),
      el("div", { class: "form-grid-5 mt-sm" },
        el("div", { class: "field" }, el("label", { for: "tarifa-entrada" }, "Entrada (/1M)"), tEntrada),
        el("div", { class: "field" }, el("label", { for: "tarifa-saida" }, "Saída (/1M)"), tSaida),
        el("div", { class: "field" }, el("label", { for: "tarifa-unidade" }, "Unidade (chars/req)"), tUnidadeVal),
        el("div", { class: "field" }, el("label", { for: "tarifa-confianca" }, "Confiança"), tConfianca),
        el("div", { class: "field" }, el("label", { for: "tarifa-nota" }, "Nota"), tNota)
      ),
      el("div", { class: "form-actions" },
        el("span", { class: "text-muted" }, "Tarifas são versionadas por vigência (sem sobrescrever histórico)."),
        el("button", { type: "submit", class: "btn btn-primary", disabled: ehViewer }, "Cadastrar tarifa")
      )
    );

    wrap.appendChild(el("section", { class: "card" },
      el("div", { class: "card-header" },
        el("div", null,
          el("h2", { class: "card-title" }, "Tarifas e Vigência"),
          el("p", { class: "card-subtitle" }, "Tabela versionada por provedor/modelo utilizada pelo motor de custos.")
        ),
        el("span", { class: "badge badge-muted" }, `${(dados.tarifas || []).length} tarifas`)
      ),
      el("div", { class: "table-wrap" },
        el("table", { class: "data-table" },
          el("thead", null,
            el("tr", null,
              el("th", null, "Provedor / Modelo"),
              el("th", null, "Moeda / Câmbio"),
              el("th", null, "Unidade"),
              el("th", { class: "num" }, "Entrada / Saída / Unid."),
              el("th", null, "Confiança"),
              el("th", null, "Vigência"),
              el("th", null, "Nota")
            )
          ),
          el("tbody", null,
            (dados.tarifas || []).map((t) => {
              const precoTxt = t.unit_type === "tokens"
                ? `${t.tarifa_entrada ?? "—"} / ${t.tarifa_saida ?? "—"} (1M)`
                : `${t.tarifa_unidade ?? "—"} (${t.unit_type})`;
              return el("tr", null,
                el("td", null,
                  el("strong", null, rotuloProvedor(t.provedor)),
                  el("span", { class: "cell-sub mono" }, t.modelo)
                ),
                el("td", { class: "tabular" }, `${t.moeda} (×${t.cambio_brl})`),
                el("td", { class: "mono" }, t.unit_type),
                el("td", { class: "num mono" }, precoTxt),
                el("td", null,
                  el("span", {
                    class: t.confianca === "confirmed" ? "badge badge-ok" : "badge badge-warn",
                  }, t.confianca === "confirmed" ? "Confirmada" : "Estimada")
                ),
                el("td", { class: "tabular" },
                  `${fmtDataCurta(t.vigencia_inicio)} → ${t.vigencia_fim ? fmtDataCurta(t.vigencia_fim) : "Vigente"}`
                ),
                el("td", { class: "text-muted" }, t.nota || "—")
              );
            })
          )
        )
      ),
      formTarifa
    ));

    container.appendChild(wrap);
  }

  await carregar();
}
