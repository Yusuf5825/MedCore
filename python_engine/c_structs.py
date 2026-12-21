import ctypes as ct
from enum import IntEnum


MAX_NAME = 50
MAX_DISEASE = 100
MAX_DEPARTMENT = 50

MAX_VERTICES = 50
MAX_LOCATION_NAME = 64


# Triyaj kategorileri

class TriageLevel(IntEnum):
    UNASSIGNED = 0
    GREEN = 1
    YELLOW = 2
    RED = 3


# Arama algoritmalari

class SearchAlgorithm(IntEnum):
    AVL = 0
    BINARY = 1
    LINEAR = 2


# Siralama algoritmalari

class SortAlgorithm(IntEnum):
    QUICK = 0
    MERGE = 1


# Siralama kriterleri

class SortCriteria(IntEnum):
    ID = 0
    AGE = 1
    NAME = 2
    SCORE = 3
    REGISTRATION = 4
    TRIAGE = 5


class SortOrder(IntEnum):
    ASCENDING = 0
    DESCENDING = 1


# Hastane konumlari

class HospitalLocation(IntEnum):
    ENTRANCE = 0
    RECEPTION = 1
    CORRIDOR_A = 2
    CORRIDOR_B = 3
    CARDIOLOGY = 4
    INTERNAL_MEDICINE = 5
    ORTHOPEDICS = 6
    NEUROLOGY = 7
    LABORATORY = 8
    RADIOLOGY = 9

    GASTROENTEROLOGY = 10
    INFECTIOUS_DISEASES = 11
    DERMATOLOGY = 12
    ENDOCRINOLOGY = 13
    ENT = 14
    UROLOGY = 15
    VASCULAR_SURGERY = 16
    GENERAL_SURGERY = 17
    RHEUMATOLOGY = 18
    ALLERGY = 19
    PULMONOLOGY = 20
    EMERGENCY = 21

    TRIAGE_DESK = 22
    RED_AREA = 23
    YELLOW_AREA = 24
    GREEN_AREA = 25

    FLOOR1_HALL = 26
    FLOOR2_HALL = 27

    LIFT_GROUND = 28
    LIFT_FLOOR1 = 29
    LIFT_FLOOR2 = 30

    STAIR_GROUND = 31
    STAIR_FLOOR1 = 32
    STAIR_FLOOR2 = 33


# Patient struct

class Patient(ct.Structure):

    _fields_ = [
        ("id", ct.c_int),

        ("name", ct.c_char * MAX_NAME),
        ("surname", ct.c_char * MAX_NAME),

        ("age", ct.c_int),
        ("gender", ct.c_char * 16),

        ("disease", ct.c_char * MAX_DISEASE),
        ("department", ct.c_char * MAX_DEPARTMENT),

        ("prediction_score", ct.c_float),

        ("registration_order", ct.c_int),

        ("triage_level", ct.c_int)
    ]


# Siralama performans bilgileri

class SortStats(ct.Structure):

    _fields_ = [
        ("comparisons", ct.c_longlong),
        ("swaps", ct.c_longlong),
        ("moves", ct.c_longlong),
        ("execution_time", ct.c_double)
    ]


# Arama performans bilgileri

class SearchStats(ct.Structure):

    _fields_ = [
        ("comparisons", ct.c_longlong),
        ("execution_time", ct.c_double),
        ("found", ct.c_int)
    ]


# Dijkstra sonuc yapisi

class RouteResult(ct.Structure):

    _fields_ = [
        ("path", ct.c_int * MAX_VERTICES),
        ("pathLength", ct.c_int),
        ("totalDistance", ct.c_int),
        ("found", ct.c_int),
        ("visitedNodes", ct.c_int),
        ("comparisons", ct.c_longlong),
        ("execution_time", ct.c_double)
    ]


# Graph struct

class Graph(ct.Structure):

    _fields_ = [
        (
            "matrix",
            (ct.c_int * MAX_VERTICES) * MAX_VERTICES
        ),

        (
            "names",
            (ct.c_char * MAX_LOCATION_NAME) * MAX_VERTICES
        ),

        ("vertexCount", ct.c_int)
    ]


# Hospital Dashboard istatistikleri

class HospitalStats(ct.Structure):

    _fields_ = [
        ("total_patients", ct.c_int),
        ("waiting_patients", ct.c_int),
        ("undo_count", ct.c_int),
        ("redo_count", ct.c_int),
        ("department_count", ct.c_int)
    ]