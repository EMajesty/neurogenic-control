#include "hardware_manifest.hpp"
#include "harness_config.hpp"
#include "neurogenic/production_protocol.hpp"
#include "pico/stdlib.h"
#include "pico_gpio.hpp"
#include "pico_illumination.hpp"

using namespace ng;
static std::array<ButtonConfig,kMaxInputs> production_buttons(){std::array<ButtonConfig,kMaxInputs> out{};size_t n=0;for(uint8_t p=0;p<8;++p)if(harness::module_type[p]==3)out[n++]={uint16_t(p*32+3),p,3,false,true};for(uint8_t bit=0;bit<8;++bit)out[n++]={uint16_t(8*32+bit),8,bit,true,true};return out;}
static std::array<EncoderConfig,kMaxEncoders> production_encoders(){std::array<EncoderConfig,kMaxEncoders> out{};constexpr uint8_t a[8]={21,19,22,16,13,11,14,8},b[8]={20,18,23,17,12,10,15,9};for(uint8_t i=0;i<8;++i)out[i]={uint16_t(i),8,a[i],b[i],4,false,true};for(uint8_t p=0;p<8;++p)if(harness::module_type[p]==3)out[8]={8,p,5,4,4,false,true};return out;}
int main(){
 PicoGpio io;io.init_safe();PicoIllumination driver;driver.init();
 Renderer renderer;protocol::RendererFeedback feedback(renderer);
 protocol::ProductionSession session(feedback);session.connect(uint32_t(io.time_us()/1000));
 std::array<PortConfig,kPorts> ports{};for(size_t i=0;i<kPorts;++i)ports[i]={hw::serial_data[i],harness::chain_bits[i],harness::enabled[i]};
 Scanner scanner(io,ports,250);auto button_map=production_buttons();Buttons buttons(button_map);Encoders encoders(production_encoders());EventQueue<kEventCapacity> events;uint32_t event_sequence=0;RawSnapshot snapshot{};scanner.scan(snapshot);buttons.baseline(snapshot);encoders.baseline(snapshot);for(size_t i=0;i<button_map.size();++i)if(button_map[i].enabled){auto mapped=protocol::PhysicalInputMap::contextual_push(button_map[i].identity);if(!mapped)mapped=protocol::PhysicalInputMap::data_push(button_map[i].identity);if(mapped)session.set_button(mapped,buttons.states()[i].stable);}
 IlluminationAuthority lights;Calibration calibration=default_calibration();PowerPolicy power=default_power_policy();ElectricalFrame frame{};
 renderer.all_off();renderer.render(uint32_t(io.time_us()/1000),lights,calibration);lights.publish(frame,power);driver.request(frame,true);
 uint64_t next_scan=io.time_us()+250,next_render=io.time_us()+10000;
 for(;;){uint64_t now=io.time_us();if(now>=next_scan){if(scanner.scan(snapshot)){buttons.update(snapshot,events,event_sequence);encoders.update(snapshot,events,event_sequence);}do next_scan+=250;while(next_scan<=now);}
  InputEvent event{};while(events.pop(event)){if(event.kind==EventKind::encoder)event.control=protocol::PhysicalInputMap::contextual_encoder(event.control);else{auto mapped=protocol::PhysicalInputMap::contextual_push(event.control);if(!mapped)mapped=protocol::PhysicalInputMap::data_push(event.control);event.control=mapped;}if(event.control){if(event.kind!=EventKind::encoder)session.set_button(event.control,event.kind==EventKind::press);session.publish(event);}}if(events.overflowed()){session.notify_input_overflow();events.clear_overflow();}
  session.tick(uint32_t(now/1000));if(now>=next_render){renderer.render(uint32_t(now/1000),lights,calibration);do next_render+=10000;while(next_render<=now);}
  if(lights.publish(frame,power))driver.request(frame,frame.power.requested_ua==frame.power.quiescent_ua);driver.service(now);
  if(driver.tlc_pending()&&next_scan>now+120)driver.transfer_tlc(frame,scanner,now);tight_loop_contents();}
}
