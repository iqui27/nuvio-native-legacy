// Faixa "Precisa de você" no topo da Visao Geral: junta o que hoje esta espalhado
// (orcamento, chaves, modelos sem tarifa, erros) e leva direto ao lugar de resolver.

import {
  apiAdmin,
  cabecalhoPainel,
  el,
  fmtInt,
  fmtMoedaBrlCompacta,
  fmtPctCompacto,
  plural,
  rotuloErro,
  rotuloProvedor,
  rotuloRecurso,
  statusPonto,
} from "../api.js";

const ESTADO_CHAVE = { pendente: "pendente", revogada: "revogada", expirada: "vencida", ausente: "sem valor" };
const SEM_COBRANCA = new Set(["local", "nenhum"]);
const PERIODO_TXT = { hoje: "hoje", "7d": "nos últimos 7 dias", "30d": "nos últimos 30 dias", mes: "neste mês" };

const lista = (nomes) => new Intl.ListFormat("pt-BR", { type: "conjunction" }).format(nomes);

function itensOrcamento(custos) {
  const { mensal, diario, projecao } = custos.alertas || {};
  const itens = [];
  for (const [a, nome] of [[mensal, "do mês"], [diario, "de hoje"]]) {
    if (a?.status !== "critico" && a?.status !== "aviso") continue;
    itens.push({
      tipo: "orcamento",
      tom: a.status === "critico" ? "danger" : "warn",
      titulo: `Gasto ${nome} em ${fmtPctCompacto(a.pct)} do limite`,
      detalhe: `${fmtMoedaBrlCompacta(a.gasto_brl)} de ${fmtMoedaBrlCompacta(a.limite_brl)}${a.parcial ? ", sem contar chamadas de custo desconhecido" : ""}.`,
      acao: "Ver orçamento",
      aba: "custos",
      entrada: { mostrar: "card-orcamento" },
    });
  }
  // A projecao so acrescenta algo quando o gasto do mes ainda esta tranquilo.
  if (mensal?.status === "ok" && (projecao?.status === "critico" || projecao?.status === "aviso")) {
    itens.push({
      tipo: "orcamento",
      tom: "warn",
      titulo: `No ritmo atual, o mês fecha em ${fmtPctCompacto(projecao.pct)} do limite`,
      detalhe: `Projeção de ${fmtMoedaBrlCompacta(projecao.gasto_brl)} para um limite de ${fmtMoedaBrlCompacta(projecao.limite_brl)}.`,
      acao: "Ver orçamento",
      aba: "custos",
      entrada: { mostrar: "card-orcamento" },
    });
  }
  return itens;
}

function itensChaves(recursos, segredos) {
  const porRef = new Map(segredos.map((s) => [s.ref_id, s]));
  const ligados = recursos.filter((r) => r.habilitado);
  const quemUsa = new Map();
  for (const r of ligados) {
    for (const [ref, papel] of [[r.segredo_ref, "principal"], [r.provedor_fallback ? r.segredo_fallback_ref : "", "reserva"]]) {
      if (!ref) continue;
      if (!quemUsa.has(ref)) quemUsa.set(ref, { principal: [], reserva: [] });
      quemUsa.get(ref)[papel].push(rotuloRecurso(r.recurso));
    }
  }
  const base = { tipo: "chave", acao: "Ver chaves", aba: "configuracao", entrada: { mostrar: "cofre-segredos" } };
  const itens = [];
  for (const ref of new Set([...quemUsa.keys(), ...porRef.keys()])) {
    const chave = porRef.get(ref);
    if (chave?.estado === "ativa") continue;
    const uso = quemUsa.get(ref);
    const nome = chave?.rotulo || ref;
    const situacao = chave ? ESTADO_CHAVE[chave.estado] || "indisponível" : "não cadastrada";
    if (uso?.principal.length) {
      itens.push({ ...base, tom: "danger", titulo: `${lista(uso.principal)} sem chave`, detalhe: `${nome}: ${situacao}. Sem ela, ${uso.principal.length === 1 ? "o recurso não responde" : "os recursos não respondem"}.` });
    } else if (uso?.reserva.length) {
      itens.push({ ...base, tom: "warn", titulo: `${lista(uso.reserva)} sem reserva`, detalhe: `${nome}: ${situacao}. Se o provedor principal falhar, não há segunda opção.` });
    } else if (chave && chave.estado !== "revogada") {
      itens.push({ ...base, tom: "warn", titulo: `Chave ${nome} ${situacao}`, detalhe: "Nenhum recurso ligado depende dela agora." });
    }
  }
  return itens;
}

function itensTarifa(provedores, tarifas, ehViewer) {
  const agora = Date.now() / 1000;
  const comTarifa = new Set(tarifas
    .filter((t) => t.vigencia_inicio <= agora && (!t.vigencia_fim || agora < t.vigencia_fim))
    .map((t) => `${t.provedor}::${t.modelo}`));
  return provedores
    .filter((p) => !SEM_COBRANCA.has(p.provedor) && Number(p.chamadas_pagas) > 0 && !comTarifa.has(`${p.provedor}::${p.modelo}`))
    .map((p) => {
      const chamadas = plural(p.chamadas_pagas, "chamada", "chamadas");
      // Modelo que a telemetria nao identificou nao tem tarifa para cadastrar.
      if (p.modelo === "desconhecido") {
        return {
          tipo: "tarifa",
          tom: "warn",
          titulo: `Modelo não identificado em ${rotuloProvedor(p.provedor)}`,
          detalhe: `${chamadas} fora da conta de custo. Confira o nome do modelo na configuração.`,
          acao: "Ver configuração",
          aba: "configuracao",
        };
      }
      return {
        tipo: "tarifa",
        tom: "warn",
        titulo: `${p.modelo} sem tarifa`,
        detalhe: `${chamadas} em ${rotuloProvedor(p.provedor)} fora da conta de custo.`,
        acao: ehViewer ? "Ver tarifas" : "Cadastrar tarifa",
        aba: "custos",
        entrada: ehViewer ? { mostrar: "tabela-tarifas" } : { novaTarifa: { provedor: p.provedor, modelo: p.modelo } },
      };
    });
}

function itensErros(erros, periodo) {
  const total = erros.reduce((n, e) => n + (Number(e.quantidade) || 0), 0);
  if (total === 0) return [];
  return [{
    tipo: "erros",
    tom: "warn",
    titulo: `${plural(total, "chamada falhou", "chamadas falharam")} ${PERIODO_TXT[periodo] || "no período"}`,
    detalhe: `${erros.slice(0, 3).map((e) => `${rotuloErro(e.erro_codigo)} (${fmtInt(e.quantidade)})`).join(", ")}.`,
    acao: "Ver falhas",
    mostrarAqui: "card-provedores",
  }];
}

// `visaoSemFiltro` evita que um filtro da tela esconda um problema.
export async function levantarPrecisa(ctx, periodo, visaoSemFiltro) {
  const [custos, config, segredos, visao] = await Promise.allSettled([
    apiAdmin.obterCustos(ctx.ambiente),
    apiAdmin.obterConfig(ctx.ambiente),
    apiAdmin.listarSegredos(ctx.ambiente),
    visaoSemFiltro || apiAdmin.obterVisaoGeral({ ambiente: ctx.ambiente, periodo }),
  ]);
  const expirou = [custos, config, segredos, visao].find((r) => r.reason?.status === 401);
  if (expirou) throw expirou.reason;
  const ler = (r) => (r.status === "fulfilled" && r.value && !r.value.banco_indisponivel ? r.value : null);
  const [c, cfg, seg, v] = [custos, config, segredos, visao].map(ler);

  const itens = [];
  const semLeitura = [];
  if (c) itens.push(...itensOrcamento(c)); else semLeitura.push("orçamento");
  if (cfg && seg) itens.push(...itensChaves(cfg.recursos || [], seg.segredos || [])); else semLeitura.push("chaves");
  if (c && v) itens.push(...itensTarifa(v.provedores || [], c.tarifas || [], ctx.sessao?.role !== "admin")); else semLeitura.push("tarifas");
  if (v) itens.push(...itensErros(v.erros || [], periodo)); else semLeitura.push("falhas");
  itens.sort((a, b) => (a.tom === "danger" ? 0 : 1) - (b.tom === "danger" ? 0 : 1));
  return { itens, semLeitura };
}

export function renderPrecisa({ itens, semLeitura }, ctx, mostrarNaTela) {
  const tudoCerto = itens.length === 0 && semLeitura.length === 0;
  return el("section", { class: "panel", dataset: { testid: "precisa-de-voce", itens: String(itens.length) } },
    cabecalhoPainel({
      titulo: "Precisa de você",
      direita: tudoCerto
        ? statusPonto("ok", "Tudo certo")
        : itens.length > 0 ? el("span", { class: "panel-meta" }, plural(itens.length, "pendência", "pendências")) : null,
    }),
    tudoCerto
      ? el("p", { class: "precisa-vazio" }, "Orçamento, chaves, tarifas e falhas conferidos. Nada pendente.")
      : el("ul", { class: "precisa-lista" },
          itens.map((item, i) => el("li", { class: "precisa-item", dataset: { precisa: item.tipo } },
            el("span", { class: `dot dot-${item.tom}`, "aria-hidden": "true" }),
            el("div", { class: "precisa-texto" },
              el("p", { class: "precisa-titulo" }, item.titulo),
              el("p", { class: "precisa-detalhe" }, item.detalhe)
            ),
            el("button", {
              type: "button",
              class: "btn btn-sm",
              dataset: { foco: `precisa-${i}` },
              onClick: () => (item.mostrarAqui ? mostrarNaTela(item.mostrarAqui) : ctx.irPara(item.aba, item.entrada)),
            }, item.acao)
          )),
          semLeitura.length > 0
            ? el("li", { class: "precisa-item" },
                el("span", { class: "dot dot-muted", "aria-hidden": "true" }),
                el("p", { class: "precisa-detalhe" }, `Não foi possível conferir: ${lista(semLeitura)}.`))
            : null
        )
  );
}

// Leva a pessoa ate um bloco da tela e poe o foco nele.
export function mostrarBloco(container, testid) {
  const bloco = container.querySelector(`[data-testid="${testid}"]`);
  if (!bloco) return;
  bloco.setAttribute("tabindex", "-1");
  bloco.scrollIntoView({ block: "start", behavior: matchMedia("(prefers-reduced-motion: reduce)").matches ? "auto" : "smooth" });
  bloco.focus({ preventScroll: true });
}
