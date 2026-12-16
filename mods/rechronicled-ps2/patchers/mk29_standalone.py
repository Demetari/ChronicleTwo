# 0.0.0.29 standalone patcher (PS2 ISO mod). usage: python mk29_standalone.py SRC_28.iso DST.iso
# ELF-only patch on top of 0.0.0.28 (lock-on gaiji icons for tougher variants: Brute=[protector] shield, Fury=[weapon] sword; Gilda HUD right-aligned to x=608,y=28 of the 640x448 2D space via CalcDrawWH). Writes DST.partial, verifies, renames. Never touches SRC.
import sys,struct,hashlib,json,os,zlib,base64,ctypes,shutil
try: k=ctypes.windll.kernel32;k.SetPriorityClass(k.GetCurrentProcess(),0x40)
except Exception: pass
D=json.loads(zlib.decompress(base64.b64decode('eNptVbuOG0kM/BVB8QZ8NR+XX2jggHNmOFg99icM//sVe0Y98kmbbGvI5rCKVZxf53/Pf53OnBk5zL/4Kk6Xm/GXKF9CIy+f1/vt/HE6/92J+uXXz09x8evX/TOZL5JkNxLk6a28E7934vV6G+MmfMv7/ZIXqvudLfl6oWGkce3Ef5D440eQltnHyYSHxKixjqk/P04z7oiLp+mwOo4pW9zI8uPkPrjIBXEn01CTFR+CS2VuBZxdgIQcVWkl+OOhlc8CpjnGKuA0XyDDefZiVFlE6ithPmUSDu8KOLMDDNnKQI8xIiRcpau5V1SueOChDoAYaTiyGn445SOeNPsauBW5YeThdsQXcCekSmBKFb46zOyinINGfZwW8pq99ENtkEzkgbYO6I0mtTITk8nwKMUA9yjPVz3YxHW2wjgx0JVgB52TZK70YFnxfKZzniMlAf2RwfJM59Zi1sDvleFPfHaTEjE8HxhZ6InP2QMQR+aK41Kzy+IOvMe92dsQqiqpV055DlIYmTr4IJUbCGbtUEvl3jGKy0poriRDgbu1+0JrG0JKFEbzLvbKq211QzLV4g2xY/YGzPiTd7zOcRSe59DMd7zuggjtBN01x4ctphee8G/E5gGzNb/DFH9DcMweIzm3KW/8xgIZPuOwlPZx3WsviCmald15kDespauz6XKoGG+MXXbFutzEDXivbNC1qjJh+Sw7cc1+aMAvOq2LoWbQmtA0uSMKbNHywiT2fWXSrmjuqXXWvKUSjH3EJ28jPSH7l8tTdSLYYFMcqBb+6Ev4f32hE7AQseJ+AH969YNSkSl0Msci5F1Y0aVWQjOHTRpW+ZCVh6xw9poytCbcouGUKHhk3Vf5A/uLqmS6HAgUn5p9qalormUsbQ5sJIY86FVUYu/dKq1nzl6P2IW6KR67lpdcZeq5Bpjhbe/17iB8ElYCSg+TwqIZY34ysDRgD18J+zzItv+2eJ8OcrX5tdJV+yC+XwjPxcAKbklqawjFFy+tqCZvAkrFEDfhhlvodkx8iFx/IuH8DR/PX79//wcJv5pi')))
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
  f.seek(base); h=hashlib.md5(f.read(esz)).hexdigest(); print('src elf',h); assert h==D['E'],'source is not the 28 ISO (ELF differs)'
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
