// Aba 3 · Configuracao e Chaves.
// - Faixa compacta das invariantes da TV (somente leitura)
// - Cofre de segredos por referencia (vault://...) com fluxos write-only em modal
//   (input password limpo imediatamente ao enviar; ZERO valor bruto exibido)
// - Configuracao por recurso (5 recursos) com edicao inline auditada.

import {
  abrirModal,
  apiAdmin,
  cabecalhoPagina,
  cabecalhoPainel,
  cabecalhoSecao,
  el,
  fmtDataHora,
  fmtEstadoSegredo,
  icone,
  limparNo,
  rotuloProvedor,
  rotuloRecurso,
  statusPonto,
  svgEl,
  tomEstadoSegredo,
} from "../api.js";

function iconeCheck() {
  return svgEl("svg", {
    width: 14, height: 14, viewBox: "0 0 24 24", fill: "none", stroke: "currentColor",
    "stroke-width": "2", "stroke-linecap": "round", "stroke-linejoin": "round", "aria-hidden": "true",
  }, svgEl("path", { d: "M5 12.5l4.5 4.5L19 7.5" }));
}

export async function montarConfiguracao(container, ctx) {
  let cfg = null;
  let segredos = [];
  let mostrarTodosAmbientes = false;

  async function carregar() {
    const [resCfg, resSeg] = await Promise.all([
      apiAdmin.obterConfig(ctx.ambiente),
      apiAdmin.listarSegredos(mostrarTodosAmbientes ? "" : ctx.ambiente),
    ]);
    cfg = resCfg;
    segredos = resSeg?.segredos || [];
    renderizar();
  }

  const ehViewer = () => ctx.sessao?.role !== "admin";

  function renderInvariantes() {
    const lista = cfg?.invariantes_lista || [];
    return el("section", null,
      cabecalhoSecao({
        titulo: "Invariantes da TV",
        subtitulo: "Somente leitura · qualquer tentativa de desativação é rejeitada pelo Worker (HTTP 400)",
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
    }, "Rotacionar chave");

    const dialog = abrirModal("modal-rotacao", {
      titulo: "Rotacionar chave",
      subtitulo: `${segredo.ref_id} · versão atual v${segredo.versao}`,
      attrsForm: { dataset: { testid: "form-rotacionar-segredo" } },
      corpo: [
        el("div", { class: "field" },
          el("label", { for: "vault-rot-valor" }, "Nova chave (write-only)"),
          inpValor,
          el("span", { class: "field-hint" }, "Gravada cifrada; o campo é limpo no envio e apenas a máscara permanece visível.")
        ),
        el("div", { class: "field" },
          el("label", { for: "vault-rot-binding" }, "Binding de ambiente (opcional)"),
          inpBinding
        ),
      ],
      dica: "Incrementa a versão e audita",
      botaoPrimario: btnConfirmar,
      aoEnviar: async () => {
        if (ehViewer()) {
          inpValor.value = "";
          ctx.notificar("warn", "Perfil somente leitura (viewer): rotação exige role admin (403).");
          return;
        }
        // Captura e limpa o input password IMEDIATAMENTE antes da requisicao.
        const valorWriteOnly = inpValor.value.trim();
        inpValor.value = "";
        const bindingVal = inpBinding.value.trim();
        if (!valorWriteOnly && !bindingVal) {
          ctx.notificar("warn", "Informe a nova chave ou um binding de ambiente.");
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
          ctx.notificar("ok", `Chave rotacionada para v${ver} · máscara ${masc}.`);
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
      preview.textContent = `vault://${ctx.ambiente}/${cadProv.value}/${cadSlot.value.trim().toLowerCase() || "<slot>"}`;
    };
    cadProv.addEventListener("change", atualizarPreview);
    cadSlot.addEventListener("input", atualizarPreview);
    atualizarPreview();

    const dialog = abrirModal("modal-cadastro", {
      titulo: "Cadastrar referência",
      subtitulo: `Nova referência no cofre de ${ctx.ambiente}. O valor salvo nunca é exibido.`,
      attrsForm: { dataset: { testid: "form-cadastrar-segredo" } },
      corpo: [
        el("div", { class: "field-row" },
          el("div", { class: "field" }, el("label", { for: "vault-cad-prov" }, "Provedor"), cadProv),
          el("div", { class: "field" }, el("label", { for: "vault-cad-slot" }, "Slot"), cadSlot)
        ),
        preview,
        el("div", { class: "field" }, el("label", { for: "vault-cad-rotulo" }, "Rótulo"), cadRotulo),
        el("div", { class: "field" },
          el("label", { for: "vault-cad-valor" }, "Chave (write-only)"),
          cadValor,
          el("span", { class: "field-hint" }, "Sem chave, a referência nasce pendente.")
        ),
        el("div", { class: "field" }, el("label", { for: "vault-cad-binding" }, "Binding de ambiente (opcional)"), cadBinding),
      ],
      botaoPrimario: el("button", { type: "submit", class: "btn btn-primary", dataset: { testid: "btn-confirmar-cadastro" } }, "Cadastrar"),
      aoEnviar: async () => {
        const valorWriteOnly = cadValor.value.trim();
        cadValor.value = "";
        if (ehViewer()) {
          ctx.notificar("warn", "Perfil somente leitura (viewer): cadastro exige role admin (403).");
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
          ctx.notificar("ok", `Referência ${refId} cadastrada (${res?.segredo?.estado || "pendente"}).`);
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    });
  }

  function renderCofre(provedoresSuportados) {
    const viewer = ehViewer();
    return el("section", { dataset: { testid: "cofre-segredos" } },
      cabecalhoSecao({
        titulo: "Cofre de segredos",
        subtitulo: `Referências vault:// · ${segredos.length} ${segredos.length === 1 ? "referência" : "referências"} · valores write-only, nunca exibidos`,
        acoes: [
          el("button", {
            type: "button",
            class: "btn",
            "aria-pressed": mostrarTodosAmbientes ? "true" : "false",
            dataset: { testid: "btn-todos-ambientes" },
            onClick: async () => {
              mostrarTodosAmbientes = !mostrarTodosAmbientes;
              try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
            },
          }, mostrarTodosAmbientes ? `Apenas ${ctx.ambiente}` : "Todos os ambientes"),
          el("button", {
            type: "button",
            class: "btn btn-primary",
            disabled: viewer,
            dataset: { testid: "btn-cadastrar-referencia" },
            onClick: () => abrirModalCadastro(provedoresSuportados),
          }, icone("mais", 14), "Cadastrar referência"),
        ],
      }),
      el("div", { class: "panel" },
        el("div", { class: "table-wrap" },
          el("table", { class: "table", dataset: { testid: "tabela-segredos" } },
            el("thead", null,
              el("tr", null,
                el("th", null, "Referência"),
                el("th", null, "Provedor"),
                el("th", null, "Estado"),
                el("th", null, "Máscara"),
                el("th", { class: "num" }, "Versão"),
                el("th", null, "Atualizado"),
                el("th", { class: "num" }, "")
              )
            ),
            el("tbody", null,
              segredos.length === 0
                ? el("tr", { class: "empty-row" }, el("td", { colspan: "7" }, "Nenhuma referência neste ambiente."))
                : segredos.map((s) => {
                    const st = fmtEstadoSegredo(s.estado);
                    const revogada = s.estado === "revogada";
                    return el("tr", { dataset: { refRow: s.ref_id } },
                      el("td", null,
                        el("span", { class: "cell-main mono" }, s.ref_id),
                        s.rotulo ? el("span", { class: "cell-sub" }, s.rotulo) : null
                      ),
                      el("td", null,
                        el("span", { class: "soft" }, rotuloProvedor(s.provedor)),
                        el("span", { class: "cell-sub mono" }, s.slot)
                      ),
                      el("td", null, statusPonto(tomEstadoSegredo(s.estado), st.rotulo, { class: "status-sm" })),
                      el("td", { class: "mono soft", dataset: { testid: `mascara-${s.ref_id}` } }, s.identificacao_mascarada || "—"),
                      el("td", { class: "num soft" }, `v${s.versao}`),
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
                          }, "Rotacionar"),
                          el("span", { class: "sep", "aria-hidden": "true" }, "·"),
                          el("button", {
                            type: "button",
                            class: "link-btn danger",
                            disabled: viewer || revogada,
                            dataset: { testid: `btn-revogar-${s.ref_id}` },
                            onClick: async () => {
                              try {
                                await apiAdmin.revogarSegredo(s.ref_id);
                                await carregar();
                                ctx.notificar("ok", `Referência ${s.ref_id} revogada.`);
                              } catch (err) {
                                ctx.notificar("danger", err.message);
                              }
                            },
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

  function abrirModalFallback(r, provedoresSuportados, aoSalvar) {
    const selProvFb = el("select", { class: "select", id: `cfg-fb-prov-${r.recurso}` },
      el("option", { value: "", selected: !r.provedor_fallback }, "Sem fallback"),
      provedoresSuportados.map((p) => el("option", { value: p, selected: r.provedor_fallback === p }, rotuloProvedor(p)))
    );
    const inpModFb = el("input", { class: "input mono", id: `cfg-fb-mod-${r.recurso}`, value: r.modelo_fallback || "", placeholder: "Modelo de fallback" });
    const inpRefFb = el("input", {
      class: "input mono",
      id: `cfg-fb-ref-${r.recurso}`,
      value: r.segredo_fallback_ref || "",
      placeholder: "vault://… (opcional)",
      list: "datalist-segredos-refs",
    });
    const inpMaxTok = el("input", {
      class: "input num tabular",
      id: `cfg-maxtok-${r.recurso}`,
      type: "number",
      min: "32",
      max: "32000",
      value: String(r.max_tokens ?? 700),
    });
    const dialog = abrirModal("modal-fallback", {
      titulo: `Fallback e limites · ${rotuloRecurso(r.recurso)}`,
      subtitulo: `Ambiente ${ctx.ambiente}. Nunca informe chaves brutas — use referências vault://.`,
      corpo: [
        el("div", { class: "field-row" },
          el("div", { class: "field" }, el("label", { for: selProvFb.id }, "Provedor de fallback"), selProvFb),
          el("div", { class: "field" }, el("label", { for: inpModFb.id }, "Modelo de fallback"), inpModFb)
        ),
        el("div", { class: "field" }, el("label", { for: inpRefFb.id }, "Referência do fallback"), inpRefFb),
        el("div", { class: "field" }, el("label", { for: inpMaxTok.id }, "Máx. tokens por chamada"), inpMaxTok),
      ],
      botaoPrimario: el("button", { type: "submit", class: "btn btn-primary", disabled: ehViewer() }, "Salvar"),
      aoEnviar: async () => {
        const ok = await aoSalvar({
          provedor_fallback: selProvFb.value,
          modelo_fallback: inpModFb.value.trim(),
          segredo_fallback_ref: inpRefFb.value.trim(),
          max_tokens: Math.round(Number(inpMaxTok.value)),
        });
        if (ok) dialog.close();
      },
    });
  }

  function renderLinhaRecurso(r, provedoresSuportados) {
    const viewer = ehViewer();
    const id = (p) => `cfg-${p}-${r.recurso}`;

    const chk = el("input", {
      type: "checkbox",
      class: "switch",
      id: id("hab"),
      checked: Boolean(r.habilitado),
      disabled: viewer,
      "aria-label": `${rotuloRecurso(r.recurso)} habilitado`,
    });
    const selProv = el("select", { class: "select select-sm", id: id("prov"), disabled: viewer, "aria-label": "Provedor" },
      provedoresSuportados.map((p) => el("option", { value: p, selected: r.provedor_primario === p }, rotuloProvedor(p)))
    );
    const inpMod = el("input", { class: "input input-sm mono", id: id("mod"), value: r.modelo_primario || "", disabled: viewer, "aria-label": "Modelo", spellcheck: "false" });
    const inpRef = el("input", {
      class: "input input-sm mono w-ref",
      id: id("ref"),
      value: r.segredo_ref || "",
      placeholder: "Sem referência",
      list: "datalist-segredos-refs",
      disabled: viewer,
      "aria-label": "Referência do cofre",
      spellcheck: "false",
    });
    const numInput = (p, valor, min, max, classe = "w-num") => el("input", {
      class: `input input-sm num tabular ${classe}`,
      id: id(p),
      type: "number",
      min,
      max,
      value: String(valor),
      disabled: viewer,
    });
    const inpRpm = numInput("rpm", r.limite_rpm ?? 60, "1", "100000");
    const inpTpm = numInput("tpm", r.limite_tpm ?? 120000, "1", "100000000", "w-num-lg");
    const inpTimeout = numInput("timeout", r.timeout_ms ?? 4500, "500", "30000");
    inpRpm.setAttribute("aria-label", "RPM");
    inpTpm.setAttribute("aria-label", "TPM");
    inpTimeout.setAttribute("aria-label", "Timeout em ms");

    const salvar = async (extra = {}) => {
      if (viewer) {
        ctx.notificar("warn", "Perfil somente leitura (viewer): salvar configuração exige role admin (403).");
        return false;
      }
      try {
        await apiAdmin.atualizarConfigRecurso(r.recurso, {
          ambiente: ctx.ambiente,
          habilitado: chk.checked,
          provedor_primario: selProv.value,
          modelo_primario: inpMod.value.trim(),
          segredo_ref: inpRef.value.trim(),
          provedor_fallback: r.provedor_fallback || "",
          modelo_fallback: r.modelo_fallback || "",
          segredo_fallback_ref: r.segredo_fallback_ref || "",
          limite_rpm: Math.round(Number(inpRpm.value)),
          limite_tpm: Math.round(Number(inpTpm.value)),
          max_tokens: Math.round(Number(r.max_tokens ?? 700)),
          timeout_ms: Math.round(Number(inpTimeout.value)),
          ...extra,
        });
        await carregar();
        ctx.notificar("ok", `${rotuloRecurso(r.recurso)} (${ctx.ambiente}) salvo e auditado.`);
        return true;
      } catch (err) {
        ctx.notificar("danger", err.message);
        return false;
      }
    };

    const fallbackTxt = r.provedor_fallback
      ? `Fallback ${rotuloProvedor(r.provedor_fallback)}`
      : "Sem fallback";

    return el("tr", { dataset: { testid: `config-recurso-${r.recurso}`, recurso: r.recurso } },
      el("td", { class: "cfg-res" },
        el("span", { class: "cell-main" }, rotuloRecurso(r.recurso)),
        el("button", {
          type: "button",
          class: "link-btn cell-sub",
          title: "Fallback e limites avançados",
          dataset: { testid: `btn-fallback-${r.recurso}` },
          onClick: () => abrirModalFallback(r, provedoresSuportados, salvar),
        }, `${fallbackTxt} · ${r.max_tokens ?? "—"} tokens`)
      ),
      el("td", null, chk),
      el("td", null, el("div", { class: "cfg-provmodel" }, selProv, inpMod)),
      el("td", null, inpRef),
      el("td", { class: "num" }, inpRpm),
      el("td", { class: "num" }, inpTpm),
      el("td", { class: "num" }, inpTimeout),
      el("td", { class: "num" },
        el("button", {
          type: "button",
          class: "btn btn-sm",
          disabled: viewer,
          dataset: { testid: `btn-salvar-${r.recurso}` },
          onClick: () => salvar(),
        }, "Salvar")
      )
    );
  }

  function renderConfigRecursos(provedoresSuportados) {
    const recursos = cfg?.recursos || [];
    return el("section", { class: "panel", dataset: { testid: "config-5-recursos" } },
      cabecalhoPainel({
        titulo: "Configuração por recurso",
        subtitulo: `${recursos.length} recursos em ${ctx.ambiente} · provedor, referência do cofre, limites e timeout`,
        direita: ehViewer()
          ? statusPonto("warn", "Somente leitura", { class: "status-sm" })
          : el("span", { class: "panel-meta" }, "Edições auditadas"),
      }),
      el("div", { class: "table-wrap" },
        el("table", { class: "table table-edit" },
          el("thead", null,
            el("tr", null,
              el("th", null, "Recurso"),
              el("th", null, "Ativo"),
              el("th", null, "Provedor / Modelo"),
              el("th", null, "Referência do cofre"),
              el("th", { class: "num" }, "RPM"),
              el("th", { class: "num" }, "TPM"),
              el("th", { class: "num" }, "Timeout ms"),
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
    const provedoresSuportados = cfg?.provedores_suportados || ["openai", "anthropic", "gemini", "cloudflare", "deepl", "local"];

    container.appendChild(cabecalhoPagina({
      titulo: "Configuração e Chaves",
      subtitulo: `Ambiente ${ctx.ambiente} · toda alteração é registrada na auditoria`,
    }));
    container.appendChild(el("datalist", { id: "datalist-segredos-refs" },
      segredos.map((s) => el("option", { value: s.ref_id }))
    ));
    container.appendChild(renderInvariantes());
    container.appendChild(renderCofre(provedoresSuportados));
    container.appendChild(renderConfigRecursos(provedoresSuportados));
  }

  await carregar();
}
