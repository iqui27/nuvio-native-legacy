// Abas "TVs" e "Uso do app" do painel: o que o servidor ja guarda e nenhuma
// tela mostrava. So leitura agregada, sem coleta nova. Duas excecoes escrevem:
// correcoes conhecidas (farol_conhecido) e enquetes.
//
// PRIVACIDADE: daqui sai contagem. Nunca sai id de pessoa, nome de conta, de TV
// ou de titulo, texto de registro, voto individual nem segredo.
//
// Estas tabelas nao tem ambiente (dev/staging/prod): sao do app inteiro.
//
// Cada bloco le sozinho. Um bloco que falha vira "indisponivel" (banco fora) ou
// "sem_tabela" (migracao ainda nao aplicada), sem derrubar os outros e sem
// virar zero.

import { codigoRegistro, decodificarCodigo, FAROL_ID_MIN } from "./codigo.js";
import { FAROL_ASSISTENTE_DIA_GLOBAL } from "./farol-assistente.js";
import { tetoGlobalDia as tetoBuscaDia } from "./farol-busca.js";
import { codNativoOk, FAROL_DIA_GLOBAL } from "./farol.js";
import { tetoGlobalDia as tetoComporDia } from "./farolgosto.js";
import { sanitizarTextoSensivel } from "./ia-auditoria.js";
import { IA_DIA_GLOBAL, tetoGlobal } from "./ia-operacoes.js";
import { VAITOCAR_GLOBAL_HORA } from "./vtreg.js";

const DIA = 86400;
const DIAS_PERIODO = Object.freeze({ "7d": 7, "30d": 30 });
const RETENCAO_AUTO_DIAS = 4;
const REPO_ISSUES = "https://github.com/iqui27/nuvio-native-legacy/issues/";
const SEM_TABELA_RE = /no such (table|column)/i;
const AUTOMATICO = "(quando LIKE '%(auto)' OR quando LIKE '%(anterior)')";
const PRAZO_SAUDE_MS = 2500;

const todos = async (env, sql, ...v) => (await env.DB.prepare(sql).bind(...v).all()).results || [];
const um = async (env, sql, ...v) => (await env.DB.prepare(sql).bind(...v).first()) || {};
const num = (v) => Number(v) || 0;
const curto = (v, max = 48) => sanitizarTextoSensivel(v).slice(0, max);

async function bloco(ler) {
  try {
    return { status: "ok", ...(await ler()) };
  } catch (err) {
    return { status: SEM_TABELA_RE.test(String(err?.message || err)) ? "sem_tabela" : "indisponivel" };
  }
}

async function blocos(mapa) {
  const nomes = Object.keys(mapa);
  const lidos = await Promise.all(nomes.map((n) => bloco(mapa[n])));
  return Object.fromEntries(nomes.map((n, i) => [n, lidos[i]]));
}

// ---------- TVs ----------

async function totalReproducao(env, de, ate) {
  const r = await um(env,
    "SELECT SUM(n) AS total, SUM(CASE WHEN resultado = 'tocou' THEN n ELSE 0 END) AS tocou " +
    "FROM vaitocar WHERE dia >= ? AND dia < ?", de, ate);
  return { total: num(r.total), tocou: num(r.tocou) };
}

function janelaDias(agora, dias) {
  const ate = Math.floor(agora / DIA) + 1;
  return { de: ate - dias, ate, deAntes: ate - 2 * dias };
}

async function lerReproducao(env, agora, dias) {
  const { de, ate, deAntes } = janelaDias(agora, dias);
  const grupo = (colunas) => todos(env,
    `SELECT ${colunas}, SUM(n) AS total, SUM(CASE WHEN resultado = 'tocou' THEN n ELSE 0 END) AS tocou ` +
    `FROM vaitocar WHERE dia >= ? AND dia < ? GROUP BY ${colunas}`, de, ate);
  const [atual, anterior, plataformas, motivos, formatos, modelos] = await Promise.all([
    totalReproducao(env, de, ate),
    totalReproducao(env, deAntes, de),
    grupo("plataforma"),
    todos(env, "SELECT resultado, SUM(n) AS n FROM vaitocar WHERE dia >= ? AND dia < ? AND resultado <> 'tocou' " +
      "GROUP BY resultado ORDER BY n DESC", de, ate),
    grupo("container, video, hdr"),
    grupo("plataforma, modelo"),
  ]);
  const comFalha = (l) => ({ ...l, total: num(l.total), tocou: num(l.tocou), falhas: num(l.total) - num(l.tocou) });
  const piores = (linhas) => linhas.map(comFalha).filter((l) => l.falhas > 0)
    .sort((a, b) => b.falhas - a.falhas || b.total - a.total).slice(0, 8);
  return {
    ...atual,
    anterior,
    plataformas: plataformas.map(comFalha).sort((a, b) => b.total - a.total),
    motivos: motivos.map((m) => ({ resultado: m.resultado, n: num(m.n) })),
    formatos: piores(formatos),
    modelos: piores(modelos),
  };
}

async function lerVersoes(env, agora) {
  const linhas = await todos(env,
    "SELECT versao, plataforma, COUNT(DISTINCT pessoa) AS contas FROM registro " +
    `WHERE criado >= ? AND pessoa NOT LIKE 'arranque:%' AND ${AUTOMATICO} ` +
    "GROUP BY versao, plataforma ORDER BY contas DESC LIMIT 20", agora - RETENCAO_AUTO_DIAS * DIA);
  return {
    dias: RETENCAO_AUTO_DIAS,
    itens: linhas.map((l) => ({ versao: curto(l.versao), plataforma: curto(l.plataforma), contas: num(l.contas) })),
  };
}

async function lerArranques(env, agora, dias) {
  const linhas = await todos(env,
    "SELECT versao, plataforma, COUNT(*) AS n, MAX(criado) AS ultimo FROM registro " +
    "WHERE criado >= ? AND pessoa LIKE 'arranque:%' GROUP BY versao, plataforma ORDER BY n DESC", agora - dias * DIA);
  return {
    total: linhas.reduce((s, l) => s + num(l.n), 0),
    itens: linhas.slice(0, 10).map((l) => ({
      versao: curto(l.versao), plataforma: curto(l.plataforma), n: num(l.n), ultimo: num(l.ultimo),
    })),
  };
}

async function lerManuais(env, agora, dias) {
  const onde = `FROM registro WHERE criado >= ? AND pessoa NOT LIKE 'arranque:%' AND NOT ${AUTOMATICO}`;
  const [t, linhas] = await Promise.all([
    um(env, `SELECT COUNT(*) AS n ${onde}`, agora - dias * DIA),
    todos(env, `SELECT id, versao, plataforma, criado ${onde} ORDER BY criado DESC, id DESC LIMIT 8`, agora - dias * DIA),
  ]);
  return {
    total: num(t.n),
    itens: linhas.map((l) => ({
      codigo: codigoRegistro(l.id), versao: curto(l.versao), plataforma: curto(l.plataforma), criado: num(l.criado),
    })),
  };
}

async function lerErrosFarol(env, agora, dias) {
  const linhas = await todos(env,
    "SELECT codigo, plataforma, COUNT(DISTINCT pessoa_h) AS contas, SUM(vezes) AS vezes, MAX(criado) AS ultimo " +
    "FROM farol_registro WHERE criado >= ? GROUP BY codigo, plataforma ORDER BY contas DESC, vezes DESC LIMIT 12",
    agora - dias * DIA);
  return {
    itens: linhas.map((l) => ({
      codigo: curto(l.codigo), plataforma: curto(l.plataforma),
      contas: num(l.contas), vezes: num(l.vezes), ultimo: num(l.ultimo),
    })),
  };
}

// A triagem grava uma linha por rodada: vale a mais nova de cada padrao.
async function lerTriagem(env, agora) {
  const linhas = await todos(env,
    "SELECT t.padrao, t.versao, t.plataforma, t.ocorrencias, t.pessoas, t.issue, t.estado, t.criado FROM triagem t " +
    "JOIN (SELECT MAX(id) AS id FROM triagem GROUP BY padrao, plataforma) u ON u.id = t.id " +
    "WHERE t.criado >= ? ORDER BY CASE t.estado WHEN 'regrediu' THEN 0 WHEN 'novo' THEN 1 WHEN 'conhecido' THEN 2 ELSE 3 END, " +
    "t.pessoas DESC, t.id DESC", agora - 30 * DIA);
  return {
    regressoes: linhas.filter((l) => l.estado === "regrediu").length,
    ultima_rodada: linhas.reduce((m, l) => Math.max(m, num(l.criado)), 0),
    itens: linhas.slice(0, 15).map((l) => ({
      padrao: curto(l.padrao, 160),
      versao: curto(l.versao),
      plataforma: curto(l.plataforma),
      ocorrencias: num(l.ocorrencias),
      pessoas: num(l.pessoas),
      estado: curto(l.estado),
      issue: Number.isInteger(l.issue) && l.issue > 0 ? { numero: l.issue, url: REPO_ISSUES + l.issue } : null,
    })),
  };
}

const lerConhecidos = async (env) => ({
  itens: await todos(env,
    "SELECT id, fp IS NOT NULL AS por_impressao, codigo, plataforma, so_maior, estado, versao, nota_pt, nota_en " +
    "FROM farol_conhecido ORDER BY id DESC LIMIT 100"),
});

export async function obterTvs(env, { periodo = "7d", agora }) {
  const dias = DIAS_PERIODO[periodo] || 7;
  const lidos = await blocos({
    reproducao: () => lerReproducao(env, agora, dias),
    versoes: () => lerVersoes(env, agora),
    arranques: () => lerArranques(env, agora, dias),
    manuais: () => lerManuais(env, agora, dias),
    erros: () => lerErrosFarol(env, agora, dias),
    triagem: () => lerTriagem(env, agora),
    conhecidos: () => lerConhecidos(env),
  });
  return { periodo: DIAS_PERIODO[periodo] ? periodo : "7d", ...lidos };
}

// Codigo de 6 caracteres que a pessoa dita. Devolve so de onde veio o registro:
// o texto dele pode ter dado pessoal e continua fora do painel.
export async function consultarCodigo(env, codigo) {
  const id = decodificarCodigo(codigo);
  if (!id) return { ok: false, status: 400, erro: "codigo_invalido" };
  const base = { codigo: codigoRegistro(id) };
  if (id >= FAROL_ID_MIN) {
    const r = await env.DB.prepare("SELECT criado, versao, plataforma, codigo, vezes FROM farol_registro WHERE id = ?").bind(id).first();
    if (!r) return { ok: false, status: 404, erro: "codigo_nao_encontrado" };
    return { ok: true, registro: { ...base, tipo: "farol", criado: num(r.criado), versao: curto(r.versao), plataforma: curto(r.plataforma), erro: curto(r.codigo), vezes: num(r.vezes) } };
  }
  const r = await env.DB.prepare(
    `SELECT criado, versao, plataforma, LENGTH(texto) AS tamanho, pessoa LIKE 'arranque:%' AS arranque, ${AUTOMATICO} AS automatico ` +
    "FROM registro WHERE id = ?").bind(id).first();
  if (!r) return { ok: false, status: 404, erro: "codigo_nao_encontrado" };
  return {
    ok: true,
    registro: {
      ...base,
      tipo: r.arranque ? "arranque" : r.automatico ? "automatico" : "manual",
      criado: num(r.criado), versao: curto(r.versao), plataforma: curto(r.plataforma), tamanho: num(r.tamanho),
    },
  };
}

// ---------- Correcoes conhecidas (aparecem na TV junto do erro) ----------

export const PLATAFORMAS_FAROL = Object.freeze(["webos", "tizen_wgt", "tizen_tpk", "android", "outra"]);
const ESTADOS = new Set(["corrigido", "conhecido", "contorno"]);
export const NOTA_MAX_BYTES = 200;   // a TV guarda ate 255 (farolenvio.h)
const bytes = (s) => new TextEncoder().encode(s).length;
const textoLimpo = (v) => (typeof v === "string" ? v.replace(/\s+/g, " ").trim() : "");
const temControle = (v) => /[\u0000-\u001f\u007f]/.test(v);

export async function criarConhecido(env, corpo) {
  const codigo = textoLimpo(corpo?.codigo).toLowerCase();
  const plataforma = textoLimpo(corpo?.plataforma);
  const estado = textoLimpo(corpo?.estado);
  const versao = textoLimpo(corpo?.versao);
  const nota_pt = textoLimpo(corpo?.nota_pt), nota_en = textoLimpo(corpo?.nota_en);
  const vazio = corpo?.so_maior === undefined || corpo?.so_maior === null || corpo?.so_maior === "";
  const so_maior = vazio ? null : Number(corpo.so_maior);
  const recusar = (erro) => ({ ok: false, status: 400, erro });
  if (!codNativoOk(codigo)) return recusar("codigo_erro_invalido");
  if (!PLATAFORMAS_FAROL.includes(plataforma)) return recusar("plataforma_invalida");
  if (!ESTADOS.has(estado)) return recusar("situacao_invalida");
  if (so_maior !== null && !(Number.isInteger(so_maior) && so_maior >= 0 && so_maior <= 99)) return recusar("so_maior_invalido");
  if (versao ? !/^\d{1,3}(\.\d{1,3}){2,3}$/.test(versao) : estado === "corrigido") return recusar("versao_correcao_invalida");
  if (Boolean(nota_pt) !== Boolean(nota_en) || (estado === "contorno" && !nota_pt)) return recusar("nota_incompleta");
  if ([nota_pt, nota_en].some((n) => bytes(n) > NOTA_MAX_BYTES || temControle(n))) return recusar("nota_longa");
  const linha = { codigo, plataforma, so_maior, estado, versao, nota_pt, nota_en };
  const r = await env.DB.prepare(
    "INSERT INTO farol_conhecido (fp, codigo, plataforma, so_maior, estado, versao, nota_pt, nota_en) " +
    "SELECT NULL, ?1, ?2, ?3, ?4, ?5, ?6, ?7 WHERE NOT EXISTS (SELECT 1 FROM farol_conhecido " +
    "WHERE fp IS NULL AND codigo = ?1 AND plataforma = ?2 AND so_maior IS ?3)"
  ).bind(codigo, plataforma, so_maior, estado, versao, nota_pt, nota_en).run();
  if (!r?.meta?.changes) return { ok: false, status: 409, erro: "correcao_ja_existe" };
  return { ok: true, conhecido: linha };
}

export async function removerConhecido(env, id) {
  if (!/^\d{1,12}$/.test(String(id))) return { ok: false, status: 400, erro: "id_invalido" };
  const linha = await env.DB.prepare(
    "DELETE FROM farol_conhecido WHERE id = ? RETURNING codigo, plataforma, so_maior, estado, versao, nota_pt, nota_en"
  ).bind(Number(id)).first();
  return linha ? { ok: true, conhecido: { ...linha } } : { ok: false, status: 404, erro: "correcao_nao_encontrada" };
}

// ---------- Uso do app ----------

async function lerPessoas(env, agora) {
  const r = await um(env,
    "SELECT COUNT(*) AS total, SUM(visto >= ?1) AS dia, SUM(visto >= ?2) AS semana, SUM(visto >= ?3) AS mes, " +
    "SUM(criado >= ?2) AS novas_semana, SUM(criado >= ?4 AND criado < ?2) AS novas_semana_anterior FROM pessoa",
    agora - DIA, agora - 7 * DIA, agora - 30 * DIA, agora - 14 * DIA);
  return Object.fromEntries(["total", "dia", "semana", "mes", "novas_semana", "novas_semana_anterior"].map((k) => [k, num(r[k])]));
}

async function lerCompanion(env, agora) {
  const [tv, cel, aviso] = await Promise.all([
    um(env, "SELECT COUNT(*) AS total, SUM(criado >= ?) AS novas FROM companion_tv", agora - 7 * DIA),
    um(env, "SELECT SUM(estado = 'ativo') AS ativos, SUM(estado = 'pendente') AS pendentes, " +
      "SUM(estado = 'ativo' AND visto_em >= ?) AS usados FROM companion_dispositivo WHERE revogado = 0", agora - 7 * DIA),
    um(env, "SELECT COUNT(*) AS n FROM companion_push p JOIN companion_dispositivo d " +
      "ON d.tv_id = p.tv_id AND d.cel_id = p.cel_id WHERE d.revogado = 0 AND d.estado = 'ativo'"),
  ]);
  return {
    tvs: num(tv.total), tvs_novas_semana: num(tv.novas), celulares: num(cel.ativos),
    celulares_pendentes: num(cel.pendentes), celulares_usados_semana: num(cel.usados), com_avisos: num(aviso.n),
  };
}

async function lerJuntos(env, agora) {
  const [salas, conv] = await Promise.all([
    um(env, "SELECT COUNT(*) AS n FROM sala WHERE expira > ?", agora),
    um(env, "SELECT COUNT(*) AS total, SUM(c.estado = 1) AS aceitos, SUM(c.estado = 2) AS recusados " +
      "FROM convite c JOIN sala s ON s.id = c.sala WHERE s.expira > ?", agora),
  ]);
  return { salas: num(salas.n), convites: num(conv.total), aceitos: num(conv.aceitos), recusados: num(conv.recusados) };
}

const lerGrupo = async (env, agora) => ({
  rodadas: num((await um(env, "SELECT COUNT(*) AS n FROM grupo_rodada WHERE expira > ? AND estado <> 'encerrada'", agora)).n),
});

const lerDiario = async (env) => ({
  perfis: num((await um(env, "SELECT COUNT(*) AS n FROM diario_rev")).n),
});

async function lerResenhas(env, agora) {
  const r = await um(env, "SELECT COUNT(*) AS total, SUM(criado >= ?) AS semana FROM resenha", agora - 7 * DIA);
  return { total: num(r.total), semana: num(r.semana) };
}

async function lerRecomendacoes(env, agora) {
  const r = await um(env, "SELECT COUNT(*) AS semana, SUM(aberto = 1) AS abertas FROM rec WHERE criado >= ?", agora - 7 * DIA);
  return { semana: num(r.semana), abertas: num(r.abertas) };
}

const lerContatos = async (env) => ({
  perfis: num((await um(env, "SELECT COUNT(DISTINCT a) AS n FROM contato")).n),
});

async function lerLogin(env, agora) {
  const r = await um(env, "SELECT SUM(verif) AS verif, SUM(recusa) AS recusa, SUM(local) AS local, SUM(assinatura) AS assinatura " +
    "FROM ident_hora WHERE hora >= ?", agora - DIA);
  return { aceitos: num(r.verif) + num(r.local) + num(r.assinatura), verificados: num(r.verif), recusados: num(r.recusa) };
}

// Tetos do dia (e da hora, no registro de reproducao) do servidor inteiro.
function tetos(env) {
  const ia = tetoGlobal(env, IA_DIA_GLOBAL);
  const dia = Number(env?.FAROL_LLM_DIA_MAX);
  return [
    ["farol_busca:dia", "busca", tetoBuscaDia(env), DIA],
    ["farol_assist:dia", "assistente", Number.isInteger(dia) && dia > 0 ? dia : FAROL_ASSISTENTE_DIA_GLOBAL, DIA],
    ["farol_llm:dia", "home", tetoComporDia(env), DIA],
    ["ia_fontes:dia", "fontes", ia, DIA],
    ["ia_legenda:dia", "legendas", ia, DIA],
    ["ia_traduzir:dia", "traducao", ia, DIA],
    ["farol:dia", "erros", FAROL_DIA_GLOBAL, DIA],
    ["vaitocar:global", "reproducao", VAITOCAR_GLOBAL_HORA, 3600],
  ];
}

async function lerCotas(env, agora) {
  const lista = tetos(env);
  const linhas = await todos(env, `SELECT chave, janela, n FROM limite WHERE chave IN (${lista.map(() => "?").join(", ")})`,
    ...lista.map(([chave]) => chave));
  const porChave = new Map(linhas.map((l) => [l.chave, l]));
  return {
    itens: lista.map(([chave, id, teto, janela]) => {
      const l = porChave.get(chave);
      const usado = l && num(l.janela) === Math.floor(agora / janela) ? Math.min(num(l.n), teto) : 0;
      return { id, usado, teto, por: janela === DIA ? "dia" : "hora", pct: (usado / teto) * 100 };
    }),
  };
}

async function sondar(ligacao, endereco) {
  if (!ligacao) return { estado: "nao_configurado" };
  let relogio;
  try {
    const prazo = new Promise((_, recusar) => { relogio = setTimeout(() => recusar(new Error("prazo")), PRAZO_SAUDE_MS); });
    const r = await Promise.race([ligacao.fetch(endereco), prazo]);
    if (!r.ok) return { estado: "fora" };
    const corpo = await r.json().catch(() => null);
    return { estado: "no_ar", commit: /^[0-9a-f]{7,40}$/i.test(corpo?.commit || "") ? corpo.commit.slice(0, 7) : "" };
  } catch {
    return { estado: "fora" };
  } finally {
    clearTimeout(relogio);
  }
}

async function lerServicos(env) {
  const [juntos, tv] = await Promise.all([
    sondar(env.JUNTOS, "https://nuvio-juntos/saude"),
    sondar(env.TV, "https://nuvio-tv/tv/"),
  ]);
  return { itens: [{ id: "juntos", ...juntos }, { id: "tv", ...tv }] };
}

export async function listarEnquetes(env, agora) {
  const [enquetes, votos, saidas] = await Promise.all([
    todos(env, "SELECT id, pergunta, inicio, fim, ativa FROM enquete ORDER BY inicio DESC, id LIMIT 10"),
    todos(env, "SELECT o.enquete, o.idx, o.texto, COUNT(v.pessoa) AS votos FROM enquete_opcao o " +
      "LEFT JOIN enquete_voto v ON v.enquete = o.enquete AND v.opcao = o.idx " +
      "WHERE o.enquete IN (SELECT id FROM enquete ORDER BY inicio DESC, id LIMIT 10) " +
      "GROUP BY o.enquete, o.idx, o.texto ORDER BY o.idx"),
    um(env, "SELECT COUNT(*) AS n FROM enquete_optout"),
  ]);
  // A TV mostra uma por vez: a aberta mais recente (mesma ordem de enquete.js).
  const naTv = enquetes.find((e) => e.ativa && e.inicio <= agora && e.fim > agora);
  return {
    sem_enquetes: num(saidas.n),
    itens: enquetes.map((e) => {
      const opcoes = votos.filter((v) => v.enquete === e.id).map((v) => ({ idx: v.idx, texto: v.texto, votos: num(v.votos) }));
      const aberta = Boolean(e.ativa) && e.fim > agora;
      return {
        id: e.id, pergunta: e.pergunta, inicio: e.inicio, fim: e.fim,
        situacao: !aberta ? "encerrada" : e === naTv ? "na_tv" : e.inicio > agora ? "agendada" : "escondida",
        total: opcoes.reduce((s, o) => s + o.votos, 0),
        opcoes,
      };
    }),
  };
}

export async function criarEnquete(env, corpo, agora, id = `painel-${crypto.randomUUID().slice(0, 18)}`) {
  const recusar = (erro) => ({ ok: false, status: 400, erro });
  const pergunta = textoLimpo(corpo?.pergunta);
  const opcoes = (Array.isArray(corpo?.opcoes) ? corpo.opcoes : []).map(textoLimpo).filter(Boolean);
  const dias = Number(corpo?.dias);
  if (!pergunta || bytes(pergunta) > 159 || temControle(pergunta)) return recusar("pergunta_invalida");
  if (opcoes.length < 2 || opcoes.length > 3) return recusar("opcoes_quantidade");
  if (opcoes.some((o) => bytes(o) > 63 || temControle(o))) return recusar("opcao_longa");
  if (new Set(opcoes.map((o) => o.toLowerCase())).size !== opcoes.length) return recusar("opcoes_repetidas");
  if (!Number.isInteger(dias) || dias < 1 || dias > 60) return recusar("prazo_invalido");
  const fim = agora + dias * DIA;
  await env.DB.batch([
    env.DB.prepare("INSERT INTO enquete (id, pergunta, arte, inicio, fim, ativa) VALUES (?, ?, '', ?, ?, 1)").bind(id, pergunta, agora, fim),
    ...opcoes.map((texto, i) => env.DB.prepare("INSERT INTO enquete_opcao (enquete, idx, texto) VALUES (?, ?, ?)").bind(id, i + 1, texto)),
  ]);
  return { ok: true, enquete: { id, pergunta, opcoes, inicio: agora, fim } };
}

export async function encerrarEnquete(env, id, agora) {
  const e = await env.DB.prepare("UPDATE enquete SET ativa = 0 WHERE id = ? AND ativa = 1 AND fim > ? RETURNING id, pergunta").bind(String(id), agora).first();
  return e ? { ok: true, enquete: { ...e } } : { ok: false, status: 404, erro: "enquete_nao_aberta" };
}

export async function obterUso(env, { agora }) {
  return blocos({
    pessoas: () => lerPessoas(env, agora),
    companion: () => lerCompanion(env, agora),
    juntos: () => lerJuntos(env, agora),
    grupo: () => lerGrupo(env, agora),
    diario: () => lerDiario(env),
    resenhas: () => lerResenhas(env, agora),
    recomendacoes: () => lerRecomendacoes(env, agora),
    contatos: () => lerContatos(env),
    enquetes: () => listarEnquetes(env, agora),
    login: () => lerLogin(env, agora),
    cotas: () => lerCotas(env, agora),
    servicos: () => lerServicos(env),
  });
}

// ---------- "Precisa de voce" ----------

// Leitura enxuta para a faixa da Visao Geral: so o que decide se ha pendencia.
export async function obterAlertasOperacao(env, { agora }) {
  const { de, ate, deAntes } = janelaDias(agora, 7);
  return blocos({
    reproducao: async () => ({
      atual: await totalReproducao(env, de, ate),
      anterior: await totalReproducao(env, deAntes, de),
    }),
    arranques: () => lerArranques(env, agora, 7),
    triagem: async () => {
      const t = await lerTriagem(env, agora);
      return { regressoes: t.regressoes, padroes: t.itens.filter((i) => i.estado === "regrediu").map((i) => i.padrao) };
    },
    login: () => lerLogin(env, agora),
    cotas: async () => ({ itens: (await lerCotas(env, agora)).itens.filter((c) => c.pct >= 80) }),
    servicos: async () => ({ itens: (await lerServicos(env)).itens.filter((s) => s.estado === "fora") }),
  });
}
