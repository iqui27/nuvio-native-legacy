# Último byte de uma inicialização adaptativa

O ensaio compara o leitor K `4dfdf63fb9905c58faaaee0507b4934dda975091` (A) com o mesmo leitor após [fim.patch](fim.patch) (B). Os dois lados receberam [teste.patch](teste.patch). A execução foi local em JVM, com Media3 1.8.0, JUnit 4.13.2 e servidor HTTP em loopback. A trilha de áudio recebe `audio/mp4` e a de vídeo recebe `video/mp4`. As amostras são as mesmas da [bancada de referência](../README.md).

## Resultado

| Medida | A | B |
| --- | ---: | ---: |
| Inicializações com EOF normal entre 40 extrações | 38 | 40 |
| GETs na primeira tentativa das 40 extrações | 50 | 48 |
| GETs adicionais de diagnóstico após erro | 4 | 0 |
| GETs nos 84 controles de transporte | 99 | 96 |
| Exceções HTTP 416 recebidas pelo leitor nesses 84 controles | 4 | 1 |
| Testes comuns aprovados | 111 de 112 | 112 de 112 |

Nos dois casos com falha, o `FragmentedMp4Extractor` pediu mais oito bytes depois do init completo. A troca para o leitor paralelo em A fez um GET começando no primeiro byte após o fim. B deixou o HTTP original confirmar o EOF. Tanto o init AVC de 769 bytes quanto o AAC de 728 bytes conservaram o formato, a posição e o SHA-256. A repetição do erro no mesmo deslocamento e a leitura desde o início foram ações forçadas do laboratório.

Os 23 [controles de HTTP](resultados/B/limites.csv) registram o código e a posição de cada GET. Por exemplo, `206@1|206@414` significa uma resposta parcial a partir da posição 1 e continuação na posição 414. Os quatro casos elegíveis com recurso completo passaram de dois pedidos para um. Os demais conservaram o resultado de A.

- Em duas respostas 206 com o último byte recebido na posição 413 e o total anunciado de 828, a reprodução buscou a posição 414 e entregou o restante, começando tanto em 0 quanto em 1.
- Em uma resposta interrompida com 414 de 828 bytes, o pedido seguinte recuperou os bytes restantes. Na promoção com um byte pendente, a leitura continuou em 827.
- O cancelamento continuou a gerar `InterruptedIOException`. Os três controles de demanda simultânea das trilhas reproduziram exatamente a referência. Nenhum caso deixou reserva pendente.
- Um 416 da abertura fria continua visível. Os cenários com troca de rede, redirecionamento, leitor progressivo, cache intermediário, falta ou duplicidade de `Content-Length`, metadados HTTP inválidos ou ausência de `Accept-Ranges: bytes` na resposta 200 preservaram o comportamento anterior. Um servidor que recusar a reabertura nessas condições ainda pode emitir 416.

## Limites da correção

A guarda atua na troca direta do preparo HTTP para a fábrica paralela em um GET adaptativo `.mp4` sem comprimento fixado no pedido, após entregar exatamente o tamanho positivo aberto. A URI e a rede devem permanecer iguais e a resposta deve demonstrar o fim do recurso. O teste de `audio/mp4` só é ativado na confirmação de fim adaptativo. O servidor de áudio progressivo ainda recebe o pedido de continuação original.

O leitor distingue a rota adaptativa e a extensão. Não recebe um indicador exclusivo do init, então também pode aplicar a confirmação a outro objeto `.mp4` adaptativo que cumpra os mesmos critérios. Extensões `.m4s` e pedidos de comprimento explícito mantêm seus caminhos. A política de reserva para áudio e vídeo simultâneos permanece a mesma.

A bancada injeta o instante da promoção e não estima com que frequência ele ocorre num aparelho. Mede requisições, integridade, formato, erros, fechamento do transporte e reservas. Não mede o tempo entre o clique e o primeiro quadro nem a política de tentativas de uma sessão completa.

## Verificação offline

Na raiz do projeto, rode este comando com Python 3 em modo normal. Ele confere os CSVs A/B, as amostras e os hashes dos dois patches publicados, sem usar SDK ou JVM.

```sh
python3 -B tools/play-lab/promocao-android/init-adaptativo/fim/conferir.py
```

O verificador valida K, exige que A reproduza os seus registros de transporte e extração, compara os campos específicos alterados em B e valida os 23 cenários, incluindo os bytes de cada resposta. Os dois manifestos `origem.json` registram os hashes de K em `entradas`, da variante aplicada em `ensaiado` e dos arquivos efetivamente preparados em `bancada`. O campo `leitor` é o hash do trecho original de K antes das alterações. A sequência e os contadores dos registros publicados são confrontados integralmente.

## Repetição em ambiente autorizado

Use dois diretórios novos. A preparação exige acesso à revisão K no Git local. Extrai os scripts e fontes dessa revisão, em área temporária privada. Não altera o checkout. As variantes são marcadas no manifesto. Os dois scripts de preparação do K e do A/B somente preparam arquivos.

```sh
LAB="$PWD/tools/play-lab/promocao-android/init-adaptativo/fim"
python3 -B "$LAB/preparar.py" . "$DESTINO_A" A
python3 -B "$LAB/preparar.py" . "$DESTINO_B" B
```

Na máquina de testes com os pré-requisitos da bancada de referência, mais o cache local de JUnit 4.13.2 e Hamcrest 1.3, execute os comandos abaixo para cada diretório pronto. A variável `LAB` aponta para a pasta do verificador neste ambiente. Se o ambiente for separado, basta fornecer o script de resumo `junit.py` além das pastas preparadas. O log de JUnit deve permanecer privado.

```sh
(
    set -eu
    umask 077
    cd "$DESTINO"
    bash executar.sh
    bash executar-extrator.sh
    mkdir -p padrao/jars padrao/stubs padrao/jvm
    rc=0
    bash padrao/validar.sh >junit.log 2>&1 || rc=$?
    python3 -B "$LAB/junit.py"
    case "$(head -n 2 resultados/junit.csv | tail -n 1)" in
        A,*) test "$rc" -eq 1 ;;
        B,*) test "$rc" -eq 0 ;;
        *) exit 1 ;;
    esac
)
```

A falha esperada em A está restrita a `promocaoAposUltimoByteDoInitConservaLeitorAteEof`, com HTTP 416. O teste de continuação 206 deve passar nos dois lados. Para repetir a comparação exata dos resultados, junte os conteúdos das duas pastas `resultados` em subpastas `A` e `B` de uma pasta nova e passe seu caminho ao verificador. A referência de mídia foi gerada com FFmpeg 9.0.2. Outra versão pode produzir bytes diferentes.
