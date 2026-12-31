# Do clique à cena certa
## Pesquisa de reprodução automática para Nuvio Native Legacy

29 de dezembro de 2026 · Código local com base em `a9c060a96` · Estudo técnico e de produto

**Próxima etapa.** O [plano por fase e plataforma](play-instantaneo-21.md) aplica este estudo à base `f3a8bddb5` e registra os testes de integração. As referências ao WGT abaixo são históricas. A entrega Samsung segue no TPK nativo.

**Revisão posterior.** O [aprofundamento com ensaios e fontes versionadas](quando-dar-play.md) mostra que o Play parcial depende do modo de recuperação. As prioridades e metas abaixo são hipóteses do estudo inicial.

**Decisão recomendada.** Começar pela diferença entre o que o app já sabe antes do OK e o que o player realmente aproveita depois. Há um caso concreto para investigar. Na busca comum de VOD, com a troca entre provedores e add-ons desativada, o Play pode decidir com fontes já disponíveis. Na ficha, o preparo automático retorna enquanto a busca continua. Um provedor lento pode consumir justamente o intervalo em que a pessoa lê a sinopse. Meça essa janela antes de trocar de player.

**A promessa para o sofá.** Um toque abre o episódio certo, na posição certa, com o áudio e as legendas do perfil. Se a fonte falhar, o aplicativo preserva essas escolhas. A pessoa só precisa decidir quando as alternativas mudam algo que importa para ela.

**O que sabemos sobre o tempo.** [inicio.h](../../src/inicio.h#L3) registra 367 inícios em 07/10, com medianas de 5–10 s e p90 de 15–27 s. [streams.c](../../src/streams.c#L4051) menciona medianas de 3,8–7,4 s entre decisão e imagem. Não há garantia de amostras idênticas. Não subtrair medianas nem atribuir todo o intervalo ao debrid. São registros históricos anteriores a mudanças no preparo. Não houve consulta à produção, reprodução em TV ou cronometragem dos concorrentes neste estudo.

### Onde investir primeiro

| Ordem | Experimento | Quem percebe | Custo relativo | Resultado que decide |
|---|---|---|---|---|
| 1 | Medir a jornada inteira e os preparos desperdiçados | Todos | Baixo a médio | Descobrir em que etapa estão os piores 10% |
| 2 | Simular a escolha durante a busca parcial, sem rede extra | Quem abre a ficha e dá Play rápido | Baixo | Quantas escolhas continuam válidas até o clique e quantos ms caberiam antes dele |
| 3 | Reaproveitar uma preparação permitida entre ficha e Play | Android primeiro | Médio | Mais inícios estáveis em 2 s, sem efeito adicional no provedor |
| 4 | Testar a convivência de trailer e preparo | Android com trailer automático | Baixo | Ganho líquido desde a entrada na ficha, sem piorar a navegação |
| 5 | Ordenar opções equivalentes pela chance de abrir e continuar | Todas as plataformas | Médio | Menos segundas tentativas e menos espera longa |
| 6 | Ajustar o mínimo de vídeo em buffer para começar | Android com rede medida | Médio | Ganho no primeiro quadro sem piorar os primeiros 30 s |
| 7 | Negociar metadados de reprodução com provedores | Fontes integradas | Alto | Menos sondas e mais fontes corretas na primeira tentativa |

Se a maior parte da espera estiver no decoder, antecipar a decisão terá pouco efeito. Se os abandonos ocorrerem antes de uma fonte elegível, alterar o buffer também terá pouco efeito. Classificar por **tempo evitável × frequência**, incluindo tentativas sem imagem.

## 1. O que o app já faz

| Caminho | Evidência local | Consequência para o produto |
|---|---|---|
| Busca progressiva | [app.c](../../src/app.c#L331), [fonteauto.c](../../src/fonteauto.c#L115) | Já existe decisão parcial, memória, reconhecimento de provedores lentos, modo instantâneo e opção de esperar todos. Preservar escolhas explícitas. |
| Preparo na ficha | [app.c](../../src/app.c#L3356), [addons.c](../../src/addons.c#L994) | `prepararAoAbrir` retorna em `ADD_BUSCANDO`. Ao acrescentar fontes, o índice interno permanece estável. Uma resposta nova pode mudar a opção prioritária. |
| Trailer | [app.c](../../src/app.c#L3244) | O preparo Android de vídeo exige que o vídeo atual esteja inativo. A escolha pode estar pronta enquanto o trailer ocupa a oportunidade de carregar amostras. |
| Custo na origem | [fonteauto.h](../../src/fonteauto.h), [fonteparalela.h](../../src/fonteparalela.h), [ajustes.c](../../src/ajustes.c#L10565) | O incidente #130 documenta seis arquivos no painel após uma reprodução. Há exceção paralela para fontes marcadas em cache. Auditar a semântica de cada integração. Disponibilidade em cache não garante ausência de efeito na conta. |
| Verificação e abertura | [fonteantecipa.h](../../src/fonteantecipa.h), [streams.c](../../src/streams.c#L2487) | Uma primeira URL reproduzível já pode abrir durante a conferência. Investigar pedidos duplicados e o que acontece com o resultado da sonda quando o player já avançou. |
| Retomar | [fontevolta.h](../../src/fontevolta.h), [retomamorna.c](../../src/retomamorna.c), [app.c](../../src/app.c#L10519) | Há uma entrada em memória por contexto, com teto de 3 h desde a emissão. O foco pode aquecer a origem. Esse teto local não prova validade no serviço. |
| Conexões | [aquecer.h](../../src/aquecer.h) | Já existe HEAD na raiz para até quatro origens por lote. Medir se o pedido útil usa a mesma conexão. Um socket do cliente C pode não servir ao player nativo. |
| Próximo episódio | [posplay.c](../../src/posplay.c#L350), [proximopreparo.c](../../src/proximopreparo.c#L314), [fonteantecipa.h](../../src/fonteantecipa.h#L69) | Janela de vídeo de 60 s, metadados de 10 s, uma renovação. Escolha preparada e buffer pronto têm limites distintos de 45 e 120 s. Medir quem expirou, foi cancelado ou reaproveitado. |
| Android | [NvPlayer.kt](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L478), [ajustes.c](../../src/ajustes.c#L4055) | Já existe preparo com teto de 5 s de mídia, limite de memória e adoção das amostras. O ajuste de pré-carga é local, documentado como desligado e restrito ao Android. Conferir sua ativação real na amostra. |
| Saúde e qualidade | [StreamFit](../../src/streamfit.h), [medição passiva](../../src/streamfitpassiva.h), [Sense](../../src/sensesaude.h), [fontenota.h](../../src/fontenota.h) | Já há vazão sustentada p20 por host, saúde de serviços e avaliação de qualidade. A observação passiva citada é Android. Falta de amostra em outra plataforma significa desconhecido. |
| IA | [fonteia.h](../../src/fonteia.h), [livecat.h](../../src/livecat.h), [Worker](../../servidor/recomendacoes/src/index.js#L1059) | VOD ordena por regras e pode usar IA assíncrona consentida. Jev sugere categorias de canais. Não encontrei evidência de Jev decidindo a fonte de VOD nesse fluxo. |
| Medição e transição | [Farol](../../src/farolanel.h#L34), [player.c](../../src/player.c#L8560), [abrecine.h](../../src/abrecine.h) | Já existem relógios de sessão e de carga, eventos por tentativa e transição visual. Uma tentativa rápida depois de outra lenta pode parecer ótima se só a última entrar na análise. |

### Quatro hipóteses que o código permite testar

1. **A ficha pode esperar mais que o Play sem a política de troca.** Registrar quando a primeira candidata elegível aparece, quando a política atual permitiria decidir e quando termina a busca. Calcular o ganho possível limitado ao tempo até o clique. Se as listas mudam demais, antecipar apenas o trabalho local.
2. **O trailer pode atrasar o filme.** Medir a fração de preparos bloqueados exclusivamente por vídeo ativo. Comparar o comportamento atual com adiar o trailer automático enquanto o foco permanece no botão Assistir. Trailer solicitado pela pessoa sempre vence. Não criar outro decoder como primeira solução.
3. **A rede pode ser aquecida no lugar errado.** Distinguir origem inicial, destino após redirecionamento e cliente que realmente entrega o primeiro byte. Comparar conexões reutilizadas com controle sem aquecimento. Remover trabalho improdutivo se houver evidência.
4. **O limite de preparo pode virar sinal incorreto de fonte ruim.** [NvPlayer.kt](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L925) publica estado negativo após 30 s ainda carregando. [app.c](../../src/app.c#L3215) pode marcar falha ou excluir a candidata. Reproduzir em rede limitada. Separar desistência especulativa, falta de recursos e erro confirmado antes de penalizar uma fonte. O prazo não se aplica a um buffer já pronto.

## 2. O que copiar dos concorrentes e de mercados vizinhos

As fontes abaixo documentam mecanismos ou resultados dos próprios autores. As aplicações ao Nuvio são propostas. Comparar tempos absolutos exigiria o mesmo aparelho, conteúdo, ponto, conexão, estado do cache e definição de início.

| Referência | Evidência pública | Aplicação no Nuvio |
|---|---|---|
| [Netflix, experimentação](https://netflixtechblog.com/streaming-video-experimentation-at-netflix-visualizing-practical-and-statistical-significance-7117420f4e9a) e [Open Connect](https://openconnect.netflix.com/en/) | Mede demora, interrupções e falhas. Aproxima conteúdo dos assinantes com infraestrutura nos provedores. | Copiar o método de decisão. Com arquivos externos, o app controla sobretudo seleção, preparação, compatibilidade e recuperação. |
| [Netflix, AV1 nas TVs](https://netflixtechblog.com/bringing-av1-streaming-to-netflix-members-tvs-b7fc88e42320) | No experimento publicado, AV1 reduziu a demora inicial em média 2%. Em algumas TVs, as quedas perceptíveis de qualidade caíram até 38%. | O segundo número é sobre qualidade. Priorizar capacidade real de decodificação antes de privilegiar um codec. |
| [Plex](https://support.plex.tv/articles/200250387-streaming-media-direct-play-and-direct-stream/) e [Jellyfin](https://jellyfin.org/docs/general/clients/codec-support/) | Distinguem reprodução direta, troca de contêiner e conversão conforme faixas e capacidade do cliente. | Avaliar vídeo, áudio, legenda e contêiner juntos. Um áudio incompatível pode invalidar a melhor imagem. |
| [Stremio](https://github.com/Stremio/stremio-addon-sdk/blob/master/docs/api/responses/stream.md) | O add-on pode declarar `bingeGroup` para continuidade. | O app já usa esse sinal. Verificar também corte, idioma e sincronismo, sem tomar o grupo como prova de identidade. |
| [Infuse](https://support.firecore.com/hc/en-us/articles/7551452226967-Testing-Streaming-Speeds) e [Kodi](https://kodi.wiki/view/Settings/Services/Caching) | Infuse testa a transferência desde a origem real. Kodi expõe limites de memória e velocidade de leitura. | Aprender com tráfego útil e limites do aparelho. Guardar ajustes técnicos no diagnóstico avançado. |
| [Meta, entrega de vídeo](https://engineering.fb.com/2024/12/10/video-engineering/inside-facebooks-video-delivery-system/) e [Dashlet, NSDI](https://www.usenix.org/conference/nsdi23/presentation/li-zhuqi) | A Meta antecipa pedidos da superfície de vídeo. Dashlet estuda a incerteza de continuar ou mudar de vídeo. | Um foco fugaz no controle remoto tem pouco valor. Retomar e créditos oferecem intenção mais forte. Não baixar cada capa percorrida. |
| [Spotify, BBR](https://engineering.atspotify.com/2018/08/smoother-streaming-with-bbr) | Avalia o tempo do clique até o som e as interrupções durante o consumo. | Cronometrar o áudio correto também. BBR depende do emissor dos dados. Não é um ajuste universal na TV. |
| [Google Research](https://research.google/pubs/encoding-bitrate-optimization-using-playback-statistics-for-http-based-adaptive-video-streaming/) e [Meta, AV1](https://engineering.fb.com/2023/02/21/video-engineering/av1-codec-facebook-instagram-reels/) | Trabalham eficiência de codificação e distribuição de representações. | Quando houver mídia própria, priorizar as combinações que a frota realmente reproduz. Para arquivo pronto, selecionar entre opções existentes. |
| [Google Cast](https://developers.google.com/cast/docs/reference/web_receiver/cast.framework.messages.QueueItem) e [Media3](https://developer.android.com/media/media3/exoplayer/preloading-media/preloadmanager) | Permitem planejar o próximo item e antecipar cargas. | Medir a fração de trabalho aproveitada pelo player. O sucesso é consumir os bytes preparados na posição correta. |
| [Puffer/Fugu, NSDI](https://www.usenix.org/conference/nsdi20/presentation/yan) | O estudo em ambiente real mostra limites dos resultados obtidos só em simulação e da generalização entre redes. | Testar regras simples contra modelos aprendidos na frota. Separar TVs fracas e redes instáveis nos resultados. |

**Vantagem possível sobre um catálogo fechado.** Quando existem várias fontes autorizadas, o app pode descobrir qual combinação de edição, faixa, aparelho e rota funciona melhor naquela casa. Para a pessoa, trocar de origem deve ser tão simples quanto continuar o filme. Isso exige saber quando duas cópias são diferentes demais para uma troca automática.

## 3. Como transformar intenção em menos espera

### Uma política por situação

| Situação | Antes do OK | Depois do OK | Saída segura |
|---|---|---|---|
| Passagem rápida por capas | Só dados locais já presentes | Iniciar o caminho comum | Cancelar sem chamar a origem de mídia |
| Foco em Retomar | Validar perfil, episódio, idade, rede e última fonte. Aquecer conexão útil quando permitido | Adotar posição, faixas e fonte ainda válidas | Se expirou, renovar uma vez quando suportado e continuar a fila |
| Ficha de filme novo | Observar resultados parciais. Escolher provisoriamente sem alterar a fila | Adotar trabalho compatível e completar o necessário | Reavaliar se apareceu candidata prioritária antes do clique |
| Episódio seguinte | Usar grupo e idioma da sessão. Preparar só com episódio publicado e margem de rede | Adotar o preparo ou prosseguir do estágio alcançado | Se a pessoa voltar aos créditos, priorizar o vídeo atual |
| Canal ao vivo | Usar cache de listas dos vizinhos em [fontecache.h](../../src/fontecache.h). Evitar abrir outra sessão | Selecionar variante compatível com o aparelho e a rede | Medir separadamente troca de canal e distância até o ao vivo |

**Exemplo ilustrativo.** A candidata correta aparece em 400 ms. A pessoa dá OK em 1,6 s. O último add-on responde em 4 s. A oportunidade anterior ao clique é de **1,2 s**, mesmo que a busca tenha demorado 4 s. Se apenas 200 ms desse trabalho forem permitidos e reutilizáveis, o teto do ganho desse preparo é 200 ms. Somar tempos de operações simultâneas inflaria a estimativa.

### Preparar por etapas, com um único dono da tentativa

1. **Local.** Criar uma referência temporária com conta, perfil, título, episódio, ponto, edição, preferências, rede e geração da lista. Usar identidade estável da candidata. A posição visual pode mudar enquanto o índice interno permanece estável na mesma lista.
2. **Origem.** Aproveitar a consulta já iniciada. Preparar DNS/TLS apenas em origens permitidas e com chance de reúso. Reconhecer custo e privacidade até em pedidos sem mídia.
3. **Metadados.** Classificar o que já chegou. Se houver contrato explícito com o serviço, obter informação de disponibilidade sem resolver nem criar arquivo.
4. **Mídia.** Só com opção apropriada, origem compatível, orçamento disponível e sem violar limite de sessões. Preparar uma candidata no ponto correto. Preservar tetos de memória e cancelamento já existentes.
5. **Adoção.** No clique, transferir o trabalho em andamento à reprodução. Não iniciar outro pedido idêntico. Validar novamente o contexto, a validade do link e a escolha que está em vigor. Descartar callback atrasado após Voltar, mudança de perfil, alvo ou rede.
6. **Recuperação.** A alternativa fica classificada localmente. Só abrir outra fonte quando a atual falhar ou a política permitir. Uma sessão comercial por vez quando a integração assim exigir.

O alvo do primeiro experimento é **zero novos efeitos remotos**. Na simulação, usar somente as respostas que o app já recebe. Uma futura API dos provedores poderia declarar validade, possibilidade de sondar sem custo, limite de sessões, faixas disponíveis e identidade da edição. Uma declaração desconhecida não autoriza antecipar criação de arquivos, consumir cota ou iniciar sessão.

### Como escolher sem perguntar

**Primeiro, eliminar opções incompatíveis.** Respeitar seleção manual, escopo, prioridade configurada, controle parental, episódio, bloqueios explícitos, capacidade do decoder e direitos de acesso. Preservar resolução, HDR e demais exigências. Distinguir idioma ausente de idioma ainda desconhecido. Em modo de ordem do add-on, manter a ordem.

**Depois, desempatar dentro da mesma classe de qualidade.** Estimar localmente a probabilidade conjunta de iniciar no prazo, manter 30 s estáveis e não exigir correção. Usar contagens recentes por família de aparelho, rota final, rede e formato. Poucas amostras devem se aproximar da média da categoria. Na ausência de histórico, conservar o critério atual. Evitar associar falha de Wi‑Fi à reputação permanente de um provedor.

**Decidir se vale esperar.** Usar o histórico de respostas tardias para calcular a frequência com que elas realmente mudam a escolha. Exemplo hipotético entre opções equivalentes, sem preferência pendente. Se em 5% dos casos outra resposta poupa 2 s e esperar custa 300 ms em todos, o benefício esperado é 100 ms. Nesse cenário, começar agora economiza 200 ms em média. Validar também o p95 e falhas. Nunca ignorar “todos os add-ons” ou outra preferência explícita.

**O que a IA pode acrescentar.**

- Extrair idioma, edição, acessibilidade e formato de nomes ambíguos. Fazer isso fora da espera, com consentimento, minimização e saída validada. Uma faixa observada pelo player vale mais que a inferência.
- Medir a contribuição real da IA em VOD. Contar respostas válidas antes da decisão, quantas mudaram a escolha e quantas evitaram uma intervenção. Não comparar apenas sessões em que a IA chegou cedo, pois redes rápidas enviesam o resultado.
- Usar o Jev onde já atua, na navegação ao vivo. Avaliar classificação de metadados ambíguos em amostra rotulada antes de expandir. Confiança baixa mantém a regra local. Sem dependência de chamada remota no OK.
- Depois de medir volume suficiente, comparar regressão logística ou árvore pequena com regras fixas. Observar calibração por aparelho. O histórico só mostra o resultado da fonte tocada. Não rotular as outras como fracasso nem provocar reproduções extras para treinar.

### O diferencial de experiência

- **Assistir** continua sendo a ação principal. Exibir “T2 E4 · 18:42 · Português” quando confirmado. Não prometer uma faixa deduzida apenas pelo nome do arquivo.
- **Retomar** mantém a cena, inclusive após uma falha. Durante uma troca, conservar a última posição confirmada. Não gravar zero, posição pedida ainda não atingida ou progresso especulativo.
- **Corrigir em uma ação.** No controle do player, oferecer “Áudio errado”, “Legenda fora de sincronia” e “Travando”. Tentar primeiro a correção de faixa no próprio vídeo. Tornar outra fonte uma ação avançada acessível.
- **Edições divergentes.** Duração semelhante e título igual não garantem os mesmos cortes. Com mapa de capítulos confiável, alinhar pelo capítulo e deslocamento. Sem correspondência, avisar antes de uma mudança relevante. Nunca aplicar deslocamento de legenda de outra edição sem validação.
- **Erro útil.** Falha transitória pode mostrar “Retomando de onde você parou”. Quando o problema exige ação, explicar “Sua conta precisa entrar novamente” ou “Esta versão só tem áudio em inglês”. Não esconder um erro permanente atrás de tentativas infinitas.
- **Imagem real.** A arte e o último quadro ajudam na transição. O relógio de sucesso só para quando o conteúdo solicitado aparece. Testar com movimento reduzido e com a transição desligada para medir se a camada visual segura a imagem.

## 4. Engenharia por plataforma

### Android TV e Google TV

O ponto mais promissor para o primeiro ensaio de mídia é o [controle de carga local](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L489). Os parâmetros atuais incluem 2.500 ms de mídia para iniciar e 5.000 ms após rebuffer. **2,5 s de mídia não equivalem a 2,5 s no relógio.** Se a entrega sustenta 4 vezes a taxa do vídeo, 2,5 s de dados custariam cerca de 625 ms em transferência ideal. Reduzir para 1,5 s pouparia cerca de 250 ms nesse exemplo, antes de considerar segmentos, quadros-chave e decodificação.

- Comparar o controle com 1.500 ms apenas em fontes de vazão conhecida, margem sustentada alta e sem interrupção recente. Manter o parâmetro pós-travamento. Testar 1.000 ms só se a primeira rodada preservar estabilidade. [Media3 LoadControl](https://developer.android.com/reference/androidx/media3/exoplayer/DefaultLoadControl.Builder).
- Separar abertura normal, adoção e estado “pronto” do preparo. Há outros limiares em [NvPlayer.kt](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L516) e [na fonte pré-carregada](../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt#L1002). Alterar um só pode deslocar a espera para o seguinte.
- Medir bytes aproveitados, tempo de criação da superfície, seleção de faixas, primeira amostra e [primeiro quadro do renderer](https://developer.android.com/reference/androidx/media3/exoplayer/analytics/AnalyticsListener). Se o vídeo aparece atrasado só no HDR, medir também a comutação da saída HDMI e da frequência.
- Testar [pilhas HTTP do Media3](https://developer.android.com/media/media3/exoplayer/network-stacks) apenas depois de comparar conexão fria, reutilizada e redirecionada. Preservar cache, cookies autorizados, cabeçalhos por origem, cancelamento, leitura parcial e medição passiva.
- [Renderer secundário](https://developer.android.com/reference/androidx/media3/exoplayer/DefaultRenderersFactory) só em laboratório quando inicializar o decoder for a parcela dominante. O [limite de instâncias](https://developer.android.com/reference/androidx/media3/exoplayer/mediacodec/MediaCodecInfo) pode ser desconhecido. Validar RAM, resolução, HDR e reprodução protegida em paralelo. Verificar versão embarcada antes de escolher APIs.

### LG webOS, Samsung e outras TVs

- **LG.** Validar mídia real por geração. A [documentação webOS](https://webostv.developer.lge.com/develop/specifications/streaming-protocol-drm) registra restrições de HLS, inclusive duração de segmentos de áudio e vídeo. Cronometrar posição avançando e imagem externa. O retorno de carregamento isolado pode vir cedo.
- **Samsung.** A API web [AVPlay](https://developer.samsung.com/smarttv/develop/api-references/samsung-product-api-references/avplay-api.html) separa parâmetros de reprodução e retomada de buffer. Confirmar suporte por modelo e backend. Não transferir automaticamente opções JavaScript do WGT para TPK nativo. Antes de mexer no buffer, separar demora de conexão, preparação, faixas e primeira imagem.
- **VIDAA e TVs antigas.** Começar por compatibilidade observada, preparo de metadados e decisão local. Ausência de medição de bytes não justifica estimar banda por resolução. Usar vídeo de referência em cada versão de firmware.
- **Apple, quando o backend for AVPlayer.** Comparar [preroll](https://developer.apple.com/documentation/avfoundation/avplayer/preroll%28atrate%3Acompletionhandler%3A%29) com a política de [espera para evitar travamento](https://developer.apple.com/documentation/avfoundation/avplayer/automaticallywaitstominimizestalling). Desativar espera globalmente exige medir rebuffer. Confirmar qual player a compilação usa.
- **Web, quando disponível.** [Media Capabilities](https://developer.chrome.com/blog/media-updates-in-chrome-63-64) ajuda a consultar suporte, fluidez e eficiência. Confrontar com falhas reais do aparelho. Não aplicar esse sinal como se fosse uma medição do pipeline nativo.

### Arquivo único, streaming adaptativo e ao vivo

| Recurso | Como acelerar | O que costuma dar errado |
|---|---|---|
| MP4 progressivo | Em arquivo próprio, [faststart](https://ffmpeg.org/pipermail/ffmpeg-cvslog/2013-August/067635.html) move o índice para a frente. Verificar suporte a intervalos [HTTP](https://www.rfc-editor.org/rfc/rfc9110.html). | Servidor ignora Range e devolve 200 com arquivo inteiro. Limitar leitura, validar 206 e Content-Range, tratar 416 e mudança de versão. |
| MKV e retomada | Verificar índice, distância ao quadro-chave anterior e quantidade de pedidos até a posição. [Media3, busca](https://developer.android.com/media/media3/exoplayer/troubleshooting). | Baixar o início do filme pouco ajuda quem volta aos 55 minutos. Saltar para um quadro-chave distante pode alterar a cena. |
| HLS/DASH | Preparar manifesto, inicialização e trecho do ponto correto. Em conteúdo próprio, alinhar limites e quadros-chave entre variantes. [Apple](https://developer.apple.com/streaming/hls-authoring-specification-for-apple-devices.html), [AWS](https://aws.amazon.com/blogs/media/back-to-basics-http-video-streaming/). | Várias viagens de rede antes da primeira amostra. Uma lista de arquivos independentes não equivale a uma escada adaptativa. |
| Conteúdo protegido | Usar o cliente autorizado, verificar capacidade e medir licença separadamente. [Widevine](https://developers.google.com/widevine/drm/overview). | Pré-carga pode abrir sessão ou consumir direito. Não presumir que a licença admite persistência. |
| TV ao vivo | Medir OK até primeira imagem, depois distância ao vivo. Em origem própria, testar [LL-HLS](https://developer.apple.com/documentation/http-live-streaming/enabling-low-latency-http-live-streaming-hls) e ajustar janela ao risco de travamento. | Estar perto da transmissão original não garante troca rápida. Segmentos parciais dependem de origem, CDN e player. |

Para um servidor próprio ou parceiro, priorizar reprodução direta. Se apenas o contêiner for incompatível, testar remux sem recodificar vídeo. Se apenas o áudio falhar, converter a faixa necessária quando autorizado. Medir CPU, custo por hora, tempo para produzir o primeiro segmento, sincronismo e preservação de HDR. Transcodificação integral fica por último.

## 5. Tecnologias adjacentes e apostas

| Tecnologia | Onde pode ganhar | Condição para investir |
|---|---|---|
| [HTTP/3 e QUIC](https://www.rfc-editor.org/rfc/rfc9000.html) | Estabelecimento de conexão e redes com perda ou mudança de caminho | Cliente e origem compatíveis. Comparar p95 com HTTP/2 e manter retorno quando UDP falhar. Não resolve espera do add-on. |
| [CMCD](https://developer.android.com/media/media3/exoplayer/cmcd) e [CMSD](https://docs.aws.amazon.com/mediapackage/latest/userguide/cmsd.html) | Cliente informa estado de buffer e servidor oferece sinais de entrega | Origem parceira, dados mínimos e revisão de privacidade. Verificar se parâmetros alteram assinaturas ou fragmentam cache. Não anexar a URLs de terceiros por padrão. |
| [HLS Content Steering](https://developer.apple.com/videos/play/wwdc2021/10141/) e [DASH-IF](https://dashif.org/guidelines/specifications/) | Escolha entre CDNs equivalentes com o mesmo conteúdo | Manifestos controlados, caminhos sincronizados e autorização. Trocar entre MKVs de edições diferentes não oferece a mesma garantia. |
| Empacotamento CMAF e múltiplas taxas | Reutilizar mídia segmentada em HLS/DASH e ajustar qualidade dentro do permitido | Catálogo sob controle, alinhamento temporal, codecs e proteção compatíveis. Testar antes nos aparelhos mais limitados. |
| [Media over QUIC](https://developers.cloudflare.com/moq/) | Eventos ao vivo interativos, distribuição com baixa latência | Pesquisa com origem e cliente próprios. Confirmar versão do protocolo e compatibilidade. Baixa prioridade para VOD externo. |
| Pré-aquecimento de decoder | Reduzir intervalo entre dois itens em aparelhos com recursos suficientes | Demonstrar que criar o decoder domina o atraso e que o segundo não degrada o primeiro. |
| Catálogo local de capacidades observadas | Evitar combinações que dizem ser compatíveis e falham repetidamente | Classificar por aparelho, firmware, versão do player e formatos. Expirar evidências e separar falha de rede de recusa de codec. |
| Índice de cenas e edições | Retomar na mesma cena após troca de versão | Conteúdo autorizado com capítulos ou identificadores confiáveis. Começar com versões conhecidas e medir erro temporal antes de automatizar. |

**Inovação estrutural a negociar com parceiros.** Separar “diga o que existe” de “inicie uma reprodução”. A primeira operação retornaria metadados sem criar sessão, com validade curta. A segunda aceitaria uma chave de idempotência para que duas tentativas da mesma intenção não criem dois trabalhos. Se o serviço não oferecer essa garantia, o app só consegue deduplicar seus próprios pedidos. Esse acordo pode liberar mais antecipação segura que um codec novo.

## 6. Como provar que melhorou

### Um relógio que não reinicia quando a fonte muda

Inspirado em [Mux Startup Time](https://www.mux.com/docs/guides/data-startup-time-metric), [Media3 Analytics](https://developer.android.com/media/media3/exoplayer/analytics) e nos eventos locais. Manter dois identificadores efêmeros, um por intenção e outro por tentativa. Contar intervalo com relógio monotônico e registrar trabalho anterior ao clique separadamente.

| Marco | Informação mínima |
|---|---|
| Entrada e foco | Origem da ação, tempo de permanência, trailer, intenção de retomar ou iniciar |
| OK aceito | Início da intenção. Separar clique manual, avanço automático e reprodução que exige PIN |
| Primeira elegível, decisão e fim da busca | Tempo de cada marco, número de pendências e motivo da espera |
| Resolução e verificação | Começo e fim, cache, resultado, efeitos no provedor quando verificáveis |
| Preparo | Tentado, impedido por qual razão, carregando, pronto, adotado, descartado ou vencido. Bytes úteis e desperdiçados |
| Player | Entrega da fonte, primeiro byte, primeira faixa, decoder, quadro renderizado, imagem visível, áudio e posição confirmada |
| Desfecho | 30 s estáveis, interrupção, troca, correção, falha, saída ou fim natural |

Os eventos podem ocorrer fora de ordem. Em abertura antecipada, a verificação pode terminar depois da primeira imagem. Atribuir espera pelo caminho que bloqueou o próximo marco. Não somar etapas sobrepostas. Marcar medições indisponíveis, distinguir inferência de observação direta e calibrar por filmagem da TV com mídia de teste e relógio visível.

**Indicador principal proposto.** Percentual de intenções automáticas elegíveis com a cena correta visível em até 2 s, áudio esperado quando aplicável e 30 s sem parada involuntária, troca corretiva ou intervenção. Medir também em 5 s e 10 s. A janela de 2 s é uma meta de produto, sem alegação de equivalência à Netflix.

- Fixar elegibilidade antes de conhecer o resultado. Incluir erros, tentativas esgotadas e abandono antes da imagem no denominador. Identificar pausas voluntárias, saída precoce e vídeos curtos separadamente. Publicar cobertura da observação de 30 s e uma análise de sensibilidade para sessões incompletas.
- Informar p50, p90 e p95 do OK até a imagem entre inícios observados, sempre ao lado da taxa sem imagem. Medir ainda tempo desde a entrada na ficha e quantidade de comandos. Evitar esconder espera deslocada para antes do OK.
- Para Retomar, medir erro absoluto em segundos após estabilização e se o progresso anterior foi preservado. Para Próximo, medir também o intervalo entre último quadro do anterior e primeiro do seguinte, descontando a contagem deliberada.
- Acompanhar idioma e legenda corretos, qualidade inicial e em 30 s, travamento nos primeiros 30 s, segundos parados por hora, erros de memória, quadros perdidos, bytes por início, arquivos criados e chamadas pagas.
- Medir a adoção por dois denominadores. Preparos adotados por preparos iniciados mede eficiência. Preparos adotados por todos os Plays elegíveis mede alcance. Exemplo fictício, 80 adoções de 100 preparos em 1.000 Plays dão 80% de eficiência e 8% de alcance.
- Segmentar por plataforma, firmware, RAM, tipo de mídia, provedor, rede, cache, tela, trailer e classe de qualidade. Evitar cruzamentos com poucos usuários. Manter URLs, tokens, nomes de arquivos, títulos, histórico individual e identificadores permanentes fora da telemetria. Respeitar consentimento e política de retenção.

### Teste comparativo reproduzível

1. **Montar biblioteca autorizada.** Usar o mesmo conteúdo em MP4 com índice no início e no fim, MKV com capítulos, HLS/DASH em múltiplas taxas, 1080p SDR e 4K HDR. Incluir áudio alternativo, legenda externa e interna, corte diferente e episódio seguinte.
2. **Separar dois tipos de comparação.** Comparar Nuvio, Plex, Jellyfin, Kodi ou Infuse com o mesmo arquivo e servidor quando possível. Para Netflix e serviços fechados, comparar a jornada percebida sob condições semelhantes. Registrar diferenças de catálogo, aplicativo e infraestrutura. Não usar o segundo grupo para atribuir uma causa técnica.
3. **Testar a matriz mínima.** Android com pouca memória, Android recente, LG e Samsung de gerações diferentes. Começar por abertura fria, ficha aberta por 2 s, retomada em 50%, próximo episódio, link vencido e primeira fonte inválida. Alternar ordem de controle e tratamento.
4. **Variar a rede.** Bancada com entrega sustentada de 1,2× e 4× o bitrate médio, RTT de 20 e 120 ms, perda de 0 e 1%, queda breve e redirecionamento. Isolar uma variável por rodada. Incluir Wi‑Fi real. Não degradar a rede de usuários.
5. **Repetir para triagem.** Dez pares por caso prioritário detectam defeitos grosseiros. Não estimar p95 confiável com dez amostras. Registrar versão, estado de cache, horário, rede e vídeo da tela. Reiniciar o app não garante CDN fria.
6. **Confirmar em campo.** Sortear por instalação, manter o grupo fixo e balancear por aparelho. Pré-definir indicador, efeito mínimo, tempo e regras de parada. Estimar amostra com a linha de base e corrigir dependência entre sessões da mesma instalação. Comparar intervalos de confiança por instalação e cobrir dias úteis e fim de semana.

### Sequência de entregas sugerida

| Rodada | Comparação | Avançar se… | Interromper se… |
|---|---|---|---|
| 0. Medição | Eventos do app contra imagem filmada | Cada intenção tem desfecho e tentativas correlacionadas. Diferenças entre relógios são conhecidas | O overlay ou um seek simulado conta como imagem |
| 1. Simulação | Escolha parcial contra decisão final, sem tráfego adicional | Há oportunidade frequente de antecipar trabalho útil, com identidade válida | Uma mudança de lista, perfil ou preferência reaproveita a fonte errada |
| 2. Ficha | Preparo atual contra preparo antecipado em origens permitidas | Aumenta a adoção e melhora o indicador principal | Surge arquivo, cobrança ou sessão extra sem autorização |
| 3. Trailer | Automático atual contra prioridade ao botão Assistir | Melhora o tempo desde a ficha e desde o clique | Crescem saídas, conflitos de áudio ou falhas de superfície |
| 4. Desempate | Regras atuais contra sucesso local entre equivalentes | Caem tentativas e p95 mantendo qualidade e idioma | A política desrespeita ordem explícita ou penaliza ausência de dados |
| 5. Buffer | 2.500 contra 1.500 ms em Android elegível | Mais inícios estáveis e nenhuma regressão relevante nos aparelhos fracos | Aumentam paradas, quedas de qualidade ou pressão de memória |

**Critérios iniciais de decisão, sujeitos à linha de base.** Buscar +5 pontos percentuais no indicador de 2 s ou redução de 20% no p95, escolhendo um critério primário por teste antes de rodar. Como limites provisórios, exigir que o limite superior do intervalo de confiança do aumento de rebuffer inicial fique abaixo de 0,2 ponto percentual e o de falha antes da imagem abaixo de 0,1 ponto. Se a amostra não permitir concluir, ampliar o teste controlado. Não declarar equivalência por falta de significância. Erro de perfil, episódio, autorização ou progresso exige recuo imediato.

### Primeiro trabalho de engenharia

Adicionar uma leitura sem efeito de rede ao fluxo de decisão da ficha. Registrar apenas o instante em que uma candidata seria aceita pelas regras do Play, o motivo, o bloqueio por trailer e se a mesma candidata continuou válida. Não chamar diretamente rotinas que alteram espera, fila ou telemetria normal. Comparar com a decisão e a adoção reais. Priorizar o segmento com maior ganho recuperável.

Para uma futura implementação, ampliar [fontes_parcial.sh](../../tests/fontes_parcial.sh), [fonteauto.sh](../../tests/fonteauto.sh), [aquecer.sh](../../tests/aquecer.sh), [retomamorna.sh](../../tests/retomamorna.sh) e [streamfit_passiva.sh](../../tests/streamfit_passiva.sh). Cobrir resposta tardia, perfil trocado, Voltar, trailer, link vencido, conexão sem reúso e contabilização única. Esses testes de lógica não substituem a bancada de TV.

**Decisão final.** A primeira aposta é aproveitar com segurança a janela antes do clique. A segunda é evitar a escolha que abre depressa e obriga a pessoa a corrigir algo. Só investir em nova infraestrutura depois de identificar quanto da espera persiste mesmo quando a origem, o episódio e as faixas já estão certos.
