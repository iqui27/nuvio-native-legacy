# Nuvio 2.1 no macOS Desktop

O primeiro marco cobre Início, barra lateral, Busca e a janela do Mac. A reprodução, a distribuição e a notarização ficam fora deste marco. Base de leitura em 29/12/2026, `origin/integracao/2.1` em `ca7eccf17231df05c92082fd8dac68bed07582b6`. O avanço desde `f3a8bddb5` preservou a ponte do Mac, o layout, a Home, a Busca e os tokens.

## Referências e escolhas

O Sketch `nuvio-ios27.sketch` contém os grupos de 1440 × 900 `Mac · home`, `Mac · busca` e `Mac · busca · v2`. A ordem do menu segue as pranchas. Busca abre pelo primeiro destino ou por `⌘F`. O campo editável aparece na página de Busca. A barra de título da Home preserva os controles da janela e o botão da lateral. O estudo `mac_home()` de `design/ios-duo/gen.py` ainda mostra um segundo campo no título.

A matriz de estilo multiplataforma define as medidas de AppKit em pontos. Os papéis de cor, texto e movimento vêm da biblioteca `q9Z0u`, das decisões D02, D04, D11 e D17 e dos contratos de Home e Busca. O teclado da TV fica restrito ao fluxo de TV. O catálogo continua no desenho C do Nuvio.

## Código e limites

| Responsável | Comportamento observado |
| --- | --- |
| `tools/mac-pacote.sh` | Compila C e `src/desktop_mac.m` com Cocoa, SDL2, OpenGL, libmpv, `NV_DESKTOP_RELEASE`, `NV_DESKTOP_MPV`, `NV_DESKTOP_UI` e `NV_TOUCH_UI`. `tools/mac-mpv-bundle.py` determina arquiteturas e versão mínima pelas bibliotecas disponíveis. |
| `tools/mac.sh` | Compila a prévia de TV no Mac. Não inclui a ponte AppKit da interface desktop. |
| `src/desktop.h` e `src/main.c` | Selecionam dados, criam a janela redimensionável de alta resolução, convertem eventos SDL e aplicam `⌃⌘F` ou F11. A cada quadro, a aplicação informa a visibilidade da lateral e finaliza os controles nativos. |
| `src/desktop_native.h` e `src/desktop_mac.m` | A guarda `defined(NV_DESKTOP_UI) && defined(__APPLE__)` delimita AppKit. A ponte gerencia janela, lateral, campo, menus, alertas e controles. A implementação Windows permanece independente. |
| `src/layout.c` e `src/layout.h` | A largura lógica da janela escolhe o modo. Os pixels do drawable determinam rasterização e nitidez. A área larga parte de 1920 × 1080 unidades e estende o eixo necessário. |
| `src/menu.c`, `src/app.c` e `src/ponteiro.c` | Mantêm destino, foco, recolhimento salvo em `desktop-sidebar.txt`, gestos de borda, atalhos e a abertura no framebuffer que recebe a lateral nativa. |
| `src/home.c`, `src/busca.c` e `src/ajustes.c` | Mantêm catálogo, seleção, consulta, idioma e acento. A ponte repassa a edição concluída a `busca_desktop_editar`. O núcleo normaliza e limita a consulta em UTF-8. |

Uma alteração de ordem exige revisar a lista de destinos no Mac e `tvOrdem` no menu compartilhado. Alterar o recorte do vidro exige manter a mesma geometria no GL e em AppKit. O limiar de largura, a persistência e a entrada SDL também servem ao Windows. Nenhum desses contratos precisa mudar para o M1.

## Estilo da janela

- A janela inicial mede 1280 × 800 pt. A barra de título transparente ocupa a mesma superfície da arte. Os botões fechar, minimizar e ampliar continuam sob controle do sistema. Os cantos acompanham a entrada e a saída da tela cheia, inclusive com a lateral oculta.
- A lateral usa `NSGlassEffectView` no macOS 26 ou posterior. O caminho de compatibilidade usa `NSVisualEffectView`, `Sidebar` e `BehindWindow`. A aparência vem da janela. Em modo escuro, a base é `NV_C_GLASS_ISLAND` e a tinta é `NV_C_GLASS_FG`. Em Aqua, uma camada de `NV_C_GLASS_FG` sob os controles usa a opacidade de `NV_C_GLASS_ISLAND` para manter contraste com a tinta `NV_C_GLASS_BG` mesmo quando a janela está inativa. O catálogo mantém a arte e o gradiente de leitura.
- Inter Display usa a fonte de sistema como alternativa. Cada destino tem ícone de 18 pt centralizado em uma coluna de 24 pt, rótulo de 15 pt e linha de 35 pt. Os cabeçalhos precedem Início, Listas e Streaming. Serviços expandidos rolam entre Streaming e Fontes. Ajustes e perfil permanecem no rodapé.
- A página ativa recebe o acento do usuário e a tinta de `ajustes_acento_tinta`, que consulta `ajustes_acento`. O renderer usa `uAcento`. O realce temporário usa a opacidade de `NV_C_GLASS_ROW_FOCUS` e a tinta da aparência atual. Preservar contraste mínimo de 4,5 para 1 no texto sobre acento e 3 para 1 em indicadores de foco. As cores são geradas em `src/nv_tokens.h`.
- A Home prioriza o destaque, Continuar assistindo e as fileiras. A passagem do mouse realça o item sem mudar a rolagem. O menu segue a mola compartilhada e o AppKit desativa animações implícitas de camada. O contrato de movimento reduzido pede posição e escala finais imediatas, com até `NV_MOTION_FADE_REDUCED_MS` para opacidade. Validar o comportamento do motor compartilhado separadamente.
- O trackpad preserva `scrollingDeltaX/Y`, as fases e o impulso do macOS em `NV_DESKTOP_PIXEL_WHEEL`. A navegação por borda respeita a preferência do sistema. Uma rolagem iniciada em uma fileira continua na fileira.

## Aceite e evidências

| Prova | Resultado exigido | Evidência |
| --- | --- | --- |
| Home em 1280 × 800 e 1920 × 1080 pt | Arte, título, fileiras e menu legíveis. Sem sobreposição entre cabeçalhos, destinos, semáforos e rodapé. | Capturas da janela nativa com dados isolados, em Aqua e Dark Aqua. |
| 1000 → 999 → 1000 pt, em 1× e 2× | Modo compacto apenas abaixo de 1000 pt. Ao retornar, preservar destino e consulta. Cliques devem coincidir com a imagem. | `tools/mac-m1.sh` exercita as duas escalas lógicas. Conferir a escala efetiva no log `desktop-coordinates` e testar monitores físicos separadamente. |
| `⌘B`, relançamento e borda | O estado recolhido persiste. Revelar por cima não altera a preferência. Serviços rolam no próprio painel sem cobrir Fontes. | `tests/desktop_ui.sh`, `tools/mac-m1.sh` e captura com a lateral recolhida. |
| `⌘F`, edição e retorno | Editar `ação`, selecionar, copiar e colar uma vez. A composição do IME sobrevive aos quadros. Setas, Enter e Esc chegam uma vez. Trocar idioma atualiza o campo e seu nome acessível. | `tools/mac-m1.sh` usa o editor do campo AppKit, área de transferência privada e fila de eventos SDL. Confirmar os atalhos com teclado físico. |
| Mouse e trackpad | Clique único, movimento fracionário e uma única desaceleração. O gesto de borda respeita a preferência de navegação. | `tests/desktop-gestures.sh`, `tests/desktop-native-menu.sh` e verificação em trackpad físico. |
| `⌃⌘F` duas vezes | Entrar e sair sem perder seleção ou criar cantos incorretos. Repetir com lateral oculta. | `tests/desktop.sh` cobre tradução de eventos e `tools/mac-m1.sh` verifica os cantos com a lateral oculta. A transição real de Spaces exige uma janela interativa. |

Rodar `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` no Linux. No Mac, usar `--layer macos` na cópia exclusiva `/tmp/wt-mp-macos`, além de `bash tools/mac-m1.sh` e do build desktop. A camada macOS sozinha compila a interface de TV em `tools/build-local.sh`.

No Mac compartilhado, reservar o lock `/tmp/nuvio-mp-mac.lock` durante cada execução. Usar uma pasta descartável `NUVIO_DADOS` em `/tmp/nv-mac-dados-*`, IPC privado em `NV_CAPTURA_DIR`, `NUVIO_UI_PREVIEW=1`, `NV_CAPTURA=1` e `SDL_MAC_BACKGROUND_APP=1`. Manter a janela atrás da aplicação ativa. Capturar somente o ID da janela do processo iniciado pelo teste. `NV_CAPTURA_GL=1` substitui os controles nativos pelo desenho GL e serve apenas para validar conteúdo. Guardar capturas e logs fora do Git em `evidencias/macos/` no diretório de coordenação.

Conferir as dimensões do PNG. O AppKit pode limitar a altura da janela à área útil do monitor. Quando isso ocorrer, registrar o tamanho obtido e repetir com `fullscreen:1920,1080` pelo IPC de captura. Essa prova usa janela sem bordas e mantém o Space ativo. Em Retina 2×, o resultado esperado é 3840 × 2160 px.
