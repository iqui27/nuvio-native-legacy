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

1. **O objeto se move, o destaque não viaja.** O foco acende no próprio item. Cada item tem o próprio valor (`src/focovivo.h`); o que perde o foco apaga enquanto o novo acende. Nenhuma placa, anel, pílula ou luz de foco corre de um item ao outro. Vale também para segmentados, abas, trilhos, teclado e grade do guia.
2. **A luz responde, o tamanho assenta.** Placa, tinta e sombra usam `foco_vivo()`: o primeiro quadro leva cerca de 34% da mudança, como na 2.0.8. A escala e a subida usam `foco_vivo_escala()` ou `foco_vivo_forma()`: a mola do foco, que passa do ponto de leve ao chegar e nunca ao sair. Nada troca seco em `f > 0,5`, fora o peso da fonte, e o peso não pode mudar a largura nem a posição de ninguém.
3. **Sair é duas vezes mais rápido que chegar.** Quem chega entra em cascata. Quem sai vai junto, sem atraso.
4. **Tudo parte de onde está.** Se o alvo muda no meio, posição e velocidade continuam. A entrada do controle não fica bloqueada por animação.
5. **Repique só onde há contato.** Foco, toque, limite e confirmação passam do ponto de leve. Texto, folha e página não passam.
6. **Cada coisa nasce da sua origem.** Folha, aviso e barra crescem de onde foram chamados e voltam para lá. Posição, tamanho e opacidade partem juntos; o conteúdo entra nos últimos 40%, recortado pela forma.
7. **Quem anda é o conteúdo.** Lista maior que a tela rola com `anim_mola2` e `NV_MOLA2_SCROLL`, sem virar página. O item em foco continua no lugar de leitura e o vizinho aparece antes de receber o foco. Segurar a tecla rola contínuo.
8. **Troca de conteúdo é fusão, nunca buraco.** A cena nova entra por cima da anterior, que só sai quando a nova já cobre (~200 ms). Dois textos no mesmo lugar não ficam os dois a meio tom: o antigo sai em 80 ms, o novo entra subindo 12 px. Com a tecla segurada, a cena pesada espera o foco parar; o título e a linha respondem na hora.
9. **A tinta não cria textura nova.** Interpolar a cor em `txt_linha(r, g, b)` rasteriza a linha de novo a cada quadro. Use a linha branca com `txt_desenhar_tom()`, ou duas linhas prontas com `f` e `1 − f`.
10. **Custo.** Durante o movimento não entra camada de tela cheia nova, textura nova nem desfoque recalculado. O que vai aparecer é preparado antes de se mover. Meta na C9 e na TCL: p95 até 16,7 ms, p99 até 33,3 ms, nenhum quadro acima de 50 ms.

## A tabela

Estudo do dono de 24/12/2026, aprovado como padrão do app. Nenhuma tela inventa curva: `w` é a velocidade em rad/s, `z` o amortecimento, e os números moram em `NV_MOTION_*` (`tools/tokens/pencil-vars.json`).

| Gesto | Quando usar | No código | w | z | Metade | Assenta | Medidas |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Chegar em cascata | conteúdo de tela, folha ou fileira | `anim_chegar_item()`, `revela_entra()`, `MOV_CHEGAR` | 15 | 1 | 112 ms | 442 ms | sobe 16 px, escala 0,965 a 1, alfa 0 a 1; 34 ms entre itens, oito no máximo |
| Sair junto | tudo que some | `anim_sair()`, `MOV_SAIR` | 30 | 1 | 56 ms | 221 ms | sobe 8 px, alfa 1 a 0 |
| Ganhar o foco | tamanho e subida do item | `foco_vivo_escala()`, `anim_foco_forma()`, `MOV_FOCO` | 22 | 0,72 | 66 ms | 300 ms | botão e chip 1,06; círculo 1,10; rosto 1,15; emoji 1,30 |
| Perder o foco | o item que ficou para trás | os mesmos | 22 | 1 | 77 ms | 301 ms | volta a 1 sem repique |
| Afundar no toque | OK apertado | embutido em `foco_vivo_escala()`; `foco_vivo_toque()` | 26 | 0,50 | 50 ms | 337 ms | 0,93 e volta |
| Resistir no limite | seta além do último item | `anim_borda_bater()` | 20 | 0,86 | | 229 ms | impulso de 190 px/s, cerca de 4 px |
| Trocar o texto | rótulo, estado ou número no mesmo lugar | `MOV_TEXTO`, `MOV_TEXTO_SAI` | 18 e 26 | 1 | 94 ms | 368 ms | o novo sobe 12 px |
| Crescer a superfície | folha, painel do player, Dock | `MOV_FOLHA` | 16 | 0,85 | 97 ms | 286 ms | raio de até 36 |
| Ilha do relógio | a pílula e os indicadores | `MOV_PILULA_W/Z` | 10 | 0,72 | 144 ms | | decisão do dono de 07/10: não acelerar |
| Central de Controle | a forma grande que nasce da Ilha | `MOV_MODAL_W/Z` | 7,5 | 0,80 | 201 ms | | idem |
| Recuar a página | o que fica atrás de uma folha | `MOV_RECUO` | 13 | 1 | 130 ms | 510 ms | escala 0,965, só sobre cópia pronta |
| Puxar o foco | início de filme, uma vez | `MOV_LENTE` | 3,6 | 1 | 467 ms | 1843 ms | texturas desfocadas prontas |
| Voar até o lugar | texto enviado, item movido | `MOV_VOO` | 10 | 0,90 | 159 ms | 512 ms | x e y em molas separadas |
| Confirmar | pessoa pronta, item salvo | `MOV_SELO` | 18 | 0,55 | 74 ms | 478 ms | selo 0 a 1; onda 1 a 1,55 |
| Abrir o rótulo | ícone em barra curta | `MOV_ROTULO` | 18 | 0,90 | 89 ms | 284 ms | o rótulo aparece depois de 45% da largura |
| Fileira e lista | rolagem | `anim_mola2`, `NV_MOLA2_SCROLL` | 11,5 | 1 | 146 ms | | igual à 2.0.8 |

### Duas peças para o foco

| Peça | Onde | O que faz |
| --- | --- | --- |
| Fileira de botões, `src/movfoco.h` | botões, círculos, rostos e emojis **soltos** numa fileira curta: ações do título, controles do player, botões de folha | cresce, sobe 2,5 px, chega 9 px do lado da seta, afasta os vizinhos 5 px, ícone reage, afunda no OK, cede na ponta |
| Item de lista ou grade, `foco_vivo_escala()` | cartazes, linhas, abas, segmentados, chips colados, teclado, grade do guia | cresce ou só acende no lugar, e afunda no OK; nunca anda para o lado |

O dono comparou a primeira peça com o movimento antigo no protótipo do Assistir juntos (24/12/2026). Para crescer placa, ícone e texto juntos, use `gfx_item_ini()` e `gfx_transforma_por()`, com o alvo do ponteiro registrado antes, no retângulo de repouso.

### Tamanho do foco

- A pose parada é a da prancha: cartaz da Home 7%, Continuar assistindo, Biblioteca, Dock e Guia 8%, rosto dos Perfis 18%. O padrão muda **como** o item chega nela.
- Botão, chip ou círculo que hoje só troca de cor passa a crescer pela tabela.
- **Linha larga de lista não cresce:** ela acende e afunda. A 1,06 passaria da borda da folha. Cresce só o que está dentro dela, como a miniatura.
- Contorno de foco continua existindo só com o ajuste «Contorno do vidro» ligado.

### Toque e ação

O item afunda no KEYDOWN, em qualquer tela (`foco_toque_tecla()`, chamado por `app_evento`). Pausa, avanço, digitação e interruptores agem na hora: não espere a animação.

### Erro não é limite

Ação recusada (PIN errado, curtida que falhou) usa `anim_borda_erro()`, com `NV_MOTION_SHAKE_PX`. Bater na ponta de uma lista usa `anim_borda_bater()`.

## Movimento reduzido

O foco troca direto e o item não cresce: ficam a cor e a sombra. Superfícies e cenas usam fusão de 120 ms. Nada desliza, e brilho, onda e gestos não tocam.

## Como provar

`filme.py` roda o app real com relógio fixo de 60 fps, aperta as teclas e grava cada quadro; `mede` devolve quanto da mudança cai em cada quadro e `tira` monta a folha de quadros. A mesma bancada compila a 2.0.8.

`tests/movimento_padrao.sh` confere as curvas em 30, 60 e 120 Hz, a troca de alvo no meio, o limite, o foco e o toque.
