"""Build integer character-trigram class centroids from local examples."""
from pathlib import Path
from collections import Counter
import math
base=Path(__file__).resolve().parent
def features(s):
    for word in s.upper().split():
        if word in ('MY','THE','I','A','TO','IS','ON','HOW','DO','CAN','PLEASE'):
            continue
        w=' '+word+' '
        for i in range(len(word)):
            a,b,c=map(ord,w[i:i+3])
            yield a*65536+b*256+c
rows=[]
names=[]
for line in (base/'intents.txt').read_text().splitlines():
    name,*examples=line.split('|')
    names.append(name)
    counts=Counter(k for x in examples for k in features(x))
    norm=math.sqrt(sum(v*v for v in counts.values()))
    rows.append({i:round(255*v/norm) for i,v in counts.items()})
keys=sorted(set().union(*rows))
with (base.parents[1]/'build'/'model.h').open('w') as f:
    print('static const char *const suggestions[] = {'+','.join('"'+s+'"' for s in names)+'};',file=f)
    print('static const int triples[]={'+','.join(map(str,keys))+'};',file=f)
    print('static const unsigned char weights[]['+str(len(keys))+']={',file=f)
    for row in rows:print('{'+','.join((str(row.get(i,0)) for i in keys))+'},',file=f)
    print('};',file=f)
