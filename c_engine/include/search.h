#ifndef SEARCH_H
#define SEARCH_H

#include "patient.h"
#include "avl.h"

// Arama performans istatistikleri
typedef struct
{
    long long comparisons;

    double execution_time;

    int found;

} SearchStats;


// Istatistikleri sifirlama
void resetSearchStats(SearchStats* stats);


// Binary Search
int binarySearch(
    const Patient arr[],
    int size,
    int target_id,
    SearchStats* stats
);


// Linear Search - Performans karsilastirmasi
int linearSearch(
    const Patient arr[],
    int size,
    int target_id,
    SearchStats* stats
);


// AVL Search - Performans olcumlu
AVLNode* avlSearchWithStats(
    AVLNode* root,
    int target_id,
    SearchStats* stats
);


// Performans yazdirma
void printSearchStats(const SearchStats* stats);

#endif