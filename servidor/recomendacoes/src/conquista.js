// CACA A FILMOGRAFIA E CONQUISTAS (plano social-pessoal, secoes 4.4, 8 e 10.3).
// Tabelas: migracao-013-conquista.sql. Mesma autenticacao das demais rotas
// (index.js resolve `quem` antes de chamar).
//
//   GET  /v1/filmografia?pessoa=<tmdb>&papel=dir|ator|mus|fot
//        mus = compositor, fot = diretor de fotografia: so os ESSENCIAIS longas
//        mais votados (carreiras longas demais para "ver tudo").
//        A filmografia ja classificada (longa / documentario pelo genero 99 /
//        curta < 40 min / filme de TV pelo genero 10770) com o imdb de cada
//        filme. Guardada no D1 por 14 dias e COMPARTILHADA: a segunda TV que
//        caca Villeneuve nao custa nada ao TMDB. Precisa do segredo TMDB_KEY
//        (`wrangler secret put TMDB_KEY`); sem ele responde 503 e a TV pergunta
//        ao TMDB direto, como fazia antes.
//   GET  /v1/trilhas            o catalogo de trilhas (premios, a lista do
//                               Trakt dos "250 mais bem avaliados")
//   GET  /v1/trilha?id=<id>     os filmes de uma trilha
//   POST /v1/conquista          {chave, nivel, visivel, nome, vistos, total}
//                               so no DESBLOQUEIO (a TV nunca sonda)
//
// PRIVACIDADE: a conquista so sai para amigos com `visivel` = 1 (a TV manda 1
// so com alcance >= 1 e "Mostrar aos amigos" marcado; as engracadas nunca) E
// o alcance do dono >= 1 na hora da LEITURA — conferido em conquistasDe, nao
// confiado ao que foi gravado.

import { rotaFilmografiaPessoal } from "./filmografia.js";
import { TRILHAS_PREMIOS } from "./trilhas-dados.js";

const DIA = 86400;
const TTL_FILMOGRAFIA = 14 * DIA;
const TMDB = "https://api.themoviedb.org/3";
const IMG = "https://image.tmdb.org/t/p/w185";
// Teto de /movie/<id> por pedido: o Worker tem limite de subpedidos, e uma
// filmografia de ator passa de 100 creditos. O que sobra sai sem imdb e a TV
// completa na fila lenta dela.
const DETALHES_MAX = 40;
const FILMES_MAX = 260;
export const ESSENCIAIS = 20;   // = CACA_ESSENCIAIS de src/caca.h
const CARGOS = {
  dir: ["Director"],
  mus: ["Original Music Composer", "Music"],
  fot: ["Director of Photography", "Cinematography"],
};
const CHAVE_RE = /^(dir|ator|mus|fot|saga|top|trakt|trilha):[A-Za-z0-9._\/-]{1,80}$/;
export const CONQUISTAS_AMIGO = 6;
const RARIDADE_AMOSTRA_MIN = 10;
const AMIGOS_TRILHA_MAX = 6;
const CHAVES_MAX = 128;

const hoje = () => {
  const d = new Date();
  return d.getUTCFullYear() * 10000 + (d.getUTCMonth() + 1) * 100 + d.getUTCDate();
};
const dataNum = (iso) => {
  const m = /^(\d{4})-(\d{2})-(\d{2})/.exec(iso || "");
  return m ? Number(m[1] + m[2] + m[3]) : 0;
};
const COMO_SI = /Self|Himself|Herself|Themselves|uncredited/;

// Mesma regra de src/cacadados.c (caca_classe): TV > documentario > curta.
export function classe(generos, duracao) {
  const g = generos || [];
  if (g.includes(10770)) return 3;
  if (g.includes(99)) return 1;
  if (duracao > 0 && duracao < 40) return 2;
  return 0;
}

// Os creditos de /person/<id>/movie_credits -> filmes, sem repeticao, so os
// lancados, em ordem de lancamento. Pura (testada em teste-conquista.mjs).
export function filmesDosCreditos(corpo, papel, dia = hoje()) {
  const cargos = CARGOS[papel];
  const lista = cargos ? (corpo?.crew || []).filter((c) => cargos.includes(c.job))
                       : (corpo?.cast || []).filter((c) => !COMO_SI.test(c.character || ""));
  const vistos = new Set(), votos = new Map();
  let out = [];
  for (const c of lista) {
    const data = dataNum(c.release_date);
    if (!c.id || vistos.has(c.id) || c.adult || !data || data > dia || !c.title) continue;
    vistos.add(c.id);
    votos.set(c.id, Number(c.vote_count) || 0);
    out.push({ tmdb: c.id, imdb: "", titulo: String(c.title).slice(0, 95),
               poster: c.poster_path || "", data, classe: classe(c.genre_ids, 0) });
  }
  // Empate: menor id primeiro, igual a caca_ler_creditos na TV.
  if (papel === "mus" || papel === "fot")
    out = out.filter((f) => f.classe === 0)
      .sort((a, b) => votos.get(b.tmdb) - votos.get(a.tmdb) || a.tmdb - b.tmdb).slice(0, ESSENCIAIS);
  out.sort((a, b) => a.data - b.data);
  return out.slice(0, FILMES_MAX);
}

async function tmdb(env, caminho, fetchFn) {
  const sep = caminho.includes("?") ? "&" : "?";
  const r = await fetchFn(`${TMDB}${caminho}${sep}api_key=${env.TMDB_KEY}`);
  if (!r.ok) return null;
  return r.json();
}

async function rotaFilmografia(env, url, h, fetchFn) {
  const pessoa = parseInt(url.searchParams.get("pessoa") || "", 10);
  const papel = url.searchParams.get("papel") || "dir";
  if (papel !== "ator" && !CARGOS[papel]) return h.erro("papel invalido", 400);
  if (!Number.isInteger(pessoa) || pessoa <= 0) return h.erro("pessoa invalida", 400);
  const t = h.agora();
  const guardada = await env.DB.prepare(
    "SELECT corpo, atualizado FROM filmografia WHERE pessoa = ? AND papel = ?").bind(pessoa, papel).first();
  if (guardada && t - guardada.atualizado < TTL_FILMOGRAFIA)
    return new Response(guardada.corpo, { status: 200, headers: { "content-type": "application/json; charset=utf-8" } });
  if (!env.TMDB_KEY) return h.erro("sem chave do tmdb", 503);
  const [creditos, ficha] = await Promise.all([
    tmdb(env, `/person/${pessoa}/movie_credits`, fetchFn),
    tmdb(env, `/person/${pessoa}`, fetchFn),
  ]);
  if (!creditos) return h.erro("tmdb indisponivel", 502);
  const filmes = filmesDosCreditos(creditos, papel);
  // imdb e duracao (curta) dos primeiros DETALHES_MAX, em paralelo.
  await Promise.all(filmes.slice(0, DETALHES_MAX).map(async (f) => {
    const d = await tmdb(env, `/movie/${f.tmdb}`, fetchFn).catch(() => null);
    if (!d) return;
    if (/^tt\d+$/.test(d.imdb_id || "")) f.imdb = d.imdb_id;
    if (f.classe === 0 && d.runtime > 0 && d.runtime < 40) f.classe = 2;
  }));
  const corpo = JSON.stringify({
    pessoa, papel, nome: String(ficha?.name || "").slice(0, 95),
    foto: ficha?.profile_path ? `${IMG}${ficha.profile_path}` : "",
    filmes: filmes.map((f) => ({ ...f, poster: f.poster ? `${IMG}${f.poster}` : "" })),
  });
  await env.DB.prepare(
    "INSERT INTO filmografia (pessoa, papel, corpo, atualizado) VALUES (?, ?, ?, ?) " +
    "ON CONFLICT(pessoa, papel) DO UPDATE SET corpo = excluded.corpo, atualizado = excluded.atualizado"
  ).bind(pessoa, papel, corpo, t).run();
  return new Response(corpo, { status: 200, headers: { "content-type": "application/json; charset=utf-8" } });
}

function catalogo(env) {
  const trilhas = Object.values(TRILHAS_PREMIOS).map((x) => ({ id: x.id, tipo: "trilha", nome: x.nome }));
  // A lista do Trakt dos "250 mais bem avaliados" e escolha do dono (P5): o id
  // numerico da lista vai em [vars] TRILHA_TRAKT_TOP250 no wrangler.toml. Sem
  // ele, a TV oferece so o top 250 do TMDB.
  if (env.TRILHA_TRAKT_TOP250)
    trilhas.unshift({ id: "trakt-top250", tipo: "trakt", lista: String(env.TRILHA_TRAKT_TOP250),
                      nome: { "pt-BR": "250 mais bem avaliados (Trakt)", pt: "250 mais bem avaliados (Trakt)",
                              en: "250 top rated (Trakt)" } });
  return { trilhas };
}

async function rotaConquista(env, quem, corpo, h) {
  const chave = String(corpo?.chave || "");
  const nivel = Number(corpo?.nivel);
  if (!CHAVE_RE.test(chave)) return h.erro("chave invalida", 400);
  if (!Number.isInteger(nivel) || nivel < 1 || nivel > 5) return h.erro("nivel invalido", 400);
  const visivel = corpo?.visivel === 1 || corpo?.visivel === true ? 1 : 0;
  const nome = h.limpar(corpo?.nome, 96);
  const vistos = Math.max(0, Math.min(9999, Number(corpo?.vistos) || 0));
  const total = Math.max(0, Math.min(9999, Number(corpo?.total) || 0));
  // O nivel so sobe (nada se perde); a visibilidade e a da ultima escolha.
  await env.DB.prepare(
    "INSERT INTO conquista (pessoa, chave, nivel, quando, visivel, nome, vistos, total) " +
    "VALUES (?, ?, ?, ?, ?, ?, ?, ?) ON CONFLICT(pessoa, chave) DO UPDATE SET " +
    "nivel = MAX(nivel, excluded.nivel), quando = CASE WHEN excluded.nivel > nivel THEN excluded.quando ELSE quando END, " +
    "visivel = excluded.visivel, nome = excluded.nome, vistos = excluded.vistos, total = excluded.total"
  ).bind(quem.id, chave, nivel, h.agora(), visivel, nome, vistos, total).run();
  return h.json({ ok: 1 });
}

// As conquistas recentes VISIVEIS de `alvo`, para /v1/amigo. Quem chama ja
// conferiu contato e bloqueio; aqui confere o alcance do dono. Antes da
// migracao 013 a tabela nao existe: lista vazia, nunca erro.
export async function conquistasDe(env, alvo) {
  try {
    const p = await env.DB.prepare("SELECT alcance FROM pessoa WHERE id = ?").bind(alvo).first();
    if (!p || !(Number(p.alcance) >= 1)) return [];
    const r = await env.DB.prepare(
      "SELECT chave, nivel, quando, nome, vistos, total FROM conquista " +
      "WHERE pessoa = ? AND visivel = 1 ORDER BY quando DESC LIMIT ?").bind(alvo, CONQUISTAS_AMIGO).all();
    return r.results || [];
  } catch {
    return [];
  }
}

function chavesPedidas(url) {
  const bruto = url?.searchParams?.get("chaves") || "";
  if (!bruto) return [];
  const out = [];
  const vistos = new Set();
  for (const parte of bruto.split(",")) {
    const k = parte.trim();
    if (!k || vistos.has(k) || !CHAVE_RE.test(k)) continue;
    vistos.add(k);
    out.push(k);
    if (out.length >= CHAVES_MAX) break;
  }
  return out;
}

async function calcularMapa(env, pessoaId) {
  const decadas = new Array(11).fill(0);
  const titulos = new Map();
  let linhas = null;
  try {
    const r = await env.DB.prepare(
      "SELECT d.chave AS chave, d.ano AS d_ano, COALESCE(tm.ano, 0) AS m_ano, " +
      "COALESCE(tm.paises, '') AS paises, COALESCE(tm.idiomas, '') AS idiomas " +
      "FROM diario d " +
      "LEFT JOIN titulo_meta tm ON tm.imdb = CASE WHEN instr(d.chave, '_') > 0 " +
      "  THEN substr(d.chave, 1, instr(d.chave, '_') - 1) ELSE d.chave END " +
      "WHERE d.pessoa = ? AND (d.flags & 256) = 0"
    ).bind(pessoaId).all();
    linhas = r.results || [];
  } catch {
    try {
      const r = await env.DB.prepare(
        "SELECT chave, ano AS d_ano, 0 AS m_ano, '' AS paises, '' AS idiomas " +
        "FROM diario WHERE pessoa = ? AND (flags & 256) = 0"
      ).bind(pessoaId).all();
      linhas = r.results || [];
    } catch {
      linhas = null;
    }
  }
  if (!linhas || linhas.length === 0) {
    try {
      const r = await env.DB.prepare(
        "SELECT DISTINCT e.imdb AS chave, 0 AS d_ano, COALESCE(tm.ano, 0) AS m_ano, " +
        "COALESCE(tm.paises, '') AS paises, COALESCE(tm.idiomas, '') AS idiomas " +
        "FROM evento e JOIN titulo_meta tm ON tm.imdb = e.imdb " +
        "WHERE e.pessoa = ? AND e.ev = 'fim'"
      ).bind(pessoaId).all();
      linhas = r.results || [];
    } catch {
      linhas = [];
    }
  }
  for (const row of linhas) {
    const base = String(row.chave || "").split("_")[0];
    if (!base) continue;
    let cur = titulos.get(base);
    if (!cur) { cur = { ano: 0, paises: "", idiomas: "" }; titulos.set(base, cur); }
    const ano = Number(row.m_ano) > 0 ? Number(row.m_ano) : Number(row.d_ano) || 0;
    if (ano > 0 && !cur.ano) cur.ano = ano;
    if (row.paises && !cur.paises) cur.paises = String(row.paises);
    if (row.idiomas && !cur.idiomas) cur.idiomas = String(row.idiomas);
  }
  const paisCount = new Map();
  const idiomaCount = new Map();
  const somarLista = (dst, bruto) => {
    const vistos = new Set();
    for (const parte of String(bruto || "").split(/[,;|]/)) {
      const s = parte.trim();
      if (!s || vistos.has(s)) continue;
      vistos.add(s);
      dst.set(s, (dst.get(s) || 0) + 1);
    }
  };
  for (const item of titulos.values()) {
    if (item.ano >= 1920 && item.ano <= 2029) {
      const idx = Math.floor((item.ano - 1920) / 10);
      if (idx >= 0 && idx < 11) decadas[idx]++;
    }
    somarLista(paisCount, item.paises);
    somarLista(idiomaCount, item.idiomas);
  }
  const ordenar = (m) => [...m.entries()]
    .sort((a, b) => b[1] - a[1] || a[0].localeCompare(b[0]))
    .slice(0, 100)
    .map(([k]) => k);
  const paises = ordenar(paisCount);
  const idiomas = ordenar(idiomaCount);
  const ok = decadas.some((n) => n > 0) || paises.length > 0 || idiomas.length > 0 ? 1 : 0;
  return { ok, decadas, paises, idiomas };
}

async function rotaConquistas(env, quem, url, h) {
  const pedidas = chavesPedidas(url);
  let minhas = [];
  try {
    const r = await env.DB.prepare(
      "SELECT chave, nivel, quando, visivel, nome, vistos, total FROM conquista " +
      "WHERE pessoa = ? ORDER BY quando DESC"
    ).bind(quem.id).all();
    minhas = (r.results || []).map((x) => ({
      chave: x.chave,
      nivel: Number(x.nivel) || 0,
      quando: Number(x.quando) || 0,
      visivel: x.visivel ? 1 : 0,
      nome: x.nome || "",
      vistos: Number(x.vistos) || 0,
      total: Number(x.total) || 0,
    }));
  } catch {}

  const raridade = {};
  try {
    const tot = await env.DB.prepare("SELECT COUNT(DISTINCT pessoa) AS n FROM conquista").first();
    const totalPerfis = Number(tot?.n) || 0;
    if (totalPerfis >= RARIDADE_AMOSTRA_MIN) {
      let rows;
      if (pedidas.length) {
        const marcas = pedidas.map(() => "?").join(",");
        const r = await env.DB.prepare(
          `SELECT chave, COUNT(DISTINCT pessoa) AS n FROM conquista WHERE chave IN (${marcas}) GROUP BY chave`
        ).bind(...pedidas).all();
        rows = r.results || [];
      } else {
        const r = await env.DB.prepare(
          "SELECT chave, COUNT(DISTINCT pessoa) AS n FROM conquista GROUP BY chave ORDER BY n DESC LIMIT 200"
        ).all();
        rows = r.results || [];
      }
      for (const row of rows) {
        raridade[row.chave] = Math.max(0, Math.min(1000, Math.round((Number(row.n) * 1000) / totalPerfis)));
      }
    }
  } catch {}

  const amigosNaTrilha = {};
  const chavesTrilha = pedidas.length ? pedidas : [...new Set(minhas.map((x) => x.chave))].slice(0, CHAVES_MAX);
  if (chavesTrilha.length) {
    try {
      const marcas = chavesTrilha.map((_, i) => `?${i + 2}`).join(",");
      const r = await env.DB.prepare(
        "SELECT cq.chave AS chave, p.id AS id, COALESCE(p.nome, '') AS nome, cq.nivel AS nivel " +
        "FROM conquista cq " +
        "JOIN pessoa p ON p.id = cq.pessoa " +
        "JOIN contato c1 ON c1.a = ?1 AND c1.b = cq.pessoa " +
        "JOIN contato c2 ON c2.a = cq.pessoa AND c2.b = ?1 " +
        `WHERE cq.chave IN (${marcas}) AND cq.pessoa <> ?1 AND cq.visivel = 1 AND p.alcance >= 1 ` +
        "AND NOT EXISTS (SELECT 1 FROM bloqueio b WHERE (b.quem = ?1 AND b.alvo = cq.pessoa) OR (b.quem = cq.pessoa AND b.alvo = ?1)) " +
        "ORDER BY cq.nivel DESC, cq.quando DESC, p.nome ASC"
      ).bind(quem.id, ...chavesTrilha).all();
      for (const row of r.results || []) {
        const lista = (amigosNaTrilha[row.chave] ||= []);
        if (lista.length < AMIGOS_TRILHA_MAX) {
          lista.push({ id: row.id, nome: row.nome || "", nivel: Number(row.nivel) || 1 });
        }
      }
    } catch {}
  }

  const mapa = await calcularMapa(env, quem.id);

  let comunidade = 0;
  try {
    const r = await env.DB.prepare(
      "SELECT COUNT(*) AS n FROM resenha WHERE pessoa = ? AND visivel = 1 AND (spoiler = 1 OR texto <> '')"
    ).bind(quem.id).first();
    comunidade = Number(r?.n) || 0;
  } catch {}

  return h.json({ minhas, raridade, amigosNaTrilha, mapa, comunidade });
}

export async function rotaCaca(rota, metodo, env, quem, corpo, url, h, fetchFn = fetch) {
  const pessoal = await rotaFilmografiaPessoal(rota, metodo, env, quem, corpo, url, h, fetchFn);
  if (pessoal) return pessoal;
  if (rota === "/v1/filmografia" && metodo === "GET") return rotaFilmografia(env, url, h, fetchFn);
  if (rota === "/v1/trilhas" && metodo === "GET") return h.json(catalogo(env));
  if (rota === "/v1/trilha" && metodo === "GET") {
    const id = String(url.searchParams.get("id") || "");
    const t = TRILHAS_PREMIOS[id];
    if (!t) return h.erro("trilha desconhecida", 404);
    return h.json({ id: t.id, nome: t.nome.en, ordem: t.ordem, filmes: t.filmes });
  }
  if (rota === "/v1/conquista" && metodo === "POST") return rotaConquista(env, quem, corpo, h);
  if (rota === "/v1/conquistas" && metodo === "GET") return rotaConquistas(env, quem, url, h);
  return null;
}
