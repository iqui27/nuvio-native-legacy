# Fluxo 00 · Lote 2

O pacote de referência na IBM fica em `/home/ubuntu/nuvio-pencil-lotes/fluxo00-lote-2-teclado-spec`. O `CAPTURE-MAP.json` associa cada estado ao ID do Pencil, ao arquivo, ao locale inglês e ao foco esperado.

## Geometria e foco

| Referência | Painel a 100% em 1920×1080 | Coluna do campo | Coluna de teclas |
|---|---:|---:|---:|
| KLhYp | 1442×734 | 480×646 | 834 px, 9 colunas |
| X7Qqm · Z3R08i · P3ksvM · M5jpsp | 1536×640 | 480×552 | 928 px, 10 colunas |
| n6MIr | 1548×640 | 492×552 | 928 px, 10 colunas |

As medidas locais vêm dos oito PNGs. A tecla unitária mede 82×82, a caixa do valor tem 76 px de altura, os modos 56 px com ícones de 18 px, o caret 3×36 px e as badges do rodapé 21 px. Em Z3R08i e P3ksvM, seis pontos da máscara ocupam 65 px. Os pontos têm 7 px de diâmetro e passo de 11,7 px antes do arredondamento. A sombra usa 60 px de blur, como o cartão de login. O painel usa `$glass-modal`, `$sp-flow00-panel` e `$sp-columns`. A grade usa `$sp-buttons`, `$r-tile`, `$osk-focus-paper` e `$osk-focus-ink`. Os glifos de 32 px usam pesos 500 e 600. Os rótulos largos usam 22 px. As quebras das três dicas em inglês seguem as pranchas, com encaixe pela largura nas demais traduções.

Acima de 100%, a grade cresce até caber com margens `$sp-tv-safe`. O canvas de TV e o mapeamento para a resolução física seguem o caminho existente. Mover na vertical preserva a posição horizontal através de uma fileira parcial ou de uma tecla larga. Esquerda na primeira coluna alcança os modos disponíveis, e direita a partir do último modo restaura a tecla. O segundo OK em Shift trava maiúsculas e o terceiro retorna às minúsculas. Shift simples é consumido pela próxima letra inserida.

## Captura e reprodução

O harness `tests/fluxo00_lote2_shot.c` entra em Login e Começar pelas funções C da aplicação e desenha com `login_desenhar` e `comecar_desenhar`. A fixture usa um diretório de dados temporário, sessão do login simulada, locale `en`, formato 1920×1080 e texto fictício `Ab3#xy`. O script confere os oito estados contra o mapa e grava os PNGs e `harness.json` no diretório `app` do pacote. Os casos adicionais verificam pintura e navegação em 85%/1280×720 e 130%/1440×1080.

No preflight do MacBook, o `xargs` BSD rejeitou `-a` e a fixture de nome falhou após o shim de `xargs`. A lista de fontes agora entra pelo stdin. O teste inicializa o evento pelo membro `SDL_KeyboardEvent`, desliga o backend nativo na grade de nome e confirma que o IME está fechado. O harness também volta a Automático após as duas cenas de IME e configura explicitamente as capacidades de cada caso.

```sh
bash tests/teclado_fluxo00.sh
bash tests/fluxo00_lote2_shot.sh
```

As cinco grades de Login são alcançáveis no binário Linux do `cap.py`. O slot X11 padrão não oferece `TV keyboard` ou `Speak`. O harness habilita os controles previstos em cada referência. Os modos `preview` e `teste` abrem a Home sem passar pelo login novo. Na IBM, use o harness para `n6MIr`. Em uma instalação de primeira utilização, após o login novo e a chegada à Home, pressione OK no campo do nome.

```sh
cap=/home/ubuntu/nuvio-capturas-privado/cap.py
"$cap" up --repo "$PWD" --mode deslogado --slot teste --lang en \
  --res 1920x1080 --no-chaves --owner fluxo00-lote2-captura --set escalaTextoVersaoLocal=1 \
  --set escalaTextoLocal=2 --set vidroLocal=1
"$cap" keys --slot teste ok ok
"$cap" shoot --slot teste osk-email.png --out-dir "$diretorio_interativo"
```

| Estado | Receita a partir do formulário ou da grade |
|---|---|
| KLhYp | OK no Email. A grade abre em `a`. |
| X7Qqm | Back da grade de Email, ↓, OK. A grade abre em `0`. |
| Z3R08i | Abra a senha e insira os seis caracteres pela sequência abaixo. A partir de `y`, ←×4, ↓, OK no Shift, ↑×3. |
| P3ksvM | Abra a senha e insira os seis caracteres. A partir de `y`, ↑×3, ←×4, ↓×4, →, OK em `#+=`, ↑×4, ←×4. |
| M5jpsp | Abra a senha e insira os seis caracteres. A partir de `y`, ↓×2, →, OK em `show`, ↑×5, ←×6. |
| vWctn · XSBoO | Em um host compatível, abra Email ou Password, ← ao campo, ↓ para `TV keyboard`, OK. A opção de teclado do sistema (modo 2) abre o IME diretamente quando disponível. |
| n6MIr | OK no campo de nome com Começar aberto no passo 1, usando o harness no slot isolado. |

De `0` a `Ab3#xy` com o D-pad (`keys --slot teste`): `down down down down ok up up up ok right ok up right right ok down down down down ok up up up up right right right ok down down down down ok up up up up left left left left left left down down down right right right ok right ok`. Back volta ao formulário com Password em foco. Capture cada estado interativo com nome próprio e encerre a sessão com `cap.py down --slot teste`.

## IME por plataforma

As duas capturas nativas demonstram a superfície do app com o backend determinístico de `sistexto`. O cartão é deslocado para cima e o caret aparece no input ativo. O formulário desativa o foco e atenua os CTAs e Show enquanto a edição pertence ao IME. Até `y=639`, a referência contém a superfície comparável. Em `y≥640`, o Pencil anota a área coberta pelo SO. Os PNGs do harness mantêm o framebuffer do app integral, com o teclado e a altura de oclusão sob controle da plataforma.

- Android TV tem eventos separados de Next/Done e cancelamento. O modo 2 abre o teclado direto, e Automático começa na grade. O modo de senha do host é necessário para editar senha pelo sistema.
- No Tizen `.tpk`, a ponte tipada do host é necessária para a senha. O smoke de `tests/tpk_teclado_sistema.sh` cobre a ponte C, incluindo cursor, disponibilidade e modo seguro.
- No webOS/SDL (`osk-oculto`) e no Tizen `.wgt` (`fim=0`), o aviso de fechamento devolve o rascunho à grade com **Done** em foco. Só um OK em Done aplica o rascunho. O cancelamento explícito do Android e do `.tpk`, assim como Back entregue ao app, fecha a edição e devolve o foco ao campo do formulário. A senha usa a grade em hosts sem modo seguro, incluindo webOS e `.wgt`.
- Na IBM, Mesa/X11 e a seam cobrem o app e a regressão de foco. Altura, desenho e entrega de teclas do IME nativo requerem TV. O app desktop e o modo mobile mantêm seus caminhos de teclado. O fundo por trás da modal em `n6MIr` pertence ao Lote 3.
