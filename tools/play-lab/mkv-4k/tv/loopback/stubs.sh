set -eu
cat >stubs/Uri.java <<'JAVA'
package android.net;
public class Uri {
    public static final Uri EMPTY = parse("");
    private final java.net.URI uri;
    private Uri(String s) {uri=java.net.URI.create(s);}
    public static Uri parse(String s){return new Uri(s);}
    @Override public String toString(){return uri.toString();}
    public String getScheme(){return uri.getScheme();}
    public String getPath(){return uri.getPath();}
    public String getHost(){return uri.getHost();}
    public int getPort(){return uri.getPort();}
    public String getLastPathSegment(){String p=uri.getPath();return p==null||p.isEmpty()?null:p.substring(p.lastIndexOf('/')+1);}
}
JAVA
cat >stubs/SystemClock.java <<'JAVA'
package android.os;
public class SystemClock { public static long elapsedRealtime(){return System.nanoTime()/1000000L;} }
JAVA
cat >stubs/Build.java <<'JAVA'
package android.os;
public class Build {
 public static final String DEVICE="host",MODEL="jvm",MANUFACTURER="lab",BRAND="lab";
 public static class VERSION {public static int SDK_INT=34;public static String RELEASE="14", CODENAME="REL";}
}
JAVA
cat >stubs/Log.java <<'JAVA'
package android.util;
public class Log {
 public static int i(String tag,String msg){return 0;}
 public static int w(String tag,String msg){return 0;}
 public static int e(String tag,String msg){return 0;}
 public static int d(String tag,String msg){return 0;}
 public static int v(String tag,String msg){return 0;}
 public static int w(String tag,String msg,Throwable e){return 0;}
}
JAVA
cat >stubs/TextUtils.java <<'JAVA'
package android.text;
public class TextUtils {
 public static boolean isEmpty(CharSequence s){return s==null||s.length()==0;}
 public static boolean equals(CharSequence a,CharSequence b){return java.util.Objects.equals(a,b);}
}
JAVA
cat >stubs/SparseArray.java <<'JAVA'
package android.util;
public class SparseArray<T> {
 private final java.util.TreeMap<Integer,T> map=new java.util.TreeMap<>();
 public SparseArray(){} public SparseArray(int n){}
 public void put(int key,T v){map.put(key,v);}
 public void append(int key,T v){map.put(key,v);}
 public void clear(){map.clear();}
 public T get(int key){return map.get(key);}
 public int size(){return map.size();}
 public T valueAt(int idx){return new java.util.ArrayList<>(map.values()).get(idx);}
 public int keyAt(int idx){return new java.util.ArrayList<>(map.keySet()).get(idx);}
}
JAVA
javac --release 17 -d jvm/framework stubs/*.java
