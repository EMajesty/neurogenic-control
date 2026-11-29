#!/usr/bin/env python3
"""Bounded Linux smoke client for the production binary CDC interface."""
import argparse, struct, sys, time

MAGIC=b'NG'; MAX_PAYLOAD=256
HELLO,HELLO_REPLY,CAPABILITIES,STATE_SYNC,HEARTBEAT,INVENTORY,INPUT_STATE,LED_RENDER=1,2,3,9,10,13,14,15

def crc16(data):
    value=0xffff
    for byte in data:
        value ^= byte<<8
        for _ in range(8): value=((value<<1)^0x1021)&0xffff if value&0x8000 else (value<<1)&0xffff
    return value

def encode(msg,sequence,payload=b''):
    if len(payload)>MAX_PAYLOAD: raise ValueError('payload exceeds 256 bytes')
    body=struct.pack('<2sBBHI',MAGIC,1,msg,len(payload),sequence)+payload
    return body+struct.pack('<H',crc16(body))

class Decoder:
    def __init__(self): self.data=bytearray(); self.invalid=0
    def feed(self,data):
        self.data.extend(data)
        if len(self.data)>536: del self.data[:-536]; self.invalid+=1
    def pop(self):
        while len(self.data)>=2 and self.data[:2]!=MAGIC: del self.data[0]; self.invalid+=1
        if len(self.data)<10:return None
        _,major,msg,size,seq=struct.unpack('<2sBBHI',self.data[:10])
        if major!=1 or size>MAX_PAYLOAD: del self.data[:2]; self.invalid+=1; return None
        total=12+size
        if len(self.data)<total:return None
        raw=bytes(self.data[:total]);del self.data[:total]
        if crc16(raw[:-2])!=struct.unpack('<H',raw[-2:])[0]:self.invalid+=1;return None
        return msg,seq,raw[10:-2]

class Client:
    def __init__(self,serial,timeout=1.0):self.serial=serial;self.timeout=timeout;self.seq=1;self.decoder=Decoder();self.generation=1
    def send(self,msg,payload=b''):self.serial.write(encode(msg,self.seq,payload));self.seq=(self.seq+1)&0xffffffff
    def receive(self,want):
        end=time.monotonic()+self.timeout
        while time.monotonic()<end:
            packet=self.decoder.pop()
            if packet:
                if packet[0]==want:return packet
                continue
            data=self.serial.read(64)
            if data:self.decoder.feed(data)
        raise TimeoutError(f'timed out waiting for message {want}')
    def negotiate(self,minor=4):
        self.send(HELLO,bytes((1,minor)));reply=self.receive(HELLO_REPLY)
        payload=reply[2];actual=payload[1];identity=payload[4:4+payload[2]].decode('ascii','replace')
        self.send(CAPABILITIES);caps=struct.unpack('<I',self.receive(CAPABILITIES)[2])[0]
        self.send(INVENTORY);inventory=self.receive(INVENTORY)[2]
        self.send(STATE_SYNC,struct.pack('<I',self.generation));snapshot=self.receive(INPUT_STATE)
        return {'minor':actual,'identity':identity,'capabilities':caps,'inventory':inventory.hex(),'snapshot':snapshot}
    def sync(self):self.send(STATE_SYNC,struct.pack('<I',self.generation));return self.receive(INPUT_STATE)
    def led(self,wire,rgb,brightness,mode=1,period=0):self.send(LED_RENDER,struct.pack('<HIBBH',wire,rgb,brightness,mode,period))

def main(argv=None):
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--device',required=True,help='explicit /dev/ttyACM path');p.add_argument('--timeout',type=float,default=1.0)
    sub=p.add_subparsers(dest='command',required=True);sub.add_parser('info');sub.add_parser('snapshot');sub.add_parser('monitor');off=sub.add_parser('off');led=sub.add_parser('led');led.add_argument('--enable-illumination',action='store_true',required=True);led.add_argument('--wire-id',type=lambda x:int(x,0),required=True);led.add_argument('--rgb',type=lambda x:int(x,0),required=True);led.add_argument('--brightness',type=int,default=32)
    a=p.parse_args(argv)
    try: import serial
    except ImportError: p.error('pyserial is required (available in the Nix development shell)')
    with serial.Serial(a.device,115200,timeout=min(a.timeout,0.1),write_timeout=a.timeout) as port:
        client=Client(port,a.timeout);info=client.negotiate();print(f"identity={info['identity']} protocol=1.{info['minor']} capabilities=0x{info['capabilities']:08x} inventory={info['inventory']}")
        if a.command=='snapshot': print(info['snapshot'][2].hex())
        elif a.command=='off':
            for wire in list(range(0x100,0x120))+list(range(0x130,0x136))+list(range(0x140,0x14a))+list(range(0x150,0x15a))+list(range(0x120,0x128)):client.led(wire,0,0,0)
            print('authoritative off requests sent')
        elif a.command=='led':
            if not 0<=a.rgb<=0xffffff or not 0<=a.brightness<=255:p.error('RGB/brightness out of range')
            client.led(a.wire_id,a.rgb,a.brightness);print('bounded LED_RENDER sent; physical output still depends on firmware commissioning gate')
        elif a.command=='monitor':
            try:
                while True:
                    data=port.read(64)
                    if data:client.decoder.feed(data)
                    packet=client.decoder.pop()
                    if packet:print(f'type={packet[0]} sequence={packet[1]} payload={packet[2].hex()}')
                    client.send(HEARTBEAT,struct.pack('<Q',int(time.monotonic()*1000)));time.sleep(.5)
            except KeyboardInterrupt: pass
    return 0
if __name__=='__main__':raise SystemExit(main())
