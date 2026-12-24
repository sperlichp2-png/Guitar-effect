package cz.sperlich.kytara;

import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothManager;
import android.bluetooth.le.BluetoothLeScanner;
import android.bluetooth.le.ScanCallback;
import android.bluetooth.le.ScanFilter;
import android.bluetooth.le.ScanResult;
import android.bluetooth.le.ScanSettings;
import android.content.Context;
import android.media.midi.MidiDevice;
import android.media.midi.MidiDeviceInfo;
import android.media.midi.MidiManager;
import android.media.midi.MidiOutputPort;
import android.media.midi.MidiReceiver;
import android.os.Handler;
import android.os.Looper;
import android.os.ParcelUuid;

import java.io.IOException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Map;

/** MIDI pedály přes USB i Bluetooth. Zprávy předává jako tři čísla. */
final class Midi {
    interface Out { void msg(int st, int a, int b); void state(String text); }
    private static final ParcelUuid SVC = ParcelUuid.fromString("03B80E5A-EDE8-4B33-A751-6CE34EC4C700");
    private final MidiManager mm;
    private final Context ctx;
    private final Out out;
    private final Handler h = new Handler(Looper.getMainLooper());
    private final Map<String, MidiDevice> open = new java.util.concurrent.ConcurrentHashMap<>();   // čte ho i vlákno stránky
    private MidiManager.DeviceCallback cb;
    private ScanCallback scan;

    Midi(Context c, Out o) {
        ctx = c; out = o; mm = (MidiManager) c.getSystemService(Context.MIDI_SERVICE);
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

    private void openInfo(final MidiDeviceInfo i) {
        if (i.getOutputPortCount() == 0 || open.containsKey(key(i))) return;
        try { mm.openDevice(i, new MidiManager.OnDeviceOpenedListener() { @Override public void onDeviceOpened(MidiDevice d) { if (d != null) attach(d); } }, h); } catch (RuntimeException ignored) { }
    }
    private void attach(MidiDevice d) {
        if (open.containsKey(key(d.getInfo()))) return;
        open.put(key(d.getInfo()), d);
        for (int p = 0; p < d.getInfo().getOutputPortCount(); p++) {
            MidiOutputPort port = d.openOutputPort(p);
            if (port != null) port.connect(new Parser());
        }
        out.state("Připojeno: " + name(d.getInfo()));
    }
    private void close(String k) { MidiDevice d = open.remove(k); if (d != null) { try { d.close(); } catch (IOException ignored) { } out.state("Odpojeno: " + name(d.getInfo())); } }
    String list() { ArrayList<String> l = new ArrayList<>(); for (MidiDevice d : open.values()) l.add(name(d.getInfo())); return l.isEmpty() ? "" : android.text.TextUtils.join(", ", l); }

    /** Vyžaduje oprávnění BLUETOOTH_SCAN a BLUETOOTH_CONNECT (Android 12+). */
    void bluetooth() {
        try {
            BluetoothManager bm = (BluetoothManager) ctx.getSystemService(Context.BLUETOOTH_SERVICE);
            BluetoothAdapter a = bm == null ? null : bm.getAdapter();
            final BluetoothLeScanner s = a == null || !a.isEnabled() ? null : a.getBluetoothLeScanner();
            if (s == null || mm == null) { out.state("Zapni v telefonu Bluetooth."); return; }
            stopScan(s);
            scan = new ScanCallback() {
                @Override public void onScanResult(int t, ScanResult r) {
                    stopScan(s);
                    BluetoothDevice d = r.getDevice();
                    out.state("Našel jsem pedál, připojuju…");
                    mm.openBluetoothDevice(d, new MidiManager.OnDeviceOpenedListener() { @Override public void onDeviceOpened(MidiDevice m) { if (m != null) attach(m); else out.state("Pedál se nepodařilo připojit."); } }, h);
                }
            };
            s.startScan(Collections.singletonList(new ScanFilter.Builder().setServiceUuid(SVC).build()), new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(), scan);
            out.state("Hledám Bluetooth MIDI pedál…");
            h.postDelayed(new Runnable() { @Override public void run() { if (scan != null) { stopScan(s); out.state("Žádný Bluetooth MIDI pedál jsem nenašel."); } } }, 15000);
        } catch (SecurityException e) { out.state("Chybí povolení k Bluetooth."); }
    }
    private void stopScan(BluetoothLeScanner s) { if (scan != null) { try { s.stopScan(scan); } catch (RuntimeException ignored) { } scan = null; } }
    void closeAll() { if (mm != null && cb != null) mm.unregisterDeviceCallback(cb); for (MidiDevice d : open.values()) try { d.close(); } catch (IOException ignored) { } open.clear(); }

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
