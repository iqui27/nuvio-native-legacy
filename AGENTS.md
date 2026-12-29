# Agent instructions

Read [GEMINI.md](GEMINI.md) and [the UI build/capture workflow](docs/automacao/GEMINI-UI.md) before working on UI issues.

On this Windows host, use `tools/wsl-ui.ps1` for the native TV preview and `tools/ui-review.py --target android` for ADB operations. Keep build logs and screenshots in ignored `build/` directories. Capture and inspect real before/after images before reporting a UI fix as visually validated.
