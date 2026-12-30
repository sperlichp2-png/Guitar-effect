package cz.sperlich.kytara;

final class Native {
    static { System.loadLibrary("kytara"); }
    static native void mode(int m);
    static native void beep(int on);
    static native String start(int inId, int outId, boolean wantInput, boolean stereoInput, int bursts);
    static native void stop();
    static native String status();
    static native void global(int i, float v);
    static native void rig(String text);
    static native void param(int uid, int i, float v);
    static native void on(int uid, boolean v);
    static native boolean asset(String name, byte[] data, float trim);
    static native boolean hasAsset(String name);
    static native void forget(String name);
    static native float trim(String name);
    static native void testDi(byte[] wav);
    static native void demo(byte[] wav);
    static native void source(int s);
    static native void channel(int c);
    static native float pitch();
    static native void latencyTest();
    static native void loop(int cmd);
    static native void loopVol(float v);
    static native void drums(int pattern, float bpm, float vol);
    static native void trackData(short[] stereo, int n);
    static native void track(int play, int seek, float speed, float vol, int a, int b);
    static native boolean recStart(String wet, String dry, boolean withTools);
    static native double recStop();
    static native String measure(int go);
    static native String trackBands(int a, int b);
    static native boolean schoolBank(byte[] data);
    static native boolean kitBank(byte[] data);
    static native boolean band(String text);
    static native void transpose(float semitones);
    static native boolean lesson(String text);
    static native void lessonGo(int mode, int countIn, int pattern, float vol);
    static native String lessonHits();
}
