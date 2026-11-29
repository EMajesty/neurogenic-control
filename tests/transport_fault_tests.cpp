#include "neurogenic/production_protocol.hpp"
#include <cassert>
#include <deque>
#include <iostream>
#include <vector>
using namespace ng;using namespace ng::protocol;
struct Sink:FeedbackSink{unsigned pixels{},encoders{},offs{};void pixel(size_t,const RenderState&,uint32_t)override{++pixels;}void encoder(size_t,const RenderState&,uint32_t)override{++encoders;}void all_off()override{++offs;}};
struct Wire:ByteTransport{bool up{};size_t avail=64,limit=64;std::deque<uint8_t>rx;std::vector<uint8_t>tx;bool connected()const noexcept override{return up;}size_t read(std::span<uint8_t>o)noexcept override{auto n=std::min(o.size(),rx.size());for(size_t i=0;i<n;++i){o[i]=rx.front();rx.pop_front();}return n;}size_t write_available()const noexcept override{return avail;}size_t write(std::span<const uint8_t>v)noexcept override{auto n=std::min(limit,v.size());tx.insert(tx.end(),v.begin(),v.begin()+n);return n;}void flush()noexcept override{}void clear_rx()noexcept override{rx.clear();}void clear_tx()noexcept override{tx.clear();}};
Frame make(Message t,uint32_t q,std::initializer_list<uint8_t>p={}){Frame f;f.type=t;f.sequence=q;f.size=p.size();std::copy(p.begin(),p.end(),f.payload.begin());return f;}
Frame take(ProductionSession&s){Frame f;assert(s.pop_output(f));return f;}
void negotiate(ProductionSession&s,uint32_t first=1){s.connect();assert(s.receive(make(Message::hello,first,{1,4}),0));take(s);assert(s.receive(make(Message::capabilities,first+1),0));take(s);assert(s.receive(make(Message::inventory,first+2),0));take(s);assert(s.receive(make(Message::state_sync,first+3,{1,0,0,0}),0));take(s);}
int main(){unsigned scenarios=0;
 Frame a=make(Message::hello,1,{1,4}),b=make(Message::capabilities,2);EncodedFrame ea,eb;assert(encode(a,ea)&&encode(b,eb));FrameDecoder d;std::vector<uint8_t>both(ea.bytes.begin(),ea.bytes.begin()+ea.size);both.insert(both.end(),eb.bytes.begin(),eb.bytes.begin()+eb.size);d.push(both);Frame out;DecodeError e;assert(d.pop(out,e)&&out.type==Message::hello);assert(d.pop(out,e)&&out.type==Message::capabilities);scenarios+=2;
 FrameDecoder fragments;for(size_t i=0;i<ea.size;++i){fragments.push({ea.bytes.data()+i,1});if(i+1<ea.size)assert(!fragments.pop(out,e));}assert(fragments.pop(out,e));++scenarios;
 auto corrupt=ea;corrupt.bytes[0]=0;d.reset();d.push({corrupt.bytes.data(),corrupt.size});assert(!d.pop(out,e));++scenarios;corrupt=ea;corrupt.bytes[corrupt.size-1]^=1;d.reset();d.push({corrupt.bytes.data(),corrupt.size});assert(!d.pop(out,e)&&e==DecodeError::crc);++scenarios;
 Sink sink;ProductionSession wrap(sink);negotiate(wrap,0xfffffffc);assert(wrap.receive(make(Message::heartbeat,0,{0,0,0,0,0,0,0,0}),1));take(wrap);++scenarios;
 ProductionSession timeout(sink,{true,true,10});negotiate(timeout);assert(!timeout.receive(make(Message::heartbeat,5,{0}),9));timeout.tick(11);assert(timeout.state().phase==SessionPhase::disconnected);scenarios+=2;
 ProductionSession stale(sink);negotiate(stale);auto led=make(Message::led_render,5,{0,1,0xff,0,0,0,32,1,0,0});assert(stale.receive(led,1)&&sink.pixels);auto off_before=sink.offs;assert(stale.receive(make(Message::hello,20,{1,4}),2));assert(sink.offs>off_before);++scenarios;
 ProductionSession authoritative(sink);negotiate(authoritative);authoritative.set_button(NG_V2_PAGE_1,true);authoritative.notify_input_overflow();auto snap=take(authoritative);assert(snap.type==Message::input_state&&(snap.payload[6]&1));authoritative.set_button(NG_V2_PAGE_1,false);assert(authoritative.receive(make(Message::state_sync,5,{1,0,0,0}),3));snap=take(authoritative);assert(!(snap.payload[6]&1));scenarios+=2;
 ProductionSession pressure(sink);negotiate(pressure);for(size_t i=0;i<ProductionSession::kTxCapacity+1;++i)pressure.publish({EventKind::encoder,NG_V2_PARAMETER_1,1});assert(pressure.stats().tx_overflow&&pressure.stats().recovery_admitted>=2);auto first=take(pressure);assert(first.type==Message::input_state);scenarios+=2;
 ProductionSession session(sink);Wire wire;BinaryTransport transport(wire,session);wire.up=true;transport.service(0);wire.limit=3;wire.rx.insert(wire.rx.end(),ea.bytes.begin(),ea.bytes.begin()+ea.size);transport.service(1);assert(transport.transmitting());wire.avail=0;transport.service(2);assert(transport.stats().zero_write);wire.up=false;transport.service(3);assert(!transport.transmitting()&&session.state().phase==SessionPhase::disconnected);scenarios+=3;
 Frame maximum;maximum.type=Message::diagnostic;maximum.size=kMaximumPayload;EncodedFrame encoded;assert(encode(maximum,encoded)&&encoded.size==kMaximumFrame);++scenarios;
 ProductionSession invalid(sink);invalid.connect();assert(!invalid.receive(make(Message::hello,1,{2,4}),0)&&invalid.state().phase==SessionPhase::incompatible);++scenarios;
 std::cout<<"neurogenic-control.transport-fault scenarios="<<scenarios<<" passed\n";
}
