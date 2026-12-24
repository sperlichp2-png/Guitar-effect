package cz.sperlich.kytara;

import java.io.BufferedInputStream;
import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.Inet4Address;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.NetworkInterface;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicInteger;

/**
 * Ovládání z jiného telefonu nebo tabletu v místní síti. Malý server: stránka appky přes HTTP a zprávy přes WebSocket.
 * Bez šestimístného kódu nevydá nic. Soubory uživatele ani přihlašovací údaje se přes něj dostat nedají,
 * posílá jen vyjmenované soubory appky a to, co mu dá stránka.
 */
final class Dalka {
    interface Out {
        InputStream file(String name) throws IOException;   // soubor appky
        String boot();                                       // skript s nastavením, který se vloží do stránky
        void joined(int id, int count);
        void left(int id, int count);
        void msg(int id, String text);
    }
    static final int PORT = 8777;
    private static final int MAX = 4 << 20, CLIENTS = 6;
    private final Out out;
    private final Map<Integer, Client> clients = new ConcurrentHashMap<>();
    private final AtomicInteger ids = new AtomicInteger(), conns = new AtomicInteger();
    private volatile ServerSocket srv;
    private volatile String code;
    private volatile long lock;
    private int bad;

    Dalka(Out o, String savedCode) { out = o; code = savedCode != null && savedCode.matches("\\d{6}") ? savedCode : newCode(); }
    private static String newCode() { return String.format(Locale.ROOT, "%06d", new SecureRandom().nextInt(1000000)); }
    String code() { return code; }
    /** Nový kód odpojí všechna zařízení. */
    String renew() { synchronized (clients) { code = newCode(); for (Client c : clients.values()) c.close(); return code; } }
    boolean running() { ServerSocket s = srv; return s != null && !s.isClosed(); }
    int port() { ServerSocket s = srv; return s == null ? 0 : s.getLocalPort(); }
    int count() { return clients.size(); }

    synchronized boolean start() {
        if (running()) return true;
        for (int p = PORT; p < PORT + 8; p++) try {
            final ServerSocket s = new ServerSocket(); s.setReuseAddress(true); s.bind(new InetSocketAddress(p)); srv = s;
            Thread t = new Thread(new Runnable() { @Override public void run() { accept(s); } }, "dalka"); t.setDaemon(true); t.start();
            return true;
        } catch (IOException ignored) { }
        return false;
    }
    synchronized void stop() { ServerSocket s = srv; srv = null; if (s != null) try { s.close(); } catch (IOException ignored) { } for (Client c : clients.values()) c.close(); }

    /** Adresy telefonu v místních sítích, Wi-Fi a hotspot první. */
    static List<String> addresses() {
        List<String> a = new ArrayList<>(), b = new ArrayList<>();
        try {
            for (NetworkInterface n : Collections.list(NetworkInterface.getNetworkInterfaces())) {
                if (!n.isUp() || n.isLoopback() || n.isPointToPoint()) continue; String w = n.getName().toLowerCase(Locale.ROOT);
                for (InetAddress i : Collections.list(n.getInetAddresses())) if (i instanceof Inet4Address && i.isSiteLocalAddress()) (w.contains("wlan") || w.startsWith("ap") ? a : b).add(i.getHostAddress());
            }
        } catch (IOException | RuntimeException ignored) { }
        a.addAll(b); return a;
    }

    private void accept(ServerSocket s) {
        while (!s.isClosed()) try {
            final Socket c = s.accept();
            // Jen z místní sítě a jen rozumný počet spojení najednou
            if (!(c.getInetAddress().isSiteLocalAddress() || c.getInetAddress().isLoopbackAddress() || c.getInetAddress().isLinkLocalAddress()) || conns.get() > 24) { c.close(); continue; }
            conns.incrementAndGet();
            Thread t = new Thread(new Runnable() { @Override public void run() { try { serve(c); } catch (IOException | RuntimeException ignored) { } finally { conns.decrementAndGet(); try { c.close(); } catch (IOException ignored) { } } } }, "dalka-spojeni");
            t.setDaemon(true); t.start();
        } catch (IOException e) { if (s.isClosed()) return; }
    }

    private boolean ok(String k) {
        if (System.currentTimeMillis() < lock) return false;
        if (k != null && MessageDigest.isEqual(k.getBytes(StandardCharsets.UTF_8), code.getBytes(StandardCharsets.UTF_8))) { bad = 0; return true; }
        if (k != null && !k.isEmpty() && ++bad >= 8) { bad = 0; lock = System.currentTimeMillis() + 60000; }   // hádání kódu
        return false;
    }

    private void serve(Socket c) throws IOException {
        c.setSoTimeout(15000); c.setTcpNoDelay(true);
        InputStream in = new BufferedInputStream(c.getInputStream(), 16384); OutputStream o = c.getOutputStream();
        while (true) {
            String l = line(in); if (l == null || l.isEmpty()) return;
            String[] q = l.split(" "); Map<String, String> h = new HashMap<>(); String x;
            while ((x = line(in)) != null && !x.isEmpty()) { int i = x.indexOf(':'); if (i > 0 && h.size() < 60) h.put(x.substring(0, i).trim().toLowerCase(Locale.ROOT), x.substring(i + 1).trim()); }
            if (q.length < 3 || !q[0].equals("GET")) { reply(o, "405 Method Not Allowed", "text/plain", "", new byte[0], false); return; }
            int m = q[1].indexOf('?'); String path = m < 0 ? q[1] : q[1].substring(0, m), k = "";
            if (m >= 0) for (String p : q[1].substring(m + 1).split("&")) if (p.startsWith("k=")) k = p.substring(2).replaceAll("\\D", "");
            boolean keep = !"close".equalsIgnoreCase(h.get("connection"));
            if (path.equals("/ws")) {
                String key = h.get("sec-websocket-key"), or = h.get("origin");
                if (key == null || or == null || !or.equals("http://" + h.get("host")) || !ok(k) || clients.size() >= CLIENTS) { reply(o, "403 Forbidden", "text/plain", "", new byte[0], false); return; }
                socket(c, in, o, key, k); return;
            }
            if (path.equals("/")) {
                byte[] b;
                if (ok(k)) {
                    String html = new String(all(out.file("index.html")), StandardCharsets.UTF_8);
                    b = html.replace("<script src=\"i18n.js\">", "<script>" + out.boot().replace("<", "\\u003c") + "</script><script src=\"most.js\"></script><script src=\"i18n.js\">").getBytes(StandardCharsets.UTF_8);
                } else b = new String(all(out.file("kod.html")), StandardCharsets.UTF_8).replace("@CHYBA@", System.currentTimeMillis() < lock ? "2" : k.isEmpty() ? "0" : "1").getBytes(StandardCharsets.UTF_8);
                reply(o, "200 OK", "text/html; charset=utf-8", "Cache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nX-Frame-Options: DENY\r\n", b, keep);
            } else {
                String n = path.substring(1), t = type(n);
                if (t == null || !n.matches("[a-z0-9_-]+(/[a-z0-9_-]+)?\\.[a-z0-9]+")) reply(o, "404 Not Found", "text/plain", "", new byte[0], keep);
                else try {
                    byte[] b = all(out.file(n)); String r = h.get("range"); java.util.regex.Matcher y = r == null ? null : java.util.regex.Pattern.compile("bytes=(\\d{1,9})-(\\d{0,9})").matcher(r);   // Safari bez částí video nepřehraje
                    if (y != null && y.matches() && Integer.parseInt(y.group(1)) < b.length) { int f = Integer.parseInt(y.group(1)), e = y.group(2).isEmpty() ? b.length - 1 : Math.min(b.length - 1, Integer.parseInt(y.group(2))); reply(o, "206 Partial Content", t, "Content-Range: bytes " + f + "-" + e + "/" + b.length + "\r\n", java.util.Arrays.copyOfRange(b, f, Math.max(f, e + 1)), keep); }
                    else reply(o, "200 OK", t, "Cache-Control: no-cache\r\nAccept-Ranges: bytes\r\n", b, keep);
                } catch (IOException e) { reply(o, "404 Not Found", "text/plain", "", new byte[0], keep); }
            }
            if (!keep) return;
        }
    }
    private static String type(String n) {
        String e = n.substring(n.lastIndexOf('.') + 1);
        switch (e) { case "js": return "text/javascript; charset=utf-8"; case "css": return "text/css; charset=utf-8"; case "json": return "application/json; charset=utf-8"; case "webp": return "image/webp"; case "png": return "image/png"; case "woff2": return "font/woff2"; case "webm": return "video/webm"; case "mp4": return "video/mp4"; case "ttf": return "font/ttf"; default: return null; }
    }
    private static void reply(OutputStream o, String st, String type, String more, byte[] b, boolean keep) throws IOException {
        o.write(("HTTP/1.1 " + st + "\r\nContent-Type: " + type + "\r\nContent-Length: " + b.length + "\r\nX-Content-Type-Options: nosniff\r\n" + more + "Connection: " + (keep ? "keep-alive" : "close") + "\r\n\r\n").getBytes(StandardCharsets.US_ASCII)); o.write(b); o.flush();
    }
    private static String line(InputStream in) throws IOException {
        ByteArrayOutputStream b = new ByteArrayOutputStream(); int c;
        while ((c = in.read()) >= 0) { if (c == '\n') { String s = b.toString("UTF-8"); return s.endsWith("\r") ? s.substring(0, s.length() - 1) : s; } b.write(c); if (b.size() > 8192) throw new IOException("dlouhá hlavička"); }
        return null;
    }
    private static byte[] all(InputStream i) throws IOException { try (InputStream in = i) { ByteArrayOutputStream o = new ByteArrayOutputStream(); byte[] b = new byte[16384]; int n; while ((n = in.read(b)) > 0) o.write(b, 0, n); return o.toByteArray(); } }

    // --- zprávy ---
    /** Pošle text všem kromě jednoho zařízení (-1 = všem). Průběžný stav se zahodí, když zařízení nestíhá. */
    void send(String text, int except, boolean droppable) { byte[] b = text.getBytes(StandardCharsets.UTF_8); for (Client c : clients.values()) if (c.id != except) c.put(b, droppable); }
    void sendTo(int id, String text) { Client c = clients.get(id); if (c != null) c.put(text.getBytes(StandardCharsets.UTF_8), false); }

    private void socket(Socket s, InputStream in, OutputStream o, String key, String k) throws IOException {
        String a; try { a = b64(MessageDigest.getInstance("SHA-1").digest((key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").getBytes(StandardCharsets.US_ASCII))); } catch (java.security.NoSuchAlgorithmException e) { throw new IOException(e); }
        o.write(("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " + a + "\r\n\r\n").getBytes(StandardCharsets.US_ASCII)); o.flush();
        s.setSoTimeout(12000);   // stránka se ozývá po třech vteřinách, delší ticho znamená ztracené spojení
        Client c = new Client(ids.incrementAndGet(), s, o); 
        // počet se hlásí pod zámkem, jinak by při odchodu dvou zařízení naráz mohla poslední zpráva nést starý počet
        synchronized (clients) { if (!k.equals(code) || !running()) return; clients.put(c.id, c); c.start(); out.joined(c.id, clients.size()); }
        try {
            ByteArrayOutputStream msg = new ByteArrayOutputStream();
            while (true) {
                int h = in.read(), l = in.read(); if (h < 0 || l < 0) return; boolean fin = (h & 128) != 0; int op = h & 15; long n = l & 127;
                if ((l & 128) == 0) return;
                if (n == 126) n = need(in, 2); else if (n == 127) n = need(in, 8);
                if (n < 0 || n + msg.size() > MAX || op > 7 && n > 125) return;
                byte[] mk = new byte[4], d = new byte[(int) n]; full(in, mk); full(in, d); for (int i = 0; i < d.length; i++) d[i] ^= mk[i & 3];
                if (op == 8) return;
                if (op == 9) { c.raw(10, d); continue; }
                if (op == 10) continue;
                msg.write(d); if (!fin) continue;
                String t = msg.toString("UTF-8"); msg.reset(); if (!t.equals("p")) out.msg(c.id, t);
            }
        } finally { c.close(); synchronized (clients) { if (clients.remove(c.id) != null) out.left(c.id, clients.size()); } }
    }
    private static long need(InputStream in, int k) throws IOException { long v = 0; for (int i = 0; i < k; i++) { int b = in.read(); if (b < 0) throw new EOFException(); v = v << 8 | b; } return v; }
    private static void full(InputStream in, byte[] b) throws IOException { int p = 0; while (p < b.length) { int n = in.read(b, p, b.length - p); if (n < 0) throw new EOFException(); p += n; } }
    private static String b64(byte[] b) { String t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; StringBuilder s = new StringBuilder(); for (int i = 0; i < b.length; i += 3) { int v = (b[i] & 255) << 16 | (i + 1 < b.length ? (b[i + 1] & 255) << 8 : 0) | (i + 2 < b.length ? b[i + 2] & 255 : 0); s.append(t.charAt(v >> 18)).append(t.charAt(v >> 12 & 63)).append(i + 1 < b.length ? t.charAt(v >> 6 & 63) : '=').append(i + 2 < b.length ? t.charAt(v & 63) : '='); } return s.toString(); }

    /** Odesílá ve vlastním vlákně, pomalé zařízení nezdrží zvuk ani ostatní. */
    private static final class Client extends Thread {
        final int id; private final Socket s; private final OutputStream o; private final ArrayBlockingQueue<byte[]> q = new ArrayBlockingQueue<>(64); private volatile boolean end;
        Client(int i, Socket k, OutputStream w) { super("dalka-ven"); id = i; s = k; o = w; setDaemon(true); }
        void put(byte[] b, boolean drop) { if (drop && q.size() > 2) return; if (!q.offer(b)) close(); }
        void raw(int op, byte[] d) throws IOException {
            byte[] h = d.length < 126 ? new byte[]{(byte) (128 | op), (byte) d.length} : d.length < 65536 ? new byte[]{(byte) (128 | op), 126, (byte) (d.length >> 8), (byte) d.length} : new byte[]{(byte) (128 | op), 127, 0, 0, 0, 0, (byte) (d.length >> 24), (byte) (d.length >> 16), (byte) (d.length >> 8), (byte) d.length};
            synchronized (o) { o.write(h); o.write(d); o.flush(); }
        }
        @Override public void run() { try { while (!end) raw(1, q.take()); } catch (IOException | InterruptedException e) { close(); } }
        void close() { end = true; interrupt(); try { s.close(); } catch (IOException ignored) { } }
    }
}
