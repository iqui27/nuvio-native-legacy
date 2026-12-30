# HTTP/1.1, HTTP/2 e HTTP/3 no início da leitura

**O próximo teste útil é medir se o player reaproveita uma conexão já aberta para a mesma origem.** Na VM, reutilizar a conexão reduziu o tempo até o primeiro byte nos 720 pares das duas rodadas registradas. O tempo de entrega da faixa inteira caiu em 703 pares. As medianas da economia por protocolo, tamanho e rodada ficaram entre 4,22 e 5,01 ms até o primeiro byte e entre 4,47 e 6,81 ms até o fim da faixa.

O ensaio cobriu HTTPS em loopback com CPU compartilhada. Faltam latência de acesso, perdas, decodificação e exibição para estimar o efeito no clique até a imagem. Os resultados mantêm aberta a escolha do protocolo por plataforma. Nenhuma configuração do aplicativo mudou.

## Resultados de 30/12/2026

Cada célula mostra a primeira rodada e a réplica, em milissegundos, com 60 pares por rodada. TTFB é o tempo até o primeiro byte da resposta, que pode pertencer ao cabeçalho. O total vai até o fim da transferência. A última coluna traz a mediana das diferenças dentro de cada par, calculada antes de arredondar.

| Faixa | HTTP | TTFB frio p50 | TTFB reuso p50 | Total frio p50 | Total reuso p50 | Economia total pareada p50 |
|---|---|---:|---:|---:|---:|---:|
| 64 KiB | 1.1 | 4,92 / 4,98 | 0,57 / 0,45 | 5,13 / 5,24 | 0,76 / 0,63 | 4,47 / 4,51 |
| 64 KiB | 2 | 5,20 / 5,23 | 0,64 / 0,70 | 5,51 / 5,58 | 1,04 / 1,03 | 4,53 / 4,58 |
| 64 KiB | 3 | 5,82 / 6,01 | 1,10 / 0,96 | 7,44 / 7,54 | 1,60 / 1,56 | 5,63 / 6,03 |
| 1 MiB | 1.1 | 5,90 / 5,83 | 1,50 / 1,51 | 7,90 / 7,80 | 3,29 / 3,30 | 4,58 / 4,57 |
| 1 MiB | 2 | 5,49 / 5,53 | 1,22 / 0,86 | 9,17 / 9,09 | 4,59 / 4,48 | 4,60 / 4,75 |
| 1 MiB | 3 | 5,85 / 5,93 | 1,22 / 1,23 | 20,10 / 19,14 | 12,19 / 14,45 | 6,81 / 6,69 |

Para separar o efeito de protocolo, comparamos versões **no mesmo bloco, tamanho e estado da conexão**. A tabela mostra o tempo extra de HTTP/3 diante de HTTP/2 na entrega da faixa inteira, em ms. Os resultados a seguir foram pareados por bloco.

| Faixa | Estado | Extra p50 na rodada 1 | Extra p50 na réplica | HTTP/3 terminou antes |
|---|---|---:|---:|---:|
| 64 KiB | Frio | 1,98 | 1,93 | 5/120 |
| 64 KiB | Reuso | 0,55 | 0,49 | 22/120 |
| 1 MiB | Frio | 10,60 | 10,12 | 0/120 |
| 1 MiB | Reuso | 7,83 | 9,55 | 0/120 |

Em 1 MiB com reuso, o p95 total de HTTP/3 chegou a 34,10 e 39,22 ms. Em HTTP/2 foi 6,50 e 5,79 ms. O cliente e o servidor dividem CPU na mesma VM. O custo de processar QUIC e UDP, o escalonamento e as implementações entram no tempo medido. A rede não recebeu atraso nem perda artificiais. Esse cenário não prevê o desempenho de HTTP/3 em Wi-Fi ou em uma CDN.

O [controle original](../transport.py) foi executado sem alterações com o mesmo curl e Caddy. Seus [18 GETs frios de 64 KiB](controle-original.json) deram TTFB mediano de 6,071 ms em HTTP/1.1, 6,087 em HTTP/2 e 5,925 em HTTP/3. São só seis observações por versão, com outro roteiro de aquecimento e negociação. As comparações pareadas usam exclusivamente as duas rodadas acima.

## Como a medição funciona

- O [coletor](medir.py) cria uma origem local com dois arquivos sintéticos. Cada arquivo tem três partes iguais preenchidas por A, B e C. A unidade mede 65.536 ou 1.048.576 bytes. O Caddy recebe uma pasta temporária própria, com [instalação da raiz desativada](https://caddyserver.com/docs/caddyfile/options#skip-install-trust). O curl valida o certificado pela raiz temporária.
- Cada trio inicia um novo processo curl. O primeiro GET pede a parte B em conexão fria. O segundo repete B na mesma conexão para controlar o efeito do conteúdo. O terceiro pede C nessa conexão para verificar a próxima faixa. Ler C detecta a entrega indevida do bloco anterior. Os três pedidos são sequenciais.
- O cliente usa TLS 1.3, desativa o cache de sessão TLS, ignora proxies e exige o protocolo escolhido. No HTTP/3, [`--http3-only`](https://curl.se/docs/manpage.html#--http3-only) impede a troca automática por TCP. A versão negociada e a linha de resposta devem corresponder ao protocolo solicitado em cada GET.
- O [relatório do curl](https://curl.se/docs/manpage.html#--write-out) deve indicar `num_connects` de 1, 0 e 0, com o mesmo `conn_id` dentro do trio. O número bruto fica na memória. São obrigatórios status 206, ausência de redirecionamento, intervalo exato em `Content-Range`, comprimento correto e igualdade byte a byte. Qualquer divergência interrompe a coleta.
- Antes de medir, seis trios aquecem o servidor e os dois arquivos. A conexão fria tem um cliente novo diante de uma origem já aquecida. Cada rodada percorre 60 blocos de seis trios, alternando as seis permutações dos protocolos e a ordem dos tamanhos. Cada combinação ocupa cada posição dez vezes. As operações de um trio mantêm a ordem necessária para o reuso. Assim, a economia inclui efeitos da ordem do pedido e do estado do cliente.
- As [amostras](amostras.csv) e a [réplica](replica/amostras.csv) contêm 1.080 respostas cada. Os [resultados](resumo.json) e a [repetição](replica/resumo.json) incluem também a faixa seguinte. O p95 usa a 57ª medida em ordem crescente entre 60. Nos JSONs, uma economia positiva favorece o reuso ou o protocolo de destino. Cada diferença entre protocolos é calculada subtraindo o tempo do destino do tempo de origem.
- Na [rodada 1](carga.json) e na [réplica](replica/carga.json), a VM de 16 vCPUs teve ocupação de 96,37% e 96,95%. Cliente e servidor usaram afinidade com duas vCPUs compartilhadas, ocupadas em 97,76% e 97,04%. O cálculo desconta ociosidade e espera por E/S dos contadores de CPU do Linux. O tempo de CPU dos processos cobre a execução completa, inclusive aquecimento e validação. Os tempos de transferência vêm do curl.

## Conferir sem rede

A partir da raiz do repositório, com Python 3.10 ou posterior e apenas a biblioteca padrão.

```sh
python3 -B -E tools/play-lab/transporte/test_transporte.py
python3 -B -E tools/play-lab/transporte/conferir.py
```

Os 11 testes sintéticos cobrem versão incorreta, status, faixa, corpo, reuso, TLS, tempos, contagens e integridade dos dados. A conferência recompõe os dois resumos a partir dos CSVs e verifica as medianas do controle. A validação dos bytes, certificados e identificadores de conexão ocorre durante a coleta. Esses dados transitórios são descartados.

## Repetir com uma origem local

Use um curl com HTTP2 e HTTP3 no mesmo executável e suporte a `conn_id`, além de Caddy 2 com TLS interno e HTTP/3. O coletor cria a pasta de saída, que precisa estar livre. Os endereços de teste são fixos no loopback.

```sh
curl -q --version
pasta=$(mktemp -d)
python3 -B -E tools/play-lab/transporte/medir.py "$pasta/rodada"
python3 -B -E tools/play-lab/transporte/conferir.py "$pasta/rodada"
```

A VM usou Ubuntu ARM64, Python 3.14.4, Caddy 2.6.2-14 e curl 8.24.0 com OpenSSL 3.5.5, nghttp2 1.68.0, ngtcp2 1.16.0 e nghttp3 1.12.0. O curl disponível no sistema não trazia HTTP/3. A compilação temporária usou o [código do curl](https://curl.se/download.html) com a [assinatura oficial conferida](https://curl.se/docs/verify.html). Caddy e dependências de QUIC foram extraídos de pacotes Ubuntu em diretório privado após conferir os [SHA-256](dependencias.sha256) com o índice do APT. O laboratório não instala pacotes ou certificados no sistema.

Na coleta, o Linux executou as ferramentas em namespace descartável, com apenas a interface de loopback, sem rota externa e com diretório temporário em memória. Nesse ambiente, [medir_linux.py](medir_linux.py) reproduz a coleta com a contabilidade de CPU. Execute o comando abaixo dentro de um namespace assim preparado, com duas vCPUs disponíveis e os executáveis no `PATH`.

```sh
pasta=$(mktemp -d)
taskset -c 8,9 python3 -B -E tools/play-lab/transporte/medir_linux.py "$pasta/rodada"
python3 -B -E tools/play-lab/transporte/conferir.py "$pasta/rodada"
```

Os índices 8 e 9 são os usados na bancada. Ajuste-os à afinidade disponível. Uma execução adicional de validação do roteiro Linux em prioridade reduzida passou em 1.080 GETs. Nela, o reuso antecipou o primeiro byte em 359/360 pares e o fim da faixa em 351/360. Essa verificação ficou fora das duas rodadas tabuladas.
