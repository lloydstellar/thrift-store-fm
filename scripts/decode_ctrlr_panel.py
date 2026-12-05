#!/usr/bin/env python3
"""Decode a Ctrlr panel (.bpanelz, a zlib-compressed JUCE binary ValueTree) to JSON.

Usage: python3 -I scripts/decode_ctrlr_panel.py <panel.bpanelz> <out.json>
"""
import sys,zlib,struct,json
def cint(b,p):
    n=b[p]; p+=1; neg=n&0x80; n&=0x7f
    v=int.from_bytes(b[p:p+n],'little'); p+=n
    return (-v if neg else v),p
def cstr(b,p):
    e=b.index(0,p); return b[p:e].decode('utf-8','replace'),e+1
def var(b,p):
    size,p=cint(b,p)
    if size==0: return None,p
    end=p+size; m=b[p]; d=b[p+1:end]
    if m==1: v=struct.unpack('<i',d[:4])[0]
    elif m==2: v=True
    elif m==3: v=False
    elif m==4: v=struct.unpack('<d',d[:8])[0]
    elif m==5: v=d.rstrip(b'\0').decode('utf-8','replace')
    elif m==6: v=struct.unpack('<q',d[:8])[0]
    elif m==8: v={'binary':len(d)}
    else: v={'marker':m,'len':len(d)}
    return v,end
def tree(b,p):
    t,p=cstr(b,p); n,p=cint(b,p); props={}
    for _ in range(n):
        k,p=cstr(b,p); v,p=var(b,p); props[k]=v
    c,p=cint(b,p); kids=[]
    for _ in range(c):
        k,p=tree(b,p); kids.append(k)
    return {'type':t,'props':props,'children':kids},p
raw=open(sys.argv[1],'rb').read()
try: raw=zlib.decompress(raw)
except Exception: raw=zlib.decompress(raw,47)
t,p=tree(raw,0)
print(f"decoded {p} of {len(raw)} bytes",file=sys.stderr)
json.dump(t,open(sys.argv[2],'w'),indent=1)
