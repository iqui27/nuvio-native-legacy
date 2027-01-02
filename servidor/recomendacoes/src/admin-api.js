// Roteador HTTP completo da API do Painel Administrativo (/admin/api/*).
// Protegido por auth fail-closed (admin-auth.js), sem CORS *, com headers de
// seguranca estritos e auditoria sanitizada em toda mutacao.

import {
  autenticarTokenDireto,
  emitirCookieSessaoAdmin,
  headerLimparCookieAdmin,
  HEADERS_SEGURANCA_ADMIN,
  respostaJsonAdmin,
  verificarAuthAdmin,
  verificarConfiguracaoAuthAdmin,
} from "./admin-auth.js";
import {
  consultarCodigo,
  criarConhecido,
  criarEnquete,
  encerrarEnquete,
  obterAlertasOperacao,
  obterTvs,
  obterUso,
  removerConhecido,
} from "./admin-operacao.js";
import { listarAuditoria, registrarAuditoria } from "./ia-auditoria.js";
import {
  alterarEstadoSegredo,
  cadastrarSegredo,
  listarSegredos,
  normalizarSegredoRef,
  revogarSegredo,
  rotacionarSegredo,
} from "./ia-cofre.js";
import {
  AMBIENTES_VALIDOS,
  atualizarConfigRecurso,
  normalizarAmbiente,
  obterConfigAmbiente,
} from "./ia-config.js";
import {
  criarTarifa,
  listarTarifas,
  obterResumoCustos,
  salvarOrcamento,
} from "./ia-custos.js";
import { ehErroDeBanco, ErroBancoIndisponivel, MENSAGEM_BANCO_INDISPONIVEL } from "./ia-erros.js";
import { obterMetricasFarol } from "./ia-farol-metricas.js";
import { obterVisaoGeral } from "./ia-telemetria.js";

const CORPO_ADMIN_MAX = 64 * 1024;

async function lerJsonLimitado(req) {
  const cl = Number(req.headers.get("content-length"));
  if (Number.isFinite(cl) && cl > CORPO_ADMIN_MAX) {
    return { ok: false, status: 413, erro: "corpo_grande" };
  }
  let texto = "";
  try {
    texto = await req.text();
  } catch {
    return { ok: false, status: 400, erro: "corpo_ilegivel" };
  }
  if (texto.length > CORPO_ADMIN_MAX) {
    return { ok: false, status: 413, erro: "corpo_grande" };
  }
  const limpo = texto.trim();
  if (!limpo) return { ok: true, corpo: {} };
  try {
    const obj = JSON.parse(limpo);
    if (typeof obj !== "object" || obj === null || Array.isArray(obj)) {
      return { ok: false, status: 400, erro: "json_objeto_esperado" };
    }
    return { ok: true, corpo: obj };
  } catch {
    return { ok: false, status: 400, erro: "json_invalido" };
  }
}

function extrairRefCaminho(rota, prefixo, sufixo = "") {
  if (!rota.startsWith(prefixo)) return null;
  let resto = rota.slice(prefixo.length);
  if (sufixo) {
    if (!resto.endsWith(sufixo)) return null;
    resto = resto.slice(0, resto.length - sufixo.length);
  }
  if (!resto) return null;
  return normalizarSegredoRef(resto);
}

// Consulta de lista: com o banco fora, responde 200 com `banco_indisponivel`
// (mesmo contrato de custos e visao geral), nunca uma lista vazia que parece real.
async function lerOuIndisponivel(ler) {
  try {
    return { itens: await ler(), indisponivel: null };
  } catch (err) {
    if (!(err instanceof ErroBancoIndisponivel)) throw err;
    return {
      itens: [],
      indisponivel: { status: "unavailable", banco_indisponivel: true, mensagem: MENSAGEM_BANCO_INDISPONIVEL },
    };
  }
}

// Correcoes conhecidas e enquetes: as unicas escritas das abas do app inteiro.
// Quem chama ja passou pela checagem de administrador (viewer recebe 403 antes).
async function mutacaoOperacao(rota, metodo, req, env, ts) {
  const resumoCorrecao = ({ conhecido: c }) => ({
    estado: c.estado, versao: c.versao, nota_pt: c.nota_pt, nota_en: c.nota_en,
  });
  const alvoCorrecao = ({ conhecido: c }) => `correcao:${c.codigo}:${c.plataforma}`;
  const alvoEnquete = ({ enquete }) => `enquete:${enquete.id}`;

  if (metodo === "DELETE" && rota.startsWith("/admin/api/tvs/conhecidos/")) {
    const res = await removerConhecido(env, rota.slice("/admin/api/tvs/conhecidos/".length));
    return { res, acao: "remover_correcao", alvo: alvoCorrecao, resumo: resumoCorrecao, status: 200 };
  }
  if (metodo !== "POST") return null;
  const encerrar = rota.match(/^\/admin\/api\/uso\/enquetes\/([A-Za-z0-9_-]{1,47})\/encerrar$/);
  if (encerrar) {
    const res = await encerrarEnquete(env, encerrar[1], ts);
    return { res, acao: "encerrar_enquete", alvo: alvoEnquete, resumo: (r) => ({ pergunta: r.enquete.pergunta }), status: 200 };
  }
  const criaCorrecao = rota === "/admin/api/tvs/conhecidos";
  if (!criaCorrecao && rota !== "/admin/api/uso/enquetes") return null;
  const lido = await lerJsonLimitado(req);
  if (!lido.ok) return { res: lido };
  if (criaCorrecao) {
    return { res: await criarConhecido(env, lido.corpo), acao: "criar_correcao", alvo: alvoCorrecao, resumo: resumoCorrecao, status: 201 };
  }
  return {
    res: await criarEnquete(env, lido.corpo, ts), acao: "criar_enquete", alvo: alvoEnquete,
    resumo: ({ enquete: e }) => ({ pergunta: e.pergunta, opcoes: e.opcoes, fim: e.fim }), status: 201,
  };
}

export async function rotaAdminApi(req, env, url, opcoes = {}) {
  try {
    return await rotearAdminApi(req, env, url, opcoes);
  } catch (err) {
    if (!ehErroDeBanco(err)) throw err;
    return respostaJsonAdmin({
      erro: "banco_indisponivel",
      detalhe: err instanceof ErroBancoIndisponivel
        ? "O banco de dados não respondeu. Nada foi alterado."
        : "O banco de dados falhou no meio da operação. Confira os valores antes de tentar de novo.",
    }, 503);
  }
}

async function rotearAdminApi(req, env, url, { agora = () => Math.floor(Date.now() / 1000) } = {}) {
  const rota = url.pathname;
  const metodo = req.method.toUpperCase();
  const ehHttps = url.protocol === "https:";
  const ts = agora();

  // Preflight sem Access-Control-Allow-Origin: * (isolamento estrito do painel).
  if (metodo === "OPTIONS") {
    return new Response(null, { status: 204, headers: HEADERS_SEGURANCA_ADMIN });
  }

  // Fail-closed: bloqueia qualquer rota /admin/api/* com 503 se auth nao estiver
  // devidamente configurada e isolada de DIAG_TOKEN / LOGLINK_TOKEN.
  const cfgAuth = await verificarConfiguracaoAuthAdmin(env);
  if (!cfgAuth.ok) {
    return respostaJsonAdmin({ erro: cfgAuth.erro, detalhe: cfgAuth.detalhe }, cfgAuth.status);
  }

  // --- Sessao / Login / Logout ---------------------------------------------
  if ((rota === "/admin/api/auth/login" || rota === "/admin/api/sessao") && metodo === "POST") {
    const lido = await lerJsonLimitado(req);
    if (!lido.ok) return respostaJsonAdmin({ erro: lido.erro }, lido.status);

    const token = typeof lido.corpo?.token === "string" ? lido.corpo.token : "";
    const atorReq = typeof lido.corpo?.ator === "string" ? lido.corpo.ator : "";
    const resAuth = await autenticarTokenDireto(env, token, atorReq);

    if (!resAuth.ok) {
      await registrarAuditoria(env, {
        ts,
        ator: atorReq || "anonimo",
        ambiente: "global",
        acao: "login_negado",
        alvo: rota,
        resumo_diff: { motivo: resAuth.erro, status: resAuth.status },
      });
      return respostaJsonAdmin({ erro: resAuth.erro }, resAuth.status);
    }

    const sessao = await emitirCookieSessaoAdmin(env, {
      ator: resAuth.ator,
      role: resAuth.role,
      agora: ts,
      secure: ehHttps,
    });

    await registrarAuditoria(env, {
      ts,
      ator: sessao.ator,
      ambiente: "global",
      acao: "login_admin",
      alvo: rota,
      resumo_diff: { role: sessao.role },
    });

    return respostaJsonAdmin(
      {
        ok: 1,
        autenticado: true,
        ator: sessao.ator,
        role: sessao.role,
        expira_em: sessao.expira_em,
        ambientes: AMBIENTES_VALIDOS,
      },
      200,
      { "set-cookie": sessao.header }
    );
  }

  if (
    (rota === "/admin/api/auth/logout" && metodo === "POST") ||
    (rota === "/admin/api/sessao" && metodo === "DELETE")
  ) {
    return respostaJsonAdmin(
      { ok: 1 },
      200,
      { "set-cookie": headerLimparCookieAdmin(ehHttps) }
    );
  }

  // --- Verificacao obrigatoria de credencial e permissao -------------------
  const auth = await verificarAuthAdmin(req, env, { agora: ts });
  if (!auth.ok) {
    return respostaJsonAdmin(
      { erro: auth.erro, ...(auth.detalhe ? { detalhe: auth.detalhe } : {}) },
      auth.status
    );
  }

  // --- Identidade da sessao atual ------------------------------------------
  if ((rota === "/admin/api/auth/me" || rota === "/admin/api/sessao") && metodo === "GET") {
    return respostaJsonAdmin({
      autenticado: true,
      ator: auth.ator,
      role: auth.role,
      ambientes: AMBIENTES_VALIDOS,
    });
  }

  // --- Visao Geral (Telemetria agregada) -----------------------------------
  if (rota === "/admin/api/visao-geral" && metodo === "GET") {
    const ambiente = normalizarAmbiente(url.searchParams.get("ambiente"), "dev");
    const dados = await obterVisaoGeral(env, {
      ambiente,
      periodo: url.searchParams.get("periodo") || "7d",
      de: url.searchParams.get("de") || "",
      ate: url.searchParams.get("ate") || "",
      recurso: url.searchParams.get("recurso") || "",
      provedor: url.searchParams.get("provedor") || "",
      modelo: url.searchParams.get("modelo") || "",
      agora: ts,
    });
    return respostaJsonAdmin(dados);
  }

  // --- Metrica Farol: "Escolheu e assistiu por 10 min" ---------------------
  if (rota === "/admin/api/farol/metricas" && metodo === "GET") {
    const ambiente = normalizarAmbiente(url.searchParams.get("ambiente"), "prod");
    const dados = await obterMetricasFarol(env, {
      ambiente,
      periodo: url.searchParams.get("periodo") || "30d",
      de: url.searchParams.get("de") || "",
      ate: url.searchParams.get("ate") || "",
      versao: url.searchParams.get("versao") || "",
      agora: ts,
    });
    return respostaJsonAdmin(dados);
  }

  // --- TVs e Uso do app (dados do app inteiro, sem ambiente) ----------------
  if (rota === "/admin/api/operacao/alertas" && metodo === "GET") {
    return respostaJsonAdmin(await obterAlertasOperacao(env, { agora: ts }));
  }
  if (rota === "/admin/api/tvs" && metodo === "GET") {
    return respostaJsonAdmin(await obterTvs(env, { periodo: url.searchParams.get("periodo") || "7d", agora: ts }));
  }
  if (rota.startsWith("/admin/api/tvs/codigo/") && metodo === "GET") {
    const res = await consultarCodigo(env, rota.slice("/admin/api/tvs/codigo/".length));
    return res.ok ? respostaJsonAdmin(res.registro) : respostaJsonAdmin({ erro: res.erro }, res.status);
  }
  if (rota === "/admin/api/uso" && metodo === "GET") {
    return respostaJsonAdmin(await obterUso(env, { agora: ts }));
  }

  const mutacao = await mutacaoOperacao(rota, metodo, req, env, ts);
  if (mutacao) {
    const { res, acao, alvo, resumo, status } = mutacao;
    if (!res.ok) return respostaJsonAdmin({ erro: res.erro }, res.status);
    await registrarAuditoria(env, {
      ts, ator: auth.ator, ambiente: "global", acao, alvo: alvo(res), resumo_diff: resumo(res),
    });
    return respostaJsonAdmin({ ...res, ok: 1 }, status);
  }

  // --- Custos, Orcamentos e Tarifas ----------------------------------------
  if (rota === "/admin/api/custos" && metodo === "GET") {
    const ambiente = normalizarAmbiente(url.searchParams.get("ambiente"), "dev");
    const dados = await obterResumoCustos(env, { ambiente, agora: ts });
    return respostaJsonAdmin(dados);
  }

  if (rota === "/admin/api/orcamento" && metodo === "PUT") {
    const lido = await lerJsonLimitado(req);
    if (!lido.ok) return respostaJsonAdmin({ erro: lido.erro }, lido.status);

    const res = await salvarOrcamento(env, lido.corpo, auth.ator, ts);
    if (!res.ok) return respostaJsonAdmin({ erro: res.erro }, res.status);

    await registrarAuditoria(env, {
      ts,
      ator: auth.ator,
      ambiente: res.orcamento.ambiente,
      acao: "atualizar_orcamento",
      alvo: `orcamento:${res.orcamento.ambiente}`,
      resumo_diff: {
        antes: {
          orcamento_mensal_brl: res.anterior.orcamento_mensal_brl,
          orcamento_diario_brl: res.anterior.orcamento_diario_brl,
          alerta_aviso_pct: res.anterior.alerta_aviso_pct,
          alerta_critico_pct: res.anterior.alerta_critico_pct,
        },
        depois: {
          orcamento_mensal_brl: res.orcamento.orcamento_mensal_brl,
          orcamento_diario_brl: res.orcamento.orcamento_diario_brl,
          alerta_aviso_pct: res.orcamento.alerta_aviso_pct,
          alerta_critico_pct: res.orcamento.alerta_critico_pct,
        },
      },
    });
    return respostaJsonAdmin({ ok: 1, orcamento: res.orcamento });
  }

  if (rota === "/admin/api/tarifas" && metodo === "GET") {
    const { itens, indisponivel } = await lerOuIndisponivel(() => listarTarifas(env, { estrito: true }));
    return respostaJsonAdmin({ tarifas: itens, ...indisponivel });
  }

  if (rota === "/admin/api/tarifas" && metodo === "POST") {
    const lido = await lerJsonLimitado(req);
    if (!lido.ok) return respostaJsonAdmin({ erro: lido.erro }, lido.status);

    const res = await criarTarifa(env, lido.corpo, auth.ator, ts);
    if (!res.ok) return respostaJsonAdmin({ erro: res.erro }, res.status);

    await registrarAuditoria(env, {
      ts,
      ator: auth.ator,
      ambiente: "global",
      acao: "criar_tarifa",
      alvo: `${res.tarifa.provedor}/${res.tarifa.modelo}`,
      resumo_diff: {
        provedor: res.tarifa.provedor,
        modelo: res.tarifa.modelo,
        moeda: res.tarifa.moeda,
        unit_type: res.tarifa.unit_type,
        confianca: res.tarifa.confianca,
        tarifa_entrada: res.tarifa.tarifa_entrada,
        tarifa_saida: res.tarifa.tarifa_saida,
        tarifa_unidade: res.tarifa.tarifa_unidade,
        vigencia_inicio: res.tarifa.vigencia_inicio,
        vigencia_fim: res.tarifa.vigencia_fim,
      },
    });
    return respostaJsonAdmin({ ok: 1, tarifa: res.tarifa }, 201);
  }

  // --- Configuracao por Ambiente e Recurso ---------------------------------
  if (rota === "/admin/api/config" && metodo === "GET") {
    const ambiente = normalizarAmbiente(url.searchParams.get("ambiente"), "dev");
    const dados = await obterConfigAmbiente(env, ambiente);
    return respostaJsonAdmin(dados);
  }

  if (
    (rota === "/admin/api/config" || rota.startsWith("/admin/api/config/")) &&
    metodo === "PUT"
  ) {
    const lido = await lerJsonLimitado(req);
    if (!lido.ok) return respostaJsonAdmin({ erro: lido.erro }, lido.status);

    const recursoUrl = rota.startsWith("/admin/api/config/")
      ? rota.slice("/admin/api/config/".length).trim()
      : "";
    const res = await atualizarConfigRecurso(env, recursoUrl || lido.corpo?.recurso, lido.corpo, auth.ator, ts);
    if (!res.ok) {
      return respostaJsonAdmin(
        {
          erro: res.erro,
          ...(res.detalhe ? { detalhe: res.detalhe } : {}),
          ...(res.invariantes_bloqueadas ? { invariantes_bloqueadas: res.invariantes_bloqueadas } : {}),
        },
        res.status
      );
    }

    await registrarAuditoria(env, {
      ts,
      ator: auth.ator,
      ambiente: res.config.ambiente,
      acao: "atualizar_config",
      alvo: `${res.config.ambiente}:${res.config.recurso}`,
      resumo_diff: {
        antes: {
          habilitado: res.anterior.habilitado,
          provedor_primario: res.anterior.provedor_primario,
          modelo_primario: res.anterior.modelo_primario,
          segredo_ref: res.anterior.segredo_ref,
          provedor_fallback: res.anterior.provedor_fallback,
          modelo_fallback: res.anterior.modelo_fallback,
          limite_rpm: res.anterior.limite_rpm,
          limite_tpm: res.anterior.limite_tpm,
          max_tokens: res.anterior.max_tokens,
          timeout_ms: res.anterior.timeout_ms,
        },
        depois: {
          habilitado: res.config.habilitado,
          provedor_primario: res.config.provedor_primario,
          modelo_primario: res.config.modelo_primario,
          segredo_ref: res.config.segredo_ref,
          provedor_fallback: res.config.provedor_fallback,
          modelo_fallback: res.config.modelo_fallback,
          limite_rpm: res.config.limite_rpm,
          limite_tpm: res.config.limite_tpm,
          max_tokens: res.config.max_tokens,
          timeout_ms: res.config.timeout_ms,
        },
      },
    });
    return respostaJsonAdmin({ ok: 1, config: res.config });
  }

  // --- Cofre de Segredos por Referencia (/segredos e alias /chaves) --------
  if ((rota === "/admin/api/segredos" || rota === "/admin/api/chaves") && metodo === "GET") {
    const ambParam = url.searchParams.get("ambiente") || "";
    const ambiente = ambParam ? normalizarAmbiente(ambParam, "") : "";
    const { itens: lista, indisponivel } = await lerOuIndisponivel(
      () => listarSegredos(env, { ambiente, estrito: true })
    );
    return respostaJsonAdmin({
      ...indisponivel,
      ambiente: ambiente || "todos",
      segredos: lista,
      chaves: lista,
    });
  }

  if ((rota === "/admin/api/segredos" || rota === "/admin/api/chaves") && metodo === "POST") {
    const lido = await lerJsonLimitado(req);
    if (!lido.ok) return respostaJsonAdmin({ erro: lido.erro }, lido.status);

    const res = await cadastrarSegredo(env, lido.corpo, auth.ator, ts);
    if (!res.ok) return respostaJsonAdmin({ erro: res.erro }, res.status);

    await registrarAuditoria(env, {
      ts,
      ator: auth.ator,
      ambiente: res.segredo.ambiente,
      acao: "cadastrar_segredo",
      alvo: res.segredo.ref_id,
      resumo_diff: {
        ref_id: res.segredo.ref_id,
        provedor: res.segredo.provedor,
        slot: res.segredo.slot,
        estado: res.segredo.estado,
        identificacao_mascarada: res.segredo.identificacao_mascarada,
        binding_env: res.segredo.binding_env,
        versao: res.segredo.versao,
      },
    });
    return respostaJsonAdmin({ ok: 1, segredo: res.segredo, chave: res.segredo }, res.status);
  }

  // Rotacao: POST /admin/api/segredos/rotacionar OU PUT|POST /admin/api/(chaves|segredos)/:ref/rotacionar
  const refRotChaves = extrairRefCaminho(rota, "/admin/api/chaves/", "/rotacionar");
  const refRotSegredos = extrairRefCaminho(rota, "/admin/api/segredos/", "/rotacionar");
  if (
    (rota === "/admin/api/segredos/rotacionar" && (metodo === "POST" || metodo === "PUT")) ||
    ((refRotChaves || refRotSegredos) && (metodo === "PUT" || metodo === "POST"))
  ) {
    const lido = await lerJsonLimitado(req);
    if (!lido.ok) return respostaJsonAdmin({ erro: lido.erro }, lido.status);

    const refAlvo = refRotChaves || refRotSegredos || lido.corpo?.ref_id || "";
    const res = await rotacionarSegredo(env, refAlvo, lido.corpo, auth.ator, ts);
    if (!res.ok) return respostaJsonAdmin({ erro: res.erro }, res.status);

    await registrarAuditoria(env, {
      ts,
      ator: auth.ator,
      ambiente: res.segredo.ambiente,
      acao: "rotacionar_segredo",
      alvo: res.segredo.ref_id,
      resumo_diff: {
        ref_id: res.segredo.ref_id,
        provedor: res.segredo.provedor,
        slot: res.segredo.slot,
        versao_anterior: res.versao_anterior,
        versao: res.segredo.versao,
        estado: res.segredo.estado,
        identificacao_mascarada: res.segredo.identificacao_mascarada,
        rotacionado_em: res.segredo.rotacionado_em,
      },
    });
    return respostaJsonAdmin({ ok: 1, segredo: res.segredo, chave: res.segredo });
  }

  // Alteracao de estado: POST /admin/api/segredos/estado OU PUT /admin/api/(chaves|segredos)/:ref/estado
  const refEstChaves = extrairRefCaminho(rota, "/admin/api/chaves/", "/estado");
  const refEstSegredos = extrairRefCaminho(rota, "/admin/api/segredos/", "/estado");
  if (
    (rota === "/admin/api/segredos/estado" && (metodo === "POST" || metodo === "PUT")) ||
    ((refEstChaves || refEstSegredos) && (metodo === "PUT" || metodo === "POST"))
  ) {
    const lido = await lerJsonLimitado(req);
    if (!lido.ok) return respostaJsonAdmin({ erro: lido.erro }, lido.status);

    const refAlvo = refEstChaves || refEstSegredos || lido.corpo?.ref_id || "";
    const res = await alterarEstadoSegredo(env, refAlvo, lido.corpo?.estado, auth.ator, ts);
    if (!res.ok) return respostaJsonAdmin({ erro: res.erro }, res.status);

    await registrarAuditoria(env, {
      ts,
      ator: auth.ator,
      ambiente: res.segredo.ambiente,
      acao: "alterar_estado_segredo",
      alvo: res.segredo.ref_id,
      resumo_diff: {
        ref_id: res.segredo.ref_id,
        antes: { estado: res.estado_anterior },
        depois: { estado: res.segredo.estado },
      },
    });
    return respostaJsonAdmin({ ok: 1, segredo: res.segredo, chave: res.segredo });
  }

  // Revogacao: DELETE /admin/api/(chaves|segredos)/:ref
  if (metodo === "DELETE" && (rota.startsWith("/admin/api/chaves/") || rota.startsWith("/admin/api/segredos/"))) {
    const prefixo = rota.startsWith("/admin/api/chaves/") ? "/admin/api/chaves/" : "/admin/api/segredos/";
    const refAlvo = extrairRefCaminho(rota, prefixo);
    const res = await revogarSegredo(env, refAlvo, auth.ator, ts);
    if (!res.ok) return respostaJsonAdmin({ erro: res.erro }, res.status);

    await registrarAuditoria(env, {
      ts,
      ator: auth.ator,
      ambiente: res.segredo.ambiente,
      acao: "revogar_segredo",
      alvo: res.segredo.ref_id,
      resumo_diff: {
        ref_id: res.segredo.ref_id,
        antes: { estado: res.estado_anterior },
        depois: { estado: res.segredo.estado },
      },
    });
    return respostaJsonAdmin({ ok: 1, segredo: res.segredo, chave: res.segredo });
  }

  // --- Auditoria -----------------------------------------------------------
  if (rota === "/admin/api/auditoria" && metodo === "GET") {
    const { itens, indisponivel } = await lerOuIndisponivel(() => listarAuditoria(env, {
      estrito: true,
      ambiente: url.searchParams.get("ambiente") || "",
      acao: url.searchParams.get("acao") || "",
      limite: url.searchParams.get("limite") || 100,
    }));
    return respostaJsonAdmin({ itens, ...indisponivel });
  }

  return respostaJsonAdmin({ erro: "rota_admin_desconhecida" }, 404);
}
