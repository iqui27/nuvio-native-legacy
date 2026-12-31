# Retomada no webOS e confirmação da primeira imagem

Ensaio de 30/12/2026 em Linux ARM64 na VM IBM. A referência foi a revisão `4dfdf63fb9905c58faaaee0507b4934dda975091`. A variante final, identificada pelos hashes ao fim deste documento, passou pelos 10 cenários da passagem do player ao vídeo e pelos 5 cenários da verificação de fonte.

**Alcance da prova.** O teste conta pedidos de busca ao uMS simulado, observa o relógio do vídeo e verifica os eventos que alimentam o histórico. O relógio é uma estimativa de reprodução. A prova não mede o tempo até o painel exibir a imagem, a resolução decodificada ou a vazão real. Os resultados das duas baterias têm referências distintas e não devem ser somados para estimar um ganho de velocidade.

## Quando a TV já abriu no capítulo

O player podia enviar o capítulo na abertura e repetir a busca mesmo depois de a TV informar uma posição próxima. Para pontos acima de 1 s e até 10 s inclusive, a variante exige uma amostra nativa a até 0,5 s do destino. A margem anterior de 3 s continua nos pontos acima de 10 s. A confirmação tardia pode dispensar apenas a primeira busca de retomada correspondente à abertura. Uma nova ação do controle remoto continua tendo prioridade.

O roteiro [tests/passagem_ponte_lg.sh](../../../tests/passagem_ponte_lg.sh) extrai de `src/player.c` a decisão de retomada e as funções `buscarPontoSalvo` e `buscarConfirmado`. Ele executa o backend de `src/video.c` com as respostas sintéticas de [tests/video_acb_lg.c](../../../tests/video_acb_lg.c). A invalidação de tradução é inerte nesta prova.

| Cenário | Casos | Referência 4dfdf63fb | Variante final |
| --- | ---: | --- | --- |
| Ponto de 1,01, 2, 5 ou 10 s confirmado antes de `loadCompleted` com 0,2 s de avanço | 4 | Uma busca extra em cada caso | Sem busca extra |
| Ponto de 10,01 ou 122,25 s já confirmado | 2 | Sem busca extra | Sem busca extra |
| Barra em 5 s sem amostra nativa correspondente | 1 | Busca de 5 s | Busca de 5 s |
| Confirmação de 5 s recebida da sessão anterior | 1 | Busca de 5 s | Busca de 5 s |
| Novo comando de 6 s durante a retomada de 5 s | 1 | Busca de 6 s | Busca de 6 s |
| Confirmação tardia em 4,8 s enquanto a retomada de 5 s aguardava envio | 1 | Uma busca extra | Sem busca extra |
| **Total** | **10** | **5 falhas** | **0 falhas** |

Cada busca extra é uma chamada observada pelo dublê do serviço de vídeo. Não há conversão dessas contagens em segundos economizados.

## Quando o vídeo anda fora do ponto pedido

Na referência, após pedir 500 s, o app podia ignorar indefinidamente as amostras de 504,0 e 504,2 s se não tivesse recebido nenhuma leitura dentro da margem de 3 s. O mesmo bloqueio ocorreu ao encurtar a duração de 1.200 para 400 s e ao esgotar as três novas tentativas depois de um erro 700. As cinco contraprovas no teste do backend incluíram ainda a busca duplicada de 5 s e o reconhecimento precoce de avanço entre 2,1 e 2,3 s para esse capítulo.

A primeira correção passou a reconhecer avanço real após o prazo já existente de 3 s do envio. Para estabelecer uma nova referência, exige um par de amostras da sessão atual com avanço de 10 a 1.500 ms, pronto e tocando, sem pausa, falha, fim ou nova busca pendente. Na ausência de recusa definitiva, o ponto observado deve ser compatível com movimento a até 2× a partir do destino e incompatível com avanço natural desde a origem, considerada a folga de 3 s. Uma duração conhecida menor limita o destino avaliado. A recusa final permite retomar a partir da posição efetiva. Esta lógica não acrescenta espera de transporte.

Essa primeira correção foi o **controle intermediário** da segunda bateria. O vídeo voltava a contar como fonte ativa, mas a cena errada ainda podia ser premiada como retomada válida. Mesmo quando o sinal atual era zero, o verificador podia publicar um sinal anterior retido enquanto aguardava aprovação.

A variante final mantém a recuperação da fonte e descarta o sinal retido quando o backend LG não confirma avanço ou informa desistência da busca. A desistência permanece marcada até uma nova carga. Um quadro já publicado não é revogado. A mudança de ponto invalida a referência da busca anterior.

O roteiro [tests/passagem_verificador_lg.sh](../../../tests/passagem_verificador_lg.sh) extrai `sinalImagemPlay`, `player_inicio_conferencia`, `buscaEmVoo` e o bloco que publica o quadro. O backend processa respostas 700 simuladas, controla as tentativas e recebe as amostras nativas. A fonte principal é fixa e um contador registra as chamadas ao histórico.

| Cenário | Controle intermediário | Variante final |
| --- | --- | --- |
| Recusa final sem sinal anterior | Registrou o quadro indevido | Reconheceu o movimento sem pontuar a cena |
| Recusa final depois de reter um sinal | A aprovação publicou o sinal antigo | Descartou o sinal |
| Novo ponto de 800 s após recusa na mesma sessão | Herdou a recusa anterior | Exigiu evidência do novo ponto |
| Aprovação durante uma nova busca | Publicou o sinal anterior | Aguardou o novo avanço |
| Carga saudável posterior | Registrou uma vez, no instante original | Registrou uma vez, no instante original |
| **Total** | **4 falhas em 5** | **0 falhas em 5** |

A chamada direta de `cronNovoPonto(800)` exercita o estado interno. A prova não estabelece com que frequência essa sequência ocorre na interface. Como o uMS não associa um identificador de busca a cada amostra de tempo, posições ainda compatíveis com o trecho antigo podem continuar sem confirmação.

## Repetição

Usar uma cópia privada da revisão de teste em Linux, com rede externa isolada. Os comandos abaixo partem da raiz da cópia. São necessários Bash, Python 3, GCC com ASan e UBSan, GNU ld, pkg-config e SDL2 de desenvolvimento. A etapa de concorrência do Farol usa Clang com TSan quando disponível. As duas passagens dependem dos trechos reais de `src/player.c` e da estrutura de `tests/video_acb_lg.c`. Conferir também as linhas de resultado evita tomar uma extração incompleta como aprovação.

```bash
set -euo pipefail
umask 077
prova=$(mktemp -d)
trap 'rm -rf "$prova"' EXIT
export NUVIO_DADOS="$prova/dados"
mkdir -p "$NUVIO_DADOS"

bash tests/passagem_ponte_lg.sh | tee "$prova/ponte"
grep -Fx 'PONTE n=10 erros=0' "$prova/ponte"
bash tests/passagem_verificador_lg.sh | tee "$prova/verificador"
grep -Fx 'VERIF n=5 erros=0' "$prova/verificador"

bash tests/video_acb_lg.sh
bash tests/farol_produtores_lg.sh
bash tests/playinicio.sh
bash tests/reconexao.sh
cc -O1 -g -Wall -Wextra -Werror tests/seekretry.c -o "$prova/seekretry"
"$prova/seekretry"

read -r -a sdl_flags <<< "$(pkg-config --cflags --libs sdl2)"
cc -std=c11 -D_GNU_SOURCE -O1 -g -ffunction-sections -fdata-sections -Isrc -Itests \
  -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all -no-pie \
  tests/video_acb_lg.c src/js.c src/linguas.c src/lsregistro.c src/audioinfo.c \
  src/audioescolha.c src/webosver.c src/cacheboost.c src/farolanel.c \
  src/farolerro.c src/fontesonda.c -Wl,--gc-sections -o "$prova/acb" \
  "${sdl_flags[@]}" -ldl -pthread -lm
"$prova/acb"
"$prova/acb"
```

Para reproduzir a primeira contraprova, executar o roteiro da passagem do player em uma cópia da referência com o arquivo `tests/passagem_ponte_lg.sh` adicionado. A contraprova do verificador usa o controle intermediário, não a referência intacta. Nesse controle, a primeira correção já estava presente, com o teste ampliado do backend, sem a proteção contra o sinal retido e sem invalidar a referência em toda chamada a `cronNovoPonto`. Os hashes intermediários abaixo identificam exatamente o que foi testado. As execuções negativas terminaram por asserção, com saída 134 e os totais indicados nas tabelas.

## Ambiente e demais controles

A execução usou Linux ARM64, GCC 15.2.0 e SDL2 2.32.10 em processo de baixa prioridade com afinidade a um núcleo. A VM usou uma pasta privada e `bwrap --unshare-all --clearenv`, com diretório temporário isolado e apenas a interface local no espaço de rede. A remoção dessa pasta foi confirmada depois da coleta.

As duas passagens com ASan e UBSan e as duas execuções sanitizadas do backend passaram na variante final. Os testes de reconexão, repetição de busca, início e Farol também passaram. O Farol incluiu a simulação WGT e concorrência com TSan. As advertências do compilador sobre truncamento de `snprintf` e redefinição de `_GNU_SOURCE` também ocorreram na referência.

A comparação dos corpos de `src/player.c` e `src/video.c` por pré-processamento, após remover as linhas de inclusão e usar `cc -E -P` para cada conjunto de macros, mudou nos dois módulos em `NV_WEBOS`. Os dois módulos permaneceram iguais nas nove configurações de controle, com `NV_DESKTOP_MPV`, `NV_APPLE_AVPLAYER`, `NV_ANDROID`, `NV_TPK`, `__EMSCRIPTEN__`, `NV_LINUX_DESKTOP`, `NV_VIDAA` com `__EMSCRIPTEN__`, `__APPLE__` e `_WIN32`. Essa comparação verifica ramos condicionais e não substitui compilar ou executar o aplicativo completo nas plataformas.

### SHA-256 do controle intermediário

```text
5809a3f4b8cda41b219db5a5e2d52e8dc58089a37dfa848396407748ead3546c  src/video.c
c9be2426b5517ff1e6facd753245cf219f5f1faabde5615e468d609bcf7ffc0c  src/player.c
d4498448aab00050b3f03fc3109ca861cafbc30462389130e61cafeb19ffa570  tests/video_acb_lg.c
```

### SHA-256 da variante final e dos roteiros

```text
9a77c0e9431a564fbdf9d248b7dea586772cd9905503cd5323c071a83348c8ec  src/video.c
30ccd80e97e8739a09d5c67165628a176d3d890b26a8c0535ce32d59ddf26268  src/player.c
fdf72157e50c010ab3364cbd82a66834f7d7e5257360788dc2040bb83f23f5c0  tests/video_acb_lg.c
0ee5d2a67a723289e2a834c87b42b2babfb0de503e4129b8fe5624d4fa52c39f  tests/farol_produtores_lg.c
909f98ef58426a50bf97b55c9420dfd1464d7572971988af1394568d2edabdf4  tests/farol_produtores_lg.sh
b05ce6ad1eda8ae472e415c27474ac53d57e0294941b11cedc57775869a2c1f8  tests/passagem_ponte_lg.sh
d6dc031e54ac19b94a9d8d28de8d047d04674b3825dfa14a73e9849b3d228063  tests/passagem_verificador_lg.sh
```
