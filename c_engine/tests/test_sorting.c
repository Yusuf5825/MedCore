#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "patient.h"
#include "avl.h"
#include "sorting.h"


int main(void)
{
    AVLNode* root = NULL;

    Patient p1 = createPatient(
        101, "Ali", "Yilmaz", 35, "Erkek"
    );

    Patient p2 = createPatient(
        102, "Ayse", "Demir", 28, "Kadin"
    );

    Patient p3 = createPatient(
        103, "Mehmet", "Kaya", 42, "Erkek"
    );

    Patient p4 = createPatient(
        104, "Zeynep", "Celik", 31, "Kadin"
    );

    Patient p5 = createPatient(
        105, "Ahmet", "Aydin", 52, "Erkek"
    );


    // Ornek model sonuclari

    p1.prediction_score = 0.95f;
    p2.prediction_score = 0.89f;
    p3.prediction_score = 0.94f;
    p4.prediction_score = 0.87f;
    p5.prediction_score = 0.92f;


    // AVL agacina ekleme

    root = insertPatient(root, p1);
    root = insertPatient(root, p2);
    root = insertPatient(root, p3);
    root = insertPatient(root, p4);
    root = insertPatient(root, p5);


    // Hasta sayisini al

    int count = countPatients(root);

    assert(count == 5);


    // Dizileri olustur

    Patient* original = malloc(count * sizeof(Patient));

    Patient* quickArray = malloc(count * sizeof(Patient));

    Patient* mergeArray = malloc(count * sizeof(Patient));


    if (original == NULL ||
        quickArray == NULL ||
        mergeArray == NULL)
    {
        free(original);
        free(quickArray);
        free(mergeArray);
        freeTree(root);

        return 1;
    }


    // AVL -> Array

    int index = 0;

    treeToArray(root, original, &index);

    assert(index == count);


    printf("\n--- ORIJINAL HASTA LISTESI ---\n");

    printPatientArray(original, count);


    // Ayni verileri iki diziye kopyala

    memcpy(
        quickArray,
        original,
        count * sizeof(Patient)
    );

    memcpy(
        mergeArray,
        original,
        count * sizeof(Patient)
    );


    SortStats quickStats;
    SortStats mergeStats;


    // 1. QUICKSORT

    quickSort(
        quickArray,
        count,
        SORT_BY_AGE,
        ASCENDING,
        &quickStats
    );

    printf("\n--- QUICKSORT: YASA GORE ---\n");

    printPatientArray(quickArray, count);

    printSortStats(&quickStats);


    // 2. MERGESORT

    int success = mergeSort(
        mergeArray,
        count,
        SORT_BY_AGE,
        ASCENDING,
        &mergeStats
    );

    assert(success == 1);

    printf("\n--- MERGESORT: YASA GORE ---\n");

    printPatientArray(mergeArray, count);

    printSortStats(&mergeStats);


    // 3. Siralama dogrulama

    for (int i = 0; i < count - 1; i++)
    {
        assert(
            quickArray[i].age <= quickArray[i + 1].age
        );

        assert(
            mergeArray[i].age <= mergeArray[i + 1].age
        );
    }


    // Iki algoritmanin siralama sonuclarini karsilastir

    for (int i = 0; i < count; i++)
    {
        assert(
            quickArray[i].age == mergeArray[i].age
        );
    }


    // 4. Azalan siralama testi

    quickSort(
        quickArray,
        count,
        SORT_BY_SCORE,
        DESCENDING,
        &quickStats
    );

    printf("\n--- QUICKSORT: SKORA GORE AZALAN ---\n");

    printPatientArray(quickArray, count);


    for (int i = 0; i < count - 1; i++)
    {
        assert(
            quickArray[i].prediction_score >=
            quickArray[i + 1].prediction_score
        );
    }


    // 5. Isme gore siralama

    success = mergeSort(
        mergeArray,
        count,
        SORT_BY_NAME,
        ASCENDING,
        &mergeStats
    );

    assert(success == 1);

    printf("\n--- MERGESORT: ISME GORE ---\n");

    printPatientArray(mergeArray, count);

    for (int i = 0; i < count - 1; i++)
    {
        assert(
            strcmp(
                mergeArray[i].name,
                mergeArray[i + 1].name
            ) <= 0
        );
    }


    // 6. AVL yapisi degismis mi?

    printf("\n--- AVL AGACI KORUNDU ---\n");

    printTree(root, 0);

    assert(countPatients(root) == 5);


    // 7. Bellek temizleme

    free(original);

    free(quickArray);

    free(mergeArray);

    freeTree(root);


    printf("\nBUTUN SORTING TESTLERI BASARILI!\n");

    return 0;
}