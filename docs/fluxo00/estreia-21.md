# Fluxo 00 · Primeira abertura do Nuvio 2.1 na TV

Quem instala o app pode entrar e começar a assistir a partir de uma página. Quem atualiza vê o próprio perfil depois de autorizado, confere o que foi preservado e decide se quer trocar o avatar. O convite do Companion é opcional nos dois percursos.

## O que a pessoa vê

| Situação | Comportamento esperado |
| --- | --- |
| Instalação sem dados anteriores | A capa oferece celular, e-mail ou código. Depois do login a mesma página oferece perfil, ajustes, catálogo, Companion, novidades e **Ir ao Início**. |
| Login interrompido | A TV retoma a instalação. Um código cancelado ou expirado deixa de ser exibido como válido. O código só reaparece quando há uma solicitação ativa. |
| Primeira abertura depois da atualização | O filme das novidades abre antes da escolha de perfil, uma vez por TV. Ele não mostra nome, avatar nem restrições de ninguém. Ao sair, a TV pergunta quem está assistindo. Se o app for encerrado no meio, o filme tem mais uma chance. |
| Atualização com vários perfis | Cada vaga já ocupada na conta original recebe sua vez. Concluir em um perfil mantém a apresentação pendente nos outros. |
| Escolha de perfil ou PIN pendente | O seletor resolve a autorização antes de mostrar qualquer prévia. Se um PIN chegar durante a leitura do servidor, a estreia e o convite saem de cena. |
| Perfil infantil ou com ajustes travados | A TV preserva as restrições do perfil e pula a revisão. |
| Movimento reduzido | A revisão abre diretamente. **Rever etapas** permite avançar e voltar com o controle. |
| Biblioteca com falha | **Tentar de novo** repete a consulta. **Usar a cópia local** permite continuar nesta TV e mantém a pendência. |
| Prévia do Studio indisponível | A comparação identifica a falha. **Tentar de novo** recarrega as imagens. Ainda é preciso confirmar a nova prévia para adotá-la. **Manter o anterior** continua disponível. |
| Saída da conta, troca de identidade ou revogação | O app fecha a revisão e descarta o rascunho daquela visita. O novo perfil precisa de autorização própria. |

O celular mantém a entrada existente. A apresentação das novidades também aceita toque e tela vertical. O layout da TV é decidido em `src/app.c`. A capa reutiliza a sessão e a solicitação de login de `src/login.c` e `src/login_estreia.inc`.

## Atualização e escolhas

A transformação dura 9,6 s. O avatar antigo dá lugar à proposta do Studio, e o painel apresenta oito itens em sequência. A tela não tem botões e avança sozinha. **Voltar** no controle encerra a transformação e abre a revisão. Perder o foco da janela suspende o relógio. O tempo da apresentação é independente da rede.

| Instante da apresentação | Item conferido |
| --- | --- |
| 2,98 s | Avatar |
| 3,76 s | Áudio |
| 4,46 s | Legendas |
| 5,16 s | Aparência |
| 5,87 s | Foco do controle |
| 6,58 s | Reduzir movimento |
| 7,32 s | Biblioteca e histórico |
| 8,08 s | Nuvio Companion |
| 9,60 s | Comparação e escolha do avatar |

Os tempos em `src/estreia21_modelo.h` controlam a revelação das linhas. A migração grava as preferências de forma conjunta e o painel mostra os valores lidos. Uma operação pendente continua sinalizada mesmo se o filme terminar.

- **Perfis e avatares** abre o Studio com uma proposta editável. Concluir uma edição durante a migração volta à comparação. Rever a transformação mantém o rascunho.
- **Ajustes** permite mudar as cinco preferências. As setas alteram a prévia. Só **Salvar ajustes** publica essas mudanças. **Cancelar** descarta o rascunho de ajustes.
- **Biblioteca e histórico** mostra conta Nuvio, Stremio, AIOManager, Trakt e Simkl. O estado considera as permissões e a fonte de histórico. Cancelar uma autorização mantém os vínculos anteriores.
- **Nuvio Companion** explica o controle da TV e abre o convite de pareamento do Fluxo 12. Escolher **Agora não** devolve o foco à linha anterior. A pessoa também pode encerrar a estreia sem abrir o convite.
- **Usar novo avatar** grava a escolha somente no perfil autorizado. **Manter o anterior** conclui a estreia sem substituir sua imagem. Pular o filme, manter OK pressionado ou repetir uma tentativa de carregamento não confirma a troca.

## Studio 3D

O Studio combina imagens renderizadas em 3D com composição local de camadas. Usa 12 rostos, quatro cortes por rosto, oito tons, seis cores de íris, dez armações, cinco opções de lente e seis brincos. Também permite ficar sem óculos ou brincos. Os acessórios acompanham os pontos do rosto. Há sorriso, aceno, risada e piscada, com posição e velocidade ajustáveis.

O kit clássico continua acessível. A passagem do clássico ao Studio aproxima corte, tons, touca, óculos e expressão. Os fones do kit clássico ficam de fora da coleção nova. Uma foto sem receita usa uma sugestão inicial do perfil. O app não tenta reconhecer uma pessoa pela foto.

A receita `v3` e o PNG versionado ficam no armazenamento de avatar. A textura em repouso e as reações usam o mesmo conjunto de peças. O cache respeita a geração do contexto gráfico. Em movimento reduzido, a reação pode ser vista sob demanda.

## Dados e retomada

- `src/estreia21_regra.c` guarda em `estreia-21.txt` o modo da instalação, um identificador opaco da conta e uma máscara das oito vagas. A decisão é local à TV. Excluir uma vaga retira a pendência correspondente.
- `src/estreia21_ajustes_migracao.inc` preserva a cópia anterior em `ajustes.txt.pre21` quando disponível. O lote inclui as cópias por perfil e o marcador `ajustes-escopo.txt`. Chaves desconhecidas e valores próprios dos perfis são preservados.
- `src/estreia21_ajustes.inc` mantém a edição em memória. A restauração da conta atualiza a base sem substituir uma escolha já feita nessa visita. `src/estreia21_ajustes_fila.inc` identifica as opções salvas offline por conta e perfil até a confirmação da sincronização.
- `src/avatar_store.c` prepara a imagem antes de publicar a receita. `dados_gravar_lote` vincula o registro de conclusão à publicação da receita. Em caso de falha, o par anterior continua utilizável e a pessoa pode repetir.
- `src/estreia21.c` confere a geração de identidade e a autorização antes da gravação. A tela usa o mesmo roteamento de entrada de `src/app.c` e conserva o foco ao voltar dos painéis.

## Novidades da 2.1

**Ajustes › Sobre e ajuda › Novidades da 2.1** reabre o guia. Também é possível entrar pela revisão inicial, escolher um capítulo e experimentar os controles. Ao fechar um exemplo, a apresentação retoma no ponto anterior.

Na TV e no computador, o guia **Ritmo 21** abre na capa Plateia após a primeira instalação e na capa Luz após a atualização. A pessoa decide quando começar. Os oito temas seguem o estudo *Cinema · Capítulos* e o protótipo do PDF.

**Ver novidades** inicia *Aurora*. Nos primeiros 6 s, a câmera atravessa palavras do catálogo e estrelas em direção à marca do Nuvio. O nome vem do perfil ativo. Em seguida, cada tema recebe 6 s de animação. O filme termina no mural aos 54 s. Sem TV ao vivo, o segundo tema sai do roteiro e o filme dura 48 s.

Em **Capítulos**, cada exemplo conserva três passos de 4 s. As teclas de 1 a 8 abrem esses exemplos na ordem exibida. O avanço manual e o movimento reduzido dispensam a viagem de abertura. Quem prefere o modo manual decide quando passar para a próxima etapa.

| Início em Aurora com TV ao vivo | Capítulo | O que experimentar |
| --- | --- | --- |
| 6 s | Nuvio Sense | Criar uma fileira a partir de um pedido |
| 12 s | Guia de TV e Esportes | Trocar o quadro principal no Multiview |
| 18 s | Biblioteca | Comparar origens de um mesmo filme |
| 24 s | Perfil | Revelar um cristal |
| 30 s | Ajustes | Mudar o tamanho da legenda e conferir a prévia |
| 36 s | Novo design | Explorar a cor, o foco e o brilho |
| 42 s | Assistir Juntos | Pausar e retomar uma sessão de exemplo |
| 48 s | Companion App | Controlar o filme pelo celular de demonstração |

No fim do Companion, a marca encolhe e os ícones surgem ao redor dela. Aos 53,45 s, o mural já recebe setas, OK, clique e toque. Na edição sem TV ao vivo isso acontece aos 47,45 s. A música some até o fim do filme, já sobre o mural. O app conserva os alvos de toque e o foco, inclusive quando a pessoa solta o botão depois do fim do áudio. O atalho de destaques conserva sua própria animação de entrada.

O mural filtra recursos por aparelho e dá acesso aos demais exemplos. **Concluir** devolve o controle à tela que abriu o guia. As demonstrações são locais e não gravam preferências, não iniciam um pareamento e não alteram a biblioteca.

No controle remoto, OK pausa e retoma durante o filme. Quando o mural aparece por completo, OK seleciona o primeiro destaque. Na abertura, a seta para a direita vai direto ao Sense. Durante a reprodução, esquerda e direita mudam de capítulo. Para cima abre a lista de passos e para baixo seleciona **Experimentar**. Na lista, as setas verticais escolhem o passo e as horizontais mudam de capítulo. Com o movimento reduzido, OK avança um passo por vez. O toque usa os mesmos alvos. As teclas S, A, C, E e M dão acesso a som, acessibilidade, capítulos, demonstração e mural. V alterna as quatro capas. A troca de identidade ou perfil fecha o guia. A renovação do token da mesma conta preserva a apresentação.

### Música do guia

*Órbita alta* acompanha a apresentação *Aurora* na instalação e na atualização. Sintetizadores abrem o voo e uma subida leva à marca. A batida entra com o Sense, aos 6 s. A partir dos 44 s o grave some aos poucos, e um respiro curto antecede o drop. O drop entra aos 48 s, no corte para o Companion. O golpe final acompanha a chegada do símbolo do Nuvio, aos 52 s, e ressoa até os 54 s.

A montagem usa uma gravação instrumental original feita com Eleven Music da ElevenLabs. O [plano da gravação](aurora-elevenlabs.json) descreve cada trecho. A edição encurta a gravação em emendas no primeiro tempo do compasso, equilibra o volume por trecho e acrescenta o golpe final.

A música corre a 120 BPM em 4/4, e cada cena de 6 s ocupa três compassos. Quando o perfil não tem TV ao vivo, o reprodutor salta de 12 para 18 s sem sair do compasso. Nesse roteiro, o drop chega aos 42 s, o golpe final aos 46 s e o filme termina aos 48 s.

O arquivo `aurora.wav` já contém a mixagem. O app reproduz a música localmente, sem consultar a ElevenLabs. O gerador de novas interpretações usa a configuração privada do projeto, compartilhada entre as árvores de trabalho.

*Amanhecer* acompanha a edição detalhada de 96 s, com 12 s para cada capítulo. Ela parte do tema de *Órbita alta*: a abertura, a subida e a entrada do drop vêm daquela gravação, e os outros trechos, de uma [gravação nova](amanhecer-elevenlabs.json) no mesmo tom e a 120 BPM. Cada capítulo ocupa seis compassos e cada passo de 4 s, dois. O drop entra com o Companion, aos 84 s, e o golpe final, no último passo, aos 92 s. A música começa quando a pessoa inicia o filme. A capa, o login, as demonstrações e o avanço manual ficam em silêncio. O mural não inicia música. Na chegada pelo filme, a faixa de *Aurora* termina de soar sozinha. Perder o foco pausa a apresentação. Silenciar vale até encerrar o app. A opção **Música do guia** fica na acessibilidade do relógio. A trilha não altera o volume do aparelho. É possível testar a ausência de saída com `NUVIO_GUIA_AUDIO=0`.

O app lê `aurora.wav` e `amanhecer.wav` na pasta `deploy/app/art/ritmo21` em IMA ADPCM estéreo. As duas faixas usam 48 kHz, e o leitor também aceita 24 kHz. O decodificador em `src/novidades21_audio_ima.h` valida tamanho, cabeçalhos e amostras por bloco. A saída trabalha em 48 kHz e aplica rampas durante o início, a pausa, o salto e a saída. A imagem acompanha a posição informada pela saída de áudio. Pequenas correções graduais na animação compensam diferenças de relógio sem mudar a velocidade ou a afinação da música. Sem áudio ou durante uma interrupção do driver, o guia avança pelo tempo decorrido entre quadros, inclusive a 15 fps. Ao omitir Esportes, o relógio de áudio pula o trecho equivalente da trilha, 6 s ou 12 s conforme a edição. O guia e a conquista Platina revezam o driver SDL por meio de `src/som_interface.h`. O encerramento normal da interface recolhe o fio sem esperar pelo dispositivo no quadro da saída.

### Animação e pausa

O app calcula as cenas em `src/ritmo21_aurora.inc` a partir do tempo de reprodução. O arquivo `src/gfx_aurora.inc` desenha a luz em uma textura intermediária, projeta estrelas com profundidade e calcula a marca de vidro em perspectiva. Em aparelhos com efeitos mínimos, o fundo usa 512 × 288 e o número de estrelas cai de 2.400 para 720. Se o programa gráfico não estiver disponível, o guia usa o fundo e a marca do pacote. As capas do catálogo e as imagens de fundo entram no cache temporário pouco antes de cada passagem. Os ícones do mural são lidos desde Ajustes, um por vez, e os textos dele são preparados no início do Companion. Assim um disco lento não trava o fim do filme.

Ao pausar, o tempo do filme permanece fixo. O índice, o mural e as demonstrações guardam esse ponto na pilha de navegação. Voltar restaura o quadro e espera uma nova confirmação. O tempo de cada capítulo permanece na escala de 12 s para os controles de passos e o desenho das demonstrações. A função `rtInstante` o converte para o relógio do filme curto. A TV desenha a animação em tempo real, sem carregar um arquivo de vídeo.

### Edição compacta

A versão compacta continua disponível para interfaces de toque e perfis infantis. Mantém os filtros do perfil e as pranchas B01 a B03.

Com TV ao vivo, o roteiro compacto tem 60 s e seis capítulos. São Assistir Juntos, Multiview, Diário, Conquistas, Biblioteca e coleções e Ajustes e AIOStreams. Sem TV ao vivo, o roteiro dura 52 s e omite Multiview. Os 14 exemplos locais respeitam os recursos disponíveis e não alteram a biblioteca. A apresentação usa as cenas nativas de `src/novidades21.c` e arquivos incluídos.

## Referência e pacote

| Prancha de TV no Fluxo 00 | Nó do Pencil | Captura em `tests/estreia21_shot.sh` |
| --- | --- | --- |
| D00.1 · Instalação | `frWRb` | `01-boas-vindas` |
| D00.2 · Conta conectada | `c7IXqU` | `03-conta` |
| D00.3 · Transformação | `aSxIz` | `09-transformacao` |
| D00.4 · Comparação | `R9O4xk` | `14-comparar` |
| D00.5 · Ajustes | `f7S1ph` | `16-ajustes` |
| D00.6 · Sincronização pendente | `PHkbK` | `18-pendente` |

As pranchas RITMO 21 do Fluxo 00 e as páginas 6 a 13 de *Estudo 2.1* orientam as oito cenas do guia de TV. A pasta `deploy/app/art/ritmo21` e os arquivos `src/ritmo21_*.inc` reúnem os recursos e o desenho das cenas. Os materiais e cores da abertura estão em `tools/tokens/pencil-vars.json`, `src/nv_tokens.h` e `src/estreia21_tokens.h`. As posições de foco e toque compartilham os mesmos retângulos.

O repositório contém os recursos necessários em `deploy/app/art/avatares-v2` e `deploy/app/art/estreia21`. Para regenerar a coleção a partir do material aprovado, use Node, ImageMagick 7, um compilador C, SDL2, SDL2_image e zlib.

```sh
node tools/avatares-studio.mjs /caminho/fluxo00-materiais/studio
```

O estágio de arte procura pastas citadas em `.c` e `.inc`, incluindo as medalhas do guia. Android e Tizen nativo (TPK e TPK40) usam `NUVIO_AVATAR_WEBP=1`. Os testes também verificam a conversão dos atlas para PNG com a resolução e a transparência originais.

## Como verificar

Execute na raiz do repositório. Os testes de integração criam dados fictícios temporários. Os testes gráficos exigem SDL2, SDL2_image, SDL2_ttf e uma sessão gráfica.

```sh
bash tests/fluxo00_entrada_normal.sh
bash tests/login_corrida.sh
bash tests/teclado_fluxo00.sh
bash tests/perfilsel.sh
bash tests/perfis21.sh
bash tests/estreia21_regra.sh
bash tests/estreia21_ajustes.sh
bash tests/estreia21_biblioteca.sh
bash tests/avatar_kit.sh
bash tests/avatar_store.sh
bash tests/novidades21.sh
bash tests/novidades21_audio.sh
SANITIZE=thread bash tests/novidades21_audio.sh
bash tests/companion21_app.sh
bash tests/arte_pastas_pacote.sh

saida=$(mktemp -d)
bash tests/estreia21_shot.sh "$saida/estreia"
bash tests/avatar_studio_shot.sh "$saida/studio"
bash tests/ritmo21_shot.sh "$saida/ritmo"
N21_IDIOMAS=1 bash tests/ritmo21_shot.sh "$saida/idiomas"
bash tests/novidades21_shot.sh "$saida/novidades"
N21_RETRATO=1 bash tests/novidades21_shot.sh "$saida/retrato"
```

A captura da estreia inclui falha de gravação, PIN recebido depois da abertura, pausa, movimento reduzido, ausência temporária de arte e recuperação. O teste de GIF usa imagens sintéticas horizontal e vertical quando `NUVIO_GIF621_DIR` está ausente e requer FFmpeg nessa modalidade.

Antes da distribuição, conferir no aparelho de destino a primeira instalação e a atualização sobre dados antigos. Usar uma conta de teste com dois perfis, um deles protegido. Validar controle remoto físico, suspensão e retomada, pareamento com o celular, sincronização com o serviço e fluidez da animação. As capturas locais não medem a taxa de quadros do painel da TV.
