# MKV 4K com índice nos últimos 2.497 bytes

O ensaio investiga o que acontece antes de a primeira amostra chegar ao decoder.
A aplicação Android tenta ler 1 MiB de um arquivo quando restam 2.497 bytes.
Alguns servidores devolvem os bytes corretos e repetem no `Content-Range` o fim
maior que o arquivo. O leitor precisa limitar o pedido quando conhece o tamanho
e manter a validação estrita das respostas.

Para passar da extração na JVM à imagem no aparelho, veja o [protocolo para a
TV](tv/README.md). O APK independente exige autorização própria. O controle
com o arquivo físico mantém as mesmas amostras de vídeo e áudio.

## Como repetir

Requer Git com as revisões do ensaio na máquina de preparação. A máquina de
execução precisa de Bash, Python 3, FFmpeg com libx264 e FFprobe, JDK 17, SDK
Android 35 e cache Gradle do projeto. O script lê os artefatos locais de
Media3 1.8.0, Kotlin 2.0.21 e OkHttp 4.12.0. Os nomes completos estão em
[`ab/core.sh`](ab/core.sh). Defina `JAVA_HOME`, `ANDROID_HOME` e
`GRADLE_USER_HOME` se estiverem fora dos caminhos padrão. O ensaio foi validado
no macOS arm64.

Na raiz do repositório, prepare o conjunto de arquivos.
Escolha uma pasta de saída nova fora do checkout e uma revisão que contenha o
reparo das três rotas.

```bash
ensaio=tools/play-lab/mkv-4k
destino=$(mktemp -d)/ab
bash "$ensaio/ab/preparar.sh" "$PWD" "$destino" e6163cf8a
```

O diretório preparado contém os fontes do leitor, as dependências Kotlin
comuns e os testes. Ele pode ser usado em outro host autorizado, sem Git, perfil,
assinatura Android ou segredos. Na máquina de execução, dentro desse diretório,
rode o comando abaixo.

```bash
bash validar.sh
```

O comando cria uma amostra local se ela ainda não existir, valida sua
estrutura e a decodificação FFmpeg, compila os leitores originais e executa
os ensaios JVM. Os servidores de teste escutam só em `127.0.0.1`, usam portas
efêmeras e encerram ao final. A pasta de saída recebe `source.mkv`, classes,
links para o cache de dependências e `results/`. Mantenha esses arquivos
fora do Git. O CSV agregado não inclui horários nem endereços.

## O que é medido

- A amostra contém 48 segundos de padrão sintético AVC 3840 × 2160, 24 fps,
  SDR BT.709, com AAC-LC estéreo silencioso a 48 kHz. O vídeo físico ocupa
  cerca de 65 MiB. Seis blocos `Void` virtuais antes de `Cues` simulam uma
  mídia de 5.490.455.272 bytes. Os 48 pontos do índice original permanecem
  nos 2.497 bytes finais, a partir de 5.490.452.775.
- `verify.py` valida o índice, os bytes de mídia, os dois quadros iniciais
  decodificados e um quadro após busca de 17,25 s contra o arquivo local.
- `Reader` usa o `ParaleloDataSource.Factory` produtivo com
  `HttpURLConnection`. Compara byte a byte 9 MiB iniciais e a leitura
  aberta do índice com uma referência OkHttp limitada ao último byte.
  Cada combinação tem uma sessão isolada e dois pares de sessões paralelas.
- `Matroska` usa `MatroskaExtractor`, `DefaultExtractorInput` e
  `DataSpec` reais. O extrator decide os saltos. O teste exige o acesso
  ao índice, a volta ao início da mídia, a posição de busca de 17,25 s,
  as faixas AVC 4K e AAC e os hashes das primeiras amostras comprimidas.
  São cinco sessões independentes por combinação.
- `Invalid` altera em um byte o início, o fim, o corpo ou o tamanho total.
  Nestes oito testes, o êxito consiste em recusar a resposta inválida.
- Os testes JVM usam substitutos mínimos apenas para tipos de suporte do
  Android, como `Uri`, relógio e log, e deixam o diagnóstico opcional de
  áudio desligado. Não medem o tempo até a TV mostrar uma imagem, a taxa
  do provedor, HDR, reprodução de áudio ou escolhas do usuário.

## Resultados verificados

| Leitor | 9 MiB e índice | Extração MKV | Rejeições corretas |
| --- | ---: | ---: | ---: |
| `before` · `2a9862df6` | 15/30 | 15/30 | 6/8 |
| `after` · `792cadd57` | 20/30 | 20/30 | 6/8 |
| `fixed` · `e6163cf8a` | 30/30 | 30/30 | 8/8 |

Os resultados por combinação estão em [resultados.csv](resultados.csv).
`clip` limita o fim da resposta ao último byte. `echo` repete o fim solicitado.
`start` redireciona de 127.0.0.1 para localhost, `direct` usa uma URL direta e
`same` troca o caminho por um 302 no mesmo host.

A versão inicial falhou nas três rotas de `echo`. A intermediária resolveu
só a troca de host. Ambas aceitaram um tamanho total um byte menor na origem
direta. O leitor corrigido enviou o fim 5.490.455.271 nas três rotas e recusou
os quatro defeitos simulados. Todas as extrações válidas devolveram os mesmos
hashes de AVC e AAC na mesma rodada. A amostra é gerada localmente e seus
hashes podem mudar entre versões do codificador.

Essa reprodução demonstra o mecanismo de falha que produz o intervalo
5.490.452.775–5.491.501.350. A resposta HTTP original do provedor externo
não foi registrada, portanto o teste não identifica a causa daquele incidente
com certeza.
