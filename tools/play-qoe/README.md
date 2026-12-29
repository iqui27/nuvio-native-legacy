# Do pedido à primeira imagem

O relatório lê localmente os eventos de [playinicio.h](../../src/playinicio.h) e [player.c](../../src/player.c). Usa Python 3.8+ e a biblioteca padrão. As capturas podem conter URLs ou dados pessoais em outras linhas. Mantenha os arquivos brutos no aparelho ou na sua máquina. O relatório emite apenas contagens, tempos e categorias fixas.

## Uso

Rode na raiz do repositório. Use um arquivo por processo, com os eventos em ordem. Prefixos de logcat e de console são aceitos. A captura pode incluir reinício do aplicativo.

```sh
python3 tools/play-qoe/qoe.py /tmp/sala.log
python3 tools/play-qoe/qoe.py /tmp/a1.log /tmp/a2.log --variante /tmp/b1.log --variante /tmp/b2.log --json
python3 tools/play-qoe/qoe.py --json < /tmp/sala.log
python3 -B tools/play-qoe/test_qoe.py -v
```

Os arquivos posicionais formam o controle. Cada `--variante` acrescenta um arquivo ao outro grupo. Use a mesma instrumentação nas duas versões. Compare o mesmo aparelho, rede, fonte, qualidade e ponto de retomada. Alterne a ordem dos testes. Separe filmes, séries e perfis de rede em capturas distintas quando essas diferenças forem relevantes.

## Como interpretar

Cada `pedido` inicia uma observação. O relógio parte do pedido registrado pelo aplicativo. Ações anteriores, como navegar até a ficha, ficam fora dessa janela. O primeiro sinal de imagem depende do backend de vídeo. Para validar tempo até a imagem na tela física, confira uma amostra com filmagem externa.

O relatório mostra o total e a combinação de entrada (`assistir`, `retomar`, `proximo`, `retido`, `outros`) com preparação (`preparo` disponível, `preparando` em curso, `sem_marca` sem informação). O grupo `proximo` inclui o próximo episódio pedido manualmente ou por reprodução automática. A entrada `retido` reaproveita o player anterior. A primeira carga nesse caso marca a retomada lógica, sem exigir nova abertura da mídia. O grupo `outros` cobre pedidos sem entrada explícita. Ausência de marca de preparação também ocorre com um link guardado.

| Medida | Definição |
|---|---|
| `pedido_decisao_ms` | Primeira escolha `parcial` ou `coleta` antes da primeira carga. Uma escolha durante recuperação fica fora dessa série. |
| `pedido_carga_ms` | Tempo até entregar a primeira fonte ao pipeline. |
| `carga_quadro_ms` | Tempo da carga que conseguiu exibir a primeira imagem até o quadro. |
| `pedido_quadro_ms` | Tempo total até o primeiro quadro, incluindo todas as tentativas anteriores. Um `novo_quadro` mantém a primeira medida. |
| `com_pergunta` | Pedidos que abriram a pergunta de retomada P8, no máximo uma vez por pedido. |
| `quadro_confirmado` | Primeiros quadros com sinal específico do backend de vídeo. |
| `quadro_estimado` | Primeiros quadros inferidos do avanço do relógio do vídeo. |
| `quadro_sem_marca` | Primeiros quadros sem indicação do tipo de sinal, incluindo capturas anteriores à classificação. |
| `imagem_2s` | Quadros em até 2.000 ms por pedido com quadro ou encerramento observado. Inclui saídas sem imagem no denominador. |
| `estavel_30s_sem_troca` | Pedidos com `estavel` na primeira carga, sem erro, entre os que já permitem avaliar estabilidade por confirmação, erro, parada ou carga extra. |
| `imagem_2s_estavel_30s_sem_troca` | As duas condições confirmadas no mesmo pedido, divididas por todos os pedidos válidos. É uma estimativa conservadora se houver cortes ou saídas voluntárias. |

O bloco `por_sinal` separa os tempos até o quadro confirmado, estimado e sem marca. Cada grupo informa quantos pedidos atingiram a meta de 2 s com 30 s estáveis sem troca. As contagens somam o numerador do grupo geral. Quem falhou antes da imagem não tem sinal classificável e continua no denominador geral. Evite calcular a taxa de sucesso usando só quem chegou a exibir imagem.

A soma dos três contadores de quadro corresponde ao tamanho da série `pedido_quadro_ms`. Uma marca sem o evento `quadro` na mesma tentativa não confirma imagem. Uma troca posterior preserva a classificação do primeiro quadro. Compare aparelhos com sinais equivalentes.

Os percentis p50, p90 e p95 usam a posição inteira imediatamente superior ou igual a `n × p / 100` na amostra ordenada. Cada série informa seu próprio tamanho. Um tempo ausente fica fora do cálculo. Uma base vazia aparece como `—` ou `null`. Observe as frações junto dos percentis. Uma versão que falha em mais aberturas pode apresentar tempos menores entre as que chegaram à imagem.

O player exige duração real de pelo menos 120 s para confirmar 30 s de avanço. Pausas e saltos ficam fora da contagem. A medição de estabilidade inicial termina após a confirmação. Uma carga extra pode representar troca de fonte ou recarga da mesma origem. `com_erro` inclui recuperações bem-sucedidas. `erro_sem_quadro` e `erro_apos_quadro` contam encerramentos por erro. `saida_sem_quadro` registra encerramento sem imagem e sem erro final. `fim_curto` registra encerramento após imagem sem confirmação de estabilidade.

## Integridade

Cada novo pedido encerra a observação anterior, mesmo se o processo reiniciar e repetir o identificador. Uma captura cortada após o quadro preserva esse tempo. Um corte antes dele fica entre os incompletos. O fim de um arquivo nunca é associado ao início de outro.

Confira `diagnostico` antes de comparar resultados. Linhas malformadas e eventos sem pedido são contados e descartados. Sequências inconsistentes, como tempos regressivos, tentativa ausente ou encerramento contraditório, invalidam o pedido. Investigue perdas de log quando esses números forem relevantes. O teste com `cc` usa a saída real da [simulação C](../../tests/playinicio.c) para conferir o contrato.

## Regressão local e em VM

```sh
bash tools/play-qoe/validar.sh
bash tools/play-qoe/validar.sh --android
REPETICOES=5 NJOBS=2 bash tools/play-qoe/validar.sh --android --quadro
```

A rodada básica cobre o relatório, as rotas de retomada e trava, a prioridade de fontes, a recuperação, as permissões, o cache e os vizinhos da grade. Os processos recebem diretórios temporários isolados. É preciso ter Bash, Python 3, compilador C e headers do SDL2. No Linux use pkg-config. No Mac a configuração padrão procura os headers do Homebrew.

`--android` inclui o contrato JNI da partida com os headers de um JDK local em `JAVA_HOME`. Os testes JVM e a [compilação do player](../play-media3/README.md) são verificações separadas.

`--integracao` compila o player de teste para Android e webOS simulados e o ensaio HTTP. Use `--quadro` no lugar dessa opção para incluir a decodificação do vídeo sintético do [laboratório](../play-lab/README.md). As integrações usam SDL2, SDL2_image, SDL2_ttf, zlib, OpenGL no Mac ou GLES2 e EGL no Linux. O HTTP é local em 127.0.0.1. O programa retorna falha se qualquer suíte falhar.

Com `--quadro`, o validador também testa o [analisador de pares](../play-lab/pares.py) e imprime as perdas e ganhos da bateria. Uma execução mais lenta continua no resultado. A validação falha em caso de corrupção da mídia, dados truncados ou inconsistência do relógio. O comando `bash tests/fonte_decisao_parcial.sh` confere as três [variantes de compilação](../../docs/pesquisa/play-instantaneo-21.md#como-separar-os-ganhos-e-voltar-atrás).
