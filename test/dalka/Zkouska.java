package cz.sperlich.kytara;
import java.io.*; import java.nio.file.*;
/** Skutečný server Dalka.java na počítači. Místo Androidu s ním mluví test přes řádky: S vyjimka zahodit text | T id text | N (nový kód) | Q. */
public class Zkouska {
    static synchronized void say(String s) { System.out.println(s); System.out.flush(); }
    public static void main(String[] a) throws Exception {
        final String dir = a[0], boot = a[1];
        Dalka d = new Dalka(new Dalka.Out() {
            public InputStream file(String n) throws IOException { return new FileInputStream(dir + "/" + n); }
            public String boot() { try { return new String(Files.readAllBytes(Paths.get(boot)), "UTF-8"); } catch (IOException e) { return ""; } }
            public void joined(int i, int n) { say("in " + i + " " + n); } public void left(int i, int n) { say("out " + i + " " + n); } public void msg(int i, String t) { say("msg " + i + " " + t.replace("\n", "\\n")); }
        }, a.length > 2 ? a[2] : null);
        d.start(); say("port " + d.port() + " " + d.code()); BufferedReader r = new BufferedReader(new InputStreamReader(System.in, "UTF-8")); String l;
        while ((l = r.readLine()) != null) { if (l.startsWith("S ")) { String[] p = l.split(" ", 4); d.send(p[3], Integer.parseInt(p[1]), p[2].equals("1")); } else if (l.startsWith("T ")) { String[] p = l.split(" ", 3); d.sendTo(Integer.parseInt(p[1]), p[2]); } else if (l.equals("N")) say("kod " + d.renew()); else if (l.equals("Q")) { d.stop(); return; } }
    }
}
