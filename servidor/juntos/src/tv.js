// Durable Object `Tv`: liga o motor puro (tvlogica.js) aos WebSockets
// hibernaveis do Cloudflare Workers e ao storage duravel.
//
// Pings `{ t: "ping" }` sao respondidos automaticamente no edge via
// `setWebSocketAutoResponse` sem acordar o DO nem gravar em storage.
import { DurableObject } from "cloudflare:workers";
import { conferirCompanion, conferirRevogacaoCompanion } from "./bilhete.js";
import { TvLogica } from "./tvlogica.js";

const MSG_MAX = 8192;   // mensagem maior fecha o socket (1009)

export class Tv extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.ctx.setWebSocketAutoResponse(
      new WebSocketRequestResponsePair(JSON.stringify({ t: "ping" }), JSON.stringify({ t: "pong" }))
    );
    this.l = new TvLogica();
    this.salvo = "";
    ctx.blockConcurrencyWhile(async () => {
      const s = await ctx.storage.get("s");
      this.l.restaurar(s || null);
      this.salvo = JSON.stringify(this.l.serializar());
      this.l.sincronizarConexoes(this.anexosVivos());
    });
  }

  anexosVivos() {
    const out = [];
    for (const w of this.ctx.getWebSockets()) {
      const a = w.deserializeAttachment();
      if (a && !a.morto) out.push(a);
    }
    return out;
  }

  async fetch(req) {
    if (new URL(req.url).pathname === "/interno/companion/revogar") {
      const c = await conferirRevogacaoCompanion([this.env.SALA_SEGREDO, this.env.SALA_SEGREDO_ANTIGO], req);
      if (!c) return new Response("bilhete", { status: 401 });
      if (!this.l.serializar()) this.l.inicializarBase(c);
      const s = this.l.serializar();
      if (s.tvId !== c.tvId || s.conta !== c.conta) return new Response("conta", { status: 403 });
      const out = { envios: [], fechar: [] };
      this.l.revogarCel(c.celId, out);
      await this.depois(out);
      return new Response(null, { status: 204, headers: { "cache-control": "no-store" } });
    }
    if ((req.headers.get("upgrade") || "").toLowerCase() !== "websocket") {
      return new Response("websocket", { status: 426 });
    }
    const url = new URL(req.url);
    const agoraS = Math.floor(Date.now() / 1000);
    const b = await conferirCompanion(
      [this.env.SALA_SEGREDO, this.env.SALA_SEGREDO_ANTIGO],
      url.searchParams.get("b"),
      agoraS
    );
    const par = new WebSocketPair();
    const [cliente, servidor] = Object.values(par);
    if (!b) return recusar(par, 4401, "bilhete");

    const r = this.l.conectar(b);
    if (!r.ok) {
      await this.depois(r);
      return recusar(par, r.codigo, r.motivo);
    }
    this.fechar(r.fechar);
    const tags = r.cx.papel === "tv" ? ["tv"] : ["cel", "cel:" + r.cx.celId];
    this.ctx.acceptWebSocket(servidor, tags);
    servidor.serializeAttachment({ ...r.cx, morto: 0 });
    await this.depois({ envios: r.envios, fechar: [] });
    return new Response(null, { status: 101, webSocket: cliente });
  }

  async webSocketMessage(ws, dados) {
    const cx = ws.deserializeAttachment();
    if (!cx || cx.morto) return;
    if (typeof dados !== "string" || dados.length > MSG_MAX) {
      await this.matar(ws, 1009, "grande");
      return;
    }
    let m;
    try { m = JSON.parse(dados); } catch { return; }
    if (!m || typeof m !== "object") return;

    if (cx.papel === "cel" && m.t === "visivel") {
      const v = m.v === 1 || m.v === true ? 1 : 0;
      const prox = { ...cx, visivel: v };
      ws.serializeAttachment(prox);
      await this.depois(this.l.mensagem(prox, m));
      return;
    }

    const out = this.l.mensagem(cx, m);
    if (cx.papel === "tv" && m.t === "parear_decisao" && typeof m.celId === "string" &&
        out.envios.some((e) => e.msg.t === "parear_aceito" && e.msg.celId === m.celId)) {
      for (const w of this.ctx.getWebSockets("cel:" + m.celId)) {
        const a = w.deserializeAttachment();
        if (a && !a.morto && a.pendente) w.serializeAttachment({ ...a, pendente: 0 });
      }
    }

    await this.depois(out);
  }

  async webSocketClose(ws) {
    await this.caiu(ws);
  }

  async webSocketError(ws) {
    await this.caiu(ws);
  }

  async caiu(ws) {
    const cx = ws.deserializeAttachment();
    if (!cx || cx.morto) return;
    ws.serializeAttachment({ ...cx, morto: 1 });
    const vivo = this.anexosVivos().some(
      (a) => a.papel === cx.papel && (cx.papel === "tv" || a.celId === cx.celId)
    );
    if (vivo) return;
    await this.depois(this.l.desconectar(cx));
  }

  async matar(ws, codigo, motivo) {
    const cx = ws.deserializeAttachment();
    ws.serializeAttachment({ ...(cx || {}), morto: 1 });
    try { ws.close(codigo, motivo); } catch {}
    if (cx && !cx.morto) await this.depois(this.l.desconectar(cx));
  }

  alvos(para) {
    const vivos = (lista) =>
      lista.filter((w) => {
        const a = w.deserializeAttachment();
        return a && !a.morto;
      });
    if (para === "tv") return vivos(this.ctx.getWebSockets("tv"));
    if (para === "cel:*") return vivos(this.ctx.getWebSockets("cel"));
    if (para.startsWith("cel:")) return vivos(this.ctx.getWebSockets(para));
    return [];
  }

  fechar(lista) {
    for (const f of lista || []) {
      for (const w of this.alvos(f.para)) {
        const a = w.deserializeAttachment() || {};
        w.serializeAttachment({ ...a, morto: 1 });
        try { w.close(f.codigo, f.motivo); } catch {}
      }
    }
  }

  async depois(out) {
    for (const e of out.envios || []) {
      const txt = JSON.stringify(e.msg);
      for (const w of this.alvos(e.para)) {
        try { w.send(txt); } catch {}
      }
    }
    this.fechar(out.fechar);
    const s = this.l.serializar();
    const j = JSON.stringify(s);
    if (j !== this.salvo) {
      await this.ctx.storage.put("s", s);
      this.salvo = j;
    }
  }
}

function recusar(par, codigo, motivo) {
  const [cliente, servidor] = Object.values(par);
  servidor.accept();
  servidor.send(JSON.stringify({ t: "erro", k: motivo }));
  servidor.close(codigo, motivo);
  return new Response(null, { status: 101, webSocket: cliente });
}
