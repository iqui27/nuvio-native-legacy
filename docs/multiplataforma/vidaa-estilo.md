# Nuvio 2.1 no VIDAA OS

O M1 cobre a abertura, a Home, a página de um título, vídeo e dados locais na TV Hisense.
O aplicativo é uma página hospedada com SDL, WebGL e WebAssembly. A homologação depende de uma TV real.
Base da avaliação de 29 de dezembro de 2026 em `ca7eccf17231df05c92082fd8dac68bed07582b6`.

## Percurso do código

| Camada | Responsabilidade |
| --- | --- |
| `tools/vidaa-build.sh mt` e `st` | Chamam o compilador compartilhado `tools/tizen.sh --vidaa`. O alvo usa `__EMSCRIPTEN__` e `NV_VIDAA`. A variante `--um-fio` também define `NV_UM_FIO`. As árvores de arte são independentes. |
| `tools/build-ass-wasm.sh` e `tools/build-webp-wasm.sh` | Preparam as bibliotecas WASM de legendas e WebP animado. `tools/tizen-art.sh` seleciona arte distribuível e exclui credenciais, catálogos particulares e caches. |
| `tools/vidaa-wasm.py` e `tools/vidaa-site.sh` | Conferem a impressão digital da configuração nos dois modos e o SHA-256 do módulo de cada modo. O site em `build/vidaa-site/tv/<versão>/{mt,st}/` recebe logo, HTML, JS, WASM, arte, fontes, decodificador e hls.js. |
| `servidor/tv/src/index.js` | Resolve `/tv/` pelo `versao.txt` e redireciona para `mt/`. Só MT recebe COOP `same-origin` e COEP `credentialless`. A página pode mudar, mas os recursos versionados são imutáveis no cache. A próxima distribuição precisa de uma versão inédita. |
| `tools/vidaa-shell.html` | Seleciona o modo, mostra a marca, controla o progresso e traduz as teclas. Carrega `fontes.js` antes de `index.js`. Retira a abertura ao receber `primeiro quadro na tela` de `src/main.c`. O diagnóstico aparece em erro fatal ou após 25 s sem quadro. |
| `src/fio1.c`, `src/rede.c` e `src/webp.c` | MT usa pthreads e memória compartilhada. ST usa fibras cooperativas, inclusive na espera com prazo do decodificador. O navegador faz `fetch` e TLS. O proxy HTTP de VIDAA conserva as restrições sobre pedidos com credenciais. Os três pontos de integração exclusivos da rede nativa ficam inativos neste alvo. |
| `src/home.c`, `src/detail.c`, `src/app.c` e `src/gpunivel.c` | A navegação, os cartões e os detalhes usam o código de TV. A escolha inicial de efeitos considera as capacidades do aparelho. |
| `src/registro.c` e `src/telemetria.c` | Na falta de um identificador mais específico, o registro mostra Hisense e VIDAA. O cartão de consentimento usa os textos traduzidos do Nuvio e mantém as duas escolhas. |
| `src/player.c` e `src/video_html5.c` | O player controla o elemento HTML5 sob o canvas transparente. Em HLS, testa suporte nativo e recorre a `hls.min.js` local com MediaSource. |
| `src/dados.c` | Monta `/nuvio` em IDBFS, lê o IndexedDB na entrada e sincroniza gravações e a saída. Para comparar MT, ST e reabertura, preservar protocolo, host e porta. |
| `tools/vidaa-publicar.sh` e `tools/vidaa-instalar/` | O primeiro verifica o site e aciona a publicação. O segundo reúne ferramentas experimentais de instalação em aparelho. Ambos ficam fora da validação local. |

### Empacotamento

A arte ocupa 70.646.543 bytes. O empacotador do Emscripten a distribui em três arquivos `.data` e mantém as fontes à parte. O módulo compilado também excede os 25 MiB por arquivo de Workers Assets.

O script compartilhado mede o módulo inteiro depois de emitir o selo de compilação. `vidaa-build.sh` só trata a saída 1 quando a última mensagem identifica exatamente o limite de `index.wasm`, o arquivo ultrapassa 25 MiB e existe um selo. Em seguida confere o hash e os recursos. Qualquer outra falha interrompe o build. Mudanças na mensagem de `tools/tizen.sh` exigem rever essa condição. Uma futura opção no script compartilhado poderia deixar a verificação do tamanho para o site.

O módulo local permanece inteiro para verificar a procedência. A montagem do site valida o modo do HTML, divide o módulo em partes de até 24 MiB e insere a ordem no HTML. `Module.instantiateWasm` lê os bytes em sequência por streaming ou usa um buffer quando o motor não permite streaming. No MT, o módulo compilado segue para os workers. Para testar ou distribuir, servir somente a saída de `vidaa-site.sh`.

## Estilo e controle

As referências são o sistema de design `q9Z0u`, a Home `B9tD42` no Pencil, `ESTILO-NUVIO-2.1.md`, `PADRAO-NUVIO-2.1.md`, `DESIGN.md`, as decisões de TV e os contratos de Home, título e fontes. O WASM usa `src/nv_tokens.h`. As propriedades CSS `--nv-*` reproduzem o subconjunto da abertura e do diagnóstico.

| Decisão para a sala | Critério visual ou de interação |
| --- | --- |
| Quadro e tipo | Compor em 1920 × 1080, manter a razão 16∶9 e reservar `NV_SP_TV_SAFE` de 48 px nas bordas para controles e texto. Inter com piso `NV_TXT_MIN_SIZE` de 14 px. |
| Abertura | Usar a marca horizontal sobre `NV_C_BG`, barra de progresso e diagnóstico legível. Manter a arte visível até o primeiro quadro. |
| Superfícies | O painel `NV_C_GLASS_MODAL` preserva a arte de fundo. Em automático, GPU classificada como fraca, falta de precisão alta no fragmento, textura máxima até 2048 ou memória informada até 1 GB acionam o modo leve. Vetar vidro e fosco nesse modo libera as superfícies `NV_C_GLASS_SOLID`, `NV_C_SOLID_CHIP` e `NV_C_SOLID_ROW_FOCUS` do renderer. Uma escolha manual de efeitos continua válida. |
| Acento e foco | `ajustes_acento` alimenta `uAcento`. `NV_C_ACCENT` é o padrão. Os tokens de referência são `NV_FOCUS_RING_W` de 3 px e `NV_FOCUS_SCALE` de 1,06×. Conferir contraste mínimo de 3∶1 no indicador e 4,5∶1 no texto de ação. A aplicação por componente depende do contrato de TV. |
| Movimento | A abertura respeita `prefers-reduced-motion`. No aplicativo, conferir a preferência de movimento reduzido do núcleo de TV. O foco deve continuar discernível sem ampliar o cartão, com transição de opacidade de até 120 ms. |
| Controle | As setas e OK chegam diretamente ao SDL. OK breve abre Detalhes em um pôster, OK de 520 ms abre o menu contextual, e OK em Continuar assistindo pode retomar diretamente. Voltar `8` ou `461` vira Escape. Pausa `19` e Play `415` respeitam o estado do vídeo. `179` e `10252` alternam o estado. Uma pressão longa de Voltar ou pausa deve produzir uma só ação. |

### Dependências compartilhadas

- A Home em `src/home.c` usa a escala de 1,06× no modo M6. Em outras fileiras de TV a escala pode chegar a 1,07× e há cartões sem aro colorido. A decisão P0-2 em `DECISOES-ABERTAS.md` ainda contrapõe o anel de 3 px e o foco Claro/Discreto. O M1 preserva o comportamento do núcleo.
- Até a decisão P1-2 sobre luminosidade das superfícies sólidas, o shell acompanha `NV_C_GLASS_SOLID` do código. Não há uma paleta exclusiva para Hisense.
- `src/perfiltv.c` ainda atribui o orçamento `PTV_TIZEN` a Emscripten. O perfil de efeitos VIDAA usa capacidade gráfica e memória informada. A calibração de cache e de concorrência precisa de medições em Hisense real.
- `src/ajustes.c` contém uma explicação do envio automático que ainda cita Samsung. A tela de consentimento VIDAA foi ajustada sem mudar as preferências compartilhadas nem os arquivos de tradução.

## Reprodução local

Com o `emsdk` ativado, configurar `NUVIO_PROPERTIES` e, caso as bibliotecas já estejam disponíveis, `NUVIO_ASS_ROOT` e `NUVIO_WEBP_ROOT`. Usar diretórios temporários distintos para builds simultâneos. A montagem do site requer `sips`, ImageMagick ou FFmpeg para os ícones.

```sh
bash tools/vidaa-build.sh mt
bash tools/vidaa-build.sh st
bash tools/vidaa-site.sh
node --test tools/vidaa-teste.cjs
node tests/vidaa-review.cjs
node tests/vidaa-video-contract.cjs
node tests/issue607.cjs
node servidor/tv/teste-vidaa.mjs
EMCC_CFLAGS='-DNV_VIDAA=1 -Wl,--wrap=SDL_CondWaitTimeout' bash tests/fio1.sh
TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1
```

Servir `build/vidaa-site` em loopback, reproduzindo o redirecionamento e os cabeçalhos do Worker. Repetir sem os dois cabeçalhos, começando pela mesma URL. Usar uma conta sintética com confirmação local da lista de perfis e bloqueios. Conferir a navegação em um pôster fora de Continuar assistindo. Testar mídia HTTPS controlada com mais de cinco minutos disponíveis após o avanço. Guardar as capturas e os logs fora do repositório.

## Matriz de validação local

Em 29 de dezembro de 2026, a IBM ARM64 executou Emscripten 6.0.9, Chromium em modo headless com SwiftShader e Playwright em 1920 × 1080. A sessão, o perfil Sala e dois catálogos eram sintéticos. As respostas externas foram simuladas. A mídia de teste tinha 390 s, 640 × 360, H.264 e AAC silencioso, servida em HTTPS local com certificado de teste. Os arquivos desta seção ficam fora do Git em `/home/ubuntu/nuvio-multiplatform/evidencias/vidaa/`.

Para reproduzir a navegação, preparar Continuar assistindo com 121 s salvos, Amigos assistindo e uma fileira com nove filmes. Na Home, descer até Em destaque e ir à direita. A posição das fileiras pode mudar durante a sincronização. Abrir o segundo item com OK, voltar com `461`, abrir de novo e voltar com `8`. Selecionar o primeiro título da fileira, abrir o menu com OK por 1,1 s, fechar e entrar em Detalhes. Iniciar a fonte controlada pelo botão de reprodução. Confirmar a retomada, testar `19` duas vezes, `415` duas vezes, `179`, `10252`, avançar com `417` e sair. Ler o progresso em `/nuvio` e reabrir na mesma origem.

| Prova | Critério e resultado | Evidência |
| --- | --- | --- |
| Gate portátil | 34 passaram, sem avisos, falhas ou testes pulados. A referência local `origin/integracao/2.1` era `2741c9e3f`, quatro commits após a base da frente, sem mudanças nos arquivos do M1. | `portable-final.log` |
| Regressões VIDAA | Passaram 7 de 7 com `emsdk` ativo. Cobrem tokens, queda para ST, espera de fibra, teclas, dois caminhos de instanciação e integridade do pacote. O teste de fibra exige `emcc`. | `controle-wasm-m1.log` |
| Compilação e site | MT e ST concluíram com código 0. Os módulos de 52.733.863 e 51.968.904 bytes foram divididos em três partes cada. A concatenação reproduziu cada original. As duas montagens da saída final coincidiram nos 29 arquivos, com máximo de 24 MiB. | `compilacao-mt.log`, `compilacao-st.log`, `site-final.log`, `integridade-final.log`, `sha-site-final.txt` |
| Saída final | Nova execução de `/tv/` até o player pelo catálogo. O MP4 em MT e o HLS em ST retomaram em 121 s, aceitaram Pausa e Play e liberaram o vídeo ao sair, sem exceções de página. | `site-final-mt.log`, `site-final-st.log` |
| Boot MT | Com COOP/COEP e memória compartilhada, permaneceu em `mt/`. O relógio interno marcou o primeiro quadro em 2.285 ms. O contador voltou a zero e o log registrou nível 0 e `vidro=1`. | `m1-mt-final.log`, `m1-mt-final-abertura.png` |
| Boot ST | Sem os cabeçalhos de isolamento, houve uma única passagem de `mt/` para `st/`. Só o HTML e a marca foram pedidos em MT. Primeiro quadro em 2.867 ms no relógio interno do app, contador zerado. Com 1 GB simulado, o log indicou nível 1 e `vidro=0`. Movimento reduzido zerou a transição da barra. | `m1-st-hls.log`, `m1-st-hls-abertura.png` |
| Controle MT | O segundo cartão de Em destaque abriu Detalhes. Ao voltar com `8` e `461`, o foco permaneceu no segundo cartão. As três capturas da Home foram idênticas byte a byte. | `foco-mt-final.log`, `m1-mt-final-2-ArrowRight.png`, `m1-mt-final-3-Enter.png`, `m1-mt-final-4-8.png`, `m1-mt-final-6-461.png` |
| Controle ST | Setas e OK curto abriram o título. Os retornos com `461` e `8` produziram capturas idênticas à Home focada no segundo cartão. OK longo abriu o menu contextual. | `foco-st.log`, `m1-st-hls-7-Enter.png`, `m1-st-hls-14-longo.png` |
| MP4 pelo catálogo MT | O vídeo retomou em 121 s, passou por pausa, Play, alternância e avanço. Voltar `8` liberou o vídeo. Após reabrir a página, Continuar assistindo retomou o MP4 exatamente nos 149 s gravados. | `m1-mt-final.log`, `m1-mt-final-11-retomar.png`, `m1-mt-final-nova-sessao.png`, `m1-mt-final-28-seguir.png` |
| HLS pelo catálogo ST | A retomada partiu de 121 s. Pausa e Play repetidos foram idempotentes. As duas teclas de alternância funcionaram. O avanço e a saída com `461` liberaram o vídeo. A reabertura preservou 149 s, o perfil, a posição do relógio e a recusa no cartão de envio. | `m1-st-hls-0-aguardar.png`, `m1-st-hls-19-retomar.png`, `m1-st-hls-28-461.png`, `m1-st-hls.log` |
| Registro | A tela de diagnóstico identificou a plataforma como VIDAA. O HTTP 503 exibido foi a resposta de teste para serviços externos fora do catálogo simulado. | `m1-st-registro-0-aguardar.png` |
| Espera em ST | O decodificador em `src/tex_cache.c` usa uma espera de 20 ms. Antes da correção, a fibra impedia o primeiro quadro. O teste confirma expiração com 0 e 20 ms e sinal de outra fibra com o mutex liberado. | `fio1.log`, `espera-st.log`, `controle-wasm-m1.log` |
| Rede e vídeo | Passaram os 3 testes de sondagem e fallback, os 30 contratos do backend HTML5, as 6 verificações de `issue607` e o teste do Worker local. | `vidaa-review.cjs.log`, `vidaa-video-contract.cjs.log`, `issue607.cjs.log`, `teste-vidaa.mjs.log` |
| Mídia em duração estendida | A ponte `nv_av` de `src/video_html5.c` abriu MP4, HLS nativo do navegador e HLS com MediaSource forçado. Cada caso pausou, buscou 40 s, avançou até pelo menos 342 s sem erro e removeu o elemento de vídeo ao encerrar. A medição de cinco minutos é da ponte isolada. | `midia-final.log`, `ponte-mp4.png`, `ponte-m3u8.png`, `ponte-mse.png` |
| Progresso incorreto | Com um catálogo de 107 min e um vídeo de 390 s, o player recusou sobrescrever o progresso por suspeita de trailer. O teste de gravação usou a ficha correta de 7 min. | `mt-toque.log`, `st-hls.log` |
| Recarga da fonte | `bash tests/vidaa_recarregar.sh` falhou ao procurar `Indispon` no texto antigo. A base já usa “Não deu para recarregar a fonte”. Uma prova compilada confirmou que `video_recarregar()` devolve zero e a verificação dos chamadores confirmou a recusa com aviso. Atualizar a verificação textual é uma pendência compartilhada. | `recarregar.log`, `recarga-contrato.log` |

O navegador recebeu os mesmos módulos WASM da compilação final. A primeira montagem de teste usou `build/vidaa-m1/`. Ao compilar em `build/vidaa/`, apenas os nomes locais de pacote e dependência nos dois `index.js` mudaram. Os tempos de quadro são amostras do relógio do aplicativo em renderização por software. A medição desde o clique no ícone da TV continua pendente.

## Checklist de campo

- [ ] Anotar modelo Hisense, ano, versão do VIDAA, firmware, motor web, resolução, tipo de controle e modo escolhido. Medir abertura fria e quente até o primeiro quadro.
- [ ] Repetir a abertura sem isolamento. Confirmar um único salto para `st/`, sem scripts de MT, contador de falhas zerado e nenhuma tela preta.
- [ ] Usar os quatro direcionais, OK curto, OK longo, Voltar, Play e Pause físicos. Registrar os códigos recebidos. Conferir o mesmo cartão e a mesma fileira ao voltar de Detalhes.
- [ ] Conferir overscan, leitura à distância, acento personalizado, movimento reduzido, transparência e modo leve. Medir fluidez e pressão de memória com o catálogo da TV.
- [ ] Tocar MP4 H.264/AAC e HLS por HTTPS por cinco minutos cada. Conferir áudio, sincronia, pausa, avanço, retomada, legendas, retorno à Home e liberação do vídeo.
- [ ] Alterar uma preferência, avançar em um título, sair pelo controle e reabrir. Repetir após desligar a TV. Confirmar perfil, ajuste e ponto de retomada no mesmo domínio.
