package space.nuvio.nativelegacy;

import androidx.media3.common.C;
import androidx.media3.common.DataReader;
import androidx.media3.common.Format;
import androidx.media3.common.util.ParsableByteArray;
import androidx.media3.extractor.*;
import androidx.media3.extractor.mp4.FragmentedMp4Extractor;
import androidx.media3.extractor.text.DefaultSubtitleParserFactory;
import java.io.IOException;
import java.lang.reflect.Constructor;

/** O extrator real decide as leituras. O laboratório só registra entrada, posição e formatos. */
public final class ExtratorInit implements ExtractorOutput, AutoCloseable {
    private final Extractor ex;
    public int formatos, passos, fimFaixas;
    public long posicao;
    public String mime = "-";

    public ExtratorInit() throws ReflectiveOperationException {
        ex = novo();
        ex.init(this);
    }
    private static Extractor novo() throws ReflectiveOperationException {
        DefaultSubtitleParserFactory parser = new DefaultSubtitleParserFactory();
        for (Constructor<?> c : FragmentedMp4Extractor.class.getConstructors()) {
            if (c.getParameterCount() == 1 && c.getParameterTypes()[0].isInstance(parser)) {
                return (Extractor)c.newInstance(parser);
            }
        }
        return FragmentedMp4Extractor.class.getConstructor().newInstance();
    }
    @Override public TrackOutput track(int id, int tipo) {
        return new TrackOutput() {
            @Override public void format(Format f) {
                if (tipo == C.TRACK_TYPE_AUDIO || tipo == C.TRACK_TYPE_VIDEO) {
                    formatos++;
                    mime = f.sampleMimeType;
                }
            }
            @Override public int sampleData(DataReader d, int n, boolean eof, int parte) {
                throw new IllegalStateException("A inicialização recebeu uma amostra");
            }
            @Override public void sampleData(ParsableByteArray d, int n, int parte) {
                throw new IllegalStateException("A inicialização recebeu dados de mídia");
            }
            @Override public void sampleMetadata(long t, int flags, int n, int offset, CryptoData d) {
                throw new IllegalStateException("A inicialização recebeu metadados de amostra");
            }
        };
    }
    @Override public void endTracks() { fimFaixas++; }
    @Override public void seekMap(SeekMap mapa) {}
    public void ler(DataReader leitor, long de, long tamanho) throws IOException {
        DefaultExtractorInput entrada = new DefaultExtractorInput(leitor, de,
            tamanho == C.LENGTH_UNSET ? tamanho : de + tamanho);
        PositionHolder alvo = new PositionHolder();
        for (int i = 0; i < 2048; i++) {
            int tipo;
            passos++;
            try { tipo = ex.read(entrada, alvo); }
            finally { posicao = entrada.getPosition(); }
            if (tipo == Extractor.RESULT_END_OF_INPUT) return;
            if (tipo == Extractor.RESULT_SEEK) throw new IllegalStateException("Busca no init");
        }
        throw new IllegalStateException("Leitura sem progresso");
    }
    @Override public void close() { ex.release(); }
}
