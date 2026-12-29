import csv,sys
R={}
for l in open(sys.argv[1],encoding='utf-8-sig'):
    if l.startswith('#') or l.count(' ; ')<5: continue
    k,le,w,n,es,en=[x.strip() for x in l.rstrip('\n').split(' ; ',5)]; R[k]=(es,en)
p='textos/textos.csv'; rows=list(csv.reader(open(p,encoding='utf-8'),delimiter=';')); done=set()
for r in rows:
    if r and r[0] in R: r[2],r[3]=R[r[0]]; done.add(r[0])
print(len(R),set(R)-done)
csv.writer(open(p,'w',encoding='utf-8',newline=''),delimiter=';',lineterminator='\n').writerows(rows)
