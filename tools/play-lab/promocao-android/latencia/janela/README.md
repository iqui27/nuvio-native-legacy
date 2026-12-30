# Hipótese J · usar o corpo em curso como primeira sonda

**Manter no laboratório.** A variante J usa a resposta HTTP em curso para entregar até 1 MiB. Em conexões assimétricas esse compromisso segura a continuação rápida atrás da conexão inicial lenta. A leitura aos 10 MiB também revela parte da espera que deixou de aparecer no bloco menor.

## Resultado no MacBook em 30/12/2026

As [136 observações](comparativo.csv) incluem 120 leituras válidas e 16 rejeições intencionais de offset errado ou corpo truncado. Ambos os leitores rejeitaram todos os controles inválidos. O contador de conexões voltou a zero em todas as execuções. O [resumo](resumo.csv) traz os marcos intermediários e custos por cenário.

| MiB/s no GET inicial e nas faixas | Latência | 3,75 MB B → J, ms | Ganho pareado até o bloco, ms | Ganho pareado até 10 MiB, ms |
| --- | --- | --- | --- | --- |
| 16 e 16 | 0 ms | 258 → 259 | −0,3 | +0,2 |
| 16 e 16 | 200 ms | 772 → 567 | +206 | −9 |
| 16 e 16 | 650 ms | 1.895 → 1.237 | +655 | +6 |
| 2 e 2 | 0 ms | 2.055 → 2.054 | +0,4 | +10 |
| 2 e 2 | 200 ms | 2.570 → 2.357 | +213 | −0,2 |
| 2 e 2 | 650 ms | 3.698 → 3.034 | +663 | +7 |
| 0,5 e 16 | 200 ms | 769 → 2.070 | **−1.303** | **−1.302** |

Nos quatro pares assimétricos, a perda até o bloco variou entre 1.291 e 1.306 ms. Mesmo com vazão uniforme, há um custo. A 16 MiB/s com 650 ms, o servidor tinha escrito 16,79 MB em B e 5,64 MB em J até o bloco. Aos 10 MiB foram 17,07 e 18,36 MB, respectivamente. O primeiro corpo serial pode avançar no socket enquanto o leitor aguarda a confirmação do Range.

O salto após 64 KiB ganhou 204 ms na mediana pareada. No salto após 8 bytes ambos já dispensavam o pedido intermediário. O controle sem preparo variou menos de 4 ms na mediana pareada até 10 MiB. Não há motivo para usar J só por encontrar `buffer_ms=0`.

## O que foi ensaiado

A referência B é `4f737ec9a`. A cópia temporária J muda apenas o leitor sintético extraído da mesma revisão. A montagem exige resumos SHA-256 fixos dos arquivos originais. Não gera APK nem altera o código Android da árvore de trabalho.

1. Após as verificações de B, só um GET direto desde zero, com tamanho total confirmado acima de 8 MiB, pedido de comprimento aberto e orçamento disponível pode virar sonda. Não se altera o preparo durante a navegação.
2. O GET inicial conserva sua vaga em `HttpPreparo`. Aos 128 KiB consumidos, o primeiro worker pede o próximo trecho de 4 MiB a partir de 1 MiB. Os limites de 128 KiB, 1 MiB e 4 MiB já existem no leitor. Os outros workers só começam após a confirmação de início, fim e total em um 206. O corpo de cada worker continua sujeito à verificação de comprimento e às tentativas do leitor normal.
3. Ao atingir 1 MiB, a próxima leitura depende dessa prova. Um 200 que ignora Range mantém a resposta original e descarta a resposta do worker. Uma resposta inválida não fornece dados ao consumidor. Cancelamento e término fecham o HTTP e o executor. O teto utilizado é o real de `MediaHttpBudget`.

O [protocolo da primeira série](../README.md) descreve a origem, o relógio e a carga sintética. Agora cada trajetória contínua mede 512 KiB, 3.750.000 bytes e 10 MiB no mesmo fluxo. Também há salto após 8 bytes, salto após 64 KiB, índice já em curso, cancelamento aos 160 KiB e controles de rede, de tamanho desconhecido, de Range ignorado e de dados inválidos. `serial_kib_s` e `range_kib_s` são limites individuais do servidor por conexão. Cada série usa uma JVM por versão, com dois blocos BJJB e JBBJ, quatro pares por cenário. As medianas pareadas B menos J são positivas quando J reduz o tempo ou o custo.

A variante usa uma fonte sintética sem ouvintes externos de transferência e sem credenciais. Não integra a contabilidade completa de eventos do player. O teste não demonstra a frequência de assimetria, qualidade de decodificação ou tempo de imagem em aparelho. A quantidade de bytes escritos inclui antecipação e buffers de socket.

## Validação sem alterar as expectativas originais

A suíte de regressão da base passou 110/110 em B. Em J passaram 109/110. A asserção de `continuarDepoisIrAoIndice4kLimitaOGetAoEofMesmoNoServidorQueEcoa` exige a faixa intermediária de 8 a 1.048.583. J não a requisitou, pois o leitor consumiu mais 512 bytes do corpo original antes do salto. Os bytes lidos e o EOF foram conferidos antes da comparação. O teste e sua expectativa foram mantidos. A execução de `testes` termina com código de falha.

## Reprodução

Prepare uma pasta privada na árvore Git. No host de testes com os pré-requisitos anteriores, execute a comparação e os testes em comandos separados. O relatório pode ser recalculado sem compilar.

```bash
umask 077
lab=tools/play-lab/promocao-android/latencia/janela
pasta=$(mktemp -d)
bash "$lab/preparar.sh" "$pasta/ensaio"
bash "$pasta/ensaio/executar.sh" comparativo.csv
python3 -B "$lab/resumir.py" "$pasta/ensaio/comparativo.csv" > "$pasta/resumo.csv"
bash "$pasta/ensaio/executar.sh" testes
```
