// Shell principal do Painel Administrativo de IA Nuvio (pt-BR).
// Autenticacao por cookie HttpOnly, sidebar fixa (ambiente + navegacao),
// notificacoes discretas (toasts) e zero innerHTML.
//
// O endereco guarda onde a pessoa esta (#prod/custos): recarregar, favoritar e
// o botao Voltar do navegador funcionam. Sem endereco, abre em Producao.

import {
  apiAdmin,
  confirmar,
  definirCallbackNaoAutenticado,
  el,
  icone,
  limparNo,
  marcaNuvio,
  obterMetaLocal,
} from "./api.js";
import { montarAuditoria } from "./views/auditoria.js";
import { montarConfiguracao } from "./views/configuracao.js";
import { montarCustos } from "./views/custos.js";
import { montarTvs } from "./views/tvs.js";
import { montarUso } from "./views/uso.js";
import { montarVisaoGeral } from "./views/visao-geral.js";

const ABAS = [
  { id: "visao-geral", titulo: "Visão Geral", icone: "visao", montar: montarVisaoGeral },
  { id: "custos", titulo: "Custos e Orçamento", icone: "custos", montar: montarCustos },
  { id: "configuracao", titulo: "Configuração e Chaves", icone: "chave", montar: montarConfiguracao },
  // `geral`: dados do app inteiro, sem Dev/Staging/Prod.
  { id: "tvs", titulo: "TVs", icone: "tv", geral: true, montar: montarTvs },
  { id: "uso", titulo: "Uso do app", icone: "uso", geral: true, montar: montarUso },
  { id: "auditoria", titulo: "Auditoria", icone: "auditoria", montar: montarAuditoria },
];

const AMBIENTES = [
  { id: "dev", rotulo: "Dev" },
  { id: "staging", rotulo: "Staging" },
  { id: "prod", rotulo: "Prod" },
];

const DESTINO_PADRAO = Object.freeze({ ambiente: "prod", aba: "visao-geral" });

function lerEndereco() {
  const [ambiente, aba] = location.hash.replace(/^#\/?/, "").split("/");
  return {
    ambiente: AMBIENTES.some((a) => a.id === ambiente) ? ambiente : DESTINO_PADRAO.ambiente,
    aba: ABAS.some((a) => a.id === aba) ? aba : DESTINO_PADRAO.aba,
  };
}

const enderecoDe = ({ ambiente, aba }) => `#${ambiente}/${aba}`;

const estado = {
  sessao: null,
  metaLocal: null,
  erroBoot503: "",
  ...DESTINO_PADRAO,
  filtrosVisao: { periodo: "7d", recurso: "", provedor: "", modelo: "" },
  filtrosAuditoria: { ambiente: "", acao: "", limite: 100 },
  filtrosTvs: { periodo: "7d" },
};

const appRoot = document.getElementById("app");
let toastStackEl = null;
let viewHostEl = null;
let carregamentoSeq = 0;
let toastTimer = null;
// Devolve os nomes do que foi editado e ainda nao salvo na secao aberta.
let listarPendencias = () => [];
// Recado de uma secao para a proxima (ex.: abrir ja com a tarifa do modelo).
let entradaDaAba = null;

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
        mostrarErro("Informe o token para entrar.");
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
        Object.assign(estado, lerEndereco());
        renderShell();
        await carregarAbaAtual();
      } catch (err) {
        mostrarErro(err.message || "Não foi possível entrar.");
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
      ehLocal ? el("span", { class: "field-hint" }, "Use o token que apareceu no terminal.") : null
    ),
    btnEntrar
  );

  const rodape = ehLocal ? ["Modo local", "dados de exemplo"] : ["Acesso restrito"];

  const container = el("section", { class: "login-wrap", dataset: { testid: "tela-login" } },
    el("div", { class: "login-card" },
      marcaNuvio(),
      el("h1", { class: "login-title" }, "Acesso administrativo"),
      el("p", { class: "login-subtitle login-sub" }, "TVs, uso do app, custos e chaves do Nuvio."),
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

async function podeSair() {
  const pendentes = listarPendencias();
  if (pendentes.length === 0) return true;
  return confirmar({
    titulo: "Sair sem salvar?",
    corpo: [
      el("p", null, pendentes.length === 1 ? "Esta mudança será perdida:" : "Estas mudanças serão perdidas:"),
      el("ul", { class: "lista-impacto" }, pendentes.map((p) => el("li", null, p))),
    ],
    acao: "Descartar mudanças",
    rotuloCancelar: "Continuar editando",
  });
}

// Unico caminho para mudar de ambiente ou de aba. Escolher a aba atual recarrega.
async function irPara(destino, { entrada = null, doHistorico = false } = {}) {
  const novo = { ambiente: destino.ambiente || estado.ambiente, aba: destino.aba || estado.aba };
  if (!(await podeSair())) {
    if (doHistorico) history.pushState(null, "", enderecoDe(estado));
    return;
  }
  const mudou = novo.ambiente !== estado.ambiente || novo.aba !== estado.aba;
  Object.assign(estado, novo);
  if (mudou && !doHistorico) history.pushState(null, "", enderecoDe(estado));
  entradaDaAba = entrada;
  atualizarShell();
  if (mudou) window.scrollTo(0, 0);
  await carregarAbaAtual();
}

function atualizarShell() {
  const aba = ABAS.find((a) => a.id === estado.aba);
  for (const btn of appRoot.querySelectorAll(".env-switch button")) {
    const ativo = btn.dataset.ambiente === estado.ambiente;
    btn.classList.toggle("active", ativo);
    btn.setAttribute("aria-pressed", String(ativo));
    btn.disabled = Boolean(aba.geral);
    btn.title = aba.geral ? "Esta seção mostra o app inteiro" : "";
  }
  for (const btn of appRoot.querySelectorAll(".nav-item")) {
    const ativo = btn.dataset.aba === estado.aba;
    btn.classList.toggle("active", ativo);
    if (ativo) btn.setAttribute("aria-current", "page");
    else btn.removeAttribute("aria-current");
  }
  const amb = AMBIENTES.find((a) => a.id === estado.ambiente);
  document.title = `${aba.titulo} · ${aba.geral ? "App inteiro" : amb.rotulo} · Nuvio Admin`;
}

function renderShell() {
  limparNo(appRoot);
  const ehLocal = Boolean(estado.metaLocal?.modo_local_sintetico);
  const role = estado.sessao?.role || "admin";
  const ator = estado.sessao?.ator || "admin";

  const envSwitch = el("div", { class: "segmented env-switch", role: "group", "aria-label": "Ambiente" },
    AMBIENTES.map((amb) => el("button", {
      type: "button",
      dataset: { testid: `env-${amb.id}`, ambiente: amb.id },
      onClick: () => irPara({ ambiente: amb.id }),
    }, amb.rotulo))
  );

  const nav = el("nav", { class: "nav", "aria-label": "Seções do painel" },
    ABAS.map((aba) => el("button", {
      type: "button",
      class: "nav-item",
      dataset: { testid: `tab-${aba.id}`, aba: aba.id },
      onClick: () => irPara({ aba: aba.id }),
    }, icone(aba.icone), aba.titulo))
  );

  const btnSair = el("button", {
    type: "button",
    class: "btn-quiet",
    title: "Encerrar sessão",
    dataset: { testid: "btn-sair" },
    onClick: async () => {
      if (!(await podeSair())) return;
      listarPendencias = () => [];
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
        el("div", { class: "brand-sub" }, "Administração")
      )
    ),
    envSwitch,
    nav,
    el("div", { class: "sidebar-foot" },
      ehLocal
        ? el("div", { class: "mode-line", dataset: { testid: "badge-modo-local" } },
            el("span", { class: "dot dot-ok", "aria-hidden": "true" }),
            "Modo local · dados de exemplo"
          )
        : el("div", { class: "mode-line" },
            el("span", { class: "dot dot-muted", "aria-hidden": "true" }),
            "Conectado ao servidor"
          ),
      el("div", { class: "user-row" },
        el("span", { class: "avatar", "aria-hidden": "true" }, ator.slice(0, 1).toUpperCase()),
        el("span", { class: "user-name" }, ator),
        el("span", { class: "tag", dataset: { testid: "badge-role" } }, role === "admin" ? "admin" : "só leitura"),
        btnSair
      )
    )
  );

  toastStackEl = el("div", { class: "toast-stack", "aria-live": "polite" });
  viewHostEl = el("div", { dataset: { testid: "view-host" } });

  appRoot.appendChild(el("div", { class: "app-shell" },
    sidebar,
    el("main", { class: "main" }, el("div", { class: "page" }, viewHostEl)),
    toastStackEl
  ));
  history.replaceState(null, "", enderecoDe(estado));
  atualizarShell();
}

async function carregarAbaAtual() {
  if (!viewHostEl) return;
  const seq = ++carregamentoSeq;
  const abaDef = ABAS.find((a) => a.id === estado.aba) || ABAS[0];

  const entrada = entradaDaAba;
  entradaDaAba = null;
  listarPendencias = () => [];

  const mostrar = (no) => {
    limparNo(viewHostEl);
    viewHostEl.appendChild(no);
  };
  mostrar(el("div", { class: "loading", role: "status" },
    el("span", { class: "boot-spinner", "aria-hidden": "true" }),
    `Carregando ${abaDef.titulo.toLowerCase()}…`
  ));

  // Cada carga desenha em um no proprio: se a pessoa trocar de aba no meio, o
  // resultado atrasado nao aparece por cima da aba nova.
  const pagina = el("div", { class: "page-inner" });
  const ctx = {
    ambiente: estado.ambiente,
    get sessao() { return estado.sessao; },
    get filtrosVisao() { return estado.filtrosVisao; },
    set filtrosVisao(v) { estado.filtrosVisao = v; },
    get filtrosAuditoria() { return estado.filtrosAuditoria; },
    set filtrosAuditoria(v) { estado.filtrosAuditoria = v; },
    filtrosTvs: estado.filtrosTvs,
    entrada,
    notificar,
    irPara: (aba, recado) => irPara({ aba }, { entrada: recado }),
    definirPendencias: (fn) => { if (seq === carregamentoSeq) listarPendencias = fn; },
  };

  try {
    await abaDef.montar(pagina, ctx);
    if (seq !== carregamentoSeq || !viewHostEl) return;
    mostrar(pagina);
    pagina.dispatchEvent(new CustomEvent("pagina-visivel"));
  } catch (err) {
    if (seq !== carregamentoSeq || !viewHostEl) return;
    if (err?.status === 401) {
      estado.sessao = null;
      renderTelaLogin("Sua sessão terminou. Entre de novo.");
      return;
    }
    mostrar(el("section", { class: "panel falha", role: "alert", dataset: { testid: "falha-secao" } },
      el("h1", { class: "section-title", tabindex: "-1" }, `Não foi possível abrir ${abaDef.titulo}`),
      el("p", { class: "soft" }, err?.message || "Algo falhou ao carregar."),
      el("button", {
        type: "button",
        class: "btn btn-primary",
        dataset: { testid: "btn-tentar-de-novo" },
        onClick: carregarAbaAtual,
      }, "Tentar de novo")
    ));
  }
  // Quem clicou dentro da secao anterior perderia o foco: segue para o titulo novo.
  if (document.activeElement === document.body) {
    viewHostEl.querySelector("h1")?.focus({ preventScroll: true });
  }
}

async function iniciar() {
  definirCallbackNaoAutenticado(() => {
    estado.sessao = null;
    listarPendencias = () => [];
    renderTelaLogin("Sua sessão terminou. Entre de novo.");
  });

  window.addEventListener("popstate", () => {
    if (viewHostEl) irPara(lerEndereco(), { doHistorico: true });
  });
  window.addEventListener("beforeunload", (ev) => {
    if (listarPendencias().length > 0) ev.preventDefault();
  });

  Object.assign(estado, lerEndereco());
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
