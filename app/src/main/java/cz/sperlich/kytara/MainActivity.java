package cz.sperlich.kytara;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.media.AudioDeviceCallback;
import android.media.AudioDeviceInfo;
import android.media.AudioManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.util.Base64;
import android.view.HapticFeedbackConstants;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebResourceRequest;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

public class MainActivity extends Activity {
    private static final int REQ_MIC = 1, REQ_FILE = 2, REQ_TRACK = 3, REQ_JSON = 4, REQ_SAVE = 5, REQ_BT = 6;
    static final String REDIRECT = "aparatovestudio://oauth/callback";
    private FrameLayout root;
    private WebView web, auth;
    private AudioManager am;
    private SharedPreferences prefs;
    private Midi midi;
    private Updater upd;
    private Video video;
    private Dalka dalka;
    private android.net.wifi.WifiManager.WifiLock wifi;
    private String fileKind = "nam", saveText = "";
    private volatile String shared = "";
    private volatile boolean typing, background, running, schoolReady;
    private final Map<String, Float> trims = new HashMap<>();
    /** Jedno vlákno pro řetězec: pořadí změn musí zůstat zachované. */
    private final ExecutorService rigs = Executors.newSingleThreadExecutor(), io = Executors.newFixedThreadPool(3);

    private final AudioDeviceCallback devCb = new AudioDeviceCallback() {
        @Override public void onAudioDevicesAdded(AudioDeviceInfo[] d) { say("devices", ""); }
        @Override public void onAudioDevicesRemoved(AudioDeviceInfo[] d) { say("devices", ""); }
    };

    @SuppressLint("SetJavaScriptEnabled")
    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
        am = (AudioManager) getSystemService(AUDIO_SERVICE);
        prefs = getSharedPreferences("studio", MODE_PRIVATE);
        upd = new Updater(this, new Updater.Out() { @Override public void say(JSONObject o) { sayRaw("upd", o.toString()); } });
        rigs.execute(new Runnable() { @Override public void run() {
            try (BufferedReader r = new BufferedReader(new InputStreamReader(getAssets().open("trims.txt")))) { String l; while ((l = r.readLine()) != null) { String[] p = l.split(" "); if (p.length == 2) trims.put(p[0], Float.parseFloat(p[1])); } } catch (IOException ignored) { }
            try (InputStream in = getAssets().open("skola/kapela.bin")) { Native.kitBank(readAll(in)); } catch (IOException ignored) { }
            try (InputStream in = getAssets().open("demo/riff.wav")) { Native.testDi(readAll(in)); } catch (IOException ignored) { }
        } });
        if ((getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0) WebView.setWebContentsDebuggingEnabled(true);
        root = new FrameLayout(this);
        web = new WebView(this);
        web.setBackgroundColor(0xFF0F1713);
        web.setOverScrollMode(WebView.OVER_SCROLL_NEVER);
        web.getSettings().setJavaScriptEnabled(true);
        web.getSettings().setTextZoom(100);
        web.addJavascriptInterface(new Bridge(), "A");
        root.addView(web);
        setContentView(root);
        video = new Video(this, root, new Video.Out() {
            @Override public void ev(String j) { say("yt", j); }
            @Override public void open(Uri u) { try { startActivity(new Intent(Intent.ACTION_VIEW, u)); } catch (RuntimeException ignored) { } }
        });
        if (b == null) shared = sharedText(getIntent());
        dalka = new Dalka(new Dalka.Out() {
            @Override public InputStream file(String n) throws IOException { return getAssets().open(n); }
            @Override public String boot() {
                JSONObject p = new JSONObject(), o = new JSONObject();   // jen vyjmenovaná nastavení, přihlášení k TONE3000 mezi nimi není
                try { for (String k : new String[]{"ped", "user", "fav", "opt", "glob", "lib", "bpm", "qf", "dp", "src", "cur", "lang"}) { String v = prefs.getString(k, ""); if (!v.isEmpty()) p.put(k, v); } p.put("seen", "1"); o.put("k", dalka.code()).put("p", p).put("d", new Bridge().devices()).put("v", upd.version()).put("m", midi.list()); } catch (JSONException ignored) { }
                return "const DST=" + o;
            }
            @Override public void joined(int id, int n) { dal("in", id, n); }
            @Override public void left(int id, int n) { dal("out", id, n); }
            @Override public void msg(int id, String t) { dal("msg", id, t); }
        }, prefs.getString("dalKod", null));
        web.loadUrl("file:///android_asset/index.html");
        am.registerAudioDeviceCallback(devCb, null);
        midi = new Midi(this, prefs, new Midi.Out() {
            @Override public void msg(int st, int a, int c) { js("onNative('midi',[" + st + "," + a + "," + c + "])"); }
            @Override public void state(String t) { say("midiState", t); }
            @Override public void gone(String n) { say("midiOff", n); }
        });
    }
    private void dal(String e, int id, Object d) { js("onNative('dal'," + new org.json.JSONArray().put(e).put(id).put(d) + ")"); if (!e.equals("msg")) lockWifi(dalka.count() > 0); }
    /** Bez zámku Wi-Fi mezi zprávami usíná a ovládání z tabletu se zpožďuje. */
    private synchronized void lockWifi(boolean on) {
        try {
            if (on && wifi == null) { wifi = ((android.net.wifi.WifiManager) getApplicationContext().getSystemService(WIFI_SERVICE)).createWifiLock(android.net.wifi.WifiManager.WIFI_MODE_FULL_LOW_LATENCY, "studio:dalka"); wifi.setReferenceCounted(false); wifi.acquire(); }
            else if (!on && wifi != null) { wifi.release(); wifi = null; }
        } catch (RuntimeException ignored) { wifi = null; }
    }
    /** Odkaz poslaný z YouTube přes Sdílet. */
    private static String sharedText(Intent i) { String t = i != null && Intent.ACTION_SEND.equals(i.getAction()) ? i.getStringExtra(Intent.EXTRA_TEXT) : null; return t == null ? "" : t.length() > 2000 ? t.substring(0, 2000) : t; }
    @Override protected void onNewIntent(Intent i) { super.onNewIntent(i); String t = sharedText(i); if (!t.isEmpty()) say("share", t); }
    @Override protected void onStart() { super.onStart(); midi.resume(); video.resume(); js("window.onNative&&onNative('resume','')");
        if (prefs.getBoolean("updPerm", false)) { if (upd.ready()) install(true); else prefs.edit().putBoolean("updPerm", false).apply(); }
    }
    @Override protected void onStop() { video.pause(); if (!background) { Native.stop(); midi.pause(); } super.onStop(); }
    @Override protected void onDestroy() { video.close(); dalka.stop(); lockWifi(false); Native.stop(); stopService(new Intent(this, AudioService.class)); am.unregisterAudioDeviceCallback(devCb); midi.closeAll(); web.destroy(); super.onDestroy(); }
    @Override public void onBackPressed() { if (auth != null) { closeAuth(); say("oauth", ""); } else say("back", ""); }

    /** Bluetooth nožní pedály pro otáčení stránek se hlásí jako klávesnice. */
    @Override public boolean dispatchKeyEvent(KeyEvent e) {
        int k = e.getKeyCode();
        InputDevice d = e.getDevice();
        boolean ext = d != null && !d.isVirtual() && (d.getSources() & InputDevice.SOURCE_KEYBOARD) == InputDevice.SOURCE_KEYBOARD && k != KeyEvent.KEYCODE_BACK && k != KeyEvent.KEYCODE_VOLUME_UP && k != KeyEvent.KEYCODE_VOLUME_DOWN && k != KeyEvent.KEYCODE_POWER;
        if (!ext || typing || auth != null) return super.dispatchKeyEvent(e);
        if (e.getRepeatCount() == 0) js("onNative('key',[" + k + "," + (e.getAction() == KeyEvent.ACTION_DOWN ? 1 : 0) + "])");
        return true;
    }
    @Override public void onRequestPermissionsResult(int r, String[] p, int[] g) {
        super.onRequestPermissionsResult(r, p, g);
        boolean ok = g.length > 0 && g[0] == PackageManager.PERMISSION_GRANTED;
        if (r == REQ_MIC) say(ok ? "mic" : "nomic", "");
        if (r == REQ_BT) { if (ok) midi.bluetooth(); else say("midiState", "Bez povolení Bluetooth pedál nenajdu."); }
    }

    @Override protected void onActivityResult(final int r, int code, final Intent d) {
        super.onActivityResult(r, code, d);
        if (code != RESULT_OK || d == null) return;
        if (r == REQ_FILE) {
            final String kind = fileKind;
            io.execute(new Runnable() { @Override public void run() {
                if (d.getClipData() != null) for (int i = 0; i < d.getClipData().getItemCount(); i++) importUri(d.getClipData().getItemAt(i).getUri(), kind);
                else if (d.getData() != null) importUri(d.getData(), kind);
            } });
        } else if (r == REQ_TRACK && d.getData() != null) {
            say("trackLoad", "");
            io.execute(new Runnable() { @Override public void run() {
                try { Decoder x = Decoder.open(MainActivity.this, d.getData()); Native.trackData(x.pcm, x.n); say("track", nameOf(d.getData())); }
                catch (IOException | OutOfMemoryError e) { say("noTrack", ""); }
            } });
        } else if (r == REQ_JSON && d.getData() != null) {
            try (InputStream in = getContentResolver().openInputStream(d.getData())) { say("json", new String(readAll(in), StandardCharsets.UTF_8)); } catch (IOException | RuntimeException e) { say("json", ""); }
        } else if (r == REQ_SAVE && d.getData() != null) {
            try (OutputStream o = getContentResolver().openOutputStream(d.getData())) { o.write(saveText.getBytes(StandardCharsets.UTF_8)); say("saved", ""); } catch (IOException | RuntimeException e) { say("noSave", ""); }
        }
    }

    /** Instalace nové verze. Poprvé Android chce povolení a některé telefony při něm appku ukončí, proto se rozdělaná instalace pamatuje. */
    private void install(boolean asked) {
        if (!asked && !getPackageManager().canRequestPackageInstalls()) {
            prefs.edit().putBoolean("updPerm", true).commit(); say("updPerm", "");
            try { startActivity(new Intent(android.provider.Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:" + getPackageName()))); return; } catch (RuntimeException ignored) { }
        }
        prefs.edit().putBoolean("updPerm", false).commit();
        try { startActivity(upd.installer()); } catch (RuntimeException e) { say("noInstall", ""); }
    }

    // --- soubory s aparáty a reproboxy ---
    private File dir(String kind) { File f = new File(getFilesDir(), kind); f.mkdirs(); return f; }
    private String nameOf(Uri u) {
        try (Cursor c = getContentResolver().query(u, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) { if (c != null && c.moveToFirst() && c.getString(0) != null) return c.getString(0); } catch (RuntimeException ignored) { }
        return String.valueOf(u.getLastPathSegment());
    }
    private void importUri(Uri u, String kind) {
        String n = nameOf(u);
        try (InputStream in = getContentResolver().openInputStream(u)) {
            if (n.toLowerCase(Locale.ROOT).endsWith(".zip")) {
                int c = 0;
                try (ZipInputStream z = new ZipInputStream(in)) { ZipEntry e; while ((e = z.getNextEntry()) != null && c < 300) { String m = new File(e.getName()).getName(); if (!e.isDirectory() && isGear(m)) { store(m, readAll(z), "", ""); c++; } } }
                if (c == 0) say("noImport", n);
            } else store(n, readAll(in), "", "");
        } catch (IOException | RuntimeException e) { say("noImport", n); }
    }
    private static boolean isGear(String n) { String l = n.toLowerCase(Locale.ROOT); return l.endsWith(".nam") || l.endsWith(".wav") || l.endsWith(".json"); }
    /** Uloží, zkusí načíst a u aparátů změří hlasitost. */
    private void store(String name, byte[] data, String title, String src) {
        boolean ir = data.length > 4 && data[0] == 'R' && data[1] == 'I' && data[2] == 'F' && data[3] == 'F';
        String f = Integer.toHexString(java.util.Arrays.hashCode(data)) + "-" + name.replaceAll("[^A-Za-z0-9._-]", "_");
        if (f.length() > 80) f = f.substring(0, 80);
        final String id = "u:" + f;
        if (!Native.asset(id, data, 1000)) { say("noImport", name); return; }
        try (FileOutputStream o = new FileOutputStream(new File(dir(ir ? "ir" : "nam"), f))) { o.write(data); } catch (IOException e) { say("noImport", name); return; }
        float t = ir ? 0 : Native.trim(id);
        prefs.edit().putFloat("trim:" + id, t).apply();
        try { sayRaw("import", new JSONObject().put("id", id).put("n", title.isEmpty() ? name.replaceAll("\\.(nam|wav|json)$", "") : title).put("k", ir ? "ir" : "amp").put("t", t).put("src", src).toString()); } catch (JSONException ignored) { }
    }
    private void ensure(String name, boolean ir) {
        if (name.isEmpty() || Native.hasAsset(name)) return;
        byte[] d = null;
        if (name.startsWith("u:")) { try (InputStream in = new FileInputStream(new File(dir(ir ? "ir" : "nam"), name.substring(2)))) { d = readAll(in); } catch (IOException ignored) { } }
        else try (InputStream in = getAssets().open((ir ? "cab/" : "amp/") + name + (ir ? ".wav" : ".bin"))) { d = readAll(in); } catch (IOException ignored) { }
        if (d == null) { say("missing", name); return; }
        Float t = trims.get(name);
        Native.asset(name, d, t != null ? t : prefs.getFloat("trim:" + name, 0));
    }

    private void js(final String s) { if (web != null) web.post(new Runnable() { @Override public void run() { web.evaluateJavascript(s, null); } }); }
    private void say(String ev, String text) { js("onNative('" + ev + "'," + JSONObject.quote(text) + ")"); }
    private void sayRaw(String ev, String json) { js("onNative('" + ev + "'," + json.replace("\u2028", " ").replace("\u2029", " ") + ")"); }

    static byte[] readAll(InputStream in) throws IOException {
        if (in == null) throw new IOException("prázdné");
        ByteArrayOutputStream o = new ByteArrayOutputStream(); byte[] b = new byte[32768]; int n;
        while ((n = in.read(b)) > 0) { o.write(b, 0, n); if (o.size() > 60000000) throw new IOException("moc velké"); }
        return o.toByteArray();
    }
    private static String kind(int t) {
        switch (t) {
            case AudioDeviceInfo.TYPE_USB_DEVICE: case AudioDeviceInfo.TYPE_USB_HEADSET: case AudioDeviceInfo.TYPE_USB_ACCESSORY: return "usb";
            case AudioDeviceInfo.TYPE_WIRED_HEADPHONES: case AudioDeviceInfo.TYPE_WIRED_HEADSET: case AudioDeviceInfo.TYPE_LINE_ANALOG: return "jack";
            case AudioDeviceInfo.TYPE_BUILTIN_MIC: return "mic";
            case AudioDeviceInfo.TYPE_BUILTIN_SPEAKER: return "speaker";
            case AudioDeviceInfo.TYPE_BLUETOOTH_A2DP: return "bt";
            default: return null;
        }
    }

    // --- přihlášení k TONE3000 v okně aplikace ---
    @SuppressLint("SetJavaScriptEnabled")
    private void openAuth(String url) {
        if (auth != null) closeAuth();
        auth = new WebView(this);
        auth.getSettings().setJavaScriptEnabled(true);
        auth.getSettings().setDomStorageEnabled(true);
        auth.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest q) {
                String s = q.getUrl().toString();
                if (s.startsWith(REDIRECT)) { root.post(new Runnable() { @Override public void run() { closeAuth(); } }); say("oauth", s); return true; }
                return !"https".equals(q.getUrl().getScheme());
            }
        });
        root.addView(auth, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        auth.loadUrl(url);
        auth.requestFocus();
    }
    private void closeAuth() { if (auth != null) { root.removeView(auth); auth.destroy(); auth = null; } }
    private static final java.util.Set<String> LINKS = new java.util.HashSet<>(java.util.Arrays.asList("www.youtube.com", "www.justinguitar.com", "troygrady.com", "tomovhxtv.vhx.tv", "martymusic.com", "guitarworld.com", "truefire.com", "onlinekurzyzdarma.cz", "www.frontiersin.org", "pixabay.com", "www.alza.cz", "www.thomann.cz", "www.thomann.de", "www.datart.cz", "allegro.cz"));
    private static boolean allowed(String u) {
        Uri x = Uri.parse(u); String h = x.getHost();
        return "https".equals(x.getScheme()) && h != null && (h.equals("tone3000.com") || h.endsWith(".tone3000.com") || h.equals("raw.githubusercontent.com"));
    }
    private static HttpURLConnection connect(String url, String method, String body, String bearer) throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        c.setConnectTimeout(15000); c.setReadTimeout(30000); c.setRequestMethod(method);
        if (!bearer.isEmpty() && Uri.parse(url).getHost().endsWith("tone3000.com")) c.setRequestProperty("Authorization", "Bearer " + bearer);
        if (!body.isEmpty()) { c.setDoOutput(true); c.setRequestProperty("Content-Type", "application/x-www-form-urlencoded"); try (OutputStream o = c.getOutputStream()) { o.write(body.getBytes(StandardCharsets.UTF_8)); } }
        return c;
    }

    private final class Bridge {
        @JavascriptInterface public String devices() {
            JSONArray a = new JSONArray();
            for (AudioDeviceInfo d : am.getDevices(AudioManager.GET_DEVICES_ALL)) { String k = kind(d.getType()); if (k != null) try { a.put(new JSONObject().put("id", d.getId()).put("in", d.isSource()).put("kind", k).put("name", String.valueOf(d.getProductName()))); } catch (JSONException ignored) { } }
            return a.toString();
        }
        @JavascriptInterface public boolean askMic() {
            if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) return true;
            runOnUiThread(new Runnable() { @Override public void run() { requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, REQ_MIC); } });
            return false;
        }
        @JavascriptInterface public String start(int in, int out, boolean want, boolean stereo, int bursts) {
            String e = Native.start(in, out, want, stereo, bursts); running = e.isEmpty();
            if (running && background) service(true);
            return e;
        }
        @JavascriptInterface public void mode(int m) { Native.mode(m); }
        @JavascriptInterface public void beep(int on) { Native.beep(on); }
        /** Hlasitost médií právě používaného výstupu: teď|nejvyšší|ztlumeno. Android ji má pro každý výstup zvlášť, nová karta může začínat na nule. */
        @JavascriptInterface public String vol() { return am.getStreamVolume(AudioManager.STREAM_MUSIC) + "|" + am.getStreamMaxVolume(AudioManager.STREAM_MUSIC) + "|" + (am.isStreamMute(AudioManager.STREAM_MUSIC) ? 1 : 0); }
        @JavascriptInterface public void volUp() { try { am.adjustStreamVolume(AudioManager.STREAM_MUSIC, AudioManager.ADJUST_UNMUTE, 0); int m = am.getStreamMaxVolume(AudioManager.STREAM_MUSIC); if (am.getStreamVolume(AudioManager.STREAM_MUSIC) < m * 6 / 10) am.setStreamVolume(AudioManager.STREAM_MUSIC, m * 6 / 10, AudioManager.FLAG_SHOW_UI); } catch (RuntimeException ignored) { } }
        @JavascriptInterface public void stop() { running = false; Native.stop(); service(false); }
        @JavascriptInterface public String status() { return Native.status(); }
        @JavascriptInterface public void background(boolean b) { background = b; service(b && running); }
        private void service(final boolean on) { runOnUiThread(new Runnable() { @Override public void run() { Intent i = new Intent(MainActivity.this, AudioService.class); try { if (on) startForegroundService(i); else stopService(i); } catch (RuntimeException ignored) { } } }); }
        @JavascriptInterface public void global(int i, float v) { Native.global(i, v); }
        @JavascriptInterface public void rig(final String t) { rigs.execute(new Runnable() { @Override public void run() {
            for (String l : t.split("\n")) { String[] p = l.split("\\|", -1); if (p.length < 6) continue; boolean ir = p[1].equals("cab"); if (ir || p[1].equals("amp") || p[1].equals("dual") || p[1].equals("cap")) { ensure(p[3], ir); ensure(p[4], ir); } }
            Native.rig(t);
        } }); }
        @JavascriptInterface public void param(final int u, final int i, final float v) { rigs.execute(new Runnable() { @Override public void run() { Native.param(u, i, v); } }); }
        @JavascriptInterface public void on(final int u, final boolean v) { rigs.execute(new Runnable() { @Override public void run() { Native.on(u, v); } }); }
        @JavascriptInterface public void demo(final String n) { rigs.execute(new Runnable() { @Override public void run() { if (n.matches("[a-z0-9-]+")) try (InputStream in = getAssets().open("demo/" + n + ".wav")) { Native.demo(readAll(in)); } catch (IOException ignored) { } } }); }
        /** Kytarová škola: zahraje tabulaturu (mode 1), nebo pustí klikání a poslouchá (2, 3); 0 zastaví. */
        @JavascriptInterface public void lesson(final String text, final int mode, final int countIn, final int pattern, final float vol) { rigs.execute(new Runnable() { @Override public void run() {
            if (mode > 0) schoolLoad();
            if (mode > 0 && !Native.lesson(text)) return;
            Native.lessonGo(mode, countIn, pattern, vol);
        } }); }
        private void schoolLoad() { if (!schoolReady) try (InputStream in = getAssets().open("skola/kytara.bin")) { schoolReady = Native.schoolBank(readAll(in)); } catch (IOException ignored) { } }
        /** Podkres: spočítá kapelu, dá ji do přehrávače skladeb a ohlásí „band“. */
        @JavascriptInterface public void band(final String text) { rigs.execute(new Runnable() { @Override public void run() { schoolLoad(); say("band", Native.band(text) ? "ok" : ""); } }); }
        @JavascriptInterface public void transpose(float s) { Native.transpose(s); }
        /** Video nad stránkou: poloha je v bodech stránky široké „vw“. */
        @JavascriptInterface public void ytOpen(final String id, final float x, final float y, final float w, final float h, final float vw) { runOnUiThread(new Runnable() { @Override public void run() { float k = web.getWidth() / Math.max(1, vw); video.open(id, Math.round(x * k), Math.round(y * k), Math.round(w * k), Math.round(h * k)); } }); }
        @JavascriptInterface public void ytMove(final float x, final float y, final float w, final float h, final float vw) { runOnUiThread(new Runnable() { @Override public void run() { float k = web.getWidth() / Math.max(1, vw); video.move(Math.round(x * k), Math.round(y * k), Math.round(w * k), Math.round(h * k)); } }); }
        @JavascriptInterface public void ytDo(final String c, final double x, final double y) { runOnUiThread(new Runnable() { @Override public void run() { video.go(c, x, y); } }); }
        @JavascriptInterface public void ytClose() { runOnUiThread(new Runnable() { @Override public void run() { video.close(); } }); }
        @JavascriptInterface public String shared() { String t = shared; shared = ""; return t; }
        /** Otevře stránku učitele nebo video v prohlížeči či YouTube. */
        @JavascriptInterface public void link(String u) {
            Uri x = Uri.parse(u); if (!"https".equals(x.getScheme()) || x.getHost() == null || !(LINKS.contains(x.getHost()) || (x.getHost().equals("github.com") && String.valueOf(x.getPath()).startsWith("/" + Updater.REPO + "/")))) return;
            try { startActivity(new Intent(Intent.ACTION_VIEW, x)); } catch (RuntimeException e) { say("noLink", ""); }
        }
        @JavascriptInterface public String lessonHits() { return Native.lessonHits(); }
        @JavascriptInterface public void source(int s) { Native.source(s); }
        @JavascriptInterface public void channel(int c) { Native.channel(c); }
        @JavascriptInterface public float pitch() { return Native.pitch(); }
        @JavascriptInterface public void latencyTest() { Native.latencyTest(); }
        @JavascriptInterface public void loop(int c) { Native.loop(c); }
        @JavascriptInterface public void loopVol(float v) { Native.loopVol(v); }
        @JavascriptInterface public void drums(int p, float b, float v) { Native.drums(p, b, v); }
        @JavascriptInterface public void track(int p, int s, float sp, float v, int a, int b) { Native.track(p, s, sp, v, a, b); }
        @JavascriptInterface public String measure(int go) { return Native.measure(go); }
        @JavascriptInterface public String trackBands(int a, int b) { return Native.trackBands(a, b); }
        @JavascriptInterface public void save(String k, String v) { prefs.edit().putString(k, v).apply(); }
        // location.reload() WebView bez vlastního klienta tiše ignoruje, stránku proto načte znovu appka
        @JavascriptInterface public void reload() { runOnUiThread(new Runnable() { @Override public void run() { web.reload(); } }); }
        @JavascriptInterface public String load(String k) { return prefs.getString(k, ""); }
        @JavascriptInterface public String asset(String n) { if (!n.matches("[a-z0-9]+\\.json")) return ""; try (InputStream in = getAssets().open(n)) { return new String(readAll(in), StandardCharsets.UTF_8); } catch (IOException e) { return ""; } }
        @JavascriptInterface public void typing(boolean t) { typing = t; }
        @JavascriptInterface public void tick() { runOnUiThread(new Runnable() { @Override public void run() { web.performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP); } }); }
        @JavascriptInterface public void home() { runOnUiThread(new Runnable() { @Override public void run() { moveTaskToBack(true); } }); }

        private void pick(final int req, final String type, final boolean multi) { runOnUiThread(new Runnable() { @Override public void run() { try { startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType(type).putExtra(Intent.EXTRA_ALLOW_MULTIPLE, multi), req); } catch (RuntimeException ignored) { } } }); }
        @JavascriptInterface public void pickGear() { pick(REQ_FILE, "*/*", true); }
        @JavascriptInterface public void pickTrack() { pick(REQ_TRACK, "audio/*", false); }
        @JavascriptInterface public void pickJson() { pick(REQ_JSON, "*/*", false); }
        @JavascriptInterface public void saveFile(final String name, String text) { saveText = text; runOnUiThread(new Runnable() { @Override public void run() { startActivityForResult(new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("application/json").putExtra(Intent.EXTRA_TITLE, name), REQ_SAVE); } }); }
        @JavascriptInterface public void shareText(String t) { startActivity(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, t), "Sdílet")); }
        @JavascriptInterface public void web(String u) { if (allowed(u)) startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(u))); }
        @JavascriptInterface public void remove(final String id, final boolean ir) { if (!id.startsWith("u:") || id.contains("/")) return; Native.forget(id); File f = new File(dir(ir ? "ir" : "nam"), id.substring(2)); f.delete(); }

        /** Stáhne aparát nebo reprobox a zařadí ho do knihovny. */
        @JavascriptInterface public void download(final String url, final String name, final String title, final String bearer, final String src) {
            if (!allowed(url)) { say("noDownload", title); return; }
            io.execute(new Runnable() { @Override public void run() {
                try {
                    HttpURLConnection c = connect(url, "GET", "", bearer);
                    int code = c.getResponseCode();
                    if (code != 200) { say("noDownload", title + " (" + code + ")"); return; }
                    byte[] d; try (InputStream in = c.getInputStream()) { d = readAll(in); }
                    store(name, d, title, src);
                } catch (IOException e) { say("noDownload", title); }
            } });
        }
        /** Volání API TONE3000; odpověď přijde jako onNative('http', {id, code, body}). */
        @JavascriptInterface public void http(final int id, final String method, final String url, final String body, final String bearer) {
            if (!allowed(url)) return;
            io.execute(new Runnable() { @Override public void run() {
                int code = 0; String txt = "";
                try { HttpURLConnection c = connect(url, method, body, bearer); code = c.getResponseCode(); InputStream in = code < 400 ? c.getInputStream() : c.getErrorStream(); if (in != null) { txt = new String(readAll(in), StandardCharsets.UTF_8); in.close(); } } catch (IOException ignored) { }
                try { sayRaw("http", new JSONObject().put("id", id).put("code", code).put("body", txt).toString()); } catch (JSONException ignored) { }
            } });
        }
        @JavascriptInterface public void auth(final String url) { if (allowed(url)) runOnUiThread(new Runnable() { @Override public void run() { openAuth(url); } }); }
        @JavascriptInterface public String pkce() {
            byte[] r = new byte[48]; new SecureRandom().nextBytes(r); int f = Base64.URL_SAFE | Base64.NO_WRAP | Base64.NO_PADDING; String v = Base64.encodeToString(r, f);
            try { return v + " " + Base64.encodeToString(MessageDigest.getInstance("SHA-256").digest(v.getBytes(StandardCharsets.US_ASCII)), f); } catch (java.security.NoSuchAlgorithmException e) { return ""; }
        }

        // aktualizace appky
        @JavascriptInterface public String version() { return upd.version(); }
        @JavascriptInterface public void updCheck() { io.execute(new Runnable() { @Override public void run() { upd.check(); } }); }
        @JavascriptInterface public void updGet() { io.execute(new Runnable() { @Override public void run() { upd.get(); } }); }
        @JavascriptInterface public boolean updReady() { return upd.ready(); }
        @JavascriptInterface public boolean updInstall() { if (!upd.ready()) return false; runOnUiThread(new Runnable() { @Override public void run() { install(false); } }); return true; }

        // ovládání z jiného zařízení
        @JavascriptInterface public boolean dalStart() { prefs.edit().putString("dalKod", dalka.code()).apply(); return dalka.start(); }
        @JavascriptInterface public void dalStop() { dalka.stop(); }
        @JavascriptInterface public void dalRenew() { prefs.edit().putString("dalKod", dalka.renew()).apply(); }
        @JavascriptInterface public String dalInfo() { try { return new JSONObject().put("on", dalka.running() ? 1 : 0).put("port", dalka.port()).put("code", dalka.code()).put("n", dalka.count()).put("a", new org.json.JSONArray(Dalka.addresses())).toString(); } catch (JSONException e) { return "{}"; } }
        @JavascriptInterface public void dalSend(String t, int except, boolean drop) { dalka.send(t, except, drop); }
        @JavascriptInterface public void dalTo(int id, String t) { dalka.sendTo(id, t); }
        @JavascriptInterface public void dim(final boolean d) { runOnUiThread(new Runnable() { @Override public void run() { WindowManager.LayoutParams p = getWindow().getAttributes(); p.screenBrightness = d ? .01f : WindowManager.LayoutParams.BRIGHTNESS_OVERRIDE_NONE; getWindow().setAttributes(p); } }); }
        /** Otevře v telefonu nastavení režimu Nerušit. */
        @JavascriptInterface public void dnd() { runOnUiThread(new Runnable() { @Override public void run() {
            for (String a : new String[]{"android.settings.ZEN_MODE_SETTINGS", android.provider.Settings.ACTION_SOUND_SETTINGS}) try { startActivity(new Intent(a)); return; } catch (RuntimeException ignored) { }
        } }); }
        @JavascriptInterface public String midiList() { return midi.list(); }
        @JavascriptInterface public void midiBluetooth() { runOnUiThread(new Runnable() { @Override public void run() {
            if (Build.VERSION.SDK_INT < 31) { if (checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) != PackageManager.PERMISSION_GRANTED) requestPermissions(new String[]{Manifest.permission.ACCESS_FINE_LOCATION}, REQ_BT); else midi.bluetooth(); }
            else if (checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) != PackageManager.PERMISSION_GRANTED || checkSelfPermission(Manifest.permission.BLUETOOTH_SCAN) != PackageManager.PERMISSION_GRANTED) requestPermissions(new String[]{Manifest.permission.BLUETOOTH_CONNECT, Manifest.permission.BLUETOOTH_SCAN}, REQ_BT);
            else midi.bluetooth();
        } }); }

        // nahrávky: nejdřív do soukromé složky, po dokončení do Hudby
        @JavascriptInterface public boolean recStart(boolean tools) { File d = dir("rec"); return Native.recStart(new File(d, "wet.wav").getPath(), new File(d, "dry.wav").getPath(), tools); }
        @JavascriptInterface public void recStop(final String name, final boolean dry) { io.execute(new Runnable() { @Override public void run() {
            double s = Native.recStop(); if (s < .3) { say("noRec", ""); return; }
            try { String u = publish(new File(dir("rec"), "wet.wav"), name + ".wav"), v = dry ? publish(new File(dir("rec"), "dry.wav"), name + " (čistá kytara).wav") : ""; sayRaw("rec", new JSONObject().put("n", name).put("s", s).put("u", u).put("d", v).toString()); } catch (IOException | JSONException | RuntimeException e) { say("noRec", ""); }
        } }); }
        private String publish(File f, String name) throws IOException {
            ContentResolver r = getContentResolver(); ContentValues v = new ContentValues();
            v.put(MediaStore.Audio.Media.DISPLAY_NAME, name); v.put(MediaStore.Audio.Media.MIME_TYPE, "audio/x-wav"); v.put(MediaStore.Audio.Media.RELATIVE_PATH, "Music/Aparatove studio"); v.put(MediaStore.Audio.Media.IS_PENDING, 1);
            Uri u = r.insert(MediaStore.Audio.Media.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY), v); if (u == null) throw new IOException("úložiště");
            try (InputStream in = new FileInputStream(f); OutputStream o = r.openOutputStream(u)) { byte[] b = new byte[65536]; int n; while ((n = in.read(b)) > 0) o.write(b, 0, n); }
            v.clear(); v.put(MediaStore.Audio.Media.IS_PENDING, 0); r.update(u, v, null, null); return u.toString();
        }
        @JavascriptInterface public void openRec(String u, boolean share) {
            if (!u.startsWith("content://media/")) return;
            Uri x = Uri.parse(u); Intent i = share ? new Intent(Intent.ACTION_SEND).setType("audio/x-wav").putExtra(Intent.EXTRA_STREAM, x) : new Intent(Intent.ACTION_VIEW).setDataAndType(x, "audio/x-wav");
            try { startActivity(Intent.createChooser(i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), share ? "Sdílet nahrávku" : "Přehrát")); } catch (RuntimeException ignored) { }
        }
        @JavascriptInterface public void recToTrack(final String u) { if (!u.startsWith("content://media/")) return; io.execute(new Runnable() { @Override public void run() { try { Decoder x = Decoder.open(MainActivity.this, Uri.parse(u)); Native.trackData(x.pcm, x.n); say("track", nameOf(Uri.parse(u))); } catch (IOException e) { say("noTrack", ""); } } }); }
    }
}
