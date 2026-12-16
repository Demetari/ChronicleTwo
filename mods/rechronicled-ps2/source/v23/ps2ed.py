import sys
sys.argv=['x','PS2 Edition']
src=open('/workspace/ct023/logo/edit.py').read().split('import sys\n# find bbox')[0].replace("S='/workspace/ct023/logo/'","S='/workspace/x23/'")
exec(src)
s=sig(30); W,H=s.size; print('text',W,H)
edit('title_title1.img',0xd0,((512-W)//2,236),30)
