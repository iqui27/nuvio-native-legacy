# Continuidade da integração 2.1

> Snapshot: inventário de PRs às 17:54 UTC; branches públicas de #978, #983 e #1008 conferidas até 17:58 UTC; atualizações dos responsáveis recebidas até 20:21 UTC em 2026-12-08. Atualize as referências antes de agir: a fila e os heads mudam durante o dia.

Este documento é um handoff público e curado, não uma exportação da memória do Bot. Ele registra decisões técnicas úteis, histórico público verificável e o estado conhecido do trabalho preservado. Não autoriza merge, release ou deploy.

## Repositório, base e limites

- Repositório canônico: [iqui27/nuvio-native-legacy](https://github.com/iqui27/nuvio-native-legacy).
- A fila da versão 2.1 tem como alvo `integracao/2.1`, não `master`.
- Base verificada: `6b21925d2f4845c570a674bac4d684d275d6588e`.
- A lista abaixo tinha 14 PRs abertas: 10 diretas para `integracao/2.1`, 3 empilhadas e 1 para `master`.
- Este handoff não inclui código privado, worktrees, anexos, capturas, logs, histórico de sessão, dados pessoais, contatos, endpoints internos ou credenciais. Os hashes de árvore fornecidos pelos responsáveis aparecem apenas como fingerprints de equivalência; nenhum conteúdo privado é anexado.

Se um trabalho ainda não está em um PR público, não suponha que outra conta ou sessão tenha acesso à cópia. Peça ao responsável um patch/diff sanitizado, com base e escopo identificados, pelo canal autorizado. Se não houver cópia autorizada, reconstrua somente a partir das referências públicas e rode novamente os testes pertinentes. Não transfira anexos privados para este repositório.

## Decisões e critérios a preservar

- `integracao/2.1` é a linha de integração. A presença de um PR, CI verde ou estado `MERGEABLE` não autoriza merge ou release; trate dependências uma por vez e confirme o estado atual antes de integrar.
- Separe PRs diretas de PRs empilhadas. Não trate uma PR empilhada como independente. Se a base da pilha já entrou em `integracao/2.1`, atualize primeiro o destino da PR dependente e só então avalie a atualização do branch.
- Para UI, foco, teclado, movimento ou shaders, a regra do repositório exige capturas `1920x1080` e revisão visual; movimento/shaders também exigem prova de frame-time em TV real. Uma execução desktop ou harness é preflight, não prova física.
- Identifique sempre a plataforma realmente testada. Não apresente resultado de emulador/harness como validação em dispositivo.
- Samsung Tizen usa o pacote nativo `.tpk`; o caminho `.wgt` é descontinuado e não deve voltar à fila.
- Preserve a cobertura das 29 línguas nas mudanças que alteram textos e rode os gates aplicáveis. Em `src/ajustes.c`, siga o contrato de cada entrada: tabelas por chave aceitam inserção no meio; entradas posicionais em `valor[]`/`CHAVE[]` são append-only. Não aplique uma regra global sem conferir o grupo e os testes.
- A [PR #978](https://github.com/iqui27/nuvio-native-legacy/pull/978) carrega um candidato que aceita `itens: []` como diário remoto vazio e mantém ausente, `null` e malformado como erro. Isso ainda não está na base atual: `src/diarionuvem.c` em `integracao/2.1` usa `js_array()` e rejeita o array vazio. Preserve e revalide o candidato antes de resolver conflitos; não afirme que já foi integrado.

## Decisões visuais, alternativas e lacunas

### Referências e decisões retidas

- **Baseline 2.0.8:** conservar qualidade de componentes e movimento enquanto se corrigem bugs; não preservar cada tela literalmente nem usar funcionalidade nova como motivo para trocar a gramática visual. Consulte [a auditoria de essência](reviews/essencia/AUDITORIA.md#L5-L18), [o plano de implementação](reviews/essencia/plano.md#L7-L9) e o baseline público [`87c8b8909`](https://github.com/iqui27/nuvio-native-legacy/commit/87c8b8909f0d605f1d8351147fe5afb9de233b8d).
- **Material e foco:** `design/glass-ilha` é a referência retida: vidro translúcido, luz e sombra curtas, sem aro dominante; foco por superfície/preenchimento/elevação. O acento dinâmico marca estado; selos de qualidade ficam brancos. Veja [a prancha Glass Ilha](../design/glass-ilha/glass-ilha.html) e [as notas de design 2.1](../design/2.1/NOTAS.md#L7-L15).
- **Fontes:** usar a folha compartilhada da 2.0.8 para todos os add-ons, incluindo AIOStreams: corpo de 820 px, ilha do relógio fora do player e ilha do player durante reprodução, grupos de qualidade, badges brancos, colunas de tamanho/provedor, marcador de reprodução, abas e foco. A restauração está descrita em [Sources island restoration](reviews/sources-island-restoration.md#L1-L6).
- **Detalhes:** reter correções/settings da 2.0.8, não seu layout; o layout é Detail 2.1. As ações diretas `Lista`/`More` e a abertura de partes da coleção permanecem. Referência: [integração de Detail](reviews/detalhe21-integration-merge.md).
- **PIN e continuar:** o PIN continua com quatro dígitos; o quarto valida sozinho e não há tecla OK. Isso retém comportamento, não o visual 2.0: perfil usa o cartão horizontal da Home na linguagem 2.1. Consulte [`src/perfilsel.c`](../src/perfilsel.c#L62-L71) e [`src/perfilsel.c` — PIN](../src/perfilsel.c#L149-L158).
- **Microcomportamento:** foi restaurada a expansão ordenada de “Assistir do começo” de #205, sem aprovar um redesign de tela; veja a [matriz pública de regressões](reviews/21-21-suiteassert1.md#L27-L40).

### Decisões visuais já integradas

- [#887](https://github.com/iqui27/nuvio-native-legacy/pull/887) está mergeada; a revisão visual não deixou impedimento concreto. A intenção de ocultar/desabilitar `Contorno do vidro` na TV ainda não tem decisão formal documentada.
- [#982](https://github.com/iqui27/nuvio-native-legacy/pull/982) foi aprovada visualmente em preview local usando Glass Ilha e a cadeia Sense já aprovada; não havia tela Sense 2.0 para comparação direta.
- [#972](https://github.com/iqui27/nuvio-native-legacy/pull/972) foi aprovada após conciliar hero/menu More com Sense. `Comparar`, `Mais assim` e `Não é para mim` coexistiram com a nova ordem/hero; o estouro do popover em 130% foi corrigido antes do merge.

### Alternativas descartadas ou substituídas

- `design/ilha` foi rejeitada; não reaproveitar seus conceitos em lugar de `design/glass-ilha` ([notas 2.1](../design/2.1/NOTAS.md#L13-L15)).
- O renderer AIO separado (`corpoAio`, largura condicional de 1336 px, bypass da ilha do relógio, cartão de escolha automática, linhas dobradas e rodapé próprio) foi removido em favor da folha compartilhada da 2.0.8 ([histórico da restauração](reviews/sources-island-restoration.md#L7-L21)).
- O aro/contorno não é a gramática padrão de foco; contorno pode continuar como preferência opcional em casos como poster.
- O grupo antigo de dois botões em Detail e a coleção como lista foram aposentados: ações diretas `Lista`/`More`, com partes abertas diretamente ([decisões de Detail](reviews/detalhe21-integration-merge.md)).
- O visual 2.0 de perfis/PIN e o mini-cartaz vertical de continuar foram substituídos pela linguagem 2.1 e cartão horizontal; o contrato comportamental do PIN continua ([`src/perfilsel.c`](../src/perfilsel.c#L62-L71)).

### Questões abertas e proveniência insuficiente

- **Detail:** não há decisão pública posterior sobre o fluxo completo `Vai tocar`/`Dá para pular`, ação explícita `Episódios` e episódios no primeiro viewport de [`titulo.html`](../design/2.1/titulo.html). Também não há contrato público sobre voltar dos episódios à ação principal ou à ação de origem.
- **Sense:** a revisão classificou o truncamento como estrutural: cartões fixos de 186 px deixam 166 px úteis; ficou como polish/P2. Não há decisão aprovada para largura adaptativa, redução de metadados ou prioridade de gênero.
- **Mockup 2.1:** continuam abertas as perguntas rail lateral versus barra superior, marcas A/R/C sempre versus só com “Pular” ligado, e nome bruto versus frase amigável na folha de Fontes ([notas 2.1](../design/2.1/NOTAS.md#L54-L66)). Busca/teclado e IME variam por plataforma; não há uma decisão visual única para todas as TVs.
- **Contorno na TV:** apesar da #887 mergeada, a intenção de ocultar/indisponibilizar `Contorno do vidro` continua sem decisão formal.
- Não existe diretório `design/2.0`. Para perfis/PIN, o que está versionado é [a captura `perfil-luz-depois.png`](../evidencias-205/perfil-luz-depois.png) e o código/histórico 2.0.8, não uma prancha completa 2.0. O mockup aprovado de Detail citado na revisão não está no repo público e seu caminho local não é publicado aqui.
- Parte das capturas/relatórios da revisão não está no repo público e não foi copiada. As conclusões acima não substituem prova visual pública; publique evidência equivalente por canal autorizado se ela for necessária.
- A aprovação visual anterior da cadeia Sense ([#875](https://github.com/iqui27/nuvio-native-legacy/pull/875), commit informado `886980624`) serviu de referência para #982, mas não há um dossiê público autocontido. `design/2.1` também não equivale automaticamente à aprovação do dono em todos os detalhes ([auditoria](reviews/essencia/AUDITORIA.md#L11-L14)).
- Nada neste handoff comprova TV física, GPU/tier real ou paridade com prancha Pencil; esses continuam sendo limites de evidência, não decisões visuais.

## Histórico público recente

O head atual já contém os seguintes marcos verificáveis no histórico de `integracao/2.1`:

- [PR #993](https://github.com/iqui27/nuvio-native-legacy/pull/993), merge em `07c6998bc`.
- [PR #1013](https://github.com/iqui27/nuvio-native-legacy/pull/1013), merge em `dcdfa2f72`.
- [PR #1017](https://github.com/iqui27/nuvio-native-legacy/pull/1017), merge em `2ce0560e9`.
- [PR #1018](https://github.com/iqui27/nuvio-native-legacy/pull/1018), merge em `412b58113`.
- [PR #1005](https://github.com/iqui27/nuvio-native-legacy/pull/1005), merge em `6b21925d2`.

Assim, o trabalho já integrado em #1005/#1018 deve ser retomado a partir da base pública atual, não de uma cópia privada antiga. Isso não implica que a 2.1 esteja pronta para release.

## Fila pública no snapshot

| PR | Base → head | Estado para continuidade |
|---|---|---|
| [#1020](https://github.com/iqui27/nuvio-native-legacy/pull/1020) | `integracao/2.1` → `devin/1796750781-android-stereo-downmix` | Downmix Android opt-in; commit informado `764fc59c2`. O responsável reportou três achados corrigidos e CI 3/3 verde; não houve validação Android nem merge. |
| [#1019](https://github.com/iqui27/nuvio-native-legacy/pull/1019) | `integracao/2.1` → `devin/1796747607-android-frame-skip` | Frame skip já está publicado nesta PR, commit `465ed4fff`; não abrir uma PR duplicada. Teste de módulo e CI 2/2 passaram; falta FPS em Android físico. |
| [#1016](https://github.com/iqui27/nuvio-native-legacy/pull/1016) | `integracao/2.1` → `feat/video-apple-avplayer` | Backend AVPlayer isolado por `NV_APPLE_AVPLAYER`. PR aberta; a revisão mais recente lista cinco achados potenciais. Manter com o responsável e revisar o estado antes de qualquer decisão. |
| [#1015](https://github.com/iqui27/nuvio-native-legacy/pull/1015) | `integracao/2.1` → `feat/tizen-toolchain-gcc14-sdb` | Toolchain Tizen GCC 14/SDB. CI 2/2 passou; a revisão mais recente lista quatro achados potenciais. O caminho de prova está com o responsável; isso não é autorização de merge ou release. |
| [#1008](https://github.com/iqui27/nuvio-native-legacy/pull/1008) | `lote/fluxo06-1-fechamento` → `lote/fluxo06-2-tv` | Biblioteca/Listas/Watchlist. Continua bloqueada e conflitada, embora a PR de base #1005 já tenha sido integrada. O destino final é `integracao/2.1`; atualizar primeiro a base da PR e reavaliar o diff. Aceite de compartilhamento/opções e prova de TV ainda não estão completos. |
| [#988](https://github.com/iqui27/nuvio-native-legacy/pull/988) | `integracao/2.1` → `claude/prova-musickit-41bf01` | Prova técnica de Apple Music/MusicKit; permanece draft. Não tratar como integração de produto ou release. |
| [#983](https://github.com/iqui27/nuvio-native-legacy/pull/983) | `integracao/2.1` → `lote/fluxo05-1-guia-dock` | Guia em dock. A correção de Recentes foi publicada em [bcee9bf](https://github.com/iqui27/nuvio-native-legacy/commit/bcee9bf93741b0a6f818202f37ba7f5e48ad87bd); o responsável reportou 7/7 testes dirigidos e 8/8 locais, e a revisão desse SHA concluiu. Isso não resolveu os outros cinco apontamentos; não marcar a PR inteira como encerrada. |
| [#980](https://github.com/iqui27/nuvio-native-legacy/pull/980) | `devin/1796360591-home-rollback-overlap` → `devin/1796401171-home-compat16` | Compatibilidade do 16º pin da Home; PR empilhada e ainda aberta. #937 e #980 mantêm deltas úteis não integrados; consulte os resultados e limites abaixo. Não inferir perda de dados gravados nem compatibilidade legada completa. |
| [#978](https://github.com/iqui27/nuvio-native-legacy/pull/978) | `integracao/2.1` → `resolve/pr942-perfil-base` | Perfil base; head público observado `7477c22bc`, enquanto o texto da PR e os resultados nele registrados ainda citam `d458fb586`. Não use esses resultados como prova do head atual sem revalidação. |
| [#952](https://github.com/iqui27/nuvio-native-legacy/pull/952) | `integracao/2.1` → `devin/dts-receiver-probe` | Sondagem de receiver para IEC; decidir e validar junto da #948. Prova com receiver físico permanece separada dos testes sintéticos. |
| [#948](https://github.com/iqui27/nuvio-native-legacy/pull/948) | `integracao/2.1` → `devin/dts-native-dv-interaction` | Preservação do DTS nativo com Dolby Vision; cadeia com #952, não uma decisão independente. |
| [#937](https://github.com/iqui27/nuvio-native-legacy/pull/937) | `ux21/bloco-03-sidebar-home-colecoes` → `devin/1796083637-877-home-integracao` | Migração e preferências dos pins da Home; PR empilhada. A evidência local de composição não substitui a validação do head público atual. |
| [#871](https://github.com/iqui27/nuvio-native-legacy/pull/871) | `integracao/2.1` → `claude/project-thread-0yu6xy` | Porte 2.0.9 em oito lotes. Existem simulações/provas locais na memória compartilhada, mas não equivalem a A/B em Android físico; não importar patches privados sem cópia autorizada. |
| [#749](https://github.com/iqui27/nuvio-native-legacy/pull/749) | `master` → `buffer-dts-dv-test-2.0.8` | Fora da fila de integração 2.1; não rebasear ou misturar sem solicitação explícita. |

### Resultado mais recente de Biblioteca/Home

Status informado pelo responsável em 2026-12-08, sem repetir os testes nesta sessão: desktop offline confirmou pôster/lista e foco entre listas fixadas; D-pad no layout TV foi exercitado apenas no harness; a Watchlist do Trakt na TV continua sem validação. Os dois últimos pontos não podem ser tratados como aceitação física.

### Reconstrução de Listas para #1008 — receita e reprodução reportada

- **Base exata:** `6b21925d2f4845c570a674bac4d684d275d6588e` (`integracao/2.1`); ela já contém a versão final da #1005. Não reaplique o lote antigo da #1005.
- **Entradas públicas:** commit de implementação [51db6c4e3](https://github.com/iqui27/nuvio-native-legacy/commit/51db6c4e392988a6380eb1a78f774d4a682eacb5) e commit de testes [62c5a5a46](https://github.com/iqui27/nuvio-native-legacy/commit/62c5a5a46675b0b25d0120fb10a71dd428129b06), ambos da branch pública da [#1008](https://github.com/iqui27/nuvio-native-legacy/pull/1008). Os oito mosaicos são públicos em [`deploy/app/art/listas/`](https://github.com/iqui27/nuvio-native-legacy/tree/62c5a5a46675b0b25d0120fb10a71dd428129b06/deploy/app/art/listas); não dependem de anexos privados.
- Enquanto esses commits públicos permanecerem acessíveis, a implementação/testes públicos, os mosaicos e as resoluções manuais abaixo bastam para reconstruir conteúdo funcional equivalente. Se refs públicas forem removidas, peça ao responsável uma cópia autorizada; não presuma acesso a patches de outra conta.
- **Ordem de reconstrução:** criar uma branch a partir da base exata e aplicar o commit público de implementação. Conflitos são esperados; resolver manualmente, sem escolher um lado inteiro:
  1. Em `src/biblioteca.c`, preservar primeiro a abertura do menu de contexto de Listas por `SDLK_MENU`/`SDLK_APPLICATION`, depois a fila de setas upstream durante o morph (`vistaTipo == 2`).
  2. No desenho, manter primeiro o early return do skeleton da Watchlist (`bibWatchlistCarregando()` → `desenhaWatchlistEsqueleto()`); depois, para o caminho que continua, preservar a preparação upstream de `morphTex`/`morphAspecto`.
  3. Manter `desenhaMorph()` e `if (!morphOk) morphAtivo = 0;` antes de restaurar `gfx_opacidade_grupo = opacidade`; os dois lados do conflito são necessários.
  4. Em `src/listas.c`, no reset de `lst_esquecer()`, preservar o loop upstream que zera `tabs[i]` e mantém/incrementa `geracao`; em seguida zerar `nListasServidor` e definir `servidorTab = -1`; depois executar os resets comuns (`fonteAtual`, `trilhasN`, `previaLimparTravado()` e demais estado).
  5. Nos arquivos de idioma, inserir `%d lista` e `%d listas` imediatamente antes de `%d meses`, preservando a tradução preenchida que vem da base; manter todas as 29 línguas.
- Após concluir o primeiro cherry-pick, aplicar o commit público de testes; a receita indica que ele deve aplicar limpo. Atualizar também a chamada do harness `tests/bibfonte_discovery.c` para passar o terceiro argumento `0` a `listaBuscar("watchlist", &kept, 0)`, pois a assinatura da busca mudou. Esse ajuste de harness não está na PR pública.
- **Equivalência:** a árvore esperada fornecida para a composição é `9b2746d0b206b7128b1d6b3a68597d3e834970c2`. Depois de concluir e commitar a reconstrução, comparar `git rev-parse 'HEAD^{tree}'` com esse valor; commits cherry-picked podem ter SHAs diferentes. Antes do commit, `git write-tree` calcula somente a árvore do índice preparado, não do worktree: confira `git status`, `git diff` e `git diff --cached`, e prepare apenas os arquivos pretendidos antes de usar seu resultado.
- A receita veio de uma referência técnica privada, mas a referência, URLs, patches e SHAs de commits privados não foram copiados. O responsável informa que a repetiu em um repositório novo usando somente a base pública [`6b21925d2`](https://github.com/iqui27/nuvio-native-legacy/commit/6b21925d2f4845c570a674bac4d684d275d6588e), os commits públicos de implementação [`51db6c4e3`](https://github.com/iqui27/nuvio-native-legacy/commit/51db6c4e392988a6380eb1a78f774d4a682eacb5) e testes [`62c5a5a46`](https://github.com/iqui27/nuvio-native-legacy/commit/62c5a5a46675b0b25d0120fb10a71dd428129b06), e a receita acima. O registro do comando reporta a árvore final `9b2746d0b206b7128b1d6b3a68597d3e834970c2`, idêntica à esperada, worktree limpa e `git diff --check` limpo. Nenhum patch ou commit privado foi usado; não houve novos testes nem hardware. Esta sessão não repetiu a reconstrução nem inspecionou o registro.

## Estado público e validação pendente

- **Home — candidato anterior:** o registro da fila descreve um candidato baseado em `412b58113` (agora ancestral da base pública atual): 11 casos falhavam na base e passaram no candidato, com Home Kit 40/40 e 21 gates aprovados. Não foi reexecutado aqui e não deve ser confundido com o resultado final abaixo.
- **Home — candidato privado anterior, informado pelo responsável:** base exata `6b21925d2f4845c570a674bac4d684d275d6588e`; árvore privada do candidato de pins `1f6b1b2763f945c454bb955ad7af909bebcc204c` (fingerprint, não commit público). Foram reportados 17/17 casos focados passando contra 3/17 na base, Home Kit aprovada e 21/21 gates aprovados. Esses números pertencem ao candidato privado anterior e não foram repetidos nesta sessão. O fingerprint não foi comparado com a árvore da referência pública abaixo. O leitor anterior só reconhecia o 16º pin quando todos eram locais e sem ambiguidade; não afirmar perda de dados gravados nem compatibilidade legada completa.
- **Home — referência pública dos pins:** a [PR #1022](https://github.com/iqui27/nuvio-native-legacy/pull/1022) está aberta e sem merge, sobre a base `6b21925d2f4845c570a674bac4d684d275d6588e`, com o commit [`05a75ae`](https://github.com/iqui27/nuvio-native-legacy/commit/05a75ae8f2cd21e91424c011c950ca6c6c1d9412). O diff contém o código dos pins e seus testes, sem arquivos de idioma; a PR reporta `PASS=21 WARN=0 SKIP=0 FAIL=0`, incluindo `tests/homekit_app.sh`. O próprio PR informa que não houve teste em TV. No snapshot desta atualização, o gate portátil e GitGuardian passaram; Devin Review estava pendente. As PRs #937 e #980 continuam separadas e abertas. O bundle e o patch isolado das 28 traduções permanecem privados e não foram publicados.
- **Reconstrução dos pins:** o código agora é recuperável pela ref pública da #1022 sobre a base exata; não é necessário obter um patch privado para acessar essa implementação. O bundle e as traduções continuam separados e privados. O fingerprint privado acima não foi equiparado à árvore pública nesta sessão. `git write-tree` calcula a árvore do índice preparado, não do worktree; inspecione as diferenças e prepare explicitamente todos os arquivos pretendidos antes de comparar fingerprints. Esta sessão não repetiu a reconstrução nem os gates.
- **Guia — `Rever`/DVR, correção pública:** a [PR #983](https://github.com/iqui27/nuvio-native-legacy/pull/983) contém o commit [`b0c848c`](https://github.com/iqui27/nuvio-native-legacy/commit/b0c848c14e228a2f8350b21ae1eed2f14f96e145), filho direto do head público [`bcee9bf`](https://github.com/iqui27/nuvio-native-legacy/commit/bcee9bf93741b0a6f818202f37ba7f5e48ad87bd), que corrigiu Recentes. O commit adiciona a proteção em `src/guiav5ui.c` e os testes `tests/guiav5_dvr_scope.c`/`.sh`. Sem a proteção, confirmar um programa passado cancelava o agendamento seguinte; com ela, o próximo agendamento é preservado. Selecionar um programa futuro ainda permite cancelar e agendar antes e depois da proteção. O responsável informa que os testes de macOS e DVR offline passaram; o fixture usa dados sintéticos, sem contas, rede ou gravações reais, e esta sessão não repetiu os testes. A PR segue aberta e sem merge; no snapshot, o gate portátil e GitGuardian passaram e Devin Review estava pendente. Não há validação em TV física informada; os cinco outros achados de revisão do Guia continuam fora do escopo desse commit.
- **Apple/faixas e legendas, Tizen e Perfis:** os responsáveis estão conduzindo os respectivos trabalhos. Onde houver patch fora das PRs públicas, peça base, diff sanitizado e lacunas de validação ao responsável; não trate as PRs públicas relacionadas como substituto automático desse conteúdo.
- **Perfis:** evidências privadas foram produzidas em um head anterior ao atual; não reutilizá-las sem revalidação.

### Estado dos insumos

As decisões visuais e a receita de reconstrução de Listas recebidas dos responsáveis foram incorporadas acima e conferidas contra as referências públicas disponíveis no checkout. Não há patch, URL de anexo ou evidência privada anexada; o responsável relata ter repetido a reconstrução pública de #1008 e confirmado a árvore esperada, mas esta sessão não repetiu nem inspecionou o registro. A comparação do fingerprint privado da Home também não foi repetida aqui. As verificações locais reportadas para #1022, #983 e #1008 são atribuídas aos responsáveis, não a esta sessão. As questões de design e as lacunas de validação continuam abertas conforme listadas acima; este documento não autoriza merge ou release.

## Próxima retomada segura

1. Atualize a base e a lista de PRs abertas antes de tomar decisões; use `6b21925d2` apenas como referência deste snapshot.
2. Mantenha este handoff atualizado quando houver nova evidência autorizada; não inclua anexos nem patches privados.
3. Não duplique as frentes já atribuídas. Para cópias não publicadas, solicite um diff sanitizado pelo canal autorizado ou reconstrua a partir de referências públicas.
4. Trate #1008 como dependente da base #1005 já integrada; confirme e atualize seu destino antes de qualquer refresh da pilha.
5. Só encerre uma pendência física com evidência no dispositivo/plataforma exigidos. Não inferir merge, release ou deploy a partir de CI verde ou deste handoff.
