# Como conferir o ensaio de imagem

As [versões](VERSOES.md), o [protocolo](PROTOCOLO.md), o [plano da imagem](plano-pares.json) e o [plano do controle de gesto](gesto-aplicado/plano-gesto.json) foram fixados antes da coleta. A análise usa exclusivamente Python 3 e a biblioteca padrão. Na pasta deste arquivo, execute `python3 -B conferir.py` com a verificação de asserções habilitada.

## Dados da imagem

| Arquivo | O que é possível conferir |
|---|---|
| [Pacotes](tizen-pares-pacotes.csv) | Revisões, SDKs, contagens e hashes dos dois TPKs de teste. |
| [Tentativas](tizen-pares.csv) | Um registro por tentativa, com os sinais, o formato e as durações em ms. A coluna `principal` identifica a elegibilidade individual. Uma comparação principal exige os dois membros do par. |
| [Pares](tizen-pares-contrastes.csv) | Diferenças e limites de I menos R por par. |
| [Comparação](tizen-pares-resumo.csv) | Medianas por braço e mediana das diferenças pareadas I − R. A mediana da diferença não precisa coincidir com a diferença das medianas. |
| [Duração por trecho](tizen-pares-etapas.csv) | Médias em uma amostra fixa com todos os marcos disponíveis nos dois braços do par. A linha de OK até imagem é o total, as demais repartem esse intervalo. |
| [Gesto](tizen-pares-ok.csv) | Duração do injetor, da fila SDL e a aplicada ao botão, além das ações e das falhas. |
| [Injetor](tizen-pares-injetor.csv) | Retorno virtual do QEMU nas duas direções, em microssegundos relativos ao primeiro pressionar. |
| [Eventos de OK](tizen-pares-eventos.csv) | Registros da aplicação acumulados em memória até o pedido ou o limite de espera. Os relógios são relativos à primeira marca em cada tentativa. |
| [Marcos](tizen-pares-marcos.csv) | Tempo no convidado, em microssegundos relativos ao registro de abertura da ficha. O campo `chegada_ms` é o instante de recepção no PC em relação ao envio do OK. Os valores de `a` e `b` são específicos de cada evento. |
| [Sincronização](tizen-pares-sync.csv) | Trocas completas entre o convidado e o PC, em microssegundos. Os campos g usam a ficha como origem e h usam o envio do OK. |
| [Capturas](tizen-pares-capturas.csv) | Início e fim de cada leitura da tela em relação ao envio, com resolução efetiva da saída, acertos de cor e pontos escuros. |
| [Movimento](tizen-pares-movimento.csv) | Quantidades de pixels alterados e SHA-256 dos dois quadros de confirmação já reduzidos a 800 × 450. |

O verificador reconstitui a primeira imagem a partir das amostras, calcula os limites de sincronização, confere a consistência dos registros, aplica os critérios e refaz as medianas. Os arquivos locais possuem as medidas extraídas das capturas. Para proteger a sessão e conter o tamanho da entrega, não há imagens, dados pessoais da máquina, TPKs ou código da aplicação. Os pixels e os carimbos internos são observações de origem. Os valores de cor e movimento não podem ser recalculados a partir dos hashes.

## Somar os trechos

Os tempos entre dois eventos no arquivo de tentativas, como `play_escolha_ms`, vêm da subtração direta no relógio do convidado. Para somar trechos com uma captura do PC, a tabela de etapas usa os pontos médios de cada marco já alinhado ao PC. Em uma mesma amostra de pares completos, a média de I − R em cada trecho soma a diferença média total, salvo arredondamento. A soma das medianas não tem essa propriedade. A série de preparo usa os dois marcos de PrepareAsync e a imagem. A série detalhada inclui também a solicitação, a seleção, o início e o relógio. Essas séries podem ter tamanhos diferentes quando falta sincronização para um marco. Entre dois marcos muito próximos, a incerteza de sincronização pode exceder a duração do trecho. A coluna `perfil_observado` permite conferir a publicação antecipada da primeira oferta e, em L, a demora de pelo menos 3.999 ms da segunda resposta. A tolerância de 1 ms considera a diferença de resolução entre os registros. O marco de publicação pode estar antes da primeira troca de sincronização. Nesse caso o tempo de publicação alinhado ao PC fica em branco. A duração no mesmo relógio do aplicativo continua disponível.

## Leitura dos marcos

- `ok_imagem` começa imediatamente antes de escrever o comando de OK no monitor do emulador. O par de eventos QEMU mede a duração real dessa tecla virtual. O teclado de uma TV física pode se comportar de outra forma.
- `prepare` é a chamada de `PrepareAsync` e `prepared` o retorno de sua espera. `start` e `started` correspondem à chamada e ao retorno de `Start`. Os quatro marcos guardam a fração de milissegundo em `a`. A marca `firstclock` é a primeira posição positiva após o início, com `a` em ms. O valor `b` desses cinco eventos é a defasagem até emitir o registro. Para medir os marcos do player, a análise usa a hora do evento no convidado, calibrada pelas trocas locais. O envio de `prepare` ocorre depois do retorno da espera. Em caso de exceção antes desse retorno, esse marco pode faltar.
- A marca `pedido` é a leitura do registro em memória imediatamente depois de acionar o temporizador da segunda origem. O envio de `play` ocorre em seguida e pode sofrer atraso se a thread for interrompida entre as duas instruções. O campo `pedido_play_ms` expõe essa diferença. A coluna `espera_oferta_2_ms` usa o evento em memória. Essa conferência suplementar não muda os critérios de inclusão.
- Para `profile`, `a` vale 22 em E e 23 em L. Em `ranks`, a posição zero indica a fonte prioritária. `settings` informa os modos manual e primeira fonte. `policy` registra a recuperação e o prazo. `offer` é a resposta preparada pela origem local. `published` marca a inclusão das fontes no catálogo e `chosen` a seleção. `media_source` identifica o provedor cujo vídeo recebeu uma requisição de leitura iniciando no primeiro byte e ultrapassando 60 kB. Em E a resposta pode anteceder a ação, por isso o intervalo `play_oferta_ms` pode ser negativo.
- `decision` registra a consulta do aplicativo a `addons_busca_parcial()` e a contagem `stream_n()`. As colunas `busca_parcial` e `itens_decisao` são esses dois valores. O tempo da escolha até a publicação da segunda fonte é positivo quando o aplicativo escolheu antes da conclusão dessa publicação.
- A leitura de `size`, `rate` e `codec` registra a dimensão e a cadência informadas pelo player, o codec de vídeo e a combinação de canais e codec de áudio. A fonte esperada tem os mesmos bytes em ambos os provedores. A saída 1080p não mede fidelidade de exibição em uma TV 4K. Movimento amostrado não mede fluidez ao longo de um filme, e áudio silencioso não verifica sincronismo labial.

## Controle de gesto em I

Os [12 resultados do botão](gesto-aplicado/tizen-gesto-ok.csv), os [eventos](gesto-aplicado/tizen-gesto-eventos.csv) e o [injetor](gesto-aplicado/tizen-gesto-injetor.csv) ficam fora das medianas de imagem. Cada resultado tem a duração que seria considerada antes da correção, a duração efetiva e o pedido real. Comparar essas duas durações no mesmo evento permite separar o efeito da fila de diferenças nas condições entre baterias. O limite é 700 ms.
