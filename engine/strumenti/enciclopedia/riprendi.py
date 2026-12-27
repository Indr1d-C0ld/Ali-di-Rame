# Il contrario di genera.py: quando una pagina è stata corretta nel TOML, la riporta nelle .voci. python3 riprendi.py [cartella dei TOML]
import re,sys,glob,os,tomllib
qui=os.path.dirname(os.path.abspath(__file__)); dove=sys.argv[1] if len(sys.argv)>1 else os.path.join(qui,'..','..','..','data','enciclopedia')
CAPO={'Aerei':'1aerei','Motori':'2motori','Armi':'3armi'}
g=open(os.path.join(qui,'genera.py')).read(); ns={}; exec(g[g.index('FONTI={'):g.index('\ndef q(')],ns); F=ns['FONTI']; inv={v:k for k,v in F.items()}; nuove=[]
def chiave(t):
    if t not in inv:
        n=1
        while 'z%d'%n in F: n+=1
        inv[t]='z%d'%n; F['z%d'%n]=t; nuove.append(('z%d'%n,t))
    return inv[t]
def num(x): return ('%g'%x)
def blocco(i,d):
    r=['@@ '+' | '.join([i,d['titolo'],d.get('occhiello',''),d['capitolo'],str(d['ordine'])]+([d['scheda']] if d.get('scheda') else []))]
    for x in d.get('dati',[]): r.append('D: '+' | '.join(x))
    for v in d.get('viste',[]):
        r.append('V: '+' | '.join([v['tipo'],v.get('che',''),v.get('come','').replace('|','¦'),v['testo']]+['%s; %s; %s'%(num(a),num(b),c) for a,b,c in v.get('segni',[])]))
    if d.get('vedi'): r.append('R: '+' '.join(d['vedi']))
    if d.get('fonti'): r.append('F: '+' '.join(chiave(x) for x in d['fonti']))
    for s in d.get('sezioni',[]):
        r.append('# '+s['titolo']); r+=[p for p in s['testo'].strip('\n').split('\n') if p.strip()]
    return '\n'.join(r)+'\n\n'
file={f:re.split(r'^@@ ?',open(f).read(),flags=re.M) for f in sorted(glob.glob(os.path.join(qui,'*.voci')))}
posto={b.split('|')[0].strip():(f,k) for f,p in file.items() for k,b in enumerate(p) if k}
for t in sorted(glob.glob(os.path.join(dove,'*.toml'))):
    i=os.path.basename(t)[:-5]; d=tomllib.load(open(t,'rb')); b=blocco(i,d)
    if i in posto: f,k=posto[i]; file[f][k]=b[3:]
    else:
        f=next((f for f,p in file.items() for x in p[1:] if x.split('\n')[0].split('|')[3].strip()==d['capitolo']),None); assert f,(i,d['capitolo'])
        file[f].append(b[3:]); print('nuova',i,'in',os.path.basename(f))
for f,p in file.items(): open(f,'w').write(p[0]+''.join('@@ '+x.rstrip('\n')+'\n\n' for x in p[1:]))
if nuove:
    a=g.index('\n}\ndef q('); g=g[:a]+'\n'+',\n'.join('%r:%r'%x for x in nuove)+','+g[a:]; open(os.path.join(qui,'genera.py'),'w').write(g); print(len(nuove),'fonti nuove')
