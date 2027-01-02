// Motor puro da TV (Nuvio Companion), sem Cloudflare nem I/O.
// Toda invariante de seguranca, foco de teclado, escopo por perfil, pareamento
// pendente/revogado, ponte Watch Together e supressao de Web Push mora aqui,
// testavel instantaneamente em Node (teste-tv.mjs).

export const TELAS_TV = new Set([
  "home",
  "busca",
  "player",
  "serie",
  "sala",
  "grupo",
  "detalhe",
  "escolha",
  "pin",
  "infantil",
]);

export const OPS_CMD = new Set([
  "play",
  "pausa",
  "seek_rel",
  "seek",
  "legenda",
  "audio",
  "assistir",
  "salvar",
  "abrir_busca",
  "pedir_sala",
  "grupo_votar",
  "grupo_abrir_sala",
  "resenha_atualizada",
  "diario_atualizado",
]);

const LIMITES_TV = {
  cmdJanelaMs: 1000,
  cmdPorS: 15,
  textoPorS: 25,
  cofrePorS: 6,
  posTickFolgaS: 5,
};

// Por quantos segundos um chamado da TV espera o celular abrir. Mesmos prazos do
// ttl de PUSH_POR_MOTIVO (servidor/recomendacoes/src/companion.js).
const CHAMADO_TTL_S = {
  chamar_busca: 120, chamar_texto: 300, chamar_central: 120, chamar_editor: 300, chamar_grupo: 300, convite_sala: 600,
  convite_trava: 3600, chamar_resenha: 43200, chamar_diario: 43200,
};

const txt = (v, n) =>
  typeof v === "string" ? v.replace(/[\u0000-\u001f\u007f]/g, " ").slice(0, n) : "";

const bit = (v) => (v === 1 || v === true ? 1 : 0);

const num = (v, min, max, def) => (Number.isFinite(v) ? Math.min(max, Math.max(min, v)) : def);

const int = (v, min, max, def) =>
  Number.isFinite(v) ? Math.min(max, Math.max(min, Math.trunc(v))) : def;

function listaTextos(arr, maxItens, maxLen) {
  if (!Array.isArray(arr)) return [];
  const out = [];
  for (const item of arr) {
    if (out.length >= maxItens) break;
    const s = txt(item, maxLen).trim();
    if (s) out.push(s);
  }
  return out;
}

function listaPopulares(arr) {
  if (!Array.isArray(arr)) return [];
  const out = [];
  for (const item of arr) {
    if (out.length >= 6) break;
    if (!item || typeof item !== "object") continue;
    const titulo = txt(item.titulo, 120).trim();
    const imdb = typeof item.imdb === "string" && /^tt\d{1,12}$/.test(item.imdb) ? item.imdb : "";
    const poster = limparPoster(item.poster);
    if (titulo) out.push({ titulo, imdb, poster });
  }
  return out;
}

function limparPoster(v) {
  return typeof v === "string" && /^https:\/\/[^\s"'()<>\\]+$/.test(v) ? v.slice(0, 512) : "";
}

function limparCor(v) {
  return typeof v === "string" && /^[0-9a-f]{6}$/i.test(v) ? v.toLowerCase() : "";
}

// Envelope cifrado entre celular e TV (src/compcofre.h): aqui so se confere a forma.
const limparChave = (v) => (typeof v === "string" && /^[A-Za-z0-9+/]{43}=$/.test(v) ? v : "");

function limparEnvelope(m) {
  const k = limparChave(m.k);
  if (!k || typeof m.n !== "string" || !/^[A-Za-z0-9+/]{32}$/.test(m.n)) return null;
  if (typeof m.c !== "string" || m.c.length > 7600 || !/^[A-Za-z0-9+/]{24,}={0,2}$/.test(m.c)) return null;
  return { k, n: m.n, c: m.c };
}

function limparLinkLb(v) {
  if (typeof v !== "string") return "";
  const s = v.trim();
  if (s.length > 200) return "";
  if (
    /^https:\/\/letterboxd\.com\/[A-Za-z0-9_-]{1,40}\/film\/[a-z0-9-]{1,100}\/(\d{1,4}\/)?$/i.test(s) ||
    /^https:\/\/boxd\.it\/[A-Za-z0-9]{1,12}$/i.test(s)
  ) {
    return s;
  }
  return "";
}

function normPerfil(v) {
  if (Number.isInteger(v) && v >= 0) return v;
  if (typeof v === "string" && v.length > 0 && v.length <= 32) {
    return /^\d+$/.test(v) ? Number(v) : v;
  }
  return 0;
}

export function mesmoPerfil(a, b) {
  return String(normPerfil(a)) === String(normPerfil(b));
}

function estadoVazio() {
  return {
    tela: "home",
    rev: 1,
    consulta: "",
    titulo: "",
    ep: "",
    imdb: "",
    poster: "",
    tocando: 0,
    pos: 0,
    dur: 0,
    legenda: "",
    segundaLegenda: 0,
    audio: "",
    trava: 0,
    salvo: 0,
    salaId: "",
    salaCod: "",
    salaMembros: 0,
    salaMax: 0,
    grupoCod: "",
    grupoFase: "",
    grupoVencedor: "",
    grupoMembros: 0,
    grupoProntos: 0,
    resenhaImdb: "",
    resenhaNota10: 0,
    resenhaSpoiler: 0,
    resenhaLinkLb: "",
    diarioTotal: 0,
    acento: "",
    acentoTinta: "",
    acentoMarca: "",
    acentoImersivo: 0,
    chave: "",
    campoId: 0,
    campoTitulo: "",
    campoDica: "",
    campoSenha: 0,
    campoMax: 0,
    legendas: [],
    audios: [],
    recentes: [],
    populares: [],
  };
}

function limparContexto(revAtual) {
  return {
    ...estadoVazio(),
    rev: revAtual,
  };
}

export class TvLogica {
  constructor({ agora } = {}) {
    this.agora = agora || (() => Date.now());
    this.s = null;
    this.vivos = { tv: false, cels: {} };
    this.taxas = {};
  }

  // ---- persistencia e sincronia pos-hibernacao -----------------------------
  serializar() {
    return this.s;
  }

  restaurar(s) {
    this.s = s || null;
    if (this.s && !this.s.estado) this.s.estado = estadoVazio();
    if (this.s && !this.s.bloqueados) this.s.bloqueados = {};
    if (this.s && !this.s.aceitos) this.s.aceitos = {};
    if (this.s && !this.s.celulares) this.s.celulares = {};
  }

  sincronizarConexoes(attachments) {
    this.vivos = { tv: false, cels: {} };
    for (const a of attachments || []) {
      if (!a || a.morto) continue;
      if (a.papel === "tv") {
        this.vivos.tv = true;
      } else if (a.papel === "cel" && typeof a.celId === "string" && a.celId) {
        this.vivos.cels[a.celId] = { on: true, visivel: a.visivel ? 1 : 0 };
        if (this.s && this.s.celulares[a.celId] && a.pendente === 0) {
          this.s.celulares[a.celId].pendente = 0;
        }
      }
    }
  }

  tvOn() {
    return !!this.vivos.tv;
  }

  celVivo(celId) {
    return this.vivos.cels[celId] || { on: false, visivel: 0 };
  }

  restrita() {
    if (!this.s) return false;
    return !!(this.s.emEscolha || this.s.pinAtivo || this.s.inf);
  }

  telaRestrita() {
    if (!this.s) return "escolha";
    if (this.s.pinAtivo) return "pin";
    if (this.s.emEscolha) return "escolha";
    return "infantil";
  }

  celElegivel(cel) {
    if (!this.s || !cel) return false;
    if (cel.pendente || this.s.bloqueados[cel.celId]) return false;
    if (this.restrita()) return false;
    if (cel.escopo === "casa") return true;
    return mesmoPerfil(this.s.perfil, cel.perfilDono);
  }

  // A TV nao manda tiques: a posicao de agora sai da ultima recebida mais o relogio.
  posAgora() {
    const { estado: e, posEm } = this.s;
    if (!e.tocando || !posEm) return e.pos;
    const p = e.pos + Math.max(0, this.agora() - posEm) / 1000;
    return Math.floor(e.dur > 0 ? Math.min(e.dur, p) : p);
  }

  // ---- visoes / snapshots --------------------------------------------------
  snapshotPara(cel) {
    const s = this.s;
    if (!s || !cel) return null;
    if (cel.pendente) {
      return {
        t: "estado",
        status: "pendente",
        ...(cel.expira ? { expira: cel.expira } : {}),
        tvId: s.tvId,
        nomeTv: s.nomeTv,
        celId: cel.celId,
        geracao: s.geracao,
      };
    }
    if (this.restrita()) {
      const tela = this.telaRestrita();
      const perfilNome = tela === "escolha" ? "" : s.perfilNome;
      return {
        t: "estado",
        status: "restrito",
        tvId: s.tvId,
        nomeTv: s.nomeTv,
        tvOnline: this.tvOn() ? 1 : 0,
        tela,
        geracao: s.geracao,
        perfilNome,
        estado: {
          tela,
          geracao: s.geracao,
          perfilNome,
        },
      };
    }
    if (cel.escopo === "perfil" && !mesmoPerfil(s.perfil, cel.perfilDono)) {
      return {
        t: "estado",
        status: "pausado_perfil",
        tvId: s.tvId,
        nomeTv: s.nomeTv,
        tvOnline: this.tvOn() ? 1 : 0,
        tela: "pausado_perfil",
        geracao: s.geracao,
        perfilNome: s.perfilNome,
        estado: {
          tela: "pausado_perfil",
          geracao: s.geracao,
          perfilNome: s.perfilNome,
        },
      };
    }
    return {
      t: "estado",
      status: "ativo",
      tvId: s.tvId,
      nomeTv: s.nomeTv,
      tvOnline: this.tvOn() ? 1 : 0,
      tela: s.estado.tela,
      geracao: s.geracao,
      rev: s.estado.rev,
      perfil: s.perfil,
      perfilNome: s.perfilNome,
      celId: cel.celId,
      escopo: cel.escopo,
      focoTeclado: s.focoTeclado ? { celId: s.focoTeclado.celId, nome: s.focoTeclado.nome } : null,
      temFoco: !!(s.focoTeclado && s.focoTeclado.celId === cel.celId),
      estado: {
        ...s.estado,
        pos: this.posAgora(),
        legendas: s.estado.legendas.slice(),
        audios: s.estado.audios.slice(),
        recentes: s.estado.recentes.slice(),
        populares: s.estado.populares.map((p) => ({ ...p })),
      },
    };
  }

  presencaTv() {
    const s = this.s;
    const lista = [];
    let conectados = 0;
    for (const c of Object.values(s.celulares)) {
      if (this.pedidoVencido(c)) continue;
      const v = this.celVivo(c.celId);
      const on = v.on ? 1 : 0;
      if (on && !c.pendente) conectados += 1;
      lista.push({
        celId: c.celId,
        nome: c.nome,
        escopo: c.escopo,
        perfilDono: String(c.perfilDono),
        pendente: c.pendente ? 1 : 0,
        on,
        visivel: on && v.visivel ? 1 : 0,
      });
    }
    return {
      t: "presenca",
      geracao: s.geracaoTv ?? s.geracao,
      conectados,
      focoCelId: s.focoTeclado ? s.focoTeclado.celId : "",
      focoNome: s.focoTeclado ? s.focoTeclado.nome : "",
      celulares: lista,
    };
  }

  emitirSnapshots(out, apenasCelId = "") {
    if (!this.s) return;
    for (const c of Object.values(this.s.celulares)) {
      if (apenasCelId && c.celId !== apenasCelId) continue;
      if (!this.celVivo(c.celId).on) continue;
      out.envios.push({ para: "cel:" + c.celId, msg: this.snapshotPara(c) });
    }
  }

  // ---- entrada e saida -----------------------------------------------------
  inicializarBase(b) {
    this.s = {
      tvId: b.tvId,
      conta: b.conta,
      nomeTv: txt(b.nomeTv, 64) || "TV",
      geracao: Number.isInteger(b.geracao) && b.geracao >= 1 ? b.geracao : 1,
      perfil: normPerfil(b.perfil),
      perfilNome: txt(b.perfilNome, 64),
      inf: bit(b.inf),
      pinAtivo: 0,
      emEscolha: 0,
      estado: estadoVazio(),
      focoTeclado: null,
      bloqueados: {},
      aceitos: {},
      celulares: {},
    };
  }

  conectar(b, extras = {}) {
    const out = { envios: [], fechar: [] };
    if (!b || (b.tipo !== "tv" && b.tipo !== "cel")) {
      return { ok: false, codigo: 4401, motivo: "bilhete", ...out };
    }
    const reconectou = !!this.s;
    if (!this.s) this.inicializarBase(b);
    const s = this.s;
    if (b.tvId !== s.tvId || b.conta !== s.conta) {
      return { ok: false, codigo: 4403, motivo: "conta", ...out };
    }

    if (b.tipo === "tv") {
      if (this.vivos.tv) out.fechar.push({ para: "tv", codigo: 4001, motivo: "substituido" });
      this.vivos.tv = true;
      if (typeof b.nomeTv === "string" && b.nomeTv) s.nomeTv = txt(b.nomeTv, 64);
      // A TV volta a 1 ao reiniciar. O celular precisa de uma geracao nova
      // para que pedidos da conexao anterior continuem invalidos.
      s.geracaoTv = Number.isInteger(b.geracao) && b.geracao > 0 ? b.geracao : 1;
      s.geracao = Math.max(s.geracao + (reconectou ? 1 : 0), s.geracaoTv);
      if (reconectou) {
        s.focoTeclado = null;
        s.estado = limparContexto(s.estado.rev + 1);
      }
      if (b.perfil !== undefined || b.perfilNome !== undefined || b.inf !== undefined) {
        const nextPerfil = b.perfil !== undefined ? normPerfil(b.perfil) : s.perfil;
        const nextInf = b.inf !== undefined ? bit(b.inf) : s.inf;
        const perfilMudou = !mesmoPerfil(nextPerfil, s.perfil);
        const infMudou = nextInf !== s.inf;
        s.perfil = nextPerfil;
        if (b.perfilNome !== undefined) s.perfilNome = txt(b.perfilNome, 64);
        s.inf = nextInf;
        if (perfilMudou || infMudou) s.focoTeclado = null;
        if (this.restrita()) s.estado = limparContexto(s.estado.rev + 1);
      }
      out.envios.push({ para: "tv", msg: this.presencaTv() });
      for (const c of Object.values(s.celulares)) {
        if (this.pedidoVencido(c)) {
          this.vencerPedido(c, out);
          continue;
        }
        if (c.pendente && this.celVivo(c.celId).on) {
          out.envios.push({
            para: "tv",
            msg: {
              t: "parear_pendente",
              ...(c.expira ? { expira: c.expira } : {}),
              ...(c.parReqId ? { parReqId: c.parReqId } : {}),
              celId: c.celId,
              nome: c.nome,
              escopo: c.escopo,
              perfilDono: String(c.perfilDono),
            },
          });
        }
      }
      this.emitirSnapshots(out);
      return { ok: true, cx: { papel: "tv", tvId: s.tvId, conta: s.conta }, ...out };
    }

    // Conexao de celular
    const celId = b.celId;
    if (s.bloqueados[celId]) {
      return { ok: false, codigo: 4403, motivo: "revogado", ...out };
    }
    const ja = s.celulares[celId];
    if (this.pedidoVencido(b)) return { ok: false, codigo: 4403, motivo: "expirado", ...out };
    if (this.celVivo(celId).on) {
      out.fechar.push({ para: "cel:" + celId, codigo: 4001, motivo: "substituido" });
    }
    const pendente = b.pendente === 1 && !s.aceitos[celId] && (!ja || ja.pendente) ? 1 : 0;
    const cel = (s.celulares[celId] = {
      celId,
      nome: txt(b.nome, 64) || (ja && ja.nome) || "Celular",
      escopo: b.escopo === "casa" ? "casa" : "perfil",
      perfilDono: b.perfilDono !== undefined ? normPerfil(b.perfilDono) : ja ? ja.perfilDono : 0,
      pendente,
      ...(pendente && b.expira ? { expira: b.expira } : {}),
      ...(pendente && b.parReqId ? { parReqId: b.parReqId } : {}),
    });
    if (!pendente) s.aceitos[celId] = 1;
    const visivel = extras.visivel ? 1 : 0;
    this.vivos.cels[celId] = { on: true, visivel };

    out.envios.push({ para: "cel:" + celId, msg: this.snapshotPara(cel) });
    if (this.vivos.tv) {
      if (cel.pendente) {
        out.envios.push({
          para: "tv",
          msg: {
            t: "parear_pendente",
            ...(cel.expira ? { expira: cel.expira } : {}),
            ...(cel.parReqId ? { parReqId: cel.parReqId } : {}),
            celId: cel.celId,
            nome: cel.nome,
            escopo: cel.escopo,
            perfilDono: String(cel.perfilDono),
          },
        });
      }
      out.envios.push({ para: "tv", msg: this.presencaTv() });
    }
    return {
      ok: true,
      cx: {
        papel: "cel",
        tvId: s.tvId,
        conta: s.conta,
        celId: cel.celId,
        escopo: cel.escopo,
        perfilDono: String(cel.perfilDono),
        nome: cel.nome,
        pendente: cel.pendente,
        visivel,
      },
      ...out,
    };
  }

  desconectar(cx) {
    const out = { envios: [], fechar: [] };
    if (!this.s || !cx) return out;
    const s = this.s;
    if (cx.papel === "tv") {
      this.vivos.tv = false;
      s.focoTeclado = null;
      this.emitirSnapshots(out);
      return out;
    }
    if (cx.papel === "cel" && cx.celId) {
      this.vivos.cels[cx.celId] = { on: false, visivel: 0 };
      if (s.focoTeclado && s.focoTeclado.celId === cx.celId) {
        s.focoTeclado = null;
        this.emitirSnapshots(out);
      }
      if (this.vivos.tv) out.envios.push({ para: "tv", msg: this.presencaTv() });
    }
    return out;
  }

  // ---- mensagens -----------------------------------------------------------
  mensagem(cx, m) {
    const out = { envios: [], fechar: [] };
    if (!this.s || !cx || !m || typeof m.t !== "string") return out;
    const t = this.agora();

    if (m.t === "ping") {
      const dest = cx.papel === "tv" ? "tv" : "cel:" + cx.celId;
      out.envios.push({ para: dest, msg: { t: "pong", c: Number.isFinite(m.c) ? m.c : 0, s: t } });
      return out;
    }

    if (cx.papel === "tv") {
      switch (m.t) {
        case "estado":
          this.atualizarEstado(m, out);
          break;
        case "parear_decisao":
          this.parearDecisao(m, out);
          break;
        case "revogar":
          this.revogarCel(m.celId, out);
          break;
        case "escopo":
          this.escopoCel(m, out);
          break;
        case "sala_bilhete":
          this.enviarBilheteSala(m, out);
          break;
        case "chamar_celular":
          this.chamarCelular(m, out);
          break;
        case "cofre":
          this.cofreTv(m, out);
          break;
        default:
          break;
      }
      return out;
    }

    if (cx.papel === "cel") {
      const cel = this.s.celulares[cx.celId];
      if (!cel || this.s.bloqueados[cx.celId]) return out;

      if (m.t === "visivel") {
        const v = m.v === 1 || m.v === true ? 1 : 0;
        const atual = this.celVivo(cx.celId);
        this.vivos.cels[cx.celId] = { on: atual.on, visivel: v };
        if (v && !atual.visivel) this.reenviarChamados(cel, out);
        if (this.vivos.tv) out.envios.push({ para: "tv", msg: this.presencaTv() });
        return out;
      }

      if (m.t === "desconectar") {
        this.revogarCel(cx.celId, out);
        return out;
      }

      if (m.t === "chamado_aberto") {
        this.abrirChamado(cel, m, out);
        return out;
      }

      if (m.t === "assumir_foco" || m.t === "texto" || m.t === "cmd" || m.t === "cofre") {
        if (!this.verificarPermissaoCel(cel, m, out)) return out;
        if (m.t === "assumir_foco") this.assumirFoco(cel, m, out);
        else if (m.t === "texto") this.textoCel(cel, m, out, t);
        else if (m.t === "cmd") this.cmdCel(cel, m, out, t);
        else if (m.t === "cofre") this.cofreCel(cel, m, out, t);
      }
    }
    return out;
  }

  verificarPermissaoCel(cel, m, out) {
    const s = this.s;
    if (cel.pendente) {
      out.envios.push({ para: "cel:" + cel.celId, msg: { t: "recusado", motivo: "pendente", geracao: s.geracao } });
      out.envios.push({ para: "cel:" + cel.celId, msg: this.snapshotPara(cel) });
      return false;
    }
    if (this.restrita()) {
      out.envios.push({
        para: "cel:" + cel.celId,
        msg: { t: "recusado", motivo: this.telaRestrita(), geracao: s.geracao },
      });
      out.envios.push({ para: "cel:" + cel.celId, msg: this.snapshotPara(cel) });
      return false;
    }
    if (cel.escopo === "perfil" && !mesmoPerfil(s.perfil, cel.perfilDono)) {
      out.envios.push({ para: "cel:" + cel.celId, msg: { t: "recusado", motivo: "perfil", geracao: s.geracao } });
      out.envios.push({ para: "cel:" + cel.celId, msg: this.snapshotPara(cel) });
      return false;
    }
    const buscaComTexto = m.t === "cmd" && m.op === "abrir_busca" && m.valor;
    if ((m.t === "texto" || m.t === "cofre" || buscaComTexto) && m.geracao !== s.geracao) {
      out.envios.push({ para: "cel:" + cel.celId, msg: { t: "recusado", motivo: "geracao", geracao: s.geracao } });
      out.envios.push({ para: "cel:" + cel.celId, msg: this.snapshotPara(cel) });
      return false;
    }
    if ((m.t === "cmd" || m.t === "assumir_foco") && m.geracao !== undefined && m.geracao !== s.geracao) {
      out.envios.push({ para: "cel:" + cel.celId, msg: { t: "recusado", motivo: "geracao", geracao: s.geracao } });
      out.envios.push({ para: "cel:" + cel.celId, msg: this.snapshotPara(cel) });
      return false;
    }
    return true;
  }

  atualizarEstado(m, out) {
    const s = this.s;
    const src = m.estado && typeof m.estado === "object" ? { ...m, ...m.estado } : m;
    const prevPerfil = s.perfil;
    const prevPerfilNome = s.perfilNome;
    const prevInf = s.inf;
    const prevPin = s.pinAtivo;
    const prevEscolha = s.emEscolha;
    const prevRestrito = this.restrita();
    const prevNomeTv = s.nomeTv;
    const prevEstado = s.estado;

    const nextPerfil = src.perfil !== undefined ? normPerfil(src.perfil) : s.perfil;
    const nextPerfilNome = src.perfilNome !== undefined ? txt(src.perfilNome, 64) : s.perfilNome;
    const nextNomeTv = typeof src.nomeTv === "string" && src.nomeTv ? txt(src.nomeTv, 64) : s.nomeTv;

    let nextTela = typeof src.tela === "string" && TELAS_TV.has(src.tela) ? src.tela : prevEstado.tela;
    let nextInf = src.inf !== undefined ? bit(src.inf) : s.inf;
    let nextPin = src.pinAtivo !== undefined ? bit(src.pinAtivo) : s.pinAtivo;
    let nextEscolha = src.emEscolha !== undefined ? bit(src.emEscolha) : s.emEscolha;

    // Se a TV mandou tela="pin"|"escolha"|"infantil" explicitamente sem repetir flag, garante coerencia.
    if (src.tela === "pin" && src.pinAtivo === undefined) nextPin = 1;
    if (src.tela === "escolha" && src.emEscolha === undefined) nextEscolha = 1;
    if (src.tela === "infantil" && src.inf === undefined) nextInf = 1;

    const nextRestrito = !!(nextEscolha || nextPin || nextInf);
    const restritoMudou =
      nextEscolha !== prevEscolha || nextPin !== prevPin || nextInf !== prevInf || (nextRestrito && !prevRestrito);
    const perfilMudou = !mesmoPerfil(nextPerfil, prevPerfil);

    const anteriorTv = s.geracaoTv ?? s.geracao;
    const trocou = restritoMudou || perfilMudou;
    const atualTv = Number.isInteger(src.geracao) && src.geracao > 0
      ? src.geracao : anteriorTv + (trocou ? 1 : 0);
    const nextGeracao = s.geracao + Math.max(trocou ? 1 : 0, atualTv - anteriorTv);
    s.geracaoTv = atualTv;

    if (restritoMudou || perfilMudou) {
      s.focoTeclado = null;
    } else if (prevEstado.tela === "busca" && nextTela !== "busca") {
      s.focoTeclado = null;
    }

    if (nextRestrito) {
      const telaRestrita = nextPin ? "pin" : nextEscolha ? "escolha" : "infantil";
      const nadaMudou =
        !restritoMudou &&
        !perfilMudou &&
        nextGeracao === s.geracao &&
        nextPerfilNome === prevPerfilNome &&
        nextNomeTv === prevNomeTv &&
        prevEstado.tela === telaRestrita &&
        !prevEstado.consulta &&
        !prevEstado.titulo &&
        !prevEstado.grupoCod &&
        !prevEstado.grupoVencedor &&
        !prevEstado.resenhaImdb &&
        !prevEstado.diarioTotal;
      if (nadaMudou) return;

      s.geracao = nextGeracao;
      s.perfil = nextPerfil;
      s.perfilNome = nextPerfilNome;
      s.nomeTv = nextNomeTv;
      s.inf = nextInf;
      s.pinAtivo = nextPin;
      s.emEscolha = nextEscolha;
      s.estado = { ...limparContexto(prevEstado.rev + 1), tela: telaRestrita };
      this.emitirSnapshots(out);
      if (this.vivos.tv) out.envios.push({ para: "tv", msg: this.presencaTv() });
      return;
    }

    const nextConsulta = src.consulta !== undefined ? txt(src.consulta, 120) : prevEstado.consulta;
    const nextTitulo = src.titulo !== undefined ? txt(src.titulo, 120) : prevEstado.titulo;
    const nextEp = src.ep !== undefined ? txt(src.ep, 80) : prevEstado.ep;
    const nextImdb = src.imdb !== undefined ? txt(src.imdb, 32) : prevEstado.imdb;
    const nextPoster = src.poster !== undefined ? limparPoster(src.poster) : prevEstado.poster;
    const nextTocando = src.tocando !== undefined ? bit(src.tocando) : prevEstado.tocando;
    const nextPos = src.pos !== undefined ? num(src.pos, 0, 86400, prevEstado.pos) : prevEstado.pos;
    const nextDur = src.dur !== undefined ? num(src.dur, 0, 86400, prevEstado.dur) : prevEstado.dur;
    const nextLegenda = src.legenda !== undefined ? txt(src.legenda, 48) : prevEstado.legenda;
    // Somente o modo da faixa. As falas e a escolha de traduzi-las ficam na TV.
    const mesmoVideo = prevEstado.tela === "player" && !perfilMudou &&
      nextImdb === prevEstado.imdb && nextEp === prevEstado.ep && nextTitulo === prevEstado.titulo;
    const modo = src.segundaLegenda === undefined && mesmoVideo ? prevEstado.segundaLegenda : src.segundaLegenda;
    // TVs anteriores à 2.1 não anunciam a faixa. Zero significa que a TV
    // sabe configurá-la e ela está desligada. Sem o campo, o celular não
    // oferece instruções de um menu inexistente, nem após pacotes de posição.
    const semSuporte = src.segundaLegenda === undefined &&
      (prevEstado.tela !== "player" || prevEstado.segundaLegenda === undefined);
    const nextSegundaLegenda = nextTela !== "player" ? 0 : semSuporte ? undefined :
      (modo === 1 || modo === 2) ? modo : 0;
    const nextAudio = src.audio !== undefined ? txt(src.audio, 48) : prevEstado.audio;
    const nextTrava = src.trava !== undefined ? bit(src.trava) : prevEstado.trava;
    const nextSalvo = src.salvo !== undefined ? bit(src.salvo) : prevEstado.salvo;
    const nextSalaId = src.salaId !== undefined ? txt(src.salaId, 64) : prevEstado.salaId;
    const nextSalaCod = src.salaCod !== undefined ? txt(src.salaCod, 16) : prevEstado.salaCod;
    const nextSalaMembros =
      src.salaMembros !== undefined ? int(src.salaMembros, 0, 32, prevEstado.salaMembros) : prevEstado.salaMembros;
    const nextSalaMax = src.salaMax !== undefined ? int(src.salaMax, 0, 32, prevEstado.salaMax) : prevEstado.salaMax;
    const nextGrupoCod = src.grupoCod !== undefined ? txt(src.grupoCod, 16) : prevEstado.grupoCod;
    const nextGrupoFase = src.grupoFase !== undefined ? txt(src.grupoFase, 16) : prevEstado.grupoFase;
    const nextGrupoVencedor =
      src.grupoVencedor !== undefined ? txt(src.grupoVencedor, 128) : prevEstado.grupoVencedor;
    const nextGrupoMembros =
      src.grupoMembros !== undefined ? int(src.grupoMembros, 0, 32, prevEstado.grupoMembros) : prevEstado.grupoMembros;
    const nextGrupoProntos =
      src.grupoProntos !== undefined ? int(src.grupoProntos, 0, 32, prevEstado.grupoProntos) : prevEstado.grupoProntos;
    const nextResenhaImdb = src.resenhaImdb !== undefined ? txt(src.resenhaImdb, 32) : prevEstado.resenhaImdb;
    const nextResenhaNota10 =
      src.resenhaNota10 !== undefined ? int(src.resenhaNota10, 0, 10, prevEstado.resenhaNota10) : prevEstado.resenhaNota10;
    const nextResenhaSpoiler =
      src.resenhaSpoiler !== undefined ? bit(src.resenhaSpoiler) : prevEstado.resenhaSpoiler;
    const nextResenhaLinkLb =
      src.resenhaLinkLb !== undefined ? limparLinkLb(src.resenhaLinkLb) : prevEstado.resenhaLinkLb;
    const nextDiarioTotal =
      src.diarioTotal !== undefined ? int(src.diarioTotal, 0, 1000000, prevEstado.diarioTotal) : prevEstado.diarioTotal;
    // Cor de destaque do perfil. TV antiga nao manda: fica a que havia, menos
    // quando o perfil muda, porque a cor era da outra pessoa.
    const completa = limparCor(src.acento) && limparCor(src.acentoTinta) && limparCor(src.acentoMarca);
    const cor = (c) => completa ? limparCor(src[c]) : perfilMudou ? "" : prevEstado[c] || "";
    const nextAcento = cor("acento");
    const nextAcentoTinta = cor("acentoTinta");
    const nextAcentoMarca = cor("acentoMarca");
    // A cor anterior pode continuar no botao enquanto a proxima carrega,
    // mas nao vale como paleta confirmada do novo video.
    const trocarArte = perfilMudou || (nextTela === "player" && !mesmoVideo);
    const nextImersivo = completa ? bit(src.acentoImersivo) : trocarArte ? 0 : prevEstado.acentoImersivo || 0;
    // Chave publica da TV e o campo de texto aberto nela. Nunca o valor do campo.
    const nextChave = src.chave !== undefined ? limparChave(src.chave) : prevEstado.chave || "";
    const nextCampoId = src.campoId !== undefined ? int(src.campoId, 0, 2147483647, 0) : prevEstado.campoId || 0;
    const doCampo = (c, limpa, vazio) =>
      !nextCampoId ? vazio : src[c] !== undefined ? limpa(src[c]) : prevEstado[c] || vazio;
    const nextCampoTitulo = doCampo("campoTitulo", (v) => txt(v, 96), "");
    const nextCampoDica = doCampo("campoDica", (v) => txt(v, 160), "");
    const nextCampoSenha = doCampo("campoSenha", bit, 0);
    const nextCampoMax = doCampo("campoMax", (v) => int(v, 0, 4096, 0), 0);
    const nextLegendas =
      src.legendas !== undefined ? listaTextos(src.legendas, 20, 48) : prevEstado.legendas;
    const nextAudios = src.audios !== undefined ? listaTextos(src.audios, 20, 48) : prevEstado.audios;
    const nextRecentes =
      src.recentes !== undefined ? listaTextos(src.recentes, 8, 60) : prevEstado.recentes;
    const nextPopulares =
      src.populares !== undefined ? listaPopulares(src.populares) : prevEstado.populares;

    const discretoMudou =
      restritoMudou ||
      perfilMudou ||
      nextGeracao !== s.geracao ||
      nextPerfilNome !== prevPerfilNome ||
      nextNomeTv !== prevNomeTv ||
      nextTela !== prevEstado.tela ||
      nextConsulta !== prevEstado.consulta ||
      nextTitulo !== prevEstado.titulo ||
      nextEp !== prevEstado.ep ||
      nextImdb !== prevEstado.imdb ||
      nextPoster !== prevEstado.poster ||
      nextTocando !== prevEstado.tocando ||
      nextDur !== prevEstado.dur ||
      nextLegenda !== prevEstado.legenda ||
      nextSegundaLegenda !== prevEstado.segundaLegenda ||
      nextAudio !== prevEstado.audio ||
      nextTrava !== prevEstado.trava ||
      nextSalvo !== prevEstado.salvo ||
      nextSalaId !== prevEstado.salaId ||
      nextSalaCod !== prevEstado.salaCod ||
      nextSalaMembros !== prevEstado.salaMembros ||
      nextSalaMax !== prevEstado.salaMax ||
      nextGrupoCod !== prevEstado.grupoCod ||
      nextGrupoFase !== prevEstado.grupoFase ||
      nextGrupoVencedor !== prevEstado.grupoVencedor ||
      nextGrupoMembros !== prevEstado.grupoMembros ||
      nextGrupoProntos !== prevEstado.grupoProntos ||
      nextResenhaImdb !== prevEstado.resenhaImdb ||
      nextResenhaNota10 !== prevEstado.resenhaNota10 ||
      nextResenhaSpoiler !== prevEstado.resenhaSpoiler ||
      nextResenhaLinkLb !== prevEstado.resenhaLinkLb ||
      nextDiarioTotal !== prevEstado.diarioTotal ||
      nextAcento !== (prevEstado.acento || "") ||
      nextAcentoTinta !== (prevEstado.acentoTinta || "") ||
      nextAcentoMarca !== (prevEstado.acentoMarca || "") ||
      nextImersivo !== (prevEstado.acentoImersivo || 0) ||
      nextChave !== (prevEstado.chave || "") ||
      nextCampoId !== (prevEstado.campoId || 0) ||
      nextCampoTitulo !== (prevEstado.campoTitulo || "") ||
      nextCampoDica !== (prevEstado.campoDica || "") ||
      nextCampoSenha !== (prevEstado.campoSenha || 0) ||
      nextCampoMax !== (prevEstado.campoMax || 0) ||
      JSON.stringify(nextLegendas) !== JSON.stringify(prevEstado.legendas) ||
      JSON.stringify(nextAudios) !== JSON.stringify(prevEstado.audios) ||
      JSON.stringify(nextRecentes) !== JSON.stringify(prevEstado.recentes) ||
      JSON.stringify(nextPopulares) !== JSON.stringify(prevEstado.populares);

    const posTick =
      nextTocando === 1 &&
      prevEstado.tocando === 1 &&
      Math.abs(nextPos - this.posAgora()) <= LIMITES_TV.posTickFolgaS;
    const posMudouRelevante = !posTick && nextPos !== this.posAgora();
    const revSubiu = Number.isInteger(src.rev) && src.rev > prevEstado.rev;

    // Custo zero de ticks: mudanca pequena de `pos` enquanto tocando nao grava nem emite.
    if (!discretoMudou && !posMudouRelevante && !revSubiu) return;

    s.geracao = nextGeracao;
    s.perfil = nextPerfil;
    s.perfilNome = nextPerfilNome;
    s.nomeTv = nextNomeTv;
    s.inf = nextInf;
    s.pinAtivo = nextPin;
    s.emEscolha = nextEscolha;
    s.posEm = this.agora();
    const nextRev = revSubiu ? src.rev : prevEstado.rev + 1;
    s.estado = {
      tela: nextTela,
      rev: nextRev,
      consulta: nextConsulta,
      titulo: nextTitulo,
      ep: nextEp,
      imdb: nextImdb,
      poster: nextPoster,
      tocando: nextTocando,
      pos: nextPos,
      dur: nextDur,
      legenda: nextLegenda,
      segundaLegenda: nextSegundaLegenda,
      audio: nextAudio,
      trava: nextTrava,
      salvo: nextSalvo,
      salaId: nextSalaId,
      salaCod: nextSalaCod,
      salaMembros: nextSalaMembros,
      salaMax: nextSalaMax,
      grupoCod: nextGrupoCod,
      grupoFase: nextGrupoFase,
      grupoVencedor: nextGrupoVencedor,
      grupoMembros: nextGrupoMembros,
      grupoProntos: nextGrupoProntos,
      resenhaImdb: nextResenhaImdb,
      resenhaNota10: nextResenhaNota10,
      resenhaSpoiler: nextResenhaSpoiler,
      resenhaLinkLb: nextResenhaLinkLb,
      diarioTotal: nextDiarioTotal,
      acento: nextAcento,
      acentoTinta: nextAcentoTinta,
      acentoMarca: nextAcentoMarca,
      acentoImersivo: nextImersivo,
      chave: nextChave,
      campoId: nextCampoId,
      campoTitulo: nextCampoTitulo,
      campoDica: nextCampoDica,
      campoSenha: nextCampoSenha,
      campoMax: nextCampoMax,
      legendas: nextLegendas,
      audios: nextAudios,
      recentes: nextRecentes,
      populares: nextPopulares,
    };
    this.emitirSnapshots(out);
    if ((restritoMudou || perfilMudou) && this.vivos.tv) {
      out.envios.push({ para: "tv", msg: this.presencaTv() });
    }
  }

  pedidoVencido(cel) {
    return !!(cel.pendente && cel.expira && cel.expira <= Math.floor(this.agora() / 1000));
  }

  vencerPedido(cel, out) {
    // A confirmação REST pode ter chegado no limite do prazo. Exigir uma
    // sessão nova sem bloquear o aparelho que já tiver um bilhete ativo.
    const para = "cel:" + cel.celId;
    if (this.celVivo(cel.celId).on) out.fechar.push({ para, codigo: 4002, motivo: "expirado" });
    delete this.s.celulares[cel.celId];
    delete this.vivos.cels[cel.celId];
  }

  parearDecisao(m, out) {
    const s = this.s;
    const celId = typeof m.celId === "string" ? m.celId : "";
    if (!celId) return;
    const aceitar = m.aceitar === 1 || m.aceitar === true;
    const cel = s.celulares[celId];
    if (!cel || !cel.pendente) return;
    if (this.pedidoVencido(cel)) {
      this.vencerPedido(cel, out);
      if (this.vivos.tv) out.envios.push({ para: "tv", msg: this.presencaTv() });
      return;
    }
    if (aceitar) {
      s.aceitos[celId] = 1;
      delete s.bloqueados[celId];
      if (cel) {
        cel.pendente = 0;
        delete cel.expira;
        delete cel.parReqId;
        if (this.celVivo(celId).on) {
          out.envios.push({ para: "cel:" + celId, msg: { t: "parear_aceito", tvId: s.tvId, celId } });
          out.envios.push({ para: "cel:" + celId, msg: this.snapshotPara(cel) });
        }
      }
      if (this.vivos.tv) out.envios.push({ para: "tv", msg: this.presencaTv() });
      return;
    }

    s.bloqueados[celId] = 1;
    delete s.aceitos[celId];
    if (s.focoTeclado && s.focoTeclado.celId === celId) s.focoTeclado = null;
    if (this.celVivo(celId).on) {
      out.envios.push({ para: "cel:" + celId, msg: { t: "recusado", motivo: "recusado_tv" } });
    }
    out.fechar.push({ para: "cel:" + celId, codigo: 4403, motivo: "recusado" });
    delete s.celulares[celId];
    delete this.vivos.cels[celId];
    if (this.vivos.tv) out.envios.push({ para: "tv", msg: this.presencaTv() });
  }

  // A TV mudou quem usa o aparelho. O snapshot novo ja sai com o que ele pode ver.
  escopoCel(m, out) {
    const s = this.s;
    const cel = typeof m.celId === "string" ? s.celulares[m.celId] : null;
    if (!cel || cel.pendente || (m.escopo !== "casa" && m.escopo !== "perfil")) return;
    cel.escopo = m.escopo;
    // No intervalo entre o POST e a resposta, a TV pode ter mudado de perfil.
    // O dono confirmado no servidor prevalece sobre o perfil atual da tela.
    if (m.perfilDono !== undefined && Number.isInteger(Number(m.perfilDono)) &&
        Number(m.perfilDono) >= 1 && Number(m.perfilDono) <= 32) cel.perfilDono = normPerfil(m.perfilDono);
    else if (m.escopo === "perfil") cel.perfilDono = s.perfil;
    if (s.focoTeclado && s.focoTeclado.celId === cel.celId && !this.celElegivel(cel)) s.focoTeclado = null;
    this.emitirSnapshots(out);
    if (this.vivos.tv) out.envios.push({ para: "tv", msg: this.presencaTv() });
  }

  revogarCel(celId, out) {
    const s = this.s;
    if (typeof celId !== "string" || !celId) return;
    s.bloqueados[celId] = 1;
    delete s.aceitos[celId];
    const eraFoco = s.focoTeclado && s.focoTeclado.celId === celId;
    if (eraFoco) s.focoTeclado = null;
    if (this.celVivo(celId).on) {
      out.envios.push({ para: "cel:" + celId, msg: { t: "recusado", motivo: "revogado" } });
    }
    out.fechar.push({ para: "cel:" + celId, codigo: 4403, motivo: "revogado" });
    delete s.celulares[celId];
    delete this.vivos.cels[celId];
    if (eraFoco) this.emitirSnapshots(out);
    if (this.vivos.tv) out.envios.push({ para: "tv", msg: this.presencaTv() });
  }

  assumirFoco(cel, _m, out) {
    const s = this.s;
    if (s.focoTeclado && s.focoTeclado.celId === cel.celId) {
      out.envios.push({ para: "cel:" + cel.celId, msg: this.snapshotPara(cel) });
      return;
    }
    s.focoTeclado = { celId: cel.celId, nome: cel.nome };
    this.emitirSnapshots(out);
    if (this.vivos.tv) out.envios.push({ para: "tv", msg: this.presencaTv() });
  }

  podeTaxa(celId, chave, max, t) {
    const k = celId + ":" + chave;
    const arr = (this.taxas[k] || []).filter((x) => t - x < LIMITES_TV.cmdJanelaMs);
    if (arr.length >= max) {
      this.taxas[k] = arr;
      return false;
    }
    arr.push(t);
    this.taxas[k] = arr;
    return true;
  }

  textoCel(cel, m, out, t) {
    const s = this.s;
    if (!this.podeTaxa(cel.celId, "txt", LIMITES_TV.textoPorS, t)) {
      out.envios.push({ para: "cel:" + cel.celId, msg: { t: "recusado", motivo: "rapido", geracao: s.geracao } });
      return;
    }
    let atribuiu = false;
    if (!s.focoTeclado) {
      s.focoTeclado = { celId: cel.celId, nome: cel.nome };
      atribuiu = true;
    } else if (s.focoTeclado.celId !== cel.celId) {
      out.envios.push({
        para: "cel:" + cel.celId,
        msg: { t: "recusado", motivo: "sem_foco", geracao: s.geracao, focoTeclado: s.focoTeclado },
      });
      out.envios.push({ para: "cel:" + cel.celId, msg: this.snapshotPara(cel) });
      return;
    }
    const q = txt(m.q ?? "", 120);
    if (s.estado.tela === "busca") {
      s.estado.consulta = q;
      s.estado.rev += 1;
    }
    if (this.vivos.tv) {
      out.envios.push({
        para: "tv",
        msg: { t: "busca_texto", geracao: s.geracaoTv ?? s.geracao, celId: cel.celId, celNome: cel.nome, q },
      });
      if (atribuiu) out.envios.push({ para: "tv", msg: this.presencaTv() });
    }
    if (atribuiu) this.emitirSnapshots(out);
  }

  cmdCel(cel, m, out, t) {
    const s = this.s;
    if (typeof m.op !== "string" || !OPS_CMD.has(m.op)) return;
    if (!this.podeTaxa(cel.celId, "cmd", LIMITES_TV.cmdPorS, t)) {
      out.envios.push({ para: "cel:" + cel.celId, msg: { t: "recusado", motivo: "rapido", geracao: s.geracao } });
      return;
    }
    const cmd = {
      t: "cmd",
      geracao: s.geracaoTv ?? s.geracao,
      celId: cel.celId,
      celNome: cel.nome,
      op: m.op,
    };
    if (m.op === "seek_rel") {
      if (!Number.isFinite(m.delta)) return;
      cmd.delta = int(m.delta, -3600, 3600, 0);
    } else if (m.op === "seek") {
      if (!Number.isFinite(m.pos)) return;
      cmd.pos = num(m.pos, 0, 86400, 0);
    } else if (m.op === "abrir_busca" && m.valor) {
      if (s.focoTeclado && s.focoTeclado.celId !== cel.celId) {
        out.envios.push({ para: "cel:" + cel.celId, msg: { t: "recusado", motivo: "sem_foco", geracao: s.geracao, focoTeclado: s.focoTeclado } });
        out.envios.push({ para: "cel:" + cel.celId, msg: this.snapshotPara(cel) });
        return;
      }
      cmd.valor = txt(m.valor, 120).trim();
      if (!cmd.valor) return;
    } else if (m.op === "legenda" || m.op === "audio") {
      cmd.valor = txt(m.valor, 48);
    } else if (m.op === "assistir" || m.op === "salvar") {
      if (typeof m.imdb === "string" && m.imdb) cmd.imdb = txt(m.imdb, 32);
    } else if (m.op === "pedir_sala") {
      if (typeof m.salaId === "string" && m.salaId) cmd.salaId = txt(m.salaId, 64);
    } else if (m.op === "grupo_votar") {
      if (typeof m.codigo === "string" && m.codigo) cmd.codigo = txt(m.codigo, 16);
      if (typeof m.cartaId === "string" && m.cartaId) cmd.cartaId = txt(m.cartaId, 64);
      if (typeof m.imdb === "string" && m.imdb) cmd.imdb = txt(m.imdb, 32);
      if (Number.isFinite(m.voto)) cmd.voto = int(m.voto, -1, 2, 0);
      else if (typeof m.voto === "string" && m.voto) cmd.voto = txt(m.voto, 16);
      if (typeof m.valor === "string" && m.valor) cmd.valor = txt(m.valor, 64);
    } else if (m.op === "grupo_abrir_sala") {
      if (typeof m.imdb === "string" && m.imdb) cmd.imdb = txt(m.imdb, 32);
      if (typeof m.titulo === "string" && m.titulo) cmd.titulo = txt(m.titulo, 128);
      if (typeof m.codigo === "string" && m.codigo) cmd.codigo = txt(m.codigo, 16);
      if (typeof m.valor === "string" && m.valor) cmd.valor = txt(m.valor, 128);
    } else if (m.op === "resenha_atualizada") {
      if (typeof m.imdb === "string" && m.imdb) cmd.imdb = txt(m.imdb, 32);
      if (Number.isFinite(m.nota10)) cmd.nota10 = int(m.nota10, 0, 10, 0);
      if (m.spoiler !== undefined) cmd.spoiler = bit(m.spoiler);
      if (m.visivel !== undefined) cmd.visivel = bit(m.visivel);
      if (m.amei !== undefined) cmd.amei = bit(m.amei);
      if (typeof m.linkLb === "string") {
        const limpo = limparLinkLb(m.linkLb);
        if (limpo) cmd.linkLb = limpo;
      }
      if (typeof m.valor === "string" && m.valor) cmd.valor = txt(m.valor, 160);
    } else if (m.op === "diario_atualizado") {
      if (Number.isFinite(m.total)) cmd.total = int(m.total, 0, 1000000, 0);
      if (Number.isFinite(m.casadas)) cmd.casadas = int(m.casadas, 0, 1000000, 0);
      if (Number.isFinite(m.pendentes)) cmd.pendentes = int(m.pendentes, 0, 1000000, 0);
      if (typeof m.valor === "string" && m.valor) cmd.valor = txt(m.valor, 160);
    }
    if (this.vivos.tv) out.envios.push({ para: "tv", msg: cmd });
  }

  // Cifrado de ponta a ponta: o servidor confere quem manda e repassa, sem ler nem guardar.
  cofreCel(cel, m, out, t) {
    const env = limparEnvelope(m);
    if (!env) return;
    if (!this.vivos.tv || !this.podeTaxa(cel.celId, "cofre", LIMITES_TV.cofrePorS, t)) {
      const motivo = this.vivos.tv ? "rapido" : "tv_off";
      out.envios.push({ para: "cel:" + cel.celId, msg: { t: "recusado", motivo, geracao: this.s.geracao } });
      return;
    }
    out.envios.push({
      para: "tv",
      msg: { t: "cofre", geracao: this.s.geracaoTv ?? this.s.geracao, celId: cel.celId, celNome: cel.nome, ...env },
    });
  }

  cofreTv(m, out) {
    const env = limparEnvelope(m);
    const cel = typeof m.celId === "string" && Object.hasOwn(this.s.celulares, m.celId) ? this.s.celulares[m.celId] : null;
    if (!env || !cel || !this.celVivo(cel.celId).on || !this.celElegivel(cel)) return;
    out.envios.push({ para: "cel:" + cel.celId, msg: { t: "cofre", ...env } });
  }

  enviarBilheteSala(m, out) {
    const salaId = typeof m.salaId === "string" ? m.salaId : "";
    const codigoCel = typeof m.codigoCel === "string" ? m.codigoCel : "";
    if (!/^[0-9a-zA-Z_-]{1,64}$/.test(salaId) || !/^[0-9A-Z]{1,16}$/.test(codigoCel)) return;
    const alvo = typeof m.celId === "string" && m.celId ? m.celId : "";
    const url = "/j/" + salaId + codigoCel;
    for (const c of Object.values(this.s.celulares)) {
      if (alvo && c.celId !== alvo) continue;
      if (!this.celVivo(c.celId).on || !this.celElegivel(c)) continue;
      out.envios.push({ para: "cel:" + c.celId, msg: { t: "entrar_sala", salaId, url } });
    }
  }

  chamadosVivos() {
    const t = this.agora();
    if (!this.s.chamados?.length) return [];   // nada a gravar
    this.s.chamados = this.s.chamados.filter((c) => c.vence > t);
    return this.s.chamados;
  }

  // O celular que abriu agora (pelo aviso ou sozinho) recebe o que ainda vale.
  reenviarChamados(cel, out) {
    if (!this.celElegivel(cel)) return;
    const s = this.s;
    for (const c of this.chamadosVivos()) {
      if ((c.alvo && c.alvo !== cel.celId) || c.perfil !== s.perfil || c.vistos.includes(cel.celId)) continue;
      c.vistos.push(cel.celId);
      out.envios.push({
        para: "cel:" + cel.celId,
        msg: { t: "chamado", id: c.id, motivo: c.motivo, tela: s.estado.tela, geracao: s.geracao, tvId: s.tvId, nomeTv: s.nomeTv },
      });
    }
  }

  abrirChamado(cel, m, out) {
    const c = this.chamadosVivos().find((x) => x.id === m.id && (!x.alvo || x.alvo === cel.celId));
    if (!c || !this.celElegivel(cel)) return;
    // A votacao espera varias pessoas; os outros chamados terminam no primeiro que abrir.
    if (c.motivo !== "chamar_grupo") this.s.chamados = this.s.chamados.filter((x) => x !== c);
    if (this.vivos.tv)
      out.envios.push({ para: "tv", msg: { t: "chamado_aberto", id: c.id, motivo: c.motivo, celId: cel.celId, nome: cel.nome } });
  }

  chamarCelular(m, out) {
    const s = this.s;
    const alvo = typeof m.celId === "string" && m.celId ? m.celId : "";
    const motivo = typeof m.motivo === "string" && /^[a-z0-9_]{1,32}$/.test(m.motivo)
      ? m.motivo
      : "chamar_busca";
    const cancelado = motivo === "cancelado";   // so retira o aviso de quem esta com o app aberto
    let id = 0;
    if (cancelado) {
      if (s.chamados) s.chamados = this.chamadosVivos().filter((c) => alvo && c.alvo && c.alvo !== alvo);
    } else {
      id = s.chamadoSeq = (s.chamadoSeq || 0) + 1;
      const ttl = Object.hasOwn(CHAMADO_TTL_S, motivo) ? CHAMADO_TTL_S[motivo] : 120;
      s.chamados = this.chamadosVivos().filter((c) => c.motivo !== motivo);
      s.chamados.push({ id, motivo, alvo, perfil: s.perfil, vence: this.agora() + ttl * 1000, vistos: [] });
    }
    let enviadosWs = 0;
    let fora = 0;
    const vistos = [];
    for (const c of Object.values(s.celulares)) {
      if (alvo && c.celId !== alvo) continue;
      const v = this.celVivo(c.celId);
      if (!this.celElegivel(c)) continue;
      if (!v.on || v.visivel !== 1) { fora += 1; continue; }
      vistos.push(c.celId);
      out.envios.push({
        para: "cel:" + c.celId,
        msg: {
          t: "chamado",
          ...(id ? { id } : {}),
          motivo,
          tela: s.estado.tela,
          geracao: s.geracao,
          tvId: s.tvId,
          nomeTv: s.nomeTv,
        },
      });
      enviadosWs += 1;
    }
    if (id) s.chamados[s.chamados.length - 1].vistos = vistos.slice();
    if (this.vivos.tv) {
      out.envios.push({
        para: "tv",
        msg: enviadosWs > 0
          ? {
              t: "push_resultado", id, suprimido: 1, enviadosWs, dispararPush: 0, celId: alvo, motivo,
              // Os outros celulares ainda precisam do push. TV antiga ignora o campo.
              ...(fora > 0 && !cancelado ? { pushExceto: vistos.join(",") } : {}),
            }
          : { t: "push_resultado", id, suprimido: 0, enviadosWs: 0, dispararPush: cancelado ? 0 : 1, celId: alvo, motivo },
      });
    }
  }
}
