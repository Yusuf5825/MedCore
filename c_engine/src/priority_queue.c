#include <stddef.h>
#include "priority_queue.h"


static int valid(int level)
{
    return level >= TRIAGE_GREEN &&
           level <= TRIAGE_RED;
}


void initPriorityQueue(PriorityQueue* q)
{
    for (int i = 0; i < 4; i++)
    {
        initQueue(&q->levels[i]);
    }
}


void clearPriorityQueue(PriorityQueue* q)
{
    for (int i = 0; i < 4; i++)
    {
        clearQueue(&q->levels[i]);
    }
}
int priorityEnqueue(
    PriorityQueue* q,
    int id,
    int level
)
{
    if (!valid(level) || id <= 0)
        return 0;

    return enqueue(
        &q->levels[level],
        id
    );
}
int priorityDequeue(
    PriorityQueue* q,
    int* id
)
{
    if (id == NULL)
        return 0;

    for (int i = TRIAGE_RED;
         i >= TRIAGE_GREEN;
         i--)
    {
        if (dequeue(&q->levels[i], id))
        {
            return 1;
        }
    }

    return 0;
}
int priorityPeek(
    PriorityQueue* q,
    int* id
)
{
    if (id == NULL)
        return 0;

    for (int i = TRIAGE_RED;
         i >= TRIAGE_GREEN;
         i--)
    {
        if (peekQueue(&q->levels[i], id))
        {
            return 1;
        }
    }

    return 0;
}
int priorityContains(
    PriorityQueue* q,
    int id
)
{
    for (int i = TRIAGE_RED;
         i >= TRIAGE_GREEN;
         i--)
    {
        if (containsPatient(&q->levels[i], id))
        {
            return 1;
        }
    }

    return 0;
}


int priorityRemove(
    PriorityQueue* q,
    int id
)
{
    for (int i = TRIAGE_RED;
         i >= TRIAGE_GREEN;
         i--)
    {
        if (removeFromQueue(&q->levels[i], id))
        {
            return 1;
        }
    }

    return 0;
}
int prioritySize(PriorityQueue* q)
{
    int n = 0;

    for (int i = TRIAGE_GREEN;
         i <= TRIAGE_RED;
         i++)
    {
        n += getQueueSize(&q->levels[i]);
    }

    return n;
}


int priorityCount(
    PriorityQueue* q,
    int level
)
{
    if (!valid(level))
        return -1;

    return getQueueSize(&q->levels[level]);
}
int priorityList(
    PriorityQueue* q,
    int* arr,
    int capacity
)
{
    int n = prioritySize(q);
    int index = 0;

    if (capacity < n ||
        (n > 0 && arr == NULL))
    {
        return -1;
    }

    for (int i = TRIAGE_RED;
         i >= TRIAGE_GREEN;
         i--)
    {
        QueueNode* node = q->levels[i].front;

        while (node != NULL)
        {
            arr[index++] = node->patient_id;

            node = node->next;
        }
    }

    return index;
}