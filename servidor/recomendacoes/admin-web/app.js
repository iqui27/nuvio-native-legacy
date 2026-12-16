// Shell principal do Painel Administrativo de IA Nuvio (pt-BR).
// Autenticacao por cookie HttpOnly, sidebar fixa (ambiente + navegacao),
// notificacoes discretas (toasts) e zero innerHTML.

import {
  apiAdmin,
  definirCallbackNaoAutenticado,
  el,
  icone,
  limparNo,
  marcaNuvio,
  obterMetaLocal,
  statusPonto,
} from "./api.js";
import { montarAuditoria } from "./views/auditoria.js";
import { montarConfiguracao } from "./views/configuracao.js";
import { montarCustos } from "./views/custos.js";
import { montarVisaoGeral } from "./views/visao-geral.js";

const ABAS = [
  { id: "visao-geral", titulo: "Visão Geral", icone: "visao", montar: montarVisaoGeral },
  { id: "custos", titulo: "Custos e Orçamento", icone: "custos", montar: montarCustos },
  { id: "configuracao", titulo: "Configuração e Chaves", icone: "chave", montar: montarConfiguracao },
  { id: "auditoria", titulo: "Auditoria", icone: "auditoria", montar: montarAuditoria },
];

const AMBIENTES = [
  { id: "dev", rotulo: "Dev" },
  { id: "staging", rotulo: "Staging" },
  { id: "prod", rotulo: "Prod" },
];

const estado = {
  sessao: null,
  metaLocal: null,
  erroBoot503: "",
  ambiente: "dev",
  aba: "visao-geral",
  filtrosVisao: { periodo: "7d", recurso: "", provedor: "", modelo: "" },
  filtrosAuditoria: { ambiente: "", acao: "", limite: 100 },
};

const appRoot = document.getElementById("app");
let toastStackEl = null;
let viewHostEl = null;
let carregamentoSeq = 0;
let toastTimer = null;

function notificar(tipo, mensagem) {
  if (!toastStackEl) return;
  limparNo(toastStackEl);
  if (toastTimer) clearTimeout(toastTimer);
  const tom = tipo === "ok" ? "ok" : tipo === "warn" ? "warn" : tipo === "info" ? "accent" : "danger";
  const toast = el("div", {
    class: "toast",
    role: tom === "danger" ? "alert" : "status",
    dataset: { testid: "banner-notificacao", tipo: tom },
  },
    el("span", { class: `dot dot-${tom}`, "aria-hidden": "true" }),
    el("span", { class: "toast-msg" }, mensagem),
    el("button", {
      type: "button",
      class: "btn-quiet",
      onClick: () => limparNo(toastStackEl),
    }, "Fechar")
  );
  toastStackEl.appendChild(toast);
  if (tom !== "danger") {
    toastTimer = setTimeout(() => {
      if (toast.parentNode) toast.parentNode.removeChild(toast);
    }, 6000);
  }
}

function renderTelaLogin(mensagemErroInicial = "") {
  limparNo(appRoot);
  toastStackEl = null;
  viewHostEl = null;

  const ehLocal = Boolean(estado.metaLocal?.modo_local_sintetico);
  const erroBox = el("div", {
    class: mensagemErroInicial ? "login-error" : "sr-only",
    role: "alert",
    dataset: { testid: "login-erro" },
  }, mensagemErroInicial);

  const mostrarErro = (msg) => {
    erroBox.className = "login-error";
    erroBox.textContent = msg;
  };

  const inpAtor = el("input", {
    class: "input",
    id: "login-ator",
    type: "text",
    autocomplete: "username",
    placeholder: "Seu nome de operador",
    value: "henrique",
  });
  const inpToken = el("input", {
    class: "input mono",
    id: "login-token",
    type: "password",
    autocomplete: "current-password",
    placeholder: "••••••••••••••••",
    required: true,
  });
  const btnEntrar = el("button", {
    type: "submit",
    class: "btn btn-primary",
    dataset: { testid: "btn-login" },
  }, "Entrar");

  const form = el("form", {
    class: "login-form",
    dataset: { testid: "form-login" },
    onSubmit: async (e) => {
      e.preventDefault();
      const tokenVal = inpToken.value.trim();
      inpToken.value = "";
      const atorVal = inpAtor.value.trim() || "admin";

      if (!tokenVal) {
        mostrarErro("Informe o token administrativo para entrar.");
        return;
      }

      btnEntrar.disabled = true;
      btnEntrar.textContent = "Verificando…";
      try {
        const res = await apiAdmin.fazerLogin({ token: tokenVal, ator: atorVal });
        estado.sessao = {
          autenticado: true,
          ator: res.ator || atorVal,
          role: res.role || "admin",
          ambientes: res.ambientes || AMBIENTES.map((a) => a.id),
        };
        estado.erroBoot503 = "";
        renderShell();
        await carregarAbaAtual();
      } catch (err) {
        mostrarErro(err.message || "Acesso negado (401).");
      } finally {
        btnEntrar.disabled = false;
        btnEntrar.textContent = "Entrar";
      }
    },
  },
    erroBox,
    el("div", { class: "field" },
      el("label", { for: "login-ator" }, "Operador"),
      inpAtor
    ),
    el("div", { class: "field" },
      el("label", { for: "login-token" }, "Token administrativo"),
      inpToken,
      ehLocal ? el("span", { class: "field-hint" }, "Use o token efêmero exibido no terminal.") : null
    ),
    btnEntrar
  );

  const rodape = ["Cookie HttpOnly", "Fail-closed"];
  if (ehLocal) rodape.push("Modo local sintético");

  const container = el("section", { class: "login-wrap", dataset: { testid: "tela-login" } },
    el("div", { class: "login-card" },
      marcaNuvio(),
      el("h1", { class: "login-title" }, "Acesso administrativo"),
      el("p", { class: "login-subtitle login-sub" }, "Painel de IA da Nuvio. Entre com seu token para gerenciar telemetria, custos e chaves."),
      estado.erroBoot503
        ? el("div", { class: "login-form" }, el("div", { class: "login-error" }, estado.erroBoot503))
        : form
    ),
    el("p", {
      class: "login-foot",
      dataset: ehLocal ? { testid: "login-modo-local" } : null,
    },
      rodape.flatMap((txt, i) => (i === 0 ? [el("span", null, txt)] : [el("span", { class: "sep" }, "·"), el("span", null, txt)]))
    )
  );

  appRoot.appendChild(el("main", { class: "login-page" }, container));
}

async function trocarAba(id) {
  if (estado.aba === id) return;
  estado.aba = id;
  renderShell();
  await carregarAbaAtual();
}

async function trocarAmbiente(id) {
  if (estado.ambiente === id) return;
  estado.ambiente = id;
  renderShell();
  await carregarAbaAtual();
}

function renderShell() {
  limparNo(appRoot);
  const ehLocal = Boolean(estado.metaLocal?.modo_local_sintetico);
  const role = estado.sessao?.role || "admin";
  const ator = estado.sessao?.ator || "admin";

  const envSwitch = el("div", { class: "segmented env-switch", role: "group", "aria-label": "Ambiente" },
    AMBIENTES.map((amb) => el("button", {
      type: "button",
      class: estado.ambiente === amb.id ? "active" : "",
      "aria-pressed": estado.ambiente === amb.id ? "true" : "false",
      dataset: { testid: `env-${amb.id}`, ambiente: amb.id },
      onClick: () => trocarAmbiente(amb.id),
    }, amb.rotulo))
  );

  const nav = el("nav", { class: "nav", "aria-label": "Seções do painel" },
    ABAS.map((aba) => el("button", {
      type: "button",
      class: `nav-item${estado.aba === aba.id ? " active" : ""}`,
      "aria-current": estado.aba === aba.id ? "page" : null,
      dataset: { testid: `tab-${aba.id}`, aba: aba.id },
      onClick: () => trocarAba(aba.id),
    }, icone(aba.icone), aba.titulo))
  );

  const btnSair = el("button", {
    type: "button",
    class: "btn-quiet",
    title: "Encerrar sessão",
    dataset: { testid: "btn-sair" },
    onClick: async () => {
      try { await apiAdmin.fazerLogout(); } catch { /* ignora */ }
      estado.sessao = null;
      renderTelaLogin();
    },
  }, "Sair");

  const sidebar = el("aside", { class: "sidebar" },
    el("div", { class: "brand" },
      marcaNuvio(),
      el("div", null,
        el("div", { class: "brand-name" }, "Nuvio"),
        el("div", { class: "brand-sub" }, "Admin IA")
      )
    ),
    envSwitch,
    el("div", { class: "nav-label" }, "Painel"),
    nav,
    el("div", { class: "sidebar-foot" },
      ehLocal
        ? el("div", { class: "mode-line", dataset: { testid: "badge-modo-local" } },
            el("span", { class: "dot dot-ok", "aria-hidden": "true" }),
            "Local sintético · sem gasto real"
          )
        : el("div", { class: "mode-line" },
            el("span", { class: "dot dot-muted", "aria-hidden": "true" }),
            "Worker"
          ),
      el("div", { class: "user-row" },
        el("span", { class: "avatar", "aria-hidden": "true" }, ator.slice(0, 1).toUpperCase()),
        el("span", { class: "user-name" }, ator),
        el("span", { class: "tag", dataset: { testid: "badge-role" } }, role === "admin" ? "admin" : "viewer"),
        btnSair
      )
    )
  );

  toastStackEl = el("div", { class: "toast-stack", "aria-live": "polite" });
  viewHostEl = el("div", { class: "page-inner", dataset: { testid: "view-host" } });

  appRoot.appendChild(el("div", { class: "app-shell" },
    sidebar,
    el("main", { class: "main" }, el("div", { class: "page" }, viewHostEl)),
    toastStackEl
  ));
}

async function carregarAbaAtual() {
  if (!viewHostEl) return;
  const seq = ++carregamentoSeq;
  const abaDef = ABAS.find((a) => a.id === estado.aba) || ABAS[0];

  limparNo(viewHostEl);
  viewHostEl.appendChild(el("div", { class: "loading" },
    el("span", { class: "boot-spinner", "aria-hidden": "true" }),
    `Carregando ${abaDef.titulo.toLowerCase()}…`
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
    limparNo(viewHostEl);
    viewHostEl.appendChild(el("div", { class: "notice danger" },
      statusPonto("danger", "Não foi possível carregar esta seção."),
      el("span", { class: "muted" }, err?.message || "Erro inesperado.")
    ));
  }
}

async function iniciar() {
  definirCallbackNaoAutenticado(() => {
    estado.sessao = null;
    renderTelaLogin("Sessão encerrada ou expirada (401). Faça login novamente.");
  });

  estado.metaLocal = await obterMetaLocal();

  // Em modo local, sem cookie de sessao, abre direto o login (evita 401 ruidoso no console).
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
