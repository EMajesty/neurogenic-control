#include "hardware/adc.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"
#include "pico/stdlib.h"
#include "sk6812.pio.h"
#include "diagnostics.hpp"
#include <array>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace {
constexpr uint CLK = 2, LOAD = 3, DATA = 4, RGB_IN = 5;
constexpr uint TLC_DATA = 7, TLC_LATCH = 8, TLC_BLANK = 9, ADC_PIN = 26;
enum class Profile { one, two, nav, pads, encoders };
Profile profile = Profile::one;
PIO pio = pio0;
uint sm = 0, offset = 0;
bool pio_ready = false, stream = false, monitor = false;
uint32_t last_scan = 0;
uint64_t next_scan_us = 0, next_report_us = 0;

const char *name() {
    switch (profile) {
    case Profile::one: return "buttons-1x8";
    case Profile::two: return "buttons-2x5";
    case Profile::nav: return "nav";
    case Profile::pads: return "pads";
    case Profile::encoders: return "encoders";
    }
    return "?";
}
uint chain_bits() { return profile == Profile::two || profile == Profile::pads ? 16 : profile == Profile::encoders ? 24 : 8; }
uint pixel_count() { return profile == Profile::one ? 8 : profile == Profile::two ? 10 : profile == Profile::nav ? 6 : 0; }

uint32_t scan() {
    gpio_put(CLK, 0); gpio_put(LOAD, 0); sleep_us(2); gpio_put(LOAD, 1); sleep_us(2);
    uint32_t value = 0;
    for (uint i = 0; i < chain_bits(); ++i) {
        if (i) { gpio_put(CLK, 1); sleep_us(1); gpio_put(CLK, 0); sleep_us(1); }
        value |= gpio_get(DATA) << i;
    }
    return value;
}
void print_encoder_changes(uint32_t old_value, uint32_t value) {
    for (uint8_t e = 0; e < 8; ++e) {
        uint8_t push = module_test::kPushBit[e];
        if (((old_value ^ value) >> push) & 1u)
            printf("CHANGE P%u push=%s raw=%u\r\n", e + 1,
                   (value >> push) & 1u ? "pressed" : "released", (value >> push) & 1u);
        for (uint8_t axis = 0; axis < 2; ++axis) {
            uint8_t bit = module_test::kQuadratureBit[e][axis];
            if (((old_value ^ value) >> bit) & 1u)
                printf("CHANGE P%u %c=%u raw=%u\r\n", e + 1, axis ? 'B' : 'A',
                       ((value >> bit) & 1u) ? 0 : 1, (value >> bit) & 1u);
        }
    }
}
void print_scan() {
    uint32_t value = scan();
    printf("SCAN profile=%s bits=%u raw=0x%06lx\r\n  bits(first-Q7-first) ", name(), chain_bits(), static_cast<unsigned long>(value));
    for (uint i = 0; i < chain_bits(); ++i) printf("%u", (value >> i) & 1u);
    puts("");
    if (profile == Profile::encoders) {
        for (uint e = 0; e < 8; ++e)
            printf("  P%u push=%s A=%u B=%u\r\n", e + 1,
                   (value >> module_test::kPushBit[e]) & 1u ? "pressed" : "released",
                   !(value >> module_test::kQuadratureBit[e][0] & 1u),
                   !(value >> module_test::kQuadratureBit[e][1] & 1u));
    }
}
void setup_rgb() {
    if (pio_ready) return;
    offset = pio_add_program(pio, &sk6812_program);
    sm = pio_claim_unused_sm(pio, true);
    auto c = sk6812_program_get_default_config(offset);
    sm_config_set_sideset_pins(&c, RGB_IN);
    sm_config_set_out_shift(&c, false, true, 24);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv(&c, 15.625f);
    pio_gpio_init(pio, RGB_IN);
    pio_sm_set_consecutive_pindirs(pio, sm, RGB_IN, 1, true);
    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);
    pio_ready = true;
}
void rgb_send(uint8_t r, uint8_t g, uint8_t b) {
    if (!pixel_count()) { puts("ERR profile-has-no-rgb-chain"); return; }
    setup_rgb();
    for (uint i = 0; i < pixel_count(); ++i)
        pio_sm_put_blocking(pio, sm, (uint32_t(g) << 24) | (uint32_t(r) << 16) | (uint32_t(b) << 8));
    sleep_us(100);
    printf("OK rgb pixels=%u rgb=%u,%u,%u\r\n", pixel_count(), r, g, b);
}
void tlc_transfer(const std::array<uint16_t, 24> &channels) {
    if (profile != Profile::encoders) { puts("ERR profile-has-no-tlc"); return; }
    auto bytes = module_test::serialize_tlc(channels);
    gpio_put(TLC_BLANK, 1);
    gpio_put(LOAD, 1); gpio_put(CLK, 0); gpio_put(TLC_LATCH, 0);
    for (uint8_t byte : bytes)
        for (int bit = 7; bit >= 0; --bit) {
            gpio_put(TLC_DATA, (byte >> bit) & 1u);
            gpio_put(CLK, 1); busy_wait_us_32(2); gpio_put(CLK, 0); busy_wait_us_32(2);
        }
    gpio_put(TLC_DATA, 0); gpio_put(CLK, 0);
    gpio_put(TLC_LATCH, 1); busy_wait_us_32(2); gpio_put(TLC_LATCH, 0);
    gpio_put(TLC_BLANK, 0);
}
void tlc_send(uint8_t channel, uint32_t value) {
    if (channel >= 24) { puts("ERR channel-range-0..23"); return; }
    auto channels = std::array<uint16_t, 24>{};
    channels[channel] = module_test::clamp_diagnostic(value);
    tlc_transfer(channels);
    printf("OK tlc channel=%u value=%u ceiling=%u\r\n", channel, channels[channel], module_test::kDiagnosticCeiling);
}
void tlc_encoder(uint32_t encoder, uint32_t r, uint32_t g, uint32_t b) {
    if (encoder < 1 || encoder > 8) { puts("ERR encoder-range-1..8"); return; }
    auto channels = std::array<uint16_t, 24>{};
    auto map = module_test::kEncoderTlcRgb[encoder - 1];
    channels[map[0]] = module_test::clamp_diagnostic(r);
    channels[map[1]] = module_test::clamp_diagnostic(g);
    channels[map[2]] = module_test::clamp_diagnostic(b);
    tlc_transfer(channels);
    printf("OK tlc encoder=P%u rgb=%u,%u,%u\r\n", encoder, channels[map[0]], channels[map[1]], channels[map[2]]);
}
void tlc_primary(uint8_t colour) {
    auto channels = std::array<uint16_t, 24>{};
    for (auto map : module_test::kEncoderTlcRgb) channels[map[colour]] = module_test::kDiagnosticCeiling;
    tlc_transfer(channels);
    puts(colour == 0 ? "OK tlc red" : colour == 1 ? "OK tlc green" : "OK tlc blue");
}
void tlc_walk() {
    auto channels = std::array<uint16_t, 24>{};
    for (uint8_t i = 0; i < 24; ++i) {
        channels.fill(0); channels[i] = module_test::kDiagnosticCeiling; tlc_transfer(channels);
        const char *owner = "aux"; const char *colour = "?";
        for (uint8_t e = 0; e < 8; ++e)
            for (uint8_t c = 0; c < 3; ++c)
                if (module_test::kEncoderTlcRgb[e][c] == i) {
                    owner = e == 0 ? "P1" : e == 1 ? "P2" : e == 2 ? "P3" : e == 3 ? "P4" :
                            e == 4 ? "P5" : e == 5 ? "P6" : e == 6 ? "P7" : "P8";
                    colour = c == 0 ? "red" : c == 1 ? "green" : "blue";
                }
        printf("TLC WALK channel=%u %s %s\r\n", i, owner, colour); sleep_ms(150);
    }
    channels.fill(0); tlc_transfer(channels);
    puts("OK tlc walk complete");
}
void help() {
    puts("Commands: profile 1x8|2x5|nav|pads|encoders, scan, stream on|off,");
    puts("  rgb off|red|green|blue, tlc off|channel CHANNEL VALUE|encoder ENCODER RED GREEN BLUE|");
    puts("  tlc red|green|blue|walk, monitor on|off, adc, pins, help");
}
void command(char *line) {
    for (char *p = line; *p; ++p) *p = static_cast<char>(tolower(*p));
    if (!strcmp(line, "help")) return help();
    if (!strcmp(line, "pins")) { puts("GP2=CLK GP3=LOAD GP4=DATA GP5=RGB_IN GP7=TLC_DATA GP8=TLC_LATCH GP9=TLC_BLANK GP26=ANALOG"); return; }
    if (!strcmp(line, "scan")) return print_scan();
    if (!strcmp(line, "adc")) { adc_select_input(0); printf("ADC GP26 raw=%u\r\n", adc_read()); return; }
    if (!strcmp(line, "stream on")) { stream = true; puts("OK stream on"); return; }
    if (!strcmp(line, "stream off")) { stream = false; puts("OK stream off"); return; }
    if (!strcmp(line, "monitor on")) { monitor = true; puts("OK monitor on"); return; }
    if (!strcmp(line, "monitor off")) { monitor = false; puts("OK monitor off"); return; }
    if (!strncmp(line, "profile ", 8)) {
        const char *p = line + 8;
        if (!strcmp(p, "1x8")) profile = Profile::one;
        else if (!strcmp(p, "2x5")) profile = Profile::two;
        else if (!strcmp(p, "nav")) profile = Profile::nav;
        else if (!strcmp(p, "pads")) profile = Profile::pads;
        else if (!strcmp(p, "encoders")) profile = Profile::encoders;
        else { puts("ERR unknown-profile"); return; }
        printf("OK profile=%s bits=%u pixels=%u\r\n", name(), chain_bits(), pixel_count()); return;
    }
    if (!strcmp(line, "rgb off")) return rgb_send(0, 0, 0);
    if (!strcmp(line, "rgb red")) return rgb_send(8, 0, 0);
    if (!strcmp(line, "rgb green")) return rgb_send(0, 8, 0);
    if (!strcmp(line, "rgb blue")) return rgb_send(0, 0, 8);
    if (!strcmp(line, "tlc off")) { std::array<uint16_t, 24> c{}; tlc_transfer(c); puts("OK tlc off"); return; }
    unsigned a = 0, b = 0, c = 0, d = 0;
    if (sscanf(line, "tlc channel %u %u", &a, &b) == 2) return tlc_send(a, b);
    if (sscanf(line, "tlc encoder %u %u %u %u", &a, &b, &c, &d) == 4) return tlc_encoder(a, b, c, d);
    if (!strcmp(line, "tlc red")) return tlc_primary(0);
    if (!strcmp(line, "tlc green")) return tlc_primary(1);
    if (!strcmp(line, "tlc blue")) return tlc_primary(2);
    if (!strcmp(line, "tlc walk")) return tlc_walk();
    puts("ERR unknown-command");
}
}

int main() {
    stdio_init_all();
    gpio_init(CLK); gpio_set_dir(CLK, GPIO_OUT); gpio_put(CLK, 0);
    gpio_init(LOAD); gpio_set_dir(LOAD, GPIO_OUT); gpio_put(LOAD, 1);
    gpio_init(DATA); gpio_set_dir(DATA, GPIO_IN); gpio_pull_up(DATA);
    gpio_init(RGB_IN); gpio_set_dir(RGB_IN, GPIO_OUT); gpio_put(RGB_IN, 0);
    for (uint p : {TLC_DATA, TLC_LATCH, TLC_BLANK}) { gpio_init(p); gpio_set_dir(p, GPIO_OUT); gpio_put(p, p == TLC_BLANK); }
    adc_init(); adc_gpio_init(ADC_PIN);
    sleep_ms(500); puts("NEUROGENIC MODULE TEST v1; outputs disabled; type help");
    char line[64]{}; size_t n = 0;
    next_scan_us = time_us_64(); next_report_us = next_scan_us;
    while (true) {
        int c = getchar_timeout_us(1000);
        if (c >= 0) {
            if (c == '\r' || c == '\n') { if (n) { line[n] = 0; command(line); n = 0; } }
            else if (n + 1 < sizeof(line)) line[n++] = static_cast<char>(c);
        }
        auto now = time_us_64();
        if (now >= next_scan_us) {
            uint32_t value = scan();
            if (profile == Profile::encoders && monitor && value != last_scan)
                print_encoder_changes(last_scan, value);
            last_scan = value;
            next_scan_us = now + 500;
        }
        if ((stream || monitor) && now >= next_report_us) { if (stream) print_scan(); next_report_us = now + 100000; }
    }
}
