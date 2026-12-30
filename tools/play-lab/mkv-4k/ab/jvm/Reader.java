package playlab;

import android.net.Uri;
import androidx.media3.common.C;
import androidx.media3.datasource.DataSource;
import androidx.media3.datasource.DataSpec;
import androidx.media3.datasource.DefaultHttpDataSource;
import java.io.IOException;
import java.security.MessageDigest;
import java.util.HexFormat;
import java.util.Map;
import java.util.concurrent.*;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.Response;
import space.nuvio.nativelegacy.*;


/** Use a fresh factory per session. The head and the index must share its resource identity. */
public final class Reader {
    static final long TOTAL = 5490455272L, INDEX = TOTAL - 2497;
    static final int HEAD = 9 * 1024 * 1024;
    static final String INDEX_SHA = System.getProperty("lab.index.sha256");
    static String base;
    static String variant;
    static byte[] expectedHead, expectedTail;
    static final MediaHttpBudget budget = MediaHttpBudget.INSTANCE;

    static DataSource.Factory factory() {
        return new ParaleloDataSource.Factory(null, Map.of(), new DefaultHttpDataSource.Factory(),
                null, 0L, new SessaoSemRange(), null, null);
    }
    static DataSpec spec(String url, long pos, long length) {
        return new DataSpec.Builder()
                .setUri(Uri.parse(url))
                .setPosition(pos)
                .setLength(length)
                .build();
    }
    static void require(boolean c, String what) {
        if (!c)
            throw new AssertionError(what);
    }
    static String sha(byte[] buf) throws Exception {
        return HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(buf));
    }
    static byte[] reference(OkHttpClient ok, String url, long pos, int length) throws Exception {
        long end = pos + length - 1;
        Request req =
                new Request.Builder().url(url).header("Range", "bytes=" + pos + "-" + end).build();
        try (Response res = ok.newCall(req).execute()) {
            require(res.code() == 206, "reference status");
            require(("bytes " + pos + "-" + end + "/" + TOTAL).equals(res.header("Content-Range")),
                    "reference range");
            byte[] buf = res.body().bytes();
            require(buf.length == length, "reference length");
            return buf;
        }
    }
    static void read(DataSource s, String url, long pos, byte[] expected, boolean bounded)
            throws Exception {
        try {
            long got = s.open(spec(url, pos, bounded ? expected.length : C.LENGTH_UNSET));
            require(got == expected.length, "open length " + got);
            byte[] buf = new byte[65536];
            int count = 0;
            while (count < expected.length) {
                int n = s.read(buf, 0, buf.length);
                require(n > 0 && n <= expected.length - count, "read size " + n);
                require(java.util.Arrays.equals(buf, 0, n, expected, count, count + n),
                        "changed buffer " + count);
                count += n;
            }
            require(s.read(buf, 0, 1) == C.RESULT_END_OF_INPUT, "missing EOF");
        } finally {
            s.close();
        }
    }
    static String failure(IOException e) {
        String tail = null;
        for (Throwable t = e; t != null; t = t.getCause()) {
            if (t.getMessage() != null
                    && t.getMessage().startsWith(
                            "Content-Range invalido para 5490452775-5491501350"))
                tail = t.getMessage();
        }
        return tail;
    }
    static String one(String mode, String route, int index) throws Exception {
        String url = base + mode + "/" + route + ".mkv";
        boolean broken = mode.equals("echo")
                && (variant.equals("before")
                        || (variant.equals("after") && !route.equals("start")));
        DataSource.Factory f = factory();
        long start = System.nanoTime();
        read(f.createDataSource(), url, 0, expectedHead, true);
        long middle = System.nanoTime();
        String status = "ok";
        try {
            read(f.createDataSource(), url, INDEX, expectedTail, false);
            require(!broken, "old client did not fail");
        } catch (IOException e) {
            if (!broken || failure(e) == null)
                throw e;
            status = "rejected_range";
        }
        long end = System.nanoTime();
        return variant + "," + mode + "," + route + "," + index + "," + status + ","
                + ((middle - start) / 1000) + "," + ((end - middle) / 1000);
    }
    // The network worker decrements active before releasing its semaphore.
    // Wait for two complete snapshots before testing the next session.
    static void permits() throws Exception {
        int consecutive = 0;
        for (int k = 0; k < 400 && consecutive < 2; k++) {
            consecutive = budget.active() == 0 && budget.available() == MediaHttpBudget.LIMIT
                    ? consecutive + 1
                    : 0;
            if (consecutive < 2)
                Thread.sleep(10);
        }
        require(consecutive == 2 && budget.peak() <= MediaHttpBudget.LIMIT,
                "permits " + budget.snapshot());
    }
    static void refs() throws Exception {
        OkHttpClient ok = new OkHttpClient.Builder().proxy(java.net.Proxy.NO_PROXY).build();
        try {
            expectedHead = reference(ok, base + "clip/start.mkv", 0, HEAD);
            expectedTail = reference(ok, base + "clip/start.mkv", INDEX, 2497);
            require(INDEX_SHA.equals(sha(expectedTail)), "wrong Cues SHA");
            require(java.util.Arrays.equals(
                            reference(ok, base + "echo/start.mkv", INDEX, 2497), expectedTail),
                    "tail reference mismatch");
            require(java.util.Arrays.equals(
                            reference(ok, base + "echo/start.mkv", 0, HEAD), expectedHead),
                    "head reference mismatch");
            System.err.println("reference bytes=" + HEAD + " sha256=" + sha(expectedHead)
                    + " tail=" + expectedTail.length + " sha256=" + sha(expectedTail));
        } finally {
            ok.connectionPool().evictAll();
            ok.dispatcher().executorService().shutdown();
        }
    }
    public static void main(String[] args) throws Exception {
        variant = args[0];
        base = "http://127.0.0.1:" + Integer.parseInt(args[1]) + "/";
        int n = Integer.parseInt(args[2]);
        refs();
        System.out.println("reader,mode,route,iteration,result,head_us,tail_us");
        ExecutorService pool = Executors.newFixedThreadPool(2);
        try {
            for (String mode : new String[] {"clip", "echo"})
                for (String route : new String[] {"start", "direct", "same"}) {
                    System.out.println(one(mode, route, 0));
                    permits();
                    for (int i = 1; i <= n; i += 2) {
                        final int j = i;
                        Future<String> r1 = pool.submit(() -> one(mode, route, j));
                        Future<String> r2 = pool.submit(() -> one(mode, route, j + 1));
                        System.out.println(r1.get(30, TimeUnit.SECONDS));
                        System.out.println(r2.get(30, TimeUnit.SECONDS));
                        permits();
                    }
                }
        } finally {
            pool.shutdownNow();
        }
        System.err.println("budget=" + budget.snapshot() + " free=" + budget.available());
    }
}
