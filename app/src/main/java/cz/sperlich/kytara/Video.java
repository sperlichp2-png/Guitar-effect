package cz.sperlich.kytara;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.net.Uri;
import android.view.ViewGroup;
import android.webkit.JavascriptInterface;
import android.webkit.RenderProcessGoneDetail;
import android.webkit.WebResourceRequest;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;

import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.Locale;

/**
 * Oficiální přehrávač YouTube ve vlastním okně nad appkou. Stránka z YouTube nemá přístup k mostu appky,
 * umí jen poslat zprávu o čase a stavu. Volá se jen z hlavního vlákna.
 */
final class Video {
    interface Out { void ev(String json); void open(Uri u); }
    /** YouTube chce vědět, která appka video vkládá: podle jeho pravidel je to https://<id appky>. */
    private static final String ME = "https://cz.sperlich.kytara/";
    private final Activity act;
    private final FrameLayout root;
    private final Out out;
    private WebView v;
    private String html = "";
    /** Povely zadané dřív, než se stránka načte (rychlost, hlasitost, smyčka). Předají se hned po načtení. */
    private final java.util.LinkedHashMap<String, String> wait = new java.util.LinkedHashMap<>();
    private boolean ready;

    Video(Activity a, FrameLayout r, Out o) { act = a; root = r; out = o; }

    @SuppressLint({"SetJavaScriptEnabled", "AddJavascriptInterface"})
    void open(String id, int x, int y, int w, int h) {
        if (!id.matches("[A-Za-z0-9_-]{11}") || w < 100 || h < 60) return;
        close();
        if (html.isEmpty()) try (InputStream in = act.getAssets().open("yt.html")) { html = new String(MainActivity.readAll(in), StandardCharsets.UTF_8); } catch (IOException e) { return; }
        final WebView n = new WebView(act);
        v = n; ready = false; wait.clear();
        n.setBackgroundColor(0xFF000000);
        n.getSettings().setJavaScriptEnabled(true);
        n.getSettings().setDomStorageEnabled(true);
        n.getSettings().setMediaPlaybackRequiresUserGesture(false);
        n.getSettings().setAllowFileAccess(false);
        n.getSettings().setAllowContentAccess(false);
        n.addJavascriptInterface(new Object() { @JavascriptInterface public void ready() { root.post(new Runnable() { @Override public void run() { flush(n); } }); }
            @JavascriptInterface public void ev(String j) { if (v == n && j != null && j.length() < 2000) out.ev(j); } }, "Y");
        n.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView w, WebResourceRequest q) {
                if (!q.isForMainFrame()) return false;
                if (q.hasGesture() && "https".equals(q.getUrl().getScheme())) out.open(q.getUrl());
                return true;
            }
            @Override public void onPageFinished(WebView w, String u) { flush(n); }
            @Override public boolean onRenderProcessGone(WebView w, RenderProcessGoneDetail d) { if (v == n) { close(); out.ev("{\"e\":\"5\"}"); } return true; }
        });
        root.addView(n, at(x, y, w, h));
        n.loadDataWithBaseURL(ME, html.replace("@ID@", id), "text/html", "utf-8", null);
    }
    void move(int x, int y, int w, int h) { if (v != null && w >= 100 && h >= 60) v.setLayoutParams(at(x, y, w, h)); }
    private void flush(WebView n) { if (v != n || ready) return; ready = true; for (String j : wait.values()) n.evaluateJavascript(j, null); wait.clear(); }
    void go(String c, double x, double y) {
        if (v == null || !c.matches("play|pause|seek|rate|vol|loop")) return;
        String j = String.format(Locale.ROOT, "go('%s',%.3f,%.3f)", c, x, y);
        if (ready) v.evaluateJavascript(j, null); else { String k = c.equals("pause") ? "play" : c; wait.remove(k); wait.put(k, j); }
    }
    void pause() { if (v != null) { go("pause", 0, 0); v.onPause(); } }
    void resume() { if (v != null) v.onResume(); }
    void close() { if (v == null) return; WebView o = v; v = null; root.removeView(o); o.destroy(); }
    private static FrameLayout.LayoutParams at(int x, int y, int w, int h) { FrameLayout.LayoutParams p = new FrameLayout.LayoutParams(w, h); p.leftMargin = x; p.topMargin = y; return p; }
}
