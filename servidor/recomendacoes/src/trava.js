// TRAVA DE SERIE (social & pessoal, Onda 1 + amigos na Onda 4). Plano:
// docs/plans/social-pessoal/social-pessoal-plano.md secoes 5 e 10.2.
// Tabelas: migracao-012-trava.sql (sem migracao nova).
// Mesma autenticacao das demais rotas (index.js resolve `quem` antes).
//
//   GET  /v1/travas                minhas travas + convites + licencas (ETag)
//   POST /v1/trava                 criar {serie, titulo, poster, modo, pin, membros:[pessoa]}
//   POST /v1/trava/aceitar         {id}
//   POST /v1/trava/recusar         {id}
//   POST /v1/trava/modo            {id, modo}       0 juntos, 1 separados
//   POST /v1/trava/pin             {id, pin}        0 | 1
//   POST /v1/trava/pausar          {id, pausada}    0 | 1
//   POST /v1/trava/membros         {id, membros:[pessoa]}   troca a lista (quem pede fica)
//   POST /v1/trava/sair            {id}
//   POST /v1/trava/apagar          {id}
//   POST /v1/trava/passo           {id, t, e, pessoa?, desfazer?}
//   POST /v1/trava/licenca         {id, t, e}
//   POST /v1/trava/licenca/responder {id, de, ep, permitir}
//
// PRIVACIDADE: a posicao de um membro so sai para os OUTROS MEMBROS daquela
// trava, e so a desta serie. Independe do `alcance`: e um gesto explicito.
//
// O PASSO DE OUTRO PERFIL: no modo Juntos a TV marca o episodio para todos os
// membros que estavam no sofa, entao `pessoa` pode ser outro perfil DA MESMA
// CONTA que seja membro. Nunca de outra conta.

const MEMBROS_MAX = 8;
const TRAVAS_MAX = 30;           // ativas por pessoa
const CRIAR_HORA = 20;           // travas criadas por hora por pessoa
const LICENCA_JANELA = 600;      // pedidos pendentes dos ultimos 10 min
const SERIE_OK = /^[a-z0-9][a-z0-9_.-]{0,30}$/i;   // "tt123", "tmdb.55"... sem ':'
const EP_OK = /^T\d{1,3}E\d{1,4}$/;

const hex = (n) => [...crypto.getRandomValues(new Uint8Array(n))]
  .map((b) => b.toString(16).padStart(2, "0")).join("");

async function revDe(env, pessoa) {
  try {
    const r = await env.DB.prepare("SELECT rev FROM trava_rev WHERE pessoa = ?").bind(pessoa).first();
    return r ? r.rev : 0;
  } catch {
    return 0;                    // migracao 012 ainda nao aplicada
  }
}

// /v1/rec chama isto (index.js). 0 sem a tabela.
export async function travaRev(env, pessoa) { return revDe(env, pessoa); }

function sobeRev(env, pessoas) {
  return [...new Set(pessoas)].map((p) => env.DB.prepare(
    "INSERT INTO trava_rev (pessoa, rev) VALUES (?, 1) " +
    "ON CONFLICT(pessoa) DO UPDATE SET rev = trava_rev.rev + 1").bind(p));
}

async function membrosDe(env, id) {
  const r = await env.DB.prepare(
    "SELECT m.pessoa, m.estado, m.temporada AS t, m.episodio AS e, m.passo_em AS em, " +
    "COALESCE(p.nome, '') AS nome, COALESCE(p.avatar, '') AS av " +
    "FROM trava_membro m LEFT JOIN pessoa p ON p.id = m.pessoa " +
    "WHERE m.trava = ? AND m.estado <> 2 ORDER BY m.rowid").bind(id).all();
  return r.results || [];
}

async function licencasDe(env, id, t) {
  const r = await env.DB.prepare(
    "SELECT de, ep, criado, resposta FROM trava_licenca " +
    "WHERE trava = ? AND (criado >= ? OR resposta <> -1) ORDER BY criado DESC LIMIT 16"
  ).bind(id, t - LICENCA_JANELA).all();
  return (r.results || []).map((x) => ({
    de: x.de, ep: x.ep, criado: x.criado, resposta: x.resposta,
  }));
}

async function travaPara(env, quem, id, estados) {
  if (typeof id !== "string" || !/^[0-9a-f]{32}$/.test(id)) return null;
  const tv = await env.DB.prepare("SELECT * FROM trava WHERE id = ?").bind(id).first();
  if (!tv) return null;
  const eu = await env.DB.prepare(
    "SELECT estado FROM trava_membro WHERE trava = ? AND pessoa = ?").bind(id, quem.id).first();
  if (!eu || !estados.includes(eu.estado)) return null;
  return { tv, estado: eu.estado };
}

async function minhaTrava(env, quem, id) {
  const r = await travaPara(env, quem, id, [1]);
  return r ? r.tv : null;
}

const bloqueadoPar = (db, a, b) =>
  db.prepare("SELECT 1 FROM bloqueio WHERE (quem = ? AND alvo = ?) OR (quem = ? AND alvo = ?)")
    .bind(a, b, b, a).first();

async function saoAmigosConfirmados(db, a, b) {
  const r = await db.prepare(
    "SELECT 1 FROM contato c1 JOIN contato c2 ON c2.a = c1.b AND c2.b = c1.a " +
    "WHERE c1.a = ? AND c1.b = ? " +
    "AND NOT EXISTS (SELECT 1 FROM bloqueio bq WHERE (bq.quem = ? AND bq.alvo = ?) OR (bq.quem = ? AND bq.alvo = ?))"
  ).bind(a, b, a, b, b, a).first();
  return !!r;
}

function temAmigosLista(pessoas, mesmaConta) {
  if (!pessoas.length) return false;
  const base = pessoas[0];
  return pessoas.some((p) => !/^nuvio:/.test(p) || !mesmaConta(p, base));
}

// Lista de membros pedida pelo cliente: strings, sem repetir, da MESMA CONTA
// (estado = 1) ou amigos confirmados sem bloqueio (estado = 0), com quem pede
// incluido. null = recusada.
async function membrosValidos(env, quem, lista, mesmaConta, existentes = [], criador = "") {
  if (!Array.isArray(lista)) return null;
  const v = [{ pessoa: quem.id, amigo: !/^nuvio:/.test(quem.id) }];
  const vistos = new Set([quem.id]);
  for (const p of lista) {
    if (typeof p !== "string" || !p || p.length > 96 || /[\x00-\x1f]/.test(p)) return null;
    if (vistos.has(p)) continue;
    if (/^nuvio:/.test(quem.id) && mesmaConta(p, quem.id)) {
      if (!/^nuvio:[^:]+(:\d{1,2})?$/.test(p)) return null;
      vistos.add(p);
      v.push({ pessoa: p, amigo: false });
      continue;
    }
    if (await bloqueadoPar(env.DB, quem.id, p)) return null;
    const amigoDireto = await saoAmigosConfirmados(env.DB, quem.id, p);
    const jaDaContaCriadora = !amigoDireto && criador && mesmaConta(criador, quem.id) &&
      existentes.includes(p) && await saoAmigosConfirmados(env.DB, criador, p);
    if (!amigoDireto && !jaDaContaCriadora) return null;
    vistos.add(p);
    v.push({ pessoa: p, amigo: true });
  }
  return v.length >= 2 && v.length <= MEMBROS_MAX ? v : null;
}

function saida(t, membros, licencas, quemId, mesmaConta) {
  return {
    id: t.id, serie: t.serie, titulo: t.titulo, poster: t.poster, modo: t.modo,
    pin: t.pin, pausada: t.pausada, criador: t.criador, criado: t.criado,
    atualizado: t.atualizado,
    // `membros` e `licencas` POR ULTIMO: o leitor da TV (js.h) le os campos
    // escalares da trava antes de entrar nos arrays.
    membros: membros.map((m) => ({
      pessoa: m.pessoa, estado: m.estado, t: m.t, e: m.e, em: m.em,
      ...(!quemId || !/^nuvio:/.test(m.pessoa) || !mesmaConta(m.pessoa, quemId)
        ? { nome: m.nome || "", av: m.av || "" } : {}),
    })),
    licencas: licencas || [],
  };
}

async function listar(env, quem, t, mesmaConta) {
  const r = await env.DB.prepare(
    "SELECT t.* FROM trava t JOIN trava_membro m ON m.trava = t.id " +
    "WHERE m.pessoa = ? AND m.estado IN (0, 1) ORDER BY t.atualizado DESC LIMIT ?")
    .bind(quem.id, TRAVAS_MAX).all();
  const out = [];
  for (const tv of r.results || []) {
    out.push(saida(tv, await membrosDe(env, tv.id), await licencasDe(env, tv.id, t), quem.id, mesmaConta));
  }
  return out;
}

export async function rotaTrava(rota, metodo, env, quem, corpo, h, req, { limitar, mesmaConta }) {
  if (!rota.startsWith("/v1/trava")) return null;
  const { json, erro, agora, limpar } = h;
  const t = agora();
  const conta = /^nuvio:/.test(quem.id);

  if (rota === "/v1/travas" && metodo === "GET") {
    const rev = await revDe(env, quem.id);
    const etag = `"tv-${quem.id.length}-${rev}"`;
    if (req && req.headers.get("if-none-match") === etag)
      return new Response(null, { status: 304, headers: { etag, "access-control-allow-origin": "*",
        "access-control-expose-headers": "etag" } });
    return json({ rev, travas: await listar(env, quem, t, mesmaConta) }, 200, { etag });
  }
  if (metodo !== "POST") return erro("rota desconhecida", 404);

  if (rota === "/v1/trava") {
    // Sem conta Nuvio nao ha criacao de travas com perfis da conta.
    if (!conta) return erro("trava precisa da conta Nuvio", 403);
    const serie = typeof corpo?.serie === "string" ? corpo.serie : "";
    if (!SERIE_OK.test(serie)) return erro("serie invalida", 400);
    const membros = await membrosValidos(env, quem, corpo?.membros, mesmaConta);
    if (!membros) return erro("membros invalidos (2 a 8 perfis da conta ou amigos)", 400);
    const ativas = await env.DB.prepare(
      "SELECT COUNT(*) AS n FROM trava_membro WHERE pessoa = ? AND estado = 1").bind(quem.id).first();
    if ((ativas?.n || 0) >= TRAVAS_MAX) return erro("travas demais", 429);
    if (!(await limitar(env, `trava:${quem.id}`, CRIAR_HORA, 3600, t))) return erro("devagar", 429);
    const pessoas = membros.map((m) => m.pessoa);
    const comAmigos = temAmigosLista(pessoas, mesmaConta);
    const modo = comAmigos ? 1 : (corpo?.modo === 0 ? 0 : 1);
    const pin = comAmigos ? 0 : (corpo?.pin ? 1 : 0);
    const id = hex(16);
    await env.DB.batch([
      env.DB.prepare(
        "INSERT INTO trava (id, serie, titulo, poster, modo, pin, criador, criado, atualizado, pausada) " +
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 0)").bind(id, serie, limpar(corpo?.titulo, 160),
        /^https:\/\//.test(corpo?.poster || "") ? limpar(corpo.poster, 400) : "",
        modo, pin, quem.id, t, t),
      ...membros.map((m) => env.DB.prepare(
        "INSERT INTO trava_membro (trava, pessoa, estado) VALUES (?, ?, ?)").bind(id, m.pessoa, m.amigo ? 0 : 1)),
      ...sobeRev(env, pessoas),
    ]);
    const tv = await env.DB.prepare("SELECT * FROM trava WHERE id = ?").bind(id).first();
    return json({ id, trava: saida(tv, await membrosDe(env, id), [], quem.id, mesmaConta) });
  }

  if (rota === "/v1/trava/aceitar") {
    const ach = await travaPara(env, quem, corpo?.id, [0, 1]);
    if (!ach) return erro("trava desconhecida", 404);
    const { tv, estado } = ach;
    if (estado === 1) {
      return json({
        ok: 1, mudou: 0,
        trava: saida(tv, await membrosDe(env, tv.id), await licencasDe(env, tv.id, t), quem.id, mesmaConta),
      });
    }
    const ativas = await env.DB.prepare(
      "SELECT COUNT(*) AS n FROM trava_membro WHERE pessoa = ? AND estado = 1").bind(quem.id).first();
    if ((ativas?.n || 0) >= TRAVAS_MAX) return erro("travas demais", 429);
    const membros = await membrosDe(env, tv.id);
    const todos = membros.map((m) => m.pessoa);
    await env.DB.batch([
      env.DB.prepare("UPDATE trava_membro SET estado = 1 WHERE trava = ? AND pessoa = ? AND estado = 0")
        .bind(tv.id, quem.id),
      env.DB.prepare("UPDATE trava SET atualizado = ? WHERE id = ?").bind(t, tv.id),
      ...sobeRev(env, todos),
    ]);
    const nova = await env.DB.prepare("SELECT * FROM trava WHERE id = ?").bind(tv.id).first();
    return json({
      ok: 1, mudou: 1,
      trava: saida(nova, await membrosDe(env, tv.id), await licencasDe(env, tv.id, t), quem.id, mesmaConta),
    });
  }

  if (rota === "/v1/trava/recusar") {
    const ach = await travaPara(env, quem, corpo?.id, [0]);
    if (!ach) return erro("convite desconhecido", 404);
    const { tv } = ach;
    const membros = await membrosDe(env, tv.id);
    const todos = membros.map((m) => m.pessoa);
    const resto = todos.filter((p) => p !== quem.id);
    if (resto.length < 2) return apagar(env, tv, todos, json);
    await env.DB.batch([
      env.DB.prepare("UPDATE trava_membro SET estado = 2 WHERE trava = ? AND pessoa = ?").bind(tv.id, quem.id),
      env.DB.prepare("UPDATE trava SET atualizado = ? WHERE id = ?").bind(t, tv.id),
      ...sobeRev(env, todos),
    ]);
    const nova = await env.DB.prepare("SELECT * FROM trava WHERE id = ?").bind(tv.id).first();
    return json({
      ok: 1,
      trava: nova ? saida(nova, await membrosDe(env, tv.id), await licencasDe(env, tv.id, t), quem.id, mesmaConta) : null,
    });
  }

  const tv = await minhaTrava(env, quem, corpo?.id);
  if (!tv) return erro("trava desconhecida", 404);
  const membros = await membrosDe(env, tv.id);
  const todos = membros.map((m) => m.pessoa);
  const comAmigos = temAmigosLista(todos, mesmaConta);
  const mexer = async (sql, ...v) => {
    await env.DB.batch([
      env.DB.prepare(sql).bind(...v),
      env.DB.prepare("UPDATE trava SET atualizado = ? WHERE id = ?").bind(t, tv.id),
      ...sobeRev(env, todos),
    ]);
    const nova = await env.DB.prepare("SELECT * FROM trava WHERE id = ?").bind(tv.id).first();
    return json({
      ok: 1,
      trava: nova ? saida(nova, await membrosDe(env, tv.id), await licencasDe(env, tv.id, t), quem.id, mesmaConta) : null,
    });
  };

  if (rota === "/v1/trava/modo") {
    const modo = corpo?.modo === 0 ? 0 : 1;
    if (comAmigos && modo === 0) return erro("com amigos, o modo e Sem passar na frente", 400);
    return mexer("UPDATE trava SET modo = ? WHERE id = ?", modo, tv.id);
  }
  if (rota === "/v1/trava/pin")
    return mexer("UPDATE trava SET pin = ? WHERE id = ?", comAmigos ? 0 : (corpo?.pin ? 1 : 0), tv.id);
  if (rota === "/v1/trava/pausar")
    return mexer("UPDATE trava SET pausada = ? WHERE id = ?", corpo?.pausada ? 1 : 0, tv.id);

  if (rota === "/v1/trava/membros") {
    const novos = await membrosValidos(env, quem, corpo?.membros, mesmaConta, todos, tv.criador);
    if (!novos) return erro("membros invalidos (2 a 8 perfis da conta ou amigos)", 400);
    const novasPessoas = novos.map((m) => m.pessoa);
    const sai = todos.filter((p) => !novasPessoas.includes(p));
    const novoComAmigos = temAmigosLista(novasPessoas, mesmaConta);
    await env.DB.batch([
      ...sai.map((p) => env.DB.prepare(
        "UPDATE trava_membro SET estado = 2 WHERE trava = ? AND pessoa = ?").bind(tv.id, p)),
      ...novos.map((m) => m.amigo
        ? env.DB.prepare(
            "INSERT INTO trava_membro (trava, pessoa, estado) VALUES (?, ?, 0) " +
            "ON CONFLICT(trava, pessoa) DO UPDATE SET estado = CASE WHEN trava_membro.estado = 2 THEN 0 ELSE trava_membro.estado END"
          ).bind(tv.id, m.pessoa)
        : env.DB.prepare(
            "INSERT INTO trava_membro (trava, pessoa, estado) VALUES (?, ?, 1) " +
            "ON CONFLICT(trava, pessoa) DO UPDATE SET estado = 1"
          ).bind(tv.id, m.pessoa)),
      ...(novoComAmigos
        ? [env.DB.prepare("UPDATE trava SET modo = 1, pin = 0, atualizado = ? WHERE id = ?").bind(t, tv.id)]
        : [env.DB.prepare("UPDATE trava SET atualizado = ? WHERE id = ?").bind(t, tv.id)]),
      ...sobeRev(env, [...todos, ...novasPessoas]),
    ]);
    const nova = await env.DB.prepare("SELECT * FROM trava WHERE id = ?").bind(tv.id).first();
    return json({
      ok: 1,
      trava: saida(nova, await membrosDe(env, tv.id), await licencasDe(env, tv.id, t), quem.id, mesmaConta),
    });
  }

  if (rota === "/v1/trava/sair") {
    // Sobrou um so: a trava acaba (uma trava de uma pessoa nao trava nada).
    const resto = todos.filter((p) => p !== quem.id);
    if (resto.length < 2) return apagar(env, tv, todos, json);
    return mexer("UPDATE trava_membro SET estado = 2 WHERE trava = ? AND pessoa = ?", tv.id, quem.id);
  }

  if (rota === "/v1/trava/apagar") {
    // Quem criou, ou (mesma conta) qualquer membro: na Onda 1 todos sao da
    // conta, e o controle de "adulto" e da TV (perfil infantil nao ve o botao).
    if (tv.criador !== quem.id && !mesmaConta(tv.criador, quem.id)) return erro("so quem criou", 403);
    return apagar(env, tv, todos, json);
  }

  if (rota === "/v1/trava/passo") {
    const te = Number(corpo?.t), ep = Number(corpo?.e);
    const pessoa = typeof corpo?.pessoa === "string" && corpo.pessoa ? corpo.pessoa : quem.id;
    // (0, 0) = "nao comecou", so pelo Desfazer (volta de quem nunca tinha visto).
    const zero = te === 0 && ep === 0 && !!corpo?.desfazer;
    if (!Number.isInteger(te) || !Number.isInteger(ep) || te > 999 || ep > 9999 ||
        (!zero && (te < 1 || ep < 1)))
      return erro("episodio invalido", 400);
    if (pessoa !== quem.id && (!conta || !mesmaConta(pessoa, quem.id))) return erro("so perfis da sua conta", 403);
    const m = membros.find((x) => x.pessoa === pessoa && x.estado === 1);
    if (!m) return erro("nao e membro", 404);
    const avanca = te > m.t || (te === m.t && ep > m.e);
    // SO AVANCA, exceto o Desfazer da ilha (volta ao ponto exato pedido).
    if (!avanca && !corpo?.desfazer) return json({ ok: 1, mudou: 0 });
    await env.DB.batch([
      env.DB.prepare("UPDATE trava_membro SET temporada = ?, episodio = ?, passo_em = ? " +
        "WHERE trava = ? AND pessoa = ?").bind(te, ep, t, tv.id, pessoa),
      env.DB.prepare("UPDATE trava SET atualizado = ? WHERE id = ?").bind(t, tv.id),
      ...sobeRev(env, todos),
    ]);
    return json({ ok: 1, mudou: 1 });
  }

  if (rota === "/v1/trava/licenca") {
    const te = Number(corpo?.t), ep = Number(corpo?.e);
    if (!Number.isInteger(te) || !Number.isInteger(ep) || te < 1 || te > 999 || ep < 1 || ep > 9999)
      return erro("episodio invalido", 400);
    const epStr = `T${te}E${ep}`;
    const ja = await env.DB.prepare(
      "SELECT de, ep, criado, resposta FROM trava_licenca WHERE trava = ? AND de = ? AND ep = ?"
    ).bind(tv.id, quem.id, epStr).first();
    if (ja) return json({ ok: 1, mudou: 0, licenca: ja });
    await env.DB.batch([
      env.DB.prepare(
        "INSERT INTO trava_licenca (trava, de, ep, criado, resposta) VALUES (?, ?, ?, ?, -1)"
      ).bind(tv.id, quem.id, epStr, t),
      env.DB.prepare("UPDATE trava SET atualizado = ? WHERE id = ?").bind(t, tv.id),
      ...sobeRev(env, todos),
    ]);
    return json({ ok: 1, mudou: 1, licenca: { de: quem.id, ep: epStr, criado: t, resposta: -1 } });
  }

  if (rota === "/v1/trava/licenca/responder") {
    const de = typeof corpo?.de === "string" ? corpo.de : "";
    const ep = typeof corpo?.ep === "string" ? corpo.ep : "";
    if (!de || de.length > 96 || !EP_OK.test(ep)) return erro("pedido invalido", 400);
    if (de === quem.id) return erro("nao pode responder o proprio pedido", 403);
    if (corpo?.permitir === undefined || corpo?.permitir === null) return erro("permitir obrigatorio", 400);
    const resp = corpo.permitir ? 1 : 0;
    const lic = await env.DB.prepare(
      "SELECT de, ep, criado, resposta FROM trava_licenca WHERE trava = ? AND de = ? AND ep = ?"
    ).bind(tv.id, de, ep).first();
    if (!lic) return erro("licenca desconhecida", 404);
    await env.DB.batch([
      env.DB.prepare(
        "UPDATE trava_licenca SET resposta = ? WHERE trava = ? AND de = ? AND ep = ?"
      ).bind(resp, tv.id, de, ep),
      env.DB.prepare("UPDATE trava SET atualizado = ? WHERE id = ?").bind(t, tv.id),
      ...sobeRev(env, todos),
    ]);
    return json({ ok: 1, licenca: { de: lic.de, ep: lic.ep, criado: lic.criado, resposta: resp } });
  }

  return erro("rota desconhecida", 404);
}

async function apagar(env, tv, todos, json) {
  await env.DB.batch([
    env.DB.prepare("DELETE FROM trava_membro WHERE trava = ?").bind(tv.id),
    env.DB.prepare("DELETE FROM trava_licenca WHERE trava = ?").bind(tv.id),
    env.DB.prepare("DELETE FROM trava WHERE id = ?").bind(tv.id),
    ...sobeRev(env, todos),
  ]);
  return json({ ok: 1, apagada: 1 });
}
