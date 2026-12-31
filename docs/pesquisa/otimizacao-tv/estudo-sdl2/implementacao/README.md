# Fidelidade visual SDL2 em Android TV, Tizen e webOS

Estado de 30/12/2026, já junto com a `integracao/2.1` em `d589fd3a2`.

| Arquivo | Conteúdo |
| --- | --- |
| `relatorio.pdf` | Resumo do que mudou, das provas e dos limites |
| `testes.csv` | Testes, com o resultado na junção e na 2.1 pura |
| `pacotes.csv` | APK, TPK e IPK de laboratório, com hash e observação |
| `prova/` | Cópia de laboratório, captura das 11 telas e rodadas |

As capturas e os pacotes ficam fora do repositório, porque os pacotes são assinados.

## O que mudou no app

- Shaders: as curvas `smoothstep` têm limites crescentes, como o GLES2 exige, e os arcos usam precisão alta.
- Home na TV Android: a luz da arte aparece, e o texto do botão em foco mantém contraste.
- Player: o ponto salvo sobrevive a uma fonte mais curta, inclusive se a pessoa sair cedo ou a fonte cair. A comparação é em segundos, e o ponto do arquivo aberto pela lista também não desce.
- Player: a contagem da próxima fonte tem contraste sobre o vidro, e o nome do capítulo não muda durante o desenho.
- Ajustes: o seletor mostra as formas de cartão, e o menu Cartões tem emblema.
- Calibração: ajustes e aviso são gravados juntos. Erro de leitura não conta como primeira abertura. Sem armazenamento persistente ou sem pasta gravável, a escolha vale na sessão.
- A fusão seletiva do fundo e a medição de quadro só existem em compilação de laboratório.

## Limites

- Captura de tela mostra o que a GPU desenhou, não a luz do painel. Nada aqui prova que OLED, Mini LED e LCD ficam iguais.
- A prova usa títulos fictícios e não abre o player.
- A junção tinha deixado a Home lenta na TCL, com 180 quadros em 5 s. O véu da Dinâmica agora é assado e sai com a arte numa passada só: 300 quadros em 5 s. Ver `prova/README.md`. O PDF é anterior a essa correção.
- Os 446 testes de `testes.csv` rodaram na primeira junção, com a 2.1 em `364c95f2a`. Depois das correções finais, só os testes ligados a elas foram repetidos.
- LG e Samsung físicas não foram usadas. O TPK e o IPK são anteriores às correções do player e da calibração.
