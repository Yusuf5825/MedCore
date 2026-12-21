#include <stdio.h>
#include <assert.h>

#include "patient.h"
#include "avl.h"
#include "queue.h"

int main(void)
{
    AVLNode* root = NULL;

    Queue cardiologyQueue;
    Queue neurologyQueue;

    initQueue(&cardiologyQueue);
    initQueue(&neurologyQueue);


    // 1. Hasta kayitlarini olustur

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


    // 2. AVL agacina ekle

    root = insertPatient(root, p1);
    root = insertPatient(root, p2);
    root = insertPatient(root, p3);
    root = insertPatient(root, p4);


    // 3. Hastalari kuyruklara ekle

    enqueue(&cardiologyQueue, 101);
    enqueue(&cardiologyQueue, 102);
    enqueue(&cardiologyQueue, 103);

    enqueue(&neurologyQueue, 104);

    assert(getQueueSize(&cardiologyQueue) == 3);

    assert(getQueueSize(&neurologyQueue) == 1);


    printf("\n--- KARDIYOLOJI ---\n");

    printQueue(&cardiologyQueue);

    printf("\n--- NOROLOJI ---\n");

    printQueue(&neurologyQueue);


    // 4. Siradaki hastayi ogren

    int patient_id;

    if (peekQueue(&cardiologyQueue, &patient_id))
    {
        printf("\nSiradaki hasta: %d\n", patient_id);

        assert(patient_id == 101);
    }


    // 5. Hastayi muayeneye al

    if (dequeue(&cardiologyQueue, &patient_id))
    {
        assert(patient_id == 101);

        printf("\nMuayeneye alinan hasta: %d\n", patient_id);

        // Hasta bilgilerini AVL agacindan al

        AVLNode* found = searchPatient(root, patient_id);

        if (found != NULL)
        {
            printPatient(found->patient);
        }
    }

    assert(getQueueSize(&cardiologyQueue) == 2);


    // 6. Randevu iptali

    removeFromQueue(&cardiologyQueue, 103);

    assert(!containsPatient(&cardiologyQueue, 103));

    printf("\n--- RANDEVU IPTALI SONRASI ---\n");

    printQueue(&cardiologyQueue);


    // 7. Kalan hastayi cikar

    if (dequeue(&cardiologyQueue, &patient_id))
    {
        assert(patient_id == 102);
    }

    assert(isQueueEmpty(&cardiologyQueue));

    assert(cardiologyQueue.front == NULL);

    assert(cardiologyQueue.rear == NULL);

    assert(getQueueSize(&cardiologyQueue) == 0);


    // 8. Bos kuyruktan cikarma testi

    int result = dequeue(&cardiologyQueue, &patient_id);

    assert(result == 0);


    // 9. Bellek temizleme

    clearQueue(&cardiologyQueue);

    clearQueue(&neurologyQueue);

    freeTree(root);


    printf("\nBUTUN QUEUE TESTLERI BASARILI!\n");

    return 0;
}