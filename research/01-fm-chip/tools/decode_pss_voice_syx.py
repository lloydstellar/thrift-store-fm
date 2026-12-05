import re, sys, json, csv, os
src, outdir = sys.argv[1], sys.argv[2]
t = open(src, encoding='latin-1').read()
i = t.index('presets = {'); j = t.index('}\n\td = {', i) if '}\n\td = {' in t[i:] else t.index('d = {', i)
block = t[i:j]
rows = re.findall(r'\{([0-9,\s]+)\}', block)
presets = [[int(x) for x in r.replace(' ','').strip(',').split(',')] for r in rows]
assert len(presets) == 100, len(presets)
assert all(len(p) == 33 for p in presets)
names = """Synth Brass|Jazz Organ|Pipe Organ 1|Piano 1|Harpsichord 1|Electric Piano 1|Celesta|Vibraphone|Marimba 1|Steel Drum 1|Violin 1|Cello|Jazz Guitar|Rock Guitar 1|Wood Bass 1|Trumpet|Trombone|Horn|Soprano Sax|Clarinet|Flute|Oboe|Harmonica|Whistle|Music Box|Honky-Tonk Piano|Toy Piano|Transistor Organ|Tremolo Organ|Small Church Organ|Funky Clavi|Accordion|Glockenspiel|Hawaiian Guitar|Banjo|Bowed Bass|Acoustic Guitar|Harp|Picked Bass|Slap Bass|Ukulele|Strings|Alpenhorn|Bagpipe|Mute Trumpet|Tenor Sax|Jug|Panflute|Ice Block|Reed Organ|Electronic Organ|Pipe Organ 2|Piano 2|Harpsichord 2|Electric Piano 2|Glass Celesta|Bandoneon|Street Organ|Synth Bass|Marimba 2|Steel Drum 2|Chimes|Tubular Bells|Hand Bell|Carillon|Synth Tom|Timpani|Violin 2|Mute Guitar (panel) / Rock Guitar 2 (spec)|Tremolo Guitar|Rock Guitar 2 (panel) / Rock Guitar 3 (spec)|Pedal Steel Guitar|12String Guitar|Classic Guitar|Mandolin|Sitar|Koto|Shamisen|Jamisen|Mute Bass|Electric Bass|Wood Bass 2|Electric Trumpet|Wow Trumpet|Tuba|Alto Sax|Bass Clarinet|Bassoon|Recorder|Ocarina|Piccolo|Samba Whistle|Brass Ensemble|Woodwind Ensemble|Human Voice 1|Human Voice 2|Human Chorus|Kazoo|Musical Saw|Sine Wave""".split('|')
assert len(names) == 100
def dt1(n):  # manual: bit3 = sign, bits2-0 = magnitude
    return -(n & 7) if n & 8 else (n & 7)
def op(p, o):  # o=0 modulator (odd bytes), 1 carrier (even bytes)
    b = lambda k: p[k + o]
    return dict(
        DT1_raw=b(1) >> 4, DT1=dt1(b(1) >> 4), MUL=b(1) & 15,
        TL=b(3) & 127, panel_level=(99 - (b(3) & 127)) if (b(3) & 127) <= 99 else 0,
        LKS_HI=b(5) >> 4, LKS_LO=b(5) & 15,
        RKS=b(7) >> 6, AR=b(7) & 63,
        AMEN=b(9) >> 7, DT2=(b(9) >> 6) & 1, D1R=b(9) & 63,
        WAVE=b(11) >> 6, D2R=b(11) & 63,
        D1L=b(13) >> 4, RR=b(13) & 15,
        SRR=b(20 - 1 + o + 1 - o + o) & 15 if False else (p[20 + o] & 15),
        SRR_hi_nibble=p[20 + o] >> 4,
    )
out = []
for n, p in enumerate(presets):
    m, c = op(p, 0), op(p, 1)
    d = dict(voice=n, name=names[n], raw=p,
             FB=(p[15] >> 3) & 7, b15_bit6=(p[15] >> 6) & 1, b15_low3=p[15] & 7, b15_bit7=p[15] >> 7,
             PMS=(p[16] >> 4) & 7, AMS=p[16] & 3, b16_x=(p[16] >> 7, (p[16] >> 2) & 3),
             VDT=p[22] & 127, V=p[24] >> 7, S=(p[24] >> 6) & 1,
             x17=p[17], x18=p[18], x19=p[19], x23=p[23],
             mod=m, car=c)
    out.append(d)
json.dump(out, open(os.path.join(outdir, 'pss480_presets_decoded.json'), 'w'), indent=1)
with open(os.path.join(outdir, 'pss480_presets_decoded.csv'), 'w', newline='') as f:
    w = csv.writer(f)
    opk = ['MUL','DT1','DT2','TL','panel_level','AR','D1R','D1L','D2R','RR','SRR','RKS','LKS_HI','LKS_LO','WAVE','AMEN']
    w.writerow(['voice','name','FB','PMS','AMS','VDT','V','S'] + ['M_'+k for k in opk] + ['C_'+k for k in opk] + ['x17','x18','x19','x23','SRRhi_M','SRRhi_C','b15'])
    for d in out:
        w.writerow([d['voice'], d['name'], d['FB'], d['PMS'], d['AMS'], d['VDT'], d['V'], d['S']] + [d['mod'][k] for k in opk] + [d['car'][k] for k in opk] + [d['x17'], d['x18'], d['x19'], d['x23'], d['mod']['SRR_hi_nibble'], d['car']['SRR_hi_nibble'], d['raw'][15]])
# sysex: one 72-byte message per preset, targeted at bank 1 (byte0 = 0)
with open(os.path.join(outdir, 'pss480_presets_bank1.syx'), 'wb') as f:
    for p in presets:
        q = list(p); q[0] = 0
        msg = [0xF0, 0x43, 0x76, 0x00]
        nib = []
        for x in q: nib += [x >> 4, x & 15]
        cs = (-sum(nib)) & 0x7F
        f.write(bytes(msg + nib + [cs, 0xF7]))
print('ok', len(out))
