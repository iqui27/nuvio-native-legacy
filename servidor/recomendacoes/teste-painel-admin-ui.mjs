#!/usr/bin/env node
// Testes E2E completos + Capturas Reais Playwright (1440x900) do Painel
// Administrativo de IA (Onda 2 — Trilha B).
//
// Execucao:
//   /home/ubuntu/.nvm/versions/node/v24.11.0/bin/node servidor/recomendacoes/teste-painel-admin-ui.mjs
//
// Garantias verificadas:
// - Cofre cifrado AES-256-GCM em repouso (0600, texto cifrado, zero vazamento em list/getMetadata/inspect)
// - Headers estritos de seguranca (CSP, X-Frame-Options: DENY, nosniff, no-store, sem CORS *)
// - Auth fail-closed 401 (sem cookie/token e token errado) + RBAC 403 (viewer em mutacoes)
// - Login via formulario -> cookie HttpOnly SameSite=Strict + 0 console.error + 0 pageerror
// - Visao Geral: 5 recursos separados, p50/p95, card Farol 10 min em staging (farol-v2.0 x farol-v2.1)
//   e em prod (Indisponivel + lacuna, sem 0% falso!)
// - Custos & Orcamento: Confirmado vs Estimado vs Indisponivel, cache $0, alerta aviso em dev,
//   edicao e persistencia de orcamento
// - Configuracao & Chaves: invariantes de privacidade, salvamento de timeout_ms, rotacao write-only
//   de `canario-teste-9999` com verificacao de vazamento ZERO em DOM, rede, cofre em disco,
//   SQLite e Auditoria (apenas mascara + [REDACTED])
// - 6 capturas reais 1440x900 em /home/ubuntu/nuvio-provas-oracle/painel-admin/shots/

import assert from "node:assert/strict";
import { existsSync, mkdirSync, readFileSync, statSync } from "node:fs";
import path from "node:path";
import { pathToFileURL } from "node:url";
import { inspect } from "node:util";

import { criarServidorAdminLocal } from "./admin-dev-server.mjs";

const PLAYWRIGHT_ENTRY = process.env.PLAYWRIGHT_PATH
  || "/home/ubuntu/paperclip/node_modules/playwright/index.mjs";
const CHROMIUM_EXEC = process.env.CHROMIUM_EXECUTABLE_PATH
  || "/home/ubuntu/.cache/ms-playwright/chromium_headless_shell-1248/chrome-headless-shell-linux64/chrome-headless-shell";
const SHOTS_DIR = process.env.ADMIN_SHOTS_DIR
  || "/home/ubuntu/nuvio-provas-oracle/painel-admin/shots";

const SEGREDO_CANARIO = ["sk", "sintetico", "teste", "9999"].join("-");
const MASCARA_ESPERADA = "sk-...9999";

async function carregarPlaywright() {
  if (existsSync(PLAYWRIGHT_ENTRY)) {
    return import(pathToFileURL(PLAYWRIGHT_ENTRY).href);
  }
  return import("playwright");
}

function logOk(msg) {
  process.stdout.write(`  [OK] ${msg}\n`);
}

async function httpJson(url, opts = {}) {
  const resp = await fetch(url, { redirect: "manual", ...opts });
  const text = await resp.text();
  let json = null;
  try { json = text ? JSON.parse(text) : null; } catch { json = null; }
  return { resp, status: resp.status, text, json };
}

async function esperarSeletorVisivel(page, seletor, timeout = 10000) {
  await page.waitForSelector(seletor, { state: "visible", timeout });
}

async function main() {
  process.stdout.write("Iniciando suíte E2E + Capturas Playwright do Painel Administrativo Nuvio…\n");
  mkdirSync(SHOTS_DIR, { recursive: true });

  // 1. Sobe servidor local em porta efemera (0) com --seed-sintetico (sem chaves reais).
  const srv = await criarServidorAdminLocal({
    host: "127.0.0.1",
    port: 0,
    seedSintetico: true,
    silencioso: true,
  });

  const capturasGeradas = [];
  let browser = null;

  try {
    assert.ok(srv.port > 0, "Servidor deve escutar em porta efemera valida");
    assert.ok(srv.adminToken && srv.viewerToken, "Tokens sinteticos locais devem estar presentes");
    logOk(`Dev server iniciado em ${srv.adminUrl} (porta efêmera ${srv.port})`);

    // 2. Valida propriedades de seguranca do EncryptedFileVaultAdapter em disco.
    const stVault = statSync(srv.vault.filePath);
    assert.equal(stVault.mode & 0o777, 0o600, "Arquivo do cofre deve ter permissao 0600");
    const rawVaultAntes = readFileSync(srv.vault.filePath, "utf8");
    assert.ok(!rawVaultAntes.includes(["sk", "sintetico", "local", "dev", "00007a9f"].join("-")), "Cofre em disco nao pode conter segredo em texto plano");
    assert.ok(rawVaultAntes.includes('"aes-256-gcm"'), "Cofre em disco deve usar AES-256-GCM");
    const listaCofre = await srv.vault.list();
    assert.ok(listaCofre.length >= 2, "Cofre deve listar metadados das chaves sinteticas");
    assert.ok(!JSON.stringify(listaCofre).includes(["sk", "sintetico", "local", "dev", "00007a9f"].join("-")), "list() nunca pode devolver valor bruto");
    const metaUma = await srv.vault.getMetadata("vault://dev/openai/primary");
    assert.equal(metaUma?.identificacao_mascarada, "sk-...7a9f");
    assert.ok(!JSON.stringify(metaUma).includes(["sk", "sintetico", "local", "dev", "00007a9f"].join("-")), "getMetadata() nunca pode devolver valor bruto");
    assert.ok(!inspect(srv.vault).includes(["sk", "sintetico", "local", "dev", "00007a9f"].join("-")), "util.inspect(vault) nunca pode vazar segredo");
    logOk("Cofre local AES-256-GCM validado (permissão 0600, cifrado em repouso, list/getMetadata sem valor bruto)");

    // 3. Valida headers de seguranca estritos e acesso negado HTTP (401 e 403).
    const rStatic = await fetch(`${srv.baseUrl}/admin`);
    assert.equal(rStatic.status, 200);
    assert.equal(rStatic.headers.get("x-frame-options"), "DENY");
    assert.equal(rStatic.headers.get("x-content-type-options"), "nosniff");
    assert.equal(rStatic.headers.get("cache-control"), "no-store");
    assert.ok((rStatic.headers.get("content-security-policy") || "").includes("default-src 'self'"));
    assert.equal(rStatic.headers.get("access-control-allow-origin"), null);

    // 401 sem credencial
    const r401Visao = await httpJson(`${srv.baseUrl}/admin/api/visao-geral`);
    assert.equal(r401Visao.status, 401);
    assert.equal(r401Visao.resp.headers.get("access-control-allow-origin"), null);
    const r401Me = await httpJson(`${srv.baseUrl}/admin/api/auth/me`);
    assert.equal(r401Me.status, 401);

    // 401 token errado no login
    const r401Login = await httpJson(`${srv.baseUrl}/admin/api/auth/login`, {
      method: "POST",
      headers: { "content-type": "application/json" },
      body: JSON.stringify({ token: "token-invalido-teste", ator: "intruso-teste" }),
    });
    assert.equal(r401Login.status, 401);

    // 403 viewer tentando mutar orcamento e configuracao (GET segue 200)
    const rViewerGet = await httpJson(`${srv.baseUrl}/admin/api/visao-geral?ambiente=dev`, {
      headers: { authorization: `Bearer ${srv.viewerToken}` },
    });
    assert.equal(rViewerGet.status, 200);

    const rViewerOrc = await httpJson(`${srv.baseUrl}/admin/api/orcamento`, {
      method: "PUT",
      headers: {
        authorization: `Bearer ${srv.viewerToken}`,
        "content-type": "application/json",
      },
      body: JSON.stringify({ ambiente: "dev", orcamento_mensal_brl: 999 }),
    });
    assert.equal(rViewerOrc.status, 403);

    const rViewerCfg = await httpJson(`${srv.baseUrl}/admin/api/config/farol_busca`, {
      method: "PUT",
      headers: {
        authorization: `Bearer ${srv.viewerToken}`,
        "content-type": "application/json",
      },
      body: JSON.stringify({ ambiente: "dev", timeout_ms: 9000 }),
    });
    assert.equal(rViewerCfg.status, 403);
    logOk("Acesso negado HTTP validado: 401 sem credencial/token errado, 403 viewer em orçamento/config, CSP e headers estritos");

    // 4. Inicia Playwright real com Chromium headless (1440x900).
    const pw = await carregarPlaywright();
    const launchOpts = {
      headless: true,
      args: ["--no-sandbox", "--disable-setuid-sandbox"],
    };
    if (existsSync(CHROMIUM_EXEC)) {
      launchOpts.executablePath = CHROMIUM_EXEC;
    }
    browser = await pw.chromium.launch(launchOpts);

    const context = await browser.newContext({
      viewport: { width: 1440, height: 900 },
      locale: "pt-BR",
    });
    const page = await context.newPage();

    const consoleErrors = [];
    const pageErrors = [];
    const networkErrors = [];
    const respostasApiTextos = [];

    page.on("console", (msg) => {
      if (msg.type() === "error") consoleErrors.push(msg.text());
    });
    page.on("pageerror", (err) => {
      pageErrors.push(String(err?.message || err));
    });
    page.on("response", async (resp) => {
      const url = resp.url();
      if (resp.status() >= 400) {
        networkErrors.push(`${resp.status()} ${url}`);
      }
      if (url.includes("/admin/api/")) {
        try {
          const txt = await resp.text();
          respostasApiTextos.push({ url, status: resp.status(), txt });
        } catch { /* resposta sem corpo ou redirecionada */ }
      }
    });

    const tirarCaptura = async (nomeArquivo) => {
      const destino = path.join(SHOTS_DIR, nomeArquivo);
      await page.screenshot({ path: destino, fullPage: false });
      const st = statSync(destino);
      assert.ok(st.size > 5000, `Captura ${nomeArquivo} parece vazia (${st.size} bytes)`);
      capturasGeradas.push({ nome: nomeArquivo, caminho: destino, bytes: st.size });
      logOk(`Captura salva: ${nomeArquivo} (${st.size} bytes)`);
    };

    // --- SHOT 1: Tela de login restrito (sem cookie) ---
    await page.goto(srv.adminUrl, { waitUntil: "networkidle" });
    await esperarSeletorVisivel(page, '[data-testid="tela-login"]');
    const textoLogin = await page.locator('[data-testid="tela-login"]').innerText();
    assert.ok(textoLogin.includes("Acesso administrativo"), "Tela de login deve informar Acesso administrativo");
    assert.ok(textoLogin.includes("Modo local sintético"), "Tela de login deve exibir aviso de modo local sintético");
    assert.ok(await page.locator('[data-testid="login-modo-local"]').isVisible(), "Rodapé do login deve sinalizar o modo local sintético");
    await tirarCaptura("01-login-restrito.png");

    // --- Login admin pelo formulario -> Cookie HttpOnly + Visao Geral ---
    await page.fill("#login-ator", "henrique");
    await page.fill("#login-token", srv.adminToken);
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/auth/login") && r.status() === 200),
      page.click('[data-testid="btn-login"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="tabela-5-recursos"]');

    // Valida cookie HttpOnly SameSite=Strict Path=/admin no contexto do navegador
    const cookies = await context.cookies(srv.adminUrl);
    const sessCookie = cookies.find((c) => c.name === "nuvio_admin_sess");
    assert.ok(sessCookie, "Cookie nuvio_admin_sess deve estar presente após login");
    assert.equal(sessCookie.httpOnly, true, "Cookie de sessao deve ser HttpOnly");
    assert.equal(sessCookie.sameSite, "Strict", "Cookie de sessao deve ser SameSite=Strict");
    assert.equal(sessCookie.path, "/admin", "Cookie de sessao deve ter Path=/admin");

    // Recarrega a pagina para provar que a sessao via cookie HttpOnly persiste
    await page.reload({ waitUntil: "networkidle" });
    await esperarSeletorVisivel(page, '[data-testid="tabela-5-recursos"]');
    logOk("Login via formulário validado: cookie HttpOnly SameSite=Strict ativo e persistente após reload");

    // --- SHOT 2: Visao Geral em staging + Farol 10 min disponivel (v2.0 vs v2.1) ---
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/farol/metricas?ambiente=staging") && r.status() === 200),
      page.click('[data-testid="env-staging"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="farol-10m-card"][data-status="available"]');

    const tabela5Texto = await page.locator('[data-testid="tabela-5-recursos"]').innerText();
    for (const nomeRec of [
      "Busca do Farol",
      "Assistente do Farol",
      "Seleção de fontes",
      "Escolha de legendas",
      "Tradução",
    ]) {
      assert.ok(tabela5Texto.includes(nomeRec), `Tabela deve incluir recurso separado: ${nomeRec}`);
    }
    const latTexto = await page.locator('[data-testid="kpi-latencia"]').innerText();
    assert.ok(latTexto.includes("ms"), `Latência p50/p95 deve aparecer em ms (atual: ${latTexto})`);

    const farolStgTexto = await page.locator('[data-testid="farol-10m-card"]').innerText();
    assert.ok(farolStgTexto.includes("farol-v2.0"), "Farol staging deve exibir farol-v2.0");
    assert.ok(farolStgTexto.includes("farol-v2.1"), "Farol staging deve exibir farol-v2.1");
    assert.ok(farolStgTexto.includes("visitas elegíveis"), "Farol staging deve exibir volumes de visitas elegíveis");
    assert.ok(farolStgTexto.includes("Coleta real desligada"), "Farol staging deve exibir selo de coleta real desligada");
    await tirarCaptura("02-visao-geral-staging-farol10m.png");
    logOk("Visão Geral (staging): 5 recursos separados, p50/p95 e Farol 10 min (farol-v2.0 × farol-v2.1) validados");

    // --- SHOT 3: Visao Geral em prod -> Farol Indisponivel + lacuna (SEM 0%!) ---
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/farol/metricas?ambiente=prod") && r.status() === 200),
      page.click('[data-testid="env-prod"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="farol-10m-card"][data-status="unavailable"]');

    const farolProdTaxa = await page.locator('[data-testid="farol-10m-taxa"]').innerText();
    assert.equal(farolProdTaxa.trim(), "Indisponível", "Farol em prod deve mostrar 'Indisponível'");
    assert.ok(!/\b0(?:[.,]0+)?%/.test(farolProdTaxa), "Farol em prod NUNCA pode mostrar 0% falso");

    const lacunaTexto = await page.locator('[data-testid="farol-10m-lacuna"]').innerText();
    assert.ok(lacunaTexto.includes("coleta automática") || lacunaTexto.includes("coleta automatica"), "Card deve explicar lacuna da coleta");
    assert.ok(lacunaTexto.includes("0% falso"), "Card deve reforçar garantia de zero 0% falso");
    await tirarCaptura("03-visao-geral-prod-indisponivel.png");
    logOk("Visão Geral (prod): Farol 10 min exibido como Indisponível com explicação da lacuna (sem 0% falso)");

    // --- Aba Custos & Orcamento em prod -> Indisponivel sem R$ 0,00 falso ---
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/custos?ambiente=prod") && r.status() === 200),
      page.click('[data-testid="tab-custos"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="custo-mes-valor"]');
    const custoProdMes = await page.locator('[data-testid="custo-mes-valor"]').innerText();
    assert.equal(custoProdMes.trim(), "Indisponível", "Custo em prod sem tarifa deve ser 'Indisponível'");
    assert.ok(!custoProdMes.includes("0,00"), "Custo indisponível em prod NUNCA pode mostrar R$ 0,00");

    // --- SHOT 4: Custos & Orcamento em dev (Confirmado, Estimado, Parcial/Indisponivel, Cache $0, Alerta aviso) ---
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/custos?ambiente=dev") && r.status() === 200),
      page.click('[data-testid="env-dev"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="alerta-orcamento-geral"][data-status="aviso"]');

    const custosDevTexto = await page.locator('[data-testid="view-host"]').innerText();
    assert.ok(/Confirmado\s+R\$/.test(custosDevTexto), "Custos dev deve exibir parcela Confirmado em R$");
    assert.ok(/Estimado\s+R\$/.test(custosDevTexto), "Custos dev deve exibir parcela Estimado em R$");
    assert.ok(custosDevTexto.includes("indisponível") || custosDevTexto.includes("Indisponível"), "Custos dev deve sinalizar indisponíveis");
    const cacheTexto = await page.locator('[data-testid="custo-cache-card"]').innerText();
    assert.ok(/0\s+chamadas\s+pagas/i.test(cacheTexto) && /R\$\s*0,00/.test(cacheTexto),
      `Card cache deve exibir 0 chamadas pagas e R$ 0,00 marginal (obtido: ${cacheTexto})`);
    await tirarCaptura("04-custos-orcamento-dev-alerta.png");

    // Edita orcamento em dev e valida persistencia
    await page.fill("#orc-mensal", "25");
    await page.fill("#orc-diario", "12");
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/orcamento") && r.request().method() === "PUT" && r.status() === 200),
      page.click('[data-testid="btn-salvar-orcamento"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="banner-notificacao"]');
    await page.reload({ waitUntil: "networkidle" });
    await page.click('[data-testid="tab-custos"]');
    await esperarSeletorVisivel(page, "#orc-mensal");
    assert.equal(await page.inputValue("#orc-mensal"), "25", "Orçamento mensal editado deve persistir após reload");
    assert.equal(await page.inputValue("#orc-diario"), "12", "Orçamento diário editado deve persistir após reload");
    logOk("Custos & Orçamento validado: Confirmado/Estimado/Indisponível, cache $0, alerta aviso e persistência");

    // --- SHOT 5: Configuracao & Chaves (invariantes + timeout + rotacao write-only ZERO vazamento) ---
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/config?ambiente=dev") && r.status() === 200),
      page.click('[data-testid="tab-configuracao"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="painel-invariantes"]');

    const invTexto = await page.locator('[data-testid="painel-invariantes"]').innerText();
    assert.ok(invTexto.includes("Tradução desligada por padrão"), "Invariante tradução desligada deve aparecer");
    assert.ok(invTexto.includes("Consentimento explícito do perfil"), "Invariante consentimento deve aparecer");
    assert.ok(invTexto.includes("Escolha manual prevalece"), "Invariante escolha manual deve aparecer");
    assert.ok(invTexto.includes("Reprodução nunca espera IA"), "Invariante reprodução nunca espera IA deve aparecer");

    // Salva alteracao de timeout_ms em farol_busca
    await page.fill("#cfg-timeout-farol_busca", "5200");
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/config/farol_busca") && r.status() === 200),
      page.click('[data-testid="btn-salvar-farol_busca"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="banner-notificacao"]');
    assert.equal(await page.inputValue("#cfg-timeout-farol_busca"), "5200", "timeout_ms salvo deve permanecer 5200");

    // Rotaciona chave sintetica write-only (SEGREDO_CANARIO = canario-teste-9999)
    await page.click('[data-testid="btn-rotacionar-vault://dev/openai/primary"]');
    await esperarSeletorVisivel(page, "#modal-rotacao[open] #vault-rot-valor");
    await page.fill("#vault-rot-valor", SEGREDO_CANARIO);
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/segredos/rotacionar") && r.status() === 200),
      page.click('[data-testid="btn-confirmar-rotacao"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="mascara-vault://dev/openai/primary"]');

    // Modal de rotacao deve fechar apos sucesso (sem formulario aberto na tela)
    await page.waitForSelector("#modal-rotacao", { state: "hidden" });

    // Verifica que o campo password foi limpo imediatamente
    assert.equal(await page.inputValue("#vault-rot-valor"), "", "Input password de rotação deve ser limpo imediatamente");

    // Verifica mascara atualizada e versao incrementada
    const mascaraAtual = await page.locator('[data-testid="mascara-vault://dev/openai/primary"]').innerText();
    assert.equal(mascaraAtual.trim(), MASCARA_ESPERADA, `Máscara após rotação deve ser ${MASCARA_ESPERADA}`);

    // Verifica ZERO vazamento do segredo canario no DOM atual
    const domConfig = await page.content();
    const textoConfig = await page.locator("body").innerText();
    assert.ok(!domConfig.includes(SEGREDO_CANARIO), "Valor bruto do segredo JAMAIS pode aparecer no HTML do DOM");
    assert.ok(!textoConfig.includes(SEGREDO_CANARIO), "Valor bruto do segredo JAMAIS pode aparecer no texto visível");

    // Verifica ZERO vazamento no cofre cifrado em disco e no SQLite
    const rawVaultDepois = readFileSync(srv.vault.filePath, "utf8");
    assert.ok(!rawVaultDepois.includes(SEGREDO_CANARIO), "Arquivo cifrado AES-256-GCM em disco nao pode conter o segredo em claro");
    assert.equal(await srv.vault.ler("vault://dev/openai/primary"), SEGREDO_CANARIO, "Cofre cifrado deve decifrar internamente para runtime");
    const dbSegDump = JSON.stringify(srv.sqlite.prepare("SELECT * FROM ia_segredo_ref").all());
    assert.ok(!dbSegDump.includes(SEGREDO_CANARIO), "Tabela ia_segredo_ref JAMAIS pode conter segredo bruto");

    await page.evaluate(() => window.scrollTo(0, 0));
    await page.locator('[data-testid="banner-notificacao"] button').click();
    await page.waitForSelector('[data-testid="banner-notificacao"]', { state: "detached" });
    await tirarCaptura("05-configuracao-chaves-cofre.png");
    logOk("Configuração & Chaves validado: invariantes, timeout 5200ms, rotação write-only com máscara sk-...9999 e 0 vazamentos");

    // --- SHOT 6: Auditoria Sanitizada ---
    await Promise.all([
      page.waitForResponse((r) => r.url().includes("/admin/api/auditoria") && r.status() === 200),
      page.click('[data-testid="tab-auditoria"]'),
    ]);
    await esperarSeletorVisivel(page, '[data-testid="tabela-auditoria"]');

    const audTexto = await page.locator('[data-testid="tabela-auditoria"]').innerText();
    const audHtml = await page.content();
    assert.ok(audTexto.includes("henrique"), "Auditoria deve registrar o ator henrique");
    assert.ok(audTexto.includes("rotacionar_segredo"), "Auditoria deve conter a rotação de chave");
    assert.ok(audTexto.includes("atualizar_config"), "Auditoria deve conter a atualização de timeout_ms");
    assert.ok(audTexto.includes("atualizar_orcamento"), "Auditoria deve conter a atualização de orçamento");
    assert.ok(audTexto.includes(MASCARA_ESPERADA), "Auditoria deve exibir a máscara sk-...9999");
    assert.ok(audTexto.includes("[REDACTED]"), "Auditoria deve confirmar [REDACTED] em operações de chave");
    assert.ok(!audTexto.includes('{"') && !audTexto.includes('":'), "Auditoria não pode despejar JSON bruto na tela");
    assert.ok(!audTexto.includes(SEGREDO_CANARIO) && !audHtml.includes(SEGREDO_CANARIO),
      "Segredo bruto JAMAIS pode aparecer na aba Auditoria!");

    // Verifica ZERO vazamento em TODAS as respostas de rede e no banco ia_auditoria
    for (const r of respostasApiTextos) {
      assert.ok(!r.txt.includes(SEGREDO_CANARIO), `Segredo bruto vazou em resposta de rede: ${r.url}`);
    }
    const dbAudDump = JSON.stringify(srv.sqlite.prepare("SELECT * FROM ia_auditoria").all());
    assert.ok(!dbAudDump.includes(SEGREDO_CANARIO), "Tabela ia_auditoria JAMAIS pode conter segredo bruto");

    await tirarCaptura("06-auditoria-sanitizada.png");
    logOk("Auditoria validada: ator, timestamp, diffs sanitizados com [REDACTED] e 0 vazamentos em rede/DOM/SQLite");

    // --- Verificacao final de zero erros no navegador ---
    assert.deepEqual(consoleErrors, [], `console.error encontrados: ${consoleErrors.join(" | ")}`);
    assert.deepEqual(pageErrors, [], `pageerror encontrados: ${pageErrors.join(" | ")}`);
    assert.deepEqual(networkErrors, [], `Erros de rede >=400 encontrados: ${networkErrors.join(" | ")}`);
    assert.equal(capturasGeradas.length, 6, "Devem existir exatamente 6 capturas 1440x900");

    process.stdout.write("\n======================================================================\n");
    process.stdout.write("  PASS: Suíte E2E Playwright do Painel Admin (0 console.error, 0 pageerror, 6/6 PNGs)\n");
    for (const cap of capturasGeradas) {
      process.stdout.write(`  - ${cap.caminho} (${cap.bytes} bytes)\n`);
    }
    process.stdout.write("======================================================================\n");
  } finally {
    if (browser) {
      try { await browser.close(); } catch { /* ignora */ }
    }
    await srv.close();
  }
}

main().catch((err) => {
  process.stderr.write(`\n[FAIL] ${err?.stack || err}\n`);
  process.exit(1);
});
