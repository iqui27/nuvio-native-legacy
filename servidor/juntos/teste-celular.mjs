import assert from "node:assert/strict";
import test from "node:test";
import { runInNewContext } from "node:vm";
import { paginaCelular } from "./src/celular.js";

const sala = "a".repeat(32), codigo = "TESTEABC", chave = "b".repeat(36);
const sessao = { t: "sessao", id: "tv", k: chave, chat: true };
const script = paginaCelular().match(/<script>([\s\S]*?)<\/script>/)[1];

function pagina({ guardada, semStorage = false, qr = codigo } = {}) {
  const sockets = [], timers = [], elementos = new Map();
  // O minimo de um elemento: filhos, estilo e classe. O resto da pagina e enfeite.
  const criar = () => ({ children: [], className: "", style: { setProperty() {} }, setAttribute() {}, remove() {},
    get lastChild() { return this.children.at(-1); }, get firstChild() { return this.children[0]; },
    append(...x) { this.children.push(...x); }, appendChild(x) { this.children.push(x); } });
  const $ = (id) => {
    if (!elementos.has(id)) elementos.set(id, criar());
    return elementos.get(id);
  };
  class WebSocket {
    constructor(url) {
      this.params = new URL(url).searchParams;
      sockets.push(this);
    }
    receber(m) { this.onmessage({ data: JSON.stringify(m) }); }
    readyState = 1;
    send(x) { (this.enviados ||= []).push(JSON.parse(x)); }
    cair(code = 1006) { this.onclose({ code }); }
  }
  runInNewContext(script, {
    document: { documentElement: { style: { setProperty() {} } }, body: criar(), getElementById: $, querySelector: $, querySelectorAll: () => [], createElement: criar, createTextNode() {} },
    navigator: { language: "pt-BR" },
    location: { pathname: "/j/" + sala + qr, protocol: "https:", host: "juntos.invalid" },
    sessionStorage: {
      getItem() { if (semStorage) throw Error(); return JSON.stringify(guardada); },
      setItem(_, valor) { if (semStorage) throw Error(); guardada = JSON.parse(valor); },
      removeItem() { guardada = null; },
    },
    WebSocket, performance, Date, Image: class {}, setInterval() {}, clearTimeout() {}, setTimeout(fn, ms) { timers.push({ fn, ms }); return timers.length; },
  });
  return {
    socket: () => sockets.at(-1), aviso: () => $("aviso").textContent,
    guardada: () => guardada, mensagens: () => $("mensagens").children.length,
    $, mandados: () => sockets.at(-1).enviados || [],
    atrasos: () => timers.filter(({ ms }) => ms >= 2000).map(({ ms }) => ms),
    retentar(ms) {
      const i = timers.findIndex((t) => t.ms === ms);
      assert.ok(i >= 0, `esperava reconexão em ${ms} ms`);
      timers.splice(i, 1)[0].fn();
    },
  };
}

test("celular retoma sessão na mesma página mesmo sem sessionStorage, com backoff limitado", () => {
  const p = pagina({ semStorage: true });
  assert.ok(p.socket().params.has("c"));
  p.socket().receber(sessao);
  p.socket().cair();
  for (const ms of [2000, 4000, 8000, 16000, 30000, 30000]) {
    assert.match(p.aviso(), /Sem conexão/);
    p.retentar(ms);
    assert.ok(!p.socket().params.has("c") && p.socket().params.get("k") === chave, "deve retomar pela chave, sem usar o QR");
    p.socket().onopen?.(); // HTTP 101 sozinho não confirma uma sessão.
    p.socket().cair();
  }
  p.retentar(30000);
  p.socket().receber(sessao);
  assert.equal(p.aviso(), "");
  p.socket().cair();
  assert.deepEqual(p.atrasos(), [2000]);
  p.retentar(2000);
  p.socket().cair(4001); // Substituído por outro celular: não disputar a conexão.
  assert.deepEqual(p.atrasos(), []);
});

test("antes da primeira sessão, tenta o QR de novo só após falha transitória", () => {
  const p = pagina(), primeira = p.socket();
  primeira.cair();
  p.retentar(2000);
  assert.notEqual(p.socket(), primeira);
  assert.ok(p.socket().params.get("c") === codigo);
  p.socket().cair(4401);
  assert.match(p.aviso(), /QR já foi usado ou venceu/);
  assert.deepEqual(p.atrasos(), []);
});

test("recarregar só retoma sessão do mesmo QR e fim interrompe a reconexão", () => {
  const p = pagina();
  p.socket().receber(sessao);
  const guardada = p.guardada();
  assert.ok(pagina({ guardada, qr: "TESTENEW" }).socket().params.has("c"));
  const r = pagina({ guardada });
  assert.ok(r.socket().params.get("k") === chave && !r.socket().params.has("c"));
  r.socket().receber({ t: "fim" });
  r.socket().cair();
  assert.match(r.aviso(), /sessão terminou/);
  assert.equal(r.guardada(), null);
  assert.deepEqual(r.atrasos(), []);
});

test("replay do histórico só exibe mensagens ainda não recebidas", () => {
  const p = pagina();
  const anterior = { t: "chat", id: 1, de: "tv", txt: "mensagem sintética" };
  p.socket().receber(sessao);
  p.socket().receber(anterior);
  p.socket().cair();
  p.retentar(2000);
  p.socket().receber(sessao);
  p.socket().receber({ t: "historico", itens: [anterior, { ...anterior, id: 2 }] });
  assert.equal(p.mensagens(), 2);
});

test("todas as reações e frases do protocolo têm texto legível nos três idiomas", async () => {
  const { TEXTOS } = await import("./src/celular.js");
  const { REACOES, FRASES } = await import("./src/logica.js");
  for (const lang of ["pt", "en", "es"]) {
    for (const k of REACOES) assert.ok(TEXTOS[lang].reac[k], `${lang}: reação sem texto: ${k}`);
    for (const k of FRASES) assert.ok(TEXTOS[lang].fr[k], `${lang}: frase sem texto: ${k}`);
  }
});

const membros = (st) => [{ id: "tv", nome: "Henrique", st, on: true }, { id: "r", nome: "Rafa", st: "pronto", on: true, anf: true }];
const snap = (estado, extra = {}) => ({ t: "sala", seq: 2, controle: "todos", rel: { ep: "tt1:2:4", estado, pos0: 60, t0: 0 }, cfg: { titulo: "Severance", poster: "" }, membros: membros("carregando"), ...extra });

test("na espera, so o anfitriao ve Comecar; os outros sabem de quem depende", () => {
  const p = pagina();
  p.socket().receber(sessao); p.socket().receber(snap("lobby"));
  assert.equal(p.$("lobby").hidden, false); assert.equal(p.$("toca").hidden, true);
  assert.equal(p.$("comecar").hidden, true); assert.match(p.$("espera").textContent, /^Rafa começa/);
  assert.equal(p.$("com").textContent, "T2:E4 · Com Rafa");
  p.socket().receber(snap("lobby", { membros: membros("pronto").map((m) => ({ ...m, anf: m.id === "tv" })) }));
  assert.equal(p.$("comecar").hidden, false);
  p.$("comecar").onclick(); assert.equal(p.mandados().at(-1).op, "comecar");
});

test("durante o filme: pausar e pular; com a trava, so Pedir pausa", () => {
  const p = pagina();
  p.socket().receber(sessao); p.socket().receber(snap("tocando"));
  assert.equal(p.$("tocar").hidden, false); assert.equal(p.$("pedir").hidden, true);
  p.$("tocar").onclick(); assert.equal(p.mandados().at(-1).op, "pausa");
  p.socket().receber(snap("tocando", { controle: "anfitriao" }));
  assert.equal(p.$("tocar").hidden, true); assert.equal(p.$("pedir").hidden, false);
  p.$("pedir").onclick(); assert.deepEqual(p.mandados().at(-1), { t: "pedir", k: "pausa" });
  p.socket().receber(snap("esperando", { controle: "anfitriao" }));
  assert.equal(p.$("pedir").hidden, false, "esperando alguem carregar tambem da para pedir");
  p.socket().receber(snap("pausado", { controle: "anfitriao" }));
  assert.equal(p.$("pedir").hidden, true);
});

test("escrever manda so o sinal, sem o texto; vazio nao manda nada", () => {
  const p = pagina();
  p.socket().receber(sessao); p.socket().receber(snap("tocando"));
  p.$("txt").value = "segredo"; p.$("txt").oninput();
  assert.deepEqual(p.mandados().at(-1), { t: "digitando" });
  const n = p.mandados().length;
  p.$("txt").value = "   "; p.$("form").onsubmit({ preventDefault() {} });
  assert.equal(p.mandados().length, n);
  p.$("txt").value = " oi "; p.$("form").onsubmit({ preventDefault() {} });
  assert.deepEqual(p.mandados().at(-1), { t: "chat", txt: "oi" });
});

test("trocar para um titulo sem poster tira a arte do anterior", () => {
  const p = pagina();
  p.socket().receber(sessao); p.socket().receber(snap("lobby", { cfg: { titulo: "A", poster: "https://x.test/a.jpg" } }));
  p.$("arte").className = "on"; p.$("poster").style.backgroundImage = "url(a)";
  p.socket().receber(snap("lobby", { cfg: { titulo: "B", poster: "" } }));
  assert.equal(p.$("arte").className, ""); assert.equal(p.$("poster").style.backgroundImage, "");
});
