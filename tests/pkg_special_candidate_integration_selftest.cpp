#include "pkg_special_candidate_integration.h"
#include "pkg_container_writer.h"
#include "pkg_entry_encryption.h"

#include <sstream>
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
}

int main() {
    try {
        using namespace themepkg::pkgformat;
        using namespace themepkg::special;
        PkgCandidateBuildOptions base;
        base.content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
        base.passcode = std::string(32, '0');
        base.entries = make_theme_layout_reference_fixture();
        base.pfs_image.assign(4096, 0xA5);
        base.plaintext_payloads.push_back({kEntryParamSfo, std::vector<std::uint8_t>(0x4A4u, 0x11)});
        base.plaintext_payloads.push_back({kEntryIcon0Png, std::vector<std::uint8_t>(0x58579u, 0x22)});
        base.plaintext_payloads.push_back({kEntryPic1Png, std::vector<std::uint8_t>(0xDD9BAu, 0x33)});

        ThemeSpecialEntryOptions special;
        special.content_id = base.content_id;
        special.passcode = base.passcode;
        const auto prepared = prepare_theme_candidate_with_special_entries(base, special);
        check(prepared.plaintext_payloads.size() == base.plaintext_payloads.size() + 6,
              "six special payloads appended to existing project payloads");
        check(prepared.entries.size() == base.entries.size(),
              "metadata layout preserved without duplicate entry records");
        const std::uint32_t expected_ids[] = {kEntryKeys, kEntryImageKey, kEntryGeneralDigests,
            kEntryLicenseDat, kEntryLicenseInfo, kEntryPsReservedDat};
        for (std::size_t i = 0; i < 6; ++i)
            check(prepared.plaintext_payloads[base.plaintext_payloads.size() + i].id == expected_ids[i],
                  "special payload ID and metadata order match");

        bool rejected = false;
        try {
            auto bad = base;
            bad.entries.erase(bad.entries.begin());
            (void)prepare_theme_candidate_with_special_entries(bad, special);
        } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "missing special metadata rejected");

        rejected = false;
        try {
            auto bad = base;
            bad.entries[1].flags2 ^= 0x1000u;
            (void)prepare_theme_candidate_with_special_entries(bad, special);
        } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "incorrect encryption key-index flags rejected");

        rejected = false;
        try {
            auto bad = base;
            bad.plaintext_payloads.push_back({kEntryImageKey, std::vector<std::uint8_t>(0x100u)});
            (void)prepare_theme_candidate_with_special_entries(bad, special);
        } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "duplicate caller-supplied special payload rejected");

        rejected = false;
        try {
            auto bad_special = special;
            bad_special.content_id[0] = 'X';
            (void)prepare_theme_candidate_with_special_entries(base, bad_special);
        } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected, "mismatched Content ID rejected");

        std::ostringstream pkg_stream(std::ios::binary | std::ios::out);
        const auto built = write_theme_candidate_with_special_entries(pkg_stream, base, special);
        const std::string raw = pkg_stream.str();
        check(built.bytes_written == raw.size() && raw.size() == built.layout.package_size,
              "integrated adapter writes a complete structural candidate");
        check(built.body.entries_written == 12,
              "body writer emits all twelve metadata records");
        check(std::equal(base.pfs_image.begin(), base.pfs_image.end(),
                         reinterpret_cast<const std::uint8_t*>(raw.data()) + built.layout.pfs_image_offset),
              "external PFS image preserved at planned offset");

        for (const auto id : {kEntryImageKey, kEntryLicenseDat, kEntryLicenseInfo}) {
            const auto rec = std::find_if(built.layout.records.begin(), built.layout.records.end(),
                [id](const PkgMetaRecord& item) { return item.id == id; });
            check(rec != built.layout.records.end(), "encrypted special entry metadata exists");
            const auto* begin = reinterpret_cast<const std::uint8_t*>(raw.data()) +
                                rec->data_offset;
            std::vector<std::uint8_t> cipher(begin, begin + rec->data_size);
            ps4theme::pkg::EntryMetaForEncryption meta;
            meta.id = rec->id; meta.name_table_offset = rec->name_table_offset;
            meta.flags1 = rec->flags1; meta.flags2 = rec->flags2;
            meta.data_offset = rec->data_offset; meta.data_size = rec->data_size;
            const auto plain = ps4theme::pkg::decrypt_pkg_entry(cipher, meta, base.content_id, base.passcode);
            const auto expected = std::find_if(prepared.plaintext_payloads.begin(), prepared.plaintext_payloads.end(),
                [id](const PkgBodyPayload& item) { return item.id == id; });
            check(expected != prepared.plaintext_payloads.end() && plain == expected->bytes,
                  "metadata-aware writer encrypts each flagged special entry exactly once");
        }

        std::cout << "NOTE GENERAL_DIGESTS remains a placeholder until digest finalization.\n";
        std::cout << "NOTE header digest and deterministic fPKG signature remain subsequent stages.\n";
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
