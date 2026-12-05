import sys
sys.path.insert(0,sys.argv[1])
from dis65c02 import *
rom=open(sys.argv[2],'rb').read(); mem=Mem(rom,int(sys.argv[3]))
a=int(sys.argv[4],16); end=int(sys.argv[5],16)
while a<end:
    d=decode(mem,a)
    if d is None: print("  %04X  %02X        .db"%(a,mem.b(a))); a+=1; continue
    c,m,md,n,ops=d
    print("  %04X  %-9s %s"%(a," ".join("%02X"%mem.b(a+i) for i in range(n)),fmt(a,c,m,md,ops))); a+=n
