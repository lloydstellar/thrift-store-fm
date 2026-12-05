import sys
sys.path.insert(0,sys.argv[3])
from dis65c02 import *
rom=open(sys.argv[1],'rb').read()
mem=Mem(rom,int(sys.argv[2]))
vec=lambda o:rom[o]|rom[o+1]<<8
seeds=[vec(0x7ffa),vec(0x7ffc),vec(0x7ffe)]
a=0x8000
while rom[a-0x8000]==0x4c: seeds.append(a); a+=3
extra=[int(x,16) for x in sys.argv[5].split(',')] if len(sys.argv)>5 and sys.argv[5] else []
code,funcs,bad=explore(mem,seeds+extra)
out=open(sys.argv[4],'w')
for a in sorted(code):
    c,m,md,n,ops=code[a]
    lab=("\nsub_%04X:\n"%a) if a in funcs else ""
    out.write("%s  %04X  %-9s %s\n"%(lab,a," ".join("%02X"%mem.b(a+i) for i in range(n)),fmt(a,c,m,md,ops)))
print(len(code))
