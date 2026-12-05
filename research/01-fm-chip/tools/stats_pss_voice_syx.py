import sys,glob,os,collections
files=sorted(glob.glob(os.path.join(sys.argv[1],'*.syx')))
st=collections.defaultdict(collections.Counter)
for f in files:
    b=open(f,'rb').read()
    d=[(b[4+2*i]<<4)|b[5+2*i] for i in range(33)]
    st['b0 bank'][d[0]]+=1
    st['b3 bit7 (M TL msb)'][d[3]>>7]+=1
    st['b4 bit7 (C TL msb)'][d[4]>>7]+=1
    st['b15 bits7-6'][d[15]>>6]+=1
    st['b15 bits2-0'][d[15]&7]+=1
    st['b16 bit7'][d[16]>>7]+=1
    st['b16 bits3-2'][(d[16]>>2)&3]+=1
    for i in (17,18,19,23,25,26,27,28,29,30,31,32): st[f'b{i}'][hex(d[i])]+=1
    st['b20 hi'][d[20]>>4]+=1; st['b21 hi'][d[21]>>4]+=1
    st['b22 bit7'][d[22]>>7]+=1; st['b24 bits5-0'][d[24]&63]+=1
    st['PMS'][(d[16]>>4)&7]+=1; st['AMS'][d[16]&3]+=1
    st['M WS'][d[11]>>6]+=1; st['C WS'][d[12]>>6]+=1
    st['M DT2'][(d[9]>>6)&1]+=1; st['C DT2'][(d[10]>>6)&1]+=1
    st['M AMEN'][d[9]>>7]+=1; st['C AMEN'][d[10]>>7]+=1
    st['V'][d[24]>>7]+=1; st['S'][(d[24]>>6)&1]+=1
    st['C AR'][d[8]&63]+=1
for k,v in st.items(): print(k, dict(sorted(v.items(), key=lambda x:str(x[0]))))
