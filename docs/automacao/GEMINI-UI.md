# Build e evidencias de UI para Gemini

Execute os comandos na raiz do repositorio. O utilitario usa Python 3 e biblioteca padrao, sem pacote adicional. `doctor` exibe um inventario; retornar zero nao significa que todas as dependencias estejam presentes.

## Windows: preparar e usar

Instalacao das ferramentas Android por usuario (JDK 17 portatil, SDK/NDK/CMake nas versoes do projeto):

```powershell
python tools/setup-ui-windows.py
```

O instalador baixa dos repositorios oficiais, verifica checksums, aceita as licencas do SDK e configura JAVA_HOME/ANDROID_HOME no ambiente do usuario. Abra um terminal novo depois. Ele nao instala ou apaga apps no telefone.

Com WSL 2 e VirtualMachinePlatform instalados, prepare a distribuicao dedicada Ubuntu 24.04 `Nuvio-UI`, usuario Linux `nuvio`:

```powershell
python tools/setup-wsl-ui.py
powershell -NoProfile -ExecutionPolicy Bypass -File tools/wsl-ui.ps1 doctor
powershell -NoProfile -ExecutionPolicy Bypass -File tools/wsl-ui.ps1 build
powershell -NoProfile -ExecutionPolicy Bypass -File tools/wsl-ui.ps1 run
```

`setup-wsl-ui.py` baixa a imagem oficial listada no manifesto Microsoft WSL e confere SHA-256 antes da importacao. Instala as dependencias SDL, compilador e ferramentas de captura na distribuicao. Nao substitui outras distribuicoes. Todos os comandos do wrapper usam o mesmo usuario e o mesmo checkout montado do Windows. Os scripts Bash usam LF conforme .gitattributes.

Em outro terminal, com o preview aberto:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/wsl-ui.ps1 key down
powershell -NoProfile -ExecutionPolicy Bypass -File tools/wsl-ui.ps1 capture --issue ui-123 --screen antes --note "Home, TV, preview local"
```

## Antigravity CLI com Remote Control

Instale o pacote oficial e abra a sessao no projeto:

```powershell
winget install --id Google.AntigravityCLI --exact --source winget
powershell -NoProfile -ExecutionPolicy Bypass -File tools/start-antigravity.ps1
```

O launcher chama `agy --remote-control`, atualiza Java/SDK a partir do ambiente do usuario e mantem as permissoes normais do CLI. No primeiro uso, conclua o login Google na janela interativa. Abrir o processo nao significa que o controle remoto ja esteja autenticado.

Para um daemon independente da janela, depois do login:

```powershell
agy remote-control start --session --name nuvio-windows
agy remote-control status
```

`--session` limita o daemon a sessao do Windows. Para encerrar: `agy remote-control stop`. Nao abra varias sessoes de build/captura ao mesmo tempo; o app desktop usa um unico protocolo de arquivos em /tmp.

## Escolha do alvo

| Objetivo | Execucao | Captura |
| --- | --- | --- |
| UI geral de TV | Preview nativo Linux/WSL ou Mac | Framebuffer do proprio app convertido de BMP para PNG |
| Android TV ou Mobile | APK strictdebug em dispositivo ARM compativel | ADB screencap do dispositivo |
| Comportamento especifico LG/Samsung | Build e dispositivo da plataforma | Usar fluxo especifico da plataforma; este utilitario nao conecta a TVs por SSH |

O preview desktop nao reproduz o player de video nem comprova comportamento de Android, LG ou Samsung. Para tela Mobile use o APK e confira Ajustes > Aparencia > Modo de interface. APKs atuais sao ARM64/ARMv7; nao assumir suporte ao emulador x86_64.

## 1. Verificar ambiente

```sh
python tools/ui-review.py --target desktop doctor
python tools/ui-review.py --target android doctor
```

Linux/WSL: compilador C, pkg-config, SDL2, SDL2_image, SDL2_ttf, GLES2, EGL, zlib e sessao grafica. Exemplo Ubuntu/Debian:

```sh
sudo apt-get install build-essential pkg-config libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libgles2-mesa-dev libegl1-mesa-dev zlib1g-dev
```

No Windows o preview precisa de WSL com distribuicao Linux e display (WSLg, quando disponivel). Instalar WSL pode exigir privilegios e reinicio. Rode Python, build, app e captura dentro da mesma distribuicao. O utilitario nao instala ferramentas nem inicia uma distribuicao automaticamente.

Mac: Xcode Command Line Tools, dependencias SDL2/SDL2_image/SDL2_ttf no Homebrew em /opt/homebrew e requisitos do tools/mac.sh, incluindo Rust por padrao. O preview reutiliza o build existente.

Android build: JDK 17, SDK platform 35, build-tools 35.0.0, NDK 27.2.12479018 e CMake 3.22.1. Configure JAVA_HOME e ANDROID_HOME. tools/android.sh tambem prepara SDL, arte, FFmpeg e Rust, e exige as libs nativas de ~/.cache/nuvio-android/prefix; veja tools/android/deps.sh e tools/android/ffmpeg-android.sh. Nao contornar a verificacao de libcurl para produzir evidencia com imagens quebradas. Configuracao de servidor vem de tools/env.sh; nao copiar segredos para o Git. O build pode precisar de rede e caches privados do motor P2P.

Windows/ADB: instale platform-tools e build-tools 35.0.0, configure ANDROID_HOME, conecte um Android ARM e autorize depuracao USB. O utilitario procura ADB no PATH e no SDK (incluindo %LOCALAPPDATA%/Android/Sdk). O build Android por Git Bash/Windows nao foi validado; use um host macOS/Linux preparado para gerar o APK, e transfira o artefato para o Windows.

## 2. Compilar e abrir

Preview de TV:

```sh
python tools/ui-review.py --target desktop build
python tools/ui-review.py --target desktop run
```

`build` compila pelo script existente; `run` abre o binario ja compilado e permanece em primeiro plano. Depois de alterar fontes, execute `build` novamente antes de `run`. Mantenha esse terminal aberto e use outro para navegar/capturar. O perfil de preview fica em build/ui-review/profile, separado da conta habitual. Abra apenas uma instancia: o protocolo existente usa arquivos compartilhados em /tmp.

Android, em host de build preparado:

```sh
python tools/ui-review.py --target android build
```

APKs em build/android/. Para instalar e abrir no host com ADB, substitua o caminho pelo arquivo realmente gerado:

```sh
python tools/ui-review.py --target android install /caminho/Nuvio-VERSAO-android-debug.apk
python tools/ui-review.py --target android run
```

O comando install verifica com aapt que o applicationId e space.nuvio.nativelegacy.strictdebug. Usa adb install -r, sem desinstalar ou apagar dados. Se a assinatura for incompatível, pare e reporte; nao limpar o app para contornar. Login, configuracao e addons necessarios a reproducao devem estar disponiveis no perfil de debug.

Com mais de um dispositivo, informe `--serial SERIAL` antes do subcomando em todos os comandos Android. Exemplo:

```sh
python tools/ui-review.py --target android --serial SERIAL run
```

## Snapshot da integracao do MacBook

A copia local recebida por SSH fica em `build/integration-source/checkout`, referente a `integracao/2.1` @ `8bb53112d45e458a045cac03da058a82a675aa3e`. O manifesto de transferencia e o bundle ficam ao lado. Para usar essa versao sem trocar a branch do checkout principal:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/wsl-ui.ps1 build -Integration
powershell -NoProfile -ExecutionPolicy Bypass -File tools/wsl-ui.ps1 run -Integration --account
```

Use tambem `-Integration` em `key` e `capture` enquanto essa instancia estiver aberta. O `local.properties` privado continua somente na raiz principal e e passado por NUVIO_PROPERTIES; nao e incluido no snapshot versionado. A copia local tem scripts normalizados para LF e o utilitario de evidencia adicionado, portanto nao e uma arvore Git limpa. Feche outras instancias antes de abrir esta.

## Conta real no preview desktop

O modo padrao `run` pula login e sync. Para carregar dados reais, primeiro configure o `local.properties` ignorado pelo Git com as propriedades de servidor usadas pelo worktree de integracao. Confira a configuracao sem imprimir seus valores:

```sh
bash tools/env.sh --require-core > /dev/null
```

Recompile com `build`, feche a instancia de demonstracao e abra:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/wsl-ui.ps1 run --account
```

Isso habilita o login/sync reais e usa `build/ui-review/account-profile`, separado do perfil de demonstracao. Autorize o login pelo QR/codigo exibido no app. A sessao persiste nesse perfil; nao copie tokens do Mac nem publique arquivos desse diretorio. O preview desktop continua sem reproducao de video. Capturas com dados da conta sao privadas por padrao.

## 3. Navegar e capturar

Teclas disponiveis: up, down, left, right, ok, back. Execute uma de cada vez, aguardando a animacao antes da proxima:

```sh
python tools/ui-review.py --target desktop key down
python tools/ui-review.py --target desktop key ok
python tools/ui-review.py --target desktop capture --issue ui-123 --screen antes --note "Home > biblioteca; modo TV; binario compilado neste checkout pelo comando build"
```

Android usa o mesmo fluxo, trocando o alvo:

```sh
python tools/ui-review.py --target android key down
python tools/ui-review.py --target android capture --issue ui-123 --screen antes --note "Biblioteca; modo Mobile; modelo e resolucao; APK e SHA-256 informados pelo install"
```

Para toque/swipe em Android, use ADB direcionado explicitamente ao dispositivo e coordenadas observadas na captura (`adb -s SERIAL shell input tap X Y` / `input swipe X0 Y0 X1 Y1`). As coordenadas sao do dispositivo, nao do layout de TV. Capture novamente para conferir o estado.

A captura desktop espera um frame novo por ate 15 segundos (ajustavel com --timeout, maximo 60). A captura Android exige o app strictdebug em primeiro plano. Nenhuma captura e anexada/publicada automaticamente.

## 4. Registrar resultado por pendencia

Cada execucao cria build/ui-review/<issue>/<timestamp-UTC>/<screen>.png e evidence.json. O JSON registra commit e estado sujo do checkout, alvo, nota, hash da imagem e serial quando Android. Esses dados nao identificam automaticamente o commit do APK em execucao: registre a origem e o SHA-256 do artefato na nota.

Para uma pendencia, entregar:

- Passos reproduziveis, esperado e observado.
- Plataforma, dispositivo, resolucao, modo TV/Mobile e origem do build.
- Caminhos das imagens antes/depois e seus evidence.json.
- Comando de build e resultado efetivamente observado.
- Estado: validada visualmente, reproduzida ou bloqueada, com motivo concreto.

Abra os PNGs e confira o conteudo. Nao usar mockups como evidencia do app. Nao marcar como resolvido apenas porque compilou. Imagens e metadados ficam ignorados pelo Git dentro de build/.

## Validacao do utilitario

```sh
python -m unittest discover -s tests -p test_ui_review.py
```

Os testes verificam conversao do framebuffer, integridade e orientacao dos pixels, e os bloqueios contra capturas antigas e APK de producao; nao substituem um build e uma captura no dispositivo real.
