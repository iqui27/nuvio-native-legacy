#!/usr/bin/env python3
# Regressão da #910: a faixa ASS embutida do Android precisa sair do cue de
# texto do Media3 e ir ao mkvass pelo TrackNumber real do Matroska.
from pathlib import Path
import re
import sys

raiz = Path(__file__).resolve().parent.parent
kt = (raiz / "android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt").read_text()
c = (raiz / "src/video_android.c").read_text()
faixas = (raiz / "src/faixas.c").read_text()

falhas = []
def ok(cond, nome):
    print(f"  {nome:<58} {'ok' if cond else 'FALHOU'}")
    if not cond: falhas.append(nome)

# Kotlin -> JNI: MIME real e Format.id numérico só de Matroska/WebM.
ok(re.search(r'external fun nativeFaixa\([^\n]*trilhaMkv: Int\)', kt) is not None,
   "JNI recebe a trilha MKV como argumento próprio")
ok('f.containerMimeType == MimeTypes.VIDEO_MATROSKA' in kt and 'MimeTypes.VIDEO_WEBM' in kt,
   "TrackNumber só é aceito em Matroska/WebM")
ok(re.search(r'idProprio\(f\)\?\.toIntOrNull\(\)\s*\?:\s*-1', kt) is not None and 'else f.id' in kt,
   "Format.id vira TrackNumber numérico")
ok('MimeTypes.APPLICATION_MEDIA3_CUES' in kt and 'f.codecs!!' in kt and
   re.search(r'nativeFaixa\(1,[^\n]+mimeLeg', kt) is not None,
   "MIME ASS original sai da transcodificação Media3")
ok(re.search(r'nativeFaixa\(0,[^\n]+,\s*-1\)', kt) is not None,
   "áudio não recebe trilha de legenda")

# JNI -> estado C: stream_id guarda o TrackNumber; ordinal não é falsificado.
ok('jint canais, jint trilhaMkv)' in c, "assinatura JNI do C acompanha o Kotlin")
ok('f->stream_id = trilhaMkv > 0 ? trilhaMkv : -1;' in c,
   "stream_id guarda o TrackNumber real")
ok('!strcmp(mm, "text/x-ssa")' in c and '"S_TEXT/ASS"' in c,
   "MIME SSA vira codec Matroska ASS")
ok('f->ordinalMkv = -1;' in c and 'tipo ? idx : -1' not in c,
   "índice da lista não é falsificado como ordinal")

# Escolha da faixa: Android exige a trilha real e chama mkvass_iniciar direto;
# sem isso um ordinal coincidente colheria outra TrackEntry.
trecho = faixas[faixas.index('static int vaiOverlay'):faixas.index('static const char *motivoTV')]
ok('#ifdef NV_ANDROID' in trecho and 'f->stream_id <= 0' in trecho,
   "overlay Android exige TrackNumber conhecido")
ok('mkvass_iniciar(video_url_atual(), f->stream_id);' in trecho,
   "mkvass recebe o TrackNumber direto")
ok('mkvass_iniciar_ordinal(video_url_atual(), ord);' in trecho,
   "caminho por ordinal continua fora do Android")

rede = (raiz / "src/rede.c").read_text()
mkvass = (raiz / "src/mkvass.c").read_text()
ok('rede_baixar_trecho_st_cab' in rede and 'strncasecmp(extras[i], "Range:", 6)' in rede,
   "Range com cabeçalhos preserva o intervalo pedido")
ok('video_cabecalhos()' in mkvass and 'rede_baixar_trecho_st_cab' in mkvass,
   "mkvass Android manda os cabeçalhos da fonte")
ok('snprintf(f->cabecalhos' in mkvass and 'snprintf(j->cabecalhos' in mkvass and
   'cabecalhosFonte' in mkvass,
   "cabeçalhos ficam congelados por geração")

sys.exit(1 if falhas else 0)
