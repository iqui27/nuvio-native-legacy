package playlab;

import static playlab.Reader.*;

import android.net.Uri;
import androidx.media3.common.C;
import androidx.media3.common.DataReader;
import androidx.media3.common.Format;
import androidx.media3.common.util.ParsableByteArray;
import androidx.media3.datasource.DataSource;
import androidx.media3.extractor.*;
import androidx.media3.extractor.mkv.MatroskaExtractor;
import androidx.media3.extractor.text.DefaultSubtitleParserFactory;
import java.io.*;
import java.util.*;


/** Drive the actual Media3 extractor. Reopen only at offsets chosen by the extractor. */
public class Matroska implements ExtractorOutput {
    SeekMap map;
    final Map<Integer, Track> tracks = new TreeMap<>();
    final List<Long> seeks = new ArrayList<>();
    class Track implements TrackOutput {
        int type, count;
        long pts;
        String sha;
        Format format;
        ByteArrayOutputStream frame = new ByteArrayOutputStream();
        Track(int type) {
            this.type = type;
        }
        public void format(Format f) {
            format = f;
        }
        public int sampleData(DataReader d, int length, boolean allow, int part)
                throws IOException {
            byte[] b = new byte[Math.min(length, 65536)];
            int n = d.read(b, 0, b.length);
            if (n < 0 && !allow)
                throw new EOFException();
            if (n > 0)
                frame.write(b, 0, n);
            return n;
        }
        public void sampleData(ParsableByteArray d, int length, int part) {
            frame.write(d.getData(), d.getPosition(), length);
            d.skipBytes(length);
        }
        public void sampleMetadata(
                long time, int flags, int size, int offset, TrackOutput.CryptoData crypto) {
            count++;
            if (count <= 1) {
                pts = time;
                require(size > 0 && size <= frame.size(), "size");
                try {
                    sha = Reader.sha(frame.toByteArray());
                } catch (Exception e) {
                    throw new RuntimeException(e);
                }
            }
            frame.reset();
        }
    }
    @Override
    public TrackOutput track(int id, int type) {
        return tracks.computeIfAbsent(type, Track::new);
    }
    @Override
    public void endTracks() {}
    @Override
    public void seekMap(SeekMap m) {
        map = m;
    }
    void one(String mode, String route, int index) throws Exception {
        String url = base + mode + "/" + route + ".mkv";
        boolean broken = mode.equals("echo")
                && (variant.equals("before")
                        || (variant.equals("after") && !route.equals("start")));
        DataSource.Factory f = factory();
        PositionHolder holder = new PositionHolder();
        MatroskaExtractor ex = new MatroskaExtractor(new DefaultSubtitleParserFactory());
        ex.init(this);
        long start = System.nanoTime();
        String status = "";
        String video = "", audio = "";
        long vpts = -1, apts = -1, pos17 = -1;
        try {
            long position = 0;
            for (int round = 0; round < 5; round++) {
                DataSource s = f.createDataSource();
                int result = -99;
                try {
                    long n = s.open(spec(url, position, C.LENGTH_UNSET));
                    require(n == TOTAL - position, "wrong media length");
                    DefaultExtractorInput input =
                            new DefaultExtractorInput(s, position, n + position);
                    if (round == 0) {
                        require(ex.sniff(input), "sniff");
                        input.resetPeekPosition();
                    }
                    for (int k = 0; k < 128; k++) {
                        result = ex.read(input, holder);
                        if (result == Extractor.RESULT_SEEK
                                || result == Extractor.RESULT_END_OF_INPUT)
                            break;
                        Track v = tracks.get(C.TRACK_TYPE_VIDEO),
                              a = tracks.get(C.TRACK_TYPE_AUDIO);
                        if (v != null && a != null && v.count > 0 && a.count > 0) {
                            require(v.format.width == 3840 && v.format.height == 2160
                                            && "video/avc".equals(v.format.sampleMimeType),
                                    "4K AVC");
                            require(a.format.sampleRate == 48000 && a.format.channelCount == 2
                                            && "audio/mp4a-latm".equals(a.format.sampleMimeType),
                                    "AAC stereo");
                            require(map != null && map.isSeekable(), "seekable");
                            require(seeks.size() == 2 && seeks.get(0) == INDEX, "index missing");
                            pos17 = map.getSeekPoints(17250000L).first.position;
                            video = v.sha;
                            audio = a.sha;
                            vpts = v.pts;
                            apts = a.pts;
                            status = "ok";
                            break;
                        }
                    }
                } finally {
                    s.close();
                }
                if (!status.isEmpty())
                    break;
                require(result == Extractor.RESULT_SEEK, "missing samples");
                position = holder.position;
                seeks.add(position);
            }
            require(!broken && status.equals("ok"), "unexpected outcome");
        } catch (IOException e) {
            if (!broken || failure(e) == null || !seeks.equals(List.of(INDEX)))
                throw e;
            status = "rejected_range";
        } finally {
            ex.release();
        }
        long end = System.nanoTime();
        permits();
        System.out.println(variant + "," + mode + "," + route + "," + index + "," + status + ","
                + ((end - start) / 1000) + "," + seeks.get(0) + ","
                + (seeks.size() > 1 ? seeks.get(1) : -1) + "," + pos17 + "," + vpts + "," + apts
                + "," + video + "," + audio);
    }
    public static void main(String[] args) throws Exception {
        variant = args[0];
        base = "http://127.0.0.1:" + Integer.parseInt(args[1]) + "/";
        int n = Integer.parseInt(args[2]);
        System.out.println("reader,mode,route,iteration,result,elapsed_us,first_seek,second_seek,"
                           + "seek_17s,video_us,audio_us,first_video_sha,first_audio_sha");
        for (String mode : new String[] {"clip", "echo"})
            for (String route : new String[] {"start", "direct", "same"})
                for (int i = 1; i <= n; i++) new Matroska().one(mode, route, i);
        System.err.println("budget=" + budget.snapshot() + " free=" + budget.available());
    }
}
