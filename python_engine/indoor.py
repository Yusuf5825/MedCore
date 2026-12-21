"""Shared geometry for the route solver and the floor viewer. Coordinates in metres."""
from ctypes import CDLL,c_int,POINTER
from pathlib import Path
import os,subprocess
from functools import lru_cache

C=Path(__file__).resolve().parents[1]/'c_engine'
(C/'build').mkdir(exist_ok=True)
binary=C/'build'/('indoor.dll' if os.name=='nt' else 'indoor.so')
if os.name!='nt' and (not binary.exists() or binary.stat().st_mtime<(C/'indoor.c').stat().st_mtime):
    subprocess.run(['gcc','-std=c17','-O2','-shared','-fPIC',str(C/'indoor.c'),'-o',str(binary)],check=True)
solve=CDLL(str(binary)).indoor_route
solve.argtypes=[c_int,POINTER(c_int),c_int,c_int]+[POINTER(c_int)]*4
solve.restype=c_int
LEVELS=['Görüntüleme','Ana giriş','Dahili birimler','Tanı ve takip','Uzman poliklinikleri','Klinik servisler','Cerrahi birimler']
ROOMS=[
['Arşiv','Teknik oda','Morg','Depo','Ultrason','MR','Tomografi','Röntgen','Radyoloji','Soyunma','Laboratuvar','Numune'],
['Eczane','Kayıt','Danışma','Bekleme','Kafe','Vezne','Hasta hakları','Kan alma','Güvenlik','Acil servis','Gözlem','Triaj'],
['Doktor odası','EKO','EKG','Bekleme','Hemşire','Sekreterlik','Pansuman','Kayıt','İdari ofis','Test odası','Muayene','Dinlenme'],
['Doktor odası','EEG','EMG','Bekleme','Hemşire','Efor odası','İzolasyon','Kontrol','Muayene','Sekreterlik','Test odası','Gözlem'],
['Hasta odası']*12,
['Çocuk servisi','Gözlem','Servis','Yataklı servis','Pansuman','Depo','İzolasyon','Hasta odası','Hemşire','Servis','Dinlenme','Nöbetçi'],
['Ameliyathane 1','Ameliyathane 2','Uyandırma','Sterilizasyon','Cerrahi','Hazırlık','Yıkama','Yoğun bakım','Yenidoğan','İzolasyon','Personel','Ameliyathane 3']]
DEPARTMENTS=(4,5,6,7,10,11,12,13,14,15,16,17,18,19,20)
MODES=('auto','lift','stairs','outage','blocked','fire')

@lru_cache(2)
def building(site):
    nodes,edges,doors,links=[],[],{},{}
    def node(x,z,f,label,kind,room='',side=0):
        nodes.append(dict(x=x,z=z,f=f,label=label,kind=kind,room=room,side=side,dept=None))
        return len(nodes)-1
    def edge(a,b,w,kind='walk'):
        edges.append((a,b,w,kind))
    # Each bay is 6 m wide. Facing rooms give way to open cross-passages.
    if site==0:
        shafts={(0,1,-1):'lift',(1,9,1):'lift',(0,8,-1):'stairs',(1,0,1):'fire'}
        entry=(1,3,1)
    else:
        shafts={(2,6,1):'lift',(0,2,-1):'lift',(1,9,1):'stairs',(0,0,-1):'fire'}
        entry=(2,5,1)
    for f in range(-1,6):
        if not site:
            wings=[range(0,12-(f%2)),range(0,12-int(f%3==2))]
            bridges=[(1,4+f%3,9)]
        else:
            wings=[range(0,7+f%2),range(1,10),range(3-f%2,9)]
            bridges=[(2,5+f%2),(4,7)]
        halls={}
        vacant=[]
        serial=0
        for row,cols in enumerate(wings):
            z=(2*row-len(wings)+1)*11
            for j in cols:
                x=6*j-(27 if site else 33)
                h=node(x,z,f,('Kuzey','Merkez' if site else 'Güney','Güney')[row]+' koridoru','hall')
                halls[row,j]=h
                if (row,j-1) in halls:edge(h,halls[row,j-1],6)
                if row and j in bridges[row-1]:edge(h,halls[row-1,j],22)
                for s in (-1,1):
                    if (s<0 and row and j in bridges[row-1]) or (s>0 and row<len(bridges) and j in bridges[row]):continue
                    key=(row,j,s)
                    if key==entry and f==0:
                        entrance=node(x,z+11,f,'Ana giriş','entry',side=s)
                        edge(h,entrance,11)
                        continue
                    serial+=1
                    room=('Ç' if site else 'M')+('B' if f<0 else str(f))+f'{serial:02}'
                    kind=shafts.get(key,'room')
                    name=ROOMS[f+1][(serial+site*3)%12]
                    if kind!='room':
                        name={'stairs':'Ana merdiven','fire':'Yangın merdiveni','lift':'Asansör '+('A' if key==next(iter(shafts)) else 'B')}[kind]
                    v=node(x,z+3*s,f,name,kind,room,s)
                    edge(h,v,3)
                    if kind=='room':
                        vacant.append(v)
                    else:
                        if key in links:edge(links[key],v,dict(lift=4,stairs=10,fire=12)[kind],kind)
                        links[key]=v
        if f>0:
            # Three specialties per floor, with individual doors for both physicians.
            for i in range(6):
                dept=DEPARTMENTS[((f-1)*3+i//2+site*7)%15]
                code=f'D{site+1}{dept:02}{1+i%2}'
                v=vacant[(i*len(vacant)//6+f+site*2)%len(vacant)]
                nodes[v].update(kind='clinic',dept=dept,code=code)
                doors[code]=v
                if not i%2:doors[dept]=v
        for row,cols in enumerate(wings):
            local=[v for v in vacant if nodes[v]['kind']=='room' and nodes[v]['z']-3*nodes[v]['side']==nodes[halls[row,cols.start]]['z']]
            for v,name in zip(local[::max(1,len(local)//4)],['Bekleme','Danışma','WC','Hemşire']):
                nodes[v]['label']=name
    assert len(nodes)<=512 and len(doors)==45
    return nodes,edges,entrance,doors,10 if site else 12

def route(dept,site,mode,names):
    nodes,edges,start,doors,bays=building(site)
    target=doors[dept]
    n=len(nodes)
    def allowed(e,policy):
        a,b,w,k=e
        if k=='walk':return True
        if policy=='fire':return k=='fire'
        if k=='fire':return False
        if policy=='outage':return k=='lift' and nodes[a]['label']=='Asansör B'
        return policy in ('auto','blocked',k)
    def run(policy,closed=None):
        matrix=(c_int*(n*n))()
        opened=[]
        for e in edges:
            a,b,w,k=e
            if allowed(e,policy) and {a,b}!=closed:
                matrix[a*n+b]=matrix[b*n+a]=w
                opened.append(e)
        dist,parent,trace,seen=[(c_int*n)() for _ in range(4)]
        size=solve(n,matrix,start,target,dist,parent,trace,seen)
        if size<=0:raise ValueError('Açık güzergâh bulunamadı.')
        path=[]
        v=target
        while v!=-1:
            path.append(v)
            v=parent[v]
        path.reverse()
        return dict(path=path,meters=dist[target],edges=opened,lengths=[dist[b]-dist[a] for a,b in zip(path,path[1:])],
                    trace=[[v,dist[v],parent[v]] for v in trace[:size]])
    best=run('auto')
    closed=None
    if mode=='blocked':
        # Close a corridor on the shortest route only if an actual detour exists.
        for a,b in zip(best['path'],best['path'][1:]):
            if nodes[a]['kind']=='hall' and nodes[b]['kind'] in ('hall','lift','stairs'):
                try:
                    detour=run('blocked',{a,b})
                except ValueError:continue
                if detour['path']!=best['path']:
                    closed={a,b}
                    break
        if not closed:raise ValueError('Bu rotada kapatılabilecek geçit yok.')
    selected=best if mode=='auto' else run(mode,closed)
    core=next(nodes[a] for a,b in zip(selected['path'],selected['path'][1:]) if nodes[a]['f']!=nodes[b]['f'])
    method=core['kind']
    other=best if mode in ('blocked','outage','fire') else run('stairs' if method=='lift' else 'lift')
    return dict(**selected,method=method,via=core['label'],mode=mode,alternative=other['path'],other=other['meters'],
                shortest=best['meters'],levels=LEVELS,bays=bays,depth=66 if site else 44,closed=list(closed or []),
                nodes=[dict(v,label=names.get(v['dept'],v['label'])) for v in nodes])
