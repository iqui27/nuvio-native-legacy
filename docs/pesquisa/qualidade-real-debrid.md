# Qualidade adaptável: a conversão nos provedores

Medido em 01 e 02/01/2027 com uma conta real. A função segue desligada por
padrão (`NV_QUALIDADE_ADAPTAVEL`).

## O que o serviço faz

`GET /streaming/transcode/{id}` devolve endereços HLS do mesmo arquivo em
`full`, `1080p_8mbps`, `1080p_4mbps`, `720p_4mbps`, `720p_2mbps`, `480p_2mbps` e
`480p_1mbps`. O caminho termina em
`/{faixa de áudio}/{legenda}/{codec}/{qualidade}.m3u8`.

A conversão é linear. Um trecho distante só chega depois de todos os anteriores.
Acrescentar `?t=<segundos>` faz a conversão começar naquele ponto: a playlist
cobre só o resto do filme e o tempo começa do zero.

**`?t=` e a troca da faixa no caminho não estão na
[documentação da API](https://api.real-debrid.com/).** Foram vistos em dois
projetos independentes, [StreamVault](https://github.com/BurhanRajkot/StreamVault/pull/243)
e `YgorPerez/filmes`, e conferidos por medição. O serviço pode mudar sem aviso.
Por isso o app confere a duração da playlist antes de trocar.

## Medições

Cada linha são os primeiros 40 a 60 s de filme convertido:

| Arquivo | Opção | Velocidade | Primeiro trecho |
|---|---|---|---|
| H.264 1080p, 29,6 Mbps | 1080p 4 Mbps | 1,64x e 1,94x | 6,2 s |
| H.264 1080p, 29,6 Mbps | 720p 2 Mbps | 2,10x | 6 s |
| H.264 2160p, 7 Mbps | 1080p 4 Mbps | 1,90x | 6,2 a 6,5 s |
| HEVC 10 bits 2160p, 5,9 Mbps | 1080p 4 Mbps | 1,99x | 6,1 a 6,5 s |

- **Depois dos primeiros 55 s a conversão cai para perto de 1x.** Quem pede
  perto da borda recebe o trecho pela metade: de 62 a 96 quadros dos 120, e uns
  2 s de som a menos. O player seca, e o som pula.
- **A reserva limitada resolve.** Pedindo no máximo uns 15 s à frente, 32
  trechos seguidos (160 s) vieram inteiros. O app para a carga com 13 s de
  reserva e solta com 10 s.
- **Ponto de partida exato:** o quadro de `?t=31`, `38` e `47` bate com o da
  conversão sem `t`, com diferença menor que um quadro.
- **Zero trava:** sem `t`, ou com `t=0`, o primeiro trecho de um dos arquivos
  não chegou em 60 s. Com `t=1` chegou em 4,9 s. O app nunca pede zero.
- **Sem cache:** pedir o primeiro trecho de novo refaz a conversão.
- **Taxa real:** 4 Mbps nominais deram de 5,5 a 6,3; 2 deram de 2,9 a 4,0.
- **Faixa:** `eng1` e `eng2` dão áudios diferentes. Um nome que não existe toca
  outra faixa sem dar erro.
- **Saída:** H.264 de 8 bits e AAC estéreo, sempre. HDR sai com a etiqueta
  errada, então fica fora.

## Na TCL

Rede limitada por um proxy, em 02/01/2027, com APK de teste.

| Situação | Resultado |
|---|---|
| Original de 29,7 Mbps travando, rede a 9 | trocou para 12 Mbps; tela parada 7,8 s; 190 s depois, nenhuma travada |
| Original de 22,7 Mbps, rede a 4 a 15 | trocou sozinho, sem falha; mais de 3 min sem travada |
| Reserva na versão menor | parou entre 10 e 18 s, sem trecho cortado (antes do freio, o som pulava a cada 4 s) |
| Busca de quase 3 min à frente na versão menor | abriu em uns 5 s, no ponto certo |
| Volta ao original | 0,55 s até o primeiro quadro; o DTS 5.1 voltou |
| Descida com a reserva cheia, rede a 16,5 | 0,9 s até o primeiro quadro da versão menor, com a legenda no lugar |

Para a volta acontecer neste banco, a prova multiplicou por 5 a velocidade
medida pela sonda. O caminho de teste dava uns 24 Mbps, e a regra real exige
1,5 vez a taxa do original. O limiar real só foi exercitado na simulação.

Filmes pesados guardam pouca reserva: a 22,7 Mbps cabem 22 s na TCL. Por isso a
decisão sai em 10 s quando a reserva está perto de ficar curta. Com menos de
12 s de reserva o app não tenta aquecer: toca o que tem e troca direto.

O provedor de um link de add-on só aparece depois do redirecionamento. Com a rede
cheia, duas tentativas de 10 s não bastaram. O app agora pergunta assim que o
filme começa, e o pedido da versão menor respondeu em 3 s.

Nem todo link do mesmo add-on vem do Real-Debrid. Nos testes, parte dos filmes
veio do AllDebrid, que não converte: ali vale a troca de fonte de sempre.

### Rede que cai mais depois da pergunta

Medido em 02/01/2027, Real-Debrid, filme de 29,6 Mbps:

| Situação | Antes | Depois |
|---|---|---|
| Rede fraca, parando a cada poucos segundos | mais de 30 s no ciclo de parar e tocar, sem trocar | trocou 9 s depois da primeira parada |
| A versão de 12 Mbps ficou pronta e a rede caiu para 9 | ficava no original | pediu a de 6 Mbps e trocou 6 s depois da queda |

Depois da troca, 40 s seguidos sem parar, com reserva de 10 a 12 s. Essa prova
ignorou a regra do 5.1 (só no APK de teste).

## Som 5.1 na versão menor

Medido em 02/01/2027 com dois filmes de áudio E-AC-3 5.1, na TCL, com a
preferência da conta primeiro em `aac` e depois em `dolby`. **A versão menor do
Real-Debrid sai sempre em AAC estéreo, a uns 130 kbps.**

- `/settings` da API tem `streaming_cast_audio` com os valores `aac` e `dolby`.
  Com `streaming_cast_audio_preference` em `dolby`, confirmado na resposta da
  API, os endereços devolvidos continuam com `aac` no caminho.
- Conta em `dolby`, oito trechos em pontos novos: `dolby`, `eac3`, `ac3` e a
  opção `full` abriram em AAC de dois canais. O MP4 também; o DASH anuncia
  `mp4a.40.2` com dois canais.
- Conta em `aac`: o mesmo em sete pontos novos.
- Parte dos pedidos estourou o tempo, sem trecho, também com `aac`.

Por isso o 5.1 numa rede fraca depende de uma fonte leve que já tenha 5.1.

O app já toca o áudio de outra fonte (`src/audioext.h`), com a imagem atual. No
Android os dois arquivos passam inteiros pela rede, vídeo do segundo incluído
(`AudioDeOutraFonte.kt`). Numa rede fraca, a versão menor com o 5.1 de outra
fonte só cabe se a soma das duas taxas couber. Com o arquivo original como
doador do som, a rede não alivia.

## Fontes leves pelo AIOStreams

O AIOStreams não converte vídeo. O que dá para fazer nele é garantir que a lista
traga fontes leves com 5.1. A linha "Preparar para rede fraca" do Hub grava uma
regra em `excludedStreamExpressions` (`src/aiostreamsui_leve.inc`). Testada em
02/01/2027 no seletor e no limitador do código 2.39.5, com fontes simuladas:

- A etapa vem depois dos filtros, dos duplicados e da ordenação, e antes dos
  limites. A regra marca as 3 melhores e devolve lista vazia, então nada sai.
- Em `includedStreamExpressions`, uma fonte sem marca pula todos os filtros,
  inclusive título e episódio. Poderia trazer o filme errado.
- O limite por resolução respeita a marca. O limite total
  (`resultLimits.global`) corta antes de olhar a marca; o Hub avisa.
- `bitrate` depende da duração conhecida. Sem ela, a fonte não é marcada.
- Uma configuração filha (`parentConfig`) herda os filtros por padrão, e o
  AIOStreams ignora as regras dela. O Hub mostra "Herdada" e não grava.
- Antes da versão 2.24 a regra é só texto, sem `enabled`. O Hub não grava.
- As regras exigidas rodam depois e podem tirar uma das 3. Uma fonte já livre de
  todas as etapas por outra regra fica livre só dos limites.

Falta medir com uma instância real quantos títulos têm fonte leve com 5.1.

## Outros provedores

Só leitura de documentação em 02/01/2027. Nada desta seção foi testado com conta.

| Provedor | Converte | Começa no meio |
|---|---|---|
| TorBox | sim, HLS de 144p a 2160p, com escolha de áudio e legenda; plano Pro | o serviço diz que sim |
| Debrid-Link | sim, HLS ou MP4, na hora | a documentação não diz |
| Seedr | sim, HLS; a API exige plano pago e pedido ao suporte | a página do produto diz que sim |
| PikPak | tem versões prontas, por uma API não oficial | não achado |
| Put.io | um MP4 preparado antes, com som estéreo | não serve para trocar no meio |
| Premiumize | não, a conversão foi aposentada | não se aplica |

Não foi achada conversão em AllDebrid (só qualidades de sites de vídeo),
Offcloud, Deepbrid, High-Way, LinkSnappy, Mega-Debrid e EasyDebrid. Nenhum
provedor documenta manter 5.1 ou HDR na versão convertida.

- **TorBox na TCL** (02/01/2027, conta do dono): o arquivo abriu pelo TorBox, e
  `createstream` respondeu 403 `PLAN_RESTRICTED_FEATURE`. A conta é Essential
  (plano 1) e a conversão é só do Pro (plano 2). O app recusou em menos de 1 s
  e o filme seguiu. A troca em si continua sem prova em TV.
- **TorBox** ([documentação](https://api-docs.torbox.app/operations/create_stream.md)):
  o app já usa este caminho. O serviço diz que dá para ir a qualquer ponto sem
  esperar ([v8.1](https://feedback.torbox.app/changelog/v81)), o que dispensaria
  o `?t=`. Falta provar numa TV com uma conta Pro. A
  [lista de mudanças](https://torbox.app/changelog) fala em uma conversão por vez,
  o que pode atrapalhar duas TVs na mesma conta.
- **Debrid-Link** ([documentação](https://debrid-link.com/api_doc/v2/stream-transcode-add)):
  pede só o `id` do arquivo. O exemplo traz uma versão 720p de 4,6 Mbps. Não há
  parâmetro de tempo nem de qualidade, e o app ainda não fala com este conversor.

Para decidir, falta a mesma medição feita no Real-Debrid: pedir um trecho do meio
logo de cara, medir a espera, a velocidade por alguns minutos e os canais de som.
