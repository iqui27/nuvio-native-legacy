# Movimento · uma regra só para o app inteiro

Pedido do dono (22/12/2026), depois de ver a prévia na TCL: «as animações todas estão muito ruins, não tá fluido, tá travado, não tá bonito e premium» · «não é só lentidão, é como a animação funciona; mudança de foco muito feia, parece que tá puxando o layer colorido e puxando pra outro lugar» · «desce de foco nos ajustes, toda a movimentação pela tela não é fluida, é travada».

Referência: **2.0.8**. Onde uma prancha desenha uma placa de foco que corre de um item a outro, ou um rastro, vale esta regra. A pose parada continua sendo a da prancha.

## O que estava errado (medido quadro a quadro)

| Interação | 2.1 antes | 2.0.8 |
| --- | --- | --- |
| Uma descida no menu lateral | 48% da mudança em 1 quadro | 13%, em 28 quadros |
| Uma descida na raiz dos Ajustes | 51% em 1 quadro | 17%, em 9 quadros |
| Segurar ↓ na lista dos Ajustes | acaba em 44 quadros e troca de página | rola a ~2% por quadro |

Três defeitos de construção: o foco virou 0/1 e a placa salta; um contorno ou uma placa única corre atrás; o conteúdo apaga até o vazio antes de o novo acender.

## As regras

1. **O foco acende no lugar.** Cada item tem o próprio valor de 0 a 1 (`foco_vivo()` em `src/focovivo.h`, mola `NV_MOTION_FOCUS_K`). O que perde o foco apaga enquanto o novo acende. Nenhuma placa, anel, pílula ou luz de foco viaja de um item ao outro. Vale também para segmentados, abas, trilhos, teclado e grade do guia.
2. **Tudo sai do mesmo valor.** Placa, escala, sombra, tinta e detalhe do item leem o mesmo `f`. Nada troca seco em `f > 0,5`, fora o peso da fonte, e o peso não pode mudar a largura nem a posição de ninguém.
3. **A tinta não cria textura nova.** Interpolar a cor em `txt_linha(r, g, b)` rasteriza a linha de novo a cada quadro. Use a linha branca com `txt_desenhar_tom()`, ou duas linhas prontas com `f` e `1 − f`.
4. **Quem anda é o conteúdo.** Lista maior que a tela rola com `anim_mola2` e `NV_MOLA2_SCROLL`, sem virar página. O item em foco continua no lugar de leitura e o vizinho aparece antes de receber o foco. Segurar a tecla rola contínuo.
5. **Troca de conteúdo é fusão, nunca buraco.** A cena nova entra por cima da anterior, que só sai quando a nova já cobre (~200 ms). Dois textos no mesmo lugar não ficam os dois a meio tom: o antigo sai em 80 ms, o novo entra em 160 ms. Com a tecla segurada, a cena pesada espera o foco parar; o título e a linha respondem na hora.
6. **Superfície abre e fecha com um movimento só.** Posição, tamanho e opacidade partem juntos de onde a superfície nasce; o conteúdo entra nos últimos 40%. Sair é mais rápido que entrar. Inverter no meio parte da pose atual.
   A Dock do Sense vira a pílula do relógio enquanto pensa (360 ms) e a resposta cresce dela (460 ms). O conteúdo da pílula entra sobre a caixa que ainda fecha.
7. **Resposta no primeiro quadro.** A tecla muda algo visível no quadro seguinte. O primeiro quadro de um passo de foco leva cerca de 34% (é a mola 25 da 2.0.8, a 60 fps) e nenhum quadro passa disso; superfícies e cenas ficam abaixo de 25%.
8. **Reduzidas:** o foco troca direto; superfícies e cenas usam fusão de 120 ms. Nada desliza.
9. **Custo.** Durante o movimento não entra camada de tela cheia nova, textura nova nem desfoque recalculado. O que vai aparecer é preparado antes de se mover.

## Como provar

`filme.py` roda o app real com relógio fixo de 60 fps, aperta as teclas e grava cada quadro; `mede` devolve quanto da mudança cai em cada quadro e `tira` monta a folha de quadros. A mesma bancada compila a 2.0.8.
