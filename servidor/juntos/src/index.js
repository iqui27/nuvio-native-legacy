// nuvio-juntos: as salas do Watch Together ("Assistir Juntos" em pt-BR).
//
// POR QUE UM WORKER SEPARADO (decisao 5 do dono, 06/10/2026): um deploy da API
// (nuvio-recomendacoes) feito da arvore errada derrubou o site da VIDAA. Aqui
// um deploy do social nao derruba sala aberta, e um deploy das salas nao toca
// no social. Este Worker NAO tem banco: so confere o bilhete que o
// nuvio-recomendacoes assina (bilhete.js) e encaminha ao Durable Object.
//
// Rotas:
//   GET /ws?b=<bilhete>          websocket da TV (Watch Together)
//   GET /ws?s=<sala>&c=<codigo>  celular, primeiro uso (codigo do QR, 8 caracteres)
//   GET /ws?s=<sala>&k=<chave>   celular reconectando
//   GET /j/<sala><codigo>        pagina do celular (endereco curto: cabe no QR da TV)
//   GET /tv/ws?b=<bilhete>       websocket da TV e celulares (Nuvio Companion)
//   GET /grupo/ws?b=<bilhete>    websocket da TV e participantes (Escolher em grupo)
//   GET /c                       PWA Nuvio Companion
//   GET /c/:codigo               PWA Nuvio Companion com codigo de 6 digitos
//   GET /g                       PWA Nuvio Companion direto em Votar em grupo
//   GET /g/:codigo               PWA Nuvio Companion direto no grupo com codigo de 6 digitos
//   GET /c/manifest.webmanifest  manifest PWA
//   GET /c/icone-*.png          icones do app instalado
//   POST /c/passagem[/abrir]    leva o pareamento do Safari ao app instalado (iPhone)
//   GET /c/sw.js                 Service Worker (Web Push)
//   GET /interno/anfitriao?s=<sala>&b=<bilhete interno>  anfitriao atual (para nuvio-recomendacoes)
//   GET /saude
//
// Publicar SO por tools/juntos-publicar.sh. Segredo: SALA_SEGREDO (o mesmo
// valor no nuvio-recomendacoes), por `wrangler secret put`.
import { conferir, conferirCompanion, conferirGrupo, conferirRevogacaoCompanion } from "./bilhete.js";
import { paginaCelular } from "./celular.js";
import { respostaCompanion } from "./companion.js";
import { respostaPassagem } from "./passagem.js";
export { Sala } from "./sala.js";
export { Tv } from "./tv.js";
export { Grupo } from "./grupo.js";

const SEM_CACHE = { "cache-control": "no-store" };

export default {
  async fetch(req, env) {
    const url = new URL(req.url);
    const rota = url.pathname;
    if (rota === "/saude") return Response.json({ ok: 1, t: Date.now(), commit: env.COMMIT || "" }, { headers: SEM_CACHE });

    if (rota === "/interno/companion/revogar") {
      const c = await conferirRevogacaoCompanion([env.SALA_SEGREDO, env.SALA_SEGREDO_ANTIGO], req);
      if (!c) return new Response("bilhete", { status: 401, headers: SEM_CACHE });
      return env.TV.get(env.TV.idFromName(c.tvId)).fetch(req);
    }

    // Consulta interna do nuvio-recomendacoes: o Durable Object e a fonte
    // autoritativa do anfitriao atual depois de uma transferencia de controle.
    // O bilhete e assinado com o segredo compartilhado e marcado como
    // `tipo: "anfitriao_atual"`; ele nao autoriza entrar nem controlar a sala.
    if (rota === "/interno/anfitriao" && req.method === "GET") {
      const sala = url.searchParams.get("s") || "";
      if (!/^[0-9a-f]{32}$/.test(sala)) return new Response("sala", { status: 400 });
      const c = await conferir([env.SALA_SEGREDO, env.SALA_SEGREDO_ANTIGO], url.searchParams.get("b"), Math.floor(Date.now() / 1000));
      if (!c || c.sala !== sala || c.tipo !== "anfitriao_atual") return new Response("bilhete", { status: 401 });
      const stub = env.SALA.get(env.SALA.idFromName(sala));
      return stub.fetch(new Request("https://juntos.local/anfitriao"));
    }

    if (rota === "/ws") {
      if ((req.headers.get("upgrade") || "").toLowerCase() !== "websocket")
        return new Response("esperava websocket", { status: 426 });
      let sala = "";
      const b = url.searchParams.get("b");
      if (b) {
        const c = await conferir([env.SALA_SEGREDO, env.SALA_SEGREDO_ANTIGO], b, Math.floor(Date.now() / 1000));
        if (!c) return new Response("bilhete", { status: 401 });
        sala = c.sala;
      } else {
        sala = url.searchParams.get("s") || "";
        const k = url.searchParams.get("k") || "", c = url.searchParams.get("c") || "";
        if (!/^[0-9a-f]{32}$/.test(sala) || !(/^[0-9a-f]{36}$/.test(k) || /^[0-9A-Z]{8}$/.test(c)))
          return new Response("bilhete", { status: 401 });
      }
      const stub = env.SALA.get(env.SALA.idFromName(sala));
      return stub.fetch(req);
    }

    if (rota === "/tv/ws") {
      if ((req.headers.get("upgrade") || "").toLowerCase() !== "websocket")
        return new Response("esperava websocket", { status: 426 });
      const b = url.searchParams.get("b");
      const c = await conferirCompanion([env.SALA_SEGREDO, env.SALA_SEGREDO_ANTIGO], b, Math.floor(Date.now() / 1000));
      if (!c) return new Response("bilhete", { status: 401 });
      const stub = env.TV.get(env.TV.idFromName(c.tvId));
      return stub.fetch(req);
    }

    if (rota === "/grupo/ws") {
      if ((req.headers.get("upgrade") || "").toLowerCase() !== "websocket")
        return new Response("esperava websocket", { status: 426 });
      const b = url.searchParams.get("b");
      const c = await conferirGrupo([env.SALA_SEGREDO, env.SALA_SEGREDO_ANTIGO], b, Math.floor(Date.now() / 1000));
      if (!c) return new Response("bilhete", { status: 401 });
      const stub = env.GRUPO.get(env.GRUPO.idFromName(c.grupoId));
      return stub.fetch(req);
    }

    const pagina = rota.match(/^\/j\/[0-9a-f]{32}[0-9A-Z]{8}\/?$/);
    if (pagina && req.method === "GET") {
      return new Response(paginaCelular(), {
        headers: {
          "content-type": "text/html; charset=utf-8", ...SEM_CACHE,
          // O codigo do QR e de uso unico; mesmo assim nenhum link daqui manda Referer.
          "referrer-policy": "no-referrer",
          "content-security-policy": "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; " +
            "connect-src 'self' wss: ws:; img-src https: data:; base-uri 'none'; form-action 'none'; frame-ancestors 'none'",
          "x-content-type-options": "nosniff",
        },
      });
    }

    const passagem = await respostaPassagem(req, url, env);
    if (passagem) return passagem;

    const compResp = respostaCompanion(req, url, env);
    if (compResp) return compResp;

    return new Response("nao encontrado", { status: 404 });
  },
};
