# Android · adoção de um objeto de inicialização durante o Play

O teste usa a revisão K `4dfdf63fb9905c58faaaee0507b4934dda975091`. A pergunta é se mudar a fábrica HTTP no instante do Play, enquanto o preparo ainda tem uma resposta aberta, altera os bytes recebidos, provoca outro GET ou expõe o erro HTTP 416 ao leitor.

## Execução

Na raiz de uma cópia local com a revisão disponível, use um destino novo e privado. A etapa de preparação só lê arquivos da revisão. Não gera APK.

```sh
python3 -B tools/play-lab/promocao-android/init-adaptativo/preparar.py . "$DESTINO"
```

Execute a pasta preparada em uma máquina autorizada com JDK 17, SDK Android 35 e cache Gradle do aplicativo. A compilação usa o Kotlin 2.0.21 e os JARs locais da Media3 1.8.0. Também lê a anotação de compilação de `annotation-experimental`. Não resolve dependências pela rede. O cenário abre apenas HTTP em `127.0.0.1` e portas efêmeras.

```sh
cd "$DESTINO"
bash executar.sh
python3 -B conferir.py resultados
```

O último comando é independente de Gradle, Kotlin, JDK e do SDK. O verificador precisa de Python 3, dos dois JSON de procedência e dos três CSV do ensaio. Os hashes dos arquivos da bancada local são conferidos quando esses arquivos estiverem presentes ao lado do verificador.

## O que entra

- O trecho de `OrigemPlayer` de K é extraído de `NvPlayer.kt`, com visibilidade ajustada para o laboratório. As verificações de rede e cancelamento, os indicadores da ficha e a ordem de publicação das fábricas vêm do mesmo código. O alocador de vídeo é simulado sem pressão de memória.
- Entram também `LivePlaylistDataSource`, `HttpPreparo`, `ParaleloDataSource`, `MediaHttpBudget` e as dependências de transporte de K. O desvio entre arquivos locais e HTTP de `DefaultDataSource` é dispensado, pois todos os endereços são HTTP.
- O cliente é o `DefaultHttpDataSource` da Media3. Nos casos de reprodução, `DefaultExtractorInput` consome os bytes. Dois controles por formato leem o `DataSource` diretamente. Os adaptadores do Android são os da bancada `mkv-4k/ab`.
- Cada URI de inicialização entrega os mesmos 828 bytes determinísticos, com ou sem faixa explícita. O corpo mede o contrato de transporte. A bancada não interpreta os bytes como um MP4, não executa o agendador de faixas do ExoPlayer e não mede quadro renderizado, áudio ou frequência de incidentes em TVs.

## Matriz

A bateria reúne 84 casos. As respostas são aquecidas, frias ou adotadas antes dos cabeçalhos, antes da primeira leitura, na metade, a um byte do fim ou depois do último byte, antes da consulta de EOF. A última janela força a condição de fronteira. O controle também abre exatamente no EOF com a implementação HTTP da Media3 e com a cadeia de reprodução.

As extensões `.mp4` e `.m4s` são testadas com comprimento não especificado e com janela fixa de 828 bytes iniciada na posição 19. O segundo caso tem sentinelas fora da faixa. Nos testes de truncamento, a origem anuncia o tamanho inteiro e fecha o corpo na metade. Os controles de cancelamento ativam a marca de descarte do preparo antes de uma nova leitura. As listas sintéticas VOD de HLS e DASH conferem o caminho de leitura interna de manifestos.

Há três controles adicionais com duas trilhas sob a mesma reserva de preparo. O segundo pedido ocorre após fechar o primeiro, com ambos sobrepostos antes do Play ou com sobreposição após a adoção. O laboratório registra a recusa e o resultado de `HttpPreparo.adotar()`. Ele não inicia um segundo player ao receber uma recusa.

## Interpretação

- `eventos.csv` registra bytes entregues, hash do prefixo, limites, resultado de leitura, classe da exceção, código HTTP propagado, atividades dos ouvintes e vagas após o fechamento.
- `http.csv` registra faixas e respostas. A coluna `oferta` é o corpo que o servidor tentou escrever. A leitura útil é verificada separadamente.
- `sobreposicao.csv` informa disponibilidade e adoção para duas trilhas. A concorrência entre pedidos é imposta pelo teste.
- `origem.json` e `dependencias.json` identificam a revisão, o leitor, a bancada e os artefatos usados.

O verificador acusa divergências de conteúdo, faixa, sequência, contagem de GETs e liberação de reservas. Um erro propagado e um EOF absorvido após 416 têm registros distintos. O verificador documenta o comportamento de K, inclusive respostas de erro. Uma execução válida não significa que todos os pedidos terminaram em sucesso.

## Controle opcional com o extrator de fMP4

O comando a seguir exige o FFmpeg instalado localmente, com suporte a H.264 por libx264 e AAC. Gera em pasta temporária um vídeo preto de 64 por 64 pixels e uma faixa de silêncio estéreo. Os contêineres têm duração de 250 ms. O teste separa as caixas `ftyp` e `moov` antes de `moof` e `mdat`, verifica os codecs e usa somente os bytes de inicialização.

```sh
bash executar-extrator.sh
python3 -B conferir.py resultados --extrator
```

São 40 casos com o `FragmentedMp4Extractor` da Media3 1.8.0. O extrator determina quanto ler e se consulta a origem depois de consumir o objeto. O evento de adoção é injetado ao abrir a resposta, após a primeira leitura positiva, depois da última entrega de bytes ou após o retorno normal do extrator. Um grupo permanece sem adoção. O controle usa extensões e faixas equivalentes em duas trilhas reais. O leitor não força uma divisão das leituras do extrator.

Se a cadeia devolver HTTP 416, o ensaio mede duas ações adicionais. A primeira usa o mesmo extrator e a subfaixa na exata posição lógica do erro. A segunda volta ao início com um novo extrator, verificando o formato e o hash de todos os bytes relidos. São tentativas explícitas do laboratório. Não reproduzem a política automática de recuperação do player completo.

Os artefatos adicionais são `init.json`, `extrator.csv` e `http_extrator.csv`. O campo `gets` é o total na primeira tentativa, `acumulado` inclui a tentativa de subfaixa quando ela ocorre e `total_gets` inclui também a reabertura desde o início. A soma dos bytes dos eventos de transferência deve corresponder ao total lido nas tentativas. A validação offline usa os hashes dos objetos e não depende dos binários gerados.

## Resultado da referência K

Os 84 casos somaram 99 GETs. Dos sete pedidos que receberam HTTP 416, três voltaram ao leitor como fim de arquivo e quatro registraram uma exceção. Três das exceções aconteceram durante o Play no instante exato entre a última entrega de bytes e a consulta de EOF de um `.mp4` de comprimento aberto. A quarta foi o controle de abertura fria na posição final. Os 20 cancelamentos terminaram sem GET adicional. Nos 12 fechamentos antecipados, o leitor obteve no máximo 414 de 828 bytes. Houve oito EOFs curtos e quatro erros de entrada ou saída.

A segunda trilha simultânea antes do Play foi recusada com `InterruptedIOException`. Fechar a primeira ou promover a reprodução antes de abrir a segunda permitiu os dois pedidos. Todas as reservas foram devolvidas nos três cenários, inclusive na recusa.

Os 40 casos fMP4 produziram 38 EOFs normais e duas exceções 416. As duas ocorreram após a entrega de todo o init aberto em `.mp4`. O extrator pediu mais oito bytes. A promoção abriu uma faixa a partir de 769 para o AVC e de 728 para o AAC. O servidor recusou as duas. Repetir a mesma posição voltou a gerar HTTP 416. A tentativa explícita desde o início recuperou cada objeto com o mesmo SHA-256. Essas ações adicionais somam quatro GETs além dos 50 da execução inicial. Os controles na mesma janela com `.m4s` e com tamanho explícito obtiveram EOF após uma única requisição.

Na referência K o servidor enviou `video/mp4` nas duas trilhas. O [ensaio A/B](fim/README.md) repete o caso de áudio com `audio/mp4`, verifica a correção do último byte e cobre também respostas 206 incompletas.
