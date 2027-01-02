// Regra da sala (src/logica.js) com relogio falso, sem Cloudflare. Rapido:
//   node --test servidor/juntos/teste-logica.mjs
import assert from "node:assert/strict";
import test from "node:test";
import { SalaLogica, LIMITES, limparImpressao } from "./src/logica.js";

const SALA = "0123456789abcdef0123456789abcdef";
let nn = 0;
const bil = (pessoa, papel = "convidado", extra = {}) =>
  ({ v: 1, sala: SALA, pessoa, nome: pessoa.toUpperCase(), av: "", papel, exp: 9e9, n: "n" + ++nn, ...extra });
const anf = (extra = {}) => bil("h", "anfitriao", { cfg: { ep: "tt1", titulo: "Duna", imp: { hash: "a".repeat(40), idx: 0 },
  codigo: "K7M2QX", ...extra } });

function sala(max = 5) {
  const rel = { t: 1_000_000 };
  const l = new SalaLogica({ agora: () => rel.t, max });
  return { l, rel, andar: (ms) => { rel.t += ms; } };
}
const msgs = (out, tipo, para) => out.envios.filter((e) => e.msg.t === tipo && (!para || e.para === para)).map((e) => e.msg);
const ultimaSala = (out) => msgs(out, "sala").at(-1);
const tv = (p) => ({ pessoa: p, papel: "tv" });

function tres() {
  const x = sala();
  assert.ok(x.l.conectar(anf()).ok);
  assert.ok(x.l.conectar(bil("r")).ok);
  assert.ok(x.l.conectar(bil("f")).ok);
  for (const p of ["h", "r", "f"]) x.l.mensagem(tv(p), { t: "estado", st: "pronto" });
  return x;
}

test("sala so nasce do anfitriao; convidado antes recebe 4404; bilhete reusado e recusado", () => {
  const { l } = sala();
  assert.equal(l.conectar(bil("r")).codigo, 4404);
  const b = anf();
  const r = l.conectar(b);
  assert.ok(r.ok);
  assert.equal(ultimaSala(r).rel.estado, "lobby");
  assert.equal(ultimaSala(r).cfg.titulo, "Duna");
  assert.equal(l.conectar(b).codigo, 4401);
});

test("impressao: so os campos permitidos, nada de URL", () => {
  const i = limparImpressao({ hash: "A".repeat(40), idx: 2, url: "https://rd/x", arquivo: "https://x/y.mkv",
    bytes: 123.7, binge: "torrentio|1080p", durMs: 5000, chave: "seg" });
  assert.deepEqual(i, { hash: "a".repeat(40), idx: 2, bytes: 123, binge: "torrentio|1080p", durMs: 5000 });
});

test("comecar: host schedules the three-second lobby countdown and increments seq", () => {
  const x = tres();
  x.l.mensagem(tv("r"), { t: "ola", plat: "wgt", nivel: "B", rtt: 450 });
  const seq0 = x.l.s.rel.seq;
  const out = x.l.mensagem(tv("h"), { t: "cmd", op: "comecar", seqBase: seq0 });
  const s = ultimaSala(out);
  assert.equal(s.rel.estado, "tocando");
  assert.equal(s.rel.t0, x.rel.t + 3000);
  // a TV que demora 1,4 s de um seek ate tocar empurra a folga
  x.l.mensagem(tv("h"), { t: "estado", st: "tocando", prep: 1400 });
  assert.equal(x.l.lead(), 1550);
  assert.equal(s.seq, seq0 + 1);
  assert.equal(s.rel.autor, "h");
  // Quem entra no meio extrapola pelo mesmo par (o bug #8579 do Jellyfin).
  x.andar(3000 + 61_500);
  assert.equal(x.l.posAlvo(), 61.5);
  const e = x.l.conectar(bil("d"));
  const sd = ultimaSala(e);
  assert.equal(sd.rel.pos0 + (sd.s - sd.rel.t0) / 1000, 61.5);
  assert.ok(sd.membros.find((m) => m.id === "d").alc, "quem entra no meio comeca alcancando");
});

test("pausa cai no quadro de quem apertou (se perto) e o seqBase velho e descartado", () => {
  const x = tres();
  x.l.mensagem(tv("h"), { t: "cmd", op: "comecar" });
  x.andar(13_000);
  const p = ultimaSala(x.l.mensagem(tv("r"), { t: "cmd", op: "pausa", pos: 9.8, seqBase: x.l.s.rel.seq }));
  assert.equal(p.rel.estado, "pausado");
  assert.equal(p.rel.pos0, 9.8);
  // longe demais do relogio: vale o relogio
  x.l.mensagem(tv("r"), { t: "cmd", op: "play" });
  x.andar(5000);
  const alvo = x.l.posAlvo();
  const p2 = ultimaSala(x.l.mensagem(tv("f"), { t: "cmd", op: "pausa", pos: alvo + 30 }));
  assert.equal(p2.rel.pos0, alvo);
  // tres mudancas em menos de 1 s e um comando que viu o seq de antes delas
  const base = x.l.s.rel.seq;
  x.l.mensagem(tv("h"), { t: "cmd", op: "play" });
  x.l.mensagem(tv("h"), { t: "cmd", op: "seek", pos: 100 });
  x.l.mensagem(tv("h"), { t: "cmd", op: "seek", pos: 120 });
  const v = x.l.mensagem(tv("r"), { t: "cmd", op: "pausa", seqBase: base });
  assert.equal(msgs(v, "recusado")[0].k, "velho");
  assert.equal(x.l.s.rel.estado, "tocando");
  // depois de 1 s o mesmo seqBase passa (ultimo vence)
  x.andar(1100);
  x.l.mensagem(tv("r"), { t: "cmd", op: "pausa", seqBase: base });
  assert.equal(x.l.s.rel.estado, "pausado");
});

test("seek tocando reagenda t0 e informa o delta (aviso 'voltou 30 s')", () => {
  const x = tres();
  x.l.mensagem(tv("h"), { t: "cmd", op: "comecar" });
  x.andar(63_000);
  const s = ultimaSala(x.l.mensagem(tv("f"), { t: "cmd", op: "seek", pos: 30 }));
  assert.equal(s.rel.pos0, 30);
  assert.equal(s.rel.delta, -30);
  assert.equal(s.rel.op, "seek");
  assert.ok(s.rel.t0 > x.rel.t);
});

test("trava do anfitriao: convidado recebe so_anfitriao; pedir pausa chega ao anfitriao", () => {
  const x = tres();
  x.l.mensagem(tv("h"), { t: "cmd", op: "controle", valor: "anfitriao" });
  const r = x.l.mensagem(tv("r"), { t: "cmd", op: "comecar" });
  assert.equal(msgs(r, "recusado")[0].k, "so_anfitriao");
  assert.equal(x.l.s.rel.estado, "lobby");
  const pp = x.l.mensagem(tv("r"), { t: "pedir", k: "pausa" });
  assert.deepEqual(pp.envios[0], { para: "pessoa:h", msg: { t: "pedir", k: "pausa", de: "r" } });
  // convidado nao pode encerrar nem trocar a trava
  assert.equal(msgs(x.l.mensagem(tv("r"), { t: "cmd", op: "encerrar" }), "recusado")[0].k, "so_anfitriao");
  x.l.mensagem(tv("r"), { t: "cmd", op: "controle", valor: "todos" });
  assert.equal(x.l.s.controle, "anfitriao");
});

test("carregando > 3 s vira esperando (todos param no mesmo quadro); voltar a pronto retoma agendado", () => {
  const x = tres();
  x.l.mensagem(tv("h"), { t: "cmd", op: "comecar" });
  x.andar(23_000);
  x.l.mensagem(tv("f"), { t: "estado", st: "carregando", pct: 40 });
  x.andar(2000);
  assert.equal(x.l.alarme().envios.length, 0, "travada curta nao para ninguem");
  assert.equal(x.l.proximoAlarme(), x.rel.t + 1000);
  x.andar(1000);
  const a = x.l.alarme();
  const s = ultimaSala(a);
  assert.equal(s.rel.estado, "esperando");
  assert.equal(s.rel.pos0, 23);
  assert.deepEqual(s.rel.esperando, ["f"]);
  assert.equal(msgs(a, "aviso")[0].k, "esperando");
  x.andar(4000);
  const r = ultimaSala(x.l.mensagem(tv("f"), { t: "estado", st: "pronto" }));
  assert.equal(r.rel.estado, "tocando");
  assert.equal(r.rel.pos0, 23);
  assert.equal(r.rel.t0, x.rel.t + 600);
});

test("prazo de 20 s: quem trava vira alcancando e a sala segue; teto de 2 esperas em 10 min", () => {
  const x = tres();
  x.l.mensagem(tv("h"), { t: "cmd", op: "comecar" });
  x.andar(10_000);
  x.l.mensagem(tv("f"), { t: "estado", st: "carregando" });
  x.andar(3000); x.l.alarme();
  assert.equal(x.l.s.rel.estado, "esperando");
  x.andar(20_000);
  const a = x.l.alarme();
  assert.equal(x.l.s.rel.estado, "tocando");
  assert.equal(msgs(a, "aviso").at(-1).k, "seguindo");
  assert.ok(x.l.s.membros.f.alc);
  // alcancando nao trava a sala
  x.l.mensagem(tv("f"), { t: "estado", st: "carregando" });
  x.andar(5000); x.l.alarme();
  assert.equal(x.l.s.rel.estado, "tocando");
  // 30 s estavel tocando: volta ao normal
  x.l.mensagem(tv("f"), { t: "estado", st: "tocando" });
  x.andar(30_000); x.l.alarme();
  assert.equal(x.l.s.membros.f.alc, false);
  // segunda espera (ainda dentro dos 10 min) e retomada
  x.l.mensagem(tv("f"), { t: "estado", st: "carregando" });
  x.andar(3000); x.l.alarme();
  assert.equal(x.l.s.rel.estado, "esperando");
  x.l.mensagem(tv("f"), { t: "estado", st: "pronto" });
  // terceira: alcancando direto, ninguem para
  x.l.mensagem(tv("f"), { t: "estado", st: "tocando" });
  x.l.mensagem(tv("f"), { t: "estado", st: "carregando" });
  x.andar(3000);
  const t3 = x.l.alarme();
  assert.equal(x.l.s.rel.estado, "tocando");
  assert.ok(x.l.s.membros.f.alc);
  assert.equal(msgs(t3, "aviso")[0].k, "seguindo");
});

test("comecar com alguem carregando: ele entra alcancando", () => {
  const x = sala();
  x.l.conectar(anf()); x.l.conectar(bil("r"));
  x.l.mensagem(tv("h"), { t: "estado", st: "pronto" });
  x.l.mensagem(tv("r"), { t: "estado", st: "carregando", pct: 10 });
  x.l.mensagem(tv("h"), { t: "cmd", op: "comecar" });
  assert.ok(x.l.s.membros.r.alc);
  assert.ok(!x.l.s.membros.h.alc);
});

test("anfitriao cai: 30 s depois o proximo que entrou controla; sair passa na hora", () => {
  const x = tres();
  x.l.desconectar(tv("h"));
  x.andar(29_000);
  assert.equal(x.l.alarme().envios.length, 0);
  x.andar(1000);
  const a = x.l.alarme();
  assert.deepEqual(msgs(a, "aviso")[0], { t: "aviso", k: "anfitriao", quem: "r" });
  assert.equal(x.l.s.anf, "r");
  const s = x.l.mensagem(tv("r"), { t: "sair" });
  assert.equal(x.l.s.anf, "f");
  assert.ok(!x.l.s.membros.r);
  assert.ok(s.fechar.some((f) => f.para === "pessoa:r"));
});

test("sala cheia: a 6a TV recebe 4409; celular nao conta", () => {
  const x = sala(5);
  x.l.conectar(anf());
  for (const p of ["a", "b", "c", "d"]) assert.ok(x.l.conectar(bil(p)).ok);
  assert.ok(x.l.conectar(bil("a", "celular")).ok);
  assert.equal(x.l.conectar(bil("e")).codigo, 4409);
  // quem ja esta reconecta mesmo cheia
  assert.ok(x.l.conectar(bil("b")).ok);
});

test("entrada por codigo sem amizade: pedido ao anfitriao, aceitar e reconectar", () => {
  const x = sala();
  x.l.conectar(anf());
  const p = x.l.conectar(bil("z", "convidado", { pend: 1 }));
  assert.ok(p.cx.pend);
  assert.deepEqual(msgs(p, "pedido", "tv:h")[0].quem, { id: "z", nome: "Z", av: "" });
  assert.equal(x.l.mensagem(p.cx, { t: "cmd", op: "comecar" }).envios.length, 0);
  const ac = x.l.mensagem(tv("h"), { t: "aceitar", quem: "z", ok: 1 });
  assert.equal(ac.fechar[0].codigo, 4100);
  x.l.desconectar(p.cx);
  const de = x.l.conectar(bil("z", "convidado", { pend: 1 }));
  assert.ok(de.ok && !de.cx.pend);
  assert.ok(x.l.s.membros.z);
  // recusar fecha com 4403
  const q = x.l.conectar(bil("w", "convidado", { pend: 1 }));
  const rc = x.l.mensagem(tv("h"), { t: "aceitar", quem: "w", ok: 0 });
  assert.equal(rc.fechar[0].codigo, 4403);
  x.l.desconectar(q.cx);
  assert.ok(!x.l.s.pend.w);
});

test("reacoes: so chaves conhecidas, 1 a cada 2 s; chat do celular liberado ou da TV; infantil sem chat", () => {
  const x = tres();
  assert.equal(x.l.mensagem(tv("r"), { t: "reacao", k: "risada" }).envios[0].msg.k, "risada");
  assert.equal(x.l.mensagem(tv("r"), { t: "reacao", k: "coracao" }).envios.length, 0);
  x.andar(2000);
  assert.equal(x.l.mensagem(tv("r"), { t: "reacao", k: "<script>" }).envios.length, 0);
  assert.equal(x.l.mensagem(tv("r"), { t: "frase", k: "ja_volto" }).envios[0].msg.k, "ja_volto");
  // chat digitado na TV: vai para todos, marcado; no perfil infantil, nao
  assert.equal(x.l.snapshot().tvchat, 1);
  assert.deepEqual(msgs(x.l.mensagem(tv("r"), { t: "chat", txt: " oi " }), "chat").map((m) => [m.de, m.txt, m.tv]), [["r", "oi", 1]]);
  assert.equal(x.l.mensagem(tv("r"), { t: "chat", txt: "de novo" }).envios.length, 0, "1 por segundo");
  x.l.s.membros.f.inf = 1;
  assert.equal(x.l.mensagem(tv("f"), { t: "chat", txt: "oi" }).envios.length, 0);
  assert.equal(x.l.mensagem(tv("f"), { t: "digitando" }).envios.length, 0);
  x.l.s.membros.f.inf = 0;
  // "escrevendo": so o sinal, 1 a cada 1,5 s
  assert.deepEqual(msgs(x.l.mensagem(tv("r"), { t: "digitando" }), "digitando"), [{ t: "digitando", de: "r" }]);
  assert.equal(x.l.mensagem(tv("r"), { t: "digitando" }).envios.length, 0);
  x.andar(1500);
  x.l.conectar(bil("r", "celular", { chat: 1 }), { chaveCelular: "k1" });
  x.l.conectar(bil("f", "celular", { chat: 0 }), { chaveCelular: "k2" });
  const c = x.l.mensagem({ pessoa: "r", papel: "cel" }, { t: "chat", txt: "  oi\u0000 gente " + "x".repeat(300) });
  assert.equal(c.envios[0].msg.txt.length, 200);
  assert.ok(c.envios[0].msg.txt.startsWith("oi  gente"));
  assert.equal(x.l.mensagem({ pessoa: "f", papel: "cel" }, { t: "chat", txt: "oi" }).envios.length, 0);
  // celular de quem nao esta na sala
  assert.equal(x.l.conectar(bil("q", "celular")).codigo, 4403);
});

test("proximo episodio: lobby com mini-barreira de 15 s; todos prontos comeca antes", () => {
  const x = tres();
  x.l.mensagem(tv("h"), { t: "cmd", op: "comecar" });
  x.andar(5000);
  const p = ultimaSala(x.l.mensagem(tv("r"), { t: "cmd", op: "proximo", ep: "tt1:1:2" }));
  assert.equal(p.rel.estado, "lobby");
  assert.equal(p.rel.ep, "tt1:1:2");
  assert.equal(p.rel.auto, x.rel.t + LIMITES.autoProximoMs);
  for (const q of ["h", "r"]) x.l.mensagem(tv(q), { t: "estado", st: "pronto" });
  assert.equal(x.l.s.rel.estado, "lobby");
  const ult = x.l.mensagem(tv("f"), { t: "estado", st: "pronto" });
  assert.equal(ultimaSala(ult).rel.estado, "tocando");
  // e sem todos prontos, o prazo de 15 s comeca sozinho
  x.l.mensagem(tv("r"), { t: "cmd", op: "proximo", ep: "tt1:1:3" });
  x.l.mensagem(tv("h"), { t: "estado", st: "pronto" });
  x.andar(LIMITES.autoProximoMs);
  x.l.alarme();
  assert.equal(x.l.s.rel.estado, "tocando");
  assert.ok(x.l.s.membros.f.alc);
});

test("vazia 10 min encerra e deixa so a lapide; encerrar pelo anfitriao; sem renascer", () => {
  const x = tres();
  for (const p of ["h", "r", "f"]) x.l.desconectar(tv(p));
  x.andar(LIMITES.vaziaMs);
  const a = x.l.alarme();
  assert.equal(msgs(a, "fim")[0].motivo, "vazia");
  assert.deepEqual(Object.keys(x.l.serializar()).sort(), ["fim", "motivo", "sala"]);
  assert.equal(x.l.conectar(anf()).codigo, 4410);
  const y = tres();
  const e = y.l.mensagem(tv("h"), { t: "cmd", op: "encerrar" });
  assert.equal(msgs(e, "fim")[0].motivo, "anfitriao");
  assert.ok(y.l.encerrada());
});

test("QR do celular: codigo curto de uso unico e 10 min; crianca sem chat; so membro", () => {
  const x = tres();
  const r = x.l.mensagem(tv("r"), { t: "celular", chat: 1 });
  const c = r.envios[0].msg.codigo;
  assert.match(c, /^[0-9A-HJKMNP-TV-Z]{8}$/);
  assert.equal(("https://nuvio-juntos.henriquef29.workers.dev/j/" + "0".repeat(32) + c).length < 134, true);
  assert.equal(x.l.mensagem(tv("r"), { t: "celular", chat: 1 }).envios.length, 0, "1 a cada 3 s");
  const b = x.l.resgatarCelular(c);
  assert.deepEqual([b.pessoa, b.papel, b.chat], ["r", "celular", 1]);
  assert.equal(x.l.resgatarCelular(c), null, "uso unico");
  x.andar(3000);
  const c2 = x.l.mensagem(tv("r"), { t: "celular", chat: 1 }).envios[0].msg.codigo;
  x.andar(LIMITES.celularMs + 1);
  assert.equal(x.l.resgatarCelular(c2), null, "vencido");
  const k = x.l.conectar(bil("k", "convidado", { inf: 1 }));
  assert.ok(k.ok);
  const ck = x.l.mensagem(tv("k"), { t: "celular", chat: 1 }).envios[0].msg.codigo;
  assert.equal(x.l.resgatarCelular(ck).chat, 0, "perfil infantil: chat desligado");
});

test("pareamento persiste na sala sem confundir o celular offline com um socket ativo", () => {
  const { l } = tres();
  const pedido = l.mensagem(tv("h"), { t: "celular", chat: 1, gen: 42 });
  const [qr] = msgs(pedido, "celular", "tv:h");
  assert.equal(qr.gen, 42);
  const primeira = l.conectar(l.resgatarCelular(qr.codigo), { chaveCelular: "chave-de-teste" });
  assert.ok(primeira.ok);
  const host = () => l.snapshot().membros.find((m) => m.id === "h");
  assert.equal(host().celOn, true);
  assert.equal(host().cel, true);
  const [offline] = msgs(l.desconectar(primeira.cx), "membro");
  assert.equal(offline.cel, true);
  assert.equal(offline.celOn, false);
  assert.ok(!JSON.stringify(l.snapshot()).includes("chave-de-teste"));
  l.restaurar(structuredClone(l.serializar()));
  assert.equal(host().cel, true);
  assert.equal(host().celOn, false);
  const r = l.conectar({ pessoa: "h", papel: "celular", chat: 1, sala: SALA }, { chaveCelular: "chave-de-teste" });
  assert.ok(r.ok);
  assert.deepEqual(r.fechar, []);
  assert.equal(host().celOn, true);
  const troca = l.conectar({ pessoa: "h", papel: "celular", sala: SALA }, { chaveCelular: "nova" });
  assert.deepEqual(troca.fechar, [{ para: "cel:h", codigo: 4001, motivo: "substituido" }]);
});

test("salas antigas recuperam presença e pareamento sem expor a chave", () => {
  const { l } = tres();
  const s = structuredClone(l.serializar());
  for (const membro of Object.values(s.membros)) delete membro.celOn;
  Object.assign(s.membros.h, { cel: false, celK: "salva" });
  Object.assign(s.membros.r, { cel: true, celK: "ativa" });
  l.restaurar(s);
  const membros = l.snapshot().membros;
  assert.deepEqual(membros.map((m) => [!!m.cel, !!m.celOn]), [[true, false], [true, true], [false, false]]);
  assert.ok(membros.every((m) => !("celK" in m)));
});

test("rajada de comandos: mais de 5 por segundo e recusada", () => {
  const x = tres();
  let recusados = 0;
  for (let i = 0; i < 8; i++)
    recusados += msgs(x.l.mensagem(tv("r"), { t: "cmd", op: "seek", pos: i }), "recusado").length;
  assert.equal(recusados, 3);
});

test("proximo: limpa imp ao trocar episodio sem titulo novo e aceita imp limpa opcional", () => {
  const x = sala();
  assert.ok(x.l.conectar(bil("h", "anfitriao", {
    cfg: { ep: "tt1:1:1", titulo: "Serie", imp: { hash: "a".repeat(40), idx: 0, durMs: 2700000 }, codigo: "K7M2QX" },
  })).ok);
  assert.ok(x.l.conectar(bil("r")).ok);
  const p1 = ultimaSala(x.l.mensagem(tv("h"), { t: "cmd", op: "proximo", ep: "tt1:1:2" }));
  assert.equal(p1.rel.ep, "tt1:1:2");
  assert.deepEqual(p1.cfg.imp, {});
  assert.equal(p1.cfg.titulo, "Serie");
  const p2 = ultimaSala(x.l.mensagem(tv("h"), {
    t: "cmd",
    op: "proximo",
    ep: "tt1:1:3",
    imp: { hash: "B".repeat(40), idx: 2, durMs: 3100000, url: "https://leak.invalid/file.mkv" },
  }));
  assert.equal(p2.rel.ep, "tt1:1:3");
  assert.deepEqual(p2.cfg.imp, { hash: "b".repeat(40), idx: 2, durMs: 3100000 });
});

test("espera: anfitriao alterna entre 10, 20 e 60 s e o prazo respeita o valor", () => {
  const x = tres();
  x.l.mensagem(tv("h"), { t: "cmd", op: "comecar" });
  x.andar(3000);
  assert.equal(ultimaSala(x.l.mensagem(tv("h"), { t: "cmd", op: "espera", valor: 60 })).cfg.espera, 60);
  assert.equal(ultimaSala(x.l.mensagem(tv("h"), { t: "cmd", op: "espera", valor: 10 })).cfg.espera, 10);
  // convidado nao pode mudar espera nem valor fora de 10/20/60
  assert.equal(msgs(x.l.mensagem(tv("r"), { t: "cmd", op: "espera", valor: 60 }), "recusado")[0].k, "so_anfitriao");
  assert.equal(x.l.s.cfg.espera, 10);
  x.l.mensagem(tv("h"), { t: "cmd", op: "espera", valor: 25 });
  assert.equal(x.l.s.cfg.espera, 10);
  // espera efetivamente dispara em 10 s (nao 20 s)
  x.l.mensagem(tv("f"), { t: "estado", st: "carregando", pct: 20 });
  x.andar(LIMITES.carregandoMs + 1);
  x.l.alarme();
  assert.equal(x.l.s.rel.estado, "esperando");
  x.andar(10_000);
  x.l.alarme();
  assert.equal(x.l.s.rel.estado, "tocando");
});

test("ola: aceita plataforma windows", () => {
  const x = tres();
  const out = x.l.mensagem(tv("r"), { t: "ola", plat: "windows", nivel: "A", rtt: 30 });
  const m = out.envios.find((e) => e.msg.t === "membro")?.msg;
  assert.equal(m.plat, "windows");
  assert.equal(ultimaSala(out).membros.find((it) => it.id === "r").plat, "windows");
});


test("catalogo novo da regua: fogo, festa, curtir, que_cena e volta_10s chegam a sala", () => {
  const x = tres();
  for (const k of ["fogo", "festa", "curtir"]) {
    const out = x.l.mensagem(tv("h"), { t: "reacao", k });
    assert.deepEqual(msgs(out, "reacao", "*"), [{ t: "reacao", de: "h", k }]);
    x.andar(LIMITES.reacaoMs + 1);
  }
  for (const k of ["que_cena", "volta_10s"]) {
    const out = x.l.mensagem(tv("r"), { t: "frase", k });
    assert.deepEqual(msgs(out, "frase", "*"), [{ t: "frase", de: "r", k }]);
    x.andar(LIMITES.reacaoMs + 1);
  }
});

test("moderar: anfitriao passa controle ao alvo e remove membro com TV e celular", () => {
  const x = tres();
  const pas = x.l.mensagem(tv("h"), { t: "moderar", acao: "anfitriao", quem: "r" });
  assert.equal(x.l.s.anf, "r");
  assert.deepEqual(msgs(pas, "aviso", "*")[0], { t: "aviso", k: "anfitriao", quem: "r" });
  assert.equal(ultimaSala(pas).membros.find((m) => m.id === "r").anf, true);
  assert.equal(ultimaSala(pas).membros.find((m) => m.id === "h").anf, false);

  // Quem deixou de ser anfitriao nao modera mais.
  const neg = x.l.mensagem(tv("h"), { t: "moderar", acao: "remover", quem: "f" });
  assert.equal(neg.envios.length, 0);
  assert.ok(x.l.s.membros.f);

  const rem = x.l.mensagem(tv("r"), { t: "moderar", acao: "remover", quem: "f" });
  assert.ok(!x.l.s.membros.f);
  assert.deepEqual(msgs(rem, "aviso", "*")[0], { t: "aviso", k: "saiu", quem: "f", nome: "F" });
  assert.ok(rem.fechar.some((f) => f.para === "pessoa:f" && f.codigo === 4403 && f.motivo === "removido"));
  assert.ok(!ultimaSala(rem).membros.some((m) => m.id === "f"));

  // O anfitriao nao remove a si mesmo nem passa controle para ausente.
  assert.equal(x.l.mensagem(tv("r"), { t: "moderar", acao: "remover", quem: "r" }).envios.length, 0);
  x.l.desconectar(tv("h"));
  assert.equal(x.l.mensagem(tv("r"), { t: "moderar", acao: "anfitriao", quem: "h" }).envios.length, 0);
  assert.equal(x.l.s.anf, "r");
});

test("titulo trocado a mao (espera): a sala nao comeca sozinha", () => {
  const x = tres();
  x.l.mensagem(tv("h"), { t: "cmd", op: "comecar" });
  x.andar(5000);
  const p = ultimaSala(x.l.mensagem(tv("h"), { t: "cmd", op: "proximo", ep: "tt2", espera: 1 }));
  assert.equal(p.rel.estado, "lobby");
  assert.ok(!p.rel.auto);
  for (const q of ["h", "r", "f"]) x.l.mensagem(tv(q), { t: "estado", st: "pronto" });
  x.andar(LIMITES.autoProximoMs);
  x.l.alarme();
  assert.equal(x.l.s.rel.estado, "lobby");
});

test("troca manual negocia suporte, confirma pedido e rejeita disputa da mesma sequencia", () => {
  const x = tres();
  const s = x.l.snapshot();
  assert.equal(s.trocaManual, 1);
  const cmd = { t: "cmd", op: "trocarTitulo", pedido: 7, seqBase: s.seq, ep: "tt2:1:3" };
  const p = ultimaSala(x.l.mensagem(tv("h"), cmd));
  assert.equal(p.pedidoTitulo, 7);
  assert.equal(p.seq, s.seq + 1);
  assert.equal(p.rel.autor, "h");
  assert.equal(p.rel.ep, cmd.ep);
  assert.equal(p.rel.estado, "lobby");
  assert.ok(!p.rel.auto);
  assert.ok(!x.l.snapshot().pedidoTitulo);
  const disputa = x.l.mensagem(tv("r"), { ...cmd, pedido: 8, ep: "tt3" });
  assert.equal(msgs(disputa, "recusado")[0].pedidoTitulo, 8);
  x.andar(LIMITES.autoProximoMs + 100);
  x.l.alarme();
  assert.equal(x.l.s.rel.estado, "lobby");
  assert.equal(x.l.s.rel.ep, cmd.ep);
});

test("seek preserva a troca manual no retrato, sem repetir a confirmacao", () => {
  const { l } = tres();
  const cmd = { t: "cmd", op: "trocarTitulo", pedido: 1, seqBase: l.snapshot().seq, ep: "tt2" };
  const troca = ultimaSala(l.mensagem(tv("h"), cmd));
  l.desconectar(tv("h"));
  l.mensagem(tv("r"), { t: "cmd", op: "seek", pos: 5 });
  const nova = sala().l;
  nova.restaurar(JSON.parse(JSON.stringify(l.s)));
  assert.ok(nova.conectar(anf()).ok);
  const s = nova.snapshot();
  assert.equal(s.seq, troca.seq + 1);
  assert.equal(s.rel.op, "seek");
  assert.equal(s.rel.autor, "r");
  assert.equal(s.rel.pos0, 5);
  assert.equal(s.rel.seqTroca, troca.seq);
  assert.equal(s.rel.autorTroca, "h");
  assert.equal(s.rel.idTroca, cmd.pedido);
  assert.equal(s.pedidoTitulo, undefined);
  const outra = ultimaSala(nova.mensagem(tv("r"), { ...cmd, seqBase: s.seq, ep: "tt3" }));
  assert.equal(outra.rel.autorTroca, "r");
  assert.equal(outra.rel.seqTroca, outra.seq);
  const proximo = ultimaSala(nova.mensagem(tv("h"), { t: "cmd", op: "proximo", ep: "tt2" }));
  assert.equal(proximo.rel.seqTroca, undefined);
  assert.equal(proximo.rel.autorTroca, undefined);
  assert.equal(proximo.rel.idTroca, undefined);
});

test("troca manual recusa falta de permissao e identidade invalida", () => {
  const x = tres();
  x.l.s.controle = "anfitriao";
  const cmd = { t: "cmd", op: "trocarTitulo", pedido: 9, seqBase: x.l.snapshot().seq, ep: "tt9" };
  assert.equal(msgs(x.l.mensagem(tv("r"), cmd), "recusado")[0].pedidoTitulo, 9);
  assert.equal(msgs(x.l.mensagem(tv("h"), { ...cmd, ep: "tt" }), "recusado")[0].pedidoTitulo, 9);
  assert.equal(x.l.snapshot().seq, cmd.seqBase);
});
