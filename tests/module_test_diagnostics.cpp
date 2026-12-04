#include "diagnostics.hpp"
#include <array>
#include <cassert>
#include <cstddef>

using namespace module_test;

int main() {
    for (uint16_t value : {uint16_t(0), uint16_t(1), uint16_t(32), uint16_t(4095)}) {
        std::array<uint16_t, 24> channels{};
        channels[0] = value;
        auto bytes = serialize_tlc(channels);
        for (std::size_t i = 0; i < bytes.size(); ++i) {
            uint8_t expected = 0;
            if (value) {
                for (uint8_t b = 0; b < 12; ++b) {
                    std::size_t position = 276 + b;
                    if ((value >> (11 - b)) & 1u && position / 8 == i)
                        expected |= uint8_t(0x80u >> (position % 8));
                }
            }
            assert(bytes[i] == expected);
        }
    }
    for (uint8_t channel = 0; channel < 24; ++channel) {
        std::array<uint16_t, 24> channels{};
        channels[channel] = 1;
        auto bytes = serialize_tlc(channels);
        const std::size_t position = (23 - channel) * 12 + 11;
        assert(bytes[position / 8] == (uint8_t(0x80u) >> (position % 8)));
        for (std::size_t i = 0; i < bytes.size(); ++i)
            if (i != position / 8) assert(bytes[i] == 0);
    }
    const std::array<std::array<uint8_t, 3>, 8> expected = {{{9,10,11},{12,13,14},{6,7,8},{15,16,17},{3,4,5},{18,19,20},{2,1,0},{23,22,21}}};
    assert(kEncoderTlcRgb == expected);
    assert((kPushBit == std::array<uint8_t, 8>{{5,3,4,2,7,0,6,1}}));
    const std::array<std::array<uint8_t, 2>, 8> quadrature = {
        std::array<uint8_t, 2>{21, 20}, std::array<uint8_t, 2>{19, 18},
        std::array<uint8_t, 2>{22, 23}, std::array<uint8_t, 2>{16, 17},
        std::array<uint8_t, 2>{13, 12}, std::array<uint8_t, 2>{11, 10},
        std::array<uint8_t, 2>{14, 15}, std::array<uint8_t, 2>{8, 9}};
    assert(kQuadratureBit == quadrature);
    assert(clamp_diagnostic(4095) == 256);
}
