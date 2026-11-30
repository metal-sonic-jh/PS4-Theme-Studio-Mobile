#include "pkg_sfo_digest_input.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {
using Bytes = std::vector<std::uint8_t>;

void put16(Bytes& out, std::size_t at, std::uint16_t value) {
    out.at(at) = static_cast<std::uint8_t>(value & 0xffU);
    out.at(at + 1U) = static_cast<std::uint8_t>((value >> 8U) & 0xffU);
}
void put32(Bytes& out, std::size_t at, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        out.at(at + i) = static_cast<std::uint8_t>((value >> (i * 8U)) & 0xffU);
}

Bytes make_sfo() {
    const std::string content_id = "UP0001-CUSA12345_00-TEST000000000000";
    const std::string title_id = "CUSA12345";
    const std::string content_key = "CONTENT_ID";
    const std::string title_key = "TITLE_ID";
    const std::size_t key_table = 0x14U + 2U * 0x10U;
    const std::size_t key_bytes = content_key.size() + 1U + title_key.size() + 1U;
    const std::size_t data_table = (key_table + key_bytes + 3U) & ~std::size_t(3U);
    const std::size_t content_len = content_id.size() + 1U;
    const std::size_t title_len = title_id.size() + 1U;
    Bytes out(data_table + content_len + title_len, 0U);

    out[0] = 0x00U; out[1] = 'P'; out[2] = 'S'; out[3] = 'F';
    put32(out, 4U, 0x00000101U);
    put32(out, 8U, static_cast<std::uint32_t>(key_table));
    put32(out, 12U, static_cast<std::uint32_t>(data_table));
    put32(out, 16U, 2U);

    // Index 0: CONTENT_ID
    put16(out, 0x14U, 0U);
    put16(out, 0x16U, 0x0204U);
    put32(out, 0x18U, static_cast<std::uint32_t>(content_len));
    put32(out, 0x1cU, static_cast<std::uint32_t>(content_len));
    put32(out, 0x20U, 0U);
    // Index 1: TITLE_ID
    put16(out, 0x24U, static_cast<std::uint16_t>(content_key.size() + 1U));
    put16(out, 0x26U, 0x0204U);
    put32(out, 0x28U, static_cast<std::uint32_t>(title_len));
    put32(out, 0x2cU, static_cast<std::uint32_t>(title_len));
    put32(out, 0x30U, static_cast<std::uint32_t>(content_len));

    std::size_t at = key_table;
    for (char c : content_key) out[at++] = static_cast<std::uint8_t>(c);
    out[at++] = 0U;
    for (char c : title_key) out[at++] = static_cast<std::uint8_t>(c);
    out[at++] = 0U;

    at = data_table;
    for (char c : content_id) out[at++] = static_cast<std::uint8_t>(c);
    out[at++] = 0U;
    for (char c : title_id) out[at++] = static_cast<std::uint8_t>(c);
    out[at++] = 0U;
    return out;
}

bool check(bool condition, const char* label) {
    std::cout << (condition ? "PASS " : "FAIL ") << label << '\n';
    return condition;
}
} // namespace

int main() {
    const Bytes sfo = make_sfo();
    std::string content_id;
    std::string title_id;
    std::string error;
    bool ok = true;
    ok &= check(ps4theme::pkg::read_param_sfo_string_field(
        sfo.data(), sfo.size(), "CONTENT_ID", &content_id, &error),
        "CONTENT_ID is read from the actual PSF string table");
    ok &= check(content_id == "UP0001-CUSA12345_00-TEST000000000000",
        "CONTENT_ID value is preserved byte-for-byte");
    ok &= check(ps4theme::pkg::read_param_sfo_string_field(
        sfo.data(), sfo.size(), "TITLE_ID", &title_id, &error),
        "TITLE_ID is read from the actual PSF string table");
    ok &= check(title_id == "CUSA12345" && content_id.substr(7U, 9U) == title_id,
        "TITLE_ID matches the embedded Content ID title fragment");
    std::string missing;
    ok &= check(!ps4theme::pkg::read_param_sfo_string_field(
        sfo.data(), sfo.size(), "MISSING", &missing, &error),
        "missing SFO identity field is rejected");
    Bytes broken = sfo;
    broken[0] = 0xffU;
    ok &= check(!ps4theme::pkg::read_param_sfo_string_field(
        broken.data(), broken.size(), "CONTENT_ID", &missing, &error),
        "invalid PSF magic is rejected");
    std::cout << (ok ? "RESULT=PASS" : "RESULT=FAIL") << '\n';
    return ok ? 0 : 1;
}
