#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace module_test {
inline constexpr uint16_t kDiagnosticCeiling = 256;
inline constexpr std::array<std::array<uint8_t, 3>, 8> kEncoderTlcRgb = {{
    {{9, 10, 11}}, {{12, 13, 14}}, {{6, 7, 8}}, {{15, 16, 17}},
    {{3, 4, 5}}, {{18, 19, 20}}, {{2, 1, 0}}, {{23, 22, 21}}
}};
inline constexpr std::array<uint8_t, 8> kPushBit = {{5, 3, 4, 2, 7, 0, 6, 1}};
inline constexpr std::array<std::array<uint8_t, 2>, 8> kQuadratureBit = {{
    {{21, 20}}, {{19, 18}}, {{22, 23}}, {{16, 17}},
    {{13, 12}}, {{11, 10}}, {{14, 15}}, {{8, 9}}
}};

inline uint16_t clamp_diagnostic(uint32_t value) {
    return value > kDiagnosticCeiling ? kDiagnosticCeiling : uint16_t(value);
}

inline std::array<uint8_t, 36> serialize_tlc(const std::array<uint16_t, 24> &v) {
    std::array<uint8_t, 36> out{};
    size_t bit = 0;
    for (int channel = 23; channel >= 0; --channel)
        for (int b = 11; b >= 0; --b) {
            if (v[channel] & (uint16_t(1) << b))
                out[bit / 8] |= uint8_t(0x80u >> (bit % 8));
            ++bit;
        }
    return out;
}
}
