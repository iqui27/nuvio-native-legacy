// A pagina do celular ao vivo, sem TV e sem conta: servidor LOCAL (wrangler dev),
// uma sala inventada e dois amigos simulados. Nada toca a producao.
//   node demo-celular.mjs [porta] [espera|filme] [--fixo]
// Imprime o endereco para abrir no telefone, na mesma rede. Cada QR vale uma vez:
// a cada celular que entra, sai um endereco novo.
import { spawn } from "node:child_process";
import { mkdtempSync, writeFileSync } from "node:fs";
import { networkInterfaces, tmpdir } from "node:os";
import { join } from "node:path";
import { assinar } from "./src/bilhete.js";
const porta = Number(process.argv[2]) || 8787, filme = process.argv[3] === "filme", fixo = process.argv.includes("--fixo"), SEG = "so-para-a-demo-local";
const dir = mkdtempSync(join(process.env.TMPDIR || tmpdir(), "juntos-demo-")); writeFileSync(join(dir, "e.env"), "");
const dev = spawn("./node_modules/.bin/wrangler", ["dev", "--local", "--ip", "0.0.0.0", "--port", String(porta), "--env-file", join(dir, "e.env"), "--var", "SALA_SEGREDO:" + SEG, "--inspector-port", "0", "--persist-to", dir],
  { cwd: new URL(".", import.meta.url), env: { ...process.env, WRANGLER_SEND_METRICS: "false" }, stdio: ["ignore", "pipe", "pipe"] });
process.on("SIGINT", () => { dev.kill("SIGINT"); process.exit(0); }); process.on("SIGTERM", () => { dev.kill("SIGINT"); process.exit(0); });
const base = "http://127.0.0.1:" + porta, dorme = (ms) => new Promise((r) => setTimeout(r, ms));
for (let i = 0; i < 240; i++) { try { if ((await fetch(base + "/saude")).ok) break; } catch {} await dorme(250); }
const ip = Object.values(networkInterfaces()).flat().find((x) => x.family === "IPv4" && !x.internal && /^(192|10|172)\./.test(x.address))?.address || "127.0.0.1";
const AV = "https://api.nuvio.tv/storage/v1/object/public/avatars/";
const sala = [...crypto.getRandomValues(new Uint8Array(16))].map((b) => b.toString(16).padStart(2, "0")).join("");
const cfg = { ep: "tt11280740:2:4", titulo: "Severance", poster: "https://image.tmdb.org/t/p/w500/pPHpeI2X1qEd1CS1SeyrdhZ4qnT.jpg", imp: {}, controle: "todos", espera: 20, pos: filme ? Number(process.env.DEMO_POS) || 2460 : 0, codigo: "K7M2QX" };
const novo = (w) => w.send(JSON.stringify({ t: "celular", chat: 1 }));
async function tv(id, nome, av, papel, ao) {
  const b = await assinar(SEG, { sala, pessoa: id, nome, av, papel, exp: Math.floor(Date.now() / 1000) + 60, n: id + Date.now(), ...(papel === "anfitriao" ? { cfg } : {}) });
  const w = new WebSocket(base.replace("http", "ws") + "/ws?s=" + sala + "&b=" + encodeURIComponent(b));
  w.onmessage = (e) => ao?.(JSON.parse(e.data), w); await new Promise((r) => (w.onopen = r)); return w;
}
const diz = (w, m) => w.send(JSON.stringify(m));
let celular = false;
const eu = await tv("h", "Henrique", AV + "sketches/silas-v1.png", "anfitriao", (m, w) => {
  if (m.t === "celular") console.log("ABRIR http://" + ip + ":" + porta + "/j/" + sala + m.codigo);
  if (m.t === "membro" && m.id === "h" && m.celOn && !celular) { celular = true; conversa(); setTimeout(() => novo(w), 3500); }
});
const rafa = await tv("r", "Rafa", AV + "avatar_linear_purple_v3.png", "convidado"), bia = await tv("b", "Bia", AV + "animals/bram-v1.png", "convidado");
const st = (w, st, pct) => diz(w, { t: "estado", st, pct });
st(eu, "pronto"); st(bia, "pronto"); st(rafa, "carregando", 41); novo(eu);
setInterval(() => novo(eu), 9 * 60e3);      // cada codigo vale 10 minutos
let ja = false;
async function conversa() {
  if (ja) return; ja = true;
  await dorme(500); diz(rafa, { t: "chat", txt: "Cheguei! A pipoca está quase" }); await dorme(1200); diz(bia, { t: "chat", txt: "Eu também" }); await dorme(1100); diz(bia, { t: "chat", txt: "Alguém lembra onde parou?" });
  await dorme(900); diz(rafa, { t: "reacao", k: "risada" }); await dorme(300); diz(bia, { t: "reacao", k: "risada" });
  await dorme(1200); if (filme) { st(rafa, "pronto"); await dorme(300); diz(eu, { t: "cmd", op: "comecar" }); await dorme(600); for (const w of [eu, rafa, bia]) st(w, "tocando"); }
  diz(rafa, { t: "digitando" }); if (fixo) return;
  await dorme(2600); diz(rafa, { t: "chat", txt: "No elevador, quando a Helly descobre tudo" }); await dorme(2500); st(rafa, "pronto");
  const F = ["Olha a cara do Mark", "Eu sabia!", "Volta um pouquinho?", "Que trilha boa"], K = ["susto", "coracao", "fogo", "risada", "festa"];
  for (let i = 0; ; i++) { await dorme(9000); const w = i % 2 ? bia : rafa; if (i % 3 === 2) diz(w, { t: "reacao", k: K[i % 5] }); else { diz(w, { t: "digitando" }); await dorme(2200); diz(w, { t: "chat", txt: F[i % 4] }); } }
}
