# Próximo episódio com 4K na lista de preparo

Em 30/12/2026, a revisão `f5375ecad11ea871f39aeb13e4f318201354b604` passou nos **648 casos** na IBM AArch64. Repetimos a mesma matriz com AddressSanitizer e UndefinedBehaviorSanitizer, sem erro. São 648 casos distintos.

**Controle negativo.** O mesmo teste, trocando apenas [streams.c](../../../../src/streams.c) pelo da revisão `875ebc599a4586fcaf3d54696126b4ab8662ed0f`, falhou no primeiro caso. A geração da lista em exibição ficou em 1, mas a revisão passou de 3 para 4. A confirmação do cache do episódio seguinte invalidava a varredura da lista atual. A correção separou a atualização da cópia privada. A confirmação de um item **instalado** continua alterando a revisão e recusa respostas de outra geração ou sessão de perfil.

## O que foi verificado

O [ensaio](../../../../tests/play_next_preparo_4k.c) usa `fontepref_tocando`, `stream_preparo_criar_alvo` e `stream_preparo_resolver` reais. A é o episódio 1 em 2160p no grupo G. B é o episódio 2 em 1080p no mesmo grupo. C é o episódio 2 em 2160p no grupo H. No caso básico os três são da mesma instalação, com áudio em português, MKV, HEVC e SDR. O preparo elege C na primeira consulta, inclusive quando a lista do próximo episódio contém A.

| Resultado por execução | Casos |
|---|---:|
| Entrega em 2160p | 104 |
| Entrega em 1080p, por regra, preferência ou incompatibilidade | 510 |
| Perfil invalidado antes de consultar | 16 |
| Cancelamento durante a consulta | 16 |
| Apenas o episódio anterior disponível | 2 |

As 614 entregas consumiram uma consulta inicial cada. Somadas as 16 canceladas, foram 630 consultas. O teste pediu 16 renovações separadamente e confirmou que renovar um índice diferente da vencedora não gera consulta. Nem a resolução nem a renovação alteraram os dados, a geração, a revisão, as exclusões ou a preferência da lista instalada.

Variamos a ordem de A/B/C, a presença de A e C, a recuperação automática, memória manual e automática, limite de resolução, ordem do add-on, seleção explícita e modo manual. Há controles de edição, idioma, legenda, Dolby Vision, HDR, Atmos, codec, arquivo sem comprovação, episódio, temporada, título, filtro, instalação, índice de pacote, cache e rotas HTTPS e hash. Nos casos incompatíveis, B permanece disponível.

## Reprodução

Usar Linux com Bash, GCC, pkg-config e cabeçalhos SDL2. Na IBM usamos um núcleo com `nice -n 17`, rede isolada por Bubblewrap, fontes e testes somente para leitura. O [script](../../../../tests/play_next_preparo_4k.sh) cria dados temporários de teste e apaga a pasta na saída. Para o controle negativo, usar uma cópia com apenas o arquivo `src/streams.c` da versão antiga.

```sh
for san in 0 1; do
  nice -n 17 taskset -c 7 bwrap --die-with-parent --unshare-net --unshare-pid \
    --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin --ro-bind-try /lib64 /lib64 \
    --ro-bind-try /etc/alternatives /etc/alternatives --dev /dev --proc /proc --tmpfs /tmp \
    --ro-bind "$PWD/src" /lab/src --ro-bind "$PWD/tests" /lab/tests --chdir /lab --clearenv \
    --setenv PATH /usr/bin:/bin --setenv HOME /tmp --setenv TMPDIR /tmp --setenv LC_ALL C \
    --setenv SANITIZE "$san" -- /bin/bash tests/play_next_preparo_4k.sh || exit 1
done
```

O teste substitui rede, configuração e geração de perfil pelos [dublês do worker](../../../../tests/fontefalha_worker.c). Exercita a escolha e a entrega de uma fonte. O tempo até a imagem, a qualidade decodificada, a interface e o serviço real de mídia ficam fora do escopo.

## Compatibilidade de compilação webOS

Na mesma VM, compilamos as três unidades sem patch com o SDK webOS local, GCC 14.2.0 e Buildroot 2025.02.1. Cada arquivo de dependências confirmou o uso de `streams.h` e `fontepref.h`. A ligação parcial dos três objetos passou em ELF32 ARMv7 EABI5, convenção de argumentos base. A verificação termina antes da ligação de todo o aplicativo, da análise de bibliotecas dinâmicas e do IPK.

```sh
docker run --rm --pull=never --network none --read-only --cap-drop=ALL --security-opt no-new-privileges \
  --cpuset-cpus=7 --pids-limit 60 --user "$(id -u):$(id -g)" --tmpfs /tmp:rw,noexec,nosuid,nodev,mode=1777,size=300m \
  --workdir /work --mount "type=bind,source=$PWD/src,target=/work/src,readonly" --entrypoint /usr/bin/nice \
  sha256:34d01e420d336af6c4afe6bfff1e6effcf5065f6ad7df433ca4d5255f6b31905 -n 17 /bin/bash -ec '
  set -eu
  sr=$NUVIO_SYSROOT
  for u in streams fontepref app; do
    arm-webos-linux-gnueabi-gcc -c "src/$u.c" -MMD -MF "/tmp/$u.d" -o "/tmp/$u.o" \
      -O2 -DNV_WEBOS -DNV_RUST_MKVCORE -DNV_ASS_LIBASS -I/opt/nuvio-ass/include \
      -DNV_DTS_FFMPEG -DNV_DTS_WEBOS_RECOVERY -I/opt/nuvio-dts/include -DNV_DV7_CONVERSION \
      -DNV_MP4_BD_TEST -I"$sr/usr/include" -I"$sr/usr/include/SDL2"
    grep -q "src/streams\.h" "/tmp/$u.d"
    grep -q "src/fontepref\.h" "/tmp/$u.d"
  done
  arm-webos-linux-gnueabi-ld -r /tmp/streams.o /tmp/fontepref.o /tmp/app.o -o /tmp/combined.o
  arm-webos-linux-gnueabi-readelf -hA /tmp/combined.o
  sha256sum /tmp/*.o'
```

### SHA-256 conferidos

```text
3377d92dc81a03b66132779f30a678fc62a7c14e9c803732415ccfba55c6f0d4  src/streams.c (875ebc599)
26ca0c7a34427b6a2548cef1012f81f7276d45016500c6302b8bb0fde5143bd8  src/streams.c
7e57edff6e686984128fc0c392eae85a320b1ea8b095b0541b968a10ea5ca44c  src/streams.h
d77f4deb029d81525f3ad29880f4f4a65d1049b4eea3aa550368588f782c9e72  src/fontepref.c
77a0d78cf87d102210b140ee9b2b20d0451bff3bcd862c5807c6e2ecd73b3fd4  src/fontepref.h
21b2cf99beb14531d3e3ac595ca8d9790acb217b348523ead50dfb610048e5fd  src/app.c
6b2d4aaad22efd8160d5f11999bb8ed2bd6a621eaa98b5ccc5a081fedc45af19  streams.o
c8df87678a3a9b17f93fa9ff266f6002512533e500f266f7ba2f89579182656a  fontepref.o
713787cfb043ad27dc4c2b2e020019dc58b16856b0ffc1539f1a659b6c0352d7  app.o
102ab3eaa053115a003d1072cbe7c9df04e50fc6f6cf38f63a381aea54678705  combined.o
002637cfa79955c7de08d8d825e987466a789e1cbe99c4b07f53c496a0e8fee5  tests/play_next_preparo_4k.c
686ec64f3ea942865745a15ac97fed7c2b7051e572153c7870812b99d418ae59  tests/play_next_preparo_4k.sh
```
