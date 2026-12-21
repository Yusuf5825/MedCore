#include <stdio.h>
#include <stdlib.h>

#include "queue.h"


void initQueue(Queue* queue)
{
    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
}


int isQueueEmpty(Queue* queue)
{
    return queue->front == NULL;
}


int getQueueSize(Queue* queue)
{
    return queue->size;
}
int enqueue(Queue* queue, int patient_id)
{
    QueueNode* newNode = malloc(sizeof(QueueNode));

    if (newNode == NULL)
        return 0;

    newNode->patient_id = patient_id;

    newNode->next = NULL;


    // Kuyruk bossa

    if (isQueueEmpty(queue))
    {
        queue->front = newNode;
        queue->rear = newNode;
    }

    // Kuyruk doluysa

    else
    {
        queue->rear->next = newNode;

        queue->rear = newNode;
    }

    queue->size++;

    return 1;
}
int dequeue(Queue* queue, int* patient_id)
{
    if (isQueueEmpty(queue))
        return 0;

    QueueNode* temp = queue->front;

    *patient_id = temp->patient_id;

    queue->front = temp->next;


    // Son hasta da cikarildiysa

    if (queue->front == NULL)
    {
        queue->rear = NULL;
    }

    free(temp);

    queue->size--;

    return 1;
}
int peekQueue(Queue* queue, int* patient_id)
{
    if (isQueueEmpty(queue))
        return 0;

    *patient_id = queue->front->patient_id;

    return 1;
}
int containsPatient(Queue* queue, int patient_id)
{
    QueueNode* current = queue->front;

    while (current != NULL)
    {
        if (current->patient_id == patient_id)
            return 1;

        current = current->next;
    }

    return 0;
}
int removeFromQueue(Queue* queue, int patient_id)
{
    QueueNode* current = queue->front;
    QueueNode* previous = NULL;

    while (current != NULL)
    {
        if (current->patient_id == patient_id)
        {
            // Ilk dugum siliniyorsa

            if (previous == NULL)
            {
                queue->front = current->next;
            }

            // Ortadan siliniyorsa

            else
            {
                previous->next = current->next;
            }

            // Son dugum siliniyorsa

            if (current == queue->rear)
            {
                queue->rear = previous;
            }

            free(current);

            queue->size--;

            return 1;
        }

        previous = current;
        current = current->next;
    }

    return 0;
}
void printQueue(Queue* queue)
{
    if (isQueueEmpty(queue))
    {
        printf("Kuyruk bos!\n");

        return;
    }

    QueueNode* current = queue->front;

    printf("FRONT -> ");

    while (current != NULL)
    {
        printf("[%d] -> ", current->patient_id);

        current = current->next;
    }

    printf("NULL\n");

    printf("Bekleyen hasta: %d\n", queue->size);
}
void clearQueue(Queue* queue)
{
    int patient_id;

    while (dequeue(queue, &patient_id))
    {
        // Butun dugumler temizlenir
    }
}