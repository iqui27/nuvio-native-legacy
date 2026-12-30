# A legenda sem nome e a forçada

**Decisão de laboratório — manter K.** A presença de uma única legenda comum ao lado da
forçada permite adivinhar o papel mais provável da faixa. Não permite recuperar com segurança
a identidade que a pessoa escolheu. O protótipo fica isolado em [oposicao.patch](oposicao.patch).
Não há mudança nos fontes do aplicativo nem na preferência de áudio.

## A contraprova

O áudio está em inglês. A pessoa escolhe manualmente a primeira legenda em português
sem título nem marcadores. Há exatamente uma outra marcada como forçada. Na segunda
variante há também uma PT marcada como SDH. Abertura e retorno usam o mesmo título
de teste. Os índices abaixo começam em zero.

| PT disponíveis | Manipulação no retorno | Alvo pelos pacotes | K | Protótipo |
|---|---|---:|---|---|
| Comum + forçada | As duas trocam de posição | 1 | Forçada 0 | Inteira 1 |
| Comum + forçada | Só os marcadores trocam | 0 | Inteira 0 | Forçada 1 |
| Comum + forçada + SDH | As três giram | 2 | Forçada 0 | Inteira 2 |
| Comum + forçada + SDH | Só os marcadores giram | 0 | Inteira 0 | SDH 2 |

Em cada par de linhas, o código recebe os mesmos números locais, idiomas, rótulos, tipos
e codecs, e as duas cópias diferem no conteúdo das legendas. A operação sem mover pacotes
simula uma reclassificação inconsistente. Os papéis na tabela vêm dos marcadores sintéticos
e dos hashes dos pacotes originais. Não são inferidos das novas flags. O objetivo do
controle é expor a dependência da exatidão dos metadados. Ele não mede a prevalência
de arquivos assim.

A [prova](contraprovas.py) verifica com ffprobe a identidade de cada sequência de
pacotes, incluindo SHA-256, PTS, DTS, duração, tamanho e flags de pacote. Verifica que
o vídeo e os quatro áudios permanecem intocados, que os metadados de legenda das duas
saídas coincidem e que os dois adaptadores C recebem os mesmos vetores impressos.
[Resultados completos](provas/contraprovas.csv) para a projeção MKV e a de
`nativeFaixa`. Não houve execução de Kotlin, player de TV, saída de som ou renderização de legenda.

## Alcance da tentativa

Base K `4dfdf63fb9905c58faaaee0507b4934dda975091`. A única diferença testada em
`src/faixas.c` está no patch. Novas escolhas manuais gravam em `LegMem.id` um marcador
de oposição com o tipo da parcial, total de faixas e máscara dos números do mesmo idioma
entre 0 e 63. Por exemplo, `o1.4.7` representa uma forçada, quatro legendas, com
três números do mesmo idioma, 0, 1 e 2. A memória não vira uma declaração de legenda
completa. Continua separada de `c`, `f` e da memória antiga vazia.

Para mudar a faixa, o número anterior precisa conter a parcial. A lista deve conservar
a mesma estrutura, com exatamente uma comum sem nome, uma parcial explícita e no máximo
uma SDH diferenciada. O protótipo exige a mesma etiqueta de idioma, rótulo gerado pelo
app, indicação de faixa MKV, índice nativo e tipo de mídia compatível. Rejeita
nomes adicionais, suspeita de truncamento e listas ambíguas. Espera a sonda pendente
até o limite existente, sem gravar decisões da automação.

- Na matriz original de 34 casos a única alteração em ambos os adaptadores foi
  `flags_memoria`. Voltou à inteira 2. Consulte [MKV](provas/amostras/escolhas.csv)
  e [Android C](provas/amostras/escolhas_android.csv). A escolha da primeira principal
  em `auto_comentario` continua exatamente como em K.
- A [matriz de controles](provas/matriz.csv) reproduziu as previsões em 61 casos
  do desktop e 62 em cada configuração de webOS e TPK. Os ramos C são exercitados
  com dublês do player. O protótipo mudou 14 índices por configuração. A tabela
  inclui dupla em ambas as ordens, trio, forçada intencional, SDH, região,
  perfil, lista incompleta, operação tardia, desligamento, intervenção manual e
  reabertura. Os 185 cenários são comparações por configuração, sem inferência
  estatística ou afirmação de segurança da heurística.
- A suíte `tests/legmem_ordem.sh` existente passou em 35/35 no desktop e 37/37
  em cada configuração de webOS e TPK. Os cinco testes negativos das mídias passaram.
- O experimento não justifica mudar o comportamento de usuários antigos. Uma
  futura solução para o mesmo arquivo poderia usar uma identidade persistente
  da faixa, se comprovadamente conservada de uma versão para outra. Entre episódios,
  nem número nem papel provam a identidade. Nesse caso convém tratar uma preferência
  de papel e uma identificação de faixa como informações diferentes.

## Reproduzir fora de um checkout

Dentro de uma cópia privada desta pasta, exporte a referência K com
`python3 -B exportar-k.py /caminho/do/repositorio >fontes.tar`. O exportador
confere a versão da ferramenta de preparação e copia só as fontes e testes
selecionados. Preserve o diretório `provas`.

No host Linux de teste, em pasta descartável 0700 com essa cópia e o tar, rode
`nice -n 19 bash executar.sh`. Para restringir a um núcleo autorizado, use
`taskset -c N` antes de `nice`. Requer Bash, GCC, binutils, patch, tar GNU, pkg-config,
cabeçalhos de SDL2, Python 3 e FFmpeg/ffprobe com libx264 e AC-3. A execução usa
arquivos sintéticos locais. O último passo compara os CSVs com os desta pasta.
O script agrupa os comandos executados em etapas no laboratório.
