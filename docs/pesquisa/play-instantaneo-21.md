# Play em um toque · plano por fase e plataforma

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

30 de dezembro de 2026 · Nuvio Native Legacy 2.1 · referência dos ensaios de integração `9d62925c3` · base sincronizada `1c6b044bc` · comparação de áudio e legenda `248038363` · seleção e preparo de episódio `f5375ecad` · cartão de erro `22b150cc8` · versão K `4dfdf63fb` · rodada de correções `567e14c56` · código final deste ensaio `8f88ff8ea` · branch local `feat/play-instantaneo-21-integrado`

**Atualização após os testes.** O [relatório dos aparelhos](play-aparelhos-21.md) e o [painel comparativo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/painel.html) separam os binários efetivamente medidos em cada plataforma. As medições da seção 2 descrevem a etapa inicial de 29 de dezembro, com base técnica `f3a8bddb5` e implementação `15f600668` na branch `feat/play-instantaneo-21`. O trabalho posterior entrou na branch integrada local. As [correções posteriores à versão K](play-aparelhos-21.md#correções-posteriores-à-versão-k) protegem o episódio, o início adaptativo e a confirmação da retomada. A [última revisão](play-aparelhos-21.md#conservar-a-cena-e-a-espera-da-reprodução-atual) preserva a busca na reabertura de MKV no TPK, a espera do HLS experimental na LG e a cena após uma pausa no desktop. A versão reunida ainda depende de validação física.

| Prioridade após os testes | Decisão |
|---|---|
| 1 · Evitar a perda de qualidade | A [matriz de episódios](play-aparelhos-21.md#reproduzir-o-episódio-certo-em-um-toque) passou de 132 arquivos errados a zero em 276 casos. Em 24, Próximo dispensou a lista extra. Na [matriz de resolução](play-aparelhos-21.md#quando-o-grupo-da-série-baixa-de-4k-para-1080p), a integração manteve 4K em 32/32 alternativas equivalentes. Quando faltou identidade confiável, manteve o grupo em 1080p. Manter o reparo da leitura do índice MKV, a distinção de URLs longas e a preferência pela mesma edição. A [prova de áudio e legenda](play-aparelhos-21.md#manter-o-som-e-a-legenda-quando-a-lista-muda) passou de 15 a 28 acertos em 34. Verificar as seis divergências e o [1080p que persiste após uma falha](play-aparelhos-21.md#quando-a-recuperação-em-1080p-fica-salva). Preservar a sonda da reserva. [Desviá-la à 4K](play-aparelhos-21.md#dá-para-recuperar-a-4k-sem-atrasar-a-retomada) estendeu a espera se ambas as URLs venceram. Repetir o 4K pela internet antes de distribuir. |
| 2 · Começar quando a preferência já foi atendida | Na [série de 40 cliques no emulador Tizen](play-21-aparelhos/tizen-estabilidade-uk/README.md), a prioridade pronta com recuperação ativa adiantou a imagem nos oito pares, com mediana de 3,825 s de ganho. A meta conjunta passou de 0/8 para 7/8. No padrão, o atraso mediano foi de 169 ms e a meta ficou em 11/12 nas duas versões. A [série anterior](play-21-aparelhos/tizen-estabilidade-rj/README.md) também mostrou resultados diferentes por modo. Com [prioridade tardia](play-21-aparelhos/tizen-integracao/README.md) o ganho desapareceu. A [matriz de prioridade](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/prioridade/README.md) preservou a escolha nas 4.064 liberações antecipadas. Medir a incidência no catálogo e isolar a apresentação após o preparo. Manter a [proteção de 250 ms](play-21-aparelhos/tizen-estabilidade-rj/relogio.md) por enquanto. |
| 3 · Aproveitar a ficha de verdade | No Android, conservar o cabeçalho MKV quando a ficha já começou a lê-lo. Conservar também o [fim de resposta já validado](play-android-imagem-21.md#quando-o-play-chega-no-último-byte-da-inicialização) no MP4 adaptativo. Medir a incidência dessa janela e a segunda apresentação. O [teste de banda compartilhada](play-android-imagem-21.md#quando-a-primeira-amostra-chega-e-o-áudio-ainda-precisa-de-dados) desaconselha baixar a reserva para 1 s. [Priorizar o primeiro bloco](play-android-imagem-21.md#quando-antecipar-o-primeiro-bloco-só-muda-a-hora-da-espera) atrasou o início teórico em 16 de 16 pares a 2 MiB/s. [Blocos de 2 MiB](play-android-imagem-21.md#blocos-de-leitura-em-dois-perfis-de-4k) são promissores só com taxa conhecida e moderada. Em arquivos próprios, testar o índice frontal antes de distribuir. |
| 4 · Evitar a segunda espera | Na C9, em [sete de oito novas esperas](play-aparelhos-21.md#onde-a-imagem-parou-na-c9), o último intervalo informado terminava em 3 s. Conferir a sonda instrumentada, a [idade do intervalo e o avanço do proxy](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/webos-reserva/README.md) e o tempo de saída ao falhar. Comparar com os mesmos arquivos e faixas. Manter o limite que aceitou respostas tardias válidas. |
| 5 · Expandir por família | No TPK, o comando de Play com a [duração medida na fila](play-21-aparelhos/tizen-integracao/gesto-aplicado/README.md) acertou 11 de 12 gestos no emulador. Conferir o gesto longo que já chegou curto no sistema de entrada. Repetir com movimento, áudio audível e legenda em uma TV Samsung. Usar cada plataforma como controle de si mesma. |

**Objetivo do produto.** A pessoa escolhe o que assistir. O app abre a obra e o episódio corretos, respeita o ponto salvo, o áudio, as legendas e os limites do aparelho. Se uma origem falhar, o app tenta uma alternativa compatível dentro dos limites já configurados. A lista manual continua disponível para quem pediu esse controle.

**Prioridade de lançamento.** Primeiro validar a decisão antecipada e o reaproveitamento da ficha. A espera pelo último add-on pode ser maior que toda a economia de buffer. Depois liberar as mudanças do player por família de aparelho. Medir separadamente cada uma evita atribuir ao player o ganho de uma busca mais curta.

Os dois estudos trazem a comparação com concorrentes, fontes externas, consultas ao Context7 e a coleta pelo Firecrawl. Este plano aplica a pesquisa à base mais recente e separa resultados de laboratório de metas de campo.

- [Do clique à cena certa](do-clique-a-cena.md) reúne as referências de mercado, a jornada de uso e as hipóteses iniciais.
- [Quando já sabemos o suficiente para dar Play?](quando-dar-play.md) revê o fluxo de recuperação, as APIs disponíveis e os limites da antecipação.
- [Laboratório](../../tools/play-lab/README.md), [relatório de reprodução](../../tools/play-qoe/README.md) e [compatibilidade Android](../../tools/play-media3/README.md) contêm os comandos e critérios de reprodução dos testes.

## 1. O que muda para a pessoa

| Gesto | Decisão do app | Quando preservar uma escolha |
|---|---|---|
| Assistir | Abrir o player imediatamente, buscar em paralelo e escolher a melhor rota elegível | Um Play genérico com progresso relevante mantém a confirmação já existente. O modo manual continua manual. |
| Continuar | [O cartão segue a preferência desta TV](play-aparelhos-21.md#o-cartão-de-continuar-e-o-botão-retomar). Uma escolha explícita de Retomar dispensa nova pergunta. Revalidar obra, tipo, perfil, ciclo e T/E. | Cancelar o pedido antigo se o destino mudar. A permissão de reutilizar o link é independente. |
| Do início | Manter o início mesmo se a fonte precisar ser reaberta | Nunca aplicar o progresso antigo por cima do novo pedido. |
| Próximo | Preparar quando houver margem. Validar o próximo episódio e adotar o trabalho útil | Troca de perfil revoga o pedido. Troca de rede invalida o preparo e conserva o gesto autorizado. |
| Trocar canal | Consultar no máximo os vizinhos relevantes do guia, na origem certa | Revalidar PIN e sessão. Uma URL de outra origem com o mesmo ID de canal não serve. |
| Fonte lenta | Só antecipar a troca quando a alternativa conhecida preserva a apresentação | Em falha real, respeitar a política de recuperação. Se faltarem dados técnicos, a equivalência continua incerta. |

**Limite da promessa.** Um toque vale para reprodução automática com acesso autorizado e fonte elegível. Mantêm-se PIN, controle parental, trava de série, regras da sala, limites de serviço e escolhas manuais. Não há um novo menu de configuração. A IA não fica no caminho obrigatório do Play.

## 2. O que foi medido

### Tempo de decisão com quatro add-ons

O [ensaio de integração](../../tests/fontes_parcial.c) usa os módulos reais de busca, ordenação, recuperação e decisão. Um servidor local oferece 1080p aos 400 ms, 2160p aos 1.500 ms, 720p aos 3.000 ms e uma resposta HTTP 500. Em cada execução, a decisão parcial e a decisão após a coleta apontaram para a mesma fonte 2160p, serviço e URL. Dar prioridade explícita à resposta tardia fez o app esperar por ela.

| Ambiente | Pares | Decisão parcial, p50 | Coleta encerrada, p50 | Economia pareada, p50 |
|---|---:|---:|---:|---:|
| Mac | 3 | 1.517 ms | 3.013 ms | 1.495 ms |
| Linux ARM64 na VM IBM | 5 | 1.516 ms | 3.025 ms | 1.511 ms |

A última coluna calcula a diferença em cada rodada antes da mediana. As amostras Linux de economia foram 1.511, 1.503, 1.511, 1.507 e 1.515 ms. Os atrasos são impostos no servidor local. São exemplos de uma oportunidade específica, sem inferência sobre a frequência dessa situação entre usuários.

### Busca até o primeiro quadro 4K decodificado

A decisão antecipada entregou o quadro antes da coleta completa em **39 de 40 pares**. Todos os **80 quadros** coincidiram byte a byte com a referência de 12.441.600 bytes em YUV420p. Os dois caminhos abriram a mesma URL HTTP local de um MP4 H.264 silencioso, 3840 × 2160 a 24 fps, com índice inicial. Em cada par, a economia é o tempo completo menos o antecipado.

| Bateria | Pares | Antecipado, mediana | Completo, mediana | Economia pareada, mediana | Antecipado mais rápido |
|---|---:|---:|---:|---:|---:|
| Mac-1 | 3 | 1.594 ms | 3.089 ms | 1.494 ms | 3/3 |
| IBM-1 · Linux ARM64 | 5 | 1.643 ms | 3.171 ms | 1.535 ms | 5/5 |
| IBM-2 · integração inicial | 5 | 1.697 ms | 3.193 ms | 1.482 ms | 5/5 |
| IBM-3 · integração | 7 | 1.787 ms | 3.161 ms | 1.369 ms | 6/7 |
| IBM-4 · tempo por etapa | 15 | 1.648 ms | 3.163 ms | 1.514 ms | 15/15 |
| IBM-5 · verificação final | 5 | 1.686 ms | 3.176 ms | 1.497 ms | 5/5 |

[Tempos individuais em CSV](play-21-medicoes.csv). Os campos vazios correspondem a etapas sem medição individual disponível. Nas 37 rodadas da VM, a mediana foi 1.654 ms com antecipação e 3.170 ms com a coleta completa. A mediana das diferenças foi 1.514 ms. A amostra IBM-2 inclui o ensaio de vídeo bem-sucedido da bateria que encontrou duas falhas de compilação em outros testes, `proxprefetch` e `fonte_ordem_addon`. Esses testes foram corrigidos e passaram nas baterias seguintes.

**Quando antecipar perdeu.** No quarto par de IBM-3, a decisão levou 1.522 contra 3.033 ms. O restante consumiu 2.706 contra 1.096 ms. A vantagem de 1.511 ms na escolha foi superada por 1.610 ms adicionais após a decisão. O saldo foi **99 ms mais lento**. Dentro desse intervalo, o trecho do FFmpeg levou 2.699 contra 1.093 ms. Não foi possível isolar a causa dessa rodada. Em IBM-4, a mediana até os primeiros 4 KiB de pixels foi de 116 contra 117 ms. A transferência do restante do quadro levou 10 contra 13 ms na mediana.

**Limites da medição.** Os tempos começam na busca, incluem a verificação da rota, o processo FFmpeg, HTTP, a decodificação e a transferência do quadro. A referência e a geração do arquivo ficam fora. A ordem acompanha a chegada das respostas, com o antecipado antes do completo. Em rodadas demoradas os processos podem disputar recursos. O atraso fixo de 3 s do último add-on faz a coleta completa exceder 2 s por construção. As rodadas medem esta oportunidade e não sua frequência entre clientes. **O ensaio termina antes da exibição física.** Não mede troca de modo da TV, sincronia de áudio ou desempenho do decoder do aparelho.

### Início e retomada no renderizador real do Mac

O [ensaio com libmpv](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/README.md#renderização-com-o-player-do-macos) compara o mesmo vídeo H.264 720p com o índice no fim e no início do MP4. O relógio começa na chamada do backend já inicializado. Uma janela OpenGL oculta permite verificar a cor da imagem que ele considera o primeiro quadro. **As 36 aberturas completas mostraram a cena esperada**, inclusive nas retomadas aos 12 s. O teste também exigiu resolução e posição corretas. Em uma tentativa inicial do desenvolvimento, o teste exigiu a dimensão no mesmo ciclo do primeiro quadro. O backend pode publicar esses dois dados em ciclos diferentes. O ensaio corrigido confere a cor imediatamente e a dimensão antes de aceitar a reprodução.

Com 100 ms de atraso por resposta, mover o índice reduziu de três para um os pedidos HTTP do início e de três para dois os da retomada. O tempo mediano até o pixel caiu de 589 para 392 ms e de 627,5 para 483,5 ms, respectivamente. Com 20 ms houve ganho no início e **piora de 71 ms na mediana da retomada**. Aplicar a técnica apenas a arquivos progressivos sob controle da equipe, depois de medir. [Dados por abertura](play-21-mpv.csv).

### Outros resultados e limites

| Ensaio | Resultado observado | Leitura correta |
|---|---|---|
| CPU da fila | 360 ordens idênticas à base. Com 256 fontes, 2,1020 ms e 0,1154 ms. Com 1.024, 118,0360 ms e 2,1340 ms | Mediana de cinco rodadas no Mac. Só construção da fila. |
| Disponibilidade em lote | 80 hashes em uma consulta na simulação do TorBox | A resposta truncada permanece desconhecida. Não extrapolar para todos os serviços. |
| Android progressivo | Primeiros 16 bytes entregues antes do restante do bloco de 1 MiB no teste HTTP | Prova de leitura incremental. O decoder pode precisar de índice, chave ou mais amostras. |
| MP4 com Range | No ensaio separado, índice inicial reduziu a mediana local de 101,49 para 77,79 ms no início e de 134,92 para 117,34 ms na retomada aos 12 s | Ganho possível em arquivos que a equipe pode empacotar. Inclui o processo FFmpeg. |
| Contratos de player | Reabertura e pergunta de retomada exercitadas em Android e webOS simulados. Relatório separa imagem confirmada e avanço estimado | O relógio de mídia pode avançar enquanto a tela continua preta. Falta validar o painel e o áudio em aparelho. |

## 3. Plano de execução e dependências

As fases 0 a 7 têm implementação na branch para ensaio. A fase 8 contém experiências isoladas. A ordem abaixo é também a ordem de promoção recomendada. Os trabalhos por plataforma podem avançar em paralelo depois da medição e das proteções do fluxo comum.

| Fase | Escopo e arquivos principais | Critério para avançar |
|---|---|---|
| 0 · Medir | [playinicio.h](../../src/playinicio.h), [player.c](../../src/player.c), [qoe.py](../../tools/play-qoe/qoe.py). Correlacionar intenção, preparo, decisão, tentativa, carga, quadro, pergunta, falha, interrupção e encerramento | Sem eventos órfãos no ensaio controlado. Conferir uma amostra por plataforma contra filmagem e relógio de áudio. |
| 1 · Escolher antes da última resposta | [app.c](../../src/app.c), [streams.c](../../src/streams.c), [fontefalha.c](../../src/fontefalha.c), [fonteauto.c](../../src/fonteauto.c). Decisão parcial mesmo com recuperação, uma primeira tentativa e reserva completa em seguida | A mesma rota elegível vence na comparação com a coleta encerrada em cenários determinísticos. Zero perda de preferência explícita ou tentativa duplicada. |
| 2 · Aproveitar a ficha | [detail.c](../../src/detail.c), [app.c](../../src/app.c), [retomamorna.c](../../src/retomamorna.c). Reutilizar a classificação local quando válida e priorizar o pedido sobre o trailer automático | Mais preparos aproveitados, sem criar sessões externas na prévia parcial, sem perder trailer manual e sem atrasar a navegação. |
| 3 · Desempatar equivalentes | [playhistorico.c](../../src/playhistorico.c), [streams.c](../../src/streams.c), [fonteia.c](../../src/fonteia.c). Separar regras obrigatórias de estimativas de sucesso | Menos segundas tentativas e menor p95. Preservar ordem, formato, idioma, corte, episódio e escolha manual. |
| 4 · Entregar mídia cedo | [NvPlayer.kt](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt), [ParaleloDataSource.kt](../../android/app/src/main/java/space/nuvio/nativelegacy/ParaleloDataSource.kt) e backends nativos da matriz abaixo | Avanço no indicador de imagem estável. Sem piora de rebuffer, consumo indevido de dados, memória ou imagem inicial. |
| 5 · Recuperar sem degradar | [playcontinuidade.h](../../src/playcontinuidade.h), [fontevolta.c](../../src/fontevolta.c), [farolacao_fonte.c](../../src/farolacao_fonte.c) e [faixas.c](../../src/faixas.c). Conferir apresentação e áudio na troca e renovação | Provar preservação com HDR, Dolby Vision, versões diferentes, faixa preferida e links expirados. Uma sugestão do Sense não autoriza desligar HDR silenciosamente. |
| 6 · Retomar e emendar episódios | [proximopreparo.c](../../src/proximopreparo.c), [posplay.c](../../src/posplay.c), [detail.c](../../src/detail.c), [player.c](../../src/player.c). Revalidar alvo após publicação do catálogo e manter intenção na troca manual | Zero episódio, perfil ou posição indevidos. Medir intervalo do último quadro do anterior ao primeiro do próximo. |
| 7 · Trocar canais | [guia.c](../../src/guia.c), [guiav5ui.c](../../src/guiav5ui.c), [fontecache.c](../../src/fontecache.c) e [addons.c](../../src/addons.c). Limitar consultas, isolar origens e revalidar permissões | Menor p95 de troca. Nenhuma mídia aberta pelo foco, consulta a canal bloqueado ou reaproveitamento de cabeçalhos errados. |
| 8 · Ensaiar distribuição e novos SDKs | [play-lab](../../tools/play-lab/README.md) e [play-media3](../../tools/play-media3/README.md). Testar índice inicial, Range, [preparo de manifestos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/segmentos/README.md), transporte e compatibilidade de versão | Só promover uma técnica com benefício independente na matriz real e forma de recuo. |

### Como a escolha antecipada se protege

1. A ficha pode calcular uma rota local com os dados recebidos. A prévia parcial evita resolver URLs ou carregar vídeo novo. Os recursos de preparo já habilitados continuam sob suas permissões.
2. O Play confere a geração da lista, respostas pendentes, perfil, regras, configuração e elegibilidade. Uma mudança obriga nova avaliação. Sem uma decisão segura, a coleta continua.
3. A avaliação da prévia na interface fica limitada a 256 candidatos. Listas maiores seguem no worker. Respostas de uma mesma origem em levas distintas exigem o fechamento dessa origem. A ordem estrita precisa ter eliminado todas as prioridades anteriores.
4. Fontes de grupos secundários não antecipam a decisão. O modo de aguardar todos, fontes lembradas, regras de servidor e seleção manual preservam o fluxo específico. Na ordem por desempate, a prévia com recuperação permanece conservadora.
5. A primeira rota pode entrar enquanto a reserva termina de chegar. Uma falha não autoriza gastar o limite novamente ou escolher outra fonte de uma lista ainda incompleta.
6. A troca após a abertura tem uma [prévia própria de até 64 fontes](play-aparelhos-21.md#manter-a-fonte-que-ainda-pode-abrir). A partir de 15 s sem sinal, o app pode conferir uma reserva compatível enquanto a origem continua abrindo. O retorno de dados na origem cancela as próximas sondas. Não há dois players. A recuperação do próprio arquivo e as contas limitadas a uma conexão seguem caminhos separados.
7. Sem confirmação de faixa dinâmica entre arquivos distintos, continua valendo o prazo normal. Duas fontes 2160p podem corresponder a HDR e SDR. Mesmo após falha, uma origem que declara HDR ou Dolby Vision exige confirmação de faixa compatível em outro arquivo. As [128 combinações de teste](play-21-aparelhos/vod-matriz.md) mostram quantas trocas a regra preserva e quantas impede.

### O papel de IA, Jev e memória local

Jev continua organizando o catálogo de canais. O ordenador existente por IA só pode influenciar a fila curta dentro das condições de equivalência. Uma resposta tardia não interrompe a reprodução em curso. Se o serviço não responder, a ordenação local segue disponível.

O histórico experimental no Android NDK conserva até 48 observações na memória, até sete por rota e por no máximo seis horas. A rede e a sessão de perfil delimitam o histórico. Exige ao menos três observações por rota e nenhuma falha da candidata promovida. Pede uma vantagem de pelo menos 500 ms e 25% na mediana, ou duas falhas da alternativa original. O histórico não cria sondas, arquivo persistente ou chamadas de IA.

O fluxo de IA preexistente, quando autorizado, pode enviar campos como nome de release higienizado, provedor, formato, idioma e dados de rede. A série `[play-qoe]` é local e dispensa títulos, contas, IDs de mídia e URLs. Outros logs do aplicativo têm regras próprias. Compartilhar apenas a série filtrada ou o resumo agregado.

## 4. Plataformas e ordem dos pilotos

A primeira rodada de aparelhos deve cobrir uma TV Android de pouca memória, uma recente e um celular. LG e Samsung seguem com amostras de gerações diferentes. Essa é uma proposta de sequência baseada no código e nos riscos. Não há dados de participação por plataforma para estimar alcance.

| Plataforma | Entrega na branch | Teste decisivo antes de ampliar |
|---|---|---|
| Android TV, Google TV e variantes Android para TV | Entrega incremental da primeira leitura HTTP, orçamento de conexões, descarte de Range inconsistente, trailer subordinado ao Play e buffer inicial condicional | TV de entrada e recente. Medir primeiro quadro renderizado, troca de modo HDR, decoder ocupado, pressão de memória e estabilidade em 4K. |
| Android móvel | Mesmo leitor. Bloquear vídeo especulativo em rede limitada, celular, VPN e aparelhos sem margem. Cache e imagem de retomada verificam a identidade de cabeçalhos | Alternar Wi-Fi, celular e duas redes Wi-Fi permitidas durante o preparo. Confirmar que a mídia não atravessa a troca de sessão. Testar saída e retorno ao app. |
| LG webOS | [video.c](../../src/video.c) coordena Play, posição carregada e conclusão do seek. Evita [repetir o salto já confirmado](play-21-aparelhos/lg-retomada-v2.md) e [carregar o prazo do filme anterior](play-21-aparelhos/lg-espera-seek-v2.md). Sinal de imagem estimado | No simulador, caso pronto aos 150 ms evita aguardar 350 ms. Conferir retomada e reconexão em TVs antigas e novas com e sem confirmação do seek. |
| Samsung Tizen **TPK nativo** | [video_tpk.c](../../src/video_tpk.c) e [Video.cs](../../tizen-tpk/Video.cs) validam o início e a duração real antes de converter porcentagem em tempo. Preservam o [destino no MKV](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/tizen-tpk/mkvfix/README.md). Sinal estimado | Testar Tizen 4/5 e 6+ com retomada exata, só percentual e mídia lenta. Verificar primeira imagem física, som e troca SDR/HDR. O WGT foi descontinuado e fica fora da entrega. |
| Hisense VIDAA | [video_html5.c](../../src/video_html5.c) associa callbacks à carga atual. Volta a observar a cena após recusa de salto. Distingue quadro de estimativa pelo relógio | Conferir navegadores com e sem callback de quadro, recarga, seek inicial, reprodução recusada e URL expirada. |
| iPhone e iPad | [video_apple.m](../../src/video_apple.m) confere [a camada do AVPlayer e o ponto de retomada](play-21-aparelhos/apple-retomada.md) na mesma geração. O teste local usa AVFoundation no Mac | Dispositivos iOS e iPadOS, HLS e MP4, perda de rede, retomada pausada e áudio alternativo. O repositório não contém um alvo tvOS pronto. |
| macOS e Windows | [video_mpv.c](../../src/video_mpv.c) associa o quadro à geração de mídia, à renderização e à retomada | O [ensaio com pixels](play-21-aparelhos/mpv-pausa/mpv-idade-linux.md) separa a cena da confirmação de retomada. Validar Windows nativo, decodificação por hardware e por software, tela cheia e mudança de arquivo. |
| Linux ARM64 na VM | Executa os testes do núcleo, políticas, HTTP, concorrência, FFmpeg e contratos simulados | Usar em regressão. A prévia Linux padrão simula o vídeo. O teste de decode com FFmpeg mede um caminho de laboratório separado. |

### Parâmetros atuais do Android

- A primeira leitura entrega os bytes disponíveis sem exigir o bloco inteiro. A leitura seguinte pode começar após 128 KiB. Uma reserva de conexão evita que o preparo tome a vaga do Play. As leituras respeitam o tamanho da janela mesmo quando o servidor responde 200 a um Range.
- Apenas VOD progressivo do início, buffer automático, velocidade normal e rede elegível podem usar partida reduzida. Exigem-se ao menos dez intervalos válidos e p20 de vazão de pelo menos quatro vezes o bitrate na mesma rede e servidor.
- A carga atual também precisa obter 1,5 s de mídia em até 1 s depois da resposta HTTP. Incidentes nos últimos dois minutos, cache reaproveitado ou mudança de rede desarmam o atalho. A partida normal usa 2,5 s e a recuperação conserva 5 s. Esses valores são **duração de mídia em buffer**, sem equivalência direta em tempo economizado.
- O próximo episódio só pode competir por rede se a reprodução atual tiver margem. A reserva de 5 s é ajustada pela velocidade. O app descarta trabalho obsoleto se o perfil, a rede ou a obra mudar. Os limites estão em [NvPlayer](../funcoes/NvPlayer.md) e [proximopreparo.c](../../src/proximopreparo.c).
- Manter Media3 1.8.0 e Jellyfin FFmpeg 1.8.0+1 nesta avaliação. A compilação de 91 fontes Kotlin e da adaptação HLS passou no SDK 35. O ensaio separado com Media3 1.11.2 encontrou incompatibilidades. A migração exige atualizar HLS, APIs Kotlin e decoder em conjunto.

**Limite físico do piloto.** Uma rota estável de 36 Mb/s exige pelo menos 51 MB antes do clique para iniciar um fluxo uniforme de 52 Mb/s em 2 s e sustentar os 30 s seguintes. O [ensaio com 24 cenários](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/reserva-4k/README.md) também mede demanda por pacote de vídeo sintético, com entrega simulada. Priorizar uma rota de capacidade sustentada entre cópias equivalentes. Descartar ganhos que apenas deslocam a espera para o meio da cena. Não usar esses números como limiar fixo de produção.

### Particularidades de TV ao vivo

O foco precisa ficar estável por 350 ms. A fila considera até dois vizinhos, separa consultas por 150 ms e expira em 5 s. Cada consulta de vizinho tem limite de 3 s. O cache de canais contém até quatro entradas com até 16 fontes cada e validade de 30 s. Fila, consulta e cache têm prazos diferentes. A preparação consulta a lista de fontes, sem reservar outro decoder ou abrir a mídia do canal vizinho.

## 5. Como decidir se vale publicar

**Métrica principal proposta.** Fração de pedidos com primeiro quadro válido em até 2 s e 30 s de avanço estável sem nova carga. Separar os sinais confirmados dos estimados. Registrar à parte os títulos curtos e as saídas antes de completar a janela. Não atribuir estabilidade a um vídeo curto de aviso. O player exige duração real de ao menos 120 s para declarar o evento de estabilidade.

**Diagnóstico.** Relatar p50, p90 e p95 de pedido até decisão, pedido até carga, carga até imagem e pedido até imagem. Exibir junto falhas antes do quadro, trocas, perguntas, desistências e registros incompletos. O tempo da decisão cobre só ramos com evento explícito. O clique da interface pode preceder o recebimento pelo roteador.

**O que falta medir no aparelho.** Conferir qualidade de saída no início e aos 30 s, idioma da primeira fala, legenda efetiva, erro de posição, tempo de tela preta, quadros perdidos, memória e bytes de preparo descartados. O relatório local separa os tempos confirmados dos estimados em `por_sinal`. Uma falha antes do quadro permanece no denominador geral. O relatório sozinho não contém todas as medições de saída. Usar clipes conhecidos e filmagem externa sincronizada com o comando. Uma tela de carregamento ou imagem congelada não equivale a vídeo novo.

| Etapa | Como executar | Condição de avanço |
|---|---|---|
| Bancada | Repetir as suítes com dados isolados, origens lentas, HTTP 500, 200 sem Range, 206 inválido, falha na primeira fonte e mudança de rede | Nenhuma violação de autorização, identidade, qualidade conhecida ou posição. Qualquer diferença de rota deve ser explicada pela regra de preferência. |
| Aparelhos | Proposta de 30 pares por célula prioritária. Alternar a ordem entre base e variante. Separar a primeira abertura, ficha aberta por 2 s, retomada, troca de fonte e Próximo. Usar clipes de duração maior que 120 s | Confirmar o sinal do backend em vídeo externo, comparar distribuições e validar a sincronização de áudio. Essa amostra é de triagem. |
| Piloto controlado | Selecionar uma variante por instalação e manter o grupo fixo. Proposta de progressão de 1%, 5%, 25% e 100% por família. Amostrar também aparelhos lentos e redes instáveis | Calcular a amostra a partir da linha de base real e do efeito mínimo. Medir uma alteração por vez. Não ampliar com evidência inconclusiva. |
| Operação | Conferir o relatório por versão, família, entrada e preparo. Comparar a mesma combinação de rede, origem, codec e tipo de sessão | Acompanhar falhas, rebuffer inicial, custo e abandono em paralelo com o tempo de abertura. |

**Metas provisórias do estudo.** Buscar ganho de 5 pontos percentuais na métrica principal. Para um teste cujo objetivo pré-definido seja reduzir a cauda, buscar queda de 20% no p95. Para avançar, o limite superior do intervalo de confiança do aumento de rebuffer inicial deve ficar abaixo de 0,2 ponto percentual, e o de falha antes da imagem abaixo de 0,1 ponto. Calibrar os limites com a linha de base antes do piloto. Os ensaios locais não provam essas metas.

**Dimensionamento.** A [calculadora do piloto por instalação](../../tools/play-qoe/PILOTO.md) testa os três limites com contagens agregadas e incerteza simultânea. Mesmo sem uma falha em nenhum dos grupos, 30 instalações independentes seriam insuficientes para comprovar a margem de 0,1 ponto. Com uma única avaliação planejada, esse caso particular exigiria 4.786 instalações na variante. Definir o tamanho final com as taxas observadas. Cliques repetidos na mesma TV não entram nessa conta.

### Como separar os ganhos e voltar atrás

Defina `NV_PLAY_PARCIAL_RECUPERACAO` nas opções do compilador C. O [teste de decisão](../../tests/fonte_decisao_parcial.sh) compila as três variantes com preferências isoladas. Elas conservam o mesmo relatório de reprodução, o modo manual e a política de quem não usa recuperação.

| Valor | Com recuperação automática | Comparação sugerida |
|---|---|---|
| `0` | Aguardar o encerramento da coleta | Controle com a mesma instrumentação |
| `1` | Avaliar o resultado parcial ao dar Play | Contra 0, com Play logo após abrir a ficha |
| `2` (padrão da branch) | Permitir também a classificação local na ficha, sob as permissões de preparo | Contra 1, variando a permanência na ficha entre 0, 1 e 2 s |

A medição HTTP reproduz os dois tempos de escolha no mesmo processo. Para o piloto, use builds separados. Compare 0 com 1 e 1 com 2. Mantenha o mesmo player e a mesma política de histórico nas três builds. Um ganho de 0 para 2 não revela quanto veio da ficha.

**Recuo.** Em erro de perfil, PIN, episódio, áudio escolhido ou progresso, interromper a variante afetada imediatamente. Manter uma compilação de referência e os mesmos dados de teste. O valor 0 retira a antecipação com recuperação. O valor 1 retira somente sua prévia na ficha. O histórico Android pode ser retirado da compilação com `NV_PLAYHISTORICO_DESLIGADO`. Para as demais frentes, usar uma compilação de controle sem a alteração ou voltar à versão validada. A branch não instala um sistema de distribuição remota de experimentos.

## 6. Próximos investimentos, por dependência

1. **Aparelhos e instrumentação de áudio.** Priorizar o tempo até a primeira cena com fala compreensível e legenda correta. Incluir transições de HDR e taxa de atualização. Corrigir primeiro o estágio que dominar o p95 de cada família. Na [retomada com HD vencida](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/reserva100/README.md), manter a validação da reserva e medir qual fonte chega à imagem correta. Uma janela de 100 ms salvou 4K em 16/16 controles específicos, mas custou 68,8 ms na HD válida de outro cenário. Não ativar a espera geral.
2. **Custo de preparação.** Comparar adoção do preparo com bytes descartados por sessão. Testar limites adaptativos por aparelho e probabilidade de Play apenas nas origens em que antecipar é seguro. Evitar consultas de resolução que iniciem downloads ou cobrem uma operação só por passar o foco. No Android, avaliar a [entrega em partes](play-android-imagem-21.md#blocos-de-4-mib-entregues-em-partes) na abertura sem preparo. Nos 32 pares de bancada, formar uma reserva de 2,5 s foi mais rápido. A primeira amostra quase não mudou.
3. **Distribuição sob controle da equipe.** Manter MP4 com índice inicial e suporte a Range. Na [prova com 432 aberturas 4K](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/tools/play-lab/segmentos/README.md), antecipar 6.692 B de índices do HLS com segmentos de 2 s reduziu a mediana após o clique de 3,063 para 1,564 s com 300 ms por resposta. A soma com o preparo foi de 2,472 s. Encurtar os segmentos ajudou na retomada longe da fronteira. Em DASH, as oito saídas usuais tiveram lacunas de áudio no FFmpeg testado. Confirmar os índices no extrator real e comparar as primeiras falas. Não impor transcodificação ou redução de resolução às fontes externas.
4. **Rede e CDN.** Comparar HTTP/2 e HTTP/3 com perda e latência reais, suporte ao retorno e limite de conexões. Na [comparação isolada](play-transporte-21.md), as 2.160 respostas dos três protocolos preservaram a faixa exata. O reuso antecipou o primeiro byte nos 720 pares principais. O HTTP/3 não antecipou a entrega completa de 1 MiB frente ao HTTP/2 nessa VM. Medir adoção e reuso no player antes de trocar a pilha de rede. Avaliar dados CMSD apenas como sinal auxiliar após validar sua origem. Os seis cenários em bancada mostraram que a média simples pode ser otimista demais.
5. **Novos backends.** Tratar a migração do Media3 como trabalho separado com regressão HLS, DASH, Jellyfin, DTS e retomada. Avaliar tvOS apenas com alvo próprio e aparelho. Seguir com TPK para Samsung.

## 7. Validação e reprodução dos testes

### Cobertura da primeira implementação

| Ambiente | Resultado | Limite |
|---|---|---|
| Mac · roteiro do Play | 30/30 com `--android`. O relatório passou em 12 testes, incluindo entrada corrompida, falha antes da imagem e separação por tipo de sinal | O contrato JNI usa os cabeçalhos do JDK local. |
| Mac · validação geral portátil | 33 passaram, nenhuma falha, um aviso de pouco espaço. Traduções e cores sem novas ocorrências nos arquivos alterados | Base de comparação `f3a8bddb5`. |
| VM IBM · ARM64 | 34/34 com `--android --quadro` na rodada final. Onze suítes com ASan/UBSan e cinco verificações adicionais após ajustes, com sobreposição. A prévia Linux compilou e vinculou 630 unidades C com GCC 15.2 | A prévia Linux usa vídeo simulado. Não foi executada como player de produção. |
| Android | 48 testes JVM da leitura e orçamento passaram em quatro execuções, além das verificações de cache e imagem de retomada. Compilação Kotlin e HLS no SDK 35 com as dependências fixadas | Sem APK completo ou execução em dispositivo. |
| Apple e desktop | AVPlayer real no Mac com posição de 3,25 s, pausa, duas recargas e retorno. libmpv com textura, busca, áudio e legendas, além das 36 aberturas HTTP acima | Camadas ou janelas fora da tela. Sem iOS e Windows nativos. |
| TV | Testes de contrato de webOS, TPK e VIDAA, com eventos simulados. No VIDAA, 40 cenários Node. No TPK, quatro perfis do host | Conferir em firmware real. A estimativa do relógio em LG e Samsung continua separada no relatório. |

### Comandos

Execute na raiz de uma cópia isolada. Os testes da VM usam a mesma árvore de fontes e ferramentas, sem dados de conta ou histórico Git. O benchmark de fila usa a revisão Git original no Mac.

```sh
bash tools/play-qoe/validar.sh --android
REPETICOES=5 NJOBS=2 bash tools/play-qoe/validar.sh --android --quadro
sh tools/play-lab/fila.sh f3a8bddb5
python3 -B tools/play-lab/render_mpv.py --runs 6 --delay-ms 100  # só no Mac
python3 -B tools/play-media3/check.py --pins-only
python3 -B tools/play-qoe/qoe.py controle.log --variante piloto.log --json
```

Para reproduzir a avaliação dos players específicos, consultar os testes [Apple](../../tests/video_apple_contract.sh), [MPV](../../tests/video_desktop_mpv.sh), [VIDAA](../../tests/vidaa-abertura.sh), [LG](../../tests/webos_fundo.sh), [TPK](../../tests/tpk-fundo.sh) e [Android](../../tests/video_android_partida.sh). As ferramentas de validação local não publicam builds nem enviam logs.
