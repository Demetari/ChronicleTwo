# 22h = 22g + synth roll fair (high bits) + steady synth/spectrum preview
import struct,json,hashlib
D=0xFFF80; b=bytearray(open('SCUS_22g.elf','rb').read())
def w(va): return struct.unpack_from('<I',b,va-D)[0]
P=[]
def put(va,new,old):
    assert w(va)==old,(hex(va),hex(w(va))); P.append([va-D,new,old]); struct.pack_into('<I',b,va-D,new)
R4=0x10652C  # dead sceDevFont tail (no callers)
helper=[0x27bdfff0,0xafbf0000,0x0c04a0ea,0,0x8fbf0000,0x00021402,0x30420003,0x03e00008,0x27bd0010]
assert 0x0c04a0ea==0x0C000000|(0x1283A8>>2)
for i,x in enumerate(helper): put(R4+4*i,x,w(R4+4*i))
put(0x245D50,0x0C000000|(R4>>2),0x0c0941b0)   # jal GetRandI(4) -> jal R4 ((rand()>>16)&3)
put(0x245DC4,0,0x25290001); put(0x245EE0,0,0x25290001)  # freeze preview counters -> steady phase 0
open('SCUS_22h.elf','wb').write(b); json.dump(P,open('elf_patches_v22h_delta.json','w'))
c=0
for (x,) in struct.iter_unpack('<I',bytes(b[:len(b)//4*4])): c^=x
print(len(P),hashlib.md5(b).hexdigest(),'%08X'%c)
# ---- steering 7:12/7:14 additions ----
b=bytearray(open('SCUS_22h.elf','rb').read())
R5=0x106550
r5=[0x27bdfff0,0xafbf0000,0x0c04a0ea,0,0x40034800,0x00021202,0x00431026,0x00021042,0x8fbf0000,0x03e00008,0x27bd0010]
for i,x in enumerate(r5): put(R5+4*i,x,w(R5+4*i))
assert R5+4*len(r5)<=0x10662C
put(0x20A858,0x0C000000|(R5>>2),0x0c04a0ea)   # guest pool roll: rand^Count
put(0x20A9FC,0x0C000000|(R5>>2),0x0c04a0ea)   # pick which loaded guest: rand^Count
put(0x20A938,0xad2a0028,0xad2a0004)            # guest id list moved to STATE+0x28 (6 slots)
put(0x20AA20,0x8d050028,0x8d050004)
put(0x2477BC,0x8d6c0028,0x8d6c0004)
put(0x20AC44,6,1)                              # MAX_GUEST 1 -> 6
for k in range(6): put(0x20AC58+4*k,0,w(0x20AC58+4*k))
put(0x20AA70,0x00005025,w(0x20AA70)); put(0x20AA74,0,w(0x20AA74))  # guest stats from floor refer 0 (not random host)
nm=b'Jester Reaper\x00'; o=0x34888c
assert bytes(b[o-D+0:o-D+10])==b'RSF Joker\x00' if False else bytes(b[o-0xFFF80:o-0xFFF80+10])==b'RSF Joker\x00'
for i in range(0,16,4):
    new=struct.unpack('<I',(nm+b'\0'*16)[i:i+4])[0]; put(o+i,new,w(o+i))
open('SCUS_22h.elf','wb').write(b)
c=0
for (x,) in struct.iter_unpack('<I',bytes(b[:len(b)//4*4])): c^=x
json.dump(P,open('elf_patches_v22h_delta.json','w'))
print('total',len(P),hashlib.md5(b).hexdigest(),'%08X'%c)
