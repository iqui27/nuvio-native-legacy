# Plano 1 · Otimização C e OpenGL ES · só TV

## 1. Começar pelo que roda (11/12/2026, `origin/integracao/2.1` em `a0797ef0d`)

**Agora: motor em paralelo aos lotes, meta de 24 h corridas para a rodada. Depois dos lotes: medição de todas as telas.** Não é uma previsão de término da integração. O plano de materiais usa a mesma janela, as mesmas máquinas e a mesma fila da C9. Se houver conflito, o lote entra primeiro; reaplicar o motor sobre o lote e repetir a prova afetada.

- Na IBM, registrar o SHA efetivo, conferir as chamadas ativas de Login/Home, os perfis de material e o uso de tokens com o [retrato do Plano 2](PLANO-MATERIAIS-UI.md). Não inferir custo por nome de shader. Há 62 modos (`src/gfx.h:326`), VBO estático (`src/gfx.c:2134`), `gfx_rect` com uniforms e um draw por quad no caminho normal (`src/gfx.c:2850,3090,3218`); sem depth (`src/main.c:1071-1074`). Cor opaca de tela cheia já pode virar clear (`src/gfx.c:3024`); área pedida não é tempo de GPU.
- Na C9, repetir os trechos de 02/12: L1 Login parado, L2 foco nos campos, L3/L4 teclados de e-mail/senha; H1 15 Direita, H2 6 Baixo, H3 6 Cima, H4 Top Rated. Fixar conteúdo, arte, layout, material, degrau e sequência de teclas. Medir também a primeira fileira fria para C3. Não é a varredura final.
- Evidência histórica: `verificacao-pos-merge/fps-c9/RELATORIO.md`, `ed19ed754` × `93b202490`. Login passou de ~1,3 para 4,83 telas de preenchimento e de 59,9 para 32,5 fps; Home H2, de 1,02 para 13,39 de pico e de 57,6 para 20,8 fps. Lotes [Login 891](https://github.com/VRF-Tech/nuvio-native-legacy/pull/891) e [Home 914](https://github.com/VRF-Tech/nuvio-native-legacy/pull/914) já integrados. Atribuição pelos modos 55–60, não por bisect. `clr` de 40–67 ms, `des` de 1–6 ms e blur estável apontam primeiro para sobreposição de camadas. Não provam quanto cada uma custa hoje. Nem 2,5 telas de fill nem `v2.0.8` são critério de aprovação.

## 2. Trabalho simultâneo, em ordem de retorno esperado por esforço

Todas as linhas A, B e C3 começam agora. Ganhos são hipóteses, não fps prometidos. Para cada linha, comparar ligado/desligado na C9 no mesmo binário de teste, além do tempo completo de quadro. O mecanismo atual desliga modos inteiros (`src/main.c:2980-2996`); serve apenas para diagnóstico. Adicionar seletores independentes para comparar implementações com a mesma imagem.

| Ação e ponto no código | Ganho esperado e mecanismo | Risco e medida específica na C9 |
|---|---|---|
| **A1 · Login** `src/login.c:469-493,927-947,1725-1783` | Omitir a base neutra apenas sob arte opaca, válida e integral. Reutilizar partes estáticas; reduzir trabalho por pixel em L1–L4. | Desde a mudança de motion há conteúdo entre arte e véus. Não assar ambos atrás do painel. Preservar fades, entrada reduzida, erro e troca de arte. Comparar fill por modo, tempo e memória; uma cópia RGBA 1080p custa ~7,9 MiB. |
| **A2 · Véus M6** `src/homem6.c:199-227`, `src/gfx.c:5700` | Recortar o lateral a 72% da largura e o vertical à metade inferior, mantendo UV original: até 0,78 área de hero a menos por par. Não aplicar os mesmos cortes à Dinâmica ou fileiras. | Restaurar scissor anterior e arredondar para fora; conferir emenda de 1 px e fill do modo 57 em H1–H4. |
| **A3 · Hero** `src/home.c:6619,7114`, `src/gfx.c:1826,3294` | Onde a composição permitir, amostrar arte e resolver as duas rampas em uma passada opaca sem blend. Alternativa a A2 no mesmo trecho; não somar ganhos. | Manter ordem, dither, crossfade e vídeo. Comparar draws, fill e p99 durante troca do hero; A2 atende o caminho não fundido. |
| **A4 · Teclado** `src/login.c:1779-1783`, `src/gfx.c:2887,3250` | Retirar da pintura de fundo apenas o interior comprovadamente opaco do painel. | Nunca furar sob vidro, cantos ou transição. Comparar L3/L4 em Vidro e Sólido, área poupada × draws adicionais. |
| **A5 · Sombras** `src/homem6.c:300-332`, `src/gfx.c:5714` | Já existe `sombraFora`. Nos cartões opacos ainda elegíveis, evitar o miolo coberto para executar menos fragmentos caros. | Preservar raios, luz e bordas; comparar custo do recorte extra ao modo 58 em H1–H4. |
| **B1 · Brilho** `src/homem6.c:287-293`, `src/gfx.c:5792-5803` | O tamanho final arredondado já é usado quando disponível. Contar falhas por chave antes de corrigir chamadas instáveis. Testar filtro duplo de 5/8 amostras contra as seis passadas H/V [3–4]. | Halo e raio podem mudar. Medir falhas, trocas de FBO e p99 no foco H1. Não presumir que toda mola invalida cache. |
| **B2 · Vidro/FBO** `src/gfx.c:4066-4170,4209-4226,4653`, `src/gpunivel.c:532` | Reutilizar redução e cache existentes, agrupar preparos independentes por alvo, invalidar só regiões cujo fundo mudou. Evitar cópias e reaberturas de passes em GPUs por blocos [5–6]. | Não antecipar captura antes do fundo nem descartar cor que será amostrada. Comparar bytes copiados, recapturas, binds e p99 com folha, menu e pausa sobre vídeo. |
| **B3 · Shaders** `src/gfx.c:459,1807,1826` | Comparar Bayer `mediump` e ruído `highp` nas rampas grandes; reduzir aritmética onde há ganho [7]. | Conferir banding na C9, sobretudo nos tons escuros. Medir L1/H2; manter precisão nas coordenadas que exigem. |
| **C3a · Atlas liberado** `src/text.c:169,233,1760-1774,2074-2108` | Manter cache de frases repetidas. Para texto variável, atlas paginado por fonte, tamanho, estilo e glifo, subidas só das regiões novas. Agrupar quads consecutivos da mesma página e estado num VBO reutilizável GLES2, sem exigir mapeamento persistente. Menos rasterizações, binds e alocações. | Preservar shaping, kerning, fallback, emoji e ordem; comparar acentos, scripts complexos e legendas. Medir `txt`, misses, bytes, draws, alocações por quadro, memória e p99 na rolagem fria/quente. |
| **C3b · Upload liberado** `src/tex_cache.c:2772-2847,4928-4940` | Manter mipmaps no decode. Reutilizar armazenamento compatível por dimensão/formato/nível, testar `glTexSubImage2D` e fila limitada por bytes e tempo. Reduzir alocação e picos de envio. | Não sobrescrever textura em uso nem atrasar arte visível. Comparar `bomb`, MB/quadro, fila, tempo até pôster nítido, memória e quadros >50 ms em H1–H3. |

C1 e C2: na mesma instrumentação, testar reaproveitamento de camada estática e recorte sujo (`src/main.c:2578-2675`, [8]) e cache de uniforms por programa (`src/gfx.c:3090-3218`). Medir custo parado, latência da próxima tecla, `des` e chamadas. Invalidar por motion, vídeo, relógio, arte ou mudança de programa. Não depender de extensões EGL sem suporte nem contar espera ociosa como fps. Sem `glFinish`, `glFlush` forçado ou leitura síncrona de pixels no percurso cronometrado. Medir alocações com contadores agregados, sem log por draw.

## 3. Uma janela compartilhada de 24 h · metas de trabalho, não durações medidas

| Janela | IBM e VMs em paralelo | Dispositivos e Windows |
|---|---|---|
| H0–2 | Registrar SHA e rodar auditoria, build ARM inicial e instrumentação. Dividir A1/A4, A2/A3/A5, B1–B3, C3a e C3b por função, com um integrador de `gfx.c`. | C9: primeiro bloco para referência L/H assim que o pacote chegar. Windows e VPS: distribuir emuladores Tizen 5.5 a 10; levantar caminhos e extensões. |
| H2–8 | Worktrees isoladas, compilação e provas por trecho; juntar com os consertos de material no mesmo candidato. Não instalar na C9 a cada diff. | C9 reservada para as âncoras do Plano 2. Windows/VPS: logs de compilação GLSL, textura, recorte, fallback e capturas. |
| H8–18 | IBM: comparar PNG, corrigir por causa, compilar o conjunto. VMs disponíveis dividem testes de texto, upload e diffs. | C9 em fila única: alternar implementações, primeiro A, depois B e C3; TCL com APK release para imagem e interação. |
| H18–24 | Consolidar candidato e resultados reais, custo dos itens ainda abertos e PRs para `integracao/2.1`. | C9: repetir trechos críticos do conjunto. Windows/VPS: regressão Tizen. Mac só orquestra. |

Não há duração verificada por rodada. Em H2, publicar tempo observado de build, instalação e trecho; recalcular fila pela soma das rodadas na C9, não pela quantidade de VMs. Se faltar prova, marcar pendente e continuar o trabalho; não alterar meta nem excluir item. Só a C9 fornece fps real neste plano. Emuladores não representam a GPU Mali ou PowerVR da TV.

## 4. Medição e duas barreiras

- **Agora:** em 1920×1080, mesmo conteúdo e sequência, registrar SHA do binário, material solicitado/efetivo e degrau. Rodar Vidro completo no 0 e Sólido; não baixar o degrau para passar. Uma rodada fria e duas quentes por candidato, com dados separados. `perf-tv` (`src/main.c:150`) e `/tmp/nuvio-quadros` ajudam a localizar o custo. `[qd]` só imprime acima de 25 ms (`src/main.c:2460-2468`): coletar também **todos** os intervalos de quadro, com relógio de alta resolução e buffer pré-alocado, descarregado fora da cena. Adaptar `tools/perf-compara.py` para calcular percentis por trecho e rodada, sem médias entre telas. Capturas em execução separada.
- **Depois dos lotes:** usar o [inventário de pendências do Plano 2](PLANO-MATERIAIS-UI.md#fase-final) e o mapa completo de estados para medir cada tela e transição no candidato integrado. Não confundir a amostra L/H com cobertura final.

1. **Imagem:** comparar antes/depois da mudança de motor na IBM e com o PNG aprovado quando houver correção visual. Aplicar a calibração por região do Plano 2; incluir foco, motion e textos.
2. **Quadro na C9:** p95 ≤ 16,7 ms, p99 ≤ 33,3 ms, **zero** quadros >50 ms em cada trecho. Agora nos trechos do motor; no fim, em todas as telas. Sem amostras não há aprovação.

Todo o resto é relatório. Sem aprovação intermediária. Não bloquear PR de fluxo com trabalho do motor.

## Fontes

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

1. Motor agora: A1–A5, B1–B3 e C3 (atlas e upload liberados), em paralelo aos lotes prioritários.
2. Meta de uma rodada em 24 h; duração real recalculada na primeira medição, sem promessa de conclusão da integração.
3. Começar pelo preenchimento do Login e da Home; proteger a ordem de motion atual.
4. IBM compila; Windows e VPS verificam Tizen 5.5–10; apenas a C9 mede fps.
5. Duas barreiras: imagem e tempos absolutos. Medição tela a tela só após os lotes.
