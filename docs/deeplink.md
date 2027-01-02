# Deep links

Other apps, launchers, Google TV and `adb` can open content in Nuvio Legacy.
Parser: `src/deeplink.c` (tests: `bash tests/deeplink.sh`, and
`bash tests/deeplink_perfil.sh` for `profile=N`).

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

## Opening on a given profile (`profile=N`)

`N` is the Nuvio profile index (`profile_index`: 1, 2, ...). Any link takes it
as a query parameter:

```
nuvio-legacy://meta/movie/tt0111161?profile=2
nuvio-legacy://play/series/tt0944947/1/1?profile=2
nuvio-legacy://play/movie/tt0111161?t=754&profile=2
```

- Cold start: the "Who's watching?" screen picks that profile by itself, then the
  link opens. The screen stays up until the account confirms which profiles
  have a PIN.
- App already on another profile: it switches the same way "Switch profile" does
  (playback is closed first), then opens the link.
- The profile has a PIN: it is asked for, as in the chooser. A link for profile
  `N` only opens on profile `N`: if the PIN is abandoned and another profile is
  used, the link is dropped with a notice.
- Missing, invalid or unknown number: ignored, the link behaves as above.
- A key press or tap between the link and the switch cancels the automatic
  switch; the link then opens only if profile `N` ends up in use.

`tvprofile=` is a different parameter: it is what the app's own Android TV
Home cards carry, and it never switches profiles.

## Android

For a launch with no link (the app icon in a launcher), pass the same number as
an int extra named `profile`. On a link without `profile=`, the extra applies
too; with both, the link wins. A task reopened from the recent apps list ignores
the profile of its old intent.

```
adb shell am start -n space.nuvio.nativelegacy/.NuvioActivity --ei profile 2
adb shell am start -a android.intent.action.VIEW -d 'nuvio-legacy://meta/movie/tt0111161?profile=2' space.nuvio.nativelegacy
```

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
