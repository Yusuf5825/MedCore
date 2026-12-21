#include <stdio.h>
#include <time.h>

#include "search.h"


void resetSearchStats(SearchStats* stats)
{
    stats->comparisons = 0;

    stats->execution_time = 0.0;

    stats->found = 0;
}
int binarySearch(
    const Patient arr[],
    int size,
    int target_id,
    SearchStats* stats
)
{
    resetSearchStats(stats);

    clock_t start = clock();

    int left = 0;

    int right = size - 1;

    int result = -1;


    while (left <= right)
    {
        int mid = left + (right - left) / 2;

        stats->comparisons++;


        // Hasta bulundu
        if (arr[mid].id == target_id)
        {
            result = mid;

            stats->found = 1;

            break;
        }


        // Sag tarafta ara
        if (arr[mid].id < target_id)
        {
            left = mid + 1;
        }

        // Sol tarafta ara
        else
        {
            right = mid - 1;
        }
    }


    clock_t end = clock();

    stats->execution_time =
        (double)(end - start) / CLOCKS_PER_SEC;

    return result;
}
int linearSearch(
    const Patient arr[],
    int size,
    int target_id,
    SearchStats* stats
)
{
    resetSearchStats(stats);

    clock_t start = clock();

    int result = -1;


    for (int i = 0; i < size; i++)
    {
        stats->comparisons++;

        if (arr[i].id == target_id)
        {
            result = i;

            stats->found = 1;

            break;
        }
    }


    clock_t end = clock();

    stats->execution_time =
        (double)(end - start) / CLOCKS_PER_SEC;

    return result;
}
AVLNode* avlSearchWithStats(
    AVLNode* root,
    int target_id,
    SearchStats* stats
)
{
    resetSearchStats(stats);

    clock_t start = clock();

    AVLNode* current = root;

    AVLNode* result = NULL;


    while (current != NULL)
    {
        stats->comparisons++;


        if (current->patient.id == target_id)
        {
            result = current;

            stats->found = 1;

            break;
        }


        if (target_id < current->patient.id)
        {
            current = current->left;
        }
        else
        {
            current = current->right;
        }
    }


    clock_t end = clock();

    stats->execution_time =
        (double)(end - start) / CLOCKS_PER_SEC;

    return result;
}
void printSearchStats(const SearchStats* stats)
{
    printf(
        "Hasta bulundu       : %s\n",
        stats->found ? "Evet" : "Hayir"
    );

    printf(
        "Karsilastirma sayisi: %lld\n",
        stats->comparisons
    );

    printf(
        "Calisma suresi      : %.9f saniye\n",
        stats->execution_time
    );
}