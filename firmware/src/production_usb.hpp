#pragma once
#include "neurogenic/production_protocol.hpp"
namespace ng {
class TinyUsbCdc final:public protocol::ByteTransport {
 public:
  void init() noexcept;
  void task() noexcept;
  bool connected()const noexcept override;
  size_t read(std::span<uint8_t>)noexcept override;
  size_t write_available()const noexcept override;
  size_t write(std::span<const uint8_t>)noexcept override;
  void flush()noexcept override;
  void clear_rx()noexcept override;
  void clear_tx()noexcept override;
};
}
