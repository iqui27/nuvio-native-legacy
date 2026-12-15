// Shell principal do Painel Administrativo de IA Nuvio (pt-BR).
// Controla autenticacao (cookie HttpOnly), troca de ambiente (dev/staging/prod),
// navegacao entre as 4 abas e feedback visual seguro (zero innerHTML).

import {
  apiAdmin,
  definirCallbackNaoAutenticado,
  el,
  limparNo,
  obterMetaLocal,
  svgEl,
} from "./api.js";
import { montarAuditoria } from "./views/auditoria.js";
import { montarConfiguracao } from "./views/configuracao.js";
import { montarCustos } from "./views/custos.js";
import { montarVisaoGeral } from "./views/visao-geral.js";

const ABAS = [
  { id: "visao-geral", titulo: "Visão Geral", montar: montarVisaoGeral },
  { id: "custos", titulo: "Custos & Orçamento", montar: montarCustos },
  { id: "configuracao", titulo: "Configuração & Chaves", montar: montarConfiguracao },
  { id: "auditoria", titulo: "Auditoria", montar: montarAuditoria },
];

const AMBIENTES = ["dev", "staging", "prod"];

function criarLogoSvg(tam = 22) {
  return svgEl("svg", {
    width: tam,
    height: tam,
    viewBox: "0 0 24 24",
    fill: "none",
    "aria-hidden": "true",
  },
    svgEl("path", {
      d: "M6 18V6l12 12V6",
      stroke: "#A78BFA",
      "stroke-width": "2.5",
      "stroke-linecap": "round",
      "stroke-linejoin": "round",
    })
  );
}

const estado = {
  sessao: null,
  metaLocal: null,
  erroBoot503: "",
  ambiente: "dev",
  aba: "visao-geral",
  filtrosVisao: { periodo: "7d", recurso: "", provedor: "", modelo: "" },
  filtrosAuditoria: { ambiente: "", acao: "", limite: 100 },
  notificacao: null,
};

const appRoot = document.getElementById("app");
let bannerStackEl = null;
let viewHostEl = null;
let carregamentoSeq = 0;

function notificar(tipo, mensagem) {
  estado.notificacao = { tipo, mensagem };
  renderBanners();
}

function renderBanners() {
  if (!bannerStackEl) return;
  limparNo(bannerStackEl);
  if (!estado.notificacao) return;

  const { tipo, mensagem } = estado.notificacao;
  const cls = tipo === "ok"
    ? "banner banner-ok"
    : tipo === "warn"
      ? "banner banner-warn"
      : tipo === "info"
        ? "banner banner-info"
        : "banner banner-danger";

  bannerStackEl.appendChild(el("div", { class: cls, role: "status", dataset: { testid: "banner-notificacao" } },
    el("span", null, mensagem),
    el("button", {
      type: "button",
      class: "btn btn-sm btn-ghost",
      onClick: () => {
        estado.notificacao = null;
        renderBanners();
      },
    }, "Fechar")
  ));
}

function renderTelaLogin(mensagemErroInicial = "") {
  limparNo(appRoot);
  bannerStackEl = null;
  viewHostEl = null;

  const ehLocal = Boolean(estado.metaLocal?.modo_local_sintetico);
  const erroBox = el("div", {
    class: mensagemErroInicial ? "banner banner-danger" : "sr-only",
    role: "alert",
    dataset: { testid: "login-erro" },
  }, mensagemErroInicial);

  const inpAtor = el("input", {
    class: "input",
    id: "login-ator",
    type: "text",
    autocomplete: "username",
    placeholder: "Ex.: henrique",
    value: "henrique",
  });
  const inpToken = el("input", {
    class: "input mono",
    id: "login-token",
    type: "password",
    autocomplete: "current-password",
    placeholder: "Cole o token administrativo",
    required: true,
  });
  const btnEntrar = el("button", {
    type: "submit",
    class: "btn btn-primary",
    dataset: { testid: "btn-login" },
  }, "Entrar no Painel");

  const form = el("form", {
    class: "login-form",
    dataset: { testid: "form-login" },
    onSubmit: async (e) => {
      e.preventDefault();
      const tokenVal = inpToken.value.trim();
      inpToken.value = "";
      const atorVal = inpAtor.value.trim() || "admin";

      if (!tokenVal) {
        erroBox.className = "banner banner-danger";
        erroBox.textContent = "Informe o token administrativo para entrar.";
        return;
      }

      btnEntrar.disabled = true;
      btnEntrar.textContent = "Autenticando…";
      try {
        const res = await apiAdmin.fazerLogin({ token: tokenVal, ator: atorVal });
        estado.sessao = {
          autenticado: true,
          ator: res.ator || atorVal,
          role: res.role || "admin",
          ambientes: res.ambientes || AMBIENTES,
        };
        estado.erroBoot503 = "";
        estado.notificacao = null;
        renderShell();
        await carregarAbaAtual();
      } catch (err) {
        erroBox.className = "banner banner-danger";
        erroBox.textContent = err.message || "Acesso negado (401).";
      } finally {
        btnEntrar.disabled = false;
        btnEntrar.textContent = "Entrar no Painel";
      }
    },
  },
    erroBox,
    el("div", { class: "field" },
      el("label", { for: "login-ator" }, "Operador / Ator (para auditoria)"),
      inpAtor
    ),
    el("div", { class: "field" },
      el("label", { for: "login-token" }, "Token Administrativo"),
      inpToken
    ),
    btnEntrar
  );

  const container = el("section", { class: "login-container", dataset: { testid: "tela-login" } },
    el("div", { class: "login-header" },
      el("div", { class: "brand-mark" }, criarLogoSvg(22)),
      el("div", null,
        el("h1", { class: "login-title" }, "Acesso Restrito · Painel de IA Nuvio"),
        el("p", { class: "login-subtitle" }, "Sessão protegida via cookie HMAC HttpOnly (SameSite=Strict). Tokens da TV e DIAG_TOKEN são recusados.")
      )
    ),
    ehLocal
      ? el("div", { class: "mode-callout", dataset: { testid: "login-modo-local" } },
          el("strong", null, "MODO LOCAL SINTÉTICO:"),
          el("span", null, "Sem deploy, sem gasto real e sem chaves de produção. Use o token efêmero exibido no terminal.")
        )
      : null,
    estado.erroBoot503
      ? el("div", { class: "banner banner-danger" }, estado.erroBoot503)
      : form,
    el("div", { class: "login-security-grid" },
      el("div", { class: "security-pill" }, el("span", { class: "security-dot" }), "Fail-closed (503 sem token)"),
      el("div", { class: "security-pill" }, el("span", { class: "security-dot" }), "Cookie HttpOnly + SameSite=Strict"),
      el("div", { class: "security-pill" }, el("span", { class: "security-dot" }), "Sem CORS * · CSP estrita"),
      el("div", { class: "security-pill" }, el("span", { class: "security-dot" }), "Auditoria sanitizada [REDACTED]")
    )
  );

  appRoot.appendChild(el("main", { class: "login-page" }, container));
}

function renderShell() {
  limparNo(appRoot);
  const ehLocal = Boolean(estado.metaLocal?.modo_local_sintetico);
  const role = estado.sessao?.role || "admin";

  const envBtns = AMBIENTES.map((amb) =>
    el("button", {
      type: "button",
      class: `env-btn env-${amb}${estado.ambiente === amb ? " active" : ""}`,
      dataset: { testid: `env-${amb}`, ambiente: amb },
      onClick: async () => {
        if (estado.ambiente === amb) return;
        estado.ambiente = amb;
        estado.notificacao = null;
        renderShell();
        await carregarAbaAtual();
      },
    }, amb)
  );

  const tabBtns = ABAS.map((aba) =>
    el("button", {
      type: "button",
      class: `tab-btn${estado.aba === aba.id ? " active" : ""}`,
      dataset: { testid: `tab-${aba.id}`, aba: aba.id },
      onClick: async () => {
        if (estado.aba === aba.id) return;
        estado.aba = aba.id;
        estado.notificacao = null;
        renderShell();
        await carregarAbaAtual();
      },
    }, aba.titulo)
  );

  const btnSair = el("button", {
    type: "button",
    class: "btn btn-sm btn-ghost",
    dataset: { testid: "btn-sair" },
    onClick: async () => {
      try { await apiAdmin.fazerLogout(); } catch { /* ignora */ }
      estado.sessao = null;
      renderTelaLogin();
    },
  }, "Sair");

  const topbar = el("header", { class: "topbar" },
    el("div", { class: "topbar-inner" },
      el("div", { class: "topbar-left" },
        el("div", { class: "brand-mark brand-mark-sm" }, criarLogoSvg(18)),
        el("div", null,
          el("div", { class: "brand-title" }, "Nuvio · Painel Administrativo de IA"),
          el("div", { class: "brand-sub" }, "Telemetria, custos, cofre de chaves e métrica Farol")
        )
      ),
      el("div", { class: "topbar-center" },
        el("div", { class: "env-switcher", role: "group", "aria-label": "Selecionar ambiente" }, envBtns),
        ehLocal
          ? el("span", { class: "badge badge-nuvio", dataset: { testid: "badge-modo-local" } },
              "Modo local sintético · Sem gasto real"
            )
          : el("span", { class: "badge badge-muted" }, "Worker")
      ),
      el("div", { class: "topbar-right" },
        el("div", { class: "user-chip" },
          el("span", { class: "user-name" }, estado.sessao?.ator || "admin"),
          el("span", {
            class: role === "admin" ? "badge badge-ok" : "badge badge-warn",
            dataset: { testid: "badge-role" },
          }, role === "admin" ? "admin" : "viewer (somente leitura)")
        ),
        btnSair
      )
    )
  );

  const tabsBar = el("nav", { class: "tabs-bar", "aria-label": "Seções do painel" },
    el("div", { class: "tabs-inner" }, tabBtns)
  );

  bannerStackEl = el("div", { class: "banner-stack" });
  viewHostEl = el("div", { dataset: { testid: "view-host" } });

  const main = el("main", { class: "main-wrap" }, bannerStackEl, viewHostEl);

  appRoot.appendChild(el("div", { class: "shell" }, topbar, tabsBar, main));
  renderBanners();
}

async function carregarAbaAtual() {
  if (!viewHostEl) return;
  const seq = ++carregamentoSeq;
  const abaDef = ABAS.find((a) => a.id === estado.aba) || ABAS[0];

  limparNo(viewHostEl);
  viewHostEl.appendChild(el("div", { class: "card" },
    el("p", { class: "text-muted" }, `Carregando ${abaDef.titulo} (${estado.ambiente})…`)
  ));

  const ctx = {
    get ambiente() { return estado.ambiente; },
    get sessao() { return estado.sessao; },
    get filtrosVisao() { return estado.filtrosVisao; },
    set filtrosVisao(v) { estado.filtrosVisao = v; },
    get filtrosAuditoria() { return estado.filtrosAuditoria; },
    set filtrosAuditoria(v) { estado.filtrosAuditoria = v; },
    notificar,
  };

  try {
    await abaDef.montar(viewHostEl, ctx);
    if (seq !== carregamentoSeq) return;
  } catch (err) {
    if (seq !== carregamentoSeq) return;
    if (err?.status === 401) {
      estado.sessao = null;
      renderTelaLogin("Sessão expirada ou não autenticada (401). Entre novamente.");
      return;
    }
    notificar("danger", err?.message || "Falha ao carregar os dados da aba.");
    limparNo(viewHostEl);
    viewHostEl.appendChild(el("div", { class: "card" },
      el("h2", { class: "card-title" }, "Não foi possível carregar esta visão"),
      el("p", { class: "card-subtitle" }, err?.message || "Erro inesperado.")
    ));
  }
}

async function iniciar() {
  definirCallbackNaoAutenticado(() => {
    estado.sessao = null;
    renderTelaLogin("Sessão encerrada ou expirada (401). Faça login novamente.");
  });

  estado.metaLocal = await obterMetaLocal();

  // Em modo local, quando ainda nao ha cookie de sessao enviado pelo navegador,
  // abre diretamente a tela de login restrito (evitando 401 ruidoso no console).
  if (estado.metaLocal && estado.metaLocal.tem_cookie_sessao === false) {
    renderTelaLogin();
    return;
  }

  try {
    const me = await apiAdmin.obterSessao();
    if (me?.autenticado) {
      estado.sessao = me;
      renderShell();
      await carregarAbaAtual();
      return;
    }
    renderTelaLogin();
  } catch (err) {
    if (err?.status === 503) {
      estado.erroBoot503 = err.message;
    }
    renderTelaLogin();
  }
}

iniciar();
