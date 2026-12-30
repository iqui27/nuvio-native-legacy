# Próximo episódio e Continuar

Em `f919974d9`, os 276 cenários passaram tanto com a regra de fontes do Linux quanto com a regra LG habilitada no Linux. O player recebeu E2 em 144 cenários, sempre após uma única resolução de E2. Em 120 casos a lista abriu como previsto. Nos 12 controles de cancelamento ou fim de série, ninguém pediu vídeo e a lista permaneceu fechada. O teste mede a decisão até a chamada do player. A imagem e a latência na TV exigem outra medição.

| Fontes do produto | Falhas | E1 ou E3 entregues | E2 entregue | Lista aberta | Sem vídeo ou lista |
| --- | ---: | ---: | ---: | ---: | ---: |
| `aa40147a8` | 140 | 132 | 64 | 76 | 4 |
| `248038363` | 80 | 0 | 120 | 144 | 12 |
| `909d5dbda` | 0 | 0 | 144 | 120 | 12 |
| `53c159803` | 0 | 0 | 144 | 120 | 12 |
| `f919974d9` com LG desativada | 0 | 0 | 144 | 120 | 12 |
| `f919974d9` com LG ativada | 0 | 0 | 144 | 120 | 12 |

A coluna de falhas conta casos que violaram pelo menos uma asserção. Pode haver uma entrega correta após uma sugestão de grupo errada.

- Na base `aa40147a8`, o player indicava T1E2 quando a URL entregue era de E1 em 72 casos e de E3 em 60. Cada uma dessas entregas teve uma resolução do próprio arquivo. Em Próximo, 48 ocorreram sem E2 na lista (24 de cada vizinho) e 72 com E2 mais adiante (36 de cada). Na Home, outras 12 entregaram E1. Os oito pedidos pendentes que sobreviveram à troca de perfil ou invalidação da sessão resultaram em quatro entregas de E2 e quatro aberturas de lista indevidas.
- Em `248038363`, a verificação já impedia resolver e entregar os vizinhos. Ainda havia 80 sugestões de grupo de outro episódio. Em 32 o E2 não estava presente. Em 24 o automático encontrou E2 antes da primeira sonda. Nos outros 24, com escolha manual e prioridade Equilíbrio, o Próximo abriu a lista mesmo com E2 do mesmo grupo disponível. O caso mínimo é `proximo 1 0 12 0 0`.
- Em `909d5dbda` esses 24 pedidos passaram a tocar E2 e as demais 252 decisões de vídeo e lista ficaram iguais. As três rodadas posteriores repetiram as 276 linhas de observação byte a byte.

O [resumo](resumo.csv) traz o SHA-256 de cada série de linhas `PROX`, em ordem de execução, com quebra LF e sem incluir o total. A coluna `dados` aponta para a revisão da [tabela de casos](casos.csv) com aquele conteúdo. Assim, as quatro séries idênticas compartilham as mesmas 276 linhas.

## Cobertura e conferência

A [tabela completa](casos.csv) separa revisão, cenário e opções de cada execução. `manual` liga a escolha manual de fontes, `guardada` guarda a escolha de E1 com `fontepref_guardar` e `politica` ativa a recuperação por provedor. `prioridade` 0 significa Equilíbrio e 3 significa Do add-on. Em `ordem`, 132 oferece E1 e E3 antes de E2. Cada execução usa um processo e um diretório de dados novos.

- 240 pedidos de Próximo a partir de E1. São as 15 listas ordenadas não vazias de E1, E2 e E3, com e sem memória, com e sem recuperação, nas duas prioridades e nos dois modos. Há 64 listas sem E2. Com a escolha manual, só o Próximo que casa com o grupo em Equilíbrio pode pular a lista. Em Do add-on, a escolha manual continua abrindo a lista.
- 24 pedidos da Home. O cartão indica E1 terminado, E2 com 35% assistido ou E1 terminado com lista de episódios que chega depois do toque. Cada cenário cruza os dois modos, a memória e a recuperação. A escolha manual na Home abre a lista.
- 12 controles sem reprodução. Troca do perfil 1 para 2 durante a espera, sessão invalidada no mesmo perfil ou último episódio já terminado. A bancada usa a geração real de `perfis.c` e marca a sessão como conhecida na tela para testar a validade do pedido sem reabrir a conta. A ficha pode consultar o catálogo. Resolver arquivo, abrir o player ou exibir a lista de fontes seria falha.

`perfil` identifica o perfil ao final. `buscas_player` e `buscas_ficha` contam chamadas do app ao add-on com e sem player aberto. `temporada` e `episodio` registram o pedido do player. `consultas_grupo` conta a consulta ao grupo, desativada em Do add-on. `grupo` registra o episódio escolhido pela chamada real de `fontepref_binge_tocando` no fluxo de Próximo. Zero indica ausência de correspondência ou outro fluxo. `sondas`, `primeira` e `ultima` registram quantas vezes o serviço foi solicitado e os episódios dessas tentativas. `video` identifica o arquivo entregue a `video_tocar` e `folha` indica se a lista de fontes abriu. O campo `resultado` inclui a escolha de grupo, mesmo se o automático corrigiu o episódio antes da sonda.

## Reprodução offline

Em Linux, com Bash, Bubblewrap, Python 3, GCC, pkg-config, SDL2, SDL2_image, SDL2_ttf, zlib e GLESv2. O comando da matriz cria um namespace com apenas loopback e exige asserções ativas. A conferência do CSV dispensa compilação e depende só de Python 3.

```sh
bash tests/play_proximo_isolado.sh
python3 tools/play-lab/proximo-episodio/conferir.py
```

A matriz usa `tests/app_next_manual.c` como controle inicial, com o atualizador de avisos inativo. São 277 processos, incluindo esse controle. O comando falha se qualquer execução falhar. Para ativar a política LG na compilação Linux, inclua `-DNV_STREAMS_LG=1` nas opções de compilação de `streams.c`. Para comparar revisões, use os mesmos dois arquivos `tests/play_proximo_isolado.c` e `.sh` em cópias separadas das respectivas fontes.

## Escopo da simulação

Os arquivos pertencem a um único pacote, com o mesmo provedor, grupo e identificação de 2160p WEB-DL HEVC, sem bitrate declarado. Os nomes trazem S01E01, S01E02 e S01E03 e os índices de arquivo são 6, 7 e 8. O serviço simulado aceitaria qualquer índice. A regra do aplicativo precisa recusar os vizinhos antes de resolver o endereço.

O roteador, o catálogo, os perfis, a preferência, a escolha de fonte, a fila, a verificação e o player são do produto. A bancada fornece o gesto da Home, estado de login, catálogo sintético, respostas do add-on, serviços de resolução e ausência de avisos, marcadores e legendas externas. O Próximo parte da transição fria sem resultado preparado. A observação termina na entrega da URL, sem decodificação, imagem, prova de bitrate real ou medição de latência em televisores.

## Controles independentes

Em 30/12/2026, na IBM ARM64 com GCC 15.2.0 e SDL 2.32.10, o shell e o C originais de `tests/app_next_manual` passaram também fora da matriz, com avisos ativos. Foram nove mensagens PASS e saída zero em `248038363`, `909d5dbda`, `53c159803` e nas duas variantes de `f919974d9`. A compilação de referência guardou objetos para as repetições. A bancada recompilou as unidades afetadas e os testes que incluem `app.c`. O modo `--isolado --rodar` do shell executou os binários em namespace privado, com apenas loopback. Na versão final foram recompilados `fontepref.c`, `streams.c`, `player.c` e os testes com `-DNV_STREAMS_LG=0` ou `-DNV_STREAMS_LG=1`. A variante com a política LG usa o mesmo processo Linux e o mesmo catálogo de MKVs. Não há comparação MKV contra MP4 nesta série.

O primeiro lote final com LG desativada devolveu sucesso nos 277 processos, mas só foram coletadas 275 linhas de observação. Esse lote foi descartado. A repetição integral, sem mudar o teste, produziu as 276 linhas esperadas. Para comparar novas saídas, exija 276 linhas individuais e o total do controle separado.

Os fontes originais de `tests/cinemab_lista.c` e `tests/cinemab_episodio.c` passaram em `248038363` e `909d5dbda`. A fileira abriu em S3E7, avançou a S3E8 e continuou em S3E8 após retornar. Naquelas revisões, `tests/detail21.c:159` falhou ao esperar três botões. Uma captura independente do mesmo estado devolveu quatro ações na vitrine, na ordem principal, lista, nota e mais (0, 1, 12, 10). É a linha construída por `heroSpecLinha` em `src/detail.c`. Esses três controles de navegação usaram a ligação Linux do núcleo sem `main.c` nem `detail.c`, que o teste inclui diretamente. Nenhuma asserção original foi modificada.
