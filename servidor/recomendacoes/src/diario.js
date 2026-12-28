// DIARIO POR PERFIL (cofre opcional). Plano: social-pessoal-plano.md 4.3, 6.5, 10.1.
// Tabelas: migracao-011-diario.sql. Mesma autenticacao das demais rotas (index.js
// resolve `quem` antes de chamar; `quem.id` ja inclui o perfil: nuvio:<sub>:<n>).
//
//   GET    /v1/diario/cofre            -> {"ligado":0|1}
//   POST   /v1/diario/cofre            {"ligado":0|1}   desligar APAGA tudo da pessoa
//   POST   /v1/diario/lote             {"itens":[...],"apagar":[{chave,quando}]}  (409 sem cofre)
//   GET    /v1/diario?desde=<ms>&limite=<n<=500>   -> {"itens":[...],"mais":0|1,"ate":<ms>}
//   DELETE /v1/diario                  apaga tudo, mantem o consentimento
//   GET    /v1/diario/letterboxd.csv[?parte=N]     CSV no formato de importacao deles
//   POST   /v1/diario/letterboxd       {"linhas":[...]}  (409 sem cofre)
//   GET    /v1/diario/pendentes        linhas do Letterboxd sem id
//   POST   /v1/diario/link             {"chave","quando"?,"url"}
//
// NUNCA buscamos pagina nenhuma do Letterboxd: so guardamos o link que a pessoa
// colou. Nada aqui chama a rede.
import { csvLetterboxd, dataParaEpoch, dataValida, epochParaData, linkReviewOk,
  tagsParaTexto, textoParaTags } from "./letterboxd.js";

export const DIARIO_CORPO_MAX = 64 * 1024;
export const DIARIO_CORPO_MAX_LB = 128 * 1024; // 500 linhas de titulo longo nao cabem em 64 KB
const LOTE_MAX = 200;
const LB_MAX = 500;
const PAGINA_MAX = 500;
const PENDENTES_MAX = 5000;
const CSV_PARTE_MAX = 1000000; // bytes, abaixo do 1 MB do importador
const CHAVE = /^[A-Za-z0-9:._-]{1,40}(_s\d{1,4}e\d{1,5})?$/;
const ORIGENS = new Set(["p", "t", "s", "c", "l", "m"]);

export const tabelaDiarioAusente = (err) =>
  /no such table:\s*diario/i.test(String(err?.message || err?.cause?.message || err || ""));

const inteiro = (v, min, max, padrao) => {
  if (v === undefined || v === null) return padrao;
  return Number.isInteger(v) && v >= min && v <= max ? v : NaN;
};
const texto = (v, max) => {
  if (v === undefined || v === null) return "";
  if (typeof v !== "string") return null;
  const s = v.replace(/[\u0000-\u001f\u007f]/g, " ").trim();
  return s.length <= max ? s : null;
};

// Valida um item do lote. Devolve o item limpo ou null.
function itemOk(it, t) {
  if (!it || typeof it !== "object") return null;
  if (typeof it.chave !== "string" || !CHAVE.test(it.chave)) return null;
  if (!Number.isInteger(it.quando) || it.quando <= 0 || it.quando >= t + 2 * 86400) return null;
  const o = { chave: it.chave, quando: it.quando };
  o.nota10 = inteiro(it.nota10, 0, 10, 0);
  o.flags = inteiro(it.flags, 0, 511, 0);
  o.tags = inteiro(it.tags, 0, 4095, 0);
  o.cor = inteiro(it.cor, 0, 16777215, 0);
  o.seg = inteiro(it.seg, 0, 2147483647, 0);
  o.hora = inteiro(it.hora, -1, 10000000, -1);
  o.tmdb = inteiro(it.tmdb, 0, 2000000000, 0);
  o.dormiu = inteiro(it.dormiu, 0, 2147483647, 0);
  o.dur = inteiro(it.dur, 0, 2147483647, 0);
  o.com = inteiro(it.com, 0, 2147483647, 0);
  o.ano = inteiro(it.ano, 0, 3000, 0);
  o.origem = it.origem === undefined ? "p" : it.origem;
  if (typeof o.origem !== "string" || !ORIGENS.has(o.origem)) return null;
  o.titulo = texto(it.titulo, 160);
  if (o.titulo === null) return null;
  for (const k of ["nota10", "flags", "tags", "cor", "seg", "hora", "tmdb", "dormiu", "dur", "com", "ano"])
    if (Number.isNaN(o[k])) return null;
  return o;
}

export async function cofreLigado(env, pessoa) {
  const r = await env.DB.prepare("SELECT ligado FROM diario_cofre WHERE pessoa = ?").bind(pessoa).first();
  return !!(r && r.ligado === 1);
}

export async function totalTitulosDiario(env, pessoa) {
  const r = await env.DB.prepare(
    "SELECT DISTINCT chave FROM diario WHERE pessoa = ? AND (flags & 256) = 0"
  ).bind(pessoa).all();
  const titulos = new Set();
  for (const row of r.results || []) {
    const base = String(row.chave || "").replace(/_s\d+e\d+$/, "");
    if (base) titulos.add(base);
  }
  return titulos.size;
}

// `atualizado` e estritamente crescente por pessoa: a pagina de restauracao corta por
// `atualizado > desde`, e dois lotes no mesmo milissegundo furariam a paginacao.
async function proximoAtualizado(env, pessoa) {
  const r = await env.DB.prepare(
    "SELECT MAX(m) AS m FROM (" +
    "SELECT MAX(atualizado) AS m FROM diario WHERE pessoa = ? " +
    "UNION ALL SELECT MAX(atualizado) AS m FROM diario_apagado WHERE pessoa = ? " +
    "UNION ALL SELECT rev AS m FROM diario_rev WHERE pessoa = ?)"
  ).bind(pessoa, pessoa, pessoa).first();
  return Math.max(Date.now(), (r && r.m ? r.m : 0) + 1);
}

const COLUNAS = "chave, quando, nota10, flags, tags, cor, seg, hora, origem, tmdb, dormiu, dur, com, titulo, ano, link, atualizado";
const CONFIANCA_SQL = (col) =>
  `CASE ${col} WHEN 'p' THEN 5 WHEN 't' THEN 4 WHEN 's' THEN 4 WHEN 'c' THEN 3 WHEN 'l' THEN 2 ELSE 1 END`;

export async function importarLetterboxd(env, pessoa, linhas, t, { ligarCofre = false } = {}) {
  if (!Array.isArray(linhas)) return { status: 400, corpo: { erro: "linhas invalidas" } };
  if (linhas.length > LB_MAX) return { status: 413, corpo: { erro: "lote grande" } };
  const ok = [];
  for (let i = 0; i < linhas.length; i++) {
    const l = linhaLbOk(linhas[i]);
    if (!l) return { status: 400, corpo: { erro: "linha invalida", indice: i } };
    ok.push(l);
  }
  let ligado = await cofreLigado(env, pessoa);
  if (!ligado) {
    if (!ligarCofre) return { status: 409, corpo: { erro: "cofre" } };
    await env.DB.prepare(
      "INSERT INTO diario_cofre (pessoa, ligado, quando) VALUES (?, 1, ?) " +
      "ON CONFLICT(pessoa) DO UPDATE SET ligado = 1, quando = excluded.quando"
    ).bind(pessoa, t).run();
    ligado = true;
  }
  let at = await proximoAtualizado(env, pessoa);
  const cmds = [];
  let casadas = 0, pendentes = 0;
  const jaPend = (await env.DB.prepare("SELECT COUNT(*) AS n FROM diario_lb_pendente WHERE pessoa = ?").bind(pessoa).first())?.n || 0;
  for (const l of ok) {
    const flags = 16 | (l.rever ? 1 : 0) | (l.link ? 128 : 0);
    if (l.chave) {
      casadas++;
      cmds.push(env.DB.prepare(
        "INSERT INTO diario (pessoa, chave, quando, nota10, flags, tags, origem, tmdb, titulo, ano, link, atualizado) " +
        "VALUES (?, ?, ?, ?, ?, ?, 'l', ?, ?, ?, ?, ?) " +
        "ON CONFLICT(pessoa, chave, quando) DO UPDATE SET " +
        "nota10 = CASE WHEN excluded.nota10 > 0 THEN excluded.nota10 ELSE diario.nota10 END, " +
        "flags = diario.flags | excluded.flags, tags = diario.tags | excluded.tags, " +
        "tmdb = CASE WHEN excluded.tmdb > 0 THEN excluded.tmdb ELSE diario.tmdb END, " +
        "titulo = CASE WHEN diario.titulo = '' THEN excluded.titulo ELSE diario.titulo END, " +
        "ano = CASE WHEN diario.ano = 0 THEN excluded.ano ELSE diario.ano END, " +
        "link = CASE WHEN diario.link <> '' THEN diario.link ELSE excluded.link END, atualizado = excluded.atualizado")
        .bind(pessoa, l.chave, l.quando, l.nota10, flags, l.tags, l.tmdb, l.titulo, l.ano, l.link, at++));
      cmds.push(env.DB.prepare(
        "DELETE FROM diario_apagado WHERE pessoa = ? AND chave = ? AND quando = ?").bind(pessoa, l.chave, l.quando));
    } else {
      if (jaPend + pendentes >= PENDENTES_MAX) return { status: 409, corpo: { erro: "pendentes cheio" } };
      pendentes++;
      cmds.push(env.DB.prepare(
        "INSERT INTO diario_lb_pendente (pessoa, titulo, ano, quando, nota10, flags, tags, link, criado) " +
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?) ON CONFLICT(pessoa, titulo, ano, quando) DO UPDATE SET " +
        "nota10 = excluded.nota10, flags = excluded.flags, tags = excluded.tags, link = excluded.link")
        .bind(pessoa, l.titulo, l.ano, l.quando, l.nota10, flags, l.tags, l.link, t));
    }
  }
  if (casadas > 0)
    cmds.push(env.DB.prepare(
      "INSERT INTO diario_rev (pessoa, rev) VALUES (?, 1) ON CONFLICT(pessoa) DO UPDATE SET rev = diario_rev.rev + 1")
      .bind(pessoa));
  if (cmds.length) await env.DB.batch(cmds);
  return { status: 200, corpo: { casadas, pendentes } };
}

export async function gravarLinkDiario(env, pessoa, chave, u, quando) {
  if (typeof chave !== "string" || !CHAVE.test(chave)) return { status: 400, corpo: { erro: "chave invalida" } };
  if (!linkReviewOk(u)) return { status: 400, corpo: { erro: "link invalido" } };
  if (quando !== undefined && (!Number.isInteger(quando) || quando <= 0)) return { status: 400, corpo: { erro: "quando invalido" } };
  if (quando === undefined) {
    const r = await env.DB.prepare("SELECT quando FROM diario WHERE pessoa = ? AND chave = ? ORDER BY quando DESC LIMIT 1")
      .bind(pessoa, chave).first();
    if (!r) return { status: 404, corpo: { erro: "entrada desconhecida" } };
    quando = r.quando;
  }
  const at = await proximoAtualizado(env, pessoa);
  const r = await env.DB.prepare(
    "UPDATE diario SET link = ?, flags = flags | 128, atualizado = ? WHERE pessoa = ? AND chave = ? AND quando = ?")
    .bind(u, at, pessoa, chave, quando).run();
  if (!(r?.meta?.changes > 0)) return { status: 404, corpo: { erro: "entrada desconhecida" } };
  await env.DB.prepare(
    "INSERT INTO diario_rev (pessoa, rev) VALUES (?, 1) ON CONFLICT(pessoa) DO UPDATE SET rev = diario_rev.rev + 1")
    .bind(pessoa).run();
  return { status: 200, corpo: { ok: 1, quando } };
}

export async function marcarCoracaoDiario(env, pessoa, chave, amei) {
  if (!(await cofreLigado(env, pessoa))) return;
  const ult = await env.DB.prepare(
    "SELECT quando FROM diario WHERE pessoa = ? AND chave = ? ORDER BY quando DESC LIMIT 1"
  ).bind(pessoa, chave).first();
  if (!ult) return;
  const at = await proximoAtualizado(env, pessoa);
  await env.DB.batch([
    env.DB.prepare(
      "UPDATE diario SET flags = CASE WHEN ? = 1 THEN (flags | 4) ELSE (flags & ~4) END, atualizado = ? " +
      "WHERE pessoa = ? AND chave = ? AND quando = ?"
    ).bind(amei ? 1 : 0, at, pessoa, chave, ult.quando),
    env.DB.prepare(
      "INSERT INTO diario_rev (pessoa, rev) VALUES (?, 1) ON CONFLICT(pessoa) DO UPDATE SET rev = diario_rev.rev + 1"
    ).bind(pessoa),
  ]);
}

export async function rotaDiario(rota, metodo, env, quem, corpo, url, h) {
  if (rota !== "/v1/diario" && !rota.startsWith("/v1/diario/")) return null;
  const { json, erro, agora } = h;
  const pessoa = quem.id;
  const t = agora();

  if (rota === "/v1/diario/cofre") {
    if (metodo === "GET") return json({ ligado: (await cofreLigado(env, pessoa)) ? 1 : 0 });
    if (metodo !== "POST") return erro("metodo", 405);
    const v = corpo?.ligado;
    const lig = v === 1 || v === true ? 1 : v === 0 || v === false ? 0 : -1;
    if (lig < 0) return erro("ligado invalido", 400);
    const grava = env.DB.prepare(
      "INSERT INTO diario_cofre (pessoa, ligado, quando) VALUES (?, ?, ?) " +
      "ON CONFLICT(pessoa) DO UPDATE SET ligado = excluded.ligado, quando = excluded.quando").bind(pessoa, lig, t);
    // DESLIGAR APAGA: o consentimento e a unica razao de os dados estarem aqui.
    if (lig === 0) await env.DB.batch([
      env.DB.prepare("DELETE FROM diario WHERE pessoa = ?").bind(pessoa),
      env.DB.prepare("DELETE FROM diario_apagado WHERE pessoa = ?").bind(pessoa),
      env.DB.prepare("DELETE FROM diario_rev WHERE pessoa = ?").bind(pessoa),
      env.DB.prepare("DELETE FROM diario_lb_pendente WHERE pessoa = ?").bind(pessoa), grava]);
    else await grava.run();
    return json({ ligado: lig });
  }

  if (rota === "/v1/diario" && metodo === "DELETE") {
    await env.DB.batch([
      env.DB.prepare("DELETE FROM diario WHERE pessoa = ?").bind(pessoa),
      env.DB.prepare("DELETE FROM diario_apagado WHERE pessoa = ?").bind(pessoa),
      env.DB.prepare("DELETE FROM diario_rev WHERE pessoa = ?").bind(pessoa),
      env.DB.prepare("DELETE FROM diario_lb_pendente WHERE pessoa = ?").bind(pessoa)]);
    return json({ ok: 1 });
  }

  if (rota === "/v1/diario" && metodo === "GET") {
    let desde = 0, lim = PAGINA_MAX;
    const d = url.searchParams.get("desde"), l = url.searchParams.get("limite");
    if (d !== null) { if (!/^\d{1,15}$/.test(d)) return erro("desde invalido", 400); desde = parseInt(d, 10); }
    if (l !== null) { if (!/^\d{1,4}$/.test(l)) return erro("limite invalido", 400); lim = Math.min(PAGINA_MAX, Math.max(1, parseInt(l, 10))); }
    const [r, rd, rr] = await env.DB.batch([
      env.DB.prepare(`SELECT ${COLUNAS} FROM diario WHERE pessoa = ? AND atualizado > ? ORDER BY atualizado LIMIT ?`)
        .bind(pessoa, desde, lim + 1),
      env.DB.prepare("SELECT chave, quando, atualizado FROM diario_apagado WHERE pessoa = ? AND atualizado > ? ORDER BY atualizado LIMIT ?")
        .bind(pessoa, desde, lim + 1),
      env.DB.prepare("SELECT rev FROM diario_rev WHERE pessoa = ?").bind(pessoa),
    ]);
    const rows = r.results || [];
    const delRows = rd.results || [];
    const misto = [];
    for (const x of rows) misto.push({ tipo: 0, atualizado: x.atualizado, d: x });
    for (const x of delRows) misto.push({ tipo: 1, atualizado: x.atualizado, d: x });
    misto.sort((a, b) => a.atualizado - b.atualizado);
    const mais = misto.length > lim ? 1 : 0;
    const fatia = misto.slice(0, lim);
    const itens = [], apagados = [];
    for (const x of fatia) (x.tipo === 0 ? itens : apagados).push(x.d);
    const ate = fatia.length ? fatia[fatia.length - 1].atualizado : desde;
    const rev = rr?.results?.[0]?.rev || 0;
    return json({ itens, apagados, mais, ate, rev });
  }

  if (rota === "/v1/diario/lote" && metodo === "POST") {
    const itens = corpo?.itens === undefined ? [] : corpo.itens;
    const apagar = corpo?.apagar === undefined ? [] : corpo.apagar;
    if (!Array.isArray(itens) || !Array.isArray(apagar)) return erro("lote invalido", 400);
    if (itens.length > LOTE_MAX || apagar.length > LOTE_MAX) return erro("lote grande", 413);
    const limpos = [];
    for (let i = 0; i < itens.length; i++) {
      const o = itemOk(itens[i], t);
      if (!o) return json({ erro: "item invalido", indice: i }, 400);
      limpos.push(o);
    }
    const dels = [];
    for (let i = 0; i < apagar.length; i++) {
      const a = apagar[i];
      if (!a || typeof a.chave !== "string" || !CHAVE.test(a.chave) || !Number.isInteger(a.quando) || a.quando <= 0)
        return json({ erro: "apagar invalido", indice: i }, 400);
      dels.push(a);
    }
    if (!(await cofreLigado(env, pessoa))) return erro("cofre", 409);
    if (!limpos.length && !dels.length) {
      const rr = await env.DB.prepare("SELECT rev FROM diario_rev WHERE pessoa = ?").bind(pessoa).first();
      return json({ ok: 1, gravadas: 0, apagadas: 0, rev: rr?.rev || 0 });
    }
    let at = await proximoAtualizado(env, pessoa);
    const cmds = [];
    // O link ja guardado nao some quando a TV reenvia a linha (a TV nao conhece o
    // link), e a flag 128 acompanha o link. Merge por campo nao zera dados ja
    // preenchidos quando o lado novo vier 0/vazio.
    for (const o of limpos) {
      cmds.push(env.DB.prepare(
        `INSERT INTO diario (pessoa, ${COLUNAS.replace(" link,", "")}) ` +
        "SELECT ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ? " +
        "WHERE EXISTS (SELECT 1 FROM diario_cofre WHERE pessoa = ? AND ligado = 1) " +
        "ON CONFLICT(pessoa, chave, quando) DO UPDATE SET " +
        "nota10 = CASE WHEN excluded.nota10 > 0 THEN excluded.nota10 ELSE diario.nota10 END, " +
        "flags = excluded.flags | (CASE WHEN diario.link <> '' THEN 128 ELSE 0 END), " +
        "tags = CASE WHEN excluded.tags > 0 THEN excluded.tags ELSE diario.tags END, " +
        "cor = CASE WHEN excluded.cor > 0 THEN excluded.cor ELSE diario.cor END, " +
        "seg = CASE WHEN excluded.seg > 0 THEN excluded.seg ELSE diario.seg END, " +
        "hora = CASE WHEN excluded.hora >= 0 THEN excluded.hora ELSE diario.hora END, " +
        `origem = CASE WHEN ${CONFIANCA_SQL("excluded.origem")} >= ${CONFIANCA_SQL("diario.origem")} THEN excluded.origem ELSE diario.origem END, ` +
        "tmdb = CASE WHEN excluded.tmdb > 0 THEN excluded.tmdb ELSE diario.tmdb END, " +
        "dormiu = CASE WHEN excluded.dormiu > 0 THEN excluded.dormiu ELSE diario.dormiu END, " +
        "dur = CASE WHEN excluded.dur > 0 THEN excluded.dur ELSE diario.dur END, " +
        "com = diario.com | excluded.com, " +
        "titulo = CASE WHEN excluded.titulo <> '' THEN excluded.titulo ELSE diario.titulo END, " +
        "ano = CASE WHEN excluded.ano > 0 THEN excluded.ano ELSE diario.ano END, " +
        "atualizado = excluded.atualizado")
        .bind(pessoa, o.chave, o.quando, o.nota10, o.flags, o.tags, o.cor, o.seg, o.hora, o.origem, o.tmdb,
          o.dormiu, o.dur, o.com, o.titulo, o.ano, at++, pessoa));
      cmds.push(env.DB.prepare(
        "DELETE FROM diario_apagado WHERE pessoa = ? AND chave = ? AND quando = ? " +
        "AND EXISTS (SELECT 1 FROM diario_cofre WHERE pessoa = ? AND ligado = 1)")
        .bind(pessoa, o.chave, o.quando, pessoa));
    }
    for (const a of dels) {
      cmds.push(env.DB.prepare(
        "DELETE FROM diario WHERE pessoa = ? AND chave = ? AND quando = ? " +
        "AND EXISTS (SELECT 1 FROM diario_cofre WHERE pessoa = ? AND ligado = 1)")
        .bind(pessoa, a.chave, a.quando, pessoa));
      cmds.push(env.DB.prepare(
        "INSERT INTO diario_apagado (pessoa, chave, quando, atualizado) " +
        "SELECT ?, ?, ?, ? WHERE EXISTS (SELECT 1 FROM diario_cofre WHERE pessoa = ? AND ligado = 1) " +
        "ON CONFLICT(pessoa, chave, quando) DO UPDATE SET atualizado = excluded.atualizado")
        .bind(pessoa, a.chave, a.quando, at++, pessoa));
    }
    cmds.push(env.DB.prepare(
      "INSERT INTO diario_rev (pessoa, rev) " +
      "SELECT ?, 1 WHERE EXISTS (SELECT 1 FROM diario_cofre WHERE pessoa = ? AND ligado = 1) " +
      "ON CONFLICT(pessoa) DO UPDATE SET rev = diario_rev.rev + 1")
      .bind(pessoa, pessoa));
    cmds.push(env.DB.prepare("SELECT ligado FROM diario_cofre WHERE pessoa = ?").bind(pessoa));
    cmds.push(env.DB.prepare("SELECT rev FROM diario_rev WHERE pessoa = ?").bind(pessoa));
    const res = await env.DB.batch(cmds);
    if (res[cmds.length - 2]?.results?.[0]?.ligado !== 1) return erro("cofre", 409);
    let gravadas = 0, apagadas = 0;
    for (let i = 0; i < limpos.length; i++) gravadas += res[i * 2]?.meta?.changes || 0;
    for (let i = 0; i < dels.length; i++) apagadas += res[limpos.length * 2 + i * 2]?.meta?.changes || 0;
    const rev = res[cmds.length - 1]?.results?.[0]?.rev || 0;
    return json({ ok: 1, gravadas, apagadas, rev });
  }

  if (rota === "/v1/diario/letterboxd.csv" && metodo === "GET") {
    return exportarLetterboxdCsv(env, pessoa, url.searchParams.get("parte"), h);
  }

  if (rota === "/v1/diario/letterboxd" && metodo === "POST") {
    const r = await importarLetterboxd(env, pessoa, corpo?.linhas, t);
    return r.status === 200 ? json(r.corpo) : json(r.corpo, r.status);
  }

  if (rota === "/v1/diario/pendentes" && metodo === "GET") {
    const r = await env.DB.prepare(
      "SELECT titulo, ano, quando, nota10, flags, tags, link FROM diario_lb_pendente WHERE pessoa = ? " +
      "ORDER BY quando DESC, titulo LIMIT ?").bind(pessoa, PAGINA_MAX).all();
    const n = (await env.DB.prepare("SELECT COUNT(*) AS n FROM diario_lb_pendente WHERE pessoa = ?").bind(pessoa).first())?.n || 0;
    return json({ total: n, itens: r.results || [] });
  }

  if (rota === "/v1/diario/link" && metodo === "POST") {
    const r = await gravarLinkDiario(env, pessoa, corpo?.chave, corpo?.url, corpo?.quando);
    return json(r.corpo, r.status);
  }

  return erro("rota desconhecida", 404);
}

// Linha de importacao do Letterboxd. `chave` vazia = nao casou com id.
export function linhaLbOk(l) {
  if (!l || typeof l !== "object") return null;
  const titulo = texto(l.titulo, 160);
  if (!titulo) return null;
  const ano = inteiro(l.ano, 0, 3000, 0);
  if (Number.isNaN(ano)) return null;
  if (!dataValida(l.data)) return null;
  const nota10 = inteiro(l.nota10, 0, 10, 0);
  if (Number.isNaN(nota10)) return null;
  const rever = l.rever === undefined ? 0 : l.rever === 1 || l.rever === true ? 1 : l.rever === 0 || l.rever === false ? 0 : -1;
  if (rever < 0) return null;
  if (l.tags !== undefined && (typeof l.tags !== "string" || l.tags.length > 400)) return null;
  let link = "";
  if (l.link !== undefined && l.link !== "") {
    if (!linkReviewOk(l.link)) return null;
    link = l.link;
  }
  let chave = "", tmdb = 0;
  if (l.imdb !== undefined && l.imdb !== "") {
    if (typeof l.imdb !== "string" || !/^tt\d{1,10}$/.test(l.imdb)) return null;
    chave = l.imdb;
  }
  if (l.tmdb !== undefined && l.tmdb !== 0 && l.tmdb !== "") {
    const n = typeof l.tmdb === "string" && /^\d{1,10}$/.test(l.tmdb) ? parseInt(l.tmdb, 10) : l.tmdb;
    if (!Number.isInteger(n) || n < 1 || n > 2000000000) return null;
    tmdb = n;
    if (!chave) chave = "tmdb:" + n;
  }
  return { titulo, ano, quando: dataParaEpoch(l.data), nota10, rever, tags: textoParaTags(l.tags), link, chave, tmdb };
}

export async function exportarLetterboxdCsv(env, pessoa, parteParam, h, { comResenha = false, pessoaResenha = pessoa, legado = null } = {}) {
  const { erro } = h;
  let parte = 1;
  const p = parteParam === undefined || parteParam === null ? null : String(parteParam);
  if (p !== null) {
    if (!/^\d{1,3}$/.test(p) || p === "0" || /^0\d/.test(p)) return erro("parte invalida", 400);
    parte = parseInt(p, 10);
  }
  const r = await env.DB.prepare(
    "SELECT chave, quando, nota10, flags, tags, tmdb, titulo, ano FROM diario " +
    "WHERE pessoa = ? AND chave NOT GLOB '*_s[0-9]*e[0-9]*' AND (flags & 256) = 0 ORDER BY quando, chave LIMIT 50000")
    .bind(pessoa).all();
  let resenhasPorImdb = null;
  if (comResenha) {
    resenhasPorImdb = new Map();
    try {
      // A versao atual tem precedencia inclusive se o texto foi apagado.
      const rs = await env.DB.prepare(
        "SELECT r.imdb, r.texto FROM resenha r WHERE r.pessoa IN (?1, ?2) AND r.texto <> '' " +
        "AND (r.pessoa = ?1 OR NOT EXISTS (SELECT 1 FROM resenha c WHERE c.pessoa = ?1 AND c.imdb = r.imdb))"
      ).bind(pessoaResenha, legado).all();
      for (const x of rs.results || []) resenhasPorImdb.set(x.imdb, x.texto);
    } catch {}
  }
  const linhas = (r.results || []).filter((x) => !/_s\d+e\d+$/.test(x.chave)).map((x) => {
    let imdb = "", tmdb = x.tmdb || "";
    if (/^tt\d+$/.test(x.chave)) imdb = x.chave;
    else if (/^tmdb:\d+$/.test(x.chave)) tmdb = parseInt(x.chave.slice(5), 10);
    const review = imdb && resenhasPorImdb ? (resenhasPorImdb.get(imdb) || "") : "";
    return { titulo: x.titulo, ano: x.ano || "", imdb, tmdb, data: epochParaData(x.quando), nota10: x.nota10,
      rever: x.flags & 1, tags: tagsParaTexto(x.tags), review };
  });
  // Cortes por tamanho em bytes: cada parte leva o cabecalho e fica sob 1 MB.
  const partes = [];
  let atual = [], bytes = 0;
  const enc = new TextEncoder();
  for (const l of linhas) {
    const b = enc.encode(csvLetterboxd([l], false)).length;
    if (atual.length && bytes + b > CSV_PARTE_MAX) { partes.push(atual); atual = []; bytes = 0; }
    atual.push(l); bytes += b;
  }
  if (atual.length || !partes.length) partes.push(atual);
  if (parte > partes.length) return erro("parte inexistente", 404);
  return new Response("\ufeff" + csvLetterboxd(partes[parte - 1]), { status: 200, headers: {
    "content-type": "text/csv; charset=utf-8",
    "content-disposition": `attachment; filename="nuvio-letterboxd-${parte}.csv"`,
    "x-partes": String(partes.length),
    "access-control-allow-origin": "*",
    "access-control-expose-headers": "x-partes, content-disposition",
    "cache-control": "no-store" } });
}
