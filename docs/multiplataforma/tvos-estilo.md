# Nuvio 2.1 na Apple TV

## Marco 1

O alvo `NuvioTV` em `tvos/` abre sem rede, conta ou chaves. O controle percorre o
destaque, o menu lateral, **Continuar assistindo** e **Em alta**. Selecionar um
título abre seus detalhes. Voltar recupera o foco e a posição de origem. O
marco termina antes da reprodução.

Base de 29/12/2026 — `origin/integracao/2.1` em `ca7eccf17231df05c92082fd8dac68bed07582b6`.
O pacote de design foi registrado em `f3a8bddb5`. A diferença entre as duas
revisões está no importador MDBList e seus testes. Os contratos usados aqui
permanecem iguais.

## Fronteiras

- `ios/CMakeLists.txt` e `ios/ios.m` montam um app UIKit com SDL2, OpenGL ES,
  `NV_IOS` e `NV_TOUCH_UI`. A barra e os gestos pressupõem toque. O alvo tvOS
  tem ciclo de vida SwiftUI próprio e usa o Focus Engine para toda entrada.
- `tests/menu_tvos.c` cobre o menu Dinâmica do núcleo C. O porte externo citado
  em `docs/reviews/ios/PLANO.md` não faz parte desta base. Nenhum dos dois
  fornece um executável para Apple TV.
- O Swift importa `src/nv_tokens.h` diretamente pelo cabeçalho de ponte.
  A preparação lê as tabelas de `tools/idiomas.py`, os recursos Inter e o
  catálogo em `deploy/app/art`. Só os itens de apresentação entram no pacote.
  As sinopses mantêm a língua da amostra. As barras usam progresso sintético
  de teste, sem importar o histórico do empacotador em `extra.txt`.
- `Catalog.swift` fornece títulos e filtros. `Navigation.swift` registra o
  destino e o cartão de origem. `NuvioTVApp.swift` mantém a Home montada
  atrás de Detalhes, com os controles desativados, para preservar as duas
  rolagens. `Components.swift` concentra cartões, ações e material.
- Os contratos de Home e Título indicam `ckGbJ`, `vx9ts` e `HBZm3`. No
  acervo `componentes2.lib.pen` de 29/12, esses IDs não aparecem como
  pranchas independentes. Conferi o destaque em `ORRNq`, a navegação em
  `MFmwI` e `d4j9G` e o cartaz em `Fwsz8`. O destaque inicial mantém
  *The Invite* da amostra. Detalhes usa o título selecionado. A série de
  referência MobLand, as sete abas de `aEfAY` e o fluxo de fontes ficam
  fora da amostra.
- No M2, substituir o catálogo de teste por dados do núcleo com identidade
  estável e progresso por perfil. Avaliar `src/video.h` e `src/video_apple.m`
  para AVPlayer, ciclo de vida, áudio e legendas. A regra D17 passará a
  retomar diretamente na primeira fileira. Preservar um só responsável pela
  entrada ao conectar o núcleo. Isolar eventuais adaptações C com `NV_TVOS`.

## Referências da Apple TV

Comparei o projeto `bobsupra/NuvioTVOS` com as duas variantes locais do
MacBook Pro. `tvos-perf-motion-pass` e `feat/tvos-glass-ui` partem de
`71cf4223` e têm modificações locais distintas. A referência `origin/main`
desse projeto no Mac apontava para `4f6d0788`. O alvo 2.1 é independente.
Os projetos serviram para leitura de layout e de comportamento.

- Os quadros 1 e 2 de `Glass UI Ilha/index.html`, também presentes em
  `design/glass-ilha/glass-ilha.html`, orientam a posição do relógio
  acima do menu, a coluna de ícones recolhida e a expansão com rótulos.
  A linha clara mostra o foco. O ponto na cor de acento identifica o filtro
  em uso mesmo quando o foco está em outra opção.
- `HOME-APPLE-SPEC.md` e `TVHomeModels.swift` orientam o alinhamento do
  destaque, dos cabeçalhos e do primeiro cartão de cada fileira. A primeira
  usa arte horizontal 16:9 com progresso, a segunda usa cartazes 2:3.
  Na abertura, a arte ocupa a tela e o começo da primeira fileira sinaliza
  o conteúdo abaixo, como em `ORRNq`. Ao descer, a Home enquadra as duas
  fileiras e escurece o fundo. A rolagem horizontal fica a cargo do sistema.
- `TVHomeHero.swift` da variante Glass usa uma ilha de relógio à direita,
  também presente como amostra em `ckGbJ`. Para esta versão com menu lateral
  à esquerda, adotei o alinhamento do protótipo `Glass UI Ilha`. A marca
  fica à direita. O relógio não captura o foco. A ilha de retomada depende
  dos dados de sessão e perfil do M2.
- Nos cartazes, prevalece o anel de D02 neste marco. A decisão compartilhada
  P0-2 sobre Claro e Discreto segue aberta para o M2. No menu, a linha
  focada ganha uma cápsula branca com texto escuro. O menu ocupa espaço
  próprio ao expandir para evitar sobrepor o primeiro cartão.

## Forma e interação

Aplicar `q9Z0u`, as decisões D02, D04, D11 e D67 e os contratos de Home e
Título do acervo de design. Os quadros em `design/2.1/` orientam o percurso.

| Elemento | Adaptação tvOS |
| --- | --- |
| Palco | Arte até a borda, com gradiente escuro para leitura. Respeitar os recuos do sistema e pelo menos `NV_SP_TV_SAFE` (48 pontos a 1080p, 96 pixels a 2×) nas quatro bordas. Dimensionar em pontos uma vez. |
| Tipografia | Inter embarcada. Destaque 52/700, seção 24/700, rótulo 22/600, corpo 21/400, metadados 16/500. Piso de 14 pontos. Usar o sistema para glifos ausentes. |
| Forma | `NV_R_CARD` 16, `NV_R_TILE` 20, `NV_R_ISLAND` 36 e cápsulas. Intervalos de 8, 12, 16, 24 e 40 pontos. Reservar folga para a expansão do foco. |
| Material | Liquid Glass escuro nas ilhas a partir do tvOS 26. Em versões anteriores, material escuro. Reduzir Transparência troca o vidro por `NV_C_GLASS_SOLID`. |
| Foco | O próprio cartão cresce `NV_FOCUS_SCALE` (1,06×), com anel de `NV_FOCUS_RING_W` (3 pontos) e base escura. O acento varia por título ou preferência. Exigir contraste de 3:1 no anel e 4,5:1 na tinta de ação. |
| Movimento | Resposta imediata, sem aguardar animação. Com Reduzir Movimento, suprimir escala e deslocamento. Manter o destaque e limitar a transição de opacidade a `NV_MOTION_FADE_REDUCED_MS` (120 ms). |

O clique e o deslize do Siri Remote passam pelo Focus Engine. Apenas a ação
de `Button` seleciona. A barra lateral filtra por Início, Filmes ou Séries.
Voltar no menu recupera a origem, em Detalhes fecha a página e na raiz fica
com o sistema. A suspensão conserva o estado da cena em memória. Reiniciar
o processo abre uma sessão nova.

`NuvioAccent` aceita o RGBA em decimal como preferência local de teste.
Sem preferência, *The Invite* usa `NV_C_CTA_INVITE` e os demais títulos usam
`NV_C_ACCENT`. Valores sem contraste suficiente voltam ao padrão. A conexão
com `ajustes_acento()` depende da integração com os perfis do núcleo.

## Verificação

Na raiz do repositório, com Python 3, XcodeGen e Xcode selecionado, executar
os comandos a seguir. Os builds de verificação dispensam assinatura.

```sh
bash tvos/build.sh test
bash tvos/build.sh appletvsimulator27.3
bash tvos/build.sh appletvos27.3
bash tvos/build.sh appletvsimulator27.3 build-for-testing
TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1
```

O MacBook Pro tinha Xcode 27.3 (27C47) e os dois SDKs, mas somente runtimes
iOS em 29/12/2026. Para instalar o runtime quando houver espaço, executar
`xcodebuild -downloadPlatform tvOS` e conferir `xcrun simctl list runtimes`.
Usar o esquema `NuvioTV` no simulador Apple TV 4K em 1080p e em 4K.

O script prepara o catálogo, as traduções e `tvos/NuvioTV.xcodeproj` localmente.
Após gerar o projeto e criar o simulador, executar o teste remoto com o UDID
obtido em `xcrun simctl list devices available`. Conferir os anexos Home, Menu,
Fileiras e Detalhes no resultado do XCTest.

```sh
xcodebuild test -project tvos/NuvioTV.xcodeproj -scheme NuvioTV \
  -destination "platform=tvOS Simulator,id=$TVOS_UDID" \
  -derivedDataPath "$PWD/tvos/.build/ui"
```

| Onde | Percurso | Aceite |
| --- | --- | --- |
| Mac | Testes Swift com o catálogo local | Identidades únicas, duas fileiras por filtro, restauração da origem, ação única e contraste mínimo. |
| SDKs | Compilar para simulador e dispositivo | Executável, recursos e fontes presentes em ambos os bundles. |
| Simulador e aparelho | Abrir a frio sem rede e pressionar Baixo | Um foco inicial em Ver detalhes, marca e início de Continuar assistindo. Baixo revela as duas fileiras com foco em Fallout. Nenhuma tela preta. |
| Simulador e aparelho | Abrir o menu pela esquerda, mover entre filtros e voltar sem selecionar | Relógio e menu na mesma margem. Só uma linha iluminada. O ponto de seção ativa continua na opção original. Voltar recolhe o menu e recupera o cartão. |
| Siri Remote físico | Alternar cliques direcionais e deslizes curtos, segurar uma direção, soltar e clicar no centro | Um alvo por vez, sem salto duplo no clique, sem abrir durante o deslize, uma página por seleção. |
| Simulador e aparelho | Focar um cartão além da primeira tela, selecionar e voltar. Repetir na outra fileira e no destaque | Mesmo título, fileira e deslocamento. Menu abre pela esquerda, troca o filtro e devolve o foco ao conteúdo. |
| Simulador e aparelho | Enviar ao segundo plano e reabrir na Home, no menu e em Detalhes | Preservar filtro, página e foco. Voltar de Detalhes ainda recupera a origem. |
| TV em 1080p e 4K | Comparar extremos das fileiras e textos longos com e sem redução de movimento e transparência | Sem corte de foco ou texto essencial. Vidro vira sólido e o foco permanece legível sem zoom. |

Guardar capturas de Home, menu e Detalhes fora do Git, junto dos logs de
build. O aceite visual e a prova de gestos exigem execução no destino.
