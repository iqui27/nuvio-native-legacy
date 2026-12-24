# Fluxo 07 · Social, movimento e celebrações

O [mapa de capturas](../../tests/fluxo07_visual.tsv) relaciona cada quadro a uma cena do aplicativo, ao identificador do Pencil, ao material, ao idioma e ao foco. A [auditoria de UX](FLUXO07-AUDITORIA-UX-MOTION.md) registra o ponto de partida do fluxo.

| Lote | Escopo | Pares por plataforma |
| --- | --- | ---: |
| 3 | S-01 a S-38 em Vidro e Sólido | 76 |
| 5 | T-01 (6), T7 (12), T8 (16), T9 (11), T10 (12), T11 (11) e T-04 (41) | 109 |
| 6 | A-01 a A-12 em Vidro e Sólido | 24 |
| **Total** | **200 referências visuais distintas** | **209** |

Nove cenas de A usam o mesmo desenho nos dois materiais. A-01, A-10 e A-11 têm desenhos específicos para Sólido. As imagens de fronteira, os roteiros e os contratos escritos ficam fora dessa soma. As 142 comparações dos lotes 1, 2 e 4 têm inventário próprio.

As 11 poses de T11 (linha do lote 5) valem para o fundo Filmes, o único que ainda abre a grade G-08. As pranchas originais partem da fila de 184 px com o botão no centro. O ponto de partida vigente é a fila de 224 px do Fluxo 00, com Gerenciar à direita. O destino não mudou.

## Controle e privacidade

- **Travas**. S-01 a S-05 e S-32/33 separam as pessoas desta TV dos amigos de outra casa. A pergunta conserva a origem e um único foco. O PIN e o prazo efetivo dependem da autorização do serviço. Uma licença ainda ausente mantém a espera.
- **Pessoas**. S-06 a S-14 e S-34 distinguem a publicação do apelido, o alcance do feed e os ajustes de Recentes. Editar o apelido de um perfil privado mantém a privacidade. O OK principal abre o amigo. A ação lateral permite bloquear. A confirmação exige dois OK sobre a mesma pessoa em até 7 s e é cancelada ao voltar ou mudar de alvo. A navegação alcança os 40 contatos mesmo quando há sugestões ou pedidos.
- **API de Amigos**. O cartão usa `contatoId` apenas com vínculo confirmado. O atalho admite contatos fora dos 16 rostos do feed. A lista privada usa `criado` quando a data existe. O cliente aceita a ausência dos dois campos em servidores anteriores. As alterações de servidor seguem no [PR #1320](https://github.com/iqui27/nuvio-native-legacy/pull/1320).
- **Celulares**. S-15 a S-23 e S-38 associam o código e o pedido à sessão. Expiração, recusa e troca de código invalidam a confirmação antiga. Voltar da confirmação devolve o controle à lista.
- **Grupo e Juntos**. S-24 a S-31 e S-35 a S-37 preservam a origem em Salvos ou Juntos e a identidade do grupo. A resposta atrasada de uma operação antiga perde o direito de trocar a seleção.

## Como ler o movimento

Os contratos vigentes são `U6bQz` (T-01), `UjBNO` (T-02), `bzr8l` (T-03), `JQG5w` (T-04, revisão 3) e `jxRZa` (A-13). T4 é a pergunta do Diário em T-02. T-04 é a espera da trava. As anotações `eDbZg` e `b9s0i` explicam o desenho e ficam fora da contagem de telas.

| Percurso | O que observar no controle e no vídeo |
| --- | --- |
| T-01 · Porta do Hub | Expansão em 500 ms. A direção recebida antes de a página aparecer fica guardada. OK antes de 300 ms é descartado. Voltar inverte do valor visual corrente. |
| T1 a T3 · Folha, segmento e detalhe | Folha abre em 320 ms com `cubic-bezier(.16,1,.3,1)` e fecha em 180 ms com `cubic-bezier(.4,0,1,1)`. O segmento desliza em 320 ms. O detalhe cresce a partir do cartão ou herói em 500 ms. |
| T4 · Diário | Na TV, abrir o aviso expande a Ilha para 840 × 324, com topo em 31 e borda direita em 1872. Guardar recebe foco em 320 ms ou em 120 ms no modo reduzido. Um OK iniciado antes do marco continua inválido ao soltar. Voltar escolhe Agora não. O prazo de 15 s pausa quando a Ilha fica coberta. |
| T5 e T6 · Aviso e PIN | O aviso pós-créditos não rouba o controle. O erro do PIN limpa os pontos e oscila por 400 ms. O modo reduzido dispensa a oscilação. |
| T7 e T8 · Busca e celular | A troca do conteúdo e do foco ocorre no ponto de menor opacidade. A ação de confirmar sempre confere a validade do pedido atual, mesmo durante a animação. |
| T9 e T10 · Hub e Diário | Na primeira carga sem dados, o esqueleto aguarda 200 ms. Uma atualização com dados preserva o conteúdo. No mural, a direção move o foco no mesmo quadro. O editorial acompanha a seleção e a troca de página. |
| T11 · Gerenciar | Vale na TV com o fundo Filmes e até sete perfis. Nos outros fundos, Gerenciar abre o modal do Fluxo 00 sobre a fila e T11 não ocorre. Com a conta em 8/8 e o fundo Filmes, a grade abre sem T11. A fila de 224 px (centro em y456) vira a grade de 184 px (y468) em 320 ms. Com quatro perfis e Adicionar, Ana vai de x300 a x546. O nome passa de 30 para 22 px, e o selo de PIN, o selo infantil e a foto acompanham a mesma curva, sem salto no primeiro nem no último quadro. O modo reduzido troca a geometria de uma vez, no ponto de opacidade zero. A seleção acompanha a identidade do perfil, inclusive na volta. |
| T-04 · Trava | Entrada pelo Diário ou por J-05. A camada de espera, a confirmação e o PIN separam as ações da origem. Os PNGs `YziKg` e `NqvXE` preservam a transparência da camada. |

### Decisões de comparação

- **Destino de T-01**. Os quadros de transição originais ainda mostram a grade antiga do Diário. O destino vigente segue o D-01 aprovado, `q6XOT` em Vidro e `sQIEU` em Sólido. Conferir a posição do herói e a fileira de ações em y836. Conservar as comparações com os desenhos originais para expor a diferença.
- **Texto e dados**. S-10 descreve o alcance do feed para evitar que a pessoa confunda privacidade com a busca de perfis. T-04 usa o idioma da cena, o prazo autorizado e a arte do título. A busca usa cartazes do catálogo. Os números de atividade vêm dos dados sintéticos.
- **Medição**. Examinar o quadro inteiro e o detalhe em escala 1∶1. Conferir foco, texto, posição, recorte e material nos dois modos. A diferença média de cor e a similaridade estrutural ajudam a localizar regiões que exigem leitura. Nenhuma métrica isolada aprova a tela.

## Adendo A

A conquista pode vir dos créditos, do limiar de visto, da saída do player ou da atualização da filmografia. Repetir a posição, avançar para o próximo título ou importar o histórico preserva a deduplicação. A fila trata a prioridade da Platina e a agregação de avisos. A gravação de “avisado” depende da apresentação.

| Nível | Superfície | Durações em segundos, por raridade Comum / Rara / Lendária |
| --- | --- | --- |
| Comum | Ilha | 4 / 5 / 6 |
| Alto | Centro, até 48 partículas | 5 / 6 / 7 |
| Platina | Tela cheia, até 128 partículas | 7 / 8 / 9 |

O registro de A-13 inclui tempo, entrada, nível, partículas, escurecimento, ganho e chamadas de desenho. R08 e R09 conferem a fila antes do primeiro quadro. Os demais onze roteiros geram vídeos nos modos normal, reduzido e com efeitos mínimos. Só Platina tem sinal sonoro. O filme atenua 12 dB durante a celebração. O teste de áudio mede o PCM e o retorno ao volume inicial. A filmografia sem vídeo usa o volume da interface.

## Reprodução isolada

Usar Python 3, compilador C, SDL2, SDL2_image, SDL2_ttf, zlib e FFmpeg com libx264 e ffprobe. No Linux, instalar também pkg-config, EGL/GLES2, Xvfb e xauth. No macOS, o executor usa OpenGL e respeita `HOMEBREW_PREFIX`. Aponte `NV_F07_ARTE` para a pasta de testes que contém `f01/` com as artes licenciadas. Defina `SSD` como uma pasta de trabalho gravável e exclusiva no disco externo. Execute na raiz do projeto.

```sh
: "${SSD:?Defina a pasta de trabalho no SSD}"
: "${NV_F07_ARTE:?Defina a pasta que contém f01}"
export NV_F07_ARTE
export TMPDIR="$SSD/tmp" XDG_CACHE_HOME="$SSD/cache" PYTHONDONTWRITEBYTECODE=1
mkdir -p "$TMPDIR" "$XDG_CACHE_HOME"
saida=$(mktemp -d "$SSD/fluxo07.XXXXXX")
python3 -B tests/fluxo07_visual.py --jobs 2 --video --keep-binaries \
  --cache "$SSD/objetos" --out "$saida"
python3 -B tests/fluxo07_visual.py --verify --video --out "$saida"
bash tests/f07_platina_som.sh
bash tests/f07_rotas_sociais.sh
```

Para repetir uma área, use a mesma opção `--suite` nas duas chamadas com uma saída nova. Cada suíte usa um perfil temporário e salva o hash do executável, o registro de foco e `SHA256SUMS`. As capturas têm 1920 × 1080 com texto e interface a 100%. A matriz distingue o tempo da pose de um estado sem instante fixo (`-`).

O conjunto completo exige 157 vídeos H.264 e 23.423 quadros por plataforma. Cada TSV registra tempo da cena em ms, coleta monotônica em µs, entrada e foco. A verificação confere o roteiro, os tempos de apresentação e os hashes. Os vídeos registram imagem. O áudio tem prova separada. **60 Hz é a cadência programada da cena.** A taxa de quadros das TVs exige medição própria com cache frio e quente, no primeiro pai e no candidato.

A revisão local pode ser reproduzida antes da integração. A prova de integração e as medições físicas na LG C9 e na TCL permanecem condições de merge.
