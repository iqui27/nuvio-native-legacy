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
import java.util.function.IntSupplier;

/** Testa o ciclo de vida das DataSources separadamente do ExoPlayer e do decoder. */
public final class ExtracaoSalto implements ExtractorOutput {
    public static final class Amostra {
        public long instante, pts, bytes;
        public int ordem;
        public byte[] conteudo;
    }

    public static final class Fase {
        public long alvo, inicio, primeira, bytes, posicao, mapaUs, cursor = -1;
        public int noIndice = -1;
        public boolean guardou, reutilizou;
        public final List<Long> saltos = new ArrayList<>();
        public final List<Amostra> amostras = new ArrayList<>();
        public int limite() { return alvo == 0 ? 24 : 1; }

        // Calculado só após todas as medições. Inclui a ordem e os tempos,
        // pois quadros B podem chegar com PTS fora de ordem.
        public String sequencia(int n) throws Exception {
            MessageDigest md = MessageDigest.getInstance("SHA-256");
            for (int i = 0; i < n; i++) {
                Amostra a = amostras.get(i);
                md.update(ByteBuffer.allocate(12).putLong(a.pts).putInt(a.conteudo.length).array());
                md.update(a.conteudo);
            }
            return HexFormat.of().formatHex(md.digest());
        }
    }

    public interface Controle {
        void indiceAberto() throws InterruptedException;
        void encerrada() throws InterruptedException;
    }

    public final List<Fase> fases = new ArrayList<>();
    private final DataSource.Factory fabrica;
    private final DataSource principal;
    private final Uri uri;
    private final long total;
    private final boolean manter;
    private final Controle controle;
    private final IntSupplier ativos;
    private Fase atual;
    private SeekMap mapa;
    private final Map<Integer, Faixa> faixas = new HashMap<>();

    public ExtracaoSalto(DataSource.Factory fabrica, Uri uri, long total, boolean manter,
                         Controle controle, IntSupplier ativos) {
        this.fabrica = fabrica;
        this.principal = fabrica.createDataSource();
        this.uri = uri;
        this.total = total;
        this.manter = manter;
        this.controle = controle;
        this.ativos = ativos;
    }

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
            if (tipo == C.TRACK_TYPE_VIDEO) {
                long instante = System.nanoTime();
                exigir(offset == 0 && n > 0 && quadro.size() == n, "tamanho");
                if (atual.amostras.isEmpty()) {
                    exigir((flags & C.BUFFER_FLAG_KEY_FRAME) != 0, "quadro-chave");
                }
                Amostra a = new Amostra();
                a.instante = instante;
                a.ordem = atual.amostras.size() + 1;
                a.bytes = atual.bytes;
                a.pts = tempo;
                a.conteudo = quadro.toByteArray();
                atual.amostras.add(a);
            }
            quadro.reset();
        }
    }

    @Override public TrackOutput track(int id, int tipo) { return faixas.computeIfAbsent(tipo, Faixa::new); }
    @Override public void endTracks() {}
    @Override public void seekMap(SeekMap m) { mapa = m; }

    private final class Trecho implements Closeable {
        final DataSource fonte;
        final long inicio;
        long posicao;
        DefaultExtractorInput entrada;

        Trecho(DataSource fonte, long pos) {
            this.fonte = fonte;
            inicio = posicao = pos;
        }

        void abrir() throws IOException {
            // ProgressiveMediaPeriod.ExtractingLoadable.buildDataSpec, Media3 1.8.0.
            DataSpec pedido = new DataSpec.Builder().setUri(uri).setPosition(inicio).setKey(null)
                    .setFlags(DataSpec.FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN
                            | DataSpec.FLAG_ALLOW_CACHE_FRAGMENTATION)
                    .setHttpRequestHeaders(Map.of("Icy-MetaData", "1")).build();
            long n = fonte.open(pedido);
            if (n != total - inicio) throw new IOException("comprimento");
            exigir(uri.toString().equals(String.valueOf(fonte.getUri())), "origem inesperada");
            DataReader contador = (b, o, tamanho) -> {
                int r = fonte.read(b, o, tamanho);
                if (r > 0) {
                    if (atual.bytes == 0) atual.primeira = System.nanoTime();
                    posicao += r;
                    atual.bytes += r;
                }
                return r;
            };
            entrada = new DefaultExtractorInput(contador, inicio, inicio + n);
        }

        boolean alinhado(long destino) {
            return entrada != null && entrada.getLength() == total && entrada.getPosition() == destino
                    && entrada.getPeekPosition() == destino && posicao == destino
                    && uri.toString().equals(String.valueOf(fonte.getUri()));
        }

        @Override public void close() throws IOException { fonte.close(); }
    }

    private void ler(MatroskaExtractor ex) throws Exception {
        PositionHolder h = new PositionHolder();
        Trecho ativo = null;
        Trecho guardado = null;
        long pos = atual.posicao;
        try {
            for (int i = 0; i < 1024 && atual.amostras.size() < atual.limite(); i++) {
                if (Thread.currentThread().isInterrupted()) throw new InterruptedException();
                if (ativo == null) {
                    // N reabre a mesma DataSource. Só S cria uma irmã para o índice.
                    ativo = new Trecho(guardado == null ? principal : fabrica.createDataSource(), pos);
                    ativo.abrir();
                    if (atual.alvo == 0 && atual.saltos.isEmpty()) {
                        exigir(ex.sniff(ativo.entrada), "sniff");
                        ativo.entrada.resetPeekPosition();
                    } else if (atual.alvo == 0 && atual.saltos.size() == 1) {
                        atual.noIndice = ativos.getAsInt();
                        controle.indiceAberto();
                    }
                }
                int resultado = ex.read(ativo.entrada, h);
                if (resultado == Extractor.RESULT_CONTINUE) continue;
                exigir(resultado == Extractor.RESULT_SEEK, "fim precoce");
                pos = h.position;
                exigir(pos >= 0 && pos < total && atual.saltos.size() < 4, "salto inválido");
                atual.saltos.add(pos);
                if (atual.alvo == 0 && atual.saltos.size() == 1) {
                    atual.cursor = ativo.entrada.getPosition();
                    // Nenhuma informação do layout da mídia determina o salto.
                    // Só suspenda o cabeçalho inteiro antes de entregar vídeo.
                    if (manter && atual.amostras.isEmpty() && ativo.inicio == 0
                            && pos > atual.cursor && ativo.alinhado(atual.cursor)) {
                        guardado = ativo;
                        ativo = null;
                        atual.guardou = true;
                        continue;
                    }
                }
                boolean voltar = guardado != null && atual.saltos.size() == 2
                        && pos == atual.cursor && guardado.alinhado(pos)
                        && ativo.alinhado(total);
                ativo.close();
                ativo = null;
                if (voltar) {
                    // Nenhum seek explícito do usuário passa por esta transição.
                    ativo = guardado;
                    guardado = null;
                    atual.reutilizou = true;
                } else if (guardado != null) {
                    guardado.close();
                    guardado = null;
                }
            }
            exigir(atual.amostras.size() == atual.limite(), "amostra ausente");
        } finally {
            // Vale também se open, sniff, read ou a espera de controle falhar.
            try {
                if (ativo != null) ativo.close();
            } finally {
                if (guardado != null) guardado.close();
            }
        }
    }

    public void executar(boolean testarBusca, long[] clusters) throws Exception {
        MatroskaExtractor ex = new MatroskaExtractor(new DefaultSubtitleParserFactory());
        ex.init(this);
        try {
            long[] alvos = testarBusca ? new long[] {0, 17_250_000, 24_250_000, 47_250_000} : new long[] {0};
            for (long alvo : alvos) {
                atual = new Fase();
                fases.add(atual);
                atual.alvo = alvo;
                atual.inicio = System.nanoTime();
                if (alvo != 0) {
                    SeekPoint p = mapa.getSeekPoints(alvo).first;
                    atual.posicao = p.position;
                    atual.mapaUs = p.timeUs;
                    exigir(p.position == clusters[(int) (alvo / 1_000_000)], "Cluster incorreto");
                    for (Faixa f : faixas.values()) f.quadro.reset();
                    ex.seek(p.position, p.timeUs);
                }
                ler(ex);
                exigir(mapa != null && mapa.isSeekable() && mapa.getDurationUs() >= 48_000_000, "mapa");
                if (alvo != 0) exigir(atual.amostras.get(0).pts == atual.mapaUs && atual.mapaUs <= alvo, "PTS");
                controle.encerrada();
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
