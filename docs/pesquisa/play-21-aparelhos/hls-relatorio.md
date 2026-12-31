# Cancelar a leitura HLS quando a imagem da origem chega

O pedido de reserva dos add-ons podia iniciar uma leitura de playlist depois que o player avisava que a fonte original já estava tocando. A correção revalida o cancelamento em `stream_falha_verificar_pedido` imediatamente antes de chamar `playlistVazia`. O VOD sem a política de add-ons já tinha a verificação correspondente.

## Resultado com a mesma lista e as mesmas respostas

Em todas as linhas houve uma chamada a `rede_url_final_tipo`. A contagem da tabela abrange exclusivamente leituras posteriores via `rede_baixar_st`.

| Rota | Momento da imagem | GET antes | GET depois | GET depois com ASan/UBSan | Resultado final |
| --- | --- | --- | --- | --- | --- |
| VOD | Durante a resolução da URL | 0 | 0 | 0 | Origem mantida |
| VOD | Ainda sem imagem | 1 | 1 | 1 | Reserva válida entregue |
| Add-ons | Durante a resolução da URL | 1 | 0 | 0 | Origem mantida |
| Add-ons | Ainda sem imagem | 1 | 1 | 1 | Reserva válida entregue |

Na base, a asserção de `leiturasPlaylist == hlsValida` falhou somente em `addons hls_imagem`, após uma leitura com prazo de 8 s. Os testes controlam o momento do cancelamento com uma barreira durante a resolução da URL. Nos casos de sucesso, o conteúdo da resposta contém um segmento HLS válido. Nos controles MP4, qualquer GET da playlist aborta a execução.

**Limite da medição** — o prazo de 8 s foi registrado no parâmetro da chamada. Não se mediu atraso real do servidor nem o tempo até o primeiro quadro em TV. A verificação evita iniciar o GET se a UI já cancelou a reserva. Uma requisição iniciada antes do cancelamento ainda pode terminar.

## Execuções na IBM em 30/12/2026

| Versão | Script em tests/ | Modo | Passaram | Compilação e execução |
| --- | --- | --- | --- | --- |
| antes | troca_fonte_app.sh | normal | 15/16 | 15,314 s |
| depois | troca_fonte_app.sh | normal | 16/16 | 15,039 s |
| depois | troca_fonte_app.sh | asan_ubsan | 16/16 | 33,228 s |
| depois | fontesmortas_orcamento.sh | normal | 3/3 | 12,433 s |
| depois | fontesmortas_orcamento.sh | asan_ubsan | 3/3 | 28,379 s |

As doze combinações anteriores de MP4 passaram em todas as execuções da matriz. O arquivo `hls-casos.csv` inclui apenas as quatro combinações novas por condição. No caso vermelho, a asserção interrompe a execução antes de publicar o índice final. Cada processo usou relógio, player e rede simulados, com a fila, o worker, as políticas e as validações reais.

## Reprodução

Em Linux ARM64, GCC 15.2.0, SDL2 2.32.10, pkg-config, Python 3, Bash, pthreads, libm e suporte a ASan/UBSan. A compilação e as execuções ocorreram em ambiente isolado sem rede e com dois núcleos disponíveis.

```bash
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
export UBSAN_OPTIONS=halt_on_error=1
bash tests/troca_fonte_app.sh
SANITIZE=1 bash tests/troca_fonte_app.sh
bash tests/fontesmortas_orcamento.sh
SANITIZE=1 bash tests/fontesmortas_orcamento.sh
```

A versão anterior combina a base `379398f3f` com os mesmos novos testes. A versão corrigida corresponde ao commit `8607a675d`. O único arquivo que variou entre os dois ensaios foi `src/streams.c`, com uma linha extra. A lista abaixo registra o SHA-256 dos arquivos envolvidos.

```text
antes   ccf3f4f52923615c93e681caa7d74622a80362d2ee2ca32c36a9fff02fa41d00  src/streams.c
ambos   6ba6619910b70027a47b9823596df558d1ae111078dbb28d8346104e72d5b649  tests/troca_fonte_app.c
ambos   17ca1836c2ac9008481a840eceb0e3fe03d3c3fefbedc767490688bb26a125b1  tests/troca_fonte_app.sh
ambos   c73d01afa551be26cefb4e57b4af7e8b046ec9de323f184680f3ba6c323122bd  tests/fontesmortas_orcamento.c
ambos   d6d21ec7eb2318f5752b2215a86def223b01d384233cfaa263e2f5a8bb7f80b1  tests/fontesmortas_orcamento.sh
ambos   728337d4f0e1061612bf902744c358daceb0241f732eda3dcef1e1495ad67867  tests/fontesmortas.c
ambos   21b2cf99beb14531d3e3ac595ca8d9790acb217b348523ead50dfb610048e5fd  src/app.c
depois  fdc59845a7e6aa71221528ce968fff2fd9fd742275947a6831b1d7aa0ad169ca  src/streams.c
ambos   c662a2cd3d9d8a847044445b9d23348c8c5e39d876b3c440363615992d2704db  src/streams.h
```
