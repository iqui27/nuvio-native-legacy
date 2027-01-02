// Metrica Farol: "Escolheu e assistiu por 10 min".
// Armazena e consulta EXCLUSIVAMENTE agregados autorizados por
// (ambiente, dia, versao_recomendador). Proibido guardar user_id, perfil_id,
// titulo_id ou qualquer historico individual.
//
// Coleta automatica permanece DESATIVADA em producao/TV; quando nao existem
// agregados autorizados, devolve status "unavailable" e valores null (NUNCA 0% falso!).

import { normalizarAmbiente } from "./ia-config.js";

export const FAROL_MIN_SEGUNDOS_REAIS = 600; // 10 minutos reais assistidos
export const FAROL_MIN_MS_REAIS = FAROL_MIN_SEGUNDOS_REAIS * 1000; // 600.000 ms exatos

// Lista fechada e documentada de origens explicitas de recomendacao na Home.
// Origem ausente, vazia, nula ou fora desta lista NUNCA converte.
export const ORIGENS_RECOMENDACAO_HOME_VALIDAS = Object.freeze([
  "home_recomendacao",
  "recomendacao_home",
  "farol_home",
]);
const ORIGENS_RECOMENDACAO_HOME_SET = new Set(ORIGENS_RECOMENDACAO_HOME_VALIDAS);

const TIPOS_SEGMENTO_REAL = new Set(["play", "assistido", "reproducao", "playback"]);

const TIPOS_SEGMENTO_EXCLUIDO = new Set([
  "pausa",
  "pausado",
  "pause",
  "buffering",
  "buffer",
  "espera",
  "aguardando",
  "wait",
  "carregamento",
  "loading",
  "load",
  "salto",
  "saltos",
  "seek",
  "autoplay",
  "retomada",
  "resume",
]);

const CAMPOS_TEMPO_BRUTO = Object.freeze([
  "tempo_total_seg",
  "tempo_total_s",
  "tempo_bruto_seg",
  "tempo_bruto_s",
  "duracao_sessao_seg",
  "duracao_sessao_s",
  "duracao_seg",
  "duracao_s",
  "tempo_decorrido_seg",
  "tempo_decorrido_s",
  "tempo_assistido_real_seg",
  "tempo_assistido_real_s",
  "tempo_assistido_seg",
  "tempo_assistido_s",
]);

// Grupos de desconto no caminho de tempo bruto.
// Cada grupo usa o primeiro alias definido (evita dupla contagem entre aliases do mesmo campo),
// mantendo categorias distintas (pausa, buffering, espera, carregamento, salto/seek, autoplay, retomada) separadas.
const GRUPOS_DESCONTO_BRUTO = Object.freeze([
  Object.freeze(["tempo_pausa_seg", "tempo_em_pausa_seg", "tempo_pausa_s", "tempo_em_pausa_s", "pausa_seg", "pausa_s", "pausado_seg", "pausado_s"]),
  Object.freeze(["tempo_buffering_seg", "tempo_buffering_s", "buffering_seg", "buffering_s"]),
  Object.freeze(["tempo_espera_seg", "tempo_espera_s", "espera_seg", "espera_s"]),
  Object.freeze(["tempo_carregamento_seg", "tempo_carregamento_s", "carregamento_seg", "carregamento_s"]),
  Object.freeze(["tempo_salto_seg", "tempo_saltos_seg", "tempo_seek_seg", "tempo_salto_s", "tempo_saltos_s", "tempo_seek_s", "salto_seg", "saltos_seg", "salto_s", "saltos_s", "seek_seg", "seek_s"]),
  Object.freeze(["tempo_autoplay_seg", "tempo_autoplay_s", "autoplay_seg", "autoplay_s"]),
  Object.freeze(["tempo_retomada_seg", "tempo_retomada_s", "retomada_seg", "retomada_s"]),
]);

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
  minimo_ms_reais: FAROL_MIN_MS_REAIS,
  unidade: "visita_elegivel_home",
  max_por_visita: 1,
  origens_validas: ORIGENS_RECOMENDACAO_HOME_VALIDAS,
  conta_somente:
    "visita elegível à Home com origem explícita de recomendação nova na Home e >= 10 minutos reais (600.000 ms, sem arredondar 599,9s para cima)",
  exclui: Object.freeze([
    "autoplay",
    "retomadas",
    "tempo_em_pausa",
    "buffering_espera",
    "saltos_seek",
    "origem_ausente_ou_fora_da_home",
  ]),
});

export const LACUNA_PRODUCAO_PADRAO = Object.freeze({
  motivo: "coleta_nao_ativada",
  resumo:
    "Ainda não existem agregados autorizados para este ambiente. A coleta automática permanece desativada na TV e em produção; quando autorizada, exige origem explícita de recomendação nova na Home e >= 10 min reais sem buffering/espera, pausas, saltos, autoplay ou retomadas.",
  garantias: Object.freeze([
    "Nenhuma coleta automática foi ativada na TV nem em produção",
    "Nenhum algoritmo de recomendação sofreu alteração",
    "Nenhum user_id, perfil_id, titulo_id ou histórico individual é armazenado",
    "A métrica exige origem explícita de recomendação nova na Home e exclui buffering/espera, pausas, saltos/seek, autoplay e retomadas (599,9s não converte)",
    "O painel nunca exibe 0% falso quando não há dados autorizados",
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

function numeroFinitoPositivo(valor) {
  if (typeof valor === "boolean" || valor === null || valor === undefined || valor === "") return 0;
  const n = Number(valor);
  if (!Number.isFinite(n) || n <= 0) return 0;
  return n;
}

// Converte segundos para milissegundos inteiros SEM jamais arredondar para cima
// (ex.: 599.9s -> 599900ms, 599.9999s -> 599999ms < 600000ms; 600.0s -> 600000ms).
function segundosParaMsFloor(valor) {
  const s = numeroFinitoPositivo(valor);
  if (s <= 0) return 0;
  return Math.max(0, Math.floor(s * 1000 + 1e-9));
}

// Para descontos (pausa, buffering, espera, carregamento, salto, autoplay, retomada),
// nunca subestima fracoes de ms (evita promover 599.9996s para 600s).
function segundosParaMsCeil(valor) {
  const s = numeroFinitoPositivo(valor);
  if (s <= 0) return 0;
  return Math.max(0, Math.ceil(s * 1000 - 1e-9));
}

function lerPrimeiroCampoDefinido(obj, campos) {
  for (const campo of campos) {
    const v = obj[campo];
    if (v !== undefined && v !== null && v !== "") return v;
  }
  return undefined;
}

function segmentoExcluido(seg) {
  return (
    seg.real === false ||
    seg.autoplay === true ||
    seg.eh_autoplay === true ||
    seg.retomada === true ||
    seg.eh_retomada === true ||
    seg.pausado === true ||
    seg.pausa === true ||
    seg.buffering === true ||
    seg.espera === true ||
    seg.carregamento === true ||
    seg.salto === true ||
    seg.seek === true
  );
}

function extrairIntervaloExplicitoMs(seg, ehExcluido) {
  const iniSec = lerPrimeiroCampoDefinido(seg, ["inicio_seg", "inicio_s", "inicio", "start_seg", "start_s", "start"]);
  const fimSec = lerPrimeiroCampoDefinido(seg, ["fim_seg", "fim_s", "fim", "end_seg", "end_s", "end"]);
  if (iniSec !== undefined && fimSec !== undefined) {
    if (typeof iniSec === "boolean" || typeof fimSec === "boolean") {
      return { temIntervalo: true, intervalo: null };
    }
    const nIni = Number(iniSec);
    const nFim = Number(fimSec);
    if (!Number.isFinite(nIni) || !Number.isFinite(nFim) || nIni < 0 || nFim <= nIni) {
      return { temIntervalo: true, intervalo: null };
    }
    // Conservador para nunca inflar tempo assistido:
    // - reproducao real: inicio com ceil, fim com floor
    // - intervalo excluido (pausa/buffering/espera/etc.): inicio com floor, fim com ceil
    const iniMs = ehExcluido
      ? Math.max(0, Math.floor(nIni * 1000 + 1e-9))
      : Math.max(0, Math.ceil(nIni * 1000 - 1e-9));
    const fimMs = ehExcluido
      ? Math.max(0, Math.ceil(nFim * 1000 - 1e-9))
      : Math.max(0, Math.floor(nFim * 1000 + 1e-9));
    return { temIntervalo: true, intervalo: fimMs > iniMs ? [iniMs, fimMs] : null };
  }

  const iniMsVal = lerPrimeiroCampoDefinido(seg, ["inicio_ms", "start_ms"]);
  const fimMsVal = lerPrimeiroCampoDefinido(seg, ["fim_ms", "end_ms"]);
  if (iniMsVal !== undefined && fimMsVal !== undefined) {
    if (typeof iniMsVal === "boolean" || typeof fimMsVal === "boolean") {
      return { temIntervalo: true, intervalo: null };
    }
    const nIni = Number(iniMsVal);
    const nFim = Number(fimMsVal);
    if (!Number.isFinite(nIni) || !Number.isFinite(nFim) || nIni < 0 || nFim <= nIni) {
      return { temIntervalo: true, intervalo: null };
    }
    const iniMs = ehExcluido
      ? Math.max(0, Math.floor(nIni + 1e-9))
      : Math.max(0, Math.ceil(nIni - 1e-9));
    const fimMs = ehExcluido
      ? Math.max(0, Math.ceil(nFim - 1e-9))
      : Math.max(0, Math.floor(nFim + 1e-9));
    return { temIntervalo: true, intervalo: fimMs > iniMs ? [iniMs, fimMs] : null };
  }

  return { temIntervalo: false, intervalo: null };
}

function duracaoSegmentoSemIntervaloMs(seg) {
  const segDireto = lerPrimeiroCampoDefinido(seg, ["segundos", "duracao_seg", "duracao_s"]);
  if (segDireto !== undefined) {
    return segundosParaMsFloor(segDireto);
  }
  const msDireto = lerPrimeiroCampoDefinido(seg, ["duracao_ms", "ms"]);
  if (msDireto !== undefined) {
    const n = numeroFinitoPositivo(msDireto);
    return n > 0 ? Math.floor(n + 1e-9) : 0;
  }
  return 0;
}

function consolidarIntervalosMs(lista) {
  if (!lista.length) return [];
  const ord = [...lista].sort((a, b) => a[0] - b[0] || a[1] - b[1]);
  const unidos = [[ord[0][0], ord[0][1]]];
  for (let i = 1; i < ord.length; i++) {
    const [ini, fim] = ord[i];
    const ult = unidos[unidos.length - 1];
    if (ini <= ult[1]) {
      if (fim > ult[1]) ult[1] = fim;
    } else {
      unidos.push([ini, fim]);
    }
  }
  return unidos;
}

function subtrairIntervalosMs(playUnidos, excluidosUnidos) {
  let totalMs = 0;
  let j = 0;
  for (const [pIni, pFim] of playUnidos) {
    let cursor = pIni;
    while (j < excluidosUnidos.length && excluidosUnidos[j][1] <= cursor) {
      j++;
    }
    let k = j;
    while (k < excluidosUnidos.length && excluidosUnidos[k][0] < pFim) {
      const [eIni, eFim] = excluidosUnidos[k];
      if (eIni > cursor) totalMs += eIni - cursor;
      if (eFim > cursor) cursor = eFim;
      if (cursor >= pFim) break;
      k++;
    }
    if (cursor < pFim) totalMs += pFim - cursor;
  }
  return totalMs;
}

// Verifica evidencia EXPLICITA de que a reproducao/escolha veio de uma
// recomendacao nova da Home (rejeita origem ausente/invalida, retomadas e autoplay).
export function ehEscolhaRecomendacaoNovaHome(rep) {
  if (!rep || typeof rep !== "object") return false;
  if (rep.eh_retomada === true || rep.retomada === true) return false;
  if (rep.eh_autoplay === true || rep.autoplay === true) return false;
  if (rep.eh_recomendacao_home === false || rep.recomendacao_nova === false) return false;

  const camposOrigem = [rep.origem, rep.origem_escolha, rep.origem_recomendacao]
    .filter((v) => v !== undefined);
  if (camposOrigem.length === 0) return false;
  for (const v of camposOrigem) {
    if (typeof v !== "string") return false;
    const norm = v.trim().toLowerCase();
    if (!ORIGENS_RECOMENDACAO_HOME_SET.has(norm)) return false;
  }

  const ehNovaExplicita =
    rep.recomendacao_nova === true ||
    rep.eh_retomada === false ||
    rep.retomada === false;
  if (!ehNovaExplicita) return false;

  return true;
}

// Calcula os milissegundos REAIS assistidos de uma escolha de recomendacao nova da Home:
// - exige origem explicita de recomendacao na Home e evidencia explicita de recomendacao nova
// - exclui retomadas e autoplay
// - no caminho de segmentos/intervalos: soma apenas trechos reais sem pausa, buffering, espera,
//   carregamento, salto/seek, autoplay ou retomada, sem jamais arredondar para cima
// - no caminho de tempo bruto: desconta pausas, buffering, espera, carregamento, saltos/seek,
//   autoplay e retomadas, sem jamais arredondar 599,9s para 600s
export function calcularMsReaisAssistidos(rep) {
  if (!ehEscolhaRecomendacaoNovaHome(rep)) return 0;

  const listaSegmentos = Array.isArray(rep.segmentos)
    ? rep.segmentos
    : Array.isArray(rep.intervalos)
      ? rep.intervalos
      : null;

  if (listaSegmentos) {
    const intervalosPlay = [];
    const intervalosExcluidos = [];
    const idsDuracaoVistos = new Set();
    let somaDuracaoMs = 0;

    for (const seg of listaSegmentos) {
      if (!seg || typeof seg !== "object") continue;
      const tipo = String(seg.tipo || "").trim().toLowerCase();
      const ehExcluido = segmentoExcluido(seg) || TIPOS_SEGMENTO_EXCLUIDO.has(tipo);
      const tipoPlayValido = !ehExcluido && (TIPOS_SEGMENTO_REAL.has(tipo) || (tipo === "" && seg.real === true));

      const { temIntervalo, intervalo } = extrairIntervaloExplicitoMs(seg, ehExcluido);
      if (temIntervalo) {
        if (intervalo) {
          if (ehExcluido) intervalosExcluidos.push(intervalo);
          else if (tipoPlayValido) intervalosPlay.push(intervalo);
        }
        continue;
      }

      if (!tipoPlayValido) continue;

      const idDup = lerPrimeiroCampoDefinido(seg, ["id", "segmento_id", "seq", "evento_id"]);
      if (idDup !== undefined) {
        const chaveDup = String(idDup);
        if (idsDuracaoVistos.has(chaveDup)) continue;
        idsDuracaoVistos.add(chaveDup);
      }
      somaDuracaoMs += duracaoSegmentoSemIntervaloMs(seg);
    }

    const playUnidos = consolidarIntervalosMs(intervalosPlay);
    const exclUnidos = consolidarIntervalosMs(intervalosExcluidos);
    const msIntervalos = subtrairIntervalosMs(playUnidos, exclUnidos);
    return Math.max(0, msIntervalos + somaDuracaoMs);
  }

  const brutoVal = lerPrimeiroCampoDefinido(rep, CAMPOS_TEMPO_BRUTO);
  const brutoMs = segundosParaMsFloor(brutoVal);
  if (brutoMs <= 0) return 0;

  let descontosMs = 0;
  for (const grupoAliases of GRUPOS_DESCONTO_BRUTO) {
    const val = lerPrimeiroCampoDefinido(rep, grupoAliases);
    if (val !== undefined) {
      descontosMs += segundosParaMsCeil(val);
    }
  }

  return Math.max(0, brutoMs - descontosMs);
}

// Calcula os segundos REAIS assistidos (precisao de ms, SEM Math.round para cima:
// 599.9s -> 599.9 < 600, NUNCA promovido a 600).
export function calcularSegundosReaisAssistidos(rep) {
  return calcularMsReaisAssistidos(rep) / 1000;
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
        : (s.reproducao ? [s.reproducao] : (s.escolha ? [s.escolha] : []));

    for (const rep of reproducoes) {
      if (calcularMsReaisAssistidos(rep) >= FAROL_MIN_MS_REAIS) {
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
  let bancoIndisponivel = !env?.DB;
  if (env?.DB) {
    try {
      const res = await env.DB.prepare(
        "SELECT dia, versao_recomendador, visitas_elegiveis, visitas_sucesso_10min, origem_agregado, atualizado_em " +
        `FROM ia_farol_visita_agregado WHERE ${conds.join(" AND ")} ORDER BY dia ASC, versao_recomendador ASC`
      ).bind(...binds).all();
      linhas = res?.results || [];
    } catch {
      linhas = [];
      bancoIndisponivel = true;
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
      banco_indisponivel: bancoIndisponivel,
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
    banco_indisponivel: false,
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
