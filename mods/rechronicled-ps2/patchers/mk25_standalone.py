# 0.0.0.25 standalone patcher (PS2 ISO mod). usage: python mk25_standalone.py SRC_24.iso DST.iso
# ELF-only patch (L3 7-step minimap rotation + dimming). Writes DST.partial, verifies, renames. Never touches SRC.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('eNqNmL1yLjcIhm/F49oFIH7Tp89M0mVS2D7OTWRy7wFpV/vrPek8Qmjh5RHo8z+vv7/+8vKqn/jVgH4ohrp+0KdGvFOjD2P4+PE3vL69vP5RG78+P72Rg2mjHw3w/f3zs319ffCHUnsXqY2/5cY//3SN3PP2Am8vCtysEcBfby9jXfs6ARopm67rnItInh4YyE48PZgXCwKohodvTrlKyCFhDfOD1ARzl23OkqtOkh/FJkw81/XoadjUDWy1a4bjrRSpr7NDxDTliopFq+y8gaLJtHnP7ujgpYNq6VaqHAPxPI2CXVLRuAnEK0UgiOZ1DgogT2OsIp/CCO1qGYqR2cnLoPRP9SlMZcjqIagyN/DIIk+AQFOdBu8VlfwAYJWKMifhNRnrNQjIYMQq1ap+VsNobijZM+eUIHDSgfMDBLd0GJVKTZONRAMmJNvBxQe5NQgXvUHFFh4XQqJNz6Z7CU7lMYaRpkIUEqfqWLE5kowq/aHu1ukE1BTD9FolE7rCYnIu3SUThaMWM6VtB88CWztntCB6zsTqokjkDZd2Bsb0FjPrYFNjzosSZ6cB9sbCFbNCWyNP9OZ6h1vh3UQFpRf1glvo7DF7yhzGYoKutlHWNvsSGubVV7/i5gvnKatzrLQ1WD/snfOBsd41Jkfd0ZafmYZesABik6ivHGrjhTkTCiUG1xo53XQXbzRwIIUmdK2SF+CaLRAKxLN35zvIHEHbXSZFeBNP7SN4y4hgbliCOiRSgRAI2jWJ3nlX8flEjVfajO2mt/ZOnJ0yMx3t++ToRxkuuHkRnqq7R+Z7g5sX5muqcsWt99873DrpI9kFNfZp8129+Qa1YhyNRbDZJK1t5lIr75dVpJ2ommY7/QMGUY36TRw7cq7l5Zw7eHdGkc3ZzySm2XcHnJGMjvriXAKdyhm43FzOm8LnWRmjP5kBYXO+FjV6Y08o8mI0uXj7Mg2q+a6LnfdItbI+5X0OqHDPGx5d2D0iwctMIy+Fb4Lp3TzlzYCbXrx9GI36g+HCV3Tmm4Go90l+ASzGo0MSpLvpGaO+ltdR0P0KWowbgFhcrJMnadPtBJ9X/a6vhfWGmlOSkoBJm/q0L22LwTyRkOnog/tMhkcZk5B0npXaLfaSV8XBNmUrnVItuQOJFjOloMPBCOTTKXQ7lMYo5Sz5yDabO8A4FKm1Nhc77JCD1Pt0Ti8nxeVFWBtKmGzteQNovMz2IeWGEaf2uXdrr7ASDeyvlR5VjgZfzcsTZsuk1nghj8ix3ZxJo3ul6NiLsOTqM+o+QZNKA51PDtbp33HNN/T25tIpEy9t6/xNXl95nOWNKWBxLqkP9R6csz079gyjd9bG0lrM5HN4zG/JnMiSRd3CV/iJAMpHAUYWssna5+xBgMRYpn+RvQgwgson6rTpMjab47rm34hSEO6yzxgc50Gd4uyRyMy0BrE267Qvz/FLAOtzfM1+HwkCbJn79GbguYEPmZ8ixv6KGJmfelIake5e8mVYCnXoQbleVT3mL1Nk7Bhv1V+LMA+d/XrXdiodXFjx7LY07qRE3b/hiC10tRNesSJ2frJnRPRo76P/wT5G4IOdH79PsLdH/zOyJ0EXIHKstu375Cf/tPdXz/f2ttfnzs7yaBffxXdnX18m39rjMX4FebQ7sD/a6Sd280d9ore/b+0Jpj3bWfnRro/6Gv7k+4j+lF/+znvUN/l9rH8+vR75sXqzfGPPDa+//q//Av37H1aBukU=')))
S=2048
SRC,DST=sys.argv[1],sys.argv[2]; assert not os.path.exists(DST) and not os.path.exists(DST+'.partial') and os.path.abspath(SRC)!=os.path.abspath(DST)
E=[]
def isofile(f,name):
  f.seek(16*S+156); r=f.read(34); lba,sz=struct.unpack_from('<I',r,2)[0],struct.unpack_from('<I',r,10)[0]
  f.seek(lba*S); d=f.read(sz); i=0
  while i<len(d):
    l=d[i]
    if l==0: i=(i//S+1)*S; continue
    if d[i+33:i+33+d[i+32]].decode('latin1').split(';')[0]==name: return struct.unpack_from('<I',d,i+2)[0]*S,struct.unpack_from('<I',d,i+10)[0]
    i+=l
  raise SystemExit('not found '+name)
with open(SRC,'rb') as f:
  base,esz=isofile(f,'SCUS_972.13'); DAT,_=isofile(f,'DATA.DAT'); assert DAT==2828*S,DAT
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 24 ISO (ELF differs)'
  NW={}
  for n,o,s in E:
    f.seek(DAT+o); a=bytearray(f.read(s)); h=hashlib.md5(a).hexdigest(); tgt,srcs=D['M'][n]
    if h==tgt: print(n,'already target'); NW[n]=bytes(a); continue
    assert h in srcs,(n,h)
    for i,b in srcs[h]: a[i]=b
    assert hashlib.md5(a).hexdigest()==tgt,n; NW[n]=bytes(a); print(n,'ok ->',tgt)
  f.seek(base); el=bytearray(f.read(esz))
  for o,n,ol in D['P']: assert struct.unpack_from('<I',el,o)[0]==ol,hex(o); struct.pack_into('<I',el,o,n)
  assert hashlib.md5(el).hexdigest()==D['T']; el=bytes(el); print('elf ok ->',D['T'])
tmp=DST+'.partial'; shutil.copyfile(SRC,tmp)
with open(tmp,'r+b') as f:
  for n,o,s in E: f.seek(DAT+o); f.write(NW[n])
  f.seek(base); f.write(el)
  f.flush(); os.fsync(f.fileno())
  for n,o,s in E: f.seek(DAT+o); assert f.read(s)==NW[n],n
  f.seek(base); assert hashlib.md5(f.read(esz)).hexdigest()==D['T']
assert os.path.getsize(tmp)==os.path.getsize(SRC)
os.replace(tmp,DST)
h=hashlib.md5()
with open(DST,'rb') as f:
  for b in iter(lambda:f.read(1<<24),b''): h.update(b)
print('ISO MD5',h.hexdigest(),os.path.getsize(DST))
