# Ask Sense · D8-11 → O1

OK em Perguntar ao Sense ativa a entrada de voz e recolhe a Dock inteira pelo mesmo recorte usado na abertura da ilha. O campo permanece dentro do painel. O conteúdo perde opacidade sem viajar pela tela. Em 1920 × 1080, a altura inicial segue o conteúdo e o destino mede 752 × 82 em (1120, 31). O relógio termina em uma ilha com a borda direita em 1872.

O progresso linear u vai de 0 a 1 em 420 ms. A fração aberta da Dock é 1 − u²(3 − 2u). Voltar durante a escuta percorre a curva em sentido inverso a partir do valor atual, em até 320 ms. A mesma aba conserva foco e rolagem. Movimento reduzido aplica o destino no mesmo quadro.

O campo 2 de gfx_sense_fluxo desenha um véu de cor fixa do Sense. A intensidade acompanha o nível de voz disponível. Pensando e a resposta simples com cinco títulos usam 1208 px. Uma confirmação curta usa 832 px. Respostas complexas preservam o palco largo. Em movimento reduzido, congelar a fase e ignorar o nível do microfone.

Nas aberturas com cartões, o foco lógico muda imediatamente. A transição visual usa 240 ms e parte dos pesos atuais em caso de repetição. Os alvos do ponteiro permanecem nos retângulos de layout. A retomada D8-13 depende da janela de tempo informada na sessão, ainda ausente na Dock.

## Testes

Compilar e rodar a partir da raiz do projeto.

```sh
cc -std=c99 -Wall -Wextra -Werror tests/sense_movimento.c -lm -o /tmp/sense-movimento
/tmp/sense-movimento
```

Na TV, conferir o recorte e a volta durante a escuta, o envio de voz, o fallback para teclado, a alternância de perfil, os cinco pôsteres sem corte, a escala ampliada e o modo de movimento reduzido.
