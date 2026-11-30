package com.ps4theme.studio.audio;

import android.media.MediaCodec;
import android.media.MediaExtractor;
import android.media.MediaFormat;
import android.media.AudioFormat;
import android.os.Build;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;

/** Decodifica MP3 con los códecs del propio Android a PCM16 little-endian temporal. */
public final class Mp3PcmDecoder {
    private static final long NO_PROGRESS_TIMEOUT_NS = 60_000_000_000L;

    public static final class Result {
        public final int sampleRate;
        public final int channels;
        public final long pcmBytes;

        Result(int rate, int channelCount, long bytes) {
            sampleRate = rate;
            channels = channelCount;
            pcmBytes = bytes;
        }
    }

    private Mp3PcmDecoder() {}

    public static Result decodeToPcm16(File mp3, File pcmOutput) throws IOException {
        if (mp3 == null || !mp3.isFile() || mp3.length() <= 0) {
            throw new IOException("El MP3 de entrada no existe o está vacío.");
        }
        if (pcmOutput == null) {
            throw new IOException("No se indicó el PCM temporal.");
        }

        MediaExtractor extractor = new MediaExtractor();
        MediaCodec codec = null;
        FileOutputStream output = null;
        boolean completed = false;

        try {
            extractor.setDataSource(mp3.getAbsolutePath());
            int audioTrack = -1;
            MediaFormat inputFormat = null;

            for (int i = 0; i < extractor.getTrackCount(); i++) {
                MediaFormat candidate = extractor.getTrackFormat(i);
                String mime = candidate.getString(MediaFormat.KEY_MIME);
                if (mime != null && mime.startsWith("audio/")) {
                    audioTrack = i;
                    inputFormat = candidate;
                    break;
                }
            }
            if (audioTrack < 0 || inputFormat == null) {
                throw new IOException("No se encontró una pista de audio en el MP3.");
            }

            extractor.selectTrack(audioTrack);
            String mime = inputFormat.getString(MediaFormat.KEY_MIME);
            codec = MediaCodec.createDecoderByType(mime);
            codec.configure(inputFormat, null, null, 0);
            codec.start();
            output = new FileOutputStream(pcmOutput, false);

            MediaCodec.BufferInfo info = new MediaCodec.BufferInfo();
            boolean inputDone = false;
            boolean outputDone = false;
            int outputRate = inputFormat.containsKey(MediaFormat.KEY_SAMPLE_RATE)
                    ? inputFormat.getInteger(MediaFormat.KEY_SAMPLE_RATE) : 0;
            int outputChannels = inputFormat.containsKey(MediaFormat.KEY_CHANNEL_COUNT)
                    ? inputFormat.getInteger(MediaFormat.KEY_CHANNEL_COUNT) : 0;
            long totalBytes = 0;
            int pcmEncoding = AudioFormat.ENCODING_PCM_16BIT;
            long lastProgressNs = System.nanoTime();

            while (!outputDone) {
                boolean progressed = false;

                if (!inputDone) {
                    int inputIndex = codec.dequeueInputBuffer(10000);
                    if (inputIndex >= 0) {
                        ByteBuffer inputBuffer = codec.getInputBuffer(inputIndex);
                        if (inputBuffer == null) {
                            codec.queueInputBuffer(inputIndex, 0, 0, 0,
                                    MediaCodec.BUFFER_FLAG_END_OF_STREAM);
                            throw new IOException("Buffer MP3 de entrada nulo.");
                        }
                        inputBuffer.clear();
                        int sampleSize = extractor.readSampleData(inputBuffer, 0);
                        if (sampleSize < 0) {
                            codec.queueInputBuffer(inputIndex, 0, 0, 0,
                                    MediaCodec.BUFFER_FLAG_END_OF_STREAM);
                            inputDone = true;
                        } else {
                            long pts = extractor.getSampleTime();
                            codec.queueInputBuffer(inputIndex, 0, sampleSize,
                                    Math.max(0, pts), 0);
                            extractor.advance();
                        }
                        progressed = true;
                    }
                }

                int outputIndex = codec.dequeueOutputBuffer(info, 10000);
                if (outputIndex == MediaCodec.INFO_OUTPUT_FORMAT_CHANGED) {
                    MediaFormat decoded = codec.getOutputFormat();
                    if (decoded.containsKey(MediaFormat.KEY_SAMPLE_RATE)) {
                        outputRate = decoded.getInteger(MediaFormat.KEY_SAMPLE_RATE);
                    }
                    if (decoded.containsKey(MediaFormat.KEY_CHANNEL_COUNT)) {
                        outputChannels = decoded.getInteger(MediaFormat.KEY_CHANNEL_COUNT);
                    }
                    if (Build.VERSION.SDK_INT >= 24
                            && decoded.containsKey(MediaFormat.KEY_PCM_ENCODING)) {
                        pcmEncoding = decoded.getInteger(MediaFormat.KEY_PCM_ENCODING);
                    }
                    progressed = true;
                } else if (outputIndex >= 0) {
                    ByteBuffer buffer = codec.getOutputBuffer(outputIndex);
                    try {
                        if (info.offset < 0 || info.size < 0
                                || (long) info.offset + info.size > (buffer == null
                                ? 0L : (long) buffer.capacity())) {
                            throw new IOException("El códec devolvió límites de buffer PCM inválidos.");
                        }
                        if (buffer != null && info.size > 0) {
                            buffer.position(info.offset);
                            buffer.limit(info.offset + info.size);

                            if (pcmEncoding == AudioFormat.ENCODING_PCM_16BIT) {
                                if ((buffer.remaining() & 1) != 0) {
                                    throw new IOException("El códec devolvió PCM16 con un byte incompleto.");
                                }
                                byte[] chunk = new byte[buffer.remaining()];
                                buffer.get(chunk);
                                output.write(chunk);
                                totalBytes += chunk.length;
                            } else if (pcmEncoding == AudioFormat.ENCODING_PCM_FLOAT) {
                                ByteBuffer floats = buffer.slice().order(ByteOrder.nativeOrder());
                                if ((floats.remaining() & 3) != 0) {
                                    throw new IOException("El códec devolvió PCM_FLOAT incompleto.");
                                }
                                int count = floats.remaining() / 4;
                                byte[] chunk = new byte[count * 2];
                                for (int i = 0; i < count; i++) {
                                    float value = floats.getFloat();
                                    if (Float.isNaN(value)) {
                                        value = 0f;
                                    }
                                    value = Math.max(-1f, Math.min(1f, value));
                                    int sample = Math.round(value
                                            * (value < 0f ? 32768f : 32767f));
                                    chunk[i * 2] = (byte) (sample & 0xff);
                                    chunk[i * 2 + 1] = (byte) ((sample >>> 8) & 0xff);
                                }
                                output.write(chunk);
                                totalBytes += chunk.length;
                            } else {
                                throw new IOException("Android entregó un formato PCM no admitido: "
                                        + pcmEncoding);
                            }
                        }
                        outputDone = (info.flags
                                & MediaCodec.BUFFER_FLAG_END_OF_STREAM) != 0;
                        progressed = true;
                    } finally {
                        codec.releaseOutputBuffer(outputIndex, false);
                    }
                }

                if (progressed) {
                    lastProgressNs = System.nanoTime();
                } else if (System.nanoTime() - lastProgressNs > NO_PROGRESS_TIMEOUT_NS) {
                    throw new IOException("El decodificador MP3 dejó de avanzar durante 60 segundos.");
                }
            }

            output.flush();
            output.close();
            output = null;

            if (outputRate < 8000 || outputRate > 192000
                    || outputChannels < 1 || outputChannels > 2 || totalBytes == 0) {
                throw new IOException("El decodificador MP3 devolvió PCM vacío o con formato no compatible.");
            }
            if ((totalBytes % (outputChannels * 2L)) != 0) {
                throw new IOException("El PCM decodificado terminó con un frame incompleto.");
            }

            completed = true;
            return new Result(outputRate, outputChannels, totalBytes);
        } catch (IOException e) {
            throw e;
        } catch (Exception e) {
            throw new IOException("No se pudo decodificar el MP3: " + e.getMessage(), e);
        } finally {
            if (output != null) {
                try {
                    output.close();
                } catch (IOException ignored) {
                }
            }
            if (codec != null) {
                try {
                    codec.stop();
                } catch (Exception ignored) {
                }
                try {
                    codec.release();
                } catch (Exception ignored) {
                }
            }
            try {
                extractor.release();
            } catch (Exception ignored) {
            }
            if (!completed && pcmOutput.exists()) {
                //noinspection ResultOfMethodCallIgnored
                pcmOutput.delete();
            }
        }
    }
}
