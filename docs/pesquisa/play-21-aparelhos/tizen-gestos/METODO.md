# Gesto do OK no Tizen 10 · protocolo prévio

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Em 30/12/2026, antes da primeira tentativa, ficou definida a ordem do arquivo `plan.json`, SHA-256 `bbb102ba269cd4d50b208ab4da185de9972253bfad94ff0e07bf55c8c68dc3b5`. São quatro blocos de 14 tentativas. Cada bloco alterna a prioridade e inclui um gesto longo de cada prioridade. Ao todo, são 24 curtos de 86 ms e quatro longos de 1.100 ms para a fonte pronta E, mais a mesma quantidade para a fonte tardia L.

## Aparelho e conteúdo

Emulador Tizen 10 x86-64 do PC em cópia descartável. Aplicação de laboratório com identidade exclusiva, baseada na revisão `5e842f17b`. Os códigos do aplicativo que classificam o gesto permanecem iguais. A ficha é a de um filme sintético. A seleção automática recebe os mesmos dois provedores internos do ensaio anterior, um disponível e outro que responde 4 s após o Play. Ambos servem o mesmo AVC 3840 × 2160 SDR, 24 fps, com AAC estéreo silencioso. O vídeo permanece no emulador. O ensaio não compara resolução nem tempo até aparecer a imagem.

## Procedimento por tentativa

1. Abrir de novo o aplicativo, verificar a fonte e a ficha, aguardar 2,9 s, conferir o recorte do botão Assistir e a ausência do padrão visual da mídia.
2. Usar uma única instrução `sendkey ret` com duração programada de 86 ou 1.100 ms. Marcar o começo e o término do envio e a confirmação do emulador pelo relógio monotônico no PC. O pedido é único e a soltura é agendada pelo emulador. Uma confirmação de envio não equivale ao registro de soltura.
3. Manter a coleta da tela com o período anterior de 85 ms durante a decisão. Observar os dados do sistema e da fila, o ramo concreto na ficha e o pedido recebido pelo aplicativo. O esperado em Assistir é Play para o curto e Fontes para o longo. O limite da ficha é 700 ms.
4. Registrar só OK. Guardar as amostras de aplicativo em memória e transmiti-las após a decisão ou depois de 16 s sem decisão desde a ficha. Observar a tela até o padrão do vídeo ou até uma captura do painel depois de 2,35 s. Se faltar o retorno, aguardar no máximo 48 s no controlador. Encerrar apenas o aplicativo de laboratório e aguardar 1,5 s.
5. Conservar tentativas sem resposta e classificar separadamente as que cruzarem 700 ms no injetor, se existir o registro de entrega. Tratar o horário informado por NUI como marco independente. Descrever repetições e comparar por relógio a distância entre descer e soltar. Diferenças SDL de 32 bits usam aritmética modular. Não inferir causa a partir apenas de um ACK de comando ou de latência de entrega de telemetria.

Todos os resultados se referem à configuração virtual. O procedimento não altera os tempos de retenção, o tratamento de tecla ou o sentido de um toque longo.

## Instrumentação e leitura

A base da prova é `5e842f17b2c2952a6f41c57360b15daae9cf518d`. O caminho de tecla em `tizen-tpk/Program.cs`, `tizen-tpk/OkRetido.cs`, `src/tpk.c`, `src/tpkteclas.c`, `src/main.c`, `src/app.c`, `src/detail.c`, `src/okgesto.h` e `src/layout.h` foi comparado com P (`5f2f77d53`) e T (`da3ca5717`). Os nove arquivos de produção eram idênticos nas três revisões antes da instrumentação. Isto não contempla outras revisões ou diferenças no restante do produto.

O pacote foi compilado para x86-64 com a receita nativa de `tools/tpk/x64.sh`, GCC 8.3.0, .NET 10.0.402, Samsung Tizen SDK 10.0.126 e host `net6.0-tizen8.0`. Recebeu uma identidade exclusiva de laboratório, a abertura direta na ficha de teste e os arquivos sintéticos. Foram verificados 4.109 arquivos de entrada, 36 nomes de funções importadas e 2.139 entradas do pacote de teste. A assinatura de desenvolvimento e a instalação foram restritas ao laboratório. Não houve instalação da versão de distribuição.

| Evidência do ensaio | SHA-256 |
| --- | --- |
| Biblioteca instrumentada | `6025f8fa7c70832519bf8ba04642f57eaad372e36902632d4f4818112e4ffbbc` |
| Pacote exclusivo de teste, antes da assinatura | `aa59e67a4bd061aa3b08d127db4bb085d700798a4873fa9fc934abcd15d7f3d2` |
| Pacote instalado no clone | `90b5ebeeebe3fcfdbb850ac64318eef6a1d34c162485d4e8332b61cdeda36f62` |
| Vídeo 4K sintético | `a90c639d44abb28613fa604d995b23ec9d614407131dc1cc573f8d1177573f5a` |

### Como registrar os tempos

- Em cada abertura, habilitar apenas o evento `input_event_key_qcode` do QEMU 2.8 imediatamente antes de enviar o OK e desabilitá-lo depois do retorno da decisão, com limite de 9 s. Ler somente os registros `ret` de descer e soltar. A duração do injetor é a diferença entre essas duas marcas em microssegundos. O momento da resposta ao comando não indica por quanto tempo a tecla ficou pressionada. O ACK e o envio usam o contador de desempenho do PC. O OK usado para configurar o aplicativo ficou fora das tentativas.
- No começo de `Program.Tecla`, guardar o tempo original `Key.Time`, o estado e o instante de entrada com `Stopwatch.GetTimestamp()`. Na ponte `nv_tpk_tecla`, marcar chegada, tempo imediatamente antes e depois de `SDL_PushEvent`, retorno e `e.key.timestamp`. No laço principal, medir a retirada, o intervalo entre inícios de quadros e a entrada em `app_evento`.
- Registrar entrada em `detail_evento`, armação de `okDesceEm`, o valor calculado de `dur` e o ramo executado no botão primário. Em `app.c`, confirmar o pedido de Play ou de Fontes. Manter a comparação original com `NV_HOLD_MS`. Não escrever no disco nem transmitir os pontos de medição do gesto entre a primeira tecla e a decisão.
- Os arquivos de evidência conservam tempos relativos por tentativa. Só se calculam distâncias entre eventos no mesmo relógio. É válido comparar as durações resultantes em ms entre camadas. Não se subtrai a hora absoluta do PC do relógio virtual para medir um caminho de ida.
- O SDK pode emitir vários eventos de pressionar mesmo se o campo `repeat` do SDL estiver zerado. O CSV traz contagens de pressionar, soltar, repetição sinalizada e quantas vezes a ficha armou o gesto. As durações por etapa usam o primeiro pressionar e a primeira soltura. A coluna `duracao_ms` é o valor lido da decisão real. Campos sem observação ficam vazios.
- O intervalo entre retiradas da fila é a duração entre os carimbos SDL mais a espera da soltura e menos a espera ao pressionar. A coluna `quadro_*_ms` mede o período entre inícios de quadro. Não atribui esse custo a CPU nem a um trecho de código. A coleta por UDP é posterior à decisão e o total de registros é verificado.

### Controle visual e reprodução da análise

Para Play, reconhecer pelo menos 31 de 45 amostras do padrão sintético. Para Fontes, conferir a captura reduzida a 800 × 450 contra a tela das duas falhas anteriores. Os recortes RGB de título e cartão usam coordenadas com o limite superior excluído. Os pontos de origem são o canto superior esquerdo da tela.

| Marcador | x | y | SHA-256 dos bytes RGB em linhas |
| --- | --- | --- | --- |
| Título de Fontes | 465–547 | 41–62 | `482bed0fa56c77c55108bc7873a4c900515a2da69a5f0e5849232988befc6bf8` |
| Cartão do vídeo de teste | 462–731 | 105–186 | `bf1d70f243a9d418893a8718257c3821193b87ed6136e40a19092c081716662b` |

Execute `python3 -B conferir.py` nesta pasta. O verificador cruza o [plano](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/plan.json), os [resultados](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/tizen-gestos.csv), as [marcas de entrega do QEMU](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/tizen-gestos-injetor.csv) e os [eventos do aplicativo](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-gestos/tizen-gestos-eventos.csv). O cruzamento testa, sem alterar o app, qual seria o resultado de usar a diferença de cada relógio no limite de 700 ms. Os CSV permitem recontar as classificações e comprovar a consistência interna dos sinais. Não contêm imagens nem executáveis.
