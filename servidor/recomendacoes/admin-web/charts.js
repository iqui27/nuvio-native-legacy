// Graficos SVG nativos e minimalistas (zero innerHTML, zero style= inline,
// compativeis com CSP style-src 'self'). Trilhos finos, gridlines discretas,
// uma unica cor de destaque para a serie principal. As cores vem dos tokens de
// styles.css: nenhum valor literal aqui.

import { el, fmtInt, fmtMs, svgEl } from "./api.js";

const COR_TRILHO = "var(--line)";
const COR_BASE = "var(--dado-neutro)";
const COR_ACCENT = "var(--accent)";
const COR_GRID = "var(--line-soft)";
const COR_EIXO_TXT = "var(--text-3)";
const CORES_STATUS = Object.freeze({
  ok: "var(--ok)",
  aviso: "var(--warn)",
  critico: "var(--danger)",
  indisponivel: "var(--dado-neutro)",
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
export function criarMiniBarra(fracao, cor = "var(--dado-neutro)") {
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
      fill: CORES_STATUS[status] || "var(--dado-neutro)",
      "fill-opacity": "0.9",
    }));
  }
  for (const marca of [avisoPct, criticoPct]) {
    const x = xDe(marca).toFixed(1);
    svg.appendChild(svgEl("line", {
      x1: x, x2: x, y1: 3, y2: trilhoY + trilhoH + 4,
      stroke: "var(--text-3)",
      "stroke-width": "1",
      "vector-effect": "non-scaling-stroke",
    }));
  }
  return svg;
}

// Escala com 2 a 4 divisoes em numeros redondos, sem rotulo repetido.
export function escalaRedonda(maximo) {
  const alvo = Math.max(1, Math.ceil(Number(maximo) || 0));
  const potencia = 10 ** Math.floor(Math.log10(alvo));
  for (const base of [0.1, 0.2, 0.25, 0.5, 1, 2, 2.5, 5]) {
    const passo = base * potencia;
    if (!Number.isInteger(passo)) continue;
    const divisoes = Math.ceil(alvo / passo);
    if (divisoes <= 4) return { passo, divisoes, topo: passo * divisoes };
  }
  return { passo: alvo, divisoes: 1, topo: alvo };
}

// Serie temporal: barras finas de chamadas + tempo de resposta tipico (destaque) e
// de 95% das chamadas (tracejado). Redesenha na largura real, entao a letra do
// eixo fica sempre no tamanho certo e nada sai da borda.
export function criarGraficoSerieTemporal(serie = []) {
  if (!Array.isArray(serie) || serie.length === 0) {
    return el("div", { class: "chart-empty" }, "Nenhuma chamada neste período.");
  }
  const host = el("div", { class: "chart-host" });
  let largura = 0;
  const desenhar = (nova) => {
    if (nova < 1 || nova === largura) return;
    largura = nova;
    host.replaceChildren(desenharSerie(serie, largura));
  };
  new ResizeObserver(([medida]) => desenhar(Math.round(medida.contentRect.width))).observe(host);
  return host;
}

function desenharSerie(serie, W) {
  const maxChamadas = Math.max(1, ...serie.map((d) => Number(d.chamadas) || 0));
  const maxLat = Math.max(100, ...serie.map((d) => Math.max(Number(d.latencia_p95_ms) || 0, Number(d.latencia_p50_ms) || 0)));
  const eixoCham = escalaRedonda(maxChamadas);
  const eixoLat = escalaRedonda(maxLat);
  const escalaCham = eixoCham.topo;
  const escalaLat = eixoLat.topo;

  // Cada eixo reserva o espaco do seu maior rotulo (12 px, cerca de 7 px por letra).
  const H = 230;
  const padL = 16 + fmtInt(escalaCham).length * 7;
  const padR = 16 + `${fmtInt(escalaLat)} ms`.length * 7;
  const padT = 14;
  const padB = 28;
  const innerW = W - padL - padR;
  const innerH = H - padT - padB;

  const svg = svgEl("svg", {
    class: "chart-svg",
    viewBox: `0 0 ${W} ${H}`,
    width: W,
    height: H,
    role: "img",
    "aria-label": `Chamadas por período, até ${fmtInt(maxChamadas)}, e tempo de resposta, até ${fmtMs(maxLat)}`,
  });

  const rotuloEixo = (x, y, ancora, texto) => svgEl("text", {
    x, y: (y + 4).toFixed(1), fill: COR_EIXO_TXT, "font-size": "12", "text-anchor": ancora, text: texto,
  });
  for (let i = 0; i <= eixoCham.divisoes; i++) {
    const y = padT + innerH - (i / eixoCham.divisoes) * innerH;
    svg.appendChild(svgEl("line", {
      x1: padL, x2: W - padR, y1: y.toFixed(1), y2: y.toFixed(1),
      stroke: i === 0 ? COR_TRILHO : COR_GRID,
      "stroke-width": "1",
    }));
    svg.appendChild(rotuloEixo(padL - 8, y, "end", fmtInt(eixoCham.passo * i)));
  }
  for (let i = 0; i <= eixoLat.divisoes; i++) {
    const y = padT + innerH - (i / eixoLat.divisoes) * innerH;
    svg.appendChild(rotuloEixo(W - padR + 8, y, "start", `${fmtInt(eixoLat.passo * i)} ms`));
  }

  const n = serie.length;
  const slot = innerW / n;
  const barW = Math.max(3, Math.min(8, slot * 0.28));
  const xCentro = (i) => padL + slot * i + slot / 2;
  const yCham = (v) => padT + innerH - (v / escalaCham) * innerH;
  const yLat = (v) => padT + innerH - (v / escalaLat) * innerH;

  const passoRotulo = Math.max(1, Math.ceil(n / Math.max(2, Math.floor(innerW / 60))));
  serie.forEach((d, i) => {
    const x = xCentro(i);
    const total = Number(d.chamadas) || 0;
    const cache = Number(d.cache_hits) || 0;
    if (total > 0) {
      const yTop = yCham(total);
      svg.appendChild(svgEl("rect", {
        x: (x - barW / 2).toFixed(1), y: yTop.toFixed(1),
        width: barW.toFixed(1), height: (padT + innerH - yTop).toFixed(1),
        rx: Math.min(2, barW / 2), fill: COR_BASE,
      }, svgEl("title", { text: `${encurtarBucket(d.bucket)}: ${fmtInt(total)} chamadas (${fmtInt(cache)} em cache)` })));
    }
    if (i % passoRotulo === 0) {
      svg.appendChild(svgEl("text", {
        x: x.toFixed(1), y: H - 8, fill: COR_EIXO_TXT, "font-size": "12", "text-anchor": "middle",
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
        fill: "var(--surface)", "stroke-width": "1.5", stroke: attrs.stroke,
      }, svgEl("title", { text: `${campo === "latencia_p50_ms" ? "Metade em até" : "95% em até"} ${fmtMs(p.v)}` })));
    }
  };
  desenharLinha("latencia_p95_ms", { stroke: "var(--text-2)", "stroke-dasharray": "3 4" });
  desenharLinha("latencia_p50_ms", { stroke: COR_ACCENT });

  return svg;
}

export function legendaSerieTemporal() {
  return el("div", { class: "chart-legend" },
    el("span", null, el("i", { class: "legend-swatch bar" }), "Chamadas"),
    el("span", null, el("i", { class: "legend-swatch accent" }), "Resposta típica"),
    el("span", null, el("i", { class: "legend-swatch dashed" }), "95% das chamadas")
  );
}
