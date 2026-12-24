package cz.sperlich.kytara;

import android.Manifest;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.os.IBinder;

/** Drží zvuk běžící i při zhasnutém displeji nebo v jiné aplikaci. */
public class AudioService extends Service {
    private String t(String cs, String en, String de) { String l = getSharedPreferences("studio", MODE_PRIVATE).getString("lang", ""); if (l.length() != 4) l = '"' + java.util.Locale.getDefault().getLanguage() + '"'; return l.equals("\"cs\"") || l.equals("\"sk\"") ? cs : l.equals("\"de\"") ? de : en; }
    @Override public IBinder onBind(Intent i) { return null; }
    @Override public int onStartCommand(Intent i, int f, int id) {
        NotificationManager nm = getSystemService(NotificationManager.class);
        nm.createNotificationChannel(new NotificationChannel("zvuk", t("Zvuk běží", "Sound is on", "Ton läuft"), NotificationManager.IMPORTANCE_LOW));
        PendingIntent pi = PendingIntent.getActivity(this, 0, new Intent(this, MainActivity.class), PendingIntent.FLAG_IMMUTABLE);
        Notification n = new Notification.Builder(this, "zvuk").setSmallIcon(R.drawable.ikona_oznameni).setContentTitle(t("Aparátové studio hraje", "Aparátové studio is playing", "Aparátové studio spielt")).setContentText(t("Klepnutím otevřeš aplikaci", "Tap to open the app", "Tippen öffnet die App")).setContentIntent(pi).setOngoing(true).build();
        // Druh „mikrofon“ smí služba ohlásit jen s povolením. Bez něj by ji Android odmítl a celou appku ukončil.
        boolean mic = checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED;
        try {
            if (Build.VERSION.SDK_INT >= 30) startForeground(1, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK | (mic ? ServiceInfo.FOREGROUND_SERVICE_TYPE_MICROPHONE : 0));
            else startForeground(1, n);
        } catch (RuntimeException e) { try { if (Build.VERSION.SDK_INT >= 29) startForeground(1, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK); } catch (RuntimeException x) { stopSelf(); } }
        return START_NOT_STICKY;
    }
}
