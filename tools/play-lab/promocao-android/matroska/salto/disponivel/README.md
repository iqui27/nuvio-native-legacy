# O corpo da resposta inicial já está disponível?

**V recuou nas dez oportunidades.** O [CSV](disponivel.csv) contém 20 sessões e 96 marcos, com 36 buscas corretas. Nenhum dos dois lados perdeu bytes ou alterou os hashes de vídeo. A reabertura permitiu que as duas ocorrências de encerramento precoce em V completassem as 24 amostras, mas nenhum caso poupou um GET. O recuo ainda pode gastar mais tráfego por deixar a primeira resposta aberta até a volta de Cues.

| Caso | Bytes disponíveis em V | 1ª amostra N → V em ms | Escritos no socket N → V |
| --- | ---: | ---: | ---: |
| Normal, 0 ms | 15.616 a 32.000 | 8,99 → 9,15 | 115.640 → 132.024 |
| Normal, 200 ms | 392.448 | 628,90 → 633,95 | 115.640 → 492.472 |
| Normal, 650 ms | 392.448 | 1.979,23 → 1.976,16 | 115.640 → 492.472 |
| Pausa após 96 KiB, 200 ms | 97.536 | 636,99 → 632,03 | 115.640 → 197.560 |
| Truncado, 0 ms | 3.328 | 8,90 → 7,31 | 103.352 → 103.352 |

O cabeçalho havia consumido 768 bytes. Faltavam 1.047.808 para completar a resposta. Mesmo após 650 ms, o máximo informado foi de 392.448 bytes. Esses números dependem da janela de transporte e do cliente HTTP deste host. O tamanho pequeno da série serve para testar o critério de entrada. Diferenças de poucos milissegundos não indicam benefício. SHA-256 do CSV de 30/12/2026 `39999f0d5b5ff0ee50a1b75eed9fcfd50c3c0d746c55141b1a1826febc970fef`.

Controle de admissão para o [experimento de salto](../README.md). O leitor N reabre a fonte ao voltar do índice. A variante V só reutiliza a conexão anterior se, no instante do retorno, uma chamada a `InputStream.available()` indicar pelo menos todos os bytes restantes da sonda de 1 MiB validada em HTTP 206. O extrator deve estar antes do disparo de 128 KiB do leitor paralelo. Os dois limites vêm do leitor R. Nenhuma posição do arquivo de teste é usada na decisão. A ligação com a conexão ocorre pelo `TransferListener` e por um acessor criado somente na cópia descartável do código do leitor.

A consulta acontece uma vez. Não há espera, leitura adicional, alocação de corpo ou abertura de nova conexão para decidir. Uma leitura de disponibilidade pode ficar abaixo da capacidade real do transporte. A condição é uma hipótese conservadora da bancada. Ela não comprova a integridade do conteúdo ou o comportamento da rede no futuro.

A sequência NVVN usa dois pares por caso para avaliar se a condição chega a ocorrer. O índice fica no fim. A série avalia 0, 200 e 650 ms por GET, pausa de 700 ms após 96 KiB com 200 ms por GET e encerramento após 4 KiB. O extrator, os três saltos explícitos nos casos normais e as demais métricas seguem o protocolo de N/S. `esperados` é o tamanho ainda necessário para completar a primeira faixa, `disponiveis` registra a única consulta e `copiados` é zero. `janela_ns` mede o intervalo do primeiro salto até o retorno à posição anterior. `consulta_ns` mede somente a decisão. Valores -1 indicam que a consulta não foi feita ou falhou.

## Reprodução

Prepare a pasta a partir da raiz do projeto e execute no mesmo host e com os mesmos [pré-requisitos de N/S](../README.md). O script [instrumentar.py](instrumentar.py) verifica o SHA-256 dos arquivos de entrada antes de aplicar os pontos de observação na pasta recém-extraída.

```bash
umask 077
pasta=$(mktemp -d)
bash tools/play-lab/promocao-android/matroska/salto/disponivel/preparar.sh "$pasta/lab"
cd "$pasta/lab"
bash executar.sh --verificar
bash executar.sh disponivel.csv
python3 -B analise_criterio.py disponivel.csv
```

No checkout, com a pasta `salto/` como diretório atual, o CSV existente pode ser revalidado sem JVM ou instalação de pacotes.

```bash
python3 -B disponivel/analise_criterio.py disponivel/disponivel.csv
```
