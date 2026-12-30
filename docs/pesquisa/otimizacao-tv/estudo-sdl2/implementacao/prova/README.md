# Prova visual de 11 telas

Cópia de laboratório do app com a interface real, títulos fictícios e nenhuma rede.

1. `python3 preparar.py <repo> <revisão> <pasta>/fonte` monta a cópia.
2. `cena-mac.sh mac`, na pasta acima de `fonte`, gera os 11 PNGs no Mac, em `fonte/mac`.
3. `apk.sh`, na mesma pasta, gera os APKs release assinados de arm64 e armeabi-v7a.
4. `ALVO=<serial> python3 coleta8.py avd-01` coleta no aparelho o `candidato.apk` já instalado.

| Telas | Conteúdo |
| --- | --- |
| 0 a 4 | Home Dinâmica: botão e fileira, sem e com vidro, e retorno ao botão |
| 5 a 8 | Calibração: luz, texto, resultado e falha ao salvar |
| 9 e 10 | Ajustes: Forma dos cartões e Estilo de página |

## Rodada avd-01, 30/12/2026

Revisão `d48481481`, AVD `NuvioFidelidadeQA`, Android 14, arm64, GPU do host.
11 capturas válidas em 1920x1080, `gl=0` em todas, saída normal e nenhum registro de queda.
A diferença média por canal para o Mac foi de até 0,5%. Em Ajustes ela inclui o espaçamento das letras.

O player não aparece nesta prova. O AVD não mede o desempenho nem o painel de uma TV.

## Rodada g08-03, 30/12/2026

TCL G08, Android 14, armeabi-v7a, Mali-G52, mesma revisão `d48481481`. `rodada-tcl.sh` instala, coleta e devolve a TV.
11 capturas válidas em 1920x1080, `gl=0` em todas, saída normal e nenhum registro de queda.

| Comparação | Diferença média por canal | Pixels com diferença acima de 8 níveis |
| --- | --- | --- |
| TCL e AVD | até 0,47% | até 0,38% na Home e na calibração, até 3,92% em Ajustes |
| TCL e Mac | até 0,48% | até 0,85% |

As rodadas g08-01 e g08-02 passaram pelas 11 telas, mas guardaram só 3 e 8 capturas: comprimir PNG na TV
passava dos 5 s de cada tela. A coleta agora grava a imagem bruta e gera o PNG no computador.

Nas telas 0, 2 e 4 (Home com arte em tela cheia) a TCL fez 200 quadros em 5 s, cerca de 40 por segundo.
Nas outras fez cerca de 60, e o AVD fez 60 nas telas 0 a 2. O laço da prova tem uma espera fixa de 4 ms por quadro,
então isso é uma pista para medir no app, não uma medida do app.

Captura de tela mostra o que a GPU desenhou, não a luz do painel.

Depois da rodada: referência reinstalada com o hash conferido, app principal com o mesmo hash,
nenhum arquivo da prova na TV e tela em repouso.

## Junção com a integracao/2.1, 30/12/2026

Junção local `a63c88d75`, com a 2.1 em `364c95f2a`. As 11 telas saíram no Mac e no AVD (rodada avd-02), todas com `gl=0`.

| Comparação | Resultado |
| --- | --- |
| Junção e 2.1 pura, no Mac, telas 0 a 7 | idênticas pixel a pixel |
| AVD e Mac, telas 0 a 8 | diferença média até 0,47%, até 0,59% dos pixels acima de 8 níveis |
| AVD e Mac, telas 9 e 10 (Ajustes) | diferença média até 0,87%, até 4,74% dos pixels acima de 8 níveis |

A 2.1 pura não chega às telas 8 a 10: a prova para na falha ao salvar, que ela não informa.
Em Ajustes a diferença inclui o espaçamento das letras e a linha "Modo e teclado", que só existe no Android.
Em relação a `d48481481`, o véu do destaque deixa a arte mais clara à esquerda, e a base passou de marrom para preto. A mudança vem da 2.1.

Depois da prova, a 2.1 andou para `d589fd3a2`. A junção foi refeita, com a correção final da calibração, e vista na TCL.

### Rodadas na TCL G08

| Rodada | Revisão | Capturas | Quadros em 5 s, telas 0 a 10 |
| --- | --- | --- | --- |
| g08-03 | `d48481481`, antes da junção | 11 | 200 298 200 299 200 297 299 299 297 300 300 |
| g08-04 | junção final | 10 | 180 299 180 298 180 254 235 228 226 300 300 |
| g08-05 | junção final | 11 | 180 299 180 299 180 257 236 228 227 300 300 |
| g08-06 | `d48481481` de novo, como controle | 10 | 200 298 200 299 200 296 299 299 298 300 299 |

`gl=0` em todas as telas. A diferença média da junção para o Mac foi de até 0,53% por canal.
Em g08-04 e g08-06 uma captura passou dos 5 s da tela e foi descartada.

A junção é mais lenta nas telas que desenham o destaque, e o controle descarta a TV como causa.
Causa provável, por leitura do código: a 2.1 trocou a passada única de arte com véu por arte mais um véu de tela cheia.
O laço da prova tem espera fixa de 4 ms, então falta medir no app.

Com `ADB_ABERTO=1`, `rodada-tcl.sh` usa o servidor adb que já está aberto e não o encerra.

## Home depois do véu assado (30/12/2026)

Na mesma TCL G08, quatro rodadas intercaladas, corrigida, anterior, anterior, corrigida. Todas completas, sem erro de GL. Quadros em 5 s e mediana do tempo total por quadro:

| Cena | Antes da correção | Com a correção |
| --- | --- | --- |
| Destaque em foco, três cenas | 180, de 31,1 a 31,5 ms | 300, de 15,2 a 15,3 ms |
| Fileira em foco, duas cenas | 299, de 19,4 a 20,0 ms | 298 a 299, de 19,5 a 20,0 ms |
| Calibração, luz | 240 a 241 | 295 |
| Calibração, texto | 218 | 248 |
| Calibração, resultado | 217 | 294 a 295 |

A 2.1 pura, medida antes na mesma TV, deu 299 quadros e 19,8 ms no Destaque.

Entre as capturas da TV, o fundo muda no máximo 3 níveis em 255. Duas miniaturas mudam até 43 níveis em pontos isolados. Nelas, a versão corrigida é igual à 2.1 pura, e só a versão lenta diverge.

São cenas de laboratório com títulos fictícios. `NUVIO_OPT_OFF=herolz` volta ao desenho anterior.
