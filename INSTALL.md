# Installing on another TV

## Which Nuvio version should you use on your TV?

Check the system and version in the TV settings. The available version depends
on the platform. The latest stable version is **2.0.8** for Samsung, LG and
Android TV; opening the VIDAA browser loads 2.0.0. Version 2.1.0 was published
by mistake before it was finished — its Tizen 6+ TPKs do not include the engine
library — and must not be installed. The corrected 2.1 will be announced when
the packages are republished.

The `/tv/` address opens the VIDAA app on TVs and projectors, including from
shortcuts. Keep that direct opening.

### Samsung · Tizen

Use the native **TPK** package from version **2.0.8**. The WGT format is discontinued,
even if it still appears in older instructions or downloads. Choose by the Tizen
version installed on the TV.

| Tizen version | File in version 2.0.8 |
| --- | --- |
| 3.0 or earlier | No compatible package |
| 4.0, 5.0 or 5.5 | `Nuvio-2.0.8-NuvioTpk40.tpk` |
| 6.0 | `Nuvio-2.0.8-NuvioTpk60.tpk` |
| 6.5 or 7.0 | `Nuvio-2.0.8-NuvioTpk65.tpk` |
| 8.0, 9.0 or 10 | `Nuvio-2.0.8-NuvioTpk.tpk` |

Download only the matching `.tpk` file. The app uses the `.so` files for
automatic updates.

**How to install.** Tizen does not accept a TPK without a recognized signature.
The home path is **Apps2Samsung** (or Tizen Studio with your own certificate):
it signs the `.tpk` with a developer certificate and installs it over the
network, with the TV in developer mode. Follow the steps of the tool you choose.

[See Samsung 2.0.8 packages](https://github.com/iqui27/nuvio-native-legacy/releases/tag/v2.0.8)

### LG · webOS

Use the standard **IPK** (`space.nuvio.native.legacy_2.0.8_arm.ipk`) on webOS 3
or later. The `arm-highcache.ipk` variant increases the image cache and needs
at least 2 GB of RAM. Version 2.1 is not yet available for LG.

**How to install.** On webOS, the home path is the **Homebrew Channel** with
the TV in Developer Mode. Inside Homebrew Channel, open the repository settings
and add
`https://github.com/iqui27/nuvio-native-legacy/releases/latest/download/repo.json`;
Nuvio then appears in the alternative store list. The `.ipk` can also be
installed with `webosbrew`/Device Manager. Follow the steps of the tool you
choose.

[See LG 2.0.8 packages](https://github.com/iqui27/nuvio-native-legacy/releases/tag/v2.0.8)

### Android TV and Google TV

On ARM devices, choose the **APK** `Nuvio-2.0.8-android.apk`, which includes 32-
and 64-bit. If you prefer the Lite APK, choose `lite-armv7` for 32-bit Android
or `lite-arm64` for 64-bit Android. Lite does not include the P2P engine
(torrent search is left out); prefer the full APK when the device has space.
Version 2.1 for Android TV is not yet available.

[See Android 2.0.8 packages](https://github.com/iqui27/nuvio-native-legacy/releases/tag/v2.0.8)

### Hisense · VIDAA experimental

Open Nuvio in the TV or projector browser. Save the address below in bookmarks
to follow updates. If you already use a shortcut to that address, keep using it.
The hosted version is 2.0.0 and is updated separately from the install packages.

[Open Nuvio on VIDAA](https://nuvio-tv.henriquef29.workers.dev/tv/)

---

Download the `.ipk` (**~47 MB**) from the
[releases page](https://github.com/iqui27/nuvio-native-legacy/releases/latest),
or build it yourself:

```bash
bash tools/arm.sh --ipk
```

The package contains **no credentials**. `tools/testa-ipk.sh` proves it, and
`arm.sh` aborts and deletes the package if one appears.

---

---

## Hisense VIDAA (Experimental)

VIDAA apps are web-based, hosted at a URL. Nuvio is available at:

**`https://nuvio-tv.henriquef29.workers.dev/tv/`**

Two builds are available; the TV picks automatically:
- **Multithreaded (mt)** — uses SharedArrayBuffer, faster if supported
- **Single-threaded (st)** — fallback for older TVs

### Option A: Bookmark (simplest)

Open the TV browser and bookmark the URL above. No installation needed.

### Option B: Sideload with Developer Mode

For systems that require app to be in the official app list:

```bash
# Enable Developer Mode on TV: Settings > System > About > 1234
# Then run the installer:
sudo python3 tools/vidaa-instalar/instalar.py

# Or with custom IP:
sudo python3 tools/vidaa-instalar/instalar.py --ip 192.168.1.100
```

This creates a local DNS/HTTPS server that mimics vidaahub.com, allowing the TV
to call `Hisense_installApp()`. After installation, change DNS back to automatic.

See `tools/vidaa-instalar/README.md` for detailed instructions.


## Do you need root? No. But read the LS2 caveat.

| | Developer Mode | Homebrew Channel | Root |
|---|---|---|---|
| Root required | no | no, to install the channel | yes |
| Lifetime | **50 h session**, renewable | permanent | permanent |
| LG developer account | required | only to install the channel | no |
| Install with | `ares-install` | from the TV itself | `bash tools/arm.sh` |

### Which webOS versions

webOS **4.x** is measured, on a C9. webOS **5+** is reported working by users.
webOS **3.x** is reported working by testers (webOS 3.4.3) and uses the **same
package** as everyone else. Many of those sets can't decode H.265 or HDR and have
little free RAM, so pick H.264 sources when you can.

### Developer Mode

```bash
ares-setup-device
ares-install space.nuvio.native.legacy_<version>_arm.ipk -d <name>
ares-launch space.nuvio.native.legacy -d <name>
```

`tools/arm.sh` is **not** the tool for this: it uses root over port 22 with a
password, while `ares-install` expects `prisoner@<ip>:9922`, the Developer Mode
ssh.

### Homebrew Channel

Install the `.ipk` through the channel. It puts apps in
`/media/developer/apps/usr/palm/applications/`, which is **exactly** the
directory this app runs from on the development TV — same directory, same
environment.

---

## The caveat that matters: LS2

The risk is not the installation. It is the **bus permission**.

This app talks directly to `luna://com.webos.media` and uses `libAcbAPI` to
drive the video plane. `src/video.c` records that the direct call to
`com.webos.service.tv.display` is **refused by the hub** even on the rooted TV
("Not permitted to send to com.webos.service.tv.display"), because of the role
the app registers under — which is why it goes through libAcbAPI instead, the
path the TV's own browser uses.

And the package **ships no LS2 role file**: only `appinfo.json`, with
`requiredPermissions: ["all"]`. So it depends on what the install directory
grants. On a rooted TV that is permissive. **On a TV without root, this has not
been measured.**

**Likely symptom if it is not granted:** the UI opens normally and video is a
black screen, with or without audio — exactly the failure mode `video.c`
describes when ACB cannot bring up the plane.

What argues in favour, as evidence rather than a promise: this TV runs
`com.limelight.webos` (Moonlight, a **native** app with a media pipeline) and
`org.webosbrew.hbchannel` from the same directory. A native video app
distributed that way works on the device.

**How to settle it:** run it on a TV without root. That cannot be answered from
here — this TV has no Developer Mode app installed and port 9922 is closed
(checked).

---

## What you get on first launch

1. **QR login.** The account code is 32 hex digits, which is why it is a QR and
   not something you type. The session is stored and the refresh token renews
   itself: you sign in once.
2. **Profile selection**, if the account has more than one.
3. Addons, layout settings, TMDB key and watch progress come **from the
   account**.
4. **Trakt is linked on the TV itself**: Settings → Account → Trakt. The account
   does not store a Trakt credential (measured:
   `sync_pull_provider_credentials` returns tmdb, mdblist, animeskip, introdb and
   the debrid providers, never `trakt`). The Trakt code is 8 characters and easy
   to type on a phone.
5. **Simkl** can be linked too, but no screen in this app consumes Simkl yet —
   it exists so the credential reaches the account and from there the web app.

## What still bothers me

- **~47 MB**, nearly all prebaked artwork, so the home screen has something to
  show before you sign in. It used to be 175 MB and to carry the packager's own
  catalogue and addon keys; `arm.sh` now excludes every personal file and
  verifies the exclusion against the finished package, deleting it if one
  appears.
- **50 h** sessions in Developer Mode. LG's limit, not the app's.
- The package uses the id `space.nuvio.native.legacy` so it can coexist with the
  web app (`space.nuvio.webos`) on the same TV. See PORT-LEGACY.md.
