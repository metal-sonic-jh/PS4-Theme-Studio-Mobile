#include "../app/src/main/cpp/pkg_engine/pkg_candidate_builder.h"
#include "../app/src/main/cpp/pkg_engine/pkg_candidate_digest_finalizer.h"
#include "../app/src/main/cpp/pkg_engine/pkg_digest_engine.h"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
std::vector<std::uint8_t> bytes(std::size_t n, std::uint8_t seed) {
    std::vector<std::uint8_t> v(n);
    for (std::size_t i = 0; i < n; ++i) v[i] = static_cast<std::uint8_t>(seed + i * 13u);
    return v;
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
            auto payload = bytes(static_cast<std::size_t>(e.data_size), static_cast<std::uint8_t>(e.id & 0xFFu));
            if (e.id == kEntryParamSfo) payload = digest_inputs.param_sfo_plain;
            if (e.id == kEntryGeneralDigests) put_be32(payload, 28u, (1u << 1) | (1u << 2) | (1u << 3) | (1u << 5) | (1u << 6));
            options.plaintext_payloads.push_back({e.id, std::move(payload)});
        }

        std::ostringstream out(std::ios::binary);
        const auto built = write_theme_pkg_candidate(out, options);
        std::string raw = out.str();
        require(raw.size() == built.layout.package_size, "candidate size mismatch");
        std::vector<std::uint8_t> candidate(raw.begin(), raw.end());

        const auto finalized = finalize_theme_pkg_candidate_digests(candidate, built.layout, digest_inputs);
        require(finalized.finalized, finalized.error.c_str());
        require(finalized.entries_hashed == 11u, "unexpected per-entry digest count");
        require(std::all_of(candidate.begin() + 0x1000, candidate.begin() + 0x1100,
                            [](std::uint8_t b) { return b == 0u; }),
                "RSA signature reservation must remain untouched");

        const auto verified = ps4theme::pkg::verify_pkg_digests(
            candidate.data(), candidate.size(), &digest_inputs);
        require(verified.structure_valid, "finalized candidate structure failed verification");
        require(verified.failed_count() == 0u, "finalized candidate contains digest mismatches");
        require(verified.passed_count() >= 16u, "too few digest checks passed");
        require(verified.skipped_count() == 2u, "unexpected skipped-check count");

        auto mutated = candidate;
        const auto pic1 = std::find_if(built.layout.records.begin(), built.layout.records.end(),
            [](const PkgMetaRecord& m) { return m.id == kEntryPic1Png; });
        require(pic1 != built.layout.records.end(), "PIC1 metadata missing");
        mutated[pic1->data_offset] ^= 0x01u;
        const auto mutation_check = ps4theme::pkg::verify_pkg_digests(
            mutated.data(), mutated.size(), &digest_inputs);
        require(mutation_check.failed_count() > 0u, "entry mutation was not detected");

        std::cout << "PASS: candidate SHA-256 digest fields finalized\n"
                  << "PASS: PFS full-image and signed-range digests written\n"
                  << "PASS: PARAM_SFO, MajorParam and ContentDigest written\n"
                  << "PASS: entry, digest-table, body and SC-entry hashes written\n"
                  << "PASS: header digest written after dependent fields\n"
                  << "PASS: integrated digest verifier reports zero mismatches\n"
                  << "PASS: mutated entry is detected by digest verification\n"
                  << "PASS: RSA signature region remains unfinalized\n"
                  << "DIGEST_CHECKS_PASSED=" << verified.passed_count() << "\n"
                  << "DIGEST_CHECKS_FAILED=" << verified.failed_count() << "\n"
                  << "DIGEST_CHECKS_SKIPPED=" << verified.skipped_count() << "\n"
                  << "CANDIDATE_BYTES=" << candidate.size() << "\n"
                  << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
