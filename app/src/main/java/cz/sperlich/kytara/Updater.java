package cz.sperlich.kytara;

import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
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
    private String test() { return debug() ? prefs().getString("updTest", "") : ""; }
    private void err(String t) { try { out.say(new JSONObject().put("st", "err").put("t", t)); } catch (JSONException ignored) { } }
    private static HttpURLConnection open(String u) throws IOException { HttpURLConnection h = (HttpURLConnection) new URL(u).openConnection(); h.setConnectTimeout(15000); h.setReadTimeout(30000); h.setRequestProperty("User-Agent", "AparatoveStudio"); return h; }

    private SharedPreferences prefs() { return c.getSharedPreferences("studio", Context.MODE_PRIVATE); }

    synchronized void check() {
        if (busy) return;
        String e; try { e = find(); } catch (RuntimeException x) { e = "Kontrola se nepovedla (" + x.getClass().getSimpleName() + ")."; }
        if (!e.isEmpty()) err(e);
    }

    /** Zjistí poslední vydání, zapamatuje si adresu souboru a ohlásí ho. Prázdný text = v pořádku. */
    private String find() {
        String t = test(), name, notes = "", u = "", h = ""; long n = 0;
        try {
            HttpURLConnection q = open(t.isEmpty() ? "https://api.github.com/repos/" + REPO + "/releases/latest" : t); q.setRequestProperty("Accept", "application/vnd.github+json");
            int r = q.getResponseCode();
            if (r == 200) {
                JSONObject o; try (InputStream in = q.getInputStream()) { o = new JSONObject(new String(MainActivity.readAll(in), StandardCharsets.UTF_8)); }
                name = o.getString("tag_name"); notes = o.optString("body"); JSONArray a = o.getJSONArray("assets");
                for (int i = 0; i < a.length(); i++) { JSONObject x = a.getJSONObject(i); if (!SOUBOR.equals(x.optString("name"))) continue; String v = x.getString("browser_download_url"); if (t.isEmpty() && !v.startsWith("https://github.com/" + REPO + "/releases/download/")) continue; u = v; n = x.getLong("size"); h = x.optString("digest").replace("sha256:", "").toLowerCase(Locale.ROOT); }
            } else {
                // GitHub omezuje počet dotazů na jednu síť, u mobilních operátorů ji sdílí hodně lidí. Stránka vydání omezená není a na poslední verzi přesměruje.
                q = open(t.isEmpty() ? "https://github.com/" + REPO + "/releases/latest" : t.replace("/latest", "/web")); q.setInstanceFollowRedirects(false); int w = q.getResponseCode(); String l = q.getHeaderField("Location"); int k = l == null ? -1 : l.lastIndexOf("/tag/");
                if (k < 0) return "GitHub neodpověděl (" + r + ", " + w + "). Zkus to za chvíli.";
                name = l.substring(k + 5); u = l.substring(0, k) + "/download/" + name + "/" + SOUBOR; if (t.isEmpty() && !u.startsWith("https://github.com/" + REPO + "/releases/download/")) return "GitHub odpověděl nečekanou adresou.";
            }
            Matcher m = Pattern.compile("v(\\d+\\.\\d+\\.(\\d+))").matcher(name); if (!m.matches()) return "Odpověď z GitHubu nedává smysl. Zkus to za chvíli.";
            long now = mine().getLongVersionCode(); code = Long.parseLong(m.group(2)); url = u; size = n; hash = h; if (code != prefs().getLong("updCode", 0)) file(c).delete();
            out.say(new JSONObject().put("st", "info").put("code", url.isEmpty() ? now : code).put("name", m.group(1)).put("notes", notes).put("size", size)); return "";
        } catch (IOException e) { return "Nejde se připojit na GitHub. Zkontroluj internet."; } catch (JSONException e) { return "Odpověď z GitHubu nedává smysl. Zkus to za chvíli."; }
    }

    /** Stáhne poslední vydání. Adresu si klidně zjistí sám: po zavření appky ji nezná. */
    void get() {
        synchronized (this) { if (busy) return; busy = true; }
        File f = file(c), t = new File(c.getCacheDir(), "aktualizace.part");
        try {
            if (url.isEmpty()) { String e = find(); if (!e.isEmpty()) { err(e); return; } if (url.isEmpty()) { err("U posledního vydání chybí soubor s appkou."); return; } }
            HttpURLConnection h = open(url); int r = h.getResponseCode(); if (r != 200) { url = ""; err("Stažení se nepovedlo (" + r + "). Zkus to znovu."); return; }
            if (size <= 0) size = h.getContentLength(); if (size <= 0 || size > 300000000) { err("GitHub nepověděl velikost souboru. Zkus to znovu."); return; }
            MessageDigest d = MessageDigest.getInstance("SHA-256"); long n = 0; int last = -1;
            try (InputStream in = h.getInputStream(); OutputStream o = new FileOutputStream(t)) { byte[] b = new byte[65536]; int k; while ((k = in.read(b)) > 0) { n += k; if (n > size) break; o.write(b, 0, k); d.update(b, 0, k); int p = (int) (99 * n / size); if (p != last) { last = p; out.say(new JSONObject().put("st", "get").put("p", p)); } } }
            StringBuilder s = new StringBuilder(); for (byte x : d.digest()) s.append(String.format(Locale.ROOT, "%02x", x));
            if (n != size || (!hash.isEmpty() && !hash.contentEquals(s))) { url = ""; err("Soubor se stáhl poškozený. Zkus to znovu."); return; }
            String e = suits(t); if (!e.isEmpty()) { err(e); return; }
            f.delete(); if (!t.renameTo(f)) { err("Soubor se nepodařilo uložit. Uvolni místo v telefonu."); return; }
            prefs().edit().putLong("updCode", code).apply(); out.say(new JSONObject().put("st", "ready"));
        } catch (IOException e) { err("Stahování se přerušilo. Zkus to znovu."); } catch (JSONException | java.security.NoSuchAlgorithmException | RuntimeException e) { err("Stažení se nepovedlo (" + e.getClass().getSimpleName() + ")."); } finally { t.delete(); synchronized (this) { busy = false; } }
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

    /** Je stažená a ověřená verze novější, než tahle? Přežije i zavření appky. */
    boolean ready() { try { if (!file(c).exists()) return false; if (prefs().getLong("updCode", 0) > mine().getLongVersionCode()) return true; file(c).delete(); return false; } catch (IOException e) { return false; } }
    Intent installer() { return new Intent(Intent.ACTION_VIEW).setDataAndType(Uri.parse("content://" + c.getPackageName() + ".apk/" + SOUBOR), "application/vnd.android.package-archive").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION); }
}
