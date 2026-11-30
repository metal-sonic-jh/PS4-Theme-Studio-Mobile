package com.ps4theme.studio;

import android.util.Log;

/** JNI bridge for the offline KVAG (IMA SSI) -> ATRAC9 converter. */
public final class NativeAudioEngine {
    private static final boolean LOADED;
    private static final String LOAD_ERROR;

    static {
        boolean loaded = false;
        String error = null;
        try {
            System.loadLibrary("themeaudio");
            loaded = true;
        } catch (UnsatisfiedLinkError | SecurityException e) {
            error = e.getMessage() == null ? e.getClass().getSimpleName() : e.getMessage();
            Log.e("NativeAudioEngine", "Error cargando libthemeaudio.so", e);
        }
        LOADED = loaded;
        LOAD_ERROR = error;
    }

    private NativeAudioEngine() {}

    public static boolean isAvailable() {
        return LOADED;
    }

    public static String availabilityError() {
        return LOAD_ERROR == null ? "" : LOAD_ERROR;
    }

    public static String convertKvagFile(String inputPath, String outputPath,
                                         int bitrateKbps, boolean loop) {
        if (!LOADED) {
            return "ERROR|El motor nativo themeaudio no está instalado. Compila audio-engine con el complemento NDK de Code on the Go e instala libthemeaudio.so en jniLibs/arm64-v8a/.";
        }
        return nativeConvertKvagFile(inputPath, outputPath, bitrateKbps, loop);
    }

    private static native String nativeConvertKvagFile(String inputPath, String outputPath,
                                                        int bitrateKbps, boolean loop);
}
