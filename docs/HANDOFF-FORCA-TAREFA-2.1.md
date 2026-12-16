# Handoff da força-tarefa — Nuvio 2.1

Documento de continuidade para o próximo agente. Base de referência: `integracao/2.1`, estado conferido em 16/12/2026 após os merges das PRs #1132 e #1137. Registra o que foi executado, o que foi mapeado e o que ainda precisa de trabalho; não é autorização de merge, release ou deploy.

## Resumo executivo

- O recorte original tem **153 issues**. Conferida contra a lista paginada após os merges: **147 permanecem abertas e 6 foram encerradas** (#697, #756, #789, #843, #870, #1096).
- **#1124 e #1125 são novas** e estão fora das 153 originais.
- Cada uma das 153 aparece exatamente uma vez no inventário por frente, abaixo. O anexo de player listava também a PR #1122, que não é issue do recorte; a #722 não constava nos anexos e foi verificada em rodada própria — permanece aberta.
- A interface e o painel seguem coordenados com Henrique/T3. **C9 fica por último**: primeiro UI, depois desempenho global, só então teste em hardware.
- Não há autorização para release, deploy, instalação em TV ou declaração de correção baseada apenas em bancada.

## As seis encerradas — prova final

| Issue | Prova de encerramento |
|---|---|
| #697 | Fechada com comentário de prova ([link](https://github.com/iqui27/nuvio-native-legacy/issues/697#issuecomment-7754127869)): reabertura com IMDb e lookup de anime verificados; limites registrados no próprio comentário. |
| #756 | Encerramento autorizado como corrigida na 2.1, prova e limites em [comentário](https://github.com/iqui27/nuvio-native-legacy/issues/756#issuecomment-7754739119). |
| #789 | Encerramento autorizado como corrigida na 2.1, com prova de paginação — catálogos de ~14 mil/7,6 mil itens cabem no teto e no orçamento de memória — em [comentário](https://github.com/iqui27/nuvio-native-legacy/issues/789#issuecomment-7754739110). |
| #843 | Encerramento autorizado como corrigida na 2.1: validada no app oficial em emulador Android TV, em [comentário](https://github.com/iqui27/nuvio-native-legacy/issues/843#issuecomment-7754739142). |
| #870 | Fechada sem comentário após prova comparativa do caso de anime em italiano: 2.0.8 falha e 2.1 passa; sem afirmar validação em TV. |
| #1096 | Fechada sem comentário após prova comparativa da prioridade das 6 legendas específicas sobre 7 genéricas: 2.0.8 falha e 2.1 passa; sem afirmar validação em TV. |

## PRs já integrados na 2.1 que importam para o próximo agente

| PR | O que entrou |
|---|---|
| #1109 | Operações de IA no worker — fontes, legendas e afins passam pelo servidor. |
| #1114 | Escolha de fontes pela API do worker de IA — o teste no emulador demonstrou que o vídeo começa sem aguardar a API atrasada ou indisponível; o custo exato não foi medido. |
| #1115 | Cliente assíncrono do worker de IA para legendas. |
| #1111 | Legendas priorizadas com dados do arquivo (série que endereça a classe da #1096). |
| #1112 | libass-nv 0004 no .tpk — nv_sign honra classificação de sinais. |
| #1116 | webOS: retomada inicia no ponto salvo (performance). |
| #1122 | Android: evita FBO da Busca na saída do vídeo. |
| #1127 | Negrito passa a valer para o árabe (#637). |
| #1130 | Região no nome da faixa desempata preferência de áudio. |
| #1132 | Catálogo: fallback de id de episódio por sinal verificável — em 6270a69 corrigiu a ordem quando falta ID em parte dos episódios. |
| #1136 | Simkl: plan-to-watch com histórico no título entra em Continuar assistindo. |
| #1137 | Legendas: região só no nome da faixa desempata variantes — integrada; as 15 falhas restantes da bateria ampla também existem na base e uma é intermitente, sem pendência de comparação. |
| #1141 | Simkl: dedupe por id numérico quando as pontas divergem — integrada no merge 29f807656, sem encerrar a #714. |

## Regra de arquitetura da IA (decisão do dono)

A IA do Nuvio roda **no worker existente, por chamada de API** — sem inferência na TV e **sem bloquear o play**: a escolha pela IA é assíncrona e não pode atrasar o início da reprodução. Não propor inferência local nem caminho síncrono.

## Áreas reservadas — avisar o T3 antes

Mudança estrutural em `src/app.c`, `src/home*.c`, `src/detail.c`, `src/ilha*.c` e `src/streams.c` exige aviso prévio ao T3 (há trabalho paralelo nesses arquivos). UI e painel são frentes do Henrique/T3: não editar visual, foco ou layout sem coordenação.

## Inventário das 153 por frente

Legenda de estado: **aberta** (sem correção em curso) · **em correção** (PR/sessão ativa) · **parcial** (há implementação na 2.1, falta prova) · **verificar** (solução presente, falta confirmação) · **hardware** (depende de TV/aparelho) · **decisão** (depende de produto) · **encerrada**.

### Frente 1 — Sincronização, conta e perfis (15)

| Issue | Estado | Próximo passo |
|---|---|---|
| #843 | **encerrada** | — |
| #697 | **encerrada** | — |
| #679 | parcial | Correção local de herança de preferências restaurou dois perfis e recuperou estado após falha de gravação; faltam teste de cópia inacessível, desligamento e Samsung física. |
| #731 | parcial | Coleções não reproduzidas em bancada com Trakt/customizadas; aguardar dados reais do relato. |
| #714 | parcial | Dedupe Simkl integrado (#1141) sem encerrar a issue; parser aceita formatos sintéticos novos. Falta prova com dados reais de Plan to Watch. |
| #713 | em investigação | Retorno ao zero e perda de progresso após avançar; candidato sem Range retido. Falta vídeo real e retomada. |
| #747 | aberta | Addon não fornece vínculo para distinguir episódios Kitsu/MAL; sem patch — não inferir por namespace, data ou ordem. |
| #639 | parcial | Bancada com dois perfis fictícios descartou respostas tardias de biblioteca e coleções do perfil 1 com o perfil 2 ativo; o relato não informa o serviço e falta Samsung real. |
| #770 | parcial | Publicação/remoção por perfil passou com provedor simulado; falta visibilidade no launcher Sony/Chilihub e ciclo completo no app. |
| #810 | em correção | Arranque por link: PR #1140 em revisão; no emulador o vídeo abriu duas vezes sem PIN. Falta validação da abertura completa, coordenada com Perfis/T3. |
| #698 | parcial | Fileira real com serviço simulado tirou MobLand S2E6 e ofereceu S2E7 — relato não reproduzido; validar fim automático até o fim do vídeo no Android emulado. |
| #1029 | decisão/implementação | Pendente da rodada de sincronização; confirmar escopo com o dono. |
| #798 | decisão/implementação | Idem. |
| #762 | decisão/implementação | Idem. |
| #647 | decisão/implementação | Idem. |

### Frente 2 — Fontes e reprodução Samsung/Tizen (22)

| Issue | Estado | Próximo passo |
|---|---|---|
| #1033 | correção grande | Extrator YouTube embutido no .tpk (feature nova real); destrava #687 e #650. |
| #687 | decisão | Depende da #1033 ou de habilitar YouTube na ordem webOS. |
| #650 | correção | Mesma raiz da #687; depende da #1033. |
| #717 | verificar + hardware | Regra IMDb-primeiro-para-som já está no código; confirmar em Tizen 10. |
| #844 | correção | IMDb trailer sem resposta no Android — reproduzir consulta ao worker no desktop. |
| #353 | correção | Hero trailer toca uma vez só e sem som na LG — lógica de re-trigger + áudio Apple em webOS. |
| #832 | verificar | Provável duplicata do cluster de trailers; verificar junto com #353/#844. |
| #963 | verificar | 2.1 já mantém fonte que não respondeu a tempo; falta log real ou Tizen 4.0 para a mensagem de demora ao abrir o vídeo. |
| #851 | aberta | Fallback de IDs integrado pela #1132 (6270a69); **segue aberta aguardando prova nos addons reais** Kartoons/CNCVerse. |
| #648 | hardware | Addons HTTP listam mas timeout ao tocar (Tizen 6.5); reproduzir URLs do log em bancada, depois TV. |
| #728 | hardware | Network drop Tizen 4.0 (.tpk40); depende dos logs do dono. |
| #1000 | correção | Torrentio/AIOStreams sem streams com Pengu funcionando — diagnosticar em bancada com manifests reais. |
| #809 | verificar | Fontes não carregam na LG; genérica — precisa do log SH4HFC. |
| #765 | correção | "No source add-on installed" no Tizen 5 wgt — falha de sync/registro de conta, não de streams. |
| #691 | hardware | Compõe #765/#1000 no Tizen 5; decompor junto. |
| #943 | decisão | p2p no Tizen 9 — decidir se é suportado oficialmente antes de investir. |
| #684 | correção + hardware | Crash de primeiro lançamento Tizen 6.5; log T7NSN5 pode bastar para diagnosticar, validação final em TV. |
| #769 | verificar | Mesmo sintoma da #684 — consolidar, não declarar duplicata sem confirmar. |
| #754 | correção + hardware | Inversão de imagem Tizen 4 dependente de estado persistido. |
| #705 | correção (UI Henrique) | Lista de fontes trava com 200+ — virtualização; território UI. |
| #785 | verificar (UI Henrique) | Idioma da fonte empurrado para fora da linha. |
| #725 | correção/decisão | Capacidade DTS por modelo webOS — tabela de modelos precisa decisão. |

### Frente 3 — Catálogo, Discover e metadados (22)

| Issue | Estado | Próximo passo |
|---|---|---|
| #870 | **encerrada** | — |
| #756 | **encerrada** | — |
| #979 | correção | C1/webOS: addons ativos não aparecem na Home; diagnóstico independente. |
| #799 | parcial + hardware | Ciclo de vida (pause/resume/pouca memória) integrado; aceite em TV pendente. |
| #748 | fora de escopo | Relato exclusivo .wgt, descontinuado. |
| #711 | em correção | Showcase/52 catálogos: PR #1142 em revisão visual; falta prova de foco/retorno pelo controle e Samsung AU7000. |
| #700 | parcial | Correção de gênero presente; amostra não repetiu filmes com categoria atrasada — falta Sony real e confirmação da fonte correta. |
| #661 | parcial + hardware | 52 catálogos alcançáveis nos dois sentidos; aceite Samsung pendente. |
| #658 | parcial + hardware | Cursor/ponteiro implementado; depende de aparelho. |
| #794 | parcial | `addonOnly` implementado; confirmar seleção real no addon do relato. |
| #739 | decisão | Posters+ existe; pedido sem contrato claro. |
| #720 | decisão | MDBList/W — integração de tracking de progresso precisa decisão de produto. |
| #708 | parcial + hardware | Seletor de pôster corrigido e testado; TV pendente. |
| #676 | parcial | Melhorias de fila/memória; lentidão real não medida. |
| #634 | parcial | Cache por idioma corrigido; causa do relato ainda não provada. |
| #524 | parcial | Fixture exata presente; execução local incompleta. |
| #967 | decisão/escopo | Novo conjunto de fontes árabes — delimitar escopo. |
| #806 | correção | RTL: geometria global ausente; correção independente. |
| #793 | correção | Hebraico: fonte não está no bundle; cobertura parcial de legenda. |
| #791 | correção | Catalão como locale de UI — adicionar às 29 tabelas. |
| #751 | aberta | Dois sintomas árabes não reproduzidos. |
| #260 | decisão estacionada | RTL completo adiado pelo dono. |

### Frente 4 — Player e plataformas (23)

| Issue | Estado | Próximo passo |
|---|---|---|
| #784 | verificar + hardware | Failover P2P manual corrigido; validar na LG real. |
| #783 | parcial + hardware | Retomada após Home corrigida; lentidão de 30 min sem evidência — investigação de performance. |
| #775 | verificar + hardware | Espera por metadados P2P configurável; validar em Samsung real. |
| #759 | verificar + hardware | Correções Android HDR/debrid citam a issue; confirmar com Shield real. |
| #745 | correção | Perda de som acima de 1x no Tizen; comandos de velocidade não pedem mudo — sem prova de causa na Samsung. |
| #740 | parcial + hardware | Bancada Media3 sem preto/perda de posição, com pausas de 0,5–1,7 s nas duas versões; prova visual no app completo e TCL pendentes. |
| #736 | parcial + decisão | TPK40 DTS experimental atrás de flag; validar memória/estabilidade e decidir liberação. |
| #709 | verificar + hardware | Cap de ranges ASS na Tizen 6.0; validar anime na TV afetada. |
| #703 | decisão | WGT descontinuado — redirecionar para .tpk. |
| #701 | parcial + hardware | Zoom/crop cobertos; metade "audio disappears" precisa de LG real. |
| #645 | parcial + decisão | Conversão DV7 opt-in; decidir default/UX após prova na C1/G3. |
| #605 | correção | Strip HDR10+ não afeta Android TV, plataforma da issue. |
| #399 | parcial + hardware | Bitstream TrueHD no Android; falta prova no Ugoos/receiver e seletor manual. |
| #349 | parcial + decisão | Preferência MP4 x P2P — MP4 é contêiner, P2P transporte; decisão de produto. |
| #315 | correção grande | AVI/DivX no Tizen exigiria pipeline de transcodificação/remux. |
| #961 | operacional | VIDAA: publicar e validar na TV — depende de credenciais. |
| #845 | correção + decisão | Batch heterogêneo; separar itens visuais/traduções. |
| #626 | verificar + hardware | Toggle de tunneled playback; validar no Android TV afetado. |
| #135 | hardware | VIDAA — sem bancada não há como fechar causa. |
| #695 | decisão/release | App macOS Apple Silicon pronto; falta decisão de release/notarização. |
| #354 | decisão | Desktop "zero compromises" — decisão ampla de paridade. |
| #307 | parcial + hardware | iOS implementado; falta IPA assinado, distribuição e iPhone físico. |
| #304 | correção (UI Henrique) | Barra lateral de serviços nos outros layouts — UI/produto. |

(O anexo desta frente também citava a PR #1122 — já integrada; não é uma das 153.)

### Frente 5 — webOS Live TV, guia e login (13)

| Issue | Estado | Próximo passo |
|---|---|---|
| #789 | **encerrada** | — |
| #1087 | correção XL | HLS VOD no webOS 11: falta proxy VOD HLS completo (variantes, AES, mux de áudio, seek). |
| #737 | hardware | Login trava em SSL ciphersuite; causa TLS não separada (cifra, SNI, CA, DNS). |
| #642 | parcial + hardware | Anti-crash verificável; restauração do IME depende de decisão/aparelho. |
| #995 | hardware | Xtream vazio no Fire TV — não é o defeito já corrigido da #424; diagnóstico pendente. |
| #800 | parcial + decisão | Agregar canais/Live TV de addons — arquitetura existe, caso exato indeterminado. |
| #776 | parcial + decisão | Guia 7 dias parcial; fanart lido e descartado — decisão de UX. |
| #682 | parcial + hardware | Fallback direto/proxy live webOS existe; harness de teste com bitrot — reparar e validar. |
| #646 | parcial + hardware | Live TV por M3U/Sports Catalogs; validação incompleta. |
| #625 | verificar + hardware | Seleção prematura de vídeo removida na 2.0.8; persistência no aparelho. |
| #424 | parcial + hardware | Categorias >256 corrigidas; desempenho não provado. |
| #302 | correção grande | Stall de MPEG-TS no Tizen — watchdog reabre, falta reconexão contínua/sem costura. |
| #802 | parcial | DASH/Xtream TS tratados; TS de addon genérico incerto. |

### Frente 6 — Legendas (17)

| Issue | Estado | Próximo passo |
|---|---|---|
| #1096 | **encerrada** | — |
| #777 | verificar | es-419 x es-ES integrado (inclui série #1137); verificação de comportamento. |
| #743 | verificar | Ajuste "Evitar legendas SDH" existe; provável candidata a fechar após verificação — evitar SDH na escolha não prova remoção do texto SDH. |
| #772 | verificar + hardware | Saltos ASS corrigidos; confirmação em Tizen real. |
| #786 | verificar + hardware | Árabe embutida anime — série integrada; confirmação em aparelho. |
| #710 | verificar + hardware | Sync/perda de rede — série integrada; confirmação em aparelho. |
| #637 | parcial | Negrito árabe corrigido (#1127): no Mac a espessura mudou e a legenda encurtou de 1047 para 916 px — vídeo simulado, falta teste no emulador Android e TCL. |
| #1079 | correção (UI) | Rolagem da lista de legendas; encosta em UI — alinhar com Henrique. |
| #910 | correção | Tags ASS vazando como texto no caminho Android; portar/verificar equivalente nv_sign. |
| #778 | correção + hardware | Legendas somem e voltam com input na LG — investigação em assrender/render loop. |
| #665 | correção + hardware | Embutida falha como primária mas funciona como 2ª — investigação única do caminho primário x legenda2; secundária aceita só SRT/VTT externo no seletor testado. |
| #671 | correção + hardware | Texto simples e formatado visível em GL de software nas três versões; preferências novas e migradas já testadas na Mesa. Faltam AVPlay, driver e composição em Tizen 10 físico. |
| #773 | correção + hardware | LG: embutidas nem enumeram ("Subtitles 0") — defeito de enumeração webOS. |
| #915 | correção + hardware | Provável mesmo defeito da #671 por baixo (AVPlay). |
| #719 | correção + hardware | LG: embutidas param no meio — parente da #778. |
| #831 | correção + hardware | Embutida "buga" as outras; imagem PGS sintética apareceu só com faixa ativa em Linux — falta TV real. |
| #1074 | decisão | Fontes custom de legenda + downloads offline — decisão de produto/UI. |

### Frente 7 — Demais plataformas, redes e pedidos diversos (40)

| Issue | Estado | Próximo passo |
|---|---|---|
| #1081 | correção grande | Eventos do player para addons — contrato novo. |
| #1001 | parcial | Bancada leu legendas vinculadas ao vídeo e nenhuma quando só o catálogo as listava; formato do servidor do relato não confirmado — validar com Emby real e corrigir o teste (fixture 42 x LEG_MAX 256). |
| #850 | correção grande | Acessibilidade/leitor de tela — começar por uma plataforma. |
| #805 | correção | Streams somente com `ytId` não entram no parser. |
| #804 | hardware | P2P no webOS 3.9 — precisa do log QGS515 completo. |
| #797 | parcial | CTA do carrossel abre detalhe, não reproduz/retoma — ações pedidas na Android TV ausentes. |
| #788 | verificar | Discover por filtros implementado; validar caso de documentários. |
| #787 | fora de escopo | Relato exclusivo .wgt, descontinuado. |
| #782 | parcial | Seletor clássico existe; engasgo ao abrir/rolar não medido no aparelho. |
| #774 | verificar | Contraste de fontes carregando — confirmar com a pessoa (daltonismo). |
| #768 | verificar + hardware | Barras pretas HDR/DV — teste de host inconclusivo; validar em Android TV. |
| #766 | verificar + hardware | Retenção/limpeza de dumps implementada; validar no aparelho. |
| #764 | correção grande | Cache write-ahead: miss devolve URL original; falta read-through local. |
| #753 | verificar | Biblioteca TorBox implementada; confirmar com conta real. |
| #750 | correção pequena | RIGHT no menu lateral — alterar semântica e validar com Magic Remote. |
| #746 | parcial composto | Coleções/perfis/capas/Simkl — dividir por sintoma. |
| #742 | verificar | Backend self-hosted implementado; validação E2E pendente. |
| #741 | parcial | Playlists próprias no Discover — confirmar contrato AIOmetadata. |
| #738 | verificar + hardware | Logos de canais no Discord implementados; validar em plataforma. |
| #735 | composto | Sobrepõe #1001; separar painel de info de reprodução como feature. |
| #724 | parcial | Discover/canais ausentes — identificar se faltam dados ou navegação. |
| #723 | decisão de design | Melhorias visuais — escolher item e validar no Google TV Streamer. |
| #707 | hardware/rede | MediaFusion/TorBox "sem internet" — analisar log Bz7m54. |
| #706 | verificar — concluído em host | Screensaver bloqueado durante reprodução verificado. |
| #704 | verificar | Busca por voz coberta; validar no aparelho do relato. |
| #702 | hardware | Crash ao navegar episódios no Tizen 9 — log 419DCD. |
| #699 | parcial | Classificação etária não renderizada no detalhe; séries sem `content_ratings`. |
| #677 | parcial + hardware | Foco volta ao início da fileira — validar log 025TE8 no webOS. |
| #664 | decisão | Thumbnails sem chave SeekrTV — decisão de provedor/termos. |
| #288 | hardware | Fundo no modelo/plataforma indicados — não dá para dimensionar sem aparelho/log. |
| #324 | aberta | Relatório agregado, não um único defeito — decompor antes de implementar. |
| #342 | decisão/visual | Escolha visual pendente de aceitação objetiva. |
| #348 | decisão/visual | Escolha visual pendente de aceitação objetiva. |
| #457 | parcial | Metadados/agrupamento de fontes com cobertura na 2.1 — validar. |
| #458 | parcial | Metadados/agrupamento de fontes com cobertura na 2.1 — validar. |
| #494 | parcial | Avaliações com cobertura parcial. |
| #514 | parcial | Avaliações com cobertura na branch — validar. |
| #636 | composta | Três perguntas concretas — dividir antes de implementar. |
| #659 | parcial | Fundos por fileira com cobertura na 2.1 — validar. |
| #663 | decisão | Variante Lite para Tizen 4 — decisão de produto. |

### Fora dos anexos — #722

| Issue | Estado | Próximo passo |
|---|---|---|
| #722 | aberta | Filtro regional de áudio/legendas: verificada em rodada própria; na simulação a 2.1 oculta a fonte quando recebe só o nome da foto da LG, e a bandeira do tablet não prova o que a TV recebeu. Confrontar o filtro com as pistas nas fotos de MobLand enviadas pelo autor — a prova anterior usou exemplos inventados. |

### Novas, fora das 153 originais

| Issue | Estado | Próximo passo |
|---|---|---|
| #1124 | nova | Triagem pendente. |
| #1125 | nova | Triagem pendente. |

## Trabalho em andamento agora

- **PR #1140** (arranque por link, #810): em revisão; validação completa pendente.
- **PR #1142** (Showcase/52 catálogos, #711): em revisão visual independente; falta controle real e Samsung AU7000.
- **#851**: aberta aguardando prova nos addons reais após a #1132 integrada.

## Próxima fila recomendada

1. Fechar validação da #1140 e #1142 com prova de controle/aparelho; não aprovar visual sem captura 1920×1080.
2. Provar a #851 nos addons reais Kartoons/CNCVerse — único critério de fechamento aceito.
3. Retomada e player: #698, #713, #740, #770 no fluxo completo, separando bancada, emulador e aparelho físico.
4. Legendas embutidas: investigação única do caminho primário x segunda faixa (#665, #671, #773, #915, #719, #831).
5. Confrontar #722 com as fotos reais de MobLand.
6. Verificações baratas já maduras para fechar: #743, #772, #786, #710, #777 (todas com série integrada, falta confirmação).
7. Só depois de UI, desempenho global e validações externas, planejar a etapa C9. Não iniciar release ou deploy antes da autorização correspondente.

## Regras para o próximo agente

- Trabalhar sobre `integracao/2.1`; antes de alterar código, ler `.devin/rules/integracao-21.md` e `REVIEW.md`.
- Merge em `integracao/2.1` só com merge commit.
- Rodar `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` em Linux para cada PR pronta.
- Não confundir teste sintético, bancada Linux/Mac ("Mesa"), emulador Android e TV física. Bancada não é evidência em aparelho.
- Mudanças visuais, foco, input, animação, shader ou layout exigem revisão visual externa com capturas 1920×1080.
- IA: API do worker existente, assíncrona, sem bloquear o play, sem inferência na TV (ver seção própria).
- WGT descontinuado: Samsung é `.tpk` (`NV_TPK`/`NV_TPK40`); ignorar achados sobre WGT.
- Contar issues por GraphQL paginado e confirmar cada encerramento individualmente; a REST mistura PRs na paginação.
- Antes de mudança estrutural nos arquivos reservados, avisar o T3.
- Não fazer merge desta documentação: o handoff deve ser revisado no próprio GitHub.

## Referências

- [Base integracao/2.1](https://github.com/iqui27/nuvio-native-legacy/tree/integracao/2.1)
- [PR #1140](https://github.com/iqui27/nuvio-native-legacy/pull/1140) · [PR #1142](https://github.com/iqui27/nuvio-native-legacy/pull/1142)
- [PR #1132 integrada](https://github.com/iqui27/nuvio-native-legacy/pull/1132) · [PR #1137 integrada](https://github.com/iqui27/nuvio-native-legacy/pull/1137) · [PR #1141 integrada](https://github.com/iqui27/nuvio-native-legacy/pull/1141)
- [Issue #722](https://github.com/iqui27/nuvio-native-legacy/issues/722) · [Issue #851](https://github.com/iqui27/nuvio-native-legacy/issues/851) · [Issue #740](https://github.com/iqui27/nuvio-native-legacy/issues/740) · [Issue #1124](https://github.com/iqui27/nuvio-native-legacy/issues/1124) · [Issue #1125](https://github.com/iqui27/nuvio-native-legacy/issues/1125)
