#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "sorting.h"


void resetSortStats(SortStats* stats)
{
    stats->comparisons = 0;
    stats->swaps = 0;
    stats->moves = 0;
    stats->execution_time = 0.0;
}
int comparePatients(
    Patient a,
    Patient b,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
)
{
    int result = 0;

    stats->comparisons++;

    switch (criteria)
    {
        case SORT_BY_ID:

            result = (a.id > b.id) - (a.id < b.id);
            break;

        case SORT_BY_AGE:

            result = (a.age > b.age) - (a.age < b.age);
            break;

        case SORT_BY_NAME:

            result = strcmp(a.name, b.name);

            if (result == 0)
                result = strcmp(a.surname, b.surname);

            result = (result > 0) - (result < 0);

            break;

        case SORT_BY_SCORE:

            result =
                (a.prediction_score > b.prediction_score)
                -
                (a.prediction_score < b.prediction_score);

            break;

        case SORT_BY_REGISTRATION:

            result =
                (a.registration_order > b.registration_order)
                -
                (a.registration_order < b.registration_order);

            break;
            case SORT_BY_TRIAGE:

               result =
                  (a.triage_level > b.triage_level)
                  -
                  (a.triage_level < b.triage_level);
                   

                break;
    }

    if (order == DESCENDING)
        result = -result;

    return result;
}
static void swapPatients(
    Patient* a,
    Patient* b,
    SortStats* stats
)
{
    if (a == b)
        return;

    Patient temp = *a;

    *a = *b;

    *b = temp;

    stats->swaps++;
    stats->moves += 3;
}
static int partition(
    Patient arr[],
    int low,
    int high,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
)
{
    Patient pivot = arr[high];

    int i = low - 1;

    for (int j = low; j < high; j++)
    {
        if (comparePatients(
                arr[j],
                pivot,
                criteria,
                order,
                stats
            ) <= 0)
        {
            i++;

            swapPatients(
                &arr[i],
                &arr[j],
                stats
            );
        }
    }

    swapPatients(
        &arr[i + 1],
        &arr[high],
        stats
    );

    return i + 1;
}
static void quickSortRecursive(
    Patient arr[],
    int low,
    int high,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
)
{
    if (low < high)
    {
        int pivotIndex = partition(
            arr,
            low,
            high,
            criteria,
            order,
            stats
        );

        quickSortRecursive(
            arr,
            low,
            pivotIndex - 1,
            criteria,
            order,
            stats
        );

        quickSortRecursive(
            arr,
            pivotIndex + 1,
            high,
            criteria,
            order,
            stats
        );
    }
}
void quickSort(
    Patient arr[],
    int size,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
)
{
    resetSortStats(stats);

    clock_t start = clock();

    quickSortRecursive(
        arr,
        0,
        size - 1,
        criteria,
        order,
        stats
    );

    clock_t end = clock();

    stats->execution_time =
        (double)(end - start) / CLOCKS_PER_SEC;
}
static void merge(
    Patient arr[],
    Patient temp[],
    int left,
    int mid,
    int right,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
)
{
    int i = left;

    int j = mid + 1;

    int k = left;


    while (i <= mid && j <= right)
    {
        if (comparePatients(
                arr[i],
                arr[j],
                criteria,
                order,
                stats
            ) <= 0)
        {
            temp[k++] = arr[i++];
        }
        else
        {
            temp[k++] = arr[j++];
        }

        stats->moves++;
    }


    // Sol tarafta kalan elemanlar

    while (i <= mid)
    {
        temp[k++] = arr[i++];

        stats->moves++;
    }


    // Sag tarafta kalan elemanlar

    while (j <= right)
    {
        temp[k++] = arr[j++];

        stats->moves++;
    }


    // Gecici diziden asil diziye aktar

    for (int x = left; x <= right; x++)
    {
        arr[x] = temp[x];

        stats->moves++;
    }
}
static void mergeSortRecursive(
    Patient arr[],
    Patient temp[],
    int left,
    int right,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
)
{
    if (left < right)
    {
        int mid = left + (right - left) / 2;

        mergeSortRecursive(
            arr,
            temp,
            left,
            mid,
            criteria,
            order,
            stats
        );

        mergeSortRecursive(
            arr,
            temp,
            mid + 1,
            right,
            criteria,
            order,
            stats
        );

        merge(
            arr,
            temp,
            left,
            mid,
            right,
            criteria,
            order,
            stats
        );
    }
}
int mergeSort(
    Patient arr[],
    int size,
    SortCriteria criteria,
    SortOrder order,
    SortStats* stats
)
{
    resetSortStats(stats);

    if (size <= 1)
        return 1;

    clock_t start = clock();

    Patient* temp = malloc(
        size * sizeof(Patient)
    );

    if (temp == NULL)
        return 0;


    mergeSortRecursive(
        arr,
        temp,
        0,
        size - 1,
        criteria,
        order,
        stats
    );


    free(temp);

    clock_t end = clock();

    stats->execution_time =
        (double)(end - start) / CLOCKS_PER_SEC;

    return 1;
}
void printPatientArray(
    Patient arr[],
    int size
)
{
    printf("\n%-6s %-15s %-15s %-6s %-10s\n",
           "ID", "Ad", "Soyad", "Yas", "Skor");

    printf("----------------------------------------------------------\n");

    for (int i = 0; i < size; i++)
    {
        printf(
            "%-6d %-15s %-15s %-6d %-10.2f\n",
            arr[i].id,
            arr[i].name,
            arr[i].surname,
            arr[i].age,
            arr[i].prediction_score * 100
        );
    }
}


void printSortStats(SortStats* stats)
{
    printf("\n--- ALGORITMA PERFORMANSI ---\n");

    printf(
        "Karsilastirma sayisi : %lld\n",
        stats->comparisons
    );

    printf(
        "Swap sayisi          : %lld\n",
        stats->swaps
    );

    printf(
        "Veri tasima sayisi   : %lld\n",
        stats->moves
    );

    printf(
        "Calisma suresi       : %.6f saniye\n",
        stats->execution_time
    );
}