# SPDX-License-Identifier: LGPL-2.1-or-later
# Copyright 2026 Winmoon
# Usage: python gen_single_freq.py <repo root> <old single_freq.h> <new single_freq.h>
# Regenerates single_freq.h from dict-src/tsi.src + word.src (no per-syllable cap)
import re,sys,collections
root,old,out=sys.argv[1:4]
MARKS="ˊˇˋ˙"
def base(s): return re.sub('['+MARKS+']','',s)
sfreq=collections.defaultdict(dict)      # key -> {char: single freq}
mscore=collections.defaultdict(lambda: collections.defaultdict(int))  # key -> {char: sum of multi-char word freq}
order=collections.defaultdict(dict)      # key -> {char: first-seen index} (word.src order)
for line in open(root+"/dict-src/tsi.src",encoding="utf-8"):
    p=line.rstrip("\n").split(" ")
    if len(p)<3: continue
    try: f=int(p[1])
    except: continue
    w,syl=p[0],p[2:]
    if len(w)!=len(syl): continue
    if len(w)==1:
        d=sfreq[syl[0]]; d[w]=max(d.get(w,-1),f)
    else:
        for c,s in zip(w,syl): mscore[s][c]+=f
n=0
for line in open(root+"/dict-src/word.src",encoding="utf-8"):
    p=line.split()
    if len(p)==3 and len(p[0])==1 and base(p[2]):
        sfreq[p[2]].setdefault(p[0],0); order[p[2]].setdefault(p[0],n); n+=1
# true tone-1 chars: bare entries not just copies of a toned reading
syl_all=set(sfreq)
oldrows=dict(re.findall(r'\{"([^"]+)", "([^"]*)"\}',open(old,encoding="utf-8").read()))
def is_true_bare(c,b):
    f=sfreq[b].get(c,0)
    for m in MARKS:
        t=b+m
        if t in sfreq and c in sfreq[t] and sfreq[t][c]==f:
            # identical frequency = a copy of the toned reading; with frequency 0
            # (word.src) the original table decides
            return f==0 and c in oldrows.get(b,"")
    return True
bases=collections.defaultdict(set)
for s in syl_all: bases[base(s)].add(s)
rows={}
def rank(chars,single,multi,ordr):
    return sorted(chars,key=lambda c:(-multi.get(c,0),-single.get(c,0),ordr.get(c,10**9),c))
for b,keys in bases.items():
    true1=set(c for c in sfreq.get(b,{}) if is_true_bare(c,b))
    m_single=collections.defaultdict(int); m_multi=collections.defaultdict(int); m_ord={}
    for k in keys:
        if k==b:
            chars=true1
        else:
            chars=set(sfreq[k])
        if chars:
            rows[k]=rank(chars,sfreq[k],mscore[k] if k!=b else {c:v for c,v in mscore[b].items() if c in true1},order[k])
        for c in chars:
            m_single[c]=max(m_single[c],sfreq[k].get(c,0))
            m_multi[c]+= (mscore[k].get(c,0) if k!=b else mscore[b].get(c,0))
            m_ord[c]=min(m_ord.get(c,10**9),order[k].get(c,10**9))
    allc=set(m_single)
    if allc: rows[b+"*"]=rank(allc,m_single,m_multi,m_ord)
txt=open(old,encoding="utf-8").read()
head=txt[:txt.index("static const Row kRows[] = {")+len("static const Row kRows[] = {")]
tail=txt[txt.index("};",txt.index("static const Row kRows[]")):]
body="\n"+"".join('    {"%s", "%s"},\n'%(k,"".join(rows[k])) for k in sorted(rows,key=lambda k:k.encode()))
if "Not capped" not in head:
    head=head.replace(" * Used so that"," * Not capped: every character of the syllable, common ones first\n * (frequency inside words, then single-character frequency).\n * Used so that")
open(out,"w",encoding="utf-8",newline="").write(head+body+tail)
print("rows",len(rows),"chars",sum(len(v) for v in rows.values()))
