// Durable Object `Grupo`: liga o motor puro de votacao em grupo (grupologica.js)
// aos WebSockets hibernaveis do Cloudflare Workers e ao storage duravel.
//
// Pings `{ t: "ping" }` sao respondidos automaticamente no edge via
// `setWebSocketAutoResponse` sem acordar o DO nem gravar em storage.
import { DurableObject } from "cloudflare:workers";
import { conferirGrupo } from "./bilhete.js";
import { GrupoLogica } from "./grupologica.js";

const MSG_MAX = 16384; // suficiente para pilha/cartas; maior fecha o socket (1009)

export class Grupo extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.ctx.setWebSocketAutoResponse(
      new WebSocketRequestResponsePair(JSON.stringify({ t: "ping" }), JSON.stringify({ t: "pong" }))
    );
    this.l = new GrupoLogica();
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
    if ((req.headers.get("upgrade") || "").toLowerCase() !== "websocket") {
      return new Response("websocket", { status: 426 });
    }
    const url = new URL(req.url);
    const agoraS = Math.floor(Date.now() / 1000);
    const b = await conferirGrupo(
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
    // Fecha socket substituido ANTES de aceitar o novo, pois compartilham tag.
    this.fechar(r.fechar);
    this.ctx.acceptWebSocket(servidor, ["p:" + r.cx.pessoa]);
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
    await this.depois(this.l.mensagem(cx, m));
  }

  async webSocketClose(ws) {
    await this.caiu(ws);
  }

  async webSocketError(ws) {
    await this.caiu(ws);
  }

  async alarm() {
    await this.depois(this.l.alarme());
  }

  async caiu(ws) {
    const cx = ws.deserializeAttachment();
    if (!cx || cx.morto) return;
    ws.serializeAttachment({ ...cx, morto: 1 });
    const vivo = this.anexosVivos().some((a) => a.pessoa === cx.pessoa);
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
    if (para === "*") return vivos(this.ctx.getWebSockets());
    if (para.startsWith("pessoa:")) return vivos(this.ctx.getWebSockets("p:" + para.slice(7)));
    return [];
  }

  fechar(lista) {
    for (const f of lista || []) {
      const alvos = f.para === "*" ? this.alvos("*") : this.alvos(f.para);
      for (const w of alvos) {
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
      if (this.l.encerrada()) {
        await this.ctx.storage.deleteAll();
        await this.ctx.storage.put("s", s);
      } else {
        await this.ctx.storage.put("s", s);
      }
      this.salvo = j;
    }
    const prox = this.l.proximoAlarme();
    if (prox) {
      const atual = await this.ctx.storage.getAlarm();
      if (atual !== prox) await this.ctx.storage.setAlarm(prox);
    } else if (typeof this.ctx.storage.deleteAlarm === "function") {
      await this.ctx.storage.deleteAlarm();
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
