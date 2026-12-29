# Studio 3D

O Studio combina imagens renderizadas em 3D com composição local de camadas. São 16 rostos com quatro visuais cada, oito tons de pele, seis cores de íris, 15 armações e 15 brincos. Há cinco opções de lente nas armações de grau. Os óculos escuros têm lente fixa. É possível tirar os acessórios e escolher em qual orelha usar cada brinco. Os acessórios acompanham os pontos do rosto durante o sorriso, o aceno, a risada e a piscada. Na TV, rostos, armações e brincos aparecem em páginas de duas fileiras com quatro colunas; ao chegar na borda, direita ou esquerda troca de página sem foco extra. Os índices e as receitas não mudam; fora da TV, a grade completa continua visível.

Mika, Noa, Malik e Yuna ocupam os índices de 12 a 15. As escolhas anteriores conservam seus índices. A receita `v3` reserva um dígito hexadecimal por campo. Rosto, óculos e brincos usam agora todos os valores de `0` a `f`. Para os acessórios, zero significa “Nenhum”. Uma expansão acima de 16 opções por campo exige outra versão do formato.

As oito folhas novas estão em `deploy/app/art/avatares-v2`, com dois visuais e três expressões por folha. Os pontos de encaixe em `src/avatar_kit_3d.inc` ficam separados dos dados gerados a partir dos 12 rostos originais. Para refazer as 16 miniaturas com o compositor do app, execute `node tools/avatares-studio.mjs --somente-miniaturas`. Esse modo dispensa o material externo do Fluxo 00.

O kit clássico continua acessível. A passagem do clássico ao Studio aproxima corte, tons, touca, óculos e expressão. Os fones do kit clássico ficam de fora da coleção nova. Uma foto sem receita usa uma sugestão inicial do perfil. O app não tenta reconhecer uma pessoa pela foto.

A receita `v3` e o PNG versionado ficam no armazenamento de avatar. A textura em repouso e as reações usam o mesmo conjunto de peças. O cache respeita a geração do contexto gráfico. Em movimento reduzido, a reação pode ser vista sob demanda.

## Revisão visual em TV simulada

Capturas de 1920 × 1080 do teste `tests/avatar_studio_shot.sh`. A coluna anterior mostra a seleção de Ana na base `9e6d4de67`. A nova mostra a segunda página de cada grade paginada; em Rosto, Yuna está selecionada e Malik está em foco/prévia. Óculos e Brincos mostram os últimos itens selecionados.

| Tela | Antes | Depois |
| --- | --- | --- |
| Rosto | [12 rostos](../../.evidencias/studio-21/rosto-antes.jpg) | [16 rostos em 2 páginas](../../.evidencias/studio-21/rosto-depois.jpg) |
| Óculos | [10 armações](../../.evidencias/studio-21/oculos-antes.jpg) | [15 armações em 2 páginas](../../.evidencias/studio-21/oculos-depois.jpg) |
| Brincos | [6 modelos](../../.evidencias/studio-21/brincos-antes.jpg) | [15 modelos em 2 páginas](../../.evidencias/studio-21/brincos-depois.jpg) |

**VEREDITO OK** na captura local. As páginas mostram miniaturas maiores, o indicador `n de 2` fica visível, o foco e a marca de seleção são distintos e os controles inferiores continuam acessíveis. O teste também confirma a troca de página nas bordas e os índices v3. A conferência de legibilidade à distância e de desempenho na TV física fica pendente.
