#!/bin/bash
# Icones dos AJUSTES, do Lucide (lucide.dev, licenca ISC — texto em
# deploy/app/art/icones/lucide/LICENSE).
#
# POR QUE EXISTE: os Ajustes usavam os mesmos seis ou sete PNG do app web para
# tudo ("aspecto" era Cartazes, Diagnostico, memoria, veu e o destaque; o
# "menu_settings" era idioma, tema, versao e envio de registro). O dono pediu
# (25/09/2026) icones que digam o que a linha e. O Lucide tem desenho para
# quase tudo e UM so estilo — traco 2 em grade 24, ponta e junta redondas —,
# entao a tela inteira fica com o mesmo peso de linha.
#
# O QUE FAZ, nesta ordem:
#   1. baixa cada SVG da TAG fixa $TAG (nao de main: o desenho de main muda sem
#      aviso e o PNG deixaria de bater com o SVG guardado) para
#      deploy/app/art/icones/lucide/<nome>.svg, SEM EDITAR — o arquivo e o do
#      upstream, e e a prova de origem;
#   2. rasteriza em deploy/app/art/icones/aj_<nome>.png, 128x128, BRANCO sobre
#      transparente, forma no ALFA (gfx_icone tinge pelo alfa — ver gfx.h).
#
# Rasterizacao: o mesmo caminho do svg2png original de gfx.h (currentColor ->
# branco, width/height injetados, sips), so que a 512 e reduzido a 128 com
# filtro box pelo ImageMagick: a borda do traco sai com alfa limpo em vez do
# degrau do sips a 128. Nenhum padding extra: a grade 24 do Lucide ja deixa
# ~2/24 de respiro, e o glifo sai com caixa de ~108 px — a mesma de play.png,
# addon.png e episodios.png, que e o que faz o peso optico casar.
#
# O prefixo aj_ separa estes dos PNG que outras telas usam (menu, player,
# detalhe): trocar um icone aqui nunca muda outra tela.
#
# Uso: bash tools/icones-lucide.sh            (baixa e rasteriza)
#      bash tools/icones-lucide.sh --offline  (so rasteriza os SVG guardados)
# Precisa de: curl, sips (macOS), magick.
set -e
cd "$(dirname "$0")/.."

TAG="1.48.0"
BASE="https://raw.githubusercontent.com/lucide-icons/lucide/$TAG/icons"
DIR="deploy/app/art/icones"
SVG="$DIR/lucide"

# Um nome por linha. Nos Ajustes o icone mora SO nas nove categorias e nos
# cabecalhos dos grupos recolhiveis (TELA[] em src/ajustes.c) — as linhas nao
# tem icone desde o merge da 1.5 (feat/ajustes-ux), e os ~60 desenhos por
# opcao sairam da lista. fileiras.c usa house/folders/puzzle na folha de
# fileiras. O menu do cartaz (ctxmenu.c) usa info/library/eye/eye-off/users/
# x/rows-3/folders, o traco do mockup "ilha" tela 7.
NOMES="
gallery-horizontal-end gallery-vertical rocket laugh siren ghost ticket popcorn cassette-tape disc-3 flag
circle-play columns-2 pin-off file-text folders house
images info layout-dashboard monitor-cog palette panel-top plug puzzle
rotate-ccw-clock rows-3 star user-round mic keyboard smartphone shuffle undo-2
rotate-cw x library eye eye-off users
clock triangle-alert tv-minimal-play calendar download wifi-off wifi link-2-off
cloud megaphone bookmark music
clapperboard languages search chevron-right check plus minus memory-stick delete space
activity gauge zap database
arrow-up-down heart moon sun-dim
arrow-up arrow-down pencil
pause send scroll-text server-crash shield-check shield-off cloud-check cpu log-out
panel-left list-x bell audio-lines layers type sliders-horizontal book-open user-plus
alarm-clock badge-check captions chart-column chevrons-down circle-check circle-dot compass droplet feather film funnel globe image image-plus inbox key key-round layout-list life-buoy link list-ordered list-video loader log-in map maximize-2 menu message-square monitor-play mouse-pointer move-horizontal pause picture-in-picture-2 play quote send server settings-2 shield sparkle stethoscope telescope thumbs-up unlink wand sparkles corner-up-left book-open-text
pipette blend spotlight paint-roller
trophy crosshair circle contrast hexagon ribbon
lock lock-open lock-keyhole corner-down-left bell-ring bookmark-x folder-input circle-minus folder cloud-off circle-help step-forward circle-slash chevron-left
ellipsis
hard-drive volume-2 volume-x package tag radio-tower newspaper
tv layout-grid unplug chevron-down chevron-up arrow-left arrow-right
bug crop repeat wand-sparkles network contact gamepad-2 scale square-dashed bold terminal
farol
mail mail-warning qr-code server-off timer-off circle-alert loader-circle
smile list-plus check-check layout-template thumbs-down
list-music copy-plus circle-user
cake map-pin id-card drama
image-off file-pen dices
search-x clock-3 calendar-range list-checks folder-lock eye-closed blocks
usb monitor-x calendar-clock calendar-plus calendar-x skip-back arrow-up-right layout-panel-left
library-big triangle diamond notebook-pen
bell-off bell-plus calendar-check
columns-3 panels-top-left users-round
rectangle-horizontal bookmark-plus scan-line list-filter save-off dice-3
headphones cable panel-bottom message-square-text expand award target corner-down-right arrow-big-up arrow-big-up-dash filter-x heart-pulse radar router
git-compare circle-x chart-gantt rectangle-vertical
target
link-2 vote
a-large-small align-center align-left align-vertical-space-between app-window arrow-down-a-z
arrow-down-to-line arrow-down-wide-narrow arrow-left-right arrow-right-left arrow-up-to-line
audio-waveform baby badge ban bot box brain brush building-2 calendar-days calendar-off captions-off
chart-no-axes-column chart-no-axes-gantt cherry chevrons-left chevrons-right chevrons-up-down
circle-check-big circle-dashed circle-stop clipboard-list clock-12 cloud-fog cloud-upload copy
copy-check copy-minus database-zap droplets ear ear-off equal equal-not eraser external-link
fast-forward file-audio file-video filter fingerprint flame flame-kindling flask-conical
flask-conical-off focus folder-down folder-heart folder-minus folder-open gallery-horizontal
gallery-horizontal-end gallery-vertical-end gem gift git-branch git-merge grid-2x2 grid-3x3 group
hand handshake hard-drive-upload hash headphone-off heart-handshake heart-off history hourglass
house-plug image-play lightbulb lightbulb-off list list-end list-restart maximize message-square-off
messages-square mic-off mic-vocal minimize monitor monitor-smartphone mouse-pointer-click
move-vertical notepad-text-dashed package-check package-minus package-open package-plus package-x
paintbrush panel-left-close panel-right pen-line pen-tool pencil-line picture-in-picture pin
plug-zap popcorn power proportions radio redo-2 refresh-ccw refresh-cw refresh-cw-off regex repeat-1
rewind rocket rotate-ccw route route-off ruler satellite-dish save scaling scan scan-search
search-check settings share-2 shopping-bag shrink sigma skip-forward speaker spline square star-half
star-off sun sun-medium swords tags text text-cursor ticket timer timer-reset trash-2 tv-minimal
unfold-horizontal unfold-vertical ungroup user user-check user-minus user-round-check user-round-cog
user-round-x user-search user-x video-off volleyball wallpaper waves waypoints weight wrench zap-off
zoom-in zoom-out sofa
"
# DESENHO PROPRIO, no MESMO estilo (grade 24, traco 2, ponta e junta redondas):
# o Lucide nao tem farol. O SVG mora em $SVG ao lado dos do upstream, nao e
# baixado e passa pela mesma rasterizacao. "farol" e o icone do Farol na ilha
# (issue 20, ilhasinais.c): a lanterna, a torre com a faixa, a base e os raios.
# "smile" e do Lucide 1.48.0, mas a arvore icons/ da tag nao tem o arquivo (so
# o pacote lucide-static@1.48.0 publica icons/smile.svg): o SVG guardado veio
# de la, sem editar, e nao e baixado de novo.
LOCAIS="farol smile align-left align-center building-2 file-audio file-video filter fingerprint history text trash-2 waves"
# A linha "headphones cable ..." e dos AJUSTES em ilhas (Fluxo 08, 22/12): icones
# dos topicos e das previas. SVG da tag 1.48.0 transcritos a mao.
# A linha "library-big triangle diamond notebook-pen" e da BIBLIOTECA (fluxo 06):
# a pilula do cabecalho, Jellyfin e Emby no seletor de fontes e a nota de B4.
# SVG da tag transcritos a mao, como a trava.
# A linha "columns-3 panels-top-left users-round" e do FLUXO 04 (overlay do Sense,
# 22/12): Abrir no Comparar (UWCYc), Personalizar o inicio (rfEqe) e A dois
# (JJRj8). SVG da tag 1.48.0 transcritos a mao.
# "rectangle-horizontal bookmark-plus scan-line list-filter" e do FLUXO 04 (D3-03, D4-05, O1-07,
# D8-05, O8-04): o estilo Paisagem, o vazio dos Salvos, o Diagnosticar da Saude, a gravacao que falhou e o dado do Explorar. SVG transcritos a mao da tag 1.48.0.
# A linha "git-compare circle-x ..." e do MENU DO CARTAO e do ESTILO DA FILEIRA da Home (M9 e ufo31;
# 22/12): Comparar com..., Tirar de Continuar assistindo, Linha do tempo e Pôster grande. SVG transcritos a mao.
# "target" e o Objetivo do Sense aberto da pausa (fluxo 08 S-27, 22/12). SVG da
# tag 1.48.0 transcrito a mao; so circulos, o PNG saiu dos tres aneis a 16x.
# A linha "list-music copy-plus circle-user" e do CINEMA B (fluxo 02, 17/12):
# Ver faixas e Salvar no Apple Music da secao Musica (CB-11/12), e
# a autora da resenha em Resenhas (CB-14). O "skip-back"
# (Anterior da Musica) ja vem na linha do Fluxo 05.
# A linha "usb bell-ring ..." e do FLUXO 05 completo (Onda 0, 16/12): pendrive
# timeshift (D-06), lembrete (E-04), limite de decodificador (M-04/05), agenda
# e agendamentos (D-01/E-01), voltar 30s (D-05), abrir detalhe e layouts.
# A linha "folder search-x ..." e do FLUXO 05 VOD (13/12): a pasta de cada
# categoria nas linhas e1x0M9 (V-03, V-11), o vazio da busca (qV5KP), a
# miniatura sem arte, e os icones das folhas Fontes e Pausa (V-19, V-20).
# Do "a-large-small" em diante, NOMES e do FLUXO 08 rodada 2: um icone por menu e
# por funcao dos Ajustes (src/ajustes_r2_icones.inc). Os doze depois de "smile"
# em LOCAIS vieram de lucide-static@1.48.0.
# A linha "smile list-plus check-check layout-template thumbs-down" e do FLUXO
# 02 (hero do titulo e "Mais opcoes", 30/11): o circular Avaliar, "Adicionar a
# uma lista", "Marcar como assistido", "Estilo da pagina" e o "Nao e pra mim".
# A linha que comeca em "clock" e da ILHA DO RELOGIO (02/10, mockup aprovado em design/ilha):
# os icones dos avisos (alerta, wifi, debrid baixando, Trakt desconectado...) e
# dos botoes dos modais (Depois, Salvar, Reconectar).
# A antepenultima e dos AJUSTES no Glass UI (03/10, mockup aprovado): Trailers e
# Idiomas com desenho proprio, a lupa e a seta das linhas, o "Salvo", o mais e
# o menos do editor numerico e a memoria de imagens.
# A penultima e do REGISTRO DO APP no Glass UI (03/10, logs-mockup.html): pausa,
# envio, painel vazio, erro do servidor, consentimento e o rastro de etapas.
# As duas ultimas sao do cartao de NOVIDADES DA 1.8.0 e do GUIA DE USO
# (ajustes_ux_guia_dados.inc, um icone por capitulo e por recurso) (03/10, mockup aprovado):
# os discos da lista, as pecas da previa, capitulos e recursos do guia.
# A linha "lock lock-open" e da TRAVA DE SERIE (travaui.c, detail.c; 06/10):
# o botao "Travar" e o selo da trava. SVG da tag 1.48.0 transcritos a mao.
# A linha "pipette blend spotlight paint-roller" e da REGUA de cores (05/10): um desenho por dinamica (Da arte,
# Gradiente, Imersiva, Textura), que antes mostravam todas a mesma miniatura.
# A linha "trophy" e da CACA (06/10, plano social-pessoal secao 8): o trofeu do
# aviso de conquista na ilha, a mira do "Cacar" e as cinco formas dos degraus
# (circulo, meia-lua, hexagono, estrela, fita) da legenda da tela Caca.
# A ultima e do "..." da pagina do titulo (06/10): o circular "Mais opcoes" que
# guarda trailer, Explorar, Trocar arte e Recomendar (src/detmais.h).
# A de baixo e do TEXTO DO ADDON na folha de fontes (07/10): os emojis do AIOStreams
# (💾 👤 🎞️ 🔊 🌐 ⚙️ ⚡ 📦 🏷️ ⏱️) viram estes icones — a TV nao tem emoji colorido.
# A linha "bell-off bell-plus calendar-check" e da AGENDA do FLUXO 02 (22/12,
# AG-01..AG-11): "Sem lembrete", ligar o lembrete no modal e o botao Hoje da
# barra do mes. SVG da tag 1.48.0 transcritos a mao, como os da trava.
# A linha "link-2 vote" e da ILHA na TV (fluxo 09, 22/12): Trakt reconectado
# (qmFBZ) e a enquete (M5YocL). SVG da tag 1.48.0 transcritos a mao.
# A linha "gallery-horizontal-end gallery-vertical ..." e da PAGINA DA COLECAO
# (24/12): exibicoes, generos e listas. SVG da tag 1.48.0 transcritos a mao.
# Conferencia: todo aj_* citado em src/ tem de estar em NOMES, e todo NOMES
# tem de ser citado — senao sobra PNG morto no pacote ou falta icone na tela
# (gfx_icone falha em silencio).

mkdir -p "$SVG"
if [ "$1" != "--offline" ]; then
  curl -fsSL -o "$SVG/LICENSE" "https://raw.githubusercontent.com/lucide-icons/lucide/$TAG/LICENSE"
  for n in $NOMES; do
    case " $LOCAIS " in *" $n "*) continue ;; esac
    curl -fsSL -o "$SVG/$n.svg" "$BASE/$n.svg" || { echo "icones-lucide: $n nao existe em $TAG" >&2; exit 1; }
  done
fi

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
for n in $NOMES; do
  sed -e 's/currentColor/#ffffff/g' -e 's/width="24"/width="512"/' \
      -e 's/height="24"/height="512"/' "$SVG/$n.svg" > "$TMP/a.svg"
  sips -s format png "$TMP/a.svg" --out "$TMP/a.png" >/dev/null
  magick "$TMP/a.png" -alpha extract -filter Box -resize 128x128 "$TMP/m.png"
  magick -size 128x128 xc:white "$TMP/m.png" -alpha off -compose CopyOpacity \
    -composite -strip -define png:color-type=6 "$DIR/aj_$n.png"
done

# Sobra de uma lista anterior: sai, para o pacote nao levar icone que ninguem usa.
for f in "$DIR"/aj_*.png "$SVG"/*.svg; do
  n=$(basename "$f"); n=${n#aj_}; n=${n%.png}; n=${n%.svg}
  case " $(echo $NOMES) " in *" $n "*) ;; *) rm -f "$f"; echo "icones-lucide: removido $f" ;; esac
done

USADOS=$(grep -ho '"aj_[a-z0-9-]*"' src/*.c src/*.inc | tr -d '"' | sed 's/^aj_//' | sort -u)
FALHA=0
for n in $USADOS; do
  case " $(echo $NOMES) " in *" $n "*) ;; *) echo "icones-lucide: src/ usa aj_$n, que nao esta em NOMES" >&2; FALHA=1 ;; esac
done
for n in $NOMES; do
  printf '%s\n' "$USADOS" | grep -qx "$n" || { echo "icones-lucide: aj_$n nao e usado em src/" >&2; FALHA=1; }
done
[ "$FALHA" = 0 ] || exit 1
echo "icones-lucide: $(echo $NOMES | wc -w | tr -d ' ') icones em $DIR/aj_*.png (Lucide $TAG)"
