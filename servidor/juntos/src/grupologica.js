// Motor puro de votacao em grupo ("Escolher em grupo"), sem Cloudflare nem I/O.
// Toda invariante — fases, filtros sem reposicao, 1 super-voto por rodada,
// votos secretos antes da apuracao, desempate e sorteio justo deterministico
// travado, promocao de alternativa e propagacao exata do vencedor para
// Assistir Juntos — mora aqui e e testada em Node (teste-grupo.mjs).

export const FASES_GRUPO = new Set([
  "montando",
  "votando",
  "match",
  "desempate",
  "sala",
  "encerrada",
]);

export const LIMITES_GRUPO = {
  expiraMs: 4 * 3600 * 1000, // 4 horas
  maxPilhasBase: 24,
  maxMembros: 16,
  maxClimas: 6,
};

const txt = (v, n) =>
  typeof v === "string" ? v.replace(/[\u0000-\u001f\u007f]/g, " ").trim().slice(0, n) : "";

const int = (v, min, max, def) =>
  Number.isFinite(v) ? Math.min(max, Math.max(min, Math.trunc(v))) : def;

const bit = (v) => (v === 1 || v === true ? 1 : 0);

function limparPoster(v) {
  return typeof v === "string" && /^https:\/\/[^\s"'()<>\\]+$/.test(v) ? v.slice(0, 512) : "";
}

function normChave(s) {
  return String(s || "")
    .normalize("NFD")
    .replace(/[\u0300-\u036f]/g, "")
    .toLowerCase()
    .trim();
}

const SINONIMOS_CLIMA = {
  think: "pra pensar",
  "pra pensar": "pra pensar",
  pensar: "pra pensar",
  epic: "epico",
  epico: "epico",
  tense: "tenso",
  tenso: "tenso",
  suspense: "tenso",
  leve: "leve",
  light: "leve",
  comedia: "leve",
  comedy: "leve",
  drama: "drama",
  sci_fi: "ficcao",
  ficcao: "ficcao",
};

function normClima(s) {
  const k = normChave(s);
  if (!k || k === "all" || k === "todos" || k === "qualquer") return "";
  return SINONIMOS_CLIMA[k] || k;
}

function limparLista(arr, max, len, fn = (x) => x) {
  if (!Array.isArray(arr)) return [];
  const out = [];
  const vistos = new Set();
  for (const item of arr) {
    if (out.length >= max) break;
    const v = fn(txt(String(item ?? ""), len));
    if (v && !vistos.has(v)) {
      vistos.add(v);
      out.push(v);
    }
  }
  return out;
}

function normTipoCarta(raw) {
  const k = normChave(raw);
  if (k === "series" || k === "serie" || k === "tv") return "series";
  return "filmes";
}

function normTipoFiltro(raw) {
  const k = normChave(raw);
  if (k === "filmes" || k === "filme" || k === "film" || k === "movie") return "filmes";
  if (k === "series" || k === "serie" || k === "tv") return "series";
  return "todos";
}

function normDuracaoFiltro(raw) {
  const k = normChave(raw);
  if (k === "curto" || k === "curta" || k === "short") return "curto";
  if (k === "longo" || k === "longa" || k === "long") return "longo";
  if (k === "maratona" || k === "marathon") return "maratona";
  return "qualquer";
}

export function limparFiltros(raw, atual = null) {
  const base = atual || { tipo: "todos", duracao: "qualquer", climas: [] };
  if (!raw || typeof raw !== "object") return { ...base, climas: base.climas.slice() };
  const tipoRaw = raw.tipo !== undefined ? raw.tipo : raw.kind;
  const durRaw = raw.duracao !== undefined ? raw.duracao : (raw.dur !== undefined ? raw.dur : raw.length);
  const climasRaw = raw.climas !== undefined ? raw.climas : (raw.clima !== undefined ? raw.clima : raw.mood);

  let climas = base.climas.slice();
  if (climasRaw !== undefined) {
    if (Array.isArray(climasRaw)) {
      climas = limparLista(climasRaw, LIMITES_GRUPO.maxClimas, 32, normClima);
    } else if (typeof climasRaw === "string") {
      const c = normClima(climasRaw);
      climas = c ? [c] : [];
    } else {
      climas = [];
    }
  }

  return {
    tipo: tipoRaw !== undefined ? normTipoFiltro(tipoRaw) : base.tipo,
    duracao: durRaw !== undefined ? normDuracaoFiltro(durRaw) : base.duracao,
    climas,
  };
}

export function limparCarta(raw, sugeridoPor = "", extra = false) {
  if (!raw || typeof raw !== "object") return null;
  const titulo = txt(raw.titulo || raw.title || raw.nome, 120);
  if (!titulo) return null;
  const imdb = typeof raw.imdb === "string" && /^tt\d{1,12}$/.test(raw.imdb.trim()) ? raw.imdb.trim() : "";
  const idBruto = txt(raw.id, 48).replace(/[^\w:-]/g, "");
  const id = idBruto || imdb || ("c_" + normChave(titulo).replace(/[^a-z0-9]+/g, "_").slice(0, 24));
  if (!id) return null;

  const tipo = normTipoCarta(raw.tipo || raw.kind || raw.midia);
  const durMin = int(Number(raw.durMin ?? raw.minutos ?? raw.duracaoMin ?? 0), 0, 20000, 0);
  const durTag = raw.dur ? normDuracaoFiltro(raw.dur) : "";
  const generos = limparLista(raw.generos || raw.genres, 4, 32);
  const climasFonte = Array.isArray(raw.climas)
    ? raw.climas
    : (typeof raw.clima === "string" || typeof raw.mood === "string")
      ? [raw.clima || raw.mood]
      : generos;
  const climas = limparLista(climasFonte, 6, 32, normClima);

  return {
    id,
    imdb: imdb || (id.startsWith("tt") ? id : ""),
    titulo,
    ano: int(Number(raw.ano ?? raw.year ?? 0), 0, 3000, 0),
    tipo,
    durMin,
    dur: durTag && durTag !== "qualquer" ? durTag : "",
    durLabel: txt(raw.durLabel || raw.duracaoLabel, 24),
    generos,
    climas,
    poster: limparPoster(raw.poster || raw.capa),
    motivo: txt(raw.motivo || raw.source, 120),
    pitch: txt(raw.pitch || raw.sinopse, 240),
    notaStr: txt(raw.notaStr || raw.rating, 16),
    sugeridoPor: txt(raw.sugeridoPor || sugeridoPor, 128),
    extra: !!(extra || raw.extra),
  };
}

export function cartaCasaFiltro(c, filtros) {
  if (!c) return false;
  const f = filtros || { tipo: "todos", duracao: "qualquer", climas: [] };
  if (f.tipo && f.tipo !== "todos" && c.tipo !== f.tipo) return false;
  if (f.duracao && f.duracao !== "qualquer") {
    if (f.duracao === "curto") {
      if (c.dur === "maratona" || c.dur === "longo") return false;
      if (c.durMin > 120) return false;
      if (c.durMin === 0 && c.dur !== "curto" && c.tipo === "series") return false;
    } else if (f.duracao === "longo") {
      if (c.dur === "curto" || c.dur === "maratona") return false;
      if (c.durMin > 0 && c.durMin <= 120) return false;
      if (c.durMin === 0 && c.dur !== "longo") return false;
    } else if (f.duracao === "maratona") {
      if (c.tipo !== "series" && c.dur !== "maratona") return false;
    }
  }
  if (Array.isArray(f.climas) && f.climas.length > 0) {
    const termos = new Set([
      ...(c.climas || []).map(normClima),
      ...(c.generos || []).map(normClima),
    ].filter(Boolean));
    if (!f.climas.some((cl) => termos.has(normClima(cl)))) return false;
  }
  return true;
}

function gerarSemente32() {
  const b = new Uint32Array(1);
  crypto.getRandomValues(b);
  return b[0] || 0x9e3779b9;
}

function fnv1a32(str) {
  let h = 0x811c9dc5;
  for (let i = 0; i < str.length; i++) {
    h ^= str.charCodeAt(i);
    h = Math.imul(h, 0x01000193);
  }
  return h >>> 0;
}

function normValorVoto(raw) {
  if (raw === 2 || raw === "super") return 2;
  if (raw === 1 || raw === "topo" || raw === "sim") return 1;
  if (raw === 0 || raw === -1 || raw === "passo") return 0;
  return -1;
}

export class GrupoLogica {
  constructor({ agora, aleatorio, semente } = {}) {
    this.agora = agora || (() => Date.now());
    this.aleatorio = typeof aleatorio === "function" ? aleatorio : null;
    this.sementeInicial = Number.isInteger(semente) ? (semente >>> 0) : 0;
    this.s = null;
  }

  // ---- persistencia e hibernacao -------------------------------------------
  serializar() {
    return this.s;
  }

  restaurar(s) {
    this.s = s || null;
  }

  encerrada() {
    return !!this.s && this.s.fase === "encerrada";
  }

  sincronizarConexoes(attachments) {
    if (!this.s || !this.s.membros) return;
    const vivos = new Set();
    for (const a of attachments || []) {
      if (a && !a.morto && typeof a.pessoa === "string" && a.pessoa) vivos.add(a.pessoa);
    }
    for (const m of Object.values(this.s.membros)) {
      m.on = vivos.has(m.id);
    }
  }

  // ---- estado e visoes -----------------------------------------------------
  cartaPorId(id) {
    if (!this.s || !id) return null;
    return this.s.pilhaBase.find((c) => c.id === id) || null;
  }

  resolverIdNaPilha(ref) {
    if (!this.s || !ref) return "";
    if (this.s.pilhaIds.includes(ref)) return ref;
    const c = this.s.pilhaBase.find((x) => this.s.pilhaIds.includes(x.id) && x.imdb && x.imdb === ref);
    return c ? c.id : "";
  }

  pilhaAtiva() {
    if (!this.s) return [];
    const mapa = new Map(this.s.pilhaBase.map((c) => [c.id, c]));
    return this.s.pilhaIds.map((id) => mapa.get(id)).filter(Boolean);
  }

  recalcularPilha() {
    const s = this.s;
    if (!s) return;
    s.pilhaIds = s.pilhaBase.filter((c) => cartaCasaFiltro(c, s.filtros)).map((c) => c.id);
  }

  superVotoUsadoPor(pessoaId) {
    const s = this.s;
    if (!s) return false;
    const vMap = s.votos[pessoaId] || {};
    for (const cid of s.pilhaIds) {
      if (vMap[cid] === 2) return true;
    }
    return false;
  }

  respondidasPor(pessoaId) {
    const s = this.s;
    if (!s) return 0;
    const vMap = s.votos[pessoaId] || {};
    let n = 0;
    for (const cid of s.pilhaIds) {
      if (vMap[cid] !== undefined) n += 1;
    }
    return n;
  }

  calcularRanking() {
    const s = this.s;
    if (!s) return [];
    const membros = Object.values(s.membros).sort((a, b) => a.ordem - b.ordem);
    const cartas = this.pilhaAtiva();
    const res = [];
    for (let idx = 0; idx < cartas.length; idx++) {
      const c = cartas[idx];
      const votos = [];
      let pontos = 0;
      let superVotos = 0;
      for (const m of membros) {
        const vMap = s.votos[m.id] || {};
        const val = vMap[c.id];
        if (val === 1 || val === 2) {
          pontos += val;
          if (val === 2) superVotos += 1;
          votos.push({
            pessoa: m.id,
            nome: m.nome,
            valor: val,
            tipo: val === 2 ? "super" : "topo",
          });
        }
      }
      res.push({
        cartaId: c.id,
        carta: { ...c },
        pontos,
        votosPositivos: votos.length,
        superVotos,
        votos,
        _ordem: idx,
      });
    }
    res.sort((a, b) => {
      if (b.pontos !== a.pontos) return b.pontos - a.pontos;
      if (b.votosPositivos !== a.votosPositivos) return b.votosPositivos - a.votosPositivos;
      return a._ordem - b._ordem;
    });
    return res.map(({ _ordem, ...r }) => r);
  }

  snapshotPara(pessoaId) {
    const s = this.s;
    if (!s) return null;
    const pilha = this.pilhaAtiva().map((c) => ({ ...c }));
    const totalCartas = pilha.length;
    const membrosOrdenados = Object.values(s.membros).sort((a, b) => a.ordem - b.ordem);

    let respondidosTotal = 0;
    const membrosPub = membrosOrdenados.map((m) => {
      const resp = this.respondidasPor(m.id);
      respondidosTotal += resp;
      return {
        id: m.id,
        nome: m.nome,
        papel: m.papel,
        dispositivo: m.dispositivo,
        on: !!m.on,
        respondidas: resp,
        total: totalCartas,
        pronto: totalCartas > 0 && resp >= totalCartas,
      };
    });

    const meusVotosBrutos = s.votos[pessoaId] || {};
    const meusVotos = {};
    for (const cid of s.pilhaIds) {
      if (meusVotosBrutos[cid] !== undefined) meusVotos[cid] = meusVotosBrutos[cid];
    }

    const snap = {
      t: "grupo",
      grupoId: s.grupoId,
      codigo: s.codigo,
      anfitriao: s.anfitriao,
      rodada: s.rodada,
      fase: s.fase,
      inf: s.inf,
      eu: pessoaId,
      expiraEm: s.expiraEm,
      filtros: {
        tipo: s.filtros.tipo,
        duracao: s.filtros.duracao,
        climas: s.filtros.climas.slice(),
      },
      pilha,
      pilhaTotalBase: s.pilhaBase.length,
      membros: membrosPub,
      progresso: {
        respondidosTotal,
        votosTotaisEsperados: totalCartas * membrosPub.filter((m) => m.on).length,
      },
      meusVotos,
      meuSuperVotoUsado: this.superVotoUsadoPor(pessoaId),
    };

    // REGRA ESTRITA DE SIGILO: nunca incluir votos individuais de outros ou
    // ranking enquanto fase for "montando" ou "votando".
    if (s.fase === "match" || s.fase === "desempate" || s.fase === "sala") {
      const ranking = this.calcularRanking();
      snap.ranking = ranking;
      const vencedorObj = s.vencedorId ? this.cartaPorId(s.vencedorId) : null;
      snap.vencedor = vencedorObj ? { ...vencedorObj } : null;
      snap.alternativas = ranking
        .filter((item) => item.pontos > 0 && item.cartaId !== s.vencedorId)
        .slice(0, 2);

      if (s.desempate) {
        const cont = {};
        for (const cid of s.desempate.candidatos) cont[cid] = 0;
        for (const escolha of Object.values(s.desempate.votos || {})) {
          if (cont[escolha] !== undefined) cont[escolha] += 1;
        }
        snap.desempate = {
          candidatos: s.desempate.candidatos.map((id) => this.cartaPorId(id)).filter(Boolean),
          votosContagem: cont,
          meuVoto: s.desempate.votos[pessoaId] || "",
          sorteadoId: s.desempate.sorteadoId || "",
        };
      }
      if (s.fase === "sala" && s.sala) {
        snap.sala = { ...s.sala };
      }
    }

    return snap;
  }

  emitirSnapshots(out, apenasPessoa = "") {
    if (!this.s) return;
    for (const m of Object.values(this.s.membros)) {
      if (apenasPessoa && m.id !== apenasPessoa) continue;
      if (!m.on) continue;
      out.envios.push({ para: "pessoa:" + m.id, msg: this.snapshotPara(m.id) });
    }
  }

  // ---- entrada e saida -----------------------------------------------------
  inicializar(b, t) {
    const cfg = b.cfg && typeof b.cfg === "object" ? b.cfg : {};
    const filtros = limparFiltros(cfg.filtros || cfg);
    const pilhaRaw = Array.isArray(cfg.pilha)
      ? cfg.pilha
      : (Array.isArray(cfg.cartas) ? cfg.cartas : []);
    const pilhaBase = [];
    const vistos = new Set();
    for (const item of pilhaRaw) {
      if (pilhaBase.length >= LIMITES_GRUPO.maxPilhasBase) break;
      const c = limparCarta(item, b.pessoa, false);
      if (c && !vistos.has(c.id)) {
        vistos.add(c.id);
        pilhaBase.push(c);
      }
    }
    this.s = {
      grupoId: b.grupoId,
      codigo: b.codigo,
      anfitriao: b.pessoa,
      criadoEm: t,
      expiraEm: t + LIMITES_GRUPO.expiraMs,
      rodada: 1,
      fase: "montando",
      inf: bit(b.inf || cfg.inf),
      filtros,
      pilhaBase,
      pilhaIds: [],
      membros: {},
      ordemCont: 0,
      votos: {},
      historicoVotos: {},
      desempate: null,
      vencedorId: "",
      sala: null,
      sementeRodada: this.sementeInicial || gerarSemente32(),
      motivoFim: "",
    };
    this.recalcularPilha();
  }

  conectar(b, extras = {}) {
    const out = { envios: [], fechar: [] };
    if (!b || b.tipo !== "grupo" || !b.grupoId || !b.pessoa) {
      return { ok: false, codigo: 4401, motivo: "bilhete", ...out };
    }
    if (this.encerrada()) {
      return { ok: false, codigo: 4410, motivo: "encerrada", ...out };
    }
    const t = this.agora();
    if (!this.s) {
      if (b.papel !== "anfitriao") {
        return { ok: false, codigo: 4404, motivo: "rodada_fechada", ...out };
      }
      this.inicializar(b, t);
    }
    const s = this.s;
    if (b.grupoId !== s.grupoId) {
      return { ok: false, codigo: 4403, motivo: "grupo", ...out };
    }
    if (t >= s.expiraEm) {
      this.encerrar("expirada", out);
      return { ok: false, codigo: 4410, motivo: "encerrada", ...out };
    }

    let m = s.membros[b.pessoa];
    if (!m) {
      if (Object.keys(s.membros).length >= LIMITES_GRUPO.maxMembros) {
        return { ok: false, codigo: 4409, motivo: "cheio", ...out };
      }
      const papel = b.pessoa === s.anfitriao ? "anfitriao" : "convidado";
      const dispPadrao = papel === "anfitriao" ? "tv" : "celular";
      m = s.membros[b.pessoa] = {
        id: b.pessoa,
        nome: txt(b.nome, 64) || (papel === "anfitriao" ? "Anfitrião" : "Convidado"),
        papel,
        dispositivo: txt(extras.dispositivo || b.cfg?.dispositivo, 16) || dispPadrao,
        ordem: ++s.ordemCont,
        on: true,
      };
      s.votos[b.pessoa] = {};
      s.historicoVotos[b.pessoa] = [];
    } else {
      if (m.on) {
        out.fechar.push({ para: "pessoa:" + b.pessoa, codigo: 4001, motivo: "substituido" });
      }
      if (txt(b.nome, 64)) m.nome = txt(b.nome, 64);
      if (extras.dispositivo) m.dispositivo = txt(extras.dispositivo, 16);
      m.on = true;
      if (!s.votos[b.pessoa]) s.votos[b.pessoa] = {};
      if (!s.historicoVotos[b.pessoa]) s.historicoVotos[b.pessoa] = [];
    }

    this.emitirSnapshots(out);
    return {
      ok: true,
      cx: {
        grupoId: s.grupoId,
        pessoa: m.id,
        nome: m.nome,
        papel: m.papel,
      },
      ...out,
    };
  }

  desconectar(cx) {
    const out = { envios: [], fechar: [] };
    if (!this.s || this.encerrada() || !cx || !cx.pessoa) return out;
    const m = this.s.membros[cx.pessoa];
    if (!m) return out;
    m.on = false;
    if (this.s.fase === "votando") {
      this.verificarFimVotacao(out);
    }
    if (!this.encerrada()) {
      this.emitirSnapshots(out);
    }
    return out;
  }

  // ---- mensagens -----------------------------------------------------------
  mensagem(cx, m) {
    const out = { envios: [], fechar: [] };
    if (!this.s || !cx || !m || typeof m.t !== "string") return out;
    const s = this.s;
    const t = this.agora();

    if (m.t === "ping") {
      out.envios.push({
        para: "pessoa:" + cx.pessoa,
        msg: { t: "pong", c: Number.isFinite(m.c) ? m.c : 0, s: t },
      });
      return out;
    }

    if (this.encerrada()) {
      out.envios.push({ para: "pessoa:" + cx.pessoa, msg: { t: "recusado", motivo: "encerrada" } });
      return out;
    }

    if (t >= s.expiraEm) {
      this.encerrar("expirada", out);
      return out;
    }

    const eu = s.membros[cx.pessoa];
    if (!eu) return out;
    const ehAnf = eu.id === s.anfitriao;

    switch (m.t) {
      case "definir_pilha":
      case "configurar": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        if (s.fase !== "montando") { this.recusar(cx.pessoa, "fase_invalida", out); break; }
        if (m.filtros !== undefined) s.filtros = limparFiltros(m.filtros, s.filtros);
        const lista = Array.isArray(m.cartas) ? m.cartas : (Array.isArray(m.pilha) ? m.pilha : null);
        if (lista) {
          const extras = m.manterExtras ? s.pilhaBase.filter((c) => c.extra) : [];
          const novaBase = [];
          const vistos = new Set();
          for (const raw of lista) {
            if (novaBase.length >= LIMITES_GRUPO.maxPilhasBase) break;
            const c = limparCarta(raw, eu.id, false);
            if (c && !vistos.has(c.id)) {
              vistos.add(c.id);
              novaBase.push(c);
            }
          }
          for (const ex of extras) {
            if (novaBase.length >= LIMITES_GRUPO.maxPilhasBase) break;
            if (!vistos.has(ex.id)) {
              vistos.add(ex.id);
              novaBase.push(ex);
            }
          }
          s.pilhaBase = novaBase;
        }
        this.recalcularPilha();
        this.emitirSnapshots(out);
        break;
      }

      case "filtros":
      case "definir_filtros": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        if (s.fase !== "montando") { this.recusar(cx.pessoa, "fase_invalida", out); break; }
        s.filtros = limparFiltros(m.filtros || m, s.filtros);
        this.recalcularPilha();
        this.emitirSnapshots(out);
        break;
      }

      case "limpar_filtros": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        if (s.fase !== "montando") { this.recusar(cx.pessoa, "fase_invalida", out); break; }
        s.filtros = { tipo: "todos", duracao: "qualquer", climas: [] };
        this.recalcularPilha();
        this.emitirSnapshots(out);
        break;
      }

      case "sugerir_titulo":
      case "sugerir": {
        if (s.fase !== "montando") { this.recusar(cx.pessoa, "fase_invalida", out); break; }
        if (s.pilhaBase.length >= LIMITES_GRUPO.maxPilhasBase) {
          this.recusar(cx.pessoa, "pilha_cheia", out);
          break;
        }
        const carta = limparCarta(m.carta || m, eu.nome || eu.id, true);
        if (!carta) { this.recusar(cx.pessoa, "carta_invalida", out); break; }
        if (!s.pilhaBase.some((c) => c.id === carta.id)) {
          s.pilhaBase.push(carta);
        }
        if (m.limparFiltros && !cartaCasaFiltro(carta, s.filtros)) {
          s.filtros = { tipo: "todos", duracao: "qualquer", climas: [] };
        }
        this.recalcularPilha();
        this.emitirSnapshots(out);
        break;
      }

      case "abrir_votacao":
      case "iniciar_votacao": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        if (s.fase !== "montando") { this.recusar(cx.pessoa, "fase_invalida", out); break; }
        if (s.pilhaIds.length === 0) { this.recusar(cx.pessoa, "pilha_vazia", out); break; }
        s.fase = "votando";
        s.votos = {};
        s.historicoVotos = {};
        for (const id of Object.keys(s.membros)) {
          s.votos[id] = {};
          s.historicoVotos[id] = [];
        }
        s.desempate = null;
        s.vencedorId = "";
        s.sala = null;
        this.emitirSnapshots(out);
        break;
      }

      case "votar":
      case "voto": {
        if (s.fase !== "votando") { this.recusar(cx.pessoa, "fase_invalida", out); break; }
        const cid = this.resolverIdNaPilha(txt(m.cartaId || m.imdb || m.id, 48));
        if (!cid) {
          this.recusar(cx.pessoa, "carta_invalida", out);
          break;
        }
        const val = normValorVoto(m.voto !== undefined ? m.voto : m.valor);
        if (val < 0) {
          this.recusar(cx.pessoa, "voto_invalido", out);
          break;
        }
        const vMap = (s.votos[eu.id] = s.votos[eu.id] || {});
        if (val === 2) {
          for (const outra of s.pilhaIds) {
            if (outra !== cid && vMap[outra] === 2) {
              this.recusar(cx.pessoa, "super_voto_usado", out);
              return out;
            }
          }
        }
        vMap[cid] = val;
        const hist = (s.historicoVotos[eu.id] = s.historicoVotos[eu.id] || []);
        const pos = hist.indexOf(cid);
        if (pos >= 0) hist.splice(pos, 1);
        hist.push(cid);

        if (!this.verificarFimVotacao(out)) {
          this.emitirSnapshots(out);
        }
        break;
      }

      case "desfazer_voto":
      case "desfazer": {
        if (s.fase !== "votando") { this.recusar(cx.pessoa, "fase_invalida", out); break; }
        const hist = s.historicoVotos[eu.id] || [];
        if (hist.length > 0) {
          const ultima = hist.pop();
          if (s.votos[eu.id]) delete s.votos[eu.id][ultima];
          this.emitirSnapshots(out);
        } else if (m.voltarMontagem && ehAnf) {
          s.fase = "montando";
          s.votos = {};
          s.historicoVotos = {};
          this.emitirSnapshots(out);
        }
        break;
      }

      case "encerrar_votacao": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        if (s.fase !== "votando") { this.recusar(cx.pessoa, "fase_invalida", out); break; }
        this.apurar(out);
        break;
      }

      case "desempate_voto": {
        if (s.fase !== "desempate" || !s.desempate) {
          this.recusar(cx.pessoa, "fase_invalida", out);
          break;
        }
        if (s.desempate.sorteadoId) break; // ja sorteado e travado
        const cid = this.resolverIdNaPilha(txt(m.cartaId || m.imdb || m.id, 48));
        if (!cid || !s.desempate.candidatos.includes(cid)) {
          this.recusar(cx.pessoa, "carta_invalida", out);
          break;
        }
        s.desempate.votos[eu.id] = cid;
        const ativos = Object.values(s.membros).filter((x) => x.on);
        if (ativos.length > 0 && ativos.every((x) => !!s.desempate.votos[x.id])) {
          const [candA, candB] = s.desempate.candidatos;
          let vA = 0, vB = 0;
          for (const esc of Object.values(s.desempate.votos)) {
            if (esc === candA) vA += 1;
            else if (esc === candB) vB += 1;
          }
          if (vA !== vB) {
            s.vencedorId = vA > vB ? candA : candB;
            s.fase = "match";
          }
        }
        this.emitirSnapshots(out);
        break;
      }

      case "escolher_desempate": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        if (s.fase !== "desempate" || !s.desempate) {
          this.recusar(cx.pessoa, "fase_invalida", out);
          break;
        }
        if (s.desempate.sorteadoId) {
          // Sorteio ja travado nao e sobrescrito.
          s.vencedorId = s.desempate.sorteadoId;
          s.fase = "match";
          this.emitirSnapshots(out);
          break;
        }
        const cid = this.resolverIdNaPilha(txt(m.cartaId || m.imdb || m.id, 48));
        if (!cid || !s.desempate.candidatos.includes(cid)) {
          this.recusar(cx.pessoa, "carta_invalida", out);
          break;
        }
        s.vencedorId = cid;
        s.fase = "match";
        this.emitirSnapshots(out);
        break;
      }

      case "sortear_desempate":
      case "girar_sorteio": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        if (!s.desempate || s.desempate.candidatos.length < 2) {
          this.recusar(cx.pessoa, "fase_invalida", out);
          break;
        }
        if (s.desempate.sorteadoId) {
          // Idempotente e travado: NUNCA alterna resultado depois de sorteado.
          s.vencedorId = s.desempate.sorteadoId;
          s.fase = "match";
          this.emitirSnapshots(out);
          break;
        }
        if (s.fase !== "desempate") {
          this.recusar(cx.pessoa, "fase_invalida", out);
          break;
        }
        const idx = this.sortearIndice(s);
        const sorteado = s.desempate.candidatos[idx];
        s.desempate.sorteadoId = sorteado;
        s.vencedorId = sorteado;
        s.fase = "match";
        this.emitirSnapshots(out);
        break;
      }

      case "promover_alternativa": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        if (s.fase !== "match" && s.fase !== "desempate") {
          this.recusar(cx.pessoa, "fase_invalida", out);
          break;
        }
        const cid = this.resolverIdNaPilha(txt(m.cartaId || m.imdb || m.id, 48));
        if (!cid) {
          this.recusar(cx.pessoa, "carta_invalida", out);
          break;
        }
        s.vencedorId = cid;
        s.fase = "match";
        this.emitirSnapshots(out);
        break;
      }

      case "abrir_sala": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        if (s.fase !== "match" && s.fase !== "sala") {
          this.recusar(cx.pessoa, "fase_invalida", out);
          break;
        }
        const vencedora = s.vencedorId ? this.cartaPorId(s.vencedorId) : null;
        if (!vencedora) {
          this.recusar(cx.pessoa, "sem_vencedor", out);
          break;
        }
        // Propaga EXATAMENTE o vencedor escolhido/sorteado, ignorando qualquer
        // imdb ou titulo diferente eventualmente enviado no pedido.
        s.fase = "sala";
        s.sala = {
          salaId: txt(m.salaId, 64),
          codigo: txt(m.codigoSala || m.codigo || m.salaCod, 16),
          cartaId: vencedora.id,
          imdb: vencedora.imdb,
          titulo: vencedora.titulo,
          poster: vencedora.poster,
        };
        out.envios.push({ para: "*", msg: { t: "grupo_sala", ...s.sala } });
        this.emitirSnapshots(out);
        break;
      }

      case "nova_rodada": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        s.rodada += 1;
        s.fase = "montando";
        s.votos = {};
        s.historicoVotos = {};
        for (const id of Object.keys(s.membros)) {
          s.votos[id] = {};
          s.historicoVotos[id] = [];
        }
        s.desempate = null;
        s.vencedorId = "";
        s.sala = null;
        s.sementeRodada = this.sementeInicial
          ? ((this.sementeInicial + s.rodada * 0x9e3779b9) >>> 0)
          : gerarSemente32();
        this.emitirSnapshots(out);
        break;
      }

      case "encerrar": {
        if (!ehAnf) { this.recusar(cx.pessoa, "so_anfitriao", out); break; }
        this.encerrar("anfitriao", out);
        break;
      }

      default:
        break;
    }

    return out;
  }

  recusar(pessoaId, motivo, out) {
    out.envios.push({ para: "pessoa:" + pessoaId, msg: { t: "recusado", motivo } });
  }

  sortearIndice(s) {
    if (this.aleatorio) return this.aleatorio(s) < 0.5 ? 0 : 1;
    const chave = `${s.sementeRodada}:${s.grupoId}:${s.rodada}:${s.desempate.candidatos.join(",")}`;
    return fnv1a32(chave) & 1;
  }

  verificarFimVotacao(out) {
    const s = this.s;
    if (!s || s.fase !== "votando" || s.pilhaIds.length === 0) return false;
    const ativos = Object.values(s.membros).filter((m) => m.on);
    if (ativos.length === 0) return false;
    const todos = ativos.every((m) => this.respondidasPor(m.id) >= s.pilhaIds.length);
    if (!todos) return false;
    this.apurar(out);
    return true;
  }

  apurar(out) {
    const s = this.s;
    const ranking = this.calcularRanking();
    if (!ranking.length || ranking[0].pontos === 0) {
      s.fase = "match";
      s.vencedorId = "";
      s.desempate = null;
      this.emitirSnapshots(out);
      return;
    }
    const primeiro = ranking[0];
    const segundo = ranking[1];
    const empate =
      !!segundo &&
      segundo.pontos === primeiro.pontos &&
      segundo.votosPositivos === primeiro.votosPositivos;

    if (empate) {
      s.fase = "desempate";
      s.vencedorId = "";
      s.desempate = {
        candidatos: [primeiro.cartaId, segundo.cartaId],
        votos: {},
        sorteadoId: "",
        semente: s.sementeRodada,
      };
    } else {
      s.fase = "match";
      s.vencedorId = primeiro.cartaId;
      s.desempate = null;
    }
    this.emitirSnapshots(out);
  }

  encerrar(motivo, out) {
    const s = this.s;
    if (!s || s.fase === "encerrada") return;
    out.envios.push({ para: "*", msg: { t: "grupo_fim", motivo } });
    out.fechar.push({ para: "*", codigo: 1000, motivo });
    this.s = {
      grupoId: s.grupoId,
      codigo: s.codigo,
      fase: "encerrada",
      motivoFim: motivo,
      fimEm: this.agora(),
    };
  }

  // ---- tempo e expiracao ---------------------------------------------------
  proximoAlarme() {
    if (!this.s || this.encerrada()) return 0;
    return this.s.expiraEm || 0;
  }

  alarme() {
    const out = { envios: [], fechar: [] };
    if (!this.s || this.encerrada()) return out;
    if (this.agora() >= this.s.expiraEm) {
      this.encerrar("expirada", out);
    }
    return out;
  }
}
