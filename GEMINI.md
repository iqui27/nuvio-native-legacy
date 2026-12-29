# Gemini — Nuvio Native Legacy

Aplicativo nativo em C/SDL2/GLES2. Android usa Kotlin/Media3; nao e uma aplicacao web. Leia README.md e as instrucoes especificas do diretorio antes de editar.

## Builds e pendencias de UI

Siga [docs/automacao/GEMINI-UI.md](docs/automacao/GEMINI-UI.md). Ponto de entrada, a partir da raiz:

```sh
python tools/ui-review.py --target desktop doctor
python tools/ui-review.py --target android doctor
```

- Neste Windows, use `powershell -NoProfile -ExecutionPolicy Bypass -File tools/wsl-ui.ps1 doctor` e substitua doctor por build/run/key/capture. O wrapper usa WSL `Nuvio-UI`, usuario `nuvio`, no mesmo checkout. `run` permanece aberto; capture em outro terminal.
- Para dados reais: configure o servidor pelo local.properties ignorado, recompile e use `tools/wsl-ui.ps1 run --account`. Autorize pelo QR/codigo do proprio app. A sessao persiste em build/ui-review/account-profile; nao leia nem copie tokens de outra maquina.
- Desktop: Linux/WSL com display ou macOS, preview para UI de TV. Reutiliza tools/linux.sh e tools/mac.sh.
- Antigravity: `powershell -NoProfile -ExecutionPolicy Bypass -File tools/start-antigravity.ps1` abre `agy --remote-control` no projeto. Login Google deve ser concluido no CLI; confira o estado antes de afirmar que o controle remoto esta conectado.
- Android: build existente tools/android.sh --debug-only em macOS/Linux preparado; Windows pode instalar, navegar e capturar com ADB. APKs atuais incluem ARM64 e ARMv7; emulador x86_64 nao e alvo desses APKs.
- Nao substituir validacao de layout Mobile por captura do preview TV.
- Evidencia local em build/ui-review/<pendencia>/<timestamp-UTC>/: PNG + evidence.json. Nao versionar imagens de conta, tokens ou logs privados.
- Cada captura exige uma nota com passos, modo TV/Mobile e origem do binario/APK. O commit do checkout nao prova qual binario estava aberto.
- Conferir visualmente a imagem gerada antes de afirmar que uma pendencia foi resolvida. Comparar antes/depois no mesmo dispositivo, modo, resolucao e estado.
- Se faltar ferramenta, dispositivo, login ou dado para reproduzir, informar o bloqueio real. Nao declarar build ou validacao visual aprovados sem executar.
- Nao publicar release, usar assinatura de producao ou alterar credenciais para uma revisao de UI.
