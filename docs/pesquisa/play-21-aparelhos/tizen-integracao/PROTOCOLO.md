# Protocolo de imagem · referência e integração no Tizen 10

Definido antes de observar as tentativas pareadas. A versão de referência R é `9d62925c33b8b8335dfb533dbd4762cd8f972c5f`. A versão I será a revisão integrada confirmada depois do ensaio de gesto, fixada antes de iniciar a coleta de imagem. Cada revisão recebe a mesma instrumentação, sem ajustar a regra do OK, da escolha de fonte ou do primeiro vídeo. Em I é possível ativar uma pausa somente na bateria independente de gesto.

## Ordem e condições

- [Plano de 32 tentativas](plano-pares.json), SHA-256 `6305b2773d138d3d6fc95259663d293ade9efb677614dcf979cf5459fe102ab7`. Quatro blocos de quatro pares. Em cada cenário há oito pares, quatro RI e quatro IR. Nada de selecionar a repetição mais rápida. Cada clique enviado é preservado, ainda que resulte em Fontes, tela sem resposta ou erro. Se a ficha nem for aberta ou a checagem prévia falhar antes do envio, registrar a ocorrência de preparação separadamente e tentar a mesma posição novamente.
- A cada tentativa, abrir o aplicativo em processo novo no clone de laboratório, aguardar a ficha e mais 2,9 s, verificar a área de Assistir e a ausência das cores de teste. Injetar apenas um OK programado para 86 ms. Guardar o envio e retorno do comando e o evento de descer e soltar entregue pelo QEMU. Informar separadamente qualquer duração real de 700 ms ou mais. O injetor é virtual.
- No cenário E, o provedor 1 já atende e é prioritário. Em L, o provedor 2 é prioritário e só oferece o vídeo cerca de 4 s depois do pedido de Play. Ambos servem os mesmos bytes locais. Recuperação automática ativa e prazo de 5 s. A mídia é AVC 3840 × 2160, 24 fps, SDR, áudio AAC estéreo silencioso, SHA-256 `a90c639d44abb28613fa604d995b23ec9d614407131dc1cc573f8d1177573f5a`. A saída do emulador é 1920 × 1080.
- Depois da bateria de imagem, repetir em I o [controle de gesto](gesto-aplicado/plano-gesto.json) de 12 condições intercaladas, SHA-256 `488f1f4618c21fed9ab012255a32d34c0806c88f40e3c089d7dc116c3253bea6`. Esses controles ficam fora das latências de imagem.

## Quando considerar a imagem

Capturar a tela aproximadamente a cada 85 ms por até 48 s. Examinar 45 pontos do padrão de três faixas de cor. A primeira captura com 31 ou mais acertos marca a presença do vídeo. Seja A o início da última captura negativa e B o fim da primeira positiva. Para o clique T, tomado imediatamente antes de enviar o comando ao monitor, registrar [A − T, B − T] e seu ponto médio. Não usar início do player, avanço do relógio ou retorno de apresentação como prova de imagem.

Conferir as faixas e o contador em mais duas capturas, a 1,5 e 5,5 s após detectar o vídeo. Em 800 × 450, comparar por diferença absoluta de RGB convertida em luminosidade. Contar pixels com diferença de pelo menos 25 na faixa móvel de x = 10–789, y = 340–438 e no contador de x = 0–39, y = 0–11. Exigir presença das faixas nas duas capturas e mudança em ambas as áreas. Registrar a fonte escolhida, a que efetivamente serviu a mídia, a resolução, os codecs e a taxa de quadros.

## Como comparar o PrepareAsync com uma captura no PC

O app marca a chamada e o retorno de `PrepareAsync` no relógio monotônico do convidado. Uma thread de laboratório independente troca mensagens locais de sincronização com o PC, sem bloquear o caminho de Play. Usar os instantes imediatamente antes de enviar e depois de receber no convidado, g0 e g1. No PC, registrar h0 ao receber e h1 imediatamente antes de responder. Cada troca limita a estimativa do deslocamento PC menos convidado ao intervalo de h1 − g1 até h0 − g0, sob a hipótese de que os relógios avancem à mesma taxa durante a troca.

Para cada marco g, usar a troca concluída mais próxima antes e a primeira iniciada depois. Se faltar uma delas, se a distância até uma delas exceder 2 s ou se alguma troca durar mais de 500 ms, o intervalo daquele marco é indisponível. Conservar os outros resultados da tentativa. Usar o menor limite inferior e o maior superior das duas trocas, com margem adicional de 1 ms para cada lado pela resolução dos marcos. Para limites L e U do deslocamento estimado, a duração do marco à imagem é [A − (g + U), B − (g + L)]. Reportar tanto a partir da chamada quanto do retorno. É uma estimativa dependente dos relógios virtuais, não uma garantia de alinhamento físico.

## Síntese

Separar E de L. A análise principal compara os mesmos pares com gesto válido, vídeo confirmado, movimento, fonte esperada e formato preservado nos dois braços. Mostrar também contagens de falhas e o recorte de todos os pares com imagem. Para o PrepareAsync, usar os pares que tenham o marco disponível nos dois braços. A diferença pareada é I menos R, em ms. Cada diferença tem limites dados pelo menor tempo de I menos o maior de R e pelo maior de I menos o menor de R. Contar intervalos inteiramente negativos, inteiramente positivos e sobrepostos. Apresentar medianas pareadas e verificar a direção por ordem de execução. Os limites descrevem a captura e a sincronização, sem representar intervalos de confiança populacionais. Não concluir ganho de velocidade se houver redução de qualidade. Não compilar no PC durante a coleta.
