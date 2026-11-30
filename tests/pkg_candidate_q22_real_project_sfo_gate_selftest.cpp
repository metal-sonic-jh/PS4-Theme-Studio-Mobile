#include "../app/src/main/cpp/pkg_engine/pkg_candidate_pipeline.h"
#include "../app/src/main/cpp/pkg_engine/pkg_container_writer.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
std::vector<std::uint8_t> read_bytes(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("selftest could not open project resource");
    return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(in),
                                     std::istreambuf_iterator<char>());
}
std::vector<std::uint8_t> bytes(std::size_t n, std::uint8_t seed) {
    std::vector<std::uint8_t> out(n);
    for (std::size_t i = 0; i < n; ++i)
        out[i] = static_cast<std::uint8_t>(seed + i * 13u);
    return out;
}
std::uint32_t be32(const std::vector<std::uint8_t>& v, std::size_t at) {
    if (at > v.size() || v.size() - at < 4u) throw std::runtime_error("truncated PKG field");
    return (static_cast<std::uint32_t>(v[at]) << 24u) |
           (static_cast<std::uint32_t>(v[at + 1u]) << 16u) |
           (static_cast<std::uint32_t>(v[at + 2u]) << 8u) | v[at + 3u];
}
std::uint64_t be64(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint64_t>(be32(v, at)) << 32u) | be32(v, at + 4u);
}
void put_be32(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t x) {
    v.at(at) = static_cast<std::uint8_t>(x >> 24u);
    v.at(at + 1u) = static_cast<std::uint8_t>(x >> 16u);
    v.at(at + 2u) = static_cast<std::uint8_t>(x >> 8u);
    v.at(at + 3u) = static_cast<std::uint8_t>(x);
}
std::vector<std::uint8_t> extract_entry(const std::vector<std::uint8_t>& pkg,
                                        std::uint32_t wanted_id) {
    const std::uint32_t count = be32(pkg, 0x10u);
    const std::uint32_t meta_offset = be32(pkg, 0x18u);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::size_t at = static_cast<std::size_t>(meta_offset) +
                               static_cast<std::size_t>(i) * 0x20u;
        if (be32(pkg, at) != wanted_id) continue;
        const std::uint32_t offset = be32(pkg, at + 16u);
        const std::uint32_t size = be32(pkg, at + 20u);
        if (offset > pkg.size() || size > pkg.size() - offset)
            throw std::runtime_error("PKG metadata entry points outside candidate");
        return std::vector<std::uint8_t>(pkg.begin() + offset, pkg.begin() + offset + size);
    }
    throw std::runtime_error("required entry missing from candidate metadata");
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("usage: test <valid-theme-root>");
        const fs::path root = fs::weakly_canonical(argv[1]);
        using namespace themepkg::pkgformat;

        PkgCandidateBuildOptions options;
        options.content_id = "UP0001-MSJH00000_00-METALSONICTHEME0";
        options.passcode = std::string(32, '0');
        options.entries = make_theme_layout_reference_fixture();
        options.pfs_image = bytes(0x20000u, 0xA7u); // Must be replaced by Q17's real outer PFS.

        // The three project-owned payloads are deliberate placeholders. Q18
        // must replace them byte-for-byte, while retaining all special inputs.
        for (const auto& entry : options.entries) {
            if (entry.id == kEntryMetas || entry.id == kEntryNames || entry.id == kEntryDigests)
                continue;
            options.plaintext_payloads.push_back({entry.id,
                bytes(static_cast<std::size_t>(entry.data_size),
                      static_cast<std::uint8_t>((entry.id & 0xFFu) ^ 0x5Au))});
        }
        auto& general = *std::find_if(options.plaintext_payloads.begin(), options.plaintext_payloads.end(),
            [](const PkgBodyPayload& p) { return p.id == kEntryGeneralDigests; });
        put_be32(general.bytes, 28u, (1u << 1u) | (1u << 2u) | (1u << 3u) | (1u << 5u) | (1u << 6u));

        ps4theme::pkg::DigestInputs digest_inputs;
        // Deliberately poison caller-provided SFO digest values. Q22 must
        // ignore them and derive both values from the project's real SFO.
        digest_inputs.param_sfo_plain = bytes(0x4A4u, 0xEEu);
        digest_inputs.major_param_string = "CALLER_SUPPLIED_STALE_MAJOR_PARAM";

        std::vector<std::uint8_t> pkg;
        const auto report = build_finalize_verify_theme_pkg_candidate_from_real_project(
            root.string(), options, digest_inputs, pkg);
        require(report.source_preflight_passed, report.error.c_str());
        require(report.project_payloads_mapped && report.project_outer_pfs_mapped,
                "Q18 did not map real project payloads and outer PFS");
        require(report.project_sfo_digest_preflight_passed,
                "Q22 did not validate and derive digest inputs from project PARAM.SFO");
        require(!report.project_major_param_string.empty() &&
                report.project_major_param_string != "CALLER_SUPPLIED_STALE_MAJOR_PARAM",
                "Q22 reused caller-supplied stale MajorParam data");
        require(report.digest_checks_passed == 16u && report.digest_checks_failed == 0u &&
                report.digest_checks_skipped == 2u,
                "Q22 expected 16 PASS / 0 FAIL / 2 SKIP digest verification");
        require(report.candidate_pipeline_started && report.built && report.digests_finalized &&
                report.header_signature_finalized && report.digest_verification_passed &&
                report.header_signature_verification_passed,
                report.error.c_str());
        require(!pkg.empty() && pkg.size() == report.bytes_written,
                "final candidate size is inconsistent");

        const auto expected_sfo = read_bytes(root / "sce_sys/param.sfo");
        const auto expected_icon = read_bytes(root / "sce_sys/icon0.png");
        const auto expected_pic = read_bytes(root / "sce_sys/pic1.png");
        fs::path outer_path;
        for (const auto& item : fs::directory_iterator(root / "GP4")) {
            const std::string name = item.path().filename().string();
            if (name.size() >= 10u && name.compare(name.size() - 10u, 10u, "_outer.pfs") == 0) {
                if (!outer_path.empty()) throw std::runtime_error("multiple outer PFS files in project");
                outer_path = item.path();
            }
        }
        require(!outer_path.empty(), "project outer PFS file missing in test");
        const auto expected_outer = read_bytes(outer_path);
        require(extract_entry(pkg, kEntryParamSfo) == expected_sfo,
                "candidate PARAM.SFO is not byte-identical to project source");
        require(extract_entry(pkg, kEntryIcon0Png) == expected_icon,
                "candidate ICON0.PNG is not byte-identical to project source");
        require(extract_entry(pkg, kEntryPic1Png) == expected_pic,
                "candidate PIC1.PNG is not byte-identical to project source");

        const std::uint64_t pfs_offset = be64(pkg, 0x410u);
        const std::uint64_t pfs_size = be64(pkg, 0x418u);
        require(pfs_size == report.project_outer_pfs_bytes,
                "candidate PFS size differs from Q17 outer PFS size");
        require(pfs_offset <= pkg.size() && pfs_size <= pkg.size() - pfs_offset,
                "candidate PFS range is invalid");
        require(std::equal(expected_outer.begin(), expected_outer.end(), pkg.begin() +
                    static_cast<std::ptrdiff_t>(pfs_offset)),
                "candidate outer PFS bytes differ from project GP4 outer PFS");

        std::cout << "PASS Q15/Q14 source preflight remains mandatory\n"
                  << "PASS Q17 real PARAM.SFO, ICON0.PNG and PIC1.PNG replace placeholders\n"
                  << "PASS Q22 derives PARAM.SFO and MajorParam digest inputs from the project\n"
                  << "PASS Q22 ignores stale caller-supplied SFO digest inputs\n"
                  << "PASS Q17 encrypted outer PFS replaces fixture PFS in final candidate\n"
                  << "PASS caller-supplied special system-entry payloads remain in the pipeline\n"
                  << "PASS candidate digest and deterministic fPKG header stages verify\n"
                  << "PROJECT_PARAM_SFO_BYTES=" << report.project_param_sfo_bytes << "\n"
                  << "PROJECT_ICON0_BYTES=" << report.project_icon0_bytes << "\n"
                  << "PROJECT_PIC1_BYTES=" << report.project_pic1_bytes << "\n"
                  << "PROJECT_OUTER_PFS_BYTES=" << report.project_outer_pfs_bytes << "\n"
                  << "PROJECT_INNER_PFSC_BYTES=" << report.project_inner_pfsc_bytes << "\n"
                  << "CANDIDATE_BYTES=" << report.bytes_written << "\n"
                  << "DIGEST_CHECKS_PASSED=" << report.digest_checks_passed << "\n"
                  << "DIGEST_CHECKS_FAILED=" << report.digest_checks_failed << "\n"
                  << "DIGEST_CHECKS_SKIPPED=" << report.digest_checks_skipped << "\n";

        std::vector<std::uint8_t> blocked(64u, 0xCCu);
        const auto invalid = build_finalize_verify_theme_pkg_candidate_from_real_project(
            (root / "__missing_q18_project__").string(), options, digest_inputs, blocked);
        require(!invalid.source_preflight_passed && !invalid.candidate_pipeline_started && blocked.empty(),
                "invalid project was not rejected atomically before candidate build");

        auto stale_reference_sizes = options;
        const auto icon_meta = std::find_if(stale_reference_sizes.entries.begin(), stale_reference_sizes.entries.end(),
            [](const PkgEntryInput& e) { return e.id == kEntryIcon0Png; });
        require(icon_meta != stale_reference_sizes.entries.end(), "fixture ICON0 metadata missing");
        --icon_meta->data_size; // Deliberately stale MIMI/reference size hint.
        blocked.assign(64u, 0xCCu);
        const auto resized = build_finalize_verify_theme_pkg_candidate_from_real_project(
            root.string(), stale_reference_sizes, digest_inputs, blocked);
        require(resized.source_preflight_passed && resized.candidate_pipeline_started &&
                resized.built && resized.digest_verification_passed && !blocked.empty(),
                "real-project path did not replace stale reference payload size hints");
        require(extract_entry(blocked, kEntryIcon0Png) == expected_icon,
                "real-project path did not preserve ICON0 bytes after metadata-size synchronization");

        const fs::path bad_sfo_root = root.parent_path() / ".ps4ts_q22_noncanonical_sfo_fixture";
        std::error_code cleanup_ec;
        fs::remove_all(bad_sfo_root, cleanup_ec);
        fs::copy(root, bad_sfo_root, fs::copy_options::recursive);
        auto malformed_sfo = read_bytes(bad_sfo_root / "sce_sys/param.sfo");
        require(!malformed_sfo.empty(), "Q22 negative fixture PARAM.SFO is empty");
        malformed_sfo.back() ^= 0x01u;
        {
            std::ofstream out(bad_sfo_root / "sce_sys/param.sfo", std::ios::binary | std::ios::trunc);
            if (!out) throw std::runtime_error("cannot write Q22 malformed SFO fixture");
            out.write(reinterpret_cast<const char*>(malformed_sfo.data()),
                      static_cast<std::streamsize>(malformed_sfo.size()));
            if (!out) throw std::runtime_error("cannot finish Q22 malformed SFO fixture");
        }
        blocked.assign(64u, 0xCCu);
        const auto bad_sfo = build_finalize_verify_theme_pkg_candidate_from_real_project(
            bad_sfo_root.string(), options, digest_inputs, blocked);
        require(bad_sfo.source_preflight_passed &&
                !bad_sfo.project_sfo_digest_preflight_passed &&
                !bad_sfo.candidate_pipeline_started && blocked.empty() &&
                bad_sfo.error.find("Q22 project PARAM.SFO digest preflight failed") != std::string::npos,
                "Q22 did not block a noncanonical project SFO before candidate build");
        fs::remove_all(bad_sfo_root, cleanup_ec);

        std::cout << "PASS invalid project is rejected before builder\n"
                  << "PASS stale MIMI reference size hints are synchronized to real project payload lengths\n"
                  << "PASS Q22 rejects noncanonical project PARAM.SFO before candidate builder\n"
                  << "NOTE=Special system-entry payloads remain caller-supplied fixtures; this is not a PS4 installation or Sony retail signature test\n"
                  << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
