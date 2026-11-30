#include "../app/src/main/cpp/pkg_engine/pkg_special_candidate_pipeline.h"
#include "../app/src/main/cpp/pkg_engine/pkg_container_writer.h"
#include "../app/src/main/cpp/pkg_engine/pkg_entry_encryption.h"
#include "../app/src/main/cpp/pkg_engine/pkg_special_candidate_integration.h"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(bool value, const char* label) {
    if (!value) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}
std::vector<std::uint8_t> bytes(std::size_t n, std::uint8_t seed) {
    std::vector<std::uint8_t> out(n);
    for (std::size_t i = 0; i < n; ++i)
        out[i] = static_cast<std::uint8_t>(seed + i * 13u);
    return out;
}
}

int main() {
    try {
        using namespace themepkg::pkgformat;
        using namespace themepkg::special;
        PkgCandidateBuildOptions base;
        base.content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
        base.passcode = std::string(32, '0');
        base.entries = make_theme_layout_reference_fixture();
        base.pfs_image = bytes(0x20000u, 0xA7u);

        ps4theme::pkg::DigestInputs digest_inputs;
        digest_inputs.param_sfo_plain = bytes(0x4A4u, 0x51u);
        digest_inputs.major_param_string = "ATTRIBUTE0x00000000CATEGORYacFORMATobsPUBTOOLVER0x03380000";
        for (const auto& entry : base.entries) {
            if (entry.id == kEntryKeys || entry.id == kEntryImageKey ||
                entry.id == kEntryGeneralDigests || entry.id == kEntryLicenseDat ||
                entry.id == kEntryLicenseInfo || entry.id == kEntryPsReservedDat ||
                entry.id == kEntryMetas || entry.id == kEntryNames || entry.id == kEntryDigests)
                continue;
            auto payload = bytes(static_cast<std::size_t>(entry.data_size),
                                 static_cast<std::uint8_t>(entry.id & 0xFFu));
            if (entry.id == kEntryParamSfo) payload = digest_inputs.param_sfo_plain;
            base.plaintext_payloads.push_back({entry.id, std::move(payload)});
        }

        ThemeSpecialEntryOptions special;
        special.content_id = base.content_id;
        special.passcode = base.passcode;
        const auto expected_special = assemble_theme_special_entry_payloads(special);

        std::vector<std::uint8_t> pkg;
        const auto result = build_finalize_verify_theme_pkg_candidate_with_special_entries(
            base, special, digest_inputs, pkg);
        check(result.built && result.digests_finalized && result.header_signature_finalized,
              result.error.empty() ? "full special candidate pipeline completed" : result.error.c_str());
        check(result.digest_verification_passed && result.header_signature_verification_passed,
              "independent digest and header verifiers passed");
        check(result.digest_checks_failed == 0u && !pkg.empty() && pkg.size() == result.bytes_written,
              "final byte length is consistent and no digest mismatches remain");
        check(result.digest_checks_passed >= 16u,
              "digest verifier performed the expected PKG integrity checks");

        const auto inspected = ps4theme::pkg::verify_pkg_digests(pkg.data(), pkg.size(), &digest_inputs);
        check(inspected.structure_valid && inspected.failed_count() == 0u,
              "independent post-pipeline digest inspection reports zero mismatches");
        const auto signature = ps4theme::pkg::verify_pkg_header_signature_reproduction(pkg.data(), pkg.size());
        check(signature.structure_valid && signature.header_digest_matches && signature.signature_reproduced,
              "deterministic fPKG header digest/signature reproduces");

        for (const auto id : {kEntryImageKey, kEntryLicenseDat, kEntryLicenseInfo}) {
            const auto record = std::find_if(base.entries.begin(), base.entries.end(),
                [id](const PkgEntryInput& entry) { return entry.id == id; });
            check(record != base.entries.end(), "encrypted special metadata is present");
        }
        // Validate encrypted on-disk entries against the plaintext assembler output.
        PkgLayoutConfig layout_config;
        layout_config.content_id = base.content_id;
        layout_config.pfs_image_size = base.pfs_image.size();
        layout_config.body_offset = base.body_offset;
        layout_config.data_alignment = base.data_alignment;
        layout_config.body_alignment = base.body_alignment;
        const auto layout = build_theme_pkg_layout(layout_config, base.entries);
        for (const auto id : {kEntryImageKey, kEntryLicenseDat, kEntryLicenseInfo}) {
            const auto meta = std::find_if(layout.records.begin(), layout.records.end(),
                [id](const PkgMetaRecord& item) { return item.id == id; });
            check(meta != layout.records.end(), "encrypted entry appears in finalized metadata");
            std::vector<std::uint8_t> cipher(pkg.begin() + static_cast<std::ptrdiff_t>(meta->data_offset),
                pkg.begin() + static_cast<std::ptrdiff_t>(meta->data_offset + meta->data_size));
            ps4theme::pkg::EntryMetaForEncryption encryption_meta;
            encryption_meta.id = meta->id;
            encryption_meta.name_table_offset = meta->name_table_offset;
            encryption_meta.flags1 = meta->flags1;
            encryption_meta.flags2 = meta->flags2;
            encryption_meta.data_offset = meta->data_offset;
            encryption_meta.data_size = meta->data_size;
            const auto plain = ps4theme::pkg::decrypt_pkg_entry(
                cipher, encryption_meta, base.content_id, base.passcode);
            const auto expected = std::find_if(expected_special.begin(), expected_special.end(),
                [id](const PkgBodyPayload& payload) { return payload.id == id; });
            check(expected != expected_special.end() && plain == expected->bytes,
                  "encrypted special entry decrypts to exact generated plaintext");
        }

        const auto general = std::find_if(layout.records.begin(), layout.records.end(),
            [](const PkgMetaRecord& item) { return item.id == kEntryGeneralDigests; });
        check(general != layout.records.end() &&
              ((static_cast<std::uint32_t>(pkg[general->data_offset + 28u]) << 24) |
               (static_cast<std::uint32_t>(pkg[general->data_offset + 29u]) << 16) |
               (static_cast<std::uint32_t>(pkg[general->data_offset + 30u]) << 8) |
                static_cast<std::uint32_t>(pkg[general->data_offset + 31u])) ==
                ((1u << 1) | (1u << 2) | (1u << 3) | (1u << 5) | (1u << 6)),
              "GENERAL_DIGESTS profile flags survive finalization");

        auto tampered = pkg;
        tampered.back() ^= 1u;
        const auto tampered_check = ps4theme::pkg::verify_pkg_digests(
            tampered.data(), tampered.size(), &digest_inputs);
        check(tampered_check.failed_count() > 0u,
              "tampering with the final PFS byte is detected");

        std::cout << "DIGEST_CHECKS_PASSED=" << result.digest_checks_passed << '\n'
                  << "DIGEST_CHECKS_FAILED=" << result.digest_checks_failed << '\n'
                  << "DIGEST_CHECKS_SKIPPED=" << result.digest_checks_skipped << '\n'
                  << "CANDIDATE_BYTES=" << result.bytes_written << '\n'
                  << "ENTRIES_HASHED=" << result.entries_hashed << '\n'
                  << "NOTE deterministic fPKG signature reproduction is not Sony authenticity verification.\n"
                  << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
