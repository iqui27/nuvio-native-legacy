# Deep links

Other apps, launchers, Google TV and `adb` can open content in Nuvio Legacy.
Parser: `src/deeplink.c` (test: `bash tests/deeplink.sh`).

| URL | Opens |
|---|---|
| `nuvio-legacy://meta/{movie\|series}/{id}` | title page |
| `nuvio-legacy://play/{movie\|series}/{id}` | title page, then Play |
| `nuvio-legacy://play/series/{id}/{season}/{episode}` | title page, Play on that episode |
| `nuvio-legacy://play/...?t={seconds}` | same, and playback starts at that second (marked scene; needs an IMDb `tt` id) |
| `nuvio-legacy://search?q=text` | Search screen with `text` |
| `stremio:///detail/{type}/{id}[/{videoId}]` | title page (`videoId` ignored) |
| `https://[www.\|m.]imdb.com/title/tt...` | title page |

`{id}` is an IMDb id (`tt0111161`), a TMDB id (`603`) or `tmdb:603`.
`type` is `movie` or `series` (`tv`/`show` accepted); it only matters for TMDB ids.
`q` is URL-encoded (`+` and `%XX`), cut at 95 bytes.

Rules: URLs over 512 bytes, unknown hosts/paths, non-numeric or out-of-range
season/episode, ids outside `tt\d+` / digits, empty `q` are ignored silently.
A link that arrives on the login or profile screen is kept until the app is in.
A link replaces whatever is open (player included); the newest link wins.
Play needs the title in the catalog (or already loaded): otherwise it only
opens the page. `stremio://` is also claimed by the Stremio app if installed.

## Android

Intent filters (VIEW, DEFAULT+BROWSABLE) live on `NuvioActivity` (not on the icon
`activity-alias`es, which are launcher-only). Cold start reads the intent in
`onCreate`, warm start in `onNewIntent` (`singleTask`); both call
`nativeDeepLink`, which posts to the C router.

```
adb shell am start -a android.intent.action.VIEW -d 'nuvio-legacy://meta/movie/tt0111161' space.nuvio.nativelegacy
adb shell am start -a android.intent.action.VIEW -d 'nuvio-legacy://play/series/tt0944947/1/1' space.nuvio.nativelegacy
adb shell am start -a android.intent.action.VIEW -d 'nuvio-legacy://search?q=the+matrix' space.nuvio.nativelegacy
```

## webOS

Cold start: the SAM launches the app with a JSON in `argv[1]` that wraps the launch
params: `{"event":"launch",...,"parameters":{"contentTarget":"..."}}` (seen on an
LG C2, webOS 10.3.1). `main.c` looks in `parameters`, then in the root, for
`contentTarget` (the key the official Nuvio TV and the Tizen side, #807, use) or
`url` and hands it to `deeplink_postar()`. The C side is platform-neutral already.

```
luna-send -n 1 luna://com.webos.applicationManager/launch '{"id":"space.nuvio.native.legacy","params":{"contentTarget":"nuvio-legacy://play/series/tt0903747/2/5"}}'
```

A launcher can close the app and relaunch it with the link to resume an episode.

TODO: warm relaunch (app already running). webOS delivers the new params with a
`relaunch` event / `webOSLaunch`; getting them through SDL on webOS is still open.

## Tizen

TODO: not wired (#807). Same `contentTarget`/`url` field; the C side is ready.
