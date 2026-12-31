# Complemento local da v2.1.0

## Inventário conferido em 30/12/2026

A [release](https://github.com/iqui27/nuvio-native-legacy/releases/tag/v2.1.0)
tem sete anexos além dos arquivos de código gerados pelo GitHub. Downloads
conferidos com SHA-256. A tag aponta para o commit `645b9231377c`.

| Publicado | Bytes |
|---|---:|
| Nuvio-2.1.0-NuvioTpk.tpk | 62214492 |
| Nuvio-2.1.0-NuvioTpk40.tpk | 59764675 |
| Nuvio-2.1.0-NuvioTpk60.tpk | 62213474 |
| Nuvio-2.1.0-NuvioTpk65.tpk | 62213577 |
| libnuvio-2.1.0-tpk-arm.so | 49391796 |
| libnuvio-2.1.0-tpk40-arm.so | 44290100 |
| SHA256SUMS-samsung | 556 |

Os seis hashes batem com `SHA256SUMS-samsung`. O script fixa o digest
desse arquivo exibido pelo GitHub e os sete tamanhos.
As notas públicas cobrem Samsung e Juntos e ainda mencionam WGT, descontinuado
na integração. [NOTAS.md](NOTAS.md) é um rascunho mais amplo para revisão.

Faltam oito anexos segundo o conjunto atual de `tools/release.py`:

- `space.nuvio.native.legacy_2.1.0_arm.ipk` e `space.nuvio.native.legacy_2.1.0_arm-highcache.ipk`
- `webosbrew.manifest.json` e `repo.json` gerados do IPK normal
- `Nuvio-2.1.0-android.apk`, `Nuvio-2.1.0-android-lite-armv7.apk` e `Nuvio-2.1.0-android-lite-arm64.apk`
- `SHA256SUMS` unificado, dependente dos bytes finais

O [índice da tag](https://github.com/iqui27/nuvio-native-legacy/releases/download/v2.1.0/repo.json)
devolveu 404. O [índice latest](https://github.com/iqui27/nuvio-native-legacy/releases/latest/download/repo.json)
devolveu 200 com **2.0.8**. O arquivo da raiz da integração aponta para 2.0.6.
A ausência explica o relato se latest apontava para 2.1.0 naquele momento.
A [#1387](https://github.com/iqui27/nuvio-native-legacy/issues/1387) pede prova em LG.
A [#1428](https://github.com/iqui27/nuvio-native-legacy/issues/1428) agrega logs por versão e plataforma e não comprova instalação via Homebrew.

## Preparação sem publicação

Na raiz da integração, com Python 3.9+, Bash, curl e espaço para uma cópia
do conjunto, baixe apenas os anexos públicos em pasta separada dos builds.
A conferência funciona sem credenciais e sem rede após o download.

```bash
set -eu
base=https://github.com/iqui27/nuvio-native-legacy/releases/download/v2.1.0
sam=build/samsung-publicada-2.1.0
mkdir -p "$sam"
for file in SHA256SUMS-samsung Nuvio-2.1.0-NuvioTpk{,40,60,65}.tpk libnuvio-2.1.0-tpk{,40}-arm.so; do
  curl -fsSL "$base/$file" -o "$sam/$file.part"
  mv "$sam/$file.part" "$sam/$file"
done
python3 -I tools/kit-21.py "$sam"
```

Para produzir os cinco pacotes pendentes, use uma worktree limpa da tag
anotada `v2.1.0`. O montador exige que a tag local resolva para
`645b9231377cdf46f09b0d50586bc5815d203d11` e que o campo `commit` do relatório
seja esse SHA completo. Se faltar a tag, execute `git fetch origin tag v2.1.0`.
O build histórico também exige libass WASM (`NUVIO_ASS_ROOT` ou
`tools/build-ass-wasm.sh` na worktree da tag). O kit usa os sete anexos Samsung
originais. Execute o montador e o teste `bash tests/kit-21.sh` na integração.

- Configure `NUVIO_PROPERTIES` com o caminho privado para as oito entradas de
  `tools/env.sh` — `NUVIO_SUPABASE_URL`, `NUVIO_SUPABASE_ANON_KEY`,
  `TV_LOGIN_WEB_BASE_URL`, `TRAKT_CLIENT_ID`, `TRAKT_CLIENT_SECRET`,
  `SIMKL_CLIENT_ID`, `SIMKL_APP_NAME` e `TMDB_API_KEY`.
- Prepare a imagem `nuvio-webos-sdk`, `NUVIO_ARES_PACKAGE` apontando para
  `ares-package`, dependências ARM do TPK via `tools/tpk/deps.sh` e hosts .NET.
- Prepare JDK 17, SDK Android 35, NDK 27.2.12479018, CMake 3.22.1 e
  `tools/android/deps.sh`. Recupere a assinatura oficial via
  `~/.nuvio-android/release.env` ou `NUVIO_KEYSTORE`, `NUVIO_KEYSTORE_PASS`,
  `NUVIO_KEY_ALIAS`, `NUVIO_KEY_PASS`. O build confere o certificado fixado
  em `tools/release-android.sh`. Mantenha chaves e logs fora do kit.

```bash
set -eu
src=../nuvio-v2.1.0
# Só na primeira execução, em diretório novo
git worktree add --detach "$src" 'refs/tags/v2.1.0^{commit}'
(cd "$src" && TMPDIR=/tmp bash tools/release.sh 2.1.0)
python3 -I tools/kit-21.py build/samsung-publicada-2.1.0 --montar "$src/build/release-2.1.0" build/kit-2.1.0
(cd build/kit-2.1.0 && sha256sum -c SHA256SUMS)
```

Use apenas o relatório local confiável de um build concluído. O montador
compara bytes e SHA-256 dos IPKs e APKs com `verification.json`, regenera os
dois JSON via `hb-repo.sh` (URL versionada, tamanho e hash do IPK normal)
e exige igualdade com o build. O índice unificado cobre os outros 14 arquivos.
Repita a linha de montagem para conferir o kit existente. Divergências ou
arquivos extras falham sem sobrescrever o kit. Para outro build use nova pasta.

## Passos manuais do responsável pela release

1. Validar instalação e atualização com os pacotes assinados Android e as duas
   variantes LG. Revisar as notas por plataforma, retirar a indicação de WGT
   e registrar os commits efetivamente testados.
2. Com acesso de escrita a Releases (token com Contents write se usar API),
   confirmar tag, possibilidade de editar a release e inventário atual.
   Se os anexos mudaram, reconciliar hashes antes de prosseguir.
3. Na publicação autorizada, anexar apenas os cinco pacotes ausentes, depois
   manifesto, índice e somas unificadas. Atualizar notas e conferir qual
   release deve ser Latest. Preservar os sete anexos existentes.
4. Baixar novamente em pasta vazia, comparar com as somas locais e tamanhos.
   Exigir HTTP 200 após redirecionamentos para ambos os índices, manifesto
   e dois IPKs. Conferir versão 2.1.0, manifesto embutido idêntico ao externo,
   `ipkUrl`, `ipkSize` e `ipkHash.sha256`. Registrar modelo, versão anterior e
   instalação ou atualização real pelo Homebrew Channel na #1387.
