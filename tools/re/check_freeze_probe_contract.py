"""Verify CPU freeze diagnostic layouts in a local image; never execute it."""
import argparse
import re
from pathlib import Path
from disasm import Image


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image',type=Path)
    args=parser.parse_args()
    image=Image(args.image)
    source=(Path(__file__).resolve().parents[2]/'src/framelab.cpp').read_text(encoding='utf-8')
    count=0
    for name,va in [('shaderContext',0x520440),('poseContext',0x8EEE04),('freezeContext',0x90ED98),
                    ('freezeRebuildContext',0x90D380),('freezeCopyContext',0x9A30F0),
                    ('freezeOpacityContext',0x99F6A0),('freezeEvalContext',0x9B5640),('modelDeltaContext',0x90ED67),
                    ('objectStatusContext',0x727542),('skinCallContext',0x9A6070),
                    ('skinOwnerContext',0x90CDA4),('skinGatherContext',0x99E5B2)]:
        match=re.search(r'\b'+name+r'\[\]\s*=\s*\{([^}]+)\}',source)
        assert match,name+' exists'
        expected=bytes(int(part.strip(),0) for part in match[1].split(',') if part.strip())
        assert image.read(va,len(expected))==expected,name+' exact native bytes'
        print('PASS',name,'exact native bytes');count+=1
    # Current frame getter is controller+8; the controller is geometry+168.
    for va,hex_bytes,label in [
        (0x99BE00,'8b442404d9448108c20400','native frame getter is controller +8'),
        (0x8EEDE7,'6a008d4c2414518d88a8000000','freeze code uses geometry +168 controller'),
        (0x520477,'8b0a8b71043bf77204','native override selection compares priority +4'),
        (0x532DBB,'898738010000','Drawable binds Object at +312'),
        (0x6FC243,'89bef4000000','Object binds Drawable at +244'),
        (0x99E580,'8b7424148b4e0c2b4e08','skinning upload borrows bone span at +8/+12'),
        (0x99E5F9,'d944cb40d958e0','evaluated signed visibility uploaded without conversion'),
        (0x99E619,'5668d87bd000688000000050','native GPU constant upload uses scratch palette'),
    ]:
        assert image.read(va,len(bytes.fromhex(hex_bytes)))==bytes.fromhex(hex_bytes),label
        print('PASS',label);count+=1
    # Native name/value tables, not the order in an extended MOD SDK schema.
    import struct
    for va,label,value in [(0xBE1168,b'DESTROYED',0),(0xBE17D8,b'UNDER_FROZEN',206),(0xBE0BD0,b'USER_6',288)]:
        pointer,enum=struct.unpack('<II',image.read(va,8))
        assert enum==value and image.read(pointer,len(label)+1)==label+b'\0'
        print('PASS native enum',label.decode(),value);count+=1
    print(f'freeze probe native contract: {count} passed; no game execution')


if __name__=='__main__':
    main()
