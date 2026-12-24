# Fluxo 05 · Ajustes de UX, motion e paridade

**Pranchas de referência:** `fluxo05.pen`, frame `JVCsq` e frame relacionado `qvkex`
**Escopo:** Guia TV, Live Player, Multiview, DVR/timeshift, Esportes, Match Center e VOD

## Contratos de experiência

- O foco inicial do Hub de Esportes cai em `Assistir ao vivo` quando há agenda disponível.
- A agenda preserva a partida selecionada ao sincronizar novos dados. Uma partida que saiu da lista retorna ao primeiro item válido.
- O hero mantém a partida anterior visível durante a troca e cruza para a nova partida usando 160 ms.
- Reduced motion remove a mola da agenda e mantém a mesma ordem de estados com fade de 120 ms.
- Uma troca interrompida parte da pose exibida. O estado anterior só é descartado ao concluir o fade.
- Placar e detalhes respeitam `Ocultar placares`. Estados ao vivo, encerrado e futuro continuam distinguíveis por texto e status.
- A coluna Agenda e os CTAs do hero permanecem navegáveis pelo D-pad. O botão de reprodução é o foco padrão.
- Match Center preserva T0, T0b, T0b-R e T0b-Exit durante abertura, reversão e saída. A reversão congela a geometria corrente.
- Controles visuais mantêm área mínima de 56 px e a faixa de dicas permanece fora do conteúdo principal.

## Guia e catálogo

- G-16 mantém os filtros na dock. Esquerda a partir de «agora», em qualquer linha, sobe para a categoria ativa. Na faixa, Esquerda e Direita aplicam a categoria na hora; segurar anda sem aplicar e o filtro vale ao soltar. Baixo entra nos canais. Voltar na grade para na faixa e o Voltar seguinte sai do Guia. A lateral Biblioteca (G-12) ficou sem entrada.
- G-17 abre por «Todas N ›» e mostra Todos, Favoritos e as categorias da fonte em cinco colunas, com a dock crescendo em 500 ms (120 ms com movimento reduzido). Recentes permanece na faixa. A última linha incompleta aceita a seta para baixo e limita o foco à última opção válida. Voltar restaura o botão que abriu a grade.
- Ao reabrir G-17, o foco procura o nome da categoria ativa na fonte atual. Recentes e categorias removidas abrem em Todos. Clique ou toque direto dispensam movimento anterior do ponteiro. A aplicação de um filtro preserva Grade ou Cartões.
- Filtro sem canais: o foco fica na faixa e a dock explica o próximo passo com a ação «Todos os canais».
- Cartões rolam com a mola `T21_SCROLL`; a linha em foco fica parada e as outras passam por baixo do papel.
- O Guia permanece visível sob a folha de DVR. A folha vazia explica como agendar pelo guia. O aviso de indisponibilidade identifica a gravação como recurso afetado.
- A entrada pela agenda em C-02 conserva o foco em Resumo enquanto os controles ainda estão aparecendo.
- V-12, V-15 e V-18 distinguem perfil infantil, falha de conexão e ausência de catálogo. A mensagem de TV ao vivo só aparece quando há canais confirmados.
- V-14 conserva o título durante a atualização. Em V-16 o retorno da tentativa de recarga aponta para o mesmo filme, independentemente da posição no catálogo.

## Matriz de prova

| Área | Prova automatizada | Prova visual restante |
|---|---|---|
| Motion compartilhado | `tests/f05_mov.sh` | quadros intermediários e interrupção |
| Esportes e Match Center | `tests/f05_1d_esportes_match.sh` | prévia em vídeo real e reversão da abertura pela agenda |
| Guia, Live Player e Multiview | `tests/f05_1a_guia.sh`, `tests/f05_1b_liveplayer.sh`, `tests/f05_1c_mv_dvr.sh` | foco e leitura em TV |
| VOD | `tests/f05_1e_vod.sh` | realce dos pôsteres durante a resposta VM1 e trocas interrompidas |
| Contratos de implementação | `tests/fluxo05_motion_contract.sh` | revisão de densidade e safe areas |

## Evidência e limite de conclusão

Cada comparação de paridade deve registrar `specId`, estado, foco, PNG da prancha, PNG do app e hash dos arquivos. Uma captura final isolada não aprova motion. O [relatório](paridade-capturas-final.md) registra 69 pares estáticos e quatro poses de VM1–3. As referências D-04 e D-08 diferem dos pilotos mais recentes no texto, na altura e no conteúdo. O app segue os pilotos `zMOzB` e `DEMJa`. A captura de QR local não representa um endereço público com prazo de 47 horas. A aprovação ainda exige resolver as divergências, comparar as sequências reduzidas e conferir as reversões com a prancha.

A prova local de C depende de `cc`, SDL2 e `pkg-config`. O runner Python de gates depende do módulo `resource`, disponível em ambientes Unix. Falhas por ausência dessas ferramentas devem ser classificadas como bloqueio de ambiente, separadas de regressões.
