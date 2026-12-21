# Fluxo 07 — auditoria UX, motion e paridade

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

## Limites restantes

As capturas Linux/GLES2 não rodaram neste host. Falta `pkg-config`, SDK SDL2/GLES2, `xvfb` e o pacote de arte `components2.lib-assets-2/f01`. A validação final de pixel precisa rodar no ambiente de captura com esses artefatos. O arquivo Pencil já tinha o UX e o motion completos, por isso não foi redesenhado. A entrega fez auditoria, exportou quadros de evidência e levou os contratos ao código.
