exec(open("load.py").read())
import statistics as st,itertools
exc=collections.Counter();optc=collections.Counter();rows=[]
def optflips(costs):
    # max count of items with sum<=5 ; sorted greedy
    c=sorted(costs);s=0;n=0
    for x in c:
        if s+x<=5:s+=x;n+=1
        else:break
    return n
for name in ('logs','logs3'):
  for g in games(name):
    adj=g['adj'];N=min(len(g['S']),len(g['op']),len(g['me']))
    for t in range(N):
        S=g['S'][t];ao,sp=g['op'][t];am,_=g['me'][t];cnt=collections.Counter(ao)
        costs=[max(1,S[p][0]-S[p][2]+1) for p in range(len(S)) if S[p][2]<=S[p][0] and S[p][3]>0]
        opt=optflips(costs)
        ach=sum(1 for p,k in cnt.items() if S[p][2]<=S[p][0] and S[p][2]+k>S[p][0])
        ach2=sum(1 for p,k in cnt.items() if S[p][2]<=S[p][0] and S[p][2]+k>S[p][0]+0)
        optc[(min(opt,3),min(ach,3))]+=1
        for p,k in cnt.items():
            if S[p][2]<=S[p][0]:
                need=S[p][0]-S[p][2]+1
                exc[('excess',min(k-need,5))]+=1
        rows.append((t,N,opt,ach))
print(sorted(exc.items()))
print('opt,ach',sorted(optc.items()))
# mean flips achieved vs optimum
print('mean opt %.2f ach %.2f'%(st.mean(r[2] for r in rows),st.mean(r[3] for r in rows)))
# does opponent hit opt count?
print('frac ach==opt (opt>0) %.2f'%(sum(1 for r in rows if r[2]>0 and r[3]==r[2])/sum(1 for r in rows if r[2]>0)))
print('frac ach>=opt-... zero flips when opt>0: %.2f'%(sum(1 for r in rows if r[2]>0 and r[3]==0)/sum(1 for r in rows if r[2]>0)))
