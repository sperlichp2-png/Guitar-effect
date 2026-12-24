package cz.sperlich.kytara;

import android.Manifest;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothProfile;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanFilter;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.media.midi.MidiDevice;
import android.media.midi.MidiDeviceInfo;
import android.media.midi.MidiManager;
import android.media.midi.MidiOutputPort;
import android.media.midi.MidiReceiver;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelUuid;

import java.io.IOException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;

/** MIDI pedály přes USB i Bluetooth. Zprávy předává jako tři čísla. Známé Bluetooth pedály připojuje sám, i po výpadku. */
final class Midi {
    interface Out { void msg(int st, int a, int b); void state(String text); void gone(String name); }
    private static final ParcelUuid SVC = ParcelUuid.fromString("03B80E5A-EDE8-4B33-A751-6CE34EC4C700");
    private static final int FIND = 15000, WATCH = 300000;
    private final MidiManager mm;
    private final Context ctx;
    private final Out out;
    private final SharedPreferences prefs;
    private final Handler h = new Handler(Looper.getMainLooper());
    private final Map<String, MidiDevice> open = new ConcurrentHashMap<>();   // čte ho i vlákno stránky
    /** Bluetooth pedály, které už byly připojené: „adresa jméno“. Některé pedály adresu mění, pak platí jméno. */
    private final Set<String> known = new HashSet<>();
    private final Set<String> opening = new HashSet<>();
    private MidiManager.DeviceCallback cb;
    private BluetoothLeScanner scanner;
    private ScanCallback scan;
    private boolean asked, closed;
    private final Runnable end = new Runnable() { @Override public void run() { boolean a = asked && scan != null; stopScan(); if (a) out.state("Žádný Bluetooth MIDI pedál jsem nenašel. Je zapnutý a není připojený k jiné aplikaci?"); } };

    Midi(Context c, SharedPreferences p, Out o) {
        ctx = c; out = o; prefs = p; known.addAll(p.getStringSet("midiBt", Collections.<String>emptySet())); mm = (MidiManager) c.getSystemService(Context.MIDI_SERVICE);
        if (mm == null) return;
        cb = new MidiManager.DeviceCallback() {
            @Override public void onDeviceAdded(MidiDeviceInfo i) { openInfo(i); }
            @Override public void onDeviceRemoved(MidiDeviceInfo i) { close(key(i)); }
        };
        mm.registerDeviceCallback(cb, h);
        for (MidiDeviceInfo i : mm.getDevices()) openInfo(i);
    }
    private static String key(MidiDeviceInfo i) { return "" + i.getId(); }
    private static String name(MidiDeviceInfo i) { String n = i.getProperties().getString(MidiDeviceInfo.PROPERTY_NAME); return n == null ? "MIDI" : n; }
    private static BluetoothDevice bt(MidiDeviceInfo i) { return i.getProperties().getParcelable(MidiDeviceInfo.PROPERTY_BLUETOOTH_DEVICE); }
    private String label(BluetoothDevice d) { String n = null; try { n = d.getName(); } catch (SecurityException ignored) { } return d.getAddress() + " " + (n == null ? "" : n); }
    private boolean isKnown(BluetoothDevice d) { String l = label(d), n = l.substring(18); for (String k : known) if (k.regionMatches(0, l, 0, 17) || !n.isEmpty() && k.length() > 18 && k.substring(18).equals(n)) return true; return false; }
    private boolean isOpen(BluetoothDevice d) { for (MidiDevice m : open.values()) { BluetoothDevice b = bt(m.getInfo()); if (b != null && b.getAddress().equals(d.getAddress())) return true; } return false; }
    private int btOpen() { int n = 0; for (MidiDevice m : open.values()) if (bt(m.getInfo()) != null) n++; return n; }

    private void openInfo(final MidiDeviceInfo i) {
        if (i.getOutputPortCount() == 0 || open.containsKey(key(i)) || bt(i) != null && (!isKnown(bt(i)) || opening.contains(bt(i).getAddress()))) return;
        try { mm.openDevice(i, new MidiManager.OnDeviceOpenedListener() { @Override public void onDeviceOpened(MidiDevice d) { if (d != null) attach(d); } }, h); } catch (RuntimeException ignored) { }
    }
    private void attach(MidiDevice d) {
        if (closed || open.containsKey(key(d.getInfo()))) { if (closed) try { d.close(); } catch (IOException ignored) { } return; }
        open.put(key(d.getInfo()), d);
        for (int p = 0; p < d.getInfo().getOutputPortCount(); p++) {
            MidiOutputPort port = d.openOutputPort(p);
            if (port != null) port.connect(new Parser());
        }
        BluetoothDevice b = bt(d.getInfo());
        if (b != null) { opening.remove(b.getAddress()); if (!isKnown(b)) { known.add(label(b)); prefs.edit().putStringSet("midiBt", new HashSet<>(known)).apply(); } }
        out.state("Připojeno: " + list());
    }
    private void close(String k) {
        MidiDevice d = open.remove(k); if (d == null) return;
        boolean b = bt(d.getInfo()) != null; String n = name(d.getInfo()); try { d.close(); } catch (IOException ignored) { }
        out.state(open.isEmpty() ? "Odpojeno: " + n : "Připojeno: " + list()); out.gone(n);
        if (b) h.postDelayed(new Runnable() { @Override public void run() { resume(); } }, 1500);
    }
    String list() { ArrayList<String> l = new ArrayList<>(); for (MidiDevice d : open.values()) l.add(name(d.getInfo())); return l.isEmpty() ? "" : android.text.TextUtils.join(", ", l); }

    private boolean may() {
        if (Build.VERSION.SDK_INT < 31) return ctx.checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED;
        return ctx.checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) == PackageManager.PERMISSION_GRANTED && ctx.checkSelfPermission(Manifest.permission.BLUETOOTH_SCAN) == PackageManager.PERMISSION_GRANTED;
    }
    /** Potichu hledá pedály, které už někdy byly připojené. Volá se po návratu do appky a po výpadku spojení. */
    void resume() { if (!closed && mm != null && !known.isEmpty() && btOpen() < known.size() && may() && scan == null) look(false); }
    void pause() { if (!asked) stopScan(); }
    /** Hledání tlačítkem: připojí první pedál, který se ozve. Vyžaduje oprávnění BLUETOOTH_SCAN a BLUETOOTH_CONNECT (Android 12+). */
    void bluetooth() { stopScan(); look(true); }

    private void look(final boolean ask) {
        try {
            BluetoothManager bm = (BluetoothManager) ctx.getSystemService(Context.BLUETOOTH_SERVICE);
            BluetoothAdapter a = bm == null ? null : bm.getAdapter();
            scanner = a == null || !a.isEnabled() ? null : a.getBluetoothLeScanner();
            if (scanner == null || mm == null) { if (ask) out.state("Zapni v telefonu Bluetooth."); return; }
            // Spárovaný a už spojený pedál se při hledání neozývá, proto se zkusí rovnou.
            List<BluetoothDevice> on = bm.getConnectedDevices(BluetoothProfile.GATT);
            for (BluetoothDevice d : on) { boolean midi = false; ParcelUuid[] u = d.getUuids(); if (u != null) for (ParcelUuid x : u) midi |= SVC.equals(x); if (!isOpen(d) && (midi || isKnown(d))) connect(d, false); }
            asked = ask;
            scan = new ScanCallback() {
                @Override public void onScanResult(int t, ScanResult r) {
                    BluetoothDevice d = r.getDevice(); if (scan == null || isOpen(d) || !ask && !isKnown(d)) return;
                    if (ask) { stopScan(); out.state("Našel jsem pedál, připojuju…"); }
                    connect(d, ask);
                }
            };
            scanner.startScan(Collections.singletonList(new ScanFilter.Builder().setServiceUuid(SVC).build()), new ScanSettings.Builder().setScanMode(ask ? ScanSettings.SCAN_MODE_LOW_LATENCY : ScanSettings.SCAN_MODE_BALANCED).build(), scan);
            if (ask) out.state("Hledám Bluetooth MIDI pedál…");
            h.postDelayed(end, ask ? FIND : WATCH);
        } catch (SecurityException e) { scan = null; if (ask) out.state("Chybí povolení k Bluetooth."); }
        catch (RuntimeException e) { scan = null; if (ask) out.state("Bluetooth teď neodpovídá. Vypni ho a zapni."); }
    }
    private void connect(final BluetoothDevice d, final boolean ask) {
        if (!opening.add(d.getAddress())) return;
        h.postDelayed(new Runnable() { @Override public void run() { opening.remove(d.getAddress()); } }, 12000);
        mm.openBluetoothDevice(d, new MidiManager.OnDeviceOpenedListener() { @Override public void onDeviceOpened(MidiDevice m) {
            opening.remove(d.getAddress());
            if (m != null) { if (known.isEmpty() || !isKnown(d)) { known.add(label(d)); prefs.edit().putStringSet("midiBt", new HashSet<>(known)).apply(); } attach(m); if (btOpen() >= known.size()) stopScan(); }
            else if (ask) out.state("Pedál se nepodařilo připojit.");
        } }, h);
    }
    private void stopScan() { h.removeCallbacks(end); if (scan != null) { try { scanner.stopScan(scan); } catch (RuntimeException ignored) { } scan = null; } asked = false; }
    void closeAll() { closed = true; stopScan(); if (mm != null && cb != null) mm.unregisterDeviceCallback(cb); for (MidiDevice d : open.values()) try { d.close(); } catch (IOException ignored) { } open.clear(); }

    private final class Parser extends MidiReceiver {
        private int st, a = -1;
        @Override public void onSend(byte[] b, int off, int n, long t) {
            for (int i = off; i < off + n; i++) {
                int v = b[i] & 255;
                if (v >= 0xF8) continue;
                if (v >= 0x80) { st = v < 0xF0 ? v : 0; a = -1; continue; }
                if (st == 0) continue;
                int hi = st & 0xF0;
                if (hi == 0xC0 || hi == 0xD0) { out.msg(st, v, 0); continue; }
                if (a < 0) a = v; else { out.msg(st, a, v); a = -1; }
            }
        }
    }
}
