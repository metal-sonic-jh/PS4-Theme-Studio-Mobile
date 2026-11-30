package com.ps4theme.studio.audio;

import java.io.File;
import java.io.IOException;

/** Flujo MP3 -> PCM16 Android -> KVAG/IMA SSI, sin pasar por ATRAC9. */
public final class Mp3ToKvagConverter {
    public static final class Result {
        public final String nativeReport;
        public final int inputRate;
        public final int inputChannels;
        public final long pcmBytes;

        Result(String report, Mp3PcmDecoder.Result decoded) {
            nativeReport = report;
            inputRate = decoded.sampleRate;
            inputChannels = decoded.channels;
            pcmBytes = decoded.pcmBytes;
        }

        public boolean isSuccess() {
            return nativeReport != null && nativeReport.startsWith("OK|");
        }
    }

    private Mp3ToKvagConverter() {}

    public static Result convertMusicTheme(File mp3, File outputVag, File cacheDirectory)
            throws IOException {
        if (mp3 == null || !mp3.isFile() || mp3.length() <= 0) {
            throw new IOException("El MP3 de entrada no existe o está vacío.");
        }
        if (outputVag == null || cacheDirectory == null) {
            throw new IOException("Falta la ruta de salida o el directorio temporal.");
        }
        if (!NativeVagEngine.isAvailable()) {
            throw new IOException("El motor libthemevag.so no está disponible: "
                    + NativeVagEngine.availabilityError());
        }
        if (!cacheDirectory.exists() && !cacheDirectory.mkdirs()) {
            throw new IOException("No se pudo crear el directorio temporal de audio.");
        }
        if (!cacheDirectory.isDirectory()) {
            throw new IOException("La ruta temporal no es un directorio.");
        }

        File outputParent = outputVag.getAbsoluteFile().getParentFile();
        if (outputParent == null) {
            throw new IOException("No se pudo determinar el directorio del KVAG de salida.");
        }
        if (!outputParent.exists() && !outputParent.mkdirs()) {
            throw new IOException("No se pudo crear el directorio de salida KVAG.");
        }
        if (!outputParent.isDirectory()) {
            throw new IOException("La ruta de salida KVAG no es un directorio.");
        }

        File pcm = File.createTempFile("theme-vag-", ".pcm", cacheDirectory);
        try {
            Mp3PcmDecoder.Result decoded = Mp3PcmDecoder.decodeToPcm16(mp3, pcm);
            String report = NativeVagEngine.encodePcmToKvag(
                    pcm.getAbsolutePath(), outputVag.getAbsolutePath(),
                    decoded.sampleRate, decoded.channels, 44100, 2);
            if (report == null || report.startsWith("ERROR|")) {
                throw new IOException(report == null
                        ? "El codificador KVAG no devolvió resultado."
                        : report.substring("ERROR|".length()));
            }
            return new Result(report, decoded);
        } finally {
            //noinspection ResultOfMethodCallIgnored
            pcm.delete();
        }
    }
}
