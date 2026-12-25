# Fluxo 07 — auditoria UX, motion e paridade

## Lotes 3, 5 e 6

A [revisão de Social, movimento e celebrações](FLUXO07-PARIDADE.md) documenta os 209 pares adicionais por plataforma, as decisões de privacidade e os roteiros do Adendo A. O histórico abaixo registra as etapas anteriores.

## Escopo

Fonte de design auditada

- Pencil: `/Volumes/Cache - 2/Nuvio/fluxo07.pen`
- Página: `Página 1`
- Frame raiz: `v4Gny`, `Fluxo 07 · Perfil [spec]`
- Export de evidência: `/Volumes/Cache - 2/Nuvio/tmp-flow07/keyframes/`

O fluxo cobre Hub do Perfil, Diário, Jornadas & Conquistas, Travas, Gestão de Perfis e Celulares. O acabamento usa fundo escuro violeta, vidro com fallback sólido, foco por região, texto editorial e ações com alvo de controle grande.

## Auditoria UX

| Área | Contrato observado no Pencil | Paridade no código |
| --- | --- | --- |
| Hub H-01 | Quatro portas persistentes para Diário, Jornadas & Conquistas, Travas e Celulares. Indicadores mensais ficam acima das portas. | `src/perfil.c`, `src/perfil.h`, `src/perfildados.h`, `src/app.c` |
| Diário D-01 | Ritmo do mês, dias ativos, datas aproximadas, mural editorial e estados vazio. O layout não inventa dia exato quando a fonte só fornece mês. | `src/diarioui.c`, `src/diario.c`, `src/diarioperfil.c`, `src/diarionuvem.c` |
| Jornadas J-01 | Uma métrica principal, progresso de jornada, sugestões e estados de conclusão. O foco entra na ação útil da página. | `src/conquistas.c`, `src/conquistasdados.c`, `src/celebracao.inc`, `src/cristal.inc` |
| Travas S-01/S-05 | Lista 2×2, pergunta nasce da Ilha, véu de vidro ou sólido, escolha de licença, assistir mesmo assim e sair. Back devolve foco ao dono anterior. | `src/travaui.c`, `src/travaui.h`, `src/trava.c`, `src/modal21.c` |
| Perfis G-01/G-03 | Seletor com foco inicial previsível, PIN errado sem avanço, modo sem rede e Back com retorno contextual. | `src/perfilsel.c`, `src/perfisedit.c`, `src/perfis.c`, `src/perfis.h` |
| Celulares | Página própria para conectar, estado online, QR e folha de ação. Scroll usa uma mola única. | `src/companionui.c`, `src/companionui.h`, `src/companion.c` |

## Motion documentado

| Contrato | Regra | Implementação |
| --- | --- | --- |
| T-01 porta → página | 500 ms, curva `cubic-bezier(.2,.8,.2,1)`, crossfade de 160 ms. Movimento reduzido usa fade de 120 ms. | `src/f07_motion.h`, `src/perfil.c`, `src/diarioui.c`, `src/app.c` |
| T-04 r3 abrir | Porta S-05 nasce da Ilha. Material e conteúdo têm fases separadas. Marco de foco ocorre em 160 ms no estado normal. | `src/travaui.c`, `src/modal21.c` |
| T-04 r3 fechar | Back captura o valor visual atual, fecha sem salto e devolve foco à ação de origem. Input fica bloqueado durante o fecho. | `src/travaui.c`, `src/app.c` |
| Scroll | Mola de segunda ordem estável em 60, 120 e 1000 fps. Reversão parte do valor visual atual. | `src/travaui.c`, `src/companionui.c`, `src/f07_motion.h` |
| Grupo e Sala | Uma curva controla entrada e saída. Não há mola concorrente na mesma variável visual. | `src/grupoui.c`, `src/grupoui.h`, `src/salaui.c`, `src/salaui.h` |
| Reduzido | Duração curta, sem mola e sem deslocamento prolongado. Estados chegam ao destino sem perder foco. | `src/anim.h`, `src/animdt.h`, módulos F07 |

## Usabilidade e acessibilidade

- Foco visível usa tinta de acento e fica associado a uma região sem contorno pesado.
- Back sempre tem destino explícito. Modal devolve foco à ação que abriu a folha.
- Ação primária mantém alvo mínimo de 56 px no spec.
- Fecho bloqueia input para impedir confirmação atrasada.
- PIN inválido não muda de tela e não vaza estado de rede.
- Estado offline informa limite real. Não promete sincronização que não ocorreu.
- Vidro tem fallback sólido para dispositivo sem efeito ou ajuste de transparência desligado.
- Movimento reduzido troca mola e deslocamento por fade curto.

## Evidência executada

Todos os comandos abaixo rodaram no clone externo `/Volumes/Cache - 2/Nuvio/tmp-flow07/worktree`, depois repetidos no workspace principal quando o teste usou o mesmo conjunto de fontes.

- `bash tests/fluxo07_lote1.sh` — OK.
- `bash tests/f07_polido_anim.sh` — OK.
- `bash tests/f07_social_anim.sh` — S0 e S1 OK.
- `bash tests/f07_contrato_integracao.sh` — 8/8 testes PASS em S0 e S1.
- `git diff --check` — OK no workspace após sincronização.

Os testes host usam stub SDL no SSD em `/Volumes/Cache/tmp-flow07/sdlstub` e `TMPDIR=/Volumes/Cache/tmp-flow07/tmptest`. Eles cobrem contratos, movimento, foco, sanitizers e transições. O stub não substitui SDK de produção.

## Paridade aplicada

Foi usado `origin/feat/fluxo07-polido` como fonte do código F07. Arquivos centrais limpos foram sincronizados para o workspace principal, incluindo Perfil, Diário, Conquistas, Travas, Celulares, grupo/sala, tokens, movimento, Ilha e suporte de modal.

Arquivos já alterados pelo usuário foram preservados. Isso inclui `src/player.c` e os headers `src/idioma_*.h`. `src/idioma_ca.h` foi adicionado porque é novo no snapshot polido.

Backup do estado prévio

- `/Volumes/Cache - 2/Nuvio/tmp-flow07/preexisting-worktree.patch`
- `/Volumes/Cache - 2/Nuvio/tmp-flow07/preexisting-status.txt`

## Revalidação Linux, GLES2 e TV em 21/12/2026

A auditoria do PR #1297 usou o teste de host descrito acima. A rodada seguinte usou Ubuntu 24.04 arm64, SDL2, Mesa llvmpipe com OpenGL ES 2.0 e Xvfb. As capturas usam perfis sintéticos, idioma inglês e a arte F01. O inventário do Pencil inclui o Fluxo 07 e o Adendo A. As 35 versões desativadas ficam separadas das 508 referências vigentes.

### Contratos verificados

- **Diário** — D-10, D-11 e D-13 a D-15 usam uma folha de 760 × 466 em 1080p, com margem de 48 px. Em D-13 (`tcEm1`), o foco permanece em `sync:agora` durante o envio. OK e um toque pendente não repetem o envio nem desligam o Cofre. A seta para cima ainda seleciona o interruptor.
- **Ilha** — em D-12 (`E2GrNp`), a TV exibe o aviso antes de abrir a pergunta. Ao abrir o modal, o Diário apaga o contorno do cartão com a mesma curva de saída das folhas e suspende os alvos de toque da página. Com movimento reduzido, apaga o contorno no primeiro quadro. Ao fechar, o controle de origem recupera o foco no mesmo quadro. O teste de captura abre o aviso visível, deixa a mola assentar por 800 ms e verifica o foco em Guardar. O teste percorre sete origens com movimento normal e reduzido. Cobre o cartão, Nota, Ações, Detalhes, o filtro Séries e os botões Ver tudo e Mês anterior. Confere o destaque, a cor do texto de foco, a suspensão do toque e a volta à seleção original.
- **Perfil** — o cache preserva cartazes de até `NV_ARTE_URL_MAX - 1` bytes. A escolha de perfil espera a confirmação da lista e respeita o PIN.
- **Toque** — a captura do PIN espera dois desenhos completos, com o relógio da cena parado. O teste confere as texturas e o contraste dos ícones de Voltar e Apagar no quadro capturado. Usa o alvo de toque desse mesmo quadro. O editor confere Voltar de novo para detectar quando a seta está no cache e não aparece na tela.
- **Jornadas** — os lotes 1 e 2 usam a versão 2 da escala de texto com UI e texto a 100%. Em J-12 e J-17, o aviso termina a saída antes de armar o mesmo emblema em outro material.
- **Travas** — S-05 usa a captura fixa de desfoque. A exceção para vidro ao vivo fica limitada à espera P-23 do player.
- **Sessão** — a folha de uma visita anterior ao perfil perde as opções de enviar a nota ao Trakt ou ao Simkl. A nova folha recupera as duas opções sem enviar a nota.
- **Artes do Hub** — o aquecimento publica as 46 texturas locais antes dos 72 quadros de animação. Assim, a fila de decodificação não descarta pedidos antigos de H-06, H-07 e H-08. Se alguma arte faltar após 600 tentativas, o teste falha.
- **Seletor** — carregar as 36 capas do mural não garante que o PIN e a paleta já tenham ícones. Em G-03, G-06 e G-11, o teste podia salvar o quadro sem o aviso de erro, a tecla de apagar ou a marca da cor salva. De G-01 a G-13, aguarda dois desenhos completos sem texto adiado ou textura pendente. O relógio só avança 44 quadros de 32 ms por cena. A animação de G-07 usa esse relógio para acender um ponto a cada 320 ms.
- **Espera de texturas** — em G-01, as 36 capas carregam antes da animação. De G-01 a G-16, a leitura de ícones utiliza o relógio real e não consome quadros da cena. Se a fila não esvaziar em 15 s, o teste falha e identifica a cena e a quantidade de texturas pendentes. O seletor ainda exige dois desenhos completos e as folhas de G-14 a G-16 exigem quatro.
- **Captura** — Hub e Diário aguardam dois desenhos consecutivos sem texto adiado nem textura pendente. A espera não avança o relógio da cena. H-19 permanece em 100 ms. No Linux, o contador de 15 s de D-12 usa os mesmos 800 ms da expansão. Só a captura do modal controla o relógio SDL no fio da interface. O teste falha se a tela não ficar pronta em 120 tentativas.
- **TV** — o teste usa o controle de captura para distinguir vidro comum e fosco. O estado desligado vem dos ajustes recarregados. O relógio do menu fica em 20h14 UTC. A verificação do material começa no primeiro quadro de cada troca. A gravação do PNG aguarda dois desenhos completos, inclusive para os ícones da barra lateral.

| Verificação no Linux | Resultado |
| --- | --- |
| Build da interface e shaders GLES2 | Build concluído e 10/10 testes de shader |
| Integração do Fluxo 07 | 8/8 no modo normal e 8/8 com ASan e UBSan |
| Hub e Diário | 35 estados × 2 materiais, 70 PNGs novos com SHA-256 |
| Jornadas e Conquistas | 18 estados × 2 materiais, 36 PNGs |
| Gestão de perfis | 18 estados × 2 materiais, 36 PNGs e duas capturas de toque |
| Materiais de TV | 120 verificações em 20 cenários, 60 PNGs |
| Guia de TV | Cópia de fontes com GCC e `-Werror`, falhas de alocação e seleção de países |

A segunda execução reproduziu os mesmos hashes SHA-256 nas 70 capturas do Hub e do Diário, nas duas de toque e nas 60 capturas de TV de cada plataforma. A comparação usa imagens da mesma plataforma e resolução.

### Reprodução

Use um diretório de saída vazio no SSD. Defina `OUT` com o caminho absoluto desse diretório e `ARTE` com a pasta que contém `f01/`. O build usa o arquivo local de propriedades da plataforma. O ambiente precisa de SDL2, SDL2_image, SDL2_ttf, GLES2, EGL, zlib, pkg-config, GCC, Clang com sanitizadores, Xvfb e xauth.

```bash
set -euo pipefail
mkdir -p "${OUT:?}/tmp"
export TMPDIR="$OUT/tmp" LIBGL_ALWAYS_SOFTWARE=1 MESA_GLES_VERSION_OVERRIDE=2.0
export FAROL_SHOT_JOBS=2 LP_NUM_THREADS=2 PYTHONDONTWRITEBYTECODE=1
bash tools/linux.sh --build
python3 -I tools/run-gates.py --repo . --layer portable --strict-hex \
  --base origin/integracao/2.1 --json-out "$OUT/linux.json" --lote-tests \
  tests/fluxo07_lote1.sh tests/diarioui.sh tests/f07_polido_anim.sh \
  tests/f07_social_anim.sh tests/f07_contrato_integracao.sh tests/perf_tv.sh
for teste in fluxo07_lote1 diarioui hist_semlogin f07_polido_anim perf_tv login418; do
  SANITIZE=1 bash "tests/$teste.sh"
done
cc -Isrc -O1 tests/ui720_gles.c -lGLESv2 -lEGL -o "$TMPDIR/ui720_gles"
xvfb-run -a "$TMPDIR/ui720_gles"
bash tests/fluxo07_lote1_shot.sh "$OUT/lote1"
NV_F07_ARTE="${ARTE:?}" bash tests/fluxo07_lote2_shot.sh "$OUT/lote2"
for teste in fluxo07_lote4_shot fluxo07_lote4_folhas_shot fluxo07_lote4_hub_shot; do
  NV_F07_ARTE="$ARTE/f01" bash "tests/$teste.sh" "$OUT/$teste"
done
bash tests/fluxo07_r2_toque.sh "$OUT/toque"
bash tests/fluxo07_r2_toque.sh "$OUT/toque-repeticao"
for png in pin-toque.png editor-novo-toque.png; do
  cmp "$OUT/toque/$png" "$OUT/toque-repeticao/$png"
done
bash tests/tvglass.sh "$OUT/tvglass"
```

No macOS, use `--layer all` no mesmo comando de verificação, repita o laço com sanitizadores e execute `bash tests/tvglass.sh "$OUT/tvglass-mac"` com SDL2 e OpenGL disponíveis. Se o disco interno estiver cheio, coloque o Bash 5 no início do `PATH` da execução. Mesmo com `TMPDIR` no SSD, o Bash 3.2 do sistema tenta abrir arquivos no volume interno para processar blocos de texto embutidos.

Confira no JSON as linhas finais de plataforma, login e desempenho. Elas devem incluir `plataforma ifdefs: tudo ok`, `login418: native, NV_TPK e NV_TPK40 ok` e `perf-tv Barreira 2 budget: PASS`. O Bash 3.2 podia devolver sucesso antes de concluir esses testes ao expandir uma lista vazia de opções. O teste do coletor usa ADB simulado e confere a restauração da propriedade de desempenho.

A validação cobre regressões funcionais, GLES2 por software no Linux e OpenGL nativo no Mac. A comparação visual independente e a medição de FPS na LG C9 e na TCL continuam pendentes. A fila de 21/12 terminou antes da instalação nos dois aparelhos. A LG estava offline e a TCL estava em espera. Os PNGs, logs e arquivos locais de configuração ficam fora do Git.
