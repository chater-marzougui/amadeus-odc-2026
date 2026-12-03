exec(open("load.py").read())
C=collections.Counter()
ex=[]
for g in games('logs3')+games('logs'):
    S=g['S']
    for t in range(len(S)-1):
        o,sp=g['op'][t]
        cnt=collections.Counter(o)
        for i in range(len(S[t])):
            k=cnt.get(i,0)
            d=S[t][i][3]-S[t+1][i][3]
            C[(k,d,S[t][i][3]==0)]+=1
for k,v in sorted(C.items()): print(k,v)
