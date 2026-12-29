# Android Mobile no Nuvio 2.1

O M1 cobre Início, Busca e abertura de Detalhes por toque. Parte da integração `ca7eccf17231df05c92082fd8dac68bed07582b6` de 29 de dezembro de 2026. A referência de estilo foi preparada em `f3a8bddb5`. O avanço até a base usada neste marco não mudou os arquivos Android examinados.

## Caminho do código

| Componente | Responsabilidade |
| --- | --- |
| `android/app/build.gradle.kts` e `AndroidManifest.xml` | Um APK para telefone, tablet e TV. API mínima 24, alvo 35, ARM de 32 e 64 bits. A Activity inicial declara paisagem e trata mudanças de orientação, tamanho, layout e densidade no próprio processo. |
| `android/app/src/main/cpp/CMakeLists.txt` | Junta SDL2, SDL_image, SDL_ttf, GLES e o núcleo em C. `NV_ANDROID` identifica o porte. `NV_TOUCH_UI` também está compilado na TV e em outros portes. |
| `InterfaceMode.kt` e `NuvioActivity.kt` | Antes do SDL, resolvem `interfaceModoLocal` no dispositivo. TV vale `0`, Mobile `1` e Automático `2`. O modo automático consulta UI de TV e recursos Television/Leanback. Conectar um controle ou girar a tela não troca a preferência. |
| `TouchViewport.kt` | Calcula o retângulo útil de SDL, vídeo e editor. `NuvioActivity` aplica os mesmos limites nas três camadas. |
| `src/android.c` e `src/android.h` | Ponte JNI para modo, superfície, player, entrada, cancelamento de gesto e diagnóstico. O M1 comunica a menor dimensão útil em dp e consulta as cores do editor no fio do SDL. |
| `src/layout.c` e `src/main.c` | O modo Mobile mantém a proporção do drawable com lado curto de 1080 unidades. A TV usa 1920 × 1080 lógicos. Na mudança de tamanho, `interfaceViewport` cancela o gesto antigo, atualiza GL, vídeo e capturas e mantém a sessão da tela. |
| `src/menu.c`, `src/home.c`, `src/busca.c`, `src/busca.h` e `src/ponteiro.c` | O desenho registra os mesmos retângulos usados no toque. A barra chama `menu_ir` ou abre o menu existente. Home e Busca reaproveitam os layouts em pé, as fileiras e o encaminhamento para Detalhes. A Busca informa à barra quando o campo está em edição. |
| `src/video_android.c`, `NvPlayer.kt` e `src/player.c` | Media3 desenha atrás da superfície SDL. O núcleo sinaliza a entrada e a saída da reprodução em tela cheia por `android_player_tela_cheia`. O M1 mantém o motor e os controles de vídeo existentes. |

## Identidade e ergonomia

As referências são o sistema `q9Z0u`, `src/nv_tokens.h`, as decisões D04 e D11, os contratos de Home, Busca e Título e a constituição de estilo multiplataforma. O índice do Sketch lista páginas Android de guia parental, legendas, estatísticas, capítulos e player, todas com zero pranchas indexadas. As composições adaptativas de telefone e dobrável servem de referência de proporção.

No Pencil, o `Fluxo 12` trata do Companion que se conecta à TV. O componente compartilhado `Dock Tab Bar` (`E2mCq` de `componentes2.lib.pen`) usa altura 56 e raio `$r-pill`. A adaptação Android mantém essa forma com 56 dp, usa os destinos do aplicativo principal e muda de eixo de acordo com a janela útil. A composição de Home e Busca é uma proposta de adaptação para Android Mobile.

O padrão consolidado em `feat/mp-design-system` (`b5f2b77a6`, `PADRAO-NUVIO-2.1.md`) confirma a orientação, os destinos e as medidas da navegação. A decisão P1-4 mantém a composição em duas colunas do dobrável e a cor da ação em Detalhes em discussão para o M2.

| Papel | Aplicação em Android |
| --- | --- |
| Inter | Referência em sp para título do destaque 28–32, título de tela 24–26, seção 17–18, linha 16, corpo e ação 15, apoio 12–13. O campo nativo usa Inter Medium de 16 sp e mantém a entrada protegida para senhas. Os textos GL seguem os estilos e a escala do núcleo. |
| Cor | `NV_C_BG` e `NV_C_BG_NEUTRAL` sustentam a arte. `NV_C_GLASS_FG` e `NV_C_GLASS_FG_88` distinguem texto e ícones. O acento de `ajustes_acento`/`uAcento` indica ação ou seleção. `ajustes_acento_tinta` escolhe a tinta do ícone ativo. Alvos de contraste de 4,5∶1 para texto e 3∶1 para contornos de foco. |
| Material | No perfil Completo, a barra usa `gfx_vidro_ou_solido` e o fundo GL compartilhado. A referência de vidro é capturar apenas a arte de fundo, sem borrar texto ou fileiras em movimento. No Leve, usar os pares `$solid-*`, inclusive `NV_C_SOLID_INFO` na barra. O editor Android usa cor de modal ou sólida, com contorno no acento atual. |
| Geometria | Os tokens de raio de cartão, painel e ilha medem 16, 28 e 36 na base de 1080. A barra é uma cápsula com raio de meia espessura. Cada alvo ocupa pelo menos 48 dp em cada eixo, ícone de 24 dp, preenchimento de 4 dp e margem de 8 dp. O conteúdo reserva 72 dp no eixo da barra. |
| Escala | A conversão da barra é `1080 / menor lado útil em dp` em unidades do núcleo por dp, compensando a escala da camada. A janela usa `WindowInsets` para barras, recortes e gestos obrigatórios. A área já descontada no host não deve ser descontada novamente no GL. |
| Movimento | O foco acompanha o próprio objeto. Preservar entrada imediata e o modo reduzido do núcleo, com transição de opacidade de 120 ms. |

## Comportamento do M1

- No telefone e tablet em Mobile, `FULL_USER` segue a preferência de rotação do Android. O player em tela cheia usa `SENSOR_LANDSCAPE`. Sair dele devolve a política da navegação. O modo TV mantém `LANDSCAPE`, inclusive quando escolhido no telefone. Em hardware de TV com Mobile forçado permanece a política anterior de paisagem por sensor.
- Em retrato, a barra fica na base. Em paisagem, fica à esquerda. Início, Busca e Biblioteca têm acesso direto. Guia respeita a preferência de visibilidade. O último botão abre o menu completo. Detalhes e sobreposições mantêm a prioridade de entrada do núcleo.
- Um toque em um pôster comum abre o título uma vez. Arrastar horizontalmente percorre a fileira e arrastar verticalmente rola a tela. O fim de um gesto cancelado pelo sistema ou pela rotação não confirma uma ação.
- A Busca usa o teclado escolhido em Ajustes. Em retrato, tocar no campo abre o editor nativo ou a grade do app. A barra cede espaço durante a edição. Voltar dispensa a entrada antes de navegar. Ao sair de Detalhes, a origem é a tela e o item que abriram o título.
- No dobrável, a referência é a janela útil em cada postura. Recalcular a composição ao abrir, fechar ou girar sem reiniciar a Activity ou criar outro fio SDL. Não há neste marco tratamento dedicado de duas colunas separadas por uma dobradiça oclusiva.

## Matriz de aceite

| Ambiente | Procedimento e resultado esperado |
| --- | --- |
| Linux | Executar a camada `portable` de `tools/run-gates.py`, `tests/interface_modo.sh`, `tests/ponteiro_rolagem_modo.sh` e a regressão de toque. Verificar isolamento da TV, rotação, inércia e cancelamento. |
| C em Linux ou macOS | `bash tests/android_mobile_nav.sh` deve validar a posição e o tamanho dos alvos, o Guia opcional, a troca de destino, o bloqueio da barra durante a edição e os três modos de teclado. |
| JVM | `tests/android_interface_mode.py` cobre detecção, preferência salva, orientação com e sem player, áreas úteis e Voltar. `tests/android_window_layout.py` cobre posição e dimensões da camada de vídeo. |
| `nv-celular` | Iniciar o APK, girar nas duas direções, navegar por toque, rolar, abrir um pôster e voltar. Na Busca, digitar, girar com consulta, fechar o teclado e reabrir. Conferir recortes, alvos e continuidade do processo. |
| `nv-dobravel` | Repetir em tela aberta e fechada, em retrato e paisagem. Verificar se a barra muda de eixo e se o texto e as ações permanecem acessíveis nas proporções próximas de um quadrado. |
| Aparelhos físicos | Confirmar toque nas bordas, rotação do sensor, recorte real, teclado do fabricante, dobradiça, saída do player e estabilidade. A TV requer uma prova separada com controle remoto. |

## Como reproduzir

Usar um AVD descartável, sem conta, e direcionar cada comando ADB ao número de série confirmado com `adb -s <serial> emu avd name`. Começar em retrato, girar para paisagem e retornar. Registrar a janela útil relatada em `touch viewport`, a tela visível, a consulta ou o título selecionado e a identidade da Activity em cada etapa. Repetir no dobrável após mudar a postura. O PID sozinho não comprova preservação de estado.

O APK de depuração normal (`mpm1`) cobre a entrada sem sessão. A prova de navegação usa outro pacote de depuração (`mpm1preview`) com `deploy/app/art/catalogo.txt` e o modo `NUVIO_UI_PREVIEW` existente em `src/app.c`. Somente nesse estágio de teste, o compilador habilita o bloco de prévia para a unidade `app.c`, com a descoberta remota desativada. Nenhuma dessas opções entra no APK normal. A prévia não comprova login, catálogo remoto ou reprodução.

## Evidências

As evidências ficam fora do Git em `/home/ubuntu/nuvio-multiplatform/evidencias/android-mobile/`.

| Verificação | Resultado | Registro |
| --- | --- | --- |
| Camada portátil | 34 testes aprovados, sem falhas, avisos ou testes ignorados | `gate-portatil-final.log` |
| Toque em C, rolagem, modo da interface, barra e Busca | Passaram em Linux, inclusive o teste de modo com sanitizadores. Barra e Busca também passaram no Mac. | `regressoes-m1.log`, `nav.log` |
| Política de orientação e janela na JVM | Passaram a seleção automática e manual, o bloqueio da TV, o tratamento do player, Voltar, recortes, alternância e proporção do dobrável. O teste de janela precisava representar a cor de fundo e a disponibilidade da superfície, já consultadas pelo player. | `jvm-modo.log`, `jvm-janela-atual.log` |
| APK Android de depuração ARM64 | Gradle e NDK concluíram as duas variantes. Conferidas a integridade dos arquivos, as duas funções JNI novas e a separação do catálogo de teste. | `normal-build.log`, `preview-build.log`, `verificacao-jni.log` |
| Arte empacotada | 71 referências válidas em cada APK após a reposição temporária indicada a seguir | `verificacao-apks.log` |
| Emuladores Android | O `nv-celular` (API 35) falhou em `hasSufficientDiskSpace` antes de iniciar. O `nv-dobravel` não chegou a ser executado. | `nv-celular-sem-espaco.log` |

Em 29 de dezembro de 2026, o alerta de 411 MiB livres no volume interno do MacBook Pro interrompeu a validação em emuladores. Não houve capturas nem execução do app em aparelho físico. O aceite visual permanece pendente nas duas orientações e nas duas posturas do dobrável. Ainda é preciso verificar a preservação da tela, da seleção, da rolagem e da consulta durante a rotação.

Os APKs de depuração `apks/normal.apk` e `apks/preview.apk` e os logs foram preservados na IBM antes da remoção dos temporários do Mac. Os testes de C e JVM foram executados separadamente. O roteiro completo `tests/android_phone.sh` não foi executado.

### Dependências compartilhadas

- A integração usada no M1 não traz `marcas/companion-512.png` na arte preparada para Android. Para testar o empacotamento, foi usado o original de `fade6099b` apenas no estágio temporário. A distribuição depende da regularização desse recurso na origem.
- `NV_TOUCH_UI` também cobre outros portes. A barra, o ajuste de rolagem e a reserva para a Busca usam guardas Android e o modo Mobile. O M1 reutiliza `menu_ir`, o roteamento de `app.c`, as ações de `detail.c` e o cálculo de `layout.c`. Não houve mudança nesses contratos nem nas tabelas de idiomas.
- Ainda é preciso conferir em hardware real a rotação por sensor, os recortes, o IME do fabricante, a dobradiça e a volta do player. A verificação de TV foi lógica, sem testar uma TV física.
