#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>

#include "hospital_api.h"


// Ana hasta kayit agaci

static AVLNode* root = NULL;


// Islem gecmisi

static Stack undoStack;
static Stack redoStack;


// Her bolum icin ayri kuyruk

static PriorityQueue departmentQueues[MAX_VERTICES];


// Hastane grafi

static Graph hospitalGraph;


// Orijinal hastane grafi

static Graph originalGraph;


// Sistem durumu

static int initialized = 0;


// Otomatik kayit sirasi

static int registrationCounter = 0;
static int isValidDepartment(int department_id)
{
    return isHospitalDepartment(department_id) &&
           department_id < hospitalGraph.vertexCount;
}


static int isPatientWaiting(int patient_id)
{
    for (int i = CARDIOLOGY;
         i <= EMERGENCY;
         i++)
    {
        if (priorityContains(
                &departmentQueues[i],
                patient_id
            ))
        {
            return 1;
        }
    }

    return 0;
}


static int isValidText(
    const char* text,
    size_t capacity
)
{
    return text != NULL &&
           text[0] != '\0' &&
           strlen(text) < capacity;
}
int hospital_init(void)
{
    if (initialized)
        return 1;


    root = NULL;

    initStack(&undoStack);
    initStack(&redoStack);


    for (int i = 0; i < MAX_VERTICES; i++)
    {
        initPriorityQueue(&departmentQueues[i]);
    }


    createHospitalGraph(&hospitalGraph);

    originalGraph = hospitalGraph;

    registrationCounter = 0;

    initialized = 1;

    return 1;
}
void hospital_cleanup(void)
{
    if (!initialized)
        return;


    clearStack(&undoStack);

    clearStack(&redoStack);


    for (int i = 0; i < MAX_VERTICES; i++)
    {
        clearPriorityQueue(&departmentQueues[i]);
    }


    freeTree(root);

    root = NULL;

    registrationCounter = 0;

    initialized = 0;
}
int hospital_add_patient(
    int id,
    const char* name,
    const char* surname,
    int age,
    const char* gender
)
{
    if (!initialized)
        return 0;


    if (id <= 0 ||
        age < 0 ||
        age > 120 ||
        registrationCounter == INT_MAX)
    {
        return 0;
    }


    Patient patient = {0};

    if (!isValidText(name, sizeof(patient.name)) ||
        !isValidText(surname, sizeof(patient.surname)) ||
        !isValidText(gender, sizeof(patient.gender)))
    {
        return 0;
    }


    if (searchPatient(root, id) != NULL)
        return 0;


    patient = createPatient(
        id,
        name,
        surname,
        age,
        gender
    );


    patient.registration_order =
        registrationCounter + 1;


    int success = insertWithHistory(
        &root,
        &undoStack,
        &redoStack,
        patient
    );


    if (success)
        registrationCounter++;


    return success;
}
int hospital_delete_patient(int id)
{
    if (!initialized)
        return 0;


    // Kuyrukta bekleyen hasta silinemez

    if (isPatientWaiting(id))
        return 0;


    return deleteWithHistory(
        &root,
        &undoStack,
        &redoStack,
        id
    );
}
int hospital_update_patient(const Patient* patient)
{
    if (!initialized || patient == NULL)
        return 0;


    AVLNode* found = searchPatient(
        root,
        patient->id
    );

    if (found == NULL)
        return 0;


    if (patient->age < 0 ||
        patient->age > 120 ||
        patient->triage_level < TRIAGE_UNASSIGNED ||
        patient->triage_level > TRIAGE_RED ||
        !isfinite(patient->prediction_score) ||
        patient->prediction_score < 0.0f ||
        patient->prediction_score > 1.0f)
    {
        return 0;
    }


    // Karakter dizilerinin sonlandigini kontrol et

    if (!memchr(patient->name, '\0',
                sizeof(patient->name)) ||

        !memchr(patient->surname, '\0',
                sizeof(patient->surname)) ||

        !memchr(patient->gender, '\0',
                sizeof(patient->gender)) ||

        !memchr(patient->disease, '\0',
                sizeof(patient->disease)) ||

        !memchr(patient->department, '\0',
                sizeof(patient->department)))
    {
        return 0;
    }


    // Kuyrukta bekleyen hastanin bolumu degistirilmez

    if (isPatientWaiting(patient->id) &&
        (strcmp(
            found->patient.department,
            patient->department
        ) != 0 || found->patient.triage_level != patient->triage_level))
    {
        return 0;
    }


    Patient updated = *patient;


    // Kayit sirasi korunur

    updated.registration_order =
        found->patient.registration_order;


    return updateWithHistory(
        &root,
        &undoStack,
        &redoStack,
        updated
    );
}
int hospital_get_patient(int id, Patient* result)
{
    if (!initialized || result == NULL)
        return 0;


    AVLNode* found = searchPatient(root, id);


    if (found == NULL)
        return 0;


    *result = found->patient;

    return 1;
}
int hospital_patient_count(void)
{
    if (!initialized)
        return 0;


    return countPatients(root);
}
int hospital_set_prediction(
    int id,
    const char* disease,
    const char* department,
    float score
)
{
    if (!initialized)
        return 0;


    AVLNode* found = searchPatient(root, id);


    if (found == NULL)
        return 0;


    Patient updated = found->patient;


    if (!isValidText(
            disease,
            sizeof(updated.disease)
        ) ||

        !isValidText(
            department,
            sizeof(updated.department)
        ) ||

        !isfinite(score) ||
        score < 0.0f ||
        score > 1.0f)
    {
        return 0;
    }


    setPrediction(
        &updated,
        disease,
        department,
        score
    );


    return hospital_update_patient(&updated);
}
int hospital_undo(void)
{
    if (!initialized)
        return 0;


    Action action;

    if (!peek(&undoStack, &action))
        return 0;


    // Hasta kuyruktayken kaydini geri alma

    int patient_id;

    if (action.type == INSERT)
        patient_id = action.after.id;
    else
        patient_id = action.before.id;


    if (isPatientWaiting(patient_id))
        return 0;


    return undo(
        &root,
        &undoStack,
        &redoStack
    );
}


int hospital_redo(void)
{
    if (!initialized)
        return 0;


    Action action;

    if (!peek(&redoStack, &action))
        return 0;


    int patient_id;

    if (action.type == INSERT)
        patient_id = action.after.id;
    else
        patient_id = action.before.id;


    if (isPatientWaiting(patient_id))
        return 0;


    return redo(
        &root,
        &undoStack,
        &redoStack
    );
}
int hospital_list_patients(
    Patient* arr,
    int capacity
)
{
    if (!initialized || capacity < 0)
        return -1;


    int count = countPatients(root);


    if (count == 0)
        return 0;


    if (arr == NULL || capacity < count)
        return -1;


    int index = 0;

    treeToArray(root, arr, &index);


    return index;
}
int hospital_sort_patients(
    Patient* arr,
    int capacity,
    int algorithm,
    int criteria,
    int order,
    SortStats* stats
)
{
    if (!initialized || stats == NULL)
        return -1;


    if (algorithm != ALGORITHM_QUICK &&
        algorithm != ALGORITHM_MERGE)
    {
        return -1;
    }


    if (criteria < SORT_BY_ID ||
        criteria > SORT_BY_TRIAGE)
    {
        return -1;
    }


    if (order != ASCENDING &&
        order != DESCENDING)
    {
        return -1;
    }


    resetSortStats(stats);


    int count = hospital_list_patients(
        arr,
        capacity
    );


    if (count < 0)
        return -1;


    if (count <= 1)
        return count;


    if (algorithm == ALGORITHM_QUICK)
    {
        quickSort(
            arr,
            count,
            (SortCriteria)criteria,
            (SortOrder)order,
            stats
        );
    }

    else
    {
        if (!mergeSort(
                arr,
                count,
                (SortCriteria)criteria,
                (SortOrder)order,
                stats
            ))
        {
            return -1;
        }
    }


    return count;
}
int hospital_search_patient(
    int id,
    int algorithm,
    Patient* result,
    SearchStats* stats
)
{
    if (!initialized ||
        result == NULL ||
        stats == NULL)
    {
        return -1;
    }


    resetSearchStats(stats);


    // AVL SEARCH

    if (algorithm == SEARCH_AVL)
    {
        AVLNode* found = avlSearchWithStats(
            root,
            id,
            stats
        );


        if (found == NULL)
            return 0;


        *result = found->patient;

        return 1;
    }


    if (algorithm != SEARCH_BINARY &&
        algorithm != SEARCH_LINEAR)
    {
        return -1;
    }


    // AVL -> Array

    int count = countPatients(root);


    if (count == 0)
        return 0;


    Patient* patients = malloc(
        count * sizeof(Patient)
    );


    if (patients == NULL)
        return -1;


    int index = 0;

    treeToArray(root, patients, &index);


    int found_index = -1;


    // BINARY SEARCH

    if (algorithm == SEARCH_BINARY)
    {
        found_index = binarySearch(
            patients,
            count,
            id,
            stats
        );
    }


    // LINEAR SEARCH

    else
    {
        found_index = linearSearch(
            patients,
            count,
            id,
            stats
        );
    }


    int success = 0;


    if (found_index >= 0)
    {
        *result = patients[found_index];

        success = 1;
    }


    free(patients);


    return success;
}
int hospital_enqueue(
    int patient_id,
    int department_id
)
{
    if (!initialized ||
        !isValidDepartment(department_id))
    {
        return 0;
    }


    // Hasta kayitli mi?

    AVLNode* found = searchPatient(root, patient_id);
    if (found == NULL || found->patient.triage_level == TRIAGE_UNASSIGNED)
        return 0;


    // Baska bir kuyrukta bekliyor mu?

    if (isPatientWaiting(patient_id))
        return 0;


    return priorityEnqueue(
        &departmentQueues[department_id],
        patient_id, found->patient.triage_level
    );
}
int hospital_dequeue(
    int department_id,
    int* patient_id
)
{
    if (!initialized ||
        !isValidDepartment(department_id) ||
        patient_id == NULL)
    {
        return 0;
    }


    return priorityDequeue(
        &departmentQueues[department_id],
        patient_id
    );
}
int hospital_peek_queue(
    int department_id,
    int* patient_id
)
{
    if (!initialized ||
        !isValidDepartment(department_id) ||
        patient_id == NULL)
    {
        return 0;
    }


    return priorityPeek(
        &departmentQueues[department_id],
        patient_id
    );
}
int hospital_cancel_queue(
    int patient_id,
    int department_id
)
{
    if (!initialized ||
        !isValidDepartment(department_id))
    {
        return 0;
    }


    return priorityRemove(
        &departmentQueues[department_id],
        patient_id
    );
}
int hospital_queue_size(int department_id)
{
    if (!initialized ||
        !isValidDepartment(department_id))
    {
        return -1;
    }


    return prioritySize(
        &departmentQueues[department_id]
    );
}
int hospital_list_queue(
    int department_id,
    int* arr,
    int capacity
)
{
    if (!initialized ||
        !isValidDepartment(department_id) ||
        capacity < 0)
    {
        return -1;
    }


    return priorityList(&departmentQueues[department_id], arr, capacity);
}
int hospital_get_route(
    int source,
    int destination,
    RouteResult* result
)
{
    if (!initialized || result == NULL)
        return 0;


    *result = dijkstra(
        &hospitalGraph,
        source,
        destination
    );


    return result->found;
}
int hospital_close_corridor(
    int source,
    int destination
)
{
    if (!initialized)
        return 0;


    return removeEdge(
        &hospitalGraph,
        source,
        destination
    );
}
int hospital_open_corridor(
    int source,
    int destination
)
{
    if (!initialized)
        return 0;


    if (source < 0 ||
        destination < 0 ||
        source >= originalGraph.vertexCount ||
        destination >= originalGraph.vertexCount)
    {
        return 0;
    }


    int weight =
        originalGraph.matrix[source][destination];


    if (weight <= 0)
        return 0;


    return addEdge(
        &hospitalGraph,
        source,
        destination,
        weight
    );
}
int hospital_get_graph(Graph* result)
{
    if (!initialized || result == NULL)
        return 0;


    *result = hospitalGraph;


    return 1;
}
int hospital_get_stats(HospitalStats* stats)
{
    if (!initialized || stats == NULL)
        return 0;


    stats->total_patients =
        countPatients(root);


    stats->waiting_patients = 0;


    for (int i = CARDIOLOGY;
         i <= EMERGENCY;
         i++)
    {
        stats->waiting_patients +=
            prioritySize(&departmentQueues[i]);
    }


    stats->undo_count = undoStack.size;

    stats->redo_count = redoStack.size;


    stats->department_count =
        EMERGENCY - CARDIOLOGY + 1;


    return 1;
}
int hospital_set_triage(int patient_id, int triage_level) {
    Patient p;
    if (triage_level < TRIAGE_GREEN || triage_level > TRIAGE_RED ||
        !hospital_get_patient(patient_id, &p) || isPatientWaiting(patient_id)) return 0;
    p.triage_level = triage_level;
    return hospital_update_patient(&p);
}
int hospital_get_triage(int patient_id) {
    Patient p;
    return hospital_get_patient(patient_id, &p) ? p.triage_level : -1;
}
int hospital_triage_count(int department_id, int triage_level) {
    if (!initialized || !isValidDepartment(department_id)) return -1;
    return priorityCount(&departmentQueues[department_id], triage_level);
}