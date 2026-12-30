# Ajustes observados durante a coleta

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

O [protocolo inicial](PROTOCOLO.md) e os [recortes descritivos previstos](RECORTES.md) foram mantidos. Os ajustes abaixo resolvem uma diferença de estado entre aberturas e documentam uma limitação observada depois dos primeiros dois envios.

## Progresso persistido

Os dois primeiros OK, REJ01 e JEJ01, abriram a ficha com Assistir. Após 30 s de reprodução, o player salvou o progresso do filme de 140 s. A preparação seguinte, JDJ01, mostrou Continuar e foi bloqueada antes de enviar qualquer tecla. O desvio no recorte de Assistir foi 69,53, acima do limite 15. O controle fechou o processo, preservou o erro de preparação e retomou a mesma posição do plano em outro processo.

As duas identidades novas de laboratório não têm login ou vínculos de conta. A inspeção do filme sintético confirmou o controle de assistido na terceira posição da ficha. Para voltar à condição inicial, o controlador abriu um processo de manutenção, confirmou a mesma ficha e o botão Continuar, deslocou o foco duas vezes à direita até o olho, marcou e desmarcou o filme e regressou ao botão primário. Desmarcar registra posição zero para o filme. Os dois OK da manutenção ficam fora das tentativas de Play. O processo de medição sempre reabre a aplicação e verifica Assistir antes do único OK cronometrado.

As duas primeiras aberturas não exigiram limpeza. As demais podem ter o diário local da interface e caches já preenchidos. Voltar à posição zero não apaga todo o histórico do aplicativo. Os dados pertencem apenas às cópias sintéticas descartáveis. O teste não equivale a reinstalar a aplicação a cada tentativa. A [tabela de manutenção](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-preparacao.csv) conserva a preparação recusada, a inspeção e os controles de estado separados dos OK medidos.

## Duas leituras do tempo

A primeira dupla confirmou marcas de tecla, posição e movimento. Em alguns casos as trocas de sincronização bidirecionais deixaram de ser completadas antes do retorno do preparo. Não há evidência suficiente para dizer em qual etapa de rede, fila ou sistema isso ocorreu. Com a ausência de trocas válidas em ambos os lados, o campo correspondente de cruzamento fica vazio. As durações internas no próprio aplicativo e a leitura externa do OK à primeira imagem permanecem disponíveis.

Para inspecionar a ordem dos marcos sem preencher lacunas, a [tabela complementar de limites](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-limites.csv) usa apenas relações de causalidade. Não fornece um valor central. A coleta e a inclusão nos resultados principais permanecem inalteradas.

- Uma resposta já recebida pelo emulador antes do evento saiu do PC antes dele. Usar a última dessas respostas, quando existir, como limite inferior do horário do evento no PC. Como o evento de reprodução decorre da tecla, o limite não pode anteceder o início do envio do OK.
- A mensagem enviada ao PC para comunicar o evento chega no instante dele ou depois. O mesmo vale para uma troca iniciada no emulador após o marco. Usar o primeiro desses recebimentos como limite superior. A telemetria de início de preparo, por exemplo, pode ser enviada só após o retorno. O limite dessa chamada pode ser bastante largo.
- Manter ao menos 1 ms de separação no relógio da aplicação ao escolher as trocas e adicionar 1 ms de margem nas bordas do PC. Para obter o tempo do marco até a imagem, subtrair o maior horário do menor limite da imagem e o menor horário do maior limite da imagem. Um resultado mínimo negativo indica sobreposição possível.
- O protocolo principal exige troca próxima anterior e posterior ao marco. Os limites complementares usam a ordem, inclusive quando só existe uma troca anterior mais antiga. Não pressupõem que os relógios avancem à mesma taxa. Os intervalos não permitem afirmar que os tempos coincidem nem calcular quantos ms vieram de uma causa específica.

O ajuste complementar do cálculo lê os registros já coletados do receptor. Ele não altera o aplicativo, a fonte, o injetor ou a captura.

## Auditoria da fila e do painel de fontes

A [auditoria por gesto](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-gesto.csv) conserva a ação observada e simula separadamente o que a regra de J faria com as marcas de cada OK. A instrumentação só aceita o Return principal do teste e não injeta ponteiro. Exigir exatamente uma pressão e uma soltura sem repetição, ambas com carimbos originais não nulos. Examinar as idades na armação e no registro da duração, incluindo a idade total e o intervalo entre os eventos, com limite inclusivo de cinco segundos. O cálculo usa diferenças modulares de 32 bits. Se os critérios não forem atendidos, conservar a duração anterior ao ajuste.

A marca de registro da duração vem logo depois da chamada que decide o valor em J. Não se atribui ao código uma decisão observada em R apenas porque a projeção tem êxito. `mudou_na_aplicacao` compara o ramo real com a classificação da duração original. `stamp_nao_zero` é calculado antes de retirar a origem temporal. Um carimbo relativo zero não implica que o carimbo original estava ausente.

No ensaio, o detector auxiliar de Fontes ampliou para 548 e 63 os limites finais exclusivos do recorte de título. O hash de referência usa os limites exclusivos 547 e 62. Por isso uma tela de Fontes pode ter o rótulo original `unclassified`. A [conferência posterior](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-fontes.csv) conserva esse rótulo e registra os hashes dos dois recortes. A referência do título em RGB, x de 465 a 546 e y de 41 a 61, vem da falha ID04 com o mesmo padrão de interface. Esse ajuste de leitura não afeta o gesto, a observação de vídeo ou o número de cliques. A classificação de falha permanece no resultado.

## Avisos de buffer

O [detalhe do buffer](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/tizen-estabilidade-rj/tizen-estabilidade-rj-buffer.csv) é uma leitura descritiva acrescentada durante a coleta. Os valores vêm do evento 7 entregue à aplicação depois do retorno de `Start`, sem nova consulta ao player. Cada valor inferior a 100% conta como uma notificação. Uma sequência de 47% a 100% com passos de um ponto gera 53 notificações inferiores a 100%. Sozinha, a contagem não mede quantas vezes o vídeo travou.

Os tempos são relativos ao retorno de `Start` no relógio do aplicativo. A tabela mostra a primeira e a última notificação abaixo de 100%, a primeira marca de 100% recebida após a última inferior, o menor valor e as quedas entre notificações consecutivas. Sem `Start` a janela não existe. Sem evento o percentual é desconhecido. A primeira posição positiva é outra marca interna e não certifica imagem. Os avisos não mudam o critério principal.

## Ausência da ficha

Em algumas aberturas o aplicativo do laboratório solicitou o modo local e depois registrou `bad_mode`. A ficha não apareceu e nenhum OK foi enviado. A posição do plano foi repetida em processo novo. A coluna `espera_modo_ate_falha_ms` registra o intervalo entre a solicitação e o aviso de erro no relógio do aplicativo, quando os dois chegaram ao coletor. Não mede o tempo de ida e volta da rede nem o tempo para carregar mídia.
