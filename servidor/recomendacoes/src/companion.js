// Nuvio Companion (Onda 3 + Onda 5): pareamento TV <-> celular, emissao de bilhetes
// HMAC para o Durable Object (`nuvio-juntos`), Web Push (`RFC 8291` + `RFC 8292`)
// e rotas moveis autenticadas via dispositivo pareado (resenha, Letterboxd, diario).
// Tabelas: migracao-024-companion.sql, migracao-011-diario.sql, migracao-025/026.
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
  return /no such table:\s*(companion_|resenha|diario)/i.test(String(err?.message || err?.cause?.message || err || ""));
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
    "COALESCE(t.nome_tv, '') AS nome_tv, COALESCE(t.perfil_ativo, 0) AS perfil_ativo, COALESCE(t.inf, 0) AS tv_inf " +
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
  await env.DB.prepare(
    "UPDATE companion_dispositivo SET visto_em = ? WHERE tv_id = ? AND cel_id = ?"
  ).bind(t, dev.tv_id, dev.cel_id).run();
  const pessoa = resolverPessoaCompanion(dev, corpo);
  return { dev, pessoa };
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

      const row = await env.DB.prepare(
        "DELETE FROM companion_codigo WHERE codigo = ? AND expira > ? " +
        "RETURNING tv_id, conta, nome_tv, perfil_dono, escopo"
      ).bind(codigo, t).first();
      if (!row) return noStore(h.erro("codigo desconhecido", 404));

      const qtd = await env.DB.prepare(
        "SELECT COUNT(*) AS n FROM companion_dispositivo WHERE tv_id = ? AND revogado = 0"
      ).bind(row.tv_id).first();
      if ((qtd?.n || 0) >= DISPOSITIVOS_MAX) return noStore(h.erro("limite de dispositivos", 429));

      const celId = hex(16);
      const celSegredo = b64url(crypto.getRandomValues(new Uint8Array(32)));
      const segredoHash = await sha256Hex(celSegredo);
      const perfilDono = Number(row.perfil_dono) || 0;

      await env.DB.prepare(
        "INSERT INTO companion_dispositivo " +
        "(tv_id, cel_id, conta, nome, escopo, perfil_dono, segredo_hash, estado, criado, visto_em, revogado) " +
        "VALUES (?, ?, ?, ?, ?, ?, ?, 'pendente', ?, ?, 0)"
      ).bind(row.tv_id, celId, row.conta, nomeCel, row.escopo, String(perfilDono), segredoHash, t, t).run();

      const bilhete = await assinarBilhete(env.SALA_SEGREDO, {
        tipo: "cel",
        tvId: row.tv_id,
        celId,
        conta: row.conta,
        escopo: row.escopo,
        perfilDono,
        nome: nomeCel,
        pendente: 1,
        exp: t + BILHETE_TTL_S,
      });

      return noStore(h.json({
        ok: 1,
        tvId: row.tv_id,
        celId,
        celSegredo,
        nomeTv: row.nome_tv,
        estado: "pendente",
        escopo: row.escopo,
        perfilDono,
        ws: end.ws,
        bilhete,
        vapidPublica: vapidPublicaDe(env),
      }));
    }

    if (rota === "/v1/companion/celular/sessao") {
      if (!(await limitar(env, `comp-cel:${ip}`, 120, 600, h.agora()))) {
        return noStore(h.erro("limite", 429));
      }
      const t = h.agora();
      const dev = await autenticarCelular(env, corpo);
      if (!dev) return noStore(h.erro("nao autorizado", 403));

      await env.DB.prepare(
        "UPDATE companion_dispositivo SET visto_em = ? WHERE tv_id = ? AND cel_id = ?"
      ).bind(t, dev.tv_id, dev.cel_id).run();

      const perfilDono = Number(dev.perfil_dono) || 0;
      const bilhete = await assinarBilhete(env.SALA_SEGREDO, {
        tipo: "cel",
        tvId: dev.tv_id,
        celId: dev.cel_id,
        conta: dev.conta,
        escopo: dev.escopo,
        perfilDono,
        nome: dev.nome,
        pendente: dev.estado === "ativo" ? 0 : 1,
        exp: t + BILHETE_TTL_S,
      });

      return noStore(h.json({
        ok: 1,
        tvId: dev.tv_id,
        celId: dev.cel_id,
        nomeTv: dev.nome_tv || "",
        estado: dev.estado,
        escopo: dev.escopo,
        perfilDono,
        ws: end.ws,
        bilhete,
        vapidPublica: vapidPublicaDe(env),
      }));
    }

    // O proprio celular sai: vale tambem para quem ainda espera a confirmacao da TV.
    if (rota === "/v1/companion/celular/desconectar") {
      const t = h.agora();
      if (!(await limitar(env, `comp-cel:${ip}`, 120, 600, t))) return noStore(h.erro("limite", 429));
      const dev = await autenticarCelular(env, corpo);
      if (!dev) return noStore(h.erro("nao autorizado", 403));
      await env.DB.batch([
        env.DB.prepare(
          "UPDATE companion_dispositivo SET revogado = 1, estado = 'revogado', visto_em = ? WHERE tv_id = ? AND cel_id = ?"
        ).bind(t, dev.tv_id, dev.cel_id),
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
      const { pessoa, falha: authFalha } = await exigirCelularAtivo(env, req, corpo, h, limitar, t);
      if (authFalha) return authFalha;
      const dados = validarResenhaCorpo(corpo, { maxTags: 3 });
      if (dados.erro) return noStore(h.erro(dados.erro, 400));
      if (!(await limitar(env, `res:${pessoa}`, 60, 3600, t))) {
        return noStore(h.erro("limite", 429));
      }
      const resenha = await salvarResenha(env, pessoa, dados, t);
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
      const { pessoa, falha: authFalha } = await exigirCelularAtivo(env, req, corpo, h, limitar, t);
      if (authFalha) return authFalha;
      const imdb = typeof corpo?.imdb === "string" ? corpo.imdb.trim() : "";
      if (!/^tt\d{1,10}$/.test(imdb)) return noStore(h.erro("imdb invalido", 400));
      if (corpo?.midia !== undefined && corpo?.midia !== null && corpo.midia !== "movie" && corpo.midia !== "series") {
        return noStore(h.erro("midia invalida", 400));
      }
      const resenha = await obterResenhaPessoa(env, pessoa, imdb);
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
      const { pessoa, falha: authFalha } = await exigirCelularAtivo(env, req, corpo, h, limitar, t);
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
      const { pessoa, falha: authFalha } = await exigirCelularAtivo(env, req, corpo, h, limitar, t);
      if (authFalha) return authFalha;
      if (!(await limitar(env, `comp-lb-exp:${pessoa}`, 30, 3600, t))) {
        return noStore(h.erro("limite", 429));
      }
      return await exportarLetterboxdCsv(env, pessoa, corpo?.parte, h, { comResenha: true });
    }

    if (rota === "/v1/companion/celular/letterboxd/link") {
      const t = h.agora();
      const { pessoa, falha: authFalha } = await exigirCelularAtivo(env, req, corpo, h, limitar, t);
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
      const { pessoa, falha: authFalha } = await exigirCelularAtivo(env, req, corpo, h, limitar, t);
      if (authFalha) return authFalha;
      const ligado = (await cofreLigado(env, pessoa)) ? 1 : 0;
      const totalTitulos = ligado ? await totalTitulosDiario(env, pessoa) : 0;
      return noStore(h.json({ ok: 1, cofreLigado: ligado, totalTitulos }));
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

export async function rotaCompanionTv(rota, metodo, env, quem, corpo, url, h, limitar) {
  if (!rota.startsWith("/v1/companion/")) return null;
  const end = juntosEnderecos(env);
  if (!env?.SALA_SEGREDO || !end) return noStore(h.erro("companion indisponivel", 503));

  const conta = contaDe(quem.id);
  const t = h.agora();

  try {
    if (rota === "/v1/companion/tv/sessao" && metodo === "POST") {
      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      if (!ID_HEX_32.test(tvId)) return noStore(h.erro("tvId invalido", 400));

      const existente = await env.DB.prepare("SELECT conta FROM companion_tv WHERE tv_id = ?").bind(tvId).first();
      if (existente && existente.conta !== conta) return noStore(h.erro("sem permissao", 403));

      const nomeTv = limparTextoSimples(corpo?.nomeTv, 64) || "TV";
      const perfil = Number.isInteger(corpo?.perfil) && corpo.perfil >= 0 ? corpo.perfil : (quem.perfil || 0);
      const perfilNome = limparTextoSimples(corpo?.perfilNome, 48);
      const inf = corpo?.inf === 1 || corpo?.inf === true ? 1 : 0;
      const geracao = Number.isInteger(corpo?.geracao) && corpo.geracao >= 1 ? corpo.geracao : 1;

      await env.DB.prepare(
        "INSERT INTO companion_tv (tv_id, conta, nome_tv, perfil_ativo, perfil_nome, inf, geracao, criado, atualizado) " +
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?) " +
        "ON CONFLICT(tv_id) DO UPDATE SET nome_tv = excluded.nome_tv, perfil_ativo = excluded.perfil_ativo, " +
        "perfil_nome = excluded.perfil_nome, inf = excluded.inf, geracao = excluded.geracao, atualizado = excluded.atualizado"
      ).bind(tvId, conta, nomeTv, perfil, perfilNome, inf, geracao, t, t).run();

      const bilhete = await assinarBilhete(env.SALA_SEGREDO, {
        tipo: "tv",
        tvId,
        conta,
        geracao,
        nomeTv,
        perfil,
        perfilNome,
        inf,
        exp: t + BILHETE_TTL_S,
      });

      const dispositivos = await listarDispositivos(env, tvId, conta);
      return noStore(h.json({ ok: 1, ws: end.ws, bilhete, web: end.web, dispositivos }));
    }

    if (rota === "/v1/companion/parear/iniciar" && metodo === "POST") {
      const infantil = !!(corpo?.infantil === 1 || corpo?.infantil === true);
      if (infantil) return noStore(h.erro("perfil infantil nao pode parear", 403));

      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      if (!ID_HEX_32.test(tvId)) return noStore(h.erro("tvId invalido", 400));

      const escopoRaw = corpo?.escopo === undefined ? "perfil" : corpo.escopo;
      if (escopoRaw !== "perfil" && escopoRaw !== "casa") return noStore(h.erro("escopo invalido", 400));

      const existente = await env.DB.prepare("SELECT conta FROM companion_tv WHERE tv_id = ?").bind(tvId).first();
      if (existente && existente.conta !== conta) return noStore(h.erro("sem permissao", 403));

      if (!(await limitar(env, `comp-parear:${conta}`, 20, 3600, t))) {
        return noStore(h.erro("limite", 429));
      }

      const nomeTv = limparTextoSimples(corpo?.nomeTv, 64) || "TV";
      const perfil = Number.isInteger(corpo?.perfil) && corpo.perfil >= 0 ? corpo.perfil : (quem.perfil || 0);
      const perfilNome = limparTextoSimples(corpo?.perfilNome, 48);
      const perfilDono = escopoRaw === "casa" ? "0" : String(perfil);
      const expira = t + CODIGO_TTL_S;

      await env.DB.prepare(
        "INSERT INTO companion_tv (tv_id, conta, nome_tv, perfil_ativo, perfil_nome, inf, geracao, criado, atualizado) " +
        "VALUES (?, ?, ?, ?, ?, 0, 1, ?, ?) " +
        "ON CONFLICT(tv_id) DO UPDATE SET nome_tv = excluded.nome_tv, perfil_ativo = excluded.perfil_ativo, " +
        "perfil_nome = excluded.perfil_nome, inf = 0, atualizado = excluded.atualizado"
      ).bind(tvId, conta, nomeTv, perfil, perfilNome, t, t).run();

      for (let i = 0; i < 8; i++) {
        const codigo = codigo6();
        try {
          await env.DB.batch([
            env.DB.prepare("DELETE FROM companion_codigo WHERE codigo = ? AND expira <= ?").bind(codigo, t),
            env.DB.prepare("DELETE FROM companion_codigo WHERE tv_id = ?").bind(tvId),
            env.DB.prepare(
              "INSERT INTO companion_codigo (codigo, tv_id, conta, nome_tv, perfil_dono, escopo, expira, criado) " +
              "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
            ).bind(codigo, tvId, conta, nomeTv, perfilDono, escopoRaw, expira, t),
          ]);
          return noStore(h.json({ ok: 1, codigo, url: `${end.web}/${codigo}`, pagina: end.web, expira }));
        } catch (err) {
          const msg = `${err?.code} ${err?.message} ${err?.cause?.message}`;
          if (!/SQLITE_CONSTRAINT(?:_UNIQUE|_PRIMARYKEY)?\b|UNIQUE constraint failed/i.test(msg)) throw err;
        }
      }
      return noStore(h.erro("sem codigo livre", 503));
    }

    if (rota === "/v1/companion/parear/confirmar" && metodo === "POST") {
      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      const celId = typeof corpo?.celId === "string" ? corpo.celId : "";
      if (!ID_HEX_32.test(celId)) return noStore(h.erro("celId invalido", 400));
      if (corpo?.aceitar === undefined || corpo?.aceitar === null) {
        return noStore(h.erro("aceitar obrigatorio", 400));
      }
      const aceitar = !!(corpo.aceitar === 1 || corpo.aceitar === true);

      const { falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;

      const dev = await env.DB.prepare(
        "SELECT * FROM companion_dispositivo WHERE tv_id = ? AND cel_id = ? AND revogado = 0"
      ).bind(tvId, celId).first();
      if (!dev) return noStore(h.erro("dispositivo desconhecido", 404));

      if (aceitar) {
        await env.DB.prepare(
          "UPDATE companion_dispositivo SET estado = 'ativo', visto_em = ? WHERE tv_id = ? AND cel_id = ? AND revogado = 0"
        ).bind(t, tvId, celId).run();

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

      await env.DB.batch([
        env.DB.prepare(
          "UPDATE companion_dispositivo SET revogado = 1, estado = 'revogado', visto_em = ? WHERE tv_id = ? AND cel_id = ?"
        ).bind(t, tvId, celId),
        env.DB.prepare("DELETE FROM companion_push WHERE tv_id = ? AND cel_id = ?").bind(tvId, celId),
      ]);
      return noStore(h.json({ ok: 1, estado: "revogado" }));
    }

    if (rota === "/v1/companion/dispositivos" && metodo === "GET") {
      const tvId = url.searchParams.get("tvId") || "";
      const { falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;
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
      if (escopo === "perfil" && !(Number.isInteger(dono) && dono > 0)) return noStore(h.erro("perfil invalido", 400));
      const { falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;
      const r = await env.DB.prepare(
        "UPDATE companion_dispositivo SET escopo = ?, perfil_dono = ? " +
        "WHERE tv_id = ? AND cel_id = ? AND conta = ? AND revogado = 0 AND estado = 'ativo'"
      ).bind(escopo, escopo === "casa" ? "0" : String(dono), tvId, celId, conta).run();
      if (!r.meta?.changes) return noStore(h.erro("dispositivo desconhecido", 404));
      return noStore(h.json({ ok: 1, escopo, perfilDono: escopo === "casa" ? 0 : dono }));
    }

    if (rota === "/v1/companion/dispositivos/revogar" && metodo === "POST") {
      const tvId = typeof corpo?.tvId === "string" ? corpo.tvId : "";
      const celId = typeof corpo?.celId === "string" ? corpo.celId : "";
      if (!ID_HEX_32.test(celId)) return noStore(h.erro("celId invalido", 400));
      const { falha } = await exigirTvDaConta(env, tvId, conta, h);
      if (falha) return falha;

      await env.DB.batch([
        env.DB.prepare(
          "UPDATE companion_dispositivo SET revogado = 1, estado = 'revogado', visto_em = ? " +
          "WHERE tv_id = ? AND cel_id = ? AND conta = ?"
        ).bind(t, tvId, celId, conta),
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
    env.DB.prepare("DELETE FROM companion_codigo WHERE expira < ?").bind(t),
    env.DB.prepare(
      "DELETE FROM companion_push WHERE EXISTS (" +
      "SELECT 1 FROM companion_dispositivo d " +
      "WHERE d.tv_id = companion_push.tv_id AND d.cel_id = companion_push.cel_id " +
      "AND d.revogado = 1 AND d.visto_em < ?)"
    ).bind(limite),
    env.DB.prepare("DELETE FROM companion_dispositivo WHERE revogado = 1 AND visto_em < ?").bind(limite),
  ];
}
