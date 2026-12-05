"""Extract the 100 preset voice records from the PSS-480/580 program ROM (XE418C0).

Usage: python3 -I extract_voices.py <program_rom.bin> <voice_names.txt> <out.csv>
Record layout = PSSx80 sysex VMEM bytes 1..32 (byte 0 'BANK' is not stored in ROM).
Field names follow PSS-Revive (units/untPSSx80Voice.pas, VMEMtoVCED).
"""
import sys, csv, re
TABLE = 0x0EACB  # file offset; CPU address $6ACB with bank 3 mapped at $4000
rom = open(sys.argv[1], "rb").read()
names = {}
for line in open(sys.argv[2], encoding="utf-8", errors="replace"):
    m = re.match(r"^\s*(\d\d)\s{2,}(.+?)\s{2,}", line)
    if m and int(m.group(1)) not in names:
        names[int(m.group(1))] = m.group(2).strip()
cols = ["voice", "name", "file_offset", "raw_hex"]
f = ["M_DT1", "M_MUL", "C_DT1", "C_MUL", "M_TL", "M_TL_b7", "C_TL", "C_TL_b7", "M_LKS_HI", "M_LKS_LO",
     "C_LKS_HI", "C_LKS_LO", "M_RKS", "M_AR", "C_RKS", "C_AR", "M_AM_EN", "M_DT2", "M_D1R", "C_AM_EN", "C_DT2",
     "C_D1R", "M_SIN_TBL", "M_D2R", "C_SIN_TBL", "C_D2R", "M_D1L", "M_RR", "C_D1L", "C_RR", "FB", "FB_b76",
     "FB_b210", "PMS", "AMS", "PMS_AMS_b7", "PMS_AMS_b32", "RES17", "RES18", "RES19", "M_SRR", "M_SRR_hi",
     "C_SRR", "C_SRR_hi", "VDT", "RES23", "V", "S", "V_S_low6", "RES25_32_hex"]
w = csv.writer(open(sys.argv[3], "w", newline=""))
w.writerow(cols + f)
for v in range(100):
    o = TABLE + 32 * v
    r = rom[o:o + 32]
    b = [None] + list(r)  # b[i] == VMEM byte i
    row = [v, names.get(v, ""), "0x%05X" % o, r.hex()]
    row += [b[1] >> 4, b[1] & 15, b[2] >> 4, b[2] & 15, b[3] & 127, b[3] >> 7, b[4] & 127, b[4] >> 7,
            b[5] >> 4, b[5] & 15, b[6] >> 4, b[6] & 15, b[7] >> 6, b[7] & 63, b[8] >> 6, b[8] & 63,
            b[9] >> 7, (b[9] >> 6) & 1, b[9] & 63, b[10] >> 7, (b[10] >> 6) & 1, b[10] & 63,
            b[11] >> 6, b[11] & 63, b[12] >> 6, b[12] & 63, b[13] >> 4, b[13] & 15, b[14] >> 4, b[14] & 15,
            (b[15] >> 3) & 7, b[15] >> 6, b[15] & 7, (b[16] >> 4) & 7, b[16] & 3, b[16] >> 7, (b[16] >> 2) & 3,
            b[17], b[18], b[19], b[20] & 15, b[20] >> 4, b[21] & 15, b[21] >> 4, b[22] & 127, b[23],
            b[24] >> 7, (b[24] >> 6) & 1, b[24] & 63, bytes(b[25:33]).hex()]
    w.writerow(row)
print("wrote", sys.argv[3])
