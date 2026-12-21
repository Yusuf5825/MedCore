"""Persistent local patient fixtures. Keep manual bookings outside the rotating schedule."""
from datetime import timedelta
from random import Random
from threading import Lock
import hmac
import secrets

FIRST='Selma Emir Ayşe Ege Aslı Cem Engin Gül Mina Ela Harun Ömer Buse Mete Cansu Mert İrem Barış Ada Hakan Emel Ece Arda Fatih Elif Zeynep Deniz Burak Gökçe Aylin Yaren Nisa Kaan Emre Zehra Bora Eylül Fırat Arzu Sibel Eren Ali Derya Selim Can Melis'.split()
LAST='Durmaz Aksoy Bilgin Özkan Şahin Kurt Çetin Aslan Ünal Kılıç Yalçın Özdemir Yılmaz Aydın Sönmez Duman Kaya Kaplan Güner Bulut Demir Avcı Ergin Şen Korkmaz İnce Sağlam Çakır Sarı Yavuz Uslu Yıldırım Bayrak Işık Kara Ateş Acar Güneş Polat'.split()


def sample_password(key, login):
    # Like the doctor's code, each synthetic account receives a per-installation password.
    return hmac.digest(key, ('sample-password:' + login).encode(), 'sha256').hex()[:20]


def seed_once(app, doctors, times, clock, folder):
    mutex = Lock()
    prepared = None
    output = folder/'ornek_hastalar.txt'

    def seed(db):
        nonlocal prepared
        today = clock().date()
        with mutex:
            if prepared == today and output.exists():
                return
            with db:
                db.execute('BEGIN IMMEDIATE')
                db.execute('''CREATE TABLE IF NOT EXISTS samples(
                    uid INTEGER PRIMARY KEY REFERENCES users(id), login TEXT UNIQUE,
                    visit INTEGER UNIQUE REFERENCES visits(id), home TEXT)''')
                db.execute('CREATE TABLE IF NOT EXISTS sample_days(day TEXT PRIMARY KEY)')
                if db.execute('INSERT OR IGNORE INTO sample_days VALUES(?)', (today.isoformat(),)).rowcount:
                    # V2 filler accounts had no password. Archive in place under their old code.
                    db.execute("""UPDATE visits SET doc='v2:'||doc WHERE doc NOT LIKE 'v2:%'
                                AND uid IN (SELECT id FROM users WHERE login LIKE 'sample:%' AND pw='')""")
                    names = [a+' '+b for a in FIRST for b in LAST]
                    rng = Random(app.secret_key)
                    rng.shuffle(names)
                    for idx, code in enumerate(doctors):
                        group = names[idx*20:(idx+1)*20]
                        plan(db, code, group, times, today, app.secret_key)

            lines = ['Doktor kodu | Örnek kimlik | Parola | Ad soyad']
            for code, login, name in db.execute("""SELECT s.home,s.login,u.name FROM samples s
                                                    JOIN users u ON u.id=s.uid ORDER BY s.home,u.name"""):
                lines.append(f'{code} | {login} | {sample_password(app.secret_key, login)} | {name}')
            output.write_text('\n'.join(lines)+'\n', encoding='utf-8-sig')
            prepared = today
    return seed


def plan(db, code, names, times, today, key):
    day = today.isoformat()
    rng = Random(day + code)
    previous = db.execute("""SELECT v.* FROM samples s JOIN visits v ON v.id=s.visit
                           WHERE s.home=? ORDER BY v.id""", (code,)).fetchall()
    # Only untouched, expired fixtures are moved. Additional user bookings are never moved.
    expired = [r for r in previous if r['slot'][:10] < day and (
        r['status']=='booked' or (r['status']=='waiting' and len(r['history'])==3))]
    work = [(r['id'], None) for r in expired] + [(None, n) for n in names[len(previous):]]
    existing = {r[0] for r in db.execute(
        "SELECT slot FROM visits WHERE doc=? AND status!='cancelled' AND slot>=?", (code,day))}
    # An example patient may have booked another visit through the regular portal.
    # Reserve their other visits too, even if the doctor differs.
    existing.update(r[0] for r in db.execute(
        '''SELECT v.slot FROM visits v JOIN samples s ON v.uid=s.uid
           WHERE s.home=? AND v.id!=s.visit AND v.status!='cancelled' AND v.slot>=?''', (code,day)))
    slots = []
    offset = 0
    while len(slots) < len(work):
        prefix = (today+timedelta(days=offset)).isoformat()+'T'
        count = (11,6,3)[min(offset,2)]
        taken = sum(r['slot'].startswith(prefix) and r['status']!='cancelled' for r in previous)
        # Keep the two walkthroughs reproducible, vary the remaining doctors' availability.
        reserved = ('11:30','15:30') if code in ('D1181','D1071') else (
            rng.choice(times[:6]), rng.choice(times[6:]))
        pool = [prefix+t for t in times if t not in reserved and prefix+t not in existing]
        slots.extend(rng.sample(pool, min(len(pool),max(0,count-taken))))
        offset += 1
    for (visit, name), slot in zip(work, slots):
        if visit is not None:
            db.execute("""UPDATE visits SET slot=?, status='booked',arrival=NULL,
                          priority=1,history='[1]',pos=0 WHERE id=?""", (slot, visit))
            continue
        while True:
            # Leading zero deliberately keeps these identifiers fictional.
            login = '09' + str(secrets.randbelow(10**9)).zfill(9)
            digest = hmac.digest(key, ('patient:'+login).encode(),'sha256').hex()
            row = db.execute("INSERT OR IGNORE INTO users(login,name,pw) VALUES(?,?,'@sample')", (digest,name))
            if row.rowcount:
                break
        uid = row.lastrowid
        visit = db.execute("""INSERT INTO visits(uid,doc,slot,symptoms,suggestion)
                            VALUES(?,?,?,'{}','')""", (uid,code,slot)).lastrowid
        db.execute('INSERT INTO samples VALUES(?,?,?,?)', (uid,login,visit,code))

    waiting = db.execute("""SELECT v.id FROM samples s JOIN visits v ON v.id=s.visit
                            WHERE s.home=? AND slot LIKE ? AND status='booked'
                            ORDER BY slot LIMIT 4""", (code,day+'%')).fetchall()
    for row, level in zip(waiting,(1,2,1,3)):
        seq = db.execute('INSERT INTO arrivals DEFAULT VALUES').lastrowid
        db.execute("UPDATE visits SET status='waiting',arrival=?,priority=?,history=? WHERE id=?",
                   (seq,level,f'[{level}]',row[0]))

