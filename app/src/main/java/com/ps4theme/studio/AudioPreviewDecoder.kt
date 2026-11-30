package com.ps4theme.studio

import java.io.File
import java.io.FileOutputStream
import java.io.RandomAccessFile

/** Decoders used only to create short local preview WAVs; they do not alter source assets. */
internal object AudioPreviewDecoder {
    private const val KVAG_HEADER = 14L
    private const val VAGP_HEADER = 48L
    private const val PREVIEW_SECONDS = 12
    private val imaStep = intArrayOf(
        7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,
        50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,
        230,253,279,307,337,371,408,449,494,544,598,658,724,796,
        876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,
        2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,
        8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,
        22385,24623,27086,29794,32767
    )
    private val imaIndex = intArrayOf(-1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8)

    private val hevagCoefficients = arrayOf(
        intArrayOf(0, 0, 0, 0),
        intArrayOf(7680, 0, 0, 0),
        intArrayOf(14720, -6656, 0, 0),
        intArrayOf(12544, -7040, 0, 0),

        intArrayOf(15616, -7680, 0, 0),
        intArrayOf(14731, -7059, 0, 0),
        intArrayOf(14507, -7366, 0, 0),
        intArrayOf(13920, -7522, 0, 0),

        intArrayOf(13133, -7680, 0, 0),
        intArrayOf(12028, -7680, 0, 0),
        intArrayOf(10764, -7680, 0, 0),
        intArrayOf(9359, -7680, 0, 0),

        intArrayOf(7832, -7680, 0, 0),
        intArrayOf(6201, -7680, 0, 0),
        intArrayOf(4488, -7680, 0, 0),
        intArrayOf(2717, -7680, 0, 0),

        intArrayOf(910, -7680, 0, 0),
        intArrayOf(-910, -7680, 0, 0),
        intArrayOf(-2717, -7680, 0, 0),
        intArrayOf(-4488, -7680, 0, 0),

        intArrayOf(-6201, -7680, 0, 0),
        intArrayOf(-7832, -7680, 0, 0),
        intArrayOf(-9359, -7680, 0, 0),
        intArrayOf(-10764, -7680, 0, 0),

        intArrayOf(-12028, -7680, 0, 0),
        intArrayOf(-13133, -7680, 0, 0),
        intArrayOf(-13920, -7522, 0, 0),
        intArrayOf(-14507, -7366, 0, 0),

        intArrayOf(-14731, -7059, 0, 0),
        intArrayOf(5376, -9216, 3328, -3072),
        intArrayOf(-6400, -7168, -3328, -2304),
        intArrayOf(-10496, -7424, -3584, -1024),

        intArrayOf(-167, -2722, -494, -541),
        intArrayOf(-7430, -2221, -2298, 424),
        intArrayOf(-8001, -3166, -2814, 289),
        intArrayOf(6018, -4750, 2649, -1298),

        intArrayOf(3798, -6946, 3875, -1216),
        intArrayOf(-8237, -2596, -2071, 227),
        intArrayOf(9199, 1982, -1382, -2316),
        intArrayOf(13021, -3044, -3792, 1267),

        intArrayOf(13112, -4487, -2250, 1665),
        intArrayOf(-1668, -3744, -6456, 840),
        intArrayOf(7819, -4328, 2111, -506),
        intArrayOf(9571, -1336, -757, 487),

        intArrayOf(10032, -2562, 300, 199),
        intArrayOf(-4745, -4122, -5486, -1493),
        intArrayOf(-5896, 2378, -4787, -6947),
        intArrayOf(-1193, -9117, -1237, -3114),

        intArrayOf(2783, -7108, -1575, -1447),
        intArrayOf(-7334, -2062, -2212, 446),
        intArrayOf(6127, -2577, -315, -18),
        intArrayOf(9457, -1858, 102, 258),

        intArrayOf(7876, -4483, 2126, -538),
        intArrayOf(-7172, -1795, -2069, 482),
        intArrayOf(-7358, -2102, -2233, 440),
        intArrayOf(-9170, -3509, -2674, -391),

        intArrayOf(-2638, -2647, -1929, -1637),
        intArrayOf(1873, 9183, 1860, -5746),
        intArrayOf(9214, 1859, -1124, -2427),
        intArrayOf(13204, -3012, -4139, 1370),

        intArrayOf(12437, -4792, -256, 622),
        intArrayOf(-2653, -1144, -3182, -6878),
        intArrayOf(9331, -1048, -828, 507),
        intArrayOf(1642, -620, -946, -4229),

        intArrayOf(4246, -7585, -533, -2259),
        intArrayOf(-8988, -3891, -2807, 44),
        intArrayOf(-2562, -2735, -1730, -1899),
        intArrayOf(3182, -483, -714, -1421),

        intArrayOf(7937, -3844, 2821, -1019),
        intArrayOf(10069, -2609, 314, 195),
        intArrayOf(8400, -3297, 1551, -155),
        intArrayOf(-8529, -2775, -2432, -336),

        intArrayOf(9477, -1882, 108, 256),
        intArrayOf(75, -2241, -298, -6937),
        intArrayOf(-9143, -4160, -2963, 5),
        intArrayOf(-7270, -1958, -2156, 460),

        intArrayOf(-2740, 3745, 5936, -1089),
        intArrayOf(8993, 1948, -683, -2704),
        intArrayOf(13101, -2835, -3854, 1055),
        intArrayOf(9543, -1961, 130, 250),

        intArrayOf(5272, -4270, 3124, -3157),
        intArrayOf(-7696, -3383, -2907, -456),
        intArrayOf(7309, 2523, 434, -2461),
        intArrayOf(10275, -2867, 391, 172),

        intArrayOf(10940, -3721, 665, 97),
        intArrayOf(24, -310, -1262, 320),
        intArrayOf(-8122, -2411, -2311, -271),
        intArrayOf(-8511, -3067, -2337, 163),

        intArrayOf(326, -3846, 419, -933),
        intArrayOf(8895, 2194, -541, -2880),
        intArrayOf(12073, -1876, -2017, -601),
        intArrayOf(8729, -3423, 1674, -169),

        intArrayOf(12950, -3847, -3007, 1946),
        intArrayOf(10038, -2570, 302, 198),
        intArrayOf(9385, -2757, 1008, 41),
        intArrayOf(-4720, -5006, -2852, -1161),

        intArrayOf(7869, -4326, 2135, -501),
        intArrayOf(2450, -8597, 1299, -2780),
        intArrayOf(10192, -2763, 360, 181),
        intArrayOf(11313, -4213, 833, 53),

        intArrayOf(10154, -2716, 345, 185),
        intArrayOf(9638, -1417, -737, 482),
        intArrayOf(3854, -4554, 2843, -3397),
        intArrayOf(6699, -5659, 2249, -1074),

        intArrayOf(11082, -3908, 728, 80),
        intArrayOf(-1026, -9810, -805, -3462),
        intArrayOf(10396, -3746, 1367, -96),
        intArrayOf(10287, 988, -1915, -1437),

        intArrayOf(7953, 3878, -764, -3263),
        intArrayOf(12689, -3375, -3354, 2079),
        intArrayOf(6641, 3166, 231, -2089),
        intArrayOf(-2348, -7354, -1944, -4122),

        intArrayOf(9290, -4039, 1885, -246),
        intArrayOf(4633, -6403, 1748, -1619),
        intArrayOf(11247, -4125, 802, 61),
        intArrayOf(9807, -2284, 219, 222),

        intArrayOf(9736, -1536, -706, 473),
        intArrayOf(8440, -3436, 1562, -176),
        intArrayOf(9307, -1021, -835, 509),
        intArrayOf(1698, -9025, 688, -3037),

        intArrayOf(10214, -2791, 368, 179),
        intArrayOf(8390, 3248, -758, -2989),
        intArrayOf(7201, 3316, 46, -2614),
        intArrayOf(-88, -7809, -538, -4571),

        intArrayOf(6193, -5189, 2760, -1245),
        intArrayOf(12325, -1290, -3284, 253),
        intArrayOf(13064, -4075, -2824, 1877),
        intArrayOf(5333, 2999, 775, -1132),

    )

    /** Decode at most 12 seconds from the exact KVAG/IMA-SSI structure used by the app. */
    fun kvagToWave(source: File, destination: File) {
        RandomAccessFile(source, "r").use { input ->
            require(input.length() >= KVAG_HEADER) { "KVAG incompleto" }
            val signature = ByteArray(4).also(input::readFully)
            require(String(signature, Charsets.US_ASCII) == "KVAG") { "No es KVAG/IMA SSI" }
            val payloadSize = readLe32(input).toLong() and 0xffffffffL
            val sampleRate = readLe32(input).toInt()
            val channels = readLe16(input) + 1
            require(channels == 1 || channels == 2) { "Canales KVAG no compatibles" }
            require(sampleRate in 8000..192000) { "Frecuencia KVAG no compatible" }
            require(payloadSize > 0 && payloadSize <= input.length() - KVAG_HEADER) { "Datos KVAG incompletos" }
            val totalFrames = if (channels == 2) payloadSize else payloadSize * 2L
            val frames = minOf(totalFrames, sampleRate.toLong() * PREVIEW_SECONDS)
            val dataBytes = frames * channels * 2L
            require(dataBytes <= Int.MAX_VALUE) { "Muestra demasiado grande" }
            input.seek(KVAG_HEADER)
            val states = Array(channels) { ImaState() }
            writeWave(destination, sampleRate, channels, dataBytes) { output ->
                var produced = 0L
                val byte = ByteArray(1)
                while (produced < frames && produced < totalFrames) {
                    input.readFully(byte)
                    val value = byte[0].toInt() and 0xff
                    if (channels == 2) {
                        writePcm16(output, decodeIma(states[0], value ushr 4))
                        writePcm16(output, decodeIma(states[1], value and 0x0f))
                        produced++
                    } else {
                        writePcm16(output, decodeIma(states[0], value ushr 4))
                        if (produced + 1 < frames) writePcm16(output, decodeIma(states[0], value and 0x0f))
                        else decodeIma(states[0], value and 0x0f)
                        produced = minOf(frames, produced + 2)
                    }
                }
            }
        }
    }

    /** Decode the app's validated VAGp v2.1 stereo/HEVAG profile to a short PCM preview. */
    fun vagpToWave(source: File, destination: File) {
        RandomAccessFile(source, "r").use { input ->
            require(input.length() >= VAGP_HEADER + 96L) { "VAGp incompleto" }
            val header = ByteArray(48).also(input::readFully)
            require(String(header, 0, 4, Charsets.US_ASCII) == "VAGp") { "No es VAGp" }
            require(readBe32(header, 4) == 0x00020001L) { "Versión VAGp no compatible" }
            val dataBytes = readBe32(header, 12)
            val rate = readBe32(header, 16).toInt()
            require(rate == 48000 && readBe32(header, 28) == 0x00000200L) { "Perfil VAGp no compatible" }
            require(dataBytes % 32L == 0L && input.length() == VAGP_HEADER + dataBytes) { "Tamaño VAGp incorrecto" }
            val framesPerChannel = dataBytes / 32L
            require(framesPerChannel >= 3L) { "VAGp sin bloques de audio" }
            val codedBlocks = framesPerChannel - 2L
            val maxSamples = minOf(codedBlocks * 28L, rate.toLong() * PREVIEW_SECONDS)
            val dataSize = maxSamples * 4L
            require(dataSize <= Int.MAX_VALUE) { "Muestra demasiado grande" }
            val histories = arrayOf(FloatArray(4), FloatArray(4))
            writeWave(destination, rate, 2, dataSize) { output ->
                val blockBytes = ByteArray(16)
                var writtenSamples = 0L
                for (blockIndex in 1L until framesPerChannel - 1L) {
                    val decoded = arrayOf(IntArray(28), IntArray(28))
                    for (channel in 0..1) {
                        input.seek(VAGP_HEADER + blockIndex * 32L + channel * 16L)
                        input.readFully(blockBytes)
                        val predictor = ((blockBytes[0].toInt() ushr 4) and 0x0f) or (blockBytes[1].toInt() and 0xf0)
                        val shift = blockBytes[0].toInt() and 0x0f
                        require(predictor in 0..127 && shift in 0..12) { "Bloque HEVAG inválido" }
                        val history = histories[channel]
                        val step = (1 shl (12 - shift)).toFloat()
                        for (sampleIndex in 0 until 28) {
                            val packed = blockBytes[2 + sampleIndex / 2].toInt() and 0xff
                            val nibble = if ((sampleIndex and 1) == 0) packed and 0x0f else packed ushr 4
                            val signed = if (nibble >= 8) nibble - 16 else nibble
                            val coefficients = hevagCoefficients[predictor]
                            val predicted = history[0] * coefficients[0] / 8192f +
                                history[1] * coefficients[1] / 8192f +
                                history[2] * coefficients[2] / 8192f +
                                history[3] * coefficients[3] / 8192f
                            val reconstructed = predicted + signed * step
                            history[3] = history[2]
                            history[2] = history[1]
                            history[1] = history[0]
                            history[0] = reconstructed
                            decoded[channel][sampleIndex] = reconstructed.toInt().coerceIn(-32768, 32767)
                        }
                    }
                    for (i in 0 until 28) {
                        if (writtenSamples >= maxSamples) break
                        writePcm16(output, decoded[0][i])
                        writePcm16(output, decoded[1][i])
                        writtenSamples++
                    }
                    if (writtenSamples >= maxSamples) break
                }
            }
        }
    }

    private data class ImaState(var predictor: Int = 0, var index: Int = 0)

    private fun decodeIma(state: ImaState, nibble: Int): Int {
        val step = imaStep[state.index]
        var diff = step shr 3
        if (nibble and 4 != 0) diff += step
        if (nibble and 2 != 0) diff += step shr 1
        if (nibble and 1 != 0) diff += step shr 2
        state.predictor = (state.predictor + if (nibble and 8 != 0) -diff else diff).coerceIn(-32768, 32767)
        state.index = (state.index + imaIndex[nibble and 0x0f]).coerceIn(0, 88)
        return state.predictor
    }

    private fun writeWave(file: File, rate: Int, channels: Int, dataBytes: Long, writeData: (FileOutputStream) -> Unit) {
        require(dataBytes in 1..0xffffffffL - 36L)
        FileOutputStream(file).use { out ->
            out.write("RIFF".toByteArray(Charsets.US_ASCII)); writeLe32(out, 36L + dataBytes)
            out.write("WAVEfmt ".toByteArray(Charsets.US_ASCII)); writeLe32(out, 16)
            writeLe16(out, 1); writeLe16(out, channels)
            writeLe32(out, rate.toLong()); writeLe32(out, rate.toLong() * channels * 2L)
            writeLe16(out, channels * 2); writeLe16(out, 16)
            out.write("data".toByteArray(Charsets.US_ASCII)); writeLe32(out, dataBytes)
            writeData(out)
        }
    }

    private fun writePcm16(out: FileOutputStream, value: Int) {
        val sample = value.toShort().toInt()
        out.write(sample and 0xff); out.write((sample ushr 8) and 0xff)
    }
    private fun readLe16(input: RandomAccessFile): Int = input.readUnsignedByte() or (input.readUnsignedByte() shl 8)
    private fun readLe32(input: RandomAccessFile): Int = input.readUnsignedByte() or (input.readUnsignedByte() shl 8) or
        (input.readUnsignedByte() shl 16) or (input.readUnsignedByte() shl 24)
    private fun readBe32(bytes: ByteArray, offset: Int): Long =
        ((bytes[offset].toLong() and 0xffL) shl 24) or ((bytes[offset + 1].toLong() and 0xffL) shl 16) or
        ((bytes[offset + 2].toLong() and 0xffL) shl 8) or (bytes[offset + 3].toLong() and 0xffL)
    private fun writeLe16(out: FileOutputStream, value: Int) { out.write(value and 0xff); out.write((value ushr 8) and 0xff) }
    private fun writeLe32(out: FileOutputStream, value: Long) { repeat(4) { out.write(((value ushr (8 * it)) and 0xff).toInt()) } }
}
