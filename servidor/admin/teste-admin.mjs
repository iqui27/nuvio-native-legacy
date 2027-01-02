// Teste do site do painel (nuvio-admin), sem wrangler e sem rede. A API do outro
// lado do binding e o Worker real do nuvio-recomendacoes.
//
//   node --test servidor/admin/teste-admin.mjs
import test from "node:test";
import assert from "node:assert/strict";
import { existsSync, readFileSync, readdirSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import site, { HEADERS_SITE } from "./src/index.js";
import api from "../recomendacoes/src/index.js";
import { HEADERS_SEGURANCA_ESTATICO } from "../recomendacoes/admin-dev-server.mjs";

const AQUI = path.dirname(fileURLToPath(import.meta.url));
const WEB = path.join(AQUI, "../recomendacoes/admin-web");
const BASE = "https://nuvio-admin.exemplo";
const TOKEN = "token-de-teste-do-painel-0001";

function ambiente() {
  const vistos = { api: 0, arquivos: [] };
  return {
    vistos,
    ASSETS: {
      async fetch(req) {
        const p = new URL(req.url).pathname;
        vistos.arquivos.push({ p, inm: req.headers.get("if-none-match") });
        const f = path.join(WEB, p.replace(/^\/admin\//, ""));
        if (!p.startsWith("/admin/") || !existsSync(f)) return new Response("", { status: 404 });
        return new Response(readFileSync(f), { headers: { "cache-control": "public, max-age=60" } });
      },
    },
    REC: {
      async fetch(req) {
        vistos.api++;
        return api.fetch(req, { ADMIN_API_TOKEN: TOKEN }, { waitUntil() {} });
      },
    },
  };
}
const pedir = (env, rota, init) => site.fetch(new Request(BASE + rota, init), env);

test("cabecalhos iguais aos do servidor local", () => {
  assert.deepEqual({ ...HEADERS_SITE }, { ...HEADERS_SEGURANCA_ESTATICO });
});

test("a raiz leva ao painel, e /admin entrega a pagina com os cabecalhos", async () => {
  const env = ambiente();
  const raiz = await pedir(env, "/");
  assert.equal(raiz.status, 302);
  assert.equal(raiz.headers.get("location"), "/admin");
  for (const rota of ["/admin", "/admin/"]) {
    const r = await pedir(env, rota, { headers: { "if-none-match": '"x"' } });
    assert.equal(r.status, 200);
    assert.match(await r.text(), /<title>Nuvio Admin<\/title>/);
    for (const [k, v] of Object.entries(HEADERS_SITE)) assert.equal(r.headers.get(k), v, k);
  }
  assert.ok(env.vistos.arquivos.every((a) => a.inm === null));
});

test("todo arquivo do painel responde", async () => {
  const env = ambiente();
  for (const f of readdirSync(WEB, { recursive: true, withFileTypes: true })) {
    if (!f.isFile() || f.name.startsWith(".")) continue;
    const rel = path.relative(WEB, path.join(f.parentPath, f.name)).split(path.sep).join("/");
    assert.equal((await pedir(env, "/admin/" + rel)).status, 200, rel);
  }
});

test("arquivo ausente, rota de fora e metodo errado sao recusados", async () => {
  const env = ambiente();
  const casos = [["/admin/nao-existe.js", "GET", 404], ["/v1/saude", "GET", 404], ["/administrador", "GET", 404], ["/admin", "POST", 405]];
  for (const [rota, method, status] of casos) {
    const r = await pedir(env, rota, { method });
    assert.equal(r.status, status, rota);
    assert.equal(r.headers.get("x-frame-options"), "DENY");
  }
  assert.equal(env.vistos.api, 0, "nenhuma rota de fora do painel chega a API");
});

test("a API responde pelo mesmo endereco, com cookie seguro", async () => {
  const env = ambiente();
  const semSessao = await pedir(env, "/admin/api/tvs");
  assert.equal(semSessao.status, 401);
  assert.equal((await semSessao.json()).erro, "nao_autenticado");

  const login = await pedir(env, "/admin/api/auth/login", {
    method: "POST",
    headers: { "content-type": "application/json" },
    body: JSON.stringify({ token: TOKEN, ator: "teste" }),
  });
  assert.equal(login.status, 200);
  const cookie = login.headers.get("set-cookie");
  for (const parte of ["HttpOnly", "SameSite=Strict", "Path=/admin", "Secure"]) assert.ok(cookie.includes(parte), parte);

  const eu = await pedir(env, "/admin/api/auth/me", { headers: { cookie: cookie.split(";")[0] } });
  assert.equal(eu.status, 200);

  delete env.REC;
  assert.equal((await pedir(env, "/admin/api/tvs")).status, 503);
});
