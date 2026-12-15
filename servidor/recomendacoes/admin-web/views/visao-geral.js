// Aba 1 · Visao Geral (Telemetria dos 5 recursos + Card Farol "Escolheu e assistiu por 10 min").

import {
  apiAdmin,
  el,
  fmtDeltaPp,
  fmtDiaIso,
  fmtInt,
  fmtMoedaBrl,
  fmtMs,
  fmtPct,
  limparNo,
  ORDEM_RECURSOS,
  rotuloErro,
  rotuloProvedor,
  rotuloRecurso,
} from "../api.js";
import {
  criarGraficoSerieTemporal,
  criarGraficoVersoesFarol,
} from "../charts.js";

const PERIODOS = [
  { id: "hoje", rotulo: "Hoje" },
  { id: "7d", rotulo: "7 dias" },
  { id: "30d", rotulo: "30 dias" },
  { id: "mes", rotulo: "Mês" },
];

function renderCardFarol(farol) {
  const disponivel = farol?.status === "available";
  const card = el("section", {
    class: disponivel ? "card card-farol" : "card card-farol-unavail",
    dataset: { testid: "farol-10m-card", status: farol?.status || "unavailable" },
  });

  const badges = [
    el("span", {
      class: disponivel ? "badge badge-ok" : "badge badge-unavail",
      dataset: { testid: "farol-10m-status" },
    }, disponivel ? "Disponível" : "Indisponível"),
    el("span", {
      class: disponivel ? "badge badge-nuvio" : "badge badge-muted",
    }, disponivel
      ? "Coleta real: desligada (dados sintéticos)"
      : "Coleta real: desligada"),
  ];

  if (disponivel && farol?.comparacao) {
    const delta = farol.comparacao.delta_pp;
    badges.push(el("span", {
      class: delta >= 0 ? "badge badge-ok tabular" : "badge badge-warn tabular",
      dataset: { testid: "farol-10m-delta" },
    }, `${farol.comparacao.versao_atual} vs ${farol.comparacao.versao_base}: ${fmtDeltaPp(delta)}`));
  }

  const periodoTxt = farol?.periodo?.de && farol?.periodo?.ate
    ? `Período: ${fmtDiaIso(farol.periodo.de)} a ${fmtDiaIso(farol.periodo.ate)} · Ambiente ${farol.ambiente}`
    : `Ambiente ${farol?.ambiente || "—"}`;

  card.appendChild(el("div", { class: "card-header" },
    el("div", null,
      el("h2", { class: "card-title" }, "Farol · “Escolheu e assistiu por 10 min”"),
      el("p", { class: "card-subtitle" }, periodoTxt)
    ),
    el("div", { class: "badges-row" }, badges)
  ));

  if (disponivel) {
    const heroBox = el("div", { class: "farol-hero-box" },
      el("div", null,
        el("div", { class: "kpi-label" }, "Taxa consolidada do período"),
        el("div", { class: "farol-metric-row" },
          el("span", {
            class: "farol-pct tabular",
            dataset: { testid: "farol-10m-taxa" },
          }, fmtPct(farol.taxa_pct)),
          el("span", { class: "badge badge-info tabular" },
            `${fmtInt(farol.visitas_sucesso_10min)} / ${fmtInt(farol.visitas_elegiveis)} visitas elegíveis`
          )
        )
      ),
      el("div", { class: "table-wrap" },
        el("table", { class: "data-table" },
          el("thead", null,
            el("tr", null,
              el("th", null, "Versão"),
              el("th", { class: "num" }, "Elegíveis"),
              el("th", { class: "num" }, "≥ 10 min"),
              el("th", { class: "num" }, "Taxa"),
              el("th", { class: "num" }, "Delta")
            )
          ),
          el("tbody", null,
            (farol.por_versao || []).map((v, i) =>
              el("tr", null,
                el("td", { class: "mono" }, v.versao_recomendador),
                el("td", { class: "num" }, fmtInt(v.visitas_elegiveis)),
                el("td", { class: "num" }, fmtInt(v.visitas_sucesso_10min)),
                el("td", { class: "num" }, el("strong", null, fmtPct(v.taxa_pct))),
                el("td", { class: "num" }, i === 0 ? "Base" : fmtDeltaPp(v.delta_pp_vs_base))
              )
            )
          )
        )
      )
    );

    const chartBox = el("div", { class: "farol-hero-box" },
      el("div", { class: "kpi-label" }, "Comparação por versão do recomendador"),
      criarGraficoVersoesFarol(farol.por_versao || [])
    );

    card.appendChild(el("div", { class: "farol-grid" }, heroBox, chartBox));
  } else {
    const lacuna = farol?.lacuna || {
      resumo: "Ainda não existem agregados autorizados para este ambiente. A coleta automática permanece desativada na TV e em produção.",
      garantias: [
        "Nenhuma coleta automática foi ativada na TV nem em produção",
        "Nenhum algoritmo de recomendação foi alterado",
        "Nenhum user_id, perfil_id, titulo_id ou histórico individual é armazenado",
        "O painel nunca exibe 0% falso quando não há dados autorizados",
      ],
    };

    const heroUnavail = el("div", { class: "farol-hero-box" },
      el("div", null,
        el("div", { class: "kpi-label" }, "Taxa consolidada do período"),
        el("div", {
          class: "farol-unavail-headline",
          dataset: { testid: "farol-10m-taxa" },
        }, "Indisponível")
      ),
      el("div", { class: "kpi-meta" },
        el("span", null, "Visitas elegíveis: Indisponível"),
        el("span", null, "Assistiu ≥ 10 min: Indisponível")
      ),
      el("div", null,
        el("span", { class: "badge badge-unavail" }, "Sem 0% falso · aguarda agregados autorizados")
      )
    );

    const lacunaBox = el("div", {
      class: "lacuna-box",
      dataset: { testid: "farol-10m-lacuna" },
    },
      el("h3", { class: "lacuna-title" }, "Lacuna de dados autorizados"),
      el("p", { class: "lacuna-resumo" }, lacuna.resumo),
      el("ul", { class: "lacuna-list" },
        (lacuna.garantias || []).map((g) => el("li", null, g))
      )
    );

    card.appendChild(el("div", { class: "farol-grid" }, heroUnavail, lacunaBox));
  }

  card.appendChild(el("div", { class: "farol-rules" },
    el("span", null, "Regra: 1× por visita elegível na Home"),
    el("span", null, "Recomendação nova + ≥ 10 min reais assistidos"),
    el("span", null, "Exclui: autoplay, retomadas, pausa, buffering/espera e saltos/seek"),
    el("span", null, "Privacidade: apenas agregados por dia e versão, zero histórico individual")
  ));

  return card;
}

function renderKpis(kpis, bancoIndisponivel = false) {
  const k = kpis || {};
  const indisp = bancoIndisponivel || k.chamadas_totais === null || k.chamadas_totais === undefined;
  const semCobranca = indisp
    ? null
    : Math.max(0, (Number(k.chamadas_totais) || 0) - (Number(k.chamadas_pagas) || 0));

  const cardCustoValor = k.custo_conhecido_brl === null || k.custo_conhecido_brl === undefined
    ? el("span", { class: "kpi-value-unavail" }, "Indisponível")
    : el("span", { class: "kpi-value tabular" }, fmtMoedaBrl(k.custo_conhecido_brl));

  return el("section", { class: "kpi-grid", dataset: { testid: "visao-kpis" } },
    el("div", { class: "kpi-card" },
      el("div", { class: "kpi-label" }, "Chamadas totais"),
      indisp
        ? el("div", { class: "kpi-value-unavail" }, "Indisponível")
        : el("div", { class: "kpi-value tabular" }, fmtInt(k.chamadas_totais)),
      el("div", { class: "kpi-meta tabular" },
        el("span", null, `Pagas: ${fmtInt(k.chamadas_pagas)}`),
        el("span", null, `Sem cobrança: ${fmtInt(semCobranca)}`)
      )
    ),
    el("div", { class: "kpi-card" },
      el("div", { class: "kpi-label" }, "Taxa de sucesso"),
      indisp
        ? el("div", { class: "kpi-value-unavail" }, "Indisponível")
        : el("div", { class: "kpi-value tabular" }, fmtPct(k.taxa_sucesso_pct)),
      el("div", { class: "kpi-meta tabular" },
        el("span", null, `Sucessos: ${fmtInt(k.sucessos)}`)
      )
    ),
    el("div", { class: "kpi-card" },
      el("div", { class: "kpi-label" }, "Erros / Timeouts"),
      indisp
        ? el("div", { class: "kpi-value-unavail" }, "Indisponível")
        : el("div", { class: "kpi-value tabular" },
            `${fmtInt(k.erros)} / ${fmtInt(k.timeouts)}`
          ),
      el("div", { class: "kpi-meta tabular" },
        el("span", null, `Taxa erro: ${fmtPct(k.taxa_erro_pct)}`)
      )
    ),
    el("div", { class: "kpi-card" },
      el("div", { class: "kpi-label" }, "Latência p50 / p95"),
      indisp
        ? el("div", { class: "kpi-value-unavail", dataset: { testid: "kpi-latencia" } }, "Indisponível")
        : el("div", { class: "kpi-value tabular", dataset: { testid: "kpi-latencia" } },
            `${fmtMs(k.latencia_p50_ms)} / ${fmtMs(k.latencia_p95_ms)}`
          ),
      el("div", { class: "kpi-meta tabular" },
        el("span", null, `Média: ${fmtMs(k.latencia_media_ms)}`)
      )
    ),
    el("div", { class: "kpi-card" },
      el("div", { class: "kpi-label" }, "Cache / Fallback"),
      indisp
        ? el("div", { class: "kpi-value-unavail" }, "Indisponível")
        : el("div", { class: "kpi-value tabular" },
            `${fmtPct(k.taxa_cache_pct)} / ${fmtPct(k.taxa_fallback_pct)}`
          ),
      el("div", { class: "kpi-meta tabular" },
        el("span", null, `Cache hits: ${fmtInt(k.cache_hits)}`),
        el("span", null, `Fallbacks: ${fmtInt(k.fallbacks)}`)
      )
    ),
    el("div", { class: "kpi-card" },
      el("div", { class: "kpi-label" },
        "Tokens & Custo",
        !indisp && k.parcial ? el("span", { class: "badge badge-warn" }, "Parcial") : null
      ),
      cardCustoValor,
      el("div", { class: "kpi-meta tabular" },
        el("span", null, `Tokens: ${fmtInt(k.tokens_totais)}`),
        el("span", null, `Unid.: ${fmtInt(k.unidades_faturaveis)}`)
      )
    )
  );
}

function renderTabelaRecursos(recursos = [], bancoIndisponivel = false) {
  return el("section", { class: "card", dataset: { testid: "tabela-5-recursos" } },
    el("div", { class: "card-header" },
      el("div", null,
        el("h2", { class: "card-title" }, "Desempenho separado por recurso de IA (5 recursos)"),
        el("p", { class: "card-subtitle" }, "Busca do Farol, Assistente do Farol, Seleção de fontes, Escolha de legendas e Tradução.")
      ),
      el("span", { class: "badge badge-muted" }, `${recursos.length} recursos`)
    ),
    el("div", { class: "table-wrap" },
      el("table", { class: "data-table" },
        el("thead", null,
          el("tr", null,
            el("th", null, "Recurso"),
            el("th", { class: "num" }, "Chamadas (Pagas)"),
            el("th", { class: "num" }, "Sucesso"),
            el("th", { class: "num" }, "Erros / Timeout"),
            el("th", { class: "num" }, "Latência p50 / p95"),
            el("th", { class: "num" }, "Cache"),
            el("th", { class: "num" }, "Fallback"),
            el("th", { class: "num" }, "Tokens (In / Out)"),
            el("th", { class: "num" }, "Custo conhecido")
          )
        ),
        el("tbody", null,
          recursos.map((r) => {
            const indispLinha = bancoIndisponivel || r.chamadas_totais === null || r.chamadas_totais === undefined;
            const semChamadas = !indispLinha && (Number(r.chamadas_totais) || 0) === 0;
            const custoIndisp = indispLinha || r.custo_conhecido_brl === null || r.custo_conhecido_brl === undefined;
            return el("tr", { dataset: { recursoRow: r.recurso } },
              el("td", null,
                el("strong", null, rotuloRecurso(r.recurso)),
                el("span", { class: "cell-sub mono" }, r.recurso)
              ),
              el("td", { class: "num" },
                indispLinha ? "Indisponível" : `${fmtInt(r.chamadas_totais)} (${fmtInt(r.chamadas_pagas)})`
              ),
              el("td", { class: "num" }, indispLinha ? "Indisponível" : (semChamadas ? "—" : fmtPct(r.taxa_sucesso_pct))),
              el("td", { class: "num" }, indispLinha ? "Indisponível" : `${fmtInt(r.erros)} / ${fmtInt(r.timeouts)}`),
              el("td", { class: "num" }, indispLinha ? "Indisponível" : (semChamadas ? "—" : `${fmtMs(r.latencia_p50_ms)} / ${fmtMs(r.latencia_p95_ms)}`)),
              el("td", { class: "num" },
                indispLinha
                  ? "Indisponível"
                  : semChamadas
                    ? "—"
                    : r.cache_hits > 0
                      ? el("span", { class: "badge badge-info tabular" }, `${fmtPct(r.taxa_cache_pct)} (${fmtInt(r.cache_hits)})`)
                      : fmtPct(r.taxa_cache_pct)
              ),
              el("td", { class: "num" },
                indispLinha
                  ? "Indisponível"
                  : semChamadas
                    ? "—"
                    : r.fallbacks > 0
                      ? el("span", { class: "badge badge-warn tabular" }, `${fmtPct(r.taxa_fallback_pct)} (${fmtInt(r.fallbacks)})`)
                      : fmtPct(r.taxa_fallback_pct)
              ),
              el("td", { class: "num" }, indispLinha ? "Indisponível" : `${fmtInt(r.tokens_entrada)} / ${fmtInt(r.tokens_saida)}`),
              el("td", { class: "num" },
                indispLinha
                  ? el("span", { class: "badge badge-unavail" }, "Indisponível")
                  : semChamadas
                    ? el("span", { class: "text-muted" }, "—")
                    : custoIndisp
                      ? el("span", { class: "badge badge-unavail" }, "Indisponível")
                      : el("span", null,
                          fmtMoedaBrl(r.custo_conhecido_brl),
                          r.parcial ? el("span", { class: "cell-sub text-warn" }, `+ ${fmtInt(r.eventos_indisponiveis)} indisp.`) : null
                        )
              )
            );
          })
        )
      )
    )
  );
}

function renderSecaoInferior(visao) {
  const cardSerie = el("section", { class: "card" },
    el("div", { class: "card-header" },
      el("div", null,
        el("h2", { class: "card-title" }, "Série temporal de chamadas & latência p50/p95"),
        el("p", { class: "card-subtitle" }, "Distribuição cronológica de sucessos, cache hits ($0), erros e percentis de latência.")
      )
    ),
    criarGraficoSerieTemporal(visao.serie || [])
  );

  const erros = visao.erros || [];
  const provedores = visao.provedores || [];

  const cardBreakdowns = el("section", { class: "card" },
    el("div", { class: "card-header" },
      el("div", null,
        el("h2", { class: "card-title" }, "Provedores, modelos & erros sanitizados"),
        el("p", { class: "card-subtitle" }, "Apenas códigos fechados de erro — zero conteúdo de usuário ou URLs.")
      )
    ),
    provedores.length === 0
      ? el("div", { class: "chart-empty" }, "Sem chamadas registradas para os filtros atuais.")
      : el("div", { class: "table-wrap" },
          el("table", { class: "data-table" },
            el("thead", null,
              el("tr", null,
                el("th", null, "Provedor / Modelo"),
                el("th", { class: "num" }, "Chamadas"),
                el("th", { class: "num" }, "p50 / p95"),
                el("th", { class: "num" }, "Custo")
              )
            ),
            el("tbody", null,
              provedores.map((p) => el("tr", null,
                el("td", null,
                  el("strong", null, rotuloProvedor(p.provedor)),
                  el("span", { class: "cell-sub mono" }, p.modelo)
                ),
                el("td", { class: "num" }, fmtInt(p.chamadas_totais)),
                el("td", { class: "num" }, `${fmtMs(p.latencia_p50_ms)} / ${fmtMs(p.latencia_p95_ms)}`),
                el("td", { class: "num" },
                  p.custo_conhecido_brl === null
                    ? el("span", { class: "badge badge-unavail" }, "Indisponível")
                    : fmtMoedaBrl(p.custo_conhecido_brl)
                )
              ))
            )
          )
        ),
    el("div", { class: "mt-md" },
      el("div", { class: "kpi-label" }, "Códigos de erro no período"),
      erros.length === 0
        ? el("p", { class: "card-subtitle mt-sm" }, "Nenhum erro ou timeout registrado no período selecionado.")
        : el("div", { class: "errors-list" },
            erros.map((e) => el("span", { class: "error-chip tabular" },
              el("strong", { class: "mono" }, e.erro_codigo),
              el("span", null, rotuloErro(e.erro_codigo)),
              el("span", { class: "badge badge-danger" }, fmtInt(e.quantidade))
            ))
          )
    )
  );

  return el("div", { class: "grid-2" }, cardSerie, cardBreakdowns);
}

export async function montarVisaoGeral(container, ctx) {
  const filtros = ctx.filtrosVisao || {
    periodo: "7d",
    recurso: "",
    provedor: "",
    modelo: "",
  };
  ctx.filtrosVisao = filtros;

  let visao = null;
  let farol = null;

  async function carregar() {
    const [resVisao, resFarol] = await Promise.all([
      apiAdmin.obterVisaoGeral({
        ambiente: ctx.ambiente,
        periodo: filtros.periodo,
        recurso: filtros.recurso,
        provedor: filtros.provedor,
        modelo: filtros.modelo,
      }),
      apiAdmin.obterMetricasFarol({
        ambiente: ctx.ambiente,
        periodo: filtros.periodo,
      }),
    ]);
    visao = resVisao;
    farol = resFarol;
    renderizar();
  }

  function renderizar() {
    limparNo(container);
    const wrap = el("div", { class: "section-gap" });

    // Barra de filtros
    const periodBtns = PERIODOS.map((p) =>
      el("button", {
        type: "button",
        class: `period-btn${filtros.periodo === p.id ? " active" : ""}`,
        dataset: { periodo: p.id },
        onClick: async () => {
          filtros.periodo = p.id;
          try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
        },
      }, p.rotulo)
    );

    const selRecurso = el("select", {
      class: "select",
      id: "filtro-recurso",
      onChange: async (e) => {
        filtros.recurso = e.target.value;
        try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
      },
    },
      el("option", { value: "", selected: !filtros.recurso }, "Todos os 5 recursos"),
      ORDEM_RECURSOS.map((r) => el("option", { value: r, selected: filtros.recurso === r }, rotuloRecurso(r)))
    );

    const provs = visao?.filtros_disponiveis?.provedores || [];
    const selProvedor = el("select", {
      class: "select",
      id: "filtro-provedor",
      onChange: async (e) => {
        filtros.provedor = e.target.value;
        try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
      },
    },
      el("option", { value: "", selected: !filtros.provedor }, "Todos os provedores"),
      provs.map((p) => el("option", { value: p, selected: filtros.provedor === p }, rotuloProvedor(p)))
    );

    const mods = visao?.filtros_disponiveis?.modelos || [];
    const selModelo = el("select", {
      class: "select",
      id: "filtro-modelo",
      onChange: async (e) => {
        filtros.modelo = e.target.value;
        try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
      },
    },
      el("option", { value: "", selected: !filtros.modelo }, "Todos os modelos"),
      mods.map((m) => el("option", { value: m, selected: filtros.modelo === m }, m))
    );

    const filterBar = el("div", { class: "filter-bar" },
      el("div", { class: "field" },
        el("label", null, "Período"),
        el("div", { class: "period-group" }, periodBtns)
      ),
      el("div", { class: "field" },
        el("label", { for: "filtro-recurso" }, "Recurso"),
        selRecurso
      ),
      el("div", { class: "field" },
        el("label", { for: "filtro-provedor" }, "Provedor"),
        selProvedor
      ),
      el("div", { class: "field field-grow" },
        el("label", { for: "filtro-modelo" }, "Modelo"),
        selModelo
      ),
      el("button", {
        type: "button",
        class: "btn",
        onClick: async () => {
          try {
            await carregar();
            ctx.notificar("ok", `Visão Geral atualizada (${ctx.ambiente}).`);
          } catch (err) {
            ctx.notificar("danger", err.message);
          }
        },
      }, "Atualizar")
    );

    const bancoIndisp = Boolean(visao?.banco_indisponivel);
    wrap.appendChild(filterBar);
    if (bancoIndisp) {
      wrap.appendChild(el("div", { class: "banner banner-warn", dataset: { testid: "banner-visao-indisponivel" } },
        visao.mensagem || "Banco de dados (D1) indisponível; métricas de telemetria exibidas como Indisponível."
      ));
    }
    wrap.appendChild(renderCardFarol(farol));
    wrap.appendChild(renderKpis(visao.kpis, bancoIndisp));
    wrap.appendChild(renderTabelaRecursos(visao.recursos || [], bancoIndisp));
    wrap.appendChild(renderSecaoInferior(visao));

    container.appendChild(wrap);
  }

  await carregar();
}
