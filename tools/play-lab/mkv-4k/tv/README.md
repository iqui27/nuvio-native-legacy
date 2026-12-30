# Reprodução do APK exclusivo de bancada 4K

Este diretório contém o projeto, o assinador descartável e o coletor. Use-o em
uma máquina de testes com JDK 17, Android SDK 35, Build Tools 35.0.0 e o cache
Gradle 8.9, AGP 8.7.3, Kotlin 2.0.21 e Media3 1.8.0 já usados no projeto.

Prepare uma pasta privada com os leitores da bancada pelo [roteiro da JVM](../README.md)
e execute a validação. Na máquina de testes, copie `apk/`, `sign.py` e
`coletar.py` para a raiz dessa pasta. Rode os comandos abaixo nessa raiz.

```bash
export JAVA_HOME=/opt/homebrew/opt/openjdk@17
export ANDROID_HOME="$HOME/Library/Android/sdk"
export PATH="$JAVA_HOME/bin:/opt/homebrew/bin:/usr/local/bin:$PATH"
bash apk/build-lab.sh fixed
python3 -B sign.py
```

O APK `PlayLab-4k-release.apk` tem identificador
`space.nuvio.playlab.ab301226`. O script cria uma chave efêmera, verifica a
assinatura e exclui a chave. Uma nova execução usa uma assinatura diferente.
O projeto não instala nem remove aplicativos. O coletor envia OK ao laboratório
após verificar o identificador, o resumo SHA-256 do APK, o processo,
o foco, a ordem e a disponibilidade da porta. Confirme o aparelho reservado
e a autorização para esse APK antes de prosseguir.

O aplicativo só acessa o servidor sintético de loopback na porta 48572. Não
recebe URLs de fora. O volume do player é zero e a amostra tem áudio
silencioso. A validação exige que esse APK de teste esteja autorizado no
aparelho e o servidor local encaminhado na mesma porta. Os estados aparecem
no log `PlayLab4K`. Um toque em OK por sessão inicia o ExoPlayer do zero e
mede o tempo a partir de `KeyEvent.eventTime`. O primeiro quadro informado
pelo player e a apresentação de uma imagem na tela são sinais distintos.

O ciclo usa os leitores de `2a9862df6` (A) e `e6163cf8a` (G). O código de A
é recompilado com o pacote Kotlin alterado para coexistir no mesmo APK. O
código de G mantém o pacote original. Ambos usam a mesma restrição de
destinos em `novaConexao`, a mesma política de retry do leitor e o player
Media3 de configuração padrão. O ciclo se repete após a 12ª tentativa.

| Passo | Leitor | Resposta | Rota |
| ---: | --- | --- | --- |
| 1 | A | clip | start |
| 2 | G | clip | start |
| 3 | A | echo | start |
| 4 | G | echo | start |
| 5 | G | echo | direct |
| 6 | A | echo | direct |
| 7 | G | clip | start |
| 8 | A | clip | start |
| 9 | G | echo | start |
| 10 | A | echo | start |
| 11 | A | echo | direct |
| 12 | G | echo | direct |

O corte de segurança termina a tentativa sem quadro após 20 segundos.
Quando há imagem, a janela é de 4,6 segundos após o primeiro quadro, ou
33 segundos no passo 12. Um erro encerra a tentativa. O ensaio exclui
a ficha, o login, os add-ons, a pré-carga e o buffer personalizado do
aplicativo de produção.

## Coleta na TV

Com o laboratório já aberto, confira o SHA-256 do APK instalado, o número
da próxima tentativa na tela e o serial do ADB. O processo do coletor abre
o servidor de teste em loopback e usa `adb reverse --no-rebind`. A porta
48572 precisa estar livre no aparelho e no host. O coletor só remove um
encaminhamento se o criou nessa sessão e ele ainda aponta para a mesma porta.
Em caso de desconexão confira `adb -s "$serial" reverse --list` antes de repetir.

```bash
umask 077
saida=$(mktemp -d)
sha=$(shasum -a 256 PlayLab-4k-release.apk | cut -d' ' -f1)
python3 -B coletar.py --serial "$serial" --hash "$sha" --first 1 --last 12 > "$saida/serie1.jsonl"
python3 -B coletar.py --serial "$serial" --hash "$sha" --first 13 --last 24 > "$saida/serie2.jsonl"
python3 -B coletar.py --serial "$serial" --hash "$sha" --first 25 --last 36 --no-poll-long > "$saida/serie3.jsonl"
python3 -B coletar.py --serial "$serial" --hash "$sha" --first 37 --last 48 --original > "$saida/serie4.jsonl"
```

Cada linha contém um evento. `log.event=frame` indica o aviso do player.
`first_ms` na linha de resumo de cada tentativa contém até 14 apresentações
da superfície de vídeo a partir da tecla. Confira `first_count` abaixo de
120. Uma lista vazia não prova ausência de imagem. O registro pode chegar
tarde ou a leitura pode ter sido desligada. `--no-poll-long` omite apenas
a sondagem do compositor nas tentativas longas. Confira também a posição,
os quadros entregues e descartados, as pausas e o formato em `log`.
O tempo do compositor não inclui a latência física do painel.

`--original` serve `source.mkv` com tamanho real e respostas corretas inclusive
nas rotas chamadas `echo`. A etiqueta do APK corresponde ao caminho pedido.
O modo do servidor indica a resposta efetiva. Este controle mede o custo da
mesma mídia sem os blocos virtuais. Uma resposta HTTP pode terminar depois
do fim da tentativa. Não some bytes por tentativa pela ordem dos eventos.

O ensaio usa áudio silencioso. Não demonstra áudio audível nem desempenho de HDR.
Rode `python3 -B tools/play-lab/mkv-4k/tv/test_coletar.py` na raiz do
repositório para testar margens, ordem e controle de foco sem aparelho.

## Controle sem rede

A [segunda variante](offline/README.md) incorpora as quatro mídias ao APK.
Ela usa o mesmo identificador exclusivo, uma assinatura descartável distinta e
nenhuma permissão de rede. O coletor não cria servidor ou encaminhamento no
modo `--offline`. Cada tentativa mede 33 segundos após o aviso do player.

Com essa variante aberta e a sessão em 1, execute na pasta deste documento.
Os blocos extremos deixam a camada de vídeo sem consulta. As duas passagens
internas a consultam. Cada condição aparece nas duas ordens com e sem consulta.

```bash
umask 077
saida=$(mktemp -d)
sha=$(shasum -a 256 offline/PlayLab-4k-local-release.apk | cut -d' ' -f1)
python3 -B coletar.py --offline --serial "$serial" --hash "$sha" --first 1 --last 4 --no-poll-long > "$saida/a.jsonl"
python3 -B coletar.py --offline --serial "$serial" --hash "$sha" --first 5 --last 12 > "$saida/b.jsonl"
python3 -B coletar.py --offline --serial "$serial" --hash "$sha" --first 13 --last 16 --no-poll-long > "$saida/c.jsonl"
python3 -B tabela_local.py "$saida"/{a,b,c}.jsonl > "$saida/medidas.csv"
python3 -B test_tabela_local.py
```

Confira o estado `idle` entre blocos. Um bloco interrompido precisa ser
identificado e investigado separadamente. A tabela recusa blocos incompletos,
IDs repetidos e janelas faltantes numa amostra marcada como concluída.
Os campos de apresentação e quantidade de marcas valem para a tentativa
inteira. Leia-os uma vez em `sec=fim`. Os contadores das sete linhas são
acumulados. Somar as linhas duplicaria os mesmos quadros.

## Controle HTTP na própria TV

A [terceira variante](loopback/README.md) mantém o arquivo AVC da segunda,
agora com um servidor interno de intervalos. Ela testa o leitor do Media3,
o anterior e o corrigido. A consulta da camada vale para os seis vídeos.
O servidor recebe apenas tráfego interno da sessão. Não é preciso encaminhar portas.

```bash
umask 077
saida=$(mktemp -d)
sha=$(shasum -a 256 loopback/PlayLab-4k-loop-release.apk | cut -d' ' -f1)
python3 -B coletar.py --loopback --serial "$serial" --hash "$sha" > "$saida/http.jsonl"
python3 -B tabela_local.py --loopback "$saida/http.jsonl" > "$saida/http.csv"
```
