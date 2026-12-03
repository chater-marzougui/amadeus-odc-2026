exec(open("load.py").read())
g=load('logs3/r3_g1.txt');print([(i,s) for i,s in enumerate(g['S'][0]) if s[0] or s[2]],g['op'][:3],g['me'][:3]);print(g['adj'][8],g['adj'][0])
g=load('logs3/r1_g0.txt');print(g['op'][:2])
