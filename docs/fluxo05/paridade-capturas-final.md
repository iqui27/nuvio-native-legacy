# Fluxo 05 · Comparação de capturas

**Veredito visual pendente.** A revisão encontrou diferenças nos 69 pares de 1920 × 1080. Há 69 referências e 67 imagens distintas do app por caminho. As duas referências de revisão D-08 usam o mesmo estado nativo, assim como D-04 com QR e D-04c. D-08b é apenas o identificador local da segunda referência. A coluna de foco descreve a pose comparada, sem certificar todos os controles internos.

Foram considerados os frames de tela vigentes em `JVCsq` e `qvkex`, incluindo os pilotos de Companion. Variantes obsoletas, camadas de vídeo, véus e quatro quadros da sequência VM1–3 ficam fora da contagem estática. G-12, V-02, V-04 e V-19 a V-21 não têm referência estática vigente identificada nesses dois conjuntos. Os identificadores antigos dos testes não substituem a prancha atual.

## Evidência

O primeiro arquivo é o ID do Pencil e o segundo é a captura nativa, ambos com extensão `.png`. Para G e Companion use `fluxo05_lote1_shot/vidro`, para V use `fluxo05_lote6_shot/vidro` (V-01S usa `solido`). Os demais vêm de `f05_shot_all`. As referências e imagens do kit ficam fora do Git. As três medidas são diferenças absolutas médias de RGB, escala 0 a 255, em faixas de 360 px de altura. Incluem arte, texto, relógio e fundo, sem máscaras ou limite de aprovação. Os hashes registram esta execução e podem mudar com relógio, sessão QR e dados.

|Estado|Pencil|App|Foco ou pose|Topo|Meio|Base|Diferença observada|
|---|---|---|---|---:|---:|---:|---|
|G-01|`eg21Y`|`eg21Y`|Programa atual|10.3|17.6|9.6|Horários, tamanho dos logos e dados da fonte|
|G-02|`hRnRR`|`hRnRR`|Programa atual, dock alta|16.9|13.6|9.7|Densidade de linhas e logos|
|G-03|`zlvdD`|`zlvdD`|Próximo programa|10.8|18.2|9.6|Metadados do hero e largura do programa|
|G-04|`jI4gr`|`jI4gr`|Ao vivo|9.2|6.9|3.8|Tamanho e espaçamento dos filtros|
|G-05|`lyYfb`|`lyYfb`|Primeira sugestão|13.5|10.9|3.0|Menos candidatos EPG e folha mais curta|
|G-06|`M6EJSG`|`M6EJSG`|Fixar|10.4|16.9|9.4|Texto da sugestão e canais|
|G-07|`e74x4`|`e74x4`|Dígitos 102|11.2|20.3|9.8|Logo e destaque na grade|
|G-08|`FEjoL`|`FEjoL`|Busca sport|8.1|7.7|2.8|Resultados e altura da folha|
|G-09|`twyDP`|`twyDP`|Lista M3U|4.6|3.0|11.2|Apoio e posição da ação|
|G-10|`p2ekqc`|`p2ekqc`|Carregamento|11.2|15.3|6.8|Altura dos esqueletos|
|G-11|`JCjLM`|`JCjLM`|Tentar novamente|10.4|17.4|9.4|Mensagem e dados do cache|
|G-13|`wA7Od`|`wA7Od`|Esportes|10.4|16.0|15.4|Canais sem arte usam iniciais|
|G-14|`R5FjPw`|`R5FjPw`|Vincular canal|17.6|6.2|2.3|Lista de ações e altura|
|G-15|`jUcSv`|`jUcSv`|Recarregar EPG|9.9|4.5|2.3|Dados e rótulos das fontes|
|G-16|`IhD6J`|`IhD6J`|Esportes|10.7|18.6|9.7|Hero do canal filtrado e ordem das categorias|
|G-17|`bYHiZ`|`bYHiZ`|Animes, posição 15|14.8|22.7|13.1|Até três prévias por categoria. Ordem e iniciais dos canais diferem.|
|M-01|`yAiwd`|`M-01`|Principal|14.7|17.6|6.6|Nomes e EPG|
|M-02|`AiYeE`|`M-02`|Segundo quadro|14.1|12.7|11.3|Nomes e EPG|
|M-03|`yRNV4`|`M-03`|Áudio no terceiro quadro|16.3|20.5|23.8|Nomes dos canais|
|M-04|`CIqcA`|`M-04`|Limite da TV|11.0|9.3|4.1|Texto do limite e fundo do quadro bloqueado|
|M-05|`H8xG2V`|`M-05`|Vaga 4|16.3|14.9|14.4|Legenda e material da vaga|
|M-06|`I52rG`|`M-06`|Tornar principal|21.5|7.1|2.0|Ações e cabeçalho do quadro|
|D-01|`JyyG9`|`D-01`|Apagar primeira gravação|17.6|17.6|7.3|Dados de disco e conteúdo da lista|
|D-02|`GKUMP`|`D-02`|Voltar ao guia|14.6|10.7|5.6|Altura da folha e fundo|
|D-03|`pft92`|`D-03`|Voltar|15.6|10.7|5.6|Aviso e composição do fundo|
|D-04|`z9n0Ir`|`zMOzB`|Novo código|20.2|17.9|6.1|O piloto D-04c exibe apenas QR, sem o endereço e a validade de z9n0Ir|
|D-05|`GB1bq`|`D-05`|Retomar|8.4|5.3|9.4|Cor do foco, relógio e tipografia do título|
|D-06|`K5fgf`|`D-06`|Pausar|8.4|5.3|9.0|Cor do foco e mensagem USB|
|D-07|`YxTRE`|`D-07`|Retomar episódio|10.7|7.8|11.5|Copy, dimensões e progresso da oferta|
|D-08|`p2NnpX`|`DEMJa`|Aplicar alterações|13.8|7.1|6.1|Mesma captura de DEMJa, foco e texto da versão antiga diferem|
|E-01|`dOd93`|`E-01`|Assistir ao vivo|17.2|34.4|44.0|Liga, agenda e cartões. Prévia com imagem fixa do kit.|
|E-02|`lisqj`|`E-02`|FA Cup|14.6|37.2|7.3|Cor do foco, ligas e prévia|
|E-03|`wzUDl`|`E-03`|Primeira liga|17.1|14.6|15.2|Ordem das ligas e linhas de ajustes|
|E-04|`b1omps`|`E-04`|Ficar neste canal|11.8|6.1|7.7|Escudos, texto e contador|
|E-05|`hsbSC`|`E-05`|Jogos|11.3|24.3|17.2|Partida, horários e prévia|
|E-06|`OmCo9`|`E-06`|Chave|10.8|21.4|17.2|Rodadas e quantidade de jogos|
|E-07|`iDDIj`|`E-07`|Tabela|13.0|28.0|17.6|Clubes e prévia, classificação carregada|
|E-08|`VMxv6`|`E-08`|OSD recolhido|8.3|6.1|7.7|Cápsula e enquadramento|
|C-01|`p1QxA`|`C-01`|Assistir|13.3|36.8|12.9|Ações extras, material do painel e cabeçalho do placar.|
|C-02|`o4oFv5`|`C-02`|Resumo pela agenda|12.3|27.4|10.8|Histórico da partida, painel e prévia|
|C-03|`QEfKv`|`C-03`|Recolher em Estatísticas|12.1|27.8|11.3|Contraste das barras, ações e linha de eventos|
|C-04|`TZl5s`|`C-04`|Tabela|12.3|27.0|10.8|Classificação e escudos|
|C-05|`MIpYt`|`C-05`|Transmissão|12.3|27.5|10.8|Canais disponíveis e ações|
|C-06|`BISxv`|`C-06`|Lembrar|13.6|26.7|10.2|Times e dados de pré-jogo|
|C-07|`aenyj`|`C-07`|Detalhes|13.4|36.2|12.9|Cabeçalho do resultado e composição do painel|
|C-08|`ZimJT`|`C-08`|Primeiro canal|16.7|29.1|2.0|Canais e prévia|
|V-01|`KxNf8`|`KxNf8`|Rua sem Saída|5.9|4.1|3.2|Metadados e título do horizonte|
|V-03|`iDjFj`|`iDjFj`|Filmes na lateral|8.3|4.9|3.1|Lista de categorias e tratamento da cena|
|V-05|`YkOLX`|`YkOLX`|Cartão bloqueado|8.5|4.2|3.5|Legenda e indicação de bloqueio|
|V-06|`gEhQj`|`gEhQj`|Episódio 3|5.6|4.4|1.1|Progresso e metadados da série|
|V-07|`zr0a4`|`zr0a4`|Temporada 2|6.1|4.0|1.2|Texto de apoio e spinner|
|V-08|`sbApo`|`sbApo`|Tentar novamente|6.1|4.1|2.3|Texto de apoio e ícone|
|V-09|`L1HqcW`|`L1HqcW`|Temporada 2|6.1|4.3|1.8|Texto de apoio|
|V-10|`tJ3Bl`|`tJ3Bl`|Primeiro cartão|5.6|4.0|5.1|Barras em acento do perfil|
|V-11|`N7WE0R`|`N7WE0R`|Filmes na lateral|11.1|7.4|4.3|Desfoque e categorias Kids|
|V-12|`x5L0u5`|`x5L0u5`|Buscar|12.2|1.9|1.0|Foco em acento e texto de apoio|
|V-13|`eVFHV`|`eVFHV`|Buscar|3.5|6.4|9.4|Largura dos esqueletos e cor de foco|
|V-14|`CcjhF`|`CcjhF`|Rua sem Saída|5.9|23.3|20.1|Atualizando com catálogo, metadados diferentes|
|V-15|`n7qvL3`|`n7qvL3`|Tentar novamente|12.0|2.1|1.5|Origem da fonte e texto de apoio|
|V-16|`kirNR`|`kirNR`|Rua sem Saída|5.9|5.9|3.2|Aviso de recarga e metadados|
|V-17|`kkPRY`|`kkPRY`|Limpar busca|6.1|1.6|1.3|Largura do campo e mensagem|
|V-18|`CTm1e`|`CTm1e`|Adicionar fonte|11.6|2.1|1.8|Nome real da fonte e apoio|
|D-04a|`tE06T`|`tE06T`|Usar QR|8.4|2.5|2.3|Identidade e fundo|
|D-04b|`R5DUV`|`R5DUV`|Novo código|13.0|6.8|2.3|Código gerado e URL local|
|D-04c|`zMOzB`|`zMOzB`|Novo código|13.7|5.0|2.3|Código gerado e URL local|
|D-04d|`IWbMr`|`IWbMr`|Novo código|14.2|8.2|2.3|Opacidade do QR vencido|
|D-08b|`DEMJa`|`DEMJa`|Aplicar alterações|8.3|2.4|2.3|Piloto D-08, fundo e descrição do lote|
|V-01S|`kiGo9`|`kiGo9`|Rua sem Saída|5.8|4.4|3.2|Material Sólido, metadados e margem|
|V-10b|`R2eFub`|`R2eFub`|Rua sem Saída|5.9|4.1|3.5|Progresso e espaçamento|

## Troca de filme em VM1–3

O ensaio em Vidro parte de Corredor 9 e envia uma vez a seta direita. A resposta já traz o texto de Rua sem Saída sobre o corredor. O primeiro quadro nativo ainda divide o realce entre os dois pôsteres, enquanto a referência já destaca o novo. A fusão capturada tem alfa 0,440 em Vidro e 0,455 em Sólido. No destino a cena anterior sai da pilha. No modo reduzido, há espera pela troca de arte e corte direto, sem a pose intermediária. As quatro comparações abaixo usam o modo normal em Vidro. A leitura do framebuffer ocorre em execução separada da medição das curvas.

|Pose|Pencil e arquivo nativo|Topo|Meio|Base|
|---|---|---:|---:|---:|
|Origem|`oHcWC`|5.46|4.19|3.20|
|Resposta|`UUUM6`|5.75|5.69|5.68|
|Fusão|`bi7Lp`|8.32|4.53|3.22|
|Destino|`u6Li3`|5.86|4.09|3.22|

## Movimento e testes

A suíte principal terminou com 48 PNGs e conferência SHA-256. `f05_1a_guia`, `f05_1b_liveplayer`, `f05_1c_mv_dvr`, `f05_1d_esportes_match`, `f05_1e_vod` (145 casos), `f05_mov` (45 contratos e 23 helpers) e `fluxo05_motion_contract` passaram no WSL2 com SDL e Mesa. A abertura C-02 pela agenda mantém Resumo por 65 quadros. O teste esportivo verifica reversão T0b e continuidade geométrica ao voltar.

|Ensaio|Vidro normal|Sólido normal|Vidro reduzido|Sólido reduzido|
|---|---:|---:|---:|---:|
|VMTAB, VM1–5, 7–9 e 11|304|303|289|291|
|VM6 e VM16|128|130|117|117|

Nenhuma amostra desses ensaios ficou fora das tolerâncias do harness. VM11 mediu 58 e 106 px na trilha de 194 px. VM12 também exercitou Usar QR e timeout de 20 s. VM10, VM13 e VM15 têm respectivamente 12, 88 e 146 registros por modo, normal e reduzido. Em VM10 reduzido a camada de carregamento já está invisível na primeira amostra. A gravação dos PNGs interfere nos intervalos de relógio desses registros. Não há aprovação visual de todas as curvas.

O teste C-01 verifica o painel local em (0, 120) com 792 × 480. C-02 verifica 1040 × 696 em (0, 12) e a base expandida de 1824 px. O ensaio headless de Esportes usa `football-demo.mp4.png` no lugar do plano de vídeo, se disponível. Essa troca de arte também contribui para a redução do erro RGB. Os números medem o renderer local, sem comprovar equivalência temporal com os quadros do Pencil ou desempenho de TV física.

## Reprodução em Linux

Execute na raiz do checkout com scripts LF. Use diretórios novos para cada execução. O diretório pai do checkout deve conter `componentes2.lib-assets-2` e `images/f05/logos` para as artes locais. O harness principal mantém arte sintética quando o kit não está disponível.

```bash
bash tests/f05_shot_all.sh "$PWD/out/main"
NUVIO_SHOT_VM6=1 NUVIO_SHOT_VM12=1 bash tests/fluxo05_lote1_shot.sh "$PWD/out/guia" "$PWD/../componentes2.lib-assets-2/tcl-ep2.jpg"
NUVIO_SHOT_VM10=1 NUVIO_SHOT_VM13=1 NUVIO_SHOT_VM15=1 bash tests/fluxo05_lote6_shot.sh "$PWD/out/vod" "$PWD/.."
NUVIO_SHOT_REDUZIDO=1 NUVIO_SHOT_VM10=1 NUVIO_SHOT_VM13=1 NUVIO_SHOT_VM15=1 bash tests/fluxo05_lote6_shot.sh "$PWD/out/vod-red" "$PWD/.."
for red in 0 1; do
  NUVIO_SHOT_REDUZIDO=$red NUVIO_SHOT_VMTAB=1 bash tests/fluxo05_lote6_shot.sh "$PWD/out/vmtab-$red" "$PWD/.."
  NUVIO_SHOT_REDUZIDO=$red NUVIO_SHOT_SO=VM NUVIO_SHOT_VM6=1 NUVIO_SHOT_VM12=1 bash tests/fluxo05_lote1_shot.sh "$PWD/out/guia-$red" "$PWD/../componentes2.lib-assets-2/tcl-ep2.jpg"
done
```

<details><summary>SHA-256 por estado, na ordem Pencil e app</summary>

```text
G-01 eg21Y 40801fe2f3c0552529ade987e280b8aded9a2f63cc26602b1e8bed47d7475784 9b883d8323958e39ba54a264db7f917629856cfb29eb946870354dd13938cbe8
G-02 hRnRR 8deed6e94c339f2678141ee756df662c974b5480dccc0ff9701b51b3e9171d31 337205e12dee27d1895358e5941a2c25470fad7d8a43f6ecb2178ad39e89d290
G-03 zlvdD 42a5f26fc0c72e68ef133cbdbbe829470abbec46895bcae3079cb6596e301bd0 171c89ab6777c6c8a825813fce4432fb3ad9f941b42aaa65dbf66a3205f6e467
G-04 jI4gr a32dfafb14f4bd5410f42b0431f798dbdf7c8211db48bd0ae940b6158dfd8f53 95ee17ad45c292338579742623b3be55a15d2234ddcbe127a3b0dcad670746b4
G-05 lyYfb 847ff21c8770e31969bf84b93615965c732927b3123c28f4e950c1ea8845a7fe 0d2529c1df6bf86bde4d222eae5b9a7a2fa7938e24621910f0b947ce33d24792
G-06 M6EJSG e65d8b47dc3517853322bea20d9e821388bcd5cad9f7b4aeefb242e3d4644f48 1b7e7fee629d69645e0eed59cbf6790cd7291d97e8503ec48be2be5ee55d45db
G-07 e74x4 94fe5ef2f2872d006e0f749528fe0a71e951132fa7700311ae00d4f8d1bc2aa1 191d62aed44007bbe1ae66c9351d31b4d441b007d652d300efe978859b97a9ae
G-08 FEjoL 59012b94ed4afb95479a4bc6e2fcf569acc4f91d582b0d280afe65e6223387c3 82f55676343a58e2d26e3c2d2bf5213f03d8aa7816a7c5f3a3b19557250742e4
G-09 twyDP fedaa8971a4cac189781518fdfa9cbe6c4e86ceb889ae2724d25476e52b1fe3a 561dde58869fe6dc2edd1dd5f3c07f7e3ca09bdef3134d1f04f3f0628c2cad49
G-10 p2ekqc de8cd50f2fe94b12e5e4d5811823bc709d890bf3ac364d71b5fe857ef62c16a8 298765607fc88927cc6a9496c4f546e0131e864728f9b32248ea4794a09095b2
G-11 JCjLM bbe999f43ff657a5fd900947de19a558a0ed9830a3c9f5790bcbe0abfe5d09dd a2722b1b12fb1dcd0130f40b808c72fae05c73b1bb1867093fc57be45d2e6f08
G-13 wA7Od 6c2aa421af0b9e61732a72f4e03c7b5cdeb8016e2acee328fb85aea973edfb7f 2390b3a2aba78f3e22f0507c8a992bd05303efb7e4600b204e16711331aadc1a
G-14 R5FjPw 5bed01c9e905bb55e34643f449fe92e4f2cb1785c2ba812b132691df22e80659 bb2d3283f8aa75cda8bb78b0d62f763e5e320c91d8204f207d9e2bf376846ef2
G-15 jUcSv 3ec31eba8cd11a0e7fed857fdf6ec8fe3fa7b9a6b17ccaf46e43fba1acb437f2 eccb88b25a44949afb22dcebc1c0ecfc4c684b4059f9b70affabcb06497185e5
G-16 IhD6J 2ca5dccce6ac4b0a364f97807ac22ecd1dde935ea734c812eecef84492c3c116 6ac68acc7db2e7e80e84b214a2111ef0f7a92a8c7c440f7de0326f19482b092d
G-17 bYHiZ 71c2af1b87ddbc730c41a6f3ca7c3e539bc6ea7717d5f219ba790e8a0e9c2f66 5ad2ddbc35bec0f8d53944cf6ff73e35138746bb590cd7fb1cd2a97a8e1b0c5f
M-01 yAiwd 831bc90e9f72e052cabeecf484631f879ac1d1d3fb06527790a054740dc10354 14c6b6bb7681e0c6a43c77bf393519e0a9443a131bfcbdb2e39c60967ede1859
M-02 AiYeE fc819806d0a8b22b6ee3515ac4a52f9686418dce02fa78ca47482c2ee1844cb9 51bbc57293f6925b0d930139d475f7782faf9e0bfac726c1d6373a816e517577
M-03 yRNV4 fda86363d20ef7aa7f81e4f7611f5aea700c66175eb65246d84288fdef86a828 39b2ee40eff3188f2ccb7dfb1519b7ab91935b77e2af4d1d1cec591aa63ff43b
M-04 CIqcA faaa6d587820ab31a629a7fc612674cdcd6c9acd150fd54d58a83c4f005fe9e8 c40bb584f9bd66000538e9ca8934cc8b5a7bce78da73eddd1096650554962a29
M-05 H8xG2V 90cd7242f0d30b0a5168b6d238c26020a904b1852e8a9978c5807db87083592b b69762459be9bc69b9a614bc5481e63486d4d244f621cacdb012fb3260f09b2f
M-06 I52rG b74c54736659165b726b820ea96b4e9f20e30e2bc703e80133fb6bb7785deb43 9c8fc2df0c1796a730541618d7aad0efc1359bcf1e9f6753b8a1d9f5ceecc5db
D-01 JyyG9 c5f684ec8b5003a25587afa4931909e6ad0d06c99a2b1939c7570dbe521c8dfb 027c627218123fd925037455615e31b5d0dd39ae5a2adbe7a17615f54e8868e3
D-02 GKUMP f5188239c0c5a7a9d4aeebf35e1b2e7fecbcca61df5db001e6c9a126bf6074de 7ebdb13cc068f6c451b68a9df72ffc287c726a55c96cc0b46c9fdea4666608fd
D-03 pft92 983685db0ac631fe6b3c7d26bc7f69e15278e53e05309faab9eebfac7a5dc894 b2af7a8b6165eb86b5a68226e7d45bc9825b87c30a826855667176e19e4527a9
D-04 z9n0Ir 171f4470a6c18d12761d992da1cabcbccff83ef99ed5d7f4d1d46ff93dcb0c21 4547255731ff86434f5738ed32c1b4fa3e97d7b1ef2b806529131107e6005418
D-05 GB1bq 9207bcb2c492fbebf74137c5e3e044dcbfe371c0d7ca05fe94cf53af21ea112e 47851f59d5d09b2c33905dcc6d3c62cfefcb812e76bbcffc7f13350a3ef37095
D-06 K5fgf 5aef98fc8c4a0466fcfc54a9c7d67ca2abcbd4a2108a4382e77133d95b029119 c304c8f633f06641775d1b85393d0190720d38e1a631a6b78ed8eee8fe7989b7
D-07 YxTRE 2c26e2e44645d916e043b9eb7db2c31cdd07fbd26c5acfe8f602b2295da4eb4a 5b847ac6e1b91b8f4668153ee1dc3204d9d00c7697fbf676331a3348863dbe9f
D-08 p2NnpX 18531c0a4404c76bf3608bb80cbe65a8b7eac79ab3f2bc846bd4a67ceaabd722 d36c4200b13aa44d46554039c03b9196dff06f4de043333053ead934e0bcdaf0
E-01 dOd93 b14fdc0e1bb4ebb6621e705f3eb56d624ccc578709622ddcea62adad89331f4e ce06a292e1ad63f580ebf2d814e6e284eac56adb7df679e207f3a32a07efa9f7
E-02 lisqj 0989085c460e171f6ff572f2fda1cadd4fe17724e77de0649acdf83d9669b968 614fd98f593ee11575a136c2db432c3972843e4c45ab2fbf1fef3495a1019068
E-03 wzUDl caf843d4dfb467a1753fa562e65d8ddb5a3e71695aab50356742969bde73d6a6 33d15fbc69cf1ebf6787f958201e2a2c918e154f1c928d65025bd30b4316530e
E-04 b1omps 84a73b82c019698ffb465ebcd3216f9a4956a7f013c1a9ed63d168e03e0a4f3f db5ec1fd92282ff1daa33db36535afc83c3269137bb283738ce85aa55febe14e
E-05 hsbSC d1b9b6a6b1e50a8901d6710f00a48ca9359ed4757a8255041241023fa7a4d629 68cc68472aa901f7dbccfe301df45947f1f6b9e0b5777afa159fe8022bea012b
E-06 OmCo9 9b3798edc74e45b039d79c5d5316bee173a2413c7c388ba51d9576b28140ce4b 77ff7f62d896f4a22d5260c584fecf51079507ed0623c849e735ad33f0e9410b
E-07 iDDIj 5d03c8e0e3f6f34c549a99f01c5effcf19f8f2515d85999d22293d0f65668bc1 6f6b52fc1f8c626df922e236445bc54fdeb74d8b2de741a46359bba301aba277
E-08 VMxv6 02fceab5ca5ed795edd19b5258042740038d345bc04726722c5aa844a3fd2ffd 4566aaf07ecb47c3d9e351b87924d4cd6240df37db602dad83b81054d979dbcf
C-01 p1QxA 978d82dfdcb4ef6cdce094c06d2919df5abf3ee83d10b0ac3af159967421c74b 7e6cfc4b4bef690aa7dfcc3bd93bc75b5c94d74b2bcba73e616cca19a14e5c22
C-02 o4oFv5 798076eb9c9ea7f5c680a16a401ef6102863e5efab98899ff72ffa810d3cb364 21aee05f552f4460d208a66b0595f7780594ce94228b727fad09ab4677cf0193
C-03 QEfKv 119e13212544d3a5731aed008b3d5d8dba23009e70734e66f1b5cb5973b3ee93 e37409d2a9af757aa8e71c3d87e345921bf2f77cb0ea2e431e9763f5abbd3466
C-04 TZl5s bc07adba1dd048db1f5c3219e595675bf4de1828673f5162954e8bb15ef187c2 6cf0a412515a70d7acefa2f26d7457fc567f3927244b2712cedee09c63a65c92
C-05 MIpYt a11d46b215cf6a5baaf934a8458035e8f151b71006f13570d19e8918b84da7c4 9ecd2d84cd5cc8521732ad0b5d53dbe8d3e23273eb98b442c1add675bd44a93c
C-06 BISxv a4a487aa9486b0c4f274b7b87d3f546e9c9d09a74351f953dbbd8ae99d3a099d 4c338f9d73e991076b2ac9c338c4c7c881b66dd05be6172d4c0e9d11ddca45d2
C-07 aenyj a2c02cfffea1b8738bbbcea71912722b4f0c8d2905573d1d7cbf135d09071f0a 13ff44fa947a06e1690b64025d93cdde984e89e42a92e711e089ace426824110
C-08 ZimJT 1a310194083fc4bf0b9bb89a40d27b8528163d5af4ceed3698566a8929ca7049 e20c79ab078f13a4c4bf87927005a3a3e1ef16accb50f54984e72b0df98e5902
V-01 KxNf8 6f95c9b92b439a46a3a5ba8bf3b1ca4f032f43d85c3276edfce002f99fe3fedb ab40448e1f27476a5d475e7a155011d2251bcf96194718e87885bd36e579724f
V-03 iDjFj 48f951965010e4d145e3cc3b02a714fec205b146883212183673195323f48d9a 5e32df2f17964b807aedd8cebfb3e146c6c9a3c0c31c74ee2e6180908510d419
V-05 YkOLX 0ac8602444a81a1fb748bcda2064a202c4a35072ea223ff5fd099fd58be6b20c b8800ddf61e638840ddfc4efd1f0501901ad186f502809b50605803a7047f4bd
V-06 gEhQj 0d8459a889d7c0c929b1f63d1bfa73a851b22632e384794c39c1ac94351bb6d7 2fd68ae8f83f62b2781f31ef6640880c6e4e1e82fa071355408197197ab64af7
V-07 zr0a4 3bd10f2c14889a402fc06e09606e4d1c51d10d0042e11670566c150f0d337c76 3c57e38b1a09ce61e8d583c7228fd60a7a0976412e139991a65a250628995f6b
V-08 sbApo 7e94f7a39bf7c973bf2bc9e8d9f9fedf665e747e5895159c620091d3d8df4f43 3ea8592ccc72bc55411bdf8691b2a442fa38b4cdab80bf41a88b277c3771c392
V-09 L1HqcW a6245453c2e2da97722f444dc59b8af6adfe2e1d9a03a8bda6b075fad9ca9bd1 71a712e0451986a19002f767713a75b47b0a0fb581c9dd58cd4ddf393bc1ea44
V-10 tJ3Bl a08fd4741f9090c9c29f433bbc4ce0c917a4df1fa6880019a2c5af16dae47d0c 0425b7bc1914d40664242eb2b0bc428aa9d7f10bafc4d585066a0116d2c52637
V-11 N7WE0R ad0e624ef7af67832a17f22093803ab50a68f37021454ad89d7d39209dfa611c ec35699e939f805d12953b069ebde189bccbd62d29464b26a524313efa2f98c8
V-12 x5L0u5 f9e69ea872269e03bfecff03eef96e2ded4f62a15d5ee5034c32cb009f04d957 872c6e0012f1a2baf3ab6c0c8f832df5c11498a9bb8bea46b13a46a51657064c
V-13 eVFHV 5fe57b41cd321e6cfcd3081484d4a0cf782b2ba82d4ebea8ca3caea4633cf993 6f61ccb076d054144855f1217d8a4fef5cde05e202dd71c03e37f574d0d2e5e1
V-14 CcjhF 232030986d151ac9fa34e75206d73c49af1828834f48906041170c0b07d245d5 9e11a2e3893ab0dc1f21f6db7e7280fae76408bda877e74cece5848d98b3e1ab
V-15 n7qvL3 eb3b0905c69f313e3c6220b17f99a882163263103a681ca1d3ff9700b88de0d3 0e2d73ca0caa705878c77da2dc482c61caf9d7854bd8127532b47ce930c175c8
V-16 kirNR d6f8062be783c5b5db6bc84e6a1b9399a87c9967801d8fe93088fb518ade2b54 4cf93f6d680811022c5ff26708473d8f3c2d4a144faad19cfcd57201323d3ff9
V-17 kkPRY 2d23f28071ccf5c7da1c1647eb43ab561a88e24bdda51f77fc8795abb21acc1f 8805a3c8ea22624fd88a04393ff59780171b073f7fcdc14334782a413dbcc59e
V-18 CTm1e 0dd6f756b5e670bc6245b0a81960f71a7d38462a2c8a4fa0cce2f1c9b2762d16 be524b28423a1e61db3c91a125913c82cb00790f6cd8727a5a26302f830d59e1
D-04a tE06T 4475f1b58001adfa4afe6deb968bf9f8dac000e8e4fdb50f99e567915eb032e8 4abcc9477fa72f169359104e2cfccfa40dadf85bf4fb84ca17aa4ebbab87490f
D-04b R5DUV 636c3e6eec49810f7fdf3ace436079e6b7a02d065e618c91bc58fd384745b78a c1cd5b8147cdf806d291d82137aeb408ea1c7008646997171a20e3e3dbb2d456
D-04c zMOzB 1a6ee54cf6bcbd28188acf99845cab1ec1fba15b3a402deba230b1d7b6087bd2 4547255731ff86434f5738ed32c1b4fa3e97d7b1ef2b806529131107e6005418
D-04d IWbMr 9aabd7219e966dedb4dd677a0c85fccdd89016a7d5c021ab0eb6336dc8fce0fd 0128e02c6a4eb7e6d4d264b596675faae90f85d78e36b9ab49a36cb86334f597
D-08b DEMJa 773f0ac23f5a30d4d7fd594b0dfefd3759c651f442facbd44c31377612938b26 d36c4200b13aa44d46554039c03b9196dff06f4de043333053ead934e0bcdaf0
V-01S kiGo9 7067f76b28bdc5523e0fc1b014ec55051fa665a6fb77e0afd2cf953ae6954c43 b7c26073e4ae9223ff6e7cb16846b0f16a62a24c3eb25f512a696a7524cc89ff
V-10b R2eFub 4dbfe1803e1f5a1a677b5fcd872048f396f0d4370693c75cf50ec02b8f09e72b 721b6c48e0897cf121f14a1ab98afaff9a7421081e19e95088c0c6b2dd88347a
VM123 oHcWC c9584799b1aea10e81efa51b6ed826ad7c9e93bdcca9daaaab5fb3d48457a787 5abfd0986533b3966168685d0a194994a141d3d04188e2c24626c89302e657b2
VM123 UUUM6 930c5d8c560c8598e89f136e5cf6186004e6d0c97a179fd4435514d170718d0b bafe177158312bf12c1a4c694207db31fb9648cbd4c3f908b1f6d6ba8082da16
VM123 bi7Lp 365522f4de11c8095616b5a80241e2594e528e65521f23a80fd7312362dbce1d e59da554e0825ed5a03afada858333e522f4cbbc2ddb289afe735a3cc65f5c34
VM123 u6Li3 25dd67c3abd4a0d9862070909bf390140867bf9564bb539d88c593438fad95a3 84d7519ce134481dfee8e1242ea2b81f896f338c46dd93244752fd812827e162
```

</details>
