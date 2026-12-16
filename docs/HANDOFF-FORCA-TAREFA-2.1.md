# Handoff da força-tarefa — Nuvio 2.1

Documento de continuidade para o próximo agente. Base de referência: `integracao/2.1`, estado conferido em 16/12/2026. Este documento registra o que foi executado, o que foi mapeado e o que ainda precisa de trabalho; não é autorização de merge, release ou deploy.

## Resumo executivo

- O levantamento consolidou 153 issues originais: **147 permanecem abertas e 6 foram encerradas**.
- As issues **#1124 e #1125 são novas** no recorte atual.
- A PR **#1141 já foi integrada** na base, no merge `29f80765622d8109a08a223337fecc1cd73dd665`.
- As PRs/issues **#1132, #1137, #1140 e #1142 continuam em trabalho ou revisão**.
- A #1137 aguarda revisão humana: 23 testes focados passaram, mas não há prova física.
- A interface e o painel continuam coordenados com Henrique/T3. **C9 fica por último**.
- Não há autorização para release, deploy, instalação em TV ou declaração de correção baseada apenas em bancada.

## O que foi feito

### Integração e estado público

- A base usada para este handoff é `integracao/2.1`.
- A integração da #1141 foi confirmada no merge `29f80765622d8109a08a223337fecc1cd73dd665`.
- O levantamento de issues foi separado de PRs e validado contra o estado público; não assumir encerramento por existência de commit ou por suporte em uma plataforma.
- WGT está descontinuado: para Samsung, considerar apenas pacotes `.tpk` (`NV_TPK`/`NV_TPK40`).

### Evidências e limites registrados

- **#671 — legendas:** texto simples e formatado apareceu no GL de software nas três versões; ainda faltam AVPlay, driver e composição física em Tizen 10.
- **#697 — consulta após catálogo:** a consulta mudou para `mal:5114:18/19` na 2.0.8 e `kitsu:7442:18/19` na 2.1 após remoção/reordenação; o fluxo com mídia real/LG ainda não foi provado.
- **#698 — fim automático/retomada:** o teste de fileira e controle não substitui a reprodução no app completo nem o relato em aparelho.
- **#700 — coleções:** a amostra não repetiu filmes quando uma categoria atrasou; falta confirmar a fonte correta em hardware.
- **#713 — avanço/Range:** o candidato sem Range foi retido; não transferir o arquivo inteiro antes do primeiro quadro. Falta vídeo real e retomada.
- **#714 — episódios/Simkl:** a 2.1 aceitou formatos sintéticos que a 2.0.8 descartava; a proposta de Plan to Watch usa dados injetados e não prova a origem real.
- **#722 — filtro regional de áudio/legendas:** a 2.1 oculta a fonte quando recebe apenas o nome da foto da LG; a bandeira do tablet não prova o que a TV recebeu. A issue segue aberta.
- **#731/#679 — persistência e perfis:** a correção local restaurou preferências de dois perfis e recuperou estado após falha de gravação; permanecem testes de cópia inacessível, desligamento e Samsung física.
- **#740 — velocidade/player:** a bancada Media3 no Android emulado não mostrou preto nem perda de posição, mas mediu pausas de 0,5–1,7 s nas duas versões; não há causa demonstrada nem TCL.
- **#747 — identidade de episódios:** dados sintéticos misturaram temporadas; o addon não fornece vínculo suficiente para distinguir Kitsu/MAL com segurança. Sem patch aprovado.
- **#770 — launcher/Continuar assistindo:** publicação e remoção por perfil passaram com provedor simulado; falta visibilidade no launcher Sony/Chilihub e reprodução no app completo.
- **#789 — corte de títulos:** o teste inicial usou filmes e não atingiu o corte de 1.000 na 2.1; falta provar séries e a origem pela coleção.
- **#810 — arranque por link:** predicados e despacho foram testados separadamente; falta validação da abertura completa e coordenação com Perfis/T3.
- **#831 — PGS:** a imagem sintética apareceu apenas na faixa ativa em Linux; falta TV real.
- **#843/#756:** o emulador Android leu registro sintético e os testes locais passaram, mas isso não demonstra leitura no app oficial ou aparelho.
- **#963 — fonte lenta:** a sonda preliminar não coincide com o erro do relato; falta log real ou Tizen 4.0.
- **#1001 — Emby:** o fluxo local canônico passou, mas o formato do servidor do relato ainda não foi confirmado.
- **#1096 e novos casos:** manter os testes de controle/harness como evidência de bancada, não como substituto de TV.

## Trabalho em andamento

- **#1132:** correção da consulta de fontes quando faltam IDs em parte dos episódios; revisão do caso real Kartoons/CNCVerse ainda necessária.
- **#1137:** escolha regional passou em 23 cenários focados, inclusive quando o nome chega depois; oito falhas da bateria ampla ainda precisam ser comparadas com a base. A PR aguarda revisão humana e não tem prova física.
- **#1140:** correção de arranque por link em revisão; no Android emulado o vídeo abriu duas vezes sem PIN nem troca manual. Falta validação completa.
- **#1142:** revisão visual independente do Showcase; o teste abriu o 52º catálogo, mas não prova foco/retorno pelo controle nem Samsung AU7000.
- **#639:** validar respostas atrasadas ao trocar entre dois perfis; a bancada atual não confirmou o serviço do relato nem Samsung.
- **#671, #637, #698, #700, #713, #714, #740, #770, #963 e #1001:** seguir os limites acima antes de encerrar ou afirmar correção.

## Próxima fila recomendada

1. Revisar publicamente a #1137, conferindo o diff, os 23 testes focados e as oito falhas restantes; não aprovar como prova física.
2. Fechar a triagem e revisão da #1132, mantendo episódios duplicados no mesmo contrato e exigindo IDs reais antes de generalizar.
3. Validar a #1140 no app completo e a #1142 com captura 1920×1080 e controle; para a #1142, obter confirmação na Samsung AU7000.
4. Reexecutar #639 com dois perfis e respostas atrasadas do serviço real, sem declarar sucesso apenas pelo mock.
5. Completar as provas de player, Range e retomada (#698, #713, #740, #770) no fluxo completo; separar explicitamente bancada, emulador e aparelho físico.
6. Retomar a verificação de legendas e fontes (#671, #722, #831, #963) com logs do dispositivo/driver e os arquivos recebidos pelo app.
7. Só depois de interface, desempenho global e validações externas, planejar a etapa C9. Não iniciar release ou deploy antes da autorização correspondente.

## Regras para o próximo agente

- Trabalhar sobre `integracao/2.1`; antes de alterar código, ler `.devin/rules/integracao-21.md` e `REVIEW.md`.
- Usar `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` em Linux para cada PR pronta.
- Não confundir teste sintético, bancada Linux/Mac, emulador Android e TV física.
- Mudanças visuais, foco, input, animação, shader ou layout exigem revisão visual externa; a prova deve ser 1920×1080 quando aplicável.
- Não fazer merge nesta documentação: o handoff deve ser revisado pelo próximo agente no próprio GitHub.

## Referências

- [Base integracao/2.1](https://github.com/iqui27/nuvio-native-legacy/tree/integracao/2.1)
- [PR #1132](https://github.com/iqui27/nuvio-native-legacy/pull/1132)
- [PR #1137](https://github.com/iqui27/nuvio-native-legacy/pull/1137)
- [PR #1140](https://github.com/iqui27/nuvio-native-legacy/pull/1140)
- [PR #1142](https://github.com/iqui27/nuvio-native-legacy/pull/1142)
- [PR #1141 integrada](https://github.com/iqui27/nuvio-native-legacy/pull/1141)
- [Issue #722](https://github.com/iqui27/nuvio-native-legacy/issues/722)
- [Issue #740](https://github.com/iqui27/nuvio-native-legacy/issues/740)
- [Issue #770](https://github.com/iqui27/nuvio-native-legacy/issues/770)
