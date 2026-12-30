package space.nuvio.nativelegacy;

import android.net.Uri;
import androidx.media3.common.C;
import androidx.media3.common.DataReader;
import androidx.media3.common.Format;
import androidx.media3.common.util.ParsableByteArray;
import androidx.media3.datasource.DataSource;
import androidx.media3.datasource.DataSpec;
import androidx.media3.extractor.*;
import androidx.media3.extractor.mkv.MatroskaExtractor;
import androidx.media3.extractor.text.DefaultSubtitleParserFactory;
import java.io.*;
import java.security.MessageDigest;
import java.util.*;

/** Adaptação de mkv-4k/ab/jvm/Matroska.java. Só o extrator decide quanto ler e onde saltar. */
public final class Extracao implements ExtractorOutput {
    private static final long TOTAL = 5_490_455_272L;
    private static final long CUES = TOTAL - 2_497L;
    private SeekMap mapa;
    private final Map<Integer, Faixa> faixas = new HashMap<>();
    private int fase;
    public final long[] posicao = new long[3], pedido = new long[3], resposta = new long[3],
            primeira = new long[3], lidos = new long[3], chamadas = new long[3], fim = new long[3];
    public long cursor, pts, tamanho, pos17;
    public String hash;

    private static void exigir(boolean valor, String nome) {
        if (!valor) throw new IllegalStateException(nome);
    }

    private final class Faixa implements TrackOutput {
        final int tipo;
        final ByteArrayOutputStream quadro = new ByteArrayOutputStream();
        Format formato;
        boolean recebida;

        Faixa(int tipo) { this.tipo = tipo; }

        @Override public void format(Format f) { formato = f; }

        @Override public int sampleData(DataReader d, int tamanho, boolean eof, int parte)
                throws IOException {
            byte[] b = new byte[Math.min(tamanho, 65_536)];
            int n = d.read(b, 0, b.length);
            if (n < 0 && !eof) throw new EOFException();
            if (n > 0) quadro.write(b, 0, n);
            return n;
        }

        @Override public void sampleData(ParsableByteArray d, int tamanho, int parte) {
            quadro.write(d.getData(), d.getPosition(), tamanho);
            d.skipBytes(tamanho);
        }

        @Override public void sampleMetadata(long tempo, int flags, int n, int offset, CryptoData c) {
            if (tipo == C.TRACK_TYPE_VIDEO && !recebida) {
                fim[2] = System.nanoTime();
                pts = tempo;
                tamanho = n;
                exigir(fase == 2 && n > 0 && quadro.size() == n && offset == 0, "amostra");
                exigir((flags & C.BUFFER_FLAG_KEY_FRAME) != 0, "quadro-chave");
            } else {
                quadro.reset();
            }
            recebida = true;
        }
    }

    @Override public TrackOutput track(int id, int tipo) {
        return faixas.computeIfAbsent(tipo, Faixa::new);
    }
    @Override public void endTracks() {}
    @Override public void seekMap(SeekMap m) { mapa = m; }

    public void ler(DataSource fonte, Uri uri, Runnable aposPrimeira) throws Exception {
        MatroskaExtractor ex = new MatroskaExtractor(new DefaultSubtitleParserFactory());
        PositionHolder destino = new PositionHolder();
        ex.init(this);
        try {
            for (fase = 0; fase < 3 && fim[2] == 0; fase++) {
                long pos = posicao[fase];
                try {
                    long n = fonte.open(new DataSpec.Builder().setUri(uri).setPosition(pos).build());
                    exigir(n == TOTAL - pos, "comprimento");
                    DataReader contador = (b, o, pedidoAtual) -> {
                        int r = fonte.read(b, o, pedidoAtual);
                        if (r > 0) {
                            if (chamadas[fase]++ == 0) {
                                primeira[fase] = System.nanoTime();
                                pedido[fase] = pedidoAtual;
                                resposta[fase] = r;
                                if (fase == 0) aposPrimeira.run();
                            }
                            lidos[fase] += r;
                        }
                        return r;
                    };
                    DefaultExtractorInput input = new DefaultExtractorInput(contador, pos, pos + n);
                    if (fase == 0) {
                        exigir(ex.sniff(input), "sniff");
                        input.resetPeekPosition();
                    }
                    for (int i = 0; i < 128 && fim[2] == 0; i++) {
                        int resultado = ex.read(input, destino);
                        if (resultado == Extractor.RESULT_SEEK) {
                            exigir(fase < 2, "salto adicional");
                            fim[fase] = System.nanoTime();
                            posicao[fase + 1] = destino.position;
                            if (fase == 0) cursor = input.getPosition();
                            break;
                        }
                        exigir(resultado == Extractor.RESULT_CONTINUE, "fim prematuro");
                    }
                    exigir(fim[fase] > 0, "sem progresso");
                } finally {
                    fonte.close();
                }
            }
        } finally {
            ex.release();
        }
        exigir(posicao[1] == CUES && posicao[2] > 0 && posicao[2] < CUES, "saltos");
        exigir(mapa != null && mapa.isSeekable(), "indice");
        pos17 = mapa.getSeekPoints(17_250_000L).first.position;
        Faixa v = faixas.get(C.TRACK_TYPE_VIDEO);
        Format a = faixas.get(C.TRACK_TYPE_AUDIO).formato;
        exigir(v.recebida && v.formato.width == 3840 && v.formato.height == 2160
                && "video/avc".equals(v.formato.sampleMimeType), "video");
        exigir(a.sampleRate == 48_000 && a.channelCount == 2
                && "audio/mp4a-latm".equals(a.sampleMimeType), "audio");
        // Fora do intervalo medido e depois do encerramento da conexão.
        hash = HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256")
                .digest(v.quadro.toByteArray()));
    }
}
