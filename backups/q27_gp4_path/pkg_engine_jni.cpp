#include <jni.h>
#include "pkg_engine_core.h"
#include "pkg_real_theme_project_pipeline.h"
#include <string>
#include <cstdint>
#include <vector>
#include <limits>
#include <filesystem>
#include <fstream>
#include <system_error>

namespace {
// Convert Java UTF-16 to standard UTF-8 (GetStringUTFChars uses Modified UTF-8).
std::string from_java(JNIEnv* env, jstring value) {
    if (!value) return {};
    const jsize length = env->GetStringLength(value);
    const jchar* chars = env->GetStringChars(value, nullptr);
    if (!chars) return {};
    std::string result;
    result.reserve(static_cast<size_t>(length) * 3);
    for (jsize i = 0; i < length; ++i) {
        uint32_t cp = chars[i];
        if (cp >= 0xd800 && cp <= 0xdbff && i + 1 < length) {
            const uint32_t low = chars[i + 1];
            if (low >= 0xdc00 && low <= 0xdfff) {
                cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
                ++i;
            }
        }
        if (cp <= 0x7f) {
            result.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7ff) {
            result.push_back(static_cast<char>(0xc0 | (cp >> 6)));
            result.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else if (cp <= 0xffff) {
            result.push_back(static_cast<char>(0xe0 | (cp >> 12)));
            result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            result.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else {
            result.push_back(static_cast<char>(0xf0 | (cp >> 18)));
            result.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3f)));
            result.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            result.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        }
    }
    env->ReleaseStringChars(value, chars);
    return result;
}

jstring to_java(JNIEnv* env, const std::string& value) {
    // Decode UTF-8 to UTF-16 so Android paths containing non-BMP characters
    // (for example emoji in a theme folder name) are returned safely to Java.
    std::vector<jchar> utf16;
    utf16.reserve(value.size());
    size_t i = 0;
    while (i < value.size()) {
        const uint8_t first = static_cast<uint8_t>(value[i]);
        uint32_t cp = 0xfffd;
        size_t count = 1;
        if (first <= 0x7f) {
            cp = first;
        } else if ((first & 0xe0) == 0xc0 && i + 1 < value.size()) {
            cp = first & 0x1f; count = 2;
        } else if ((first & 0xf0) == 0xe0 && i + 2 < value.size()) {
            cp = first & 0x0f; count = 3;
        } else if ((first & 0xf8) == 0xf0 && i + 3 < value.size()) {
            cp = first & 0x07; count = 4;
        }
        bool valid = count == 1 ? first <= 0x7f : true;
        if (count > 1) {
            for (size_t j = 1; j < count; ++j) {
                const uint8_t next = static_cast<uint8_t>(value[i + j]);
                if ((next & 0xc0) != 0x80) { valid = false; break; }
                cp = (cp << 6) | (next & 0x3f);
            }
            if ((count == 2 && cp < 0x80) || (count == 3 && cp < 0x800) ||
                (count == 4 && cp < 0x10000) || cp > 0x10ffff ||
                (cp >= 0xd800 && cp <= 0xdfff)) valid = false;
        }
        if (!valid) { cp = 0xfffd; count = 1; }
        i += count;
        if (cp <= 0xffff) {
            utf16.push_back(static_cast<jchar>(cp));
        } else {
            cp -= 0x10000;
            utf16.push_back(static_cast<jchar>(0xd800 + (cp >> 10)));
            utf16.push_back(static_cast<jchar>(0xdc00 + (cp & 0x3ff)));
        }
    }
    if (utf16.size() > static_cast<size_t>(std::numeric_limits<jsize>::max())) return nullptr;
    return env->NewString(utf16.data(), static_cast<jsize>(utf16.size()));
}

bool write_pkg_without_overwrite(const std::string& output_path,
                                 const std::vector<std::uint8_t>& bytes,
                                 std::string* error) {
    namespace fs = std::filesystem;
    if (output_path.empty() || bytes.empty()) {
        if (error) *error = "La ruta de salida o el PKG generado está vacío.";
        return false;
    }
    const fs::path output(output_path);
    const fs::path parent = output.parent_path();
    std::error_code ec;
    if (parent.empty() || !fs::is_directory(parent, ec) || ec) {
        if (error) *error = "La carpeta de salida del PKG no existe o no es accesible.";
        return false;
    }
    const auto output_status = fs::symlink_status(output, ec);
    if (!ec && fs::exists(output_status)) {
        if (error) *error = "El archivo de salida ya existe; cambia el nombre para evitar sobrescribirlo.";
        return false;
    }
    ec.clear();
    const fs::path temporary(output_path + ".q27.partial");
    const auto temp_status = fs::symlink_status(temporary, ec);
    if (!ec && fs::exists(temp_status)) {
        if (error) *error = "Existe un archivo temporal anterior; revísalo antes de continuar.";
        return false;
    }
    ec.clear();
    std::ofstream stream(temporary, std::ios::binary | std::ios::out | std::ios::trunc);
    if (!stream) {
        if (error) *error = "No se pudo crear el archivo temporal del PKG.";
        return false;
    }
    stream.write(reinterpret_cast<const char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    stream.flush();
    if (!stream.good()) {
        stream.close();
        fs::remove(temporary, ec);
        if (error) *error = "Falló la escritura completa del PKG; se eliminó el temporal.";
        return false;
    }
    stream.close();
    ec.clear();
    const auto written = fs::file_size(temporary, ec);
    if (ec || written != bytes.size()) {
        fs::remove(temporary, ec);
        if (error) *error = "El tamaño escrito no coincide con el PKG generado.";
        return false;
    }
    ec.clear();
    fs::rename(temporary, output, ec);
    if (ec) {
        fs::remove(temporary, ec);
        if (error) *error = "No se pudo publicar el PKG final de forma atómica.";
        return false;
    }
    return true;
}
}

extern "C" JNIEXPORT jint JNICALL
Java_com_ps4theme_studio_NativePkgEngine_nativeVersion(JNIEnv*, jclass) {
    return static_cast<jint>(themepkg::kEngineVersion);
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_ps4theme_studio_NativePkgEngine_nativeGenerateParamSfo(
    JNIEnv* env, jclass, jstring theme_root, jstring title, jstring title_id,
    jstring content_id, jstring provider) {
    try {
        const std::string root = from_java(env, theme_root);
        const std::string theme_title = from_java(env, title);
        const std::string tid = from_java(env, title_id);
        const std::string cid = from_java(env, content_id);
        const std::string creator = from_java(env, provider);
        if (root.empty() || theme_title.empty() || tid.empty() || cid.empty() || creator.empty())
            return to_java(env, "ERROR|Faltan datos para generar PARAM.SFO.");
        return to_java(env, themepkg::generate_theme_param_sfo(root, theme_title, tid, cid, creator));
    } catch (...) {
        return to_java(env, "ERROR|Fallo JNI inesperado al generar PARAM.SFO.");
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_ps4theme_studio_NativePkgEngine_nativeGenerateGp4(
    JNIEnv* env, jclass, jstring theme_root, jstring gp4_output, jstring content_id) {
    try {
        const std::string root = from_java(env, theme_root);
        const std::string output = from_java(env, gp4_output);
        const std::string cid = from_java(env, content_id);
        if (root.empty() || output.empty() || cid.empty())
            return to_java(env, "ERROR|Ruta o Content ID vacío.");
        return to_java(env, themepkg::generate_theme_gp4(root, output, cid));
    } catch (...) {
        return to_java(env, "ERROR|Fallo JNI inesperado al generar GP4.");
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_ps4theme_studio_NativePkgEngine_nativeBuildInnerPfs(
    JNIEnv* env, jclass, jstring theme_root, jstring pfs_output) {
    try {
        const std::string root = from_java(env, theme_root);
        const std::string output = from_java(env, pfs_output);
        if (root.empty() || output.empty())
            return to_java(env, "ERROR|Falta la ruta del proyecto o del PFS de salida.");
        return to_java(env, themepkg::build_theme_inner_pfs(root, output));
    } catch (...) {
        return to_java(env, "ERROR|Fallo JNI inesperado al generar el PFS interno.");
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_ps4theme_studio_NativePkgEngine_nativeBuildOuterPfs(
    JNIEnv* env, jclass, jstring theme_root, jstring pfs_output, jstring content_id) {
    try {
        const std::string root = from_java(env, theme_root);
        const std::string output = from_java(env, pfs_output);
        const std::string cid = from_java(env, content_id);
        if (root.empty() || output.empty() || cid.empty())
            return to_java(env, "ERROR|Falta la ruta del proyecto, la salida o el Content ID.");
        return to_java(env, themepkg::build_theme_outer_pfs(root, output, cid));
    } catch (...) {
        return to_java(env, "ERROR|Fallo JNI inesperado al generar el PFS externo.");
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_ps4theme_studio_NativePkgEngine_nativeBuildPkgCandidate(
    JNIEnv* env, jclass, jstring theme_root, jstring outer_pfs_path,
    jstring output_pkg_path, jstring content_id) {
    try {
        const std::string root = from_java(env, theme_root);
        const std::string outer = from_java(env, outer_pfs_path);
        const std::string output = from_java(env, output_pkg_path);
        const std::string cid = from_java(env, content_id);
        if (root.empty() || outer.empty() || output.empty() || cid.empty())
            return to_java(env, "ERROR|Faltan rutas o Content ID para generar el PKG.");

        themepkg::special::RealThemeProjectBuildOptions options;
        options.theme_root = root;
        options.outer_pfs_path = outer;
        options.content_id = cid;
        options.passcode = std::string(32, '0');
        // Empty entitlement key selects the documented deterministic debug/fPKG profile.
        std::vector<std::uint8_t> candidate;
        const auto report = themepkg::special::build_finalize_verify_real_theme_project_pkg(
            options, candidate);
        if (!report.success || candidate.empty())
            return to_java(env, "ERROR|" + (report.error.empty() ?
                std::string("El pipeline no produjo un candidato PKG.") : report.error));

        std::string write_error;
        if (!write_pkg_without_overwrite(output, candidate, &write_error))
            return to_java(env, "ERROR|" + write_error);

        std::string result = "OK|DEBUG_CANDIDATE|BYTES=" + std::to_string(candidate.size()) +
            "|PFS_OFFSET=" + std::to_string(report.pfs_offset) +
            "|PFS_BYTES=" + std::to_string(report.pfs_bytes) +
            "|DIGEST_PASS=" + std::to_string(report.pipeline.digest_checks_passed) +
            "|DIGEST_FAIL=" + std::to_string(report.pipeline.digest_checks_failed) +
            "|DIGEST_SKIP=" + std::to_string(report.pipeline.digest_checks_skipped) +
            "|HEADER_REPRODUCED=" +
                (report.pipeline.header_signature_verification_passed ? "YES" : "NO") +
            "|OUTPUT=" + output;
        return to_java(env, result);
    } catch (const std::exception& e) {
        return to_java(env, std::string("ERROR|") + e.what());
    } catch (...) {
        return to_java(env, "ERROR|Fallo JNI inesperado al generar el candidato PKG.");
    }
}

