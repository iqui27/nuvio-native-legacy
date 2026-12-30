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
import java.nio.ByteBuffer;
import java.security.MessageDigest;
import java.util.*;

/** Recebe as amostras comprimidas na ordem do extrator. Não simula o decoder. */
public final class ExtracaoBloco implements ExtractorOutput {
    private static final long[] ALVOS = {0, 1_000_000, 1_500_000, 2_500_000, 5_000_000};
    private static final class Referencia {
        final long[] pts;
        final long[] cobertura;
        Referencia(DataInputStream in) throws IOException {
            int n = in.readInt();
            pts = new long[n];
            cobertura = new long[n];
            for (int i = 0; i < n; i++) {
                pts[i] = in.readLong();
                cobertura[i] = in.readLong();
            }
        }
    }
    private static final Referencia VIDEO;
    private static final Referencia AUDIO;
    static {
        try (DataInputStream in = new DataInputStream(new BufferedInputStream(new FileInputStream("ordem.bin")))) {
            VIDEO = new Referencia(in);
            AUDIO = new Referencia(in);
            if (in.read() != -1) throw new IOException("sobra na referência");
        } catch (IOException e) { throw new ExceptionInInitializerError(e); }
    }

    private record Amostra(int tipo, long pts, int flags, byte[] conteudo) {}
    public static final class Marco {
        public long alvo, instante, bytes, videoUs, audioUs, ptsVideo;
        public int videos, audios;
    }

    public long inicio, primeira, bytes, termino, fechado, cursor = -1;
    public final List<Marco> marcos = new ArrayList<>();
    public final List<Long> saltos = new ArrayList<>();
    private final List<Amostra> amostras = new ArrayList<>();
    private final Faixa video = new Faixa(C.TRACK_TYPE_VIDEO, VIDEO);
    private final Faixa audio = new Faixa(C.TRACK_TYPE_AUDIO, AUDIO);
    private SeekMap mapa;

    public String sequencia(Marco m) throws Exception {
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        ByteBuffer cabecalho = ByteBuffer.allocate(20);
        for (int i = 0; i < m.videos + m.audios; i++) {
            Amostra a = amostras.get(i);
            cabecalho.clear();
            md.update(cabecalho.putInt(a.tipo).putLong(a.pts).putInt(a.flags).putInt(a.conteudo.length).array());
            md.update(a.conteudo);
        }
        return HexFormat.of().formatHex(md.digest());
    }

    public String primeiraVideo() throws Exception {
        for (Amostra a : amostras) {
            if (a.tipo == C.TRACK_TYPE_VIDEO)
                return HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(a.conteudo));
        }
        throw new IllegalStateException("vídeo ausente");
    }

    private static void exigir(boolean ok, String motivo) {
        if (!ok) throw new IllegalStateException(motivo);
    }

    private final class Faixa implements TrackOutput {
        final int tipo;
        final Referencia ref;
        final ByteArrayOutputStream quadro = new ByteArrayOutputStream();
        final byte[] temporario = new byte[65_536];
        Format formato;
        int quantidade;
        long cobertura, pts;

        Faixa(int tipo, Referencia ref) { this.tipo = tipo; this.ref = ref; }

        @Override public void format(Format f) { formato = f; }
        @Override public int sampleData(DataReader d, int n, boolean eof, int parte) throws IOException {
            int lidos = d.read(temporario, 0, Math.min(n, temporario.length));
            if (lidos < 0 && !eof) throw new EOFException();
            if (lidos > 0) quadro.write(temporario, 0, lidos);
            return lidos;
        }
        @Override public void sampleData(ParsableByteArray d, int n, int parte) {
            quadro.write(d.getData(), d.getPosition(), n);
            d.skipBytes(n);
        }
        @Override public void sampleMetadata(long t, int flags, int n, int offset, CryptoData c) {
            long agora = System.nanoTime();
            exigir(offset == 0 && n > 0 && quadro.size() == n, "tamanho");
            if (tipo == C.TRACK_TYPE_VIDEO && quantidade == 0)
                exigir((flags & C.BUFFER_FLAG_KEY_FRAME) != 0, "primeiro vídeo sem acesso aleatório");
            if (ref.pts[quantidade] != t) throw new IllegalStateException("PTS " + tipo + "/" + quantidade
                    + " esperado " + ref.pts[quantidade] + " recebido " + t);
            pts = t;
            cobertura = ref.cobertura[quantidade++];
            amostras.add(new Amostra(tipo, t, flags, quadro.toByteArray()));
            quadro.reset();
            if (marcos.size() == ALVOS.length || video.quantidade == 0) return;
            long alvo = ALVOS[marcos.size()];
            if (alvo > 0 && Math.min(video.cobertura, audio.cobertura) < alvo) return;
            Marco m = new Marco();
            m.alvo = alvo;
            m.instante = agora;
            m.bytes = bytes;
            m.videos = video.quantidade;
            m.audios = audio.quantidade;
            m.videoUs = video.cobertura;
            m.audioUs = audio.cobertura;
            m.ptsVideo = video.pts;
            marcos.add(m);
        }
    }

    @Override public TrackOutput track(int id, int tipo) {
        if (tipo == C.TRACK_TYPE_VIDEO) return video;
        if (tipo == C.TRACK_TYPE_AUDIO) return audio;
        throw new IllegalStateException("trilha inesperada");
    }
    @Override public void endTracks() {}
    @Override public void seekMap(SeekMap m) { mapa = m; }

    public void ler(DataSource fonte, Uri uri, long total, long cues) throws IOException {
        MatroskaExtractor ex = new MatroskaExtractor(new DefaultSubtitleParserFactory());
        ex.init(this);
        try {
            long pos = 0;
            PositionHolder h = new PositionHolder();
            inicio = System.nanoTime();
            for (int parte = 0; parte < 3; parte++) {
                try {
                    DataSpec s = new DataSpec.Builder().setUri(uri).setPosition(pos).setKey(null)
                            .setFlags(DataSpec.FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN
                                    | DataSpec.FLAG_ALLOW_CACHE_FRAGMENTATION)
                            .setHttpRequestHeaders(Map.of("Icy-MetaData", "1")).build();
                    exigir(fonte.open(s) == total - pos, "comprimento");
                    exigir(uri.toString().equals(String.valueOf(fonte.getUri())), "origem");
                    DataReader contador = (b, o, n) -> {
                        int lidos = fonte.read(b, o, n);
                        if (lidos > 0) {
                            if (bytes == 0) primeira = System.nanoTime();
                            bytes += lidos;
                        }
                        return lidos;
                    };
                    DefaultExtractorInput entrada = new DefaultExtractorInput(contador, pos, total);
                    if (parte == 0) {
                        exigir(ex.sniff(entrada), "sniff");
                        entrada.resetPeekPosition();
                    }
                    for (int i = 0; i < 4096 && marcos.size() < ALVOS.length; i++) {
                        int resultado = ex.read(entrada, h);
                        if (resultado == Extractor.RESULT_CONTINUE) continue;
                        exigir(resultado == Extractor.RESULT_SEEK, "fim prematuro");
                        pos = h.position;
                        if (parte == 0) cursor = entrada.getPosition();
                        exigir(parte < 2 && pos == (parte == 0 ? cues : cursor), "destino do extrator");
                        saltos.add(pos);
                        break;
                    }
                    exigir(parte == 2 ? marcos.size() == ALVOS.length : saltos.size() == parte + 1, "sem progresso");
                } finally {
                    termino = System.nanoTime();
                    fonte.close();
                    fechado = System.nanoTime();
                }
            }
        } finally {
            ex.release();
        }
        exigir(mapa != null && mapa.isSeekable() && mapa.getDurationUs() >= 48_000_000, "mapa");
        exigir(video.formato.width == 3840 && video.formato.height == 2160
                && "video/avc".equals(video.formato.sampleMimeType), "vídeo");
        exigir(audio.formato.sampleRate == 48000 && audio.formato.channelCount == 2
                && "audio/mp4a-latm".equals(audio.formato.sampleMimeType), "áudio");
    }
}
