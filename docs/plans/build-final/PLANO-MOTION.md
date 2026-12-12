# Plano 3 · Motion da TV, da tecla ao quadro apresentado

11/12/2026 · Auditoria estática de `origin/integracao/2.1` em `9d578cb1837b23fb155bf7fe24b52a71e0b7c377`.

**Uma entrega exige trajetória, resposta à interrupção e cadência.** Uma foto do destino esconderia três problemas já localizados. O menu Mais desliga a política de movimento reduzido para mover a forma. A folha do Guia pede 120 ms a uma função que termina imediatamente nesse modo. E o modal compartilhado pode pular para o destino depois de três quadros lentos. Corrigir esses caminhos antes de replicá-los nas demais telas.

Este documento mapeia o código, os contratos e a prova a implementar. Nenhuma medição nova de hardware, execução do app ou captura foi feita para esta análise. Os tempos abaixo são parâmetros, cálculos ou requisitos. A aprovação de um board não certifica a implementação.

- **Agora**, no mesmo ciclo dos [ajustes do motor](PLANO-OTIMIZACAO-C-OPENGL.md), preparar o relógio injetável, o traço, a comparação independente, os dados de teste, os caches e a medição de apresentação. Manter a prioridade dos lotes de fluxo se houver conflito.
- **Na [fase final](PLANO-MATERIAIS-UI.md#fase-final)**, repetir o inventário no SHA integrado, completar as rotas dos lotes e fazer a prova tela a tela. Uma execução coordenada produz dois resultados automáticos, trajetória e cadência. Não há aprovação humana entre as etapas.
- O escopo é TV. O vínculo do F12 consta porque o evento remoto muda o estado da TV. Os tempos do documento web ficam separados do orçamento de renderização nativo.

## 1. O contrato que alimenta a prova

As linhas de C abaixo são relativas a `src/` no objeto Git indicado. As especificações são relativas à raiz de design de TV, em `DESIGN.md`, `docs/fluxos/` e `review-exports/`. Usar o ID **junto com** fluxo, estado, revisão, material e escala. Identificadores de pose situam origem e destino. Só uma tira temporal, contrato escrito ou série com timestamps determina o percurso. Usar exclusivamente exportações e metadados autorizados.

| Origem | Regra e consequência observável |
|---|---|
| `DESIGN.md:405–415` · sobreposição | Folha, painel ou Pergunta nascem da caixa da Ilha/relógio em 320 ms expo. A saída da folha F05 é 180 ms ease-in. Hub e modais curtos fecham em 140 ms. Guardar a caixa real do acionador, inclusive aviso, relógio oculto e volta de subfolha. |
| `:410–411` · lateral e página | Lateral de categoria/Grade em 280 ms expo. Cartão vira página em 500 ms Bézier `(.2,.8,.2,1)` com 160 ms de cruzamento de conteúdo no progresso. Back no meio preserva a pose. |
| `:412–414` · base, carregamento e acessibilidade | Toast/base em 320 ms expo, alfa de 0 a 1, deslocamento de −24 px até y1032. Esqueleto só após 200 ms de carga fria. Reduzido troca o percurso geométrico por alfa de 120 ms e elimina pulso de carga. |
| `:324–332,340–342,356` · F05 | G-01 e VM16 usam a cápsula com prévia em x direito 1872, y31, h64. G-04 e VM6 valem nos dois materiais. Dock retoma foco só depois do limiar. VM13–15 ligam Fontes, Pausa e Kids aos pilotos. VM14 precisa manter editorial e Trakt também em reduzido. |
| `:373–376,380–383,455` · casos específicos | Hub MV-01 a MV-10 segue abertura 320 expo, saída 140 e alfa reduzido 120. F12 M3/M4/M5/M7 aprovados com prova obrigatória. Órbita usa 650 ms Bézier `(.22,1,.36,1)`. |

Tempos nas tabelas em **ms**, distâncias em px lógicos a 1920×1080. `R` representa o comportamento reduzido encontrado. `R120` significa geometria final sem percurso e alfa de 120 ms. **Corte** indica que o canal chega direto ao alvo. Se apenas a posição corta, verificar o alfa independente. Onde há somente poses, aplicar a regra comum da ação e registrar qualquer lacuna de tempo como tal. Cada linha inclui ida, volta e interrupção quando existem. Troca de estado, prazo de rede, contador e duração de mídia têm relógios distintos.

### Curvas que parecem iguais na última foto

| Símbolo | Função para tempo normalizado `u` ou tempo `s` em segundos | Onde conferir |
|---|---|---|
| L, S, C | Linear, `u²(3−2u)`, `1−(1−u)³` com `u` limitado a [0,1]. Fechar com `1−C(u)` difere de `C(1−u)`. | `anim.h:30–33,91–113` |
| E | Expo exata `1−2^(−10u)` com o último valor fixado em 1. Atinge 0,5 em 10% da duração. | `guiav5_doca.inc:271–277` |
| X, B, I, I42 | Bézier `(.16,1,.30,1)`, `(.2,.8,.2,1)`, `(.4,0,1,1)` e `(.42,0,1,1)`. Resolver `x(v)=u` antes de ler `y(v)`. O nome `gv_ease_expo` implementa X. | `modal21.c:182–201`, `guiav5ui.c:60–75` |
| K(k) | `1−exp(−k·s)` para degrau unitário. Para 95%, `s=ln(20)/k`. K25 leva 119,83 ms, K9 leva 332,86 ms. Não têm fim exato. | `anim.h:26–29`, `layout.h:857–859,894–901` |
| W(ω), G | Mola crítica de segunda ordem. Em repouso inicial, `1−(1+ωs)exp(−ωs)`. G usa ω=11,5 rad/s. Velocidade inicial importa ao mudar o alvo. | `anim.h:59–77`, `nv_tokens.h:104–105` |
| P, M, corpo | Molas de pílula `(ω=10; ζ=0,72)`, modal `(ω=7,5; ζ=0,80)` e corpo `(ω=10; ζ=1)`. As duas primeiras admitem repique. | `movimento.h:20–44`, `nv_tokens.h:106–109` |

Gravar `omega` e `zeta` separadamente. Quando o board escrever uma fórmula, ela decide a amostragem. Uma indicação genérica de “expo” sem fórmula não prova que X esteja errado. Comparar com as poses. Conflito entre fontes aprovadas vai ao dono com os dois IDs e o trecho divergente. Nenhuma curva nova por inferência.

## 2. Motor real e pontos em que se perde a trajetória

### Primitivas e política

A busca lexical em `src` encontrou **1.319 ocorrências em 131 arquivos**, incluindo cabeçalhos, código legado e plataformas condicionais. A contagem mede a superfície de auditoria. Não equivale a 1.319 animações de TV. Reproduzir sobre `*.c`, `*.h` e `*.inc`, fora de `anim.h` e `movimento.h`, descartando linhas iniciadas, após espaços, por `//`, `/*` ou `* ` e o sufixo desde `//`. Contar cada ocorrência com limite inicial de palavra de `(anim_[a-z0-9_]+|mov_mola(_assenta)?) *\(` por linha, inclusive aninhadas.

| Fonte e ocorrências externas | Propriedade do passo | Interrupção e reduzido |
|---|---|---|
| `anim.h:23–33` · `anim_mola` 313, `anim_clamp` 433, `anim_mistura` 168 | K persegue o alvo a partir do valor atual. Clamp limita. Mistura faz `a+(b−a)t` e admite extrapolação. | K muda alvo sem reinício e salta em R. Clamp e mistura não consultam a política. Inspecionar todo progresso calculado à mão. |
| `anim.h:59–88` · `anim_mola2` 70, `anim_mola2_reduzida` 23, `anim_reduzida` 1 | Para `x=atual−alvo`, `c=(v+ωx)dt`, `e=exp(−ωdt)`, o novo valor é `alvo+(x+c)e` e a nova velocidade é `(v−ωc)e`. Limita dt a 50 ms, mantém valor se dt ou ω não positivos. | Preserva posição. Zera velocidade contrária ou ao cruzar o alvo. R zera a velocidade da mola e termina a posição. Não exigir continuidade de velocidade na inversão que explicitamente a zera. |
| `anim.h:91–123` · `anim_suave` 180, `anim_saida` 16, `anim_rampa` 71, `anim_atraso` 3 | S e C usam o progresso fornecido. Rampa linear anda `1000dt/ms` até o alvo, portanto uma volta parcial custa só a fração percorrida. Atraso limita o índice a 0…7. | S e C não controlam R. Rampa vai ao alvo mesmo com duração 120. Atraso devolve 1 em R. Conferir `comecar.c:847` e `streams.c:8862` na última entrada escalonada. |
| `anim.h:131–145` · `anim_expande` 1 | Em `detail.c:7702–7703` abre a largura em 160 antes de revelar o rótulo em 120. Na volta esconde rótulo antes de recolher. | Inverte os dois canais pela ordem, sem carregar sobra de tempo entre fases. R fixa ambos. Testar uma tecla no limite entre largura e rótulo. |
| `anim.h:158–177` · `anim_borda_bater` 17, `anim_borda_passo` 9 | Ida K32 até pelo menos 90% da amplitude, volta G até distância inferior a 0,25 px. | Nova batida reinicia velocidade. R não arma e limpa posição, velocidade e alvo. O índice de foco não muda. |
| `movimento.h:28–44` · `mov_mola` 1, `mov_mola_assenta` 13 | Quatro subpassos de Euler semi-implícito com `dt≤50 ms`. Aceleração `ω²(alvo−x)−2ζωv`. Assenta com erro abaixo de 0,0015 e velocidade absoluta abaixo de 0,02. | Redireciona com a velocidade armazenada. R verifica política e ajuste e zera velocidade. O passo muda o resultado numérico. Reproduzir os quatro subpassos no teste da primitiva. |

`app.c:8974` atualiza `anim_politica_reduzida` por quadro. **Separar o avanço de alfa do bloqueio de geometria** em funções com intenção explícita. Não desligar globalmente a política para um componente como `detail_acoes.h:7–14`. Preservar o comportamento de temporizadores funcionais e medir também o primeiro quadro depois de alternar R durante a interação.

### Modal, cancelamento e foco

1. `modal21.c:203–254` usa como reserva a caixa `(1709,31,163,64)`, memoriza origem e destino, ignora nova abertura enquanto fecha e pode exigir soltura do OK inicial. Tela abre em B500, demais formas em X320. Em R o destino já existe com alfa zero.
2. `modal21.c:334–364` interpola caixa, raio e véu pelo progresso `p`. O corpo usa `clamp((p−0,6)/0,4)`. O intervalo de 40% de **progresso geométrico** não garante 160 ms de tempo. Em R forma, véu e conteúdo seguem L120.
3. `modal21.c:258–298,371–401` captura a pose visível. Fecha com I em `180×p` durante abertura ou 180 completo. R e saída do salto usam `120×alfa`. Abaixo de 1 ms termina já. `:404–432` exige aberto, conteúdo integral e OK liberado para ativar. Foco visível e permissão para executar são campos distintos.
4. `modal21.c:301–332` conta passos acima de 33,3 ms. No terceiro consecutivo fixa caixa e véu e completa o conteúdo por alfa, ou encerra o fechamento. Reproduzir com três passos de 34 ms em ensaio separado. Uma sequência pode perder o percurso mesmo sem ultrapassar 50 ms. Registrar `M21_SNAP_ABRINDO` e comparar cada pose contra o tempo real. Não usar essa troca de modo para aprovar motion normal.
5. `modal21.c:534–538` chama de crossfade uma razão linear que já vale 1 no primeiro instante positivo em R. Conferir se o chamador desenha também o conteúdo anterior. O nome da função não garante duas camadas.

Para cada ação reversível guardar instante, identificador da transição, origem, alvo, caixa exibida, velocidade, raio, recorte, alfas, acionador, foco anterior e evento que abriu. Ao inverter na mesma marca de tempo, a primeira pose da volta deve reproduzir a última da ida. Nos percursos com curvas diferentes, resolver a inversa monotônica ou iniciar do valor amostrado segundo o contrato. Não inverter somente a caixa e reiniciar texto, véu ou vídeo. Invalidar respostas assíncronas da geração cancelada. Em ações com bloqueio explícito, registrar descarte ou fila e demonstrar que a tecla não se repete no destino.

### Relógios que precisam concordar

| Origem | Evidência atual | Consequência para a prova |
|---|---|---|
| `quadroc.h:24–43`, `main.c:2233,2298,2385–2405,2450–2451,2532` | Delta de alta resolução convertido por frequência. Primeiro quadro e retorno de suspensão explícita recebem zero. O app recebe até 100 ms. | Guardar o delta bruto antes do limite, o efetivo e o de cada controlador. Recomeçar sequência após suspensão. Preservar os travamentos reais. |
| `main.c:546–560,737–739,2375`, `guiav5ui.c:3563–3577`, `guiav5_doca.inc:173–178` | Repetição e soltura usam ticks inteiros. O Guia calcula `gv_dt` no desenho por `SDL_GetTicks()` e limita a 50 ms. A hora usa `time(NULL)`. | Fixar apenas o argumento de `app_atualizar` deixa o Guia dependente da máquina e da escrita dos PNGs. Injetar também ticks, hora, entrada e callbacks. |
| `main.c:2455–2472,2497–2506,2523–2532,2651`, `gputempo.c:59–65,88–112,142–143` | `[qd]` filtra intervalos acima de 25 ms. Fases e uploads dizem respeito ao quadro já executado. O relógio GPU é diagnóstico opcional, assíncrono, com `disjoint` e implementação vazia em outros caminhos. | Correlacionar pelo número do quadro. Um resultado de GPU atrasado não pertence automaticamente ao quadro corrente. Ausência de consulta não é GPU de 0 ms. |
| `main.c:2654–2731`, `swapint.h:20–54` | Vsync pedido conforme vídeo e camada. Há swap omitido no Android, espera do player e piso solicitado de 17 ms no webOS com prévia, vidro e `playerClockUi`. A marca vem depois da espera e descarta intervalos acima de 250 ms. | `1000/17≈58,82` é só a conta nominal. O piso pode conflitar com p95 de 16,7 ms. Separar espera pedida, efetiva, swap, exibição e sincronia A/V. Um travamento de 300 ms desapareceria do agregador. Registrar antes do filtro. |

## 3. Mapa de transições por fluxo

Cada grupo informa as fontes de design adicionais à seção 1. Os IDs locais se repetem entre fluxos. `F05/T5` e `F00/T5` são ações distintas. “Sem rota localizada” descreve a busca na revisão auditada. Para fechar tal caso, o lote entrega o acionador e um traço da rota efetiva ou implementa a transição faltante.

### F00 · Entrada e perfis

Fontes em `fluxo00/motion-fluxo00.md:84–204,242–264`, `verificacao-lote-5-movimento.md:7–29`, mapa de captura e `review-exports/fluxo00/`. O documento antigo ainda diz “snap” para algumas trocas. A regra restaurada em 11/12 preserva a geometria final com fade de alfa.

| Ação e referência | Código e trajetória encontrada | Comparação, R e interrupção |
|---|---|---|
| T1 Boot `tkjss`, `j2PlvL`, `l0neOt` | `boot.c:9,89–142`, `login.c:700–705` · frente W6, fase 1,6 até repouso 0,05 rad/s. Logo em 350, canto a partir de 950 em G, painel em 1000, janela ativa até 1517 sem antecipação. | OK/Back antecipa painel e repouso. R dispensa varredura e usa L120. Rastrear `qualidade` porque `boot.c:118–126` acumula pressão e pode parar os véus. |
| T2 painel `l0neOt` | `login.c:112–117,1739–1751` · G com dy24, colunas dy12 em 0/40/80. | Entrada única. Conferir revelação do QR junto da coluna por recorte, título persistente e R120 sem cascata. |
| T3 QR, email, erro `P4iOpp`, `BcLyM` | `login.c:807–817,1752–1768` · dimensões G. Antigo some até p=0,40, novo entra desde 0,25 com dy12. | Caixa muda de alvo e conteúdo reinicia. Email anterior excluído da camada de saída. Provar título único e estado interrompido. R120. |
| T4 renovar e T5 aguardar `FcGTH`, `l0neOt` | `login.c:747,754–763,1183,1210` · K25/G no código, ponto senoidal de período 2000 e alfa 0,45…0,85. | Código novo reinicia revelação. QR permanece. R120 no código e ponto fixo em 0,85. |
| Teclado `KLhYp`, `X7Qqm` | `teclado.c:1375–1395,1911,2165` · abre K9, saída F00 em 180 com alfa S. | R entra direto, fecha em 120 e fixa cursor. Provar reabrir durante fechamento e a composição sobre login. |
| T6 sucesso `yRf5i` | `login.c:749–753,1740–1741,1780–1787`, `app.c:9085–9097` · espera 360, C180, dy−12. | Sequencial até Perfis. R mantém espera e alfa 120. Testar ausência de um quadro vazio. |
| T7 entrada e T8 foco `cfjuP`, `q0gC4g`, `Acd13` | `perfilsel.c:193–197,1386–1388,1457–1481,1940–1941` · G dy24, 70/item até índice 7, K25, borda K32/G. | Foco muda alvo. Conferir escala 1,06 e batida de 12 da ficha T8, inclusive última tecla sem wrap. R120 na entrada, foco direto e sem rebote. |
| T9 PIN `BYWAN`, `P1xDF` | `perfilsel.c:172–173,1459–1464,1508,1753–1754,1791–1792` · véu K9, cartão G de 0,96 a 1 e dy24, erro de 12 px por 400 com seno a 50 rad/s. | Back inverte da pose visível. R120, erro estático. Provar tentativa seguinte durante erro sem deslocar a caixa. |
| T10 passos e T12 Back inicial `a3a55`, `R9UXt`, `W7Z9CN`, `E8Py7` | `comecar.c:647–657,876–879,1296–1307` · foto anterior C180, próximo G ±24 e intervalo 40. | Back inverte sinal e sai +24 no início. R120 sem translação. Verificar continuidade entre três passos rápidos. |
| T11 Gerenciar `A5ZiR`, `UR9It`, `NseIF` | `perfisedit.c:329–341,547–561` · G ±24 e entrada K9. | Back troca o sinal e reinicia progresso e velocidade. Conferir cruzamento de T3 e R120. |
| T13 foto e prévia `cfjuP` | `perfilsel.c:905–922,965–987,1622–1626`, `revela.h:36–38,64–71` · C220, prévia após 180 estáveis, fundo K9 e linha K25/G. | Novo candidato cancela espera. R120. Injetar foto tardia da seleção anterior. |
| Perfil para Home `n9AJh`, `ORRNq` | `app.c:9223–9234`, `abertura.c:24,35–48,120–146` · abertura inicial padrão com espera mínima 350, saída 560, véu cúbico e marca quadrática, zoom W9. Direto usa 0/220. | Sem morph próprio localizado. R remove zoom, mas conserva duração do estilo. Separar essa abertura da T1 deslogada e verificar alfa 120. |

### F01 · Home, navegação, descoberta e busca

Fontes em `fluxo01/LOTES.md:58–64`, `efeitos-fundo.md:82–101`, `capture-map/` e `review-exports/fluxo01/`. Para Busca não foi localizada tira autônoma numerada como F03. O código F03-U da atualização aparece no acervo de Modais, tratado abaixo.

| Ação e referência | Código e trajetória encontrada | Comparação, R e interrupção |
|---|---|---|
| Foco e fileiras `Kp9hi`, `ycTHB`, `Y84Hh`, `mEmTz` | `home.c:5119–5155,10172,10496`, `revela.h:42–54,99–116` · K25, G, entrada C300 a cada 38 por coluna com dy22. | Molas mudam alvo. R fixa foco, scroll e onda, com brilho em 120. Conferir repetição, borda e a linha que chega atrasada. |
| Dinâmica `OcDC2`, `j1iCL` a 65%, `FnOT8`, `bo8Ag` | `home.c:1101,2768,5190–5195,5374–5405,6622–6626` · G vertical, S sobre 410 px para hero/luz, arte da luz S180, texto nos primeiros 40% do caminho. | Scroll reverte, arte reinicia. Texto vinculado à posição. R luz S120, rampa do hero corta. Checar pose de 65% pela distância. |
| Carrossel `G1rx3J` histórico | `home.c:786,5085–5095,6862,6942–6949,6980,7071`, `layout.h:611` · deslize C520 ou cruzamento S220. | Aguarda fim do deslize para nova troca. R direto. Medir a entrada retida e não confundir com inversão. |
| Menu de linha `iinSL`, `Yahxt`, `OSNdJ` | `ctxmenu.c:2009–2046,2518,2546` · K9 e painel K14, dy24. | Redirecionável. R pede 120 à rampa global e corta. Confrontar a abertura de painel com 320 expo. |
| Ilha `qMZDS`, `vJ3a8`, `O6QgDN`, `R0rZi` | `ilha.c:439,2516,2618–2644,2825–2856,2951`, `ilha_voo.h:20–43` · P/M, voo W11 normalizado em 560, dissolução de vídeo 150 e pulso 320. | Modal muda alvo, voo inverso sem prova. R120 sem voo. Conferir acionador no retorno e cruzar com F11/M12b. |
| Barra Moderna/Padrão e topo `HUC6c`, `AmZpp` | `menu.c:155–162,668–693,885,1694–1695,1793–1800` · véu S230/150, P ou ω10 ζ1, cápsula W15,49 e alfa W17,32. | Volta da posição corrente. R direto. Separar esta navegação da lateral de categorias de 280. |
| Barra Dinâmica e Streaming `HUC6c` contextual | `menu.c:968–982,1024,1155–1187,1597–1603` · W13/17, scroll W14, pílula K10. Streaming expo420, intervalo 50, dy22, altura K10. | Painel muda de alvo, Streaming reinicia, R direto. Falta referência temporal específica para o segundo percurso. |
| Busca e resultados | `app.c:1679–1685`, `busca.c:490,1740,1775–1799,1844–1861,2400–2414,2537–2560` · rota direta, K25, G, onda C300/38 e arte C220. | R direto, molas mudam alvo. Debounce de 300 é de rede. Verificar separadamente a carência de 200 do esqueleto. |
| Spotlight, voz, teclado e lista | `spotlight.c:1585,1610–1611,1623–1634,1658,2303` · entrada/saída K16/22 seguida de S, teclado K9, voz K18, foco K25, linhas K14 e G. | Retorno por alvo, R corta as molas. Conferir a camada ativa e latência do microfone sem atribuir o tempo de voz ao painel. |
| Explorar, Climas e linhas | `explorar.c:274–278,1158,1352,1525,1625,1709,1729,1829,1876,2300–2306,2344–2347,2366` · `1−(1−u)⁴` em 350, 400 ou 450; intervalos de 40 ou 60. Pulso `0,55+0,45 sen(3s)`, dock e foco K14, scroll K10. | R completa entrada, para o pulso e fixa alvos. Provar interrupção da cascata por navegação; não atribuir a este relógio a duração da página externa. Sem tira específica localizada para a curva de quarto grau. |
| Ver tudo, abas e filtros | `vertudo.c:1370–1373,2389–2397,2745,2785–2814,2842` · página K9, abas K25, posição/largura K15 e scroll G. | Mudança de alvo e R direto. Se aberto de cartão para página, provar B500/160 na composição externa. |

### F02 · Detalhe e episódios

Fontes em `fluxo02/specs-fluxo02.md:13–126`, `fluxo02/LOTES.md:50`, `review-exports/fluxo02/` e `DESIGN.md:411,455`.

| Ação e referência | Código e trajetória encontrada | Comparação, R e interrupção |
|---|---|---|
| Cartão para Detalhe `srj7l` | `app.c:1424,10299–10300`, `detail.c:1962–1966,2028,4960–4963,5934,5979,11358` · K9 seguido de C, conteúdo desde 0,45. | Back muda alvo, R direto. Falta contrato B500 e janela temporal de 160 comprovada. Testar origem Home e Busca. |
| Hero para episódios `sbLma` a 65%, `Gv5G6` | `detail.c:5185–5190,5943–5950,6188–6192`, `detail_rolagem.inc:181–182` · G, página K3,8/7,6, deslocamento 267 na pose de 65%. | Cima desfaz durante percurso. R scroll direto e alfa manual 120. Verificar a composição na fração indicada. |
| Mais `KvIBz`, `F77sU` a 50%, `YZKiZ` | `detmais.c:183–198,253–257`, `detmais.h:68–69`, `detail_acoes.h:7–14` · W22 e W26. Conteúdo entra depois de 96% e sai antes da forma. | Back/Esquerda interrompem. **Há geometria em R** por suspensão explícita da política. A pose fixa de teste `shotMola` não prova o movimento. |
| Órbita `eIowM`, `hYiZf`, `EPUjR` | `detail.c:1350–1352,6121–6127`, `detail_rolagem.inc:541,1192–1207` · posição G e passo 460. | R direto. Redireciona mas diverge de 650 Bézier `(.22,1,.36,1)`. Medir caixa externa 420×264 separada do frame interno de vídeo. |
| Menu e Stage `ZdKVs`, `iqYfG`, `ksVSz` | `episodios.c:646,675–683` · K9 ou P, troca interna 180. | Menu reversível, R direto. Respiração de 12 s do Stage sem implementação identificada neste caminho. Verificar os demais estilos. |
| Filmografia, ano, aba, créditos | `filmo.c:78–106` · K9, ano K3,8, G, foco K25. | R direto, alvos redirecionáveis. `tests/j4_sheet_motion.sh:6–16` verifica fontes por padrões. Ainda é preciso provar texto ancorado e revelação por recorte em cada quadro. |

### F03 · Identificação e atualização compartilhada com F09

Não há diretório independente `fluxo03` entre as exportações consultadas. Não deduzir a identidade de um fluxo pela lacuna numérica. Há referências verificáveis a **F03-U1…U5 dentro de F09** em `fluxo09/lote-fluxo09.md:29–30,435,527,936–937,1011,1042,1053–1054,1082`.

| Ação e referência | Código e trajetória encontrada | Comparação, R e interrupção |
|---|---|---|
| Disponível, baixando, instalando, pronto, falha `weRF0`, `tLedu`, `ma2w3`, `fCZVR`, `tSZrD` | `atualizacao.c:1257–1275,1443–1475` · origem real da Ilha ou reserva, folha P5 X320/I180 proporcional, R120. | Verificar Back parcial e destino atualizado na troca. U1/U4 focam Depois. Não aprovar pela pose forçada já aberta de `:1431–1440`. |
| T3a `l614ic…RUwos`, T3b `YdF4U…whx5x`, trilho `roBpL…N9XEY` | `atualizacao.c:161,1466–1473,1502–1504,1659–1661` · reinicia em cada estado, multiplica o corpo por `0,35+0,65·L160`, muda altura diretamente. | A tira pede cruzamento 160. Procurar a saída do estado antigo, R interno corta. Trilho em 0/40/100% só com progresso real. Provar erro, nova tentativa, instalação oculta e aviso de retorno. |

### F04 · Dock, Sense e Farol

Referências em `fluxo04/specs-fluxo04.md:13–21,212–254`, `review-exports/fluxo04/`, entregas `entrega-nuvio-ui-fluxo04-componentes-v2-ilha.md:45–52`, `entrega-nuvio-ui-fluxo04-polimento.md:20` e `ux-parecer-fluxo04.md:265–266,876`.

| Ação e referência | Código e trajetória encontrada | Comparação, R e interrupção |
|---|---|---|
| Dock `vgCDw`, `Dl7l4`, `mmJ6O`, `Sf7XR` | `salvospainel.c:1781–1784,3059–3064,5854–5868,5955–5976` · M desde Ilha ou lateral, corpo depois de 45%, aba ω10 ζ1, pílula P. | Painel muda alvo, aba reinicia, R direto. Provar início na caixa certa e o movimento do painel de 320. Não herdar o VM6 do Guia. |
| O1-M1 `E52fT` a partir de `EIpcw`, `IDRAT`, `U6h8j`, `a0fJs1` | `senseui.c:1705–1722,1757–1771,1808–1823,2988–3006` · alfa K16, lavagem em 180 passos de 66, pontos L220/320. | Alfa reversível, R120 e lavagem parada. Não localizados recolhimento 360 e reabertura 480 da entrega. Distinguir fade da Ilha de 200 e da lavagem de 120 no parecer. |
| F-M1 `k8eys` a partir de `sMmeL`, `UA17h`, `RpWOH`, `DPaeg` | `farolilha.h:41–46,56`, `farolilha.c:20–106` · S, espera 360, rola 420, reúne 280 a cada 40, espalha 280 a cada 12 e assenta 240 a cada 60. Último de seis termina em `360+420+760+5×60+240=2080`. | R espera 200 e dissolve em 200. A nota indica cerca de 1,6 s e Desfazer inverso. `farolilha_fm1_amostrar` só tem definição e declaração em `src`. Ligar o amostrador ao desenho real e provar o retorno. |

### F05 · Guia, Esportes e multiview

Atlas `JVCsq`, movimento `eYsYq` de `N8e95`, contratos `q6pa3s`, `l7pI92`, `W2pmIN`, `aAEF9`, `cWTyx`. Conferir `fluxo05/specs-fluxo05.md:9–143`, `impeccable-lote.md:210–219,318–324,374–402`, `ux-parecer-fluxo05.md:171–174,485–486,520–522,559–570` e as exportações `fluxo05/eYsYq.png`, `fluxo05/V-M.png`, `fluxo05/vod-r1/`, `f05-tmp/`.

| Percurso e board | Código e trajetória encontrada | Contrato, R e reversão |
|---|---|---|
| T0 Hub `dOd93` para Resumo `p1QxA` | `guiav5_esportes_hub.inc:223–227,420–423`, `guiav5_evento.inc:228–251`, `guiav5ui.c:3573,3596–3604,3648` · página S320, +18 e alfa. Hero `(48,218,1216,524)`. | Board pede `(48,208,1196,496)`, B500/160 pela caixa do Hub. Back usa histórico em `guiav5_esportes.inc:61–75`, R corta. Falta conectar os dois retângulos. |
| T0b Agenda para Saddle `o4oFv5`, T0b-R e segundo Back | `guiav5_esportes_hub.inc:461–464`, `guiav5_evento.inc:228–247,791–800` · abre detalhes com p=0, em R p=1. | Previsto sair diretamente do Hub. Primeiro Back congela pose e vai a Resumo em B500, segundo cria trecho até Hub. Hoje inverte o movimento interno e consome histórico. |
| T1 Resumo para Saddle `p1QxA`, `o4oFv5`, `QEfKv`, futuro `BISxv`, encerrado `aenyj` | `guiav5_evento.inc:62–108,403–407,603–609,670–699,736–753`, `guiav5_esportes.inc:806` · B500, detalhes `clamp((B−0,25)/0,55)`, abas acima de 0,5. OK troca alvo preservando o progresso. | Real `(720,240,1152,648)` até `(912,294,960,540)`. Centro y564 em vez de y492, desvio constante de +72. Referência y168/222 e futuro `(852,188,1020,416)`. R corta. `esportesui_fundo` com deriva senoidal não prova vídeo persistente. |
| T2 Saddle para Resumo | `guiav5_evento.inc:84–108,791–800`, `guiav5_esportes.inc:61–75,806` · B em marcha inversa sobre a fração restante. | Back limpa troca de aba, devolve foco 2094, OK reabre. Falta R120 e caminho específico do segundo Back. |
| T3 abas `o4oFv5`, `QEfKv`, `TZl5s`, `MIpYt` | `guiav5_evento.inc:106–125,693–698` · L160 reiniciado ao substituir a aba anterior. | A ficha exige aba e conteúdo no mesmo quadro. R já é direto. O cruzamento atual entre abas não cobre o cruzamento do morph de página. |
| Contorno do Match | `guiav5_evento.inc:35,87–105,127–133,778–787`, `guiav5_esportes.inc:810` · asas K12 com alvo variável. | R direto. Verificar por que Lens/Canopy, tratados como estudos, continuam selecionáveis além de Saddle. |
| T4 Grade baixa/alta `eg21Y`, `hRnRR`, `zlvdD`, Cartões `wA7Od` | `guiav5_doca.inc:23–27,48,67,313–325,342–348,887–894`, `guiav5ui.c:4159–4163` · B500 até topo 147, origem 451 ou 456, base 1032, hero `1−B`. Cartões em 574. | Repetição inverte progresso em Grade sem folha. R fixa altura e dá L120 à dock, hero corta. Provar recuperação da célula quando o recorte muda. |
| T5 Opções `jI4gr`, canal `z4DxSp`, Vincular `vcOsl`, Saúde `J9EphP`, Buscar `q6vwLw` | `guiav5_doca.inc:916–948,1008–1010,1088,1125,1162,1255,1321–1335`, `guiav5ui.c:3548–3553,3571–3583,3695–3700` · X320, corpo entre 35% e 75% do tempo, I42 em 180. Back por inversão de forma em 24 iterações. | Folha em x1232 y31 w640. Em G-04 h864 ante 862 da tira. Comparar foco inicial 5100 com Favoritos 5101 em `guiav5ui.c:1904`, `guiav5_doca.inc:1037–1039`. R pede rampa 120 que corta. Alfa não participa da inversão geométrica. |
| T5 folha sobre folha | `guiav5ui.c:3552,3583,3640–3646,3700` · fixa caixa da segunda e revela conteúdo em 120, suprime camada anterior. | Back restaura folha anterior inteira. R corta. O encadeamento R17 é proposta, sem autorização para inventar outro morph. |
| T5 DVR `x7crTo`, `mKYQ3`, `F3qo1p`, editor, E-03 `cycqt`, C-08 `ZimJT`, M-06 `f5k5D`, PIN `YkOLX` | `guiav5ui.c:693–696,722–733,1851–1858,1960–1961,3455–3457,3495–3497,3544–3560`, `guiav5_esportes.inc:625–648` · S320/180, escala centrada 0,96 e alfa. | Fecho legado desde 1, sem origem relógio, R direto. DVR/editor 1440×800 ante largura 760 de D-01 e 640 das demais. PIN passa por página bloqueada. |
| T6 seletor E-02 `zOBcf` no Hub e na liga | `guiav5_esportes_hub.inc:411–418,448–459`, `guiav5_esportes.inc:62,203–211,344–354,791–796` · liga e desliga imediatamente em `(642,28,1230,920)`. | Board `(48,28,940,920)`, expo320, conteúdo após 120, saída 180 com corpo saindo em 90. Back restaura acionador, falta começar na pose corrente. R direto em lugar de R120. |
| T7 liga `hsbSC`, `OmCo9`, `iDDIj` | `guiav5_esportes.inc:344–354,698–721,867` · filtra Hub e fecha ou página genérica S320. Back histórico, R direto. | Mesma competição volta à primeira aba. Outra pede palco 160/+18, Hub cruza hero com prévia fixa 720×405 em 160 e permite reverter. Provar Chave/Tabela e aba imediata. |
| T8 multiview `yAiwd`, `AiYeE`, `yRNV4`, `CIqcA`, `H8xG2V`, `f5k5D` | `guiav5ui.c:761–766,1372,1458–1464,1495–1501,2069–2077` · caixas W22 redirecionáveis. Item novo S260 de 0,94 até 1 com alfa. | Board B320 para layout e R120. R corta a mola mas o nascimento usa ticks diretos. Confirmar foco e áudio ao trocar `mv_main`. Áudio 120 consta como proposta. |
| T9 timeshift `GB1bq`, `K5fgf` | `player.c:5942,5967–6003,6025–6029`, `timeshift_regras.h:23,139` · pausa, salto limitado a 30 s e volta ao vivo a partir de 10 s. | Relógio de mídia. Mudança por input ou reabertura, sem interpolação própria identificada em normal ou R. Validar sincronismo do marcador e nova sessão. |
| T10 lembrete `VMxv6`, `RoCSE` | `guialembrete.c:55–57,87–98,137–163,219–236`, `guialembrete.h:18–20` · K9, 20 px, largura 680, 6 s, contador numérico. | Board de 182×58 para `(1272,31,600,237)` em 320/180 com relógio persistente e só fio. Back cancela, OK depende do foco e R corta. |
| T10 dígitos `JWJ5Q` | `guiav5_doca.inc:1287–1314,1321–1335`, `guiav5ui.c:3739–3744,4105–4107,4153–4158,4289` · T5 em 540×80 e fio linear de 2 s. | Dígito reinicia, OK confirma, Back apaga e fecha no último. Timer confere, conteúdo herda atraso de T5 e corte R. |
| T10 lateral `jOl99` | `guiav5ui.c:3584–3587,4049–4055,4097–4100`, `guiav5_doca.inc:313–318,343,854–856` · X280 por 28 px, dock anda 376 e sobe B500. | Back/direita invertem e restauram foco. R corta lateral. Verificar o encontro dos dois relógios nas poses de 280 e 500. |
| Linha e rótulo do Guia | `guiav5ui.c:2550–2571,2593–2607` · altura X240, largura X360, conteúdo L140 após 70, retirada em 60/70. | Recuperam dimensão corrente, reiniciam tempo de texto, R direto. Conferir consumo dessas rotinas na rota ativa antes de atribuir o movimento à dock nova. |
| OSD ao vivo, erro e estatísticas | `aovivoui.c:195–211`, `estatvivoui.c:51–55,288–295,1113–1143` · foco K25, entrada K11, saída K14, conteúdo K18, números K9, caixa W15. | Troca de alvo em curso, R corta as molas. Provar troca de canal e painel sobre o vídeo real. |

**Dois testes que distinguem as implementações.** Para T1 em TV, aplicar `x=720+192B`, `w=1152−192B`, `h=648−108B`. A borda direita fica em 1872 e o aspecto fica em 16:9. O código usa `y=216+24+54B`, enquanto a tira pede `168+54B`. Verificar centro e quatro bordas em todos os quadros. Para T5, Back a 80 ms dá `u=0,25`, logo o corpo ainda tem alfa zero. A inversa atual resolve apenas a forma e o fecho usa `clamp(t/0,5)`. Fotografar os dois lados do evento no mesmo instante para detectar aparecimento súbito de conteúdo.

### F05 · VOD, VM1 a VM16

Atlas `qvkex`, interação `dHvSJ`, motion `jKYPb`, `DESIGN.md:324–342` e `entrega-design-fluxo05-vod-r2-1012.md:38–46`. Distinguir as poses de VOD das de TV ao vivo mesmo que usem o mesmo desenho.

| Board | Código e comportamento | Diferença, R e interrupção |
|---|---|---|
| VM1 foco `KxNf8`, `kiGo9`, `YkOLX` | `guiav5ui.c:1252–1263` · K25, escala 1,08, sobe 8. | Redireciona, R direto. Verificar realce sob nome contra cartaz sem aro. |
| VM2 rolagem | `guiav5ui.c:1121–1129,1226–1240` · G, passos 396 e 220. | Mola e mudança de alvo presentes. R direto. Recorte de catálogo em y506 ante 451. |
| VM3 hero | `guiav5ui.c:1153,1198–1213,2293–2301` · troca imediata, metadados depois de mais de 350. | Nova seleção reinicia espera. Faltam espera visual 300, teto 1200 e cruzamento único de 200. Sem segunda animação em R. |
| VM4 lateral `iDjFj`, `N7WE0R`, `R9qxoe` | `guiav5ui.c:1164–1176,1862,2129–2146` · G, move conteúdo 352. | Back/direita repõem foco. Pedido expo280 e recorte até 1872. R corta. |
| VM5 Grade/VOD `AjXtl` | `guiav5ui.c:1851–1866,1902–1909,2232` · página S320/+18, fecha mini. | Reinicia entrada. Falta coordenar cena, dock e foco com alfa ≥0,5. R corta. |
| VM6 Opções `A698H`, `jI4gr` | `guiav5_doca.inc:264–309,885–912`, `guiav5ui.c:3589–3591,3704–3709,4094,4255` · I180/+24 na saída e E320 na volta, inversa por 18 bisseções, R L120. | Usar `DESIGN.md:324–332` no lugar da anotação antiga de alfa 1. Verificar foco 1105 só na volta e sem sobreposição ativa. Custo regional na seção 5. |
| VM7 Série `F7DcS`, `gEhQj`, `xSDLc` | `guiav5ui.c:693–694,1276–1296,1851–1866,2151–2155` · S320 e Back por navegação. | Pedido saída 120, entrada expo240 após 80, +24 e reversão, bloquear até alfa 0,5. R direto. |
| VM8 temporadas `zr0a4`, `sbApo`, `L1HqcW` | `guiav5ui.c:1996–2002,2274–2276` · índice 1…30 e carga separada. | Troca seca também em normal. Falta cruzamento de 160. Descartar resultado da temporada anterior. |
| VM9 episódios `gEhQj` | `guiav5ui.c:1292–1296` · quatro linhas fixas. | Falta G com redirecionamento sob repetição e destino imediato em R. |
| VM10 carga e erro `eVFHV`, `CcjhF`, `n7qvL3`, `kirNR` | `guiav5ui.c:1177–1195,1246,2005–2006,2274–2283` · pulso senoidal imediato mesmo em R. | Repetir tentativa. Exigir carência fria de 200, período 1200, conteúdo 160, R estático e descarte do resultado antigo. |
| VM11 Retomar `tJ3Bl`, `vPYjk`, `R2eFub` | `guiav5ui.c:1254–1265,2386–2393` · sem fileira e barra específicas localizadas. | Ao voltar atualizar progresso sem interpolar. Foco e repetição herdam VM1. Falta rota comprovada em ambos os modos. |
| VM12 vínculo `CBSfl`, `tE06T`, `R5DUV`, `zMOzB`, `IWbMr`, `DEMJa` | `guiav5ui.c:3370–3373,3495–3525,3882–3885` · QR local 224 direto, validade 48 h, Back fecha. | Pedido QR 264, fio 20 s, cancelar, cruzamento 160 e altura de 329 a 555/515 em expo240. R sem fio animado. A rota local não comprova vínculo remoto. |
| VM13 Fontes `q8nrlH`, `RLIVo`, `emibU` | `guiav5ui.c:2008`, `app.c:11142–11147,11206–11214`, `streams.c:6189–6191,7294,7439,8388–8430`, `plrilha.c:604–623` · K9 ou P no player, Back muda alvo e R120 só em parte. | Ação Gerenciar não comprova Fontes. **Conflito** entre PNG de 240 Bézier `(.22,1,.36,1)` e ficha `specs-fluxo05.md:140` de 320. Incluir saída 180, reversão e foco a partir de 120. |
| VM14 Pausa `sSEaT`, `fNfB1`, `GRQrG` | `pausao.c:36,165–188,233–246,550,581–587` · após 4 s, K25 e 24 px, comentários 6500 e fade 350. | Retomar cancela. Pedido 220/160, R120 e Trakt parado. Hoje R corta a mola. |
| VM15 Kids `d9VN1`, `rUESx`, `oHP3Y` | `guiav5ui.c:1084–1091,1176–1195`, `biblioteca.c:3298` · sem percurso dedicado identificado. | Painel 220, escala 180, cena L160, seleção estável 120. R escala imediata e detalhe 100 no board. Conciliar a exceção com a regra geral de 120. |
| VM16 cápsula `OJeZm`, `eg21Y` | `guiav5_doca.inc:43–45,183–200` · largura 179/334 direta, direita 1864, y35, h58. | Board direita 1872, y31, h64, largura 200, alfa 120, pulso 2400 e inversão pela largura corrente. **Conflito** entre R direto no PNG e alfa 120 em `specs-fluxo05.md:143`. |

### F06 · Biblioteca

Referências em `review-exports/fluxo06/` e `ux-parecer-fluxo06.md:127–142,265,396`. Aqui e no Hub, A significa Bézier `(.2,0,0,1)`.

| Board e ação | Código e trajetória encontrada | Comparação, R e interrupção |
|---|---|---|
| M1.1 modo `qLEhJ`, `qywW8` | `biblioteca.c:1272–1310,1388–1405` · A120 na saída, A220 após 60 na entrada. | R L120. Relógio reiniciado. Provar nova direção sem perder opacidade e posição atuais. |
| M1.2 cartaz/lista | `biblioteca.c:1273–1305,1420–1428,2898–2904,3039–3048,6703–6708` · A260, fades L120 e L160 após 80. | R120. OK reverte da caixa atual, Back conclui. Sem textura, perde o morph e mantém fade. Garantir textura a tempo e provar cache frio. |
| M1.3 Salvos | `salvospainel.c:2158,2200,3059,5854–5867` · M, muda alvo, R direto. | Board A280/I200, véu e blur L200 e R120. Provar a variante de Biblioteca separada da dock F04. |
| M1.4 esqueleto/lista | `ctxmenu.c:2978–3005,3048,3140–3144` · limiar 150, capa L160 e metadados 120. | Fecha pelo menu, R120. Ficha aceita 150 mas `DESIGN.md:413` especifica 200 na carga fria. Testar os dois limites. |
| `OCwnp` 1 lista para página | `biblioteca.c:1278,1392–1401,2128–2160` · genérica S160 e retorno por estado. | R120. Faltam B500 reversível e cruzamento 160 vinculado. |
| `OCwnp` 2 levantar, trocar, soltar | `biblioteca.c:2166–2179,2523,2620–2629,2906–2908` · ordem muda direto, Back solta, sair da edição tenta gravar. | **Efeito persistente**. Board A180/220 com mudança de alvo, Back desfaz em 180 e só OK grava. Usar lista sintética e conferir ordem antes e depois, inclusive em R. |
| `OCwnp` 3 teclado | `biblioteca.c:2188,2353,2540,2734`, `teclado.c:709,784,1388–1390` · K9 pelo estado aberto. | Redireciona e R corta. Pedido A220/I160 e R120. |
| `OCwnp` 4 apagar ou compartilhar | `biblioteca.c:2338–2346,2749,2787–2796,6274,6432` · troca direta, Back cancela. | Não localizados A200, véu 160, I140, reversão da escala ou R120. Simular a ação final sem publicação. |
| Agenda, aviso e menu contextual | `agendaui.c:1231–1248,1282`, `avisos.c:1171–1172` · K18 em menu e altura, G na rolagem, K9 no aviso/cartão. | R termina molas. Conferir foco, fechamento parcial e retorno da agenda ao acionador. |

### F07 · Perfil, Diário, Jornadas e Social

Fontes em `review-exports/fluxo07/` e `entrega-design-fluxo07-auditoria-0712.md:34–51,103,241–244,279–282,305–307`.

| Ação e tira | Implementação | Comparação, R e interrupção |
|---|---|---|
| Quatro portas `U6bQz` | `perfil.c:953–970`, `app.c:9745–9756`, `diarioui.c:2302–2303` · rotas individuais. Diário aproxima por `min(1,dt×9)` ou `dt×100` limitado em R. | Volta por estado. Falta B500, cruzamento de 120 a 280, retorno proporcional e R120 por porta. |
| T1 folhas `UjBNO` | `diarioui.c:94–96,585–604,1845,2306–2327` · E320 e `(1−u)³` em 180 desde valor atual, escala 0,94. | R L120. Board X320/I180 com inversão e escala 0,96. Conferir demais folhas individualmente. |
| T2 segmentos `UjBNO` | `conquistas.c:1002–1008,2134–2149`, `perfil.c:1810,1937`, `social.c:223–224` · direto ou K25. | Troca de alvo. Faltam X320, conteúdo de 60 a 220 e R120. |
| T3 emblema e jornada `UjBNO` | `conquistas.c:860–867,1791,2139–2140` · M e S para emblema, estado direto na jornada. | R direto. Falta B500 reversível e cruzamento 160. |
| T4 Guardar Diário `UjBNO` | `diarionuvem.c:925–948`, `ilha.c:2835,2855–2856`, `ilha_voo.h:24–28` · M e prazo de 15 s. | Reversível, R L120. Prazo confere, curva difere de X320/I180. |
| T5 pós-créditos `UjBNO` | `app.c:11432`, `conquistas.c:79–80,2118–2131,2155` · S220 em ambos os sentidos, 6 s, consome Back. | Pedido 320/180, R120 e Back livre. R direto. |
| T6 PIN `UjBNO` | `perfilsel.c:172–173,1505–1508,1786–1792`, `nv_tokens.h:110` · seno amortecido 400 a 50 rad/s e 12 px. | Dígito limpa erro e R remove tremor. F07 pede 18 e mensagem 120 enquanto F00 pede 12. Resolver a divergência sem alterar o token comum por suposição. |
| T7 Caçar pessoa `bzr8l` | `conquistas.c:1017`, `app.c:9546–9550`, `cacaui.c:324–327` · oculta e abre Busca, entrada local K9, foco K25. | Faltam X320, cruzamento de 60 a 220, retorno contínuo e R120. |
| T8 QR da TV `bzr8l` | `companionui.c:258–276,383–393,985–997` · rampa 320/180 com fecho pelo progresso. | R direto. Falta X320, QR aos 120 e fases reduzidas de 60/120. |
| T9 atualização de dados `bzr8l`, `MZgHD` | `perfil.c:413–422,816–828,2092–2103` · esqueleto a partir de 200 sem dados, giro L1200 inclusive R, troca direta. | Ficha pede giro 1000 parado em R, troca B240 e pulso 1600. Testar resposta antes da carência. |
| T10 Editorial/PgDn `bzr8l` | `diarioui.c:666–677,2006–2007,2103` · troca índices diretamente. | Não localizados B160 e página X320, retorno em curso nem R120 específico. |
| T11 Gerenciar `bzr8l` | `perfisedit.c:332–341,547–551` · G, reinicia ao trocar nível. | R L120. Ficha pede X320 e inversão. Confrontar também com F00/T11. |
| T-04 Trava S-05 `JQG5w` | `travaui.c:1119–1121,1659–1662,1735–1741` · K9 seguido de S, 40 px. | R direto. Falta Ilha X320 e retorno `180×fração temporal`, R120 fixo. Excluir referência obsoleta `q4zqrw` da seleção automática. |
| A-13 celebração `jxRZa` | `app.c:11432`, `conquistas.c:2061–2155` · aviso S220 e 6 s. | R direto. Faltam sequências Comum 4/5/6 s, Alto 5/6/7 s, Platina 7/8/9 s, fila, mudança de alvo e atenuação do áudio. |
| Perfil de amigo | `amigoperfil.c:483–507` · entrada K9, foco em cartões, hero, links, avaliações e salvar K25. | R direto, novo alvo durante navegação. Provar entrada pela porta da seção e retorno com a seleção intacta. |

### F08 · Ajustes

Usar contrato `X1pDJ`, visão geral `r9AUJb`, `review-exports/fluxo08/lote/motion-frames/` e `entrega-design-fluxo08-lote-rodada10.md:15,30,121–123`. Fixar versão das tiras. Não promover parecer antigo que misture limiar da forma com alfa do corpo.

| ID e ação | Código e curva | Referência, R e interrupção |
|---|---|---|
| M1 linha, botão, inspetor `j1836K`, `lomUD`, `SuO4w` | `ajustes_tri.inc:539–554,592–600` · K25 local, K9 entre donos. | Muda pelo valor atual. Board K25 também nos 804 px e rastro final de até 8 px. R corta, falta fade120. |
| M2 trilho, ícones e Back `f8EBE`, `Qivbb`, `Qt19B`, `A3D6Qy` | `ajustes_tri.inc:566–588`, `ajustes_tri_desenho.inc:1669–1709` · K9 de profundidade e utilitário 220. | Alvo reversível. Faltam E320, entrada 160, Back após saída L de `120×alfa` e R120. Provar foco sem tecla aceita sob alfa zero. |
| M3 cena e dados tardios `g1Lmm`, `MdCh4`, `M78omO` | `ajustes_tri.inc:602–605`, `ajustes_tri_desenho.inc:1425–1441` · K9 na troca da cena anterior. | R direto. Falta L110 iniciada em `max(110,chegada)` e descarte após 1200. Simular outra seleção enquanto aguarda. |
| M3 editor `adgMD` | `ajustes_ux_interacao.inc:212`, `ajustes_tri.inc:554`, `ajustes_tri_desenho.inc:1761` · K25 e S. | Pedido E320, corpo desde p=0,6 e R120. Confirmar Back e limiar para aceitar. |
| M4 PIN e teclado `DthAa`, `AgSUq` | `ajustes_ux_perfil.inc:60–61`, `teclado.c:1388–1390` · K9. | R direto. Falta Ilha E320, volta proporcional de 180 e R120. |
| M4 assistente `rJhLu`, `pXELW` | `ajustes.c:13416`, `srvsetup.c:694–700,1020` · 320/180, página C320 e indicador K9. | R direto. Falta morph de altura E320 e corpo 80+80, inclusive troca em andamento. |
| M4 aviso e Pergunta `TldOa`, `B9PhQ`, `l3wOBF` | `ajustes.c:13173`, `registro.c:745` · troca de estado, sem encadeamento verificado. | Fechar 180 antes de abrir nova Pergunta 320. R120 por fase. Confirmar ordem de foco e impedir dois fundos simultâneos. |
| M4 Guia, Sense e interrupção `QBNmN`, `UKuSg`, `ppge4`, `uDzBB` | `ajustes_ux_guia.inc:160–176`, `senseui.c:1705–1712` · Guia direto e Sense K16 com R120. | Falta comprovar E320 comum, Back em `180×g`, bloqueio de reabertura e retorno ao acionador correto. |

### F09 · Modais e estados

Fontes em `fluxo09/lote-fluxo09.md:936–937,1042–1054`, `review-exports/fluxo09/lote/movimento-e4/` e `movimento-e4-lote2/`. Usar os mapas para localizar os quadros e o contrato para definir o tempo.

| Board e ação | Código e comportamento | Diferença, R e interrupção |
|---|---|---|
| P5 Pergunta/Folha, MT Tela `SbWfS`, `CW3n2`, `vSDRh`, `kSrGO` | `modal21.c:199–201,221–285,301–401` · X320 ou B500, I180 proporcional ao progresso visual, R L120 parcial na volta. | Recusa reabrir ao fechar. Verificar quais instâncias são modais curtos de 140. Tela revela conteúdo nos 40% finais de p, sem cruzamento explícito de 160. |
| P6 remover `M5MUF`, `owE2m`, `pjevI`, `c4Bs2X`, `QUAFO` | `modal21.h:16`, `modal21.c:88–101`, `ctxmenu.c:1830–1876` · fio L3000, R cheio. | Segundo OK confirma, mudança de foco e prazo desarmam. Provar liberação física e cancelar sem executar a remoção real. |
| T1/T2 votação `YEJ43`, `ZILT2` | `salaui.c:181–199,282–322` · S260/160, resultado por estado. | R direto. Falta demonstrar cruzamento de 160 para unanimidade e sem acordo. |
| T3a/b atualização e U2 `j4GBK8`, `NRj1g`, `iuRsY` | `atualizacao.c:1466–1473,1660–1661,1768` · L160 de 0,35 a 1 no novo conteúdo. | Usar a prova F03-U acima uma vez para os dois índices. |
| T4 relatório `Ut4H4` | `farolenvioui.c:165–185,545–551` · estado direto, R sem pulso. | Provar o cruzamento de 160 e reação a retorno durante envio simulado. |
| T5a/b voz `QtLTA`, `XNipL` | `farolvozui.c:377,456,774–848` · mudança direta e cancelamento da busca. | Não localizado cruzamento de 160 nem R120 dedicado. Descartar voz da geração cancelada. |
| A6 E01/E03/E03a/E06 `ufBmn`, `r8eB0`, `ii9g3`, `MZIcX` | `farolvozui.c:50,710–712,775,795,815,848`, `modal21.c:596–601` · cosseno 1400 da voz ante 2000 do auxiliar comum. | R estático. Auxiliar não localizado nessa rota. Conferir pulso, QR e parada ao resolver. |
| T6 Sense `IAmaK` | `senseui.c:1705–1712,1757–1761` · painel K16, pontos 220/320, R120. | Separar entrada do painel da troca de 160 entre teste e diagnóstico, ainda sem prova. |
| T7a/b novidades e dicas `S6h2Ds`, `ZSTqe` | `novidades20.c:1033–1042,2304–2308`, `dicascontrole.c:188–197,681–685` · L160, anterior sai na segunda metade, reutiliza progresso. | R direto. Falta R120, verificar retorno rápido de capítulo. |

### Hub AIOStreams · MV-01 a MV-10

Boards `yJ3Nw` e `V3SVB`, `review-exports/hub-aiostreams/r2/`, `hub-aiostreams/specs.md` e `DESIGN.md:373–376`. Registrar separadamente a caixa do Hub, a transição interna de seção e os movimentos locais. O prazo global de abertura não é o tempo de um interruptor.

| Ação | Código e trajetória encontrada | Board, R e interrupção |
|---|---|---|
| MV-01 foco | `aiostreamsui.c:136–137,318–330,2129` · A160 e repetição 125, scroll G. | R direto. Retém progresso, mas troca a expressão ao inverter. Testar continuidade em 50% e o caso `dt≤0` que aplica passo inteiro. |
| MV-02 seção | `aiostreamsui.c:138–140,301–317,2760–2766,4848` · sai em 90 e entra E220, S adicional no grupo, intervalo 24 por linha. | R60+60. Pedido saída linear e cruzamento simultâneo R120. Verificar se terceira seção pode substituir a segunda sem vazio. |
| MV-03 interruptor | `aiostreamsui.c:1454,1912,3938–3942` · muda estado. | Sem sequência específica localizada para A180, contagem 120 e erro 240. Provar segundo OK, resposta fora de ordem e R120. |
| MV-04 Marketplace | `aiostreamsui.c:4184` · conteúdo presente, controlador dedicado não localizado. | Integrar E240, lista 90+220 e busca 150. Provar Back e substituição da consulta em R. |
| MV-05 Pergunta | `aiostreamsui.c:223–236,292–294,4693–4703,4867,4970–4974` · E320 e a mesma curva em marcha inversa 140. Caixa 840×396 com dy24. | **Definição de abertura e chamada sob `NV_SHOT_HOOKS`**. A pose de captura força progresso 1. Provar acionamento de produção, origem, saída I140 e R120. Hoje R corta. |
| MV-06 Saúde | `aiostreamsui.c:2397,4321` · resultado direto. | Faltam giro 900, ponto 200 e trilho 240 identificáveis. Provar cancelamento e espera estática em R. |
| MV-07 pareamento | `aiostreamsui.c:4597–4626` · troca por estado. | QR140, confirmação 320, intervalo 80 e R120 sem percurso localizado. Simular expiração, troca de QR e Back. |
| MV-08 toast | `aiostreamsui.c:128–135,207–212,4664–4682,4827` · posição E240 de +24 para 0, alfa L, saída 180, base 1032. Prazo 4000 ou 8000 com ação. | R120. Substitui mensagem sem cruzamento ou chamada com ação localizada. Ficha 240 diverge do geral 320. Verificar o sentido pelo y inicial e final. |
| MV-09 esqueleto | `aiostreamsui.c:214–215,3595–3600` · janela até 300 enquanto pendente. | Falta garantir mínimo de 300 uma vez exibido e cruzamento 200/R120. Combinar com carência fria de 200. Testar resposta antes, durante e depois. |
| MV-10 assistente | `aiostreamsui.c:2917–2985,301–317` · transição geral de página. | Não localizado deslocamento horizontal E220 reversível próprio. Provar avanço, Back no meio e R sem deslocamento. |

### F10 · Assistir Juntos

Board `AqEoK`, `review-exports/fluxo10/motion/` e `fluxo10/motion-contratos-fluxo10.md:9–24,30–54,61–77`. Para esta família a ficha **Ilha** define E320 e volta `g₀·(1−u³)` em `180×g₀` a partir da forma visível, R120. Nas folhas M1 e na Pergunta M2, observar entrega de foco em q7 e em q4 reduzido. Os relógios de rede e os de apresentação devem ser testados separadamente.

| Ação e tira | Código e trajetória | Referência, R e interrupção |
|---|---|---|
| M1a Ajustes e Convidar `ec0da` | `juntosui.c:49,1489–1492,2415–2420,2526–2533` · lateral de 688 em S260. | Back inverte a rampa. Pedido Ilha até a folha de 640. R direto. |
| M1b painel CH+ `B21Qj` | `juntosui.c:1094,1454,3417`, `tela21.h:64,125`, `salvospainel.c:6271` · lateral L320/180. | Fecha da posição atual. Falta origem na Ilha do player de 173×64 até folha de 760×842. R direto. |
| M1c queda `fwYc4` | `juntosui.c:1018,1094,1270,2913` · mesmo painel lateral e Back para fechar. | Origem no aviso de 505×64, destino 760×879. Não localizado disparo completo pelo aviso. R direto. |
| M1d aviso Fontes `hljPf` | `juntosui.c:1005,2913`, `streams.c:6189,7439,8406` · oculta aviso, lateral K9 de 808. | Muda alvo, R direto. Pedido Ilha desde aviso 512×64 até folha 760×1001. |
| M2 Sair e pedido `Ue4ch`, sair e entrar `wsyLj` | `juntosui.c:1340,1357,1494,2485–2490,3311–3319,3364–3374` · segunda rota S220 com escala de 0,96 a 1 em 840×284, outras pela Ilha. | Back devolve camada ou recusa pedido. Board pede Ilha ao centro inclusive no encadeamento, R direto na segunda rota. |
| M3 chegada e saída `jUFIF` | `juntosui.c:94,1472–1479,2833–2834` · calcula L860, desenha o lugar com alfa 1. | Troca de ID zera. Faltam chegada C600 de −20, luz S700 após 160 e reversão ao sair. Provar foco no vizinho ou Convidar. R direto. |
| M4 prontidão `mdoqD` | `juntosui.c:1486,2848–2890` · calcula `prontinhaAnim` sem aplicar ao texto. | Troca direta em ambos os modos. Ficha S110+110, ±12, sem sobreposição. Repetir durante a segunda metade. |
| M5 contagem `q3uQE`, `HHPqE`, `vbvl2` | `juntosui.c:1538–1539,3211–3246,3411` · K25 e S, escala 0,94 a 1, reinicia por dígito. | Pedido E320, discos C320, véu Vidro 30 a 60%, dígito após 100 em escala 1,08, troca 110+110, saída 160 até 0,92, queda/cancelar 180. Back abre Pergunta sem parar o servidor. R direto, falta véu 120. |
| M6 cinema `NEykV` | `juntosui.c:1216,1412–1421,2771` · K4,5 com S aplicado ao entrar no cinema, OK/Back fecha camada em S180. | K4,5 contratada na saída. Resíduo de 1% em `ln(100)/4,5≈1,023 s`. Provar fila de uma tecla até q34. R direto. |
| M7 chat `PYKdL` | `juntosui.c:470–477,521–526,3190–3200` · alfa S220, vida 2500/3500/4000. | Quarta substitui a de menor prazo. Faltam x+24, pilha de 52 em K25 e alinhamento à régua. R corta. |
| M8 OK longo `mxySf`, `tH1vA` | `juntosui.c:42,1071–1096,1394,3356,3400`, `plrilha.c:614` · barra L500, régua P. | Soltar cedo gera toque, longo descarta soltura, Back fecha. Faltam anel no avatar, recuo 120 e Ilha sem véu. Barra funcional continua em R. |
| M9 aviso `V3NVss` | `juntosui.c:400–411,1500,1963,2918` · lobby S260, player usa F11/M12a. | Substitui tipo no lobby, R direto. Largura deverá partir de 173, manter hora fixa e trocar conteúdo da pose atual. |
| M10 espera `IeKeu`, `j4OSk` | `juntosui.c:2269–2271,2887` · giro L1100, arcos de 0,62/0,72 volta. | Ao resolver troca direto. Pedido arco 0,25 fechando do ângulo atual em S220. R estático no C. A ficha pede pulso 1100 e fade 120. Distinguir espera funcional do esqueleto sem pulso. |
| M10b congelado `efTew` | `juntosui.c:1424,2270,2864–2867,2887` · congela contador e fixa giro zero. | Retoma por relógio absoluto. Ficha exige guardar a fase da queda e foco em Tentar de novo. R estático. |
| M11 contadores `aYrHr` | `juntosui.c:2863–2870,2890` · teto a cada segundo, texto concatenado. | Corte correto em ambos os modos. Provar caixa tabular de largura invariável e congelamento em T28b. |
| M12 lugares `BzIhe` | `juntosui.c:1466,2194,2209–2214` · K25 até escala 1,05. | Muda alvo. Conferir subida 8 e transição de cor. R salta à escala final, ficha pede cor em 120 sem escala ou subida. |
| M13 arte `QteDv` | `juntosui.c:1458,2134` · `1+0,04(1−exp(−s/9))`. | Curva compatível, R sem zoom. Religar a arte deve reiniciar em escala 1, mas o tempo usado é do lobby. |
| M14 interruptor `JBIeV` | `juntosui.c:52,1177,1495–1496,2128` · S320. | Segundo OK inverte. Normal nominalmente compatível. R direto em vez de cruzar por 120. |
| M15 descarte `TpcvZ` | `juntosui.c:48–51,1509–1513,1963–1972,3413` · S260, prazo 4000 e largura por texto. | T39 pede Ilha de `(1743,32,113,60)` até `(1472,31,400,64)` e volta ao expirar. R direto. Não usar a cápsula G-01 como origem. |

### F11 · Player VOD

Contrato P7 `c7uZC`, coleção `y5mC5`, `fluxo11/specs-fluxo11.md:11,99`, exportações `fluxo11/pilotos-r2/`, `motion/`, `pausa-tv/` e `f10-telas/RELATO.md:61–81,229`. Conferir as janelas de entrada e retorno de Ilha da ficha aplicável. O controlador `plrilha.c:101–104,614–625` usa P em largura e altura, K9/12 no alfa, K10/26 no corpo. R põe forma e corpo no destino, com fade externo de 120. Redirecionar o alvo preserva a mola.

`player.c:518–569` contém outra variante de expo. Para busca e capítulos a ida usa `En(u)=(1−2^(−10u))/(1−2^(−10))`. Ao inverter, usa logaritmo para recuperar o tempo de ida e raiz quadrada para recuperar o da saída. A saída completa segue `(1−u)²`. No fade R se `dt≤0` o passo vira 1. Não fabricar q0 chamando o atualizador com zero.

| Ação e board | Código e trajetória | Comparação, R e interrupção |
|---|---|---|
| M1 OSD `VzQPz` | `player.c:267,8034,8105–8109,11277` · K25, 46 px, expira em 4000. | R120 sem deslocamento. Back em `:6862`, alvo redirecionável. Testar abertura com vídeo em movimento. |
| M2 só barra `pL5PD` | `player.c:7050–7066,8124–8127,11282` · K25 inclusive promoção. | Pedido Ilha na abertura/saída e K25 na promoção. Back cancela busca ou esconde. R120 ainda pode mover posição via `cheio`. |
| M3 busca `O5cwHJ` | `player.c:540–569,7823,8128–8130,8350`, `salto.h:87–90` · En220/saída quadrática 180, W18, tempos de salto 420/1000. | R120. Back cancela em `:6858`. Provar nova direção no meio e comparar a saída com o ease-in da tira. |
| M4 capítulos `x5mao` | `player.c:8411–8436,11237` · En320/saída quadrática 180, G horizontal, retenção K14. | R120. Back/baixo recolhem, OK busca em `:6855,7088`. Horizontal prevista K25. |
| M5 pausa `V1RfyX` | `pausao.c:36,115–125,186,580–587`, `ambiente.c:10–17` · após 4000 K25, comentários 6500 com L350, ambiente S3000 após 10 s. | Dispensa inverte, fechar zera. R corta mola mas relógios de rotação seguem. Provar Ilha, R120 e pausa da rotação, junto de VM14. |
| M6 folhas `WRUFs` | `faixas.c:1790–1800,2845`, `legendasui.c:551`, `plrilha.c:614–623` · K9 e P, alvo da camada atual. | R do controlador. Verificar altura expo320 e bloqueio de entrada. Testar áudio, legenda e subfolha de aparência. |
| M6b Sense `tBzUc` | `pausao.c:697–720`, `player.c:5267,10157–10164` · ação «O que eu perdi?» de largura 820 via Ilha do player. | Não localizado palco 1480 desde pausa/erro. Provar retorno ao acionador e R sem deslocamento. |
| M7 Pular `HzYkb` | `intro.c:1173–1178`, `player.c:9083–9105` · janela de 10 s, exibição direta seguindo OSD. | Back em `:6867` oculta. Falta transição própria de Ilha. Garantir posição fixa em R mesmo com alfa do OSD variável. |
| M8 A seguir/P5c `x4UYYW` | `posplay.c:416–429,449,584,605–620`, `reacao.c:499–506` · K9 com contador configurável, avaliação K9 e prazo 8 s. | Back/baixo dispensam, R corta. Verificar Ilha, congelamento do contador durante avaliação e limiar de OK. |
| M9 relacionados `BImrq` | `posplay.c:148,449`, `player.c:2947–2948,7512–7523` · K9 e recuo de vídeo em 12 passos de 38. | R corta a mola, passos persistem. Retorno por alvo. Ficha pede apenas sobreposição sem recuo de vídeo. |
| M10 cinema e DV `nXqhF` | `abrecine.c:11–19,35`, `player.c:9695`, `plrguia.c:30` · K3/K6, espera até 4000, demora após 8000 com L600, guia escalonado em 180+i×100 com quadrática 300 e prazo 6 s. | Cima/baixo detalha, Back sai. Ficha pede demora em 120. R corta parte do percurso, provar cascata e desaparecimento por primeiro frame de vídeo. |
| M10a Play `KoFLe` | `player.c:9588–9592,9646–9664` · E900 se origem válida e recente, L400 se ausente. | Back em `:6875` marca saída. Falta demonstrar reversão em 180 e R120. R atual direto. |
| M11a Pergunta `swUbR` | `player.c:2407,7706,10126–10134`, `dormiuilha.c:84`, `ilha.c:2855` · erro via Ilha do player, sono M, retomada automática. | R parcial. Back sai do erro ou encaminha para Fontes no Android. Não localizado o diálogo de Retomar desta tira. |
| M11b rebuffer `Ofs4k` | `player.c:10100–10103`, `plrui.c:411` · após 600, 12 passos de 83. | R parado, Back sai, resolução remove. Faltam fade 120/180, mínimo 400 e entrega sem duplicação ao erro. |
| M12a toast `rw380` | `plrilha.c:552–577` · X320/I180, conteúdo nos primeiros e últimos 40%. | Largura atual é a origem ao trocar. R120 com largura direta. Verificar diferença para E e sobreposição dos dois textos. |
| M12b minimizar `rw380` | `ilha_voo.h:31–42,76–80`, `ilha.c:2516,2723–2728`, `player.c:4845` · W11 em 560, pulso 320. | Modal ou cobertura pode cancelar direto. R sem voo. Volta direta, falta expo320 e prova R120. |

#### F10/F11 · 14 movimentos compartilhados de Fontes e Opções

Os IDs abaixo são da série Sólido normal. Repetir cada um em Vidro, Sólido, normal e reduzido, total de 56 tiras. Identificar a rota de origem no registro mesmo quando a função é comum.

| IDs e ações | Código encontrado | Diferença e teste |
|---|---|---|
| Abrir `Jtcb1`, fechar `iflIx`, interromper `M20lZZ` | `streams.c:7439,8388–8399,8430` · Ilha do player ou lateral K9 conforme rota, R parcialmente direto. | Mudar alvo e aplicar Back aos 160. Provar percurso de Ilha e retorno proporcional da pose. |
| Foco `bPs2Y`, rolagem `IIBW6` | `streams.c:7543–7544,7562,9138` · K9 e G, R direto, mudança de alvo. | Foco previsto K25. Verificar G e repetição, incluindo o fim da lista. |
| Aba `qANJb` | `streams.c:8466–8469,8740,8809,8862` · C200 e 28 px, reinicia. Entrada de linhas C160 em intervalos de 22. | R direto. Relato pede 120 e parecer R2 indica salto. Conciliar pela versão vigente. |
| Detalhe `hEQ3U`, retorno `DQUyr`, OK longo `SKoFq`, arquivos `hlgjy` | `streams.c:7442–7448,7497–7501`, `ctxlista.c:29,49` · K9, volta por alvo, OK L700 cancelado por outra tecla. | Pedido de subfolha C200/28 px e R120. Medir a retenção de 700 separada do OK de 500 do lobby. |
| Opções `e5M7Bz`, volta `S8kRQ` | `player.c:10845,10967`, `modal21.c:199–200,238–285` · X320/I180 proporcional, R120. | Back da pose atual. Conferir X com a tira e ausência de salto sob pressão de quadro. |
| Mais controles `b3x33z`, volta `aTLYX` | `player.c:10915,11007–11014`, `central.c:389` · ida direta para Ilha do player, volta C200/28, R120 na volta. | Falta simetria na ida. Interromper a saída e testar restauração do foco de Opções. |

### F12 · Eventos vinculados à TV

Pilotos `epvBG`, lote `KYbTX`, `fluxo12/impeccable-pilotos-rodada3.md:49–56`, `fluxo12/LOTES.md:18–32`, `DESIGN.md:380–383` e `pilotos-prints/rodada3/`. A aprovação posterior de M3, M4, M5 e M7 substitui o rótulo antigo de proposta. As páginas web vinculadas são emitidas por `celular.c`, `salapagina.h` e, abaixo, `W` designa `servidor/juntos/src/companion.js` relativo à raiz Git. `W:915` força durações CSS de 0,01 ms em R onde a regra se aplica. Essa regra não gera os fades dos boards.

| Board | Código encontrado no vínculo | Contrato da tira e estímulo para TV |
|---|---|---|
| M1 Ilha `tTePR` | `W:912–915,2638–2640` · troca de DOM, pulso 1600, sem inversão localizada. | Bézier 320/180, R120 e cancelamento da pose. Conferir conexão e desconexão também na Ilha da TV. |
| M2 conclusão `UtObD` | `celular.c:525–543` · envio troca página, sem inversa ou R próprio. | B500 com fade 160 iniciado aos 150. Reverter sem recarga, R120. Entregar conclusão à TV só uma vez. |
| **M3 envio `mw5pR`** | `celular.c:483,525–533` · escala 0,98 em pressão, sem sequência dedicada de envio. | 90/150, giro 900, mínimo 250, soltar fora retorna em 120, R100 e pulso 1200. Simular desistência, confirmação e resposta duplicada. |
| **M4 voto `V4t2Gd`** | `salapagina.h:42,55–56` · rotação `dx/18` graus e voto acima de 70 px, soltar zera transformação. | 112 px ou 650 px/s, saída 260, próximo/mola 280, luz 400 e progresso 220. Retomar arraste, R140. Provar que a TV recebe o voto correto uma vez ou nenhum no cancelamento. |
| **M5 código `yqhXm`** | `W:2156–2169` · campo único e erro textual. | Dígito/foco 110, tremor 320, limpar 600, nova digitação cancela. R120 sem tremor. Usar seis dígitos sintéticos do S17 e conferir expiração e novo vínculo na TV. |
| M6 notificação `SsymI` | `W:751–764` · foca ou abre janela. | Colapso 180 simultâneo a M2, R120. Back preserva a sessão. Conferir estado remoto sem reabrir a sala. |
| **M7 filtro `Uuah9`** | `celular.c:689–694` · `oninput` substitui texto e contador diretamente. | Chip 140, saída 120, refluxo 200, contador 150. Novo chip cancela, R80. Conferir que o filtro não dispara novo envio na TV. |
| M8 halo `W9H1D` | `W:2134–2138` · troca classe/ponto, sem ciclo dedicado identificado. | Seno 3200, reconexão 1400, cor 240, queda interrompe, R cor 120. Gerar perda e retorno de estado no mesmo roteiro da TV. |

Guardar as tiras do contrato vinculado com o evento correspondente. O teste da TV injeta eventos sintéticos no limite do protocolo e traça `companionui.c:258–276,383–393,985–997`, além da sala, da votação e dos avisos afetados. Marcar separadamente a falta de prova do lado web. Um evento recebido na TV não confirma a animação do emissor. Os tempos R específicos desse emissor não substituem os 120 ms da TV.

### Controladores auxiliares e caminhos condicionais

Estas rotas explicam diferenças que uma busca só pelos IDs dos boards não encontra. Não atribuir um controlador ao board principal por proximidade de nome. Cruzar cada chamador com a rota real no binário TV, inclusive a primeira visita e a volta após dispensar uma introdução. Onde não há tira própria identificada, a classe da seção 1 fornece o contrato, não os valores legados abaixo.

| Operação | Caminho atual e reversão | Prova dirigida |
|---|---|---|
| Pressionar, soltar, entrar em trailer, comentar | `pressdip.h:11–17` K70 até 0,918 e volta a 1; `trailercinema.h:44` K8; `epcoment.c:83` K9 por passos de 280. | Mudar alvo com tecla presa e repetida. R corta a interpolação; conferir se a escala de pressão também deve ser suprimida, não apenas aplicada imediatamente. |
| Avisos, consentimento e Salvos | `agendaviso.c:38–39,127–139` S230/150, `farolconsentui.c:20–21,158–164,255` S320/180, `salvosintro.c:56–57,143–149,234` S260/150. | A rampa muda de sentido no valor corrente. R direto. Medir a diferença para origem da Ilha, expo e R120 quando forem folhas. |
| Introduções de PiP e recomendações, telemetria | `pipintro.c:46–47,99–100,197,219`, `recintro.c:67–69,134–137,393`, `telemetria.c:19–20,65–67,124` S280/160; recomendações também tem rampa de página 170. | R corta. Back entre páginas não pode deixar a entrada do cartão disparar novamente. Não confundir a duração de lateral com prova da curva. |
| Farol e comparação | `faroldetalhe.h:20`, `faroldetalhe.c:1095–1097,1612` alfa L220, selo K18; `farolcompara.c:798–801` K25 e `farolescolhaui.c:890` nível K18. | Testar mudança de resultado com foco em trânsito, R direto e restauração da seleção após Back. Não usar essas chamadas como prova de F-M1. |
| Resolução de fonte e estado do vídeo | `resolver.c:65–75,1401,1433,1818` S320/180, luz 190 por etapa, respiração 1600, sonda até 5000; `playinfo.c:146` alfa K11/14; `musicaui.c:163` W18. | Inverter antes e depois da entrega de mídia. R deve preservar prazo de sonda sem pulso geométrico e sem aguardar uma mola que já terminou. |
| Diagnóstico DV e repetição | `dvtelaui.c:269–274` vão W6,5, luz W8, áudio K9 e etapas W14; `rewatchui.c:149–152` K9, M e K25. | R corta nas primitivas. Mudar a fonte ou cancelar a pergunta durante a entrada. Provar quem recebe OK, não só o retângulo da janela. |
| Guia anterior, distinto de V5 | `guia.c:5317,5354–5363,5381,5393,5427–5439,5472–5481,7417–7420,7730` entrada K9, topo K25, hero K16, listas W8, categoria K12 com G, horizontal K14, anel K20, busca K12. | Os alvos mudam sem duração fixa. R corta nas primitivas. Registrar o ramo realmente chamado; não usar seu progresso para comprovar T4, T5 ou VM6 de V5. |
| Guia de complementos e fontes | `addonguia.c:52–68,535,735,751`, `tela21.h:64–65,125–127`: S320/180, página S90 por sentido e substituição ao chegar a zero, foco K25, lista G. `addonsui.c:323` K25; `guiasetup.inc:37`, `tela21.h:60` interruptor **W25**, não K25. | R corta. Confirmar retorno no apagamento da página, troca de lista e fonte atualizada sem perder seleção. |
| Pessoas, amigos e título | `pessoas.c:854–861,937,1010` M com alfa S, K25, G. `amigosfil.c:351–367`, `amigosfil_estilos.inc:1188–1192`, `amigostitulo_ui.c:232` K25 em rostos/cartões e G nas rolagens. | R direto. Inverter no meio do deslocamento vertical; identificar qual versão do cartão está montada, sem duplicar a medição. |
| Recomendar e enviar | `recomenda.c:159–160,4449,4726` S280/160; `recenviar.c:636–641,720–727,1066,1083` K9 com S no alfa, foco K25, dimensões K15, troca K12,5 e rolagem K17,5. | R corta. Mudar o destinatário e cancelar com o texto em trânsito. Provar que medida e posição do foco usam a mesma versão da lista. |
| Farol, botão de vínculo e peças de TV | `farolachaui.c:1429–1437,1469–1477` K25; `farolgostoui.c:452,563–565` S320/180 via `t21_entrada`; `celbotao.c:101–106,130,393` K25 e K9 com S. `partescartao.c:71` K25; `pecatv.c:196,373` K9 com S. | R corta as primitivas. Provar foco entre botões e cartão, abertura por vínculo e retorno ao controle anterior sem executar OK novamente. |
| Ajustes, tour e lista anterior | `ajustes_ux_tour.inc:119,140–142` K14, W14 e K18; `ajustes_ux_v2.inc:287,313,319–320` alturas W20 e rolagem W16. `ajustes_ux_ilha.inc:464,493,503,2453,2462` aplica S à página/categoria. | Redirecionar durante mudança de altura. R precisa fixar também o recorte. Separar a camada ativa das variantes que já não têm acionador. |
| Prévia interna de Ajustes | `ajcena.inc:56–68` onda cossenoidal, fase periódica e passos; `ajustes_ux_cenas.inc:13–19,316,350,485`, `ajustes_ux_cenas_reproducao.inc:87,494,504,577` janelas S em ciclos de 4,5, 3,6 e 5 s. | Em R a fase/onda fica em 1 e o passo no último índice. Provar a emenda e a troca da opção antes de completar o ciclo. Caixa de projeto de 640×360 equivale a 0,11111 T à escala 1; medir tamanho efetivo. |
| DV e entrada anterior | `dvtela.c:185–188` alfa K14,4/6,75 e dica K9. `comecar_legado.inc:292` largura C320 sem atraso. | R corta os dois mecanismos. Identificar qual ramo é alcançável antes de associar a uma cena de F00 ou F11. |

**Novidades por geração, sem substituir a rota T7a/b de F09.** O histórico no repositório também usa as primitivas. Inventariar as versões não implica ativá-las. A rampa comum retoma do valor atual e corta em R; a prévia ilustrada tem outro relógio, portanto exige observação própria se a versão estiver acessível.

- S280/160 em `novidades.c:47–48,84,146`, `novidades11.c:113–115,189–192,801`, `novidades12.c:49–51,120–123,350`. As duas últimas têm rampa adicional de página de 170.
- S280/160 em `novidades13.c:41–42,80,159`, `novidades131.c:40–41,77,144`, `novidades1312.c:37–38,117,368`, `novidades132.c:33–34,70,108`, `novidades133.c:32–33,69,107`, `novidades134.c:31–32,68,106`, `novidades139.c:31–32,68,142`, `novidades142.c:49–50,131,332`, `novidades148.c:61–62,263,557`. Exceção S260/150 em `novidades151.c:36–37,142,465`.
- S280/160 em `novidades160.c:68–69,959,1063`, `novidades170.c:71–72,1319,1421`, `novidades172.c:55–56,471,557`, `novidades174.c:34–35,371,457` e `novidades180.c:54–55,650,791` (última com deslocamento de 34 px).
- S320/180 e rampa de 420 por página em `novidades201.c:60–62,206–210,692`, `novidades202.c:49–51,185–189,547` e `novidades_cartao.c:59–61,464–471,890`. Em R fixam entrada e página. Em `novidades_cartao.c:501–511,613–617` as legendas trocam na fração 0,45 e as linhas sobem 12 px. O comentário de 45 ms não descreve um atraso constante: o código subtrai `0,04k` do progresso S. Ver também pesos das prévias em `novidades/203.inc:98,115` e `novidades/205.inc:23,193,223`.

Por fim, `botoes.c:85–86,144–150,197–198` mistura cores pelo foco recebido; `continuar.c:259`, `dethero.c:301,574` e `svdesenho.c:15,222` limitam valores fornecidos. Não são relógios independentes. Este índice e as tabelas localizam os arquivos da busca lexical; ela não encontra sozinha os temporizadores manuais, nem demonstra alcançabilidade. A prova de cobertura vem do roteiro real cruzado com os boards.

## 4. Como mover a imagem sem refazê-la a cada quadro

### Escolher a unidade certa de composição

Uma textura já pronta permite mudar posição, escala, pivô, recorte e alfa sem redesenhar seu conteúdo [1]. No GLES desta TV não há camada automática: `gfx.c:2859,3052–3068,3227` ainda submete cada retângulo. Uma sequência de chamadas sob `gfx_transformar` pode poupar cálculo de layout, mas continua desenhando todas as primitivas. Aplicar três estratégias conforme a dependência real:

1. **Textura existente.** Foto, cartaz ou ícone já residente: mudar vértices, UV e opacidade. Não criar outro FBO para deslocar um único quad. Fazer o recorte no destino, conservar `cover`, centro óptico, raio em px e a resolução necessária na maior escala. Texto que só se desloca usa as mesmas métricas e glifos; não pedir outra fonte por quadro.
2. **Subárvore estável.** Preparar título, ornamentos e conteúdo invariável em alvo recortado ao menor retângulo que inclua sombra e antialiasing. Usar `gfx.c:5475–5509,5524` como referência de ciclo de vida, sem disputar o snapshot da troca de página. Compor por textura até repouso ou cancelamento, depois liberar ou devolver ao pool limitado. Não escalar uma captura com letras se o board pede texto nítido com largura recomposta. Separar texto e forma ou cruzar os dois layouts prontos.
3. **Forma e carga vivas.** No morph, interpolar a caixa da superfície, raio, clip e UV. Renderizar a borda e a tinta no tamanho corrente. Compor conteúdo antigo e novo em camadas independentes durante a janela definida. Vídeo, relógio, progresso, foco, brilho animado e conteúdo remoto que muda ficam fora da textura congelada. No Vidro, reutilizar o fundo limpo somente se continuar correto para toda a região filtrada. Movimento da janela sobre fundo estático permite reamostrar a região já preparada; movimento do fundo exige invalidar a parcela afetada.

A chave da camada inclui geração de contexto, escala e resolução, material e degrau, versão dos tokens, tema e acento, idioma, fontes e shaping, restrições de layout, estado, arte e revisão de dados. A do vidro inclui a geração de tudo **abaixo** da janela e o alcance do filtro. Marcar suja a união das caixas antiga e nova com margens de sombra, escala e filtro. Sem histórico confiável do backbuffer, recompor o quadro inteiro com essas camadas; não reaproveitar pixels indefinidos. Na perda de contexto, reconstruir do estado lógico e abandonar referências GL velhas. Se o pool lotar, voltar ao desenho direto e medir, jamais omitir o efeito.

**Armadilha de alfa.** Dois filhos opacos sobrepostos, cada um modulado a 0,5 sobre transparência, produzem alfa 0,75 na interseção. O grupo pronto modulado uma vez produz 0,5. Portanto, não achatar automaticamente `gfx_opacidade_grupo`. Comparar a função de mistura, pré-multiplicação, espaço de cor, ordem e cobertura do destino. Um `mix` das duas texturas opacas em um passe só vale se equivaler à composição desejada. Não ler o mesmo anexo que está recebendo desenho. Agrupar por alvo sem reordenar transparências e contabilizar trocas de FBO e cópias, especialmente em GPU por blocos.

### A primeira tecla não deve pagar pela preparação

| Possível atraso | O que preparar | Como identificar o efeito sem mascará-lo |
|---|---|---|
| Shader, ruído e primeiro FBO | Preparar variantes realmente usadas pelo próximo estado, inclusive `progM6` em `gfx.c:5753–5761`. Inicializar tamanho, anexos e programa com um desenho representativo fora da janela crítica; medir também o custo transferido à inicialização. | Marcar criação, compilação, link, primeiro bind, primeiro draw e primeiro uso visível. Comparar primeira entrada após iniciar o app e reentrada sem limpar caches. |
| Foto, miniatura e mipmaps | Decodificar fora do caminho de render, priorizar o alvo mais recente, subir na thread do contexto com orçamento por quadro e publicar só a cadeia válida. Não modificar em uso a textura ainda lida pela GPU. `tex_cache.c:2781–2802,2842–2851,4774–4781,4828–4852,4925–4946`. O envio pode deixar trabalho para a primeira amostragem [7]. | Registrar bytes, níveis, geração, fila, tempo de CPU e primeiro uso. Um RGBA8 de 384×576 custa 884.736 B na base e 1.179.636 B com todos os níveis. Se a arte chegar tarde, aplicar o contrato de espera e transição, sem preto, textura anterior incorreta ou segundo reinício. |
| Texto e números | `text.c:39,169,218–235,1760–1774,2031–2046,2060–2082,2107–2113,3068–3091`: preparar as linhas prováveis e algarismos da contagem. O teto atual após as quatro primeiras linhas admite 24 ms ou 64 linhas; 24 ms já excede 16,7 ms. C3a remove raster duplicado só por cor onde a máscara permite. C3b usa atlas por fonte e glifo **após** shaping, com avanço e deslocamento corretos [8]. | Uma linha RGBA8 512×48 nova custa 98.304 B. Comparar falta de linha, glifo, página do atlas, bytes e chamadas. Cobrir acentos, combinação, fallback, ligatura, quebra e corte. Não usar código Unicode como índice universal nem desalojar página em voo. |
| Fundo, sombra, brilho | Preparar o brilho pela dimensão final, sem regeneração a cada fração de foco. Reusar o fundo estável, não a captura com a própria janela. `gfx.c:2188–2200,2374–2409,4139–4253,5784–5806,5862–5930`. | Identificar quem pediu a captura e quem a reutilizou; brilho e vidro precisam de chaves distintas. Alternar imediatamente entre dois alvos, materiais e fundos para expor geração velha. |

### Curva, interrupção e cadência são decisões distintas

- **Tempo definido**: normalizar pelo intervalo ativo, descontar só a suspensão explícita e limitar nas pontas. Resolver a Bézier como em [4]. E320 e X320 têm o mesmo fim, mas não a mesma posição em cada instante. Para E, `u=−log₂(1−p)/10` no interior, com tratamento explícito das pontas. Para uma curva monotônica de retorno, resolver o progresso correspondente ao valor visível. Nunca inverter `tempo` assumindo curvas simétricas.
- **Mola**: manter posição e velocidade no redirecionamento, de acordo com a primitiva contratada [3]. A W atual zera velocidade contrária; P e M admitem ultrapassagem. Não impor a elas uma inversa de valor único. Registrar velocidade, extremo, assentamento e eventual corte. Testar pressão longa e alternância rápida com passos diferentes; a integral dos subpassos importa. Não converter K em duração exata nem trocar expo por mola para esconder atraso.
- **Interrupção**: guardar a última pose efetiva de cada canal, inclusive alfa dos dois conteúdos e foco. Iniciar a volta ali. Uma inversa da caixa não resolve o canal atrasado do texto. Se o destino mudar de novo, descartar a conclusão do trecho anterior por geração; nunca executar dois callbacks de confirmação. Em R, eliminar geometria intermediária, zerar velocidade e manter apenas o relógio de alfa previsto [9].
- **Apresentação**: pedir o intervalo suportado no contexto certo, verificar retorno e intervalo efetivo [5]. Não presumir que o retorno do swap seja vsync ou apresentação. Uma fila cheia pode bloquear a submissão seguinte, elevar latência e repetir imagem mesmo com CPU rápida [2]. Separar espera voluntária, bloqueio no swap, trabalho de GPU e apresentação. Usar o relógio monotônico [6] e o prazo absoluto do próximo quadro, não somar uma espera inteira ao tempo já gasto. Provar a sincronização com o player antes de mudar qualquer espera de produção. Swappy é referência de mecanismo Android, não uma API da C9.

## 5. Quanto cada transição pesada pede por quadro

**Unidade:** `1 T = 1920 × 1080 = 2.073.600` posições lógicas. `a(r)` é a área de `r` após transformação, interseção com a tela e recortes, dividida por esse total. Somar por emissão, inclusive sobreposição. Não multiplicar pela opacidade: um véu a 1% pode custar 1 T. Um clear, uma cópia, uma amostra de textura e uma escrita com blend têm custos diferentes. T é cobertura geométrica, **não milissegundos, banda real nem contagem exata de fragmentos**. Em outro framebuffer registrar também os pixels físicos. Os retângulos da seção 3 são a fonte de cada percurso, salvo indicação de exemplo ou teto.

**Como ler a tabela:** os valores são parcelas da transição, não o total de uma tela desconhecida. Somar o fundo ainda redesenhado, todos os véus, cada sombra, recorte, conteúdo dinâmico e filtro que o traço identificar. Uma camada estável com custo interno `L` em T e caixa `a` custa `L+a` na construção com composição imediata, depois `a` por acerto, contra `L` por redesenho direto. Em `n` quadros, só a cobertura favorece cache quando `(n−1)L > n·a`; cobrar também memória, clear, cópia e troca de alvo. Se a preparação ocorreu antes da tecla, mostrar esse custo separado. Uma camada RGBA8 integral ocupa 8.294.400 B (7,91 MiB), duas ocupam 16.588.800 B, sem alinhamento e anexos. Não alocar duas por transição indiscriminadamente.

Os códigos referem-se às correções do [Plano 1](PLANO-OTIMIZACAO-C-OPENGL.md): A1 base do Login, A2 recorte de gradientes, A3 fusão de foto e véus elegíveis, A4 oclusão do teclado, A5 sombra externa, B1 brilho, B2 vidro, B3 precisão e dither, C1 invalidação e repouso, C2 submissão, C3a/b/c texto, atlas e upload. D1–D4 cobrem preparação de shader, miniaturas, alvo ocioso e leitura de imagem fora da medição. São hipóteses a testar em A/B com o mesmo material e qualidade, não promessas de fluidez.

| Percurso | Parcela por quadro em T, antes e durante composição | Correção mais útil e condição |
|---|---|---|
| F00 T1–T6, Boot, painel, QR, erro | Na rota estável contígua do Login, arte 1 + halo visível 0,60417 + vinheta 1 = 2,60417; acerto 1. Painel QR 1440×753 = 0,52292 por camada, moldura até 380² = 0,06964. `login.c:39–42,211–214,458–496,927–950,1558–1563,1652,1725–1783`. | A1/B2/B3/C2/C3. A economia de 1,60417 não vale durante a varredura nem se o painel separa os véus. Nos cartões de 834×590/696/752, contar 0,23730/0,27993/0,30245 por camada. Manter QR sintético nítido. |
| F00 T7–T13, perfis e chegada à Home | Cada avatar e selo soma `a(r)`; o foco que cresce por fator `s` multiplica a área por `s²` antes de recorte. Na troca de páginas, até 2 T para duas texturas integrais, depois 1 T. | B1/C1/C2/C3. Pré-carregar as fotos escalonadas; separar o foco da camada do perfil. C1 só dorme quando acabarem os pulsos, prazos e transições. |
| Teclado F00/F01/F06/F08 e PIN | Véu integral custa 1; painel e teclas somam `a(painel)+Σa(tecla)`. Exemplo sólido 1200×600, raio 30: até 1140×540 = 0,29688 poupados por camada coberta. | A4/A5/B2/C3. Ganho de oclusão zero no Vidro translúcido e enquanto o interior não for opaco. Não furar o fundo usado pelo blur. |
| F01 Home, Dinâmica, carrossel, hero do Detalhe | Para foto de área `H`, foto + duas rampas custam até `3H`; A2 limita a `2,22H`; A3 elegível a `H`. Em 1920×528, `H=0,48889`, economia de A2 até 0,38133, de A3 até 0,97778 contra o original. Para duas fotos medir quais rampas são comuns. | A2 **ou** A3, B3/C3c/D1. Não somar economias. Com trailer e furo de vídeo, manter a composição correta. No webOS conferir a rota de véus já cacheados de `gfx.c:5337–5375`. |
| F01 fileiras, Busca, Explorar, Ver tudo, F02 episódios e créditos, F06 M1.1–4 | Em lista, `Σa(cartaz visível)+Σa(sombra)+Σa(texto)`. Duas listas cruzadas em recorte `R` custam até `2a(R)` se já compostas. O cartaz compartilhado em morph custa `a(r(t))` se retirado de ambas. | A5/B1/C1/C2/C3. Calcular a lista visível antes de pedir texturas. Preparar destino e vizinhos sem recriar glifos. A falta da textura não autoriza trocar morph por fade. |
| F02 Detalhe, Mais, Órbita; F06 `OCwnp`; F07 portas | Cartão expandido `a(r(t))` até 1. Conteúdos antigos e novos podem acrescentar `2a(clip)` durante o cruzamento. Órbita 420×264 = 0,05347 por caixa; não somar uma base inteira por cartão. | A2/A3 quando aplicáveis, A5/B1/B2/C3. Não ampliar a tipografia do cartão até virar título. Separar janela, fundo e texto novo. Na reordenação, só mover itens afetados; validar desfazer e restauração do foco. |
| F04 Dock, O1-M1, F-M1; F06 Salvos; F09 T6 | `salvospainel.c:84–91` dá 760×1000 = 0,36651 na caixa TV nominal. Lavagem integral soma 1 por passe. Seis cartões somam `Σa(ri(t))` mesmo quando reunidos, não só a união. | B1/B2/B3/C1/C2/C3. Separar lavagem, pontos, abas e cartazes. Medir F-M1 na rota ligada ao app, não estimar fps pelo amostrador isolado. |
| F05 T0/T0b, T3, T7 e contorno | Hero de código 1216×524 = 0,30728; board 1196×496 = 0,28608. Prévia de referência 720×405 = 0,140625. Cruzar duas artes só na caixa custa `2a(hero)`; aba só na região de conteúdo. | A2/A3 se as rampas forem M6, B2/C2/C3c. Não trocar o vídeo com a aba nem recapturar o fundo por causa do contorno. Quantificar as asas pela caixa efetiva. |
| F05 T1/T2 Saddle | Filme 1152×648 a 960×540: 0,36 a 0,25. `guiav5_evento.inc:736–753`: sombra `(w+32)(h+44)` = 0,39512 a 0,27938. Com base, **uma** arte cobrindo o recorte e véu inferior de 45%, `sombra + 2,45a(filme)` = 1,27712 a 0,89188 antes de aro, vidro, texto e outras passadas da arte. | A5 apenas sob interior opaco, B2/C2/C3c. Não congelar a deriva ou o vídeo. Separar na medição a arte real de `esportesui_fundo` da hipótese de um quad. A versão futura 1020×416 do board tem 0,20463 por camada. |
| F05 T4, T10 lateral e VM4/5 | `guiav5_doca.inc:23–34,342–348,853–859`, `guiav5ui.c:2464–2465`: Grade 1824×581 = 0,51106, faixa 1824×576 = 0,50667, alta 1824×885 = 0,77847, Cartões 1824×458 = 0,40287. Alta com lateral: 1448×885 + 360×885 = 0,77164. | B2/C1/C2/C3. Cache RGBA8 da Grade baixa 4.238.976 B, alta 6.456.960 B. Animar o recorte e só atualizar células alteradas. A lateral VOD move 352, não aplicar por engano os 376 da Grade. |
| F05 T5/T6, VM6 e VM11/12/15 | Folha 640×864 = 0,26667 por superfície, 2.211.840 B RGBA8. DVR/editor legado 1440×800 = 0,55556. T6 atual 1230×920 = 0,54572 contra 940×920 = 0,41705 da referência. Acrescentar `a(dock)` por camada ainda visível e 1 por véu integral. | A5/B2/C2/C3. Durante VM6, `guiav5_doca.inc:885–898` emite material regional e tinta separada no Vidro em movimento. Não contabilizar a tinta como gratuita. A regra de captura abaixo é por dono da superfície. |
| F05 T8/T9, ao vivo, VM16 e T10 aviso/dígitos | Somar as áreas dos vídeos efetivamente desenhados pela UI; planos do compositor ficam em coluna separada. Quatro quadrantes não sobrepostos e completos somariam 1, não 4. Lembrete de referência 182×58 a 600×237 custa 0,00509 a 0,06858. Dígitos 540×80 = 0,02083. Cápsula nominal `64w/2.073.600`. | B2/C1/C2/C3. Marcar recorte e sobreposição durante rearranjo. Reutilizar dígitos e estáticos, nunca o frame de mídia. Conferir o relógio e a seleção de áudio após troca. |
| F05 VM1–3, VM7–10 e carga | `guiav5ui.c:1176,1231–1262`: pôster 186×270 = 0,02422; foco 1,08 = 0,02825, mais sombra 244,88×333,6 = 0,03940. Esqueleto 0,02422 por caixa. Duas artes de hero somam `2H` antes de filtros. | A5/B1/B2/C2/C3. Não recalcular o brilho por escala. Interromper pedido antigo e evitar upload tardio. No repouso R, esqueleto não deve causar redraw por pulso. |
| F07 T1–11, Trava, celebração; F08 M1–4 | Folha e editor `a(caixa)` mais véu, linhas e sombra. Para editor largo de 760 a escala 1, teto de altura integral 0,39583. Usar a **altura calculada** de `ajustes_tri_desenho.inc:158–170`. Duas cenas já compostas custam até `2a(palco)`. | A5/B1/B2/C1/C2/C3. Não recapturar a tela por uma linha de foco ou contador, nem congelar dados recém-chegados. Em celebração, registrar cada partícula em sua área, inclusive fora da caixa original antes de recortar. |
| F03-U/F09 P5/P6, T1–5, A6 e T7 | Modal de largura 640: `640h/2.073.600`. Tela expandida até 1 por camada. Véu integral acrescenta 1; cruzamento interno até `2a(corpo)` com textos e imagens pré-compostos. | B2/C2/C3. Conservar a caixa e o progresso entre estados de atualização. Não montar dois fundos ao substituir a folha nem usar o corte por quadro lento como otimização. |
| Hub MV-01 a MV-10 | `aiostreamsui.c:4831–4848`: base 1 e, no Vidro, arte 1 ou duas chamadas de luz com caixas integrais. Teto submetido 2 ou 3, antes de cortes e clear; acerto de fundo estável composto 1. Pergunta 840×396 = 0,16042. | B2/B3/C1/C2/C3. Separar fundo de seção, QR, spinner, pulso, aviso e foco. Uma luz com caixa integral não prova 1 T de trabalho real. Verificar a rota de produção da Pergunta. |
| F10 M1a–d e M2 | Referências: folhas de 760×842/879/1001 custam 0,30860/0,32216/0,36688. M1a lateral de 688 tem teto 0,35833 com altura integral. M2 840×284 = 0,11505. `streams.c:8406–8414` desloca **808**, mas desenha 760×1001 e um véu integral: 1,36688 antes de sombra e conteúdo no destino. | A5/B2/C2/C3. Reutilizar corpo, não o aviso de origem. Compor a subfolha uma vez. O deslocamento não é a largura da textura. |
| F10 M3–15 | Arte integral em zoom custa 1 após clip, véu de contagem mais 1 mesmo translúcido. Cada bolha de `juntosui.c:3188–3198` mede até `(64+52+520+24+16)×68`, ou 0,02217 antes de avatar, ícone, texto e vidro. Somar discos e lugares individualmente. | B1/B2/C1/C2/C3. Mover pilha com texto residente. O prazo do servidor não reinicia com a textura; medir substituição da quarta bolha e chegada simultânea de participantes. |
| F11 M1–12b, F05 VM13/14, Fontes e Opções compartilhadas | OSD, barra e capítulos somam `Σa(faixa)+Σa(miniatura)` com véu contado à parte. Pausa e cinema podem custar mais 1 por camada integral. Forma da Ilha `a(rect(t))`; Fontes varia por origem em `streams.c:8388–8414`. | B2/B3/C1/C2/C3/D2/D3. Não incorporar o plano de vídeo na textura do OSD. Preparar capítulo vizinho, legenda e dígitos, respeitar HDR e troca de faixa. Distinguir pausa de espera de dados e de economia em repouso. |
| F12 M1–8 no limite TV | Evento sem mudança visual custa 0 T **adicional de desenho**. Se altera aviso, votação, Ilha ou sala, atribuir as caixas da rota receptora uma vez, conforme F04/F09/F10. | C1/C2/C3 e B2 onde há vidro. Não cobrar o DOM da página remota à GPU da TV. Registrar o custo de eventos duplicados e mudanças descartadas. |

### O valor que falta somar no Vidro

`gfx.c:3947–3964,3973–3999,4099–4135,4182–4211,4738–4745`: a cadeia cheia de 1080p produz, para cobertura integral, `480×270 + 240×135 + 480×270 = 291.600` saídas (**0,140625 T**) e `4×129.600 + 4×32.400 + 8×129.600 = 1.684.800` leituras lógicas. Para regiões, usar as dimensões efetivas **em cada alvo** depois de margem, alinhamento e recorte. Uma estimativa com fração comum `f` já expandida dá `0,140625f T`; a área nua da janela não serve como `f`. Somar o draw do material e a tinta na resolução final. Uma cópia RGB8 da tela inteira são 6.220.800 B lógicos adicionais quando exigida. Não assumir cópia se a fonte já existe. Na rota comum 4K pode entrar também 960×540; a regional limitada a três passadas evita essa redução extra.

Em VM6, marcar a dock separadamente da folha. Saída e estado oculto: **zero capturas da dock**. Na volta, conferir por quadro **no máximo uma captura e três passadas** e publicar também o acumulado do trecho, acertos e motivo de cada invalidação. Se a fonte e a região preparada não mudam, a mesma captura deve servir à volta inteira. Contar chamadas GL por região além das passadas: `gfx_vidro_passadas` aumenta após o laço, não a cada draw. Sólido não deve criar a cadeia de vidro para a superfície. Não dividir o custo total do filtro igualmente entre usuários que apenas amostram.

Medir o que foi executado: `gfx_fill` em `gfx.c:3052–3068` antecede descartes em `:3086–3091`; registrar também a emissão em `:3227`, scissor, viewport, área por alvo, clears, cópias, `gfx_vidro_fill`, samples previstos, trocas de FBO, texturas, bytes, glifos e tempo. Fazer A/B com o mesmo roteiro e a mesma geração de dados, uma correção por vez e depois combinadas. Manter D4 fora da medição. Se o custo não cair, distinguir trabalho transferido à preparação de uma economia real; nenhuma redução de material, resolução, duração ou movimento conta como ganho.

## 6. Uma execução reproduzível: do evento à tira

**Extensão a implementar, não comando disponível neste SHA.** Adicionar `--step-ms 16.6667` apenas ao runner de teste de TV. `tests/j4_sheet_motion.sh:6–16` procura padrões no código; não executa a trajetória. Reutilizar o executor de capturas e o manifesto de mestres do [Plano 2](PLANO-MATERIAIS-UI.md). A mesma seleção de rota deve alimentar o teste matemático, a captura e o replay físico, sem carregar poses prontas no lugar da transição. O relógio artificial nunca entra na medição da C9.

### Entrada e relógio

1. **Manifesto versionado.** Para cada linha da seção 3: fluxo, ação, origem, destino, subestado, revisão de design, fonte de tempos e curvas por canal, IDs e hashes dos PNGs por pose V/S e degrau, caixas, eventos com instante e ordem, dados sintéticos, foco e efeito esperado. Incluir origem de retorno e sobreposição que pode bloquear a ação. Vincular o manifesto ao SHA do app, compilação, fontes, renderizador e escala. Na revisão integrada, cruzar a lista de rotas reais com os IDs de boards nos dois sentidos. Marcar separadamente ausente no app, sem acionador, sem referência, sem exercício, divergente e coberto. Nunca gerar a referência pelo código que se quer provar.
2. **Injeção única de tempo.** Em `main.c:2375,2385–2405,2450–2451,2532` separar aquisição do tempo, entrega de eventos e avanço. Alimentar todas as chamadas da rota, inclusive ticks diretos de `guiav5ui.c:3563–3565`, performance counter, `time(NULL)`, relógio da mídia, deadlines, repetição, keyup, timeouts e callbacks. Fixar data, fuso e semente. Usar instante inicial absoluto não nulo para contornar sentinelas de inicialização. Atrasar rede, imagens, texto e vídeo por roteiro, não pela velocidade do host. Gravação de PNG não avança o relógio.
3. **Grade sem deriva.** Ler o decimal como `16.666.700 ns` inteiros. O instante de `q` é `t0 + q × 16.666.700 ns`. Para APIs de ms inteiros truncar o instante absoluto e depois subtrair, não somar 16 ms em todos os quadros. Guardar tanto o instante preciso como os ticks vistos pela rota. Não fixar nem corrigir silenciosamente `gv_dt`: o teste deve revelar a diferença entre relógios. Se houver evento entre amostras, registrar o instante pedido e o de consumo. Para a prova de fronteira, repetir com a origem da grade deslocada até o evento ou testar o controlador em subpassos explícitos; não inventar um frame apresentado.
4. **`q0` sem avanço.** Registrar a última pose submetida antes do evento e o estado logo após o despacho, no mesmo instante. Observar o estado sem chamar novamente update ou desenho mutável. `player.c:518–523` e `aiostreamsui.c:321` têm caminhos em que `dt≤0` aplica o passo inteiro. Não fabricar a foto inicial chamando update com zero. O primeiro avanço positivo é `q1`. Se o controlador ainda avança no desenho, instrumentar sua única passagem real e ler o resultado, sem redesenhar para tirar a foto.
5. **Fim.** Registrar até a primeira pose estável e a entrega do foco/ação, inclusive saída, callbacks e liberação de camadas. Medir repouso por canal: uma contagem, vídeo ou relógio funcional não deixa o painel eternamente em transição. Em ciclos, marcar um ciclo completo com a emenda e o cancelamento. Em mola sem duração, usar o critério real de assentamento e a tolerância espacial do contrato; um timeout do roteiro é falha de execução, não chegada ao destino.

Exemplo mínimo de **entrada proposta**, sem credencial, perfil real, texto privado, URL ou código de pareamento. O gerador expande cada material em uma execução própria e resolve os hashes dos arquivos obrigatórios antes da comparação. Não usar a coleção abaixo como substituta dos PNGs.

```json
{
  "case": "F05/VM6/volta-completa",
  "board": "A698H",
  "start": "jI4gr",
  "surface": "hVtOx",
  "materials": ["vidro", "solido"],
  "viewport": [1920, 1080],
  "step_ns": 16666700,
  "events": [{"at_ns": 0, "kind": "back_down"}, {"at_ns": 16666700, "kind": "back_up"}],
  "normal": {"curve": "E", "duration_ms": 320, "dy_from": 24, "dy_to": 0, "focus_ms": 32},
  "reduced": {"curve": "L", "duration_ms": 120, "dy_from": 0, "dy_to": 0, "focus_ms": 60},
  "focus": {"id": 1105, "min_alpha": 0.5, "requires_no_overlay": true}
}
```

### Saída por quadro e por canal

- **Identidade:** execução, revisão, rota, material, degrau, modo R, geração de navegação, quadro global, `q`, trecho, sentido e dono. Eventos incluídos, rejeitados e consumidos com instante, repetição e motivo. Não exportar o valor de campos, QR, PIN, payload de rede ou texto de usuário.
- **Relógios:** tempo bruto, simulado, ticks, `dt` de cada integrador, limite aplicado, suspensão, início, atraso, tempo normalizado linear, curva, fração interpolada e velocidade. Guardar a pose de origem capturada no redirecionamento e a geração válida de mídia/dados.
- **O que se vê:** caixas lógicas do controlador e caixas transformadas no draw, pivô, escala, translação, raio, UV, clip efetivo, sombra, alfa local e do grupo, camada, ordem, identificador de textura sintética, área e centro. Guardar valores **antes** de arredondar; a posição final vem também do recorte de imagem. Detectar alfa no estado sem draw, draw com corpo invisível e conteúdo nunca ligado à fase.
- **O que funciona:** foco lógico, foco desenhado, dono da entrada, registro de alvo, ação de OK permitida, espera de soltura, pedido cancelado, efeito emitido, histórico, seleção preservada. Chamar o caminho real de produção; não aceitar `NV_SHOT_HOOKS` forçando a pose como prova de acionamento.
- **Custo:** contadores da seção 5, captura e passadas por dono, acerto e invalidação, upload, primeiro uso, chamadas de desenho e fase. Associar `trace.jsonl`, manifesto resolvido, PNGs, tira e resultado por chave comum. Uma segunda execução idêntica deve repetir o traço lógico; registrar diferenças de raster por backend, sem confundi-las com aleatoriedade de eventos.

### Pontos de referência e comparação independente

Para uma duração `D` sem atraso, o primeiro quadro **não anterior** a ela é `q=ceil(D/16,6667)`. A conta é para a grade exata, não promessa sobre um integrador que quantiza ticks ou aplica limites.

| Marco (ms) | 32 | 60 | 120 | 140 | 160 | 180 | 200 | 220 | 240 | 260 | 280 | 320 | 500 | 650 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Primeiro q, começando em q0 | 2 | 4 | 8 | 9 | 10 | 11 | 12 | 14 | 15 | 16 | 17 | 20 | 30 | 39 |

`q20` ocorre em **333,334 ms**, não em 320 ms. `q19` ocorre em 316,6673 ms. Verificar os dois e o endpoint exato em teste da função. Se o board marca 50% de **forma**, inverter a curva para achar o instante; se marca 50% de **tempo**, avaliar a curva em 0,5. Não confundir as duas coisas. Um vídeo sem timestamps ou uma caixa final não permite deduzir esse marco.

**Exemplo fechado, VM6:** na volta completa sem outra folha, `a=E(t/320)` e `base=1032+24(1−a)`, com último quadro fixo. Na saída `a=1−I(t/180)` e a mesma equação para a base. No reduzido `base=1032`, sem exceção, e alfa linear. O limiar 0,5 chega a 32 ms (`q2` a 33,3334 ms), ou 60 ms (`q4` a 66,6668 ms) em R. Testar logo antes, no limite e depois; a tolerância temporal da tira **não** autoriza entrada com alfa inferior a 0,5. Em inversão parcial, resolver a curva da nova direção a partir do alfa visível e calcular o tempo restante até o limiar, sem recomeçar a conta de 32 ou 60. Conferir foco 1105, registro e OK independentemente. Se outra camada ainda detiver a entrada, demonstrar a transferência assim que for liberada.

1. Um avaliador independente lê os dados do board. Implementar as fórmulas da seção 1 sem importar o C de produção. Validar extremidades e marcos conhecidos. Para molas, usar solução independente com condições iniciais documentadas e comparar também o assentamento, overshoot e velocidade; não usar uma exponencial ajustada só para coincidir no fim.
2. Produzir a sequência completa e uma tira compacta com colunas de início, quadros vizinhos de cada marco, 25/50/75% do tempo, poses especificadas, antes/depois de cada interrupção, fim e primeiro repouso. Linhas: referência exportada, captura, diferença e caixas/foco. Parear por ID, revisão, material, perfil de GPU e escala. Sem PNG intermediário, provar numericamente os canais cujo percurso está definido, mas identificar a lacuna visual e solicitar a exportação. Nunca recolorir Vidro para fabricar Sólido.
3. Fixar a origem pelo evento. Admitir **±1 quadro** de diferença de amostragem em relação ao board, com uma única defasagem coerente por trecho para todas as camadas e marcos. Exigir ordem, duração e continuidade; não deslocar um canal, ponta ou recorte separadamente. Não permitir que erros se acumulem entre trechos. Guardar resultado sem compensação e a defasagem escolhida. Não reescalar o tempo para encaixar o fim.
4. Após alinhar o tempo, exigir **±2 px lógicos** por borda e âncora móvel, inclusive base, pivô, recorte e centro relevantes. Medir o pior erro e seu quadro, não só a média. Não alinhar imagens por translação, distorção ou ajuste por objeto. Aspecto, conteúdo, número de camadas, alfa, foco, ordem e material seguem seus contratos e a calibração do Plano 2. Propriedades fixas de mestre, como raio e espaçamento, não ganham uma anistia de 2 px. Comparar alfa pelo traço e por recorte sobre fundos controlados; não inferir transparência de um único pixel de Vidro.
5. Em R, **nenhuma pose geométrica intermediária**. Checar o estado e o draw inclusive com alfa zero. Um fade pode cruzar duas caixas fixas de origem e destino, mas não mover, encolher, pulsar, tremer nem rolar entre elas. Zerar também velocidade residual. Avanço de um relógio, dígito, voto, seleção ou posição de mídia continua funcional. Não transformar tempo de espera em duração visual, nem usar a regra de ±2 px para aceitar um movimento residual.

### Interrupções que a execução gera sem edição manual

| Estímulo | O que precisa aparecer no traço |
|---|---|
| Ida e volta completas; Back em q0, q1, 25/50/75%, antes/depois do atraso e na última amostra anterior ao fim | Mesma pose dos canais contínuos nos dois lados do evento, sem quadro vazio; foco volta ao acionador previsto. F05/T5 aos 80 ms precisa preservar também o alfa zero do corpo. |
| Back duas vezes, reabrir a meio do fecho, terceira seleção, segurar e soltar OK, setas repetidas e troca de dono | Histórico e seleção corretos. Uma ação por confirmação válida, nenhuma do painel anterior. F05/T0b cria os dois trechos distintos. F06/`OCwnp` cancela a reordenação sem persistir. |
| Conteúdo frio a 199/200/201 ms, quente, indisponível, resposta antiga depois da nova, perda e retorno, QR expirado, nova geração de textura | A ordem de empate no instante 200 fica registrada. Sem pulso prematuro, sem flash de esqueleto para dado já disponível, sem arte obsoleta, sem duplicar transição. Testar também os prazos específicos de Hub, VOD e Ajustes. |
| Trocar R durante entrada, espera, overshoot, cruzamento e saída; voltar ao modo normal | Geometria fixa imediatamente no modo R, alfa coerente, sem mola latente nem reinício ao desligar R. Incluir todos os timers locais que não usam `anim_*`. |
| Reproduzir três intervalos de 34 ms, intervalo longo sem suspensão, suspensão explícita e reativação, troca de contexto | Ensaio de delta variável adicional à grade fixa. `modal21.c:301–332` pode cortar o movimento sem nenhum quadro acima de 50 ms. Reproduzir também a série bruta da C9 e verificar se o salto reaparece. Não contar salto como chegada normal. |
| Evento remoto duplicado, cancelado ou entregue fora de ordem; pausa e retorno durante a votação ou reprodução | Vincular o efeito ao ID sintético e à sessão certa. Mudança remota não dá ação ao painel errado. As tiras web do F12 e o traço receptor continuam evidências diferentes. |

### Calibração permanente, dentro da própria comparação

Usar duas execuções iguais para identificar ruído e os seis erros plantados do Plano 2: Sólido 2/255 fora, raio +1 px, espaçamento +1 px, aro indevido de 1 px, tinta do Vidro +3% e falta de realce de foco. Somar mutações isoladas no conjunto de teste: início ou atraso interno +2 quadros, trajetória +3 px com pontas corretas, deslocamento de +72 px do Saddle, K9 em vez de E320, salto de alfa ao inverter T5, foco VM6 antes do limiar, segundo OK indevido, geometria residual em R mesmo invisível e corte em vez de L120. Incluir controle positivo dentro da tolerância de amostragem e caso estacionário sem movimento. Para o leitor de cadência, injetar uma lacuna de 300 ms, uma amostra acima de 50 ms, uma exatamente em 50 ms e uma sequência incompleta. A igualdade em 50 não conta como `>50`; os percentis continuam valendo. Se uma mutação indevida passar, corrigir a observação, não afrouxar a meta.

## 7. Cadência física na C9, sem o custo de fotografar

**Repetir as mesmas ações, não o mesmo relógio.** Na C9 executar com frequência e resolução anotadas, binário e recursos identificados, qualidade normal, material e degrau registrados, sem `--step-ms`, sem travar a arte em pose e sem comparar com `v2.0.8`. Usar o roteiro A/B do Plano 1: uma passagem fria e duas quentes por braço e trecho, em pares A/B, B/A e A/B. Inverter apenas a correção testada. Incluir lançamento, primeira entrada após perda de cache e volta quente. Comparar o conjunto ao final. Nunca baixar o degrau, pular o primeiro quadro ou ocultar o movimento para bater o número.

### Três séries, uma única janela de transição

1. **Trabalho e entrega do app.** Em `main.c:2129,2375,2385–2405,2450–2451,2523–2532,2580–2613,2651–2690,2698–2731`, carimbar com contador monotônico de alta resolução: evento, início, fim de update, upload, desenho, entrada e saída de swap, atraso pedido, atraso efetivo e início seguinte. Guardar intervalo bruto antes de `quadroc` e antes de qualquer clamp, além de `dt` efetivo. Usar buffer pré-alocado e despejo posterior. Não formatar logs, comprimir PNG, ler framebuffer, usar `glFinish` nem forçar sincronização por quadro. Medir a perturbação do próprio coletor com e sem detalhamento.
2. **GPU e fila.** Medir tempo GPU só quando o driver e o backend efetivamente devolverem consulta assíncrona válida. Associar ao quadro original, invalidar `disjoint`, não bloquear para concluir. Em `gputempo.c:59–65,88–112,142–143` a disponibilidade não é garantia no webOS. Registrar sem dado quando necessário. Tempo de CPU no swap não é tempo de GPU. Separar espera de vídeo e pressão da fila. Investigar o piso de 17 ms com e sem prévia e nos dois materiais, sem retirar a sincronização A/V às cegas.
3. **Imagem exibida.** Correlacionar o ID submetido ao timestamp de apresentação efetiva se o compositor/driver da C9 oferecer essa evidência. Verificar suporte e domínio do relógio no aparelho, sem pressupor extensão. Se indisponível, usar observação óptica externa da C9 com identificador de quadro em uma pequena região reservada no ensaio instrumental, captura contínua de alta frequência e relógio calibrado. Decodificar IDs e instantes fora da TV, correlacionar com o traço e verificar que o marcador não muda a rota ou o ritmo. Desabilitar interpolação do painel e registrar frequência e incerteza. Uma repetição prolonga a duração do quadro anterior; um ID pulado não vira intervalo zero. Quando a incerteza atravessar um limite, repetir com resolução temporal suficiente. Sem prova confiável de apresentação, publicar apenas a série de submissão como diagnóstico, **sem aprovar a cadência física**.

Marcar a tecla com o quadro em andamento. Se a tela estava em repouso deliberado, medir do evento à primeira resposta e não cobrar o repouso anterior. Se já animava, manter o intervalo que atravessa o evento. Fechar só no primeiro quadro estável apresentado após o último movimento e a transferência de foco. Incluir primeiro upload, espera durante movimento, quadros repetidos, reversões, cauda e travamentos. Nos períodos deliberadamente imóveis de rede ou mídia, demarcar os trechos ativos e registrar a espera à parte; não transformar um atraso durante o movimento em repouso. Um watchdog independente detecta fim sem quadro, travamento e perda de sequência. Suspensão só divide o trecho com evento real registrado; a primeira resposta ao retorno continua medida.

Para cada rota × sentido × material × modo × rodada, ordenar os intervalos de apresentação da UI sem arredondar. Percentil por posto `ceil(p·N)` começando em 1. Publicar `N`, duração, latência de primeira resposta, p50, p95, p99, máximo, quantidade `>50 ms`, repetidos, descartados e pior quadro com seus custos. Em amostra curta, o p99 pode ser o máximo. Não somar paradas de várias telas para diluir uma falha. Não misturar cadência do vídeo com a da sobreposição animada. A série de `swapint.h:20–54`, os logs `[qd]` e a média de fps não substituem intervalos brutos. Ausência de amostra obrigatória ou perda do buffer nunca vira zero.

## 8. Duas barreiras, no mesmo ciclo dos outros planos

| Resultado automático | Agora, junto do motor | Fase final, depois dos lotes |
|---|---|---|
| **1 · Trajetória e imagem** | Integrar ao resultado de imagem existente o traço, as tiras V/S e os eventos das rotas tocadas, mais a calibração. Falha se faltar prova exigida, se a trajetória ultrapassar ±1 quadro ou ±2 px, se houver salto, ação/foco incorreto, material divergente ou geometria intermediária em R. | Expandir para todos os movimentos e estados aplicáveis do inventário integrado. Incluir retorno, interrupção, vínculo de TV, novas rotas, mudanças de material e tiras de cada degrau visível. |
| **2 · Cadência C9** | Integrar à série de tempo do Plano 1. Por trecho ativo e rodada: **p95 ≤ 16,7 ms, p99 ≤ 33,3 ms e nenhum quadro >50 ms**. Falta de evidência física ou amostra incompleta impede aprovação. | Mesmo critério em cada tela e direção, roteiro frio e quente, normal e reduzido. Não substituir a C9 por emulador nem aprovar por média entre casos. |

Um único relatório agrega os dois resultados, sem uma terceira checagem bloqueante. Encerrar com erro quando a prova exigida não rodar, faltar um artefato ou houver divergência no escopo. Conservar no relatório o motivo exato, inclusive conflito de referência; não publicar um “passou” por ausência de script. Falhas fora do trecho alterado não paralisam lotes independentes. Toda lacuna continua identificada para a prova integral. Custos teóricos, fila, memória, som, pesquisa e revisão humana são diagnóstico. A revisão de motion por `/impeccable` recebe só as tiras PNG autorizadas e não cria fila de aprovação.

### Quem recebe a falha já com a evidência

| Primeiro sinal divergente | Responsável e ação |
|---|---|
| Falta pose, par de Sólido ou exportação da revisão | Sessão de desenho entrega o par e metadados. Se houver conflito entre fontes aprovadas, levar ao dono os IDs e a diferença objetiva e atualizar `DESIGN.md` primeiro. Não inventar curva nem apagar referência. |
| Rampa, inversão ou R errados em rotas diferentes | Responsável pelo motor corrige a primitiva ou a política comum; anexar as duas poses adjacentes ao evento, os estados e o primeiro `q` divergente. |
| Estado certo mas desenho, registro de foco, Back ou efeito errado em uma rota | Responsável pelo lote corrige a ligação, composição ou controlador local. Anexar caixa lógica, draw, foco/ação e histórico na mesma linha de tempo. |
| Mesmo erro na galeria e em vários fluxos | Responsável pelo mestre e tokens do Plano 2. Corrigir uma vez e repetir os consumidores afetados, não ajustar coordenadas por tela. |
| Primeira entrada lenta, posterior fluida | Motor de texto, textura ou shader conforme o primeiro miss, bytes e tempo; testar C3 e D1/D2 sem esconder o caso frio. |
| Movimento correto no passo fixo, falha na C9 | Motor e integração da plataforma confrontam série bruta, repetição, delta limitado, composição, swap e espera do player. Reproduzir os deltas no controlador e comparar a trajetória a tempo real. |
| Passo fixo varia com o host, faltam quadros ou um erro plantado passa | Responsável pelo runner corrige injeção, coleta ou comparação antes de emitir o resultado. Não pedir alteração visual para compensar erro de instrumento. |

### Trabalho paralelo, sem acrescentar outro dia ao plano

A meta do motor é a **mesma janela compartilhada de 24 h** dos Planos 1 e 2, não uma promessa de terminar telas ainda não integradas. Começar com Login e Home para custo frio, Modal para R e pressão de quadro, Guia T1/T5/VM6 para morph, interrupção, foco e vidro. Esses casos alimentam o restante sem aprovação intermediária. Uma pessoa responsável por arquivo compartilhado integra os trechos. Os lotes de fluxo entram primeiro se houver conflito. Recalcular as referências e a cobertura no SHA final antes da varredura tela a tela.

- **IBM e todas as VMs disponíveis:** compilar os alvos de teste em worktrees isoladas, dividir casos por fluxo, material e modo, gerar tiras, mutações e comparações em paralelo. Uma fila comum distribui casos por tempo observado e chave de revisão. Reutilizar build e captura válidos em vez de repetir trabalho dos outros planos.
- **Windows e VPS:** dividir emuladores Tizen 5.5 a 10 por versão e backend aplicável. Exercitar transformações, shader, clip, foco e fallback dos materiais. Validar os caminhos nativo e WebGL onde disponíveis. Renderização de emulador não mede fps da GPU da TV. Não há dependência de Samsung física.
- **TCL:** Android TV em release assinado, interação, imagem, retorno do player e vídeo. **C9:** uma fila física compartilhada com o Plano 1. Executar cadência sem captura interna e confirmação visual em passagem separada. **Mac:** orquestração e revisão de documentos e diffs; nenhum lote pesado.
- **Previsão real:** após o primeiro lote medir casos válidos por hora por classe e máquina, fila de exportações, tempo de preparação, reexecuções e segundos ocupados da C9. Para trabalho divisível estimar `casos restantes / soma das vazões compatíveis`; para a C9 somar os tempos por classe na fila única. Usar o caminho crítico das dependências, não somar filas paralelas nem contar uma máquina duas vezes. Sem vazão ou exportação disponível, publicar o impedimento e a quantidade pendente em vez de uma data fictícia. Se não couber, informar custo e opções ao dono, sem remover rota, movimento ou prova.

## 9. Fontes técnicas consultadas

1. [Android Developers · Hardware acceleration, View layers and animations](https://developer.android.com/develop/ui/views/graphics/hardware-accel) — composição de textura estável, transformações, alfa, custo e descarte de camadas. Referência arquitetural, não cache implícito do GLES.
2. [Android Developers · Frame Pacing](https://developer.android.com/games/sdk/frame-pacing) — vsync, repetição de quadros, fila, timestamps e sincronização. Os mecanismos concretos dependem da plataforma.
3. [Android Developers · Spring animation](https://developer.android.com/develop/ui/views/animations/spring-animation) — rigidez, amortecimento, velocidade, mudança de alvo, cancelamento e salto ao destino.
4. [W3C · CSS Easing Functions Level 1](https://www.w3.org/TR/css-easing-1/) — interpretação paramétrica da Bézier. As fórmulas E e En e os tempos vêm dos contratos e do código, não da especificação CSS.
5. [SDL2 · SDL_GL_SetSwapInterval](https://wiki.libsdl.org/SDL2/SDL_GL_SetSwapInterval) — intervalo de swap e tratamento de falha no contexto atual.
6. [SDL2 · SDL_GetPerformanceCounter](https://wiki.libsdl.org/SDL2/SDL_GetPerformanceCounter) — diferenças de contadores e conversão pela frequência.
7. [Imagination Technologies · Uploading Textures Efficiently](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/uploading-textures-efficiently.html) — custo adiado, atualização de recursos em uso e preparação antes da primeira amostragem.
8. [FreeType · Managing glyphs](https://freetype.org/freetype2/docs/tutorial/step2.html) — métricas, avanços e vida útil do glifo. Para shaping e atlas, ver também C3 do Plano 1.
9. [W3C WAI · Animation from Interactions](https://www.w3.org/WAI/WCAG22/Understanding/animation-from-interactions.html) — desativação de movimento não essencial. O alfa de 120 ms é decisão do produto.

## Resumo

1. A seção 3 cruza código, `DESIGN.md` e boards de F00 a F12 e Hub; uma pose final não prova o caminho.
2. Corrigir primeiro a política de R, os relógios locais, a inversão dos canais e o corte de modal após três quadros lentos.
3. Preparar glifos, texturas e shaders antes da primeira tecla sem ocultar o custo frio nem congelar vídeo ou vidro.
4. A seção 5 calcula a cobertura por transição e liga cada parcela às otimizações A/B/C. O ganho em ms exige C9.
5. Implementar `--step-ms 16.6667`, traço por quadro, interrupção e tira V/S contra os boards, com ±1 quadro e ±2 px.
6. Em R não há geometria intermediária. Foco, ação, material e efeito remoto têm verificação própria na mesma trajetória.
7. Na C9, p95 ≤ 16,7 ms, p99 ≤ 33,3 ms e zero quadros acima de 50 ms por trecho, inclusive a primeira entrada.
8. Só dois resultados automáticos: trajetória/imagem e cadência. Iniciar o motor em paralelo e provar todas as telas após os lotes.
