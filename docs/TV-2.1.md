# Nuvio na TV — conteúdo para a 2.1

**Uso editorial · 30/12/2026 · [#961](https://github.com/iqui27/nuvio-native-legacy/issues/961)**

O endereço `/tv/` abre o aplicativo VIDAA em TVs e projetores, inclusive por atalhos.
Preserve a abertura direta. O bloco abaixo está na ajuda de instalação
([INSTALAR.md](../INSTALAR.md) e [INSTALL.md](../INSTALL.md)). Na ajuda dentro do
VIDAA, omita o link que abre o próprio app.

---

## Qual versão do Nuvio usar na sua TV?

Confira o sistema e a versão nas configurações da TV. A versão disponível varia
por plataforma. A versão estável mais recente é a **2.0.8** para Samsung, LG e
Android TV; o acesso pelo navegador VIDAA abre a 2.0.0. A 2.1.0 foi publicada
por engano antes de finalizar — os TPKs dela para Tizen 6 ou superior não têm a
biblioteca do motor — e não deve ser instalada. A 2.1 corrigida será anunciada
quando os pacotes forem republicados.

### Samsung · Tizen

Use o pacote nativo **TPK** da versão **2.0.8**. O formato WGT foi descontinuado,
mesmo que apareça em instruções ou downloads antigos. Escolha pelo Tizen
instalado na TV.

| Versão do Tizen | Arquivo na versão 2.0.8 |
| --- | --- |
| 3.0 ou anterior | Sem pacote compatível |
| 4.0, 5.0 ou 5.5 | `Nuvio-2.0.8-NuvioTpk40.tpk` |
| 6.0 | `Nuvio-2.0.8-NuvioTpk60.tpk` |
| 6.5 ou 7.0 | `Nuvio-2.0.8-NuvioTpk65.tpk` |
| 8.0, 9.0 ou 10 | `Nuvio-2.0.8-NuvioTpk.tpk` |

Baixe apenas o arquivo `.tpk` correspondente. O aplicativo usa os arquivos
`.so` para atualização automática.

**Como instalar.** O Tizen não aceita TPK sem assinatura reconhecida. O caminho
doméstico é o **Apps2Samsung** (ou o Tizen Studio com certificado próprio): ele
assina o `.tpk` com um certificado de desenvolvedor e instala pela rede, com a
TV em modo de desenvolvedor. Siga o passo a passo da ferramenta escolhida.

[Ver pacotes Samsung 2.0.8](https://github.com/iqui27/nuvio-native-legacy/releases/tag/v2.0.8)

### LG · webOS

Use o **IPK** padrão (`space.nuvio.native.legacy_2.0.8_arm.ipk`) no webOS 3 ou
superior. A variante `arm-highcache.ipk` aumenta o cache de imagens e exige pelo
menos 2 GB de RAM. A versão 2.1 ainda não está disponível para LG.

**Como instalar.** No webOS, o caminho doméstico é o **Homebrew Channel** com a
TV em modo de desenvolvedor (Developer Mode). Dentro do Homebrew Channel, abra
as configurações de repositório e adicione o endereço
`https://github.com/iqui27/nuvio-native-legacy/releases/latest/download/repo.json`;
o Nuvio aparece na lista da loja alternativa. O `.ipk` também pode ser
instalado pelo `webosbrew`/Device Manager. Siga o passo a passo da ferramenta
escolhida.

[Ver pacotes LG 2.0.8](https://github.com/iqui27/nuvio-native-legacy/releases/tag/v2.0.8)

### Android TV e Google TV

Em aparelhos ARM, escolha o **APK** `Nuvio-2.0.8-android.apk`, que inclui 32 e
64 bits. Se preferir o APK Lite, escolha `lite-armv7` para Android de 32 bits
ou `lite-arm64` para Android de 64 bits. O Lite não tem o motor P2P (a busca
por torrents fica de fora); prefira o completo quando o aparelho tiver espaço.
A versão 2.1 para Android TV ainda não está disponível.

[Ver pacotes Android 2.0.8](https://github.com/iqui27/nuvio-native-legacy/releases/tag/v2.0.8)

### Hisense · VIDAA experimental

Abra o Nuvio no navegador da TV ou do projetor. Salve o endereço abaixo nos
favoritos para acompanhar as atualizações. Se já usa um atalho para esse
endereço, mantenha-o. A versão hospedada é a 2.0.0 e recebe atualizações
separadamente dos pacotes de instalação.

[Abrir o Nuvio no VIDAA](https://nuvio-tv.henriquef29.workers.dev/tv/)

---

## Notas para a equipe de release

- **Origem de `/tv/`.** O [Worker](../servidor/tv/src/index.js) lê `/tv/versao.txt` e redireciona para a variante multithread (MT). O [HTML do app](../tools/vidaa-shell.html) permite a troca para a variante de uma thread (ST). O [empacotador](../tools/vidaa-site.sh) reúne as duas em `build/vidaa-site/tv/`. Uma alteração de texto não atualiza o app hospedado.
- **VIDAA em 30/12/2026.** [versao.txt](https://nuvio-tv.henriquef29.workers.dev/tv/versao.txt) indicou `2.0.0`. A entrada respondeu 302 para `/tv/2.0.0/mt/` e o HTML final respondeu 200 com `NV_APP_VERSAO="2.0.0"`. Antes de anunciar a 2.1, conferir a versão no HTML de MT e ST, no manifesto e no destino do redirecionamento. Validar abertura pelo atalho e reprodução HLS no Hisense M2SE Pro da #961, incluindo troca de áudio e URLs sem extensão.
- **Samsung.** A tag pública v2.1.0 contém os quatro TPKs, duas bibliotecas de atualização e `SHA256SUMS-samsung`. A sugestão de WGT nas notas antigas está obsoleta. A [auditoria da release](STATUS-2.1.md#releasepublicação-21) registra ausência de `libnuvio_engine.so` nos TPKs 6+. Evitar promessas sobre P2P ou equivalência com o código atual de integração.
- **LG e Android.** Em 30/12/2026, [latest](https://github.com/iqui27/nuvio-native-legacy/releases/latest) apontou para v2.0.8 e [repo.json](https://github.com/iqui27/nuvio-native-legacy/releases/latest/download/repo.json) respondeu 200 com versão 2.0.8. Manter os links por tag. O [inventário da 2.1](../tools/release.py) prevê dois IPKs, três APKs e os índices Homebrew `repo.json` e `webosbrew.manifest.json`, todos ausentes da tag v2.1.0 na consulta. Atualizar o resumo, nomes e links de cada plataforma quando os respectivos anexos e versões forem conferidos.
