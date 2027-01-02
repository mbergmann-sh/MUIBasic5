import sys,struct
def chunks(p):
    d=open(p,'rb').read(); r=[]; i=12
    while i+8<=len(d):
        n=struct.unpack('>I',d[i+4:i+8])[0]; r.append((d[i:i+4],d[i+8:i+8+n])); i+=8+n+(n&1)
    return d[:12],r
def planes(c):
    c=dict(c); w,h,_,_,np=struct.unpack('>HHhhB',c[b'BMHD'][:9]); return w,h,np,c
a,x=chunks(sys.argv[1]); b,y=chunks(sys.argv[2])
print(a==b,[(k,len(v)) for k,v in x]==[(k,len(v)) for k,v in y])
for (k,v),(k2,v2) in zip(x,y):
    if k!=b'BODY' and k!=b'ABIT': print(k,v==v2, '' if v==v2 else (v.hex()[:80],v2.hex()[:80]))
w,h,np,c=planes(x); _,_,_,e=planes(y); rb=(w+15)//16*2
if b'BODY' in c and len(c[b'BODY'])==rb*h*np:
    rows={}
    for r in range(h):
        for p in range(np):
            for q in range(rb):
                i=(r*np+p)*rb+q
                if c[b'BODY'][i]!=e[b'BODY'][i]: rows.setdefault(r,set()).add(q)
    print(w,h,np,{r:(min(s),max(s),len(s)) for r,s in rows.items()})
