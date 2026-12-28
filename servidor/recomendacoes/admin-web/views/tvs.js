// Aba "TVs": o app toca? em que TV e formato falha? o que voltou a quebrar?
// Dados do app inteiro, so contagens. Cada bloco le sozinho no servidor e, se
// falhar, diz por que em vez de mostrar zero.

import {
  apiAdmin,
  avisoIndisponivel,
  cabecalhoPagina,
  cabecalhoPainel,
  abrirModal,
  confirmar,
  el,
  fmtDataHora,
  fmtDiaHora,
  fmtInt,
  fmtPctCompacto,
  icone,
  limparNo,
  motivoIndisponivel,
  redesenharComFoco,
  rotuloPlataforma,
  statusPonto,
  tabelaAdaptavel,
} from "../api.js";
import { mostrarBloco } from "./precisa.js";

const PERIODOS = [{ id: "7d", rotulo: "7 dias", dias: 7 }, { id: "30d", rotulo: "30 dias", dias: 30 }];

const MOTIVOS = Object.freeze({
  nao_abriu: "Não abriu",
  caiu: "Conexão caiu",
  prazo: "Demorou demais",
  travou: "Travou",
  lenta: "Fonte lenta",
  decoder: "A TV não decodificou",
  tela_preta: "Tela preta",
  sem_audio: "Sem áudio",
});
const HDR = { dv: "Dolby Vision", hdr10p: "HDR10+", hdr10: "HDR10", hlg: "HLG", sdr: "SDR" };
const TIPO_REGISTRO = {
  manual: "Enviado pela pessoa",
  automatico: "Envio automático",
  arranque: "TV que não abriu o app",
  farol: "Erro de reprodução",
};
const SITUACAO = { corrigido: ["ok", "Corrigido"], conhecido: ["warn", "Conhecido"], contorno: ["accent", "Com contorno"] };

const pct = (parte, todo) => (todo > 0 ? (parte / todo) * 100 : null);
const taxa = (r) => pct(r.tocou, r.total);
const num = (...f) => el("td", { class: "num" }, f);
const semDado = (v) => (v && v !== "?" ? v : "Não informado");

function painel({ testid, titulo, subtitulo, direita, bloco, vazio, tem, corpo, pe }) {
  const motivo = motivoIndisponivel(bloco);
  return el("section", { class: "panel", dataset: { testid } },
    cabecalhoPainel({ titulo, subtitulo, direita }),
    motivo
      ? el("p", { class: "bloco-indisponivel", dataset: { indisponivel: bloco?.status } }, motivo)
      : tem ? corpo() : el("div", { class: "chart-empty" }, vazio),
    !motivo && pe ? el("div", { class: "panel-foot" }, pe) : null
  );
}

function tabela(colunas, linhas, compacta = true) {
  return tabelaAdaptavel(el("table", { class: `table${compacta ? " table-compact" : ""}` },
    el("thead", null, el("tr", null, colunas.map(([rotulo, classe]) => el("th", { class: classe || null }, rotulo)))),
    el("tbody", null, linhas)
  ));
}

function metrica(rotulo, valor, rodape) {
  return el("div", { class: "metric" },
    el("div", { class: "metric-label" }, el("span", null, rotulo)),
    el("div", { class: `metric-value${valor === null ? " is-unavail" : ""}` }, valor === null ? "Indisponível" : valor),
    el("div", { class: "metric-foot" }, rodape)
  );
}

function mudancaTaxa(r) {
  const atual = taxa(r), antes = taxa(r.anterior);
  if (atual === null || antes === null) return "Sem período anterior para comparar";
  const delta = Math.round((atual - antes) * 10) / 10;
  if (delta === 0) return "Igual ao período anterior";
  const pontos = `${Math.abs(delta).toLocaleString("pt-BR")} ${Math.abs(delta) === 1 ? "ponto" : "pontos"}`;
  return el("span", { class: delta < 0 ? "t-danger" : "t-ok" }, `${pontos} ${delta < 0 ? "abaixo" : "acima"} do período anterior`);
}

function renderResumo(d) {
  const r = d.reproducao, a = d.arranques, t = d.triagem, m = d.manuais;
  const ler = (bloco, fn) => (motivoIndisponivel(bloco) ? null : fn());
  return el("section", { class: "metric-strip cols-4", dataset: { testid: "tvs-resumo" } },
    metrica("Reproduções que tocaram", ler(r, () => (r.total ? fmtPctCompacto(taxa(r)) : "—")), motivoIndisponivel(r) ? "" : r.total ? mudancaTaxa(r) : "Nenhuma no período"),
    metrica("TVs que não abriram o app", ler(a, () => fmtInt(a.total)), "Avisos enviados sem login"),
    metrica("Problemas que voltaram", ler(t, () => fmtInt(t.regressoes)), "Já corrigidos e vistos de novo"),
    metrica("Registros enviados", ler(m, () => fmtInt(m.total)), "Por quem pediu ajuda")
  );
}

function renderPlataformas(r) {
  return painel({
    testid: "tvs-plataformas",
    titulo: "Reprodução por plataforma",
    bloco: r,
    tem: r.total > 0,
    vazio: "Nenhuma reprodução no período.",
    corpo: () => tabela([["Plataforma"], ["Tentativas", "num"], ["Tocaram", "num"], ["Falhas", "num"]],
      r.plataformas.map((p) => el("tr", null,
        el("td", null, el("span", { class: "cell-main" }, rotuloPlataforma(p.plataforma))),
        num(fmtInt(p.total)),
        num(fmtPctCompacto(taxa(p))),
        num(fmtInt(p.falhas))
      ))),
    pe: r.motivos?.length
      ? el("div", { class: "change", dataset: { testid: "tvs-motivos" } }, r.motivos.map((m) => el("span", { class: "change-item" },
          el("span", null, MOTIVOS[m.resultado] || m.resultado), el("span", { class: "change-new" }, fmtInt(m.n)))))
      : null,
  });
}

const nomeFormato = (f) => [f.video, f.hdr, f.container].map((v, i) => (v === "?" ? null : i === 1 ? HDR[v] || v : v.toUpperCase()))
  .filter(Boolean).join(" · ") || "Formato não informado";

function renderPiores(r, { testid, titulo, chave, nome, detalhe }) {
  return painel({
    testid, titulo,
    bloco: r,
    tem: r[chave]?.length > 0,
    vazio: "Nenhuma falha no período.",
    corpo: () => tabela([[chave === "formatos" ? "Formato" : "Modelo"], ["Falhas", "num"], ["Tentativas", "num"], ["Tocaram", "num"]],
      r[chave].map((l) => el("tr", null,
        el("td", null, el("span", { class: "cell-main quebra" }, nome(l)), detalhe ? el("span", { class: "cell-sub" }, detalhe(l)) : null),
        num(fmtInt(l.falhas)), num(fmtInt(l.total)), num(fmtPctCompacto(taxa(l)))
      ))),
  });
}

function estadoTriagem(estado) {
  if (estado === "regrediu") return statusPonto("danger", "Voltou");
  if (estado === "novo") return statusPonto("warn", "Novo");
  if (estado === "conhecido") return statusPonto("muted", "Conhecido");
  const versao = estado.match(/^corrigido-em-(.+)$/)?.[1];
  return versao ? statusPonto("ok", `Corrigido na ${versao}`) : statusPonto("muted", estado || "Sem situação");
}

function renderTriagem(t) {
  return painel({
    testid: "tvs-triagem",
    titulo: "Problemas encontrados nos registros",
    subtitulo: "Resumo da triagem automática, últimos 30 dias",
    direita: t.ultima_rodada ? el("span", { class: "panel-meta" }, `Última triagem: ${fmtDiaHora(t.ultima_rodada)}`) : null,
    bloco: t,
    tem: t.itens?.length > 0,
    vazio: "Nenhuma triagem nos últimos 30 dias.",
    corpo: () => tabela([["Problema"], ["Situação"], ["Onde"], ["Vezes", "num"], ["Perfis", "num"], ["Issue", "num"]],
      t.itens.map((i) => el("tr", null,
        el("td", { class: "quebra" }, el("span", { class: "cell-main quebra" }, i.padrao)),
        el("td", null, estadoTriagem(i.estado)),
        el("td", null, rotuloPlataforma(i.plataforma), el("span", { class: "cell-sub" }, i.versao)),
        num(fmtInt(i.ocorrencias)), num(fmtInt(i.pessoas)),
        num(i.issue
          ? el("a", { class: "link-btn", href: i.issue.url, target: "_blank", rel: "noopener noreferrer" }, `#${i.issue.numero}`)
          : el("span", { class: "cell-dim" }, "Sem issue"))
      )), false),
  });
}

function renderErros(d, ehViewer, abrirCorrecao) {
  const conhecidos = d.conhecidos.status === "ok" ? d.conhecidos.itens : [];
  const achar = (e) => conhecidos.find((c) => c.codigo === e.codigo && c.plataforma === e.plataforma);
  return painel({
    testid: "tvs-erros",
    titulo: "Erros de reprodução enviados",
    bloco: d.erros,
    tem: d.erros.itens?.length > 0,
    vazio: "Nenhum erro enviado no período.",
    corpo: () => tabela([["Código"], ["Contas", "num"], ["Vezes", "num"], ["Correção", "num"]],
      d.erros.itens.map((e) => {
        const c = achar(e);
        return el("tr", null,
          el("td", null, el("span", { class: "cell-main mono" }, e.codigo), el("span", { class: "cell-sub" }, rotuloPlataforma(e.plataforma))),
          num(fmtInt(e.contas)), num(fmtInt(e.vezes)),
          num(c
            ? statusPonto(...(SITUACAO[c.estado] || ["muted", c.estado]))
            : el("button", {
                type: "button", class: "link-btn", disabled: ehViewer || d.conhecidos.status !== "ok",
                "aria-label": `Cadastrar correção para ${e.codigo}`,
                dataset: { foco: `corrigir-${e.codigo}-${e.plataforma}` },
                onClick: () => abrirCorrecao(e),
              }, "Cadastrar"))
        );
      })),
  });
}

function renderVersoes(v) {
  return painel({
    testid: "tvs-versoes",
    titulo: "Versões em uso",
    subtitulo: `TVs que enviaram registro automático nos últimos ${v.dias || 4} dias`,
    bloco: v,
    tem: v.itens?.length > 0,
    vazio: "Nenhum registro automático nesse prazo.",
    corpo: () => tabela([["Versão"], ["Plataforma"], ["Perfis", "num"]],
      v.itens.map((i) => el("tr", null,
        el("td", null, el("span", { class: "cell-main" }, semDado(i.versao))),
        el("td", null, rotuloPlataforma(i.plataforma)),
        num(fmtInt(i.contas))
      ))),
    pe: "É uma amostra: TV que não envia registro não aparece aqui.",
  });
}

function renderArranques(a) {
  return painel({
    testid: "tvs-arranques",
    titulo: "TVs que não abriram o app",
    bloco: a,
    tem: a.itens?.length > 0,
    vazio: "Nenhum aviso no período.",
    corpo: () => tabela([["Versão"], ["Plataforma"], ["Avisos", "num"], ["Último", "num"]],
      a.itens.map((i) => el("tr", null,
        el("td", null, el("span", { class: "cell-main" }, semDado(i.versao))),
        el("td", null, rotuloPlataforma(i.plataforma)),
        num(fmtInt(i.n)), num(fmtDiaHora(i.ultimo))
      ))),
  });
}

function renderCorrecoes(c, ehViewer, abrirCorrecao, remover) {
  return painel({
    testid: "tvs-correcoes",
    titulo: "Correções conhecidas",
    subtitulo: "Aviso que a TV mostra quando a pessoa envia um desses erros",
    direita: el("button", {
      type: "button", class: "btn btn-sm", disabled: ehViewer || c.status !== "ok",
      dataset: { testid: "btn-nova-correcao" }, onClick: () => abrirCorrecao(),
    }, icone("mais", 14), "Nova correção"),
    bloco: c,
    tem: c.itens?.length > 0,
    vazio: "Nenhuma correção cadastrada. A TV só recebe o código do registro.",
    corpo: () => tabela([["Erro"], ["Situação"], ["Aviso na TV"], ["Ação", "num"]],
      c.itens.map((i) => el("tr", null,
        el("td", null,
          el("span", { class: "cell-main mono" }, i.codigo || (i.por_impressao ? "Por assinatura do erro" : "Qualquer erro")),
          el("span", { class: "cell-sub" }, `${i.plataforma ? rotuloPlataforma(i.plataforma) : "Todas"}${i.so_maior === null ? "" : `, sistema ${i.so_maior}`}`)),
        el("td", null, statusPonto(...(SITUACAO[i.estado] || ["muted", i.estado])), i.versao ? el("span", { class: "cell-sub" }, `Na versão ${i.versao}`) : null),
        el("td", { class: "quebra soft" }, i.nota_pt || "Texto padrão do app"),
        num(el("button", {
          type: "button", class: "link-btn danger", disabled: ehViewer,
          "aria-label": `Remover correção de ${i.codigo || "erro"}`,
          dataset: { testid: `btn-remover-correcao-${i.id}` },
          onClick: () => remover(i),
        }, "Remover"))
      )), false),
  });
}

function renderBusca(d) {
  const saida = el("div", { class: "resultado-codigo", role: "status", dataset: { testid: "resultado-codigo" }, hidden: true });
  const campo = el("input", {
    class: "input mono", id: "codigo-registro", maxlength: 6, autocomplete: "off", spellcheck: "false", required: true,
  });
  const mostrar = (...filhos) => {
    limparNo(saida);
    saida.hidden = false;
    for (const f of filhos) saida.appendChild(f);
  };
  const procurar = async (codigo) => {
    try {
      const r = await apiAdmin.consultarCodigo(codigo);
      mostrar(el("div", { class: "change" }, [
        ["Código", r.codigo], ["Tipo", TIPO_REGISTRO[r.tipo] || r.tipo], ["Quando", fmtDataHora(r.criado)],
        ["Versão", semDado(r.versao)], ["Plataforma", rotuloPlataforma(r.plataforma)],
        r.erro ? ["Erro", r.erro] : null, r.vezes > 1 ? ["Vezes", fmtInt(r.vezes)] : null,
      ].filter(Boolean).map(([k, v]) => el("span", { class: "change-item" }, el("span", { class: "change-key" }, k), el("span", { class: "change-new" }, v)))));
    } catch (err) {
      mostrar(el("span", { class: "soft" }, err.message));
    }
  };
  const recentes = d.manuais.status === "ok" ? d.manuais.itens : [];
  return el("section", { class: "panel", dataset: { testid: "tvs-busca" } },
    cabecalhoPainel({ titulo: "Procurar um registro", subtitulo: "Pelo código de 6 caracteres que a pessoa vê na TV" }),
    el("div", { class: "panel-body" },
      el("form", {
        class: "busca-codigo",
        onSubmit: (ev) => { ev.preventDefault(); return procurar(campo.value.trim()); },
      },
        el("div", { class: "field" }, el("label", { for: "codigo-registro" }, "Código"), campo),
        el("button", { type: "submit", class: "btn", dataset: { testid: "btn-procurar-codigo" } }, "Procurar")
      ),
      saida
    ),
    recentes.length > 0
      ? tabela([["Enviados há pouco"], ["Versão"], ["Plataforma"], ["Quando", "num"]],
          recentes.map((r) => el("tr", null,
            el("td", null, el("span", { class: "cell-main mono" }, r.codigo)),
            el("td", null, semDado(r.versao)),
            el("td", null, rotuloPlataforma(r.plataforma)),
            num(fmtDiaHora(r.criado)))))
      : null,
    el("div", { class: "panel-foot" }, "O texto do registro não aparece aqui porque pode ter dado pessoal.")
  );
}

function modalCorrecao(ctx, recarregar, erro = {}) {
  const campo = (id, rotulo, no, dica) => el("div", { class: "field" }, el("label", { for: id }, rotulo), no, dica ? el("span", { class: "field-hint" }, dica) : null);
  const cod = el("input", { class: "input mono", id: "cor-codigo", value: erro.codigo || "", placeholder: "ums_204", required: true });
  const plat = el("select", { class: "select", id: "cor-plataforma" },
    ["webos", "tizen_tpk", "tizen_wgt", "android", "outra"].map((p) => el("option", { value: p, selected: p === erro.plataforma }, rotuloPlataforma(p))));
  const est = el("select", { class: "select", id: "cor-estado" },
    Object.entries(SITUACAO).map(([v, [, r]]) => el("option", { value: v }, r)));
  const ver = el("input", { class: "input", id: "cor-versao", placeholder: "2.1.0" });
  const so = el("input", { class: "input num", id: "cor-so", type: "number", min: 0, max: 99, placeholder: "Todas" });
  const pt = el("input", { class: "input", id: "cor-pt", maxlength: 200 });
  const en = el("input", { class: "input", id: "cor-en", maxlength: 200 });
  const dialog = abrirModal("modal-correcao", {
    titulo: "Nova correção",
    subtitulo: "Vale na hora para quem enviar esse erro.",
    largo: true,
    attrsForm: { dataset: { testid: "form-correcao" } },
    corpo: [
      el("div", { class: "field-row" }, campo("cor-codigo", "Código do erro", cod), campo("cor-plataforma", "Plataforma", plat)),
      el("div", { class: "field-row cols-3" },
        campo("cor-estado", "Situação", est), campo("cor-versao", "Corrigido na versão", ver), campo("cor-so", "Versão do sistema", so)),
      campo("cor-pt", "Aviso em português", pt, "Vazio usa o texto padrão do app."),
      campo("cor-en", "Aviso em inglês", en, "Aparece nas TVs em outros idiomas."),
    ],
    botaoPrimario: el("button", { type: "submit", class: "btn btn-primary", dataset: { testid: "btn-revisar-correcao" } }, "Revisar"),
    aoEnviar: async () => {
      const dados = {
        codigo: cod.value.trim(), plataforma: plat.value, estado: est.value, versao: ver.value.trim(),
        so_maior: so.value.trim() === "" ? null : Number(so.value), nota_pt: pt.value.trim(), nota_en: en.value.trim(),
      };
      const ok = await confirmar({
        titulo: "Mostrar este aviso nas TVs?",
        corpo: [
          el("p", null, `Quem enviar o erro ${dados.codigo} em ${rotuloPlataforma(dados.plataforma)}${dados.so_maior === null ? "" : `, sistema ${dados.so_maior},`} vai ver:`),
          el("ul", { class: "lista-impacto" },
            el("li", null, el("b", null, SITUACAO[dados.estado][1]), dados.versao ? ` na versão ${dados.versao}` : ""),
            el("li", null, dados.nota_pt || "Texto padrão do app")),
        ],
        acao: "Publicar aviso",
        perigo: false,
      });
      if (!ok) return;
      try {
        await apiAdmin.criarCorrecao(dados);
        dialog.close();
        await recarregar();
        ctx.notificar("ok", "Correção publicada.");
      } catch (err) {
        ctx.notificar("danger", err.message);
      }
    },
  });
}

export async function montarTvs(container, ctx) {
  const filtros = ctx.filtrosTvs;
  const ehViewer = ctx.sessao?.role !== "admin";
  let dados = null;
  let pedido = 0;

  async function carregar() {
    const meu = ++pedido;
    const res = await apiAdmin.obterTvs(filtros.periodo);
    if (meu !== pedido) return;
    dados = res;
    redesenharComFoco(container, renderizar);
  }
  const recarregar = async () => {
    try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
  };
  const abrirCorrecao = (erro) => modalCorrecao(ctx, recarregar, erro);
  const remover = async (c) => {
    const ok = await confirmar({
      titulo: "Remover esta correção?",
      corpo: el("p", null, `As TVs deixam de mostrar o aviso do erro ${c.codigo || "escolhido"}. Para voltar, será preciso cadastrar de novo.`),
      acao: "Remover",
    });
    if (!ok) return;
    try {
      await apiAdmin.removerCorrecao(c.id);
      await recarregar();
      ctx.notificar("ok", "Correção removida.");
    } catch (err) {
      ctx.notificar("danger", err.message);
    }
  };

  function renderizar() {
    limparNo(container);
    const d = dados;
    const periodo = el("div", { class: "segmented", role: "group", "aria-label": "Período" },
      PERIODOS.map((p) => el("button", {
        type: "button",
        class: filtros.periodo === p.id ? "active" : "",
        "aria-pressed": String(filtros.periodo === p.id),
        dataset: { foco: `tvs-periodo-${p.id}` },
        onClick: async () => {
          if (filtros.periodo === p.id) return;
          filtros.periodo = p.id;
          await recarregar();
        },
      }, p.rotulo)));
    const atualizar = el("button", {
      type: "button", class: "btn btn-icon", title: "Atualizar", "aria-label": "Atualizar", dataset: { foco: "atualizar" }, onClick: recarregar,
    }, icone("atualizar", 15));

    container.appendChild(cabecalhoPagina({ titulo: "TVs", geral: true, acoes: [periodo, atualizar] }));
    if (Object.values(d).some((b) => b?.status === "indisponivel")) {
      container.appendChild(avisoIndisponivel({
        testid: "banner-tvs-indisponivel",
        texto: "O banco de dados não respondeu a tudo. O que falta aparece como indisponível, não zerado.",
        aoTentar: recarregar,
      }));
    }
    container.append(
      renderResumo(d),
      renderTriagem(d.triagem),
      el("div", { class: "grid-2" },
        renderPlataformas(d.reproducao),
        renderPiores(d.reproducao, { testid: "tvs-formatos", titulo: "Formatos que mais falham", chave: "formatos", nome: nomeFormato })),
      el("div", { class: "grid-2" },
        renderPiores(d.reproducao, {
          testid: "tvs-modelos", titulo: "Modelos que mais falham", chave: "modelos",
          nome: (l) => (l.modelo === "?" ? "Modelo não informado" : l.modelo), detalhe: (l) => rotuloPlataforma(l.plataforma),
        }),
        renderErros(d, ehViewer, abrirCorrecao)),
      renderCorrecoes(d.conhecidos, ehViewer, abrirCorrecao, remover),
      el("div", { class: "grid-2" }, renderVersoes(d.versoes), renderArranques(d.arranques)),
      renderBusca(d)
    );
  }

  await carregar();
  if (ctx.entrada?.mostrar) {
    container.addEventListener("pagina-visivel", () => mostrarBloco(container, ctx.entrada.mostrar), { once: true });
  }
}

export { painel, tabela, metrica };
