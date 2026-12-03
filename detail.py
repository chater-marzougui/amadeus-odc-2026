import re,sys,collections
exec(open('analyze.py').read().split("stats=")[0])
fn=sys.argv[1]; t0=int(sys.argv[2]); t1=int(sys.argv[3])
frames,sc=parse(fn); states=[];cur=None
for f in frames:
    if f['agent']=='0':
        for ln in f['err']:
            p=ln.split()
            if p and p[0]=='T': cur=[];states.append(cur)
            elif p and p[0]=='S' and cur is not None: cur.append(tuple(map(int,p[1:5])))
me=[f for f in frames if f['agent']=='0']; op=[f for f in frames if f['agent']=='1']
for t in range(t0,min(t1,len(states))):
    S=states[t]
    a=sum(1 for x in S if x[0]>x[2]); b=sum(1 for x in S if x[2]>x[0]); neu=sum(1 for x in S if x[0]==0 and x[2]==0)
    um=sum(x[0] for x in S); uo=sum(x[2] for x in S)
    tolm=sum(1 for x in S if x[1]==0); tolo=sum(1 for x in S if x[3]==0)
    print(f"t{t}: planets me{a} op{b} neutral{neu} units me{um} op{uo} tol0 me{tolm} op{tolo} | me {me[t]['out'] if t<len(me) else ''} | op {op[t]['out'] if t<len(op) else ''}")
