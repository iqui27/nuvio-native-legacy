# Sonda nativa de 256 bytes no webOS

O ensaio mede a volta de `moviebuffer_url_inicio` ao chamador. O intervalo até a primeira imagem exige medição separada na TV.

## Procedimento

Na base `7d0070f26`, execute `sh tests/moviebuffer_206.sh 6` em Linux com compilador C, bibliotecas FFmpeg de desenvolvimento, Python 3 e GNU patch. O script gera dois executáveis em diretório temporário. A usa o código da base. B aplica `moviebuffer_206.patch` só em cópias privadas. O arquivo é um experimento e não participa da compilação do app.

O servidor escuta apenas em loopback. A cada repetição a ordem das variantes se inverte. O processo recebe o pedido de encerrar pela entrada padrão, lido depois do retorno da sonda. O CSV traz tempos monotônicos em microssegundos. `close_after_header_us` mede quando o servidor percebe o fechamento do cliente antes do corpo. O valor -1 indica que esse fechamento antecipado não foi observado.

## Hipótese

O leitor finito já descarta um 206 cujo primeiro byte difere do solicitado ou cuja faixa ultrapassa o fim pedido. A base verifica isso na chegada do corpo. B chama o mesmo analisador e, no fim dos cabeçalhos, recusa apenas esses dois casos quando a faixa foi interpretada com êxito. A mudança experimental só atua na primeira leitura de 256 bytes do cache nativo paralelo. Preserva a verificação do corpo e o prazo de 500 ms.

## Medidas em laboratório

Na VM IBM com afinidade de um núcleo, passaram os 16 cenários em seis repetições por variante. As 192 execuções tiveram o mesmo resultado funcional por par, incluindo os bytes de sonda e o número de pedidos. Foram 114 GETs por variante. Quando B descartou cedo, o diagnóstico mudou de `timeout` para `unavailable` e o cache continuou desligado.

| Resposta à sonda 0–255 | A em ms, mediana | B em ms, mediana | Resultado |
|---|---:|---:|---|
| 1–256, corpo em 1 s | 508,47 | 5,45 | Descarte |
| 0–256, corpo em 1 s | 507,23 | 5,24 | Descarte |
| 1–255, fim dos cabeçalhos em 100 ms e corpo 1 s depois | 506,90 | 106,41 | Descarte |
| 307 seguido de 1–256 com corpo em 1 s | 509,94 | 6,20 | Descarte |
| 1–256, corpo imediato | 5,27 | 5,35 | Descarte |
| 0–255, corpo em 325 ms | 331,05 | 332,48 | Aceite de 256 bytes |
| 0–255, corpo em 430 ms | 436,27 | 437,00 | Aceite de 256 bytes |
| 0–126 de arquivo com 127 bytes | 16,76 | 15,61 | Aceite de 127 bytes |
| 0–255, corpo em 1 s | 507,51 | 508,00 | Prazo esgotado e conexão cancelada |
| 1–256, corpo em 1 s, leitor sequencial | 506,97 | 506,96 | Prazo esgotado e conexão cancelada |

Para 1–256 com corpo atrasado, a economia mediana por par foi **502,63 ms**, com mínimo de 498,91 ms e máximo de 504,95 ms. O servidor registrou o fechamento em mediana 0,31 ms após os cabeçalhos em B e 501,34 ms em A. O caso com fim de cabeçalhos atrasado confirma a dependência desse marco.

Também passaram os controles de 103, 307 com mudança de origem e retirada da autorização de teste, tamanho total desconhecido, total inconsistente e 200. O 200 foi aceito na leitura aberta a partir de zero após a sonda válida e recusado na sonda finita.

## Limites

O ganho depende de uma resposta 206 inequivocamente incompatível e de um corpo demorado. Sem cabeçalhos, ou com cabeçalhos válidos e corpo travado, o prazo continua igual. O ensaio não identifica a causa do registro anterior de zero bytes na LG C9.

O patch é exclusivo deste ensaio. O analisador é compartilhado com outros consumidores, inclusive conversão. A função experimental adicional também exigiria suporte dos testes de DTS que substituem a camada de rede. Antes de qualquer integração, verificar o diagnóstico no aparelho e preservar as compilações das outras plataformas e os testes com substitutos de rede.
