// Aba 3 · Configuracao e Chaves.
// - Recursos: edicao por linha. O que foi digitado vira rascunho e sobrevive ao
//   salvamento de outra linha; sair com rascunho pede confirmacao.
// - Chaves por referencia (vault://...): o valor so entra, nunca volta para a tela
//   (input password limpo imediatamente ao enviar).
// - Protecoes da TV: somente leitura, o servidor recusa qualquer tentativa.
// - Banco fora do ar: nada de padrao com cara de valor real e nenhuma edicao.

import {
  abrirModal,
  apiAdmin,
  avisoIndisponivel,
  cabecalhoPagina,
  cabecalhoPainel,
  cabecalhoSecao,
  confirmar,
  el,
  fmtDataHora,
  fmtEstadoSegredo,
  icone,
  limparNo,
  plural,
  redesenharComFoco,
  ROTULOS_AMBIENTE,
  rotuloProvedor,
  rotuloRecurso,
  statusPonto,
  svgEl,
  tabelaAdaptavel,
  tomEstadoSegredo,
} from "../api.js";
import { mostrarBloco } from "./precisa.js";

const CAMPOS_NUMERICOS = new Set(["limite_rpm", "limite_tpm", "max_tokens", "timeout_ms"]);

function iconeCheck() {
  return svgEl("svg", {
    width: 14, height: 14, viewBox: "0 0 24 24", fill: "none", stroke: "currentColor",
    "stroke-width": "2", "stroke-linecap": "round", "stroke-linejoin": "round", "aria-hidden": "true",
  }, svgEl("path", { d: "M5 12.5l4.5 4.5L19 7.5" }));
}

export async function montarConfiguracao(container, ctx) {
  let cfg = null;
  let segredos = null;
  let mostrarTodosAmbientes = false;
  // recurso -> { campo: valor digitado }, so do que difere do valor salvo.
  const rascunhos = new Map();
  const nomeAmbiente = ROTULOS_AMBIENTE[ctx.ambiente] || ctx.ambiente;

  ctx.definirPendencias(() => [...rascunhos.keys()].map(rotuloRecurso));

  async function carregar() {
    const [resCfg, resSeg] = await Promise.all([
      apiAdmin.obterConfig(ctx.ambiente),
      apiAdmin.listarSegredos(mostrarTodosAmbientes ? "" : ctx.ambiente),
    ]);
    cfg = resCfg;
    segredos = resSeg;
    redesenharComFoco(container, renderizar);
  }

  const recarregar = async () => {
    try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
  };

  const ehViewer = () => ctx.sessao?.role !== "admin";

  function renderInvariantes() {
    const lista = cfg?.invariantes_lista || [];
    return el("section", null,
      cabecalhoSecao({
        titulo: "Proteções da TV",
        subtitulo: "Sempre ligadas. Ninguém consegue desligar por aqui.",
      }),
      el("div", { class: "inv-strip", dataset: { testid: "painel-invariantes" } },
        lista.map((inv) => el("div", {
          class: "inv-item",
          title: inv.descricao || "",
          dataset: { invariante: inv.chave },
        }, iconeCheck(), el("span", null, inv.titulo)))
      )
    );
  }

  function abrirModalRotacao(segredo) {
    const inpValor = el("input", {
      class: "input mono",
      id: "vault-rot-valor",
      type: "password",
      autocomplete: "new-password",
      placeholder: "Cole a nova chave",
      spellcheck: "false",
    });
    const inpBinding = el("input", {
      class: "input mono",
      id: "vault-rot-binding",
      placeholder: "Ex.: IA_DEV_OPENAI_KEY",
      spellcheck: "false",
    });
    const btnConfirmar = el("button", {
      type: "submit",
      class: "btn btn-primary",
      dataset: { testid: "btn-confirmar-rotacao" },
    }, "Trocar chave");

    const dialog = abrirModal("modal-rotacao", {
      titulo: `Trocar a chave ${segredo.rotulo || segredo.ref_id}`,
      subtitulo: `${ROTULOS_AMBIENTE[segredo.ambiente]}, versão ${segredo.versao}. A chave antiga deixa de ser usada assim que você salvar.`,
      attrsForm: { dataset: { testid: "form-rotacionar-segredo" } },
      corpo: [
        el("div", { class: "field" },
          el("label", { for: "vault-rot-valor" }, "Nova chave"),
          inpValor,
          el("span", { class: "field-hint" }, "Fica guardada cifrada. Depois de salvar, só o final aparece.")
        ),
        el("div", { class: "field" },
          el("label", { for: "vault-rot-binding" }, "Variável no servidor (opcional)"),
          inpBinding
        ),
      ],
      botaoPrimario: btnConfirmar,
      aoEnviar: async () => {
        if (ehViewer()) {
          inpValor.value = "";
          ctx.notificar("warn", "Seu acesso é só de leitura.");
          return;
        }
        // Captura e limpa o input password IMEDIATAMENTE antes da requisicao.
        const valorWriteOnly = inpValor.value.trim();
        inpValor.value = "";
        const bindingVal = inpBinding.value.trim();
        if (!valorWriteOnly && !bindingVal) {
          ctx.notificar("warn", "Informe a nova chave ou a variável no servidor.");
          return;
        }
        btnConfirmar.disabled = true;
        try {
          const res = await apiAdmin.rotacionarSegredo({
            ref_id: segredo.ref_id,
            ...(valorWriteOnly ? { valor: valorWriteOnly } : {}),
            ...(bindingVal ? { binding_env: bindingVal } : {}),
          });
          inpBinding.value = "";
          dialog.close();
          await carregar();
          const masc = res?.segredo?.identificacao_mascarada || "***";
          const ver = res?.segredo?.versao || "";
          ctx.notificar("ok", `Chave trocada. Agora na versão ${ver}, final ${masc}.`);
        } catch (err) {
          ctx.notificar("danger", err.message);
        } finally {
          btnConfirmar.disabled = false;
        }
      },
    });
  }

  function abrirModalCadastro(provedoresSuportados) {
    const cadProv = el("select", { class: "select", id: "vault-cad-prov" },
      provedoresSuportados.filter((p) => p !== "local").map((p) => el("option", { value: p }, rotuloProvedor(p)))
    );
    const cadSlot = el("input", { class: "input mono", id: "vault-cad-slot", value: "secondary", required: true, spellcheck: "false" });
    const cadRotulo = el("input", { class: "input", id: "vault-cad-rotulo", placeholder: "Ex.: OpenAI secundária" });
    const cadValor = el("input", {
      class: "input mono",
      id: "vault-cad-valor",
      type: "password",
      autocomplete: "new-password",
      placeholder: "Opcional",
      spellcheck: "false",
    });
    const cadBinding = el("input", { class: "input mono", id: "vault-cad-binding", placeholder: "Ex.: IA_DEV_OPENAI_SEC_KEY", spellcheck: "false" });
    const preview = el("div", { class: "ref-preview", dataset: { testid: "vault-cad-preview" } });
    const atualizarPreview = () => {
      preview.textContent = `vault://${ctx.ambiente}/${cadProv.value}/${cadSlot.value.trim().toLowerCase() || "nome"}`;
    };
    cadProv.addEventListener("change", atualizarPreview);
    cadSlot.addEventListener("input", atualizarPreview);
    atualizarPreview();

    const dialog = abrirModal("modal-cadastro", {
      titulo: "Cadastrar chave",
      subtitulo: `Para ${nomeAmbiente}. Depois de salva, só o final da chave aparece.`,
      attrsForm: { dataset: { testid: "form-cadastrar-segredo" } },
      corpo: [
        el("div", { class: "field-row" },
          el("div", { class: "field" }, el("label", { for: "vault-cad-prov" }, "Provedor"), cadProv),
          el("div", { class: "field" }, el("label", { for: "vault-cad-slot" }, "Nome curto"), cadSlot)
        ),
        preview,
        el("div", { class: "field" }, el("label", { for: "vault-cad-rotulo" }, "Descrição"), cadRotulo),
        el("div", { class: "field" },
          el("label", { for: "vault-cad-valor" }, "Chave"),
          cadValor,
          el("span", { class: "field-hint" }, "Pode ficar em branco e ser preenchida depois.")
        ),
        el("div", { class: "field" }, el("label", { for: "vault-cad-binding" }, "Variável no servidor (opcional)"), cadBinding),
      ],
      botaoPrimario: el("button", { type: "submit", class: "btn btn-primary", dataset: { testid: "btn-confirmar-cadastro" } }, "Cadastrar"),
      aoEnviar: async () => {
        const valorWriteOnly = cadValor.value.trim();
        cadValor.value = "";
        if (ehViewer()) {
          ctx.notificar("warn", "Seu acesso é só de leitura.");
          return;
        }
        const prov = cadProv.value;
        const slot = cadSlot.value.trim().toLowerCase();
        const refId = `vault://${ctx.ambiente}/${prov}/${slot}`;
        try {
          const res = await apiAdmin.cadastrarSegredo({
            ref_id: refId,
            ambiente: ctx.ambiente,
            provedor: prov,
            rotulo: cadRotulo.value.trim() || `${rotuloProvedor(prov)} (${slot})`,
            ...(valorWriteOnly ? { valor: valorWriteOnly } : {}),
            ...(cadBinding.value.trim() ? { binding_env: cadBinding.value.trim() } : {}),
          });
          dialog.close();
          await carregar();
          ctx.notificar("ok", `Chave cadastrada. Situação: ${fmtEstadoSegredo(res?.segredo?.estado || "pendente").rotulo.toLowerCase()}.`);
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    });
  }

  // Diz o que de fato acontece no servidor: sem a chave principal o recurso nao
  // responde (a reserva tambem nao entra); sem a de reserva ele so perde a reserva.
  async function revogar(s) {
    let impacto;
    try {
      const doAmbiente = s.ambiente === ctx.ambiente ? cfg : await apiAdmin.obterConfig(s.ambiente);
      if (doAmbiente.banco_indisponivel) throw new Error("banco");
      const recursos = doAmbiente.recursos || [];
      const para = recursos.filter((r) => r.segredo_ref === s.ref_id);
      const semReserva = recursos.filter((r) => r.provedor_fallback && r.segredo_fallback_ref === s.ref_id && r.segredo_ref !== s.ref_id);
      const nome = (r) => `${rotuloRecurso(r.recurso)}${r.habilitado ? "" : " (já desligado)"}`;
      const linhas = [
        ...para.map((r) => el("li", null, el("b", null, nome(r)), " para de funcionar")),
        ...semReserva.map((r) => el("li", null, el("b", null, nome(r)), " fica sem reserva")),
      ];
      impacto = linhas.length > 0
        ? el("ul", { class: "lista-impacto" }, linhas)
        : el("p", null, "Nenhum recurso usa esta chave agora.");
    } catch {
      impacto = el("p", { class: "t-warn" }, "Não foi possível conferir quais recursos usam esta chave.");
    }
    const sim = await confirmar({
      titulo: `Revogar a chave ${s.rotulo || s.ref_id}?`,
      ambiente: s.ambiente,
      corpo: [impacto, el("p", { class: "muted" }, "Não dá para desfazer. Para voltar, cadastre outra chave com outro nome e escolha-a no recurso.")],
      acao: "Revogar chave",
    });
    if (!sim) return;
    try {
      await apiAdmin.revogarSegredo(s.ref_id);
      await carregar();
      ctx.notificar("ok", `Chave ${s.rotulo || s.ref_id} revogada.`);
    } catch (err) {
      ctx.notificar("danger", err.message);
    }
  }

  function renderCofre(provedoresSuportados) {
    const viewer = ehViewer();
    const semBanco = Boolean(segredos?.banco_indisponivel);
    const lista = segredos?.segredos || [];
    return el("section", { dataset: { testid: "cofre-segredos" } },
      cabecalhoSecao({
        titulo: "Chaves dos provedores",
        subtitulo: semBanco ? "" : `${plural(lista.length, "chave", "chaves")}. O valor completo nunca aparece aqui.`,
        acoes: [
          el("button", {
            type: "button",
            class: "btn",
            "aria-pressed": mostrarTodosAmbientes ? "true" : "false",
            dataset: { testid: "btn-todos-ambientes" },
            onClick: async () => {
              mostrarTodosAmbientes = !mostrarTodosAmbientes;
              await recarregar();
            },
          }, mostrarTodosAmbientes ? `Só ${nomeAmbiente}` : "Todos os ambientes"),
          el("button", {
            type: "button",
            class: "btn btn-primary",
            disabled: viewer || semBanco,
            dataset: { testid: "btn-cadastrar-referencia" },
            onClick: () => abrirModalCadastro(provedoresSuportados),
          }, icone("mais", 14), "Cadastrar chave"),
        ],
      }),
      el("div", { class: "panel" },
        tabelaAdaptavel(
          el("table", { class: "table", dataset: { testid: "tabela-segredos" } },
            el("thead", null,
              el("tr", null,
                el("th", null, "Chave"),
                el("th", null, "Provedor"),
                el("th", null, "Situação"),
                el("th", null, "Final"),
                el("th", { class: "num" }, "Versão"),
                el("th", null, "Alterada"),
                el("th", { class: "num" }, "")
              )
            ),
            el("tbody", null,
              lista.length === 0
                ? el("tr", { class: "empty-row" }, el("td", { colspan: "7" }, semBanco ? "Indisponível" : "Nenhuma chave neste ambiente."))
                : lista.map((s) => {
                    const st = fmtEstadoSegredo(s.estado);
                    const revogada = s.estado === "revogada";
                    return el("tr", { dataset: { refRow: s.ref_id } },
                      el("td", null,
                        el("span", { class: "cell-main" }, s.rotulo || s.ref_id),
                        el("span", { class: "cell-sub mono quebra" }, s.ref_id)
                      ),
                      el("td", null,
                        el("span", { class: "soft" }, rotuloProvedor(s.provedor))
                      ),
                      el("td", null, statusPonto(tomEstadoSegredo(s.estado), st.rotulo, { class: "status-sm" })),
                      el("td", { class: "mono soft", dataset: { testid: `mascara-${s.ref_id}` } }, s.identificacao_mascarada || "—"),
                      el("td", { class: "num soft" }, String(s.versao)),
                      el("td", { class: "nowrap" },
                        el("span", { class: "soft tabular" }, fmtDataHora(s.atualizado_em)),
                        el("span", { class: "cell-sub" }, `por ${s.atualizado_por || "sistema"}`)
                      ),
                      el("td", { class: "num" },
                        el("div", { class: "inline-actions" },
                          el("button", {
                            type: "button",
                            class: "link-btn",
                            disabled: viewer || revogada,
                            dataset: { testid: `btn-rotacionar-${s.ref_id}` },
                            onClick: () => abrirModalRotacao(s),
                          }, "Trocar"),
                          el("span", { class: "sep", "aria-hidden": "true" }, "·"),
                          el("button", {
                            type: "button",
                            class: "link-btn danger",
                            disabled: viewer || revogada,
                            dataset: { testid: `btn-revogar-${s.ref_id}` },
                            onClick: () => revogar(s),
                          }, "Revogar")
                        )
                      )
                    );
                  })
            )
          )
        )
      )
    );
  }

  const recursoSalvo = (nome) => (cfg.recursos || []).find((r) => r.recurso === nome);
  // Valor em tela: o digitado, se houver; senao o salvo.
  const valorAtual = (r, campo) => rascunhos.get(r.recurso)?.[campo] ?? r[campo] ?? "";

  function editar(r, campo, valor) {
    const rasc = { ...rascunhos.get(r.recurso) };
    if (String(valor).trim() === String(r[campo] ?? "")) delete rasc[campo];
    else rasc[campo] = valor;
    if (Object.keys(rasc).length === 0) rascunhos.delete(r.recurso);
    else rascunhos.set(r.recurso, rasc);
    marcarLinha(r.recurso);
  }

  // Atualiza so os sinais de "nao salvo": redesenhar a cada tecla atrapalharia.
  function marcarLinha(recurso) {
    const linha = container.querySelector(`tr[data-recurso="${recurso}"]`);
    if (linha) {
      const mudou = rascunhos.has(recurso);
      linha.classList.toggle("alterada", mudou);
      linha.querySelector(".aviso-alterada").hidden = !mudou;
      linha.querySelector(`[data-testid="btn-salvar-${recurso}"]`).disabled = !mudou || ehViewer();
    }
    const aviso = container.querySelector('[data-testid="config-nao-salvo"]');
    if (aviso) aviso.replaceChildren(situacaoEdicao());
  }

  function situacaoEdicao() {
    if (ehViewer()) return statusPonto("warn", "Só leitura", { class: "status-sm" });
    if (rascunhos.size > 0) return statusPonto("accent", `${plural(rascunhos.size, "recurso", "recursos")} com mudança não salva`, { class: "status-sm" });
    return el("span", { class: "panel-meta" }, "Tudo salvo");
  }

  async function salvar(nome) {
    const base = recursoSalvo(nome);
    const rasc = rascunhos.get(nome);
    if (!rasc || ehViewer()) return;
    if (ctx.ambiente === "prod" && base.habilitado && rasc.habilitado === false) {
      const sim = await confirmar({
        titulo: `Desligar ${rotuloRecurso(nome)}?`,
        ambiente: ctx.ambiente,
        corpo: [
          el("ul", { class: "lista-impacto" }, el("li", null, el("b", null, rotuloRecurso(nome)), " para de funcionar para quem usa o app")),
          el("p", { class: "muted" }, "Você pode ligar de novo quando quiser."),
        ],
        acao: "Desligar em Produção",
      });
      if (!sim) return;
    }
    // Vai so o que mudou: o servidor mantem o resto como esta.
    const envio = { ambiente: ctx.ambiente };
    for (const [campo, valor] of Object.entries(rasc)) {
      if (CAMPOS_NUMERICOS.has(campo)) envio[campo] = Math.round(Number(valor));
      else envio[campo] = typeof valor === "string" ? valor.trim() : valor;
    }
    const btn = container.querySelector(`[data-testid="btn-salvar-${nome}"]`);
    if (btn) btn.disabled = true;
    try {
      await apiAdmin.atualizarConfigRecurso(nome, envio);
    } catch (err) {
      marcarLinha(nome);
      ctx.notificar("danger", err.message);
      return;
    }
    // Se algo foi digitado durante o envio, fica como rascunho.
    const depois = { ...rascunhos.get(nome) };
    for (const [campo, valor] of Object.entries(rasc)) if (depois[campo] === valor) delete depois[campo];
    if (Object.keys(depois).length === 0) rascunhos.delete(nome);
    else rascunhos.set(nome, depois);
    await recarregar();
    ctx.notificar("ok", `${rotuloRecurso(nome)} salvo em ${nomeAmbiente}.`);
  }

  function abrirModalFallback(r, provedoresSuportados) {
    const v = (campo) => String(valorAtual(r, campo));
    const selProvFb = el("select", { class: "select", id: `cfg-fb-prov-${r.recurso}` },
      el("option", { value: "", selected: !v("provedor_fallback") }, "Sem reserva"),
      provedoresSuportados.map((p) => el("option", { value: p, selected: v("provedor_fallback") === p }, rotuloProvedor(p)))
    );
    const inpModFb = el("input", { class: "input mono", id: `cfg-fb-mod-${r.recurso}`, value: v("modelo_fallback"), placeholder: "Modelo", spellcheck: "false" });
    const inpRefFb = el("input", {
      class: "input mono",
      id: `cfg-fb-ref-${r.recurso}`,
      value: v("segredo_fallback_ref"),
      placeholder: "vault://… (opcional)",
      list: "datalist-segredos-refs",
      spellcheck: "false",
    });
    const inpMaxTok = el("input", {
      class: "input num tabular",
      id: `cfg-maxtok-${r.recurso}`,
      type: "number",
      min: "32",
      max: "32000",
      value: v("max_tokens"),
    });
    const dialog = abrirModal("modal-fallback", {
      titulo: `Reserva e limite de ${rotuloRecurso(r.recurso)}`,
      subtitulo: "A reserva entra quando o provedor principal falha.",
      corpo: [
        el("div", { class: "field-row" },
          el("div", { class: "field" }, el("label", { for: selProvFb.id }, "Provedor de reserva"), selProvFb),
          el("div", { class: "field" }, el("label", { for: inpModFb.id }, "Modelo de reserva"), inpModFb)
        ),
        el("div", { class: "field" }, el("label", { for: inpRefFb.id }, "Chave de reserva"), inpRefFb),
        el("div", { class: "field" }, el("label", { for: inpMaxTok.id }, "Máximo de tokens por chamada"), inpMaxTok),
      ],
      dica: "Vale depois de salvar a linha",
      botaoPrimario: el("button", { type: "submit", class: "btn btn-primary", disabled: ehViewer(), dataset: { testid: "btn-aplicar-reserva" } }, "Aplicar"),
      aoEnviar: () => {
        editar(r, "provedor_fallback", selProvFb.value);
        editar(r, "modelo_fallback", inpModFb.value);
        editar(r, "segredo_fallback_ref", inpRefFb.value);
        editar(r, "max_tokens", inpMaxTok.value);
        dialog.close();
        redesenharComFoco(container, renderizar);
      },
    });
  }

  function renderLinhaRecurso(r, provedoresSuportados) {
    const viewer = ehViewer();
    const id = (p) => `cfg-${p}-${r.recurso}`;
    const nome = rotuloRecurso(r.recurso);
    const v = (campo) => String(valorAtual(r, campo));
    const mudou = rascunhos.has(r.recurso);

    const chk = el("input", {
      type: "checkbox",
      class: "switch",
      id: id("hab"),
      checked: Boolean(valorAtual(r, "habilitado")),
      disabled: viewer,
      "aria-label": `${nome} ligado`,
      onChange: (e) => {
        // Booleano nao passa por editar(): String(false) e "" confundiriam a comparacao.
        const rasc = { ...rascunhos.get(r.recurso) };
        if (e.target.checked === Boolean(r.habilitado)) delete rasc.habilitado;
        else rasc.habilitado = e.target.checked;
        if (Object.keys(rasc).length === 0) rascunhos.delete(r.recurso);
        else rascunhos.set(r.recurso, rasc);
        marcarLinha(r.recurso);
      },
    });
    const selProv = el("select", {
      class: "select select-sm", id: id("prov"), disabled: viewer, "aria-label": `Provedor de ${nome}`,
      onChange: (e) => editar(r, "provedor_primario", e.target.value),
    },
      provedoresSuportados.map((p) => el("option", { value: p, selected: v("provedor_primario") === p }, rotuloProvedor(p)))
    );
    const campo = (chave, sufixo, rotulo, classe, extra = {}) => el("input", {
      class: `input input-sm ${classe}`,
      id: id(sufixo),
      value: v(chave),
      disabled: viewer,
      "aria-label": `${rotulo} de ${nome}`,
      spellcheck: "false",
      onInput: (e) => editar(r, chave, e.target.value),
      ...extra,
    });
    const numero = (min, max) => ({ type: "number", min, max });

    const reserva = v("provedor_fallback") ? `Reserva ${rotuloProvedor(v("provedor_fallback"))}` : "Sem reserva";

    return el("tr", { class: mudou ? "alterada" : "", dataset: { testid: `config-recurso-${r.recurso}`, recurso: r.recurso } },
      el("td", { class: "cfg-res" },
        el("span", { class: "cell-main" }, nome),
        el("button", {
          type: "button",
          class: "link-btn cell-sub",
          dataset: { testid: `btn-fallback-${r.recurso}` },
          onClick: () => abrirModalFallback(r, provedoresSuportados),
        }, `${reserva}, até ${v("max_tokens")} tokens`)
      ),
      el("td", null, chk),
      el("td", null, el("div", { class: "cfg-provmodel" }, selProv, campo("modelo_primario", "mod", "Modelo", "mono"))),
      el("td", null, campo("segredo_ref", "ref", "Chave", "mono w-ref", { placeholder: "Padrão do servidor", list: "datalist-segredos-refs" })),
      el("td", { class: "num" }, campo("limite_rpm", "rpm", "Chamadas por minuto", "num tabular w-num", numero("1", "100000"))),
      el("td", { class: "num" }, campo("limite_tpm", "tpm", "Tokens por minuto", "num tabular w-num-lg", numero("1", "100000000"))),
      el("td", { class: "num" }, campo("timeout_ms", "timeout", "Tempo limite em ms", "num tabular w-num", numero("500", "30000"))),
      el("td", { class: "num" },
        el("div", { class: "cfg-acoes" },
          el("button", {
            type: "button",
            class: "btn btn-sm",
            disabled: viewer || !mudou,
            dataset: { testid: `btn-salvar-${r.recurso}` },
            onClick: () => salvar(r.recurso),
          }, "Salvar"),
          el("button", {
            type: "button",
            class: "link-btn aviso-alterada",
            hidden: !mudou,
            dataset: { testid: `btn-descartar-${r.recurso}` },
            onClick: () => {
              rascunhos.delete(r.recurso);
              redesenharComFoco(container, renderizar);
            },
          }, "Desfazer")
        )
      )
    );
  }

  function renderConfigRecursos(provedoresSuportados) {
    const recursos = cfg?.recursos || [];
    const semBanco = Boolean(cfg?.banco_indisponivel);
    return el("section", { class: "panel", dataset: { testid: "config-5-recursos" } },
      cabecalhoPainel({
        titulo: "Recursos de IA",
        subtitulo: "Provedor, chave e limites de cada um",
        direita: semBanco ? null : el("div", { role: "status", dataset: { testid: "config-nao-salvo" } }, situacaoEdicao()),
      }),
      semBanco
        ? el("div", { class: "chart-empty" }, "Indisponível")
        : tabelaAdaptavel(
            el("table", { class: "table table-edit" },
              el("thead", null,
                el("tr", null,
                  el("th", null, "Recurso"),
                  el("th", null, "Ligado"),
                  el("th", null, "Provedor e modelo"),
                  el("th", null, "Chave"),
                  el("th", { class: "num" }, "Chamadas/min"),
                  el("th", { class: "num" }, "Tokens/min"),
                  el("th", { class: "num" }, "Limite (ms)"),
                  el("th", { class: "num" }, "")
                )
              ),
              el("tbody", null, recursos.map((r) => renderLinhaRecurso(r, provedoresSuportados)))
            )
          )
    );
  }

  function renderizar() {
    limparNo(container);
    const provedoresSuportados = cfg?.provedores_suportados || [];
    const semBanco = Boolean(cfg?.banco_indisponivel || segredos?.banco_indisponivel);

    container.appendChild(cabecalhoPagina({
      titulo: "Configuração e Chaves",
      ambiente: ctx.ambiente,
      subtitulo: ctx.ambiente === "prod"
        ? "O que você salvar aqui vale para quem usa o app."
        : "Toda mudança fica registrada na auditoria.",
    }));
    if (semBanco) {
      container.appendChild(avisoIndisponivel({
        testid: "banner-config-indisponivel",
        texto: "O banco de dados não respondeu. Sem os valores atuais, a edição fica bloqueada.",
        aoTentar: recarregar,
      }));
    }
    container.appendChild(el("datalist", { id: "datalist-segredos-refs" },
      (segredos?.segredos || []).map((s) => el("option", { value: s.ref_id }))
    ));
    container.appendChild(renderConfigRecursos(provedoresSuportados));
    container.appendChild(renderCofre(provedoresSuportados));
    container.appendChild(renderInvariantes());
  }

  await carregar();

  container.addEventListener("pagina-visivel", () => {
    if (ctx.entrada?.mostrar) mostrarBloco(container, ctx.entrada.mostrar);
  }, { once: true });
}
