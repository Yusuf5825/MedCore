#ifndef QUEUE_H
#define QUEUE_H

// Queue dugumu
typedef struct QueueNode
{
    int patient_id;

    struct QueueNode* next;

} QueueNode;


// Queue yapisi
typedef struct
{
    QueueNode* front;
    QueueNode* rear;

    int size;

} Queue;


// Temel fonksiyonlar

void initQueue(Queue* queue);

int isQueueEmpty(Queue* queue);

int enqueue(Queue* queue, int patient_id);

int dequeue(Queue* queue, int* patient_id);

int peekQueue(Queue* queue, int* patient_id);

int getQueueSize(Queue* queue);


// Hasta yonetimi

int containsPatient(Queue* queue, int patient_id);

int removeFromQueue(Queue* queue, int patient_id);


// Listeleme ve bellek yonetimi

void printQueue(Queue* queue);

void clearQueue(Queue* queue);

#endif