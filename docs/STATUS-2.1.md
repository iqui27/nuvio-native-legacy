# Status do lançamento Nuvio 2.1
> **Canto/B3 · 2026-12-28** — Correção sobre #1485 em `devin/1798498394-canto-b3`, commit `511fd5a01` (base `fa3b31347`). Host Linux GLES2 1920×1080, FROM a 40% com trilhos de 760 e 420 px, sem sobreposição nas capturas corrigidas de 350, 400 e 550 ms. Passou `tests/abrecine.sh`. O harness `tests/player_loading.sh` falha ao compilar também na base. Pendentes revisão visual e FPS em TV real.

Atualizado em 2026-12-02 (madrugada, horário de Brasília). Este arquivo é o ponto de retomada: quem continuar o trabalho, em qualquer conta Devin, começa por aqui.

## Regras do lançamento

- Tudo entra em `integracao/2.1` por PR pequena e revisável, sempre com **merge commit** (nunca squash nem rebase: os SHAs precisam ficar).
- Nenhum merge sem aprovação explícita do Henrique.
- Antes de entregar uma PR: gate portátil verde e todos os achados do Devin Review tratados, inclusive os de baixa severidade (ver em `app.devin.ai/review/VRF-Tech/nuvio-native-legacy/pull/<n>`).
- Gate portátil: `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1`
- Mudança visual exige capturas 1920×1080 e aprovação visual. Mudança de movimento ou shader de boot exige também evidência de FPS em TV real. Mudança que depende de hardware exige teste físico pela fila da VPS/T3 (C9 e TCL), nunca acesso direto à TV.
- Não fazer merge direto de PRs grandes contra `master` (#749, #779, #780, #906, #907): portar só o que falta, em PRs novas contra `integracao/2.1`, sem tocar nas branches originais.
- Preservar o Fluxo 00. WGT está descontinuado: Samsung Tizen é só `.tpk` (`NV_TPK` / `NV_TPK40`).
- Problemas de tela e texto (cortes, layout, busca do Sense) achados nos testes da 2.1 ficam para a PR do redesign da UI, que o Henrique está fazendo prancha a prancha.
- GitHub Actions está pausado por billing: gates rodam localmente.

## Infraestrutura de teste físico

- Fila física: VPS/T3, thread https://app.t3.codes/threads/8f8a29c1-f408-458e-954e-c83fed90e2d3/3205530e-7a8f-44a7-a61a-80751a64d6f6 . Log de resultados: `lotes/REPORTE-POKE.log` na VPS.
- LG C9 (`192.168.1.32`, `.ipk`): baseline `ec5fcdf15`, MD5 `010cd1c393eafdde00c5a659d9676996`.
- TCL Android TV (`192.168.1.34`, APK release): baseline `int5f2e-release/Nuvio-2.1.0-android.apk`, versão 2.1.0/20100.
- A fila restaura a baseline depois de cada rodada. Relatórios e capturas ficam em `/Volumes/PlayportWork/nuvio-21/`.
- Samsung: não há TV física na rede. Só containers `nuvio-tpk-sdk-arm64/x64`, `tools/tpk.sh`, `tpk-testa.sh`, `tests/tpk40_*.sh` e emuladores x86 (que não rodam `.tpk` ARM). Teste real da Samsung depende de tester externo.

## Já entrou na 2.1 (recente)

- #944 seek DTS junto com o fix de `audioFlush` da #936: passou na C9.
- #941 guia de TV: passou na TCL e na C9.
- #935 itálico das legendas: passou na C9.
- Antes disso: pilha player/legendas #916–#919, #921–#925, #879, #880, #905, #911, #913 e outras.

## Em andamento

| PR | O que é | Onde parou | Próximo passo |
|---|---|---|---|
| [#887](https://github.com/VRF-Tech/nuvio-native-legacy/pull/887) | Vidro (Bloco 01) | Queda de FPS da rodada 8 não se repetiu em duas medições A/B na C9 (round9 e round10, esta com artes reais): Home 58–60 FPS, menu de vidro 24 FPS nas duas versões, 0 crashes. Causa da queda antiga desconhecida. Henrique decidiu preparar para merge; a thread T3 original (`mcp:launch:21fe10d6…`, ambiente ibm-ephemeral) está juntando com a 2.1. | Resolver o conflito com a 2.1 e medir na C9 o menu contra a 2.1 sem o vidro, para ver se os 24 FPS são perda; depois volta para merge. |
| [#946](https://github.com/VRF-Tech/nuvio-native-legacy/pull/946) | Porte do seek da Samsung (#906 + #907) | Gate/CI verdes; Review sem bug/security/info/code_quality/reviewer e 4 flags triadas em comentário. Testes host passaram. A VPS gerou `.tpk` ARM de 48 MB com gate TLS/DT_HASH verde usando um patch local temporário para o TLS pré-existente de `recomenda.c` (veio da base, não da PR); host falso fica SKIP por crash do Mesa/qemu-arm antes do app. | Entregar com roteiro de teste físico para tester externo com Samsung; tratar o TLS pré-existente de `recomenda.c` em trabalho separado. |
| [#947](https://github.com/VRF-Tech/nuvio-native-legacy/pull/947) | Testes de faixas DTS ocultas (cobre a #779) | Gate 8 PASS, Review zero achados, testes host Linux/macOS PASS. Na fila da C9. | Primeiro mergear a #947 depois da C9; só então fechar a #779 como suplantada. |
| [#948](https://github.com/VRF-Tech/nuvio-native-legacy/pull/948) | DV × DTS nativo (o que faltava da #780) | Gate 8 PASS, Review zero achados. Na fila da C9. | Depois da C9, merge e fechar a #780. |

## Segurado para a UI nova

- [#875](https://github.com/VRF-Tech/nuvio-native-legacy/pull/875) Sense, com [#938](https://github.com/VRF-Tech/nuvio-native-legacy/pull/938) e [#945](https://github.com/VRF-Tech/nuvio-native-legacy/pull/945). A #945 passou na C9 em alemão/russo, fixar fileira, lembrete e nomes salvos; falhou em comparar nomes em português offline ("Um Sonho de Liberdade versus Interestelar"). Fica para o redesign.
- [#877](https://github.com/VRF-Tech/nuvio-native-legacy/pull/877) Sidebar/Home, com [#937](https://github.com/VRF-Tech/nuvio-native-legacy/pull/937) e [#939](https://github.com/VRF-Tech/nuvio-native-legacy/pull/939).
- [#942](https://github.com/VRF-Tech/nuvio-native-legacy/pull/942) Perfil e social, sem review ainda.

## Fila de player e infra (ordem)

1. Samsung: #946 (porte de #906/#907).
2. DTS, conforme o mapa abaixo.
3. [#934](https://github.com/VRF-Tech/nuvio-native-legacy/pull/934) passthrough DTS para receiver, em 3 PRs (ver Mapa DTS).
4. [#848](https://github.com/VRF-Tech/nuvio-native-legacy/pull/848) legenda some no webOS até apertar tecla: já está na 2.1; o próprio commit `17f522130` é ancestral de `origin/integracao/2.1`. Pode ser fechada pelo Poke depois da confirmação final.
5. [#726](https://github.com/VRF-Tech/nuvio-native-legacy/pull/726) login do Jellyfin com AIOStreams: já está na 2.1 pelo porte equivalente `b60f48248`. Pode ser fechada pelo Poke depois da confirmação final.
6. [#881](https://github.com/VRF-Tech/nuvio-native-legacy/pull/881) itálico antigo: já está coberta pela [#935](https://github.com/VRF-Tech/nuvio-native-legacy/pull/935), merge `9a1c3c93e` (portes `c3e860494`/`905a38400` e correções `8c407c20c`/`c4ef7ceb6`). Pode ser fechada pelo Poke depois da confirmação final.
7. [#871](https://github.com/VRF-Tech/nuvio-native-legacy/pull/871) sobras do porte da 2.0.9: **não foi absorvida por inteiro**. Os lotes 2/3/5/7/8 e #872 entraram principalmente pela #895 (`1c1ffab6a`), mas faltam os motores dos lotes 1 e 4 e partes dos lotes 6 e 8; manter como referência até um porte específico.

## Mapa DTS (base `810dd5b79`, já com #936 e #944)

- [#779](https://github.com/VRF-Tech/nuvio-native-legacy/pull/779): funcionalidade central já entrou adaptada (`052347404`, `cf0412746`). Fechar como suplantada depois da #947.
- [#780](https://github.com/VRF-Tech/nuvio-native-legacy/pull/780): `bb9385d68` (edidType) e `2ecc6e089` ("Original") já entraram. Falta o ajuste DV × DTS nativo dos dois últimos commits.
- [#934](https://github.com/VRF-Tech/nuvio-native-legacy/pull/934): nada do passthrough de core DTS para receiver entrou. Vira 3 PRs em ordem: empacotador IEC-61937 puro com testes; sonda de saída e plumbing opt-in (`NUVIO_DTS_CORE_PASSTHROUGH=1`, webOS 6/liblxa); fallback e reconciliação com #936/#944 (sem reintroduzir `audioFlush`). Fica opt-in até medição física.
- [#749](https://github.com/VRF-Tech/nuvio-native-legacy/pull/749): omnibus com conflito em mais de 100 arquivos, nunca mergear em bloco. Parte já entrou (`fe64c7306`, `443ca24a3`, `57264be12`, `6eda918e8`, `3d3c8e369`, `9c8d3cd80`, `ebee382e7`). O que sobra são épicos separados, cada um com decisão própria: filtro HDR10+ SEI, buffering/conexões/OSD, áudio externo avançado por add-ons/episódio/legenda, webOS HLS experimental.

## Como retomar em outra conta

1. Ler este arquivo e `git log -n 20 --oneline origin/integracao/2.1`.
2. Conferir as PRs abertas (`gh pr list --limit 100`, ou paginar explicitamente se passar de 100) contra a tabela acima.
3. Ler as últimas linhas de `lotes/REPORTE-POKE.log` na VPS para saber o estado da fila física.
4. Seguir a ordem da fila de player e infra; não reabrir o que está segurado para a UI.
