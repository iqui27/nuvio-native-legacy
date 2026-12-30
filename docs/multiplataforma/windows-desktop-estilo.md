# Nuvio 2.1 no Windows Desktop

O primeiro marco cobre a abertura da Home, a navegação por mouse e teclado, a adaptação da janela e uma sessão de vídeo local. A base de 29/12/2026 é `ca7eccf17231df05c92082fd8dac68bed07582b6`, de `origin/integracao/2.1`. Entre a coleta das referências em `f3a8bddb5` e essa revisão entrou a importação de retomadas do MDBList. O cabeçalho de tokens e os quatro documentos de desktop permaneceram idênticos.

## Limites do código

| Responsável | Comportamento que importa no Windows |
|---|---|
| `tools/windows.sh`, `tools/desktop-deps.sh` | MinGW-w64 x64 gera `Nuvio.exe` com subsistema gráfico. O ZIP leva SDL2, SDL_image, SDL_ttf, curl, `libwinpthread-1.dll`, `libmpv-2.dll` e seu alias, carregador Vulkan, fontes, arte e licenças. Conferir as importações transitivas do ZIP extraído. |
| `tools/windows-compat/`, `src/desktop.h` | Adaptação de arquivos, sockets, threads e funções POSIX. O início configura Winsock e respeita `NUVIO_DADOS`. Em uso normal, `SDL_GetPrefPath` escolhe a pasta do usuário. Cada teste deve fornecer outra pasta gravável. |
| `src/main.c`, `src/desktop_native.h`, `src/windows_gl.h` | SDL2 cria uma janela com moldura nativa. O Windows controla minimizar, maximizar, restaurar, fechar e encaixar. O carregador GL resolve as funções pelo SDL. A superfície precisa de OpenGL 2.1 e canal alfa para o vídeo. |
| `src/anim.h` | O laço principal escreve o número e a duração do quadro. A troca de cena e os controles precisam ler o mesmo estado. No desktop Windows, o código pede ao linker que unifique as três variáveis com `__declspec(selectany)`. Os demais alvos preservam a ligação `weak`. |
| `src/layout.c`, `src/layout.h`, `src/ponteiro.c` | Dimensões lógicas da janela determinam o layout e os alvos. O tamanho físico do drawable determina o viewport, o texto rasterizado e o vídeo. Abaixo de 1000 pontos o desktop reutiliza a composição estreita. |
| `src/menu.c`, `src/windows_toolbar.inc`, `src/busca.c` | Menu, busca e destinos continuam compartilhados. A barra de ferramentas da Home usa os mesmos comandos do menu. A página de busca usa o seu campo GL e a entrada de texto SDL. |
| `src/ajustes_desktop.inc`, `src/perfilsel_desktop.inc`, `src/streams_desktop.inc` | Ajustes filtra opções de TV. O seletor de perfil desse arquivo é exclusivo de `__APPLE__`, o Windows usa o seletor comum. Fontes reaproveita seleção, filtros e desenho GL quando os controles AppKit estão ausentes. |
| `src/video_mpv.c`, `src/desktop.h` | libmpv renderiza no contexto GL do SDL. Teclado e gamepad chegam ao mesmo fluxo de seleção, retorno e tela cheia. |

O alvo exige `_WIN32` com `NV_DESKTOP_UI`, `NV_TOUCH_UI`, `NV_DESKTOP_RELEASE` e `NV_DESKTOP_MPV`. O executável de TV para Windows também define `_WIN32` e tem interface e critérios próprios. Os ajustes deste marco ficam fora dele. A navegação central, a página de título, os idiomas e os contratos de vídeo permanecem compartilhados.

## Estilo e comportamento

O desenho `mac_home()` em `design/ios-duo/gen.py` fornece a composição de 1280 × 800. A moldura segue o Windows. As referências `ckGbJ` e `vx9ts` orientam a hierarquia do destaque, das ações e das fileiras. O padrão multiplataforma de 29/12/2026 traduz a barra do Pencil (`MFmwI`, `d4j9G`, `T5CZlp`, `xRvkM`) para uma lateral GL de `NV_DESKTOP_SIDEBAR_W` (336 unidades) e reserva `NV_DESKTOP_TOOLBAR_H` (84 unidades) no topo da Home. O contrato de busca de TV descreve a consulta e os resultados. No PC a pessoa escreve pelo teclado físico.

| Elemento | Aplicação no desktop |
|---|---|
| Tipografia | Inter embarcada, `NV_FONT_UI`. Na janela de referência, destaque de 32–36 pt, seção de 16–18 pt e metadados e itens da barra lateral com piso de 15 pt. `TXT_HERO_META` já aplica esse piso na escala base. ClearType pertence aos controles do sistema. O conteúdo GL usa SDL_ttf e a resolução real do monitor. |
| Fundo e material | A arte ilumina a Home sobre `NV_C_BG` e `NV_C_GLASS_BG`. A moldura pede modo escuro e `DWMSBT_MAINWINDOW` ao DWM quando disponível. Mica é uma escolha do sistema. Acrylic fica reservado a superfícies transitórias nativas. O popover do Nuvio é GL. No Windows 10 ou sem efeito do DWM, a navegação ainda tem superfície própria. `gfx_chrome` usa `NV_C_SOLID_INFO` com o vidro desligado. |
| Acento | `ajustes_acento` e `uAcento` seguem o tema. Destino ativo tem marcador vertical, os ícones em repouso usam tinta neutra. O destaque do mouse usa `NV_C_GLASS_ROW_FOCUS`. Verificar contraste de 4,5:1 para texto sobre acento e 3:1 para o indicador de foco. |
| Forma | No canvas de referência, `NV_R_COMPACT` vale 12, `NV_R_CARD` 16, `NV_R_PANEL` 28 e a pílula usa metade da altura. Os intervalos de ícone, botões, itens, blocos e colunas são 4, 12, 16, 24 e 40 unidades. A conversão para pontos acompanha o canvas. |
| Movimento | Um cartão sob o mouse cresce até 1,025× sem contorno. O teclado mantém foco identificável ao mover a seleção. A entrada interrompe a mola da barra sem bloquear comandos. Com movimento reduzido, posição e escala chegam direto ao destino. Para transições de opacidade, a referência é `NV_MOTION_FADE_REDUCED_MS` de 120 ms. |

Na **Home**, o destaque dá lugar a Continuar assistindo e às fileiras. O botão à esquerda recolhe ou fixa a barra, como `Ctrl+B`. A preferência fica em `desktop-sidebar.txt`. Aproximar o cursor da borda esquerda revela a barra temporariamente. Um clique direito no cartão abre o menu contextual junto ao cursor. `Esc` fecha a camada mais próxima.

Na **Busca**, clicar no controle superior da Home ou usar `Ctrl+F` abre o mesmo destino. Verificar consulta com acentos, `Backspace` apagando texto e retorno sem perder o foco da janela. A página apresenta um campo editável único. A tecla `F` sozinha escreve texto. `F11` alterna tela cheia.

Na **janela**, o SDL usa `permonitorv2` e pontos ajustados ao DPI desde a inicialização. A área cliente inicial é de 1280 × 800 pontos, limitada à área útil descontada a moldura. O Windows mede o retângulo externo com `GetWindowRect` e o centraliza no `rcWork` do monitor, ambos em pixels. Em tela cheia e ao trocar de monitor, utilizar as medidas efetivas do SDL. Em 100%, 125% e 150%, uma área cliente de 1280 × 800 pontos corresponde a 1280 × 800, 1600 × 1000 e 1920 × 1200 pixels, respectivamente, quando couber.

No **player**, validar vídeo em movimento sob os controles, pausa, retomada, busca temporal, troca de áudio e legendas. O retorno deve recuperar a origem sem recriar a janela. Um teste com saída de áudio nula comprova seleção de faixa, mas a reprodução audível exige verificação separada.

## Matriz de aceite

| Ambiente | Ação e condição de aprovação | Evidência |
|---|---|---|
| Windows 10 e 11 x64 | Extrair o ZIP em pasta nova e iniciar como usuário comum sem instalar dependências. | SHA-256, importações e log com GPU, janela e primeiro quadro. |
| Janela em 100%, 125% e 150% | Passar de 999 para 1000 pontos e voltar. Clicar no mesmo controle antes e depois. Conferir recortes em 1280 × 800, Full HD e 4K. | PNGs e pares `janela` e `drawable`. |
| Moldura e desktop | Maximizar, restaurar, alternar `F11`, mover entre monitores e fechar. Conferir contraste com e sem transparência. | Captura da janela nativa e geometria antes e depois. |
| Navegação | Recolher, reabrir pela borda, reiniciar e verificar a preferência. Buscar, apagar e voltar. Rolar até um cartão e abrir e fechar o popover. | Capturas e estado de `desktop-sidebar.txt`. |
| Reprodução | Tocar um arquivo local, conferir dois quadros diferentes, pausa, busca, faixas, legendas internas e externas, fim e volta. | Capturas, testes de libmpv e log de reprodução. |

Para reproduzir, usar `bash tools/windows.sh` no ambiente de compilação e `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` no Linux. O modo `NUVIO_DESKTOP_ENV_MODE=--allow-unconfigured` serve para diagnóstico offline. Login, sincronização e distribuição exigem configuração própria.

No PC, usar `run-win-preview.ps1` com `-Target desktop -Mode teste -UiPreview`, `-Dir` novo e `-DadosDir` exclusivo sob `C:\nuvio\dados-teste`. Para automação, definir `NUVIO_DADOS`, `NUVIO_LOG`, `NV_CAPTURA=1` e `NV_CAPTURA_DIR` no processo filho. `winshot.ps1` captura a moldura pelo PID. Se a janela oculta produzir imagem preta, o framebuffer obtido por `nuvio-shot-req` comprova apenas o conteúdo GL. Conferir visualmente cada captura antes de marcar o caso como aprovado.

### Teste de regressão no Windows

Com o ZIP extraído, executar no PowerShell a partir da raiz do projeto. Substituir o diretório do aplicativo pela pasta que contém `Nuvio.exe`.

```powershell
.\tools\windows-smoke.ps1 -AppDir C:\nuvio\dados-teste\app -OutputRoot C:\nuvio\dados-teste
```

O script cria uma pasta única, inicia o executável oculto com dados novos e deixa nela o log e as capturas. Verifica se a moldura inicial cabe na área de trabalho e usa o DPI do próprio `HWND` para verificar o framebuffer de 999, 1000 e 1280 pontos. O log chama o modo largo de `tv` e o estreito de `mobile`. O script clica em Buscar na Home, compara a região do campo antes e depois de inserir texto, aciona o recolhimento da barra e pede o fechamento da janela do processo de teste. Repetir em cada escala do sistema.

O teste cobre uma falha observada no executável MinGW. A navegação registrava `tela 2 -> 5` e a lateral selecionava Busca, mas a imagem congelada da Home continuava por cima. No binário afetado, `main` incrementava um contador diferente do que `trocaDesenhar` lia. A comparação dos pixels do campo detecta essa falha mesmo quando o log informa que a troca aconteceu.

### Resultado de 29/12/2026

**Aceite parcial.** As provas no PC são da primeira prévia do M1. A revisão posterior muda a ligação das variáveis de animação, o posicionamento da janela e a exibição da barra de ferramentas. A compilação dessa revisão terminou sem produzir executável ou ZIP. A causa final ficou indeterminada após a interrupção do registro remoto. As tentativas anteriores registraram falta de espaço. A coordenação suspendeu novas compilações no Mac. As correções precisam passar pelo teste PowerShell no aplicativo completo antes do aceite.

As evidências ficam fora do Git em `nuvio-multiplatform/evidencias/windows/`. O PC rodava Windows 11 Pro Insider 26320, GeForce RTX 3080 Ti, OpenGL 4.6 e driver 621.47. O teste usou dados próprios em `C:\nuvio\dados-teste\mp-windows-m1`. A prévia offline foi compilada com MinGW-w64 no Mac e extraída no PC com `run-win-preview.ps1`.

| Ensaio | Resultado observado | Arquivos de evidência |
|---|---|---|
| Pacote da prévia | ZIP x64 com DLLs verificadas. MinGW e LLVM concordam nas 22 importações diretas do executável gráfico. Os hashes conferem entre o Mac e o PC. | `build-m1.log`, `pc-m1-verified.log`, `pe-preview-llvm.log`, `mac-proof/dll-imports.json` |
| Sessão isolada a 100% | Maximizar, restaurar, `F11` e fechar responderam. Na tela de 1024 × 768, a borda superior abriu em −14 px. O teste reproduziu o erro. | `first-m1.log`, `first-ui/`, `regression-window-old.log` |
| Tela 4K a 150% | Cliente de 1280 × 800 pontos em 1920 × 1200 pixels. A largura de 999 para 1000 pontos mudou de 1499 para 1500 pixels e reativou a lateral. O DWM informou `backdrop=2`. A captura GL não mostra a moldura nativa. | `second-m1-150.log`, `geom150/fhd-150.png`, `geom150/uhd-150.png`, `geom150/narrow-150.png`, `geom150/wide-150.png` |
| Lateral e mouse | Recolhimento, `Ctrl+B`, preferência após reinício, abertura pela borda, roda, hover, menu contextual e saída por `Esc` foram exercitados por eventos direcionados ao aplicativo. | `mouse-m1.log`, `context-m1/reopen.png`, `context-m1/edge.png`, `context-m1/menu.png` |
| Busca | A transição congelou na prévia a 100% e 150%. O teste mínimo de dois módulos passou antes e depois da alteração de ligação e não reproduz o problema do aplicativo completo. | `regression-old.log`, `regression-old-150.log`, `stale-search.png`, `clock-symbols.log`, `clock-base.log`, `clock-new.log` |
| Player | O teste libmpv passou em pausa, busca temporal, seleção de áudio, legendas, orientação, recorte, fim e erro. A prévia exibiu dois quadros distintos com legenda e voltou à Home. O clipe curto disparou o aviso de duração divergente. Áudio em saída nula. | `mpv-m1.log`, `m1-preview-video.log`, `m1PreviewVideo/play-a.png`, `m1PreviewVideo/play-b.png`, `m1PreviewVideo/home-return.png` |
| Código da frente | As 34 verificações portáteis passaram sem avisos ou omissões. A simulação de layout passou em 100%, 125% e 150%. O teste Linux de sintaxe e o teste de entrada desktop também passaram. | `portable-final.log`, `dpi-layout.log`, `syntax-linux.log`, `desktop-host.log` |
| Última tentativa de build | Fontes conferidas por SHA-256. Sem pacote para repetir a validação nativa. Temporários do Mac removidos. | `sources.sha256`, `build-retry.log`, `build-ssd.log`, `build-ssd-resume.log`, `build-result.log`, `mac-cleanup.log` |

SHA-256 do ZIP testado `d478bd83b67ac88888bf395cbef71951f9df1ae8a86f08b1808c975c7ecebb7c`. SHA-256 do executável testado `e211daf61cd080519eb8e545069e797910edcb4f8b86184b00425152eaedc511`.

Para concluir o aceite, repetir o teste com o pacote da revisão final, conferir `Ctrl+F`, digitação de `café`, `Backspace` e `Esc` e validar a geometria após restauração. Também faltam Windows 10, escala física de 125%, troca de monitor, encaixe da janela, aparência da moldura com e sem transparência, alto contraste e áudio audível. Login e distribuição ficam fora da prévia offline.

### Dependências compartilhadas

- `tests/desktop_ui.sh` no Linux precisa de um dublê de `ajustes_relogio_ligado`. O erro de ligação também ocorre na base limpa. Com uma função temporária que aborta se chamada, os testes de navegação e Home passam sem invocá-la.
- `tools/desktop-scene.c` ainda grava o formato 10 do catálogo. A prova com 13 títulos e quatro fileiras usou um gerador externo atualizado para a versão 12 e compilado para Windows x64. O teste PowerShell dispensa esse gerador.
- O menu e as transições são compartilhados com macOS. A seleção de destinos continua no roteador existente. A variante Windows para TV permanece fora de `NV_DESKTOP_UI`.
- O alinhamento dos tokens de acento e das superfícies sólidas entre o Pencil e o gerador C depende da decisão de design compartilhada. O Windows usa os tokens atuais e lê o acento em tempo de execução. O catálogo continua escuro. Com alto contraste ativo, a inicialização preserva a moldura escolhida pelo sistema.
