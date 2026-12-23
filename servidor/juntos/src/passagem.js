// Passagem do pareamento do Safari para o app instalado no iPhone.
// O iOS copia so os cookies ao adicionar a Tela de Inicio: o app nasceria sem o
// localStorage, isto e, despareado. A credencial vai num cookie cifrado que so este
// Worker abre (HttpOnly, 7 dias) e e apagado na primeira leitura.
const NOME = "nv_passagem";
const TTL_S = 7 * 86400;
const enc = new TextEncoder();
const b64u = (b) => btoa(String.fromCharCode(...b)).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
const deB64u = (s) => Uint8Array.from(atob(s.replace(/-/g, "+").replace(/_/g, "/")), (c) => c.charCodeAt(0));

async function chave(segredo) {
  const h = await crypto.subtle.digest("SHA-256", enc.encode("nuvio-passagem:" + segredo));
  return crypto.subtle.importKey("raw", h, "AES-GCM", false, ["encrypt", "decrypt"]);
}

const cookie = (valor, ttl) => `${NOME}=${valor}; Max-Age=${ttl}; Path=/c; Secure; HttpOnly; SameSite=Strict`;
const resposta = (corpo, status, ck) => Response.json(corpo, {
  status, headers: { "cache-control": "no-store", ...(ck ? { "set-cookie": ck } : {}) },
});

function credValida(c) {
  return !!c && /^[0-9a-f]{32}$/.test(c.tvId) && /^[0-9a-f]{32}$/.test(c.celId) &&
    typeof c.celSegredo === "string" && c.celSegredo.length > 0 && c.celSegredo.length <= 256;
}

export async function respostaPassagem(req, url, env, agoraS = Math.floor(Date.now() / 1000)) {
  if (url.pathname !== "/c/passagem" && url.pathname !== "/c/passagem/abrir") return null;
  if (req.method !== "POST") return resposta({ erro: "metodo" }, 405);
  if (req.headers.get("origin") !== url.origin) return resposta({ erro: "origem" }, 403);
  if (!env.SALA_SEGREDO) return resposta({ erro: "indisponivel" }, 503);

  if (url.pathname === "/c/passagem/abrir") {
    const cru = (req.headers.get("cookie") || "").match(/(?:^|;\s*)nv_passagem=([A-Za-z0-9_-]+)/);
    let cred = null;
    if (cru) {
      for (const seg of [env.SALA_SEGREDO, env.SALA_SEGREDO_ANTIGO].filter(Boolean)) {
        try {
          const b = deB64u(cru[1]);
          const claro = await crypto.subtle.decrypt({ name: "AES-GCM", iv: b.slice(0, 12) }, await chave(seg), b.slice(12));
          const d = JSON.parse(new TextDecoder().decode(claro));
          if (d.exp > agoraS && credValida(d.cred)) { cred = d.cred; break; }
        } catch {}
      }
    }
    return resposta({ ok: 1, cred }, 200, cookie("", 0));
  }

  const texto = await req.text();
  if (texto.length > 1024) return resposta({ erro: "grande" }, 413);
  let c = null;
  try { c = JSON.parse(texto).cred; } catch {}
  if (!c) return resposta({ ok: 1 }, 200, cookie("", 0));
  if (!credValida(c)) return resposta({ erro: "credencial" }, 400);
  const txt = (s) => (typeof s === "string" ? s.slice(0, 64) : "");
  const cred = { tvId: c.tvId, celId: c.celId, celSegredo: c.celSegredo, nomeTv: txt(c.nomeTv), nomeCel: txt(c.nomeCel) };
  const iv = crypto.getRandomValues(new Uint8Array(12));
  const cif = new Uint8Array(await crypto.subtle.encrypt(
    { name: "AES-GCM", iv }, await chave(env.SALA_SEGREDO), enc.encode(JSON.stringify({ cred, exp: agoraS + TTL_S }))));
  return resposta({ ok: 1 }, 200, cookie(b64u(new Uint8Array([...iv, ...cif])), TTL_S));
}
