package de.zettelmuseum.mybasic;

public final class NativeBridge {
    static {
        System.loadLibrary("mybasic");
    }

    private NativeBridge() {}

    public static native void run(String source, String storageDirectory);
    public static native void stop();
    public static native String getOutput();
    public static native String getFrame();
    public static native void sendKey(int key);
    public static native void sendTouch(float x, float y, int action);
    public static native void setScreen(int width, int height, float density);
    public static native void submitInput(String text);
    public static native void clearOutput();

    public static void onNativeVibrate(int milliseconds) {
        MainActivity.nativeVibrate(milliseconds);
    }

    public static void onNativeBeep() {
        MainActivity.nativeBeep();
    }

    public static void onNativeToast(String message) {
        MainActivity.nativeToast(message);
    }
}
