# Hipótese K · alinhar o primeiro pedido paralelo

**Manter fora do aplicativo.** K elimina a dependência prolongada da velocidade do GET serial que reprovou a [variante J](../janela/README.md). O bloco de 3,75 MB pode ficar pronto antes, mas há uma espera nova logo após 12 MiB, justamente quando uma conexão lenta precisa de folga.

## Resultado no MacBook em 30/12/2026

Foram 160 observações. As 144 leituras de dados válidos e cancelamentos previstos terminaram com sucesso. Os 16 controles de offset inválido ou corpo truncado foram rejeitados. Todas as vagas foram devolvidas ao fim de cada observação.

Os números são ganhos pareados em milissegundos, calculados como B menos K. Valores negativos indicam aumento no tempo. As vazões em MiB/s valem por conexão.

| GET e Range | Latência | Condição | Até 3,75 MB | Até 10 MiB | Até 12,5 MiB |
| --- | --- | --- | --- | --- | --- |
| 16 e 16 | 0 ms | Regular | +63 | +0,3 | −52 |
| 16 e 16 | 200 ms | Regular | +65 | −0,3 | −44 |
| 16 e 16 | 650 ms | Regular | +41 | −15 | −60 |
| 2 e 2 | 0 ms | Regular | +500 | +5 | −431 |
| 2 e 2 | 200 ms | Regular | +500 | +6 | −435 |
| 2 e 2 | 650 ms | Regular | +504 | +3 | −430 |
| 0,5 e 16 | 200 ms | Assimetria | +59 | +3 | −43 |
| 16 e 16 | 200 ms | Pausa no GET inicial | +70 | +7 | −46 |
| 16 e 16 | 200 ms | Pausa no primeiro Range | +3 | +2 | **−451** |
| 16 e 16 | 200 ms | 206 válido de 512 KiB | −5 | −4 | −4 |

O ganho depende do volume escolhido como marco. Com 2 MiB/s e atraso de 200 ms, até 10 MiB o servidor havia escrito 16,91 MB em B e 16,48 MB em K. Aos 12,5 MiB as medianas foram 16,91 MB e 19,31 MB. Com a pausa após 128 KiB, aos 10 MiB as medianas foram 13,65 MB e 12,60 MB. Aos 12,5 MiB passaram para 13,65 MB e **29,28 MB**. Parte do volume adicional alimentaria trechos seguintes, mas o custo antecipado e a espera no quarto pedido desfavorecem K.

No controle com pausa no GET inicial, a primeira entrega levou 96,45 ms em B e 97,29 ms em K. O limite de uma única leitura serial evitou o recuo de mais de 1 s observado em J. O saldo desfavorável mais adiante permanece motivo para manter B.

## Hipótese e controles

B é a revisão `4f737ec9a`. K existe apenas na pasta de teste. O protocolo mantém o [ensaio de latência](../README.md), a liberação de vagas e os controles de J. A suíte original foi executada sem mudanças. B e K passaram 110/110 em cada caso.

O limite conservador é o próprio primeiro `read` de B. K não espera outra leitura do corpo serial. Uma chamada de rede bloqueante pode ficar parada depois de uma rajada inicial, mesmo que a taxa medida nessa rajada pareça suficiente. Cronometrar o retorno de uma segunda leitura seria tarde para reagir a essa pausa.

A primeira faixa com Range continua tendo até 1 MiB e o pool mantém o disparo já usado pelo leitor aos 128 KiB. Para um GET inicial aberto na posição zero, com adoção validada, tamanho conhecido, mesma rede e mídia acima de 8 MiB, K encerra o primeiro trabalho do pool na posição anterior ao marco absoluto de 4 MiB. Isso exige uma sonda 206 do comprimento completo com total coerente, continuação entre os bytes 1 e 1.048.575 e sem dados personalizados. Os trabalhos seguintes conservam 4 MiB. Nenhuma faixa começa antes do fim da anterior. Os workers continuam exigindo o corpo completo antes de liberá-lo.

Com a primeira leitura de oito bytes, a sonda de B e K vai de 8 a 1.048.583. B pede 4 MiB a seguir, enquanto K pede 3 MiB menos oito bytes. O primeiro lote de três workers, junto com a sonda, permite ler pouco mais de 13 MiB em B e 12 MiB em K. A medição inclui tanto o benefício inicial quanto a fronteira desfavorável.

O [CSV bruto](comparativo.csv) tem dois blocos BKKB e KBBK. Cada cenário tem quatro pares adjacentes. `bloco_ns` mede 3.750.000 bytes, `dez_ns` mede 10 MiB e `util_ns` mede 12,5 MiB na trajetória contínua. As colunas `gets_*` e `bytes_*` contam pedidos e bytes que o servidor já escreveu em cada marco. As demais trajetórias mantêm o tamanho final e as verificações de J. O [resumo](resumo.csv) usa B menos K em cada par, com mediana, mínimo e máximo de tempo. Saldo positivo favorece K.

A série acrescenta uma pausa de 750 ms no GET inicial depois de 16 KiB e outra, em cenário independente, após 128 KiB no primeiro Range. Um controle 206 íntegro mas reduzido para 512 KiB verifica a saída pelo caminho de referência quando a sonda não cobre 1 MiB. São diferentes do controle de corpo truncado, que anuncia uma faixa e encerra a conexão após apenas 16 KiB.

Os dados sintéticos medem bytes disponíveis ao leitor em JVM. Não há inferência sobre decodificação, atraso visível, fluidez na TV ou distribuição da vazão real. O primeiro pedido de oito bytes e os tamanhos observados são variáveis do ensaio.

## Reprodução

O preparador lê a revisão de B e a instrumentação de [J](../janela/laboratorio.py), usando cópias temporárias e SHA-256 fixados. Os requisitos são os do [teste de regressão](../../README.md). A preparação e a análise são locais. Execute a JVM no host de teste.

```bash
umask 077
lab=tools/play-lab/promocao-android/latencia/alinhamento
pasta=$(mktemp -d)
bash "$lab/preparar.sh" "$pasta/ensaio"
bash "$pasta/ensaio/executar.sh" testes
bash "$pasta/ensaio/executar.sh" comparativo.csv
python3 -B "$lab/resumir.py" "$pasta/ensaio/comparativo.csv" > "$pasta/resumo.csv"
```
