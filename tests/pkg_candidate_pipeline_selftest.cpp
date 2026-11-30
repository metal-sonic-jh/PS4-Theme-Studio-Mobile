#include "../app/src/main/cpp/pkg_engine/pkg_candidate_pipeline.h"
#include "../app/src/main/cpp/pkg_engine/pkg_container_writer.h"

#include <algorithm>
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
}

int main() {
    try {
        using namespace themepkg::pkgformat;
        PkgCandidateBuildOptions options;
        options.content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
        options.passcode = std::string(32, '0');
        options.entries = make_theme_layout_reference_fixture();
        options.pfs_image = bytes(0x20000u, 0xA7u);

        ps4theme::pkg::DigestInputs digest_inputs;
        digest_inputs.param_sfo_plain = bytes(0x4A4u, 0x51u);
        digest_inputs.major_param_string = "ATTRIBUTE0x00000000CATEGORYacFORMATobsPUBTOOLVER0x03380000";
        for (const auto& e : options.entries) {
            if (e.id == kEntryMetas || e.id == kEntryNames || e.id == kEntryDigests) continue;
            auto payload = bytes(static_cast<std::size_t>(e.data_size),
                                 static_cast<std::uint8_t>(e.id & 0xFFu));
            if (e.id == kEntryParamSfo) payload = digest_inputs.param_sfo_plain;
            if (e.id == kEntryGeneralDigests)
                put_be32(payload, 28u, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5) | (1u << 6));
            options.plaintext_payloads.push_back({e.id, std::move(payload)});
        }

        std::vector<std::uint8_t> pkg;
        const auto result = build_finalize_verify_theme_pkg_candidate(options, digest_inputs, pkg);
        require(result.built, result.error.c_str());
        require(result.digests_finalized, "digest stage not finalized");
        require(result.header_signature_finalized, "header signature stage not finalized");
        require(result.digest_verification_passed, "digest verification did not pass");
        require(result.header_signature_verification_passed, "header signature verification did not pass");
        require(result.digest_checks_failed == 0u, "digest verifier reported mismatches");
        require(pkg.size() == result.bytes_written && !pkg.empty(), "final PKG byte length mismatch");

        const auto second_signature = ps4theme::pkg::finalize_pkg_header_signature(pkg);
        require(second_signature.header_digest_matches && second_signature.signature_reproduced,
                "second header finalization failed");
        const auto second_verify = ps4theme::pkg::verify_pkg_digests(
            pkg.data(), pkg.size(), &digest_inputs);
        require(second_verify.failed_count() == 0u && second_verify.structure_valid,
                "digest verification failed after repeated header finalization");

        auto tampered = pkg;
        tampered.back() ^= 0x01u;
        const auto tampered_digest = ps4theme::pkg::verify_pkg_digests(
            tampered.data(), tampered.size(), &digest_inputs);
        require(tampered_digest.failed_count() > 0u,
                "tampered PFS/body byte was not detected by digest verification");

        std::cout << "PASS: structural candidate builder invoked\n"
                  << "PASS: digest finalizer invoked after candidate assembly\n"
                  << "PASS: deterministic fPKG header finalizer invoked last\n"
                  << "PASS: independent digest verifier reports zero mismatches\n"
                  << "PASS: independent header digest/signature verifier passes\n"
                  << "PASS: repeated header finalization remains valid\n"
                  << "PASS: tampered final candidate is detected\n"
                  << "DIGEST_CHECKS_PASSED=" << result.digest_checks_passed << "\n"
                  << "DIGEST_CHECKS_FAILED=" << result.digest_checks_failed << "\n"
                  << "DIGEST_CHECKS_SKIPPED=" << result.digest_checks_skipped << "\n"
                  << "CANDIDATE_BYTES=" << result.bytes_written << "\n"
                  << "ENTRIES_HASHED=" << result.entries_hashed << "\n"
                  << "NOTE: deterministic fPKG signature reproduction is not Sony authenticity verification.\n"
                  << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
