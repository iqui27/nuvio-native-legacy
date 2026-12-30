# Mesmo quadro em MP4, HLS e DASH

Protocolo fixado em 30/12/2026 para a série principal. Ensaios de preparação à parte.

Testar se reduzir a duração do segmento de 6 s para 2 s antecipa o quadro desejado, mantendo vídeo, áudio e frequência de quadros-chave. Há uma única versão de qualidade. O MP4 com índice inicial é o controle do caminho direto. O objetivo é identificar decisões de distribuição para mídia própria. Este teste não determina se um serviço externo pode trocar de formato.

## Cenários

- Partida do zero, retomada aos 10,5 s e retomada aos 12,5 s. Em 10,5 s a grade de 2 s tem uma fronteira 4 s mais perto do destino. Em 12,5 s as duas grades têm a mesma fronteira. Conferir os arquivos efetivamente solicitados.
- Acrescentar 40 ou 300 ms antes de cada resposta HTTP local. Reservar 8 MiB/s no conjunto de conexões, cobrando o corpo em blocos de até 64 KiB. Não modelar DNS, autenticação, TLS, retransmissões, rádio ou mudança de taxa.
- Um filme sintético de 48 s. H.264 em 3840 × 2160 a 24 fps com pontos de acesso a cada 2 s, AAC estéreo a 48 kHz. Confirmar os hashes dos pacotes e sua sequência nos cinco arquivos de entrada. A inspeção preliminar com um arquivo de 36 s não passou na contagem de áudio da leitura conjunta do DASH. Esse arquivo não serve de base.
- Usar um processo FFmpeg novo por abertura em rede isolada na VM IBM ARM64. Somente loopback. Um núcleo compartilhado com prioridade baixa. Nenhum conteúdo externo, player da TV ou conta. Conservar os registros de erro.
- Antes de medir, conferir o quadro local por busca e por decodificação sequencial independente. O piloto de 15 tentativas sem atraso adicional serviu para validar as três posições e o registro de pedidos. Não somar o piloto à bateria.
- Um bloco contém MP4, HLS de 2 e 6 s e DASH de 2 e 6 s nas mesmas condições. Dez repetições por combinação de atraso e posição. Cada formato ocupa duas vezes cada posição dentro do bloco. Cada par tem as duas ordens cinco vezes. A função `plano` de [medir.py](medir.py) define a lista completa de 300 medições.

## Critério

Tempo desde antes de abrir o processo até receber o quadro YUV420p inteiro de 12.441.600 bytes. Só aprovar se o processo sair com sucesso e o SHA-256 for idêntico ao quadro de referência daquela posição. Registrar também o recebimento dos primeiros 4 KiB, o número de GETs e os bytes escritos pelo servidor até o fechamento. Escrita no socket não comprova leitura pelo extrator.

Contar todas as 300 tentativas na taxa de acerto. Para o tempo, usar somente pares completos. Comparar 2 s menos 6 s no mesmo protocolo, ponto, atraso e repetição, pela mediana das diferenças. Separar as duas ordens. Colocar ao lado os números do MP4, sem misturar formatos na mesma mediana. Nenhuma extrapolação para primeira imagem física, áudio audível, estabilidade por 30 s ou escolha de bitrate.
