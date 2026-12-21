#include <stdio.h>
#include <string.h>

#include "patient.h"


Patient createPatient(
    int id,
    const char* name,
    const char* surname,
    int age,
    const char* gender
)
{
    Patient patient = {0};

    patient.id = id;
    patient.age = age;

    snprintf(patient.name, sizeof(patient.name), "%s", name);

    snprintf(patient.surname, sizeof(patient.surname), "%s", surname);

    snprintf(patient.gender, sizeof(patient.gender), "%s", gender);

    strcpy(patient.disease, "Belirlenmedi");
    strcpy(patient.department, "Belirlenmedi");

    patient.prediction_score = 0.0f;
    patient.registration_order = 0;
    patient.triage_level = TRIAGE_UNASSIGNED;

    return patient;
}


void printPatient(Patient patient)
{
    printf("\n================================\n");

    printf("Hasta ID        : %d\n", patient.id);
    printf("Ad              : %s\n", patient.name);
    printf("Soyad           : %s\n", patient.surname);
    printf("Yas             : %d\n", patient.age);
    printf("Cinsiyet        : %s\n", patient.gender);
    printf("Hastalik tahmini: %s\n", patient.disease);
    printf("Bolum           : %s\n", patient.department);
    const char* triage = "Belirlenmedi";

    switch (patient.triage_level)
    {
     case TRIAGE_RED:
        triage = "Kirmizi";
        break;

     case TRIAGE_YELLOW:
        triage = "Sari";
        break;

     case TRIAGE_GREEN:
        triage = "Yesil";
        break;
     }

    printf("Triyaj          : %s\n", triage);
    printf("Tahmin skoru    : %.2f%%\n",
           patient.prediction_score * 100);

    printf("================================\n");
}


void setPrediction(
    Patient* patient,
    const char* disease,
    const char* department,
    float prediction_score
)
{
    snprintf(
        patient->disease,
        sizeof(patient->disease),
        "%s",
        disease
    );

    snprintf(
        patient->department,
        sizeof(patient->department),
        "%s",
        department
    );

    patient->prediction_score = prediction_score;
}