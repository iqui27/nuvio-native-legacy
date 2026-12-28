#!/usr/bin/env node
// Servidor local 1-comando para abrir e testar o Painel Administrativo de IA
// do Worker Nuvio sem wrangler, sem deploy, sem gasto real e sem chaves reais.
//
// Uso rapido:
//   node servidor/recomendacoes/admin-dev-server.mjs --seed-sintetico --port 8788
//
// Acopla:
// - SQLite real via node:sqlite (DatabaseSync) emulando o binding D1 `env.DB`
// - Cofre cifrado AES-256-GCM local (`EncryptedFileVaultAdapter`) em `env.VAULT_ADAPTER`
// - Worker real (`src/index.js`) com `ctx.waitUntil` em background nao-bloqueante
// - Arquivos estaticos do painel web (`admin-web/`) sob `/admin` com CSP estrita

import { randomBytes } from "node:crypto";
import { existsSync, readFileSync, realpathSync, statSync } from "node:fs";
import http from "node:http";
import path from "node:path";
import { DatabaseSync } from "node:sqlite";
import { fileURLToPath, pathToFileURL } from "node:url";

import { EncryptedFileVaultAdapter } from "./admin-vault-local.mjs";
import { semearDadosSinteticos, semearOperacaoSintetica } from "./src/admin-seed.js";
import worker from "./src/index.js";

const DIR_BASE = path.dirname(fileURLToPath(import.meta.url));
const DIR_ADMIN_WEB = path.join(DIR_BASE, "admin-web");

const CORPO_MAX_BYTES = 256 * 1024;

const TIPOS_MIME = Object.freeze({
  ".html": "text/html; charset=utf-8",
  ".css": "text/css; charset=utf-8",
  ".js": "text/javascript; charset=utf-8",
  ".mjs": "text/javascript; charset=utf-8",
  ".json": "application/json; charset=utf-8",
  ".svg": "image/svg+xml; charset=utf-8",
  ".png": "image/png",
  ".ico": "image/x-icon",
  ".woff2": "font/woff2",
  ".txt": "text/plain; charset=utf-8",
});

// Headers estritos de seguranca para o painel estatico (sem CORS * e sem inline scripts/styles).
export const HEADERS_SEGURANCA_ESTATICO = Object.freeze({
  "content-security-policy":
    "default-src 'self'; script-src 'self'; style-src 'self'; img-src 'self' data:; font-src 'self'; connect-src 'self'; object-src 'none'; frame-ancestors 'none'; base-uri 'self'; form-action 'self'",
  "x-frame-options": "DENY",
  "x-content-type-options": "nosniff",
  "referrer-policy": "no-referrer",
  "cache-control": "no-store",
  "pragma": "no-cache",
  "cross-origin-resource-policy": "same-origin",
});

const ARQUIVOS_SCHEMA = [
  "schema.sql",
  "migracao-003-registro.sql",
  "migracao-004-triagem.sql",
  "migracao-005-amigos.sql",
  "migracao-009-enquete.sql",
  "migracao-010-juntos.sql",
  "migracao-016-jwks.sql",
  "migracao-022-vaitocar.sql",
  "migracao-028-ia-admin.sql",
];

function aplicarSqlArquivo(sqlite, nomeArquivo) {
  const caminho = path.join(DIR_BASE, nomeArquivo);
  if (!existsSync(caminho)) return;
  const conteudo = readFileSync(caminho, "utf8");
  for (const bloco of conteudo.split(/;\s*\n/)) {
    const cmd = bloco.replace(/^\s*--.*$/gm, "").trim();
    if (!cmd) continue;
    try {
      sqlite.exec(cmd);
    } catch (err) {
      if (!/duplicate column/i.test(String(err?.message || ""))) {
        throw err;
      }
    }
  }
}

export function criarD1SqliteLocal(dbPath = ":memory:") {
  const sqlite = new DatabaseSync(dbPath);
  for (const arq of ARQUIVOS_SCHEMA) {
    aplicarSqlArquivo(sqlite, arq);
  }

  const criarStmt = (sql, valores) => {
    const st = sqlite.prepare(sql);
    return {
      first: async (coluna = undefined) => {
        const row = st.get(...valores) ?? null;
        if (row && typeof coluna === "string") return row[coluna] ?? null;
        return row;
      },
      all: async () => ({
        results: st.all(...valores),
        success: true,
      }),
      run: async () => {
        const r = st.run(...valores);
        return {
          success: true,
          meta: {
            changes: Number(r.changes || 0),
            last_row_id: Number(r.lastInsertRowid || 0),
          },
        };
      },
      _execSync: () => st.run(...valores),
    };
  };

  const DB = {
    prepare(sql) {
      const base = criarStmt(sql, []);
      return {
        ...base,
        bind: (...valores) => criarStmt(sql, valores),
      };
    },
    async batch(lista) {
      sqlite.exec("BEGIN");
      try {
        const res = [];
        for (const item of lista) {
          const r = item._execSync();
          res.push({
            success: true,
            meta: {
              changes: Number(r.changes || 0),
              last_row_id: Number(r.lastInsertRowid || 0),
            },
          });
        }
        sqlite.exec("COMMIT");
        return res;
      } catch (err) {
        try { sqlite.exec("ROLLBACK"); } catch { /* ignora */ }
        throw err;
      }
    },
  };

  return { sqlite, DB };
}

function lerCorpoReq(req) {
  return new Promise((resolve, reject) => {
    const pedacos = [];
    let total = 0;
    let estourou = false;
    req.on("data", (chunk) => {
      if (estourou) return;
      total += chunk.length;
      if (total > CORPO_MAX_BYTES) {
        estourou = true;
        reject(Object.assign(new Error("corpo_grande"), { statusCode: 413 }));
        req.destroy();
        return;
      }
      pedacos.push(chunk);
    });
    req.on("end", () => {
      if (!estourou) resolve(Buffer.concat(pedacos));
    });
    req.on("error", reject);
  });
}

function resolverArquivoEstatico(pathname) {
  let rel = pathname === "/admin" || pathname === "/admin/"
    ? "index.html"
    : pathname.slice("/admin/".length);
  if (!rel || rel.endsWith("/")) rel += "index.html";

  let decodificado;
  try {
    decodificado = decodeURIComponent(rel);
  } catch {
    return null;
  }

  // Bloqueia traversal e dotfiles.
  if (decodificado.includes("\0") || decodificado.includes("\\")) return null;
  const segmentos = decodificado.split("/").filter(Boolean);
  if (segmentos.some((s) => s === "." || s === ".." || s.startsWith("."))) return null;

  const alvo = path.resolve(DIR_ADMIN_WEB, segmentos.join(path.sep));
  const raiz = path.resolve(DIR_ADMIN_WEB);
  if (alvo !== raiz && !alvo.startsWith(raiz + path.sep)) return null;

  try {
    const st = statSync(alvo);
    if (!st.isFile()) return null;
    return alvo;
  } catch {
    return null;
  }
}

async function responderWebResponse(res, webResp) {
  const headersObj = {};
  const setCookies = typeof webResp.headers.getSetCookie === "function"
    ? webResp.headers.getSetCookie()
    : [];

  for (const [k, v] of webResp.headers.entries()) {
    if (k.toLowerCase() === "set-cookie") continue;
    headersObj[k] = v;
  }

  if (setCookies.length) {
    headersObj["set-cookie"] = setCookies;
  } else {
    const unico = webResp.headers.get("set-cookie");
    if (unico) headersObj["set-cookie"] = unico;
  }

  res.writeHead(webResp.status, headersObj);
  if (!webResp.body || webResp.status === 204 || webResp.status === 304) {
    res.end();
    return;
  }
  const buf = Buffer.from(await webResp.arrayBuffer());
  res.end(buf);
}

export async function criarServidorAdminLocal({
  host = "127.0.0.1",
  port = 8788,
  dbPath = ":memory:",
  vaultPath = "",
  vaultMasterKey = "",
  seedSintetico = true,
  limparSeed = false,
  ambientePadrao = "dev",
  adminToken = "",
  viewerToken = "",
  cookieSecret = "",
  demoToken = false,
  silencioso = false,
} = {}) {
  const { sqlite, DB } = criarD1SqliteLocal(dbPath);

  const vault = new EncryptedFileVaultAdapter({
    filePath: vaultPath,
    masterKey: vaultMasterKey,
    ephemeral: !vaultPath,
    cleanupOnClose: !vaultPath,
  });

  const adminTokenEnv = typeof process.env.ADMIN_API_TOKEN === "string"
    ? process.env.ADMIN_API_TOKEN.trim()
    : "";
  const adminTokenResolvido = (typeof adminToken === "string" && adminToken.trim())
    || adminTokenEnv
    || `adm-sintetico-${randomBytes(12).toString("hex")}`;
  const adminTokenGeradoLocal = !(typeof adminToken === "string" && adminToken.trim()) && !adminTokenEnv;

  const viewerTokenEnv = typeof process.env.ADMIN_VIEWER_TOKEN === "string"
    ? process.env.ADMIN_VIEWER_TOKEN.trim()
    : "";
  const viewerTokenResolvido = (typeof viewerToken === "string" && viewerToken.trim())
    || viewerTokenEnv
    || (seedSintetico || demoToken ? `viewer-sintetico-${randomBytes(10).toString("hex")}` : "");
  const viewerTokenGeradoLocal = !(typeof viewerToken === "string" && viewerToken.trim())
    && !viewerTokenEnv
    && Boolean(viewerTokenResolvido);

  const cookieSecretResolvido = (typeof cookieSecret === "string" && cookieSecret.trim())
    || (typeof process.env.ADMIN_COOKIE_SECRET === "string" && process.env.ADMIN_COOKIE_SECRET.trim())
    || randomBytes(24).toString("hex");

  const env = {
    DB,
    VAULT_ADAPTER: vault,
    ADMIN_API_TOKEN: adminTokenResolvido,
    ...(viewerTokenResolvido ? { ADMIN_VIEWER_TOKEN: viewerTokenResolvido } : {}),
    ADMIN_COOKIE_SECRET: cookieSecretResolvido,
    ADMIN_AMBIENTE: ambientePadrao,
    FAROL_SAL: "sal-local-sintetico",
    // Isolados do token admin para preservar checagem fail-closed.
    DIAG_TOKEN: `diag-local-${randomBytes(8).toString("hex")}`,
    LOGLINK_TOKEN: `loglink-local-${randomBytes(8).toString("hex")}`,
  };

  if (seedSintetico) {
    // Servicos vizinhos de mentira: respondem aqui mesmo, sem rede.
    env.JUNTOS = { fetch: async () => Response.json({ ok: 1, commit: "0a1b2c3d4e" }) };
    env.TV = { fetch: async () => new Response("ok") };
    const existente = sqlite.prepare("SELECT COUNT(*) AS n FROM ia_telemetria").get();
    if (limparSeed || !existente || Number(existente.n) === 0) {
      await semearDadosSinteticos(env, { limparAntes: Boolean(limparSeed) });
      await semearOperacaoSintetica(env);
    }
    // Popula o cofre AES-256-GCM local com placeholders sinteticos (ZERO chaves reais).
    if (!(await vault.existe("vault://dev/openai/primary"))) {
      await vault.gravar("vault://dev/openai/primary", ["sk", "sintetico", "local", "dev", "00007a9f"].join("-"), {
        ambiente: "dev",
        provedor: "openai",
        slot: "primary",
        binding_env: "IA_DEV_OPENAI_KEY",
      });
    }
    if (!(await vault.existe("vault://dev/anthropic/fallback"))) {
      await vault.gravar("vault://dev/anthropic/fallback", ["sk", "ant", "sintetico", "local", "dev", "3c1d"].join("-"), {
        ambiente: "dev",
        provedor: "anthropic",
        slot: "fallback",
        binding_env: "IA_DEV_ANTHROPIC_KEY",
      });
    }
  }

  // Acompanha tarefas ctx.waitUntil em background sem bloquear respostas HTTP.
  const tarefasBg = new Set();
  const criarCtx = () => ({
    waitUntil(promessa) {
      const segura = Promise.resolve(promessa).catch(() => {});
      tarefasBg.add(segura);
      segura.finally(() => tarefasBg.delete(segura));
    },
  });

  const server = http.createServer(async (req, res) => {
    try {
      const metodo = (req.method || "GET").toUpperCase();
      const addr = server.address();
      const portaReal = typeof addr === "object" && addr ? addr.port : port;
      const hostHeader = req.headers.host || `${host}:${portaReal}`;
      const urlObj = new URL(req.url || "/", `http://${hostHeader}`);
      const rota = urlObj.pathname;

      // Redireciona raiz para o painel.
      if (rota === "/" && (metodo === "GET" || metodo === "HEAD")) {
        res.writeHead(302, {
          ...HEADERS_SEGURANCA_ESTATICO,
          location: "/admin",
        });
        res.end();
        return;
      }

      // Metadado nao-sensivel informando ao frontend que este e o modo local sintetico.
      if (rota === "/admin/meta-local.json" && (metodo === "GET" || metodo === "HEAD")) {
        const cookieHdr = String(req.headers.cookie || "");
        const temCookieSessao = /(?:^|;\s*)nuvio_admin_sess=[^;\s]+/.test(cookieHdr);
        const metaPayload = JSON.stringify({
          modo_local_sintetico: true,
          seed_sintetico: Boolean(seedSintetico),
          sem_deploy: true,
          sem_gasto_real: true,
          sem_chaves_producao: true,
          vault_adapter: vault.nome,
          ambiente_padrao: ambientePadrao,
          tem_viewer_demo: Boolean(viewerTokenResolvido),
          tem_cookie_sessao: temCookieSessao,
        });
        res.writeHead(200, {
          ...HEADERS_SEGURANCA_ESTATICO,
          "content-type": "application/json; charset=utf-8",
        });
        res.end(metodo === "HEAD" ? undefined : metaPayload);
        return;
      }

      // Encaminha /admin/api/* e /v1/* diretamente ao Worker real (`src/index.js`).
      if (
        rota === "/admin/api" ||
        rota.startsWith("/admin/api/") ||
        rota.startsWith("/v1/")
      ) {
        const headers = new Headers();
        for (const [k, v] of Object.entries(req.headers)) {
          if (v === undefined) continue;
          if (Array.isArray(v)) headers.set(k, v.join(", "));
          else headers.set(k, String(v));
        }

        let body = undefined;
        if (metodo !== "GET" && metodo !== "HEAD") {
          body = await lerCorpoReq(req);
        }

        const webReq = new Request(urlObj.toString(), {
          method: metodo,
          headers,
          body: body && body.length > 0 ? body : undefined,
        });

        const webResp = await worker.fetch(webReq, env, criarCtx());
        await responderWebResponse(res, webResp);
        return;
      }

      // Arquivos estaticos do Painel Web em /admin e /admin/*.
      if (rota === "/admin" || rota.startsWith("/admin/")) {
        if (metodo !== "GET" && metodo !== "HEAD") {
          res.writeHead(405, {
            ...HEADERS_SEGURANCA_ESTATICO,
            "content-type": "application/json; charset=utf-8",
            allow: "GET, HEAD",
          });
          res.end(JSON.stringify({ erro: "metodo_nao_permitido" }));
          return;
        }
        const arquivo = resolverArquivoEstatico(rota);
        if (!arquivo) {
          res.writeHead(404, {
            ...HEADERS_SEGURANCA_ESTATICO,
            "content-type": "text/plain; charset=utf-8",
          });
          res.end("Recurso nao encontrado");
          return;
        }
        const ext = path.extname(arquivo).toLowerCase();
        const contentType = TIPOS_MIME[ext] || "application/octet-stream";
        const conteudo = readFileSync(arquivo);
        res.writeHead(200, {
          ...HEADERS_SEGURANCA_ESTATICO,
          "content-type": contentType,
          "content-length": String(conteudo.length),
        });
        res.end(metodo === "HEAD" ? undefined : conteudo);
        return;
      }

      res.writeHead(404, {
        ...HEADERS_SEGURANCA_ESTATICO,
        "content-type": "application/json; charset=utf-8",
      });
      res.end(JSON.stringify({ erro: "nao_encontrado", dica: "Acesse /admin" }));
    } catch (err) {
      const status = err?.statusCode === 413 ? 413 : 500;
      if (!res.headersSent) {
        res.writeHead(status, {
          ...HEADERS_SEGURANCA_ESTATICO,
          "content-type": "application/json; charset=utf-8",
        });
      }
      res.end(JSON.stringify({ erro: status === 413 ? "corpo_grande" : "erro_interno_local" }));
    }
  });

  await new Promise((resolve, reject) => {
    server.once("error", reject);
    server.listen(port, host, () => resolve());
  });

  const addr = server.address();
  const portaReal = typeof addr === "object" && addr ? addr.port : port;
  const baseUrl = `http://${host}:${portaReal}`;

  if (!silencioso) {
    const linhas = [
      "",
      "======================================================================",
      "  NUVIO · PAINEL ADMINISTRATIVO DE IA (SERVIDOR LOCAL)",
      "  MODO LOCAL SINTÉTICO · SEM DEPLOY · SEM GASTO REAL · SEM CHAVES DE PRODUÇÃO",
      "======================================================================",
      `  URL do painel : ${baseUrl}/admin`,
      `  API do Worker : ${baseUrl}/admin/api/*`,
      `  Banco SQLite  : ${dbPath}`,
      `  Cofre local   : AES-256-GCM (${vault.isEphemeral ? "efemero 0600" : vault.filePath})`,
      `  Dados iniciais: ${seedSintetico ? "Seed sintetico ativo (dev, staging, prod)" : "Banco vazio (--sem-seed)"}`,
      "----------------------------------------------------------------------",
    ];

    if (adminTokenGeradoLocal || demoToken) {
      linhas.push(`  Token Admin (sessao local) : ${adminTokenResolvido}`);
    } else {
      linhas.push("  Token Admin                : carregado de ADMIN_API_TOKEN (oculto)");
    }

    if (viewerTokenResolvido) {
      if (viewerTokenGeradoLocal || demoToken) {
        linhas.push(`  Token Viewer (RBAC 403)    : ${viewerTokenResolvido}`);
      } else {
        linhas.push("  Token Viewer (RBAC 403)    : carregado de ADMIN_VIEWER_TOKEN (oculto)");
      }
    }

    linhas.push("----------------------------------------------------------------------");
    linhas.push("  Como entrar:");
    linhas.push(`    1. Abra ${baseUrl}/admin no navegador`);
    linhas.push("    2. Informe seu nome de operador e cole o Token Admin acima");
    linhas.push("    3. Use o seletor dev / staging / prod no topo para testar todos os cenarios");
    linhas.push("  Pressione Ctrl+C para encerrar com seguranca.");
    linhas.push("======================================================================");
    linhas.push("");
    process.stdout.write(linhas.join("\n"));
  }

  let fechado = false;
  async function flushBackground() {
    if (tarefasBg.size > 0) {
      await Promise.allSettled([...tarefasBg]);
    }
  }

  async function close() {
    if (fechado) return;
    fechado = true;
    await new Promise((resolve) => server.close(() => resolve()));
    await flushBackground();
    try { vault.close(); } catch { /* ignora */ }
    try { sqlite.close(); } catch { /* ignora */ }
  }

  return {
    server,
    env,
    sqlite,
    vault,
    host,
    port: portaReal,
    baseUrl,
    adminUrl: `${baseUrl}/admin`,
    adminToken: adminTokenResolvido,
    viewerToken: viewerTokenResolvido,
    flushBackground,
    close,
  };
}

function parseArgs(argv) {
  const opts = {
    host: "127.0.0.1",
    port: 8788,
    dbPath: ":memory:",
    vaultPath: "",
    seedSintetico: true,
    limparSeed: false,
    ambientePadrao: "dev",
    demoToken: false,
    ajuda: false,
  };

  for (let i = 0; i < argv.length; i++) {
    const arg = argv[i];
    if (arg === "--help" || arg === "-h") {
      opts.ajuda = true;
    } else if (arg === "--host" && argv[i + 1]) {
      opts.host = argv[++i];
    } else if (arg.startsWith("--host=")) {
      opts.host = arg.slice("--host=".length);
    } else if (arg === "--port" && argv[i + 1]) {
      opts.port = Number(argv[++i]);
    } else if (arg.startsWith("--port=")) {
      opts.port = Number(arg.slice("--port=".length));
    } else if (arg === "--db" && argv[i + 1]) {
      opts.dbPath = argv[++i];
    } else if (arg.startsWith("--db=")) {
      opts.dbPath = arg.slice("--db=".length);
    } else if (arg === "--vault" && argv[i + 1]) {
      opts.vaultPath = argv[++i];
    } else if (arg.startsWith("--vault=")) {
      opts.vaultPath = arg.slice("--vault=".length);
    } else if (arg === "--ambiente" && argv[i + 1]) {
      opts.ambientePadrao = argv[++i];
    } else if (arg.startsWith("--ambiente=")) {
      opts.ambientePadrao = arg.slice("--ambiente=".length);
    } else if (arg === "--seed-sintetico") {
      opts.seedSintetico = true;
    } else if (arg === "--sem-seed") {
      opts.seedSintetico = false;
    } else if (arg === "--limpar-seed") {
      opts.limparSeed = true;
    } else if (arg === "--demo-token") {
      opts.demoToken = true;
    }
  }

  if (!Number.isInteger(opts.port) || opts.port < 0 || opts.port > 65535) {
    throw new Error(`Porta invalida: ${opts.port}`);
  }
  return opts;
}

function imprimirAjuda() {
  process.stdout.write([
    "Uso: node servidor/recomendacoes/admin-dev-server.mjs [opcoes]",
    "",
    "Opcoes:",
    "  --port <numero>      Porta HTTP local (padrao: 8788; 0 = efemera)",
    "  --host <endereco>    Host de escuta (padrao: 127.0.0.1)",
    "  --db <caminho>       Arquivo SQLite persistente (padrao: :memory:)",
    "  --vault <caminho>    Arquivo do cofre AES-256-GCM (padrao: temporario 0600)",
    "  --seed-sintetico     Popula dev, staging e prod com dados sinteticos (padrao)",
    "  --sem-seed           Inicia sem seed sintetico",
    "  --limpar-seed        Recria os dados sinteticos mesmo se o SQLite ja existir",
    "  --demo-token         Exibe o token de sessao local no banner de inicializacao",
    "  --ambiente <amb>     Ambiente runtime do worker (dev | staging | prod)",
    "  -h, --help           Mostra esta ajuda",
    "",
    "Variaveis opcionais:",
    "  ADMIN_API_TOKEN         Token de administrador (senao gera efemero local)",
    "  ADMIN_VIEWER_TOKEN      Token somente-leitura para testar RBAC 403",
    "  ADMIN_VAULT_MASTER_KEY  Chave mestra para o cofre AES-256-GCM local",
    "",
  ].join("\n"));
}

function ehExecucaoDireta() {
  if (!process.argv[1]) return false;
  try {
    return realpathSync(fileURLToPath(import.meta.url)) === realpathSync(process.argv[1]);
  } catch {
    return import.meta.url === pathToFileURL(process.argv[1]).href;
  }
}

if (ehExecucaoDireta()) {
  const opts = parseArgs(process.argv.slice(2));
  if (opts.ajuda) {
    imprimirAjuda();
    process.exit(0);
  }

  const instancia = await criarServidorAdminLocal(opts);
  const encerrar = async (sinal) => {
    process.stdout.write(`\nEncerrando servidor local (${sinal})...\n`);
    await instancia.close();
    process.exit(0);
  };
  process.once("SIGINT", () => { encerrar("SIGINT"); });
  process.once("SIGTERM", () => { encerrar("SIGTERM"); });
}
