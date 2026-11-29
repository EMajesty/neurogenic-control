#!/usr/bin/env python3
"""Validate the unapproved reference mapping and generate bounded C++ tables."""
import argparse, hashlib, json, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = ROOT / "hardware/reference_mapping.candidate.json"
MANIFEST = ROOT / "hardware/manifest.json"
HARNESS = ROOT / "hardware/harness.example.json"
OUTPUT = ROOT / "firmware/generated/production_mapping.hpp"

def enum_value(name):
    header=(ROOT/'protocol/upstream/controller_v2_wire.h').read_text()
    body=re.search(r'enum ng_controller_v2_wire_id \{(.*?)\};',header,re.S).group(1)
    values={}; current=-1
    for item in body.split(','):
        item=item.strip()
        if not item: continue
        key,sep,value=item.partition('=')
        key=key.strip()
        if sep: current=int(value.strip(),0)
        else: current+=1
        values[key]=current
    if name in values: return values[name]
    for prefix,base,limit in (
        ('NG_V2_PAD_',0x0100,16),('NG_V2_PAGE_',0x0110,8),
        ('NG_V2_FUNCTION_',0x0118,8),('NG_V2_PARAMETER_',0x0120,8),
        ('NG_V2_PARAMETER_PUSH_',0x0160,8)):
        if name.startswith(prefix) and name[len(prefix):].isdigit():
            index=int(name[len(prefix):])
            if 1 <= index <= limit: return base+index-1
    raise ValueError(f'unknown wire identity {name}')

def render():
    cfg=json.loads(SOURCE.read_text()); manifest=json.loads(MANIFEST.read_text())
    harness=json.loads(HARNESS.read_text()); errors=[]
    if cfg.get('schema_version') != 1: errors.append('schema_version must be 1')
    hp={x['port']:x for x in harness['ports']}; modules=cfg.get('modules',[])
    if [x.get('port') for x in modules] != [f'MOD{i}' for i in range(1,9)]:
        errors.append('modules must be ordered MOD1..MOD8')
    baseline=[]; pixels=[]; seen_wire=set(); seen_phys=set(); seen_pixel=set()
    pixel_offset=0
    for module in modules:
        port=module['port']; index=int(port[3:])-1; kind=module['module_type']
        if port not in hp or hp[port]['module_type'] != kind:
            errors.append(f'{port} disagrees with provisional harness type')
        board=manifest['board_types'].get(kind)
        controls=module.get('controls',{})
        if kind == 'unused':
            if controls: errors.append(f'{port} unused but has controls')
            continue
        bits=sum((r['bits'] for r in board['registers']),[])
        rgb=board.get('rgb_order',[])
        for physical,wire_name in controls.items():
            if physical not in bits: errors.append(f'{port}.{physical} absent from manifest'); continue
            bit=bits.index(physical); wire=enum_value(wire_name)
            key=(index,bit)
            if key in seen_phys: errors.append(f'duplicate physical input {port}.{physical}')
            if wire in seen_wire: errors.append(f'duplicate logical identity {wire_name}')
            seen_phys.add(key); seen_wire.add(wire)
            # Buttons pair by number. Navigation LEDs are LED1..6 for SW2..7;
            # DATA.S1 is the shared SW4/shaft-push net. Pads use the separately
            # wired B1..B16 chain whose order remains a physical acceptance item.
            designator='SW4' if physical=='DATA.S1' else physical
            number=int(re.search(r'\d+',designator).group())
            local=(number-2 if kind=='nav' else number-1)
            if kind=='pads': pixel=pixel_offset+local
            else:
                led=f'LED{local+1}'
                if led not in rgb: errors.append(f'{port}.{physical} has no {led} in RGB route'); pixel=255
                else: pixel=pixel_offset+rgb.index(led)
            if pixel in seen_pixel: errors.append(f'duplicate pixel {pixel}')
            seen_pixel.add(pixel); pixels.append((wire_name,pixel)); baseline.append((wire_name,index,bit,pixel))
        pixel_offset += (16 if kind=='pads' else len(rgb))
    expected=58
    if len(baseline)!=expected: errors.append(f'baseline buttons {len(baseline)} != {expected}')
    pushes=[]; enc_board=manifest['board_types']['encoders']
    enc_bits=sum((r['bits'] for r in enc_board['registers']),[])
    for physical,wire_name in cfg['encoders']['optional_pushes'].items():
        if physical not in enc_bits: errors.append(f'ENC.{physical} absent from manifest'); continue
        pushes.append((wire_name,8,enc_bits.index(physical)))
    rotations=[]
    for physical,wire_name in cfg['encoders']['rotations'].items():
        if physical=='DATA': rotations.append((wire_name,4,5,False))
        else:
            a=enc_bits.index(physical+'_A'); b=enc_bits.index(physical+'_B')
            rotations.append((wire_name,a,b,True))
    if len(pushes)!=8 or len(rotations)!=9: errors.append('encoder inventory incomplete')
    if pixel_offset != manifest['assembly']['sk6812_count'] or seen_pixel != set(range(58)):
        errors.append('addressable destination mapping is not exactly 0..57')
    if errors: raise ValueError('\n'.join(errors))
    baseline.sort(key=lambda x: enum_value(x[0])); pushes.sort(key=lambda x:enum_value(x[0])); rotations.sort(key=lambda x:enum_value(x[0]))
    fingerprint=hashlib.sha256(SOURCE.read_bytes()).hexdigest()
    b=',\n'.join(f'  PhysicalButton{{0x{enum_value(w):04x},{p},{bit},false,{pix}}} /* {w} */' for w,p,bit,pix in baseline)
    ps=',\n'.join(f'  PhysicalButton{{0x{enum_value(w):04x},{p},{bit},true,255}} /* {w} */' for w,p,bit in pushes)
    rs=',\n'.join(f'  PhysicalEncoder{{0x{enum_value(w):04x},{8 if enc else 4},{a},{b}}} /* {w} */' for w,a,b,enc in rotations)
    return f'''#pragma once
// GENERATED from reference_mapping.candidate.json; candidate is NOT owner-approved.
#include "controller_v2_wire.h"
#include <array>
#include <cstdint>
namespace ng::mapping {{
inline constexpr char status[]="{cfg['status']}";
inline constexpr char sha256[]="{fingerprint}";
struct PhysicalButton {{ uint16_t wire; uint8_t port,bit; bool active_high; uint8_t pixel; }};
struct PhysicalEncoder {{ uint16_t wire; uint8_t port,a,b; }};
inline constexpr std::array<PhysicalButton,58> baseline_buttons={{{{\n{b}\n}}}};
inline constexpr std::array<PhysicalButton,8> optional_pushes={{{{\n{ps}\n}}}};
inline constexpr std::array<PhysicalEncoder,9> encoders={{{{\n{rs}\n}}}};
inline constexpr bool owner_approved=false;
}} // namespace ng::mapping
'''

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('--check',action='store_true'); args=ap.parse_args()
    try: content=render()
    except (ValueError,KeyError,TypeError) as e: print(f'production mapping invalid: {e}',file=sys.stderr); return 1
    if args.check:
        if not OUTPUT.exists() or OUTPUT.read_text()!=content:
            print('stale generated production mapping',file=sys.stderr); return 1
        print('production candidate mapping: valid and generated header fresh'); return 0
    OUTPUT.write_text(content); print(f'wrote {OUTPUT}'); return 0
if __name__=='__main__': raise SystemExit(main())
