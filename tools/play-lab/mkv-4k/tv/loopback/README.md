# Comparação de leitores HTTP dentro do app

Este controle usa o AVC 4K sintético do ensaio offline em todas as tentativas.
O aplicativo `space.nuvio.playlab.ab301226` tem versão 4 e uma única atividade
`.LabActivity`. Não recebe URL, credencial ou outro parâmetro de reprodução.
A assinatura temporária é própria deste build. Não há chave de produção.

## Pergunta e desenho

Mantemos o mesmo servidor de faixas, arquivo físico de 68.302.716 bytes,
SurfaceView, Media3 1.8.0 e áudio AAC estéreo silencioso. Cada OK inicia uma
sessão de 33 segundos contados após o primeiro quadro ou encerra por erro,
perda da atividade ou 20 segundos sem quadro. O player começa do zero a cada
ensaio e não avança sem um novo OK. A ordem se repete em blocos de seis.

| Sessão | Caso | Caminho de leitura |
| --- | --- | --- |
| 1 e 6 | `default_loop` | DefaultHttpDataSource, extrator e política de erros padrão |
| 2 e 5 | `before_loop` | ParaleloDataSource de `2a9862df6` |
| 3 e 4 | `fixed_loop` | ParaleloDataSource de `e6163cf8a` |

Ambos os leitores Nuvio usam ExtratoresSemRange e PoliticaErroParalelo.
O servidor aceita faixas válidas, limita o fim ao último byte e não injeta
atrasos. Cada leitor define suas próprias faixas. O pedido inicial padrão
usa `Range: bytes=0-` para receber 206 mesmo no início do arquivo. O servidor
responde com `Connection: close` e `Cache-Control: no-store` em todos os casos.
O custo de abrir conexões e montar cada faixa faz parte do resultado.

## Correção do controle Android

Na versão 3, `LocalOnly.select` exigia o URI completo da mídia durante a
seleção do proxy. O leitor padrão enviou zero solicitações no primeiro ensaio
da TCL, com uma exceção nessa verificação. A JVM usada no teste anterior
consultava o URI completo e não reproduzia o bloqueio.

No código público do Android, [Address](https://android.googlesource.com/platform/prebuilts/fullsdk/sources/%2B/refs/heads/androidx-constraintlayout-release/android-35/com/android/okhttp/Address.java#61) cria
o endereço usando esquema, host e porta. O construtor de [HttpUrl](https://android.googlesource.com/platform/prebuilts/fullsdk/sources/%2B/refs/heads/androidx-constraintlayout-release/android-35/com/android/okhttp/HttpUrl.java#684)
usa o caminho padrão `/`. O [RouteSelector](https://android.googlesource.com/platform/prebuilts/fullsdk/sources/%2B/refs/heads/androidx-constraintlayout-release/android-35/com/android/okhttp/internal/http/RouteSelector.java#67)
usa esse endereço para [consultar o proxy](https://android.googlesource.com/platform/prebuilts/fullsdk/sources/%2B/refs/heads/androidx-constraintlayout-release/android-35/com/android/okhttp/internal/http/RouteSelector.java#127).
Isso permite testar a falha sem registrar a URL ou o segredo da sessão.

Na versão 4, o seletor aceita a origem sem caminho, a raiz `/` ou o caminho
exato `/avc.mkv`. Todos exigem HTTP, o IPv4 literal `127.0.0.1` e a porta
efêmera da sessão ativa. A verificação recusa parâmetros, fragmento,
credenciais e autoridades não canônicas. A resposta sempre força conexão
direta. A camada de mídia e o servidor continuam a exigir `/avc.mkv`.
Os testes exercitam separadamente as três representações de URI, as recusas
do seletor e do servidor e uma credencial de sessão já encerrada.

## Como reproduzir

Em uma cópia descartável da receita e fora do Git, prepare só os fontes
autorizados do leitor no host que contém as revisões.

```bash
umask 077
bash prepare-readers.sh /caminho/do/repositorio
```

Esse script cria `before/`, `fixed/`, `common/` e `readers.sha256`.
Na cópia de compilação privada, use JDK 17, Android SDK 35 e Build Tools
35.0.0, Python 3, FFprobe e o cache local de Gradle 8.9, AGP 8.7.3, Kotlin
2.0.21 e Media3 1.8.0. O Gradle opera em modo offline. A receita não instala,
desinstala ou aciona nenhum aparelho.

```bash
bash package.sh /caminho/PlayLab-4k-local-release.apk
bash smoke.sh
```

O script extrai somente `assets/avc.mkv` do APK anterior. Valida o SHA-256
do arquivo e os hashes de todos os pacotes de áudio e vídeo antes de compilar.
O verificador também confere a identidade, as permissões, o alinhamento,
a assinatura e o conteúdo sem compressão ZIP do APK final. A chave efêmera
é descartada. O APK assinado muda de hash a cada assinatura.

Se o APK offline já foi removido, use uma cópia nova da receita preparada e
execute os comandos abaixo. A reprodução foi verificada com FFmpeg 9.0.2,
libx264 e o mesmo gerador de mídia da bancada offline.

```bash
bash package.sh --recreate
bash smoke.sh
```

O gerador Matroska atribui identificadores aleatórios ao segmento e às
faixas. Na recriação, o script restaura somente esses identificadores e
suas duas referências de tags nos primeiros 2 KiB. Ele recusa qualquer
variação do SHA-256 de referência, inclusive nas amostras e no índice.
O vídeo é AVC High 5.1, 3840 × 2160 a 24 fps, SDR BT.709, 48 segundos.

## Isolamento

A única permissão solicitada é INTERNET, necessária para o socket local.
O manifesto nega HTTP por padrão. O único domínio liberado para HTTP é
`127.0.0.1`, sem subdomínios. A porta é efêmera, com vínculo explícito a esse
IPv4. O servidor só existe durante a sessão e aceita o caminho fixo do AVC
por GET de endereço local, com Host exato e um segredo de sessão renovado
a cada OK. Nunca devolve redirect. Endereços externos, proxies do sistema,
caminhos alternativos, cabeçalhos duplicados, corpos de requisição e
credenciais de outra sessão são recusados. O cliente não processa Intent.
Não há encaminhamento de portas, servidor fora do processo ou ADB reverse.

O teste JVM usa as classes compiladas da variante release, os leitores reais
e um arquivo local no lugar do AssetFileDescriptor do Android. As APIs
auxiliares de Android têm substitutos mínimos em `stubs.sh`.
A verificação cobre leitura integral com SHA-256 e comparação byte a byte,
últimos 2.497 bytes, faixa intermediária de 17.953 bytes, limites e recusas,
encerramento do servidor e rejeição de credencial anterior.

## Leitura dos resultados

A tag `PlayLab4K` registra os mesmos eventos e contadores do ensaio offline.
Há seis eventos `window` a cada 5 segundos depois do primeiro quadro,
até 30 segundos, e `finish` aos 33. As medidas são cumulativas até o instante
da amostra, antes de liberar o player. Uma janela sem erro no servidor
não garante por si só que o vídeo tenha sido apresentado.

| Campo extra | Interpretação |
| --- | --- |
| `bytes` | Corpo escrito no socket, sem os cabeçalhos HTTP |
| `read_bytes` | Bytes entregues pelo DataSource ao extrator |
| `requests` | Solicitações recebidas pelo servidor |
| `errors` | Falhas no servidor ou ao iniciá-lo |
| `rejected` | Solicitações negadas, inclusive faixas inválidas |
| `aborted` | Interrupções de socket, possíveis também ao saltar para o índice |
| `range206`, `full200` | Respostas parciais e integrais iniciadas |
| `proxy_root` | Consultas do seletor à origem sem caminho ou à raiz |
| `proxy_file` | Consultas do seletor ao endereço completo da mídia |
| `proxy_denied` | Consultas recusadas por escopo ou por sessão inativa |

Os leitores Nuvio usam conexão direta explícita. Neles, zero consultas ao
seletor é esperado. No controle padrão, `proxy_root` positivo confirma a
consulta à origem no aparelho. As medidas do seletor não representam faixas
solicitadas ao servidor.

Bytes enviados a mais podem representar antecipação, nova leitura ou
cancelamento. Em caso de queda de quadros, compare as diferenças entre
janelas de `media_ms`, `buffer_ms`, `rendered`, `dropped`, `drop_input`,
`offset_us` e `offset_n`. Observe também pausas, aquecimento e a carga
externa. Os testes do servidor na JVM não medem o compositor da TV.

O arquivo físico da bancada offline e deste ensaio é o mesmo. O ensaio
remoto de 5.490.455.272 bytes também mudava a posição do índice, o caminho de
transporte e, em algumas rotas, a política de resposta Range. Uma melhora
aqui não atribui sozinha o problema anterior ao encaminhamento ADB.
Para medir esse efeito isoladamente, repita depois com o mesmo arquivo
físico e o mesmo comportamento do servidor, variando apenas o transporte.
