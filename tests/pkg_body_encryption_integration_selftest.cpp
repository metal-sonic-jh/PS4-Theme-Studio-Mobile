#include "pkg_body_encryption_integration.h"
#include "pkg_entry_encryption.h"

#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
void require(bool v, const char* m) { if (!v) throw std::runtime_error(m); }
}

int main() {
    try {
        using namespace themepkg::pkgformat;
        const std::string cid = "UP0001-MSJH00000_00-METALSONICTHEME0";
        const std::string passcode(32, '0');
        PkgLayoutConfig cfg;
        cfg.content_id = cid;
        cfg.pfs_image_size = 0x1000;
        const auto entries = make_theme_layout_reference_fixture();
        const auto plan = build_theme_pkg_layout(cfg, entries);
        std::vector<PkgBodyPayload> input;
        std::vector<uint8_t> encrypted_plain, ordinary_plain;
        for (const auto& record : plan.records) {
            if (record.id == kEntryMetas || record.id == kEntryNames || record.id == kEntryDigests) continue;
            std::vector<uint8_t> bytes(record.data_size);
            for (size_t i = 0; i < bytes.size(); ++i)
                bytes[i] = static_cast<uint8_t>((record.id + i * 7u + 3u) & 0xffu);
            if (record.id == kEntryLicenseDat) encrypted_plain = bytes;
            if (record.id == kEntryParamSfo) ordinary_plain = bytes;
            input.push_back({record.id, std::move(bytes)});
        }

        std::ostringstream out(std::ios::binary | std::ios::out);
        const std::string initial(static_cast<size_t>(plan.package_size), '\0');
        out.write(initial.data(), static_cast<std::streamsize>(initial.size()));
        out.seekp(0, std::ios::beg);
        PkgEncryptedBodyOptions options;
        options.content_id = cid;
        options.passcode = passcode;
        const auto report = write_theme_pkg_body_with_encryption(out, plan, input, options);
        const auto bytes = out.str();
        require(report.entries_written == plan.records.size(), "all body entries reported");
        require(bytes.size() >= plan.body_offset + plan.body_size, "body output extent");

        const auto find_record = [&](uint32_t id) -> const PkgMetaRecord& {
            for (const auto& r : plan.records) if (r.id == id) return r;
            throw std::runtime_error("metadata record missing");
        };
        const auto& enc_rec = find_record(kEntryLicenseDat);
        std::vector<uint8_t> cipher(bytes.begin() + enc_rec.data_offset,
                                    bytes.begin() + enc_rec.data_offset + enc_rec.data_size);
        ps4theme::pkg::EntryMetaForEncryption em;
        em.id=enc_rec.id; em.name_table_offset=enc_rec.name_table_offset;
        em.flags1=enc_rec.flags1; em.flags2=enc_rec.flags2;
        em.data_offset=enc_rec.data_offset; em.data_size=enc_rec.data_size;
        require(ps4theme::pkg::decrypt_pkg_entry(cipher, em, cid, passcode) == encrypted_plain,
                "encrypted body payload decrypts to original plaintext");

        const auto& plain_rec = find_record(kEntryParamSfo);
        std::vector<uint8_t> plain_disk(bytes.begin() + plain_rec.data_offset,
                                        bytes.begin() + plain_rec.data_offset + plain_rec.data_size);
        require(plain_disk == ordinary_plain, "unencrypted body payload remains byte-identical");
        std::cout << "PASS: encrypted entry transformed before body write\n";
        std::cout << "PASS: metadata-bound decrypt recovers original plaintext\n";
        std::cout << "PASS: unencrypted entry remains byte-identical\n";
        std::cout << "PASS: body offsets and payload lengths preserved\n";
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "RESULT=FAIL: " << e.what() << "\n";
        return 1;
    }
}
