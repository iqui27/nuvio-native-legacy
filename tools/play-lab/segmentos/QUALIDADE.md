# Qualidade depois da primeira imagem

Protocolo exploratório de 30/12/2026. Um piloto leu 30 s de PCM isolado e outro conferiu 7,5 s de áudio e vídeo no FFmpeg 8.0.1. Com DASH, observaram-se lacunas de 1.024 amostras na saída. Um piloto com listas de edição desativadas eliminou a lacuna e mudou o começo do som. Não somar pilotos ao lote abaixo. A inspeção de pacotes da série de tempo não inclui metadados laterais do decodificador.

## Comparação principal

- Usar a mesma fonte local de 48 s. Conferir MP4, HLS e DASH de 2 e 6 s. Quatro modos por entrada. Incluir abertura direta, busca explícita em zero e retomadas em 10,5 e 12,5 s. Usar áudio e vídeo na mesma execução. A qualidade é a questão. Não medir velocidade neste controle.
- Reempacotar a entrada de 48 s por cópia dos fluxos, nas duas grades, mudando apenas `-format_options use_editlist=0`. Testar as quatro aberturas diretas adicionais. A hipótese é que a ausência da lista retire os descartes do meio ao custo de alterar o início ou a cadência. Conservar os resultados mesmo se a alternativa falhar.
- Nos nove arquivos de entrada, identificar os dados laterais de descarte de amostras pelo ffprobe. Guardar os índices dos pacotes e o tamanho de cada descarte. Conferir os hashes dos pacotes por faixa, o começo e as durações. Não inferir o que chega ao alto-falante.
- Decodificar em arquivos locais. Registrar SHA-256 do primeiro quadro e da sequência dos primeiros 720, cada um com 12.441.600 bytes. Conferir os tempos de apresentação com grade de 2.000 unidades por quadro. Registrar o primeiro bloco PCM estéreo de 16 bits e os tempos dos 30 s a partir da primeira amostra. Usar relógio comum de 48 kHz e processar 30,15 s para cobrir as bordas. Conferir lacunas, sobreposições e cobertura, sem inserir silêncio ou duplicar imagens. Comparar cada via com o MP4 do mesmo modo.
- Só recomendar outra forma de empacotar se preservar imagem, som, alinhamento e cadência. Uma diferença de hash do PCM, sozinha, não mede audibilidade. A saída é do FFmpeg desta bancada, sem player do aplicativo, rede ou TV. Os 30 s de tempo de mídia não testam reserva de rede.
