# Abertura direta e preparo dos índices

Protocolo adicional de 30/12/2026, definido após o [piloto de segmentos](PROTOCOLO.md) e antes da série de 132 aberturas. O leitor solicitou alguns fragmentos duas vezes quando a abertura inicial recebeu `-ss 0`. O piloto separado de inicialização conferiu a leitura sem esse argumento e o preparo dos metadados. A hipótese veio desses resultados. As conclusões são exploratórias.

## Perguntas

1. Há diferença entre iniciar o processo diretamente e pedir uma busca explícita até o zero? Comparar MP4, HLS 2 s, HLS 6 s, DASH 2 s e DASH 6 s. Usar como base o mesmo comando de FFmpeg da série anterior e como candidata a remoção do par `-ss 0`. Preservar as buscas reais.
2. Quanto se economiza quando a pessoa permanece na ficha enquanto o aplicativo já conhece os índices? No HLS e no DASH, comparar abertura direta com abertura precedida do preparo completo. No ponto de 10,5 s manter a busca nas duas versões.

## Condições de teste

Mesma mídia local, objetivo de quadro e orçamento compartilhado da [série principal](PROTOCOLO.md). Impor 300 ms de atraso a cada GET na origem. Na partida do zero, as seis ordens possíveis das três opções aparecem uma vez. Nos experimentos com duas opções, cada ordem aparece três vezes. O [plano do ensaio](inicializacao.py) tem seis repetições por combinação. Conservar falhas na contagem e usar apenas pares com imagem idêntica no cálculo da mediana das diferenças. Separar os efeitos. Não somar medianas.

Antes de iniciar o processo aquecido, solicitar por HTTP o manifesto mestre do filme sintético. No HLS solicitar depois as listas filhas em paralelo e usar seus mapas. No DASH ler as duas representações do MPD. Consultar os dois fragmentos de inicialização em paralelo e conservar os resultados na memória do servidor só nessa tentativa. Exigir igualdade byte a byte com os arquivos de teste e teto de 16 KiB por objeto. Manter os pedidos de mídia na origem simulada. Rejeitar qualquer recurso fora da lista de arquivos locais prevista. A opção direta não consulta nada antes do início.

O tempo de abertura do player começa antes de criar o processo. Informar também a soma por tentativa de preparo mais abertura. O primeiro caso é o melhor resultado possível se a ficha já estava aberta por tempo suficiente. A soma mostra o custo sem sobreposição com a navegação. Nenhum pedido de mídia é enviado na preparação. Relatar GETs, bytes por preparo desperdiçados caso a reprodução não ocorra e custo total na origem, sem contar duas vezes o cache local.

A memória do servidor modela apenas um acerto local de dados imutáveis. Não há integração de cache no aplicativo. O teste não autoriza guardar manifestos de terceiros. Não há redirecionamento, DRM, assinatura de URL, variação de conta, live ou vídeo adaptativo com mais de uma qualidade.
