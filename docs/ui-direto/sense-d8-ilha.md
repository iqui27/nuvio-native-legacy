# Ask Sense · A escuta ocupa a própria pílula do relógio

Entrega para o agente de implementação e design · Fluxo 04 · D8-11 → O1-01  
Base conferida em `iqui27/nuvio-native-legacy`, PR #1106, branch `ui/codigo-direto`, commit `774b26440`. Ao integrar, atualizar `docs/ui-direto/sense-d8-ilha.md` no repositório nativo.

**Critério principal** — Sobreponha um quadro do relógio em repouso a outro com o Sense ouvindo, na mesma tela, no mesmo horário e com o mesmo perfil. Os quatro limites da cápsula, a linha de base da hora e a posição do avatar devem coincidir. A única mudança visual na escuta é a luz que reage à voz dentro da cápsula.

A captura `mfehv` mostra o problema. O painel de 752 × 82 px contém outra cápsula, uma frase, um microfone, ajustes, hora e avatar. A largura ficou determinada pelo formulário. A captura é evidência do defeito. A versão antiga da prévia HTML e o patch para `80ae196d9` também estão superados. O commit de base já contém a primeira implementação.

## 1. Geometria que o código e as pranchas devem compartilhar

| Propriedade | Valor de referência em TV, tela lógica 1920 × 1080, escala 1, sem insets |
|---|---|
| Topo | 32 px, por NV_CHROME_TOP e NV_ILHA_Y |
| Borda direita | 1856 px, margem de 64 px por NV_ILHA_MARGEM_D |
| Altura em repouso e escuta | 60 px por NV_ILHA_H, raio 30 px |
| Largura W | 22 px + larguraConteudo(M_RELOGIO) + 22 px |
| Retângulo | (1856 − W, 32, W, 60) |
| Centro vertical | 62 px, compartilhado pela hora e pelo avatar |

Esses números servem para conferir a escala 1. Em execução, usar a medida e a âncora calculadas pela ilha para o contexto atual, com a área segura e a escala reais. A largura inclui a hora formatada e, quando já presentes, indicador de enquete e perfil. O perfil acrescenta 54 px na revisão inspecionada. Conservar o avatar nativo de 36 px e o divisor apenas onde o shell já os mostra. A Home sem perfil continua sem perfil.

Não fixar W em 752, 190 ou na largura de um exemplo do canvas. NV_ILHA_REP_W é uma referência de layout. NV_ILHA_H_ABERTA pertence à ilha aberta. Os exemplos antigos `kIBTg` e `fMOol` têm altura 64 e topo 31. Aproveitar sua hierarquia e conferir a geometria contra o relógio nativo atual. Não alterar a geometria global para acomodar o Sense.

## 2. Acabamento visual

- Manter uma única superfície com o material, raio, sombra e tipografia do relógio nativo. Em Vidro, usar o desfoque do shell uma vez. Em Sólido, manter a base opaca. Preservar o contraste das horas.
- Remover da escuta compacta a frase “Listening… speak or type”, a barra interna, o ponto ciano, os botões circulares de microfone e ajustes, o aro e o halo externo. Nenhum espaço reservado para esses elementos. Não escurecer a tela inteira enquanto apenas a cápsula estiver ouvindo.
- Usar um véu azul, lilás e rosa do Sense, independente da cor de destaque do perfil. Confinar a luz aos 12 px inferiores, com o centro da faixa a 7 px da base. Suavizar nas duas pontas e recortar dentro do raio da cápsula. Desenhar hora, divisor, indicador e avatar depois do efeito.
- Ponto de partida para ajuste visual em TV — duas curvas largas com deslocamento vertical de até 2 px, opacidade de 16% em silêncio até 38% com voz e suavização de 120 ms do nível do microfone. A fase continua quando o volume muda. Evitar linha branca, barras, pontos ou flashes. Manter uma faixa visível mesmo quando o microfone não fornece nível.
- Movimento reduzido mantém o véu estático e dispensa deslocamento, pulso e reação ao áudio. Em hardware sem shader, usar uma faixa estática recortada. A hora continua legível em todas as fases.

## 3. Percurso no controle remoto

| Evento | Comportamento esperado |
|---|---|
| OK em Ask Sense | Guardar origem, aba, composição, filtro, foco e rolagem. Iniciar a voz uma vez. Recolher a Dock inteira até a caixa calculada do relógio em 420 ms. O botão permanece no painel. |
| Escuta em andamento | Hora e perfil ficam imóveis. Manter a transcrição parcial no estado da sessão. Anunciar “Ouvindo” uma vez ao leitor de tela. Nenhum alvo invisível de microfone ou ajustes. |
| Digitação, pedido de teclado ou voz indisponível | Abrir a entrada expandida pelo fluxo de texto existente, preservando o que já foi capturado. Exibir transcrição, edição e ações ali. Não comprimir um formulário na pílula. |
| OK curto novo durante a escuta | Preservar a semântica de confirmação da voz do app. Enviar texto válido uma vez. Sem texto, oferecer a entrada expandida. Ignorar repetição e soltura do OK que iniciou a escuta. |
| Voltar durante a escuta | Parar a captura e restaurar a Dock em até 320 ms a partir do quadro atual. Foco no Ask Sense. Não recompor títulos ou perder rolagem. |
| Envio, processamento e resposta | Encerrar a voz e manter a política existente de Pensando, Cancelar e Pronto. Só expandir a superfície quando houver conteúdo a exibir. O tamanho de repouso não limita os painéis de resposta. |
| Relógio desativado | Usar a mesma âncora e a medida virtual de repouso para o feedback temporário de voz. Ocultar a hora, mostrar apenas o glifo do Sense centralizado com o véu e retirar a superfície ao terminar. Preservar a preferência do usuário. |

Se o produto já tiver regra diferente para OK sem texto ou relógio desativado, registrar a decisão na prancha correspondente. Essas duas linhas são propostas de interação para os casos sem referência visual.

## 4. Implementação em C

1. **src/ilha.c e src/ilha.h** — Extrair uma função de medida do relógio de repouso. Reaproveitar o cálculo de `larguraConteudo(M_RELOGIO, ...)`, PAD_E, PAD_D, a lógica de `ilha_posicionar` e a direção da âncora. Resolver a hora com a fonte atual antes de medir. Compartilhar o cálculo entre o desenho normal, o destino da Dock e a escuta. Não mudar o estado global da ilha para medir.
2. **src/app.c** — Coordenar a apresentação. `ilha_rect()` devolve o último retângulo desenhado, que pode ser de um aviso, cartão, modal ou quadro intermediário. Só reutilizá-lo quando o modo e a estabilidade do relógio forem confirmados. Para os outros casos, usar a medida de repouso. Manter uma única camada responsável pela hora. Respeitar avisos prioritários, cobertura da ilha e o fluxo próprio do player.
3. **src/salvospainel.c** — Em `ilhaSense()`, `spainel_recolher_sense()` e `spainel_retomar_sense()`, substituir o destino fixo (1120, 31, 752, 82) pelo retângulo compartilhado. Usar o painel real, com a altura atual. Converter entre a escala do shell e a do painel apenas uma vez. Congelar os extremos durante a transição e recalcular se mudar a escala ou a área segura.
4. **src/sense_movimento.h** — Preservar `sense_tempo` e `sense_expansao`. A fração aberta é 1 − u²(3 − 2u). Interpolar x, y, largura, altura e raio usando o mesmo progresso. Revelar a hora e o véu somente dentro da máscara. Ao inverter, partir do progresso atual. Recortar textos e capas na escala original. Manter a seleção lógica imediata e os 240 ms de foco dos cartões.
5. **src/senseui.c** — Separar escuta compacta de edição expandida. Remover o retorno 752 de `larguraSense()`, a altura 82, o teste `stage.w == 752` e a dependência de SUI_X/SUI_Y para a escuta. Na apresentação compacta, pular `desenharPilhaFrase()`, `desenharChromeDireita()`, o véu de tela cheia e a criação dos alvos internos. Encaminhar OK, Voltar e texto antes de consultar índices de TARG_INPUT. Não interromper a leitura de voz nem perder respostas que chegam antes do fim da animação.
6. **src/gfx.c** — Ajustar `gfx_sense_fluxo` para a faixa compacta. Usar coordenadas locais da caixa do relógio, máscara arredondada e alfa compatível com o compositor. O campo 2 atual pinta uma base inteira. Separar a luz translúcida dessa base para preservar o vidro. Não alterar os campos 0 e 1 da Dock.
7. **Ciclo de vida** — Limpar transcrição e destino de retorno em troca de perfil, saída da tela ou encerramento. Garantir que um evento de voz atrasado não reabra a Dock. Parar a atualização do efeito fora de vista. Evitar alocações por quadro.

Pseudocódigo de referência. Os nomes de medida e desenho abaixo representam funções a extrair.

```c
// Coordenadas logicas comuns. u = 0 na Dock e 1 no relogio.
GfxRect clock = medir_relogio_em_repouso(contexto);
u = sense_tempo(u, dt_segundos, voltando, reduzido);
float aberta = sense_expansao(u);
GfxRect caixa = interpolar_retangulo(clock, dock_atual, aberta);
float raio = interpolar(clock.h * .5f, raio_dock, aberta);
desenhar_superficie_unica(caixa, raio, material);
desenhar_dock_recortada(caixa, aberta);
desenhar_veu_e_relogio_recortados(caixa, clock, aberta);
```

## 5. Pranchas e documentação a sincronizar

| Referência em fluxo04.pen | Entrega |
|---|---|
| `mfehv` | Preservar a captura como referência do problema. |
| `S5CT9` / `MCmkG` | Manter o estado inicial de Ask Sense e a composição original. |
| `dsFjH` / `unHGa` / `zKySZ` | Atualizar a escuta O1-01 e revisar a passagem aos demais estados sem encolher os resultados. |
| `QVUS0` / `X5imIP` / `DfdQ9` | Mostrar o recolhimento integral normal e a troca imediata. |
| `bOmxK` / `E52fT` / `dxzzs` | Corrigir as duas prévias, as miniaturas, medidas, textos e legendas em Sólido e Vidro. Manter os tempos próprios das fileiras. |
| `YbJTG` / `HsqZh` / `cBWLB` | Registrar a geometria compartilhada, a volta, o teclado e o movimento reduzido. |

Atualizar `shaders/sense-ask-clock-v1.glsl` e as variantes de véu usadas nessas pranchas. Rever as coordenadas dos recortes de textura, inclusive as cópias com perfil e transcrição. Regenerar os recursos e as duas prévias HTML em `docs/fluxos/fluxo04/ask-sense/`. Evitar uma substituição global de 752 ou 82, pois há medidas independentes no restante do fluxo.

## 6. Aceite antes de fechar o PR

- Anexar capturas 1× do relógio em repouso e ouvindo, com hora congelada, mesma cena e mesmo perfil. Sobrepor os dois contornos. Aceitar até 1 px físico de arredondamento em cada borda e nenhuma mudança na linha de base da hora.
- Comparar em 0, 105, 210, 315 e 420 ms. A caixa deve diminuir continuamente. Em 210 ms a fração aberta vale 0,5. Nenhuma segunda cápsula, relógio duplicado, texto espremido ou botão viajando sozinho. Conferir retorno a partir de 25%, 50% e 90%.
- Exercitar relógio de 12 e 24 horas, Home sem avatar, tela com perfil, enquete, relógio desligado, idioma longo, escala ampliada, área segura, aviso na ilha, voz cancelada, teclado e troca de perfil. Repetir em Vidro, Sólido e movimento reduzido.
- Adicionar testes em `tests/sense_movimento.c` para os extremos reais, reversão e escalas. Cobrir o roteamento e o foco em `tests/fluxo04_dock_contract.c`. Comparar uma captura nativa com a prancha no mesmo contexto. Conferir em TV a 30 e 60 Hz.
