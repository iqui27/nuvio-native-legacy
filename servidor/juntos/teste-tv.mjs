// Testes do Nuvio Companion em servidor/juntos (bilhete.js, tvlogica.js, companion.js).
// Node 22+:
//   node --test servidor/juntos/teste-tv.mjs
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { register } from "node:module";
import test from "node:test";
import { assinar, conferir, assinarCompanion, conferirCompanion } from "./src/bilhete.js";
import { TvLogica } from "./src/tvlogica.js";
import { manifestCompanion, paginaCompanion, respostaCompanion, swCompanion } from "./src/companion.js";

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

  // Simula restauracao pos-hibernacao preservando visivel do attachment
  const l2 = new TvLogica();
  l2.restaurar(JSON.parse(JSON.stringify(l.serializar())));
  l2.sincronizarConexoes([tvCx, { ...c1.cx, visivel: 1 }, { ...c2.cx, visivel: 1 }]);
  const pushHib = l2.mensagem(tvCx, { t: "chamar_celular", motivo: "chamar_central" });
  assert.equal(enviosPara(pushHib, "tv", "push_resultado")[0].suprimido, 1);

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
  assert.ok(Array.isArray(mf.icons) && mf.icons.every((i) => i.src.startsWith("data:image/svg+xml,")));

  // Safari iOS: push sempre chama event.waitUntil(self.registration.showNotification(...))
  assert.match(sw, /addEventListener\("push"/);
  assert.match(sw, /event\.waitUntil\(\s*self\.registration\.showNotification\(/);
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
  const proibido = /(Durable Object|TV DO|hibern[aá]vel|gen #|RFC 8291|RFC 8292)/i;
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

test("Tv DO e index.js: hibernacao, auto-response de ping, limite 4096 e roteamento", async () => {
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

    // Mensagem > 4096 bytes fecha socket com 1009
    await tvHibernado.webSocketMessage(celWs, "x".repeat(4097));
    assert.equal(celWs.fechado.codigo, 1009);
  } finally {
    globalThis.Response = origResponse;
  }
});
