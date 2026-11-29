#pragma once
// GENERATED from reference_mapping.candidate.json; candidate is NOT owner-approved.
#include "controller_v2_wire.h"
#include <array>
#include <cstdint>
namespace ng::mapping {
inline constexpr char status[]="CANDIDATE_UNAPPROVED_REQUIRES_OWNER_HARNESS_CONFIRMATION";
inline constexpr char sha256[]="29cff32bd0a17d6a705e66afa1b7f703e56de62e2561578a420a0d54aa0a407f";
struct PhysicalButton { uint16_t wire; uint8_t port,bit; bool active_high; uint8_t pixel; };
struct PhysicalEncoder { uint16_t wire; uint8_t port,a,b; };
inline constexpr std::array<PhysicalButton,58> baseline_buttons={{
  PhysicalButton{0x0100,5,15,false,42} /* NG_V2_PAD_1 */,
  PhysicalButton{0x0101,5,14,false,43} /* NG_V2_PAD_2 */,
  PhysicalButton{0x0102,5,13,false,44} /* NG_V2_PAD_3 */,
  PhysicalButton{0x0103,5,12,false,45} /* NG_V2_PAD_4 */,
  PhysicalButton{0x0104,5,11,false,46} /* NG_V2_PAD_5 */,
  PhysicalButton{0x0105,5,10,false,47} /* NG_V2_PAD_6 */,
  PhysicalButton{0x0106,5,9,false,48} /* NG_V2_PAD_7 */,
  PhysicalButton{0x0107,5,8,false,49} /* NG_V2_PAD_8 */,
  PhysicalButton{0x0108,5,7,false,50} /* NG_V2_PAD_9 */,
  PhysicalButton{0x0109,5,6,false,51} /* NG_V2_PAD_10 */,
  PhysicalButton{0x010a,5,5,false,52} /* NG_V2_PAD_11 */,
  PhysicalButton{0x010b,5,4,false,53} /* NG_V2_PAD_12 */,
  PhysicalButton{0x010c,5,3,false,54} /* NG_V2_PAD_13 */,
  PhysicalButton{0x010d,5,2,false,55} /* NG_V2_PAD_14 */,
  PhysicalButton{0x010e,5,1,false,56} /* NG_V2_PAD_15 */,
  PhysicalButton{0x010f,5,0,false,57} /* NG_V2_PAD_16 */,
  PhysicalButton{0x0110,0,4,false,0} /* NG_V2_PAGE_1 */,
  PhysicalButton{0x0111,0,7,false,1} /* NG_V2_PAGE_2 */,
  PhysicalButton{0x0112,0,6,false,2} /* NG_V2_PAGE_3 */,
  PhysicalButton{0x0113,0,5,false,3} /* NG_V2_PAGE_4 */,
  PhysicalButton{0x0114,0,2,false,4} /* NG_V2_PAGE_5 */,
  PhysicalButton{0x0115,0,1,false,5} /* NG_V2_PAGE_6 */,
  PhysicalButton{0x0116,0,0,false,6} /* NG_V2_PAGE_7 */,
  PhysicalButton{0x0117,0,3,false,7} /* NG_V2_PAGE_8 */,
  PhysicalButton{0x0118,1,4,false,8} /* NG_V2_FUNCTION_1 */,
  PhysicalButton{0x0119,1,7,false,9} /* NG_V2_FUNCTION_2 */,
  PhysicalButton{0x011a,1,6,false,10} /* NG_V2_FUNCTION_3 */,
  PhysicalButton{0x011b,1,5,false,11} /* NG_V2_FUNCTION_4 */,
  PhysicalButton{0x011c,1,2,false,12} /* NG_V2_FUNCTION_5 */,
  PhysicalButton{0x011d,1,1,false,13} /* NG_V2_FUNCTION_6 */,
  PhysicalButton{0x011e,1,0,false,14} /* NG_V2_FUNCTION_7 */,
  PhysicalButton{0x011f,1,3,false,15} /* NG_V2_FUNCTION_8 */,
  PhysicalButton{0x0130,4,7,false,36} /* NG_V2_NAV_BACK */,
  PhysicalButton{0x0131,4,6,false,37} /* NG_V2_NAV_UP */,
  PhysicalButton{0x0132,4,3,false,38} /* NG_V2_NAV_ENTER */,
  PhysicalButton{0x0133,4,0,false,39} /* NG_V2_NAV_LEFT */,
  PhysicalButton{0x0134,4,1,false,40} /* NG_V2_NAV_DOWN */,
  PhysicalButton{0x0135,4,2,false,41} /* NG_V2_NAV_RIGHT */,
  PhysicalButton{0x0140,2,11,false,16} /* NG_V2_EDIT_MUTE */,
  PhysicalButton{0x0141,2,12,false,17} /* NG_V2_EDIT_SOLO */,
  PhysicalButton{0x0142,2,13,false,18} /* NG_V2_EDIT_ARM */,
  PhysicalButton{0x0143,2,14,false,19} /* NG_V2_EDIT_TRACK */,
  PhysicalButton{0x0144,2,15,false,20} /* NG_V2_EDIT_PAGE */,
  PhysicalButton{0x0145,2,7,false,21} /* NG_V2_EDIT_ERASE */,
  PhysicalButton{0x0146,2,6,false,22} /* NG_V2_EDIT_UNDO */,
  PhysicalButton{0x0147,2,5,false,23} /* NG_V2_EDIT_COPY */,
  PhysicalButton{0x0148,2,4,false,24} /* NG_V2_EDIT_SHIFT */,
  PhysicalButton{0x0149,2,3,false,25} /* NG_V2_EDIT_SELECT */,
  PhysicalButton{0x0150,3,11,false,26} /* NG_V2_TRANSPORT_CLICK */,
  PhysicalButton{0x0151,3,12,false,27} /* NG_V2_TRANSPORT_TAP */,
  PhysicalButton{0x0152,3,13,false,28} /* NG_V2_TRANSPORT_QUANT */,
  PhysicalButton{0x0153,3,14,false,29} /* NG_V2_TRANSPORT_RECORD_MODE */,
  PhysicalButton{0x0154,3,15,false,30} /* NG_V2_TRANSPORT_FILL */,
  PhysicalButton{0x0155,3,7,false,31} /* NG_V2_TRANSPORT_REPEAT */,
  PhysicalButton{0x0156,3,6,false,32} /* NG_V2_TRANSPORT_LOOP */,
  PhysicalButton{0x0157,3,5,false,33} /* NG_V2_TRANSPORT_RECORD */,
  PhysicalButton{0x0158,3,4,false,34} /* NG_V2_TRANSPORT_STOP */,
  PhysicalButton{0x0159,3,3,false,35} /* NG_V2_TRANSPORT_PLAY */
}};
inline constexpr std::array<PhysicalButton,8> optional_pushes={{
  PhysicalButton{0x0160,8,5,true,255} /* NG_V2_PARAMETER_PUSH_1 */,
  PhysicalButton{0x0161,8,2,true,255} /* NG_V2_PARAMETER_PUSH_2 */,
  PhysicalButton{0x0162,8,4,true,255} /* NG_V2_PARAMETER_PUSH_3 */,
  PhysicalButton{0x0163,8,3,true,255} /* NG_V2_PARAMETER_PUSH_4 */,
  PhysicalButton{0x0164,8,7,true,255} /* NG_V2_PARAMETER_PUSH_5 */,
  PhysicalButton{0x0165,8,0,true,255} /* NG_V2_PARAMETER_PUSH_6 */,
  PhysicalButton{0x0166,8,6,true,255} /* NG_V2_PARAMETER_PUSH_7 */,
  PhysicalButton{0x0167,8,1,true,255} /* NG_V2_PARAMETER_PUSH_8 */
}};
inline constexpr std::array<PhysicalEncoder,9> encoders={{
  PhysicalEncoder{0x0120,8,21,20} /* NG_V2_PARAMETER_1 */,
  PhysicalEncoder{0x0121,8,19,18} /* NG_V2_PARAMETER_2 */,
  PhysicalEncoder{0x0122,8,22,23} /* NG_V2_PARAMETER_3 */,
  PhysicalEncoder{0x0123,8,16,17} /* NG_V2_PARAMETER_4 */,
  PhysicalEncoder{0x0124,8,13,12} /* NG_V2_PARAMETER_5 */,
  PhysicalEncoder{0x0125,8,11,10} /* NG_V2_PARAMETER_6 */,
  PhysicalEncoder{0x0126,8,14,15} /* NG_V2_PARAMETER_7 */,
  PhysicalEncoder{0x0127,8,8,9} /* NG_V2_PARAMETER_8 */,
  PhysicalEncoder{0x0128,4,4,5} /* NG_V2_DATA */
}};
inline constexpr bool owner_approved=false;
} // namespace ng::mapping
