#include "pkg_digest_engine.h"
#include "pkg_sfo_digest_input.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
std::vector<std::uint8_t> read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open: " + path);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    if (bytes.empty()) throw std::runtime_error("File is empty: " + path);
    return bytes;
}
void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}
ps4theme::pkg::DigestInputs make_inputs(const std::vector<std::uint8_t>& sfo) {
    ps4theme::pkg::DigestInputs inputs;
    ps4theme::pkg::ParamSfoDigestInfo info;
    std::string error;
    require(ps4theme::pkg::build_param_sfo_digest_inputs_from_plaintext(
                sfo.data(), sfo.size(), &inputs, &info, &error),
            "SFO preflight rejected input: " + error);
    require(info.serialized_matches_entry && info.serialized_size == sfo.size(),
            "SFO serialization is not byte-identical.");
    return inputs;
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 3, "Usage: q21 <candidate.pkg> <project sce_sys/param.sfo>");
        const auto pkg = read_file(argv[1]);
        const auto sfo = read_file(argv[2]);

        const auto inputs = make_inputs(sfo);
        const auto baseline = ps4theme::pkg::verify_pkg_digests(pkg.data(), pkg.size(), &inputs);
        require(baseline.structure_valid, "Baseline candidate structure invalid: " + baseline.error);
        require(baseline.all_performed_checks_passed(), "Baseline candidate has digest failures.");
        require(baseline.passed_count() == 16u && baseline.failed_count() == 0u && baseline.skipped_count() == 2u,
                "Baseline must produce 16 PASS, 0 FAIL, 2 SKIP.");
        std::cout << "PASS: baseline Q20 digest gate (16 PASS / 0 FAIL / 2 SKIP)\n";

        // Change CATEGORY from the known two-byte value "ac" to "gd" without
        // changing SFO layout. The parser must accept it, but PKG content digests
        // must reject the mismatched project's metadata.
        auto foreign_sfo = sfo;
        const std::uint8_t category_pattern[] = {'a', 'c', 0U};
        auto category = std::search(foreign_sfo.begin(), foreign_sfo.end(),
                                    std::begin(category_pattern), std::end(category_pattern));
        require(category != foreign_sfo.end(), "Could not locate CATEGORY value in source SFO.");
        *(category) = 'g';
        auto foreign_inputs = make_inputs(foreign_sfo);
        const auto foreign_report = ps4theme::pkg::verify_pkg_digests(
            pkg.data(), pkg.size(), &foreign_inputs);
        require(foreign_report.structure_valid, "Foreign-SFO test unexpectedly invalidated PKG structure.");
        require(foreign_report.failed_count() > 0u,
                "Candidate accepted a different valid SFO; expected digest rejection.");
        std::cout << "PASS: different valid project SFO is rejected by digest verification\n";

        // Flip one byte inside the PFS image while leaving its PKG layout intact.
        auto mutated_pkg = pkg;
        require(baseline.pfs_size > 0x200u && baseline.pfs_offset + 0x100u < mutated_pkg.size(),
                "PFS range is too small for the mutation test.");
        mutated_pkg[static_cast<std::size_t>(baseline.pfs_offset + 0x100u)] ^= 0x01U;
        const auto mutated_report = ps4theme::pkg::verify_pkg_digests(
            mutated_pkg.data(), mutated_pkg.size(), &inputs);
        require(mutated_report.structure_valid, "PFS mutation unexpectedly invalidated PKG structure.");
        require(mutated_report.failed_count() > 0u,
                "Candidate verifier did not detect a one-byte PFS mutation.");
        std::cout << "PASS: one-byte PFS mutation is detected\n";

        // A non-layout byte change at the end of the SFO must fail the strict
        // LibOrbisPkg byte-for-byte serialization preflight.
        auto malformed_sfo = sfo;
        malformed_sfo.back() ^= 0x01U;
        ps4theme::pkg::DigestInputs ignored_inputs;
        ps4theme::pkg::ParamSfoDigestInfo ignored_info;
        std::string error;
        const bool malformed_accepted = ps4theme::pkg::build_param_sfo_digest_inputs_from_plaintext(
            malformed_sfo.data(), malformed_sfo.size(), &ignored_inputs, &ignored_info, &error);
        require(!malformed_accepted, "SFO with noncanonical serialized bytes was accepted.");
        std::cout << "PASS: noncanonical SFO serialization is rejected\n";

        std::cout << "REGRESSION_CHECKS_PASSED=4 REGRESSION_CHECKS_FAILED=0\n";
        std::cout << "NOTE: RSA signature and encrypted-entry plaintext checks remain outside this test.\n";
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
