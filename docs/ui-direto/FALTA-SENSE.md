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
| I2-01 Erro | Cena de teste |
| I1-08 Saída da primeira pergunta | Patch do pacote aplicado + teste isolado |
| I1-03 Abertura pela ilha, I1-05 Troca de perfil, I1-06 Origem ausente, I1-07 Ação reversível | Não feito. I1-05 pede trocar de perfil (o outro tem PIN), I1-06 pede remover um item do catálogo e I1-07 cria lista/fileira na conta: precisam de perfil de teste ou OK do dono. I1-03 pede segurar OK (o roteiro ainda não segura tecla). |
| I2-02 Pensando reduzido, I2-03 Pronto reduzido, I2-04 Cancelado no player | Não feito |

## F · Fileiras e Explorar (29)
| Estado | Situação |
|---|---|
| F-01 Fileira renovada, F-02 Desfazer na ilha, F-03 Fileira restaurada | Não feito |
| F-04, F-05, F-06, F-08, F-10, F-11, F-14, F-15, F-16, F-18, F-19, F-20, F-21, F-23, F-27, F-28 | Cena de teste |
| F-07 Carregando, F-09 Clima vazio, F-12 Cruzando, F-13 Sem vizinhos, F-17 Filtro vazio | Código feito, sem captura |
| F-22 Três perguntas, F-24 Tempo, F-25 Clima, F-26 Formato, F-29 Refazer | Usa o overlay O7; não conferido contra estas pranchas |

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
