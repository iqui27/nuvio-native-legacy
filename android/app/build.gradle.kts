import java.util.zip.ZipFile
import java.util.zip.ZipInputStream
import java.util.zip.ZipOutputStream
import java.util.zip.ZipEntry
import java.io.ByteArrayOutputStream

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

// Tudo que vem de fora do projeto entra por propriedade (-P) que o
// tools/android.sh passa; os padroes servem para abrir no Android Studio.
val playerTeste = (findProperty("nuvio.playerTeste") as String?) == "1"
val lite = (findProperty("nuvio.apkLite") as String?) == "1"
if (lite) layout.buildDirectory.set(file("build-lite"))
val raiz = rootProject.projectDir.parentFile                         // raiz do repo
val cache = file(System.getProperty("user.home") + "/.cache/nuvio-android")
val sdlSrc = (findProperty("nuvio.sdlSrc") as String?) ?: "$cache/src"
val estagio = (findProperty("nuvio.estagio") as String?) ?: "${raiz}/build/android"
val ffmpegAar = (findProperty("nuvio.ffmpegAar") as String?)?.let { file(it) }
require(ffmpegAar == null || ffmpegAar.isFile) {
    "nuvio.ffmpegAar must point to an existing AAR"
}

// Versao: fonte unica e deploy/app/appinfo.json (mesma do env.sh).
val versao = Regex("\"version\"\\s*:\\s*\"([^\"]+)\"")
    .find(File(raiz, "deploy/app/appinfo.json").readText())!!.groupValues[1]
val (vx, vy, vz) = versao.split(".").map { it.toInt() }

android {
    namespace = "space.nuvio.nativelegacy"
    compileSdk = 35
    ndkVersion = "27.2.12479018"

    buildFeatures {
        buildConfig = true
    }

    defaultConfig {
        applicationId = "space.nuvio.nativelegacy"
        // Atraso do audio: ligado por padrao (decisao do dono); -Pnuvio.audioDelayExperiment=0 desliga aqui e no nucleo.
        buildConfigField(
            "boolean",
            "NUVIO_AUDIO_DELAY_EXPERIMENT",
            if ((findProperty("nuvio.audioDelayExperiment") as String?) == "0") "false" else "true",
        )
        minSdk = 24
        targetSdk = 35
        versionCode = vx * 10000 + vy * 100 + vz
        versionName = versao
        // -Pnuvio.abi=armeabi-v7a: teste rapido numa TV so.
        ndk { if (!lite) abiFilters += (findProperty("nuvio.abi") as String?)?.split(",") ?: if (playerTeste) listOf("armeabi-v7a") else listOf("arm64-v8a", "armeabi-v7a") }
        manifestPlaceholders["rotulo"] = "@string/app_name"
        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DNV_APK_LITE=${if (lite) "ON" else "OFF"}",
                    "-DNV_PLAYER_DEBUG=${if (playerTeste) "ON" else "OFF"}",
                    "-DNV_LAB_FUSAO_CUSTO=${if ((findProperty("nuvio.fusaoCusto") as String?) == "1") "ON" else "OFF"}",
                    "-DANDROID_STL=c++_static",  // hidapi do SDL (hid.cpp) e C++
                    "-DNUVIO_RAIZ=$raiz",
                    "-DNUVIO_SDL_SRC=$sdlSrc",
                    "-DNUVIO_ENV_CMAKE=$estagio/nuvio-env.cmake",
                    "-DNV_VERSAO_APP=$versao",   // a versao COMPILADA vem sempre do appinfo.json (o arquivo de chaves pode estar velho)
                    "-DNUVIO_P2P_MOTOR=${(findProperty("nuvio.p2pMotor") as String?) ?: ""}",
                    "-DNUVIO_RUST_MKVCORE=${(findProperty("nuvio.rustMkvcore") as String?) ?: ""}",
                    "-DNUVIO_LIBASS=${(findProperty("nuvio.libass") as String?) ?: ""}",
                    "-DNV_ANDROID_AUDIO_DELAY_EXPERIMENT=${if ((findProperty("nuvio.audioDelayExperiment") as String?) == "0") "OFF" else "ON"}",
                    "-DNV_QUALIDADE_ADAPTAVEL=${(findProperty("nuvio.qualidadeAdaptavel") as String?)?.toIntOrNull()?.coerceIn(0, 2) ?: 0}",
                    // FFmpeg so das miniaturas (tools/android/ffmpeg-miniaturas.sh); sem a pasta, a rota de CPU fica de fora
                    "-DNUVIO_MINI_FFMPEG=${(findProperty("nuvio.miniFfmpeg") as String?)
                        ?: File(System.getProperty("user.home"), ".cache/nuvio-android/mini-ffmpeg").takeIf { it.isDirectory }?.path?.replace('\\', '/') ?: ""}",
                )
                arguments += "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON"
            }
        }
    }

    splits {
        abi {
            isEnable = lite
            reset()
            include("armeabi-v7a", "arm64-v8a")
            isUniversalApk = false
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
            if (lite) buildStagingDirectory = file(".cxx-lite")
        }
    }

    // Assinatura de release so existe com keystore no ambiente; sem ela o
    // assembleRelease nem e chamado (tools/android.sh).
    val ks = System.getenv("NUVIO_KEYSTORE")
    signingConfigs {
        if (ks != null) create("release") {
            storeFile = file(ks)
            storePassword = System.getenv("NUVIO_KEYSTORE_PASS")
            keyAlias = System.getenv("NUVIO_KEY_ALIAS")
            keyPassword = System.getenv("NUVIO_KEY_PASS")
        }
    }
    buildTypes {
        debug {
            // Nunca substituir a instalacao de producao durante diagnosticos.
            // -Pnuvio.sufixo=nome (ou -Pnuvio.playerTeste=1) instala ao lado das outras copias de teste.
            val sufixo = (findProperty("nuvio.sufixo") as String?) ?: if (playerTeste) "playerteste" else "strictdebug"
            applicationIdSuffix = ".$sufixo"
            versionNameSuffix = "-$sufixo"
            if (sufixo != "strictdebug") manifestPlaceholders["rotulo"] = if (playerTeste) "Nuvio Player teste" else "Nuvio $sufixo"
        }
        release {
            isMinifyEnabled = false
            if (ks != null) signingConfig = signingConfigs.getByName("release")
        }

    }

    // O nucleo abre libcurl.so/libjpeg.so por dlopen: precisam estar em
    // lib/<abi>/ ja extraidas (extractNativeLibs), nao dentro do APK.
    packaging { jniLibs { useLegacyPackaging = true } }
    // Arte e fontes ja vem comprimidas/pequenas; sem recompressao de png/ttf.
    androidResources { noCompress += listOf("png", "jpg", "webp", "ttf", "json") }

    sourceSets["main"].apply {
        java.srcDir("build/sdl-java")                 // classes org.libsdl.app copiadas do SDL
        assets.srcDir("$estagio/assets")              // art/ e fonts/ (tools/android.sh)
        jniLibs.srcDir("$estagio/jnilibs")            // libcurl.so/libjpeg.so, se existirem
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }
    testOptions { unitTests.isReturnDefaultValues = true }
}

// Copia as classes Java do SDL no build (nada de copia grande no git).
val copiaSdlJava = tasks.register<Copy>("copiaSdlJava") {
    from("$sdlSrc/SDL2-2.30.9/android-project/app/src/main/java/org/libsdl/app")
    into("build/sdl-java/org/libsdl/app")
    // PILHA DE 16 MB PARA O main() DO NUCLEO. O SDL cria o SDLThread com a
    // pilha padrao da JVM (~1 MB); o nucleo foi escrito para os 8 MB do fio
    // principal da LG e do .tpk (tpk.c), e o guia estourou a pilha com 900
    // canais numa copia local (SIGSEGV em guia.c, TCL, 30/09/2026).
    // JOIN COM PRAZO (#266). O onDestroy do SDL espera o main() do C sem
    // limite, no fio da interface; com o C preso o app nem saia ("so
    // reiniciando a TV"). 3 s e depois segue: o NuvioActivity mata o processo
    // ao sair.
    filter { linha: String ->
        linha.replace("new Thread(new SDLMain(), \"SDLThread\")",
                      "new Thread(null, new SDLMain(), \"SDLThread\", 16L * 1024 * 1024)")
             .replace("SDLActivity.mSDLThread.join();", "SDLActivity.mSDLThread.join(3000);")
    }
}
tasks.named("preBuild") { dependsOn(copiaSdlJava) }

// Version-locked HLS source overlay. Remove only HlsChunkSource and its nested
// classes from the upstream AAR; the Apache-licensed replacement in src/main/java
// backports upstream's empty-segment-list fix without changing decoder ABI.
val hlsOriginal by configurations.creating
val patchedHls = layout.buildDirectory.file("patched-hls/media3-exoplayer-hls-1.8.0.aar")
val patchHls by tasks.registering {
    inputs.files(hlsOriginal)
    outputs.file(patchedHls)
    doLast {
        val original = hlsOriginal.singleFile
        val output = patchedHls.get().asFile
        output.parentFile.mkdirs()
        ZipFile(original).use { aar ->
            ZipOutputStream(output.outputStream()).use { out ->
                for (entry in aar.entries()) {
                    out.putNextEntry(ZipEntry(entry.name))
                    if (entry.name == "classes.jar") {
                        val bytes = ByteArrayOutputStream()
                        ZipInputStream(aar.getInputStream(entry)).use { jar ->
                            ZipOutputStream(bytes).use { patched ->
                                val overlay = Regex("androidx/media3/exoplayer/hls/HlsChunkSource(\\$.*)?\\.class")
                                var replaced = false
                                while (true) {
                                    val name = jar.nextEntry?.name ?: break
                                    if (overlay.matches(name)) {
                                        replaced = true
                                    } else {
                                        patched.putNextEntry(ZipEntry(name))
                                        jar.copyTo(patched)
                                        patched.closeEntry()
                                    }
                                }
                                check(replaced) { "HlsChunkSource missing in Media3 1.8.0" }
                            }
                        }
                        out.write(bytes.toByteArray())
                    } else aar.getInputStream(entry).use { it.copyTo(out) }
                    out.closeEntry()
                }
            }
        }
    }
}

dependencies {
    compileOnly("org.checkerframework:checker-qual:3.33.0")
    hlsOriginal("androidx.media3:media3-exoplayer-hls:1.8.0@aar") { isTransitive = false }
    implementation("com.squareup.okhttp3:okhttp:4.12.0")
    // Video (NvPlayer.kt, de outro agente): Media3 ExoPlayer.
    implementation("androidx.media3:media3-exoplayer:1.8.0")
    implementation(files(patchedHls).builtBy(patchHls))
    implementation("androidx.media3:media3-exoplayer-dash:1.8.0")
    // Decodificador de AUDIO por FFmpeg (DTS, DTS-HD, TrueHD, E-AC-3...) para
    // quando a TV nao tem o decodificador nem passa o bitstream adiante: sem
    // ele a fonte toca muda (evento 9). Compilado e publicado pela Jellyfin no
    // Maven Central, na mesma versao do Media3. So entra quando a plataforma
    // nao serve (EXTENSION_RENDERER_MODE_ON no NvPlayer).
    if (ffmpegAar != null) {
        // Published 1.8.0+1 classes/32-bit JNI; selected 64-bit JNI rebuilt for 16KB pages.
        implementation(files(ffmpegAar))
        implementation("androidx.media3:media3-decoder:1.8.0")
    } else {
        implementation("org.jellyfin.media3:media3-ffmpeg-decoder:1.8.0+1")
    }
    implementation("androidx.core:core-ktx:1.13.1")
    implementation("androidx.tvprovider:tvprovider:1.0.0")
    testImplementation("junit:junit:4.13.2")
    testImplementation("org.robolectric:robolectric:4.14.1")
    // Audio sync tests ported from NuvioTV-Reshaped use kotlin.test (on JUnit 4).
    testImplementation("org.jetbrains.kotlin:kotlin-test-junit:2.0.21")
}

