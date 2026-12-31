# mpv no macOS · salto e retenção da imagem

A versão `8f88ff8eaa38e8dc12d8fa74e8c6ea8b7f530c18` passou nos quatro ensaios de 30/12/2026. A verificação foi executada em MacBook ARM64 com macOS 27.3. Os vínculos locais do Homebrew indicaram mpv 0.41.0_12 e SDL2 2.32.74. Antes da rodada, as assinaturas dos 32 arquivos conferiram com o manifesto local.

## O que apareceu no vídeo

Com a reprodução pausada em torno de 3,25 s, o teste pede um salto para 4,8 s. O primeiro trecho do vídeo sintético tem um marcador vermelho que fica branco após 4,5 s. O teste atrasa o processamento dos eventos, força um desenho e lê a cor em OpenGL. A seguir, compara a cor com a indicação do player e as informações do mpv. Foram três saltos consecutivos no mesmo processo.

| Atraso pedido | Atraso observado | Primeiro branco | Primeiro sinal de quadro | Posição final |
| --- | --- | --- | --- | --- |
| 80 ms | 88 ms | 102 ms | 114 ms | 4,800 s |
| 300 ms | 307 ms | 324 ms | 324 ms | 4,833 s |
| 500 ms | 507 ms | 530 ms | Ausente na pausa | 4,833 s |

O desenho anterior à leitura dos eventos preservou o pixel vermelho nos três saltos. Em 500 ms, a composição mostrou a cena correta sem o mpv anunciar `PRESENT`. O marcador continuou em zero na pausa. Ao sair dela, o teste registrou dois quadros válidos, posição de 4,917 s e nenhuma confirmação prematura.

## Controles

- O teste comum passou, incluindo áudio, legendas, recorte, estados, salto, retomada, recarga, fim e erro.
- O teste de falha simulou erro depois da escrita da nova imagem. O quadro anterior permaneceu vermelho e o marcador em zero. Ao sair da pausa, o vídeo avançou para 4,958 s com o pixel branco e dois quadros válidos. A recusa de um salto e a recuperação seguinte passaram em ambos os ensaios visuais.
- Os 16 casos de retenção passaram, incluindo zero, milissegundos pares e ímpares, virada do contador de 32 bits, preservação aos 1.499 ms, expiração aos 1.500 ms e renovação do intervalo. O encerramento descartou a imagem retida. O próximo título só recebeu confirmação com o pixel verde.

## Reprodução e limites

Uma rodada de cada script foi executada com arquivos sintéticos locais, janela SDL oculta, renderizador OpenGL e saída de áudio desativada. Os tempos incluem os atrasos artificiais e a amostragem do próprio teste. Medem a composição de uma cena após um salto. Não estimam o tempo de clique até a tela física nem o desempenho de fontes remotas ou vídeo 4K.

```sh
nice -n 15 bash tests/video_desktop_mpv.sh --local
nice -n 15 bash tests/mpv_visual.sh --local 1
NV_FAIL_REPAINT=1 nice -n 15 bash tests/mpv_visual.sh --local 1
nice -n 15 bash tests/mpv_idade.sh --local
```

```
SHA-256                                                           arquivo
4f6014c07b2014fafcf9127c733713f3807b5a4c3589f59b10d1b53318363802  SHA256SUMS
dc1cf85a98cb2800c21f8738d2ba3de655e305344f2714ca47efba3d38c21c93  mpv-macos.txt
e288bb3e87516173c14f1d96e21704066aeab84ddea079dd20fc4df2a4eead84  src/video_mpv.c
098f34afea7010da6691cb4f4ccf4b161c6e38fd45c4fcf96ba5d73b7efba806  tests/video_desktop_mpv.c
a9922b43e48b982a6323307b1caf4c47255dcd91454cb51eb8946fae0310b0fd  tests/mpv_visual.sh
```
