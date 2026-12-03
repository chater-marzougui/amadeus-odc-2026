import sys
spec=open(sys.argv[1]).read().strip()      # e.g. mm:K=10,sp=3,own=..,...
out=sys.argv[2]; K=int(sys.argv[3]) if len(sys.argv)>3 else 16
kv=dict(x.split('=') for x in spec.split(':',1)[1].split(','))
w=''.join(f"    C.w.{k} = {v};\n" for k,v in kv.items() if k not in('iters','rounds','K','sp','pairs','J','lam','spb','spturns'))
core=open('core.hpp',encoding='utf-8').read()
main=open('submit_mm_main.inc',encoding='utf-8').read()
fn=f"static MMCfg makeCfg() {{\n    MMCfg C;\n    C.K = {K}; C.maxSp = {kv.get('sp','3')}; C.J = {kv.get('J','0')}; C.lam = {kv.get('lam','0.3')}; C.spb = {kv.get('spb','0')}; C.spturns = {kv.get('spturns','0')};\n"+w+"    return C;\n}\n"
open(out,'w',encoding='utf-8').write(core+"\n"+fn+main)
