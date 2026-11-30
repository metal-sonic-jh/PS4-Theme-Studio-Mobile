#include "pkg_digest_engine.h"
#include "pkg_sfo_digest_input.h"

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
}
int main(int argc, char** argv) {
    try {
        require(argc == 3, "Usage: q20 <candidate.pkg> <project sce_sys/param.sfo>");
        const auto pkg = read_file(argv[1]);
        const auto sfo = read_file(argv[2]);
        ps4theme::pkg::DigestInputs inputs;
        ps4theme::pkg::ParamSfoDigestInfo info;
        std::string error;
        require(ps4theme::pkg::build_param_sfo_digest_inputs_from_plaintext(
                    sfo.data(), sfo.size(), &inputs, &info, &error),
                "Project PARAM.SFO preflight failed: " + error);
        require(info.serialized_matches_entry && info.serialized_size == sfo.size(),
                "Source PARAM.SFO serialization is not byte-identical.");
        std::cout << "PASS: project plaintext PARAM.SFO parses and reserializes byte-for-byte\n";
        std::cout << "PARAM_SFO_BYTES=" << info.serialized_size << "\n";
        std::cout << "MAJOR_PARAM=" << info.major_param_string << "\n";

        const auto report = ps4theme::pkg::verify_pkg_digests(pkg.data(), pkg.size(), &inputs);
        require(report.structure_valid, "PKG digest verifier rejected structure: " + report.error);
        for (const auto& check : report.checks) {
            if (check.performed && check.passed) std::cout << "PASS: " << check.name << "\n";
            else if (check.performed) std::cout << "FAIL: " << check.name << " — " << check.detail << "\n";
            else std::cout << "SKIP: " << check.name << " (" << check.detail << ")\n";
        }
        require(report.all_performed_checks_passed(), "One or more performed digest checks failed.");
        require(report.passed_count() == 16u, "Expected 16 passed checks after supplying plaintext SFO inputs.");
        require(report.failed_count() == 0u, "Digest verifier reported failures.");
        require(report.skipped_count() == 2u, "Expected only RSA signature and encrypted-entry plaintext checks to remain skipped.");
        require(inputs.major_param_string == "ATTRIBUTE0x00000000CATEGORYacFORMATobsPUBTOOLVER0x03380000",
                "MajorParam string differs from the validated Metal Sonic project value.");
        std::cout << "DIGEST_CHECKS_PASSED=" << report.passed_count()
                  << " DIGEST_CHECKS_FAILED=" << report.failed_count()
                  << " DIGEST_CHECKS_SKIPPED=" << report.skipped_count() << "\n";
        std::cout << "PASS: ParamDigest, MajorParamDigest and ContentDigest verified from project source SFO\n";
        std::cout << "RESULT=PASS\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << "\n";
        return 1;
    }
}
