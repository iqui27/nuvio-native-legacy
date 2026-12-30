package space.nuvio.playlab.ab301226;

import android.net.Uri;
import androidx.media3.common.C;
import androidx.media3.datasource.DataSource;
import androidx.media3.datasource.DataSpec;
import androidx.media3.datasource.DefaultHttpDataSource;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;
import kotlin.Unit;
import space.nuvio.nativelegacy.*;

public final class Smoke {
    static final Path asset = Path.of("apk/app/src/main/assets/avc.mkv");
    static final long size = 68_302_716L;
    static void check(boolean pass, String why) {
        if (!pass) throw new AssertionError(why);
    }
    static LoopServer origin() {
        return new LoopServer(size, () -> {
            try { return new FileInputStream(asset.toFile()); }
            catch(IOException e) { throw new UncheckedIOException(e); }
        });
    }
    static String response(LoopServer server, String request) throws Exception {
        try (Socket s = new Socket(Proxy.NO_PROXY)) {
            s.connect(new InetSocketAddress(InetAddress.getByAddress(new byte[]{127,0,0,1}),server.getPort()),2000);
            s.setSoTimeout(2500);
            s.getOutputStream().write((request + "\r\n\r\n").getBytes(StandardCharsets.US_ASCII));
            return new String(s.getInputStream().readNBytes(5000),StandardCharsets.ISO_8859_1);
        }
    }
    static void scope() throws Exception {
        int port;
        String old;
        try (LoopServer server = origin()) {
            port = server.getPort();
            old = server.getHeaders().get("X-Play-Lab");
            LocalOnly.INSTANCE.setAllowed(server.getUri());
            String start = "GET /avc.mkv HTTP/1.1\r\nHost: 127.0.0.1:" + port;
            String auth = start + "\r\nX-Play-Lab: " + old;
            for (String request : List.of(start, start + "\r\nX-Play-Lab: bad",
                 auth.replace("GET ", "POST "), auth.replace("/avc.mkv", "/other"),
                 auth.replace("127.0.0.1:", "localhost:"), auth + "\r\nHost: duplicate",
                 auth + "\r\nTransfer-Encoding: chunked", auth + "\r\nContent-Length: 4")) {
                check(response(server,request).startsWith("HTTP/1.1 403 "), "scope");
            }
            for (String bad : List.of("bytes=1-0","bytes=68302716-","bytes=0-1,2-3","bytes=9223372036854775810-")) {
                check(response(server,auth+"\r\nRange: "+bad).startsWith("HTTP/1.1 416 "), "bad range");
            }
            String valid = response(server,auth+"\r\nRange: bytes=68300219-69348794");
            check(valid.startsWith("HTTP/1.1 206 ") &&
                valid.contains("Content-Range: bytes 68300219-68302715/68302716\r\n") &&
                valid.contains("Content-Length: 2497\r\n") && valid.length()-valid.indexOf("\r\n\r\n")-4==2497,
                "clamped range");
            try { server.connect(new URL(server.getUri()+"?extra")); throw new AssertionError("unguarded"); }
            catch(IOException expected) { }
            try { LocalOnly.INSTANCE.select(URI.create(server.getUri()+"?extra")); throw new AssertionError("proxy"); }
            catch(SecurityException expected) { }
            System.out.println("scope=ok invalid=12 clipped=2497 "+server.metrics());
        }
        try (Socket socket = new Socket(Proxy.NO_PROXY)) {
            socket.connect(new InetSocketAddress("127.0.0.1",port),1000);
            throw new AssertionError("listener left open");
        } catch (ConnectException expected) { }
        try (LoopServer next = origin()) {
            String stale = "GET /avc.mkv HTTP/1.1\r\nHost: 127.0.0.1:" + next.getPort() +
                    "\r\nX-Play-Lab: " + old;
            check(response(next,stale).startsWith("HTTP/1.1 403 "), "stale token");
        }
        System.out.println("closed=ok stale=denied");
    }
    static DataSource reader(LoopServer origin, int which) {
        if (which == 0) return new DefaultHttpDataSource.Factory()
                .setAllowCrossProtocolRedirects(false).setDefaultRequestProperties(origin.getHeaders())
                .createDataSource();
        kotlin.jvm.functions.Function1<Long,Unit> delay = millis -> {
            try { Thread.sleep(millis); }
            catch (InterruptedException e) { Thread.currentThread().interrupt(); }
            return Unit.INSTANCE;
        };
        if (which == 1) return new space.nuvio.playlab.control.ParaleloDataSource(null, Map.of(),
                4, 4<<20, null, 0L, new space.nuvio.playlab.control.DestinosAddon(), origin::connect,
                delay, false, false, new space.nuvio.playlab.control.SessaoSemRange(), null, null);
        return new ParaleloDataSource(null,Map.of(),4,4<<20,null,0L,new DestinosAddon(),origin::connect,
                delay,false,false,new SessaoSemRange(),null,null);
    }
    static void verify(DataSource source, LoopServer origin, long position, long length) throws Exception {
        DataSpec spec = new DataSpec.Builder().setUri(Uri.parse(origin.getUri()))
            .setPosition(position).setLength(length).build();
        long expected = length == C.LENGTH_UNSET ? size-position : length;
        try (InputStream file = Files.newInputStream(asset)) {
            file.skipNBytes(position);
            long got = source.open(spec);
            check(got == expected,"wrong length "+got+" at "+position);
            byte[] buf = new byte[65536], ref = new byte[65536];
            long count=0;
            MessageDigest hash = MessageDigest.getInstance("SHA-256");
            for (;;) {
                int n = source.read(buf,0,buf.length);
                if (n == C.RESULT_END_OF_INPUT) break;
                check(n>0 && count+n<=expected && file.readNBytes(ref,0,n)==n &&
                    Arrays.equals(buf,0,n,ref,0,n),"incorrect bytes");
                hash.update(buf,0,n);
                count+=n;
                origin.getRead().addAndGet(n);
            }
            check(count==expected,"byte count");
            if (position == 0 && count == size) {
                check(HexFormat.of().formatHex(hash.digest()).equals(
                    "886b2a794a470c8a9393b6ebb86857d7a7f6765c8d3d0006df6e85271c67352a"),
                    "asset digest mismatch");
            }
        } finally { source.close(); }
    }
    public static void main(String[] args) throws Exception {
        ProxySelector.setDefault(LocalOnly.INSTANCE);
        scope();
        for (int which : new int[]{0,1,2,2,1,0}) {
            try (LoopServer server = origin()) {
                LocalOnly.INSTANCE.setAllowed(server.getUri());
                DataSource src = reader(server,which);
                verify(src,server,0,C.LENGTH_UNSET);
                verify(src,server,size-2497,C.LENGTH_UNSET);
                verify(src,server,1337137,17953);
                String m = server.metrics();
                check(m.contains(" errors=0 rejected=0 ") && m.endsWith(" full200=0"), "reader HTTP "+m);
                System.out.println("reader="+which+" sha256=ok all_bytes=ok tail=ok middle=ok"+m);
            }
        }
        System.out.println("PASS");
    }
}
