# Plano 2 · Materiais e componentes: da prancha ao código, certo na primeira vez (TV)

11/12/2026 · Só TV · Duas barreiras automáticas · Análise estática de `origin/integracao/2.1` em `9d578cb18`

**Agora:** gerador, CI, correção de `gfx_chrome` e prova do fallback, em paralelo ao [motor](PLANO-OTIMIZACAO-C-OPENGL.md). **Só após os lotes:** refatoração por mestre, galeria completa e prova por tela. O lote de fluxo tem prioridade em qualquer conflito. A meta de 24 h é para a rodada simultânea atual, não para concluir a integração.

Para aprovar de uma vez, comparar o **mesmo estado**, na mesma composição, com uma referência identificada.
A galeria isola o mestre. A tela prova posição, foco e movimento no contexto. A C9 confirma o vidro real.
Uma imagem parecida na IBM não substitui nenhuma das outras duas evidências. Este plano descreve o que executar;
não apresenta como medidos resultados de builds, capturas ou tempos que ainda não rodaram.

## 1. Retrato do que o código usa

A fonte da regra é o `DESIGN.md` restaurado do acervo da UI; a da imagem, `review-exports/` na revisão aprovada.
A lib informada pela sessão de desenho é `616722bdb3b9b4b4e8d5b13513d9118a`. Usar só exportações e metadados,
sem abrir `.pen`. Reproduzir o retrato na IBM no SHA de cada PR. Não criar outro documento manual de cobertura.

| Pergunta | Resultado no SHA acima | Limite da leitura |
|---|---|---|
| Quantos tokens existem? | 305 definições `NV_*` em `src/nv_tokens.h`, uma é `NV_TOKENS_H`; 304 valores. | Não contar a guarda como token. Última alteração do conjunto gerador/JSON/header: `c002fe538`, 05/12. Não há MD5 da origem no JSON. |
| Quantos chegam ao código? | 216 nomes referenciados nos demais `src/*.{c,h,inc,m}`; 89 sem referência, dos quais 88 são valores. | Palavra exata, sem comentários ou strings. Referência não prova execução nem uso no papel certo. |
| Onde procurar desuso? | `NV_C_AC*` 13, `V3*` 11, `EO*` 10, `ADDON*` 8, `GLASS*` 7, `CTA*` 6, `FLOW00*` 5; demais valores 28. | Candidatos. Verificar aliases, geração, variantes e plataformas antes de qualquer conclusão. Não apagar. |
| Inclusão do header | 19 de 545 `.c` o incluem diretamente. 27 arquivos de `src` mencionam `nv_tokens.h`, contando outras extensões e menções textuais. | Inclusão indireta existe. Não é porcentagem de UI tokenizada. |
| Guia contra exportação | 69 dos 70 nomes `$…` concretos estão no JSON. Rastrear `$status-warn`. Dos 41 RGB de seis dígitos, 38 aparecem no header. | `#7F7F81` foi substituído. `#F4F5F7` do foco e `#181A1F` do lobby precisam de origem por papel. Valor igual não prova vínculo. |
| Rastreabilidade dos mestres | Nenhum dos 14 IDs amostrados aparece literalmente nesse código | `UNmlY`, `eCCIH`, `p6Ua7`, `KMFGx`, `zIC2k`, `Q8Fl5S`, `bz7Ot`, `EtWis`, `g4E0T`, `RNN9V`, `a0u0P`, `l7Y61`, `sJWmY`, `RPskZ`. Ausência de marca não prova ausência de implementação. Outros IDs, como `U2RMx`, `W1WJJ` e `rngsC`, já aparecem em comentários. |

Os sete `NV_C_GLASS_*` sem referência são `CTA_BASE`, `FG_4`, `FG_5`, `FG_6`, `FG_7`,
`VIVID_OCHRE_STROKE` e `VIVID_OCHRE_TEXT`. Não concluir que o motor não usa vidro: há outros tokens e perfis locais.
Também não há equivalentes nominais gerados para `CTA_FOCUS_BASE`, `SHADOW_CTA_FOCUS` e `SHADOW_ISLAND_*`.

### Chamadas de cor: contar argumentos, não linhas

Em `src/*.c` e `src/*.inc`, remover comentários e literais de texto preservando linhas; excluir declarações e definições.
Balancear parênteses, chaves e colchetes; separar só vírgulas externas, inclusive em chamadas multilinha e `GfxRect` composto.
Ler o RGB a partir dos índices 2, 3 e 4 respectivamente (primeiro argumento = 0). Classificar uma vez por chamada:

| API | Chamadas | RGB literal | Token direto | Mista | Outras expressões |
|---|---:|---:|---:|---:|---:|
| `gfx_cor` | 2.647 | 1.603 | 95 | 8 | 941 |
| `gfx_anel` | 243 | 104 | 41 | 0 | 98 |
| `gfx_vidro_ou_solido` | 46 | 42 | 2 | 0 | 2 |
| **Total** | **2.936** | **1.749** | **138** | **8** | **1.041** |

- Literal: três constantes numéricas, inclusive hexadecimal e divisão por 255, com aridade conferida.
  Direto: `GFX_TOK_RGB(A)` sobre `NV_C_*` ou canais R/G/B do token. Mista: menção ao token sem esse padrão direto.
- Entre as duas classes inequívocas, `138 / (138 + 1.749) = 7,31%` diretas. **Não é o percentual da UI de TV**:
  há condicionais de outras plataformas, wrappers (`teSpecCor`, `corRet`), acento, arte, componentes dinâmicos e outras APIs.
  As 1.041 expressões restantes não são automaticamente dívida. Antes do merge do Guia (`0e1bf4a86`), o mesmo método dava 2.974 chamadas,
  1.789 literais, 136 diretas e 215 nomes usados. A variação é de código, não uma medida de cobertura em execução.
  Contar só linhas com `NV_C_` ou três floats não distingue os argumentos e tem sobreposição.
- Para orientar a inspeção, abaixo estão **literais / diretas / mistas / outras** nas três APIs, não a nota da tela.

| Arquivo | Contagem | Arquivo | Contagem |
|---|---:|---|---:|
| `guiav5ui.c` | 71 / 1 / 0 / 9 | `detail.c` | 76 / 0 / 0 / 38 |
| `ajustes_ux_secoes.inc` | 68 / 0 / 0 / 21 | `guia.c` | 63 / 0 / 0 / 23 |
| `dicascontrole.c` | 44 / 6 / 2 / 15 | `ajustes_ux_previa.inc` | 38 / 0 / 0 / 22 |
| `novidades170.c` | 37 / 0 / 0 / 14 | `salvospainel.c` | 32 / 0 / 0 / 34 |
| `botoes.c` | 3 / 0 / 0 / 8 | `ctxmenu.c` | 17 / 0 / 1 / 16 |
| `gfx.c` | 13 / 0 / 0 / 24 | `home.c` | 22 / 1 / 1 / 17 |
| `homem6.c` | 1 / 0 / 0 / 5 | `ilha.c` | 30 / 6 / 0 / 22 |
| `login.c` | 0 / 2 / 0 / 6 | `plrui.c` | 25 / 0 / 0 / 7 |
| `teclado.c` | 8 / 0 / 0 / 16 | `guiav5_doca.inc` | 3 / 1 / 0 / 1 |

**Automatizar em `tools/tokens/retrato.py` (a implementar).** Publicar no resumo do CI, sem travar a árvore histórica.
**Como medir uso real, não só ocorrências:** no script, ler as unidades da build TV e as assinaturas dos helpers. Resolver macros, aliases e passagem por argumentos até a origem da cor, inclusive chamadas multilinha. Contar uma vez cada chamada por superfície: token, literal, dinâmica legítima (arte/acento), mista ou não resolvida. Mostrar por fluxo o total de cada grupo e a fração token/(token + literal), sem esconder os demais. Cruzar com contadores por ponto de desenho nas cenas de teste para separar código presente de caminho executado. Repetir para raio, espaçamento e tipografia por papel, não por simples igualdade numérica.

Cruzar o inventário exportado de mestres e instâncias com funções, chamadores TV e estados observados. Separar sem instância, sem vínculo C e sem execução na amostra. Para tokens, excluir guardas e comentários e distinguir uso via macro de uso direto. Reportar candidatos mortos, desvios de `DESIGN.md` por papel e duplicações, sem apagar nada. Migrar primeiro os papéis repetidos com maior uso observado, não os arquivos com mais linhas.

### Por que o desvio se repete

1. O mesmo RGBA foi redigitado em vários lugares. Às vezes nem um token existente representa o papel correto.
2. Uma pílula, um botão e um chip têm forma parecida, mas regras de foco distintas. Copiar por aparência espalha o erro.
3. Um PNG de tela inteira dilui um aro de 1 px, não identifica estado e pode nem mostrar o ramo Sólido.
   O mapa antigo só documentava pares em F10/F11; as duplas VOD atuais mostram por que o recenseamento precisa ser automático.
4. O executor deixa um script ausente virar `SKIP` e pode devolver sucesso. O resultado deve dizer o que executou.

## 2. Agora · do token ao material efetivo

```text
lib exportada → pencil-vars.json → gen-nv-tokens.py → nv_tokens.h + tabela por papel → função do mestre
PNG aprovado  → referência por ID/estado/material → galeria → tela composta → resultado único com recortes
```

1. **Fonte única.** Consumir a exportação da lib fornecida pela sessão de desenho. Normalizar as variáveis automaticamente em `tools/tokens/pencil-vars.json`, manter a identidade da exportação no resultado do job (não inserir metadados como variáveis), executar `tools/tokens/gen-nv-tokens.py` e gerar `src/nv_tokens.h`. O `--check` já existe (`tools/tokens/gen-nv-tokens.py:103-111`). Gerar a tabela de papéis Vidro/Sólido a partir dos tokens exportados, comparando a origem de cada campo com `matPerfilTv` (`src/gfx.c:4490-4538`). Nada de editar o header ou inferir cor da imagem.
2. **Chrome.** O comentário antigo está agora em `src/gfx.h:710`, não em 695. `gfx_chrome` retorna em `src/gfx.c:5019` na TV. O `#1A1C21` e o aro branco fixo de 1 px a 22% (`:5021-5022`) pertencem ao caminho legado posterior. Corrigir o contrato do helper compartilhado: retirar a cor avulsa e o aro decorativo fixo do fallback e atualizar o comentário. Para a TV, verificar o perfil `GFX_MAT_CHROME` (`:4501`) e o ramo Sólido efetivo (`:4709-4718`), inclusive sobre vídeo e com contorno desligado. Não remover a luz de canto `u_rim`, o foco funcional nem a borda explicitamente habilitada. Provar o caminho chamado, não só o diff do legado.
3. **CI sem verde falso.** Em `tools/run-gates.py:583,606-610,637,716`, script esperado na camada selecionada e ausente deve produzir `FAIL` e saída não zero. Testar com arquivo ausente em cópia isolada. Na camada `portable` de `.github/workflows/pr-gates.yml`, exigir o gerador e estender a auditoria existente (`tools/run-gates.py:516,599`) para RGB em floats, inteiros divididos por 255, hex e demais valores de estilo sem token. **Só linhas adicionadas pelo PR contra o merge-base**: usar o contexto para entender a chamada, mas apontar apenas o literal novo. Linha antiga intocada, arquivo inteiro e árvore inteira nunca bloqueiam por dívida prévia. Excluir coordenadas, cálculos, constantes não visuais e comentários. Provar com uma tripla nova que falha e uma preexistente que não falha.

### O que entra na tabela gerada

- Para chrome, ilha, modal, painel, chip, botão, controle e controle aninhado: papel, material, origem da tinta,
  densidade, desfoque, opacidade, sombra e luz de canto; distinguir fundo estático, vídeo, vidro sem fosco e Sólido.
  Incluir raio, espaçamento, fonte, peso e métrica de foco onde a lib os fornece. Preservar o tipo e o alfa RGBA.
- `src/gfx.h:329-337` fornece os seletores de canais. A expressão gerada deve ser verificável até o nome de origem;
  não converter arte ou acento dinâmico em cor fixa. Não supor que todo parâmetro físico seja um token de cor.
  Constantes fixas dos shaders P3 ficam no shader, com vínculo de cada `vec3` ao token exato. Não liberar GLSL inteiro da auditoria.
- Não há licença para criar variável pela proximidade do RGB. Reexportar variáveis já publicadas. Ausência real de uma
  variável necessária vai ao dono; não trocar `#F4F5F7` por `NV_C_GLASS_FG` (`#F3F2EF`) ou `NV_C_AC_GRAFITE` (`#F3F5F7`).

| Perfil de `matPerfilTv` | RGB Sólido atual, arredondado | Alfa sobre vídeo | O que comparar |
|---|---|---:|---|
| Modal `gfx.c:4492` | `#181A1F` | 0,84 | Não confundir com lobby ou `GLASS_SOLID`. |
| Chrome `:4501` | `#121316` | 0,78 | Avatar, barra e relógio, sobre arte clara/escura e vídeo. |
| Controle aninhado `:4510` | `#24262C` | 0,78 | Igual a `SOLID_CHIP` em RGB; ainda não há ligação por papel. |
| Controle `:4519` | `#1C1D22` | 0,74 | Não substituir pelo perfil aninhado. |
| Ilha `:4528` | `#121316` | 0,78 | Não inferir que toda folha use este perfil. |

`gfx_material_tv` chama `materialTv` (`gfx.c:4738-4745,4693-4736`), que aplica acento no papel FOCO antes de escolher V/S. No Sólido usa alfa 1 fora
de vídeo, ou `solVideoA` sobre vídeo, multiplicado pela animação; aro só com contorno e sem supressão.
No Vidro, registrar `foscoProv`, sobreposição, `gfx_chrome_tinta`, densidade e resolução de captura. Trocar só a tabela
não elimina desvios de quem chama diretamente `gfx_vidro_folha` ou `gfx_cor`. Registrar o caminho executado por ID.

**Ramo que ignora a cor recebida:** `gfx.c:5024-5035` redireciona `gfx_vidro_material` e `gfx_vidro_ou_solido`
na TV pelo papel escolhido pela densidade. Os quatro argumentos S de `gfx_vidro_ou_solido` nem sempre chegam à tela.
Em `guiav5_doca.inc:103-115`, `gd_material` compõe o corpo sobre o vidro, reforça o véu modal sem fosco e em S
usa `GLASS_SOLID`. A dock em movimento pode chamar `gfx_material_tv_regional` com `semCaptura` e `semOclusao`.
`gd_pilula` (`:137-148`) escolhe `GLASS_SEG_ON` nos dois lados do ternário e usa RGB avulso em repouso S.
Conferir seleção e foco contra cada variante, em vez de atribuir a diferença ao token pelo nome.

**Contraexemplo na TV:** em `juntosui.c:1936-1956`, `desenharCascaFolha` suprime o aro de V, mas S ainda desenha
`gfx_anel` branco de 1 px a 8% sobre `GLASS_SOLID`. `:1987-1989` também ignora `rimTipo` e desenha contorno inteiro.
Separar cantos e retas na prova. Conferir os divisores de `login.c:949-950` e `teclado.c:2188-2189` pela referência;
não fazer remoção global de anéis, que apagaria estados funcionais como OSK e relógio.

### Como o CI distingue mudança de dívida

- Obter o merge-base real com a branch de destino; em checkout raso trazer a base. Sem base, não declarar diff vazio.
  Extrair intervalos adicionados no lado novo, inclusive renomeações. Usar o nó inteiro para resolver o papel, mas
  atribuir a infração ao token léxico novo. Uma edição em `alpha` não torna três números RGB antigos uma infração nova.
- `audit_diff_hex` já existe, mas o aviso padrão não substitui o check estrito (`tools/run-gates.py:648`).
  Incluir chamadas multilinha, campos de estilo e helpers resolvidos; não tratar todo `float` ou máscara hexadecimal como cor.
  Relatar ambiguidade com arquivo/linha. Conferir a origem de exceções de shader, não manter uma lista de pastas isentas.
- Testes no mesmo job: gerado desatualizado, script selecionado ausente, `.inc` novo com tripla, literal dividido por 255,
  estilo hexadecimal e estilo avulso em wrapper devem falhar. Comentário, código não visual, geometria calculada,
  mudança só do texto e literal legado intocado passam. Script de camada não selecionada pode aparecer como não aplicável.

### Referências prontas, sem redesenho

- `DESIGN.md` do acervo de design: **Princípio do produto** (231), **Material e foco** (386) e **Motion** (405) restaurados. Motion reúne somente curvas já aprovadas. Aplicar aos estados e transições, não criar novas curvas.
- Origem informada: `/Volumes/Cache - 2/Nuvio/degraus-gpu.pen`, MD5 `6ea495c72793426f2767b71e3c14e9e4`. Usar somente `review-exports/degraus-gpu/`. **13/13 PNG conferidos contra `md5.txt`**: `00-legenda.png` e 12 referências (`D0`, `D2`, `D4` × `home-ilha`, `home-dock`, `folha-opcoes`, `pausa-p3`). Gate de desenho aprovado, zero P0/P1.
- Conforme `src/gpunivel.h:63-68`, distinguir degrau aplicado de configuração pedida. Visualmente D1 usa D0; D3 usa D2; D4 é idêntico ao Sólido. Exercitar os cinco caminhos, inclusive D4 automático e Sólido explícito. As quatro âncoras são referência agora e na galeria final, não substituem pranchas específicas de outras telas. Se faltar Sólido, pedir o par exportado à sessão de desenho. Nunca recolorir.

| Âncora em `review-exports/degraus-gpu/` | Fixar na captura | Erro que a cena distingue |
|---|---|---|
| `home-ilha` | Base `Y84Hh`, D21 `RPskZ` em vez de `oGLmb`, direita x1872, y31. | Luz só nos cantos, miolo e leitura do relógio. |
| `home-dock` | F04 `y12hg`, arte e véu neutro 78%, `c55sf` expandida em x1120, y40; Ilha sai. | Dois painéis simultâneos, véu ou largura incorretos. |
| `folha-opcoes` | `g9mfMB`/`baenQ`, `lA8ht` em x1232, y31, véu 45%/42% conforme material. | Aplicar indevidamente a regra genérica do véu em vez da pose. |
| `pausa-p3` | `psXxO`, mesma arte, texto, estado do player e foco. | Sombra, superfície Sense em repouso, CTA e reações. |

A entrega de desenho identifica 32 mestres na dependência das âncoras, não 32 mestres na lib inteira. Em D0 e D4
preservar os mestres sem override; D2 retira o desfoque de fundo e usa a variante sem fosco. D1 continua fosco com
uma passada; D3 alivia o orçamento sem desligar motion. D4 automático e Sólido manual devem coincidir em geometria e material.
Se D1 ou D3 mudar o que se vê, registrar o desvio contra D0/D2 e pedir referência específica, sem redefinir a regra por conta própria.

### Janela compartilhada com o motor · sem aprovação intermediária

| Meta | IBM e demais VMs disponíveis | Windows, VPS e TVs |
|---|---|---|
| H0–2 | Em paralelo: retrato, normalização, gerador e testes do CI; conferir origem dos PNGs. | Windows e VPS dividem versões de Tizen 5.5 a 10 pelo `teste-tizen`. C9 com o motor. |
| H2–8 | Corrigir chrome com o integrador de `gfx.c`; build de teste, `cap.py` e calibração nas quatro âncoras. | C9 reservada para as âncoras em bloco separado da cronometragem; emuladores exercitam shaders, render e fallback. |
| H8–18 | Comparar recortes e repetir só as combinações afetadas. Integrar pelos mesmos binários do motor. | Tizen: imagem e log, nunca fps. TCL: interação e imagem. C9 retorna ao motor. |
| H18–24 | Publicar no CI resultados, lacunas, tempo observado por captura e PRs para `integracao/2.1`. | Windows/VPS repetem rotas tocadas. Mac só orquestra. |

A janela é uma meta. Usar duração medida e capacidade dos executores para prever a fila restante. Se a referência ou o estado do app ainda depender de lote, registrar como não comprovado, sem inventar prazo ou travar os outros lotes.

## Fase final

**Começa após a integração destes lotes pendentes em 11/12**, não em uma hora fixa do primeiro dia:

- F05: falta o lote VOD; [Guia e dock](https://github.com/iqui27/nuvio-native-legacy/pull/983) já integrados em `9d578cb18`; F07: lotes 2–6; F08 inteiro; F09: C4/C5.
- F10: lote 2 e P6b; F11: depois do lote 1; F12: Rodada 3 (pilotos, motion M3/M4/M5/M7 e S17 de seis dígitos já aprovados); HUB-2 a HUB-4.

Repetir o retrato no SHA integrado. O mapa abaixo é a linha de partida, não autorização para refatorar por cima dos lotes.
Começar os quatro pilotos em paralelo: **Action Button, Glass Panel, Glass Chip e Toggle**. Eles cobrem conteúdo,
camada de fundo, estados concorrentes e geometria interna. Nada de aprovação humana entre pilotos e restante da lib.

### Passo 2 · Um componente C por mestre, rastreado por ID

- Arquivo novo `tools/tokens/mestres.json`: uma linha por mestre da lib com
  `id`, `nome`, `funcaoC`, `arquivo`, `estados`, `materiais`.
  Os IDs saem do `DESIGN.md` (Action Button `UNmlY`, Accent Pill `eCCIH`, Glass Button `p6Ua7`,
  Glass Chip `KMFGx`, Glass Panel `zIC2k`, Glass Island `Q8Fl5S`, Glass Modal `bz7Ot`,
  Context Menu `EtWis`/`g4E0T`/`RNN9V`, Toggle `a0u0P`, Island Capsule `l7Y61`/`sJWmY`, cápsula `RPskZ`, e os demais).
- Cada mestre tem **uma** função C, marcada com `// [mestre:ID]` na linha acima.
  As telas chamam a função; não desenham o componente por conta própria.
- A função recebe o estado aplicável (repouso, foco, pressionado, desligado, selecionado) e o material vem do ajuste global.
  Não recebe cor de estilo: usa `nv_tokens.h` e os papéis de material. A arte e o acento dinâmico continuam dados do tema.
- Migração por mestre, não por tela: escreve a função, troca todas as chamadas das telas de TV de uma vez
  (busca por desenho equivalente), abre um PR. Um mestre, um PR, um dono de arquivo.

**Contrato de `tools/tokens/mestres.json`** (a implementar). Gerar o índice combinando a exportação de desenho,
as marcas C e a lista de consumidores TV. Exemplo de registro parcial do piloto, não uma função que já exista:

```json
{
  "id": "a0u0P", "nome": "Toggle", "funcaoC": "ui_toggle", "arquivo": "src/ui_toggle.c",
  "estados": ["desligado", "ligado"], "materiais": ["vidro", "solido"],
  "libMd5": "616722bdb3b9b4b4e8d5b13513d9118a",
  "variantes": [], "consumidores": [], "referencias": []
}
```

- Preencher `variantes` com ID, estado e material efetivamente exportados, inclusive combinações de seleção e foco.
  Não inventar a multiplicação cartesiana de estados incompatíveis. Vazio no exemplo não vale como cobertura.
- Em `referencias`: `specId`, `variantId`, caminho PNG, SHA-256, dimensões, fundo, idioma, fonte, arte, relógio,
  região do componente e regiões de texto, sombra, cantos, retas e miolo. Em V incluir pontos em área clara e escura
  e segmentos para o perfil de contraste. Coordenadas vêm da referência, não do resultado que se está avaliando.
- No resultado de cada captura guardar a mesma chave mais `binarySha`, `artIds`, `materialRequested`, `materialEffective`,
  `effectsLevel`, backend, controle ativo, tempo de animação, exposição do vídeo e hash da imagem. Sem dados de conta ou URLs.
  O par de imagens identifica regressão; o registro do caminho identifica a causa.
- Rastrear a dependência mestre, variante, mestres aninhados e telas consumidoras. Uma variante não vira automaticamente
  uma função e uma pose de tela não vira um mestre. Reaproveitar o código existente; um único escritor por arquivo comum.
  Somar união de consumidores para token ou shader compartilhado, sem duplicar a mesma captura por PR.

### 3. Mapa de paridade · lib e código

`V` = Vidro, `S` = Sólido. Arquivos relativos a `src/`. **Citado** significa que há ID no código, não que passou.
**Candidato** indica a implementação mais próxima, sem vínculo canônico comprovado. **Não localizado** indica que a
busca não achou função equivalente, não que a funcionalidade inexista. Agrupamentos abaixo explicitam vínculos comuns;
cada ID exportado continua tendo seu próprio registro. Aplicar cada estado indicado em V e S, mesmo se o C não bifurca.

#### Botões, chip, feedback e seleção

| Mestre | Código atual | Estado, material e diferença a provar |
|---|---|---|
| `UNmlY` Action Button | Candidato `botoes.c:106,168` `desenharPilula`/`botao_pilula`, `botoes.h:32-37` | V/S primária, secundária, plana e sem aro. Alturas 72/56, laterais 36/28 e fonte 25; guia 24/500, 18×32, intervalo 14. Conferir foco global de 60 sem mudar repouso por inferência. |
| `eCCIH` Accent Pill | Candidatos `aiostreamsui.c:2808,3058` `hubPillButton`, `comecar.c:778` `pilula` | No Hub o ramo de acento não distingue `focusVal`, usa 56 e 22/600. Separar confirmação em repouso (22/800, brilho) do botão focado. |
| `p6Ua7` Glass Button | `ajustes_ux_ilha.inc:525` `ajBotao`, `ajustes_ux_desenho.inc:206` `ajNeutro` | V branco 8%, S equivalente a `#24262C`; 60/r30 mas margem 28 e texto 22 contra 32 e 21/600. Foco de acento precisa da regra de botão. |
| `W3He24` Glass Action | `botoes.c:181` `botao_disco`, `dethero.c:190` `dethero_botao`, `juntosui.c:3127-3133` | Ação circular 60×60 em `glass-key`; há discos de outras dimensões. Verificar caixa, ícone e sombra em cada material antes de unificar. |
| `yFhnG` Watch | `detail.c:7093` `heroSpec`, `dethero.c:182,190,209` `fundoFoco`, `dethero_botao`, `dethero_medir` | Assistir, Continuar e Reassistir. Fundo local `GLASS_CHIP` sem S específico, foco de acento e texto claro. Conferir cor adaptada à arte no repouso e foco atualizado. |
| `U2RMx` e variantes `JHjVZ`, `lzyv4`, `qmXKG` | Citado `aiostreamsui.c:4692,4745-4752,2864` `hubPerguntaDesenhar`/`hubModalButton`; `modal21.c:29` `modal21_botao`; `juntosui.c:1881-1894` `desenharBotaoLobby` | Hub: 60 mas `GLASS_FG` e peso 600. Modal: perigo e desabilitado, altura-base 56 (`modal21.h:10`). Lobby: `AC_GRAFITE` e sombra 4/16. Comparar repouso, foco, perigo, desabilitado e ♥ da régua; não criar um chip para ♥. |
| `KMFGx` Glass Chip | `ajustes_ux_ilha.inc:538` `ajChip`, `ajustes_ux_desenho.inc:212` `ajPilulaAcento` | 56/r28; margem 22 em vez de 28, `TXT_AJ_SEG` 20 (`text.c:393`) versus 19/600. Medir foco, ligado sem foco e desligado em V/S. Não aplicar regra de botão. |
| `VJwut` hint | `dethero.c:388` `dethero_dica` | Rótulo e setas, r8, `GLASS_CHIP` e 16/600; conferir papel de selo 700, estado inativo e fundo S. |
| `zCJtd` Undo Toast | Candidatos `aiostreamsui.c:4651` `hubToastDesenhar`, `ilhaacao.c:20` `ilhaacao_feita` | V `GLASS_SOLID`, S `SOLID_CHIP`; sucesso/aviso não provam Desfazer. Ação em modal não comprova o toast 16×28, 20/500. |
| `sC9zq` Sync Pill | `biblioteca.c:5756,5771,5884-5909` `bibWatchlistStatusTexto`/`desenhaCabecalho` | Offline, carregando, última sincronização e falha. Ícone e texto não provam a pílula 12×24, 16/500 em V/S. |
| `a0u0P` Toggle | `ajustes_ux_desenho.inc:1321,1332,1501` `triInterruptor` e `ajustes_ui_interruptor` | 60×34 com botão 24 e margem 5; outra versão 52×30. Guia 60×34, raio 18, botão branco 26, margem 4. Sem bifurcação local: provar ligado/desligado sobre linha normal e focada. |
| `rTBUI` neutro | `aiostreamsui.c:3850,3940` `secLista`, `aiostreamsui_edit.inc:679,710-719,2166` `togglePresetResources` | Badges ou setas não equivalem a toggle por recurso. Verificar seleção, foco e último recurso desabilitado; não fundir com `dSCSV` 64×36 de `juntosui.c:1918`. |

**Precedência do foco:** `DESIGN.md:393-395` substitui o foco de botão de acento em 08/12, não o de toda tecla ou chip.
Exigir `cta-focus-base #F4F5F7`, tinta `glass-bg #0B0C0E`, 60 px, 700, sombra y6/blur22 e leve escala dos shaders
`p3-cta-focus.glsl`/`p3-button-hover.glsl`. Não alterar outros estados para ocultar uma diferença no foco.
Em `review-exports/curadoria-lib/u2rmx-60/lKMre.png`, «Agora não» mostra os quatro tratamentos. Já `lib/JHjVZ.png`
na curadoria antiga é magenta. A presença de um PNG com o ID correto **não identifica a revisão correta**.

#### Superfícies, relógio, listas e navegação

| Mestre | Código atual | Estado, material e diferença a provar |
|---|---|---|
| `zIC2k` Glass Panel | `biblioteca.c:6197,6250` `desenhaFolhaModalTv`, `tela21.h:97` `t21_ilha_folha` | Candidato V/S 640/r32, mas papel modal e margem 36 versus 28. Isolar painel vazio, com conteúdo e sobre arte. |
| `Q8Fl5S` Glass Island | `tela21.h:89` `t21_ilha`, `ajustes_ux_desenho.inc:147` `ajIlhaMaterial`, `plrui.c:28` `plrui_material_s` | Geometria depende do consumidor. Confirmar r36, margem 28, sombra e ausência de aro decorativo nos dois materiais. |
| `bz7Ot` Glass Modal | `modal21.c:472,511` `desenharSuperficieModal`/`modal21_p5_desenhar_fundo` | V completo, reduzido e S; pergunta, folha e lista com larguras 840/640/760 (`modal21.h:21-23`). Verificar r36, margem 44, abertura, repouso, fechamento e retorno. |
| `g319A`, `UWhIr`, `tG9IW`, herança `J2N0z` | `ilha.c:2698,2972-3021` `ilha_desenharCorpo_`, `juntosui.c:1960` `desenharIlhaAviso` | Relógio, aviso, atividade, cartão e expansão. V/S por shader com sombra externa y6/blur18. Conferir queda e falta de fonte pelas curvas, ícone e texto. Não presumir que uma função já cubra as quatro refs. |
| `l7Y61`, `sJWmY` Island Capsule | `ilha.c:481,1292,1383` `desenharFocoRelogio`, `desenharAviso`, `desenharConteudo` | Repouso, dica, progresso, contador, +N e foco funcional branco 3. Conferir sombra 10/30 e blur 32 na variante aplicável; não copiar a borda para D21. |
| `RPskZ` D21, `p2NJb`/`gjRAI`, relógio `w9PvI` | `ilha.c:2661` `ilha_material_solido`, `juntosui.c:1858` `juntosui_desenhar_relogio`, `modal21.c:203` `modal21_p5_origem_padrao` | S desenha anel contínuo em repouso; referência exige luz de 1 px só em cantos (`u_rim` V 0,15 / S 0,19), texto 21/500. Origem do modal não prova desenho do relógio. Comparar prévias `inTkf`, `c7Z1C`, `deOLI`, `OJeZm`. |
| `rngsC` Folha | Citado `juntosui.c:1936-1956,2428,2541` `desenharCascaFolha` | Sala, configurações e convite. Verificar sombra da Ilha sem mudar a superfície da folha; corrigir aro contínuo em S, não a luz do canto. |
| `W1WJJ` Pergunta | Citado `aiostreamsui.c:4692-4757,4967-4973` `hubPerguntaDesenhar` | V `GLASS_MODAL`, S `SOLID_INFO`, 840×396/r30. Duas ações, foco inicial e alternado, sombra comum, origem e volta. Verificar 320/140 ms e fade reduzido, não salto. |
| `EtWis`, `g4E0T`, `RNN9V` Context Menu | Candidato comum `ctxmenu.c:2211,2244,2335` `ilhaCtx`, `linhaCtxTinta`, `ctx_menu_desenhar` | Não localizado vínculo individual. V/S `GLASS_ROW_FOCUS`/`SOLID_ROW_FOCUS`, largura 420–600, r32, margem 14. Guia 560/16, V denso e blur 40. Provar cada lista e confirmação sem trocar o foco de linha por CTA. |
| `MFmwI`, `d4j9G` Sidebar, DS `q9Z0u` | `menu.c:377,413,863,1465` `desenhaMaterial`, `desenhaBarra`, `tvDesenhar` | V/S recolhida, aberta, fixa e sobre modal. Moderna x48 com 88/r44 e 320/r32; Padrão fixa e conteúdo +64; Dinâmica própria. `ajustes.c:4894` não prova que ↑ sem candidato abre navegação opcional pela Ilha. |
| `T5CZlp`, `xRvkM` item | `menu.c:127-129,328,936-945` `focoLinha` e rota TV | Há linha 60/ícone 26 e rota com pílula 74/ícone 28. Guia 352×74/r37, ícone 28, texto 25/600. Cruzar layout, ativo, focado e ambos; ponto de acento não é fundo de foco. |
| `hVtOx` Dock G-04 | `guiav5_doca.inc:258-311,342,885-912,1008` `gd_doca_opcoes_passo`, `gd_doca`, `gd_pagina`, `gd_opcoes_folha`; `guiav5ui.c:3589-3607` | VM6 citado. Há curva, reversão, bloqueio de entrada e captura regional em V; S usa `gd_material`. Falta comprovar pixels e reuso do mestre. Não equiparar a `c55sf` do F04. Validar `jI4gr`, VM6 `A698H` em `jKYPb`, V/S, foco e orçamento de captura abaixo. |

#### Cartões, entrada e composições de fluxo

| Mestre ou pose (não promover pose a mestre) | Função ou consumidor atual | Prova ou lacuna |
|---|---|---|
| `LVHbV` Poster Card | `filmo.c:220` `cartaz`, `home.c:8948` `home_vitrine_cartao` | Comparar largura 184, raio 20, título 20/600, metadados 16, visto e progresso; arte faltante e foco nas duas superfícies. |
| `W8WPww`, `Fwsz8` Rail Poster | `layout.h:496-497`, `home.c:2017,9197` `pintarCartao`, `homem6.c:919` `m6_cartao` | Base 212×322, raio configurável. Validar r22 na pose, escala ~1,08 e sombra. Regra global atual vence aro de acento antigo: padrão sem aro; testar também contorno ligado. |
| `n3MxIM` Orbit | `detail_rolagem.inc:321,335,536` `rolagemCartao`, `rolagemRect`, `rolagemOrbit` | O guia atual inclui Orbit. Base C 419×236 versus cartão 420×264: medir caixa externa e arte separadas. Confirmar curva e 650 ms, reversão e reduzido. |
| `w0UoN` Title Verdict | Função equivalente não localizada; `detail_rolagem.inc:492` `rolagemResumoNotas` é parcial | Resumo de notas não prova faixa 1760/r24 com 24×40, `glass-info` e par S. |
| `mE4hf`, `S0s54R`, larga `D3ZG75` OSK | `teclado.c:2102-2128` `teSpecDesenharTecla`, `:2163` `teSpecDesenhar`; outra rota `busca.c:2244` | Repouso V `GLASS_KEY` / S `SOLID_KEY`, foco claro com tinta escura e aro funcional de acento 4. Conferir 82×82/r20, 32/500 e 32/600, tecla larga, Shift ligado/travado, sinais e atalho. |
| F00 Login e painel `LpioC` | `login.c:885,938,1098,1400,1725` `cta`, `cartao`, `desenharEstadoQr`, `desenharEmail`, `login_desenhar` | QR, e-mail, senha, validação, erro, teclado e retorno em V/S. Mesmo painel, véus e foco durante a transição; não confundir IME nativa com OSK do app. |
| F02 H-01 `srj7l`/`OiZN0`; F10 T39 `ap0OB`/`rKUtL` | `detail.c:7093` `heroSpec`, `dethero.c:276` `dethero_desenhar`, `juntosui.c:3412` | H-01 tem cinco ações, principal 267×60 e relógio até x1856. T39 usa fundo sem relógio: só a Ilha animada o desenha. Não alinhar à força com x1872 de outra pose. |
| F05 lateral `lkqIl`/`qE9CD`/`e51DcC`, refs `DgpOG`/`dJvN0`/`e1x0M9` | `guiav5_doca.inc:841,853` `gd_lado_linha`, `gd_lado`; catálogo VOD `guiav5ui.c:1148,1166-1174` | Não presumir mesma lateral. Comparar normal, ativo e foco de `iDjFj` e Kids. Verificar contadores e kicker `glass-fg-66`/`88` em V/S, não o cinza antigo. |
| V-06 `gEhQj`/`xSDLc`; V-10 `tJ3Bl`/`vPYjk` | `guiav5ui.c:1274` `title_screen`, `app.c:11206` | Série e episódios não provam Retomar antes do player. Não localizada pose própria de V-10. Usar `T1:E4` no rótulo, deixar nomes brutos. |
| V-11 `N7WE0R`/`R9qxoe`; V-12 `x5L0u5`/`A8jTY`; V-21 `rUESx`/`oHP3Y` | `guiav5ui.c:1082,1148,1177,1348` `vod_filter`, `catalog`, `kids_screen` | Filtrado, vazio e Biblioteca Kids são três provas. Grade atual de até seis itens em três colunas não prova painel 452 + cinco colunas. Verificar ausência de Fontes, PIN e nota adulta e foco sem aro. |
| V-19 `RLIVo`/`emibU`, mestres `BUAiF`/`audYH`, refs `bT7WG`/`QuAs5` | `streams.c:8575,8892` `corpoFolha`, `juntosui.c:2334-2344` `salaFolhaDesenhar` | Confirmar largura 680 no ramo F10, sem inferi-la para todo VOD. Lista, sala, filtros, vazia, troca de aba, foco e retorno em V/S. |
| `QqxSr` filtros | `streams.c:7892,8780-8792` `chipFolha` e `corpoFolha` | PNG da promoção F11 mostra disco, «Só MP4» claro e «Em cache» com ícone. F10 chama discos sem rótulo; fora dele há ramo de acento. Provar V/S focado, ligado sem foco e desabilitado. |
| `Xryho` fontes ocultas | `streams.c:8793-8805,9227-9237` `corpoFolha` | PNG distingue aviso passivo «2 ocultas para esta TV» e ação clara para desfazer filtro. No código são ramos distintos. Comparar contagem, foco, ícone e recuperação, não só o texto. |
| V-20 `fNfB1`/`GRQrG`, P3 `psXxO`, ref `oXSFq` | `pausao.c:407,597,649-680` `pausao_desenharCorpo_` | Conferir base V/S, editorial, Trakt, Sense em repouso/foco, CTA e reações. Fallback de avatar extrai um caractere; testar pose com duas iniciais. |
| F06 `jP8mI`, `inFMr` | `ctxmenu.c:626,649-661,2983` `montar`, `desenhaLista`; `biblioteca.c:6250` `desenhaCompartilharTv` | Lista privada abre com Cancel; pública, QR e URL com mesmo destino e Done em foco. Origem Trakt não prova escrita/publicação de Coleções Nuvio. Não expor URLs no relatório. |
| F06/F07/F08 linhas e mural | `biblioteca.c:4861,5329` `desenhaLinhaTitulo`/`desenhaLinhaLista`, `diarioui.c:1227,1606-1616` `desenharMural` e consentimento, `ajustes_ux_desenho.inc:1435,201` `ajDesenharLinha`/`ajFocoLinha` | Sem ID único confirmado. Linha V/S, normal, foco claro sem inversão, modal por cima e retorno. No Diário distinguir conta confirmada, carregando e falha antes de habilitar envio. |
| F09/Hub referência local `nPaio` | `aiostreamsui.c:3737,3850,3928,2769` `sidebar`, `secLista`, `hubFocusSurface` | Sete seções, ativo e foco distintos; suspender foco sob Pergunta e devolver ao fechar. Não presumir mestre compartilhado com F08. |
| F10/F11 sala e player | `juntosui.c:1908,2191` `desenharLinhaFolha`/`desenharLugar`, `player.c:11158` `barraProgressoF11` | Verificar lugar vazio/ocupado e retorno à lista. Barra usa altura 6/8 no C, regra global 4 px cinza e branca sem acento. Medir trilho, buffer, capítulos, progresso e logos em repouso/foco (~52%/78%). |
| F12 `epvBG` e S17 | `perfil.c:924` `clickAmigoBotao`, `pessoas.c:515` `abrirTeclado`, `recenviar.c:926` `desenhaCodigo` | Letras ou caixas alfanuméricas não comprovam S17 de seis dígitos. Cobrir vazio, parcial, completo, falha, correção e retorno em V/S, incluindo M3/M4/M5/M7. |

Referências diretas dos filtros: `review-exports/curadoria-lib/f11-promocao-1012/lib-mestres/QqxSr.png` e `Xryho.png`.
Na curadoria anterior, `lib/vXc7E.png` mostra foco externo de Sense e `lib/A4G90.png` um lembrete com CTA magenta;
são pistas históricas, não justificativa para substituir a promoção nova. Uma imagem de estados empilhados precisa de
caixas por variante: não comparar o PNG inteiro contra uma única tecla ou botão. Procurar também por metadados de pose,
não apenas pelo nome do arquivo. Ausência de nome exato não prova referência ausente.

#### Cruzamento do inventário anterior, sem perder mestres que o guia não enumera

O levantamento de componentização `mestres.tsv` contém **51 famílias, 298 variantes distintas**, 1.397 referências
diretas e 1.791 aninhadas somadas pelos campos do levantamento. Não são contagens de telas nem de chamadas C.
Conferi os nomes das funções no SHA desta análise. `ctxmenu.c:botaoConf` e `login.c:pilula` não foram encontrados;
as linhas abaixo indicam os candidatos atuais. Para OSK e cartazes, incluir a rota nova, não só o despachante antigo.

A coluna de estados descreve **o que o inventário já nomeava**, não o que falta implementar nem o que está aprovado.
R = repouso, F = foco, D = desabilitado, E = erro, C = carregando, U = único sem estado identificado.
A contagem inclui variantes numeradas do mesmo estado. D/A = referências diretas/aninhadas. Para **cada linha**
falta comprovar o par V/S, resolver as variantes do mesmo estado e cruzar com o export vigente. Não inventar F para
um objeto não interativo; se o código oferece foco, seleção, pressão ou erro sem PNG, solicitar a pose correspondente.

| ID e família | Variantes · estados | D/A | Pontos de desenho candidatos no SHA auditado |
|---|---|---:|---|
| `tIrSg` Botão da ilha | 2 · F, R | 0/6 | `ilha.c:2262 desenharModal` · `plrui.c:163 plrui_botao` |
| `Plh2M` Botão de confirmação | 2 · F, R | 2/0 | `ctxmenu.c:2804 desenhaConfirmar` · `modal21.c:29 modal21_botao` |
| `h3JnY` Botão de login | 12 · F, R, D | 0/156 | `login.c:885 cta` · `botoes.c:172 botao_pilula_sem_aro` |
| `PgkQT` Botão de onboarding | 6 · R, F | 122/0 | `comecar.c:1222 desenha_rodape` · `botoes.c:168 botao_pilula` |
| `IeC0D` Botão de perfil | 7 · R, F, D | 42/6 | `perfilsel.c:2007 perfilsel_desenhar` · `perfisedit.c:538 perfisedit_desenhar` |
| `Evtdz` Botão do carrossel | 4 · F, R | 2/4 | `detail.c:6265 desenhaBotao` |
| `kFuRR` CTA da Home | 3 · F | 2/1 | `homevazio.c:35 homevazio_desenhar` · `vertudo.c:3321 themeHeader` |
| `HtkXg` CTA do hero | 2 · F, R | 1/30 | `home.c:6535 desenhaHero` · `botoes.c:90 botao_superficie` |
| `XsfgY` Cabeçalho de fileira | 4 · R | 79/0 | `home.c:9492 desenhaTituloFil` |
| `qXsoH` Campo de login | 10 · R | 0/64 | `login.c:1289 campo` |
| `RoGub` Campo de perfil | 5 · R, F | 10/4 | `comecar.c:985 desenha_passo1` · `perfisedit.c:538 perfisedit_desenhar` |
| `rvR1d` Cartão de amigos | 14 · F, R | 0/30 | `home.c:9197 pintarCartao` · `home.c:8986 desenhaChipAmigos` |
| `wcR9D` Cartão de provedor | 1 · U | 0/6 | `home.c:7445 desenhaAtalhos` |
| `HgB6U` Cartão de retomada | 8 · R, F | 0/102 | `continuar.c:120 continuar_desenhar` |
| `Drddh` Cartão paisagem | 5 · R, F | 0/15 | `home.c:9197 pintarCartao` · `home.c:8608 desenhaArteCard` · `homem6.c:919 m6_cartao` |
| `QAxPx` Chip | 3 · R | 20/20 | `comecar.c:1062 chip` · `badges.c:399 badge_desenhar` |
| `i3zL9` Chip PIN | 2 · R, D | 0/54 | `perfilsel.c:2007 perfilsel_desenhar` |
| `k7cBJ` Etapa de onboarding | 3 · R | 168/0 | `comecar.c:1262 comecar_desenhar` |
| `c6kRBc` Fileira | 20 · R | 75/0 | `home.c:10012 home_desenhar_` |
| `AneLi` Grade de catálogo | 3 · R | 5/0 | `vertudo.c:3777 cartazGrade` |
| `y6BHN` Hero | 26 · R | 149/0 | `home.c:6535 desenhaHero` · `home.c:5725 desenhaCopiaHero` · `detail.c:11134 carFundo` |
| `CZZGK` Ilha do relógio | 2 · R, F | 73/0 | `ilha.c:2698 ilha_desenharCorpo_` · `ilha.c:481 desenharFocoRelogio` |
| `JdHZa` Linha da sidebar | 5 · F, R | 0/42 | `menu.c:413 desenhaBarra` · `menu.c:1465 tvDesenhar` |
| `drmO2` Linha de menu | 2 · F, R | 0/53 | `ctxmenu.c:2244 linhaCtxTinta` · `ctxmenu.c:2321 ctx_menu_linha` |
| `Kaquo` Linha de onboarding | 12 · R, F, D | 112/0 | `comecar.c:867 linha_opcao` |
| `u5yIU` Linha de perfil | 9 · R, F | 0/44 | `perfisedit.c:373 linhaDe` · `perfisedit.c:538 perfisedit_desenhar` |
| `naCnB` Linha sem conta | 1 · U | 0/12 | `login.c:1725 login_desenhar` |
| `OA8yI` Marca do login | 1 · U | 154/0 | `login.c:1725 login_desenhar` · `perfilsel.c:2007 perfilsel_desenhar` |
| `DkKEc` Menu contextual | 4 · R, F | 7/0 | `ctxmenu.c:2335 ctx_menu_desenhar` · `ctxmenu.c:2804 desenhaConfirmar` |
| `YQczk` Modal da ilha | 2 · R | 2/0 | `ilha.c:2262 desenharModal` |
| `RQ2w2` Modal de perfil | 9 · R | 18/0 | `perfisedit.c:538 perfisedit_desenhar` |
| `mE4hf` OSK Key | 1 · U | 0/594 | `teclado.c:2102 teSpecDesenharTecla` · `teclado.c:2232 teDesenhar` |
| `D3ZG75` OSK Key Wide | 1 · U | 0/96 | `teclado.c:2102 teSpecDesenharTecla` · `teclado.c:2232 teDesenhar` |
| `S0s54R` OSK Key · foco | 1 · U | 0/16 | `teclado.c:2102 teSpecDesenharTecla` · `teclado.c:2232 teDesenhar` |
| `z1MXH` Paginador do hero | 3 · R | 25/0 | `home.c:6535 desenhaHero` |
| `by8YP` Painel Home vazia | 1 · U | 1/0 | `homevazio.c:35 homevazio_desenhar` |
| `PVKv6` Painel OSK | 8 · R | 12/4 | `teclado.c:1926 teclado_desenhar` · `teclado.c:2232 teDesenhar` · `teclado.c:2163 teSpecDesenhar` |
| `pDwjf` Painel PIN | 4 · R | 10/0 | `perfilsel.c:1722 desenhaPin` |
| `Nhrsp` Painel de catálogo | 4 · R | 14/0 | `vertudo.c:3321 themeHeader` |
| `LpioC` Painel de login | 30 · R | 70/0 | `login.c:1725 login_desenhar` · `login.c:1400 desenharEmail` · `login.c:938 cartao` |
| `En9MO` Painel de onboarding | 10 · R | 28/0 | `comecar.c:733 superficie` · `tela21.h:89 t21_ilha` |
| `u86IMN` Perfil da sidebar | 1 · U | 0/4 | `menu.c:413 desenhaBarra` · `menu.c:1465 tvDesenhar` |
| `o2BtJi` Pôster de Home | 3 · R, F | 9/245 | `home.c:9197 pintarCartao` · `home.c:8608 desenhaArteCard` · `homem6.c:919 m6_cartao` |
| `WcZp6` Pôster de catálogo | 2 · F, R | 0/50 | `vertudo.c:3777 cartazGrade` |
| `YoWR7` QR | 7 · R, E | 0/23 | `login.c:1725 login_desenhar` · `celbotao.c:292 celb_qr_desenhar` · `homevazio.c:35 homevazio_desenhar` · `login.c:1098 desenharEstadoQr` |
| `TNveA` Rastreador | 7 · R, F, E | 30/0 | `comecar.c:1196 desenha_passo3` |
| `XAVrO` Sidebar | 4 · Moderna, Padrão, Dinâmica | 4/0 | `menu.c:413 desenhaBarra` · `menu.c:1465 tvDesenhar` |
| `k5oh8` Skeleton de Home | 4 · C | 9/0 | `home.c:10012 home_desenhar_` |
| `tH6nb` Status de perfil | 2 · R | 6/0 | `perfilsel.c:2007 perfilsel_desenhar` |
| `hTF2z` Tecla PIN | 3 · R, F | 0/110 | `perfilsel.c:1722 desenhaPin` |
| `TO223` Tile de perfil | 13 · F, R | 136/0 | `perfilsel.c:2007 perfilsel_desenhar` · `perfilsel.c:1662 disco` |

Não somar as 51 famílias à tabela do guia: há sobreposição (`mE4hf`, `S0s54R` etc.), substituições e referências
locais. O nome `naCnB` era uma proposta D65; o despachante de Login não demonstra sua entrega. Zero referência
direta com aninhadas positivas não é desuso. Na IBM fazer uma junção **externa** por ID e revisão entre export,
`mestres.json`, chamadas TV e capturas. Emitir separadamente: somente na lib, somente no histórico, sem instância,
sem função, sem execução e sem par. Um ID histórico não reaparece como novo mestre sem confirmação de identidade.

### 4. Prova da galeria e das telas

1. A sessão de desenho fornece a exportação por mestre, estado e material. Indexar PNGs aprovados do acervo em
   `docs/fluxos/mestres/<id>/<estado>-<material>.png` ou pelo caminho original e hash no manifesto, sem duplicar
   arquivos grandes ou publicar dados privados. Vincular a revisão do guia e da lib. Nunca derivar S recolorindo V.
2. No build de teste, uma tela de galeria por mestre usa a **mesma função do app**, sem mock do shader. Fixar arte,
   área útil, fundo, relógio, tema, layout, fontes e foco. Fixar tempo e sementes, não remover animações do binário.
   Aplicar também escala de interface e o recorte do pai ao testar consumidores. Não esconder problema de overflow.
3. IBM: `cap.py`, 1920×1080 em pt, `NUVIO_SHOT_VIDRO=0` e `=1`, `NUVIO_SHOT_VIDRO_QUAL` e `NUVIO_GPU_NIVEL`.
   Verificar os valores **observados** no log. Respeitar a cópia das âncoras: Home e Dock usam texto fixo em inglês;
   reproduzir a fixture dessas imagens sem alterar traduções do produto. Opções em pt. Diferença de conteúdo não é ruído.
4. Comparar por recorte identificado. Registrar esperado, observado, diferença ampliada sem interpolação e métricas.
   Não mover automaticamente o recorte para encontrar o melhor encaixe: isso esconderia um deslocamento de 1 px.
5. C9: confirmar o Vidro por mestre, estados afetados, composições e frames de motion. Mesma arte e mesmo tempo;
   verificar também S, os cinco caminhos e a troca com a tela aberta. Medir tempo em outra execução, sem readback.
   A IBM com llvmpipe é referência reprodutível, não substituto do filtro e da apresentação no hardware.
6. `teste-tizen`: distribuir 5.5, 6.0, 6.5, 7, 8, 9 e 10 entre PC Windows e VPS. Por versão e pacote aplicável,
   captura por mestre, estado e material, log do shader, rota de composição e fallback. Anexar também o erro de link
   quando houver. TCL repete a interação e a imagem no APK release. Nenhum desses números substitui fps na C9.
7. Por fim, uma captura por tela, estado e material prova composição, não só o mestre isolado. Cruzar a navegação
   por teclas, Voltar e ponteiro com as poses; cobrir vazios, carga, erro, recuperação e foco devolvido após modal.
   Salvar consumidor, mestre e caixa antes/depois. Rodar o [Plano 1](PLANO-OTIMIZACAO-C-OPENGL.md) por tela no SHA integrado.

| Região | Medir no par | Não aceitar como prova |
|---|---|---|
| Caixa e filhos | x/y, largura, altura, raio, margem, intervalo, centro do ícone, baseline e alinhamento no mesmo referencial. | Compensar deslocamento alinhando imagens ou redimensionando só uma. |
| Interior S | No miolo plano, RGB e alfa do token; sobre vídeo comparar o composto com o mesmo fundo e a mesma opacidade. | Igualar RGB de textura sem considerar alfa, gamma, premultiplicação ou formato da captura. |
| Interior V | Amostras clara e escura, gradiente, luminância e perfil de contraste ao longo de uma borda conhecida; medir largura da transição e halo. | Dois pixels isolados para atestar o blur ou resultado de llvmpipe como GPU real. |
| Perímetro | Projetar a diferença em segmentos retos e curvas. Medir espessura, posição e continuidade de luz, divisor e aro. | Ignorar bordas inteiras por causa do antialiasing. |
| Sombra e foco | Perfil de alfa/luminância além da caixa, centro e extensão; comparar foco com repouso, texto e tinta de contraste. | Contar como foco só a mudança de cor ou confundir sombra com filete. |
| Texto e arte | Fonte, peso, altura, tracking, reticências, quebras, glifos e recorte da arte. Regra de `u9GnA` para CTA adaptado quando aplicável: contraste ≥4,5:1. | Mascarar todo o texto ou aceitar peso diferente como ruído de rasterização. |

### Motion também é paridade

- Usar `DESIGN.md:405-416`, a coreografia de cada fluxo e os frames aprovados. Capturar início, pontos intermediários
  da referência, cruzamento de foco, fim, interrupção e reversão a partir da posição visível. Repetir em reduzido e V/S.
  Registrar tempo real no log da C9 e conferir trajetória, alfa, escala, camada de origem e destino e quem recebe a tecla.
- Folha/Pergunta nasce da Ilha em 320 ms expo; saída 180 ms no F05, 140 ms no Hub/modal curto. Lateral 280 ms expo.
  Cartão para página: 500 ms `cubic-bezier(.2,.8,.2,1)`, troca de conteúdo 160 ms. Orbit: 650 ms `(.22,1,.36,1)`.
  Toast vai de −24 px até a base y1032 em 320 ms. Skeleton só em carga fria depois de 200 ms. Reduzido usa fade
  de 120 ms sem geometria intermediária nem pulso. Não confundir esse ajuste com D3 da GPU.
- VM6: dock some na abertura em 180 ms, alfa 1 a 0, +24 px para baixo. Na volta 320 ms `1−2^(−10t)` até y1032.
  Descartar entrada até alfa ≥ 0,5 (32 ms ou 60 ms reduzido), então focar Opções. Zero capturas da dock saindo ou
  oculta; no retorno até uma captura e três passadas por quadro. Testar imediatamente antes e depois do limiar.
- G-01 `eg21Y`: inspecionar `guiav5_doca.inc:173-202` `gd_capsula_desenhar` e a composição da Ilha. Só uma cápsula de prévia,
  borda direita x1872, y31, h64. O C atual (`guiav5_doca.inc:37-45,186-195`) subtrai mais 8 da âncora, usa
  y35 e h58: a caixa de repouso termina em x1864, 8 px à esquerda, 4 px abaixo e 6 px menor em altura. Não usar
  a caixa da folha expandida para validar a cápsula. Em VM16 `OJeZm`, `previa: sim` também nos seis fundos de folha, `não` nos dez VODs ativos.
  Referências de VOD: contrato `dHvSJ`, VM13 `q8nrlH`, VM14 `sSEaT` com editorial e Trakt, VM15 `d9VN1` para Kids `jHPjx`.
  Verificar V-19 com 680 px e trilha x692 de largura 4. Preservar `S01E04` em nome bruto; V-20 testa fallback «YV».

### 5. Tolerância calibrada com seis erros plantados

Usar as âncoras aplicáveis agora e os quatro pilotos após integração. Para cada backend, resolução e tipo de região,
capturar ao menos duas vezes sem mudança. Separar diferença de captura contra captura (ruído) de erro sistemático
contra o PNG aprovado. O erro do candidato não entra no cálculo do ruído. Preservar um controle correto e seis variantes
de teste permanentes e independentes, cada uma com a mesma cena, instante e estado. Não distribuir builds adulterados.

| Erro plantado, um por vez | Onde plantar | Sinal obrigatório |
|---|---|---|
| 1. Cor do Sólido +2/255 | Um canal não saturado de preenchimento plano | Desvio de canal no interior, não diluído pela área de fundo. |
| 2. Raio +1 px | Canto do painel, caixa externa constante | Diferença na curva sem acusar deslocamento do componente inteiro. |
| 3. Espaçamento +1 px | Mover só um filho | Distância entre âncoras e início do conteúdo fora do previsto. |
| 4. Aro decorativo de 1 px ligado | Trecho reto da Ilha com contorno desligado | Filete contínuo rejeitado; luz de canto do controle continua aceita. |
| 5. Tinta de Vidro +3% | Multiplicar a intensidade por 1,03, sem saturar, sobre fundos claro e escuro | Mudança no miolo e nas amostras identificadas, sem trocar o blur. |
| 6. Foco sem realce | Manter navegação e texto, suprimir tratamento visual do focado | Perda de contraste/forma/sombra identificada no estado certo. |

Para cada métrica de erro crescente escolher o maior limiar representável acima do ruído que ainda rejeite cada
negativo aplicável. Registrar unidades, ruído máximo, menor erro plantado, limiar, referência e backend. O controle
precisa passar e **os seis negativos precisam falhar** nos sinais esperados. Sem intervalo de separação, alterar recorte,
ponto ou métrica, não afrouxar para passar. Congelar antes de avaliar o candidato; reproduzir ao mudar backend ou referência.
O Plano 1 reutiliza os mesmos limites por região para equivalência visual. Mudança prometida pixel idêntica exige zero
diferença decodificada no mesmo backend. Calibração é parte da comparação, não uma terceira barreira.

### 6. Quando não bate, de quem é

Uma execução devolve todos os desvios por ID, região e estado. Conferir primeiro identidade da cena e do material.
A atribuição abaixo é uma hipótese verificável, não uma ordem para editar a primeira camada que pareça culpada.

| O que a comparação mostra | Como separar a causa | Quem corrige | Onde |
|---|---|---|---|
| Sem PNG de S ou de um estado | Confirmar revisão e par no manifesto. | Sessão de desenho exporta o par, nunca recolore. | Exportação da prancha |
| PNG e regra vigente discordam | Conferir data e substituição explícita; anexar ambos se a contradição persistir. | Dono decide; desenho registra primeiro. | `DESIGN.md`, depois lib e exportação |
| Conteúdo, relógio, versão ou material diferentes | Comparar metadados, degrau, flags, arte e foco. | Responsável pela captura. | Fixture, `cap.py`, inicialização da galeria |
| Mesma cor errada em todos os estados S | Comparar nome/valor do export, JSON e token gerado. | Desenho reexporta se a origem estiver antiga; integrador regenera. | `pencil-vars.json`, gerador e header |
| Token certo, pixel errado já na galeria | Rastrear literal, papel escolhido, mistura, tinta e alfa no ramo ativo. | Neon; Claude revisa. | Função do mestre ou perfil comum |
| Caixa, peso, foco ou sombra errados em todas as telas desse mestre | Reproduzir isolado; conferir argumentos e estados. | Neon, uma vez por mestre. | Função marcada e variantes |
| Galeria certa, composição errada | Comparar caixa passada, escala do pai, recorte e ordem das camadas. | Responsável do fluxo. | Chamador da tela, não o mestre |
| V correto na IBM, incorreto na C9 | Fixar nível e vídeo; verificar cache, região, formato e shader. | Neon no motor, revisão Claude. | `gfx.c:4693-4752`, captura e `gpunivel.c` |
| Só D2/D3 ou D4 divergem | Comparar solicitado/efetivo, caminho sem fosco, S manual e automático. | Integrador de material/GPU. | Perfil, seletor e fallback do host |
| Só Tizen diverge | Cruzar versão do host, compilação e caminho de fallback com o PNG. | `teste-tizen` reproduz; responsável do host corrige. | WGT/TPK e variante GLSL correspondente |
| Poses finais certas mas transição falha | Comparar valores intermediários e instante real de transferência de foco. | Fluxo se coreografia local; motor se relógio/interpolação comum. | Estado da transição e consumidor de entrada |
| Controle falha ou negativo passa | Analisar recorte, ruído e resolução do sinal. | Responsável pelo comparador. | Calibração, não a referência |
| CI informa sucesso sem execução | Verificar camada selecionada, script presente e código de saída. | Responsável pelo CI. | `tools/run-gates.py` e workflow |

**Uma tentativa de aprovação por candidato.** Produzir o veredito completo, sem aprovar piloto, depois mestre,
depois fluxo em reuniões sucessivas. Em falha, devolver tarefa com esperado, observado e diferença no mesmo resultado.
Corrigir a causa uma vez na camada responsável. O novo SHA reaproveita provas não afetadas com dependências idênticas
e reexecuta apenas a união dos consumidores afetados. Não repetir às cegas, mudar o PNG ou criar uma rodada de opinião.
Se a decisão for de design, encaminhar as duas imagens e a regra ao dono. Não bloquear outro lote por um item independente.

## 7. As duas barreiras automáticas

| Barreira | Onde e quando | Falha quando |
|---|---|---|
| 1. Integridade | `portable` no CI em todo PR: `gen-nv-tokens.py --check`, execução dos scripts selecionados e auditoria do diff. | Gerado divergente, script obrigatório ausente, execução inválida ou valor visual avulso **novo**. O inventário integral não bloqueia. |
| 2. Paridade visual | IBM e evidências do backend aplicável. Agora, âncoras afetadas; após os lotes, galeria e composições afetadas por mestre, token, `gfx*` ou consumidor. | Falta de PNG/captura exigida, estado incorreto, calibração inválida ou desvio além do limite. Não exigir galeria futura dos lotes atuais. |

Todo o resto é relatório: alcance por fluxo, uso de tokens, custo das máquinas, mapa de capturas, inspeção de hardware
e revisão `/impeccable` por subagente Sonnet só com PNG. P0/P1 viram tarefas; P2/P3 entram no relatório. Não instalar
um terceiro check para a C9, motion ou Tizen: anexar as provas ao mesmo resultado. Sem prova, não declarar paridade.

## 8. Execução paralela depois dos lotes

| Recurso | Primeiro trabalho após fechar a integração | Trabalho em paralelo até a entrega |
|---|---|---|
| Sessão de desenho | Associar exportação vigente e pares dos quatro pilotos. | Completar pares faltantes por mestre e pose. Sem redesenhar degraus já entregues. |
| IBM Ephemeral e demais VMs | Regerar retrato e índice, quatro worktrees dos pilotos e galeria instrumentada. | Uma frente por mestre independente, migração por consumidor, build integrado e comparações por família. |
| PC Windows | Emuladores Tizen e pilotos V/S. | Dividir versões com VPS; anexar shader, foco e fallback por rota. |
| VPS Oracle e VMs de apoio | Segunda fila de emulação e processamento das referências. | Diffs, composição e revisão independente por PNG. |
| C9 | Bloco de Vidro dos pilotos e controle dos degraus. | Uma fila com o Plano 1: imagem por mestre, telas e motion; tempos em bloco separado. |
| Mac | Orquestração e leitura de diffs. | Consolidar relatório, sem builds, harnesses ou capturas locais. |

Uma sessão, worktree e PR por mestre, integrador único nos arquivos compartilhados e no índice gerado. O motor trata
preenchimento, sombras, brilho, atlas de glifos e upload C3 já liberados. Materiais trata `gfx_chrome` e `gfx_material_tv`.
Unificar em `gfx.c` sem dois escritores. Se houver conflito, **lote de fluxo primeiro**. Devin confere e integra por PR.

Medir na primeira fila a duração real por build, instalação, captura, comparação e transferência. Publicar N concluídos/N
esperados, taxa observada por executor e a fila serial da C9. Para estimar o restante usar o caminho mais longo entre
filas simultâneas mais etapas seriais não sobrepostas. Atraso de exportação afeta só os IDs em questão. Informar custo e
pendência sem cortar escopo, inventar limite de dois dias ou baixar a meta da C9.

Só TV. Celular, desktop, retrato, Duo e tvOS seguem parados. Sem Samsung física. `v2.0.8` não é base. Metas do motor
na C9: p95 ≤ 16,7 ms, p99 ≤ 33,3 ms e zero quadros > 50 ms. Nova variável, exclusão de `[spec]`, contradição de design
ou corte de escopo exigem decisão do dono. Não há pedido pendente sobre C3.

## Resumo

1. Agora: gerador, CI no diff e chrome real de TV, em paralelo ao motor; 24 h é meta da rodada conjunta.
2. Das 2.936 chamadas examinadas, 1.749 têm RGB literal e 138 usam token direto; isso não mede toda a UI executada.
3. Fonte única: lib exportada, JSON, header, papéis de material e uma função por mestre com `mestres.json`.
4. Guia restaurado, 13 PNGs de degraus conferidos; nunca fabricar um Sólido a partir do Vidro.
5. Após os lotes: quatro pilotos, galeria completa, todas as composições, foco e motion. Lotes têm prioridade.
6. IBM e VMs comparam; Windows/VPS cobrem Tizen 5.5–10; C9 confirma vidro e mede tempos separadamente.
7. Dois controles: integridade e paridade visual calibrada com seis erros plantados.
8. Um veredito por candidato, com evidência, causa e responsável. Sem rodadas intermediárias de aprovação.
