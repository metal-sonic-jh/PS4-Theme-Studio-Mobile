package com.ps4theme.studio.audio;

import android.util.Log;

/** Motor independiente para KVAG musical y VAGp/HEVAG de navegación; no carga ni modifica themeaudio/ATRAC9. */
public final class NativeVagEngine {
    private static final boolean LOADED;
    private static final String LOAD_ERROR;

    static {
        boolean loaded = false;
        String error = null;
        try {
            System.loadLibrary("themevag");
            loaded = true;
        } catch (UnsatisfiedLinkError | SecurityException e) {
            error = e.getMessage() == null ? e.getClass().getSimpleName() : e.getMessage();
            Log.e("NativeVagEngine", "No se pudo cargar libthemevag.so", e);
        }
        LOADED = loaded;
        LOAD_ERROR = error;
    }

    private NativeVagEngine() {}

    public static boolean isAvailable() {
        return LOADED;
    }

    public static String availabilityError() {
        return LOAD_ERROR == null ? "" : LOAD_ERROR;
    }

    /** Codifica PCM16 little-endian ya decodificado desde MP3 al perfil musical KVAG. */
    public static String encodePcmToKvag(String pcmPath, String outputPath,
                                         int inputRate, int inputChannels,
                                         int outputRate, int outputChannels) {
        if (!LOADED) {
            return "ERROR|El motor independiente libthemevag.so no está instalado.";
        }
        if (pcmPath == null || pcmPath.trim().isEmpty()
                || outputPath == null || outputPath.trim().isEmpty()) {
            return "ERROR|La ruta del PCM o del KVAG está vacía.";
        }
        try {
            return nativeEncodeKvag(pcmPath, outputPath, inputRate, inputChannels,
                    outputRate, outputChannels);
        } catch (UnsatisfiedLinkError | SecurityException e) {
            String message = e.getMessage();
            return "ERROR|No se pudo ejecutar el motor KVAG: "
                    + (message == null ? e.getClass().getSimpleName() : message);
        }
    }

    /** Codifica PCM16 a VAGp/HEVAG estéreo de 48 kHz para efectos de navegación. */
    public static String encodePcmToVagp(String pcmPath, String outputPath,
                                         int inputRate, int inputChannels, String soundName) {
        if (!LOADED) return "ERROR|El motor independiente libthemevag.so no está instalado.";
        if (pcmPath == null || pcmPath.trim().isEmpty()
                || outputPath == null || outputPath.trim().isEmpty()) {
            return "ERROR|La ruta del PCM o del VAGp está vacía.";
        }
        try {
            return nativeEncodeVagp(pcmPath, outputPath, inputRate, inputChannels,
                    soundName == null ? "navigation" : soundName);
        } catch (UnsatisfiedLinkError | SecurityException e) {
            String message = e.getMessage();
            return "ERROR|No se pudo ejecutar el motor VAGp: "
                    + (message == null ? e.getClass().getSimpleName() : message);
        }
    }

    private static native String nativeEncodeKvag(String pcmPath, String outputPath,
            int inputRate, int inputChannels, int outputRate, int outputChannels);
    private static native String nativeEncodeVagp(String pcmPath, String outputPath,
            int inputRate, int inputChannels, String soundName);
}
