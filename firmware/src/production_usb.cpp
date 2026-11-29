#include "production_usb.hpp"
#include "tusb.h"
namespace ng {
void TinyUsbCdc::init()noexcept{tud_init(0);}
void TinyUsbCdc::task()noexcept{tud_task();}
bool TinyUsbCdc::connected()const noexcept{return tud_mounted()&&tud_cdc_n_connected(0);}
size_t TinyUsbCdc::read(std::span<uint8_t> out)noexcept{return tud_cdc_n_read(0,out.data(),uint32_t(out.size()));}
size_t TinyUsbCdc::write_available()const noexcept{return tud_cdc_n_write_available(0);}
size_t TinyUsbCdc::write(std::span<const uint8_t> in)noexcept{return tud_cdc_n_write(0,in.data(),uint32_t(in.size()));}
void TinyUsbCdc::flush()noexcept{tud_cdc_n_write_flush(0);}
void TinyUsbCdc::clear_rx()noexcept{tud_cdc_n_read_flush(0);}
void TinyUsbCdc::clear_tx()noexcept{tud_cdc_n_write_clear(0);}
}
