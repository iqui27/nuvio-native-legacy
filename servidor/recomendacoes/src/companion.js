// Nuvio Companion (Onda 3 + Onda 5): pareamento TV <-> celular, emissao de bilhetes
// HMAC para o Durable Object (`nuvio-juntos`), Web Push (`RFC 8291` + `RFC 8292`)
// e rotas moveis autenticadas via dispositivo pareado (resenha, Letterboxd, diario).
// Tabelas: migracoes 024, 029 e 030 do Companion, 011 do Diario e 025/026.
import * as bilheteJuntos from "../../juntos/src/bilhete.js";
import {
  cofreLigado,
  DIARIO_CORPO_MAX_LB,
  exportarLetterboxdCsv,
  gravarLinkDiario,
  importarLetterboxd,
  marcarCoracaoDiario,
  tabelaDiarioAusente,
  totalTitulosDiario,
} from "./diario.js";
import { linkReviewOk } from "./letterboxd.js";
import {
  obterResenhaPessoa,
  principalLegadoCompanion,
  salvarResenha,
  validarResenhaCorpo,
} from "./resenha.js";
import { b64url, deB64url, endpointPushValido, enviarWebPush, parseVapidPublica } from "./webpush.js";

const ID_HEX_32 = /^[0-9a-f]{32}$/;
const CODIGO_TTL_S = 300;
const BILHETE_TTL_S = 300;
const REVOGADO_RETENCAO_S = 30 * 86400;
const DISPOSITIVOS_MAX = 20;
// ttl: por quanto tempo o servico de push guarda o aviso se o celular estiver sem rede.
// url: tela que o toque abre no Companion.
const PUSH_POR_MOTIVO = {
  chamar_busca: { ttl: 120, urgency: "high", url: "/c" },
  chamar_texto: { ttl: 300, urgency: "high", url: "/c#texto" },   // um campo aberto na TV; o nome do campo nao vai no aviso
  chamar_central: { ttl: 120, urgency: "high", url: "/c" },
  chamar_editor: { ttl: 300, urgency: "high", url: "/c#editor" },
  chamar_grupo: { ttl: 300, urgency: "high", url: "/c#votacao" },
  convite_sala: { ttl: 600, urgency: "high", url: "/c#sala" },
  convite_trava: { ttl: 3600, urgency: "normal", url: "/c" },
  chamar_resenha: { ttl: 43200, urgency: "normal", url: "/c#resenha" },
  chamar_diario: { ttl: 43200, urgency: "normal", url: "/c#diario" },
};
// O que a pessoa liga e desliga no celular. Resenha nasce desligada.
const TIPOS_AVISO = { texto: 1, convites: 1, votacao: 1, resenha: 0 };
const TIPO_POR_MOTIVO = {
  chamar_busca: "texto", chamar_texto: "texto", chamar_central: "texto", chamar_editor: "texto",
  convite_sala: "convites", convite_trava: "convites",
  chamar_grupo: "votacao",
  chamar_resenha: "resenha", chamar_diario: "resenha",
};
const enc = new TextEncoder();

const contaDe = (id) => String(id || "").replace(/^(nuvio:[^:]+):\d{1,2}$/, "$1");

const hex = (n) => [...crypto.getRandomValues(new Uint8Array(n))]
  .map((b) => b.toString(16).padStart(2, "0")).join("");

async function sha256Hex(texto) {
  const buf = await crypto.subtle.digest("SHA-256", enc.encode(texto));
  return [...new Uint8Array(buf)].map((b) => b.toString(16).padStart(2, "0")).join("");
}

function tempoConstanteIgual(a, b) {
  if (typeof a !== "string" || typeof b !== "string" || a.length !== b.length) return false;
  let diff = 0;
  for (let i = 0; i < a.length; i++) diff |= a.charCodeAt(i) ^ b.charCodeAt(i);
  return diff === 0;
}

function limparTextoSimples(s, max) {
  return String(s == null ? "" : s).replace(/[\x00-\x1f\x7f]/g, " ").replace(/\s+/g, " ").trim().slice(0, max);
}

// 6 digitos uniformes por rejeicao (sem vies de modulo).
function codigo6() {
  for (;;) {
    const [v] = crypto.getRandomValues(new Uint32Array(1));
    if (v < 4294000000) return String(v % 1000000).padStart(6, "0");
  }
}

function normalizarCodigo(raw) {
  if (typeof raw === "number" && Number.isInteger(raw) && raw >= 0 && raw <= 999999) {
    return String(raw).padStart(6, "0");
  }
  if (typeof raw !== "string") return "";
  const limpo = raw.replace(/[\s-]/g, "");
  return /^\d{6}$/.test(limpo) ? limpo : "";
}

function noStore(resp) {
  resp.headers.set("cache-control", "no-store");
  return resp;
}

function tabelaAusente(err) {
  return /no such table:\s*(companion_|resenha|diario)|no such column:\s*(?:[ct]\.)?(?:par_req_id|cel_id|perfil_principal)|companion_(?:tv|codigo) has no column named (?:par_req_id|cel_id|perfil_principal)/i
    .test(String(err?.message || err?.cause?.message || err || ""));
}

async function assinarBilhete(segredo, carga) {
  const comNonce = { ...carga, n: bilheteJuntos.nonce() };
  if (typeof bilheteJuntos.assinarCompanion === "function") {
    return bilheteJuntos.assinarCompanion(segredo, comNonce);
  }
  return bilheteJuntos.assinar(segredo, comNonce);
}

function vapidPublicaDe(env) {
  if (!env?.VAPID_PUBLICA) return "";
  try { return parseVapidPublica(env.VAPID_PUBLICA).b64u; } catch { return ""; }
}

function vapidConfigurada(env) {
  if (!env?.VAPID_PUBLICA || !env?.VAPID_PRIVADA || !env?.VAPID_CONTATO) return false;
  if (!/^(mailto:[^\s]+@[^\s]+|https:\/\/[^\s]+)$/i.test(String(env.VAPID_CONTATO).trim())) return false;
  try {
    parseVapidPublica(env.VAPID_PUBLICA);
    return true;
  } catch {
    return false;
  }
}

export function juntosEnderecos(env) {
  const base = String(env?.JUNTOS_URL || "").trim().replace(/\/+$/, "");
  if (!base) return null;
  return {
    ws: base.replace(/^http/, "ws") + "/tv/ws",
    web: base + "/c",
  };
}

async function lerCorpo(req, h, max) {
  const cru = await h.corpoLimitado(req, max);
  if (cru == null) return { falha: noStore(h.erro("corpo grande", 413)) };
  try {
    const corpo = JSON.parse(cru || "{}");
    if (!corpo || typeof corpo !== "object" || Array.isArray(corpo)) {
      return { falha: noStore(h.erro("json invalido", 400)) };
    }
    return { corpo };
  } catch {
    return { falha: noStore(h.erro("json invalido", 400)) };
  }
}

// Apenas linhas efetivamente revogadas pelo D1 podem fechar o socket do
// celular no Durable Object. O bilhete interno nao serve para abrir um WS.
const RETORNO_VINCULO = " RETURNING tv_id, cel_id, conta, revogado";

async function avisarRevogacao(env, t, linha) {
  try {
    const prova = await bilheteJuntos.assinar(env.SALA_SEGREDO, {
      tipo: "revogar_companion", tvId: linha.tv_id, celId: linha.cel_id, conta: linha.conta,
      exp: t + 30, n: bilheteJuntos.nonce(),
    });
    const r = await env.JUNTOS.fetch(new Request("https://juntos.local/interno/companion/revogar", {
      method: "POST", headers: { authorization: "Bearer " + prova }, redirect: "manual",
      signal: AbortSignal.timeout(2500),
    }));
    if (!r.ok) console.warn("[companion] revogacao WS indisponivel, status=" + r.status);
  } catch {
    // A revogacao HTTP ja foi confirmada. Nunca enviar a prova pela internet
    // nem registrar dados da requisicao se a ligacao entre Workers cair.
    console.warn("[companion] revogacao WS indisponivel");
  }
}

async function loteComRevogacao(env, t, comandos) {
  const lote = await env.DB.batch(comandos);
  if (env.JUNTOS?.fetch) {
    const revogados = lote.flatMap((r) => r.results || []).filter((d) => d.revogado === 1 && d.cel_id);
    await Promise.all(revogados.map((d) => avisarRevogacao(env, t, d)));
  }
  return lote;
}

// O codigo reservado e a autoridade ate a decisao. Sem reserva (inclusive nos
// pendentes da versao antiga), vencido ou em outro perfil, o pedido acabou.
// Executar no mesmo batch que altera o QR ou a TV.
function revogarPendenciasInvalidas(env, t, tvId) {
  const s = env.DB.prepare(
    "UPDATE companion_dispositivo AS d SET revogado = 1, estado = 'revogado', visto_em = ? " +
    "WHERE d.revogado = 0 AND d.estado = 'pendente' " + (tvId ? "AND d.tv_id = ? " : "") +
    "AND NOT EXISTS (SELECT 1 FROM companion_codigo c JOIN companion_tv tv ON tv.tv_id = c.tv_id " +
    "WHERE c.tv_id = d.tv_id AND c.cel_id = d.cel_id AND c.conta = d.conta AND tv.conta = c.conta " +
    "AND c.expira > ? AND tv.inf = 0 AND c.perfil_dono = CAST(tv.perfil_ativo AS TEXT))" +
    (tvId ? RETORNO_VINCULO : "")
  );
  return tvId ? s.bind(t, tvId, t) : s.bind(t, t);
}

function apagarReserva(env, tvId, celId) {
  return env.DB.prepare("DELETE FROM companion_codigo WHERE tv_id = ? AND cel_id = ?").bind(tvId, celId);
}

function prazoPedido(row) {
  return { expira: row.expira, ...(row.par_req_id ? { parReqId: row.par_req_id } : {}) };
}

async function listarDispositivos(env, tvId, conta) {
  const r = await env.DB.prepare(
    "SELECT d.cel_id, d.nome, d.escopo, d.perfil_dono, d.estado, d.criado, d.visto_em, " +
    "CASE WHEN p.cel_id IS NOT NULL THEN 1 ELSE 0 END AS push_ativo " +
    "FROM companion_dispositivo d " +
    "LEFT JOIN companion_push p ON p.tv_id = d.tv_id AND p.cel_id = d.cel_id " +
    "WHERE d.tv_id = ? AND d.conta = ? AND d.revogado = 0 " +
    "ORDER BY d.visto_em DESC, d.criado DESC"
  ).bind(tvId, conta).all();
  return (r.results || []).map((x) => ({
    celId: x.cel_id,
    nome: x.nome,
    escopo: x.escopo,
    perfilDono: Number(x.perfil_dono) || 0,
    estado: x.estado,
    criado: x.criado,
    vistoEm: x.visto_em,
    pushAtivo: x.push_ativo ? 1 : 0,
  }));
}

export async function autenticarCelular(env, corpo) {
  const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
  const celId = typeof corpo?.celId === "string" ? corpo.celId : "";
  const celSegredo = typeof corpo?.celSegredo === "string" ? corpo.celSegredo : "";
  if (!ID_HEX_32.test(tvId) || !ID_HEX_32.test(celId) || !celSegredo || celSegredo.length > 256) return null;
  const dev = await env.DB.prepare(
    "SELECT d.tv_id, d.cel_id, d.conta, d.nome, d.escopo, d.perfil_dono, d.segredo_hash, d.estado, d.revogado, " +
    "COALESCE(t.nome_tv, '') AS nome_tv, t.perfil_principal, COALESCE(t.perfil_ativo, 0) AS perfil_ativo, COALESCE(t.inf, 0) AS tv_inf " +
    "FROM companion_dispositivo d " +
    "LEFT JOIN companion_tv t ON t.tv_id = d.tv_id " +
    "WHERE d.tv_id = ? AND d.cel_id = ?"
  ).bind(tvId, celId).first();
  if (!dev || dev.revogado !== 0) return null;
  const h = await sha256Hex(celSegredo);
  if (!tempoConstanteIgual(dev.segredo_hash, h)) return null;
  return dev;
}

export function resolverPessoaCompanion(dev, corpo) {
  const conta = String(dev?.conta || "");
  if (!conta.startsWith("nuvio:")) return conta;
  const perfilDono = Number(dev?.perfil_dono) || 0;
  if (dev?.escopo === "casa") {
    const reqPerfil = corpo?.perfil !== undefined ? corpo.perfil : corpo?.perfilAtivo;
    if (Number.isInteger(reqPerfil) && reqPerfil >= 1 && reqPerfil <= 32) {
      return `${conta}:${reqPerfil}`;
    }
    const ativoTv = Number(dev?.perfil_ativo) || 0;
    if (Number.isInteger(ativoTv) && ativoTv >= 1 && ativoTv <= 32) {
      return `${conta}:${ativoTv}`;
    }
  }
  return `${conta}:${perfilDono || 1}`;
}

async function exigirCelularAtivo(env, req, corpo, h, limitar, t) {
  const ip = req.headers.get("cf-connecting-ip") || "0.0.0.0";
  if (!(await limitar(env, `comp-cel:${ip}`, 120, 600, t))) {
    return { falha: noStore(h.erro("limite", 429)) };
  }
  const dev = await autenticarCelular(env, corpo);
  if (!dev || dev.estado !== "ativo") {
    return { falha: noStore(h.erro("nao autorizado", 403)) };
  }
  const visita = await env.DB.prepare(
    "UPDATE companion_dispositivo SET visto_em = ? WHERE tv_id = ? AND cel_id = ? " +
    "AND estado = 'ativo' AND revogado = 0 AND perfil_dono = ? AND escopo = ?"
  ).bind(t, dev.tv_id, dev.cel_id, dev.perfil_dono, dev.escopo).run();
  if (!visita.meta?.changes) return { falha: noStore(h.erro("nao autorizado", 403)) };
  return { dev };
}

async function exigirDiario(env, req, corpo, h, limitar, t, { comResenha = false } = {}) {
  const { dev, falha } = await exigirCelularAtivo(env, req, corpo, h, limitar, t);
  if (falha) return { falha };
  if (corpo.diarioDono !== undefined && ![0, 1, false, true].includes(corpo.diarioDono)) {
    return { falha: noStore(h.erro("diarioDono invalido", 400)) };
  }
  // O WebSocket pode saber da troca de perfil antes da proxima sessao HTTP.
  // O cliente pede o dono sem precisar enviar (nem escolher) o perfil infantil.
  let pessoa;
  if (corpo.diarioDono === 1 || corpo.diarioDono === true) {
    const dono = Number(dev.perfil_dono);
    if (!Number.isInteger(dono) || dono < 1 || dono > 32 ||
        (dev.tv_inf && (dono === dev.perfil_ativo || !dev.conta.startsWith("nuvio:")))) {
      return { falha: noStore(h.erro("diario sem dono adulto", 403)) };
    }
    pessoa = dev.conta.startsWith("nuvio:") ? dev.conta + ":" + dono : dev.conta;
  } else {
    const perfil = corpo.perfil !== undefined ? corpo.perfil : corpo.perfilAtivo;
    const tvAtualizaPerfil = dev.perfil_principal != null;
    const clienteAtual = corpo.diarioDono !== undefined;
    if ((clienteAtual || (tvAtualizaPerfil && perfil !== undefined)) &&
        (!Number.isInteger(perfil) || perfil < 1 || perfil > 32)) {
      return { falha: noStore(h.erro("perfil invalido", 400)) };
    }
    // A 2.1 renova /tv/sessao ao trocar o perfil. Bloquear a operacao antes
    // da leitura/escrita e repetir somente no mesmo contexto. Em especial, sair
    // do infantil nunca deve transferir a avaliacao para o dono do celular.
    if (dev.tv_inf || (tvAtualizaPerfil && (!dev.perfil_ativo ||
        (perfil !== undefined && perfil !== dev.perfil_ativo)))) {
      return { falha: noStore(h.json({
        erro: "perfil_em_transicao", codigo: "perfil_em_transicao", retryAfterMs: 500,
      }, 409)) };
    }
    // TVs anteriores nao atualizam o D1 a cada troca de adulto. Nelas,
    // manter o perfil do snapshot para a casa e o escopo legado do aparelho.
    if (dev.escopo === "perfil" && (tvAtualizaPerfil || clienteAtual) &&
        Number(dev.perfil_dono) !== (perfil ?? dev.perfil_ativo)) {
      return { falha: noStore(h.erro("perfil sem permissao", 403)) };
    }
    pessoa = resolverPessoaCompanion(dev, tvAtualizaPerfil ? {} : corpo);
  }
  // O cofre do principal usa a identidade da conta sem sufixo (diarionuvem.c).
  // Nao assumir indice 1: uma TV antiga pode desconhecer o principal.
  const comPerfil = pessoa;
  if (dev.perfil_principal && pessoa === dev.conta + ":" + dev.perfil_principal) pessoa = dev.conta;
  // Sala e Grupo tambem registram perfis infantis. Uma TV desatualizada ou um
  // perfil explicito no corpo nao devem abrir um Diario ja marcado infantil.
  try {
    const infantil = await env.DB.prepare("SELECT 1 FROM sala_infantil WHERE pessoa IN (?, ?) LIMIT 1")
      .bind(pessoa, comPerfil).first();
    if (infantil) return { falha: noStore(h.erro("diario sem dono adulto", 403)) };
  } catch (err) {
    // Instalacoes sem a 010 continuam usando a protecao por TV e pelo dono.
    if (!/no such table:\s*sala_infantil/i.test(String(err?.message || err?.cause?.message || err))) throw err;
  }
  let pessoaResenha = pessoa, legado = null;
  // Uma segunda TV ainda na versao antiga pode ter o mesmo principal.
  // Compartilhar apenas a chave da resenha privada; o cofre, os links e o
  // consentimento seguem a identidade original de cada pedido.
  if (comResenha && (pessoa === dev.conta || !dev.perfil_principal)) {
    const solicitado = corpo.perfil ?? corpo.perfilAtivo;
    const perfilConhecido = Number(dev.perfil_dono) > 0 || (dev.escopo === "casa" &&
      (dev.perfil_ativo > 0 || (Number.isInteger(solicitado) && solicitado > 0 && solicitado <= 32)));
    if (perfilConhecido && comPerfil === await principalLegadoCompanion(env, dev.conta)) {
      pessoaResenha = dev.conta;
      legado = comPerfil;
    }
  }
  return { pessoa, pessoaResenha, legado };
}

// Somente titulos completos aceitos pela rota de resenhas. Uma serie ocupa
// uma vaga mesmo que os ultimos 40 registros sejam episodios dela.
async function titulosRecentesDiario(env, pessoa) {
  const r = await env.DB.prepare(
    "WITH bases AS (" +
    "SELECT chave, titulo, quando, CASE WHEN instr(chave, '_s') > 0 " +
    "THEN substr(chave, 1, instr(chave, '_s') - 1) ELSE chave END AS imdb " +
    "FROM diario WHERE pessoa = ? AND (flags & 256) = 0 AND chave GLOB 'tt[0-9]*'), " +
    "recentes AS (SELECT *, row_number() OVER (PARTITION BY imdb ORDER BY quando DESC, chave) AS pos " +
    "FROM bases WHERE length(imdb) <= 12 AND substr(imdb, 3) NOT GLOB '*[^0-9]*') " +
    "SELECT imdb, chave, titulo FROM recentes WHERE pos = 1 ORDER BY quando DESC, imdb LIMIT 40"
  ).bind(pessoa).all();
  return (r.results || []).filter(({ chave }) => /^tt\d{1,10}(_s\d+e\d+)?$/.test(chave))
    .map(({ imdb, chave, titulo }) => ({
      imdb, titulo: limparTextoSimples(titulo, 160) || imdb, midia: chave === imdb ? "movie" : "series",
    }));
}

function textoNotificacao(motivo, nomeTv, perfilNome, titulo) {
  const tv = nomeTv || "Nuvio TV";
  const perfil = limparTextoSimples(perfilNome, 32);
  const tit = limparTextoSimples(titulo, 64);
  const cab = perfil ? `${tv} (${perfil})` : tv;
  switch (motivo) {
    case "chamar_busca":
      return { title: cab, body: "Toque para digitar a busca na TV" };
    case "chamar_texto":
      return { title: cab, body: "A TV pede um texto. Toque para digitar." };
    case "chamar_grupo":
      return { title: cab, body: "Entre na votação da noite usando o código da TV no mesmo Wi-Fi." };
    case "chamar_editor":
      return { title: cab, body: "Editar os canais pelo celular, no mesmo Wi-Fi" };
    case "chamar_central":
      return { title: cab, body: "Abrir controle do Nuvio na TV" };
    case "convite_sala":
      return { title: cab, body: tit ? `Convite para assistir junto: ${tit}` : "Convite para assistir junto na TV" };
    case "convite_trava":
      return { title: cab, body: tit ? `Pedido na Trava de Série: ${tit}` : "Pedido pendente na Trava de Série" };
    case "chamar_resenha":
      return { title: cab, body: tit ? `Escreva sua resenha: ${tit}` : "Escreva sua resenha pelo celular" };
    case "chamar_diario":
      return { title: cab, body: "Seu Diário está pronto para sincronizar" };
    default:
      return null;
  }
}

function tiposDe(linha) {
  let salvo = {};
  try { salvo = JSON.parse(linha?.tipos || "{}") || {}; } catch {}
  return Object.fromEntries(Object.entries(TIPOS_AVISO).map(([k, padrao]) => [k, k in salvo ? (salvo[k] ? 1 : 0) : padrao]));
}

function prefsDe(linha) {
  const ini = linha?.silencio_ini, fim = linha?.silencio_fim;
  return { tipos: tiposDe(linha), silencio: Number.isInteger(ini) && Number.isInteger(fim) ? { ini, fim } : null };
}

function minutoLocal(t, fuso) {
  const [h, m] = new Intl.DateTimeFormat("en-GB", {
    timeZone: fuso, hour: "2-digit", minute: "2-digit", hourCycle: "h23",
  }).format(new Date(t * 1000)).split(":").map(Number);
  return h * 60 + m;
}

function fusoValido(f) {
  if (typeof f !== "string" || !f || f.length > 64) return "";
  try { minutoLocal(0, f); return f; } catch { return ""; }
}

// O filtro fica aqui, e nao no celular: um push recebido precisa virar aviso, senao o
// iPhone cancela a assinatura.
export function querAviso(linha, motivo, t) {
  const tipo = TIPO_POR_MOTIVO[motivo];
  const { tipos, silencio } = prefsDe(linha);
  if (tipo && !tipos[tipo]) return false;
  if (tipo === "resenha" && t - (Number(linha.resenha_em) || 0) < 86400) return false;
  if (!silencio) return true;
  const { ini, fim } = silencio;
  const agora = minutoLocal(t, fusoValido(linha.fuso) || "UTC");
  return !(ini <= fim ? agora >= ini && agora < fim : agora >= ini || agora < fim);
}

// Falha passageira do servico de push: tenta mais uma vez.
async function enviarComRepeticao(sub, payload, env, t, opcoes) {
  const r = await enviarWebPush(sub, payload, env, t, opcoes);
  return r.erro === "rede" || r.status === 429 || r.status >= 500
    ? enviarWebPush(sub, payload, env, t, opcoes) : r;
}

// --- Rotas publicas / do celular (antes do Bearer da TV) ----------------------

const ROTAS_PUBLICAS = new Set([
  "/v1/companion/parear/resgatar",
  "/v1/companion/celular/sessao",
  "/v1/companion/celular/desconectar",
  "/v1/companion/celular/tvs",
  "/v1/companion/celular/tvs/vincular",
  "/v1/companion/push/assinar",
  "/v1/companion/push/preferencias",
  "/v1/companion/push/cancelar",
  "/v1/companion/push/teste",
  "/v1/companion/celular/resenha",
  "/v1/companion/celular/resenha/obter",
  "/v1/companion/celular/letterboxd/importar",
  "/v1/companion/celular/letterboxd/exportar",
  "/v1/companion/celular/letterboxd/link",
  "/v1/companion/celular/diario/resumo",
]);

// O inventario de TVs e da conta inteira: so o aparelho com escopo 'casa' o ve.
// O de escopo 'perfil' (convidado) segue pareando pelo codigo mostrado na TV.
const veTvsDaConta = (conta, escopo) => escopo === "casa" && String(conta || "").startsWith("nuvio:");

// A sessao Nuvio comprova a conta sem eleger um perfil social. O login nao
// substitui a autorizacao da TV nem fornece bilhetes para aparelhos existentes.
export async function rotaCompanionConta(rota, req, env, quem, h, limitar) {
  if (rota !== "/v1/companion/conta/tvs" && rota !== "/v1/companion/conta/tvs/vincular" &&
      rota !== "/v1/companion/conta/tvs/remover")
    return noStore(h.erro("rota desconhecida", 404));
  const conta = contaDe(quem?.id);
  if (!/^nuvio:[^:]+$/.test(conta)) return noStore(h.erro("nao autenticado", 401));
  if (req.method !== "POST") return noStore(h.erro("metodo nao suportado", 405));
  const end = juntosEnderecos(env);
  if (!env?.SALA_SEGREDO || !end) return noStore(h.erro("companion indisponivel", 503));
  const { corpo, falha } = await lerCorpo(req, h, 1024);
  if (falha) return falha;
  const ip = req.headers.get("cf-connecting-ip") || "0.0.0.0";
  try {
    if (rota.endsWith("/remover")) {
      const t = h.agora();
      if (!(await limitar(env, "comp-remover-ip:" + ip, 60, 600, t)) ||
          !(await limitar(env, "comp-remover:" + conta, 30, 600, t))) return noStore(h.erro("limite", 429));
      const { tvId, atualizado } = corpo;
      if (typeof tvId !== "string" || !ID_HEX_32.test(tvId) || !Number.isSafeInteger(atualizado) || atualizado < 1)
        return noStore(h.erro("tv invalida", 400));
      // Remocao da lista da conta, sem revogar controles em uso. Uma TV que
      // mudou desde a confirmacao exige nova leitura. Conta vem so do login.
      const r = await env.DB.prepare(
        "UPDATE companion_tv SET removida_em = ? WHERE conta = ? AND tv_id = ? AND atualizado = ? AND removida_em = 0"
      ).bind(t, conta, tvId, atualizado).run();
      if (!r.meta?.changes) return noStore(h.erro("atualize a lista de TVs", 409));
      return noStore(h.json({ ok: 1 }));
    }
    return await tvsDaConta(env, h, limitar, ip, corpo, end, rota.endsWith("/vincular"), conta);
  } catch (err) {
    if (tabelaAusente(err)) return noStore(h.erro("companion indisponivel", 503));
    throw err;
  }
}

// Mesmas cotas e mesma reserva atomica para a conta autenticada e para um
// celular ja pareado com escopo casa. Nunca le a conta nem o escopo do corpo.
async function tvsDaConta(env, h, limitar, ip, corpo, end, vincular, conta = "") {
  const t = h.agora();
  const cota = vincular ? "comp-tvs-vinc" : "comp-tvs";
  if (!(await limitar(env, cota + ":" + ip, vincular ? 15 : 60, 600, t))) return noStore(h.erro("limite", 429));
  let dev;
  if (!conta) {
    dev = await autenticarCelular(env, corpo);
    if (!dev || dev.estado !== "ativo" || dev.tv_inf || !veTvsDaConta(dev.conta, dev.escopo))
      return noStore(h.erro("nao autorizado", 403));
    conta = dev.conta;
  }
  const origem = dev ? "cel:" + dev.cel_id : "conta:" + conta;
  if (!vincular) {
    if (!(await limitar(env, `comp-tvs-${origem}`, 60, 600, t))) return noStore(h.erro("limite", 429));
    const r = await env.DB.prepare(
      "SELECT tv.tv_id, tv.nome_tv, tv.perfil_nome, tv.perfil_ativo, tv.inf, tv.atualizado, " +
      "EXISTS (SELECT 1 FROM companion_codigo c WHERE c.tv_id = tv.tv_id AND c.conta = tv.conta " +
      "AND c.cel_id IS NULL AND c.expira > ? AND c.perfil_dono = CAST(tv.perfil_ativo AS TEXT)) AS pareamento_aberto " +
      "FROM companion_tv tv WHERE tv.conta = ? AND tv.removida_em = 0 ORDER BY tv.atualizado DESC, tv.tv_id"
    ).bind(t, conta).all();
    const tvs = (r.results || []).map((x) => {
      const perfilAtivo = Number(x.perfil_ativo) || 0;
      return {
        tvId: x.tv_id,
        nomeTv: x.nome_tv || "",
        perfilNome: x.perfil_nome || "",
        inf: x.inf ? 1 : 0,
        atualizado: Number(x.atualizado) || 0,
        podeVincular: !x.inf && perfilAtivo >= 1 && perfilAtivo <= 32 ? 1 : 0,
        pareamentoAberto: x.pareamento_aberto ? 1 : 0,
      };
    });
    return noStore(h.json({ ok: 1, tvs }));
  }

  // O codigo da TV de destino continua obrigatorio. So a propria TV pode
  // aprovar o pedido e a escolha de perfil/escopo vem do codigo dela.
  const alvoTvId = typeof corpo?.alvoTvId === "string" ? corpo.alvoTvId : "";
  const codigo = normalizarCodigo(corpo?.codigo);
  if (!ID_HEX_32.test(alvoTvId)) return noStore(h.erro("tvId invalido", 400));
  if (!codigo) return noStore(h.erro("codigo invalido", 400));
  if (!(await limitar(env, `comp-tvs-vinc-${origem}`, 10, 600, t)) ||
      !(await limitar(env, `comp-tvs-vinc-alvo:${alvoTvId}`, 10, 600, t))) {
    return noStore(h.erro("limite", 429));
  }
  const alvo = await env.DB.prepare(
    "SELECT tv_id, conta, nome_tv, perfil_ativo, inf FROM companion_tv WHERE tv_id = ? AND conta = ? AND removida_em = 0"
  ).bind(alvoTvId, conta).first();
  if (!alvo) return noStore(h.erro("tv desconhecida", 404));
  if (alvo.inf || !(Number(alvo.perfil_ativo) >= 1 && Number(alvo.perfil_ativo) <= 32)) {
    return noStore(h.erro("tv indisponivel", 409));
  }
  const nomeCel = limparTextoSimples(corpo?.nomeCel, 48) || dev?.nome || "Celular";
  const celId = hex(16);
  const celSegredo = b64url(crypto.getRandomValues(new Uint8Array(32)));
  const segredoHash = await sha256Hex(celSegredo);
  const [, consulta, insercao] = await env.DB.batch([
    env.DB.prepare(
      "UPDATE companion_codigo SET cel_id = ? WHERE codigo = ? AND tv_id = ? AND conta = ? " +
      "AND cel_id IS NULL AND expira > ? " +
      "AND EXISTS (SELECT 1 FROM companion_tv tv WHERE tv.tv_id = companion_codigo.tv_id AND tv.removida_em = 0 " +
      "AND tv.conta = companion_codigo.conta AND tv.inf = 0 " +
      "AND CAST(tv.perfil_ativo AS TEXT) = companion_codigo.perfil_dono)"
    ).bind(celId, codigo, alvoTvId, conta, t),
    env.DB.prepare(
      "SELECT tv_id, conta, nome_tv, perfil_dono, escopo, expira, par_req_id " +
      "FROM companion_codigo WHERE codigo = ? AND cel_id = ?"
    ).bind(codigo, celId),
    env.DB.prepare(
      "INSERT INTO companion_dispositivo " +
      "(tv_id, cel_id, conta, nome, escopo, perfil_dono, segredo_hash, estado, criado, visto_em, revogado) " +
      "SELECT tv_id, cel_id, conta, ?, escopo, perfil_dono, ?, 'pendente', ?, ?, 0 " +
      "FROM companion_codigo c WHERE c.codigo = ? AND c.cel_id = ? " +
      "AND (SELECT COUNT(*) FROM companion_dispositivo d WHERE d.tv_id = c.tv_id AND d.revogado = 0) < ?"
    ).bind(nomeCel, segredoHash, t, t, codigo, celId, DISPOSITIVOS_MAX),
    env.DB.prepare(
      "DELETE FROM companion_codigo WHERE codigo = ? AND cel_id = ? " +
      "AND NOT EXISTS (SELECT 1 FROM companion_dispositivo d WHERE d.tv_id = companion_codigo.tv_id AND d.cel_id = ?)"
    ).bind(codigo, celId, celId),
  ]);
  const row = consulta.results?.[0];
  if (!row || row.tv_id !== alvoTvId) return noStore(h.erro("codigo desconhecido", 404));
  if (!insercao.meta?.changes) return noStore(h.erro("limite de dispositivos", 429));
  const perfilDono = Number(row.perfil_dono) || 0;
  const bilhete = await assinarBilhete(env.SALA_SEGREDO, {
    tipo: "cel",
    tvId: row.tv_id,
    celId,
    conta: row.conta,
    escopo: row.escopo,
    perfilDono,
    nome: nomeCel,
    pendente: 1,
    ...prazoPedido(row),
    exp: row.expira,
  });
  return noStore(h.json({
    ok: 1,
    tvId: row.tv_id,
    celId,
    celSegredo,
    nomeTv: row.nome_tv,
    estado: "pendente",
    ...prazoPedido(row),
    escopo: row.escopo,
    perfilDono,
    ws: end.ws,
    bilhete,
    vapidPublica: vapidPublicaDe(env),
    ...(veTvsDaConta(row.conta, row.escopo) ? { recursos: ["tvs_conta_v1"] } : {}),
  }));
}

export async function rotaCompanionPublica(rota, req, env, h, limitar) {
  if (!ROTAS_PUBLICAS.has(rota)) return null;
  if (req.method !== "POST") return noStore(h.erro("metodo nao suportado", 405));

  const end = juntosEnderecos(env);
  if (!env?.SALA_SEGREDO || !end) return noStore(h.erro("companion indisponivel", 503));

  const limiteBytes =
    rota === "/v1/companion/celular/letterboxd/importar" ? (h.maxLb || DIARIO_CORPO_MAX_LB)
    : rota === "/v1/companion/push/assinar" || rota.startsWith("/v1/companion/celular/resenha")
      || rota.startsWith("/v1/companion/celular/letterboxd/") || rota === "/v1/companion/celular/diario/resumo"
      ? 4096
      : 1024;
  const { corpo, falha } = await lerCorpo(req, h, limiteBytes);
  if (falha) return falha;

  const ip = req.headers.get("cf-connecting-ip") || "0.0.0.0";
  try {
    if (rota === "/v1/companion/parear/resgatar") {
      if (!(await limitar(env, `parear-comp:${ip}`, 15, 600, h.agora()))) {
        return noStore(h.erro("limite", 429));
      }
      const t = h.agora();
      const codigo = normalizarCodigo(corpo?.codigo);
      if (!codigo) return noStore(h.erro("codigo invalido", 400));
      const nomeCel = limparTextoSimples(corpo?.nomeCel, 48) || "Celular";

      const celId = hex(16);
      const celSegredo = b64url(crypto.getRandomValues(new Uint8Array(32)));
      const segredoHash = await sha256Hex(celSegredo);

      // Reservar o QR e criar o pendente sao uma transacao: nem dois resgates
      // nem um cancelamento entre as duas escritas podem deixar um orfao.
      const [, consulta, insercao] = await env.DB.batch([
        env.DB.prepare(
          "UPDATE companion_codigo SET cel_id = ? WHERE codigo = ? AND cel_id IS NULL AND expira > ? " +
          "AND EXISTS (SELECT 1 FROM companion_tv tv WHERE tv.tv_id = companion_codigo.tv_id " +
          "AND tv.conta = companion_codigo.conta AND tv.inf = 0 " +
          "AND CAST(tv.perfil_ativo AS TEXT) = companion_codigo.perfil_dono)"
        ).bind(celId, codigo, h.agora()),
        env.DB.prepare(
          "SELECT tv_id, conta, nome_tv, perfil_dono, escopo, expira, par_req_id " +
          "FROM companion_codigo WHERE codigo = ? AND cel_id = ?"
        ).bind(codigo, celId),
        env.DB.prepare(
          "INSERT INTO companion_dispositivo " +
          "(tv_id, cel_id, conta, nome, escopo, perfil_dono, segredo_hash, estado, criado, visto_em, revogado) " +
          "SELECT tv_id, cel_id, conta, ?, escopo, perfil_dono, ?, 'pendente', ?, ?, 0 " +
          "FROM companion_codigo c WHERE c.codigo = ? AND c.cel_id = ? " +
          "AND (SELECT COUNT(*) FROM companion_dispositivo d WHERE d.tv_id = c.tv_id AND d.revogado = 0) < ?"
        ).bind(nomeCel, segredoHash, t, t, codigo, celId, DISPOSITIVOS_MAX),
        env.DB.prepare(
          "DELETE FROM companion_codigo WHERE codigo = ? AND cel_id = ? " +
          "AND NOT EXISTS (SELECT 1 FROM companion_dispositivo d WHERE d.tv_id = companion_codigo.tv_id AND d.cel_id = ?)"
        ).bind(codigo, celId, celId),
      ]);
      const row = consulta.results?.[0];
      if (!row) return noStore(h.erro("codigo desconhecido", 404));
      if (!insercao.meta?.changes) return noStore(h.erro("limite de dispositivos", 429));
      const perfilDono = Number(row.perfil_dono) || 0;

      const bilhete = await assinarBilhete(env.SALA_SEGREDO, {
        tipo: "cel",
        tvId: row.tv_id,
        celId,
        conta: row.conta,
        escopo: row.escopo,
        perfilDono,
        nome: nomeCel,
        pendente: 1,
        ...prazoPedido(row),
        exp: row.expira,
      });

      return noStore(h.json({
        ok: 1,
        tvId: row.tv_id,
        celId,
        celSegredo,
        nomeTv: row.nome_tv,
        estado: "pendente",
        ...prazoPedido(row),
        escopo: row.escopo,
        perfilDono,
        ws: end.ws,
        bilhete,
        vapidPublica: vapidPublicaDe(env),
        ...(veTvsDaConta(row.conta, row.escopo) ? { recursos: ["tvs_conta_v1"] } : {}),
      }));
    }

    if (rota === "/v1/companion/celular/sessao") {
      if (!(await limitar(env, `comp-cel:${ip}`, 120, 600, h.agora()))) {
        return noStore(h.erro("limite", 429));
      }
      const t = h.agora();
      const dev = await autenticarCelular(env, corpo);
      if (!dev) return noStore(h.erro("nao autorizado", 403));

      const atualizar = env.DB.prepare(
        "UPDATE companion_dispositivo SET visto_em = ? WHERE tv_id = ? AND cel_id = ? AND revogado = 0"
      ).bind(t, dev.tv_id, dev.cel_id);
      let prazo = {};
      if (dev.estado === "pendente") {
        // A TV pode ter aceitado enquanto o celular autenticava. Ler o estado
        // final junto com a reserva evita expulsar um celular recem-aprovado.
        const [, , consulta] = await loteComRevogacao(env, t, [
          revogarPendenciasInvalidas(env, h.agora(), dev.tv_id),
          atualizar,
          env.DB.prepare(
            "SELECT d.estado, d.escopo, d.perfil_dono, c.expira, c.par_req_id FROM companion_dispositivo d " +
            "LEFT JOIN companion_codigo c ON c.tv_id = d.tv_id AND c.cel_id = d.cel_id " +
            "WHERE d.tv_id = ? AND d.cel_id = ? AND d.revogado = 0"
          ).bind(dev.tv_id, dev.cel_id),
        ]);
        const atual = consulta.results?.[0];
        if (!atual) return noStore(h.erro("nao autorizado", 403));
        Object.assign(dev, atual);
        if (dev.estado === "pendente") prazo = prazoPedido(dev);
      } else if (dev.estado !== "ativo" || !(await atualizar.run()).meta?.changes) {
        return noStore(h.erro("nao autorizado", 403));
      }

      const perfilDono = Number(dev.perfil_dono) || 0;
      const bilhete = await assinarBilhete(env.SALA_SEGREDO, {
        tipo: "cel",
        tvId: dev.tv_id,
        celId: dev.cel_id,
        conta: dev.conta,
        escopo: dev.escopo,
        perfilDono,
        nome: dev.nome,
        pendente: dev.estado === "pendente" ? 1 : 0,
        ...prazo,
        exp: prazo.expira || t + BILHETE_TTL_S,
      });

      return noStore(h.json({
        ok: 1,
        tvId: dev.tv_id,
        celId: dev.cel_id,
        nomeTv: dev.nome_tv || "",
        estado: dev.estado,
        ...prazo,
        escopo: dev.escopo,
        perfilDono,
        ws: end.ws,
        bilhete,
        vapidPublica: vapidPublicaDe(env),
        ...(dev.estado === "ativo" && veTvsDaConta(dev.conta, dev.escopo) ? { recursos: ["tvs_conta_v1"] } : {}),
      }));
    }

    // Lista somente as TVs da conta comprovada por um vinculo ativo da casa. A conta
    // nunca sai no corpo: ela e derivada do segredo do celular no servidor.
    if (rota === "/v1/companion/celular/tvs" || rota === "/v1/companion/celular/tvs/vincular")
      return await tvsDaConta(env, h, limitar, ip, corpo, end, rota.endsWith("/vincular"));

    // O proprio celular sai: vale tambem para quem ainda espera a confirmacao da TV.
    if (rota === "/v1/companion/celular/desconectar") {
      const t = h.agora();
      if (!(await limitar(env, `comp-cel:${ip}`, 120, 600, t))) return noStore(h.erro("limite", 429));
      const dev = await autenticarCelular(env, corpo);
      if (!dev) return noStore(h.erro("nao autorizado", 403));
      await loteComRevogacao(env, t, [
        env.DB.prepare(
          "UPDATE companion_dispositivo SET revogado = 1, estado = 'revogado', visto_em = ? " +
          "WHERE tv_id = ? AND cel_id = ? AND revogado = 0" + RETORNO_VINCULO
        ).bind(t, dev.tv_id, dev.cel_id),
        apagarReserva(env, dev.tv_id, dev.cel_id),
        env.DB.prepare("DELETE FROM companion_push WHERE tv_id = ? AND cel_id = ?").bind(dev.tv_id, dev.cel_id),
      ]);
      return noStore(h.json({ ok: 1 }));
    }

    if (rota === "/v1/companion/push/assinar") {
      const t = h.agora();
      const dev = await autenticarCelular(env, corpo);
      if (!dev || dev.estado !== "ativo") return noStore(h.erro("nao autorizado", 403));

      const ep = endpointPushValido(corpo?.endpoint);
      if (!ep) return noStore(h.erro("endpoint invalido", 400));
      let p256dhBytes, authBytes;
      try {
        p256dhBytes = deB64url(corpo?.p256dh);
        authBytes = deB64url(corpo?.auth);
      } catch {
        return noStore(h.erro("chave push invalida", 400));
      }
      if (p256dhBytes.length !== 65 || p256dhBytes[0] !== 0x04 || authBytes.length !== 16) {
        return noStore(h.erro("chave push invalida", 400));
      }

      await env.DB.batch([
        env.DB.prepare(
          "INSERT INTO companion_push (tv_id, cel_id, endpoint, p256dh, auth, atualizado) VALUES (?, ?, ?, ?, ?, ?) " +
          "ON CONFLICT(tv_id, cel_id) DO UPDATE SET endpoint = excluded.endpoint, " +
          "p256dh = excluded.p256dh, auth = excluded.auth, atualizado = excluded.atualizado"
        ).bind(dev.tv_id, dev.cel_id, ep.toString(), b64url(p256dhBytes), b64url(authBytes), t),
        env.DB.prepare("UPDATE companion_dispositivo SET visto_em = ? WHERE tv_id = ? AND cel_id = ?")
          .bind(t, dev.tv_id, dev.cel_id),
      ]);

      return noStore(h.json({ ok: 1 }));
    }

    if (rota === "/v1/companion/push/preferencias" || rota === "/v1/companion/push/cancelar" || rota === "/v1/companion/push/teste") {
      const t = h.agora();
      const { dev, falha: authFalha } = await exigirCelularAtivo(env, req, corpo, h, limitar, t);
      if (authFalha) return authFalha;
      const apagar = () => env.DB.prepare("DELETE FROM companion_push WHERE tv_id = ? AND cel_id = ?").bind(dev.tv_id, dev.cel_id).run();
      if (rota === "/v1/companion/push/cancelar") {
        await apagar();
        return noStore(h.json({ ok: 1 }));
      }
      const linha = await env.DB.prepare("SELECT * FROM companion_push WHERE tv_id = ? AND cel_id = ?")
        .bind(dev.tv_id, dev.cel_id).first();
      if (!linha) return noStore(h.erro("avisos desligados", 404));

      if (rota === "/v1/companion/push/teste") {
        if (!vapidConfigurada(env)) return noStore(h.erro("avisos indisponiveis", 503));
        if (!(await limitar(env, `comp-push-teste:${dev.cel_id}`, 5, 600, t))) return noStore(h.erro("limite", 429));
        const res = await enviarComRepeticao(linha, {
          title: dev.nome_tv || "Nuvio TV", body: "Avisos funcionando neste celular", url: "/c", tag: "nuvio-companion-teste", tvId: dev.tv_id,
        }, env, t, { ttl: 60, urgency: "high" });
        if (res.apagar) await apagar();
        return res.ok ? noStore(h.json({ ok: 1 })) : noStore(h.erro("aviso nao enviado", 502));
      }

      if (corpo.tipos !== undefined || corpo.silencio !== undefined) {
        const tipos = tiposDe(linha);
        for (const k of Object.keys(TIPOS_AVISO)) {
          if (corpo.tipos && Object.hasOwn(corpo.tipos, k)) tipos[k] = corpo.tipos[k] ? 1 : 0;
        }
        let silencio = prefsDe(linha).silencio;
        if (corpo.silencio !== undefined) {
          const minuto = (v) => Number.isInteger(v) && v >= 0 && v < 1440;
          silencio = corpo.silencio;
          if (silencio && (!minuto(silencio.ini) || !minuto(silencio.fim) || silencio.ini === silencio.fim)) {
            return noStore(h.erro("horario invalido", 400));
          }
        }
        linha.tipos = JSON.stringify(tipos);
        linha.silencio_ini = silencio ? silencio.ini : null;
        linha.silencio_fim = silencio ? silencio.fim : null;
        await env.DB.prepare(
          "UPDATE companion_push SET tipos = ?, silencio_ini = ?, silencio_fim = ?, fuso = ? WHERE tv_id = ? AND cel_id = ?"
        ).bind(linha.tipos, linha.silencio_ini, linha.silencio_fim, fusoValido(corpo.fuso) || linha.fuso || null, dev.tv_id, dev.cel_id).run();
      }
      return noStore(h.json({ ok: 1, ...prefsDe(linha) }));
    }

    if (rota === "/v1/companion/celular/resenha") {
      const t = h.agora();
      const { pessoa, pessoaResenha, falha: authFalha } = await exigirDiario(env, req, corpo, h, limitar, t, { comResenha: true });
      if (authFalha) return authFalha;
      const dados = validarResenhaCorpo(corpo, { maxTags: 3 });
      if (dados.erro) return noStore(h.erro(dados.erro, 400));
      if (!(await limitar(env, `res:${pessoaResenha}`, 60, 3600, t))) {
        return noStore(h.erro("limite", 429));
      }
      const resenha = await salvarResenha(env, pessoaResenha, dados, t);
      if (dados.temAmei) {
        try {
          await marcarCoracaoDiario(env, pessoa, dados.imdb, dados.amei);
        } catch (err) {
          if (!tabelaDiarioAusente(err)) throw err;
        }
      }
      return noStore(h.json({ ok: 1, resenha }));
    }

    if (rota === "/v1/companion/celular/resenha/obter") {
      const t = h.agora();
      const { pessoa, pessoaResenha, legado, falha: authFalha } = await exigirDiario(env, req, corpo, h, limitar, t, { comResenha: true });
      if (authFalha) return authFalha;
      const imdb = typeof corpo?.imdb === "string" ? corpo.imdb.trim() : "";
      if (!/^tt\d{1,10}$/.test(imdb)) return noStore(h.erro("imdb invalido", 400));
      if (corpo?.midia !== undefined && corpo?.midia !== null && corpo.midia !== "movie" && corpo.midia !== "series") {
        return noStore(h.erro("midia invalida", 400));
      }
      const resenha = await obterResenhaPessoa(env, pessoaResenha, imdb, legado);
      let linkLb = "";
      let coracao = 0;
      try {
        const d = await env.DB.prepare(
          "SELECT link, flags FROM diario WHERE pessoa = ? AND chave = ? ORDER BY (link <> '') DESC, quando DESC LIMIT 1"
        ).bind(pessoa, imdb).first();
        if (d?.link) linkLb = d.link;
        if (d && (Number(d.flags) & 4)) coracao = 1;
      } catch (err) {
        if (!tabelaDiarioAusente(err)) throw err;
      }
      if (resenha && resenha.amei === null) resenha.amei = coracao;
      return noStore(h.json({ ok: 1, resenha, linkLb }));
    }

    if (rota === "/v1/companion/celular/letterboxd/importar") {
      const t = h.agora();
      const { pessoa, falha: authFalha } = await exigirDiario(env, req, corpo, h, limitar, t);
      if (authFalha) return authFalha;
      if (!(await limitar(env, `comp-lb-imp:${pessoa}`, 20, 3600, t))) {
        return noStore(h.erro("limite", 429));
      }
      let ligar = false;
      if (corpo?.ligarCofre !== undefined && corpo?.ligarCofre !== null) {
        if (corpo.ligarCofre === 1 || corpo.ligarCofre === true) ligar = true;
        else if (corpo.ligarCofre !== 0 && corpo.ligarCofre !== false) {
          return noStore(h.erro("ligarCofre invalido", 400));
        }
      }
      if (ligar && (corpo?.confirmado === 0 || corpo?.confirmado === false || corpo?.confirmacao === 0 || corpo?.confirmacao === false)) {
        ligar = false;
      }
      const res = await importarLetterboxd(env, pessoa, corpo?.linhas, t, { ligarCofre: ligar });
      if (res.status !== 200) return noStore(h.json(res.corpo, res.status));
      const totalTitulos = await totalTitulosDiario(env, pessoa);
      return noStore(h.json({
        ok: 1,
        casadas: res.corpo.casadas,
        pendentes: res.corpo.pendentes,
        totalTitulos,
      }));
    }

    if (rota === "/v1/companion/celular/letterboxd/exportar") {
      const t = h.agora();
      const { pessoa, pessoaResenha, legado, falha: authFalha } = await exigirDiario(env, req, corpo, h, limitar, t, { comResenha: true });
      if (authFalha) return authFalha;
      if (!(await limitar(env, `comp-lb-exp:${pessoa}`, 30, 3600, t))) {
        return noStore(h.erro("limite", 429));
      }
      return await exportarLetterboxdCsv(env, pessoa, corpo?.parte, h, { comResenha: true, pessoaResenha, legado });
    }

    if (rota === "/v1/companion/celular/letterboxd/link") {
      const t = h.agora();
      const { pessoa, falha: authFalha } = await exigirDiario(env, req, corpo, h, limitar, t);
      if (authFalha) return authFalha;
      if (!(await limitar(env, `comp-lb-link:${pessoa}`, 60, 3600, t))) {
        return noStore(h.erro("limite", 429));
      }
      const chave = typeof corpo?.chave === "string" && corpo.chave
        ? corpo.chave
        : (typeof corpo?.imdb === "string" ? corpo.imdb : "");
      const url = corpo?.url !== undefined ? corpo.url : corpo?.link;
      if (!linkReviewOk(url)) return noStore(h.erro("link invalido", 400));
      const res = await gravarLinkDiario(env, pessoa, chave, url, corpo?.quando);
      if (res.status !== 200) return noStore(h.json(res.corpo, res.status));
      return noStore(h.json({ ok: 1, chave, quando: res.corpo.quando, url }));
    }

    if (rota === "/v1/companion/celular/diario/resumo") {
      const t = h.agora();
      const { pessoa, falha: authFalha } = await exigirDiario(env, req, corpo, h, limitar, t);
      if (authFalha) return authFalha;
      const ligado = (await cofreLigado(env, pessoa)) ? 1 : 0;
      const totalTitulos = ligado ? await totalTitulosDiario(env, pessoa) : 0;
      const resumo = { ok: 1, cofreLigado: ligado, totalTitulos };
      if (corpo.incluirTitulos === 1 || corpo.diarioDono === 1 || corpo.diarioDono === true) {
        resumo.titulos = ligado ? await titulosRecentesDiario(env, pessoa) : [];
      }
      return noStore(h.json(resumo));
    }
  } catch (err) {
    if (tabelaAusente(err)) return noStore(h.erro("companion indisponivel", 503));
    throw err;
  }

  return null;
}

// --- Rotas autenticadas da TV (apos registrar()) -----------------------------

async function exigirTvDaConta(env, tvId, conta, h) {
  if (!ID_HEX_32.test(tvId)) return { falha: noStore(h.erro("tvId invalido", 400)) };
  const tv = await env.DB.prepare("SELECT * FROM companion_tv WHERE tv_id = ?").bind(tvId).first();
  if (!tv) return { falha: noStore(h.erro("tv desconhecida", 404)) };
  if (tv.conta !== conta) return { falha: noStore(h.erro("sem permissao", 403)) };
  return { tv };
}

function registrarTv(env, tvId, conta, nomeTv, perfil, principal, perfilNome, inf, geracao, t) {
  return env.DB.prepare(
    "INSERT INTO companion_tv (tv_id, conta, nome_tv, perfil_ativo, perfil_principal, perfil_nome, inf, geracao, criado, atualizado) " +
    "VALUES (?, ?, ?, ?, ?, ?, ?, COALESCE(?, 1), ?, ?) " +
    "ON CONFLICT(tv_id) DO UPDATE SET nome_tv = excluded.nome_tv, perfil_ativo = excluded.perfil_ativo, " +
    "perfil_principal = COALESCE(excluded.perfil_principal, companion_tv.perfil_principal), " +
    "perfil_nome = excluded.perfil_nome, inf = excluded.inf, geracao = COALESCE(?, companion_tv.geracao), " +
    "atualizado = excluded.atualizado WHERE companion_tv.conta = excluded.conta"
  ).bind(tvId, conta, nomeTv, perfil, principal, perfilNome, inf, geracao, t, t, geracao);
}

export async function rotaCompanionTv(rota, metodo, env, quem, corpo, url, h, limitar) {
  if (!rota.startsWith("/v1/companion/")) return null;
  const end = juntosEnderecos(env);
  if (!env?.SALA_SEGREDO || !end) return noStore(h.erro("companion indisponivel", 503));

  const conta = contaDe(quem.id);
  const t = h.agora();

  try {
    if ((rota === "/v1/companion/tv/sessao" || rota === "/v1/companion/parear/iniciar") && metodo === "POST") {
      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      if (!ID_HEX_32.test(tvId)) return noStore(h.erro("tvId invalido", 400));
      const nomeTv = limparTextoSimples(corpo?.nomeTv, 64) || "TV";
      const perfil = corpo?.perfil ?? quem.perfil ?? 0;
      const principal = corpo?.perfilPrincipal ?? null;
      if (!Number.isInteger(perfil) || perfil < 0 || perfil > 32 ||
          (principal !== null && (!Number.isInteger(principal) || principal < 1 || principal > 32))) {
        return noStore(h.erro("perfil invalido", 400));
      }
      const perfilNome = limparTextoSimples(corpo?.perfilNome, 48);
      const inf = corpo?.inf === 1 || corpo?.inf === true || corpo?.infantil === 1 || corpo?.infantil === true ? 1 : 0;

      if (rota === "/v1/companion/tv/sessao") {
        const geracao = Number.isInteger(corpo?.geracao) && corpo.geracao >= 1 ? corpo.geracao : 1;
        const [gravacao] = await loteComRevogacao(env, t, [
          registrarTv(env, tvId, conta, nomeTv, perfil, principal, perfilNome, inf, geracao, t),
          env.DB.prepare(
            "DELETE FROM companion_codigo WHERE tv_id = ? AND conta = ? AND (expira <= ? OR ? = 1 OR perfil_dono <> ?)"
          ).bind(tvId, conta, t, inf, String(perfil)),
          revogarPendenciasInvalidas(env, t, tvId),
        ]);
        if (!gravacao.meta?.changes) return noStore(h.erro("sem permissao", 403));

        const bilhete = await assinarBilhete(env.SALA_SEGREDO, {
          tipo: "tv", tvId, conta, geracao, nomeTv, perfil, perfilNome, inf, exp: t + BILHETE_TTL_S,
        });
        const dispositivos = await listarDispositivos(env, tvId, conta);
        return noStore(h.json({ ok: 1, ws: end.ws, bilhete, web: end.web, dispositivos }));
      }

      if (inf) return noStore(h.erro("perfil infantil nao pode parear", 403));
      if (quem.perfil && quem.perfil !== perfil) return noStore(h.erro("perfil mudou", 403));
      const escopo = corpo?.escopo === undefined ? "perfil" : corpo.escopo;
      if (escopo !== "perfil" && escopo !== "casa") return noStore(h.erro("escopo invalido", 400));
      const parReqId = corpo?.parReqId ?? null;
      if (parReqId !== null && (!Number.isInteger(parReqId) || parReqId < 1 || parReqId > 0xffffffff)) {
        return noStore(h.erro("parReqId invalido", 400));
      }
      const existente = await env.DB.prepare("SELECT conta, perfil_ativo, inf FROM companion_tv WHERE tv_id = ?").bind(tvId).first();
      if (existente && existente.conta !== conta) return noStore(h.erro("sem permissao", 403));
      if (existente?.inf && (!perfil || perfil === existente.perfil_ativo)) {
        return noStore(h.erro("perfil infantil nao pode parear", 403));
      }
      if (!(await limitar(env, `comp-parear:${conta}`, 20, 3600, t))) {
        return noStore(h.erro("limite", 429));
      }

      // No escopo casa o controle e compartilhado. O dono do Diario continua
      // sendo o adulto que pareou. Zero segue desconhecido em TVs antigas.
      const expira = t + CODIGO_TTL_S;
      for (let i = 0; i < 8; i++) {
        const codigo = codigo6();
        try {
          const [gravacao] = await loteComRevogacao(env, t, [
            registrarTv(env, tvId, conta, nomeTv, perfil, principal, perfilNome, inf, null, t),
            // So o gesto explicito de abrir um novo codigo restaura a TV.
            env.DB.prepare("UPDATE companion_tv SET removida_em = 0 WHERE tv_id = ? AND conta = ? AND removida_em <> 0")
              .bind(tvId, conta),
            env.DB.prepare("DELETE FROM companion_codigo WHERE codigo = ? AND expira <= ? AND tv_id <> ?").bind(codigo, t, tvId),
            // Inserir antes de apagar o anterior tambem impede sortear os mesmos seis digitos.
            env.DB.prepare(
              "INSERT INTO companion_codigo (codigo, tv_id, conta, nome_tv, perfil_dono, escopo, expira, criado, par_req_id) " +
              "SELECT ?, tv_id, conta, nome_tv, ?, ?, ?, ?, ? FROM companion_tv WHERE tv_id = ? AND conta = ?"
            ).bind(codigo, String(perfil), escopo, expira, t, parReqId, tvId, conta),
            env.DB.prepare("DELETE FROM companion_codigo WHERE tv_id = ? AND conta = ? AND codigo <> ?").bind(tvId, conta, codigo),
            revogarPendenciasInvalidas(env, t, tvId),
          ]);
          if (!gravacao.meta?.changes) return noStore(h.erro("sem permissao", 403));
          return noStore(h.json({ ok: 1, codigo, url: `${end.web}/${codigo}`, pagina: end.web, expira, ...(parReqId ? { parReqId } : {}) }));
        } catch (err) {
          const msg = `${err?.code} ${err?.message} ${err?.cause?.message}`;
          if (!/SQLITE_CONSTRAINT(?:_UNIQUE|_PRIMARYKEY)?\b|UNIQUE constraint failed/i.test(msg)) throw err;
        }
      }
      return noStore(h.erro("sem codigo livre", 503));
    }

    if (rota === "/v1/companion/parear/cancelar" && metodo === "POST") {
      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      const codigo = normalizarCodigo(corpo?.codigo);
      if (!codigo) return noStore(h.erro("codigo invalido", 400));
      const { falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;
      await loteComRevogacao(env, t, [
        env.DB.prepare("DELETE FROM companion_codigo WHERE tv_id = ? AND conta = ? AND codigo = ?").bind(tvId, conta, codigo),
        revogarPendenciasInvalidas(env, t, tvId),
      ]);
      return noStore(h.json({ ok: 1 }));
    }

    if (rota === "/v1/companion/parear/confirmar" && metodo === "POST") {
      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      const celId = typeof corpo?.celId === "string" ? corpo.celId : "";
      if (!ID_HEX_32.test(celId)) return noStore(h.erro("celId invalido", 400));
      if (![0, 1, false, true].includes(corpo?.aceitar)) {
        return noStore(h.erro("aceitar obrigatorio", 400));
      }
      const aceitar = !!(corpo.aceitar === 1 || corpo.aceitar === true);

      const { falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;

      // TVs anteriores identificam o pedido somente por celId. A 2.1 envia
      // tambem os seis digitos: nao misturar uma resposta com outro QR.
      if (corpo.codigo !== undefined) {
        const codigo = normalizarCodigo(corpo.codigo);
        if (!codigo) return noStore(h.erro("codigo invalido", 400));
        const reserva = await env.DB.prepare("SELECT 1 FROM companion_codigo WHERE codigo = ? AND tv_id = ? AND cel_id = ?")
          .bind(codigo, tvId, celId).first();
        if (!reserva) return noStore(h.erro("codigo desconhecido", 404));
      }

      // So ha uma decisao. Um clique tardio (ou repetido) nao ativa um
      // pedido vencido, nem desfaz a autorizacao de um dispositivo ja ativo.
      const [, , consulta] = await loteComRevogacao(env, t, [
        // O cabecalho da TV pode ser mais recente do que /tv/sessao.
        env.DB.prepare(
          "DELETE FROM companion_codigo WHERE tv_id = ? AND cel_id = ? AND ? <> 0 AND perfil_dono <> ?"
        ).bind(tvId, celId, quem.perfil || 0, String(quem.perfil || 0)),
        revogarPendenciasInvalidas(env, h.agora(), tvId),
        env.DB.prepare(
          "SELECT nome, escopo, perfil_dono FROM companion_dispositivo " +
          "WHERE tv_id = ? AND cel_id = ? AND conta = ? AND revogado = 0 AND estado = 'pendente'"
        ).bind(tvId, celId, conta),
        env.DB.prepare(
          "UPDATE companion_dispositivo SET estado = ?, revogado = ?, visto_em = ? " +
          "WHERE tv_id = ? AND cel_id = ? AND conta = ? AND revogado = 0 AND estado = 'pendente'" + RETORNO_VINCULO
        ).bind(aceitar ? "ativo" : "revogado", aceitar ? 0 : 1, t, tvId, celId, conta),
        apagarReserva(env, tvId, celId),
      ]);
      const dev = consulta.results?.[0];
      if (!dev) return noStore(h.erro("dispositivo desconhecido", 404));

      if (aceitar) {
        const bilhete = await assinarBilhete(env.SALA_SEGREDO, {
          tipo: "cel",
          tvId,
          celId,
          conta,
          escopo: dev.escopo,
          perfilDono: Number(dev.perfil_dono) || 0,
          nome: dev.nome,
          pendente: 0,
          exp: t + BILHETE_TTL_S,
        });
        return noStore(h.json({ ok: 1, estado: "ativo", bilhete }));
      }

      return noStore(h.json({ ok: 1, estado: "revogado" }));
    }

    if (rota === "/v1/companion/dispositivos" && metodo === "GET") {
      const tvId = url.searchParams.get("tvId") || "";
      const { falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;
      await loteComRevogacao(env, t, [revogarPendenciasInvalidas(env, t, tvId)]);
      const dispositivos = await listarDispositivos(env, tvId, conta);
      return noStore(h.json({ ok: 1, dispositivos }));
    }

    // Quem pode usar o aparelho: so um perfil, ou todos desta TV.
    if (rota === "/v1/companion/dispositivos/escopo" && metodo === "POST") {
      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      const celId = typeof corpo?.celId === "string" ? corpo.celId : "";
      const escopo = corpo?.escopo;
      const dono = Number(corpo?.perfil);
      if (!ID_HEX_32.test(celId)) return noStore(h.erro("celId invalido", 400));
      if (escopo !== "perfil" && escopo !== "casa") return noStore(h.erro("escopo invalido", 400));
      if (escopo === "perfil" && !(Number.isInteger(dono) && dono > 0 && dono <= 32)) return noStore(h.erro("perfil invalido", 400));
      const { tv, falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;
      if (tv.inf) return noStore(h.erro("perfil infantil nao pode alterar escopo", 403));
      const r = await env.DB.prepare(
        "UPDATE companion_dispositivo SET escopo = ?, perfil_dono = COALESCE(?, perfil_dono) " +
        "WHERE tv_id = ? AND cel_id = ? AND conta = ? AND revogado = 0 AND estado = 'ativo' RETURNING perfil_dono"
      ).bind(escopo, escopo === "casa" ? null : String(dono), tvId, celId, conta).first();
      if (!r) return noStore(h.erro("dispositivo desconhecido", 404));
      return noStore(h.json({ ok: 1, escopo, perfilDono: Number(r.perfil_dono) || 0 }));
    }

    if (rota === "/v1/companion/dispositivos/revogar" && metodo === "POST") {
      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      const celId = typeof corpo?.celId === "string" ? corpo.celId : "";
      if (!ID_HEX_32.test(celId)) return noStore(h.erro("celId invalido", 400));
      const { falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;

      await loteComRevogacao(env, t, [
        env.DB.prepare(
          "UPDATE companion_dispositivo SET revogado = 1, estado = 'revogado', visto_em = ? " +
          "WHERE tv_id = ? AND cel_id = ? AND conta = ? AND revogado = 0" + RETORNO_VINCULO
        ).bind(t, tvId, celId, conta),
        apagarReserva(env, tvId, celId),
        env.DB.prepare("DELETE FROM companion_push WHERE tv_id = ? AND cel_id = ?").bind(tvId, celId),
      ]);
      return noStore(h.json({ ok: 1 }));
    }

    if (rota === "/v1/companion/push/chamar" && metodo === "POST") {
      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      const celId = typeof corpo?.celId === "string" && corpo.celId ? corpo.celId : "";
      if (celId && !ID_HEX_32.test(celId)) return noStore(h.erro("celId invalido", 400));

      const motivo = typeof corpo?.motivo === "string" ? corpo.motivo : "";
      if (!Object.hasOwn(PUSH_POR_MOTIVO, motivo)) return noStore(h.erro("motivo invalido", 400));

      const { tv, falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;

      if (!vapidConfigurada(env)) {
        return noStore(h.json({ ok: 1, enviados: 0, semVapid: 1 }));
      }

      if (!(await limitar(env, `comp-push:${conta}`, 10, 60, t))) {
        return noStore(h.erro("limite", 429));
      }

      // Celular de um perfil so recebe aviso quando esse perfil esta aberto na TV.
      const perfil = quem.perfil || Number(tv.perfil_ativo) || 0;
      const sql =
        "SELECT p.* " +
        "FROM companion_push p " +
        "JOIN companion_dispositivo d ON d.tv_id = p.tv_id AND d.cel_id = p.cel_id " +
        "WHERE p.tv_id = ? AND d.conta = ? AND d.revogado = 0 AND d.estado = 'ativo' " +
        "AND (d.escopo = 'casa' OR CAST(d.perfil_dono AS INTEGER) = ?)" +
        (celId ? " AND p.cel_id = ?" : "");
      const q = celId
        ? await env.DB.prepare(sql).bind(tvId, conta, perfil, celId).all()
        : await env.DB.prepare(sql).bind(tvId, conta, perfil).all();
      // Celulares que ja receberam o chamado com o app aberto.
      const exceto = new Set(typeof corpo?.exceto === "string" ? corpo.exceto.split(",") : []);
      const alvos = (q.results || []).filter((s) => !exceto.has(s.cel_id));
      const subs = alvos.filter((s) => querAviso(s, motivo, t));
      const silenciados = alvos.length - subs.length;   // a pessoa desligou este tipo ou esta no horario de silencio
      if (!subs.length) return noStore(h.json({ ok: 1, enviados: 0, removidos: 0, ...(silenciados ? { silenciados } : {}) }));

      // Tela bloqueada: sem titulo nem perfil. O celular so mostra `detalhe` se a pessoa ligar a opcao.
      const msg = textoNotificacao(motivo, tv.nome_tv);
      const detalhe = textoNotificacao(motivo, tv.nome_tv, corpo?.perfilNome, corpo?.titulo);
      const payload = {
        title: msg.title,
        body: msg.body,
        ...(detalhe.title !== msg.title || detalhe.body !== msg.body ? { detalhe } : {}),
        url: PUSH_POR_MOTIVO[motivo].url,
        tag: `nuvio-companion-${tvId}-${motivo}`,
        motivo,
        tvId,
      };

      let enviados = 0;
      const paraApagar = [];
      const avisados = [];
      const { ttl, urgency } = PUSH_POR_MOTIVO[motivo];
      const topic = (await sha256Hex(`${tvId}:${motivo}`)).slice(0, 32);
      await Promise.all(subs.map(async (s) => {
        const res = await enviarComRepeticao(s, payload, env, t, { ttl, urgency, topic });
        if (res.ok) { enviados++; avisados.push(s.cel_id); }
        if (res.apagar) paraApagar.push(s.cel_id);
      }));
      if (avisados.length && TIPO_POR_MOTIVO[motivo] === "resenha") {
        await env.DB.batch(avisados.map((cid) =>
          env.DB.prepare("UPDATE companion_push SET resenha_em = ? WHERE tv_id = ? AND cel_id = ?").bind(t, tvId, cid)));
      }
      if (paraApagar.length) {
        await env.DB.batch(
          paraApagar.map((cid) =>
            env.DB.prepare("DELETE FROM companion_push WHERE tv_id = ? AND cel_id = ?").bind(tvId, cid)
          )
        );
      }

      return noStore(h.json({ ok: 1, enviados, removidos: paraApagar.length }));
    }
  } catch (err) {
    if (tabelaAusente(err)) return noStore(h.erro("companion indisponivel", 503));
    throw err;
  }

  return noStore(h.erro("rota desconhecida", 404));
}

export function limpezaCompanion(env, t) {
  const limite = t - REVOGADO_RETENCAO_S;
  return [
    env.DB.prepare("DELETE FROM companion_codigo WHERE expira <= ?").bind(t),
    revogarPendenciasInvalidas(env, t),
    env.DB.prepare(
      "DELETE FROM companion_push WHERE EXISTS (" +
      "SELECT 1 FROM companion_dispositivo d " +
      "WHERE d.tv_id = companion_push.tv_id AND d.cel_id = companion_push.cel_id " +
      "AND d.revogado = 1 AND d.visto_em < ?)"
    ).bind(limite),
    env.DB.prepare("DELETE FROM companion_dispositivo WHERE revogado = 1 AND visto_em < ?").bind(limite),
  ];
}
