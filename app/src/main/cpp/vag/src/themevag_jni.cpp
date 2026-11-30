#include <jni.h>

#include "kvag_encoder.h"
#include "vagp_encoder.h"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <unistd.h>

namespace {

constexpr uint64_t kMaxPcmBytes = 256ull * 1024ull * 1024ull;
constexpr size_t kMaxPcmSamples = 32u * 1024u * 1024u;

std::string jstr(JNIEnv* env, jstring value) {
    if (!value) {
        throw std::runtime_error("Ruta vacía.");
    }
    const char* p = env->GetStringUTFChars(value, nullptr);
    if (!p) {
        throw std::runtime_error("No se pudo leer una ruta.");
    }
    std::string result(p);
    env->ReleaseStringUTFChars(value, p);
    if (result.empty()) {
        throw std::runtime_error("Ruta vacía.");
    }
    return result;
}

jstring make_result(JNIEnv* env, const std::string& value) {
    return env->NewStringUTF(value.c_str());
}

std::vector<uint8_t> read_all(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error("No se pudo abrir el PCM temporal.");
    }

    const std::streamoff length = file.tellg();
    if (length <= 0
            || static_cast<uint64_t>(length) > kMaxPcmBytes
            || (length & 1) != 0) {
        throw std::runtime_error(
                "El PCM temporal está vacío, truncado o supera 256 MiB.");
    }

    std::vector<uint8_t> bytes(static_cast<size_t>(length));
    file.seekg(0, std::ios::beg);
    file.read(reinterpret_cast<char*>(bytes.data()),
              static_cast<std::streamsize>(length));
    if (!file) {
        throw std::runtime_error("No se pudo leer el PCM completo.");
    }
    return bytes;
}

void write_atomic(const std::string& path, const std::vector<uint8_t>& bytes) {
    if (bytes.empty()) {
        throw std::runtime_error("El encoder produjo un archivo de audio vacío.");
    }

    std::string temporary = path + ".partial.XXXXXX";
    std::vector<char> templateBuffer(temporary.begin(), temporary.end());
    templateBuffer.push_back('\0');

    const int fd = ::mkstemp(templateBuffer.data());
    if (fd < 0) {
        throw std::runtime_error("No se pudo crear el archivo de audio temporal.");
    }

    const std::string temporaryPath(templateBuffer.data());
    size_t written = 0;

    while (written < bytes.size()) {
        const size_t remaining = bytes.size() - written;
        const size_t chunk = remaining > static_cast<size_t>(0x7ffff000)
                ? static_cast<size_t>(0x7ffff000) : remaining;
        const ssize_t count = ::write(fd, bytes.data() + written, chunk);
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count <= 0) {
            const int savedError = errno;
            ::close(fd);
            ::unlink(temporaryPath.c_str());
            throw std::runtime_error("Falló la escritura del audio temporal: "
                    + std::string(std::strerror(savedError)));
        }
        written += static_cast<size_t>(count);
    }

    if (::fsync(fd) != 0) {
        const int savedError = errno;
        ::close(fd);
        ::unlink(temporaryPath.c_str());
        throw std::runtime_error("No se pudo sincronizar el audio temporal: "
                + std::string(std::strerror(savedError)));
    }
    if (::close(fd) != 0) {
        const int savedError = errno;
        ::unlink(temporaryPath.c_str());
        throw std::runtime_error("No se pudo cerrar el KVAG temporal: "
                + std::string(std::strerror(savedError)));
    }

    if (::rename(temporaryPath.c_str(), path.c_str()) != 0) {
        const int savedError = errno;
        ::unlink(temporaryPath.c_str());
        throw std::runtime_error("No se pudo publicar el archivo de audio final: "
                + std::string(std::strerror(savedError)));
    }
}

} // namespace

extern "C" JNIEXPORT jstring JNICALL
Java_com_ps4theme_studio_audio_NativeVagEngine_nativeEncodeKvag(
        JNIEnv* env, jclass, jstring pcm_path, jstring output_path,
        jint input_rate, jint input_channels, jint output_rate, jint output_channels) {
    try {
        const std::string inputPath = jstr(env, pcm_path);
        const std::string outputPath = jstr(env, output_path);

        if (input_channels != 1 && input_channels != 2) {
            throw std::runtime_error(
                    "El decodificador debe entregar PCM mono o estéreo.");
        }

        const std::vector<uint8_t> raw = read_all(inputPath);
        if (raw.size() % (static_cast<size_t>(input_channels) * 2u) != 0) {
            throw std::runtime_error("El PCM no contiene frames completos.");
        }
        if (raw.size() / 2u > kMaxPcmSamples) {
            throw std::runtime_error(
                    "El PCM supera el límite de muestras admitido por el encoder móvil.");
        }

        themevag::Pcm16 pcm;
        pcm.sample_rate = input_rate;
        pcm.channels = input_channels;
        pcm.samples.resize(raw.size() / 2u);

        for (size_t i = 0; i < pcm.samples.size(); ++i) {
            const uint16_t value = static_cast<uint16_t>(raw[i * 2u])
                    | (static_cast<uint16_t>(raw[i * 2u + 1u]) << 8);
            pcm.samples[i] = static_cast<int16_t>(value);
        }

        std::vector<uint8_t> encoded;
        std::string error;
        if (!themevag::encode_kvag_ima_ssi(
                pcm, output_rate, output_channels, encoded, error)) {
            throw std::runtime_error(error);
        }

        const size_t inputFrames = pcm.samples.size()
                / static_cast<size_t>(pcm.channels);
        const long double exactFrames = static_cast<long double>(inputFrames)
                * static_cast<long double>(output_rate)
                / static_cast<long double>(input_rate);
        const size_t outputFrames = static_cast<size_t>(std::llround(exactFrames));

        write_atomic(outputPath, encoded);

        char info[192];
        std::snprintf(info, sizeof(info),
                "OK|KVAG/IMA SSI|%d Hz|%d canal(es)|%zu frames|%zu bytes",
                output_rate, output_channels, outputFrames, encoded.size());
        return make_result(env, info);
    } catch (const std::exception& e) {
        return make_result(env, std::string("ERROR|") + e.what());
    } catch (...) {
        return make_result(env,
                "ERROR|Error nativo desconocido en el codificador KVAG.");
    }
}


extern "C" JNIEXPORT jstring JNICALL
Java_com_ps4theme_studio_audio_NativeVagEngine_nativeEncodeVagp(
        JNIEnv* env, jclass, jstring pcm_path, jstring output_path,
        jint input_rate, jint input_channels, jstring sound_name) {
    try {
        const std::string inputPath = jstr(env, pcm_path);
        const std::string outputPath = jstr(env, output_path);
        const std::string soundName = sound_name ? jstr(env, sound_name) : "navigation";
        if (input_channels != 1 && input_channels != 2) {
            throw std::runtime_error("El decodificador debe entregar PCM mono o estéreo.");
        }
        const std::vector<uint8_t> raw = read_all(inputPath);
        if (raw.size() % (static_cast<size_t>(input_channels) * 2u) != 0
                || raw.size() / 2u > kMaxPcmSamples) {
            throw std::runtime_error("El PCM no contiene frames completos o supera el límite móvil.");
        }
        themevag::Pcm16 pcm;
        pcm.sample_rate = input_rate;
        pcm.channels = input_channels;
        pcm.samples.resize(raw.size() / 2u);
        for (size_t i = 0; i < pcm.samples.size(); ++i) {
            const uint16_t value = static_cast<uint16_t>(raw[i * 2u])
                    | (static_cast<uint16_t>(raw[i * 2u + 1u]) << 8);
            pcm.samples[i] = static_cast<int16_t>(value);
        }
        std::vector<uint8_t> encoded;
        std::string error;
        if (!themevag::encode_vagp_hevag(pcm, 48000, soundName, encoded, error)) {
            throw std::runtime_error(error);
        }
        write_atomic(outputPath, encoded);
        char info[192];
        std::snprintf(info, sizeof(info),
                "OK|VAGp/HEVAG|48000 Hz|stereo|%zu bytes", encoded.size());
        return make_result(env, info);
    } catch (const std::exception& e) {
        return make_result(env, std::string("ERROR|") + e.what());
    } catch (...) {
        return make_result(env, "ERROR|Error nativo desconocido en el codificador VAGp.");
    }
}
