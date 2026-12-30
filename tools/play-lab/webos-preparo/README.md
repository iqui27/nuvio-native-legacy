# webOS · Reaproveitamento da verificação da ficha

**Conclusão na base `ef7fcceee`**. O resultado existente é insuficiente para pular a leitura nativa. O ensaio mede a hipótese de substituir o único pedido de uma verificação já autorizada. A utilização requer prova prévia de que o recurso permanece imutável. O código atual dessa rota não expõe essa garantia.

## Fluxo atual

- [app.c](../../../src/app.c#L4015) exige a opção de preparo e uma escolha automática. Enquanto a lista está parcial, [a ficha só classifica localmente](../../../src/app.c#L3964). Sem pedido de preparação autorizado, o orçamento continua em zero. A [pré-carga de vídeo](../../../src/app.c#L3751) é específica do Android.
- Na lista completa, algumas fontes diretas passam por [resolverUrlStatus](../../../src/streams.c#L2419). [A sonda de URL](../../../src/rede.c#L4021) limita o GET a 0–63 e descarta os bytes. Informa endereço, MIME e status. Em 206, o tamanho do recurso não chega ao chamador. Uma resposta 200 curta pode informar só o tamanho do corpo. Resolução por hash e rotas de conta limitada podem pular essa viagem.
- [preparoUsar](../../../src/app.c#L3849) transfere a escolha validada e pode dispensar outra verificação de fonte. No caminho nativo paralelo, [o motor](../../../src/dts/dts_engine.c#L2057) ainda precisa da leitura finita 0–255. [O cache](../../../src/moviebuffer.c#L87) também usa o conteúdo para reconhecer formatos e recusar playlists. O teste inclui uma playlist disfarçada com 88 espaços iniciais.
- A verificação genérica e [a leitura finita](../../../src/rede.c#L5290) têm contratos diferentes de transporte, validação dos intervalos e redirecionamentos. A primeira não entrega evidência equivalente. Uma URL igual, mesmo com o mesmo perfil e dentro do prazo, não garante os mesmos bytes.

## Ensaio isolado

Rode `bash tools/play-lab/webos-preparo/rodar.sh 6` em Linux com Bubblewrap, GCC, GNU ld, FFmpeg de desenvolvimento e Python 3. O script cria um namespace com apenas a interface local e usa um único compilador. O servidor replica 65.536 bytes determinísticos. A reprodução sintética é pedida somente depois de terminar a preparação. O binário de teste usa o código de produção da sonda, do buffer nativo e do leitor. Os cenários de identidade e a autorização da ficha são simulados.

- **A** executa `rede_url_final_tipo` em 0–63 e a leitura 0–255 normal após o Play.
- **B** usa o leitor estrito de 0–255 no lugar do único pedido inicial. O vinculador do laboratório entrega esse resultado uma vez à chamada idêntica do motor. Só são aceitos um 206 válido, 256 bytes completos e tamanho conhecido, sem redirecionamento. O leitor mantém três conexões configuradas e reserva de 64 MiB nas duas variantes.
- **N** representa preparo desativado. Nenhuma chamada de mídia sai antes do Play.

O ensaio atribui ao arquivo uma revisão imutável sintética conhecida pelos dois lados. O código exige igualdade completa de recurso e cabeçalhos, conta, sessão, rede, configuração, geração, episódio, índice e modo paralelo. Também testa [a validade corrente da escolha](../../../src/fonteantecipa.c#L77), até 45 s para a escolha e 60 s para a lista. Com contexto vencido, incerto ou cancelado, o resultado é descartado. A simulação representa um item por processo. Não implementa a transferência concorrente entre o trabalhador da ficha e o player.

O [verificador offline](conferir.py) usa `python3 -B conferir.py` nesta pasta para validar a ordem dos pares, os pedidos e os resultados. O arquivo `medicoes.csv` contém os estados e tempos da conferência feita durante a coleta. Os bytes de mídia não são armazenados no CSV.

## Resultado sintético

Na VM IBM com afinidade de um núcleo, foram 24 pares alternando AB e BA, mais nove controles. Nos pares, houve 24 pedidos de preparo em cada variante. Depois do clique A fez outras 24 sondas e B fez zero. Em cada preparo concluído B pediu 192 bytes a mais antes do clique. Ao terminar as duas etapas, A solicitou 320 bytes de sonda no total e B solicitou 256. Se a pessoa sair antes do Play, esses 192 bytes adicionais não geram economia.

| Atraso no corpo da sonda | Preparo A / B, ms | Retorno do cache A / B, ms | Leitura de 64 KiB A / B, ms |
|---|---:|---:|---:|
| Sem atraso | 4,51 / 4,50 | 1,36 / 0,46 | 2,90 / 2,08 |
| 90 ms | 95,28 / 95,09 | 91,73 / 0,47 | 93,60 / 2,23 |
| 620 ms | 625,31 / 626,76 | 504,23 / 0,45 | 506,50 / 2,23 |

[Dados brutos](medicoes.csv). Cada célula mostra medianas de seis repetições. Os tempos de retorno e de leitura começam no Play, depois de concluído o preparo. Só as sondas receberam atraso artificial. No cenário de 620 ms a sonda de A expirou no limite normal. Nesse caso o teste leu o arquivo diretamente para representar a saída sem cache. A TV pode levar outro tempo para abrir o arquivo. A primeira imagem, o áudio, o HDR e a qualidade percebida não foram medidos.

Todas as 45 leituras foram idênticas ao arquivo sintético. As 12 tentativas com playlist recorreram ao caminho sem cache e não solicitaram mídia. A verificação normal foi mantida quando faltou evidência de imutabilidade, mudou o perfil ou o cabeçalho, houve redirecionamento, a faixa veio curta ou deslocada, faltou o tamanho total ou a resposta foi 200.

**Decisão**. Manter o ensaio fora de produção. Uma eventual adoção dependeria de obter no mesmo pedido autorizado a prova de imutabilidade e de preservar a classificação de MIME, a recusa de avisos, a política de redirecionamento e as garantias do leitor nativo. O ensaio não demonstra que a preparação ocorreu nas partidas de Sintel ou explica os registros de zero bytes na C9.
