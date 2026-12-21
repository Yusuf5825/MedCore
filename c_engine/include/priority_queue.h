#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include "patient.h"
#include "queue.h"

typedef struct
{
    Queue levels[4];

} PriorityQueue;


// Temel fonksiyonlar

void initPriorityQueue(PriorityQueue* q);

void clearPriorityQueue(PriorityQueue* q);

int priorityEnqueue(
    PriorityQueue* q,
    int id,
    int level
);

int priorityDequeue(PriorityQueue* q, int* id);

int priorityPeek(PriorityQueue* q, int* id);


// Hasta kontrolu

int priorityContains(PriorityQueue* q, int id);

int priorityRemove(PriorityQueue* q, int id);


// Listeleme ve istatistik

int prioritySize(PriorityQueue* q);

int priorityCount(PriorityQueue* q, int level);

int priorityList(
    PriorityQueue* q,
    int* arr,
    int capacity
);

#endif