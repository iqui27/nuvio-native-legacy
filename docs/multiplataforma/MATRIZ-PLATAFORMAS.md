# Matriz de Orquestração Multiplataforma — Nuvio 2.1 (M1)

> **Base oficial:** `origin/integracao/2.1` (`f3a8bddb5e2496fb2c2b30631034ab79dfd23172`)
> **Branch de constituição:** `feat/mp-estilo-multiplataforma`
> **Constituição visual:** [`ESTILO-NUVIO-2.1.md`](ESTILO-NUVIO-2.1.md)
> **Pacote local de referências (fora do git):** `/home/ubuntu/nuvio-multiplatform/` (`macmini-docs/`, `repo-refs/`, `ios27-sketch/INDEX.md`, `evidencias/<plat>/`)

## Inventário de Máquinas & Ferramentas (verificado em 2026-12-29)

| Host / Ferramenta | Acesso | Recursos Confirmados | Lock / Isolamento Obrigatório |
|---|---|---|---|
| `ibm-ephemeral` (local) | direto | Linux ARM64, `clang`, `gcc`, `python3`, `~/emsdk`, `pen` CLI `0.3.26`, `nuvio-ios27.sketch` indexado | Worktrees isoladas (`t3_worktree_handoff` ou `/home/ubuntu/nuvio-wt/mp-<plat>`) |
| `macbook-pro-de-henrique` | `ssh hrocha@macbook-pro-de-henrique` | Xcode `27.3` (`macosx27.3`, `iphoneos27.3`, `iphonesimulator27.3`, `appletvos27.3`, `appletvsimulator27.3`), `mingw-w64` (`x86_64-w64-mingw32-gcc`), `cmake`, `ninja`, `Sketch Beta.app`/`sketchtool`, sims iOS `27.2` (`AF Duo 27.2`, `iPhone 17`, `iPhone Duo 2`, `iPhone DuoTest`), AVDs (`nuvio-tv`, `nv-celular`, `nv-dobravel`) | **Worktree única `/tmp/wt-mp-<plat>` + lock `/tmp/nuvio-mp-mac.lock`**; nunca tocar `/Volumes/PlayportWork/nuvio-21/nv-21-int` nem `~/.nuvio` |
| `macmini` | via hop MacBook Pro (`ssh macmini`) | `/Volumes/Cache - 2/Nuvio/` (`componentes2.lib.pen`, `Fluxo*.pen`, `docs/`) | Somente leitura (docs já copiados para `/home/ubuntu/nuvio-multiplatform/macmini-docs/`) |
| PC Windows (`Henrique`) | via hop MacBook Pro (`ssh henri@100.107.162.84`) | `C:\nuvio\` (`run-win-preview.ps1`, `winshot.ps1`, `dados-teste`, `win64`, `preview-tv`), `python`, `git` | **Usar somente `C:\nuvio\dados-teste`**; nunca tocar `%APPDATA%\Nuvio` |

---

## Tabela das 7 Frentes

| # | Plataforma | Thread | Branch | Documento de Estilo Alvo | Escopo de Código | Máquina de Build / Prova | Status / Pendência Física |
|---:|---|---|---|---|---|---|---|
| 1 | **Windows Desktop** | [Primeiro marco do Windows Desktop](t3-thread://v2/52574cb5-4ac1-401c-b26d-ed241d99e2a3/b1f16ffd-5c91-4fab-b609-0783506b7c95) | `feat/mp-windows-m1` | `docs/multiplataforma/windows-desktop-estilo.md` | `_WIN32`, `NV_DESKTOP_UI`, `src/windows_gl.h`, `tools/windows.sh`, `tools/windows-compat/` | Cross-compile MinGW no MacBook Pro + teste real no PC Windows `100.107.162.84` | M1 disparado; evidências em `evidencias/windows/` |
| 2 | **macOS Desktop** | [Primeiro marco do macOS Desktop](t3-thread://v2/52574cb5-4ac1-401c-b26d-ed241d99e2a3/a5f21af7-02e3-4b3a-b501-2bdd23a4be8d) | `feat/mp-macos-m1` | `docs/multiplataforma/macos-desktop-estilo.md` | `__APPLE__`, `src/desktop_mac.m`, `NV_DESKTOP_UI`, `tools/mac*.sh` | Build/gates `macos` + capturas nativas no MacBook Pro (`NUVIO_DADOS` isolado) | M1 disparado; evidências em `evidencias/macos/` |
| 3 | **iOS 2.1** | [Primeiro marco do iOS 2.1](t3-thread://v2/52574cb5-4ac1-401c-b26d-ed241d99e2a3/48c70cfe-c091-4df8-8df1-78fab3cb1816) | `feat/mp-ios-m1` | `docs/multiplataforma/ios-estilo.md` | `ios/`, `src/ios.h`, guardas `NV_IOS` (+ coord. `NV_TOUCH_UI`) | Xcode 27.3 no MacBook Pro + sims `AF Duo 27.2`, `iPhone 17`, `iPhone Duo 2` + `sketchtool` | M1 disparado; evidências em `evidencias/ios/` |
| 4 | **Android Mobile 2.1** | [Android Mobile 2.1](t3-thread://v2/52574cb5-4ac1-401c-b26d-ed241d99e2a3/f75156e6-5103-4de2-86bd-08410857179b) | `feat/mp-android-mobile-m1` | `docs/multiplataforma/android-mobile-estilo.md` | `android/`, guardas Android Mobile / `NV_TOUCH_UI` (preservando Android TV) | Gradle/NDK no MacBook Pro + AVDs `nv-celular` e `nv-dobravel` | M1 disparado; evidências em `evidencias/android-mobile/` (não tocar `192.168.1.34` nem TCL `192.168.1.128`) |
| 5 | **Apple TV (tvOS)** | [Versão para Apple TV](t3-thread://v2/52574cb5-4ac1-401c-b26d-ed241d99e2a3/e47ebda3-3ac4-4b8b-8086-dcf82208338f) | `feat/mp-tvos-m1` | `docs/multiplataforma/tvos-estilo.md` | `tvos/` (novo alvo independente do zero), guardas `NV_TVOS` | Xcode 27.3 (`appletvsimulator27.3` / `appletvos27.3`) no MacBook Pro + gates portáteis na IBM | M1 disparado; runtime tvOS pode precisar download no MacBook Pro; validar hardware Apple TV depois |
| 6 | **VIDAA OS** | [Suporte ao VIDAA OS](t3-thread://v2/52574cb5-4ac1-401c-b26d-ed241d99e2a3/af8b1fb1-78f5-4f4f-ba64-3244b946007e) | `feat/mp-vidaa-m1` | `docs/multiplataforma/vidaa-estilo.md` | `tools/vidaa-*`, guardas `__EMSCRIPTEN__` | Build MT/ST local na IBM (`~/emsdk`) + servidor COOP/COEP e sem headers + browser headless | M1 disparado; aceite final exige TV Hisense real |
| 7 | **Roku** | [Primeiro marco para Roku](t3-thread://v2/52574cb5-4ac1-401c-b26d-ed241d99e2a3/e1fba6bf-971e-4a33-9985-17c309bd76ed) | `feat/mp-roku-m1` | `docs/multiplataforma/roku-estilo.md` | **`roku/` (100% isolado, zero C)** | Validação XML + sintaxe BrightScript + empacotamento sideload na IBM | M1 disparado; aceite final exige Roku físico (sideload) |

---

## Colisões Conhecidas e Travas de Coordenação

1. **PR aberto `#1547` (*Página corrida*):** toca `src/detail.c`, `src/app.c`, `src/ajustes.c`, `src/corrida*.inc`, `src/idioma_*.h`. Evitar edições estruturais nesses arquivos; se inevitável, isolar em `#ifdef` de plataforma e reportar à coordenação.
2. **Par Windows ↔ macOS (`NV_DESKTOP_UI`):** arquivos compartilhados de desktop (`src/desktop.h`, `src/ajustes_desktop.inc`, `src/perfilsel_desktop.inc`, `src/streams_desktop.inc`) exigem coordenação; preferir `src/desktop_mac.m` / `tools/mac*.sh` para macOS e `_WIN32` / `src/windows_gl.h` / `tools/windows*` para Windows.
3. **Par iOS ↔ Android Mobile (`NV_TOUCH_UI`):** alterações em `src/layout.c` ou gestos compartilhados devem ser mínimas, atrás de `#ifdef` específico quando divergirem, e explicitamente listadas no relatório final.
4. **Lock único do MacBook Pro (`/tmp/nuvio-mp-mac.lock`):** apenas 1 build/simulador/AVD pesado por vez no MacBook Pro para evitar contenda de disco, CPU, memória e Xcode DerivedData.
5. **Tizen WGT:** permanentemente descontinuado; ignorar em todas as frentes.
