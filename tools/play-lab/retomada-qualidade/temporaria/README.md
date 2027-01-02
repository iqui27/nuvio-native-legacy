# Retomada de filme depois de erro em 4K

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

**Experimento reprovado para distribuição.** Só promover uma 4K cuja verificação já terminou evita espera nova, mas não recuperou a resolução na abertura normal de Continuar. A [variante com espera](espera150/README.md) atrasou a reserva e prejudicou a recuperação de um link vencido. Nenhum dos dois experimentos foi ativado no produto.

## O que a versão atual sabe

A [linha de base](../README.md) mostra que a URL salva em `fontevolta.txt` não distingue escolha manual e automática. O registro separado de grupo é um veto útil quando existe. A ausência dele é insuficiente para inferir uma escolha automática. Também não basta ler `fonteVODAutomatica`, que algumas rotas de recuperação podem ativar.

Na cópia descartável, [procedencia.patch](procedencia.patch) acrescenta uma marca só depois de um resultado automático `FJOB_ADDON` conferido e entregue, vinculado à sessão do perfil, título, URL, geração do pedido e lista. O gravador do player revalida o vínculo ao guardar a fonte. O leitor trata registros anteriores como origem desconhecida. Uma escolha manual ou uma troca de URL desarma o vínculo.

1. Uma escolha automática 2160p salva com sucesso recebe a marca 1.
2. A URL guardada falha **no player antes de progresso**. Ela coincide com a URL que o player informa e com a fonte guardada daquele pedido. Uma sonda 404 isolada não basta.
3. O mesmo pedido recupera uma 1080p equivalente com o worker automático. Se o vídeo abriu e o player a salva sob a mesma identidade, a nova entrada recebe a marca 2. A URL continua disponível como reserva.
4. Só na próxima abertura do cartão de Continuar, uma marca 2 admite usar a 4K que já venceu a seleção e a conferência. Sem essa prova, a reserva segue pelo atalho. Não se espera uma sonda, nem se inicia consulta nova para promovê-la.

O recorte admite filmes MP4 diretos, Equilíbrio ou Qualidade máxima, sem preferência manual, áudio externo ou serviço prioritário. Exige o mesmo provedor, edição explícita, nome completo salvo o token de resolução, idioma, codec, áudio, canais e faixa dinâmica informados. Esses metadados reduzem ambiguidade, mas não provam sincronia ou identidade de conteúdo. Uma nova lista, outro perfil ou ausência da URL original no backend podem impedir o vínculo. Com a busca de fontes ainda em curso no toque real, a alternativa pode nem estar disponível.

## O que ocorreu

Em 30/12/2026, a IBM ARM64 produziu três [tabelas](resultados.csv) idênticas com 44 casos cada, 22 por prioridade, usando a mesma base de produção de `ab9c35b66`. O controle de 18 casos anteriores e o teste original de séries `tests/fontepref_auto.c` passaram sem mudar as expectativas.

| Condição na retomada | Resultado nas duas prioridades |
| --- | --- |
| Padrão, mesmo com lista já populada | 1080p. Sem preparo iniciado |
| Preparo ligado, pedido no mesmo ciclo | 1080p. A verificação ainda rodava |
| Ciclo extra injetado, 4K pronta e equivalente | 2160p. Uma entrega |
| 4K indisponível, marcada, vencida, edição, idioma, canais, faixa dinâmica ou dados insuficientes | 1080p |
| Link antigo, preferência manual, só a sonda falhou, perfil ou lista invalidados | 1080p |
| A 4K promovida dá erro antes de começar | Volta à 1080p. O callback de retomada recebe 120 s |
| Próximo processo depois desse erro | 1080p. A 4K falha está excluída |

O caminho do cartão vincula o pedido e já pede reprodução em `src/app.c` perto da linha 12935. O roteador chama `prepararAoAbrir` antes de consumir o pedido no mesmo ciclo, perto de 10546. Os padrões de preparo e pré-carga estão desligados em `src/ajustes_ux_padrao.inc`. Mesmo com preparo ligado, só o ciclo adicional antes do pedido deixou o resultado utilizável no teste. A rotina que espera o worker nesse caso existe **no teste**, fora do toque medido.

A marca de fonte morta da cópia que não abriu pode durar seis horas em `src/fontesmortas.c`. Trocar só o parâmetro volátil da mesma rota não torna a cópia elegível. Isso protege contra repetição de falhas, mas um erro transitório também pode adiar o retorno à 4K. A bancada não altera essa regra.

## Onde já há preparo autorizado

Quando a pessoa habilita preparo ou pré-carga e permanece na ficha, a verificação pode terminar antes de Play. `preparoAtivo`, `preparoVale` e `prepararAoAbrir` em `src/app.c` nas linhas 3698, 3733 e 4015 delimitam esse caminho. O Play da ficha já consome o resultado. O cartão imediato de filme com reuso do link ignora o preparo na linha 10754 e tenta a fonte guardada na linha 10829. Nesse fluxo não há intervalo natural garantido. Usar apenas um resultado existente, autorizado, conferido e equivalente, se houver, evita iniciar outra consulta. Na ausência dele, manter o link salvo e sua verificação. Não interpretar aquecimento de conexão como validação de vídeo.

## Conferência offline dos resultados

Na raiz do repositório, estes comandos não compilam, não acessam a rede e não aplicam alterações

```sh
dir=tools/play-lab/retomada-qualidade/temporaria
python3 -B "$dir/verificar.py"
git apply --check --whitespace=error "$dir/procedencia.patch"
python3 -B "$dir/espera150/resumir.py" "$dir/espera150/resultados.csv"
```

O verificador confere os 18 registros originais, os 44 deste roteiro, os 380 da comparação de tempos e os quatro da reserva vencida. É uma auditoria dos registros existentes. Uma nova medição requer o roteiro de laboratório.

## Como reproduzir na VM

Usar Linux com Bash, Bubblewrap com isolamento de rede, GCC, patch, Python 3, pkg-config e dependências do teste base. No diretório da cópia privada de fontes e testes, sem credenciais ou dados pessoais, executar

```sh
LAB_TEMPORARIA=1 REPETICOES=3 NJOBS=2 bash tools/play-lab/retomada-qualidade/temporaria/executar.sh
```

O script monta as entradas somente para leitura, aplica o patch em uma cópia em memória e a descarta ao sair. [roteador.c](roteador.c) exercita ficha, vínculo do cartão, roteador, conferência, worker, recuperação e persistência. [casos.py](casos.py) separa as aberturas em processos com estado local e respostas HTTP de loopback. Conta, lista síncrona e backend de vídeo são simulados. Não mede imagem, bitrate, seeks reais ou sessões de TV. Nada aqui estabelece se outra 4K estava disponível na TCL.

No CSV, `origem` é a marca lida antes de tocar, `ciclo_extra` é a injeção de tempo antes do pedido, `preparo_antes` informa a altura preparada ou zero e `marca_4k` registra exclusão da candidata por erro. `retomada_s=0` significa que o callback específico de recuperação não foi acionado, sem inferência de que o vídeo começou no início.
