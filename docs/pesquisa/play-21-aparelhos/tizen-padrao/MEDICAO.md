# Como conferir os dois controles

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

O [protocolo fixado antes dos testes](PROTOCOLO.md) tem SHA-256 `3449e869c98476b2661d9f2d9b25fbe27af740b87ec6e049cf1cb9fcb1132936`. O verificador também confere os hashes do [plano](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/plano-controles.json) e do [registro de pacotes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-pacotes.csv). Execute `python3 -B conferir.py` nesta pasta, sem desativar as asserções de Python.

## Sequência e contexto

Os aplicativos de teste R e I já estavam instalados no mesmo clone descartável usado em E e L. Ao encerrar o controlador da série anterior, o processo do emulador terminou. O ensaio complementar reabriu o mesmo disco clonado, confirmou as duas instalações e abriu um receptor local para os modos 21 e 24. Não houve nova compilação ou instalação para esses controles. O primeiro bloco, logo após retomar o emulador, faz parte da comparação principal. A análise adicional sem o primeiro bloco serve para avaliar a sensibilidade ao aquecimento.

Cada abertura usa o mesmo vídeo local. Os arquivos assinados de teste foram conferidos contra os hashes da mídia, da biblioteca nativa e do host gerenciado. O arquivo 4K tem SHA-256 `a90c639d44abb28613fa604d995b23ec9d614407131dc1cc573f8d1177573f5a`. Áudio estéreo silencioso, vídeo sintético e saída do emulador em 1080p permitem confirmar a seleção de mídia, o formato indicado pelo player e a presença de movimento. O teste não avalia som real, HDR, percepção de qualidade em painel 4K, congestionamento da internet ou longevidade do fluxo.

## Registros e tabelas

| Arquivo | O que contém |
|---|---|
| [Tentativas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles.csv) | Tempos, fonte, configuração, formato e critérios de inclusão. |
| [Contrastes](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-pares.csv) | Uma linha por par, com os tempos individuais e a diferença I menos R. |
| [Resumo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-resumo.csv) | Medianas e contagens para a análise principal, todos os pares com imagem e o recorte adicional sem o primeiro bloco. |
| [Cliques](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-cliques.csv) | Envio ao monitor, confirmação do comando, duração virtual e encerramento da abertura. |
| [Injetor](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-injetor.csv) | Pressionar e soltar no QEMU, em microssegundos relativos ao primeiro pressionar. |
| [Capturas](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-capturas.csv) | Início e fim de cada captura em ms relativos à escrita do OK no PC. Cada uma inclui dimensões e acertos de cor. |
| [Movimento](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-movimento.csv) | Diferenças de pixels e hashes dos dois quadros posteriores em 800 × 450. |
| [Marcos](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-padrao/tizen-controles-marcos.csv) | Tempo em microssegundos no aplicativo, em relação à abertura da ficha. Campos `a` e `b` dependem do evento. |

O verificador usa os registros para reconstruir o tempo de imagem, a duração da tecla virtual, os intervalos internos, os critérios de qualidade, os pares e as medianas. As medidas extraídas dos pixels são os dados de origem. As capturas, os binários e as sessões de laboratório não são distribuídos.

## Como ler os eventos

- `profile` identifica o modo e a configuração de recuperação entre complementos. `policy` traz o estado efetivamente observado em Play e o prazo em ms. `settings` registra seleção manual e preferência pela primeira fonte. A configuração confirmada em S requer um provedor e recuperação ativa. Em D, requer dois provedores e recuperação desativada.
- `offer` registra a resposta preparada pelo provedor, `published` a atualização da lista e `decision` o estado da busca e o número de itens na decisão. `chosen` identifica a escolha, `media_source` a origem que recebeu a requisição do vídeo a partir do primeiro byte com mais de 60 kB. Os números 1 e 2 representam provedores locais simulados. O valor de `tpk_publicacao_2_ate_escolha_ms` fica negativo quando a escolha antecede a inclusão da segunda oferta.
- `prepare`, `prepared`, `start` e `started` assinalam a chamada e o retorno do preparo e do início. As frações de ms estão incorporadas em `tempo_us`. `firstclock` é a primeira leitura positiva após `Start`. O avanço do relógio pode preceder a imagem. O evento `progress` sinaliza a abertura da contagem de legendas e não é usado como imagem.
- O prefixo `pc_` marca tempos da captura no PC e `tpk_` marca intervalos do aplicativo. A ausência das trocas de sincronização nestes modos impede atribuir a cada captura uma posição precisa no relógio do aplicativo. A duração interna do preparo pode ser comparada diretamente entre R e I. A diferença entre o retorno do preparo e a imagem não foi medida.

A coluna `principal` é individual e exige todas as condições do protocolo. A comparação pareada requer a inclusão dos dois braços da mesma repetição. Na tabela de resumo, `antes`, `depois` e `sobreposicao` usam os limites das capturas. Os sinais dos pontos médios ou das durações internas são informados em `negativos` e `positivos`. Os limites das diferenças refletem a janela de captura e não são intervalos de confiança populacionais.
