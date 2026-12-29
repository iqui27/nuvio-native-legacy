# Quando já sabemos o suficiente para dar Play?

**Dossiê de pesquisa · Nuvio Native Legacy · 29/12/2026 · base local `a9c060a96`**

**Próxima etapa.** O [plano por fase e plataforma](play-instantaneo-21.md) aplica este estudo à base `f3a8bddb5` e registra os testes de integração. As referências ao WGT abaixo são históricas. A entrega Samsung segue no TPK nativo.

Este documento revê [o estudo inicial](do-clique-a-cena.md) com fontes novas, documentação versionada e ensaios locais. O foco é descobrir onde existe uma vantagem de produto antes de decidir o que construir. Não há proposta de lançamento, cronograma ou alteração no aplicativo.

## O achado que muda a discussão

**Duas escolhas feitas para ajudar o leigo podem competir entre si.** Com a recuperação entre provedores ou add-ons ativa, o caminho principal de filmes e séries aguarda a conclusão da busca antes de iniciar sua decisão. Sem essa política, ele pode aceitar resultados parciais. Portanto, ativar uma proteção para depois da falha pode aumentar a espera antes da primeira tentativa, inclusive se ela for bem-sucedida.

A pergunta mais promissora é **quando uma resposta que ainda falta deixou de poder mudar a escolha da pessoa?** Se ela só puder oferecer uma alternativa inferior na ordem configurada, vale distinguir a hora de iniciar da hora de terminar de montar a reserva. Há um limite importante. Em modo “aguardar todos”, a espera é explícita. E uma resposta pendente de provedor prioritário pode mudar a escolha. A primeira URL disponível não encerra essa discussão.

| Evidência | O que autoriza concluir | O que permanece aberto |
|---|---|---|
| Leitura do roteador e das duas políticas | A condição para decidir antes do fim muda conforme o modo | Frequência de uso por modo e impacto real |
| Servidor local com quatro add-ons simulados | Uma candidata de maior prioridade chegou cerca de 1,5 s antes do fim da coleta | Tempo de rede real, resolução e primeiro quadro |
| Teste da política de recuperação | A política sabe escolher e esperar enquanto a lista está incompleta | Integração com a interface e troca segura em TV |
| Prime Video, NSDI 2026 | A mesma mudança na rede beneficia alguns aparelhos e prejudica outros | Quais modelos do Nuvio respondem da mesma forma |
| Documentação e código Android | “Preparado” pode significar que a memória chegou ao limite | Segundos efetivamente disponíveis, faixa correta e cena visível |

### O que eu revisaria do estudo anterior

- O índice físico **permanece estável quando uma resposta é acrescentada**. A posição visual muda. Uma substituição integral muda a geração. Ainda é necessário revalidar prioridade, perfil, alvo e configuração.
- O Play parcial não vale para todos os modos. O ensaio de busca parcial não atravessa o fluxo completo de recuperação. Tratar os dois como um só esconderia o motivo da espera.
- “Já existe IA” não significa que todas as rotas usem a mesma ordenação. Encontrei o disparo no seletor comum. No caminho específico de recuperação, encontrei uma fila com regras próprias.
- O conflito com trailer está confirmado como condição de entrada da preparação de vídeo na ficha. O tamanho do efeito continua desconhecido. Ele não impede necessariamente a busca de metadados.
- Os 2 s até a imagem continuam sendo uma ambição. Não há benchmark controlado que permita afirmar o tempo atual da Netflix ou do Nuvio neste conjunto de TVs.

## 1. Reconstrução do fluxo real

### O ponto em que as rotas se separam

No [roteador de VOD](../../src/app.c#L11458), enquanto a busca está ativa, a decisão parcial requer que a política de troca esteja desligada. A [função que decide com respostas parciais](../../src/app.c#L331) também exclui canais. Para a busca comum de filmes e séries, o quadro é este.

| Estado | Sem troca entre provedores/add-ons | Com pelo menos uma troca ligada |
|---|---|---|
| Ficha aberta, busca em curso | O preparo da ficha aguarda | O preparo da ficha aguarda |
| OK sem atalho válido, busca em curso | Pode decidir se ordem, preferência e qualidade permitem | A condição externa impede a decisão parcial nessa entrada |
| Fim da coleta, inclusive incompleta | Seletor comum ou reaproveitamento válido | Política de recuperação ou reaproveitamento válido |
| Já existe escolha ou vídeo preparado | Pode adotar, conforme contexto | Pode adotar a sessão preparada e seus limites |
| Retomar por link guardado, episódio preparado ou escolha explícita | Caminhos específicos | Caminhos específicos. Não extrapolar a condição anterior |

Fontes primárias locais — [preparo da ficha](../../src/app.c#L3356), [reúso ao pressionar OK](../../src/app.c#L9387), [seleção da política](../../src/app.c#L11566), [opções por perfil](../../src/fontefalha.c#L241) e [valores iniciais](../../src/fontefalha.c#L71). O inicializador zera as duas opções. Configuração salva ou migrada pode ser diferente. Não conhecemos a distribuição instalada.

**Por que a espera existe faz diferença.** A [política de falha](../../src/fontefalha.c#L449) preserva orçamento, prioridade de provedores e escolha explícita. Com lista parcial, pode devolver uma rota ou pedir mais resultados. Se não há alternativa do provedor atual, evita avançar cedo demais. Porém, encontrar uma opção nesse provedor não prova que outra opção mais prioritária não chegará. Simplesmente retirar a condição do roteador não garante a mesma escolha.

### O que de fato poderia ficar pronto

| Camada | Evidência | Armadilha |
|---|---|---|
| Lista | [addons.c](../../src/addons.c#L943) publica resultados na interface e [streams.c](../../src/streams.c#L1164) acrescenta ao fim do vetor | A lista visual pode mudar sem nova geração. Revalidar também a revisão e a elegibilidade. Não guardar ponteiro para vetor que pode sofrer realocação. |
| Escolha | [fonteauto.c](../../src/fonteauto.c#L107) distingue preferência, prazo, grupo, ordem e qualidade | Há uma prova útil já existente. Se o melhor grupo ainda pendente é inferior ao atual, a regra pode liberar a escolha. Não extrapolar essa prova a outros filtros. |
| Disponibilidade | [streams.c](../../src/streams.c#L3709) e [debrid.c](../../src/debrid.c#L2323) | No seletor comum, até 80 candidatas elegíveis sem link entram no caminho de consulta. Os 2.500 ms passados por serviço são verificados entre lotes, após o primeiro. Não são um teto rígido da operação. Links diretos e casos já conhecidos podem não pagar esse custo. |
| IA | [streams.c](../../src/streams.c#L3912), [aplicação](../../src/streams.c#L3972), [outra rota](../../src/streams.c#L2945) | O seletor comum dispara IA antes da consulta de disponibilidade. Acelerar essa consulta pode diminuir a janela para a IA responder. O que importa é o resultado para a pessoa. |
| Vídeo | [NvPlayer.kt](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L1046) | Token, URL, cabeçalhos, posição, fração, idioma, estéreo, buffer e cache participam da adoção. Um preparo pode consumir dados e acabar em abertura fria. Comparar os motivos localmente sem registrar os valores sensíveis. |
| Legenda | [player.c](../../src/player.c#L3901), [mkvass.h](../../src/mkvass.h#L134) | Uma verificação de legenda MKV pendente pode manter o estado em preparação mesmo com vídeo pronto, dentro da janela de 4 s. É uma condição de estado. A adoção aceita certos preparos em andamento. Não sumarizar como “4 s de atraso”. |
| Exibição | [player.c](../../src/player.c#L8560), [Samsung web](../../src/video_tizen.c#L1505) | Alguns logs usam a preparação como marco, outros exigem avanço do vídeo. Compará-los como se fossem o mesmo evento é enganoso. |

### O que medi de verdade

Executei [o ensaio de respostas parciais](../../tests/fontes_parcial.sh) no Mac, com servidor HTTP local, código real de coleta e resultados programados. Na segunda rodada, em “Primeira da lista”, o add-on instalado primeiro era o mais lento entre os dois candidatos relevantes.

| Evento observado | Tempo informado |
|---|---:|
| Primeiro add-on com duas fontes 1080p | 406 ms de requisição |
| Primeira publicação na lista | 409 ms desde o início da busca |
| Add-on prioritário com 4K | 1.504 ms de requisição |
| Add-on posterior com 720p | 3.003 ms de requisição |
| Encerramento da busca parcial, com um add-on com erro 500 | 3.006 ms desde o início da busca |

O teste confirma a decisão por ordem antes do último add-on. Os relógios de requisição e de busca têm origens ligeiramente diferentes. A diferença de cerca de **1,5 s é uma janela ilustrativa**, sem medição de ganho de reprodução. O ensaio não baixa filme, não mede decoder e não cobre o clique de ponta a ponta. A amostra é deliberadamente artificial.

Considere uma coleta que termina aos 3,0 s, uma decisão segura aos 1,5 s e 800 ms hipotéticos de trabalho reutilizável. Se o OK ocorre aos 1,8 s, só 300 ms desse trabalho caberiam antes do clique. Se uma política ainda exige o fim da coleta, antecipar esses 300 ms não equivale a eliminar os 1,2 s restantes. São mecanismos diferentes. Se o OK chega aos 4,0 s, a preparação comum pode já estar completa e o ganho adicional ser zero.

### Como saber se a fonte já é definitiva

Quatro exemplos esclarecem a diferença entre certeza e previsão.

| O que já chegou | O que ainda falta | Leitura |
|---|---|---|
| Fonte permitida do primeiro add-on, dentro do teto, em ordem estrita | Apenas add-ons de ordem inferior, sem preferência pendente nem provedor melhor | A ordem pode estar decidida. Falta confirmar que a fonte funciona. |
| 1080p com áudio correto | O provedor favorito ainda pode oferecer a edição 4K exigida | Ser rápida não torna a primeira opção equivalente. |
| Mesmo grupo do episódio anterior | Faixas, corte ou validade desconhecidos | Identidade de grupo ajuda a prever, sem garantir continuidade. |
| Resposta prioritária disponível | Usuário pediu “todos os add-ons” ou seleção manual | A preferência prevalece. Não inferir autorização para resolver ou baixar. |

Uma pergunta nova para o produto é quantas vezes **a última resposta muda alguma coisa**. Contar separadamente mudança de vencedora, mudança só da reserva, resposta sem utilidade e caso impossível de determinar. Se a busca tiver sido cancelada antes do fim, a resposta ausente é desconhecida. Não iniciar tráfego adicional para preencher essa lacuna.

## 2. Concorrentes e pesquisas que mudam a hipótese

### Prime Video e MIT · escolher a política por aparelho

O trabalho [Predict, Prune, Play, NSDI 2026](https://www.usenix.org/conference/nsdi26/presentation/sharma) descreve o AZEEM. O sistema usa poucas observações de uma nova família de aparelhos para restringir as combinações de reprodução que vale a pena explorar. A avaliação em parte do tráfego de produção encontrou **2,7% de ganho relativo médio em qualidade de experiência e 10,6% no percentil 90**, comparados ao sistema de ajuste anterior. Esses percentuais não representam redução do tempo de abertura.

A observação mais relevante está na [discussão da figura 1 e no apêndice](https://www.usenix.org/system/files/nsdi26-sharma.pdf#page=4). Ao passar de uma para três requisições paralelas, parte dos modelos melhorou e parte piorou. A mesma receita é arriscada até dentro de uma marca.

O Nuvio já possui [download progressivo em partes](../../android/app/src/main/java/space/nuvio/nativelegacy/ParaleloDataSource.kt#L23) e [controle de conexões](../../android/app/src/main/java/space/nuvio/nativelegacy/MediaHttpBudget.kt#L14). Há três concorrências distintas.

1. Buscar listas em mais de um add-on.
2. Verificar várias candidatas, operação que pode consumir cota.
3. Ler diferentes intervalos do **mesmo arquivo** que já foi escolhido.

O resultado do Prime Video é particularmente relevante ao terceiro caso. Não justifica abrir mais candidatas. O controle local registra um teto comum de quatro intercâmbios e, em hosts específicos, três para o player e uma vaga para leitores C. Há exceções explícitas. Um limite de segurança é um máximo, não uma recomendação de uso constante.

**Ideia para o Nuvio.** Aprender qual configuração funciona para uma família de TV, firmware, origem e tipo de mídia. Um dispositivo novo poderia herdar uma configuração conservadora de uma família parecida. Quando um firmware muda, a confiança herdada diminui. O controle parental, a escolha manual, a qualidade e os limites da conta são restrições fixas. O modelo não deveria experimentar com esses limites.

### DeLoad · prever quantos bytes merecem ser baixados

[DeLoad](https://arxiv.org/abs/2510.18459) combina previsão de permanência e tamanho variável das tarefas de pré-carga. O resumo dos autores relata, em uma plataforma comercial de vídeos curtos, 3,76% menos consumo de banda e 0,09% mais tempo assistido. Os números maiores da avaliação offline usam outra métrica. A publicação é um preprint e o contexto difere de filmes longos na TV.

O princípio transferível é prever **até onde preparar**. Um perfil que costuma passar por dez capas e escolher a última não deveria causar dez preparos de vídeo. Já quem volta ao episódio pausado há dois minutos oferece uma intenção forte. Ainda assim, é preciso validar a edição, a rede, a posição, a conta e a permissão de pré-carga.

Uma forma de comparar alternativas sem treinar uma rede neural é estimar, por contexto, o tempo recuperado por MiB desperdiçado. Exemplo fictício em 100 navegações com preparo de 4 MiB cada, supondo que cada adoção evite 800 ms e consuma todo o trecho.

| Adoções | Tempo total recuperado | Dados sem uso | Ganho médio por navegação |
|---:|---:|---:|---:|
| 5 | 4 s | 380 MiB | 40 ms |
| 50 | 40 s | 200 MiB | 400 ms |
| 90 | 72 s | 40 MiB | 720 ms |

São contas de sensibilidade. A estimativa real precisa descontar bytes descartados dentro de cada adoção, contenção sobre o vídeo atual e custo de preparar uma fonte errada. Se um pedido cria arquivo ou cobra uma operação sem autorização, ele está fora da comparação.

### O que outras experiências já tornaram básico

| Produto ou pesquisa | Evidência atualizada | Onde ainda há espaço |
|---|---|---|
| [Stremio Smart TV #89, 09/11/2026](https://blog.stremio.com/stremio-tech-update-89-stremio-smart-tv-update/) | Seleção inicial de áudio e continuidade de áudio e legenda, inclusive desligada, para o episódio seguinte | O Nuvio já possui [memória de áudio](../../src/audiomemoria.h) e [de legenda](../../src/legmemoria.h). A diferença perceptível seria preservar o significado da faixa entre fontes de fornecedores diferentes. |
| [Infuse 8.5](https://firecore.com/blog/infuse-85-smarter-streaming) e [Plex](https://support.plex.tv/articles/115007570148-automatically-adjust-quality-when-streaming/) | Infuse mantém o original por padrão e permite pedir conversão ao servidor. Plex adapta qualidade em cenários compatíveis. | Identificar se o problema é só o áudio ou contêiner evita sacrificar vídeo. Servidor próprio ou parceiro é pré-requisito para converter. |
| [Netflix AV1](https://netflixtechblog.com/av1-now-powering-30-of-netflix-streaming-02f592242d80) e [VMAF v1](https://netflixtechblog.com/vmaf-v1-good-is-not-good-enough-60d7e4244ea8) | A Netflix combina eficiência de codificação, certificação por aparelho e avaliação perceptual. A revisão do VMAF discute limitações anteriores com resolução e movimento. | A melhor variante exige compatibilidade real. Não inferir VMAF de nomes ou bitrate. A avaliação de referência requer acesso aos vídeos apropriados. |
| [Bitmovin](https://bitmovin.com/demos/channel-switching) | Demonstra troca de fonte preservando a inicialização do player. | Distinguir o custo de desmontar a sessão do custo de adquirir a próxima mídia. A demonstração web não garante o mesmo resultado em TV nativa. |
| [Roku Video](https://developer.roku.com/dev/docs/video) | Distingue pré-carga concluída e posição efetiva de início. Limita a uma pré-carga por vez nesse mecanismo. | Confirmar a cena atingida, além do sucesso da abertura. É uma referência de produto mesmo sem backend Roku. |
| [Apple AVMetrics](https://developer.apple.com/videos/play/wwdc2024/10113/) | O exemplo de diagnóstico liga atraso a eventos anteriores de carregamento e chave. | Atribuir o problema à etapa que bloqueou a próxima. Evitar classificar tudo como “internet lenta”. |
| [Puffer, NSDI 2020](https://www.usenix.org/conference/nsdi20/presentation/yan) | O trabalho compara políticas em condições reais e documenta limites da emulação. | Resultados simulados ajudam a eliminar ideias ruins. Não substituem observação de sessões completas. |

## 3. Android · o que mudou desde a versão embarcada

O [Gradle local](../../android/app/build.gradle.kts#L143) fixa **Media3 1.8.0**, usa o decoder FFmpeg Jellyfin 1.8.0+1 e reconstrói o pacote HLS para substituir uma classe e suas internas. O Context7 retornou a documentação **1.8.1** para a consulta 1.8.0. A [publicação exata da versão 1.8.0](https://github.com/androidx/media/releases/tag/1.8.0) foi conferida separadamente. Na [tabela oficial](https://developer.android.com/jetpack/androidx/releases/media3), atualização de 21/12/2026, constam **1.11.2 estável e 1.12.0-rc02 candidata**.

| Linha | Mudança relevante | Leitura para este projeto |
|---|---|---|
| [1.8.0](https://github.com/androidx/media/releases/tag/1.8.0) | A reprodução de uma `PreloadMediaSource` exige a mesma thread de reprodução do preparo. | O caminho do próximo episódio fornece o looper na [criação da fonte](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L1016) e [na construção do player](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L1784). Preservar essa propriedade. |
| [1.9](https://developer.android.com/blog/posts/media3-whats-new) | Adiciona pré-carga de intervalos para cache em disco e limite agregado de memória para o gerenciador. | O projeto já tem cache e tetos específicos. O benefício potencial está em reusar trechos com menos RAM. Depende da identidade estável da representação e das permissões de cache. |
| [1.10](https://developer.android.com/blog/posts/media3-1-10-is-out) | Permite recorrer a outra localização HLS em erro quando o conteúdo oferece redundância. | Uma origem redundante da mesma apresentação pode evitar trocar de edição. Não converte duas URLs arbitrárias em variantes intercambiáveis. |
| [1.11](https://developer.android.com/blog/posts/media3-1-11-whats-new) | Introduz `PlayerPool` para reciclar players em listas de vídeos curtos e uma extensão de rede Ktor. | Pode informar prévias. Um pool de players em TV com pouca RAM pode piorar o filme principal. Não equivale a acelerar automaticamente o Nuvio. |
| [1.12 em pré-lançamento](https://developer.android.com/jetpack/androidx/releases/media3#1.12.0-alpha01) | As notas citam correção de retenção de memória com múltiplas chamadas de preload sobre a mesma fonte. [Relato #3445](https://github.com/androidx/media/issues/3445) feito na 1.11.1. | O caminho [de posição fracionária](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L973) pode chamar preload novamente após obter duração. Só ocorre se houver fração pendente. A semelhança é motivo de investigação, sem prova de vazamento na 1.8.0 local. |

**Achado verificável na dependência.** A [adaptação local](../../android/app/src/main/java/androidx/media3/exoplayer/hls/HlsChunkSource.java#L910) trata playlists LL-HLS que ainda só contêm partes finais. Comparei a seleção de segmento da [1.8.0](https://github.com/androidx/media/blob/1.8.0/libraries/exoplayer_hls/src/main/java/androidx/media3/exoplayer/hls/HlsChunkSource.java), [1.11.2](https://github.com/androidx/media/blob/1.11.2/libraries/exoplayer_hls/src/main/java/androidx/media3/exoplayer/hls/HlsChunkSource.java#L1051) e [1.12.0-rc02](https://github.com/androidx/media/blob/1.12.0-rc02/libraries/exoplayer_hls/src/main/java/androidx/media3/exoplayer/hls/HlsChunkSource.java#L1051). A guarda para ausência de segmentos aparece nas duas últimas nesse ponto. A aritmética das partes adjacentes também difere. Isso reduz uma possível razão para carregar a adaptação no futuro. Não demonstra paridade total, compatibilidade binária do FFmpeg ou ganho de latência.

### O vídeo pode estar “pronto” com menos de um segundo

No [controle de preparo](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L489), o limite específico de memória e a duração são condições alternativas. O [próximo episódio](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L1002) pode publicar estado pronto ao atingir 2,5 s **ou** esgotar o teto com faixas prontas. Há outras condições de reprodução após a adoção. O número pode superestimar a folga disponível em arquivos pesados.

| Taxa média total | Mídia teórica em 8 MiB | Mídia teórica em 16 MiB | Volume teórico para 2,5 s |
|---:|---:|---:|---:|
| 10 Mb/s | 6,71 s | 13,42 s | 2,98 MiB |
| 25 Mb/s | 2,68 s | 5,37 s | 7,45 MiB |
| 50 Mb/s | 1,34 s | 2,68 s | 14,90 MiB |
| 80 Mb/s | 0,84 s | 1,68 s | 23,84 MiB |

Conta idealizada — segundos = MiB × 8 × 1.048.576 ÷ bits por segundo. A política também limita o preparo a aproximadamente 5 s de mídia. Picos, amostras, filas de áudio e alocação alteram o resultado. A 8 MiB, acima de aproximadamente **26,84 Mb/s**, 2,5 s já não cabem no modelo ideal. Não faz sentido avaliar a pré-carga apenas por um indicador binário.

O [guia Android TV](https://developer.android.com/training/tv/playback/memory) cita para TVs de 1 GB uma referência de 280 MB de memória total do aplicativo, incluindo categorias além do heap. O [código local](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L1586) documenta encerramento histórico por pressão de memória. Aumentar indiscriminadamente o teto pode transformar uma espera em reinício do app.

**Há também uma espera depois do decoder.** A [documentação Android](https://developer.android.com/media/optimize/performance/frame-rate) descreve telas pretas de um ou dois segundos em alguns aparelhos ao trocar a taxa de atualização. O [AFR local](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L2417) procura modos compatíveis e já distingue títulos de trailers. Se o callback de vídeo for rápido e a tela continuar preta, o atraso pode estar na saída. É necessário observar a imagem no painel para separar os casos.

## 4. TVs e distribuição · novidades que não dependem de uma nova IA

### Samsung e LG exigem respostas diferentes

**Samsung WGT.** A documentação [AVPlay](https://developer.samsung.com/smarttv/develop/api-references/samsung-product-api-references/avplay-api.html) descreve `PREBUFFER_MODE` com posição em milissegundos. Nesse modo, o callback de sucesso de `prepareAsync` passa a sinalizar o fim da pré-carga. Há um exemplo com dois players e `getVideoSeamlessInfo()`, comparando varredura e rotação. Isso torna plausível investigar a próxima reprodução no backend web quando o modelo e o serviço comportarem as duas sessões. Um detalhe crítico é que reutilizar o relógio atual mudaria o significado da métrica.

**Samsung TPK.** [video_tpk.c](../../src/video_tpk.c#L121) recebe sinais do host nativo. Uma API JavaScript disponível no WGT não comprova a mesma capacidade no TPK. Mudar de app e retornar também é uma jornada própria. A [documentação de multitarefa](https://developer.samsung.com/smarttv/develop/guides/fundamentals/multitasking.html) descreve a pausa da execução web. URLs e sessões podem envelhecer durante a suspensão.

**LG.** A [FAQ oficial](https://webostv.developer.lge.com/faq/can-i-use-two-video-tags-at-the-same-time) não oferece suporte ao uso simultâneo de duas tags de vídeo ou vídeo e áudio no app web. Isso não determina por si só a capacidade da integração nativa uMS. A conclusão segura é separar preparo de metadados e rede da posse do decoder. A [documentação de ciclo de vida](https://webostv.developer.lge.com/develop/getting-started/app-lifecycle) também distingue retomar de relançar após encerramento.

### Ao vivo · três tempos que o usuário sente como um só

| Pergunta | Medida | Tecnologia pertinente |
|---|---|---|
| Apertei canal acima. Quando vejo o novo canal? | OK até novo quadro e áudio do novo canal | Reúso de player, lista dos vizinhos, origem válida, acesso ao próximo quadro independente |
| Quanto estou atrás da transmissão? | Diferença para referência de produção confiável | [LL-HLS](https://developer.apple.com/documentation/http-live-streaming/enabling-low-latency-http-live-streaming-hls), [DASH de baixa latência](https://dashif.org/dash.js/pages/usage/low-latency.html), segmentos parciais e controle da distância ao vivo |
| Após uma falha, quanto demora até voltar ao normal? | Duração da interrupção, recuperação e desvio posterior | Retorno à borda ao vivo por ajuste temporário de velocidade ou salto controlado, quando o player permite |

Em canais, a [implementação local](../../src/app.c#L11480) já tem caminhos próprios, inclusive conferência de playlists e tratamento específico de provedores. O cache de vizinhos em [fontecache.h](../../src/fontecache.h) pode antecipar listas sem manter três vídeos abertos. Abrir mais sessões seria particularmente ruim para serviços com um único acesso.

**Media over QUIC.** O [rascunho IETF consultado](https://datatracker.ietf.org/doc/html/draft-ietf-moq-transport) é o draft 23, de novembro de 2026. O [anúncio de relays da Cloudflare](https://blog.cloudflare.com/moq-relays/) documenta versões 14 e 16 naquele lançamento. A comparação mostra por que a palavra “MoQ” sozinha não assegura interoperabilidade. Não determina o suporte atual de todas as instalações. É interessante para distribuição ao vivo sob controle do serviço. Não elimina espera de add-ons nem dá suporte automático a arquivos externos.

### Quando o servidor participa da decisão

- **CMSD.** Context7 e [dash.js](https://dashif.org/dash.js/pages/usage/cmsd.html) documentam o peso da estimativa de vazão do servidor em relação à medição do cliente. O valor 0,5 da página é um exemplo. Uma CDN pode estar saudável enquanto o último trecho de Wi‑Fi sofre. O caso útil é detectar desacordo, sem substituir cegamente a leitura local.
- **Múltiplas origens.** [DASH Content Steering](https://dashif.org/dash.js/pages/usage/content-steering.html) e [HLS Content Steering](https://developer.apple.com/videos/play/wwdc2021/10141/) orientam a seleção de caminhos de uma apresentação controlada. Essa é a melhor situação para continuidade discreta porque o conteúdo pode manter a linha do tempo. Em arquivos soltos, o equivalente exige evidência de edição.
- **Sinalização da edição.** O [EIDR Edit ID](https://www.eidr.org/documents/EIDR%20Data%20Fields%20Reference.pdf#page=67) identifica um corte de uma obra. A [heurística atual](../../src/streams.c#L5729) entende marcadores de edição e trata ausência de identificação de corte como versão de cinema na comparação. Para uma troca silenciosa, “edição não informada” deve ter confiança menor que “mesma edição verificada”. Mesmo Edit ID não garante o mesmo ponto inicial, dublagem ou offsets.
- **Dois níveis de confiança.** Mesmo arquivo e mesma representação permitem avaliar reúso de intervalos validados. Mesma montagem em outro encode permite considerar continuidade temporal, mas não misturar bytes. Apenas título e episódio iguais permitem sugerir uma alternativa, sem assegurar o mesmo minuto.

## 5. Onde pode nascer uma experiência diferente

São hipóteses de produto. Não há aqui afirmação de patente, exclusividade de mercado ou benefício medido.

### A. Começar quando as respostas restantes só servem de reserva

Imagine que a pessoa escolheu uma ordem e a fonte mais prioritária já apareceu com áudio e qualidade confirmados. Outra fonte ainda falta. Se essa resposta não pode superar a atual, seu valor está em resgatar uma falha futura. O tempo da reserva e o tempo do primeiro quadro podem ser independentes.

A ideia perde força se quase todas as respostas tardias forem prioritárias, se as buscas já terminarem antes do OK ou se a verificação custosa dominar. Um caso particularmente importante é a pessoa que apertou OK antes mesmo de terminar a animação da ficha. Para ela, a previsão por tempo de foco quase não tem espaço. A decisão com evidência parcial ainda pode ajudar.

### B. Preparar a cena, não apenas o arquivo

Ao retomar, saber que há bytes em memória é insuficiente. O estado útil inclui posição solicitada, posição decodificável, áudio selecionado, legenda compatível e momento em que imagem e som podem ser apresentados juntos. Um arquivo pode abrir imediatamente e ainda levar segundos para buscar o ponto correto. No [Android local](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L942), o próximo episódio já usa filas de amostras sem ativar outro decoder. Esse caminho é diferente do player silencioso da ficha.

Exemplo hipotético — a pessoa parou em 42:15, a origem mudou e a nova edição tem uma abertura extra de 90 segundos. Copiar 42:15 ou a porcentagem pode errar a cena. Um mapa confiável de capítulos com âncoras correspondentes poderia transformar a posição. Sem correspondência, preservar o progresso anterior e permitir voltar à versão original vale mais que fingir continuidade.

### C. A qualidade de uma fonte inclui a primeira fala

“Português” pode ser dublagem, comentário, audiodescrição ou outra variante. Um idioma coincidente é evidência parcial. O [seletor Android](https://developer.android.com/reference/kotlin/androidx/media3/common/TrackSelectionParameters) distingue idioma e função da faixa. O Nuvio já possui preferência por perfil. Um salto seria escolher com base na probabilidade de acertar **idioma, função, edição e legenda** em conjunto, sem confundir uma troca voluntária com falha.

Quando o diálogo começa aos 40 segundos, não é possível comprovar em 2 segundos que a primeira fala foi a desejada. Medir separadamente faixa declarada no início, presença de áudio em reprodução e correção manual posterior. Não enviar amostras de voz ou mídia à IA para medir isso.

### D. A reprodução já começa na tela inicial da televisão

[TvHome.kt](../../android/app/src/main/java/space/nuvio/nativelegacy/TvHome.kt#L150) publica ações de continuar e próximo episódio com contexto de perfil. [NuvioActivity.kt](../../android/app/src/main/java/space/nuvio/nativelegacy/NuvioActivity.kt#L326) recebe a intenção. No ecossistema Apple, [Top Shelf playAction](https://developer.apple.com/documentation/tvservices/tvtopshelfitem/playaction) é uma referência semelhante.

A oportunidade é separar três jornadas que chegam ao mesmo botão — processo encerrado, app suspenso e sessão ainda viva. Quem já indicou episódio e perfil na tela da TV tem intenção mais clara que alguém passeando pelo catálogo. Não se deve contar o tempo só depois da Home carregar. Medir externamente desde o controle e, dentro do app, desde a chegada da intenção. Um perfil bloqueado ainda exige validação.

### E. Usar IA onde a decisão é ambígua

| Dúvida | Evidência preferida | Onde a IA pode contribuir |
|---|---|---|
| O link pode consumir cota? | Contrato explícito da integração | Nenhuma inferência substitui o contrato |
| Esta é a mesma edição? | Identidade confiável, duração e capítulos correspondentes | Interpretar nomes ambíguos, com opção de não classificar |
| Qual faixa atende ao perfil? | Escolha explícita, função e idioma reais | Interpretar descrições inconsistentes |
| Quanto preparar? | Intenção, memória, rede e taxa observadas | Estimar chance de uso e custo de desperdiçar bytes |
| Quando abandonar uma tentativa? | Erro confirmado, progresso real, disponibilidade de substituta equivalente | Estimar chances de recuperação sem penalizar toda uma origem por uma falha local |

O [Jev atual](../../src/livecat.h) organiza canais sem categoria. O [ordenador de fontes](../../src/fonteia.h) recebe apenas metadados permitidos, fora do caminho bloqueante. Para entender sua contribuição, separar solicitações elegíveis, resultados recebidos a tempo, mudanças reais de decisão e resultado observado. A resposta de uma IA pode ser correta e ainda chegar depois que a única decisão relevante já ocorreu.

## 6. Critérios para interpretar evidência futura

**Uma métrica sozinha pode premiar o erro.** O tempo até a imagem precisa estar acompanhado de taxa sem imagem, posição correta, áudio, intervenção, interrupções e custo. Para não excluir silenciosamente sessões ruins, registrar quantas intenções totais chegam a cada etapa. Um filme iniciado após três tentativas conta como uma intenção e três tentativas.

| Sinal observado | Explicações concorrentes | Evidência que distingue |
|---|---|---|
| Quadro rápido no log, tela preta no sofá | Mudança de modo, overlay, callback prematuro | Filmagem sincronizada, modo de saída e estado da superfície |
| Preparo alto, pouca melhora | Preparo descartado, teto de bytes, posição diferente | Motivo de não adoção, ms úteis e primeiro pedido repetido |
| Mais demora com troca automática | Coleta completa, ordem de provedores ou mais tentativas | Tempo até a primeira elegível, fim da busca e tentativa inicial |
| Áudio correto apenas depois de segundos | Faixa padrão inicial, nova seleção após seek, decoder indisponível | Faixa desejada, selecionada e efetiva, antes e depois do seek |
| Download rápido, player parado | Espera de índice, DRM, faixa, superfície ou decoder | Linha do tempo por dependência, não soma de tarefas simultâneas |
| Menos falhas registradas e mais saídas | Pessoas abandonam antes do timeout | Distribuição de abandono desde o OK, junto com sessões sem imagem |

A pergunta decisiva continua aberta. **Qual parcela das intenções já tinha uma resposta suficiente enquanto o aplicativo esperava algo que não mudaria a reprodução?** O código confirma situações em que isso pode acontecer. Só dados da versão atual, separados por modo e aparelho, revelam o tamanho da oportunidade.

---

## Apêndice · rastreabilidade e limites

**Context7.** Consultei `/androidx/media` para a versão embarcada, `/dash-industry-forum/dash.js` para o uso de CMSD e `/firecrawl/firecrawl-docs` para a [consulta pública](https://docs.firecrawl.dev/authentication). A diferença de versão Android foi conferida nas fontes oficiais. O exemplo de CMSD também foi verificado na página do projeto.

**Firecrawl.** A API pública devolveu conteúdo em Markdown de 21 páginas únicas. São elas — Media3 1.8.0, 1.9, 1.10 e 1.11, [conceitos do PreloadManager](https://developer.android.com/media/media3/exoplayer/preloading-media/preloadmanager/concepts), memória na Android TV, taxa de quadros, AVPlay, Roku Video, FAQ da LG, Stremio #89, Infuse 8.5, Bitmovin, Netflix AV1 e VMAF v1, DeLoad, AZEEM, Cloudflare MoQ, CMSD e baixa latência do dash.js e Apple AVMetrics. São as páginas citadas nas seções correspondentes. A API recebeu apenas URLs públicas. A busca web complementou a leitura com notas de versão, artigos e código oficial. Documentação de fornecedor demonstra disponibilidade descrita, não desempenho garantido em hardware local.

**Ensaios executados sem alterar fontes ou testes.**

| Resultado | Ensaios | Limite |
|---|---|---|
| Passaram pelos scripts originais | [fontes_parcial](../../tests/fontes_parcial.sh), [fontefalha](../../tests/fontefalha.sh), [fonteantecipa](../../tests/fonteantecipa.sh), [fontevolta](../../tests/fontevolta.sh), [retomamorna](../../tests/retomamorna.sh), [aquecer](../../tests/aquecer.sh) | Lógica, contratos e rede controlada. Não representam um dispositivo físico. |
| Executáveis passaram com ajuste local de linkedição para macOS | [inicio_rapido](../../tests/inicio_rapido.c) e [vod_preparo](../../tests/vod_preparo.c) | Usei `-Wl,-dead_strip`. O script original de início falhou com símbolo `aio_resultados` ausente. O segundo foi compilado diretamente para Darwin. |
| Parte lógica passou, script falhou | [fonteauto](../../tests/fonteauto.sh) | A verificação textual procura `fonteauto_primeira`. O caminho serial atual usa [iaSerie](../../src/streams.c#L3884). A divergência não comprova falha de reprodução. |
| Não validaram neste ambiente | [fonteparalela](../../tests/fonteparalela.c#L205), [fontefalha_playback](../../tests/fontefalha_playback.sh), [fontefalha_worker](../../tests/fontefalha_worker.sh) | Respectivamente funções aninhadas não aceitas pelo Clang, símbolos ausentes na linkedição e chamada sem declaração de `tituloAddon`. A integração completa continua sem confirmação. |

O estudo não consumiu contas de mídia, não consultou telemetria de produção e não alterou parâmetros do app. Os resultados de laboratório não são uma comparação cronometrada com serviços comerciais.
