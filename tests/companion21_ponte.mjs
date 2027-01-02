// Contrato completo de uma ida e volta. A TV gera o JSON e interpreta a
// resposta. O mesmo TvLogica usado pelo Worker filtra os dois sentidos.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { TvLogica } from "../servidor/juntos/src/tvlogica.js";

const binario = process.argv[2];
const sala = new TvLogica({ agora: () => 1000 });
const vinculo = {
  tvId: "0123456789abcdef0123456789abcdef",
  conta: "nuvio:teste", exp: 3600,
};
const tv = sala.conectar({
  tipo: "tv", ...vinculo, geracao: 1, perfil: 1, perfilNome: "Henrique", nomeTv: "TV da sala",
});
const celular = sala.conectar({
  tipo: "cel", ...vinculo, celId: "controle", escopo: "perfil", perfilDono: 1,
});
assert(tv.ok && celular.ok);

const comandos = [];
function publicar() {
  // Reproduzir a sequência do início mantém o caso determinístico.
  const input = comandos.map(m => JSON.stringify(m) + "\n").join("");
  const linhas = execFileSync(binario, ["protocolo"], { input, encoding: "utf8" }).trim().split("\n");
  assert.equal(linhas.length, comandos.length + 1);
  const quadro = JSON.parse(linhas.at(-1));
  const saida = sala.mensagem(tv.cx, quadro);
  const enviado = saida.envios.find(e => e.para === "cel:controle" && e.msg.t === "estado");
  assert(enviado, "O celular precisa receber a atualização da TV");
  return enviado.msg.estado;
}
function tocar(op, campos = {}) {
  const saida = sala.mensagem(celular.cx, { t: "cmd", op, geracao: 1, ...campos });
  const entrega = saida.envios.find(e => e.para === "tv" && e.msg.t === "cmd");
  assert(entrega, "O comando deve chegar à TV");
  comandos.push(entrega.msg);
  return publicar();
}

const inicio = publicar();
assert.equal(inicio.segundaLegenda, 2);
assert.deepEqual(inicio.legendas, ["Português SDH", "Português", "Inglês"]);
assert.equal(tocar("pausa").tocando, 0);
assert.equal(tocar("seek_rel", { delta: 10 }).pos, 55);
assert.equal(tocar("audio", { valor: "Português" }).audio, "Português");
const principal = tocar("legenda", { valor: "Português" });
assert.equal(principal.legenda, "Português");
assert.equal(principal.segundaLegenda, 0);
assert.equal(tocar("legenda", { valor: "Português SDH" }).legenda, "Português SDH");
assert.equal(tocar("legenda", { valor: "off" }).legenda, "");
assert.equal(tocar("play").tocando, 1);
console.log("Companion 2.1 • TV nativa e serviço de controle OK");
