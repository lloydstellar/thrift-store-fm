# Minimal WDC/Rockwell 65C02 recursive-descent disassembler (static analysis only)
import sys
MODES={'imp':1,'acc':1,'imm':2,'zp':2,'zpx':2,'zpy':2,'izx':2,'izy':2,'izp':2,'abs':3,'abx':3,'aby':3,'ind':3,'iax':3,'rel':2,'zpr':3}
T={}
def op(c,m,mode): T[c]=(m,mode)
groups={
'ORA':[(0x09,'imm'),(0x05,'zp'),(0x15,'zpx'),(0x0d,'abs'),(0x1d,'abx'),(0x19,'aby'),(0x01,'izx'),(0x11,'izy'),(0x12,'izp')],
'AND':[(0x29,'imm'),(0x25,'zp'),(0x35,'zpx'),(0x2d,'abs'),(0x3d,'abx'),(0x39,'aby'),(0x21,'izx'),(0x31,'izy'),(0x32,'izp')],
'EOR':[(0x49,'imm'),(0x45,'zp'),(0x55,'zpx'),(0x4d,'abs'),(0x5d,'abx'),(0x59,'aby'),(0x41,'izx'),(0x51,'izy'),(0x52,'izp')],
'ADC':[(0x69,'imm'),(0x65,'zp'),(0x75,'zpx'),(0x6d,'abs'),(0x7d,'abx'),(0x79,'aby'),(0x61,'izx'),(0x71,'izy'),(0x72,'izp')],
'STA':[(0x85,'zp'),(0x95,'zpx'),(0x8d,'abs'),(0x9d,'abx'),(0x99,'aby'),(0x81,'izx'),(0x91,'izy'),(0x92,'izp')],
'LDA':[(0xa9,'imm'),(0xa5,'zp'),(0xb5,'zpx'),(0xad,'abs'),(0xbd,'abx'),(0xb9,'aby'),(0xa1,'izx'),(0xb1,'izy'),(0xb2,'izp')],
'CMP':[(0xc9,'imm'),(0xc5,'zp'),(0xd5,'zpx'),(0xcd,'abs'),(0xdd,'abx'),(0xd9,'aby'),(0xc1,'izx'),(0xd1,'izy'),(0xd2,'izp')],
'SBC':[(0xe9,'imm'),(0xe5,'zp'),(0xf5,'zpx'),(0xed,'abs'),(0xfd,'abx'),(0xf9,'aby'),(0xe1,'izx'),(0xf1,'izy'),(0xf2,'izp')],
'ASL':[(0x0a,'acc'),(0x06,'zp'),(0x16,'zpx'),(0x0e,'abs'),(0x1e,'abx')],
'ROL':[(0x2a,'acc'),(0x26,'zp'),(0x36,'zpx'),(0x2e,'abs'),(0x3e,'abx')],
'LSR':[(0x4a,'acc'),(0x46,'zp'),(0x56,'zpx'),(0x4e,'abs'),(0x5e,'abx')],
'ROR':[(0x6a,'acc'),(0x66,'zp'),(0x76,'zpx'),(0x6e,'abs'),(0x7e,'abx')],
'INC':[(0x1a,'acc'),(0xe6,'zp'),(0xf6,'zpx'),(0xee,'abs'),(0xfe,'abx')],
'DEC':[(0x3a,'acc'),(0xc6,'zp'),(0xd6,'zpx'),(0xce,'abs'),(0xde,'abx')],
'BIT':[(0x89,'imm'),(0x24,'zp'),(0x34,'zpx'),(0x2c,'abs'),(0x3c,'abx')],
'STX':[(0x86,'zp'),(0x96,'zpy'),(0x8e,'abs')],'STY':[(0x84,'zp'),(0x94,'zpx'),(0x8c,'abs')],
'STZ':[(0x64,'zp'),(0x74,'zpx'),(0x9c,'abs'),(0x9e,'abx')],
'LDX':[(0xa2,'imm'),(0xa6,'zp'),(0xb6,'zpy'),(0xae,'abs'),(0xbe,'aby')],
'LDY':[(0xa0,'imm'),(0xa4,'zp'),(0xb4,'zpx'),(0xac,'abs'),(0xbc,'abx')],
'CPX':[(0xe0,'imm'),(0xe4,'zp'),(0xec,'abs')],'CPY':[(0xc0,'imm'),(0xc4,'zp'),(0xcc,'abs')],
'TSB':[(0x04,'zp'),(0x0c,'abs')],'TRB':[(0x14,'zp'),(0x1c,'abs')],
'JMP':[(0x4c,'abs'),(0x6c,'ind'),(0x7c,'iax')],'JSR':[(0x20,'abs')],
}
for m,l in groups.items():
    for c,md in l: op(c,m,md)
for c,m in [(0x10,'BPL'),(0x30,'BMI'),(0x50,'BVC'),(0x70,'BVS'),(0x90,'BCC'),(0xb0,'BCS'),(0xd0,'BNE'),(0xf0,'BEQ'),(0x80,'BRA')]: op(c,m,'rel')
for c,m in [(0x00,'BRK'),(0x40,'RTI'),(0x60,'RTS'),(0x08,'PHP'),(0x28,'PLP'),(0x48,'PHA'),(0x68,'PLA'),(0x5a,'PHY'),(0x7a,'PLY'),(0xda,'PHX'),(0xfa,'PLX'),
            (0x18,'CLC'),(0x38,'SEC'),(0x58,'CLI'),(0x78,'SEI'),(0xb8,'CLV'),(0xd8,'CLD'),(0xf8,'SED'),(0x88,'DEY'),(0xc8,'INY'),(0xca,'DEX'),(0xe8,'INX'),
            (0x8a,'TXA'),(0x98,'TYA'),(0x9a,'TXS'),(0xa8,'TAY'),(0xaa,'TAX'),(0xba,'TSX'),(0xea,'NOP'),(0xcb,'WAI'),(0xdb,'STP')]: op(c,m,'imp')
for i in range(8):
    op(0x07+0x10*i,'RMB%d'%i,'zp'); op(0x87+0x10*i,'SMB%d'%i,'zp')
    op(0x0f+0x10*i,'BBR%d'%i,'zpr'); op(0x8f+0x10*i,'BBS%d'%i,'zpr')
C02_ONLY={0x80,0x5a,0x7a,0xda,0xfa,0x1a,0x3a,0x64,0x74,0x9c,0x9e,0x04,0x0c,0x14,0x1c,0x89,0x34,0x3c,0x7c,0x12,0x32,0x52,0x72,0x92,0xb2,0xd2,0xf2,0xcb,0xdb}|{0x07+0x10*i for i in range(8)}|{0x87+0x10*i for i in range(8)}|{0x0f+0x10*i for i in range(8)}|{0x8f+0x10*i for i in range(8)}

class Mem:
    def __init__(s,rom,bank):
        s.rom=rom; s.bank=bank
    def ok(s,a): return 0x4000<=a<=0xffff
    def off(s,a):
        if 0x8000<=a<=0xffff: return a-0x8000
        if 0x4000<=a<0x8000: return s.bank*0x4000+(a-0x4000)
        return None
    def b(s,a): return s.rom[s.off(a)]
def decode(mem,a):
    c=mem.b(a)
    if c not in T: return None
    m,md=T[c]; n=MODES[md]
    ops=[mem.b(a+i) for i in range(1,n)]
    return c,m,md,n,ops
def fmt(a,c,m,md,ops):
    if md in('imp',):return m
    if md=='acc':return m+' A'
    v8=ops[0] if ops else 0; v16=(ops[1]<<8|ops[0]) if len(ops)>1 else 0
    o2=ops[1] if len(ops)>1 else 0
    return {'imm':'%s #$%02X'%(m,v8),'zp':'%s $%02X'%(m,v8),'zpx':'%s $%02X,X'%(m,v8),'zpy':'%s $%02X,Y'%(m,v8),
     'izx':'%s ($%02X,X)'%(m,v8),'izy':'%s ($%02X),Y'%(m,v8),'izp':'%s ($%02X)'%(m,v8),'abs':'%s $%04X'%(m,v16),
     'abx':'%s $%04X,X'%(m,v16),'aby':'%s $%04X,Y'%(m,v16),'ind':'%s ($%04X)'%(m,v16),'iax':'%s ($%04X,X)'%(m,v16),
     'rel':'%s $%04X'%(m,(a+2+((v8^0x80)-0x80))&0xffff),'zpr':'%s $%02X,$%04X'%(m,v8,(a+3+((o2^0x80)-0x80))&0xffff)}[md]
def explore(mem,seeds):
    code={}; work=list(seeds); funcs=set(seeds); bad=[]
    while work:
        a=work.pop()
        while mem.ok(a) and a not in code:
            d=decode(mem,a)
            if d is None: bad.append(a); break
            c,m,md,n,ops=d
            code[a]=d
            nxt=a+n
            if md=='rel':
                t=(a+2+((ops[0]^0x80)-0x80))&0xffff; work.append(t)
            if md=='zpr':
                t=(a+3+((ops[1]^0x80)-0x80))&0xffff; work.append(t)
            if m=='JSR':
                t=ops[1]<<8|ops[0]; funcs.add(t); work.append(t)
            if m=='JMP' and md=='abs':
                t=ops[1]<<8|ops[0]; work.append(t); break
            if m in('RTS','RTI','BRA','STP','BRK') or (m=='JMP'): break
            a=nxt
    return code,funcs,bad
if __name__=='__main__':
    rom=open(sys.argv[1],'rb').read()
    bank=int(sys.argv[2]) if len(sys.argv)>2 else 0
    mem=Mem(rom,bank)
    vec=lambda o:rom[o]|rom[o+1]<<8
    seeds=[vec(0x7ffa),vec(0x7ffc),vec(0x7ffe)]
    # jump table at 0x8000 (file 0) and 0x4000 window
    a=0x8000
    while rom[a-0x8000]==0x4c: seeds.append(a); a+=3
    code,funcs,bad=explore(mem,seeds)
    print("instructions",len(code),"funcs",len(funcs),"bad stops",len(bad))
    c02=sum(1 for d in code.values() if d[0] in C02_ONLY); print("65C02-only opcodes used:",c02)
    import collections
    cnt=collections.Counter(T[d[0]][0] for d in code.values() if d[0] in C02_ONLY); print(cnt.most_common(20))
