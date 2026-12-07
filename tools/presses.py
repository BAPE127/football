#!/usr/bin/env python3
"""Build a PPSSPPHeadless --press string from a token list. Tokens: D U L R (dpad) X O S T (cross circle square triangle) E (select) A (start) Lt Rt (shoulders) w<sec> wait.
usage: presses.py [--start 1.0] [--step 0.4] "D D X w1 X" """
import sys
M={'D':0x40,'U':0x10,'L':0x80,'R':0x20,'X':0x4000,'O':0x2000,'S':0x8000,'T':0x1000,'E':0x1,'A':0x8,'Lt':0x100,'Rt':0x200}
a=sys.argv[1:]; t=1.0; step=0.4
while a and a[0].startswith('--'):
    if a[0]=='--start': t=float(a[1])
    if a[0]=='--step': step=float(a[1])
    a=a[2:]
import re
out=[]
for tok in ' '.join(a).split():
    if re.fullmatch(r'w[0-9.]+',tok): t+=float(tok[1:]); continue
    m=re.fullmatch(r'([A-Za-z]+?)(?:x(\d+))?',tok)
    k=m.group(1); n=int(m.group(2) or 1)
    for _ in range(n):
        out.append(f"{t:.2f}:{hex(M[k])}:0.12"); t+=step
print(','.join(out)); sys.stderr.write(f"{t:.1f}\n")
