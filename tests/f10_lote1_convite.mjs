// Consume the actual sala_bilhete serialized by the player fixture.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { TvLogica } from "../servidor/juntos/src/tvlogica.js";

const bilhete = JSON.parse(readFileSync(0, "utf8"));
const sala = new TvLogica({ agora: () => 1_000_000 });
const par = { tvId: "0123456789abcdef0123456789abcdef", conta: "nuvio:acc1" };
const tv = sala.conectar({ ...par, tipo: "tv", geracao: 1, perfil: 1, inf: 0 });
const celular = sala.conectar({ ...par, tipo: "cel", celId: "cel-1", escopo: "casa", pendente: 0 });
assert.ok(tv.ok && celular.ok);
const { envios } = sala.mensagem(tv.cx, bilhete);
assert.deepEqual(envios.filter(e => e.para === "cel:cel-1").map(e => e.msg), [
  { t: "entrar_sala", salaId: "room-f10", url: "/j/room-f10ABCD1234" },
]);
console.log("PASS: primeiro convite do player → sala_bilhete → entrar_sala");
