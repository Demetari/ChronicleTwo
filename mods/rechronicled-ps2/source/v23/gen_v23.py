# 23 = 22i + monster friendly fire (monster hitboxes also hit other monsters; targeting unchanged)
import struct,json,hashlib
from keystone import *
D=0xFFF80; b=bytearray(open('SCUS_22i.elf','rb').read())
def w(va): return struct.unpack_from('<I',b,va-D)[0]
P=[]
def put(va,new,old):
    assert w(va)==old,(hex(va),hex(w(va))); P.append([va-D,new,old]); struct.pack_into('<I',b,va-D,new)
ks=Ks(KS_ARCH_MIPS,KS_MODE_MIPS64|KS_MODE_LITTLE_ENDIAN)
def asm(src,addr):
    e,_=ks.asm(".set noreorder\n"+src,addr); return [struct.unpack_from('<I',bytes(e),i)[0] for i in range(0,len(e),4)]
C=0x105B08  # sceDevConsMessage/Frame bodies: no callers outside themselves (refs only from .symtab)
src="""
FA:
lw $v0,0x24($s2)
lw $t0,0x80($v0)
ori $t0,$t0,4
sw $t0,0x80($v0)
addiu $t1,$s5,0x18
addiu $t2,$zero,1
sllv $t2,$t2,$t1
ld $t3,0x18($v0)
or $t3,$t3,$t2
jr $ra
sd $t3,0x18($v0)
FS:
addiu $sp,$sp,-0x10
sw $ra,0($sp)
jal 0x1ba840
nop
addiu $t0,$zero,0x7fff
beqz $v0,S1
nop
lw $t1,0x80($v0)
addiu $t2,$zero,6
bne $t1,$t2,S1
nop
lh $t0,0x12e2($s0)
S1:
sh $t0,0x135c($s0)
lw $ra,0($sp)
jr $ra
addiu $sp,$sp,0x10
FR:
lh $t0,0x135c($s0)
addiu $t1,$zero,0x7fff
beq $t0,$t1,R1
nop
beqz $s1,R1
nop
lw $t2,0x80($s1)
addiu $t3,$zero,6
bne $t2,$t3,R1
nop
sh $t0,0x12e2($s0)
sh $t1,0x135c($s0)
R1:
lw $v1,0x160($sp)
jr $ra
addiu $v1,$v1,4
"""
c=asm(src,C); assert C+4*len(c)<=0x105D90,len(c)
FA=C; FS=C+44; FR=FS+4*16
for i,x in enumerate(c): put(C+4*i,x,w(C+4*i))
put(0x1E00B4,0x0C000000|(FA>>2),0x8E420024)
put(0x1DE204,0x0C000000|(FS>>2),0x0C06EA10)
put(0x1DF4C0,0x0C000000|(FR>>2),0x8FA30160)
put(0x1DF4C4,0,0x24630004)
open('SCUS_23.elf','wb').write(b); json.dump(P,open('elf_patches_v23_delta.json','w'))
x=0
for (y,) in struct.iter_unpack('<I',bytes(b[:len(b)//4*4])): x^=y
print('total',len(P),len(c),hashlib.md5(b).hexdigest(),'%08X'%x)
