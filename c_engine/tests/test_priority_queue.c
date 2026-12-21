#include <assert.h>
#include <stdio.h>
#include "priority_queue.h"
int main(void) {
    PriorityQueue q; initPriorityQueue(&q);
    int id, arr[5], expected[]={103,105,102,101,104};
    assert(!priorityEnqueue(&q, 99, TRIAGE_UNASSIGNED));
    assert(priorityEnqueue(&q,101,TRIAGE_GREEN));
    assert(priorityEnqueue(&q,102,TRIAGE_YELLOW));
    assert(priorityEnqueue(&q,103,TRIAGE_RED));
    assert(priorityEnqueue(&q,104,TRIAGE_GREEN));
    assert(priorityEnqueue(&q,105,TRIAGE_RED));
    assert(priorityCount(&q,TRIAGE_RED)==2);
    assert(priorityList(&q,arr,4)==-1);
    assert(priorityList(&q,arr,5)==5);
    assert(priorityPeek(&q,&id)&&id==103);
    for(int i=0;i<5;i++) { assert(arr[i]==expected[i]); assert(priorityDequeue(&q,&id)&&id==expected[i]); }
    assert(!priorityDequeue(&q,&id));
    assert(priorityEnqueue(&q,101,TRIAGE_GREEN));
    assert(priorityContains(&q,101)); assert(priorityRemove(&q,101));
    assert(prioritySize(&q)==0); clearPriorityQueue(&q);
    puts("PRIORITY QUEUE TESTLERI BASARILI"); return 0;
}