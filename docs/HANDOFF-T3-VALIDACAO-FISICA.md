# Handoff T3 — validação física das PRs visuais da 2.1

Atualizado em **2026-12-29**. Este documento é o roteiro operacional para o agente/ambiente com acesso físico às TVs. Ele complementa [`STATUS-2.1.md`](STATUS-2.1.md); em caso de divergência, o status mais novo vence.

## Missão

Validar fisicamente as 6 PRs visuais aprovadas pelo Bob, sem alterar código, e destravar apenas os merges que tiverem evidência física PASS. O `VEREDITO OK` visual já está registrado nos comentários das PRs, mas **não cobre TV, FPS nem QR**.

## Antes de começar

1. `git fetch origin` e conferir `origin/integracao/2.1` mais `docs/STATUS-2.1.md`.
2. Conferir se o head da PR ainda é exatamente o SHA aprovado. Se mudou, o `VEREDITO OK` anterior **não vale**; tratar como bloqueada até nova revisão visual.
3. Não force-push em `integracao/2.1`, não usar squash e não mergear nada sem evidência comentada na PR.
4. Não fechar issue nesta etapa; issue só fecha com evidência específica e autorização.
5. Registrar em cada evidência: modelo da TV/aparelho, firmware/SO, pacote usado, SHA testado, data/hora, cenário, resultado e limitação.
6. Se precisar corrigir código, parar a validação daquela PR, corrigir na própria branch/camada, rodar gates e pedir nova validação visual/física. Não esconder falha para concluir checklist.

## Matriz das 6 PRs

| Ordem sugerida | PR | SHA coberto pelo `VEREDITO OK` | Evidência física mínima antes de merge |
|---:|---|---|---|
| 1 | [#1445](https://github.com/iqui27/nuvio-native-legacy/pull/1445) | `da7eb26eb` | Conferir em TV real os 4 estados vazios da Dock e a navegação/foco sem erro visual ou trava. |
| 2 | [#1452](https://github.com/iqui27/nuvio-native-legacy/pull/1452) | `aef3ba652` | LG C9 ligada e leitura do QR à distância; confirmar navegação no Hub sem regressão visível. |
| 3 | [#1451](https://github.com/iqui27/nuvio-native-legacy/pull/1451) | `eee1d1022` | Validação em TV física do Hero acetinado/paginação, incluindo foco e transição. |
| 4 | [#1448](https://github.com/iqui27/nuvio-native-legacy/pull/1448) | `b09d1ad9b` | Navegação com controle remoto, QR legível à distância e fluidez das transições na LG C9 e na TCL. |
| 5 | [#1440](https://github.com/iqui27/nuvio-native-legacy/pull/1440) | `cc9114e62` | Confirmação visual em TV real do ajuste de cartões; não há camada sensível a FPS/movimento/boot shader. |
| 6 | [#1450](https://github.com/iqui27/nuvio-native-legacy/pull/1450) | `4dc05fb1c` | Medição de fluidez/FPS na LG C9 e na TCL nos cartões do Perfil e na navegação das jornadas. |

A ordem é uma sugestão de risco/dependência, não uma regra absoluta. Se uma TV estiver indisponível, valide outra PR e deixe a pendência explícita.

## Matriz complementar — Companion/legendas da #1483

As duas drafts abaixo já têm `VEREDITO OK` visual do Bob nos heads indicados, mas continuam **proibidas de merge** até a evidência física/plataforma. Elas não substituem nem desbloqueiam as 6 PRs acima.

| Ordem sugerida | PR | SHA coberto pelo `VEREDITO OK` | Evidência mínima antes de merge |
|---:|---|---|---|
| 7 | [#1506](https://github.com/iqui27/nuvio-native-legacy/pull/1506) | `fade6099b` | Em TV real: abrir o convite na Home, ler o QR à distância, concluir pareamento com um celular, testar revogação/recusa, navegar por Ajustes/teclado com controle remoto e controlar play/pausa/volume/faixas principais pelo celular. Medir fluidez das transições se houver movimento perceptível. |
| 8 | [#1508](https://github.com/iqui27/nuvio-native-legacy/pull/1508) | `565bec059` | Depois da #1506 na mesma pilha/árvore: vídeo longo com duas legendas, saltos para frente/trás, troca de perfil, consentimento/permissão de envio das falas, tradução em curso/falha/cota quando aplicável, controle pareado refletindo `segundaLegenda` e FPS/fluidez do player em TV real. |

Além da evidência física, as duas ainda precisam de gates macOS antes de merge. Se qualquer head mudar, o veredito visual daquele head deixa de valer e a captura/revisão precisa ser refeita.

## Roteiro por PR

Para cada PR:

1. **Checkout exato:** use o SHA aprovado, não apenas o nome da branch.
2. **Build correto:** gere o pacote da plataforma alvo a partir desse SHA. Use as instruções/habilidades específicas do repositório para Samsung `.tpk`, Android TV ou webOS; não reutilize pacote de outro commit.
3. **Identificação:** anote hash do pacote ou nome exato do artefato instalado.
4. **Aquecimento:** abrir o app, esperar carregar e navegar uma vez pelo caminho antes de medir.
5. **Cenário visual:** comparar com as capturas da PR. Procurar foco errado, texto cortado, sobreposição, contraste ilegível, cartão deslocado e estado vazio incorreto.
6. **Navegação:** usar controle remoto real, não só ponteiro/emulador. Testar esquerda/direita/cima/baixo, OK, voltar e saída do fluxo.
7. **Fluidez/FPS quando exigido:** medir em pelo menos três passagens curtas depois do aquecimento; registrar mediana e pior queda perceptível. Não misturar FPS do vídeo com FPS da UI.
8. **QR quando exigido:** testar leitura à distância real de uso da TV, com celular comum e iluminação normal da sala.
9. **Resultado:** PASS só quando todos os itens mínimos da matriz passarem. Qualquer falha relevante é FAIL/BLOQUEADA.

## Comentário obrigatório na PR

Depois de cada validação, comente na PR usando este formato:

```md
## Validação física — <PASS|FAIL> — <data UTC>

- PR/head testado: `<sha>`
- Aparelho: <modelo, firmware/SO>
- Pacote/artefato: <nome/hash>
- Cenários: <lista curta>
- FPS/fluidez: <mediana/pior observação ou N/A>
- QR/controle remoto: <resultado ou N/A>
- Evidência: <link/anexo/vídeo/foto/log, se houver>
- Limitações: <o que não foi coberto>

Resultado: <PASS — apta a merge | FAIL — não mergear; motivo>
```

## Critério de merge

Pode mergear somente quando todas as condições forem verdadeiras:

- a validação física mínima da matriz está PASS e comentada na PR;
- o head testado ainda é o head atual da PR;
- CI/checks exigidos estão verdes;
- não há conflito nem comentário crítico aberto;
- o merge é feito um por vez, preservando merge commit.

Depois de cada merge:

1. atualizar `origin/integracao/2.1`;
2. rodar no mínimo:
   ```sh
   TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1
   ```
3. se houver conflito ou mudança em outra PR visual por causa do merge, atualizar a branch dessa PR, repetir gates e tratar o `VEREDITO` como inválido se pixels/foco/movimento mudarem;
4. atualizar `docs/STATUS-2.1.md` na mesma branch/PR de documentação ou em uma PR imediata com SHA, evidência e novo bloqueio.

## Se algo falhar

- Não mergear a PR falha.
- Comentar FAIL com evidência.
- Se a correção for pequena e objetiva, corrigir na própria branch e repetir gates; o head novo precisa de nova revisão visual/física.
- Se a falha for de produto/UX ou envolver redesign, parar e pedir decisão ao Bob.

## Depois das 6 PRs

Quando as 6 estiverem mergeadas ou bloqueadas com evidência, continuar pela lista de validação física de `docs/STATUS-2.1.md`: #751/#1456, #1403/#1460, #1428/#1457/#1461, #1284/#1439, #1334/#1436, #1288 e #1339. Não iniciar release/publicação da 2.1 sem autorização explícita do Bob.
