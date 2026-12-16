// Graficos SVG nativos e minimalistas (zero innerHTML, zero style= inline,
// compativeis com CSP style-src 'self'). Trilhos finos, gridlines discretas,
// uma unica cor de destaque (#818CF8) para series comparativas.

import { el, fmtInt, fmtMs, svgEl } from "./api.js";

const COR_TRILHO = "rgba(255,255,255,0.06)";
const COR_BASE = "#52525B";
const COR_ACCENT = "#818CF8";
const COR_GRID = "rgba(255,255,255,0.04)";
const COR_EIXO_TXT = "#52525B";
const CORES_STATUS = Object.freeze({
  ok: "#34D399",
  aviso: "#FBBF24",
  critico: "#F87171",
  indisponivel: "#3F3F46",
});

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

// Trilho horizontal fino (base + preenchimento) usado no Farol e nas mini-barras.
export function criarTrilho(fracao, { cor = COR_ACCENT, altura = 6, classe = "rail-svg", rotulo = "" } = {}) {
  const f = Number.isFinite(Number(fracao)) ? Math.max(0, Math.min(1, Number(fracao))) : 0;
  const W = 400;
  const svg = svgEl("svg", {
    class: classe,
    viewBox: `0 0 ${W} ${altura}`,
    preserveAspectRatio: "none",
    role: rotulo ? "img" : "presentation",
    "aria-label": rotulo || null,
  });
  const r = altura / 2;
  svg.appendChild(svgEl("rect", { x: 0, y: 0, width: W, height: altura, rx: r, fill: COR_TRILHO }));
  if (f > 0) {
    svg.appendChild(svgEl("rect", {
      x: 0, y: 0, width: Math.max(altura, W * f).toFixed(1), height: altura, rx: r, fill: cor,
    }));
  }
  return svg;
}

// Farol: base (cinza) vs versao atual (accent).
export function criarTrilhoVersao(taxaPct, ehAtual) {
  const n = Number(taxaPct);
  return criarTrilho(Number.isFinite(n) ? n / 100 : 0, {
    cor: ehAtual ? COR_ACCENT : COR_BASE,
    rotulo: Number.isFinite(n) ? `${n}%` : "Indisponível",
  });
}

// Mini-barra inline de 4 px para tabelas.
export function criarMiniBarra(fracao, cor = "#A1A1AA") {
  return criarTrilho(fracao, { cor, altura: 4, classe: "mini-bar" });
}

// Barra de orcamento (8 px) com marcadores discretos em aviso (80%) e critico (100%).
export function criarBarraOrcamento({ pct = null, avisoPct = 80, criticoPct = 100, status = "indisponivel" } = {}) {
  const W = 400;
  const H = 22;
  const trilhoY = 7;
  const trilhoH = 8;
  const pctNum = pct === null || pct === undefined ? null : Number(pct);
  const escalaMax = Math.max(120, criticoPct + 10, Number.isFinite(pctNum) ? Math.min(pctNum, 200) : 0);
  const xDe = (p) => (Math.max(0, Math.min(p, escalaMax)) / escalaMax) * W;

  const svg = svgEl("svg", {
    viewBox: `0 0 ${W} ${H}`,
    preserveAspectRatio: "none",
    role: "img",
    "aria-label": Number.isFinite(pctNum) ? `Consumo ${pctNum}% do orçamento` : "Consumo indisponível",
  });
  svg.appendChild(svgEl("rect", { x: 0, y: trilhoY, width: W, height: trilhoH, rx: 4, fill: COR_TRILHO }));
  if (Number.isFinite(pctNum) && pctNum > 0) {
    svg.appendChild(svgEl("rect", {
      x: 0,
      y: trilhoY,
      width: Math.max(trilhoH, xDe(pctNum)).toFixed(1),
      height: trilhoH,
      rx: 4,
      fill: CORES_STATUS[status] || "#A1A1AA",
      "fill-opacity": "0.9",
    }));
  }
  for (const marca of [avisoPct, criticoPct]) {
    const x = xDe(marca).toFixed(1);
    svg.appendChild(svgEl("line", {
      x1: x, x2: x, y1: 3, y2: trilhoY + trilhoH + 4,
      stroke: "rgba(255,255,255,0.28)",
      "stroke-width": "1",
      "vector-effect": "non-scaling-stroke",
    }));
  }
  return svg;
}

// Serie temporal: barras finas de chamadas + linhas de latencia p50 (accent) e p95 (tracejada).
export function criarGraficoSerieTemporal(serie = []) {
  if (!Array.isArray(serie) || serie.length === 0) {
    return el("div", { class: "chart-empty" }, "Sem eventos de telemetria no período selecionado.");
  }

  const W = 640;
  const H = 210;
  const padL = 34;
  const padR = 50;
  const padT = 14;
  const padB = 26;
  const innerW = W - padL - padR;
  const innerH = H - padT - padB;

  const maxChamadas = Math.max(1, ...serie.map((d) => Number(d.chamadas) || 0));
  const maxLat = Math.max(100, ...serie.map((d) => Math.max(Number(d.latencia_p95_ms) || 0, Number(d.latencia_p50_ms) || 0)));
  const escalaCham = Math.ceil(maxChamadas * 1.15);
  const escalaLat = Math.ceil((maxLat * 1.15) / 50) * 50;

  const svg = svgEl("svg", {
    class: "chart-svg",
    viewBox: `0 0 ${W} ${H}`,
    role: "img",
    "aria-label": "Chamadas por período e latência p50/p95",
  });

  for (let i = 0; i <= 3; i++) {
    const frac = i / 3;
    const y = padT + innerH - frac * innerH;
    svg.appendChild(svgEl("line", {
      x1: padL, x2: W - padR, y1: y.toFixed(1), y2: y.toFixed(1),
      stroke: i === 0 ? "rgba(255,255,255,0.08)" : COR_GRID,
      "stroke-width": "1",
    }));
    svg.appendChild(svgEl("text", {
      x: padL - 8, y: (y + 3.5).toFixed(1),
      fill: COR_EIXO_TXT, "font-size": "10", "text-anchor": "end",
      text: fmtInt(Math.round(escalaCham * frac)),
    }));
    svg.appendChild(svgEl("text", {
      x: W - padR + 8, y: (y + 3.5).toFixed(1),
      fill: COR_EIXO_TXT, "font-size": "10", "text-anchor": "start",
      text: `${fmtInt(Math.round(escalaLat * frac))} ms`,
    }));
  }

  const n = serie.length;
  const slot = innerW / n;
  const barW = Math.max(3, Math.min(8, slot * 0.28));
  const xCentro = (i) => padL + slot * i + slot / 2;
  const yCham = (v) => padT + innerH - (v / escalaCham) * innerH;
  const yLat = (v) => padT + innerH - (v / escalaLat) * innerH;

  const passoRotulo = Math.max(1, Math.ceil(n / 8));
  serie.forEach((d, i) => {
    const x = xCentro(i);
    const total = Number(d.chamadas) || 0;
    const cache = Number(d.cache_hits) || 0;
    if (total > 0) {
      const yTop = yCham(total);
      svg.appendChild(svgEl("rect", {
        x: (x - barW / 2).toFixed(1), y: yTop.toFixed(1),
        width: barW.toFixed(1), height: (padT + innerH - yTop).toFixed(1),
        rx: Math.min(2, barW / 2), fill: "#3F3F46",
      }, svgEl("title", { text: `${encurtarBucket(d.bucket)} · ${fmtInt(total)} chamadas (${fmtInt(cache)} em cache)` })));
    }
    if (i % passoRotulo === 0) {
      svg.appendChild(svgEl("text", {
        x: x.toFixed(1), y: H - 8, fill: COR_EIXO_TXT, "font-size": "10", "text-anchor": "middle",
        text: encurtarBucket(d.bucket),
      }));
    }
  });

  const desenharLinha = (campo, attrs) => {
    const pts = serie
      .map((d, i) => ({ x: xCentro(i), v: d[campo] }))
      .filter((p) => p.v !== null && p.v !== undefined && Number.isFinite(Number(p.v)));
    if (pts.length === 0) return;
    if (pts.length > 1) {
      svg.appendChild(svgEl("polyline", {
        points: pts.map((p) => `${p.x.toFixed(1)},${yLat(Number(p.v)).toFixed(1)}`).join(" "),
        fill: "none",
        "stroke-width": "1.5",
        "stroke-linejoin": "round",
        "stroke-linecap": "round",
        ...attrs,
      }));
    }
    for (const p of pts) {
      svg.appendChild(svgEl("circle", {
        cx: p.x.toFixed(1), cy: yLat(Number(p.v)).toFixed(1), r: "2.5",
        fill: "#111114", "stroke-width": "1.5", stroke: attrs.stroke,
      }, svgEl("title", { text: `${campo === "latencia_p50_ms" ? "p50" : "p95"}: ${fmtMs(p.v)}` })));
    }
  };
  desenharLinha("latencia_p95_ms", { stroke: "#A1A1AA", "stroke-dasharray": "3 4" });
  desenharLinha("latencia_p50_ms", { stroke: COR_ACCENT });

  return svg;
}

export function legendaSerieTemporal() {
  return el("div", { class: "chart-legend" },
    el("span", null, el("i", { class: "legend-swatch bar" }), "Chamadas"),
    el("span", null, el("i", { class: "legend-swatch accent" }), "p50"),
    el("span", null, el("i", { class: "legend-swatch dashed" }), "p95")
  );
}
