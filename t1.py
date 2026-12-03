exec(open("load.py").read())
g=load('logs3/r1_g0.txt')
print(g['sc'],len(g['S']),len(g['me']),len(g['op']),len(g['adj']))
for t in range(0,3):
    print(t,g['op'][t],g['me'][t],[ (i,s) for i,s in enumerate(g['S'][t]) if s[0] or s[2]])
print(g['S'][-1])
