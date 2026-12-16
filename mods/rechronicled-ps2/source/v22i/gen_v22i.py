# 22i = 22h + drop/ABS landing fix (CPullItem: wider poly gather, monster ground mask, below-floor rescue)
import struct,json,hashlib
from keystone import *
D=0xFFF80; b=bytearray(open('SCUS_22h.elf','rb').read())
def w(va): return struct.unpack_from('<I',b,va-D)[0]
P=[]
def put(va,new,old):
    assert w(va)==old,(hex(va),hex(w(va))); P.append([va-D,new,old]); struct.pack_into('<I',b,va-D,new)
ks=Ks(KS_ARCH_MIPS,KS_MODE_MIPS32|KS_MODE_LITTLE_ENDIAN)
def asm(src,addr):
    e,_=ks.asm(".set noreorder\n"+src,addr); return [struct.unpack_from('<I',bytes(e),i)[0] for i in range(0,len(e),4)]
HA=0x10657C   # dead sceDevFont body (no callers), after R5
HB=0x10658C
ha=asm("lw $v1,4($s1)\nsw $v1,0x78($s1)\njr $ra\naddiu $v1,$zero,0x708",HA)
hb=asm("""
lwc1 $f0,4($s2)
lwc1 $f1,0x78($s2)
lwc1 $f2,0x54($sp)
c.lt.s $f2,$f1
nop
bc1f L1
mov.s $f3,$f1
mov.s $f3,$f2
L1:
lui $at,0x4220
mtc1 $at,$f2
nop
sub.s $f3,$f3,$f2
c.lt.s $f0,$f3
nop
bc1f L2
nop
swc1 $f1,4($s2)
sw $zero,0x10($s2)
sw $zero,0x14($s2)
sw $zero,0x18($s2)
addiu $v1,$zero,3
sw $v1,0x7c($s2)
L2:
lh $v1,0x40($s2)
jr $ra
addiu $v1,$v1,-1
""",HB)
assert len(ha)==4 and HB+4*len(hb)<=0x10662C,(len(hb))
for i,x in enumerate(ha): put(HA+4*i,x,w(HA+4*i))
for i,x in enumerate(hb): put(HB+4*i,x,w(HB+4*i))
put(0x1B91E4,0x0C000000|(HA>>2),0x24030708)   # SetItem: remember spawn height at +0x78
put(0x1B8580,0x0C000000|(HB>>2),0x86430040)   # Step falling: below-floor rescue
put(0x1B8584,0,0x2463ffff)
put(0x1B8360,0x24050A01,0x24050281)           # scratch 0x281 -> 0xA01 qwords (BuffWorkData has 0x2710)
put(0x1B83D4,0x24070200,0x24070080)           # gather up to 512 polys (was 128)
open('SCUS_22i.elf','wb').write(b); json.dump(P,open('elf_patches_v22i_delta.json','w'))
c=0
for (x,) in struct.iter_unpack('<I',bytes(b[:len(b)//4*4])): c^=x
print('total',len(P),hashlib.md5(b).hexdigest(),'%08X'%c)
