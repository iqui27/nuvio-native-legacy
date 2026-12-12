// Offline fixtures only. Run from the worktree root:
// node servidor/recomendacoes/teste-musica.mjs
import assert from "node:assert/strict";
import { createHash, randomBytes, webcrypto } from "node:crypto";
import { format } from "node:util";
globalThis.crypto ||= webcrypto;
import worker from "./src/index.js";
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
const userToken = "NUVIO_FICTITIOUS_MUT_" + randomBytes(24).toString("base64url");
const newSecret = () => randomBytes(32).toString("base64url");
const digest = (secret) => createHash("sha256").update(secret).digest("hex");
const privateValues = new Set([userToken]);
const leaks = (text) => /\b(secret|secretHash|musicUserToken)\b/i.test(text) ||
  /BEGIN PRIVATE|secret=|x-nuvio-pair-secret/i.test(text) ||
  [...privateValues].some((value) => text.includes(value));
const assertNoStoredToken = (obj, label) => {
  const serialized = typeof obj === "string" ? obj : JSON.stringify(obj);
  assert.ok(!serialized.includes(userToken), `${label} must never persist musicUserToken`);
  assert.ok(!serialized.includes("musicUserToken"), `${label} must not store a musicUserToken field`);
};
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
assert.equal(authCreated.handoff, false, "discard-after-save always reports handoff:false even with MUSICA_PAIR");
assert.deepEqual(await publicBody(await readAuth(authEnv, authId)), { estado: "pending", handoff: false });
const config = await publicBody(await readAuth(authEnv, authId, "?config=1"));
assert.equal(config.developerToken.split(".").length, 3);
let saveRequest;
const save = async (target, options) => { saveRequest = { target, options }; return new Response(null, { status: 202 }); };
const saved = await submitAuth(authEnv, authId, userToken, save);
assert.equal(saved.headers.get("cache-control"), "no-store");
assert.deepEqual(await publicBody(saved), { estado: "authorized", salvo: true, handoff: false });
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
assert.equal(authEnv.MUSICA_PAIR.calls.at(-1), "/verify");
const storage = authEnv.MUSICA_PAIR.objects.get(authId).ctx.storage;
const authorized = await storage.get("session");
assert.ok(authorized.secretHash === digest(secret) && !JSON.stringify(authorized).includes(secret));
assert.equal(authorized.state, "authorized");
assert.equal(authorized.handoff, false);
assertNoStoredToken(authorized, "DO session after save");
assertNoStoredToken([...authEnv.MUS.m.entries()], "KV store after DO save");
assert.deepEqual(await publicBody(await readAuth(authEnv, authId)), { estado: "authorized", salvo: true, handoff: false });
const legacy = { ...authorized };
delete legacy.secretHash;
await storage.put("session", legacy);
await forbidden(await consumeAuth(authEnv, authId, secret));
await storage.put("session", authorized);
// Even with MUSICA_PAIR configured and valid TV secret, ?consume=1 unconditionally returns 409 without returning a token.
const disabledR = await consumeAuth(authEnv, authId, secret);
assert.equal(disabledR.status, 409);
assert.deepEqual(await publicBody(disabledR), { erro: "entrega de credencial desabilitada", handoff: false });
// Direct MusicaPair.fetch finishSubmit ignores any supplied musicUserToken, and direct consume returns 409 unconditionally.
{
  const directStorage = pairStorage();
  const directPair = new MusicaPair({ storage: directStorage });
  const cRes = await directPair.fetch(new Request("https://musica.pair/create", {
    method: "POST", body: JSON.stringify({ op: "create", albumId: "10", secretHash: digest(secret) }),
  }));
  assert.equal(cRes.status, 200);
  assert.equal((await publicBody(cRes)).handoff, false);
  const bRes = await directPair.fetch(new Request("https://musica.pair/beginSubmit", {
    method: "POST", body: JSON.stringify({ op: "beginSubmit", albumId: "10" }),
  }));
  assert.equal(bRes.status, 200);
  const fRes = await directPair.fetch(new Request("https://musica.pair/finishSubmit", {
    method: "POST", body: JSON.stringify({ op: "finishSubmit", ok: true, musicUserToken: userToken }),
  }));
  assert.equal(fRes.status, 200);
  assert.deepEqual(await publicBody(fRes), { estado: "authorized", handoff: false });
  const storedDirect = await directStorage.get("session");
  assert.equal(storedDirect.state, "authorized");
  assert.equal(storedDirect.handoff, false);
  assertNoStoredToken(storedDirect, "direct DO finishSubmit");
  const dConsume = await directPair.fetch(new Request("https://musica.pair/consume", {
    method: "POST", body: JSON.stringify({ op: "consume", secretHash: digest(secret) }),
  }));
  assert.equal(dConsume.status, 409);
  assert.deepEqual(await publicBody(dConsume), { erro: "entrega de credencial desabilitada", handoff: false });
}
for (const invalid of [undefined, "short", 123, "a".repeat(31), "a".repeat(129), newSecret() + "!"]) {
  const rejected = await postAuth(authEnv, invalid);
  assert.equal(rejected.status, 400);
  await publicBody(rejected);
}

const { id: raceId, secret: raceSecret } = await createAuth(authEnv);
await submitAuth(authEnv, raceId, userToken, save);
const race = await Promise.all([consumeAuth(authEnv, raceId, raceSecret), consumeAuth(authEnv, raceId, raceSecret)]);
for (const r of race) {
  assert.equal(r.status, 409);
  assert.deepEqual(await publicBody(r), { erro: "entrega de credencial desabilitada", handoff: false });
}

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
assert.equal(raceStored.state, "authorized");
assert.equal(raceStored.handoff, false);
assertNoStoredToken(raceStored, "DO session after concurrent consume attempts");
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
  assert.ok(JSON.parse(raw).secretHash === digest(fallbackSecret) && !raw.includes(fallbackSecret));
  assertNoStoredToken(raw, "KV session");
};
checkFallback();
const fallbackSave = await submitAuth(fallbackEnv, fallbackId, userToken, save);
assert.deepEqual(await publicBody(fallbackSave), { estado: "authorized", salvo: true, handoff: false });
checkFallback();
assert.deepEqual(await publicBody(await readAuth(fallbackEnv, fallbackId)), { estado: "authorized", salvo: true, handoff: false });
await forbidden(await consumeAuth(fallbackEnv, fallbackId, wrong));
const fallbackConsume = await consumeAuth(fallbackEnv, fallbackId, fallbackSecret);
assert.equal(fallbackConsume.status, 409);
assert.deepEqual(await publicBody(fallbackConsume), { erro: "entrega de credencial desabilitada", handoff: false });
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
  assertNoStoredToken(bindStored, "DO session after divergent albumId");
  // Direct DO beginSubmit guard also rejects divergent albumId without mutating state.
  const directDiv = await authEnv.MUSICA_PAIR.objects.get(bindId).fetch(
    new Request("https://musica.pair/beginSubmit", { method: "POST", body: JSON.stringify({ op: "beginSubmit", albumId: "999" }) }));
  assert.equal(directDiv.status, 400);
  await publicBody(directDiv);
  assert.equal((await authEnv.MUSICA_PAIR.objects.get(bindId).ctx.storage.get("session")).state, "pending");
  // Matching albumId succeeds, saves the exact session albumId, and discards token.
  const matchSave = await submitAuth(authEnv, bindId, userToken, spySave, { albumId: "10" });
  assert.equal(matchSave.status, 200);
  assert.deepEqual(await publicBody(matchSave), { estado: "authorized", salvo: true, handoff: false });
  assert.equal(libraryCalls, 1);
  assert.equal(saveRequest.target, "https://api.music.apple.com/v1/me/library?ids[albums]=10");
  assertNoStoredToken(await authEnv.MUSICA_PAIR.objects.get(bindId).ctx.storage.get("session"), "DO session after matching save");
  const bindConsume = await consumeAuth(authEnv, bindId, bindSecret);
  assert.equal(bindConsume.status, 409);
  assert.deepEqual(await publicBody(bindConsume), { erro: "entrega de credencial desabilitada", handoff: false });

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

// Astra P2 #2 + Opus R1 P2-A: DO setAlarm/cleanup errors + fresh KV fallback id preventing orphan shadowing.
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

  // Opus R1 P2-A: when setAlarm AND rollback delete BOTH fail in DO (leaving an orphan under doId),
  // KV fallback MUST mint a fresh id != doId so the orphaned DO entry can never shadow the KV session.
  const orphanDoObjects = new Map();
  const attemptedDoIds = [];
  const orphanDoNs = {
    idFromName: (name) => name,
    get(name) {
      if (!orphanDoObjects.has(name)) {
        const s = pairStorage();
        s.setAlarm = async () => { throw new Error("alarm fail"); };
        s.delete = async () => { throw new Error("rollback delete fail"); };
        orphanDoObjects.set(name, new MusicaPair({ storage: s }));
      }
      const obj = orphanDoObjects.get(name);
      return {
        fetch: (req) => {
          if (new URL(req.url).pathname === "/create") attemptedDoIds.push(name);
          return obj.fetch(req);
        },
      };
    },
  };
  const orphanEnv = { ...appleEnv, MUS: kv(), MUSICA_PAIR: orphanDoNs };
  const orphanSecret = newSecret();
  privateValues.add(orphanSecret);
  privateValues.add(digest(orphanSecret));
  const orphanFallbackRes = await postAuth(orphanEnv, orphanSecret, "10");
  assert.equal(orphanFallbackRes.status, 200);
  const orphanFallbackBody = await publicBody(orphanFallbackRes);
  assert.equal(orphanFallbackBody.handoff, false);
  assert.equal(attemptedDoIds.length, 1);
  const failedDoId = attemptedDoIds[0];
  assert.notEqual(orphanFallbackBody.id, failedDoId, "KV fallback must generate a fresh id distinct from failed DO id");
  // Confirm orphan really remained in DO under failedDoId while KV holds the new id.
  assert.ok(await orphanDoObjects.get(failedDoId).ctx.storage.get("session"), "DO orphan exists under failedDoId");
  assert.ok(orphanEnv.MUS.m.has(`mus-auth:${orphanFallbackBody.id}`), "KV session exists under fresh id");
  assert.ok(!orphanEnv.MUS.m.has(`mus-auth:${failedDoId}`), "KV must not reuse failedDoId");
  // Subsequent status, submit and consume on the returned id hit KV cleanly without being shadowed by DO.
  assert.deepEqual(await publicBody(await readAuth(orphanEnv, orphanFallbackBody.id)), { estado: "pending", handoff: false });
  const orphanSaved = await submitAuth(orphanEnv, orphanFallbackBody.id, userToken, save);
  assert.deepEqual(await publicBody(orphanSaved), { estado: "authorized", salvo: true, handoff: false });
  assertNoStoredToken(orphanEnv.MUS.m.get(`mus-auth:${orphanFallbackBody.id}`), "KV fallback session after save");
  const orphanConsume = await consumeAuth(orphanEnv, orphanFallbackBody.id, orphanSecret);
  assert.equal(orphanConsume.status, 409);
  assert.deepEqual(await publicBody(orphanConsume), { erro: "entrega de credencial desabilitada", handoff: false });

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

// Opus P2-2: per-IP rate limiting on GET /musica/v1/auth/<id>?consume=1 (unit + real worker.fetch wiring).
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
  // Within limit: invalid/wrong secrets still return 403.
  for (let i = 0; i < MUSIC_AUTH_CONSUME_LIMIT; i++) {
    const r = await consumeAuth(authEnv, limId, wrong, ipLimiter, attackerIp, clock);
    assert.equal(r.status, 403);
    await publicBody(r);
  }
  const callsBefore429 = authEnv.MUSICA_PAIR.calls.length;
  // Exceeded limit: both wrong and valid secret from attackerIp get 429 without touching DO.
  for (const candidate of [wrong, limSecret]) {
    const throttled = await consumeAuth(authEnv, limId, candidate, ipLimiter, attackerIp, clock);
    assert.equal(throttled.status, 429);
    assert.equal((await publicBody(throttled)).erro, "muitos pedidos");
  }
  assert.equal(authEnv.MUSICA_PAIR.calls.length, callsBefore429, "rate-limited consume must not hit DO");
  // Non-consume status polling is not blocked by consume rate limit.
  const pollStatus = await readAuth(authEnv, limId, "", undefined, ipLimiter, attackerIp, clock);
  assert.equal(pollStatus.status, 200);
  assert.deepEqual(await publicBody(pollStatus), { estado: "authorized", salvo: true, handoff: false });
  // Different IP with valid secret gets 409 (handoff disabled, never returns token) even under concurrent requests.
  const concRes = await Promise.all([
    consumeAuth(authEnv, limId, limSecret, ipLimiter, otherIp, clock),
    consumeAuth(authEnv, limId, limSecret, ipLimiter, otherIp, clock),
  ]);
  for (const r of concRes) {
    assert.equal(r.status, 409);
    assert.deepEqual(await publicBody(r), { erro: "entrega de credencial desabilitada", handoff: false });
  }
  // After window advances, attackerIp recovers (409 on valid secret, never 429 or token).
  const recoveredConsume = await consumeAuth(authEnv, limId, limSecret, ipLimiter, attackerIp,
    clock + MUSIC_AUTH_CONSUME_WINDOW * 1000);
  assert.equal(recoveredConsume.status, 409);
  assert.deepEqual(await publicBody(recoveredConsume), { erro: "entrega de credencial desabilitada", handoff: false });
  // Limiter failure fails closed with 503 without reaching DO or leaking.
  const callsBeforeLimErr = authEnv.MUSICA_PAIR.calls.length;
  const limErr = await consumeAuth(authEnv, limId, limSecret,
    async () => { throw new Error(`db down ${limSecret} ${userToken}`); }, otherIp, clock);
  assert.equal(limErr.status, 503);
  await publicBody(limErr);
  assert.equal(authEnv.MUSICA_PAIR.calls.length, callsBeforeLimErr);

  // Opus R1 P2-D: real wiring of limitar through worker.fetch (src/index.js) on GET /musica/v1/auth/<id>?consume=1.
  const mockLimitDb = () => {
    const rows = new Map();
    const calls = [];
    return {
      rows,
      calls,
      prepare(sql) {
        assert.match(sql, /INSERT INTO limite/);
        return {
          bind(chave, janela, expira) {
            calls.push({ chave, janela, expira });
            return {
              async first() {
                const cur = rows.get(chave);
                const n = cur && cur.janela >= janela ? cur.n + 1 : 1;
                rows.set(chave, {
                  chave,
                  janela: Math.max(cur?.janela ?? janela, janela),
                  n,
                  expira: Math.max(cur?.expira ?? expira, expira),
                });
                return { n };
              },
            };
          },
        };
      },
    };
  };
  const db = mockLimitDb();
  const workerEnv = { ...appleEnv, DB: db, MUS: kv(), MUSICA_PAIR: pairNs() };
  const workerSecret = newSecret();
  privateValues.add(workerSecret);
  privateValues.add(digest(workerSecret));
  const wCreateRes = await worker.fetch(new Request("https://fixture.test/musica/v1/auth", {
    method: "POST",
    headers: { "content-type": "application/json", "cf-connecting-ip": "198.51.100.77" },
    body: JSON.stringify({ albumId: "10", secret: workerSecret }),
  }), workerEnv);
  assert.equal(wCreateRes.status, 200);
  const wCreated = await publicBody(wCreateRes);
  assert.equal(wCreated.handoff, false);
  const workerConsumeReq = (ip, sec) => worker.fetch(
    new Request(`https://fixture.test/musica/v1/auth/${wCreated.id}?consume=1`, {
      headers: { "cf-connecting-ip": ip, ...(sec ? { "x-nuvio-pair-secret": sec } : {}) },
    }), workerEnv);
  // First 19 wrong-secret attempts -> 403; 20th with valid secret -> 409 (handoff disabled, no token).
  for (let i = 0; i < MUSIC_AUTH_CONSUME_LIMIT - 1; i++) {
    const r = await workerConsumeReq("198.51.100.77", wrong);
    assert.equal(r.status, 403);
    await publicBody(r);
  }
  const wValidConsume = await workerConsumeReq("198.51.100.77", workerSecret);
  assert.equal(wValidConsume.status, 409);
  assert.deepEqual(await publicBody(wValidConsume), { erro: "entrega de credencial desabilitada", handoff: false });
  assert.equal(db.calls.filter((c) => c.chave === "musica-auth-consume:198.51.100.77").length, MUSIC_AUTH_CONSUME_LIMIT);
  // 21st request from same IP hits real limitar in index.js -> 429 without touching DO.
  const workerDoCallsBefore429 = workerEnv.MUSICA_PAIR.calls.length;
  const wThrottled = await workerConsumeReq("198.51.100.77", workerSecret);
  assert.equal(wThrottled.status, 429);
  assert.equal((await publicBody(wThrottled)).erro, "muitos pedidos");
  assert.equal(workerEnv.MUSICA_PAIR.calls.length, workerDoCallsBefore429);
  // Different cf-connecting-ip still passes real limitar and receives 409 (valid secret).
  const wOtherIp = await workerConsumeReq("203.0.113.88", workerSecret);
  assert.equal(wOtherIp.status, 409);
  assert.deepEqual(await publicBody(wOtherIp), { erro: "entrega de credencial desabilitada", handoff: false });
  // Broken DB fails closed with 503 via real worker.fetch without touching DO.
  const brokenDbEnv = {
    ...workerEnv,
    DB: { prepare: () => { throw new Error(`d1 down ${workerSecret} ${userToken}`); } },
  };
  const workerDoCallsBefore503 = workerEnv.MUSICA_PAIR.calls.length;
  const wDbDown = await worker.fetch(
    new Request(`https://fixture.test/musica/v1/auth/${wCreated.id}?consume=1`, {
      headers: { "cf-connecting-ip": "203.0.113.89", "x-nuvio-pair-secret": workerSecret },
    }), brokenDbEnv);
  assert.equal(wDbDown.status, 503);
  await publicBody(wDbDown);
  assert.equal(workerEnv.MUSICA_PAIR.calls.length, workerDoCallsBefore503);
}

globalThis.console = originalConsole;
assert.ok(!leakedLog, "sensitive pairing log");
console.log("ok MusicKit discard-after-save: zero token persistence (DO/KV), handoff:false everywhere, unconditional 409 on consume");
console.log("ok MusicKit public id alone, query-only, invalid/wrong secret and legacy session -> 403; no-store; strict albumId binding");
console.log("ok MusicKit P2 hardening: DO setAlarm/cleanup errors, fresh KV fallback id without DO shadowing, real worker.fetch consume rate limit");
