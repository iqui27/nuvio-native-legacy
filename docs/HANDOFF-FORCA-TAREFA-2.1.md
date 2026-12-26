# Handoff da força-tarefa — Nuvio 2.1

Documento público de continuidade para outra conta/agente continuar sem depender do chat anterior. Estado conferido por `git fetch origin` e pela API do GitHub em **2026-12-17 17:55 UTC**: `origin/integracao/2.1` em **`b5fa35aff` (ponta; SHA completo no `git log`).**

Neste recorte: **lote completo #1265–#1281 integrado** — todas as PRs mergeadas, fila zerada, nenhuma PR aberta. **Issues abertas: 51.** Nenhuma issue deve ser fechada automaticamente.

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

## Lote novo #1265–#1281 (ponta `b5fa35aff`)

Os SHAs abaixo foram conferidos no `git log --first-parent` da ponta `b5fa35aff`. #1268, #1275 e #1280 integraram como commits diretos (sem merge commit); #1281 entrou na ponta dentro da cadeia de merge do #1272 — verificado por `git merge-base --is-ancestor`.

| PR | Integração na ponta | Resultado verificado |
|---|---|---|
| [#1265](https://github.com/iqui27/nuvio-native-legacy/pull/1265) | merge `3563394b3` | MKV (TASK-232): realinhamento de pós-créditos não ressuscita capítulo recusado — bug real com red/green. |
| [#1266](https://github.com/iqui27/nuvio-native-legacy/pull/1266) | merge `81caa09a9` | Perf lowspec (TASK-220). Validação de bancada/host, não física. |
| [#1267](https://github.com/iqui27/nuvio-native-legacy/pull/1267) | merge `3e038c000` | Rede (TASK-235): esquema da URL inicial restrito a HTTP(S) em todo pedido curl — fecha redirect para esquemas exóticos. |
| [#1268](https://github.com/iqui27/nuvio-native-legacy/pull/1268) | `1cf1b6bf9` (commit direto) | Tests (TASK-236): reativa `login418` — pedido por geração, backoff fatiado e stub de sessão. |
| [#1269](https://github.com/iqui27/nuvio-native-legacy/pull/1269) | merge `8c1b91cac` | Dados (TASK-238): confinamento de nomes de arquivo — path traversal para fora do diretório de dados fechado. |
| [#1270](https://github.com/iqui27/nuvio-native-legacy/pull/1270) | merge `f05adb816` | TPK/webOS (TASK-196): vazamento de contextos `lunaApp` corrigido com harness de regressão (`lunaapp_vida`). |
| [#1271](https://github.com/iqui27/nuvio-native-legacy/pull/1271) | merge `0e7912fe0` | Perf lowspec (TASK-237). Validação de bancada/host, não física. |
| [#1272](https://github.com/iqui27/nuvio-native-legacy/pull/1272) | merge `8737eed95` + `f59c9ac2e` | **Cinema B Fluxo 02: 96 strings traduzidas nos 30 idiomas.** Pendência aberta: prova em TV física e captura de «Seguindo» — não validado em hardware. |
| [#1273](https://github.com/iqui27/nuvio-native-legacy/pull/1273) | merge `00b2488d1` | Descoberta (TASK-243): distância de temporada sem signed overflow — `INT_MIN`/`INT_MAX` de `ParentIndexNumber` hostil estourava `base - alvo`, `-x` e o comparador do qsort; reproduzido sob UBSan, fix em 64 bits + comparador sem subtração. |
| [#1274](https://github.com/iqui27/nuvio-native-legacy/pull/1274) | merge `0536951ad` | Perf lowspec — 14ª rodada (TASK-242). Validação de bancada/host, não física. |
| [#1275](https://github.com/iqui27/nuvio-native-legacy/pull/1275) | `110b8afe4` + `1e2d35c0b` + `17f147089` (commits diretos) | CI/gates (TASK-247): **5 regressões portáteis das rodadas #1262–#1273 conectadas ao gate** + auditoria de workflows; stubs SDL2/GLES2 mínimos tornam o harness `epdist` reproduzível no Linux sem dev packages. |
| [#1276](https://github.com/iqui27/nuvio-native-legacy/pull/1276) | merge `d40e55979` | Worker (TASK-249): tokens `DIAG_TOKEN`/`LOGLINK_TOKEN` comparados em tempo constante (`igualTempoConstante`, SHA-256+XOR) — timing leak fechado; `teste-enquete` reparado (token JWT-shaped); drift `lunaapp_vida` (sentinelas em estáticas). |
| [#1277](https://github.com/iqui27/nuvio-native-legacy/pull/1277) | merge `19fbbfb78` | Perf lowspec — 15ª rodada (TASK-250): `watch_state`. Validação de bancada/host, não física. |
| [#1278](https://github.com/iqui27/nuvio-native-legacy/pull/1278) | merge `0b9735af6` | Proxyts HLS (TASK-256): distância de altura sem signed overflow — `RESOLUTION=1920x-2147483648` hostil estourava `altura - alvo` (`INT_MIN - 1080`) nos dois caminhos de escolha de variante; reproduzido sob UBSan, fix 64 bits saturado. Fuzz 60k em m3u/HLS/MPEG-TS limpo. |
| [#1279](https://github.com/iqui27/nuvio-native-legacy/pull/1279) | merge `794f0e4eb` | Perf — 16ª rodada (TASK-254): `vistoep` indexa episódios por chave — importação/sincronização do histórico sem varredura linear por episódio (teto `VE_MAX` 8000). |
| [#1280](https://github.com/iqui27/nuvio-native-legacy/pull/1280) | `b5fa35aff` (commit direto, ponta) | Música (TASK-257): saneamento da conversão double→int de dur/ano/n em JSON hostil + fuzz eternizado (`musica_hostil`, 30k). |
| [#1281](https://github.com/iqui27/nuvio-native-legacy/pull/1281) | merge `d8e25792e` | **`js_int` saturado em 255 sites/43 arquivos fora do T3** (TASK-258): `(int)js_num(...)` com `1e300` hostil é float-cast-overflow reproduzido sob UBSan; fix centralizado com faixa real bit a bit idêntica. Revisão: comparadores `epNumCmp`/`epParCmp` sem subtração (red/green: base aborta `2147483647 - -2147483648`). |

## Histórico: lote #1262–#1263 (referência anterior)

Os SHAs abaixo foram conferidos no `git log --first-parent` da ponta `29cf402cb`.

| PR | Integração na ponta | Resultado verificado |
|---|---|---|
| [#1262](https://github.com/iqui27/nuvio-native-legacy/pull/1262) | merge `e0cf761ff` | XMLTV (TASK-219): surrogate vira U+FFFD em vez de silêncio — id malformado não colapsa em outro canal; **60.000 casos de fuzz** sob ASan/UBSan limpos. Validação de bancada/host, não física. |
| [#1263](https://github.com/iqui27/nuvio-native-legacy/pull/1263) | `29cf402cb` | TASK-225: portabilidade macOS do harness `diario_exportacao` — o link com `-g` emite `.dSYM` ao lado do binário e derrubava a asserção de conjunto exato de arquivos (invisível no Linux do CI). Red reproduzido, green normal+ASan no padrão `recresp.sh`/`reacao.sh`. Auditoria sync/backup/diário/pareamento limpa: snapshot parcial nunca substitui a última cópia boa, exportação CSV com defesa de injeção de fórmula de planilha, pareamento com validade conferida em double antes do cast. |

## Histórico: lote #1257–#1260 (referência anterior)

Os SHAs abaixo foram conferidos no `git log --first-parent` da ponta `2147b5174`.

| PR | Integração na ponta | Resultado verificado |
|---|---|---|
| [#1257](https://github.com/iqui27/nuvio-native-legacy/pull/1257) | merge `01e2c6e6d` | Perf lowspec — 10ª rodada (TASK-199): contagem/snapshot da Biblioteca sem varreduras repetidas; testes dedicados `test(conta)` cobrindo o teto linear do snapshot e a contagem, com dublê do sync religado. Validação de bancada/host, não física. |
| [#1258](https://github.com/iqui27/nuvio-native-legacy/pull/1258) | merge `7c1eae28f` | CI (TASK-209): corrige referência quebrada `tests/versao_207.sh` → `versao_208.sh` no workflow `dv7-dts-webos.yml`. Sem produto, sem T3. |
| [#1259](https://github.com/iqui27/nuvio-native-legacy/pull/1259) | merge `d3adcb6b5` | Perf lowspec — 11ª rodada (TASK-207): poda/ingestão da Biblioteca sem relances quadráticos (`perf(conta)`), presença fora do teto explícita, com medição dedicada da ingestão. Validação de bancada/host, não física. |
| [#1260](https://github.com/iqui27/nuvio-native-legacy/pull/1260) | `2147b5174` | TASK-218: **eterniza em regressão portátil determinística** os três fuzzes das auditorias — UTF-8/bidi/busca (overlong, surrogate, continuação solta, truncamento mid-multibyte, buffers 0–128), `aiojson` (HTML 502, profundidade 4.000 contra o teto 64, tipos trocados, paths hostis) e `corviva_extrair` (guardas NULL/dims/pitch, 1×1 preto/branco/alpha-zero sem NaN, logo transparente, pitch folgado). `test-fuzzhostil218` no gate portátil em **1,00 s** (teto 2 s), sem SDL/GLES, `detect_leaks` só no Linux. Red provado: sem a guarda de pitch o ASan dispara `stack-buffer-overflow` na hora. Gates portátil `PASS=19 FAIL=0` e macOS `PASS=13 FAIL=0`. |

## Histórico: lote #1250–#1255 (referência anterior)

Os SHAs abaixo foram conferidos no `git log --first-parent` da ponta `7fba5dcd6`.

| PR | Integração na ponta | Resultado verificado |
|---|---|---|
| [#1250](https://github.com/iqui27/nuvio-native-legacy/pull/1250) | merge `7d92cef05` (+`3808da0c7`) | Wraparound de ticks (TASK-189): `SDL_GetTicks` embrulha em 49,7 dias (uint32) e os prazos calculados por comparação direta falhavam após o wrap em cache de artes, `tex_cache`, atualização e trailer — correção por aritmética de diferença de ticks que atravessa o wrap. Bug real reproduzido com regressão red/green; validação de host, não física. |
| [#1251](https://github.com/iqui27/nuvio-native-legacy/pull/1251) | merge `addc335aa` (+`9aeb22810`) | Segfault do `android_speed_room` investigado (TASK-192): **confirmado como artefato de harness** — não reproduz com fixture correto nem na ponta nem no commit da época da varredura (`5808b021a`), inclusive no replay exato do caminho "NvPlayer indisponivel"; o crash da varredura veio da religação ad hoc com dublês noop violando contratos de retorno/out-param. Drift real reparado na raiz: `android_speed_room` linka os objetos reais `farolerro`/`farolanel`/`fontesonda`, fixture ganha mutexes pthread de verdade (prova mais forte: JNI corre em paralelo no replay) e modo `SANITIZE=1`. 3× normal + ASan/UBSan limpos; gates `PASS=29 FAIL=0`. |
| [#1252](https://github.com/iqui27/nuvio-native-legacy/pull/1252) | merge `0f4f3f5ec` (+`530ef2c0c`, `c8af661e9`, `4a3d3b881`, `5a31612d5`) | Perf lowspec (TASK-191): mescla da Biblioteca sem varreduras quadráticas — **−99,5% / ~190× no Android offline** — com propagação atômica de retomada revalidada (`test(servidores)` dedicado). Zero mudança visual, sem tocar T3. Validação de bancada/host, não física. |
| [#1253](https://github.com/iqui27/nuvio-native-legacy/pull/1253) | merge `e7c8353ff` (+`521e53fc8`) | Camada nativa Apple auditada 100% limpa (TASK-197) — `video_apple.m`/`desktop_mac.m`/`ios.m`/`http.inc`/`trailerapple.c`: KVO/observers balanceados, sem ciclo de retenção/UAF em blocos e time observers do AVPlayer, MRR com aritmética de retain correta, zero warnings Apple Clang nos SDKs macOS 26.5 e iPhoneOS 26.5. A PR leva só a religação do `video_apple_contract` no host macOS (drift de include; red/green verificado + sanitizer). Compilação/harness macOS não é validação física em iOS/iPad/Apple TV. |
| [#1254](https://github.com/iqui27/nuvio-native-legacy/pull/1254) | `72b4a74b8` | **Fix real** de vazamento de GlobalRef JNI (TASK-195): quando `resolverMetodos` falha na casca antiga do NvPlayer Android, a referência global da classe vazava; restante da ponte JNI auditado limpo. Validação de host/offline, não física. |
| [#1255](https://github.com/iqui27/nuvio-native-legacy/pull/1255) | merge `7fba5dcd6` (+`f6e779b39`) | Curadoria dos 3 harnesses Android remanescentes da TASK-168 (TASK-198): **nenhum bug de produto em nenhum** — `video_android_janela` (drift de link; mutexes pthread reais no fixture), `video_android_retomada` (idem + dublês honestos das bordas de fonte de sessão, contrato documentado do cacheboost), `afr_android` (drift de contrato frente a redesign deliberado: invariante real agora é o trio AFR/tunneling/barras-pretas adjacente depois do decoder DTS; SKIP explícito e ruidoso do replay JVM sem a cadeia Kotlin/Gradle, nunca verde fingido). Normal + ASan/UBSan limpos; gates `PASS=30 FAIL=0`. Harness não é validação física em TV Android. |

## Histórico: lote #1241–#1246 (referência anterior)

Os SHAs abaixo foram conferidos no `git log --first-parent` da ponta `198a7f719`.

| PR | Integração na ponta | Resultado verificado |
|---|---|---|
| [#1241](https://github.com/iqui27/nuvio-native-legacy/pull/1241) | `2ca3d2af8` (+`9c0e9535d`, `c1f3c3fe4`, `4af5b9f8d`) | Isolamento de perfis (TASK-175): `sync_trocar_perfil()` descarta o catálogo publicado pelo perfil que saiu antes da abertura do destino — antes o catálogo de um perfil vazava na troca real. Red reproduzido na base nas duas direções (2→1 e 1→2); regressão `hist_semlogin` ampliada PASS, inclusive `SANITIZE=1`; gates portáteis `PASS=16 WARN=0 SKIP=0 FAIL=0`. Dois harnesses portados para rodar sem SDL. Sem T3, sem mudança visual. Validação de host, não física. |
| [#1243](https://github.com/iqui27/nuvio-native-legacy/pull/1243) | `6871b653d` | Test-only: porta o `detect_leaks` do `dvr_corrompido` — inexistente no ASan do macOS — mantendo a prova de leak onde o sanitizer suporta. |
| [#1244](https://github.com/iqui27/nuvio-native-legacy/pull/1244) | `d4eb6d344` + `691375c39` | Perf lowspec (TASK-176): cache de categorias sugeridas da Live TV (`livecat.c`) ganha índice hash de endereçamento aberto — antes cada consulta varria até 3.000 entradas com `strcmp`, canal a canal na carga do guia. Bancada reproduzível `tests/livecat_bench.sh`: carga de 3.000 nomes **12,18 ms → 0,14 ms (−98,9%, ~87×)** e 2.000 consultas com variantes **9,17 ms → 0,86 ms (−90,6%, ~10,7×)**, digests idênticos nos dois. Índice com teto fixo de 16 KiB; se o malloc falhar cai no percurso linear com a mesma saída. Gates portáteis `PASS=16 FAIL=0` (WARN só de disco) e macOS registrados na PR. |
| [#1245](https://github.com/iqui27/nuvio-native-legacy/pull/1245) | `294b1564d` | Tempo reentrante (TASK-180): elimina `localtime`/`gmtime`/`strtok` não-reentrantes do core — estado estático compartilhado entre fios substituído pelas variantes `_r`/seguras. Sem mudança de comportamento observável. |
| [#1246](https://github.com/iqui27/nuvio-native-legacy/pull/1246) | `198a7f719` (+`930e098b5`) | OOM (TASK-181): cópia dos filtros de grades extras de EPG tornada atômica sob falha de alocação. Red reproduzido na base `294b1564`: injeção de falha de `strdup` terminava em `SIGSEGV` (rc=139) — um `strdup` negado virava NULL no vetor ordenado e o `bsearch` da filtragem dereferenciava no fio do EPG. Green: `tests/epg_extra_oom` normal e `SANITIZE=1` PASS; regressão registrada nos gates portáteis (`PASS=17 WARN=0 SKIP=0 FAIL=0`). Sem SDL/GLES, sem `detect_leaks` no Darwin. |

## Histórico: lote #1232–#1240 (referência anterior)

Os SHAs abaixo foram conferidos no `git log --first-parent` da ponta `c22194be3`.

| PR | Integração na ponta | Resultado verificado |
|---|---|---|
| [#1232](https://github.com/iqui27/nuvio-native-legacy/pull/1232) | `62b02ae1e` | Segurança (TASK-166): `mascarar()` do log exibido na TV passa a cortar `usuario:senha@` do userinfo — vazava credencial de painel IPTV em foto da tela; a exportação por QR/nuvem já cortava. Regressão `registro_mascara` red/green verificada sob ASan/UBSan; gates `PASS=11 FAIL=0`. Auditoria de rede/proxies/redação sem outros achados: bind loopback, timeouts universais, anti-stall, teto de resposta e TLS verificado já estavam corretos. |
| [#1233](https://github.com/iqui27/nuvio-native-legacy/pull/1233) | `a9faa91fe` | Perf (TASK-164): mescla Trakt de watchlist/coleção com índice temporário por IMDb exato em vez de varredura linear por item; fallback linear preservado sem memória. Bancada reproduzível na PR. Sem mudança visual/T3. |
| [#1234](https://github.com/iqui27/nuvio-native-legacy/pull/1234) | `877ae00e9` + `f25dc5c88` | TSan: corrige data race real confirmada por ThreadSanitizer na leitura da bandeira de cancelamento de rede (leitura passa a ser atômica) e adiciona regressão `SANITIZE=thread`/`SANITIZE=1` ao harness do proxyts, que também deixa de linkar SDL2 em qualquer modo sanitizer. |
| [#1235](https://github.com/iqui27/nuvio-native-legacy/pull/1235) | `e2a97a733` | Test-only (TASK-168): reativa o contrato de throttle de repeat do `hub_aiostreams_lote1` — drift de harness frente ao HUB-4 (relogio congelado no shot mode impedia a semeadura por timestamp), sem enfraquecer asserts. Fecha a pendência de motion documentada na #1230. |
| [#1236](https://github.com/iqui27/nuvio-native-legacy/pull/1236) | `024f460cf` | Build audit (TASK-171): CMake do Android/iOS passa a levar `NV_LOGLINK_TOKEN` (upload de log ficava sempre indisponível nessas duas plataformas) e iOS/NSURLSession preserva corpo binário. Validação de build, não física. |
| [#1237](https://github.com/iqui27/nuvio-native-legacy/pull/1237) | `1a4350082` | UBSan (TASK-170): satura cast de duração enorme em `streamfitdur.c` — 1 UB aritmético real confirmado + regressão. O outro item da TASK-170 já estava corrigido na ponta por `0368d36de`. |
| [#1238](https://github.com/iqui27/nuvio-native-legacy/pull/1238) | `5400144ec` | Test-only (TASK-168): reativa 4 harnesses de host — `android_ass910`, `atualizacao_tpk`, `mkvass_709_tpk` (include SDL2, classe da #1225) e `rede_release_redirect` (contrato alinhado ao endurecimento deliberado de redirects; invariantes de segurança intactos). |
| [#1239](https://github.com/iqui27/nuvio-native-legacy/pull/1239) | `b7f885e7d` + `a73601d8a` + `314f131b1` + `c22194be3` | Perf (TASK-169): reconciliação de Salvos e da biblioteca da conta aplica ids em lote no catálogo com índice temporário por id-base em vez de reler o catálogo por item; destrava o fallback linear do lote. Testes de cobertura para ids de episódio e título oculto incluídos. |
| [#1240](https://github.com/iqui27/nuvio-native-legacy/pull/1240) | `8458112c0` (+`51ccc61ca`) | Resiliência (TASK-172): dois defeitos reais de disco/rede corrigidos — leitor de `dvr-agenda.txt` legado/truncado consultando coluna não preenchida e resistência a ENOSPC/disco corrompido. Reproduzidos em host antes da correção. |

## Auditorias concluídas 100% limpas — sem PR por não haver bug

As auditorias desta rodada fecharam **sem nenhum bug de produto reproduzido**; ficam registradas aqui para ninguém refazer o trabalho:

**Rodada pós-#1263 (7 auditorias — total 31 limpas, ponta `b5fa35aff` e anteriores imediatas):**

- **TASK-245 — `snprintf`/`sscanf`/`strncpy` fora do T3:** truncamentos e terminações auditados limpos, sem bug reproduzível.
- **TASK-246 — ctype/`realloc`/shifts/`abs(INT_MIN)`:** 116 chamadas ctype inventariadas (padrão dominante já `unsigned char`/`int` de decode UTF-8; único caso real marginal sem impacto comprovável nas libcs alvo); 9 sites de realloc todos no idioma seguro `nv = realloc(v, ...)`; shifts/abs em domínios limitados. Sem PR.
- **TASK-248 — legendas SRT/ASS/charset/BOM:** **32.000 iterações de fuzz** sob ASan/UBSan nos parsers reais — timestamps extremos, tags hostis, `\p` gigante, BOM/UTF-16 truncado, surrogates — zero. PGS/gzip já cobertos nas TASKs 229/226.
- **TASK-251 — Worker `servidor/tv/` + `/v1/proxy` + `nuvio-juntos`:** SSRF fechado e verificado empiricamente em Node (formas hex/octal/decimal/trailing-dot de IPv4 normalizam antes do crivo `ipv4Reservado`; redirects re-crivados a cada salto; IPv6 literal rejeitado); open-proxy/tetos/injeção de headers limpos; bilhetes HMAC com verify de plataforma constant-time; testes 30/30 + VIDAA verdes.
- **TASK-252 — camada nativa Android (fora do escopo da #1254):** manifest/componentes/deep-links/FileProvider limpos; zero receivers/display-listeners para vazar; ExoPlayer com listeners removidos antes do release; 122 sites `ExceptionCheck`/`ExceptionClear` nas bordas JNI; design self-kill em `onDestroy` torna leak pós-destroy impossível por construção.
- **TASK-253 — nativos Tizen/webOS (fora o `lunaApp` da #1270):** harnesses `lunaapp_vida`/`rede_tpk728_lifecycle`/`canal_tpk_eof` verdes; invalidação por contador de geração end-to-end no TPK; FDs/threads pareados; manifests consistentes. Dois harnesses impossíveis na VM por toolchain ausente (emcc/libavformat) — lacuna de ambiente documentada.
- **TASK-255 — clientes C Debrid/Trakt/Simkl/MDBList/TMDB/AIOStreams/addons:** **50.000 iterações de fuzz** — `aiojson` 30k (surrogates, unicode escapado malformado, `1e999`, 300 níveis, dup keys) + splices 20k — zero. `urlenc` bounded, truncamento de `Authorization` aritmeticamente impossível, 401/403/429 sem retry inútil.

**Rodada pós-#1261 (9 auditorias — ponta `29cf402cb` e anteriores imediatas):**

- **TASK-222 — proxyHeaders/URLs relativas/HLS:** CRLF impossível por construção nas duas vias (controles literais rejeitados no decode do addon; escapes JSON nunca desescapados), gigantes bounded 96/320/512, `//evil.com` nunca vira cross-host, redirects endurecidos na #1238. HLS já coberto pelos 12.336 casos da TASK-174.
- **TASK-223 — SRT/VTT/ASS:** probe hostil sob ASan/UBSan — overflow de horas, negativos, invertidos, lixo no meio, BOM+CRLF: cada cue patológico cai isolado; `entidade` in-place linear (escrita ≤ leitura, tags abertas sem loop nem quadrática); busca binária com janela bounded pela maior duração. Amplia os 12.727 casos da TASK-174.
- **TASK-224 — manifests Stremio/magnet/Debrid/Jellyfin/Plex (sessão paralela):** **70.000 casos de fuzz** sob ASan/UBSan — zero crash/OOB/UB/leak.
- **TASK-226 — gzip/Base64/Hex/QR/JSON (sessão paralela):** **44.000 casos** — gzip/zlib bombs com teto de descompressão, Base64/Hex truncados, QR hostil — zero.
- **TASK-227 — parsers de release/metadados de stream:** **4.000 releases hostis** (tokens gigantes, `99999999999999999999GB`, NaN/Inf, seeders absurdos) — 3.428 extraídas sem crash/UB, linear 4,2 ms/caso; `tamanhoMB()` com guarda `isfinite && < LONG_MAX`, `bytesExatos()` com pré-checagem de overflow, comparadores lexicográficos transitivos.
- **TASK-228 — Trakt/Simkl/MDBList/TMDB/Cinemeta/RPDB:** IDs externos sempre percent-encoded por segmento de path, paginação com três proteções, `js_ms_iso` com contagem exata de dígitos e validação de calendário, OAuth sem segredo em log.
- **TASK-229 — MKV/EBML + PGS/VobSub/DVBSub (sessão paralela):** **42.000 casos de fuzz** sob ASan/UBSan — zero.
- **TASK-230 — layout de texto/wrap/truncamento/atlas de glifos:** terminação do wrap provada por construção (progresso ≥ 1 byte por iteração), truncamento com reticências UTF-8-aware em dois níveis (nunca corta multibyte), nenhuma divisão por `largura_max`, teardown do atlas sem UAF (tag+slot+identidade), invalidação integral em troca de idioma/escala.
- **TASK-231 — animações/molas/vidro/blur/accent:** `anim_dt_contador` nunca produz NaN nem salto (freq zero→0, relógio não-monotônico→0, suspend/resume→clamp), mola2 em forma fechada com `dt` clampado a 50 ms, 34 guardas de dimensão no gfx.c com divisor estruturalmente ≥ 1, accent fallback `#c93c87` confirmado (nunca branco).

**Rodada pós-#1256 (15 auditorias, ponta `2147b5174` e anteriores imediatas):**

- **TASK-200 — portabilidade 32-bit ARMv7:** DVR integralmente 64-bit, todas as classes de truncamento `long`/`size_t`/`off_t`/timestamps limpas. Nenhuma truncação reproduzível.
- **TASK-202 — tetos de cache/eviction sob low-RAM e soak:** tudo orçamentado por plataforma (arte com teto dinâmico proporcional ao espaço livre, EPG/tex cache com tetos fixos) — nenhum crescimento não orçado.
- **TASK-203 — UTF-8/bidi/busca:** **40.000 casos de fuzz** sob ASan/UBSan, zero crash/OOB/UB. Eternizado como regressão na #1260 (`test-fuzzhostil218`).
- **TASK-204 — retomada/scrobble/intro-skip/auto-next:** auditado limpo, sem bug reproduzível.
- **TASK-205 — PIN/trava/logout/refresh OAuth:** trava por geração invalidando operações em voo, hash salgado constant-time, cascata de logout completa, refresh com distinção invalid_grant×transporte e backoff. Nenhum segredo em log além do já corrigido na #1232.
- **TASK-206 — servidores locais/proxy/pareamento/LAN:** **647 requisições TCP hostis ao vivo** contra o servidor real sob ASan/UBSan — zero crashes; lockout anti-força-bruta disparou como projetado. Bind correto por função, teto de header 8 KB, deadline 5 s, `MSG_NOSIGNAL` universal, wakepipe+join no teardown.
- **TASK-208 — varredura `-O2` estrita (`-Wall -Wextra -Wformat=2` e dataflow):** **571/571 arquivos `.c` fora do T3 compilam standalone, zero** `-Wuninitialized`/`-Wreturn-type`/`-Wnull-dereference`/`-Warray-bounds`. O que disparou triado caso a caso: fallthroughs todos no vendor QuickJS, guardas redundantes mas corretas, ruído de formato i18n já validado pelo gate.
- **TASK-210 — entrada/janela/HiDPI/gamepad/desktop:** FBOs clampados a mínimo 1×1, escala de UI em faixa, gamepad plug/unplug no padrão exato do manual SDL (sem handle pendurado downstream), paths `_WIN32` completos, crash handler async-signal-safe.
- **TASK-211 — parsers de resposta externa (Stremio/Debrid/Plex/Jellyfin/TMDB/OpenSubtitles/MDBList/Simkl):** **30.000 casos de fuzz** no `aiojson` sob ASan/UBSan — zero. HTML 502 nunca parseia como JSON; URLs com RFC-3986 byte-level; paginação com três proteções independentes. Eternizado na #1260.
- **TASK-212 — imagem/arte/corviva/WebP/JPEG:** **26.000 casos** — 6k corviva sob ASan+UBSan completo, 20k decoders sob UBSan (ASan+SDL2 dylib trava pre-main no macOS — artefato de host documentado). Toda superfície devolvida validada, guarda de entrada exemplar. Eternizado na #1260.
- **TASK-213 — camada Kotlin/Media3/ProGuard/Manifest Android (13.665 linhas, 46 testes):** release assíncrono com evidência medida em TCL real (7470 ms de bloqueio evitado), callbacks com identidade de holder+id de sessão, pacote inteiro preservado no R8 (nenhum método JNI minificável), AFR null-safe idempotente.
- **TASK-214 — revarredura das 40+ issues abertas contra a ponta:** **zero corrigível em host fora do T3**. As duas candidatas investigadas a fundo: #1212 (núcleo na decisão de renderização do T3; camadas fora do T3 já corretas) e #722 (limitação de metadado do Torrentio — não declara faixas por arquivo). Restante: hardware físico, conta externa, T3 ou decisão de produto.
- **TASK-215 — i18n 13.689 entradas × 30 idiomas:** gate verde nas 10 classes (ordem strcmp, marcadores printf, cmap dos TTF embarcados, escrita própria não-latina). Plural por design `(s)` deliberado. Fonte única `idiomacod.h` com ISO 639-1/BCP-47/decimal corretos.
- **TASK-216 — seleção automática de faixas/offsets/`ajustes` corrompidos:** ISO-639-2 B/T completo (`pob/por/ptb/br`→pt, `fre/fra`→fr, `ger/deu`→de, `spa/esp`→es), forced/SDH com hierarquia #287, offset clampado ±`LU_ATRASO_MAX`, todo valor de disco/nuvem passando por `limita()` (fora da faixa cai no padrão — com teste de regressão dedicado).
- **TASK-217 — varredura hunk-por-hunk de todas as PRs abertas:** **zero PRs históricas abertas** fora a #1258 em curso — fila 100% drenada, nada não portado fora do T3.

**Rodada pós-#1255 (3 auditorias, ponta `7fba5dcd6` e anteriores imediatas):**

- **Sandbox QuickJS / JSValue / pontes nativas:** limites de memória (48 MB) e pilha (1 MB) com interrupt handler ativo; **sem ponte nenhuma para FS/system/popen** exposta ao JS dos addons; superfície SSRF das chamadas de rede do runtime limpa. Nenhum escape reproduzido.
- **Fuzz de parsers intro-skip / DVR / Xtream / M3U / XMLTV:** **41.176 casos novos** sob ASan+UBSan — zero crash/OOB/UB/leak/hang. Amplia o corpus da TASK-174 (32.110) para os parsers de pulo de intro, agenda DVR e contas Xtream.
- **Vazamento de FDs / sockets / opendir / pipe / handles curl:** contagens estáveis sob ciclos longos — persistência **4→4 em 300 ciclos**, rede/curl **5→5 em 200 ciclos** sob ASan/UBSan. Nenhum crescimento de descritor.

**Rodada pós-#1246 (7 auditorias, ponta `198a7f719` e anteriores imediatas):**

- **TASK-173 — escape JSON / percent-encoding de URL / truncamento UTF-8:** escritor `jsw` validado empiricamente com round-trip exato de 9 entradas hostis (aspas, barras, controles `0x01-0x1f`, PT-BR, árabe, emoji) pelo próprio leitor `js.c`; escapers consistentes em todo caminho com string de usuário (sync/atividade/recomenda/juntos/enquete/guiav5ui); `farolredator` sem tipo de texto livre (whitelist de schema é o escape); encoders RFC-3986 byte-level corretos em busca TMDB/Trakt/metaprov/peca/Stremio e credenciais Xtream nos 3 pontos (senha com `&`/`#`/`=` não quebra); truncamento UTF-8 consciente de fronteira de codepoint em `frasePrimeira`, `lerTextoEm2`, `bidi` e `farolbuscaparse`.
- **TASK-178 — libcurl timeouts/retries/backoff/cancelamento/cleanup:** `opcoesComuns` aplica timeout total+conexão universais com NOSIGNAL/TCP_KEEPALIVE; o único caminho sem teto total é streaming contínuo deliberado com watchdog de stall; 429 com teto em todos os módulos; cache negativo IPv4 com TTL; retry loops periféricos todos com cap; `curl_slist` criado/liberado por hop sem vazamento; multi/easy lifecycle correto no cancelamento. Verificação empírica: `rede_parada`/`rede_reuso`/`rede_pedido`/`d1_775_cancel` rc=0.
- **TASK-179 — seleção automática áudio/legenda, retomada/próximo episódio, fallback de fontes:** variantes regionais pt-BR×pt-PT e es-419×es-ES resolvidas por `ling_afinidade` com desempate por nome de faixa (#777); memória exata por título > similaridade > cascata de preferências; especiais S00 não avançam série; âncora absoluta de anime só quando afirmada; posição de retomada clamped; `fontefalha` com registro de links tentados e tetos — URL descartada nunca repete, loop infinito impossível. Empírico: `posplay`/`posplay_recuo`/`fontefalha`/`legenda2` rc=0.
- **TASK-183 — caches de disco/eviction/TTL/.tmp órfãos/sanitização:** cache de arte com teto dinâmico proporcional ao espaço livre (statvfs por gravação), piso, reserva de 128 MB, eviction LRU com histerese e retry ENOSPC; EPG com TTL de 12 h e tetos por plataforma; sistema de lote atômico com diário/journal e recuperação de crash com flock + identidade de inode; varredura de órfãos de contas removidas; nomes de arquivo hash+extensão validada — path traversal impossível por construção. Empírico: `cachearte-native` PASS.
- **TASK-184 — protocolos Stremio/Trakt/MDBList/Simkl/Debrid:** encerrada limpa, sem bug reproduzível.
- **TASK-185 — trava de perfis/PIN/IME/D-pad:** PIN verificado no servidor, nunca armazenado nem logado; desbloqueio com escopo por geração+identidade+sessão (aprovação tardia descartada); Back/cancelamento incrementa geração e zera o PIN — sem bypass; backspace UTF-8 por codepoint nos dois editores; `teclavoltar` unificado. Empírico: `buscanorm`/`busca_teclado`/`ajustes_pin_conta`/`teclavoltar` rc=0.
- **TASK-187 — encoding de legendas/fontes não-latinas/cues:** conversão UTF-16 LE/BE com surrogates e truncamento seguros validada sob ASan+UBSan com probe hostil (8/8 cenários UTF-8 válido, zero crash); heurística cirílico×árabe CP1251/1256 + grego/turco explícitos; fallback de fonte por escrito (tailandês/hebraico/árabe) com overrides ASS; cues reordenados por qsort, sobreposição por busca binária com janela de maior duração, troca de faixa por contador de geração. Empírico: `legenda2`/`legenda_arabe751`/`legenda_atraso_sinal`/`legenda_auto_regional`/`legenda_ass` rc=0.

**Rodada anterior (ponta `c22194be3`):**

- **TASK-167 — LeakSanitizer e descritores de arquivo:** estáveis em 9 ciclos longos + 47 harnesses, sem crescimento de leak/descritor. Nota: o ASan do macOS não suporta `detect_leaks`; a validação LSan foi feita onde suportado.
- **TASK-168 — varredura completa de 794/794 harnesses de host:** zero bugs de produto. 233 passaram de primeira; as 560 falhas foram classificadas: 253 timeouts (142 shots de app inteiro em GL por software + artefato ASan+SDL2 `dllinit`→`NSAlert` do host macOS), 87 com caminhos fixos do dono (`/Volumes/ExternalSSD`, `/home/ubuntu`), ~61 drift de link em camadas profundas (sense/sync/servidores — stub neutro esvaziaria a prova), ~18 include-sdl2 triviais restantes, 10 SDK ausente (JDK/Gradle/GLES), 9 asserts — todos drift de contrato frente a redesigns deliberados (ajustes, biblioteca agrupada, kit/merge) ou mortos por reorganização. Achado operacional: `timeout` matando o `cc` no meio da compilação do `idioma.c` (44 MB/objeto) vaza `idioma-XXXXXX.o` em `/tmp` — foi o que encheu o disco na TASK-154. Pendências da varredura **já resolvidas** nas rodadas seguintes: o segfault do `android_speed_room` foi confirmado artefato de harness (#1251, TASK-192) e os 3 harnesses remanescentes (`video_android_janela`, `video_android_retomada`, `afr_android`) foram curados sem bug de produto (#1255, TASK-198); restam o link-drift de camadas profundas e os include-sdl2 para curadoria futura.
- **TASK-174 — fuzzing estruturado sob ASan/UBSan: 32.110 casos limpos**, zero OOB/UAF/UB/crash/loop infinito: legendas SRT/VTT/ASS (12.727 — charset Latin-1/UTF-16/BOM, NUL no meio, linhas de 1 MB, tags abertas, timestamps patológicos), M3U/M3U8 (3.259 — EXTINF truncado, aspas abertas, URLs vazias/relativas), XMLTV/EPG (3.788 — streaming em pedaços aleatórios, gzip truncado/corrompido, entidades malformadas, datas inválidas, 58k callbacks), proxyTS playlist/pacotes TS 188B (12.336 — live/VOD/master, EXT-X-KEY/IV, pxJuntar com `../`, mutação binária de PAT/PMT). Leak detection não roda no ASan do macOS (escopo LSan é a TASK-167). Os 4 drivers de fuzz **não foram commitados** por decisão do ticket ("sem PR vazia"); se quiser a infraestrutura como regressão permanente, é uma PR de testes pura.

## Histórico: lote #1216–#1230 (referência anterior)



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

Consulta às 2026-12-17 12:18 UTC em `iqui27/nuvio-native-legacy`: **0 PRs abertas** — nem mesmo a deste handoff ainda existia no momento da consulta. Todas as PRs de trabalho da rodada foram mergeadas. A TASK-217 varreu a fila hunk por hunk contra a ponta: **nenhuma PR histórica com código válido não portado fora do T3** — a fila está 100% drenada.

| PR | Estado | Dono/frente | O que é |
|---|---|---|---|
| — | — | — | Nenhuma PR aberta no recorte. |

A [#1230](https://github.com/iqui27/nuvio-native-legacy/pull/1230) foi mergeada em fast-forward às **2026-12-17 05:32:19 UTC** como `8d275cede`; desde então entraram o lote #1232–#1240 (16 commits), o lote #1241–#1246 (6 commits de trabalho) e o lote #1250–#1255 (6 PRs de trabalho). Referências antigas a #1019/#1161/#1211 estão obsoletas: #1019 já foi mergeada, #1161 foi fechada sem merge e #1211 foi mergeada.

## Frentes paralelas em andamento

Estas são frentes de coordenação, não autorização para editar arquivos reservados:

- **Triagem do Lote 2.1 / hardening:** entregou na rodada pós-#1249: #1250 (wrap de ticks 49,7 dias), #1251 (speed_room artefato), #1253 (camada Apple limpa + contrato religado) e #1255 (curadoria dos 3 harnesses Android), além das auditorias limpas TASK-173/178/179/183/184/185/187 e das novas TASK de sandbox QuickJS, fuzz ampliado (41.176 casos) e vazamento de FDs — todas sem bug de produto. Não tem PR aberta no recorte.
- **Frente Android JNI (TASK-195):** entregou #1254 — fix real de vazamento de GlobalRef JNI na falha de `resolverMetodos` da casca antiga; restante da ponte auditado limpo.
- **Frente perf lowspec (TASK-191):** entregou #1252 — mescla da Biblioteca −99,5% / ~190× no Android offline com propagação atômica de retomada, zero mudança visual.
- **Frentes em curso neste momento (sem PR aberta ainda):** TASK-196 (auditoria Tizen TPK + webOS IPK), TASK-220 (12ª rodada de otimização fora do T3) e TASK-232 (máquina de estados do player/seek/capítulos/skip-intro). Coordenar antes de tocar nos mesmos arquivos. Encerradas nesta rodada: XMLTV/M3U/Xtream/DVR (TASK-219, entregou #1262), sync/backup/diário/pareamento (TASK-225, entregou #1263), manifests/Base64/gzip (TASK-224/226, limpas), release/streams (TASK-227, limpa), APIs externas (TASK-228, limpa), MKV/EBML/PGS (TASK-229, limpa), texto/atlas (TASK-230, limpa) e animações/vidro (TASK-231, limpa).
- **Nuvio Catalog Test:** catálogo, addons, persistência/localização e análise estática; entregou #1217, #1226 e a perf de catálogo #1239. Não tem PR aberta no recorte.
- **Revisão Visual Nuvio 2.1:** performance/visual/host-macOS; entregou #1216, #1220, #1223, #1229 e #1233. Não tem PR aberta no recorte.
- **Nota de ambiente (permanente):** o artefato de host macOS em que binários SDL2+ASan/TSan abrem `NSAlert` ou travam no dyld antes do `main` segue caracterizado como ambiente, não produto.

## Separação honesta de validação

### O que está provado em host/bancada

- Gates portáteis repetidamente `FAIL=0` nas PRs acima; na #1228 o resultado foi `PASS=12 WARN=0 SKIP=0 FAIL=0`.
- Harnesses reativados: 17 de addons no lote #1218 e 64 de host nas #1222/#1225, com sanitizers onde suportado.
- Varredura TASK-151: zero achados de memória/UB/leak nos 82 harnesses core registrados.
- Sanitizers na rodada: TSan concluído (TASK-163, com a race real de cancelamento corrigida na #1234), LSan concluído limpo (TASK-167), ASan/UBSan em fuzz de 32.110 casos limpo (TASK-174) e varredura de 794 harnesses completa (TASK-168). Nas rodadas seguintes fecharam limpas as auditorias TASK-173/178/179/183/184/185/187, a sandbox QuickJS/JSValue/pontes nativas, o fuzz ampliado de 41.176 casos (intro-skip/DVR/Xtream/M3U/XMLTV sob ASan+UBSan) e a estabilidade de FDs/sockets/handles curl em ciclos longos (detalhes na seção de auditorias). Na rodada pós-#1249, o fix real de wrap de ticks (#1250) e o de GlobalRef JNI (#1254) foram provados em host/offline — não são validação física em TV.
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
2. **Pendência absorvida:** o `hub_aiostreams_lote1` já foi adaptado na #1235 — não repetir. Tratar o `NSAlert` SDL2+ASan do macOS como artefato de ambiente até prova contrária.
3. **Prioridade real de destrave:** publicar/validar builds físicas só com autorização. Uma build 2.1 em LG webOS, Samsung Tizen e Android TV destrava a maior parte das 35 issues do grupo A.
4. **Sem hardware, escolher trabalho seguro:** a fila de hardening/auditoria grande está esgotada (TSan/LSan/ASan/fuzz/estática/persistência, escape/encoding/concorrência/caches/protocolos/entrada, sandbox JS, FDs, ctype/realloc/shifts, legendas, clientes C de serviços, pipeline HLS/MPEG-TS e a classe aritmética de dados externos — todos concluídos; ver tabelas de auditorias limpas). Restam: os ~18 harnesses include-sdl2 triviais e ~61 de link-drift em camadas profundas documentados na TASK-168 (curadoria de stubs, não mecânico — ver #1251/#1255 como modelo do padrão de reparo), performance medida por bancada e documentação — sem tocar T3 e sem mudar visual.
5. **Candidato real medido na TASK-259:** `guia_canais_recentes()` em `src/guia.c` — 64 recentes × 30.000 canais = **~11,3 ms por chamada** na varredura linear, pronto para reaproveitar o índice `canalIndice` de `guia_variantes.inc`. Perf medida com repro antes/depois, sem mudar comportamento.
6. **Pendência de deploy (T3/dono):** confirmação do deploy do Worker `servidor/recomendacoes` + Painel Administrativo Web da PR #1138 encaminhado ao T3 — migração D1 `migracao-028-ia-admin.sql`, secrets dedicados e `wrangler deploy`. Não fazer deploy real sem autorização explícita.
7. **Provas em TV física pendentes:** Cinema B Fluxo 02 (#1272 — captura de «Seguindo») e todo o restante que depende de Tizen/webOS/Android TV reais; host/harness nunca é validação física.
8. **Roadmap grande deve ser decomposto antes de implementar:** RTL (#260/#806), acessibilidade (#850), USB read-through (#764), Android guarda-chuva (#845), porte Apple/macOS/iOS/PC/VIDAA.
9. **#315/#736/#1000/#702 não viram patch especulativo.** Exigem hardware, dados ou decisão técnica específica registrada na issue.

## Referências rápidas

- [Branch `integracao/2.1`](https://github.com/iqui27/nuvio-native-legacy/tree/integracao/2.1)
- Nenhuma PR aberta no recorte
- Lotes anteriores: [#1216](https://github.com/iqui27/nuvio-native-legacy/pull/1216)–[#1230](https://github.com/iqui27/nuvio-native-legacy/pull/1230), [#1232](https://github.com/iqui27/nuvio-native-legacy/pull/1232)–[#1240](https://github.com/iqui27/nuvio-native-legacy/pull/1240) e [#1241](https://github.com/iqui27/nuvio-native-legacy/pull/1241)–[#1246](https://github.com/iqui27/nuvio-native-legacy/pull/1246)
- Lote atual: [#1265](https://github.com/iqui27/nuvio-native-legacy/pull/1265)–[#1281](https://github.com/iqui27/nuvio-native-legacy/pull/1281) (tabela acima com SHAs); lotes imediatamente anteriores: [#1250](https://github.com/iqui27/nuvio-native-legacy/pull/1250)–[#1263](https://github.com/iqui27/nuvio-native-legacy/pull/1263)
