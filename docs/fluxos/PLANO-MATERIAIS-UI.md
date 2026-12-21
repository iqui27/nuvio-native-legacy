# Plano 2 · Materiais e componentes: da prancha ao código, certo na primeira vez (TV)

Data: 11/12/2026 · Escopo: só TV · Prazo: 1 dia (24 h corridas), todas as máquinas em paralelo · Barreiras automáticas: 2

Um fluxo único para Vidro, Sólido e os componentes da lib chegarem ao código C iguais à prancha,
sem rodadas de correção em série. Substitui as frentes de tokens, materiais e paridade do
`PLANO-ANALISE-BUILD-FINAL.md`.

## Quanto tempo demora, de verdade

**1 dia (24 h corridas), junto com o Plano 1, usando todas as máquinas ao mesmo tempo.**
Os dois planos somados dão 1 dia, não 2.

| Hora | O que já está pronto e dá para ver |
|---|---|
| 2 | Retrato do que o código usa (script); tokens gerados; check de CI ligado; aro do chrome consertado |
| 6 | 4 componentes piloto iguais à prancha, com captura provando; tolerância calibrada |
| 14 | Todos os componentes da lib com função única e captura |
| 20 | Telas de TV usando os componentes |
| 24 | Vidro conferido na C9; fallback conferido nos emuladores Tizen 5.5 a 10; relatório; PRs abertos |

O que dá para fazer em 1 dia e por quê: cada mestre é uma sessão independente (uma função, um arquivo, um PR),
então 15 mestres são 15 sessões ao mesmo tempo. A captura também é paralela: IBM, PC Windows e VPS capturam juntos.

O único ponto que não é paralelo: **só a sessão de desenho exporta da lib** (variáveis e PNG por estado e material).
Ela começa na hora 0 e exporta primeiro os 4 pilotos. Mestre cujo PNG não chegar até a hora 14 fica para o dia seguinte,
listado pelo nome. **Pior caso: 2 dias.**
Se na hora 6 os 4 pilotos não estiverem iguais, o plano para e volta ao dono com as imagens. Não abre o lote.

## 0. Base e avisos

- Linhas citadas são de `origin/integracao/2.1` em `618eb7e26` (11/12). O checkout local está 672 commits atrás.
- «`pencil-vars.json` e `nv_tokens.h` parados desde 01/12» vale para o checkout local.
  Na origem, os dois mudaram pela última vez em `c002fe538` (05/12). De qualquer forma estão atrás da lib
  (md5 `616722bdb3b9b4b4e8d5b13513d9118a`), e é isso que o passo 1 conserta.
- Hoje 27 de 543 arquivos de `src/` incluem `nv_tokens.h`. O resto usa número solto.
- Nenhuma sessão deste plano abre `.pen`, exceto a sessão de desenho, que só exporta (variáveis e PNG).

## 0.1 Retrato: o que o código usa de verdade

Medido em 11/12 em `origin/integracao/2.1` (`618eb7e26`), por busca no código, sem confiar em documento.
Os números de chamada são contagem por linha (`grep`): servem de ordem de grandeza, não de censo.

| Pergunta | Medida |
|---|---|
| Tokens definidos em `src/nv_tokens.h` | 305 |
| Tokens usados fora do header | 210 (69%). **95 mortos** |
| Onde estão os mortos | `NV_C_AC*` 13, `NV_C_V3*` 11, `NV_C_EO*` 11, `NV_C_ADDON*` 8, `NV_C_GLASS*` 7, `NV_C_CTA*` 6, `NV_C_FLOW00*` 5, resto 34 |
| Arquivos `.c` que incluem `nv_tokens.h` | 27 de 543 (5%) |
| Chamadas de cor (`gfx_cor`, `gfx_anel`, `gfx_vidro_ou_solido`) com `NV_*` na linha | 318 |
| As mesmas chamadas com três números soltos na linha | 549 |
| Linhas com cor montada como `0x.. / 255.0f` | 300 (pior: `biblioteca.c` 31, `ctxmenu.c` 15, `menu.c` 12, `corviva.c` 12, `home.c` 11) |
| Linhas com hexadecimal de 6 a 8 dígitos sem `NV_` | 113 (inclui o que não é cor; o script separa) |
| IDs de mestre do `DESIGN.md` citados em `src/` | 0 de 15 testados |
| `DESIGN.md` × tokens: variáveis `$…` citadas que existem no JSON | 69 de 69 |
| `DESIGN.md` × tokens: cores em hexadecimal que existem no header | 38 de 39 |
| `pencil-vars.json` registra de qual lib (md5) saiu | não |

O que isso diz:

1. **Os documentos e os tokens não se perderam: batem entre si.** O que se perdeu foi a ligação com o código.
   Para cada chamada de cor com token há quase duas com número solto, e só 5% dos arquivos conhecem o header.
2. **Nenhum componente do código aponta para o mestre da lib.** Não dá para saber qual função desenha qual mestre.
   É por isso que cada tela refaz o seu.
3. **Um terço dos tokens está morto.** Sete tokens de vidro (`NV_C_GLASS*`) definidos e nunca lidos:
   o vidro do código usa números próprios.
4. Onde o `DESIGN.md` diverge do código não é nos valores: é no fallback sólido (`gfx_chrome`), nas seções que faltam
   e no mestre proibido que ainda é citado (seção 3).

O fluxo abaixo parte desse retrato. Por isso ele não cria documento: cria um script, um check e uma captura.

**O retrato vira script** `tools/tokens/retrato.py` (hora 0 a 2). Ele imprime a tabela acima, a lista de tokens mortos,
a lista de funções de mestre sem marca e, por arquivo de TV, quantas cores vêm de token e quantas são soltas.
Roda no CI e publica o número no resumo do PR. Não trava: é o placar que mostra se o uso sobe.
Token morto não é apagado por conta própria: a lista vai ao dono (apagar é decisão dele).

## 1. Por que as rodadas não acabam hoje

Quatro causas, todas conferidas:

1. **Valor copiado à mão.** A cor sai da prancha para o C digitada. Exemplo: o fallback de `gfx_chrome`
   pinta `#1A1C21` e um aro de 1 px a 22% (`src/gfx.c:5000-5001`, comentário em `src/gfx.h:709`).
   A cor não é um token `$solid-*` e o aro contraria «contorno desligado».
2. **O mesmo componente escrito várias vezes.** Cada tela desenha seu botão, sua pílula, seu painel.
   Corrigir um não corrige os outros.
3. **Prova fraca.** O revisor olha um PNG inteiro e opina. Não há medida por estado nem por material.
   Só F10 e F11 têm par Vidro + Sólido no mapa de capturas.
4. **Verde falso.** `tools/run-gates.py` marca `SKIP` quando o script da checagem não existe
   (`:606-610`) e sai com 0 se não houver `FAIL` (`:716`). Checagem que não rodou passa.

O fluxo abaixo ataca as quatro, nesta ordem.

## 2. O fluxo

```
lib (variáveis)  ──exporta──▶  pencil-vars.json  ──gera──▶  nv_tokens.h  ──usa──▶  componente C (1 por mestre)
prancha (PNG por estado e material)  ─────────────────────────compara──▶  captura do app (IBM / C9)
```

### Passo 1 · Fonte única de tokens, com geração automática

- A sessão de desenho exporta as variáveis da lib para `tools/tokens/pencil-vars.json`, junto com o md5 da lib.
  É o único arquivo de token escrito por alguém.
- `tools/tokens/gen-nv-tokens.py` gera `src/nv_tokens.h`. Ninguém edita o `.h` à mão.
- O gerador ganha uma seção para os materiais: para cada superfície (`chrome`, `ilha`, `modal`, `painel`, `chip`, `botão`),
  os valores de Vidro (tinta, densidade, desfoque) e de Sólido (`$solid-*`), lidos do JSON.
  `gfx_material_tv()` (chamado em `src/gfx.c:4998`, `:5004`, `:5009`) passa a ler só essa tabela.
- Variável nova na lib continua pedindo OK do dono (regra que já existe). Fora isso, nada para.

### Passo 2 · Um componente C por mestre, rastreado por ID

- Arquivo novo `tools/tokens/mestres.json`: uma linha por mestre da lib com
  `id`, `nome`, `funcaoC`, `arquivo`, `estados`, `materiais`.
  Os IDs saem do `DESIGN.md` (Action Button `UNmlY`, Accent Pill `eCCIH`, Glass Button `p6Ua7`,
  Glass Chip `KMFGx`, Glass Panel `zIC2k`, Glass Island `Q8Fl5S`, Glass Modal `bz7Ot`,
  Context Menu `EtWis`/`g4E0T`/`RNN9V`, Toggle `a0u0P`, Island Capsule `l7Y61`/`sJWmY`, cápsula `RPskZ`, e os demais).
- Cada mestre tem **uma** função C, marcada com `// [mestre:ID]` na linha acima.
  As telas chamam a função; não desenham o componente por conta própria.
- A função recebe o estado (repouso, foco, pressionado, desligado, selecionado) e o material vem do ajuste global.
  Não recebe cor: toda cor vem de `nv_tokens.h`.
- Migração por mestre, não por tela: escreve a função, troca todas as chamadas das telas de TV de uma vez
  (busca por desenho equivalente), abre um PR. Um mestre, um PR, um dono de arquivo.

### Passo 3 · Prova: uma captura por estado e por material contra o PNG da prancha

- A sessão de desenho exporta, para cada mestre, um PNG por estado × material (o «par exportado»).
  Guardados em `docs/fluxos/mestres/<id>/<estado>-<material>.png`.
- O app ganha uma tela de galeria de teste (só em build de teste): desenha cada mestre, em cada estado,
  sobre o mesmo fundo usado na prancha, em posição fixa. Uma tela por mestre.
- Na IBM, `cap.py` captura a galeria nos dois materiais (`NUVIO_SHOT_VIDRO=0` e `=1`).
- Comparação por recorte do componente, não da tela toda:
  - **Sólido:** cor de preenchimento contra o token; geometria (caixa, raio, espaçamento) pixel a pixel.
  - **Vidro:** geometria igual; cor em dois pontos de amostra definidos no `mestres.json`
    (um sobre fundo claro, um sobre fundo escuro). O desfoque exato não é comparado na IBM,
    porque lá a GPU é por software (llvmpipe). Uma captura por mestre na C9 confirma o vidro de verdade.
- **Samsung:** a mesma galeria roda nos emuladores Tizen 5.5 a 10 (agente `teste-tizen`, no PC Windows e na VPS),
  uma captura por mestre e material em cada versão. Prova o caminho de render da Samsung e o fallback de material
  (o que aparece quando o degrau de GPU desliga o vidro). Emulador roda em GPU de PC: **não mede fps**.
  Fps de GPU real só na C9.
- Depois da galeria, as telas dos fluxos só precisam de uma captura por tela e material para provar
  **composição** (posição e espaçamento). O componente já está provado.

### Passo 4 · Quando não bate

Uma árvore só, sem rodada aberta:

| O que a comparação mostra | Causa | Quem corrige | Onde |
|---|---|---|---|
| Cor errada no Sólido, igual em todos os estados | token desatualizado | sessão de desenho reexporta; gerador roda | `pencil-vars.json` |
| Cor certa no token, errada na tela | número solto no C | Neon troca pelo `NV_*` | a função do mestre |
| Geometria errada em um mestre | função do mestre | Neon | a função do mestre, uma vez |
| Geometria certa na galeria, errada na tela | composição da tela | Neon | a tela |
| Vidro certo na IBM, errado na C9 | motor de vidro ou degrau de GPU | Claude revisa, Neon corrige | `src/gfx.c` (`gfx_vidro`, `:4731`) |
| Falta o PNG de Sólido (ou de um estado) | prancha incompleta | pedir o par exportado à sessão de desenho | prancha |
| Prancha e `DESIGN.md` se contradizem | decisão de design | dono | `DESIGN.md` primeiro |

Regras fixas: **nunca recolorir** para imitar um material que a prancha não tem;
nunca corrigir na tela o que é do mestre; no máximo duas tentativas por item e,
se continuar errado, vai ao dono com as duas imagens lado a lado.

## 3. Consertos que entram já

| Item | Onde | O que fazer |
|---|---|---|
| Aro de 1 px e cor fora de token no fallback do chrome | `src/gfx.c:5000-5001`, `src/gfx.h:709` | usar o `$solid-*` do chrome e tirar o `gfx_anel` |
| Verde falso | `tools/run-gates.py:606-610`, `:716` | para as duas barreiras deste plano, script ausente é `FAIL`; as demais seguem `SKIP` mas aparecem no resumo |
| CI só roda a camada `portable` sem as barreiras | `.github/workflows/pr-gates.yml` | incluir as duas barreiras |
| `DESIGN.md` sem «Princípio do produto», «Material e foco» e Motion | `/Volumes/Cache - 2/Nuvio/DESIGN.md` | restaurar as três seções (decisão auto · recomendação) |
| `n3MxIM` proibido na linha 146 e usado na 412 | idem | manter a proibição; trocar o uso da linha 412 pelo mestre vigente e avisar o dono |
| Degraus de GPU sem prancha | prancha + `src/gpunivel.h` | uma prancha por degrau que muda o que se vê: 0 (vidro completo), 2 (sem frost), 4 (sem vidro). Os degraus 1 e 3 entram se a diferença aparecer no PNG (decisão auto · recomendação) |

## 4. As duas barreiras automáticas

| # | Barreira | Onde roda | Falha quando |
|---|---|---|---|
| 1 | Tokens: `gen-nv-tokens.py --check` e auditoria de número solto | CI, em todo PR | o `.h` não bate com o JSON, ou há cor em hexadecimal ou `0x../255` nas funções marcadas com `[mestre:ID]` |
| 2 | Galeria: captura por mestre × estado × material contra o PNG exportado | IBM, em PR que toca mestre, token ou `gfx*` | diferença acima da tolerância calibrada (seção 5), ou falta de PNG ou de captura |

A barreira 1 olha só as funções de mestre e os arquivos já migrados. O código antigo fora do escopo não trava.
Todo o resto é relatório: revisão `/impeccable` (subagente `sonnet`, só PNG), cobertura do mapa de capturas,
contagem de arquivos que ainda não usam `nv_tokens.h`, capturas de tela inteira dos fluxos, confirmação do vidro na C9.
P0 e P1 do revisor voltam como tarefa; não bloqueiam merge de outro mestre.

## 5. Tolerância calibrada com divergência plantada

Antes de a barreira 2 valer (hora 2 a 6, na IBM, junto com os pilotos):

1. Capturar a galeria duas vezes sem mudar nada. A diferença entre as duas é o ruído; a tolerância fica acima dele.
2. Plantar seis erros, um de cada vez, em um build de teste: cor do Sólido 2/255 fora; raio 1 px maior;
   espaçamento 1 px fora; aro de 1 px ligado; tinta do vidro 3% fora; estado de foco sem o realce.
3. A tolerância é o maior valor que ainda acusa os seis. Se algum erro passar, o método muda
   (recorte menor ou ponto de amostra novo), não a tolerância.
4. Os seis builds plantados ficam como teste permanente da barreira: ela tem de falhar nos seis.

O mesmo número serve à barreira de imagem do Plano 1.

## 6. Cronograma de 1 dia, por máquina

Regra: um mestre, uma sessão, uma worktree, um PR. Ninguém espera ninguém, fora a exportação da lib.

| Máquina | Hora 0 a 2 | Hora 2 a 6 | Hora 6 a 14 | Hora 14 a 24 |
|---|---|---|---|---|
| Sessão de desenho (Mac mini, Pencil) | Exporta variáveis + PNG dos 4 pilotos | Exporta PNG dos demais mestres | Pranchas dos degraus de GPU; pares que faltarem | Seções do `DESIGN.md` |
| IBM Ephemeral (48 CPUs) | `retrato.py`; gerador com tabela de materiais; conserto do chrome; verde falso; barreira 1 | Galeria de teste; `mestres.json`; 4 pilotos em 4 worktrees; calibração (seção 5) | Uma worktree por mestre restante, todas juntas (Neon escreve); galeria a cada PR | Troca das chamadas nas telas, uma sessão por fluxo, em paralelo; captura por tela e material |
| PC Windows (RTX 3080 Ti) | Sobe emuladores Tizen 5.5 a 10 | Galeria dos pilotos nas 6 versões | Galeria de cada mestre nas 6 versões, em paralelo | Telas inteiras nas 6 versões |
| VPS Oracle | Emulador Tizen (KVM) de reserva | Segunda fila de capturas | Revisão `/impeccable` dos PNG (subagente `sonnet`), em lote | idem |
| C9 (uma só, fila dividida com o Plano 1) | — | Vidro dos 4 pilotos | — (Plano 1 usa) | Vidro de cada mestre, uma captura por mestre |
| Mac | Só orquestra e revisa diff | idem | idem | Relatório |

Dependência com o Plano 1: os dois mexem em `src/gfx.c`. O Plano 1 toca funções de preenchimento
(`gfx_degrade`, `gfx_sombra_caixa`, `gfx_brilho_gerar`); este toca `gfx_chrome` e `gfx_material_tv`.
Funções diferentes, PRs pequenos. A C9 é dividida por horário, como na tabela.

## 7. Fora de escopo e pendências para o dono

- Celular, desktop, retrato, Duo e tvOS: parados.
- Samsung física: não existe e não entra. Tizen é coberto pelos emuladores 5.5 a 10: render e fallback de material, sem fps.
- Movimento: este plano prova o estado parado de cada material. Os quadros de animação continuam obrigatórios
  e seguem a regra atual (frames + prova na C9); não foram cortados, só não são tratados aqui.
- Decisão que só o dono toma: variável nova na lib; apagar `[spec]` antiga; contradição entre prancha e `DESIGN.md`.

## Resumo

0. Prazo real: 1 dia junto com o Plano 1 (pior caso 2), com IBM, PC Windows, VPS, C9 e sessão de desenho em paralelo. Retrato medido: tokens e `DESIGN.md` batem entre si, mas o código usa número solto em quase 2 de cada 3 cores, 95 de 305 tokens estão mortos e nenhum mestre é rastreável.
1. Fluxo único: lib → `pencil-vars.json` → `nv_tokens.h` gerado → uma função C por mestre → captura contra o PNG da prancha.
2. Token nunca é digitado no C: o gerador escreve também a tabela de Vidro e Sólido por superfície.
3. Cada mestre da lib tem uma função marcada `// [mestre:ID]` e uma linha em `mestres.json`; tela não redesenha componente.
4. Prova por mestre × estado × material em uma galeria de teste, na IBM; o vidro é confirmado na C9.
5. Quando não bate, uma tabela diz de quem é: token, mestre, tela, motor de vidro ou prancha. Nunca recolorir; faltou Sólido, pede o par.
6. Só duas barreiras: tokens (gerado e sem número solto) e galeria (com tolerância calibrada por seis erros plantados).
7. Consertos imediatos: aro de 1 px e `#1A1C21` do `gfx_chrome`; verde falso do `run-gates.py`; seções do `DESIGN.md`; prancha por degrau de GPU.
8. Um dia: hora 2 tokens e barreiras, hora 6 quatro pilotos, hora 14 todos os mestres (uma sessão por mestre), hora 20 telas, hora 24 C9 e Tizen.
9. Revisão `/impeccable` e mapas de cobertura viram relatório, não trava.
10. Sem aprovação humana no meio, salvo variável nova, apagar `[spec]` e contradição de design.
