# Gerar o APK da Lume (Android TV / Mi Stick)

O workflow `.github/workflows/build-android.yml` compila o APK no próprio GitHub,
sem precisares de instalar o Android Studio.

## 1. Chaves (Secrets)

Em **Settings → Secrets and variables → Actions → New repository secret**:

| Secret | Para quê | Obrigatório? |
|---|---|---|
| `TMDB_API_KEY` | Catálogos, capas e metadados (chave grátis em themoviedb.org → Definições → API) | Recomendado |
| `TRAKT_CLIENT_ID`, `TRAKT_CLIENT_SECRET` | Ligação ao Trakt | Opcional |
| `SIMKL_CLIENT_ID`, `SIMKL_APP_NAME` | Ligação ao Simkl | Opcional |
| `NUVIO_SUPABASE_URL`, `NUVIO_SUPABASE_ANON_KEY`, `TV_LOGIN_WEB_BASE_URL` | Início de sessão com conta Nuvio | Opcional |

Sem nenhum Secret o APK compila, mas sem catálogo de séries e filmes. A **TV ao
vivo por listas M3U** não precisa de nenhum: a lista é adicionada na própria app.

## 2. Compilar

1. Separador **Actions** → **Build APK Android (Lume)** → **Run workflow**.
2. A primeira execução demora entre 40 e 90 minutos (compila curl, libjpeg,
   libwebp e o FFmpeg para as duas arquiteturas). As seguintes usam cache e
   demoram cerca de 15 a 25 minutos.
3. No fim da página da execução, em **Artifacts**, descarrega `Lume-android-apk`
   (vem num .zip com o `.apk` lá dentro).

## 3. Instalar no Mi Stick

- **Com o Downloader** (app gratuita no Mi Stick): põe o `.apk` num link ou
  numa pen USB e abre-o; ativa "Instalar apps desconhecidas" para o Downloader.
- **Com adb** (computador na mesma rede): `adb connect <IP-do-Mi-Stick>` e depois
  `adb install -r Lume-<versão>-android-debug.apk`.

## Notas

- O APK é de **debug**: instala-se como `space.nuvio.nativelegacy.strictdebug`,
  ao lado de qualquer outra instalação, e atualiza por cima de si mesmo
  enquanto usares o mesmo método. O código nativo é compilado com `-O2`.
- Um APK de release assinado exige um keystore teu e guardá-lo com cuidado
  (o Android só atualiza por cima com a mesma assinatura).
- Se uma execução falhar, abre o passo que ficou a vermelho e copia o fim do log.
