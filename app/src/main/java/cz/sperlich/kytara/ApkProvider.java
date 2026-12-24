package cz.sperlich.kytara;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;

import java.io.File;
import java.io.FileNotFoundException;

/** Půjčí instalátoru stažený soubor s novou verzí. Nic jiného nevydá. Otevřený je schválně: soubor je veřejný a instalátory výrobců ho předávají dalším procesům, které dočasné povolení nemají. */
public class ApkProvider extends ContentProvider {
    @Override public boolean onCreate() { return true; }
    private static boolean ok(Uri u) { return ("/" + Updater.SOUBOR).equals(u.getPath()); }
    @Override public String getType(Uri u) { return "application/vnd.android.package-archive"; }
    @Override public ParcelFileDescriptor openFile(Uri u, String mode) throws FileNotFoundException { if (!ok(u) || !"r".equals(mode)) throw new FileNotFoundException(); return ParcelFileDescriptor.open(Updater.file(getContext()), ParcelFileDescriptor.MODE_READ_ONLY); }
    @Override public Cursor query(Uri u, String[] p, String s, String[] a, String o) { MatrixCursor c = new MatrixCursor(new String[]{OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE}); File f = Updater.file(getContext()); if (ok(u) && f.exists()) c.addRow(new Object[]{Updater.SOUBOR, f.length()}); return c; }
    @Override public Uri insert(Uri u, ContentValues v) { return null; }
    @Override public int delete(Uri u, String s, String[] a) { return 0; }
    @Override public int update(Uri u, ContentValues v, String s, String[] a) { return 0; }
}
