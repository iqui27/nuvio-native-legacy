# Do pedido à primeira imagem

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

O relatório lê localmente os eventos de [playinicio.h](../../src/playinicio.h) e [player.c](../../src/player.c). Usa Python 3.8+ e a biblioteca padrão. As capturas podem conter URLs ou dados pessoais em outras linhas. Mantenha os arquivos brutos no aparelho ou na sua máquina. O relatório emite apenas contagens, tempos e categorias fixas.

A [calculadora do piloto](PILOTO.md) recebe contagens por instalação em grupos independentes. Ela verifica as margens propostas de ganho e de risco. Uma sequência de cliques no mesmo aparelho só serve para o diagnóstico abaixo.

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

O relatório mostra o total e a combinação de entrada (`assistir`, `retomar`, `proximo`, `retido`, `episodio`, `pela_sala`, `biblioteca`, `guia`, `reparo`, `outros`) com preparação (`preparo` disponível, `preparando` em curso, `sem_marca` sem informação). O grupo `proximo` inclui o próximo episódio pedido manualmente ou por reprodução automática. A entrada `retido` reaproveita o player anterior. A primeira carga nesse caso marca a retomada lógica, sem exigir nova abertura da mídia. O grupo `outros` cobre pedidos sem entrada explícita. Ausência de marca de preparação também ocorre com um link guardado.

| Medida | Definição |
|---|---|
| `pedido_decisao_ms` | Primeira escolha `parcial` ou `coleta` antes da primeira carga. Uma escolha durante recuperação fica fora dessa série. |
| `pedido_carga_ms` | Tempo até entregar a primeira fonte ao pipeline. |
| `carga_quadro_ms` | Tempo da carga que conseguiu exibir a primeira imagem até o quadro. |
| `pedido_quadro_ms` | Tempo total até o primeiro quadro, incluindo todas as tentativas anteriores. Um `novo_quadro` mantém a primeira medida. |
| `com_pergunta` | Pedidos que abriram a pergunta de retomada P8, no máximo uma vez por pedido. |
| `com_dialogo_duracao` | Pedidos que interromperam o início por divergência de duração. |
| `com_dialogo_outro_corte` | Pedidos em que a fonte falhou e o player perguntou se troca para outro corte. |
| `com_intervencao`, `sem_intervencao`, `intervencao_desconhecida` | Os três diálogos contam uma única vez juntos. Sem cobertura das perguntas ou sem desfecho, o resultado negativo fica indeterminado. |
| `quadro_confirmado` | Primeiros quadros com sinal específico do backend de vídeo. |
| `quadro_estimado` | Primeiros quadros inferidos do avanço do relógio do vídeo. |
| `quadro_sem_marca` | Primeiros quadros sem indicação do tipo de sinal, incluindo capturas anteriores à classificação. |
| `imagem_2s` | Quadros em até 2.000 ms por pedido com quadro ou encerramento observado. Inclui saídas sem imagem no denominador. |
| `estavel_30s_sem_troca` | Pedidos com `estavel` na primeira carga, sem erro, entre os que já permitem avaliar estabilidade por confirmação, erro, parada ou carga extra. |
| `imagem_2s_estavel_30s_sem_troca` | As duas condições confirmadas no mesmo pedido, divididas por todos os pedidos válidos. É uma estimativa conservadora se houver cortes ou saídas voluntárias. |
| `imagem_2s_estavel_30s_sem_troca_sem_intervencao` | As mesmas condições, sem pergunta de retomada, alerta de duração nem pergunta de outro corte. O denominador inclui todos os pedidos com `dialogos_ativos`, mesmo cortes e erros. Em versões anteriores a série não tem denominador. |

O bloco `por_sinal` separa os tempos até o quadro confirmado, estimado e sem marca. Cada grupo informa quantos pedidos atingiram a meta de 2 s com 30 s estáveis sem troca. As contagens somam o numerador do grupo geral. Quem falhou antes da imagem não tem sinal classificável e continua no denominador geral. Evite calcular a taxa de sucesso usando só quem chegou a exibir imagem.

A soma dos três contadores de quadro corresponde ao tamanho da série `pedido_quadro_ms`. Uma marca sem o evento `quadro` na mesma tentativa não confirma imagem. Uma troca posterior preserva a classificação do primeiro quadro. Compare aparelhos com sinais equivalentes.

Os percentis p50, p90 e p95 usam a posição inteira imediatamente superior ou igual a `n × p / 100` na amostra ordenada. Cada série informa seu próprio tamanho. Um tempo ausente fica fora do cálculo. Uma base vazia aparece como `—` ou `null`. Observe as frações junto dos percentis. Uma versão que falha em mais aberturas pode apresentar tempos menores entre as que chegaram à imagem.

O player exige duração real de pelo menos 120 s para confirmar 30 s de avanço. Pausas e saltos ficam fora da contagem. A medição de estabilidade inicial termina após a confirmação; o primeiro minuto segue à parte (ver abaixo). Uma carga extra pode representar troca de fonte ou recarga da mesma origem. `com_erro` inclui recuperações bem-sucedidas. `erro_sem_quadro` e `erro_apos_quadro` contam encerramentos por erro. `saida_sem_quadro` registra encerramento sem imagem e sem erro final. `fim_curto` registra encerramento após imagem sem confirmação de estabilidade.

## Causa, fim e comparação

O pedido traz o alvo (`alvo_android`, `alvo_tpk`, `alvo_webos`, `alvo_outro`) e o relatório separa os segmentos por ele. O vocabulário está em [playmotivo.h](../../src/playmotivo.h). Nada aqui leva título, endereço, conta ou add-on.

| Campo | Definição |
|---|---|
| `com_folha`, `com_sala` | A folha de fontes abriu com o player esperando, ou a sala segurou o vídeo até o horário combinado. Contam em `com_intervencao`. Sem `esperas_ativas` no pedido (captura antiga) o Play direto fica desconhecido. |
| `cargas_por_motivo` | Cada carga extra pela última decisão antes dela: `troca_falha`, `troca_prazo`, `troca_travou`, `troca_lenta`, `troca_pessoa`, `troca_reparo`, `repete`, `recarga`, `troca_internet` (reabertura depois da queda da internet), `adaptavel_apos_falha`, `adaptavel_preventiva`, `adaptavel_volta` (qualidade adaptável, desligada por padrão). Sem decisão registrada fica `sem_motivo`. |
| `troca_quadro_ms` | Da decisão até o quadro da carga extra. |
| `erros_por_classe` | `erro_rede`, `erro_http`, `erro_formato`, `erro_audio`, `erro_sistema`, `erro_parado`, `erro_outro` (inclui travada e prazo, sem texto do player) e `erro_sem_fonte`. A troca por rede lenta não soma como erro. |
| `erros_desfeitos` | A fonte voltou a entregar e o cartão saiu. O pedido continua em `com_erro`. |
| `saidas` | Como a sessão acabou: `saida_voltar`, `saida_fim`, `saida_proximo`, `saida_externo`, `saida_desistiu`, `saida_suspensa`, `saida_app`, `saida_outra`. Vale o primeiro motivo: Voltar que suspende o vídeo sai como `saida_voltar`. |
| `saida_externo`, `cancelados` | Fora do denominador de `imagem_2s`. |
| `com_fundo_antes_do_quadro` | O app foi ao segundo plano antes da imagem. O pedido sai dos percentis e continua no total. No webOS o evento também cobre perda de foco. |
| `com_parada_apos_fundo` | Parada depois de um `fundo` na mesma carga, fora de `com_parada`. |

`--variante` é recusada (saída diferente de zero) quando os grupos têm alvos diferentes ou misturados, sinal de imagem diferente, ou quando falta `alvo_*`, `dialogos_ativos` ou `esperas_ativas`. Cada captura continua podendo ser resumida sozinha.

### Primeiro minuto

`estavel` aos 30 s não mudou. Um acumulador separado soma o avanço real desde o primeiro quadro, sem zerar em parada nem em nova carga, e emite `minuto` aos 60 s. O player exige a mesma duração real de 120 s. Antes de `estavel`, uma carga nova só volta a somar com o próprio quadro. A espera de carga, de erro ou do buffer depois de uma busca não conta como trava até a imagem andar.

| Campo | Definição |
|---|---|
| `minuto_sem_trava` | Pedidos que chegaram ao minuto sem trava, entre os que chegaram ao minuto ou travaram. Uma troca de fonte ou um erro recuperado sem trava não tira o pedido do numerador; veja `cargas_extras`, `com_erro` e os tardios. |
| `minuto_desconhecido` | Houve quadro, mas a sessão acabou (ou a duração não permitiu medir) antes do minuto e sem trava, ou só travou depois de um `fundo`. Não é falha. Capturas antigas caem aqui. |
| `com_trava`, `travas` | Cada parada da imagem (buffering de 250 ms ou posição parada há 8 s), de `trava` até `destrava` no próximo avanço real. A detecção de 8 s começa a contar tarde, então a duração fica menor que a real. |
| `trava_ms` | Duração das travas fechadas. Pausa, busca, diálogo, fundo, erro ou nova carga cortam a trava: conta, sem duração. |
| `travas_apos_fundo` | Travas depois de um `fundo` na mesma carga, fora de `travas` e sem duração em `trava_ms`. |
| `erros_tardios`, `cargas_tardias` | Erro ou carga depois de `estavel` e antes do minuto. A troca preventiva por rede lenta não soma como erro tardio, só como carga. Não mudam `com_erro`, `cargas_extras` nem o resultado dado ao histórico. |

O registro do app traz ainda `[fonte] resumo` (contagens da busca; `vazios` respondeu sem fonte e `recusas` já está dentro de `sem_resposta`), `[fonte] cartao etapa=...`, `[fonte] causa cod=...` e, numa troca automática para outra fonte com retomada, `[fonte] retomada ponto=... dur_antes=... dur_nova=... dif=...%`.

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

## Android TV físico

O [roteiro de cinco cliques](medir-android-tv.sh) e o [analisador](android_tv.py) separam o tempo até o aviso do Media3, a apresentação do vídeo no compositor e o início de uma sequência de quadros. O aplicativo pode cobrir a superfície de vídeo com uma capa. Uma sessão visual independente confere o que chegou à composição da tela.

### Medição sem gravação

Use uma TV reservada para o teste. Confirme o serial do ADB, o perfil autorizado, o modo automático e a ficha do filme com o foco em Assistir ou Continuar. Prefira um perfil de teste. O app pode sincronizar progresso, guardar o último link e lembrar confirmações. Não envie Voltar para fechar uma pergunta de duração. A versão 2.1 pode interpretar a tecla como autorização persistente para manter a fonte.

O exemplo usa o curta Big Buck Bunny. A ficha deve estar aberta sem trailer. O argumento A identifica a versão e 1 identifica o lote. Use números de 1 a 49 e uma letra por versão. Espere o cache da lista expirar entre lotes. Na TCL usamos cerca de 65 segundos entre as marcas de reabertura da ficha e conferimos o resultado observado. Um lote com o cache ativo continua útil se for identificado como tal.

```bash
set -o pipefail
umask 077
pasta=$(mktemp -d)
adb -s "$serial" shell 'sh -s -- A 1 tt1254207' < tools/play-qoe/medir-android-tv.sh \
  | python3 -B tools/play-qoe/android_tv.py --filtrar > "$pasta/PAE01.ab"
python3 -B tools/play-qoe/android_tv.py "$pasta"/PAE*.ab > "$pasta/resultado-A.csv"
```

Aplique o filtro ao vivo em uma máquina de confiança. Nunca redirecione a saída bruta de ADB para um relatório. O filtro aceita um conjunto restrito de eventos e exclui texto livre. O arquivo `.ab` ainda contém instantes absolutos e identificadores de camada e sessão. Conserve-o em diretório privado. Compartilhe só os tempos relativos e os campos técnicos do CSV após revisão.

O roteiro abre uma única leitura do log antes de iniciar o lote. Aguarda um
sinal próprio e confere o processo nas confirmações de imagem e reprodução.
Mantém apenas marcas da tentativa, do quadro e do estado em uma pasta privada
temporária `/data/local/tmp/nuvio-sf.XXXXXX`. O encerramento verifica a linha
de comando do leitor antes de pará-lo e remove as marcas desse lote. Uma queda
da conexão exige conferir o processo e essa pasta antes de retomar. Não limpe
o histórico da TV. O roteiro depende de um terminal sem outra pessoa operando
o aparelho e não identifica o conteúdo da ficha pela imagem.

- **E** reabre a ficha por link de catálogo e aguarda 550 ms antes das verificações e do OK. A espera inclui o custo dos comandos. Não é partida a frio do processo.
- **Q** retorna à mesma ficha e pressiona OK em cerca de dois segundos. **W** acrescenta cinco segundos. Os lotes ímpares usam E, Q, W, Q, W. Os pares usam E, W, Q, W, Q.
- `espera_ms` parte da marca antes do link em E ou de Voltar em Q e W. Os tempos de vídeo usam o `eventTime` monotônico do OK do Android. Os eventos de prontidão e áudio usam a hora de registro da mesma tecla no logcat. O transporte do controle até a TV fica fora dessas medidas.
- `player_ms` usa o log monotônico de primeiro quadro. `apresentacao_ms` usa o primeiro `actualPresentTime` de uma camada de vídeo distinta da interface. `sequencia_ms` marca o início de quatro apresentações diferentes, cada intervalo até dois períodos do vídeo mais 1 ms. A sequência não comprova estabilidade por 30 segundos.
- `segunda_ms` mede do OK à segunda apresentação distinta da camada. `intervalo_ms` é a distância entre as duas primeiras, calculada antes de arredondar. Uma só apresentação deixa os dois campos vazios. Um intervalo curto pode ocorrer antes de uma interrupção. Mantenha o indicador de quatro apresentações e a conferência da cena.
- O analisador aceita também o código `V` de uma gravação com marcas de tecla, camada e relógio. Compare os marcos dentro de uma mesma execução. Não agregue os tempos de uma gravação aos dos lotes sem captura. A gravação pode mudar a carga da TV.
- `pronto_ms` mede até o primeiro `state=3` do Media3. O aviso pode chegar antes ou depois do primeiro quadro. Uma captura antiga com `state video(...)` preserva o formato e deixa o tempo em branco. O analisador também aceita `state st=3 video(...)`.
- `audio_estimado_ms` usa a [estimativa de início do avanço de áudio do Media3](https://github.com/androidx/media/blob/1.8.0/libraries/exoplayer/src/main/java/androidx/media3/exoplayer/analytics/AnalyticsListener.java#L959-L964). `audio_callback_ms` mede até o registro do aviso. Ambos descontam a hora do OK. Nenhum deles confirma som audível no alto-falante.
- `saida_audio` usa a configuração do AudioTrack na sessão do primeiro quadro. As opções são `pcm`, `codificado`, `offload`, `tunneling` e `offload+tunneling`. O [formato de saída do Android](https://developer.android.com/reference/android/media/AudioFormat) pode diferir do MIME da faixa em `audio`. O campo fica vazio se o percurso for desconhecido, inclusive quando a configuração ocorreu antes da adoção.
- `estado_audio=ok` exige um único avanço da sessão do quadro, com a estimativa entre o OK e o aviso, ambos antes de Voltar. Use esse estado para agregar tempos de áudio. `sem_sinal` e `sem_avanco` distinguem a falta de eventos do caso com apenas a configuração. Sessão ausente ou divergente, eventos ambíguos ou horários inválidos deixam os tempos em branco e preservam a validação de vídeo em `estado`.
- `preparo=adotado` indica que o player aproveitou uma preparação. Ela pode ainda estar incompleta. `buffer_adotado_ms` é a duração de mídia disponível nessa adoção. Zero é uma medição válida. Um registro antigo sem duração ou múltiplas adoções deixam o campo vazio. `sem_sinal` significa ausência de registro. `cargas` fica vazio em versões sem esse evento.

O mecanismo depende de registros específicos da TCL, de nomes de camada BLAST e de uma versão do Android com `dumpsys SurfaceFlinger --latency`. O roteiro para quando perde o foco, muda o processo, surge uma camada inesperada ou falta confirmação de reprodução. Não prossiga até inspecionar o estado da TV. O analisador também exige uma única tecla e um único aviso de quadro por amostra. Recriação da superfície, mudança de faixa, falta de cadência e formato incompleto exigem inspeção. O coletor descarta marcas inválidas da janela de 127 registros. O analisador reserva sete lugares de margem e rejeita 120 ou mais marcas válidas para evitar contar um primeiro quadro já perdido. Mantenha o registro de falhas e de pedidos interrompidos fora das medianas válidas. O mesmo pedido com três cargas conta como um clique.

Referências de interpretação em [FrameTracker no Android](https://android.googlesource.com/platform/frameworks/native/+/refs/heads/master/services/surfaceflinger/FrameTracker.cpp) e [AnalyticsListener do Media3](https://developer.android.com/reference/androidx/media3/exoplayer/analytics/AnalyticsListener#onRenderedFirstFrame(androidx.media3.exoplayer.analytics.AnalyticsListener.EventTime,java.lang.Object,long)).

### Conferência visual

Na mesma máquina em que roda o ADB, confira o título e o foco do botão antes de começar. O [roteiro de gravação](gravar-android-tv.sh) exige Bash, Python e FFmpeg. Ele cria a subpasta de destino, confere a transferência e deixa o aplicativo no player. O modo `ficha` sai e reabre o filme. O modo `atual` usa a ficha que já está aberta. Nesse modo o IMDb serve apenas para validar o formato do argumento.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-qoe/gravar-android-tv.sh "$serial" "$pasta/uma" ficha tt1254207
```

O diretório novo contém `captura.mp4`, `captura.ab` e `captura.csv`. Se a conferência falhar, examine a mensagem de recuperação e preserve o original até recuperar a gravação. Verifique a presença de perguntas antes de sair do vídeo. No CSV dos lotes sem gravação, `dialogos=sem_sinal` vale apenas na janela curta observada. `desconhecido` indica falta de instrumentação e `intervencao_detectada` impede contar o clique como sucesso automático.

[Winscope](winscope.py) cruza o registro de atendimento do OK no WindowManager com o relógio de cada quadro gravado. Exige os metadados v1 e v2 do [screenrecord do Android](https://android.googlesource.com/platform/frameworks/av/+/refs/heads/master/cmds/screenrecord/screenrecord.cpp), com contagens iguais, horários crescentes, uma tecla dentro do vídeo e duas leituras de relógio com diferença inferior a 3 ms. O limite é de 8.192 quadros. O CSV usa a posição zero para o primeiro quadro e tempos negativos antes da tecla.

```bash
python3 -B tools/play-qoe/winscope.py "$pasta/captura.mp4" "$pasta/captura.ab" > "$pasta/quadros.csv"
```

O FFmpeg lê uma cópia local da gravação, reduz a imagem para 96 × 54 pixels e mede as 37 linhas centrais. Luz média, porcentagem de pixels brancos e cianos e diferença média para o quadro anterior são indicadores de inspeção. Para cada filme, defina antes qual evidência identifica o conteúdo. Confira os quadros vizinhos e reporte o intervalo entre a última captura negativa e a primeira positiva. Tela preta, relógio em movimento, áudio e arte da ficha são insuficientes. A própria gravação pode afetar a reprodução. Use-a em série separada, com o mesmo método nas duas versões. Guarde o MP4 privadamente e apague-o ao concluir a análise.
