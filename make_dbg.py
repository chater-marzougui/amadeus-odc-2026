import sys
NL=chr(92)+'n'
s=open(sys.argv[1],encoding='utf-8').read()
a='    g.finalize();\n    MMCfg cfg'
b='    g.finalize();\n    fprintf(stderr, "INIT %d %d'+NL+'", n, m);\n    for (int i = 0; i < n; i++) for (int j : g.adj[i]) if (i < j) fprintf(stderr, "E %d %d'+NL+'", i, j);\n    MMCfg cfg'
assert a in s; s=s.replace(a,b,1)
a='        if (turn == 0) {\n            for (int i = 0; i < n; i++) { if (s.u[0][i] > 0)'
b='        fprintf(stderr, "T %d'+NL+'", turn);\n        for (int i = 0; i < n; i++) fprintf(stderr, "S %d %d %d %d'+NL+'", s.u[0][i], s.tol[0][i], s.u[1][i], s.tol[1][i]);\n'+a
assert a in s; s=s.replace(a,b,1)
open('submission_dbg.cpp','w',encoding='utf-8').write(s)
