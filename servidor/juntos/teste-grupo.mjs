// Testes do modulo "Escolher em grupo" em servidor/juntos (bilhete.js, grupologica.js, grupo.js, index.js).
// Node 22+:
//   node --test servidor/juntos/teste-grupo.mjs
import assert from "node:assert/strict";
import { register } from "node:module";
import test from "node:test";
import { assinar, conferir, assinarCompanion, conferirCompanion, assinarGrupo, conferirGrupo } from "./src/bilhete.js";
import { GrupoLogica, LIMITES_GRUPO, cartaCasaFiltro } from "./src/grupologica.js";

const SEGREDO = "segredo-grupo-teste-32-chars-ok!";
const SEGREDO_ANTIGO = "segredo-antigo-grupo-teste-32-ok";
const GRUPO_ID = "0123456789abcdef0123456789abcdef";
const SALA_ID = "fedcba9876543210fedcba9876543210";

const PILHA_TESTE = [
  {
    id: "arrival",
    imdb: "tt2543164",
    titulo: "A Chegada",
    ano: 2016,
    tipo: "filme",
    durMin: 116,
    durLabel: "1h56",
    generos: ["Ficção", "Drama"],
    climas: ["pra pensar"],
    poster: "https://img.test/arrival.jpg",
  },
  {
    id: "dune2",
    imdb: "tt15239678",
    titulo: "Duna: Parte Dois",
    ano: 2024,
    tipo: "filme",
    durMin: 166,
    durLabel: "2h46",
    generos: ["Ficção", "Drama"],
    climas: ["epico"],
    poster: "https://img.test/dune2.jpg",
  },
  {
    id: "br2049",
    imdb: "tt1856101",
    titulo: "Blade Runner 2049",
    ano: 2017,
    tipo: "filme",
    durMin: 164,
    durLabel: "2h44",
    generos: ["Ficção", "Suspense"],
    climas: ["pra pensar", "tenso"],
    poster: "https://img.test/br.jpg",
  },
  {
    id: "ruptura",
    imdb: "tt11280740",
    titulo: "Ruptura",
    ano: 2022,
    tipo: "serie",
    durMin: 50,
    durLabel: "2 temp.",
    generos: ["Suspense", "Ficção"],
    climas: ["tenso"],
    poster: "https://img.test/ruptura.jpg",
  },
];

const enviosPara = (out, para, tipo) =>
  out.envios.filter((e) => e.para === para && (!tipo || e.msg.t === tipo)).map((e) => e.msg);

function criarGrupo(pilha = PILHA_TESTE, opts = {}) {
  const rel = { t: 1_000_000 };
  const l = new GrupoLogica({ agora: () => rel.t, ...opts });
  const rAnf = l.conectar({
    tipo: "grupo",
    grupoId: GRUPO_ID,
    codigo: "619482",
    pessoa: "nuvio:anf:1",
    nome: "Henrique",
    papel: "anfitriao",
    exp: 9_999_999_999,
    cfg: { pilha },
  });
  assert.ok(rAnf.ok);
  return { l, rel, anfCx: rAnf.cx, andar: (ms) => { rel.t += ms; } };
}

test("bilhete.js: assinarGrupo e conferirGrupo validam campos obrigatorios e isolam tipos", async () => {
  const agora = 1_700_000_000;
  const bGrupo = await assinarGrupo(SEGREDO_ANTIGO, {
    tipo: "grupo",
    grupoId: GRUPO_ID,
    codigo: "619482",
    pessoa: "nuvio:u1:1",
    nome: "Henrique",
    papel: "anfitriao",
    exp: agora + 120,
    n: "nonce1",
  });

  // Nao confunde com sala nem companion
  assert.equal(await conferir([SEGREDO_ANTIGO], bGrupo, agora), null);
  assert.equal(await conferirCompanion([SEGREDO_ANTIGO], bGrupo, agora), null);
  assert.equal(await conferirGrupo([SEGREDO], bGrupo, agora), null);

  const ok = await conferirGrupo([SEGREDO, SEGREDO_ANTIGO], bGrupo, agora);
  assert.equal(ok.tipo, "grupo");
  assert.equal(ok.grupoId, GRUPO_ID);
  assert.equal(ok.codigo, "619482");
  assert.equal(ok.pessoa, "nuvio:u1:1");
  assert.equal(ok.nome, "Henrique");
  assert.equal(ok.papel, "anfitriao");

  // Convidado valido
  const bConv = await assinarGrupo(SEGREDO, {
    tipo: "grupo",
    grupoId: GRUPO_ID,
    codigo: "004210",
    pessoa: "conv:abc",
    nome: "",
    papel: "convidado",
    exp: agora + 3600,
  });
  const okConv = await conferirGrupo([SEGREDO], bConv, agora);
  assert.equal(okConv.papel, "convidado");
  assert.equal(okConv.codigo, "004210");

  // Expirado -> null
  assert.equal(await conferirGrupo([SEGREDO], bConv, agora + 3601), null);

  // Rejeicoes invalidas
  const casosRuins = [
    { tipo: "sala", grupoId: GRUPO_ID, codigo: "619482", pessoa: "p", nome: "N", papel: "anfitriao", exp: agora + 60 },
    { tipo: "grupo", grupoId: "curto", codigo: "619482", pessoa: "p", nome: "N", papel: "anfitriao", exp: agora + 60 },
    { tipo: "grupo", grupoId: GRUPO_ID, codigo: "ABC123", pessoa: "p", nome: "N", papel: "anfitriao", exp: agora + 60 },
    { tipo: "grupo", grupoId: GRUPO_ID, codigo: "12345", pessoa: "p", nome: "N", papel: "anfitriao", exp: agora + 60 },
    { tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "", nome: "N", papel: "anfitriao", exp: agora + 60 },
    { tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "p", nome: 123, papel: "anfitriao", exp: agora + 60 },
    { tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "p", nome: "N", papel: "admin", exp: agora + 60 },
    { tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "p", nome: "N", papel: "convidado" },
  ];
  for (const carga of casosRuins) {
    const b = await assinarGrupo(SEGREDO, carga);
    assert.equal(await conferirGrupo([SEGREDO], b, agora), null);
  }

  // Bilhete de Sala ou Companion nao passa em conferirGrupo
  const bSala = await assinar(SEGREDO, { sala: SALA_ID, pessoa: "p", nome: "N", papel: "anfitriao", exp: agora + 60 });
  assert.equal(await conferirGrupo([SEGREDO], bSala, agora), null);
  const bCel = await assinarCompanion(SEGREDO, {
    tipo: "cel", tvId: SALA_ID, celId: "c1", conta: "acc", escopo: "casa", exp: agora + 60,
  });
  assert.equal(await conferirGrupo([SEGREDO], bCel, agora), null);
});

test("GrupoLogica: filtros respeitam estado vazio sem repor filtrados e + sugerir titulo", () => {
  const { l, anfCx } = criarGrupo();

  // Convidado antes do anfitriao leva 4404 em nova instancia
  const lVazio = new GrupoLogica();
  assert.equal(
    lVazio.conectar({
      tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "conv:1", nome: "Ana", papel: "convidado",
    }).codigo,
    4404
  );

  // Filtro por series -> apenas Ruptura
  const rSer = l.mensagem(anfCx, { t: "filtros", tipo: "series" });
  const snapSer = enviosPara(rSer, "pessoa:nuvio:anf:1", "grupo")[0];
  assert.deepEqual(snapSer.pilha.map((c) => c.id), ["ruptura"]);

  // Combinacao impossivel (series + duracao longa + clima epico) -> pilha vazia SEM repor!
  const rVazio = l.mensagem(anfCx, { t: "filtros", tipo: "series", duracao: "longo", climas: ["epico"] });
  const snapVazio = enviosPara(rVazio, "pessoa:nuvio:anf:1", "grupo")[0];
  assert.equal(snapVazio.pilha.length, 0);
  assert.equal(snapVazio.pilhaTotalBase, 4);

  // Nao permite abrir votacao com pilha vazia
  const rAbreVazio = l.mensagem(anfCx, { t: "abrir_votacao" });
  assert.equal(enviosPara(rAbreVazio, "pessoa:nuvio:anf:1", "recusado")[0].motivo, "pilha_vazia");
  assert.equal(l.serializar().fase, "montando");

  // Sugerir titulo com filtro incompativel sem limparFiltros mantem fora da pilha ativa;
  // limparFiltros: true limpa filtros e inclui na pilha
  const rSug = l.mensagem(anfCx, {
    t: "sugerir_titulo",
    carta: {
      id: "interstellar",
      imdb: "tt0816692",
      titulo: "Interestelar",
      ano: 2014,
      tipo: "filme",
      durMin: 169,
      climas: ["epico"],
    },
    limparFiltros: true,
  });
  const snapSug = enviosPara(rSug, "pessoa:nuvio:anf:1", "grupo")[0];
  assert.equal(snapSug.pilha.length, 5);
  assert.ok(snapSug.pilha.some((c) => c.id === "interstellar"));
  assert.equal(cartaCasaFiltro(snapSug.pilha[0], snapSug.filtros), true);
});

test("GrupoLogica: votos secretos em montando/votando, teto estrito de 1 super-voto e desfazer", () => {
  const { l, anfCx } = criarGrupo(PILHA_TESTE.slice(0, 3));
  const rAna = l.conectar({
    tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "conv:ana", nome: "Ana", papel: "convidado",
  });
  assert.ok(rAna.ok);

  // Snapshot inicial na fase montando nao contem votos nem ranking
  const snapMont = l.snapshotPara("conv:ana");
  assert.equal(snapMont.fase, "montando");
  assert.equal(snapMont.ranking, undefined);
  assert.equal(JSON.stringify(snapMont).includes('"votos"'), false);

  l.mensagem(anfCx, { t: "abrir_votacao" });

  // Anfitriao vota super em arrival e tenta usar segundo super em dune2 -> recusado!
  const v1 = l.mensagem(anfCx, { t: "votar", cartaId: "arrival", voto: "super" });
  const snapAnaDurante = enviosPara(v1, "pessoa:conv:ana", "grupo")[0];
  assert.equal(snapAnaDurante.fase, "votando");
  assert.equal(snapAnaDurante.ranking, undefined);
  // Progresso mostra 1/3 para Henrique mas NUNCA revela votos dele para Ana
  assert.equal(snapAnaDurante.membros.find((m) => m.id === "nuvio:anf:1").respondidas, 1);
  assert.deepEqual(snapAnaDurante.meusVotos, {});
  assert.equal("votos" in snapAnaDurante, false);
  assert.equal(JSON.stringify(snapAnaDurante).includes("super"), false);

  const v2Rec = l.mensagem(anfCx, { t: "votar", cartaId: "dune2", voto: 2 });
  assert.equal(enviosPara(v2Rec, "pessoa:nuvio:anf:1", "recusado")[0].motivo, "super_voto_usado");

  // Desfaz o super-voto em arrival -> libera o super-voto para usar em dune2
  const desf = l.mensagem(anfCx, { t: "desfazer_voto" });
  assert.equal(enviosPara(desf, "pessoa:nuvio:anf:1", "grupo")[0].meuSuperVotoUsado, false);

  const v2Ok = l.mensagem(anfCx, { t: "votar", cartaId: "dune2", voto: "super" });
  assert.equal(enviosPara(v2Ok, "pessoa:nuvio:anf:1", "grupo")[0].meuSuperVotoUsado, true);
});

test("GrupoLogica: unanimidade/maioria vence -> match; empate -> desempate + sorteio deterministico travado", () => {
  // Caso 1: maioria/unanimidade (1+1 = 2 pts, 2 votos) ganha de (2+0 = 2 pts, 1 voto) -> match direto!
  {
    const { l, anfCx } = criarGrupo(PILHA_TESTE.slice(0, 2));
    const ana = l.conectar({
      tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "conv:ana", nome: "Ana", papel: "convidado",
    }).cx;
    l.mensagem(anfCx, { t: "abrir_votacao" });
    l.mensagem(anfCx, { t: "votar", cartaId: "arrival", voto: "super" }); // 2 pts
    l.mensagem(anfCx, { t: "votar", cartaId: "dune2", voto: "topo" });    // 1 pt
    l.mensagem(ana, { t: "votar", cartaId: "arrival", voto: "passo" });   // 0 pt (total arrival: 2 pts, 1 voto)
    const fim = l.mensagem(ana, { t: "votar", cartaId: "dune2", voto: "topo" }); // 1 pt (total dune2: 2 pts, 2 votos = unanimidade)
    const snap = enviosPara(fim, "pessoa:nuvio:anf:1", "grupo")[0];
    assert.equal(snap.fase, "match");
    assert.equal(snap.vencedor.id, "dune2");
    assert.equal(snap.ranking[0].votos.length, 2);
  }

  // Caso 2: empate absoluto (2 pts e 1 voto cada) -> desempate -> sorteio justo deterministico travado
  {
    const { l, anfCx } = criarGrupo(PILHA_TESTE.slice(0, 3), { aleatorio: () => 0.8 }); // sempre escolhe indice 1
    const ana = l.conectar({
      tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "conv:ana", nome: "Ana", papel: "convidado",
    }).cx;
    l.mensagem(anfCx, { t: "abrir_votacao" });
    l.mensagem(anfCx, { t: "votar", cartaId: "arrival", voto: "super" });
    l.mensagem(anfCx, { t: "votar", cartaId: "dune2", voto: "passo" });
    l.mensagem(anfCx, { t: "votar", cartaId: "br2049", voto: "topo" });

    l.mensagem(ana, { t: "votar", cartaId: "arrival", voto: "passo" });
    l.mensagem(ana, { t: "votar", cartaId: "dune2", voto: "super" });
    const emp = l.mensagem(ana, { t: "votar", cartaId: "br2049", voto: "passo" });

    const snapEmp = enviosPara(emp, "pessoa:nuvio:anf:1", "grupo")[0];
    assert.equal(snapEmp.fase, "desempate");
    assert.deepEqual(snapEmp.desempate.candidatos.map((c) => c.id), ["arrival", "dune2"]);

    // Voto de desempate empatado (1 x 1) mantem em desempate
    l.mensagem(anfCx, { t: "desempate_voto", cartaId: "arrival" });
    const dvAna = l.mensagem(ana, { t: "desempate_voto", cartaId: "dune2" });
    assert.equal(enviosPara(dvAna, "pessoa:nuvio:anf:1", "grupo")[0].fase, "desempate");

    // Sorteio justo travado: com aleatorio=0.8 escolhe indice 1 ("dune2")
    const s1 = l.mensagem(anfCx, { t: "sortear_desempate" });
    const snap1 = enviosPara(s1, "pessoa:nuvio:anf:1", "grupo")[0];
    assert.equal(snap1.fase, "match");
    assert.equal(snap1.vencedor.id, "dune2");
    assert.equal(snap1.desempate.sorteadoId, "dune2");

    // Mesmo mudando o callback aleatorio depois do sorteio, chamar de novo NAO alterna o resultado!
    l.aleatorio = () => 0.1;
    const s2 = l.mensagem(anfCx, { t: "sortear_desempate" });
    const snap2 = enviosPara(s2, "pessoa:nuvio:anf:1", "grupo")[0];
    assert.equal(snap2.vencedor.id, "dune2");
    assert.equal(snap2.desempate.sorteadoId, "dune2");
    const tentativaTroca = l.mensagem(anfCx, { t: "escolher_desempate", cartaId: "arrival" });
    assert.equal(enviosPara(tentativaTroca, "pessoa:nuvio:anf:1", "recusado")[0].motivo, "fase_invalida");
    assert.equal(l.snapshotPara("nuvio:anf:1").vencedor.id, "dune2");

    // Promover alternativa em "Tambem passaram perto" funciona na fase match
    assert.ok(snap2.alternativas.some((a) => a.cartaId === "arrival"));
    const prom = l.mensagem(anfCx, { t: "promover_alternativa", cartaId: "br2049" });
    const snapProm = enviosPara(prom, "pessoa:nuvio:anf:1", "grupo")[0];
    assert.equal(snapProm.vencedor.id, "br2049");

    // abrir_sala propaga EXATAMENTE o vencedor promovido/escolhido (ignora spoof no payload!)
    const abr = l.mensagem(anfCx, {
      t: "abrir_sala",
      salaId: SALA_ID,
      codigoSala: "K7M2QX",
      imdb: "tt9999999",
      titulo: "Spoof",
    });
    const salaMsg = enviosPara(abr, "*", "grupo_sala")[0];
    assert.equal(salaMsg.imdb, "tt1856101");
    assert.equal(salaMsg.titulo, "Blade Runner 2049");
    assert.equal(salaMsg.cartaId, "br2049");
    assert.equal(enviosPara(abr, "pessoa:nuvio:anf:1", "grupo")[0].fase, "sala");
  }
});

test("GrupoLogica: expiracao em 4h e nova rodada", () => {
  const { l, anfCx, andar } = criarGrupo(PILHA_TESTE.slice(0, 2));
  assert.equal(l.proximoAlarme(), 1_000_000 + LIMITES_GRUPO.expiraMs);
  l.mensagem(anfCx, { t: "nova_rodada" });
  assert.equal(l.serializar().rodada, 2);
  assert.equal(l.serializar().fase, "montando");

  andar(LIMITES_GRUPO.expiraMs - 1);
  assert.equal(l.alarme().envios.length, 0);
  andar(1);
  const fim = l.alarme();
  assert.equal(enviosPara(fim, "*", "grupo_fim")[0].motivo, "expirada");
  assert.equal(l.encerrada(), true);
  assert.equal(l.proximoAlarme(), 0);
});

test("GrupoLogica: permissoes de convidado, todos passam e sorteio deterministico sem callback", () => {
  const { l, anfCx } = criarGrupo(PILHA_TESTE.slice(0, 2), { semente: 42 });
  const ana = l.conectar({
    tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "conv:ana", nome: "Ana", papel: "convidado",
  }).cx;

  // Convidado nao pode mudar filtros, abrir votacao, encerrar ou abrir sala
  assert.equal(enviosPara(l.mensagem(ana, { t: "filtros", tipo: "series" }), "pessoa:conv:ana", "recusado")[0].motivo, "so_anfitriao");
  assert.equal(enviosPara(l.mensagem(ana, { t: "abrir_votacao" }), "pessoa:conv:ana", "recusado")[0].motivo, "so_anfitriao");
  assert.equal(enviosPara(l.mensagem(ana, { t: "encerrar" }), "pessoa:conv:ana", "recusado")[0].motivo, "so_anfitriao");

  // Convidado pode sugerir titulo na montagem
  const sug = l.mensagem(ana, { t: "sugerir_titulo", carta: { id: "sicario", imdb: "tt3397884", titulo: "Sicario" } });
  assert.equal(enviosPara(sug, "pessoa:nuvio:anf:1", "grupo")[0].pilha.length, 3);

  l.mensagem(anfCx, { t: "abrir_votacao" });
  // Todos dao passo -> match com vencedor null
  for (const cx of [anfCx, ana]) {
    l.mensagem(cx, { t: "votar", cartaId: "arrival", voto: "passo" });
    l.mensagem(cx, { t: "votar", cartaId: "dune2", voto: "passo" });
    l.mensagem(cx, { t: "votar", cartaId: "sicario", voto: "passo" });
  }
  const snapNinguem = l.snapshotPara("nuvio:anf:1");
  assert.equal(snapNinguem.fase, "match");
  assert.equal(snapNinguem.vencedor, null);
  assert.equal(enviosPara(l.mensagem(anfCx, { t: "abrir_sala" }), "pessoa:nuvio:anf:1", "recusado")[0].motivo, "sem_vencedor");

  // Nova rodada com sorteio deterministico puro (sem callback aleatorio) produz sempre o mesmo vencedor para mesma semente
  const rodarEmpate = (semente) => {
    const g = criarGrupo(PILHA_TESTE.slice(0, 2), { semente });
    const c = g.l.conectar({
      tipo: "grupo", grupoId: GRUPO_ID, codigo: "619482", pessoa: "conv:bob", nome: "Bob", papel: "convidado",
    }).cx;
    g.l.mensagem(g.anfCx, { t: "abrir_votacao" });
    g.l.mensagem(g.anfCx, { t: "votar", cartaId: "arrival", voto: "topo" });
    g.l.mensagem(g.anfCx, { t: "votar", cartaId: "dune2", voto: "passo" });
    g.l.mensagem(c, { t: "votar", cartaId: "arrival", voto: "passo" });
    g.l.mensagem(c, { t: "votar", cartaId: "dune2", voto: "topo" });
    g.l.mensagem(g.anfCx, { t: "sortear_desempate" });
    return g.l.snapshotPara("nuvio:anf:1").vencedor.id;
  };
  const r1 = rodarEmpate(12345);
  const r2 = rodarEmpate(12345);
  assert.equal(r1, r2);
  const resultados = new Set();
  for (let s = 1; s <= 20; s++) resultados.add(rodarEmpate(s));
  assert.equal(resultados.size, 2, "sementes diferentes cobrem os dois candidatos com equidade");
});

test("Grupo DO e index.js: hibernacao, auto-response ping, storage so quando muda, alarme 4h e rotas /grupo/ws e /g", async () => {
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
    constructor() { this[0] = new FakeSocket(); this[1] = new FakeSocket(); }
  };
  globalThis.WebSocketRequestResponsePair = class {
    constructor(req, res) { this.request = req; this.response = res; }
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
    const { Grupo } = await import("./src/grupo.js");
    const { default: worker } = await import("./src/index.js");

    const kv = new Map();
    let puts = 0;
    let alarme = null;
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
          deleteAll: async () => { kv.clear(); },
          getAlarm: async () => alarme,
          setAlarm: async (ts) => { alarme = ts; },
          deleteAlarm: async () => { alarme = null; },
        },
      };
    };

    const env = {
      SALA_SEGREDO: SEGREDO,
      REC_URL: "https://nuvio-recomendacoes.henriquef29.workers.dev",
      SALA: { idFromName: (n) => n, get: () => ({ fetch: async () => new Response("ok") }) },
      TV: { idFromName: (n) => n, get: () => ({ fetch: async () => new Response("ok") }) },
      GRUPO: {
        _inst: null,
        idFromName: (n) => n,
        get: () => ({
          fetch: async (req) => {
            if (!env.GRUPO._inst) env.GRUPO._inst = new Grupo(makeCtx(), env);
            return env.GRUPO._inst.fetch(req);
          },
        }),
      },
    };

    // Rotas /g e /g/:codigo servem PWA pronto para grupo com CSP segura
    const pagG = await worker.fetch(new Request("https://juntos.test/g/619-482"), env);
    assert.equal(pagG.status, 200);
    assert.match(pagG.headers.get("content-security-policy"), /connect-src 'self' wss: ws: https:\/\/nuvio-recomendacoes\.henriquef29\.workers\.dev/);
    const htmlG = await pagG.text();
    assert.match(htmlG, /const MODO_INICIAL = "grupo"/);
    assert.match(htmlG, /const CODIGO_URL = "619482"/);

    // /grupo/ws sem Upgrade -> 426; bilhete invalido -> 401
    assert.equal((await worker.fetch(new Request("https://juntos.test/grupo/ws?b=x"), env)).status, 426);
    assert.equal(
      (await worker.fetch(new Request("https://juntos.test/grupo/ws?b=x.y", { headers: { upgrade: "websocket" } }), env)).status,
      401
    );

    // Conecta anfitriao e convidado via worker -> Grupo DO
    const agora = Math.floor(Date.now() / 1000);
    const bAnf = await assinarGrupo(SEGREDO, {
      tipo: "grupo",
      grupoId: GRUPO_ID,
      codigo: "619482",
      pessoa: "nuvio:anf:1",
      nome: "Henrique",
      papel: "anfitriao",
      exp: agora + 300,
      cfg: { pilha: PILHA_TESTE.slice(0, 2) },
    });
    const rAnf = await worker.fetch(
      new Request(`https://juntos.test/grupo/ws?b=${encodeURIComponent(bAnf)}`, { headers: { upgrade: "websocket" } }),
      env
    );
    assert.equal(rAnf.wsStatus, 101);
    assert.equal(env.GRUPO._inst.ctx._getAuto().request, '{"t":"ping"}');
    assert.equal(env.GRUPO._inst.ctx._getAuto().response, '{"t":"pong"}');
    assert.ok(alarme > Date.now() + 3.5 * 3600 * 1000);

    const bConv = await assinarGrupo(SEGREDO, {
      tipo: "grupo",
      grupoId: GRUPO_ID,
      codigo: "619482",
      pessoa: "conv:ana",
      nome: "Ana",
      papel: "convidado",
      exp: agora + 3600,
    });
    await worker.fetch(
      new Request(`https://juntos.test/grupo/ws?b=${encodeURIComponent(bConv)}`, { headers: { upgrade: "websocket" } }),
      env
    );

    const anfWs = sockets.find((s) => s.tags.includes("p:nuvio:anf:1"));
    const anaWs = sockets.find((s) => s.tags.includes("p:conv:ana"));
    const putsAntes = puts;

    // Ping nao grava em storage
    await env.GRUPO._inst.webSocketMessage(anaWs, JSON.stringify({ t: "ping", c: 99 }));
    assert.equal(puts, putsAntes);

    // Abre votacao e vota apos simular despertar da hibernacao
    await env.GRUPO._inst.webSocketMessage(anfWs, JSON.stringify({ t: "abrir_votacao" }));
    assert.ok(puts > putsAntes);

    const grupoHibernado = new Grupo(makeCtx(), env);
    await new Promise((r) => setTimeout(r, 10));
    await grupoHibernado.webSocketMessage(anfWs, JSON.stringify({ t: "votar", cartaId: "arrival", voto: "super" }));
    await grupoHibernado.webSocketMessage(anfWs, JSON.stringify({ t: "votar", cartaId: "dune2", voto: "passo" }));
    // Ana ve snapshot secreto enquanto vota
    assert.equal(anaWs.enviados.at(-1).fase, "votando");
    assert.equal(anaWs.enviados.at(-1).ranking, undefined);

    await grupoHibernado.webSocketMessage(anaWs, JSON.stringify({ t: "votar", cartaId: "arrival", voto: "topo" }));
    await grupoHibernado.webSocketMessage(anaWs, JSON.stringify({ t: "votar", cartaId: "dune2", voto: "passo" }));

    assert.equal(anfWs.enviados.at(-1).fase, "match");
    assert.equal(anfWs.enviados.at(-1).vencedor.id, "arrival");

    await grupoHibernado.webSocketMessage(anfWs, JSON.stringify({ t: "abrir_sala", salaId: SALA_ID, codigoSala: "K7M2QX" }));
    assert.equal(anaWs.enviados.some((m) => m.t === "grupo_sala" && m.imdb === "tt2543164"), true);
  } finally {
    globalThis.Response = origResponse;
  }
});
