#include "pkg_digest_engine.h"
#include "pkg_sfo_digest_input.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
using Bytes = std::vector<std::uint8_t>;

bool expect(bool condition, const std::string& label) {
    std::cout << (condition ? "PASS: " : "FAIL: ") << label << '\n';
    return condition;
}

Bytes read_file(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return {};
    return Bytes(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

bool check_passed(const ps4theme::pkg::PkgDigestReport& report, const std::string& name) {
    for (const auto& check : report.checks) {
        if (check.name == name) return check.performed && check.passed;
    }
    return false;
}

std::uint32_t read_be32(const Bytes& data, std::size_t offset) {
    return (static_cast<std::uint32_t>(data[offset]) << 24U) |
           (static_cast<std::uint32_t>(data[offset + 1U]) << 16U) |
           (static_cast<std::uint32_t>(data[offset + 2U]) << 8U) |
           static_cast<std::uint32_t>(data[offset + 3U]);
}

void write_be32(Bytes& data, std::size_t offset, std::uint32_t value) {
    data[offset] = static_cast<std::uint8_t>(value >> 24U);
    data[offset + 1U] = static_cast<std::uint8_t>(value >> 16U);
    data[offset + 2U] = static_cast<std::uint8_t>(value >> 8U);
    data[offset + 3U] = static_cast<std::uint8_t>(value);
}

bool check_failed(const ps4theme::pkg::PkgDigestReport& report, const std::string& name) {
    for (const auto& check : report.checks) {
        if (check.name == name) return check.performed && !check.passed;
    }
    return false;
}

void print_digest_checks(const ps4theme::pkg::PkgDigestReport& report) {
    for (const auto& check : report.checks) {
        std::cout << (check.performed ? (check.passed ? "[PASS] " : "[FAIL] ") : "[SKIP] ")
                  << check.name << " — " << check.detail << '\n';
    }
    std::cout << "DIGEST_CHECKS_PASSED=" << report.passed_count()
              << " DIGEST_CHECKS_FAILED=" << report.failed_count()
              << " DIGEST_CHECKS_SKIPPED=" << report.skipped_count() << '\n';
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "USAGE: pkg_sfo_digest_selftest <Metal_Sonic_Theme_NEW_PFS_DEBUG_TEST.pkg>\n";
        return 2;
    }

    const Bytes pkg = read_file(argv[1]);
    if (pkg.empty()) {
        std::cerr << "ERROR: unable to read reference PKG.\n";
        return 2;
    }

    bool ok = true;
    ps4theme::pkg::DigestInputs inputs;
    ps4theme::pkg::ParamSfoDigestInfo info;
    std::string error;
    const bool extracted = ps4theme::pkg::extract_param_sfo_digest_inputs(
        pkg.data(), pkg.size(), &inputs, &info, &error);
    if (!expect(extracted, extracted ? "PARAM_SFO extraction and LibOrbisPkg-compatible parse" : "PARAM_SFO extraction: " + error)) {
        std::cout << "RESULT=FAIL\n";
        return 1;
    }

    ok &= expect(info.entry_id == 0x1000U && (info.entry_flags1 & 0x80000000U) == 0U,
                 "PARAM_SFO entry 0x1000 is present and unencrypted");
    ok &= expect(info.entry_size == 1188U && info.serialized_size == 1188U,
                 "PARAM_SFO canonical serialized size is 1188 bytes");
    ok &= expect(info.serialized_matches_entry,
                 "LibOrbisPkg-compatible SFO serialization matches original entry byte-for-byte");
    ok &= expect(inputs.major_param_string ==
                 "ATTRIBUTE0x00000000CATEGORYacFORMATobsPUBTOOLVER0x03380000",
                 "CreateMajorParamString matches exact reference value");

    const std::string param_hash = ps4theme::pkg::sha256_hex(
        inputs.param_sfo_plain.data(), inputs.param_sfo_plain.size());
    const std::string major_hash = ps4theme::pkg::sha256_hex(
        reinterpret_cast<const std::uint8_t*>(inputs.major_param_string.data()),
        inputs.major_param_string.size());
    std::cout << "PARAM_SFO_SHA256=" << param_hash << '\n';
    std::cout << "MAJOR_PARAM_STRING=" << inputs.major_param_string << '\n';
    std::cout << "MAJOR_PARAM_SHA256=" << major_hash << '\n';

    ok &= expect(param_hash == "9c11cbc15487e9105b6e6add67837da53973f1be0593fd5d0d5262fcd317fb6b",
                 "PARAM_SFO SHA-256 matches independent reference value");
    ok &= expect(major_hash == "7b3921d69745d088bfd68c48f76b5a8fd6a01ded34dcb93caff2fdf42442a7a7",
                 "Major-param SHA-256 matches independent reference value");

    const ps4theme::pkg::PkgDigestReport report = ps4theme::pkg::verify_pkg_digests(
        pkg.data(), pkg.size(), &inputs);
    if (!report.structure_valid) {
        std::cerr << "ERROR: PKG digest verifier rejected reference: " << report.error << '\n';
        return 1;
    }
    print_digest_checks(report);
    ok &= expect(report.all_performed_checks_passed(), "all performed PKG digest checks pass with extracted SFO inputs");
    ok &= expect(report.failed_count() == 0U, "zero digest mismatches in reference PKG");
    ok &= expect(check_passed(report, "General param.sfo digest"), "GENERAL_DIGESTS ParamDigest matches");
    ok &= expect(check_passed(report, "General major-param digest"), "GENERAL_DIGESTS MajorParamDigest matches");
    ok &= expect(check_passed(report, "General content digest"), "GENERAL_DIGESTS ContentDigest matches");
    ok &= expect(report.passed_count() == 16U && report.skipped_count() == 2U,
                 "16 digest checks pass and only RSA signature / encrypted plaintext checks remain skipped");

    ps4theme::pkg::DigestInputs bad_param = inputs;
    if (!bad_param.param_sfo_plain.empty()) bad_param.param_sfo_plain.back() ^= 0x01U;
    const auto bad_param_report = ps4theme::pkg::verify_pkg_digests(pkg.data(), pkg.size(), &bad_param);
    ok &= expect(check_failed(bad_param_report, "General param.sfo digest"),
                 "tampered serialized PARAM_SFO input is detected");

    ps4theme::pkg::DigestInputs bad_major = inputs;
    bad_major.major_param_string.push_back('X');
    const auto bad_major_report = ps4theme::pkg::verify_pkg_digests(pkg.data(), pkg.size(), &bad_major);
    ok &= expect(check_failed(bad_major_report, "General major-param digest"),
                 "tampered major-param string is detected");
    ok &= expect(check_failed(bad_major_report, "General content digest"),
                 "content digest mismatch follows major-param mutation");

    ps4theme::pkg::DigestInputs unused;
    ps4theme::pkg::ParamSfoDigestInfo unused_info;
    std::string unused_error;
    const bool bad_null = ps4theme::pkg::extract_param_sfo_digest_inputs(
        nullptr, 0U, &unused, &unused_info, &unused_error);
    ok &= expect(!bad_null, "null PKG input is rejected safely");

    Bytes encrypted_sfo = pkg;
    const std::uint32_t meta_offset = read_be32(pkg, 0x18U);
    const std::uint32_t meta_count = read_be32(pkg, 0x10U);
    bool meta_found = false;
    for (std::uint32_t i = 0; i < meta_count; ++i) {
        const std::size_t record = static_cast<std::size_t>(meta_offset) + static_cast<std::size_t>(i) * 0x20U;
        if (read_be32(encrypted_sfo, record) == 0x1000U) {
            write_be32(encrypted_sfo, record + 8U, read_be32(encrypted_sfo, record + 8U) | 0x80000000U);
            meta_found = true;
            break;
        }
    }
    std::string encrypted_error;
    const bool encrypted_accepted = meta_found && ps4theme::pkg::extract_param_sfo_digest_inputs(
        encrypted_sfo.data(), encrypted_sfo.size(), &unused, &unused_info, &encrypted_error);
    ok &= expect(meta_found && !encrypted_accepted && encrypted_error.find("encrypted") != std::string::npos,
                 "encrypted PARAM_SFO entry is rejected explicitly");

    Bytes malformed_sfo = pkg;
    malformed_sfo[info.entry_offset] ^= 0xFFU;
    std::string malformed_error;
    const bool malformed_accepted = ps4theme::pkg::extract_param_sfo_digest_inputs(
        malformed_sfo.data(), malformed_sfo.size(), &unused, &unused_info, &malformed_error);
    ok &= expect(!malformed_accepted && malformed_error.find("magic") != std::string::npos,
                 "malformed SFO magic is rejected safely");

    Bytes duplicate_sfo = pkg;
    bool duplicate_created = false;
    for (std::uint32_t i = 0; i < meta_count; ++i) {
        const std::size_t record = static_cast<std::size_t>(meta_offset) + static_cast<std::size_t>(i) * 0x20U;
        if (read_be32(duplicate_sfo, record) != 0x1000U) {
            write_be32(duplicate_sfo, record, 0x1000U);
            duplicate_created = true;
            break;
        }
    }
    std::string duplicate_error;
    const bool duplicate_accepted = duplicate_created && ps4theme::pkg::extract_param_sfo_digest_inputs(
        duplicate_sfo.data(), duplicate_sfo.size(), &unused, &unused_info, &duplicate_error);
    ok &= expect(duplicate_created && !duplicate_accepted && duplicate_error.find("duplicate") != std::string::npos,
                 "duplicate PARAM_SFO metadata entry is rejected safely");

    std::cout << "RESULT=" << (ok ? "PASS" : "FAIL") << '\n';
    return ok ? 0 : 1;
}
