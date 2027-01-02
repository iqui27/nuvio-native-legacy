# O que falta do Sense (Fluxos 04 e 08) — 15/12/2026

Fonte: pacote `Sense-implementacao 3` (121 estados, 32 movimentos, SENSE.md).
Base: branch `ui/codigo-direto`, commit 61332df65.

Ferramenta: `NUVIO_ROTEIRO=<passos> NUVIO_ROTEIRO_SAIDA=<pasta> bash tools/mac.sh` dirige o app real e fotografa (src/roteiro.c).

Legenda:
- **Cena de teste** — desenhado e comparado com a prancha só no harness, com dados montados para imitar a prancha. NÃO é prova no app.
- **Não feito** — não implementado ou não conferido contra a prancha.
- A Dock (D8) inteira foi conferida no app real, menos D8-04/06 (precisam de serviço com problema). A matriz `SENSE-ACEITE.csv` não foi preenchida.

## D8 · Aba Sense na Dock (16)
| Estado | Situação |
|---|---|
| D8-01 Aba padrão, D8-11 Destaque, D8-15 Curtos para hoje, D8-16 Motivos | Verificado no app real (tests/roteiros/d8-01-11-15-16.txt): abre com o foco no campo e o Destaque (Walk Like a Man); Por que este? encolhe a arte, mostra «Você escolheu “Para agora”. Este filme dura 86 min.», a régua 10:34 → Fim às 12:00 e o sinal «ainda não começou»; Voltar recolhe e devolve o foco a Por que este? (HBHMU). A fileira de atalhos (Quem está no sofá? · Em família · Seu gosto) fica abaixo do aviso e entra rolando com o Baixo. Em «Curtos para hoje» o app real compôs Climas, não Destaque: o formato é escolhido na hora (D8-aberturas), então o estado s2Onom só aparece quando o Destaque ganha. Sem ano, gênero ou sinopse no item, a linha de meta mostra só a duração (dado do catálogo). |
| D8-02 Só nesta TV | Verificado no app real (tests/roteiros/d8-02-so-nesta-tv.txt): cartão aparece no perfil «Só nesta TV»; «Rever permissão» abre Ajustes › Farol com foco em «Só nesta TV». Nos dois formatos o cartão fica entre o campo e os filtros (SENSE.md 5). Saúde tem prioridade quando há os dois. |
| D8-03 Calibração pendente | Verificado no app real (tests/roteiros/d8-03-calibrar.txt; o comando `frio` do roteiro só zera o nível de gosto, porque a conta real sempre tem histórico). Cartão como vzlyD: «Escolha 5 · faltam N títulos», barra N de 5 pelo rascunho do perfil, Continuar | Depois. Continuar abre o O3 e Voltar retorna à Dock com o foco em Continuar; Depois esconde o cartão até o app reabrir (rascunho fica). |
| Ordem da Dock (SENSE.md 5) | Corrigido: campo → avisos → filtros → conteúdo também no formato com saudação (antes os avisos ficavam abaixo dos filtros). |
| Campo em repouso | Corrigido: fora do foco é vidro escuro (#0E0F12 80 % + fio); a luz do Sense só acende com o foco (vzlyD/d6AEN). |
| Pedidos abertos da Dock | Escolha 5, Avaliar TV, Sofá e Família voltam à Dock no Voltar (como a frase D8-08). |
| D8-05 Saúde na Dock | **Verificado no app real** (roteiro `tests/roteiros/d8-05-saude.txt`): resumo, cartões de problema, tabelas, Diagnosticar/Avaliar TV, Baixo rola, Voltar volta aos filtros |
| D8-06 Fim da lista (O que o Sense mudou + Desfazer) | Código feito; sem quarentena real no Mac para fotografar |
| D8-04 Aviso de Saúde | Código + cena de teste; sem problema real no Mac (sem problema, nada muda — verificado) |
| D8-07 Digitação, D8-08 Retorno do pedido | **Verificado no app real** (`tests/roteiros/d8-07-08-frase.txt`): digitar, Enviar acende, OK abre a resposta, Voltar volta à Dock com a frase e a nota, Apagar edita |
| D8-09 Saúde no painel, D8-10 Segunda página | Verificado no app real (tests/roteiros/d8-09-10-saude-painel.txt): «como está minha TV?» agora abre a Saúde (antes caía em sugestões); cena de duas colunas como yBL1F; foco inicial em Diagnosticar, Direita vai a Avaliar TV, Baixo a Seu gosto. Paginação, Retomar e «O que o Sense mudou»/Desfazer só aparecem com serviço lento ou fora; o Mac não tem, então foram conferidos na cena de teste (D8-09-yBL1F, D8-10-xXvSU no farol_shot, 8 serviços falsos). A página 2 guarda a altura da página 1. Lento e fora sobem juntos, na ordem dos add-ons. O texto «Lento · mais de N s» usa o prazo real (`sensesaude_prazo_ref_ms`, 5 s por padrão); a prancha diz 1 s, mas o SENSE.md manda usar a mesma escala. Desfazer usa `rotate-ccw` (não existe `undo-2`). `tests/sense_saude.sh` não compila no Mac (flag de linker do Linux), falha igual sem esta mudança. |
| Gênero das composições (Dupla e Climas) | Corrigido. O gênero do catálogo vem como «Movie  ·  Horror» (dois espaços); a Dock pegava «Movie », então a Dupla juntava qualquer par de filmes com a legenda «Outro clima» e os Climas nunca apareciam. Agora corta no ponto e apara. A Dock olha 24 palpites antes de limitar (SENSE.md: gerar elegíveis antes de limitar), porque metade do catálogo não traz gênero. |
| D8-12 Dois salvos | Verificado no app real (tests/roteiros/d8-12-14-formatos.txt e d8-12-14-navegar.txt): dois salvos de mesmo gênero; cada cartão tem uma proposta diferente («Sentir um arrepio» / «Ir longe»), tirada de um gênero que o outro não tem; sem duas propostas diferentes o par não entra. OK no segundo abre a ficha do segundo; Voltar volta à Dock no mesmo cartão. Comparar os dois presente. O mesmo par pode se repetir em «Outra sugestão» quando é o único válido. |
| D8-13 Tempo para retomar | Verificado no app real (tests/roteiros/d8-13-retomar.txt): «tenho 90 minutos» dá a janela; a Dock mostra duas linhas como gMBJy (Game of Thrones T1 E6 · 51 min, Frieren T1 E2 · 16 min, barra). Antes aceitava filmes (Little Fockers, Shawshank); agora só episódios de séries diferentes. Antes o OK só abria a ficha; agora retoma o episódio exato (revalida temporada, episódio e progresso no catálogo e toca pelo ponto salvo, caminho do Continuar). Log: «[sense] retomar T1E2». O roteiro sai 0,9 s depois do OK para não mexer no progresso da conta. A cena da prancha é foto do episódio; a Dock usa a arte da série. |
| D8-14 Três climas | Verificado no app real: três pôsteres com climas diferentes (Shade «Ir longe», Y2K «Se perder», Club Kid «Rir um pouco»), como f7PxmB. Direita, Direita, OK rápido abre a ficha do terceiro (ID atual); Voltar volta no mesmo pôster e a ordem fica. Aparece só quando há três palpites com gênero e climas distintos. |

## O1–O7 · Overlay do Sense (44)
| Estado | Situação |
|---|---|
| O1-01..07, O2-01..05, O3-01..06, O4-01..06, O5-01..06, O6-01..06, O7-01..08 | Cena de teste |
| Respostas reais com mais de um bloco (ex.: Criar lista = ação + fileira) | Quebrado no app (visto pelo dono); correção parcial em 61332df65, não verificada |

## I1/I2 · Ilha (12)
| Estado | Situação |
|---|---|
| I1-01 Pedido recolhido, I1-02 Pronto | Verificado no app real (tests/roteiros/i1-01-02-recolher.txt; o comando `lento N` do roteiro segura a resposta local N ms em Pensando, porque no perfil «Só nesta TV» ela chega na hora). Voltar em Pensando recolhe na pílula com o pedido («algo curto sem terror»), as setas seguem na Home; pronto mostra «6 títulos curtos · OK»; um OK novo abre a resposta no Explorar sem abrir o título focado. Corrigido: «algo curto sem terror» virava regra permanente («Rule not fully understood»); agora é busca com terror excluído e duração conhecida acima de 100 min fora. A fala resume o pedido («N títulos curtos, sem terror») como IDRAT/U6h8j/a0fJs1. A marca do Sense estava invertida (só a estrela); agora disco com a estrela vazada, 36 px, como o shader sense-o1-mark-v1. Pedido 21/500 branco e dica OK 41 × 32 com OK 14/700. O OK da pílula pronta agora vale também na página do título (antes caía no botão focado). Sem avatar na pílula na Home: segue o ajuste do relógio do perfil. |
| I1-04 Cancelado | Verificado no app real (tests/roteiros/i1-04-cancelar.txt): AZUL reabre Pensando com o foco em Cancelar pedido; OK cancela, volta ao relógio neutro e devolve o foco a «Ver título». Antes ficava aberto em «Como posso ajudar?». O contrato fluxo04_dock_contract foi ajustado a TlIUr. |
| I2-01 Erro | Verificado no app real numa cópia dos dados (tests/roteiros/i2-01-erro.txt). No uso real o Erro não aparece: toda falha de rede cai na resposta local, e a spec só pede Erro quando a rede e o motor local falham juntos. Para ver o estado, o roteiro tem `falha` (com `lento`, o pedido termina em ERRO). A ilha mostra a nuvem cortada; AZUL reabre «A resposta não chegou» com o foco em «Tentar de novo» e o pedido mantido; OK começa um Pensando novo. Corrigido: a luz do Sense no Erro estava cheia; agora vai a metade, como x5FexH. |
| I1-08 Saída da primeira pergunta | Patch do pacote aplicado + teste isolado |
| I1-07 Ação reversível | Verificado no app real numa cópia dos dados com a rede cortada (tests/roteiros/i1-07-reversivel.txt). «crie uma fileira de comédias curtas» publica a fileira; ao fechar, a ilha vira o Feito de ZaJR6: check 40 px em degradê ciano → verde, «Fileira criada» 21/500, cápsula Desfazer (undo-2 18 px) e a hora. As setas seguem nos pôsteres (a cápsula não toma o foco); Cima até a ilha acende a cápsula e OK desfaz; o relógio volta neutro. Corrigido: antes era o aviso genérico «Row … pinned (6 titles) · OK opens»; a fileira «Comédias curtas» vinha com drama, série e terror (plural «comédias» não casava o gênero e o fallback enchia com o topo do catálogo; agora o plural casa, «curta(s)» vale curto e com gênero pedido não há fallback). Tom da pílula igualado à prancha (dono 15/12): a exportação congela a luz do Sense na ilha, então o Feito ganhou azul $sense-blue no meio e lilás $sense-violet na metade direita, proporcionais à largura. A hora fica a do relógio do app, em negrito (dono 15/12); sem avatar pelo ajuste do relógio. |
| I1-05 Troca de perfil | Parcial. Com `trocaperfil` (o mesmo pedido do rodapé do menu, com a tela de perfis e PIN de sempre) e escolhendo o mesmo perfil, o pedido em Pensando some, mas o rascunho fica no campo («Sua frase continua no campo»): a sessão não muda ao escolher o mesmo perfil, então o descarte de I1-05 não roda. A troca real pede o outro perfil, que tem PIN; fica parcial (dono 15/12). |
| I1-06 Origem ausente | Verificado no app real numa cópia dos dados com a rede cortada (tests/roteiros/i1-06-origem-ausente.txt; `segura OK` abre o menu de contexto). Pedido feito com o foco em Little Fockers (Continuar assistindo); com o pedido em Pensando, o pôster é removido da fileira; o foco vai ao primeiro visível (Shawshank, 1/39); Pronto e OK abrem a resposta certa; Voltar devolve à Home com o foco em Shawshank. Corrigido: (1) Voltar da resposta aberta pela ilha caía nos climas do Explorar; agora volta à tela de origem; (2) a resposta mostrava títulos errados (Madame Web, Psicose, Fale Comigo) porque guardava o índice do catálogo, que muda quando ele se refaz; agora resolve pelo IMDb. |
| I1-03 Abertura pela ilha | Verificado no app real (tests/roteiros/i1-03-segurar.txt; `segura OK 1500` na ilha pronta): o Explorar abre uma vez e, ao soltar, nenhum título abre. O quadro do meio da expansão (a0fJs1) fica para o bloco dos movimentos (F-04M). |
| I2-02 Pensando reduzido, I2-03 Pronto reduzido | Verificado no app real numa cópia dos dados com «Animações: reduzidas» (tests/roteiros/i2-02-03-reduzido.txt): a pílula em Pensando fica idêntica pixel a pixel em 1,5 s (sem deriva nem pulso); Pronto mostra a dica OK e abre o Explorar sem deslocar a ilha. |
| I2-04 Cancelado no player | Verificado no app real numa cópia dos dados com a rede cortada e um vídeo local (tests/roteiros/i2-04-player.txt; `semrede` + `tocar`). Com o pedido em Pensando no player, a pílula do player mostra o pedido; o Sense entra pela linha «Nuvio Sense» da pausa (AZUL no player é do Guia: o dono da tecla é o player); reabre em Pensando com o foco em Cancelar; OK cancela e volta à pausa com o foco na linha do Sense, a reprodução pausada como estava e o relógio neutro. A prancha mostra o player tocando sem painel; aqui a reprodução segue pausada porque o caminho passa pela pausa. |

## F · Fileiras e Explorar (29)
| Estado | Situação |
|---|---|
| F-01 Fileira renovada, F-02 Desfazer na ilha, F-03 Fileira restaurada | Não feito |
| F-04, F-05, F-06, F-08, F-10, F-11, F-14, F-15, F-16, F-18, F-19, F-20, F-21, F-23, F-27, F-28 | Cena de teste |
| F-07 Carregando, F-09 Clima vazio, F-12 Cruzando, F-13 Sem vizinhos, F-17 Filtro vazio | Código feito, sem captura |
| F-22 Três perguntas, F-24 Tempo, F-25 Clima, F-26 Formato, F-29 Refazer | Design A; o Explorar agora abre no B (ver seção Para agora). Clima/Formato do A ficam para a decisão do dono |

## Explorar · Para agora (B, explorar-c.md — decisão do dono 15/12: B é a base)
Pranchas em `images/explorar-jrbbs-agora` (72). Tudo verificado no app real numa cópia dos dados (`semrede` antes de salvar), por sobreposição com as pranchas.

| Estados | Situação |
|---|---|
| a0–a11 Destaque, b0–b11 Ficha, c0–c11 Conexões | Verificado (posições batem com a0/b0/c0). Ano, duração, gênero e sinopse vêm da ficha curta (enriquecimento a cada 2 s); o 1º item pode aparecer sem ano/duração nos primeiros segundos. |
| d0 Ver ficha, d1 Salvar, d3 Filme salvo, d4 Foco no pôster, d5 Salvamento desfeito | Verificado: selo de salvo na capa, rodapé «Salvo neste dispositivo», OK nos 6 s = «Abrir confirmação» (modal da ilha com Desfazer), «Ação desfeita». O critério de salvo é o do «+» do app (marca + destino de Ajustes). |
| d2 Salvos vazios, d6 Seus salvos, d7 Remover, d8 Removido, d9 Remoção desfeita | Verificado: vazio fica no menu com «Use Salvar na ficha para começar.»; remover tira da lista; Desfazer devolve. Aba «Salvos · N». |
| d10 Ajustes de movimento, d11 Movimento reduzido, d12 Menu | Verificado: rodapé «Reduzir movimento» / «Movimento reduzido». |
| d15–d21 3 perguntas (duração 110/140/180, leque de gêneros, ano 2000/2015/2020), resultado, ilha «N filmes · OK Abrir», Rever respostas | Verificado. Substitui o dock O7 provisório. Opções sem filme não aparecem; resultado vazio mostra «Nenhum filme combina» e só Rever respostas. |
| d22–d28 Mix surpresa (4 × 2, Sorteio N, Novo, Sortear novamente, ilha «Mix sorteado», Desfazer → «Mix anterior restaurado») | Verificado. O fundo desfocado é a arte em textura pequena ampliada (sem blur de verdade). |
| d13/d14, d29, e0–e5 Trilha longa, fim da trilha, Retomar trilha | Código feito (fim da trilha mostra «Retomar trilha»; sem conexões fora de trilha mostra «Sem conexões» apagado); falta roteiro com a trilha de 3 níveis. |
| ← na borda esquerda abre a barra lateral; volta do foco da ilha | Não feito |

Pendências para o dono:
- (1) Resolvida: «Assistir» na ficha do B abre a página de título.
- (2) Recomendação aprovada pelo dono em 15/12 («ok»):
  - «Fixar na Home» no Mix — feito: 4ª ação depois de «Sortear novamente». Grava a grade do sorteio atual como fileira do perfil «Mix surpresa» (farol, tag `sense_usr_mix_agora`, uma só). Fixar depois de outro sorteio troca a fileira; «Tirar da Home» remove. Rótulo/ícone (pino / pino cortado) e aviso («Fixado na Home.» / «Tirado da Home.») mudam juntos. Sem espaço para o rótulo antes da grade (x 813), vira botão redondo de 60 só com o pino. Verificado no app: fixar → tirar → fixar e a fileira na Home com os 8 títulos.
  - «Curto para hoje» (≤100 min) como opção do quiz — feito: 1:40 é a 1ª opção do relógio quando há filme; a trilha mostra «Curto para hoje». Verificado no app.
  - Deixar Climas fora.
  - Descartar vizinhança, «Ainda não vi», «Me surpreenda» e o quiz do A, que já são cobertos pelo B.

## Atualização incremental 15/12 (`fluxo04/atualizacao-15-12`)
Verificado no app real numa cópia dos dados (`semrede`), comparando com as `referencias/` do pacote.

| Aceite | Situação |
|---|---|
| Materiais (seda, fluido, rim, ilha-luz, véu-i1) num programa só, `gfx_sense_material` | Feito. Véu da Dock em seda 760×300: D8 = 1; Salvos = 0,38; Atividade, Avisos e Amigos = 0,32; Agenda sem véu. Campo D8 e Ask Sense em fluido sobre #0A101FEE, sem aro. Overlay: Pensando em fluido, demais estados em voice-rim (escuta = mode 1); palco em seda 228. Nada reage à voz. |
| I1-01 / I1-02 / I2-01 ilha | Pensando: só a luz inferior (fileira de pontos removida). Pronto: luz gelo (state 1). Erro: neutra (state 3). Feito: state 2; as luzes feitas à mão saíram. Altura 64 com atividade, 60 em repouso. Borda direita em 1856. Sem avatar porque o relógio do perfil está sem avatar; largura medida pelo texto. |
| I1-07 Feito ↑ Desfazer, I1-02 armar na pressão | Armar na pressão e confirmar na soltura existe (`app.c`, `relogioFoco.okArmado`). Feito ↑ Desfazer sem prova no app: o roteiro não chegou ao estado Feito (Voltar após «Criar lista» saiu para outra tela). |
| Painel | Degradê #151C2C → #101521 (22%) → #0D1018, aro 12%, raio 38, topo sem kicker. Título 30 na linha das abas; aba ativa só com ícone, 44×40. |
| D2-01 FIqiM | Verificado. Linha 104, pôster 56×84, título 21/600, meta 16/500. Trilho 200×6 #FFFFFF24 com preenchimento #A4BBFF, só com duração confiável. Seções «Continuar · N» em 16/500. |
| D3 / IGnHx chips | Verificado. Chip de uma linha 44 com valor atual, ícone e seta, gap 10. A faixa rola no excesso. Foco #2C3853 fixo, sem accent do perfil. |
| D2-02 E5vOSP / D2-03 A28yM4 | Verificado na grade. Foco por sombra #80ACFF70 (y+5, blur 24), sem superfície. Título a 8; paisagem a 5. Barra sobre a arte em #A4BBFF. |
| D2-05 i7Rsy2 / D2-05B gy00G | Verificado: OK longo abre o menu com Abrir em foco (#F5F8FF, sem contorno) e Voltar devolve a linha. No vidro o painel agora é só a folha neutra, sem o degradê do sólido (antes ficava igual ao sólido). No Mac o vidro vem vetado pelo nível de GPU; a foto saiu com `NUVIO_SHOT_VIDRO_QUAL=2`. |
| D2-06 ↓ para linha incompleta | Já coberto por `celulaVizinha` (coluna mais próxima). |
| D8 spq0P / MCmkG / D8-15/16 | Verificado. «Sense» sem glifo. Campo padrão a 69 das abas. Filtros com sublinhado e seta. Cartão de três capas. Explicação: 23:08 + 86 min = 00:34; Voltar recolhe antes de sair; ← chega a Watch. |
| Saúde G82tr/x9v8Q | Verificado: rola até o fim («O que o Sense mudou» com Desfazer), faixa fixa, sem paginação. Os números exatos 851/1146/295 dependem dos dados (cópia offline tem outros serviços). |
| Movimento | Altura da Dock: 240 ms com `1−(1−t)³`. Troca de estilo: dissolve de entrada em 240 ms (o layout antigo não é desenhado em cruzamento). Reduzido: I1/I2 em 120 ms, o resto em 200. Explicação 160 e outra sugestão 200 já existiam. Troca de estilo agora em cruzamento real de 240 ms (o antigo sai enquanto o novo entra; conferido por log de quadro). Aviso «Sua frase continua no campo» entra em 180 ms. Campo → voz 420/320 já existia em `sense_movimento.h`. |
| Testes | `sense_acao`, `sense_tv`, `sense_byok` e `sense_logout` passam. `salvospainel` passa. `salvos_segurar` tem 18 falhas, iguais às do commit base 1b4f30507 (não é regressão). `salvostabs.sh` quebra no próprio script (variável `proof_source`). |

## S · Ajustes, diagnóstico e pausa (20)
S-02, S-03, S-04, S-05, S-13..S-28 — **Não feito** (nenhum).

## Movimento (32)
| Referência | Situação |
|---|---|
| JH02o Navegação (barra 195 ms, entrada 260 ms), WjS0A Climas e conexões (240 ms), yCQa5 Mix (dissolve 200 ms), x1tW71 Escolha local (etapa 240 ms), v3vtqv Ilha → Explorar (465 ms) | Código feito, nunca visto rodando no app |
| aowKb, uv2vG, Pt1tL (versões reduzidas) | Só o desvio "reduzido" no código; não conferido |
| hPuSV, Urpnl, vLwDI, EmMee, md7C1, fcsqz, WKl7S, qahAp, EVBz7, q2PiYC, LFZXl, m7koC, Nfd8f, cZr29, XHJpH, yASlo, X5imIP, DfdQ9, E52fT, z4lK06, dxzzs, c6W7pV, k8eys, SYJvB | Não feito |

## Totais
- 121 estados: 0 verificados no app; ~70 só em cena de teste; ~45 não feitos.
- 32 movimentos: 0 vistos no app; 5 com código; 27 não feitos.
