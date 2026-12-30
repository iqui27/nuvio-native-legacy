package playlab;

import static playlab.Reader.*;

import androidx.media3.datasource.DataSource;
import java.io.IOException;


/** Ensure the reader rejects bad HTTP ranges and never returns an incomplete index as valid. */
public class Invalid {
    public static void main(String[] args) throws Exception {
        variant = args[0];
        base = "http://127.0.0.1:" + Integer.parseInt(args[1]) + "/";
        int n = Integer.parseInt(args[2]);
        refs();
        System.out.println("reader,mode,route,iteration,result,reason");
        for (String kind : new String[] {"offset", "short", "cut", "total"}) {
            for (int i = 1; i <= n; i++) {
                String url = base + "clip/" + kind + ".mkv";
                DataSource.Factory f = factory();
                read(f.createDataSource(), url, 0, expectedHead, true);
                DataSource s = f.createDataSource();
                try {
                    long count = s.open(spec(url, INDEX, -1L));
                    int delivered = 0;
                    byte[] buf = new byte[65536];
                    while (true) {
                        int got = s.read(buf, 0, buf.length);
                        if (got < 0)
                            break;
                        require(got > 0 && delivered + got <= 2497, "stuck");
                        delivered += got;
                    }
                    require(kind.equals("total") && count == 2496 && delivered == 2496
                                    && !variant.equals("fixed"),
                            "accepted malformed response " + kind);
                    System.out.println(
                            variant + ",clip," + kind + "," + i + ",accepted_changed_size,changed");
                } catch (IOException e) {
                    String reason = "other";
                    for (Throwable t = e; t != null; t = t.getCause()) {
                        if (t instanceof java.io.EOFException)
                            reason = "eof";
                        String message = t.getMessage();
                        if (message == null)
                            continue;
                        if (message.contains("Content-Range invalido para"))
                            reason = "offset";
                        if (message.contains("Content-Range curto"))
                            reason = "short";
                        if (message.contains("total=") && message.contains("esperado="))
                            reason = "changed";
                    }
                    require(("offset".equals(kind) && reason.equals("offset"))
                                    || ("short".equals(kind) && reason.equals("short"))
                                    || ("cut".equals(kind) && reason.equals("eof"))
                                    || ("total".equals(kind) && reason.equals("changed")),
                            "unexpected rejection " + kind + " " + e + " " + reason);
                    System.out.println(variant + ",clip," + kind + "," + i + ",rejected," + reason);
                } finally {
                    s.close();
                    permits();
                }
            }
        }
        System.err.println("budget=" + budget.snapshot() + " free=" + budget.available());
    }
}
