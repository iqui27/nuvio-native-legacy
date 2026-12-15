// Metrica Farol: "Escolheu e assistiu por 10 min".
// Armazena e consulta EXCLUSIVAMENTE agregados autorizados por
// (ambiente, dia, versao_recomendador). Proibido guardar user_id, perfil_id,
// titulo_id ou qualquer historico individual.
//
// Coleta automatica permanece DESATIVADA em producao/TV; quando nao existem
// agregados autorizados, devolve status "unavailable" e valores null (NUNCA 0% falso!).

import { normalizarAmbiente } from "./ia-config.js";

export const FAROL_MIN_SEGUNDOS_REAIS = 600; // 10 minutos reais assistidos

const DIA_RE = /^\d{4}-\d{2}-\d{2}$/;
const VERSAO_RE = /^[A-Za-z0-9._-]{2,48}$/;

const CAMPOS_INDIVIDUAIS_PROIBIDOS = new Set([
  "user_id",
  "usuario_id",
  "perfil_id",
  "perfil",
  "pessoa",
  "pessoa_h",
  "conta",
  "titulo_id",
  "imdb",
  "tmdb",
  "historico",
  "visita_id",
  "sessao_id",
]);

export const DEFINICAO_METRICA_FAROL = Object.freeze({
  metrica: "escolheu_e_assistiu_10min",
  nome: "Escolheu e assistiu por 10 min",
  minimo_segundos_reais: FAROL_MIN_SEGUNDOS_REAIS,
  unidade: "visita_elegivel_home",
  max_por_visita: 1,
  conta_somente: "visita elegivel a Home em que a pessoa escolheu recomendacao nova e assistiu >= 10 minutos reais",
  exclui: Object.freeze(["autoplay", "retomadas", "tempo_em_pausa", "saltos_seek"]),
});

export const LACUNA_PRODUCAO_PADRAO = Object.freeze({
  motivo: "coleta_nao_ativada",
  resumo: "Ainda nao existem agregados autorizados para este ambiente. A coleta automatica permanece desativada na TV e em producao.",
  garantias: Object.freeze([
    "Nenhuma coleta automatica foi ativada na TV nem em producao",
    "Nenhum algoritmo de recomendacao foi alterado",
    "Nenhum user_id, perfil_id, titulo_id ou historico individual e armazenado",
    "O painel nunca exibe 0% falso quando nao ha dados autorizados",
  ]),
});

function arredondar(n, casas = 2) {
  if (!Number.isFinite(n)) return null;
  const f = 10 ** casas;
  return Math.round(n * f) / f;
}

function formatarDiaUtc(ts) {
  const d = new Date(ts * 1000);
  const y = d.getUTCFullYear();
  const m = String(d.getUTCMonth() + 1).padStart(2, "0");
  const day = String(d.getUTCDate()).padStart(2, "0");
  return `${y}-${m}-${day}`;
}

// Calcula os segundos REAIS assistidos de uma escolha de recomendacao:
// - exclui retomadas (eh_retomada === true)
// - exclui autoplay (eh_autoplay === true)
// - exclui itens que nao sao recomendacao nova da Home (eh_recomendacao_home === false)
// - desconta tempo em pausa e tempo de saltos/seek
export function calcularSegundosReaisAssistidos(rep) {
  if (!rep || typeof rep !== "object") return 0;
  if (rep.eh_retomada === true || rep.retomada === true) return 0;
  if (rep.eh_autoplay === true || rep.autoplay === true) return 0;
  if (rep.eh_recomendacao_home === false || rep.recomendacao_nova === false) return 0;

  if (Array.isArray(rep.segmentos)) {
    let soma = 0;
    for (const seg of rep.segmentos) {
      if (!seg || typeof seg !== "object") continue;
      const tipo = String(seg.tipo || "").trim().toLowerCase();
      const s = Number(seg.segundos);
      if ((tipo === "play" || tipo === "assistido") && Number.isFinite(s) && s > 0) {
        soma += s;
      }
    }
    return Math.max(0, Math.round(soma));
  }

  const bruto = Number(
    rep.tempo_total_seg ??
    rep.duracao_sessao_seg ??
    rep.tempo_decorrido_seg ??
    rep.tempo_assistido_real_seg ??
    0
  );
  if (!Number.isFinite(bruto) || bruto <= 0) return 0;

  const pausa = Math.max(0, Number(rep.tempo_pausa_seg ?? rep.tempo_em_pausa_seg ?? 0) || 0);
  const salto = Math.max(0, Number(rep.tempo_salto_seg ?? rep.tempo_seek_seg ?? 0) || 0);
  const autoplaySeg = Math.max(0, Number(rep.tempo_autoplay_seg ?? 0) || 0);

  return Math.max(0, Math.round(bruto - pausa - salto - autoplaySeg));
}

// Funcao pura EXCLUSIVA para testes unitarios e validacao contratual da metrica.
// Nao ativa coleta em producao e devolve apenas agregados anonimos sem nenhum
// identificador individual (descarta visita_id/user_id/perfil_id/titulo_id).
export function agregarSessoesSinteticasParaTeste(sessoes = []) {
  if (!Array.isArray(sessoes)) return [];

  // Passo 1: deduplica por visita (cada visita elegivel conta no maximo 1x,
  // mesmo com varios eventos ou 2-3 titulos recomendados assistidos >= 10 min).
  const visitasUnicas = new Map();
  let seqAnon = 0;

  for (const s of sessoes) {
    if (!s || typeof s !== "object") continue;
    if (s.elegivel_home !== true) continue;
    const dia = typeof s.dia === "string" && DIA_RE.test(s.dia) ? s.dia : "1970-01-01";
    const versao = typeof s.versao_recomendador === "string" && VERSAO_RE.test(s.versao_recomendador)
      ? s.versao_recomendador
      : "desconhecida";

    const chaveVisita = s.visita_id !== undefined && s.visita_id !== null && String(s.visita_id) !== ""
      ? `${dia}::${versao}::${String(s.visita_id)}`
      : `${dia}::${versao}::anon-${++seqAnon}`;

    if (!visitasUnicas.has(chaveVisita)) {
      visitasUnicas.set(chaveVisita, { dia, versao_recomendador: versao, sucesso: false });
    }
    const registro = visitasUnicas.get(chaveVisita);

    const reproducoes = Array.isArray(s.reproducoes)
      ? s.reproducoes
      : Array.isArray(s.escolhas)
        ? s.escolhas
        : (s.reproducao ? [s.reproducao] : []);

    for (const rep of reproducoes) {
      if (calcularSegundosReaisAssistidos(rep) >= FAROL_MIN_SEGUNDOS_REAIS) {
        // Maximo 1 sucesso por visita, mesmo se assistir 2 ou 3 titulos >= 10 min.
        registro.sucesso = true;
        break;
      }
    }
  }

  // Passo 2: consolida exclusivamente por (dia, versao_recomendador).
  const grupos = new Map();
  for (const v of visitasUnicas.values()) {
    const k = `${v.dia}::${v.versao_recomendador}`;
    if (!grupos.has(k)) {
      grupos.set(k, {
        dia: v.dia,
        versao_recomendador: v.versao_recomendador,
        visitas_elegiveis: 0,
        visitas_sucesso_10min: 0,
      });
    }
    const g = grupos.get(k);
    g.visitas_elegiveis += 1;
    if (v.sucesso) g.visitas_sucesso_10min += 1;
  }

  return [...grupos.values()]
    .sort((a, b) => a.dia.localeCompare(b.dia) || a.versao_recomendador.localeCompare(b.versao_recomendador))
    .map((g) => ({
      dia: g.dia,
      versao_recomendador: g.versao_recomendador,
      visitas_elegiveis: g.visitas_elegiveis,
      visitas_sucesso_10min: g.visitas_sucesso_10min,
      taxa_pct: g.visitas_elegiveis > 0
        ? arredondar((g.visitas_sucesso_10min / g.visitas_elegiveis) * 100, 2)
        : null,
    }));
}

// Grava um agregado autorizado na tabela ia_farol_visita_agregado, recusando
// qualquer tentativa de passar identificadores individuais ou historico.
export async function gravarAgregadoFarolAutorizado(env, item, ts = Math.floor(Date.now() / 1000)) {
  if (!env?.DB || !item || typeof item !== "object" || Array.isArray(item)) {
    return { ok: false, erro: "agregado invalido" };
  }
  for (const k of Object.keys(item)) {
    if (CAMPOS_INDIVIDUAIS_PROIBIDOS.has(k.toLowerCase())) {
      return { ok: false, erro: "dado individual proibido em agregado do Farol" };
    }
  }
  const amb = normalizarAmbiente(item.ambiente, "");
  if (!amb) return { ok: false, erro: "ambiente invalido" };
  if (typeof item.dia !== "string" || !DIA_RE.test(item.dia)) return { ok: false, erro: "dia invalido" };
  if (typeof item.versao_recomendador !== "string" || !VERSAO_RE.test(item.versao_recomendador)) {
    return { ok: false, erro: "versao_recomendador invalida" };
  }
  const eleg = Number(item.visitas_elegiveis);
  const suc = Number(item.visitas_sucesso_10min);
  if (!Number.isInteger(eleg) || eleg < 0 || !Number.isInteger(suc) || suc < 0 || suc > eleg) {
    return { ok: false, erro: "contagens de visitas invalidas" };
  }
  const autorizado = item.autorizado === true || Number(item.autorizado) === 1 ? 1 : 0;
  const origem = String(item.origem_agregado || "sintetico").trim().slice(0, 32) || "sintetico";

  await env.DB.prepare(
    "INSERT INTO ia_farol_visita_agregado " +
    "(ambiente, dia, versao_recomendador, visitas_elegiveis, visitas_sucesso_10min, autorizado, origem_agregado, atualizado_em) " +
    "VALUES (?, ?, ?, ?, ?, ?, ?, ?) " +
    "ON CONFLICT(ambiente, dia, versao_recomendador) DO UPDATE SET " +
    "visitas_elegiveis = excluded.visitas_elegiveis, visitas_sucesso_10min = excluded.visitas_sucesso_10min, " +
    "autorizado = excluded.autorizado, origem_agregado = excluded.origem_agregado, atualizado_em = excluded.atualizado_em"
  ).bind(amb, item.dia, item.versao_recomendador, eleg, suc, autorizado, origem, Math.floor(ts)).run();

  return { ok: true };
}

function resolverPeriodoDias({ periodo = "30d", de = "", ate = "", agora = Math.floor(Date.now() / 1000) } = {}) {
  if (DIA_RE.test(String(de || "")) || DIA_RE.test(String(ate || ""))) {
    const dFim = DIA_RE.test(String(ate || "")) ? String(ate) : formatarDiaUtc(agora);
    const dIni = DIA_RE.test(String(de || "")) ? String(de) : formatarDiaUtc(agora - 30 * 86400);
    return { chave: "personalizado", de: dIni <= dFim ? dIni : dFim, ate: dIni <= dFim ? dFim : dIni };
  }
  const p = String(periodo || "30d").trim().toLowerCase();
  const hoje = formatarDiaUtc(agora);
  if (p === "hoje") return { chave: "hoje", de: hoje, ate: hoje };
  if (p === "7d") return { chave: "7d", de: formatarDiaUtc(agora - 6 * 86400), ate: hoje };
  if (p === "mes") {
    const dt = new Date(agora * 1000);
    const iniMes = `${dt.getUTCFullYear()}-${String(dt.getUTCMonth() + 1).padStart(2, "0")}-01`;
    return { chave: "mes", de: iniMes, ate: hoje };
  }
  return { chave: "30d", de: formatarDiaUtc(agora - 29 * 86400), ate: hoje };
}

export async function obterMetricasFarol(env, {
  ambiente = "prod",
  periodo = "30d",
  de = "",
  ate = "",
  versao = "",
  agora = Math.floor(Date.now() / 1000),
} = {}) {
  const amb = normalizarAmbiente(ambiente);
  const jan = resolverPeriodoDias({ periodo, de, ate, agora });

  const conds = ["ambiente = ?", "autorizado = 1", "dia >= ?", "dia <= ?"];
  const binds = [amb, jan.de, jan.ate];
  if (versao && VERSAO_RE.test(versao)) {
    conds.push("versao_recomendador = ?");
    binds.push(versao);
  }

  let linhas = [];
  if (env?.DB) {
    try {
      const res = await env.DB.prepare(
        "SELECT dia, versao_recomendador, visitas_elegiveis, visitas_sucesso_10min, origem_agregado, atualizado_em " +
        `FROM ia_farol_visita_agregado WHERE ${conds.join(" AND ")} ORDER BY dia ASC, versao_recomendador ASC`
      ).bind(...binds).all();
      linhas = res?.results || [];
    } catch {
      linhas = [];
    }
  }

  let totalElegiveis = 0;
  let totalSucesso = 0;
  const origens = new Set();
  const mapaVersao = new Map();
  const mapaDia = new Map();

  for (const r of linhas) {
    const eleg = Number(r.visitas_elegiveis) || 0;
    const suc = Number(r.visitas_sucesso_10min) || 0;
    if (eleg <= 0) continue;
    totalElegiveis += eleg;
    totalSucesso += suc;
    if (r.origem_agregado) origens.add(r.origem_agregado);

    const vKey = r.versao_recomendador;
    if (!mapaVersao.has(vKey)) {
      mapaVersao.set(vKey, { versao_recomendador: vKey, visitas_elegiveis: 0, visitas_sucesso_10min: 0 });
    }
    const gv = mapaVersao.get(vKey);
    gv.visitas_elegiveis += eleg;
    gv.visitas_sucesso_10min += suc;

    const dKey = `${r.dia}::${vKey}`;
    if (!mapaDia.has(dKey)) {
      mapaDia.set(dKey, { dia: r.dia, versao_recomendador: vKey, visitas_elegiveis: 0, visitas_sucesso_10min: 0 });
    }
    const gd = mapaDia.get(dKey);
    gd.visitas_elegiveis += eleg;
    gd.visitas_sucesso_10min += suc;
  }

  // Sem agregados autorizados -> unavailable com null (JAMAIS 0% ou 0 falso!).
  if (totalElegiveis === 0) {
    return {
      ambiente: amb,
      metrica: DEFINICAO_METRICA_FAROL.metrica,
      nome: DEFINICAO_METRICA_FAROL.nome,
      status: "unavailable",
      coleta_ativa: false,
      origem_dados: null,
      taxa_pct: null,
      visitas_elegiveis: null,
      visitas_sucesso_10min: null,
      periodo: jan,
      por_versao: [],
      comparacao: null,
      serie_diaria: [],
      definicao: DEFINICAO_METRICA_FAROL,
      lacuna: LACUNA_PRODUCAO_PADRAO,
    };
  }

  const porVersaoOrdenado = [...mapaVersao.values()]
    .sort((a, b) => a.versao_recomendador.localeCompare(b.versao_recomendador))
    .map((v) => ({
      versao_recomendador: v.versao_recomendador,
      visitas_elegiveis: v.visitas_elegiveis,
      visitas_sucesso_10min: v.visitas_sucesso_10min,
      taxa_pct: arredondar((v.visitas_sucesso_10min / v.visitas_elegiveis) * 100, 2),
    }));

  const taxaBase = porVersaoOrdenado[0].taxa_pct;
  const porVersao = porVersaoOrdenado.map((v) => ({
    ...v,
    delta_pp_vs_base: arredondar(v.taxa_pct - taxaBase, 2),
  }));

  let comparacao = null;
  if (porVersao.length >= 2) {
    const base = porVersao[0];
    const atual = porVersao[porVersao.length - 1];
    comparacao = {
      versao_base: base.versao_recomendador,
      versao_atual: atual.versao_recomendador,
      taxa_base_pct: base.taxa_pct,
      taxa_atual_pct: atual.taxa_pct,
      delta_pp: arredondar(atual.taxa_pct - base.taxa_pct, 2),
      visitas_base: base.visitas_elegiveis,
      visitas_atual: atual.visitas_elegiveis,
    };
  }

  const serieDiaria = [...mapaDia.values()]
    .sort((a, b) => a.dia.localeCompare(b.dia) || a.versao_recomendador.localeCompare(b.versao_recomendador))
    .map((d) => ({
      ...d,
      taxa_pct: d.visitas_elegiveis > 0 ? arredondar((d.visitas_sucesso_10min / d.visitas_elegiveis) * 100, 2) : null,
    }));

  return {
    ambiente: amb,
    metrica: DEFINICAO_METRICA_FAROL.metrica,
    nome: DEFINICAO_METRICA_FAROL.nome,
    status: "available",
    coleta_ativa: false,
    origem_dados: [...origens].sort().join(",") || "sintetico",
    taxa_pct: arredondar((totalSucesso / totalElegiveis) * 100, 2),
    visitas_elegiveis: totalElegiveis,
    visitas_sucesso_10min: totalSucesso,
    periodo: jan,
    por_versao: porVersao,
    comparacao,
    serie_diaria: serieDiaria,
    definicao: DEFINICAO_METRICA_FAROL,
    lacuna: null,
  };
}
