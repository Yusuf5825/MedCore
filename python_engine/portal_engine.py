"""Portal adapters. Only one C state may be active at a time."""
from contextlib import contextmanager
from threading import RLock
from pathlib import Path
import json, os, zipfile, struct, hashlib, subprocess
from functools import lru_cache
from . import c_bridge
from .department_mapping import get_department_id

ROOT = Path(__file__).resolve().parent.parent
PRE = json.loads((ROOT/'parametreler/experiment_005/config.json').read_text('utf8'))['preprocessing']
FEATURES = PRE['feature_names']
lock = RLock()

if os.name != 'nt':
    src = ROOT/'c_engine'
    (src/'build').mkdir(exist_ok=True)
    so = src/'build/hospital.so'
    if not so.exists():
        subprocess.run(['gcc','-std=c17','-shared','-O2','-fPIC','-I',str(src/'include'),
                        *map(str,(src/'src').glob('*.c')),'-lm','-o',str(so)],check=True)
    c_bridge.DLL_PATH = so

engine = c_bridge.HospitalBridge()

@contextmanager
def fresh():
    with lock:
        engine.lib.hospital_cleanup()
        if not engine.lib.hospital_init():
            raise RuntimeError('C motoru açılamadı')
        yield engine

@lru_cache(1)
def weights():
    # Portable CPU inference for this exact checkpoint, without executing pickle.
    file = ROOT/'model/experiment_005.pth'
    if hashlib.sha256(file.read_bytes()).hexdigest() != '769c677a8cd4ed70713727c030cf0a25385c93c6dc8219aff5a684667ba81265':
        raise RuntimeError('experiment_005 değişmiş. Ağırlık eşlemesini kontrol edin.')
    with zipfile.ZipFile(file) as z:
        def read(i,n):
            return struct.unpack(f'<{n}f',z.read('experiment_005/data/'+str(i)))
        return [(read(i*2,a*b), read(i*2+1,b)) for i,(a,b) in
                enumerate([(131,64),(64,64),(64,64),(64,41)])]

def predict(symptoms):
    x = [symptoms.get(k,0)/PRE['normalization_divisor'] for k in FEATURES]
    for i,(w,b) in enumerate(weights()):
        n = len(x)
        x = [bias+sum(a*v for a,v in zip(w[j*n:(j+1)*n],x)) for j,bias in enumerate(b)]
        if i < 3:
            x = [max(0,v) for v in x]
    disease = PRE['class_names'][max(range(len(x)),key=x.__getitem__)]
    return disease,get_department_id(disease)

def require(ok):
    if not ok:
        raise RuntimeError('C işlemi tamamlanamadı')

def doctor_view(rows,dept,order='time',number=0,call=False,queue_day=None,compare=False):
    # One record per visit; row order is actual check-in order.
    lookup = {r['id']:r for r in rows}
    with fresh() as c:
        for r in rows:
            key = r['id']
            require(c.add_patient(key,r['name'],'-',0,'-'))
            if r['status']=='waiting' and (not queue_day or r['slot'][:10]==queue_day):
                require(c.set_triage(key,r['priority']))
                require(c.enqueue(key,dept))
        queue = [v['id'] for v in c.list_queue(dept)]
        if call:
            patient = c.dequeue(dept)
            return patient and patient['id']
        report={}
        if number:
            avl=c.search_patient(number,0)
            hit=avl['patient']
            if compare:
                attempts={'avl':avl,'binary':c.search_patient(number,1),'linear':c.search_patient(number,2)}
                report['search']={k:r['stats']['comparisons'] for k,r in attempts.items()}
            return ([lookup[hit['id']]] if hit else []),queue,report
        if rows and order in ('name','id'):
            result = c.sort_patients(0 if order=='name' else 1,2 if order=='name' else 0)
            report['sort']=result['stats']['comparisons']
            rows = [lookup[v['id']] for v in result['patients']]
        else:
            rows = sorted(rows,key=lambda r:r['slot'])
        return rows,queue,report

def change_priority(row,action,level):
    # Replay this visit's saved revisions into C stacks and move the cursor.
    history = json.loads(row['history'])
    pos = row['pos']
    with fresh() as c:
        key = row['id']
        require(c.add_patient(key,row['name'],'-',0,'-'))
        for v in history:
            require(c.set_triage(key,v))
        for _ in range(len(history)-1-pos):
            require(c.undo())
        if action=='undo' and pos>0:
            require(c.undo())
            pos -= 1
        elif action=='redo' and pos+1<len(history):
            require(c.redo())
            pos += 1
        elif action=='priority' and level in (1,2,3) and level!=history[pos]:
            require(c.set_triage(key,level))
            history = history[:pos+1]+[level]
            pos += 1
        else:
            raise ValueError('Bu değişiklik uygulanamıyor.')
        return c.get_triage(key),json.dumps(history),pos

