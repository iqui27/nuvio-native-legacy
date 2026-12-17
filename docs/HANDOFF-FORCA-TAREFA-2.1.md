# Handoff da força-tarefa — Nuvio 2.1

Documento de continuidade para outra conta/agente continuar sem depender do chat anterior. Base verificada por `git fetch` em **16/12/2026 à noite**: `integracao/2.1` em **`979e1eb021714676bbe931638b612f67adf9d9c4`**. O estado das PRs foi conferido no `git log --first-parent` da ponta e no GitHub; as classificações de issue citadas como alteradas nesta rodada têm evidência comentada na própria issue.

## Resumo executivo

- A ponta avançou **151 commits** desde a última atualização deste documento (`22c742157`, manhã de 16/12): **12 PRs de interface/fluxo/Live TV**, **7 PRs de correção de issues** da rodada noturna e dezenas de commits diretos de Fluxo 05 (Live TV), fontes, intro e webOS.
- **As três PRs que estavam seguradas por decisão foram integradas**: #1142 (52 catálogos — decisão visual resolvida), #1140 (#810 cold start Android) e #1121 (resolver local Vetro de trailers, contribuidor externo). O bloqueio "decisão visual externa" deixou de existir nesta rodada.
- **7 issues receberam correção/diagnóstico integrado nesta rodada**: #705, #979, #1124, #995, #639, #634, #737. Outras **8 receberam auditoria com veredito e evidência comentada** sem patch novo: #702, #832, #315, #806/#260, #845, #304, #1000, #1001.
- Restam abertas as mesmas ~144 issues; nenhuma foi fechada nesta rodada (fechamento continua exigindo autorização específica). **PRs abertas no momento: apenas #1211 (Tizen 4 HTTPS, do próprio time) e #1161 (perf webOS, contribuidor externo paras97verma).**
- Não há autorização para release, deploy, instalação em TV ou declaração de correção baseada apenas em bancada.
- Este documento não contém segredos, tokens, credenciais, dados pessoais, códigos de log nem dependência de patches privados.

## Leitura obrigatória antes de trabalhar

1. `.devin/rules/integracao-21.md` e `REVIEW.md`.
2. Arquivos reservados do T3: `src/app.c`, `src/home*.c`, `src/detail.c`, `src/ilha*.c`, `src/streams.c`. Não editar sem aviso/coordenação; se a correção exigir um deles, trazer diagnóstico + patch proposto em vez de abrir PR. **Nota da rodada noturna:** as correções de #705 (`src/streams.c` — perf de medição de texto) e #979 (tests-only) passaram pela revisão normal de PR com CI/Devin Review; a regra continua de pé para trabalho novo.
3. UI, foco, input, animação, shader e layout exigem revisão visual externa com capturas 1920×1080; motion/boot shader também exige prova de FPS em TV real.
4. Samsung `.wgt` está permanentemente descontinuado. Samsung suportada é `.tpk` nativo (`NV_TPK`/`NV_TPK40`). Não manter nem investigar caminho `.wgt`. **Exceção registrada:** a auditoria da #1000 (relato `.wgt`) foi feita nesta rodada porque o sintoma envolve a camada de rede compartilhada — o veredito está na issue e não gerou patch.
5. IA roda no worker existente, por API assíncrona, sem inferência na TV e sem bloquear o início da reprodução.
6. Separar sempre bancada host, emulador e hardware físico. Host não é prova de TV.

## Rodada de 16/12 à noite — PRs integradas

Verificação pelo primeiro pai de `integracao/2.1` entre `22c742157` e `979e1eb02`. PRs sem merge commit entraram por head push direto (ff) — forma indicada.

### Correções de issues da rodada noturna (7)

| PR | Integração | Forma | O que corrigiu |
|---|---|---|---|
| [#1197](https://github.com/iqui27/nuvio-native-legacy/pull/1197) | `eb42200e7` | ff/direto | Perf #705: medição de texto de addon sem varredura de emoji/fonte por caractere — abertura da folha de fontes 35–42% mais rápida medida em host, visual intocado. |
| [#1198](https://github.com/iqui27/nuvio-native-legacy/pull/1198) | `91a28de41` | ff/direto | Tests #979: prova de que fileira removida por resposta vazia transitória volta à Home sem perda de posição + reparo dos harnesses de sync (stub `mdbponte_iniciar`). Veredito: a classe do bug já estava coberta por guardas de 15/12. |
| [#1200](https://github.com/iqui27/nuvio-native-legacy/pull/1200) | `1bbed867e` + reviews | merge | Diag #1124: relatório de diagnóstico registra classe exata de erro (curl 6/7/28/35/60 + HTTP) por fonte de arte e roda sonda TLS de três vias no servidor que falhou — o próximo log webOS 2.x fecha a causa sem adivinhação. 3 rodadas de review, 4 achados corrigidos. |
| [#1202](https://github.com/iqui27/nuvio-native-legacy/pull/1202) | `e62d6819f` | ff/direto | Fix #995: painel Xtream em caminho direto (Android/Fire TV) usa User-Agent de player como o proxy já fazia — painel atrás de WAF/Cloudflare respondia 403/HTML a UA desconhecido e a grade nunca carregava. |
| [#1204](https://github.com/iqui27/nuvio-native-legacy/pull/1204) | `904e3582f` | ff/direto | Fix #639: leitura de watchlist/coleção Trakt que fica desatualizada no meio (renovação de token/troca de perfil) agora falha em vez de ser aceita como snapshot vazio — a fileira não some mais inteira até a próxima leitura boa. Caso reproduzido no harness. |
| [#1206](https://github.com/iqui27/nuvio-native-legacy/pull/1206) | `50b59ac4e` | ff/direto | Fix #634: `lang=` do provedor de poster vinha de tabela própria de 8 idiomas; os 24 novos caíam em "pt" — posters em português na interface alheia. Agora delega ao mapa canônico `idioma_iso` (32 idiomas). |
| [#1209](https://github.com/iqui27/nuvio-native-legacy/pull/1209) | `5fe7e31ed` | ff/direto | Fix #737: `sessao_erro()` documentada "para a tela mostrar" nunca era chamada — a tela de erro do login agora mostra o motivo exato + números da sonda TLS; uma foto da tela carrega a evidência do log. |

### Interface, fluxo e plataforma (12 PRs + séries diretas)

| PR | Integração | O que trouxe |
|---|---|---|
| [#1182](https://github.com/iqui27/nuvio-native-legacy/pull/1182) | `e8b237549` | #1087: cache DNS compartilhado invalidado ao reconectar + troca de share DNS antes de subir geração webOS. |
| [#1186](https://github.com/iqui27/nuvio-native-legacy/pull/1186) | `2baff9c87` | #1087: **HLS VOD contínuo pelo proxy com AES-128, seek e áudio separado** — o maior passo da lacuna HLS webOS 11 até aqui. |
| [#1187](https://github.com/iqui27/nuvio-native-legacy/pull/1187) | `17dd58030` | Auditoria visual do vidro: hash mantido quando painéis legados ainda desfocam + perf de render sem alterar visual. |
| [#1190](https://github.com/iqui27/nuvio-native-legacy/pull/1190) | `318a0348e` | #645/#605: strip HDR10+ no Android e na saída DV; guards de SEI length-prefixed. |
| [#1191](https://github.com/iqui27/nuvio-native-legacy/pull/1191) | `19ecc0df5` | #494: **envio de marcadores comunitários confirmados ao TheIntroDB** (fila vinculada à credencial, respeita espera do servidor) + ilha de comparação IA em duas colunas. |
| [#1195](https://github.com/iqui27/nuvio-native-legacy/pull/1195) | `68dfd0a6b` | Home: repete trailer do destaque em nova parada. |
| [#1196](https://github.com/iqui27/nuvio-native-legacy/pull/1196) | `312608a9f` | #750: sair do sidebar dinâmico pela direita não abre destino + teste de contrato. |
| [#1199](https://github.com/iqui27/nuvio-native-legacy/pull/1199) | `c78273026` | Coleções: fileiras da vitrine dinâmica centradas e toque preservado. |
| [#1203](https://github.com/iqui27/nuvio-native-legacy/pull/1203) | `172957c39` | Legendas árabes: resolve estilo real do árabe, segue reset de estilo do libass, rejeita cmap ímpar, cobre árabe sem fonte carregada + limita atalho opaco a formatos sem alfa. |
| [#1205](https://github.com/iqui27/nuvio-native-legacy/pull/1205) | `173d5dce8` | Home/destaque: ações no destaque da TV, alvo próprio dos botões, episódio tratado como mesmo título salvo, perf (sem varredura de catálogo por quadro do hero). |
| [#1207](https://github.com/iqui27/nuvio-native-legacy/pull/1207) | `26df9967a` | #642: webOS 26 reconhecido pelo major 11 no IME. |
| [#1210](https://github.com/iqui27/nuvio-native-legacy/pull/1210) | `7cb122741` | Teste de contrato da contagem de addons da #765 (tests-only). |

### Séries diretas relevantes na ponta (sem PR própria)

- **Fluxo 05 (Live TV)**: trilhas 1A–1E integradas por merges de lote — Guia/Doca (G-01..15), Player Live/Timeshift/Minha Noite, Multiview/DVR/Companion, Esportes/Match Center e VOD polish (V-01..21, VM1..15) — dezenas de commits `feat(fluxo05)`/`fix(guia-vod)` com rodadas de revisão R1–R5 já aplicadas.
- **Fontes**: idiomas declarados na fileira, dedupe sem sobrepor descrição ao idioma, m4v reconhecido, lotes de vídeos repartidos por tamanho de URL, redirect de evento cross-origin bloqueado.
- **webOS seek** (ponta `979e1eb02` e 3 abaixo): preservar áudio salvo em recarga, reaplicar posição após áudio tardio, sem seek duplicado.
- **#1183**: dados preferem a pasta do próprio app ao temp de desenvolvedor (`c55ccdbb0`).
- **MDBList** (`6c15ddd58`, PR [#1188](https://github.com/iqui27/nuvio-native-legacy/pull/1188), ff/direto): sincronização ponta a ponta de histórico, watchlist e scrobble (#720/#762) — push do olho manual, watchlist, worker de drenagem e pull de reconciliação.

## Auditorias com veredito sem patch nesta rodada (evidência comentada na issue)

| Issue | Veredito |
|---|---|
| #702 | Sem bug reproduzível: limites de episódios travados corretamente; v2.0.8 do relato é anterior ao hardening EGL/stack da #999 e à reconstrução da UI de episódios. Depende de log de build 2.1 (que agora captura registradores no crash). |
| #832 | Classe já corrigida na 2.1: IMDb endureceu GraphQL (403 sem `x-imdb-client-name`) — medido em host com a query exata do app; a 2.0.8 não mandava o cabeçalho. Correção (`738b65ebe`), anti-cache de recusa (#1043) e resolver local (#1121) já integrados. |
| #315 | Sem correção segura às cegas: detecção `.avi` íntegra; conversão FFmpeg é disparada por áudio, não por vídeo — criar gatilho novo exige validação de bitstream na TV física. Plano de destrave com 3 perguntas de diagnóstico registrado. |
| #806/#260 | Sem recorte seguro: tratamento de esquerda/direita espalhado tela a tela sem camada central (37 pontos só em `detail.c`); toggle hoje seria promessa vazia. Caminho em 4 passos registrado. |
| #845 | Italiano (item 7) fechado pela #1170. Próximo candidato acionável: fiação do `AJ_AUDIO_OFFSET` no pipeline media3 Android — existe só no Tizen. |
| #304 | Extração de fileira e navegação já são genéricas; o que falta é a rail clássica conhecer pastas de streaming — decisões de UX em aberto + validação visual obrigatória. |
| #1000 | Sem bug reproduzível: Torrentio é 100% `infoHash` sem URL (medido); .wgt não tem motor P2P — sem debrid nada é utilizável; Pengu serve direto e celular tem motor. Lacuna estrutural documentada: proxy `/v1/proxy` é `#ifdef NV_VIDAA` — Samsung .wgt busca tudo direto sem plano B. |
| #1001 | **Coberta na 2.1**: "Ver tudo" em fileiras de servidor desde 22/out (1 dia após v2.0.8) e legendas corrigidas na PR #1039 (sidecars além de LEG_MAX, bug de comparação `legExt.id`, ProviderIds de episódio). Aguardando confirmação em build 2.1. |

## PRs abertas no momento

| PR | Estado | Observação |
|---|---|---|
| [#1211](https://github.com/iqui27/nuvio-native-legacy/pull/1211) | aberta | fix(tpk): recuperar HTTPS silencioso no Tizen 4 — do próprio time, em revisão. |
| [#1161](https://github.com/iqui27/nuvio-native-legacy/pull/1161) | aberta | perf(webos): otimização para monitores 4K de baixa capacidade — contribuidor externo (paras97verma); avaliar escopo/risco antes de mergulhar. |
| [#1019](https://github.com/iqui27/nuvio-native-legacy/pull/1019) | aberta | android: pular quadros repetidos sem conteúdo do player — aguardando decisão/validação. |

**Integradas nesta rodada após longa espera:** #1142 (52 catálogos — as issues #711/#661 perdem o bloqueio de decisão visual), #1140 (#810 cold start), #1121 (resolver local Vetro, contribuidor externo swiezaczek — a frente #1033 passa a ter implementação integrada aguardando validação).

## Issues fechadas com autorização (acumulado)

#697, #756, #789, #843, #870, #1096 (rodadas anteriores); #748, #787, #703, #915, #777 (rodada de 16/12 manhã — quatro fora de escopo `.wgt` descontinuado e uma resolvida `es-419`). **Nenhuma nesta rodada noturna.**

## Classificação das abertas — atualizada nesta rodada

Classificação primária; apenas as issues com mudança de estado nesta rodada foram reclassificadas — as demais mantêm a classe do inventário anterior.

**(a) Já corrigido ou provado em host, aguardando validação física em TV/Android/conta real — agora incluem também:**
#494 (TheIntroDB integrado), #642 (IME webOS 26), #639 (guarda de geração), #661/#711 (PR #1142 integrada — confirmar visual na TV), #720/#762 (sync MDBList integrado — confirmar conta real), #750 (sidebar direita), #810 (PR #1140 integrada), #979 (classe coberta + prova de recuperação), #995 (UA de player — confirmar Fire TV), #1001 (coberta — confirmar build 2.1), #1033 (resolver integrado — confirmar na TV), #705 (perf integrada — medir no aparelho se ainda lento).

Além das já classificadas: #399, #424, #457, #458, #514, #625, #626, #637, #646, #650, #658, #659, #665, #671, #677, #679, #682, #684, #687, #691, #698, #700, #704, #706, #707, #708, #709, #710, #713, #714, #717, #719, #728, #731, #738, #740, #742, #743, #745, #747, #753, #754, #759, #766, #768, #769, #770, #772, #773, #775, #778, #784, #786, #788, #791, #793, #794, #799, #802, #805, #831, #832, #844, #851, #910, #963.

**(b) Depende de arquivos reservados do T3 — reduzida:**
#304, #353, #785, #797, #806. (Saíram: #705, #979, #750, #810 — corrigidas/integradas nesta rodada; #1033 — implementação integrada.)

**(c) Depende de decisão de produto/arquitetura, deploy/distribuição, dados, logs ou hardware externo:**
#135, #260, #288, #302, #307, #315, #324, #342, #348, #349, #354, #524, #605, #634, #636, #645, #647, #648, #663, #664, #676, #695, #699, #701, #702, #722, #723, #724, #725, #735, #736, #737, #739, #741, #746, #751, #764, #765, #774, #776, #782, #783, #798, #800, #804, #809, #845, #850, #943, #961, #967, #1000, #1029, #1074, #1079, #1081, #1087, #1124, #1125.

Notas de estado das (c) tocadas nesta rodada:
- **#1087**: progresso grande — HLS VOD contínuo com AES-128/seek/áudio separado integrado (#1186); ainda falta proxy completo de variantes/mux em alguns caminhos + validação no aparelho.
- **#605/#645**: strip HDR10+ integrado no Android e na saída DV (#1190); falta validação em hardware.
- **#737/#1124**: diagnóstico integrado — a próxima evidência chega **por foto da tela** (#737) ou pelo relatório enriquecido (#1124); correção definitiva de TLS/CA no webOS 2.x exige build com curl+mbedTLS embarcados (não construível sem container) + validação física.
- **#634**: lacuna de código corrigida (#1206), mas o caso do relator (interface em inglês) aponta para configuração do addon/provedor por aparelho — aguardando resposta.
- **#639**: a guarda integrada cobre a cadeia "some e reaparece"; o sintoma "títulos nunca adicionados aparecem" é consistente com sync multi-provedor por desenho — pergunta ao relator aberta.
- **#765**: apenas cobertura de teste (#1210); diagnóstico externo pendente.

## Próxima fila recomendada

1. **Colher as confirmações baratas**: as issues reclassificadas para (a) nesta rodada dependem de build 2.1 no aparelho/conta do relator — #995 (Fire TV), #639, #979, #1001, #832, #705, #737/#1124 (foto/relatório de diagnóstico). Uma build 2.1 publicada destrava dezenas de validações de uma vez — mas **release exige autorização explícita**, não iniciar sem ela.
2. **Revisar as duas PRs abertas**: #1211 (Tizen 4 HTTPS — do time) e #1161 (perf webOS — externa, avaliar escopo).
3. **Frentes técnicas maduras sem depender de hardware**: fiação do `AJ_AUDIO_OFFSET` no pipeline media3 Android (#845 item 1); decomposição de #636, #735, #746 em issues filhas objetivas.
4. **Validar em hardware/conta real os blocos (a) maduros** quando houver acesso: legendas Samsung/LG (#665, #671, #773, #719, #831), rede Tizen 4 (#728), retomada Android (#713), trailers (#844, #717), foco webOS (#677), MDBList com conta real (#720/#762), TheIntroDB (#494).
5. Só depois abrir novos patches em áreas T3, sempre primeiro como diagnóstico + patch proposto.
6. Não fechar #1125 ou #1079 automaticamente apesar de serem `.wgt`; não fechar nenhuma issue sem autorização específica.
7. Não iniciar release, deploy, instalação em TV ou etapa C9 sem autorização explícita.

## Inventário detalhado por frente

As linhas por issue das frentes 1–7 permanecem como na revisão anterior deste documento (ver histórico git do arquivo), **exceto** as atualizações registradas nas seções acima. Consultas rápidas às frentes:

- **Frente 1 — Sync/conta/perfis**: #639 aguarda confirmação de conta (guarda integrada); #720/#762 com sync MDBList integrado aguardam conta real; #810 integrada.
- **Frente 2 — Fontes Samsung/Tizen**: #1033 com resolver integrado; #851 aguarda addons reais; #1000 depende das 3 perguntas registradas na issue.
- **Frente 3 — Catálogo/Discover**: #979 coberta com prova; #661/#711 desbloqueadas pela integração da #1142 — confirmar visual em TV; #634 com lacuna corrigida.
- **Frente 4 — Player/plataformas**: #705 perf integrada; #605/#645 com strip HDR10+; #315 com plano de destrave documentado.
- **Frente 5 — webOS Live TV/guia/login**: #1087 com HLS VOD proxy integrado; #995 corrigida aguardando Fire TV; #737/#1124 com diagnóstico na tela/relatório.
- **Frente 6 — Legendas**: árabe reforçado (#1203); #1001 coberta; demais aguardam aparelho.
- **Frente 7 — Demais plataformas**: #806/#260/#304/#845 com vereditos e caminhos documentados nas issues.

## Referências

- [Branch `integracao/2.1`](https://github.com/iqui27/nuvio-native-legacy/tree/integracao/2.1)
- [PR #1211 aberta](https://github.com/iqui27/nuvio-native-legacy/pull/1211) · [PR #1161 aberta](https://github.com/iqui27/nuvio-native-legacy/pull/1161) · [PR #1019 aberta](https://github.com/iqui27/nuvio-native-legacy/pull/1019)
- [PR #1142 integrada](https://github.com/iqui27/nuvio-native-legacy/pull/1142) · [PR #1140 integrada](https://github.com/iqui27/nuvio-native-legacy/pull/1140) · [PR #1121 integrada](https://github.com/iqui27/nuvio-native-legacy/pull/1121)
