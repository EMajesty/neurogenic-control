#include "neurogenic/production_protocol.hpp"
#include <algorithm>
#include <cstring>

namespace ng::protocol { namespace {
constexpr uint16_t magic=0x474e;
uint16_t r16(const uint8_t*p){return uint16_t(p[0])|uint16_t(p[1])<<8;}
uint32_t r32(const uint8_t*p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
void w16(uint8_t*p,uint16_t v){p[0]=uint8_t(v);p[1]=uint8_t(v>>8);}
void w32(uint8_t*p,uint32_t v){for(int i=0;i<4;++i)p[i]=uint8_t(v>>(8*i));}
constexpr uint32_t base_caps=(1u<<0)|(1u<<1)|(1u<<5)|(1u<<7)|(1u<<8)|(1u<<9);
int baseline_index(uint16_t id){
 if(id>=0x0100&&id<=0x0128)return id-0x0100;
 if(id>=0x0130&&id<=0x0135)return 41+id-0x0130;
 if(id>=0x0140&&id<=0x0149)return 47+id-0x0140;
 if(id>=0x0150&&id<=0x0159)return 57+id-0x0150;
 return -1;
}
bool baseline_button(uint16_t id){int i=baseline_index(id);return i>=0&&!(id>=NG_V2_PARAMETER_1&&id<=NG_V2_DATA);}
Frame make(Message type,uint32_t seq){Frame f;f.type=type;f.sequence=seq;return f;}
}
uint16_t crc16(std::span<const uint8_t>d)noexcept{uint16_t v=0xffff;for(auto b:d){v^=uint16_t(b)<<8;for(int i=0;i<8;++i)v=v&0x8000?uint16_t((v<<1)^0x1021):uint16_t(v<<1);}return v;}
bool encode(const Frame&f,EncodedFrame&o)noexcept{if(f.size>kMaximumPayload)return false;o.size=uint16_t(f.size+12);w16(o.bytes.data(),magic);o.bytes[2]=NG_CONTROLLER_PROTOCOL_MAJOR;o.bytes[3]=uint8_t(f.type);w16(o.bytes.data()+4,f.size);w32(o.bytes.data()+6,f.sequence);std::copy_n(f.payload.begin(),f.size,o.bytes.begin()+10);w16(o.bytes.data()+10+f.size,crc16({o.bytes.data(),size_t(10+f.size)}));return true;}
void FrameDecoder::push(std::span<const uint8_t>d)noexcept{for(auto b:d){if(size_==bytes_.size()){std::move(bytes_.begin()+1,bytes_.end(),bytes_.begin());--size_;++overflow_;}bytes_[size_++]=b;}}
bool FrameDecoder::pop(Frame&f,DecodeError&e)noexcept{
 while(size_>=2&&r16(bytes_.data())!=magic){std::move(bytes_.begin()+1,bytes_.begin()+size_,bytes_.begin());--size_;++invalid_;e=DecodeError::magic;}
 if(size_<10){e=DecodeError::incomplete;return false;}if(bytes_[2]!=NG_CONTROLLER_PROTOCOL_MAJOR){std::move(bytes_.begin()+2,bytes_.begin()+size_,bytes_.begin());size_-=2;++invalid_;e=DecodeError::major;return false;}
 auto n=r16(bytes_.data()+4);if(n>kMaximumPayload){std::move(bytes_.begin()+2,bytes_.begin()+size_,bytes_.begin());size_-=2;++invalid_;e=DecodeError::length;return false;}size_t total=n+12;if(size_<total){e=DecodeError::incomplete;return false;}
 if(crc16({bytes_.data(),total-2})!=r16(bytes_.data()+total-2)){std::move(bytes_.begin()+2,bytes_.begin()+size_,bytes_.begin());size_-=2;++invalid_;e=DecodeError::crc;return false;}
 f={};f.type=Message(bytes_[3]);f.sequence=r32(bytes_.data()+6);f.size=n;std::copy_n(bytes_.begin()+10,n,f.payload.begin());std::move(bytes_.begin()+total,bytes_.begin()+size_,bytes_.begin());size_-=total;e=DecodeError::none;return true;
}
uint16_t PhysicalInputMap::contextual_push(uint16_t p)noexcept{if(p/32!=8)return 0;static constexpr uint8_t bit_to_encoder[8]={5,7,1,3,2,0,6,4};auto b=p%32;return b<8?uint16_t(NG_V2_PARAMETER_PUSH_1+bit_to_encoder[b]):0;}
uint16_t PhysicalInputMap::data_push(uint16_t p)noexcept{return p/32<8&&p%32==3?NG_V2_NAV_ENTER:0;}
uint16_t PhysicalInputMap::contextual_encoder(uint16_t p)noexcept{return p<8?uint16_t(NG_V2_PARAMETER_1+p):p==8?NG_V2_DATA:0;}
ProductionSession::ProductionSession(FeedbackSink&s,SessionConfig c):sink_(&s),config_(c){}
void ProductionSession::connect(uint32_t now)noexcept{replace();state_.phase=SessionPhase::awaiting_hello;last_rx_ms_=now;}
void ProductionSession::replace()noexcept{head_=tail_=count_=0;state_={};last_host_sequence_=0;next_sequence_=1;capabilities_sent_=false;sink_->all_off();++stats_.resets;}
void ProductionSession::disconnect()noexcept{replace();state_.phase=SessionPhase::disconnected;}
bool ProductionSession::queue(Frame f)noexcept{if(count_==tx_.size()){++stats_.tx_overflow;return false;}tx_[tail_]=f;tail_=(tail_+1)%tx_.size();++count_;++stats_.sent;return true;}
bool ProductionSession::pop_output(Frame&f)noexcept{if(!count_)return false;f=tx_[head_];head_=(head_+1)%tx_.size();--count_;return true;}
bool ProductionSession::accept_sequence(uint32_t s)noexcept{if(!last_host_sequence_){last_host_sequence_=s;return true;}if(s==last_host_sequence_){++stats_.duplicates;return false;}if(s!=last_host_sequence_+1){++stats_.gaps;replace();state_.phase=SessionPhase::awaiting_hello;return false;}last_host_sequence_=s;return true;}
bool ProductionSession::snapshot()noexcept{if(!state_.generation)return false;Frame f=make(Message::input_state,next_sequence_++);f.size=state_.push?NG_CONTROLLER_V2_PUSH_INPUT_STATE_SIZE:NG_CONTROLLER_V2_BASELINE_INPUT_STATE_SIZE;w32(f.payload.data(),state_.generation);std::copy(baseline_.begin(),baseline_.end(),f.payload.begin()+4);if(state_.push)f.payload[13]=pushes_;return queue(f);}
bool ProductionSession::receive(const Frame&f,uint32_t now)noexcept{
 ++stats_.received;if(f.size>kMaximumPayload){++stats_.invalid;return false;}if(f.type==Message::hello){replace();state_.phase=SessionPhase::awaiting_hello;last_host_sequence_=f.sequence;}else if(!accept_sequence(f.sequence))return false;last_rx_ms_=now;
 if(f.type==Message::reset){connect(now);return true;}
 if(f.type==Message::hello){if(f.size!=2||f.payload[0]!=NG_CONTROLLER_PROTOCOL_MAJOR){state_.phase=SessionPhase::incompatible;++stats_.invalid;return false;}state_.minor=std::min<uint8_t>(f.payload[1],NG_CONTROLLER_V2_PROTOCOL_MINOR);if(state_.minor<NG_CONTROLLER_V2_BASELINE_MINOR){state_.phase=SessionPhase::incompatible;return false;}Frame out=make(Message::hello_reply,next_sequence_++);constexpr char id[]=NG_CONTROLLER_V2_DEVICE_ID,fw[]=NG_FIRMWARE_VERSION;out.payload[0]=1;out.payload[1]=state_.minor;out.payload[2]=sizeof(id)-1;out.payload[3]=sizeof(fw)-1;std::memcpy(out.payload.data()+4,id,sizeof(id)-1);std::memcpy(out.payload.data()+3+sizeof(id),fw,sizeof(fw)-1);out.size=uint16_t(2+2+sizeof(id)-1+sizeof(fw)-1);state_.phase=SessionPhase::negotiating;return queue(out);}
 if(state_.phase==SessionPhase::awaiting_hello||state_.phase==SessionPhase::disconnected)return false;
 if(f.type==Message::capabilities){if(f.size||state_.phase!=SessionPhase::negotiating||capabilities_sent_){++stats_.invalid;return false;}uint32_t caps=base_caps;if(state_.minor>=4){if(config_.push)caps|=NG_CONTROLLER_V2_CAP_CONTEXT_ENCODER_PUSH;if(config_.rgb)caps|=NG_CONTROLLER_V2_CAP_CONTEXT_ENCODER_RGB;}state_.capabilities=caps;state_.push=(caps&NG_CONTROLLER_V2_CAP_CONTEXT_ENCODER_PUSH)!=0;state_.rgb=(caps&NG_CONTROLLER_V2_CAP_CONTEXT_ENCODER_RGB)!=0;capabilities_sent_=true;Frame out=make(Message::capabilities,next_sequence_++);out.size=4;w32(out.payload.data(),caps);return queue(out);}
 if(f.type==Message::inventory){if(f.size||state_.phase!=SessionPhase::negotiating||!capabilities_sent_){++stats_.invalid;return false;}Frame out=make(Message::inventory,next_sequence_++);out.size=6;w16(out.payload.data(),NG_CONTROLLER_V2_CONTROL_COUNT);w32(out.payload.data()+2,NG_CONTROLLER_V2_INVENTORY_FINGERPRINT);size_t o=6;auto record=[&](uint8_t ns,uint32_t fp){out.payload[o]=ns;out.payload[o+1]=8;out.payload[o+2]=out.payload[o+3]=0;w32(out.payload.data()+o+4,fp);o+=8;};if(state_.push)record(1,NG_CONTROLLER_V2_PUSH_INVENTORY_FINGERPRINT);if(state_.rgb)record(2,NG_CONTROLLER_V2_RGB_INVENTORY_FINGERPRINT);out.size=o;state_.phase=SessionPhase::awaiting_sync;return queue(out);}
 if(f.type==Message::state_sync){if(f.size!=4||state_.phase!=SessionPhase::awaiting_sync){++stats_.invalid;return false;}state_.generation=r32(f.payload.data());if(!state_.generation){++stats_.stale;return false;}state_.phase=SessionPhase::connected;return snapshot();}
 if(f.type==Message::heartbeat){if(f.size!=8){++stats_.invalid;return false;}++stats_.heartbeats;Frame out=f;out.sequence=next_sequence_++;return queue(out);}
 if(f.type==Message::led_render)return handle_led(f,now);
 return true;
}
bool ProductionSession::publish(const InputEvent&e)noexcept{if(state_.phase!=SessionPhase::connected||!state_.generation)return false;uint16_t id=e.control;bool optional=id>=NG_V2_PARAMETER_PUSH_1&&id<=NG_V2_PARAMETER_PUSH_8;if(optional&&!state_.push){++stats_.suppressed;return true;}bool encoder=e.kind==EventKind::encoder;if((encoder&&!(id>=NG_V2_PARAMETER_1&&id<=NG_V2_DATA))||(!encoder&&!optional&&!baseline_button(id))||(e.kind!=EventKind::press&&e.kind!=EventKind::release&&e.kind!=EventKind::encoder)){++stats_.invalid;return false;}Frame f;f.sequence=next_sequence_++;f.type=encoder?Message::encoder:Message::button;w32(f.payload.data(),state_.generation);w16(f.payload.data()+4,id);if(f.type==Message::button){f.size=7;f.payload[6]=e.kind==EventKind::press;}else{f.size=8;w16(f.payload.data()+6,uint16_t(e.value));}return queue(f);}
void ProductionSession::set_button(uint16_t id,bool p)noexcept{if(id>=NG_V2_PARAMETER_PUSH_1&&id<=NG_V2_PARAMETER_PUSH_8){uint8_t b=uint8_t(1u<<(id-NG_V2_PARAMETER_PUSH_1));pushes_=p?uint8_t(pushes_|b):uint8_t(pushes_&~b);return;}int i=baseline_index(id);if(i>=0){uint8_t b=uint8_t(1u<<(i%8));baseline_[i/8]=p?uint8_t(baseline_[i/8]|b):uint8_t(baseline_[i/8]&~b);}}
void ProductionSession::notify_input_overflow()noexcept{if(state_.phase==SessionPhase::connected)snapshot();}
void ProductionSession::tick(uint32_t now)noexcept{if(state_.phase==SessionPhase::connected&&config_.heartbeat_timeout_ms&&uint32_t(now-last_rx_ms_)>config_.heartbeat_timeout_ms)disconnect();}
bool ProductionSession::handle_led(const Frame&f,uint32_t now)noexcept{if(state_.phase!=SessionPhase::connected||!state_.rgb||f.size!=10){++stats_.invalid;return false;}uint16_t id=r16(f.payload.data());if(id<NG_V2_PARAMETER_1||id>NG_V2_PARAMETER_8){++stats_.invalid;return false;}uint32_t rgb=r32(f.payload.data()+2);uint8_t brightness=f.payload[6],mode=f.payload[7];if(mode>NG_LED_PULSE){++stats_.invalid;return false;}RenderState s;s.color={uint8_t(rgb>>16),uint8_t(rgb>>8),uint8_t(rgb)};s.brightness=mode==NG_LED_DIM?uint8_t(brightness/2):brightness;s.magnitude_mode=MagnitudeMode::constant;s.magnitude=65535;s.operational=OperationalState::assigned;s.assigned=brightness!=0&&mode!=NG_LED_OFF;s.explicit_off=!s.assigned;s.period_ms=r16(f.payload.data()+8);s.temporal=mode==NG_LED_BLINK?TemporalMode::blink:mode==NG_LED_PULSE?TemporalMode::pulse:mode==NG_LED_OFF?TemporalMode::off:TemporalMode::steady;sink_->encoder(id-NG_V2_PARAMETER_1,s,now);++stats_.feedback;if(s.explicit_off)++stats_.off;return true;}
void RendererFeedback::encoder(size_t i,const RenderState&s,uint32_t now){renderer_->set_encoder(i,s,now);}void RendererFeedback::all_off(){renderer_->all_off();}
} // namespace ng::protocol
