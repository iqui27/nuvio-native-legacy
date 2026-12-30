# Nuvio 2.1 no iOS

O primeiro marco cobre o caminho **Início → Detalhes → Voltar** no iPhone 17 e nos dois painéis do iPhone Duo. A unidade de continuidade é o título que a pessoa abriu. Ao voltar, ela deve reconhecer a fileira, o cartão e a posição de leitura, mesmo após mudar de painel.

Base inspecionada em 29/12/2026, `ca7eccf17231df05c92082fd8dac68bed07582b6` de `integracao/2.1`. O [plano de outubro](../reviews/ios/PLANO.md) e o [estudo do Duo](../../design/ios-duo/README.md) registram as decisões anteriores. O host e o player Apple já existem nessa base.

## Onde cada parte vive

| Arquivo | Responsabilidade |
| --- | --- |
| `ios/CMakeLists.txt` | Gera `Nuvio.app` com SDL2, SDL_image, SDL_ttf, FreeType e WebP. Reúne o núcleo C, o host Objective-C e `src/video_apple.m` com AVPlayer. Define `NV_IOS`, `NV_TOUCH_UI` e `NV_APPLE_AVPLAYER`. A verificação de disponibilidade de APIs protege o mínimo iOS 26.0. |
| `ios/Info.plist.in` | Registra `NuvioSceneDelegate`, uma cena, orientações, estilo escuro, áudio em segundo plano e acesso à rede local. |
| `ios/ios.m` | Configura os diretórios privados, inicializa o SDL, hospeda a superfície OpenGL ES em UIKit e reconecta o framebuffer à cena. Controla abas, barra de navegação, tamanho em pontos, áreas seguras e memória. `video_tv_dts()` devolve zero conforme `src/video.h`, pois o iOS não consulta a capacidade DTS de uma TV por EDID. |
| `ios/http.inc` | Implementa `nv_host_http*` sobre `NSURLSession`. Trata limite de resposta, cancelamento, redirecionamentos e o comprimento de corpos binários. |
| `src/ios.h` | Expõe a ponte C para framebuffer, navegação, métricas, memória e transporte HTTP. `NV_IOS_SIMULATOR` depende de `TARGET_OS_SIMULATOR`. |
| `ios/medidas.h`, `ios/home.inc`, `ios/rolagem.inc` | Convertem pontos em unidades do canvas, desenham o destaque em retrato e preservam o deslocamento relativo das fileiras quando muda a janela. |
| `tools/ios.sh`, `tools/ios-assets.sh` | Configuram CMake e Ninja, compilam para o simulador arm64 e oferecem execução, captura e geração de projeto Xcode. O empacotamento copia apenas arte e fontes rastreadas pelo Git. |

`NV_TOUCH_UI` também atende o Android Mobile. As decisões próprias do iOS ficam sob `NV_IOS` ou `NV_IOS_SIMULATOR`. `src/main.c` atualiza o viewport, `src/app.c` arbitra toque e navegação, `src/ajustes.c` combina preferências de movimento, `src/home.c` e `src/detail.c` mantêm catálogo, seleção e ações. Na integração com o PR #1547, revisar `heroFone`, o gesto de retorno e o despacho de ações da barra. O M1 preserva o esquema do catálogo, as tabelas de idiomas e o código de reprodução compartilhado.

Na primeira abertura, `src/telefonecartao.h` reserva as margens UIKit para o corpo e os botões do guia. `src/dicascontrole.c` posiciona Concluir acima da área inferior reservada. O host oculta as abas enquanto o guia ou as dicas estão visíveis para liberar os controles.

## Contrato visual

A referência é `nuvio-ios27.sketch` do proprietário, SHA-256 `63039def10756002477ed100bc32c5447a5f41245be862a798257bc462590499`. Na página `Originais (PNG do dono)`, os arquivos `ip17-home`, `ip17-detalhe-topo`, `outer-detalhe`, `inner-home-hero`, `inner-home-fileira` e `inner-detalhe` mostram as composições. A escala dos PNGs é 2×. A página não contém um original `outer-home`. Para esse estado, a proposta adapta a composição de retrato ao painel externo. Os bitmaps servem apenas para comparação.

| Superfície | Composição e aceite |
| --- | --- |
| iPhone 17, 402 × 874 pt | Arte até as bordas, marca centralizada e indicador de até seis páginas. A transição para a primeira fileira fica perto de 651 pt. Abas inferiores do sistema. Em Detalhes, o botão principal começa perto de 459 pt, com largura de até 304 pt. Metadados e sinopse vêm abaixo. |
| Duo fechado, 466 × 678 pt | Centro calculado entre as margens seguras, com espaço para a barra lateral. Botão de até 232 pt junto à base, acima do indicador do sistema. A rolagem dá acesso às demais informações. |
| Duo aberto, 951 × 669 pt | Arte contínua. Identidade e descrição alinhadas à esquerda. O eixo de 475,5 pt serve para comparar com a prancha. Uma divisão ativa desloca o conteúdo interativo para a área utilizável. |

### Barras e acento

O sistema desenha o vidro das barras de `UITabBarController` e `UINavigationController`. O núcleo mantém o conteúdo, os menus e as folhas já implementadas em C. A aba ativa recebe a cor calculada por `ajustes_acento`, a mesma origem do `uAcento` do renderizador. `NV_C_ACCENT` é o valor inicial. Usar `NV_C_GLASS_FG` e suas variantes de transparência para informação sobre a arte.

Em Detalhes, a barra de navegação reúne Voltar, Fontes, Trailer, Assistido, Biblioteca e Mais opções. A barra de abas reaparece no retorno ao Início. A cor da ação principal continua vindo de `botao_superficie`. A decisão sobre usar a cor da obra em retrato e branco no painel interno, assim como a folha de Fontes em duas colunas, permanece aberta no padrão de design multiplataforma.

### Geometria e dobra

Medir a janela real em pontos, separando esquerda, topo, direita e base. Converter uma vez pela razão entre largura da camada e largura UIKit. A margem de conteúdo em retrato é 22 pt, a altura máxima de referência da marca é 124 pt e o indicador usa pontos de 8 pt com passo de 18 pt. A ação principal tem altura de 44 pt e raio de meia altura, seguindo `NV_R_PILL`. Os raios `NV_R_CARD` e `NV_R_PANEL` continuam em unidades do canvas nos componentes compartilhados.

A partir do SDK e sistema 27.1, considerar apenas regiões de divisão ativas que intersectam a janela. O quadro de `UIViewReservedRegion` já contém as margens. Usar o lado esquerdo de uma divisão vertical ou a parte inferior de uma divisão horizontal. Em versões anteriores, usar os insets UIKit. O tamanho pode mudar mesmo quando os quatro insets permanecem iguais.

### Texto, toque e movimento

Preservar Inter nas camadas SDL e a tipografia do sistema nas barras. A escala de `UIFontMetrics` acompanha Dynamic Type nas linhas em retrato, limitada a 0,85–1,30 nesta composição. Conferir truncamento com títulos extensos e a separação das duas linhas de sinopse. As categorias maiores de acessibilidade ainda precisam de revisão visual.

O toque no destaque ou em um cartão do catálogo abre Detalhes. A fileira de retomada conserva a preferência de reprodução direta. O toque sintético de confirmação reutiliza o cartão já escolhido. O botão Voltar e o gesto da borda esquerda em Detalhes usam a mesma rota de retorno do núcleo. O gesto de rolagem não deve acionar um cartão. Com Reduzir Movimento ou a preferência equivalente no app, evitar deslocamentos e manter a transição reduzida de opacidade do núcleo, de 120 ms.

## Validação

No simulador, usar uma instalação separada, com identificador `space.nuvio.legacy.m1ios`, `NUVIO_PROPERTIES=/dev/null` e `SIMCTL_CHILD_NUVIO_UI_PREVIEW=1` no lançamento via `simctl`. Essa opção usa o catálogo embarcado para conferir a interface sem conta e desativa as dicas automáticas na prévia. Para testar o guia e as dicas, iniciar sem a variável de prévia. O aparelho físico continua exigindo a sessão normal.

| Verificação | Critério | Resultado |
| --- | --- | --- |
| `bash tools/ios-medidas.sh` | Três áreas, margens assimétricas, divisão vertical e horizontal, objeto sem área, limite da fonte e deslocamento relativo | Passou em GCC e Clang |
| `bash tools/ios-medidas.sh --cartao` | Com os cabeçalhos SDL2 no Linux, medir o guia em cada painel com uma a três ações. Exigir 44 pt de altura mínima, corpo abaixo da barra de status e rodapé acima das abas | Passou em GCC e Clang |
| `tests/ponteiro_toque.c` e `bash tests/ponteiro_rolagem_modo.sh` | Toque, arraste, inércia e captura de rolagem no modo móvel | Passaram no Linux. O primeiro foi ligado com `-lm` para resolver `expf` |
| `bash tests/ios_m3_i18n.sh` e `bash tests/rede_ios_bin.sh` | Tabelas completas e corpo HTTP com bytes nulos | Passaram, 18.055 entradas em 30 idiomas |
| `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` | Nenhuma falha ou verificação omitida | 34 verificações aprovadas |
| `bash tests/ios_build.sh` e `bash tests/ios_bundle_seguro.sh` | Link arm64, cena, alvo 26.0, fontes, arte e ausência de arquivos privados | Passaram na primeira compilação com Xcode e SDK 27.3. Os quatro arquivos de teste ignorados ficaram fora do pacote |
| iPhone 17 | Abrir Início, tocar um título e conferir Detalhes. Voltar uma vez pelo botão e, em outro ciclo, pelo gesto. Conferir cartão e rolagem | Início confirmado em 402 × 874 pt no simulador. Detalhes, retorno e continuidade pendentes |
| Guia e dicas | Exibir Concluir acima da área reservada, inclusive com texto grande, e restaurar as abas ao fechar | Sobreposição observada na primeira compilação. Ajuste conferido em C, pendente de validação visual |
| Duo | Abrir um título com o aparelho fechado, abrir o painel, voltar, fechar o painel e comparar item e rolagem | A geometria passou nos dois formatos. O simulador Duo 2 indicou `Data Migration Failed` e a automação não abriu sessão. Sem captura do app |
| Aparelho físico | Repetir com conta de teste, VoiceOver, fontes de acessibilidade, Reduzir Movimento, retorno do segundo plano e reprodução real | Pendente |

**Aceite parcial.** O Mac tinha 310 MiB livres ao iniciar a recompilação que parou em `SDL_uikitwindow_scene.m.o`. O registro termina antes do diagnóstico do compilador. As tentativas foram suspensas por falta de espaço. Os ajustes finais do guia e das dicas passaram pelas verificações de C no Linux e ainda precisam de compilação e execução no iOS.

### Evidências

Os arquivos ficam fora do Git em `evidencias/ios/` no diretório de trabalho multiplataforma. Os originais do Sketch ficam em `refs/`. O catálogo local pode mostrar uma obra diferente daquela da prancha.

- `ip17-gesto-inicio.png` e `ip17-home.png` mostram o Início da primeira compilação em 1206 × 2622 px, com cinco abas, destaque, indicador e primeira fileira.
- `ip17-guia.png` e `ip17-texto-xxxl.png` registram o estado anterior à correção do guia e das dicas.
- `ip17-gesto-detalhes.png`, `ip17-gesto-voltar.png`, `ip17-cartao.png` e `ip17-fileira.png` mostram o Agent Device Runner. Descartar essas imagens para o aceite. Em `gesto-ciclo.log`, o SDL registrou movimento em `(0, 0)` ao recuperar o foco e o app voltou ao segundo plano. Não houve confirmação do toque no título.
- `gate-m1.log` e `guia-medidas.log` registram os resultados portáteis. `ios_build.log` e `ios_bundle_seguro.log` cobrem a compilação inicial. `ios-recompilacao-interrompida.log` registra a tentativa posterior.
