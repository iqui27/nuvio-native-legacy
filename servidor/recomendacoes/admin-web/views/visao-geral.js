// Aba 1 · Visao Geral (telemetria dos 5 recursos + Farol "Escolheu e assistiu por 10 min").

import {
  apiAdmin,
  cabecalhoPagina,
  cabecalhoPainel,
  ehIndisponivel,
  el,
  fmtDeltaPp,
  fmtDiaIso,
  fmtInt,
  fmtMoedaBrlCompacta,
  fmtMs,
  fmtPct,
  fmtPctCompacto,
  icone,
  limparNo,
  ORDEM_RECURSOS,
  plural,
  rotuloErro,
  rotuloProvedor,
  rotuloRecurso,
  statusPonto,
  svgEl,
} from "../api.js";
import {
  criarGraficoSerieTemporal,
  criarTrilhoVersao,
  legendaSerieTemporal,
} from "../charts.js";

const PERIODOS = [
  { id: "hoje", rotulo: "Hoje" },
  { id: "7d", rotulo: "7 dias" },
  { id: "30d", rotulo: "30 dias" },
  { id: "mes", rotulo: "Mês" },
];

const ROTULO_AMBIENTE_CURTO = { dev: "Dev", staging: "Staging", prod: "Prod" };

function valorMetrica(texto, attrs = {}) {
  return el("div", { class: "metric-value", ...attrs }, texto);
}

function valorIndisponivel(attrs = {}) {
  return el("div", { class: "metric-value is-unavail", ...attrs }, "Indisponível");
}

function metrica(rotulo, valor, rodape, extraRotulo = null, attrs = {}) {
  return el("div", { class: "metric", ...attrs },
    el("div", { class: "metric-label" }, el("span", null, rotulo), extraRotulo),
    valor,
    el("div", { class: "metric-foot" }, rodape)
  );
}

function renderKpis(kpis, bancoIndisponivel) {
  const k = kpis || {};
  const indisp = bancoIndisponivel || ehIndisponivel(k.chamadas_totais);
  const semCobranca = indisp
    ? null
    : Math.max(0, (Number(k.chamadas_totais) || 0) - (Number(k.chamadas_pagas) || 0));
  const custoIndisp = indisp || ehIndisponivel(k.custo_conhecido_brl);

  const latValor = indisp || ehIndisponivel(k.latencia_p50_ms)
    ? valorIndisponivel({ dataset: { testid: "kpi-latencia" } })
    : valorMetrica([
        `${fmtInt(k.latencia_p50_ms)} / ${fmtInt(k.latencia_p95_ms)}`,
        el("span", { class: "unit" }, "ms"),
      ], { dataset: { testid: "kpi-latencia" } });

  return el("section", { class: "metric-strip", dataset: { testid: "visao-kpis" } },
    metrica("Chamadas",
      indisp ? valorIndisponivel() : valorMetrica(fmtInt(k.chamadas_totais)),
      indisp ? "Telemetria indisponível" : `${plural(k.chamadas_pagas, "paga", "pagas")} · ${fmtInt(semCobranca)} sem cobrança`
    ),
    metrica("Taxa de sucesso",
      indisp || ehIndisponivel(k.taxa_sucesso_pct) ? valorIndisponivel() : valorMetrica(fmtPctCompacto(k.taxa_sucesso_pct)),
      indisp ? "—" : `${plural(k.erros, "erro", "erros")} · ${plural(k.timeouts, "timeout", "timeouts")}`
    ),
    metrica("Latência p50 / p95",
      latValor,
      indisp ? "—" : `Média ${fmtMs(k.latencia_media_ms)}`
    ),
    metrica("Cache · Fallback",
      indisp || ehIndisponivel(k.taxa_cache_pct)
        ? valorIndisponivel()
        : valorMetrica(`${fmtPctCompacto(k.taxa_cache_pct)} · ${fmtPctCompacto(k.taxa_fallback_pct)}`),
      indisp ? "—" : `${plural(k.cache_hits, "hit", "hits")} · ${plural(k.fallbacks, "fallback", "fallbacks")}`
    ),
    metrica("Custo conhecido",
      custoIndisp ? valorIndisponivel({ dataset: { testid: "kpi-custo" } }) : valorMetrica(fmtMoedaBrlCompacta(k.custo_conhecido_brl), { dataset: { testid: "kpi-custo" } }),
      indisp
        ? "—"
        : k.parcial
          ? `${plural(k.eventos_indisponiveis, "evento", "eventos")} sem tarifa`
          : `${fmtInt(k.tokens_totais)} tokens`,
      !indisp && k.parcial ? statusPonto("warn", "Parcial", { class: "status-sm" }) : null
    )
  );
}

function iconeCheck() {
  return svgEl("svg", {
    width: 12, height: 12, viewBox: "0 0 24 24", fill: "none", stroke: "currentColor",
    "stroke-width": "2.2", "stroke-linecap": "round", "stroke-linejoin": "round", "aria-hidden": "true",
  }, svgEl("path", { d: "M5 12.5l4.5 4.5L19 7.5" }));
}

function renderCardFarol(farol) {
  const disponivel = farol?.status === "available";
  const periodoTxt = farol?.periodo?.de && farol?.periodo?.ate
    ? `${fmtDiaIso(farol.periodo.de)} – ${fmtDiaIso(farol.periodo.ate)}`
    : "Período indisponível";

  const card = el("section", {
    class: "panel",
    dataset: { testid: "farol-10m-card", status: farol?.status || "unavailable" },
  },
    cabecalhoPainel({
      titulo: "Farol · “Escolheu e assistiu por 10 min”",
      subtitulo: "Métrica de recomendação da Home, agregada por dia e versão",
      direita: el("span", { class: "panel-meta tabular" }, periodoTxt),
    })
  );

  const origemSintetica = farol?.origem_dados === "sintetico";
  const coletaTexto = farol?.coleta_ativa
    ? "Coleta real ativa"
    : origemSintetica ? "Coleta real desligada · dados sintéticos" : "Coleta real desligada";

  if (disponivel) {
    const main = el("div", { class: "farol-main" },
      el("div", { class: "farol-label" }, "Taxa do período"),
      el("div", { class: "farol-big", dataset: { testid: "farol-10m-taxa" } }, fmtPct(farol.taxa_pct)),
      el("div", { class: "farol-volume" },
        el("b", null, fmtInt(farol.visitas_sucesso_10min)),
        ` de ${fmtInt(farol.visitas_elegiveis)} visitas elegíveis`
      ),
      el("div", { class: "farol-meta" },
        statusPonto(farol?.coleta_ativa ? "ok" : "muted", coletaTexto, { dataset: { testid: "farol-10m-status" } })
      )
    );

    const versoes = farol.por_versao || [];
    const atualId = farol?.comparacao?.versao_atual;
    const side = el("div", { class: "farol-side" },
      el("div", { class: "farol-label" }, "Comparação por versão do recomendador"),
      el("div", { class: "versions" },
        versoes.map((v, i) => {
          const ehAtual = atualId ? v.versao_recomendador === atualId : i === versoes.length - 1;
          return el("div", { class: "version-row" },
            el("span", { class: `version-name${ehAtual ? " current" : ""}` }, v.versao_recomendador),
            criarTrilhoVersao(v.taxa_pct, ehAtual),
            el("span", { class: "version-pct" }, fmtPct(v.taxa_pct)),
            el("span", { class: "version-sub" },
              `${fmtInt(v.visitas_sucesso_10min)} de ${fmtInt(v.visitas_elegiveis)} visitas`
            )
          );
        })
      ),
      farol.comparacao
        ? el("div", { class: "delta-line", dataset: { testid: "farol-10m-delta" } },
            el("span", null, `${farol.comparacao.versao_atual} em relação a ${farol.comparacao.versao_base}`),
            el("span", {
              class: `delta-value ${Number(farol.comparacao.delta_pp) >= 0 ? "t-ok" : "t-danger"}`,
            }, fmtDeltaPp(farol.comparacao.delta_pp))
          )
        : null
    );
    card.appendChild(el("div", { class: "farol-grid" }, main, side));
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

    const main = el("div", { class: "farol-main" },
      el("div", { class: "farol-label" }, "Taxa do período"),
      el("div", { class: "farol-big is-unavail", dataset: { testid: "farol-10m-taxa" } }, "Indisponível"),
      el("div", { class: "farol-volume" }, "Visitas elegíveis: Indisponível"),
      el("div", { class: "farol-volume" }, "Assistiu ≥ 10 min: Indisponível"),
      el("div", { class: "farol-meta" },
        statusPonto("warn", "Aguardando agregados autorizados", { dataset: { testid: "farol-10m-status" } }),
        statusPonto("muted", coletaTexto)
      )
    );

    const side = el("div", { class: "farol-side" },
      el("div", { class: "gap-note", dataset: { testid: "farol-10m-lacuna" } },
        el("h3", { class: "gap-title" }, "Por que está indisponível"),
        el("p", { class: "gap-text" }, String(lacuna.resumo || "").replace(/>=/g, "≥")),
        el("ul", { class: "gap-list" },
          (lacuna.garantias || []).map((g) => el("li", null, iconeCheck(), el("span", null, String(g).replace(/>=/g, "≥"))))
        )
      )
    );
    card.appendChild(el("div", { class: "farol-grid" }, main, side));
  }

  card.appendChild(el("div", { class: "panel-foot" },
    "1× por visita elegível · recomendação nova na Home · ≥ 10 min reais sem autoplay, retomadas, pausa, buffering ou saltos · zero histórico individual"
  ));

  return card;
}

function celulaNum(conteudo, extraClasse = "") {
  return el("td", { class: `num${extraClasse ? ` ${extraClasse}` : ""}` }, conteudo);
}

function textoIndisp() {
  return el("span", { class: "cell-unavail" }, "Indisponível");
}

function renderTabelaRecursos(recursos = [], bancoIndisponivel = false) {
  return el("section", { class: "panel", dataset: { testid: "tabela-5-recursos" } },
    cabecalhoPainel({
      titulo: "Recursos de IA",
      subtitulo: "Desempenho separado dos 5 recursos no período",
      direita: el("span", { class: "panel-meta" }, `${recursos.length} recursos`),
    }),
    el("div", { class: "table-wrap" },
      el("table", { class: "table" },
        el("thead", null,
          el("tr", null,
            el("th", null, "Recurso"),
            el("th", { class: "num" }, "Chamadas"),
            el("th", { class: "num" }, "Sucesso"),
            el("th", { class: "num" }, "Erros · Timeouts"),
            el("th", { class: "num" }, "p50 / p95"),
            el("th", { class: "num" }, "Cache"),
            el("th", { class: "num" }, "Fallback"),
            el("th", { class: "num" }, "Tokens in / out"),
            el("th", { class: "num" }, "Custo")
          )
        ),
        el("tbody", null,
          recursos.map((r) => {
            const indisp = bancoIndisponivel || ehIndisponivel(r.chamadas_totais);
            const vazio = !indisp && (Number(r.chamadas_totais) || 0) === 0;
            const traco = () => el("span", { class: "cell-dim" }, "—");
            const val = (fn) => (indisp ? textoIndisp() : vazio ? traco() : fn());
            return el("tr", { dataset: { recursoRow: r.recurso } },
              el("td", null,
                el("span", { class: "cell-main" }, rotuloRecurso(r.recurso)),
                el("span", { class: "cell-sub mono" }, r.recurso)
              ),
              celulaNum(indisp ? textoIndisp() : [
                fmtInt(r.chamadas_totais),
                el("span", { class: "cell-sub" }, plural(r.chamadas_pagas, "paga", "pagas")),
              ]),
              celulaNum(val(() => fmtPctCompacto(r.taxa_sucesso_pct))),
              celulaNum(val(() => `${fmtInt(r.erros)} · ${fmtInt(r.timeouts)}`)),
              celulaNum(val(() => `${fmtInt(r.latencia_p50_ms)} / ${fmtInt(r.latencia_p95_ms)} ms`)),
              celulaNum(val(() => fmtPctCompacto(r.taxa_cache_pct))),
              celulaNum(val(() => fmtPctCompacto(r.taxa_fallback_pct))),
              celulaNum(val(() => `${fmtInt(r.tokens_entrada)} / ${fmtInt(r.tokens_saida)}`)),
              celulaNum(val(() => (ehIndisponivel(r.custo_conhecido_brl)
                ? el("span", { class: "cell-unavail" }, el("span", { class: "dot dot-warn" }), "Indisponível")
                : [
                    fmtMoedaBrlCompacta(r.custo_conhecido_brl),
                    r.parcial ? el("span", { class: "cell-sub t-warn" }, `+ ${fmtInt(r.eventos_indisponiveis)} sem tarifa`) : null,
                  ])))
            );
          })
        )
      )
    )
  );
}

function renderSecaoInferior(visao) {
  const erros = visao.erros || [];
  const provedores = visao.provedores || [];

  const cardSerie = el("section", { class: "panel" },
    cabecalhoPainel({
      titulo: "Chamadas e latência",
      subtitulo: "Volume por período com percentis p50 e p95",
      direita: legendaSerieTemporal(),
    }),
    el("div", { class: "panel-body" }, criarGraficoSerieTemporal(visao.serie || []))
  );

  const cardProv = el("section", { class: "panel" },
    cabecalhoPainel({
      titulo: "Provedores e modelos",
      subtitulo: "Erros apenas por código fechado — sem conteúdo de usuário",
    }),
    provedores.length === 0
      ? el("div", { class: "chart-empty" }, "Sem chamadas registradas para os filtros atuais.")
      : el("div", { class: "table-wrap" },
          el("table", { class: "table table-compact" },
            el("thead", null,
              el("tr", null,
                el("th", null, "Provedor"),
                el("th", { class: "num" }, "Chamadas"),
                el("th", { class: "num" }, "p50 / p95"),
                el("th", { class: "num" }, "Custo")
              )
            ),
            el("tbody", null,
              provedores.map((p) => el("tr", null,
                el("td", null,
                  el("span", { class: "cell-main" }, rotuloProvedor(p.provedor)),
                  el("span", { class: "cell-sub mono" }, p.modelo)
                ),
                celulaNum(fmtInt(p.chamadas_totais)),
                celulaNum(`${fmtInt(p.latencia_p50_ms)} / ${fmtInt(p.latencia_p95_ms)} ms`),
                celulaNum(ehIndisponivel(p.custo_conhecido_brl)
                  ? el("span", { class: "cell-unavail" }, el("span", { class: "dot dot-warn" }), "Indisponível")
                  : fmtMoedaBrlCompacta(p.custo_conhecido_brl))
              ))
            )
          )
        ),
    el("div", { class: "panel-foot" },
      erros.length === 0
        ? statusPonto("ok", "Nenhum erro ou timeout no período", { class: "status-sm" })
        : el("div", { class: "change" },
            erros.map((e) => el("span", { class: "change-item" },
              el("span", { class: "dot dot-danger" }),
              el("span", null, rotuloErro(e.erro_codigo)),
              el("span", { class: "change-new" }, fmtInt(e.quantidade))
            ))
          )
    )
  );

  return el("div", { class: "grid-2-wide" }, cardSerie, cardProv);
}

export async function montarVisaoGeral(container, ctx) {
  const filtros = ctx.filtrosVisao || { periodo: "7d", recurso: "", provedor: "", modelo: "" };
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
      apiAdmin.obterMetricasFarol({ ambiente: ctx.ambiente, periodo: filtros.periodo }),
    ]);
    visao = resVisao;
    farol = resFarol;
    renderizar();
  }

  const recarregar = async () => {
    try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
  };

  function renderizar() {
    limparNo(container);

    const periodo = el("div", { class: "segmented", role: "group", "aria-label": "Período" },
      PERIODOS.map((p) => el("button", {
        type: "button",
        class: filtros.periodo === p.id ? "active" : "",
        dataset: { periodo: p.id },
        onClick: async () => {
          if (filtros.periodo === p.id) return;
          filtros.periodo = p.id;
          await recarregar();
        },
      }, p.rotulo))
    );

    const selRecurso = el("select", {
      class: "select select-compact",
      id: "filtro-recurso",
      "aria-label": "Recurso",
      onChange: async (e) => { filtros.recurso = e.target.value; await recarregar(); },
    },
      el("option", { value: "", selected: !filtros.recurso }, "Todos os recursos"),
      ORDEM_RECURSOS.map((r) => el("option", { value: r, selected: filtros.recurso === r }, rotuloRecurso(r)))
    );

    const provs = visao?.filtros_disponiveis?.provedores || [];
    const selProvedor = el("select", {
      class: "select select-compact",
      id: "filtro-provedor",
      "aria-label": "Provedor",
      onChange: async (e) => { filtros.provedor = e.target.value; await recarregar(); },
    },
      el("option", { value: "", selected: !filtros.provedor }, "Todos os provedores"),
      provs.map((p) => el("option", { value: p, selected: filtros.provedor === p }, rotuloProvedor(p)))
    );

    const mods = visao?.filtros_disponiveis?.modelos || [];
    const selModelo = el("select", {
      class: "select select-compact",
      id: "filtro-modelo",
      "aria-label": "Modelo",
      onChange: async (e) => { filtros.modelo = e.target.value; await recarregar(); },
    },
      el("option", { value: "", selected: !filtros.modelo }, "Todos os modelos"),
      mods.map((m) => el("option", { value: m, selected: filtros.modelo === m }, m))
    );

    const btnAtualizar = el("button", {
      type: "button",
      class: "btn btn-icon",
      title: "Atualizar",
      "aria-label": "Atualizar",
      onClick: async () => {
        try {
          await carregar();
          ctx.notificar("ok", "Visão geral atualizada.");
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    }, icone("atualizar", 15));

    const bancoIndisp = Boolean(visao?.banco_indisponivel);
    container.appendChild(cabecalhoPagina({
      titulo: "Visão Geral",
      subtitulo: `Telemetria dos recursos de IA · ${ROTULO_AMBIENTE_CURTO[ctx.ambiente] || ctx.ambiente}`,
      acoes: [periodo, selRecurso, selProvedor, selModelo, btnAtualizar],
    }));

    if (bancoIndisp) {
      container.appendChild(el("div", { class: "notice", dataset: { testid: "banner-visao-indisponivel" } },
        visao.mensagem || "Banco de dados (D1) indisponível; métricas exibidas como Indisponível."
      ));
    }
    container.appendChild(renderKpis(visao.kpis, bancoIndisp));
    container.appendChild(renderCardFarol(farol));
    container.appendChild(renderTabelaRecursos(visao.recursos || [], bancoIndisp));
    container.appendChild(renderSecaoInferior(visao));
  }

  await carregar();
}
