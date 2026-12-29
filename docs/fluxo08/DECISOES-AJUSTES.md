# Ajustes na TV · decisões

Fluxo 08, rodada 2. PR #1385 (`feat/fluxo08-ajustes-colunas` → `integracao/2.1`), por cima do #1344. Atualizado em 27/12/2026.

**Como usar.** Quando este documento e uma prancha ou spec antiga discordarem, vale este. Mudou uma decisão? Edite o item, diga o que ele substitui e ponha a data. Não apague o motivo.

- **Dono**: pedido ou escolha de quem é dono do produto. Só ele muda.
- **Implementação**: escolha técnica. Pode mudar com motivo melhor.

## 1. Estrutura

| # | Decisão | Quem |
|---|---|---|
| E1 | Colunas novas por cima do #1344, reaproveitando folhas, servidores, editor e prévias dele (a "opção A"). | Dono |
| E2 | A escolha abre **na própria linha**: as opções saem de baixo dela e o resto abre espaço. Nunca um popup por cima. Mover só mostra a prévia, OK grava, Voltar não muda nada. | Dono |
| E3 | Toda opção mostra o que muda, com antes e depois quando couber. | Dono |
| E4 | No máximo 11 funções por menu. As técnicas ficam em "Mais N opções", que mostra o que vai revelar. | Implementação |
| E5 | Páginas de serviço e o layout Lista são outras vistas do mesmo estado: o foco continua em `focoItem`. Celular, desktop e TV em pé seguem como antes. | Implementação |
| E6 | Nenhuma tela dos Ajustes cai na folha branca antiga. | Dono |

## 2. Aparência

| # | Decisão | Quem |
|---|---|---|
| A1 | **Nada tem contorno**: cartão, página, tecla, campo. O campo de texto em foco só clareia. | Dono |
| A2 | **O foco não tem sombra** nos Ajustes. A spec do foco pede sombra; aqui ela não entra. | Dono |
| A3 | Cores fundas, sem véu opaco por cima. Nada de QR sobre QR nem botão sobre componente. | Dono |
| A4 | **Emblemas numa família só**: placa grafite e um símbolo branco. Destaque só na cor de destaque do app. Substitui os fundos coloridos. | Dono pediu; desenho da implementação |
| A5 | Cor própria só onde ela informa: bandeira, marca, tecla colorida do controle, certo e errado, amostra de cor. Listas `COR_PROPRIA` e `EMB_COR`. | Implementação |
| A6 | Um bloco grande na cor de destaque vira claro: grande, ela pesa. | Implementação |
| A7 | Idiomas usam uma letra típica grande (Ñ, ß, Я, あ), não um "olá", que cortava. Coreano e hindi são traçados, porque a TV pode não ter a fonte. | Implementação |
| A8 | Emblema tem tamanho exato em pixel (96×60, 64×40, 48×30), para não ser reamostrado. | Implementação |
| A9 | O que uma medida enche (régua, relógio, tanque) usa a cor de destaque, não azul. | Implementação |
| A10 | "Fundo na cor de destaque": opção, desligada de fábrica. Gira o matiz e mantém a claridade. Vale só nos Ajustes. | Dono |

## 3. Estilo do foco

Opção `AJ_FOCO_ESTILO`, chave `focoEstiloLocal`, em Aparência › Cores e vidro. Só nesta TV. Spec original, para levar ao resto do app: `docs/fluxos/fluxo08/rodada2/spec/FOCO.md`, na pasta de trabalho.

| | Claro (padrão) | Discreto |
|---|---|---|
| Superfície | branco `#FFFFFF` → `#ECEEF2` | a do item parado |
| Letra | `#0B0C0E` | `#FFFFFF` |
| Linha | não cresce | cresce até 6%, no máximo 16 px por lado |
| Cartão | 5 px por lado | idem |
| Vizinhos | iguais | linha a 70%, cartão a 52% |
| Botão de folha e tecla | branco | vidro branco a 17%, 4 px maior por lado |

- F1. São só dois estilos. **Saíram** "Foco na cor de destaque" (`AJ_FOCO_ACENTO`) e "Cor do foco" (`AJ_FOCO_TOM`, que nunca foi lançada). (Dono)
- F2. A opção ocupa a posição do antigo `AJ_FOCO_ACENTO`, com os mesmos nomes da branch do player, para as duas se juntarem sem conflito. Os vetores são posicionais: renomear, nunca inserir. (Dono, pela spec)
- F3. No Discreto, os vizinhos só apagam quando a própria lista tem o foco. Numa tela de colunas, apagar todas esconderia o caminho. (Implementação, item 6.2 da spec)
- F4. Dentro das folhas, as linhas também usam o vidro no Discreto, em vez de só crescer. Diferença conhecida da spec. (Implementação)
- F5. `ajustes_foco_acento()` devolve sempre 0. Some quando as outras telas deixarem de perguntar.
- F6. O nome antigo continua nas tabelas de idioma: as novidades 2.0.7 e 2.0.8 o citam.

## 4. Movimento

Fonte dos números: `src/motion_nuvio.h`. **Uma mola só para tudo que recebe foco.** Antes de criar outra, use esta.

| # | Decisão | Quem |
|---|---|---|
| M1 | O objeto se move, o destaque não viaja. O item sobe 2,5 px, chega 9 px do lado da seta e acende. | Dono (guia Movimento Nuvio) |
| M2 | Entra com `w 22, z 0,72`; sai com `w 22, z 1`. | Dono |
| M3 | Quem perde o foco apaga **antes** de o novo acender. Placa, letra, peso e seta viram juntas (`tfPlacaA`). | Implementação |
| M4 | A viagem entre níveis, com as colunas encolhendo e deslizando, **fica como está**. A do guia de animação não entra. | Dono |
| M5 | Informação entra em cascata: o antigo some em 110 ms, depois o novo, 34 ms entre linhas, oito no máximo. | Dono (quadro `T8nIo`) |
| M6 | A coluna ao lado espera 140 ms depois da última seta. | Dono (guia de animação) |
| M7 | O OK afunda o item e a ação roda aos 130 ms. **No teclado a letra entra na hora.** | Implementação |
| M8 | Animações reduzidas: tudo vai ao destino no primeiro quadro. | Implementação |

### Teclado

A cena pede `c->sobe = 1` e usa `tfSubir`, o mesmo código das páginas. Duas tentativas que **não** devem voltar:

1. Acender e apagar devagar ao mesmo tempo (`foco_vivo`): deixava uma fila de teclas acesas.
2. Acender seco em 50 ms: acabava com o rastro, mas perdia o padrão.

`tests/teclado_folha_tinta.sh` corre pelas teclas e falha se duas ficarem acesas.

## 5. Teclado, celular e Sense

- T1. "Digitar pelo celular" usa o caminho cifrado do companion. Sem conta, sem internet ou em perfil infantil, vale o QR da rede de casa.
- T2. O texto só é gravado depois de **Salvar**. Segredo mostra só os quatro últimos sinais. PIN nunca vai ao celular.
- T3. O pareamento do companion fica em **Perfil › Celulares** e em **Ajustes › Conta e serviços › Celulares**: conectar, ver, chamar e desconectar, com o que dá para fazer e as dúvidas. Os dois usam `companion.c`. (Dono, 25/12)
- T4. Só quem está com o controle permite um celular. O foco começa em "Agora não" e Voltar nunca permite. Desconectar pede dois OK.
- T5. A folha "Digitar pelo celular" já pareia ali mesmo quando não há celular; não precisa de outro atalho.
- S1. O Sense dos Ajustes é local, por regras (português, inglês e espanhol), sem servidor. Pedido claro muda e oferece Desfazer; dúvida nunca muda nada.
- S2. Nunca mudam por frase: conta, perfis, controle parental, idioma do app, P2P, sincronização, envio de registros e resolução da interface.
- S3. O Sense completo usa o mesmo motor (`ajustes_sense_entender` e `ajustes_sense_mudar`, PR #1410). Ali a conversa também é sobre filmes: com "filme", "série" ou "mostra" na frase, só "liga" e "desliga" mudam algo. A frase entendida pela TV não vai ao servidor, e o servidor não consegue acionar o motor.

## 6. Imagens

- I1. Os cartões de "O que o Nuvio faz?" usam cenas 3D geradas, todas com a mesma direção de arte e sem texto. (Dono)
- I2. **22 de 22 prontas.** Em 27/12/2026, os cartões `cor`, `legenda-silenciar` e `pausa` receberam imagens de 1024 × 556 em `deploy/app/art/ajustes/tour`.
- I3. O modelo é o de imagem do Gemini, para manter o conjunto. A OpenAI fica de reserva. (Recomendação)
- I4. O dono gera e escolhe as próximas, menus incluídos, pelo catálogo. O que muda conforme o valor escolhido tende a ficar como prévia viva: imagem fixa perderia isso.
- I5. Imagem nova **não entra sozinha no app**: precisa ser recortada, posta no código e conferida.
- I6. A textura é lida antes do `discard` no shader da arte. Depois dele, a GPU punha pontos claros nos cantos arredondados.

**Catálogo** (fora do repositório, em `/Volumes/Cache - 2/Nuvio/images/ajustes-menus/`):

```
python3 -I servidor.py        # abre em http://127.0.0.1:8765
decisoes.json                 # Gerar, Manter, prompt editado, observação
novas/<id>.<ext>              # imagens enviadas
gerador/                      # prompts e extração do mapa
```

Prompts dos 22 cartões: `images/ajustes-tour/PROMPTS.md`.

## 7. Onde mexer

| Para mudar | Arquivo |
|---|---|
| Emblema de menu | `tools/ajustes-pecas/7-emblemas.js` |
| Desenho de um valor | `tools/ajustes-pecas/10-valores.js` |
| Cena de uma opção (`c_<OPCAO>`) | `tools/ajustes-pecas/9-cenas-*.js` |
| Regra de cor dos emblemas | `umaCor`, em `tools/ajustes-pecas/gerar.mjs` |
| Foco: superfície e letra | `foco_papel` e `foco_tinta`, em `src/fluxo00_ui.h` |
| Foco: quanto cresce | `tfCresce`, em `src/folhatv.h` |
| Foco: vizinhos apagados | `r2Apaga`, em `src/ajustes_r2.inc` |
| Cor | `tools/tokens/pencil-vars.json` |

- Nunca editar `src/ajustes_pecas_dados.inc` à mão. Gerar com `node --no-warnings --expose-internals tools/ajustes-pecas/gerar.mjs` e rodar `tests/ajustes_pecas.sh`.
- Cor nova: token e `python3 tools/tokens/gen-nv-tokens.py`. Sem hex solto no C.
- Opção nova: sempre no fim do enum e das tabelas.
- Texto novo: `src/idioma_tab.h` e `python3 -I tools/idiomas.py --sincronizar`. Antes de apagar um texto, procurar em `src/novidades/`.

## 8. Em aberto

**Decisão do dono**

- [ ] Publicar a parte de servidor **deste PR**. Em 25/12, a página no ar era igual à `integracao/2.1` e não conhecia `chamar_texto`: sem isso, "Digitar pelo celular" cai em "O celular não respondeu". São `servidor/juntos` (`tools/juntos-publicar.sh`) e `servidor/recomendacoes`.
- [ ] Quando tirar o #1385 do rascunho.

**Decidido em 25/12**

- O motor do Sense dos Ajustes vai para o Sense completo, em PR separado.

**Trabalho que falta**

- [ ] Ver e medir em TV real. **Nada deste PR foi conferido em TV.** Meta: p95 ≤ 16,7 ms e p99 ≤ 33,3 ms.
- [x] As três imagens de I2 foram conferidas no tour nativo em 27/12/2026.
- [ ] Gravações, Acertar a miniatura, Gerenciar add-ons, PIN e os avisos de sem internet que restam.
- [ ] Estilo do foco no resto do app (Biblioteca, título, Guia). Em outro PR, depois da branch do player.
- [ ] Trazer da branch do player as 29 traduções do Estilo do foco.
- [ ] Traduzir os demais textos novos. Fora português e inglês, a maioria aparece em inglês.
- [ ] Criar na biblioteca do Pencil os tokens `motion-aj-*`, `aj-peca-*`, `aj-marca-*`, `aj-emblema-*`, `aj-fundo-*`, `aj-foco-tinta` e `aj-foco-claro-2`. **Sem isso, a próxima exportação os apaga.**

## 9. O que este documento substitui

| Documento | O que não vale mais nos Ajustes da TV |
|---|---|
| `docs/fluxos/fluxo08/rodada2/spec/MOVIMENTO.md` | placa de foco que viaja, popup que nasce da linha, contorno rosa como foco |
| `docs/fluxos/fluxo08/rodada2/LEIAME.md` | "Escolha em popup" |
| `docs/motion/README.md` | a sombra do padrão "Subir com o foco" |
| `docs/DECISOES.md`, D02 | o anel de 3 px na cor de destaque; continua valendo para cartazes fora dos Ajustes |

Os três primeiros e o `DECISOES.md` ficam na pasta de trabalho, fora do repositório.

## Armazenamento, Gravações e PIN (25/12/2026)

- Armazenamento tem três páginas: Lugares, O que vai para onde e Liberar espaço. Os números são medidos (`src/lugares.c`), num fio próprio e com prazo. Uma pasta `p2p` sem a nossa marca é da pessoa.
- As opções de cache do P2P mudaram de lugar com a mesma chave salva e seguem dependendo do P2P: soltar isso faria quem já tem um pendrive passar a receber cache sem pedir.
- Apagar pede OK duas vezes, para o mesmo item; uma seta cancela. Com um vídeo aberto, o cache de filmes não sai.
- "Apagar cache sozinho" nasce ligado, como na prancha: só com menos de 10% livres, sem vídeo e sem o motor P2P de pé.
- "Copiar os ajustes" nasce desligado. A cópia leva só o que `ajustePortavel` deixa ir para a conta: nenhuma senha, chave ou conta. Trazer valida cada valor.
- Cópia das gravações na rede por WebDAV (`https://`), porque o SMB do curl é a versão 1, que os NAS de hoje desligam. Em `http://` a senha só vai por Digest. O teste grava, lê e apaga 32 MB.
- Gravações: OK toca. A seta para a direita pede para apagar, e só o OK seguinte apaga.
- Procurar NAS: mDNS (`_webdavs`, `_webdav`, `_smb`) e as portas 5006 e 5005 (`src/nasrede.c`). Na pasta escolhida o app cria a sua, `Nuvio`, e só mexe nela.
- Certificado: não é conferido em endereço de casa; em endereço público é.
- Acertar a miniatura: a TV não deixa copiar o quadro do vídeo. Com o vídeo pausado o app guarda até 7 miniaturas em volta do ponto, a pessoa aponta a cena em que parou, e a diferença vira o ajuste (`src/acertafotos.c`).

## Fora de casa: o Tailscale dentro do app (26/12/2026)

- Só o Nuvio entra na rede, sem VPN na TV. A biblioteca é um arquivo à parte (`libnuviotail.so`, 23 MB; 9 MB comprimida) que só abre quando a pessoa conecta. Sem o arquivo no pacote, o menu some.
- Fazer a biblioteca: `tools/tailnet/build.sh lg` e `build.sh android`. Provar sem conta de ninguém: `tools/tailnet/prova.sh` (Headscale em docker).
- A telemetria da Tailscale é desligada dentro da biblioteca (`sem_telemetria.go`). Pelo ambiente do C não funciona: o Go só lê o ambiente de quando o processo nasceu.
- Android 11 ou mais novo não deixa o app usar netlink. A lista de redes vem do `getifaddrs` (`redes_android.go`).
- Pedidos do app vão pelo proxy da biblioteca. O player nativo recebe uma porta local, só para `http://`: em `https://` o certificado é do nome do servidor, e o vídeo não abre por aqui.
- Desconectar encerra a chave na conta e apaga a pasta `tailnet`. O nome da TV continua na lista da conta até a pessoa remover.
- Samsung e iPhone não têm a biblioteca: o menu não aparece.
- O aviso de pendrive novo não muda nada sozinho. Procurar o pendrive grava uma prova nele; por isso só se procura quando a lista de discos montados muda.
- Ajustes travados: página inteira, sem os Ajustes por trás. A conferência é a mesma de `ajustes_ux_perfil.inc`. Ela não abre o teclado do app, que escondido engoliria as teclas.

## Conta e serviços e conexão ao Plex (27/12/2026)

- A confirmação de saída começa em “Continuar conectado”. O banner mostra o perfil ativo e só confirma sincronização após um ciclo aplicado a esse perfil, sem pendências.
- “Padrão do aplicativo” indica que não há endereço personalizado. O campo de edição recebe só o endereço gravado pela pessoa. O botão de restauração e o campo vazio removem essa preferência e preservam o endereço fornecido pela build.
- Se a rede falhar antes de o Plex emitir um código, a tela tenta novamente ao detectar o retorno da conexão. Se não houver outro tráfego, aguarda 5, 15, 30 e depois 60 segundos entre tentativas. Mudar de tela cancela a espera. A seleção de outra ação suspende a tentativa. Um código já exibido ou expirado continua exigindo ação manual.
- As 38 mensagens de Perfil e serviços e as duas novas mensagens de servidor e reconexão têm tradução nas 30 tabelas. A validação automática confere as tabelas, sem revisão linguística por falantes de cada idioma.
