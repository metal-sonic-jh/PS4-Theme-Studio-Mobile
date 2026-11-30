package com.ps4theme.studio.audio;

import java.io.File;
import java.io.IOException;

/** MP3 -> Android MediaCodec PCM16 -> Sony VAGp v2.1/HEVAG navigation effect. */
public final class Mp3ToVagpConverter {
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

    private Mp3ToVagpConverter() {}

    public static Result convertNavigationSound(File mp3, File outputVagp,
                                                File cacheDirectory, String soundName)
            throws IOException {
        if (mp3 == null || !mp3.isFile() || mp3.length() <= 0) {
            throw new IOException("El MP3 de entrada no existe o está vacío.");
        }
        if (outputVagp == null || cacheDirectory == null) {
            throw new IOException("Falta la ruta de salida o el directorio temporal.");
        }
        if (!NativeVagEngine.isAvailable()) {
            throw new IOException("El motor libthemevag.so no está disponible: "
                    + NativeVagEngine.availabilityError());
        }
        if (!cacheDirectory.exists() && !cacheDirectory.mkdirs()) {
            throw new IOException("No se pudo crear el directorio temporal de audio.");
        }
        File parent = outputVagp.getAbsoluteFile().getParentFile();
        if (parent == null || (!parent.exists() && !parent.mkdirs()) || !parent.isDirectory()) {
            throw new IOException("No se pudo preparar el directorio VAG Navigation.");
        }
        File pcm = File.createTempFile("theme-vagp-", ".pcm", cacheDirectory);
        try {
            Mp3PcmDecoder.Result decoded = Mp3PcmDecoder.decodeToPcm16(mp3, pcm);
            String report = NativeVagEngine.encodePcmToVagp(
                    pcm.getAbsolutePath(), outputVagp.getAbsolutePath(),
                    decoded.sampleRate, decoded.channels, soundName);
            if (report == null || report.startsWith("ERROR|")) {
                throw new IOException(report == null
                        ? "El codificador VAGp no devolvió resultado."
                        : report.substring("ERROR|".length()));
            }
            return new Result(report, decoded);
        } finally {
            //noinspection ResultOfMethodCallIgnored
            pcm.delete();
        }
    }
}
