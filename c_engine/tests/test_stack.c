#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

#include "patient.h"
#include "avl.h"
#include "stack.h"

int main(void)
{
    AVLNode* root = NULL;

    Stack undoStack;
    Stack redoStack;

    initStack(&undoStack);
    initStack(&redoStack);


    // Hasta olusturma

    Patient p1 = createPatient(
        101, "Ali", "Yilmaz", 35, "Erkek"
    );

    Patient p2 = createPatient(
        102, "Ayse", "Demir", 28, "Kadin"
    );

    Patient p3 = createPatient(
        103, "Mehmet", "Kaya", 42, "Erkek"
    );


    // 1. Hasta ekleme

    insertWithHistory(&root, &undoStack, &redoStack, p1);
    insertWithHistory(&root, &undoStack, &redoStack, p2);
    insertWithHistory(&root, &undoStack, &redoStack, p3);

    assert(countPatients(root) == 3);

    printf("\n--- HASTALAR EKLENDI ---\n");

    inorderTraversal(root);


    // 2. Undo - Son eklenen hastayi geri al

    undo(&root, &undoStack, &redoStack);

    assert(searchPatient(root, 103) == NULL);

    printf("\n--- UNDO: EKLEME ---\n");

    inorderTraversal(root);


    // 3. Redo - Hastayi tekrar ekle

    redo(&root, &undoStack, &redoStack);

    assert(searchPatient(root, 103) != NULL);

    printf("\n--- REDO: EKLEME ---\n");

    inorderTraversal(root);


    // 4. Hasta silme

    deleteWithHistory(
        &root,
        &undoStack,
        &redoStack,
        102
    );

    assert(searchPatient(root, 102) == NULL);

    printf("\n--- 102 SILINDI ---\n");

    inorderTraversal(root);


    // 5. Undo - Silinen hastayi geri getir

    undo(&root, &undoStack, &redoStack);

    assert(searchPatient(root, 102) != NULL);

    printf("\n--- UNDO: SILME ---\n");

    inorderTraversal(root);


    // 6. Hasta guncelleme

    setPrediction(
        &p3,
        "Migren",
        "Noroloji",
        0.94f
    );

    updateWithHistory(
        &root,
        &undoStack,
        &redoStack,
        p3
    );

    AVLNode* found = searchPatient(root, 103);

    assert(found != NULL);

    assert(strcmp(found->patient.disease, "Migren") == 0);

    printf("\n--- GUNCELLENEN HASTA ---\n");

    printPatient(found->patient);


    // 7. Undo - Eski bilgileri geri getir

    undo(&root, &undoStack, &redoStack);

    found = searchPatient(root, 103);

    assert(found != NULL);

    assert(strcmp(
        found->patient.disease,
        "Belirlenmedi"
    ) == 0);

    printf("\n--- UNDO: GUNCELLEME ---\n");

    printPatient(found->patient);


    // 8. Redo - Yeni bilgileri tekrar yukle

    redo(&root, &undoStack, &redoStack);

    found = searchPatient(root, 103);

    assert(found != NULL);

    assert(strcmp(found->patient.disease, "Migren") == 0);

    printf("\n--- REDO: GUNCELLEME ---\n");

    printPatient(found->patient);


    // 9. Stack durumlari

    printf("\nUndo Stack: %d\n", undoStack.size);
    printf("Redo Stack: %d\n", redoStack.size);

    printf("\nBUTUN TESTLER BASARILI!\n");


    // 10. Bellek temizleme

    clearStack(&undoStack);
    clearStack(&redoStack);

    freeTree(root);

    root = NULL;

    return 0;
}