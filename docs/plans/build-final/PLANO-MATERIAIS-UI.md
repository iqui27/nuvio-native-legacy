# Plano 2 · Materiais e componentes de TV

## 1. Auditoria inicial do código real · 11/12/2026

**Agora:** gerador, CI, correção de `gfx_chrome` e prova do fallback, em paralelo ao [motor](PLANO-OTIMIZACAO-C-OPENGL.md). **Só após os lotes:** refatoração por mestre, galeria completa e prova por tela. O lote de fluxo tem prioridade em qualquer conflito. A meta de 24 h é para a rodada simultânea atual, não para concluir a integração.

Retrato de `origin/integracao/2.1` em `a0797ef0d`. Na IBM, reproduzir no SHA de cada PR com `tools/tokens/retrato.py` (a implementar). Publicar no resumo do CI, sem outro documento.

| O que foi medido | Leitura correta |
|---|---|
| 305 `#define NV_*` em `src/nv_tokens.h`; 215 nomes referenciados e 90 sem referência nos demais `src/*.{c,h,inc,m}` | Busca textual por palavra, inclui comentários e a guarda do header. Sete `NV_C_GLASS_*` sem ocorrência. São candidatos a desuso, não ordem de exclusão. Último commit do gerador/JSON/header: `c002fe538`, 05/12. |
| 19 de 544 `.c` incluem diretamente `nv_tokens.h` | 27 arquivos mencionam o header contando outras extensões. Inclusão indireta existe; não é percentagem da UI tokenizada. |
| 2.965 linhas de `src/*.c` e `src/*.inc` com `gfx_cor(`, `gfx_anel(` ou `gfx_vidro_ou_solido(`; 114 com `NV_C_` na mesma linha e 777 com três floats decimais consecutivos com sufixo `f` | Contagens sobrepostas, incluem comentários, definições e argumentos não RGB. Outras 300 ocorrências por linha de divisão por `255.0f` no conjunto de arquivos também exigem classificação. Não converter esses totais em proporção de cores. |
| Nenhum dos 14 IDs amostrados aparece literalmente nesse código | `UNmlY`, `eCCIH`, `p6Ua7`, `KMFGx`, `zIC2k`, `Q8Fl5S`, `bz7Ot`, `EtWis`, `g4E0T`, `RNN9V`, `a0u0P`, `l7Y61`, `sJWmY`, `RPskZ`. Ausência de marca não prova ausência de implementação. |
| `DESIGN.md` restaurado × exportação | Das 70 referências distintas por nome `$…` (sem prefixos de família), 69 existem no JSON; conferir `$status-warn`. Dos 41 RGB hex de seis dígitos, 38 aparecem no header. `#F4F5F7` do foco e `#181A1F` do lobby exigem rastreio por papel; `#7F7F81` é citação histórica de uma substituição, não regra a implementar. |

**Como medir uso real, não só ocorrências:** no script, ler as unidades da build TV e as assinaturas dos helpers. Resolver macros, aliases e passagem por argumentos até a origem da cor, inclusive chamadas multilinha. Contar uma vez cada chamada por superfície: token, literal, dinâmica legítima (arte/acento), mista ou não resolvida. Mostrar por fluxo o total de cada grupo e a fração token/(token + literal), sem esconder os demais. Cruzar com contadores por ponto de desenho nas cenas de teste para separar código presente de caminho executado. Repetir para raio, espaçamento e tipografia por papel, não por simples igualdade numérica.

Cruzar o inventário exportado de mestres e instâncias com funções, chamadores TV e estados observados. Separar sem instância, sem vínculo C e sem execução na amostra. Para tokens, excluir guardas e comentários e distinguir uso via macro de uso direto. Reportar candidatos mortos, desvios de `DESIGN.md` por papel e duplicações, sem apagar nada. Migrar primeiro os papéis repetidos com maior uso observado, não os arquivos com mais linhas.

## 2. Agora · corrigir na origem, sem disputar telas com os lotes

1. **Fonte única.** Consumir a exportação da lib fornecida pela sessão de desenho. Normalizar as variáveis automaticamente em `tools/tokens/pencil-vars.json`, manter a identidade da exportação no resultado do job (não inserir metadados como variáveis), executar `tools/tokens/gen-nv-tokens.py` e gerar `src/nv_tokens.h`. O `--check` já existe (`tools/tokens/gen-nv-tokens.py:103-111`). Gerar a tabela de papéis Vidro/Sólido a partir dos tokens exportados, comparando a origem de cada campo com `matPerfilTv` (`src/gfx.c:4479-4500`). Nada de editar o header ou inferir cor da imagem.
2. **Chrome.** O comentário antigo está agora em `src/gfx.h:709`, não em 695. `gfx_chrome` retorna em `src/gfx.c:4998` na TV. O `#1A1C21` e o aro branco fixo de 1 px a 22% (`:5000-5001`) pertencem ao caminho legado posterior. Corrigir o contrato do helper compartilhado: retirar a cor avulsa e o aro decorativo fixo do fallback e atualizar o comentário. Para a TV, verificar o perfil `GFX_MAT_CHROME` (`:4490`) e o ramo Sólido efetivo (`:4696-4706`), inclusive sobre vídeo e com contorno desligado. Não remover a luz de canto `u_rim`, o foco funcional nem a borda explicitamente habilitada. Provar o caminho chamado, não só o diff do legado.
3. **CI sem verde falso.** Em `tools/run-gates.py:583,606-610,637,716`, script esperado na camada selecionada e ausente deve produzir `FAIL` e saída não zero. Testar com arquivo ausente em cópia isolada. Na camada `portable` de `.github/workflows/pr-gates.yml`, exigir o gerador e estender a auditoria existente (`tools/run-gates.py:516,599`) para RGB em floats, inteiros divididos por 255, hex e demais valores de estilo sem token. **Só linhas adicionadas pelo PR contra o merge-base**: usar o contexto para entender a chamada, mas apontar apenas o literal novo. Linha antiga intocada, arquivo inteiro e árvore inteira nunca bloqueiam por dívida prévia. Excluir coordenadas, cálculos, constantes não visuais e comentários. Provar com uma tripla nova que falha e uma preexistente que não falha.

### Referências prontas, sem redesenho

- `DESIGN.md` do acervo de design: **Princípio do produto** (231), **Material e foco** (386) e **Motion** (405) restaurados. Motion reúne somente curvas já aprovadas. Aplicar aos estados e transições, não criar novas curvas.
- Origem informada: `/Volumes/Cache - 2/Nuvio/degraus-gpu.pen`, MD5 `6ea495c72793426f2767b71e3c14e9e4`. Usar somente `review-exports/degraus-gpu/`. **13/13 PNG conferidos contra `md5.txt`**: `00-legenda.png` e 12 referências (`D0`, `D2`, `D4` × `home-ilha`, `home-dock`, `folha-opcoes`, `pausa-p3`). Gate de desenho aprovado, zero P0/P1.
- Conforme `src/gpunivel.h:63-68`, distinguir degrau aplicado de configuração pedida. Visualmente D1 usa D0; D3 usa D2; D4 é idêntico ao Sólido. Exercitar os cinco caminhos, inclusive D4 automático e Sólido explícito. As quatro âncoras são referência agora e na galeria final, não substituem pranchas específicas de outras telas. Se faltar Sólido, pedir o par exportado à sessão de desenho. Nunca recolorir.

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

- F05: [PR 983](https://github.com/VRF-Tech/nuvio-native-legacy/pull/983) e lote VOD; F07: lotes 2–6; F08 inteiro; F09: C4/C5.
- F10: lote 2 e P6b; F11: depois do lote 1; F12: Rodada 3 (pilotos, motion M3/M4/M5/M7 e S17 de seis dígitos já aprovados); HUB-2 a HUB-4.

1. Atualizar o retrato no SHA integrado. Vincular cada mestre exportado a uma função C única marcada `// [mestre:ID]`. Gerar índice de ID, função, arquivo, estados, materiais e consumidores a partir das marcas e da exportação. Reaproveitar implementação existente antes de criar outra; telas passam estado e conteúdo, não cor. Um escritor por arquivo compartilhado.
2. Montar galeria completa em build de teste. Validar primeiro Action Button, Glass Panel, Glass Chip e Toggle; distribuir o restante pelas VMs por família e migrar consumidores por fluxo. Sem aprovação humana entre piloto e lote.
3. Na IBM, capturar com `cap.py` em pt, 1920×1080, uma imagem por estado × material e instantes de motion previstos. Fixar fundo, arte, fonte, foco e relógio; registrar `specId`, ID do mestre, SHA, material solicitado/efetivo, degrau e região no mapa de capturas. Usar `NUVIO_SHOT_VIDRO`, `NUVIO_SHOT_VIDRO_QUAL` e `NUVIO_GPU_NIVEL` e verificar o valor observado. Na composição de cada tela repetir por estado e material. Confirmar vidro na C9; executar em separado a medição completa do Plano 1, apenas na C9.

## 3. Duas barreiras automáticas no total

1. **Integridade no CI:** gerado reproduzível, scripts esperados executados e nenhum novo valor de estilo avulso no diff. O retrato da árvore inteira é só relatório.
2. **Paridade visual:** agora nas âncoras afetadas; na fase final na galeria e nas telas. Para cada estado exigido, comparar captura com seu PNG; ausência de imagem ou divergência acima da tolerância não passa. Não aplicar a obrigação de galeria completa aos lotes em andamento.

Calibrar por região e backend com capturas repetidas sem mudança. Em cópias de teste plantar separadamente RGB do Sólido +2/255, raio +1 px, deslocamento +1 px, aro de 1 px, tinta do vidro +3% e foco ausente. Escolher limiar acima do ruído que detecte os erros aplicáveis; sem separação, corrigir cenário ou métrica. Medir interior, contorno e geometria; para Vidro comparar também perfis de contraste através de bordas claras e escuras. Dois pixels isolados não provam blur. Não afrouxar tolerância para aprovar.

**Quando falha:** primeiro conferir se estado, imagem e material efetivo coincidem. Se o token divergir, reexportar e gerar; se o erro repetir em um mestre, corrigir sua função; se só ocorrer na tela, corrigir composição; se depender do degrau, corrigir perfil ou shader. Reexecutar apenas os consumidores afetados e anexar recorte esperado, observado e diferença ao mesmo resultado do CI. Revisão visual e cobertura são relatório, não novas travas.

## Resumo

1. Agora: medir uso real, gerar tokens, corrigir chrome e impedir sucesso com script ausente.
2. Só linhas novas do PR bloqueiam por valor solto. Dívida histórica aparece no relatório.
3. `DESIGN.md` restaurado e 13 PNGs conferidos; D4 é Sólido. Não redesenhar.
4. Rodada de 24 h em paralelo ao motor. Lotes primeiro em conflito.
5. Depois dos lotes: uma função por mestre, galeria completa, prova e medição de cada tela.
6. Duas barreiras: integridade no CI e paridade visual.
