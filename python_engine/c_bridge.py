import ctypes as ct
from pathlib import Path
from threading import RLock
import os
import struct
import atexit

from .c_structs import (
    Patient,
    SortStats,
    SearchStats,
    RouteResult,
    Graph,
    HospitalStats,
    TriageLevel,
    SearchAlgorithm,
    SortAlgorithm,
    SortCriteria,
    SortOrder,
    HospitalLocation
)


BASE_DIR = Path(__file__).resolve().parent.parent

DLL_PATH = (
    BASE_DIR
    / "c_engine"
    / "build"
    / "hospital.dll"
)


def encode_text(text):
    return str(text).encode("utf-8")


def decode_text(text):
    return bytes(text).split(b"\0", 1)[0].decode("utf-8")


def struct_to_dict(value):

    return {
        name: getattr(value, name)
        for name, _ in value._fields_
    }


def patient_to_dict(patient):

    return {
        "id": patient.id,

        "name": decode_text(patient.name),
        "surname": decode_text(patient.surname),

        "age": patient.age,
        "gender": decode_text(patient.gender),

        "disease": decode_text(patient.disease),

        "department": decode_text(
            patient.department
        ),

        "prediction_score": float(
            patient.prediction_score
        ),

        "registration_order":
            patient.registration_order,

        "triage_level": patient.triage_level,

        "triage_name":
            TriageLevel(patient.triage_level).name
    }
class HospitalBridge:

    def __init__(self):

        if struct.calcsize("P") != 8:
            raise RuntimeError(
                "64 bit Python kullanmalisin."
            )

        if not DLL_PATH.exists():
            raise FileNotFoundError(
                f"DLL bulunamadi: {DLL_PATH}"
            )

        self._lock = RLock()
        self._closed = True

        self._dll_directory = None

        # MSYS2 DLL bagimliliklari

        runtime_path = Path(
            "C:/msys64/ucrt64/bin"
        )

        if os.name == "nt" and runtime_path.exists():

            self._dll_directory = (
                os.add_dll_directory(
                    str(runtime_path)
                )
            )

        self.lib = ct.CDLL(str(DLL_PATH))

        self._configure_functions()

        if not self.lib.hospital_init():
            raise RuntimeError(
                "Hospital API baslatilamadi."
            )

        self._closed = False

        atexit.register(self.close)
    def _configure_functions(self):

        I = ct.c_int
        S = ct.c_char_p
        F = ct.c_float

        P = ct.POINTER

        def bind(name, args, result=I):

            function = getattr(self.lib, name)

            function.argtypes = args
            function.restype = result


        # Sistem yonetimi

        bind("hospital_init", [])

        bind("hospital_cleanup", [], None)

        bind(
            "hospital_get_stats",
            [P(HospitalStats)]
        )


        # Hasta yonetimi

        bind(
            "hospital_add_patient",
            [I, S, S, I, S]
        )

        bind("hospital_delete_patient", [I])

        bind(
            "hospital_update_patient",
            [P(Patient)]
        )

        bind(
            "hospital_get_patient",
            [I, P(Patient)]
        )

        bind("hospital_patient_count", [])


        # Hastalik tahmini

        bind(
            "hospital_set_prediction",
            [I, S, S, F]
        )


        # Triyaj

        bind(
            "hospital_set_triage",
            [I, I]
        )

        bind(
            "hospital_get_triage",
            [I]
        )

        bind(
            "hospital_triage_count",
            [I, I]
        )


        # Undo / Redo

        bind("hospital_undo", [])

        bind("hospital_redo", [])


        # Listeleme

        bind(
            "hospital_list_patients",
            [P(Patient), I]
        )


        # Siralama

        bind(
            "hospital_sort_patients",
            [P(Patient), I, I, I, I, P(SortStats)]
        )


        # Arama

        bind(
            "hospital_search_patient",
            [I, I, P(Patient), P(SearchStats)]
        )


        # Priority Queue

        bind("hospital_enqueue", [I, I])

        bind(
            "hospital_dequeue",
            [I, P(I)]
        )

        bind(
            "hospital_peek_queue",
            [I, P(I)]
        )

        bind(
            "hospital_cancel_queue",
            [I, I]
        )

        bind("hospital_queue_size", [I])

        bind(
            "hospital_list_queue",
            [I, P(I), I]
        )


        # Dijkstra

        bind(
            "hospital_get_route",
            [I, I, P(RouteResult)]
        )

        bind(
            "hospital_close_corridor",
            [I, I]
        )

        bind(
            "hospital_open_corridor",
            [I, I]
        )

        bind(
            "hospital_get_graph",
            [P(Graph)]
        )
    def add_patient(
        self,
        id,
        name,
        surname,
        age,
        gender
    ):

         with self._lock:

            return bool(
                self.lib.hospital_add_patient(
                    id,
                    encode_text(name),
                    encode_text(surname),
                    age,
                    encode_text(gender)
                )
            )


    def delete_patient(self, id):

        with self._lock:

            return bool(
                self.lib.hospital_delete_patient(id)
            )


    def patient_count(self):

        with self._lock:

            return self.lib.hospital_patient_count()
    def get_patient(self, id):

         with self._lock:

            patient = Patient()

            success = self.lib.hospital_get_patient(
                id,
                ct.byref(patient)
            )

            if not success:
                return None

            return patient_to_dict(patient)
    def update_patient(self, id, **changes):

         with self._lock:

            patient = Patient()

            success = self.lib.hospital_get_patient(
                id,
                ct.byref(patient)
            )

            if not success:
                return False


            text_fields = {
                "name": 50,
                "surname": 50,
                "gender": 16,
                "disease": 100,
                "department": 50
            }

            allowed_fields = set(text_fields) | {
                "age",
                "prediction_score",
                "triage_level"
            }


            for key, value in changes.items():

                if key not in allowed_fields:
                    raise ValueError(
                        f"Gecersiz alan: {key}"
                    )

                if key in text_fields:

                    value = encode_text(value)

                    if len(value) >= text_fields[key]:
                        raise ValueError(
                            f"{key} cok uzun."
                        )

                setattr(patient, key, value)


            return bool(
                self.lib.hospital_update_patient(
                    ct.byref(patient)
                )
            )
    def set_prediction(
        self,
        id,
        disease,
        department,
        score
    ):

         with self._lock:

            return bool(
                self.lib.hospital_set_prediction(
                    id,
                    encode_text(disease),
                    encode_text(department),
                    float(score)
                )
            )


    def set_triage(self, id, level):

        with self._lock:

            return bool(
                self.lib.hospital_set_triage(
                    id,
                    int(level)
                )
            )


    def get_triage(self, id):

        with self._lock:

            result = self.lib.hospital_get_triage(id)

            if result == -1:
                return None

            return TriageLevel(result)


    def triage_count(self, department_id, level):

        with self._lock:

            result = self.lib.hospital_triage_count(
                int(department_id),
                int(level)
            )

            if result < 0:
                raise ValueError(
                    "Gecersiz bolum veya kategori."
                )

            return result
    def undo(self):

         with self._lock:

            return bool(
                self.lib.hospital_undo()
            )


    def redo(self):

        with self._lock:

            return bool(
                self.lib.hospital_redo()
            )
    def list_patients(self):

         with self._lock:

            count = self.patient_count()

            if count == 0:
                return []

            patients = (Patient * count)()

            result = self.lib.hospital_list_patients(
                patients,
                count
            )

            if result < 0:
                raise RuntimeError(
                    "Hasta listeleme basarisiz."
                )

            return [
                patient_to_dict(patients[i])
                for i in range(result)
            ]
    def sort_patients(
        self,
        algorithm=SortAlgorithm.QUICK,
        criteria=SortCriteria.ID,
        order=SortOrder.ASCENDING
    ):

         with self._lock:

            count = self.patient_count()

            stats = SortStats()

            patients = (Patient * count)()

            result = self.lib.hospital_sort_patients(
                patients,
                count,
                int(algorithm),
                int(criteria),
                int(order),
                ct.byref(stats)
            )

            if result < 0:
                raise RuntimeError(
                    "Siralama basarisiz."
                )

            return {
                "patients": [
                    patient_to_dict(patients[i])
                    for i in range(result)
                ],

                "stats": struct_to_dict(stats)
            }
    def search_patient(
        self,
        id,
        algorithm=SearchAlgorithm.AVL
    ):

        with self._lock:

            patient = Patient()

            stats = SearchStats()

            result = self.lib.hospital_search_patient(
                id,
                int(algorithm),
                ct.byref(patient),
                ct.byref(stats)
            )

            if result < 0:
                raise RuntimeError(
                    "Arama islemi basarisiz."
                )

            return {

                "patient": (
                    patient_to_dict(patient)
                    if result == 1
                    else None
                ),

                "stats": struct_to_dict(stats)
            }
    def enqueue(self, patient_id, department_id):

        with self._lock:

            return bool(
                self.lib.hospital_enqueue(
                    patient_id,
                    int(department_id)
                )
            )
    def dequeue(self, department_id):

        with self._lock:

            patient_id = ct.c_int()

            success = self.lib.hospital_dequeue(
                int(department_id),
                ct.byref(patient_id)
            )

            if not success:
                return None

            return self.get_patient(
                patient_id.value
            )
    def peek_queue(self, department_id):

        with self._lock:

            patient_id = ct.c_int()

            success = self.lib.hospital_peek_queue(
                int(department_id),
                ct.byref(patient_id)
            )

            if not success:
                return None

            return self.get_patient(
                patient_id.value
            )
    def cancel_queue(
        self,
        patient_id,
        department_id
    ):

        with self._lock:

            return bool(
                self.lib.hospital_cancel_queue(
                    patient_id,
                    int(department_id)
                )
            )
    def queue_size(self, department_id):

        with self._lock:

            result = self.lib.hospital_queue_size(
                int(department_id)
            )

            if result < 0:
                raise ValueError(
                    "Gecersiz bolum."
                )

            return result


    def list_queue(self, department_id):

        with self._lock:

            count = self.queue_size(department_id)

            if count == 0:
                return []

            ids = (ct.c_int * count)()

            result = self.lib.hospital_list_queue(
                int(department_id),
                ids,
                count
            )

            if result < 0:
                raise RuntimeError(
                    "Kuyruk listeleme basarisiz."
                )

            return [
                self.get_patient(ids[i])
                for i in range(result)
            ]
    def get_graph(self):

        with self._lock:

            graph = Graph()

            success = self.lib.hospital_get_graph(
                ct.byref(graph)
            )

            if not success:
                raise RuntimeError(
                    "Graf alinamadi."
                )

            count = graph.vertexCount


            nodes = [
                {
                    "id": i,
                    "name": decode_text(graph.names[i])
                }
                for i in range(count)
            ]


            edges = []

            for i in range(count):

                for j in range(i + 1, count):

                    weight = graph.matrix[i][j]

                    if weight > 0:

                        edges.append({
                            "source": i,
                            "destination": j,
                            "weight": weight
                        })


            return {
                "vertex_count": count,
                "nodes": nodes,
                "edges": edges
            }
    def get_route(self, source, destination):

        with self._lock:

            route = RouteResult()

            success = self.lib.hospital_get_route(
                int(source),
                int(destination),
                ct.byref(route)
            )

            graph = self.get_graph()

            names = {
                node["id"]: node["name"]
                for node in graph["nodes"]
            }


            path = [
                route.path[i]
                for i in range(route.pathLength)
            ]


            return {
                "found": bool(success),

                "path": path,

                "path_names": [
                    names[i]
                    for i in path
                ],

                "total_distance": (
                    route.totalDistance
                    if success
                    else None
                ),

                "visited_nodes": route.visitedNodes,

                "comparisons": route.comparisons,

                "execution_time": route.execution_time
            }
    def close_corridor(self, source, destination):

        with self._lock:

            return bool(
                self.lib.hospital_close_corridor(
                    int(source),
                    int(destination)
                )
            )


    def open_corridor(self, source, destination):

        with self._lock:

            return bool(
                self.lib.hospital_open_corridor(
                    int(source),
                    int(destination)
                )
            )
    def get_stats(self):

        with self._lock:

            stats = HospitalStats()

            success = self.lib.hospital_get_stats(
                ct.byref(stats)
            )

            if not success:
                raise RuntimeError(
                    "Istatistikler alinamadi."
                )

            return struct_to_dict(stats)


    def close(self):

        with self._lock:

            if not self._closed:

                self.lib.hospital_cleanup()

                self._closed = True

            if self._dll_directory is not None:

                self._dll_directory.close()

                self._dll_directory = None