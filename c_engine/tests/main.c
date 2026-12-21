#include <stdio.h>
#include "patient.h"
#include "avl.h"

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

    // AVL agacina ekleme

    root = insertPatient(root, p1);
    root = insertPatient(root, p2);
    root = insertPatient(root, p3);
    root = insertPatient(root, p4);
    root = insertPatient(root, p5);

    // Agaci goster

    printf("\n--- AVL AGACI ---\n");

    printTree(root, 0);

    // Hastalari listele

    printf("\n--- HASTA LISTESI ---\n");

    inorderTraversal(root);

    // Hasta arama

    printf("\n--- HASTA ARAMA ---\n");

    AVLNode* found = searchPatient(root, 103);

    if (found != NULL)
        printPatient(found->patient);
    else
        printf("Hasta bulunamadi!\n");

    // Hasta bilgisi guncelleme

    setPrediction(
        &p3,
        "Migren",
        "Noroloji",
        0.94f
    );

    updatePatient(root, p3);

    printf("\n--- GUNCELLENEN HASTA ---\n");

    found = searchPatient(root, 103);

    if (found != NULL)
        printPatient(found->patient);

    // Hasta silme

    printf("\n--- HASTA SILME ---\n");

    root = deletePatient(root, 102);

    printTree(root, 0);

    // Hasta sayisi

    printf(
        "\nToplam hasta: %d\n",
        countPatients(root)
    );

    // Bellek temizleme

    freeTree(root);

    root = NULL;

    return 0;
}