# Plano C — Análise da build final do Nuvio TV (redesign DS 2.1)

Data: 2026-12-11. Branch: `integracao/2.1`. Este arquivo é só o plano: nada aqui foi executado.
Não abre nem lê nenhum `.pen`. Não grava token, credencial nem URL de lista.

## 0. O que foi conferido para escrever este plano

Leitura de documentos e de cabeçalhos de ferramentas, sem rodar build nem captura.

| Item | O que existe hoje |
|---|---|
| Lib do DS | `/Volumes/Cache - 2/Nuvio/componentes2.lib.pen`, MD5 `616722bdb3b9b4e8d5b13513d9118a` (conferido agora) |
| Tokens no C | `tools/tokens/pencil-vars.json` gera `src/nv_tokens.h` por `tools/tokens/gen-nv-tokens.py --check`. O `DESIGN.md` cita 145 variáveis ativas. O `nv_tokens.h` tem 19 tokens `NV_MOTION_*` |
| Mapa tela × spec | `docs/fluxos/*/capture-map/CAPTURE-MAP*.json` fora do repo: 1044 entradas em 11 fluxos, somando os mapas de lote (que repetem parte do mapa do fluxo). Fluxos 09 e 12 não têm `capture-map`. Atlas de spec só nos fluxos 04 a 08 |
| Captura | Agentes `capturas-ibm` (conta real, `cap.py`, 100 PNGs de referência) e `capturas-ibm-teste` (perfil sintético, `--slot teste`), na `ibm-ephemeral` com Mesa `llvmpipe` |
| Paridade | Agente `nv-revisor-png` (Sonnet, modos `PARIDADE_PENCIL` e `REGRESSAO`, exige `CAPTURE-MAP.json`) |
| Vidro | `tools/vidroc9_pixel_diff.py` (3 telas, diferença máxima de 2/255, caminho fixo) e `tools/vidro_pixel_diff.py` (12 telas, limite 5/255). Os dois comparam duas capturas da mesma build, não a prancha |
| Desempenho | Linhas `[perf-tv]` (`src/perftv.c`), ligadas pelo arquivo `perf-tv` em `dados_dir()`; `tools/perf-tv.sh` (Android via `adb`) e `tools/perf-compara.py`. A lista de telas esperadas do comparador tem 16 nomes anteriores ao redesign |
| Movimento | Prova da T2 do Fluxo 06 na C9 (`f06-t2-c9-ensaio.md`): quadros BMP lidos entre o desenho e o swap, com carimbo de tecla e de swap. A prova quadro a quadro (±16,7 ms e ±2 px) segue aberta |
| Regressão | `tests/` com 1747 arquivos `.c`, `tools/testa-tudo.sh`, `tools/auditoria/estatica.py` (verificações 1 a 7), `tools/run-gates.py`, workflow `.github/workflows/pr-gates.yml` |
| TV física | LG C9 (`teste-lg-webos`, 60 Hz) e TCL Android (`teste-android-tv`). Emuladores Tizen rodam com GPU NVIDIA e não servem para medir desempenho nem vidro |

Nenhuma comparação de tempo foi medida para este plano. Os tempos e custos abaixo são estimativas.

## 1. Visão geral

Frentes independentes. Cada uma produz o seu próprio veredito e pode rodar em paralelo com as outras, salvo as dependências anotadas.

| Frente | Nome | Depende de |
|---|---|---|
| F0 | Inventário: tela, estado, material, specId | nada |
| F1 | Paridade visual build × `[spec]` | F0, ferramenta de medida |
| F2 | Componentes e tokens | F0, manifesto estrutural |
| F3 | Materiais: vidro e fallback sólido | F0, referência com padrão |
| F4 | Motion | F0, rastreio de animação |
| F5 | Desempenho e orçamento por tela | F0, build de base |
| F6 | Regressão funcional e controle remoto | F0 |
| F7 | Relatório único, gate final e automação por PR | F0 a F6 |

Ordem sugerida:

1. F0, a parte estática de F2, a captura da build de base de F5 e a suíte de F6 começam juntas.
2. F1, F3, F4 e as medições de F5 começam quando F0 fecha.
3. Achados viram PRs de correção fora deste plano. Toda correção reabre a rodada só nas telas afetadas.
4. F7 fecha com o gate final sobre os md5 das versões corrigidas.

## 2. Frentes

### F0 — Inventário: tela, estado, material, specId

- **Objetivo:** uma linha para cada estado que precisa de conferência, sem tela esquecida e sem spec órfã.
- **Método e ferramenta:** criar `tools/fluxos/inventario.py`. O script lê os `CAPTURE-MAP*.json` e os `atlas-*.json` de cada fluxo, junta as entradas repetidas entre o mapa do fluxo e os mapas de lote, e cruza o resultado com a lista de telas do código (roteador em `src/app.c`). Produz `docs/fluxos/INVENTARIO-BUILD-FINAL.json` e uma tabela legível. Cada linha tem: fluxo, tela, estado, material (Vidro ou Sólido), `specId`, PNG de referência com md5, roteiro de teclas e perfil de captura.
- **Entradas:** `docs/fluxos/*/capture-map/*.json`, `atlas-*.json`, `review-exports/`, `DESIGN.md` e `src/app.c`, todos na pasta do `DESIGN.md`, salvo `src/app.c`.
- **Critério de aprovado:** 100% das telas do código apontam para um `specId` ou aparecem na lista "sem `[spec]`" com decisão do dono registrada; zero `specId` sem PNG de referência; toda dupla Vidro e Sólido que o DS exige aparece com as duas linhas; a lista de estados por tela cobre repouso, foco em cada região focável, tela aberta sobre véu, carregando, vazio, erro e texto longo.
- **Critério de reprovado:** qualquer tela do código fora do inventário, ou qualquer item "sem `[spec]`" sem decisão do dono.
- **Máquina:** `ibm-ephemeral`. É leitura de JSON; não pesa.
- **Quem executa:** subagente Haiku (tarefa mecânica).
- **Custo e tempo estimados:** cerca de 1 hora.
- **Dependências:** nenhuma.

### F1 — Paridade visual tela a tela

- **Objetivo:** cada estado do inventário, em Vidro e em Sólido, corresponde à prancha `[spec]` do Pencil.
- **Método:** três camadas, nesta ordem.
  1. **Medida mecânica.** Pares de PNG em 1920×1080, a prancha e a captura do app em pt, com o mesmo foco. Regiões que mudam entre a prancha e o app ficam mascaradas e declaradas no mapa de captura: relógio, arte do usuário, avatar, contadores ao vivo. Sobre o que sobra, medir: posição das bordas de foco e de superfície, cor em pontos de amostra, caixa de cada papel de texto e contraste da tinta.
  2. **Revisão por lote.** O agente `nv-revisor-png` (Neon), no modo `PARIDADE_PENCIL`, confere cada lote com o `CAPTURE-MAP.json` do lote.
  3. **Gate de design.** `/impeccable` em subagente Sonnet que recebe só PNG, em pares tela × piloto, no máximo cerca de 20 PNGs por passe.
- **Ferramentas:** criar `tools/uicompare/paridade-medida.py` (máscaras, bordas, amostras de cor e caixas de texto; usa ImageMagick, igual aos diffs de vidro existentes). O repositório tem só `capture_map.json` na pasta do `DESIGN.md`, sem comparador. `nv-revisor-png` já existe.
- **Calibração antes da rodada em massa:** aplicar o medidor a um gabarito com pelo menos 10 divergências plantadas (deslocamento de 6 px, cor errada em 6/255, papel de texto trocado, elemento ausente). O medidor precisa reprovar todas as plantadas e aprovar os pares já aprovados pelo dono. Só depois os limites valem.
- **Estados a capturar por tela:** repouso; foco no primeiro e no último item da fileira principal; foco na sidebar ou no Dock; foco na Ilha; painel ou modal aberto sobre véu; carregando; vazio; erro; texto longo (ru e hu).
- **Tolerância de diff (proposta, a ratificar na decisão 1):**
  - Geometria de foco e de superfície: bordas dentro de ±2 px (o mesmo limite da prova de motion do Fluxo 06).
  - Cor em superfície chapada: no máximo 2/255 por canal (o limite já usado em `vidroc9_pixel_diff.py`).
  - Caixa de texto por papel: altura dentro de ±2 px, largura dentro de ±2%.
  - Tinta sobre acento: contraste de pelo menos 4,5:1, e de pelo menos 3:1 no foco (valores já cobrados pelo `nv-revisor-png`).
  - Pixels de arte mascarados não entram na medida. A análise deles é visual, no gate.
- **Critério de aprovado:** todas as medidas mecânicas dentro da tolerância e zero P0 ou P1 no passe do gate, com cobertura de 100% das linhas do inventário.
- **Critério de reprovado:** qualquer medida fora da tolerância ou qualquer P0 ou P1. Cada achado vem com o custo de corrigir completo.
- **Máquina:** `ibm-ephemeral`. O renderizador é `llvmpipe`, que serve para geometria, cor, texto e Sólido. Não serve para julgar o blur do vidro (ver F3).
- **Quem executa:** Haiku nas medidas; Neon no `nv-revisor-png`; subagente Sonnet no `/impeccable`.
- **Custo e tempo estimados:** 500 a 700 estados distintos depois de juntar as repetições. Captura no app: 1 a 2 horas na IBM. Gate: 50 a 70 passes de 5 a 7 minutos, ou 4 a 8 horas de Sonnet. Rodando cinco fluxos em paralelo, cerca de 2 horas de relógio. Cada correção acrescenta uma nova passada nas telas afetadas.
- **Dependências:** F0 e `paridade-medida.py`.

### F2 — Componentes e tokens

- **Objetivo:** o código usa os mesmos valores da lib, sem literal divergente, e cada componente compartilhado aponta para o seu mestre por ID.
- **Método:**
  1. **Tokens.** Rodar `python3 tools/tokens/gen-nv-tokens.py --check`, que já roda no workflow de PR.
  2. **Literais no código inteiro.** Criar `tools/tokens/audit-literais.py`. Varre `src/*.c` e `src/*.h` e procura: cor hexadecimal fora de `nv_tokens.h`, raio fora da escala `8 / 12 / 16 / 20 / 24 / 28 / 32 / 36 / 999`, tamanho ou peso de fonte fora dos papéis `NV_TXT_*`, duração em milissegundos fora de `NV_MOTION_*` e pixel mágico de layout. A dívida que já existe vai para uma lista de base, como a `tools/auditoria/base.txt`. Só o que for novo reprova. O `run-gates.py` já faz a auditoria de hexadecimal, porém só nas linhas adicionadas no diff.
  3. **Trilha por ID de mestre.** Criar `docs/fluxos/TRACA-COMPONENTES.json`, gerado por script. Uma linha por componente compartilhado: sidebar, Dock, cápsula do relógio, Ilha, glifo Sense, botões, chips e teclado. Cada linha traz o ID do mestre e da ref na lib, as variantes e propriedades, os tokens do mestre, a função do C que o desenha e os `specId` que o usam. No C, cada função de componente compartilhado ganha um comentário de cabeçalho com o ID do mestre. O script confere que o ID existe na trilha e que a função só usa macros `NV_*`.
  4. **Coerência com a lib.** Conferir que o dump `pencil-vars.json` é da versão atual da lib e registrar o md5 da lib e do dump no relatório.
  5. **Cópia solta.** Zero cópia solta e zero override de ícone, cor, peso ou tamanho sem decisão do dono, na lib e no C. No C, a verificação 6 de `estatica.py` (helper duplicado) já cobre parte disso.
- **Ferramentas:** `gen-nv-tokens.py` e `estatica.py` existem. `audit-literais.py`, o gerador da trilha e o comentário de cabeçalho no C são novos.
- **Entradas:** `tools/tokens/pencil-vars.json`, `src/nv_tokens.h`, os atlas JSON, o manifesto estrutural que a sessão de desenho entrega com os PNGs (refs usadas, instâncias soltas, overrides) e o `DESIGN.md`.
- **Critério de aprovado:** `gen-nv-tokens.py --check` termina com código de saída 0; zero literal novo fora da base; 100% dos componentes compartilhados na trilha com ID de mestre; zero divergência de valor entre o C e o dump do canvas; zero cópia solta ou override sem decisão.
- **Critério de reprovado:** qualquer item acima que falhe.
- **Máquina:** `ibm-ephemeral`.
- **Quem executa:** Haiku nas checagens mecânicas; Neon confere a trilha componente a componente no código. Mudanças de código passam por PR com revisão do Claude.
- **Custo e tempo estimados:** 2 a 3 horas de Neon para criar as ferramentas; menos de 10 minutos por execução.
- **Dependências:** F0 e o manifesto estrutural entregue pela sessão de desenho.

### F3 — Materiais: vidro e fallback sólido

- **Objetivo:** o vidro tem o blur, a tinta, a borda e a sombra do `DESIGN.md`, com o contorno desligado onde o DS manda. Onde não há blur, o sólido entra sozinho e mantém a mesma geometria.
- **Valores de referência do `DESIGN.md`:** `background_blur` de 40 na Ilha, no menu contextual e no modal, e de 32 na cápsula de foco; tintas `$glass-island #0E0F12CC` e `$glass-modal #0E0F12DB`; borda `$stroke-soft`; sombras `0 24px 60px #00000066` (Ilha e menu contextual), `0 14px 40px #0000005C` (modal) e `0 10px 30px #000000AA` (cápsula em foco). No sólido, a lista de verificação do Fluxo 08 fixa Ilha `#121316`, Modal `#181A1F` e véu de 42%.
- **Método:**
  1. **Matriz de plataforma e degrau.** Para cada perfil (LG C9; Samsung Tizen com GPU Midgard e Utgard; TCL Android; `.wgt`), listar quais recursos ficam ligados: blur, fosco, tinta, contorno e sombra. A matriz esperada fica escrita antes das medições.
  2. **Medição com padrão.** Capturar na TV com um fundo de teste conhecido: uma aresta de alto contraste e um cinza chapado. Medir: a largura da rampa do blur na aresta; a tinta pela cor média sobre o cinza; o contorno por uma varredura na borda do painel, que não pode ter pico acima do preenchimento; a sombra pelo decaimento de luminância em volta da Ilha.
  3. **Referência do Pencil.** A sessão de desenho exporta os mesmos mestres sobre o mesmo padrão. Ninguém mais abre o `.pen`.
  4. **Sólido.** Cor chapada igual ao token, e geometria da dupla Vidro e Sólido igual, com a diferença só no preenchimento.
  5. **Troca em execução.** Alternar Vidro e Sólido, e Desempenho e Alta, com um painel aberto em cada tela. A tela não pode travar, não pode sobrar textura de blur e o foco se mantém.
- **Pontos de controle do código:** `ajustes_vidro()`, `ajustes_vidro_fosco()`, `ajustes_vidro_contorno()`, `ajustes_vidro_opacidade()` e `ajustes_vidro_qualidade()` em `src/ajustes.c`, com os valores Automática, Desempenho e Alta; `ptv_gpu_fraca` e `ptv_gpu_utgard` em `src/perfiltv.h`; e a escolha automática `vidroLocal`.
- **Ferramentas:** `vidroc9_pixel_diff.py` e `vidro_pixel_diff.py` existem, mas comparam a build com ela mesma em poucas telas e com caminho fixo. Criar `tools/vidro-perfil.py` para medir blur, tinta, contorno e sombra a partir da captura, e generalizar `vidroc9_pixel_diff.py` para todas as telas, com máscaras vindas do mapa de captura.
- **Critério de aprovado (proposta, a ratificar na decisão 1):**
  - Tinta: no máximo 2/255 por canal de diferença para o valor esperado.
  - Contorno: nenhum pico acima do preenchimento em 2/255.
  - Blur: rampa dentro de ±20% da referência do Pencil sobre o mesmo padrão.
  - Sombra: decaimento dentro de ±20% da referência.
  - Sólido: cor igual ao token e geometria igual à do Vidro dentro de ±2 px.
  - O degrau escolhido pelo app em cada plataforma é igual ao da matriz esperada.
  - O custo por quadro de blur e de vidro em `[perf-tv]` fica registrado para cada tela (ver F5).
- **Critério de reprovado:** qualquer medida fora do limite, o degrau errado para a GPU ou qualquer travamento na troca de material.
- **Máquina:** LG C9 para o vidro de verdade, pela sessão `teste-lg-webos`. TCL Android para o fallback em GPU fraca, por `teste-android-tv`. A IBM não serve para o blur, porque `llvmpipe` não é a GPU da TV. Os emuladores Tizen servem só para conferir qual degrau o app escolhe.
- **Quem executa:** `teste-lg-webos` e `teste-android-tv`; Haiku nas contas; o gate Sonnet julga o aspecto do vidro sobre a arte real, só com PNG.
- **Custo e tempo estimados:** 2 a 3 horas na C9, em janela exclusiva, e 1 a 2 horas na TCL. Mais 2 a 3 horas de Neon para criar `vidro-perfil.py`.
- **Dependências:** F0, o fundo de teste, a exportação de referência pela sessão de desenho e `vidro-perfil.py`.

### F4 — Motion

- **Objetivo:** cada transição segue a curva e a duração dos tokens do `DESIGN.md`, com prova em quadros, também no movimento reduzido.
- **Fonte da verdade:** `src/nv_tokens.h` e `src/anim.h`, mais o contrato de motion de cada fluxo (`specs-*.md`, os mapas de movimento do Fluxo 07 com 97 entradas e do Fluxo 00 com 14, e `motion-fluxo00.md`). Tokens principais: foco `NV_MOTION_FOCUS_K = 25`; deslize `NV_MOTION_GLIDE_W = 11.5`; saída `NV_MOTION_EXIT_MS = 180`; alfa reduzido `NV_MOTION_FADE_REDUCED_MS = 120`; escalonamento 40 e 70 ms; véu `NV_MOTION_VEIL_K = 9`; escala de folha 0,96.
- **Regra do reduzido aprovada no Fluxo 00:** geometria vai para a pose final no primeiro quadro; opacidade em rampa linear de 120 ms; nada exponencial.
- **Método:**
  1. Listar todas as transições dos contratos: evento, pose de origem, pose de destino, curva, interrupção e pose no reduzido.
  2. Gravar, para cada transição, os quadros de alguns quadros antes da tecla até o repouso.
  3. Ler de cada quadro a posição, a escala, o tamanho e o alfa do elemento em movimento.
  4. Calcular os instantes de 50%, 83% e 95% do caminho, o overshoot e a duração, e comparar com a curva prevista pelos tokens.
  5. Repetir com o movimento reduzido ligado.
  6. Testar a interrupção: reverter no meio do caminho e conferir que o movimento parte da pose visível.
  7. Conferir que as animações em laço, como a pulsação de «Aguardando a autorização…», obedecem à política reduzida.
- **Ferramentas:** a prova da T2 do Fluxo 06 usou um patch privado de prova, com leitura de quadro e carimbo de teclas, que não está no repositório. Proposta: transformá-lo em `tools/motion-trace.py` e acrescentar um sinalizador de diagnóstico no app, ligado por arquivo em `dados_dir()` como o `perf-tv`, que registra os valores das animações a cada quadro. Desligado, o custo é zero. Os valores registrados são exatos; os quadros ficam como prova visual.
- **Gabarito:** usar tiras de quadros com defeitos plantados, como no benchmark de 08/12. Nesse teste o Neon achou 9 de 9 tiras com defeito, mas com 5 falsos positivos. Por isso o Neon entra como segundo olho, e o veredito fica com o gate.
- **Critério de aprovado:**
  - Instantes de 50%, 83% e 95% dentro de ±1 quadro (16,7 ms) da curva do token.
  - Sem overshoot nas curvas sem overshoot.
  - Desvio de no máximo 2 px em relação à trajetória esperada.
  - No reduzido: geometria na pose final no primeiro quadro e alfa linear completo em 120 ms, com tolerância de ±1 quadro.
  - Zero transições sem contrato e zero sem prova. Animação nunca é opcional.
- **Critério de reprovado:** qualquer transição fora desses limites, ou sem contrato ou prova.
- **Máquina:** LG C9, porque é o único lugar com cadência real de 60 Hz. A IBM serve para conferir que a sequência de quadros acontece, não os tempos.
- **Quem executa:** `teste-lg-webos`; Haiku compara os números com as curvas; Neon revisa as tiras como segundo olho; o veredito passa pela revisão do Claude.
- **Custo e tempo estimados:** 3 a 4 horas de Neon para criar a ferramenta; cerca de 200 a 250 transições em dois modos, entre 3 e 4 horas na C9.
- **Dependências:** F0, a promoção do patch de prova (decisão 5) e o sinalizador de diagnóstico.

### F5 — Desempenho e orçamento por tela

- **Objetivo:** 60 fps estáveis na C9, abertura e transição dentro do orçamento em cada tela, e nenhuma regressão em relação à build de antes do redesign.
- **Métricas:**
  - Por janela, de `[perf-tv]`: quadros, p50, p95 e máximo em milissegundos, quadros acima de 33 ms e o custo de upload, texto, blur e vidro por quadro.
  - Arranque a frio: tempo até o primeiro quadro e até a Home responder.
  - Latência de entrada: do toque da tecla até o swap, já medida pelo rastreio da prova do Fluxo 06.
  - Memória: pico de RSS do processo e uso do orçamento de texturas.
  - Tempo de GPU no Android, pela propriedade `debug.nuvio.gputempo`.
- **Build de base:** a tag `v2.0.8` (`87c8b8909`, de 2026-10-21) é a última tag no git e a candidata a «antes do redesign». O dono precisa confirmar essa escolha (decisão 2). Falta conferir se a linha `[perf-tv]` já existia nela e rodar a captura de base em todas as telas em comum.
- **Roteiro:** criar `tools/perf/roteiro-2.1.json` com a sequência de teclas de cada tela do inventário. `tools/perf-compara.py` tem uma lista de 16 telas de antes do redesign, que precisa ser trocada pelo inventário. As capturas de base e da build final usam o mesmo perfil, o mesmo conteúdo, a mesma resolução de 1920×1080, o mesmo estado de cache e os modos Vidro e Sólido.
- **Orçamento proposto por tela (proposta, a ratificar na decisão 3):**

| Medida | Limite proposto |
|---|---|
| Quadros acima de 33 ms em repouso ou em rolagem | 0 por janela |
| p95 por janela | no máximo 18 ms |
| Quadros acima de 33 ms durante uma transição | no máximo 1% dos quadros |
| Duração de abertura e de transição | a dos tokens de motion, sem atraso |
| Arranque a frio | no máximo 10% acima da build de base |
| Pico de RSS | no máximo 10% acima da build de base e dentro do orçamento de texturas |
| Qualquer tela em relação à base | p95 no máximo 10% maior e queda de fps no máximo 2% |

  O limite de p95 segue o que a C9 já entrega saudável na Biblioteca (17,42 a 17,58 ms). O caso do Lote 1 do Fluxo 05, com p95 de 60 a 68 ms com vídeo, é o tipo de regressão que o orçamento reprova.
- **TVs fracas:** além da C9, a TCL com Mali-G31 (classe do relato #223) e a Samsung com Mali Utgard. O registro 8825 mostra 22 a 29 fps na Home de uma Samsung 2019. Para GPUs fracas, o dono precisa fixar o piso de fps (decisão 4).
- **Ferramentas:** `perf-tv` e `tools/perf-compara.py` existem. `tools/perf-tv.sh` automatiza só o Android. Criar: o roteiro 2.1, um driver de teclas para webOS, `tools/perf-mem.sh` para amostrar RSS e um arquivo de orçamentos conferido por script.
- **Critério de aprovado:** todas as telas dentro do orçamento, nas duas builds e nos dois materiais, com zero regressão além dos limites da tabela.
- **Critério de reprovado:** qualquer tela fora do orçamento ou além da base. O relatório mostra a janela, o p95, o máximo e o custo de blur e de vidro.
- **Máquina:** C9 e TCL. A IBM não serve para fps. O Mac só orquestra.
- **Quem executa:** `teste-lg-webos` e `teste-android-tv`; Haiku compara os CSVs.
- **Custo e tempo estimados:** 4 a 6 horas na C9, em janela exclusiva, e cerca de 2 horas na TCL.
- **Dependências:** F0, a build de base, o driver de teclas e a janela da C9.

### F6 — Regressão funcional e navegação por controle remoto

- **Objetivo:** nenhuma função deixou de existir e o controle remoto chega a todos os lugares, sem perder o foco.
- **Método:**
  1. **Suíte existente:** `tools/testa-tudo.sh`, `tools/auditoria/estatica.py` e `tools/run-gates.py`.
  2. **Matriz de navegação:** para cada tela do inventário e para cada região focável, enviar cima, baixo, esquerda, direita, OK, Voltar e o menu de contexto. Conferir: um único foco visível, inclusive sob véu; o foco nunca vai para um elemento escondido; Voltar devolve ao item de origem depois de fechar um painel; tecla sem efeito só onde o contrato registra o limite da borda.
  3. **Rajada e troca rápida:** dez setas em 100 ms nas quatro direções e OK e Voltar com 85 ms de intervalo, em todas as telas. Precedente: o relato de rajada de setas que escondia as fileiras (commit `b98ae90`, citado no contexto histórico) e a prova do Fluxo 06.
  4. **Funções por fluxo:** conferir cada função do levantamento de código, como a lista da análise do Fluxo 08. Nenhuma pode sumir.
  5. **Player:** reproduzir, pausar, buscar, o próximo episódio, legenda e HDR, com conteúdo de teste.
  6. **Dados:** troca de perfil e de conta, uso sem conexão e abertura com os dados da versão anterior.
  7. **Smoke por plataforma:** instalar e arrancar a frio na C9 e na TCL; emuladores Tizen 5.0 a 10.0 e o pacote 4.0 por `tools/tpk-testa.sh`; e o `.wgt`.
- **Detecção:** registrar o foco a cada quadro pelo mesmo sinalizador de diagnóstico de F4, mais a checagem do anel de foco no PNG. O log fica sem erro e sem queda.
- **Ferramentas:** a suíte e o agente `capturas-ibm-teste` existem. O driver de teclas da matriz e as linhas de matriz que ainda não têm teste são novos.
- **Entradas:** o inventário de F0, o perfil sintético (`--slot teste`), que não toca na conta do dono, e os levantamentos de código de cada fluxo.
- **Critério de aprovado:** 100% da suíte passa; `estatica.py` passa nas verificações 1 a 3 e não mostra nada novo nas verificações 4 a 7; 100% das linhas da matriz com o resultado esperado; zero queda; zero foco perdido; zero tecla sem efeito fora do contrato.
- **Critério de reprovado:** qualquer item acima que falhe.
- **Máquina:** IBM para a suíte e a matriz (a lógica não depende da GPU); C9 e TCL para o caminho crítico: arranque, login, Home, detalhe, reprodução e volta.
- **Quem executa:** Haiku roda a suíte; Neon escreve as linhas de matriz que faltam, com revisão do Claude; `teste-lg-webos` e `teste-android-tv` fazem o smoke.
- **Custo e tempo estimados:** cerca de 1 hora para a suíte, 4 a 6 horas para a matriz e 1 a 2 horas por aparelho no smoke.
- **Dependências:** F0 e o driver de teclas.

### F7 — Relatório único, gate final e automação por PR

- **Objetivo:** um documento com o veredito de cada tela em todas as frentes, fechado pelo gate final e repetido a cada PR.
- **Relatório:** criar `docs/fluxos/RELATORIO-BUILD-FINAL.md` e o JSON equivalente. Uma linha por estado do inventário, com o veredito de cada frente, o md5 da prancha e da captura, o SHA da build, o md5 da lib e o desvio de orçamento. No fim: contagem de aprovado e reprovado, a lista de P0 e P1 com o custo de cada correção e as decisões pendentes do dono.
- **Gate final:** `/impeccable` em subagente Sonnet que recebe só PNG, em pares tela × piloto, em pt, com no máximo cerca de 20 PNGs por passe. Só P0 e P1 bloqueiam. O parecer registra o md5 de cada PNG aprovado. O dono só vê essa versão. Qualquer mudança depois do gate reabre a rodada nas telas afetadas.
- **Automação a cada PR:**
  1. **Já existe:** o workflow `PR Portable Gates` roda `tools/run-gates.py`, que confere o gerador de tokens, a internacionalização, o hexadecimal no diff e os testes portáveis.
  2. **Novo, em todo PR, na IBM:** auditoria de literais no código inteiro, conferência da trilha de componentes, `estatica.py`, a suíte e a paridade mecânica só das telas alteradas. O script descobre as telas pelo arquivo modificado, a trilha de F2 e o inventário.
  3. **Novo, por lote:** o gate Sonnet nas telas alteradas.
  4. **Novo, por lote de merges ou diário:** desempenho na C9 contra a build de base e o arquivo de orçamentos.
  5. **Elo que falta:** não há executor de CI na IBM. São duas opções: um runner self-hosted do GitHub na `ibm-ephemeral`, ou uma sessão no T3 disparada por webhook. Nenhuma das duas guarda credencial no repositório.
- **Critério de aprovado:** o relatório tem veredito em 100% das linhas do inventário, com zero P0 e P1 abertos; os md5 registrados batem com os arquivos conferidos; o PR não entra no relatório como aprovado sem o gate para o mesmo md5.
- **Critério de reprovado:** linha sem veredito, P0 ou P1 aberto, ou md5 diferente do que foi conferido.
- **Máquina:** IBM para os itens 2 e 3; C9 para o item 4.
- **Quem executa:** Haiku nas checagens e no md5; Neon na conferência de código e paridade; subagente Sonnet no gate; Devin revisa e faz o merge dos PRs.
- **Custo e tempo estimados:** 4 a 6 horas de Neon para montar a automação; a rodada final do gate tem o custo de F1; cada PR gasta de 15 a 30 minutos na IBM.
- **Dependências:** F0 a F6.

## 3. Lacunas

1. **Telas sem mapa ou sem spec.** Os Fluxos 09 e 12 não têm `capture-map`. Os Fluxos 00, 01, 02, 09, 10, 11 e 12 e o hub não têm atlas de spec. O total exato de telas sem `[spec]` só sai depois de F0.
2. **Contratos antigos incompletos.** O índice de telas registra os controles do player e os estados de falha de stream como «a especificar em contrato».
3. **Sem ID de mestre no código.** O C não guarda a referência ao mestre da lib. A trilha de F2 precisa ser criada, e o comentário de cabeçalho no C é uma mudança de código.
4. **Sem comparador de prancha × app.** Não existe ferramenta de paridade com máscara e tolerância. Os diffs de vidro existentes comparam a build com ela mesma, em 3 e em 12 telas, com caminho fixo.
5. **Sem referência de blur com padrão.** Não há exportação do Pencil sobre um fundo de teste. Depende da sessão de desenho.
6. **Sem orçamento e sem roteiro de desempenho do redesign.** A lista de telas de `perf-compara.py` é de antes do redesign. Não há métrica de arranque a frio, de latência de entrada nem de memória.
7. **Sem base de desempenho completa.** Existem medições por lote (Biblioteca e Guia), não uma captura de base em todas as telas nas duas builds. A build de antes do redesign ainda não foi fixada.
8. **Sem TV Samsung fraca.** Não há aparelho Samsung com GPU fraca à mão. Os emuladores Tizen usam GPU NVIDIA e não representam o desempenho nem o vidro dessas TVs.
9. **Sem ferramenta de motion no repositório.** A captura de quadros e o driver de teclas da prova do Fluxo 06 são um patch privado. Não existe registro dos valores de animação por quadro.
10. **Sem automação visual ou de desempenho no CI.** O `pr-gates.yml` é estático. Não há runner na IBM.
11. **Idioma nos mapas.** O atlas do Fluxo 05 ainda traz `"locale": "en"`, e a regra atual é pt. Os mapas precisam ser regeridos antes de F1.
12. **Sem índice da versão vigente.** `review-exports/` tem milhares de PNGs de várias rodadas (8458 no Fluxo 08). Não há lista do PNG aprovado vigente por `specId`.
13. **Driver de teclas para webOS.** `perf-tv.sh` só automatiza o Android. A C9 é navegada à mão, o que enfraquece a repetibilidade da medição.

## 4. Decisões que precisam do dono

1. **Tolerâncias.** Ratificar, depois da calibração com o gabarito: ±2 px de geometria, 2/255 de cor, ±20% para blur e sombra e ±1 quadro no motion.
2. **Build de base.** Confirmar a tag `v2.0.8` como «antes do redesign», ou indicar outro commit.
3. **Orçamento por tela.** Ratificar os limites propostos em F5, com o piso de fps da C9.
4. **TVs fracas suportadas.** Dizer quais são e qual o piso de fps em cada uma. Hoje há registro de 22 a 29 fps na Home de uma Samsung 2019. Dizer também se há um aparelho Samsung fraco para teste.
5. **Patch de prova.** Autorizar a entrada de `motion-trace.py` e do sinalizador de diagnóstico no repositório, ou manter o patch privado.
6. **Telas sem `[spec]`.** Para cada tela que F0 apontar, escolher entre mandar desenhar a spec ou aceitar a tela sem prancha. Este plano não trata nenhuma das duas como automática.
7. **Referência de vidro.** Autorizar a sessão de desenho a exportar os mestres sobre o fundo de teste.
8. **Lista de instâncias da lib.** Escolher quem entrega a lista de instâncias e overrides dos componentes compartilhados para F2: a sessão de desenho, ou a sessão de gate abrindo o `.pen` só para leitura.
9. **Automação por PR.** Escolher entre runner self-hosted na IBM e sessão no T3 disparada por webhook, e aprovar o custo de máquina.
10. **Fecho da rodada.** Aprovar os custos de cada correção de P0 e P1, porque nenhuma correção, corte ou adiamento é automático.

## 5. Resumo

1. Oito frentes: F0 inventário, F1 paridade, F2 tokens e componentes, F3 materiais, F4 motion, F5 desempenho, F6 regressão e F7 relatório com gate.
2. F0 é a base: uma linha por tela, estado, material e `specId`, com 1044 entradas hoje em 11 fluxos e dois fluxos sem mapa.
3. F1 combina medida mecânica (Haiku), revisão por lote (Neon) e gate `/impeccable` (Sonnet, só PNG).
4. F2 usa o gerador de tokens que já existe e cria a auditoria de literais e a trilha por ID de mestre.
5. F3 mede blur, tinta, contorno e sombra na C9 com um fundo de teste, e o sólido contra o token.
6. F4 compara cada transição com a curva dos tokens, em ±1 quadro, nos modos normal e reduzido.
7. F5 roda o roteiro 2.1 na C9 e na TCL contra a build de base, com orçamento por tela.
8. F6 roda a suíte e uma matriz de navegação por controle remoto, com rajada e troca rápida.
9. F7 fecha um relatório único por md5 e repete as checagens a cada PR.
10. Total estimado: 3 a 5 dias de sessões, em grande parte na janela da C9 e nos passes do gate.
11. Lacunas principais: telas sem spec, sem comparador, sem base de desempenho completa, sem TV Samsung fraca, sem ferramenta de motion no repositório e sem CI visual.
12. Dez decisões do dono estão listadas acima. As que bloqueiam o início são a build de base (2) e as TVs fracas (4).
