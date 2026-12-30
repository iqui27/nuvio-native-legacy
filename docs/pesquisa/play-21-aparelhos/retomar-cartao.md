# Retomar e Continuar assistindo na integração de 30/12/2026

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

A revisão `68a9eaf00ae56914e074317c8d9437d0c7933eeb` inclui os testes adicionais do cartão de falha sobre a base K (`4dfdf63fb`). Os arquivos de `src/` são idênticos. Os cenários adicionais foram ensaiados depois do fechamento da matriz de 127 execuções. Os resultados abaixo são independentes dessa matriz.

As execuções usaram Linux ARM64 em ambientes temporários isolados, sem rota de rede, com a mesma revisão de dependências em cada par. A bancada usou no máximo duas vCPUs com baixa prioridade. O modo instrumentado ativou ASan e UBSan com interrupção no primeiro diagnóstico e pesquisa de vazamentos. As asserções permaneceram ativas.

## Identificação dos arquivos

| Arquivo | Versão | SHA-256 |
|---|---|---|
| `src/detail.c` | K | `e1ddf000a0d09f67bdfd4cfc93a236364c5e3546efe2cb5296f004bbaee5b9f3` |
| `src/detail.c` | Retomar com tipo incerto | `7161018e75c655dd7335463e2b6abd90599bab41c7101642dc77250793043813` |
| `tests/detail-retomar.c` | Teste ampliado | `581cdd15d3b0b213efe7c2625c0ba503fafd1b4bef6d83df8efd48c47e117152` |
| `src/app.c` | K | `e2ebcec493605d6825196694e5fb81b14140072e185e486d3aad264664ca46d2` |
| `src/app.c` | Substituição de cartão pendente | `2c69a290859b66448334ff9c935bff270977c38329d8679de627c7ad7f3c523c` |
| `tests/farol_dica_app.c` | Teste de substituição | `9501dfda403906a3541a1cfd5b4bc057d24fbd011e8a13989931acc367c49bfb` |
| `src/app.c` | Espera pela confirmação | `12e85a480adb81ad5b56e0e80c1e12c01fc4d552e526325ba32c76bb44b3e1b5` |
| `tests/farol_dica_app.c` | Teste com a folha aberta | `7b3a73a34449fac7f384340c031a4163e9de6acf9e7755647ba3a819795ea35b` |

## Retomar com o tipo da obra ainda incerto

A mesma entrada ampliada foi usada com o aplicativo de K e com a correção de `src/detail.c`. Em K, a primeira asserção nova de `tests/detail-retomar.c` na linha 86 interrompeu as seis execuções. Ela exige que o pedido de Play permaneça pendente sem armar uma retomada explícita. O primeiro tipo é `anime`. Como a asserção encerra o processo, o controle de K não prova falha individual nos outros tipos.

A correção passou nas seis execuções. A ficha conservou um único pedido de Play para `anime`, tipo vazio e `show` sem episódio, com e sem consulta prévia da intenção. A perda de um alvo anteriormente conhecido continuou a descartar a retomada.

- No Android, `tests/trailer-preparo.sh` compilou a ficha com `NV_ANDROID` e `NV_TOUCH_UI`. O controle do trailer passou nos dois modos em K e na correção.
- Os testes de TPK e TPK40 compilaram diretamente `tests/detail-retomar.c` com `NV_TPK` e `-include src/tpk.h`. O TPK40 acrescentou `NV_TPK40`. O restante das opções de compilação seguiu o roteiro do Android no Linux, sem as duas definições do Android.
- Ignorando a mudança de números de linha, os avisos de compilação coincidiram em cada par.

## Escolha durante um pedido de Continuar assistindo

O roteiro `tests/farol_dica.sh` usa quatro executáveis no modo normal e com ASan e UBSan. As fases exercitam o núcleo, a Home, os trechos reais de despacho do aplicativo e uma troca de catálogo entre leituras. O caso que falha na fase de despacho encerra o controle negativo antes da quarta fase.

| Cenário | Controle anterior | Correção | Modos |
|---|---|---|---|
| Escolher outra ação com o cartão pendente ou pronto | K falhou na linha 752 do teste ampliado | A primeira correção passou nas quatro fases | Normal e ASan com UBSan |
| A lista do cartão chega enquanto a folha de confirmação está aberta | A primeira correção falhou na linha 798 do teste com a folha aberta | A segunda correção passou nas quatro fases | Normal e ASan com UBSan |
| Preparo do trailer e Retomar com a ficha corrigida | A primeira correção de cartão passou | A segunda correção de cartão passou | Normal e ASan com UBSan |

As linhas 752 e 798 são as posições nos respectivos arquivos de teste. O roteiro gera um arquivo intermediário com trechos extraídos do aplicativo. Nesse arquivo as linhas são 1.824 e 1.886. O primeiro controle testa uma abertura que deve levar ao título escolhido, sem reaproveitar o episódio do cartão. O segundo exige que, com a folha aberta, não reste pedido do cartão e que o aplicativo não abra o player nem consulte fontes. Ao voltar, a reprodução fica parada. Ao confirmar T1E3, o aplicativo pede T1E3 uma vez, ainda que a lista do cartão de T1E5 tenha chegado.

A primeira comparação manteve a ficha de K e variou apenas `src/app.c`. A segunda manteve a versão corrigida de `src/detail.c` nos dois lados. O ensaio de despacho simula a API da ficha. O roteiro `tests/trailer-preparo.sh` usa a ficha real e inclui as duas funções de preparo extraídas de `src/app.c`. Os dois roteiros exercitam partes diferentes da integração.

## Controles complementares

Os seis controles passaram em normal e com ASan e UBSan, conforme a [receita dos controles](receita-controles.md). O ensaio executou só a terceira fase do Farol numa cópia em memória da segunda variante do teste, com seis cenários sintéticos. O arquivo original permaneceu somente para leitura. O bloco que decide entre abrir e reproduzir em Comparar veio diretamente de `src/app.c`. As chamadas que entregam o gesto foram simuladas.

- Ao pedir Play num título cuja abertura foi recusada, o aplicativo não enviou o pedido à ficha anterior. A operação aceita de abrir título exibiu a nova ficha sem Play. A operação aceita de Play abriu o título selecionado uma vez.
- Com o cartão já resolvido em T1E5, uma liberação antiga de T1E3 por ciclo ou título incorreto não desviou o pedido atual. Quando a sessão mudou, o aplicativo não abriu o player nem consultou fontes. Os eventos obsoletos são injetados diretamente no consumidor para testar sua defesa. O emissor real já verifica a página e o ciclo.

## Limites

Os controles usam código de produção com dependências simuladas no host. Não incluem hardware, SDK da TV, Media3, mídia externa ou medição do clique ao quadro. As 26 execuções registraram 10 falhas esperadas nas versões anteriores e 16 retornos zero. Não houve diagnóstico dos sanitizadores. Na [tabela de execuções](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/retomar-cartao.csv), o retorno 134 registra a interrupção intencional da execução pelo primeiro `assert` do controle negativo. Cada prefixo SHA-256 de 12 caracteres identifica um arquivo da tabela inicial. Os controles avulsos usam o hash do teste original que receberam como entrada.
