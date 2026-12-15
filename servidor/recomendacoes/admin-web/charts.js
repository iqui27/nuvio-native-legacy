// Graficos SVG nativos, responsivos e sem dependencias externas (zero innerHTML,
// zero atributos inline style=, 100% compativel com CSP style-src 'self').

import {
  el,
  fmtDeltaPp,
  fmtInt,
  fmtMoedaBrl,
  fmtMs,
  fmtPct,
  rotuloRecurso,
  svgEl,
} from "./api.js";

function encurtarBucket(bucket) {
  const s = String(bucket || "");
  if (s.includes("T")) {
    const [, hora] = s.split("T");
    return hora ? hora.slice(0, 5) : s;
  }
  if (/^\d{4}-\d{2}-\d{2}$/.test(s)) {
    const [, m, d] = s.split("-");
    return `${d}/${m}`;
  }
  return s.slice(0, 10);
}

// 1. Grafico temporal de chamadas (barras empilhadas) + latencia p50/p95 (linhas).
export function criarGraficoSerieTemporal(serie = []) {
  if (!Array.isArray(serie) || serie.length === 0) {
    return el("div", { class: "chart-empty" }, "Sem eventos de telemetria registrados no período selecionado.");
  }

  const W = 720;
  const H = 225;
  const padL = 44;
  const padR = 52;
  const padT = 18;
  const padB = 34;
  const innerW = W - padL - padR;
  const innerH = H - padT - padB;

  const maxChamadas = Math.max(1, ...serie.map((d) => Number(d.chamadas) || 0));
  const maxLat = Math.max(
    100,
    ...serie.map((d) => Math.max(Number(d.latencia_p95_ms) || 0, Number(d.latencia_p50_ms) || 0))
  );

  const svg = svgEl("svg", {
    class: "svg-chart",
    viewBox: `0 0 ${W} ${H}`,
    role: "img",
    "aria-label": "Gráfico temporal de chamadas e latência p50/p95",
  });

  // Grade horizontal (4 niveis).
  for (let i = 0; i <= 4; i++) {
    const frac = i / 4;
    const y = padT + innerH - frac * innerH;
    svg.appendChild(svgEl("line", {
      x1: padL,
      y1: y.toFixed(1),
      x2: W - padR,
      y2: y.toFixed(1),
      stroke: "rgba(255,255,255,0.08)",
      "stroke-width": "1",
    }));
    const valChamadas = Math.round(maxChamadas * frac);
    svg.appendChild(svgEl("text", {
      x: padL - 8,
      y: (y + 3.5).toFixed(1),
      fill: "#76809A",
      "font-size": "10.5",
      "text-anchor": "end",
      text: String(valChamadas),
    }));
    const valLat = Math.round(maxLat * frac);
    svg.appendChild(svgEl("text", {
      x: W - padR + 8,
      y: (y + 3.5).toFixed(1),
      fill: "#76809A",
      "font-size": "10.5",
      "text-anchor": "start",
      text: `${valLat}ms`,
    }));
  }

  const slotW = innerW / serie.length;
  const barW = Math.max(12, Math.min(44, slotW * 0.56));
  const ptsP50 = [];
  const ptsP95 = [];

  serie.forEach((d, idx) => {
    const cx = padL + slotW * idx + slotW / 2;
    const total = Number(d.chamadas) || 0;
    const cache = Number(d.cache_hits) || 0;
    const erros = Number(d.erros) || 0;
    const pagosOk = Math.max(0, total - cache - erros);

    let yCursor = padT + innerH;
    const empilhar = (qtd, fill) => {
      if (qtd <= 0) return;
      const h = (qtd / maxChamadas) * innerH;
      yCursor -= h;
      svg.appendChild(svgEl("rect", {
        x: (cx - barW / 2).toFixed(1),
        y: yCursor.toFixed(1),
        width: barW.toFixed(1),
        height: Math.max(1.5, h).toFixed(1),
        rx: "3",
        fill,
      }));
    };

    empilhar(pagosOk, "#8B5CF6");
    empilhar(cache, "#38BDF8");
    empilhar(erros, "#EF4444");

    // Rotulo no topo da barra
    if (total > 0) {
      svg.appendChild(svgEl("text", {
        x: cx.toFixed(1),
        y: Math.max(12, yCursor - 4).toFixed(1),
        fill: "#CBD5E1",
        "font-size": "10",
        "text-anchor": "middle",
        text: String(total),
      }));
    }

    // Eixo X
    const passo = serie.length > 10 ? Math.ceil(serie.length / 8) : 1;
    if (idx % passo === 0 || idx === serie.length - 1) {
      svg.appendChild(svgEl("text", {
        x: cx.toFixed(1),
        y: (H - 10).toFixed(1),
        fill: "#A6B0C9",
        "font-size": "10.5",
        "text-anchor": "middle",
        text: encurtarBucket(d.bucket),
      }));
    }

    if (d.latencia_p50_ms !== null && d.latencia_p50_ms !== undefined) {
      const y50 = padT + innerH - (Number(d.latencia_p50_ms) / maxLat) * innerH;
      ptsP50.push({ x: cx, y: y50, v: d.latencia_p50_ms });
    }
    if (d.latencia_p95_ms !== null && d.latencia_p95_ms !== undefined) {
      const y95 = padT + innerH - (Number(d.latencia_p95_ms) / maxLat) * innerH;
      ptsP95.push({ x: cx, y: y95, v: d.latencia_p95_ms });
    }
  });

  const desenharLinha = (pts, stroke) => {
    if (pts.length >= 2) {
      svg.appendChild(svgEl("polyline", {
        fill: "none",
        stroke,
        "stroke-width": "2.2",
        "stroke-linecap": "round",
        "stroke-linejoin": "round",
        points: pts.map((p) => `${p.x.toFixed(1)},${p.y.toFixed(1)}`).join(" "),
      }));
    }
    for (const p of pts) {
      svg.appendChild(svgEl("circle", {
        cx: p.x.toFixed(1),
        cy: p.y.toFixed(1),
        r: "3.6",
        fill: stroke,
        stroke: "#141622",
        "stroke-width": "1.5",
      }));
    }
  };

  desenharLinha(ptsP95, "#F59E0B");
  desenharLinha(ptsP50, "#22C55E");

  const legenda = el("div", { class: "chart-legend" },
    el("span", { class: "legend-item" }, el("span", { class: "legend-swatch swatch-violet" }), "Chamadas OK"),
    el("span", { class: "legend-item" }, el("span", { class: "legend-swatch swatch-cyan" }), "Cache ($0)"),
    el("span", { class: "legend-item" }, el("span", { class: "legend-swatch swatch-danger" }), "Erros/Timeout"),
    el("span", { class: "legend-item" }, el("span", { class: "legend-swatch swatch-ok" }), "Latência p50"),
    el("span", { class: "legend-item" }, el("span", { class: "legend-swatch swatch-warn" }), "Latência p95")
  );

  return el("div", null, svg, legenda);
}

// 2. Barra horizontal de orcamento com marcadores de 80% (aviso) e 100% (critico).
export function criarBarraOrcamento({
  gastoBrl,
  limiteBrl,
  avisoPct = 80,
  criticoPct = 100,
  status = "ok",
  pct = null,
} = {}) {
  const W = 540;
  const H = 56;
  const trackX = 6;
  const trackY = 18;
  const trackW = W - 12;
  const trackH = 14;
  const escalaMax = Math.max(120, Number(criticoPct) || 100, Number(pct) || 0);

  const xParaPct = (p) => trackX + (Math.max(0, Math.min(escalaMax, p)) / escalaMax) * trackW;

  const svg = svgEl("svg", {
    class: "svg-chart",
    viewBox: `0 0 ${W} ${H}`,
    role: "img",
    "aria-label": "Medidor de consumo do orçamento",
  });

  // Fundo da barra
  svg.appendChild(svgEl("rect", {
    x: trackX,
    y: trackY,
    width: trackW,
    height: trackH,
    rx: "7",
    fill: "#23273B",
  }));

  if (status === "indisponivel" || pct === null || gastoBrl === null) {
    svg.appendChild(svgEl("rect", {
      x: trackX + 1,
      y: trackY + 1,
      width: trackW - 2,
      height: trackH - 2,
      rx: "6",
      fill: "rgba(148,163,184,0.16)",
      stroke: "rgba(148,163,184,0.45)",
      "stroke-dasharray": "5 4",
      "stroke-width": "1",
    }));
  } else {
    const fillW = Math.max(pct > 0 ? 6 : 0, (Math.min(escalaMax, pct) / escalaMax) * trackW);
    const cor = status === "critico" ? "#EF4444" : status === "aviso" ? "#F59E0B" : "#22C55E";
    if (fillW > 0) {
      svg.appendChild(svgEl("rect", {
        x: trackX,
        y: trackY,
        width: fillW.toFixed(1),
        height: trackH,
        rx: "7",
        fill: cor,
      }));
    }
  }

  // Marcador Aviso (80%)
  const xAviso = xParaPct(avisoPct);
  svg.appendChild(svgEl("line", {
    x1: xAviso.toFixed(1),
    y1: trackY - 4,
    x2: xAviso.toFixed(1),
    y2: trackY + trackH + 4,
    stroke: "#FBBF24",
    "stroke-width": "1.6",
    "stroke-dasharray": "2 2",
  }));
  svg.appendChild(svgEl("text", {
    x: xAviso.toFixed(1),
    y: trackY - 7,
    fill: "#FBBF24",
    "font-size": "10",
    "text-anchor": "middle",
    text: `${avisoPct}%`,
  }));

  // Marcador Critico (100%)
  const xCrit = xParaPct(criticoPct);
  svg.appendChild(svgEl("line", {
    x1: xCrit.toFixed(1),
    y1: trackY - 4,
    x2: xCrit.toFixed(1),
    y2: trackY + trackH + 4,
    stroke: "#F87171",
    "stroke-width": "1.6",
  }));
  svg.appendChild(svgEl("text", {
    x: xCrit.toFixed(1),
    y: trackY - 7,
    fill: "#F87171",
    "font-size": "10",
    "text-anchor": "middle",
    text: `${criticoPct}%`,
  }));

  // Legenda inferior
  const textoEsq = status === "indisponivel" || gastoBrl === null
    ? "Consumo: Indisponível (sem tarifa/contagem real)"
    : `Consumido: ${fmtMoedaBrl(gastoBrl)} (${fmtPct(pct)})`;
  const textoDir = `Limite: ${fmtMoedaBrl(limiteBrl)}`;

  svg.appendChild(svgEl("text", {
    x: trackX,
    y: H - 4,
    fill: "#CBD5E1",
    "font-size": "11",
    text: textoEsq,
  }));
  svg.appendChild(svgEl("text", {
    x: trackX + trackW,
    y: H - 4,
    fill: "#94A3B8",
    "font-size": "11",
    "text-anchor": "end",
    text: textoDir,
  }));

  return svg;
}

// 3. Grafico comparativo por versao do recomendador Farol (10 min).
export function criarGraficoVersoesFarol(porVersao = []) {
  if (!Array.isArray(porVersao) || porVersao.length === 0) {
    return el("div", { class: "chart-empty" }, "Sem comparação de versões disponível.");
  }

  const rowH = 40;
  const padT = 8;
  const W = 560;
  const H = padT + porVersao.length * rowH + 14;
  const labelW = 104;
  const rightW = 148;
  const barX = labelW;
  const barMaxW = W - labelW - rightW;

  const svg = svgEl("svg", {
    class: "svg-chart",
    viewBox: `0 0 ${W} ${H}`,
    role: "img",
    "aria-label": "Comparação da taxa Farol 10 min por versão do recomendador",
  });

  // Linhas guia 25%, 50%, 75%, 100%
  for (const mark of [25, 50, 75, 100]) {
    const gx = barX + (mark / 100) * barMaxW;
    svg.appendChild(svgEl("line", {
      x1: gx.toFixed(1),
      y1: padT,
      x2: gx.toFixed(1),
      y2: H - 14,
      stroke: "rgba(255,255,255,0.06)",
      "stroke-width": "1",
    }));
    svg.appendChild(svgEl("text", {
      x: gx.toFixed(1),
      y: H - 2,
      fill: "#76809A",
      "font-size": "9.5",
      "text-anchor": "middle",
      text: `${mark}%`,
    }));
  }

  porVersao.forEach((v, idx) => {
    const y = padT + idx * rowH;
    const taxa = Number(v.taxa_pct) || 0;
    const fillW = Math.max(4, (Math.min(100, taxa) / 100) * barMaxW);
    const ehMaisRecente = idx === porVersao.length - 1 && porVersao.length > 1;
    const cor = ehMaisRecente ? "#8B5CF6" : "#38BDF8";

    svg.appendChild(svgEl("text", {
      x: 4,
      y: (y + 18).toFixed(1),
      fill: "#F3F5FB",
      "font-size": "12",
      "font-weight": "600",
      text: v.versao_recomendador,
    }));

    svg.appendChild(svgEl("rect", {
      x: barX,
      y: (y + 6).toFixed(1),
      width: barMaxW,
      height: "18",
      rx: "6",
      fill: "#23273B",
    }));

    svg.appendChild(svgEl("rect", {
      x: barX,
      y: (y + 6).toFixed(1),
      width: fillW.toFixed(1),
      height: "18",
      rx: "6",
      fill: cor,
    }));

    const deltaTxt = idx === 0
      ? "base"
      : fmtDeltaPp(v.delta_pp_vs_base);

    svg.appendChild(svgEl("text", {
      x: (barX + barMaxW + 10).toFixed(1),
      y: (y + 19).toFixed(1),
      fill: ehMaisRecente ? "#DDD6FE" : "#CBD5E1",
      "font-size": "11.5",
      "font-weight": "700",
      text: `${fmtPct(v.taxa_pct)} (${deltaTxt})`,
    }));

    svg.appendChild(svgEl("text", {
      x: 4,
      y: (y + 32).toFixed(1),
      fill: "#76809A",
      "font-size": "10",
      text: `${fmtInt(v.visitas_sucesso_10min)} / ${fmtInt(v.visitas_elegiveis)} visitas`,
    }));
  });

  return svg;
}

// 4. Grafico horizontal de custo mensal conhecido por recurso (5 recursos).
export function criarGraficoCustosPorRecurso(porRecurso = []) {
  if (!Array.isArray(porRecurso) || porRecurso.length === 0) {
    return el("div", { class: "chart-empty" }, "Sem dados de custo por recurso.");
  }

  const valores = porRecurso.map((r) => Number(r?.mes?.custo_conhecido_brl) || 0);
  const maxVal = Math.max(0.01, ...valores);

  const rowH = 34;
  const W = 560;
  const H = porRecurso.length * rowH + 12;
  const labelW = 148;
  const rightW = 132;
  const barX = labelW;
  const barMaxW = W - labelW - rightW;

  const svg = svgEl("svg", {
    class: "svg-chart",
    viewBox: `0 0 ${W} ${H}`,
    role: "img",
    "aria-label": "Distribuição do custo mensal por recurso de IA",
  });

  porRecurso.forEach((item, idx) => {
    const y = 6 + idx * rowH;
    const mes = item.mes || {};
    const val = mes.custo_conhecido_brl;
    const ehIndisp = val === null || val === undefined || mes.cost_status === "unavailable";

    svg.appendChild(svgEl("text", {
      x: 2,
      y: (y + 17).toFixed(1),
      fill: "#E2E8F0",
      "font-size": "12",
      "font-weight": "600",
      text: rotuloRecurso(item.recurso),
    }));

    svg.appendChild(svgEl("rect", {
      x: barX,
      y: (y + 5).toFixed(1),
      width: barMaxW,
      height: "16",
      rx: "5",
      fill: "#23273B",
    }));

    if (ehIndisp) {
      svg.appendChild(svgEl("rect", {
        x: barX + 1,
        y: (y + 6).toFixed(1),
        width: barMaxW - 2,
        height: "14",
        rx: "4",
        fill: "rgba(148,163,184,0.12)",
        stroke: "rgba(148,163,184,0.4)",
        "stroke-dasharray": "4 3",
      }));
    } else if (Number(val) > 0) {
      const w = Math.max(6, (Number(val) / maxVal) * barMaxW);
      const cor = mes.cost_status === "estimated" ? "#F59E0B" : mes.cost_status === "partial" ? "#A78BFA" : "#22C55E";
      svg.appendChild(svgEl("rect", {
        x: barX,
        y: (y + 5).toFixed(1),
        width: w.toFixed(1),
        height: "16",
        rx: "5",
        fill: cor,
      }));
    } else if (mes.chamadas_cache > 0) {
      svg.appendChild(svgEl("rect", {
        x: barX,
        y: (y + 5).toFixed(1),
        width: "12",
        height: "16",
        rx: "5",
        fill: "#38BDF8",
      }));
    }

    const txtDir = ehIndisp
      ? "Indisponível"
      : `${fmtMoedaBrl(val)}${mes.parcial ? " *" : ""}`;

    svg.appendChild(svgEl("text", {
      x: (barX + barMaxW + 10).toFixed(1),
      y: (y + 17).toFixed(1),
      fill: ehIndisp ? "#94A3B8" : "#F3F5FB",
      "font-size": "11.5",
      "font-weight": "600",
      text: txtDir,
    }));
  });

  return svg;
}

export function fmtResumoLatencia(p50, p95) {
  return `${fmtMs(p50)} / ${fmtMs(p95)}`;
}
