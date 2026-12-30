# Retomada de filme com uma reserva HD e uma 4K nova

**Recomendo manter esta alternativa no laboratório.** O controle imediato entrega a HD com o menor custo. Uma conferência 4K adicional resgata qualidade quando chega a tempo. A corrida simples desperdiça 4K válidas se a HD expirada responde antes. A proteção específica para HTTP 404 permite aproveitar a 4K dentro do prazo, porém também atrasa uma HD válida quando o 404 da 4K chega primeiro. Nenhuma dessas políticas atende simultaneamente a uma exigência de zero bytes extras e de entrega tão rápida quanto a imediata.

A bancada foi executada fora do repositório, sem alterações de produto, em 30/12/2026. A referência K é `4dfdf63fb9905c58faaaee0507b4934dda975091`. O ensaio simula a retomada de **um filme** com duas opções diretas na lista. Todas as ativações passam pelo fluxo de Continuar assistindo. Não houve acesso a TV, provedor ou mídia real.

## Contrato medido

- O tempo começa imediatamente antes do pedido da ficha e termina em `player_definir_fonte` com URL não vazia. O player é um dublê. Uma abertura e no máximo uma entrega por ativação. Nenhum decodificador, sessão de reprodução ou primeiro quadro real foi aberto.
- O controle imediato usa a mesma instrumentação, com a promoção desativada. A prova de procedência e o experimento de 150 ms vieram de `tools/play-lab/retomada-qualidade/temporaria/`. O teste adiciona instrumentação privada. Não representa um binário de produção K sem alteração.
- A memória é criada em processos anteriores. Primeiro a aplicação escolhe 2160p. A antiga URL falha e o dublê de vídeo informa erro. A seleção real recua para HD, grava o estado e o processo seguinte lê a reserva. A marca experimental de procedência identifica somente esse recuo automático. Uma implementação no produto precisaria guardar informação equivalente.
- A promoção exige prioridade Equilíbrio ou Máxima, contexto vigente, memória de recuo demonstrada, lista do alvo com até 30 s, duas URLs diretas, 4K elegível no topo e equivalência com a HD. Nomes de arquivo coincidem exceto a altura. A amostra declara MP4, corte Theatrical, SDR, HEVC, áudio PT-BR DD+ 5.1 e legenda PT. A chave persistida e as duas identidades de instalação na lista precisam combinar. Não se comprova a identidade inteira da instalação anterior pela memória antiga.
- O servidor só escuta `127.0.0.1`. A HD usa a conferência original de 5 s com intervalo 0–63. A 4K pede 0–127, aceita apenas MP4 206 com 128 B, prefixo sintético `ftyp` e um Content-Range da fixture. Sem redirecionamento 4K, com teto de 4 KiB de cabeçalhos. A verificação de prefixo não prova resolução, integridade, bitrate ou faixas reais. O limite 65536 do arquivo é específico destes dados.
- A série compara o direto, o sequencial que só inicia a conferência da HD se for entregá-la, o paralelo simples que disputa até a primeira resposta da HD e o paralelo com proteção de 404. Ambos os paralelos reaproveitam a mesma conferência HD na queda. A proteção desconsidera uma HD já recusada e também aguarda a HD pendente se a 4K voltou 404, sempre dentro da janela de decisão. Resposta 500 continuou no caminho comum.
- O estado de HTTP da HD vem de um observador de ligação `--wrap=rede_url_final_tipo`. A interface habitual de `fontevolta` expõe somente o resultado agrupado. Seria necessário um resultado por pedido antes de considerar uma implementação para os aparelhos.

## Controles históricos e de prazo

A dupla recusa em [antiga.csv](dados/antiga.csv) reproduziu o defeito em ambas as prioridades. Com a conferência original, a decisão já recua quando se informa 150 ms e falha da HD. O ensaio antigo de 150 ms redirecionava a sonda para a 4K e deixava a HD sem verificação. Com o player silencioso, ainda esperava aos 30.000 ms e só recuava aos 30.001 ms. Erro explícito do player retomava aos 150 ms nos dois. Esses relógios são entradas controladas na função de decisão. Não se cronometrou uma espera física de 30 segundos.

A série independente de três estratégias em [resumo.csv](dados/resumo.csv) contém 1.182 ativações. São 174 controles, 864 comparações com teto de 100 ms e 144 de sensibilidade. Com 90 ms de atraso na 4K e 140 ms na HD, sob atualizações nominais de 16,667 ms, cada uma das duas estratégias de promoção conseguiu 0/6 em 80 ms, 0/12 em 100 ms e 6/6 em 120 ms. Para a 4K com 135 ms, a entrega HD nos ensaios de 120 ms chegou a 136,3 ms. O orçamento rege a prova útil. Escalonamento, conexão e próxima atualização influenciam a entrega.

## Quarta estratégia e revisão de identidade

Na primeira execução de quatro braços, HD com 404 imediato e 4K em 55 ms resultou em 15/16 escolhas 4K com proteção e 0/16 na corrida simples. O caso restante terminou a tentativa 4K aos 100,946 ms, sem publicar a HD vencida. Com HD válida aos 70 ms e 4K 404 imediata, as medianas foram 87,2 ms com proteção e 18,6 ms na corrida simples. Os braços paralelos pediram 628 GETs cada. Tinham o mesmo limite de corpo de 59.264 B por braço. O servidor escreveu 24.448 B na protegida e 22.400 B na simples. Os 2.048 B adicionais vieram de respostas que deixaram de ser interrompidas.

Nas 32 duplas recusas rápidas, nenhuma URL foi encaminhada pela estratégia protegida. Nas 16 duplas em que a recusa HD veio apenas depois de 180 ms, ela já tinha sido entregue ao player. A mediana do recuo foi 200,7 ms. Uma resposta futura não pode ser prevista sem estender a espera. Nos 81 encerramentos pela lista de fontes, 120 atualizações por caso, 9.720 no total, não iniciaram nova busca. São chamadas imediatas, sem simular 120 segundos.

### Repetição completa com a proteção de identidade

Os valores abaixo são da nova série de 1.320 ativações. Todas as linhas têm um único player simulado. A coluna **HD tardia** é o subconjunto das HD entregues que depois receberam uma recusa 404 e passaram pela saída protegida. **Sem URL** indica encerramento sem tentar mídia. Os cancelamentos são pedidos interrompidos antes da entrega. O caminho imediato já tinha entregue a URL quando esses sinais chegaram.

| Política | n | 4K | HD | Cancel. | Sem URL | HD tardia | GET | HEAD | Range B | Cab. B | Envio B | 4K lida B |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| direto | 330 | 0 | 330 | 0 | 0 | 0 | 330 | 329 | 21120 | 88562 | 12928 | 0 |
| sequencial | 330 | 112 | 210 | 8 | 0 | 0 | 508 | 330 | 51584 | 149046 | 23808 | 15488 |
| concorrente | 330 | 62 | 260 | 8 | 0 | 0 | 628 | 330 | 59264 | 181278 | 22528 | 9088 |
| confirmada | 330 | 79 | 179 | 8 | 64 | 16 | 628 | 330 | 59264 | 181278 | 24320 | 11264 |

A coluna Range soma os intervalos solicitados, até 64 B de HD e 128 B de 4K. A coluna Cab. soma os cabeçalhos normalizados dos GET e das respostas, excluindo o HEAD. Envio registra os corpos escritos pelo servidor mesmo se o cliente tiver cancelado. 4K lida conta os bytes vistos pela API da aplicação. O HEAD de aquecimento foi contado à parte. Valores excluem TLS, TCP, início da mídia e preparação das memórias.

Nos casos regulares 206 da série de pares, o GET HD ocupou 110 B de solicitação, 183 B de cabeçalhos de resposta e 64 B de corpo, totalizando 357 B. O GET 4K ocupou 148 + 185 + 128, totalizando 461 B. Somados, os dois pedidos completos usaram 818 B. Uma recusa sem corpo 404 custou 228 B na HD e 266 B na 4K. São tamanhos desta troca HTTP no servidor local.

Na comparação revisada, a HD vencida imediata e a 4K em 55 ms levaram à 4K em 16/16, com mediana 71,8 ms. A proteção ficou com os mesmos 628 GETs da corrida simples e acrescentou 1.792 B de corpos escritos no total. Diante da HD válida em 70 ms e da 4K vencida imediata, a mediana aumentou de 18,7 ms para 87,5 ms. A revisão de identidade não interfere na lista inalterada. A variação de 15 para 16 entre rodadas não demonstra ganho estatístico.

Em cada cenário, a primeira coluna reúne nome, atraso artificial da 4K e atraso da HD em ms. Cada célula das estratégias mostra **escolhas 4K em 16 / mediana da entrega de qualquer URL em ms**. Um travessão indica que não houve entrega. As últimas quatro colunas descrevem a variante protegida. Recuo e folha indicam as medianas desde o clique, apenas nas execuções correspondentes.

| Cenário / 4K / HD | Direto | Sequencial | Paralelo | Com 404 | Sem URL | HD tardia | Recuo ms | Folha ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| pronta/0/0 | 0 / 6,7 | 16 / 19,5 | 14 / 18,8 | 15 / 18,4 | 0 | 0 | — | — |
| rapida/20/0 | 0 / 4,1 | 16 / 35,2 | 0 / 18,4 | 0 / 18,0 | 0 | 0 | — | — |
| antes_hd/20/65 | 0 / 4,3 | 16 / 35,1 | 16 / 35,8 | 16 / 36,5 | 0 | 0 | — | — |
| ambas_lentas/60/120 | 0 / 0,4 | 16 / 82,8 | 16 / 81,6 | 16 / 80,9 | 0 | 0 | — | — |
| limite/90/140 | 0 / 0,4 | 0 / 101,0 | 0 / 100,8 | 0 / 100,8 | 0 | 0 | — | — |
| tardia/135/170 | 0 / 4,2 | 0 / 100,9 | 0 / 100,9 | 0 / 100,8 | 0 | 0 | — | — |
| atrasada/260/0 | 0 / 7,4 | 0 / 100,7 | 0 / 18,8 | 0 / 18,0 | 0 | 0 | — | — |
| erro4/40/90 | 0 / 7,3 | 0 / 55,8 | 0 / 57,1 | 0 / 100,9 | 0 | 0 | — | — |
| dupla/0/0 | 0 / 0,4 | 0 / 19,5 | 0 / 18,9 | 0 / — | 16 | 0 | 19,5 | 31,2 |
| dupla_tardia/240/30 | 0 / 0,4 | 0 / 100,7 | 0 / 50,5 | 0 / — | 16 | 0 | 100,6 | 103,1 |
| expira_hd/0/80 | 0 / 7,8 | 16 / 18,3 | 16 / 18,4 | 16 / 18,7 | 0 | 0 | — | — |
| hd_antes_404/55/0 | 0 / 0,4 | 16 / 71,8 | 0 / 19,3 | 16 / 71,8 | 0 | 0 | — | — |
| dupla/0/30 | 0 / 7,8 | 0 / 18,3 | 0 / 18,5 | 0 / — | 16 | 0 | 50,3 | 62,9 |
| dupla/0/180 | 0 / 7,8 | 0 / 18,4 | 0 / 19,0 | 0 / 100,7 | 0 | 16 | 200,7 | 220,0 |
| hd_antes_404/135/0 | 0 / 7,9 | 0 / 100,8 | 0 / 18,0 | 0 / — | 16 | 0 | 100,6 | 105,9 |
| hd_500/55/0 | 0 / 4,7 | 16 / 71,4 | 0 / 18,4 | 0 / 19,0 | 0 | 0 | 19,0 | — |
| erro4/0/70 | 0 / 8,0 | 0 / 17,8 | 0 / 18,7 | 0 / 87,5 | 0 | 0 | — | — |

A 4K só foi adotada quando a prova acabou antes do limite. A prova aceita mais demorada terminou em 77,4 ms. A execução mais lenta que de fato enviou uma URL entre os casos com prova ativa levou 105,6 ms. Em 67 entregas a atualização do app chegou depois dos 100 ms. Os 147 casos de volta à HD após iniciar a corrida reaproveitaram a conferência original. Nas 80 saídas pela folha, 9.600 atualizações não iniciaram novas tentativas.

Os 32 controles de restrição mantiveram a HD sem pedir a 4K. Doze retornos incompatíveis, incluindo intervalo, MIME, assinatura, truncamento, comprimento declarado e código 200, impediram promoção. Nos oito abandonos não houve entrega. Em seis mudanças de lista, revisão ou manual com HD válida, a reserva conservou sua conferência. O cancelamento do resultado da HD é lógico. O transporte em curso pode continuar até o retorno ou o seu próprio prazo.

Nos oito abandonos com resposta atrasada, o encerramento do fio 4K ocorreu até 18,6 ms após o cancelamento. A conferência HD terminou entre as atualizações, em mediana 159,8 ms após invalidar a tentativa. O atraso artificial era de 180 ms. Não houve reaplicação tardia.

### Mudanças com sondas em curso

Um segundo teste alterou sessão, pedido, perfil, preferência ou a própria lista no intervalo entre os dois resultados. Ele conta tentativas de resolução repetidas e as bloqueia antes da rede. A primeira ligação de cada URL continua real e local. O novo dublê só responde às tentativas posteriores com recusa para observar a saída da fila. Pedidos barrados ficam fora dos GETs efetivos.

- [Primeiros 38 controles](dados/conflitos404.csv). Quando a 4K já tinha respondido 404 e a HD só responderia depois, a troca de lista, revisão de cache ou preferência manual fez o caminho comum tentar novamente a HD em 12/12 e a 4K em 8/12. A revisão de cache já havia retirado a 4K nos quatro controles restantes. Não houve ciclo infinito. Houve 20 tentativas redundantes.
- [Revisão com 48 controles](dados/conflitos404rev.csv). O observador compara as duas URLs exatas e a ausência de cabeçalhos personalizados, a identidade de instalação, chave, provedor e arquivo de cada URL no mesmo alvo, perfil e pedido. Duas recusas confirmadas daquele par encerram sem transferir exclusões entre gerações. As 20 tentativas passaram a zero. Quatro casos adicionais de ordem invertida também deram zero. Links novos ou outro identificador de instalação continuaram elegíveis para conferência comum em 4/4. Essas tentativas novas também foram interceptadas localmente.
- A opção manual persistiu, os abandonos anteriores à entrega não publicaram URL e o vídeo já sinalizado como pronto não foi interrompido por um resultado tardio isolado. Esses sinais são simulados. A proteção de 404 não grava a fonte como morta. Sem alternativa verificada, a saída normal do aplicativo pode abrir a folha de fontes. Esse caso ainda exige intervenção do usuário.

### Limites

O ensaio trata um filme e um pedido por processo, sem add-ons ainda chegando, sem terceiro link e sem medições de decodificação. A combinação de links novos com outros ainda vencidos, autenticação, servidores com redirecionamento, reprodução simultânea, VOD de série, concorrência de pedidos no mesmo processo e o custo real de sessão permanecem sem validação. O dublê de nova solicitação invalida a geração e não inicia outra reprodução. O sinal HTTP 500 foi conservado como controle de escopo. O HTTP 500 ainda pode cancelar uma 4K válida.

## Reprodução e rastreabilidade

- VM IBM ARM64 compartilhada, CPU 0, prioridade nice 19, um processo de compilação, GCC 15.2.0, SDL 2.32.10, `-O0`, Linux desktop. Rede isolada por Bubblewrap com apenas a interface de loopback. O desempenho sob carga varia. As amostras não estimam percentis de uma plataforma de TV.
- Requisitos já fornecidos pelo ambiente de Linux da bancada incluem Bash, Bubblewrap, taskset, timeout, pkg-config, Python 3, patch, GCC, curl carregada pela aplicação, SDL2, SDL2_image, SDL2_ttf, GLESv2, EGL e zlib. A execução arquivada compilou 631 objetos de apoio e o player instrumentado. A cópia de fontes teve os comentários de exemplo em `src/qr.h` omitidos, sem alteração funcional.
- Criar uma cópia privada e saneada da base K com os arquivos do [manifesto](kbase.paths), dispor [a ferramenta privada](rodar.sh) na mesma árvore e executar, somente em Linux isolado, `LAB_RESERVA=1 CPU=0 bash tools/play-lab/reserva100/rodar.sh`. O script prepara a cópia descartável, aplica as versões experimentais da bancada e grava somente os CSV fora da bolha. A campanha aqui foi feita por etapas com os comandos equivalentes no mesmo isolamento. O invólucro reunido passou por `bash -n`.
- Conferência dos dados existentes sem abrir a aplicação, a partir da raiz do repositório, com `python3 -B tools/play-lab/reserva100/auditar.py tools/play-lab/reserva100/dados`. O verificador reconstrói os resumos e amostras, compara byte a byte, valida as combinações e testa sete alterações deliberadas, incluindo falta, duplicação, GET excedente, tentativa extra, repetição, entrega indevida e 4K fora do prazo. A integridade dos dados e das ferramentas está em [SHA256SUMS](SHA256SUMS).
- [Controle de três caminhos](dados/amostras.csv), [quatro originais](dados/amostras404.csv), [quatro na repetição com revisão](dados/amostras404rev.csv). Tempos em microssegundos desde o acionamento. Quantis de 50% usam mediana e os demais usam posição empírica superior. Em cada série de quatro braços, os 29 controles por prioridade geram 232 execuções e os 17 pares de atrasos em duas prioridades, duas cadências de atualização e quatro repetições geram 1.088. São testes de bancada balanceados por construção, sem ponderação por frequência real.

Os 16 arquivos CSV e as 15 ferramentas locais tiveram SHA-256 comparado com a cópia executada na VM. A área temporária remota foi removida e a ausência foi confirmada. Os pacotes de transferência locais também foram apagados. [Saída resumida da conferência](conferencia.txt).
