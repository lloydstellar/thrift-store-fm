#!/usr/bin/env python3
"""Measure a render from pss480-render: level, length, pitch and brightness.

Usage: python3 -I scripts/analyze_render.py file.wav --note 36

pss480-render plays four arpeggio notes (0.1-1.7 s) and then the same four
as a chord (1.7-3.2 s, released at 3.2 s). Printed values:
  chord_peak  peak of the chord in dBFS. The plugin adds +13 dB, so aim for
              about -13 here (the factory voices: median -14, p90 -10)
  note_rms    RMS of the first note in dB
  held        seconds the first note stays within 20 dB of its peak
  chord_sus   level near the end of the held chord relative to its peak, dB
  tail        RMS after the chord is released, dB
  oct         pitch of the first note relative to the played note, semitones
              (autocorrelation; unreliable for noise and inharmonic sounds)
  bright      zero crossings per period of the played note (1 = sine-like)
"""
import math
import sys
import wave

SR=48000
def load(p):
    w=wave.open(p); b=w.readframes(w.getnframes()); n=len(b)//3
    out=[0.0]*n
    for i in range(n):
        v=b[3*i]|(b[3*i+1]<<8)|(b[3*i+2]<<16)
        if v&0x800000: v-=1<<24
        out[i]=v/8388607.0
    return out
def db(x): return 20*math.log10(max(x,1e-9))
def rms(x): return math.sqrt(sum(s*s for s in x)/max(1,len(x)))
def seg(x,a,b): return x[int(a*SR):int(b*SR)]
def env(x,win=0.01):
    w=int(win*SR); return [rms(x[i:i+w]) for i in range(0,len(x)-w,w)]
def f0(x,lo,hi):
    # autocorrelation on 4096 samples, search lag range
    x=x[:4096]; m=sum(x)/len(x); x=[s-m for s in x]
    best,bl=-1,0
    for lag in range(int(SR/hi),int(SR/lo)):
        c=sum(x[i]*x[i+lag] for i in range(0,len(x)-lag,2))
        if c>best: best,bl=c,lag
    return SR/bl if bl else 0
def zcr(x):
    return sum(1 for i in range(1,len(x)) if (x[i-1]<0)!=(x[i]<0))*SR/2/len(x)
def analyze(p,root):
    x=load(p)
    note=seg(x,0.1,0.45); chord=seg(x,1.7,3.2); tail=seg(x,3.2,4.7)
    e=env(seg(x,0.1,0.9)); pk=max(e) if e else 0
    # time first note stays within 20 dB of its peak
    held=sum(1 for v in e if v>pk*0.1)*0.01
    ce=env(chord); cpk=max(ce) if ce else 0
    sustain=db(ce[-5] / cpk) if cpk>0 and len(ce)>5 else -99
    fexp=440*2**((root-69)/12)
    fm=f0(seg(x,0.13,0.25),fexp/4.2,fexp*4.2) if pk>1e-4 else 0
    return dict(peak=db(max(abs(s) for s in x)), note_rms=db(rms(note)), chord_rms=db(rms(chord)),
                chord_peak=db(max(abs(s) for s in chord)), held=held, chord_sus=sustain,
                tail=db(rms(tail)), oct=round(12*math.log2(fm/fexp),1) if fm else None,
                bright=round(zcr(seg(x,0.11,0.2))/fexp,1))

if __name__ == "__main__":
    note = int(sys.argv[sys.argv.index("--note") + 1]) if "--note" in sys.argv else 60
    for k, v in analyze(sys.argv[1], note).items():
        print(f"{k:11s} {v if not isinstance(v, float) else round(v, 1)}")
