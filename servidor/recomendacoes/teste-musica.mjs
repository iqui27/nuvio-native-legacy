// Offline fixtures only. Run from the worktree root:
// node servidor/recomendacoes/teste-musica.mjs
import assert from "node:assert/strict";
import { createHash, randomBytes, webcrypto } from "node:crypto";
import { format } from "node:util";
globalThis.crypto ||= webcrypto;
import { rotaMusica, rotaMusicaAuth, rotaPaginaMusica, escolher, CACHE_ACHOU, CACHE_VAZIO, MUSIC_AUTH_CONSUME_LIMIT, MUSIC_AUTH_CONSUME_WINDOW, MusicaPair } from "./src/musica.js";

const J = (body) => new Response(JSON.stringify(body));
const U = (query = "", id = "tt0816692") => new URL(`https://fixture.test/musica/v1/${id}?t=Interstellar&y=2014${query}`);
const kv = () => {
  const m = new Map(), ttl = [];
  return { m, ttl, get: async (k) => m.get(k) ?? null, put: async (k, v, o) => { m.set(k, v); ttl.push(o.expirationTtl); }, delete: async (k) => { m.delete(k); } };
};
const pairStorage = () => {
  const m = new Map();
  let queue = Promise.resolve();
  const copia = (v) => v == null ? v : JSON.parse(JSON.stringify(v));
  const storage = {
    m,
    setAlarm: async () => {},
    get: async (k) => copia(m.get(k)),
    put: async (k, v) => { m.set(k, copia(v)); },
    delete: async (k) => { m.delete(k); },
    transaction(fn) {
      const run = queue.then(() => fn(storage));
      queue = run.catch(() => {});
      return run;
    },
  };
  return storage;
};
const pairNs = () => {
  const objects = new Map();
  return {
    objects,
    calls: [],
    idFromName: (name) => name,
    get(name) {
      if (!objects.has(name)) objects.set(name, new MusicaPair({ storage: pairStorage() }));
      const object = objects.get(name);
      return { fetch: (req) => {
        this.calls.push(new URL(req.url).pathname);
        return object.fetch(req);
      } };
    },
  };
};
const album = { collectionId: 10, collectionName: "Interstellar (Original Motion Picture Soundtrack)",
  artistName: "Hans Zimmer", releaseDate: "2014-11-17", primaryGenreName: "Soundtrack",
  artworkUrl100: "https://is1.mzstatic.com/art/100x100bb.jpg", collectionViewUrl: "https://music.apple.com/br/album/10" };
const preview = "https://audio-ssl.itunes.apple.com/Cornfield.m4a";
const song = { collectionId: 10, kind: "song", trackName: "Cornfield Chase", artistName: "Hans Zimmer",
  trackNumber: 2, trackTimeMillis: 126000, previewUrl: preview, trackViewUrl: "https://music.apple.com/br/song/12",
  artworkUrl100: "https://is1.mzstatic.com/track/cornfield/100x100bb.jpg" };
const dzAlbum = { id: 10, title: album.collectionName, artist: { name: "Hans Zimmer" } };
const dzTrack = { title: "Cornfield Chase", track_position: 1, duration: 126,
  preview: "https://cdns-preview.dzcdn.net/preview.mp3", artist: { name: "Hans Zimmer" } };
const fixture = (mode = "ok", calls = []) => async (target, options) => {
  const u = new URL(target); calls.push({ u, options });
  if (u.hostname === "v3-cinemeta.strem.io") return J({ meta: { name: "Interstellar", year: "2014" } });
  if (u.hostname === "api.deezer.com") {
    assert.ok(!options?.headers?.authorization, "Deezer needs no authorization");
    if (mode === "dzfail") return new Response("bad gateway", { status: 502 });
    if (u.pathname === "/search/album") return J({ data: mode === "dz" ? [dzAlbum] : [] });
    assert.equal(u.pathname, "/album/10");
    return J({ ...dzAlbum, release_date: album.releaseDate, cover_xl: "https://e-cdns.dzcdn.net/cover_xl.jpg",
      link: "https://www.deezer.com/album/10", genres: { data: [{ name: "Soundtrack" }] },
      tracks: { data: [dzTrack, { ...dzTrack, title: "No Preview", preview: "javascript:bad", track_position: 2 }] } });
  }
  if (u.hostname === "musicbrainz.org") {
    assert.match(options?.headers?.["user-agent"] || "", /^NuvioLegacy\//, "MusicBrainz requires a User-Agent");
    if (u.pathname === "/ws/2/release-group/") return J({ "release-groups": mode === "mb" || mode === "dzfail" ? [
      { id: "rg1", title: album.collectionName, "secondary-types": ["Soundtrack"],
        "first-release-date": album.releaseDate, score: 100 }] : [] });
    assert.match(u.pathname, /^\/ws\/2\/release$/);
    return J({ releases: [{ "artist-credit": [{ name: "Hans Zimmer" }], media: [{ tracks: [
      { number: "1", title: "Dreaming of the Crash", length: 180000, "artist-credit": [{ name: "Hans Zimmer" }] }] }] }] });
  }
  if (u.hostname === "coverartarchive.org") return new Response("found", { status: 302 });
  assert.equal(u.hostname, "itunes.apple.com", "no secrets: only public iTunes catalog");
  assert.ok(!options?.headers?.authorization, "iTunes needs no authorization");
  if (mode === "offline") throw new Error("offline");
  if (mode === "403" || mode === "429" || mode === "dz" || mode === "mb" || mode === "dzfail") return new Response("throttled", { status: 403, headers: { "retry-after": "120" } });
  if (u.pathname === "/search") return J({ results: mode === "empty" || (mode === "us" && u.searchParams.get("country") !== "us") ? [] : [
    { ...album, collectionId: 9, artistName: "Tribute Orchestra" },
    { ...album, collectionId: 8, releaseDate: "1999-01-01" },
    { ...album, collectionId: 7, collectionName: "Not Interstellar (Score)" }, album,
  ] });
  assert.equal(u.pathname, "/lookup");
  assert.equal(u.searchParams.get("id"), "10");
  return J({ results: [album, song,
    { ...song, trackNumber: 1, trackName: "Dreaming of the Crash", previewUrl: "https://audio-ssl.itunes.apple.com/Crash.m4a" },
    { ...song, trackNumber: 3, trackName: "Dust", previewUrl: "javascript:bad", artworkUrl100: "http://invalid.example/img" },
    { ...song, trackNumber: 4, trackName: "Day One", previewUrl: undefined },
    { ...song, collectionId: 99, trackName: "Wrong album", previewUrl: preview },
  ] });
};
const clock = 1800000000000;
const calls = [], env = { MUS: kv() };
env.MUS.m.set("m4:tt0816692:0:br:mb", JSON.stringify({ vazio: true }));
let response = await rotaMusica(U(), env, fixture("ok", calls), null, "fixture", clock);
assert.equal(response.status, 200);
const data = await response.json();
assert.equal(data.album.capa, "https://is1.mzstatic.com/art/600x600bb.jpg");
assert.equal(data.album.artista, "Hans Zimmer");
assert.equal(data.album.ano, 2014);
assert.equal(data.album.genero, "Soundtrack");
assert.equal(data.album.appleUrl, album.collectionViewUrl);
assert.equal(data.faixas.length, 4);
assert.equal(data.faixas[0].titulo, "Dreaming of the Crash");
assert.match(data.faixas[0].previa, /Crash\.m4a$/);
assert.equal(data.faixas[1].previa, preview, "preview belongs to same returned track");
assert.equal(data.faixas[1].dur, 126);
assert.equal(data.faixas[1].appleUrl, song.trackViewUrl);
assert.equal(data.faixas[1].arte, "https://is1.mzstatic.com/track/cornfield/600x600bb.jpg");
assert.ok(!data.faixas[2].arte, "insecure artwork URL dropped");
assert.ok(data.faixas.slice(2).every((s) => !s.previa));
assert.equal(calls[1].u.searchParams.get("country"), "br");
assert.deepEqual(env.MUS.ttl, [CACHE_ACHOU]);
await rotaMusica(U(), env, fixture("ok", calls), null, "fixture", clock);
assert.equal(calls.length, 3, "KV hit makes no upstream calls");
console.log("ok public iTunes default, Interstellar, track identity, safe URLs, 600px cover, 30-day cache");

const groups = [{ id: "score", title: "Interstellar", "secondary-types": ["Score"], "first-release-date": "2015" }];
assert.ok(escolher(groups, "Interstellar", 2014, 0));
for (const year of [2013, 2015]) assert.ok(escolher([{ ...groups[0], "first-release-date": String(year) }], "Interstellar", 2014, 0));
for (const title of ["Interstellar: Original Motion Picture Soundtrack", "Interstellar (Original Score)", "Interstellar (Music from the Motion Picture)"]) {
  assert.ok(escolher([{ ...groups[0], title }], "Interstellar", 2014, 0));
}
for (const group of [{ ...groups[0], title: "Not Interstellar" }, { ...groups[0], "first-release-date": "2012" }]) {
  assert.equal(escolher([group], "Interstellar", 2014, 0), null);
}
assert.ok(escolher([{ title: "Show (Music from the HBO Series, Season 2)", "first-release-date": "2020" }], "Show", 2019, 2));
assert.equal(escolher([{ title: "Show (Music from the HBO Series, Season 1)", "first-release-date": "2020" }], "Show", 2019, 2), null);

const usCalls = [], usEnv = { MUS: kv() };
assert.ok((await (await rotaMusica(U(), usEnv, fixture("us", usCalls))).json()).faixas);
assert.deepEqual(usCalls.filter((c) => c.u.hostname === "itunes.apple.com").map((c) => c.u.searchParams.get("country")), ["br", "us", "us"]);
const explicitCalls = [];
await rotaMusica(U("&country=GB"), { MUS: kv() }, fixture("ok", explicitCalls));
assert.equal(explicitCalls[1].u.searchParams.get("country"), "gb");
const emptyEnv = { MUS: kv() };
assert.deepEqual(await (await rotaMusica(U(), emptyEnv, fixture("empty"))).json(), { vazio: true });
assert.deepEqual(emptyEnv.MUS.ttl, [CACHE_VAZIO]);
const hostile = U(); hostile.searchParams.set("t", "Unrelated"); hostile.searchParams.set("y", "1999");
assert.equal((await (await rotaMusica(hostile, { MUS: kv() }, fixture())).json()).album.titulo, album.collectionName);
const concurrentCalls = [], concurrentEnv = { MUS: kv() }, source = fixture("ok", concurrentCalls);
const concurrent = await Promise.all(Array.from({ length: 8 }, () => rotaMusica(U(), concurrentEnv, source)));
assert.equal(concurrentCalls.length, 3, "same lookup coalesces concurrent requests");
assert.equal(concurrentEnv.MUS.ttl.length, 1);
for (const result of concurrent) assert.ok((await result.json()).faixas);
console.log("ok title/year/season matching, canonical metadata, storefront fallback, seven-day miss, concurrent deduplication");

for (const status of ["403", "429"]) {
  const throttleEnv = { MUS: kv() }, throttleCalls = [], throttled = fixture(status, throttleCalls);
  const first = await rotaMusica(U(), throttleEnv, throttled, null, "fixture", clock);
  assert.deepEqual(await first.json(), { vazio: true });
  assert.equal(first.headers.get("cache-control"), "no-store");
  await rotaMusica(U(), throttleEnv, throttled, null, "fixture", clock + 1000);
  await rotaMusica(U(), throttleEnv, throttled, null, "fixture", clock + 61000);
  assert.equal(throttleCalls.filter((c) => c.u.hostname === "itunes.apple.com").length, 1, "Retry-After respected");
  assert.deepEqual(throttleEnv.MUS.ttl, [], "transient throttle never cached as seven-day miss");
  const recovered = await rotaMusica(U(), throttleEnv, fixture(), null, "fixture", clock + 120001);
  assert.ok((await recovered.json()).faixas);
  throttleEnv.MUS.m.set("m6:tt0816693:0:br:itunes", JSON.stringify(data));
  await rotaMusica(U("", "tt0816694"), throttleEnv, throttled, null, "fixture", clock + 120002);
  const cached = await rotaMusica(U("", "tt0816693"), throttleEnv, throttled, null, "fixture", clock + 120003);
  assert.deepEqual(await cached.json(), data, "cached response remains available during backoff");
}
// Fallback chain: iTunes 403 backoff, Deezer answers with preview mp3s.
const dzEnv = { MUS: kv() }, dzCalls = [];
const dzResp = await rotaMusica(U(), dzEnv, fixture("dz", dzCalls), null, "fixture", clock);
const dzData = await dzResp.json();
assert.equal(dzData.album.titulo, album.collectionName);
assert.equal(dzData.album.capa, "https://e-cdns.dzcdn.net/cover_xl.jpg");
assert.equal(dzData.faixas.length, 2);
assert.match(dzData.faixas[0].previa, /preview\.mp3$/);
assert.ok(!dzData.faixas[1].previa, "unsafe preview dropped");
assert.deepEqual(dzEnv.MUS.ttl, [CACHE_ACHOU], "Deezer hit caches 30 days");
assert.ok(dzCalls.some((c) => c.u.hostname === "api.deezer.com"));
assert.equal(dzCalls.filter((c) => c.u.hostname === "musicbrainz.org").length, 0, "no MusicBrainz when Deezer answers");
console.log("ok iTunes backoff -> Deezer fallback, previews, 30-day cache");

// Deezer outage: MusicBrainz still answers, metadata only, rate-limited.
const mbEnv = { MUS: kv() }, mbCalls = [];
const mbData = await (await rotaMusica(U(), mbEnv, fixture("mb", mbCalls), null, "fixture", clock)).json();
assert.equal(mbData.album.titulo, album.collectionName);
assert.equal(mbData.album.capa, "https://coverartarchive.org/release-group/rg1/front-500");
assert.equal(mbData.faixas[0].titulo, "Dreaming of the Crash");
assert.equal(mbData.faixas[0].dur, 180);
assert.ok(!mbData.faixas[0].previa && !mbData.faixas[0].appleUrl);
assert.deepEqual(mbEnv.MUS.ttl, [CACHE_ACHOU]);

// Deezer HTTP error + iTunes backoff + MusicBrainz answers: still tracks.
const dzfEnv = { MUS: kv() };
const dzfData = await (await rotaMusica(U(), dzfEnv, fixture("dzfail"), null, "fixture", clock)).json();
assert.equal(dzfData.faixas[0].titulo, "Dreaming of the Crash");
assert.deepEqual(dzfEnv.MUS.ttl, [CACHE_ACHOU]);

// Every provider answered empty: confirmed miss still caches seven days.
const allEmptyEnv = { MUS: kv() };
assert.deepEqual(await (await rotaMusica(U(), allEmptyEnv, fixture("empty"))).json(), { vazio: true });
assert.deepEqual(allEmptyEnv.MUS.ttl, [CACHE_VAZIO]);
console.log("ok MusicBrainz last resort, provider outage chain, confirmed miss cache");

const budgetEnv = { MUS: kv() }, budgetCalls = [], budgetSource = fixture("ok", budgetCalls);
for (let i = 0; i < 11; i++) await rotaMusica(U("", `tt0816${String(i).padStart(3, "0")}`), budgetEnv, budgetSource, null, "fixture", clock);
assert.equal(budgetCalls.filter((c) => c.u.hostname === "itunes.apple.com").length, 20, "20 upstream requests per minute per isolate");
assert.equal((await rotaMusica(U(), { MUS: kv() }, fixture("offline"))).status, 502);
assert.equal((await rotaMusica(U(), { MUS: kv() }, fixture(), async () => false)).status, 429);
for (const path of ["/musica/v1/x?t=x", "/musica/v1/tt1?t=x", "/musica/v1/tt0816692", "/musica/v1/tt0816692?t=%00x"]) {
  assert.equal((await rotaMusica(new URL("https://fixture.test" + path), { MUS: kv() }, () => { throw new Error("unexpected request"); })).status, 400);
}
console.log("ok 403/429 backoff, cache during throttle, budget, outages, validation and caller limit");

const keys = await crypto.subtle.generateKey({ name: "ECDSA", namedCurve: "P-256" }, true, ["sign", "verify"]);
const p8 = Buffer.from(await crypto.subtle.exportKey("pkcs8", keys.privateKey)).toString("base64");
const appleEnv = { MUS: kv(), APPLE_MUSIC_TEAM_ID: "fixture-team", APPLE_MUSIC_KEY_ID: "fixture-key",
  APPLE_MUSIC_P8: `-----BEGIN PRIVATE KEY-----\n${p8}\n-----END PRIVATE KEY-----` };
const tokens = [], stores = [], appleCalls = [];
const catalog = (mode = "ok") => async (target, options) => {
  const u = new URL(target); appleCalls.push(u.hostname);
  if (u.hostname !== "api.music.apple.com") return fixture()(target, options);
  if (mode === "outage") return new Response("unavailable", { status: 503 });
  const token = options.headers.authorization.replace("Bearer ", ""); tokens.push(token); stores.push(u.pathname.split("/")[3]);
  const [header, payload, signature] = token.split(".");
  assert.deepEqual(JSON.parse(Buffer.from(header, "base64url")), { alg: "ES256", kid: "fixture-key" });
  const claims = JSON.parse(Buffer.from(payload, "base64url"));
  assert.equal(claims.iss, "fixture-team"); assert.equal(claims.exp - claims.iat, 12 * 3600);
  assert.ok(await crypto.subtle.verify({ name: "ECDSA", hash: "SHA-256" }, keys.publicKey,
    Buffer.from(signature, "base64url"), new TextEncoder().encode(`${header}.${payload}`)));
  const attributes = { name: album.collectionName, artistName: album.artistName, releaseDate: album.releaseDate,
    genreNames: ["Soundtrack"], url: album.collectionViewUrl,
    artwork: { url: "https://is1.mzstatic.com/art/{w}x{h}bb.jpg", bgColor: "152c38", textColor1: "ffffff" },
    editorialNotes: { short: "A journey beyond the stars." } };
  if (u.pathname.endsWith("/search")) return J({ results: { albums: { data: [
    { id: "wrong", attributes: { ...attributes, name: "Not Interstellar (Soundtrack)" } }, { id: "10", attributes },
  ] } } });
  assert.match(u.pathname, /\/albums\/10$/);
  return J({ data: [{ attributes, relationships: { tracks: { data: mode === "empty" ? [] : [
    { type: "songs", attributes: { name: "Cornfield Chase", artistName: "Hans Zimmer", durationInMillis: 126000, previews: [{ url: preview }] } },
  ] } } }] });
};
const apple = await (await rotaMusica(U(), appleEnv, catalog(), null, "fixture", clock)).json();
assert.equal(apple.album.capa, data.album.capa); assert.equal(apple.album.cores.bgColor, "152c38");
assert.equal(apple.album.nota, "A journey beyond the stars."); assert.equal(apple.faixas[0].previa, preview);
assert.deepEqual(appleCalls, ["v3-cinemeta.strem.io", "api.music.apple.com", "api.music.apple.com"], "secrets: Apple catalog first, no iTunes on success");
assert.ok(!JSON.stringify(apple).includes(tokens[0]));
await rotaMusica(U("&country=us"), appleEnv, catalog(), null, "fixture", clock + 1000);
assert.deepEqual(stores, ["br", "br", "us", "us"]); assert.equal(tokens[0], tokens[2]);
appleEnv.MUS = kv();
await rotaMusica(U("&country=invalid"), appleEnv, catalog(), null, "fixture", clock + 13 * 3600000);
assert.equal(stores.at(-1), "br"); assert.notEqual(tokens.at(-1), tokens[0]);
for (const mode of ["outage", "empty"]) {
  const fallback = await rotaMusica(U(), { ...appleEnv, MUS: kv() }, catalog(mode));
  assert.equal((await fallback.json()).faixas.length, 4, `${mode} falls back to public iTunes`);
}
const badKey = await rotaMusica(U(), { ...appleEnv, MUS: kv(), APPLE_MUSIC_P8: "invalid" }, fixture());
assert.equal((await badKey.json()).faixas.length, 4);
for (const partial of [{ APPLE_MUSIC_TEAM_ID: "team" }, { APPLE_MUSIC_KEY_ID: "key", APPLE_MUSIC_P8: "invalid" }]) {
  assert.ok((await (await rotaMusica(U(), { MUS: kv(), ...partial }, fixture())).json()).faixas);
}
console.log("ok dormant Apple API, secret-gated priority, ES256, token renewal, storefront isolation, iTunes fallback");
const page = rotaPaginaMusica();
assert.equal(page.headers.get("referrer-policy"), "no-referrer");
const html = await page.text();
assert.ok(["open.spotify.com/search", "music.apple.com/search", "music.youtube.com/search"].every((s) => html.includes(s)));
console.log("ok phone page store links; all music checks passed");

const authEnv = { ...appleEnv, MUS: kv(), MUSICA_PAIR: pairNs() };
const authPost = (path, body) => new Request("https://fixture.test" + path, { method: "POST", body: JSON.stringify(body) });
const userToken = randomBytes(32).toString("base64url");
const newSecret = () => randomBytes(32).toString("base64url");
const digest = (secret) => createHash("sha256").update(secret).digest("hex");
const privateValues = new Set([userToken]);
const leaks = (text) => /\b(secret|secretHash|musicUserToken)\b/i.test(text) ||
  [...privateValues].some((value) => text.includes(value));
const publicBody = async (response) => {
  const text = await response.text();
  assert.ok(!leaks(text) && !leaks(JSON.stringify([...response.headers])), "sensitive pairing response");
  assert.equal(response.headers.get("cache-control"), "no-store");
  return JSON.parse(text);
};
const readAuth = (env, id, query = "", secret, limite = null, ip = "0.0.0.0", agora = clock) => {
  const url = new URL(`https://fixture.test/musica/v1/auth/${id}${query}`);
  const headers = secret ? { "x-nuvio-pair-secret": secret } : {};
  return rotaMusicaAuth(url, new Request(url, { headers }), env, catalog(), limite, ip, agora);
};
const consumeAuth = (env, id, secret, limite = null, ip = "0.0.0.0", agora = clock) =>
  readAuth(env, id, "?consume=1", secret, limite, ip, agora);
const postAuth = (env, secret, albumId = "10") => rotaMusicaAuth(new URL("https://fixture.test/musica/v1/auth"),
  authPost("/musica/v1/auth", { albumId, secret }), env, catalog());
const createAuth = async (env, albumId = "10") => {
  const secret = newSecret();
  privateValues.add(secret);
  privateValues.add(digest(secret));
  const r = await postAuth(env, secret, albumId);
  assert.equal(r.headers.get("cache-control"), "no-store");
  assert.equal(r.status, 200);
  const body = await publicBody(r);
  return { secret, id: body.id, body };
};
const submitAuth = (env, id, token, upstream, extra = {}) => rotaMusicaAuth(new URL(`https://fixture.test/musica/v1/auth/${id}`),
  authPost("/", { musicUserToken: token, ...extra }), env, upstream);

const originalConsole = globalThis.console;
let leakedLog = false;
const capture = (...args) => { leakedLog ||= leaks(format(...args)); };
globalThis.console = { ...originalConsole, log: capture, info: capture, debug: capture, warn: capture, error: capture };

const { body: authCreated, id: authId, secret } = await createAuth(authEnv);
assert.equal(authCreated.handoff, true);
assert.equal((await publicBody(await readAuth(authEnv, authId))).estado, "pending");
const config = await publicBody(await readAuth(authEnv, authId, "?config=1"));
assert.equal(config.developerToken.split(".").length, 3);
let saveRequest;
const save = async (target, options) => { saveRequest = { target, options }; return new Response(null, { status: 202 }); };
const saved = await submitAuth(authEnv, authId, userToken, save);
assert.equal(saved.headers.get("cache-control"), "no-store");
assert.deepEqual(await publicBody(saved), { estado: "authorized", salvo: true, handoff: true });
assert.equal(saveRequest.target, "https://api.music.apple.com/v1/me/library?ids[albums]=10");
assert.ok(saveRequest.options.headers["music-user-token"] === userToken);
const forbidden = async (response) => {
  assert.equal(response.status, 403);
  await publicBody(response);
};
const callsBefore = authEnv.MUSICA_PAIR.calls.length;
await forbidden(await consumeAuth(authEnv, authId));
await forbidden(await readAuth(authEnv, authId, `?consume=1&secret=${secret}`));
await forbidden(await consumeAuth(authEnv, authId, "short"));
assert.equal(authEnv.MUSICA_PAIR.calls.length, callsBefore, "invalid headers must not reach the DO");
const wrong = newSecret();
privateValues.add(wrong);
privateValues.add(digest(wrong));
await forbidden(await consumeAuth(authEnv, authId, wrong));
assert.equal(authEnv.MUSICA_PAIR.calls.at(-1), "/consume");
const storage = authEnv.MUSICA_PAIR.objects.get(authId).ctx.storage;
const authorized = await storage.get("session");
assert.ok(authorized.secretHash === digest(secret) && !JSON.stringify(authorized).includes(secret));
assert.ok(authorized.musicUserToken === userToken && authorized.state === "authorized");
assert.equal((await publicBody(await readAuth(authEnv, authId))).estado, "authorized");
const legacy = { ...authorized };
delete legacy.secretHash;
await storage.put("session", legacy);
await forbidden(await consumeAuth(authEnv, authId, secret));
assert.ok((await storage.get("session")).musicUserToken === userToken);
await storage.put("session", authorized);
const deliveredR = await consumeAuth(authEnv, authId, secret);
assert.equal(deliveredR.status, 200);
assert.equal(deliveredR.headers.get("cache-control"), "no-store");
const delivered = await deliveredR.json();
assert.ok(delivered.musicUserToken === userToken);
assert.ok(!("secret" in delivered || "secretHash" in delivered));
assert.equal(delivered.handoff, true);
const second = await consumeAuth(authEnv, authId, secret);
assert.equal(second.status, 409);
assert.equal((await publicBody(second)).erro, "credencial ja entregue");
for (const invalid of [undefined, "short", 123, "a".repeat(31), "a".repeat(129), newSecret() + "!"]) {
  const rejected = await postAuth(authEnv, invalid);
  assert.equal(rejected.status, 400);
  await publicBody(rejected);
}

const { id: raceId, secret: raceSecret } = await createAuth(authEnv);
await submitAuth(authEnv, raceId, userToken, save);
const race = await Promise.all([consumeAuth(authEnv, raceId, raceSecret), consumeAuth(authEnv, raceId, raceSecret)]);
const raceBodies = [];
for (const r of race) raceBodies.push(await r.json());
assert.equal(raceBodies.filter((x) => x.musicUserToken === userToken).length, 1, "exactly one concurrent consume receives the credential");
assert.equal(raceBodies.filter((x) => x.erro === "credencial ja entregue").length, 1);

const { id: submitRaceId } = await createAuth(authEnv);
let upstreamSaves = 0;
const slowSave = async () => { upstreamSaves++; await new Promise((ok) => setTimeout(ok, 20)); return new Response(null, { status: 202 }); };
const submitRace = await Promise.all([
  submitAuth(authEnv, submitRaceId, userToken, slowSave),
  submitAuth(authEnv, submitRaceId, userToken, slowSave),
]);
assert.deepEqual(submitRace.map((x) => x.status).sort(), [200, 409]);
assert.equal(upstreamSaves, 1, "beginSubmit admits only one library save");
const raceStored = authEnv.MUSICA_PAIR.objects.get(raceId).ctx.storage.m.get("session");
assert.equal(raceStored.state, "delivered");
assert.ok(raceStored.musicUserToken === "", "durable session keeps delivery state without keeping the token");
const expiringStorage = pairStorage();
const expiring = new MusicaPair({ storage: expiringStorage });
await expiring.fetch(new Request("https://pair.test", { method: "POST", body: JSON.stringify({ op: "create", albumId: "10", secretHash: digest(secret) }) }));
const expiringSession = await expiringStorage.get("session");
expiringSession.expires = Date.now() - 1;
await expiringStorage.put("session", expiringSession);
const expired = await expiring.fetch(new Request("https://pair.test", { method: "POST", body: JSON.stringify({ op: "status" }) }));
assert.equal(expired.status, 404);
assert.ok(await expiringStorage.get("session") === undefined);

const fallbackEnv = { ...appleEnv, MUS: kv() };
const { body: fallbackCreated, id: fallbackId, secret: fallbackSecret } = await createAuth(fallbackEnv);
assert.equal(fallbackCreated.handoff, false);
const checkFallback = () => {
  const raw = fallbackEnv.MUS.m.get(`mus-auth:${fallbackId}`);
  assert.ok(JSON.parse(raw).secretHash === digest(fallbackSecret) && !raw.includes(fallbackSecret) && !raw.includes(userToken));
};
checkFallback();
const fallbackSave = await submitAuth(fallbackEnv, fallbackId, userToken, save);
assert.deepEqual(await publicBody(fallbackSave), { estado: "authorized", salvo: true, handoff: false });
checkFallback();
await forbidden(await consumeAuth(fallbackEnv, fallbackId, wrong));
const fallbackConsume = await consumeAuth(fallbackEnv, fallbackId, fallbackSecret);
assert.equal(fallbackConsume.status, 409);
assert.equal((await publicBody(fallbackConsume)).erro, "entrega de credencial desabilitada");
const tooBig = await rotaMusicaAuth(new URL("https://fixture.test/musica/v1/auth"),
  authPost("/musica/v1/auth", { albumId: "1".repeat(3000) }), authEnv, catalog());
assert.equal(tooBig.status, 413);
assert.equal(tooBig.headers.get("cache-control"), "no-store");

// Astra P2 #1: POST /musica/v1/auth/<id> strictly bound to session albumId (DO + KV).
{
  const { id: bindId, secret: bindSecret } = await createAuth(authEnv, "10");
  let libraryCalls = 0;
  const spySave = async (target, options) => { libraryCalls++; saveRequest = { target, options }; return new Response(null, { status: 202 }); };
  const callsBeforeDivergent = authEnv.MUSICA_PAIR.calls.length;
  for (const badAlbum of ["999", "10abc", 999, ["10"]]) {
    const div = await submitAuth(authEnv, bindId, userToken, spySave, { albumId: badAlbum });
    assert.equal(div.status, 400);
    assert.equal((await publicBody(div)).erro, "album diverge da sessao");
  }
  assert.equal(libraryCalls, 0, "divergent albumId must not call Apple library");
  assert.ok(!authEnv.MUSICA_PAIR.calls.slice(callsBeforeDivergent).includes("/beginSubmit"), "divergent albumId must not mutate DO state");
  const bindStored = await authEnv.MUSICA_PAIR.objects.get(bindId).ctx.storage.get("session");
  assert.equal(bindStored.state, "pending");
  assert.equal(bindStored.albumId, "10");
  assert.equal(bindStored.musicUserToken, "");
  // Direct DO beginSubmit guard also rejects divergent albumId without mutating state.
  const directDiv = await authEnv.MUSICA_PAIR.objects.get(bindId).fetch(
    new Request("https://musica.pair/beginSubmit", { method: "POST", body: JSON.stringify({ op: "beginSubmit", albumId: "999" }) }));
  assert.equal(directDiv.status, 400);
  await publicBody(directDiv);
  assert.equal((await authEnv.MUSICA_PAIR.objects.get(bindId).ctx.storage.get("session")).state, "pending");
  // Matching albumId succeeds and saves the exact session albumId.
  const matchSave = await submitAuth(authEnv, bindId, userToken, spySave, { albumId: "10" });
  assert.equal(matchSave.status, 200);
  await publicBody(matchSave);
  assert.equal(libraryCalls, 1);
  assert.equal(saveRequest.target, "https://api.music.apple.com/v1/me/library?ids[albums]=10");
  const bindDelivered = await (await consumeAuth(authEnv, bindId, bindSecret)).json();
  assert.equal(bindDelivered.albumId, "10");

  // Session created without albumId rejects injected albumId with 400 without saving.
  const { id: emptyAlbumId } = await createAuth(authEnv, "");
  const injected = await submitAuth(authEnv, emptyAlbumId, userToken, spySave, { albumId: "999" });
  assert.equal(injected.status, 400);
  assert.equal((await publicBody(injected)).erro, "album Apple ausente");
  assert.equal(libraryCalls, 1);

  // KV fallback mode also rejects divergent albumId without mutating KV.
  const { id: kvBindId } = await createAuth(fallbackEnv, "10");
  const kvBefore = fallbackEnv.MUS.m.get(`mus-auth:${kvBindId}`);
  const kvDiv = await submitAuth(fallbackEnv, kvBindId, userToken, spySave, { albumId: "999" });
  assert.equal(kvDiv.status, 400);
  assert.equal((await publicBody(kvDiv)).erro, "album diverge da sessao");
  assert.equal(libraryCalls, 1);
  assert.equal(fallbackEnv.MUS.m.get(`mus-auth:${kvBindId}`), kvBefore);
}

// Astra P2 #2: DO setAlarm & alarm() cleanup errors are never silenced and never leak secrets/tokens.
{
  const failAlarmStorage = pairStorage();
  failAlarmStorage.setAlarm = async () => { throw new Error(`alarm boom ${secret} ${userToken} eyJfake`); };
  const failAlarmPair = new MusicaPair({ storage: failAlarmStorage });
  const createFail = await failAlarmPair.fetch(new Request("https://musica.pair/create", {
    method: "POST", body: JSON.stringify({ op: "create", albumId: "10", secretHash: digest(secret) }),
  }));
  assert.equal(createFail.status, 503);
  assert.equal((await publicBody(createFail)).erro, "armazenamento duravel indisponivel");
  assert.equal(await failAlarmStorage.get("session"), undefined, "failed setAlarm must roll back stored session");

  const missingAlarmStorage = pairStorage();
  delete missingAlarmStorage.setAlarm;
  const missingAlarmPair = new MusicaPair({ storage: missingAlarmStorage });
  const createMissing = await missingAlarmPair.fetch(new Request("https://musica.pair/create", {
    method: "POST", body: JSON.stringify({ op: "create", albumId: "10", secretHash: digest(secret) }),
  }));
  assert.equal(createMissing.status, 503);
  await publicBody(createMissing);
  assert.equal(await missingAlarmStorage.get("session"), undefined);

  // When MUSICA_PAIR setAlarm fails and no KV fallback exists, create returns 503 cleanly.
  const brokenDoOnlyEnv = {
    ...appleEnv,
    MUS: undefined,
    MUSICA_PAIR: {
      idFromName: (name) => name,
      get: () => ({ fetch: (req) => failAlarmPair.fetch(req) }),
    },
  };
  const noKvCreate = await postAuth(brokenDoOnlyEnv, newSecret(), "10");
  assert.equal(noKvCreate.status, 503);
  await publicBody(noKvCreate);
  assert.equal(await failAlarmStorage.get("session"), undefined);

  // When MUSICA_PAIR setAlarm fails and KV exists, create degrades to safe handoff:false without leaving DO state.
  const brokenDoWithKvEnv = { ...brokenDoOnlyEnv, MUS: kv() };
  const kvDegraded = await postAuth(brokenDoWithKvEnv, newSecret(), "10");
  assert.equal(kvDegraded.status, 200);
  assert.equal((await publicBody(kvDegraded)).handoff, false);
  assert.equal(await failAlarmStorage.get("session"), undefined);

  // Normal alarm() deletes stored session; failing storage.delete rejects cleanly without leaks.
  const alarmStorage = pairStorage();
  const alarmPair = new MusicaPair({ storage: alarmStorage });
  const alarmCreated = await alarmPair.fetch(new Request("https://musica.pair/create", {
    method: "POST", body: JSON.stringify({ op: "create", albumId: "10", secretHash: digest(secret) }),
  }));
  assert.equal(alarmCreated.status, 200);
  assert.ok(await alarmStorage.get("session"));
  await alarmPair.alarm();
  assert.equal(await alarmStorage.get("session"), undefined);

  const badDeleteStorage = pairStorage();
  badDeleteStorage.delete = async () => { throw new Error(`delete boom ${secret} ${userToken} eyJfake`); };
  const badDeletePair = new MusicaPair({ storage: badDeleteStorage });
  await assert.rejects(
    () => badDeletePair.alarm(),
    (err) => err instanceof Error && err.message === "durable storage cleanup failed" && !leaks(err.message) && !err.message.includes("eyJ"),
  );
  const noDeletePair = new MusicaPair({ storage: {} });
  await assert.rejects(
    () => noDeletePair.alarm(),
    (err) => err instanceof Error && err.message === "durable storage cleanup unavailable",
  );
}

// Opus P2-2: per-IP rate limiting on GET /musica/v1/auth/<id>?consume=1.
{
  const buckets = new Map();
  const ipLimiter = async (_env, chave, max, janela, t) => {
    const win = Math.floor(t / janela);
    const key = `${chave}:${win}`;
    const n = (buckets.get(key) || 0) + 1;
    buckets.set(key, n);
    return n <= max;
  };
  const { id: limId, secret: limSecret } = await createAuth(authEnv, "10");
  await submitAuth(authEnv, limId, userToken, save);
  const attackerIp = "198.51.100.1";
  const otherIp = "203.0.113.9";
  // Within limit: invalid/wrong secrets still return 403 before consuming and preserve token.
  for (let i = 0; i < MUSIC_AUTH_CONSUME_LIMIT; i++) {
    const r = await consumeAuth(authEnv, limId, wrong, ipLimiter, attackerIp, clock);
    assert.equal(r.status, 403);
    await publicBody(r);
  }
  const callsBefore429 = authEnv.MUSICA_PAIR.calls.length;
  // Exceeded limit: both wrong and valid secret from attackerIp get 429 without touching DO or consuming token.
  for (const candidate of [wrong, limSecret]) {
    const throttled = await consumeAuth(authEnv, limId, candidate, ipLimiter, attackerIp, clock);
    assert.equal(throttled.status, 429);
    assert.equal((await publicBody(throttled)).erro, "muitos pedidos");
  }
  assert.equal(authEnv.MUSICA_PAIR.calls.length, callsBefore429, "rate-limited consume must not hit DO");
  assert.equal((await authEnv.MUSICA_PAIR.objects.get(limId).ctx.storage.get("session")).state, "authorized");
  // Non-consume status polling is not blocked by consume rate limit.
  const pollStatus = await readAuth(authEnv, limId, "", undefined, ipLimiter, attackerIp, clock);
  assert.equal(pollStatus.status, 200);
  assert.equal((await publicBody(pollStatus)).estado, "authorized");
  // Different IP can still consume legitimately (and concurrent consume invariant still holds!).
  const concRes = await Promise.all([
    consumeAuth(authEnv, limId, limSecret, ipLimiter, otherIp, clock),
    consumeAuth(authEnv, limId, limSecret, ipLimiter, otherIp, clock),
  ]);
  const concBodies = await Promise.all(concRes.map((r) => r.json()));
  assert.equal(concBodies.filter((x) => x.musicUserToken === userToken).length, 1);
  assert.equal(concBodies.filter((x) => x.erro === "credencial ja entregue").length, 1);
  // After window advances, attackerIp recovers for a fresh session.
  const { id: recoverId, secret: recoverSecret } = await createAuth(authEnv, "10");
  await submitAuth(authEnv, recoverId, userToken, save);
  const recoveredConsume = await consumeAuth(authEnv, recoverId, recoverSecret, ipLimiter, attackerIp,
    clock + MUSIC_AUTH_CONSUME_WINDOW * 1000);
  assert.equal(recoveredConsume.status, 200);
  assert.equal((await recoveredConsume.json()).musicUserToken, userToken);
  // Limiter failure fails closed with 503 without reaching DO or leaking.
  const { id: failLimId, secret: failLimSecret } = await createAuth(authEnv, "10");
  await submitAuth(authEnv, failLimId, userToken, save);
  const callsBeforeLimErr = authEnv.MUSICA_PAIR.calls.length;
  const limErr = await consumeAuth(authEnv, failLimId, failLimSecret,
    async () => { throw new Error(`db down ${failLimSecret} ${userToken}`); }, otherIp, clock);
  assert.equal(limErr.status, 503);
  await publicBody(limErr);
  assert.equal(authEnv.MUSICA_PAIR.calls.length, callsBeforeLimErr);
  assert.equal((await authEnv.MUSICA_PAIR.objects.get(failLimId).ctx.storage.get("session")).state, "authorized");
}

globalThis.console = originalConsole;
assert.ok(!leakedLog, "sensitive pairing log");
console.log("ok MusicKit public id alone, query-only, invalid/wrong secret and legacy session -> 403; legitimate TV receives token once");
console.log("ok MusicKit QR session, no-store, transactional one-time handoff, concurrent consume invariant and safe no-DO fallback");
console.log("ok MusicKit P2 hardening: strict albumId binding, explicit DO setAlarm/cleanup errors, per-IP consume rate limit");
