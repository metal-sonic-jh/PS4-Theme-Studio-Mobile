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
            return "ERROR|El motor nativo themeaudio no está instalado. Vuelve a compilar el proyecto desde su raíz con Gradle; la tarea buildThemeAudioNative genera libthemeaudio.so para arm64-v8a.";
        }
        return nativeConvertKvagFile(inputPath, outputPath, bitrateKbps, loop);
    }

    public static String decodeAt9File(String inputPath, String outputPath, int previewSeconds) {
        if (!LOADED) return "ERROR|El motor nativo ATRAC9 no está disponible.";
        return nativeDecodeAt9File(inputPath, outputPath, previewSeconds);
    }

    private static native String nativeDecodeAt9File(String inputPath, String outputPath, int previewSeconds);

    private static native String nativeConvertKvagFile(String inputPath, String outputPath,
                                                        int bitrateKbps, boolean loop);
}
