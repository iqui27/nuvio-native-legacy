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

/** Uma abertura e três saltos explícitos usando o mapa do próprio Media3. */
public final class ExtracaoFisica implements ExtractorOutput {
    public static final class Marco {
        public long alvo, inicio, primeira, fim, bytes, posicao, mapaUs, pts;
        public final List<Long> saltos = new ArrayList<>();
        public final List<Long> consumos = new ArrayList<>();
        public byte[] quadro;

        public String hash() throws Exception {
            return HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(quadro));
        }
    }

    public final List<Marco> marcos = new ArrayList<>();
    private Marco atual;
    private SeekMap mapa;
    private final Map<Integer, Faixa> faixas = new HashMap<>();

    private static void exigir(boolean ok, String nome) {
        if (!ok) throw new IllegalStateException(nome);
    }

    private final class Faixa implements TrackOutput {
        final int tipo;
        final ByteArrayOutputStream quadro = new ByteArrayOutputStream();
        Format formato;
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
            if (tipo == C.TRACK_TYPE_VIDEO && atual.fim == 0) {
                atual.fim = System.nanoTime();
                exigir(n == quadro.size() && n > 0 && offset == 0, "tamanho");
                exigir((flags & C.BUFFER_FLAG_KEY_FRAME) != 0, "quadro-chave");
                atual.pts = tempo;
                atual.quadro = quadro.toByteArray();
            }
            quadro.reset();
        }
    }

    @Override public TrackOutput track(int id, int tipo) {
        return faixas.computeIfAbsent(tipo, Faixa::new);
    }
    @Override public void endTracks() {}
    @Override public void seekMap(SeekMap m) { mapa = m; }

    private void lerAmostra(MatroskaExtractor ex, DataSource fonte, Uri uri, long total)
            throws IOException {
        PositionHolder destino = new PositionHolder();
        long pos = atual.posicao;
        for (int trecho = 0; trecho < 5 && atual.fim == 0; trecho++) {
            try {
                // ProgressiveMediaPeriod.ExtractingLoadable.buildDataSpec no Media3 1.8.0.
                long n = fonte.open(new DataSpec.Builder().setUri(uri).setPosition(pos).setKey(null)
                        .setFlags(DataSpec.FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN
                                | DataSpec.FLAG_ALLOW_CACHE_FRAGMENTATION)
                        .setHttpRequestHeaders(Map.of("Icy-MetaData", "1")).build());
                exigir(n == total - pos, "comprimento");
                DataReader contador = (b, o, pedido) -> {
                    int r = fonte.read(b, o, pedido);
                    if (r > 0) {
                        if (atual.bytes == 0) atual.primeira = System.nanoTime();
                        atual.bytes += r;
                    }
                    return r;
                };
                DefaultExtractorInput input = new DefaultExtractorInput(contador, pos, total);
                if (atual.alvo == 0 && trecho == 0) {
                    exigir(ex.sniff(input), "sniff");
                    input.resetPeekPosition();
                }
                for (int i = 0; i < 128 && atual.fim == 0; i++) {
                    int resultado = ex.read(input, destino);
                    if (resultado == Extractor.RESULT_SEEK) {
                        pos = destino.position;
                        exigir(pos >= 0 && pos < total, "posição");
                        atual.saltos.add(pos);
                        atual.consumos.add(atual.bytes);
                        break;
                    }
                    exigir(resultado == Extractor.RESULT_CONTINUE, "fim prematuro");
                }
                exigir(atual.fim > 0 || atual.saltos.size() == trecho + 1, "sem progresso");
            } finally {
                fonte.close();
            }
        }
        exigir(atual.fim > 0, "amostra ausente");
    }

    public void ler(DataSource fonte, Uri uri, long total, long[] clusters) throws Exception {
        MatroskaExtractor ex = new MatroskaExtractor(new DefaultSubtitleParserFactory());
        ex.init(this);
        try {
            for (long alvo : new long[] {0, 17_250_000, 24_250_000, 47_250_000}) {
                atual = new Marco();
                marcos.add(atual);
                atual.alvo = alvo;
                atual.inicio = System.nanoTime();
                if (alvo != 0) {
                    SeekPoint ponto = mapa.getSeekPoints(alvo).first;
                    atual.posicao = ponto.position;
                    atual.mapaUs = ponto.timeUs;
                    exigir(atual.posicao == clusters[(int) (alvo / 1_000_000)], "Cluster inesperado");
                    for (Faixa f : faixas.values()) f.quadro.reset();
                    ex.seek(atual.posicao, atual.mapaUs);
                }
                lerAmostra(ex, fonte, uri, total);
                exigir(mapa != null && mapa.isSeekable() && mapa.getDurationUs() >= 48_000_000, "mapa");
                if (alvo != 0) exigir(atual.pts == atual.mapaUs && atual.pts <= alvo, "PTS");
            }
        } finally {
            ex.release();
        }
        Format v = faixas.get(C.TRACK_TYPE_VIDEO).formato;
        Format a = faixas.get(C.TRACK_TYPE_AUDIO).formato;
        exigir(v.width == 3840 && v.height == 2160 && "video/avc".equals(v.sampleMimeType), "vídeo");
        exigir(a.sampleRate == 48000 && a.channelCount == 2
                && "audio/mp4a-latm".equals(a.sampleMimeType), "áudio");
    }
}
