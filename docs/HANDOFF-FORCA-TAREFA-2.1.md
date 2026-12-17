# Handoff da força-tarefa — Nuvio 2.1

Documento público de continuidade para outra conta/agente continuar sem depender do chat anterior. Estado conferido por `git fetch origin` e pela API do GitHub em **2026-12-17 05:38 UTC**: `origin/integracao/2.1` em **`8d275cedee2ccd34291236c5fc8608040ccf636a`**.

Neste recorte: **25 commits no primeiro pai** (37 commits contando segundos pais) desde o handoff anterior `5fafa1e39`. **PRs abertas em `iqui27/nuvio-native-legacy`: 1 (#1231, a própria PR deste handoff); não há outra PR de trabalho aberta. Issues abertas: 51.** Nenhuma issue deve ser fechada automaticamente.

## Regras de ouro — não negociáveis

1. Trabalhar sempre mirando `integracao/2.1`; nunca modificar `master`; nunca force-push em `integracao/2.1`.
2. Antes de começar: `git fetch origin` e rebase/branch a partir de `origin/integracao/2.1`.
3. Arquivos reservados do T3: `src/app.c`, `src/home*.c`, `src/detail.c`, `src/ilha*.c`, `src/streams.c`. Não editar sem coordenação explícita; nunca resolver conflito neles com `--ours`/`--theirs` cego.
4. Visual, mockup 2.0, foco, input, animações, shaders e layout têm prioridade de preservação. Mudança nesses campos exige capturas externas 1920×1080 e revisão visual; motion/boot shader também exige prova de FPS em TV real.
5. Samsung `.wgt` está permanentemente descontinuado. Samsung suportada é `.tpk` nativo (`NV_TPK`/`NV_TPK40`); não manter nem exigir testes de WGT.
6. Host, ASan/UBSan, emulador, compilação e compile_matrix **não são validação física**. Se a confirmação depender de TV, conta, addon ou servidor real, a issue permanece aberta mesmo com correção integrada.
7. Não fechar issue sem autorização específica e evidência suficiente; quando houver evidência, comentar o SHA/teste exato na issue sem usar `Closes #`.
8. Não iniciar release, deploy, instalação em TV ou publicação de build sem autorização explícita.
9. Não commitar segredos, tokens, credenciais, logs com dados pessoais, keystores, `.claude/agents/`, `local.properties` ou screenshots temporários.

## Leitura obrigatória

1. `.devin/rules/integracao-21.md` e `REVIEW.md`.
2. Este arquivo inteiro antes de abrir nova frente.
3. Em Linux, gates portáteis com:
   ```sh
   TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1
   ```
   Em macOS, usar `--layer all` no mesmo padrão. Não chamar skip Darwin de validação macOS.

## Lote novo desde a referência da #1215

A #1215 foi fechada sem merge porque o conteúdo entrou direto/fast-forward em `5fafa1e39`; por isso esta seção começa depois desse commit. Os SHAs abaixo foram conferidos na API de PRs e no `git log --first-parent` da ponta.

| PR | Integração na ponta | Resultado verificado |
|---|---|---|
| [#1216](https://github.com/iqui27/nuvio-native-legacy/pull/1216) | `69fea9748370a4d38539728a7f9f3603285549c2` | Testes host/macOS: alinha retomada/paridade visual; portabilidade do `xargs` no macOS. PR registra portable `PASS=8` e macOS `PASS=13`, ambos `FAIL=0`. |
| [#1217](https://github.com/iqui27/nuvio-native-legacy/pull/1217) | `59d64b943bb18e601b3e7579b52e4ce2147014ef` | #1212: preserva idioma, metadados e logos localizados no reinício; cache localizado em disco com fusão atômica e respeito aos toggles TMDB. `localizar_restart`, `detalheanime`, `localizar_corrida`, `ajustes_idioma_disco` PASS; portable `PASS=9 FAIL=0`. |
| [#1218](https://github.com/iqui27/nuvio-native-legacy/pull/1218) | `57ff1bdd204e65180c91ae94bb76946e411be049` | Harnesses de addons: a PR reativou 16 quebrados pelo drift `addonevent`; o commit final `57ff1bdd2` reativou `aio_identity`, totalizando 17 no lote. Os 14 principais também passaram com `SANITIZE=1`. A varredura TASK-151 associada registrou zero achados de memória/UB/leak em 82 harnesses core (22 iniciais + 60 do lote ampliado). |
| [#1219](https://github.com/iqui27/nuvio-native-legacy/pull/1219) | `935e4ceeebd56f02db2a570a65f272f827f4e288` | Cobertura host da #648/#722: relay TPK/NV_TPK40 com `Referer` e áudio espanhol regional (`es`, `spa`, `es-419`, `es-MX`, `es-ES`, `Latino`, `Castellano`). Test-only; não é validação física. |
| [#1220](https://github.com/iqui27/nuvio-native-legacy/pull/1220) | `7f559c200d7c1a48e09b5d09174351bff6a0c648` | Perf catálogo: reaplicação de progresso com índice temporário por id-base. Bancada 8.000 itens Android: 193,60 ms → 1,00 ms, redução de 99,5%, digest idêntico. Portable e macOS `PASS=13 FAIL=0` no registro da PR. |
| [#1221](https://github.com/iqui27/nuvio-native-legacy/pull/1221) | `34bbb9a8f1b841ec9e0ed1c30642ad4cfb7f46d3` | Gate printf/i18n nos 30 idiomas: `%.*s`, `%lld`, `%%` e `%` solto/malformado passam a ser validados com regressão. Auditoria: 13.689 entradas por idioma, 0 divergências de ordem/tipo/contagem. |
| [#1222](https://github.com/iqui27/nuvio-native-legacy/pull/1222) | `af8fc25af884d6ed29f83bc61f1a339b737c6e07` | Primeira leva da limpeza de harnesses: 38 reativados e validados PASS em host, inclusive `SANITIZE=1` onde suportado. Junto com a #1225 são **64 harnesses reativados** (38+26). |
| [#1223](https://github.com/iqui27/nuvio-native-legacy/pull/1223) | `15225c53ce7266b72fe976bd40658b8e543430fe` | Perf da mescla de episódios: 84,0% menos tempo com digest idêntico; `episodiosdup`, `cateps`, `catalog_episode_identity512`, `epmerge_bench` e ASan/UBSan PASS. |
| [#1224](https://github.com/iqui27/nuvio-native-legacy/pull/1224) | `540c1ff57d850cc9f7060a322f7e1627acdc48af` | Corrige 3 quebras reais de ifdef/plataforma e adiciona regressão permanente. Matriz estrita: 580/580 fontes sem falha em host/`NV_WEBOS`/`NV_TPK`/`NV_TPK40`; Android real `BUILD SUCCESSFUL`, APK debug de 117 MiB com `libmain.so` em `arm64-v8a` e `armeabi-v7a`; JNI e bridges TPK sem símbolo/aridade divergente. Apple em Linux foi stub/sintaxe, não macOS real. |
| [#1225](https://github.com/iqui27/nuvio-native-legacy/pull/1225) | `d0b3b861ee75ae34c7c2ae4b374ce2198ea1cf45` | Segunda leva de harnesses: 26 reativados, incluindo cluster mkvass, includes SDL2 e stubs de link fraco. Total #1222+#1225: 64. Zero achados de memória/UB nos que rodaram com sanitizers. |
| [#1226](https://github.com/iqui27/nuvio-native-legacy/pull/1226) | `8dda8742f19b94def258bf6e5c70b7a14a502ee9` | Análise estática em 564 unidades core fora do T3; strict scan e `clang --analyze` triados. A triagem high-severity cobriu 97/97 ocorrências; 3 achados reais entraram em fonte/teste e o restante foi classificado como ruído/falso positivo/padrão intencional ou hardening fora de escopo. |
| [#1227](https://github.com/iqui27/nuvio-native-legacy/pull/1227) | `d5346df8e5243ac2c3c0a5e7a8ed4ae9e4f67b8a` | Persistência: gravação interrompida não zera mais estado bom de edremoto/DVR; caches EPG/trailer usam escrita atômica. Reprodução da base: três arquivos válidos iam a 0 byte; após a correção o conteúdo anterior sobrevive. `persistencia_abort` normal+ASan/UBSan PASS. |
| [#1228](https://github.com/iqui27/nuvio-native-legacy/pull/1228) | `98741fe1d0277f383fc65d8100e15f26da74f6cf` | Parsers externos sob ASan/UBSan. Dois UBs reais corrigidos: `js_ms_iso` (`-2147483648 - 1900`) e timestamp Seekr VTT (`-9223372036854775808 * 60000`). Corpus cobriu M3U, XMLTV/EPG, SRT/VTT/ASS, manifestos/JSON de addons e URLs/cabeçalhos; sem crash/OOB/leak/hang/traversal reproduzido. |
| [#1229](https://github.com/iqui27/nuvio-native-legacy/pull/1229) | `0368d36decca524f324529afd9d81e4e04dfdc21` | Perf Biblioteca A-Z: merge sort estável/reentrante, 99,7% menos tempo (~360x), digest idêntico e fuzz diferencial; também porta a bancada `persistencia_abort` para macOS sem alterar persistência de produto. |
| [#1230](https://github.com/iqui27/nuvio-native-legacy/pull/1230) | `8d275cedee2ccd34291236c5fc8608040ccf636a` | TASK-160 test-only: reativa `cliente_corrida` e o fluxo de commit do hub AIOStreams após o rework HUB-4. Veredito: nenhum bug de produto; um artefato de interposição de harness (`errno` clobbered) e um drift de navegação dos modais. `aiostreams_ui` 4/4, `aio_wave4_test`, `aio_wave5_test` e `cliente_corrida` com/sem sanitizer PASS; portable `PASS=9 WARN=1 SKIP=0 FAIL=0`. |

## PRs abertas — inventário vivo

Consulta às 2026-12-17 05:38 UTC em `iqui27/nuvio-native-legacy`: há 1 PR aberta, a própria PR deste handoff. **Não há nenhuma outra PR de trabalho aberta no repositório.**

| PR | Estado | Dono/frente | O que é |
|---|---|---|---|
| [#1231](https://github.com/iqui27/nuvio-native-legacy/pull/1231) | aberta no momento da auditoria | força-tarefa / TASK-165 | A própria atualização deste handoff; deve deixar de constar como aberta assim que for mergeada. |

A [#1230](https://github.com/iqui27/nuvio-native-legacy/pull/1230) foi mergeada em fast-forward às **2026-12-17 05:32:19 UTC** e virou a ponta `8d275cedee2ccd34291236c5fc8608040ccf636a`. Referências antigas a #1019/#1161/#1211 estão obsoletas: #1019 já foi mergeada, #1161 foi fechada sem merge e #1211 foi mergeada.

## Frentes paralelas em andamento

Estas são frentes de coordenação, não autorização para editar arquivos reservados:

- **Triagem do Lote 2.1:** harnesses, auditoria de issues e qualidade; acabou de mergear #1230. Pendências explícitas dessa frente: adaptar `tests/hub_aiostreams_lote1` aos contratos de motion/foco do rework HUB-4 e separar o artefato de host macOS em que binários SDL2+ASan abrem `NSAlert` antes do `main`.
- **Nuvio Catalog Test:** catálogo, addons, persistência/localização e análise estática; entregou #1217 e #1226 nesta rodada. Não tem PR aberta no recorte.
- **Revisão Visual Nuvio 2.1:** performance/visual/host-macOS; entregou #1216, #1220, #1223 e #1229 nesta rodada. Não tem PR aberta no recorte.
- **Linha de hardening da força-tarefa:** entregou #1219, #1221, #1224, #1227 e #1228 nesta rodada. Não tem PR aberta no recorte.

## Separação honesta de validação

### O que está provado em host/bancada

- Gates portáteis repetidamente `FAIL=0` nas PRs acima; na #1228 o resultado foi `PASS=12 WARN=0 SKIP=0 FAIL=0`.
- Harnesses reativados: 17 de addons no lote #1218 e 64 de host nas #1222/#1225, com sanitizers onde suportado.
- Varredura TASK-151: zero achados de memória/UB/leak nos 82 harnesses core registrados.
- Persistência interrompida, parsers adversariais, bancadas de performance e análise estática foram validados em host, incluindo ASan/UBSan quando indicado.
- Compilações/sintaxe por plataforma em Linux são apenas verificação estática/host.

### O que é compilação real, mas não validação física

- Android: build real offline em #1224, `BUILD SUCCESSFUL`, APK debug de 117 MiB, `libmain.so` em `arm64-v8a` e `armeabi-v7a`. Isso prova compilação/empacotamento, não comportamento em Android TV.
- macOS: PRs #1216/#1220/#1223/#1229 registram camada macOS `PASS=13 FAIL=0` em host Darwin; #1229 também corrige `persistencia_abort` para macOS. Em Linux, `macos-layer` continua sendo skip ambiental.
- iOS/Apple em #1224 foi preprocessador/stub em Linux para a maior parte; não afirmar compilação iOS real.

### O que ainda exige TV física/conta/addon/servidor real

Qualquer conclusão sobre playback, IME, HLS, TLS em TV antiga, sync de conta, addons reais, fontes/streams, servo de painel Xtream, TV Samsung/LG/Android TV física ou servidor Plex/Emby/Jellyfin real continua pendente até teste no ambiente real. Não transformar PASS de host em fechamento de issue.

## Inventário vivo das 51 issues abertas

Classificação primária conferida contra títulos/comentários atuais da API. Uma issue pode ter mais de uma dependência; ela aparece uma única vez na classe principal.

### A. Correção/progresso já integrado, aguardando validação física, conta real ou confirmação externa — 35

| Issue | Dependência restante |
|---|---|
| #302 Live TV issue persists with 2.1 tpk65 | Confirmar em Tizen físico se o proxy MPEG-TS contínuo da #1181 elimina o stall/reconexão de ~30 s no Xtream real. |
| #353 Hero page trailer only plays once and has no sound | #1195 integrada para replay em nova parada; falta confirmação em TV real e no fluxo de som relatado. |
| #494 TheIntroDB/AniSkip contribution path | #1193 integrada com opt-in/outbox/confirmação; falta validação com credenciais e servidores reais. |
| #605 Strip HDR10+ metadata | #1190 integrada no Android/Media3 e saída DV; falta validação física na Philips/Android TV. |
| #634 Posters in Portuguese | #1206 corrige `lang=` de 24 idiomas; falta confirmar no aparelho/conta do relator se não houver segunda causa no addon. |
| #639 Library randomly removes/restores/adds titles | #1204 corrige snapshot vazio por mudança de geração; falta confirmar com conta Trakt real. |
| #642 System Keyboard Crashes App LG webOS 26 | #1207 corrige major webOS 11→26 no IME; falta reteste em LG webOS 26/11.x física. |
| #645 Dolby Vision + HDR hybrid chooses HDR | #1190 integrada para strip HDR10+ quando sai DV; falta validação na LG C1/MKV híbrido real. |
| #648 HTTP Addons Stream Timeout Samsung Tizen 6.5 | Auditoria pós-#1211/#1182 sem lacuna reproduzível em host e #1219 cobre relay; falta TV Tizen 6.5/addon/fonte real. |
| #676 Slow menu artwork/posters/HUD | #1205 integrada com perf de arte/HUD; falta confirmação de percepção/medida em aparelho LG real. |
| #701 Video zooms/crops and audio disappears on LG webOS | #1208 corrige restauração tardia de áudio/posição; falta TV LG webOS física. |
| #705 More than 200 sources laggy | #1197 integrada para medição de fontes; falta medir/confirmar na TV do relator. |
| #711 Showcase tile centering/catalogs | #1199 integrada; falta validação visual em Samsung S90D/Tizen 9. |
| #720 MDBList/wetrakr integration | #1188 integrada para sync MDBList; falta conta real e confirmação dos objetos sincronizados. |
| #722 Spanish audio filter misses sources | Coberto em host pós-#1045/#1156/#1219; falta conta/stream real do Torrentio/MobLand na TV. |
| #737 Nuvio not working on LG webOS 50UK6550 | #1209 integra diagnóstico visível; causa raiz depende de dados/foto/relatório da TV física. |
| #750 Pressing right on sidebar opens window | #1196 integrada; falta validação física em webOS/controle real. |
| #751 Arabic translation rendering defect | #1203 integrada; sintoma “some depois” depende de validação física Samsung/fonte real. |
| #762 MDBList sync | Mesma dependência de #720: conta real e confirmação de histórico/biblioteca. |
| #765 Samsung Tizen 5.0 no playback sources | #1210 cobre classificação em host; falta aparelho/conta/fonte real e o caso exato de fonte que não toca. |
| #783 Slow after 30 min / black playback returning home | #1205 integrada para evento velho de seek e perf; falta validação física. |
| #785 Addon source language not displayed | #1194 integrada; falta confirmação visual/funcional no aparelho/addon real. |
| #797 Hero carousel improvement | #1201 integrada; falta validação visual e física. |
| #809 Sources doesn't load | Sem novo bug host; #1182/#1186 trazem correções posteriores à 2.0.8; falta LG webOS 11.20 física e fonte/título exatos. |
| #832 Trailer not working | Classe IMDb/GraphQL corrigida e medida; falta confirmação no aparelho e séries reais. |
| #963 “Source didn't answer in time” | #1211 integrada para timeout silencioso/relay Tizen 4; falta validação física em Tizen 4/fonte real. |
| #979 Home catalogs disappeared on LG webOS | #1198 prova recuperação da classe; falta confirmação em build/aparelho real. |
| #995 Live TV Xtream empty | #1202 integrada para User-Agent de player em caminho direto; falta painel Xtream real no Fire TV. |
| #1001 Personal Servers like Emby | “Ver tudo” e legendas já cobertos na 2.1; falta confirmação em build real com servidor/conta. |
| #1081 Send playback events to addons | #1189 implementa recursos `player`/`library`; falta validação com addon/servidor Stremio real. |
| #1087 webOS 11 HLS stalls/plugin scan timeouts | #1182/#1186 integram scan/DNS/proxy HLS VOD; falta validação na LG B4/webOS 11 e fontes reais. |
| #1124 webOS 2.x TLS/CA failures | #1200 integra relatório de diagnóstico; causa final exige dados da TV e possível build curl+TLS moderno. |
| #1183 Keeps logging out on LG webOS | Correção de pasta persistente integrada; falta build física webOS 22 e novo log do relator. |
| #1212 Arabic metadata/logos reset after restart | #1217 integrada; falta confirmação no aparelho com idioma/conta reais. |
| #1214 Plex incomplete media library | “Ver tudo” cobre filmes na 2.1; séries ainda exigem conta/servidor Plex real e resposta do usuário em build 2.1. |

### B. Lacuna real/diagnóstico ainda dependente de hardware, dados ou decisão técnica — 4

| Issue | Estado |
|---|---|
| #315 `.avi` fails to play | Detecção/entrega estão íntegras; conversão FFmpeg atual é disparada por áudio e não por DivX/MPEG-4. Não há correção segura sem validar bitstream/container em TV Tizen física. |
| #702 App closes and log | Nenhum bug reproduzível em host; v2.0.8 é anterior a hardenings relevantes. Depende de build 2.1/log/exemplo exato para provar se a classe persistiu. |
| #736 DTS/TrueHD→AC3 Tizen 4/5 | Caminho experimental atrás de `NV_TPK40_DTS_EXPERIMENTAL=1` validado apenas em bancada/SDK. Depende de emulador/TV Tizen 4/5 real para CPU, memória, sincronia e áudio. |
| #1000 Torrentio/AIOStreams no streams on Samsung TV | Depende de conta/debrid/addon exato e da mensagem mostrada; .wgt é descontinuado e não tem motor P2P. A hipótese estrutural está documentada, sem patch automático seguro. |

### C. Roadmap, produto, arquitetura, porte ou distribuição — 12

| Issue | Classe |
|---|---|
| #135 Experimental Hisense VIDAA testers | Porte experimental/distribuição e testes de usuários em hardware VIDAA. |
| #260 Optional RTL layout direction | Arquitetura/UI global RTL; texto/BiDi pronto, layout espelhado ainda grande. |
| #304 Apple TV dynamic homescreen | Produto/UX/plataforma Apple TV; rail clássica e dinâmica exigem decisão/implantação separada. |
| #307 IPA port | Porte/distribuição iOS. |
| #342 Optional “Skip Scene” explicit-content button | Produto/dados: botão do player existe para outros segmentos, mas falta fonte confiável de timestamps de cenas. |
| #354 Full TV experience on PC | Porte/produto desktop completo. |
| #695 Native macOS Apple Silicon | Porte/distribuição macOS; em desenvolvimento, sem pacote/data pública. |
| #764 Optional USB write-ahead cache | Feature incompleta: existe download/cache separado, mas ainda não é read-through na reprodução que iniciou o download. |
| #806 Arabic RTL navigation on Shield | Mesma arquitetura grande de #260, com validação específica Android/Shield quando a frente existir. |
| #845 Android TV mixed requests | Guarda-chuva multi-item; italiano resolvido, áudio-offset no Media3 e demais itens dependem de decomposição/decisão/validação. |
| #850 Screen reader/accessibility tree | Feature grande de acessibilidade; requer árvore semântica virtual, piloto provável Android/TalkBack. |
| #961 VIDAA `/tv/` serves old version | Distribuição/deploy do pacote VIDAA, não bug de cliente integrado. |

## Fila recomendada

1. **Não reabrir frentes já integradas.** Primeiro verificar a tabela acima e os comentários exatos na issue.
2. **Assimilar a pendência da #1230:** adaptar `tests/hub_aiostreams_lote1` ao rework HUB-4 sem esvaziar asserts; tratar o `NSAlert` SDL2+ASan do macOS como artefato de ambiente até prova contrária.
3. **Prioridade real de destrave:** publicar/validar builds físicas só com autorização. Uma build 2.1 em LG webOS, Samsung Tizen e Android TV destrava a maior parte das 35 issues do grupo A.
4. **Sem hardware, escolher trabalho seguro:** harnesses restantes, auditorias estáticas, performance medida por bancada, hardening de parser/rede/persistência e documentação — sem tocar T3 e sem mudar visual.
5. **Roadmap grande deve ser decomposto antes de implementar:** RTL (#260/#806), acessibilidade (#850), USB read-through (#764), Android guarda-chuva (#845), porte Apple/macOS/iOS/PC/VIDAA.
6. **#315/#736/#1000/#702 não viram patch especulativo.** Exigem hardware, dados ou decisão técnica específica registrada na issue.

## Referências rápidas

- [Branch `integracao/2.1`](https://github.com/iqui27/nuvio-native-legacy/tree/integracao/2.1)
- [PR aberta #1230](https://github.com/iqui27/nuvio-native-legacy/pull/1230)
- Lote principal: [#1216](https://github.com/iqui27/nuvio-native-legacy/pull/1216), [#1217](https://github.com/iqui27/nuvio-native-legacy/pull/1217), [#1218](https://github.com/iqui27/nuvio-native-legacy/pull/1218), [#1219](https://github.com/iqui27/nuvio-native-legacy/pull/1219), [#1220](https://github.com/iqui27/nuvio-native-legacy/pull/1220), [#1221](https://github.com/iqui27/nuvio-native-legacy/pull/1221), [#1222](https://github.com/iqui27/nuvio-native-legacy/pull/1222), [#1223](https://github.com/iqui27/nuvio-native-legacy/pull/1223), [#1224](https://github.com/iqui27/nuvio-native-legacy/pull/1224), [#1225](https://github.com/iqui27/nuvio-native-legacy/pull/1225), [#1226](https://github.com/iqui27/nuvio-native-legacy/pull/1226), [#1227](https://github.com/iqui27/nuvio-native-legacy/pull/1227), [#1228](https://github.com/iqui27/nuvio-native-legacy/pull/1228), [#1229](https://github.com/iqui27/nuvio-native-legacy/pull/1229), [#1230](https://github.com/iqui27/nuvio-native-legacy/pull/1230)
