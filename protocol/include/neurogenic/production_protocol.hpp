#pragma once
#include "controller_v2_wire.h"
#include "neurogenic/core.hpp"
#include "neurogenic/rendering.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace ng::protocol {
inline constexpr size_t kMaximumPayload = 256, kMaximumFrame = 268;
enum class Message : uint8_t { hello=1, hello_reply, capabilities, button,
    encoder, analog, led, context, state_sync, heartbeat, error, reset,
    inventory, input_state, led_render, diagnostic };
struct Frame { Message type{}; uint32_t sequence{}; uint16_t size{};
    std::array<uint8_t,kMaximumPayload> payload{}; };
struct EncodedFrame { uint16_t size{}; std::array<uint8_t,kMaximumFrame> bytes{}; };
enum class DecodeError : uint8_t { none, incomplete, magic, major, length, crc, overflow };
uint16_t crc16(std::span<const uint8_t>) noexcept;
bool encode(const Frame &, EncodedFrame &) noexcept;

class FrameDecoder {
  public:
    void push(std::span<const uint8_t>) noexcept;
    bool pop(Frame &, DecodeError &) noexcept;
    void reset() noexcept { size_=0; }
    uint32_t invalid() const noexcept { return invalid_; }
    uint32_t overflow() const noexcept { return overflow_; }
  private:
    std::array<uint8_t,kMaximumFrame*2> bytes_{};
    size_t size_{}; uint32_t invalid_{},overflow_{};
};

struct PhysicalInputMap {
    static uint16_t contextual_push(uint16_t physical) noexcept;
    static uint16_t data_push(uint16_t physical) noexcept;
    static uint16_t contextual_encoder(uint16_t physical) noexcept;
};

struct SessionStats { uint32_t received{},sent{},invalid{},duplicates{},gaps{},
    stale{},suppressed{},tx_overflow{},resets{},heartbeats{},feedback{},off{}; };
enum class SessionPhase:uint8_t { disconnected,awaiting_hello,negotiating,
    awaiting_sync,connected,incompatible };
struct SessionConfig { bool push=true,rgb=true; uint32_t heartbeat_timeout_ms=1500; };
struct SessionState { SessionPhase phase=SessionPhase::disconnected;
    uint8_t minor{}; uint32_t capabilities{},generation{}; bool push{},rgb{}; };
struct FeedbackSink { virtual ~FeedbackSink()=default;
    virtual void encoder(size_t,const RenderState&,uint32_t)=0;
    virtual void all_off()=0; };

class ProductionSession {
  public:
    static constexpr size_t kTxCapacity=32;
    explicit ProductionSession(FeedbackSink&,SessionConfig={});
    void connect(uint32_t now_ms=0) noexcept;
    void disconnect() noexcept;
    bool receive(const Frame&,uint32_t now_ms) noexcept;
    bool publish(const InputEvent&) noexcept;
    void set_button(uint16_t wire_id,bool pressed) noexcept;
    void notify_input_overflow() noexcept;
    void tick(uint32_t now_ms) noexcept;
    bool pop_output(Frame&) noexcept;
    const SessionState& state()const noexcept{return state_;}
    const SessionStats& stats()const noexcept{return stats_;}
  private:
    bool queue(Frame) noexcept; bool snapshot() noexcept;
    bool accept_sequence(uint32_t) noexcept; void replace() noexcept;
    bool handle_led(const Frame&,uint32_t) noexcept;
    FeedbackSink* sink_; SessionConfig config_; SessionState state_{};
    SessionStats stats_{}; std::array<Frame,kTxCapacity> tx_{};
    size_t head_{},tail_{},count_{}; uint32_t next_sequence_{1},last_host_sequence_{},last_rx_ms_{};
    std::array<uint8_t,9> baseline_{}; uint8_t pushes_{}; bool capabilities_sent_{};
};

class RendererFeedback final:public FeedbackSink {
  public: explicit RendererFeedback(Renderer&r):renderer_(&r){}
    void encoder(size_t,const RenderState&,uint32_t)override;
    void all_off()override;
  private: Renderer*renderer_;
};
} // namespace ng::protocol
