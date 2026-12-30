# Android TV · abrir um MKV durante o preparo da ficha

O Play pode chegar antes da resposta, entre duas leituras ou durante a busca do índice do MKV. Uma mesma estratégia teve resultados opostos nessas três janelas. A revisão `8bd42225d` conserva os bytes da leitura que a ficha já iniciou. Se o Play já chegou antes da primeira leitura do pedido progressivo padrão, ela transfere o trabalho ao leitor de reprodução. Quando a ficha abriu o índice antes do Play, informa o tamanho validado para limitar a faixa seguinte.

## O pedido que o aplicativo realmente faz

O [controle com o pedido progressivo](../pedido-real/README.md) mostrou que o [protótipo M](../prefixo/README.md) nunca entrava na condição de reaproveitamento com o `DataSpec` do Media3 1.8.0. Mesmo um VOD local recebe o campo `Icy-MetaData: 1` e as flags 6. O [adaptador](pedido.py) aplica esse pedido aos três leitores apenas na bancada descartável e verifica a presença do campo no primeiro GET de preparo. O extrator e o cliente HTTP são os da biblioteca.

As tabelas usam A (`354509832`) para os controles, B (`4f737ec9a`) para a referência e a letra M para a revisão avaliada em cada arquivo. Os arquivos descrevem revisões diferentes. As letras não representam os APKs do ensaio da TCL. A origem local usa o mesmo MKV lógico de 5.490.455.272 bytes, com 2.497 bytes de índice a partir de 5.490.452.775. O início do primeiro quadro-chave tem 94.447 bytes, PTS zero e SHA-256 `696aebe535e1f07f045e2aeb108f00c291688878c78f699c6ad2182c2e911b2b`. O teste termina ao obter a amostra comprimida. Não há decodificação nem exibição.

| Arquivo | Leitor no braço M | Testes da JVM | Tentativas com amostra | Rejeições esperadas |
|---|---|---:|---:|---|
| [abertura.csv](abertura.csv) | `2df47e742` | 127/127 | 168/174 | Duas por braço em A, B e M |
| [cauda.csv](cauda.csv) | `86a002a87` | 131/131 | 178/182 | Duas em A e duas em B |
| [ficha.csv](ficha.csv) | `8bd42225d` | 136/136 | 186/190 | Duas em A e duas em B |

O controle adverso devolve o fim da faixa solicitada mesmo que ele exceda o arquivo. As rejeições ocorreram quando a adoção coincidiu com o GET do índice. Com o tamanho confirmado, o pedido seguinte termina no último byte válido. Continua obrigatório rejeitar o intervalo se o servidor mudar o tamanho. Os [testes específicos](IntegradoTest.kt) verificam respostas parciais, leitura interrompida, mudança de rede e de endereço, além da transferência durante uma leitura.

## Por que a solução mudou

A primeira revisão tratou o cabeçalho real do Media3. Com o clique durante a abertura e 650 ms por GET, a primeira amostra chegou em 1.659,62 ms contra 2.302,42 ms. Mas a adoção do índice ainda falhou no caso de controle. A revisão seguinte resolveu essa falha. Com o mesmo atraso, foram 1.646,56 ms contra 2.306,20 ms.

O ensaio `semCorpoInicial` expôs o custo dessa versão. O servidor demora 50 ms por GET. Ele envia os cabeçalhos do 200 e retém o primeiro byte por mais 700 ms, enquanto atende as faixas 206 prontamente. Na revisão `86a002a87`, esperar a leitura serial após o clique custou 847,60 ms contra 203,78 ms em B. A diferença foi de 643,82 ms. Por isso, a revisão seguinte deixou de iniciar essa leitura em resposta ao Play no pedido progressivo padrão.

## A revisão da ficha

Nas 190 tentativas com o leitor R (`8bd42225d` no braço M), 186 entregaram a mesma amostra. As 90 tentativas de R passaram. As quatro rejeições previstas ficaram em A e B. As medianas abaixo medem o clique até a amostra, não a imagem na tela.

| Momento do clique | GET | B | R | GETs em B e R |
|---|---:|---:|---:|---:|
| Sem preparo | 200 ms | 627,98 ms | 627,17 ms | 3 e 3 |
| Abertura em andamento | 200 ms | 724,99 ms | 729,71 ms | 4 e 4 |
| Abertura em andamento | 650 ms | 2.306,04 ms | 2.315,91 ms | 4 e 4 |
| Logo depois de ler os 4 bytes | 200 ms | 637,03 ms | 423,28 ms | 4 e 3 |
| Logo depois de ler os 4 bytes | 650 ms | 1.977,12 ms | 1.325,25 ms | 4 e 3 |
| Índice em andamento | 200 ms | 526,03 ms | 522,87 ms | 4 e 4 |
| Abertura com pausa inicial de 700 ms | 50 ms | 211,24 ms | 209,64 ms | 4 e 4 |

**O ganho de 651,87 ms depende de um instante muito específico.** Na bancada, os casos `indice` e `retorno` permitem observar a distância natural entre a primeira leitura e o primeiro salto. Em 16 amostras normais por lado, as medianas de `cab_fim_ns - cab_primeira_ns` foram 0,231 ms em B e 0,220 ms em R. Este intervalo já inclui a interpretação do cabeçalho na JVM. Não estima a duração da própria leitura bloqueada antes de o primeiro byte chegar, nem sua frequência no aparelho. Para quem clica antes do primeiro dado, R preservou o número de pedidos de B. O caso com pausa inicial não repetiu a espera adicional de 644 ms.

O [ajuste local](../../../../../src/ajustes.c) de pré-carregar vídeo vem desligado e ainda depende da rede permitida. O [preparo da ficha](../../../../../src/player.c) respeita essa autorização. O ensaio simula uma ficha elegível no leitor extraído, sem percorrer perfil, UI ou JNI. Não mede alcance na configuração padrão e não ativa tráfego de vídeo ao navegar.

## Aplicação e limites

- [OrigemPlayer](../../../../../android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt) marca a ficha que começa em zero, sem ponto fracionário, cache ou próximo episódio. A própria primeira leitura pode trazer até 4.096 bytes de uma só vez. Não há repetição para preencher o bloco. O cliente entregará primeiro os quatro bytes solicitados ou a resposta menor que recebeu. A origem original pode entregar o restante. Para compartilhar com a reprodução exige assinatura EBML, mesma rede e adoção elegível.
- [HttpPreparo](../../../../../android/app/src/main/java/space/nuvio/nativelegacy/HttpPreparo.kt) limita o caminho novo a arquivo direto `.mkv`, GET sem corpo, sem chave, sem origem deslocada e sem fim imposto. O pedido padrão só é elegível com os dois sinalizadores e o campo ICY exato. Exige URL completa inalterada, tamanho, resposta HTTP e representação verificáveis. Rejeita conteúdo comprimido, resposta ICY e `Vary` com asterisco ou dependência de `Icy-MetaData`. O caminho anterior de pedidos sem cabeçalhos continua separado e pode efetuar a leitura serial após o clique.
- No índice, a promoção só pode transmitir o comprimento de um 206 coerente que comece no byte 1.048.576 ou após ele e termine com até 1 MiB restante. A continuação reabre no primeiro byte lógico pendente. O valor conhecido não permite ignorar a validação do próximo GET.
- O teste de quatro bytes com clique imediato depois da leitura força a ordem com uma barreira. A incidência natural desse intervalo é desconhecida. Uma leitura já bloqueada antes do clique também pode demorar. A correção não cancela essa leitura em andamento.
- O carregamento antecipado pode contabilizar até 4.092 bytes adicionais se o usuário sair da ficha. Nesta mídia, o extrator salta após 760 bytes. Quando vieram 4.096 na primeira leitura, 3.336 foram contados novamente na volta ao bloco de vídeo. O servidor e o contador de transferências medem volumes diferentes. A contagem de GETs inclui o preparo antes da tecla.
- Nenhum cenário mede a escolha de idioma, o áudio, o HDR ou o tempo de tela. Os [arquivos com índice frontal](../remux/integrado/README.md) pertencem à primeira revisão de abertura. Não se deve somar os ganhos ou aplicá-los à versão posterior.

## Como repetir

Para validar os CSV sem compilar, execute nesta pasta com Python 3 e as verificações `assert` ativas.

```sh
python3 -B ../prefixo/analise.py abertura.csv --somente-abertura
python3 -B ../prefixo/analise.py cauda.csv --integrado
python3 -B ../prefixo/analise.py ficha.csv --ficha
```

Para repetir a medição, a etapa de preparação usa o histórico local e exporta apenas o necessário para a bancada. Execute os comandos na raiz do repositório e use um destino novo. As revisões anteriores podem ser preparadas com os identificadores da tabela.

```sh
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/integrado/preparar.sh "$pasta/lab" 8bd42225d
```

No host de ensaio com as [dependências do extrator](../README.md), dentro do diretório preparado, rode em série.

```sh
bash executar.sh testes
bash executar.sh ficha.csv
```

Os ensaios normais alternam BMMB e MBBM. Os de fim inválido usam ABM e MBA. As medianas de cada célula vêm de quatro repetições por versão nos ensaios normais. Os controles de falha têm duas por versão. Os campos de tempo são relativos ao clique, em nanossegundos. Instantes negativos precedem o clique. Os grupos e a ordem são conferidos por [analise.py](../prefixo/analise.py).
