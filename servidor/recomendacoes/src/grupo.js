// ESCOLHER EM GRUPO ("Deck de votacao", Onda 5). Tabelas: migracao-026-grupo.sql.
// O estado ao vivo da votacao (cartas, votos secretos, desempate, sorteio justo)
// vive no Durable Object `Grupo` em `nuvio-juntos`; aqui ficam a criacao da rodada
// no D1, regras de bloqueio/infantil e emissao dos bilhetes HMAC assinados.
//
//   POST /v1/grupo                cria rodada -> { id, codigo, bilhete, ws, web }
//   POST /v1/grupo/entrar         { codigo } | { id } -> { id, codigo, bilhete, ws, resumo }
//   POST /v1/grupo/fim            { id } (so anfitriao apaga/encerra)
//   POST /v1/grupo/celular/entrar (publica, antes do Bearer) -> { ok: 1, id, codigo, pessoaId, nome, bilhete, ws }
import { assinar, nonce } from "../../juntos/src/bilhete.js";
import { autenticarCelular, resolverPessoaCompanion } from "./companion.js";
import { limparNome } from "./social.js";

const ID_HEX_32 = /^[0-9a-f]{32}$/;
const RODADA_TTL = 4 * 3600;
const BILHETE_TV_S = 120;
const BILHETE_CEL_S = 3600;
const PILHA_MAX = 20;
const PILHA_BILHETE_MAX = 12;
const BILHETE_CARGA_MAX_BYTES = 2900; // garante bilhete b64url + assinatura <= 4096 bytes
const TIPOS_FILTRO = new Set(["todos", "filmes", "series"]);
const DURS_FILTRO = new Set(["qualquer", "curto", "maratona"]);

const contaDe = (id) => String(id || "").replace(/^(nuvio:[^:]+):\d{1,2}$/, "$1");

const hex = (n) => [...crypto.getRandomValues(new Uint8Array(n))]
  .map((b) => b.toString(16).padStart(2, "0")).join("");

// 6 digitos numericos uniformes por rejeicao (sem vies de modulo).
function codigo6() {
  for (;;) {
    const [v] = crypto.getRandomValues(new Uint32Array(1));
    if (v < 4294000000) return String(v % 1000000).padStart(6, "0");
  }
}

function normalizarCodigo(raw) {
  if (typeof raw === "number" && Number.isInteger(raw) && raw >= 0 && raw <= 999999) {
    return String(raw).padStart(6, "0");
  }
  if (typeof raw !== "string") return "";
  const limpo = raw.replace(/[\s-]/g, "");
  return /^\d{6}$/.test(limpo) ? limpo : "";
}

function limparTextoSimples(s, max) {
  return String(s == null ? "" : s).replace(/[\u0000-\u001f\u007f]/g, " ").replace(/\s+/g, " ").trim().slice(0, max);
}

function noStore(resp) {
  resp.headers.set("cache-control", "no-store");
  return resp;
}

const tabelaGrupoAusente = (err) =>
  /no such table:\s*grupo_rodada/i.test(String(err?.message || err?.cause?.message || err || ""));
const tabelaInfAusente = (err) =>
  /no such table:\s*sala_infantil/i.test(String(err?.message || err?.cause?.message || err || ""));

const juntosBase = (env) => String(env?.JUNTOS_URL || "").trim().replace(/\/+$/, "");

function enderecos(env, codigo = "") {
  const base = juntosBase(env);
  if (!base) return null;
  return {
    ws: base.replace(/^http/, "ws") + "/grupo/ws",
    ...(codigo ? { web: `${base}/g/${codigo}` } : {}),
  };
}

function limparFiltros(raw) {
  if (!raw || typeof raw !== "object" || Array.isArray(raw)) return {};
  const out = {};
  if (typeof raw.tipo === "string" && TIPOS_FILTRO.has(raw.tipo)) out.tipo = raw.tipo;
  const durRaw = raw.dur !== undefined ? raw.dur : raw.duracao;
  if (typeof durRaw === "string" && DURS_FILTRO.has(durRaw)) {
    out[raw.dur !== undefined ? "dur" : "duracao"] = durRaw;
  }
  if (Array.isArray(raw.climas)) {
    out.climas = raw.climas
      .filter((x) => typeof x === "string")
      .map((x) => limparTextoSimples(x, 32))
      .filter(Boolean)
      .slice(0, 8);
  }
  return out;
}

function limparCarta(c) {
  if (!c || typeof c !== "object" || Array.isArray(c)) return null;
  const imdb = typeof c.imdb === "string" ? c.imdb.trim() : "";
  if (!/^(?:tt\d{1,10}|tmdb:\d{1,10})$/.test(imdb)) return null;
  const titulo = limparTextoSimples(c.titulo, 120);
  if (!titulo) return null;
  const out = { imdb, titulo };
  if (Number.isInteger(c.ano) && c.ano >= 1880 && c.ano <= 2100) out.ano = c.ano;
  else if (typeof c.ano === "string" && /^\d{4}$/.test(c.ano.trim())) out.ano = parseInt(c.ano.trim(), 10);
  const durLabel = limparTextoSimples(c.durLabel ?? c.dur, 32);
  if (durLabel) out.durLabel = durLabel;
  const generos = limparTextoSimples(c.generos, 64);
  if (generos) out.generos = generos;
  if (typeof c.poster === "string" && /^https:\/\//.test(c.poster)) out.poster = c.poster.slice(0, 512);
  const motivo = limparTextoSimples(c.motivo, 120);
  if (motivo) out.motivo = motivo;
  const notaStr = limparTextoSimples(c.notaStr ?? (c.nota !== undefined ? String(c.nota) : ""), 16);
  if (notaStr) out.notaStr = notaStr;
  return out;
}

function limparPilha(raw) {
  if (!Array.isArray(raw)) return [];
  const vistos = new Set();
  const out = [];
  for (const c of raw) {
    if (out.length >= PILHA_MAX) break;
    const limpa = limparCarta(c);
    if (!limpa || vistos.has(limpa.imdb)) continue;
    vistos.add(limpa.imdb);
    out.push(limpa);
  }
  return out;
}

function lerJson(raw, padrao) {
  try {
    const v = JSON.parse(raw || "");
    return v && typeof v === "object" ? v : padrao;
  } catch {
    return padrao;
  }
}

function ajustarCfgParaBilhete(baseCarga, cfg) {
  const pilhaCfg = Array.isArray(cfg.pilha) ? cfg.pilha.slice(0, PILHA_BILHETE_MAX) : [];
  let atual = { ...cfg, pilha: pilhaCfg };
  const cabe = (c) => JSON.stringify({ v: 1, ...baseCarga, cfg: c }).length <= BILHETE_CARGA_MAX_BYTES;
  if (cabe(atual)) return atual;
  // Remove campos longos opcionais da pilha do bilhete antes de cortar cartas.
  atual = {
    ...atual,
    pilha: atual.pilha.map(({ imdb, titulo, ano, durLabel, generos, notaStr }) => ({
      imdb, titulo, ...(ano ? { ano } : {}), ...(durLabel ? { durLabel } : {}),
      ...(generos ? { generos } : {}), ...(notaStr ? { notaStr } : {}),
    })),
  };
  while (atual.pilha.length > 0 && !cabe(atual)) {
    atual.pilha = atual.pilha.slice(0, atual.pilha.length - 1);
  }
  return atual;
}

async function marcarInfantil(env, quem, inf, t) {
  try {
    if (inf) {
      await env.DB.prepare(
        "INSERT INTO sala_infantil (pessoa, visto) VALUES (?, ?) " +
        "ON CONFLICT(pessoa) DO UPDATE SET visto = excluded.visto"
      ).bind(quem.id, t).run();
    } else {
      await env.DB.prepare("DELETE FROM sala_infantil WHERE pessoa = ?").bind(quem.id).run();
    }
  } catch (err) {
    if (!tabelaInfAusente(err)) throw err;
  }
}

async function ehInfantil(env, pessoa) {
  try {
    const r = await env.DB.prepare("SELECT 1 FROM sala_infantil WHERE pessoa = ?").bind(pessoa).first();
    return !!r;
  } catch (err) {
    if (tabelaInfAusente(err)) return false;
    throw err;
  }
}

const variantesPrimario = (id) => {
  const s = String(id || "");
  const m = /^(nuvio:[^:]+):1$/.exec(s);
  return m ? [s, m[1]] : [s];
};

// `outro` e conhecido da CONTA de `eu`: perfil da mesma conta, ou amigo
// confirmado de um perfil adulto (sem marca de infantil) da mesma conta.
async function conhecido(env, eu, outro) {
  if (contaDe(eu) === contaDe(outro)) return true;
  const c = contaDe(eu);
  const alvos = variantesPrimario(outro);
  const marcas = alvos.map(() => "?").join(",");
  try {
    const r = await env.DB.prepare(
      `SELECT 1 FROM contato k WHERE k.b IN (${marcas}) AND (k.a = ? OR k.a GLOB ?) ` +
      "AND NOT EXISTS (SELECT 1 FROM sala_infantil i WHERE i.pessoa = k.a) LIMIT 1"
    ).bind(...alvos, c, c + ":*").first();
    return !!r;
  } catch (err) {
    if (!tabelaInfAusente(err)) throw err;
    const r = await env.DB.prepare(
      `SELECT 1 FROM contato k WHERE k.b IN (${marcas}) AND (k.a = ? OR k.a GLOB ?) LIMIT 1`
    ).bind(...alvos, c, c + ":*").first();
    return !!r;
  }
}

async function bloqueado(env, a, b) {
  const va = variantesPrimario(a);
  const vb = variantesPrimario(b);
  const ma = va.map(() => "?").join(",");
  const mb = vb.map(() => "?").join(",");
  return env.DB.prepare(
    `SELECT 1 FROM bloqueio WHERE (quem IN (${ma}) AND alvo IN (${mb})) OR (quem IN (${mb}) AND alvo IN (${ma})) LIMIT 1`
  ).bind(...va, ...vb, ...vb, ...va).first();
}

async function pessoaPub(env, id) {
  const p = await env.DB.prepare("SELECT nome, avatar FROM pessoa WHERE id = ?").bind(id).first();
  return { id, nome: p?.nome || "", av: p?.avatar || "" };
}

async function rodadaViva(env, onde, valor, t) {
  return env.DB.prepare(
    `SELECT * FROM grupo_rodada WHERE ${onde} = ? AND expira > ? AND estado <> 'encerrada'`
  ).bind(valor, t).first();
}

async function assinarBilheteAnfitriao(env, { id, codigo, filtros, pilha, quem, inf, t }) {
  const baseCarga = {
    tipo: "grupo",
    grupoId: id,
    codigo,
    pessoa: quem.id,
    nome: quem.nome || "",
    papel: "anfitriao",
    ...(inf ? { inf: 1 } : {}),
    exp: t + BILHETE_TV_S,
    n: nonce(),
  };
  const cfg = ajustarCfgParaBilhete(baseCarga, { codigo, filtros, pilha, ...(inf ? { inf: 1 } : {}) });
  return assinar(env.SALA_SEGREDO, { ...baseCarga, cfg });
}

// --- Rota publica para celular / QR (antes do Bearer da TV) ------------------

export async function rotaGrupoPublica(rota, req, env, h, limitar) {
  if (rota !== "/v1/grupo/celular/entrar") return null;
  if (req.method !== "POST") return noStore(h.erro("metodo nao suportado", 405));

  const end = enderecos(env);
  if (!env?.SALA_SEGREDO || !end) return noStore(h.erro("grupo indisponivel", 503));

  const cru = await h.corpoLimitado(req, 2048);
  if (cru == null) return noStore(h.erro("corpo grande", 413));
  let corpo;
  try {
    corpo = JSON.parse(cru || "{}");
    if (!corpo || typeof corpo !== "object" || Array.isArray(corpo)) {
      return noStore(h.erro("json invalido", 400));
    }
  } catch {
    return noStore(h.erro("json invalido", 400));
  }

  const ip = req.headers.get("cf-connecting-ip") || "0.0.0.0";
  const t = h.agora();
  if (!(await limitar(env, `grupo-cel:${ip}`, 20, 600, t))) {
    return noStore(h.erro("limite", 429));
  }

  const codigo = normalizarCodigo(corpo?.codigo);
  if (!codigo) return noStore(h.erro("codigo invalido", 400));

  try {
    const g = await rodadaViva(env, "codigo", codigo, t);
    if (!g) return noStore(h.erro("grupo desconhecido", 404));

    const temCreds = corpo?.tvId !== undefined && corpo?.tvId !== ""
      || corpo?.celId !== undefined && corpo?.celId !== ""
      || corpo?.celSegredo !== undefined && corpo?.celSegredo !== "";

    let pessoaId = "";
    let nome = limparNome(corpo?.nome, 32);

    if (temCreds) {
      const dev = await autenticarCelular(env, corpo);
      if (!dev || dev.estado !== "ativo") return noStore(h.erro("nao autorizado", 403));

      pessoaId = resolverPessoaCompanion(dev, corpo);
      if (await bloqueado(env, pessoaId, g.anfitriao)) {
        return noStore(h.erro("grupo desconhecido", 404));
      }
      if (await ehInfantil(env, g.anfitriao) && !(await conhecido(env, g.anfitriao, pessoaId))) {
        return noStore(h.erro("infantil", 403));
      }
      if (await ehInfantil(env, pessoaId) && !(await conhecido(env, pessoaId, g.anfitriao))) {
        return noStore(h.erro("infantil", 403));
      }

      if (!nome) {
        const p = await env.DB.prepare("SELECT nome FROM pessoa WHERE id = ?").bind(pessoaId).first();
        const nomePessoa = p?.nome && !/^Amigo #\d+$/.test(p.nome) ? limparNome(p.nome, 32) : "";
        nome = nomePessoa || limparNome(dev.nome, 32) || "Convidado";
      }
    } else {
      if (await ehInfantil(env, g.anfitriao)) {
        return noStore(h.erro("infantil", 403));
      }
      pessoaId = `conv:${hex(16)}`;
      if (!nome) nome = "Convidado";
    }

    const bilhete = await assinar(env.SALA_SEGREDO, {
      tipo: "grupo",
      grupoId: g.id,
      codigo: g.codigo,
      pessoa: pessoaId,
      nome,
      papel: "convidado",
      exp: t + BILHETE_CEL_S,
      n: nonce(),
    });

    return noStore(h.json({
      ok: 1,
      id: g.id,
      codigo: g.codigo,
      pessoaId,
      nome,
      bilhete,
      ws: end.ws,
    }));
  } catch (err) {
    if (tabelaGrupoAusente(err)) return noStore(h.erro("grupo indisponivel", 503));
    throw err;
  }
}

// --- Rotas autenticadas da TV (apos registrar()) -----------------------------

export async function rotaGrupo(rota, metodo, env, quem, corpo, url, h, limitar) {
  if (rota !== "/v1/grupo" && !rota.startsWith("/v1/grupo/")) return null;
  const { json, erro, agora } = h;
  if (!env?.SALA_SEGREDO || !juntosBase(env)) return erro("grupo indisponivel", 503);
  const t = agora();
  const inf = !!(corpo?.infantil === 1 || corpo?.infantil === true);

  try {
    if (rota === "/v1/grupo") {
      if (metodo !== "POST") return erro("metodo nao suportado", 405);
      await marcarInfantil(env, quem, inf, t);
      if (!(await limitar(env, `grupo:${quem.id}`, 20, 3600, t))) return erro("limite", 429);

      const id = hex(16);
      const filtros = limparFiltros(corpo?.filtros);
      const pilha = limparPilha(corpo?.pilha);
      const expira = t + RODADA_TTL;
      const conta = contaDe(quem.id);

      let codigo = "";
      for (let i = 0; i < 8 && !codigo; i++) {
        const c = codigo6();
        if (!(await env.DB.prepare("SELECT 1 FROM grupo_rodada WHERE codigo = ? AND expira > ?").bind(c, t).first())) {
          codigo = c;
        }
      }
      if (!codigo) return erro("tente de novo", 503);

      await env.DB.prepare("DELETE FROM grupo_rodada WHERE codigo = ? AND expira <= ?").bind(codigo, t).run();
      await env.DB.prepare(
        "INSERT INTO grupo_rodada (id, codigo, anfitriao, conta, filtros_json, pilha_json, estado, vencedor_imdb, criado, expira) " +
        "VALUES (?, ?, ?, ?, ?, ?, 'montando', '', ?, ?)"
      ).bind(id, codigo, quem.id, conta, JSON.stringify(filtros), JSON.stringify(pilha), t, expira).run();

      const bilhete = await assinarBilheteAnfitriao(env, { id, codigo, filtros, pilha, quem, inf, t });
      return json({ id, codigo, bilhete, ...enderecos(env, codigo) });
    }

    if (rota === "/v1/grupo/entrar") {
      if (metodo !== "POST") return erro("metodo nao suportado", 405);
      await marcarInfantil(env, quem, inf, t);

      const porCodigo = corpo?.codigo !== undefined;
      let g;
      if (porCodigo) {
        const jan = Math.floor(t / 3600);
        const limCod = await env.DB.prepare("SELECT n FROM limite WHERE chave = ? AND janela = ?")
          .bind(`grupocod:${quem.id}`, jan).first();
        if ((limCod?.n || 0) >= 10) return erro("limite", 429);
        const c = normalizarCodigo(corpo.codigo);
        g = c ? await rodadaViva(env, "codigo", c, t) : null;
        if (!g) {
          if (!(await limitar(env, `grupocod:${quem.id}`, 10, 3600, t))) return erro("limite", 429);
          return erro("grupo desconhecido", 404);
        }
      } else {
        const id = typeof corpo?.id === "string" ? corpo.id : "";
        g = ID_HEX_32.test(id) ? await rodadaViva(env, "id", id, t) : null;
        if (!g) return erro("grupo desconhecido", 404);
      }

      const anf = g.anfitriao;
      const filtros = lerJson(g.filtros_json, {});
      const pilha = lerJson(g.pilha_json, []);
      const resumo = {
        id: g.id,
        codigo: g.codigo,
        estado: g.estado,
        vencedorImdb: g.vencedor_imdb || "",
        filtros,
        pilha,
        anfitriao: await pessoaPub(env, anf),
        criado: g.criado,
        expira: g.expira,
      };
      const end = enderecos(env);

      if (anf === quem.id) {
        const bilhete = await assinarBilheteAnfitriao(env, { id: g.id, codigo: g.codigo, filtros, pilha, quem, inf, t });
        return json({ id: g.id, codigo: g.codigo, bilhete, ws: end.ws, resumo });
      }

      if (await bloqueado(env, quem.id, anf)) return erro("grupo desconhecido", 404);
      if (inf && !(await conhecido(env, quem.id, anf))) return erro("infantil", 403);
      if ((await ehInfantil(env, anf)) && !(await conhecido(env, anf, quem.id))) return erro("infantil", 403);

      const bilhete = await assinar(env.SALA_SEGREDO, {
        tipo: "grupo",
        grupoId: g.id,
        codigo: g.codigo,
        pessoa: quem.id,
        nome: quem.nome || "",
        papel: "convidado",
        ...(inf ? { inf: 1 } : {}),
        exp: t + BILHETE_TV_S,
        n: nonce(),
      });
      return json({ id: g.id, codigo: g.codigo, bilhete, ws: end.ws, resumo });
    }

    if (rota === "/v1/grupo/fim") {
      if (metodo !== "POST") return erro("metodo nao suportado", 405);
      const id = typeof corpo?.id === "string" ? corpo.id : "";
      if (ID_HEX_32.test(id)) {
        const g = await env.DB.prepare("SELECT anfitriao FROM grupo_rodada WHERE id = ?").bind(id).first();
        if (g && g.anfitriao === quem.id) {
          await env.DB.prepare("DELETE FROM grupo_rodada WHERE id = ?").bind(id).run();
        }
      }
      return json({ ok: 1 });
    }
  } catch (err) {
    if (tabelaGrupoAusente(err)) return erro("grupo indisponivel", 503);
    throw err;
  }

  return erro("rota desconhecida", 404);
}

export function limpezaGrupo(env, t) {
  return [
    env.DB.prepare("DELETE FROM grupo_rodada WHERE expira < ?").bind(t),
  ];
}
