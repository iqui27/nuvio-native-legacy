# Handoff da força-tarefa — Nuvio 2.1

Documento de continuidade para outra conta/agente continuar sem depender do chat anterior. Base verificada por `git fetch` e `git ls-remote` em 16/12/2026: `integracao/2.1` em **`a48b9a54aad0c860a141bfff6461d2dd01e6363b`**. O estado das issues foi conferido individualmente no GitHub; os commits das PRs foram conferidos no `git log --first-parent` da ponta acima.

> Atualização de continuidade (16/12/2026): desde a auditoria acima, `integracao/2.1` avançou para **`1fb2fcf0932c0e1d4975c25307e3fe68afa2ab42`** com a PR [#1118](https://github.com/iqui27/nuvio-native-legacy/pull/1118) integrada por merge commit. A linha atual já inclui Fluxo 09/Companion, Fluxo 06/Biblioteca, Hub AIOStreams, os reparos de Detail/Extras/vistoep e o Fluxo 07 (Perfil, Diário, Jornadas, Conquistas, Social/Juntos e Gestão de Perfis). A PR #1118 também corrigiu dois achados de revisão: filme em partes só conclui na última parte e a aba Buscar não reutiliza pessoas de outra aba. Esta nota registra a continuidade operacional; ela não revalida o inventário de issues nem substitui uma auditoria completa da nova ponta.


> Atualização de continuidade (16/12/2026, fim de tarde): a PR [#1181](https://github.com/iqui27/nuvio-native-legacy/pull/1181) foi integrada (`b871718ef`) com a retransmissão do TS contínuo de Live TV pelo proxy e reconexão interna (#302), mais o stub fraco Mach-O de `roteiro_sem_rede` em `src/rede.c` que reativou as bancadas host no macOS (incluindo `tests/dts_tpk_servidor.sh`). Evidência comentada nas issues #302, #736 e #648, separando host de emulador/TV; as três permanecem abertas por dependerem de validação em dispositivo.

## Resumo executivo

- O recorte desta rodada tem **149 issues triadas**: as 147 ainda abertas depois dos 6 encerramentos anteriores (#697, #756, #789, #843, #870, #1096) mais as novas #1124 e #1125.
- Nesta rodada, **5 issues foram fechadas com autorização**: #748, #787, #703, #915 e #777. Restam **144 abertas**.
- As **26 PRs #1145–#1172 listadas abaixo estão integradas** na ponta `a48b9a54a`. Nem todas entraram por merge commit: a verificação do primeiro pai encontrou entrada direta/fast-forward em #1157, #1158, #1159, #1162, #1164, #1167, #1168, #1170 e #1171.
- A auditoria P1–P4 está fechada no sentido de triagem: toda issue aberta tem classificação primária **(a)**, **(b)** ou **(c)** no inventário. Isso não significa correção concluída nem autorização de fechamento.
- Não há autorização para release, deploy, instalação em TV ou declaração de correção baseada apenas em bancada.
- Este documento não contém segredos, tokens, credenciais, dados pessoais, códigos de log nem dependência de patches privados.

## Atualização 16/12 — PR #1106 (Home 2.1)

- A branch `ui/codigo-direto` foi atualizada por merge sobre `origin/integracao/2.1` `c56c43c4f`, depois das integrações #1120/#1138/#1175. O conflito estrutural do consentimento foi resolvido a favor da consolidação mais nova do Fluxo 09; a Home/Sense 2.1 preservou o redesign da PR e recebeu o overlay de erro/confirmação da base.
- A varredura i18n diferencial ficou em zero; as 30 tabelas foram sincronizadas (`13209 entradas x 30 idiomas`), com inglês e árabe preenchidos nas novas linhas da PR.
- Validação local nesta etapa: `tests/sense_mixes_farol.sh` com `SANITIZE=1` passou; compilação estrita dos objetos Sense passou; `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` terminou `PASS=7 WARN=1 SKIP=0 FAIL=0` (o WARN é o audit hexadecimal já esperado do diff visual).
- A branch foi atualizada de novo por merge sobre `origin/integracao/2.1` `85b0fa0fb` e depois `02cca6de0`, absorvendo o Fluxo 06/Biblioteca e o Hub AIOStreams sem perder o visual aprovado da Home 2.1. No Dock, a integração combina a geometria/altura dinâmica e o movimento B0-M1.3 da base com o material e a composição da prancha; o menu “Mais” interno do Fluxo 06 ficou funcional.
- As 30 tabelas i18n foram sincronizadas novamente (`13502 entradas x 30 idiomas`), incluindo as linhas novas do Hub AIOStreams. O contrato estático de navegação foi ajustado para a composição dinâmica aprovada da Home 2.1.
- Validação local da integração nova: `tests/f06_b7_salvos.sh`, `tests/f06_core.sh`, `tests/f06_b6_ctx.sh`, `tests/nav21_contract.py` e `tests/sense_mixes_farol.sh` com `SANITIZE=1` passaram; `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` terminou `PASS=7 WARN=1 SKIP=0 FAIL=0` sobre `02cca6de0` (o WARN continua sendo o audit hexadecimal esperado do diff visual).
- O gate separado `tools/tokens/check-diff-cores.py` foi fechado sem alterar cores: as cores fixas novas passaram a tokens `NV_C_*` gerados em `src/nv_tokens.h`; bytes isolados usados em interpolação/condicionais passaram pela conversão explícita `GFX_HEXBYTE_F`. `tests/f06_b7_salvos.sh`, `tests/nav21_contract.py`, `tests/sense_mixes_farol.sh` com `SANITIZE=1`, `gen-nv-tokens.py --check`, `check-diff-cores.py` e os gates portáteis completos passaram depois dessa tokenização.
- A base avançou para `40914bb33` com o Fluxo 07 antes do merge; a branch absorveu esse pacote por merge limpo, mantendo a tokenização e os achados anteriores fechados. A validação pós-Fluxo 07 está registrada no commit de integração/CI da PR.

## Leitura obrigatória antes de trabalhar

1. `.devin/rules/integracao-21.md` e `REVIEW.md`.
2. Arquivos reservados do T3: `src/app.c`, `src/home*.c`, `src/detail.c`, `src/ilha*.c`, `src/streams.c`. Não editar sem aviso/coordenação; se a correção exigir um deles, trazer diagnóstico + patch proposto em vez de abrir PR.
3. UI, foco, input, animação, shader e layout exigem revisão visual externa com capturas 1920×1080; motion/boot shader também exige prova de FPS em TV real.
4. Samsung `.wgt` está permanentemente descontinuado. Samsung suportada é `.tpk` nativo (`NV_TPK`/`NV_TPK40`). Não manter nem investigar caminho `.wgt`.
5. IA roda no worker existente, por API assíncrona, sem inferência na TV e sem bloquear o início da reprodução.
6. Separar sempre bancada host, emulador e hardware físico. Host não é prova de TV.

## Issues fechadas com autorização nesta rodada

| Issue | Estado verificado | Motivo registrado |
|---|---|---|
| [#748](https://github.com/iqui27/nuvio-native-legacy/issues/748) | closed em 2026-12-16 02:34:25Z | Relato exclusivo Samsung `.wgt`; fechada como fora de escopo por `.wgt` descontinuado, convidando novo relato em `.tpk` com coleção/addon e log novos. |
| [#787](https://github.com/iqui27/nuvio-native-legacy/issues/787) | closed em 2026-12-16 02:34:26Z | Relato exclusivo `.wgt`; fechada como fora de escopo por `.wgt` descontinuado, convidando novo relato em `.tpk` se a temporada continuar truncada. |
| [#703](https://github.com/iqui27/nuvio-native-legacy/issues/703) | closed em 2026-12-16 02:34:27Z | Relato exclusivo `.wgt`; fechada como fora de escopo por `.wgt` descontinuado, convidando novo relato em `.tpk` se persistir tela preta com áudio. |
| [#777](https://github.com/iqui27/nuvio-native-legacy/issues/777) | closed em 2026-12-16 02:47:20Z | Preferência regional `es-419` x `es-ES` implementada e comentada como resolvida na 2.1, com fallback neutro e lógica equivalente para `pt-BR`/`pt-PT` verificada em host. |
| [#915](https://github.com/iqui27/nuvio-native-legacy/issues/915) | closed em 2026-12-16 04:09:06Z | Relato exclusivo `.wgt`; fechada como fora de escopo por `.wgt` descontinuado, convidando novo relato em `.tpk`. |

## PRs integradas nesta rodada

Coluna **integração** é o commit real encontrado no primeiro pai de `integracao/2.1`; coluna **head** é o head verificado da PR. Para merges normais, o head é o segundo pai do merge. Para `ff/direto`, o commit ficou diretamente alcançável na branch; em #1171 a entrada foi uma série de 7 commits terminando em `a48b9a54a`.

| PR | Integração | Head da PR | Forma | O que corrigiu ou reativou |
|---|---|---|---|---|
| [#1145](https://github.com/iqui27/nuvio-native-legacy/pull/1145) | `7ff5b2ffb` | `a2c95f5d3` | merge | Android informa seek recusado/não buscável ao núcleo e protege retomada/progresso (#713). |
| [#1146](https://github.com/iqui27/nuvio-native-legacy/pull/1146) | `134c8131a` | `8dde6692f` | merge | Preserva IDs longos de episódio e apelidos em stream/sync/mixes; corrige regressão da #1132 (#851). |
| [#1147](https://github.com/iqui27/nuvio-native-legacy/pull/1147) | `df02372a0` | `4f01d78a1` | merge | Implementa remoção real de texto SDH em SRT/VTT/ASS quando a preferência está ligada (#743). |
| [#1148](https://github.com/iqui27/nuvio-native-legacy/pull/1148) | `d9e78685b` | `95a7cf25c` | merge | Aceita fontes YouTube-only por `ytId`/`externalUrl` canônico e entrega ao app externo fora de Assistir Juntos (#805). |
| [#1149](https://github.com/iqui27/nuvio-native-legacy/pull/1149) | `ee4f3de7f` | `423fe4aa0` | merge | Reativa regressões host de arranque TPK, descarte de plugins e fontes/AIOStreams (#684/#769/#691). |
| [#1150](https://github.com/iqui27/nuvio-native-legacy/pull/1150) | `716644fb8` | `738b65ebe` | merge | Envia `x-imdb-client-name: nuvio` na GraphQL do IMDb e restaura trailers IMDb no Android (#844). |
| [#1151](https://github.com/iqui27/nuvio-native-legacy/pull/1151) | `41bac94b0` | `ff1159b26` | merge | Adiciona catalão (`ca`) à interface, autodetecção, TMDB/notícias e validador i18n (#791). |
| [#1152](https://github.com/iqui27/nuvio-native-legacy/pull/1152) | `223cfce99` | `4523f8933` | merge | Preserva MIME/TrackNumber ASS embutida no Android e aciona `mkvass` em vez de cue achatada (#910). |
| [#1153](https://github.com/iqui27/nuvio-native-legacy/pull/1153) | `90b111c94` | `f5db5e6b8` | merge | Restaura bancadas TPK de legendas embutidas e cobre identidade única de múltiplas PGS (#665/#671/#831). |
| [#1154](https://github.com/iqui27/nuvio-native-legacy/pull/1154) | `db1ff9ff8` | `68ca80772` | merge | Repara fixtures de `fileiras`/Home precomputada; apoio de regressão para #979. |
| [#1155](https://github.com/iqui27/nuvio-native-legacy/pull/1155) | `0240a1f71` | `d8a72982a` | merge manual | Embarca Noto Sans Hebrew e separa fallback hebraico do árabe (#793). |
| [#1156](https://github.com/iqui27/nuvio-native-legacy/pull/1156) | `6ab9f3416` | `7454a37fa` | merge manual | Atualiza contrato do filtro regional espanhol em testes (#722). |
| [#1157](https://github.com/iqui27/nuvio-native-legacy/pull/1157) | `ece16d156` | `ece16d156` | ff/direto | Reativa harnesses `trakt_cw_dup` e `detalheanime` (#699/#741/#794). |
| [#1158](https://github.com/iqui27/nuvio-native-legacy/pull/1158) | `f229f08af..18d9e8c10` | `18d9e8c10` | ff/direto | Escala categorias intercaladas do guia em listas grandes e invalida índices ao descartar carga (#424). |
| [#1159](https://github.com/iqui27/nuvio-native-legacy/pull/1159) | `a23c8b984` | `a23c8b984` | ff/direto | Reativa `tpk_superficie_adocao` no host macOS para ciclo de vida/readoção EGL (#799/#754). |
| [#1160](https://github.com/iqui27/nuvio-native-legacy/pull/1160) | `3f9200dbd` | `d6322c8a1` | merge | Normaliza IDs episódicos para ID do título em cartazes personalizados/cache (#708). |
| [#1162](https://github.com/iqui27/nuvio-native-legacy/pull/1162) | `31ed1cd1a` + `fc15b754a` | `31ed1cd1a` | ff/direto | Reativa harnesses de catálogo/metadados, Emby e painel de reprodução/fontes (#458/#494/#735/#1001). |
| [#1164](https://github.com/iqui27/nuvio-native-legacy/pull/1164) | `6cdc3942c` | `6cdc3942c` | ff/direto | Reescolhe faixa de áudio `.tpk` após mudança de velocidade aceita diferente de 1× (#745). |
| [#1165](https://github.com/iqui27/nuvio-native-legacy/pull/1165) | `0faf26fc4` | `2e997f8fa` | merge | Restaura bancadas host de sync/perfis/coleções e alinha contratos #794/#747 (#679/#639/#714/#731/#747). |
| [#1166](https://github.com/iqui27/nuvio-native-legacy/pull/1166) | `0097faeba` | `6c102c73a` | merge | Eventos da rodinha contam como atividade do mouse no caminho TV (#658). |
| [#1167](https://github.com/iqui27/nuvio-native-legacy/pull/1167) | `8b703705f` | `8b703705f` | ff/direto | Reativa provas de player/áudio/HDR (#754/#626/#768/#766/#399). |
| [#1168](https://github.com/iqui27/nuvio-native-legacy/pull/1168) | `75e1cfcce` | `75e1cfcce` | ff/direto | Reativa provas live-TV/HLS/cache e seleção de idiomas real (#1087/#302/#764). |
| [#1169](https://github.com/iqui27/nuvio-native-legacy/pull/1169) | `1750953c6` | `995cbddb1` | merge | Restaura bancadas de foco Home, perfil, recuo IPv4 e reconexão/seek TPK40 (#677/#707/#728). |
| [#1170](https://github.com/iqui27/nuvio-native-legacy/pull/1170) | `324b6b6bb` | `324b6b6bb` | ff/direto | Completa 151 traduções italianas pendentes (#845, item 7 apenas). |
| [#1171](https://github.com/iqui27/nuvio-native-legacy/pull/1171) | `47c2c79bb..a48b9a54a` | `a48b9a54a` | ff/direto | Perfis secundários herdam cópia local das coleções do principal quando não têm resposta própria (#746). |
| [#1172](https://github.com/iqui27/nuvio-native-legacy/pull/1172) | `1fb05afcd` | `40ec65454` | merge | Reativa provas host de DTS webOS e guia/TV ao vivo (#725/#800). |

## PR #1142 — Showcase/52 catálogos

[PR #1142](https://github.com/iqui27/nuvio-native-legacy/pull/1142) permanece **aberta e mergeable sem conflitos** na verificação desta rodada. Tecnicamente ela está pronta: gates portáteis PASS, testes de 52 catálogos e touch PASS, sem arquivos reservados do T3. Está segurada porque toca lógica visual/foco/rolagem e a regra do repositório exige revisão visual externa com capturas 1920×1080; a decisão pendente é do Henrique. Não fazer merge sem essa decisão.

Também seguem relevantes:

- [PR #1140](https://github.com/iqui27/nuvio-native-legacy/pull/1140), aberta/mergeable para #810, com prova em emulador Android TV, mas envolve arranque/perfil e `src/app.c`; exige coordenação T3 e validação física.
- [PR #1121](https://github.com/iqui27/nuvio-native-legacy/pull/1121), aberta por terceiro para #1033/resolver local Vetro; toca `src/home.c`/`src/detail.c` e exige decisão de arquitetura/produto além de revisão T3.

## Classificação final das 144 abertas

Classificação primária; várias issues têm dependência secundária citada no inventário.

**(a) Já corrigido ou provado em host, aguardando validação física em TV/Android/conta real — 66:**
#399, #424, #457, #458, #514, #625, #626, #637, #646, #650, #658, #659, #665, #671, #677, #679, #682, #684, #687, #691, #698, #700, #704, #706, #707, #708, #709, #710, #713, #714, #717, #719, #728, #731, #738, #740, #742, #743, #745, #747, #753, #754, #759, #766, #768, #769, #770, #772, #773, #775, #778, #784, #786, #788, #791, #793, #794, #799, #802, #805, #831, #832, #844, #851, #910, #963

**(b) Depende de arquivos reservados do T3 — 10:**
#304, #353, #705, #750, #785, #797, #806, #810, #979, #1033

**(c) Depende de decisão de produto/arquitetura, deploy/distribuição, dados ou logs externos — 68:**
#135, #260, #288, #302, #307, #315, #324, #342, #348, #349, #354, #494, #524, #605, #634, #636, #639, #642, #645, #647, #648, #661, #663, #664, #676, #695, #699, #701, #702, #711, #720, #722, #723, #724, #725, #735, #736, #737, #739, #741, #746, #751, #762, #764, #765, #774, #776, #782, #783, #798, #800, #804, #809, #845, #850, #943, #961, #967, #995, #1000, #1001, #1029, #1074, #1079, #1081, #1087, #1124, #1125

## Inventário das 149 triadas

As 5 fechadas estão na seção própria acima. As 144 abertas seguem abaixo, cada uma exatamente uma vez. A legenda `(a)/(b)/(c)` é a classificação primária da seção anterior.

### Frente 1 — Sincronização, conta e perfis (13 abertas)

| Issue | Estado | Próximo passo |
|---|---|---|
| #679 | (a) parcial/host | Cópia de ajustes e herança opt-in existem e passam em host; validar folha em Samsung física e decidir se herança vira padrão. |
| #731 | (a) parcial/host | CW ordenado/deduplicado passa em host; escala de coleções depende da PR #1142 e de dados/conta reais; validar Samsung física. |
| #714 | (a) correção integrada | Parser Simkl de anime/plan-to-watch passa em host; falta validação com conta Simkl real em webOS. |
| #713 | (a) correção integrada | PR #1145 protege progresso quando seek é recusado/ servidor ignora Range; falta validação Android e decisão sobre seek manual posterior. |
| #747 | (a) correção integrada | Mescla por par exato temporada/episódio e addon preferido passam em host; falta numeração real do addon do relato e validação `.tpk`. |
| #639 | (c) sem reprodução conclusiva | Guardas de snapshots/perfis existem, mas não há lacuna nova reproduzida; precisa provedor, título, log e validação com conta real. |
| #770 | (a) implementado/host | Android TV Home/Watch Next implementado e testado; falta Sony Google TV/Chillihub físico. |
| #810 | (b) PR aberta | PR #1140 está aberta/mergeable com prova em emulador, mas toca `src/app.c`/perfil e exige coordenação T3; falta hardware Android TV. |
| #698 | (a) correção presente | Episódio marcado como visto encerrando retomada passa em host; falta fim automático em Android emulado/físico. |
| #1029 | (c) decisão/escopo | Sincronização AIOmetadata pendente de escopo/contrato com o dono. |
| #798 | (c) decisão/escopo | URL LAN permanente para texto é feature/arquitetura; confirmar escopo. |
| #762 | (c) decisão/escopo | Sync MDBList depende de escopo/contrato de produto. |
| #647 | (c) decisão/escopo | LegaSync e recursos adjacentes formam pacote amplo; decompor/decidir antes de implementar. |

### Frente 2 — Fontes e reprodução Samsung/Tizen (22 abertas)

| Issue | Estado | Próximo passo |
|---|---|---|
| #1033 | (b) depende de T3/decisão | PR #1121 propõe resolver local Vetro, mas toca `src/home.c`/`src/detail.c`; precisa revisão do T3, decisão resolver local x hospedado e prova Samsung. |
| #687 | (a) parcial/host | Preferência de idioma de trailer passa em host; playback YouTube dentro do app depende da frente #1033 e validação física. |
| #650 | (a) parcial/host | Configuração “Áudio do trailer” passa em host onde há variantes; cobertura IMDb/Trailerio e validação física continuam abertas. |
| #717 | (a) correção presente | Volume preservado e ordem IMDb-com-áudio no `.tpk` passam em host; falta Samsung Tizen 10 física. |
| #844 | (a) correção integrada | PR #1150 restaura GraphQL IMDb com `x-imdb-client-name`; CI verde. Falta validação Android TV emulada/física. |
| #353 | (b) decisão em área T3 | Tocar uma vez por título/sessão é intencional e som por #509 passa em host; repetir hero seria mudança em `src/home*.c`/produto. |
| #832 | (a) parcial/host | Trailerio aceita séries e parser/links passaram em host; falta playback webOS físico e confirmar se a expectativa é botão ou autoplay/hero. |
| #963 | (a) verificar/host | A 2.1 já mantém fonte que estoura tempo em vez de descartar; falta log real/Tizen para confirmar a mensagem no fluxo de reprodução. |
| #851 | (a) correção integrada | Fallback de IDs da #1132 e IDs longos da #1146 integrados; falta prova nos addons reais Kartoons/CNCVerse. |
| #648 | (c) hardware/log | Timeout de addons HTTP em Tizen 6.5 sem causa separada; reproduzir URLs reais e validar na TV. |
| #728 | (a) correção integrada | Série de reconexão/seek/geração Tizen 4.0 passa nos harnesses restaurados; falta validação física Tizen 4.0. |
| #1000 | (c) diagnóstico externo | Torrentio/AIOStreams sem streams exige manifests/conta/log reais; não há correção host conclusiva. |
| #809 | (c) diagnóstico externo | Relato genérico de fontes na LG; precisa log e passos/título para separar rede, addon ou parser. |
| #765 | (c) diagnóstico externo | “No source add-on installed” aparenta sync/registro de conta, não parser; precisa reprodução em build/plataforma suportada. |
| #691 | (a) regressão host restaurada | Harnesses de descarte/fontes de plugins voltaram a passar; validação em Tizen 5 física ainda necessária. |
| #943 | (c) decisão de produto | P2P no Tizen 9 precisa decisão de suporte oficial antes de investimento. |
| #684 | (a) correção host-proveniente | Regressão `tpk_startup_pause` restaurada e passando; falta validação em Tizen 6.5 física. |
| #769 | (a) correção host-proveniente | Mesma regressão de arranque/pause coberta em host; confirmar se é o mesmo caso antes de consolidar. |
| #754 | (a) correção host-proveniente | Contrato de swap/readoção EGL TPK40 passa em host; falta validação em Samsung Tizen 4.0 física. |
| #705 | (b) parcial em arquivo T3 | Varredura incremental/cópias por hash já reduzem CPU em host; virtualização visual ou nova otimização mexerá em `src/streams.c`. |
| #785 | (b) parcial em arquivo T3 | Linha “Possível áudio” já lê rótulos de release em host; quebra/truncamento visual depende de `src/streams.c`/validação em aparelho. |
| #725 | (c) decisão/tabela externa | Capacidade DTS por modelo webOS precisa tabela/decisão de produto e confirmação em hardware. |

### Frente 3 — Catálogo, Discover e metadados (19 abertas)

| Issue | Estado | Próximo passo |
|---|---|---|
| #979 | (b) diagnóstico em área T3 | Harnesses de Home foram restaurados, mas não há patch de produto; causa provável exige `src/home*.c` e coordenação T3. |
| #799 | (a) correção host-proveniente | Ciclo de vida/readoção de superfície integrado e harness reativado; falta aceite em TV real. |
| #711 | (c) bloqueada por decisão visual | PR #1142 está tecnicamente pronta/mergeable, mas segurada para decisão do Henrique sobre revisão visual externa. |
| #700 | (a) parcial/host | Correção de gênero/fonte presente; falta confirmar conta/fonte real e aparelho Sony. |
| #661 | (c) bloqueada por decisão visual | 52 catálogos passam no recorte técnico da PR #1142; merge aguarda decisão visual externa e validação Samsung. |
| #658 | (a) correção integrada | PR #1166 mantém cursor acordado na rodinha; falta validação com controle/aparelho real. |
| #794 | (a) implementado/host | `addonOnly`/preferência de ficha do addon passa nos harnesses; confirmar no addon real do relato. |
| #739 | (c) decisão | Poster+ não tem contrato claro/aceite de produto. |
| #720 | (c) decisão | MDBList/WeTrakr e tracking de progresso dependem de decisão de integração. |
| #708 | (a) correção integrada | PR #1160 normaliza IDs episódicos para cartazes personalizados; falta validação visual em TV. |
| #676 | (c) medição externa | Melhorias de fila/memória existem, mas lentidão real não foi medida com perfil/log. |
| #634 | (c) causa não provada | Cache por idioma corrigido, mas causa do relato ainda não confirmada. |
| #524 | (c) incompleta | Fixture exata existe, mas execução/validação local ficou incompleta; issue reaberta. |
| #967 | (c) decisão/escopo | Conjunto de fontes árabes requer escopo de assets e revisão de idioma. |
| #806 | (b) correção grande/UI | Geometria RTL global atravessa UI, incluindo arquivos reservados; exige coordenação Henrique/T3. |
| #793 | (a) correção integrada | PR #1155 embarca fonte hebraica e fallback separado; falta validação Android TV física. |
| #791 | (a) implementado/host | PR #1151 adiciona catalão e validador passa; falta revisão de falante nativo/validação no aparelho. |
| #751 | (c) não reproduzida | Dois sintomas árabes não reproduzidos; precisa capturas/passos e aparelho. |
| #260 | (c) decisão estacionada | RTL completo foi adiado pelo dono. |

### Frente 4 — Player e plataformas (22 abertas)

| Issue | Estado | Próximo passo |
|---|---|---|
| #784 | (a) correção presente | Failover P2P manual corrigido; falta validação na LG real. |
| #783 | (c) causa externa/instrumentação | Retorno da Home foi corrigido, mas lentidão após ~30 min não tem causa provada; precisa profiling em Tizen 9 físico. |
| #775 | (a) implementado/host | Espera por metadados P2P configurável; validar em Samsung real. |
| #759 | (a) verificar/host | Correções Android HDR/debrid relacionadas passam em host; confirmar com Shield real e conta debrid. |
| #745 | (a) correção integrada | PR #1164 reescolhe faixa de áudio `.tpk` após velocidade diferente de 1×; falta Samsung física. |
| #740 | (a) correção presente | Troca PCM preserva posição/play state e reanexa surface; falta Android TV físico/emulado completo. |
| #736 | (c) decisão/validação | TPK40 DTS experimental atrás de flag; decidir liberação após memória/estabilidade em hardware. |
| #709 | (a) correção presente | Cap de ranges ASS na Tizen 6.0 presente; validar anime na TV afetada. |
| #701 | (c) parcial sem causa completa | Zoom/crop têm cobertura, mas desaparecimento de áudio exige LG real/log. |
| #645 | (c) decisão | Conversão Dolby Vision perfil 7 é opt-in; default/UX depende de decisão e prova em LG. |
| #605 | (c) arquitetura/plataforma | Strip HDR10+ não afeta o caminho Android TV da issue; exige investigação específica. |
| #399 | (a) parcial/host | Bitstream/seleção de áudio Android cobertos por regressão; falta prova no Ugoos/receiver e UX do seletor. |
| #349 | (c) decisão | Preferência MP4 x P2P mistura contêiner e transporte; requer decisão de produto. |
| #315 | (c) arquitetura grande | AVI/DivX no Tizen exigiria pipeline de transcodificação/remux. |
| #961 | (c) operacional/deploy | Endpoint VIDAA ainda servia 2.0.0 na verificação; depende de publicação/deploy, não de PR de client. |
| #845 | (c) composta | Item 7 italiano foi resolvido pela PR #1170; demais itens são produto/UI/hardware e precisam decomposição. |
| #626 | (a) implementado/host | Toggle de tunneled playback coberto por regressão; falta Android TV afetado/receiver. |
| #135 | (c) hardware externo | VIDAA é meta-issue de aparelhos/firmwares; depende de hardware real e deploy atualizado. |
| #695 | (c) decisão/release | App macOS Apple Silicon existe/pronto; falta decisão de release/notarização. |
| #354 | (c) decisão ampla | Paridade desktop “zero compromises” é decisão de produto/escopo. |
| #307 | (c) distribuição/hardware | Port experimental iOS roda em simulador, mas não há `.ipa`/TestFlight; depende de Xcode, assinatura e aparelho. |
| #304 | (b) feature em área T3 | Serviços de streaming só aparecem no layout Dinâmica/desktop; levar aos outros layouts exige `src/home*.c` e coordenação Henrique/T3. |

(A PR #1122 já estava integrada antes desta rodada e não é issue do recorte.)

### Frente 5 — webOS Live TV, guia e login (12 abertas)

| Issue | Estado | Próximo passo |
|---|---|---|
| #1087 | (c) arquitetura grande | HLS VOD webOS 11 ainda requer proxy completo de variantes/AES/mux/seek; harnesses reativados não fecham a lacuna. |
| #737 | (c) hardware/log | Login trava em TLS em webOS antigo; precisa separar cifra/SNI/CA/DNS no aparelho. |
| #642 | (c) decisão/hardware | Anti-crash existe, mas restauração do IME depende de decisão e aparelho webOS 26. |
| #995 | (c) diagnóstico externo | Xtream vazio no Fire TV não é o defeito já corrigido da #424; diagnóstico pendente. |
| #800 | (c) decisão/arquitetura | Agregação de canais/Live TV de addons tem arquitetura parcial; caso exato e UX ainda indeterminados. |
| #776 | (c) decisão/UX | Guia de 7 dias é parcial; fanart é lido e descartado — decisão de UX pendente. |
| #682 | (a) parcial/host | Fallback direto/proxy live webOS existe e harnesses relacionados foram reativados; validar no aparelho. |
| #646 | (a) parcial/host | M3U/Sports Catalogs têm cobertura parcial; falta validação completa em hardware real. |
| #625 | (a) correção presente | Seleção prematura de vídeo removida; confirmar persistência no aparelho. |
| #424 | (a) correção integrada | PR #1158 escala categorias intercaladas e invalida índices; falta prova de desempenho/aceite em aparelho. |
| #302 | (c) arquitetura grande | Watchdog reabre MPEG-TS, mas reconexão contínua/sem costura ainda não existe; hardware necessário. |
| #802 | (a) parcial/host | DASH/Xtream TS tratados; TS de addon genérico ainda incerto e precisa caso real. |

### Frente 6 — Legendas (14 abertas)

| Issue | Estado | Próximo passo |
|---|---|---|
| #743 | (a) correção integrada | PR #1147 remove texto SDH em SRT/VTT/ASS quando preferência ativa; validar em aparelho/casos reais. |
| #772 | (a) correção presente | Saltos ASS corrigidos; confirmação em Tizen real pendente. |
| #786 | (a) correção presente | Árabe embutida de anime coberta pela série integrada; falta aparelho. |
| #710 | (a) correção presente | Sincronização/perda de rede de legendas coberta; falta aparelho. |
| #637 | (a) correção parcial host | Negrito árabe alterou saída em host; falta emulador Android e TCL física. |
| #1079 | (c) fora de escopo `.wgt` | Relato exclusivo `.wgt`; plataforma descontinuada. Só reabrir caminho se reproduzir em `.tpk`. |
| #910 | (a) correção integrada | PR #1152 leva ASS embutida do Android ao `mkvass`; falta validação Google TV física. |
| #778 | (a) correção presente | Correção de registro screensaver/renderização presente; falta LG CX física. |
| #665 | (a) correção presente | Correção primária TPK comprovada por bancada restaurada; falta Samsung Tizen 9 física. |
| #671 | (a) correção presente | Legenda primária embutida/addon comprovada em host; falta Samsung Tizen 10 física. |
| #773 | (a) correção presente | Fallback posicional para webOS antigo sem `trackNum` passa em host; falta LG webOS 4.4.3 física. |
| #719 | (a) correção presente | Retenção de cue ASS ativa e screensaver corrigidos; falta LG webOS 5 física. |
| #831 | (a) correção host-proveniente | Múltiplas PGS têm identidades únicas/recuperação host; falta Samsung `.tpk` Tizen 5.5 física. |
| #1074 | (c) decisão de produto/UI | Fontes customizadas e downloads offline requerem decisão de produto/armazenamento. |

### Frente 7 — Demais plataformas, redes e pedidos diversos (42 abertas)

| Issue | Estado | Próximo passo |
|---|---|---|
| #1081 | (c) contrato/arquitetura | Eventos de player para addons exigem contrato novo de API. |
| #1001 | (c) servidor real pendente | Bancada parcial não confirma formato do servidor Emby do relato; validar com servidor real e corrigir fixture. |
| #850 | (c) arquitetura grande | Acessibilidade/leitor de tela exige começar por uma plataforma e decisão de escopo. |
| #805 | (a) correção integrada | PR #1148 aceita `ytId`/YouTube externo canônico; falta validação com addons/plataformas reais. |
| #804 | (c) hardware/log externo | P2P webOS 3.9 depende de log completo e hardware; possível motor/libtorrent/USB/32-bit sem separação. |
| #797 | (b) feature em área T3 | CTA do carrossel/hero exige comportamento em `src/home*.c` e decisão visual. |
| #788 | (a) implementado/host | Discover por filtros implementado; validar caso de documentários com dados reais. |
| #782 | (c) medição externa | Seletor clássico existe; engasgo ao abrir/rolar não medido no aparelho. |
| #774 | (c) feedback externo | Contraste de fontes carregando precisa confirmação da pessoa relatória/daltonismo. |
| #768 | (a) correção host-proveniente | Harnesses de barras pretas/HDR reativados e passam; falta validação visual Android TV. |
| #766 | (a) implementado/host | Retenção/limpeza de crash dumps coberta; falta validação de armazenamento no aparelho. |
| #764 | (c) arquitetura grande | Cache write-ahead ainda não faz read-through local completo; decisão/arquitetura e hardware USB. |
| #753 | (a) implementado/host | Biblioteca TorBox implementada; confirmar com conta real. |
| #750 | (b) input/UI em área T3 | Semântica de RIGHT no menu lateral exige coordenação de foco/input e validação com Magic Remote. |
| #746 | (c) composta parcial | Herança de coleções do principal entrou pela PR #1171; demais sintomas de UI/capas/Simkl precisam decomposição. |
| #742 | (a) implementado/host | Backend self-host/descoberta implementado; falta validação E2E com servidor real. |
| #741 | (c) contrato externo | Playlists próprias no Discover dependem do contrato AIOmetadata. |
| #738 | (a) implementado/host | Logos de canais no Discord implementados; validar em plataforma real. |
| #735 | (c) composta | Sugestões múltiplas; painel de reprodução tem provas, mas precisa separar feature/débitos. |
| #724 | (c) diagnóstico/escopo | Discover/canais ausentes: separar falta de dados de navegação. |
| #723 | (c) decisão visual | Melhorias visuais amplas precisam escolha objetiva e validação no Google TV Streamer. |
| #707 | (a) hipótese host-proveniente | Recuo IPv4 por host passa nos testes; ainda falta provar com conta/dispositivo real se MediaFusion/TorBox caem nesse caminho. |
| #706 | (a) verificado host | Screensaver bloqueado durante reprodução verificado em host; confirmar no aparelho do relato. |
| #704 | (a) implementado/host | Busca por voz coberta; validar no aparelho/conta do relato. |
| #702 | (c) hardware/log externo | Crash ao navegar episódios no Tizen 9 ainda precisa título/passos/log e provável investigação em `src/detail.c`. |
| #699 | (c) dados/renderização | Classificação etária nem sempre existe em `content_ratings`; definir fallback/renderização no detalhe. |
| #677 | (a) correção host-proveniente | Restauração de identidade/foco após rebuild passa no harness reativado; falta validação física webOS. |
| #664 | (c) decisão de provedor/termos | Thumbnails dependem de chave/provedor SeekrTV e termos. |
| #288 | (c) decisão visual/hardware | Light já não usa grão grosso e passa em host; Projector/Movies mantêm estética intencional. Resta decisão visual/validação física. |
| #324 | (c) agregada | Relatório de logs não é um único defeito; decompor antes de implementar. |
| #342 | (c) decisão visual | Botão flutuante de pular cena depende de aceitação visual/produto. |
| #348 | (c) decisão visual | Dots/IMDb dependem de escolha visual objetiva. |
| #457 | (a) parcial/host | Agrupamento/metadados de fontes têm cobertura; validar caso real de streams preresolvidos. |
| #458 | (a) parcial/host | Detecção/dedupe de fontes duplicadas coberta por harness reativado; validar com addons reais. |
| #494 | (c) contribuição/arquitetura | Harnesses de skip markers foram reativados, mas caminho de contribuição Aniskip/TheIntroDB ainda exige decisão/contrato; issue reaberta. |
| #514 | (a) parcial/host | Avaliações têm cobertura na branch; validar UX/dados reais. |
| #636 | (c) composta | Três perguntas concretas precisam ser divididas antes de implementar. |
| #659 | (a) parcial/host | Fundos por fileira têm cobertura na 2.1; validar visual/casos reais. |
| #663 | (c) decisão de produto | Variante Lite para Tizen 4 depende de decisão. |
| #722 | (c) dados reais pendentes | Contrato regional espanhol atualizado em testes, mas é preciso confrontar com as fontes/fotos reais de MobLand; não usar exemplos inventados. |
| #1124 | (c) arquitetura/hardware | webOS 2.x reproduz HTTP local, mas HTTPS moderno falha; bundlar TLS/CA é decisão de build/arquitetura e exige aparelho real. |
| #1125 | (c) fora de escopo `.wgt` | Relato exclusivo `.wgt` 2.0.7, plataforma descontinuada; precisa novo relato `.tpk` antes de investigar. |


## Próxima fila recomendada

1. Resolver decisões externas já maduras: revisão visual da PR #1142; coordenação T3 da PR #1140; decisão sobre resolver local/hospedado da #1033/PR #1121.
2. Validar em hardware/conta real os blocos (a) mais maduros: legendas Samsung/LG (#665, #671, #773, #719, #831), rede Tizen 4 (#728), retomada Android (#713), trailers Android/Tizen (#844, #717), foco webOS (#677) e coleções/perfis (#679, #731, #746).
3. Só depois disso abrir novos patches em áreas T3, sempre primeiro como diagnóstico + patch proposto.
4. Não fechar #1125 ou #1079 automaticamente apesar de serem `.wgt`; elas permanecem abertas porque não houve autorização específica de fechamento nesta rodada.
5. Não iniciar release, deploy, instalação em TV ou etapa C9 sem autorização explícita.

## Referências

- [Branch `integracao/2.1`](https://github.com/iqui27/nuvio-native-legacy/tree/integracao/2.1)
- [PR #1142](https://github.com/iqui27/nuvio-native-legacy/pull/1142)
- [PR #1140](https://github.com/iqui27/nuvio-native-legacy/pull/1140)
- [PR #1121](https://github.com/iqui27/nuvio-native-legacy/pull/1121)
