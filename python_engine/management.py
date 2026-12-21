"""Read-only appointment comparisons and local operations for the admin role."""
import ctypes as ct
from collections import Counter, deque
from datetime import datetime, timedelta, timezone
from math import ceil
from statistics import median
from threading import Lock
from time import monotonic, perf_counter_ns
import os
import secrets
import shutil
import sqlite3
import sys
import unicodedata

from .portal_engine import fresh, require
from .c_structs import Patient, SearchStats, SortStats

def stamp():
    return datetime.now(timezone(timedelta(hours=3))).isoformat(timespec='seconds')

def normalized(text):
    s=unicodedata.normalize('NFD',text.casefold().replace('ı','i'))
    return ''.join(c for c in s if not unicodedata.combining(c))

def measure(fn):
    samples=[]
    for i in range(6):
        start=perf_counter_ns()
        result=fn()
        elapsed=perf_counter_ns()-start
        if i:
            samples.append(elapsed)
    return result,round(median(samples)/1000,2)

def compare(rows, number, criterion):
    """Time the native C API. All algorithms see the same AVL snapshot."""
    n=len(rows)
    searches={}
    sorts={}
    ordered=[]
    field='name' if criterion=='name' else 'id'
    with fresh() as c:
        for row in rows:
            require(c.add_patient(row['id'],row['name'],'-',0,'-'))
        answers=[]
        if number:
            for i,label in enumerate(('avl','binary','linear')):
                patient=Patient()
                stats=SearchStats()
                args=(number,i,ct.byref(patient),ct.byref(stats))
                rc,us=measure(lambda:c.lib.hospital_search_patient(*args))
                require(rc>=0)
                answers.append(patient.id if rc else None)
                searches[label]=dict(count=stats.comparisons,us=us)
            require(len(set(answers))==1)
        if n:
            keys={row['id']:row[field] for row in rows}
            expected=sorted(keys.values())
            for i,label in enumerate(('Quicksort','Mergesort')):
                arr=(Patient*n)()
                stats=SortStats()
                args=(arr,n,i,2 if criterion=='name' else 0,0,ct.byref(stats))
                count,us=measure(lambda:c.lib.hospital_sort_patients(*args))
                require(count==n)
                ids=[p.id for p in arr]
                require(set(ids)==set(keys) and [keys[k] for k in ids]==expected)
                ordered=ids
                sorts[label]=dict(count=stats.comparisons,us=us,moves=stats.moves)
    return searches,sorts,ordered,answers[0] if answers else None

def report(db, data, doctors, sites, depts, day):
    code=str(data.get('code',''))
    term=str(data.get('term','')).strip()
    number=data.get('number',0)
    criterion=data.get('order','name')
    page=data.get('page',1)
    if (code and code not in doctors) or len(term)>100 or criterion not in ('name','id') or type(page)!=int or page<1:
        raise ValueError('Arama seçeneklerini kontrol edin.')
    digits=term.removeprefix('#')
    if digits.isdecimal():
        number=int(digits)
        if not number:
            raise ValueError('Randevu numarası sıfırdan büyük olmalı.')
    if type(number)!=int or not 0<=number<2147483648:
        raise ValueError('Geçerli bir randevu numarası girin.')
    allrows=[dict(r) for r in db.execute("""SELECT v.id,v.doc,v.slot,v.status,u.name
        FROM visits v JOIN users u ON v.uid=u.id ORDER BY v.arrival,v.id""") if r['doc'] in doctors]
    scope={r['id']:r for r in allrows if not code or code==r['doc']}
    words=normalized(term).split()
    def match(r):
        d=doctors[r['doc']]
        txt=normalized(' '.join((r['name'],d['name'],r['doc'],sites[d['site']],depts[d['dept']])))
        return all(w in txt for w in words)
    hits=([number] if number in scope else []) if digits.isdecimal() else [k for k,r in scope.items() if match(r)]
    if not number and hits:
        ordered_hits=sorted(hits,key=lambda k:(scope[k]['name'],k) if criterion=='name' else k)
        number=ordered_hits[min(page-1,(len(hits)-1)//8)*8]
    search,sort,order,found=compare(list(scope.values()),number,criterion)
    if digits.isdecimal():
        hits=[found] if found else []
    candidates=set(hits)
    results=[scope[k] for k in order if k in candidates]
    page=min(page,max(1,ceil(len(results)/8)))
    return dict(ok=True,records=len(scope),visits=len(allrows),sampleUsers=db.execute('SELECT count(*) FROM samples').fetchone()[0],
        queueToday=sum(r['slot'][:10]==day and r['status']=='waiting' for r in allrows),
        counts=dict(Counter(r['status'] for r in allrows)),search={k:v['count'] for k,v in search.items()},
        sort={k:v['count'] for k,v in sort.items()},timings=dict(search=search,sort=sort),
        found=found is not None,selected=scope.get(found),number=number,example=max(scope,default=None),
        results=results[(page-1)*8:page*8],page=page,matches=len(results))

class Operations:
    def __init__(self, folder):
        self.folder=folder
        self.start=monotonic()
        self.lock=Lock()
        self.maintenance=Lock()
        self.requests=deque(maxlen=500)
        self.errors=deque(maxlen=40)
        self.actions=deque(maxlen=15)
        self.total=0
        self.pause_until=0

    def record(self,op,status,elapsed):
        item=dict(at=stamp(),op=op,status=status,ms=round(elapsed*1000,2))
        with self.lock:
            self.total+=1
            self.requests.append(item)
            if status>=400:
                self.errors.appendleft(item)

    def status(self,db):
        with self.lock:
            items=list(self.requests)
            errors=list(self.errors)
            actions=list(self.actions)
            total=self.total
        times=sorted(i['ms'] for i in items)
        files=sorted((self.folder/'backups').glob('medcore-*.sqlite3'))
        return dict(at=stamp(),uptime=int(monotonic()-self.start),total=total,window=len(items),
            p95=times[ceil(.95*len(times))-1] if times else 0,
            serverErrors=sum(i['status']>=500 for i in items),clientErrors=sum(400<=i['status']<500 for i in items),
            slow=sorted(items,key=lambda i:i['ms'],reverse=True)[:5],recent=items[-40:],errors=errors,actions=actions,
            pause=max(0,ceil(self.pause_until-monotonic())),dbBytes=(self.folder/'portal.sqlite3').stat().st_size,
            free=shutil.disk_usage(self.folder).free,python=sys.version.split()[0],sqlite=sqlite3.sqlite_version,
            backups=len(files),last=files[-1].name if files else None,
            registered=db.execute("SELECT count(*) FROM users WHERE pw NOT IN ('','@sample')").fetchone()[0])

    def perform(self,db,action):
        if not self.maintenance.acquire(False):
            raise ValueError('Başka bir bakım işlemi devam ediyor.')
        try:
            if action=='backup':
                directory=self.folder/'backups'
                directory.mkdir(exist_ok=True)
                name='medcore-'+stamp()[:19].replace(':','')+'-'+secrets.token_hex(3)+'.sqlite3'
                tmp=directory/(name+'.tmp')
                try:
                    dest=sqlite3.connect(tmp)
                    try:
                        db.backup(dest)
                        if dest.execute('PRAGMA integrity_check').fetchone()[0]!='ok':
                            raise ValueError('Yedek bütünlük kontrolü başarısız.')
                    finally:
                        dest.close()
                    os.replace(tmp,directory/name)
                finally:
                    tmp.unlink(missing_ok=True)
                message='Yedek doğrulandı · storage/backups/'+name
            elif action=='check':
                valid=db.execute('PRAGMA integrity_check').fetchone()[0]=='ok'
                fk=len(db.execute('PRAGMA foreign_key_check').fetchall())
                dup=sum(len(db.execute("SELECT 1 FROM visits WHERE status!='cancelled' GROUP BY "+field+",slot HAVING count(*)>1").fetchall()) for field in ('uid','doc'))
                message=('SQLite sağlam' if valid else 'Bütünlük hatası')+f' · {fk} ilişki hatası · {dup} saat çakışması'
            elif action=='optimize':
                db.execute('PRAGMA optimize').fetchall()
                message='SQLite istatistikleri için optimizasyon komutu tamamlandı.'
            elif action in ('pause','resume'):
                self.pause_until=monotonic()+300 if action=='pause' else 0
                message='Yeni randevu alımı 5 dakika duraklatıldı.' if action=='pause' else 'Randevu alımı açık.'
            else:
                raise ValueError('Geçersiz işlem.')
            with self.lock:
                self.actions.appendleft(dict(at=stamp(),message=message))
            return dict(message=message)
        finally:
            self.maintenance.release()

