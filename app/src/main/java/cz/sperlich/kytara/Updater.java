package cz.sperlich.kytara;

import android.content.Context;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.net.Uri;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Locale;
import java.util.Set;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Aktualizace z vydání na GitHubu: najde novou verzi, stáhne ji, ověří otisk i podpis a předá ji instalátoru Androidu. */
final class Updater {
    interface Out { void say(JSONObject o); }
    static final String REPO = "sperlichp2-png/Guitar-effect", SOUBOR = "aparatove-studio.apk";
    private final Context c;
    private final Out out;
    private String url = "", hash = "";
    private long size, code;
    private boolean busy;

    Updater(Context c, Out out) { this.c = c; this.out = out; }

    static File file(Context c) { return new File(c.getCacheDir(), "aktualizace.apk"); }
    private PackageInfo mine() throws IOException { try { return c.getPackageManager().getPackageInfo(c.getPackageName(), PackageManager.GET_SIGNING_CERTIFICATES); } catch (PackageManager.NameNotFoundException e) { throw new IOException(e); } }
    String version() { try { PackageInfo p = mine(); return p.getLongVersionCode() + "|" + p.versionName; } catch (IOException e) { return "0|?"; } }
    private boolean debug() { return (c.getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0; }
    /** Adresa pro zkoušku ve virtuálním telefonu, ve vydané appce neplatí. */
    private String test() { return debug() ? c.getSharedPreferences("studio", Context.MODE_PRIVATE).getString("updTest", "") : ""; }
    private void err(String t) { try { out.say(new JSONObject().put("st", "err").put("t", t)); } catch (JSONException ignored) { } }
    private static HttpURLConnection open(String u) throws IOException { HttpURLConnection h = (HttpURLConnection) new URL(u).openConnection(); h.setConnectTimeout(15000); h.setReadTimeout(30000); h.setRequestProperty("User-Agent", "AparatoveStudio"); return h; }

    synchronized void check() {
        if (busy) return;
        String t = test();
        try {
            HttpURLConnection h = open(t.isEmpty() ? "https://api.github.com/repos/" + REPO + "/releases/latest" : t); h.setRequestProperty("Accept", "application/vnd.github+json");
            int r = h.getResponseCode(); if (r != 200) { err(r == 403 || r == 429 ? "GitHub teď odmítá další dotazy. Zkus to za hodinu." : "GitHub neodpověděl (" + r + "). Zkus to za chvíli."); return; }
            JSONObject o; try (InputStream in = h.getInputStream()) { o = new JSONObject(new String(MainActivity.readAll(in), StandardCharsets.UTF_8)); }
            Matcher m = Pattern.compile("v(\\d+\\.\\d+\\.(\\d+))").matcher(o.getString("tag_name")); if (!m.matches()) throw new JSONException("tag");
            long now = mine().getLongVersionCode(); JSONArray a = o.getJSONArray("assets"); url = "";
            for (int i = 0; i < a.length(); i++) { JSONObject x = a.getJSONObject(i); if (!SOUBOR.equals(x.optString("name"))) continue; String u = x.getString("browser_download_url"); if (t.isEmpty() && !u.startsWith("https://github.com/" + REPO + "/releases/download/")) continue; url = u; size = x.getLong("size"); hash = x.optString("digest").replace("sha256:", "").toLowerCase(Locale.ROOT); }
            code = Long.parseLong(m.group(2)); if (code <= now) file(c).delete();
            out.say(new JSONObject().put("st", "info").put("code", url.isEmpty() ? now : code).put("name", m.group(1)).put("notes", o.optString("body")).put("size", size));
        } catch (IOException e) { err("Nejde se připojit na GitHub. Zkontroluj internet."); } catch (JSONException e) { err("Odpověď z GitHubu nedává smysl. Zkus to za chvíli."); }
    }

    void get() {
        synchronized (this) { if (busy) return; busy = true; }
        File f = file(c);
        try {
            if (url.isEmpty()) { err("Nejdřív zkontroluj, jestli je nová verze."); return; }
            HttpURLConnection h = open(url); if (h.getResponseCode() != 200) { err("Stažení se nepovedlo (" + h.getResponseCode() + ")."); return; }
            MessageDigest d = MessageDigest.getInstance("SHA-256"); long n = 0; int last = -1;
            try (InputStream in = h.getInputStream(); OutputStream o = new FileOutputStream(f)) { byte[] b = new byte[65536]; int k; while ((k = in.read(b)) > 0) { n += k; if (n > size) break; o.write(b, 0, k); d.update(b, 0, k); int p = (int) (99 * n / Math.max(1, size)); if (p != last) { last = p; out.say(new JSONObject().put("st", "get").put("p", p)); } } }
            StringBuilder s = new StringBuilder(); for (byte x : d.digest()) s.append(String.format(Locale.ROOT, "%02x", x));
            if (n != size || (!hash.isEmpty() && !hash.contentEquals(s))) { f.delete(); err("Soubor se stáhl poškozený. Zkus to znovu."); return; }
            String e = suits(f); if (!e.isEmpty()) { f.delete(); err(e); return; }
            out.say(new JSONObject().put("st", "ready"));
        } catch (IOException e) { f.delete(); err("Stahování se přerušilo. Zkus to znovu."); } catch (JSONException | java.security.NoSuchAlgorithmException e) { err("Stažení se nepovedlo."); } finally { synchronized (this) { busy = false; } }
    }

    /** Prázdný text, když se soubor dá nainstalovat přes tuhle appku. */
    private String suits(File f) throws IOException {
        PackageInfo p = c.getPackageManager().getPackageArchiveInfo(f.getPath(), PackageManager.GET_SIGNING_CERTIFICATES), m = mine();
        if (p == null || !c.getPackageName().equals(p.packageName)) return "Stažený soubor není tahle appka.";
        if (p.getLongVersionCode() <= m.getLongVersionCode()) return "Tuhle verzi už máš.";
        if (p.signingInfo == null || m.signingInfo == null) return "";
        Set<Signature> a = new HashSet<>(Arrays.asList(p.signingInfo.getApkContentsSigners())), b = new HashSet<>(Arrays.asList(m.signingInfo.getApkContentsSigners()));
        return a.equals(b) ? "" : "Nová verze má jiný podpis a přes tuhle se nenainstaluje. Zálohuj si zvuky, appku odinstaluj a novou nainstaluj ručně.";
    }

    boolean ready() { return file(c).exists(); }
    Intent installer() { return new Intent(Intent.ACTION_VIEW).setDataAndType(Uri.parse("content://" + c.getPackageName() + ".apk/" + SOUBOR), "application/vnd.android.package-archive").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION); }
}
