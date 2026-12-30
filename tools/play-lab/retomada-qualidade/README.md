# Qualidade ao retomar um filme

**A retomada automática pode ficar em 1080p mesmo com uma 4K apta na lista.** Na revisão `ab9c35b66`, o atalho entregou o último link salvo antes de consultar a ordenação. Isso ocorreu em Equilíbrio e em Qualidade máxima. Sem o link, os mesmos dois candidatos levaram à escolha de 2160p.

O caso mais completo do [CSV](resultados.csv) começa em `token`. A sonda do endereço 4K antigo recebe HTTP 404. O teste sinaliza também uma falha do player antes de haver progresso. A marca de falha vale para o endereço renovado que difere só pelo token. Com uma candidata restante, o verificador escolhe 1080p. O teste simula reprodução com sucesso e saída aos 120 segundos. O player salva o link de 1080p.

Em `apos_token`, outro processo abre os mesmos dados. Agora há uma cópia 4K com outro caminho, aceita pelo seletor. As duas cópias estão aptas e a maior pontuação é de 2160p. O atalho retoma em 1080p sem iniciar o verificador de candidatos. A preferência manual desse título está vazia.

## Controles

Foram cinco rodadas de 18 cenários, somando 90 pedidos de filme. O roteiro comparou os cinco arquivos CSV byte a byte. Todos coincidiram. A tabela resume os dois modos de prioridade, que deram os mesmos resultados. O teste de séries foi executado à parte.

| Caso | Condição | URL entregue |
| --- | --- | --- |
| `normal` | Play do detalhe, sem link | 2160p |
| `continuar` | Continuar, sem link | 2160p |
| `guardada` | Continuar, último link de 1080p sem preferência manual | 1080p |
| `manual` | Mesmo link e preferência explícita pela cópia de 1080p | 1080p |
| `manual_sem_link` | Preferência explícita mantida, link removido dos dados de teste | 1080p |
| `falha` | HTTP 404 e erro do player na URL antiga, outra 4K em caminho diferente | 2160p |
| `sonda` | Só a sonda recebe 404, a 4K renovada tem o mesmo caminho | 2160p |
| `token` | Também há erro do player, a 4K renovada tem o mesmo caminho | 1080p |
| `apos_token` | Novo processo depois de `token`, agora com outra 4K apta | 1080p |

O cabeçalho `aptas_apos` conta as candidatas aceitas ao final. `ranking_apos` é a altura apontada por `stream_automatico()` sem aplicar a preferência. `worker` indica se o aplicativo executou `FJOB_ADDON` e `entregas` conta as URLs não vazias enviadas ao player, incluindo o link vencido. `url_final_p` identifica a última URL pelo valor de altura da fonte.

## O que foi exercitado

- **Roteador.** O [teste C](../../../tests/play_volta_qualidade.c) injeta o pedido da interface e registra as URLs recebidas por `player_definir_fonte`. O laço `app_atualizar` é o da aplicação. Em [app.c](../../../src/app.c#L10751), Continuar com reutilização ativa dispensa o preparo. [O atalho](../../../src/app.c#L2589) confere alvo, conta, perfil, validade, filtros e marca de falha. Ele não compara resolução com a lista.
- **Verificação.** O código de [recuo](../../../src/app.c#L2694) usa os sinais do player e a sonda real. [A identidade da fonte](../../../src/fontesmortas.c#L29) ignora o campo volátil `token`. A falha apenas da sonda não cria a marca. Nas seleções com verificador, o teste confere o índice, a URL, o resultado `FA_OK` e que a geração da lista continuou a mesma.
- **Persistência.** A [rotina de saída](../../../src/player.c#L5197) recebe os sinais simulados de uma sessão interrompida. O teste chama `lembrarFonte()` diretamente. O [registro do link](../../../src/fontevolta.c#L101) é idêntico para a mesma URL com e sem escolha explícita, desconsiderando apenas o instante de emissão. A [preferência manual](../../../src/app.c#L9130) fica em outro arquivo e foi registrada por `fontepref_guardar()` no controle. Ela registra a escolha do título. O link salvo não traz um campo que identifique a origem daquela reprodução.
- **Séries.** O [teste original](../../../tests/fontepref_auto.c#L185) passou com a expectativa existente de que o grupo 1080p já reproduzido preceda a 4K. Essa memória automática de grupo [só é escrita para episódios](../../../src/app.c#L5594).

## Reprodução

A execução usou Linux ARM64 na VM IBM, em 30/12/2026. O [roteiro](../../../tests/play_volta_qualidade.sh) precisa de Bash, Bubblewrap, Python 3, compilador C, pkg-config, SDL2, SDL2_image, SDL2_ttf, GLESv2, EGL e zlib. O servidor e os testes rodam numa rede isolada com apenas a interface local. Cada grupo usa dados temporários próprios.

```sh
NJOBS=3 REPETICOES=5 bash tests/play_volta_qualidade.sh
```

A lista é sintética e já estava carregada antes do pedido. As duas fontes têm o mesmo provedor, edição de cinema, MP4, HEVC, WEB-DL, indicação de português e DDP 5.1, sem marcas HDR ou DV. O [servidor](simular.py) responde a sondas com cabeçalhos e bytes de teste. A medição termina na entrega da URL. Não há arquivo de vídeo real, decodificação ou medição do primeiro quadro. A falha do player é um sinal simulado. O resultado demonstra um caminho possível no código compartilhado. Os dados não identificam quais alternativas chegaram à TCL.
