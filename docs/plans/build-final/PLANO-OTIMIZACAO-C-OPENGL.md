# Plano 1 · Otimização do renderer C + OpenGL ES (TV)

11/12/2026 · TV · `origin/integracao/2.1` em `9d578cb18` · duas barreiras automáticas

## 0. Retrato inicial e prazo

**Começar já:** A1–A5, B1–B3, C3 (atlas e upload liberados), medição dirigida e [materiais](PLANO-MATERIAIS-UI.md).
C1/C2 e as oportunidades adicionais têm trilhas independentes, sem retirar motion ou qualidade.
A janela de 24 horas é conjunta, não dois dias em série. É uma meta para a rodada de motor.
Não há tempo observado que garanta terminar a integração em 24 ou 48 horas.

| Marco da rodada | Resultado verificável |
|---|---|
| H2 | SHA, tempos reais de build e instalação, referência L/H e custo isolado por modo disponível |
| H8 | Candidato integrado com seletores por correção; lista das que ainda estão em preparo |
| H12 | Quanto do problema histórico ainda se reproduz no Login e na Home; escolher o maior custo residual |
| H18 | Comparações por correção e pelo conjunto, inclusive material e motion |
| H24 | PRs, medições obtidas, lacunas identificadas e duração restante calculada pela fila real |

**Depois dos lotes:** medição tela a tela, inclusive composições, galeria e transições.
Os lotes de fluxo têm precedência. Se houver conflito, integrar primeiro o lote e reaplicar o motor no novo SHA.
Não confundir o lote de movimento do Login, já presente no SHA auditado, com a ordem de desenho de 02/12.

### Auditoria que abre a execução

1. Na IBM registrar SHA, compilador, flags, manifesto de rotas e arte. Ligar o retrato de tokens do Plano 2.
2. Identificar no log o renderer, versão GLES, extensões, drawable, alvo interno e degrau **efetivo**.
   Não inferir o chip pelo nome webOS ou Tizen; nem toda TV usa a mesma arquitetura.
3. No caminho SDL ES, `src/main.c:1297-1300` pede GLES2. `:1075-1076` pede zero depth/stencil;
   confirmar a superfície obtida. O teste não pode depender de early-Z ou de recursos exclusivos do ES3.
4. Medir o que o binário executa: `src/main.c:2581-2617` prepara frame, ambiente, alvo da GPU, clear e desenho;
   `:2682-2691` trata o salto específico de Android e chama swap. Não atribuir todo `clr` à GPU:
   a janela inclui preparo, troca de alvo, clear e ambiente. Comparar `prep`, `glclear`, `des`, `swap` e intervalo total.
5. `src/gfx.h:326` enumera 62 modos. O caminho ordinário usa um quad estático (`src/gfx.c:2134`),
   `gfx_rect` (`:2859`) e `glDrawArrays` (`:3227`). Há saídas precoces, caches e operações sem draw.
   `vidPassada` também emite draws diretamente (`:4129`); contar os dois pontos.
6. Na primeira execução comparar custo por modo, bandeira de mistura e motivo de recaptura.
   Pergunta inicial: ainda estamos limitados por fragmentos como em 02/12 ou por emissão, upload ou apresentação?

### O que cada plataforma pode provar

- **webOS:** `GL_VENDOR`, `GL_RENDERER`, `GL_VERSION`, `GL_SHADING_LANGUAGE_VERSION`, limites de textura,
  formatos de FBO, precisão fragment e extensões vêm do contexto **do app** [18–19]. A matriz WebGL da LG não
  descreve o processo SDL nativo. A identificação da C9 em [9] é secundária: anexar a string real do driver.
- **Tizen:** separar WGT (WebAssembly/WebGL) de TPK (contexto nativo do host). A API NUI distingue pedidos ES2/ES3;
  não promete o mesmo contexto em todas as versões [17]. No `teste-tizen`, dividir 5.5, 6.0, 6.5, 7, 8, 9 e 10
  entre Windows e VPS. Para cada pacote aplicável, registrar versão pedida/obtida, resultado de compilação e link,
  FBO completo, caminho escolhido e PNG. Erro de criação não é resultado de desempenho nem aprovação da alternativa.
- **GLES2 como base:** executar sem extensão; repetir com a capacidade que o contexto expõe. Testar programa,
  formato e símbolo antes de usar invalidate, PBO, fence ou timer. Não decidir por versão comercial do sistema.
  `src/main.c:1739-1744,2669` distingue intervalos de troca: capturas sem vsync não entram nas séries de tempo.
- **PowerVR:** no TBDR, visibilidade opaca pode ser resolvida antes de sombrear. `discard` e blend restringem
  o ganho. Para A2, recortar o quad antes do fragment; para A3, substituir somente o trecho que já cobre o destino.
  Manter a ordem dos demais quads. FP16 pode reduzir pressão de registradores ou executar como FP32 [14–15];
  medir B3 em vez de anunciar metade do custo. Para C3c, PBO só como variante ES3: alternar buffers, nunca
  esperar um buffer ocupado no caminho de desenho. Comparar bytes, tempo de cópia e cauda com subimagem ES2 [16].

## 1. Meta

Em toda tela de TV, na C9, 1920×1080, `gpu-nivel 0`, Vidro ligado:

| Medida | Meta |
|---|---|
| p95 do quadro | ≤ 16,7 ms |
| p99 do quadro | ≤ 33,3 ms |
| quadros > 50 ms | 0 |

Não há comparação com `v2.0.8` nem com `ed19ed754`. Só a meta absoluta.

Repetir Sólido mantendo o restante. Registrar também as variantes visíveis da escada de GPU.
Amostra fria inclui a primeira entrada; aquecida não pode esconder o primeiro quadro lento.
Nenhuma redução de resolução, desativação de efeito ou remoção de transição vale como otimização.

## 2. Diagnóstico de 02/12 e significado das contas

Fonte: `verificacao-pos-merge/fps-c9/RELATORIO.md`, braços `ed19ed754` e `93b202490` na C9.
Atribuição por modos introduzidos em [Login 891](https://github.com/iqui27/nuvio-native-legacy/pull/891)
e [Home 914](https://github.com/iqui27/nuvio-native-legacy/pull/914), não bisect conclusivo.
O teclado compartilha o fundo; não atribuir todo o custo adicional ao Login sem isolar a OSK.
O volume de blur por frame se manteve e o de vidro caiu; não sustentam começar reduzindo o vidro.
Os dados históricos mostram `des` de 1–6 ms e `clr` de 40–67 ms. São tempos no lado da CPU.

| Trecho | fps antes/depois | p95/p99 depois, ms | pico de preenchimento depois |
|---|---:|---:|---:|
| L1 parado | 59,9 / 32,5 | 42,2 / 49,9 | 4,83 |
| L2 campos | 60,0 / 30,6 | 42,7 / 53,0 | 4,84 |
| L3 teclado e-mail | 43,1 / 30,1 | 50,8 / 66,8 | 7,27 |
| L4 teclado senha | 48,8 / 27,8 | 67,1 / 69,0 | 6,93 |
| H1 15 Direita | 58,4 / 22,1 | 67,2 / 73,3 | 8,95 |
| H2 6 Baixo | 57,6 / 20,8 | 75,4 / 95,7 | 13,39 |
| H3 6 Cima | 58,3 / 22,6 | 75,0 / 81,3 | 8,45 |
| H4 Top Rated | 58,0 / 19,0 | 77,8 / 91,9 | 6,38 |

No Login, a amostra antiga continha `GFX_COR` 1,42, `SNAP` 1,01, `SOMBRA` 1,01, `VINHETA` 1,00 e `TELA_ARTE` 0,27.
Na Home: `GRAD4` 2,94, `COR` 1,41, `ARTE_M6` 1,31, `SOMBRA_CX` 0,66 e `BRILHO` 0,25.
São exemplos de composição, não parcelas a somar com o pico de outro quadro. A antiga hipótese de 2,5 telas
é uma referência para investigar, não um limiar universal de 60 fps.

### Como ler as estimativas abaixo

- Uma tela T = 1920 × 1080 = 2.073.600 posições. Uma superfície RGBA8 = 8.294.400 bytes; RGB8 = 6.220.800.
  São volumes lógicos. Cache, compressão, alinhamento e retenção em tiles mudam o tráfego físico.
- `gfx_fill` e `gfx_fill_modo` contam área antes do clear e do recorte final (`src/gfx.c:3052-3085`).
  Um `GFX_COR` opaco já pode virar `glClear`. O contador `gfx_fill_gpu` usa `fillGpuArea` após essa saída
  (`:3086-3091`, `src/gfx.h:600-614`). É estimativa geométrica, não contador de fragmentos do silício.
  Separar `gfx_fill_gpu_mist`, `gfx_vidro_fill`, cópias, binds, draws e tamanho do alvo. Não somar métricas sobrepostas.
- Em Mali, um opaco posterior pode eliminar trabalho pendente por Forward Pixel Kill [1–2]. Não contar com isso
  para mistura, discard ou dependência no destino. Em PowerVR, a remoção de superfícies ocultas também não
  autoriza reordenar transparências [14]. Não introduzir depth só para tentar recuperar custo da UI 2D.
- A ordem abaixo combina retorno, esforço e certeza. Executar em paralelo; validar uma mudança por seletor.
  Contas de exemplos são limites de trabalho evitável, não medições nem garantias de economia de tempo.

## 3. Otimizações, por ganho e esforço

### A. Causa provável da queda · atacar primeiro

**Como testar as previsões anteriores sem confundi-las com metas.** Guardar na planilha do experimento o fill
original, depois de cada seletor e do conjunto, por cena e modo. As hipóteses iniciais eram L1/L2 de ~4,8 para ~1,3 T,
L3/L4 de ~7,3 para ~3,8 T com A1 e ~2,5 T com A4, Home de ~6,7 para ~2,5 T com A2/A3/A5, `GRAD4` de 2,94
para ~1,5 T e `SOMBRA_CX` de 0,66 para ~0,25 T. Também se estimavam 1–3 ms em recapturas de B2 e atribuía-se a B1
a cauda de 67–95 ms. **Não são resultados nem critérios de aceite.** O percurso mudou, alguns fills eram clears,
o brilho já recebe o tamanho final e a soma das economias sobrepõe regiões. As contas abaixo substituem esses palpites
como método de previsão. Conservar o comparativo para explicar qual hipótese caiu e por quê.

#### A1 · Login: base coberta e composição estática · retorno alto, esforço baixo a médio

- **Onde:** `src/login.c:458-496,927-950,1725-1783`; `src/gfx.c:1807-1821,3033,5475-5489,5524`.
- **Mecanismo:** arte em cover usa `GFX_SNAP`. Pular a base apenas com textura carregada, cobertura integral,
  opacidade efetiva 1 e alfa opaco. Preservar base durante falta de arte, saída, transição ou área descoberta.
  Verificar `ambPendente`: retirar o clear não pode fazer a luz de fundo voltar (`src/gfx.c:3034-3045`).
- A chamada a `desenharVeus` dentro de `cartao` vem depois da sombra e do backdrop e antes da tinta.
  `veusFeitos` impede a segunda emissão. Não trocar a ordem achatando a tela inteira antes do painel.
  Durante a entrada manter a composição original. Na rota contígua `login_fundo_spec_desenhar`, compor arte, halo e vinheta em uma textura opaca se estáveis.
  Onde o painel se interpõe, separar a parte comum ou fundir apenas os véus consecutivos mantendo a ordem.
  Reaproveitar a disciplina de `gfx_snap_comecar/terminar/desenhar`, não ocupar o snapshot global de outra transição.
- **Conta:** o halo 800 + 2 × 180 = 1160 de lado vai de y = −40 a 1120. Visível: 1160 × 1080 = 1.252.800 px.
  Vinheta = T. Na rota inteiramente estática, três draws viram um: até 3.326.400 posições a menos por hit.
  Só remover a base pode poupar **zero** fragmentos se já era clear. Cobrar o preparo e ~7,91 MiB se RGBA8.
- **Risco e prova:** invalidar por geração, arte, viewport, dither, material e alfa. Comparar RGBA antes/depois
  em L1/L2, fade reduzido e normal, QR, erro e recuperação; medir L1–L4, cache hits e pico de alocação.
  Isolar 55 e 56 separadamente: 56 é o backdrop, não parte da vinheta que se pode simplesmente apagar.

#### A2 · Home M6: recortar só a cauda transparente · retorno alto, esforço baixo

- **Onde:** `src/homem6.c:194-227`, `src/home.c:7110-7115,10058`, `src/gfx.c:1826-1843,3259,5770`.
- **Mecanismo:** preservar o retângulo lógico e os quatro stops em RGBA não pré-multiplicado. Intersectar
  o scissor atual com x até 72% para o véu lateral e y de 50% ao fim para o vertical. Alternativa: `uSub`.
  Não remapear UV para o pedaço restante. Arredondar para fora no drawable e restaurar a tesoura do chamador.
- **Conta:** dois quads cobrem 2H, sendo H a área do hero. Restam (0,72 + 0,50)H = 1,22H.
  Economia geométrica até 1.617.408 px na Moderna ou ~790.733 em 1920×528 antes do arredondamento.
  Continuam dois draws. O `discard` em alfa ≤ 0,0005 já evita a escrita, não toda a interpolação.
- **Risco e prova:** Dinâmica e fileiras começam abertas, mas já ganham alfa no intervalo seguinte;
  não aplicar o mesmo corte a esses véus. Conferir H1–H4, limites x=72% e y=50% com zoom e foco animado.
  Exigir igualdade exata no mesmo backend. Comparar modo 57, área pós-scissor e custo dos novos estados.

#### A3 · Hero M6 em uma passada opaca · retorno alto, esforço médio

- **Onde:** `src/home.c:6615-6627,7102-7116`, `src/gfx.c:1905-1913,3021-3027,3303,5753-5761`.
- **Mecanismo:** caminho especializado para cover opaco, sem canto parcial, trailer, transição ou cor intermediária.
  Reutilizar precedentes `gfx_hero_camadas` e `GFX_VITRINE_DIN`. Calcular as rampas na ordem da prancha,
  primeiro lateral, depois base: `c = mix(mix(arte, lateral, aL), base, aB)`. Preservar dither e quantização.
  Pular a base coberta só após verificar o clear e a luz ambiente. Desligar blend só quando todo o destino for definido; não criar modo sem atualizar tabelas e limites da máscara.
- **Conta:** 3 draws passam a 1, até 2T = 4.147.200 posições a menos na Moderna ou 2.027.520 na Padrão.
  Contra A2 já aplicado, sobram até 1,22H a retirar. Não somar o teto cheio de A2 e A3.
- **Risco e prova:** ganho líquido depende da ALU extra. Rampa também cobre o vídeo; durante `gfx_furo_alfa`
  conservar A2 e alfa da janela. Verificar com/sem trailer, troca A/B, Dinâmica, Padrão e Moderna.
  Comparar máximos por canal e mapa de diferenças nos stops; medir 57/60, trocas de programa e H1–H4.

#### A4 · Teclado: remover apenas fundo comprovadamente oculto · retorno condicional, esforço baixo

- **Onde:** `src/login.c:1779-1783`, `src/teclado.c:1926-1946,2163-2190`, `src/gfx.c:2896,3259`.
- **Mecanismo:** distinguir IME nativo, `teSpecDesenhar` e teclado comum. Calcular `p` com a escala efetiva.
  Só no painel estabilizado e totalmente opaco, subtrair interior de scrim/sombra e dos desenhos cobertos
  antes dele. Guardar faixa de antialiasing e raio. `gfx_cortar_invisiveis` sozinho não conhece oclusão.
- **Conta:** `NV_C_GLASS_MODAL` termina em DB (219/255); `NV_C_GLASS_SOLID` em FF. No primeiro caso o ganho
  por oclusão é zero. No segundo, por camada elegível, até `(w−2r) × (h−2r)` px do retângulo interno.
  Exemplo de 1200×600, raio 30: 615.600 px (~0,297T). Quatro faixas podem custar três draws a mais.
- **Risco e prova:** nunca furar o que alimenta blur. Testar L3/L4, perfil, alternância de teclado, máscara,
  abertura e saída; comparar contorno e sombra pixel a pixel. Medir área, draws e custo nos dois materiais.

#### A5 · Sombra só no anel externo · retorno médio, esforço baixo

- **Onde:** `src/homem6.c:300-332,919-931,1036-1041`, `src/gfx.c:1844-1867,3259,5784-5796`.
- **Mecanismo:** `sombraFora` já atende casos especiais. Aplicar o furo arredondado ao cartão opaco ainda
  desenhado inteiro. Preservar offset da sombra (12/18) e centro do furo no cartão real, não no quad deslocado.
- **Conta:** σ = blur/2; área do quad `(w+6σ)(h+6σ)`. Exemplo 240×360, blur 28: 324×444 = 143.856 px.
  Teto antes dos cantos: 86.400 posições internas, cada uma com quatro avaliações de `nvErf` com `exp`.
  Comparar recortes extras com um anel triangulado. Não duplicar `sombraFora` em cartões translúcidos.
- **Risco e prova:** não vazar em placeholders, imagens com alfa, fade ou borda parcial. Comparar cantos,
  sombra e halos de dois cartões sobrepostos durante H1/H2; registrar modo 58, draws e `des`.

### Guia integrado em 11/12 · medir junto, sem disputar o lote VOD

O [lote da dock](https://github.com/iqui27/nuvio-native-legacy/pull/983) já entrou em `9d578cb18`.
Ele muda três premissas do motor. Não aplicar um patch de vidro escrito contra a assinatura antiga.

1. **Pacing da prévia webOS, prioridade alta, esforço baixo para isolar.** `src/main.c:2129,2654-2669,2698-2705,2727`
   passa a tratar o Guia ao vivo como UI de player. Sob `playerClockUi && guia_preview_no_ar() && ajustes_vidro()`
   calcula `wait = max(0, 17 − elapsed)` em milissegundos inteiros depois do swap. Exemplo: trabalho de 12 ms pede
   mais 5 ms; 1000/17 ≈ 58,82 fps nominais. Pode contrariar p95 ≤ 16,7 ms **mesmo com o fill resolvido**.
   Não é medição: há quantização, agendamento e uma tentativa explícita de reduzir picos. Na C9 registrar trabalho,
   espera pedida/real, intervalo de swap e apresentação em G-01 e G-04, com e sem vídeo e em V/S. Se confirmado,
   testar prazos absolutos fracionários no relógio de alta resolução, sem deriva, preservando o ritmo do vídeo e sem
   busy wait. Zero draws poupados. Comparar p95, p99, máximo, jitter, áudio/vídeo e resposta de foco; não remover o piso
   às cegas nem descontar a espera da métrica. Provar mesmo frame no mesmo instante, inclusive durante a reversão.
2. **Véu reutilizado, já existe.** `src/guiav5_doca.inc:206-221`, `src/gfx.c:5337-5375,2153-2166,6176-6198`:
   em webOS elegível `gfx_furo_veu_guia` pré-compõe duas rampas sobre alfa zero. No hit troca as duas rampas
   por uma cópia de T, além de evitar o desenho convencional do furo. Só nas rampas é 1 draw e até T a menos,
   mas há leitura da textura, custo frio e um alvo RGBA8 de 8.294.400 B em 1080p. Contar hits, reconstruções e
   memória ao sair do Guia; se houver perda recorrente, corrigir a chave, não duplicar cache. Validar RGB **e alfa**
   sobre vídeo, alternância de dither e orçamento leve, resize e saída. A máscara de diagnóstico desliga essa via:
   comparar por seletor específico, não por `gfx-off` que muda mais de uma variável.
3. **Dock regional.** `src/guiav5_doca.inc:885-903`, `src/gfx.c:4321-4390,4550-4587,4693-4698,4738-4745`.
   Enquanto move, `gfx_material_tv_regional` separa `semCaptura` de `semOclusao`. Proteger a folha acima e contar
   por região, não pelo frame inteiro: zero capturas da dock ao sair ou ocultar, no retorno ≤1 captura e ≤3 passadas.
   Se uma captura extra preencher a tela, B2 delimita até 291.600 saídas evitáveis; numa região de 25%, ~72.900
   antes das margens. Medir a região expandida, não aplicar este teto ao resto da folha. Comparar V/S no meio da
   entrada e em reversão com a grade rolando. Não tratar o vidro chapado transitório como falha de cache por padrão.

### B. Movimento, vidro e GPU por blocos

#### B1 · Brilho em foco: estabilidade e filtro duplo · retorno condicionado a misses, esforço médio

- **Onde:** `src/home.c:9887-9902`, `src/homem6.c:287-298`, `src/gfx.c:1868-1888,5798-5806,5862-5930`.
- **Mecanismo:** duas vagas já permitem brilho saindo e entrando. `m6_brilho_estavel` usa tamanho final
  arredondado quando recebe `capaFoco`; a Home já fornece `me.fw/fh`. Não presumir miss a cada mola.
  Contar por textura, `texAsp`, `boxW`, `boxH`, σ e expulsão. Estabilizar só chamadores realmente instáveis.
- **Conta por miss:** preparo elíptico + três pares H/V = sete draws no alvo de lado maior 128.
  Se quadrado, seis filtros × nove taps × 16.384 = 884.736 amostras, sem o preparo comum.
  Testar um par Dual Kawase/dual-filter [3–4]: descer 128→64 com cinco taps e subir com oito = 151.552 amostras.
  São quatro draws a menos neste protótipo, não uma garantia de mesmo raio. Dois pares RGBA8 128² ≤ 256 KiB.
- **Risco e prova:** reter pré-multiplicação e a elipse antes do filtro. Comparar perfil radial, energia,
  centro e alfa na borda em repouso, meio da mola, troca rápida e último item sem arte. Um kernel diferente
  não é pixel idêntico por definição. Manter a variante exata se a prova falhar. Medir H1–H3 frias e quentes.

#### B2 · Vidro e ordem de FBOs · retorno alto em recaptura, esforço médio

- **Onde:** `src/gfx.c:2374-2399,3947-3964,3973-3999,4099-4138,4139-4211,4224-4253,4664`;
  `src/main.c:2581-2611`, `src/gpunivel.c:344-374,532-535`.
- **O que já existe:** 8 slots, até 4 regiões por captura; alcance 68 px, folga 64 px, mais seis texels de
  proteção no quarto. `vidroFrost` seleciona qualidade; é `vidReter` que copia o fundo limpo inteiro.
  `vidCapturar` dispensa `glCopyTexSubImage2D` quando recebe `source`. `vidPassada` liga cada alvo uma vez,
  limpa e desenha todas as regiões. Não propor instalar esse cache de novo.
- **Conta da cadeia 1080p:** meia resolução limitada a 960×540. Em 1080p a primeira redução pode ir diretamente
  a 480×270. Na qualidade cheia seguem 240×135 e volta a 480×270, isto é, 291.600 saídas para cobertura total.
  Shader atual usa 4/4/8 taps: 129.600×4 + 32.400×4 + 129.600×8 = 1.684.800 leituras lógicas.
  Em 4K a rota comum acrescenta redução para 960×540; a regional com `ateTresPassadas` a evita. Não trocar isso por blur de tela cheia ou duplicar o 1/2.
- **Ganho:** uma cópia RGB8 integral poupada = 6.220.800 B lógicos. Com região de 25% já expandida, copiar
  só a região evita 4.665.600 B. Em três passadas e quatro regiões são até 12 draws; unir duas regiões
  sobrepostas reduz três draws se a área adicional não custar mais. Medir área real, não só o número de caixas.
- **Ordem:** adiantar apenas o que independe da janela. Renderizar até concluir cada alvo, clear integral com
  scissor correto, sem quebrar o passe entre camadas equivalentes [5–6]. Manter as dependências do backdrop.
  Descarte só se conteúdo antigo não for lido e houver suporte no contexto. Não invalidar cor usada na passada
  seguinte, na apresentação ou num cache. Não trocar `glClear` de `vidPassada` por descarte indefinido.
  Android tem veto explícito por regressão. No TPK verificar `glInvalidateFramebuffer` ES3 ou `EXT_discard_framebuffer`.
- **Risco e prova:** recapturar quando muda arte, posição fora da folga, vídeo, recorte, tema ou degrau.
  Rodar menu sobre Home, folha, OSD, detalhe→temporadas e rolagem com corte. Comparar áreas internas e halo
  fora da caixa; procurar fundo velho. Medir `gfx_vidro_capturas/passadas/copia/fill`, binds, `clr` e tempos totais também em Ajustes e no menu de contexto.

#### B3 · Precisão e dither · retorno a medir, esforço baixo

- **Onde:** `src/gfx.c:459-474,1807-1812,1826-1843,3973-3979`; `src/gfx_upscale.h:1-26`, `src/gfx_sgsr.h:35-43`.
- **Mecanismo:** comparar ruído atual e Bayer 4×4 leve nas rampas; `mediump` apenas para grandezas tolerantes [7, 15].
  Preservar `highp` quando disponível em UV, deslocamento subpixel, peso de texto e posição em 1080p/4K.
  Respeitar o fallback sem alta precisão e os `#ifdef` usados pelo compilador YaGL.
- **Conta:** vinheta + duas rampas cheias = até 3T invocações potenciais, menos recortes e descartes.
  Trocar precisão economiza zero draws e zero área. Medir ciclos por shader no Mali Offline Compiler na VM,
  depois tempo real L1 e H2; estimar trabalho ALU como diferença de ciclos × fragmentos elegíveis, não em ms.
- **Risco e prova:** `nv_dither` também modula alfa para vídeo. Conferir faixa escura, legenda fina e fundo sobre
  vídeo; comparar canais e histograma por rampa, além de inspeção na C9. Não desligar dither para obter nota.

### C. Custo de fundo, texto, upload e submissão

#### C3a · Texto: eliminar rasterização e cor duplicadas antes do atlas · início imediato

- `src/text.c:39,169,218-235,2031-2046,2060-2082,2107-2113`: cache de 512 linhas com hash e LRU.
  Quatro linhas são o piso; depois o orçamento admite até 64 ou 24 ms. Só esse teto supera 16,7 ms.
  Evitar trocar um quadro longo por texto chegando aos pedaços: preparar linhas previsíveis antes da entrada.
- `src/text.c:3068-3069,3081-3082,3090-3091`: medir `txt_bloco_dir` quando só calcula altura ou alfa é zero.
  Manter a quebra, largura e `leading`, mas não pedir textura invisível se não for aquecimento intencional.
  Uma linha nova de 512×48 RGBA8 custa 98.304 B de envio; dez misses evitados = 983.040 B.
- A chave inclui RGB e variante CJK. Para texto monocromático reutilizar máscara branca e colorir no desenho.
  Três cores da mesma linha passam de 294.912 para 98.304 B em RGBA8. Não recolorir emoji multicolorido.
- Provar posições, kerning, tracking, peso, reticências, cor e alfa em foco/repouso, inclusive durante fade.
  Medir `txt_ms`, pendentes, uploads, hits, despejos e tempo até a última linha correta em Login, Busca e OSD.

#### C3b · Atlas de glifos e batching/VBO · liberado, esforço alto

- **Onde:** `src/text.c:1760-1774,2031-2046,2107-2113`, `src/gfx.c:472-474,2134,3094-3099,3213-3227`.
- **Mecanismo:** conservar o cache de frases para estáticas; no texto variável separar shaping da rasterização.
  Chave por face, ID do glifo posicionado, escala, estilo, variação, hinting e fase subpixel. Guardar bearings,
  advances e offsets do layout existente. Não indexar por byte UTF-8. Testar ligaturas, RTL, CJK e fallback [11–12].
  Alocar páginas com guarda para filtro linear e geração por slot. Invalidar UV ao reciclar e recriar após perda de contexto.
- Página de 1024² em um canal = 1 MiB lógico ou 4 MiB RGBA8; validar `GL_MAX_TEXTURE_SIZE` e formato amostrado.
  Um glifo 32×40 mais 1 px de borda por lado = 34×42 = 1.428 B em um canal. Dez novos = 14.280 B.
  Não contar economia antes de incluir páginas ociosas, padding e texto que ainda usa o cache antigo.
- Agrupar quads consecutivos por página/programa, blend, scissor, FBO, opacidade e transformação. Quebrar lote
  antes de captura de fundo, vídeo ou mudança de estado. Preservar ordem. Uma frase já é um draw, não um por letra.
  Exemplo: 20 linhas no mesmo estado → 1 draw em vez de 20; se trocar página 20 vezes, ganho zero.
- Manter VBO estático para caminho imediato. Para atlas, anel de buffers reutilizáveis, atualizações antes dos draws;
  100 quads × (4 vértices × 20 B + 6 índices × 2 B) = 9.200 B com o layout proposto. Não pressupor persistent mapping.
  Em ES2 alternar armazenamento; em ES3 testar fence sem espera apenas se suportado. Evitar sobrescrever memória em uso [10, 16].
- **Prova:** comparar baseline da fonte, formas, pixels nas bordas, quebra, acentos, máscara de senha e emoji,
  com paginação e expulsão forçadas. C9: `des`, binds, bytes, tempo frio/quente, RSS e p99 na rolagem de títulos.

#### C3c · Upload: orçamento por cadeia completa · liberado, retorno alto se o pico coincidir

- **Onde:** `src/tex_cache.c:435-444,2781-2802,2822-2825,2842-2851,4630,4774-4781,4828-4852,4880-4898,4925-4946`.
- Já existe `glTexSubImage2D` em faixas no nível 0. O tamanho da faixa depende do perfil. O limite de 1 MiB
  classifica custo SOLO, não é o tamanho da faixa. `subirNiveis` percorre toda a cadeia CPU em um passo.
  Android e Utgard usam mipmaps CPU por padrão; não forçar `glGenerateMipmap` onde houve custo alto.
- **Conta:** somar `4 × w × h` por nível até 1×1, com piso e mínimo 1. Um pôster 384×576 passa de 884.736
  para 1.179.636 B com cadeia completa, cruzando 1 MiB sem cruzar no nível zero. Um hero 1920×1080 teria
  2.764.220 B extras se a rota gerar mips. Não presumir que todo hero os gera.
- Usar os níveis existentes de fato no orçamento; `bytesTexturaMip` arredonda para cima e o gerador para baixo.
  Em 960×540 a conta conservadora é 2.765.208 contra 2.764.220 B. Não reduzir reserva antes de conhecer a cadeia.
  Fatiar por nível e linha preservando alinhamento, pitch e estado de publicação. Reservar antiga e nova até sucesso.
- Testar pool compatível por formato e nível, sem escrita no recurso em voo. Ao reutilizar nome, invalidar fontes de
  blur, brilho e backdrop (`src/gfx.c:2188-2200`, `src/gfx.h:731-733`). Falha deve manter a imagem anterior completa.
  Comparar máximo histórico `uplPiorMs` com janela conservadora por classe; não deixar a fila sem progresso.
- **Prova:** H1–H3 com pôster novo, promoção de hero, retorno rápido e falha de mip. Verificar primeiro quadro nítido,
  nenhum preto ou arte velha. Medir `bomb`, bytes por quadro, espera, tempo GL, memória antiga+nova e picos >50 ms.
  Separar gargalo do decode, upload e sincronização; upload não é custo exclusivamente de CPU.

#### C1 · Quadro parado e retângulos sujos · esforço médio

- `src/main.c:2581-2617,2682-2691`: invalidar por tecla, cursor, rede, arte, fonte pendente, animação, relógio,
  vídeo, resize e retorno do aplicativo. Sem nada novo, aguardar evento ou próximo prazo; não bloquear processamento.
  Habilitar por tela com seletor reversível. Até provar todos os prazos, limitar a espera a 1/60 s e acordar por evento.
  Um segundo realmente imóvel a 60 Hz permite evitar até 60 submissões, não melhorar fps durante movimento.
- Para atualização parcial [8], confirmar suporte EGL e idade do buffer. União do dano antigo e novo com histórico
  necessário; expandir por sombra e dependências de blur. Idade zero/desconhecida exige redesenho total.
  Exemplo: dano final 400×200 = 80.000 px, 3,86% de T. Não assumir que SDL preserva o backbuffer.
- **Prova:** comparar sequência com redesenho total, inclusive primeira tecla após repouso e relógio virando.
  Registrar swaps poupados, latência tecla→primeiro quadro e p99 ativo. Repouso sem swap não é uma amostra de 60 fps.

#### C2 · Uniforms, alocações e chamadas de estado · esforço baixo

- `src/gfx.c:3094-3099,3121-3135,3213-3227`: programa e bind já têm cache. Medir uniform por local ativo;
  cachear cor, parâmetros e acento por programa/geração. Login altera o acento durante o quadro (`src/login.c:1728,1784`);
  ler uma vez por frame sem invalidação é incorreto. Resetar no relink, troca externa ou perda de contexto.
- Exemplo: 100 retângulos de mesma cor e programa poupam 99 `glUniform4f`, não 99 draws.
  Medir CPU `des`, acertos e chamadas em H2, OSK e menu. Comparar acento antes/depois de modal e restauração.
- `src/gfx.c:4057,4914,4957-4958`: separar alocação de ruído e sondas da navegação comum. Medir malloc/free,
  bytes temporários e pico por quadro, sem log por chamada. Só reservar arena reutilizável onde houver recorrência.
  Exemplo: eliminar N buffers repetidos de B bytes evita N×B de alocação cumulativa, não N×B de RSS.

### D. Oportunidades adicionais observadas no código

1. **Compilação na primeira Home.** `src/gfx.c:2011,5753-5761`: `progM6` aceita quatro índices e monta sob demanda.
   Medir quantos links ainda ocorrem no primeiro H1. Preparar só os faltantes no contexto correto durante tempo ocioso;
   até quatro links saem do trecho, nenhum é eliminado. Comparar início a frio, primeiro foco e primeira imagem;
   não transferir o engasgo para o boot nem trocar a variante GLSL. Confirmar erro e fallback em Tizen.
2. **Cache de miniaturas separado do vidro.** `src/gfx.c:297-298,5982-5993,6059-6079,6102-6134`:
   16 vagas, no máximo duas gerações por quadro, chave de origem/hash/passo. Cada miss custa quatro draws e
   `96×270 + 3×96×54 = 41.472` saídas. Antecipar somente a imagem prevista, mantendo prioridade da visível.
   Não confundir `gfx_desfocado_tela` com a cadeia do backdrop. Medir misses e comparar orientação e raio em L1/H1.
3. **Memória RCAS.** `src/gpunivel.c:245-251,281-287,545-546,583-590,644-674`: quando habilitado, RCAS pode
   manter alvo do drawable após mudar a opção. Liberar depois de inatividade medida, sem recriar a cada tecla.
   Até 8.294.400 B em 1080p ou 33.177.600 B em 4K RGBA8, zero se não criado. Respeitar vetos de GPU e HDR.
   Testar alternância, resize e bordas de texto; registrar criação, memória, p99 e imagem. Na C9 sem rota ativa,
   registrar não aplicável, não reivindicar ganho. Validar a rota alternativa por imagem nos emuladores.
4. **Readback e sincronização.** `src/main.c:988`, `src/gfx.c:4918,4935,4946,4960,5492-5509,6151`:
   uma captura RGBA 1080p devolve 8.294.400 B. A sonda de snapshot preto usa até 3×1100×4 = 13.200 B e pode
   sincronizar mesmo pequena. Contar ocorrências e preservar a proteção da TCL. Isolar capturas de teste;
   sem `glFinish`, `glFlush` forçado ou novo `glReadPixels` no percurso medido. Provar recovery da tela preta e medir a abertura
   de Salvos na C9 com o mesmo conteúdo, sem remover verificação funcional para melhorar o número.

## 4. Roteiro reproduzível antes/depois

1. Build `.ipk` na IBM (`tools/arm.sh --ipk --build`, imagem `nuvio-webos-sdk`), APK release para TCL.
   Worktrees isoladas, um único integrador do binário com seletores por alteração. Mac só orquestra e revisa.
2. Na C9 ativar `perf-tv` nos dados do app e `/tmp/nuvio-quadros` para diagnóstico (`src/main.c:152,2463-2471`).
   `/tmp/nuvio-key` reproduz teclas. Fixar intervalo entre elas, catálogo, arte, idioma, estado inicial e resolução.
3. Diagnóstico: `/tmp/nuvio-gfx-off` relido a cada 3 s (`src/main.c:2995-3011`). Isolar 55, 56, 57, 58, 59 e 60,
   esperar confirmação do modo e restaurar máscara zero. Desligar modo altera a imagem; nunca é variante de aprovação.
4. Medição: alternar antes/depois **da implementação**, sem mudar a cena. Coletar uma rodada fria e duas quentes
   por braço e trecho, em ordem A/B, B/A, A/B. Alternar seletor só no limite do trecho e reiniciar caches comparáveis.
   Testar o conjunto depois dos pares. Registrar temperatura/pausas, relógio, vsync e degrau a cada mudança.
5. `[qd]` só mostra >25 ms; `[qd-rect]` amostra a cada 30 quadros. `tools/perf-compara.py:16-22,66-72,100-107`
   estima percentis de janelas. Estender para série de intervalos completos com relógio de alta resolução, buffer
   pré-alocado e escrita posterior. Guardar quadro, cena, tempo, material, modo, CPU por fase, uploads e fill.
6. Ordenar intervalos por trecho e rodada; percentil de posto `ceil(p×N)`, sem arredondar antes da comparação.
   Informar N, duração, p50, p95, p99, máximo e número >50 ms. Não esconder primeiro quadro, reinício ou troca de tela.
   Contar separadamente suspensão real, espera intencional sem redraw e primeira resposta. Não misturar telas.
7. A imagem vem de execução separada: mesmo binário, SHA de recursos, tempo congelado, arte, foco e subpixel.
   Para mudança exata comparar dimensões e bytes de RGBA decodificado; relatar número de pixels alterados, máximo
   por canal e região. Para filtro ou backend distinto usar a calibração do Plano 2 e declarar paridade, não identidade.
8. Windows e VPS dividem emuladores Tizen 5.5 a 10 (`teste-tizen`): shaders, recorte, controle, fallback, Login e Home
   antes/depois por versão. TCL repete o roteiro como prova visual. **FPS real apenas na C9.**

## 5. Duas barreiras automáticas

| Barreira | Agora | Depois dos lotes |
|---|---|---|
| 1 · Imagem | IBM: antes/depois dos trechos tocados, mais PNG aprovado ao corrigir divergência conhecida | Todas as cenas e estados aplicáveis, incluindo motion e os materiais |
| 2 · Tempo | C9: metas absolutas nos trechos do motor | C9: mesmas metas em cada tela, sem média entre telas |

Sem amostra exigida não há PASSA. Custos por camada, compilador offline, memória, TCL e emuladores são relatórios.
O `perf-compara.py` estendido imprime PASSA/FALHA por rota e retorna erro se faltar série ou meta.
Devin confere e integra via PR. Não criar terceira barreira nem bloquear outro lote por uma alteração experimental de motor.

## 6. Uma janela compartilhada de 24 h · metas de trabalho, não durações medidas

| Janela | IBM e VMs em paralelo | Dispositivos e Windows |
|---|---|---|
| H0–2 | Registrar SHA e rodar auditoria, build ARM inicial e instrumentação. Dividir A1/A4, A2/A3/A5, B1–B3, C3a, C3b e C3c por função, com um integrador de `gfx.c`. | C9: primeiro bloco para referência L/H assim que o pacote chegar. Windows e VPS: distribuir emuladores Tizen 5.5 a 10; levantar caminhos e extensões. |
| H2–8 | Worktrees isoladas, compilação e provas por trecho; juntar com os consertos de material no mesmo candidato. Não instalar na C9 a cada diff. | C9 reservada para as âncoras do Plano 2. Windows/VPS: logs de compilação GLSL, textura, recorte, fallback e capturas. |
| H8–18 | IBM: comparar PNG, corrigir por causa, compilar o conjunto. VMs disponíveis dividem testes de texto, upload e diffs. | C9 em fila única: alternar implementações, primeiro A, depois B e C3; TCL com APK release para imagem e interação. |
| H18–24 | Consolidar candidato e resultados reais, custo dos itens ainda abertos e PRs para `integracao/2.1`. | C9: repetir trechos críticos do conjunto. Windows/VPS: regressão Tizen. Mac só orquestra. |

Não há duração verificada por rodada. Em H2, publicar tempo observado de build, instalação e trecho; recalcular fila pela soma das rodadas na C9, não pela quantidade de VMs. Se faltar prova, marcar pendente e continuar o trabalho; não alterar meta nem excluir item. Só a C9 fornece fps real neste plano. Emuladores não representam a GPU Mali ou PowerVR da TV.

### Encadeamento das máquinas e fase final

- IBM Ephemeral: filas independentes para A1/A4, A2/A3/A5, B1–B3, C3a–c e C1/C2/D. Neon implementa C delimitado,
  Claude revisa. Medir capacidade antes de aumentar concorrência. Worktree não impede conflito lógico em `gfx.c`.
- Integrar em ordem A1, A2, A5, A4, A3, B1, B2, B3, C3 e demais seletores. Unificar invalidação de cache e métricas.
  Não desativar uma correção que falhou e declará-la pronta. Registrar reprovação com os dois PNGs e o trecho correspondente.
- Recalcular prazo: maior duração entre filas paralelas + integração serial + rodadas restantes da C9 sem sobreposição.
  `tempo TV = instalações × tempo medido + soma de durações dos percursos × repetições + restaurações`.
- A [lista de lotes](PLANO-MATERIAIS-UI.md#fase-final) determina quando começar a medição integral. Cobrir Login,
  Home, Detalhe, Busca, Dock, Ao vivo/VOD, Biblioteca, perfis, Ajustes, player/OSD, Juntos, Hub e demais rotas do mapa.
  Aumentar o inventário por estados de código sem prancha; não limitar aos nomes antigos de `EXPECTED`.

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
10. [Arm — Efficiently Updating Dynamic Resources](https://developer.arm.com/community/arm-community-blogs/b/mobile-graphics-and-gaming-blog/posts/mali-performance-6-efficiently-updating-dynamic-resources): rotação, atualizações e sincronização implícita.
11. [FreeType — imagens e métricas dos glifos](https://freetype.org/freetype2/docs/tutorial/step2.html) e [HarfBuzz — fontes e faces](https://github.com/harfbuzz/harfbuzz/blob/main/docs/usermanual-fonts-and-faces.xml).
12. [Skia — cache e atlas](https://skia.googlesource.com/skia/%2B/aa5f38f0ba7d3aa1a4a58e34b3add7b8412c1638/src/gpu/text/GrGlyphCache.cpp) e [exemplo C FreeType/HarfBuzz](https://github.com/rougier/freetype-gl/blob/master/demos/harfbuzz.c).
13. [Khronos — referência ES2](https://registry.khronos.org/OpenGL-Refpages/es2.0/xhtml/) e [especificação GLES2](https://registry.khronos.org/OpenGL/specs/es/2.0/es_cm_spec_2.0.pdf): semântica de buffers, subimagens, scissor e readback.
14. Imagination — [TBDR](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/tile-based-deferred-rendering-index.html), [discard](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/rules/do-not-use-discard.html) e [alpha blend desnecessário](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/rules/do-not-use-alpha-blend-unnecessarily.html).
15. Imagination — [precisão](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/demystifying-precision.html) e [FP16 e conversões](https://docs.imgtec.com/performance-guides/low-level-glsl/html/topics/fp16-precision-and-conversions.html).
16. Imagination — [agrupar por material](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/rules/do-group-per-material.html), [buffers em voo](https://docs.imgtec.com/starter-guides/powervr-architecture/html/topics/rules/do-not-update-data-buffers-mid-frame.html), [upload de textura](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/uploading-textures-efficiently.html) e [PBO](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/uploading-textures-into-pbos.html).
17. Samsung — [GLESVersion](https://samsung.github.io/TizenFX/stable/api/Tizen.NUI.GLESVersion.html), [GLView](https://samsung.github.io/TizenFX/stable/api/Tizen.NUI.BaseComponents.GLView.html) e [SDL/WebGL no caminho WebAssembly](https://developer.samsung.com/smarttv/develop/extension-libraries/webassembly/tizen-wasm-player/using-tizen-wasm-video-decoder.html).
18. LG — [APIs Web de 2019](https://webostv.developer.lge.com/assets/web-api/Supported_Standard_Web_APIs_2019.pdf#page=9) e [versões do motor Web](https://webostv.developer.lge.com/develop/specifications/web-api-and-web-engine).
19. Khronos — [glGetString](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Refpages/main/es2.0/glGetString.xml) e [glGetShaderPrecisionFormat](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Refpages/main/es2.0/glGetShaderPrecisionFormat.xml).

## Resumo

1. Motor agora: A1–A5, B1–B3 e C3 (atlas e upload liberados), em paralelo aos lotes prioritários.
2. Meta de uma rodada em 24 h; duração real recalculada na primeira medição, sem promessa de conclusão da integração.
3. Começar pelo preenchimento do Login e da Home; proteger a ordem de motion atual.
4. IBM compila; Windows e VPS verificam Tizen 5.5–10; apenas a C9 mede fps.
5. Duas barreiras: imagem e tempos absolutos. Medição tela a tela só após os lotes.
