# A folha de 640 da ilha

Na TV, todo aviso da ilha que cresce com OK usa **uma folha só**. Antes havia
sete arranjos, com larguras de 580 a 760, e o mesmo dado mudava de lugar entre
eles. O estudo aprovado está no `fluxo09.pen`, prancha `s7JpKu`.

## A regra

1. **640 de largura, presa ao relógio.** A borda direita e o topo são os da
   cápsula; a hora não anda. A altura vem do conteúdo.
2. **Só o que não tem volta vai para o meio da tela** (`IlhaModal.centro`).
   Hoje é um caso: "Apagar o diário da sua conta?".
3. **Mais informação, nunca mais altura vazia.** A folha mostra o que o app já
   sabe do assunto. Sem o dado, a parte some e a folha encolhe.
4. **Todo botão tem ícone e verbo.** Um botão sozinho ocupa um terço da largura.
5. **Magenta só no foco.** O progresso é branco sobre vidro.

## As partes, de cima para baixo

| Parte | Campo | Medida |
| --- | --- | --- |
| Cabeçalho | `cabIcone` (ou `icone`) + `kicker` | na linha da hora |
| Imagem | `arte` + `midia`, `rosto`, ou `icone` | 108 de altura: cena 16:9, cartaz 2:3, ladrilho 108×108; raio 14 |
| Coluna | `titulo` 28/700, `linha` 21, `estado`, `nota` | ao lado da imagem |
| Texto longo | `texto` | largura inteira |
| Frase da pessoa | `fala` + `rosto` | placa de vidro |
| Pessoas | `pessoas[3]` | rosto, nome e episódio |
| Progresso | `vistos`, `total`, `faltaTitulo`, `faltaArte` | segmentos e "Falta ver" |
| Resultado | `lista`, `pct`, `escolha` | uma barra por opção |
| Opções | `opcoes`, `opcaoNota` | linhas de 60, ou 84 com nota |
| Ações | `botao`, `botaoIcone` | 60 de altura |

Margem 28 e vão 20. O conteúdo começa em 66, para a frase do cabeçalho ficar na
mesma linha da hora em repouso. Com `prazoMs`, a linha do tempo corre no pé.

## Ação feita

Os botões são **Desfazer · Detalhes (ou Ver filmes) · Fechar**, nesta ordem.
Desfazer só existe quando há o que desfazer. Detalhes some quando a página
daquele título já está aberta e dentro do player.

## O aviso de uma linha

A mesma regra vale na ilha do app (`ILHA_*`) e na do player (`PLR_TOM_*`).

| Cor | Quando | App | Player |
| --- | --- | --- | --- |
| Branco | informa, ou algo em andamento | `ILHA_INFO` | `PLR_TOM_INFO` |
| Verde | foi feito, por você ou pelo app | `ILHA_OK` | `PLR_TOM_FEITO` |
| Âmbar | deu certo, com limite | `ILHA_LIMITE` | `PLR_TOM_LIMITE` |
| Vermelho | falhou, ou foi recusado | `ILHA_ERRO` | `PLR_TOM_FALHA` |
| Magenta | só novidade ou convite | `ILHA_ACENTO` | `PLR_TOM_NOVO` |

1. **O ícone é o do assunto.** Sem um, vale o do tipo: ok, triângulo ou "i".
   Erro nunca sai com o ok. O sino fica para avisos agrupados.
2. **O Sense tem uma marca só:** `aj_sparkles`.
3. **A frase diz o que aconteceu**, não o nome do botão: "Dolby Vision escondido
   nesta TV", nunca "Esconder Dolby Vision nesta TV".
4. **A frase cabe inteira** em 760 (`NV_ILHA_TEXTO_MAX`), em português e inglês.
5. **A mesma frase tem a mesma cor e o mesmo ícone** no app e no player.
6. A linha é a mesma nos dois: ícone de 28, vão de 12, texto 22/500.

`tests/ilha_avisos_regra.sh` lê o código e confere os seis pontos.

## Onde fica

- Desenho: `layoutFolha640` em `src/ilha.c`; altura e desenho saem da mesma
  função, então a medida nunca discorda do que aparece.
- Ação feita: `src/ilhaacao.c`. Linha "ano · gênero": `src/ilhaobra.h`. Caça e
  conquista: `src/cacafolha.h`.
- Carregamento da Home (`painelCargaTV`) e os cartões ao lado da hora
  (`layoutModalResumo`) têm conteúdo próprio, com o mesmo cabeçalho
  (`folhaCabecalho`), margens e botões.
- Celular e computador não usam esta folha.
- Prova: `tests/ilha_folha640.sh` e o catálogo `tests/ilha_catalogo_shot.c`.
