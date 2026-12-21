#ifndef HOSPITAL_API_H
#define HOSPITAL_API_H

#include "patient.h"
#include "avl.h"
#include "stack.h"
#include "queue.h"
#include "sorting.h"
#include "search.h"
#include "graph.h"
#include "priority_queue.h"


// Windows DLL destegi

#if defined(_WIN32) && defined(HOSPITAL_BUILD_DLL)
    #define API __declspec(dllexport)
#else
    #define API
#endif


// Arama algoritmalari

typedef enum
{
    SEARCH_AVL,
    SEARCH_BINARY,
    SEARCH_LINEAR

} SearchAlgorithm;


// Siralama algoritmalari

typedef enum
{
    ALGORITHM_QUICK,
    ALGORITHM_MERGE

} SortAlgorithm;


// Sistem istatistikleri

typedef struct
{
    int total_patients;
    int waiting_patients;
    int undo_count;
    int redo_count;
    int department_count;

} HospitalStats;


// 1. Sistem yonetimi

API int hospital_init(void);

API void hospital_cleanup(void);

API int hospital_get_stats(HospitalStats* stats);


// 2. Hasta yonetimi

API int hospital_add_patient(
    int id,
    const char* name,
    const char* surname,
    int age,
    const char* gender
);

API int hospital_delete_patient(int id);

API int hospital_update_patient(const Patient* patient);

API int hospital_get_patient(int id, Patient* result);

API int hospital_patient_count(void);


// 3. MLP tahmin sonucu

API int hospital_set_prediction(
    int id,
    const char* disease,
    const char* department,
    float score
);


// 4. Undo / Redo

API int hospital_undo(void);

API int hospital_redo(void);


// 5. Listeleme ve siralama

API int hospital_list_patients(
    Patient* arr,
    int capacity
);

API int hospital_sort_patients(
    Patient* arr,
    int capacity,
    int algorithm,
    int criteria,
    int order,
    SortStats* stats
);


// 6. Arama algoritmalari

API int hospital_search_patient(
    int id,
    int algorithm,
    Patient* result,
    SearchStats* stats
);


// 7. Muayene kuyrugu

API int hospital_enqueue(
    int patient_id,
    int department_id
);

API int hospital_dequeue(
    int department_id,
    int* patient_id
);

API int hospital_peek_queue(
    int department_id,
    int* patient_id
);

API int hospital_cancel_queue(
    int patient_id,
    int department_id
);

API int hospital_queue_size(int department_id);

API int hospital_list_queue(
    int department_id,
    int* arr,
    int capacity
);


// 8. Hastane navigasyonu

API int hospital_get_route(
    int source,
    int destination,
    RouteResult* result
);

API int hospital_close_corridor(
    int source,
    int destination
);

API int hospital_open_corridor(
    int source,
    int destination
);

API int hospital_get_graph(Graph* result);

API int hospital_set_triage(
    int patient_id,
    int triage_level
);

API int hospital_get_triage(
    int patient_id
);

API int hospital_triage_count(
    int department_id,
    int triage_level
);
#endif