// Worker do site do painel administrativo (nuvio-admin).
//
// Serve os arquivos de servidor/recomendacoes/admin-web em /admin e repassa
// /admin/api/* ao nuvio-recomendacoes, que confere a credencial. So essas duas
// coisas passam: nenhuma outra rota da API fica exposta por aqui.

// Os mesmos de HEADERS_SEGURANCA_ESTATICO em admin-dev-server.mjs, que usa
// modulos do Node e nao pode ser importado aqui. teste-admin.mjs confere.
export const HEADERS_SITE = Object.freeze({
  "content-security-policy":
    "default-src 'self'; script-src 'self'; style-src 'self'; img-src 'self' data:; font-src 'self'; connect-src 'self'; object-src 'none'; frame-ancestors 'none'; base-uri 'self'; form-action 'self'",
  "x-frame-options": "DENY",
  "x-content-type-options": "nosniff",
  "referrer-policy": "no-referrer",
  "cache-control": "no-store",
  "pragma": "no-cache",
  "cross-origin-resource-policy": "same-origin",
});

const texto = (msg, status, extra = {}) => new Response(msg, {
  status,
  headers: { "content-type": "text/plain; charset=utf-8", ...HEADERS_SITE, ...extra },
});

export default {
  async fetch(req, env) {
    const url = new URL(req.url);
    const rota = url.pathname;

    if (rota === "/admin/api" || rota.startsWith("/admin/api/")) {
      if (!env.REC) return texto("API indisponivel", 503);
      return env.REC.fetch(req);
    }

    if (req.method !== "GET" && req.method !== "HEAD") {
      return texto("Metodo nao permitido", 405, { allow: "GET, HEAD" });
    }
    if (rota === "/") return new Response(null, { status: 302, headers: { ...HEADERS_SITE, location: "/admin" } });
    if (rota !== "/admin" && !rota.startsWith("/admin/")) return texto("Nao encontrado", 404);

    const arquivo = rota === "/admin" || rota === "/admin/" ? "/admin/index.html" : rota;
    // Pedido novo, sem os cabecalhos de quem chama: nada de 304 nem de faixa.
    const r = await env.ASSETS.fetch(new Request(new URL(arquivo, url.origin), { method: req.method }));
    if (r.status !== 200) return texto("Nao encontrado", 404);

    const h = new Headers(r.headers);
    for (const [k, v] of Object.entries(HEADERS_SITE)) h.set(k, v);
    return new Response(r.body, { status: 200, headers: h });
  },
};
