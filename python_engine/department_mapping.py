# Egitim simulasyonu: klinik sevk veya triyaj kurali degildir.
DEPARTMENT_MAPPING = {
    'AIDS': (11, 'Enfeksiyon Hastaliklari'),
    'Dang hummasi': (11, 'Enfeksiyon Hastaliklari'),
    'Hepatit A': (11, 'Enfeksiyon Hastaliklari'),
    'Hepatit B': (11, 'Enfeksiyon Hastaliklari'),
    'Hepatit C': (11, 'Enfeksiyon Hastaliklari'),
    'Hepatit D': (11, 'Enfeksiyon Hastaliklari'),
    'Hepatit E': (11, 'Enfeksiyon Hastaliklari'),
    'Sitma': (11, 'Enfeksiyon Hastaliklari'),
    'Su cicegi': (11, 'Enfeksiyon Hastaliklari'),
    'Tifo': (11, 'Enfeksiyon Hastaliklari'),
    'Akne': (12, 'Dermatoloji'),
    'Impetigo': (12, 'Dermatoloji'),
    'Mantar enfeksiyonu': (12, 'Dermatoloji'),
    'Sedef hastaligi': (12, 'Dermatoloji'),
    'Alerji': (19, 'Alerji ve Immunoloji'),
    'Ilac reaksiyonu': (19, 'Alerji ve Immunoloji'),
    'Alkolik hepatit': (10, 'Gastroenteroloji'),
    'Gastroozofageal reflu': (10, 'Gastroenteroloji'),
    'Kronik kolestaz': (10, 'Gastroenteroloji'),
    'Peptik ulser': (10, 'Gastroenteroloji'),
    'Sarilik': (10, 'Gastroenteroloji'),
    'Artrit': (18, 'Romatoloji'),
    'Benign paroksismal pozisyonel vertigo': (14, 'KBB'),
    'Bronsiyal astim': (20, 'Gogus Hastaliklari'),
    'Tuberkuloz': (20, 'Gogus Hastaliklari'),
    'Zaturre': (20, 'Gogus Hastaliklari'),
    'Diyabet': (13, 'Endokrinoloji'),
    'Hipertiroidi': (13, 'Endokrinoloji'),
    'Hipoglisemi': (13, 'Endokrinoloji'),
    'Hipotiroidi': (13, 'Endokrinoloji'),
    'Felc (beyin kanamasi)': (21, 'Acil Servis'),
    'Kalp krizi': (21, 'Acil Servis'),
    'Gastroenterit': (5, 'Dahiliye'),
    'Soguk alginligi': (5, 'Dahiliye'),
    'Hemoroid': (17, 'Genel Cerrahi'),
    'Hipertansiyon': (4, 'Kardiyoloji'),
    'Idrar yolu enfeksiyonu': (15, 'Uroloji'),
    'Migren': (7, 'Noroloji'),
    'Osteoartrit': (6, 'Ortopedi'),
    'Servikal spondiloz': (6, 'Ortopedi'),
    'Varis': (16, 'Kalp ve Damar Cerrahisi'),
 }

def get_department(disease):
    return DEPARTMENT_MAPPING[disease]

def get_department_id(disease):
    department_id, department_name = get_department(disease)
    return int(department_id)
