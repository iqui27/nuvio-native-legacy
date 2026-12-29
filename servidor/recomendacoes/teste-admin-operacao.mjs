// Abas "TVs" e "Uso do app" do painel: servidor real sobre SQLite em memoria,
// com os dados ficticios do seed. Execucao: node --test teste-admin-operacao.mjs
import assert from "node:assert/strict";
import { after, before, test } from "node:test";

import { criarServidorAdminLocal } from "./admin-dev-server.mjs";
import { codigoRegistro } from "./src/codigo.js";
import { buscarConhecido } from "./src/farol.js";

let srv;
const api = async (rota, { metodo = "GET", corpo, token = srv.adminToken } = {}) => {
  const r = await fetch(`${srv.baseUrl}/admin/api/${rota}`, {
    method: metodo,
    headers: { authorization: `Bearer ${token}`, ...(corpo ? { "content-type": "application/json" } : {}) },
    body: corpo ? JSON.stringify(corpo) : undefined,
  });
  return { status: r.status, corpo: await r.json() };
};
const contar = (t) => srv.sqlite.prepare(`SELECT COUNT(*) AS n FROM ${t}`).get().n;
const ultimaAuditoria = () => srv.sqlite.prepare("SELECT acao, alvo, ambiente, resumo_diff_json FROM ia_auditoria ORDER BY id DESC LIMIT 1").get();

before(async () => {
  srv = await criarServidorAdminLocal({ port: 0, silencioso: true, adminToken: "adm-operacao-0123456789abcdef" });
});
after(() => srv.close());

test("TVs: soma reproducao, compara com o periodo anterior e separa falha de sucesso", async () => {
  const { status, corpo } = await api("tvs?periodo=7d");
  assert.equal(status, 200);
  const r = corpo.reproducao;
  assert.deepEqual([r.total, r.tocou], [873, 730]);
  assert.deepEqual(r.anterior, { total: 800, tocou: 760 });
  assert.equal(r.motivos.reduce((s, m) => s + m.n, 0), r.total - r.tocou, "motivos fecham com as falhas");
  assert.equal(r.formatos[0].falhas, 95);
  assert.equal(corpo.arranques.total, 6);
  assert.equal(corpo.manuais.total, 2, "arranque e automatico nao contam como enviado pela pessoa");
  assert.equal(corpo.versoes.itens.reduce((s, v) => s + v.contas, 0), 22);
  assert.equal((await api("tvs?periodo=30d")).corpo.reproducao.total, 1673);
});

test("TVs: triagem usa a rodada mais nova de cada problema", async () => {
  const antes = (await api("tvs")).corpo.triagem;
  assert.equal(antes.regressoes, 1);
  assert.equal(antes.itens[0].estado, "regrediu");
  srv.sqlite.prepare("INSERT INTO triagem (criado, ultimo_log, padrao, versao, plataforma, estado, issue) VALUES (?, 2, 'áudio some ao trocar de fonte', '2.1.1', 'webos', 'corrigido-em-2.1.1', 1391)")
    .run(Math.floor(Date.now() / 1000));
  assert.equal((await api("tvs")).corpo.triagem.regressoes, 0);
});

test("nada pessoal sai: id, nome, texto de registro, impressao digital", async () => {
  const tudo = JSON.stringify([(await api("tvs?periodo=30d")).corpo, (await api("uso")).corpo, (await api("operacao/alertas")).corpo]);
  for (const proibido of ["nuvio:", "arranque:", "registro de exemplo", "Exemplo", "TV de exemplo", "Celular de exemplo", "tt000000", "push.invalid", "\"fp\"", "pessoa_h"])
    assert.ok(!tudo.includes(proibido), `vazou ${proibido}`);
});

test("consulta por codigo devolve so de onde veio", async () => {
  const reg = srv.sqlite.prepare("SELECT id FROM registro WHERE quando NOT LIKE '%(auto)' AND pessoa LIKE 'nuvio:%' LIMIT 1").get();
  const manual = await api(`tvs/codigo/${codigoRegistro(reg.id).toLowerCase()}`);
  assert.equal(manual.status, 200);
  assert.deepEqual(Object.keys(manual.corpo).sort(), ["codigo", "criado", "plataforma", "tamanho", "tipo", "versao"]);
  assert.equal(manual.corpo.tipo, "manual");
  const farol = await api(`tvs/codigo/${codigoRegistro((1 << 29) + 1)}`);
  assert.deepEqual([farol.corpo.tipo, farol.corpo.erro], ["farol", "ums_204"]);
  assert.equal((await api("tvs/codigo/abc")).status, 400);
  assert.equal((await api(`tvs/codigo/${codigoRegistro(999999)}`)).status, 404);
});

test("correcao conhecida: valida, publica para a TV, audita e remove", async () => {
  const base = { codigo: "m3_4003", plataforma: "android", estado: "corrigido", versao: "2.1.1", nota_pt: "", nota_en: "" };
  for (const [muda, erro] of [
    [{ codigo: "qualquer_coisa" }, "codigo_erro_invalido"], [{ plataforma: "tizen" }, "plataforma_invalida"],
    [{ estado: "ok" }, "situacao_invalida"], [{ versao: "" }, "versao_correcao_invalida"], [{ versao: "2.x" }, "versao_correcao_invalida"],
    [{ nota_pt: "Atualize" }, "nota_incompleta"], [{ estado: "contorno", versao: "" }, "nota_incompleta"],
    [{ nota_pt: "a".repeat(201), nota_en: "b" }, "nota_longa"], [{ so_maior: 120 }, "so_maior_invalido"],
  ]) {
    const r = await api("tvs/conhecidos", { metodo: "POST", corpo: { ...base, ...muda } });
    assert.deepEqual([r.status, r.corpo.erro], [400, erro]);
  }
  assert.equal(contar("farol_conhecido"), 1);
  assert.equal((await api("tvs/conhecidos", { metodo: "POST", corpo: base })).status, 201);
  assert.equal((await api("tvs/conhecidos", { metodo: "POST", corpo: base })).status, 409, "a mesma regra nao entra duas vezes");
  const visto = await buscarConhecido(srv.env.DB, { codigo: "m3_4003", plataforma: "android", soMaior: 11, versao: "2.1.0" });
  assert.deepEqual([visto.estado, visto.versao], ["corrigido", "2.1.1"], "a rota da TV ja enxerga");
  assert.deepEqual([ultimaAuditoria().acao, ultimaAuditoria().alvo, ultimaAuditoria().ambiente], ["criar_correcao", "correcao:m3_4003:android", "global"]);
  const id = srv.sqlite.prepare("SELECT id FROM farol_conhecido WHERE codigo = 'm3_4003'").get().id;
  assert.equal((await api(`tvs/conhecidos/${id}`, { metodo: "DELETE" })).status, 200);
  assert.equal((await api(`tvs/conhecidos/${id}`, { metodo: "DELETE" })).status, 404);
  assert.equal(ultimaAuditoria().acao, "remover_correcao");
});

test("enquete: valida, publica no lugar da anterior, encerra e audita", async () => {
  const boa = { pergunta: "Qual tela melhorar?", opcoes: ["Home", "Busca"], dias: 5 };
  for (const [muda, erro] of [
    [{ pergunta: " " }, "pergunta_invalida"], [{ pergunta: "é".repeat(80) }, "pergunta_invalida"], [{ opcoes: ["Uma"] }, "opcoes_quantidade"],
    [{ opcoes: ["a", "b", "c", "d"] }, "opcoes_quantidade"], [{ opcoes: ["Home", "home"] }, "opcoes_repetidas"],
    [{ opcoes: ["x".repeat(64), "b"] }, "opcao_longa"], [{ dias: 0 }, "prazo_invalido"], [{ dias: 61 }, "prazo_invalido"],
  ]) {
    const r = await api("uso/enquetes", { metodo: "POST", corpo: { ...boa, ...muda } });
    assert.deepEqual([r.status, r.corpo.erro], [400, erro]);
  }
  const criada = await api("uso/enquetes", { metodo: "POST", corpo: boa });
  assert.equal(criada.status, 201);
  assert.ok(criada.corpo.enquete.id.length < 48, "id cabe na TV");
  const itens = async () => (await api("uso")).corpo.enquetes.itens;
  assert.deepEqual((await itens()).map((e) => e.situacao), ["na_tv", "escondida", "encerrada"]);
  assert.equal((await api(`uso/enquetes/${criada.corpo.enquete.id}/encerrar`, { metodo: "POST", corpo: {} })).status, 200);
  assert.equal((await api(`uso/enquetes/${criada.corpo.enquete.id}/encerrar`, { metodo: "POST", corpo: {} })).status, 404);
  assert.equal((await itens()).find((e) => e.id === "ex-som").situacao, "na_tv", "a anterior volta para a TV");
  assert.equal(ultimaAuditoria().acao, "encerrar_enquete");
});

test("so leitura nao altera nada", async () => {
  const antes = [contar("farol_conhecido"), contar("enquete")];
  for (const [rota, metodo] of [["tvs/conhecidos", "POST"], ["tvs/conhecidos/1", "DELETE"], ["uso/enquetes", "POST"], ["uso/enquetes/ex-som/encerrar", "POST"]])
    assert.equal((await api(rota, { metodo, corpo: {}, token: srv.viewerToken })).status, 403, rota);
  assert.deepEqual([contar("farol_conhecido"), contar("enquete")], antes);
  assert.equal((await api("tvs", { token: srv.viewerToken })).status, 200);
});

test("servico vizinho que cai ou trava aparece como fora, sem travar a pagina", async () => {
  const { JUNTOS, TV } = srv.env;
  srv.env.JUNTOS = { fetch: () => new Promise(() => {}) };
  delete srv.env.TV;
  const t0 = Date.now();
  const { corpo } = await api("uso");
  assert.ok(Date.now() - t0 < 4000);
  assert.deepEqual(corpo.servicos.itens, [{ id: "juntos", estado: "fora" }, { id: "tv", estado: "nao_configurado" }]);
  Object.assign(srv.env, { JUNTOS, TV });
});

test("migracao ausente e banco fora nunca viram zero", async () => {
  srv.sqlite.exec("ALTER TABLE vaitocar RENAME TO vaitocar_guardada");
  const { corpo } = await api("tvs");
  assert.deepEqual(corpo.reproducao, { status: "sem_tabela" });
  assert.equal(corpo.versoes.status, "ok", "os outros blocos seguem");
  srv.sqlite.exec("ALTER TABLE vaitocar_guardada RENAME TO vaitocar");

  const real = srv.env.DB;
  const falhar = async () => { throw new Error("D1_ERROR: database unavailable"); };
  const st = { first: falhar, all: falhar, run: falhar };
  srv.env.DB = { prepare: () => ({ ...st, bind: () => st }), batch: falhar };
  const uso = await api("uso");
  assert.equal(uso.status, 200);
  for (const [nome, b] of Object.entries(uso.corpo)) if (nome !== "servicos") assert.deepEqual(b, { status: "indisponivel" }, nome);
  assert.equal((await api("uso/enquetes", { metodo: "POST", corpo: { pergunta: "A?", opcoes: ["1", "2"], dias: 1 } })).status, 503);
  srv.env.DB = real;
});
