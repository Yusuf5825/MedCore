import hmac, secrets, sqlite3, re, json, os
from datetime import datetime, timedelta, timezone
from pathlib import Path
from flask import Flask, request, session, g, current_app, render_template, jsonify, abort
from werkzeug.security import generate_password_hash, check_password_hash
from .portal_engine import ROOT, FEATURES, predict, doctor_view, change_priority
from .indoor import route, building, MODES
from time import monotonic
from .management import Operations, report as admin_report
from .schedule import seed_once, sample_password

SITES = ['Mavişehir Hastanesi','Çınar Tıp Merkezi']
DEPTS = {4:'Kardiyoloji',5:'Dahiliye',6:'Ortopedi',7:'Nöroloji',10:'Gastroenteroloji',
         11:'Enfeksiyon Hastalıkları',12:'Dermatoloji',13:'Endokrinoloji',
         14:'Kulak Burun Boğaz',15:'Üroloji',16:'Kalp ve Damar Cerrahisi',
         17:'Genel Cerrahi',18:'Romatoloji',19:'Alerji ve İmmünoloji',20:'Göğüs Hastalıkları'}
NAMES = 'Ada Ece Ali Deniz İpek Ozan Selin Mert Simge Arda Ekin Murat Nil Cem İdil'.split()
LAST = 'Kaya Uçar Demir Yıldız Aydın Taş Şen Deniz Ersoy Akın Aras Eren Öz Güneş Işık'.split()
DOCS = {}
for site in range(2):
    for i,dept in enumerate(DEPTS):
        for n in range(2):
            code = f'D{site+1}{dept:02}{n+1}'
            name = NAMES[(i+4*n+7*site)%15]+' '+LAST[(i+6*n+2*site)%15]
            nodes,_,_,doors,_=building(site)
            room=nodes[doors[code]]
            DOCS[code] = dict(code=code,room=room['room'],floor=room['f'],name='Dr. '+name,site=site,dept=dept)
TIMES = [f'{h:02}:{m:02}' for h in (9,10,11,13,14,15,16) for m in (0,30)]
def now():
    value = datetime.now(timezone(timedelta(hours=3)))
    return value.replace(hour=8,minute=30) if current_app.config.get("DEMO") else value

def create_app(folder=ROOT/'storage'):
    folder = Path(folder)
    folder.mkdir(exist_ok=True,parents=True)
    key = folder/'portal.key'
    if not key.exists():
        key.write_bytes(secrets.token_bytes(32))
    app = Flask(__name__)
    app.config.update(SECRET_KEY=key.read_bytes(),SESSION_COOKIE_HTTPONLY=True,
                      SESSION_COOKIE_SAMESITE='Strict',MAX_CONTENT_LENGTH=65536,
                      SESSION_COOKIE_NAME='medcore')
    database = folder/'portal.sqlite3'
    with sqlite3.connect(database) as db:
        db.executescript("""
        CREATE TABLE IF NOT EXISTS users(id INTEGER PRIMARY KEY,login TEXT UNIQUE,name TEXT,pw TEXT);
        CREATE TABLE IF NOT EXISTS visits(id INTEGER PRIMARY KEY,uid INTEGER REFERENCES users(id),
            doc TEXT, slot TEXT, symptoms TEXT, suggestion TEXT, status TEXT DEFAULT 'booked',
            arrival INTEGER,priority INTEGER DEFAULT 1,history TEXT DEFAULT '[1]',pos INTEGER DEFAULT 0);
        CREATE TABLE IF NOT EXISTS examinations(visit INTEGER PRIMARY KEY REFERENCES visits(id),body TEXT NOT NULL);
        CREATE UNIQUE INDEX IF NOT EXISTS busy ON visits(doc,slot) WHERE status!='cancelled';
        CREATE UNIQUE INDEX IF NOT EXISTS conflict ON visits(uid,slot) WHERE status!='cancelled';
        CREATE TABLE IF NOT EXISTS arrivals(id INTEGER PRIMARY KEY AUTOINCREMENT);
        CREATE TABLE IF NOT EXISTS schedule_versions(doc TEXT PRIMARY KEY, rev INTEGER NOT NULL);
        CREATE TRIGGER IF NOT EXISTS track_booking AFTER INSERT ON visits BEGIN
          INSERT INTO schedule_versions VALUES(new.doc,1) ON CONFLICT(doc) DO UPDATE SET rev=rev+1;
        END;
        CREATE TRIGGER IF NOT EXISTS track_update AFTER UPDATE ON visits BEGIN
          INSERT INTO schedule_versions VALUES(new.doc,1) ON CONFLICT(doc) DO UPDATE SET rev=rev+1;
        END;
        """)
    db.close()
    # Demo accounts are provisioned locally, with a separate secret for each doctor.
    def password(code):
        return hmac.digest(app.secret_key,('doctor:'+code).encode(),'sha256').hex()[:16]
    credentials=folder/'doktorlar.txt'
    admin_file=folder/'yonetici.txt'
    admin_password=hmac.digest(app.secret_key,b'medcore:site-admin:v1','sha256').hex()[:20]
    admin_file.write_text('Yönetici kullanıcı adı | Parola\nadmin | '+admin_password+'\n',encoding='utf-8-sig')
    credentials.write_text('Yerel demo • Bu dosyayı paylaşmayın.\nKod | Parola | Doktor | Hastane | Poliklinik\n'+
        '\n'.join(f"{code} | {password(code)} | {d['name']} | {SITES[d['site']]} | {DEPTS[d['dept']]}"
                  for code,d in DOCS.items()),encoding='utf-8-sig')

    ops=Operations(folder)
    seed=seed_once(app,DOCS,TIMES,now,folder)

    @app.before_request
    def connect():
        g.started=monotonic()
        if request.method=='POST' and (not request.is_json or request.headers.get('X-MedCore')!='1'):
            abort(403)
        g.db = sqlite3.connect(database,timeout=8)
        g.db.row_factory=sqlite3.Row
        g.db.execute('PRAGMA foreign_keys=ON')
        if request.endpoint=='endpoint':seed(g.db)

    @app.teardown_request
    def close(exc):
        if 'db' in g:
            g.db.close()

    @app.after_request
    def headers(response):
        op=(request.view_args or {}).get('op')
        if op and op not in ('ops','revision') and hasattr(g,'started'):
            allowed=('state','login','logout','register','book','list','arrive','call','cancel','guide',
                     'route','predict','slots','finish','results','priority','undo','redo','admin_map','monitor','maintenance')
            ops.record(op if op in allowed else 'other',response.status_code,monotonic()-g.started)
        response.headers['Cache-Control']='no-store'
        response.headers['X-Frame-Options']='DENY'
        return response

    @app.get('/')
    def index():
        return render_template('portal.html')

    @app.errorhandler(ValueError)
    def invalid(e):
        return jsonify(error=str(e)),400

    @app.errorhandler(sqlite3.IntegrityError)
    def conflict(e):
        return jsonify(error='Kayıt zaten var veya randevu saati dolu.'),409

    def check(ok,reason='Geçersiz seçim.'):
        if not ok:
            raise ValueError(reason)

    def symptoms(data,optional=False):
        s=data.get('symptoms',{})
        check(isinstance(s,dict) and all(k in FEATURES and type(v)==int and 1<=v<=7 for k,v in s.items()))
        if s or not optional:
            check(len(s)>=3,'En az üç belirti seçin.')
            return s,*predict(s)
        return {},'',0

    def public_route(info,mode):
        check(mode!='fire')
        plan=route(info['code'],info['site'],mode,DEPTS)
        plan.pop('trace')
        plan.pop('edges')
        return plan

    @app.post('/portal/<op>')
    def endpoint(op):
        d=request.get_json()
        check(isinstance(d,dict))
        db=g.db
        if op=='logout':
            session.clear()
            return {}
        if op in ('register','login'):
            role=d.get('role','patient')
            check(role in ('patient','doctor','admin'))
            doctor=role=='doctor'
            admin=role=='admin'
            login=str(d.get('login','')).strip().upper()
            pw=d.get('pw','')
            if (admin or doctor) and isinstance(pw,str):
                pw=pw.strip()
            check(isinstance(pw,str) and 8<=len(pw)<=128,'Şifre 8–128 karakter olmalı.')
            if admin:
                check(op=='login' and secrets.compare_digest(login.encode(),b'ADMIN') and
                      secrets.compare_digest(admin_password.encode(),pw.encode()),
                      'Yönetici kullanıcı adı veya şifre hatalı.')
                uid='admin'
            elif doctor:
                check(op=='login' and login in DOCS and secrets.compare_digest(password(login).encode(),pw.encode()),
                      'Doktor kodu veya şifre hatalı.')
                uid=login
            else:
                check(re.fullmatch('[0-9]{11}',login),'11 haneli kimlik numarası girin.')
                digest=hmac.digest(app.secret_key,('patient:'+login).encode(),'sha256').hex()
                if op=='register':
                    name=' '.join(str(d.get('name','')).split())
                    check(3<=len(name.encode())<50 and name.isprintable(),'Ad soyad alanını kontrol edin.')
                    db.execute('INSERT INTO users(login,name,pw) VALUES(?,?,?)',(digest,name,generate_password_hash(pw)))
                    db.commit()
                u=db.execute('SELECT * FROM users WHERE login=?',(digest,)).fetchone()
                valid = u and (secrets.compare_digest(sample_password(app.secret_key,login).encode(),pw.encode())
                               if u['pw']=='@sample' else check_password_hash(u['pw'],pw))
                check(valid,'Kimlik numarası veya şifre hatalı.')
                uid=u['id']
            session.clear()
            session.update(uid=uid,doctor=doctor,admin=admin)
            return {}
        uid=session.get('uid')
        if uid is None:
            return {'guest':True} if op=='state' else ({'error':'Tekrar giriş yapın.'},401)
        doc=session.get('doctor',False)
        admin=session.get('admin',False)
        if op in ('monitor','ops','maintenance','admin_map') and not admin:
            abort(403)
        if admin:
            if op=='state':
                return dict(guest=False,admin=True,doctor=False,name='Site yöneticisi',uid='admin',
                            doctors=DOCS,sites=SITES,depts=DEPTS,today=now().date().isoformat())
            if op=='ops':
                return ops.status(db)
            if op=='maintenance':
                return ops.perform(db,d.get('action'))
            if op=='monitor':
                return admin_report(db,d,DOCS,SITES,DEPTS,now().date().isoformat())
            if op!='admin_map':
                abort(403)
            code=str(d.get('code',''))
            check(code in DOCS,'Doktor kodu geçersiz.')
            info=DOCS[code]
            if op=='admin_map':
                mode=d.get('mode','auto')
                check(mode in MODES)
                return route(info['code'],info['site'],mode,DEPTS)
        if op=='book' and ops.pause_until>monotonic():
            return jsonify(error='Bakım nedeniyle randevu alımı kısa süreliğine duraklatıldı. Birkaç dakika sonra tekrar deneyin.'),503
        today=now().date()
        stamp=now().strftime('%Y-%m-%dT%H:%M')
        if op=='state':
            name=DOCS[uid]['name'] if doc else db.execute('SELECT name FROM users WHERE id=?',(uid,)).fetchone()[0]
            return dict(demo=current_app.config.get("DEMO",False),name=name,doctor=doc,uid=uid,today=today.isoformat(),stamp=stamp,
                        depts=DEPTS,sites=SITES,doctors=DOCS,features=[] if doc else FEATURES)
        if not doc and op=='guide':
            info=DOCS.get(str(d.get('code')))
            mode=d.get('mode','auto')
            check(info and mode in MODES)
            return public_route(info,mode)
        if not doc and op=='predict':
            s,disease,dept=symptoms(d)
            return dict(disease=disease,dept=dept)
        if op in ('slots','book') and not doc:
            code=str(d.get('code',''))
            check(code in DOCS)
            date=str(d.get('date',''))
            check(re.fullmatch(r'\d{4}-\d\d-\d\d',date))
            day=datetime.fromisoformat(date).date()
            check(today<=day<=today+timedelta(days=60),'Önümüzdeki 60 gün içinde bir tarih seçin.')
            if op=='book':
                db.execute('BEGIN IMMEDIATE')
            busy={r[0] for r in db.execute("SELECT slot FROM visits WHERE (doc=? OR uid=?) AND status!='cancelled'",(code,uid))}
            free=[t for t in TIMES if date+'T'+t>stamp and date+'T'+t not in busy]
            if op=='slots':
                return dict(free=free,times=TIMES)
            check(d.get('time') in free,'Saat uygun değil. Uygun saatleri tekrar kontrol edin.')
            s,disease,dept=symptoms(d,True)
            check(dept!=21,'Acil servis için planlı randevu oluşturulamaz.')
            visit=db.execute('INSERT INTO visits(uid,doc,slot,symptoms,suggestion) VALUES(?,?,?,?,?)',
                 (uid,code,date+'T'+d['time'],json.dumps(s),disease)).lastrowid
            db.commit()
            return dict(id=visit)

        where='v.doc=?' if doc else 'v.uid=?'
        sql='SELECT v.*,u.name,e.body AS exam FROM visits v JOIN users u ON v.uid=u.id LEFT JOIN examinations e ON e.visit=v.id WHERE '+where
        if doc and op in ('list','revision'):
            db.execute('BEGIN')
            version = db.execute('SELECT rev FROM schedule_versions WHERE doc=?',(uid,)).fetchone()
            rev = version[0] if version else 0
            if op=='revision':
                return dict(rev=rev,today=today.isoformat())
        if op=='list':
            report={}
            queue=[]
            if doc:
                day=d.get('date','')
                check(isinstance(day,str))
                if day:
                    check(re.fullmatch(r'\d{4}-\d\d-\d\d',day))
                    try:
                        datetime.fromisoformat(day)
                    except ValueError:
                        raise ValueError('Geçerli bir tarih seçin.')
                condition = " AND substr(slot,1,10)=?" if day else ""
                params = (uid,day) if day else (uid,)
                rows=[dict(r) for r in db.execute(sql+condition+" ORDER BY arrival,v.id",params)]
                num=d.get('number',0)
                check(type(num)==int and 0<=num<2147483648)
                schedule={t:None for t in TIMES}
                focus=day or today.isoformat()
                counts={}
                for r in rows:
                    date=r['slot'][:10]
                    counts[date]=counts.get(date,0)+1
                    if date==focus and r['status']!='cancelled':
                        schedule[r['slot'][-5:]]=r['status']
                total=len(rows)
                rows,queue,_=doctor_view(rows,DOCS[uid]['dept'],d.get('order'),num,queue_day=today.isoformat())
                report.update(schedule=schedule,counts=counts,total=total,rev=rev,today=today.isoformat())
            else:
                rows=[dict(r) for r in db.execute(sql+' ORDER BY slot',(uid,))]
                for r in rows:
                    if r['status']=='waiting':
                        before=db.execute("""SELECT count(*) FROM visits WHERE doc=? AND status='waiting'
                            AND substr(slot,1,10)=? AND (priority>? OR (priority=? AND arrival<?))""",
                            (r['doc'],r['slot'][:10],r['priority'],r['priority'],r['arrival'])).fetchone()[0]
                        r['position']=before+1
            for row in rows:
                row['exam']=json.loads(row['exam']) if row['exam'] else None
                row['symptoms']=json.loads(row['symptoms'])
                row['redo']=row['pos']+1<len(json.loads(row.pop('history')))
            return dict(rows=rows,queue=queue,report=report)
        db.execute('BEGIN IMMEDIATE')
        if doc and op=='call':
            data=[dict(r) for r in db.execute(sql+" AND status='waiting' AND substr(slot,1,10)=? ORDER BY arrival",(uid,today.isoformat()))]
            check(not db.execute(sql+" AND status='called' AND substr(slot,1,10)=?",(uid,today.isoformat())).fetchone(),'Önce açık muayeneyi bitirin.')
            target=doctor_view(data,DOCS[uid]['dept'],call=True)
            check(target,'Bekleyen hasta yok.')
            db.execute("UPDATE visits SET status='called' WHERE id=?",(target,))
            db.commit()
            return dict(id=target)
        key=d.get('id')
        check(type(key)==int and 0<key<2147483648)
        row=db.execute(sql+' AND v.id=?',(uid,key)).fetchone()
        check(row,'Randevu bulunamadı.')
        status=row['status']
        if not doc and op=='route' and status!='cancelled':
            info=DOCS[row['doc']]
            mode=d.get('mode','auto')
            check(mode in MODES)
            return public_route(info,mode)
        if doc and op=='results' and status=='done' and row['exam']:
            body=json.loads(row['exam'])
            pending=d.get('results')
            check(isinstance(pending,dict) and pending and d.get('confirm') is True)
            for k,v in pending.items():
                check(k in ('mr','lab','other') and body[k] and not body[k+'Result'],'İstem bulunamadı veya sonuç zaten girildi.')
                check(isinstance(v,str) and v.strip() and len(v)<=1000)
                body[k+'Result']=v.strip()
            body['updated']=stamp
            db.execute('UPDATE examinations SET body=? WHERE visit=?',(json.dumps(body,ensure_ascii=False),key))
            db.execute('UPDATE visits SET status=status WHERE id=?',(key,))
            db.commit()
            return {}
        if not doc and op=='cancel' and status=='booked' and row['slot']>stamp:
            db.execute("UPDATE visits SET status='cancelled' WHERE id=?",(key,))
        elif op=='arrive' and status=='booked' and row['slot'][:10]==today.isoformat():
            seq=db.execute('INSERT INTO arrivals DEFAULT VALUES').lastrowid
            db.execute("UPDATE visits SET status='waiting',arrival=? WHERE id=?",(seq,key))
        elif doc and op in ('priority','undo','redo') and status=='waiting' and row['slot'][:10]==today.isoformat():
            level=d.get('level')
            check(op!='priority' or type(level)==int)
            change=change_priority(row,op,level)
            db.execute('UPDATE visits SET priority=?,history=?,pos=? WHERE id=?',(*change,key))
        elif doc and op=='finish' and status=='called' and row['slot'][:10]==today.isoformat():
            exam=d.get('exam')
            check(isinstance(exam,dict) and d.get('confirm') is True,'Muayeneyi kontrol edip onaylayın.')
            body={}
            for field in ('diagnosis','notes','rx','referral','reason','lab','mr','other','labResult','mrResult','otherResult'):
                val=exam.get(field,'')
                check(isinstance(val,str) and len(val)<=1000)
                body[field]=val.strip()
            check(body['diagnosis'],'Tanı veya ön değerlendirme girin.')
            ref=body['referral']
            check(not ref or (ref in {str(k) for k in DEPTS if k!=DOCS[uid]['dept']} and body['reason']),'Sevk bölümü ve gerekçesini kontrol edin.')
            for key8 in ('lab','mr','other'):
                check(not body[key8+'Result'] or body[key8],'Sonuç için ilgili tetkik adını da yazın.')
            body['completed']=stamp
            db.execute('INSERT INTO examinations VALUES(?,?)',(key,json.dumps(body,ensure_ascii=False)))
            db.execute("UPDATE visits SET status='done' WHERE id=?",(key,))
        else:
            raise ValueError('Bu randevunun durumu değişmiş veya yetkiniz yok. Listeyi yenileyin.')
        db.commit()
        return {}
    return app
