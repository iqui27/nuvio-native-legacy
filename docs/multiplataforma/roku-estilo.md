# Nuvio 2.1 no Roku

O primeiro marco leva a Home até o player e devolve o foco à origem. O ZIP é para sideload de desenvolvimento. A reprodução usa uma amostra técnica de dez minutos. Os filmes do catálogo servem para testar a interface.

## Base e limites

A worktree `feat/mp-roku-m1` nasceu de `origin/integracao/2.1` em `ca7eccf17231df05c92082fd8dac68bed07582b6`, em 29/12/2026. A referência de estilo `f3a8bddb5` é ancestral dessa base e usa o mesmo `src/nv_tokens.h`. A base não continha cliente Roku, manifesto da plataforma ou fontes BrightScript.

O cliente usa BrightScript e SceneGraph. O núcleo C, SDL, GLES e os players das outras plataformas ficam fora do pacote. O empacotador lê apenas os seguintes recursos compartilhados.

| Origem | Uso |
|---|---|
| `src/nv_tokens.h` | O gerador em `roku/tools/package.py` traduz todas as constantes anotadas com o nome da variável do design. |
| `deploy/app/fonts/` | Inter Display 400, 500, 600 e 700, com subconjunto latino, pontuação e licença OFL. |
| `deploy/app/art/guia20/` e `deploy/app/art/marcas/` | Fundos, cartazes, logotipos dos filmes e marca Nuvio Legacy. |

O catálogo em `roku/images/catalog.json` tem oito títulos, três destaques e três fileiras. Os quatro pontos de retomada iniciais pertencem à amostra. O avanço fica na memória da sessão, por título. Reiniciar o app restaura o catálogo. A conta, os perfis, os add-ons, a resolução de fontes, a sincronização de progresso e as abas completas de Detalhes ficam para a integração dos respectivos contratos. Essa etapa precisará preservar a identidade do título ou episódio e a separação de perfis.

## Fluxo e controle remoto

`source/main.brs` abre `roSGScreen` e recebe a saída pela porta de mensagens. `NuvioScene` mantém o estado de navegação. O `RowList` nativo controla as setas e a seleção das fileiras. Cada `NuvioCard` observa o foco e o progresso. `Playback.brs` entrega um `ContentNode` HLS ao único nó `Video`, com controles e avanço nativos.

| Origem | Tecla | Resultado |
|---|---|---|
| Destaque | Direita ou Esquerda | Percorre os destaques. Esquerda no primeiro abre o menu. |
| Home | Opções `*` | Abre o menu para escolher uma fileira, a cor de destaque ou o movimento reduzido. Voltar cancela a navegação. |
| Destaque ou cartaz | OK | Mostra arte, título, metadados, sinopse e a ação Assistir ou Continuar. |
| Continuar assistindo | OK | Abre o vídeo no ponto da amostra, conforme D17. |
| Detalhes | OK ou Play | Reproduz a amostra. A posição em segundos segue em `playStart`. |
| Player | Play/Pause, Rev e Fwd | A interface do Roku trata pausa, retomada e busca. Voltar interrompe o vídeo e retorna a Detalhes ou à fileira de origem. |
| Detalhes | Voltar | Restaura o destaque ou a dupla fileira e coluna, inclusive após rolagem horizontal, conforme D11. |
| Fileiras e destaque | Voltar | Das fileiras, sobe ao destaque. No destaque, mostra o aviso de saída. Um segundo Voltar em até três segundos encerra a sessão, conforme D08. |

O player pode ser cancelado durante o carregamento. Um erro ou 20 segundos de espera sem iniciar ou retomar a reprodução devolvem o foco com uma mensagem de nova tentativa. O título **Pulp Fiction**, último de Filmes em destaque, exercita ausência de cartaz e URL inválida. **Oppenheimer** testa falta de fundo com cartaz preservado. Os outros títulos usam a mesma amostra Apple BipBop e exigem conexão HTTPS.

## Estilo de TV

Referências de produto e design utilizadas em conjunto com a implementação da Home na 2.1

- Sistema `q9Z0u`, pranchas `MM6l2` e `aBQAm` do Fluxo 01 e contratos de Home e Título.
- `ESTILO-NUVIO-2.1.md`, `MATRIZ-PLATAFORMAS.md`, `DESIGN.md`, `docs/DECISOES.md`, `docs/tokens-c.md` e `docs/motion/README.md` do acervo de design.

O ZIP contém `tokens.json` com os 833 nomes `NV_*` da base. Cores `0xRRGGBBAAu` passam a strings `0xRRGGBBAA`, medidas e pesos a números e a família a texto. `source/NuvioTokens.brs` aplica os papéis de TV e os ajustes específicos. Não há cópia manual do cabeçalho. A validação compara cada chave e valor do ZIP à versão da worktree.

| Papel | Aplicação Roku |
|---|---|
| Palco | `NV_C_BG` `#09060D`. A arte ocupa a tela e recebe um gradiente pré-calculado para leitura. |
| Perfil Leve D04 | A ilha e o menu usam o RGB de `NV_C_GLASS_ISLAND` com alfa `E6`, resultando em `#0E0F12E6`. Avisos usam `NV_C_GLASS_SOLID` `#15161A` e cartões sem arte usam `NV_C_SOLID_INFO` `#1B1C21`. Sem desfoque por quadro. |
| Texto | `NV_C_GLASS_FG` `#F3F2EF` e `NV_C_TEXT_SECONDARY` `#D2CBD9`. Mínimo de 4,5∶1 sobre a superfície. |
| Ação | Cápsula de 60 px, texto 700 em `NV_C_GLASS_BG` sobre `NV_C_HOME21_C_F4F5F7FF` em foco. Em repouso, borda `NV_C_STROKE_SOFT` `#FFFFFF24`. |
| Foco D02 | Anel de 3 px, escala 1,06 no próprio item e sem reflexo. Com movimento reduzido, anel sem ampliação. Contraste mínimo de 3∶1 contra o fundo. |
| Destaque | `NV_C_ACCENT` `#D93FB5` por padrão. Azul ártico, jade e âmbar são alternativas de sessão. O acento marca foco ou posição ativa. |
| Geometria | Raios de 8 px nos selos, 16 nos cartões largos, 22 nos cartazes de D02 e 36 no menu. Cápsulas usam metade da altura. A escala de espaços é 4, 8, 12, 16, 24, 40 e 48 px. |

O manifesto usa uma referência FHD única e o Roku ajusta a escala para HD. A margem de conteúdo é de 120 px nas laterais e 64 px no topo em FHD. O item ativo, ampliado, fica dentro da margem de 5% em cada eixo. A próxima fileira pode aparecer parcialmente na borda inferior. O foco nunca deve ficar nessa prévia.

| Medida | FHD 1920 × 1080 | HD 1280 × 720, aproximado |
|---|---:|---:|
| Margens lateral e superior | 120 e 64 | 80 e 43 |
| Cartaz e cartão de retomada | 212 × 322 e 396 × 222 | 141 × 215 e 264 × 148 |
| Anel e altura da ação | 3 e 60 | 2 e 40 |
| Hero 700, estatística 800, display 700 | 52, 44, 40 | 35, 29, 27 |
| Título 700, número 600, linha 500/600, seção 700 | 28, 26, 25, 24 | 19, 17, 17, 16 |
| Rótulo 600, corpo grande 500/600, corpo 400 | 22, 22, 21 | 15, 15, 14 |
| Rótulo pequeno 700, legenda 500/600, piso 700 | 18, 16, 14 | 12, 11, 10 |

O menor texto exibido pelo M1 usa o papel de legenda. O papel de estatística faz parte do inventário e não é instanciado neste fluxo.

## Gerar e conferir o ZIP

Execute na raiz da worktree com Python 3.10 ou superior, Pillow, fonttools e Node.js. As ferramentas opcionais de simulação usam `pexpect` e `brs-node`. Para manter dependências e resultados fora do Git, use um diretório temporário.

```sh
work=$(mktemp -d)
python3 -m venv "$work/venv"
"$work/venv/bin/python" -m pip install Pillow fonttools pexpect
npm install --prefix "$work" brighterscript@0.73.10 brs-node@2.7.3
export PATH="$work/venv/bin:$work/node_modules/.bin:$PATH"
bsc --no-project --root-dir roku --copy-to-staging false --create-package false --diagnostic-level hint
roku/tools/package.sh "$work/nuvio-roku-m1.zip"
python3 -I roku/tools/validate.py "$work/nuvio-roku-m1.zip"
python3 -I roku/tools/smoke.py "$work/nuvio-roku-m1.zip" "$work/foco"
```

O pacote contém o manifesto na raiz, scripts, XML, fontes, catálogo, tokens e texturas. A checagem cobre integridade, caminhos `pkg:/`, callbacks, contraste nas combinações sólidas, pesos e glifos. A simulação em FHD percorre 20 vezes cartaz → Detalhes → entrada no player → Voltar → Voltar. Compara a tela com o estado inicial, descontando apenas o relógio. A simulação interrompe o carregamento e não comprova decodificação, áudio, FPS ou consumo de memória do Roku.

## Aceite em Roku físico

- [ ] Registrar modelo, versão do Roku OS, saída HD ou FHD, modo de imagem e condição da rede. Usar aparelho de desenvolvimento com permissão para substituir o app de teste instalado.
- [ ] Habilitar Developer Mode com Home três vezes, Cima duas vezes, Direita, Esquerda, Direita, Esquerda, Direita. Seguir a tela, definir a senha local e reiniciar.
- [ ] Acessar o IP indicado pelo aparelho na mesma rede, autenticar como `rokudev` e carregar o ZIP no Development Application Installer. Instalar ou substituir somente o pacote de teste autorizado.
- [ ] Acompanhar o console BrightScript na porta 8085. Registrar capturas e logs fora do repositório, sem credenciais.

| Ensaio | Critério para aprovação no aparelho |
|---|---|
| Abertura | Três inicializações a frio sem exceção no console, foco em Ver título e primeira tecla atendida. |
| HD e FHD | Conferir as duas saídas. Relógio, textos, botões e anel do primeiro e do último cartão totalmente visíveis. Conferir as quatro cores e o modo reduzido. |
| Navegação | Alternar as três fileiras. Em Filmes em destaque, abrir o segundo e o oitavo cartões. Voltar sempre restaura título, coluna, rolagem e foco único. |
| HLS | Abrir Vidas Passadas e reproduzir 60 s com imagem e som. Pausar por 5 s, retomar, avançar e recuar. Confirmar mudança de posição e ausência de áudio residual após Voltar. |
| Retomada | No início da sessão, Interestelar parte de 175 s em Continuar assistindo. Sair durante a reprodução, conferir a barra e reabrir com tolerância de um segmento de 6 s. |
| Falhas | Testar os dois casos de arte ausente. Em Pulp Fiction, aguardar o erro, tentar novamente com OK e sair com Voltar. Repetir a queda de rede com um vídeo válido e recuperar o acesso. |
| Estabilidade | Completar 20 ciclos com reprodução real. Registrar memória e FPS no aparelho após aquecimento e nos ciclos 5, 10, 15 e 20. Exigir zero travamentos, foco perdido ou crescimento contínuo da memória. Anotar modelo e taxa de atualização junto às medições. |
