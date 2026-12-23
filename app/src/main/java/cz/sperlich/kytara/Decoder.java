package cz.sperlich.kytara;

import android.content.Context;
import android.media.AudioFormat;
import android.media.MediaCodec;
import android.media.MediaExtractor;
import android.media.MediaFormat;
import android.net.Uri;

import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.ShortBuffer;
import java.util.Arrays;

/** Rozbalí skladbu (MP3, M4A, FLAC, WAV, OGG…) na stereo 48 kHz. */
final class Decoder {
    short[] pcm = new short[1 << 20];
    int n;
    private static final int MAX = 48000 * 2 * 60 * 12;

    static Decoder open(Context c, Uri u) throws IOException {
        Decoder d = new Decoder();
        MediaExtractor x = new MediaExtractor();
        MediaCodec k = null;
        try {
            x.setDataSource(c, u, null);
            MediaFormat f = null;
            for (int i = 0; i < x.getTrackCount(); i++) { MediaFormat g = x.getTrackFormat(i); String m = g.getString(MediaFormat.KEY_MIME); if (m != null && m.startsWith("audio/")) { f = g; x.selectTrack(i); break; } }
            if (f == null) throw new IOException("bez zvuku");
            k = MediaCodec.createDecoderByType(f.getString(MediaFormat.KEY_MIME));
            k.configure(f, null, null, 0);
            k.start();
            int sr = f.getInteger(MediaFormat.KEY_SAMPLE_RATE), ch = f.getInteger(MediaFormat.KEY_CHANNEL_COUNT);
            boolean fl = false, in = false, out = false;
            MediaCodec.BufferInfo bi = new MediaCodec.BufferInfo();
            double pos = 0; short pl = 0, pr = 0; long idx = 0;
            while (!out && d.n < MAX) {
                if (!in) {
                    int i = k.dequeueInputBuffer(5000);
                    if (i >= 0) { int s = x.readSampleData(k.getInputBuffer(i), 0); if (s < 0) { k.queueInputBuffer(i, 0, 0, 0, MediaCodec.BUFFER_FLAG_END_OF_STREAM); in = true; } else { k.queueInputBuffer(i, 0, s, x.getSampleTime(), 0); x.advance(); } }
                }
                int o = k.dequeueOutputBuffer(bi, 5000);
                if (o == MediaCodec.INFO_OUTPUT_FORMAT_CHANGED) { MediaFormat g = k.getOutputFormat(); sr = g.getInteger(MediaFormat.KEY_SAMPLE_RATE); ch = g.getInteger(MediaFormat.KEY_CHANNEL_COUNT); fl = g.containsKey(MediaFormat.KEY_PCM_ENCODING) && g.getInteger(MediaFormat.KEY_PCM_ENCODING) == AudioFormat.ENCODING_PCM_FLOAT; }
                else if (o >= 0) {
                    ByteBuffer b = k.getOutputBuffer(o); b.position(bi.offset); b.limit(bi.offset + bi.size); b.order(ByteOrder.nativeOrder());
                    ShortBuffer sb = fl ? null : b.asShortBuffer(); java.nio.FloatBuffer fb = fl ? b.asFloatBuffer() : null;
                    int fr = (fl ? fb.remaining() : sb.remaining()) / ch; double step = sr / 48000.0;
                    for (int i = 0; i < fr; i++, idx++) {
                        short l = fl ? s16(fb.get(i * ch)) : sb.get(i * ch), r = ch > 1 ? (fl ? s16(fb.get(i * ch + 1)) : sb.get(i * ch + 1)) : l;
                        while (pos <= idx) { double t = 1 - (idx - pos); d.put((short) (pl + (l - pl) * t), (short) (pr + (r - pr) * t)); pos += step; }
                        pl = l; pr = r;
                    }
                    k.releaseOutputBuffer(o, false);
                    if ((bi.flags & MediaCodec.BUFFER_FLAG_END_OF_STREAM) != 0) out = true;
                }
            }
        } catch (RuntimeException e) { throw new IOException(e); }
        finally { if (k != null) { try { k.stop(); } catch (RuntimeException ignored) { } k.release(); } x.release(); }
        return d;
    }
    private static short s16(float f) { return (short) Math.max(-32768, Math.min(32767, Math.round(f * 32767))); }
    private void put(short l, short r) { if (n + 2 > pcm.length) pcm = Arrays.copyOf(pcm, Math.min(MAX + 2, pcm.length * 2)); pcm[n++] = l; pcm[n++] = r; }
}
