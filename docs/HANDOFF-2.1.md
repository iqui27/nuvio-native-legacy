# Continuidade da integração 2.1

> Snapshot: inventário de PRs às 17:49 UTC, branch pública de #978 atualizada às 17:53 UTC e atualizações dos responsáveis recebidas até 17:54 UTC em 2026-12-08. Atualize as referências antes de agir: a fila e os heads mudam durante o dia.

Este documento é um handoff público e curado, não uma exportação da memória do Bot. Ele registra decisões técnicas úteis, histórico público verificável e o estado conhecido do trabalho preservado. Não autoriza merge, release ou deploy.

## Repositório, base e limites

- Repositório canônico: [iqui27/nuvio-native-legacy](https://github.com/iqui27/nuvio-native-legacy).
- A fila da versão 2.1 tem como alvo `integracao/2.1`, não `master`.
- Base verificada: `6b21925d2f4845c570a674bac4d684d275d6588e`.
- A lista abaixo tinha 14 PRs abertas: 10 diretas para `integracao/2.1`, 3 empilhadas e 1 para `master`.
- Este handoff não inclui código privado, worktrees, anexos, capturas, logs, histórico de sessão, dados pessoais, contatos, endpoints internos ou credenciais.

Se um trabalho ainda não está em um PR público, não suponha que outra conta ou sessão tenha acesso à cópia. Peça ao responsável um patch/diff sanitizado, com base e escopo identificados, pelo canal autorizado. Se não houver cópia autorizada, reconstrua somente a partir das referências públicas e rode novamente os testes pertinentes. Não transfira anexos privados para este repositório.

## Decisões e critérios a preservar

- `integracao/2.1` é a linha de integração. A presença de um PR, CI verde ou estado `MERGEABLE` não autoriza merge ou release; trate dependências uma por vez e confirme o estado atual antes de integrar.
- Separe PRs diretas de PRs empilhadas. Não trate uma PR empilhada como independente. Se a base da pilha já entrou em `integracao/2.1`, atualize primeiro o destino da PR dependente e só então avalie a atualização do branch.
- Para UI, foco, teclado, movimento ou shaders, a regra do repositório exige capturas `1920x1080` e revisão visual; movimento/shaders também exigem prova de frame-time em TV real. Uma execução desktop ou harness é preflight, não prova física.
- Identifique sempre a plataforma realmente testada. Não apresente resultado de emulador/harness como validação em dispositivo.
- Samsung Tizen usa o pacote nativo `.tpk`; o caminho `.wgt` é descontinuado e não deve voltar à fila.
- Preserve a cobertura das 29 línguas nas mudanças que alteram textos e rode os gates aplicáveis. Em `src/ajustes.c`, siga o contrato de cada entrada: tabelas por chave aceitam inserção no meio; entradas posicionais em `valor[]`/`CHAVE[]` são append-only. Não aplique uma regra global sem conferir o grupo e os testes.
- A [PR #978](https://github.com/iqui27/nuvio-native-legacy/pull/978) carrega um candidato que aceita `itens: []` como diário remoto vazio e mantém ausente, `null` e malformado como erro. Isso ainda não está na base atual: `src/diarionuvem.c` em `integracao/2.1` usa `js_array()` e rejeita o array vazio. Preserve e revalide o candidato antes de resolver conflitos; não afirme que já foi integrado.

### Referências de design — complemento pendente

A revisão visual está identificando as referências e decisões aprovadas para a continuação. Não tentamos inferi-las de anexos ou notas antigas; inserir o resumo validado nesta mesma PR quando for recebido.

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
| [#983](https://github.com/iqui27/nuvio-native-legacy/pull/983) | `integracao/2.1` → `lote/fluxo05-1-guia-dock` | Guia em dock; revisão visual e frame-time de TV continuam sendo gates distintos. Achado informado pelo responsável: no commit `b3c0f49c`, o filtro Recentes pode reordenar o canal selecionado e alterar a prévia. A correção está em curso; não marcar como resolvido. |
| [#980](https://github.com/iqui27/nuvio-native-legacy/pull/980) | `devin/1796360591-home-rollback-overlap` → `devin/1796401171-home-compat16` | Compatibilidade do 16º pin da Home; PR empilhada. O responsável reporta que o leitor atual recarrega 16 pins; o legado só reconhecia o 16º quando todos eram locais e sem ambiguidade, não em perfis mistos/ambíguos. Não inferir perda de dados gravados nem compatibilidade legada completa. Home passou; gates gerais do candidato seguem em andamento. |
| [#978](https://github.com/iqui27/nuvio-native-legacy/pull/978) | `integracao/2.1` → `resolve/pr942-perfil-base` | Perfil base; head público observado `7477c22bc`, enquanto o texto da PR e os resultados nele registrados ainda citam `d458fb586`. Não use esses resultados como prova do head atual sem revalidação. |
| [#952](https://github.com/iqui27/nuvio-native-legacy/pull/952) | `integracao/2.1` → `devin/dts-receiver-probe` | Sondagem de receiver para IEC; decidir e validar junto da #948. Prova com receiver físico permanece separada dos testes sintéticos. |
| [#948](https://github.com/iqui27/nuvio-native-legacy/pull/948) | `integracao/2.1` → `devin/dts-native-dv-interaction` | Preservação do DTS nativo com Dolby Vision; cadeia com #952, não uma decisão independente. |
| [#937](https://github.com/iqui27/nuvio-native-legacy/pull/937) | `ux21/bloco-03-sidebar-home-colecoes` → `devin/1796083637-877-home-integracao` | Migração e preferências dos pins da Home; PR empilhada. A evidência local de composição não substitui a validação do head público atual. |
| [#871](https://github.com/iqui27/nuvio-native-legacy/pull/871) | `integracao/2.1` → `claude/project-thread-0yu6xy` | Porte 2.0.9 em oito lotes. Existem simulações/provas locais na memória compartilhada, mas não equivalem a A/B em Android físico; não importar patches privados sem cópia autorizada. |
| [#749](https://github.com/iqui27/nuvio-native-legacy/pull/749) | `master` → `buffer-dts-dv-test-2.0.8` | Fora da fila de integração 2.1; não rebasear ou misturar sem solicitação explícita. |

### Resultado mais recente de Biblioteca/Home

Status informado pelo responsável em 2026-12-08, sem repetir os testes nesta sessão: desktop offline confirmou pôster/lista e foco entre listas fixadas; D-pad no layout TV foi exercitado apenas no harness; a Watchlist do Trakt na TV continua sem validação. Os dois últimos pontos não podem ser tratados como aceitação física.

## Trabalho local ainda não publicado

- **Home — candidato anterior:** o registro da fila descreve um candidato baseado em `412b58113` (agora ancestral da base pública atual): 11 casos falhavam na base e passaram no candidato, com Home Kit 40/40 e 21 gates aprovados. Não foi reexecutado aqui e não deve ser confundido com a candidata atual.
- **Home — resultado mais recente informado pelo responsável:** o leitor atual recarregou 16 pins. O leitor anterior só reconhecia o 16º quando os 16 eram locais e sem ambiguidade; em perfis mistos ou ambíguos, não o reconhecia. A suíte da Home passou, mas os gates gerais da candidata continuam em andamento. Não afirmar perda dos dados gravados nem compatibilidade legada completa. O patch/capturas não foram copiados; peça um diff sanitizado com base/head ou reconstrua a partir das PRs públicas #937/#980 e rode os gates contra a base atual. D-pad em dispositivo e Watchlist Trakt na TV seguem sem validação.
- **Biblioteca/Listas:** a PR pública #1005 já entrou; a PR #1008 permanece bloqueada e empilhada. O responsável está levantando os deltas locais e o caminho de recuperação de Listas. Esse complemento será adicionado aqui quando chegar; não copiar nem reconstruir em paralelo.
- **Apple/faixas e legendas, Tizen e Perfis:** os responsáveis estão conduzindo os respectivos trabalhos. Onde houver patch fora das PRs públicas, peça base, diff sanitizado e lacunas de validação ao responsável; não trate as PRs públicas relacionadas como substituto automático desse conteúdo.
- **Perfis:** evidências privadas foram produzidas em um head anterior ao atual; não reutilizá-las sem revalidação.

### Insumos aguardados para completar este handoff

1. Referências e decisões de design consolidadas pela revisão visual.
2. Deltas privados da Biblioteca e caminho autorizado de recuperação de Listas.

Esses dois itens serão incorporados nesta mesma PR. Até lá, as lacunas ficam explícitas; não há merge ou release autorizado por este documento.

## Próxima retomada segura

1. Atualize a base e a lista de PRs abertas antes de tomar decisões; use `6b21925d2` apenas como referência deste snapshot.
2. Incorpore os dois insumos pendentes nesta PR e mantenha o resumo sem anexos ou código privado.
3. Não duplique as frentes já atribuídas. Para cópias não publicadas, solicite um diff sanitizado pelo canal autorizado ou reconstrua a partir de referências públicas.
4. Trate #1008 como dependente da base #1005 já integrada; confirme e atualize seu destino antes de qualquer refresh da pilha.
5. Só encerre uma pendência física com evidência no dispositivo/plataforma exigidos. Não inferir merge, release ou deploy a partir de CI verde ou deste handoff.
