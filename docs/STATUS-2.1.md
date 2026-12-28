# Status do lançamento Nuvio 2.1

Atualizado em **2026-12-28 09:22 -03** (2026-12-28 12:22 UTC). Este arquivo é o ponto público de retomada: quem continuar o trabalho, em qualquer conta Devin/Claude, começa por aqui e **atualiza este arquivo na mesma branch/PR antes de parar**.

## Regras de continuidade — não negociáveis

1. Trabalhar sempre sobre `origin/integracao/2.1`; nunca modificar `master`; nunca force-push em `integracao/2.1`.
2. Antes de começar: `git fetch origin`, conferir este arquivo, `git log -n 20 --oneline origin/integracao/2.1` e as PRs abertas.
3. Não fazer merge sem autorização explícita do Henrique/Bob. Quando mergear for autorizado, preservar merge commit; não usar squash nem rebase se isso apagar SHAs de revisão.
4. Não deixar trabalho só na VM. Antes de pausar/trocar de conta: commitar, dar push na branch, abrir/atualizar PR e registrar aqui branch, SHA, validação e pendência.
5. Quem retomar trabalho de outra conta não deve presumir nada por relatório verbal: conferir branch/SHA no GitHub. Se uma sessão foi suspensa, tratar trabalho não publicado como indisponível até ela voltar.
6. Mudança visual/foco/input/animação/shader exige capturas externas 1920×1080 e revisão visual; movimento/boot shader também exige FPS em TV real. Host, emulador, ASan/UBSan e compile_matrix não são validação física.
7. Samsung WGT está permanentemente descontinuado. Samsung suportada é `.tpk` nativo (`NV_TPK`/`NV_TPK40`). Não manter nem exigir testes de WGT.
8. Não commitar segredos, tokens, credenciais, keystores, `local.properties`, `.claude/agents/`, screenshots temporários ou logs com dados pessoais.
9. Gate portátil em Linux:
   ```sh
   TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1
   ```
   Testes extras entram com **um único** `--lote-tests` seguido de todos os scripts; repetir a flag faz só o último rodar.
10. Não fechar issue sem evidência e autorização. Quando houver evidência, comentar SHA/teste exato; não usar `Closes #` se a validação física ainda faltar.

## Estado verificado agora

- `origin/integracao/2.1`: **`348f108bd`** — merge da [#1458](https://github.com/iqui27/nuvio-native-legacy/pull/1458), conforme `git fetch` nesta atualização. A #1458 mexeu apenas em ferramentas/site admin do servidor, fora do runtime do app.
- Nenhuma das PRs #1430–#1439 foi mergeada nesta sessão.
- A triagem fina das **80 issues abertas** foi concluída nesta data. Cópia versionada: [`docs/issues/triagem-80-issues-2026-12-27.md`](issues/triagem-80-issues-2026-12-27.md).
- Resultado da triagem: 2 candidatas fortes a fechar, 20 provavelmente corrigidas mas dependentes de validação, 18 ainda abertas, 21 parcialmente abertas, 8 features ausentes, 9 suporte/decisão de produto e 2 duplicadas/associadas. Complexidade: 11 P, 41 M, 28 G.
- Bob esclareceu que a 2.1 foi publicada por engano antes de finalizar; por isso a release pública estava incompleta e só tinha parte dos artefatos Samsung. Completar/republicar os pacotes continua pendência operacional.
- Retomada em 2026-12-27: o fallback Tizen da #1436 foi ampliado em `957b869a6`, preservando o ABI legado e cobrindo recusa, callback tardio, saída de Cinema B e som no fallback; a CI ficou `3/3` verde. A #1330 foi reimplementada e publicada na [#1447](https://github.com/iqui27/nuvio-native-legacy/pull/1447), head `22c9641f6`, também com CI `3/3` verde. A causa exata da recusa Gemini ainda depende de confirmação com uma resposta de erro sanitizada do reporter; a issue não foi fechada.

## PRs da fila de bugs desta sessão

Todas estão abertas contra `integracao/2.1`, sem conflito no GitHub no momento da checagem. Nas de autoria `devin-ai-integration[bot]`, CI portable + GitGuardian + Devin Review estavam verdes (3/3). Mesmo assim, as pendências físicas/visuais abaixo continuam obrigatórias.

| PR | Issue/escopo | Head verificado | Estado e pendência |
|---|---|---:|---|
| [#1430](https://github.com/iqui27/nuvio-native-legacy/pull/1430) | #1305 — esconder legenda externa durante o painel de pausa | `4790ed22c` | Teste host e gates verdes. Falta captura/revisão visual 1920×1080 e validação Samsung. |
| [#1431](https://github.com/iqui27/nuvio-native-legacy/pull/1431) | #1336 — Direita na busca avança um item no primeiro toque; acelera só na repetição | `0a6463904` | Teste host e gates verdes. Falta validação visual/controle em TV. |
| [#1432](https://github.com/iqui27/nuvio-native-legacy/pull/1432) | #1338 — Sense em espanhol e exemplos traduzidos no momento certo | `bd91201d5` | Teste host e gates verdes. Falta validação visual. |
| [#1433](https://github.com/iqui27/nuvio-native-legacy/pull/1433) | #1316 — contorno da legenda preserva o grupo de opacidade | `a14445160` | Pixel test em Linux/Xvfb passou; gates e Review verdes. Falta revisão visual em 1920×1080 e TV. |
| [#1434](https://github.com/iqui27/nuvio-native-legacy/pull/1434) | #979 — destravar harness de coleções da Home | `6069bf2ba` | `tests/synccolecoes.sh` passa; gates verdes. Não valida por si só a issue física em LG. |
| [#1435](https://github.com/iqui27/nuvio-native-legacy/pull/1435) | #1304 — destravar compilação do lote F11 do player | `ba6970d60` | Reexecução host em 2026-12-28: `PASS=34 WARN=0 SKIP=0 FAIL=0`, incluindo `f11_lote1_core`; CI `3/3`. É harness de validação, não prova física da issue. |
| [#1436](https://github.com/iqui27/nuvio-native-legacy/pull/1436) | #1334 — idioma do áudio do trailer e prioridade do vídeo anunciado | `957b869a6` | ABI legado preservado; fallback assíncrono v2 e regressões para recusa, callback tardio e som. Gate portátil `PASS=36`, CI `3/3` verdes; sem conflitos. Pendente: gate macOS, captura/revisão visual, build .NET Tizen e canário em TV Samsung. |
| [#1437](https://github.com/iqui27/nuvio-native-legacy/pull/1437) | #1337 — letras/números estilizados de addons sem glifo viram ASCII legível com negrito quando possível | `71b49a049` | Regressão com `𝟒𝐊`/`𝟏𝟎𝟖𝟎𝐩`, ASan/UBSan e gates verdes. Falta revisão visual em Tizen. |
| [#1438](https://github.com/iqui27/nuvio-native-legacy/pull/1438) | #1306 — “Só meus idiomas” filtra também “Todas as legendas” | `a1f9306ab` | Gates e Review verdes após correções de variantes regionais e queima manual. Falta captura/revisão visual e Samsung. |
| [#1439](https://github.com/iqui27/nuvio-native-legacy/pull/1439) | #1284 — recarregar grupos Xtream/M3U ausentes em cache parcial | `fa6262693` | 39 gates da PR, ASan/UBSan e Review verdes. O caso exato “24 de 2.028 canais” ainda exige a fonte original/Tizen físico. |
| [#1456](https://github.com/iqui27/nuvio-native-legacy/pull/1456) | #751 — reparar glifos árabes ausentes em ASS quando a fonte parcial passa no teste de alef | `8be8a926f` | Reprodução host com duas fontes árabes parciais, libass 0.17.5 sem fontconfig e ASan/UBSan passa. Gate portátil `PASS=34 WARN=0 SKIP=0 FAIL=0`; achados iniciais do Review corrigidos; CI 3/3 verde. Falta validação física Samsung/Tizen e confirmação do reporter. |
| [#1457](https://github.com/iqui27/nuvio-native-legacy/pull/1457) | #1428 — seek longo para trás não deve virar falso `[player] VOD parado` nem acionar auto-heal | `c1d4cb085` | Regressão host falha sem a correção e passa com ela; gate portátil `PASS=34 WARN=0 SKIP=0 FAIL=0`; CI 3/3 verde. Falta validação física em webOS/Android. |
| [#1460](https://github.com/iqui27/nuvio-native-legacy/pull/1460) | #1403 — corrupção de HEVC no remux TPK para TS | `3d6c3d7c6` | Defeito confirmado no host. Falta confirmar a rota de reprodução na QN90B. |
| [#1459](https://github.com/iqui27/nuvio-native-legacy/pull/1459) | harnesses ASS que falhavam no link e flake de `ass_peso` em host rápido | `5f934dbe1` | Somente testes; gates locais `PASS=37`; `ass_peso` passou 5/5 isolado; CI/Review 3/3 verdes. |
| [#1461](https://github.com/iqui27/nuvio-native-legacy/pull/1461) | #1428 — reconhecer janela principal escondida no rastro TPK sem tratar replay antigo como sessão atual | `a92a60f59` | Gates locais iniciais `PASS=34`; `tests/tpkdesp.sh` passa, incluindo regressão de `[etapa-anterior]`; Review verde e Portable CI em andamento. Falta validação Samsung física. |
| [#1426](https://github.com/iqui27/nuvio-native-legacy/pull/1426) | #1339 — webOS abre título por parâmetros de lançamento | `6a5ac7e1a` | PR externa. Portable local passou antes (`PASS=34`) e o fluxo `deeplink` passou na integração combinada. No GitHub só GitGuardian apareceu. |
| [#1447](https://github.com/iqui27/nuvio-native-legacy/pull/1447) | #1330 — diagnóstico Gemini em “O que eu perdi?” | `22c9641f6` | 401 e 400 explicitamente inválidos continuam como erro de chave; 403 agora orienta sobre restrições, API e permissões/cobrança. Gate portable `PASS=34`; CI `3/3` verde. Issue aberta para confirmação do reporter. |

### Validação combinada anterior à retomada

Em worktree local descartável, as branches `pr-1430`, `pr-1431`, `pr-1432`, `pr-1433`, `pr-1434`, `pr-1435`, `pr-1437`, `pr-1426`, `pr-1436`, `pr-1438` e `pr-1439` foram mergeadas nesta ordem, **sem conflitos textuais**. Nada disso foi publicado em `integracao/2.1`.

Resultado combinado em Linux:

- camada portable: 34/34 passaram;
- testes de módulo passaram: `player_legenda_pausa`, `busca_horizontal`, `synccolecoes`, `f11_lote1_core`, `deeplink`, `dobra`, `legendasui`, `legendasui_425`, `guia_grande`, `trailer-lang-native`, `trailerio`;
- total: **44 PASS, 0 WARN, 1 FAIL**;
- o FAIL foi apenas `tests/ajustes_trailer_fonte.sh` no Linux porque esse script já era macOS-only (`-framework OpenGL`); não é regressão da integração. O teste equivalente da PR #1436 já havia passado no host e a PR está verde.

Não houve validação em TV física nem camada macOS naquela validação combinada.

### Validação desta retomada — 2026-12-27

- **#1436** — branch `devin/1798381877-1334-trailer`, commit `957b869a6`. Gates:
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/trailer-lang-native.sh tests/trailer-fonte.sh tests/trailer-yt.sh`
  — `PASS=36 WARN=0 SKIP=0 FAIL=0`; CI `3/3` verde e PR mergeável sem conflitos. Regressões cobrem ABI v1/v2, recusa sem relançar YouTube, callback tardio após fechar Cinema B e áudio explícito no fallback. Pendentes: macOS, captura/revisão visual, build .NET Tizen e canário Samsung.
- **#1447 / #1330** — branch `devin/1798417322-1330-gemini-diagnostics`, commit `22c9641f6`. Gate:
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/perdi.sh`
  — `PASS=34 WARN=0 SKIP=0 FAIL=0`; `TMPDIR=/tmp bash tests/perdi.sh` passou (`perdi ok`, `perdifio ok`); `python3 -I tools/idiomas.py` validou 16.788 entradas × 30 idiomas; varredura i18n sem novos achados nos arquivos tocados; CI `3/3` (Portable i18n/Token/C, GitGuardian e Devin Review) verde.
- **#722** — no host da branch `devin/1798381877-1334-trailer` (`957b869a6`, base `7a14eaccc`), o gate
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/source_audio_language.sh tests/fv_fon722_spanish.sh`
  passou `PASS=35 WARN=0 SKIP=0 FAIL=0`, incluindo as duas suítes. A primeira tentativa foi bloqueada pela ausência de SDL2_image/SDL2_ttf de desenvolvimento; após instalá-los, o reteste passou. A issue permanece aberta, sem mudança de código: falta repetir Mobland S02E01 com Torrentio na LG OLED55B8PLA/webOS 4.x e comparar a fonte exibida com a faixa espanhola reproduzida.
- A #1447 altera apenas a mensagem de erro (sem layout, foco, movimento ou shader); não houve captura visual nesta retomada. Nenhuma issue foi fechada e nenhum PR foi mergeado.

### Validação adicional — 2026-12-28

- **#1304 / #1435** — reteste no commit `ba6970d60` do PR [#1435](https://github.com/iqui27/nuvio-native-legacy/pull/1435):
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --strict-hex --base origin/integracao/2.1 --lote-tests tests/f11_lote1_core.sh`
  — `PASS=34 WARN=0 SKIP=0 FAIL=0`; `f11_lote1_core` concluiu com PASS. A CI do PR está `3/3`, sem conflito nem threads de review abertas. O teste host confirma o harness, não o comportamento na Samsung física; a issue continua aberta e não foi fechada.


### Validação combinada da fila — 2026-12-28

Em `/tmp/pr-integration-test` (worktree local descartável, não publicado), as PRs #1430, #1431, #1432, #1433, #1434, #1435, #1436, #1437, #1438, #1439, #1447, #1456, #1457, #1459 (`5f934dbe1`), #1460 e #1461 (`a92a60f59`) foram mergeadas sem conflitos textuais sobre `origin/integracao/2.1` `348f108bd`. O head local final foi `8a670c086`; nada disso foi publicado nem mergeado em `integracao/2.1`.

Comando portátil com um único `--lote-tests` cobrindo os módulos das PRs (`player_legenda_pausa`, `busca_horizontal`, `synccolecoes`, `f11_lote1_core`, `dobra`, `legendasui`, `legendasui_425`, `guia_grande`, `trailer-lang-native`, `trailerio`, `perdi`, `ass_arabe_sem_glifo`, `player_vod_parado`, `ass_matriz`, `ass_salto772`, `fallback_ativo`, `ass_peso`, `dts_tpk_hevc`, `dts_tpk_legacy_gate`, `dts-qcap`, `hevc_annexb` e `tpkdesp`):

`NV_LIBASS_PKGCONFIG=/tmp/libass017/lib/pkgconfig NV_LIBASS_LIBRARY_PATH=/tmp/libass017/lib PKG_CONFIG_PATH=/tmp/libass017/lib/pkgconfig LD_LIBRARY_PATH=/tmp/libass017/lib TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests ...`

Resultado final: **`PASS=55 WARN=0 SKIP=0 FAIL=0`**. A falha intermitente anterior de `ass_peso` era do harness dependente da velocidade do host e foi corrigida na #1459 antes desta execução. Não houve validação física nem camada macOS.

### Atualização #751/#1456 — 2026-12-28

- Branch `devin/751-arabe-ass-cobertura`, head `8be8a926f`, PR [#1456](https://github.com/iqui27/nuvio-native-legacy/pull/1456). Base verificada: `c60626645`.
- Correção principal `1f77dd7ec`: se uma fonte com alef passa no probe barato mas falta outro glifo árabe, o aviso do libass marca a família como ruim, reprocessa as linhas com Noto Naskh e reenfileira o mesmo instante para não exibir primeiro um quadro quebrado. Fontes baixadas tardiamente no Tizen também reprocessam a trilha.
- Achados iniciais do Devin Review corrigidos em commits separados: `39c323b3f` permite novo reparo quando outra família parcial falha em cena posterior; `50521d6d5` reconsidera a família após nova varredura de bytes de fonte, cobrindo substituição de parcial por completa. `8be8a926f` amplia a regressão para duas fontes parciais em eventos separados.
- Comando: `NV_LIBASS_PKGCONFIG=/tmp/libass017/lib/pkgconfig NV_LIBASS_LIBRARY_PATH=/tmp/libass017/lib TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/ass_arabe_sem_glifo.sh` — `PASS=34 WARN=0 SKIP=0 FAIL=0`; `tests/ass_arabe_sem_glifo.sh` também passou isoladamente com libass 0.17.5 sem fontconfig e ASan/UBSan.
- CI do head `8be8a926f` terminou `3/3` verde: Portable i18n/Token/C Gates, GitGuardian e Devin Review. A nova revisão abriu um achado sobre nomes bilíngues, rejeitado na triagem porque a comparação exige nome bruto idêntico ou chave ASCII normalizada inteira, nunca apenas prefixo. Não houve merge, validação física Samsung/Tizen, captura externa nem confirmação do reporter; #751 continua aberta.


### Atualização #1428/#1457 — 2026-12-28

- Branch `devin/vodparado-seek-retorno`, head `c1d4cb085`, PR [#1457](https://github.com/iqui27/nuvio-native-legacy/pull/1457). Base verificada: `c60626645`.
- Achado da triagem de logs tratado: fora do Tizen, uma queda de posição maior que 0,5 s não reiniciava o watchdog. Depois de seek longo para trás, a reprodução podia estar avançando e ainda assim emitir `FE_PARADO`/`[player] VOD parado`, alimentando o auto-heal como travamento.
- Regressão `tests/player_vod_parado.sh`: sem a correção falha com 3 linhas após o seek para trás; com a correção passa. O harness também foi reparado para compilar declarando o evento do Farol.
- Comando: `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/player_vod_parado.sh` — `PASS=34 WARN=0 SKIP=0 FAIL=0`; CI do PR terminou `3/3` verde. Não houve merge nem validação física; #1428 segue aberta porque os demais padrões de log não foram resolvidos por esta PR.

### Atualização #1459/#1461 — 2026-12-28

- **#1459** — branch `devin/testes-ass-links`, head `5f934dbe1`, PR [#1459](https://github.com/iqui27/nuvio-native-legacy/pull/1459). Além dos links de `ass_matriz`, `ass_salto772` e `fallback_ativo`, o commit `5f934dbe1` estabiliza `ass_peso`: a etapa pesada passa a usar a saída 4K real do app (layout 1080p ×2). Em 1080p o teste dependia de a placa ultrapassar 45 ms na máquina específica; o mesmo código passava ou falhava em host rápido. Depois da correção, `tests/ass_peso.sh` passou 5/5 isolado, sempre com divisor máximo 2, e o gate da PR passou `PASS=37 WARN=0 SKIP=0 FAIL=0`.
- **#1461** — branch `devin/tpkdesp-janela-escondida`, head `a92a60f59`, PR [#1461](https://github.com/iqui27/nuvio-native-legacy/pull/1461). `tpkdesp` agora reconhece `host note main-window visible=False/True` da janela principal, cobrindo firmware que esconde a janela sem `OnPause` ou perde a linha `[janela]` na fila. O achado do Review era real: o replay `[etapa-anterior]` podia gravar `oculto` na sessão nova e mascarar uma queda em primeiro plano. O commit `a92a60f59` ancora a classificação no prefixo `[etapa] host note ` da sessão atual e adiciona regressão; `tests/tpkdesp.sh` passa. GL escondido sozinho continua fora da regra porque não prova segundo plano.

### Atualização #1403/#1460 — 2026-12-28

- Em TPK 6+, o remux HEVC para TS confundia o tamanho da primeira NAL de 256–511 bytes em hvcC de quatro bytes com o início Annex B `00 00 01`. A condição já existia na v2.0.8 e na v2.1.0. A causa do relato com TorBox continua em aberto.
- Servidor TPK com bibliotecas FFmpeg 7.1.5 e MKV HEVC+DTS sintético a 24 fps. Nos primeiros dois segmentos HLS, 77 dos 96 pacotes tinham o prefixo ambíguo. Antes, 12 + 6 quadros decodificados com erros. Depois, 48 + 48 idênticos ao original em `framemd5`.
- `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1 --lote-tests tests/dts_tpk_hevc.sh tests/dts_tpk_legacy_gate.sh tests/dts-qcap.sh tests/hevc_annexb.sh` — `PASS=37 WARN=0 SKIP=0 FAIL=0`. Regressão passou também com ASan/UBSan. `tests/dts_tpk_servidor.sh` passou com CLI 7.0.2, pulando a comparação histórica com `f4c5f25` ausente. A CLI 4.4.2 reproduziu na base e na PR duas falhas de playlist H.264 e áudio doador.
- Próxima evidência na QN90B física — consultar `QZK9MA` e comparar um filme afetado e um controle. Verificar `[dts-tpk] sessao ... fonte`, codecs, modo de entrega, primeiro quadro e buffering. Se houver HEVC convertido para TS, contar por segmento os pacotes hvcC de quatro bytes cuja primeira NAL mede 256–511 bytes e repetir o mesmo arquivo, faixa e ponto com e sem a PR. Se o player abriu a mídia diretamente, investigar a resposta Range da CDN e os eventos do player nativo. O gate macOS também segue pendente.

## Outras PRs abertas fora da fila executada aqui

Estas PRs foram abertas por outras contas/agentes e **não foram analisadas nem validadas por esta sessão**. Quem for dono delas deve documentar aqui o estado antes de trocar de conta.

| PR | Branch/head em 2026-12-27 | Checks observados | Estado para continuidade |
|---|---|---|---|
| [#1445](https://github.com/iqui27/nuvio-native-legacy/pull/1445) | `sense/bloco1-parar-de-errar` / `c6f22a0b3` | portable + GitGuardian verdes; sem Devin Review observado | Não avaliada aqui. Revisar conteúdo e pendências com o autor. |
| [#1444](https://github.com/iqui27/nuvio-native-legacy/pull/1444) | `fix/simkl-next-up-name` / `cc2d87b7b` | portable + GitGuardian verdes; sem Devin Review observado | Não avaliada aqui. |
| [#1441](https://github.com/iqui27/nuvio-native-legacy/pull/1441) | `fix/cw-sync-up-next` / `7ed2dd6e2` | portable + GitGuardian verdes; sem Devin Review observado | Não avaliada aqui. |
| [#1440](https://github.com/iqui27/nuvio-native-legacy/pull/1440) | `feat/ajuste-cartoes` / `3ff926e0c` | só GitGuardian verde observado | Visual/UI. Não avaliada aqui; exige capturas/revisão visual. |
| [#1429](https://github.com/iqui27/nuvio-native-legacy/pull/1429) | `fix/vidro-preto` / `1511505be` | portable + GitGuardian verdes; draft | Não avaliada aqui. Visual/GPU; exige validação na LG C9. |
| [#1425](https://github.com/iqui27/nuvio-native-legacy/pull/1425) | `feat/simkl-new-anime-seasons-2` / `8ee99619b` | portable + GitGuardian verdes; sem Devin Review observado | Feature Simkl fora da fila de bugs. |

## Sessões auxiliares suspensas na pausa por cota de 2026-12-27

O Workspace ficou sem cota (`out_of_quota`) e as quatro sessões auxiliares desta frente foram suspensas. A cota voltou nesta retomada; o que não foi publicado continua indisponível até a sessão original ser recuperada.

| Sessão auxiliar | Último estado público | O que retomar quando a cota voltar |
|---|---|---|
| `7b6cbedd248b4c5fb8423b9a63882bfc` — pausa/navegação/legendas | PRs #1430, #1431 e #1438 publicadas e atualizadas | Nada essencial preso conhecido. Conferir se a sessão tem trabalho local extra antes de reaproveitar. |
| `69618c43117a4ecfa5f1d78ea65c0a58` — Sense/texto/#1330 | PRs #1432 e #1437 publicadas. A sessão não foi recuperada nesta retomada. | A correção foi reimplementada e publicada na [#1447](https://github.com/iqui27/nuvio-native-legacy/pull/1447), `22c9641f6`; CI `3/3` verde e causa real ainda precisa de confirmação sanitizada. |
| `f46e42c1c939432fa4199f496a8970e4` — Astra trailer #1334 | PR #1436 atualizada até `957b869a6` | ABI v1/v2 e regressões de fallback publicados. Faltam macOS, visual 1920×1080, build .NET Tizen e canário em Samsung física. |
| `e909ae9b8a714465a535b948ca131e0f` — Astra guia #1284 | PR #1439 publicada em `fa6262693` | Nada essencial preso conhecido. Validar com fonte original/Tizen físico. |
| `2a986c959e204871915b1c40539e48fb` — Astra Samsung #1403 | PR #1460 publicada em `3d6c3d7c6` | Sessão concluída; nada preso. Confirmar rota real na QN90B/log `QZK9MA` ou teste físico. |

## Pendências objetivas por bloco

### Próximas ações imediatas

1. **#1330/#1447:** CI e Devin Review passaram; pedir ao reporter uma resposta de erro sanitizada se a mensagem ainda não identificar a causa. Não fechar a issue sem confirmação.
2. **#1334/#1436:** fallback publicado; concluir o gate macOS e validação visual/canário Samsung antes de considerar a correção plenamente verificada.
3. **#722:** suítes de host passaram; aguardar/solicitar reteste físico na LG B8 com a resposta real do Torrentio. Não fechar a issue sem essa evidência.
4. **#1304/#1435:** o lote F11 passou no host; confirmar auto-ocultação na Samsung durante a próxima rodada física. Não fechar a issue sem evidência/aprovação.
5. **#751/#1456:** CI e Review verdes no head `8be8a926f`; falta validação em Samsung/Tizen física e confirmação do reporter. Não fechar sem essa evidência.
6. **#1428/#1457:** CI e Review verdes no head `c1d4cb085`; validar em webOS/Android físico que seek longo para trás não dispara recuperação indevida. A triagem de logs continua com outros padrões abertos.
7. **#1428/#1461:** corrigir falso crash por janela principal escondida sem `OnPause`; aguardar o Portable CI do head `a92a60f59` (Review já verde) e validar em Samsung física. A PR não resolve todos os encerramentos sem despedida.
8. **#1403/#1460:** CI/Review verdes; confirmar na QN90B/log `QZK9MA` se a rota real usa remux HEVC para TS antes de atribuir o relato à correção.
9. As sessões auxiliares antigas não foram recuperadas; considerar apenas o trabalho publicado e retomar qualquer item restante a partir deste documento.

### Validação física/visual pendente

- Capturas externas 1920×1080 e revisão visual para #1305, #1336, #1338, #1316, #1337, #1306 e qualquer PR visual da outra conta.
- Samsung Tizen física: #1305, #1306, #1316, #1334/#1436 (fallback), #1337, #1284, #1378, #751/#1456 (glifos árabes ASS), #1403/#1460 (HEVC remuxado) e #1428/#1461 (despedida/segundo plano).
- Android TV física: #1288 (teclado/ciclo de alfabetos; host passou, falta aparelho) e #1457 (seek para trás/VOD parado).
- LG/webOS física: #979, #1339/deeplink, #1429, fluxos de player/legendas e #1457 (seek para trás/VOD parado).
- macOS: camada `--layer all` não rodou; também pendente para #1436. #1447 foi validada apenas na camada portable Linux.

### Release/publicação 2.1

- A release 2.1 foi publicada cedo por engano. Completar ou corrigir artefatos webOS, Android, Windows, macOS e Samsung; decidir assinatura/distribuição iOS.
- Evidências da triagem: VIDAA `https://nuvio-tv.henriquef29.workers.dev/tv/versao.txt` retornou `2.0.0`; `releases/latest/download/repo.json` retornou 404.
- Não iniciar release/publicação sem autorização explícita.

### Bugs que dependem de dados externos

- #648 e #1402 precisam de logs/backend privado ou conta reproduzível. Esta sessão não tinha secrets disponíveis. #1403 já tem um defeito HEVC reproduzido e corrigido na #1460, mas a rota exata da QN90B ainda depende do log `QZK9MA` ou de validação física.
- #1330/#1447 melhora a distinção entre chave inválida e acesso negado, mas não confirma a causa exata; ainda precisa de resposta real/sanitizada do Gemini ou revalidação pelo reporter.
- #1284 tem correção de cache/grupo publicada, mas a foto específica de 24/2.028 canais exige a fonte original.

### Produto/features, não correção direta

- #797: botões/ações do Hero não estão implementados no estado atual; a implementação inicial foi revertida.
- #1308: “ranking numerado” antigo com números grandes laterais ainda não existe; hoje há apenas `1 TOP 10` sob o pôster.
- #1340: opções de escala estão escondidas e `ajustes_tamanho_ui()` está forçado para `1.0`; é decisão de produto/UX, não simples bug.
- #1306 já tem decisão implementada na #1438: “Só meus idiomas” filtra também “Todas as legendas”; “Todos” preserva lista completa.
- #1334 tem fallback publicado na #1436 (`957b869a6`); faltam validação macOS, visual e em Samsung física antes de considerar a correção plenamente verificada.

### Não investigar como regressão da 2.1

- #1000, #765 e #1341 são casos WGT-only; WGT está descontinuado.
- #1335 não reproduziu falha no fluxo atual `integracao/2.1`; o seletor adaptativo do Sense mudou. Só retomar se houver reprodução em Tizen físico.

## Infraestrutura de teste físico registrada no snapshot antigo

Estas informações foram copiadas do snapshot de 2026-12-02 e **precisam ser revalidadas antes de uso**:

- Fila física: VPS/T3, thread `https://app.t3.codes/threads/8f8a29c1-f408-458e-954e-c83fed90e2d3/3205530e-7a8f-44a7-a61a-80751a64d6f6`. Log de resultados: `lotes/REPORTE-POKE.log` na VPS.
- LG C9 (`192.168.1.32`, `.ipk`): baseline `ec5fcdf15`, MD5 `010cd1c393eafdde00c5a659d9676996`.
- TCL Android TV (`192.168.1.34`, APK release): baseline `int5f2e-release/Nuvio-2.1.0-android.apk`, versão 2.1.0/20100.
- A fila restaura a baseline depois de cada rodada. Relatórios e capturas ficam em `/Volumes/PlayportWork/nuvio-21/`.
- Samsung: não há TV física na rede. Teste real depende de tester externo.

## Checklist obrigatório ao trocar de conta/agente

Antes de encerrar qualquer sessão, preencher aqui ou na PR correspondente:

- branch e SHA final publicados;
- PR aberta/atualizada;
- comando exato de gates e resultado;
- testes dirigidos e resultado;
- capturas ou ausência delas;
- validação física feita ou pendente;
- decisões do usuário aplicadas;
- trabalho local não publicado, se houver;
- próximo passo objetivo.

Se este arquivo e o chat divergirem, o Git/PR publicado vence; depois corrija este arquivo.
