# Plano 1 · Otimização do renderer C + OpenGL ES (TV)

Data: 11/12/2026 · Escopo: só TV · Prazo: 1 dia (24 h corridas), todas as máquinas em paralelo · Barreiras automáticas: 2

Este plano substitui a frente de desempenho do `PLANO-ANALISE-BUILD-FINAL.md`.
Não tem fase de análise separada: mede meio dia, corrige, mede de novo.

## Quanto tempo demora, de verdade

**1 dia (24 h corridas), junto com o Plano 2, usando todas as máquinas ao mesmo tempo.**
Os dois planos somados dão 1 dia, não 2.

| Hora | O que já está pronto e dá para ver |
|---|---|
| 2 | Número novo da C9 na ponta atual, com o custo de cada camada |
| 8 | Todas as correções escritas, cada uma atrás de uma chave que liga e desliga na TV |
| 12 | Login e Home medidos na C9: **é aqui que se sabe se a queda de 02/12 foi resolvida** |
| 18 | Imagem conferida na IBM, nos emuladores Tizen 5.5 a 10 e no PC Windows |
| 24 | Todas as telas medidas na C9 e na TCL; relatório com PASSA ou FALHA por tela; PRs abertos |

O que dá para fazer em 1 dia e por quê: escrever código é paralelo (uma sessão por correção, cada uma em sua máquina).
O que não é paralelo é a C9, que é uma só. Por isso **todas as correções entram em um único build, cada uma com sua chave**
(mesmo mecanismo de `/tmp/nuvio-gfx-off`, `src/main.c:2980-2996`): a TV mede cada correção ligando e desligando a chave,
sem esperar build novo. Uma rodada completa na C9 leva cerca de 20 minutos; cabem mais de 20 rodadas no dia.

O que pode não fechar no dia, dito antes: o shader único do hero (A3), se a imagem não sair igual na primeira tentativa.
Nesse caso A3 fica desligado pela chave, o resto entra, e o relatório diz quanto falta na Home. **Pior caso: 2 dias.**

## 0. Base e avisos

- As linhas citadas são de `origin/integracao/2.1` em `618eb7e26` (11/12).
  O checkout local está em `86d59fe21`, 672 commits atrás: não use os números de linha dele.
- A medição de 02/12 (`verificacao-pos-merge/fps-c9/RELATORIO.md`) foi feita em `93b202490`.
  Depois dela entraram mudanças no renderer (`cb87e8b98`, `1bedc5934`, `012751016`, entre outras).
  Nenhuma remove as camadas de tela cheia. A medição da hora 0 a 2 confirma isso com número novo.
- Ganhos abaixo são estimativas tiradas da contagem de preenchimento do relatório. Só a medição na C9 vale como prova.
- Cada correção entra com uma chave de liga e desliga lida em tempo de execução, para a C9 medir sem build novo.
- Não existe Samsung física. A prova de GPU fraca é a C9 (Mali-G71 MP2) e a TCL (Mali-G52).
- Samsung: emuladores Tizen 5.5 a 10 (agente `teste-tizen`, PC Windows e VPS). Cada correção de A e B roda neles
  para provar que o caminho de render da Samsung e o fallback de material continuam desenhando certo
  (shader novo compila, recorte não some, degrau sem vidro aparece). O emulador usa a GPU do PC:
  **não mede fps**. Fps de GPU real só na C9.
- Retrato do renderer, medido no código e não em documento: 62 modos de desenho, um programa por modo,
  um `glDrawArrays` por retângulo, sem batching, sem depth, 0 `glFinish`, `glReadPixels` só em captura de teste.
  A hora 0 a 2 completa o retrato com o que só a TV mostra: custo de cada modo, via `/tmp/nuvio-gfx-off`.

## 1. Meta

Em toda tela de TV, na C9, 1920×1080, `gpu-nivel 0`, Vidro ligado:

| Medida | Meta |
|---|---|
| p95 do quadro | ≤ 16,7 ms |
| p99 do quadro | ≤ 33,3 ms |
| quadros > 50 ms | 0 |

Não há comparação com `v2.0.8` nem com `ed19ed754`. Só a meta absoluta.

## 2. Diagnóstico: por que caiu em 02/12

O app desenha em modo imediato: cada `gfx_rect()` (`src/gfx.c:2850`) troca uniforms e chama
`glDrawArrays` de um quad (`src/gfx.c:3218`). Não há depth buffer (`src/main.c:1071-1074`),
então a GPU sombreia todo fragmento de toda camada. O custo por quadro é proporcional
a quantas «telas cheias» de pixel o quadro pinta.

O relatório mostra o padrão de GPU limitada por preenchimento: `des` (desenho na CPU) de 1 a 6 ms
e `clr` (`glClear`, que espera a GPU) de 40 a 67 ms. `blur_pf` é igual nos dois braços e
`glass_pf` caiu: **o vidro não é a causa**. A causa são camadas novas de tela cheia com blend:

| Tela | Telas cheias antes → depois | Quem pinta (modo) | PR |
|---|---|---|---|
| Login | ~1,3 → 4,8 | `GFX_COR` 1,42 + `GFX_SNAP` 1,01 + `GFX_SOMBRA` 1,01 + `GFX_VINHETA` 1,00 + `GFX_TELA_ARTE` 0,27 | #891 |
| Teclado | ~3,9 → 7,3 | o mesmo fundo do Login + o teclado por cima | #891 (talvez #898) |
| Home | ~1,0 → 6,7 (pico 13,4) | `GFX_GRAD4` 2,94 + `GFX_COR` 1,41 + `GFX_ARTE_M6` 1,31 + `GFX_SOMBRA_CX` 0,66 + `GFX_BRILHO` 0,25 | #914 |

Regra tirada dos próprios números da C9: 1,3 tela dá 60 fps; 3,96 dá 43; 4,8 dá 32; 6,7 dá 22.
**Orçamento prático: até cerca de 2,5 telas cheias por quadro.** Esse número vai no relatório de cada tela.

A orientação da Arm para Mali confirma o remédio: sem depth, só há duas formas de não pagar
por pixel coberto. Uma é desenhar opaco com blend desligado, para o Forward Pixel Kill matar
o fragmento de baixo. A outra é não rasterizar a área (recorte ou sub-retângulo) [1][2].
Camada com blend nunca é eliminada.

## 3. Otimizações, em ordem de ganho por esforço

Para todas: «medir» quer dizer o roteiro da seção 4, antes e depois, na C9.

### A. Causa da queda

**A1 · Login: fundo em uma passada opaca.** Esforço: pequeno.
- Onde: `src/login.c:408-419` (`desenharArteAlfa`: base neutra de tela cheia e, por cima, a arte de tela cheia),
  `src/login.c:421-430` (`desenharVeusAlfa`: halo `GFX_SOMBRA` e `GFX_VINHETA` de tela cheia),
  chamadas em `src/login.c:1262` e `:1277`.
- O que fazer: (1) não pintar a base neutra quando a arte está carregada, opaca e cobre a tela;
  (2) como o fundo do Login é parado, desenhar arte + halo + vinheta uma vez em textura, com o
  mecanismo de snapshot que já existe (`gfx_snap_comecar` `src/gfx.c:5405`, `gfx_snap_desenhar` `:5454`),
  e daí em diante pintar um quad opaco com blend desligado. Refazer a textura só quando a arte troca.
- Ganho esperado: de ~4,8 para ~1,3 tela. Pela regra acima, volta a 60 fps parado (L1, L2).
  O teclado (L3, L4) cai de ~7,3 para ~3,8; precisa de A4 para fechar.
- Por quê: quatro passadas com blend viram uma opaca; o resultado é o mesmo pixel, já composto.
- Risco: baixo. Memória de uma textura 1920×1080 RGBA (8 MB). Cuidar da troca de arte e da animação de entrada
  (enquanto a entrada anima, usa o caminho atual; congela ao terminar).
- Medir: `/tmp/nuvio-gfx-off` com os modos 55 e 56 antes (mostra o teto do ganho sem compilar);
  depois, roteiro L1 a L4. Prova de imagem: Barreira 1.

**A2 · Home M6: véus só onde têm cor.** Esforço: pequeno.
- Onde: `src/homem6.c:199-210` (`m6_hero_veus`: dois `gfx_degrade` no retângulo inteiro do hero;
  na Moderna é a tela toda), `:212-218` (`m6_veu_dinamica`), `:222-227` (`m6_veu_fileiras`);
  chamadas em `src/home.c:7114` e `:10058`; `gfx_degrade` em `src/gfx.c:5700`.
- O que fazer: o véu lateral tem alfa 0 depois de 72% da largura e o vertical tem alfa 0 até 50% da altura.
  Passar para o `gfx_degrade` só o sub-retângulo que pode ter cor, mantendo as coordenadas do degradê
  (mesmo padrão de `uSub` usado em `gfx_sombra_vazada`, `src/gfx.c:3250`).
- Ganho esperado: `GFX_GRAD4` de 2,94 para cerca de 1,5 tela, sem mudar um pixel.
- Por quê: hoje o shader roda e dá `discard` em metade da área; `discard` ainda custa o fragmento [1].
- Risco: baixo. Erro de borda de 1 px no limite do recorte; a Barreira 1 pega.
- Medir: modo 57 em `/tmp/nuvio-gfx-off` antes; roteiro H1 a H4 depois.

**A3 · Home M6: arte do hero + véus em uma passada opaca.** Esforço: médio.
- Onde: shader `GFX_ARTE_M6` e `GFX_GRAD4` (`src/gfx.c:1826` em diante), uso em `src/home.c:6619`;
  precedentes no próprio código: `gfx_hero_camadas` (`src/gfx.c:3294`) e `GFX_VITRINE_DIN`.
- O que fazer: um modo novo que amostra a arte e aplica as duas rampas no mesmo fragmento,
  opaco, com blend desligado e sem `discard`. Substitui três passadas (arte + dois véus).
  Com a base `GFX_COR` por baixo deixando de ser pintada quando o hero cobre a área (hoje 1,41 tela).
- Ganho esperado: Home de ~6,7 para ~2,5 telas somado a A2 e A5. É o item que leva H1 a H4 à meta.
- Por quê: opaco sem blend deixa o Forward Pixel Kill agir e corta leitura do framebuffer [1][2].
- Risco: médio. É shader novo; o dither e a troca de hero (crossfade) têm de sair iguais. A Barreira 1 cobre.
- Medir: roteiro H1 a H4; conferir `[qd-fill]` por modo.

**A4 · Teclado e painéis: não repintar o que fica coberto.** Esforço: pequeno.
- Onde: `src/login.c:1259-1281` (ordem de desenho com o teclado por cima); recorte já existente
  `gfx_cortar_invisiveis` (`src/gfx.c:2887`).
- O que fazer: com o teclado aberto, o fundo de A1 é pintado com o furo do painel opaco do teclado
  (sub-retângulo, como em `gfx_sombra_vazada`); painel Sólido desenha com blend desligado.
- Ganho esperado: L3 e L4 de ~3,8 para ~2,5 telas.
- Risco: baixo. Só vale para painel opaco; com Vidro o fundo continua inteiro.
- Medir: roteiro L3, L4, nos dois materiais.

**A5 · Sombra de cartão: só o anel de fora.** Esforço: pequeno.
- Onde: `gfx_sombra_caixa` (`src/gfx.c:5714`), chamada em `src/homem6.c:327-332`.
- O que fazer: o quad da sombra cobre o cartão mais 3σ de cada lado, mas o miolo fica sob um cartão opaco.
  Desenhar só o anel externo, com o padrão de `gfx_sombra_vazada` (`src/gfx.c:3250`).
- Ganho esperado: `GFX_SOMBRA_CX` de 0,66 para cerca de 0,25 tela; e cada fragmento poupado
  deixa de calcular 4 `exp`.
- Risco: baixo. Cartão com canto arredondado: o furo usa o mesmo raio.
- Medir: modo 58 em `/tmp/nuvio-gfx-off` antes; H1 a H4 depois.

### B. Picos durante o movimento

**B1 · Brilho do cartão em foco: chave de cache estável e menos trocas de alvo.** Esforço: médio.
- Onde: `gfx_brilho_gerar` (`src/gfx.c:5792`), chave em `:5803` (`texAsp, boxW, boxH, sig`);
  chamada em `src/homem6.c:287-293`.
- O que fazer: (1) a chave usa o tamanho arredondado do cartão; durante a mola do foco esse tamanho muda
  e a chave erra, refazendo 7 passadas de FBO. Quantizar para o tamanho final do foco.
  (2) trocar as 3 passadas H+V de 9 amostras por redução e ampliação em filtro duplo
  (5 amostras para descer, 8 para subir), que dá o mesmo desfoque com menos trocas de alvo [3][4].
- Ganho esperado: tira os picos de 67 a 95 ms ao mudar o foco (p99 de H1 a H3).
- Por quê: em Mali cada troca de FBO fecha uma passada de render; o filtro duplo foi medido como
  mais barato que o gaussiano separável justamente por isso [3][5].
- Risco: médio. A forma do brilho muda um pouco com o filtro duplo: comparar com a prancha (Plano 2).
  A parte (1) não muda imagem.
- Medir: `/tmp/nuvio-quadros`, contar linhas `[qd]` > 25 ms em H1 (15 passos à direita).

**B2 · Ordem dos FBOs no quadro.** Esforço: pequeno.
- Onde: `src/main.c:2578-2602` (`gfx_novo_quadro`, `gfx_ambiente_preparar`, `glClear`);
  capturas do vidro em `vidCapturar` (`src/gfx.c:4130`, `glCopyTexSubImage2D` em `:4170`)
  e `vidroFrost` (`:4209`, `:4226`); `gpun_descartar_cor` (`src/gpunivel.c:532`).
- O que fazer: todo trabalho fora da tela (brilho, ambiente, redução do vidro) antes do primeiro desenho
  na janela; cada FBO ligado uma vez por quadro; `glClear` no começo e descarte antes de desligar.
  Recapturar o fundo do vidro só quando o que está atrás mudou (o cache já existe; conferir os casos que o furam).
- Ganho esperado: 1 a 3 ms nos quadros em que o vidro recaptura; menos picos.
- Por quê: ligar de novo um FBO ou copiar a janela no meio do quadro força a GPU a fechar a passada
  e recarregar os tiles [5][6].
- Risco: baixo a médio. Mexe na ordem; o vidro tem de capturar o mesmo conteúdo. A Barreira 1 da seção 5 cobre.
- Medir: `[qd]` (fase `clr`) em telas com vidro: Ajustes, menu de contexto, OSD do player.

**B3 · Dither barato nas rampas grandes.** Esforço: pequeno.
- Onde: `nv_dither` (`src/gfx.c:459`), usado em `GFX_VINHETA` (`:1807`) e `GFX_GRAD4` (`:1826`).
- O que fazer: usar o caminho Bayer 4×4 em `mediump` nos modos de tela cheia; `highp` só onde aparece faixa.
- Ganho esperado: pequeno por fragmento, mas multiplica por tela cheia.
- Por quê: `mediump` é o padrão recomendado; `highp` custa mais ciclos na GPU fraca [7].
- Risco: baixo. Faixas visíveis no degradê; olhar na C9, não só no PNG.
- Medir: Mali Offline Compiler nos dois shaders (ciclos antes e depois) e roteiro H2.

### C. Custo de fundo (só se sobrar máquina)

**C1 · Não redesenhar quadro parado.** Esforço: médio.
- Onde: laço principal em `src/main.c:2578-2680`; hoje só existe `player_skip_present` (`:2675`, Android).
- O que fazer: uma marca de «sujo» por quadro (tecla, animação ativa, textura que chegou, relógio).
  Sem marca, não desenha nem troca o buffer; dorme até o próximo evento ou 1/60 s.
- Ganho: não melhora rolagem. Tira carga e calor da tela parada e libera a GPU para o decodificador.
- Risco: médio. Animação esquecida fica congelada. Entra desligado por flag e liga por tela.
- Fonte: remédio indicado pela Arm para quadro estático; `EGL_KHR_partial_update` fica como opção futura [8].

**C2 · Tráfego de uniforms.** Esforço: pequeno.
- Onde: `gfx_rect` (`src/gfx.c:2850-3218`): `rect` e `cor` enviados sempre; `ajustes_acento()` chamado por retângulo.
- O que fazer: cache dos uniforms que faltam, por programa; ler o acento uma vez por quadro.
- Ganho: CPU (`des`), hoje 1 a 6 ms. Pequeno, mas barato.
- Risco: baixo. Cache desatualizado dá cor errada; a Barreira 1 pega.

**C3 · Texto e upload de textura.** Esforço: grande. **Fica fora deste dia.**
- Onde: `src/text.c:169` (uma textura por frase, sem atlas de glifo), `src/tex_cache.c` (upload por nível com `glTexImage2D`).
- Só entra se, depois de A e B, o `[qd]` mostrar `des` acima de 8 ms ou picos casados com upload.
  Não é a causa da queda de 02/12. Decisão de adiar: **precisa do OK do dono**; o custo é de 3 a 5 dias a mais.

### O que não fazer

- Não mexer no blur do vidro: não é a causa e já é redução em meia resolução com cache.
- Não baixar o degrau de GPU da C9 para «passar». A meta é em `gpu-nivel 0`.
- Não adicionar `glFinish`, `glFlush` nem `glReadPixels` fora de captura de teste (`src/main.c:2084` já proíbe).

## 4. Como medir (igual antes e depois)

Sem código novo; os ganchos já estão no app.

1. `.ipk` compilado na IBM (`tools/arm.sh --ipk --build`, imagem `nuvio-webos-sdk`). Nada compila no Mac.
2. Na C9: arquivo `perf-tv` nos dados do app e `/tmp/nuvio-quadros` presentes (`src/main.c:150`, `:2460`).
3. Roteiro fixo por `/tmp/nuvio-key`: L1 a L4 (Login) e H1 a H4 (Home), os mesmos do relatório de 02/12,
   mais uma passada curta em cada tela nova dos fluxos (Detalhe, Busca, Ajustes, Player OSD, Ao vivo, Hub).
4. Três rodadas por build, uma fria e duas quentes. Saída: p95, p99, quadros > 50 ms e `fill` máximo por tela.
5. Custo por modo sem compilar: escrever o número do modo em `/tmp/nuvio-gfx-off` (`src/main.c:2980-2996`)
   e ler o fps. Serve para escolher o próximo alvo em minutos.
6. Repetir o roteiro na TCL (Android TV, APK release) no fim, uma vez.
7. Emuladores Tizen 5.5 a 10: uma captura de Login e Home por versão depois de cada lote de correções.
   Só imagem e log de shader; nenhum número de fps sai dali.

`tools/perf-compara.py` hoje só conhece 16 telas antigas e não checa orçamento. Ajuste de meio dia:
ler as tags de tela novas e imprimir PASSA ou FALHA contra a meta da seção 1.

## 5. As duas barreiras automáticas

| # | Barreira | Onde roda | Falha quando |
|---|---|---|---|
| 1 | Imagem igual: captura antes × depois das telas tocadas | IBM (`cap.py`) | diferença acima da tolerância calibrada (ver Plano 2, seção 5) |
| 2 | Orçamento de quadro na C9 | C9, `perf-compara.py` ajustado | alguma tela fora de p95 ≤ 16,7 · p99 ≤ 33,3 · 0 quadros > 50 ms |

Todo o resto (fill por tela, ciclos de shader, contagem de draw calls, TCL) é relatório.
Não trava merge. Sem aprovação humana no meio: PR para `integracao/2.1`, Devin confere e mergeia.

## 6. Cronograma de 1 dia, por máquina

Regra: cada correção é uma sessão, em worktree própria, com chave de liga e desliga. Ninguém espera ninguém.

| Máquina | Hora 0 a 2 | Hora 2 a 8 | Hora 8 a 18 | Hora 18 a 24 |
|---|---|---|---|---|
| IBM Ephemeral (48 CPUs) | Build `.ipk` e APK da ponta atual; capturas «antes» | 8 worktrees: A1, A2, A3, A4, A5, B1, B2, B3 (Neon escreve); builds parciais | Build único com todas as chaves; capturas «depois»; Barreira 1 | Build final; pacotes dos PRs |
| C9 (uma só, fila) | Roteiro completo na ponta atual; custo por modo com `/tmp/nuvio-gfx-off` | Livre para o Plano 2 | Uma rodada por chave, depois todas juntas | Roteiro completo, 3 rodadas; Barreira 2 |
| PC Windows (RTX 3080 Ti) | Sobe emuladores Tizen 5.5 a 10; capturas «antes» de Login e Home | Preview de TV no Windows para olhar cada correção | Capturas «depois» nas 6 versões Tizen, em paralelo | Repete com o build final |
| VPS Oracle | Emulador Tizen (KVM) de reserva; ajuste do `perf-compara.py` | Mali Offline Compiler nos shaders de A3 e B3 | Segunda fila de capturas Tizen | — |
| TCL (Android TV) | — | — | Roteiro com o APK do build único | Roteiro final |
| Mac | Só orquestra e revisa diff (subagente `sonnet`) | idem | idem | Relatório |

C1 (quadro parado) e C2 (uniforms) entram como nona e décima sessões na IBM se sobrar CPU; não seguram o dia.

Conflito de arquivo: A2 e A4 mexem em `homem6.c` e `login.c`; A3, A5, B1, B2, B3 mexem em funções diferentes de `gfx.c`.
A junção no build único é feita pela IBM na hora 8, em ordem fixa (A1, A2, A5, A4, A3, B1, B2, B3). Conflito de merge se resolve ali, uma vez.

Ponto de parada: na hora 12, se Login e Home não estiverem na meta com tudo ligado, o plano não abre rodada nova.
Entrega o que passou, com a tabela de custo por camada do que falta, e isso vai ao dono.

## 7. Fontes

1. Arm — GPU Best Practices, ordem de desenho e overdraw: <https://support.arm.com/documentation/101897/0304/Optimizing-application-logic/Optimizing-the-draw-call-render-order>
2. Arm — contadores do Mali-G76 (fragmentos por pixel, Forward Pixel Kill): <https://support.arm.com/documentation/102697/0109/Shader-core-functional-units?lang=en>
3. Marius Bjørge, «Bandwidth-Efficient Rendering», SIGGRAPH 2015 (filtro duplo): <https://community.arm.com/cfs-file/__key/communityserver-blogs-components-weblogfiles/00-00-00-20-66/siggraph2015_2D00_mmg_2D00_marius_2D00_slides.pdf>
4. FrostKiwi — explicação do Dual Kawase: <https://blog.frost.kiwi/dual-kawase/>
5. Peter Harris, «Mali Performance 2: How to Correctly Handle Framebuffers»: <https://developer.arm.com/community/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/mali-performance-2-how-to-correctly-handle-framebuffers>
6. Arm — «Understanding Render Passes»: <https://documentation-service.arm.com/static/6560a5942c8b3557fee70a16>
7. Apple — Best Practices for Shaders (precisão, leituras dependentes): <https://developer.apple.com/library/archive/documentation/3DDrawing/Conceptual/OpenGLES_ProgrammingGuide/BestPracticesforShaders/BestPracticesforShaders.html>
8. Peter Harris, «Mali Performance 3» e `EGL_KHR_partial_update`: <https://developer.arm.com/community/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/mali-performance-3-is-egl_5f00_buffer_5f00_preserved-a-good-thing> · <https://registry.khronos.org/EGL/extensions/KHR/EGL_KHR_partial_update.txt>
9. Hardware da C9 (Mali-G71 MP2): <https://rorygallagher2024.github.io/glasshouse/development/tv-specs/>

## Resumo

1. A queda de 02/12 é preenchimento: Login foi de 1,3 para 4,8 telas cheias por quadro e a Home de 1,0 para 6,7. O vidro não é a causa.
2. Origem: camadas de tela cheia com blend do #891 (Login) e do #914 (Home M6).
3. Orçamento tirado da C9: até cerca de 2,5 telas cheias por quadro.
4. Cinco correções pequenas (A1 a A5) juntam ou recortam essas camadas, sem mudar pixel; mais três (B1 a B3) para picos de foco, FBOs e dither.
5. Tudo em 1 dia: uma sessão por correção, em paralelo na IBM; um build único com uma chave por correção.
6. A C9 é o único gargalo: mede cada chave sem build novo. PC Windows e VPS rodam os emuladores Tizen; TCL mede no fim.
7. Meta absoluta em toda tela: p95 ≤ 16,7 ms, p99 ≤ 33,3 ms, 0 quadros > 50 ms. Sem base `v2.0.8`.
8. Só duas barreiras: imagem igual na IBM e orçamento de quadro na C9. O resto é relatório.
9. Build na IBM, fps na C9; emuladores Tizen 5.5 a 10 provam render e fallback, sem fps; sem Samsung física. Prazo real: 1 dia, pior caso 2.
10. Pendência para o dono: atlas de glifo e upload de textura (C3) ficam fora deste dia, salvo ordem contrária.
