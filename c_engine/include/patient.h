#ifndef PATIENT_H
#define PATIENT_H

#define MAX_NAME 50
#define MAX_DISEASE 100
#define MAX_DEPARTMENT 50

typedef struct
{
    int id;

    char name[MAX_NAME];
    char surname[MAX_NAME];

    int age;
    char gender[16];

    char disease[MAX_DISEASE];
    char department[MAX_DEPARTMENT];

    float prediction_score;

    int registration_order;
    int triage_level;

} Patient;


// Fonksiyon prototipleri

Patient createPatient(
    int id,
    const char* name,
    const char* surname,
    int age,
    const char* gender
);

void printPatient(Patient patient);

void setPrediction(
    Patient* patient,
    const char* disease,
    const char* department,
    float prediction_score
);
typedef enum
{
    TRIAGE_UNASSIGNED = 0,
    TRIAGE_GREEN = 1,
    TRIAGE_YELLOW = 2,
    TRIAGE_RED = 3

} TriageLevel;

#endif