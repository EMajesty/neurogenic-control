#include "neurogenic/production_protocol.hpp"
#include "neurogenic/application/controller_protocol.hpp"
#include "neurogenic/audio/engine.hpp"
#include "neurogenic/audio/sample.hpp"
#include "neurogenic/timeline/edit.hpp"
#include <stdexcept>
#include <iostream>
#include <deque>

namespace {
void require(bool v,const char*m){if(!v)throw std::runtime_error(m);}
struct Sink:ng::protocol::FeedbackSink{unsigned pixels{},encoders{},offs{};size_t last_pixel{},last_encoder{};void pixel(size_t i,const ng::RenderState&,uint32_t)override{++pixels;last_pixel=i;}void encoder(size_t i,const ng::RenderState&,uint32_t)override{++encoders;last_encoder=i;}void all_off()override{++offs;}};
struct Wire:ng::protocol::ByteTransport{bool up=true;std::deque<uint8_t>rx;std::vector<uint8_t>tx;bool connected()const noexcept override{return up;}size_t read(std::span<uint8_t>o)noexcept override{auto n=std::min(o.size(),rx.size());for(size_t i=0;i<n;++i){o[i]=rx.front();rx.pop_front();}return n;}size_t write_available()const noexcept override{return 64;}size_t write(std::span<const uint8_t>v)noexcept override{tx.insert(tx.end(),v.begin(),v.end());return v.size();}void flush()noexcept override{}void clear_rx()noexcept override{rx.clear();}void clear_tx()noexcept override{tx.clear();}};
struct Link{Wire wire;ng::protocol::BinaryTransport transport;neurogenic::ControllerFrameDecoder host_decoder;uint32_t clock{};explicit Link(ng::protocol::ProductionSession&s):transport(wire,s){transport.service(clock++);}void pump(neurogenic::ControllerHost&h,uint32_t=0){std::string error;for(unsigned pass=0;pass<128;++pass){bool moved=false;while(auto p=h.next_output()){auto bytes=neurogenic::encode_controller_packet(*p);wire.rx.insert(wire.rx.end(),bytes.begin(),bytes.end());moved=true;}transport.service(clock++);if(!wire.tx.empty()){host_decoder.push(wire.tx);wire.tx.clear();moved=true;}while(auto p=host_decoder.pop())if(!h.receive(*p,error)&&error!="V2 input sequence gap requires state synchronization")throw std::runtime_error(error);if(!moved&&wire.rx.empty()&&!transport.transmitting())return;}throw std::runtime_error("byte-stream interop pump did not converge");}void drop_controller_output(uint32_t=0){for(unsigned i=0;i<32;++i)transport.service(clock++);wire.tx.clear();}};
}
int main()try{
 using namespace neurogenic;
 AudioEngine engine;Timeline timeline_value;timeline_value.tracks={{1,"HW007",false,{3840,{}}}};TimelineService timeline([&](const Timeline&v,std::string&e){return engine.queue_timeline(v,e);},timeline_value);SampleManager samples(engine);ApplicationService app(engine,timeline,samples,128);
 struct Case{uint8_t minor;bool push,rgb;};const Case cases[]={{3,true,true},{4,false,false},{4,true,false},{4,false,true},{4,true,true}};
 for(const auto test:cases){
  Sink sink;ng::protocol::ProductionSession controller(sink,{test.push,test.rgb,1500});Link link(controller);ControllerHost host_app(app,256,NG_CONTROLLER_V2_DEVICE_ID,test.minor);host_app.connected();link.pump(host_app);
  const auto state=host_app.snapshot();require(state.connection==ControllerConnection::connected,"host did not reach connected state");require(state.protocol_minor==test.minor,"minor mismatch");require(state.optional_push_inventory_valid==(test.minor==4&&test.push),"push capability mismatch");require(state.optional_rgb_inventory_valid==(test.minor==4&&test.rgb),"RGB capability mismatch");
  constexpr uint16_t page4=NG_V2_PAGE_1+3;controller.set_button(page4,true);require(controller.publish({ng::EventKind::press,page4}),"baseline press publication");link.pump(host_app);controller.set_button(page4,false);if(!controller.publish({ng::EventKind::release,page4}))throw std::runtime_error("baseline release publication phase="+std::to_string(unsigned(controller.state().phase))+" recovery="+std::to_string(controller.recovery_pending()));link.pump(host_app);(void)app.dispatch_pending();require(host_app.session_snapshot().destination=="sound","real host semantic page dispatch");
  if(test.minor==4&&test.push){require(controller.publish({ng::EventKind::press,NG_V2_PARAMETER_PUSH_1}),"optional push publication");link.pump(host_app);require(controller.publish({ng::EventKind::release,NG_V2_PARAMETER_PUSH_1}),"optional push release");link.pump(host_app);}
  for(unsigned pass=0;pass<16;++pass){host_app.publish(app.snapshot());link.pump(host_app,10+pass);}
  require(sink.pixels>0,"upstream baseline feedback did not reach pixel renderer");if(test.minor==4&&test.rgb)require(sink.encoders>0,"upstream encoder feedback did not reach TLC renderer");
  // Drop one controller event. The next event creates a real host sequence gap;
  // the upstream host emits STATE_SYNC and accepts the authoritative recovery.
  require(controller.publish({ng::EventKind::encoder,NG_V2_PARAMETER_1,1}),"first recovery event");link.drop_controller_output(40);require(controller.publish({ng::EventKind::encoder,NG_V2_PARAMETER_1,1}),"second recovery event");link.pump(host_app,50);require(host_app.snapshot().connection==ControllerConnection::connected&&host_app.snapshot().input_state_valid&&host_app.snapshot().sequence_gaps>0,"in-session reconciliation failed");
  host_app.disconnected("matrix replacement");link.wire.up=false;link.transport.service(100);
 }
 samples.shutdown();std::cout<<"neurogenic-control.hw007-upstream-interop passed 5 personalities\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
