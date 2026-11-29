#include "hardware_manifest.hpp"
#include "harness_config.hpp"
#include "production_mapping.hpp"
#include "neurogenic/production_protocol.hpp"
#include "pico/stdlib.h"
#include "pico_gpio.hpp"
#include "pico_illumination.hpp"
#include "production_usb.hpp"

using namespace ng;
namespace {
std::array<ButtonConfig,kMaxInputs> production_buttons(){
 std::array<ButtonConfig,kMaxInputs> out{};size_t n=0;
 for(const auto&m:mapping::baseline_buttons)out[n++]={m.wire,m.port,m.bit,m.active_high,true};
 for(const auto&m:mapping::optional_pushes)out[n++]={m.wire,m.port,m.bit,m.active_high,true};
 return out;
}
std::array<EncoderConfig,kMaxEncoders> production_encoders(){
 std::array<EncoderConfig,kMaxEncoders> out{};size_t n=0;
 for(const auto&m:mapping::encoders)out[n++]={m.wire,m.port,m.a,m.b,4,false,true};
 return out;
}
void refresh_authoritative(protocol::ProductionSession&session,const Buttons&buttons,
                           const std::array<ButtonConfig,kMaxInputs>&cfg){
 const auto&state=buttons.states();for(size_t i=0;i<cfg.size();++i)if(cfg[i].enabled)
  session.set_button(cfg[i].identity,state[i].stable);
}
}
int main(){
 static PicoGpio io;io.init_safe();static PicoIllumination driver;driver.init();
 static Renderer renderer;static protocol::RendererFeedback feedback(renderer);
 static protocol::ProductionSession session(feedback);
 static TinyUsbCdc usb;usb.init();static protocol::BinaryTransport transport(usb,session);
 static std::array<PortConfig,kPorts> ports{};for(size_t i=0;i<kPorts;++i)ports[i]={hw::serial_data[i],harness::chain_bits[i],harness::enabled[i]};
 static Scanner scanner(io,ports,250);static auto button_map=production_buttons();static Buttons buttons(button_map);static Encoders encoders(production_encoders());static EventQueue<kEventCapacity> events;uint32_t event_sequence=0;RawSnapshot snapshot{};
 scanner.scan(snapshot);buttons.baseline(snapshot);encoders.baseline(snapshot);refresh_authoritative(session,buttons,button_map);
 static IlluminationAuthority lights;static Calibration calibration=default_calibration();static PowerPolicy power=default_power_policy();static ElectricalFrame frame{};
 renderer.all_off();renderer.render(uint32_t(io.time_us()/1000),lights,calibration);lights.publish(frame,power);driver.request(frame,true);
 uint64_t next_scan=io.time_us()+250,next_render=io.time_us()+10000;
 for(;;){
  uint64_t now=io.time_us();usb.task();transport.service(uint32_t(now/1000));
  if(now>=next_scan){if(scanner.scan(snapshot)){buttons.update(snapshot,events,event_sequence);encoders.update(snapshot,events,event_sequence);refresh_authoritative(session,buttons,button_map);}do next_scan+=250;while(next_scan<=now);}
  InputEvent event{};for(size_t budget=0;budget<16&&events.pop(event);++budget)session.publish(event);
  if(events.overflowed()){refresh_authoritative(session,buttons,button_map);session.notify_input_overflow();events.clear_overflow();}
  if(now>=next_render){renderer.render(uint32_t(now/1000),lights,calibration);
#if !NG_PRODUCTION_ILLUMINATION_COMMISSIONED
   lights.all_off();
#endif
   do next_render+=10000;while(next_render<=now);}
  if(lights.publish(frame,power))driver.request(frame,frame.power.requested_ua==frame.power.quiescent_ua);driver.service(now);
  if(driver.tlc_pending()&&next_scan>now+120)driver.transfer_tlc(frame,scanner,now);tight_loop_contents();
 }
}
