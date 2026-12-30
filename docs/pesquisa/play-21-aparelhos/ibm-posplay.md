# Episódios, retomada e troca de fonte no código nativo

> Os dados brutos e os roteiros de medição citados aqui não estão mais na árvore. Eles ficaram na revisão [`eea5d48bc`](https://github.com/iqui27/nuvio-native-legacy/tree/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos), de onde os comandos que dependem deles devem ser executados.

Na revisão `d27c0d818bc57520dafe393275e2e6d07172dd10`, **7 de 7 suítes complementares passaram** no Linux ARM64. Somam sete comandos adicionais aos [44 contratos já validados](ibm-contratos.md). A contagem é por roteiro. O teste de recuo repete o fluxo básico do cartão antes de verificar outros casos. [Comandos, resultados e duração de cada suíte](https://github.com/iqui27/nuvio-native-legacy/blob/eea5d48bca8baf68fa94004bad740aea2372e6c1/docs/pesquisa/play-21-aparelhos/ibm-posplay.csv).

| Comando | Verificação |
| --- | --- |
| `bash tests/posplay.sh` | A legenda acompanha o cartão do próximo episódio. O comando chega ao roteador uma vez. O cartão respeita a decisão de permanecer nos créditos. |
| `bash tests/posplay_recuo.sh` | Recuo, contagem configurável, avanço manual e troca de título. A contagem começa com o cartão e respeita o avanço automático desligado. |
| `bash tests/posplay_router675.sh` | O pedido sobrevive a uma troca de índice no catálogo. Uma mudança de geração, reprodução, tipo ou identificação cancela o pedido antigo. |
| `bash tests/video_pausa_lg.sh` | O caminho nativo do webOS usa barramento simulado. Exercita confirmações de pausa, ciclo de vida, falha na inscrição, descarte de eventos atrasados e nova tentativa de restaurar a posição após recarregar. |
| `bash tests/player_fonte_duracao.sh` | O teste de duração incompatível não pede outra fonte aos 7.999 ms. Aos 8.000 ms pede uma única troca, salvo confirmação prévia da fonte ou de suas partes. Uma duração tardia pode gerar apenas o aviso. |
| `bash tests/player_retido.sh` | O retorno compatível com retenção e pausa confirmada usa uma só carga no total, sem parada nem busca extra. Conta, perfil, episódio ou recurso incompatível impedem esse reaproveitamento. Com prazo de 120 s, o teste preserva o vídeo aos 119 s e o libera aos 120 s. A configuração padrão solta o vídeo e guarda a fonte. |
| `bash tests/player_eof_episodios.sh` | O roteiro delega a `tests/player_visto_trailer.sh` o ensaio de fim de episódio. Inclui resposta tardia ou vazia, prazo vencido, recuo, salto, temporada zero e saída com avanço automático desligado. |

## Reprodução

Use o ambiente Linux ARM64 isolado descrito no [roteiro de contratos](ibm-contratos.md). Inclua EGL 1.5, GLES 3.2, OpenGL, zlib 1.3.1 e `pkg-config`. A compilação de cada caso reúne os arquivos `src/*.c` e `src/dts/*.c` com as exclusões do próprio roteiro. O pacote de 1.706 arquivos contém as 632 unidades C de produção usadas pelo conjunto, seus cabeçalhos, os testes e suas dependências.

Os prazos de 8 s e de 120 s vêm de relógios simulados. Cada suíte rodou em sequência com até dois processos de compilação. O limite individual foi de 1.150 s. Medimos o comando inteiro com o relógio monotônico. Os tempos incluem compilação, vínculo, esperas de teste e eventuais acertos no cache descartável do ccache 4.12.3. Um teste que aproveita os objetos anteriores pode terminar muito mais cedo. Estes tempos não medem a demora entre o clique e a primeira imagem.

Os roteiros `posplay.sh`, `posplay_recuo.sh` e `video_pausa_lg.sh` já selecionam Linux diretamente. Para os outros, a bancada interceptou `cc` em Bash e acrescentou a seleção do desktop Linux. Trocou a opção do framework da Apple quando presente, preservando as substituições de funções e os casos originais. A versão curta abaixo permite repetir esses quatro ensaios sem cache, com o mesmo conjunto de bibliotecas. Rode as três suítes que selecionam o Linux antes de definir a função abaixo. Depois execute os outros quatro comandos da tabela em uma sessão Bash com essa função exportada, sempre na raiz da árvore isolada e sem ativar os sanitizadores.

```bash
cc() {
  local -a args=() cflags libs
  local link=1 framework=0
  read -ra cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -ra libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  while (( $# )); do
    case "$1" in
      -framework)
        [[ "$2" = OpenGL ]] || return 2
        args+=(-lGLESv2 -lEGL -ldl -pthread -lm)
        framework=1
        shift 2
        continue ;;
      -c) link=0 ;;
    esac
    args+=("$1")
    shift
  done
  if (( link && !framework )); then args+=("${libs[@]}" -ldl -pthread -lm); fi
  command gcc -DNV_LINUX_DESKTOP "${cflags[@]}" "${args[@]}"
}
export -f cc
```

O teste do fim de episódio reutiliza as simulações de vídeo de `tests/player_visto_trailer.c` e chama sua própria sequência de verificações. O SHA-256 verificado na chegada do pacote foi `cae7193e7e71c71deb4fd0ae3ccf72369320ae7f61f033aea9f0739eec06d48f`. As fontes e as asserções C permanecem as da revisão acima. A execução usou uma interface de rede local isolada, dados sintéticos e dublês para os componentes do aparelho. O resultado não mede a TV, o bitrate ou a saída de áudio.
