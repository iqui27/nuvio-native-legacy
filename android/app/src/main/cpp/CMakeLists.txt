# Nucleo C do Nuvio no Android: libmain.so (o nome que o SDLActivity carrega).
#   libSDL2.so   compartilhada (o SDLActivity a carrega antes do main)
#   SDL2_image   estatica, so stb + WebP (libwebp 1.4.0 compilada daqui)
#   SDL2_ttf     estatica, freetype embutido (external/freetype do tarball)
# Os fontes vem de ~/.cache/nuvio-android/src (tools/android.sh baixa).
cmake_minimum_required(VERSION 3.22)
project(nuvio C)

set(NUVIO_RAIZ "" CACHE PATH "raiz do repositorio")
set(NUVIO_SDL_SRC "$ENV{HOME}/.cache/nuvio-android/src" CACHE PATH "fontes do SDL")
set(NUVIO_ENV_CMAKE "" CACHE FILEPATH "chaves -D geradas por tools/android.sh (fora do git)")
set(NUVIO_P2P_MOTOR "" CACHE PATH "motor P2P de tools/p2p-motor/build-android.sh (vazio = sem motor)")
set(NUVIO_MINI_FFMPEG "" CACHE PATH "pasta <abi>/{include,lib} de tools/android/ffmpeg-miniaturas.sh (vazio = sem a rota de CPU das miniaturas)")
set(NUVIO_RUST_MKVCORE "" CACHE PATH "pasta <abi>/libmkvcore.a de tools/rust-mkvcore.sh --android (vazio = nucleo C)")
set(NUVIO_LIBASS "" CACHE PATH "pasta <abi>/libass/{lib,include} de tools/android/libass.sh (vazio = sem libass)")

set(SDL_DIR   "${NUVIO_SDL_SRC}/SDL2-2.30.9")
set(IMG_DIR   "${NUVIO_SDL_SRC}/SDL2_image-2.8.2")
set(TTF_DIR   "${NUVIO_SDL_SRC}/SDL2_ttf-2.22.0")
set(WEBP_DIR  "${NUVIO_SDL_SRC}/libwebp-1.4.0")
foreach(d SDL_DIR IMG_DIR TTF_DIR WEBP_DIR)
  if(NOT EXISTS "${${d}}")
    message(FATAL_ERROR "fonte ausente: ${${d}} (rode tools/android.sh)")
  endif()
endforeach()

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ---- SDL2 (som da interface na Platina, vídeo e sua trilha pelo ExoPlayer) ----
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_AUDIO ON CACHE BOOL "" FORCE)
set(SDL_HAPTIC ON CACHE BOOL "" FORCE)  # SDL_android.c chama Android_AddHaptic
set(SDL_SENSOR OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI ON CACHE BOOL "" FORCE)  # SDLActivity chama HIDDeviceRegisterCallback sempre
add_subdirectory("${SDL_DIR}" "${CMAKE_BINARY_DIR}/sdl2" EXCLUDE_FROM_ALL)
# Patch a private build copy, never the shared SDL source cache.
file(READ "${SDL_DIR}/src/video/SDL_egl.c" NV_EGL_SOURCE)
file(READ "${CMAKE_CURRENT_LIST_DIR}/hdr_surface.inc" NV_HDR_SURFACE)
file(READ "${CMAKE_CURRENT_LIST_DIR}/hdr_native.inc" NV_HDR_NATIVE)
string(REPLACE "#include <android/native_window.h>"
  "#include <android/native_window.h>\n#include <android/api-level.h>\n#include <android/data_space.h>\n#include <dlfcn.h>" NV_EGL_SOURCE "${NV_EGL_SOURCE}")
string(REPLACE "int SDL_EGL_SwapBuffers(_THIS, EGLSurface egl_surface)"
  "${NV_HDR_NATIVE}\nint SDL_EGL_SwapBuffers(_THIS, EGLSurface egl_surface)" NV_EGL_SOURCE "${NV_EGL_SOURCE}")
string(REPLACE "    return 0;\n}\n\nvoid SDL_EGL_DeleteContext"
  "#ifdef SDL_VIDEO_DRIVER_ANDROID\n    nvHdrAfterSwap(egl_surface);\n#endif\n    return 0;\n}\n\nvoid SDL_EGL_DeleteContext" NV_EGL_SOURCE "${NV_EGL_SOURCE}")
string(REPLACE "    if (SDL_EGL_ChooseConfig(_this) != 0) {"
  "    if (SDL_EGL_ChooseConfig(_this) != 0) {\n        SDL_Log(\"[egl] config failed: %s\", SDL_GetError());" NV_EGL_SOURCE "${NV_EGL_SOURCE}")
string(REPLACE "EGLint attribs[5];" "EGLint attribs[9];" NV_EGL_SOURCE "${NV_EGL_SOURCE}")
string(REPLACE "    surface = _this->egl_data->eglCreateWindowSurface("
  "${NV_HDR_SURFACE}\n    surface = _this->egl_data->eglCreateWindowSurface(" NV_EGL_SOURCE "${NV_EGL_SOURCE}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/SDL_egl_hdr.c" "${NV_EGL_SOURCE}")
get_target_property(NV_SDL_SOURCES SDL2 SOURCES)
list(FILTER NV_SDL_SOURCES EXCLUDE REGEX "/SDL_egl\\.c$")
set_property(TARGET SDL2 PROPERTY SOURCES "${NV_SDL_SOURCES}" "${CMAKE_CURRENT_BINARY_DIR}/SDL_egl_hdr.c")
target_include_directories(SDL2 PRIVATE "${SDL_DIR}/src/video")
# Recreate EGL_BAD_SURFACE at the Android window owner, keeping driverdata current.
file(READ "${SDL_DIR}/src/video/android/SDL_androidgl.c" NV_ANDROID_GL)
file(READ "${CMAKE_CURRENT_LIST_DIR}/hdr_recover.inc" NV_HDR_RECOVER)
string(REPLACE "#include <dlfcn.h>" "#include <dlfcn.h>\n#include \"SDL_hints.h\"" NV_ANDROID_GL "${NV_ANDROID_GL}")
string(REPLACE "    SDL_UnlockMutex(Android_ActivityMutex);\n\n    return retval;"
  "${NV_HDR_RECOVER}\n    SDL_UnlockMutex(Android_ActivityMutex);\n\n    return retval;" NV_ANDROID_GL "${NV_ANDROID_GL}")
string(REPLACE "\"../../" "\"${SDL_DIR}/src/" NV_ANDROID_GL "${NV_ANDROID_GL}")
string(REPLACE "\"../" "\"${SDL_DIR}/src/video/" NV_ANDROID_GL "${NV_ANDROID_GL}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/SDL_androidgl_hdr.c" "${NV_ANDROID_GL}")
get_target_property(NV_SDL_SOURCES SDL2 SOURCES)
list(FILTER NV_SDL_SOURCES EXCLUDE REGEX "/SDL_androidgl\\.c$")
set_property(TARGET SDL2 PROPERTY SOURCES "${NV_SDL_SOURCES}" "${CMAKE_CURRENT_BINARY_DIR}/SDL_androidgl_hdr.c")
target_include_directories(SDL2 PRIVATE "${SDL_DIR}/src/video/android" "${CMAKE_CURRENT_BINARY_DIR}/android")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/hdr_surface.inc" "${CMAKE_CURRENT_LIST_DIR}/hdr_native.inc" "${CMAKE_CURRENT_LIST_DIR}/hdr_recover.inc")

# ---- libwebp (so decodificador + demux) ----
set(WEBP_BUILD_ANIM_UTILS OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_CWEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_DWEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_GIF2WEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_IMG2WEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_VWEBP OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_WEBPINFO OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_WEBPMUX OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_LIBWEBPMUX OFF CACHE BOOL "" FORCE)
set(WEBP_ENABLE_SWAP_16BIT_CSP OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF)
add_subdirectory("${WEBP_DIR}" "${CMAKE_BINARY_DIR}/webp" EXCLUDE_FROM_ALL)

# ---- SDL2_image: carrega so os formatos com LOAD_* (stb = png/jpg/bmp/tga/gif, webp); o resto compila como stub ----
set(IMG_SRC IMG.c IMG_avif.c IMG_bmp.c IMG_gif.c IMG_jpg.c IMG_jxl.c IMG_lbm.c IMG_pcx.c IMG_png.c
    IMG_pnm.c IMG_qoi.c IMG_stb.c IMG_svg.c IMG_tga.c IMG_tif.c IMG_webp.c IMG_xcf.c IMG_xpm.c IMG_xv.c)
list(TRANSFORM IMG_SRC PREPEND "${IMG_DIR}/src/")
add_library(SDL2_image STATIC ${IMG_SRC})
target_include_directories(SDL2_image PUBLIC "${IMG_DIR}/include" PRIVATE "${IMG_DIR}/src" "${WEBP_DIR}/src")
target_compile_definitions(SDL2_image PRIVATE
  USE_STBIMAGE SDL_IMAGE_USE_COMMON_BACKEND LOAD_BMP LOAD_GIF LOAD_JPG LOAD_PNG LOAD_TGA LOAD_WEBP)
target_link_libraries(SDL2_image PRIVATE SDL2::SDL2 webpdemux webp)
target_compile_options(SDL2_image PRIVATE -w)

# ---- SDL2_ttf: freetype embutido, sem harfbuzz ----
set(SDL2TTF_VENDORED ON CACHE BOOL "" FORCE)
set(SDL2TTF_HARFBUZZ OFF CACHE BOOL "" FORCE)
set(SDL2TTF_INSTALL OFF CACHE BOOL "" FORCE)
set(SDL2TTF_SAMPLES OFF CACHE BOOL "" FORCE)
# Com BUILD_SHARED_LIBS=OFF o SDL_ttf procura SDL2::SDL2-static; aqui o SDL e
# compartilhado, entao esse nome vira ponte para SDL2::SDL2.
add_library(SDL2::SDL2-static INTERFACE IMPORTED GLOBAL)
target_link_libraries(SDL2::SDL2-static INTERFACE SDL2::SDL2)
add_subdirectory("${TTF_DIR}" "${CMAKE_BINARY_DIR}/sdl2_ttf" EXCLUDE_FROM_ALL)

# O nucleo inclui <SDL2/SDL_image.h> e <SDL2/SDL_ttf.h>: monta um include/SDL2 com eles.
file(COPY "${IMG_DIR}/include/SDL_image.h" "${TTF_DIR}/SDL_ttf.h" DESTINATION "${CMAKE_BINARY_DIR}/inc/SDL2")

# ---- nucleo: src/*.c menos os alvos Tizen ----
file(GLOB NUVIO_SRC CONFIGURE_DEPENDS "${NUVIO_RAIZ}/src/*.c" "${NUVIO_RAIZ}/src/dts/*.c")
list(FILTER NUVIO_SRC EXCLUDE REGEX "/(video_tizen|video_tpk|tpk)\\.c$")
add_library(main SHARED ${NUVIO_SRC})
# O30: no armeabi-v7a o off_t so tem 64 bits com a flag (video do pendrive acima de 2 GB).
set_source_files_properties("${NUVIO_RAIZ}/src/usbmedia.c" "${NUVIO_RAIZ}/src/usbvideos.c"
  PROPERTIES COMPILE_DEFINITIONS _FILE_OFFSET_BITS=64)
target_include_directories(main PRIVATE "${NUVIO_RAIZ}/src" "${CMAKE_BINARY_DIR}/inc")
target_compile_definitions(main PRIVATE NV_ANDROID NV_TOUCH_UI)
option(NV_PLAYER_DEBUG "Player OSD variants in Options (test build)" OFF)
if(NV_PLAYER_DEBUG)
  target_compile_definitions(main PRIVATE NV_PLAYER_DEBUG)
endif()
option(NV_LAB_FUSAO_CUSTO "Home background fusion cost probe (test build)" OFF)
if(NV_LAB_FUSAO_CUSTO)
  target_compile_definitions(main PRIVATE NV_LAB_FUSAO_CUSTO=1)
endif()
option(NV_APK_LITE "Build Lite APK updater identity" OFF)
if(NV_APK_LITE)
  target_compile_definitions(main PRIVATE NV_APK_LITE)
endif()
if(ANDROID_ABI STREQUAL "arm64-v8a" OR ANDROID_ABI STREQUAL "x86_64")
  # Both modes ship in one APK; NDK r27 needs a 16KB-aligned RELRO end.
  foreach(t main SDL2)
    target_link_options(${t} PRIVATE "-Wl,-z,max-page-size=16384" "-Wl,-z,common-page-size=16384")
  endforeach()
endif()
target_compile_options(main PRIVATE -O2 -Wno-unused-result)
set(NV_ANDROID_AUDIO_DELAY_EXPERIMENT ON CACHE BOOL "compiles the local audio/video offset")
if(NV_ANDROID_AUDIO_DELAY_EXPERIMENT)
  target_compile_definitions(main PRIVATE NV_ANDROID_AUDIO_DELAY_EXPERIMENT=1)
endif()

# PROTOTIPO da qualidade adaptavel (src/qualadapt.h): 0 fora, 1 so depois de
# falha real, 2 tambem a troca preventiva. Em 0 nada e compilado.
set(NV_QUALIDADE_ADAPTAVEL 0 CACHE STRING "lower-bitrate version of the same file (prototype)")
if(NV_QUALIDADE_ADAPTAVEL GREATER 0)
  target_compile_definitions(main PRIVATE NV_QUALIDADE_ADAPTAVEL=${NV_QUALIDADE_ADAPTAVEL})
endif()

# Chaves (-D) do tools/env.sh. Sem o arquivo, ou com chave vazia, o build sai
# com strings vazias, como o tools/build-local.sh.
set(NV_KEYS NV_SUPABASE_URL NV_SUPABASE_ANON_KEY NV_TV_LOGIN_BASE NV_TRAKT_CLIENT_ID
    NV_TRAKT_CLIENT_SECRET NV_SIMKL_CLIENT_ID NV_SIMKL_APP NV_TMDB_API_KEY NV_SEEKR_API_KEY NV_REC_URL NV_LOGLINK_TOKEN NV_DISCORD_CLIENT_ID NV_VERSAO)
if(NUVIO_ENV_CMAKE AND EXISTS "${NUVIO_ENV_CMAKE}")
  include("${NUVIO_ENV_CMAKE}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${NUVIO_ENV_CMAKE}")
endif()
# A versao embutida (NV_VERSAO: o que o atualizador compara com a release) e SEMPRE a do appinfo.json, nunca a de um nuvio-env.cmake velho:
# senao o app se acharia na versao anterior e ofereceria a si mesmo como atualizacao.
if(NV_VERSAO_APP)
  set(NV_VERSAO "${NV_VERSAO_APP}")
endif()
foreach(k ${NV_KEYS})
  # \" literal: o gerador de build escapa o resto.
  target_compile_definitions(main PRIVATE "${k}=\"${${k}}\"")
endforeach()

target_link_libraries(main PRIVATE SDL2::SDL2 SDL2_image SDL2_ttf webpdemux webp GLESv2 EGL log android jnigraphics z m dl)
# Todo pthread_create do nucleo passa por __wrap_pthread_create (src/android.c):
# sem atributo de pilha, o fio nasce com 8 MB como no glibc da LG/Tizen, e nao
# com o ~1 MB do bionic. O nucleo tem vetores grandes na pilha dos fios. Os dois
# create tambem baixam a prioridade do fio novo, que herdaria a do desenho.
target_link_options(main PRIVATE "-Wl,--wrap=pthread_create" "-Wl,--wrap=SDL_CreateThread" "-Wl,--wrap=fclose" "-Wl,--wrap=rename")

# Nucleo EBML/NAL do mkv.c em Rust (piloto, docs/plans/rust-mapa.md): so com a
# pasta informada; vazio = o caminho C de sempre.
# Rota de CPU das miniaturas feitas no aparelho (src/miniatura_motor.c, motor do Namer03 com FFmpeg so de miniaturas).
if(NUVIO_MINI_FFMPEG AND EXISTS "${NUVIO_MINI_FFMPEG}/${ANDROID_ABI}/lib/libavcodec.a")
  set(MINI_FF "${NUVIO_MINI_FFMPEG}/${ANDROID_ABI}")
  target_include_directories(main PRIVATE "${MINI_FF}/include")
  target_compile_definitions(main PRIVATE NV_MINI_FFMPEG)
  target_link_libraries(main PRIVATE "${MINI_FF}/lib/libavformat.a" "${MINI_FF}/lib/libavcodec.a" "${MINI_FF}/lib/libavutil.a" z m)
elseif(NUVIO_MINI_FFMPEG)
  message(WARNING "NUVIO_MINI_FFMPEG sem ${ANDROID_ABI}: miniaturas sem a rota de CPU")
endif()

if(NUVIO_RUST_MKVCORE)
  set(RUST_MKV_LIB "${NUVIO_RUST_MKVCORE}/${ANDROID_ABI}/libmkvcore.a")
  if(NOT EXISTS "${RUST_MKV_LIB}")
    message(FATAL_ERROR "libmkvcore.a ausente em ${RUST_MKV_LIB} (rode tools/rust-mkvcore.sh --android)")
  endif()
  target_compile_definitions(main PRIVATE NV_RUST_MKVCORE)
  target_link_libraries(main PRIVATE "${RUST_MKV_LIB}")
endif()

# libass hybrid (tools/android/libass.sh): the .tpk's subtitle engine
# (NV_ASS_LIBASS + NV_ASS_NOVO). libass and HarfBuzz were compiled against
# SDL2_ttf's vendored FreeType headers and take their FT_* symbols from that
# same target here: one FreeType in libmain.so. Empty = the overlay's own ASS parser.
if(NUVIO_LIBASS)
  set(ASS_PREFIX "${NUVIO_LIBASS}/${ANDROID_ABI}/libass")
  if(NOT EXISTS "${ASS_PREFIX}/lib/libass.a")
    message(FATAL_ERROR "libass ausente em ${ASS_PREFIX} (rode tools/android/libass.sh)")
  endif()
  target_compile_definitions(main PRIVATE NV_ASS_LIBASS NV_ASS_NOVO)
  target_include_directories(main PRIVATE "${ASS_PREFIX}/include")
  target_link_libraries(main PRIVATE "${ASS_PREFIX}/lib/libass.a" "${ASS_PREFIX}/lib/libharfbuzz.a"
    "${ASS_PREFIX}/lib/libfribidi.a" freetype)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ASS_PREFIX}/.stamp")
endif()

# Motor P2P embutido (src/p2pmotor.h): nuvio-engine + libtorrent + OpenSSL,
# estaticos e ja compilados por tools/p2p-motor/build-android.sh. C++ dentro de
# um nucleo C: liga com o driver C++ e o libc++ estatico do ANDROID_STL.
if(NUVIO_P2P_MOTOR)
  set(P2P_LIB "${NUVIO_P2P_MOTOR}/lib/${ANDROID_ABI}")
  if(NOT EXISTS "${P2P_LIB}/libnuvio_engine.a")
    message(FATAL_ERROR "motor P2P ausente em ${P2P_LIB} (rode tools/p2p-motor/build-android.sh)")
  endif()
  enable_language(CXX)
  set_target_properties(main PROPERTIES LINKER_LANGUAGE CXX)
  target_compile_definitions(main PRIVATE NV_P2P_MOTOR)
  target_include_directories(main PRIVATE "${NUVIO_P2P_MOTOR}/include")
  target_link_libraries(main PRIVATE "${P2P_LIB}/libnuvio_engine.a"
    "${P2P_LIB}/libtorrent-rasterbar.a" "${P2P_LIB}/libssl.a" "${P2P_LIB}/libcrypto.a" c++experimental)
  target_link_options(main PRIVATE "-Wl,--gc-sections")
endif()

