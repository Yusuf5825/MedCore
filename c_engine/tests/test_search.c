#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "patient.h"
#include "avl.h"
#include "sorting.h"
#include "search.h"

#define PATIENT_COUNT 1000


int main(void)
{
    AVLNode* root = NULL;


    // 1. Sentetik hasta kayitlari olustur

    for (int i = 1; i <= PATIENT_COUNT; i++)
    {
        char name[50];

        snprintf(name, sizeof(name), "Hasta_%d", i);

        Patient patient = createPatient(
            i,
            name,
            "Test",
            20 + (i % 60),
            "Belirtilmedi"
        );

        patient.registration_order = i;

        root = insertPatient(root, patient);
    }

    int count = countPatients(root);

    assert(count == PATIENT_COUNT);

    printf("Toplam hasta: %d\n", count);


    // 2. AVL -> Array

    Patient* patients = malloc(count * sizeof(Patient));

    if (patients == NULL)
    {
        freeTree(root);

        return 1;
    }

    int index = 0;

    treeToArray(root, patients, &index);

    assert(index == count);


    // Dizinin ID'ye gore sirali oldugunu dogrula

    for (int i = 0; i < count - 1; i++)
    {
        assert(patients[i].id < patients[i + 1].id);
    }


    // Aranacak hasta

    int target_id = 750;

    SearchStats binaryStats;
    SearchStats linearStats;
    SearchStats avlStats;


    // 3. Binary Search

    printf("\n--- BINARY SEARCH ---\n");

    int binaryResult = binarySearch(
        patients,
        count,
        target_id,
        &binaryStats
    );

    assert(binaryResult != -1);

    assert(patients[binaryResult].id == target_id);

    printf("Bulunan indeks: %d\n", binaryResult);

    printSearchStats(&binaryStats);


    // 4. Linear Search

    printf("\n--- LINEAR SEARCH ---\n");

    int linearResult = linearSearch(
        patients,
        count,
        target_id,
        &linearStats
    );

    assert(linearResult != -1);

    assert(patients[linearResult].id == target_id);

    printSearchStats(&linearStats);


    // 5. AVL Search

    printf("\n--- AVL SEARCH ---\n");

    AVLNode* avlResult = avlSearchWithStats(
        root,
        target_id,
        &avlStats
    );

    assert(avlResult != NULL);

    assert(avlResult->patient.id == target_id);

    printSearchStats(&avlStats);


    // 6. Algoritma karsilastirmasi

    printf("\n--- KARSILASTIRMA ---\n");

    printf(
        "Binary Search : %lld\n",
        binaryStats.comparisons
    );

    printf(
        "Linear Search : %lld\n",
        linearStats.comparisons
    );

    printf(
        "AVL Search    : %lld\n",
        avlStats.comparisons
    );


    // 7. Hasta bulunamadi testi

    printf("\n--- BULUNAMAYAN HASTA TESTI ---\n");

    binaryResult = binarySearch(
        patients,
        count,
        9999,
        &binaryStats
    );

    assert(binaryResult == -1);

    assert(binaryStats.found == 0);

    linearResult = linearSearch(
        patients,
        count,
        9999,
        &linearStats
    );

    assert(linearResult == -1);

    avlResult = avlSearchWithStats(
        root,
        9999,
        &avlStats
    );

    assert(avlResult == NULL);

    printf("Bulunamayan hasta testleri basarili!\n");


    // 8. Ilk elemani arama

    binaryResult = binarySearch(
        patients,
        count,
        1,
        &binaryStats
    );

    assert(binaryResult == 0);


    // 9. Son elemani arama

    binaryResult = binarySearch(
        patients,
        count,
        PATIENT_COUNT,
        &binaryStats
    );

    assert(binaryResult == count - 1);


    // 10. Bos dizi testi

    binaryResult = binarySearch(
        NULL,
        0,
        101,
        &binaryStats
    );

    assert(binaryResult == -1);


    // 11. Bellek temizleme

    free(patients);

    freeTree(root);


    printf("\nBUTUN SEARCH TESTLERI BASARILI!\n");

    return 0;
}