#ifndef SORTING_H
#define SORTING_H

#include "patient.h"

// Siralama kriterleri
typedef enum
{
    SORT_BY_ID,
    SORT_BY_AGE,
    SORT_BY_NAME,
    SORT_BY_SCORE,
    SORT_BY_REGISTRATION,
    SORT_BY_TRIAGE

} SortCriteria;


// Siralama yonu
typedef enum
{
    ASCENDING,
    DESCENDING

} SortOrder;


// Performans istatistikleri
typedef struct
{
    long long comparisons;
    long long swaps;
    long long moves;

    double execution_time;

} SortStats;


// Yardimci fonksiyonlar

void resetSortStats(SortStats* stats);

int comparePatients(
    Patient a,
    Patient b,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
);


// Siralama algoritmalari

void quickSort(
    Patient arr[],
    int size,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
);

int mergeSort(
    Patient arr[],
    int size,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
);


// Listeleme

void printPatientArray(
    Patient arr[],
    int size
);

void printSortStats(SortStats* stats);

#endif