# Retomar a mesma faixa quando a ordem muda

A revisão `248038363` manteve o mesmo áudio e a mesma legenda em **28 dos 29 controles
distinguíveis**. As duas referências mantiveram 15. Considerando também os cinco controles
de ordem e metadados insuficientes, a contagem passa de 15/34 para 28/34. É uma matriz
deliberada de casos difíceis. As contagens não estimam a frequência das falhas no catálogo.

## Resultados por revisão

Cada célula conta **divergências** em 29 controles com identidade distinguível. As duas
colunas usam as mesmas mídias e as mesmas escolhas iniciais.

| Revisão | Rótulo de `faixasmkv_aplicar` | Rótulo de `nativeFaixa` | Mudança observada |
|---|---:|---:|---|
| `9d62925c3` | 14 | 14 | Referência inicial |
| `109b50a74` | 14 | 14 | Mesmas escolhas da referência inicial |
| `6783237cc` | 11 | 12 | A memória acompanha o nome da faixa reordenada quando ele cabe inteiro |
| `ed92eb1ae` | 9 | 10 | Nos três controles automáticos com comentário primeiro, a principal volta a vencer |
| `122195f46` | 9 | 9 | O rótulo de 49 bytes do comentário sobrevive à releitura do perfil |
| `248038363` | 1 | 1 | Oito retomadas voltam a distinguir legenda completa, forçada e SDH |

[Escolhas pelo MKV](escolhas.csv) e [escolhas pelo adaptador C do Android](escolhas_android.csv)
mostram abertura e retorno. Em `pt20@3 forcada@1`, os números após `@` são índices locais
a partir de zero. O acerto depende dos sinais e textos, mesmo que os índices mudem.
Em `[47/49]`, o perfil devolveu 47 dos 49 bytes do rótulo original.

- Em `mem_principal` e `mem_comentario`, as duas faixas são AC-3 estéreo em português.
  Os rótulos de MKV têm 29 e 41 bytes. Com o codec no adaptador Android, têm 37 e 49.
  Na revisão final as escolhas manuais seguem a principal de 2 para 3 e o comentário de 3 para 2.
  Um perfil antigo pode ter só 47 bytes. Esse prefixo não comprova sozinho a identidade.
- `ep_principal` avança ao episódio seguinte com o mesmo `bingeGroup` sintético.
  A referência mantinha o número incorreto, e já acertava se apenas o grupo mudasse.
  Com a correção a principal volta nos dois grupos.
- Sem lembrança, `auto_base_comentario` conserva a principal 5.1 e `auto_dupla` conserva
  a principal 2.0 quando só existem dois áudios estéreo. **`auto_comentario` ainda diverge**.
  Começa em 2.0 e volta na primeira principal apta, 5.1. O alvo 2.0 original foi mantido.
- Os dois casos `ordem` trocam 5.1 por 2.0 quando a primeira principal muda. O modo noite
  com preferência por estéreo conserva 2.0, e a memória manual de 5.1 tem precedência.
  Simulamos `MN_CAP_ESTEREO` e `MN_CAP_PROCESSA`. Todas as faixas AC-3 são elegíveis.
  A contagem de canais da faixa não comprova a capacidade da saída do aparelho.
- Nos dois casos `sem_pista`, duas faixas de áudio têm o mesmo nome, idioma, canais e codec,
  ou as legendas não têm nomes nem marcadores. No caso `parcial` (`flags_memoria`),
  a completa não tem nome nem marcador e o perfil salva o tipo vazio. A retomada segue
  o número antigo e cai na forçada. Só o nome já basta em `nomes_memoria`, e só o
  marcador de forçada basta em `flags_forcada`.

## O que foi medido

O FFmpeg gera quatro segundos de teste, com 96 quadros H.264 a 24 fps em 320 × 180.
O áudio tem sinais senoidais sem música em AC-3 a 48 kHz e 448 kb/s. O canal frontal
esquerdo identifica português 5.1 (400 Hz), inglês 5.1 (760 Hz), português 2.0 (1080 Hz)
e comentário 2.0 (1360 Hz). Os demais canais sobem 40 Hz por posição, exceto o LFE
de 64 Hz. Há quatro legendas SubRip com marcadores próprios entre 0,5–1,5 s e 2,5–3,5 s.

São 17 MKVs, com 16 remultiplexações por cópia. O verificador compara SHA-256 do conteúdo
de cada pacote, PTS, DTS, duração, tamanho e flags, além do PCM s16le completo.
Confira as [assinaturas de referência](amostras.csv). Janelas de 250 ms em 1 e 3 s
verificam todos os canais com tolerância de 4 Hz. Cinco testes negativos detectam alteração de DTS,
pacote de áudio, texto, disposição dos canais e silêncio no canal direito só na segunda janela.

A bancada chama `mkv_faixas_do_trecho`, `faixasmkv_aplicar`, `audioesc_escolher`,
`escolherAudioLembrando`, `faixas_escolher_embutida` e `legendaAutomatica` da revisão.
O modo `--android` reaplica aos metadados do MKV a função C `nativeFaixa` da mesma revisão,
com strings de entrada ASCII, MIME e bits de forçada e SDH fornecidos pela bancada.
A preferência de legenda é português, com forçada automática habilitada. Sem escolha
manual o perfil fica vazio. Para testar escolhas prévias, o roteiro as grava, troca o perfil
e o reabre para reler os dados serializados. Cada cenário começa em outro processo.

O vídeo ativo, o armazenamento e o catálogo são dublês de `tests/legmemoria.c`. A lista
já chega completa. O ensaio não executa Kotlin, Media3, busca temporal no player, IA, addons,
DSP nem saída física. Os instantes de 1 e 3 s pertencem à mídia de controle.
O aparelho ainda precisa expor os nomes, índices, idiomas, canais e tipos corretos.
A validação de uma sonda tardia fica em `tests/legmem_ordem.c`.

## Reprodução em pasta privada

Para conferir apenas as séries publicadas, use `python3 -B conferir.py` nesta pasta.
O roteiro identifica as trilhas pelos índices em cada ordem do arquivo, confere os
hashes e recalcula os acertos. Não requer compilador, rede ou FFmpeg.

No repositório, dentro de `tools/play-lab/faixas`, exporte somente os fontes selecionados
por commit, sem histórico. As duas referências já estão em `preparar.py`.

```bash
set -eu
umask 077
lote=$(mktemp -d)
cp bancada.c rotulo_android.h compilar.sh gerar.py verificar.py comparar.py test_verificar.py "$lote/"
python3 -B preparar.py \
  6783237cc6ae8c1358ecc71f249c226824eddb24 \
  ed92eb1ae9ba314bb229f02a96d41d843531fd49 \
  122195f4684f8f15b06603fc74b8eb582e7cfdc9 \
  2480383638907a524b4bc88e212a4e1c0ae16f39 > "$lote/fontes.tar"
```

Use apenas esse lote em uma pasta vazia de modo 0700 na máquina de teste Linux.
A execução utilizou Bash, GCC 15.2, binutils, pkg-config, cabeçalhos SDL2 2.32.10,
Python 3.14.4, FFmpeg e ffprobe 8.0.1 com libx264. A geração recusa arquivos existentes.

```bash
set -eu
umask 077
ulimit -c 0
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
tar --no-same-owner --no-same-permissions -xf fontes.tar
versoes=(base nova r6783237cc red92eb1ae r122195f46 r248038363)
bash compilar.sh "${versoes[@]}"
bash compilar.sh --android "${versoes[@]}"
nice -n 19 python3 -B gerar.py
nice -n 19 python3 -B -m unittest -v test_verificar
nice -n 19 python3 -B comparar.py "${versoes[@]}"
nice -n 19 python3 -B comparar.py --android "${versoes[@]}"
```

Os três CSVs ficam em `amostras/`. A execução padrão registra divergências.
Com `--exigir`, qualquer divergência na classe `distinta` da última revisão gera
saída de erro. Neste conjunto, isso inclui `auto_comentario`. Para testar outro commit,
acrescente o hash completo a `preparar.py` e `r` seguido dos primeiros nove dígitos
à lista `versoes`.
