// Aba 3 · Configuracao & Chaves.
// - Painel fixo somente-leitura das Invariantes de Privacidade & Experiencia da TV
// - Configuracao por recurso (5 recursos no ambiente selecionado)
// - Cofre de segredos por referencia (vault://...) com fluxos write-only seguros
//   (input password limpo imediatamente ao enviar; ZERO valor bruto exibido).

import {
  apiAdmin,
  el,
  fmtDataHora,
  fmtEstadoSegredo,
  limparNo,
  rotuloProvedor,
  rotuloRecurso,
} from "../api.js";

export async function montarConfiguracao(container, ctx) {
  let cfg = null;
  let segredos = [];
  let mostrarTodosAmbientes = false;
  let refSelecionadaRotacao = "";

  async function carregar() {
    const [resCfg, resSeg] = await Promise.all([
      apiAdmin.obterConfig(ctx.ambiente),
      apiAdmin.listarSegredos(mostrarTodosAmbientes ? "" : ctx.ambiente),
    ]);
    cfg = resCfg;
    segredos = resSeg?.segredos || [];
    if (!refSelecionadaRotacao || !segredos.some((s) => s.ref_id === refSelecionadaRotacao)) {
      refSelecionadaRotacao = segredos[0]?.ref_id || "";
    }
    renderizar();
  }

  function renderInvariantes() {
    const lista = cfg?.invariantes_lista || [];
    return el("section", {
      class: "card card-elevated",
      dataset: { testid: "painel-invariantes" },
    },
      el("div", { class: "card-header" },
        el("div", null,
          el("h2", { class: "card-title" }, "Invariantes de Privacidade & Experiência da TV (Somente Leitura)"),
          el("p", { class: "card-subtitle" }, "Regras imutáveis protegidas no Worker: qualquer tentativa de desativação é rejeitada com HTTP 400.")
        ),
        el("span", { class: "badge badge-ok" }, "Protegidas · Imutáveis")
      ),
      el("div", { class: "invariants-grid" },
        lista.map((inv) =>
          el("div", { class: "invariant-card", dataset: { invariante: inv.chave } },
            el("div", { class: "invariant-title" },
              el("span", { class: "badge badge-ok" }, "Ativa"),
              el("span", null, inv.titulo)
            ),
            el("p", { class: "invariant-desc" }, inv.descricao)
          )
        )
      )
    );
  }

  function renderCardRecurso(r, provedoresSuportados, ehViewer) {
    const chkHabilitado = el("input", {
      type: "checkbox",
      class: "toggle-input",
      checked: Boolean(r.habilitado),
      disabled: ehViewer,
      id: `cfg-hab-${r.recurso}`,
    });

    const selProv = el("select", { class: "select", id: `cfg-prov-${r.recurso}`, disabled: ehViewer },
      provedoresSuportados.map((p) =>
        el("option", { value: p, selected: r.provedor_primario === p }, rotuloProvedor(p))
      )
    );
    const inpMod = el("input", {
      class: "input mono",
      id: `cfg-mod-${r.recurso}`,
      value: r.modelo_primario || "",
      disabled: ehViewer,
    });
    const inpRef = el("input", {
      class: "input mono",
      id: `cfg-ref-${r.recurso}`,
      value: r.segredo_ref || "",
      placeholder: `vault://${ctx.ambiente}/${r.provedor_primario}/primary`,
      list: "datalist-segredos-refs",
      disabled: ehViewer,
    });

    const selProvFb = el("select", { class: "select", id: `cfg-fb-prov-${r.recurso}`, disabled: ehViewer },
      el("option", { value: "", selected: !r.provedor_fallback }, "Sem fallback"),
      provedoresSuportados.map((p) =>
        el("option", { value: p, selected: r.provedor_fallback === p }, rotuloProvedor(p))
      )
    );
    const inpModFb = el("input", {
      class: "input mono",
      id: `cfg-fb-mod-${r.recurso}`,
      value: r.modelo_fallback || "",
      placeholder: "modelo fallback",
      disabled: ehViewer,
    });
    const inpRefFb = el("input", {
      class: "input mono",
      id: `cfg-fb-ref-${r.recurso}`,
      value: r.segredo_fallback_ref || "",
      placeholder: "vault://... (opcional)",
      list: "datalist-segredos-refs",
      disabled: ehViewer,
    });

    const inpRpm = el("input", {
      class: "input tabular",
      id: `cfg-rpm-${r.recurso}`,
      type: "number",
      min: "1",
      max: "100000",
      value: String(r.limite_rpm ?? 60),
      disabled: ehViewer,
    });
    const inpMaxTok = el("input", {
      class: "input tabular",
      id: `cfg-maxtok-${r.recurso}`,
      type: "number",
      min: "32",
      max: "32000",
      value: String(r.max_tokens ?? 700),
      disabled: ehViewer,
    });
    const inpTimeout = el("input", {
      class: "input tabular",
      id: `cfg-timeout-${r.recurso}`,
      type: "number",
      min: "500",
      max: "30000",
      value: String(r.timeout_ms ?? 4500),
      disabled: ehViewer,
    });

    const statusBadge = el("span", {
      class: r.habilitado ? "badge badge-ok" : "badge badge-muted",
    }, r.habilitado ? "Ativo" : "Desligado");

    const form = el("form", {
      class: "resource-config-card",
      dataset: { testid: `config-recurso-${r.recurso}`, recurso: r.recurso },
      onSubmit: async (e) => {
        e.preventDefault();
        if (ehViewer) {
          ctx.notificar("warn", "Perfil somente-leitura (viewer): salvar configuração exige role admin (403).");
          return;
        }
        try {
          await apiAdmin.atualizarConfigRecurso(r.recurso, {
            ambiente: ctx.ambiente,
            habilitado: chkHabilitado.checked,
            provedor_primario: selProv.value,
            modelo_primario: inpMod.value.trim(),
            segredo_ref: inpRef.value.trim(),
            provedor_fallback: selProvFb.value,
            modelo_fallback: inpModFb.value.trim(),
            segredo_fallback_ref: inpRefFb.value.trim(),
            limite_rpm: Math.round(Number(inpRpm.value)),
            max_tokens: Math.round(Number(inpMaxTok.value)),
            timeout_ms: Math.round(Number(inpTimeout.value)),
          });
          await carregar();
          ctx.notificar("ok", `Configuração de ${rotuloRecurso(r.recurso)} (${ctx.ambiente}) salva e registrada na auditoria.`);
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    },
      el("div", { class: "resource-config-head" },
        el("div", { class: "resource-config-title" },
          el("span", null, rotuloRecurso(r.recurso)),
          el("span", { class: "mono text-muted" }, r.recurso),
          statusBadge,
          r.recurso === "traducao"
            ? el("span", { class: "badge badge-nuvio" }, "Nasce desligada por padrão")
            : null
        ),
        el("label", { class: "toggle-label", for: `cfg-hab-${r.recurso}` },
          chkHabilitado,
          "Habilitado neste ambiente"
        )
      ),
      el("div", { class: "resource-fields-grid" },
        el("div", { class: "field" }, el("label", { for: `cfg-prov-${r.recurso}` }, "Provedor primário"), selProv),
        el("div", { class: "field" }, el("label", { for: `cfg-mod-${r.recurso}` }, "Modelo primário"), inpMod),
        el("div", { class: "field" }, el("label", { for: `cfg-ref-${r.recurso}` }, "Referência segredo"), inpRef),
        el("div", { class: "field" }, el("label", { for: `cfg-fb-prov-${r.recurso}` }, "Provedor fallback"), selProvFb),
        el("div", { class: "field" }, el("label", { for: `cfg-fb-mod-${r.recurso}` }, "Modelo fallback"), inpModFb)
      ),
      el("div", { class: "resource-fields-grid mt-sm" },
        el("div", { class: "field" }, el("label", { for: `cfg-fb-ref-${r.recurso}` }, "Ref. segredo fallback"), inpRefFb),
        el("div", { class: "field" }, el("label", { for: `cfg-rpm-${r.recurso}` }, "Limite RPM"), inpRpm),
        el("div", { class: "field" }, el("label", { for: `cfg-maxtok-${r.recurso}` }, "Max tokens"), inpMaxTok),
        el("div", { class: "field" }, el("label", { for: `cfg-timeout-${r.recurso}` }, "Timeout (ms)"), inpTimeout),
        el("div", { class: "field" },
          el("label", null, "Ação"),
          el("button", {
            type: "submit",
            class: "btn btn-primary",
            disabled: ehViewer,
            dataset: { testid: `btn-salvar-${r.recurso}` },
          }, "Salvar recurso")
        )
      ),
      el("div", { class: "resource-config-foot" },
        el("span", null, `Atualizado em: ${fmtDataHora(r.atualizado_em)} · por ${r.atualizado_por || "sistema"}`),
        el("span", null, "Nunca informe chaves brutas aqui — use referências vault://")
      )
    );

    return form;
  }

  function renderSecaoCofre(provedoresSuportados, ehViewer) {
    // Select para rotacao write-only
    const selRefRot = el("select", {
      class: "select mono",
      id: "vault-rot-ref",
      disabled: ehViewer || segredos.length === 0,
      onChange: (e) => { refSelecionadaRotacao = e.target.value; },
    },
      segredos.length === 0
        ? el("option", { value: "" }, "Nenhuma referência neste filtro")
        : segredos.map((s) =>
            el("option", {
              value: s.ref_id,
              selected: s.ref_id === refSelecionadaRotacao,
            }, `${s.ref_id} (v${s.versao} · ${s.estado})`)
          )
    );

    const inpValorRot = el("input", {
      class: "input mono",
      id: "vault-rot-valor",
      type: "password",
      autocomplete: "new-password",
      placeholder: "Nova chave write-only (limpa após envio)",
      disabled: ehViewer,
    });
    const inpBindingRot = el("input", {
      class: "input mono",
      id: "vault-rot-binding",
      placeholder: "Binding Cloudflare opcional (ex.: IA_DEV_OPENAI_KEY)",
      disabled: ehViewer,
    });

    const formRotacionar = el("form", {
      class: "vault-subcard",
      dataset: { testid: "form-rotacionar-segredo" },
      onSubmit: async (e) => {
        e.preventDefault();
        if (ehViewer) {
          ctx.notificar("warn", "Perfil somente-leitura (viewer): rotação exige role admin (403).");
          return;
        }
        const refAlvo = selRefRot.value;
        // Captura e limpa o input password IMEDIATAMENTE antes da requisicao.
        const valorWriteOnly = inpValorRot.value.trim();
        inpValorRot.value = "";
        const bindingVal = inpBindingRot.value.trim();

        if (!refAlvo) {
          ctx.notificar("warn", "Selecione uma referência do cofre para rotacionar.");
          return;
        }
        if (!valorWriteOnly && !bindingVal) {
          ctx.notificar("warn", "Informe o novo segredo write-only ou um binding_env.");
          return;
        }
        try {
          const res = await apiAdmin.rotacionarSegredo({
            ref_id: refAlvo,
            ...(valorWriteOnly ? { valor: valorWriteOnly } : {}),
            ...(bindingVal ? { binding_env: bindingVal } : {}),
          });
          inpBindingRot.value = "";
          await carregar();
          const masc = res?.segredo?.identificacao_mascarada || "***";
          const ver = res?.segredo?.versao || "";
          ctx.notificar("ok", `Referência ${refAlvo} rotacionada para v${ver} (máscara ${masc}). Valor bruto descartado da tela.`);
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    },
      el("h4", null, "Rotacionar / Substituir chave (write-only)"),
      el("p", null, "O valor é gravado cifrado (AES-256-GCM no modo local) e o campo é limpo imediatamente; apenas a máscara permanece visível."),
      el("div", { class: "vault-form-stack" },
        el("div", { class: "field" }, el("label", { for: "vault-rot-ref" }, "Referência alvo"), selRefRot),
        el("div", { class: "vault-row-2" },
          el("div", { class: "field" }, el("label", { for: "vault-rot-valor" }, "Novo segredo (write-only)"), inpValorRot),
          el("div", { class: "field" }, el("label", { for: "vault-rot-binding" }, "Binding Env (opcional)"), inpBindingRot)
        ),
        el("div", { class: "form-actions" },
          el("span", { class: "text-muted" }, "Incrementa versão e registra auditoria sanitizada."),
          el("button", {
            type: "submit",
            class: "btn btn-primary",
            disabled: ehViewer || segredos.length === 0,
            dataset: { testid: "btn-confirmar-rotacao" },
          }, "Rotacionar chave")
        )
      )
    );

    // Form cadastrar nova referencia
    const cadProv = el("select", { class: "select", id: "vault-cad-prov", disabled: ehViewer },
      provedoresSuportados.filter((p) => p !== "local").map((p) =>
        el("option", { value: p }, rotuloProvedor(p))
      )
    );
    const cadSlot = el("input", {
      class: "input mono",
      id: "vault-cad-slot",
      value: "secondary",
      placeholder: "primary / fallback / secondary",
      disabled: ehViewer,
      required: true,
    });
    const cadRotulo = el("input", {
      class: "input",
      id: "vault-cad-rotulo",
      placeholder: "Ex.: OpenAI Secundária",
      disabled: ehViewer,
    });
    const cadValor = el("input", {
      class: "input mono",
      id: "vault-cad-valor",
      type: "password",
      autocomplete: "new-password",
      placeholder: "Opcional (write-only; limpo ao enviar)",
      disabled: ehViewer,
    });
    const cadBinding = el("input", {
      class: "input mono",
      id: "vault-cad-binding",
      placeholder: "Ex.: IA_DEV_OPENAI_SEC_KEY",
      disabled: ehViewer,
    });

    const formCadastrar = el("form", {
      class: "vault-subcard",
      dataset: { testid: "form-cadastrar-segredo" },
      onSubmit: async (e) => {
        e.preventDefault();
        if (ehViewer) {
          ctx.notificar("warn", "Perfil somente-leitura (viewer): cadastro exige role admin (403).");
          return;
        }
        const valorWriteOnly = cadValor.value.trim();
        cadValor.value = "";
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
          cadRotulo.value = "";
          cadBinding.value = "";
          refSelecionadaRotacao = res?.segredo?.ref_id || refId;
          await carregar();
          ctx.notificar("ok", `Referência ${refId} cadastrada (estado: ${res?.segredo?.estado || "pendente"}).`);
        } catch (err) {
          ctx.notificar("danger", err.message);
        }
      },
    },
      el("h4", null, `Cadastrar nova referência (${ctx.ambiente})`),
      el("p", null, "Cria uma referência vault://<ambiente>/<provedor>/<slot> sem jamais exibir o valor salvo."),
      el("div", { class: "vault-form-stack" },
        el("div", { class: "vault-row-3" },
          el("div", { class: "field" }, el("label", { for: "vault-cad-prov" }, "Provedor"), cadProv),
          el("div", { class: "field" }, el("label", { for: "vault-cad-slot" }, "Slot"), cadSlot),
          el("div", { class: "field" }, el("label", { for: "vault-cad-rotulo" }, "Rótulo"), cadRotulo)
        ),
        el("div", { class: "vault-row-2" },
          el("div", { class: "field" }, el("label", { for: "vault-cad-valor" }, "Segredo write-only"), cadValor),
          el("div", { class: "field" }, el("label", { for: "vault-cad-binding" }, "Binding Env"), cadBinding)
        ),
        el("div", { class: "form-actions" },
          el("span", { class: "text-muted" }, `Formato: vault://${ctx.ambiente}/<provedor>/<slot>`),
          el("button", { type: "submit", class: "btn btn-primary", disabled: ehViewer }, "Cadastrar referência")
        )
      )
    );

    const toggleTodos = el("button", {
      type: "button",
      class: "btn btn-sm btn-ghost",
      onClick: async () => {
        mostrarTodosAmbientes = !mostrarTodosAmbientes;
        try { await carregar(); } catch (err) { ctx.notificar("danger", err.message); }
      },
    }, mostrarTodosAmbientes ? `Filtrar apenas ${ctx.ambiente}` : "Mostrar todos os ambientes");

    return el("section", { class: "card", dataset: { testid: "cofre-segredos" } },
      el("div", { class: "card-header" },
        el("div", null,
          el("h2", { class: "card-title" }, "Cofre de Segredos por Referência (Zero Valor Bruto)"),
          el("p", { class: "card-subtitle" }, "Metadados mascarados das chaves (ativa, pendente, revogada, expirada, ausente). Operações de escrita são estritamente write-only.")
        ),
        el("div", { class: "badges-row" },
          el("span", { class: "badge badge-nuvio" }, `${segredos.length} referência(s)`),
          toggleTodos
        )
      ),
      el("div", { class: "table-wrap" },
        el("table", { class: "data-table", dataset: { testid: "tabela-segredos" } },
          el("thead", null,
            el("tr", null,
              el("th", null, "Referência (ref_id)"),
              el("th", null, "Provedor / Slot"),
              el("th", null, "Estado"),
              el("th", null, "Identificação mascarada"),
              el("th", { class: "num" }, "Versão"),
              el("th", null, "Binding Env"),
              el("th", null, "Atualizado em / por"),
              el("th", null, "Ações")
            )
          ),
          el("tbody", null,
            segredos.length === 0
              ? el("tr", null, el("td", { colspan: "8", class: "text-muted" }, "Nenhuma referência de segredo encontrada."))
              : segredos.map((s) => {
                  const st = fmtEstadoSegredo(s.estado);
                  return el("tr", { dataset: { refRow: s.ref_id } },
                    el("td", null,
                      el("strong", { class: "mono" }, s.ref_id),
                      s.rotulo ? el("span", { class: "cell-sub" }, s.rotulo) : null
                    ),
                    el("td", null,
                      rotuloProvedor(s.provedor),
                      el("span", { class: "cell-sub mono" }, s.slot)
                    ),
                    el("td", null, el("span", { class: `badge ${st.classe}` }, st.rotulo)),
                    el("td", { class: "mono", dataset: { testid: `mascara-${s.ref_id}` } },
                      s.identificacao_mascarada || "—"
                    ),
                    el("td", { class: "num tabular" }, `v${s.versao}`),
                    el("td", { class: "mono text-muted" }, s.binding_env || "—"),
                    el("td", null,
                      fmtDataHora(s.atualizado_em),
                      el("span", { class: "cell-sub" }, `por ${s.atualizado_por || "sistema"}`)
                    ),
                    el("td", null,
                      el("div", { class: "actions-cell" },
                        el("button", {
                          type: "button",
                          class: "btn btn-sm",
                          disabled: ehViewer,
                          dataset: { testid: `btn-rotacionar-${s.ref_id}` },
                          onClick: () => {
                            refSelecionadaRotacao = s.ref_id;
                            selRefRot.value = s.ref_id;
                            inpValorRot.focus();
                          },
                        }, "Rotacionar"),
                        el("button", {
                          type: "button",
                          class: "btn btn-sm btn-danger",
                          disabled: ehViewer || s.estado === "revogada",
                          dataset: { testid: `btn-revogar-${s.ref_id}` },
                          onClick: async () => {
                            try {
                              await apiAdmin.revogarSegredo(s.ref_id);
                              await carregar();
                              ctx.notificar("ok", `Referência ${s.ref_id} revogada e removida do cofre ativo.`);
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
      ),
      el("div", { class: "vault-forms-grid" }, formRotacionar, formCadastrar)
    );
  }

  function renderizar() {
    limparNo(container);
    const wrap = el("div", { class: "section-gap" });
    const ehViewer = ctx.sessao?.role !== "admin";
    const provedoresSuportados = cfg?.provedores_suportados || ["openai", "anthropic", "gemini", "cloudflare", "deepl", "local"];

    // Datalist com as referencias disponiveis para autocomplete nos campos de recurso
    const datalist = el("datalist", { id: "datalist-segredos-refs" },
      segredos.map((s) => el("option", { value: s.ref_id }))
    );
    wrap.appendChild(datalist);

    wrap.appendChild(renderInvariantes());

    // Cofre de segredos logo abaixo das invariantes ou abaixo dos recursos:
    // Colocar Configuracao por Recurso + Cofre de Segredos bem estruturados.
    wrap.appendChild(renderSecaoCofre(provedoresSuportados, ehViewer));

    wrap.appendChild(el("section", { class: "card", dataset: { testid: "config-5-recursos" } },
      el("div", { class: "card-header" },
        el("div", null,
          el("h2", { class: "card-title" }, `Configuração por Recurso · ${ctx.ambiente}`),
          el("p", { class: "card-subtitle" }, "Controle independente dos 5 recursos de IA: provedor primário, fallback, limites e timeout.")
        ),
        ehViewer
          ? el("span", { class: "badge badge-warn" }, "Somente leitura (viewer)")
          : el("span", { class: "badge badge-nuvio" }, "Edição auditada")
      ),
      el("div", { class: "resources-config-list" },
        (cfg?.recursos || []).map((r) => renderCardRecurso(r, provedoresSuportados, ehViewer))
      )
    ));

    container.appendChild(wrap);
  }

  await carregar();
}
