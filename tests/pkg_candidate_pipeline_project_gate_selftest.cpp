#include "../app/src/main/cpp/pkg_engine/pkg_candidate_pipeline.h"
#include "../app/src/main/cpp/pkg_engine/pkg_container_writer.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
std::vector<std::uint8_t> bytes(std::size_t n, std::uint8_t seed) {
    std::vector<std::uint8_t> out(n);
    for (std::size_t i = 0; i < n; ++i)
        out[i] = static_cast<std::uint8_t>(seed + i * 13u);
    return out;
}
void put_be32(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t x) {
    v.at(at) = static_cast<std::uint8_t>(x >> 24);
    v.at(at + 1) = static_cast<std::uint8_t>(x >> 16);
    v.at(at + 2) = static_cast<std::uint8_t>(x >> 8);
    v.at(at + 3) = static_cast<std::uint8_t>(x);
}
themepkg::pkgformat::PkgCandidateBuildOptions make_options(
        ps4theme::pkg::DigestInputs& digest_inputs) {
    using namespace themepkg::pkgformat;
    PkgCandidateBuildOptions options;
    options.content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
    options.passcode = std::string(32, '0');
    options.entries = make_theme_layout_reference_fixture();
    options.pfs_image = bytes(0x20000u, 0xA7u);
    digest_inputs.param_sfo_plain = bytes(0x4A4u, 0x51u);
    digest_inputs.major_param_string =
        "ATTRIBUTE0x00000000CATEGORYacFORMATobsPUBTOOLVER0x03380000";
    for (const auto& e : options.entries) {
        if (e.id == kEntryMetas || e.id == kEntryNames || e.id == kEntryDigests) continue;
        auto payload = bytes(static_cast<std::size_t>(e.data_size),
                             static_cast<std::uint8_t>(e.id & 0xFFu));
        if (e.id == kEntryParamSfo) payload = digest_inputs.param_sfo_plain;
        if (e.id == kEntryGeneralDigests)
            put_be32(payload, 28u, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5) | (1u << 6));
        options.plaintext_payloads.push_back({e.id, std::move(payload)});
    }
    return options;
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("usage: test <valid-theme-root>");
        using namespace themepkg::pkgformat;
        ps4theme::pkg::DigestInputs digest_inputs;
        auto options = make_options(digest_inputs);

        std::vector<std::uint8_t> blocked_pkg{0xAAu, 0xBBu};
        const auto blocked = build_finalize_verify_theme_pkg_candidate_from_project(
            std::string(argv[1]) + "/__q16_invalid_project__", options, digest_inputs, blocked_pkg);
        require(!blocked.source_preflight_passed, "invalid source passed the Q16 gate");
        require(!blocked.candidate_pipeline_started, "candidate pipeline started before source gate");
        require(!blocked.built && blocked_pkg.empty(), "blocked candidate output was not cleared");

        std::vector<std::uint8_t> pkg;
        const auto result = build_finalize_verify_theme_pkg_candidate_from_project(
            argv[1], options, digest_inputs, pkg);
        require(result.source_preflight_passed, result.error.c_str());
        require(result.candidate_pipeline_started, "candidate pipeline did not start after preflight");
        require(result.built && result.digests_finalized && result.header_signature_finalized,
                result.error.c_str());
        require(result.digest_verification_passed && result.header_signature_verification_passed,
                "candidate verification stages did not pass");
        require(result.digest_checks_failed == 0u && !pkg.empty(),
                "candidate digest verification failed or output is empty");
        require(result.source_project_files > 0u && result.source_png_files >= 2u &&
                result.source_png_chunks_checked >= result.source_png_files * 3u &&
                result.source_at9_bytes >= 160u,
                "Q15/Q14 source counters were not propagated through Q16");

        std::cout << "PASS invalid project is rejected before candidate builder starts\n"
                  << "PASS blocked output buffer is cleared\n"
                  << "PASS Q15/Q14 source preflight gates candidate pipeline\n"
                  << "PASS candidate digest and deterministic fPKG header stages verified\n"
                  << "PASS source semantic counters propagated into pipeline report\n"
                  << "SOURCE_FILES=" << result.source_project_files << "\n"
                  << "SOURCE_BYTES=" << result.source_project_bytes << "\n"
                  << "PNG_FILES=" << result.source_png_files << "\n"
                  << "PNG_CHUNKS=" << result.source_png_chunks_checked << "\n"
                  << "AT9_BYTES=" << result.source_at9_bytes << "\n"
                  << "CANDIDATE_BYTES=" << result.bytes_written << "\n"
                  << "DIGEST_CHECKS_PASSED=" << result.digest_checks_passed << "\n"
                  << "DIGEST_CHECKS_FAILED=" << result.digest_checks_failed << "\n"
                  << "DIGEST_CHECKS_SKIPPED=" << result.digest_checks_skipped << "\n"
                  << "NOTE=fixture candidate pipeline; not a project-asset PKG build or Sony retail signature\n"
                  << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
