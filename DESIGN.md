# Home de TV · ações do destaque (#797)

Em Ajustes → Tela inicial → Estilo → Destaque, **Botões do destaque** é uma
preferência local, desligada por padrão. Desligada, preserva **Ver título**.
Ligada, a ordem de leitura é **Assistir** ou **Continuar**, **Ver título** e
**Minha lista**. O sinal de mais vira uma marca de seleção para o título já
salvo na fonte ativa. Séries só oferecem reprodução com episódio disponível.
A regra compartilhada é `hero_acoes_tv`.

A linha usa a âncora da sinopse, botões de página `BT_ACAO` de 56 unidades,
largura pelo conteúdo e intervalo `NV_SP_BUTTONS`. O foco acompanha o tipo de
ação. As setas percorrem as ações disponíveis e, nas bordas, voltam a navegar
pelo carrossel ou abrir o menu. Em RTL, leitura e setas se invertem.
Cada botão tem alvo próprio e o fundo abre a ficha.

O foco usa `foco_vivo` com `NV_MOTION_FOCUS_K`. A mola de `bt` recebe a direção
da seta e o toque de OK. A linha acompanha a opacidade do destaque e respeita
o movimento reduzido do componente. OK longo mantém o menu de contexto.
