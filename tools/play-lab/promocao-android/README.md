# Android · promoção do GET em curso

Quando a pessoa dá Play na ficha, o preparo pode estar entre o envio do GET e o primeiro `read`. A revisão `354509832` fecha esse HTTP e reabre a mesma posição. O servidor local reproduz a corrida bloqueando a resposta até a troca da fábrica. Outro controle promove depois dos cabeçalhos e antes da primeira leitura.

**Atualização da integração.** A descrição e os 110 testes abaixo referem-se ao leitor `4f737ec9a`. No [pedido padrão do Media3](matroska/pedido-real/README.md), um campo ICY impede a adoção desse caminho genérico. O [ensaio de integração](matroska/integrado/README.md) confronta a revisão inicial, a correção de fim de arquivo e a proteção contra espera do corpo. Em MKV direto elegível, o último leitor reutiliza apenas a leitura que a ficha já iniciou no pedido padrão. A mudança de leitor no índice pode transferir o tamanho validado mesmo depois de uma leitura parcial.

## O que muda

A decisão é publicada antes da troca volátil da fábrica. Exige ficha ativa com `buffer_ms=0`, player fora de READY, GET progressivo sem cache, sem pausa, episódio seguinte ou sessão limitada, sem dados ou cabeçalhos específicos do pedido, reserva HTTP ativa e mesma rede. Se algum byte já foi entregue, a continuação anterior segue no primeiro byte pendente.

O leitor aproveita a resposta validada para o primeiro pedido do extrator. Se a resposta inteira cabe no pedido, termina na conexão aberta mesmo quando o corpo chega em blocos. Para respostas maiores, a leitura seguinte passa ao leitor paralelo no primeiro byte ainda não consumido. A mudança não inicia tráfego na navegação, altera limiares de carregamento ou seleciona mídia.

A origem HTTP verifica o código, o comprimento, a codificação e a origem da resposta. Para 206, exige início, fim e total coerentes com a posição pedida. Para 200, exige o arquivo completo desde zero, tipo de mídia ou binário e suporte declarado a Range. O leitor volta ao fluxo anterior em caso de dúvida, inclusive em troca de host, porta ou protocolo. Uma continuação longa também exige a mesma URL. Nenhum cabeçalho de resposta é publicado, registrado ou reaplicado.

O primeiro protótipo sem transferência do tamanho passou 17 casos, mas falhou ao saltar imediatamente ao índice 4K. Sem o tamanho, pediu `5490452775-5491501350` e o servidor ecoou o fim além do arquivo. A correção usa a identidade e a expiração de `DestinosAddon` na fábrica recém-criada para a sessão. Só informa o tamanho da mídia original. Não fornece um destino para pular a origem. Uma abertura anterior impede essa publicação e a troca de rede antes de criar o primeiro leitor paralelo descarta o dado.

## Resultado no MacBook em 30/12/2026

A mesma bateria tem 28 testes de promoção e 82 controles de HTTP, orçamento, continuação e cauda do arquivo. Na base, 96/110 passaram. As 14 falhas se concentraram na suíte nova. A correção passou 110/110 em três execuções. Os casos de 4K usam offsets de 64 bits e bytes determinísticos de um arquivo lógico de 5.490.455.272 bytes.

A [série pareada com latência](latencia/README.md) mostra quando a correção preserva o ganho até o índice e quando a espera reaparece na segunda leitura. O [ensaio 4K com o extrator Matroska do Media3](matroska/README.md) mede os saltos que o parser realmente pede e a entrega da primeira amostra de vídeo. As variantes [J, que mantém a resposta serial por até 1 MiB](latencia/janela/README.md), e [K, que alinha o primeiro pedido paralelo](latencia/alinhamento/README.md), ficam restritas ao laboratório. Os dois experimentos medem também os custos para os blocos seguintes.

| Caso | Base | Correção |
| --- | --- | --- |
| GET inteiro, primeiro pedido de 8 bytes e parada | Inteiro e `0-1048575` | Inteiro |
| Mesmo caso, continuando até o fim de 65.536 bytes | Inteiro e `0-1048575` | Inteiro e `8-65535` |
| 206, 64 bytes, 302 na mesma origem | Dois GET de mídia após o 302 | Um GET de mídia após o 302 |
| Índice final de 2.497 bytes já solicitado | Dois GET a partir de 5.490.452.775 | Um GET a partir de 5.490.452.775 |
| 11 bytes lidos antes do Play em `0-63` | Retoma em `11-63` | Retoma em `11-63` |

As faixas medem os pedidos vistos pelo servidor e os testes conferem os bytes entregues ao leitor. Um GET interrompido pode ter transmitido bytes extras para o socket. Na leitura longa continuam existindo duas requisições. O primeiro pedido do extrator passa a ser atendido antes da reabertura. A contagem não mede economia de tráfego na rede nem tempo até a imagem. Buffer zero na TCL, por si só, não comprova que nenhum byte foi lido. Para confirmar o ganho na TV, é preciso medir a incidência desta janela e comparar o primeiro quadro com a mesma fonte, qualidade e sequência de ações.

## Reprodução em host de testes

Use Bash, Python 3, JDK 17, Android SDK 35 e o cache Gradle local com as versões do [ensaio MKV](../mkv-4k/ab/core.sh), JUnit 4.13.2 e Hamcrest Core 1.3. O script extrai do `NvPlayer.kt` o leitor e as decisões de promoção da revisão escolhida. Muda a visibilidade do leitor só no ensaio. Substitui UI, estado de reprodução, controle de carga e classes do Android por controles locais. Executa os leitores HTTP reais em JVM com [Media3 1.8.0](https://github.com/androidx/media/tree/1.8.0/libraries/datasource/src/main/java/androidx/media3/datasource). Não compila APK, decodifica vídeo nem acessa aparelho.

```bash
umask 077
pasta=$(mktemp -d)
lab=tools/play-lab/promocao-android
bash "$lab/preparar.sh" "$pasta/base" 354509832
bash "$lab/preparar.sh" "$pasta/nova"
```

A preparação apenas copia os arquivos necessários. Os comandos a seguir rodam no host de testes. A primeira chamada deve reprovar os 14 casos da versão de referência.

```bash
bash "$pasta/base/validar.sh"
bash "$pasta/nova/validar.sh"
```
