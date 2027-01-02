// Testes do Nuvio Companion em servidor/juntos (bilhete.js, tvlogica.js, companion.js).
// Node 22+:
//   node --test servidor/juntos/teste-tv.mjs
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { register } from "node:module";
import test from "node:test";
import vm from "node:vm";
import { deflateRawSync } from "node:zlib";
import { assinar, conferir, assinarCompanion, conferirCompanion } from "./src/bilhete.js";
import { TvLogica } from "./src/tvlogica.js";
import { manifestCompanion, paginaCompanion, respostaCompanion, swCompanion } from "./src/companion.js";
import { respostaPassagem } from "./src/passagem.js";

const SEGREDO = "segredo-companion-teste-32-chars!";
const SEGREDO_ANTIGO = "segredo-antigo-companion-teste-ok";
const TV_ID = "0123456789abcdef0123456789abcdef";
const SALA_ID = "fedcba9876543210fedcba9876543210";

const enviosPara = (out, para, tipo) =>
  out.envios.filter((e) => e.para === para && (!tipo || e.msg.t === tipo)).map((e) => e.msg);

function criarTv(perfil = 1, perfilNome = "Henrique", extra = {}) {
  const rel = { t: 1_000_000 };
  const l = new TvLogica({ agora: () => rel.t });
  const tvTicket = {
    tipo: "tv",
    tvId: TV_ID,
    conta: "nuvio:acc1",
    geracao: 1,
    nomeTv: "TV da sala",
    perfil,
    perfilNome,
    inf: 0,
    exp: 9_999_999_999,
    ...extra,
  };
  const r = l.conectar(tvTicket);
  assert.ok(r.ok);
  return { l, rel, tvCx: r.cx, andar: (ms) => { rel.t += ms; } };
}

test("Companion 2.1: prazo assinado, reconexão da TV e confirmação atrasada", async () => {
  const { l, andar, tvCx } = criarTv();
  const ticket = { tipo: "cel", tvId: TV_ID, conta: "nuvio:acc1", celId: "par-temp", escopo: "perfil",
    perfilDono: 1, pendente: 1, expira: 1010, exp: 1010, parReqId: 4294967295 };
  const b = await assinarCompanion(SEGREDO, ticket);
  assert.equal((await conferirCompanion([SEGREDO], b, 1000)).expira, 1010);
  assert.equal(await conferirCompanion([SEGREDO], b, 1010), null);
  for (const campo of [{ expira: "1010" }, { parReqId: -1 }, { parReqId: 4294967296 }]) {
    assert.equal(await conferirCompanion([SEGREDO], await assinarCompanion(SEGREDO, { ...ticket, ...campo }), 1000), null);
  }
  const inicial = l.conectar(ticket);
  assert.equal(enviosPara(inicial, "cel:par-temp", "estado")[0].expira, 1010);
  const pedido = enviosPara(inicial, "tv", "parear_pendente")[0];
  assert.equal(pedido.parReqId, ticket.parReqId);
  assert.equal(pedido.expira, 1010);
  l.desconectar(tvCx);
  const tv = l.conectar({ tipo: "tv", tvId: TV_ID, conta: ticket.conta, geracao: 1 });
  assert.deepEqual(enviosPara(tv, "tv", "parear_pendente"), [pedido]);
  andar(10_000);
  const resposta = l.mensagem(tv.cx, { t: "parear_decisao", celId: ticket.celId, aceitar: 1 });
  assert.equal(enviosPara(resposta, "cel:par-temp", "parear_aceito").length, 0);
  assert.equal(resposta.fechar[0].codigo, 4002);
  assert.equal(l.conectar(ticket).ok, false);
  const ativo = l.conectar({ ...ticket, pendente: 0, expira: undefined, exp: 2010 });
  assert.equal(enviosPara(ativo, "cel:par-temp", "estado")[0].status, "ativo");
  l.mensagem(tv.cx, { t: "parear_decisao", celId: ticket.celId, aceitar: 0 });
  assert.equal(l.serializar().celulares[ticket.celId].pendente, 0);
});

test("Companion 2.1: a resposta do escopo vale para o perfil que autorizou a mudança", () => {
  const { l, tvCx } = criarTv(2);
  const celId = "cel-casa";
  l.conectar({ tipo: "cel", tvId: TV_ID, conta: "nuvio:acc1", celId, escopo: "casa", perfilDono: 2 });
  l.mensagem(tvCx, { t: "estado", perfil: 3, perfilNome: "Outro", tela: "home" });
  const resp = l.mensagem(tvCx, { t: "escopo", celId, escopo: "perfil", perfilDono: 2 });
  assert.equal(Number(l.serializar().celulares[celId].perfilDono), 2);
  assert.equal(enviosPara(resp, "cel:" + celId, "estado")[0].status, "pausado_perfil");
});

test("Companion 2.1: não sugere segunda faixa a TVs que não a anunciam", () => {
  const { l, tvCx } = criarTv();
  l.conectar({ tipo: "cel", tvId: TV_ID, conta: "nuvio:acc1", celId: "faixa", escopo: "casa", perfilDono: 1 });
  const ver = (dados) => enviosPara(l.mensagem(tvCx, { t: "estado", ...dados }), "cel:faixa", "estado")[0];
  assert.equal(ver({ tela: "player", imdb: "tt100" }).estado.segundaLegenda, undefined);
  ver({ pos: 37 });
  assert.equal(l.serializar().estado.segundaLegenda, undefined);
  assert.equal(ver({ ep: "E02" }).estado.segundaLegenda, undefined);
  assert.equal(ver({ segundaLegenda: 0 }).estado.segundaLegenda, 0);
  ver({ tela: "home" });
  assert.equal(ver({ tela: "player" }).estado.segundaLegenda, undefined);
});

test("Companion 2.1: o player compartilha só o modo da segunda legenda", () => {
  const { l, tvCx } = criarTv();
  l.conectar({ tipo: "cel", tvId: TV_ID, conta: "nuvio:acc1", celId: "faixa", escopo: "casa", perfilDono: 1 });
  const ver = (dados) => enviosPara(l.mensagem(tvCx, { t: "estado", ...dados }), "cel:faixa", "estado")[0];
  const inicial = ver({ tela: "player", imdb: "tt0000001", segundaLegenda: 1, falas: "trecho privado" });
  assert.equal(inicial.estado.segundaLegenda, 1);
  assert.equal(JSON.stringify(inicial).includes("trecho privado"), false);
  assert.equal(ver({ segundaLegenda: 2 }).estado.segundaLegenda, 2);
  ver({ pos: 37 });
  assert.equal(l.serializar().estado.segundaLegenda, 2);
  assert.equal(ver({ ep: "E02" }).estado.segundaLegenda, 0);
  ver({ segundaLegenda: 1 });
  assert.equal(ver({ segundaLegenda: "2" }).estado.segundaLegenda, 0);
  assert.equal(ver({ tela: "home", segundaLegenda: 2 }).estado.segundaLegenda, 0);
  const fechado = ver({ tela: "infantil", inf: 1, segundaLegenda: 1 });
  assert.equal(fechado.estado.segundaLegenda, undefined);
  assert.equal(l.serializar().estado.segundaLegenda, 0);
});

test("bilhete.js: preserva Sala legado e isola bilhetes Companion", async () => {
  const agora = 1_700_000_000;
  const bSala = await assinar(SEGREDO, {
    sala: SALA_ID,
    pessoa: "nuvio:u1:0",
    nome: "Henrique",
    papel: "anfitriao",
    exp: agora + 120,
    n: "abc123",
  });
  const okSala = await conferir([SEGREDO], bSala, agora);
  assert.equal(okSala.sala, SALA_ID);
  assert.equal(await conferirCompanion([SEGREDO], bSala, agora), null);

  const bTv = await assinarCompanion(SEGREDO_ANTIGO, {
    tipo: "tv",
    tvId: TV_ID,
    conta: "nuvio:acc1",
    geracao: 2,
    nomeTv: "Sala",
    perfil: 1,
    perfilNome: "Henrique",
    inf: 0,
    exp: agora + 300,
    n: "nonce-tv",
  });
  assert.equal(await conferir([SEGREDO_ANTIGO], bTv, agora), null);
  assert.equal(await conferirCompanion([SEGREDO], bTv, agora), null);
  const okTv = await conferirCompanion([SEGREDO, SEGREDO_ANTIGO], bTv, agora);
  assert.equal(okTv.tvId, TV_ID);
  assert.equal(okTv.geracao, 2);
  assert.equal(okTv.n, "nonce-tv");

  // Rejeita campos invalidos no bilhete TV
  const tvRuim = await assinarCompanion(SEGREDO, {
    tipo: "tv",
    tvId: "curto",
    conta: "nuvio:acc1",
    geracao: 1,
    exp: agora + 60,
  });
  assert.equal(await conferirCompanion([SEGREDO], tvRuim, agora), null);
  const tvGen0 = await assinarCompanion(SEGREDO, {
    tipo: "tv",
    tvId: TV_ID,
    conta: "nuvio:acc1",
    geracao: 0,
    exp: agora + 60,
  });
  assert.equal(await conferirCompanion([SEGREDO], tvGen0, agora), null);

  // Bilhete celular valido + rotacao + rejeicao de escopo invalido/vencido
  const bCel = await assinarCompanion(SEGREDO, {
    tipo: "cel",
    tvId: TV_ID,
    celId: "cel-a",
    conta: "nuvio:acc1",
    escopo: "perfil",
    perfilDono: "1",
    nome: "Pixel 8",
    pendente: 1,
    exp: agora + 300,
  });
  const okCel = await conferirCompanion([SEGREDO], bCel, agora);
  assert.equal(okCel.celId, "cel-a");
  assert.equal(okCel.escopo, "perfil");
  assert.equal(okCel.pendente, 1);
  assert.equal(await conferirCompanion([SEGREDO], bCel, agora + 301), null);

  const celEscopoRuim = await assinarCompanion(SEGREDO, {
    tipo: "cel",
    tvId: TV_ID,
    celId: "cel-x",
    conta: "nuvio:acc1",
    escopo: "admin",
    exp: agora + 60,
  });
  assert.equal(await conferirCompanion([SEGREDO], celEscopoRuim, agora), null);
});

test("TvLogica: pareamento pendente -> confirmar/recusar e bloqueio de comandos enquanto pendente", () => {
  const { l, tvCx } = criarTv(1, "Henrique");
  l.mensagem(tvCx, { t: "estado", tela: "busca", consulta: "fallout", titulo: "Fallout" });

  // Celular pendente nao ve contexto e tem comandos recusados
  const p = l.conectar({
    tipo: "cel",
    tvId: TV_ID,
    celId: "cel-pend",
    conta: "nuvio:acc1",
    escopo: "casa",
    nome: "iPhone 15",
    pendente: 1,
  });
  assert.ok(p.ok);
  const snapPend = enviosPara(p, "cel:cel-pend", "estado")[0];
  assert.equal(snapPend.status, "pendente");
  assert.equal(snapPend.estado, undefined);
  assert.equal(snapPend.consulta, undefined);
  assert.equal(enviosPara(p, "tv", "parear_pendente")[0].celId, "cel-pend");

  const tentTxt = l.mensagem(p.cx, { t: "texto", geracao: 1, q: "matrix" });
  assert.equal(enviosPara(tentTxt, "cel:cel-pend", "recusado")[0].motivo, "pendente");
  assert.equal(enviosPara(tentTxt, "tv", "busca_texto").length, 0);

  // TV aceita -> promove socket e entrega snapshot ativo
  const acc = l.mensagem(tvCx, { t: "parear_decisao", celId: "cel-pend", aceitar: 1 });
  assert.equal(enviosPara(acc, "cel:cel-pend", "parear_aceito").length, 1);
  const snapAtivo = enviosPara(acc, "cel:cel-pend", "estado")[0];
  assert.equal(snapAtivo.status, "ativo");
  assert.equal(snapAtivo.estado.consulta, "fallout");

  // Segundo pendente recusado -> fecha com 4403 e nao reconecta
  const p2 = l.conectar({
    tipo: "cel",
    tvId: TV_ID,
    celId: "cel-nao",
    conta: "nuvio:acc1",
    escopo: "casa",
    nome: "Estranho",
    pendente: 1,
  });
  assert.ok(p2.ok);
  const rec = l.mensagem(tvCx, { t: "parear_decisao", celId: "cel-nao", aceitar: 0 });
  assert.deepEqual(rec.fechar, [{ para: "cel:cel-nao", codigo: 4403, motivo: "recusado" }]);
  assert.equal(
    l.conectar({ tipo: "cel", tvId: TV_ID, celId: "cel-nao", conta: "nuvio:acc1", escopo: "casa", pendente: 0 }).codigo,
    4403
  );
});

test("TvLogica: PIN / Escolha / Infantil zera contexto, incrementa geracao, limpa foco e recusa geracao antiga", () => {
  const { l, tvCx } = criarTv(1, "Henrique");
  const c1 = l.conectar({
    tipo: "cel",
    tvId: TV_ID,
    celId: "cel-1",
    conta: "nuvio:acc1",
    escopo: "casa",
    nome: "Pixel 8",
    pendente: 0,
  });
  l.mensagem(tvCx, { t: "estado", tela: "busca", consulta: "severance", titulo: "Severance" });
  l.mensagem(c1.cx, { t: "assumir_foco", geracao: 1 });
  assert.equal(l.serializar().focoTeclado.celId, "cel-1");

  // Entra em tela de PIN
  const pinOut = l.mensagem(tvCx, { t: "estado", tela: "pin", pinAtivo: 1, perfil: 2, perfilNome: "Jose" });
  assert.equal(l.serializar().geracao, 2);
  assert.equal(l.serializar().focoTeclado, null);
  assert.equal(l.serializar().estado.consulta, "");
  assert.equal(l.serializar().estado.titulo, "");

  const snapPin = enviosPara(pinOut, "cel:cel-1", "estado")[0];
  assert.equal(snapPin.status, "restrito");
  assert.equal(snapPin.tela, "pin");
  assert.equal(snapPin.geracao, 2);
  assert.equal(snapPin.perfilNome, "Jose");
  assert.equal(snapPin.estado.consulta, undefined);
  assert.equal(snapPin.estado.titulo, undefined);

  // Recusa texto (PIN nunca vai por remoto) e nao altera foco
  const rejPin = l.mensagem(c1.cx, { t: "texto", geracao: 2, q: "1234" });
  assert.equal(enviosPara(rejPin, "cel:cel-1", "recusado")[0].motivo, "pin");
  assert.equal(enviosPara(rejPin, "tv", "busca_texto").length, 0);
  assert.equal(l.serializar().focoTeclado, null);

  const rejFoco = l.mensagem(c1.cx, { t: "assumir_foco", geracao: 2 });
  assert.equal(enviosPara(rejFoco, "cel:cel-1", "recusado")[0].motivo, "pin");
  assert.equal(l.serializar().focoTeclado, null);

  // Entra em perfil Infantil -> incrementa geracao (3) e mantem bloqueio
  const infOut = l.mensagem(tvCx, { t: "estado", tela: "infantil", pinAtivo: 0, inf: 1, perfil: 3, perfilNome: "Kids" });
  assert.equal(l.serializar().geracao, 3);
  assert.equal(enviosPara(infOut, "cel:cel-1", "estado")[0].tela, "infantil");

  // Volta para perfil adulto -> incrementa geracao (4); comandos com geracao antiga (1, 2, 3) falham
  l.mensagem(tvCx, { t: "estado", tela: "busca", pinAtivo: 0, inf: 0, emEscolha: 0, perfil: 2, perfilNome: "Jose" });
  assert.equal(l.serializar().geracao, 4);
  const velha = l.mensagem(c1.cx, { t: "texto", geracao: 3, q: "1234" });
  assert.equal(enviosPara(velha, "cel:cel-1", "recusado")[0].motivo, "geracao");
  assert.equal(enviosPara(velha, "tv", "busca_texto").length, 0);

  // Agora com geracao atual (4) funciona
  const nova = l.mensagem(c1.cx, { t: "texto", geracao: 4, q: "matrix" });
  assert.deepEqual(enviosPara(nova, "tv", "busca_texto")[0], {
    t: "busca_texto",
    geracao: 4,
    celId: "cel-1",
    celNome: "Pixel 8",
    q: "matrix",
  });
});

test("TvLogica: escopo por perfil bloqueia outro perfil e permite quando perfil volta", () => {
  const { l, tvCx } = criarTv(1, "Henrique");
  const cPerfil = l.conectar({
    tipo: "cel",
    tvId: TV_ID,
    celId: "cel-p1",
    conta: "nuvio:acc1",
    escopo: "perfil",
    perfilDono: "1",
    nome: "Cel P1",
    pendente: 0,
  });
  l.mensagem(tvCx, { t: "estado", tela: "player", titulo: "Fallout", tocando: 1 });
  assert.equal(enviosPara(l.mensagem(cPerfil.cx, { t: "cmd", geracao: 1, op: "pausa" }), "tv", "cmd").length, 1);

  // Troca para perfil 2 -> celular de escopo "perfil" 1 pausa sem receber detalhes
  const troca = l.mensagem(tvCx, { t: "estado", perfil: 2, perfilNome: "Jose", tela: "player", titulo: "Segredo" });
  const snap = enviosPara(troca, "cel:cel-p1", "estado")[0];
  assert.equal(snap.status, "pausado_perfil");
  assert.equal(snap.estado.titulo, undefined);
  const cmdRecusado = l.mensagem(cPerfil.cx, { t: "cmd", geracao: l.serializar().geracao, op: "pausa" });
  assert.equal(enviosPara(cmdRecusado, "cel:cel-p1", "recusado")[0].motivo, "perfil");
  assert.equal(enviosPara(cmdRecusado, "tv", "cmd").length, 0);

  // Volta para perfil 1 -> liberado novamente
  l.mensagem(tvCx, { t: "estado", perfil: 1, perfilNome: "Henrique", tela: "player", titulo: "Fallout" });
  assert.equal(
    enviosPara(l.mensagem(cPerfil.cx, { t: "cmd", geracao: l.serializar().geracao, op: "play" }), "tv", "cmd").length,
    1
  );
});

test("TvLogica: foco unico de teclado e assumir_foco entre dois celulares", () => {
  const { l, tvCx } = criarTv(1, "Henrique");
  l.mensagem(tvCx, { t: "estado", tela: "busca" });
  const a = l.conectar({ tipo: "cel", tvId: TV_ID, celId: "cel-a", conta: "nuvio:acc1", escopo: "casa", nome: "Pixel 8", pendente: 0 });
  const b = l.conectar({ tipo: "cel", tvId: TV_ID, celId: "cel-b", conta: "nuvio:acc1", escopo: "casa", nome: "iPhone", pendente: 0 });

  // A digita sem foco previo -> ganha foco e TV recebe busca_texto
  const tA = l.mensagem(a.cx, { t: "texto", geracao: 1, q: "sev" });
  assert.equal(enviosPara(tA, "tv", "busca_texto")[0].q, "sev");
  assert.equal(enviosPara(tA, "cel:cel-b", "estado")[0].focoTeclado.celId, "cel-a");

  // B tenta digitar sem foco -> recusado
  const tB = l.mensagem(b.cx, { t: "texto", geracao: 1, q: "bat" });
  assert.equal(enviosPara(tB, "cel:cel-b", "recusado")[0].motivo, "sem_foco");
  assert.equal(enviosPara(tB, "tv", "busca_texto").length, 0);

  // B assume foco -> ambos recebem snapshot atualizado; agora B digita e A e recusado
  const af = l.mensagem(b.cx, { t: "assumir_foco", geracao: 1 });
  assert.equal(enviosPara(af, "cel:cel-a", "estado")[0].temFoco, false);
  assert.equal(enviosPara(af, "cel:cel-a", "estado")[0].focoTeclado.celId, "cel-b");
  assert.equal(enviosPara(af, "cel:cel-b", "estado")[0].temFoco, true);
  assert.equal(enviosPara(af, "tv", "presenca")[0].focoCelId, "cel-b");

  assert.equal(enviosPara(l.mensagem(b.cx, { t: "texto", geracao: 1, q: "matrix" }), "tv", "busca_texto")[0].q, "matrix");
  assert.equal(enviosPara(l.mensagem(a.cx, { t: "texto", geracao: 1, q: "x" }), "cel:cel-a", "recusado")[0].motivo, "sem_foco");
});

test("TvLogica: ponte sala_bilhete, supressao de Web Push com visivel=1, custo zero de ticks e revogacao", () => {
  const { l, tvCx } = criarTv(1, "Henrique");
  const c1 = l.conectar({ tipo: "cel", tvId: TV_ID, celId: "cel-1", conta: "nuvio:acc1", escopo: "casa", nome: "Pixel 8", pendente: 0 });
  const c2 = l.conectar({ tipo: "cel", tvId: TV_ID, celId: "cel-2", conta: "nuvio:acc1", escopo: "perfil", perfilDono: "2", nome: "Outro Perfil", pendente: 0 });

  // Custo zero de pings e ticks pequenos de pos
  l.mensagem(tvCx, { t: "estado", tela: "player", titulo: "Fallout", tocando: 1, pos: 100, dur: 3000 });
  const antesSalvo = JSON.stringify(l.serializar());
  const pingOut = l.mensagem(c1.cx, { t: "ping", c: 42 });
  assert.equal(enviosPara(pingOut, "cel:cel-1", "pong")[0].c, 42);
  assert.equal(JSON.stringify(l.serializar()), antesSalvo);

  const tickOut = l.mensagem(tvCx, { t: "estado", tela: "player", titulo: "Fallout", tocando: 1, pos: 102, dur: 3000 });
  assert.equal(tickOut.envios.length, 0);
  assert.equal(JSON.stringify(l.serializar()), antesSalvo);

  // Ponte Sala: envia apenas para celulares elegiveis (c1 sim, c2 nao)
  const salaOut = l.mensagem(tvCx, { t: "sala_bilhete", salaId: SALA_ID, codigoCel: "ABCD1234" });
  assert.deepEqual(enviosPara(salaOut, "cel:cel-1", "entrar_sala")[0], {
    t: "entrar_sala",
    salaId: SALA_ID,
    url: "/j/" + SALA_ID + "ABCD1234",
  });
  assert.equal(enviosPara(salaOut, "cel:cel-2", "entrar_sala").length, 0);

  // Sem visivel === 1: nao suprime Web Push
  const push1 = l.mensagem(tvCx, { t: "chamar_celular", motivo: "chamar_busca" });
  assert.equal(enviosPara(push1, "tv", "push_resultado")[0].suprimido, 0);
  assert.equal(enviosPara(push1, "tv", "push_resultado")[0].dispararPush, 1);

  // Com visivel === 1 no c1: entrega pelo WS e suprime push
  l.mensagem(c1.cx, { t: "visivel", v: 1 });
  const push2 = l.mensagem(tvCx, { t: "chamar_celular", motivo: "chamar_busca" });
  assert.equal(enviosPara(push2, "cel:cel-1", "chamado")[0].motivo, "chamar_busca");
  const pr2 = enviosPara(push2, "tv", "push_resultado")[0];
  assert.equal(pr2.suprimido, 1);
  assert.equal(pr2.enviadosWs, 1);
  assert.equal(pr2.dispararPush, 0);

  // Um celular viu na tela, o outro nao: a TV recebe quem excluir do push
  const c3 = l.conectar({ tipo: "cel", tvId: TV_ID, celId: "cel-3", conta: "nuvio:acc1", escopo: "casa", nome: "iPad", pendente: 0 });
  l.mensagem(c3.cx, { t: "visivel", v: 0 });
  const push3 = l.mensagem(tvCx, { t: "chamar_celular", motivo: "chamar_busca" });
  assert.equal(enviosPara(push3, "tv", "push_resultado")[0].pushExceto, "cel-1");
  assert.equal(pr2.pushExceto, undefined);
  const canc = l.mensagem(tvCx, { t: "chamar_celular", motivo: "cancelado" });
  assert.equal(enviosPara(canc, "tv", "push_resultado")[0].pushExceto, undefined);
  // O proprio celular encerra o pareamento
  const saiu = l.mensagem(c3.cx, { t: "desconectar" });
  assert.equal(saiu.fechar[0].codigo, 4403);
  assert.equal(l.serializar().celulares["cel-3"], undefined);

  // Simula restauracao pos-hibernacao preservando visivel do attachment
  const l2 = new TvLogica();
  l2.restaurar(JSON.parse(JSON.stringify(l.serializar())));
  l2.sincronizarConexoes([tvCx, { ...c1.cx, visivel: 1 }, { ...c2.cx, visivel: 1 }]);
  const pushHib = l2.mensagem(tvCx, { t: "chamar_celular", motivo: "chamar_central" });
  assert.equal(enviosPara(pushHib, "tv", "push_resultado")[0].suprimido, 1);

  // A TV muda quem usa o aparelho: a sala troca o dono e avisa os dois lados.
  l2.mensagem(tvCx, { t: "escopo", celId: "cel-1", escopo: "perfil" });
  assert.equal(l2.serializar().celulares["cel-1"].escopo, "perfil");
  const esc = l2.mensagem(tvCx, { t: "escopo", celId: "cel-1", escopo: "casa" });
  assert.equal(l2.serializar().celulares["cel-1"].escopo, "casa");
  assert.ok(enviosPara(esc, "tv", "presenca").length);
  l2.mensagem(tvCx, { t: "escopo", celId: "cel-1", escopo: "outro" });
  assert.equal(l2.serializar().celulares["cel-1"].escopo, "casa");

  // Revogacao fecha socket com 4403, limpa foco e impede reconexao
  l2.mensagem(c1.cx, { t: "assumir_foco", geracao: l2.serializar().geracao });
  const rev = l2.mensagem(tvCx, { t: "revogar", celId: "cel-1" });
  assert.deepEqual(rev.fechar, [{ para: "cel:cel-1", codigo: 4403, motivo: "revogado" }]);
  assert.equal(l2.serializar().focoTeclado, null);
  assert.equal(
    l2.conectar({ tipo: "cel", tvId: TV_ID, celId: "cel-1", conta: "nuvio:acc1", escopo: "casa", pendente: 0 }).codigo,
    4403
  );
});

test("companion.js: PWA e sw.js validos em sintaxe, CSP, manifest e sem jargao tecnico", () => {
  const html = paginaCompanion({ codigo: "483921", apiBase: "http://127.0.0.1:8788" });
  const sw = swCompanion();
  const mf = JSON.parse(manifestCompanion());

  assert.equal(mf.name, "Nuvio Companion");
  assert.equal(mf.display, "standalone");
  assert.equal(mf.start_url, "/c");
  assert.ok(Array.isArray(mf.icons) && mf.icons.every((i) => /^\/c\/icone-.*\.png$/.test(i.src)));

  // Safari iOS: push sempre chama event.waitUntil(self.registration.showNotification(...))
  assert.match(sw, /addEventListener\("push"/);
  assert.match(sw, /event\.waitUntil\(avisar\(event\)\)/);
  assert.match(sw, /return self\.registration\.showNotification\(/);
  assert.match(sw, /addEventListener\("notificationclick"/);

  // Extrai o <script> inline da PWA e valida ambos via `node --check`
  const match = html.match(/<script>([\s\S]*?)<\/script>/);
  assert.ok(match, "script inline presente na PWA");
  const dir = mkdtempSync(join(tmpdir(), "nuvio-comp-"));
  try {
    const pwaJs = join(dir, "pwa.js");
    const swJs = join(dir, "sw.js");
    writeFileSync(pwaJs, match[1], "utf8");
    writeFileSync(swJs, sw, "utf8");
    execFileSync(process.execPath, ["--check", pwaJs]);
    execFileSync(process.execPath, ["--check", swJs]);
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }

  // Zero jargao tecnico na UI e SW
  const proibido = /(Durable Object|TV DO\b|hibern[aá]vel|gen #|RFC 8291|RFC 8292)/i;
  assert.match(html, /id="fone"/);
  assert.equal(proibido.test(html), false);
  assert.equal(proibido.test(sw), false);

  // Funcionalidades obrigatorias na PWA
  assert.match(html, /nuvio_companion_v1/);
  assert.match(html, /visibilitychange/);
  assert.match(html, /\/v1\/companion\/celular\/sessao/);
  assert.match(html, /\/v1\/companion\/push\/assinar/);
  assert.match(html, /Desconectar esta TV/);
  assert.match(html, /"483921"/);

  // Roteador puro e override ?api= seguro
  const rCode = respostaCompanion(
    new Request("https://juntos.test/c/483921?api=http://127.0.0.1:8788"),
    new URL("https://juntos.test/c/483921?api=http://127.0.0.1:8788"),
    { REC_URL: "https://nuvio-recomendacoes.henriquef29.workers.dev" }
  );
  assert.equal(rCode.status, 200);
  const csp = rCode.headers.get("content-security-policy");
  assert.match(csp, /connect-src 'self' wss: ws: https:\/\/nuvio-recomendacoes\.henriquef29\.workers\.dev http:\/\/127\.0\.0\.1:8788/);
  assert.match(csp, /manifest-src 'self'/);
  assert.match(csp, /worker-src 'self'/);

  // Override ?api= externo nao-local deve ser ignorado
  const rEvil = respostaCompanion(
    new Request("https://juntos.test/c?api=https://evil.attacker"),
    new URL("https://juntos.test/c?api=https://evil.attacker"),
    { REC_URL: "https://nuvio-recomendacoes.henriquef29.workers.dev" }
  );
  assert.doesNotMatch(rEvil.headers.get("content-security-policy"), /evil\.attacker/);
});

test("Tv DO e index.js: hibernacao, auto-response de ping, limite 8192 e roteamento", async () => {
  const cfHook = `export async function load(url, ctx, next) {
    if (url === "cloudflare:workers") {
      return {
        format: "module",
        shortCircuit: true,
        source: "export class DurableObject { constructor(ctx, env) { this.ctx = ctx; this.env = env; } }",
      };
    }
    return next(url, ctx);
  }`;
  register("data:text/javascript," + encodeURIComponent(cfHook));

  const sockets = [];
  class FakeSocket {
    constructor() {
      this.tags = [];
      this.att = null;
      this.enviados = [];
      this.fechado = null;
      this.aceito = false;
    }
    accept() { this.aceito = true; }
    send(d) { this.enviados.push(JSON.parse(d)); }
    close(codigo, motivo) { this.fechado = { codigo, motivo }; }
    serializeAttachment(v) { this.att = JSON.parse(JSON.stringify(v)); }
    deserializeAttachment() { return this.att ? JSON.parse(JSON.stringify(this.att)) : null; }
  }
  globalThis.WebSocketPair = class {
    constructor() {
      const a = new FakeSocket();
      const b = new FakeSocket();
      this[0] = a;
      this[1] = b;
    }
  };
  globalThis.WebSocketRequestResponsePair = class {
    constructor(req, res) {
      this.request = req;
      this.response = res;
    }
  };
  const origResponse = globalThis.Response;
  globalThis.Response = class extends origResponse {
    constructor(body, init) {
      if (init && init.status === 101 && init.webSocket) {
        super("", { status: 200 });
        this.wsStatus = 101;
        this.webSocket = init.webSocket;
      } else {
        super(body, init);
      }
    }
  };

  try {
    const { Tv } = await import("./src/tv.js");
    const { default: worker } = await import("./src/index.js");

    const kv = new Map();
    let puts = 0;
    const makeCtx = () => {
      let autoResp = null;
      return {
        _getAuto: () => autoResp,
        blockConcurrencyWhile: (fn) => fn(),
        setWebSocketAutoResponse: (pair) => { autoResp = pair; },
        acceptWebSocket: (ws, tags) => {
          ws.tags = tags;
          ws.aceito = true;
          if (!sockets.includes(ws)) sockets.push(ws);
        },
        getWebSockets: (tag) =>
          sockets.filter((w) => !w.fechado && (!tag || w.tags.includes(tag))),
        storage: {
          get: async (k) => (kv.has(k) ? JSON.parse(kv.get(k)) : undefined),
          put: async (k, v) => { puts += 1; kv.set(k, JSON.stringify(v)); },
        },
      };
    };

    const env = {
      SALA_SEGREDO: SEGREDO,
      REC_URL: "https://nuvio-recomendacoes.henriquef29.workers.dev",
      SALA: { idFromName: (n) => n, get: () => ({ fetch: async () => new Response("sala-ok") }) },
      TV: {
        _inst: null,
        idFromName: (n) => n,
        get: () => ({
          fetch: async (req) => {
            if (!env.TV._inst) env.TV._inst = new Tv(makeCtx(), env);
            return env.TV._inst.fetch(req);
          },
        }),
      },
    };

    // Rotas preservadas e novas em index.js
    const saude = await worker.fetch(new Request("https://juntos.test/saude"), env);
    assert.equal(saude.status, 200);
    assert.equal((await saude.json()).ok, 1);

    const pagJ = await worker.fetch(new Request(`https://juntos.test/j/${SALA_ID}ABCD1234`), env);
    assert.equal(pagJ.status, 200);
    assert.match(await pagJ.text(), /Watch Together/);

    const pagC = await worker.fetch(new Request("https://juntos.test/c/123456"), env);
    assert.equal(pagC.status, 200);
    assert.match(await pagC.text(), /"123456"/);

    const man = await worker.fetch(new Request("https://juntos.test/c/manifest.webmanifest"), env);
    assert.equal(man.status, 200);

    const sw = await worker.fetch(new Request("https://juntos.test/c/sw.js"), env);
    assert.equal(sw.status, 200);
    assert.equal(sw.headers.get("service-worker-allowed"), "/c");

    // /tv/ws sem Upgrade -> 426; bilhete invalido -> 401
    assert.equal((await worker.fetch(new Request("https://juntos.test/tv/ws?b=x"), env)).status, 426);
    assert.equal(
      (await worker.fetch(new Request("https://juntos.test/tv/ws?b=x.y", { headers: { upgrade: "websocket" } }), env)).status,
      401
    );

    // Conecta TV e Celular via worker -> Tv DO
    const agora = Math.floor(Date.now() / 1000);
    const bTv = await assinarCompanion(SEGREDO, {
      tipo: "tv", tvId: TV_ID, conta: "nuvio:acc1", geracao: 1, nomeTv: "Sala", perfil: 1, perfilNome: "Henrique", exp: agora + 300,
    });
    const rTv = await worker.fetch(
      new Request(`https://juntos.test/tv/ws?b=${encodeURIComponent(bTv)}`, { headers: { upgrade: "websocket" } }),
      env
    );
    assert.equal(rTv.wsStatus, 101);
    const tvCtx = env.TV._inst.ctx;
    assert.equal(tvCtx._getAuto().request, '{"t":"ping"}');
    assert.equal(tvCtx._getAuto().response, '{"t":"pong"}');

    const bCel = await assinarCompanion(SEGREDO, {
      tipo: "cel", tvId: TV_ID, celId: "cel-do", conta: "nuvio:acc1", escopo: "casa", nome: "Pixel", pendente: 0, exp: agora + 300,
    });
    await worker.fetch(
      new Request(`https://juntos.test/tv/ws?b=${encodeURIComponent(bCel)}`, { headers: { upgrade: "websocket" } }),
      env
    );

    const tvWs = sockets.find((s) => s.tags.includes("tv"));
    const celWs = sockets.find((s) => s.tags.includes("cel:cel-do"));
    await env.TV._inst.webSocketMessage(tvWs, JSON.stringify({ t: "estado", tela: "player", titulo: "Fallout", tocando: 1, pos: 50, dur: 1000 }));
    const putsAntes = puts;

    // Ping, tick de pos e visivel nao gravam em storage
    await env.TV._inst.webSocketMessage(celWs, JSON.stringify({ t: "ping", c: 7 }));
    await env.TV._inst.webSocketMessage(tvWs, JSON.stringify({ t: "estado", tela: "player", titulo: "Fallout", tocando: 1, pos: 52, dur: 1000 }));
    await env.TV._inst.webSocketMessage(celWs, JSON.stringify({ t: "visivel", v: 1 }));
    assert.equal(puts, putsAntes, "ping, tick de pos e visivel nao gravam em storage");

    // Simula despertar da hibernacao (nova instancia Tv com o mesmo storage e sockets)
    const tvHibernado = new Tv(makeCtx(), env);
    await new Promise((r) => setTimeout(r, 10));
    await tvHibernado.webSocketMessage(tvWs, JSON.stringify({ t: "chamar_celular", motivo: "chamar_central" }));
    assert.equal(tvWs.enviados.at(-1).t, "push_resultado");
    assert.equal(tvWs.enviados.at(-1).suprimido, 1);
    assert.equal(celWs.enviados.at(-1).t, "chamado");

    // Mensagem > 8192 bytes fecha socket com 1009
    await tvHibernado.webSocketMessage(celWs, "x".repeat(8193));
    assert.equal(celWs.fechado.codigo, 1009);

    // Uma aba desconectou por HTTP. A outra perde o WS e o bilhete anterior.
    const celId = "0".repeat(32), conta = "nuvio:acc1";
    const carga = { tvId: TV_ID, conta, celId, exp: agora + 30, n: "uma-vez" };
    const bilhete = await assinarCompanion(SEGREDO, { ...carga, tipo: "cel", escopo: "casa" });
    const abrir = () => worker.fetch(new Request("https://juntos.test/tv/ws?b=" + encodeURIComponent(bilhete), { headers: { upgrade: "websocket" } }), env);
    assert.equal((await abrir()).wsStatus, 101);
    const outro = sockets.find((s) => s.tags.includes("cel:" + celId));
    const revogar = (token) => worker.fetch(new Request("https://juntos.local/interno/companion/revogar", {
      method: "POST", headers: { authorization: "Bearer " + token },
    }), env);
    const rev = (opts) => assinarCompanion(SEGREDO, { ...carga, tipo: "revogar_companion", ...opts });
    assert.equal((await revogar(bilhete)).status, 401);
    assert.equal((await revogar(await rev({ exp: agora - 5 }))).status, 401);
    assert.equal((await revogar(await rev({ conta: "nuvio:outra" }))).status, 403);
    assert.ok(!outro.fechado);
    const prova = await rev();
    assert.equal(await conferirCompanion([SEGREDO], prova), null);
    assert.equal((await revogar(prova)).status, 204);
    assert.equal(outro.fechado.codigo, 4403);
    assert.equal(outro.enviados.at(-1).motivo, "revogado");
    assert.equal((await revogar(prova)).status, 204);
    assert.equal(JSON.parse(kv.get("s")).bloqueados[celId], 1);
  } finally {
    globalThis.Response = origResponse;
  }
});

test("TvLogica Onda 5: espelho compacto, comandos novos e ocultacao estrita em PIN/Escolha/Infantil", () => {
  const { l, tvCx } = criarTv(1, "Henrique");
  const c1 = l.conectar({
    tipo: "cel",
    tvId: TV_ID,
    celId: "cel-o5",
    conta: "nuvio:acc1",
    escopo: "casa",
    nome: "Pixel",
    pendente: 0,
  });
  assert.ok(c1.ok);

  // TV publica espelho completo da Onda 5
  const estOut = l.mensagem(tvCx, {
    t: "estado",
    tela: "grupo",
    grupoCod: "619482",
    grupoFase: "match",
    grupoVencedor: "A Chegada",
    grupoMembros: 3,
    grupoProntos: 3,
    resenhaImdb: "tt2543164",
    resenhaNota10: 9,
    resenhaSpoiler: 1,
    resenhaLinkLb: "https://letterboxd.com/henrique/film/arrival-2016/",
    diarioTotal: 42,
    acento: "6468D9",
    acentoTinta: "ffffff",
    acentoMarca: "bec6fe",
    acentoImersivo: 1,
  });
  const snap = enviosPara(estOut, "cel:cel-o5", "estado")[0];
  assert.equal(snap.estado.grupoCod, "619482");
  assert.equal(snap.estado.grupoFase, "match");
  assert.equal(snap.estado.grupoVencedor, "A Chegada");
  assert.equal(snap.estado.grupoMembros, 3);
  assert.equal(snap.estado.grupoProntos, 3);
  assert.equal(snap.estado.resenhaImdb, "tt2543164");
  assert.equal(snap.estado.resenhaNota10, 9);
  assert.equal(snap.estado.resenhaSpoiler, 1);
  assert.equal(snap.estado.resenhaLinkLb, "https://letterboxd.com/henrique/film/arrival-2016/");
  assert.equal(snap.estado.diarioTotal, 42);
  assert.equal(snap.estado.acento, "6468d9");
  assert.equal(snap.estado.acentoTinta, "ffffff");
  assert.equal(snap.estado.acentoMarca, "bec6fe");
  assert.equal(snap.estado.acentoImersivo, 1);

  // Cor malformada nao passa e nao apaga a que havia
  const corRuim = l.mensagem(tvCx, { t: "estado", titulo: "Outro", acento: "red;}" });
  assert.equal(enviosPara(corRuim, "cel:cel-o5", "estado")[0].estado.acento, "6468d9");

  // Link invalido nao entra no espelho
  const invLink = l.mensagem(tvCx, {
    t: "estado",
    resenhaLinkLb: "https://evil.test/fake",
  });
  assert.equal(enviosPara(invLink, "cel:cel-o5", "estado")[0].estado.resenhaLinkLb, "");

  // Celular envia novos comandos Onda 5 -> TV recebe
  const ger = l.serializar().geracao;
  const cmdVotar = l.mensagem(c1.cx, { t: "cmd", geracao: ger, op: "grupo_votar", codigo: "619482", cartaId: "arrival", voto: 2 });
  assert.deepEqual(enviosPara(cmdVotar, "tv", "cmd")[0], {
    t: "cmd", geracao: ger, celId: "cel-o5", celNome: "Pixel", op: "grupo_votar", codigo: "619482", cartaId: "arrival", voto: 2,
  });

  const cmdSala = l.mensagem(c1.cx, { t: "cmd", geracao: ger, op: "grupo_abrir_sala", imdb: "tt2543164", titulo: "A Chegada", codigo: "619482" });
  assert.equal(enviosPara(cmdSala, "tv", "cmd")[0].op, "grupo_abrir_sala");
  assert.equal(enviosPara(cmdSala, "tv", "cmd")[0].imdb, "tt2543164");

  const cmdRes = l.mensagem(c1.cx, {
    t: "cmd", geracao: ger, op: "resenha_atualizada", imdb: "tt2543164", nota10: 10, spoiler: 1, visivel: 1, amei: 1,
    linkLb: "https://boxd.it/abc12",
  });
  assert.equal(enviosPara(cmdRes, "tv", "cmd")[0].spoiler, 1);
  assert.equal(enviosPara(cmdRes, "tv", "cmd")[0].linkLb, "https://boxd.it/abc12");

  const cmdDia = l.mensagem(c1.cx, { t: "cmd", geracao: ger, op: "diario_atualizado", total: 45, casadas: 3, pendentes: 1 });
  assert.equal(enviosPara(cmdDia, "tv", "cmd")[0].total, 45);

  // Privacidade estrita: PIN / Infantil / Escolha limpa e oculta TUDO
  const pinOut = l.mensagem(tvCx, { t: "estado", tela: "pin", pinAtivo: 1 });
  const snapPin = enviosPara(pinOut, "cel:cel-o5", "estado")[0];
  assert.equal(snapPin.status, "restrito");
  assert.equal(snapPin.estado.grupoCod, undefined);
  assert.equal(snapPin.estado.resenhaImdb, undefined);
  assert.equal(snapPin.estado.diarioTotal, undefined);
  assert.equal(snapPin.estado.acento, undefined);
  assert.equal(snapPin.estado.acentoImersivo, undefined);
  const intEstado = l.serializar().estado;
  assert.equal(intEstado.grupoCod, "");
  assert.equal(intEstado.grupoVencedor, "");
  assert.equal(intEstado.resenhaImdb, "");
  assert.equal(intEstado.resenhaLinkLb, "");
  assert.equal(intEstado.diarioTotal, 0);

  // Comandos Onda 5 recusados enquanto restrito
  const rej = l.mensagem(c1.cx, { t: "cmd", geracao: l.serializar().geracao, op: "grupo_abrir_sala", imdb: "tt2543164" });
  assert.equal(enviosPara(rej, "cel:cel-o5", "recusado")[0].motivo, "pin");
  assert.equal(enviosPara(rej, "tv", "cmd").length, 0);
});

function contextoCompanion(script, serviceWorker, opcoes = {}) {
  const stubEl = () => ({
    value: "", textContent: "", innerHTML: "", style: {}, disabled: false,
    setAttribute() {}, focus() {}, addEventListener() {}, querySelectorAll() { return []; },
  });
  const ctx = {
    console,
    TextDecoder,
    Uint8Array,
    Map,
    Set,
    Date,
    Math,
    JSON,
    URL,
    Blob: globalThis.Blob,
    DecompressionStream: globalThis.DecompressionStream,
    Response: globalThis.Response,
    document: {
      documentElement: { lang: "pt", dataset: {} },
      getElementById: () => null,
      querySelector: () => null,
      querySelectorAll: () => [],
      addEventListener() {},
      createElement: stubEl,
      activeElement: null,
      visibilityState: "visible",
    },
    window: {},
    navigator: { language: "pt-BR", userAgent: "Node", serviceWorker },
    location: { origin: "https://juntos.test", host: "juntos.test", protocol: "https:" },
    localStorage: { getItem: () => null, setItem() {}, removeItem() {} },
    sessionStorage: { getItem: () => null, setItem() {}, removeItem() {} },
    fetch: async () => ({ ok: false, status: 500, headers: new Headers() }),
    setTimeout: () => 0,
    clearTimeout() {},
    intervalos: [],
    setInterval: (fn, ms) => ctx.intervalos.push({ fn, ms }),
    CSS: { escape: (x) => x },
  };
  if (opcoes.w) Object.assign(ctx.window, {
    innerWidth: opcoes.w, innerHeight: opcoes.h,
    matchMedia: (s) => ({ matches: opcoes.coarse === false ? false : s === "(pointer: coarse)" }),
  });
  if (opcoes.pontos !== undefined) ctx.navigator.maxTouchPoints = opcoes.pontos;
  if (opcoes.userAgent) ctx.navigator.userAgent = opcoes.userAgent;
  vm.createContext(ctx);
  vm.runInContext(script, ctx);
  return ctx;
}


// Executa o script entregue pelo Worker, inclusive o primeiro render em telas
// largas. A sessão, o relógio, as duas TVs e o provedor são locais à bancada.
async function companion21(opcoes = {}) {
  const u = new URL("https://juntos.test/c");
  const html = await respostaCompanion(new Request(u), u, {}).text();
  const ctx = contextoCompanion(html.match(/<script nonce="[0-9a-f]{32}">([\s\S]*?)<\/script>/)[1], null, opcoes);
  const executar = (s) => vm.runInContext(s, ctx);
  ctx.executar = executar;
  ctx.AbortController = AbortController;
  ctx.setTimeout = (f) => { queueMicrotask(f); return 1; };
  executar('render = () => {}; st.wsStatus = "online"');
  return ctx;
}

test("Companion • AIOStreams aguarda a TV e separa login, recusa e falha de conexão", async () => {
  for (const estado of [2, 3, 0]) {
    const { executar } = await companion21();
    await executar(`
      nPag = "aio";
      nF.aio = { origem: "", uuid: "sample-uuid", senha: "sample-password" };
      let avisoAio = "", consultasAio = 0;
      dizer = texto => { avisoAio = texto; };
      nPedir = async op => {
        if (op === "aio") return { ok: 1 };
        if (op !== "aio_estado") throw new Error("Comando inesperado");
        return { ok: 1, e: ++consultasAio === 1 ? 1 : ${estado}, salvo: 3 };
      };
      nMandaAio()
    `);
    assert.equal(executar("nOcupado"), "");
    if (estado === 2) {
      assert.equal(executar("avisoAio"), executar("N.aioOk"));
      assert.equal(executar("nPag + nRuim + nF.aio.uuid + nF.aio.senha"), "");
    } else {
      assert.equal(executar("avisoAio"), "");
      assert.equal(executar("nPag"), "aio");
      assert.equal(executar("nRuim"), executar(estado === 3 ? "N.aioAcesso" : "N.aioRuim"));
    }
  }
});

test("Companion • AIOStreams com login aceito pede só o link que faltou e permite salvar", async () => {
  const { executar } = await companion21();
  await executar(`
    nPag = "aio"; nF.aio = { origem: "", uuid: "id-teste", senha: "senha-teste" };
    let pedidosAio = 0, senhaVazia, resultadoAio;
    dizer = t => { resultadoAio = t; };
    nPedir = async (op, dados) => {
      if (op === "aio") {
        senhaVazia = dados.senha === "";
        return { ok:1, tentativa: ++pedidosAio };
      }
      return { ok:1, tentativa:pedidosAio, e:pedidosAio === 1 ? 4 : 2, salvo:3 };
    };
    nMandaAio()
  `);
  assert.equal(executar("nRuim + nOcupado + nF.aio.senha + nF.aio.uuid + nF.aio.origem"), "");
  assert.match(executar("nVerAio().esq"), /Login aceito/);
  assert.match(executar("nVerAio().html"), /Salvar instância/);
  assert.doesNotMatch(executar("nVerAio().html"), /nf-aio-(senha|origem)/);
  await executar('nF.aio.uuid = "apenas-id"; nMandaAio()');
  assert.equal(executar("pedidosAio"), 1);
  await executar('nF.aio.uuid = "https://teste.invalid/manifest.json"; nMandaAio()');
  assert.equal(executar("pedidosAio"), 2);
  assert.equal(executar("senhaVazia && resultadoAio === N.aioOk && !nPag"), true);
});

test("Companion • TV antiga não confirma instalação nem recusa de senha do AIOStreams", async () => {
  for (const e of [2, 3]) {
    const { executar } = await companion21();
    await executar(
      'nPag = "aio"; nF.aio = { origem: "", uuid: "id-teste", senha: "senha-teste" };' +
      'let avisoAntigo = ""; dizer = t => { avisoAntigo = t; };' +
      'nPedir = async op => op === "aio" ? { ok: 1 } : { ok: 1, e: ' + e + ' }; nMandaAio()'
    );
    assert.equal(executar("avisoAntigo + nOcupado + nF.aio.senha"), "");
    assert.equal(executar("nPag"), "aio");
    assert.match(executar("nRuim"), /TV/);
    assert.notEqual(executar("nRuim"), executar("N.aioAcesso"));
  }
});

test("Companion • AIOStreams na aba TV lista, reabre e separa TV, perfil e dados públicos", async () => {
  const { executar } = await companion21();
  await executar(`
    st.cred = { tvId:"sala", celId:"um", celSegredo:"local", nomeTv:"Sala" };
    st.snap = { status:"ativo", tvOnline:1, perfil:2, estado:{ chave:"k" } };
    st.tab = "controle"; nSub = "tv";
    let discoAio, abriuAio, leiturasAio = 0;
    salvarCredencial = c => { discoAio = copiarCredencial(c); };
    nPedir = async (op, d) => {
      if (op === "aio_abrir") { abriuAio = d; return { ok:1 }; }
      if (op !== "aio_lista") throw new Error("Comando inesperado");
      leiturasAio++;
      return {ok:1, v:13, perfil:2, aberta:5, l:[{i:1, a:0}, {i:5, a:1, url:"privado"}]};
    };
    nPrepararAio();
  `);
  assert.match(executar("nMenuTv()"), /2 instâncias neste perfil/);
  assert.equal(executar("discoAio.aioTotal"), 2);
  assert.doesNotMatch(executar("JSON.stringify([discoAio,nAio])"), /privado/);
  await executar("nPrepararAio()");
  assert.equal(executar("leiturasAio"), 1);
  assert.match(executar('nPag = "aio"; nVerAio().html'), /Aberta na TV/);
  assert.equal(executar('nVerAio().html.split("Abrir na TV").length - 1'), 1);
  assert.doesNotMatch(executar("nVerAio().html"), /nf-aio-senha/);
  executar('nFuncao("aioOutra", "nova")');
  assert.match(executar("nVerAio().html"), /nf-aio-senha/);
  assert.doesNotMatch(executar("nVerAio().html"), /aioAbrir/);
  executar('nF.aio.senha = "privado"; nFuncao("aioOutra", "cancelar")');
  assert.equal(executar("nF.aio.senha"), "");
  assert.match(executar("nVerAio().html"), /aioAbrir/);
  executar('nF.aio.uuid = "primeira-edicao"; nFuncao("aioOutra", "cancelar")');
  assert.match(executar("nVerAio().html"), /aioAbrir/);
  await executar("nAbrirAio(5)");
  assert.equal(executar("JSON.stringify(abriuAio)"), '{"i":5,"v":13,"perfil":2}');
  executar('nF.aio.senha = nF.aio.uuid = "privado"; nSelecionarAba("agora")');
  assert.equal(executar("nF.aio.senha + nF.aio.uuid"), "");
  assert.match(executar("nAio = null; st.snap.tvOnline = 0; nMenuTv()"), /2 instâncias/);
  assert.equal(executar("st.snap.perfil = 3; nMenuTv()"), "");
  await executar('st.snap.tvOnline = 1; nPrepararAio(true)');
  assert.equal(executar("nTotalAio()"), 0);
  const velha = executar('st.snap.perfil = 2; let fimAio; nPedir = () => new Promise(f => fimAio = f); nPrepararAio(true)');
  executar('nLimpaSessao(); st.cred = {tvId:"quarto", celId:"outro"}; fimAio({ok:1,v:17,perfil:2,l:[{i:7,a:1}]})');
  await velha;
  assert.equal(executar("nTotalAio()"), 0);
});

test("Companion • AIOStreams conserva o caminho da instância, valida o destino e dispensa senha no manifesto", async () => {
  const { executar } = await companion21();
  const dados = (uuid, origem = "", senha = "teste") => executar("nDadosAio(" + JSON.stringify({ uuid, origem, senha }) + ")");
  const id = "00000000-0000-4000-8000-000000000001", base = "https://example.invalid/sub";
  assert.equal(dados(base + "/stremio/" + id + "/configure").origem, base);
  assert.equal(dados(base + "/configure?uuid=" + id).uuid, id);
  assert.equal(dados(base + "/configure?uuid=" + id, "https://outra.invalid"), null);
  assert.equal(dados("stremio://example.invalid/manifest.json").senha, "");
  assert.equal(dados(id, "http://example.invalid"), null);
  assert.equal(dados(id, "https://user@example.invalid"), null);
});

test("Companion • oferece notificações antes da primeira TV e só pede permissão no toque", async () => {
  const { executar } = await companion21();
  executar(`
    let permissoes = 0, inscricoes = 0, guardado = "";
    localStorage.setItem = (k, v) => { if (k === N_AVISOS_INICIO) guardado = v; };
    window.PushManager = {};
    window.Notification = globalThis.Notification = { permission: "default",
      requestPermission: async () => { permissoes++; Notification.permission = "granted"; return "granted"; } };
    navigator.serviceWorker = { register: async () => ({pushManager:{ getSubscription:async () => ({}) }}) };
    enviarAssinaturaPush = async () => { inscricoes++; return true; };
  `);
  assert.equal(executar("nVista({}).k"), "boas-noticias");
  assert.match(executar("nVista({}).html"), /Ativar notificações/);
  assert.equal(executar("permissoes"), 0);
  executar('nAvancar("ativar")');
  assert.equal(executar("permissoes"), 1);
  await new Promise(ok => setImmediate(ok));
  assert.equal(executar("guardado"), "aguardaTV");
  assert.equal(executar("inscricoes"), 0);
  assert.equal(executar('st.cred = { tvId:"sala" }; st.vapidPublica="v"; st.snap={status:"pendente"}; nCompletarPrimeirosAvisos()'), false);
  assert.equal(executar('st.snap.status = "ativo"; nCompletarPrimeirosAvisos()'), true);
  await new Promise(ok => setImmediate(ok));
  assert.equal(executar("inscricoes"), 1);
  assert.equal(executar("permissoes"), 1);
  assert.equal(executar("nCompletarPrimeirosAvisos()"), false);
  assert.equal(executar("st.pushEstado"), "ok");
});

test("Companion • Agora não, permissão bloqueada, iPhone no navegador e abertura por QR", async () => {
  const { executar } = await companion21({ userAgent: "iPhone AppleWebKit Mobile Safari" });
  assert.match(executar("nVista({}).html"), /Tela de Início/);
  assert.equal(executar('st.codigoUrl = "123456"; nPerguntarAvisos()'), false);
  assert.equal(executar('st.codigoUrl = ""; nAvancar("ativar"); st.instalar'), true);
  assert.equal(executar("st.instalar = false; nPerguntarAvisos()"), false);
  executar('navigator.standalone = true; window.PushManager = {}; window.Notification = globalThis.Notification = {permission:"default"}');
  assert.equal(executar("nPerguntarAvisos()"), true);
  assert.equal(executar('nAvancar("fechar"); nVista({}).k'), "boas-vindas");
  assert.equal(executar('nAvancar("fim"); nPerguntarAvisos()'), false);
  assert.equal(executar('nAvisosInicio = ""; Notification.permission = "denied"; nPerguntarAvisos()'), false);
  assert.equal(executar('Notification.permission = "granted"; nPerguntarAvisos()'), false);
});

test("2.1 • o guia inicia nas três posturas e libera o código só com seis dígitos", async () => {
  for (const [w, h, pose] of [[951, 669, "aberto"], [654, 842, "mesa"], [466, 678, "fechado"]]) {
    const { executar } = await companion21({ w, h });
    assert.equal(executar("nPose"), pose);
    assert.equal(executar("nPrimeira().k"), "boas-vindas");
    assert.match(executar('st.codigoForm = "123 45"; nPrimeira().html'), /id="pairBtn"[^>]+disabled/);
    assert.doesNotMatch(executar('st.codigoForm = "123 456"; nPrimeira().html'), /id="pairBtn"[^>]+disabled/);
    assert.match(executar("nVerParear().html"), /Entrar na votação/);
    assert.equal(executar('nDigitarQr(); nQr.manual'), true);
  }
});

test("2.1 • Duo com ponteiro fine usa os pontos de toque para abrir o layout lateral", async () => {
  const apple = "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7)";
  const { executar } = await companion21({ w: 466, h: 678, coarse: false, pontos: 5, userAgent: apple });
  assert.equal(executar("nPose"), "fechado");
  assert.equal(executar("document.documentElement.dataset.duo"), "fechado");
  for (const [w, h] of [[390, 844], [390, 645], [414, 628], [411, 659]]) {
    const comum = await companion21({ w, h, coarse: true, pontos: 5, userAgent: apple });
    assert.equal(comum.executar("nPose"), "", w + "x" + h + " e celular comum, nao Duo");
  }
  const toque = await companion21({ w: 1366, h: 650, coarse: false, pontos: 10, userAgent: "Mozilla/5.0 (Windows NT 10.0; Win64; x64)" });
  assert.equal(toque.executar("nPose"), "", "notebook com toque nao vira Duo");
  const desktop = await companion21({ w: 1440, h: 900, coarse: false, pontos: 0 });
  assert.equal(desktop.executar("nPose"), "");
});

test("Companion UI: bloqueio no Duo usa o painel principal e nao deixa coluna vazia", () => {
  const { rodar } = contextoUiTvs();
  const v = rodar('st.snap = { status: "restrito", tvOnline: 1, tela: "home", estado: { tela: "home" } }; nBloqueio(st.snap)');
  assert.equal(v.esq, "");
  assert.match(v.html, /Escolha de perfil/);
});

test("2.1 • a identidade instalada tem tamanhos reais, ícone recortável e de uma cor", async () => {
  for (const base of ["/c", "/c/novo"]) {
    const m = JSON.parse(manifestCompanion(base));
    assert.ok(m.icons.find((x) => x.purpose === "maskable"));
    assert.ok(m.icons.find((x) => x.purpose === "monochrome"));
    for (const i of m.icons) {
      const u = new URL(i.src, "https://juntos.test");
      const png = Buffer.from(await respostaCompanion(new Request(u), u).arrayBuffer());
      assert.equal(png.readUInt32BE(16) + "x" + png.readUInt32BE(20), i.sizes);
    }
  }
});

test("2.1 • o comprovante abre o suporte sem anexar dados do registro", async () => {
  const { executar } = await companion21();
  assert.doesNotMatch(executar("nVerRecibo().html"), /href=/);
  const html = executar('nRec = {e: 2, codigo:"K7M2QX"}; nVerRecibo().html');
  assert.match(html, /K7M2QX/);
  assert.match(html, /Relatar no GitHub/);
  const links = [...html.matchAll(/href="([^"]+)"/g)].map(x => new URL(x[1]));
  assert.deepEqual(links.map(u => u.host), ["discord.gg", "github.com"]);
  for (const u of links) {
    assert.equal(u.search + u.hash, "");
    assert.equal(u.href.includes("K7M2QX"), false);
  }
});

test("2.1 • o controle distingue uma faixa, segunda manual e tradução autorizada na TV", async () => {
  const { executar } = await companion21();
  assert.equal(executar("nSegunda({ segundaLegenda: 0 }, true)"), "");
  assert.match(executar("nSegunda({ segundaLegenda: 1 }, true)"), /Segunda legenda ativa/);
  const html = executar("nSegunda({ segundaLegenda: 2 }, false)");
  assert.match(html, /Tradução para português/);
  assert.match(html, /Desative em Legendas na TV/);
  assert.doesNotMatch(html, /data-cmd=/);
  assert.doesNotMatch(executar('nListas({ legenda: "Inglês", legendas:["Inglês"] })'), /segunda faixa/);
});

test("2.1 • Diário no perfil infantil usa o dono e um PIN interrompe a repetição de 409", async () => {
  const ctx = await companion21();
  const e = ctx.executar;
  e('st.cred = {celId:"c"}; st.snap = {status:"restrito",tela:"infantil",perfil:3}');
  assert.deepEqual({ ...e("perfilDiario()") }, { diarioDono: 1 });
  ctx.tentativas = 0;
  ctx.postApi = async () => {
    ctx.tentativas++;
    if (ctx.tentativas === 2) e('st.snap.tela = "pin"; limparDadosPerfil()');
    return { status: 409, dados: { codigo: "perfil_em_transicao" } };
  };
  await assert.rejects(e('postDiario("/resumo", perfilDiario())'), /perfil mudou/);
  assert.equal(ctx.tentativas, 2);
  assert.throws(() => e("perfilDiario()"), /indisponivel/);
  e('st.snap = {status:"ativo",perfil:2}');
  assert.deepEqual({ ...e("perfilDiario()") }, { diarioDono: 0, perfil: 2 });
});

test("2.1 • resposta de gravação tardia não marca a edição seguinte como salva", async () => {
  const ctx = await companion21();
  const e = ctx.executar;
  e('st.cred = {celId:"c"}; st.snap = {status:"ativo",perfil:1}; st.resenha.imdbAtivo = "tt100"');
  e('const ed = rascunhoAtual("tt100"); ed.texto = "Primeira"; ed.visivel = 0; editarResenha(ed)');
  const pedidos = [];
  let soltar;
  ctx.postApi = (rota, dados) => {
    pedidos.push(dados);
    return new Promise((ok) => { soltar = ok; });
  };
  const gravando = e("salvarResenha()");
  e('ed.texto = "Editada"; editarResenha(ed)');
  await e("salvarResenha()");
  assert.equal(pedidos.length, 1);
  soltar({ ok: true });
  await gravando;
  assert.equal(pedidos[0].visivel, 0);
  assert.equal(pedidos[0].texto, "Primeira");
  assert.equal(e("ed.salvo"), false);
  assert.equal(e("ed.texto"), "Editada");
  const novamente = e("salvarResenha()");
  soltar({ ok: true });
  await novamente;
  assert.equal(e("ed.salvo"), true);
});

test("2.1 • outra TV só recebe os seis dígitos e voltar descarta a resposta em trânsito", async () => {
  const ctx = await companion21();
  const e = ctx.executar;
  e('st.cred={tvId:"sala",celId:"c"}; st.snap={status:"ativo"}; nAbre("conta"); nOutra.d="124578"');
  let corpo, soltar;
  ctx.postApi = (rota, p) => {
    assert.equal(rota, "/v1/parear/abrir"); corpo = p;
    return new Promise((ok) => { soltar = ok; });
  };
  const p = e("nAbrirContaTv()");
  assert.deepEqual({ ...corpo }, { codigo: "124578" });
  e('nAbre("")');
  const abertos = [];
  ctx.location.assign = (url) => abertos.push(url);
  soltar({ ok: true, dados: { url: "https://conta.test/tv-login?code=" + "b".repeat(32) } });
  await p;
  assert.equal(e("st.cred.tvId"), "sala");
  assert.deepEqual(abertos, []);
});

test("2.1 • recusa e falta de espaço conservam a TV anterior", async () => {
  for (const aceitou of [false, true]) {
    const ctx = await companion21();
    const e = ctx.executar;
    const a = { tvId: "sala", celId: "um", celSegredo: crypto.randomUUID(), nomeTv: "TV da sala" };
    const b = { tvId: "quarto", celId: "dois", celSegredo: crypto.randomUUID(), nomeTv: "TV do quarto" };
    ctx.localStorage.getItem = () => JSON.stringify(a);
    ctx.localStorage.setItem = () => { throw new Error("sem espaço"); };
    ctx.tvA = a; ctx.tvB = b;
    const removidos = [];
    ctx.encerrarVinculo = async (cred) => { removidos.push(cred.tvId); };
    e("retomarTv = () => {}; credNoDisco=tvA; tvAnterior=tvA; st.cred=tvB");
    if (aceitou) assert.equal(e("confirmarNovaTv()"), false);
    else e("desconectarLocal(T.recusadoTv)");
    assert.equal(e("st.cred.tvId"), "sala");
    assert.equal(e("tvAnterior"), null);
    assert.deepEqual(removidos, aceitou ? ["quarto"] : []);
  }
});

test("2.1 • sigilo só durante a votação, cor do participante e saída limpa", async () => {
  const { executar: e } = await companion21();
  e('st.tab="grupo"; st.grupo.nomeForm="Lia"; st.grupo.codigo="123456"; st.grupo.codForm="123 456"');
  assert.match(e("nVerGrupo().esq"), /quem apoiou cada título/);
  e('st.grupo.wsStatus="online"; st.grupo.snap={fase:"votando",pilha:[],membros:[{id:"a",nome:"Ana"},{id:"l",nome:"Lia"}]}');
  assert.doesNotMatch(e("nVerGrupo().esq"), /em segredo/);
  e('Object.assign(st.grupo.snap,{fase:"match",vencedor:{id:"f",titulo:"Filme"},ranking:[{cartaId:"f",votos:[{pessoa:"l",nome:"Lia",valor:1}]}]})');
  assert.match(e("nVerGrupo().esq"), /pes p2 [^>]*>L/);
  e("sairGrupoLocal()");
  assert.equal(e("st.grupo.codForm"), "");
  assert.equal(e("st.grupo.nomeForm"), "Lia");
  assert.match(e("nVerGrupo().html"), /id="entrarGrupo"[^>]+disabled/);
});

test("Companion: atalhos e compartilhamento preservam a identidade e retiram dados da URL", async () => {
  for (const base of ["/c", "/c/novo"]) {
    const mf = JSON.parse(manifestCompanion(base));
    assert.deepEqual(mf.shortcuts.map((x) => x.url), ["agora", "buscar", "juntos", "diario"].map((a) => base + "#atalho=" + a));
    for (const atalho of mf.shortcuts) {
      const icone = new URL(atalho.icons[0].src, "https://juntos.test");
      const png = Buffer.from(await respostaCompanion(new Request(icone), icone).arrayBuffer());
      assert.equal(png.readUInt32BE(16), 96);
      assert.equal(png.readUInt32BE(20), 96);
    }
    assert.equal(mf.share_target.method, "POST");
    assert.equal(mf.share_target.action, base + "/receber");
    const url = new URL(mf.share_target.action, "https://juntos.test");
    const pedido = () => new Request(url, { method: "POST", body: new URLSearchParams({ titulo: "Duna", texto: "https://imdb.com/title/tt1160419/?ref_=privado" }) });
    const res = await respostaCompanion(pedido(), url);
    assert.equal(res.status, 303);
    const destino = new URL(res.headers.get("location"));
    assert.equal(destino.pathname, base);
    assert.equal(destino.search, "");
    const eventos = {};
    vm.runInNewContext(swCompanion(), { self: { location: url, addEventListener: (n, f) => { eventos[n] = f; } }, URL, URLSearchParams, Response });
    let local;
    eventos.fetch({ request: pedido(), respondWith: (p) => { local = p; } });
    assert.equal((await local).headers.get("location"), destino.href);
    const ctx = contextoCompanion(paginaCompanion({ base }).match(/<script>([\s\S]*?)<\/script>/)[1]);
    const app = ctx.document.createElement();
    ctx.document.getElementById = (id) => id === "app" ? app : null;
    ctx.location = destino;
    ctx.history = { replaceState(a, b, u) { assert.equal(u, base); destino.hash = ""; } };
    vm.runInContext('nEntrada(); st.cred = { celId: "c" }; st.snap = { status: "ativo", geracao: 1 }; st.wsStatus = "online"; ws = {readyState:1, send: (v) => envios.push(JSON.parse(v))}', ctx);
    assert.equal(destino.hash, "");
    ctx.envios = [];
    const estado = vm.runInContext("tratarMensagemWs", ctx);
    estado({ t: "estado", status: "ativo", tvOnline: 1, perfil: 3, geracao: 9, estado: { tela: "player" } });
    assert.match(app.innerHTML, /tt1160419/);
    assert.doesNotMatch(app.innerHTML, /privado/);
    assert.equal(ctx.envios.length, 0);
    vm.runInContext("nEnviarFilme()", ctx);
    assert.deepEqual(ctx.envios.map((x) => [x.op, x.imdb]), [["assistir", "tt1160419"]]);
    assert.doesNotMatch(app.innerHTML, /tt1160419/);
    destino.hash = "#atalho=juntos";
    vm.runInContext("nEntrada()", ctx);
    assert.match(app.innerHTML, /id="grupoForm"/);
  }
});

test("Companion: reconhece links de filme sem abrir URLs nem confiar em dominios parecidos", () => {
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1]);
  const ler = vm.runInContext("nLerFilme", ctx);
  assert.equal(ler("Veja https://m.imdb.com/title/tt0133093/?utm=1").imdb, "tt0133093");
  assert.equal(ler("https://letterboxd.com/film/central-do-brasil/").titulo, "central do brasil");
  assert.equal(ler("https://www.themoviedb.org/movie/603-the-matrix?language=pt-BR").titulo, "the matrix");
  assert.equal(ler("https://imdb.com.evil.test/title/tt0133093/").imdb, "");
  assert.equal(ler("https://example.com/filme?token=privado").titulo, "");
  assert.equal(ler("https://www.imdb.com/title/tt1234567x/").imdb, "");
  assert.equal(ler("https://example.com", "Duna (2021) - IMDb").titulo, "Duna");
  assert.equal(ler("Duna: Parte Dois").titulo, "Duna: Parte Dois");
  assert.equal(ler("nuvio-legacy://meta/movie/tt0133093").imdb, "tt0133093");
});

test("Companion: atalho do Diario carrega a resenha e compartilhar nunca atravessa o PIN", () => {
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1]);
  const app = ctx.document.createElement();
  ctx.document.getElementById = (id) => id === "app" ? app : null;
  ctx.location = new URL("https://juntos.test/c#atalho=diario");
  ctx.history = { replaceState() { ctx.location.hash = ""; } };
  vm.runInContext('nEntrada(); st.cred = { celId: "c" }; st.wsStatus = "online"', ctx);
  const estado = vm.runInContext("tratarMensagemWs", ctx);
  const filme = { t: "estado", status: "ativo", geracao: 1, perfil: 1, tvOnline: 1, estado: { tela: "player", imdb: "tt1375666", titulo: "A Origem" } };
  estado(filme);
  assert.equal(vm.runInContext("st.resenha.carregadoImdb", ctx), "tt1375666");
  ctx.location.hash = "#filme=" + encodeURIComponent(JSON.stringify(["https://letterboxd.com/film/parasite-2019/"]));
  vm.runInContext("nEntrada()", ctx);
  assert.match(app.innerHTML, /parasite 2019/);
  estado({ ...filme, status: "restrito", estado: { tela: "pin" } });
  estado({ ...filme, perfil: 2, geracao: 2 });
  assert.doesNotMatch(app.innerHTML, /parasite 2019/);
  assert.equal(vm.runInContext("nFilme || nRecebido", ctx), null);
});

test("TvLogica: abrir busca com titulo respeita geracao e o foco de outro celular", () => {
  const { l, tvCx } = criarTv();
  l.mensagem(tvCx, { t: "estado", tela: "home", perfil: 1 });
  const cel = (celId) => l.conectar({ tipo: "cel", tvId: TV_ID, celId, conta: "nuvio:acc1", escopo: "casa", nome: celId, pendente: 0 }).cx;
  const a = cel("a"), b = cel("b");
  const busca = (geracao) => l.mensagem(a, { t: "cmd", op: "abrir_busca", geracao, valor: "O Auto da Compadecida" });
  assert.equal(enviosPara(busca(1), "tv", "cmd")[0].valor, "O Auto da Compadecida");
  assert.equal(enviosPara(busca(undefined), "tv", "cmd").length, 0);
  l.mensagem(tvCx, { t: "estado", tela: "busca", perfil: 1 });
  l.mensagem(b, { t: "texto", q: "Outra busca", geracao: 1 });
  assert.equal(enviosPara(busca(1), "cel:a", "recusado")[0].motivo, "sem_foco");
});

test("Companion: voz envia so o resultado final e descarta respostas depois de perder o foco ou perfil", () => {
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1]);
  const app = ctx.document.createElement();
  ctx.document.getElementById = (id) => id === "app" ? app : null;
  ctx.envios = [];
  vm.runInContext('st.cred = { celId: "c" }; st.wsStatus = "online"; ws = {readyState:1, send: (v) => envios.push(JSON.parse(v))}', ctx);
  const estado = (extra) => vm.runInContext("tratarMensagemWs", ctx)({ t: "estado", status: "ativo", tvOnline: 1, perfil: 1, geracao: 1, estado: { tela: "busca" }, ...extra });
  estado();
  assert.doesNotMatch(app.innerHTML, /data-n="voz"/);
  let mic, parou = 0;
  ctx.window.webkitSpeechRecognition = class { start() { mic = this; } abort() { parou++; } };
  const iniciar = () => vm.runInContext("nVozIniciar()", ctx);
  iniciar();
  assert.equal(mic.lang, "pt-BR");
  const falar = (isFinal) => mic.onresult({ results: [{ isFinal, 0: { transcript: "  Ainda estou aqui  " } }] });
  falar(false);
  assert.equal(ctx.envios.length, 0);
  falar(true);
  assert.deepEqual(ctx.envios, [{ t: "texto", geracao: 1, q: "Ainda estou aqui" }]);
  iniciar();
  estado({ focoTeclado: { celId: "outro" } });
  falar(true);
  estado();
  iniciar();
  estado({ perfil: 2, geracao: 2 });
  falar(true);
  assert.ok(parou >= 2);
  assert.equal(ctx.envios.length, 1);
});

test("Companion: tela acesa so no controle e na votacao, inclusive com permissao tardia", async () => {
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1]);
  const app = ctx.document.createElement();
  ctx.document.getElementById = (id) => id === "app" ? app : null;
  let ativar, pedidos = 0, liberacoes = 0;
  ctx.navigator.wakeLock = { request: (tipo) => { assert.equal(tipo, "screen"); pedidos++; return new Promise((r) => { ativar = () => r({ release: async () => liberacoes++, addEventListener() {} }); }); } };
  const rodar = (s) => vm.runInContext(s, ctx);
  rodar('st.cred = { celId: "c" }; st.wsStatus = "online"; st.snap = { status: "ativo", tvOnline: 1, estado: { tela: "player" } }; render(); render()');
  assert.equal(pedidos, 1);
  rodar('nIr("tv")');
  ativar(); await new Promise(setImmediate);
  assert.equal(liberacoes, 1);
  rodar('st.grupo.wsStatus = "online"; st.grupo.snap = { fase: "votando", pilha: [{id:"a", titulo:"A"}] }; nIr("juntos")');
  assert.equal(pedidos, 2);
  ativar(); await new Promise(setImmediate);
  ctx.document.visibilityState = "hidden";
  rodar("render()");
  assert.equal(liberacoes, 2);
  ctx.document.visibilityState = "visible";
  ctx.navigator.wakeLock.request = async () => { pedidos++; throw Object.assign(Error("sem permissao"), { name: "NotAllowedError" }); };
  rodar("render()"); await new Promise(setImmediate);
  rodar("render(); nTentarTela({ isTrusted: false })");
  assert.equal(pedidos, 3);
  rodar("nTentarTela({ isTrusted: true })"); await new Promise(setImmediate);
  rodar("nTentarTela({ isTrusted: true }); render()");
  assert.equal(pedidos, 4);
});

test("Companion: a pagina usa a cor de destaque do perfil e guarda para a proxima abertura", () => {
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1]);
  const vars = {}, salvo = [];
  ctx.document.documentElement.style = { setProperty: (k, v) => { vars[k] = v; }, removeProperty: (k) => { delete vars[k]; } };
  // Com duas abas, o estado salvo precisa ser legível entre mensagens.
  const local = new Map();
  ctx.localStorage.getItem = (k) => local.get(k) || null;
  ctx.localStorage.setItem = (k, v) => { local.set(k, v); salvo.push(JSON.parse(v)); };
  ctx.localStorage.removeItem = (k) => local.delete(k);
  ctx.document.getElementById = () => ctx.document.createElement();
  const st = vm.runInContext("st", ctx);
  st.cred = { tvId: "t", celId: "c", celSegredo: "s" };
  const estado = (e) => vm.runInContext("tratarMensagemWs", ctx)({ t: "estado", status: "ativo", geracao: 1, tela: "home", estado: { tela: "home", ...e } });
  estado({ acento: "6468d9", acentoTinta: "ffffff", acentoMarca: "bec6fe" });
  assert.deepEqual(vars, { "--acento": "#6468d9", "--acento-tinta": "#ffffff", "--acento-fraco": "#6468d92e", "--focus": "#bec6fe" });
  assert.equal(salvo.at(-1).acento, "6468d9");
  // TV antiga, sem cor: fica como estava
  estado({});
  assert.equal(vars["--acento"], "#6468d9");
  vm.runInContext("limparCredencial()", ctx);
  assert.deepEqual(vars, {});
});

function contextoComStorage(local, sessao, userAgent = "") {
  const ctx = contextoCompanion("");
  if (userAgent) ctx.navigator.userAgent = userAgent;
  ctx.localStorage = {
    getItem: (k) => local.get(k) || null,
    setItem: (k, v) => local.set(k, String(v)),
    removeItem: (k) => local.delete(k),
  };
  ctx.sessionStorage = {
    getItem: (k) => sessao.get(k) || null,
    setItem: (k, v) => sessao.set(k, String(v)),
    removeItem: (k) => sessao.delete(k),
  };
  vm.runInContext(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1], ctx);
  return ctx;
}

test("Companion multi-TV: migra v1, troca sem revogar e remove so a TV escolhida", () => {
  const a = { tvId: "sala", celId: "um", celSegredo: "segredo-sala", nomeTv: "Sala", nomeCel: "Pixel" };
  const b = { tvId: "quarto", celId: "dois", celSegredo: "segredo-quarto", nomeTv: "Quarto", nomeCel: "Pixel" };
  const local = new Map([["nuvio_companion_v1", JSON.stringify(a)]]);
  const ctx = contextoComStorage(local, new Map());
  const e = (s) => vm.runInContext(s, ctx);
  e("retomarTv = () => {}");
  assert.equal(e("st.cred.tvId"), "sala");
  assert.equal(e("gravarVinculo(" + JSON.stringify(b) + ", { reativar: true })"), true);
  assert.equal(e("st.cred.tvId"), "sala", "adicionar nao troca a TV ativa");
  assert.deepEqual(Array.from(e("listarTvsLocais().map((x) => x.tvId).sort()")), ["quarto", "sala"]);
  const v2 = JSON.parse(local.get("nuvio_companion_v2"));
  assert.deepEqual(Object.keys(v2.vinculos).sort(), ["quarto", "sala"]);

  assert.equal(e('ativarTv("quarto", { retomar: false })'), true);
  assert.equal(e("st.cred.tvId"), "quarto");
  assert.equal(JSON.parse(local.get("nuvio_companion_v1")).tvId, "quarto", "espelho v1 acompanha a ativa");
  e('desconectarLocal("")');
  assert.equal(e("st.cred.tvId"), "sala", "remover a ativa cai para a outra TV");
  const depois = JSON.parse(local.get("nuvio_companion_v2"));
  assert.equal(depois.vinculos.quarto, undefined);
  assert.equal(depois.removidos.quarto.celId, "dois");
  assert.equal(JSON.parse(local.get("nuvio_companion_v1")).tvId, "sala");
});

test("Companion multi-TV: troca em outra aba nao rouba a ativa e remocao remota nao ressuscita", () => {
  const a = { tvId: "sala", celId: "um", celSegredo: "segredo-sala", nomeTv: "Sala" };
  const b = { tvId: "quarto", celId: "dois", celSegredo: "segredo-quarto", nomeTv: "Quarto" };
  const local = new Map();
  const primeiro = contextoComStorage(local, new Map());
  const e1 = (s) => vm.runInContext(s, primeiro);
  e1("retomarTv = () => {}");
  e1("gravarVinculo(" + JSON.stringify(a) + ", { reativar: true, ativar: true })");
  e1("gravarVinculo(" + JSON.stringify(b) + ", { reativar: true })");

  const sessao2 = new Map([["nuvio_companion_tv_ativa_v1", "quarto"]]);
  const segundo = contextoComStorage(local, sessao2);
  const e2 = (s) => vm.runInContext(s, segundo);
  e2("retomarTv = () => {}");
  assert.equal(e2("st.cred.tvId"), "quarto");
  e1('ativarTv("sala", { retomar: false })');
  e2("adotarVinculoDeOutraAba()");
  assert.equal(e2("st.cred.tvId"), "quarto", "a aba mantem sua TV ativa");

  e1('ativarTv("quarto", { retomar: false })');
  e1('desconectarLocal("")');
  assert.equal(e2("adotarVinculoDeOutraAba()"), true);
  assert.equal(e2("st.cred.tvId"), "sala", "a TV removida sai da outra aba e cai para a restante");
  e2("adotarVinculoDeOutraAba()");
  const v2 = JSON.parse(local.get("nuvio_companion_v2"));
  assert.equal(v2.vinculos.quarto, undefined, "tombstone impede a volta do vinculo antigo");
});

test("Companion multi-TV: pareamento adicional nao se autodescarta e ativa a nova TV", async () => {
  const a = { tvId: "sala", celId: "um", celSegredo: "segredo-sala", nomeTv: "Sala", nomeCel: "Pixel" };
  const b = { tvId: "quarto", celId: "dois", celSegredo: "segredo-quarto", nomeTv: "Quarto", nomeCel: "Pixel", perfilDono: 1, expira: 1234 };
  const local = new Map([["nuvio_companion_v1", JSON.stringify(a)]]);
  const sessao = new Map();
  const ctx = contextoComStorage(local, sessao);
  const e = (s) => vm.runInContext(s, ctx);
  const chamadas = [];
  e("retomarTv = () => {}; conectarWs = () => {}; agendarPollPendente = () => {}");
  ctx.postApi = async (rota, corpo) => {
    chamadas.push({ rota, corpo });
    if (rota === "/v1/companion/parear/resgatar") {
      return { ok: true, status: 200, dados: { ...b, estado: "pendente", ws: "", bilhete: "bilhete-b", vapidPublica: "" } };
    }
    if (rota === "/v1/companion/celular/sessao") {
      return { ok: true, status: 200, dados: { ...b, estado: "ativo", ws: "", bilhete: "bilhete-b", vapidPublica: "", nomeTv: "Quarto", perfilDono: 1, expira: 1234 } };
    }
    return { ok: true, status: 200, dados: {} };
  };
  e('st.codigoForm = "123 456"');
  await e("resgatarCodigo(true)");
  assert.equal(e("st.cred.tvId"), "quarto", "a resposta do novo pareamento nao e descartada");
  assert.equal(e("tvAtiva"), "sala", "a TV anterior segue ativa ate a aprovacao");
  assert.equal(await e("renovarSessao(true)"), true);
  assert.equal(e("st.cred.tvId"), "quarto");
  assert.equal(e("tvAtiva"), "quarto", "a TV aprovada vira a ativa da aba");
  assert.equal(sessao.get("nuvio_companion_tv_ativa_v1"), "quarto");
  const v2 = JSON.parse(local.get("nuvio_companion_v2"));
  assert.deepEqual(Object.keys(v2.vinculos).sort(), ["quarto", "sala"]);
  assert.equal(v2.ativo, "quarto");
  assert.equal(JSON.parse(local.get("nuvio_companion_v1")).tvId, "quarto");
  assert.equal(chamadas.some((x) => x.rota === "/v1/companion/celular/desconectar"), false,
    "adicionar outra TV nao revoga a anterior");
});

test("Companion multi-TV: a TV atual continua na tela enquanto o codigo novo e confirmado", async () => {
  const a = { tvId: "sala", celId: "um", celSegredo: "segredo-sala", nomeTv: "Sala", nomeCel: "Pixel" };
  const ctx = contextoComStorage(new Map([["nuvio_companion_v1", JSON.stringify(a)]]), new Map());
  const e = (s) => vm.runInContext(s, ctx);
  e("retomarTv = () => {}; conectarWs = () => {}; agendarPollPendente = () => {}");
  let responder;
  ctx.postApi = () => new Promise((ok) => { responder = ok; });
  e('st.codigoForm = "123 456"');
  const pedido = e("resgatarCodigo(true)");
  assert.equal(e("st.pareando"), true);
  assert.equal(e("st.cred && st.cred.tvId"), "sala", "a TV atual segue ativa durante o pedido");
  assert.equal(e("st.codigoForm"), "123 456", "o codigo digitado nao e apagado");
  responder({ ok: false, status: 404, dados: {} });
  await pedido;
  assert.equal(e("st.cred.tvId"), "sala");
  assert.equal(e("st.pareando"), false);
  assert.notEqual(e("st.erroParear"), "");
});

test("Companion multi-TV: parear de novo uma TV removida reativa o vinculo", async () => {
  const a = { tvId: "sala", celId: "um", celSegredo: "segredo-antigo", nomeTv: "Sala", nomeCel: "Pixel" };
  const novo = { tvId: "sala", celId: "dois", celSegredo: "segredo-novo", nomeTv: "Sala", nomeCel: "Pixel", perfilDono: 1, expira: 1234 };
  const local = new Map([["nuvio_companion_v1", JSON.stringify(a)]]);
  const ctx = contextoComStorage(local, new Map());
  const e = (s) => vm.runInContext(s, ctx);
  e("retomarTv = () => {}; conectarWs = () => {}; agendarPollPendente = () => {}");
  e('removerVinculoLocal("sala"); st.cred = null; st.snap = null');
  assert.equal(JSON.parse(local.get("nuvio_companion_v2")).removidos.sala.celId, "um");
  ctx.postApi = async () => ({ ok: true, status: 200, dados: { ...novo, estado: "pendente", ws: "", bilhete: "b", vapidPublica: "" } });
  e('st.codigoForm = "123 456"');
  await e("resgatarCodigo()");
  assert.equal(e("st.cred.celId"), "dois");
  const v2 = JSON.parse(local.get("nuvio_companion_v2"));
  assert.equal(v2.vinculos.sala.celId, "dois", "o pareamento explicito limpa o tombstone");
  assert.equal(v2.removidos.sala, undefined);
  assert.equal(e("tvAtiva"), "sala");
});

test("Companion multi-TV: parear de novo uma TV salva mas inativa revoga so o celular antigo dela", async () => {
  const a = { tvId: "sala", celId: "um", celSegredo: "segredo-sala", nomeTv: "Sala", nomeCel: "Pixel" };
  const b = { tvId: "quarto", celId: "dois", celSegredo: "segredo-quarto", nomeTv: "Quarto", nomeCel: "Pixel" };
  const novo = { tvId: "quarto", celId: "tres", celSegredo: "segredo-novo", nomeTv: "Quarto", perfilDono: 1, expira: 1234 };
  const local = new Map([["nuvio_companion_v1", JSON.stringify(a)]]);
  const ctx = contextoComStorage(local, new Map());
  const e = (s) => vm.runInContext(s, ctx);
  const chamadas = [];
  e("retomarTv = () => {}; conectarWs = () => {}; agendarPollPendente = () => {}");
  e("gravarVinculo(" + JSON.stringify(b) + ", { reativar: true })");
  ctx.postApi = async (rota, corpo) => {
    chamadas.push({ rota, corpo: { ...corpo } });
    const estado = rota === "/v1/companion/parear/resgatar" ? "pendente" : "ativo";
    return { ok: true, status: 200, dados: { ...novo, estado, ws: "", bilhete: "b", vapidPublica: "" } };
  };
  const revogados = () => chamadas.filter((x) => x.rota === "/v1/companion/celular/desconectar").map((x) => x.corpo);
  assert.equal(e("tvAtiva"), "sala");
  e('st.codigoForm = "123 456"');
  await e("resgatarCodigo(true)");
  assert.deepEqual(revogados(), [], "nada e revogado antes da aprovacao na TV");
  assert.equal(await e("renovarSessao(true)"), true);
  assert.deepEqual(revogados(), [{ tvId: "quarto", celId: "dois", celSegredo: "segredo-quarto" }]);
  const v2 = JSON.parse(local.get("nuvio_companion_v2"));
  assert.equal(v2.vinculos.quarto.celId, "tres");
  assert.equal(v2.vinculos.sala.celId, "um");
});

test("Companion multi-TV: vinculo pela conta normaliza o codigo digitado", async () => {
  const a = { tvId: "sala", celId: "um", celSegredo: "segredo-sala", nomeTv: "Sala", nomeCel: "Pixel" };
  const ctx = contextoComStorage(new Map([["nuvio_companion_v1", JSON.stringify(a)]]), new Map());
  const e = (s) => vm.runInContext(s, ctx);
  e("retomarTv = () => {}");
  let enviado = "";
  ctx.postApi = async (_, corpo) => { enviado = corpo.codigo; return { ok: false, status: 404, dados: {} }; };
  await e('vincularTvConta("' + "c".repeat(32) + '", "123 456")');
  assert.equal(enviado, "123456");
});

test("Companion multi-TV: passagem do iPhone acompanha inclusao e remocao de TVs", () => {
  const a = { tvId: "a".repeat(32), celId: "b".repeat(32), celSegredo: "segredo-a", nomeTv: "Sala", nomeCel: "iPhone" };
  const b = { tvId: "c".repeat(32), celId: "d".repeat(32), celSegredo: "segredo-b", nomeTv: "Quarto", nomeCel: "iPhone" };
  const local = new Map([["nuvio_companion_v1", JSON.stringify(a)]]);
  const ctx = contextoComStorage(local, new Map(), "iPhone");
  const e = (s) => vm.runInContext(s, ctx);
  const corpos = [];
  ctx.fetch = async (rota, init) => {
    corpos.push({ rota, corpo: JSON.parse(init.body) });
    return { ok: true, json: async () => ({}) };
  };
  e("gravarVinculo(" + JSON.stringify(b) + ", { reativar: true })");
  assert.equal(corpos.at(-1).rota, "/c/passagem");
  assert.deepEqual(corpos.at(-1).corpo.credenciais.map((c) => c.tvId).sort(), [a.tvId, b.tvId].sort());
  e('removerVinculoLocal("' + b.tvId + '")');
  assert.deepEqual(corpos.at(-1).corpo.credenciais.map((c) => c.tvId), [a.tvId]);
});

test("Companion multi-TV: cache de push legado nao vira lista vazia", async () => {
  const a = { tvId: "a".repeat(32), celId: "b".repeat(32), celSegredo: "segredo-a", nomeTv: "Sala" };
  const b = { tvId: "c".repeat(32), celId: "d".repeat(32), celSegredo: "segredo-b", nomeTv: "Quarto" };
  const local = new Map([["nuvio_companion_v1", JSON.stringify(a)]]);
  const ctx = contextoComStorage(local, new Map());
  const e = (s) => vm.runInContext(s, ctx);
  const guardado = new Map();
  ctx.caches = {
    open: async () => ({
      match: async (k) => guardado.has(k) ? new Response(guardado.get(k)) : undefined,
      put: async (k, r) => { guardado.set(k, await r.text()); },
      delete: async (k) => guardado.delete(k),
    }),
  };
  e("gravarVinculo(" + JSON.stringify(b) + ", { reativar: true })");
  await e("atualizarCachePush()");
  const dados = JSON.parse(guardado.get("/c/pref/cred"));
  assert.deepEqual(dados.push.slice().sort(), [a.tvId, b.tvId].sort(), "sem lista antiga, todas as TVs continuam elegiveis");
  assert.equal(dados.credenciais.length, 2);
});

test("Passagem: leva todas as TVs ao app instalado e preserva o formato antigo", async () => {
  const env = { SALA_SEGREDO: "s".repeat(40) };
  const pede = (rota, corpo, h = {}, agora = 1000) => respostaPassagem(new Request("https://juntos.test" + rota, {
    method: "POST", body: JSON.stringify(corpo), headers: { origin: "https://juntos.test", ...h } }), new URL("https://juntos.test" + rota), env, agora);
  const a = { tvId: "a".repeat(32), celId: "b".repeat(32), celSegredo: "segredo-a", nomeTv: "Sala", nomeCel: "iPhone" };
  const b = { tvId: "c".repeat(32), celId: "d".repeat(32), celSegredo: "segredo-b", nomeTv: "Quarto", nomeCel: "iPhone" };
  const res = await pede("/c/passagem", { credenciais: [a, b], ativa: b.tvId });
  const cookies = res.headers.getSetCookie();
  const par = cookies.map((c) => c.split(";")[0]).join("; ");
  const abriu = await pede("/c/passagem/abrir", {}, { cookie: par });
  const corpo = await abriu.json();
  assert.deepEqual(corpo.credenciais, [a, b]);
  assert.deepEqual(corpo.cred, b);
  assert.equal(corpo.ativa, b.tvId);

  const muitas = Array.from({ length: 20 }, (_, i) => ({
    tvId: i.toString(16).padStart(32, "0"), celId: (i + 32).toString(16).padStart(32, "0"),
    celSegredo: "segredo-" + i + "-" + "x".repeat(180), nomeTv: "TV " + i, nomeCel: "iPhone",
  }));
  const grande = await pede("/c/passagem", { credenciais: muitas, ativa: muitas[19].tvId });
  const partes = grande.headers.getSetCookie();
  assert.ok(partes.length > 1, "credenciais grandes sao divididas em cookies menores");
  const todas = await (await pede("/c/passagem/abrir", {}, {
    cookie: partes.map((c) => c.split(";")[0]).join("; "),
  })).json();
  assert.equal(todas.credenciais.length, 20);
  assert.equal(todas.cred.tvId, muitas[19].tvId);

  // Gravacao menor por cima da maior: o navegador nao pode guardar as fatias antigas.
  const jarra = new Map();
  const guardar = (r) => {
    for (const linha of r.headers.getSetCookie()) {
      const [par, ...atributos] = linha.split("; ");
      const [nome, valor] = [par.slice(0, par.indexOf("=")), par.slice(par.indexOf("=") + 1)];
      if (atributos.includes("Max-Age=0")) jarra.delete(nome); else jarra.set(nome, valor);
    }
  };
  guardar(grande);
  guardar(await pede("/c/passagem", { credenciais: [a], ativa: a.tvId }));
  assert.deepEqual([...jarra.keys()], ["nv_passagem"]);
  const curta = await (await pede("/c/passagem/abrir", {}, {
    cookie: [...jarra].map(([n, v]) => n + "=" + v).join("; "),
  })).json();
  assert.deepEqual(curta.credenciais, [a]);
});

test("sw.js: push multi-TV roteia o clique e reassina apenas os avisos ligados", async () => {
  const tvA = "a".repeat(32), tvB = "b".repeat(32);
  const eventos = {};
  let dados;
  const ctx = {
    URL, Response, btoa,
    self: {
      location: { origin: "https://juntos.test" },
      addEventListener: (n, f) => { eventos[n] = f; },
      registration: { showNotification: (_, o) => { dados = o.data; } },
    },
  };
  vm.runInNewContext(swCompanion(), ctx);
  let espera;
  eventos.push({ data: { json: () => ({ motivo: "chamar_busca", url: "/c", tvId: tvB }) }, waitUntil: (p) => { espera = p; } });
  await espera;
  assert.equal(dados.tvId, tvB);
  let aberta = "";
  ctx.self.clients = { matchAll: async () => [], openWindow: (u) => { aberta = u; } };
  eventos.notificationclick({ notification: { data: dados, close() {} }, waitUntil: (p) => { espera = p; } });
  await espera;
  assert.equal(aberta, "/c?tv=" + tvB);

  const assinaturas = [];
  const cache = {
    match: async () => new Response(JSON.stringify({
      api: "https://api.test", chave: "chave",
      credenciais: [
        { tvId: tvA, celId: "c1", celSegredo: "s1" },
        { tvId: tvB, celId: "c2", celSegredo: "s2" },
      ],
      push: [tvA],
    })),
  };
  const ctx2 = {
    URL, Response, btoa, caches: { open: async () => cache },
    fetch: async (url, init) => { assinaturas.push({ url, corpo: JSON.parse(init.body) }); return new Response("{}"); },
    self: { addEventListener: (n, f) => { eventos[n] = f; }, registration: { pushManager: {} } },
  };
  vm.runInNewContext(swCompanion(), ctx2);
  const sub = { endpoint: "https://push.test/1", getKey: () => new Uint8Array([1, 2, 3]) };
  eventos.pushsubscriptionchange({ newSubscription: sub, waitUntil: (p) => { espera = p; } });
  await espera;
  assert.equal(assinaturas.length, 1, "so a TV com avisos ligados e reassinada");
  assert.equal(assinaturas[0].corpo.tvId, tvA);
  assert.equal(assinaturas[0].url, "https://api.test/v1/companion/push/assinar");
  let chaveUsada = "";
  ctx2.self.registration.pushManager.subscribe = async (opcoes) => { chaveUsada = opcoes.applicationServerKey; return sub; };
  eventos.pushsubscriptionchange({ waitUntil: (p) => { espera = p; } });
  await espera;
  assert.equal(chaveUsada, "chave", "sem newSubscription o SW usa a chave VAPID salva");
});

test("TvLogica: o chamado espera o celular abrir e a TV sabe quem abriu", () => {
  let t = 1000000;
  const l = new TvLogica({ agora: () => t });
  const tv = l.conectar({ tipo: "tv", tvId: TV_ID, conta: "nuvio:acc1", geracao: 1, nomeTv: "Sala", perfil: 1 }).cx;
  l.mensagem(tv, { t: "estado", tela: "home", perfil: 1 });
  const cel = (id, extra = {}) => l.conectar({ tipo: "cel", tvId: TV_ID, celId: id, conta: "nuvio:acc1", escopo: "perfil", perfilDono: 1, nome: id, pendente: 0, ...extra }).cx;
  const r = l.mensagem(tv, { t: "chamar_celular", motivo: "convite_sala" });
  const id = enviosPara(r, "tv", "push_resultado")[0].id;
  assert.ok(id > 0);
  // Outro perfil abre e nao ve; o dono abre e recebe uma vez so
  const outro = cel("outro", { perfilDono: 2 });
  assert.equal(enviosPara(l.mensagem(outro, { t: "visivel", v: 1 }), "cel:outro", "chamado").length, 0);
  const dono = cel("dono");
  assert.equal(enviosPara(l.mensagem(dono, { t: "visivel", v: 1 }), "cel:dono", "chamado")[0].id, id);
  l.mensagem(dono, { t: "visivel", v: 0 });
  assert.equal(enviosPara(l.mensagem(dono, { t: "visivel", v: 1 }), "cel:dono", "chamado").length, 0);
  assert.equal(enviosPara(l.mensagem(outro, { t: "chamado_aberto", id }), "tv", "chamado_aberto").length, 0);
  assert.equal(enviosPara(l.mensagem(dono, { t: "chamado_aberto", id }), "tv", "chamado_aberto")[0].nome, "dono");
  // Terminou no primeiro; vencido e cancelado tambem nao voltam
  const b = cel("b");
  assert.equal(enviosPara(l.mensagem(b, { t: "visivel", v: 1 }), "cel:b", "chamado").length, 0);
  l.mensagem(b, { t: "visivel", v: 0 });
  l.mensagem(dono, { t: "visivel", v: 0 });
  l.mensagem(tv, { t: "chamar_celular", motivo: "chamar_busca" });
  t += 121000;
  assert.equal(enviosPara(l.mensagem(b, { t: "visivel", v: 1 }), "cel:b", "chamado").length, 0);
  l.mensagem(b, { t: "visivel", v: 0 });
  l.mensagem(tv, { t: "chamar_celular", motivo: "chamar_busca" });
  l.mensagem(tv, { t: "chamar_celular", motivo: "cancelado" });
  assert.equal(enviosPara(l.mensagem(b, { t: "visivel", v: 1 }), "cel:b", "chamado").length, 0);
});

test("TvLogica: chamado de texto vale 5 min e volta com o nome de quem abriu", () => {
  let t = 1000000;
  const l = new TvLogica({ agora: () => t });
  const tv = l.conectar({ tipo: "tv", tvId: TV_ID, conta: "nuvio:acc1", geracao: 1, nomeTv: "Sala", perfil: 1 }).cx;
  l.mensagem(tv, { t: "estado", tela: "ajustes", perfil: 1, campoId: 7, campoTitulo: "Servidor" });
  const r = l.mensagem(tv, { t: "chamar_celular", motivo: "chamar_texto" });
  const p = enviosPara(r, "tv", "push_resultado")[0];
  assert.equal(p.motivo, "chamar_texto");
  assert.equal(p.dispararPush, 1);
  t += 290000;
  const c = l.conectar({ tipo: "cel", tvId: TV_ID, celId: "x", conta: "nuvio:acc1", escopo: "casa", nome: "Pixel", pendente: 0 });
  const v = l.mensagem(c.cx, { t: "visivel", v: 1 });
  const ch = [...enviosPara(c, "cel:x", "chamado"), ...enviosPara(v, "cel:x", "chamado")];
  assert.equal(ch.length, 1);
  assert.equal(ch[0].motivo, "chamar_texto");
  assert.equal(enviosPara(l.mensagem(c.cx, { t: "chamado_aberto", id: ch[0].id }), "tv", "chamado_aberto")[0].nome, "Pixel");
});

test("TvLogica: quem abre no meio do filme recebe a posicao de agora", () => {
  let t = 1000000;
  const l = new TvLogica({ agora: () => t });
  const tv = l.conectar({ tipo: "tv", tvId: TV_ID, conta: "nuvio:acc1", geracao: 1, nomeTv: "Sala", perfil: 1 }).cx;
  l.mensagem(tv, { t: "estado", tela: "player", perfil: 1, tocando: 1, pos: 100, dur: 1000 });
  t += 60000;
  const c = l.conectar({ tipo: "cel", tvId: TV_ID, celId: "x", conta: "nuvio:acc1", escopo: "casa", nome: "x", pendente: 0 });
  assert.equal(enviosPara(c, "cel:x", "estado")[0].estado.pos, 160);
  assert.equal(enviosPara(l.mensagem(tv, { t: "estado", tela: "player", perfil: 1, tocando: 1, pos: 161, dur: 1000 }), "cel:x", "estado").length, 0);
  assert.equal(enviosPara(l.mensagem(tv, { t: "estado", tela: "player", perfil: 1, tocando: 1, pos: 100, dur: 1000 }), "cel:x", "estado")[0].estado.pos, 100);
});

test("Passagem: leva o pareamento ao app instalado uma vez, cifrado", async () => {
  const env = { SALA_SEGREDO: "s".repeat(40) };
  const pede = (rota, corpo, h = {}, agora = 1000) => respostaPassagem(new Request("https://juntos.test" + rota, {
    method: "POST", body: JSON.stringify(corpo), headers: { origin: "https://juntos.test", ...h } }), new URL("https://juntos.test" + rota), env, agora);
  const cred = { tvId: "a".repeat(32), celId: "b".repeat(32), celSegredo: "segredo-do-celular", nomeTv: "Sala", nomeCel: "iPhone" };
  const ck = (await pede("/c/passagem", { cred })).headers.get("set-cookie");
  assert.match(ck, /HttpOnly; SameSite=Strict/);
  assert.equal(ck.includes("segredo-do-celular"), false);
  const par = ck.split(";")[0];
  const abriu = await pede("/c/passagem/abrir", {}, { cookie: par });
  assert.deepEqual((await abriu.json()).cred, cred);
  assert.match(abriu.headers.get("set-cookie"), /Max-Age=0/);
  assert.equal((await (await pede("/c/passagem/abrir", {}, { cookie: par }, 1000 + 8 * 86400)).json()).cred, null);
  assert.equal((await (await pede("/c/passagem/abrir", {}, { cookie: par.slice(0, -4) + "AAAA" })).json()).cred, null);
  assert.equal((await pede("/c/passagem/abrir", {}, { cookie: par, origin: "https://evil.test" })).status, 403);
  assert.equal((await pede("/c/passagem", { cred: { ...cred, tvId: "x" } })).status, 400);
});

test("Companion: depois de parear, o codigo usado sai do endereco", () => {
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1]);
  const trocas = [];
  ctx.history = { replaceState: (a, b, url) => trocas.push(url) };
  Object.assign(ctx.location, { pathname: "/c/203563", search: "?api=x", hash: "#busca" });
  const st = vm.runInContext("st", ctx);
  st.codigoUrl = "203563";
  vm.runInContext("limparCodigoDaUrl()", ctx);
  assert.equal(st.codigoUrl, "");
  assert.deepEqual(trocas, ["/c?api=x#busca"]);
  ctx.location.pathname = "/c/novo/203-563/";
  vm.runInContext("limparCodigoDaUrl()", ctx);
  assert.equal(trocas[1], "/c/novo?api=x#busca");
  ctx.location.pathname = "/c";
  vm.runInContext("limparCodigoDaUrl()", ctx);
  assert.equal(trocas.length, 2);
});

test("Companion: clicar no push de busca volta ao controle e foca o teclado", async () => {
  let receberMensagem;
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1], {
    addEventListener(tipo, fn) { if (tipo === "message") receberMensagem = fn; },
  });
  const app = ctx.document.createElement();
  let focos = 0;
  ctx.document.getElementById = (id) => {
    if (id === "app") return app;
    if (id === "query" && app.innerHTML.includes('id="query"')) return { focus() { focos++; } };
    return null;
  };
  const st = vm.runInContext("st", ctx);
  st.cred = { celId: "cel-1" };
  st.snap = { status: "ativo", tvOnline: 1, estado: { tela: "busca" } };

  const eventos = {};
  let dados, janelaAberta, refocos = 0;
  const aba = {
    url: "https://juntos.test/g",
    postMessage(data) { receberMensagem({ data }); },
    focus() { refocos++; },
  };
  const clients = { matchAll: async () => [aba], openWindow(url) { janelaAberta = url; } };
  vm.runInNewContext(swCompanion(), { URL, self: {
    clients,
    addEventListener(tipo, fn) { eventos[tipo] = fn; },
    registration: { showNotification(_, opcoes) { dados = opcoes.data; } },
  } });
  async function clicar(motivo, url = "/c") {
    let espera;
    function waitUntil(p) { espera = p; }
    eventos.push({ data: { json: () => ({ motivo, url }) }, waitUntil });
    await espera;
    eventos.notificationclick({ notification: { data: dados, close() {} }, waitUntil });
    await espera;
  }
  for (const tab of ["grupo", "resenha", "letterboxd"]) {
    st.tab = tab;
    await clicar("chamar_busca");
    assert.equal(st.tab, "controle");
    assert.match(app.innerHTML, /id="query"/);
  }
  assert.equal(focos, 3);
  assert.equal(refocos, 3);
  assert.equal(janelaAberta, undefined);
  st.tab = "grupo";
  await clicar("desconhecido");
  assert.equal(st.tab, "grupo");
  await clicar("chamar_resenha", "/c#resenha");
  assert.equal(st.tab, "resenha");
  await clicar("chamar_grupo", "/c#votacao");
  assert.match(app.innerHTML, /id="votacaoLocal"/);
  clients.matchAll = async () => [];
  await clicar("chamar_busca");
  assert.equal(janelaAberta, "/c");
});

test("sw.js: titulo e perfil so aparecem no aviso quando a opcao esta ligada", async () => {
  for (const [ligada, esperado] of [[undefined, "TV"], [false, "TV"], [true, "TV (Ana)"]]) {
    const eventos = {};
    let titulo, espera;
    const caches = ligada === undefined ? undefined : { open: async () => ({ match: async () => (ligada ? {} : undefined) }) };
    vm.runInNewContext(swCompanion(), { URL, caches, self: {
      addEventListener(tipo, fn) { eventos[tipo] = fn; },
      registration: { showNotification(t) { titulo = t; } },
    } });
    eventos.push({
      data: { json: () => ({ title: "TV", body: "Convite", detalhe: { title: "TV (Ana)", body: "Duna" } }) },
      waitUntil(p) { espera = p; },
    });
    await espera;
    assert.equal(titulo, esperado);
  }
});

test("companion.js Onda 5: rotas /g/:codigo, zero jargao PT/EN/ES, parse local CSV/ZIP e validacoes", async () => {
  // Rota /g sem codigo tambem funciona e inicia no modo grupo
  const rG0 = respostaCompanion(
    new Request("https://juntos.test/g"),
    new URL("https://juntos.test/g"),
    { REC_URL: "https://nuvio-recomendacoes.henriquef29.workers.dev" }
  );
  assert.equal(rG0.status, 200);
  assert.match(await rG0.text(), /const MODO_INICIAL = "grupo"/);

  const rG = respostaCompanion(
    new Request("https://juntos.test/g/619482?api=http://127.0.0.1:8788"),
    new URL("https://juntos.test/g/619482?api=http://127.0.0.1:8788"),
    { REC_URL: "https://nuvio-recomendacoes.henriquef29.workers.dev" }
  );
  assert.equal(rG.status, 200);
  const cspG = rG.headers.get("content-security-policy");
  assert.match(cspG, /connect-src 'self' wss: ws: https:\/\/nuvio-recomendacoes\.henriquef29\.workers\.dev http:\/\/127\.0\.0\.1:8788/);

  const htmlG = await rG.text();
  const match = htmlG.match(/<script nonce="[0-9a-f]{32}">([\s\S]*?)<\/script>/);
  assert.ok(match);

  // Zero jargao tecnico na copy visivel (TEXTOS + SW + HTML)
  // "TV donde" na traducao espanhola nao e a sigla do servidor.
  const jargaoRe = /(Durable Object|TV DO\b|RFC\s*4180|RFC\s*8291|RFC\s*8292|TAGS_EN|Onda\s*5|\bD1\b|hibern[aá]vel|gen #)/i;
  assert.equal(jargaoRe.test(htmlG), false);
  assert.equal(/\bDO\b/.test(htmlG), false);

  const ctx = contextoCompanion(match[1]);
  // Valida ausencia de termo "Worker" nos TEXTOS localizados PT/EN/ES
  const textosPwa = vm.runInContext("TEXTOS", ctx);
  for (const langObj of Object.values(textosPwa)) {
    const flat = JSON.stringify(langObj);
    assert.equal(/\bWorker\b/i.test(flat), false);
    assert.equal(/\bDO\b/.test(flat), false);
  }

  // Valida linkReviewOk e contagem Trakt <= 200 palavras e limite de 3 tags
  assert.equal(ctx.linkReviewOk("https://letterboxd.com/henrique/film/arrival-2016/"), true);
  assert.equal(ctx.linkReviewOk("https://boxd.it/1a2b3c"), true);
  assert.equal(ctx.linkReviewOk("https://letterboxd.com/henrique/film/arrival-2016/?q=1"), false);
  assert.equal(ctx.linkReviewOk("http://letterboxd.com/henrique/film/arrival-2016/"), false);
  assert.equal(vm.runInContext("popcount12(0b000000001111)", ctx), 4);
  assert.equal(vm.runInContext('contarPalavras("um dois tres")', ctx), 3);

  // Valida parsing local de CSV + ZIP (stored = 0 e deflate = 8)
  const diaryCsv = "Date,Name,Year,Letterboxd URI,Rating,Rewatch,Tags,Watched Date\n2026-11-20,Arrival,2016,https://boxd.it/ab1,4.5,Yes,\"visual, ending\",2026-11-19\n";
  const ratingsCsv = "Date,Name,Year,Letterboxd URI,Rating\n2026-11-21,Dune: Part Two,2024,https://boxd.it/cd2,4.0\n";

  const zipBytes = montarZipTeste([
    { nome: "diary.csv", dados: Buffer.from(diaryCsv, "utf8"), metodo: 0 },
    { nome: "ratings.csv", dados: Buffer.from(ratingsCsv, "utf8"), metodo: 8 },
    { nome: "__MACOSX/._diary.csv", dados: Buffer.from("lixo", "utf8"), metodo: 0 },
  ]);
  const extraidos = await ctx.lerZipLocal(zipBytes);
  assert.equal(Object.keys(extraidos).includes("diary.csv"), true);
  assert.equal(Object.keys(extraidos).includes("ratings.csv"), true);

  const linhas = ctx.linhasDoExport({
    diary: extraidos["diary.csv"],
    ratings: extraidos["ratings.csv"],
  });
  assert.equal(linhas.length, 2);
  assert.equal(linhas[0].titulo, "Arrival");
  assert.equal(linhas[0].nota10, 9);
  assert.equal(linhas[0].rever, 1);
  assert.equal(linhas[0].data, "2026-11-19");
  assert.equal(linhas[1].titulo, "Dune: Part Two");
  assert.equal(linhas[1].nota10, 8);

  // Fallback seguro quando DecompressionStream nao existe no navegador ao abrir ZIP deflate
  ctx.DecompressionStream = undefined;
  await assert.rejects(() => ctx.lerZipLocal(zipBytes), (e) => e && e.codigo === "sem_suporte");

  // Valida renderizacao em modo grupo e limite de 3 tags + 200 palavras Trakt
  const appEl = ctx.document.createElement();
  ctx.document.getElementById = (id) => (id === "app" ? appEl : null);
  vm.runInContext("st.tab = 'grupo'; render();", ctx);
  assert.match(appEl.innerHTML, /619 482/);

  // Simula TV conectada em tela de filme -> entra na aba Resenha, marca 4a tag (bloqueada) e testa PIN restrito
  vm.runInContext(`
    st.cred = { tvId: "0".repeat(32), celId: "1".repeat(32), celSegredo: "s", nomeTv: "TV", nomeCel: "Cel" };
    st.snap = { t: "estado", status: "ativo", tvOnline: 1, geracao: 1, perfil: 1, estado: { tela: "serie", imdb: "tt2543164", titulo: "A Chegada" } };
    st.resenha.imdbAtivo = "tt2543164";
    st.tab = "resenha";
    render();
  `, ctx);
  assert.match(appEl.innerHTML, /A Chegada/);
  assert.match(appEl.innerHTML, /0 de 3/);
  vm.runInContext('rascunhoAtual("tt2543164").tags = 7; render()', ctx);
  assert.match(appEl.innerHTML, /3 de 3/);
  assert.match(appEl.innerHTML, /data-bit="3" aria-pressed="false" disabled/);

  // Quando TV entra em PIN restrito, PWA oculta abas/resenha e mostra guarda de PIN
  vm.runInContext(`
    tratarMensagemWs({ t: "estado", status: "restrito", tela: "pin", geracao: 2 });
  `, ctx);
  assert.match(appEl.innerHTML, /Tela de PIN/);
  assert.doesNotMatch(appEl.innerHTML, /A Chegada/);
});

function montarZipTeste(entradas) {
  const locais = [];
  const centrais = [];
  let offset = 0;
  for (const e of entradas) {
    const nomeBuf = Buffer.from(e.nome, "utf8");
    const comp = e.metodo === 8 ? deflateRawSync(e.dados) : e.dados;

    const loc = Buffer.alloc(30 + nomeBuf.length);
    loc.writeUInt32LE(0x04034b50, 0);
    loc.writeUInt16LE(20, 4);
    loc.writeUInt16LE(e.metodo, 8);
    loc.writeUInt32LE(comp.length, 18);
    loc.writeUInt32LE(e.dados.length, 22);
    loc.writeUInt16LE(nomeBuf.length, 26);
    nomeBuf.copy(loc, 30);
    locais.push(loc, comp);

    const cen = Buffer.alloc(46 + nomeBuf.length);
    cen.writeUInt32LE(0x02014b50, 0);
    cen.writeUInt16LE(20, 4);
    cen.writeUInt16LE(20, 6);
    cen.writeUInt16LE(e.metodo, 10);
    cen.writeUInt32LE(comp.length, 20);
    cen.writeUInt32LE(e.dados.length, 24);
    cen.writeUInt16LE(nomeBuf.length, 28);
    cen.writeUInt32LE(offset, 42);
    nomeBuf.copy(cen, 46);
    centrais.push(cen);

    offset += loc.length + comp.length;
  }
  const cd = Buffer.concat(centrais);
  const eocd = Buffer.alloc(22);
  eocd.writeUInt32LE(0x06054b50, 0);
  eocd.writeUInt16LE(entradas.length, 8);
  eocd.writeUInt16LE(entradas.length, 10);
  eocd.writeUInt32LE(cd.length, 12);
  eocd.writeUInt32LE(offset, 16);
  return new Uint8Array(Buffer.concat([...locais, cd, eocd]));
}

test("Companion: o relogio da TV nao sobrescreve o arraste e volta ao soltar", async () => {
  const url = new URL("https://juntos.test/c");
  const html = await respostaCompanion(new Request(url), url).text();
  const ctx = contextoCompanion(html.match(/<script nonce="[0-9a-f]{32}">([\s\S]*?)<\/script>/)[1]);
  const elementos = {};
  ctx.document.getElementById = id => elementos[id] ||= ctx.document.createElement();
  vm.runInContext(`
    st.cred = { tvId: "t", celId: "c" };
    st.snap = { status: "ativo", tela: "player", estado: { tocando: 1, pos: 60, dur: 600 } };
    st.posBaseEm = Date.now();
    nPega = { tipo: "scrub", pos: 300 };
    nPinta();
  `, ctx);
  assert.equal(elementos.progCur.textContent, "5:00");
  const tic = () => ctx.intervalos.filter(i => i.ms === 1000).forEach(i => i.fn());
  tic();
  assert.equal(elementos.progCur.textContent, "5:00");
  assert.equal(elementos.progBar.style.width, "50%");
  vm.runInContext("nSolta()", ctx);
  tic();
  assert.match(elementos.progCur.textContent, /^1:0/);
  assert.equal(elementos.nBalao.textContent, elementos.progCur.textContent);
});

test("/c e /c/novo abrem o mesmo visual e preservam os enderecos dos apps instalados", async () => {
  const pede = (rota) => { const u = new URL("https://juntos.test" + rota); return respostaCompanion(new Request(u), u, {}); };
  for (const base of ["/c", "/c/novo"]) {
    const html = await pede(base + "/483-921").text();
    assert.match(html, /const CODIGO_URL = "483921"/);
    assert.match(html, /id="fone"/);
    assert.ok(html.includes(`href="${base}/manifest.webmanifest"`));
    assert.ok(html.includes(`const ENDERECO = "${base}"`));
    assert.equal((await pede(base + "/manifest.webmanifest").json()).start_url, base);
  }
  const novo = await pede("/c/483921").text();
  for (const f of ["inter", "ph", "phf"]) assert.equal(Buffer.from(await pede("/c/f/" + f + ".woff2").arrayBuffer()).toString("latin1", 0, 4), "wOF2");

  const ctx = contextoCompanion(novo.match(/<script nonce="[0-9a-f]{32}">([\s\S]*?)<\/script>/)[1]);
  const app = ctx.document.createElement();
  ctx.document.getElementById = (id) => (id === "app" ? app : null);
  ctx.enviados = [];
  const tela = (estado, extra = {}, js = "") => {
    ctx.snap = { t: "estado", status: "ativo", tvOnline: 1, geracao: 1, perfil: 1, perfilNome: "Ana", nomeTv: "TV", tela: estado.tela, estado, ...extra };
    vm.runInContext(`st.cred ||= { tvId: "t", celId: "c", celSegredo: "s", nomeTv: "TV" }; st.wsStatus = "online"; st.codigoUrl = ""; st.snap = snap; enviarWs = (m) => (enviados.push(m), true); ${js}; render();`, ctx);
    return app.innerHTML;
  };
  assert.match(app.innerHTML || tela({ tela: "home" }), /data-n="aba"/);
  const player = tela({ tela: "player", titulo: "<b>Duna", imdb: "tt1160419", tocando: 1, pos: 60, dur: 9000, legendas: ["Português"], audios: ["Inglês"] });
  assert.match(player, /id="nScrub"/);
  assert.doesNotMatch(player, /<b>Duna/);
  assert.match(tela({ tela: "home" }), /tt1160419|&lt;b&gt;Duna/);            // continuar de onde parou
  assert.doesNotMatch(tela({ tela: "home" }, { perfil: 2 }), /Duna/);       // outro perfil nao ve
  assert.match(tela({ tela: "busca", recentes: ["Severance"] }), /id="query"/);   // acompanha a TV
  const pin = tela({ tela: "pin" }, { status: "restrito" });
  assert.match(pin, /id="v-pin"/);
  assert.doesNotMatch(pin, /Duna|id="query"/);
  tela({ tela: "home" }, {}, 'nIr("agora")');
  vm.runInContext('nIr("buscar")', ctx);
  assert.equal(ctx.enviados.at(-1).op, "abrir_busca");
  tela({ tela: "player", titulo: "Duna", dur: 9000 }, {}, 'enviados.length = 0; nIr("buscar")');
  assert.equal(ctx.enviados.length, 0);                                     // nao fecha o video sozinho
  for (const lingua of Object.values(vm.runInContext("N_TEXTOS", ctx))) assert.deepEqual(Object.keys(lingua), Object.keys(vm.runInContext("N_TEXTOS.pt", ctx)));
});

test("Companion: mudar de perfil cancela o gesto e descarta os dados da TV anterior", () => {
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1]);
  const app = ctx.document.createElement();
  ctx.document.getElementById = id => id === "app" ? app : null;
  vm.runInContext(`
    st.cred = { tvId: "t", celId: "c" };
    st.snap = { status: "ativo", perfil: 1, geracao: 1, estado: { tela: "home", chave: "a", campoId: 5 } };
    Object.assign(nF.campo, { id: 5, texto: "privado", ver: "1" });
    nF.fonte.senha = nF.aio.uuid = "privado";
    nR.l = [["privado"]]; nC.l = [{id: "ch1", nome: "privado"}]; nC.edita = "ch1";
    nPag = "canais"; nFolha = "canal"; nPega = {tipo: "canal"};
    tratarMensagemWs({ t: "estado", status: "restrito", tela: "pin", geracao: 2 });
  `, ctx);
  assert.match(app.innerHTML, /id="v-pin"/);
  assert.doesNotMatch(app.innerHTML, /privado|folha-canal/);
  assert.equal(vm.runInContext('!!(nF.campo.texto || nF.campo.ver || nF.fonte.senha || nF.aio.uuid || nC.l || nR.l || nPega || nPag || nFolha)', ctx), false);
});

test("Companion: trocar o perfil descarta o diário e para a importação entre lotes", async () => {
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1]);
  const resultado = await vm.runInContext(`(async () => {
    st.cred = { tvId: 't', celId: 'c' };
    st.snap = { status: 'ativo', perfil: 1, geracao: 1, estado: { tela: 'home' } };
    st.salaUrl = '/j/privado';
    rascunhoAtual('tt123').texto = 'privado';
    st.lb.pendentes = Array(401).fill({ texto: 'privado' });
    st.lb.ligarCofre = true;
    st.lb.linkUrl = 'privado';
    const perfis = [];
    postApi = async (rota, req) => {
      if (rota.endsWith('/importar')) perfis.push(req.perfil);
      return { ok: true, dados: { resenha: { texto: 'antigo' }, linkLb: 'antigo', totalTitulos: 401 } };
    };
    const pedidos = [confirmarImportacaoLb(), carregarResenhaServidor('tt123'), carregarResumoDiario()];
    tratarMensagemWs({ t: 'estado', status: 'ativo', perfil: 2, geracao: 2, estado: { tela: 'home' } });
    await Promise.all(pedidos);
    return [perfis.join(','), st.salaUrl, st.lb.totalTitulos, st.lb.linkUrl, st.lb.pendentes, rascunhoAtual('tt123').texto];
  })()`, ctx);
  assert.deepEqual([...resultado], ['1', '', 0, '', null, '']);
});

test("TvLogica: reiniciar a TV descarta o campo antigo e sincroniza a geracao sem revalidar comandos velhos", () => {
  const { l, tvCx } = criarTv();
  const cel = l.conectar({ tipo: "cel", tvId: TV_ID, conta: "nuvio:acc1", celId: "c1", escopo: "casa", pendente: 0 }).cx;
  l.mensagem(tvCx, { t: "estado", geracao: 7, tela: "home", chave: "A".repeat(43) + "=", campoId: 5, campoTitulo: "Senha" });
  l.desconectar(tvCx);
  const nova = l.conectar({ tipo: "tv", tvId: TV_ID, conta: "nuvio:acc1", geracao: 1, perfil: 1 });
  const atual = enviosPara(nova, "cel:c1", "estado")[0];
  assert.equal(atual.estado.campoId, 0);
  assert.equal(atual.estado.chave, "");
  assert.ok(atual.geracao > 7);
  assert.equal(enviosPara(nova, "tv", "presenca")[0].geracao, 1);
  const cmd = geracao => l.mensagem(cel, { t: "cmd", op: "play", geracao });
  assert.equal(enviosPara(cmd(7), "cel:c1", "recusado")[0].motivo, "geracao");
  assert.equal(enviosPara(cmd(atual.geracao), "tv", "cmd")[0].geracao, 1);
  l.mensagem(nova.cx, { t: "estado", geracao: 2, perfil: 2, tela: "busca" });
  assert.equal(enviosPara(cmd(atual.geracao), "tv", "cmd").length, 0);
  assert.equal(enviosPara(cmd(l.serializar().geracao), "tv", "cmd")[0].geracao, 2);
  assert.equal(l.presencaTv().geracao, 2);
});

test("Companion: ao fechar o campo, a senha e o estado de exibicao sao descartados", () => {
  const ctx = contextoCompanion(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1]);
  vm.runInContext(`
    st.cred = { tvId: "t", celId: "c" };
    st.snap = { status: "ativo", perfil: 1, geracao: 1, estado: { tela: "home", chave: "a", campoId: 5 } };
    Object.assign(nF.campo, { id: 5, texto: "privado", ver: "1" });
    nOcupado = "campo";
    tratarMensagemWs({ ...st.snap, t: "estado", estado: { tela: "home", chave: "a", campoId: 0 } });
  `, ctx);
  assert.equal(vm.runInContext('!!(nF.campo.texto || nF.campo.ver || nOcupado)', ctx), false);
});

test("Cofre: o servidor repassa o envelope sem ler, so para quem pode", () => {
  const { l, tvCx } = criarTv();
  const c = l.conectar({ tipo: "cel", tvId: TV_ID, conta: "nuvio:acc1", celId: "cel-a", nome: "iPhone", escopo: "perfil", perfilDono: 1, pendente: 0, geracao: 1, exp: 9_999_999_999 });
  assert.ok(c.ok);
  const k = "A".repeat(43) + "=", n = "B".repeat(32), cifra = "C".repeat(40);
  l.mensagem(tvCx, { t: "estado", tela: "home", chave: k, campoId: 7, campoTitulo: "Senha", campoSenha: 1, campoMax: 48, valor: "segredo" });
  const e = l.snapshotPara(l.s.celulares["cel-a"]).estado;
  assert.deepEqual([e.chave, e.campoId, e.campoTitulo, e.campoSenha, e.campoMax], [k, 7, "Senha", 1, 48]);
  assert.doesNotMatch(JSON.stringify(l.serializar()), /segredo/);
  const manda = (x = {}) => l.mensagem(c.cx, { t: "cofre", geracao: l.s.geracao, k, n, c: cifra, ...x });
  const ida = enviosPara(manda({ op: "lixo" }), "tv", "cofre");
  assert.deepEqual(ida, [{ t: "cofre", geracao: l.s.geracao, celId: "cel-a", celNome: "iPhone", k, n, c: cifra }]);
  assert.doesNotMatch(JSON.stringify(l.serializar()), /CCCC/);
  assert.equal(enviosPara(manda({ k: "curta" }), "tv").length, 0);
  assert.equal(enviosPara(manda({ geracao: 0 }), "cel:cel-a", "recusado")[0].motivo, "geracao");
  assert.equal(enviosPara(l.mensagem(tvCx, { t: "cofre", celId: "cel-a", k, n, c: cifra }), "cel:cel-a", "cofre").length, 1);
  assert.equal(l.mensagem(tvCx, { t: "cofre", celId: "__proto__", k, n, c: cifra }).envios.length, 0);
  for (let i = 0; i < 6; i++) manda();
  assert.equal(enviosPara(manda(), "cel:cel-a", "recusado")[0].motivo, "rapido");
  l.mensagem(tvCx, { t: "estado", tela: "home", campoId: 0 });
  assert.equal(l.s.estado.campoTitulo, "");
  l.mensagem(tvCx, { t: "estado", tela: "pin", pinAtivo: 1 });
  assert.equal(enviosPara(manda({ geracao: l.s.geracao }), "tv").length, 0);
  assert.equal(enviosPara(l.mensagem(tvCx, { t: "cofre", celId: "cel-a", k, n, c: cifra }), "cel:cel-a", "cofre").length, 0);
});

function contextoUiTvs({ conta = true, retomar = false } = {}) {
  const a = { tvId: "a".repeat(32), celId: "b".repeat(32), celSegredo: "segredo-a", nomeTv: "Sala", nomeCel: "Pixel", perfilNome: "Henrique" };
  const b = { tvId: "c".repeat(32), celId: "d".repeat(32), celSegredo: "segredo-b", nomeTv: "Quarto", nomeCel: "Pixel", perfilNome: "Ana" };
  const alvo = { tvId: "e".repeat(32), celId: "f".repeat(32), celSegredo: "segredo-c", nomeTv: "TV do escritório", nomeCel: "Pixel", perfilNome: "Henrique" };
  const v2 = { v: 2, ativo: a.tvId, ativoEm: 1, vinculos: { [a.tvId]: a, [b.tvId]: b },
    versoes: { [a.tvId]: 1, [b.tvId]: 1 }, removidos: {}, espelho: a };
  const local = new Map([["nuvio_companion_v1", JSON.stringify(a)], ["nuvio_companion_v2", JSON.stringify(v2)]]);
  const ctx = contextoComStorage(local, new Map());
  const app = ctx.document.createElement();
  ctx.document.getElementById = (id) => id === "app" ? app : null;
  const rodar = (s) => vm.runInContext(s, ctx);
  if (!retomar) rodar("retomarTv = () => {}");
  rodar("conectarWs = () => {}; agendarPollPendente = () => {}; detectarPush = () => {}");
  rodar(`st.snap = { status: "ativo", tvOnline: 1, geracao: 1, perfil: 1, perfilNome: "Henrique", nomeTv: "Sala", tela: "home", estado: { tela: "home" } };
    st.wsStatus = "online"; st.vapidPublica = "v"; st.pushEstado = "ok";
    st.recursos = ${JSON.stringify(conta ? ["tvs_conta_v1"] : [])};
    st.tab = "controle"; nSub = "tv"; nFolha = ""; nPag = "";
    nTvsUi.conta = { chave: st.cred.tvId + "|" + st.cred.celId, carregando: false, erro: "", sub: "", em: Date.now(),
      lista: [
        { tvId: "${a.tvId}", nomeTv: "Sala", perfilNome: "Henrique", podeVincular: 0, pareamentoAberto: 0 },
        { tvId: "${b.tvId}", nomeTv: "Quarto", perfilNome: "Ana", podeVincular: 0, pareamentoAberto: 0 },
        { tvId: "${alvo.tvId}", nomeTv: "TV do escritório", perfilNome: "Henrique", podeVincular: 1, pareamentoAberto: 1 }
      ] };
    render();`);
  return { ctx, app, rodar, a, b, alvo };
}

const textoVisivel = (html) => html.replace(/<[^>]*>/g, " ").replace(/\s+/g, " ");

test("Companion UI multi-TV: mostra TVs salvas, conta e acoes sem expor IDs", () => {
  const { app, rodar, a, b, alvo } = contextoUiTvs();
  const texto = textoVisivel(app.innerHTML);
  assert.match(texto, /Minhas TVs/);
  assert.match(texto, /Sala/);
  assert.match(texto, /Quarto/);
  assert.match(texto, /Controlando agora · Perfil Henrique/);
  assert.match(texto, /Salva neste celular · Perfil Ana/);
  assert.match(texto, /TV do escritório/);
  assert.match(texto, /Pronta para conectar · Perfil Henrique/);
  assert.match(texto, /1 disponível/);
  assert.match(texto, /Menu · Sala/);
  assert.ok(texto.indexOf("Sala") < texto.indexOf("Quarto"), "a TV ativa vem primeiro");
  assert.doesNotMatch(texto, new RegExp(a.tvId));
  assert.doesNotMatch(texto, new RegExp(b.tvId));
  assert.match(app.innerHTML, new RegExp('data-n="usarTv" data-v="' + b.tvId + '"'));
  assert.match(app.innerHTML, new RegExp('data-n="vincularTv" data-v="' + alvo.tvId + '"'));
  assert.equal(rodar("nTvsContaHtml(false).includes('Na sua conta')"), true);
  assert.match(app.innerHTML, /<h2/);
  assert.match(app.innerHTML, /data-n="recarregarTvs"/);
  assert.match(app.innerHTML, new RegExp('data-n="removerTv" data-v="' + b.tvId + '"'));
  assert.doesNotMatch(textoVisivel(app.innerHTML), /Conectada/);
});

test("Companion UI: cabecalho traz a marca, Nuvio Companion e o nome do perfil", () => {
  const { app, rodar, a } = contextoUiTvs();
  const topo = app.innerHTML.match(/<header id="topo"[\s\S]*?<\/header>/)[0];
  assert.match(topo, /id="nMarcaApp"/);
  assert.match(topo, /<svg/);
  assert.match(topo, />Nuvio</);
  assert.match(topo, />Companion</);
  assert.match(topo, /id="nNome"[^>]*>Henrique</);
  assert.match(topo, /aria-label="Diário, Henrique"/);
  assert.doesNotMatch(topo, /id="ilha"|id="estado"/);
  assert.ok(topo.indexOf('id="nMarcaApp"') < topo.indexOf('id="eu"'), "marca fica a esquerda e avatar com nome a direita");
  assert.doesNotMatch(topo, new RegExp(a.tvId));
  assert.equal(rodar('st.snap.perfilNome = ""; st.cred.perfilNome = "Henrique Cred"; render(); /id="nNome"[^>]*>Henrique Cred</.test(document.getElementById("app").innerHTML)'), true);
  rodar('st.cred.perfilNome = ""; render();');
  assert.match(app.innerHTML, /id="nNome"[^>]*>Pixel</);
  rodar('st.snap.perfilNome = "Crianca"; st.snap.status = "restrito"; st.snap.tela = "infantil"; st.snap.estado = { tela: "infantil" }; render();');
  assert.match(app.innerHTML, /id="nNome"[^>]*>Pixel</);
  assert.doesNotMatch(app.innerHTML, /id="nNome"[^>]*>Crianca</);
});

test("Companion UI: estado da conexao fica no cartao da TV ativa, fora do cabecalho", () => {
  const { app, rodar } = contextoUiTvs();
  assert.match(app.innerHTML, /id="nTvStatusAtual"[^>]*>Conectado · Controlando agora · Perfil Henrique</);
  assert.match(app.innerHTML, /id="nTvStatusTag"[^>]*>Ativa</);
  rodar('st.wsStatus = "offline"; render();');
  assert.match(app.innerHTML, /id="nTvStatusAtual"[^>]*>Sem conexão/);
  assert.doesNotMatch(app.innerHTML, /id="nTvStatusAtual"[^>]*>[^<]*Controlando agora/);
  rodar('st.wsStatus = "online"; st.snap.tvOnline = 0; render();');
  assert.match(app.innerHTML, /id="nTvStatusAtual"[^>]*>TV desconectada/);
  rodar('st.snap = { status: "restrito", tvOnline: 1, estado: { tela: "pin" } }; st.wsStatus = "online"; render();');
  assert.match(app.innerHTML, /id="nTvStatusAtual"[^>]*>Controle pausado/);
});

test("Companion UI multi-TV: vincular direto da aba abre a folha e voltar retorna para a aba", () => {
  const { app, rodar, alvo } = contextoUiTvs();
  rodar(`nPrepararVincularTv("${alvo.tvId}", true)`);
  assert.equal(rodar("nFolha"), "tvs-add");
  assert.equal(rodar("nTvsUi.origem"), "aba");
  assert.match(app.innerHTML, /id="nTvCod"/);
  rodar("nTvsUi.mostrarCodigo = false; nFuncao('voltarAdicionar')");
  assert.equal(rodar("nFolha"), "");
  assert.equal(rodar("nTvsUi.alvo"), null);
});

test("Companion UI multi-TV: TV ativa nao afirma controle enquanto reconecta", () => {
  const { app, rodar } = contextoUiTvs();
  rodar('st.wsStatus = "idle"; st.snap = null; render();');
  assert.equal(rodar("statusCabecalho().txt"), rodar("T.statusReconectando"));
  assert.match(textoVisivel(app.innerHTML), /Reconectando/);
  assert.doesNotMatch(textoVisivel(app.innerHTML), /Controlando agora/);
});

test("Companion UI multi-TV: remover a unica TV explica que nenhum vinculo fica salvo", () => {
  const { app, rodar, a, b } = contextoUiTvs();
  rodar(`removerVinculoLocal("${b.tvId}")`);
  rodar(`nAbrirRemoverTv("${a.tvId}")`);
  const texto = textoVisivel(app.innerHTML);
  assert.match(texto, /única TV salva/);
  assert.match(texto, /Nenhum vínculo fica salvo/);
  assert.doesNotMatch(texto, /As outras TVs continuam salvas/);
});

test("Companion UI multi-TV: TV removida em outra aba fecha a confirmacao sem mirar a ativa", () => {
  const { app, rodar, b } = contextoUiTvs();
  rodar(`nAbrirRemoverTv("${b.tvId}")`);
  rodar(`removerVinculoLocal("${b.tvId}"); render();`);
  assert.equal(rodar("nFolha"), "");
  assert.doesNotMatch(app.innerHTML, /id="folha-sair"/);
});

test("Companion UI multi-TV: sem recurso de conta a area some e QR continua disponivel", () => {
  const { app, rodar } = contextoUiTvs({ conta: false });
  assert.doesNotMatch(textoVisivel(app.innerHTML), /Na sua conta/);
  assert.equal(rodar("nTvsContaHtml(true)"), "");
  rodar("nAbrirAdicionarTv()");
  assert.match(app.innerHTML, /id="folha-tvs-add"/);
  assert.match(app.innerHTML, /data-n="qr"/);
  assert.match(app.innerHTML, /data-n="qrManual"/);
  assert.match(textoVisivel(app.innerHTML), /A TV de destino precisa aprovar/);
});

test("Companion UI multi-TV: vincula pela conta sem revogar e volta para a aba TV", async () => {
  const { ctx, app, rodar, alvo } = contextoUiTvs();
  const rotas = [];
  ctx.postApi = async (rota) => {
    rotas.push(rota);
    if (rota === "/v1/companion/celular/tvs") {
      return { ok: true, status: 200, dados: { tvs: [
        { tvId: alvo.tvId, nomeTv: alvo.nomeTv, perfilNome: "Henrique", podeVincular: 1, pareamentoAberto: 1 },
      ] } };
    }
    if (rota === "/v1/companion/celular/tvs/vincular") {
      return { ok: true, status: 200, dados: { tvId: alvo.tvId, celId: "1".repeat(32), celSegredo: "segredo-novo",
        nomeTv: alvo.nomeTv, perfilNome: "Henrique", perfilDono: 1, expira: 9999999999,
        estado: "ativo", ws: "", bilhete: "b", vapidPublica: "", recursos: [] } };
    }
    return { ok: true, status: 200, dados: {} };
  };
  rodar("nAbrirAdicionarTv()");
  await new Promise(setImmediate);
  assert.match(app.innerHTML, /id="folha-tvs-add"/);
  rodar(`nPrepararVincularTv("${alvo.tvId}", true)`);
  assert.match(app.innerHTML, /id="nTvCod"/);
  assert.match(app.innerHTML, /data-n="vincularTvCodigo"[^>]*disabled/);
  rodar('nTvsUi.codigo = "123456"');
  await rodar("nVincularTvCodigo()");
  assert.equal(rodar("st.cred.tvId"), alvo.tvId);
  assert.equal(rodar("nFolha"), "");
  assert.equal(rodar("nSub"), "tv");
  assert.equal(rodar("listarTvsLocais().length"), 3);
  assert.ok(rotas.includes("/v1/companion/celular/tvs/vincular"));
  assert.equal(rotas.includes("/v1/companion/celular/desconectar"), false, "vincular nao revoga as outras TVs");
});

test("Companion UI multi-TV: codigo recusado preserva a TV ativa e a lista da conta", async () => {
  const { ctx, app, rodar, a, alvo } = contextoUiTvs();
  ctx.postApi = async (rota) => {
    if (rota === "/v1/companion/celular/tvs") {
      return { ok: true, status: 200, dados: { tvs: [
        { tvId: alvo.tvId, nomeTv: alvo.nomeTv, perfilNome: "Henrique", podeVincular: 1, pareamentoAberto: 1 },
      ] } };
    }
    return { ok: false, status: 404, dados: null };
  };
  rodar("nAbrirAdicionarTv()");
  await new Promise(setImmediate);
  rodar(`nPrepararVincularTv("${alvo.tvId}", true); nTvsUi.codigo = "000000"`);
  await rodar("nVincularTvCodigo()");
  assert.equal(rodar("st.cred.tvId"), a.tvId);
  assert.equal(rodar("nTvsUi.alvo.tvId"), alvo.tvId);
  assert.equal(rodar("nTvsUi.erro"), rodar("N.codigoInvalido"));
  assert.equal(rodar("nFolha"), "tvs-add");
  assert.equal(rodar("nSub"), "tv");
  assert.equal(rodar("nTvsUi.conta.lista.length"), 1);
  assert.equal(rodar("nTvsUi.conta.lista[0].tvId"), alvo.tvId);
  assert.match(textoVisivel(app.innerHTML), /Código não encontrado ou vencido/);
  assert.equal(rodar("listarTvsLocais().length"), 2);
});

test("Companion UI multi-TV: cancelar vinculacao volta para a TV anterior e ignora a resposta", async () => {
  const { ctx, app, rodar, a, alvo } = contextoUiTvs();
  let responder;
  ctx.postApi = async (rota) => {
    if (rota === "/v1/companion/celular/tvs/vincular") return new Promise((ok) => { responder = ok; });
    return { ok: true, status: 200, dados: { tvs: [] } };
  };
  rodar(`nPrepararVincularTv("${alvo.tvId}", true); nTvsUi.codigo = "123456"`);
  const pedido = rodar("nVincularTvCodigo()");
  assert.equal(rodar("nTvsUi.ocupado"), "vincular");
  assert.match(app.innerHTML, /data-n="cancelarVincular"/);
  rodar("nCancelarVincularTv()");
  assert.equal(rodar("st.cred.tvId"), a.tvId);
  assert.equal(rodar("nTvsUi.ocupado"), "");
  assert.equal(rodar("nFolha"), "");
  responder({ ok: false, status: 0, dados: null });
  await pedido;
  assert.equal(rodar("st.cred.tvId"), a.tvId);
  assert.equal(rodar("nTvsUi.alvo"), null);
});

test("Companion UI multi-TV: erro de rede na conta nao deixa carregamento preso", async () => {
  const { ctx, app, rodar } = contextoUiTvs();
  ctx.postApi = async () => { throw new Error("offline"); };
  rodar('nTvsUi.conta = { chave: "", lista: null, carregando: false, erro: "", sub: "", em: 0 }; nCarregaTvsConta(true)');
  await new Promise(setImmediate);
  assert.equal(rodar("nTvsUi.conta.carregando"), false);
  assert.equal(rodar("nTvsUi.conta.erro"), rodar("N.contaErro"));
  assert.match(textoVisivel(app.innerHTML), /Não foi possível carregar as TVs da conta/);
  assert.match(app.innerHTML, /data-n="recarregarTvs"/);
});

test("Companion UI multi-TV: limite de tentativas da conta usa a mensagem especifica", async () => {
  const { ctx, rodar } = contextoUiTvs();
  ctx.postApi = async () => ({ ok: false, status: 429, dados: null });
  rodar('nTvsUi.conta = { chave: "", lista: null, carregando: false, erro: "", sub: "", em: 0 }; nCarregaTvsConta(true)');
  await new Promise(setImmediate);
  assert.equal(rodar("nTvsUi.conta.erro"), rodar("T.muitasTentativas"));
});

test("Companion UI multi-TV: trocar de TV mantem a aba e descarta a conta anterior", () => {
  const { app, rodar, b } = contextoUiTvs();
  rodar(`nUsarTv("${b.tvId}")`);
  assert.equal(rodar("st.cred.tvId"), b.tvId);
  assert.equal(rodar("nSub"), "tv");
  assert.equal(rodar("st.tab"), "controle");
  assert.equal(rodar("nTvsUi.conta.lista"), null);
  assert.equal(rodar("nTvsUi.conta.chave"), "");
  assert.match(textoVisivel(app.innerHTML), /Quarto/);
});

test("Companion UI multi-TV: remove somente a TV escolhida", () => {
  const { ctx, app, rodar, a, b } = contextoUiTvs();
  ctx.postApi = async () => ({ ok: true, status: 200, dados: {} });
  rodar(`nAbrirRemoverTv("${b.tvId}")`);
  assert.match(textoVisivel(app.innerHTML), /Remover Quarto\?/);
  rodar("nConfirmarRemoverTv()");
  assert.equal(rodar("st.cred.tvId"), a.tvId);
  assert.deepEqual(Array.from(rodar("listarTvsLocais().map((x) => x.tvId)")), [a.tvId]);
  assert.match(textoVisivel(app.innerHTML), /Sala/);
});

test("Companion UI multi-TV: remover a ativa cai para a outra e permanece na aba TV", () => {
  const { ctx, rodar, a, b } = contextoUiTvs();
  ctx.postApi = async () => ({ ok: true, status: 200, dados: {} });
  rodar(`nAbrirRemoverTv("${a.tvId}")`);
  rodar("nConfirmarRemoverTv()");
  assert.equal(rodar("st.cred.tvId"), b.tvId);
  assert.equal(rodar("nSub"), "tv");
  assert.equal(rodar("st.tab"), "controle");
  assert.deepEqual(Array.from(rodar("listarTvsLocais().map((x) => x.tvId)")), [b.tvId]);
});

test("Companion UI multi-TV: fluxo antigo de troca de codigo usa a nova confirmacao", () => {
  const { rodar, a } = contextoUiTvs();
  const html = rodar('st.codigoUrl = "123456"; nTrocar().html');
  assert.match(html, new RegExp('data-n="removerTv" data-v="' + a.tvId + '"'));
  assert.doesNotMatch(html, /data-n="folha" data-v="sair"/);
});

// Sessao renovada pelo caminho real (retomarTv -> renovarSessao), sem rede.
const sessaoFalsa = { ok: true, status: 200, dados: { bilhete: "b", estado: "ativo", perfilDono: 1, expira: 9999999999,
  perfilNome: "Henrique", recursos: ["tvs_conta_v1"] } };
const primeiroEstado = (perfil = 1, status = "ativo") => "tratarMensagemWs(" + JSON.stringify({ t: "estado", status, tvOnline: 1,
  geracao: 7, perfil, perfilNome: "Henrique", tela: "home", estado: { tela: "home" } }) + ")";

function uiComSessao() {
  const ui = contextoUiTvs({ retomar: true });
  ui.ctx.postApi = async (rota) => rota === "/v1/companion/celular/sessao" ? sessaoFalsa
    : rota === "/v1/companion/celular/tvs/vincular" ? { ok: false, status: 404, dados: null }
    : { ok: true, status: 200, dados: { tvs: [] } };
  return ui;
}

async function confereCentralMantida(rodar, status = "ativo") {
  await new Promise(setImmediate);
  rodar('st.wsStatus = "online"');
  const antes = rodar("JSON.stringify([st.tab, nSub, nFolha, nTvsUi.erro])");
  rodar(primeiroEstado(1, status));
  assert.equal(rodar("JSON.stringify([st.tab, nSub, nFolha, nTvsUi.erro])"), antes, "o primeiro estado nao apaga a central");
  assert.equal(rodar("nSub"), "tv");
}

test("Companion UI multi-TV: primeiro estado apos trocar de TV mantem a central, e troca de perfil ainda limpa", async () => {
  const { rodar, b } = uiComSessao();
  rodar(`nUsarTv("${b.tvId}"); nAbrirAdicionarTv()`);
  await confereCentralMantida(rodar);
  assert.equal(rodar("nFolha"), "tvs-add");
  rodar('st.resenha.imdbAtivo = "tt1234567"');
  rodar(primeiroEstado(2));
  assert.equal(rodar("nFolha"), "", "perfil novo fecha a folha");
  assert.equal(rodar("nSub"), "agora");
  assert.equal(rodar("st.resenha.imdbAtivo"), "", "perfil novo apaga os dados do anterior");
});

test("Companion UI multi-TV: primeiro estado apos remover a TV ativa mantem a central", async () => {
  const { rodar, a } = uiComSessao();
  rodar(`nAbrirRemoverTv("${a.tvId}"); nConfirmarRemoverTv()`);
  await confereCentralMantida(rodar);
});

test("Companion UI multi-TV: TV de destino na escolha de perfil ou com perfil em uso mantem a central", async () => {
  for (const status of ["restrito", "pausado_perfil"]) {
    const { rodar, a, b } = uiComSessao();
    rodar(`nUsarTv("${b.tvId}"); nAbrirAdicionarTv()`);
    await confereCentralMantida(rodar, status);
    assert.equal(rodar("nFolha"), "tvs-add");
    rodar(`nFecha(); nAbrirRemoverTv("${b.tvId}"); nConfirmarRemoverTv()`);
    assert.equal(rodar("st.cred.tvId"), a.tvId);
    await confereCentralMantida(rodar, status);
  }
});

test("Companion UI multi-TV: diario aberto antes do primeiro estado nao passa para outro perfil nem para a tela restrita", async () => {
  for (const [perfil, status, fica] of [[1, "ativo", "tt7"], [2, "ativo", ""], [1, "restrito", ""], [1, "pausado_perfil", ""]]) {
    const { rodar, b } = uiComSessao();
    rodar(`nUsarTv("${b.tvId}")`);
    await new Promise(setImmediate);
    rodar('st.wsStatus = "online"; st.resenha.imdbAtivo = "tt7"');
    rodar(primeiroEstado(perfil, status));
    assert.equal(rodar("st.resenha.imdbAtivo"), fica, perfil + " " + status);
  }
});

test("Companion UI multi-TV: chamado escondido pela tela restrita nao prende a folha aberta", async () => {
  const { rodar } = uiComSessao();
  rodar('st.chamado = { motivo: "chamar_resenha" }; st.snap = { status: "restrito" }; nFolha = "sair"; nFecha()');
  assert.equal(rodar("nFolha"), "");
});

test("Companion UI multi-TV: primeiro estado apos cancelar ou falhar o vinculo mantem a central", async () => {
  for (const cancelar of [true, false]) {
    const { rodar, alvo } = uiComSessao();
    rodar(`nPrepararVincularTv("${alvo.tvId}", true); nTvsUi.codigo = "123456"`);
    const pedido = rodar("nVincularTvCodigo()");
    if (cancelar) rodar("nCancelarVincularTv()");
    await pedido;
    await confereCentralMantida(rodar);
    if (!cancelar) assert.equal(rodar("nTvsUi.erro"), rodar("N.codigoInvalido"));
  }
});

test("Companion UI multi-TV: puxar a folha para baixo pelo toque fecha, rolar para cima continua do navegador", () => {
  const ctx = contextoCompanion("");
  const ouvintes = {};
  ctx.document.addEventListener = (tipo, fn) => { (ouvintes[tipo] ||= []).push(fn); };
  vm.runInContext(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1], ctx);
  const folha = { scrollTop: 0, style: {}, setPointerCapture() {}, animate() {} };
  const alvo = { closest: (s) => s === ".folha" ? folha : null };
  const emite = (tipo, ev) => ouvintes[tipo].forEach((fn) => fn(ev));
  const arrasta = (y) => {
    let barrado = false;
    emite("touchmove", { cancelable: true, touches: [{ clientY: y }], preventDefault: () => { barrado = true; } });
    return barrado;
  };
  assert.equal(arrasta(300), false, "sem folha na mao o toque e' do navegador");
  vm.runInContext('nFolha = "qr"', ctx);
  emite("pointerdown", { pointerId: 1, button: 0, clientX: 10, clientY: 200, timeStamp: 0, target: alvo });
  assert.equal(arrasta(180), false, "para cima rola o conteudo");
  assert.equal(arrasta(320), true);
  emite("pointermove", { pointerId: 1, clientX: 10, clientY: 320 });
  emite("pointerup", { type: "pointerup", pointerId: 1, clientX: 10, clientY: 320, target: alvo });
  assert.equal(vm.runInContext("nFolha", ctx), "");
});

test("Companion UI multi-TV: no tema claro as seis caixas aparecem sobre a folha branca", () => {
  const css = paginaCompanion();
  assert.match(css, /\[data-tema=claro\] \.folha \.digs span\{background:#0B0C0E14\}/);
});

test("Companion UI multi-TV: resposta atrasada da tentativa cancelada nao solta a nova", async () => {
  const { ctx, rodar, a, alvo } = contextoUiTvs();
  const respostas = [];
  ctx.postApi = async () => new Promise((ok) => respostas.push(ok));
  const lista = rodar("JSON.stringify(nTvsUi.conta)");
  const tentar = () => {
    rodar(`nTvsUi.conta = ${lista}; st.recursos = ["tvs_conta_v1"]; nPrepararVincularTv("${alvo.tvId}", true); nTvsUi.codigo = "123456"`);
    return rodar("nVincularTvCodigo()");
  };
  const primeira = tentar();
  rodar("nCancelarVincularTv()");
  tentar();
  assert.equal(respostas.length, 2);
  respostas[0]({ ok: false, status: 0, dados: null });
  await primeira;
  assert.equal(rodar("nTvsUi.ocupado"), "vincular");
  assert.equal(rodar("nTvsUi.alvo.tvId"), alvo.tvId);
  rodar("nCancelarVincularTv()");
  assert.equal(rodar("st.cred.tvId"), a.tvId);
});

test("Companion UI multi-TV: revogacao remota so anuncia o controle depois de renovar a outra TV", async () => {
  const { ctx, rodar } = contextoUiTvs({ retomar: true });
  let responder;
  ctx.postApi = async () => new Promise((ok) => { responder = ok; });
  ctx.ditos = [];
  rodar("dizer = (t) => ditos.push(t); desconectarLocal(T.revogado)");
  assert.ok(ctx.ditos.some((t) => t.includes("Sala")), "avisa qual TV saiu");
  assert.ok(!ctx.ditos.some((t) => t.includes("Controle conectado")));
  responder(sessaoFalsa);
  await new Promise(setImmediate);
  assert.match(ctx.ditos.at(-1), /Sala.*Controle conectado · Quarto/);
});

test("Companion UI: a lente desliza nas duas orientações sem ativar as abas intermediárias", () => {
  for (const vertical of [false, true]) {
    const ctx = contextoCompanion(""), eventos = {}, run = js => vm.runInContext(js, ctx);
    ctx.document.addEventListener = (tipo, fn) => { (eventos[tipo] ||= []).push(fn); };
    vm.runInContext(paginaCompanion().match(/<script>([\s\S]*?)<\/script>/)[1], ctx);
    run('render = () => {}; nKVisual = 0; let trocas = []; nIr = a => { trocas.push(a); nSub = a; }');
    const classes = () => {
      const c = new Set();
      return { add: k => c.add(k), remove: k => c.delete(k), contains: k => c.has(k) };
    };
    const lente = { style:{removeProperty(k) { delete this[k]; }}, classList:classes() };
    const barra = { classList:classes(), querySelectorAll: () => botoes,
      getBoundingClientRect: () => ({left:0, top:0, right:vertical ? 52 : 350, bottom:vertical ? 230 : 62}) };
    const botoes = ["agora","buscar","juntos","diario","tv"].map((v,i) => ({
      classList:classes(), setPointerCapture(){}, dataset:{n:"aba",v},
      closest(s) { return s === "#abas" ? barra : ["#abas button[data-n=aba]","[data-n]"].includes(s) ? this : null; },
      getBoundingClientRect: () => ({left:vertical ? 4 : 70*i, top:vertical ? 46*i : 5, width:vertical ? 44 : 70, height:vertical ? 46 : 52})
    }));
    ctx.document.getElementById = k => k === "lente" ? lente : null;
    let tempo, inicio = 200;
    ctx.setTimeout = fn => { tempo = fn; return 1; };
    const emite = (type, i, extra = {}) => {
      const ev = {type, pointerId:1, target:botoes[0], button:0, timeStamp:inicio+=15, preventDefault(){},
        clientX:vertical ? 26 : i*70+35, clientY:vertical ? i*46+23 : 31, ...extra};
      for (const fn of eventos[type]) fn(ev);
    };
    emite("pointerdown",0);
    tempo();
    assert.ok(barra.classList.contains("deslizando"));
    emite("pointermove",1.25);
    assert.ok(botoes[1].classList.contains("previa"));
    assert.equal(lente.style.transform, vertical ? "translateY(125%)" : "translateX(125%)");
    emite("pointermove",3,{pointerId:2});
    assert.ok(botoes[1].classList.contains("previa"));
    assert.equal(run("trocas.length"), 0);
    emite("pointerup",4);
    emite("click",0,{detail:1});
    assert.equal(run("trocas.join()"), "tv");
    assert.equal(barra.classList.contains("deslizando"), false);
    emite("pointerdown",0); emite("pointermove",2); emite("pointercancel",2);
    emite("pointerdown",0); emite("pointermove",2); emite("pointerup",7);
    assert.equal(run("trocas.join()"), "tv");
    assert.equal(run("nPega"), null);
    emite("click",0,{detail:0});
    assert.equal(run("trocas.join()"), "tv,agora");
  }
});

test("Companion UI: Liquid Glass fica restrito ao menu de abas e ao menu lateral do Duo", () => {
  const pagina = paginaCompanion();
  assert.match(pagina, /#abas\{isolation:isolate;background:linear-gradient/);
  assert.match(pagina, /:is\(\[data-duo=fechado\],\[data-duo=aberto\]\) #abas\{[^}]*width:52px/);
  assert.match(pagina, /:is\(\[data-duo=fechado\],\[data-duo=aberto\]\) #abas button\{[^}]*font-size:0/);
  assert.match(pagina, /prefers-reduced-transparency:reduce\)\{\s*#abas\{background:var\(--barra\)/);
  assert.match(pagina, /\[data-duo=mesa\] #esq:has\(>\.padrao:empty\)\+#palco\{grid-column:1\/-1\}/);
  assert.doesNotMatch(pagina, /clamp\(40px,13dvh,48px\)/);
  assert.match(pagina, /aria-label="' \+ esc\(N\[a\[0\]\]\)/);
  assert.doesNotMatch(pagina, /N_VIDRO|nVidroPonto|nToque|folhaVidro/);
  assert.doesNotMatch(pagina, /:is\(#abas,\.folha/);
  assert.doesNotMatch(pagina, /\.folha\{[^}]*backdrop-filter/);
});

// Conta Nuvio. O login real nunca roda na bancada. Todos os retornos de
// autorizacao e os dois aparelhos pertencem a este teste.
const publicaTeste = "sb_publishable_" + "x".repeat(36);
const authTeste = "https://api.nuvio.tv";
const recTeste = "https://social.test";
function sessaoTeste(sub = "pessoa-a", tempo = 3600, seq = 1) {
  const payload = { sub, exp: Math.floor(Date.now() / 1000) + tempo, is_anonymous: false };
  return { access_token: "cab." + Buffer.from(JSON.stringify(payload)).toString("base64url") + ".t" + seq,
    refresh_token: "renovacao-teste-" + seq, user: { id: sub } };
}

async function bancadaConta(opcoes = {}) {
  const u = new URL("https://juntos.test/c" + (opcoes.busca || ""));
  const pagina = respostaCompanion(new Request(u), u, { REC_URL: recTeste, NUVIO_LOGIN_PUBLIC_KEY: publicaTeste });
  const html = await pagina.text();
  const ctx = contextoCompanion("");
  const local = opcoes.local || new Map(), banco = opcoes.banco || {}, pedidos = [], eventos = {}, cores = {};
  ctx.document.documentElement.style = {
    setProperty: (k, v) => { cores[k] = v; }, removeProperty: k => { delete cores[k]; },
  };
  const app = ctx.document.createElement();
  ctx.document.getElementById = id => id === "app" ? app : null;
  ctx.document.addEventListener = (tipo, fn) => { eventos[tipo] = fn; };
  ctx.localStorage = { getItem: k => local.get(k) ?? null, setItem: (k, v) => local.set(k, v), removeItem: k => local.delete(k) };
  Object.assign(ctx, { crypto, TextEncoder, atob, btoa, AbortController, banco });
  const codigo = "a".repeat(32), url = "https://nuvio.tv/tv-login?code=" + codigo;
  const sessao = opcoes.sessao || sessaoTeste();
  const tv = { tvId: TV_ID, nomeTv: "TV Sala", perfilNome: "Ana", podeVincular: 1, pareamentoAberto: 1 };
  const padrao = {
    "/auth/v1/signup": { access_token: "anonimo-temporario" },
    "/rest/v1/rpc/start_tv_login_session": [{ code: codigo, web_url: url, expires_in_seconds: 300, poll_interval_seconds: 3 }],
    "/rest/v1/rpc/poll_tv_login_session": [{ status: "approved" }],
    "/functions/v1/tv-logins-exchange": { session: sessao },
    "/rest/v1/rpc/sync_pull_profiles": [{ profile_index: 1, name: "Ana", is_primary: true, pin_hash: "nao-copiar" }],
    "/rest/v1/rpc/sync_pull_profile_settings_blob": [],
    "/rest/v1/rpc/sync_pull_profile_locks": [{ profile_id: 1, pin_enabled: false }],
    "/v1/companion/conta/tvs": { ok: 1, tvs: [tv] },
    "/v1/companion/conta/tvs/vincular": { ok: 1, tvId: TV_ID, nomeTv: "TV Sala", celId: "c".repeat(32), celSegredo: "somente-tv", estado: "pendente", bilhete: "bilhete-tv" },
    "/auth/v1/logout?scope=local": {},
  };
  ctx.fetch = async (destino, init) => {
    const u = new URL(destino), rota = u.pathname + u.search;
    const p = { origem: u.origin, rota, corpo: JSON.parse(init.body || "{}"), headers: init.headers, init };
    pedidos.push(p);
    const r = opcoes.responder ? await opcoes.responder(p, padrao) : undefined;
    if (r instanceof Response) return r;
    return Response.json(r ?? padrao[rota] ?? {}, { status: r !== undefined || padrao[rota] !== undefined ? 200 : 404 });
  };
  const run = js => vm.runInContext(js, ctx);
  const fonte = html.match(/<script[^>]*>([\s\S]*?)<\/script>/)[1];
  run(fonte.replace("(async function iniciar()", `
    nBancoConta = async function(valor) {
      if (valor !== undefined) banco.dado = valor && JSON.parse(JSON.stringify(valor));
      return banco.dado && JSON.parse(JSON.stringify(banco.dado));
    };
    conectarWs = () => {}; agendarPollPendente = () => {}; detectarPush = () => {};
    window.nuvioQr = () => "<svg></svg>";
    (async function iniciar()`));
  const drenar = () => new Promise(ok => setImmediate(ok));
  await drenar();
  return { run, ctx, app, local, banco, pedidos, eventos, codigo, url, sessao, tv, drenar, pagina, cores };
}

test("Conta Nuvio: remover da lista exige confirmação e distingue 13 TVs sem expor os IDs", async () => {
  const tvs = Array.from({length:13}, (_, i) => ({ tvId:(i+1).toString(16).padStart(32,"0"),
    nomeTv:"Nuvio TV", perfilNome:"Ana", atualizado:1740000000 - i*3600, podeVincular:1 }));
  let falha = true;
  const {run, app, pedidos, drenar} = await bancadaConta({ responder(p) {
    if (p.rota === "/v1/companion/conta/tvs") return {ok:1,tvs};
    if (p.rota.endsWith("/tvs/remover")) return falha ? Response.json({}, {status:503}) : {ok:1};
  } });
  await run("nEntrarConta()"); await run("nConsultarLogin(nLogin)"); await drenar();
  const alvo = tvs[6];
  assert.match(textoVisivel(app.innerHTML), /13 disponíveis/);
  assert.match(textoVisivel(app.innerHTML), /Nuvio TV 7/);
  assert.doesNotMatch(textoVisivel(app.innerHTML), new RegExp(alvo.tvId));
  const abrir = () => run('nAbrirRemoverTvConta("' + alvo.tvId + '")');
  abrir();
  assert.match(app.innerHTML, /Última atualização/);
  assert.match(app.innerHTML, /Remover da lista da conta/);
  run("nFecha()");
  assert.equal(pedidos.some(p => p.rota.endsWith("/remover")), false);
  abrir();
  await run("nConfirmarRemoverTvConta()");
  assert.match(app.innerHTML, /Não foi possível remover/);
  assert.equal(run("nTvsUi.conta.lista.length"), 13);
  falha = false;
  await run("Promise.all([nConfirmarRemoverTvConta(),nConfirmarRemoverTvConta()])");
  const enviados = pedidos.filter(p => p.rota.endsWith("/remover"));
  assert.equal(enviados.length, 2);
  assert.deepEqual(enviados[1].corpo, {tvId: alvo.tvId, atualizado:alvo.atualizado});
  assert.equal(enviados[1].headers["x-nuvio-auth"], "nuvio");
  assert.equal(run("nTvsUi.conta.lista.length"), 12);
  assert.match(textoVisivel(app.innerHTML), /12 disponíveis/);
  assert.doesNotMatch(app.innerHTML, new RegExp(alvo.tvId));
  run("nAbrirRemoverTvConta(nTvsUi.conta.lista[0].tvId); nDefinirConta(null)");
  await run("nConfirmarRemoverTvConta()");
  assert.equal(pedidos.filter(p => p.rota.endsWith("/remover")).length, 2);
});

test("Conta Nuvio: inicia na pagina oficial, conecta antes da primeira TV, sincroniza e pede aprovacao", async () => {
  const { run, app, pedidos, banco, local, url, codigo, sessao, drenar } = await bancadaConta();
  assert.match(textoVisivel(app.innerHTML), /Entrar com Nuvio/);
  assert.equal(pedidos.length, 0);
  await run("nEntrarConta()");
  assert.ok(app.innerHTML.includes('href="' + url + '"'));
  assert.match(app.innerHTML, /rel="noopener noreferrer"/);
  assert.doesNotMatch(app.innerHTML, /anonimo-temporario|type="password"/);
  const inicio = pedidos[1].corpo;
  assert.equal(inicio.p_redirect_base_url, "https://nuvio.tv/tv-login");
  assert.match(inicio.p_device_nonce, /^[0-9a-f-]{36}$/);
  assert.equal(run("nLogin.intervalo"), 3000);
  await run("nConsultarLogin(nLogin)");
  await drenar();
  assert.deepEqual(pedidos[2].corpo, { p_device_nonce: inicio.p_device_nonce, p_code: codigo });
  assert.deepEqual(pedidos[3].corpo, { code: codigo, device_nonce: inicio.p_device_nonce });
  assert.ok(pedidos.some(p => p.rota === "/rest/v1/rpc/sync_pull_profiles"));
  assert.match(textoVisivel(app.innerHTML), /TV Sala/);
  assert.doesNotMatch(app.innerHTML, /renovacao-teste|cab\.|nao-copiar|anonimo-temporario/);
  assert.equal(run("st.cred"), null);
  assert.ok(banco.dado);
  assert.doesNotMatch(JSON.stringify(banco), /nao-copiar|anonimo-temporario|tv-login/);
  run('nPrepararVincularTv("' + TV_ID + '", true); nTvsUi.codigo = "123456"');
  await run("nVincularTvCodigo()");
  const vinc = pedidos.find(p => p.rota.endsWith("/vincular"));
  assert.equal(vinc.corpo.alvoTvId, TV_ID);
  assert.equal(vinc.corpo.codigo, "123456");
  assert.equal(run("st.snap.status"), "pendente");
  for (const p of pedidos) {
    assert.equal(p.init.redirect, "error");
    assert.equal(p.init.cache, "no-store");
    if (p.origem === recTeste) {
      assert.equal(p.headers.authorization, "Bearer " + sessao.access_token);
      assert.equal(p.headers["x-nuvio-auth"], "nuvio");
      assert.equal(p.headers.apikey, undefined);
      assert.doesNotMatch(JSON.stringify(p.corpo), /celSegredo|celId|refresh_token|access_token|anonimo/);
    } else {
      assert.equal(p.origem, authTeste);
      assert.equal(p.headers.apikey, publicaTeste);
    }
  }
  assert.doesNotMatch(JSON.stringify([...local]), /renovacao-teste|cab\.|anonimo-temporario/);
  assert.doesNotMatch(swCompanion(), /refresh_token|tv-logins-exchange|renovacao-teste/);
});

test("Conta Nuvio: rejeita link adulterado, expiracao e aprovacao depois de cancelar", async () => {
  for (const web_url of ["https://outro.test/tv-login?code=" + "a".repeat(32),
    "https://nuvio.tv/tv-login?code=" + "b".repeat(32), "https://nuvio.tv/tv-login?code=" + "a".repeat(32) + "&x=1"]) {
    const { run, app, banco } = await bancadaConta({ responder: p => {
      if (p.rota.endsWith("start_tv_login_session")) return { code: "a".repeat(32), web_url };
    }});
    await run("nEntrarConta()");
    assert.doesNotMatch(app.innerHTML, /href=.*tv-login/);
    assert.match(app.innerHTML, /role="alert"/);
    assert.ok(!banco.dado);
  }
  let concluir;
  const { run, pedidos, banco, drenar } = await bancadaConta({ responder: p => {
    if (p.rota.endsWith("tv-logins-exchange")) return new Promise(ok => { concluir = ok; });
  }});
  await run("nEntrarConta();");
  run("nLogin.expira = Date.now() - 1");
  await run("nConsultarLogin(nLogin)");
  assert.equal(pedidos.length, 2);
  await run("nEntrarConta()");
  const troca = run("nConsultarLogin(nLogin)");
  await drenar();
  run("nFecha()");
  concluir(sessaoTeste());
  await troca;
  assert.equal(run("nConta"), null);
  assert.ok(!banco.dado);
});

async function aprovarConta(b) {
  await b.run("nEntrarConta()");
  await b.run("nConsultarLogin(nLogin)");
  await b.drenar();
}

test("Conta Nuvio: a chave de cliente e opcional e a API local nao recebe a sessao", async () => {
  const u = new URL("https://juntos.test/c");
  const falsa = p => "cab." + Buffer.from(JSON.stringify(p)).toString("base64url") + ".assinatura";
  for (const valor of ["", "sb_secret_" + "x".repeat(25), falsa({ role: "service_role" }),
    falsa({ role: "authenticated", sub: "abc" }), falsa({ role: "anon", sub: "abc" }), '"><script>alert(1)</script>']) {
    const r = respostaCompanion(new Request(u), u, { NUVIO_LOGIN_PUBLIC_KEY: valor });
    assert.match(await r.text(), /const NUVIO_PUBLICA = "";/);
    assert.ok(!r.headers.get("content-security-policy").includes(authTeste));
  }
  const anon = falsa({ role: "anon" });
  const configurada = respostaCompanion(new Request(u), u, { NUVIO_LOGIN_PUBLIC_KEY: anon });
  assert.ok(configurada.headers.get("content-security-policy").includes(authTeste));
  assert.ok((await configurada.text()).includes(anon));
  const { banco } = await (async () => { const b = await bancadaConta(); await aprovarConta(b); return b; })();
  const local = await bancadaConta({ banco, busca: "?api=http://127.0.0.1:8788" });
  await local.run("nEntrarConta()");
  assert.equal(local.run("nConta"), null);
  assert.equal(local.pedidos.length, 0);
  assert.doesNotMatch(textoVisivel(local.app.innerHTML), /Entrar com Nuvio/);
  assert.match(textoVisivel(local.app.innerHTML), /Conectar à TV/);
});

test("Conta Nuvio: reabre, atualiza perfis e TVs, renova so uma vez entre abas e sai so do Companion", async () => {
  const a = await bancadaConta();
  await aprovarConta(a);
  let quantas = 0;
  const banco = a.banco;
  banco.dado.expira = Date.now() - 1;
  const renovada = sessaoTeste("pessoa-a", 3600, 2);
  const b = await bancadaConta({ banco, responder(p) {
    if (p.rota.includes("grant_type=refresh_token")) {
      quantas++;
      assert.equal(p.origem, authTeste);
      assert.deepEqual(p.corpo, { refresh_token: a.sessao.refresh_token });
      return renovada;
    }
    if (p.rota.endsWith("sync_pull_profiles")) return [{ name: "Bia", profile_index: 1 }, { name: "Lucas", id: 2 }];
    if (p.rota.endsWith("/conta/tvs")) {
      assert.equal(p.headers.authorization, "Bearer " + renovada.access_token);
      return { tvs: [{ ...a.tv, nomeTv: "Sala atualizada", perfilNome: "Bia" }] };
    }
  }});
  assert.equal(quantas, 1);
  assert.equal(banco.dado.renovar, renovada.refresh_token);
  assert.match(textoVisivel(b.app.innerHTML), /Sala atualizada/);
  assert.match(textoVisivel(b.app.innerHTML), /Bia · Lucas/);
  assert.equal(b.pedidos.some(p => p.rota.includes("signup")), false);
  await a.run("nRenovarConta(nConta)");
  assert.equal(a.run("nConta.acesso"), renovada.access_token);
  assert.equal(a.pedidos.some(p => p.rota.includes("refresh_token")), false);
  b.run(`st.cred = {tvId: "${TV_ID}", celId: "cel", celSegredo: "pareada", nomeTv: "Sala local"};
    st.snap = {status:"ativo",geracao:1}; st.recursos=["tvs_conta_v1"]; nSub="tv"; render()`);
  await b.run("nSairConta()");
  assert.equal(banco.dado, null);
  assert.equal(b.run("st.cred.celSegredo"), "pareada");
  assert.equal(b.run("nConta"), null);
  assert.equal(b.pedidos.at(-1).rota, "/auth/v1/logout?scope=local");
  assert.equal(b.pedidos.at(-1).headers.authorization, "Bearer " + renovada.access_token);
  assert.doesNotMatch(textoVisivel(b.app.innerHTML), /Bia|Lucas|Na sua conta/);
  assert.match(textoVisivel(b.app.innerHTML), /Entrar com Nuvio/);
  assert.ok(!b.pedidos.some(p => p.rota.endsWith("/celular/desconectar")));
  await a.run("nRestaurarConta()");
  assert.equal(a.run("nConta"), null);
  assert.doesNotMatch(textoVisivel(a.app.innerHTML), /TV Sala/);
});

test("Conta Nuvio: tentativa unica apos 401, falha de rede preserva sessao e recusa a encerra", async () => {
  let modo = "401", renova = 0, inventario = 0;
  const b = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("/conta/tvs") && ++inventario === 1) return Response.json({}, {status:401});
    if (p.rota.includes("grant_type=refresh_token")) {
      renova++;
      if (modo === "rede") throw new Error("offline");
      if (modo === "recusada") return Response.json({}, {status:400});
      return sessaoTeste("pessoa-a", 3600, 2);
    }
  }});
  await aprovarConta(b);
  assert.equal(inventario, 2);
  assert.equal(renova, 1);
  assert.match(textoVisivel(b.app.innerHTML), /TV Sala/);
  modo = "rede";
  await b.run("nConta.expira = 1; nCarregaTvsConta(true)");
  assert.ok(b.banco.dado);
  assert.ok(b.run("nConta"));
  assert.match(textoVisivel(b.app.innerHTML), /Não foi possível carregar/);
  modo = "recusada";
  await b.run("nCarregaTvsConta(true)");
  assert.equal(b.banco.dado, null);
  assert.equal(b.run("nConta"), null);
  assert.match(textoVisivel(b.app.innerHTML), /Entrar com Nuvio/);
});

test("Conta Nuvio: um pedido falho sem TV anterior pode ser corrigido sem sair da conta", async () => {
  let vezes = 0;
  const b = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("/vincular") && ++vezes === 1) return Response.json({}, {status:404});
  }});
  await aprovarConta(b);
  b.run('nPrepararVincularTv("' + TV_ID + '", true); nTvsUi.codigo = "123456"');
  await b.run("nVincularTvCodigo()");
  assert.equal(b.run("st.cred"), null);
  assert.equal(b.run("nFolha"), "tvs-add");
  assert.match(textoVisivel(b.app.innerHTML), /Código incorreto|Código não encontrado|Código inválido/i);
  await b.run('nTvsUi.codigo="765432"; nVincularTvCodigo()');
  assert.equal(vezes, 2);
  assert.equal(b.run("st.snap.status"), "pendente");
});

test("Conta Nuvio: perfil temporario, troca de identidade e nome malicioso nao vazam para a interface", async () => {
  const anon = sessaoTeste();
  anon.user.is_anonymous = true;
  const a = await bancadaConta({ sessao: anon });
  await aprovarConta(a);
  assert.equal(a.run("nConta"), null);
  assert.ok(!a.banco.dado);
  assert.ok(!a.pedidos.some(p => p.origem === recTeste));
  const b = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("sync_pull_profiles")) return [{profile_index:1,name:"<script>injetado</script>"}];
    if (p.rota.includes("grant_type=refresh_token")) return sessaoTeste("pessoa-b", 3600, 2);
  }});
  await aprovarConta(b);
  assert.doesNotMatch(b.app.innerHTML, /<script>/);
  assert.match(b.app.innerHTML, /&lt;script&gt;/);
  await b.run("nRenovarConta(nConta)");
  assert.equal(b.run("nConta"), null);
  assert.equal(b.banco.dado, null);
  assert.doesNotMatch(b.app.innerHTML, /injetado/);
});

test("Conta Nuvio: espera em segundo plano, retoma ao voltar e trata recusa e limite sem repetir", async () => {
  let estado = "scanned";
  const b = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("poll_tv_login_session")) return estado === "limite" ? Response.json({}, {status:429}) : { status: estado };
  }});
  await b.run("nEntrarConta()");
  b.ctx.document.visibilityState = "hidden";
  b.eventos.visibilitychange();
  await b.run("nConsultarLogin(nLogin)");
  assert.equal(b.pedidos.length, 2);
  b.ctx.document.visibilityState = "visible";
  b.eventos.visibilitychange();
  await b.drenar();
  assert.match(textoVisivel(b.app.innerHTML), /QR lido/);
  estado = "cancelled";
  await b.run("nConsultarLogin(nLogin)");
  assert.match(textoVisivel(b.app.innerHTML), /Acesso cancelado/);
  estado = "limite";
  await b.run("nEntrarConta()");
  await b.run("nConsultarLogin(nLogin)");
  assert.match(textoVisivel(b.app.innerHTML), /Muitas tentativas/);
  assert.ok(!b.pedidos.some(p => p.rota.includes("exchange")));
});

function temaConta(tema, indice) {
  return [{ settings_json: {
    features: { theme_settings: { selected_theme: { type: "string", value: tema } } },
    c_settings_v1: { values: { c_selected_theme: indice }, store0: "nunca-reter-este-blob" },
  } }];
}

test("Acentos da conta: todas as cores e nomes batem com a paleta nativa, com contraste nos dois temas", async () => {
  const { run } = await bancadaConta();
  const nativo = readFileSync(new URL("../../src/ajustes.c", import.meta.url), "utf8");
  const fixas = [...nativo.match(/AcentoFixo TEMA_ACENTO\[\] = \{([\s\S]*?)\n\};/)[1]
    .matchAll(/\{\s*0x(\w{6}), 0x(\w{6}), .*?'([cp])' \},\s+\/\/\s+(\d+)/g)];
  const web = [...nativo.match(/W_TEMA\[\] = \{([\s\S]*?)\n\};/)[1].matchAll(/"(\w+)"/g)].map(m => m[1]);
  assert.equal(fixas.length, 18);
  assert.equal(web.length, 12);
  const y = rgb => rgb.match(/../g).reduce((s, par, i) => {
    const x = parseInt(par, 16) / 255;
    return s + [0.2126, 0.7152, 0.0722][i] * (x <= 0.04045 ? x / 12.92 : ((x + 0.055) / 1.055) ** 2.4);
  }, 0);
  for (const [, fill, marca, familia, indice] of fixas) {
    const i = Number(indice);
    const blob = temaConta(web[i] || "WHITE", i < 12 ? (i + 1) % 12 : i)[0].settings_json;
    const cor = run("nAcentoFixo(nTemaConta(" + JSON.stringify(blob) + "))");
    assert.equal(cor.acento, fill);
    assert.equal(cor.acentoMarca, marca);
    assert.equal(cor.acentoTinta, familia === "c" ? "0b0c0e" : "ffffff");
    const [a, b] = [y(fill), y(cor.acentoTinta)].sort((a, b) => b - a);
    assert.ok((a + 0.05) / (b + 0.05) >= 4.5, "contraste de " + indice);
  }
  assert.equal(run("nTemaConta({c_settings_v1:{values:{c_selected_theme:0}}})"), 0);
  assert.equal(run("nTemaConta({selected_theme:'GOLD'})"), 7);
  assert.equal(run("nTemaConta({selected_theme:'constructor'})"), -1);
  assert.equal(run("nTemaConta({c_settings_v1:{values:{c_selected_theme:24}}})"), -1);
});

test("Acentos da conta: perfil principal antes do pareamento, depois o perfil ativo da TV da conta", async () => {
  let nome = "GOLD";
  const b = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("sync_pull_profiles")) return [{ name: "Ana", id: 1 }, { name: "Bia", id: 2, is_primary: true }];
    if (p.rota.endsWith("sync_pull_profile_settings_blob")) return temaConta(p.corpo.p_profile_id === 2 ? nome : "OCEAN");
  }});
  await aprovarConta(b);
  assert.equal(b.cores["--acento"], "#f2cd64");
  assert.equal(b.cores["--acento-tinta"], "#0b0c0e");
  nome = "JADE";
  await b.run("nCarregaTvsConta(true)");
  await b.drenar();
  assert.equal(b.cores["--acento"], "#83e5bc");
  b.run('st.cred = {tvId:"' + TV_ID + '", celId:"c", celSegredo:"local"}');
  const mudar = b.run("tratarMensagemWs");
  const estado = { tela: "home", acento: "aaaaaa", acentoTinta: "000000", acentoMarca: "eeeeee" };
  mudar({ t: "estado", status: "ativo", perfil: 1, geracao: 1, estado });
  await b.drenar();
  assert.equal(b.cores["--acento"], "#1276ce");
  assert.equal(b.cores["--acento-tinta"], "#ffffff");
  mudar({ t: "estado", status: "ativo", perfil: 2, geracao: 2, estado });
  await b.drenar();
  assert.equal(b.cores["--acento"], "#83e5bc");
  assert.ok(!b.pedidos.some(p => /watch(ed|_progress)/.test(p.rota)));
  assert.doesNotMatch(JSON.stringify([...b.local]) + JSON.stringify(b.banco), /nunca-reter-este-blob/);
  await b.run("nSairConta()");
  assert.equal(b.cores["--acento"], "#aaaaaa");
});

test("Acentos da conta: Imersiva acompanha a reprodução e conserva o último visto, mesmo ao abrir outra ficha", async () => {
  const b = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("sync_pull_profiles")) return [{ name: "Ana", id: 1 }];
    if (p.rota.endsWith("sync_pull_profile_settings_blob")) return temaConta("JADE", 15);
    if (p.rota.endsWith("sync_pull_watch_progress")) return [
      { content_id: "tt0101", position_ms: 1000, last_watched: 1690000100 },
      { content_id: "tt0303", position_ms: 0, last_watched: 1790000100 },
    ];
    if (p.rota.endsWith("sync_pull_watched_items")) return [
      { content_id: "tt0202:1:2", watched_at: "2026-02-01T00:00:00Z" },
      { content_id: "https://outro.test", watched_at: "2026-03-01T00:00:00Z" },
    ];
  }});
  b.run('let artes = []; nCorArte = async id => { artes.push(id); return nAcentoFixo(2); }');
  await aprovarConta(b);
  assert.equal(b.run("artes.join()"), "tt0202");
  assert.equal(b.cores["--acento"], "#1276ce");
  b.run('st.cred = {tvId:"' + TV_ID + '",celId:"c",celSegredo:"local"}');
  const estado = (tela, cor, extra) => b.run("tratarMensagemWs")({ t:"estado", status:"ativo", geracao:1, perfil:1, tela,
    estado:{tela, acento:cor, acentoMarca:cor, acentoTinta:"ffffff", ...extra} });
  estado("detalhe", "ca0000", { imdb:"tt0404" });
  assert.equal(b.cores["--acento"], "#1276ce");
  estado("player", "00aabb", { imdb:"tt0505", tocando:1, pos:10, dur:400, acentoImersivo:1 });
  assert.equal(b.cores["--acento"], "#00aabb");
  estado("home", "fadcfa", {});
  estado("detalhe", "aaaaaa", { imdb:"tt0606" });
  await b.drenar();
  assert.equal(b.cores["--acento"], "#00aabb");
  assert.doesNotMatch(JSON.stringify([...b.local]) + JSON.stringify(b.banco), /tt0202|nunca-reter-este-blob/);
  b.run("st.cred = null; st.snap = null; render()");
  assert.equal(b.cores["--acento"], "#00aabb");
  await b.run("nSairConta()");
  assert.equal(b.cores["--acento"], undefined);
});

test("Conta Nuvio: QR gerado inteiramente no Companion abre exatamente o login oficial", async () => {
  const ctx = vm.createContext({ window: {}, TextEncoder });
  for (const nome of ["qr-conta", "qr"]) {
    const u = new URL("https://juntos.test/c/l/" + nome + ".js");
    const r = respostaCompanion(new Request(u), u);
    assert.equal(r.status, 200);
    vm.runInContext(await r.text(), ctx);
  }
  const url = "https://nuvio.tv/tv-login?code=" + "d".repeat(32);
  const svg = ctx.window.nuvioQr(url);
  const lado = Number(svg.match(/viewBox="0 0 (\d+)/)[1]);
  const pixels = new Uint8ClampedArray(lado*lado*4).fill(255);
  for (const [,x,y] of svg.matchAll(/M(\d+),(\d+)h4v4h-4z/g)) {
    for (let j=0; j<4; j++) for (let i=0; i<4; i++) {
      const pos = 4*((Number(y)+j)*lado+Number(x)+i);
      pixels.fill(0,pos,pos+3);
    }
  }
  assert.equal(ctx.jsQR(pixels,lado,lado)?.data, url);
});

test("Conta Nuvio: script da página exige nonce próprio em cada resposta", async () => {
  const vistos = new Set();
  for (const busca of ["", "", "?api=http://127.0.0.1:8788"]) {
    const u = new URL("https://juntos.test/c"+busca);
    const r = respostaCompanion(new Request(u), u, { REC_URL:recTeste, NUVIO_LOGIN_PUBLIC_KEY:publicaTeste });
    const csp = r.headers.get("content-security-policy");
    assert.doesNotMatch(csp, /script-src[^;]*unsafe-inline/);
    const nonce = (await r.text()).match(/<script nonce="([0-9a-f]{32})">/)[1];
    assert.ok(csp.includes("'nonce-" + nonce + "'") && !vistos.has(nonce));
    vistos.add(nonce);
  }
});

test("Imersiva: perfil com PIN ou trava desconhecida não consulta histórico nem carrega capas", async () => {
  for (const resposta of [
    [{profile_id:1, pin_enabled:true}], [], [{profile_index:1, pin_enabled:false},{profile_id:1,pin_enabled:true}],
    Response.json({}, {status:503}),
  ]) {
    const b = await bancadaConta({ responder(p) {
      if (p.rota.endsWith("sync_pull_profiles")) return [{profile_index:1,name:"Ana"}];
      if (p.rota.endsWith("sync_pull_profile_locks")) return resposta;
      if (p.rota.endsWith("sync_pull_profile_settings_blob")) return temaConta("JADE",15);
    }});
    await aprovarConta(b);
    assert.equal(b.pedidos.some(p => /watch(ed|_progress)/.test(p.rota)), false);
    assert.ok(b.pedidos.some(p => p.rota.endsWith("sync_pull_profile_locks")));
  }
});

test("Imersiva: uma arte atrasada não troca a cor que veio do player, nem a cor após sair ou mudar de perfil", async () => {
  for (const passo of ["player","sair","perfil"]) {
    const b = await bancadaConta({ responder(p) {
      if (p.rota.endsWith("sync_pull_profiles")) return [{profile_index:1,name:"Ana"}, {profile_index:2,name:"Bia"}];
      if (p.rota.endsWith("sync_pull_profile_settings_blob")) return temaConta("OCEAN",p.corpo.p_profile_id === 1 ? 15 : 2);
      if (p.rota.endsWith("sync_pull_watched_items")) return [{content_id:"tt1001",watched_at:1690000100}];
    }});
    b.run('let terminar; nCorArte = () => new Promise(r => terminar = r)');
    await aprovarConta(b);
    assert.equal(b.run("typeof terminar"), "function");
    if (passo === "sair") await b.run("nSairConta()");
    else {
      b.run('st.cred = {tvId:"' + TV_ID + '",celId:"c",celSegredo:"local"}');
      b.run("tratarMensagemWs")({t:"estado",status:"ativo",geracao:1,perfil:passo==="perfil"?2:1,tela:"player",
        estado:{tela:"player",imdb:"tt2002",pos:45,dur:300,tocando:1,acento:"aa5e68",acentoTinta:"ffffff",acentoMarca:"fdb4bc",acentoImersivo:1}});
    }
    b.run("terminar(nAcentoFixo(7))");
    await b.drenar();
    assert.equal(b.cores["--acento"], passo==="sair" ? undefined : passo==="perfil" ? "#1276ce" : "#aa5e68");
  }
});

test("Conta Nuvio: logout não apaga outra conta aberta mais tarde em outra aba", async () => {
  const a = await bancadaConta();
  await aprovarConta(a);
  const s = a.run("nSessaoConta")(sessaoTeste("pessoa-b"));
  a.banco.dado = s;
  await a.run("nSairConta()");
  assert.equal(a.banco.dado?.sub,"pessoa-b");
  assert.equal(a.run("nConta?.sub"),"pessoa-b");
  assert.ok(!a.pedidos.some(p=>p.rota.includes("/logout")));
});

test("Conta Nuvio: um logout local não é desfeito se o banco ficar indisponível na exclusão", async () => {
  const a = await bancadaConta();
  await aprovarConta(a);
  a.run("const lerBanco = nBancoConta; nBancoConta = v => v === null ? Promise.reject(new Error('storage')) : lerBanco(v)");
  await a.run("nSairConta()");
  assert.equal(a.run("nConta"),null);
  const b = await bancadaConta({banco:a.banco,local:a.local});
  assert.equal(b.run("nConta"),null);
  assert.equal(b.pedidos.length,0);
});

test("Imersiva: cores da arte e do texto conferem com corviva_da_arte e corviva_tokens", async () => {
  const { run } = await bancadaConta();
  const ler = run("nCorPixels");
  const pixels = cor => new Uint8ClampedArray(Array.from({length:32}, () =>
    [...cor.match(/../g).map(p => parseInt(p,16)),255]).flat());
  for (const [amostra, fill, marca, tinta] of [
    ["279a57","078646","8ce1a5","ffffff"], ["2d89ee","0874d9","a7cefe","ffffff"],
    ["ebad32","fec766","fec766","0b0c0e"], ["c12e4f","dc2b57","ffb3ba","ffffff"],
    ["67529f","7e65c1","cdc0fd","ffffff"], ["a73562","c94277","feb1c8","ffffff"],
  ]) {
    const cor = ler(pixels(amostra));
    assert.deepEqual([cor.acento,cor.acentoMarca,cor.acentoTinta], [fill,marca,tinta]);
  }
  assert.equal(ler(pixels("999999")),null);
  assert.equal(ler(new Uint8ClampedArray(80)),null);
});

test("Conta Nuvio: reabre offline com o acento salvo do perfil principal e descarta a cor ao sair", async () => {
  const a = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("sync_pull_profile_settings_blob")) return temaConta("GOLD",1);
  }});
  await aprovarConta(a);
  assert.equal(a.cores["--acento"], "#f2cd64");
  const b = await bancadaConta({local:a.local,banco:a.banco,responder() { throw Error("offline"); }});
  assert.ok(b.run("nConta"));
  assert.equal(b.cores["--acento"], "#f2cd64");
  await b.run("nSairConta()");
  assert.equal(b.cores["--acento"],undefined);
  assert.equal(a.local.has("nuvio_companion_acento_v1"),false);
});

test("Conta Nuvio: uma falha de rede na renovação não dispara outra para os perfis", async () => {
  const b = await bancadaConta({ responder(p) {
    if (p.rota.includes("grant_type=refresh_token")) throw Error("offline");
  }});
  await aprovarConta(b);
  await b.run("nConta.expira=1; nCarregaTvsConta(true)");
  await b.drenar();
  assert.equal(b.pedidos.filter(p=>p.rota.includes("grant_type=refresh_token")).length,1);
  assert.ok(b.banco.dado);
});

test("Avatar da conta: resolve o catálogo uma vez, prioriza a foto própria e segue o perfil da TV", async () => {
  const b = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("sync_pull_profiles")) return [
      {profile_index:1, name:"Marina", is_primary:true, avatar_id:"oficial-a", avatar_url:null},
      {profile_index:2, name:"Lucas", avatar_id:"oficial-b", avatar_url:"https://fotos.test/lucas.jpg"},
    ];
    if (p.rota.endsWith("get_avatar_catalog")) return [
      {id:"oficial-a",storage_path:"animals/azul-v1.png"}, {id:"oficial-b",storage_path:"animals/verde-v1.png"},
    ];
  }});
  await aprovarConta(b);
  const linha = () => b.run("nLinhaConta()");
  const oficial = authTeste + "/storage/v1/object/public/avatars/animals/azul-v1.png";
  assert.ok(linha().includes(oficial));
  assert.match(linha(), /Marina · Lucas/);
  assert.match(linha(), /data-n="folha" data-v="nuvio"/);
  assert.match(linha(), /referrerpolicy="no-referrer"/);
  assert.doesNotMatch(linha(), /lucas\.jpg/);
  assert.ok(b.run("nFolhaConta()").includes(oficial));
  assert.match(b.run("nFolhaConta()"), /fotos\.test\/lucas\.jpg/);
  assert.doesNotMatch(b.run("nFolhaConta()"), /verde-v1/);
  assert.doesNotMatch(JSON.stringify([b.banco,...b.local]), /azul-v1|lucas\.jpg|oficial-a/);
  await b.run("nCarregaTvsConta(true)");
  await b.drenar();
  const catalogo = b.pedidos.filter(p => p.rota.endsWith("get_avatar_catalog"));
  assert.equal(catalogo.length,1);
  assert.deepEqual(catalogo[0].corpo,{});
  assert.equal(catalogo[0].headers.authorization,undefined);
  b.run('st.cred={tvId:"'+TV_ID+'",celId:"c",celSegredo:"local"}');
  b.run("tratarMensagemWs")({t:"estado",status:"ativo",geracao:1,perfil:2,estado:{tela:"home"}});
  assert.match(linha(), /fotos\.test\/lucas\.jpg/);
  assert.match(b.app.innerHTML.split("</header>")[0], /fotos\.test\/lucas\.jpg/);
  b.run('st.cred.tvId="ffffffffffffffffffffffffffffffff"; render()');
  assert.ok(linha().includes(oficial));
  assert.doesNotMatch(b.app.innerHTML.split("</header>")[0], /fotos\.test\/lucas\.jpg|azul-v1/);
  await b.run("nSairConta()");
  assert.doesNotMatch(linha(), /azul-v1|lucas\.jpg|Marina|Lucas/);
});

test("Avatar da conta: imagem inválida ou quebrada mantém inicial, cor e alinhamento", async () => {
  const b = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("sync_pull_profiles")) return [
      {profile_index:1,name:"Ágata",avatar_url:"https://fotos.test/quebrada.png",avatar_color_hex:"#adeaff"},
      {profile_index:2,name:"Gui",avatar_url:"javascript:alert(11)",avatar_id:"externo",avatar_color_hex:'red;position:fixed'},
      {profile_index:3,name:"Nina",avatar_url:"https://usuario@fotos.test/privada.png",avatar_id:"invalido"},
    ];
    if (p.rota.endsWith("get_avatar_catalog")) return [
      {id:"externo",storage_path:"//exemplo.test/sem.png"},{id:"invalido",storage_path:"../invalido.png"},
    ];
  }});
  await aprovarConta(b);
  assert.match(b.run("nLinhaConta()"),/quebrada\.png/);
  b.eventos.error({target:{dataset:{avatarPerfil:"1"}, getAttribute:()=>"https://fotos.test/quebrada.png"}});
  const linha = b.run("nLinhaConta()");
  assert.match(linha,/>Á<\/span>/);
  assert.match(linha,/#adeaff/i);
  assert.doesNotMatch(linha,/<img|quebrada/);
  assert.doesNotMatch(b.run("nFolhaConta()"), /javascript:|exemplo\.test|invalido\.png|privada\.png|position:fixed/);
});

test("Avatar da conta: uma resposta tardia do catálogo não reaparece depois do logout", async () => {
  let concluir;
  const b = await bancadaConta({responder(p){
    if (p.rota.endsWith("sync_pull_profiles")) return [{profile_index:1,name:"Eva",avatar_id:"a"}];
    if (p.rota.endsWith("get_avatar_catalog")) return new Promise(ok=>{concluir=ok;});
  }});
  await aprovarConta(b);
  assert.match(b.run("nLinhaConta()"),/>E<\/span>/);
  await b.run("nSairConta()");
  concluir([{id:"a",storage_path:"animals/atrasada-v1.png"}]);
  await b.drenar();
  assert.doesNotMatch(b.app.innerHTML,/atrasada-v1|Eva/);
  assert.equal(b.run("nPerfisConta.size"),0);
});

test("Imersiva: esperar a arte do próximo filme não confirma a paleta do anterior", () => {
  const { l, tvCx } = criarTv(1, "Ana");
  l.mensagem(tvCx, {t:"estado",tela:"player",imdb:"tt1000",tocando:1,pos:10,
    acento:"6468d9",acentoTinta:"ffffff",acentoMarca:"bec6fe",acentoImersivo:1});
  l.mensagem(tvCx, {t:"estado",tela:"player",imdb:"tt1000",pos:20});
  assert.equal(l.serializar().estado.acentoImersivo, 1);
  l.mensagem(tvCx, {t:"estado",tela:"player",imdb:"tt2000",pos:1});
  assert.equal(l.serializar().estado.acentoImersivo, 0);
});

test("Imersiva: em TV antiga, a arte que chega depois de fechar o player ainda é a do último visto", async () => {
  const b = await bancadaConta({ responder(p) {
    if (p.rota.endsWith("sync_pull_profiles")) return [{profile_index:1,name:"Ana"}];
    if (p.rota.endsWith("sync_pull_profile_settings_blob")) return temaConta("OCEAN",15);
    if (p.rota.endsWith("sync_pull_watched_items")) return [{content_id:"tt1001",watched_at:1690000100}];
  }});
  b.run("let entregar; nCorArte = id => id === 'tt1001' ? nAcentoFixo(2) : new Promise(ok => entregar = ok)");
  await aprovarConta(b);
  assert.equal(b.cores["--acento"],"#1276ce");
  b.run('st.cred={tvId:"'+TV_ID+'",celId:"c",celSegredo:"local"}');
  const evento = (tela, imdb, extra={}) => b.run("tratarMensagemWs")({
    t:"estado",status:"ativo",geracao:1,perfil:1,tela,
    estado:{tela,imdb,tocando:1,pos:100,acento:"ffeecc",acentoMarca:"ffeecc",acentoTinta:"0b0c0e",...extra},
  });
  evento("player","tt2002");
  assert.equal(b.cores["--acento"],"#1276ce");
  evento("detalhe","tt3003");
  b.run("entregar(nAcentoFixo(5))");
  await b.drenar();
  assert.equal(b.cores["--acento"],"#b85a09");
  evento("player","tt4004");
  evento("player","tt4004",{acentoImersivo:1,acento:"6468d9"});
  b.run("entregar(nAcentoFixo(1))");
  await b.drenar();
  assert.equal(b.cores["--acento"],"#6468d9");
});

test("Companion P1: Stalker em Fonte de TV ao vivo, Serviços de Debrid e Servidores pessoais", async () => {
  const { ctx, rodar } = contextoUiTvs();
  rodar(`st.snap.estado.chave = "${"A".repeat(43)}=";
    globalThis.__pedidos = [];
    nPedir = async (op, corpo) => {
      globalThis.__pedidos.push({ op, corpo });
      if (op === "debrid_lista") return { ok: 1, l: [{ id: "realdebrid", orig: 2, m: "••••7F9K" }] };
      if (op === "fonte") return { ok: 1, id: 42 };
      return { ok: 1 };
    };`);
  const menu = rodar("nMenuTv()");
  assert.match(menu, /Serviços de Debrid/);
  assert.match(menu, /Servidores pessoais/);

  // Stalker na aba Fonte de TV ao vivo
  rodar('nAbre("fonte"); nFuncao("tipo", "3");');
  const htmlStalker = rodar("nVerFonte().html");
  assert.match(htmlStalker, /Portal Stalker/);
  assert.match(htmlStalker, /00:1a:79:xx:xx:xx/);
  rodar('Object.assign(nF.fonte, { nome: "Sala", a: "http://portal.tv:8080/c/", b: "00:1a:79:11:22:33" });');
  await vm.runInContext("nMandaFonte()", ctx);
  const pFonte = rodar("JSON.stringify(globalThis.__pedidos.find((x) => x.op === 'fonte').corpo)");
  assert.deepEqual(JSON.parse(pFonte), { tipo: 3, nome: "Sala", a: "portal.tv:8080/c/", b: "00:1a:79:11:22:33", senha: "" });

  // Serviços de Debrid
  rodar('nAbre("debrid");');
  await Promise.resolve();
  const htmlDeb = rodar("nVerDebrid().html");
  assert.match(htmlDeb, /••••7F9K/);
  rodar('nFuncao("debServ", "torbox"); nF.debrid.chave = "TB_KEY_1234";');
  await vm.runInContext("nMandaDebrid()", ctx);
  const pDeb = rodar("JSON.stringify(globalThis.__pedidos.find((x) => x.op === 'debrid_salvar').corpo)");
  assert.deepEqual(JSON.parse(pDeb), { servico: "torbox", chave: "TB_KEY_1234" });
  assert.equal(rodar("nF.debrid.chave"), "");

  // Servidores pessoais (WebDAV)
  rodar('nAbre("servidor"); nFuncao("srvTipo", "3");');
  const htmlSrv = rodar("nVerServidor().html");
  assert.match(htmlSrv, /Pasta na rede/);
  rodar('Object.assign(nF.srv, { url: "https://192.168.1.10:5006", pasta: "Gravacoes/Nuvio", usuario: "henrique", senha: "seg" });');
  await vm.runInContext("nMandaServidor()", ctx);
  const pSrv = rodar("JSON.stringify(globalThis.__pedidos.find((x) => x.op === 'servidor_salvar').corpo)");
  assert.deepEqual(JSON.parse(pSrv), { tipo: 3, url: "https://192.168.1.10:5006", pasta: "Gravacoes/Nuvio", usuario: "henrique", senha: "seg" });
  assert.equal(rodar("nF.srv.senha"), "");

  // P2: Chaves de API, Links de personalização e Filtros/Regex
  assert.match(menu, /Chaves de API e links/);
  rodar('nAbre("chaves"); nFuncao("p2Item", "rpdb"); nF.p2.valor = "t0-rpdb-secret";');
  await vm.runInContext("nMandaP2()", ctx);
  assert.deepEqual(JSON.parse(rodar("JSON.stringify(globalThis.__pedidos.find((x) => x.op === 'chave_api').corpo)")), { id: "rpdb", valor: "t0-rpdb-secret" });
  assert.equal(rodar("nF.p2.valor"), "");

  rodar('nFuncao("p2Aba", "2"); nFuncao("p2Item", "plugin_repo"); nF.p2.valor = "https://raw.githubusercontent.com/u/r/main/manifest.json";');
  await vm.runInContext("nMandaP2()", ctx);
  assert.deepEqual(JSON.parse(rodar("JSON.stringify(globalThis.__pedidos.find((x) => x.op === 'link_salvar').corpo)")), { id: "plugin_repo", url: "https://raw.githubusercontent.com/u/r/main/manifest.json" });

  rodar('nFuncao("p2Aba", "3"); nFuncao("p2Item", "regex"); nF.p2.valor = "ESP|Latino";');
  await vm.runInContext("nMandaP2()", ctx);
  assert.deepEqual(JSON.parse(rodar("JSON.stringify(globalThis.__pedidos.find((x) => x.op === 'filtro_salvar').corpo)")), { id: "regex", valor: "ESP|Latino" });
});

test("Companion P2: Servidor Nuvio fica só na TV e campo vazio não é enviado (#1820)", async () => {
  const { ctx, rodar } = contextoUiTvs();
  rodar(`st.snap.estado.chave = "${"A".repeat(43)}=";
    globalThis.__pedidos = [];
    nPedir = async (op, corpo) => { globalThis.__pedidos.push({ op, corpo }); return { ok: 1 }; };
    nAbre("chaves"); nFuncao("p2Aba", "2");`);
  assert.doesNotMatch(rodar("nVerP2().html"), /Servidor Nuvio|nuvio_url/);
  assert.equal(rodar('JSON.stringify(nP2Itens).includes("nuvio_url")'), false);
  for (const [aba, item] of [["1", "rpdb"], ["2", "curadoria"], ["3", "regex"], ["3", "sense_regra"]]) {
    rodar(`nRuim = ""; nFuncao("p2Aba", "${aba}"); nFuncao("p2Item", "${item}"); nF.p2.valor = "   ";`);
    await vm.runInContext("nMandaP2()", ctx);
    assert.equal(rodar("nRuim === N.falta"), true, item);
    assert.equal(rodar("globalThis.__pedidos.length"), 0, item);
  }
});
