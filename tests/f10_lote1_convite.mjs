// Consume the actual sala_bilhete serialized by the player fixture.
import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { TvLogica } from "../servidor/juntos/src/tvlogica.js";

const [bilhete, casa, bruno, somenteAna] = readFileSync(0, "utf8").trim().split("\n").map(JSON.parse);
const sala = new TvLogica({ agora: () => 1_000_000 });
const par = { tvId: "0123456789abcdef0123456789abcdef", conta: "nuvio:acc1" };
const tv = sala.conectar({ ...par, tipo: "tv", geracao: 1, perfil: 1, inf: 0 });
for (const celId of ["cel-1", "cel-2"]) {
  const celular = sala.conectar({ ...par, tipo: "cel", celId, escopo: "casa", pendente: 0 });
  assert.ok(celular.ok);
}
assert.ok(tv.ok);
const { envios } = sala.mensagem(tv.cx, bilhete);
assert.deepEqual(envios.filter(e => e.msg.t === "entrar_sala"), [
  { para: "cel:cel-1", msg: { t: "entrar_sala", salaId: "room-f10", url: "/j/room-f10ABCD1234" } },
]);
// An untargeted ticket still reaches both eligible phones.
const geral = sala.mensagem(tv.cx, { t: "sala_bilhete", salaId: "room-f10", codigoCel: "EFGH5678" });
assert.deepEqual(geral.envios.map(e => e.para).sort(), ["cel:cel-1", "cel:cel-2"]);
console.log("PASS: primeiro convite do player → sala_bilhete → entrar_sala apenas no celular escolhido");

for (const [nome, convite, escopo] of [["casa", casa, "casa"], ["Bruno", bruno, "perfil"], ["só Ana", somenteAna, null]]) {
  test(`perfil Bruno, primeiro celular de Ana, destino ${nome}`, () => {
    const relay = new TvLogica({ agora: () => 1_000_000 });
    const tela = relay.conectar({ ...par, tipo: "tv", geracao: 1, perfil: 2, inf: 0 });
    assert.ok(tela.ok);
    const conectar = (celId, escopo, perfilDono) => {
      const r = relay.conectar({ ...par, tipo: "cel", celId, escopo, perfilDono, pendente: 0 }, { visivel: 1 });
      assert.ok(r.ok);
    };
    conectar("cel-1", "perfil", 1);
    if (escopo) conectar("cel-2", escopo, escopo === "casa" ? 1 : 2);
    const entregas = [convite.chamada, convite.bilhete].filter(Boolean)
      .flatMap(m => relay.mensagem(tela.cx, m).envios).filter(e => e.para.startsWith("cel:"));
    if (!escopo) {
      assert.deepEqual(entregas, []);
      assert.deepEqual(convite, { chamada: null, bilhete: null, qr: 1, aviso: 0 });
      return;
    }
    assert.deepEqual(entregas.map(e => [e.para, e.msg.t]), [["cel:cel-2", "chamado"], ["cel:cel-2", "entrar_sala"]]);
    assert.equal(entregas[1].msg.url, "/j/room-f10ABCD1234");
    assert.equal(convite.qr, 0);
    assert.equal(convite.aviso, 1);
  });
}
