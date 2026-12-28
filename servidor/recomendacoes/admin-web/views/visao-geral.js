// Aba 1 · Visao Geral (telemetria dos 5 recursos + Farol "Escolheu e assistiu por 10 min").

import {
  apiAdmin,
  avisoIndisponivel,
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
  redesenharComFoco,
  rotuloErro,
  rotuloProvedor,
  rotuloRecurso,
  statusPonto,
  svgEl,
  tabelaAdaptavel,
} from "../api.js";
import {
  criarGraficoSerieTemporal,
  criarTrilhoVersao,
  legendaSerieTemporal,
} from "../charts.js";
import { levantarPrecisa, mostrarBloco, renderPrecisa } from "./precisa.js";

const PERIODOS = [
  { id: "hoje", rotulo: "Hoje" },
  { id: "7d", rotulo: "7 dias" },
  { id: "30d", rotulo: "30 dias" },
  { id: "mes", rotulo: "Mês" },
];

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

  const semLatencia = indisp || ehIndisponivel(k.latencia_p50_ms);
  const ds = { dataset: { testid: "kpi-latencia" } };

  return el("section", { class: "metric-strip", dataset: { testid: "visao-kpis" } },
    metrica("Chamadas",
      indisp ? valorIndisponivel() : valorMetrica(fmtInt(k.chamadas_totais)),
      indisp ? "—" : `${plural(k.chamadas_pagas, "paga", "pagas")}, ${fmtInt(semCobranca)} sem cobrança`
    ),
    metrica("Taxa de sucesso",
      indisp || ehIndisponivel(k.taxa_sucesso_pct) ? valorIndisponivel() : valorMetrica(fmtPctCompacto(k.taxa_sucesso_pct)),
      indisp ? "—" : Number(k.erros) === 0
        ? "Nenhuma falha"
        : `${plural(k.erros, "falha", "falhas")}, ${fmtInt(k.timeouts)} por tempo esgotado`
    ),
    metrica("Tempo de resposta",
      semLatencia ? valorIndisponivel(ds) : valorMetrica([fmtInt(k.latencia_p50_ms), el("span", { class: "unit" }, "ms")], ds),
      semLatencia ? "—" : `95% em até ${fmtMs(k.latencia_p95_ms)}`
    ),
    metrica("Respostas do cache",
      indisp || ehIndisponivel(k.taxa_cache_pct)
        ? valorIndisponivel()
        : valorMetrica(fmtPctCompacto(k.taxa_cache_pct)),
      indisp ? "—" : `${fmtInt(k.cache_hits)} do cache, ${fmtInt(k.fallbacks)} pela reserva`
    ),
    metrica("Custo conhecido",
      custoIndisp ? valorIndisponivel({ dataset: { testid: "kpi-custo" } }) : valorMetrica(fmtMoedaBrlCompacta(k.custo_conhecido_brl), { dataset: { testid: "kpi-custo" } }),
      indisp
        ? "—"
        : k.parcial
          ? `${plural(k.eventos_indisponiveis, "chamada", "chamadas")} sem custo apurado`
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
    ? `${fmtDiaIso(farol.periodo.de)} a ${fmtDiaIso(farol.periodo.ate)}`
    : "Período indisponível";

  const card = el("section", {
    class: "panel",
    dataset: { testid: "farol-10m-card", status: farol?.status || "unavailable" },
  },
    cabecalhoPainel({
      titulo: "Farol: escolheu e assistiu por 10 minutos",
      subtitulo: "Quantas recomendações da Home viraram sessão de verdade",
      direita: el("span", { class: "panel-meta tabular" }, periodoTxt),
    })
  );

  const origemSintetica = farol?.origem_dados === "sintetico";
  const coletaTexto = farol?.coleta_ativa
    ? "Coleta real ativa"
    : origemSintetica ? "Coleta real desligada, dados de exemplo" : "Coleta real desligada";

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
      el("div", { class: "farol-label" }, "Por versão do Farol"),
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
    const semBanco = Boolean(farol?.banco_indisponivel);
    const garantias = [
      "A TV não coleta isto sozinha.",
      "O algoritmo de recomendação não mudou.",
      "Nenhuma pessoa, perfil, título ou histórico fica guardado.",
      "O painel mostra “Indisponível” em vez de um 0% falso.",
    ];

    const main = el("div", { class: "farol-main" },
      el("div", { class: "farol-label" }, "Taxa do período"),
      el("div", { class: "farol-big is-unavail", dataset: { testid: "farol-10m-taxa" } }, "Indisponível"),
      el("div", { class: "farol-meta" },
        statusPonto("warn", semBanco ? "Banco de dados fora do ar" : "Sem dados autorizados neste ambiente", { dataset: { testid: "farol-10m-status" } }),
        semBanco ? null : statusPonto("muted", coletaTexto)
      )
    );

    const side = el("div", { class: "farol-side", dataset: { testid: "farol-10m-lacuna" } },
      el("h3", { class: "gap-title" }, "Por que não há número"),
      el("p", { class: "gap-text" }, semBanco
        ? "O banco de dados não respondeu. Tente de novo em instantes."
        : "A coleta automática está desligada na TV e em produção. O número aparece quando houver dados autorizados."),
      semBanco ? null : el("ul", { class: "gap-list" },
        garantias.map((g) => el("li", null, iconeCheck(), el("span", null, g)))
      )
    );
    card.appendChild(el("div", { class: "farol-grid" }, main, side));
  }

  card.appendChild(el("div", { class: "panel-foot" },
    "Conta uma vez por visita, só recomendação nova na Home, com 10 minutos realmente assistidos. Reprodução automática, retomada, pausa, espera e salto não contam."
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
      subtitulo: "Desempenho de cada um no período",
    }),
    tabelaAdaptavel(
      el("table", { class: "table" },
        el("thead", null,
          el("tr", null,
            el("th", null, "Recurso"),
            el("th", { class: "num" }, "Chamadas"),
            el("th", { class: "num" }, "Sucesso"),
            el("th", { class: "num" }, "Falhas"),
            el("th", { class: "num" }, "Resposta (95%)"),
            el("th", { class: "num" }, "Cache"),
            el("th", { class: "num" }, "Reserva"),
            el("th", { class: "num" }, "Tokens entrada / saída"),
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
                el("span", { class: "cell-main" }, rotuloRecurso(r.recurso))
              ),
              celulaNum(indisp ? textoIndisp() : [
                fmtInt(r.chamadas_totais),
                el("span", { class: "cell-sub" }, plural(r.chamadas_pagas, "paga", "pagas")),
              ]),
              celulaNum(val(() => fmtPctCompacto(r.taxa_sucesso_pct))),
              celulaNum(val(() => [
                fmtInt(r.erros),
                Number(r.timeouts) > 0 ? el("span", { class: "cell-sub" }, `${fmtInt(r.timeouts)} por tempo`) : null,
              ])),
              celulaNum(val(() => [fmtMs(r.latencia_p50_ms), el("span", { class: "cell-sub" }, `até ${fmtMs(r.latencia_p95_ms)}`)])),
              celulaNum(val(() => fmtPctCompacto(r.taxa_cache_pct))),
              celulaNum(val(() => fmtPctCompacto(r.taxa_fallback_pct))),
              celulaNum(val(() => `${fmtInt(r.tokens_entrada)} / ${fmtInt(r.tokens_saida)}`)),
              celulaNum(val(() => (ehIndisponivel(r.custo_conhecido_brl)
                ? el("span", { class: "cell-unavail" }, el("span", { class: "dot dot-warn" }), "Indisponível")
                : [
                    fmtMoedaBrlCompacta(r.custo_conhecido_brl),
                    r.parcial ? el("span", { class: "cell-sub t-warn" }, `+ ${fmtInt(r.eventos_indisponiveis)} sem custo`) : null,
                  ])))
            );
          })
        )
      )
    )
  );
}

function renderSecaoInferior(visao, bancoIndisponivel) {
  const erros = visao.erros || [];
  const provedores = visao.provedores || [];

  const cardSerie = el("section", { class: "panel" },
    cabecalhoPainel({
      titulo: "Chamadas e tempo de resposta",
      direita: legendaSerieTemporal(),
    }),
    el("div", { class: "panel-body" }, bancoIndisponivel
      ? el("div", { class: "chart-empty" }, "Indisponível")
      : criarGraficoSerieTemporal(visao.serie || []))
  );

  const cardProv = el("section", { class: "panel", dataset: { testid: "card-provedores" } },
    cabecalhoPainel({
      titulo: "Provedores e modelos",
    }),
    provedores.length === 0
      ? el("div", { class: "chart-empty" }, bancoIndisponivel ? "Indisponível" : "Nenhuma chamada com estes filtros.")
      : tabelaAdaptavel(
          el("table", { class: "table table-compact" },
            el("thead", null,
              el("tr", null,
                el("th", null, "Provedor"),
                el("th", { class: "num" }, "Chamadas"),
                el("th", { class: "num" }, "Resposta (95%)"),
                el("th", { class: "num" }, "Custo")
              )
            ),
            el("tbody", null,
              provedores.map((p) => el("tr", null,
                el("td", null,
                  el("span", { class: "cell-main" }, rotuloProvedor(p.provedor)),
                  el("span", { class: "cell-sub mono quebra" }, p.modelo)
                ),
                celulaNum(fmtInt(p.chamadas_totais)),
                celulaNum([fmtMs(p.latencia_p50_ms), el("span", { class: "cell-sub" }, `até ${fmtMs(p.latencia_p95_ms)}`)]),
                celulaNum(ehIndisponivel(p.custo_conhecido_brl)
                  ? el("span", { class: "cell-unavail" }, el("span", { class: "dot dot-warn" }), "Indisponível")
                  : fmtMoedaBrlCompacta(p.custo_conhecido_brl))
              ))
            )
          )
        ),
    el("div", { class: "panel-foot" },
      bancoIndisponivel
        ? statusPonto("muted", "Falhas: indisponível", { class: "status-sm", dataset: { testid: "erros-indisponivel" } })
        : erros.length === 0
        ? statusPonto("ok", "Nenhuma falha no período", { class: "status-sm" })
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
  let precisa = null;
  let pedido = 0;

  async function carregar() {
    const meu = ++pedido;
    const pedidoVisao = apiAdmin.obterVisaoGeral({
      ambiente: ctx.ambiente,
      periodo: filtros.periodo,
      recurso: filtros.recurso,
      provedor: filtros.provedor,
      modelo: filtros.modelo,
    });
    const temFiltro = Boolean(filtros.recurso || filtros.provedor || filtros.modelo);
    const [resVisao, resFarol, resPrecisa] = await Promise.all([
      pedidoVisao,
      apiAdmin.obterMetricasFarol({ ambiente: ctx.ambiente, periodo: filtros.periodo }),
      levantarPrecisa(ctx, filtros.periodo, temFiltro ? null : pedidoVisao),
    ]);
    if (meu !== pedido) return; // outro filtro foi escolhido enquanto este carregava
    visao = resVisao;
    farol = resFarol;
    precisa = resPrecisa;
    redesenharComFoco(container, renderizar);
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
        "aria-pressed": String(filtros.periodo === p.id),
        dataset: { periodo: p.id, foco: `periodo-${p.id}` },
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
      dataset: { foco: "atualizar" },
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
      ambiente: ctx.ambiente,
      acoes: [periodo, selRecurso, selProvedor, selModelo, btnAtualizar],
    }));

    if (bancoIndisp) {
      container.appendChild(avisoIndisponivel({
        testid: "banner-visao-indisponivel",
        texto: "O banco de dados não respondeu. Os números abaixo estão indisponíveis, não zerados.",
        aoTentar: recarregar,
      }));
    } else {
      container.appendChild(renderPrecisa(precisa, ctx, (testid) => mostrarBloco(container, testid)));
    }
    container.appendChild(renderKpis(visao.kpis, bancoIndisp));
    container.appendChild(renderCardFarol(farol));
    container.appendChild(renderTabelaRecursos(visao.recursos || [], bancoIndisp));
    container.appendChild(renderSecaoInferior(visao, bancoIndisp));
  }

  await carregar();
}
