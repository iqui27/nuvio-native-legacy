// RESENHAS DE AMIGOS (Onda 4 + Companion Onda 5). Tabelas: migracao-025-jornadas-social.sql, migracao-026-grupo.sql.
// Mesma autenticacao das demais rotas (index.js resolve `quem` antes).
//
//   POST   /v1/resenha              { imdb, midia?, nota10?, tags?, texto?, spoiler?, visivel?, amei? }
//   DELETE /v1/resenha?imdb=tt...   apaga a resenha do dono para imdb
//   GET    /v1/resenhas?imdb=tt...  resenhas de amigos mutuos + minha
//   GET    /v1/resenhas?amigo=<id>  ate 10 resenhas visiveis de um amigo mutuo
//
// PRIVACIDADE: somente amigos mutuos nao bloqueados com `pessoa.alcance >= 1`
// e `resenha.visivel = 1` enxergam as resenhas. Conferido na leitura sempre.

import { limitar as limitarPadrao } from "./amigos.js";

const IMDB_RE = /^tt\d{1,10}$/;
const TEXTO_MAX = 500;
const TAGS_MAX = 4095;
const RESENHAS_TITULO_MAX = 20;
const RESENHAS_AMIGO_MAX = 10;
export const RESENHAS_PERFIL_MAX = 6;

export const tabelaResenhaAusente = (err) =>
  /no such table:\s*resenha/i.test(String(err?.message || err?.cause?.message || err || ""));

const colunaAmeiAusente = (err) =>
  /no such column:\s*amei/i.test(String(err?.message || err?.cause?.message || err || ""));

// Antes da 2.1 o Companion gravava inclusive o principal em conta:indice.
// Somente TVs autenticadas da propria conta confirmam o indice. Sem indicacao,
// com TVs em desacordo ou com esse perfil infantil, nao procurar outro id.
// Nao fundir pessoas ou publicar a resenha legada no perfil social da conta.
export async function principalLegadoCompanion(env, conta) {
  if (!/^nuvio:[^:]+$/.test(conta)) return null;
  try {
    const r = await env.DB.prepare(
      "SELECT MIN(perfil_principal) AS indice FROM companion_tv WHERE conta = ? " +
      "HAVING MIN(perfil_principal) = MAX(perfil_principal) " +
      "AND MAX(CASE WHEN inf = 1 AND perfil_ativo = perfil_principal THEN 1 ELSE 0 END) = 0"
    ).bind(conta).first();
    if (!Number.isInteger(r?.indice) || r.indice < 1 || r.indice > 32) return null;
    const legado = conta + ":" + r.indice;
    const infantil = await env.DB.prepare("SELECT 1 FROM sala_infantil WHERE pessoa IN (?, ?) LIMIT 1")
      .bind(conta, legado).first();
    return infantil ? null : legado;
  } catch (err) {
    if (/no such (?:table:\s*(?:companion_tv|sala_infantil)|column:\s*perfil_principal)/i.test(String(err?.message || err))) return null;
    throw err;
  }
}

export function contarBits(n) {
  let c = 0;
  for (let x = n >>> 0; x; x &= x - 1) c++;
  return c;
}

function formatar(x) {
  return {
    pessoaId: x.pessoaId,
    pessoaNome: x.pessoaNome || "",
    pessoaAvatar: x.pessoaAvatar || "",
    imdb: x.imdb,
    midia: x.midia === "series" ? "series" : "movie",
    nota10: Number(x.nota10) || 0,
    tags: Number(x.tags) || 0,
    texto: x.texto || "",
    spoiler: x.spoiler ? 1 : 0,
    atualizado: Number(x.atualizado) || 0,
  };
}

export function validarResenhaCorpo(corpo, { maxTags = 0 } = {}) {
  if (!corpo || typeof corpo !== "object" || Array.isArray(corpo)) {
    return { erro: "corpo invalido" };
  }
  const imdb = String(corpo.imdb == null ? "" : corpo.imdb).slice(0, 16);
  if (!IMDB_RE.test(imdb)) return { erro: "imdb invalido" };

  let midia = "movie";
  if (corpo.midia !== undefined && corpo.midia !== null) {
    if (corpo.midia !== "movie" && corpo.midia !== "series") return { erro: "midia invalida" };
    midia = corpo.midia;
  }

  let nota10 = 0;
  if (corpo.nota10 !== undefined && corpo.nota10 !== null) {
    if (!Number.isInteger(corpo.nota10) || corpo.nota10 < 0 || corpo.nota10 > 10) {
      return { erro: "nota10 invalida" };
    }
    nota10 = corpo.nota10;
  }

  let tags = 0;
  if (corpo.tags !== undefined && corpo.tags !== null) {
    if (!Number.isInteger(corpo.tags) || corpo.tags < 0 || corpo.tags > TAGS_MAX) {
      return { erro: "tags invalidas" };
    }
    if (maxTags > 0 && contarBits(corpo.tags) > maxTags) {
      return { erro: "limite de tags" };
    }
    tags = corpo.tags;
  }

  let texto = "";
  if (corpo.texto !== undefined && corpo.texto !== null) {
    if (typeof corpo.texto !== "string") return { erro: "texto invalido" };
    texto = corpo.texto.replace(/[\u0000-\u001f\u007f]/g, " ").trim().slice(0, TEXTO_MAX).trim();
  }

  let spoiler = 0;
  if (corpo.spoiler !== undefined && corpo.spoiler !== null) {
    if (corpo.spoiler === 1 || corpo.spoiler === true) spoiler = 1;
    else if (corpo.spoiler === 0 || corpo.spoiler === false) spoiler = 0;
    else return { erro: "spoiler invalido" };
  }

  let visivel = 1;
  if (corpo.visivel !== undefined && corpo.visivel !== null) {
    if (corpo.visivel === 1 || corpo.visivel === true) visivel = 1;
    else if (corpo.visivel === 0 || corpo.visivel === false) visivel = 0;
    else return { erro: "visivel invalido" };
  }

  let amei = 0;
  const temAmei = corpo.amei !== undefined && corpo.amei !== null;
  if (temAmei) {
    if (corpo.amei === 1 || corpo.amei === true) amei = 1;
    else if (corpo.amei === 0 || corpo.amei === false) amei = 0;
    else return { erro: "amei invalido" };
  }

  return { imdb, midia, nota10, tags, texto, spoiler, visivel, amei, temAmei };
}

export async function salvarResenha(env, pessoa, dados, t, { preservarAmeiOmitido = false } = {}) {
  try {
    await env.DB.prepare(
      "INSERT INTO resenha (pessoa, imdb, midia, nota10, tags, texto, spoiler, visivel, amei, criado, atualizado) " +
      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) " +
      "ON CONFLICT(pessoa, imdb) DO UPDATE SET " +
      "midia = excluded.midia, nota10 = excluded.nota10, tags = excluded.tags, " +
      "texto = excluded.texto, spoiler = excluded.spoiler, visivel = excluded.visivel, " +
      (preservarAmeiOmitido && !dados.temAmei ? "" : "amei = excluded.amei, ") +
      "atualizado = excluded.atualizado"
    ).bind(
      pessoa, dados.imdb, dados.midia, dados.nota10, dados.tags,
      dados.texto, dados.spoiler, dados.visivel, dados.amei, t, t
    ).run();
  } catch (err) {
    if (!colunaAmeiAusente(err)) throw err;
    await env.DB.prepare(
      "INSERT INTO resenha (pessoa, imdb, midia, nota10, tags, texto, spoiler, visivel, criado, atualizado) " +
      "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?) " +
      "ON CONFLICT(pessoa, imdb) DO UPDATE SET " +
      "midia = excluded.midia, nota10 = excluded.nota10, tags = excluded.tags, " +
      "texto = excluded.texto, spoiler = excluded.spoiler, visivel = excluded.visivel, " +
      "atualizado = excluded.atualizado"
    ).bind(
      pessoa, dados.imdb, dados.midia, dados.nota10, dados.tags,
      dados.texto, dados.spoiler, dados.visivel, t, t
    ).run();
  }
  return {
    pessoaId: pessoa,
    imdb: dados.imdb,
    midia: dados.midia,
    nota10: dados.nota10,
    tags: dados.tags,
    texto: dados.texto,
    spoiler: dados.spoiler,
    visivel: dados.visivel,
    amei: dados.amei,
    atualizado: t,
  };
}

export async function obterResenhaPessoa(env, pessoa, imdb, legado = null) {
  if (!IMDB_RE.test(String(imdb || ""))) return null;
  let row = null;
  let temColunaAmei = true;
  // A linha canonica vence inteira, inclusive quando texto, nota ou amei
  // forem vazios. Nunca remendar a versao atual com campos de uma antiga.
  const onde = "FROM resenha WHERE pessoa IN (?1, ?2) AND imdb = ?3 ORDER BY pessoa = ?1 DESC LIMIT 1";
  try {
    row = await env.DB.prepare(
      "SELECT pessoa, imdb, midia, nota10, tags, texto, spoiler, visivel, amei, atualizado " + onde
    ).bind(pessoa, legado, imdb).first();
  } catch (err) {
    if (!colunaAmeiAusente(err)) throw err;
    temColunaAmei = false;
    row = await env.DB.prepare(
      "SELECT pessoa, imdb, midia, nota10, tags, texto, spoiler, visivel, atualizado " + onde
    ).bind(pessoa, legado, imdb).first();
  }
  if (!row) return null;
  return {
    pessoaId: pessoa,
    imdb: row.imdb,
    midia: row.midia === "series" ? "series" : "movie",
    nota10: Number(row.nota10) || 0,
    tags: Number(row.tags) || 0,
    texto: row.texto || "",
    spoiler: row.spoiler ? 1 : 0,
    visivel: row.visivel ? 1 : 0,
    amei: temColunaAmei ? (row.amei ? 1 : 0) : null,
    atualizado: Number(row.atualizado) || 0,
  };
}

// Ate 6 resenhas visiveis de `alvo`, para /v1/amigo. Conferindo `alcance >= 1`
// na hora da leitura, e seguro em bancos pre-025 (sem a tabela `resenha`).
export async function resenhasDe(env, alvo) {
  try {
    const p = await env.DB.prepare("SELECT alcance FROM pessoa WHERE id = ?").bind(alvo).first();
    if (!p || !(Number(p.alcance) >= 1)) return [];
    const r = await env.DB.prepare(
      "SELECT r.pessoa AS pessoaId, COALESCE(p.nome, '') AS pessoaNome, " +
      "COALESCE(p.avatar, '') AS pessoaAvatar, r.imdb, r.midia, r.nota10, " +
      "r.tags, r.texto, r.spoiler, r.atualizado " +
      "FROM resenha r JOIN pessoa p ON p.id = r.pessoa " +
      "WHERE r.pessoa = ? AND r.visivel = 1 ORDER BY r.atualizado DESC LIMIT ?"
    ).bind(alvo, RESENHAS_PERFIL_MAX).all();
    return (r.results || []).map(formatar);
  } catch {
    return [];
  }
}

async function resenhasPorImdb(env, quem, imdb, h) {
  if (!IMDB_RE.test(imdb)) return h.erro("imdb invalido", 400);
  const legado = await principalLegadoCompanion(env, quem.id);
  const [rItens, minhaRow] = await Promise.all([
    env.DB.prepare(
      "SELECT r.pessoa AS pessoaId, COALESCE(p.nome, '') AS pessoaNome, " +
      "COALESCE(p.avatar, '') AS pessoaAvatar, r.imdb, r.midia, r.nota10, " +
      "r.tags, r.texto, r.spoiler, r.atualizado " +
      "FROM resenha r " +
      "JOIN pessoa p ON p.id = r.pessoa " +
      "JOIN contato c1 ON c1.a = ?1 AND c1.b = r.pessoa " +
      "JOIN contato c2 ON c2.a = r.pessoa AND c2.b = ?1 " +
      "WHERE r.imdb = ?2 AND r.pessoa <> ?1 AND r.pessoa IS NOT ?4 AND r.visivel = 1 AND p.alcance >= 1 " +
      "AND NOT EXISTS (SELECT 1 FROM bloqueio b WHERE (b.quem = ?1 AND b.alvo = r.pessoa) OR (b.quem = r.pessoa AND b.alvo = ?1)) " +
      "ORDER BY r.atualizado DESC LIMIT ?3"
    ).bind(quem.id, imdb, RESENHAS_TITULO_MAX, legado).all(),
    env.DB.prepare(
      "SELECT ?1 AS pessoaId, COALESCE(p.nome, '') AS pessoaNome, " +
      "COALESCE(p.avatar, '') AS pessoaAvatar, r.imdb, r.midia, r.nota10, " +
      "r.tags, r.texto, r.spoiler, r.visivel, r.atualizado " +
      "FROM resenha r LEFT JOIN pessoa p ON p.id = ?1 " +
      "WHERE r.pessoa IN (?1, ?3) AND r.imdb = ?2 ORDER BY r.pessoa = ?1 DESC LIMIT 1"
    ).bind(quem.id, imdb, legado).first(),
  ]);
  const itens = (rItens.results || []).map(formatar);
  const minha = minhaRow ? { ...formatar(minhaRow), visivel: minhaRow.visivel ? 1 : 0 } : null;
  return h.json({ itens, minha });
}

async function resenhasPorAmigo(env, quem, pedido, h) {
  let alvo = h.limpar(pedido, 96);
  if (alvo.startsWith("pub:")) {
    const f = await env.DB.prepare("SELECT pessoa FROM perfil WHERE pub = ?")
      .bind(alvo.slice(4).replace(/[^a-z0-9]/g, "").slice(0, 10)).first();
    if (!f) return h.erro("nao encontrado", 404);
    alvo = f.pessoa;
  }
  if (!alvo || alvo === quem.id) return h.erro("nao encontrado", 404);

  const bloq = await env.DB.prepare(
    "SELECT 1 FROM bloqueio WHERE (quem = ? AND alvo = ?) OR (quem = ? AND alvo = ?)"
  ).bind(quem.id, alvo, alvo, quem.id).first();
  if (bloq) return h.erro("nao encontrado", 404);

  const p = await env.DB.prepare("SELECT id, alcance FROM pessoa WHERE id = ?").bind(alvo).first();
  if (!p) return h.erro("nao encontrado", 404);

  const mutuo = await env.DB.prepare(
    "SELECT 1 FROM contato c1 JOIN contato c2 ON c2.a = c1.b AND c2.b = c1.a " +
    "WHERE c1.a = ? AND c1.b = ?"
  ).bind(quem.id, alvo).first();
  if (!mutuo) return h.erro("nao encontrado", 404);

  if (!(Number(p.alcance) >= 1)) return h.json({ itens: [] });

  const r = await env.DB.prepare(
    "SELECT r.pessoa AS pessoaId, COALESCE(p.nome, '') AS pessoaNome, " +
    "COALESCE(p.avatar, '') AS pessoaAvatar, r.imdb, r.midia, r.nota10, " +
    "r.tags, r.texto, r.spoiler, r.atualizado " +
    "FROM resenha r JOIN pessoa p ON p.id = r.pessoa " +
    "WHERE r.pessoa = ? AND r.visivel = 1 ORDER BY r.atualizado DESC LIMIT ?"
  ).bind(alvo, RESENHAS_AMIGO_MAX).all();
  return h.json({ itens: (r.results || []).map(formatar) });
}

export async function rotaResenha(rota, metodo, env, quem, corpo, url, h, limitar = limitarPadrao) {
  if (rota !== "/v1/resenha" && rota !== "/v1/resenhas") return null;

  try {
    if (rota === "/v1/resenha") {
      if (metodo === "POST") {
        const dados = validarResenhaCorpo(corpo);
        if (dados.erro) return h.erro(dados.erro, 400);
        const t = h.agora();
        if (!(await limitar(env, "res:" + quem.id, 60, 3600, t))) return h.erro("limite", 429);
        await salvarResenha(env, quem.id, dados, t, { preservarAmeiOmitido: true });
        const { temAmei: _, ...saida } = dados;
        return h.json({ ok: 1, ...saida, atualizado: t });
      }
      if (metodo === "DELETE") {
        const imdb = h.limpar(url.searchParams.get("imdb"), 16);
        if (!IMDB_RE.test(imdb)) return h.erro("imdb invalido", 400);
        // Uma exclusao explicita da propria avaliacao nao pode fazer
        // reaparecer a copia do mesmo titulo gravada pelo Companion anterior.
        const legado = await principalLegadoCompanion(env, quem.id);
        const res = await env.DB.prepare("DELETE FROM resenha WHERE pessoa IN (?, ?) AND imdb = ?")
          .bind(quem.id, legado, imdb).run();
        return h.json({ ok: 1, n: (res?.meta?.changes ?? res?.changes) ? 1 : 0 });
      }
      return h.erro("metodo nao suportado", 405);
    }

    if (metodo !== "GET") return h.erro("metodo nao suportado", 405);
    const imdbParam = url.searchParams.get("imdb");
    if (imdbParam !== null && imdbParam !== "") {
      return await resenhasPorImdb(env, quem, h.limpar(imdbParam, 16), h);
    }
    const amigoParam = url.searchParams.get("amigo");
    if (amigoParam !== null && amigoParam !== "") {
      return await resenhasPorAmigo(env, quem, amigoParam, h);
    }
    return h.erro("parametro imdb ou amigo obrigatorio", 400);
  } catch (err) {
    if (tabelaResenhaAusente(err)) return h.erro("servico indisponivel", 503);
    throw err;
  }
}
