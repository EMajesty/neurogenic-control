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
    stale{},suppressed{},tx_overflow{},resets{},heartbeats{},feedback{},off{},
    state_syncs{},recovery_requests{},recovery_admitted{},recovery_coalesced{},
    input_dropped_for_recovery{},heartbeat_timeouts{}; };
enum class SessionPhase:uint8_t { disconnected,awaiting_hello,negotiating,
    awaiting_sync,connected,incompatible };
struct SessionConfig { bool push=true,rgb=true; uint32_t heartbeat_timeout_ms=1500; };
struct SessionState { SessionPhase phase=SessionPhase::disconnected;
    uint8_t minor{}; uint32_t capabilities{},generation{},epoch{}; bool push{},rgb{}; };
struct FeedbackSink { virtual ~FeedbackSink()=default;
    virtual void pixel(size_t,const RenderState&,uint32_t)=0;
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
    size_t pending_output() const noexcept { return count_; }
    bool recovery_pending() const noexcept { return recovery_pending_; }
    uint32_t input_boundary() const noexcept { return input_boundary_; }
    const SessionState& state()const noexcept{return state_;}
    const SessionStats& stats()const noexcept{return stats_;}
  private:
    bool queue(const Frame&) noexcept; bool snapshot() noexcept;
    void request_recovery() noexcept; void service_recovery() noexcept;
    void discard_pending_input() noexcept;
    bool accept_sequence(uint32_t) noexcept; void replace() noexcept;
    bool handle_led(const Frame&,uint32_t) noexcept;
    FeedbackSink* sink_; SessionConfig config_; SessionState state_{};
    SessionStats stats_{}; std::array<Frame,kTxCapacity> tx_{};
    Frame work_{};
    size_t head_{},tail_{},count_{}; uint32_t next_sequence_{1},last_host_sequence_{},last_rx_ms_{},epoch_{},input_boundary_{};
    std::array<uint8_t,9> baseline_{}; uint8_t pushes_{};
    bool capabilities_sent_{},host_sequence_valid_{},recovery_pending_{};
};

class InputPublisher {
  public:
    template<size_t Capacity>
    void synchronize(const ProductionSession& session, EventQueue<Capacity>& events) noexcept {
        if (boundary_ == session.input_boundary()) return;
        events.clear(); events.clear_overflow(); boundary_ = session.input_boundary();
    }
    template<size_t Capacity>
    size_t drain(ProductionSession& session, EventQueue<Capacity>& events, size_t budget) noexcept {
        synchronize(session, events); size_t count = 0; InputEvent event{};
        while (count < budget && events.pop(event)) {
            const auto before = session.input_boundary(); const bool published = session.publish(event); ++count;
            if (session.input_boundary() != before) { synchronize(session, events); break; }
            if (!published && (session.recovery_pending() ||
                session.state().phase != SessionPhase::connected)) {
                events.clear(); events.clear_overflow(); break;
            }
        }
        return count;
    }
    template<size_t Capacity>
    void recover(ProductionSession& session, EventQueue<Capacity>& events) noexcept {
        events.clear(); events.clear_overflow(); session.notify_input_overflow();
        boundary_ = session.input_boundary();
    }
  private: uint32_t boundary_{};
};

class RendererFeedback final:public FeedbackSink {
  public: explicit RendererFeedback(Renderer&r):renderer_(&r){}
    void pixel(size_t,const RenderState&,uint32_t)override;
    void encoder(size_t,const RenderState&,uint32_t)override;
    void all_off()override;
  private: Renderer*renderer_;
};

struct TransportStats { uint32_t connects{},disconnects{},rx_bytes{},tx_bytes{},
    rx_frames{},tx_frames{},rx_errors{},zero_write{},partial_writes{},epoch_drops{}; };
struct ByteTransport {
    virtual ~ByteTransport()=default;
    virtual bool connected() const noexcept=0;
    virtual size_t read(std::span<uint8_t>) noexcept=0;
    virtual size_t write_available() const noexcept=0;
    virtual size_t write(std::span<const uint8_t>) noexcept=0;
    virtual void flush() noexcept=0;
    virtual void clear_rx() noexcept=0;
    virtual void clear_tx() noexcept=0;
};
class BinaryTransport {
  public:
    static constexpr size_t kRxBudget=64,kTxBudget=64,kFrameBudget=4;
    BinaryTransport(ByteTransport&io,ProductionSession&session):io_(&io),session_(&session){}
    void service(uint32_t now_ms) noexcept;
    void reset() noexcept;
    const TransportStats& stats()const noexcept{return stats_;}
    bool transmitting()const noexcept{return active_;}
  private:
    void apply_epoch(bool preserve_rx) noexcept;
    ByteTransport*io_; ProductionSession*session_; FrameDecoder decoder_{};
    Frame frame_{}; EncodedFrame encoded_{}; size_t offset_{}; uint32_t epoch_{};
    bool online_{},active_{}; TransportStats stats_{};
};
} // namespace ng::protocol
