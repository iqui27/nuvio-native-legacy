// Aba "Uso do app": quem usa o que, enquetes, login e limites do servidor.
// So contagens do app inteiro: nenhum nome, conta, titulo ou voto individual.

import {
  abrirModal,
  apiAdmin,
  avisoIndisponivel,
  cabecalhoPagina,
  cabecalhoPainel,
  confirmar,
  el,
  fmtDataCurta,
  fmtInt,
  fmtPctCompacto,
  icone,
  limparNo,
  motivoIndisponivel,
  NOME_COTA,
  NOME_SERVICO,
  plural,
  redesenharComFoco,
  statusPonto,
  taxaRecusa,
} from "../api.js";
import { criarTrilhoVersao } from "../charts.js";
import { mostrarBloco } from "./precisa.js";
import { metrica, painel, tabela } from "./tvs.js";

const num = (...f) => el("td", { class: "num" }, f);

function renderResumo(d) {
  const p = d.pessoas, l = d.login;
  const semPessoas = Boolean(motivoIndisponivel(p));
  const recusa = motivoIndisponivel(l) ? null : taxaRecusa(l);
  const dif = semPessoas ? 0 : p.novas_semana - p.novas_semana_anterior;
  return el("section", { class: "metric-strip cols-4", dataset: { testid: "uso-resumo" } },
    metrica("Perfis ativos em 7 dias", semPessoas ? null : fmtInt(p.semana), semPessoas ? "" : `${fmtInt(p.dia)} nas últimas 24 horas`),
    metrica("Perfis ativos em 30 dias", semPessoas ? null : fmtInt(p.mes), semPessoas ? "" : `${fmtInt(p.total)} no total`),
    metrica("Perfis novos em 7 dias", semPessoas ? null : fmtInt(p.novas_semana),
      semPessoas ? "" : dif === 0 ? "Igual à semana anterior" : `${fmtInt(Math.abs(dif))} a ${dif > 0 ? "mais" : "menos"} que na semana anterior`),
    metrica("Logins recusados em 24 horas", motivoIndisponivel(l) ? null : recusa === null ? "—" : fmtPctCompacto(recusa),
      motivoIndisponivel(l) ? "" : recusa === null ? "Nenhuma verificação" : `${fmtInt(l.recusados)} de ${fmtInt(l.verificados + l.recusados)} verificações`)
  );
}

function renderRecursos(d) {
  // [recurso, bloco, numero principal, detalhe]
  const linhas = [
    ["Companion", d.companion, (b) => plural(b.celulares, "celular ligado", "celulares ligados"),
      (b) => `${plural(b.tvs, "TV", "TVs")}, ${plural(b.celulares_usados_semana, "usado", "usados")} em 7 dias, ${fmtInt(b.com_avisos)} com avisos${b.celulares_pendentes ? `, ${fmtInt(b.celulares_pendentes)} por confirmar` : ""}`],
    ["Assistir Juntos", d.juntos, (b) => plural(b.salas, "sala aberta", "salas abertas"),
      (b) => (b.convites ? `${plural(b.convites, "convite", "convites")}: ${plural(b.aceitos, "aceito", "aceitos")}, ${plural(b.recusados, "recusado", "recusados")}` : "Nenhum convite agora")],
    ["Escolher em Grupo", d.grupo, (b) => plural(b.rodadas, "rodada aberta", "rodadas abertas"), () => "Só o momento atual"],
    ["Diário", d.diario, (b) => plural(b.perfis, "perfil", "perfis"), () => "Com o Diário salvo na conta"],
    ["Resenhas", d.resenhas, (b) => `${fmtInt(b.semana)} em 7 dias`, (b) => `${fmtInt(b.total)} no total`],
    ["Recomendações", d.recomendacoes, (b) => `${fmtInt(b.semana)} em 7 dias`, (b) => (b.semana ? `${plural(b.abertas, "aberta", "abertas")} por quem recebeu` : "Nenhuma enviada")],
    ["Contatos", d.contatos, (b) => plural(b.perfis, "perfil", "perfis"), () => "Com pelo menos um contato"],
  ];
  return el("section", { class: "panel", dataset: { testid: "uso-recursos" } },
    cabecalhoPainel({ titulo: "O que as pessoas usam" }),
    tabela([["Recurso"], ["Uso"], ["Detalhe"]], linhas.map(([nome, bloco, principal, detalhe]) => {
      const motivo = motivoIndisponivel(bloco);
      return el("tr", null,
        el("td", null, el("span", { class: "cell-main" }, nome)),
        el("td", { class: "tabular" }, motivo ? el("span", { class: "cell-unavail" }, "Indisponível") : principal(bloco)),
        el("td", { class: "soft tabular quebra" }, motivo ? motivo.replace("Indisponível: ", "") : detalhe(bloco)));
    })),
    el("div", { class: "panel-foot" }, "Salas e rodadas são apagadas quando terminam, então só dá para ver as abertas agora.")
  );
}

function renderCotas(c) {
  return painel({
    testid: "uso-cotas",
    titulo: "Limites do servidor hoje",
    subtitulo: "Ao chegar em 100%, novos pedidos são recusados até o limite zerar",
    bloco: c,
    tem: c.itens?.length > 0,
    vazio: "Nenhum limite em uso.",
    corpo: () => tabela([["Limite"], ["Usado", "num"], ["Máximo", "num"], ["Do limite", "num"]], c.itens.map((i) => el("tr", null,
      el("td", null, el("span", { class: "cell-main quebra" }, NOME_COTA[i.id] || i.id)),
      num(fmtInt(i.usado)),
      num(`${fmtInt(i.teto)} por ${i.por}`),
      num(i.pct >= 80 ? statusPonto(i.pct >= 100 ? "danger" : "warn", fmtPctCompacto(i.pct)) : fmtPctCompacto(i.pct))
    ))),
  });
}

function renderServicos(s) {
  const situacao = (i) => (i.estado === "no_ar" ? statusPonto("ok", "No ar")
    : i.estado === "fora" ? statusPonto("danger", "Não respondeu") : statusPonto("muted", "Não ligado a este servidor"));
  return painel({
    testid: "uso-servicos",
    titulo: "Serviços ligados",
    bloco: s,
    tem: true,
    corpo: () => tabela([["Serviço"], ["Situação"], ["Versão publicada", "num"]], s.itens.map((i) => el("tr", null,
      el("td", null, el("span", { class: "cell-main quebra" }, NOME_SERVICO[i.id] || i.id)),
      el("td", null, situacao(i)),
      num(i.commit ? el("span", { class: "mono" }, i.commit) : "Não informada")
    ))),
  });
}

const SITUACAO_ENQUETE = {
  na_tv: ["ok", "Na TV agora"],
  agendada: ["muted", "Agendada"],
  escondida: ["warn", "Atrás de outra mais nova"],
  encerrada: ["muted", "Encerrada"],
};

function renderEnquetes(e, ehViewer, criar, encerrar) {
  return painel({
    testid: "uso-enquetes",
    titulo: "Enquetes",
    subtitulo: "Aparecem no relógio da TV, uma por vez",
    direita: el("button", {
      type: "button", class: "btn btn-sm", disabled: ehViewer || e.status !== "ok",
      dataset: { testid: "btn-nova-enquete" }, onClick: criar,
    }, icone("mais", 14), "Nova enquete"),
    bloco: e,
    tem: e.itens?.length > 0,
    vazio: "Nenhuma enquete ainda.",
    corpo: () => el("div", null, e.itens.map((i) => {
      const maior = Math.max(0, ...i.opcoes.map((o) => o.votos));
      return el("article", { class: "enquete", dataset: { enquete: i.id } },
        el("div", { class: "enquete-topo" },
          el("div", null,
            el("h3", { class: "enquete-pergunta" }, i.pergunta),
            el("p", { class: "enquete-meta" }, `${plural(i.total, "voto", "votos")}, ${fmtDataCurta(i.inicio)} a ${fmtDataCurta(i.fim)}`)),
          el("div", { class: "inline-actions" },
            statusPonto(...SITUACAO_ENQUETE[i.situacao]),
            i.situacao === "encerrada" ? null : el("button", {
              type: "button", class: "btn btn-sm", disabled: ehViewer, "aria-label": `Encerrar a enquete ${i.pergunta}`,
              dataset: { testid: `btn-encerrar-${i.id}` }, onClick: () => encerrar(i),
            }, "Encerrar"))),
        el("div", { class: "enquete-opcoes" }, i.opcoes.map((o) => {
          const pct = i.total ? (o.votos / i.total) * 100 : 0;
          return el("div", { class: "enquete-opcao" },
            el("span", null, o.texto),
            el("span", { class: "soft" }, `${fmtPctCompacto(pct)} (${fmtInt(o.votos)})`),
            criarTrilhoVersao(Math.round(pct), o.votos > 0 && o.votos === maior));
        })));
    })),
    pe: e.sem_enquetes ? `${plural(e.sem_enquetes, "perfil escolheu", "perfis escolheram")} não receber enquetes.` : null,
  });
}

function modalEnquete(ctx, recarregar, naTv) {
  const texto = (id, rotulo, max, obrigatorio) => {
    const inp = el("input", { class: "input", id, maxlength: max, required: obrigatorio });
    return [inp, el("div", { class: "field" }, el("label", { for: id }, rotulo), inp)];
  };
  const [pergunta, cPergunta] = texto("enq-pergunta", "Pergunta", 159, true);
  const [a, cA] = texto("enq-a", "Resposta 1", 63, true);
  const [b, cB] = texto("enq-b", "Resposta 2", 63, true);
  const [c, cC] = texto("enq-c", "Resposta 3 (opcional)", 63, false);
  const dias = el("input", { class: "input num", id: "enq-dias", type: "number", min: 1, max: 60, value: 7, required: true });
  const dialog = abrirModal("modal-enquete", {
    titulo: "Nova enquete",
    subtitulo: "O texto vai para as TVs como está escrito, sem tradução.",
    attrsForm: { dataset: { testid: "form-enquete" } },
    corpo: [cPergunta, cA, cB, cC, el("div", { class: "field" }, el("label", { for: "enq-dias" }, "Dias no ar"), dias)],
    botaoPrimario: el("button", { type: "submit", class: "btn btn-primary", dataset: { testid: "btn-revisar-enquete" } }, "Revisar"),
    aoEnviar: async () => {
      const dados = {
        pergunta: pergunta.value.trim(),
        opcoes: [a, b, c].map((i) => i.value.trim()).filter(Boolean),
        dias: Number(dias.value),
      };
      const ok = await confirmar({
        titulo: "Publicar esta enquete?",
        corpo: [
          el("p", null, `Ela aparece nas TVs de quem recebe enquetes por ${plural(dados.dias, "dia", "dias")}:`),
          el("ul", { class: "lista-impacto" },
            el("li", null, el("b", null, dados.pergunta)),
            dados.opcoes.map((o) => el("li", null, o))),
          naTv ? el("p", null, `“${naTv.pergunta}” deixa de aparecer enquanto esta estiver no ar.`) : null,
        ],
        acao: "Publicar nas TVs",
        perigo: false,
      });
      if (!ok) return;
      try {
        await apiAdmin.criarEnquete(dados);
        dialog.close();
        await recarregar();
        ctx.notificar("ok", "Enquete publicada. As TVs buscam de novo em até 6 horas.");
      } catch (err) {
        ctx.notificar("danger", err.message);
      }
    },
  });
}

export async function montarUso(container, ctx) {
  const ehViewer = ctx.sessao?.role !== "admin";
  let dados = null;
  let pedido = 0;

  async function carregar() {
    const meu = ++pedido;
    const res = await apiAdmin.obterUso();
    if (meu !== pedido) return;
    dados = res;
    redesenharComFoco(container, renderizar);
  }
  const recarregar = async () => {
    try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
  };
  const encerrar = async (e) => {
    const ok = await confirmar({
      titulo: "Encerrar esta enquete?",
      corpo: el("p", null, `“${e.pergunta}” sai das TVs e não aceita mais votos. ${plural(e.total, "voto continua guardado", "votos continuam guardados")}. Não dá para reabrir.`),
      acao: "Encerrar",
    });
    if (!ok) return;
    try {
      await apiAdmin.encerrarEnquete(e.id);
      await recarregar();
      ctx.notificar("ok", "Enquete encerrada.");
    } catch (err) {
      ctx.notificar("danger", err.message);
    }
  };

  function renderizar() {
    limparNo(container);
    const d = dados;
    const naTv = d.enquetes.itens?.find((e) => e.situacao === "na_tv");
    container.appendChild(cabecalhoPagina({
      titulo: "Uso do app",
      geral: true,
      acoes: el("button", {
        type: "button", class: "btn btn-icon", title: "Atualizar", "aria-label": "Atualizar", dataset: { foco: "atualizar" }, onClick: recarregar,
      }, icone("atualizar", 15)),
    }));
    if (Object.values(d).some((b) => b?.status === "indisponivel")) {
      container.appendChild(avisoIndisponivel({
        testid: "banner-uso-indisponivel",
        texto: "O banco de dados não respondeu a tudo. O que falta aparece como indisponível, não zerado.",
        aoTentar: recarregar,
      }));
    }
    container.append(
      renderResumo(d),
      renderRecursos(d),
      renderEnquetes(d.enquetes, ehViewer, () => modalEnquete(ctx, recarregar, naTv), encerrar),
      el("div", { class: "grid-2" }, renderCotas(d.cotas), renderServicos(d.servicos))
    );
  }

  await carregar();
  if (ctx.entrada?.mostrar) {
    container.addEventListener("pagina-visivel", () => mostrarBloco(container, ctx.entrada.mostrar), { once: true });
  }
}
